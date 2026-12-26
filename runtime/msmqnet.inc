/* msmqnet.inc - Phase 67 part 2 (included by msmq.c, Linux): the queues of other computers over MSMQ's own binary
 * protocol on TCP (MS-MQQB, port 1801; the packets of MS-MQMQ), so that a LinBASIC program on Linux sends to the
 * MSMQ of a Windows computer and receives what Windows (or another Linux computer) sends to it.
 *
 * Sending: Send to a queue of another computer puts the message into the outgoing box q/.out/<format name>/ (as
 * before); then a delivery process (forked once, one per store: q/.out/deliver.lock) opens a session with each
 * computer (EstablishConnection, ConnectionParameters), sends the user messages (express, recoverable,
 * transactional with their TransactionHeader and sequence numbers), and removes a message from the box when the
 * other side acknowledged it: an express or recoverable message by its session acknowledgement (SessionAck: the
 * count of the messages received, the bits of the recoverable ones stored), a transactional one by its order
 * acknowledgement ("QM Ordering Ack" to our order queue). A computer it cannot reach: the messages stay in the box
 * (the next Send tries again), a message whose MaxTimeToReachQueue passed goes to the dead-letter queue / NACK.
 * Only DIRECT= format names can be routed (TCP:address or OS:name - getaddrinfo); PRIVATE= / PUBLIC= of another
 * computer need a directory service: they stay in the box.
 * Receiving: LINBASIC_MSMQ_LISTEN in the environment ("1", an address, "address:port") makes the first use of MSMQ
 * start the listener of the store (q/.out/listen.lock, a process that stays: the MSMQ service of the computer;
 * LINBASIC_MSMQ_LISTEN_IDLE=seconds ends it after so many seconds without a session). It accepts sessions, puts
 * each user message into the private queue of this computer it names (the queue must exist; a transactional
 * message only into a transactional queue, a non-transactional one only into a non-transactional queue, as MSMQ),
 * acknowledges them (SessionAck) and sends the order acknowledgement of each transactional message.
 * LINBASIC_MSMQ_PORT: another port than 1801 (tests). LINBASIC_MSMQ_NETLOG=file: a log of the sessions.
 * Not done: reading a queue of another computer (MS-MQRR: 0xC00E0069 as before), HTTP / SRMP, the security header
 * (authentication, encryption), multicast, the ping over UDP (the EstablishConnection asks for none). */
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <stdarg.h>
#include <sys/wait.h>

#define NET_LIOR 0x524F494Cu
#define NET_TTRQ_DEFAULT 345600u            /* MSMQ's LongLiveTime (4 days): MaxTimeToReachQueue infinite */
#define NET_MAXPKT 0x00400000u

static int net_port(void)
{
    const char *e = getenv("LINBASIC_MSMQ_PORT");
    int p = e ? atoi(e) : 0;
    return p > 0 && p < 65536 ? p : 1801;
}
static void net_log(const char *fmt, ...)
{
    const char *f = getenv("LINBASIC_MSMQ_NETLOG");
    if (!f || !*f) return;
    FILE *o = fopen(f, "a");
    if (!o) return;
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    fprintf(o, "%ld.%03ld [%d] ", (long)ts.tv_sec, ts.tv_nsec / 1000000L, (int)getpid());
    va_list ap; va_start(ap, fmt); vfprintf(o, fmt, ap); va_end(ap);
    fputc('\n', o);
    fclose(o);
}

/* ---------------------------------------------------------------- UTF-8 <-> UTF-16LE */
static int u8_to_u16(const char *s, unsigned short *o, int cap)
{
    int n = 0;
    const unsigned char *p = (const unsigned char *)(s ? s : "");
    while (*p && n < cap) {
        unsigned c = *p++;
        if (c >= 0xC0 && c < 0xE0 && (*p & 0xC0) == 0x80) { c = ((c & 0x1F) << 6) | (*p++ & 0x3F); }
        else if (c >= 0xE0 && c < 0xF0 && (p[0] & 0xC0) == 0x80 && (p[1] & 0xC0) == 0x80) { c = ((c & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F); p += 2; }
        else if (c >= 0xF0 && (p[0] & 0xC0) == 0x80 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
            c = ((c & 0x07) << 18) | ((p[0] & 0x3F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3;
            if (n + 1 >= cap) break;
            c -= 0x10000; o[n++] = (unsigned short)(0xD800 | (c >> 10)); c = 0xDC00 | (c & 0x3FF);
        }
        o[n++] = (unsigned short)c;
    }
    return n;
}
static char *u16_to_u8(const unsigned char *p, int nch)
{
    char *o = malloc((size_t)nch * 3 + 1), *q = o;
    for (int i = 0; i < nch; i++) {
        unsigned c = (unsigned)p[2 * i] | ((unsigned)p[2 * i + 1] << 8);
        if (c == 0) break;
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < nch) {
            unsigned d = (unsigned)p[2 * i + 2] | ((unsigned)p[2 * i + 3] << 8);
            if (d >= 0xDC00 && d < 0xE000) { c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00); i++; }
        }
        if (c < 0x80) *q++ = (char)c;
        else if (c < 0x800) { *q++ = (char)(0xC0 | (c >> 6)); *q++ = (char)(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { *q++ = (char)(0xE0 | (c >> 12)); *q++ = (char)(0x80 | ((c >> 6) & 0x3F)); *q++ = (char)(0x80 | (c & 0x3F)); }
        else { *q++ = (char)(0xF0 | (c >> 18)); *q++ = (char)(0x80 | ((c >> 12) & 0x3F)); *q++ = (char)(0x80 | ((c >> 6) & 0x3F)); *q++ = (char)(0x80 | (c & 0x3F)); }
    }
    *q = 0;
    o = realloc(o, (size_t)(q - o) + 1);
    return o;
}

/* ---------------------------------------------------------------- packets */
static void put8(buf *b, unsigned v) { unsigned char x = (unsigned char)v; bput(b, &x, 1); }
static void put16(buf *b, unsigned v) { unsigned char x[2] = { (unsigned char)v, (unsigned char)(v >> 8) }; bput(b, x, 2); }
static void put32(buf *b, unsigned v)
{
    unsigned char x[4] = { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16), (unsigned char)(v >> 24) };
    bput(b, x, 4);
}
static unsigned get16(const unsigned char *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8); }
static unsigned get32(const unsigned char *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24); }
static void pad4(buf *b, size_t from) { while ((b->n - from) & 3) put8(b, 0); }
/* BaseHeader: version 0x10, reserved, flags (PR 0-2, IN 3, SH 4, DH 5), "LIOR", the packet's size, TimeToReachQueue */
static size_t pk_begin(buf *b, unsigned flags, unsigned ttrq)
{
    size_t at = b->n;
    put8(b, 0x10); put8(b, 0); put16(b, flags); put32(b, NET_LIOR); put32(b, 0); put32(b, ttrq);
    return at;
}
static void pk_end(buf *b, size_t at)
{
    unsigned n = (unsigned)(b->n - at);
    b->p[at + 8] = (unsigned char)n; b->p[at + 9] = (unsigned char)(n >> 8);
    b->p[at + 10] = (unsigned char)(n >> 16); b->p[at + 11] = (unsigned char)(n >> 24);
}
/* EstablishConnection (InternalHeader type 2): the initiator's GUID, the acceptor's (zero for a direct format name;
 * the acceptor answers with its own), the initiator's time stamp (copied back), flags 0x0110 (no ping), 512 bytes
 * of padding (0x5A in the answer) */
