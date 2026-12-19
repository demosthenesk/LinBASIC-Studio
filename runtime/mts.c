/* mts.c - MTS / COM+ (Phase 40, Phase 54): the context of COM+ for the classes of an ActiveX DLL compiled into a
 * program (MTSTransactionMode), as a library application of COM+ gives it - ObjectContext, ObjectControl,
 * Just-In-Time activation, the transactions and their votes, SafeRef, the Shared Property Manager,
 * TransactionContext - and, on Windows, the context of COM+ itself for a COM server of LinBASIC Studio that COM+ runs
 * (GetObjectContext gives the ObjectContext of COM+ when the program has none of its own).
 *
 * What VB6 does under COM+ (oracle VB-TESTS/DEV-40, Win7, a library application):
 *   - every creatable class of the DLL is a configured component (MTSTransactionMode 0 and 1: NotSupported, 2:
 *     Required, 3: Supported, 4: RequiresNew), with Just-In-Time activation;
 *   - an object made from outside (CreateObject, New Lib.Class, ObjectContext.CreateInstance) has a context of its
 *     own: Class_Initialize runs in it, ObjectControl_Activate before its first call; SetComplete / SetAbort
 *     deactivate it when the call returns (ObjectControl_Deactivate, Class_Terminate) and the next call makes it
 *     again (Class_Initialize, Activate) - the variable of the client keeps the same object;
 *   - an object made inside the DLL with New shares the context of the code that made it;
 *   - the transaction belongs to its root: the root's deactivation ends it; a vote to abort of another object of it
 *     (SetAbort, or DisableCommit when it goes) dooms it, and the root's SetComplete then fails with
 *     mtsErrCtxAborted; when the client lets the root go, Deactivate runs in its transaction and Terminate in a new one;
 *   - IsSecurityEnabled is False, IsCallerInRole True, Count 0, Item error 5, CanBePooled is not called.
 *
 * Phase 54 (oracle VB-TESTS/DEV-54: WinXP DEV, COM+ 1.0, and Win7, COM+ 1.5; SQL Server 7 under MSDTC):
 *   - real transactions: the connections of ADO / DAO that an object of a transaction opens are enlisted in it
 *     (runtime/db/dtx.inc) and the end of the transaction commits them all in two phases (prepare: each database
 *     writes what it will be; the coordinator's log names those files; commit) or rolls them all back - an aborted
 *     transaction leaves no change in any database; an object activated in a doomed transaction gets
 *     CONTEXT_E_ABORTING at its first call; ContextInfo.GetTransaction is an object (TypeName "Unknown");
 *   - the catalog of the applications (<Component>.complus next to the program, or LINBASIC_COMPLUS): roles and
 *     their members, access checks of the application and of the components (IsSecurityEnabled, IsCallerInRole,
 *     CONTEXT_E_ROLENOTFOUND, error 70 for a caller in no role of a component, SecurityCallContext with its
 *     identities), Just-In-Time activation, object pooling (MinPoolSize objects made when the application starts,
 *     MaxPoolSize, CreationTimeout and CO_E_ACTIVATIONFAILED_TIMEOUT, CanBePooled, the pool last in first out; only
 *     for components without thread affinity, ThreadingModel Both / Free / Neutral - COM+ refuses pooling for
 *     apartment-threaded classes as VB6's, 0x8011043F).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include "vbos.h"
#include <time.h>
#include <ctype.h>
#include <errno.h>
#ifndef _WIN32
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <sys/stat.h>
#else
/* (kernel32; not <windows.h>: its VARENUM would meet the runtime's) */
__declspec(dllimport) void __stdcall Sleep(unsigned long ms);
__declspec(dllimport) void *__stdcall LoadLibraryA(const char *name);
__declspec(dllimport) void *__stdcall GetProcAddress(void *h, const char *name);
#endif

void vb_mts_trace(const char *fmt, ...);
int vb_mts_count;                               /* objects with a context (object.c looks at it first) */

#define IID_OBJECTCONTROL "{7DC41850-0C31-11D0-8B79-00AA00B8A790}"
enum { E_CTX_ABORTED = (vb_i32)0x8004E002, E_CTX_ABORTING = (vb_i32)0x8004E003, E_CTX_NOTRANSACTION = (vb_i32)0x8004E027,
       E_CTX_ROLENOTFOUND = (vb_i32)0x8004E00C, E_ACT_TIMEOUT = (vb_i32)0x8004E024 };

static int ci_eq(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return *a == *b;
}

/* ---------------------------------------------------------------- the catalog (<Component>.complus)
 * An INI file of the applications of COM+ as LinBASIC Studio keeps them (lbvc --complus-admin writes it):
 *   [Application]            Name, Activation (Library | Server), AccessChecks (0 | 1), AccessChecksLevel (0 process,
 *                            1 process and component)
 *   [Role NAME]              Users = DOMAIN\user, Everyone, a group ... (%USERDOMAIN%\%USERNAME%: the user of the
 *                            program); Description
 *   [Component Proj.Class]   Application, AccessChecks, Roles = a, b; JustInTimeActivation; ObjectPooling,
 *                            MinPoolSize, MaxPoolSize, CreationTimeout (ms); ThreadingModel (Apartment | Both | Free |
 *                            Neutral); Transaction (NotSupported | Supported | Required | RequiresNew)
 * The files: LINBASIC_COMPLUS (files or folders, ";" between them), else every *.complus in the program's folder. */
typedef struct crole { char *name; char **users; int nusers; } crole;
typedef struct capp { char *name; int checks, level, started; crole *roles; int nroles; } capp;
typedef struct ccomp {
    char *progid;                               /* lower case */
    capp *app;
    int checks; char **roles; int nroles;
    int jit, tx;                                /* tx: 0 the class's MTSTransactionMode, else 1..4 as attr */
    int pool, minp, maxp, timeout, both;
    const vb_class *cls;                        /* (known when the program uses the class) */
    char **bodies; int nb, capb;                /* the pool: the fields of the objects in it (last in, first out) */
    int total;                                  /* the objects of the pool's component (in the pool or in use) */
} ccomp;
static capp **apps; static int napps;
static ccomp **comps; static int ncomps;
static int cat_loaded;

