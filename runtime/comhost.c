/* comhost.c - COM for the programs on Linux, through lbcomhost.exe in Wine (Phase 15.6; decision 28/11/2026: "both":
 * a global setting of Tools > Options and a file of the program next to it).
 *
 * A class the runtime does not have itself (scripting.c, libvbdb, the components of the program) is asked of the
 * host: it runs in the Wine the settings say, creates the object there and does the calls of IDispatch the program
 * sends it (comhost_proto.h). The object is an RCW here as on Windows (com.c): late binding by name, the default
 * member, For Each, TypeName, WithEvents; an object of the program given to COM is referenced by an id and its calls
 * come back (CALL). Early binding (x As Lib.IFace) goes through IDispatch here. Only objects without a window on a
 * form: the ActiveX controls of the forms stay the box of 15.4 on Linux.
 *
 * Which Wine: the first that says, for each of "wine" (the program) and "prefix" (WINEPREFIX):
 *   1. <program>.wine next to the program (lines key=value; a relative path is relative to the program's folder),
 *   2. $XDG_CONFIG_HOME/linbasic-studio/comhost.conf (what Tools > Options of the IDE writes),
 *   3. the environment: LBVC_WINE, WINEPREFIX,
 *   4. "wine" of the PATH and ~/.wine (Wine's own default).
 * The host: LBVC_COMHOST, else lbcomhost.exe next to the program (the compiler copies it there), else "host=" of the
 * files above.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#include "vbrt.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <strings.h>

#ifdef _WIN32

void vb_com_pump(void);
void vb_comhost_poll(void) { vb_com_pump(); }   /* Windows: COM itself (com.c) - DoEvents dispatches its messages */

#else

#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <limits.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "comhost_proto.h"

void vb_err_pending_parts(vb_i32 *num, vbs *src, vbs *desc);   /* core.c */
void *vb_err_stash(void);
void vb_err_unstash(void *p);
void vb_err_clear_pending(void);

#define VT_UNCHANGED 0xFFFF                     /* an argument of RET that did not change */

static int trace;
#define TRACE(...) do { if (trace) { fprintf(stderr, "comhost: " __VA_ARGS__); fflush(stderr); } } while (0)

/* ---------------------------------------------------------------- buffers */
typedef struct { unsigned char *p; size_t n, cap; } wbuf;
typedef struct { const unsigned char *p; size_t n, pos; int bad; } rbuf;

static void put(wbuf *w, const void *d, size_t n)
{
    if (w->n + n > w->cap) {
        size_t c = w->cap ? w->cap * 2 : 256;
        while (c < w->n + n) c *= 2;
        unsigned char *np = (unsigned char *)realloc(w->p, c);
        if (!np) return;
        w->p = np; w->cap = c;
    }
    memcpy(w->p + w->n, d, n);
    w->n += n;
}
static void put_u8(wbuf *w, unsigned v) { unsigned char b = (unsigned char)v; put(w, &b, 1); }
static void put_u16(wbuf *w, unsigned v) { vb_u16 b = (vb_u16)v; put(w, &b, 2); }
static void put_u32(wbuf *w, vb_u32 v) { put(w, &v, 4); }
static void put_str(wbuf *w, const char *s) { size_t n = s ? strlen(s) : 0; put_u32(w, (vb_u32)n); if (n) put(w, s, n); }
static void get(rbuf *r, void *d, size_t n)
{
    if (r->bad || r->pos + n > r->n) { r->bad = 1; memset(d, 0, n); r->pos = r->n; return; }
    memcpy(d, r->p + r->pos, n); r->pos += n;
}
static unsigned get_u8(rbuf *r) { unsigned char b; get(r, &b, 1); return b; }
static unsigned get_u16(rbuf *r) { vb_u16 b; get(r, &b, 2); return b; }
static vb_u32 get_u32(rbuf *r) { vb_u32 b; get(r, &b, 4); return b; }
static char *get_str(rbuf *r)                   /* malloc'ed */
{
    vb_u32 n = get_u32(r);
    if (r->bad || r->pos + n > r->n) { r->bad = 1; return strdup(""); }
    char *s = (char *)malloc((size_t)n + 1);
    if (!s) { r->bad = 1; return strdup(""); }
    memcpy(s, r->p + r->pos, n); s[n] = 0; r->pos += n;
    return s;
}
static void lower(char *s) { for (; *s; s++) *s = (char)tolower((unsigned char)*s); }

/* ---------------------------------------------------------------- the host */
static int ch_state;                            /* 0 not started, 1 running, -1 not there / gone */
static int ch_wr = -1, ch_rd = -1;              /* its stdin, its stdout */
static pid_t ch_pid;
const vb_class *(*vb_com_class_hook)(const char *clsid);   /* the forms runtime: ShellImageDataFactory ... */
void (*vb_comhost_started_hook)(int fd);        /* the forms runtime: watch the pipe (events while it waits) */
int vb_comhost_fd(void) { return ch_state > 0 ? ch_rd : -1; }