static void pk_establish(buf *b, const unsigned char *client, const unsigned char *server, unsigned ts, int answer)
{
    size_t at = pk_begin(b, 0x0B, 0xFFFFFFFFu);
    put16(b, 0); put16(b, 2);
    bput(b, client, 16); bput(b, server, 16);
    put32(b, ts); put16(b, 0x0110); put16(b, 0);
    unsigned char pad[512];
    memset(pad, answer ? 0x5A : 0, sizeof pad);
    bput(b, pad, sizeof pad);
    pk_end(b, at);
}
/* ConnectionParameters (type 3): RecoverableAckTimeout, AckTimeout (ms), reserved, WindowSize */
static void pk_connparams(buf *b, unsigned recack, unsigned ack, unsigned window)
{
    size_t at = pk_begin(b, 0x0B, 0xFFFFFFFFu);
    put16(b, 0); put16(b, 3);
    put32(b, recack); put32(b, ack); put16(b, 0); put16(b, window);
    pk_end(b, at);
}

/* ---------------------------------------------------------------- a session */
typedef struct nflight {                /* a message sent, not yet acknowledged */
    char path[4400];
    unsigned useq, rseq;                /* its number among the user / recoverable messages of the session */
    unsigned txseq;                     /* a transactional one: its TxSequenceNumber in the sequence txid */
    unsigned char txid[8];
    double sent;
    int tx, journal, done;
    unsigned char id[20];
} nflight;
typedef struct ntxs { char box[3600]; unsigned last; unsigned char seqid[8]; } ntxs;   /* the transactional sequence of a box */
typedef struct nassign { char path[4400]; unsigned char seqid[8]; unsigned seqno; } nassign;
static ntxs *gtq; static int ngtq;
static nassign *assigned; static int nassigned;
typedef struct nseen { unsigned char src[16]; unsigned char seqid[8]; unsigned last; } nseen;
typedef struct nsess {
    int fd, outgoing;
    char host[260], peer[64], local[64];
    unsigned char peer_guid[16];
    buf in;
    unsigned sent_user, sent_rec;       /* user / recoverable packets sent */
    unsigned recv_user, recv_rec;       /* received */
    unsigned rec_acked;                 /* the recoverable packets received that a SessionHeader acknowledged */
    unsigned recv_user_acked;
    double last_rx, last_tx, opened;
    int need_ack;
    nflight *fl; int nfl;
    ntxs *tq; int ntq;
    unsigned char seqid[8];             /* the TxSequenceID of this session's transactional messages */
    nseen *seen; int nseen;
} nsess;
static nsess *sess[64];
static int nsessions;

static void sess_free(nsess *s)
{
    if (s->fd >= 0) close(s->fd);
    free(s->in.p); free(s->fl); free(s->tq); free(s->seen);
    free(s);
}
static void sess_drop(int i)
{
    net_log("session %s closed (%u sent, %u received)", sess[i]->host, sess[i]->sent_user, sess[i]->recv_user);
    sess_free(sess[i]);
    sess[i] = sess[--nsessions];
}
static int write_all(int fd, const void *p, size_t n)
{
    size_t w = 0;
    while (w < n) {
        ssize_t k = send(fd, (const char *)p + w, n - w, MSG_NOSIGNAL);
        if (k > 0) { w += (size_t)k; continue; }
        if (k < 0 && errno == EINTR) continue;
        if (k < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            struct pollfd pf = { fd, POLLOUT, 0 };
            if (poll(&pf, 1, 10000) <= 0) return -1;
            continue;
        }
        return -1;
    }
    return 0;
}
static int read_exact(int fd, unsigned char *p, size_t n, int ms)
{
    size_t r = 0;
    while (r < n) {
        struct pollfd pf = { fd, POLLIN, 0 };
        int k = poll(&pf, 1, ms);
        if (k <= 0) return -1;
        ssize_t g = recv(fd, p + r, n - r, 0);
        if (g <= 0) { if (g < 0 && errno == EINTR) continue; return -1; }
        r += (size_t)g;
    }
    return 0;
}
static void sess_addrs(nsess *s)
{
    struct sockaddr_storage a; socklen_t l = sizeof a;
    if (!getpeername(s->fd, (struct sockaddr *)&a, &l))
        getnameinfo((struct sockaddr *)&a, l, s->peer, sizeof s->peer, 0, 0, NI_NUMERICHOST);
    l = sizeof a;
    if (!getsockname(s->fd, (struct sockaddr *)&a, &l))
        getnameinfo((struct sockaddr *)&a, l, s->local, sizeof s->local, 0, 0, NI_NUMERICHOST);
}
static unsigned net_ms_since_boot(void) { return (unsigned)(mono() * 1000.0); }
static void sess_new_seqid(nsess *s)
{
    unsigned lo = (unsigned)counter_next(mq_root(), "txseqid"), hi = (unsigned)now_unix();
    s->seqid[0] = (unsigned char)lo; s->seqid[1] = (unsigned char)(lo >> 8); s->seqid[2] = (unsigned char)(lo >> 16); s->seqid[3] = (unsigned char)(lo >> 24);
    s->seqid[4] = (unsigned char)hi; s->seqid[5] = (unsigned char)(hi >> 8); s->seqid[6] = (unsigned char)(hi >> 16); s->seqid[7] = (unsigned char)(hi >> 24);
}
/* a session with HOST (initiator): connect, EstablishConnection, ConnectionParameters; NULL if it cannot */
static nsess *sess_connect(const char *host)
{
    char port[16];
    snprintf(port, sizeof port, "%d", net_port());
    struct addrinfo hints, *res = 0, *ai;
    memset(&hints, 0, sizeof hints);
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &res)) { net_log("%s: no address", host); return 0; }
    int fd = -1;
    for (ai = res; ai && fd < 0; ai = ai->ai_next) {
        fd = socket(ai->ai_family, ai->ai_socktype | SOCK_CLOEXEC | SOCK_NONBLOCK, ai->ai_protocol);
        if (fd < 0) continue;
        if (connect(fd, ai->ai_addr, ai->ai_addrlen) < 0 && errno != EINPROGRESS) { close(fd); fd = -1; continue; }
        struct pollfd pf = { fd, POLLOUT, 0 };
        int err = 0; socklen_t el = sizeof err;
        if (poll(&pf, 1, 4000) <= 0 || getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &el) || err) { close(fd); fd = -1; }
    }
    freeaddrinfo(res);
    if (fd < 0) { net_log("%s: cannot connect", host); return 0; }
    int one = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
    mq_root();
    static const unsigned char zero[16];
    buf b = { 0, 0, 0 };
    unsigned ts = net_ms_since_boot();
    pk_establish(&b, machine_guid, zero, ts, 0);
    unsigned char ans[572];
    if (write_all(fd, b.p, b.n) || read_exact(fd, ans, 572, 8000) || get32(ans + 4) != NET_LIOR || get32(ans + 8) != 572
        || (get16(ans + 18) & 0xF) != 2) {
        net_log("%s: no EstablishConnection answer", host); free(b.p); close(fd); return 0;
    }
    b.n = 0;
    pk_connparams(&b, 500, 20000, 64);
    unsigned char cp[32];
    if (write_all(fd, b.p, b.n) || read_exact(fd, cp, 32, 8000) || get32(cp + 4) != NET_LIOR || (get16(cp + 18) & 0xF) != 3) {
        net_log("%s: no ConnectionParameters answer", host); free(b.p); close(fd); return 0;
    }
    free(b.p);
    nsess *s = calloc(1, sizeof *s);
    s->fd = fd; s->outgoing = 1;
    snprintf(s->host, sizeof s->host, "%s", host);
    memcpy(s->peer_guid, ans + 36, 16);
    s->opened = s->last_rx = s->last_tx = mono();
    sess_addrs(s);
    sess_new_seqid(s);
    net_log("session %s open (local %s, peer %s)", host, s->local, s->peer);
    return s;
}
/* an accepted connection (acceptor): EstablishConnection and ConnectionParameters answered */
static nsess *sess_accept(int fd)
{
    unsigned char req[572], cp[32];
    int one = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
    if (read_exact(fd, req, 572, 8000) || get32(req + 4) != NET_LIOR || get32(req + 8) != 572 || (get16(req + 18) & 0xF) != 2) {
        net_log("accept: no EstablishConnection"); close(fd); return 0;
    }
    mq_root();
    buf b = { 0, 0, 0 };
    pk_establish(&b, req + 20, machine_guid, get32(req + 52), 1);
    b.p[b.n - 512 - 4] = req[56]; b.p[b.n - 512 - 3] = req[57];     /* (the flags of the request, as MSMQ echoes them) */
    if (write_all(fd, b.p, b.n) || read_exact(fd, cp, 32, 8000) || get32(cp + 4) != NET_LIOR || (get16(cp + 18) & 0xF) != 3) {
        net_log("accept: no ConnectionParameters"); free(b.p); close(fd); return 0;
    }
    b.n = 0;
    pk_connparams(&b, get32(cp + 20), get32(cp + 24), get16(cp + 30));
    if (write_all(fd, b.p, b.n)) { free(b.p); close(fd); return 0; }
    free(b.p);
    nsess *s = calloc(1, sizeof *s);
    s->fd = fd;
    memcpy(s->peer_guid, req + 20, 16);
    s->opened = s->last_rx = s->last_tx = mono();
    sess_addrs(s);
    snprintf(s->host, sizeof s->host, "%s", s->peer);
    sess_new_seqid(s);
    net_log("session from %s (local %s)", s->peer, s->local);
    return s;
}
/* SessionAck (type 1): what this side received (all user packets up to AckSequenceNumber; the recoverable ones from
 * RecoverableMsgAckSeqNumber on, one bit each, stored) and what it sent */
