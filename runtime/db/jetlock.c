/* jetlock.c - one .mdb used by several programs at the same time (phase 27).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION).
 *
 * The programs of LinBASIC Studio work on the SQLite copy of an .mdb ("x.mdb.lbdb", next to it); this file gives them
 * the locks of Jet between them (VB6 oracles DEV-27 l1, l2, l3): the open modes (Exclusive 3045 / 3356, read-only),
 * the .ldb (records of 64 bytes: the computer, the user, as Jet writes them), the locks of pages (Jet's default; rows
 * when the first program to open the file was ADO's) for Edit / Update / Delete and in transactions (3260, 3188), the
 * tables a program has open and its dbDenyWrite / dbDenyRead (3262, 3261, 3211).
 *
 * The locks are byte ranges of the lock file "x.mdb.lbdb-lock", which is never replaced (the .mdb and its copy are:
 * mdbexport.c writes a new file): open file description locks of Linux (F_OFD_SETLK: each session's handle has its
 * own, as Jet's sessions; the program's handle has the open mode, its slots and the mutex), LockFileEx in Windows (the
 * locks of a handle). A byte of a session's slot in each range tells who holds a lock (its record in the .ldb):
 *   0x10            the mutex of the programs (a few operations at a time: open, close, check and take a lock)
 *   0x100           open: read lock by every program that has the file open, write lock when one has it exclusively
 *   0x101           write: read lock by every program that may change it, write lock by one that denies that (ADO)
 *   0x200 + slot    the slot (the record of the .ldb) of a program's engine (DAO, ADO)
 *   TOPEN, TDW, TDR + hash(table) * 256 + slot: a recordset of the table open, its dbDenyWrite, its dbDenyRead
 *   PAGE + (hash(table) << 24 | page) * 256 + slot: a page (or a row) */
#ifndef _WIN32
#define _GNU_SOURCE
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "jetlock.h"
#ifdef _WIN32
#include <windows.h>
typedef HANDLE jfd;
#define JBAD INVALID_HANDLE_VALUE
#else
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
typedef int jfd;
#define JBAD (-1)
#endif

#define L_MUTEX 0x10ULL
#define L_EXPORT 0x11ULL                /* the writing of the .mdb from the copy (one program at a time) */
#define L_RECOVER 0x12ULL               /* the undo logs of programs that ended written back (one at a time) */
#define L_OPEN 0x100ULL
#define L_WRITE 0x101ULL
#define L_SLOT 0x200ULL
#define L_TOPEN 0x10000ULL
#define L_TDW 0x1100000ULL
#define L_TDR 0x2200000ULL
#define L_PAGE (1ULL << 40)
#define NSLOT 255

/* ---------------------------------------------------------------- the locks of the system */
static jfd f_open(const char *path)
{
#ifdef _WIN32
    return CreateFileA(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0,
                       OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
#else
    return open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0666);
#endif
}
static void f_close(jfd f)
{
#ifdef _WIN32
    if (f != JBAD) CloseHandle(f);
#else
    if (f != JBAD) close(f);
#endif
}
/* type 0 unlock, 1 read (shared), 2 write (exclusive); 0 or -1 (held by another) */
static int f_lock(jfd f, unsigned long long off, unsigned long long len, int type, int wait)
{
    if (f == JBAD) return 0;
#ifdef _WIN32
    OVERLAPPED ov;
    memset(&ov, 0, sizeof ov);
    ov.Offset = (DWORD)off; ov.OffsetHigh = (DWORD)(off >> 32);
    if (type == 0) return UnlockFileEx(f, 0, (DWORD)len, (DWORD)(len >> 32), &ov) ? 0 : -1;
    DWORD fl = (type == 2 ? LOCKFILE_EXCLUSIVE_LOCK : 0) | (wait ? 0 : LOCKFILE_FAIL_IMMEDIATELY);
    return LockFileEx(f, fl, 0, (DWORD)len, (DWORD)(len >> 32), &ov) ? 0 : -1;
#else
    struct flock fl;
    memset(&fl, 0, sizeof fl);
    fl.l_type = type == 0 ? F_UNLCK : type == 1 ? F_RDLCK : F_WRLCK;
    fl.l_whence = SEEK_SET; fl.l_start = (off_t)off; fl.l_len = (off_t)len;
    while (fcntl(f, wait ? F_OFD_SETLKW : F_OFD_SETLK, &fl) != 0) {
        if (errno == EINTR) continue;
        return -1;
    }
    return 0;
#endif
}
/* a lock of another handle in [off, off + len) that a lock of this type would meet (type 1: a write lock; 2: any): its
 * offset, or -1. skip: bytes this handle holds itself (Windows: its own locks are in the way of the test).
 * test_who 0: only whether there is one (Windows: the range is not searched for the byte) */