static void exe_dir(char *out, size_t n)
{
    char p[PATH_MAX]; ssize_t k = readlink("/proc/self/exe", p, sizeof p - 1);
    out[0] = 0;
    if (k <= 0) return;
    p[k] = 0;
    char *s = strrchr(p, '/');
    if (s) *s = 0;
    snprintf(out, n, "%s", p);
}
/* a value of a file of settings: ~ is the home, a relative path (with a "/" in it, or "." first) is relative to base */
static void set_path(char *dst, size_t n, const char *v, const char *base)
{
    if (v[0] == '~' && (v[1] == '/' || !v[1])) snprintf(dst, n, "%s%s", getenv("HOME") ? getenv("HOME") : "", v + 1);
    else if (v[0] != '/' && base && (strchr(v, '/') || v[0] == '.')) snprintf(dst, n, "%s/%s", base, v);
    else snprintf(dst, n, "%s", v);
}
static void conf_read(const char *path, const char *base, char *wine, char *prefix, char *host, size_t n)
{
    FILE *f = fopen(path, "r");
    if (!f) return;
    TRACE("settings of %s\n", path);
    char line[PATH_MAX + 64];
    while (fgets(line, sizeof line, f)) {
        char *s = line, *e;
        while (*s == ' ' || *s == '\t') s++;
        if (*s == '#' || *s == ';' || *s == '[') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = 0;
        for (e = eq; e > s && (e[-1] == ' ' || e[-1] == '\t'); e--) e[-1] = 0;
        char *v = eq + 1;
        while (*v == ' ' || *v == '\t') v++;
        for (e = v + strlen(v); e > v && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t'); e--) e[-1] = 0;
        if (*v == '"' && e > v + 1 && e[-1] == '"') { v++; e[-1] = 0; }
        if (!*v) continue;
        lower(s);
        if (!strcmp(s, "wine") && !*wine) set_path(wine, n, v, base);
        else if (!strcmp(s, "prefix") && !*prefix) set_path(prefix, n, v, base);
        else if (!strcmp(s, "host") && !*host) set_path(host, n, v, base);
    }
    fclose(f);
}

static void ch_stop(void);
static void say_once(const char *what)
{
    static int said;
    if (said++) return;
    fprintf(stderr, "LinBASIC: COM objects need Wine on Linux: %s\n", what);
}

static int ch_start(void)
{
    if (ch_state) return ch_state > 0;
    ch_state = -1;
    trace = getenv("VBRT_TRACE") != 0;
    char dir[PATH_MAX], wine[PATH_MAX] = "", prefix[PATH_MAX + 64] = "", host[PATH_MAX + 64] = "", p[PATH_MAX + 64];
    exe_dir(dir, sizeof dir);
    char self[PATH_MAX]; ssize_t k = readlink("/proc/self/exe", self, sizeof self - 1);
    if (k > 0) { self[k] = 0; snprintf(p, sizeof p, "%s.wine", self); conf_read(p, dir, wine, prefix, host, PATH_MAX); }
    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && *xdg) snprintf(p, sizeof p, "%s/linbasic-studio/comhost.conf", xdg);
    else snprintf(p, sizeof p, "%s/.config/linbasic-studio/comhost.conf", getenv("HOME") ? getenv("HOME") : "");
    conf_read(p, 0, wine, prefix, host, PATH_MAX);
    if (!*wine && getenv("LBVC_WINE")) snprintf(wine, sizeof wine, "%s", getenv("LBVC_WINE"));
    if (!*wine) snprintf(wine, sizeof wine, "wine");
    if (!*prefix && getenv("WINEPREFIX") && *getenv("WINEPREFIX")) snprintf(prefix, sizeof prefix, "%s", getenv("WINEPREFIX"));
    if (*prefix && prefix[0] != '/') {          /* Wine wants it absolute */
        char cwd[PATH_MAX];
        if (getcwd(cwd, sizeof cwd)) { snprintf(p, sizeof p, "%.2000s/%.2000s", cwd, prefix); snprintf(prefix, sizeof prefix, "%s", p); }
    }
    if (getenv("LBVC_COMHOST")) snprintf(host, sizeof host, "%s", getenv("LBVC_COMHOST"));
    else {
        snprintf(p, sizeof p, "%s/lbcomhost.exe", dir);
        if (!access(p, R_OK)) snprintf(host, sizeof host, "%s", p);
    }
    if (!*host || access(host, R_OK)) { say_once("lbcomhost.exe is not next to the program"); return 0; }
    TRACE("wine %s, prefix %s, host %s\n", wine, *prefix ? prefix : "(Wine's default)", host);
    int in[2], out[2];
    if (pipe(in)) return 0;
    if (pipe(out)) { close(in[0]); close(in[1]); return 0; }
    struct sigaction sa;
    if (!sigaction(SIGPIPE, 0, &sa) && sa.sa_handler == SIG_DFL) signal(SIGPIPE, SIG_IGN);   /* a host gone: EPIPE */
    pid_t pid = fork();
    if (pid < 0) { close(in[0]); close(in[1]); close(out[0]); close(out[1]); return 0; }
    if (!pid) {
        dup2(in[0], 0); dup2(out[1], 1);
        close(in[0]); close(in[1]); close(out[0]); close(out[1]);
        if (*prefix) setenv("WINEPREFIX", prefix, 1);
        if (!getenv("WINEDEBUG") && !trace) setenv("WINEDEBUG", "-all", 1);
        execlp(wine, wine, host, (char *)0);
        _exit(127);
    }
    close(in[0]); close(out[1]);
    fcntl(in[1], F_SETFD, FD_CLOEXEC); fcntl(out[0], F_SETFD, FD_CLOEXEC);
    ch_wr = in[1]; ch_rd = out[0]; ch_pid = pid;
    ch_state = 1;
    atexit(ch_stop);
    if (vb_comhost_started_hook) vb_comhost_started_hook(ch_rd);
    return 1;
}

static void ch_dead(void)
{
    if (ch_state <= 0) return;
    ch_state = -1;
    say_once("the host ended (is Wine installed? see the settings of Tools > Options)");
    close(ch_wr); close(ch_rd); ch_wr = ch_rd = -1;
    if (ch_pid > 0) waitpid(ch_pid, 0, WNOHANG);
}

static int ch_send(unsigned type, const wbuf *w)
{
    if (ch_state <= 0) return 0;
    unsigned char head[5];
    vb_u32 len = (vb_u32)(w ? w->n : 0) + 1;
    memcpy(head, &len, 4); head[4] = (unsigned char)type;
    const unsigned char *parts[2] = { head, w ? w->p : 0 };
    size_t sizes[2] = { 5, w ? w->n : 0 };
    for (int i = 0; i < 2; i++)
        for (size_t done = 0; done < sizes[i]; ) {
            ssize_t k = write(ch_wr, parts[i] + done, sizes[i] - done);
            if (k < 0 && errno == EINTR) continue;
            if (k <= 0) { ch_dead(); return 0; }
            done += (size_t)k;
        }
    return 1;
}
static int read_all(void *d, size_t n)
{
    for (size_t got = 0; got < n; ) {
        ssize_t k = read(ch_rd, (char *)d + got, n - got);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) return 0;
        got += (size_t)k;
    }
    return 1;
}
static int ch_recv(unsigned *type, unsigned char **p, size_t *n)   /* *p malloc'ed */
{
    vb_u32 len; unsigned char t;
    if (ch_state <= 0 || !read_all(&len, 4) || len < 1 || !read_all(&t, 1)) { ch_dead(); return 0; }
    *n = len - 1;
    *p = (unsigned char *)malloc(*n ? *n : 1);
    if (!*p || (*n && !read_all(*p, *n))) { free(*p); *p = 0; ch_dead(); return 0; }
    *type = t;
    return 1;
}

static void ch_stop(void)
{
    if (ch_state <= 0) return;
    ch_send(CH_BYE, 0);                         /* the host lets its objects go (a server of its own ends) and ends */
    close(ch_wr); close(ch_rd); ch_wr = ch_rd = -1;
    ch_state = -1;
}

/* ---------------------------------------------------------------- the RCW: an object of the host in the program */
typedef struct chobj {
    vbobjh h;
    vb_u32 id, recv;                            /* its id, how many times it came (RELEASE gives them back) */
    vbvar *each; vb_i32 neach;                  /* For Each: the items, taken when the loop starts */
    int advised;
} chobj;
static vbvar ch_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vb_i32 ch_each_count(vbobj o);
static vbvar ch_each_item(vbobj o, vb_i32 i);
static void ch_clear(vbobj o);
static const vb_class ch_class0 = { "Object", sizeof(chobj), 0, 0, ch_clear, 0, 0, 0, ch_each_count, ch_each_item, 0, ch_member };

vb_bool vb_is_com(vbobj o) { o = vb_oid(o); return o && o->cls->fallback == ch_member ? -1 : 0; }

static const vb_class *class_named(const char *name)   /* one class for each TypeName (as com.c) */
{
    static struct { char *name; vb_class *cls; } *tab; static int n;
    if (!name || !*name) return &ch_class0;
    for (int i = 0; i < n; i++) if (!strcmp(tab[i].name, name)) return tab[i].cls;
    void *nt = realloc(tab, sizeof *tab * (size_t)(n + 1));
    vb_class *c = (vb_class *)malloc(sizeof *c);
    char *nm = strdup(name);
    if (!nt || !c || !nm) { free(c); free(nm); if (nt) tab = nt; return &ch_class0; }
    tab = nt;
    *c = ch_class0; c->name = nm;
    tab[n].name = nm; tab[n].cls = c; n++;
    return c;
}