static capp *app_get(const char *name)
{
    for (int i = 0; i < napps; i++) if (ci_eq(apps[i]->name, name)) return apps[i];
    capp *a = calloc(1, sizeof *a);
    a->name = strdup(name); a->level = 1;
    apps = realloc(apps, sizeof *apps * (size_t)(napps + 1));
    apps[napps++] = a;
    return a;
}
static ccomp *comp_find(const char *low)
{
    for (int i = 0; i < ncomps; i++) if (ci_eq(comps[i]->progid, low)) return comps[i];
    return 0;
}
static ccomp *comp_get(const char *progid)
{
    ccomp *k = comp_find(progid);
    if (k) return k;
    k = calloc(1, sizeof *k);
    k->progid = strdup(progid);
    for (char *p = k->progid; *p; p++) *p = (char)tolower((unsigned char)*p);
    k->jit = 1; k->maxp = 1048576; k->timeout = 60000;
    comps = realloc(comps, sizeof *comps * (size_t)(ncomps + 1));
    comps[ncomps++] = k;
    return k;
}
static char *trim(char *s)
{
    while (isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
    return s;
}
static void list_add(char ***l, int *n, const char *v)
{
    char *t = strdup(v), *p = t;
    while (p && *p) {
        char *c = strchr(p, ',');
        if (c) *c = 0;
        char *s = trim(p);
        if (*s) { *l = realloc(*l, sizeof **l * (size_t)(*n + 1)); (*l)[(*n)++] = strdup(s); }
        p = c ? c + 1 : 0;
    }
    free(t);
}
static int yes(const char *v) { return ci_eq(v, "1") || ci_eq(v, "true") || ci_eq(v, "yes") || ci_eq(v, "-1"); }
static int tx_attr(const char *v)
{
    if (ci_eq(v, "Required") || ci_eq(v, "RequiresTransaction")) return 3;
    if (ci_eq(v, "RequiresNew") || ci_eq(v, "RequiresNewTransaction")) return 4;
    if (ci_eq(v, "Supported") || ci_eq(v, "UsesTransaction")) return 2;
    if (ci_eq(v, "NotSupported") || ci_eq(v, "Disabled") || ci_eq(v, "Ignored") || ci_eq(v, "NoTransactions")) return 1;
    return 0;
}
static void cat_file(const char *path)
{
    FILE *f = vbos_fopen(path, "rb");
    if (!f) return;
    vb_mts_trace("catalog %s", path);
    char line[4096], sect[512] = "";
    capp *app = 0;                              /* the application of the file */
    crole *role = 0; ccomp *k = 0;
    {   /* its default application: the name of the file (Proj.complus) until [Application] names one */
        const char *b = strrchr(path, '/'), *b2 = strrchr(path, '\\');
        if (b2 > b) b = b2;
        b = b ? b + 1 : path;
        char nm[256]; snprintf(nm, sizeof nm, "%s", b);
        char *dot = strrchr(nm, '.'); if (dot) *dot = 0;
        app = app_get(nm);
    }
    while (fgets(line, sizeof line, f)) {
        char *s = trim(line);
        if (!*s || *s == ';' || *s == '#') continue;
        if (*s == '[') {
            char *e = strchr(s, ']'); if (e) *e = 0;
            snprintf(sect, sizeof sect, "%s", trim(s + 1));
            role = 0; k = 0;
            if (!strncasecmp(sect, "Role ", 5)) {
                const char *rn = trim(sect + 5);
                for (int i = 0; i < app->nroles; i++) if (ci_eq(app->roles[i].name, rn)) role = &app->roles[i];
                if (!role) {
                    app->roles = realloc(app->roles, sizeof *app->roles * (size_t)(app->nroles + 1));
                    role = &app->roles[app->nroles++];
                    memset(role, 0, sizeof *role);
                    role->name = strdup(rn);
                }
            } else if (!strncasecmp(sect, "Component ", 10)) {
                k = comp_get(trim(sect + 10));
                k->app = app;
            } else if (!strncasecmp(sect, "Application ", 12)) {
                app = app_get(trim(sect + 12));         /* ([Application NAME]: another application of the file) */
            }
            continue;
        }
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = 0;
        char *key = trim(s), *val = trim(eq + 1);
        if (!strncasecmp(sect, "Application", 11)) {
            if (ci_eq(key, "Name") && *val) {
                capp *n = app_get(val);
                if (n != app) {                 /* the roles read so far go with the name */
                    if (!n->nroles) { n->roles = app->roles; n->nroles = app->nroles; app->roles = 0; app->nroles = 0; }
                    for (int i = 0; i < ncomps; i++) if (comps[i]->app == app) comps[i]->app = n;
                    n->checks = app->checks; n->level = app->level;
                    app = n;
                }
            } else if (ci_eq(key, "AccessChecks") || ci_eq(key, "ApplicationAccessChecksEnabled")) app->checks = yes(val);
            else if (ci_eq(key, "AccessChecksLevel")) app->level = atoi(val);
        } else if (role) {
            if (ci_eq(key, "Users") || ci_eq(key, "User") || ci_eq(key, "Members")) list_add(&role->users, &role->nusers, val);
        } else if (k) {
            if (ci_eq(key, "Application")) k->app = app_get(val);
            else if (ci_eq(key, "AccessChecks") || ci_eq(key, "ComponentAccessChecksEnabled")) k->checks = yes(val);
            else if (ci_eq(key, "Roles")) list_add(&k->roles, &k->nroles, val);
            else if (ci_eq(key, "JustInTimeActivation") || ci_eq(key, "JIT")) k->jit = yes(val);
            else if (ci_eq(key, "ObjectPooling") || ci_eq(key, "ObjectPoolingEnabled")) k->pool = yes(val);
            else if (ci_eq(key, "MinPoolSize")) k->minp = atoi(val);
            else if (ci_eq(key, "MaxPoolSize")) k->maxp = atoi(val);
            else if (ci_eq(key, "CreationTimeout")) k->timeout = atoi(val);
            else if (ci_eq(key, "ThreadingModel")) k->both = ci_eq(val, "Both") || ci_eq(val, "Free") || ci_eq(val, "Neutral");
            else if (ci_eq(key, "Transaction")) k->tx = tx_attr(val);
        }
    }
    fclose(f);
}
static void cat_dir(const char *dir)
{
    vbos_dir *d = vbos_opendir(dir);
    if (!d) return;
    char **names = 0; int n = 0;
    const char *e; int isdir;
    while ((e = vbos_readdir(d, &isdir))) {
        size_t l = strlen(e);
        if (!isdir && l > 8 && ci_eq(e + l - 8, ".complus")) { names = realloc(names, sizeof *names * (size_t)(n + 1)); names[n++] = strdup(e); }
    }
    vbos_closedir(d);
    for (int i = 1; i < n; i++)                 /* (in the order of their names) */
        for (int j = i; j > 0 && strcmp(names[j - 1], names[j]) > 0; j--) { char *t = names[j]; names[j] = names[j - 1]; names[j - 1] = t; }
    for (int i = 0; i < n; i++) {
        char p[8400]; snprintf(p, sizeof p, "%s/%s", dir, names[i]);
        cat_file(p);
        free(names[i]);
    }
    free(names);
}
static void cat_load(void)
{
    if (cat_loaded) return;
    cat_loaded = 1;
    const char *env = getenv("LINBASIC_COMPLUS");
    if (env && *env) {
        char *t = strdup(env), *p = t;
        while (p && *p) {
            char *c = strchr(p, ';');
            if (c) *c = 0;
            long long sz, mt; int attr = 0;
            if (*p && !vbos_stat(p, &sz, &mt, &attr) && (attr & 16)) cat_dir(p);
            else if (*p) cat_file(p);
            p = c ? c + 1 : 0;
        }
        free(t);
        return;
    }
    vbs ap = vb_app_path();
    char dir[4096]; snprintf(dir, sizeof dir, "%s", vb_stoutf8(ap));
    cat_dir(dir);
}

/* ---------------------------------------------------------------- the caller: the user of the program */
static const char *user_name(void)
{
    static char buf[1024];
#ifdef _WIN32
    const char *d = getenv("USERDOMAIN"), *u = getenv("USERNAME");
    snprintf(buf, sizeof buf, "%s\\%s", d ? d : "", u ? u : "");
#else
    char host[256] = "";
    gethostname(host, sizeof host - 1);
    char *dot = strchr(host, '.');
    if (dot) *dot = 0;
    const char *u = getenv("USER");
    if (!u || !*u) { struct passwd *pw = getpwuid(getuid()); u = pw ? pw->pw_name : ""; }
    snprintf(buf, sizeof buf, "%s\\%s", host, u);
#endif
    return buf;
}
/* %USERDOMAIN%, %USERNAME%, %COMPUTERNAME% (and other variables) of a member of a role */
static void expand(const char *in, char *out, int cap)
{
    int o = 0;
    const char *un = user_name(), *bs = strchr(un, '\\');
    for (const char *p = in; *p && o < cap - 1; ) {
        const char *e = *p == '%' ? strchr(p + 1, '%') : 0;
        if (e && e > p + 1) {
            char var[128]; size_t l = (size_t)(e - p - 1);
            if (l >= sizeof var) l = sizeof var - 1;
            memcpy(var, p + 1, l); var[l] = 0;
            char val[512] = "";
            const char *ev = getenv(var);
            if (ci_eq(var, "USERDOMAIN") || ci_eq(var, "COMPUTERNAME")) snprintf(val, sizeof val, "%.*s", (int)(bs - un), un);
            else if (ci_eq(var, "USERNAME")) snprintf(val, sizeof val, "%s", bs + 1);
            else if (ev) snprintf(val, sizeof val, "%s", ev);
            else snprintf(val, sizeof val, "%%%s%%", var);
            for (const char *q = val; *q && o < cap - 1; q++) out[o++] = *q;
            p = e + 1;
            continue;
        }
        out[o++] = *p++;
    }
    out[o] = 0;
}
/* is the account NAME (DOMAIN\user) a member: itself, Everyone, a group it is in */
static int is_member(const char *account, const char *member)
{
    char m[1024];
    expand(member, m, sizeof m);
    if (ci_eq(m, "Everyone") || ci_eq(m, "\\Everyone") || ci_eq(m, "Authenticated Users") ||
        ci_eq(m, "NT AUTHORITY\\Authenticated Users") || ci_eq(m, "INTERACTIVE") || ci_eq(m, "NT AUTHORITY\\INTERACTIVE"))
        return 1;
    if (ci_eq(m, account)) return 1;
    const char *abs_ = strchr(account, '\\'), *mbs = strchr(m, '\\');
    if (!mbs && abs_ && ci_eq(m, abs_ + 1)) return 1;          /* a user without its domain */
    if (strcmp(account, user_name())) return 0;                 /* (groups: of the user of the program only) */
#ifdef _WIN32
    {   /* a group of Windows the user's token has */
        typedef int (__stdcall *lookup_t)(const char *, const char *, void *, unsigned long *, char *, unsigned long *, int *);
        typedef int (__stdcall *check_t)(void *, void *, int *);
        static lookup_t lookup; static check_t check; static int tried;
        if (!tried) {                           /* (advapi32: the program links nothing more for it) */
            tried = 1;
            void *h = LoadLibraryA("advapi32.dll");
            if (h) { lookup = (lookup_t)GetProcAddress(h, "LookupAccountNameA");
                     check = (check_t)GetProcAddress(h, "CheckTokenMembership"); }
        }
        unsigned char sid[68]; unsigned long sl = sizeof sid; char dom[256]; unsigned long dl = sizeof dom; int use = 0;
        if (lookup && check && lookup(0, m, sid, &sl, dom, &dl, &use)) {
            int in = 0;
            if (check(0, sid, &in) && in) return 1;
        }
    }
#else
    {   /* a group of the system (HOST\group or group) the user is in */
        const char *g = mbs ? mbs + 1 : m;
        if (mbs) {                              /* (the domain of a Linux group: the host) */
            const char *un = user_name(), *ub = strchr(un, '\\');
            if ((size_t)(mbs - m) != (size_t)(ub - un) || strncasecmp(m, un, (size_t)(ub - un))) return 0;
        }
        struct group *gr = getgrnam(g);
        if (!gr) return 0;
        if (gr->gr_gid == getgid()) return 1;
        gid_t gs[256]; int n = getgroups(256, gs);
        for (int i = 0; i < n; i++) if (gs[i] == gr->gr_gid) return 1;
    }
#endif
    return 0;
}
static crole *role_find(capp *a, const char *name)
{
    for (int i = 0; a && i < a->nroles; i++) if (ci_eq(a->roles[i].name, name)) return &a->roles[i];
    return 0;
}
static int in_role(const char *account, crole *r)
{
    for (int i = 0; r && i < r->nusers; i++) if (is_member(account, r->users[i])) return 1;
    return 0;
}
/* role-based security of an object of the component: the application checks at the level of its components, and the
   component checks too (as COM+: IsSecurityEnabled False otherwise) */
static int sec_on(ccomp *k) { return k && k->app && k->app->checks && k->app->level >= 1 && k->checks; }
/* a call from outside the application: the caller must be in a role of the component */
static int may_call(ccomp *k)
{
    if (!sec_on(k)) return 1;
    for (int i = 0; i < k->nroles; i++) if (in_role(user_name(), role_find(k->app, k->roles[i]))) return 1;
    return 0;
}

/* ---------------------------------------------------------------- the model */
typedef struct mrm { const vb_rm_ops *ops; void *rm; } mrm;
typedef struct mtx { int refs; char id[40]; int doomed, ended; mrm *rms; int nrms; } mtx;   /* a transaction */
typedef struct mact { int refs; char id[40]; } mact;                           /* an activity */
typedef struct mobj mobj;
typedef struct mctx { int refs; char id[40]; mact *act; mtx *tx; mobj *owner; } mctx;
struct mobj {
    vbobj o; int attr;                          /* 1 NotSupported, 2 Supported, 3 Required, 4 RequiresNew */
    mctx *ctx;
    int active, destroyed, done, consistent, root, ctl;
    ccomp *k;                                   /* its entry of the catalog (or 0) */
    int jit, pooled;                            /* pooled: the fields are those of an object of the pool (destroyed:
                                                 * it has none now, the next call takes one) */
};

static unsigned long long rnd_state;
static void new_guid(char *out)
{
    if (!rnd_state) rnd_state = (unsigned long long)time(0) * 0x9E3779B97F4A7C15ull ^ (unsigned long long)(size_t)out;
    unsigned char b[16];
    for (int i = 0; i < 16; i++) {
        rnd_state ^= rnd_state << 13; rnd_state ^= rnd_state >> 7; rnd_state ^= rnd_state << 17;
        b[i] = (unsigned char)(rnd_state >> 24);
    }
    b[6] = (unsigned char)((b[6] & 0x0F) | 0x40); b[8] = (unsigned char)((b[8] & 0x3F) | 0x80);
    sprintf(out, "{%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X}", b[0], b[1], b[2], b[3],
            b[4], b[5], b[6], b[7], b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
}

/* ---------------------------------------------------------------- the coordinator of the transactions
 * The resource managers (the connections of the databases, runtime/db/dtx.inc) of a transaction end with it: when
 * it commits, phase 1 asks each to prepare (a database writes what it will be, apart); a connection that cannot
 * prepare (ODBC) commits after all the others prepared; the coordinator's log then names the files of phase 1
 * (LINBASIC_DTC_LOG, else the folder dtc of the user's state of LinBASIC Studio) and phase 2 commits them all. A
 * failure of phase 1 aborts them all. A database that finds a file of phase 1 when it is opened (a program that
 * ended in phase 2) puts it in place when the log names it, and throws it away when not (presumed abort). */
static const char *dtc_dir(void)
{
    static char d[4096];
    if (d[0]) return d;
    const char *e = getenv("LINBASIC_DTC_LOG");
    if (e && *e) snprintf(d, sizeof d, "%s", e);
    else {
#ifdef _WIN32
        const char *la = getenv("LOCALAPPDATA");
        if (!la || !*la) la = getenv("APPDATA");
        if (!la || !*la) la = getenv("TEMP");
        snprintf(d, sizeof d, "%s\\LinBASIC Studio\\dtc", la ? la : ".");
#else
        const char *x = getenv("XDG_STATE_HOME"), *h = getenv("HOME");
        if (x && *x) snprintf(d, sizeof d, "%s/linbasic-studio/dtc", x);
        else snprintf(d, sizeof d, "%s/.local/state/linbasic-studio/dtc", h && *h ? h : "/tmp");
#endif
    }
    char p[4096];                               /* (its folders) */
    for (int i = 1; d[i]; i++)
        if (d[i] == '/' || d[i] == '\\') { memcpy(p, d, (size_t)i); p[i] = 0; vbos_mkdir(p); }
    vbos_mkdir(d);
    return d;
}
static void log_path(const mtx *t, char *out, int cap)
{
    char id[40]; int k = 0;
    for (const char *p = t->id; *p && k < 39; p++) if (*p != '{' && *p != '}') id[k++] = *p;
    id[k] = 0;
    snprintf(out, (size_t)cap, "%s/%s.log", dtc_dir(), id);
}
static int file_there(const char *p) { long long sz, mt; int a; return !vbos_stat(p, &sz, &mt, &a); }

/* the end of a transaction: 1 committed, 0 aborted (commit: what its root wanted) */
static int tx_finish(mtx *t, int commit)
{
    mrm *r = t->rms; int n = t->nrms;
    t->rms = 0; t->nrms = 0;
    if (!n) { free(r); return commit; }
    int ok = commit, done = -1;
    char err[512] = "";
    for (int i = 0; ok && i < n; i++)          /* phase 1 */
        if (!r[i].ops->last && r[i].ops->prepare && r[i].ops->prepare(r[i].rm, err, sizeof err)) {
            vb_mts_trace("transaction %s: prepare failed: %s", t->id, err);
            ok = 0;
        }
    for (int i = 0; ok && i < n; i++)          /* the connections without phase 1 (one of them: atomic) */
        if (r[i].ops->last) {
            if (r[i].ops->prepare && r[i].ops->prepare(r[i].rm, err, sizeof err)) {
                vb_mts_trace("transaction %s: commit of a connection failed: %s", t->id, err);
                ok = 0;
            } else done = i;
        }
    if (!ok) {
        for (int i = 0; i < n; i++)
            if (!(r[i].ops->last && i <= done) && r[i].ops->abort) r[i].ops->abort(r[i].rm);
        free(r);
        vb_mts_trace("transaction %s: aborted", t->id);
        return 0;
    }
    char lp[4400] = "";
    int staged = 0;
    for (int i = 0; i < n; i++) if (r[i].ops->stage && r[i].ops->stage(r[i].rm)) staged = 1;
    if (staged) {                               /* the decision, before phase 2 */
        log_path(t, lp, sizeof lp);
        FILE *f = vbos_fopen(lp, "wb");
        if (f) {
            fprintf(f, "LinBASIC Studio transaction %s: commit\n", t->id);
            for (int i = 0; i < n; i++) {
                const char *s = r[i].ops->stage ? r[i].ops->stage(r[i].rm) : 0;
                if (s) fprintf(f, "%s\n", s);
            }
            fflush(f);
#ifndef _WIN32
            fsync(fileno(f));
#endif
            fclose(f);
        }
    }
    for (int i = 0; i < n; i++) if (!r[i].ops->last && r[i].ops->commit) r[i].ops->commit(r[i].rm);   /* phase 2 */
    if (staged) {                               /* every file in its place: the log goes */
        int left = 0;
        FILE *f = vbos_fopen(lp, "rb");
        char line[4096];
        if (f) {
            if (fgets(line, sizeof line, f))
                while (fgets(line, sizeof line, f)) { line[strcspn(line, "\r\n")] = 0; if (*line && file_there(line)) left = 1; }
            fclose(f);
        }
        if (!left) vbos_remove(lp);
    }
    free(r);
    vb_mts_trace("transaction %s: committed", t->id);
    return 1;
}
/* recovery (runtime/db/dtx.inc): a log of the coordinator that commits STAGE */
static int log_scan(const char *stage, int forget)
{
    vbos_dir *d = vbos_opendir(dtc_dir());
    if (!d) return 0;
    int found = 0;
    const char *e; int isdir;
    char **names = 0; int nn = 0;
    while ((e = vbos_readdir(d, &isdir))) {
        size_t l = strlen(e);
        if (!isdir && l > 4 && !strcmp(e + l - 4, ".log")) { names = realloc(names, sizeof *names * (size_t)(nn + 1)); names[nn++] = strdup(e); }
    }
    vbos_closedir(d);
    for (int i = 0; i < nn; i++) {
        char p[8400]; snprintf(p, sizeof p, "%s/%s", dtc_dir(), names[i]);
        FILE *f = vbos_fopen(p, "rb");
        char line[4096]; int has = 0, others = 0, commit = 0;
        if (f) {
            if (fgets(line, sizeof line, f) && strstr(line, ": commit")) commit = 1;
            while (commit && fgets(line, sizeof line, f)) {
                line[strcspn(line, "\r\n")] = 0;
                if (!*line) continue;
                if (!strcmp(line, stage)) has = 1;
                else if (file_there(line)) others = 1;
            }
            fclose(f);
        }
        if (has) found = 1;
        if (has && forget && !others) vbos_remove(p);
        free(names[i]);
    }
    free(names);
    return found;
}
int vb_mts_tx_committed_stage(const char *stage) { return log_scan(stage, 0); }
void vb_mts_tx_stage_done(const char *stage) { log_scan(stage, 1); }

static mtx *tx_new(void) { mtx *t = calloc(1, sizeof *t); t->refs = 1; new_guid(t->id); return t; }
static mtx *tx_ref(mtx *t) { if (t) t->refs++; return t; }
static void tx_unref(mtx *t)
{
    if (t && --t->refs <= 0) {
        if (t->nrms) tx_finish(t, 0);           /* (a transaction nothing ended: aborted) */
        free(t);
    }
}
static mact *act_new(void) { mact *a = calloc(1, sizeof *a); a->refs = 1; new_guid(a->id); return a; }
static mact *act_ref(mact *a) { if (a) a->refs++; return a; }
static void act_unref(mact *a) { if (a && --a->refs <= 0) free(a); }
static mctx *ctx_ref(mctx *c) { if (c) c->refs++; return c; }
static void ctx_unref(mctx *c)
{
    if (c && --c->refs <= 0) { tx_unref(c->tx); act_unref(c->act); free(c); }
}
static void ctx_settx(mctx *c, mtx *t) { mtx *old = c->tx; c->tx = tx_ref(t); tx_unref(old); }
static int tx_live(mctx *c) { return c && c->tx && !c->tx->ended; }

/* the objects with a context, and the contexts the calls are in */
static mobj **objs;
static int nobjs, capobjs;
static mctx *stack[256];
static int depth;
static mctx *cur(void) { return depth ? stack[(depth > 256 ? 256 : depth) - 1] : 0; }
static void push(mctx *c) { if (depth < 256) stack[depth] = c; depth++; }
static void pop(void) { if (depth > 0) depth--; }
static mobj *find(vbobj o)
{
    o = vb_oid(o);
    for (int i = 0; i < nobjs; i++) if (objs[i]->o == o) return objs[i];
    return 0;
}

/* the resource managers of the transaction of the code that runs (runtime/db/dtx.inc) */
void *vb_mts_tx_current(void) { mctx *c = cur(); return tx_live(c) ? c->tx : 0; }
int vb_mts_tx_enlist(void *tx, const vb_rm_ops *ops, void *rm)
{
    mtx *t = tx;
    if (!t || t->ended) return -1;
    t->rms = realloc(t->rms, sizeof *t->rms * (size_t)(t->nrms + 1));
    t->rms[t->nrms].ops = ops; t->rms[t->nrms].rm = rm; t->nrms++;
    vb_mts_trace("transaction %s: a connection enlisted (%d)", t->id, t->nrms);
    return 0;
}

/* ObjectControl of the object (Implements ObjectControl): Activate / Deactivate / CanBePooled */
static vbvar control_v(mobj *m, const char *what)
{
    vb_mts_trace("control %s", what);
    vbvar r = vb_v_empty();
    if (!m->ctl) return r;
    const vb_comvt *cv = vb_comvt_find(m->o, IID_OBJECTCONTROL);
    if (!cv) return r;
    for (vb_i32 k = 0; k < cv->nslots; k++)
        if (cv->slots[k].fn && !strcmp(cv->slots[k].name, what)) {
            void *st = vb_err_stash();
            vb_i32 mk = vb_mark();
            r = cv->slots[k].fn(m->o, 0, 0);
            int b = r.vt != VT_EMPTY && !vb_errpend ? vb_v2bool(r) != 0 : 0;
            vb_release(mk);
            vb_errpend = 0;                     /* (an error there does not reach the caller) */
            vb_err_unstash(st);
            return vb_v_bool(b ? -1 : 0);
        }
    return r;
}
static void control(mobj *m, const char *what) { (void)control_v(m, what); }

/* ---------------------------------------------------------------- object pooling */
static void sleep_ms(int ms)
{
#ifdef _WIN32
    Sleep((unsigned long)ms);
#else
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    while (nanosleep(&ts, &ts) && errno == EINTR) {}
#endif
}
static size_t body_size(const vb_class *cls) { return (size_t)cls->size - sizeof(vbobjh); }
/* a new object of the pool's component: its Class_Initialize, its fields kept apart */
static char *body_new(ccomp *k)
{
    const vb_class *cls = k->cls;
    vbobj o = (vbobj)calloc(1, (size_t)cls->size);
    if (!o) return 0;
    o->cls = cls; o->refs = 1;
    mctx *c = calloc(1, sizeof *c);
    c->refs = 1; new_guid(c->id); c->act = act_new();
    push(c);
    void *st = vb_err_stash();
    vb_i32 mk = vb_mark();
    if (cls->init) cls->init(o);
    vb_release(mk);
    vb_errpend = 0;
    vb_err_unstash(st);
    pop();
    ctx_unref(c);
    char *b = malloc(body_size(cls));
    memcpy(b, (char *)o + sizeof(vbobjh), body_size(cls));
    free(o);
    k->total++;
    return b;
}
static void pool_push(ccomp *k, char *b)
{
    if (k->nb == k->capb) { k->capb = k->capb ? 2 * k->capb : 8; k->bodies = realloc(k->bodies, sizeof *k->bodies * (size_t)k->capb); }
    k->bodies[k->nb++] = b;
}
/* the pool up to MinPoolSize (the first ones made are the first given out) */
static void pool_fill(ccomp *k)
{
    if (!k->cls) return;
    int want = k->minp - k->total;
    if (want <= 0) return;
    char **made = calloc((size_t)want, sizeof *made);
    for (int i = 0; i < want; i++) made[i] = body_new(k);
    for (int i = want - 1; i >= 0; i--) if (made[i]) pool_push(k, made[i]);
    free(made);
}
static int pooling(ccomp *k) { return k && k->pool && k->both; }
/* the application starts (its first object): the pools of its components are made */
static void app_start(capp *a)
{
    if (!a || a->started) return;
    a->started = 1;
    for (int i = 0; i < ncomps; i++) {
        ccomp *k = comps[i];
        if (k->app != a || !pooling(k)) continue;
        if (!k->cls) k->cls = vb_component_cls(k->progid, 0);
        pool_fill(k);
    }
}
/* an object of the pool for the client's object m (0), or CO_E_ACTIVATIONFAILED_TIMEOUT after CreationTimeout */
static int acquire(mobj *m)
{
    ccomp *k = m->k;
    char *b = 0;
    if (k->nb) b = k->bodies[--k->nb];
    else if (k->total < k->maxp) b = body_new(k);
    if (!b) {
        sleep_ms(k->timeout);
        vb_raise_full(E_ACT_TIMEOUT, vb_stmp(0), vb_sfromutf8("Automation error\nCOM+ activation failed because the "
                      "activation could not be completed in the specified amount of time. "));
        return -1;
    }
    memcpy((char *)m->o + sizeof(vbobjh), b, body_size(m->o->cls));
    free(b);
    m->destroyed = 0;
    return 0;
}
/* the object leaves the client's object: back to the pool (CanBePooled True) or destroyed (Class_Terminate) */
static void release_body(mobj *m)
{
    ccomp *k = m->k;
    vbobj o = m->o;
    vbvar can = control_v(m, "canbepooled");
    if (can.vt != VT_EMPTY && vb_v2bool(can)) {
        char *b = malloc(body_size(o->cls));
        memcpy(b, (char *)o + sizeof(vbobjh), body_size(o->cls));
        memset((char *)o + sizeof(vbobjh), 0, body_size(o->cls));
        pool_push(k, b);
    } else {
        void *st = vb_err_stash();
        vb_i32 mk = vb_mark();
        o->refs++;
        if (o->cls->term) o->cls->term(o);
        if (o->cls->clear) o->cls->clear(o);
        memset((char *)o + sizeof(vbobjh), 0, body_size(o->cls));
        o->refs--;
        vb_release(mk);
        vb_errpend = 0;
        vb_err_unstash(st);
        k->total--;
        pool_fill(k);
    }
    m->destroyed = 1;
}

/* the transaction of a context made by a creator (attr: the component's) */
static void ctx_tx(mobj *m, mctx *creator)
{
    mtx *t = 0;
    m->root = 0;
    switch (m->attr) {
    case 3: if (tx_live(creator)) t = creator->tx; else { t = tx_new(); m->root = 1; } break;
    case 4: t = tx_new(); m->root = 1; break;
    case 2: if (tx_live(creator)) t = creator->tx; break;
    default: break;
    }
    if (m->root) { ctx_settx(m->ctx, t); tx_unref(t); }
    else ctx_settx(m->ctx, t);
}

/* Class_Initialize again in place (or an object of the pool): the object the client keeps is made anew (Just-In-Time
   activation); -1: no object (the pool's error raised) */
static int reinit(mobj *m)
{
    if (!m->destroyed) return 0;
    if (!tx_live(m->ctx)) {                     /* its transaction ended: a new one where the component needs one */
        mtx *t = 0;
        m->root = 0;
        if (m->attr == 3 || m->attr == 4) { t = tx_new(); m->root = 1; }
        ctx_settx(m->ctx, t);
        tx_unref(t);
    }
    m->active = 0;
    if (m->pooled) return acquire(m);
    m->destroyed = 0;
    push(m->ctx);
    void *st = vb_err_stash();
    vb_i32 mk = vb_mark();
    if (m->o->cls->init) m->o->cls->init(m->o);
    vb_release(mk);
    vb_errpend = 0;
    vb_err_unstash(st);
    pop();
    return 0;
}

/* the end of a transaction whose root goes (ok: its root voted to commit): 1 the root wanted to commit and the
   transaction aborted (a vote to abort, or a database that could not prepare) */
static int tx_end(mobj *m)
{
    mctx *c = m->ctx;
    if (!c->tx || c->tx->ended) return 0;
    if (!m->root) {                             /* a vote of another object of the transaction */
        if (!m->consistent) c->tx->doomed = 1;
        return 0;
    }
    c->tx->ended = 1;
    int want = m->consistent && !c->tx->doomed;
    int ok = tx_finish(c->tx, want);
    return m->consistent && !ok;
}

/* Deactivate, Class_Terminate, the fields (or back to the pool): the object waits for its next call */
static void deactivate(mobj *m)
{
    push(m->ctx);
    if (m->active) control(m, "deactivate");
    m->active = 0;
    if (m->pooled) {
        release_body(m);
        pop();
        return;
    }
    void *st = vb_err_stash();
    vb_i32 mk = vb_mark();
    vbobj o = m->o;
    o->refs++;
    if (o->cls->term) o->cls->term(o);
    if (o->cls->clear) o->cls->clear(o);
    memset((char *)o + sizeof(vbobjh), 0, (size_t)o->cls->size - sizeof(vbobjh));
    o->refs--;
    vb_release(mk);
    vb_errpend = 0;
    vb_err_unstash(st);
    m->destroyed = 1;
    pop();
}

static void obj_forget(mobj *m)
{
    int i = 0;
    while (i < nobjs && objs[i] != m) i++;
    if (i < nobjs) { memmove(objs + i, objs + i + 1, sizeof *objs * (size_t)(nobjs - i - 1)); nobjs--; }
    vb_mts_count = nobjs;
}

/* ---------------------------------------------------------------- what object.c and component.c call */
/* New of a configured class (component.c): its context, Class_Initialize in it (or an object of its pool) */
vbobj vb_mts_new(const vb_class *cls, int attr) { return vb_mts_new2(cls, attr, 0); }
vbobj vb_mts_new2(const vb_class *cls, int attr, const char *low)
{
    cat_load();
    ccomp *k = low ? comp_find(low) : 0;
    if (k) { k->cls = cls; if (k->tx) attr = k->tx; }
    if (k && k->app) app_start(k->app);
    mctx *creator = cur();
    mobj *m = calloc(1, sizeof *m);
    m->attr = attr;
    m->k = k;
    m->pooled = pooling(k);
    m->jit = !k || k->jit || attr >= 2;         /* (transactions: always Just-In-Time activation) */
    m->ctx = calloc(1, sizeof *m->ctx);
    m->ctx->refs = 1;
    new_guid(m->ctx->id);
    m->ctx->act = creator && creator->act ? act_ref(creator->act) : act_new();
    m->ctx->owner = m;
    m->consistent = 1;
    ctx_tx(m, creator);
    if (nobjs == capobjs) { capobjs = capobjs ? 2 * capobjs : 16; objs = realloc(objs, sizeof *objs * (size_t)capobjs); }
    objs[nobjs++] = m;
    vb_mts_count = nobjs;
    push(m->ctx);
    vbobj o = (vbobj)calloc(1, (size_t)cls->size);
    if (!o) { pop(); vb_raise(7); return 0; }
    o->cls = cls; o->refs = 1;
    m->o = o;
    m->ctl = vb_comvt_find(o, IID_OBJECTCONTROL) != 0;
    if (m->pooled) {
        m->destroyed = 1;
        if (acquire(m)) {                       /* (no object: CreationTimeout) */
            pop();
            obj_forget(m);
            m->ctx->owner = 0;
            ctx_unref(m->ctx);
            free(m);
            free(o);
            return 0;
        }
        vb_otmp(o);
    } else {
        vb_otmp(o);
        if (cls->init) cls->init(o);
    }
    if (!m->jit && !vb_errpend) { m->active = 1; m->done = 0; control(m, "activate"); }   /* (activated when made) */
    pop();
    return o;
}

/* a call into an object (late binding, object.c): through its context */
vbvar vb_mts_call(vbobj o, vb_thunk fn, vb_i32 argc, vbvar *argv)
{
    mobj *m = find(o);
    if (!m || cur() == m->ctx) return fn(o, argc, argv);
    if (!cur() && !may_call(m->k)) {            /* role-based security: a caller in no role of the component */
        vb_raise(70);
        return vb_v_empty();
    }
    if (m->destroyed && reinit(m)) return vb_v_empty();
    push(m->ctx);
    if (!m->active) {
        m->active = 1; m->done = 0; m->consistent = 1;
        control(m, "activate");
        if (tx_live(m->ctx) && m->ctx->tx->doomed && !m->root) {
            /* activated in a transaction that is aborting: the call is refused (VB6 oracle DEV-54 t22) */
            pop();
            vb_raise_full(E_CTX_ABORTING, vb_stmp(0), vb_sfromutf8("Method '~' of object '~' failed"));
            return vb_v_empty();
        }
    }
    vbvar r = vb_v_empty();
    if (!vb_errpend) r = fn(o, argc, argv);
    int failed = vb_errpend;
    if (m->done && m->jit && !m->destroyed) {
        pop();
        int aborted;
        {
            void *st = vb_err_stash();
            deactivate(m);
            aborted = tx_end(m);
            vb_err_unstash(st);
        }
        if (aborted && !failed) {
            /* mtsErrCtxAborted, without a description of its own: VB6's client asks the object for one, which makes
               the object again (its Class_Initialize before the error comes back) */
            reinit(m);
            vb_raise_full(E_CTX_ABORTED, vb_stmp(0), vb_sfromutf8("Method '~' of object '~' failed"));
            return vb_v_empty();
        }
        return r;
    }
    pop();
    return r;
}

/* the last reference goes (object.c): 2 nothing left to do (deactivated), 1 Terminate done here, 0 not ours */
int vb_mts_release(vbobj o)
{
    mobj *m = find(o);
    if (!m) return 0;
    obj_forget(m);
    int rc = 2;
    if (m->pooled) {
        if (!m->destroyed) {                    /* (an object of the pool in use: Deactivate, CanBePooled) */
            push(m->ctx);
            if (m->active) control(m, "deactivate");
            m->active = 0;
            release_body(m);
            pop();
            tx_end(m);
        }
    } else if (!m->destroyed) {
        push(m->ctx);
        if (m->active) control(m, "deactivate");
        m->active = 0;
        pop();
        tx_end(m);
        if (m->root && (m->attr == 3 || m->attr == 4)) {   /* Terminate in a transaction of its own */
            mtx *t = tx_new();
            ctx_settx(m->ctx, t);
            tx_unref(t);
        }
        push(m->ctx);
        void *st = vb_err_stash();
        if (o->cls->term) o->cls->term(o);
        vb_errpend = 0;
        vb_err_unstash(st);
        pop();
        rc = 1;
    }
    m->ctx->owner = 0;
    ctx_unref(m->ctx);
    free(m);
    return rc;
}
/* ---------------------------------------------------------------- the objects of the library */
typedef struct octx { vbobjh h; mctx *c; } octx;      /* ObjectContext, ContextInfo, SecurityProperty ... */
static void octx_clear(vbobj o) { octx *x = (octx *)o; ctx_unref(x->c); x->c = 0; }
static vbvar retobj(vbobj o) { return vb_vtmp(vb_v_obj(o)); }
static vbvar ret_new(const vb_class *cls, mctx *c)
{
    vbobj o = vb_onew(cls);
    if (!o) return vb_v_empty();
    ((octx *)o)->c = ctx_ref(c);
    return retobj(o);
}
static void raise_hr(vb_i32 hr) { vb_raise_full(hr, vb_stmp(0), vb_sfromutf8("Method '~' of object '~' failed")); }
static const vb_class cls_itransaction;
static vbvar caller_in_role(mobj *m, vbvar rolev);

extern const vb_class vb_cls_mts_context, vb_cls_mts_info, vb_cls_mts_security, vb_cls_mts_callctx;
static vbobj ctx_object(mctx *c)
{
    vbobj o = vb_onew(&vb_cls_mts_context);
    if (o) ((octx *)o)->c = ctx_ref(c);
    return o;
}

/* ObjectContext.CreateInstance, TransactionContext.CreateInstance: CreateObject in that context */
static vbvar create_in(mctx *c, vbvar progid)
{
    vb_mts_trace("CreateInstance (own context)");
    vbs id = vb_v2s(progid);
    if (vb_errpend) return vb_v_empty();
    push(c);
    vbobj o = vb_createobject(id, vb_v_missing());
    pop();
    if (vb_errpend || !o) return vb_v_empty();
    return retobj(o);
}

static vbvar context_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    mctx *c = ((octx *)vb_oid(o))->c;
    mobj *m = c ? c->owner : 0;
    (void)kind;
    *found = 1;
    if (!strcmp(name, "createinstance")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        return create_in(c, argv[0]);
    }
    if (!strcmp(name, "setcomplete")) { if (m) { m->done = 1; m->consistent = 1; } return vb_v_empty(); }
    if (!strcmp(name, "setabort")) { if (m) { m->done = 1; m->consistent = 0; } return vb_v_empty(); }
    if (!strcmp(name, "enablecommit")) { if (m) { m->done = 0; m->consistent = 1; } return vb_v_empty(); }
    if (!strcmp(name, "disablecommit")) { if (m) { m->done = 0; m->consistent = 0; } return vb_v_empty(); }
    if (!strcmp(name, "isintransaction")) return vb_v_bool(tx_live(c) ? -1 : 0);
    if (!strcmp(name, "issecurityenabled")) return vb_v_bool(m && sec_on(m->k) ? -1 : 0);
    if (!strcmp(name, "iscallerinrole")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        return caller_in_role(m, argv[0]);
    }
    if (!strcmp(name, "count")) return vb_v_l(0);
    if (!strcmp(name, "item")) { vb_raise(5); return vb_v_empty(); }
    if (!strcmp(name, "_newenum")) return retobj(vb_onew(&vb_cls_mts_callctx));
    if (!strcmp(name, "security")) return ret_new(&vb_cls_mts_security, c);
    if (!strcmp(name, "contextinfo")) return ret_new(&vb_cls_mts_info, c);
    /* IContextState */
    if (!strcmp(name, "setdeactivateonreturn")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (m) m->done = vb_v2bool(argv[0]) != 0;
        return vb_v_empty();
    }
    if (!strcmp(name, "getdeactivateonreturn")) {
        if (argc >= 1) vb_vset(&argv[0], vb_v_bool(m && m->done ? -1 : 0));
        return vb_v_empty();
    }
    if (!strcmp(name, "setmytransactionvote")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (m) m->consistent = vb_v2l(argv[0]) == 0;
        return vb_v_empty();
    }
    if (!strcmp(name, "getmytransactionvote")) {
        if (argc >= 1) vb_vset(&argv[0], vb_v_l(m && !m->consistent ? 1 : 0));
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

static vbvar info_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    mctx *c = ((octx *)vb_oid(o))->c;
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "isintransaction")) return vb_v_bool(tx_live(c) ? -1 : 0);
    if (!strcmp(name, "gettransactionid")) {
        if (!tx_live(c)) { raise_hr(E_CTX_NOTRANSACTION); return vb_v_empty(); }
        return vb_v_s(vb_sfromutf8(c->tx->id));
    }
    if (!strcmp(name, "gettransaction")) {
        if (!tx_live(c)) { raise_hr(E_CTX_NOTRANSACTION); return vb_v_empty(); }
        return retobj(vb_onew(&cls_itransaction));   /* (ITransaction: the coordinator's, TypeName "Unknown") */
    }
    if (!strcmp(name, "getactivityid")) return vb_v_s(vb_sfromutf8(c->act ? c->act->id : ""));
    if (!strcmp(name, "getcontextid")) return vb_v_s(vb_sfromutf8(c->id));
    if (!strcmp(name, "getpartitionid")) return vb_v_s(vb_sfromutf8("{41E90F3E-56C1-4633-81C3-6E8BAC8BDD70}"));
    if (!strcmp(name, "getapplicationid") || !strcmp(name, "getapplicationinstanceid")) {
        static char app[40], inst[40];
        if (!app[0]) { new_guid(app); new_guid(inst); }
        return vb_v_s(vb_sfromutf8(name[14] ? inst : app));
    }
    *found = 0;
    return vb_v_empty();
}

