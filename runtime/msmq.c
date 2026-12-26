/* Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio runtime exception.
 * msmq.c - Phase 67: the Microsoft Message Queue Object Library (mqoa.dll) of the runtime, on Linux. On Windows a
 * program uses the system's MSMQ through COM (the compiler gives the classes to COM there: cgen.own_coclass).
 *
 * The classes (MSMQQueueInfo, MSMQQueueInfos, MSMQQuery, MSMQQueue, MSMQMessage, MSMQEvent, MSMQTransaction,
 * MSMQTransactionDispenser, MSMQCoordinatedTransactionDispenser, MSMQApplication, MSMQManagement,
 * MSMQQueueManagement, MSMQOutgoingQueueManagement, MSMQDestination) have the members of the type library (the
 * document data/vb6/typelibs/own/MSMQ.json: early binding calls them by name, named arguments by their names).
 *
 * The queues of the computer are private queues in files of the user (a workgroup computer, as MSMQ installed
 * without Active Directory: public queues and MSMQQuery.LookupQueue give the errors of such an MSMQ):
 *   $LINBASIC_MSMQ_DIR, else $XDG_DATA_HOME/linbasic-studio/msmq (~/.local/share/linbasic-studio/msmq)
 *     machine        the computer's GUID (its message ids, PRIVATE= format names) and the next queue number
 *     lock, msgseq   the lock of the store and the counter of the message ids
 *     q/<name>/      a queue (its name in lower case, characters other than a-z 0-9 _ - as %XX; the queues of the
 *                    computer: .journal, .deadletter, .deadxact):
 *         props      its properties (key=value lines)
 *         lock       flock()ed during every change (several programs use a queue at once)
 *         rlock      flock(LOCK_SH) by every handle open for receiving, LOCK_EX by MQ_DENY_RECEIVE_SHARE
 *         seq        the counter of its messages
 *         m/         its messages, one file each, named so that the order of the names is the order of the queue:
 *                    (7 - priority) the sequence number (16 hex) the time the message expires (8 hex, 0: never)
 *         j/         its journal (Journal = MQ_JOURNAL: the messages received)
 *         t/         messages sent in a transaction not yet committed (<transaction>-<n>.msg)
 *         h/         messages received in a transaction not yet committed (<transaction>-<name>)
 *         tmp/       a message being written (then renamed into m/: a reader never sees half a message)
 * A transaction left by a program that ended (its process is gone) is aborted when the queue is next used.
 * A message file: "LBMQ", u32 version, then properties (u16 id, u32 size, bytes); the body as MSMQ keeps it (its
 * VARTYPE and bytes: a String in UTF-16, a Byte array as it is, numbers in their bytes, an object the CLSID and what
 * its IPersistStream writes).
 * Events: EnableNotification arms the queue; DoEvents and the event loop of the forms (vb_idle_add) fire Arrived /
 * ArrivedError on the MSMQEvent object. */
#include "vbrt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifndef _WIN32
#pragma GCC diagnostic ignored "-Wformat-truncation"
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/types.h>

/* ---------------------------------------------------------------- errors */
#define MQE(x) ((vb_i32)(0xC00E0000u | (x)))
enum {
    E_GENERIC = MQE(0x01), E_PROPERTY = MQE(0x02), E_QNOTFOUND = MQE(0x03), E_QNOTACTIVE = MQE(0x04),
    E_QEXISTS = MQE(0x05), E_INVPARAM = MQE(0x06), E_INVHANDLE = MQE(0x07), E_SHARING = MQE(0x09),
    E_NOSERVICE = MQE(0x0b), E_MACHINE = MQE(0x0d), E_NODS = MQE(0x13), E_PATHNAME = MQE(0x14),
    E_PROPVALUE = MQE(0x18), E_PROPVT = MQE(0x19), E_TIMEOUT = MQE(0x1b), E_CURSOR = MQE(0x1c),
    E_RECEIVED = MQE(0x1d), E_FORMATNAME = MQE(0x1e), E_FMTOP = MQE(0x20), E_ACCESS = MQE(0x25),
    E_PROPSIZE = MQE(0x3b), E_ACCMODE = MQE(0x45), E_TXUSAGE = MQE(0x50), E_TXSEQ = MQE(0x51),
    E_QDELETED = MQE(0x5a), E_LABEL = MQE(0x5d), E_REMOTE = MQE(0x69), E_WORKGROUP = MQE(0x6a),
    E_NOMSG = MQE(0x88), E_UNINIT = MQE(0x94)
};
#define XACT_E_NOTRANSACTION ((vb_i32)0x8004D00Eu)
#define HR_INVALIDARG ((vb_i32)0x80070057u)
#define HR_NOTIMPL ((vb_i32)0x80004001u)
#define MQ_INFINITE (-1)

/* the texts of the errors (mqutil.dll's message table, as mqoa.dll gives them in Err.Description) */
static const struct { vb_i32 hr; const char *text; } errtexts[] = {
    { E_GENERIC, "Generic error code." },
    { E_PROPERTY, "One or more of the properties passed are invalid." },
    { E_QNOTFOUND, "The queue does not exist or you do not have sufficient permissions to perform the operation." },
    { E_QNOTACTIVE, "The queue is not open or may not exist." },
    { E_QEXISTS, "A queue with the same path name already exists." },
    { E_INVPARAM, "An invalid parameter was passed to a function." },
    { E_INVHANDLE, "An invalid handle was passed to a function." },
    { E_SHARING, "There is a sharing violation. The queue is already open for exclusive retrieval." },
    { E_NOSERVICE, "The Message Queuing service is not available" },
    { E_MACHINE, "The computer specified cannot be found." },
    { E_NODS, "A connection with Active Directory Domain Services cannot be established. Verify that there are "
              "sufficient permissions to perform this operation." },
    { E_PATHNAME, "The queue path name specified is invalid." },
    { E_PROPVALUE, "The property value specified is invalid." },
    { E_PROPVT, "The VARTYPE value specified is invalid." },
    { E_TIMEOUT, "The time specified for MQReceiveMessage to wait for the message elapsed." },
    { E_CURSOR, "The MQ_ACTION_PEEK_NEXT value specified for MQReceiveMessage cannot be used with\r\nthe current "
                "cursor position." },
    { E_RECEIVED, "The message at which the cursor is currently pointing was removed from\r\nthe queue by another "
                  "process or by another call to MQReceiveMessage\r\nwithout the use of this cursor." },
    { E_FORMATNAME, "The format name specified is invalid." },
    { E_FMTOP, "Operations of the type requested (for example, deleting a queue using a direct format name)\r\nare "
               "not supported for the format name specified." },
    { E_ACCESS, "Access is denied." },
    { E_PROPSIZE, "The size of the buffer for the message identifier or correlation identifier is invalid." },
    { E_ACCMODE, "The access mode specified is unsupported." },
    { E_TXUSAGE, "An attempted action cannot be performed within a transaction." },
    { E_TXSEQ, "The transaction's operation sequence is incorrect." },
    { E_QDELETED, "The queue was deleted. Messages cannot be received anymore using this\r\nqueue handle. The handle "
                  "should be closed." },
    { E_LABEL, "The message label is too long. Its length should be less than or equal to MQ_MAX_MSG_LABEL_LEN." },
    { E_REMOTE, "The remote computer is not available." },
    { E_WORKGROUP, "This operation is not supported for Message Queuing installed in workgroup mode." },
    { E_NOMSG, "The message does not exist or was removed from the queue." },
    { E_UNINIT, "The MSMQManagement object must be initialized before it is used." },
    { XACT_E_NOTRANSACTION, "The transaction has already been implicitly or explicitly committed or aborted" },
    { HR_INVALIDARG, "The parameter is incorrect." },
    { HR_NOTIMPL, "Not implemented" },
};
static const char *mq_errtext(vb_i32 hr)
{
    for (size_t i = 0; i < sizeof errtexts / sizeof errtexts[0]; i++) if (errtexts[i].hr == hr) return errtexts[i].text;
    return "Generic error code.";
}
/* (mqoa.dll formats the text with FORMAT_MESSAGE_MAX_WIDTH_MASK: each line break, the last one too, a space) */
static vbs mq_desc(const char *text)
{
    char b[1024];
    int k = 0;
    for (const char *p = text; *p && k < (int)sizeof b - 3; p++) {
        if (p[0] == '\r' && p[1] == '\n') { b[k++] = ' '; p++; }
        else b[k++] = *p;
    }
    b[k++] = ' ';
    b[k] = 0;
    return vb_sfromutf8(b);
}
static void mq_raise(vb_i32 hr, const char *source)
{
    if (vb_errpend) return;
    vb_raise_full(hr, vb_sfromutf8(source), mq_desc(mq_errtext(hr)));
}

/* ---------------------------------------------------------------- small helpers */
static char *xstrdup(const char *s) { return s ? strdup(s) : 0; }
static void setstr(char **dst, const char *s) { free(*dst); *dst = xstrdup(s); }
static char *v2utf8(vbvar v)
{
    vbs s = vb_v2s(v);
    if (vb_errpend) return 0;
    const char *u = vb_stoutf8(s);
    return strdup(u ? u : "");
}
static vbvar ret_str(const char *s) { return vb_v_s(vb_sfromutf8(s ? s : "")); }
static vbvar retobj(vbobj o) { return vb_vtmp(vb_v_obj(o)); }
static int has(vb_i32 argc, vbvar *argv, int i) { return argc > i && !vb_ismissing(argv[i]); }
static int strieq(const char *a, const char *b) { return strcasecmp(a ? a : "", b ? b : "") == 0; }
static double now_unix(void) { struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts); return ts.tv_sec + ts.tv_nsec / 1e9; }
static double mono(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec + ts.tv_nsec / 1e9; }
static void nap(int ms) { struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L }; nanosleep(&ts, 0); }

/* a unix time as a Date of the computer's time zone (CreateTime, SentTime ...) */
static vbvar v_unixdate(double t)
{
    if (t <= 0) return vb_v_empty();
    time_t s = (time_t)t;
    struct tm tm;
    localtime_r(&s, &tm);
    /* days from 1899-12-30 of the local date */
    int y = tm.tm_year + 1900, m = tm.tm_mon + 1, d = tm.tm_mday;
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long days = (long)era * 146097 + (long)doe - 719468 + 25569;   /* 25569: 1970-01-01 as a Date */
    double frac = (tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec) / 86400.0;
    return vb_v_date((vb_date)days + frac);
}

static void guid_text(const unsigned char *b, char *out)
{
    sprintf(out, "{%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X}", b[3], b[2], b[1], b[0],
            b[5], b[4], b[7], b[6], b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
}
static int guid_parse(const char *s, unsigned char *b)
{
    unsigned v[16];
    if (!s) return 0;
    if (*s == '{') s++;
    if (sscanf(s, "%2x%2x%2x%2x-%2x%2x-%2x%2x-%2x%2x-%2x%2x%2x%2x%2x%2x", &v[3], &v[2], &v[1], &v[0], &v[5], &v[4],
               &v[7], &v[6], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13], &v[14], &v[15]) != 16) return 0;
    for (int i = 0; i < 16; i++) b[i] = (unsigned char)v[i];
    return 1;
}
static void random_bytes(unsigned char *b, int n)
{
    int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC), got = 0;
    if (fd >= 0) { got = (int)read(fd, b, (size_t)n); close(fd); }
    if (got != n) {
        unsigned long long x = (unsigned long long)now_unix() * 6364136223846793005ull ^ (unsigned long long)getpid();
        for (int i = 0; i < n; i++) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; b[i] = (unsigned char)(x >> 24); }
    }
}

/* a Byte array in a Variant */
static vbvar v_bytes(const unsigned char *p, int n)
{
    vbarr *a = vb_atmp();
    if (n > 0) {
        vb_adim(a, 1, VBA_PLAIN, 0, 1, 0, n - 1);
        memcpy(a->data, p, (size_t)n);
    } else vb_aempty(a, 1, VBA_PLAIN);
    return vb_v_arr(a, VT_UI1);
}
/* the bytes of a Byte array (or a String: its bytes) in a Variant; -1: neither */
static int bytes_of(vbvar v, unsigned char **out)
{
    *out = 0;
    if (v.vt == (VT_ARRAY | VT_UI1)) {
        vbarr *a = vb_v_arrptr(v);
        if (!a || vb_errpend) return -1;
        int n = a->nd ? a->n : 0;
        *out = malloc((size_t)(n ? n : 1));
        if (n) memcpy(*out, a->data, (size_t)n);
        return n;
    }
    return -1;
}

/* ---------------------------------------------------------------- the store */
static char root[3000];
static unsigned char machine_guid[16];
static char machine_guid_s[40];
static char machine_name[256];

static int mkdirs(const char *p)
{
    char b[4096];
    snprintf(b, sizeof b, "%s", p);
    for (char *q = b + 1; *q; q++)
        if (*q == '/') { *q = 0; mkdir(b, 0700); *q = '/'; }
    return mkdir(b, 0700) == 0 || errno == EEXIST ? 0 : -1;
}
static int file_lock(const char *path, int how)
{
    int fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (fd < 0) return -1;
    while (flock(fd, how) < 0) {
        if (errno == EINTR) continue;
        close(fd);
        return -1;
    }
    return fd;
}
static void file_unlock(int fd) { if (fd >= 0) { flock(fd, LOCK_UN); close(fd); } }
static char *read_file(const char *path, long *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = malloc((size_t)n + 1);
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = 0; }
    fclose(f);
    if (b) { b[n] = 0; if (size) *size = n; }
    return b;
}
static int write_file_atomic(const char *dir_tmp, const char *path, const void *p, size_t n, int sync)
{
    char tmp[4096];
    static unsigned ctr;
    snprintf(tmp, sizeof tmp, "%s/%d-%u.tmp", dir_tmp, (int)getpid(), ++ctr);
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (fd < 0) return -1;
    size_t w = 0;
    while (w < n) { ssize_t k = write(fd, (const char *)p + w, n - w); if (k <= 0) { close(fd); unlink(tmp); return -1; } w += (size_t)k; }
    if (sync) fsync(fd);
    close(fd);
    if (rename(tmp, path) < 0) { unlink(tmp); return -1; }
    return 0;
}

static void net_listen_kick(void);
static void net_kick(void);
static const char *mq_root(void)
{
    if (root[0]) return root;
    const char *e = getenv("LINBASIC_MSMQ_DIR");
    if (e && *e) snprintf(root, sizeof root, "%s", e);
    else {
        const char *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME");
        if (x && *x) snprintf(root, sizeof root, "%s/linbasic-studio/msmq", x);
        else snprintf(root, sizeof root, "%s/.local/share/linbasic-studio/msmq", h && *h ? h : "/tmp");
    }
    char q[3100];
    snprintf(q, sizeof q, "%s/q", root);
    mkdirs(q);
    /* the computer: its GUID, made once */
    char mp[3100], lp[3100];
    snprintf(mp, sizeof mp, "%s/machine", root);
    snprintf(lp, sizeof lp, "%s/lock", root);
    int lk = file_lock(lp, LOCK_EX);
    char *t = read_file(mp, 0);
    const char *g = t ? strstr(t, "guid=") : 0;
    if (!g || !guid_parse(g + 5, machine_guid)) {
        random_bytes(machine_guid, 16);
        machine_guid[7] = (unsigned char)((machine_guid[7] & 0x0F) | 0x40);
        machine_guid[8] = (unsigned char)((machine_guid[8] & 0x3F) | 0x80);
        char s[40], b[128];
        guid_text(machine_guid, s);
        int n = snprintf(b, sizeof b, "guid=%s\n", s);
        write_file_atomic(root, mp, b, (size_t)n, 1);
    }
    free(t);
    file_unlock(lk);
    guid_text(machine_guid, machine_guid_s);
    gethostname(machine_name, sizeof machine_name - 1);
    char *dot = strchr(machine_name, '.');
    if (dot) *dot = 0;
    net_listen_kick();                          /* (LINBASIC_MSMQ_LISTEN: msmqnet.inc) */
    return root;
}
static const char *mq_machine(void) { mq_root(); return machine_name; }
static int is_local_machine(const char *m)
{
    if (!m || !*m || !strcmp(m, ".")) return 1;
    mq_root();
    if (strieq(m, machine_name) || strieq(m, "localhost") || !strcmp(m, "127.0.0.1")) return 1;
    char full[300];
    if (!gethostname(full, sizeof full - 1) && strieq(m, full)) return 1;
    return 0;
}
/* a counter in a file of the store (under its own lock) */
static unsigned long long counter_next(const char *dir, const char *name)
{
    char p[4096], lp[4096];
    snprintf(p, sizeof p, "%s/%s", dir, name);
    snprintf(lp, sizeof lp, "%s/%s.lock", dir, name);
    int lk = file_lock(lp, LOCK_EX);
    char *t = read_file(p, 0);
    unsigned long long v = t ? strtoull(t, 0, 10) : 0;
    free(t);
    v++;
    char b[32];
    int n = snprintf(b, sizeof b, "%llu\n", v);
    write_file_atomic(dir, p, b, (size_t)n, 0);
    file_unlock(lk);
    return v;
}
/* the folder of a queue: its name in lower case, escaped */
static void queue_key(const char *name, char *out, int cap)
{
    int k = 0;
    for (const unsigned char *p = (const unsigned char *)name; *p && k < cap - 4; p++) {
        unsigned c = (unsigned)tolower(*p);
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-') out[k++] = (char)c;
        else k += snprintf(out + k, (size_t)(cap - k), "%%%02X", c);
    }
    out[k] = 0;
}
static void queue_dir(const char *key, char *out, int cap) { snprintf(out, (size_t)cap, "%s/q/%s", mq_root(), key); }