static chobj **rcws; static int nrcws;          /* the objects of the host (no references: identity, Is) */
static void rcw_add(chobj *c)
{
    void *nt = realloc(rcws, sizeof *rcws * (size_t)(nrcws + 1));
    if (nt) { rcws = nt; rcws[nrcws++] = c; }
}
static chobj *rcw_find(vb_u32 id)
{
    for (int i = 0; i < nrcws; i++) if (rcws[i]->id == id) return rcws[i];
    return 0;
}

static void each_free(chobj *c)
{
    for (vb_i32 i = 0; i < c->neach; i++) vb_vfree(&c->each[i]);
    free(c->each); c->each = 0; c->neach = 0;
}
static void ch_clear(vbobj o)
{
    chobj *c = (chobj *)o;
    each_free(c);
    for (int i = 0; i < nrcws; i++) if (rcws[i] == c) { rcws[i] = rcws[--nrcws]; break; }
    if (c->id && ch_state > 0) {                /* (its events go with it, in the host) */
        wbuf w = { 0 }; put_u32(&w, c->id); put_u32(&w, c->recv);
        ch_send(CH_RELEASE, &w); free(w.p);
    }
    c->id = 0; c->recv = 0;
}

/* the objects of the program given to the host: an id each, how many times it was sent (FREE gives them back) */
static struct pobj { vbobj o; vb_u32 id, sent; } *pobjs; static int npobjs; static vb_u32 pnext;
static vb_u32 pobj_send(vbobj o)
{
    for (int i = 0; i < npobjs; i++) if (pobjs[i].o == o) { pobjs[i].sent++; return pobjs[i].id; }
    void *nt = realloc(pobjs, sizeof *pobjs * (size_t)(npobjs + 1));
    if (!nt) return 0;
    pobjs = nt;
    vb_oaddref(o);
    pobjs[npobjs].o = o; pobjs[npobjs].id = ++pnext; pobjs[npobjs].sent = 1;
    return pobjs[npobjs++].id;
}
static vbobj pobj_of(vb_u32 id)
{
    for (int i = 0; i < npobjs; i++) if (pobjs[i].id == id) return pobjs[i].o;
    return 0;
}
static void pobj_free(vb_u32 id, vb_u32 n)
{
    for (int i = 0; i < npobjs; i++)
        if (pobjs[i].id == id) {
            pobjs[i].sent = pobjs[i].sent > n ? pobjs[i].sent - n : 0;
            if (pobjs[i].sent) return;
            vbobj o = pobjs[i].o;
            pobjs[i] = pobjs[--npobjs];
            vb_orelease(o);                     /* may run Class_Terminate */
            return;
        }
}

/* ---------------------------------------------------------------- values of the program <-> the wire */
static int vt_esz(int t)
{
    switch (t) {
    case VT_I2: case VT_BOOL: return 2;
    case VT_I4: case VT_R4: case VT_ERROR: return 4;
    case VT_R8: case VT_CY: case VT_DATE: case VT_I8: return 8;
    case VT_UI1: return 1;
    }
    return 0;
}

static int put_var(wbuf *w, vbvar v);
static int put_plain(wbuf *w, int vt, const void *p)   /* an element of an array of numbers */
{
    vbvar e = vb_v_empty();
    e.vt = (vb_u16)vt;
    memcpy(&e.u, p, (size_t)vt_esz(vt));
    return put_var(w, e);
}
static int put_var(wbuf *w, vbvar v)            /* 0: a type COM cannot have (error raised) */
{
    if (v.vt & VT_ARRAY) {
        int et = v.vt & ~VT_ARRAY;
        vbarr *a = v.u.a;
        if (!vt_esz(et) && et != VT_BSTR && et != VT_VARIANT && et != VT_DISPATCH) { vb_raise(458); return 0; }
        put_u16(w, (unsigned)v.vt);
        int nd = a ? a->nd : 0;
        put_u8(w, (unsigned)(nd ? nd : 1));
        if (!nd) { put_u32(w, 0); put_u32(w, 0); return 1; }
        for (int k = 0; k < nd; k++) { put_u32(w, (vb_u32)a->lb[k]); put_u32(w, (vb_u32)(a->ub[k] - a->lb[k] + 1)); }
        for (vb_i32 i = 0; i < a->n; i++) {
            void *e = vb_aelem_lin(a, i);
            int ok = et == VT_VARIANT ? put_var(w, *(vbvar *)e) : et == VT_BSTR ? put_var(w, vb_v_s(*(vbs *)e))
                   : et == VT_DISPATCH ? put_var(w, vb_v_obj(*(vbobj *)e)) : put_plain(w, et, e);
            if (!ok) return 0;
        }
        return 1;
    }
    switch (v.vt) {
    case VT_EMPTY: case VT_NULL: put_u16(w, v.vt); return 1;
    case VT_I2: case VT_BOOL: { put_u16(w, v.vt); vb_i16 x = v.vt == VT_BOOL ? (v.u.i ? -1 : 0) : v.u.i; put(w, &x, 2); return 1; }
    case VT_I4: case VT_ERROR: put_u16(w, v.vt); put(w, &v.u.l, 4); return 1;
    case VT_R4: put_u16(w, v.vt); put(w, &v.u.f, 4); return 1;
    case VT_R8: case VT_DATE: put_u16(w, v.vt); put(w, &v.u.d, 8); return 1;
    case VT_CY: case VT_I8: put_u16(w, v.vt); put(w, &v.u.cy, 8); return 1;
    case VT_UI1: put_u16(w, v.vt); put_u8(w, v.u.b); return 1;
    case VT_DECIMAL: {                          /* as DECIMAL: wReserved, scale, sign, Hi32, Lo64 */
        unsigned char d[16]; memset(d, 0, sizeof d);
        d[2] = (unsigned char)(v.pad & 0xFF); d[3] = (v.pad & 0x8000) ? 0x80 : 0;
        memcpy(d + 4, &v.u.dec.hi, 4); memcpy(d + 8, &v.u.dec.lo, 4); memcpy(d + 12, &v.u.dec.mid, 4);
        put_u16(w, VT_DECIMAL); put(w, d, 16);
        return 1;
    }
    case VT_BSTR: {
        vb_u32 bytes = (vb_u32)(2 * v.u.s.len) + ((v.u.s.flags & VBS_ODD) ? 1 : 0);
        put_u16(w, VT_BSTR); put_u32(w, bytes); if (bytes) put(w, v.u.s.p, bytes);
        return 1;
    }
    case VT_DISPATCH: {
        vbobj o = vb_oid(v.u.o);
        put_u16(w, VT_DISPATCH);
        if (!o) { put_u8(w, 2); put_u32(w, 0); return 1; }
        if (vb_is_com(o)) { put_u8(w, 0); put_u32(w, ((chobj *)o)->id); put_str(w, ""); return 1; }
        put_u8(w, 1); put_u32(w, pobj_send(o));
        const vb_comvt *const *cvs = o->cls->comvts;   /* the interfaces of type libraries it Implements */
        int n = 0;
        while (cvs && cvs[n] && n < 254) n++;
        put_u8(w, (unsigned)n + 1);
        for (int i = 0; i < n; i++) put_str(w, cvs[i]->iid);
        {   /* then "#" and its class (the name its type information gives a COM client: lbcomhost.c, ccwti.inc) */
            vbobj m = o->main ? o->main : o;
            char cn[260]; snprintf(cn, sizeof cn, "#%s", m->cls && m->cls->name ? m->cls->name : "Object");
            put_str(w, cn);
        }
        return 1;
    }
    }
    vb_raise(458);                              /* Variable uses an Automation type not supported (a Type) */
    return 0;
}