static int sess_send_ack(nsess *s)
{
    buf b = { 0, 0, 0 };
    size_t at = pk_begin(&b, 0x1B, 0xFFFFFFFFu);
    put16(&b, 0); put16(&b, 1);
    unsigned base = 0, bits = 0;
    if (s->recv_rec > s->rec_acked) {
        base = s->rec_acked + 1;
        unsigned k = s->recv_rec - s->rec_acked;
        if (k > 32) k = 32;
        bits = k == 32 ? 0xFFFFFFFFu : (1u << k) - 1;
        s->rec_acked += k;
    }
    put16(&b, s->recv_user); put16(&b, base); put32(&b, bits);
    put16(&b, s->sent_user); put16(&b, s->sent_rec); put16(&b, 64); put16(&b, 0);
    pk_end(&b, at);
    int r = write_all(s->fd, b.p, b.n);
    free(b.p);
    s->need_ack = s->recv_rec > s->rec_acked;
    s->recv_user_acked = s->recv_user;
    s->last_tx = mono();
    return r;
}

/* ---------------------------------------------------------------- user messages */
/* a DirectQueueFormatName: u16 size in bytes with the terminating zero, the UTF-16 name, zero; on 4 bytes */
static void put_direct(buf *b, size_t pkt0, const char *s)
{
    unsigned short w[1100];
    int n = u8_to_u16(s, w, 1000);
    w[n++] = 0;
    put16(b, (unsigned)n * 2);
    for (int i = 0; i < n; i++) put16(b, w[i]);
    pad4(b, pkt0);
}
/* the name MSMQ's packets carry for a format name: "DIRECT=TCP:a\private$\q" -> "TCP:a\private$\q"; a queue of this
 * computer (admin / response queue of a message to another computer) -> TCP:<our address on that session> */