static vbvar security_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "getdirectcallername") || !strcmp(name, "getdirectcreatorname") ||
        !strcmp(name, "getoriginalcallername") || !strcmp(name, "getoriginalcreatorname"))
        return vb_v_s(vb_sfromutf8(user_name()));
    *found = 0;
    return vb_v_empty();
}

/* SecurityCallContext (and the empty enumeration of ObjectContext); with role-based security (Phase 54, oracle
   DEV-54: COM+ 1.0 and 1.5 in a library application): 5 items - Callers, DirectCaller, OriginalCaller,
   MinAuthenticationLevel 6, NumCallers 1; an identity: AccountName, AuthenticationService 10 (NTLM),
   ImpersonationLevel 2, AuthenticationLevel 6 (packet privacy) */
static vb_i32 none_count(vbobj o) { (void)o; return 0; }
static vbvar none_item(vbobj o, vb_i32 i) { (void)o; (void)i; return vb_v_empty(); }
typedef struct oident { vbobjh h; int callers; } oident;   /* SecurityIdentity, or SecurityCallers (callers 1) */
static const vb_class cls_ident, cls_callers;
static vbvar ident_get(const char *k)
{
    if (ci_eq(k, "AccountName")) return vb_v_s(vb_sfromutf8(user_name()));
    if (ci_eq(k, "AuthenticationService")) return vb_v_l(10);
    if (ci_eq(k, "ImpersonationLevel")) return vb_v_l(2);
    if (ci_eq(k, "AuthenticationLevel")) return vb_v_l(6);
    vb_raise(5);
    return vb_v_empty();
}
static vbvar ident_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    oident *d = (oident *)vb_oid(o);
    (void)kind;
    *found = 1;
    if (!strcmp(name, "count")) return vb_v_l(d->callers ? 1 : 4);
    if (!strcmp(name, "item")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (d->callers) {
            vb_i32 i = vb_v2l(argv[0]);
            if (vb_errpend) return vb_v_empty();
            if (i != 0) { vb_raise(5); return vb_v_empty(); }
            return retobj(vb_onew(&cls_ident));
        }
        return ident_get(vb_stoutf8(vb_v2s(argv[0])));
    }
    *found = 0;
    return vb_v_empty();
}
static vb_i32 callers_count(vbobj o) { (void)o; return 1; }
static vbvar callers_item(vbobj o, vb_i32 i) { (void)o; (void)i; return retobj(vb_onew(&cls_ident)); }
static const vb_class cls_ident = { "ISecurityIdentityColl", sizeof(oident), 0, 0, 0, 0, 0, "item", 0, 0, 0, ident_member };
static void callers_init(vbobj o) { ((oident *)o)->callers = 1; }
static const vb_class cls_callers = { "ISecurityCallersColl", sizeof(oident), callers_init, 0, 0, 0, 0, "item",
                                      callers_count, callers_item, 0, ident_member };