static vbvar get_var(rbuf *r);
/* an object of the host as an object of the program (a temporary reference) */
static vbvar get_obj(rbuf *r)
{
    unsigned owner = get_u8(r); vb_u32 id = get_u32(r);
    if (owner == 1) { vbobj o = pobj_of(id); return vb_v_obj(o ? vb_otmp((vb_oaddref(o), o)) : 0); }
    if (owner != 0) return vb_v_obj(0);
    char *tn = get_str(r);
    chobj *c = rcw_find(id);
    vbobj o;
    if (c) { c->recv++; o = vb_otmp((vb_oaddref((vbobj)c), (vbobj)c)); }
    else {
        o = vb_onew(class_named(tn));
        if (o) { c = (chobj *)o; c->id = id; c->recv = 1; rcw_add(c); }
    }
    free(tn);
    return vb_v_obj(o);
}
static vbvar get_arr(rbuf *r, int et)
{
    unsigned nd = get_u8(r);
    if (r->bad || nd < 1 || nd > 8) { r->bad = 1; return vb_v_empty(); }
    vb_i32 lb[8], ub[8];
    for (unsigned k = 0; k < nd; k++) { lb[k] = (vb_i32)get_u32(r); ub[k] = lb[k] + (vb_i32)get_u32(r) - 1; }
    if (et == VT_DECIMAL || et == VT_EMPTY) et = VT_VARIANT;
    vb_i32 kind = et == VT_VARIANT ? VBA_VAR : et == VT_BSTR ? VBA_STR : et == VT_DISPATCH ? VBA_OBJ : VBA_PLAIN;
    vb_i32 esz = et == VT_VARIANT ? (vb_i32)sizeof(vbvar) : et == VT_BSTR ? (vb_i32)sizeof(vbs) :
                 et == VT_DISPATCH ? (vb_i32)sizeof(vbobj) : vt_esz(et);
    if (!esz) { r->bad = 1; return vb_v_empty(); }
    vbarr a; memset(&a, 0, sizeof a);
    if (nd == 1 && ub[0] < lb[0]) {             /* no elements (Array(), a Byte() of "" - RotServer's EnumFolder of an
                                                   empty folder): LBound 0, UBound -1, as VB6 has it (vb_adim: 9) */
        vb_aempty(&a, esz, kind);
        vbvar v = vb_v_arr(&a, et);
        vb_afree(&a);
        return v;
    }
    switch (nd) {                               /* (vb_adim takes the bounds as arguments) */
    case 1: vb_adim(&a, esz, kind, 0, 1, lb[0], ub[0]); break;
    case 2: vb_adim(&a, esz, kind, 0, 2, lb[0], ub[0], lb[1], ub[1]); break;
    case 3: vb_adim(&a, esz, kind, 0, 3, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2]); break;
    case 4: vb_adim(&a, esz, kind, 0, 4, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2], lb[3], ub[3]); break;
    default: vb_raise(458); r->bad = 1; return vb_v_empty();
    }
    if (vb_errpend) { r->bad = 1; return vb_v_empty(); }
    for (vb_i32 i = 0; i < a.n && !r->bad; i++) {
        vbvar e = get_var(r);
        void *p = vb_aelem_lin(&a, i);
        if (et == VT_VARIANT) vb_vset((vbvar *)p, e);
        else if (et == VT_BSTR) { if (e.vt == VT_BSTR) vb_sset((vbs *)p, e.u.s); }
        else if (et == VT_DISPATCH) { if (e.vt == VT_DISPATCH) vb_oset((vbobj *)p, e.u.o); }
        else if (e.vt == et) memcpy(p, &e.u, (size_t)esz);
    }
    vbvar v = vb_v_arr(&a, et);
    vb_afree(&a);
    return v;
}
static vbvar get_var(rbuf *r)                   /* a temporary */
{
    unsigned t = get_u16(r);
    if (r->bad) return vb_v_empty();
    if (t & VT_ARRAY) return get_arr(r, (int)(t & ~VT_ARRAY));
    vbvar v = vb_v_empty();
    switch (t) {
    case VT_EMPTY: return v;
    case VT_NULL: return vb_v_null();
    case VT_I2: { vb_i16 x; get(r, &x, 2); return vb_v_i(x); }
    case VT_BOOL: { vb_i16 x; get(r, &x, 2); return vb_v_bool(x ? -1 : 0); }
    case VT_I4: { vb_i32 x; get(r, &x, 4); return vb_v_l(x); }
    case VT_ERROR: { vb_i32 x; get(r, &x, 4); v.vt = VT_ERROR; v.u.l = x; return v; }
    case VT_R4: { float x; get(r, &x, 4); return vb_v_f(x); }
    case VT_R8: { double x; get(r, &x, 8); return vb_v_d(x); }
    case VT_DATE: { double x; get(r, &x, 8); return vb_v_date(x); }
    case VT_CY: { vb_cy x; get(r, &x, 8); return vb_v_c(x); }
    case VT_I8: { vb_i64 x; get(r, &x, 8); return vb_v_ll(x); }
    case VT_UI1: return vb_v_byte((vb_u8)get_u8(r));
    case VT_DECIMAL: {
        unsigned char d[16]; get(r, d, 16);
        v.vt = VT_DECIMAL; v.pad = (vb_u16)(d[2] | ((d[3] & 0x80) ? 0x8000 : 0));
        memcpy(&v.u.dec.hi, d + 4, 4); memcpy(&v.u.dec.lo, d + 8, 4); memcpy(&v.u.dec.mid, d + 12, 4);
        return v;
    }
    case VT_BSTR: {
        vb_u32 bytes = get_u32(r);
        if (r->bad || r->pos + bytes > r->n) { r->bad = 1; return v; }
        vbs s = vb_stmp((vb_i32)(bytes / 2));
        if (bytes / 2) memcpy(s.p, r->p + r->pos, bytes & ~1u);
        if (bytes & 1) { s.p[bytes / 2] = r->p[r->pos + bytes - 1]; s.flags |= VBS_ODD; }
        r->pos += bytes;
        return vb_v_s(s);
    }
    case VT_DISPATCH: return get_obj(r);
    }
    r->bad = 1;
    return v;
}
static int unchanged(rbuf *r)                   /* an argument of RET that did not change */
{
    if (r->pos + 2 <= r->n && r->p[r->pos] == 0xFF && r->p[r->pos + 1] == 0xFF) { r->pos += 2; return 1; }
    return 0;
}