/* the properties of a queue */
typedef struct qprops {
    char *name, *label, *servicetype, *multicast;
    int transactional, journal, quota, basepriority, privlevel, authenticate, journalquota, worldreadable, number;
    double created, modified;
} qprops;
static void qprops_free(qprops *p) { free(p->name); free(p->label); free(p->servicetype); free(p->multicast); memset(p, 0, sizeof *p); }
static void qprops_default(qprops *p)
{
    memset(p, 0, sizeof *p);
    p->quota = -1; p->journalquota = -1; p->privlevel = 1;
}
static char *esc_line(const char *s)
{
    size_t n = strlen(s ? s : "");
    char *o = malloc(n * 2 + 1), *q = o;
    for (const char *p = s ? s : ""; *p; p++) {
        if (*p == '\\') { *q++ = '\\'; *q++ = '\\'; }
        else if (*p == '\n') { *q++ = '\\'; *q++ = 'n'; }
        else if (*p == '\r') { *q++ = '\\'; *q++ = 'r'; }
        else *q++ = *p;
    }
    *q = 0;
    return o;
}
static char *unesc_line(const char *s)
{
    char *o = malloc(strlen(s) + 1), *q = o;
    for (const char *p = s; *p; p++) {
        if (*p == '\\' && p[1]) { p++; *q++ = *p == 'n' ? '\n' : *p == 'r' ? '\r' : *p; }
        else *q++ = *p;
    }
    *q = 0;
    return o;
}
static int qprops_read(const char *qdir, qprops *p)
{
    char path[4096];
    snprintf(path, sizeof path, "%s/props", qdir);
    char *t = read_file(path, 0);
    qprops_default(p);
    if (!t) return -1;
    char *save = 0;
    for (char *line = strtok_r(t, "\n", &save); line; line = strtok_r(0, "\n", &save)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        const char *k = line, *v = eq + 1;
        if (!strcmp(k, "name")) setstr(&p->name, 0), p->name = unesc_line(v);
        else if (!strcmp(k, "label")) setstr(&p->label, 0), p->label = unesc_line(v);
        else if (!strcmp(k, "servicetype")) setstr(&p->servicetype, v);
        else if (!strcmp(k, "multicast")) setstr(&p->multicast, 0), p->multicast = unesc_line(v);
        else if (!strcmp(k, "transactional")) p->transactional = atoi(v);
        else if (!strcmp(k, "journal")) p->journal = atoi(v);
        else if (!strcmp(k, "quota")) p->quota = (int)strtol(v, 0, 10);
        else if (!strcmp(k, "basepriority")) p->basepriority = atoi(v);
        else if (!strcmp(k, "privlevel")) p->privlevel = atoi(v);
        else if (!strcmp(k, "authenticate")) p->authenticate = atoi(v);
        else if (!strcmp(k, "journalquota")) p->journalquota = (int)strtol(v, 0, 10);
        else if (!strcmp(k, "worldreadable")) p->worldreadable = atoi(v);
        else if (!strcmp(k, "number")) p->number = atoi(v);
        else if (!strcmp(k, "created")) p->created = atof(v);
        else if (!strcmp(k, "modified")) p->modified = atof(v);
    }
    free(t);
    return 0;
}
static int qprops_write(const char *qdir, const qprops *p)
{
    char *n = esc_line(p->name), *l = esc_line(p->label), *mc = esc_line(p->multicast);
    char b[8192];
    int len = snprintf(b, sizeof b, "name=%s\nlabel=%s\nservicetype=%s\nmulticast=%s\ntransactional=%d\njournal=%d\n"
                       "quota=%d\nbasepriority=%d\nprivlevel=%d\nauthenticate=%d\njournalquota=%d\nworldreadable=%d\n"
                       "number=%d\ncreated=%.3f\nmodified=%.3f\n", n, l, p->servicetype ? p->servicetype : "", mc,
                       p->transactional, p->journal, p->quota, p->basepriority, p->privlevel, p->authenticate,
                       p->journalquota, p->worldreadable, p->number, p->created, p->modified);
    free(n); free(l); free(mc);
    char path[4096], tmp[4096];
    snprintf(path, sizeof path, "%s/props", qdir);
    snprintf(tmp, sizeof tmp, "%s/tmp", qdir);
    return write_file_atomic(tmp, path, b, (size_t)(len < (int)sizeof b ? len : (int)sizeof b - 1), 1);
}

/* ---------------------------------------------------------------- a message */
typedef struct mqmsg {
    int cls, prio, delivery, ack, journal, trace, privlevel, authlevel, hashalg, encalg, senderidtype, msgclass;
    vb_i32 appspecific, maxreach, maxrecv;
    unsigned char id[20], corr[20], txid[20];
    int has_id, has_corr, has_txid, first_tx, last_tx, received;
    double senttime, arrivedtime;
    char *label, *resp, *admin, *dest, *xactstatus;   /* UTF-8; format names */
    int bodyvt, nbody;
    unsigned char *body;
    unsigned char *ext; int next;
    unsigned char srcguid[16]; int has_src;
    unsigned long long lookup;
} mqmsg;
static void msg_init(mqmsg *m)
{
    memset(m, 0, sizeof *m);
    m->cls = -1; m->msgclass = -1; m->prio = 3; m->maxreach = MQ_INFINITE; m->maxrecv = MQ_INFINITE;
    m->hashalg = 0x800E; m->encalg = 0x6801; m->senderidtype = 1; m->bodyvt = VT_ARRAY | VT_UI1;
}
static void msg_free(mqmsg *m)
{
    free(m->label); free(m->resp); free(m->admin); free(m->dest); free(m->xactstatus); free(m->body); free(m->ext);
    memset(m, 0, sizeof *m);
}
static void msg_copy(mqmsg *d, const mqmsg *s)
{
    *d = *s;
    d->label = xstrdup(s->label); d->resp = xstrdup(s->resp); d->admin = xstrdup(s->admin); d->dest = xstrdup(s->dest);
    d->xactstatus = xstrdup(s->xactstatus);
    d->body = 0; d->ext = 0;
    if (s->nbody) { d->body = malloc((size_t)s->nbody); memcpy(d->body, s->body, (size_t)s->nbody); }
    if (s->next) { d->ext = malloc((size_t)s->next); memcpy(d->ext, s->ext, (size_t)s->next); }
}

/* the file of a message: "LBMQ", u32 1, then (u16 id, u32 size, bytes) ... */
typedef struct buf { unsigned char *p; size_t n, cap; } buf;
static void bput(buf *b, const void *p, size_t n)
{
    if (b->n + n > b->cap) { b->cap = (b->n + n) * 2 + 256; b->p = realloc(b->p, b->cap); }
    memcpy(b->p + b->n, p, n); b->n += n;
}
static void tput(buf *b, int id, const void *p, size_t n)
{
    unsigned short i = (unsigned short)id; unsigned int sz = (unsigned int)n;
    bput(b, &i, 2); bput(b, &sz, 4); if (n) bput(b, p, n);
}
static void tint(buf *b, int id, long long v) { tput(b, id, &v, 8); }
static void tstr(buf *b, int id, const char *s) { if (s) tput(b, id, s, strlen(s)); }
enum { P_CLS = 1, P_PRIO, P_DELIV, P_ACK, P_JOURNAL, P_TRACE, P_PRIV, P_AUTH, P_HASH, P_ENC, P_SIDTYPE, P_MSGCLASS,
       P_APP, P_REACH, P_RECV, P_ID, P_CORR, P_TXID, P_FIRST, P_LAST, P_SENT, P_ARRIVED, P_LABEL, P_RESP, P_ADMIN,
       P_DEST, P_XSTAT, P_BODYVT, P_BODY, P_EXT, P_SRC, P_LOOKUP };
static buf msg_serialize(const mqmsg *m)
{
    buf b = { 0, 0, 0 };
    bput(&b, "LBMQ", 4);
    unsigned int ver = 1;
    bput(&b, &ver, 4);
    tint(&b, P_CLS, m->cls); tint(&b, P_PRIO, m->prio); tint(&b, P_DELIV, m->delivery); tint(&b, P_ACK, m->ack);
    tint(&b, P_JOURNAL, m->journal); tint(&b, P_TRACE, m->trace); tint(&b, P_PRIV, m->privlevel);
    tint(&b, P_AUTH, m->authlevel); tint(&b, P_HASH, m->hashalg); tint(&b, P_ENC, m->encalg);
    tint(&b, P_SIDTYPE, m->senderidtype); tint(&b, P_MSGCLASS, m->msgclass); tint(&b, P_APP, m->appspecific);
    tint(&b, P_REACH, m->maxreach); tint(&b, P_RECV, m->maxrecv);
    if (m->has_id) tput(&b, P_ID, m->id, 20);
    if (m->has_corr) tput(&b, P_CORR, m->corr, 20);
    if (m->has_txid) tput(&b, P_TXID, m->txid, 20);
    tint(&b, P_FIRST, m->first_tx); tint(&b, P_LAST, m->last_tx);
    tput(&b, P_SENT, &m->senttime, 8); tput(&b, P_ARRIVED, &m->arrivedtime, 8);
    tstr(&b, P_LABEL, m->label); tstr(&b, P_RESP, m->resp); tstr(&b, P_ADMIN, m->admin); tstr(&b, P_DEST, m->dest);
    tstr(&b, P_XSTAT, m->xactstatus);
    tint(&b, P_BODYVT, m->bodyvt);
    tput(&b, P_BODY, m->body, (size_t)m->nbody);
    if (m->next) tput(&b, P_EXT, m->ext, (size_t)m->next);
    if (m->has_src) tput(&b, P_SRC, m->srcguid, 16);
    tint(&b, P_LOOKUP, (long long)m->lookup);
    return b;
}
static int msg_parse(const unsigned char *p, long n, mqmsg *m)
{
    msg_init(m);
    if (n < 8 || memcmp(p, "LBMQ", 4)) return -1;
    long at = 8;
    while (at + 6 <= n) {
        unsigned short id; unsigned int sz;
        memcpy(&id, p + at, 2); memcpy(&sz, p + at + 2, 4);
        at += 6;
        if (at + (long)sz > n) return -1;
        const unsigned char *v = p + at;
        long long iv = 0;
        if (sz == 8) memcpy(&iv, v, 8);
        char *s = 0;
#define STR() (s = malloc(sz + 1), memcpy(s, v, sz), s[sz] = 0, s)
        switch (id) {
        case P_CLS: m->cls = (int)iv; break;
        case P_PRIO: m->prio = (int)iv; break;
        case P_DELIV: m->delivery = (int)iv; break;
        case P_ACK: m->ack = (int)iv; break;
        case P_JOURNAL: m->journal = (int)iv; break;
        case P_TRACE: m->trace = (int)iv; break;
        case P_PRIV: m->privlevel = (int)iv; break;
        case P_AUTH: m->authlevel = (int)iv; break;
        case P_HASH: m->hashalg = (int)iv; break;
        case P_ENC: m->encalg = (int)iv; break;
        case P_SIDTYPE: m->senderidtype = (int)iv; break;
        case P_MSGCLASS: m->msgclass = (int)iv; break;
        case P_APP: m->appspecific = (vb_i32)iv; break;
        case P_REACH: m->maxreach = (vb_i32)iv; break;
        case P_RECV: m->maxrecv = (vb_i32)iv; break;
        case P_ID: if (sz == 20) { memcpy(m->id, v, 20); m->has_id = 1; } break;
        case P_CORR: if (sz == 20) { memcpy(m->corr, v, 20); m->has_corr = 1; } break;
        case P_TXID: if (sz == 20) { memcpy(m->txid, v, 20); m->has_txid = 1; } break;
        case P_FIRST: m->first_tx = (int)iv; break;
        case P_LAST: m->last_tx = (int)iv; break;
        case P_SENT: if (sz == 8) memcpy(&m->senttime, v, 8); break;
        case P_ARRIVED: if (sz == 8) memcpy(&m->arrivedtime, v, 8); break;
        case P_LABEL: free(m->label); m->label = STR(); break;
        case P_RESP: free(m->resp); m->resp = STR(); break;
        case P_ADMIN: free(m->admin); m->admin = STR(); break;
        case P_DEST: free(m->dest); m->dest = STR(); break;
        case P_XSTAT: free(m->xactstatus); m->xactstatus = STR(); break;
        case P_BODYVT: m->bodyvt = (int)iv; break;
        case P_BODY: free(m->body); m->body = malloc(sz ? sz : 1); memcpy(m->body, v, sz); m->nbody = (int)sz; break;
        case P_EXT: free(m->ext); m->ext = malloc(sz ? sz : 1); memcpy(m->ext, v, sz); m->next = (int)sz; break;
        case P_SRC: if (sz == 16) { memcpy(m->srcguid, v, 16); m->has_src = 1; } break;
        case P_LOOKUP: m->lookup = (unsigned long long)iv; break;
        }
#undef STR
        at += sz;
    }
    return 0;
}
static int msg_read(const char *path, mqmsg *m)
{
    long n = 0;
    char *p = read_file(path, &n);
    if (!p) return -1;
    int r = msg_parse((unsigned char *)p, n, m);
    free(p);
    return r;
}

/* ---------------------------------------------------------------- a box of messages (a queue, its journal, a queue
 * of the computer): the folders m/ t/ h/ tmp/ and its lock */
static void box_ensure(const char *dir)
{
    char p[4096];
    mkdirs(dir);
    const char *sub[] = { "m", "t", "h", "tmp" };
    for (int i = 0; i < 4; i++) { snprintf(p, sizeof p, "%s/%s", dir, sub[i]); mkdir(p, 0700); }
}
static int box_lock(const char *dir)
{
    char p[4096];
    snprintf(p, sizeof p, "%s/lock", dir);
    return file_lock(p, LOCK_EX);
}
static int cmpstr(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
static int box_names(const char *dir, const char *sub, char ***out)
{
    char p[4096];
    snprintf(p, sizeof p, "%s/%s", dir, sub);
    DIR *d = opendir(p);
    *out = 0;
    if (!d) return 0;
    int n = 0, cap = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        size_t l = strlen(e->d_name);
        if (e->d_name[0] == '.' || l < 5 || strcmp(e->d_name + l - 4, ".msg")) continue;
        if (n == cap) { cap = cap ? cap * 2 : 32; *out = realloc(*out, sizeof(char *) * (size_t)cap); }
        (*out)[n++] = strdup(e->d_name);
    }
    closedir(d);
    if (n) qsort(*out, (size_t)n, sizeof(char *), cmpstr);
    return n;
}
static void names_free(char **v, int n) { for (int i = 0; i < n; i++) free(v[i]); free(v); }
/* the name of a message in m/: the order of the queue */
static void msg_name(char *out, int prio, unsigned long long seq, unsigned expire)
{
    if (prio < 0) prio = 0;
    if (prio > 7) prio = 7;
    sprintf(out, "%c%016llx%08x.msg", '0' + (7 - prio), seq, expire);
}
static unsigned name_expire(const char *n) { return (unsigned)strtoul(n + 17, 0, 16); }
/* a message into the box (the caller holds its lock); its name in name_out */
static int box_put_x(const char *dir, mqmsg *m, char *name_out, int can_expire)
{
    unsigned long long seq = counter_next(dir, "seq");
    m->lookup = seq;
    unsigned expire = 0;
    if (can_expire && m->maxrecv != MQ_INFINITE && m->maxrecv >= 0) expire = (unsigned)(m->senttime + m->maxrecv);
    char name[64], path[4400], tmp[4400];
    msg_name(name, m->prio, seq, expire);
    snprintf(path, sizeof path, "%s/m/%s", dir, name);
    snprintf(tmp, sizeof tmp, "%s/tmp", dir);
    buf b = msg_serialize(m);
    int r = write_file_atomic(tmp, path, b.p, b.n, m->delivery == 1);
    free(b.p);
    if (name_out) strcpy(name_out, name);
    return r;
}
/* (only a queue's own messages expire: not those of a journal or of the queues of the computer) */
static int box_put(const char *dir, mqmsg *m, char *name_out)
{
    size_t l = strlen(dir);
    int journal = l > 8 && !strcmp(dir + l - 8, "/journal");
    const char *base = strrchr(dir, '/');
    int machine = base && base[1] == '.';
    return box_put_x(dir, m, name_out, !journal && !machine);
}

/* ---------------------------------------------------------------- where a queue is: a path name or a format name */
enum { QT_NONE, QT_QUEUE, QT_QJOURNAL, QT_MJOURNAL, QT_DEADLETTER, QT_DEADXACT, QT_REMOTE };
typedef struct qtarget {
    int kind;
    char key[700];          /* the folder of the queue (QT_QUEUE, QT_QJOURNAL) */
    char box[3600];         /* the folder of its messages */
    char qdir[3600];        /* the folder of the queue (its props) */
    char name[400];         /* the queue's name as written */
    char machine[260];
    char fmt[1400];         /* a remote queue: its format name */
} qtarget;