static int wire_name(const char *fmt, const char *local_addr, char *out, int cap)
{
    if (!fmt || !*fmt) return 0;
    qtarget t;
    if (!resolve_format(fmt, &t) && (t.kind == QT_QUEUE || t.kind == QT_QJOURNAL)) {
        qprops p;
        if (qprops_read(t.qdir, &p)) { qprops_free(&p); return 0; }
        snprintf(out, (size_t)cap, "TCP:%s\\private$\\%s%s", local_addr && *local_addr ? local_addr : "127.0.0.1",
                 p.name ? p.name : t.name, t.kind == QT_QJOURNAL ? ";journal" : "");
        qprops_free(&p);
        return 1;
    }
    if (strncasecmp(fmt, "DIRECT=", 7)) return 0;
    snprintf(out, (size_t)cap, "%s", fmt + 7);
    return 1;
}
typedef struct ntxh { unsigned flags, seqno, prev; unsigned char seqid[8]; } ntxh;
/* the UserMessage packet of m (BaseHeader, UserHeader, TransactionHeader, MessagePropertiesHeader) */
static void pk_user(buf *b, const mqmsg *m, const char *destw, const char *adminw, const char *respw, const ntxh *tx)
{
    unsigned prio = tx ? 0 : (unsigned)(m->prio < 0 ? 0 : m->prio > 7 ? 7 : m->prio);
    unsigned ttrq = NET_TTRQ_DEFAULT;
    if (m->maxreach != MQ_INFINITE && m->maxreach >= 0) {
        double left = m->senttime + m->maxreach - now_unix();
        ttrq = left < 1 ? 1 : (unsigned)left;
    }
    size_t at = pk_begin(b, prio, ttrq);
    static const unsigned char zero[20];
    bput(b, m->has_src ? m->srcguid : machine_guid, 16);
    bput(b, zero, 16);
    put32(b, m->maxrecv == MQ_INFINITE || m->maxrecv < 0 ? 0xFFFFFFFFu : (unsigned)m->maxrecv);
    put32(b, (unsigned)m->senttime);
    put32(b, get32(m->id + 16));
    unsigned uf = (7u << 10) | (1u << 21);
    if (tx || m->delivery == 1) uf |= 1u << 5;
    if (m->journal & 1) uf |= 1u << 8;          /* MQMSG_DEADLETTER: negative source journaling */
    if (m->journal & 2) uf |= 1u << 9;          /* MQMSG_JOURNAL: positive source journaling */
    if (adminw) uf |= 7u << 13;
    if (respw) uf |= 7u << 16;
    if (tx) uf |= 1u << 20;
    put32(b, uf);
    put_direct(b, at, destw);
    if (adminw) put_direct(b, at, adminw);
    if (respw) put_direct(b, at, respw);
    if (tx) { put32(b, tx->flags); bput(b, tx->seqid, 8); put32(b, tx->seqno); put32(b, tx->prev); }
    unsigned short lw[260];
    int ln = m->label && *m->label ? u8_to_u16(m->label, lw, 249) : 0;
    if (ln) lw[ln++] = 0;
    put8(b, (unsigned)m->ack & 0x0F);
    put8(b, (unsigned)ln);
    put16(b, (unsigned)(m->msgclass > 0 ? m->msgclass : m->cls > 0 ? m->cls : 0));
    bput(b, m->has_corr ? m->corr : zero, 20);
    put32(b, (unsigned)m->bodyvt);
    put32(b, (unsigned)m->appspecific);
    put32(b, (unsigned)m->nbody); put32(b, (unsigned)m->nbody);
    put32(b, 0);                                /* PrivacyLevel: none */
    put32(b, (unsigned)m->hashalg); put32(b, (unsigned)m->encalg);
    put32(b, (unsigned)m->next);
    for (int i = 0; i < ln; i++) put16(b, lw[i]);
    if (m->next) bput(b, m->ext, (size_t)m->next);
    if (m->nbody) bput(b, m->body, (size_t)m->nbody);
    pad4(b, at);
    pk_end(b, at);
}
/* a queue in a UserHeader: its kind (DQ / AQ / RQ) -> a format name; the offset moves on */
static int rd_queue(const unsigned char *p, int n, int *off, int kind, const unsigned char *src, const unsigned char *qm,
                    char *out, int cap)
{
    int o = *off;
    char g[40];
    out[0] = 0;
    switch (kind) {
    case 7: {
        if (o + 2 > n) return -1;
        int sz = (int)get16(p + o);
        if (o + 2 + sz > n) return -1;
        char *s = u16_to_u8(p + o + 2, sz / 2);
        snprintf(out, (size_t)cap, "DIRECT=%s", s);
        free(s);
        o += 2 + sz;
        o = (o + 3) & ~3;
        break;
    }
    case 2: case 3: case 4:
        if (o + 4 > n) return -1;
        guid_text(kind == 2 ? src : qm, g);
        memmove(g, g + 1, 36); g[36] = 0;
        snprintf(out, (size_t)cap, "PRIVATE=%s\\%08x", g, get32(p + o));
        o += 4;
        break;
    case 5:
        if (o + 16 > n) return -1;
        guid_text(p + o, g); memmove(g, g + 1, 36); g[36] = 0;
        snprintf(out, (size_t)cap, "PUBLIC=%s", g);
        o += 16;
        break;
    case 6:
        if (o + 20 > n) return -1;
        guid_text(p + o, g); memmove(g, g + 1, 36); g[36] = 0;
        snprintf(out, (size_t)cap, "PRIVATE=%s\\%08x", g, get32(p + o + 16));
        o += 20;
        break;
    case 0: case 1: break;
    default: return -1;
    }
    *off = o;
    return 0;
}
/* a UserMessage packet -> m (dest: its destination queue, a format name); tx->flags = 0: not transactional */
static int parse_user(const unsigned char *p, int n, mqmsg *m, char *dest, int dcap, ntxh *tx)
{
    msg_init(m);
    memset(tx, 0, sizeof *tx);
    if (n < 64) return -1;
    unsigned bf = get16(p + 2), ttrq = get32(p + 12);
    const unsigned char *src = p + 16, *qm = p + 32;
    unsigned ttbr = get32(p + 48), sent = get32(p + 52), mid = get32(p + 56), uf = get32(p + 60);
    int o = 64;
    char admin[1400], resp[1400];
    if (rd_queue(p, n, &o, (int)((uf >> 10) & 7), src, qm, dest, dcap)) return -1;
    if (rd_queue(p, n, &o, (int)((uf >> 13) & 7), src, qm, admin, sizeof admin)) return -1;
    int rq = (int)((uf >> 16) & 7);
    if (rd_queue(p, n, &o, rq >= 2 ? rq : 0, src, qm, resp, sizeof resp)) return -1;
    if (rq == 1) snprintf(resp, sizeof resp, "%s", admin);
    if (uf & (1u << 22)) o += 16;               /* ConnectorType */
    if (uf & (1u << 20)) {                      /* TransactionHeader */
        if (o + 20 > n) return -1;
        tx->flags = get32(p + o) | 0x80000000u; memcpy(tx->seqid, p + o + 4, 8);
        tx->seqno = get32(p + o + 12); tx->prev = get32(p + o + 16);
        o += 20 + ((get32(p + o) & 1) ? 16 : 0);
    }
    if (uf & (1u << 19)) {                      /* SecurityHeader: skipped (no authentication / encryption here) */
        if (o + 16 > n) return -1;
        int sz = 16 + (int)get16(p + o + 2) + (int)get16(p + o + 4) + (int)get16(p + o + 6) + (int)get32(p + o + 8) + (int)get32(p + o + 12);
        o += (sz + 3) & ~3;
    }
    if (!(uf & (1u << 21)) || o + 56 > n) return -1;
    const unsigned char *h = p + o;
    int lab = h[1];
    unsigned bodyvt = get32(h + 24), app = get32(h + 28), msize = get32(h + 32), ext = get32(h + 52);
    if (o + 56 + lab * 2 + (int)ext + (int)msize > n) return -1;
    m->prio = (int)(bf & 7);
    m->maxreach = ttrq == 0xFFFFFFFFu ? MQ_INFINITE : (vb_i32)ttrq;
    m->maxrecv = ttbr == 0xFFFFFFFFu ? MQ_INFINITE : (vb_i32)ttbr;
    m->senttime = sent;
    m->arrivedtime = now_unix();
    memcpy(m->id, src, 16); memcpy(m->id + 16, p + 56, 4); m->has_id = 1; (void)mid;
    memcpy(m->srcguid, src, 16); m->has_src = 1;
    m->delivery = ((uf >> 5) & 3) ? 1 : 0;
    m->journal = ((uf >> 8) & 1 ? 1 : 0) | ((uf >> 9) & 1 ? 2 : 0);
    m->ack = h[0] & 0x0F;
    m->cls = m->msgclass = (int)get16(h + 2);
    static const unsigned char zero[20];
    if (memcmp(h + 4, zero, 20)) { memcpy(m->corr, h + 4, 20); m->has_corr = 1; }
    m->bodyvt = (int)bodyvt;
    m->appspecific = (vb_i32)app;
    m->privlevel = (int)get32(h + 40);
    m->hashalg = (int)get32(h + 44); m->encalg = (int)get32(h + 48);
    m->senderidtype = 0;
    const unsigned char *q = h + 56;
    if (lab) m->label = u16_to_u8(q, lab);
    q += lab * 2;
    if (ext) { m->ext = malloc(ext); memcpy(m->ext, q, ext); m->next = (int)ext; q += ext; }
    m->body = malloc(msize ? msize : 1);
    if (msize) memcpy(m->body, q, msize);
    m->nbody = (int)msize;
    if (*admin) m->admin = xstrdup(admin);
    if (*resp) m->resp = xstrdup(resp);
    m->dest = xstrdup(dest);
    if (tx->flags) {
        memcpy(m->txid, src, 16);
        unsigned id = (tx->flags >> 4) & 0xFFFFF;
        memcpy(m->txid + 16, &id, 4);
        m->has_txid = 1;
        m->first_tx = (tx->flags & 4) ? 1 : 0;
        m->last_tx = (tx->flags & 8) ? 1 : 0;
        m->prio = 0;
    }
    return 0;
}
/* OrderAck: "QM Ordering Ack" to the sender's order queue, for the transactional message m (as Windows sends it) */
static void pk_orderack(buf *b, nsess *s, const mqmsg *m, const char *destfmt, const ntxh *tx)
{
    size_t at = pk_begin(b, 0, NET_TTRQ_DEFAULT);
    static const unsigned char zero[16];
    bput(b, machine_guid, 16); bput(b, zero, 16);
    put32(b, 0xFFFFFFFFu); put32(b, (unsigned)now_unix());
    put32(b, (unsigned)msgid_next());
    put32(b, (1u << 5) | (7u << 10) | (7u << 16) | (1u << 21));
    char oq[200];
    snprintf(oq, sizeof oq, "TCP:%s\\PRIVATE$\\order_queue$", s->peer);
    put_direct(b, at, oq);
    put_direct(b, at, !strncasecmp(destfmt, "DIRECT=", 7) ? destfmt + 7 : destfmt);
    static const char lab[] = "QM Ordering Ack";
    put8(b, 0); put8(b, (unsigned)sizeof lab); put16(b, 0x8000);
    bput(b, m->id, 20);
    put32(b, 0); put32(b, 0); put32(b, 36); put32(b, 36);
    put32(b, 0); put32(b, 0); put32(b, 0); put32(b, 0);
    for (size_t i = 0; i < sizeof lab; i++) put16(b, (unsigned char)lab[i]);
    bput(b, tx->seqid, 8); put32(b, tx->seqno); put32(b, tx->prev); bput(b, m->id, 20);
    pad4(b, at);
    pk_end(b, at);
}