/* did the procedure change a ByRef argument? (then, and only then, its value goes back: VB6; as com.c) */
static int val_changed(vbvar a, vbvar b)
{
    if (a.vt != b.vt) return 1;
    if (a.vt == VT_BSTR) return a.u.s.len != b.u.s.len || (a.u.s.len && memcmp(a.u.s.p, b.u.s.p, 2 * (size_t)a.u.s.len));
    if (a.vt == VT_DISPATCH) return vb_oid(a.u.o) != vb_oid(b.u.o);
    if (a.vt & VT_ARRAY) return 1;
    if (a.vt == VT_DECIMAL) return a.pad != b.pad || memcmp(&a.u.dec, &b.u.dec, sizeof a.u.dec);
    switch (a.vt) {
    case VT_I2: case VT_BOOL: return a.u.i != b.u.i;
    case VT_UI1: return a.u.b != b.u.b;
    case VT_I4: case VT_ERROR: return a.u.l != b.u.l;
    case VT_R4: return memcmp(&a.u.f, &b.u.f, sizeof a.u.f) != 0;
    case VT_R8: case VT_DATE: return memcmp(&a.u.d, &b.u.d, sizeof a.u.d) != 0;
    case VT_CY: case VT_I8: return a.u.cy != b.u.cy;
    }
    return 0;
}

/* ---------------------------------------------------------------- errors (as raise_com of com.c) */
static vb_i32 number_of_hr(vb_u32 hr) { return vb_com_err_of_hr((vb_i32)hr); }   /* (VB6's table: comerr.inc) */
static int not_there(vb_u32 hr)                 /* class not registered, its DLL missing: 429 */
{
    return hr == 0x80040154u || hr == 0x800401F3u || hr == 0x80080005u || hr == 0x8007007Eu;
}
static void raise_parts(vb_u32 hr, vb_i32 vbnum, const char *src, const char *desc, const char *sys)
{
    vb_i32 m = vb_mark();
    vb_i32 num = vbnum > 0 ? vbnum : number_of_hr(hr);
    int has = (src && *src) || (desc && *desc);
    vbs s = vb_sfromutf8(src ? src : ""), d = vb_sfromutf8(desc ? desc : "");
    if (!has && vbnum <= 0 && num == (vb_i32)hr) {   /* an HRESULT VB has no number for */
        char *t = (char *)malloc(strlen(sys ? sys : "") + 32);
        if (t) { sprintf(t, "Automation error%s%s", sys && *sys ? "\n" : "", sys ? sys : ""); d = vb_sfromutf8(t); free(t); has = 1; }
    }
    if (has) vb_raise_full(num, s, d);
    else vb_raise(num);
    vb_release(m);
}
static void raise_gone(void) { vb_raise(462); }   /* RPC_S_SERVER_UNAVAILABLE, as VB6 (oracle c_errtxt) */
/* ERR of the host; create: CreateObject / New (429 for a class that is not there). The error of a late-bound call
   comes with VB6's decision after the fields (lbcomhost.c send_disp; comerr.inc): u8 kind + 1, i32 number, u8 flags
   (1 a source, 2 a description, 4 a help file), str help file, u32 help context */
static void raise_err(rbuf *r, int create)
{
    vb_u32 hr = get_u32(r); vb_i32 num = (vb_i32)get_u32(r);
    char *src = get_str(r), *desc = get_str(r), *sys = get_str(r);
    if (r->pos < r->n) {
        int kind = (int)get_u8(r) - 1;
        vb_i32 n = (vb_i32)get_u32(r);
        unsigned fl = get_u8(r);
        char *hf = get_str(r);
        vb_i32 ctx = (vb_i32)get_u32(r);
        vb_i32 m = vb_mark();
        vb_com_raise_disp(kind, n, vb_sfromutf8((fl & 1) && src ? src : ""), vb_sfromutf8((fl & 2) && desc ? desc : ""),
                          vb_sfromutf8(sys ? sys : ""), vb_sfromutf8((fl & 4) && hf ? hf : ""), (fl & 4) != 0, ctx);
        vb_release(m);
        free(hf);
    }
    else if (create && (num == -1 || (!num && not_there(hr)))) vb_raise(429);
    else raise_parts(hr, num < 0 ? 0 : num, src, desc, sys);
    free(src); free(desc); free(sys);
}

/* ---------------------------------------------------------------- the requests of the host */
static const vb_comev *ev_desc(vbobj o)          /* what the compiler knew of the events (the end of a table) */
{
    for (vb_sink *s = o->sinks; s; s = s->next) {
        const vb_member *m = (const vb_member *)(const void *)s->handlers;
        while (m && m->name) m++;
        if (m && m->kind == VBM_COMEV && m->fn) return (const vb_comev *)(const void *)m->fn;
    }
    return 0;
}

/* the arguments after a procedure of ours: those it changed (VT_UNCHANGED for the rest) */
static void put_back(wbuf *w, vb_i32 argc, vbvar *argv, vbvar *orig)
{
    put_u32(w, (vb_u32)argc);
    for (vb_i32 i = 0; i < argc; i++)
        if (!vb_errpend && val_changed(orig[i], argv[i]) && put_var(w, argv[i])) continue;
        else put_u16(w, VT_UNCHANGED);
}