static int split3(const char *path, char *machine, char *mid, char *name)
{
    const char *a = strchr(path, '\\');
    if (!a) return 1;
    const char *b = strchr(a + 1, '\\');
    snprintf(machine, 260, "%.*s", (int)(a - path), path);
    if (!b) { mid[0] = 0; snprintf(name, 400, "%s", a + 1); return 2; }
    snprintf(mid, 260, "%.*s", (int)(b - a - 1), a + 1);
    snprintf(name, 400, "%s", b + 1);
    return 3;
}
static void target_local(qtarget *t, int kind, const char *name)
{
    t->kind = kind;
    snprintf(t->name, sizeof t->name, "%s", name);
    queue_key(name, t->key, sizeof t->key);
    queue_dir(t->key, t->qdir, sizeof t->qdir);
    if (kind == QT_QJOURNAL) snprintf(t->box, sizeof t->box, "%s/journal", t->qdir);
    else snprintf(t->box, sizeof t->box, "%s", t->qdir);
}
static void target_machine(qtarget *t, int kind)
{
    t->kind = kind;
    const char *k = kind == QT_MJOURNAL ? ".journal" : kind == QT_DEADLETTER ? ".deadletter" : ".deadxact";
    snprintf(t->key, sizeof t->key, "%s", k);
    queue_dir(k, t->qdir, sizeof t->qdir);
    snprintf(t->box, sizeof t->box, "%s", t->qdir);
    box_ensure(t->box);
}
/* a private queue of this computer by its number (PRIVATE=guid\number) */
static int find_by_number(int number, char *name, int cap)
{
    char d[3200];
    snprintf(d, sizeof d, "%s/q", mq_root());
    DIR *dd = opendir(d);
    if (!dd) return 0;
    struct dirent *e;
    int found = 0;
    while (!found && (e = readdir(dd))) {
        if (e->d_name[0] == '.') continue;
        char qd[3600];
        snprintf(qd, sizeof qd, "%s/%s", d, e->d_name);
        qprops p;
        if (!qprops_read(qd, &p) && p.number == number && p.name) { snprintf(name, (size_t)cap, "%s", p.name); found = 1; }
        qprops_free(&p);
    }
    closedir(dd);
    return found;
}
/* 0, or the HRESULT of a path name / format name that names no queue */
static vb_i32 resolve_path(const char *path, qtarget *t, int create)
{
    char machine[260], mid[260], name[400];
    memset(t, 0, sizeof *t);
    int n = split3(path, machine, mid, name);
    if (n == 1 || !*machine) return E_PATHNAME;
    if (n == 2) {                                   /* a public queue: not on a computer of a workgroup */
        if (!*name || strchr(name, '\\')) return E_PATHNAME;
        return E_WORKGROUP;
    }
    if (!strieq(mid, "private$") || !*name || strchr(name, '\\')) return E_PATHNAME;
    snprintf(t->machine, sizeof t->machine, "%s", machine);
    if (!is_local_machine(machine)) {
        if (create) return E_WORKGROUP;
        t->kind = QT_REMOTE;
        snprintf(t->name, sizeof t->name, "%s", name);
        snprintf(t->fmt, sizeof t->fmt, "DIRECT=OS:%s\\private$\\%s", machine, name);
        return 0;
    }
    target_local(t, QT_QUEUE, name);
    return 0;
}
static vb_i32 resolve_format(const char *fmt, qtarget *t)
{
    memset(t, 0, sizeof *t);
    char f[1400];
    snprintf(f, sizeof f, "%s", fmt);
    int journal = 0;
    char *semi = strchr(f, ';');
    char suffix[64] = "";
    if (semi) { snprintf(suffix, sizeof suffix, "%s", semi + 1); *semi = 0; }
    if (!strncasecmp(f, "MACHINE=", 8)) {
        unsigned char g[16];
        const char *gs = f + 8;
        mq_root();
        if (*gs == '{' || strlen(gs) != 36 || !guid_parse(gs, g)) return E_FORMATNAME;
        if (memcmp(g, machine_guid, 16)) return E_QNOTFOUND;
        if (strieq(suffix, "JOURNAL")) target_machine(t, QT_MJOURNAL);
        else if (strieq(suffix, "DEADLETTER")) target_machine(t, QT_DEADLETTER);
        else if (strieq(suffix, "DEADXACT")) target_machine(t, QT_DEADXACT);
        else return E_FORMATNAME;
        return 0;
    }
    if (*suffix) {
        if (!strieq(suffix, "JOURNAL")) return E_FORMATNAME;
        journal = 1;
    }
    if (!strncasecmp(f, "PRIVATE=", 8)) {
        char *bs = strchr(f + 8, '\\');
        unsigned char g[16];
        if (!bs) return E_FORMATNAME;
        *bs = 0;
        if (!guid_parse(f + 8, g)) return E_FORMATNAME;
        mq_root();
        if (memcmp(g, machine_guid, 16)) { t->kind = QT_REMOTE; snprintf(t->fmt, sizeof t->fmt, "%s", fmt); return 0; }
        char name[400];
        if (!find_by_number((int)strtol(bs + 1, 0, 16), name, sizeof name)) return E_QNOTFOUND;
        target_local(t, journal ? QT_QJOURNAL : QT_QUEUE, name);
        return 0;
    }
    if (!strncasecmp(f, "DIRECT=", 7)) {
        const char *r = f + 7, *colon = strchr(r, ':');
        if (!colon) return E_FORMATNAME;
        char proto[16];
        snprintf(proto, sizeof proto, "%.*s", (int)(colon - r), r);
        if (!strieq(proto, "OS") && !strieq(proto, "TCP") && !strieq(proto, "HTTP") && !strieq(proto, "HTTPS"))
            return E_FORMATNAME;
        char machine[260], mid[260], name[400];
        int n = split3(colon + 1, machine, mid, name);
        if (n < 2 || !*machine) return E_FORMATNAME;
        if (strieq(proto, "HTTP") || strieq(proto, "HTTPS")) { t->kind = QT_REMOTE; snprintf(t->fmt, sizeof t->fmt, "%s", fmt); return 0; }
        snprintf(t->machine, sizeof t->machine, "%s", machine);
        if (!is_local_machine(machine)) { t->kind = QT_REMOTE; snprintf(t->name, sizeof t->name, "%s", name); snprintf(t->fmt, sizeof t->fmt, "%s", fmt); return 0; }
        if (n == 2) return E_QNOTFOUND;             /* a public queue of this computer: none in a workgroup */
        if (!strieq(mid, "private$") || !*name) return E_FORMATNAME;
        target_local(t, journal ? QT_QJOURNAL : QT_QUEUE, name);
        return 0;
    }
    return E_FORMATNAME;                            /* PUBLIC= (no directory service), anything else */
}
static int target_exists(const qtarget *t)
{
    if (t->kind == QT_QUEUE || t->kind == QT_QJOURNAL) {
        char p[4096];
        snprintf(p, sizeof p, "%s/props", t->qdir);
        return access(p, F_OK) == 0;
    }
    return t->kind != QT_NONE;
}

/* ---------------------------------------------------------------- sending into a box */
static unsigned long long msgid_next(void) { return counter_next(mq_root(), "msgseq"); }
static void new_msgid(unsigned char *id)
{
    unsigned long long n = msgid_next();
    memcpy(id, machine_guid, 16);
    unsigned int v = (unsigned int)n;
    memcpy(id + 16, &v, 4);
}
static int deliver_box(const char *box, mqmsg *m)
{
    box_ensure(box);
    int lk = box_lock(box);
    int r = box_put(box, m, 0);
    file_unlock(lk);
    return r;
}
/* an acknowledgement (or a negative one) of m into its administration queue */
static void send_ack(const mqmsg *m, int cls, int with_body)
{
    if (!m->admin || !*m->admin) return;
    qtarget t;
    if (resolve_format(m->admin, &t)) return;
    if (t.kind == QT_REMOTE) {                  /* (Phase 67 part 2: the admin queue of another computer) */
        char k[700];
        queue_key(t.fmt, k, sizeof k);
        snprintf(t.box, sizeof t.box, "%s/q/.out/%s", mq_root(), k);
    } else if (t.kind != QT_QUEUE || !target_exists(&t)) return;
    mqmsg a;
    msg_init(&a);
    a.cls = cls; a.msgclass = cls; a.prio = m->prio; a.received = 0;
    a.label = xstrdup(m->label);
    memcpy(a.corr, m->id, 20); a.has_corr = 1;
    new_msgid(a.id); a.has_id = 1;
    memcpy(a.srcguid, machine_guid, 16); a.has_src = 1;
    a.senttime = a.arrivedtime = now_unix();
    a.resp = xstrdup(m->dest);
    a.dest = xstrdup(m->admin);
    a.senderidtype = 0;
    if (with_body && m->nbody) { a.bodyvt = m->bodyvt; a.body = malloc((size_t)m->nbody); memcpy(a.body, m->body, (size_t)m->nbody); a.nbody = m->nbody; }
    deliver_box(t.box, &a);
    msg_free(&a);
    if (t.kind == QT_REMOTE) net_kick();
}
/* m did not reach its receiver in time: the dead-letter queue (MQMSG_DEADLETTER), a negative acknowledgement */
static void msg_expired(mqmsg *m)
{
    if (m->journal & 1) {
        qtarget d;
        target_machine(&d, m->has_txid && memcmp(m->txid, "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0", 20) ? QT_DEADXACT : QT_DEADLETTER);
        mqmsg c;
        msg_copy(&c, m);
        c.cls = 0xC002;
        memset(c.corr, 0, 20); c.has_corr = 1;
        deliver_box(d.box, &c);
        msg_free(&c);
    }
    if (m->ack & 8) send_ack(m, 0xC002, 1);
}
/* a process gone with a transaction open: what it sent goes, what it received comes back (the caller holds the lock) */
static int pid_alive(int pid) { return pid > 0 && (kill(pid, 0) == 0 || errno == EPERM); }
static void box_recover(const char *box)
{
    const char *subs[] = { "t", "h" };
    for (int s = 0; s < 2; s++) {
        char d[4096];
        snprintf(d, sizeof d, "%s/%s", box, subs[s]);
        DIR *dd = opendir(d);
        if (!dd) continue;
        struct dirent *e;
        while ((e = readdir(dd))) {
            if (e->d_name[0] == '.') continue;
            int pid = atoi(e->d_name);
            if (pid_alive(pid)) continue;
            char p[4400], q[4400];
            snprintf(p, sizeof p, "%s/%s", d, e->d_name);
            const char *dash = strchr(e->d_name, '-');
            if (s == 0 || !dash) unlink(p);
            else { snprintf(q, sizeof q, "%s/m/%s", box, dash + 1); rename(p, q); }
        }
        closedir(dd);
    }
}
/* the expired messages of a queue go (the caller holds the lock) */
static void box_expire(const char *box, int is_queue)
{
    char **v;
    int n = box_names(box, "m", &v);
    unsigned now = (unsigned)now_unix();
    for (int i = 0; i < n; i++) {
        unsigned ex = name_expire(v[i]);
        if (!ex || ex > now) continue;
        char p[4400];
        snprintf(p, sizeof p, "%s/m/%s", box, v[i]);
        mqmsg m;
        int ok = msg_read(p, &m) == 0;
        unlink(p);
        if (ok && is_queue) msg_expired(&m);
        if (ok) msg_free(&m);
    }
    names_free(v, n);
}

/* ---------------------------------------------------------------- other computers: MS-MQQB (Phase 67 part 2) */
#include "msmqnet.inc"

/* ---------------------------------------------------------------- transactions */
enum { OP_SEND, OP_RECV };
typedef struct mqop { int kind; char box[3600]; char file[200]; char qdir[3600]; int qjournal; } mqop;
typedef struct mqtx {
    int state;                  /* 0 active, 1 committed, 2 aborted */
    char ids[48];               /* <pid>.<n>: the names of its files */
    unsigned char id[20];       /* TransactionId of its messages */
    mqop *ops; int nops;
    void *mts;                  /* the transaction of COM+ it belongs to (MQ_MTS_TRANSACTION), or 0 */
    int refs;
} mqtx;
static unsigned tx_counter;
static mqtx *tx_new_mq(void)
{
    mqtx *t = calloc(1, sizeof *t);
    t->refs = 1;
    snprintf(t->ids, sizeof t->ids, "%d.%u", (int)getpid(), ++tx_counter);
    mq_root();
    memcpy(t->id, machine_guid, 16);
    unsigned int v = (unsigned int)counter_next(mq_root(), "txseq");
    memcpy(t->id + 16, &v, 4);
    return t;
}
static void tx_addop(mqtx *t, int kind, const char *box, const char *file, const char *qdir, int qjournal)
{
    t->ops = realloc(t->ops, sizeof *t->ops * (size_t)(t->nops + 1));
    mqop *o = &t->ops[t->nops++];
    memset(o, 0, sizeof *o);
    o->kind = kind;
    snprintf(o->box, sizeof o->box, "%s", box);
    snprintf(o->file, sizeof o->file, "%s", file);
    snprintf(o->qdir, sizeof o->qdir, "%s", qdir ? qdir : "");
    o->qjournal = qjournal;
}
static void after_receive(mqmsg *m, const char *qdir, int qjournal);
static void tx_commit_mq(mqtx *t)
{
    int remote = 0;
    for (int i = 0; i < t->nops; i++) {
        mqop *o = &t->ops[i];
        char p[4400];
        if (o->kind == OP_SEND) {
            int first = 1, last = 1;
            for (int j = 0; j < t->nops; j++)
                if (j != i && t->ops[j].kind == OP_SEND && !strcmp(t->ops[j].box, o->box)) { if (j < i) first = 0; else last = 0; }
            snprintf(p, sizeof p, "%s/t/%s", o->box, o->file);
            mqmsg m;
            if (msg_read(p, &m) == 0) {
                memcpy(m.txid, t->id, 20); m.has_txid = 1;
                m.first_tx = first; m.last_tx = last;
                m.senttime = m.arrivedtime = now_unix();
                int lk = box_lock(o->box);
                box_put(o->box, &m, 0);
                unlink(p);
                file_unlock(lk);
                if (strstr(o->box, "/q/.out/")) remote = 1;     /* (another computer's queue: acknowledged there) */
                else if (m.ack & 1) send_ack(&m, 2, 0);
                msg_free(&m);
            } else unlink(p);
        } else {
            snprintf(p, sizeof p, "%s/h/%s", o->box, o->file);
            mqmsg m;
            int ok = msg_read(p, &m) == 0;
            unlink(p);
            if (ok) { if (*o->qdir) after_receive(&m, o->qdir, o->qjournal); msg_free(&m); }
        }
    }
    if (remote) net_kick();
    free(t->ops); t->ops = 0; t->nops = 0;
    t->state = 1;
}
static void tx_abort_mq(mqtx *t)
{
    for (int i = t->nops - 1; i >= 0; i--) {
        mqop *o = &t->ops[i];
        char p[4400], q[4400];
        if (o->kind == OP_SEND) { snprintf(p, sizeof p, "%s/t/%s", o->box, o->file); unlink(p); }
        else {
            const char *dash = strchr(o->file, '-');
            snprintf(p, sizeof p, "%s/h/%s", o->box, o->file);
            snprintf(q, sizeof q, "%s/m/%s", o->box, dash ? dash + 1 : o->file);
            int lk = box_lock(o->box);
            rename(p, q);
            file_unlock(lk);
        }
    }
    free(t->ops); t->ops = 0; t->nops = 0;
    t->state = 2;
}
static void tx_unref_mq(mqtx *t)
{
    if (t && --t->refs <= 0) {
        if (t->state == 0) tx_abort_mq(t);
        free(t->ops);
        free(t);
    }
}
/* MQ_MTS_TRANSACTION: the transaction of COM+ the code runs in (runtime/mts.c), with the queues as one of its
   resource managers */
static int rm_prepare(void *rm, char *err, int cap) { (void)rm; (void)err; (void)cap; return 0; }
static mqtx *mts_tx[16];
static void mts_forget(mqtx *t) { for (int i = 0; i < 16; i++) if (mts_tx[i] == t) mts_tx[i] = 0; }
static void rm_commit(void *rm) { mqtx *t = rm; mts_forget(t); t->mts = 0; tx_commit_mq(t); tx_unref_mq(t); }
static void rm_abort(void *rm) { mqtx *t = rm; mts_forget(t); t->mts = 0; tx_abort_mq(t); tx_unref_mq(t); }
static const vb_rm_ops mq_rm = { rm_prepare, rm_commit, rm_abort, 0, 0 };
static mqtx *tx_of_mts(void)
{
    void *cur = vb_mts_tx_current();
    if (!cur) return 0;
    for (int i = 0; i < 16; i++) if (mts_tx[i] && mts_tx[i]->mts == cur && mts_tx[i]->state == 0) return mts_tx[i];
    mqtx *t = tx_new_mq();
    t->mts = cur;
    if (vb_mts_tx_enlist(cur, &mq_rm, t)) { tx_unref_mq(t); return 0; }
    for (int i = 0; i < 16; i++) if (!mts_tx[i]) { mts_tx[i] = t; break; }
    return t;
}

/* ---------------------------------------------------------------- what follows a receive (not in a transaction, or
 * its commit): the journal of the queue, a positive acknowledgement */
static void after_receive(mqmsg *m, const char *qdir, int qjournal)
{
    if (qjournal && qdir && *qdir) {
        char jb[4096];
        snprintf(jb, sizeof jb, "%s/journal", qdir);
        mqmsg c;
        msg_copy(&c, m);
        deliver_box(jb, &c);
        msg_free(&c);
    }
    if (m->ack & 2) send_ack(m, 0x4000, 0);
}

/* ================================================================ the classes */
#define M(fn) static vbvar fn(vbobj self, vb_i32 argc, vbvar *argv)
#define UNUSED (void)argc; (void)argv
#define LETV (argv[argc - 1])
typedef struct oqi {
    vbobjh h;
    char *path, *fmt, *label, *stype, *mcast;
    int journal, quota, jquota, privlevel, auth, basep, trans, wr, inited;
    double ctime, mtime;
} oqi;
typedef struct cursor { int state; char key[64]; } cursor;   /* 0 not set, 1 at key, 2 after key (ReceiveCurrent) */
typedef struct oq {
    vbobjh h;
    vbobj qinfo;
    qtarget t;
    char fmt[1400];
    int access, share, open, rfd, qtrans, qjournal;
    vb_i32 handle;
    cursor cur;
    int armed, evcursor;
    vbobj ev;
    double deadline;            /* mono(); 0: none */
} oq;
typedef struct om { vbobjh h; mqmsg m; vbobj resp, admin; int got_dest; } om;
typedef struct oplain { vbobjh h; } oplain;
typedef struct otx { vbobjh h; mqtx *tx; } otx;
typedef struct oapp { vbobjh h; char *machine; } oapp;
typedef struct omgmt { vbobjh h; int inited; qtarget t; char fmt[1400]; } omgmt;
typedef struct odest { vbobjh h; char *path, *fmt; vbobj q; } odest;
static const vb_class cls_qinfo, cls_queue, cls_msg, cls_event, cls_tx, cls_disp, cls_cdisp, cls_app, cls_query,
                      cls_qinfos, cls_mgmt, cls_dest, cls_nocreate;
static vb_i32 handle_ctr = 0x2C0;

