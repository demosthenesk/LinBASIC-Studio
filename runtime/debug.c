/* debug.c - the debugger of LinBASIC Studio, inside the program (lbvc --debug).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION).
 *
 * lbvc --debug puts VB_DBG(line) before every statement and a frame (vb_dbgframe) with the
 * variables in every procedure.  When the environment variable VBRT_DEBUG names a Unix socket
 * (a named pipe \\.\pipe\... on Windows: what QLocalServer listens on there), the program connects to the IDE and talks a line protocol (UTF-8, fields split by TAB):
 *
 *   program -> IDE   hello
 *                    break <module> <line> <reason>        reason: bp step pause stop error <n> <text>
 *                    var <name> <type> <value> ... end     (locals)
 *                    frame <module> <procedure> <line> ... end   (call stack, top first)
 *                    ok <value> | err <text>              (eval, exec)
 *   IDE -> program   bp+ <module> <line> | bp- <module> <line> | bpclear
 *                    go | step | over | out | runto <module> <line> | end | pause
 *                    locals [<frame>] | stack | eval <expr> | exec <statement>
 *                    next <module> <line>           Set Next Statement (the procedure that stopped): ok | err
 *                    errgo | errstep                after a break at an error: on with the error (Alt+F5, Alt+F8);
 *                                                   go / step there run the statement again (VB6's F5, F8)
 *                    trap 0|1|2                     Error Trapping: 0 Break on All Errors, 1 Break in Class
 *                                                   Module (the default), 2 Break on Unhandled Errors
 *                    watch <id> <kind> <module> <procedure> <expr>   (TABs) a watch that breaks: kind 1 Break
 *                                                   When Value Is True, 2 Break When Value Changes; module and
 *                                                   procedure empty: all  -> break <module> <line> watch <id>
 *                                                   (Break When Value Is True: when it becomes true); the same
 *                                                   <id> again replaces that watch
 *                    wdel <id> | wclear
 *
 * The program stops (its windows too, as in VB6) while it waits for the IDE. Pause (Ctrl+Break)
 * is read between statements. Immediate: ? expression and assignments, with the variables of the
 * procedure, the module variables, the forms and their controls, Me, members of objects (late
 * binding) and the common functions of VBA.
 */
#include "vbrt_int.h"
#include <ctype.h>
#ifndef _WIN32
#include <unistd.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <signal.h>
#ifndef _WIN32
#include <execinfo.h>
#endif
#endif

int vb_dbg_on;
static int sock = -1;           /* >= 0: connected to the IDE */
static vb_dbgframe *top;
/* the modules: the program's first (vb_dbg_init), then those of the components compiled into it (vb_dbg_component:
   their frames say vb_mbase + their own index; the program's modules put before them move their bases) */
static const char **modnames;
static int nmods, capmods;
static char *modkinds;                          /* C class, U user control, F form, M module: one a module */
static char *modhidden;                         /* 1: a module of a component the debugger does not show (a program
                                                   of the IDE that uses a component: its code runs as compiled code
                                                   does, as in VB6; shown when the IDE runs that component) */
static const char *prog_kinds;                  /* (vb_dbg_kinds, before vb_dbg_init) */
typedef struct { const vb_dbgvar *v; int n; } gseg_t;   /* the global variables: the program's, the components' */
static gseg_t *gsegs;
static int ngsegs;
static vb_i32 **cbases;                         /* the vb_mbase of each component */
static int ncbases;
enum { RUN, STEP_INTO, STEP_OVER, STEP_OUT, RUN_TO };
static int mode = RUN, step_depth, runto_mod = -1, runto_line;
static volatile int pause_req;
static unsigned poll_count;
static int err_reported;
vb_i32 vb_dbg_server;                           /* (comserver.c: its code called by another program) */
void *vb_ec_home;                               /* (comserver.c: the server's module - its functions, Edit and Continue) */
static int trap_mode = 1;                       /* 0 Break on All Errors, 1 Break in Class Module, 2 Unhandled */
static int brk_how;                             /* how break_loop ended: 0 go/step, 1 next, 2 errgo/errstep */

static int hidden(int mod) { return modhidden && mod >= 0 && mod < nmods && modhidden[mod]; }
static int is_class(int mod)
{
    return modkinds && mod >= 0 && mod < nmods && (modkinds[mod] == 'C' || modkinds[mod] == 'U');
}
void vb_dbg_kinds(const char *kinds) { prog_kinds = kinds; }

/* modules into the table at `at` (0: the program's, before the components'; nmods: a component's) */
static void mods_insert(int at, const char *const *mods, int n, const char *kinds, int hide)
{
    if (n <= 0) return;
    if (nmods + n > capmods) {
        capmods = (nmods + n) * 2;
        modnames = realloc(modnames, (size_t)capmods * sizeof *modnames);
        modkinds = realloc(modkinds, (size_t)capmods + 1);
        modhidden = realloc(modhidden, (size_t)capmods);
    }
    memmove(modnames + at + n, modnames + at, (size_t)(nmods - at) * sizeof *modnames);
    memmove(modkinds + at + n, modkinds + at, (size_t)(nmods - at));
    memmove(modhidden + at + n, modhidden + at, (size_t)(nmods - at));
    for (int i = 0; i < n; i++) {
        modnames[at + i] = mods[i];
        modkinds[at + i] = kinds && (int)strlen(kinds) > i ? kinds[i] : 'M';
        modhidden[at + i] = (char)hide;
    }
    nmods += n;
    modkinds[nmods] = 0;
}
static void globals_add(int first, const vb_dbgvar *v, int n)
{
    if (!v || n <= 0) return;
    gsegs = realloc(gsegs, (size_t)(ngsegs + 1) * sizeof *gsegs);
    if (first) { memmove(gsegs + 1, gsegs, (size_t)ngsegs * sizeof *gsegs); gsegs[0].v = v; gsegs[0].n = n; }
    else { gsegs[ngsegs].v = v; gsegs[ngsegs].n = n; }
    ngsegs++;
}

/* ---------------------------------------------------------------- watches that break */
typedef struct { int id, kind, mod; char proc[128]; char expr[1024]; int has; char last[512]; } watch_t;
static watch_t *watches;
static int nwatches, capwatches;

/* ---------------------------------------------------------------- breakpoints */
typedef struct { int mod, line; } bp_t;
static bp_t *bps;
static int nbps, capbps;

static int bp_find(int mod, int line)
{
    for (int i = 0; i < nbps; i++) if (bps[i].mod == mod && bps[i].line == line) return i;
    return -1;
}

static int mod_index(const char *name)
{
    for (int i = 0; i < nmods; i++) if (!hidden(i) && strcasecmp(modnames[i], name) == 0) return i;
    return -1;
}

static void bp_cmd(const char *cmd)
{
    char mname[256]; int l;
    if (sscanf(cmd + 4, "%255s %d", mname, &l) == 2) {
        int mi = mod_index(mname), i = bp_find(mi, l);
        if (cmd[2] == '+' && mi >= 0 && i < 0) {
            if (nbps == capbps) { capbps = capbps ? capbps * 2 : 16; bps = realloc(bps, capbps * sizeof *bps); }
            bps[nbps].mod = mi; bps[nbps].line = l; nbps++;
        } else if (cmd[2] == '-' && i >= 0) bps[i] = bps[--nbps];
    }
}

/* watch <id> TAB <kind> TAB <module> TAB <procedure> TAB <expression> */
static int watch_find(int id)
{
    for (int i = 0; i < nwatches; i++) if (watches[i].id == id) return i;
    return -1;
}

static void watch_cmd(const char *cmd)
{
    const char *f[5];
    char buf[2048];
    snprintf(buf, sizeof buf, "%s", cmd + 6);
    int n = 0;
    f[n++] = buf;
    for (char *q = buf; *q && n < 5; q++) if (*q == '\t') { *q = 0; f[n++] = q + 1; }
    if (n < 5) return;
    int id = atoi(f[0]), kind = atoi(f[1]), mod = *f[2] ? mod_index(f[2]) : -1;
    int i = watch_find(id);
    if (i >= 0) {                               /* the same id again: the watch was edited */
        watch_t *o = &watches[i];
        if (o->kind == kind && o->mod == mod && !strcmp(o->proc, f[3]) && !strcmp(o->expr, f[4]) && (!*f[2] || mod >= 0))
            return;                             /* nothing changed: it keeps its last value */
        watches[i] = watches[--nwatches];
    }
    if (*f[2] && mod < 0) return;
    if (nwatches == capwatches) {
        capwatches = capwatches ? capwatches * 2 : 8;
        watches = realloc(watches, capwatches * sizeof *watches);
    }
    watch_t *w = &watches[nwatches++];
    memset(w, 0, sizeof *w);
    w->id = id;
    w->kind = kind;
    w->mod = mod;
    snprintf(w->proc, sizeof w->proc, "%s", f[3]);
    snprintf(w->expr, sizeof w->expr, "%s", f[4]);
}