static void serve(unsigned type, rbuf *r)
{
    if (type == CH_FREE) { vb_u32 id = get_u32(r), n = get_u32(r); pobj_free(id, n); return; }
    if (type != CH_EVENT && type != CH_CALL) return;
    vb_u32 id = get_u32(r);
    char *name = get_str(r);
    vb_i32 kind = VBM_METHOD, dispid = 0;
    char *iid = 0;
    if (type == CH_CALL) { kind = (vb_i32)get_u8(r); iid = get_str(r); } else dispid = (vb_i32)get_u32(r);
    vb_i32 argc = (vb_i32)get_u32(r);
    if (argc < 0 || argc > 4096) { r->bad = 1; argc = 0; }
    void *stash = type == CH_CALL ? vb_err_stash() : 0;   /* an error of the caller waits while our code runs */
    vb_i32 m = vb_mark();
    vbvar *argv = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    vbvar *orig = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    for (vb_i32 i = 0; i < argc && !r->bad; i++) { vbvar v = get_var(r); vb_vset(&argv[i], v); vb_vset(&orig[i], v); }
    lower(name);
    wbuf w = { 0 };
    if (type == CH_EVENT) {
        chobj *c = rcw_find(id);
        vbobj src = (vbobj)c;
        if (src && !*name) {                    /* no type information in the host: the names of the compiler */
            const vb_comev *d = ev_desc(src);
            for (vb_i32 i = 0; d && i < d->n; i++)
                if (d->ids[i] == dispid) { free(name); name = strdup(d->names[i]); break; }
        }
        TRACE("event %s of %u\n", name, id);
        if (src && *name && !r->bad) {
            vb_oaddref(src);
            vb_fire_named(src, name, argc, argv);
            vb_orelease(src);
        }
        put_u16(&w, VT_EMPTY);
        put_back(&w, argc, argv, orig);         /* (an error of a handler stays pending: VB6 reports it) */
        ch_send(CH_RET, &w);
    } else {
        vbobj o = pobj_of(id);
        vbvar res = vb_v_empty();
        const vb_comslot *sl = 0;
        if (o && iid && *iid) {                 /* through an interface it Implements: its procedure (vb_comvt_call) */
            const vb_comvt *const *cvs = o->cls->comvts;
            for (int i = 0; cvs && cvs[i] && !sl; i++)
                if (!strcasecmp(cvs[i]->iid, iid))
                    for (vb_i32 k = 0; k < cvs[i]->nslots && !sl; k++)
                        if (!strcmp(cvs[i]->slots[k].name, name) && (cvs[i]->slots[k].kind & (kind == VBM_GET ? VBM_GET | VBM_METHOD : kind)))
                            sl = &cvs[i]->slots[k];
            TRACE("call %s.%s: %s\n", iid, name, sl ? "its procedure" : "late");
        }
        if (!o) vb_raise(91);
        else if (!r->bad && !strcmp(name, "__lbeach_count")) {   /* (For Each of COM: lbcomhost.c penum) */
            vbobj io = vb_oid(o);
            res = vb_v_l(io && io->cls->each_count ? io->cls->each_count(io) : 0);
        } else if (!r->bad && !strcmp(name, "__lbeach_item") && argc == 1) {
            vbobj io = vb_oid(o);
            res = io && io->cls->each_item ? io->cls->each_item(io, vb_v2l(argv[0])) : vb_v_empty();
        }
        else if (!r->bad && sl) { vb_oaddref(o); res = sl->fn(o, argc, argv); vb_orelease(o); }
        else if (!r->bad) res = vb_late_o(o, name, kind, argc, argv);
        if (!vb_errpend) {
            put_var(&w, res);
            if (!vb_errpend) put_back(&w, argc, argv, orig);
        }
        if (vb_errpend) {                       /* our error: its number and texts (the host: DISP_E_EXCEPTION) */
            vb_i32 num; vbs s = { 0, 0, 0 }, d = { 0, 0, 0 };
            vb_err_pending_parts(&num, &s, &d);
            vb_err_clear_pending();
            w.n = 0;
            put_u32(&w, 0x80020009u); put_u32(&w, (vb_u32)num);
            put_str(&w, vb_stoutf8(s)); put_str(&w, vb_stoutf8(d)); put_str(&w, "");
            ch_send(CH_ERR, &w);
        } else ch_send(CH_RET, &w);
    }
    free(w.p);
    for (vb_i32 i = 0; i < argc; i++) { vb_vfree(&argv[i]); vb_vfree(&orig[i]); }
    free(argv); free(orig); free(name); free(iid);
    vb_release(m);
    if (stash) vb_err_unstash(stash);
}

/* send a request and wait for its answer, serving the host's requests meanwhile. 1: RET (*buf: its payload, the
   caller frees it); 0: ERR raised (create: as CreateObject), or the host gone */
static int ch_call(unsigned type, const wbuf *req, unsigned char **buf, size_t *n, int create)
{
    *buf = 0; *n = 0;
    if (!ch_send(type, req)) { raise_gone(); return 0; }
    for (;;) {
        unsigned t; unsigned char *p; size_t len;
        if (!ch_recv(&t, &p, &len)) { raise_gone(); return 0; }
        if (t == CH_RET) { *buf = p; *n = len; return 1; }
        rbuf r = { p, len, 0, 0 };
        if (t == CH_ERR) { raise_err(&r, create); free(p); return 0; }
        serve(t, &r);
        free(p);
    }
}

/* the same, for a request whose error the caller returns (a HRESULT of an API, not an error of VB): 1 RET, 0 ERR or gone */
static int ch_call_hr(unsigned type, const wbuf *req, unsigned char **buf, size_t *n, vb_u32 *hr)
{
    *buf = 0; *n = 0; *hr = 0x800706BAu;        /* RPC_S_SERVER_UNAVAILABLE */
    if (!ch_send(type, req)) return 0;
    for (;;) {
        unsigned t; unsigned char *p; size_t len;
        if (!ch_recv(&t, &p, &len)) return 0;
        if (t == CH_RET) { *buf = p; *n = len; *hr = 0; return 1; }
        rbuf r = { p, len, 0, 0 };
        if (t == CH_ERR) { *hr = get_u32(&r); free(p); return 0; }
        serve(t, &r);
        free(p);
    }
}

/* RegisterActiveObject / RevokeActiveObject / GetActiveObject of oleaut32 (dll.c; wqweto's RotServer): the running
   object table of Wine through the host, which other programs of the same prefix share - the calls of their
   objects come back here (CALL). -1: no host (dll.c then keeps a table of the program's own) */
vb_i32 vb_comhost_regactive(vbobj o, const char *clsid, vb_i32 flags, vb_i32 *cookie)
{
    if (!o || !ch_start()) return -1;
    wbuf w = { 0 };
    vb_i32 m = vb_mark();
    put_var(&w, vb_v_obj(o)); put_str(&w, clsid); put_u32(&w, (vb_u32)flags);
    vb_release(m);
    unsigned char *p; size_t n; vb_u32 hr;
    int ok = ch_call_hr(CH_REGACTIVE, &w, &p, &n, &hr);
    free(w.p);
    if (!ok) return (vb_i32)hr;
    rbuf r = { p, n, 0, 0 };
    if (get_u16(&r) == VT_I4) *cookie = (vb_i32)get_u32(&r);
    free(p);
    return 0;
}
vb_i32 vb_comhost_revoke(vb_i32 cookie)
{
    if (ch_state <= 0) return -1;
    wbuf w = { 0 }; put_u32(&w, (vb_u32)cookie);
    unsigned char *p; size_t n; vb_u32 hr;
    int ok = ch_call_hr(CH_REVOKE, &w, &p, &n, &hr);
    free(w.p); free(p);
    return ok ? 0 : (vb_i32)hr;
}
vb_i32 vb_comhost_getactive(const char *clsid, vbobj *out)
{
    *out = 0;
    if (!ch_start()) return -1;
    wbuf w = { 0 };
    put_str(&w, ""); put_u8(&w, 0); put_str(&w, clsid); put_u8(&w, 1);
    unsigned char *p; size_t n; vb_u32 hr;
    int ok = ch_call_hr(CH_GETOBJ, &w, &p, &n, &hr);
    free(w.p);
    if (!ok) return (vb_i32)hr;
    rbuf r = { p, n, 0, 0 };
    vb_i32 m = vb_mark();
    vbvar v = get_var(&r);
    vbobj o = v.vt == VT_DISPATCH ? v.u.o : 0;
    if (o) vb_oaddref(o);
    vb_release(m);
    free(p);
    *out = o;
    return o ? 0 : (vb_i32)0x800401E3u;         /* MK_E_UNAVAILABLE */
}

/* the host's requests that came while the program did something else (DoEvents, the event loop of the forms) */
void vb_comhost_poll(void)
{
    while (ch_state > 0) {
        struct pollfd pf = { ch_rd, POLLIN, 0 };
        if (poll(&pf, 1, 0) <= 0 || !(pf.revents & (POLLIN | POLLHUP | POLLERR))) return;
        unsigned t; unsigned char *p; size_t len;
        if (!ch_recv(&t, &p, &len)) return;
        rbuf r = { p, len, 0, 0 };
        serve(t, &r);                           /* (RET / ERR here: an answer nobody waits for) */
        free(p);
    }
}