/* ---------------------------------------------------------------- MSMQQueueInfo */
#define QI ((oqi *)vb_oid(self))
static const char *S_QI = "MSMQQueueInfo";
static void qi_clear(vbobj o)
{
    oqi *q = (oqi *)o;
    free(q->path); free(q->fmt); free(q->label); free(q->stype); free(q->mcast);
    q->path = q->fmt = q->label = q->stype = q->mcast = 0;
}
static void qi_init(vbobj o) { oqi *q = (oqi *)o; q->quota = -1; q->jquota = -1; q->privlevel = 1; }
static void qi_reset_props(oqi *q)
{
    setstr(&q->label, 0); q->journal = 0; q->quota = -1; q->jquota = -1; q->privlevel = 1; q->auth = 0; q->basep = 0;
    q->trans = 0; q->wr = 0; q->ctime = q->mtime = 0; q->inited = 0;
}
/* DIRECT=OS:MACHINE\rest of a path name ("." -> this computer's name), as MSMQ makes the format name */
static void fmt_of_path(const char *path, char *out, int cap)
{
    const char *bs = strchr(path, '\\');
    char machine[260];
    snprintf(machine, sizeof machine, "%.*s", bs ? (int)(bs - path) : (int)strlen(path), path);
    if (!strcmp(machine, ".")) snprintf(machine, sizeof machine, "%s", mq_machine());
    snprintf(out, (size_t)cap, "DIRECT=OS:%s%s", machine, bs ? bs : "");
}
/* the queue of the object: its format name, else its path name */
static vb_i32 qi_target(oqi *q, qtarget *t, int create)
{
    if (q->fmt && *q->fmt) return resolve_format(q->fmt, t);
    if (q->path && *q->path) return resolve_path(q->path, t, create);
    return HR_INVALIDARG;
}
static void qi_fill(oqi *q, const qprops *p)
{
    setstr(&q->label, p->label ? p->label : "");
    setstr(&q->stype, p->servicetype);
    setstr(&q->mcast, p->multicast);
    q->trans = p->transactional; q->journal = p->journal; q->quota = p->quota; q->basep = p->basepriority;
    q->privlevel = p->privlevel; q->auth = p->authenticate; q->jquota = p->journalquota; q->wr = p->worldreadable;
    q->ctime = p->created; q->mtime = p->modified; q->inited = 1;
}
static vb_i32 qi_refresh(oqi *q)
{
    qtarget t;
    vb_i32 hr = qi_target(q, &t, 0);
    if (hr) return hr;
    if (t.kind == QT_QJOURNAL || t.kind == QT_MJOURNAL || t.kind == QT_DEADLETTER || t.kind == QT_DEADXACT) return E_FMTOP;
    if (t.kind == QT_REMOTE) return E_REMOTE;
    qprops p;
    if (!target_exists(&t) || qprops_read(t.qdir, &p)) return E_QNOTFOUND;
    char given[1400] = "";
    if (q->path && *q->path) snprintf(given, sizeof given, "%s", q->path);
    char np[800];
    snprintf(np, sizeof np, "%s\\private$\\%s", mq_machine(), p.name ? p.name : t.name);
    if ((!q->fmt || !*q->fmt) && *given) { char f[1400]; fmt_of_path(given, f, sizeof f); setstr(&q->fmt, f); }
    setstr(&q->path, np);
    qi_fill(q, &p);
    qprops_free(&p);
    return 0;
}
static int qi_ensure(oqi *q) { if (q->inited) return 1; vb_i32 hr = qi_refresh(q); if (hr) { mq_raise(hr, S_QI); return 0; } return 1; }
M(qi_queueguid) { UNUSED; (void)self; return ret_str("{00000000-0000-0000-0000-000000000000}"); }
M(qi_stype_get) { UNUSED; return ret_str(QI->stype && *QI->stype ? QI->stype : "{00000000-0000-0000-0000-000000000000}"); }
M(qi_stype_let) { char *s = v2utf8(LETV); if (s) { setstr(&QI->stype, s); free(s); } return vb_v_empty(); }
M(qi_label_get) { UNUSED; return ret_str(QI->label); }
M(qi_label_let) { char *s = v2utf8(LETV); if (s) { setstr(&QI->label, s); free(s); } return vb_v_empty(); }
M(qi_path_get) { UNUSED; return ret_str(QI->path); }
M(qi_path_let) { char *s = v2utf8(LETV); if (s) { setstr(&QI->path, s); setstr(&QI->fmt, 0); QI->inited = 0; free(s); } return vb_v_empty(); }
M(qi_fmt_get) { UNUSED; return ret_str(QI->fmt); }
M(qi_fmt_let) { char *s = v2utf8(LETV); if (s) { setstr(&QI->fmt, s); QI->inited = 0; free(s); } return vb_v_empty(); }
M(qi_trans_get) { UNUSED; if (!qi_ensure(QI)) return vb_v_empty(); return vb_v_i((vb_i16)QI->trans); }
M(qi_trans2_get) { UNUSED; if (!qi_ensure(QI)) return vb_v_empty(); return vb_v_bool(QI->trans ? -1 : 0); }
M(qi_wr_get) { UNUSED; if (!qi_ensure(QI)) return vb_v_empty(); return vb_v_i((vb_i16)QI->wr); }
M(qi_wr2_get) { UNUSED; if (!qi_ensure(QI)) return vb_v_empty(); return vb_v_bool(QI->wr ? -1 : 0); }
M(qi_priv_get) { UNUSED; return vb_v_l(QI->privlevel); }
M(qi_priv_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) { if (v < 0 || v > 2) mq_raise(E_PROPVALUE, S_QI); else QI->privlevel = v; } return vb_v_empty(); }
M(qi_journal_get) { UNUSED; return vb_v_l(QI->journal); }
M(qi_journal_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) { if (v < 0 || v > 1) mq_raise(E_PROPVALUE, S_QI); else QI->journal = v; } return vb_v_empty(); }
M(qi_quota_get) { UNUSED; return vb_v_l(QI->quota); }
M(qi_quota_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) QI->quota = v; return vb_v_empty(); }
M(qi_basep_get) { UNUSED; return vb_v_l(QI->basep); }
M(qi_basep_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) { if (v < -32768 || v > 32767) mq_raise(E_PROPVALUE, S_QI); else QI->basep = v; } return vb_v_empty(); }
M(qi_ctime) { UNUSED; return v_unixdate(QI->ctime > 0 ? QI->ctime : 0.0001); }
M(qi_mtime) { UNUSED; return v_unixdate(QI->mtime > 0 ? QI->mtime : 0.0001); }
M(qi_auth_get) { UNUSED; return vb_v_l(QI->auth); }
M(qi_auth_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) { if (v < 0 || v > 1) mq_raise(E_PROPVALUE, S_QI); else QI->auth = v; } return vb_v_empty(); }
M(qi_jquota_get) { UNUSED; return vb_v_l(QI->jquota); }
M(qi_jquota_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) QI->jquota = v; return vb_v_empty(); }
M(qi_dns) { UNUSED; return ret_str(QI->inited ? QI->path : ""); }
M(qi_mcast_get) { UNUSED; return ret_str(QI->mcast); }
M(qi_mcast_let) { char *s = v2utf8(LETV); if (s) { setstr(&QI->mcast, s); free(s); } return vb_v_empty(); }
M(qi_empty_str) { UNUSED; (void)self; return ret_str(""); }
M(qi_nothing) { UNUSED; (void)self; return retobj(0); }
M(qi_security_get) { UNUSED; (void)self; return v_bytes(0, 0); }
M(qi_ignore) { UNUSED; (void)self; return vb_v_empty(); }
M(qi_create)
{
    oqi *q = QI;
    if (!q->path || !*q->path) { mq_raise(E_INVPARAM, S_QI); return vb_v_empty(); }
    int trans = has(argc, argv, 0) ? (vb_v2bool(argv[0]) ? 1 : 0) : 0;
    int wr = has(argc, argv, 1) ? (vb_v2bool(argv[1]) ? 1 : 0) : 0;
    if (vb_errpend) return vb_v_empty();
    qtarget t;
    vb_i32 hr = resolve_path(q->path, &t, 1);
    if (hr) { mq_raise(hr, S_QI); return vb_v_empty(); }
    if (strlen(t.name) > 124 * 3) { mq_raise(E_PATHNAME, S_QI); return vb_v_empty(); }
    char lp[4096];
    snprintf(lp, sizeof lp, "%s/lock", mq_root());
    int lk = file_lock(lp, LOCK_EX);
    if (target_exists(&t)) { file_unlock(lk); mq_raise(E_QEXISTS, S_QI); return vb_v_empty(); }
    box_ensure(t.qdir);
    qprops p;
    qprops_default(&p);
    char low[400];
    int k = 0;
    for (const char *c = t.name; *c && k < 399; c++) low[k++] = (char)tolower((unsigned char)*c);
    low[k] = 0;
    p.name = strdup(low);
    p.label = xstrdup(q->label ? q->label : "");
    p.servicetype = xstrdup(q->stype);
    p.multicast = xstrdup(q->mcast);
    p.transactional = trans; p.worldreadable = wr; p.journal = q->journal; p.quota = q->quota; p.basepriority = q->basep;
    p.privlevel = q->privlevel; p.authenticate = q->auth; p.journalquota = q->jquota;
    p.number = (int)counter_next(mq_root(), "qnumber");
    p.created = p.modified = (double)(long long)now_unix();
    int w = qprops_write(t.qdir, &p);
    file_unlock(lk);
    if (w) { qprops_free(&p); mq_raise(E_GENERIC, S_QI); return vb_v_empty(); }
    /* the path name and format name with this computer's name, the rest as written */
    const char *bs = strchr(q->path, '\\');
    char np[1400], nf[1400];
    snprintf(np, sizeof np, "%s%s", mq_machine(), bs ? bs : "");
    fmt_of_path(q->path, nf, sizeof nf);
    setstr(&q->path, np);
    setstr(&q->fmt, nf);
    qi_fill(q, &p);
    qprops_free(&p);
    return vb_v_empty();
}
static int rm_tree(const char *p)
{
    struct stat st;
    if (lstat(p, &st)) return -1;
    if (S_ISDIR(st.st_mode)) {
        DIR *d = opendir(p);
        struct dirent *e;
        while (d && (e = readdir(d))) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            char c[4400];
            snprintf(c, sizeof c, "%s/%s", p, e->d_name);
            rm_tree(c);
        }
        if (d) closedir(d);
        return rmdir(p);
    }
    return unlink(p);
}
M(qi_delete)
{
    UNUSED;
    oqi *q = QI;
    qtarget t;
    vb_i32 hr = qi_target(q, &t, 0);
    if (!hr && t.kind != QT_QUEUE) hr = t.kind == QT_REMOTE ? E_REMOTE : E_FMTOP;
    if (!hr && !target_exists(&t)) hr = E_QNOTFOUND;
    if (hr) { mq_raise(hr, S_QI); return vb_v_empty(); }
    if ((!q->fmt || !*q->fmt) && q->path) { char f[1400]; fmt_of_path(q->path, f, sizeof f); setstr(&q->fmt, f); }
    char lp[4096], gone[4096];
    snprintf(lp, sizeof lp, "%s/lock", mq_root());
    int lk = file_lock(lp, LOCK_EX);
    snprintf(gone, sizeof gone, "%s/q/.gone-%d-%u", mq_root(), (int)getpid(), (unsigned)++handle_ctr);
    if (rename(t.qdir, gone) == 0) rm_tree(gone);     /* (at once: an open handle finds no queue) */
    file_unlock(lk);
    qi_reset_props(q);
    return vb_v_empty();
}
M(qi_refresh_m) { UNUSED; vb_i32 hr = qi_refresh(QI); if (hr) mq_raise(hr, S_QI); return vb_v_empty(); }
M(qi_update)
{
    UNUSED;
    oqi *q = QI;
    qtarget t;
    vb_i32 hr = qi_target(q, &t, 0);
    if (!hr && t.kind != QT_QUEUE) hr = t.kind == QT_REMOTE ? E_REMOTE : E_FMTOP;
    if (!hr && !target_exists(&t)) hr = E_QNOTFOUND;
    if (!hr && q->label && vb_sfromutf8(q->label).len > 124) hr = E_PROPERTY;
    if (hr) { mq_raise(hr, S_QI); return vb_v_empty(); }
    int lk = box_lock(t.qdir);
    qprops p;
    qprops_read(t.qdir, &p);
    setstr(&p.label, q->label ? q->label : "");
    setstr(&p.servicetype, q->stype);
    setstr(&p.multicast, q->mcast);
    p.journal = q->journal; p.quota = q->quota; p.basepriority = q->basep; p.privlevel = q->privlevel;
    p.authenticate = q->auth; p.journalquota = q->jquota;
    p.modified = (double)(long long)now_unix();
    qprops_write(t.qdir, &p);
    file_unlock(lk);
    q->mtime = p.modified;
    qprops_free(&p);
    return vb_v_empty();
}
static vbvar qi_open_impl(oqi *q, vbobj self, vb_i32 access, vb_i32 share);
M(qi_open)
{
    if (argc < 2) { vb_raise(449); return vb_v_empty(); }
    vb_i32 a = vb_v2l(argv[0]), s = vb_v2l(argv[1]);
    if (vb_errpend) return vb_v_empty();
    return qi_open_impl(QI, vb_oid(self), a, s);
}
static const vb_member qi_members[] = {
    { "queueguid", VBM_GET, qi_queueguid, "QueueGuid", 0, 0, 8, "" },
    { "servicetypeguid", VBM_GET, qi_stype_get, "ServiceTypeGuid", 0, 0, 8, "" },
    { "servicetypeguid", VBM_LET, qi_stype_let, "ServiceTypeGuid", 1, 0, 24, "arg1" },
    { "label", VBM_GET, qi_label_get, "Label", 0, 0, 8, "" },
    { "label", VBM_LET, qi_label_let, "Label", 1, 0, 24, "arg1" },
    { "pathname", VBM_GET, qi_path_get, "PathName", 0, 0, 8, "" },
    { "pathname", VBM_LET, qi_path_let, "PathName", 1, 0, 24, "arg1" },
    { "formatname", VBM_GET, qi_fmt_get, "FormatName", 0, 0, 8, "" },
    { "formatname", VBM_LET, qi_fmt_let, "FormatName", 1, 0, 24, "arg1" },
    { "istransactional", VBM_GET, qi_trans_get, "IsTransactional", 0, 0, 2, "" },
    { "privlevel", VBM_GET, qi_priv_get, "PrivLevel", 0, 0, 3, "" },
    { "privlevel", VBM_LET, qi_priv_let, "PrivLevel", 1, 0, 24, "arg1" },
    { "journal", VBM_GET, qi_journal_get, "Journal", 0, 0, 3, "" },
    { "journal", VBM_LET, qi_journal_let, "Journal", 1, 0, 24, "arg1" },
    { "quota", VBM_GET, qi_quota_get, "Quota", 0, 0, 3, "" },
    { "quota", VBM_LET, qi_quota_let, "Quota", 1, 0, 24, "arg1" },
    { "basepriority", VBM_GET, qi_basep_get, "BasePriority", 0, 0, 3, "" },
    { "basepriority", VBM_LET, qi_basep_let, "BasePriority", 1, 0, 24, "arg1" },
    { "createtime", VBM_GET, qi_ctime, "CreateTime", 0, 0, 12, "" },
    { "modifytime", VBM_GET, qi_mtime, "ModifyTime", 0, 0, 12, "" },
    { "authenticate", VBM_GET, qi_auth_get, "Authenticate", 0, 0, 3, "" },
    { "authenticate", VBM_LET, qi_auth_let, "Authenticate", 1, 0, 24, "arg1" },
    { "journalquota", VBM_GET, qi_jquota_get, "JournalQuota", 0, 0, 3, "" },
    { "journalquota", VBM_LET, qi_jquota_let, "JournalQuota", 1, 0, 24, "arg1" },
    { "isworldreadable", VBM_GET, qi_wr_get, "IsWorldReadable", 0, 0, 2, "" },
    { "create", VBM_METHOD, qi_create, "Create", 2, 2, 24, "istransactional,isworldreadable" },
    { "delete", VBM_METHOD, qi_delete, "Delete", 0, 0, 24, "" },
    { "open", VBM_METHOD, qi_open, "Open", 2, 0, 9, "access,sharemode" },
    { "refresh", VBM_METHOD, qi_refresh_m, "Refresh", 0, 0, 24, "" },
    { "update", VBM_METHOD, qi_update, "Update", 0, 0, 24, "" },
    { "pathnamedns", VBM_GET, qi_dns, "PathNameDNS", 0, 0, 8, "" },
    { "properties", VBM_GET, qi_nothing, "Properties", 0, 0, 9, "" },
    { "security", VBM_GET, qi_security_get, "Security", 0, 0, 12, "" },
    { "security", VBM_LET, qi_ignore, "Security", 1, 0, 24, "arg1" },
    { "istransactional2", VBM_GET, qi_trans2_get, "IsTransactional2", 0, 0, 11, "" },
    { "isworldreadable2", VBM_GET, qi_wr2_get, "IsWorldReadable2", 0, 0, 11, "" },
    { "multicastaddress", VBM_GET, qi_mcast_get, "MulticastAddress", 0, 0, 8, "" },
    { "multicastaddress", VBM_LET, qi_mcast_let, "MulticastAddress", 1, 0, 24, "arg1" },
    { "adspath", VBM_GET, qi_empty_str, "ADsPath", 0, 0, 8, "" },
};
static const vb_class cls_qinfo = { "IMSMQQueueInfo4", sizeof(oqi), qi_init, 0, qi_clear, qi_members,
                                    (vb_i32)(sizeof qi_members / sizeof qi_members[0]), "queueguid", 0, 0, 0 };
static vbobj qinfo_of_format(const char *fmt)
{
    vbobj o = vb_onew(&cls_qinfo);
    if (!o) return 0;
    oqi *q = (oqi *)o;
    setstr(&q->fmt, fmt);
    /* DIRECT=OS:/TCP: machine\private$\name: its path name too */
    const char *colon = fmt && !strncasecmp(fmt, "DIRECT=", 7) ? strchr(fmt, ':') : 0;
    if (colon) {
        char p[1400];
        snprintf(p, sizeof p, "%s", colon + 1);
        char *semi = strchr(p, ';');
        if (semi) *semi = 0;
        setstr(&q->path, p);
    }
    return o;
}