/* ---------------------------------------------------------------- a message that came: into a queue of this computer */
/* 1: stored (or a duplicate of a transactional message already stored), 0: no such queue / not its kind (dropped) */
static int net_store(nsess *s, mqmsg *m, const char *dest, const ntxh *tx)
{
    if (tx->flags) {                            /* the same transactional message again (its OrderAck was lost) */
        for (int i = 0; i < s->nseen; i++)
            if (!memcmp(s->seen[i].src, m->srcguid, 16) && !memcmp(s->seen[i].seqid, tx->seqid, 8)) {
                if (tx->seqno <= s->seen[i].last) return 1;
                s->seen[i].last = tx->seqno;
                goto fresh;
            }
        s->seen = realloc(s->seen, sizeof *s->seen * (size_t)(s->nseen + 1));
        memcpy(s->seen[s->nseen].src, m->srcguid, 16); memcpy(s->seen[s->nseen].seqid, tx->seqid, 8);
        s->seen[s->nseen++].last = tx->seqno;
    }
fresh:;
    /* the queue: the private queue of the name after the computer's (any address: the message came to us) */
    const char *r = !strncasecmp(dest, "DIRECT=", 7) ? strchr(dest, '\\') : 0;
    qtarget t;
    char name[400] = "";
    if (r) {
        const char *b2 = strchr(r + 1, '\\');
        if (b2 && (size_t)(b2 - r - 1) == 8 && !strncasecmp(r + 1, "private$", 8)) snprintf(name, sizeof name, "%s", b2 + 1);
        char *semi = strchr(name, ';');
        if (semi) *semi = 0;
        if (!*name) { net_log("%s: %s: not a private queue", s->peer, dest); return 0; }
        target_local(&t, QT_QUEUE, name);
    } else if (resolve_format(dest, &t) || t.kind != QT_QUEUE) { net_log("%s: %s: no such queue", s->peer, dest); return 0; }
    qprops p;
    if (qprops_read(t.qdir, &p)) { qprops_free(&p); net_log("%s: %s: no such queue", s->peer, dest); return 0; }
    int qtx = p.transactional, qj = p.journal;
    qprops_free(&p);
    (void)qj;
    if ((tx->flags != 0) != (qtx != 0)) { net_log("%s: %s: transactional %d to a queue of transactional %d: dropped", s->peer, dest, tx->flags != 0, qtx); return 0; }
    m->received = 0;
    box_ensure(t.box);
    int lk = box_lock(t.box);
    int ok = box_put(t.box, m, 0) == 0;
    file_unlock(lk);
    if (ok && (m->ack & 1)) send_ack(m, 2, 0);  /* MQMSG_ACKNOWLEDGMENT_POS_ARRIVAL: back to its admin queue */
    net_log("%s: message %u into %s (%d bytes, %s)", s->peer, get32(m->id + 16), name, m->nbody, tx->flags ? "tx" : m->delivery ? "recoverable" : "express");
    return ok;
}

/* ---------------------------------------------------------------- the packets of a session */
static int flight_find_id(nsess *s, const unsigned char *id)
{
    for (int i = 0; i < s->nfl; i++) if (!s->fl[i].done && s->fl[i].tx && !memcmp(s->fl[i].id, id, 20)) return i;
    return -1;
}
static void flight_done(nflight *f)
{
    if (f->done) return;
    f->done = 1;
    /* the box of the file: its lock while the file goes */
    char box[4400];
    snprintf(box, sizeof box, "%s", f->path);
    char *sl = strrchr(box, '/');
    if (sl) { *sl = 0; sl = strrchr(box, '/'); if (sl) *sl = 0; }
    int lk = box_lock(box);
    if (f->journal & 2) {                       /* MQMSG_JOURNAL: a copy into the computer's journal */
        mqmsg m;
        if (msg_read(f->path, &m) == 0) { qtarget j; target_machine(&j, QT_MJOURNAL); deliver_box(j.box, &m); msg_free(&m); }
    }
    unlink(f->path);
    file_unlock(lk);
    for (int i = 0; i < nassigned; i++)
        if (!strcmp(assigned[i].path, f->path)) { assigned[i] = assigned[--nassigned]; break; }
}
static void sess_session_header(nsess *s, const unsigned char *h)
{
    unsigned ackseq = get16(h), rbase = get16(h + 2), rbits = get32(h + 4);
    for (int i = 0; i < s->nfl; i++) {
        nflight *f = &s->fl[i];
        if (f->done || f->tx) continue;
        if (!f->rseq) { if (f->useq <= ackseq) flight_done(f); }
        else if (rbase && f->rseq >= rbase && f->rseq < rbase + 32 && (rbits >> (f->rseq - rbase) & 1)) flight_done(f);
    }
}
/* an order acknowledgement (its 36 bytes: sequence, number, previous, message id) applied to the messages of this
 * process in flight; 1: one of them */