/* ---------------------------------------------------------------- the members */
static int ch_cbn;                             /* the next call is one of CallByName (core.c): kind | 0x80 */
void vb_com_set_cbn(int on) { ch_cbn = on; }
static int ch_early;                            /* ... an early-bound one (vb_com_call; its errors as a call through
                                                   a vtable, IErrorInfo: lbcomhost.c send_hr): kind | 0x40 */
static vbvar ch_invoke(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn,
                       const char *const *names)
{
    chobj *c = (chobj *)o;
    int cbn = ch_cbn, early = ch_early;
    ch_cbn = ch_early = 0;
    if (!c->id || ch_state <= 0) { raise_gone(); return vb_v_empty(); }
    wbuf w = { 0 };
    put_u32(&w, c->id); put_str(&w, name); put_u8(&w, (unsigned)kind | (cbn ? 0x80u : 0) | (early ? 0x40u : 0));
    put_u32(&w, (vb_u32)argc);
    for (vb_i32 i = 0; i < argc; i++) if (!put_var(&w, argv[i])) { free(w.p); return vb_v_empty(); }
    if (nn > 0) { put_u32(&w, (vb_u32)nn); for (vb_i32 i = 0; i < nn; i++) put_str(&w, names[i]); }   /* named: the last nn */
    unsigned char *p; size_t n;
    int ok = ch_call(CH_INVOKE, &w, &p, &n, 0);
    free(w.p);
    if (!ok) return vb_v_empty();
    rbuf r = { p, n, 0, 0 };
    vbvar res = get_var(&r);
    vb_u32 k = get_u32(&r);
    /* ByRef: a value the server changed goes back into the argument (the caller copies it into the variable it came
       from); an argument left as it was is not touched (it may be a temporary of the caller) */
    for (vb_u32 i = 0; i < k && !r.bad && !vb_errpend; i++) {
        if (unchanged(&r)) continue;
        vbvar v = get_var(&r);
        if ((vb_i32)i < argc) vb_vset(&argv[i], v);
    }
    free(p);
    return res;
}
static vbvar ch_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    return ch_invoke(o, name, kind, argc, argv, 0, 0);
}
vbvar vb_com_named(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn, const char *const *names)
{
    o = vb_oid(o);
    if (!o || !vb_is_com(o)) { vb_raise(o ? 446 : 91); return vb_v_empty(); }
    if (kind == VBM_LET || kind == VBM_SET || nn > argc || nn < 1) { vb_raise(446); return vb_v_empty(); }
    return ch_invoke(o, name, kind, argc, argv, nn, names);
}

static vb_i32 ch_each_count(vbobj o)
{
    chobj *c = (chobj *)o;
    each_free(c);
    if (!c->id || ch_state <= 0) { raise_gone(); return 0; }
    wbuf w = { 0 }; put_u32(&w, c->id);
    unsigned char *p; size_t n;
    int ok = ch_call(CH_ENUM, &w, &p, &n, 0);
    free(w.p);
    if (!ok) return 0;
    rbuf r = { p, n, 0, 0 };
    vb_i32 m = vb_mark();
    get_var(&r);
    vb_u32 k = get_u32(&r);
    if (k > 0 && k < 0x1000000u) c->each = (vbvar *)calloc(k, sizeof(vbvar));
    for (vb_u32 i = 0; c->each && i < k && !r.bad; i++) { vb_vset(&c->each[i], get_var(&r)); c->neach++; }
    vb_release(m);
    free(p);
    return c->neach;
}
static vbvar ch_each_item(vbobj o, vb_i32 i)
{
    chobj *c = (chobj *)o;
    if (i < 0 || i >= c->neach) { vb_raise(9); return vb_v_empty(); }
    return vb_vtmp(c->each[i]);
}

/* WithEvents: connect when the object has listeners, disconnect when it has none */
void vb_com_wev(vbobj o)
{
    o = vb_oid(o);
    if (!vb_is_com(o) || ch_state <= 0) return;
    chobj *c = (chobj *)o;
    if (!c->id || (!o->sinks) == !c->advised) return;
    wbuf w = { 0 }; put_u32(&w, c->id);
    if (o->sinks) { const vb_comev *d = ev_desc(o); put_str(&w, d ? d->iid : ""); }
    unsigned char *p; size_t n;
    if (ch_call(o->sinks ? CH_ADVISE : CH_UNADVISE, &w, &p, &n, 0)) c->advised = o->sinks != 0;
    free(p); free(w.p);
}

/* early binding: an object of the program (Implements) through its own members; an object of the host through
   IDispatch (the host has no vtables of the program) */
vbvar (*vb_vtcall_hook)(vbobj o, const vb_comcall *d, vb_i32 kind, vb_i32 argc, vbvar *argv, int *done);
vbvar vb_com_call(vbobj o, const vb_comcall *d, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return vb_v_empty(); }
    if (!vb_is_com(o) && vb_vtcall_hook) {      /* an object of the runtime with that vtable (shellns.inc) */
        int done = 0;
        vbvar r = vb_vtcall_hook(o, d, kind, argc, argv, &done);
        if (done) return r;
    }
    if (!vb_is_com(o)) {
        const vb_comvt *const *cvs = o->cls->comvts;
        for (int i = 0; cvs && cvs[i]; i++)
            if (!strcmp(cvs[i]->iid, d->iid))
                for (vb_i32 k = 0; k < cvs[i]->nslots; k++)
                    if (!strcmp(cvs[i]->slots[k].name, d->name) && (cvs[i]->slots[k].kind & (kind == VBM_GET ? VBM_GET | VBM_METHOD : kind)))
                        return cvs[i]->slots[k].fn(o, argc, argv);
        /* a UserControl / form through its OLE interfaces (IOleObject.GetClientSite of vbAccelerator's controls):
           no OLE container here - Nothing, 0 (S_OK) */
        extern int vb_ole_ctl_iid(vbobj o, const char *iid);
        extern vbvar vb_iunk_call(vbobj o, const char *iid, const char *name, int *done);
        { int done; vbvar r = vb_iunk_call(o, d->iid, d->name, &done); if (done) return r; }
        if (vb_ole_ctl_iid(o, d->iid)) return (d->ret | 0x20) == 'o' ? vb_v_obj(0) : vb_v_empty();
    }
    else ch_early = 1;
    vbvar r = vb_late_o(o, d->name, kind, argc, argv);
    ch_early = 0;
    return r;
}

/* TypeOf x Is Lib.IFace: the host asks the object (QueryInterface), as VB6; an object of the program: the interfaces
   of type libraries its class Implements */