/* ---------------------------------------------------------------- MSMQQueue */
#define Q ((oq *)vb_oid(self))
static const char *S_Q = "MSMQQueue";
static vbobj *armed_q;
static int narmed, caparmed;
static void disarm(oq *q)
{
    if (!q->armed) return;
    q->armed = 0;
    vbobj ev = q->ev;
    q->ev = 0;
    for (int i = 0; i < narmed; i++)
        if (armed_q[i] == &q->h) { armed_q[i] = armed_q[--narmed]; vb_orelease(&q->h); break; }
    vb_orelease(ev);
}
static void q_close(oq *q)
{
    disarm(q);
    if (q->rfd >= 0) { flock(q->rfd, LOCK_UN); close(q->rfd); }
    q->rfd = -1;
    q->open = 0;
}
static void q_init(vbobj o) { oq *q = (oq *)o; q->rfd = -1; }
static void q_clear(vbobj o) { oq *q = (oq *)o; q_close(q); vb_ofree(&q->qinfo); }
static vbvar qi_open_impl(oqi *qi, vbobj self, vb_i32 access, vb_i32 share)
{
    int base = access & ~0x80;
    if ((base != 1 && base != 2 && base != 32) || ((access & 0x80) && base == 2)) { mq_raise(HR_INVALIDARG, S_QI); return vb_v_empty(); }
    if (share != 0 && share != 1) { mq_raise(HR_INVALIDARG, S_QI); return vb_v_empty(); }
    if ((!qi->fmt || !*qi->fmt) && (!qi->path || !*qi->path)) { mq_raise(HR_INVALIDARG, S_QI); return vb_v_empty(); }
    if (share == 1 && base != 1) { mq_raise(E_ACCMODE, S_QI); return vb_v_empty(); }
    qtarget t;
    vb_i32 hr = qi_target(qi, &t, 0);
    if (!hr && t.kind != QT_REMOTE && !target_exists(&t)) hr = E_QNOTFOUND;
    if (!hr && base == 2 && t.kind != QT_QUEUE && t.kind != QT_REMOTE) hr = E_FMTOP;
    if (!hr && base != 2 && t.kind == QT_REMOTE) hr = E_REMOTE;     /* (remote reading: not on Linux) */
    if (hr) { mq_raise(hr, S_QI); return vb_v_empty(); }
    int rfd = -1;
    if (base == 1 && (t.kind == QT_QUEUE || t.kind == QT_QJOURNAL)) {
        char p[4096];
        snprintf(p, sizeof p, "%s/rlock", t.box);
        rfd = open(p, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        if (rfd >= 0 && flock(rfd, (share == 1 ? LOCK_EX : LOCK_SH) | LOCK_NB) < 0) {
            close(rfd);
            mq_raise(E_SHARING, S_QI);
            return vb_v_empty();
        }
    }
    if ((!qi->fmt || !*qi->fmt) && qi->path) { char f[1400]; fmt_of_path(qi->path, f, sizeof f); setstr(&qi->fmt, f); }
    vbobj o = vb_onew(&cls_queue);
    if (!o) { if (rfd >= 0) close(rfd); return vb_v_empty(); }
    oq *q = (oq *)o;
    q->t = t;
    snprintf(q->fmt, sizeof q->fmt, "%s", t.kind == QT_REMOTE ? t.fmt : qi->fmt ? qi->fmt : "");
    q->access = access; q->share = share; q->open = 1; q->rfd = rfd;
    q->handle = ++handle_ctr * 4;
    if (t.kind == QT_QUEUE) {
        qprops p;
        if (!qprops_read(t.qdir, &p)) { q->qtrans = p.transactional; q->qjournal = p.journal; }
        qprops_free(&p);
        box_ensure(t.box);
    } else if (t.kind == QT_QJOURNAL) box_ensure(t.box);
    else if (t.kind == QT_REMOTE) {
        char k[700];
        queue_key(t.fmt, k, sizeof k);
        snprintf(q->t.box, sizeof q->t.box, "%s/q/.out/%s", mq_root(), k);
        box_ensure(q->t.box);
    }
    /* its QueueInfo: an object of its own, the path name with this computer's name (as mqoa.dll) */
    vbobj nq = vb_onew(&cls_qinfo);
    if (nq) {
        oqi *n = (oqi *)nq;
        if (qi->path && *qi->path) {
            const char *bs = strchr(qi->path, '\\');
            char np[1400];
            char m0[260];
            snprintf(m0, sizeof m0, "%.*s", bs ? (int)(bs - qi->path) : (int)strlen(qi->path), qi->path);
            snprintf(np, sizeof np, "%s%s", strcmp(m0, ".") ? m0 : mq_machine(), bs ? bs : "");
            setstr(&n->path, np);
        }
        setstr(&n->fmt, qi->fmt);
        vb_oset(&q->qinfo, nq);
    }
    (void)self;
    return retobj(o);
}
enum { A_RECEIVE, A_PEEK, A_PEEKCUR, A_PEEKNEXT, A_RECVCUR };
/* one look at the box: the message an action takes (name), 0 none yet, or an HRESULT (the caller holds the lock) */
static vb_i32 pick(oq *q, int action, char **v, int n, int *at)
{
    *at = -1;
    cursor *c = &q->cur;
    int i;
    switch (action) {
    case A_RECEIVE: case A_PEEK:
        if (n) *at = 0;
        return 0;
    case A_PEEKCUR: case A_RECVCUR:
        if (c->state == 0) { if (n) *at = 0; return 0; }
        if (c->state == 1) {
            for (i = 0; i < n; i++) if (!strcmp(v[i], c->key)) { *at = i; return 0; }
            return E_RECEIVED;
        }
        for (i = 0; i < n; i++) if (strcmp(v[i], c->key) > 0) { *at = i; break; }
        return 0;
    case A_PEEKNEXT:
        if (c->state != 1) return E_CURSOR;
        for (i = 0; i < n; i++) if (strcmp(v[i], c->key) > 0) { *at = i; break; }
        return 0;
    }
    return 0;
}
static vbobj msg_object(mqmsg *m, int wantbody, int wantdest);
/* Receive, Peek, PeekCurrent, PeekNext, ReceiveCurrent: (transaction,) wantdest, wantbody, timeout */
static vbvar q_fetch(vbobj self, int action, int txparam, vb_i32 argc, vbvar *argv)
{
    oq *q = Q;
    int k = 0;
    vbvar vtx = txparam && argc > 0 ? argv[0] : vb_v_missing();
    if (txparam) k = 1;
    int wantdest = 0, wantbody = 1;
    vb_i32 timeout = MQ_INFINITE;
    if (has(argc, argv, k)) wantdest = argv[k].vt == VT_NULL ? 0 : vb_v2bool(argv[k]) != 0;
    if (has(argc, argv, k + 1)) wantbody = argv[k + 1].vt == VT_NULL ? 0 : vb_v2bool(argv[k + 1]) != 0;
    if (has(argc, argv, k + 2)) timeout = vb_v2l(argv[k + 2]);
    if (vb_errpend) return vb_v_empty();
    if (!q->open) { mq_raise(E_INVHANDLE, S_Q); return vb_v_empty(); }
    int recv = action == A_RECEIVE || action == A_RECVCUR;
    int base = q->access & ~0x80;
    if (recv ? base != 1 : (base != 1 && base != 32)) { mq_raise(E_ACCESS, S_Q); return vb_v_empty(); }
    mqtx *tx = 0;
    if (recv) {
        if (vb_ismissing(vtx) || vtx.vt == VT_EMPTY) tx = tx_of_mts();
        else if (vtx.vt == VT_DISPATCH) {
            vbobj to = vb_oid(vtx.u.o);
            if (!to || to->cls != &cls_tx) { mq_raise(HR_INVALIDARG, S_Q); return vb_v_empty(); }
            tx = ((otx *)to)->tx;
            if (!tx || tx->state) { mq_raise(E_TXSEQ, S_Q); return vb_v_empty(); }
            if (!q->qtrans) { mq_raise(E_TXUSAGE, S_Q); return vb_v_empty(); }
        } else {
            vb_i32 mode = vb_v2l(vtx);
            if (vb_errpend) { vb_err_clear(); mq_raise(HR_INVALIDARG, S_Q); return vb_v_empty(); }
            if (mode < 0 || mode > 3) { mq_raise(HR_INVALIDARG, S_Q); return vb_v_empty(); }
            if (mode == 1) tx = tx_of_mts();
        }
        if (tx && !q->qtrans) tx = 0;           /* (a transaction of COM+ and a queue that is not transactional) */
    }
    double end = timeout < 0 ? -1 : mono() + timeout / 1000.0;
    int step = 2;
    for (;;) {
        if (q->t.kind == QT_QUEUE && !target_exists(&q->t)) { mq_raise(E_QDELETED, S_Q); return vb_v_empty(); }
        int lk = box_lock(q->t.box);
        box_recover(q->t.box);
        box_expire(q->t.box, q->t.kind == QT_QUEUE);
        char **v;
        int n = box_names(q->t.box, "m", &v), at;
        vb_i32 hr = pick(q, action, v, n, &at);
        if (hr) { file_unlock(lk); names_free(v, n); mq_raise(hr, S_Q); return vb_v_empty(); }
        if (at >= 0) {
            char p[4400], name[64];
            snprintf(name, sizeof name, "%s", v[at]);
            snprintf(p, sizeof p, "%s/m/%s", q->t.box, name);
            names_free(v, n);
            mqmsg m;
            if (msg_read(p, &m)) { file_unlock(lk); mq_raise(E_GENERIC, S_Q); return vb_v_empty(); }
            if (recv) {
                if (tx) {
                    char hf[200], hp[4400];
                    snprintf(hf, sizeof hf, "%s-%s", tx->ids, name);
                    snprintf(hp, sizeof hp, "%s/h/%s", q->t.box, hf);
                    rename(p, hp);
                    tx_addop(tx, OP_RECV, q->t.box, hf, q->t.kind == QT_QUEUE ? q->t.qdir : "", q->t.kind == QT_QUEUE && q->qjournal);
                } else unlink(p);
            }
            file_unlock(lk);
            if (action == A_PEEKCUR || action == A_PEEKNEXT) { q->cur.state = 1; snprintf(q->cur.key, sizeof q->cur.key, "%s", name); }
            else if (action == A_RECVCUR) { q->cur.state = 2; snprintf(q->cur.key, sizeof q->cur.key, "%s", name); }
            if (recv && !tx && q->t.kind == QT_QUEUE) after_receive(&m, q->t.qdir, q->qjournal);
            m.received = 1;
            vbobj mo = msg_object(&m, wantbody, wantdest);
            msg_free(&m);
            return retobj(mo);
        }
        file_unlock(lk);
        names_free(v, n);
        if (end >= 0 && mono() >= end) return retobj(0);
        int ms = step;
        if (end >= 0) { int left = (int)((end - mono()) * 1000) + 1; if (left < ms) ms = left; }
        if (ms > 0) nap(ms);
        if (step < 50) step *= 2;
    }
}
M(q_receive) { return q_fetch(self, A_RECEIVE, 1, argc, argv); }
M(q_peek) { return q_fetch(self, A_PEEK, 0, argc, argv); }
M(q_peekcur) { return q_fetch(self, A_PEEKCUR, 0, argc, argv); }
M(q_peeknext) { return q_fetch(self, A_PEEKNEXT, 0, argc, argv); }
M(q_recvcur) { return q_fetch(self, A_RECVCUR, 1, argc, argv); }
M(q_access) { UNUSED; return vb_v_l(Q->access); }
M(q_share) { UNUSED; return vb_v_l(Q->share); }
M(q_qinfo) { UNUSED; return retobj(Q->qinfo); }
M(q_handle) { UNUSED; return vb_v_l(Q->handle); }
M(q_handle2) { UNUSED; return vb_v_l(Q->handle); }
M(q_isopen) { UNUSED; return vb_v_i((vb_i16)(Q->open ? 1 : 0)); }
M(q_isopen2) { UNUSED; return vb_v_bool(Q->open ? -1 : 0); }
M(q_close_m) { UNUSED; q_close(Q); return vb_v_empty(); }
M(q_reset) { UNUSED; Q->cur.state = 0; Q->cur.key[0] = 0; return vb_v_empty(); }
M(q_purge)
{
    UNUSED;
    oq *q = Q;
    if (!q->open) { mq_raise(E_INVHANDLE, S_Q); return vb_v_empty(); }
    int lk = box_lock(q->t.box);
    char **v;
    int n = box_names(q->t.box, "m", &v);
    for (int i = 0; i < n; i++) { char p[4400]; snprintf(p, sizeof p, "%s/m/%s", q->t.box, v[i]); unlink(p); }
    names_free(v, n);
    file_unlock(lk);
    return vb_v_empty();
}
static int mq_poll(void);
M(q_enable)
{
    oq *q = Q;
    vbobj ev = argc > 0 && argv[0].vt == VT_DISPATCH ? vb_oid(argv[0].u.o) : 0;
    vb_i32 cursor = has(argc, argv, 1) ? vb_v2l(argv[1]) : 0;
    vb_i32 timeout = has(argc, argv, 2) ? vb_v2l(argv[2]) : MQ_INFINITE;
    if (vb_errpend) return vb_v_empty();
    if (!ev || ev->cls != &cls_event || cursor < 0 || cursor > 2) { mq_raise(HR_INVALIDARG, S_Q); return vb_v_empty(); }
    if (!q->open) { mq_raise(E_INVHANDLE, S_Q); return vb_v_empty(); }
    if ((q->access & ~0x80) == 2) { mq_raise(E_ACCESS, S_Q); return vb_v_empty(); }
    disarm(q);
    vb_oaddref(ev);
    q->ev = ev;
    q->evcursor = cursor;
    q->deadline = timeout < 0 ? 0 : mono() + timeout / 1000.0;
    q->armed = 1;
    if (narmed == caparmed) { caparmed = caparmed ? caparmed * 2 : 8; armed_q = realloc(armed_q, sizeof(vbobj) * (size_t)caparmed); }
    vb_oaddref(&q->h);
    armed_q[narmed++] = &q->h;
    vb_idle_add(mq_poll);
    return vb_v_empty();
}
/* DoEvents / the event loop of the forms: the notifications whose message came or whose time ran out */
static int mq_poll(void)
{
    if (!narmed) return 0;
    vbobj *list = malloc(sizeof(vbobj) * (size_t)narmed);
    int n = narmed;
    memcpy(list, armed_q, sizeof(vbobj) * (size_t)n);
    for (int i = 0; i < n; i++) vb_oaddref(list[i]);
    for (int i = 0; i < n && !vb_errpend; i++) {
        oq *q = (oq *)list[i];
        if (!q->armed) continue;
        int lk = box_lock(q->t.box);
        box_recover(q->t.box);
        box_expire(q->t.box, q->t.kind == QT_QUEUE);
        char **v;
        int nn = box_names(q->t.box, "m", &v), at = -1;
        vb_i32 hr = 0;
        int action = q->evcursor == 0 ? A_PEEK : q->evcursor == 1 ? A_PEEKCUR : A_PEEKNEXT;
        hr = pick(q, action, v, nn, &at);
        if (!hr && at >= 0 && q->evcursor == 2) { q->cur.state = 1; snprintf(q->cur.key, sizeof q->cur.key, "%s", v[at]); }
        names_free(v, nn);
        file_unlock(lk);
        int timed = !hr && at < 0 && q->deadline > 0 && mono() >= q->deadline;
        if (!hr && at < 0 && !timed) continue;
        vbobj ev = q->ev;
        vb_oaddref(ev);
        int cur = q->evcursor;
        disarm(q);
        vb_i32 mk = vb_mark();
        if (!hr && at >= 0) {
            vbvar a[2] = { vb_v_obj(&q->h), vb_v_l(cur) };
            vb_fire_named(ev, "arrived", 2, a);
        } else {
            vbvar a[3] = { vb_v_obj(&q->h), vb_v_l(hr ? hr : E_TIMEOUT), vb_v_l(cur) };
            vb_fire_named(ev, "arrivederror", 3, a);
        }
        vb_release(mk);
        vb_orelease(ev);
    }
    for (int i = 0; i < n; i++) vb_orelease(list[i]);
    free(list);
    return narmed;
}
static const vb_member q_members[] = {
    { "access", VBM_GET, q_access, "Access", 0, 0, 3, "" },
    { "sharemode", VBM_GET, q_share, "ShareMode", 0, 0, 3, "" },
    { "queueinfo", VBM_GET, q_qinfo, "QueueInfo", 0, 0, 9, "" },
    { "handle", VBM_GET, q_handle, "Handle", 0, 0, 3, "" },
    { "isopen", VBM_GET, q_isopen, "IsOpen", 0, 0, 2, "" },
    { "close", VBM_METHOD, q_close_m, "Close", 0, 0, 24, "" },
    { "receive_v1", VBM_METHOD, q_receive, "Receive_v1", 4, 4, 9, "transaction,wantdestinationqueue,wantbody,receivetimeout" },
    { "peek_v1", VBM_METHOD, q_peek, "Peek_v1", 3, 3, 9, "wantdestinationqueue,wantbody,receivetimeout" },
    { "enablenotification", VBM_METHOD, q_enable, "EnableNotification", 3, 2, 24, "event,cursor,receivetimeout" },
    { "reset", VBM_METHOD, q_reset, "Reset", 0, 0, 24, "" },
    { "receivecurrent_v1", VBM_METHOD, q_recvcur, "ReceiveCurrent_v1", 4, 4, 9, "transaction,wantdestinationqueue,wantbody,receivetimeout" },
    { "peeknext_v1", VBM_METHOD, q_peeknext, "PeekNext_v1", 3, 3, 9, "wantdestinationqueue,wantbody,receivetimeout" },
    { "peekcurrent_v1", VBM_METHOD, q_peekcur, "PeekCurrent_v1", 3, 3, 9, "wantdestinationqueue,wantbody,receivetimeout" },
    { "receive", VBM_METHOD, q_receive, "Receive", 5, 5, 9, "transaction,wantdestinationqueue,wantbody,receivetimeout,wantconnectortype" },
    { "peek", VBM_METHOD, q_peek, "Peek", 4, 4, 9, "wantdestinationqueue,wantbody,receivetimeout,wantconnectortype" },
    { "receivecurrent", VBM_METHOD, q_recvcur, "ReceiveCurrent", 5, 5, 9, "transaction,wantdestinationqueue,wantbody,receivetimeout,wantconnectortype" },
    { "peeknext", VBM_METHOD, q_peeknext, "PeekNext", 4, 4, 9, "wantdestinationqueue,wantbody,receivetimeout,wantconnectortype" },
    { "peekcurrent", VBM_METHOD, q_peekcur, "PeekCurrent", 4, 4, 9, "wantdestinationqueue,wantbody,receivetimeout,wantconnectortype" },
    { "properties", VBM_GET, qi_nothing, "Properties", 0, 0, 9, "" },
    { "handle2", VBM_GET, q_handle2, "Handle2", 0, 0, 12, "" },
    { "purge", VBM_METHOD, q_purge, "Purge", 0, 0, 24, "" },
    { "isopen2", VBM_GET, q_isopen2, "IsOpen2", 0, 0, 11, "" },
};
static const vb_class cls_queue = { "IMSMQQueue4", sizeof(oq), q_init, 0, q_clear, q_members,
                                    (vb_i32)(sizeof q_members / sizeof q_members[0]), "handle", 0, 0, 0 };

/* ---------------------------------------------------------------- MSMQMessage */
#define MM (&((om *)vb_oid(self))->m)
#define MO ((om *)vb_oid(self))
static const char *S_M = "MSMQMessage";
/* an object of a Persistable class: its CLSID and its IPersistStream (the forms runtime has the property stream of
   msvbvm60: runtime/forms/propstream.inc) */
extern int vbf_ps_save_object(vbobj o, unsigned char **bytes, int *n) __attribute__((weak));
extern vbvar vbf_ps_load_object(const unsigned char *bytes, int n) __attribute__((weak));
/* an ADO Recordset (runtime/db): its IPersistStream is the ADTG (Recordset.Save to a Stream, adPersistADTG) after
   the CLSID of ADODB.Recordset, as MSMQ keeps it (oracle m_raw) */
static const unsigned char CLSID_RECORDSET[16] = { 0x35, 0x05, 0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xAA, 0, 0x6D, 0x2E, 0xA4 };
/* ... then the ADTG's own class, {3FF292B6-B204-11CF-8D23-00AA005FFE58}, then the TableGram (oracle m_raw: the same bytes) */
static const unsigned char CLSID_ADTG[16] = { 0xB6, 0x92, 0xF2, 0x3F, 0x04, 0xB2, 0xCF, 0x11, 0x8D, 0x23, 0x00, 0xAA, 0x00, 0x5F, 0xFE, 0x58 };
static vbobj new_stream(void)
{
    vbobj st = vb_createobject(vb_sfromutf8("ADODB.Stream"), vb_v_missing());
    if (!st || vb_errpend) return 0;
    vb_oaddref(st);
    vbvar one = vb_v_l(1);
    vb_late_o(st, "type", VBM_LET, 1, &one);
    vb_late_o(st, "open", VBM_METHOD, 0, 0);
    if (vb_errpend) { vb_orelease(st); return 0; }
    return st;
}
static int adtg_save(vbobj o, unsigned char **out, int *n)
{
    vbs tn = vb_otypename(o);
    if (strcmp(vb_stoutf8(tn), "Recordset")) return -1;
    vb_i32 mk = vb_mark();
    vbobj st = new_stream();
    if (!st) { vb_release(mk); return -1; }
    vbvar a[2] = { vb_v_obj(st), vb_v_l(0) };
    vb_late_o(o, "save", VBM_METHOD, 2, a);
    if (vb_errpend) { vb_err_clear(); vb_orelease(st); vb_release(mk); return -1; }   /* (DAO's: no Save) */
    vbvar zero = vb_v_l(0);
    vb_late_o(st, "position", VBM_LET, 1, &zero);
    vbvar r = vb_late_o(st, "read", VBM_METHOD, 0, 0);
    unsigned char *b = 0;
    int k = vb_errpend ? -1 : bytes_of(r, &b);
    vb_orelease(st);
    vb_release(mk);
    if (k < 0) { free(b); return -1; }
    *out = malloc((size_t)k + 32);
    memcpy(*out, CLSID_RECORDSET, 16);
    memcpy(*out + 16, CLSID_ADTG, 16);
    memcpy(*out + 32, b, (size_t)k);
    free(b);
    *n = k + 32;
    return 0;
}
static vbvar adtg_load(const unsigned char *p, int n)
{
    vbobj st = new_stream();
    if (!st) return vb_v_empty();
    vbvar data = v_bytes(p, n);
    vb_late_o(st, "write", VBM_METHOD, 1, &data);
    vbvar zero = vb_v_l(0);
    vb_late_o(st, "position", VBM_LET, 1, &zero);
    vbobj rs = vb_createobject(vb_sfromutf8("ADODB.Recordset"), vb_v_missing());
    if (rs && !vb_errpend) {
        vbvar a[1] = { vb_v_obj(st) };
        vb_late_o(rs, "open", VBM_METHOD, 1, a);
    }
    vb_orelease(st);
    if (vb_errpend || !rs) return vb_v_empty();
    return retobj(rs);
}
static void m_clear(vbobj o) { om *m = (om *)o; msg_free(&m->m); vb_ofree(&m->resp); vb_ofree(&m->admin); }
static void m_init(vbobj o) { msg_init(&((om *)o)->m); }
static vbobj msg_object(mqmsg *src, int wantbody, int wantdest)
{
    vbobj o = vb_onew(&cls_msg);
    if (!o) return 0;
    om *m = (om *)o;
    msg_free(&m->m);
    msg_copy(&m->m, src);
    m->m.received = 1;
    if (!wantbody) { free(m->m.body); m->m.body = 0; m->m.nbody = 0; m->m.bodyvt = VT_BSTR; }
    m->got_dest = wantdest;
    return o;
}
static vbvar qinfo_prop(vbobj set, const char *fmt)
{
    if (set) return retobj(set);
    if (fmt && *fmt) return retobj(qinfo_of_format(fmt));
    return retobj(0);
}
static int range_let(vbvar v, int lo, int hi, int *dst)
{
    vb_i32 x = vb_v2l(v);
    if (vb_errpend) return 0;
    if (x < lo || x > hi) { mq_raise(E_PROPVALUE, S_M); return 0; }
    *dst = x;
    return 1;
}
M(m_class) { UNUSED; return vb_v_l(MM->cls); }
M(m_priv_get) { UNUSED; return vb_v_l(MM->privlevel); }
M(m_priv_let) { range_let(LETV, 0, 3, &MM->privlevel); return vb_v_empty(); }
M(m_auth_get) { UNUSED; return vb_v_l(MM->authlevel); }
M(m_auth_let) { range_let(LETV, 0, 15, &MM->authlevel); return vb_v_empty(); }
M(m_isauth) { UNUSED; (void)self; return vb_v_i(0); }
M(m_isauth2) { UNUSED; (void)self; return vb_v_bool(0); }
M(m_deliv_get) { UNUSED; return vb_v_l(MM->delivery); }
M(m_deliv_let) { range_let(LETV, 0, 1, &MM->delivery); return vb_v_empty(); }
M(m_trace_get) { UNUSED; return vb_v_l(MM->trace); }
M(m_trace_let) { range_let(LETV, 0, 1, &MM->trace); return vb_v_empty(); }
M(m_prio_get) { UNUSED; return vb_v_l(MM->prio); }
M(m_prio_let) { range_let(LETV, 0, 7, &MM->prio); return vb_v_empty(); }
M(m_journal_get) { UNUSED; return vb_v_l(MM->journal); }
M(m_journal_let) { range_let(LETV, 0, 3, &MM->journal); return vb_v_empty(); }
M(m_ack_get) { UNUSED; return vb_v_l(MM->ack); }
M(m_ack_let) { range_let(LETV, 0, 15, &MM->ack); return vb_v_empty(); }
M(m_app_get) { UNUSED; return vb_v_l(MM->appspecific); }
M(m_app_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) MM->appspecific = v; return vb_v_empty(); }
M(m_reach_get) { UNUSED; return vb_v_l(MM->maxreach); }
M(m_reach_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) MM->maxreach = v; return vb_v_empty(); }
M(m_recv_get) { UNUSED; return vb_v_l(MM->maxrecv); }
M(m_recv_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) MM->maxrecv = v; return vb_v_empty(); }
M(m_hash_get) { UNUSED; return vb_v_l(MM->hashalg); }
M(m_hash_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) MM->hashalg = v; return vb_v_empty(); }
M(m_enc_get) { UNUSED; return vb_v_l(MM->encalg); }
M(m_enc_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) MM->encalg = v; return vb_v_empty(); }
M(m_sidtype_get) { UNUSED; return vb_v_l(MM->senderidtype); }
M(m_sidtype_let) { range_let(LETV, 0, 1, &MM->senderidtype); return vb_v_empty(); }
M(m_msgclass_get) { UNUSED; return vb_v_l(MM->msgclass); }
M(m_msgclass_let) { vb_i32 v = vb_v2l(LETV); if (!vb_errpend) MM->msgclass = v; return vb_v_empty(); }
M(m_sver) { UNUSED; return vb_v_l(MM->received ? 16 : 0); }
M(m_label_get) { UNUSED; return ret_str(MM->label); }
M(m_label_let)
{
    vbs s = vb_v2s(LETV);
    if (vb_errpend) return vb_v_empty();
    if (s.len > 249) { mq_raise(E_LABEL, S_M); return vb_v_empty(); }
    setstr(&MM->label, vb_stoutf8(s));
    return vb_v_empty();
}
M(m_srcguid)
{
    UNUSED;
    char g[40];
    if (MM->has_src) { guid_text(MM->srcguid, g); memmove(g, g + 1, 36); g[36] = 0; }
    else strcpy(g, "00000000-0000-0000-0000-000000000000");
    vbs s = vb_sfromutf8(g);
    vbs r = vb_stmp(s.len + 1);                 /* (with its terminating zero, as mqoa.dll gives it) */
    memcpy(r.p, s.p, sizeof(vb_wchar) * (size_t)s.len);
    r.p[s.len] = 0;
    return vb_v_s(r);
}
M(m_bodylen) { UNUSED; return vb_v_l(MM->nbody); }
M(m_body_get)
{
    UNUSED;
    mqmsg *m = MM;
    const unsigned char *b = m->body;
    int n = m->nbody;
    switch (m->bodyvt) {
    case VT_BSTR: {
        vbs s = vb_stmp(n / 2);
        if (n >= 2) memcpy(s.p, b, (size_t)(n / 2) * 2);
        return vb_v_s(s);
    }
    case VT_I2: { vb_i16 v = 0; if (n >= 2) memcpy(&v, b, 2); return vb_v_i(v); }
    case VT_I4: { vb_i32 v = 0; if (n >= 4) memcpy(&v, b, 4); return vb_v_l(v); }
    case VT_R4: { float v = 0; if (n >= 4) memcpy(&v, b, 4); return vb_v_f(v); }
    case VT_R8: { double v = 0; if (n >= 8) memcpy(&v, b, 8); return vb_v_d(v); }
    case VT_CY: { vb_cy v = 0; if (n >= 8) memcpy(&v, b, 8); return vb_v_c(v); }
    case VT_DATE: { double v = 0; if (n >= 8) memcpy(&v, b, 8); return vb_v_date(v); }
    case VT_BOOL: { vb_i16 v = 0; if (n >= 2) memcpy(&v, b, 2); return vb_v_bool(v ? -1 : 0); }
    case VT_UI1: return vb_v_byte(n ? b[0] : 0);
    case 68:                                    /* VT_STREAMED_OBJECT: a new object each time */
        if (n >= 16 && !memcmp(b, CLSID_RECORDSET, 16)) {
            int skip = n >= 32 && !memcmp(b + 16, CLSID_ADTG, 16) ? 32 : 16;
            return adtg_load(b + skip, n - skip);
        }
        if (vbf_ps_load_object && n >= 16) return vbf_ps_load_object(b, n);
        return v_bytes(b, n);
    default:
        return v_bytes(b, n);
    }
}
static void body_set(mqmsg *m, int vt, const void *p, int n)
{
    free(m->body);
    m->body = malloc((size_t)(n > 0 ? n : 1));
    if (n > 0) memcpy(m->body, p, (size_t)n);
    m->nbody = n;
    m->bodyvt = vt;
}
/* the raw bytes of an array of numbers (MSMQ keeps any SAFEARRAY as bytes: its elements in memory) */
static int array_bytes(vbvar v, unsigned char **out)
{
    vbarr *a = vb_v_arrptr(v);
    if (!a || vb_errpend) return -1;
    int el = v.vt & 0xFFF, n = a->nd ? a->n : 0, sz;
    switch (el) {
    case VT_UI1: sz = 1; break;
    case VT_I2: case VT_BOOL: sz = 2; break;
    case VT_I4: case VT_R4: case VT_BSTR: case VT_DISPATCH: sz = 4; break;
    case VT_R8: case VT_CY: case VT_DATE: sz = 8; break;
    case VT_VARIANT: sz = 16; break;
    default: sz = a->esz > 0 ? a->esz : 1;
    }
    unsigned char *b = calloc((size_t)(n * sz + 1), 1);
    for (int i = 0; i < n; i++) {
        const char *e = a->data + (size_t)i * (size_t)a->esz;
        unsigned char *d = b + (size_t)i * (size_t)sz;
        if (el == VT_BSTR || el == VT_DISPATCH) continue;          /* (pointers: nothing that means anything) */
        if (el == VT_VARIANT) {
            const vbvar *x = (const vbvar *)e;
            vb_u16 t = x->vt;
            memcpy(d, &t, 2);
            switch (t) {
            case VT_I2: case VT_BOOL: memcpy(d + 8, &x->u.i, 2); break;
            case VT_I4: case VT_R4: memcpy(d + 8, &x->u.l, 4); break;
            case VT_R8: case VT_CY: case VT_DATE: case VT_I8: memcpy(d + 8, &x->u.ll, 8); break;
            case VT_UI1: d[8] = x->u.b; break;
            }
            continue;
        }
        memcpy(d, e, (size_t)(sz < a->esz ? sz : a->esz));
    }
    *out = b;
    return n * sz;
}
M(m_body_let)
{
    vbvar v = LETV;
    mqmsg *m = MM;
    switch (v.vt) {
    case VT_BSTR: { vbs s = v.u.s; body_set(m, VT_BSTR, s.p, s.len * 2); break; }
    case VT_I2: body_set(m, VT_I2, &v.u.i, 2); break;
    case VT_I4: body_set(m, VT_I4, &v.u.l, 4); break;
    case VT_R4: body_set(m, VT_R4, &v.u.f, 4); break;
    case VT_R8: body_set(m, VT_R8, &v.u.d, 8); break;
    case VT_CY: body_set(m, VT_CY, &v.u.cy, 8); break;
    case VT_DATE: body_set(m, VT_DATE, &v.u.d, 8); break;
    case VT_BOOL: body_set(m, VT_BOOL, &v.u.i, 2); break;
    case VT_UI1: body_set(m, VT_UI1, &v.u.b, 1); break;
    case VT_DISPATCH: {
        vbobj o = vb_oid(v.u.o);
        if (!o) { mq_raise(HR_INVALIDARG, S_M); break; }
        unsigned char *b = 0; int n = 0;
        if (!o->cls->persist && adtg_save(o, &b, &n) == 0) { body_set(m, 68, b, n); free(b); break; }
        if (vb_errpend) break;
        if (!o->cls->persist || !vbf_ps_save_object) {
            vb_raise_full((vb_i32)0x80004002u, vb_sfromutf8(S_M), mq_desc("No such interface supported"));
            break;
        }
        if (vbf_ps_save_object(o, &b, &n) || vb_errpend) { free(b); if (!vb_errpend) mq_raise(E_GENERIC, S_M); break; }
        body_set(m, 68, b, n);
        free(b);
        break;
    }
    default:
        if (v.vt & VT_ARRAY) {
            unsigned char *b = 0;
            int n = array_bytes(v, &b);
            if (n < 0) break;
            body_set(m, VT_ARRAY | VT_UI1, b, n);
            free(b);
            break;
        }
        mq_raise(HR_INVALIDARG, S_M);
    }
    return vb_v_empty();
}
M(m_id) { UNUSED; return MM->has_id ? v_bytes(MM->id, 20) : v_bytes(0, 0); }
M(m_corr_get)
{
    UNUSED;
    static const unsigned char zero[20];
    return MM->has_corr ? v_bytes(MM->corr, 20) : MM->received ? v_bytes(zero, 20) : v_bytes(0, 0);
}
M(m_corr_let)
{
    vbvar v = LETV;
    if (v.vt == VT_BSTR) { mq_raise(HR_INVALIDARG, S_M); return vb_v_empty(); }
    unsigned char *b;
    int n = bytes_of(v, &b);
    if (vb_errpend) return vb_v_empty();
    if (n != 20) { free(b); mq_raise(E_PROPVALUE, S_M); return vb_v_empty(); }
    memcpy(MM->corr, b, 20); MM->has_corr = 1;
    free(b);
    return vb_v_empty();
}
M(m_ext_get) { UNUSED; return v_bytes(MM->ext, MM->next); }
M(m_ext_let)
{
    unsigned char *b;
    int n = bytes_of(LETV, &b);
    if (vb_errpend) return vb_v_empty();
    if (n < 0) { mq_raise(HR_INVALIDARG, S_M); return vb_v_empty(); }
    free(MM->ext); MM->ext = b; MM->next = n;
    return vb_v_empty();
}
M(m_bytes_empty) { UNUSED; (void)self; return v_bytes(0, 0); }
M(m_senderid) { UNUSED; (void)self; return v_bytes(0, 0); }
static vbvar v_scode13(void) { vbvar v = vb_v_empty(); v.vt = VT_ERROR; v.u.l = 13; return v; }   /* (as mqoa.dll) */
M(m_sent) { UNUSED; return MM->received ? v_unixdate(MM->senttime) : v_scode13(); }
M(m_arrived) { UNUSED; return MM->received ? v_unixdate(MM->arrivedtime) : v_scode13(); }
M(m_dest) { UNUSED; return retobj(MO->got_dest && MM->dest ? qinfo_of_format(MM->dest) : 0); }
M(m_resp_get) { UNUSED; return qinfo_prop(MO->resp, MM->resp); }
M(m_admin_get) { UNUSED; return qinfo_prop(MO->admin, MM->admin); }
static void qinfo_set(vbobj self, vbvar v, vbobj *slot, char **fmt)
{
    (void)self;
    vbobj o = v.vt == VT_DISPATCH ? vb_oid(v.u.o) : 0;
    if (v.vt != VT_DISPATCH || (o && o->cls != &cls_qinfo)) { mq_raise(HR_INVALIDARG, S_M); return; }
    vb_oset(slot, o);
    setstr(fmt, 0);
}
M(m_resp_set) { qinfo_set(self, LETV, &MO->resp, &MM->resp); return vb_v_empty(); }
M(m_admin_set) { qinfo_set(self, LETV, &MO->admin, &MM->admin); return vb_v_empty(); }
M(m_txid) { UNUSED; return MM->received ? (MM->has_txid ? v_bytes(MM->txid, 20) : v_bytes((const unsigned char *)"\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0", 20)) : v_bytes(0, 0); }
M(m_first) { UNUSED; return vb_v_i((vb_i16)(MM->first_tx ? 1 : 0)); }
M(m_last) { UNUSED; return vb_v_i((vb_i16)(MM->last_tx ? 1 : 0)); }
M(m_first2) { UNUSED; return vb_v_bool(MM->first_tx ? -1 : 0); }
M(m_last2) { UNUSED; return vb_v_bool(MM->last_tx ? -1 : 0); }
M(m_conn_get) { UNUSED; (void)self; return ret_str("{00000000-0000-0000-0000-000000000000}"); }
M(m_lookup) { UNUSED; char b[32]; snprintf(b, sizeof b, "%llu", MM->lookup); return ret_str(b); }
M(m_zero_l) { UNUSED; (void)self; return vb_v_l(0); }
M(m_zero_i) { UNUSED; (void)self; return vb_v_i(0); }
M(m_noop) { UNUSED; (void)self; return vb_v_empty(); }
static const char *qinfo_fmt(vbobj qi)
{
    if (!qi) return 0;
    oqi *q = (oqi *)qi;
    if ((!q->fmt || !*q->fmt) && q->path && *q->path) { char f[1400]; fmt_of_path(q->path, f, sizeof f); setstr(&q->fmt, f); }
    return q->fmt;
}
M(m_send)
{
    om *mo = MO;
    vbobj d = argc > 0 && argv[0].vt == VT_DISPATCH ? vb_oid(argv[0].u.o) : 0;
    if (d && d->cls == &cls_dest) d = ((odest *)d)->q ? vb_oid(((odest *)d)->q) : 0;
    if (!d || d->cls != &cls_queue) { mq_raise(HR_INVALIDARG, S_M); return vb_v_empty(); }
    oq *q = (oq *)d;
    vbvar vtx = argc > 1 ? argv[1] : vb_v_missing();
    if (!q->open) { mq_raise(E_INVHANDLE, S_M); return vb_v_empty(); }
    if ((q->access & ~0x80) != 2) { mq_raise(E_ACCESS, S_M); return vb_v_empty(); }
    mqtx *tx = 0;
    int single = 0, discard = 0;
    if (vb_ismissing(vtx) || vtx.vt == VT_EMPTY) tx = tx_of_mts();
    else if (vtx.vt == VT_DISPATCH) {
        vbobj to = vb_oid(vtx.u.o);
        if (!to || to->cls != &cls_tx) { mq_raise(HR_INVALIDARG, S_M); return vb_v_empty(); }
        tx = ((otx *)to)->tx;
        if (!tx || tx->state) { mq_raise(E_TXSEQ, S_M); return vb_v_empty(); }
    } else {
        vb_i32 mode = vtx.vt == VT_BSTR ? -1 : vb_v2l(vtx);
        if (vb_errpend) { vb_err_clear(); mode = -1; }
        if (mode < 0 || mode > 3) { mq_raise(HR_INVALIDARG, S_M); return vb_v_empty(); }
        if (mode == 1) tx = tx_of_mts();
        if (mode == 3) single = 1;
    }
    int intx = tx || single;
    if (q->t.kind == QT_QUEUE && intx != q->qtrans) discard = 1;   /* (MSMQ: no error, the message does not arrive) */
    mqmsg m;
    msg_copy(&m, &mo->m);
    new_msgid(m.id); m.has_id = 1;
    memcpy(m.srcguid, machine_guid, 16); m.has_src = 1;
    m.senttime = m.arrivedtime = now_unix();
    if (m.cls == -1) m.cls = 0;
    if (m.msgclass == -1) m.msgclass = 0;
    m.senderidtype = 0;
    m.received = 0;
    setstr(&m.dest, q->fmt);
    if (mo->resp) setstr(&m.resp, qinfo_fmt(mo->resp));
    if (mo->admin) setstr(&m.admin, qinfo_fmt(mo->admin));
    if (intx) m.prio = 0;
    memcpy(mo->m.id, m.id, 20); mo->m.has_id = 1;
    if (!discard) {
        if (tx) {
            char f[200], p[4400], tmp[4096];
            snprintf(f, sizeof f, "%s-%d.msg", tx->ids, tx->nops);
            snprintf(p, sizeof p, "%s/t/%s", q->t.box, f);
            snprintf(tmp, sizeof tmp, "%s/tmp", q->t.box);
            buf b = msg_serialize(&m);
            write_file_atomic(tmp, p, b.p, b.n, 0);
            free(b.p);
            tx_addop(tx, OP_SEND, q->t.box, f, q->t.qdir, 0);
        } else {
            if (single) {
                mqtx *t1 = tx_new_mq();
                memcpy(m.txid, t1->id, 20); m.has_txid = 1;
                m.first_tx = m.last_tx = 1;
                t1->state = 1;
                tx_unref_mq(t1);
            }
            deliver_box(q->t.box, &m);
            if (q->t.kind == QT_QUEUE && (m.ack & 1)) send_ack(&m, 2, 0);
            if (q->t.kind == QT_REMOTE) net_kick();     /* (the delivery process: msmqnet.inc) */
        }
    }
    msg_free(&m);
    return vb_v_empty();
}
static const vb_member m_members[] = {
    { "class", VBM_GET, m_class, "Class", 0, 0, 3, "" },
    { "privlevel", VBM_GET, m_priv_get, "PrivLevel", 0, 0, 3, "" },
    { "privlevel", VBM_LET, m_priv_let, "PrivLevel", 1, 0, 24, "arg1" },
    { "authlevel", VBM_GET, m_auth_get, "AuthLevel", 0, 0, 3, "" },
    { "authlevel", VBM_LET, m_auth_let, "AuthLevel", 1, 0, 24, "arg1" },
    { "isauthenticated", VBM_GET, m_isauth, "IsAuthenticated", 0, 0, 2, "" },
    { "delivery", VBM_GET, m_deliv_get, "Delivery", 0, 0, 3, "" },
    { "delivery", VBM_LET, m_deliv_let, "Delivery", 1, 0, 24, "arg1" },
    { "trace", VBM_GET, m_trace_get, "Trace", 0, 0, 3, "" },
    { "trace", VBM_LET, m_trace_let, "Trace", 1, 0, 24, "arg1" },
    { "priority", VBM_GET, m_prio_get, "Priority", 0, 0, 3, "" },
    { "priority", VBM_LET, m_prio_let, "Priority", 1, 0, 24, "arg1" },
    { "journal", VBM_GET, m_journal_get, "Journal", 0, 0, 3, "" },
    { "journal", VBM_LET, m_journal_let, "Journal", 1, 0, 24, "arg1" },
    { "responsequeueinfo_v1", VBM_GET, m_resp_get, "ResponseQueueInfo_v1", 0, 0, 9, "" },
    { "responsequeueinfo_v1", VBM_SET, m_resp_set, "ResponseQueueInfo_v1", 1, 0, 24, "arg1" },
    { "appspecific", VBM_GET, m_app_get, "AppSpecific", 0, 0, 3, "" },
    { "appspecific", VBM_LET, m_app_let, "AppSpecific", 1, 0, 24, "arg1" },
    { "sourcemachineguid", VBM_GET, m_srcguid, "SourceMachineGuid", 0, 0, 8, "" },
    { "bodylength", VBM_GET, m_bodylen, "BodyLength", 0, 0, 3, "" },
    { "body", VBM_GET, m_body_get, "Body", 0, 0, 12, "" },
    { "body", VBM_LET | VBM_SET, m_body_let, "Body", 1, 0, 24, "arg1" },
    { "adminqueueinfo_v1", VBM_GET, m_admin_get, "AdminQueueInfo_v1", 0, 0, 9, "" },
    { "adminqueueinfo_v1", VBM_SET, m_admin_set, "AdminQueueInfo_v1", 1, 0, 24, "arg1" },
    { "id", VBM_GET, m_id, "Id", 0, 0, 12, "" },
    { "correlationid", VBM_GET, m_corr_get, "CorrelationId", 0, 0, 12, "" },
    { "correlationid", VBM_LET, m_corr_let, "CorrelationId", 1, 0, 24, "arg1" },
    { "ack", VBM_GET, m_ack_get, "Ack", 0, 0, 3, "" },
    { "ack", VBM_LET, m_ack_let, "Ack", 1, 0, 24, "arg1" },
    { "label", VBM_GET, m_label_get, "Label", 0, 0, 8, "" },
    { "label", VBM_LET, m_label_let, "Label", 1, 0, 24, "arg1" },
    { "maxtimetoreachqueue", VBM_GET, m_reach_get, "MaxTimeToReachQueue", 0, 0, 3, "" },
    { "maxtimetoreachqueue", VBM_LET, m_reach_let, "MaxTimeToReachQueue", 1, 0, 24, "arg1" },
    { "maxtimetoreceive", VBM_GET, m_recv_get, "MaxTimeToReceive", 0, 0, 3, "" },
    { "maxtimetoreceive", VBM_LET, m_recv_let, "MaxTimeToReceive", 1, 0, 24, "arg1" },
    { "hashalgorithm", VBM_GET, m_hash_get, "HashAlgorithm", 0, 0, 3, "" },
    { "hashalgorithm", VBM_LET, m_hash_let, "HashAlgorithm", 1, 0, 24, "arg1" },
    { "encryptalgorithm", VBM_GET, m_enc_get, "EncryptAlgorithm", 0, 0, 3, "" },
    { "encryptalgorithm", VBM_LET, m_enc_let, "EncryptAlgorithm", 1, 0, 24, "arg1" },
    { "senttime", VBM_GET, m_sent, "SentTime", 0, 0, 12, "" },
    { "arrivedtime", VBM_GET, m_arrived, "ArrivedTime", 0, 0, 12, "" },
    { "destinationqueueinfo", VBM_GET, m_dest, "DestinationQueueInfo", 0, 0, 9, "" },
    { "sendercertificate", VBM_GET, m_bytes_empty, "SenderCertificate", 0, 0, 12, "" },
    { "sendercertificate", VBM_LET, m_noop, "SenderCertificate", 1, 0, 24, "arg1" },
    { "senderid", VBM_GET, m_senderid, "SenderId", 0, 0, 12, "" },
    { "senderid", VBM_LET, m_noop, "SenderId", 1, 0, 24, "arg1" },
    { "senderidtype", VBM_GET, m_sidtype_get, "SenderIdType", 0, 0, 3, "" },
    { "senderidtype", VBM_LET, m_sidtype_let, "SenderIdType", 1, 0, 24, "arg1" },
    { "send", VBM_METHOD, m_send, "Send", 2, 1, 24, "destinationqueue,transaction" },
    { "attachcurrentsecuritycontext", VBM_METHOD, m_noop, "AttachCurrentSecurityContext", 0, 0, 24, "" },
    { "senderversion", VBM_GET, m_sver, "SenderVersion", 0, 0, 3, "" },
    { "extension", VBM_GET, m_ext_get, "Extension", 0, 0, 12, "" },
    { "extension", VBM_LET, m_ext_let, "Extension", 1, 0, 24, "arg1" },
    { "connectortypeguid", VBM_GET, m_conn_get, "ConnectorTypeGuid", 0, 0, 8, "" },
    { "connectortypeguid", VBM_LET, m_noop, "ConnectorTypeGuid", 1, 0, 24, "arg1" },
    { "transactionstatusqueueinfo", VBM_GET, qi_nothing, "TransactionStatusQueueInfo", 0, 0, 9, "" },
    { "destinationsymmetrickey", VBM_GET, m_bytes_empty, "DestinationSymmetricKey", 0, 0, 12, "" },
    { "destinationsymmetrickey", VBM_LET, m_noop, "DestinationSymmetricKey", 1, 0, 24, "arg1" },
    { "signature", VBM_GET, m_bytes_empty, "Signature", 0, 0, 12, "" },
    { "signature", VBM_LET, m_noop, "Signature", 1, 0, 24, "arg1" },
    { "authenticationprovidertype", VBM_GET, m_zero_l, "AuthenticationProviderType", 0, 0, 3, "" },
    { "authenticationprovidertype", VBM_LET, m_noop, "AuthenticationProviderType", 1, 0, 24, "arg1" },
    { "authenticationprovidername", VBM_GET, qi_empty_str, "AuthenticationProviderName", 0, 0, 8, "" },
    { "authenticationprovidername", VBM_LET, m_noop, "AuthenticationProviderName", 1, 0, 24, "arg1" },
    { "msgclass", VBM_GET, m_msgclass_get, "MsgClass", 0, 0, 3, "" },
    { "msgclass", VBM_LET, m_msgclass_let, "MsgClass", 1, 0, 24, "arg1" },
    { "properties", VBM_GET, qi_nothing, "Properties", 0, 0, 9, "" },
    { "transactionid", VBM_GET, m_txid, "TransactionId", 0, 0, 12, "" },
    { "isfirstintransaction", VBM_GET, m_first, "IsFirstInTransaction", 0, 0, 2, "" },
    { "islastintransaction", VBM_GET, m_last, "IsLastInTransaction", 0, 0, 2, "" },
    { "responsequeueinfo_v2", VBM_GET, m_resp_get, "ResponseQueueInfo_v2", 0, 0, 9, "" },
    { "responsequeueinfo_v2", VBM_SET, m_resp_set, "ResponseQueueInfo_v2", 1, 0, 24, "arg1" },
    { "adminqueueinfo_v2", VBM_GET, m_admin_get, "AdminQueueInfo_v2", 0, 0, 9, "" },
    { "adminqueueinfo_v2", VBM_SET, m_admin_set, "AdminQueueInfo_v2", 1, 0, 24, "arg1" },
    { "receivedauthenticationlevel", VBM_GET, m_zero_i, "ReceivedAuthenticationLevel", 0, 0, 2, "" },
    { "responsequeueinfo", VBM_GET, m_resp_get, "ResponseQueueInfo", 0, 0, 9, "" },
    { "responsequeueinfo", VBM_SET, m_resp_set, "ResponseQueueInfo", 1, 0, 24, "arg1" },
    { "adminqueueinfo", VBM_GET, m_admin_get, "AdminQueueInfo", 0, 0, 9, "" },
    { "adminqueueinfo", VBM_SET, m_admin_set, "AdminQueueInfo", 1, 0, 24, "arg1" },
    { "responsedestination", VBM_GET, qi_nothing, "ResponseDestination", 0, 0, 9, "" },
    { "responsedestination", VBM_SET, m_noop, "ResponseDestination", 1, 0, 24, "arg1" },
    { "destination", VBM_GET, qi_nothing, "Destination", 0, 0, 9, "" },
    { "lookupid", VBM_GET, m_lookup, "LookupId", 0, 0, 12, "" },
    { "isauthenticated2", VBM_GET, m_isauth2, "IsAuthenticated2", 0, 0, 11, "" },
    { "isfirstintransaction2", VBM_GET, m_first2, "IsFirstInTransaction2", 0, 0, 11, "" },
    { "islastintransaction2", VBM_GET, m_last2, "IsLastInTransaction2", 0, 0, 11, "" },
    { "attachcurrentsecuritycontext2", VBM_METHOD, m_noop, "AttachCurrentSecurityContext2", 0, 0, 24, "" },
    { "soapenvelope", VBM_GET, qi_empty_str, "SoapEnvelope", 0, 0, 8, "" },
    { "compoundmessage", VBM_GET, m_bytes_empty, "CompoundMessage", 0, 0, 12, "" },
    { "soapheader", VBM_LET, m_noop, "SoapHeader", 1, 0, 24, "arg1" },
    { "soapbody", VBM_LET, m_noop, "SoapBody", 1, 0, 24, "arg1" },
};
static const vb_class cls_msg = { "IMSMQMessage4", sizeof(om), m_init, 0, m_clear, m_members,
                                  (vb_i32)(sizeof m_members / sizeof m_members[0]), "body", 0, 0, 0 };