static int orderack_apply(const unsigned char *body)
{
    static const unsigned char zero[20];
    int hit = 0;
    for (int k = 0; k < nsessions; k++) {
        nsess *s = sess[k];
        if (memcmp(body + 16, zero, 20)) {
            int i = flight_find_id(s, body + 16);
            if (i >= 0) { flight_done(&s->fl[i]); hit = 1; }
        } else {
            unsigned upto = get32(body + 8);
            for (int i = 0; i < s->nfl; i++)
                if (s->fl[i].tx && !s->fl[i].done && !memcmp(s->fl[i].txid, body, 8) && s->fl[i].txseq <= upto) { flight_done(&s->fl[i]); hit = 1; }
        }
    }
    return hit;
}
static void orderack_note(const unsigned char *body)
{
    char d[3300], p[3500], tmp[3500];
    snprintf(d, sizeof d, "%s/q/.out/.acks", mq_root());
    mkdirs(d);
    static unsigned ctr;
    snprintf(p, sizeof p, "%s/%d-%u.ack", d, (int)getpid(), ++ctr);
    snprintf(tmp, sizeof tmp, "%s/q/.out", mq_root());
    write_file_atomic(tmp, p, body, 36, 0);
}
/* the notes of the listener: applied (and gone), old ones gone */
static void orderack_notes(void)
{
    char d[3300];
    snprintf(d, sizeof d, "%s/q/.out/.acks", mq_root());
    DIR *dd = opendir(d);
    if (!dd) return;
    struct dirent *e;
    while ((e = readdir(dd))) {
        size_t l = strlen(e->d_name);
        if (e->d_name[0] == '.' || l < 5 || strcmp(e->d_name + l - 4, ".ack")) continue;
        char p[3600];
        snprintf(p, sizeof p, "%s/%s", d, e->d_name);
        long n = 0;
        char *b = read_file(p, &n);
        struct stat st;
        int old = !stat(p, &st) && st.st_mtime + 600 < time(0);
        if (b && n == 36 && orderack_apply((unsigned char *)b)) unlink(p);
        else if (old || !b) unlink(p);
        free(b);
    }
    closedir(dd);
}
/* one packet of the stream; -1: close the session */
static int sess_packet(nsess *s, const unsigned char *p, int n)
{
    unsigned bf = get16(p + 2);
    if (bf & 8) {                               /* internal: SessionAck */
        if (n >= 36 && (get16(p + 18) & 0xF) == 1) sess_session_header(s, p + 20);
        return 0;
    }
    int body = (int)get32(p + 8);
    if (bf & 0x10) sess_session_header(s, p + body);
    s->recv_user++;
    mqmsg m;
    char dest[1400];
    ntxh tx;
    if (parse_user(p, body, &m, dest, sizeof dest, &tx)) { net_log("%s: a packet I cannot read (%d bytes)", s->peer, body); msg_free(&m); return -1; }
    if (m.delivery) s->recv_rec++;
    s->need_ack = 1;
    if (m.label && !strcmp(m.label, "QM Ordering Ack") && (m.msgclass == 0x8000 || m.msgclass == 0xFF) && m.nbody >= 36) {
        /* the order acknowledgement of ours: of one message (its id), or of all of a sequence up to a number */
        /* (Windows may send it on a session it opened to us - the listener's - rather than on ours: then the
           listener leaves it in q/.out/.acks/ for the delivery process) */
        if (!orderack_apply(m.body)) orderack_note(m.body);
        net_log("%s: order ack (class %x) of message %u / up to %u", s->peer, m.msgclass, get32(m.body + 32), get32(m.body + 8));
    } else {
        net_store(s, &m, dest, &tx);
        if (tx.flags) {                         /* stored or not: its order acknowledgement, so the sender stops */
            buf b = { 0, 0, 0 };
            pk_orderack(&b, s, &m, dest, &tx);
            if (write_all(s->fd, b.p, b.n) == 0) { s->sent_user++; s->sent_rec++; s->last_tx = mono(); }
            free(b.p);
        }
    }
    msg_free(&m);
    return 0;
}
/* what came on the socket; -1: the session ended */
static int sess_input(nsess *s)
{
    unsigned char tmp[65536];
    for (;;) {
        ssize_t g = recv(s->fd, tmp, sizeof tmp, MSG_DONTWAIT);
        if (g > 0) { bput(&s->in, tmp, (size_t)g); s->last_rx = mono(); continue; }
        if (g == 0) return -1;
        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
        return -1;
    }
    size_t at = 0;
    while (s->in.n - at >= 16) {
        const unsigned char *p = s->in.p + at;
        if (p[0] != 0x10 || get32(p + 4) != NET_LIOR) { net_log("%s: not MSMQ's protocol", s->peer); return -1; }
        unsigned bf = get16(p + 2), size = get32(p + 8);
        if (size < 16 || size > NET_MAXPKT) return -1;
        size_t total = size + (!(bf & 8) && (bf & 0x10) ? 16 : 0);
        if (s->in.n - at < total) break;
        if (sess_packet(s, p, (int)total)) return -1;
        at += total;
    }
    if (at) { memmove(s->in.p, s->in.p + at, s->in.n - at); s->in.n -= at; }
    return 0;
}