static int test_who = 1;
#ifdef _WIN32
/* the range locked for a moment; held by another in part: its halves, to the byte (a few calls: on a shared folder
 * each is a round trip to the server) */
static long long w_find(jfd f, unsigned long long off, unsigned long long len, int type)
{
    if (f_lock(f, off, len, type, 0) == 0) { f_lock(f, off, len, 0, 0); return -1; }
    if (len == 1 || !test_who || len > 4096) return (long long)off;   /* (a large range: somebody, not known who) */
    unsigned long long h = len / 2;
    long long r = w_find(f, off, h, type);
    return r >= 0 ? r : w_find(f, off + h, len - h, type);
}
#endif
static long long f_test(jfd f, unsigned long long off, unsigned long long len, int type, const long long *skip, int nskip)
{
    if (f == JBAD) return -1;
#ifdef _WIN32
    /* the parts of the range between this handle's own bytes, each tested whole */
    unsigned long long a = off, end = off + len;
    while (a < end) {
        unsigned long long b = end;
        for (int i = 0; i < nskip; i++)
            if (skip[i] >= (long long)a && (unsigned long long)skip[i] < b) b = (unsigned long long)skip[i];
        if (b > a) { long long r = w_find(f, a, b - a, type); if (r >= 0) return r; }
        a = b + 1;
    }
    return -1;
#else
    (void)skip; (void)nskip;
    struct flock fl;
    memset(&fl, 0, sizeof fl);
    fl.l_type = type == 2 ? F_WRLCK : F_RDLCK;
    fl.l_whence = SEEK_SET; fl.l_start = (off_t)off; fl.l_len = (off_t)len;
    if (fcntl(f, F_OFD_GETLK, &fl) != 0 || fl.l_type == F_UNLCK) return -1;
    long long s = (long long)fl.l_start;
    return s < (long long)off ? (long long)off : s;
#endif
}
static void ms_sleep(long ms)
{
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR) {}
#endif
}
void jl_sleep(long ms) { ms_sleep(ms); }
long long jl_now_ms(void)
{
#ifdef _WIN32
    /* GetTickCount64 is Vista+: looked up, so vbdb.dll loads on Windows XP (there: GetTickCount, its wraps counted) */
    static ULONGLONG (WINAPI *gtc64)(void); static int looked; static DWORD last; static long long hi;
    if (!looked) { gtc64 = (ULONGLONG (WINAPI *)(void))(void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetTickCount64"); looked = 1; }
    if (gtc64) return (long long)gtc64();
    DWORD t = GetTickCount();
    if (t < last) hi += 0x100000000LL;
    last = t;
    return hi + t;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
}

/* LB_JLTRACE=<file>: the operations of the locks that took more than 100 ms (what took a program's time) */
void jl_trace(const char *what, long long t0)
{
    static const char *tf; static int got;
    if (!got) { tf = getenv("LB_JLTRACE"); got = 1; }
    if (!tf) return;
    long long ms = jl_now_ms() - t0;
    if (ms < 100) return;
    FILE *x = fopen(tf, "a");
    if (x) { fprintf(x, "%lld ms %s\n", ms, what); fclose(x); }
}

/* ---------------------------------------------------------------- settings */
static long set_retry = 20, set_delay = 100, set_timeout = 5000;
static unsigned epoch = 1;
void jl_set(int what, long v)
{
    if (v < 0) v = 0;
    if (what == 1) set_retry = v > 1000 ? 1000 : v;
    else if (what == 2) set_delay = v > 60000 ? 60000 : v;
    else if (what == 3) set_timeout = v;
}
long jl_get(int what) { return what == 1 ? set_retry : what == 2 ? set_delay : set_timeout; }
void jl_refresh(void) { epoch++; }
unsigned jl_epoch(void) { return epoch; }

/* ---------------------------------------------------------------- files and sessions */
typedef struct jlheld { unsigned h; long long page; int n, txn; } jlheld;
typedef struct jltab { unsigned h; int n[3]; } jltab;       /* open, dbDenyWrite, dbDenyRead */

typedef struct jlfile {
    char *key;                          /* the file, its full name (Windows: in lower case) */
    char *path, *ldb;
    jfd pf;                             /* the program's handle */
    int open;                           /* 0, 1 shared, 2 exclusive (the lock of L_OPEN) */
    int write;                          /* 0, 1 may change it, 2 denies the others that (L_WRITE) */
    int nsess;
    int slot[2], nslot[2];              /* the slots of the engines (-1), their sessions */
    int rowlevel;
    int mtx, xmtx[2];
    int made;                           /* sessions made (their numbers) */
    struct jlfile *next;
} jlfile;

struct jlsess {
    jlfile *f;
    int engine, refs, level, excl, ro, denywrite, fresh;
    long long id;
    const void *key;
    jfd fd;
    jlheld *h; int nh, ch;
    jltab *t; int nt, ct;
    struct jlsess *next;
};

static jlfile *files;
static jlsess *sessions;

static unsigned hash_name(const char *s, int bits)
{
    unsigned h = 2166136261u;
    for (; s && *s; s++) { h ^= (unsigned char)toupper((unsigned char)*s); h *= 16777619u; }
    return (h ^ (h >> bits)) & ((1u << bits) - 1);
}

static char *canon(const char *p)
{
#ifdef _WIN32
    char buf[MAX_PATH * 2];
    DWORD n = GetFullPathNameA(p, sizeof buf, buf, 0);
    char *s = strdup(n && n < sizeof buf ? buf : p);
    for (char *q = s; *q; q++) if (*q == '/') *q = '\\';
    return s;
#else
    char *r = realpath(p, 0);
    return r ? r : strdup(p);
#endif
}

static void machine_name(char *out, int cap)
{
#ifdef _WIN32
    DWORD n = (DWORD)cap;
    if (!GetComputerNameA(out, &n)) snprintf(out, (size_t)cap, "localhost");
#else
    if (gethostname(out, (size_t)cap - 1)) snprintf(out, (size_t)cap, "localhost");
    out[cap - 1] = 0;
#endif
}

/* the record of a slot in the .ldb: the computer and the user */
static void ldb_read(jlfile *f, int slot, char *pc, char *user)
{
    snprintf(pc, 33, "?"); snprintf(user, 33, "?");
    FILE *x = fopen(f->ldb, "rb");
    if (!x) return;
    unsigned char b[64];
    if (fseek(x, (long)slot * 64, SEEK_SET) == 0 && fread(b, 1, 64, x) == 64) {
        int k;
        for (k = 0; k < 32 && b[k]; k++) pc[k] = (char)b[k];
        pc[k] = 0;
        for (k = 0; k < 32 && b[32 + k]; k++) user[k] = (char)b[32 + k];
        user[k] = 0;
        for (k = (int)strlen(pc); k > 0 && pc[k - 1] == ' '; k--) pc[k - 1] = 0;
        for (k = (int)strlen(user); k > 0 && user[k - 1] == ' '; k--) user[k - 1] = 0;
    }
    fclose(x);
}
static void ldb_write(jlfile *f, int slot, const char *user)
{
    FILE *x = fopen(f->ldb, "r+b");
    if (!x) x = fopen(f->ldb, "w+b");
    if (!x) return;
    unsigned char b[64];
    memset(b, 0x20, sizeof b);
    char pc[64];
    machine_name(pc, sizeof pc);
    size_t n = strlen(pc); if (n > 31) n = 31;
    memcpy(b, pc, n); b[n] = 0;
    n = strlen(user); if (n > 31) n = 31;
    memcpy(b + 32, user, n); b[32 + n] = 0;
    /* (the records before it: empty ones where none was written) */
    fseek(x, 0, SEEK_END);
    long size = ftell(x);
    if (size < (long)slot * 64) {
        unsigned char z[64];
        memset(z, 0x20, sizeof z); z[0] = 0; z[32] = 0;
        while (size < (long)slot * 64) { fwrite(z, 1, 64, x); size += 64; }
    }
    fseek(x, (long)slot * 64, SEEK_SET);
    fwrite(b, 1, 64, x);
    fclose(x);
}

/* a lock that waits: in Windows tried again every 2 ms (a LockFileEx that waits on a shared folder can wait seconds
 * after the other frees it: VB-TESTS/DEV-27 lb) */
static void lock_wait(jfd f, unsigned long long off)
{
#ifdef _WIN32
    while (f_lock(f, off, 1, 2, 0) != 0) Sleep(2);
#else
    f_lock(f, off, 1, 2, 1);
#endif
}
static void file_mutex(jlfile *f, int on)
{
    if (on) { if (f->mtx++ == 0) { long long t0 = jl_now_ms(); lock_wait(f->pf, L_MUTEX); jl_trace("mutex wait", t0); } }
    else if (f->mtx > 0 && --f->mtx == 0) f_lock(f->pf, L_MUTEX, 1, 0, 0);
}
void jl_mutex(jlsess *s, int on) { if (s) file_mutex(s->f, on); }
void jl_lock_other(jlsess *s, int which, int on)
{
    if (!s) return;
    jlfile *f = s->f;
    unsigned long long b = which ? L_RECOVER : L_EXPORT;
    int *n = &f->xmtx[which ? 1 : 0];
    if (on) { if ((*n)++ == 0) lock_wait(f->pf, b); }
    else if (*n > 0 && --*n == 0) f_lock(f->pf, b, 1, 0, 0);
}
static long retry_override = -1;
void jl_retry(long n) { retry_override = n; }

/* the lock of the program's handle on a byte, from one state to another (0 none, 1 read, 2 write) */
static int set_state(jlfile *f, unsigned long long off, int *cur, int want)
{
    if (*cur == want) return 0;
#ifdef _WIN32
    int old = *cur;
    if (old) f_lock(f->pf, off, 1, 0, 0);
    if (want && f_lock(f->pf, off, 1, want, 0)) {
        if (old) f_lock(f->pf, off, 1, old, 0);
        return -1;
    }
#else
    if (f_lock(f->pf, off, 1, want, 0)) return -1;
#endif
    *cur = want;
    return 0;
}

/* the slots the program holds (Windows: its own locks are skipped in tests) */
static int my_slots(jlfile *f, long long *out)
{
    int n = 0;
    for (int e = 0; e < 2; e++) if (f->slot[e] >= 0) out[n++] = (long long)(L_SLOT + (unsigned)f->slot[e]);
    return n;
}
/* the slot of another program's engine, -1 */
static int other_slot(jlfile *f)
{
    long long sk[2];
    int n = my_slots(f, sk);
    long long c = f_test(f->pf, L_SLOT, NSLOT, 2, sk, n);
    return c < 0 ? -1 : (int)(c - (long long)L_SLOT);
}

static void who(jlfile *f, int slot, char *pc, char *user)
{
    if (slot < 0 || slot >= NSLOT) { snprintf(pc, 33, "?"); snprintf(user, 33, "admin"); return; }
    ldb_read(f, slot, pc, user);
}

static void file_free(jlfile *f)
{
    for (jlfile **p = &files; *p; p = &(*p)->next) if (*p == f) { *p = f->next; break; }
    f_close(f->pf);
    free(f->key); free(f->path); free(f->ldb);
    free(f);
}

/* (each test of the locks of the others under the mutex: in Windows a test takes the lock for a moment, and another
 * program's test would take it for one held) */
int jl_other_programs(jlsess *s)
{
    if (!s || s->f->open == 2) return 0;
    long long t0 = jl_now_ms();
    file_mutex(s->f, 1);
    test_who = 0;
    int r = other_slot(s->f) >= 0;
    test_who = 1;
    file_mutex(s->f, 0);
    jl_trace("others", t0);
    return r;
}
int jl_others(jlsess *s)
{
    if (!s) return 0;
    for (jlsess *t = sessions; t; t = t->next) if (t != s && t->f == s->f) return 1;
    return jl_other_programs(s);
}
long long jl_id(jlsess *s) { return s ? s->id : 0; }
int jl_fresh(jlsess *s) { return s ? s->fresh : -1; }
int jl_excl(jlsess *s) { return s && s->f->open == 2; }
int jl_rowlevel(jlsess *s) { return s && s->f->rowlevel; }
int jl_session_alive(jlsess *s, long long id)
{
    if (!s) return 1;
    for (jlsess *t = sessions; t; t = t->next) if (t->f == s->f && t->id == id) return 1;
    int slot = (int)(id >> 40);
    if (slot >= NSLOT) return 1;
    for (int e = 0; e < 2; e++) if (s->f->slot[e] == slot) return 0;   /* this program's slot: a session gone */
    file_mutex(s->f, 1);
    int r = f_test(s->f->pf, L_SLOT + (unsigned)slot, 1, 2, 0, 0) >= 0;
    file_mutex(s->f, 0);
    return r;
}

jlsess *jl_open(const char *mdb, const char *shown, int engine, const void *key, int excl, int ro, int denywrite,
                int *err, char *msg, int cap)
{
    *err = 0;
    char *full = canon(mdb), *real = strdup(full);   /* (the full name; the key: in lower case in Windows) */
#ifdef _WIN32
    for (char *q = real; *q; q++) *q = (char)tolower((unsigned char)*q);
#endif
    mdb = full;
    size_t n = strlen(mdb);
    char *path = malloc(n + 16);
    sprintf(path, "%s.lbdb-lock", mdb);
    jlfile *f = 0;
    for (jlfile *x = files; x; x = x->next) if (!strcmp(x->key, real)) f = x;
    /* a session of this program already (DAO: the same Workspace): shared */
    if (f && !excl && !denywrite)
        for (jlsess *t = sessions; t; t = t->next)
            if (t->f == f && t->engine == engine && t->key == key && !t->excl) {
                t->refs++;
                free(real); free(path); free(full);
                return t;
            }
    int fresh = !f;
    if (fresh) {
        f = calloc(1, sizeof *f);
        f->path = path; path = 0;
        f->key = real; real = 0;
        char *ldb = malloc(n + 8);
        strcpy(ldb, mdb);                       /* (the .ldb as the .mdb is named: x.mdb, X.ldb as Jet's) */
        char *dot = strrchr(ldb, '.'), *sep = strrchr(ldb, '/');
#ifdef _WIN32
        char *bs = strrchr(ldb, '\\');
        if (bs > sep) sep = bs;
#endif
        if (dot && (!sep || dot > sep)) strcpy(dot, ".ldb"); else strcat(ldb, ".ldb");
        f->ldb = ldb;
        f->pf = f_open(f->path);
        f->slot[0] = f->slot[1] = -1;
        f->next = files; files = f;
    }
    free(path);
    free(real);
    free(full);
    file_mutex(f, 1);
    if (f->nsess == 0) {
        /* the first session of this program: the open mode against the other programs */
        if (excl) {
            if (set_state(f, L_OPEN, &f->open, 2)) {
                int other = other_slot(f);
                if (f_lock(f->pf, L_OPEN, 1, 1, 0) == 0) {     /* the others have it shared: who */
                    f_lock(f->pf, L_OPEN, 1, 0, 0);
                    char pc[40], user[40];
                    who(f, other, pc, user);
                    *err = 3356;
                    snprintf(msg, (size_t)cap, "You attempted to open a database that is already opened exclusively by user '%s' on machine '%s'.  Try again when the database is available.", user, pc);
                } else {
                    *err = 3045;
                    snprintf(msg, (size_t)cap, "Could not use '%s'; file already in use.", shown);
                }
            }
        } else if (set_state(f, L_OPEN, &f->open, 1)) {
            *err = 3045;
            snprintf(msg, (size_t)cap, "Could not use '%s'; file already in use.", shown);
        }
        if (!*err && !ro && set_state(f, L_WRITE, &f->write, denywrite ? 2 : 1)) {
            set_state(f, L_OPEN, &f->open, 0);
            *err = 3045;
            snprintf(msg, (size_t)cap, "Could not use '%s'; file already in use.", shown);
        }
        if (*err) {
            set_state(f, L_WRITE, &f->write, 0);
            file_mutex(f, 0);
            file_free(f);
            return 0;
        }
        /* the kind of the locks: the first program decides (ADO's: rows) */
        if (f->pf != JBAD) {
            int alone = other_slot(f) < 0;
            unsigned char m = engine ? 'R' : 'P';
#ifdef _WIN32
            DWORD k = 0;
            OVERLAPPED ov; memset(&ov, 0, sizeof ov);
            if (alone) { WriteFile(f->pf, &m, 1, &k, &ov); }
            else if (!ReadFile(f->pf, &m, 1, &k, &ov) || k != 1) m = 'P';
#else
            if (alone) { if (pwrite(f->pf, &m, 1, 0) != 1) m = 'P'; }
            else if (pread(f->pf, &m, 1, 0) != 1) m = 'P';
#endif
            f->rowlevel = m == 'R';
        }
    } else {
        /* this program has it open: another session of the same engine opens it whatever the mode (VB6 oracle l1);
         * the other engine (DAO and ADO are two Jets) is another user (VB6 oracle l4: an exclusive Connection of
         * ADO while the program's DAO has it: 3356) */
        int other = 1 - engine, mine = 0, oexcl = 0;
        for (jlsess *t = sessions; t; t = t->next)
            if (t->f == f) { if (t->engine == engine) mine = 1; else if (t->excl) oexcl = 1; }
        if (!mine && oexcl) {
            *err = 3045;
            snprintf(msg, (size_t)cap, "Could not use '%s'; file already in use.", shown);
        } else if (!mine && excl) {
            int o = f->slot[other] >= 0 ? f->slot[other] : other_slot(f);
            char pc[40], user[40];
            who(f, o, pc, user);
            *err = 3356;
            snprintf(msg, (size_t)cap, "You attempted to open a database that is already opened exclusively by user '%s' on machine '%s'.  Try again when the database is available.", user, pc);
        }
        if (*err) { file_mutex(f, 0); return 0; }
        if (excl && f->open != 2) set_state(f, L_OPEN, &f->open, 2);
        if (!ro && !f->write) set_state(f, L_WRITE, &f->write, 1);
    }
    /* the slot of the engine and its record (an exclusive open has none: no .ldb) */
    int fresh_slot = -1;
    if (!excl && f->slot[engine] < 0 && f->open != 2) {
        for (int k = 0; k < NSLOT; k++)
            if (k != f->slot[1 - engine] && f_lock(f->pf, L_SLOT + (unsigned)k, 1, 2, 0) == 0) { f->slot[engine] = k; break; }
        if (f->slot[engine] >= 0) ldb_write(f, f->slot[engine], engine ? "Admin" : "admin");
        fresh_slot = f->slot[engine];
    }
    jlsess *s = calloc(1, sizeof *s);
    s->f = f; s->engine = engine; s->key = key; s->refs = 1;
    s->excl = excl; s->ro = ro; s->denywrite = denywrite;
    s->fd = f_open(f->path);
    long long slot = f->slot[engine] >= 0 ? f->slot[engine] : NSLOT;
#ifdef _WIN32
    long long pid = (long long)GetCurrentProcessId();
#else
    long long pid = (long long)getpid();
#endif
    s->id = slot << 40 | (pid & 0xFFFFF) << 20 | (++f->made & 0xFFFFF);
    s->fresh = fresh_slot;
    if (f->slot[engine] >= 0) f->nslot[engine]++;
    f->nsess++;
    s->next = sessions; sessions = s;
    file_mutex(f, 0);
    return s;
}

void jl_close(jlsess *s)
{
    if (!s || --s->refs > 0) return;
    for (jlsess **p = &sessions; *p; p = &(*p)->next) if (*p == s) { *p = s->next; break; }
    jlfile *f = s->f;
    f_close(s->fd);                             /* (its locks go with its handle) */
    file_mutex(f, 1);
    int slot = (int)(s->id >> 40);
    if (slot < NSLOT && f->slot[s->engine] == slot && --f->nslot[s->engine] == 0) {
        f_lock(f->pf, L_SLOT + (unsigned)slot, 1, 0, 0);
        f->slot[s->engine] = -1;
    }
    f->nsess--;
    if (s->excl && f->open == 2 && f->nsess > 0) {
        int still = 0;
        for (jlsess *t = sessions; t; t = t->next) if (t->f == f && t->excl) still = 1;
        if (!still) set_state(f, L_OPEN, &f->open, 1);
    }
    if (f->nsess == 0) {
        set_state(f, L_WRITE, &f->write, 0);
        set_state(f, L_OPEN, &f->open, 0);
        /* the last program to close it: no .ldb */
        if (f_test(f->pf, L_OPEN, 1, 2, 0, 0) < 0) remove(f->ldb);
        file_mutex(f, 0);
        file_free(f);
    } else file_mutex(f, 0);
    free(s->h); free(s->t);
    free(s);
}

/* ---------------------------------------------------------------- pages */
static int my_slot(jlsess *s) { int k = (int)(s->id >> 40); return k < NSLOT ? k : -1; }
static unsigned long long page_base(const char *table, long long page)
{
    unsigned long long k = ((unsigned long long)hash_name(table, 20) << 24) | ((unsigned long long)page & 0xFFFFFF);
    return L_PAGE + k * 256;
}
static jlheld *held(jlsess *s, unsigned h, long long page)
{
    for (int i = 0; i < s->nh; i++) if (s->h[i].h == h && s->h[i].page == page) return &s->h[i];
    return 0;
}
static int lock_error(jlsess *s, int slot, char *msg, int cap)
{
    if (slot == my_slot(s) || slot < 0) {
        snprintf(msg, (size_t)cap, "Could not update; currently locked by another session on this machine.");
        return 3188;
    }
    char pc[40], user[40];
    who(s->f, slot, pc, user);
    snprintf(msg, (size_t)cap, "Could not update; currently locked by user '%s' on machine '%s'.", user, pc);
    return 3260;
}
static int unlocked(jlsess *s) { return !s || s->f->open == 2 || s->fd == JBAD || my_slot(s) < 0; }

static int page_try(jlsess *s, const char *table, long long page, int take, char *msg, int cap)
{
    if (unlocked(s)) return 0;
    unsigned h = hash_name(table, 20);
    if (take == 2 && !s->level) take = 0;
    jlheld *e = held(s, h, page);
    if (e) { if (take == 1) e->n++; if (take && s->level) e->txn = 1; return 0; }
    unsigned long long base = page_base(table, page);
    long long t0 = jl_now_ms();
    long maxt = retry_override >= 0 ? retry_override : set_retry;
    for (long tries = 0;; tries++) {
        file_mutex(s->f, 1);
        test_who = tries >= maxt;                   /* (who holds it: for the message of the last try) */
        long long c = f_test(s->fd, base, 256, 2, 0, 0);
        test_who = 1;
        if (c < 0) {
            if (take && f_lock(s->fd, base + (unsigned)my_slot(s), 1, 2, 0) == 0) {
                if (s->nh == s->ch) { s->ch = s->ch ? s->ch * 2 : 16; s->h = realloc(s->h, sizeof(jlheld) * (size_t)s->ch); }
                jlheld *n = &s->h[s->nh++];
                n->h = h; n->page = page; n->n = take == 1; n->txn = s->level > 0;
            }
            file_mutex(s->f, 0);
            jl_trace("page", t0);
            return 0;
        }
        file_mutex(s->f, 0);
        if (tries >= maxt) { jl_trace("page (locked)", t0); return lock_error(s, (int)(c - (long long)base), msg, cap); }
        ms_sleep(set_delay);
    }
}
int jl_page(jlsess *s, const char *table, long long page, char *msg, int cap) { return page_try(s, table, page, 1, msg, cap); }
int jl_page_test(jlsess *s, const char *table, long long page, char *msg, int cap) { return page_try(s, table, page, 0, msg, cap); }
int jl_page_hold(jlsess *s, const char *table, long long page, char *msg, int cap) { return page_try(s, table, page, 2, msg, cap); }

static void drop_held(jlsess *s, int i)
{
    jlheld *e = &s->h[i];
    unsigned long long base = L_PAGE + (((unsigned long long)e->h << 24) | ((unsigned long long)e->page & 0xFFFFFF)) * 256;
    f_lock(s->fd, base + (unsigned)my_slot(s), 1, 0, 0);
    s->h[i] = s->h[--s->nh];
}
void jl_unpage(jlsess *s, const char *table, long long page)
{
    if (unlocked(s)) return;
    unsigned h = hash_name(table, 20);
    for (int i = 0; i < s->nh; i++)
        if (s->h[i].h == h && s->h[i].page == page) {
            if (--s->h[i].n <= 0 && !s->h[i].txn) drop_held(s, i);
            return;
        }
}
void jl_level(jlsess *s, int level)
{
    if (!s) return;
    s->level = level;
    if (level > 0) return;
    for (int i = s->nh - 1; i >= 0; i--) {
        s->h[i].txn = 0;
        if (s->h[i].n <= 0) drop_held(s, i);
    }
}
int jl_page_any(jlsess *s, const char *table)
{
    if (unlocked(s)) return 0;
    unsigned long long base = L_PAGE + ((unsigned long long)hash_name(table, 20) << 24) * 256;
    file_mutex(s->f, 1);
    int r = f_test(s->fd, base, (1ULL << 24) * 256, 2, 0, 0) >= 0;
    file_mutex(s->f, 0);
    return r;
}

/* ---------------------------------------------------------------- tables */
static jltab *tab(jlsess *s, unsigned h, int make)
{
    for (int i = 0; i < s->nt; i++) if (s->t[i].h == h) return &s->t[i];
    if (!make) return 0;
    if (s->nt == s->ct) { s->ct = s->ct ? s->ct * 2 : 8; s->t = realloc(s->t, sizeof(jltab) * (size_t)s->ct); }
    jltab *t = &s->t[s->nt++];
    memset(t, 0, sizeof *t);
    t->h = h;
    return t;
}
static const unsigned long long REG[3] = { L_TOPEN, L_TDW, L_TDR };

/* a lock of another session in a range of the table (what: 0 open, 1 deny write, 2 deny read): its slot, -1 */
static int table_other(jlsess *s, unsigned h, int what)
{
    unsigned long long base = REG[what] + (unsigned long long)h * 256;
    jltab *t = tab(s, h, 0);
    long long sk = (long long)(base + (unsigned)my_slot(s));
    long long c = f_test(s->fd, base, 256, 2, &sk, t && t->n[what] > 0 ? 1 : 0);
    return c < 0 ? -1 : (int)(c - (long long)base);
}
static void table_msg(jlsess *s, int slot, const char *fmt, const char *table, char *msg, int cap)
{
    char pc[40], user[40];
    who(s->f, slot, pc, user);
    snprintf(msg, (size_t)cap, fmt, table, user, pc);
}

int jl_table(jlsess *s, const char *table, int how, char *msg, int cap)
{
    if (unlocked(s)) return 0;
    unsigned h = hash_name(table, 16);
    file_mutex(s->f, 1);
    if (how > 0) {
        int o = table_other(s, h, 0);
        if (o < 0) o = table_other(s, h, 1);
        if (o < 0) o = table_other(s, h, 2);
        if (o >= 0) {
            file_mutex(s->f, 0);
            table_msg(s, o, "Could not lock table '%s'; currently in use by user '%s' on machine '%s'.", table, msg, cap);
            return 3262;
        }
    }
    jltab *t = tab(s, h, 1);
    if (t->n[how]++ == 0) f_lock(s->fd, REG[how] + (unsigned long long)h * 256 + (unsigned)my_slot(s), 1, how ? 2 : 1, 0);
    file_mutex(s->f, 0);
    return 0;
}
void jl_untable(jlsess *s, const char *table, int how)
{
    if (unlocked(s)) return;
    unsigned h = hash_name(table, 16);
    jltab *t = tab(s, h, 0);
    if (!t || t->n[how] <= 0) return;
    if (--t->n[how] == 0) f_lock(s->fd, REG[how] + (unsigned long long)h * 256 + (unsigned)my_slot(s), 1, 0, 0);
}
int jl_table_state(jlsess *s, const char *table, char *msg, int cap)
{
    if (unlocked(s)) return 0;
    unsigned h = hash_name(table, 16);
    file_mutex(s->f, 1);
    int o2 = table_other(s, h, 2), o1 = o2 >= 0 ? -1 : table_other(s, h, 1);
    file_mutex(s->f, 0);
    if (o2 >= 0) { table_msg(s, o2, "Table '%s' is exclusively locked by user '%s' on machine '%s'.", table, msg, cap); return 2; }
    if (o1 >= 0) { table_msg(s, o1, "Could not lock table '%s'; currently in use by user '%s' on machine '%s'.", table, msg, cap); return 1; }
    return 0;
}
int jl_ddl(jlsess *s, const char *table, char *msg, int cap)
{
    if (unlocked(s)) return 0;
    unsigned h = hash_name(table, 16);
    file_mutex(s->f, 1);
    int busy = table_other(s, h, 0) >= 0 || table_other(s, h, 1) >= 0 || table_other(s, h, 2) >= 0 || jl_page_any(s, table);
    file_mutex(s->f, 0);
    if (busy) {
        snprintf(msg, (size_t)cap, "The database engine could not lock table '%s' because it is already in use by another person or process.", table);
        return 3211;
    }
    return 0;
}