/* ---------------------------------------------------------------- MSMQEvent: its events only (Arrived, ArrivedError) */
static const vb_class cls_event = { "MSMQEvent", sizeof(oplain), 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* ---------------------------------------------------------------- MSMQTransaction and the dispensers */
#define TX ((otx *)vb_oid(self))
static const char *S_TX = "MSMQTransaction";
static void tx_clear(vbobj o) { otx *t = (otx *)o; tx_unref_mq(t->tx); t->tx = 0; }
M(tx_transaction) { UNUSED; return vb_v_l(TX->tx ? (vb_i32)(((size_t)TX->tx) & 0x7FFFFFF0) | 0x10 : 0); }
M(tx_commit)
{
    UNUSED;
    mqtx *t = TX->tx;
    if (!t || t->state) { mq_raise(E_TXSEQ, S_TX); return vb_v_empty(); }
    tx_commit_mq(t);
    return vb_v_empty();
}
M(tx_abort)
{
    UNUSED;
    mqtx *t = TX->tx;
    if (!t || t->state) { mq_raise(E_TXSEQ, S_TX); return vb_v_empty(); }
    tx_abort_mq(t);
    return vb_v_empty();
}
M(tx_itrans) { UNUSED; (void)self; return vb_v_empty(); }
static const vb_member tx_members[] = {
    { "transaction", VBM_GET, tx_transaction, "Transaction", 0, 0, 3, "" },
    { "commit", VBM_METHOD, tx_commit, "Commit", 3, 3, 24, "fretaining,grftc,grfrm" },
    { "abort", VBM_METHOD, tx_abort, "Abort", 2, 2, 24, "fretaining,fasync" },
    { "initnew", VBM_METHOD, m_noop, "InitNew", 1, 0, 24, "vartransaction" },
    { "properties", VBM_GET, qi_nothing, "Properties", 0, 0, 9, "" },
    { "itransaction", VBM_GET, tx_itrans, "ITransaction", 0, 0, 12, "" },
};
static const vb_class cls_tx = { "IMSMQTransaction3", sizeof(otx), 0, 0, tx_clear, tx_members,
                                 (vb_i32)(sizeof tx_members / sizeof tx_members[0]), "transaction", 0, 0, 0 };
M(disp_begin)
{
    UNUSED; (void)self;
    vbobj o = vb_onew(&cls_tx);
    if (!o) return vb_v_empty();
    ((otx *)o)->tx = tx_new_mq();
    return retobj(o);
}
static const vb_member disp_members[] = {
    { "begintransaction", VBM_METHOD, disp_begin, "BeginTransaction", 0, 0, 9, "" },
    { "properties", VBM_GET, qi_nothing, "Properties", 0, 0, 9, "" },
};
static const vb_class cls_disp = { "IMSMQTransactionDispenser3", sizeof(oplain), 0, 0, 0, disp_members, 2, 0, 0, 0, 0 };
static const vb_class cls_cdisp = { "IMSMQCoordinatedTransactionDispenser3", sizeof(oplain), 0, 0, 0, disp_members, 2, 0, 0, 0, 0 };

/* ---------------------------------------------------------------- MSMQApplication */
#define APP ((oapp *)vb_oid(self))
static const char *S_APP = "MSMQApplication";
static void app_clear(vbobj o) { oapp *a = (oapp *)o; free(a->machine); a->machine = 0; }
M(app_workgroup) { UNUSED; (void)self; mq_raise(E_WORKGROUP, S_APP); return vb_v_empty(); }
M(app_vmajor) { UNUSED; (void)self; return vb_v_i(4); }
M(app_vminor) { UNUSED; (void)self; return vb_v_i(1); }
M(app_vbuild) { UNUSED; (void)self; return vb_v_i(7601); }
M(app_false) { UNUSED; (void)self; return vb_v_bool(0); }
M(app_true) { UNUSED; (void)self; return vb_v_bool(-1); }
M(app_machine_get) { UNUSED; return ret_str(APP->machine ? APP->machine : mq_machine()); }
M(app_machine_let) { char *s = v2utf8(LETV); if (s) { setstr(&APP->machine, s); free(s); } return vb_v_empty(); }
static vbvar v_ui8(unsigned long long n) { vbvar v = vb_v_empty(); v.vt = 21; v.u.ll = (vb_i64)n; return v; }
static unsigned long long box_bytes(const char *box, int *count)
{
    char **v;
    int n = box_names(box, "m", &v);
    unsigned long long b = 0;
    for (int i = 0; i < n; i++) {
        char p[4400]; struct stat st;
        snprintf(p, sizeof p, "%s/m/%s", box, v[i]);
        if (!stat(p, &st)) b += (unsigned long long)st.st_size;
    }
    names_free(v, n);
    if (count) *count = n;
    return b;
}
/* the private queues of this computer: their names */
static int private_names(char ***out)
{
    char d[3200];
    snprintf(d, sizeof d, "%s/q", mq_root());
    DIR *dd = opendir(d);
    int n = 0, cap = 0;
    *out = 0;
    struct dirent *e;
    while (dd && (e = readdir(dd))) {
        if (e->d_name[0] == '.') continue;
        char qd[3600];
        snprintf(qd, sizeof qd, "%s/%s", d, e->d_name);
        qprops p;
        if (!qprops_read(qd, &p) && p.name) {
            if (n == cap) { cap = cap ? cap * 2 : 16; *out = realloc(*out, sizeof(char *) * (size_t)cap); }
            (*out)[n++] = strdup(p.name);
        }
        qprops_free(&p);
    }
    if (dd) closedir(dd);
    if (n) qsort(*out, (size_t)n, sizeof(char *), cmpstr);
    return n;
}
M(app_private)
{
    UNUSED; (void)self;
    char **v;
    int n = private_names(&v);
    vbvar *items = calloc((size_t)(n ? n : 1), sizeof(vbvar));
    for (int i = 0; i < n; i++) {
        char b[800];
        snprintf(b, sizeof b, "%s\\private$\\%s", mq_machine(), v[i]);
        items[i] = vb_v_s(vb_sfromutf8(b));
    }
    vbvar r = vb_array(n, items);
    free(items);
    names_free(v, n);
    return r;
}
M(app_active)
{
    UNUSED; (void)self;
    char **v;
    int n = private_names(&v), k = 0;
    vbvar *items = calloc((size_t)(n ? n : 1), sizeof(vbvar));
    for (int i = 0; i < n; i++) {
        qtarget t;
        target_local(&t, QT_QUEUE, v[i]);
        int c = 0;
        box_bytes(t.box, &c);
        if (!c) continue;
        char b[800];
        snprintf(b, sizeof b, "DIRECT=OS:%s\\private$\\%s", mq_machine(), v[i]);
        items[k++] = vb_v_s(vb_sfromutf8(b));
    }
    vbvar r = vb_array(k, items);
    free(items);
    names_free(v, n);
    return r;
}
M(app_bytes)
{
    UNUSED; (void)self;
    char **v;
    int n = private_names(&v);
    unsigned long long b = 0;
    for (int i = 0; i < n; i++) { qtarget t; target_local(&t, QT_QUEUE, v[i]); b += box_bytes(t.box, 0); }
    names_free(v, n);
    return v_ui8(b);
}
static const vb_member app_members[] = {
    { "machineidofmachinename", VBM_METHOD, app_workgroup, "MachineIdOfMachineName", 1, 0, 8, "machinename" },
    { "registercertificate", VBM_METHOD, app_workgroup, "RegisterCertificate", 2, 2, 24, "flags,externalcertificate" },
    { "machinenameofmachineid", VBM_METHOD, app_workgroup, "MachineNameOfMachineId", 1, 0, 8, "bstrguid" },
    { "msmqversionmajor", VBM_GET, app_vmajor, "MSMQVersionMajor", 0, 0, 2, "" },
    { "msmqversionminor", VBM_GET, app_vminor, "MSMQVersionMinor", 0, 0, 2, "" },
    { "msmqversionbuild", VBM_GET, app_vbuild, "MSMQVersionBuild", 0, 0, 2, "" },
    { "isdsenabled", VBM_GET, app_false, "IsDsEnabled", 0, 0, 11, "" },
    { "properties", VBM_GET, qi_nothing, "Properties", 0, 0, 9, "" },
    { "activequeues", VBM_GET, app_active, "ActiveQueues", 0, 0, 12, "" },
    { "privatequeues", VBM_GET, app_private, "PrivateQueues", 0, 0, 12, "" },
    { "directoryserviceserver", VBM_GET, qi_empty_str, "DirectoryServiceServer", 0, 0, 8, "" },
    { "isconnected", VBM_GET, app_true, "IsConnected", 0, 0, 11, "" },
    { "bytesinallqueues", VBM_GET, app_bytes, "BytesInAllQueues", 0, 0, 12, "" },
    { "machine", VBM_LET, app_machine_let, "Machine", 1, 0, 24, "arg1" },
    { "machine", VBM_GET, app_machine_get, "Machine", 0, 0, 8, "" },
    { "connect", VBM_METHOD, m_noop, "Connect", 0, 0, 24, "" },
    { "disconnect", VBM_METHOD, m_noop, "Disconnect", 0, 0, 24, "" },
    { "tidy", VBM_METHOD, m_noop, "Tidy", 0, 0, 24, "" },
};
static const vb_class cls_app = { "IMSMQApplication3", sizeof(oapp), 0, 0, app_clear, app_members,
                                  (vb_i32)(sizeof app_members / sizeof app_members[0]), 0, 0, 0, 0 };

/* ---------------------------------------------------------------- MSMQQuery, MSMQQueueInfos (no directory service) */
M(query_lookup) { UNUSED; (void)self; return retobj(vb_onew(&cls_qinfos)); }
static const vb_member query_members[] = {
    { "lookupqueue_v2", VBM_METHOD, query_lookup, "LookupQueue_v2", 9, 9, 9,
      "queueguid,servicetypeguid,label,createtime,modifytime,relservicetype,rellabel,relcreatetime,relmodifytime" },
    { "properties", VBM_GET, qi_nothing, "Properties", 0, 0, 9, "" },
    { "lookupqueue", VBM_METHOD, query_lookup, "LookupQueue", 11, 11, 9,
      "queueguid,servicetypeguid,label,createtime,modifytime,relservicetype,rellabel,relcreatetime,relmodifytime,"
      "multicastaddress,relmulticastaddress" },
};
static const vb_class cls_query = { "IMSMQQuery4", sizeof(oplain), 0, 0, 0, query_members, 3, 0, 0, 0, 0 };
M(qis_next) { UNUSED; (void)self; mq_raise(E_WORKGROUP, "MSMQQueueInfos"); return vb_v_empty(); }
static const vb_member qis_members[] = {
    { "reset", VBM_METHOD, m_noop, "Reset", 0, 0, 24, "" },
    { "next", VBM_METHOD, qis_next, "Next", 0, 0, 9, "" },
    { "properties", VBM_GET, qi_nothing, "Properties", 0, 0, 9, "" },
};
static const vb_class cls_qinfos = { "IMSMQQueueInfos4", sizeof(oplain), 0, 0, 0, qis_members, 3, 0, 0, 0, 0 };

/* ---------------------------------------------------------------- MSMQManagement */
#define MG ((omgmt *)vb_oid(self))
static const char *S_MG = "MSMQManagement";
static int mg_ok(omgmt *g) { if (!g->inited) { mq_raise(E_UNINIT, S_MG); return 0; } return 1; }
M(mg_init)
{
    omgmt *g = MG;
    char *fmt = has(argc, argv, 2) ? v2utf8(argv[2]) : 0;
    char *path = !fmt && has(argc, argv, 1) ? v2utf8(argv[1]) : 0;
    if (vb_errpend) { free(fmt); free(path); return vb_v_empty(); }
    vb_i32 hr = fmt ? resolve_format(fmt, &g->t) : path ? resolve_path(path, &g->t, 0) : HR_INVALIDARG;
    if (!hr && g->t.kind != QT_REMOTE && !target_exists(&g->t)) hr = E_QNOTFOUND;
    if (!hr) {
        if (fmt) snprintf(g->fmt, sizeof g->fmt, "%s", fmt);
        else fmt_of_path(path, g->fmt, sizeof g->fmt);
        g->inited = 1;
    }
    free(fmt); free(path);
    if (hr) mq_raise(hr, S_MG);
    return vb_v_empty();
}
M(mg_fmt) { UNUSED; if (!mg_ok(MG)) return vb_v_empty(); return ret_str(MG->fmt); }
M(mg_machine) { UNUSED; if (!mg_ok(MG)) return vb_v_empty(); return ret_str(MG->t.kind == QT_REMOTE ? MG->t.machine : mq_machine()); }
M(mg_count) { UNUSED; if (!mg_ok(MG)) return vb_v_empty(); int c = 0; box_bytes(MG->t.box, &c); return vb_v_l(c); }
M(mg_foreign) { UNUSED; if (!mg_ok(MG)) return vb_v_empty(); return vb_v_l(1); }
M(mg_qtype) { UNUSED; if (!mg_ok(MG)) return vb_v_empty(); return vb_v_l(MG->t.kind == QT_QUEUE || MG->t.kind == QT_QJOURNAL ? 1 : 2); }
M(mg_local) { UNUSED; if (!mg_ok(MG)) return vb_v_empty(); return vb_v_bool(MG->t.kind == QT_REMOTE ? 0 : -1); }
M(mg_txstatus)
{
    UNUSED;
    if (!mg_ok(MG)) return vb_v_empty();
    qprops p;
    int tx = 0;
    if (!qprops_read(MG->t.qdir, &p)) tx = p.transactional;
    qprops_free(&p);
    return vb_v_l(tx ? 0 : 1);
}
M(mg_bytes) { UNUSED; if (!mg_ok(MG)) return vb_v_empty(); return v_ui8(box_bytes(MG->t.box, 0)); }
M(mg_jcount) { UNUSED; if (!mg_ok(MG)) return vb_v_empty(); char j[4096]; snprintf(j, sizeof j, "%s/journal", MG->t.qdir); int c = 0; box_bytes(j, &c); return vb_v_l(c); }
M(mg_jbytes) { UNUSED; if (!mg_ok(MG)) return vb_v_empty(); char j[4096]; snprintf(j, sizeof j, "%s/journal", MG->t.qdir); return v_ui8(box_bytes(j, 0)); }
static const vb_member mg_members[] = {
    { "init", VBM_METHOD, mg_init, "Init", 3, 3, 24, "machine,pathname,formatname" },
    { "formatname", VBM_GET, mg_fmt, "FormatName", 0, 0, 8, "" },
    { "machine", VBM_GET, mg_machine, "Machine", 0, 0, 8, "" },
    { "messagecount", VBM_GET, mg_count, "MessageCount", 0, 0, 3, "" },
    { "foreignstatus", VBM_GET, mg_foreign, "ForeignStatus", 0, 0, 3, "" },
    { "queuetype", VBM_GET, mg_qtype, "QueueType", 0, 0, 3, "" },
    { "islocal", VBM_GET, mg_local, "IsLocal", 0, 0, 11, "" },
    { "transactionalstatus", VBM_GET, mg_txstatus, "TransactionalStatus", 0, 0, 3, "" },
    { "bytesinqueue", VBM_GET, mg_bytes, "BytesInQueue", 0, 0, 12, "" },
    { "journalmessagecount", VBM_GET, mg_jcount, "JournalMessageCount", 0, 0, 3, "" },
    { "bytesinjournal", VBM_GET, mg_jbytes, "BytesInJournal", 0, 0, 12, "" },
};
static const vb_class cls_mgmt = { "IMSMQOutgoingQueueManagement", sizeof(omgmt), 0, 0, 0, mg_members,
                                   (vb_i32)(sizeof mg_members / sizeof mg_members[0]), 0, 0, 0, 0 };
/* MSMQQueueManagement, MSMQOutgoingQueueManagement, MSMQCollection: mqoa.dll does not make them (429) */
static void nocreate_init(vbobj o) { (void)o; vb_raise(429); }
static const vb_class cls_nocreate = { "Object", sizeof(oplain), nocreate_init, 0, 0, 0, 0, 0, 0, 0, 0 };

/* ---------------------------------------------------------------- MSMQDestination (MSMQ 3.0) */
#define DS ((odest *)vb_oid(self))
static void dest_clear(vbobj o) { odest *d = (odest *)o; free(d->path); free(d->fmt); d->path = d->fmt = 0; vb_ofree(&d->q); }
M(dest_open)
{
    UNUSED;
    odest *d = DS;
    vbobj qi = vb_onew(&cls_qinfo);
    oqi *q = (oqi *)qi;
    setstr(&q->path, d->path); setstr(&q->fmt, d->fmt);
    vbvar r = qi_open_impl(q, qi, 2, 0);
    if (!vb_errpend && r.vt == VT_DISPATCH) vb_oset(&d->q, r.u.o);
    return vb_v_empty();
}
M(dest_close) { UNUSED; if (DS->q) q_close((oq *)vb_oid(DS->q)); vb_ofree(&DS->q); return vb_v_empty(); }
M(dest_isopen) { UNUSED; return vb_v_bool(DS->q && ((oq *)vb_oid(DS->q))->open ? -1 : 0); }
M(dest_path_get) { UNUSED; return ret_str(DS->path); }
M(dest_path_let) { char *s = v2utf8(LETV); if (s) { setstr(&DS->path, s); free(s); } return vb_v_empty(); }
M(dest_fmt_get) { UNUSED; return ret_str(DS->fmt); }
M(dest_fmt_let) { char *s = v2utf8(LETV); if (s) { setstr(&DS->fmt, s); free(s); } return vb_v_empty(); }
static const vb_member dest_members[] = {
    { "open", VBM_METHOD, dest_open, "Open", 0, 0, 24, "" },
    { "close", VBM_METHOD, dest_close, "Close", 0, 0, 24, "" },
    { "isopen", VBM_GET, dest_isopen, "IsOpen", 0, 0, 11, "" },
    { "adspath", VBM_GET, qi_empty_str, "ADsPath", 0, 0, 8, "" },
    { "pathname", VBM_GET, dest_path_get, "PathName", 0, 0, 8, "" },
    { "pathname", VBM_LET, dest_path_let, "PathName", 1, 0, 24, "arg1" },
    { "formatname", VBM_GET, dest_fmt_get, "FormatName", 0, 0, 8, "" },
    { "formatname", VBM_LET, dest_fmt_let, "FormatName", 1, 0, 24, "arg1" },
    { "properties", VBM_GET, qi_nothing, "Properties", 0, 0, 9, "" },
};
static const vb_class cls_dest = { "IMSMQDestination", sizeof(odest), 0, 0, dest_clear, dest_members,
                                   (vb_i32)(sizeof dest_members / sizeof dest_members[0]), 0, 0, 0, 0 };

/* ---------------------------------------------------------------- the classes for the compiler (cgen OWN_COCLASSES),
 * CreateObject (scripting.c), TypeOf / Set x As IMSMQ... (comhost.c) */
const vb_class *vb_msmq_qinfo_class(void) { return &cls_qinfo; }
const vb_class *vb_msmq_qinfos_class(void) { return &cls_qinfos; }
const vb_class *vb_msmq_query_class(void) { return &cls_query; }
const vb_class *vb_msmq_queue_class(void) { return &cls_queue; }
const vb_class *vb_msmq_msg_class(void) { return &cls_msg; }
const vb_class *vb_msmq_event_class(void) { return &cls_event; }
const vb_class *vb_msmq_tx_class(void) { return &cls_tx; }
const vb_class *vb_msmq_disp_class(void) { return &cls_disp; }
const vb_class *vb_msmq_cdisp_class(void) { return &cls_cdisp; }
const vb_class *vb_msmq_app_class(void) { return &cls_app; }
const vb_class *vb_msmq_mgmt_class(void) { return &cls_mgmt; }
const vb_class *vb_msmq_dest_class(void) { return &cls_dest; }
const vb_class *vb_msmq_nocreate_class(void) { return &cls_nocreate; }
const vb_class *vb_msmq_progid(const char *low)
{
    static const struct { const char *p; const vb_class *c; } t[] = {
        { "msmq.msmqqueueinfo", &cls_qinfo }, { "msmq.msmqqueueinfos", &cls_qinfos }, { "msmq.msmqquery", &cls_query },
        { "msmq.msmqqueue", &cls_queue }, { "msmq.msmqmessage", &cls_msg }, { "msmq.msmqevent", &cls_event },
        { "msmq.msmqtransaction", &cls_tx }, { "msmq.msmqtransactiondispenser", &cls_disp },
        { "msmq.msmqcoordinatedtransactiondispenser", &cls_cdisp }, { "msmq.msmqapplication", &cls_app },
        { "msmq.msmqmanagement", &cls_mgmt }, { "msmq.msmqdestination", &cls_dest },
    };
    for (size_t i = 0; i < sizeof t / sizeof t[0]; i++) if (!strcmp(low, t[i].p)) return t[i].c;
    return 0;
}
/* TypeOf x Is MSMQQueueInfo / IMSMQQueueInfo3 ...: the interfaces (and the coclass) of each class */
int vb_msmq_iid(vbobj o, const char *iid)
{
    static const struct { const vb_class *c; const char *iid; } t[] = {
        { &cls_qinfo, "D7D6E07C-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_qinfo, "D7D6E07B-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_qinfo, "FD174A80-89CF-11D2-B0F2-00E02C074F6B" }, { &cls_qinfo, "EBA96B1D-2168-11D3-898C-00E02C074F6B" },
        { &cls_qinfo, "EBA96B21-2168-11D3-898C-00E02C074F6B" },
        { &cls_queue, "D7D6E079-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_queue, "D7D6E076-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_queue, "EF0574E0-06D8-11D3-B100-00E02C074F6B" }, { &cls_queue, "EBA96B1B-2168-11D3-898C-00E02C074F6B" },
        { &cls_queue, "EBA96B20-2168-11D3-898C-00E02C074F6B" },
        { &cls_msg, "D7D6E075-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_msg, "D7D6E074-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_msg, "D9933BE0-A567-11D2-B0F3-00E02C074F6B" }, { &cls_msg, "EBA96B1A-2168-11D3-898C-00E02C074F6B" },
        { &cls_msg, "EBA96B23-2168-11D3-898C-00E02C074F6B" },
        { &cls_event, "D7D6E07A-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_event, "D7D6E077-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_event, "EBA96B12-2168-11D3-898C-00E02C074F6B" }, { &cls_event, "EBA96B1C-2168-11D3-898C-00E02C074F6B" },
        { &cls_query, "D7D6E073-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_query, "D7D6E072-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_query, "EBA96B0E-2168-11D3-898C-00E02C074F6B" }, { &cls_query, "EBA96B19-2168-11D3-898C-00E02C074F6B" },
        { &cls_query, "EBA96B24-2168-11D3-898C-00E02C074F6B" },
        { &cls_qinfos, "D7D6E07E-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_qinfos, "D7D6E07D-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_qinfos, "EBA96B0F-2168-11D3-898C-00E02C074F6B" }, { &cls_qinfos, "EBA96B1E-2168-11D3-898C-00E02C074F6B" },
        { &cls_qinfos, "EBA96B22-2168-11D3-898C-00E02C074F6B" },
        { &cls_tx, "D7D6E080-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_tx, "D7D6E07F-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_tx, "2CE0C5B0-6E67-11D2-B0E6-00E02C074F6B" }, { &cls_tx, "EBA96B13-2168-11D3-898C-00E02C074F6B" },
        { &cls_disp, "D7D6E084-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_disp, "D7D6E083-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_disp, "EBA96B11-2168-11D3-898C-00E02C074F6B" }, { &cls_disp, "EBA96B15-2168-11D3-898C-00E02C074F6B" },
        { &cls_cdisp, "D7D6E082-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_cdisp, "D7D6E081-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_cdisp, "EBA96B10-2168-11D3-898C-00E02C074F6B" }, { &cls_cdisp, "EBA96B14-2168-11D3-898C-00E02C074F6B" },
        { &cls_app, "D7D6E086-DCCD-11D0-AA4B-0060970DEBAE" }, { &cls_app, "D7D6E085-DCCD-11D0-AA4B-0060970DEBAE" },
        { &cls_app, "12A30900-7300-11D2-B0E6-00E02C074F6B" }, { &cls_app, "EBA96B1F-2168-11D3-898C-00E02C074F6B" },
        { &cls_mgmt, "39CE96FE-F4C5-4484-A143-4C2D5D324229" }, { &cls_mgmt, "BE5F0241-E489-4957-8CC4-A452FCF3E23E" },
        { &cls_mgmt, "64C478FB-F9B0-4695-8A7F-439AC94326D3" }, { &cls_mgmt, "7FBE7759-5760-444D-B8A5-5E7AB9A84CCE" },
        { &cls_dest, "EBA96B18-2168-11D3-898C-00E02C074F6B" }, { &cls_dest, "EBA96B16-2168-11D3-898C-00E02C074F6B" },
    };
    o = vb_oid(o);
    if (!o || !iid) return 0;
    const char *s = *iid == '{' ? iid + 1 : iid;
    for (size_t i = 0; i < sizeof t / sizeof t[0]; i++)
        if (o->cls == t[i].c && !strncasecmp(s, t[i].iid, 36)) return 1;
    return 0;
}

#else   /* _WIN32: the system's MSMQ through COM (the compiler gives these classes to COM) */
const vb_class *vb_msmq_progid(const char *low) { (void)low; return 0; }
int vb_msmq_iid(vbobj o, const char *iid) { (void)o; (void)iid; return 0; }
#endif