/* ---------------------------------------------------------------- sending what the outgoing boxes hold */
static nsess *sess_for(const char *host, int connect_now)
{
    for (int i = 0; i < nsessions; i++) if (sess[i]->outgoing && strieq(sess[i]->host, host)) return sess[i];
    if (!connect_now || nsessions >= 64) return 0;
    nsess *s = sess_connect(host);
    if (s) sess[nsessions++] = s;
    return s;
}
typedef struct ndown { char host[260]; double until; } ndown;
static ndown downs[32];
static int ndowns;
static int host_down(const char *h)
{
    for (int i = 0; i < ndowns; i++) if (strieq(downs[i].host, h)) return mono() < downs[i].until;
    return 0;
}
static void host_mark_down(const char *h)
{
    int i;
    for (i = 0; i < ndowns && !strieq(downs[i].host, h); i++) ;
    if (i == ndowns) { if (ndowns == 32) i = 0; else ndowns++; }
    snprintf(downs[i].host, sizeof downs[i].host, "%s", h);
    downs[i].until = mono() + 5;
}
static int in_flight(const char *path)
{
    for (int i = 0; i < nsessions; i++)
        for (int j = 0; j < sess[i]->nfl; j++) if (!sess[i]->fl[j].done && !strcmp(sess[i]->fl[j].path, path)) return 1;
    return 0;
}
/* the host of a direct format name (TCP:address / OS:name), else 0 */
static int fmt_host(const char *fmt, char *host, int cap)
{
    if (!fmt || strncasecmp(fmt, "DIRECT=", 7)) return 0;
    const char *c = strchr(fmt + 7, ':'), *bs = c ? strchr(c, '\\') : 0;
    if (!c || !bs) return 0;
    char proto[8];
    snprintf(proto, sizeof proto, "%.*s", (int)(c - fmt - 7), fmt + 7);
    if (!strieq(proto, "TCP") && !strieq(proto, "OS")) return 0;
    snprintf(host, (size_t)cap, "%.*s", (int)(bs - c - 1), c + 1);
    return *host != 0;
}
/* one pass over q/.out/: the messages not yet sent; returns how many messages wait (sent or not) */
static int deliver_pass(void)
{
    char od[3200];
    snprintf(od, sizeof od, "%s/q/.out", mq_root());
    DIR *d = opendir(od);
    if (!d) return 0;
    int waiting = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        char box[3600];
        snprintf(box, sizeof box, "%s/%s", od, e->d_name);
        struct stat st;
        if (stat(box, &st) || !S_ISDIR(st.st_mode)) continue;
        char **v;
        int lk = box_lock(box);
        box_recover(box);
        int n = box_names(box, "m", &v);
        file_unlock(lk);
        for (int i = 0; i < n; i++) {
            char path[4400];
            snprintf(path, sizeof path, "%s/m/%s", box, v[i]);
            waiting++;
            if (in_flight(path)) continue;
            mqmsg m;
            if (msg_read(path, &m)) continue;
            if (m.maxreach != MQ_INFINITE && m.maxreach >= 0 && m.senttime + m.maxreach < now_unix()) {
                lk = box_lock(box); unlink(path); file_unlock(lk);
                msg_expired(&m);                /* (dead letter / NACK: not delivered in time) */
                msg_free(&m); waiting--;
                continue;
            }
            char host[260];
            if (!fmt_host(m.dest, host, sizeof host) || host_down(host)) { msg_free(&m); continue; }
            nsess *s = sess_for(host, 1);
            if (!s) { host_mark_down(host); msg_free(&m); continue; }
            char destw[1400], adminw[1400], respw[1400];
            wire_name(m.dest, s->local, destw, sizeof destw);
            int ha = wire_name(m.admin, s->local, adminw, sizeof adminw), hr = wire_name(m.resp, s->local, respw, sizeof respw);
            ntxh tx, *txp = 0;
            if (m.has_txid) {
                /* (the sequence of the box and the message's number in it: kept by the process, so that a message
                   sent again in a new session has its number again - the receiver drops a duplicate) */
                int a;
                for (a = 0; a < nassigned && strcmp(assigned[a].path, path); a++) ;
                if (a == nassigned) {
                    int k;
                    for (k = 0; k < ngtq && strcmp(gtq[k].box, box); k++) ;
                    if (k == ngtq) {
                        gtq = realloc(gtq, sizeof *gtq * (size_t)(k + 1));
                        snprintf(gtq[k].box, sizeof gtq[k].box, "%s", box); gtq[k].last = 0;
                        sess_new_seqid(s); memcpy(gtq[k].seqid, s->seqid, 8);
                        ngtq++;
                    }
                    assigned = realloc(assigned, sizeof *assigned * (size_t)(nassigned + 1));
                    snprintf(assigned[a].path, sizeof assigned[a].path, "%s", path);
                    memcpy(assigned[a].seqid, gtq[k].seqid, 8);
                    assigned[a].seqno = ++gtq[k].last;
                    nassigned++;
                }
                memset(&tx, 0, sizeof tx);
                unsigned id = get32(m.txid + 16) & 0xFFFFF;
                tx.flags = 0x02 | (m.first_tx ? 0x04 : 0) | (m.last_tx ? 0x08 : 0) | (id << 4);
                memcpy(tx.seqid, assigned[a].seqid, 8);
                tx.seqno = assigned[a].seqno; tx.prev = tx.seqno - 1;
                txp = &tx;
            }
            buf b = { 0, 0, 0 };
            pk_user(&b, &m, destw, ha ? adminw : 0, hr ? respw : 0, txp);
            if (write_all(s->fd, b.p, b.n)) {
                net_log("%s: send failed", host);
                for (int k = 0; k < nsessions; k++) if (sess[k] == s) { sess_drop(k); break; }
                host_mark_down(host);
            } else {
                s->sent_user++;
                if (txp || m.delivery == 1) s->sent_rec++;
                s->fl = realloc(s->fl, sizeof *s->fl * (size_t)(s->nfl + 1));
                nflight *f = &s->fl[s->nfl++];
                memset(f, 0, sizeof *f);
                snprintf(f->path, sizeof f->path, "%s", path);
                f->useq = s->sent_user;
                f->rseq = txp || m.delivery == 1 ? s->sent_rec : 0;
                f->tx = txp != 0; f->journal = m.journal;
                f->txseq = txp ? txp->seqno : 0;
                f->sent = mono();
                if (txp) memcpy(f->txid, txp->seqid, 8);
                memcpy(f->id, m.id, 20);
                s->last_tx = mono();
                net_log("%s: sent message %u (%s, %d bytes)", host, get32(m.id + 16), txp ? "tx" : m.delivery ? "recoverable" : "express", m.nbody);
            }
            free(b.p);
            msg_free(&m);
        }
        names_free(v, n);
    }
    closedir(d);
    return waiting;
}