/* IsCallerInRole of an object of the component k: True without security (COM+), else the role's members; a role the
   application has not: CONTEXT_E_ROLENOTFOUND */
static vbvar role_of(ccomp *k, const char *account, vbvar rolev)
{
    vbs rn = vb_v2s(rolev);
    if (vb_errpend) return vb_v_empty();
    if (!sec_on(k)) return vb_v_bool(-1);
    crole *r = role_find(k->app, vb_stoutf8(rn));
    if (!r) { raise_hr(E_CTX_ROLENOTFOUND); return vb_v_empty(); }
    return vb_v_bool(in_role(account, r) ? -1 : 0);
}
static vbvar caller_in_role(mobj *m, vbvar rolev) { return role_of(m ? m->k : 0, user_name(), rolev); }
static vbvar callctx_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    mctx *c = ((octx *)vb_oid(o))->c;
    mobj *m = c ? c->owner : 0;
    int sec = m && sec_on(m->k);
    (void)kind;
    *found = 1;
    if (!strcmp(name, "count")) return vb_v_l(sec ? 5 : 0);
    if (!strcmp(name, "item")) {
        if (!sec || argc < 1) { vb_raise(argc < 1 ? 450 : 5); return vb_v_empty(); }
        const char *k = vb_stoutf8(vb_v2s(argv[0]));
        if (ci_eq(k, "NumCallers")) return vb_v_l(1);
        if (ci_eq(k, "MinAuthenticationLevel")) return vb_v_l(6);
        if (ci_eq(k, "DirectCaller") || ci_eq(k, "OriginalCaller")) return retobj(vb_onew(&cls_ident));
        if (ci_eq(k, "Callers")) return retobj(vb_onew(&cls_callers));
        vb_raise(5);
        return vb_v_empty();
    }
    if (!strcmp(name, "iscallerinrole")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        return caller_in_role(m, argv[0]);
    }
    if (!strcmp(name, "isuserinrole")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *acc = strdup(vb_stoutf8(vb_v2s(argv[0])));
        vbvar r = role_of(m ? m->k : 0, acc, argv[1]);
        free(acc);
        return r;
    }
    if (!strcmp(name, "issecurityenabled")) return vb_v_bool(sec ? -1 : 0);
    if (!strcmp(name, "_newenum")) return retobj(o);
    *found = 0;
    return vb_v_empty();
}
/* ITransaction of ContextInfo.GetTransaction (no members a program of VB6 calls late) */
static const vb_class cls_itransaction = { "Unknown", sizeof(vbobjh), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

#define FB(f) 0, 0, 0, f
const vb_class vb_cls_mts_context = { "ObjectContext", sizeof(octx), 0, 0, octx_clear, 0, 0, "item", FB(context_member) };
const vb_class vb_cls_mts_info = { "ContextInfo", sizeof(octx), 0, 0, octx_clear, 0, 0, 0, FB(info_member) };
const vb_class vb_cls_mts_security = { "SecurityProperty", sizeof(octx), 0, 0, octx_clear, 0, 0, 0, FB(security_member) };
const vb_class vb_cls_mts_callctx = { "ISecurityCallContext", sizeof(octx), 0, 0, octx_clear, 0, 0, "item",
                                      none_count, none_item, 0, callctx_member };

/* ---------------------------------------------------------------- AppServer: GetObjectContext, SafeRef */
/* LINBASIC_MTS_TRACE=<file>: what the context of COM+ does, for the developers of LinBASIC Studio */
void vb_mts_trace(const char *fmt, ...)
{
    static int on = -1;
    static const char *path;
    if (on < 0) { path = getenv("LINBASIC_MTS_TRACE"); on = path && *path; }
    if (!on) return;
    FILE *f = fopen(path, "a");
    if (!f) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

#ifdef _WIN32
/* the ObjectContext of COM+ itself (a COM server of LinBASIC Studio that COM+ runs), or Nothing */
static vbobj real_context(void)
{
    static vbobj as;
    static int tried;
    vb_mts_trace("real_context: begin (AppServer %s)", as ? "kept" : "new");
    if (!as && !tried) {
        tried = 1;
        vb_i32 mk = vb_mark();
        int found = 0;
        vbobj o = vb_com_create("MTxAS.AppServer.1", vb_v_missing(), &found);
        if (vb_errpend) vb_errpend = 0;
        else if (o) { vb_oaddref(o); as = o; }
        vb_release(mk);
    }
    if (!as) return 0;
    vbvar r = vb_late_o(as, "getobjectcontext", VBM_METHOD, 0, 0);
    if (vb_errpend) { vb_errpend = 0; vb_mts_trace("real_context: error"); return 0; }
    vbobj c = r.vt == VT_DISPATCH ? r.u.o : 0;
    if (c) {
        vbvar ci = vb_late_o(c, "contextinfo", VBM_GET, 0, 0);
        vbvar id = vb_errpend || ci.vt != VT_DISPATCH ? vb_v_empty() : vb_late_o(ci.u.o, "getcontextid", VBM_METHOD, 0, 0);
        vb_errpend = 0;
        vb_mts_trace("real_context: %s", id.vt == VT_BSTR ? vb_stoutf8(id.u.s) : "?");
    } else vb_mts_trace("real_context: Nothing");
    return c;
}
#endif

/* (Windows) the code runs in a context of COM+ itself: CreateObject of the server's own classes goes through COM, so
   that COM+ gives the new object its context (scripting.c) */
int vb_mts_real(void)
{
#ifdef _WIN32
    if (cur()) return 0;
    vbobj c = real_context();
    return c != 0;
#else
    return 0;
#endif
}

vbobj vb_mts_getobjectcontext(void)
{
    mctx *c = cur();
    if (c) return ctx_object(c);
#ifdef _WIN32
    return real_context();
#else
    return 0;
#endif
}

static vbvar appserver_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)kind;
    *found = 1;
    if (!strcmp(name, "getobjectcontext")) {
        vbobj c = vb_mts_getobjectcontext();
        return c ? retobj(c) : vb_v_obj(0);
    }
    if (!strcmp(name, "saferef")) {             /* (VB6's own objects: the same reference) */
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        return vb_vtmp(argv[0]);
    }
    if (!strcmp(name, "recyclesurrogate")) return vb_v_empty();
    if (!strcmp(name, "getsecuritycallcontext")) {   /* GetSecurityCallContextAppObject */
        if (!cur()) return vb_v_obj(0);
        return ret_new(&vb_cls_mts_callctx, cur());
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class cls_appserver = { "IMTxAS", sizeof(vbobjh), 0, 0, 0, 0, 0, 0, FB(appserver_member) };
static const vb_class cls_secappobj = { "IGetSecurityCallContext", sizeof(vbobjh), 0, 0, 0, 0, 0, 0,
                                        FB(appserver_member) };
const vb_class *vb_mts_appserver_class(void) { return &cls_appserver; }
const vb_class *vb_mts_secappobj_class(void) { return &cls_secappobj; }

/* ---------------------------------------------------------------- TransactionContext */
typedef struct otxc { vbobjh h; mctx *c; vbobj real; } otxc;
static void txc_init(vbobj o)
{
    otxc *t = (otxc *)o;
    t->c = calloc(1, sizeof *t->c);
    t->c->refs = 1;
    new_guid(t->c->id);
    t->c->act = act_new();
    t->c->tx = tx_new();
}
static void txc_clear(vbobj o)
{
    otxc *t = (otxc *)o;
    ctx_unref(t->c); t->c = 0;
    vb_ofree(&t->real);
}
/* Commit / Abort: the objects of its transaction are deactivated, the transaction ends (its databases commit in two
   phases or roll back); 1: Commit, and the transaction aborted. A transaction already doomed: Commit fails at once,
   its objects stay as they are until their clients let them go (VB6 oracle DEV-54 t22) */
static int txc_end(otxc *t, int commit)
{
    mtx *tx = t->c->tx;
    if (!tx || tx->ended) return 0;
    if (!(commit && tx->doomed))
        for (int i = 0; i < nobjs; i++) {
            mobj *m = objs[i];
            if (m->ctx->tx == tx && !m->destroyed) {
                if (!m->consistent) tx->doomed = 1;
                deactivate(m);
            }
        }
    tx->ended = 1;
    int ok = tx_finish(tx, commit && !tx->doomed);
    return commit && !ok;
}
static vbvar txc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    otxc *t = (otxc *)vb_oid(o);
    (void)kind;
    *found = 1;
    if (!strcmp(name, "createinstance")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
#ifdef _WIN32
        /* a class that is no component of the program: the TransactionContext of COM+ makes it */
        {
            vbs id = vb_v2s(argv[0]);
            char *u = vb_stoutf8(id), low[256];
            int k = 0, f = 0;
            for (; u && u[k] && k < 255; k++) low[k] = (char)tolower((unsigned char)u[k]);
            low[k] = 0;
            extern int vb_component_has(const char *low);
            f = vb_component_has(low);
            if (!f) {
                if (!t->real) {
                    int fd = 0;
                    vbobj r = vb_com_create("TxCtx.TransactionContext", vb_v_missing(), &fd);
                    if (vb_errpend) return vb_v_empty();
                    if (!r) { vb_raise(429); return vb_v_empty(); }
                    vb_oset(&t->real, r);
                }
                return vb_late_o(t->real, "createinstance", VBM_METHOD, argc, argv);
            }
        }
#endif
        return create_in(t->c, argv[0]);
    }
    if (!strcmp(name, "commit") || !strcmp(name, "abort")) {
        if (t->real) {
            vbvar r = vb_late_o(t->real, name, VBM_METHOD, 0, 0);
            if (vb_errpend) return vb_v_empty();
            (void)r;
        }
        if (txc_end(t, name[0] == 'c')) raise_hr(E_CTX_ABORTED);
        /* a new transaction for what it makes next */
        mtx *n = tx_new();
        ctx_settx(t->c, n);
        tx_unref(n);
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class cls_txctx = { "ITransactionContext", sizeof(otxc), txc_init, 0, txc_clear, 0, 0, 0,
                                    FB(txc_member) };
const vb_class *vb_mts_txctx_class(void) { return &cls_txctx; }

/* ---------------------------------------------------------------- the Shared Property Manager (process-wide) */
typedef struct sprop { char *name; vbvar v; } sprop;
typedef struct sgroup { char *name; vb_i32 iso, rel; sprop *p; int n; } sgroup;
static sgroup *groups;
static int ngroups;
typedef struct ospm { vbobjh h; int g, p; } ospm;   /* the manager (g -1), a group (p -1), a property */
static const vb_class cls_spm_mgr, cls_spm_group, cls_spm_prop;
static int name_eq(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return *a == *b;
}
static vbvar spm_obj(const vb_class *cls, int g, int p)
{
    vbobj o = vb_onew(cls);
    if (!o) return vb_v_empty();
    ((ospm *)o)->g = g; ((ospm *)o)->p = p;
    return retobj(o);
}
static int group_find(const char *n) { for (int i = 0; i < ngroups; i++) if (name_eq(groups[i].name, n)) return i; return -1; }
static int prop_find(sgroup *g, const char *n) { for (int i = 0; i < g->n; i++) if (name_eq(g->p[i].name, n)) return i; return -1; }
static int prop_add(sgroup *g, const char *n)
{
    g->p = realloc(g->p, sizeof *g->p * (size_t)(g->n + 1));
    g->p[g->n].name = strdup(n);
    g->p[g->n].v = vb_v_empty();
    return g->n++;
}
static vbvar spm_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    ospm *s = (ospm *)vb_oid(o);
    *found = 1;
    if (o->cls == &cls_spm_mgr) {
        if (!strcmp(name, "createpropertygroup")) {
            if (argc < 4) { vb_raise(450); return vb_v_empty(); }
            char *n = strdup(vb_stoutf8(vb_v2s(argv[0])));
            if (vb_errpend) { free(n); return vb_v_empty(); }
            int g = group_find(n), ex = g >= 0;
            if (!ex) {
                groups = realloc(groups, sizeof *groups * (size_t)(ngroups + 1));
                g = ngroups++;
                memset(&groups[g], 0, sizeof groups[g]);
                groups[g].name = n;
                groups[g].iso = vb_v2l(argv[1]); groups[g].rel = vb_v2l(argv[2]);
            } else free(n);
            vb_vset(&argv[1], vb_v_l(groups[g].iso));
            vb_vset(&argv[2], vb_v_l(groups[g].rel));
            vb_vset(&argv[3], vb_v_bool(ex ? -1 : 0));
            return spm_obj(&cls_spm_group, g, -1);
        }
        if (!strcmp(name, "group")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            int g = group_find(vb_stoutf8(vb_v2s(argv[0])));
            if (g < 0) { vb_raise(5); return vb_v_empty(); }
            return spm_obj(&cls_spm_group, g, -1);
        }
        if (!strcmp(name, "_newenum")) return retobj(vb_onew(&vb_cls_mts_callctx));
    } else if (o->cls == &cls_spm_group) {
        sgroup *g = &groups[s->g];
        int bypos = !strcmp(name, "createpropertybyposition") || !strcmp(name, "propertybyposition");
        if (!strcmp(name, "createproperty") || !strcmp(name, "createpropertybyposition")) {
            if (argc < 2) { vb_raise(450); return vb_v_empty(); }
            char n[64];
            if (bypos) snprintf(n, sizeof n, "\001%d", (int)vb_v2l(argv[0]));
            else snprintf(n, sizeof n, "%s", vb_stoutf8(vb_v2s(argv[0])));
            if (vb_errpend) return vb_v_empty();
            int p = prop_find(g, n), ex = p >= 0;
            if (!ex) p = prop_add(g, n);
            vb_vset(&argv[1], vb_v_bool(ex ? -1 : 0));
            return spm_obj(&cls_spm_prop, s->g, p);
        }
        if (!strcmp(name, "property") || !strcmp(name, "propertybyposition")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            char n[64];
            if (bypos) snprintf(n, sizeof n, "\001%d", (int)vb_v2l(argv[0]));
            else snprintf(n, sizeof n, "%s", vb_stoutf8(vb_v2s(argv[0])));
            int p = prop_find(g, n);
            if (p < 0) { vb_raise(5); return vb_v_empty(); }
            return spm_obj(&cls_spm_prop, s->g, p);
        }
    } else {
        if (!strcmp(name, "value")) {
            sprop *p = &groups[s->g].p[s->p];
            if (kind == VBM_LET || kind == VBM_SET) {
                if (argc < 1) { vb_raise(450); return vb_v_empty(); }
                vb_vset(&p->v, argv[argc - 1]);
                return vb_v_empty();
            }
            return vb_vtmp(p->v);
        }
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class cls_spm_mgr = { "ISharedPropertyGroupManager", sizeof(ospm), 0, 0, 0, 0, 0, 0, FB(spm_member) };
static const vb_class cls_spm_group = { "ISharedPropertyGroup", sizeof(ospm), 0, 0, 0, 0, 0, 0, FB(spm_member) };
static const vb_class cls_spm_prop = { "ISharedProperty", sizeof(ospm), 0, 0, 0, 0, 0, "value", FB(spm_member) };
const vb_class *vb_mts_spm_class(void) { return &cls_spm_mgr; }

/* TypeOf x Is / Set x = o with x As ObjectContext, ContextInfo ...: the interfaces of the objects above (com.c) */
int vb_mts_iid(vbobj o, const char *iid)
{
    static const struct { const vb_class *cls; const char *iid; } t[] = {
        { &vb_cls_mts_context, "{74C08646-CEDB-11CF-8B49-00AA00B8A790}" },   /* ObjectContext */
        { &vb_cls_mts_context, "{51372AE0-CAE7-11CF-BE81-00AA00A2FA25}" },   /* IObjectContext */
        { &vb_cls_mts_context, "{3C05E54B-A42A-11D2-AFC4-00C04F8EE1C4}" },   /* IContextState */
        { &vb_cls_mts_context, "{75B52DDB-E8ED-11D1-93AD-00AA00BA3258}" },   /* IObjectContextInfo */
        { &vb_cls_mts_info, "{19A5A02C-0AC8-11D2-B286-00C04F8EF934}" },      /* ContextInfo */
        { &vb_cls_mts_info, "{C99D6E75-2375-11D4-8331-00C04F605588}" },      /* ContextInfo2 */
        { &vb_cls_mts_security, "{E74A7215-014D-11D1-A63C-00A0C911B4E0}" },  /* SecurityProperty */
        { &vb_cls_mts_callctx, "{CAFC823E-B441-11D1-B82B-0000F8757E2A}" },   /* ISecurityCallContext */
        { &cls_appserver, "{74C08641-CEDB-11CF-8B49-00AA00B8A790}" },        /* IMTxAS */
        { &cls_secappobj, "{CAFC823F-B441-11D1-B82B-0000F8757E2A}" },        /* IGetSecurityCallContext */
        { &cls_txctx, "{7999FC21-D3C6-11CF-ACAB-00A024A55AEF}" },            /* ITransactionContext */
        { &cls_txctx, "{7999FC22-D3C6-11CF-ACAB-00A024A55AEF}" },            /* ITransactionContextEx */
        { &cls_spm_mgr, "{2A005C0D-A5DE-11CF-9E66-00AA00A3F464}" },          /* ISharedPropertyGroupManager */
        { &cls_spm_group, "{2A005C07-A5DE-11CF-9E66-00AA00A3F464}" },        /* ISharedPropertyGroup */
        { &cls_spm_prop, "{2A005C01-A5DE-11CF-9E66-00AA00A3F464}" },         /* ISharedProperty */
    };
    o = vb_oid(o);
    if (!o || !iid) return 0;
    for (size_t i = 0; i < sizeof t / sizeof t[0]; i++) {
        if (o->cls != t[i].cls) continue;
        const char *a = t[i].iid, *b = iid;
        while (*a && *b && toupper((unsigned char)*a) == toupper((unsigned char)*b)) { a++; b++; }
        if (!*a && !*b) return 1;
    }
    return 0;
}

/* CreateObject("TxCtx.TransactionContext") ... (scripting.c): the classes of the library by their ProgIDs */
const vb_class *vb_mts_progid(const char *low)
{
    if (!strcmp(low, "txctx.transactioncontext") || !strcmp(low, "txctx.transactioncontextex")) return &cls_txctx;
    if (!strcmp(low, "mtxspm.sharedpropertygroupmanager")) return &cls_spm_mgr;
    if (!strcmp(low, "mtxas.appserver")) return &cls_appserver;
    return 0;
}