/* what the IDE may send at any time: 1 if cmd was one of these */
static int sql_auto;                            /* the T-SQL Debugger: every stored procedure call (sqlauto 1, Phase 64 part 4) */
static int common_cmd(const char *cmd)
{
    if (!strncmp(cmd, "sqlauto ", 8)) { sql_auto = atoi(cmd + 8); return 1; }
    if (!strncmp(cmd, "bp+ ", 4) || !strncmp(cmd, "bp- ", 4)) { bp_cmd(cmd); return 1; }
    if (!strcmp(cmd, "bpclear")) { nbps = 0; return 1; }
    if (!strncmp(cmd, "trap ", 5)) { trap_mode = atoi(cmd + 5); return 1; }
    if (!strncmp(cmd, "watch ", 6)) { watch_cmd(cmd); return 1; }
    if (!strcmp(cmd, "wclear")) { nwatches = 0; return 1; }
    if (!strncmp(cmd, "wdel ", 5)) {
        int i = watch_find(atoi(cmd + 5));
        if (i >= 0) watches[i] = watches[--nwatches];
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- the socket */
#ifdef _WIN32
/* dbgpipe_win.c: the named pipe (windows.h and vbrt.h both name VT_EMPTY ...) */
int vb_dbgpipe_open(const char *path);
long vb_dbgpipe_write(const char *s, size_t n);
long vb_dbgpipe_read(char *s, size_t n);
int vb_dbgpipe_wait(int timeout_ms);
void vb_dbgpipe_close(void);
static int conn_open(const char *path) { return vb_dbgpipe_open(path); }
static long conn_write(const char *s, size_t n) { return vb_dbgpipe_write(s, n); }
static long conn_read(char *s, size_t n) { return vb_dbgpipe_read(s, n); }
static int conn_wait(int timeout_ms) { return vb_dbgpipe_wait(timeout_ms); }
static void conn_close(void) { vb_dbgpipe_close(); }
#else
static int conn_open(const char *path)
{
    int s = socket(AF_UNIX, SOCK_STREAM, 0);
    if (s < 0) return -1;
    struct sockaddr_un a;
    memset(&a, 0, sizeof a);
    a.sun_family = AF_UNIX;
    strncpy(a.sun_path, path, sizeof a.sun_path - 1);
    if (connect(s, (struct sockaddr *)&a, sizeof a) != 0) { close(s); return -1; }
    sock = s;
    return 0;
}
static long conn_write(const char *s, size_t n) { return (long)write(sock, s, n); }
static long conn_read(char *s, size_t n) { return (long)read(sock, s, n); }
static int conn_wait(int timeout_ms)
{
    struct pollfd p = { sock, POLLIN, 0 };
    return poll(&p, 1, timeout_ms) > 0;
}
static void conn_close(void) { if (sock >= 0) close(sock); }
#endif

static void disconnect(void)
{
    conn_close();
    sock = -1;
    vb_dbg_on = 0;
}

static void send_line(const char *s)
{
    if (sock < 0) return;
    size_t n = strlen(s);
    while (n) {
        long k = conn_write(s, n);
        if (k <= 0) { disconnect(); return; }
        s += k; n -= (size_t)k;
    }
    if (conn_write("\n", 1) != 1) disconnect();
}

static void sendf(const char *fmt, ...)
{
    char buf[8192];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    send_line(buf);
}

static char inbuf[65536];
static int inlen;

/* one command line; blocks (timeout_ms < 0) or polls */
static int read_line(char *out, int cap, int timeout_ms)
{
    for (;;) {
        char *nl = memchr(inbuf, '\n', inlen);
        if (nl) {
            int n = (int)(nl - inbuf);
            int k = n < cap - 1 ? n : cap - 1;
            memcpy(out, inbuf, k);
            out[k] = 0;
            if (k && out[k - 1] == '\r') out[k - 1] = 0;
            memmove(inbuf, nl + 1, inlen - n - 1);
            inlen -= n + 1;
            return 1;
        }
        if (sock < 0) return 0;
        if (!conn_wait(timeout_ms)) return 0;
        long k = conn_read(inbuf + inlen, sizeof inbuf - inlen - 1);
        if (k <= 0) { disconnect(); return 0; }
        inlen += (int)k;
    }
}

const char *vb_dbg_where(void);
#ifndef _WIN32
/* the robot (VBRT_MONKEY) sends SIGUSR1 to a program that is still running after its time: the program writes where
 * it is (the procedures that are running, the innermost first) and goes on, so a HANG says which loop it was in */
static void where_write(const char *what)
{
    static char buf[2048];
    int n = snprintf(buf, sizeof buf, "monkey: %s at", what);
    vb_dbgframe *f = top;
    for (int k = 0; f && k < 8 && n < (int)sizeof buf - 200; k++, f = f->parent)
        n += snprintf(buf + n, sizeof buf - (size_t)n, "%s %s.%s, line %d", k ? " <" : "",
                      f->mod >= 0 && f->mod < nmods ? modnames[f->mod] : "?", f->proc ? f->proc : "?", (int)f->line);
    if (!top) n += snprintf(buf + n, sizeof buf - (size_t)n, " (no procedure of the program: the runtime or a form)");
    if (n > (int)sizeof buf - 2) n = (int)sizeof buf - 2;
    buf[n++] = '\n';
    ssize_t r = write(2, buf, (size_t)n);
    (void)r;
}
static void where_signal(int sig) { (void)sig; where_write("HANG"); }
/* the robot: a program that crashes (a bug of the runtime or of lbvc) writes where it was, in the program and in the
 * runtime (the addresses: addr2line -f -e prog), then dies of the same signal (EXIT139 ...) */
static void crash_signal(int sig)
{
    char what[64];
    snprintf(what, sizeof what, "CRASH (signal %d, %s)", sig, sig == SIGSEGV ? "SIGSEGV" : sig == SIGABRT ? "SIGABRT" :
             sig == SIGBUS ? "SIGBUS" : sig == SIGFPE ? "SIGFPE" : sig == SIGILL ? "SIGILL" : "?");
    where_write(what);
    void *pc[24];
    int n = backtrace(pc, 24);
    ssize_t r = write(2, "monkey: CRASH native:", 21);
    for (int i = 0; i < n; i++) {
        char a[24];
        int k = snprintf(a, sizeof a, " %p", pc[i]);
        r = write(2, a, (size_t)k);
    }
    r = write(2, "\n", 1);
    (void)r;
    signal(sig, SIG_DFL);
    raise(sig);
}
static void crash_handlers(void)
{
    static char alt[65536];                     /* (a stack of its own: an overflow of the program's stack too) */
    stack_t ss = { 0 };
    ss.ss_sp = alt; ss.ss_size = sizeof alt;
    sigaltstack(&ss, 0);
    struct sigaction sa = { 0 };
    sa.sa_handler = crash_signal;
    sa.sa_flags = SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&sa.sa_mask);
    int sigs[] = { SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL };
    for (int i = 0; i < 5; i++) sigaction(sigs[i], &sa, 0);
}
#endif
/* connected to the IDE at path: hello, then its break points ... until go (or step, runto) */
static void handshake(const char *path)
{
    if (conn_open(path) != 0) return;
#ifdef _WIN32
    sock = 0;
#endif
    vb_dbg_on = 1;
    send_line("hello");
    /* the breakpoints of the IDE come first, then "go" */
    char cmd[4096];
    while (read_line(cmd, sizeof cmd, -1)) {
        if (strcmp(cmd, "go") == 0) break;
        if (strcmp(cmd, "step") == 0) { mode = STEP_INTO; break; }
        if (!strncmp(cmd, "runto ", 6)) {
            char m[256]; int l;
            if (sscanf(cmd + 6, "%255s %d", m, &l) == 2) { runto_mod = mod_index(m); runto_line = l; mode = RUN_TO; }
            break;
        }
        common_cmd(cmd);                        /* bp+, trap, watch ... */
    }
}

void vb_dbg_init(const char *const *mods, int n, const vb_dbgvar *globals, int ng)
{
    mods_insert(0, mods, n, prog_kinds, 0);        /* the program's modules first: the components' move on */
    for (int i = 0; i < ncbases; i++) *cbases[i] += n;
    globals_add(1, globals, ng);
    vb_where_hook = vb_dbg_where;
    const char *path = getenv("VBRT_DEBUG");
    if (getenv("VBRT_MONKEY") || getenv("VBRT_TRACE")) vb_dbg_on = 2;   /* only where the program is (errors) */
#ifndef _WIN32
    if (getenv("VBRT_MONKEY")) { signal(SIGUSR1, where_signal); crash_handlers(); }
#endif
    if (!path || !*path || sock >= 0) return;
    handshake(path);
}

/* a component compiled into the program (its registration): its modules and global variables, its base in the
   table (*base: the frames of its code say *base + their index). Its code has the hooks of the debugger, idle
   unless a debugger is there. A run of the component in the IDE (F5 of the ActiveX DLL / Control on Linux: the
   program that uses it is another one) writes the IDE's socket into <XDG_RUNTIME_DIR or /tmp>/linbasic-debug-
   <component>: the program connects to it at the registration, and the component's code breaks in the IDE */
void vb_dbg_component(const char *name, const char *const *mods, int n, const char *kinds, const vb_dbgvar *globals,
                      int ng, vb_i32 *base)
{
    *base = nmods;
    mods_insert(nmods, mods, n, kinds, 1);
    cbases = realloc(cbases, (size_t)(ncbases + 1) * sizeof *cbases);
    cbases[ncbases++] = base;
    globals_add(0, globals, ng);
    /* a project of the group that the IDE runs (VBRT_DEBUG_GROUP: the names of the group's other projects, Phase 49):
       its code is the program's own - break points, Stop, Step Into, Edit and Continue - as in VB6's group */
    const char *grp = getenv("VBRT_DEBUG_GROUP");
    if (grp && *grp && name) {
        size_t ln = strlen(name);
        for (const char *g = grp; *g; ) {
            const char *e = strchr(g, ',');
            size_t k = e ? (size_t)(e - g) : strlen(g);
            if (k == ln && strncasecmp(g, name, k) == 0) {
                for (int i = 0; i < n; i++) modhidden[*base + i] = 0;
                break;
            }
            if (!e) break;
            g = e + 1;
        }
    }
    const char *own = getenv("VBRT_DEBUG");
    if (sock >= 0 || (own && *own) || !name) return;    /* (the program's own run: vb_dbg_init connects) */
    const char *dir = getenv("XDG_RUNTIME_DIR");
#ifdef _WIN32
    if (!dir || !*dir) dir = getenv("TEMP");
#endif
    if (!dir || !*dir) dir = "/tmp";
    char p[1024], line[1024];
    int k = snprintf(p, sizeof p, "%s/linbasic-debug-", dir);
    for (const char *c = name; *c && k < (int)sizeof p - 1; c++) p[k++] = (char)tolower((unsigned char)*c);
    p[k] = 0;
    FILE *fp = fopen(p, "r");
    if (!fp) return;
    int ok = fgets(line, sizeof line, fp) != 0;
    fclose(fp);
    if (!ok) return;
    line[strcspn(line, "\r\n")] = 0;
    if (!*line) return;
    vb_where_hook = vb_dbg_where;
    vb_dbg_server = 1;                          /* (its errors go to the program that called it, as a COM server's) */
    for (int i = 0; i < n; i++) modhidden[*base + i] = 0;   /* the IDE runs this component: its code is shown */
    handshake(line);
}

/* ---------------------------------------------------------------- values */
static vbvar var_value(const vb_dbgvar *v, int *ok)
{
    *ok = 1;
    if (!v->p) { *ok = 0; return vb_v_empty(); }
    switch (v->vt) {
    case VT_I2: return vb_v_i(*(vb_i16 *)v->p);
    case VT_I4: return vb_v_l(*(vb_i32 *)v->p);
    case VT_R4: return vb_v_f(*(float *)v->p);
    case VT_R8: return vb_v_d(*(double *)v->p);
    case VT_CY: return vb_v_c(*(vb_cy *)v->p);
    case VT_I8: return vb_v_ll(*(vb_i64 *)v->p);
    case VT_DATE: return vb_v_date(*(vb_date *)v->p);
    case VT_BOOL: return vb_v_bool(*(vb_bool *)v->p);
    case VT_UI1: return vb_v_byte(*(vb_u8 *)v->p);
    case VT_BSTR: return vb_v_s(*(vbs *)v->p);
    case VT_VARIANT: return *(vbvar *)v->p;
    case VT_DISPATCH: return vb_v_obj(*(vbobj *)v->p);
    default:
        if (v->vt & VT_ARRAY) {
            vbarr *a = (vbarr *)v->p;
            if ((v->vt & 0xFFF) == 36) { *ok = 0; return vb_v_empty(); }
            return vb_v_arr(a, v->vt & 0xFFF);
        }
        *ok = 0;
        return vb_v_empty();
    }
}

static const char *vt_name(int vt)
{
    switch (vt & 0xFFF) {
    case VT_I2: return "Integer"; case VT_I4: return "Long"; case VT_R4: return "Single"; case VT_R8: return "Double";
    case VT_CY: return "Currency"; case VT_I8: return "LongLong"; case VT_DATE: return "Date"; case VT_BOOL: return "Boolean"; case VT_UI1: return "Byte";
    case VT_BSTR: return "String"; case VT_VARIANT: return "Variant"; case VT_DISPATCH: return "Object";
    case VT_DECIMAL: return "Decimal";
    case 36: return "(Type)";
    default: return "Variant";
    }
}

/* the text of a value as the Locals window shows it: "text", 12, True, Nothing, Empty */
static void show(vbvar v, char *out, int cap)
{
    if (v.vt & VT_ARRAY) {
        vbarr *a = vb_v_arrptr(v);
        if (!a || a->nd == 0) { snprintf(out, cap, "%s()", vt_name(v.vt)); return; }
        int k = snprintf(out, cap, "%s(", vt_name(v.vt));
        for (int d = 0; d < a->nd && k < cap; d++)
            k += snprintf(out + k, cap - k, "%s%d to %d", d ? ", " : "", a->lb[d], a->ub[d]);
        if (k < cap) snprintf(out + k, cap - k, ")");
        return;
    }
    switch (v.vt) {
    case VT_EMPTY: snprintf(out, cap, "Empty"); return;
    case VT_NULL: snprintf(out, cap, "Null"); return;
    case VT_DISPATCH:
        if (!v.u.o) { snprintf(out, cap, "Nothing"); return; }
        snprintf(out, cap, "%s", vb_stoutf8(vb_typename(v)));
        return;
    case VT_BSTR: {
        const char *s = vb_stoutf8(v.u.s);
        snprintf(out, cap, "\"%s\"", s);
        return;
    }
    case VT_ERROR: snprintf(out, cap, "Error %d", v.u.l); return;
    default:
        snprintf(out, cap, "%s", vb_stoutf8(vb_v2s(v)));
    }
}

static const char *type_of(vbvar v, const vb_dbgvar *d)
{
    if (d && d->vt == VT_VARIANT) {
        static char buf[64];
        snprintf(buf, sizeof buf, "Variant/%s", vb_stoutf8(vb_typename(v)));
        return buf;
    }
    if (d && (d->vt & VT_ARRAY)) return vt_name(d->vt);
    if (d && d->vt == VT_DISPATCH && v.u.o) return vb_stoutf8(vb_typename(v));
    return d ? vt_name(d->vt) : vb_stoutf8(vb_typename(v));
}

/* ---------------------------------------------------------------- errors inside the debugger */
static int take_error(char *msg, int cap)
{
    if (!vb_errpend) return 0;
    vb_err_take(0);
    snprintf(msg, cap, "Run-time error '%d': %s", vb_err_number(), vb_stoutf8(vb_err_description()));
    vb_err_clear();
    return 1;
}

/* ---------------------------------------------------------------- the expression evaluator */
typedef struct { const char *s; int err; char msg[512]; vb_dbgframe *f; } P;

static void skip(P *p) { while (*p->s == ' ' || *p->s == '\t') p->s++; }

static int peekw(P *p, const char *w)
{
    skip(p);
    size_t n = strlen(w);
    return strncasecmp(p->s, w, n) == 0 && !(isalnum((unsigned char)p->s[n]) || p->s[n] == '_');
}

static int eatw(P *p, const char *w) { if (peekw(p, w)) { p->s += strlen(w); return 1; } return 0; }
static int eat(P *p, const char *t) { skip(p); size_t n = strlen(t); if (!strncmp(p->s, t, n)) { p->s += n; return 1; } return 0; }
static void fail(P *p, const char *m) { if (!p->err) { p->err = 1; snprintf(p->msg, sizeof p->msg, "%s", m); } }

static int ident(P *p, char *out, int cap)
{
    skip(p);
    const char *s = p->s;
    if (!(isalpha((unsigned char)*s) || *s == '_' || (unsigned char)*s >= 0x80)) return 0;
    int k = 0;
    while ((isalnum((unsigned char)*s) || *s == '_' || (unsigned char)*s >= 0x80) && k < cap - 2) out[k++] = *s++;
    if (*s == '$' || *s == '%' || *s == '&' || *s == '!' || *s == '#' || *s == '@') out[k++] = *s++;
    out[k] = 0;
    p->s = s;
    return 1;
}

static vbvar expr(P *p);

static int args(P *p, vbvar *argv, int max)
{
    int n = 0;
    if (eat(p, ")")) return 0;
    for (;;) {
        if (n < max) argv[n++] = expr(p); else expr(p);
        if (p->err) return n;
        if (eat(p, ",")) continue;
        if (!eat(p, ")")) fail(p, "Expected: )");
        return n;
    }
}

static const vb_dbgvar *find_var(vb_dbgframe *f, const char *name)
{
    if (f) for (int i = 0; i < f->nvars; i++) if (f->vars[i].name && strcasecmp(f->vars[i].name, name) == 0) return &f->vars[i];
    if (f) for (int i = 0; i < f->nmvars; i++) if (f->mvars[i].name && strcasecmp(f->mvars[i].name, name) == 0) return &f->mvars[i];
    for (int k = 0; k < ngsegs; k++)
        for (int i = 0; i < gsegs[k].n; i++)
            if (gsegs[k].v[i].name && strcasecmp(gsegs[k].v[i].name, name) == 0) return &gsegs[k].v[i];
    return 0;
}

static void lower(char *d, const char *s, int cap)
{
    int k = 0;
    while (*s && k < cap - 1) { char c = *s++; d[k++] = (char)tolower((unsigned char)c); }
    d[k] = 0;
}

static vbvar call_builtin(P *p, const char *name, int argc, vbvar *a, int *found)
{
    *found = 1;
    char n[64];
    lower(n, name, sizeof n);
    size_t L = strlen(n);
    if (L && n[L - 1] == '$') n[--L] = 0;
#define NEED(k) if (argc < (k)) { fail(p, "Argument not optional"); return vb_v_empty(); }
    if (!strcmp(n, "len")) { NEED(1); return vb_v_l(vb_v2s(a[0]).len); }
    if (!strcmp(n, "ucase") || !strcmp(n, "lcase") || !strcmp(n, "trim") || !strcmp(n, "ltrim") || !strcmp(n, "rtrim")) {
        NEED(1);
        vbs s = vb_v2s(a[0]);
        vbs r = vb_scopy(s);
        if (n[0] == 'u' || (n[0] == 'l' && n[1] == 'c')) {
            for (int i = 0; i < r.len; i++) {
                vb_wchar c = r.p[i];
                r.p[i] = n[0] == 'u' ? (vb_wchar)((c >= 'a' && c <= 'z') || (c >= 0x3B1 && c <= 0x3C9 && c != 0x3C2) ? c - 32 : c)
                                     : (vb_wchar)((c >= 'A' && c <= 'Z') || (c >= 0x391 && c <= 0x3A9) ? c + 32 : c);
            }
            return vb_v_s(r);
        }
        int b = 0, e = r.len;
        if (n[0] != 'r') while (b < e && r.p[b] == ' ') b++;
        if (n[0] != 'l') while (e > b && r.p[e - 1] == ' ') e--;
        r.p += b; r.len = e - b;
        return vb_v_s(r);
    }
    if (!strcmp(n, "left") || !strcmp(n, "right")) {
        NEED(2);
        vbs s = vb_scopy(vb_v2s(a[0]));
        int k = vb_v2l(a[1]);
        if (k < 0) { vb_raise(5); return vb_v_empty(); }
        if (k > s.len) k = s.len;
        if (n[0] == 'r') s.p += s.len - k;
        s.len = k;
        return vb_v_s(s);
    }
    if (!strcmp(n, "mid")) {
        NEED(2);
        vbs s = vb_scopy(vb_v2s(a[0]));
        int st = vb_v2l(a[1]), k = argc > 2 ? vb_v2l(a[2]) : s.len;
        if (st < 1 || k < 0) { vb_raise(5); return vb_v_empty(); }
        if (st > s.len) { s.len = 0; return vb_v_s(s); }
        s.p += st - 1;
        s.len -= st - 1;
        if (k < s.len) s.len = k;
        return vb_v_s(s);
    }
    if (!strcmp(n, "cstr") || !strcmp(n, "str")) {
        NEED(1);
        vbs s = vb_v2s(a[0]);
        if (n[0] == 's' && a[0].vt != VT_BSTR) {
            double d = vb_v2d(a[0]);
            if (d >= 0) { char buf[64]; snprintf(buf, sizeof buf, " %s", vb_stoutf8(s)); return vb_v_s(vb_sfromutf8(buf)); }
        }
        return vb_v_s(s);
    }
    if (!strcmp(n, "cint")) { NEED(1); return vb_v_i(vb_v2i(a[0])); }
    if (!strcmp(n, "clng")) { NEED(1); return vb_v_l(vb_v2l(a[0])); }
    if (!strcmp(n, "cdbl") || !strcmp(n, "val")) {
        NEED(1);
        if (n[0] == 'v') return vb_v_d(atof(vb_stoutf8(vb_v2s(a[0]))));
        return vb_v_d(vb_v2d(a[0]));
    }
    if (!strcmp(n, "csng")) { NEED(1); return vb_v_f(vb_v2f(a[0])); }
    if (!strcmp(n, "cbool")) { NEED(1); return vb_v_bool(vb_v2bool(a[0])); }
    if (!strcmp(n, "cdate")) { NEED(1); return vb_v_date(vb_v2date(a[0])); }
    if (!strcmp(n, "abs")) { NEED(1); return vb_v_d(fabs(vb_v2d(a[0]))); }
    if (!strcmp(n, "int") || !strcmp(n, "fix")) { NEED(1); double d = vb_v2d(a[0]); return vb_v_d(n[0] == 'i' ? floor(d) : trunc(d)); }
    if (!strcmp(n, "sqr")) { NEED(1); return vb_v_d(sqrt(vb_v2d(a[0]))); }
    if (!strcmp(n, "asc")) { NEED(1); vbs s = vb_v2s(a[0]); if (!s.len) { vb_raise(5); return vb_v_empty(); } int c = vb_w2ansi(s.p[0]); return vb_v_i((vb_i16)(c < 0 ? '?' : c)); }
    if (!strcmp(n, "ascw")) { NEED(1); vbs s = vb_v2s(a[0]); if (!s.len) { vb_raise(5); return vb_v_empty(); } return vb_v_i((vb_i16)s.p[0]); }
    if (!strcmp(n, "chr") || !strcmp(n, "chrw")) {
        NEED(1);
        int c = vb_v2l(a[0]);
        vbs s = vb_scopy(vb_sfromutf8(" "));
        s.p[0] = n[3] == 'w' ? (vb_wchar)c : vb_ansi2w((unsigned char)c);
        return vb_v_s(s);
    }
    if (!strcmp(n, "hex")) { NEED(1); char b[32]; snprintf(b, sizeof b, "%X", (unsigned)vb_v2l(a[0])); return vb_v_s(vb_sfromutf8(b)); }
    if (!strcmp(n, "typename")) { NEED(1); return vb_v_s(vb_typename(a[0])); }
    if (!strcmp(n, "isempty")) { NEED(1); return vb_v_bool(a[0].vt == VT_EMPTY ? -1 : 0); }
    if (!strcmp(n, "isnull")) { NEED(1); return vb_v_bool(a[0].vt == VT_NULL ? -1 : 0); }
    if (!strcmp(n, "isnumeric")) {
        NEED(1);
        if (a[0].vt != VT_BSTR) return vb_v_bool((a[0].vt >= VT_I2 && a[0].vt <= VT_CY) || a[0].vt == VT_UI1 ? -1 : 0);
        char *e; const char *s = vb_stoutf8(a[0].u.s); strtod(s, &e);
        return vb_v_bool(*s && !*e ? -1 : 0);
    }
    if (!strcmp(n, "isobject")) { NEED(1); return vb_v_bool(a[0].vt == VT_DISPATCH ? -1 : 0); }
    if (!strcmp(n, "ubound") || !strcmp(n, "lbound")) {
        NEED(1);
        vbarr *ar = vb_v_arrptr(a[0]);
        if (vb_errpend) return vb_v_empty();
        int d = argc > 1 ? vb_v2l(a[1]) : 1;
        return vb_v_l(n[0] == 'u' ? vb_ubound(ar, d) : vb_lbound(ar, d));
    }
    if (!strcmp(n, "instr")) {
        NEED(2);
        int st = 1, i0 = 0;
        if (argc > 2) { st = vb_v2l(a[0]); i0 = 1; }
        vbs h = vb_v2s(a[i0]), nd = vb_v2s(a[i0 + 1]);
        for (int i = st - 1; i + nd.len <= h.len; i++)
            if (!memcmp(h.p + i, nd.p, nd.len * sizeof(vb_wchar))) return vb_v_l(i + 1);
        return vb_v_l(0);
    }
    if (!strcmp(n, "space") || !strcmp(n, "string")) {
        NEED(1);
        int k = vb_v2l(a[0]);
        vb_wchar c = ' ';
        if (n[1] == 't') { NEED(2); vbs cs = vb_v2s(a[1]); c = cs.len ? cs.p[0] : (vb_wchar)vb_v2l(a[1]); }
        if (k < 0) { vb_raise(5); return vb_v_empty(); }
        char *buf = malloc(k + 1); memset(buf, ' ', k); buf[k] = 0;
        vbs s = vb_scopy(vb_sfromutf8(buf)); free(buf);
        for (int i = 0; i < s.len; i++) s.p[i] = c;
        return vb_v_s(s);
    }
    *found = 0;
    return vb_v_empty();
}

/* a name, then .member(args) ... */
static vbvar primary(P *p)
{
    skip(p);
    const char *s = p->s;
    vbvar v = vb_v_empty();
    if (*s == '(') {
        p->s++;
        v = expr(p);
        if (!eat(p, ")")) fail(p, "Expected: )");
    } else if (*s == '"') {
        char buf[4096]; int k = 0;
        s++;
        for (;;) {
            if (!*s) { fail(p, "Expected: \""); break; }
            if (*s == '"') { if (s[1] == '"') { buf[k++] = '"'; s += 2; continue; } s++; break; }
            if (k < (int)sizeof buf - 1) buf[k++] = *s;
            s++;
        }
        buf[k] = 0;
        p->s = s;
        v = vb_v_s(vb_scopy(vb_sfromutf8(buf)));
    } else if (isdigit((unsigned char)*s) || (*s == '.' && isdigit((unsigned char)s[1]))) {
        char *e;
        double d = strtod(s, &e);
        int isint = 1;
        for (const char *q = s; q < e; q++) if (*q == '.' || *q == 'e' || *q == 'E') isint = 0;
        p->s = e;
        if (*p->s == '#' || *p->s == '!' || *p->s == '@' || *p->s == '&' || *p->s == '%') p->s++;
        v = isint && d >= -32768 && d <= 32767 ? vb_v_i((vb_i16)d) : isint && d >= -2147483648.0 && d <= 2147483647.0 ? vb_v_l((vb_i32)d) : vb_v_d(d);
    } else if (*s == '&' && (s[1] == 'H' || s[1] == 'h' || s[1] == 'O' || s[1] == 'o')) {
        char *e;
        long long n = strtoll(s + 2, &e, s[1] == 'H' || s[1] == 'h' ? 16 : 8);
        p->s = e;
        if (*p->s == '&') p->s++;
        v = n >= -32768 && n <= 65535 && (n <= 32767 || 1) ? vb_v_l((vb_i32)n) : vb_v_l((vb_i32)n);
    } else {
        char name[256];
        if (!ident(p, name, sizeof name)) { fail(p, "Expected: expression"); return v; }
        if (!strcasecmp(name, "True")) v = vb_v_bool(-1);
        else if (!strcasecmp(name, "False")) v = vb_v_bool(0);
        else if (!strcasecmp(name, "Nothing")) v = vb_v_obj(0);
        else if (!strcasecmp(name, "Empty")) v = vb_v_empty();
        else if (!strcasecmp(name, "Null")) v = vb_v_null();
        else if (!strcasecmp(name, "vbCrLf")) v = vb_v_s(vb_sfromutf8("\r\n"));
        else if (!strcasecmp(name, "vbTab")) v = vb_v_s(vb_sfromutf8("\t"));
        else if (!strcasecmp(name, "Me")) {
            if (!p->f || !p->f->self) { fail(p, "Invalid use of Me keyword"); return v; }
            v = vb_v_obj(p->f->self);
        } else {
            const vb_dbgvar *dv = find_var(p->f, name);
            vbvar argv[16]; int argc = 0, has_args = 0;
            if (eat(p, "(")) { has_args = 1; argc = args(p, argv, 16); if (p->err) return v; }
            if (dv) {
                int ok;
                v = var_value(dv, &ok);
                if (!ok) { fail(p, "Can't show this variable"); return v; }
                if (has_args) v = (v.vt & VT_ARRAY) ? vb_v_index(v, argc, argv) : vb_late(v, "", VBM_GET, argc, argv);
            } else {
                int found;
                v = call_builtin(p, name, argc, argv, &found);
                if (!found && p->f && p->f->self) {          /* a control or a member of the form/class */
                    char low[256];
                    lower(low, name, sizeof low);
                    v = vb_late_o(p->f->self, low, VBM_GET, argc, argv);
                    if (vb_errpend && vb_err_number_pending() == 438) { vb_err_clear_pending(); found = 0; }
                    else found = 1;
                }
                if (!found) { char m[300]; snprintf(m, sizeof m, "Variable not found: %s", name); fail(p, m); return v; }
            }
        }
    }
    /* .member(args) */
    for (;;) {
        skip(p);
        if (*p->s != '.' || isdigit((unsigned char)p->s[1])) break;
        p->s++;
        char name[256], low[256];
        if (!ident(p, name, sizeof name)) { fail(p, "Expected: identifier"); return v; }
        lower(low, name, sizeof low);
        vbvar argv[16]; int argc = 0;
        if (eat(p, "(")) { argc = args(p, argv, 16); if (p->err) return v; }
        v = vb_late(v, low, VBM_GET, argc, argv);
        if (vb_errpend) return v;
    }
    return v;
}

static vbvar unary(P *p);
static vbvar power(P *p)
{
    vbvar a = primary(p);
    while (!p->err && eat(p, "^")) a = vb_v_pow(a, unary(p));
    return a;
}
static vbvar unary(P *p)
{
    if (eat(p, "-")) return vb_v_neg(unary(p));
    if (eat(p, "+")) return unary(p);
    return power(p);
}
static vbvar mul(P *p)
{
    vbvar a = unary(p);
    for (;;) {
        if (p->err) return a;
        if (eat(p, "*")) a = vb_v_mul(a, unary(p));
        else if (eat(p, "/")) a = vb_v_div(a, unary(p));
        else return a;
    }
}
static vbvar idiv(P *p)
{
    vbvar a = mul(p);
    while (!p->err && eat(p, "\\")) a = vb_v_idiv(a, mul(p));
    return a;
}
static vbvar mod(P *p)
{
    vbvar a = idiv(p);
    while (!p->err && eatw(p, "Mod")) a = vb_v_mod(a, idiv(p));
    return a;
}
static vbvar add(P *p)
{
    vbvar a = mod(p);
    for (;;) {
        if (p->err) return a;
        skip(p);
        if (*p->s == '+') { p->s++; a = vb_v_add(a, mod(p)); }
        else if (*p->s == '-') { p->s++; a = vb_v_sub(a, mod(p)); }
        else return a;
    }
}
static vbvar cat(P *p)
{
    vbvar a = add(p);
    for (;;) {
        skip(p);
        if (p->err || *p->s != '&' || p->s[1] == 'H' || p->s[1] == 'h') return a;
        p->s++;
        a = vb_v_cat(a, add(p));
    }
}
static vbvar cmp(P *p)
{
    vbvar a = cat(p);
    for (;;) {
        if (p->err) return a;
        int op = -1;
        if (eat(p, "<>")) op = 1; else if (eat(p, "<=")) op = 4; else if (eat(p, ">=")) op = 5;
        else if (eat(p, "=")) op = 0; else if (eat(p, "<")) op = 2; else if (eat(p, ">")) op = 3;
        if (op < 0) return a;
        a = vb_v_cmp(a, cat(p), op, 0);
    }
}
static vbvar notx(P *p)
{
    if (eatw(p, "Not")) return vb_v_not(notx(p));
    return cmp(p);
}
static vbvar andx(P *p)
{
    vbvar a = notx(p);
    while (!p->err && eatw(p, "And")) a = vb_v_and(a, notx(p));
    return a;
}
static vbvar expr(P *p)
{
    vbvar a = andx(p);
    for (;;) {
        if (p->err) return a;
        if (eatw(p, "Or")) a = vb_v_or(a, andx(p));
        else if (eatw(p, "Xor")) a = vb_v_xor(a, andx(p));
        else return a;
    }
}

static vb_dbgframe *frame_at(int depth)
{
    vb_dbgframe *f = top;
    while (f && depth-- > 0) f = f->parent;
    return f;
}

static void do_eval(const char *text, int depth)
{
    vb_i32 m = vb_mark();
    P p = { text, 0, "", frame_at(depth) };
    vbvar v = expr(&p);
    char msg[600];
    skip(&p);
    if (!p.err && *p.s) fail(&p, "Expected: end of statement");
    if (take_error(msg, sizeof msg)) sendf("err\t%s", msg);
    else if (p.err) sendf("err\t%s", p.msg);
    else {
        static char out[6000];
        if (v.vt == VT_BSTR) snprintf(out, sizeof out, "%s", vb_stoutf8(v.u.s));
        else show(v, out, sizeof out);
        sendf("ok\t%s", out);
    }
    vb_release(m);
}

/* x = value, Set x = obj, obj.Prop = value, or a method call */
static void do_exec(const char *text, int depth)
{
    vb_i32 m = vb_mark();
    vb_dbgframe *f = frame_at(depth);
    P p = { text, 0, "", f };
    char msg[600];
    int is_set = eatw(&p, "Set");
    eatw(&p, "Let");
    const char *start = p.s;
    /* find a top-level '=' */
    const char *eq = 0;
    int depthp = 0, q = 0;
    for (const char *s = p.s; *s; s++) {
        if (*s == '"') q = !q;
        if (q) continue;
        if (*s == '(') depthp++;
        else if (*s == ')') depthp--;
        else if (*s == '=' && depthp == 0 && s > p.s && s[-1] != '<' && s[-1] != '>' && s[1] != '=') { eq = s; break; }
    }
    if (!eq) {                                 /* a call: Form1.Show, Text1.SetFocus */
        P c = { start, 0, "", f };
        expr(&c);
        if (take_error(msg, sizeof msg)) sendf("err\t%s", msg);
        else if (c.err) sendf("err\t%s", c.msg);
        else send_line("ok\t");
        vb_release(m);
        return;
    }
    P r = { eq + 1, 0, "", f };
    vbvar val = expr(&r);
    if (r.err) { sendf("err\t%s", r.msg); vb_release(m); return; }
    if (take_error(msg, sizeof msg)) { sendf("err\t%s", msg); vb_release(m); return; }
    /* the target: a variable, or obj.member */
    char lhs[1024];
    int n = (int)(eq - start);
    if (n >= (int)sizeof lhs) n = sizeof lhs - 1;
    memcpy(lhs, start, n);
    lhs[n] = 0;
    while (n && lhs[n - 1] == ' ') lhs[--n] = 0;
    char *dot = 0;
    q = 0; depthp = 0;
    for (char *s = lhs; *s; s++) {
        if (*s == '"') q = !q;
        if (q) continue;
        if (*s == '(') depthp++; else if (*s == ')') depthp--;
        else if (*s == '.' && depthp == 0) dot = s;
    }
    if (dot) {
        *dot = 0;
        P o = { lhs, 0, "", f };
        vbvar obj = expr(&o);
        char low[256];
        lower(low, dot + 1, sizeof low);
        if (o.err) { sendf("err\t%s", o.msg); vb_release(m); return; }
        vb_late(obj, low, is_set ? VBM_SET : VBM_LET, 1, &val);
    } else {
        const vb_dbgvar *dv = find_var(f, lhs);
        if (!dv || !dv->p) { sendf("err\tVariable not found: %s", lhs); vb_release(m); return; }
        switch (dv->vt) {
        case VT_I2: *(vb_i16 *)dv->p = vb_v2i(val); break;
        case VT_I4: *(vb_i32 *)dv->p = vb_v2l(val); break;
        case VT_R4: *(float *)dv->p = vb_v2f(val); break;
        case VT_R8: *(double *)dv->p = vb_v2d(val); break;
        case VT_CY: *(vb_cy *)dv->p = vb_v2c(val); break;
        case VT_I8: *(vb_i64 *)dv->p = vb_v2ll(val); break;
        case VT_DATE: *(vb_date *)dv->p = vb_v2date(val); break;
        case VT_BOOL: *(vb_bool *)dv->p = vb_v2bool(val); break;
        case VT_UI1: *(vb_u8 *)dv->p = vb_v2byte(val); break;
        case VT_BSTR: vb_sset((vbs *)dv->p, vb_v2s(val)); break;
        case VT_VARIANT: vb_vset((vbvar *)dv->p, val); break;
        case VT_DISPATCH: vb_oset((vbobj *)dv->p, val.vt == VT_DISPATCH ? val.u.o : vb_v2obj(val)); break;
        default: sendf("err\tCan't assign to this variable"); vb_release(m); return;
        }
    }
    if (take_error(msg, sizeof msg)) sendf("err\t%s", msg);
    else send_line("ok\t");
    vb_release(m);
}

static void send_vars(const char *tag, const vb_dbgvar *vars, int n)
{
    static char val[4000];
    for (int i = 0; i < n; i++) {
        const vb_dbgvar *d = &vars[i];
        if (!d->name || !d->p) continue;
        int ok;
        vbvar v = var_value(d, &ok);
        if (!ok) { sendf("%s\t%s\t%s\t%s", tag, d->name, vt_name(d->vt), d->vt == 36 ? "(Type)" : ""); continue; }
        show(v, val, sizeof val);
        sendf("%s\t%s\t%s\t%s", tag, d->name, type_of(v, d), val);
        if (vb_errpend) vb_err_clear_pending();
    }
}

/* locals: var lines, then mvar lines (the variables of the module, under Me) */
static void do_locals(int depth)
{
    vb_dbgframe *f = frame_at(depth);
    vb_i32 m = vb_mark();
    if (f) {
        send_vars("var", f->vars, f->nvars);
        send_vars("mvar", f->mvars, f->nmvars);
    }
    send_line("end");
    vb_release(m);
}

static void do_stack(void)
{
    for (vb_dbgframe *f = top; f; f = f->parent)
        sendf("frame\t%s\t%s\t%d", f->mod >= 0 && f->mod < nmods ? modnames[f->mod] : "?", f->proc, f->line);
    send_line("end");
}

/* the break mode: commands of the IDE until one of them goes on */
static void ec_cmd(char *cmd);
static int ec_stale(vb_dbgframe *f);
static void ec_leave_old(vb_dbgframe *f, vb_i32 line, int skip);
static vb_dbgframe *ec_next_f;
static vb_i32 ec_next_line;
static void break_loop(vb_dbgframe *f, const char *reason)
{
    sendf("break\t%s\t%d\t%s", f->mod >= 0 && f->mod < nmods ? modnames[f->mod] : "?", f->line, reason);
    char cmd[16384];
    mode = RUN;
    runto_mod = -1;
    pause_req = 0;
    brk_how = 0;
    while (sock >= 0) {
        if (!read_line(cmd, sizeof cmd, -1)) break;
        if (!strcmp(cmd, "go")) return;
        if (!strcmp(cmd, "step")) { mode = STEP_INTO; return; }
        if (!strcmp(cmd, "over")) { mode = STEP_OVER; step_depth = f->depth; return; }
        if (!strcmp(cmd, "out")) { mode = STEP_OUT; step_depth = f->depth; return; }
        if (!strcmp(cmd, "errgo")) { brk_how = 2; return; }
        if (!strcmp(cmd, "errstep")) { brk_how = 2; mode = STEP_INTO; return; }
        if (!strcmp(cmd, "end")) { disconnect(); vb_end(); }
        if (!strncmp(cmd, "runto ", 6)) {
            char mname[256]; int l;
            if (sscanf(cmd + 6, "%255s %d", mname, &l) == 2) { runto_mod = mod_index(mname); runto_line = l; mode = RUN_TO; }
            return;
        }
        if (!strncmp(cmd, "next ", 5)) {        /* Set Next Statement: a line of the procedure that stopped */
            char mname[256]; int l, k, st = 0;
            if (f == top && sscanf(cmd + 5, "%255s %d", mname, &l) == 2 && mod_index(mname) == f->mod) {
                if (ec_stale(f)) {              /* the procedure changed: a line of its new version (IDE's check) */
                    ec_next_f = f; ec_next_line = l; f->jump = 1; brk_how = 1; mode = STEP_INTO;
                    send_line("ok\t");
                    return;
                }
                for (k = 0; k < f->nlines; k++) if (f->lines[2 * k] == l) { st = f->lines[2 * k + 1]; break; }
            }
            if (!st) { send_line("err\tCan't set the next statement to this line: it must be a statement of the "
                                 "procedure that is running"); continue; }
            f->jump = st;
            brk_how = 1;
            mode = STEP_INTO;                   /* it stops again at that line, before running it */
            send_line("ok\t");
            return;
        }
        if (common_cmd(cmd)) continue;
        if (!strncmp(cmd, "ec\t", 3)) { ec_cmd(cmd + 3); continue; }
        if (!strncmp(cmd, "locals", 6)) { do_locals(atoi(cmd + 6)); continue; }
        if (!strcmp(cmd, "stack")) { do_stack(); continue; }
        if (!strncmp(cmd, "eval ", 5)) {
            /* eval <depth>\t<expression> */
            char *tab = strchr(cmd + 5, '\t');
            do_eval(tab ? tab + 1 : cmd + 5, tab ? atoi(cmd + 5) : 0);
            continue;
        }
        if (!strncmp(cmd, "exec ", 5)) {
            char *tab = strchr(cmd + 5, '\t');
            do_exec(tab ? tab + 1 : cmd + 5, tab ? atoi(cmd + 5) : 0);
            continue;
        }
    }
}

/* ---------------------------------------------------------------- the T-SQL Debugger (Phase 64)
 * program -> IDE   sqlcall <connect> <sql> <value>...   (TABs; \\ \t \n \r escaped, a Null value: \0)
 * IDE -> program   sqlexec <sql>                         (Phase 64 part 4) run on the program's connection; the answer:
 *                                                        sqlrow <value>... (its first row) or sqlfail <message>
 * IDE -> program   sqlgo                                 the call runs now (after the IDE's T-SQL Debugger)
 *                  sqlgo sdi                             the call runs now, SQL Server debugging it (the IDE ran
 *                                                        sp_sdidebug 'on' on the program's connection): after it the
 *                                                        runtime runs sp_sdidebug 'off' and says
 * program -> IDE   sqlend                                the call has ended
 * IDE -> program   sqlauto 1                             every stored procedure call (the T-SQL Debugger loaded and
 *                                                        "Automatically step into Stored Procedures" on: VB6 opens its
 *                                                        debugger on any call of the program run from the IDE)
 * Sent by the database runtime (ODBC: ADO, RDO) before it runs a statement that calls a procedure while the IDE steps
 * into a line (F8) or sqlauto is on, as VB6's "Automatically step into Stored Procedures through RDO and ADO
 * connections" (VB6 oracle, WinXP DEV: VBSDIDB runs select @@SPID, select @@SERVERNAME and sp_sdidebug 'on' on the
 * program's own connection, the program's call is debugged, then sp_sdidebug 'off' on it). */
int vb_dbg_sql_wanted(void) { return vb_dbg_on == 1 && sock >= 0 && (mode == STEP_INTO || sql_auto); }

static void esc_cat(char **buf, size_t *len, size_t *cap, const char *s, int null)
{
    if (*len + 4 > *cap) { *cap = *cap * 2 + 64; *buf = realloc(*buf, *cap); }
    (*buf)[(*len)++] = '\t';
    if (null) { (*buf)[(*len)++] = '\\'; (*buf)[(*len)++] = '0'; (*buf)[*len] = 0; return; }
    for (; s && *s; s++) {
        if (*len + 4 > *cap) { *cap = *cap * 2 + 64; *buf = realloc(*buf, *cap); }
        char c = *s;
        if (c == '\\' || c == '\t' || c == '\n' || c == '\r') {
            (*buf)[(*len)++] = '\\';
            (*buf)[(*len)++] = c == '\\' ? '\\' : c == '\t' ? 't' : c == '\n' ? 'n' : 'r';
        } else (*buf)[(*len)++] = c;
    }
    (*buf)[*len] = 0;
}

static void unesc(char *s)                     /* a field of a line of the IDE: \\ \t \n \r undone, in place */
{
    char *d = s;
    for (; *s; s++) {
        if (*s == '\\' && s[1]) { s++; *d++ = *s == 't' ? '\t' : *s == 'n' ? '\n' : *s == 'r' ? '\r' : *s; }
        else *d++ = *s;
    }
    *d = 0;
}
/* the IDE's part of a call of the program; 1 when SQL Server debugs it (sqlgo sdi: vb_dbg_sql_end after it). exec runs
 * a statement of the IDE on the program's connection: 0 and its first row (fields separated by \x1f), or -1 and the
 * error's text */
int vb_dbg_sql2(const char *connect, const char *sql, const char *const *vals, int nvals,
                int (*exec)(void *ctx, const char *sql, char *out, int cap), void *ctx)
{
    if (!vb_dbg_sql_wanted()) return 0;
    size_t cap = 256, len = 7;
    char *buf = malloc(cap);
    memcpy(buf, "sqlcall", 8);
    esc_cat(&buf, &len, &cap, connect, 0);
    esc_cat(&buf, &len, &cap, sql, 0);
    for (int i = 0; i < nvals; i++) esc_cat(&buf, &len, &cap, vals[i], vals[i] == 0);
    send_line(buf);
    free(buf);
    static char cmd[16384];
    while (sock >= 0) {                         /* (the program waits, as at a break) */
        if (!read_line(cmd, sizeof cmd, -1)) break;
        if (!strcmp(cmd, "sqlgo")) return 0;
        if (!strcmp(cmd, "sqlgo sdi")) return exec ? 1 : 0;
        if (!strncmp(cmd, "sqlexec\t", 8)) {
            static char out[8192];
            unesc(cmd + 8);
            int e = exec ? exec(ctx, cmd + 8, out, sizeof out) : (snprintf(out, sizeof out, "no connection"), -1);
            size_t c2 = 256, l2 = 6;
            char *b = malloc(c2);
            memcpy(b, e ? "sqlfail" : "sqlrow", e ? 8 : 7);
            l2 = e ? 7 : 6;
            if (e) esc_cat(&b, &l2, &c2, out, 0);
            else if (out[0] || strchr(out, '\x1f')) {
                for (char *p = out; p; ) {
                    char *q = strchr(p, '\x1f');
                    if (q) *q = 0;
                    esc_cat(&b, &l2, &c2, p, 0);
                    p = q ? q + 1 : 0;
                }
            }
            send_line(b);
            free(b);
            continue;
        }
        if (!strcmp(cmd, "end")) { disconnect(); vb_end(); }
        common_cmd(cmd);
    }
    return 0;
}
void vb_dbg_sql(const char *connect, const char *sql, const char *const *vals, int nvals)
{
    vb_dbg_sql2(connect, sql, vals, nvals, 0, 0);
}
void vb_dbg_sql_end(void)                       /* a call SQL Server debugged has ended (sp_sdidebug 'off' ran) */
{
    if (vb_dbg_on == 1 && sock >= 0) send_line("sqlend");
}

/* commands that may come while the program runs: pause, breakpoints */
static void poll_commands(void)
{
    char cmd[4096];
    while (read_line(cmd, sizeof cmd, 0)) {
        if (!strcmp(cmd, "pause")) pause_req = 1;
        else if (!strcmp(cmd, "end")) { disconnect(); vb_end(); }
        else common_cmd(cmd);
    }
}

/* where the program is (a --debug build): "Module.Procedure, line N", or "" */
static char err_where[300];                     /* where the error that is not handled came from */
static void where_of(vb_dbgframe *f, char *buf, int cap)
{
    snprintf(buf, (size_t)cap, "%s.%s, line %d", f->mod >= 0 && f->mod < nmods ? modnames[f->mod] : "?",
             f->proc ? f->proc : "?", f->line);
}
const char *vb_dbg_where(void)
{
    static char buf[300];
    if (vb_errpend && err_where[0]) return err_where;
    if (!top) return "";
    where_of(top, buf, sizeof buf);
    return buf;
}

/* ---------------------------------------------------------------- Edit and Continue (Phase 46)
 * IDE -> program (break mode)  ec <lib> <old=new,...> <module:old-new,old-new;module:...>   (TABs)  -> ok | err
 * <lib>: the library lbvc --ec-patch made of the change; old=new: a function of the program and its new version
 * there; the maps: the lines of each changed module before and after the change (the lines of VB_DBG).
 * The start of each old version gets a jump to the new one (the next calls); a frame of an old version goes on in
 * the new one at its next line (vb_dbgframe.gen: the change its code is of): VB_DBG goes to vb_ec_swap, which calls
 * the new version (vb_ec_handoff), and that one takes over the frame - its variables and temporaries (swapped, by
 * name and type), On Error, the statement of the line. */
typedef struct { char *name; vb_i32 gen; void **addr; int naddr; } ecfn_t;
static ecfn_t *ecfns;
static int necfns;
static vb_i32 ec_gen;                           /* the number of the last change */
typedef struct { vb_i32 gen, mod, n; vb_i32 *map; } ecmap_t;    /* (old, new) line pairs, by old */
static ecmap_t *ecmaps;
static int necmaps;
static vb_dbgframe *ec_from;                    /* the old frame whose call goes on in the new version */
static vb_i32 ec_line, ec_skip;                 /* its line there; 1: that line has stopped already */
static vb_dbgframe *ec_pend, *ec_pend_old;      /* the new frame that takes it over at its first line */
static vb_i32 ec_pend_line, ec_pend_skip;
/* (ec_next_f, ec_next_line: Set Next Statement in a procedure that changed - a line of its new version) */

static ecfn_t *ec_find(const char *name)
{
    for (int i = 0; i < necfns; i++) if (!strcmp(ecfns[i].name, name)) return &ecfns[i];
    return 0;
}

/* a frame whose code is of before a change of its function */
static int ec_stale(vb_dbgframe *f)
{
    if (f->gen >= ec_gen || !f->cfn) return 0;
    ecfn_t *e = ec_find(f->cfn);
    if (e && e->gen > f->gen) return 1;
    f->gen = ec_gen;                            /* (not changed since: its lines are those of now) */
    return 0;
}

/* a line of a frame of the change gen in the lines of now; *changed: its text changed */
#define EC_CHANGED 0x40000000
static vb_i32 ec_map_line2(int mod, vb_i32 gen, vb_i32 line, int *changed)
{
    if (changed) *changed = 0;
    for (int i = 0; i < necmaps; i++) {
        ecmap_t *m = &ecmaps[i];
        if (m->mod != mod || m->gen <= gen) continue;
        vb_i32 nl = -1;
        for (int k = 0; k < m->n; k++)          /* the line, or the next one that is still there */
            if (m->map[2 * k] >= line) {
                nl = m->map[2 * k + 1];
                if (changed && ((nl & EC_CHANGED) || m->map[2 * k] != line)) *changed = 1;
                nl &= ~EC_CHANGED;
                break;
            }
        if (nl >= 0) line = nl;
    }
    return line;
}
static vb_i32 ec_map_line(int mod, vb_i32 gen, vb_i32 line) { return ec_map_line2(mod, gen, line, 0); }

static vb_i32 ec_stmt_of(vb_dbgframe *f, vb_i32 line)
{
    vb_i32 best = 0, bl = 0;
    for (int k = 0; k < f->nlines; k++) {
        vb_i32 l = f->lines[2 * k];
        if (l >= line && (!best || l < bl)) { best = f->lines[2 * k + 1]; bl = l; }
    }
    if (!best && f->nlines) best = f->lines[2 * (f->nlines - 1) + 1];   /* (the rest deleted: its last statement) */
    return best;
}

static void ec_swapmem(void *a, void *b, size_t n)
{
    unsigned char *x = a, *y = b, t;
    if (a == b) return;
    while (n--) { t = *x; *x++ = *y; *y++ = t; }
}

/* the new frame f takes over the old one: variables, temporaries, On Error; the statement of the line */
static void ec_take(vb_dbgframe *f)
{
    vb_dbgframe *o = ec_pend_old;
    for (int i = 0; i < f->nvars; i++) {
        const vb_dbgvar *nv = &f->vars[i];
        if (!nv->name || !nv->p || !f->vsz) continue;
        for (int k = 0; k < o->nvars; k++) {
            const vb_dbgvar *ov = &o->vars[k];
            if (ov->name && ov->p && o->vsz && !strcasecmp(ov->name, nv->name) && ov->vt == nv->vt
                && o->vsz[k] == f->vsz[i]) { ec_swapmem(nv->p, ov->p, (size_t)f->vsz[i]); break; }
        }
    }
    for (int i = 0; i < f->ntmps; i++) {        /* "line.n:ctype": the line of the old one in the lines of now */
        const char *nk = f->tmps[i].name;
        for (int k = 0; k < o->ntmps; k++) {
            const char *ok = o->tmps[k].name, *dot = strchr(ok, '.');
            char key[300];
            if (!dot) continue;
            snprintf(key, sizeof key, "%d%s", (int)ec_map_line(o->mod, o->gen, atoi(ok)), dot);
            if (strcmp(key, nk) || f->tsz[i] != o->tsz[k]) continue;
            ec_swapmem(f->tmps[i].p, o->tmps[k].p, (size_t)f->tsz[i]);
            size_t kl = strlen(nk);
            if (kl && nk[kl - 1] == '*') {      /* a pointer (With of a Type): into a variable of the old frame */
                char *pv = *(char **)f->tmps[i].p;
                for (int v = 0; v < o->nvars && o->vsz; v++) {
                    char *b = o->vars[v].p;
                    if (!b || pv < b || pv >= b + o->vsz[v]) continue;
                    for (int w = 0; w < f->nvars; w++)
                        if (f->vars[w].p && !strcasecmp(f->vars[w].name, o->vars[v].name)) {
                            *(char **)f->tmps[i].p = (char *)f->vars[w].p + (pv - b);
                            break;
                        }
                    break;
                }
            }
            break;
        }
    }
    if (f->ehmode && o->ehmode) *f->ehmode = *o->ehmode;
    if (f->inh && o->inh) *f->inh = *o->inh;
    if (f->ehlabel && o->ehlabel) *f->ehlabel = *o->ehlabel;
    f->jump = ec_stmt_of(f, ec_pend_line);
    f->ec = ec_pend_skip;                       /* 1: its line stopped in the old version: not again */
    ec_pend = ec_pend_old = 0;
}

void vb_ec_handoff(vb_dbgframe *f) { ec_from = f; }

/* the member variables a change added to a class (VB6 takes a new Private one in break mode, oracle DEV-49 g03): the
   objects made before the change keep their size, so the new members are beside them (ecpatch: the patch's
   ((C_x *)o)->f_new is *vb_ec_ext(o, "C_x.f_new", size)); vb_orelease drops them with the object */
typedef struct ecx { void *o; char *k; void *p; struct ecx *next; } ecx;
static ecx *ecx_tab[256];
int vb_ec_nx;

void *vb_ec_ext(void *o, const char *k, vb_i32 n)
{
    unsigned h = (unsigned)(((size_t)o >> 4) & 255);
    for (ecx *e = ecx_tab[h]; e; e = e->next)
        if (e->o == o && !strcmp(e->k, k)) return e->p;
    ecx *e = (ecx *)calloc(1, sizeof *e);
    if (e) { e->p = calloc(1, n > 0 ? (size_t)n : 1); e->k = strdup(k); }
    if (!e || !e->p || !e->k) { vb_raise(7); static double junk[16]; return junk; }
    e->o = o; e->next = ecx_tab[h]; ecx_tab[h] = e; vb_ec_nx++;
    return e->p;
}

void vb_ec_ext_drop(void *o)
{
    ecx **pp = &ecx_tab[((size_t)o >> 4) & 255];
    while (*pp) {
        ecx *e = *pp;
        if (e->o == o) { *pp = e->next; free(e->p); free(e->k); free(e); vb_ec_nx--; }
        else pp = &e->next;
    }
}

static void ec_leave_old(vb_dbgframe *f, vb_i32 line, int skip);
/* after a break: the procedure changed in break mode - its line in the new version, which runs it without a break
   (Set Next Statement there: the line it names, where it breaks) */
static void ec_after_break(vb_dbgframe *f, vb_i32 line)
{
    if (!ec_gen) return;
    if (f->jump > 0 && ec_next_f == f) { f->jump = 0; ec_leave_old(f, line, 0); }
    else if (!f->jump && ec_stale(f)) ec_leave_old(f, line, 1);
}

/* the old version of a frame ends here: its call goes on in the new one (VB_DBG -> vb_ec_swap) */
static void ec_leave_old(vb_dbgframe *f, vb_i32 line, int skip)
{
    if (ec_next_f == f) { line = ec_next_line; skip = 0; ec_next_f = 0; }
    else line = ec_map_line(f->mod, f->gen, line);
    ec_line = line;
    ec_skip = skip;
    f->jump = -1;
}

/* (ec_os.c: the system's part) */
void *vb_ec_lib_open(const char *path, char *err, int cap);
void *vb_ec_sym(void *lib, const char *name);
int vb_ec_patch_entry(void *at, void *to);
#define ec_lib_open vb_ec_lib_open
#define ec_sym vb_ec_sym
#define ec_patch_entry vb_ec_patch_entry

static char *ec_tok(char **s, char sep)
{
    char *t = *s, *e;
    if (!t || !*t) return 0;
    e = strchr(t, sep);
    if (e) { *e = 0; *s = e + 1; } else *s = t + strlen(t);
    return t;
}

static void ec_cmd(char *cmd)
{
    char err[600] = "";
    char *lib = cmd, *pairs = strchr(lib, '\t'), *maps = 0;
    if (pairs) { *pairs++ = 0; maps = strchr(pairs, '\t'); if (maps) *maps++ = 0; }
    if (!pairs) { send_line("err\tec: bad command"); return; }
    void *h = ec_lib_open(lib, err, sizeof err);
    if (!h) { sendf("err\tEdit and Continue: %s", err); return; }
    vb_i32 g = ec_gen + 1;
    /* the functions: all are found first, then patched */
    int np = 0;
    char *save = pairs;
    for (char *p; (p = ec_tok(&save, ',')) != 0;) {
        char *eq = strchr(p, '=');
        if (!eq) continue;
        *eq = 0;
        ecfn_t *e = ec_find(p);
        void *nw = ec_sym(h, eq + 1);
        if (!nw) { sendf("err\tEdit and Continue: %s not in %s", eq + 1, lib); return; }
        if (!e) {
            void *old = ec_sym(0, p);
            if (!old) { sendf("err\tEdit and Continue: %s not in the program", p); return; }
            ecfns = realloc(ecfns, sizeof *ecfns * (size_t)(necfns + 1));
            e = &ecfns[necfns++];
            e->name = strdup(p); e->gen = 0; e->addr = malloc(sizeof(void *)); e->addr[0] = old; e->naddr = 1;
        }
        for (int k = 0; k < e->naddr; k++)      /* every older version jumps to the newest */
            if (!ec_patch_entry(e->addr[k], nw)) { sendf("err\tEdit and Continue: the code of %s can't be changed", p); return; }
        e->addr = realloc(e->addr, sizeof(void *) * (size_t)(e->naddr + 1));
        e->addr[e->naddr++] = nw;
        e->gen = g;
        np++;
    }
    save = maps;
    for (char *m; (m = ec_tok(&save, ';')) != 0;) {
        char *colon = strchr(m, ':');
        if (!colon) continue;
        *colon = 0;
        int mod = mod_index(m);
        if (mod < 0) continue;
        ecmaps = realloc(ecmaps, sizeof *ecmaps * (size_t)(necmaps + 1));
        ecmap_t *em = &ecmaps[necmaps++];
        em->gen = g; em->mod = mod; em->n = 0; em->map = 0;
        for (char *q = colon + 1; *q;) {
            int o, nl, used = 0;
            if (sscanf(q, "%d-%d%n", &o, &nl, &used) != 2) break;
            q += used;
            if (*q == '*') { nl |= EC_CHANGED; q++; }   /* (a line whose text changed) */
            em->map = realloc(em->map, sizeof(vb_i32) * (size_t)(2 * em->n + 2));
            em->map[2 * em->n] = o; em->map[2 * em->n + 1] = nl; em->n++;
            if (*q == ',') q++;
        }
    }
    ec_gen = g;
    sendf("ok\t%d", np);
}

/* ---------------------------------------------------------------- the hooks */
void vb_dbg_enter(vb_dbgframe *f)
{
    if (hidden(f->mod)) return;
    f->parent = top;
    f->depth = top ? top->depth + 1 : 0;
    top = f;
    f->gen = ec_gen;
    if (ec_from) {                              /* the new version of a call that runs: it takes over at its first line */
        if (f->cfn && ec_from->cfn && !strcmp(f->cfn, ec_from->cfn)) {
            ec_pend = f; ec_pend_old = ec_from; ec_pend_line = ec_line; ec_pend_skip = ec_skip;
            f->ec = 2;
        }
        ec_from = 0;
    }
}

void vb_dbg_leave(vb_dbgframe *f)
{
    if (hidden(f->mod)) return;
    if (top == f) top = f->parent;
    if (ec_pend == f) ec_pend = ec_pend_old = 0;
    if (mode == STEP_OUT && f->depth <= step_depth) { mode = STEP_INTO; }
}

/* the watches of the procedure that runs: 0, or the reason of a break ("watch\t<id>") */
static const char *check_watches(vb_dbgframe *f)
{
    static char why[40];
    for (int i = 0; i < nwatches; i++) {
        watch_t *w = &watches[i];
        if (w->mod >= 0 && w->mod != f->mod) continue;
        if (w->proc[0] && (!f->proc || strcasecmp(w->proc, f->proc) != 0)) continue;
        vb_i32 m = vb_mark();
        void *st = vb_err_stash();
        P p = { w->expr, 0, "", f };
        vbvar v = expr(&p);
        int bad = p.err || vb_errpend;
        if (vb_errpend) vb_err_clear_pending();   /* (out of context: no break, Err stays as it was) */
        vb_err_unstash(st);
        int hit = 0;
        if (!bad) {
            if (w->kind == 1) {                 /* Break When Value Is True: when it becomes true (not zero) */
                void *s2 = vb_err_stash();
                int now = vb_v2bool(v) != 0;
                if (vb_errpend) { vb_err_clear_pending(); now = 0; }
                vb_err_unstash(s2);
                hit = now && !(w->has && w->last[0] == '1');
                w->last[0] = now ? '1' : '0';
                w->last[1] = 0;
                w->has = 1;
            } else {                            /* Break When Value Changes */
                char now[512];
                show(v, now, sizeof now);
                if (w->has && strcmp(now, w->last) != 0) hit = 1;
                snprintf(w->last, sizeof w->last, "%s", now);
                w->has = 1;
            }
        }
        vb_release(m);
        if (hit) { snprintf(why, sizeof why, "watch\t%d", w->id); return why; }
    }
    return 0;
}

void vb_dbg_line(vb_dbgframe *f, vb_i32 line)
{
    if (hidden(f->mod)) return;
    top = f;                                   /* after an error the frames of the callee are gone */
    if (f->ec == 2 && ec_pend == f) { ec_take(f); return; }   /* Edit and Continue: the new version takes over */
    if (f->jump) return;                       /* Set Next Statement: VB_DBG goes there first */
    if (f->ec == 1) { f->ec = 0; f->line = line; return; }   /* (the line that stopped in the old version) */
    if (ec_gen && ec_stale(f)) { ec_leave_old(f, line, 0); return; }   /* a caller of an old version: on in the new */
    f->line = line;
    if (!vb_errpend) err_where[0] = 0;
    if (vb_dbg_on == 2) return;
    if (!vb_errpend) err_reported = 0;
    if ((++poll_count & 1023) == 0 || pause_req) poll_commands();
    const char *why = 0;
    if (pause_req) why = "pause";
    else if (mode == STEP_INTO) why = "step";
    else if (mode == STEP_OVER && f->depth <= step_depth) why = "step";
    else if (mode == RUN_TO && f->mod == runto_mod && line == runto_line) why = "step";
    if (!why && nbps && bp_find(f->mod, line) >= 0) why = "bp";
    if (!why && nwatches) why = check_watches(f);
    if (why) {
        break_loop(f, why);
        ec_after_break(f, line);
    }
}

void vb_dbg_stop(vb_dbgframe *f)
{
    if (vb_dbg_on != 1 || hidden(f->mod)) { vb_stop(); return; }
    break_loop(f, "stop");
    if (ec_gen && !f->jump && ec_stale(f)) {    /* VB6: a Stop changed in break mode runs what replaced it; */
        int changed;                            /* else the call goes on after the Stop */
        ec_map_line2(f->mod, f->gen, f->line, &changed);
        if (changed) { ec_leave_old(f, f->line, 1); return; }
        ec_next_f = f;                          /* the first statement of the new version after the Stop's line */
        ec_next_line = ec_map_line(f->mod, f->gen, f->line) + 1;
        ec_leave_old(f, 0, 0);
        return;
    }
    ec_after_break(f, f->line);
}

/* an error that no procedure of the call stack will handle: break at its line, as VB6 does */
/* the break at an error: F5 / F8 run the statement again (VB6), Alt+F5 / Alt+F8 go on with the error (errgo,
 * errstep), Set Next Statement goes to another line; the error is dropped unless it goes on */
static void error_break(vb_dbgframe *f)
{
    char reason[700];
    snprintf(reason, sizeof reason, "error\t%d\t%s", vb_err_number_pending(), vb_err_text_pending());
    err_reported = 1;
    vb_i32 save = vb_errpend;
    vb_errpend = 0;                            /* Locals and Immediate work while the error waits */
    break_loop(f, reason);
    if (brk_how == 2 || sock < 0) { vb_errpend = save; return; }
    if (ec_gen && ec_stale(f)) {                /* changed in break mode: the line again in the new version */
        if (brk_how == 1 && ec_next_f == f) { f->jump = 0; ec_leave_old(f, 0, 0); }
        else ec_leave_old(f, f->line, 1);
    }
    else if (brk_how == 0 && f->cur && *f->cur > 0) f->jump = *f->cur;   /* the statement again */
    err_reported = 0;
}

void vb_dbg_error(vb_dbgframe *f)
{
    if (hidden(f->mod)) return;
    if (vb_dbg_on == 2 && vb_errpend && !err_where[0]) where_of(f, err_where, sizeof err_where);
    if (vb_dbg_on != 1 || !vb_errpend || err_reported) return;
    int cls = is_class(f->mod);
    /* Break on Unhandled Errors: an error of a class module stops at the call, in the caller (MSDN: Debugging Class
     * Modules) - it goes up as the caller's error, and stops there */
    if (trap_mode == 2 && cls && f->parent) return;
    /* a COM server in a run of the IDE: unhandled in it, the error goes to the program that called it (VB6: the
       caller is outside the IDE, it stops nowhere) */
    if (trap_mode == 2 && vb_dbg_server) return;
    if (trap_mode != 0)
        for (vb_dbgframe *g = f->parent; g; g = g->parent) {
            if (trap_mode == 1 && cls && !is_class(g->mod)) break;   /* Break in Class Module: unhandled in the class */
            if (g->ehmode && *g->ehmode != 0 && !(g->inh && *g->inh)) return;   /* a caller has On Error */
        }
    error_break(f);
}

/* an error that the procedure itself handles (On Error GoTo / Resume Next): only Break on All Errors stops */
void vb_dbg_trap(vb_dbgframe *f)
{
    if (vb_dbg_on != 1 || !vb_errpend || trap_mode != 0 || err_reported || hidden(f->mod)) return;   /* (once) */
    error_break(f);
}