/* ---------------------------------------------------------------- the loop of the delivery process / the listener */
static void net_loop(int lfd, int deliver, double idle_exit)
{
    double last_activity = mono();
    signal(SIGPIPE, SIG_IGN);
    for (;;) {
        int waiting = deliver ? deliver_pass() : 0;
        if (deliver) orderack_notes();
        struct pollfd pf[66];
        int np = 0;
        if (lfd >= 0) { pf[np].fd = lfd; pf[np].events = POLLIN; pf[np].revents = 0; np++; }
        for (int i = 0; i < nsessions; i++) { pf[np].fd = sess[i]->fd; pf[np].events = POLLIN; pf[np].revents = 0; np++; }
        poll(pf, (nfds_t)np, 200);
        int k = 0;
        if (lfd >= 0) {
            if (pf[0].revents & POLLIN) {
                int fd = accept(lfd, 0, 0);
                if (fd >= 0) {
                    fcntl(fd, F_SETFD, FD_CLOEXEC);
                    nsess *s = nsessions < 64 ? sess_accept(fd) : (close(fd), (nsess *)0);
                    if (s) { int fl = fcntl(s->fd, F_GETFL); fcntl(s->fd, F_SETFL, fl | O_NONBLOCK); sess[nsessions++] = s; last_activity = mono(); }
                }
            }
            k = 1;
        }
        int nbefore = nsessions;
        for (int i = nbefore - 1; i >= 0; i--) {
            nsess *s = sess[i];
            int idx = k + i;
            if (idx < np && pf[idx].fd == s->fd && (pf[idx].revents & (POLLIN | POLLHUP | POLLERR))) {
                if (sess_input(s)) { sess_drop(i); continue; }
                last_activity = mono();
            }
        }
        double now = mono();
        for (int i = nsessions - 1; i >= 0; i--) {
            nsess *s = sess[i];
            /* SessionAck: half a second after what came (MSMQ's RecoverableAckTimeout), at once after 32 packets */
            if ((s->need_ack || s->recv_user != s->recv_user_acked) && (now - s->last_rx > 0.5 || s->recv_user - s->recv_user_acked >= 32))
                if (sess_send_ack(s)) { sess_drop(i); continue; }
            int pending = 0;
            double oldest = now;
            for (int j = 0; j < s->nfl; j++) if (!s->fl[j].done) { pending++; if (s->fl[j].sent < oldest) oldest = s->fl[j].sent; }
            if (pending && now - oldest > 60) { net_log("%s: no acknowledgement for 60 s: a new session", s->host); sess_drop(i); continue; }
            if (pending) last_activity = now;
            if (!pending && s->nfl) { free(s->fl); s->fl = 0; s->nfl = 0; }
            /* a session of ours: closed when nothing waits and all is acknowledged (2 s), or no answer for 60 s with
               messages pending (they go again in a new session) */
            int quiet = !s->need_ack && s->recv_user == s->recv_user_acked && now - s->last_tx > 2 && now - s->last_rx > 2;
            if (s->outgoing && ((!pending && !waiting && quiet) || (!pending && now - s->last_tx > 30 && now - s->last_rx > 30)
                                || (pending && now - s->last_rx > 60)))
                { sess_drop(i); continue; }
            if (!s->outgoing && now - s->last_rx > 600) { sess_drop(i); continue; }
        }
        if (lfd < 0 && !waiting && !nsessions) return;
        if (lfd < 0 && now - last_activity > (idle_exit > 0 ? idle_exit : 60)) return;
        if (lfd >= 0 && idle_exit > 0 && !nsessions && now - last_activity > idle_exit) return;
    }
}
/* a background process of its own (twice forked: no zombie, not ended with the program) */
static int net_daemon(void)
{
    pid_t p = fork();
    if (p < 0) return -1;
    if (p > 0) { int st; waitpid(p, &st, 0); return 1; }
    if (fork() != 0) _exit(0);
    setsid();
    int nul = open("/dev/null", O_RDWR);
    if (nul >= 0) { dup2(nul, 0); dup2(nul, 1); dup2(nul, 2); if (nul > 2) close(nul); }
    long mx = sysconf(_SC_OPEN_MAX);
    for (int fd = 3; fd < (mx > 0 && mx < 65536 ? mx : 4096); fd++) close(fd);
    nsessions = 0; ndowns = 0;
    return 0;
}
/* after a Send to another computer: the delivery process, unless one runs for this store */
static void net_kick(void)
{
    char lp[3300];
    snprintf(lp, sizeof lp, "%s/q/.out", mq_root());
    mkdirs(lp);
    snprintf(lp, sizeof lp, "%s/q/.out/deliver.lock", mq_root());
    int fd = open(lp, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (fd < 0) return;
    if (flock(fd, LOCK_EX | LOCK_NB) < 0) { close(fd); return; }
    flock(fd, LOCK_UN); close(fd);
    if (net_daemon() != 0) return;
    fd = open(lp, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB) < 0) _exit(0);
    net_log("delivery process");
    for (;;) {
        net_loop(-1, 1, 60);
        while (nsessions) sess_drop(nsessions - 1);
        flock(fd, LOCK_UN); close(fd);
        /* (a message that came while it ended: a new round, unless another process took it) */
        int more = 0;
        char od[3200];
        snprintf(od, sizeof od, "%s/q/.out", mq_root());
        DIR *d = opendir(od);
        struct dirent *e;
        while (d && !more && (e = readdir(d))) {
            if (e->d_name[0] == '.') continue;
            char box[3600]; char **v;
            snprintf(box, sizeof box, "%s/%s", od, e->d_name);
            int n = box_names(box, "m", &v);
            names_free(v, n);
            more = n > 0;
        }
        if (d) closedir(d);
        if (!more) break;
        fd = open(lp, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB) < 0) break;
        static int rounds;
        if (++rounds > 3) break;            /* (a computer that cannot be reached: the next Send tries again) */
    }
    net_log("delivery process ends");
    _exit(0);
}
/* LINBASIC_MSMQ_LISTEN: the listener of the store (once) */
static void net_listen_kick(void)
{
    static int done;
    const char *e = getenv("LINBASIC_MSMQ_LISTEN");
    if (done || !e || !*e || !strcmp(e, "0")) return;
    done = 1;
    char lp[3300];
    snprintf(lp, sizeof lp, "%s/q/.out", root);
    mkdirs(lp);
    snprintf(lp, sizeof lp, "%s/q/.out/listen.lock", root);
    int fd = open(lp, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (fd < 0) return;
    if (flock(fd, LOCK_EX | LOCK_NB) < 0) { close(fd); return; }
    flock(fd, LOCK_UN); close(fd);
    if (net_daemon() != 0) { nap(100); return; }
    fd = open(lp, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB) < 0) _exit(0);
    char addr[256] = "";
    int port = net_port();
    if (strcmp(e, "1")) {
        snprintf(addr, sizeof addr, "%s", e);
        char *c = strrchr(addr, ':');
        if (c && !strchr(c, ']') && strchr(addr, ':') == c) { port = atoi(c + 1); *c = 0; }
    }
    struct addrinfo hints, *res = 0;
    memset(&hints, 0, sizeof hints);
    hints.ai_socktype = SOCK_STREAM; hints.ai_flags = AI_PASSIVE;
    char ps[16]; snprintf(ps, sizeof ps, "%d", port);
    if (getaddrinfo(*addr ? addr : 0, ps, &hints, &res) || !res) { net_log("listen: bad address %s", e); _exit(0); }
    int lfd = socket(res->ai_family, SOCK_STREAM | SOCK_CLOEXEC, 0), one = 1;
    setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (lfd < 0 || bind(lfd, res->ai_addr, res->ai_addrlen) || listen(lfd, 16)) { net_log("listen: cannot listen on %s:%d", addr, port); _exit(0); }
    freeaddrinfo(res);
    const char *ie = getenv("LINBASIC_MSMQ_LISTEN_IDLE");
    net_log("listener on %s:%d", *addr ? addr : "*", port);
    net_loop(lfd, 0, ie ? atof(ie) : 0);
    net_log("listener ends");
    _exit(0);
}