int (*vb_typeof_hook)(vbobj o, const char *iid);
vb_bool vb_typeof_iid(vbobj o, const char *iid)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return 0; }         /* (VB6: TypeOf Nothing Is ... is error 91) */
    if (vb_typeof_hook) { int r = vb_typeof_hook(o, iid); if (r >= 0) return r ? -1 : 0; }   /* (Direct3D 11, Phase 58) */
    { extern int vb_xml_iid(vbobj o, const char *iid); if (vb_xml_iid(o, iid)) return -1; }   /* (xmlsax.c) */
    { extern int vb_tli_iid(vbobj o, const char *iid); if (vb_tli_iid(o, iid)) return -1; }   /* (tli.c) */
    { extern int vb_mts_iid(vbobj o, const char *iid); if (vb_mts_iid(o, iid)) return -1; }   /* (mts.c) */
    { extern int vb_msmq_iid(vbobj o, const char *iid); if (vb_msmq_iid(o, iid)) return -1; }   /* (msmq.c) */
    { extern int vb_coll_iid(vbobj o, const char *iid); if (vb_coll_iid(o, iid)) return -1; }   /* (dll.c: _Collection) */
    if (!vb_is_com(o)) {
        const vb_comvt *const *cvs = o->cls->comvts;
        for (int i = 0; cvs && cvs[i]; i++) if (!strcasecmp(cvs[i]->iid, iid)) return -1;
        return 0;
    }
    chobj *c = (chobj *)o;
    if (!c->id || ch_state <= 0) { raise_gone(); return 0; }
    wbuf w = { 0 }; put_u32(&w, c->id); put_str(&w, iid);
    unsigned char *p; size_t n;
    int ok = ch_call(CH_QI, &w, &p, &n, 0);
    free(w.p);
    if (!ok) return 0;
    rbuf r = { p, n, 0, 0 };
    vbvar v = get_var(&r);
    free(p);
    return v.vt == VT_BOOL && v.u.i ? -1 : 0;
}

/* the pixels of a StdPicture of an object in Wine (CH_PICBITS): Set UserControl.Picture = RC6's Srf.Picture */
int vb_com_picbits(vbobj o, vb_i32 *w, vb_i32 *h, vb_u32 **px)
{
    o = vb_oid(o);
    *px = 0; *w = *h = 0;
    if (!o || !vb_is_com(o)) return 0;
    chobj *c = (chobj *)o;
    if (!c->id || ch_state <= 0) return 0;
    wbuf wb = { 0 }; put_u32(&wb, c->id);
    unsigned char *p; size_t n;
    int ok = ch_call(CH_PICBITS, &wb, &p, &n, 0);
    free(wb.p);
    if (!ok) return 0;
    rbuf r = { p, n, 0, 0 };
    vb_i32 m = vb_mark();
    vbvar v = get_var(&r);
    free(p);
    int res = 0;
    if ((v.vt & VT_ARRAY) && v.u.a && v.u.a->n >= 2) {
        const vb_i32 *d = (const vb_i32 *)vb_aelem_lin(v.u.a, 0);
        vb_i32 pw = d[0], ph = d[1];
        if (pw > 0 && ph > 0 && (vb_i64)pw * ph + 2 <= v.u.a->n && (*px = (vb_u32 *)malloc((size_t)pw * ph * 4))) {
            memcpy(*px, d + 2, (size_t)pw * ph * 4);
            *w = pw; *h = ph; res = 1;
        }
    }
    vb_release(m);
    return res;
}

/* ---------------------------------------------------------------- CreateObject, New Lib.Class, GetObject */
/* the object of a RET into c (New: the object exists already) */
static void take_obj(chobj *c, const unsigned char *p, size_t n)
{
    rbuf r = { p, n, 0, 0 };
    if (get_u16(&r) != VT_DISPATCH || get_u8(&r) != 0) { vb_raise(429); return; }
    vb_u32 id = get_u32(&r);
    char *tn = get_str(&r);
    c->id = id; c->recv = 1;
    rcw_add(c);
    if (*tn) c->h.cls = class_named(tn);        /* TypeName: what the object says it is (VB6) */
    free(tn);
}

vbobj vb_com_create(const char *progid, vbvar server, int *found)
{
    *found = 0;
    if (!ch_start()) return 0;
    vb_i32 m = vb_mark();
    wbuf w = { 0 };
    put_str(&w, progid);
    put_str(&w, server.vt == VT_BSTR && server.u.s.len ? vb_stoutf8(server.u.s) : "");
    vb_release(m);
    unsigned char *p; size_t n;
    vb_i32 errs = vb_errpend;
    int ok = ch_call(CH_CREATE, &w, &p, &n, 1);
    free(w.p);
    if (!ok) {
        if (ch_state <= 0) { vb_err_clear_pending(); if (errs) vb_errpend = errs; return 0; }   /* no host: 429 (the caller) */
        *found = 1;
        return 0;
    }
    *found = 1;
    rbuf r = { p, n, 0, 0 };
    vbvar v = get_var(&r);
    free(p);
    return v.vt == VT_DISPATCH ? v.u.o : 0;
}

static void ch_init_new(vbobj o)
{
    if (!ch_start()) { vb_raise(429); return; }
    char id[80];
    snprintf(id, sizeof id, "%s", o->cls->progid);
    wbuf w = { 0 };
    put_str(&w, id); put_str(&w, "");
    unsigned char *p; size_t n;
    int ok = ch_call(CH_CREATE, &w, &p, &n, 1);
    free(w.p);
    if (!ok) return;
    take_obj((chobj *)o, p, n);
    free(p);
}

/* the class of New Lib.Class (one for each CLSID): its init makes the object; its name is the class's (TypeName) */
const vb_class *vb_com_class(const char *clsid, const char *name)
{
    static struct { char *clsid; vb_class *cls; } *tab; static int n;
    if (vb_com_class_hook && clsid) {           /* (one the runtime makes itself, no host) */
        const vb_class *own = vb_com_class_hook(clsid);
        if (own) return own;
    }
    for (int i = 0; i < n; i++) if (!strcmp(tab[i].clsid, clsid)) return tab[i].cls;
    void *nt = realloc(tab, sizeof *tab * (size_t)(n + 1));
    vb_class *c = (vb_class *)malloc(sizeof *c);
    char *id = strdup(clsid), *nm = strdup(name && *name ? name : "Object");
    if (!nt || !c || !id || !nm) { free(c); free(id); free(nm); if (nt) tab = nt; vb_raise(7); return &ch_class0; }
    tab = nt;
    *c = ch_class0; c->name = nm; c->progid = id; c->init = ch_init_new;
    tab[n].clsid = id; tab[n].cls = c; n++;
    return c;
}

vbobj vb_com_new(const char *clsid, const char *name) { return vb_onew(vb_com_class(clsid, name)); }

/* GetObject(path, class): as on Windows; a path of Linux is given to Wine as its own (Z:\...) */
vbobj vb_getobject(vbs path, vb_bool has_path, vbs cls, vb_bool has_cls)
{
    if (!has_cls && !(has_path && path.len)) { vb_raise(424); return 0; }
    if (has_cls && has_path && !path.len) return vb_createobject(cls, vb_v_missing());   /* GetObject("", c): new */
    if (!ch_start()) { vb_raise(has_cls ? 429 : 432); return 0; }
    vb_i32 m = vb_mark();
    wbuf w = { 0 };
    put_str(&w, has_path ? vb_stoutf8(path) : ""); put_u8(&w, has_path ? 1 : 0);
    put_str(&w, has_cls ? vb_stoutf8(cls) : ""); put_u8(&w, has_cls ? 1 : 0);
    vb_release(m);
    unsigned char *p; size_t n;
    int ok = ch_call(CH_GETOBJ, &w, &p, &n, 0);
    free(w.p);
    if (!ok) return 0;
    rbuf r = { p, n, 0, 0 };
    vbvar v = get_var(&r);
    free(p);
    return v.vt == VT_DISPATCH ? v.u.o : 0;
}

#endif
