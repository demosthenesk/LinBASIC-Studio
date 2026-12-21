/* webclass.c - IIS Applications (the WebClass designer of VB6) for LinBASIC Studio, Phase 57.
 *
 *  - the WebClass runtime (what VB6's mswcrun.dll does): the WebClass and WebItem objects of a designer class, a
 *    request (BeginRequest, Start, Respond / the events of the designer / UserEvent, NextItem, EndRequest,
 *    FatalErrorResponse with the Error object), the HTML templates (ProcessTag and the tags of TagPrefix, the WCU of
 *    the URLs), URLFor / URLData, the state of a WebClass (wcNoState, wcRetainInstance) - written again from VB6's
 *    behaviour on IIS (VB6 oracle VB-TESTS/DEV-57, tests/comp/c_wc57);
 *  - the objects of Active Server Pages for our own server: Request, Response, Session, Application, Server and the
 *    BrowserType component;
 *  - the server itself (Linux and Windows): HTTP/1.1 for development and production, and FastCGI behind Apache or
 *    nginx; it runs the .asp files VB6's Make writes (ProcessNoStateWebClass / ProcessRetainInstanceWebClass) and
 *    serves the other files of the application's folder.
 * Under IIS (Windows) the ASP objects are IIS's own, reached by COM; wcsrv.c gives the WebClass the IProcessWebClass
 * interface VB6's WebClassManager (the .asp) calls, and the same engine below runs.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define FD_SETSIZE 512                          /* (the master's select: the listening socket and its workers) */
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#define VB_WINDOWS_VT
#endif
#include "vbrt_int.h"
#include "vbos.h"
#include <ctype.h>
#include <time.h>
#include <errno.h>
#include <stdint.h>
#ifdef _WIN32
typedef SOCKET wsock;
#define WBAD INVALID_SOCKET
#define wclose closesocket
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <signal.h>
#include <strings.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/select.h>
typedef int wsock;
#define WBAD (-1)
#define wclose close
#endif

extern const vb_class vb_cls_dictionary;
const char *vb_argv0(void);
#ifdef _WIN32
#define SEP_STR "\\"
#else
#define SEP_STR "/"
#endif

/* ---------------------------------------------------------------- text buffers */
typedef struct { vb_wchar *p; int n, cap; } wbuf;
static void wb_grow(wbuf *b, int more)
{
    if (b->n + more + 1 <= b->cap) return;
    int c = b->cap ? b->cap : 256;
    while (c < b->n + more + 1) c *= 2;
    b->p = (vb_wchar *)realloc(b->p, sizeof(vb_wchar) * (size_t)c);
    b->cap = c;
}
static void wb_put(wbuf *b, const vb_wchar *s, int n) { if (n <= 0) return; wb_grow(b, n); memcpy(b->p + b->n, s, sizeof(vb_wchar) * (size_t)n); b->n += n; }
static void wb_putc(wbuf *b, vb_wchar c) { wb_grow(b, 1); b->p[b->n++] = c; }
static void wb_puta(wbuf *b, const char *s) { while (*s) wb_putc(b, (vb_wchar)(unsigned char)*s++); }
static void wb_free(wbuf *b) { free(b->p); b->p = 0; b->n = b->cap = 0; }
static vbs wb_vbs(const wbuf *b) { vbs r = vb_stmp(b->n); if (b->n) memcpy(r.p, b->p, sizeof(vb_wchar) * (size_t)b->n); return r; }

typedef struct { char *p; size_t n, cap; } bbuf;
static void bb_put(bbuf *b, const void *s, size_t n)
{
    if (!n) return;
    if (b->n + n + 1 > b->cap) {
        size_t c = b->cap ? b->cap : 1024;
        while (c < b->n + n + 1) c *= 2;
        b->p = (char *)realloc(b->p, c);
        b->cap = c;
    }
    memcpy(b->p + b->n, s, n); b->n += n; b->p[b->n] = 0;
}
static void bb_puts(bbuf *b, const char *s) { bb_put(b, s, strlen(s)); }
static void bb_printf(bbuf *b, const char *fmt, ...)
{
    char tmp[2048]; va_list ap; va_start(ap, fmt);
    int n = vsnprintf(tmp, sizeof tmp, fmt, ap); va_end(ap);
    if (n > 0) bb_put(b, tmp, (size_t)(n < (int)sizeof tmp ? n : (int)sizeof tmp - 1));
}
static void bb_free(bbuf *b) { free(b->p); b->p = 0; b->n = b->cap = 0; }

/* owned UTF-16 strings */
typedef struct { vb_wchar *p; int n; } wstr;
static wstr ws_make(const vb_wchar *p, int n) { wstr w; w.n = n; w.p = (vb_wchar *)malloc(sizeof(vb_wchar) * (size_t)(n + 1)); if (n) memcpy(w.p, p, sizeof(vb_wchar) * (size_t)n); w.p[n] = 0; return w; }
static wstr ws_vbs(vbs s) { return ws_make(s.p, s.len); }
static wstr ws_ascii(const char *s) { wbuf b = { 0 }; wb_puta(&b, s); wstr w = ws_make(b.p, b.n); wb_free(&b); return w; }
static void ws_free(wstr *w) { free(w->p); w->p = 0; w->n = 0; }
static vbs ws_tmp(wstr w) { vbs r = vb_stmp(w.n); if (w.n) memcpy(r.p, w.p, sizeof(vb_wchar) * (size_t)w.n); return r; }
static vb_wchar wlow(vb_wchar c) { return c < 128 ? (vb_wchar)tolower(c) : vb_wlower(c); }
static int ws_ieq(const vb_wchar *a, int an, const vb_wchar *b, int bn)
{
    if (an != bn) return 0;
    for (int i = 0; i < an; i++) if (wlow(a[i]) != wlow(b[i])) return 0;
    return 1;
}
static int ws_ieqa(const vb_wchar *a, int an, const char *b)
{
    int bn = (int)strlen(b);
    if (an != bn) return 0;
    for (int i = 0; i < an; i++) if (wlow(a[i]) != (vb_wchar)tolower((unsigned char)b[i])) return 0;
    return 1;
}
static vbvar vstr_w(const vb_wchar *p, int n) { vbs s = vb_stmp(n); if (n) memcpy(s.p, p, sizeof(vb_wchar) * (size_t)n); return vb_v_s(s); }
static vbvar vstr_a(const char *s) { return vb_v_s(vb_sfromutf8(s)); }
static vbvar retobj(vbobj o) { return vb_vtmp(vb_v_obj(o)); }
static int missing(vb_i32 argc, vbvar *argv, int i) { return i >= argc || vb_ismissing(argv[i]); }
static char *lowdup(const char *s) { char *r = strdup(s ? s : ""); for (char *p = r; *p; p++) *p = (char)tolower((unsigned char)*p); return r; }

/* ---------------------------------------------------------------- encodings (VB6 oracle DEV-57 act=enc) */
static int hexv(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
/* the ANSI bytes of a string (the code page of the program, as ASP's CodePage) */
static unsigned char *ansi_of(const vb_wchar *p, int n, int *out)
{
    unsigned char *b = (unsigned char *)malloc((size_t)n * 2 + 1);
    int k = vb_cp_encode(vb_codepage, p, n, b);
    if (k < 0) k = 0;
    b[k] = 0; *out = k;
    return b;
}
/* Server.URLEncode: letters and digits stay, a space is '+', every other byte %XX */
static void enc_url(wbuf *o, const vb_wchar *p, int n)
{
    int k; unsigned char *b = ansi_of(p, n, &k);
    char t[4];
    for (int i = 0; i < k; i++) {
        unsigned c = b[i];
        if (isalnum((int)c) && c < 128) wb_putc(o, (vb_wchar)c);
        else if (c == ' ') wb_putc(o, '+');
        else { snprintf(t, sizeof t, "%%%02X", c); wb_puta(o, t); }
    }
    free(b);
}
/* Server.URLPathEncode: only these, and control characters */
static void enc_urlpath(wbuf *o, const vb_wchar *p, int n)
{
    int k; unsigned char *b = ansi_of(p, n, &k);
    char t[4];
    for (int i = 0; i < k; i++) {
        unsigned c = b[i];
        if (c <= ' ' || strchr("\"%'(),;<=>", (int)c)) { snprintf(t, sizeof t, "%%%02X", c); wb_puta(o, t); }
        else wb_putc(o, vb_ansi2w((unsigned char)c));
    }
    free(b);
}
/* the URLs of URLFor (WCE, WCU): mswcrun's own escaping, lower-case hex */
static void enc_urlfor(wbuf *o, const vb_wchar *p, int n)
{
    int k; unsigned char *b = ansi_of(p, n, &k);
    char t[4];
    for (int i = 0; i < k; i++) {
        unsigned c = b[i];
        if (c <= ' ' || c >= 0x7B || strchr("#%&=?", (int)c)) { snprintf(t, sizeof t, "%%%02x", c); wb_puta(o, t); }
        else wb_putc(o, (vb_wchar)c);
    }
    free(b);
}
/* Server.HTMLEncode: < > & " and the characters beyond ASCII as &#n; */
static void enc_html(wbuf *o, const vb_wchar *p, int n)
{
    char t[16];
    for (int i = 0; i < n; i++) {
        vb_wchar c = p[i];
        if (c == '<') wb_puta(o, "&lt;");
        else if (c == '>') wb_puta(o, "&gt;");
        else if (c == '&') wb_puta(o, "&amp;");
        else if (c == '"') wb_puta(o, "&quot;");
        else if (c >= 0x80) { snprintf(t, sizeof t, "&#%u;", (unsigned)c); wb_puta(o, t); }
        else wb_putc(o, c);
    }
}
/* %XX and '+' of a query or a form, then the code page of the program */
static wstr dec_url(const char *s, size_t n)
{
    unsigned char *b = (unsigned char *)malloc(n + 1);
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        int c = (unsigned char)s[i];
        if (c == '+') c = ' ';
        else if (c == '%' && i + 2 < n && hexv(s[i + 1]) >= 0 && hexv(s[i + 2]) >= 0) {
            c = hexv(s[i + 1]) * 16 + hexv(s[i + 2]); i += 2;
        }
        b[k++] = (unsigned char)c;
    }
    vb_wchar *w = (vb_wchar *)malloc(sizeof(vb_wchar) * (k + 1));
    int m = vb_cp_decode(vb_codepage, b, (int)k, w);
    if (m < 0) m = 0;
    wstr r = ws_make(w, m);
    free(w); free(b);
    return r;
}
static wstr dec_ansi(const char *s, size_t n)
{
    vb_wchar *w = (vb_wchar *)malloc(sizeof(vb_wchar) * (n + 1));
    int m = vb_cp_decode(vb_codepage, (const unsigned char *)s, (int)n, w);
    if (m < 0) m = 0;
    wstr r = ws_make(w, m);
    free(w);
    return r;
}

/* ---------------------------------------------------------------- dates of HTTP */
static void http_date(time_t t, char *out, size_t cap)
{
    static const char *dn[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static const char *mn[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    struct tm g; gmtime_r(&t, &g);
    snprintf(out, cap, "%s, %02d %s %04d %02d:%02d:%02d GMT", dn[g.tm_wday], g.tm_mday, mn[g.tm_mon], g.tm_year + 1900,
             g.tm_hour, g.tm_min, g.tm_sec);
}
/* a cookie's expires: "Tue, 01-Jan-2030 22:00:00 GMT" (the local time of the Date, as UTC) */
static void cookie_date(vb_date d, char *out, size_t cap)
{
    static const char *dn[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static const char *mn[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    double days = d - 25569.0;                  /* 1/1/1970 */
    time_t local = (time_t)llround(days * 86400.0);
    struct tm lt; gmtime_r(&local, &lt);        /* the fields of the local time */
    lt.tm_isdst = -1;
    time_t t = mktime(&lt);                     /* -> the moment */
    struct tm g; gmtime_r(&t, &g);
    snprintf(out, cap, "%s, %02d-%s-%04d %02d:%02d:%02d GMT", dn[g.tm_wday], g.tm_mday, mn[g.tm_mon], g.tm_year + 1900,
             g.tm_hour, g.tm_min, g.tm_sec);
}

/* ================================================================ the objects of Active Server Pages (our server)
 * A request and its response share one aspctx; the objects of ASP refer to it (it lives while one of them does). */
typedef struct kv { wstr k, v; } kv;
typedef struct { kv *a; int n, cap; } kvl;
static void kvl_add(kvl *l, wstr k, wstr v)
{
    if (l->n == l->cap) { l->cap = l->cap ? l->cap * 2 : 8; l->a = (kv *)realloc(l->a, sizeof(kv) * (size_t)l->cap); }
    l->a[l->n].k = k; l->a[l->n].v = v; l->n++;
}
static void kvl_free(kvl *l) { for (int i = 0; i < l->n; i++) { ws_free(&l->a[i].k); ws_free(&l->a[i].v); } free(l->a); l->a = 0; l->n = l->cap = 0; }
static int kvl_find(const kvl *l, const vb_wchar *k, int kn, int from)
{
    for (int i = from; i < l->n; i++) if (ws_ieq(l->a[i].k.p, l->a[i].k.n, k, kn)) return i;
    return -1;
}
/* name=value pairs of a query string or of a form (&-separated) */
static void parse_pairs(kvl *l, const char *s, size_t n, char sep)
{
    size_t i = 0;
    while (i < n) {
        size_t j = i;
        while (j < n && s[j] != sep) j++;
        size_t e = i;
        while (e < j && s[e] != '=') e++;
        if (j > i) kvl_add(l, dec_url(s + i, e - i), e < j ? dec_url(s + e + 1, j - e - 1) : ws_make(0, 0));
        i = j + 1;
    }
}

typedef struct session {
    char key[32]; vb_i32 id; vbobj contents; vb_i32 timeout; time_t last; int abandoned; struct session *next;
} session;
static session *sessions;
static char sess_cookie[24] = "";             /* ASPSESSIONIDXXXXXXXX: one name for the server's life */
static vbobj app_contents;                    /* Application */
static vb_i32 sess_counter;
/* several requests at once (Phase 57b, below): 0 one process, 1 the master, 2 a worker */
static int wk_role;
static vb_i32 wk_session_id(void);
static void wk_note(int type, const char *key);
static vbvar wk_app_member(const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static unsigned rnd_seed;

typedef struct rcookie { wstr name, value; kvl keys; char path[256], domain[256]; double expires; int secure, haskeys; } rcookie;

typedef struct aspctx {
    int refs, done;
    /* the request */
    char method[16], proto[16];
    char *path;                                 /* /app/WebClass1.ASP as requested (no query) */
    char *query;                                /* raw */
    kvl headers;                                /* the request's headers (ASCII names, as sent) */
    char *body; size_t blen;
    kvl qs, form, cookies; int form_done, qs_done, cookies_done;
    char app[512];                              /* the virtual path of the application ("/wc57", "" = the root) */
    char root[1024];                            /* its folder */
    char phys[2048];                            /* the file of the script */
    char remote[64], local[64]; int port, lport, https;
    session *sess; int new_sess;
    /* the response */
    bbuf out; int buffer;
    char status[128];
    char ctype[128], charset[64], cachecontrol[128];
    int expires_set; vb_i32 expires; double expires_abs; int expires_abs_set;
    kvl rheaders;
    rcookie *ck; int nck;
    char location[2048];
    int ended, flushed, sent_head;
    vb_i32 codepage, lcid;
    /* the transport */
    int (*send)(struct aspctx *c, const char *p, size_t n);
    void *tr;
} aspctx;
static void ctx_release(aspctx *c)
{
    if (--c->refs > 0) return;
    free(c->path); free(c->query); kvl_free(&c->headers); free(c->body);
    kvl_free(&c->qs); kvl_free(&c->form); kvl_free(&c->cookies);
    bb_free(&c->out); kvl_free(&c->rheaders);
    for (int i = 0; i < c->nck; i++) { ws_free(&c->ck[i].name); ws_free(&c->ck[i].value); kvl_free(&c->ck[i].keys); }
    free(c->ck);
    free(c);
}
static const char *ctx_header(aspctx *c, const char *name)
{
    for (int i = 0; i < c->headers.n; i++)
        if (ws_ieqa(c->headers.a[i].k.p, c->headers.a[i].k.n, name)) return vb_stoutf8(ws_tmp(c->headers.a[i].v));
    return 0;
}
static void ctx_qs(aspctx *c)
{
    if (c->qs_done) return;
    c->qs_done = 1;
    if (c->query) parse_pairs(&c->qs, c->query, strlen(c->query), '&');
}
static void ctx_form(aspctx *c)
{
    if (c->form_done) return;
    c->form_done = 1;
    const char *ct = ctx_header(c, "Content-Type");
    if (c->body && ct && !strncasecmp(ct, "application/x-www-form-urlencoded", 33)) parse_pairs(&c->form, c->body, c->blen, '&');
}
static void ctx_cookies(aspctx *c)
{
    if (c->cookies_done) return;
    c->cookies_done = 1;
    for (int h = 0; h < c->headers.n; h++) {
        if (!ws_ieqa(c->headers.a[h].k.p, c->headers.a[h].k.n, "Cookie")) continue;
        const char *s = vb_stoutf8(ws_tmp(c->headers.a[h].v));
        while (*s) {
            while (*s == ' ' || *s == ';') s++;
            const char *e = s;
            while (*e && *e != ';') e++;
            const char *eq = memchr(s, '=', (size_t)(e - s));
            if (e > s) {
                wstr k = eq ? dec_url(s, (size_t)(eq - s)) : dec_url(s, (size_t)(e - s));
                wstr v = eq ? dec_ansi(eq + 1, (size_t)(e - eq - 1)) : ws_make(0, 0);   /* (the subkeys decode later) */
                /* (ASP keeps its session's cookie out of Request.Cookies) */
                int asps = k.n >= 12 && ws_ieqa(k.p, 12, "ASPSESSIONID");
                if (!asps && kvl_find(&c->cookies, k.p, k.n, 0) < 0) kvl_add(&c->cookies, k, v);
                else { ws_free(&k); ws_free(&v); }
            }
            s = *e ? e + 1 : e;
        }
    }
}

/* ---------------------------------------------------------------- the objects */
typedef struct { vbobjh h; aspctx *c; } aspobj;
typedef struct { vbobjh h; aspctx *c; int which; } reqdict;     /* 0 QueryString, 1 Form, 2 Cookies, 3 ServerVariables, 4 ClientCertificate */
typedef struct { vbobjh h; int n; wstr *v; } strlist;
typedef struct { vbobjh h; wstr value; kvl keys; int haskeys; } readcookie;
typedef struct { vbobjh h; aspctx *c; int i; } writecookie;
typedef struct { vbobjh h; session *s; } sessobj;
typedef struct { vbobjh h; int n; char **k; vbvar *v; } browserobj;
extern const vb_class vb_cls_asp_request, vb_cls_asp_response, vb_cls_asp_reqdict, vb_cls_asp_strlist, vb_cls_asp_readcookie,
    vb_cls_asp_respcookies, vb_cls_asp_writecookie, vb_cls_asp_session, vb_cls_asp_application, vb_cls_asp_server,
    vb_cls_browsertype;
static void aspobj_clear(vbobj o) { aspobj *a = (aspobj *)o; if (a->c) ctx_release(a->c); a->c = 0; }
/* (vb_onew gives a reference of the statement: the objects kept here take one of their own - onew_owned) */
static vbobj onew_owned(const vb_class *cls) { vbobj o = vb_onew(cls); if (o) vb_oaddref(o); return o; }
static vbobj new_aspobj(const vb_class *cls, aspctx *c)
{
    vbobj o = onew_owned(cls);
    if (o) { ((aspobj *)o)->c = c; c->refs++; }
    return o;
}
static void strlist_clear(vbobj o) { strlist *s = (strlist *)o; for (int i = 0; i < s->n; i++) ws_free(&s->v[i]); free(s->v); s->v = 0; s->n = 0; }
static void strlist_add(strlist *s, const vb_wchar *p, int n) { s->v = (wstr *)realloc(s->v, sizeof(wstr) * (size_t)(s->n + 1)); s->v[s->n++] = ws_make(p, n); }
/* the values of a key: an IStringList (its default value: the values joined by ", "; Empty when there is none) */
static vbvar strlist_of(const kvl *l, const vb_wchar *k, int kn)
{
    vbobj o = vb_onew(&vb_cls_asp_strlist);
    strlist *s = (strlist *)o;
    for (int i = kvl_find(l, k, kn, 0); i >= 0; i = kvl_find(l, k, kn, i + 1)) strlist_add(s, l->a[i].v.p, l->a[i].v.n);
    return retobj(o);
}
static vbvar strlist_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    strlist *s = (strlist *)vb_oid(o);
    *found = 1;
    if (!strcmp(name, "count")) return vb_v_l(s->n);
    if (!strcmp(name, "item") || !*name) {
        if (missing(argc, argv, 0)) {
            if (!s->n) return vb_v_empty();
            wbuf b = { 0 };
            for (int i = 0; i < s->n; i++) { if (i) wb_puta(&b, ", "); wb_put(&b, s->v[i].p, s->v[i].n); }
            vbvar r = vb_v_s(wb_vbs(&b)); wb_free(&b);
            return r;
        }
        vb_i32 i = vb_v2l(argv[0]);
        if (vb_errpend) return vb_v_empty();
        if (i < 1 || i > s->n) { vb_raise_full((vb_i32)0x80004005, vb_sfromutf8("Request object"), vb_sfromutf8("ASP 0105 : 80004005")); return vb_v_empty(); }
        return vstr_w(s->v[i - 1].p, s->v[i - 1].n);
    }
    if (!strcmp(name, "_newenum")) return retobj(o);
    (void)kind;
    *found = 0;
    return vb_v_empty();
}
static vb_i32 strlist_each_count(vbobj o) { return ((strlist *)vb_oid(o))->n; }
static vbvar strlist_each_item(vbobj o, vb_i32 i) { strlist *s = (strlist *)vb_oid(o); return i >= 0 && i < s->n ? vstr_w(s->v[i].p, s->v[i].n) : vb_v_empty(); }

/* a cookie of the request: its value, or its subkeys (a=1&b=2) */
static void readcookie_clear(vbobj o) { readcookie *r = (readcookie *)o; ws_free(&r->value); kvl_free(&r->keys); }
static vbvar readcookie_of(aspctx *c, const vb_wchar *k, int kn)
{
    ctx_cookies(c);
    vbobj o = vb_onew(&vb_cls_asp_readcookie);
    readcookie *r = (readcookie *)o;
    int i = kvl_find(&c->cookies, k, kn, 0);
    if (i >= 0) {
        wstr v = c->cookies.a[i].v;
        char *raw = vb_stoutf8(ws_tmp(v));
        if (strchr(raw, '=')) { r->haskeys = 1; parse_pairs(&r->keys, raw, strlen(raw), '&'); }
        r->value = dec_url(raw, strlen(raw));
    } else r->value = ws_make(0, 0);
    return retobj(o);
}
static vbvar readcookie_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    readcookie *r = (readcookie *)vb_oid(o);
    *found = 1;
    if (!strcmp(name, "haskeys")) return vb_v_bool(r->haskeys ? -1 : 0);
    if (!strcmp(name, "count")) return vb_v_l(r->keys.n);
    if (!strcmp(name, "item") || !*name) {
        if (missing(argc, argv, 0)) return vstr_w(r->value.p, r->value.n);
        vbs k = vb_v2s(argv[0]);
        if (vb_errpend) return vb_v_empty();
        int i = kvl_find(&r->keys, k.p, k.len, 0);
        return i < 0 ? vstr_a("") : vstr_w(r->keys.a[i].v.p, r->keys.a[i].v.n);
    }
    if (!strcmp(name, "_newenum")) return retobj(o);
    (void)kind;
    *found = 0;
    return vb_v_empty();
}
static vb_i32 readcookie_each_count(vbobj o) { return ((readcookie *)vb_oid(o))->keys.n; }
static vbvar readcookie_each_item(vbobj o, vb_i32 i) { readcookie *r = (readcookie *)vb_oid(o); return i < r->keys.n ? vstr_w(r->keys.a[i].k.p, r->keys.a[i].k.n) : vb_v_empty(); }

/* ServerVariables */
static int sv_value(aspctx *c, const char *name, wbuf *o)
{
    char t[2048];
    const char *v = 0;
    if (!strcasecmp(name, "REQUEST_METHOD")) v = c->method;
    else if (!strcasecmp(name, "SCRIPT_NAME") || !strcasecmp(name, "URL") || !strcasecmp(name, "PATH_INFO")) v = c->path;
    else if (!strcasecmp(name, "QUERY_STRING")) v = c->query ? c->query : "";
    else if (!strcasecmp(name, "PATH_TRANSLATED") || !strcasecmp(name, "SCRIPT_TRANSLATED")) v = c->phys;
    else if (!strcasecmp(name, "APPL_PHYSICAL_PATH")) { snprintf(t, sizeof t, "%s%s", c->root, *c->root && c->root[strlen(c->root) - 1] == '/' ? "" : "/"); v = t; }
    else if (!strcasecmp(name, "APPL_MD_PATH")) { snprintf(t, sizeof t, "/LM/W3SVC/1/ROOT%s", c->app); v = t; }
    else if (!strcasecmp(name, "SERVER_PROTOCOL")) v = c->proto;
    else if (!strcasecmp(name, "SERVER_SOFTWARE")) v = "LinBASIC-WebClass/1.0";
    else if (!strcasecmp(name, "GATEWAY_INTERFACE")) v = "CGI/1.1";
    else if (!strcasecmp(name, "REMOTE_ADDR") || !strcasecmp(name, "REMOTE_HOST")) v = c->remote;
    else if (!strcasecmp(name, "LOCAL_ADDR")) v = c->local;
    else if (!strcasecmp(name, "SERVER_PORT")) { snprintf(t, sizeof t, "%d", c->lport); v = t; }
    else if (!strcasecmp(name, "SERVER_PORT_SECURE")) v = c->https ? "1" : "0";
    else if (!strcasecmp(name, "HTTPS")) v = c->https ? "on" : "off";
    else if (!strcasecmp(name, "INSTANCE_ID")) v = "1";
    else if (!strcasecmp(name, "SERVER_NAME")) {
        const char *h = ctx_header(c, "Host");
        snprintf(t, sizeof t, "%s", h ? h : c->local);
        char *colon = strrchr(t, ':'); if (colon && !strchr(colon, ']')) *colon = 0;
        v = t;
    }
    else if (!strcasecmp(name, "CONTENT_TYPE")) { v = ctx_header(c, "Content-Type"); if (!v) v = ""; }
    else if (!strcasecmp(name, "CONTENT_LENGTH")) { snprintf(t, sizeof t, "%lu", (unsigned long)c->blen); v = t; }
    else if (!strcasecmp(name, "ALL_HTTP") || !strcasecmp(name, "ALL_RAW")) {
        int raw = !strcasecmp(name, "ALL_RAW");
        for (int i = 0; i < c->headers.n; i++) {
            char *k = vb_stoutf8(ws_tmp(c->headers.a[i].k));
            if (raw) wb_puta(o, k);
            else { wb_puta(o, "HTTP_"); for (char *p = k; *p; p++) wb_putc(o, *p == '-' ? '_' : (vb_wchar)toupper((unsigned char)*p)); }
            wb_puta(o, raw ? ": " : ":");
            wb_put(o, c->headers.a[i].v.p, c->headers.a[i].v.n);
            wb_puta(o, raw ? "\r\n" : "\n");
        }
        return 1;
    }
    else if (!strncasecmp(name, "HTTP_", 5) || !strncasecmp(name, "HEADER_", 7)) {
        int http = !strncasecmp(name, "HTTP_", 5);
        const char *want = name + (http ? 5 : 7);
        for (int i = 0; i < c->headers.n; i++) {
            char *k = vb_stoutf8(ws_tmp(c->headers.a[i].k));
            char kk[256]; int j = 0;
            for (; k[j] && j < 255; j++) kk[j] = http && k[j] == '-' ? '_' : k[j];
            kk[j] = 0;
            if (!strcasecmp(kk, want)) { wb_put(o, c->headers.a[i].v.p, c->headers.a[i].v.n); return 1; }
        }
        return 0;
    }
    if (!v) return 0;
    wb_puta(o, v);
    return 1;
}
static vbvar reqdict_item(reqdict *d, vbvar key)
{
    aspctx *c = d->c;
    kvl *l = d->which == 0 ? (ctx_qs(c), &c->qs) : d->which == 1 ? (ctx_form(c), &c->form) : d->which == 2 ? (ctx_cookies(c), &c->cookies) : 0;
    if (key.vt != VT_BSTR && key.vt != (VT_BSTR | 0) && !vb_ismissing(key) && key.vt != VT_EMPTY) {
        /* Request.QueryString(1): the values of the first key */
        if (key.vt == VT_DISPATCH) key = vb_v_s(vb_v2s(key));
        else if (l) {
            vb_i32 n = vb_v2l(key);
            if (vb_errpend) return vb_v_empty();
            int seen = 0;
            for (int i = 0; i < l->n; i++) {
                if (kvl_find(l, l->a[i].k.p, l->a[i].k.n, 0) != i) continue;
                if (++seen == n) return d->which == 2 ? readcookie_of(c, l->a[i].k.p, l->a[i].k.n) : strlist_of(l, l->a[i].k.p, l->a[i].k.n);
            }
            vb_raise_full((vb_i32)0x80004005, vb_sfromutf8("Request object"), vb_sfromutf8("ASP 0105 : 80004005"));
            return vb_v_empty();
        }
    }
    vbs k = vb_v2s(key);
    if (vb_errpend) return vb_v_empty();
    if (d->which == 2) return readcookie_of(c, k.p, k.len);
    if (d->which == 3) {
        wbuf b = { 0 };
        vbobj o = vb_onew(&vb_cls_asp_strlist);
        if (sv_value(c, vb_stoutf8(k), &b)) strlist_add((strlist *)o, b.p, b.n);
        wb_free(&b);
        return retobj(o);
    }
    if (d->which == 4) { vbobj o = vb_onew(&vb_cls_asp_strlist); return retobj(o); }
    return strlist_of(l, k.p, k.len);
}
static vbvar reqdict_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    reqdict *d = (reqdict *)vb_oid(o);
    aspctx *c = d->c;
    *found = 1;
    if (!strcmp(name, "item") || !*name) {
        if (missing(argc, argv, 0)) {          /* Request.QueryString: the whole query; Request.Form: the whole body */
            if (d->which == 0) return vstr_a(c->query ? c->query : "");
            if (d->which == 1) { wstr w = dec_ansi(c->body ? c->body : "", c->blen); vbvar r = vstr_w(w.p, w.n); ws_free(&w); return r; }
            return vb_v_empty();
        }
        return reqdict_item(d, argv[0]);
    }
    if (!strcmp(name, "count")) {
        kvl *l = d->which == 0 ? (ctx_qs(c), &c->qs) : d->which == 1 ? (ctx_form(c), &c->form) : d->which == 2 ? (ctx_cookies(c), &c->cookies) : 0;
        int n = 0;
        if (l) for (int i = 0; i < l->n; i++) if (kvl_find(l, l->a[i].k.p, l->a[i].k.n, 0) == i) n++;
        return vb_v_l(n);
    }
    if (!strcmp(name, "key")) {
        kvl *l = d->which == 0 ? (ctx_qs(c), &c->qs) : d->which == 1 ? (ctx_form(c), &c->form) : (ctx_cookies(c), &c->cookies);
        vb_i32 n = argc ? vb_v2l(argv[0]) : 0;
        int seen = 0;
        for (int i = 0; i < l->n; i++) if (kvl_find(l, l->a[i].k.p, l->a[i].k.n, 0) == i && ++seen == n) return vstr_w(l->a[i].k.p, l->a[i].k.n);
        return vb_v_empty();
    }
    if (!strcmp(name, "_newenum")) return retobj(o);
    (void)kind;
    *found = 0;
    return vb_v_empty();
}
static vb_i32 reqdict_each_count(vbobj o)
{
    reqdict *d = (reqdict *)vb_oid(o);
    aspctx *c = d->c;
    if (d->which == 3) return 0;
    kvl *l = d->which == 0 ? (ctx_qs(c), &c->qs) : d->which == 1 ? (ctx_form(c), &c->form) : (ctx_cookies(c), &c->cookies);
    int n = 0;
    for (int i = 0; i < l->n; i++) if (kvl_find(l, l->a[i].k.p, l->a[i].k.n, 0) == i) n++;
    return n;
}
static vbvar reqdict_each_item(vbobj o, vb_i32 idx)
{
    reqdict *d = (reqdict *)vb_oid(o);
    aspctx *c = d->c;
    kvl *l = d->which == 0 ? &c->qs : d->which == 1 ? &c->form : &c->cookies;
    int seen = 0;
    for (int i = 0; i < l->n; i++) if (kvl_find(l, l->a[i].k.p, l->a[i].k.n, 0) == i && seen++ == idx) return vstr_w(l->a[i].k.p, l->a[i].k.n);
    return vb_v_empty();
}
static void reqdict_clear(vbobj o) { reqdict *d = (reqdict *)o; if (d->c) ctx_release(d->c); d->c = 0; }
static vbvar new_reqdict(aspctx *c, int which)
{
    vbobj o = vb_onew(&vb_cls_asp_reqdict);
    ((reqdict *)o)->c = c; ((reqdict *)o)->which = which; c->refs++;
    return retobj(o);
}

/* Request */
static vbvar request_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    aspctx *c = ((aspobj *)vb_oid(o))->c;
    *found = 1;
    int which = !strcmp(name, "querystring") ? 0 : !strcmp(name, "form") ? 1 : !strcmp(name, "cookies") ? 2 :
                !strcmp(name, "servervariables") ? 3 : !strcmp(name, "clientcertificate") ? 4 : -1;
    if (which >= 0) {
        vbvar d = new_reqdict(c, which);
        if (missing(argc, argv, 0)) return d;
        return reqdict_item((reqdict *)vb_oid(d.u.o), argv[0]);
    }
    if (!strcmp(name, "item") || !*name) {      /* Request(x): QueryString, Form, Cookies, ClientCertificate, ServerVariables */
        if (missing(argc, argv, 0)) return retobj(o);
        vbs k = vb_v2s(argv[0]);
        if (vb_errpend) return vb_v_empty();
        ctx_qs(c); ctx_form(c); ctx_cookies(c);
        if (kvl_find(&c->qs, k.p, k.len, 0) >= 0) return strlist_of(&c->qs, k.p, k.len);
        if (kvl_find(&c->form, k.p, k.len, 0) >= 0) return strlist_of(&c->form, k.p, k.len);
        if (kvl_find(&c->cookies, k.p, k.len, 0) >= 0) return readcookie_of(c, k.p, k.len);
        wbuf b = { 0 };
        vbobj s = vb_onew(&vb_cls_asp_strlist);
        if (sv_value(c, vb_stoutf8(k), &b)) strlist_add((strlist *)s, b.p, b.n);
        wb_free(&b);
        return retobj(s);
    }
    if (!strcmp(name, "totalbytes")) return vb_v_l((vb_i32)c->blen);
    if (!strcmp(name, "binaryread")) {
        vb_i32 n = argc ? vb_v2l(argv[0]) : (vb_i32)c->blen;
        if (n > (vb_i32)c->blen) n = (vb_i32)c->blen;
        if (n < 0) n = 0;
        vbarr *a = vb_atmp();
        if (n) { vb_adim(a, 1, VBA_PLAIN, 0, 1, 0, n - 1); memcpy(a->data, c->body, (size_t)n); }
        else vb_aempty(a, 1, VBA_PLAIN);
        if (argc) { vb_vfree(&argv[0]); argv[0] = vb_v_l(n); }
        vbvar v = vb_v_empty(); v.vt = VT_ARRAY | VT_UI1; v.u.a = a;
        return v;
    }
    (void)kind;
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Response */
/* the head of the response, in IIS's order: Cache-Control, Content-Length, Content-Type, Expires, Location, Server,
   Set-Cookie (the session's last), the headers of AddHeader, Date */
static void resp_head(aspctx *c, bbuf *h, long clen, int fcgi)
{
    if (fcgi) bb_printf(h, "Status: %s\r\n", c->status);
    else bb_printf(h, "%s %s\r\n", "HTTP/1.1", c->status);
    bb_printf(h, "Cache-Control: %s\r\n", *c->cachecontrol ? c->cachecontrol : "private");
    if (clen >= 0) bb_printf(h, "Content-Length: %ld\r\n", clen);
    if (*c->charset) bb_printf(h, "Content-Type: %s; Charset=%s\r\n", c->ctype, c->charset);
    else bb_printf(h, "Content-Type: %s\r\n", c->ctype);
    time_t now = time(0);
    char d[64];
    if (c->expires_abs_set || c->expires_set) {
        time_t t = now;
        if (c->expires_set) t = now + (time_t)c->expires * 60;
        if (c->expires_abs_set) {
            time_t ta = (time_t)llround((c->expires_abs - 25569.0) * 86400.0);
            struct tm lt; gmtime_r(&ta, &lt); lt.tm_isdst = -1; ta = mktime(&lt);
            if (!c->expires_set || ta < t) t = ta;
        }
        http_date(t, d, sizeof d);
        bb_printf(h, "Expires: %s\r\n", d);
    }
    if (*c->location) bb_printf(h, "Location: %s\r\n", c->location);
    bb_printf(h, "Server: %s\r\n", "LinBASIC-WebClass/1.0");
    for (int i = 0; i < c->nck; i++) {
        rcookie *k = &c->ck[i];
        wbuf b = { 0 };
        enc_url(&b, k->name.p, k->name.n);
        wb_putc(&b, '=');
        if (k->haskeys)
            for (int j = 0; j < k->keys.n; j++) {
                if (j) wb_putc(&b, '&');
                enc_url(&b, k->keys.a[j].k.p, k->keys.a[j].k.n); wb_putc(&b, '=');
                enc_url(&b, k->keys.a[j].v.p, k->keys.a[j].v.n);
            }
        else enc_url(&b, k->value.p, k->value.n);
        bb_puts(h, "Set-Cookie: ");
        bb_puts(h, vb_stoutf8(wb_vbs(&b)));
        wb_free(&b);
        if (*k->domain) bb_printf(h, "; domain=%s", k->domain);
        if (k->expires) { cookie_date(k->expires, d, sizeof d); bb_printf(h, "; expires=%s", d); }
        bb_printf(h, "; path=%s", *k->path ? k->path : *c->app ? c->app : "/");
        if (k->secure) bb_puts(h, "; secure");
        bb_puts(h, "\r\n");
    }
    if (c->new_sess && c->sess) bb_printf(h, "Set-Cookie: %s=%s; path=/\r\n", sess_cookie, c->sess->key);
    for (int i = 0; i < c->rheaders.n; i++)
        bb_printf(h, "%s: %s\r\n", vb_stoutf8(ws_tmp(c->rheaders.a[i].k)), vb_stoutf8(ws_tmp(c->rheaders.a[i].v)));
    http_date(now, d, sizeof d);
    bb_printf(h, "Date: %s\r\n", d);
    if (!fcgi) bb_puts(h, "Connection: close\r\n");
    bb_puts(h, "\r\n");
}
static int ctx_fcgi(aspctx *c);
static void resp_flush(aspctx *c)
{
    if (c->done) return;
    if (!c->sent_head) {
        bbuf h = { 0 };
        resp_head(c, &h, -1, ctx_fcgi(c));
        c->send(c, h.p, h.n);
        bb_free(&h);
        c->sent_head = 1;
    }
    if (c->out.n) c->send(c, c->out.p, c->out.n);
    c->out.n = 0;
    c->flushed = 1;
}
static void resp_bytes(aspctx *c, const void *p, size_t n)
{
    if (c->done) return;
    bb_put(&c->out, p, n);
    if (!c->buffer) resp_flush(c);
}
static void resp_write(aspctx *c, vbs s)
{
    int k; unsigned char *b = ansi_of(s.p, s.len, &k);
    resp_bytes(c, b, (size_t)k);
    free(b);
}
/* the end of a request: the head and the body (its length when nothing went out before) */
static void resp_finish(aspctx *c)
{
    if (c->done) return;
    if (!c->sent_head) {
        bbuf h = { 0 };
        resp_head(c, &h, (long)c->out.n, ctx_fcgi(c));
        c->send(c, h.p, h.n);
        bb_free(&h);
        c->sent_head = 1;
    }
    if (c->out.n && strncmp(c->method, "HEAD", 4)) c->send(c, c->out.p, c->out.n);
    c->out.n = 0;
    c->done = 1;
}
static int cookie_index(aspctx *c, const vb_wchar *k, int kn, int make)
{
    for (int i = 0; i < c->nck; i++) if (ws_ieq(c->ck[i].name.p, c->ck[i].name.n, k, kn)) return i;
    if (!make) return -1;
    c->ck = (rcookie *)realloc(c->ck, sizeof(rcookie) * (size_t)(c->nck + 1));
    memset(&c->ck[c->nck], 0, sizeof(rcookie));
    c->ck[c->nck].name = ws_make(k, kn);
    c->ck[c->nck].value = ws_make(0, 0);
    return c->nck++;
}
static vbvar writecookie_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    writecookie *w = (writecookie *)vb_oid(o);
    rcookie *k = &w->c->ck[w->i];
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!strcmp(name, "item") || !*name) {
        if (!set) {
            if (missing(argc, argv, 0)) return vstr_w(k->value.p, k->value.n);
            vbs key = vb_v2s(argv[0]);
            int i = kvl_find(&k->keys, key.p, key.len, 0);
            return i < 0 ? vstr_a("") : vstr_w(k->keys.a[i].v.p, k->keys.a[i].v.n);
        }
        vbs v = vb_v2s(argv[argc - 1]);
        if (vb_errpend) return vb_v_empty();
        if (argc < 2) { ws_free(&k->value); k->value = ws_vbs(v); k->haskeys = 0; kvl_free(&k->keys); return vb_v_empty(); }
        vbs key = vb_v2s(argv[0]);
        int i = kvl_find(&k->keys, key.p, key.len, 0);
        if (i >= 0) { ws_free(&k->keys.a[i].v); k->keys.a[i].v = ws_vbs(v); }
        else kvl_add(&k->keys, ws_vbs(key), ws_vbs(v));
        k->haskeys = 1;
        return vb_v_empty();
    }
    if (!strcmp(name, "path") || !strcmp(name, "domain")) {
        char *dst = name[0] == 'p' ? k->path : k->domain;
        if (!set) return vstr_a(dst);
        snprintf(dst, 256, "%s", vb_stoutf8(vb_v2s(argv[argc - 1])));
        return vb_v_empty();
    }
    if (!strcmp(name, "expires")) { if (set) k->expires = vb_v2date(argv[argc - 1]); return vb_v_date(k->expires); }
    if (!strcmp(name, "secure")) { if (set) k->secure = vb_v2bool(argv[argc - 1]) != 0; return vb_v_bool(k->secure ? -1 : 0); }
    if (!strcmp(name, "haskeys")) return vb_v_bool(k->haskeys ? -1 : 0);
    *found = 0;
    return vb_v_empty();
}
static void writecookie_clear(vbobj o) { writecookie *w = (writecookie *)o; if (w->c) ctx_release(w->c); w->c = 0; }
static vbvar respcookies_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    aspctx *c = ((aspobj *)vb_oid(o))->c;
    *found = 1;
    if (!strcmp(name, "item") || !*name) {
        if (missing(argc, argv, 0)) { vb_raise(450); return vb_v_empty(); }
        vbs k = vb_v2s(argv[0]);
        if (vb_errpend) return vb_v_empty();
        int i = cookie_index(c, k.p, k.len, 1);
        if (kind == VBM_LET || kind == VBM_SET) {     /* Response.Cookies(k) = v, Response.Cookies(k)(sub) = v */
            vbobj w = onew_owned(&vb_cls_asp_writecookie);
            ((writecookie *)w)->c = c; ((writecookie *)w)->i = i; c->refs++;
            vbvar r = writecookie_member(w, "item", kind, argc - 1, argv + 1, found);
            vb_orelease(w);
            return r;
        }
        vbobj w = vb_onew(&vb_cls_asp_writecookie);
        ((writecookie *)w)->c = c; ((writecookie *)w)->i = i; c->refs++;
        return retobj(w);
    }
    if (!strcmp(name, "count")) return vb_v_l(c->nck);
    *found = 0;
    return vb_v_empty();
}
static vbvar response_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    aspctx *c = ((aspobj *)vb_oid(o))->c;
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!strcmp(name, "write")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (argv[0].vt == VT_NULL || argv[0].vt == VT_EMPTY) return vb_v_empty();
        vbs s = vb_v2s(argv[0]);
        if (!vb_errpend) resp_write(c, s);
        return vb_v_empty();
    }
    if (!strcmp(name, "binarywrite")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbvar v = argv[0];
        if ((v.vt & VT_ARRAY) && v.u.a && v.u.a->nd == 1) {
            vbarr *a = v.u.a;
            vb_i32 n = a->ub[0] - a->lb[0] + 1;
            if ((v.vt & 0xFF) == VT_UI1) resp_bytes(c, a->data, (size_t)n);
            else for (vb_i32 i = 0; i < n; i++) { unsigned char b = (unsigned char)vb_v2l(*(vbvar *)vb_aelem_lin(a, i)); resp_bytes(c, &b, 1); }
        } else if (v.vt == VT_BSTR) resp_bytes(c, v.u.s.p, (size_t)v.u.s.len * 2);
        return vb_v_empty();
    }
    if (!strcmp(name, "redirect")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *u = vb_stoutf8(vb_v2s(argv[0]));
        snprintf(c->location, sizeof c->location, "%s", u);
        snprintf(c->status, sizeof c->status, "302 Object moved");
        c->out.n = 0;
        char t[4096];
        snprintf(t, sizeof t, "<head><title>Object moved</title></head>\n<body><h1>Object Moved</h1>This object may be found <a HREF=\"%s\">here</a>.</body>\n", u);
        bb_puts(&c->out, t);
        c->ended = 1;
        return vb_v_empty();
    }
    if (!strcmp(name, "end")) { c->ended = 1; return vb_v_empty(); }   /* (from a component it does not stop it: VB6 oracle act=end) */
    if (!strcmp(name, "clear")) {
        if (!c->buffer) { vb_raise_full((vb_i32)0x80004005, vb_sfromutf8("Response object"), vb_sfromutf8("ASP 0159 : 80004005")); return vb_v_empty(); }
        c->out.n = 0;
        return vb_v_empty();
    }
    if (!strcmp(name, "flush")) {
        if (!c->buffer) { vb_raise_full((vb_i32)0x80004005, vb_sfromutf8("Response object"), vb_sfromutf8("ASP 0159 : 80004005")); return vb_v_empty(); }
        resp_flush(c);
        return vb_v_empty();
    }
    if (!strcmp(name, "addheader")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        kvl_add(&c->rheaders, ws_vbs(vb_v2s(argv[0])), ws_vbs(vb_v2s(argv[1])));
        return vb_v_empty();
    }
    if (!strcmp(name, "appendtolog")) return vb_v_empty();
    if (!strcmp(name, "buffer")) {
        if (set) {
            int b = vb_v2bool(argv[argc - 1]) != 0;
            if (c->sent_head && b != c->buffer) { vb_raise_full((vb_i32)0x80004005, vb_sfromutf8("Response object"), vb_sfromutf8("ASP 0157 : 80004005")); return vb_v_empty(); }
            c->buffer = b;
            return vb_v_empty();
        }
        return vb_v_bool(c->buffer ? -1 : 0);
    }
    if (!strcmp(name, "contenttype") || !strcmp(name, "charset") || !strcmp(name, "cachecontrol") || !strcmp(name, "status")) {
        char *dst = name[1] == 'o' ? c->ctype : name[1] == 'h' ? c->charset : name[0] == 'c' ? c->cachecontrol : c->status;
        size_t cap = name[1] == 'h' ? sizeof c->charset : 128;
        if (set) { snprintf(dst, cap, "%s", vb_stoutf8(vb_v2s(argv[argc - 1]))); return vb_v_empty(); }
        if (name[0] == 'c' && name[1] == 'a' && !*dst) return vstr_a("private");
        return vstr_a(dst);
    }
    if (!strcmp(name, "expires")) {
        if (set) {
            vb_i32 m = vb_v2l(argv[argc - 1]);
            if (!c->expires_set || m < c->expires) c->expires = m;   /* ASP keeps the soonest */
            c->expires_set = 1;
            return vb_v_empty();
        }
        return c->expires_set ? vb_v_l(c->expires) : vb_v_empty();
    }
    if (!strcmp(name, "expiresabsolute")) {
        if (set) { c->expires_abs = vb_v2date(argv[argc - 1]); c->expires_abs_set = 1; return vb_v_empty(); }
        return vb_v_date(c->expires_abs_set ? c->expires_abs : 0);
    }
    if (!strcmp(name, "cookies")) {
        vbobj ck = new_aspobj(&vb_cls_asp_respcookies, c);
        if (missing(argc, argv, 0) && !set) { vbvar r = retobj(ck); vb_orelease(ck); return r; }
        vbvar r = respcookies_member(ck, "item", kind, argc, argv, found);
        vb_orelease(ck);
        return r;
    }
    if (!strcmp(name, "isclientconnected")) return vb_v_bool(-1);
    if (!strcmp(name, "codepage")) { if (set) c->codepage = vb_v2l(argv[argc - 1]); return vb_v_l(c->codepage ? c->codepage : vb_codepage); }
    if (!strcmp(name, "lcid")) { if (set) c->lcid = vb_v2l(argv[argc - 1]); return vb_v_l(c->lcid ? c->lcid : 2048); }
    if (!strcmp(name, "pics")) return vb_v_empty();
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Session and Application */
static vbobj new_contents(void)
{
    vbobj d = onew_owned(&vb_cls_dictionary);
    vbvar one = vb_v_l(1);
    vb_late_o(d, "comparemode", VBM_LET, 1, &one);
    return d;
}
static void rnd_letters(char *out, int n)
{
    if (!rnd_seed) rnd_seed = (unsigned)time(0) ^ (unsigned)(uintptr_t)&rnd_seed;
    for (int i = 0; i < n; i++) { rnd_seed = rnd_seed * 1103515245u + 12345u; out[i] = (char)('A' + (rnd_seed >> 16) % 26); }
    out[n] = 0;
}
static void sess_cookie_init(void)
{
    if (!*sess_cookie) { strcpy(sess_cookie, "ASPSESSIONID"); rnd_letters(sess_cookie + 12, 8); }
}
static session *session_find(aspctx *c, int make)
{
    sess_cookie_init();
    time_t now = time(0);
    for (session **pp = &sessions; *pp;) {     /* the sessions that timed out end */
        session *s = *pp;
        if (s->abandoned || now - s->last > (time_t)s->timeout * 60) {
            *pp = s->next;
            if (wk_role == 2) wk_note('U', s->key);   /* (the master forgets where it was) */
            vbobj d = s->contents; free(s);
            if (d) vb_orelease(d);
            continue;
        }
        pp = &s->next;
    }
    for (int h = 0; h < c->headers.n; h++) {   /* the session's cookie */
        if (!ws_ieqa(c->headers.a[h].k.p, c->headers.a[h].k.n, "Cookie")) continue;
        const char *ck = vb_stoutf8(ws_tmp(c->headers.a[h].v)), *f = strstr(ck, sess_cookie);
        if (!f || f[strlen(sess_cookie)] != '=') continue;
        char v[64]; int j = 0;
        for (const char *q = f + strlen(sess_cookie) + 1; *q && *q != ';' && j < 63; q++) v[j++] = *q;
        v[j] = 0;
        for (session *s = sessions; s; s = s->next) if (!strcmp(s->key, v)) { s->last = now; return s; }
    }
    if (!make) return 0;
    session *s = (session *)calloc(1, sizeof *s);
    rnd_letters(s->key, 24);
    s->id = wk_role == 2 ? wk_session_id() : 100000000 + (vb_i32)(++sess_counter * 7919 % 899999999);
    if (wk_role == 2) wk_note('B', s->key);    /* (before the response: the next request of the session comes here) */
    s->contents = new_contents();
    s->timeout = 20;
    s->last = now;
    s->next = sessions; sessions = s;
    c->new_sess = 1;
    return s;
}
static vbvar contents_item(vbobj d, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    if (missing(argc, argv, 0)) return retobj(d);
    if (kind == VBM_LET || kind == VBM_SET) { vb_late_o(d, "item", VBM_LET, argc, argv); return vb_v_empty(); }
    vbvar ex = vb_late_o(d, "exists", VBM_METHOD, 1, argv);
    if (!vb_v2bool(ex)) return vb_v_empty();
    return vb_late_o(d, "item", VBM_GET, 1, argv);
}
static vbvar session_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    session *s = ((sessobj *)vb_oid(o))->s;
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!strcmp(name, "item") || !*name || !strcmp(name, "value")) return contents_item(s->contents, kind, argc, argv);
    if (!strcmp(name, "contents") || !strcmp(name, "staticobjects")) {
        if (!strcmp(name, "staticobjects")) { vbobj d = new_contents(); vbvar r = retobj(d); vb_orelease(d); return r; }
        return contents_item(s->contents, kind, argc, argv);
    }
    if (!strcmp(name, "sessionid")) return vb_v_l(s->id);
    if (!strcmp(name, "timeout")) { if (set) s->timeout = vb_v2l(argv[argc - 1]); return vb_v_l(s->timeout); }
    if (!strcmp(name, "abandon")) { s->abandoned = 1; return vb_v_empty(); }
    if (!strcmp(name, "codepage")) return vb_v_l(vb_codepage);
    if (!strcmp(name, "lcid")) return vb_v_l(2048);
    *found = 0;
    return vb_v_empty();
}
static vbvar application_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o;
    if (wk_role == 2) {                         /* a worker: the Application is the master's (Phase 57b) */
        vbvar r = wk_app_member(name, kind, argc, argv, found);
        if (*found) return r;
    }
    *found = 1;
    if (!app_contents) app_contents = new_contents();
    if (!strcmp(name, "item") || !*name || !strcmp(name, "value") || !strcmp(name, "contents")) return contents_item(app_contents, kind, argc, argv);
    if (!strcmp(name, "staticobjects")) { vbobj d = new_contents(); vbvar r = retobj(d); vb_orelease(d); return r; }
    if (!strcmp(name, "lock") || !strcmp(name, "unlock")) return vb_v_empty();   /* (one request at a time) */
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Server */
static vbvar server_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    aspctx *c = ((aspobj *)vb_oid(o))->c;
    static vb_i32 timeout = 90;
    *found = 1;
    if (!strcmp(name, "createobject")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbobj x = vb_createobject(vb_v2s(argv[0]), vb_v_empty());
        return x ? retobj(x) : vb_v_empty();
    }
    if (!strcmp(name, "htmlencode") || !strcmp(name, "urlencode") || !strcmp(name, "urlpathencode")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbs s = vb_v2s(argv[0]);
        if (vb_errpend) return vb_v_empty();
        wbuf b = { 0 };
        if (name[0] == 'h') enc_html(&b, s.p, s.len);
        else if (name[3] == 'p') enc_urlpath(&b, s.p, s.len);
        else enc_url(&b, s.p, s.len);
        vbvar r = vb_v_s(wb_vbs(&b)); wb_free(&b);
        return r;
    }
    if (!strcmp(name, "mappath")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *p = vb_stoutf8(vb_v2s(argv[0]));
        char virt[2048], out[4096];
        if (*p == '/' || *p == '\\') snprintf(virt, sizeof virt, "%s", p);
        else {                                  /* relative to the folder of the script */
            snprintf(virt, sizeof virt, "%s", c->path);
            char *sl = strrchr(virt, '/'); if (sl) sl[1] = 0;
            strncat(virt, p, sizeof virt - strlen(virt) - 1);
        }
        for (char *q = virt; *q; q++) if (*q == '\\') *q = '/';
        const char *rest = virt;
        size_t al = strlen(c->app);
        if (al && !strncasecmp(virt, c->app, al)) rest = virt + al;
        while (*rest == '/') rest++;
        /* "." and ".." parts */
        char norm[2048] = ""; const char *seg = rest;
        while (*seg) {
            const char *e = strchr(seg, '/'); size_t n = e ? (size_t)(e - seg) : strlen(seg);
            if (n == 1 && seg[0] == '.') {}
            else if (n == 2 && seg[0] == '.' && seg[1] == '.') { char *sl = strrchr(norm, '/'); if (sl) *sl = 0; else norm[0] = 0; }
            else if (n) { if (*norm) strncat(norm, "/", sizeof norm - strlen(norm) - 1); strncat(norm, seg, n < sizeof norm - strlen(norm) - 1 ? n : sizeof norm - strlen(norm) - 1); }
            seg += n; if (*seg == '/') seg++;
        }
        size_t rl = strlen(c->root);
        snprintf(out, sizeof out, "%s%s%s", c->root, rl && c->root[rl - 1] == '/' ? "" : (*norm ? "/" : ""), norm);
#ifdef _WIN32
        for (char *q = out; *q; q++) if (*q == '/') *q = '\\';
#endif
        return vstr_a(out);
    }
    if (!strcmp(name, "scripttimeout")) { if (kind == VBM_LET) timeout = vb_v2l(argv[argc - 1]); return vb_v_l(timeout); }
    if (!strcmp(name, "getlasterror")) return vb_v_empty();
    if (!strcmp(name, "execute") || !strcmp(name, "transfer")) { vb_raise(445); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- BrowserType (MSWC.BrowserType)
 * The capabilities of the browser of the request, from its User-Agent. LinBASIC Studio's own table: the answers of
 * the BrowserType of IIS 7.5 on Windows 7 (VB6 oracle DEV-57 browser0..11): Internet Explorer 4 to 8 by their
 * version (5.5 is "5.0" there, a Beta), Opera, and the Default entry for every other browser. LINBASIC_BROWSCAP=<file>
 * adds entries of a browscap.ini of your own ([pattern] sections, parent=, browser=, version= ...). */
typedef struct bentry { char *pattern; char *props; } bentry;   /* props: "name=value\n..." */
static bentry *bcap; static int nbcap = -1;
static int wild_match(const char *pat, const char *s)
{
    while (*pat) {
        if (*pat == '*') {
            pat++;
            if (!*pat) return 1;
            for (; *s; s++) if (wild_match(pat, s)) return 1;
            return 0;
        }
        if (*pat == '?' ? !*s : tolower((unsigned char)*pat) != tolower((unsigned char)*s)) return 0;
        pat++; s++;
    }
    return !*s;
}
static void bcap_load(void)
{
    if (nbcap >= 0) return;
    nbcap = 0;
    const char *f = getenv("LINBASIC_BROWSCAP");
    if (!f || !*f) return;
    FILE *fp = fopen(f, "r");
    if (!fp) return;
    char line[2048]; bbuf props = { 0 }; char *pat = 0;
    for (;;) {
        char *ok = fgets(line, sizeof line, fp);
        if (!ok || line[0] == '[') {
            if (pat) {
                bcap = (bentry *)realloc(bcap, sizeof(bentry) * (size_t)(nbcap + 1));
                bcap[nbcap].pattern = pat; bcap[nbcap].props = strdup(props.p ? props.p : ""); nbcap++;
                pat = 0; props.n = 0; if (props.p) props.p[0] = 0;
            }
            if (!ok) break;
            char *e = strchr(line, ']'); if (e) *e = 0;
            pat = strdup(line + 1);
            continue;
        }
        if (line[0] == ';' || !strchr(line, '=')) continue;
        line[strcspn(line, "\r\n")] = 0;
        bb_puts(&props, line); bb_puts(&props, "\n");
    }
    bb_free(&props);
    fclose(fp);
}
static void browser_set(browserobj *b, const char *k, const char *v)
{
    int i = 0;
    while (i < b->n && strcasecmp(b->k[i], k)) i++;
    if (i == b->n) {
        b->k = (char **)realloc(b->k, sizeof(char *) * (size_t)(b->n + 1));
        b->v = (vbvar *)realloc(b->v, sizeof(vbvar) * (size_t)(b->n + 1));
        b->k[b->n] = lowdup(k); memset(&b->v[b->n], 0, sizeof(vbvar)); b->n++;
    }
    vbvar x;
    if (!strcasecmp(v, "true")) x = vb_v_bool(-1);
    else if (!strcasecmp(v, "false")) x = vb_v_bool(0);
    else x = vb_v_s(vb_sfromutf8(v));
    vb_vset(&b->v[i], x);
}
static void browser_props(browserobj *b, const char *props)
{
    const char *p = props;
    while (*p) {
        const char *e = strchr(p, '\n'); size_t n = e ? (size_t)(e - p) : strlen(p);
        char kv[1024]; snprintf(kv, sizeof kv, "%.*s", (int)n, p);
        char *eq = strchr(kv, '=');
        if (eq) { *eq = 0; browser_set(b, kv, eq + 1); }
        p += n; if (*p) p++;
    }
}
static void browser_fill(browserobj *b, const char *ua)
{
    static const char *dflt = "browser=Default\nversion=0.0\nmajorver=0\nminorver=0\nplatform=unknown\nframes=False\n"
        "tables=True\ncookies=False\nbackgroundsounds=False\nvbscript=False\njavascript=False\njavaapplets=False\n"
        "activexcontrols=False\nbeta=False\ncrawler=False\n";
    bcap_load();
    for (int i = 0; i < nbcap; i++) if (wild_match(bcap[i].pattern, ua)) { browser_props(b, bcap[i].props); return; }
    const char *m = strstr(ua, "MSIE ");
    if (!strncmp(ua, "Mozilla/4.0 (compatible; MSIE ", 30) && m) {
        int major = atoi(m + 5);
        const char *dot = strchr(m + 5, '.');
        int minor = dot ? atoi(dot + 1) : 0;
        if (major >= 4 && major <= 8) {
            const char *plat = strstr(ua, "Windows 98") ? "Win98" : strstr(ua, "Windows 95") ? "Win95" :
                               strstr(ua, "Windows NT") || strstr(ua, "Windows 2000") || strstr(ua, "Windows XP") ? "WinNT" :
                               strstr(ua, "Mac") ? "Mac68K" : strstr(ua, "Windows 3.1") ? "Win16" : "unknown";
            char t[1024];
            const char *beta = major == 5 && minor == 5 ? "True" : major <= 6 ? "False" : 0;
            if (major == 5 && minor == 5) minor = 0;    /* (the table has no 5.5: it answers 5.0, a Beta) */
            snprintf(t, sizeof t, "browser=IE\nversion=%d.%d\nmajorver=%d\nminorver=%d\nplatform=%s\nframes=True\n"
                     "tables=True\ncookies=True\nbackgroundsounds=True\nvbscript=True\njavascript=True\njavaapplets=True\n"
                     "activexcontrols=True\n%s%s%s", major, minor, major, minor, plat, beta ? "beta=" : "", beta ? beta : "", beta ? "\n" : "");
            browser_props(b, t);
            return;
        }
    }
    if (!strncmp(ua, "Opera/", 6) || !strncmp(ua, "Opera ", 6)) {
        browser_props(b, "browser=Opera\nversion=3.60\nmajorver=3\nminorver=60\nplatform=unknown\nframes=True\ntables=True\n"
                         "cookies=True\nbackgroundsounds=True\nvbscript=False\njavascript=True\njavaapplets=True\n"
                         "activexcontrols=False\nbeta=False\ncrawler=False\n");
        return;
    }
    browser_props(b, dflt);
}
static void browser_clear(vbobj o) { browserobj *b = (browserobj *)o; for (int i = 0; i < b->n; i++) { free(b->k[i]); vb_vfree(&b->v[i]); } free(b->k); free(b->v); b->k = 0; b->v = 0; b->n = 0; }
static vbvar browser_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    browserobj *b = (browserobj *)vb_oid(o);
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    for (int i = 0; i < b->n; i++) if (!strcmp(b->k[i], name)) return vb_vtmp(b->v[i]);
    return vstr_a("unknown");
}
/* the BrowserType of a request: the User-Agent of its Request object (ours or IIS's) */
static vbobj browser_new(vbobj request)
{
    vbobj o = vb_onew(&vb_cls_browsertype);
    char *ua = 0;
    if (request) {
        vbvar k = vstr_a("HTTP_USER_AGENT");
        vbvar r = vb_late_o(request, "servervariables", VBM_GET, 1, &k);
        if (!vb_errpend) ua = strdup(vb_stoutf8(vb_v2s(r)));
        else vb_err_clear_pending();
    }
    if (!ua) ua = strdup("");
    browser_fill((browserobj *)o, ua);
    free(ua);
    return o;
}

const vb_class vb_cls_asp_request = { "IRequest", sizeof(aspobj), 0, 0, aspobj_clear, 0, 0, "item", 0, 0, 0, request_member };
const vb_class vb_cls_asp_response = { "IResponse", sizeof(aspobj), 0, 0, aspobj_clear, 0, 0, 0, 0, 0, 0, response_member };
const vb_class vb_cls_asp_reqdict = { "IRequestDictionary", sizeof(reqdict), 0, 0, reqdict_clear, 0, 0, "item", reqdict_each_count, reqdict_each_item, 0, reqdict_member };
const vb_class vb_cls_asp_strlist = { "IStringList", sizeof(strlist), 0, 0, strlist_clear, 0, 0, "item", strlist_each_count, strlist_each_item, 0, strlist_member };
const vb_class vb_cls_asp_readcookie = { "IReadCookie", sizeof(readcookie), 0, 0, readcookie_clear, 0, 0, "item", readcookie_each_count, readcookie_each_item, 0, readcookie_member };
const vb_class vb_cls_asp_respcookies = { "IRequestDictionary", sizeof(aspobj), 0, 0, aspobj_clear, 0, 0, "item", 0, 0, 0, respcookies_member };
const vb_class vb_cls_asp_writecookie = { "IWriteCookie", sizeof(writecookie), 0, 0, writecookie_clear, 0, 0, "item", 0, 0, 0, writecookie_member };
const vb_class vb_cls_asp_session = { "ISessionObject", sizeof(sessobj), 0, 0, 0, 0, 0, "value", 0, 0, 0, session_member };
const vb_class vb_cls_asp_application = { "IApplicationObject", sizeof(vbobjh), 0, 0, 0, 0, 0, "value", 0, 0, 0, application_member };
const vb_class vb_cls_asp_server = { "IServer", sizeof(aspobj), 0, 0, aspobj_clear, 0, 0, 0, 0, 0, 0, server_member };
const vb_class vb_cls_browsertype = { "IBrowserType", sizeof(browserobj), 0, 0, browser_clear, 0, 0, 0, 0, 0, 0, browser_member };

/* ================================================================ the WebClass runtime
 * The class of a WebClass designer (compiler/lbvc/designers.py webclass_source) makes its WebClass object with
 * lb_webclass_new(Me, definition) and its WebItems with lb_item; the events go back to the class through its
 * lb_wcevent(item, event, a1, a2, a3). */
typedef struct wcobj wcobj;
typedef struct wiobj {
    vbobjh h;
    wcobj *wc;                                  /* (weak: the WebClass holds its items) */
    char *name, *tmpl, *prefix, *events;        /* events: ",form1,hyperlink3," (the designer's, lower case) */
    char *prefix0;                              /* the designer's TagPrefix: the runtime parses with it (VB6 oracle
                                                   page2-prefix: TagPrefix set at run time changes nothing there) */
    int rescan;
    vbobj props;                                /* Properties */
} wiobj;
enum { PH_IDLE, PH_BEGIN, PH_START, PH_RESPOND, PH_EVENT, PH_TAG, PH_END, PH_FATAL };
struct wcobj {
    vbobjh h;
    vbobj owner;                                /* the designer's object (weak: it holds us) */
    char *name, *nameinurl, *project, *aspfile;
    int state;                                  /* 1 wcNoState, 2 wcRetainInstance */
    wiobj **items; int nitems;
    vbobj server, application, session, request, response, browser;
    vbobj next;                                 /* NextItem */
    wstr urldata;
    int phase;
    wiobj *cur;
    int released;
    vb_i32 enum_; wstr esrc, edesc;             /* the Error object */
    char tdir[1024];                            /* the folder of the templates */
    int leak;
};
extern const vb_class vb_cls_webclass, vb_cls_webitem, vb_cls_wcerror;
static FILE *wc_trace_fp;
static void wct(const char *fmt, ...)
{
    static int checked;
    if (!checked) { checked = 1; const char *e = getenv("VBRT_WC_LOG"); if (e && *e) wc_trace_fp = fopen(e, "a"); }
    if (!wc_trace_fp) return;
    va_list ap; va_start(ap, fmt); vfprintf(wc_trace_fp, fmt, ap); va_end(ap);
    fputc('\n', wc_trace_fp); fflush(wc_trace_fp);
}

static void wi_clear(vbobj o)
{
    wiobj *w = (wiobj *)o;
    free(w->name); free(w->tmpl); free(w->prefix); free(w->events); free(w->prefix0);
    w->name = w->tmpl = w->prefix = w->events = w->prefix0 = 0;
    if (w->props) { vbobj p = w->props; w->props = 0; vb_orelease(p); }
}
static void wc_drop_request(wcobj *w)
{
    vbobj *f[] = { &w->server, &w->application, &w->session, &w->request, &w->response, &w->browser, &w->next };
    for (size_t i = 0; i < sizeof f / sizeof *f; i++) if (*f[i]) { vbobj o = *f[i]; *f[i] = 0; vb_orelease(o); }
}
static void wc_clear(vbobj o)
{
    wcobj *w = (wcobj *)o;
    wc_drop_request(w);
    for (int i = 0; i < w->nitems; i++) if (w->items[i]) { w->items[i]->wc = 0; vb_orelease((vbobj)w->items[i]); }
    free(w->items); w->items = 0; w->nitems = 0;
    free(w->name); free(w->nameinurl); free(w->project); free(w->aspfile);
    w->name = w->nameinurl = w->project = w->aspfile = 0;
    ws_free(&w->urldata); ws_free(&w->esrc); ws_free(&w->edesc);
}
static void raise_wc(vb_i32 n, const char *a1, const char *a2)
{
    static const struct { int n; const char *t; } T[] = {
        { 9000, "An internal exception has occurred" },
        { 9001, "TagPrefix must begin with an alphabetic or numeric character" },
        { 9002, "Specified TagPrefix value is too large" },
        { 9003, "Access to template, %1, denied" },
        { 9006, "Invalid path to HTML template, %1" },
        { 9007, "Cannot read HTML template" },
        { 9008, "URL contains invalid WebItem" },
        { 9010, "Corresponding close tag, </%1>, not found in %2" },
        { 9011, "Closing angle bracket '>' for tag, <%1> or </%1>, not found in %2" },
        { 9012, "Specified object is not a WebItem of this WebClass" },
        { 9013, "Cannot set NextItem to the current WebItem from its Respond event" },
        { 9014, "Property is read-only at runtime" },
        { 9016, "NextItem cannot be set from within this event" } };
    const char *t = "An unspecified error has occurred";
    for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (T[i].n == n) t = T[i].t;
    bbuf b = { 0 };
    for (const char *p = t; *p; p++) {
        if (p[0] == '%' && (p[1] == '1' || p[1] == '2')) { const char *a = p[1] == '1' ? a1 : a2; bb_puts(&b, a ? a : "(null)"); p++; }
        else bb_put(&b, p, 1);
    }
    vb_raise_full(n, vb_sfromutf8("WebClass Runtime"), vb_sfromutf8(b.p ? b.p : ""));
    bb_free(&b);
}
static wiobj *wc_find(wcobj *w, const vb_wchar *p, int n)
{
    for (int i = 0; i < w->nitems; i++) if (ws_ieqa(p, n, w->items[i]->name)) return w->items[i];
    return 0;
}
static int wi_has_event(wiobj *i, const vb_wchar *p, int n)
{
    if (!n || !i->events) return 0;
    char *e = lowdup(vb_stoutf8(vstr_w(p, n).u.s));
    char t[512]; snprintf(t, sizeof t, ",%s,", e);
    int r = strstr(i->events, t) != 0;
    free(e);
    return r;
}
/* an event of the designer's class: the Sub of the code (lb_wcevent), the arguments written back */
static void wc_fire(wcobj *w, const char *item, const char *ev, int n, vbvar *a)
{
    if (!w->owner) return;
    vbvar args[5] = { vstr_a(item), vstr_a(ev), n > 0 ? a[0] : vb_v_empty(), n > 1 ? a[1] : vb_v_empty(), n > 2 ? a[2] : vb_v_empty() };
    wct("event %s_%s", *item ? item : "WebClass", ev);
    vb_late_o(w->owner, "lb_wcevent", VBM_METHOD, 5, args);
    for (int i = 0; i < n && i < 3; i++) a[i] = args[i + 2];
}
static vbs wc_qs(wcobj *w, const char *key, int first)
{
    vbvar k = vstr_a(key);
    vbvar r = vb_late_o(w->request, "querystring", VBM_GET, 1, &k);
    if (vb_errpend) return vb_stmp(0);
    if (first && r.vt == VT_DISPATCH) {
        vb_i32 cnt = vb_v2l(vb_late(r, "count", VBM_GET, 0, 0));
        if (vb_errpend) return vb_stmp(0);
        if (cnt < 1) return vb_stmp(0);
        vbvar one = vb_v_l(1);
        return vb_v2s(vb_late(r, "item", VBM_GET, 1, &one));
    }
    if (r.vt == VT_EMPTY) return vb_stmp(0);
    return vb_v2s(r);
}
static void wc_write(wcobj *w, const vb_wchar *p, int n)
{
    if (n <= 0 || !w->response) return;
    vbvar s = vstr_w(p, n);
    vb_late_o(w->response, "write", VBM_METHOD, 1, &s);
}

/* ---------------------------------------------------------------- templates */
/* the text of a template outside its tags: the WCU of the URLs inside HTML tags gets URLData (Server.URLEncode) */
static void tpl_text(wcobj *w, wbuf *o, const vb_wchar *p, int n, int *inmark)
{
    for (int i = 0; i < n; i++) {
        vb_wchar c = p[i];
        if (!*inmark && c == '<') *inmark = 1;
        else if (*inmark && c == '>') *inmark = 0;
        if (*inmark && c == 'W' && i + 2 < n && p[i + 1] == 'C' && p[i + 2] == 'U' && i > 0 &&
            (p[i - 1] == '?' || p[i - 1] == '&' || p[i - 1] == ';')) {
            int j = i + 3;
            if (j < n && p[j] == '=') {
                j++;
                while (j < n && p[j] != '&' && p[j] != '"' && p[j] != '\'' && p[j] != '>' && p[j] != ' ' && p[j] != '\t' && p[j] != '\r' && p[j] != '\n') j++;
            } else if (j < n && ((p[j] < 128 && isalnum(p[j])) || p[j] == '_')) { wb_putc(o, c); continue; }
            wb_puta(o, "WCU=");
            enc_url(o, w->urldata.p, w->urldata.n);
            i = j - 1;
            continue;
        }
        wb_putc(o, c);
    }
}
static int tpl_find_ci(const vb_wchar *p, int n, int from, const vb_wchar *s, int sn)
{
    for (int i = from; i + sn <= n; i++) if (ws_ieq(p + i, sn, s, sn)) return i;
    return -1;
}
static void wi_write_template(wiobj *it, vbvar file)
{
    wcobj *w = it->wc;
    if (!w) { vb_raise(91); return; }
    char path[2048];
    const char *f = vb_ismissing(file) ? it->tmpl : vb_stoutf8(vb_v2s(file));
    if (vb_errpend) return;
    if (!f || !*f) { raise_wc(9006, 0, 0); return; }
    int abs = f[0] == '/' || f[0] == '\\' || (f[0] && f[1] == ':');
    if (abs) snprintf(path, sizeof path, "%s", f);
    else snprintf(path, sizeof path, "%s%s%s", w->tdir, *w->tdir ? SEP_STR : "", f);
    char disp[2048]; snprintf(disp, sizeof disp, "%s", path);
#ifndef _WIN32
    for (char *q = path; *q; q++) if (*q == '\\') *q = '/';
    vbos_ci_path(path);
#endif
    FILE *fp = fopen(path, "rb");
    if (!fp) { raise_wc(9006, disp, 0); return; }
    bbuf raw = { 0 }; char tmp[8192]; size_t r;
    while ((r = fread(tmp, 1, sizeof tmp, fp)) > 0) bb_put(&raw, tmp, r);
    fclose(fp);
    wstr t = dec_ansi(raw.p ? raw.p : "", raw.n);
    bb_free(&raw);
    wstr pre = ws_ascii(it->prefix0 ? it->prefix0 : "WC@");
    wbuf out = { 0 };
    int inmark = 0, at = 0, n = t.n;
    const vb_wchar *p = t.p;
    vb_wchar lt[256]; lt[0] = '<'; int ltn = 1 + (pre.n < 250 ? pre.n : 250);
    memcpy(lt + 1, pre.p, sizeof(vb_wchar) * (size_t)(ltn - 1));
    {                                           /* the whole template first: its errors before any of its text */
        int q = 0;
        for (;;) {
            int o = tpl_find_ci(p, n, q, lt, ltn);
            if (o < 0) break;
            int gt = o + 1;
            while (gt < n && p[gt] != '>') gt++;
            int ne = o + 1;
            while (ne < n && p[ne] != '>' && p[ne] != ' ' && p[ne] != '\t' && p[ne] != '\r' && p[ne] != '\n' && p[ne] != '/') ne++;
            char *tagname = strdup(vb_stoutf8(vstr_w(p + o + 1, ne - o - 1).u.s));
            if (gt >= n) { raise_wc(9011, tagname, disp); free(tagname); goto done; }
            vb_wchar cl[512]; int cln = 0;
            cl[cln++] = '<'; cl[cln++] = '/';
            for (int k = o + 1; k < ne && cln < 500; k++) cl[cln++] = p[k];
            cl[cln++] = '>';
            int c = tpl_find_ci(p, n, gt + 1, cl, cln);
            if (c < 0) { raise_wc(9010, tagname, disp); free(tagname); goto done; }
            free(tagname);
            q = c + cln;
        }
    }
    for (;;) {
        int o = tpl_find_ci(p, n, at, lt, ltn);
        if (o < 0) break;
        /* the text before the tag */
        tpl_text(w, &out, p + at, o - at, &inmark);
        wc_write(w, out.p, out.n); out.n = 0;
        if (vb_errpend) goto done;
        int gt = o + 1;
        while (gt < n && p[gt] != '>') gt++;
        int ne = o + 1;
        while (ne < n && p[ne] != '>' && p[ne] != ' ' && p[ne] != '\t' && p[ne] != '\r' && p[ne] != '\n' && p[ne] != '/') ne++;
        char *tagname = strdup(vb_stoutf8(vstr_w(p + o + 1, ne - o - 1).u.s));
        if (gt >= n) { raise_wc(9011, tagname, disp); free(tagname); goto done; }
        vb_wchar cl[512]; int cln = 0;
        cl[cln++] = '<'; cl[cln++] = '/';
        for (int k = o + 1; k < ne && cln < 500; k++) cl[cln++] = p[k];
        cl[cln++] = '>';
        int c = tpl_find_ci(p, n, gt + 1, cl, cln);
        if (c < 0) { raise_wc(9010, tagname, disp); free(tagname); goto done; }
        vbvar a[3] = { vstr_w(p + o + 1, ne - o - 1), vstr_w(p + gt + 1, c - gt - 1), vb_v_bool(0) };
        int save = w->phase;
        w->phase = PH_TAG;
        wc_fire(w, it->name, "processtag", 3, a);
        w->phase = save;
        if (vb_errpend) { free(tagname); goto done; }
        vbs contents = vb_v2s(a[1]);
        int send = vb_v2bool(a[2]) != 0;
        if (it->rescan && tpl_find_ci(contents.p, contents.len, 0, lt, ltn) >= 0) {
            /* VB6's runtime (mswcrun.dll SP6): a replacement with a tag of the prefix in it, with ReScanReplacements,
               gives that tag to ProcessTag, then fails with 9000 - and the WebClass is never released (VB6 oracle
               DEV-57 page2-rescan, page2-rescan2) */
            int io = tpl_find_ci(contents.p, contents.len, 0, lt, ltn);
            int ie = io + 1;
            while (ie < contents.len && contents.p[ie] != '>' && contents.p[ie] != ' ') ie++;
            int ig = ie; while (ig < contents.len && contents.p[ig] != '>') ig++;
            vb_wchar icl[512]; int icn = 0; icl[icn++] = '<'; icl[icn++] = '/';
            for (int k = io + 1; k < ie && icn < 500; k++) icl[icn++] = contents.p[k];
            icl[icn++] = '>';
            int ic = ig < contents.len ? tpl_find_ci(contents.p, contents.len, ig + 1, icl, icn) : -1;
            vbvar b[3] = { vstr_w(contents.p + io + 1, ie - io - 1),
                           ic >= 0 ? vstr_w(contents.p + ig + 1, ic - ig - 1) : vstr_a(""), vb_v_bool(0) };
            w->phase = PH_TAG;
            wc_fire(w, it->name, "processtag", 3, b);
            w->phase = save;
            if (!vb_errpend) { w->leak = 1; raise_wc(9000, 0, 0); }
            free(tagname);
            goto done;
        }
        if (send) wb_put(&out, p + o, gt + 1 - o);
        wb_put(&out, contents.p, contents.len);
        if (send) wb_put(&out, p + c, cln);
        wc_write(w, out.p, out.n); out.n = 0;
        free(tagname);
        if (vb_errpend) goto done;
        at = c + cln;
    }
    tpl_text(w, &out, p + at, n - at, &inmark);
    wc_write(w, out.p, out.n);
done:
    wb_free(&out); ws_free(&t); ws_free(&pre);
}

/* ---------------------------------------------------------------- the WebItem object */
static vbvar wi_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    wiobj *it = (wiobj *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!strcmp(name, "name")) {
        if (set) { vbs pr = vb_sfromutf8(it->wc && it->wc->project ? it->wc->project : ""); vb_raise_full(445, pr, vb_stmp(0)); return vb_v_empty(); }
        return vstr_a(it->name);
    }
    if (!strcmp(name, "tagprefix")) {
        if (set) {
            char *v = vb_stoutf8(vb_v2s(argv[argc - 1]));
            if (!isalnum((unsigned char)v[0])) { raise_wc(9001, 0, 0); return vb_v_empty(); }
            free(it->prefix); it->prefix = strdup(v);
            return vb_v_empty();
        }
        return vstr_a(it->prefix ? it->prefix : "WC@");
    }
    if (!strcmp(name, "rescanreplacements")) {
        if (set) { it->rescan = vb_v2bool(argv[argc - 1]) != 0; return vb_v_empty(); }
        return vb_v_bool(it->rescan ? -1 : 0);
    }
    if (!strcmp(name, "writetemplate")) { wi_write_template(it, argc ? argv[0] : vb_v_missing()); return vb_v_empty(); }
    if (!strcmp(name, "properties")) {
        if (!it->props) it->props = new_contents();
        return contents_item(it->props, kind, argc, argv);
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the Error object of FatalErrorResponse */
typedef struct { vbobjh h; vb_i32 n; wstr s, d; } wcerr;
static void wcerr_clear(vbobj o) { wcerr *e = (wcerr *)o; ws_free(&e->s); ws_free(&e->d); }
static vbvar wcerr_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    wcerr *e = (wcerr *)vb_oid(o);
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "number")) return vb_v_l(e->n);
    if (!strcmp(name, "source")) return vstr_w(e->s.p, e->s.n);
    if (!strcmp(name, "description")) return vstr_w(e->d.p, e->d.n);
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the WebClass object */
static void wc_urlfor(wcobj *w, wbuf *o, const char *item, vbvar ev)
{
    if (w->aspfile && *w->aspfile) wb_puta(o, w->aspfile);
    else { wb_puta(o, w->nameinurl ? w->nameinurl : w->name); wb_puta(o, ".ASP"); }
    wb_puta(o, "?WCI=");
    wbuf nm = { 0 }; wb_puta(&nm, item);
    enc_urlfor(o, nm.p, nm.n); wb_free(&nm);
    if (!vb_ismissing(ev) && ev.vt != VT_EMPTY) {
        vbs e = vb_v2s(ev);
        if (e.len) { wb_puta(o, "&WCE="); enc_urlfor(o, e.p, e.len); }
    }
    if (w->urldata.n) { wb_puta(o, "&WCU="); enc_urlfor(o, w->urldata.p, w->urldata.n); }
}
static vbvar wc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    wcobj *w = (wcobj *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    vbs proj = vb_sfromutf8(w->project ? w->project : "");
    *found = 1;
    vbobj *intr = !strcmp(name, "request") ? &w->request : !strcmp(name, "response") ? &w->response :
                  !strcmp(name, "session") ? &w->session : !strcmp(name, "application") ? &w->application :
                  !strcmp(name, "server") ? &w->server : 0;
    if (intr) {
        if (!*intr) { vb_raise(91); return vb_v_empty(); }
        if (argc) return vb_late_o(*intr, "", kind, argc, argv);
        return retobj(*intr);
    }
    if (!strcmp(name, "browsertype")) {
        if (!w->request) { vb_raise(91); return vb_v_empty(); }
        if (!w->browser) { w->browser = browser_new(w->request); vb_oaddref(w->browser); }
        return retobj(w->browser);
    }
    if (!strcmp(name, "nextitem")) {
        if (!set) return w->next ? retobj(w->next) : vb_v_obj(0);
        vbobj x = argv[argc - 1].vt == VT_DISPATCH ? argv[argc - 1].u.o : 0;
        if (x) {
            x = vb_oid(x);
            if (x->cls != &vb_cls_webitem || ((wiobj *)x)->wc != w) { raise_wc(9012, 0, 0); return vb_v_empty(); }
        }
        if (w->phase == PH_END) { vb_raise_full(40040, proj, vb_stmp(0)); return vb_v_empty(); }
        if (w->phase == PH_TAG || w->phase == PH_FATAL) { raise_wc(9016, 0, 0); return vb_v_empty(); }
        if (x && w->phase == PH_RESPOND && (wiobj *)x == w->cur) { raise_wc(9013, 0, 0); return vb_v_empty(); }
        if (x) vb_oaddref(x);
        if (w->next) vb_orelease(w->next);
        w->next = x;
        return vb_v_empty();
    }
    if (!strcmp(name, "urldata")) {
        if (set) { ws_free(&w->urldata); w->urldata = ws_vbs(vb_v2s(argv[argc - 1])); return vb_v_empty(); }
        return vstr_w(w->urldata.p, w->urldata.n);
    }
    if (!strcmp(name, "statemanagement")) {
        if (set) { raise_wc(9014, 0, 0); return vb_v_empty(); }
        return vb_v_l(w->state);
    }
    if (!strcmp(name, "name")) {
        if (set) { raise_wc(9014, 0, 0); return vb_v_empty(); }
        return vstr_a(w->name);
    }
    if (!strcmp(name, "nameinurl")) { vb_raise_full(445, proj, vb_stmp(0)); return vb_v_empty(); }   /* (VB6: E_NOTIMPL at run time) */
    if (!strcmp(name, "urlfor")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        const char *item;
        vbvar it = argv[0];
        if (it.vt == VT_DISPATCH) {
            vbobj x = it.u.o ? vb_oid(it.u.o) : 0;
            if (!x || x->cls != &vb_cls_webitem || ((wiobj *)x)->wc != w) { raise_wc(9012, 0, 0); return vb_v_empty(); }
            item = ((wiobj *)x)->name;
        } else item = vb_stoutf8(vb_v2s(it));
        if (vb_errpend) return vb_v_empty();
        wbuf b = { 0 };
        wc_urlfor(w, &b, item, argc > 1 ? argv[1] : vb_v_missing());
        vbvar r = vb_v_s(wb_vbs(&b)); wb_free(&b);
        return r;
    }
    if (!strcmp(name, "releaseinstance")) { w->released = 1; return vb_v_empty(); }
    if (!strcmp(name, "trace")) {
        char *s = argc ? vb_stoutf8(vb_v2s(argv[0])) : "";
        wct("Trace %s", s);
        if (getenv("LINBASIC_WC_TRACE")) fprintf(stderr, "%s\n", s);
        return vb_v_empty();
    }
    if (!strcmp(name, "error")) {
        vbobj e = vb_onew(&vb_cls_wcerror);
        ((wcerr *)e)->n = w->enum_; ((wcerr *)e)->s = ws_make(w->esrc.p, w->esrc.n); ((wcerr *)e)->d = ws_make(w->edesc.p, w->edesc.n);
        return retobj(e);
    }
    if (!strcmp(name, "lb_item")) {             /* the designer's class: its WebItem objects */
        char *n = argc ? vb_stoutf8(vb_v2s(argv[0])) : "";
        for (int i = 0; i < w->nitems; i++) if (!strcasecmp(w->items[i]->name, n)) return retobj((vbobj)w->items[i]);
        return vb_v_obj(0);
    }
    if (!strcmp(name, "lb_close")) { w->owner = 0; wc_drop_request(w); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}
/* lb_webclass_new(Me, definition): "W|name|nameinurl|state|project|aspfile" then "I|name|template|prefix|rescan|events"
   lines (\n between them) */
vbobj vb_webclass_new(vbobj owner, vbs def)
{
    vbobj o = vb_onew(&vb_cls_webclass);
    wcobj *w = (wcobj *)o;
    w->owner = owner;
    char *d = strdup(vb_stoutf8(def));
    for (char *line = strtok(d, "\n"); line; line = strtok(0, "\n")) {
        char *f[8] = { 0 }; int nf = 0;
        for (char *p = line; nf < 8;) {
            f[nf++] = p;
            char *bar = strchr(p, '|');
            if (!bar) break;
            *bar = 0; p = bar + 1;
        }
        if (f[0][0] == 'W' && nf >= 6) {
            w->name = strdup(f[1]); w->nameinurl = strdup(*f[2] ? f[2] : f[1]); w->state = atoi(f[3]);
            w->project = strdup(f[4]); w->aspfile = strdup(f[5]);
        } else if (f[0][0] == 'I' && nf >= 6) {
            wiobj *it = (wiobj *)vb_onew(&vb_cls_webitem);
            it->wc = w; it->name = strdup(f[1]); it->tmpl = strdup(f[2]); it->prefix = strdup(*f[3] ? f[3] : "WC@");
            it->prefix0 = strdup(it->prefix);
            it->rescan = atoi(f[4]) != 0;
            char ev[4096]; snprintf(ev, sizeof ev, ",%s,", f[5]);
            it->events = lowdup(ev);
            vb_oaddref((vbobj)it);
            w->items = (wiobj **)realloc(w->items, sizeof(wiobj *) * (size_t)(w->nitems + 1));
            w->items[w->nitems++] = it;
        }
    }
    free(d);
    if (!w->name) w->name = strdup(""), w->nameinurl = strdup(""), w->project = strdup(""), w->aspfile = strdup("");
    wct("WebClass %s (%d items)", w->name, w->nitems);
    return o;
}

/* ---------------------------------------------------------------- a request */
typedef struct wcres { vb_i32 hr; int info; wstr src, desc; int leak; } wcres;
static vb_i32 hr_of(vb_i32 n) { return (n > 0 && n < 65536) ? (vb_i32)(0x800A0000u | (vb_u32)n) : n; }
static int wc_take_error(vb_i32 *num, wstr *src, wstr *desc)
{
    if (!vb_errpend) return 0;
    extern void vb_err_pending_parts(vb_i32 *num, vbs *src, vbs *desc);
    vbs s, d;
    vb_err_pending_parts(num, &s, &d);
    vb_err_clear_pending();
    *src = ws_vbs(s); *desc = ws_vbs(d);
    return 1;
}
/* the folder of the templates: the folder of the .asp (PATH_TRANSLATED) */
static void wc_tdir(wcobj *w)
{
    vbvar k = vstr_a("PATH_TRANSLATED");
    vbvar r = vb_late_o(w->request, "servervariables", VBM_GET, 1, &k);
    if (vb_errpend) { vb_err_clear_pending(); return; }
    char *p = vb_stoutf8(vb_v2s(r));
    if (vb_errpend) { vb_err_clear_pending(); return; }
    snprintf(w->tdir, sizeof w->tdir, "%s", p);
    char *s1 = strrchr(w->tdir, '/'), *s2 = strrchr(w->tdir, '\\');
    char *s = s1 > s2 ? s1 : s2;
    if (s) *s = 0; else w->tdir[0] = 0;
}
static void wc_respond_chain(wcobj *w)
{
    while (w->next && !vb_errpend) {
        wiobj *x = (wiobj *)w->next; w->next = 0;
        w->cur = x;
        w->phase = PH_RESPOND;
        wc_fire(w, x->name, "respond", 0, 0);
        vb_orelease((vbobj)x);
    }
}
static void wc_process(wcobj *w, vbobj srv, vbobj app, vbobj ses, vbobj req, vbobj resp, wcres *res)
{
    memset(res, 0, sizeof *res);
    vb_oaddref(srv); vb_oaddref(app); if (ses) vb_oaddref(ses); vb_oaddref(req); vb_oaddref(resp);
    wc_drop_request(w);
    w->server = srv; w->application = app; w->session = ses; w->request = req; w->response = resp;
    w->released = 0; w->cur = 0; w->leak = 0;
    ws_free(&w->urldata);
    wc_tdir(w);
    vb_i32 save = vb_errpend; vb_errpend = 0;
    vbs u = wc_qs(w, "WCU", 1);
    w->urldata = ws_vbs(u);
    vb_err_clear_pending();
    w->phase = PH_BEGIN;
    wc_fire(w, "", "beginrequest", 0, 0);
    if (!vb_errpend) {
        if (w->next) wc_respond_chain(w);
        else {
            vbs wci = wc_qs(w, "WCI", 1);
            if (!vb_errpend && !wci.len) {
                w->phase = PH_START;
                wc_fire(w, "", "start", 0, 0);
                if (!vb_errpend) wc_respond_chain(w);
            } else if (!vb_errpend) {
                wiobj *it = wc_find(w, wci.p, wci.len);
                if (!it) raise_wc(9008, 0, 0);
                else {
                    vbs wce = wc_qs(w, "WCE", 1);
                    if (!vb_errpend && !wce.len) {
                        vb_oaddref((vbobj)it);
                        w->next = (vbobj)it;
                        wc_respond_chain(w);
                    } else if (!vb_errpend) {
                        w->phase = PH_EVENT; w->cur = it;
                        if (wi_has_event(it, wce.p, wce.len)) wc_fire(w, it->name, vb_stoutf8(wce), 0, 0);
                        else { vbvar a = vb_v_s(wce); wc_fire(w, it->name, "userevent", 1, &a); }
                        if (!vb_errpend) wc_respond_chain(w);
                    }
                }
            }
        }
    }
    if (vb_errpend) {                           /* FatalErrorResponse: the Error object, SendDefault */
        vb_i32 n; wstr s, d;
        wc_take_error(&n, &s, &d);
        vb_i32 hr = hr_of(n);
        ws_free(&w->esrc); ws_free(&w->edesc);
        w->enum_ = hr & 0xFFFF; w->esrc = s; w->edesc = d;
        w->phase = PH_FATAL;
        vbvar a = vb_v_bool(-1);
        wc_fire(w, "", "fatalerrorresponse", 1, &a);
        if (vb_errpend) { vb_i32 n2; wstr s2, d2; wc_take_error(&n2, &s2, &d2); ws_free(&s2); ws_free(&d2); }
        if (vb_v2bool(a)) res->hr = hr;
        res->leak = w->leak;
    } else {
        w->phase = PH_END;
        wc_fire(w, "", "endrequest", 0, 0);
        if (vb_errpend) {                       /* (an error of EndRequest goes to ASP with its source) */
            vb_i32 n; wc_take_error(&n, &res->src, &res->desc);
            res->hr = hr_of(n); res->info = 1;
        }
    }
    if (w->released && w->session && w->state == 2) {   /* ReleaseInstance under IIS: the Session lets it go */
        char key[512]; snprintf(key, sizeof key, "~WC~%s.%s", w->project, w->name);
        vbvar k = vstr_a(key);
        vbvar c = vb_late_o(w->session, "contents", VBM_GET, 0, 0);
        if (!vb_errpend && c.vt == VT_DISPATCH) vb_late(c, "remove", VBM_METHOD, 1, &k);
        vb_err_clear_pending();
    }
    w->phase = PH_IDLE; w->cur = 0;
    wc_drop_request(w);
    vb_errpend = save;
}
/* the WebClass object of an object of a designer's class (its lb_inner) */
static wcobj *wc_of(vbobj o)
{
    if (!o) return 0;
    vbobj x = vb_oid(o);
    if (x->cls == &vb_cls_webclass) return (wcobj *)x;
    vbvar r = vb_late_o(o, "lb_inner", VBM_GET, 0, 0);
    if (vb_errpend) { vb_err_clear_pending(); return 0; }
    if (r.vt != VT_DISPATCH || !r.u.o) return 0;
    x = vb_oid(r.u.o);
    return x->cls == &vb_cls_webclass ? (wcobj *)x : 0;
}
/* IProcessWebClass::Process (wcsrv.c): the objects of IIS; S_OK or the error for ASP (its source and text when
   it has them: errinfo) */
vb_i32 vb_wc_process_com(vbobj o, vbobj srv, vbobj app, vbobj ses, vbobj req, vbobj resp, vbs *src, vbs *desc, int *info, int *leak)
{
    wcobj *w = wc_of(o);
    if (!w) return (vb_i32)0x80004005;
    wcres r;
    vb_i32 m = vb_mark();
    if (w->state == 2 && ses && !w->released) {   /* wcRetainInstance: the WebClass keeps itself in the Session, where
                                                   the manager's ProcessRetainInstanceWebClass looks for it (its
                                                   second argument, "~WC~Project.WebClass") - IIS + VB6, cap/iis7 */
        char key[512]; snprintf(key, sizeof key, "~WC~%s.%s", w->project, w->name);
        vbvar args[2] = { vstr_a(key), vb_v_obj(o) };
        vbvar c = vb_late_o(ses, "contents", VBM_GET, 0, 0);
        if (!vb_errpend && c.vt == VT_DISPATCH) vb_late(c, "item", VBM_SET, 2, args);
        vb_err_clear_pending();
    }
    wc_process(w, srv, app, ses, req, resp, &r);
    vb_release(m);
    *info = r.info; *leak = r.leak;
    if (r.info) { *src = vb_scopy(ws_tmp(r.src)); *desc = vb_scopy(ws_tmp(r.desc)); }
    ws_free(&r.src); ws_free(&r.desc);
    return r.hr;
}

const vb_class vb_cls_webclass = { "WebClass", sizeof(wcobj), 0, 0, wc_clear, 0, 0, 0, 0, 0, 0, wc_member };
const vb_class vb_cls_webitem = { "WebItem", sizeof(wiobj), 0, 0, wi_clear, 0, 0, 0, 0, 0, 0, wi_member };
const vb_class vb_cls_wcerror = { "WebClassError", sizeof(wcerr), 0, 0, wcerr_clear, 0, 0, "number", 0, 0, 0, wcerr_member };

/* ================================================================ the server
 * The program lbvc makes of an IIS Application project (Linux; for Windows with --webserver): its Sub Main is
 * LbWebClass_Serve(factory) - the factory makes the WebClasses by name. Options (the program's command line):
 *   -p PORT        HTTP on PORT (default 8080), -b ADDRESS (default 127.0.0.1; 0.0.0.0: every interface)
 *   -r FOLDER      the folder of the application: the .asp files, the templates, the other files (default: the
 *                  folder of the program)
 *   -a /PATH       the virtual path of the application (default "/": http://host:port/WebClass1.ASP; -a /myapp:
 *                  http://host:port/myapp/WebClass1.ASP, as IIS's virtual directory)
 *   -f [SOCKET]    FastCGI instead of HTTP: on the Unix socket or host:port SOCKET, or on the socket the web
 *                  server gave (FCGI_LISTENSOCK_FILENO, stdin) when there is none
 *   -n COUNT       end after COUNT requests (tests); -q quiet
 * A request of a .asp runs it as ASP runs the .asp of VB6's Make (Response.Buffer, Response.Expires,
 * Server.ScriptTimeout, then the WebClassManager's ProcessNoStateWebClass / ProcessRetainInstanceWebClass); a .asp of
 * a WebClass that is not there yet (no Make) is NameInURL.ASP; the other files are sent as they are. */
typedef struct asprun { char progid[256], sessname[256]; int retain, line, buffer, expires_set, expires; } asprun;
static vbobj wc_factory;
static char srv_root[1024], srv_app[512];
static int srv_quiet;

static int asp_parse(const char *file, asprun *r)
{
    memset(r, 0, sizeof *r);
    FILE *fp = fopen(file, "rb");
    if (!fp) return 0;
    char line[4096]; int ln = 0, found = 0;
    while (fgets(line, sizeof line, fp)) {
        ln++;
        char *p = line; while (*p == ' ' || *p == '\t') p++;
        if (!strncasecmp(p, "Response.Buffer", 15)) { char *e = strchr(p, '='); if (e) r->buffer = strncasecmp(e + 1 + strspn(e + 1, " "), "true", 4) == 0 ? 1 : 2; }
        if (!strncasecmp(p, "Response.Expires", 16) && p[16] != 'A' && p[16] != 'a') { char *e = strchr(p, '='); if (e) { r->expires = atoi(e + 1); r->expires_set = 1; } }
        char *m = strstr(p, "ProcessNoStateWebClass");
        char *m2 = strstr(p, "ProcessRetainInstanceWebClass");
        if ((m || m2) && !found) {
            found = 1; r->line = ln; r->retain = m2 != 0;
            char *q = strchr(m2 ? m2 : m, '"');
            if (q) { char *e = strchr(q + 1, '"'); if (e) snprintf(r->progid, sizeof r->progid, "%.*s", (int)(e - q - 1), q + 1); }
            if (r->retain) {                    /* the second argument, maybe on the next line */
                char *rest = q ? strchr(q + 1, '"') : 0;
                char *q2 = rest ? strchr(rest + 1, '"') : 0;
                if (!q2 && fgets(line, sizeof line, fp)) { ln++; q2 = strchr(line, '"'); }
                if (q2) { char *e = strchr(q2 + 1, '"'); if (e) snprintf(r->sessname, sizeof r->sessname, "%.*s", (int)(e - q2 - 1), q2 + 1); }
            }
        }
    }
    fclose(fp);
    return found;
}
static const int vbs_errs[] = { 5, 6, 7, 9, 10, 11, 13, 14, 17, 28, 35, 48, 51, 52, 53, 54, 55, 57, 58, 61, 62, 67, 68, 70, 71, 74,
    75, 76, 91, 92, 93, 94, 322, 424, 429, 430, 432, 438, 440, 445, 446, 447, 448, 449, 450, 451, 453, 455, 457, 458, 462, 481, 0 };
/* the page of ASP for an error of the script (IIS with scriptErrorSentToBrowser, the VB6 era's default) */
static void asp_error_page(aspctx *c, vb_i32 hr, int info, const wstr *src, const wstr *desc, int line)
{
    char t[512];
    wbuf b = { 0 };
    wb_puta(&b, " <font face=\"Arial\" size=2>");
    const char *vsrc = 0, *vdesc = 0;
    if (!info && ((vb_u32)hr & 0xFFFF0000u) == 0x800A0000u) {
        int n = hr & 0xFFFF, known = 0;
        for (int i = 0; vbs_errs[i]; i++) if (vbs_errs[i] == n) known = 1;
        vsrc = "Microsoft VBScript runtime ";
        vdesc = known ? vb_errtext(n) : "Unknown runtime error";
    }
    if (info || vsrc) {
        wb_puta(&b, "\n<p>");
        if (info) wb_put(&b, src->p, src->n); else wb_puta(&b, vsrc);
        wb_puta(&b, "</font> <font face=\"Arial\" size=2>");
    }
    snprintf(t, sizeof t, "error '%08x'</font>\n<p>\n", (unsigned)hr);
    wb_puta(&b, t);
    if (info || vdesc) {
        wb_puta(&b, "<font face=\"Arial\" size=2>");
        if (info) wb_put(&b, desc->p, desc->n); else wb_puta(&b, vdesc);
        wb_puta(&b, "</font>\n<p>\n");
    }
    snprintf(t, sizeof t, "<font face=\"Arial\" size=2>%s</font><font face=\"Arial\" size=2>, line %d</font> ", c->path, line);
    wb_puta(&b, t);
    snprintf(c->status, sizeof c->status, "500 Internal Server Error");
    resp_write(c, wb_vbs(&b));
    wb_free(&b);
}
static vbobj wc_create(const char *progid)
{
    const char *dot = strrchr(progid, '.');
    vbvar n = vstr_a(dot ? dot + 1 : progid);
    vbvar r = vb_late_o(wc_factory, "create", VBM_METHOD, 1, &n);
    if (vb_errpend || r.vt != VT_DISPATCH || !r.u.o) return 0;
    vbobj o = r.u.o;
    vb_oaddref(o);
    return o;
}
/* a request of a .asp of a WebClass */
static void serve_asp(aspctx *c, asprun *a)
{
    vb_i32 m = vb_mark();
    if (a->buffer) c->buffer = a->buffer == 1;
    if (a->expires_set) { c->expires = a->expires; c->expires_set = 1; }
    c->sess = session_find(c, 1);
    vbobj req = new_aspobj(&vb_cls_asp_request, c), resp = new_aspobj(&vb_cls_asp_response, c);
    vbobj srv = new_aspobj(&vb_cls_asp_server, c);
    vbobj ses = onew_owned(&vb_cls_asp_session); ((sessobj *)ses)->s = c->sess;
    vbobj app = onew_owned(&vb_cls_asp_application);
    vbobj o = 0;
    char key[600];
    snprintf(key, sizeof key, "%s", *a->sessname ? a->sessname : a->progid);
    if (a->retain) {                            /* the WebClass kept in the Session */
        vbvar k = vstr_a(key);
        vbvar ex = vb_late_o(c->sess->contents, "exists", VBM_METHOD, 1, &k);
        if (vb_v2bool(ex)) { vbvar x = vb_late_o(c->sess->contents, "item", VBM_GET, 1, &k); if (x.vt == VT_DISPATCH && x.u.o) { o = x.u.o; vb_oaddref(o); } }
    }
    vb_i32 hr = 0; int info = 0; wstr src = { 0 }, desc = { 0 };
    if (!o) {
        o = wc_create(a->progid);
        if (!o) {                               /* Server.CreateObject failed: 800a01ad */
            vb_err_clear_pending();
            hr = (vb_i32)0x800A01ADu;
        } else if (a->retain) {
            vbvar k = vstr_a(key), v = vb_v_obj(o);
            vbvar args[2] = { k, v };
            vb_late_o(c->sess->contents, "item", VBM_SET, 2, args);
        }
    }
    if (o) {
        wcobj *w = wc_of(o);
        if (!w) hr = (vb_i32)0x80004005;
        else {
            wcres r;
            wc_process(w, srv, app, ses, req, resp, &r);
            hr = r.hr; info = r.info; src = r.src; desc = r.desc;
            if (r.leak) vb_oaddref(o);          /* (VB6's runtime never releases it: its Terminate does not run) */
            if (a->retain && w->released) {
                vbvar k = vstr_a(key);
                vb_late_o(c->sess->contents, "remove", VBM_METHOD, 1, &k);
                vb_err_clear_pending();
            }
        }
    }
    if (hr) asp_error_page(c, hr, info, &src, &desc, a->line);
    ws_free(&src); ws_free(&desc);
    vb_orelease(req); vb_orelease(resp); vb_orelease(srv); vb_orelease(ses); vb_orelease(app);
    if (o) vb_orelease(o);                      /* wcNoState: Terminate now */
    vb_err_clear_pending();
    vb_release(m);
}
static const char *mime_of(const char *f)
{
    const char *e = strrchr(f, '.');
    if (!e) return "application/octet-stream";
    static const char *map[][2] = { { ".htm", "text/html" }, { ".html", "text/html" }, { ".gif", "image/gif" },
        { ".jpg", "image/jpeg" }, { ".jpeg", "image/jpeg" }, { ".png", "image/png" }, { ".css", "text/css" },
        { ".js", "application/x-javascript" }, { ".txt", "text/plain" }, { ".xml", "text/xml" }, { ".ico", "image/x-icon" },
        { ".bmp", "image/bmp" }, { ".svg", "image/svg+xml" }, { ".pdf", "application/pdf" }, { ".zip", "application/x-zip-compressed" } };
    for (size_t i = 0; i < sizeof map / sizeof *map; i++) if (!strcasecmp(e, map[i][0])) return map[i][1];
    return "application/octet-stream";
}
static void send_simple(aspctx *c, const char *status, const char *ctype, const char *body, size_t n)
{
    snprintf(c->status, sizeof c->status, "%s", status);
    snprintf(c->ctype, sizeof c->ctype, "%s", ctype);
    bb_put(&c->out, body, n);
}
/* a request: the file under the application's folder */
static void route(aspctx *c)
{
    const char *p = c->path;
    size_t al = strlen(c->app);
    if (al && strncasecmp(p, c->app, al)) { send_simple(c, "404 Not Found", "text/html", "<h1>404 - Not Found</h1>", 24); return; }
    p += al;
    while (*p == '/') p++;
    char rel[1024]; wstr dec = dec_url(p, strlen(p));
    snprintf(rel, sizeof rel, "%s", vb_stoutf8(ws_tmp(dec)));
    ws_free(&dec);
    if (strstr(rel, "..")) { send_simple(c, "403 Forbidden", "text/html", "<h1>403 - Forbidden</h1>", 24); return; }
    if (!*rel) {                                /* the default documents */
        static const char *dd[] = { "Default.htm", "Default.asp", "index.htm", "index.html", "default.aspx" };
        for (size_t i = 0; i < sizeof dd / sizeof *dd; i++) {
            char f[2048]; snprintf(f, sizeof f, "%s/%s", c->root, dd[i]);
#ifndef _WIN32
            vbos_ci_path(f);
#endif
            FILE *fp = fopen(f, "rb"); if (fp) { fclose(fp); snprintf(rel, sizeof rel, "%s", dd[i]); break; }
        }
    }
    snprintf(c->phys, sizeof c->phys, "%s%s%s", c->root, SEP_STR, rel);
#ifdef _WIN32
    for (char *q = c->phys; *q; q++) if (*q == '/') *q = '\\';
#else
    vbos_ci_path(c->phys);
#endif
    const char *ext = strrchr(rel, '.');
    if (ext && !strcasecmp(ext, ".asp")) {
        asprun a;
        if (asp_parse(c->phys, &a)) { serve_asp(c, &a); return; }
        /* no .asp yet: NameInURL.ASP of a WebClass of the program */
        char base[512]; snprintf(base, sizeof base, "%.*s", (int)(ext - rel), rel);
        char *sl = strrchr(base, '/');
        vbvar nm = vstr_a(sl ? sl + 1 : base);
        vbvar r = vb_late_o(wc_factory, "progid", VBM_METHOD, 1, &nm);
        if (!vb_errpend && r.vt == VT_BSTR && r.u.s.len) {
            memset(&a, 0, sizeof a);
            snprintf(a.progid, sizeof a.progid, "%s", vb_stoutf8(r.u.s));
            vbvar st = vb_late_o(wc_factory, "state", VBM_METHOD, 1, &nm);
            a.retain = vb_v2l(st) == 2;
            if (a.retain) snprintf(a.sessname, sizeof a.sessname, "~WC~%s", a.progid);
            a.line = 13; a.buffer = 1; a.expires_set = 1; a.expires = 0;
            serve_asp(c, &a);
            return;
        }
        vb_err_clear_pending();
    }
    FILE *fp = fopen(c->phys, "rb");
    if (!fp) { send_simple(c, "404 Not Found", "text/html", "<h1>404 - File or directory not found.</h1>", 43); return; }
    char tmp[8192]; size_t r;
    snprintf(c->status, sizeof c->status, "200 OK");
    snprintf(c->ctype, sizeof c->ctype, "%s", mime_of(rel));
    snprintf(c->cachecontrol, sizeof c->cachecontrol, "%s", "public");
    while ((r = fread(tmp, 1, sizeof tmp, fp)) > 0) bb_put(&c->out, tmp, r);
    fclose(fp);
}
static aspctx *ctx_new(void)
{
    aspctx *c = (aspctx *)calloc(1, sizeof *c);
    c->refs = 1; c->buffer = 1;
    snprintf(c->status, sizeof c->status, "200 OK");
    snprintf(c->ctype, sizeof c->ctype, "text/html");
    snprintf(c->app, sizeof c->app, "%s", srv_app);
    snprintf(c->root, sizeof c->root, "%s", srv_root);
    snprintf(c->proto, sizeof c->proto, "HTTP/1.1");
    return c;
}
static void ctx_target(aspctx *c, const char *target)
{
    const char *q = strchr(target, '?');
    size_t n = q ? (size_t)(q - target) : strlen(target);
    c->path = (char *)malloc(n + 1); memcpy(c->path, target, n); c->path[n] = 0;
    c->query = strdup(q ? q + 1 : "");
}

/* ---------------------------------------------------------------- HTTP */
/* the bytes of the request the master already read (Phase 57b): a worker reads them first */
static const char *pre_p; static size_t pre_n;
static int srecv(wsock s, char *b, int n)
{
    if (pre_n) {
        int k = (int)(pre_n < (size_t)n ? pre_n : (size_t)n);
        memcpy(b, pre_p, (size_t)k); pre_p += k; pre_n -= (size_t)k;
        return k;
    }
    return (int)recv(s, b, n, 0);
}
static int sock_send(wsock s, const char *p, size_t n)
{
    while (n) {
#ifdef _WIN32
        int k = send(s, p, (int)n, 0);
#else
        ssize_t k = send(s, p, n, MSG_NOSIGNAL);
#endif
        if (k <= 0) return -1;
        p += k; n -= (size_t)k;
    }
    return 0;
}
static int http_send(aspctx *c, const char *p, size_t n) { return sock_send(*(wsock *)c->tr, p, n); }
static int ctx_fcgi(aspctx *c) { return c->send != http_send; }
static void http_one(wsock s, const char *remote, int lport)
{
    bbuf in = { 0 };
    char tmp[8192];
    size_t hend = 0;
    for (;;) {                                  /* the head */
        int k = srecv(s, tmp, sizeof tmp);
        if (k <= 0) { bb_free(&in); return; }
        bb_put(&in, tmp, (size_t)k);
        char *e = strstr(in.p, "\r\n\r\n");
        if (e) { hend = (size_t)(e - in.p) + 4; break; }
        if (in.n > 1 << 20) { bb_free(&in); return; }
    }
    aspctx *c = ctx_new();
    c->send = http_send; c->tr = &s; c->lport = lport;
    char *line = in.p, *eol = strstr(line, "\r\n");
    *eol = 0;
    char target[4096] = "/";
    sscanf(line, "%15s %4095s %15s", c->method, target, c->proto);
    ctx_target(c, target);
    long clen = 0;
    for (char *h = eol + 2; h < in.p + hend - 2;) {
        char *e = strstr(h, "\r\n"); if (!e) break; *e = 0;
        char *colon = strchr(h, ':');
        if (colon) {
            *colon = 0;
            const char *v = colon + 1; while (*v == ' ' || *v == '\t') v++;
            kvl_add(&c->headers, ws_ascii(h), dec_ansi(v, strlen(v)));
            if (!strcasecmp(h, "Content-Length")) clen = atol(v);
        }
        h = e + 2;
    }
    if (clen > 0 && clen < (64 << 20)) {        /* the body */
        bbuf body = { 0 };
        bb_put(&body, in.p + hend, in.n - hend);
        while ((long)body.n < clen) {
            int k = srecv(s, tmp, sizeof tmp);
            if (k <= 0) break;
            bb_put(&body, tmp, (size_t)k);
        }
        c->body = body.p; c->blen = body.n > (size_t)clen ? (size_t)clen : body.n;
    }
    bb_free(&in);
    snprintf(c->remote, sizeof c->remote, "%s", remote);
    struct sockaddr_storage me; socklen_t ml = sizeof me;
    if (!getsockname(s, (struct sockaddr *)&me, &ml) && me.ss_family == AF_INET)
        inet_ntop(AF_INET, &((struct sockaddr_in *)&me)->sin_addr, c->local, sizeof c->local);
    route(c);
    resp_finish(c);
    if (!srv_quiet) fprintf(stderr, "%s %s%s%s -> %s\n", c->method, c->path, *c->query ? "?" : "", c->query, c->status);
    ctx_release(c);
}

/* ---------------------------------------------------------------- FastCGI (responder) */
typedef struct { wsock s; int id; } fcgi_tr;
static int fcgi_record(wsock s, int type, int id, const char *p, size_t n)
{
    do {
        size_t k = n > 65535 ? 65535 : n;
        unsigned char h[8] = { 1, (unsigned char)type, (unsigned char)(id >> 8), (unsigned char)id,
                               (unsigned char)(k >> 8), (unsigned char)k, 0, 0 };
        if (sock_send(s, (const char *)h, 8) || (k && sock_send(s, p, k))) return -1;
        p += k; n -= k;
    } while (n);
    return 0;
}
static int fcgi_send(aspctx *c, const char *p, size_t n)
{
    fcgi_tr *t = (fcgi_tr *)c->tr;
    return n ? fcgi_record(t->s, 6, t->id, p, n) : 0;   /* FCGI_STDOUT */
}
static int recv_all(wsock s, unsigned char *b, size_t n)
{
    while (n) { int k = srecv(s, (char *)b, (int)n); if (k <= 0) return -1; b += k; n -= (size_t)k; }
    return 0;
}
static void fcgi_conn(wsock s)
{
    bbuf params = { 0 }, body = { 0 };
    int id = 0, keep = 0, have_params = 0;
    for (;;) {
        unsigned char h[8];
        if (recv_all(s, h, 8)) break;
        int type = h[1], rid = h[2] << 8 | h[3], len = h[4] << 8 | h[5], pad = h[6];
        unsigned char *d = (unsigned char *)malloc((size_t)len + pad + 1);
        if (recv_all(s, d, (size_t)len + pad)) { free(d); break; }
        if (type == 1) { id = rid; keep = len >= 3 && (d[2] & 1); params.n = 0; body.n = 0; have_params = 0; }   /* BEGIN_REQUEST */
        else if (type == 4) { if (len) bb_put(&params, d, (size_t)len); else have_params = 1; }                  /* PARAMS */
        else if (type == 5 && len) bb_put(&body, d, (size_t)len);                                                /* STDIN */
        else if (type == 9) {                   /* GET_VALUES */
            static const char v[] = "\x0e\x01" "FCGI_MPXS_CONNS" "0";
            fcgi_record(s, 10, 0, v, sizeof v - 1);
        }
        if (type == 5 && !len && have_params) {
            aspctx *c = ctx_new();
            fcgi_tr t = { s, id };
            c->send = fcgi_send; c->tr = &t;
            char script[2048] = "", uri[4096] = "", sfile[2048] = "";
            for (size_t i = 0; i < params.n;) {  /* the name-value pairs */
                unsigned char *q = (unsigned char *)params.p + i;
                size_t nl = q[0] & 0x80 ? ((size_t)(q[0] & 0x7F) << 24 | (size_t)q[1] << 16 | (size_t)q[2] << 8 | q[3]) : q[0];
                q += q[0] & 0x80 ? 4 : 1;
                size_t vl = q[0] & 0x80 ? ((size_t)(q[0] & 0x7F) << 24 | (size_t)q[1] << 16 | (size_t)q[2] << 8 | q[3]) : q[0];
                q += q[0] & 0x80 ? 4 : 1;
                char *nm = (char *)q, *val = (char *)q + nl;
                char nn[256]; snprintf(nn, sizeof nn, "%.*s", (int)(nl < 255 ? nl : 255), nm);
                char vv[4096]; snprintf(vv, sizeof vv, "%.*s", (int)(vl < 4095 ? vl : 4095), val);
                if (!strcmp(nn, "REQUEST_METHOD")) snprintf(c->method, sizeof c->method, "%s", vv);
                else if (!strcmp(nn, "SERVER_PROTOCOL")) snprintf(c->proto, sizeof c->proto, "%s", vv);
                else if (!strcmp(nn, "SCRIPT_NAME")) snprintf(script, sizeof script, "%s", vv);
                else if (!strcmp(nn, "REQUEST_URI")) snprintf(uri, sizeof uri, "%s", vv);
                else if (!strcmp(nn, "SCRIPT_FILENAME")) snprintf(sfile, sizeof sfile, "%s", vv);
                else if (!strcmp(nn, "QUERY_STRING")) { free(c->query); c->query = strdup(vv); }
                else if (!strcmp(nn, "REMOTE_ADDR")) snprintf(c->remote, sizeof c->remote, "%s", vv);
                else if (!strcmp(nn, "SERVER_ADDR")) snprintf(c->local, sizeof c->local, "%s", vv);
                else if (!strcmp(nn, "SERVER_PORT")) c->lport = atoi(vv);
                else if (!strcmp(nn, "HTTPS")) c->https = !strcasecmp(vv, "on");
                else if (!strcmp(nn, "CONTENT_TYPE")) kvl_add(&c->headers, ws_ascii("Content-Type"), dec_ansi(vv, strlen(vv)));
                else if (!strncmp(nn, "HTTP_", 5)) {
                    char hn[256]; int j = 0, up = 1;   /* HTTP_USER_AGENT -> User-Agent */
                    for (const char *x = nn + 5; *x && j < 250; x++) { hn[j++] = *x == '_' ? '-' : up ? *x : (char)tolower((unsigned char)*x); up = *x == '_'; }
                    hn[j] = 0;
                    kvl_add(&c->headers, ws_ascii(hn), dec_ansi(vv, strlen(vv)));
                }
                i = (size_t)((char *)q + nl + vl - params.p);
            }
            if (!c->query) c->query = strdup("");
            if (*uri) { char *qq = strchr(uri, '?'); if (qq) *qq = 0; c->path = strdup(uri); }
            else c->path = strdup(*script ? script : "/");
            c->body = body.n ? (char *)malloc(body.n) : 0; if (body.n) memcpy(c->body, body.p, body.n); c->blen = body.n;
            route(c);
            resp_finish(c);
            fcgi_record(s, 6, id, "", 0);   /* the end of STDOUT */
            unsigned char end[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
            fcgi_record(s, 3, id, (const char *)end, 8);   /* END_REQUEST, FCGI_REQUEST_COMPLETE */
            ctx_release(c);
            (void)sfile;
            if (!keep) { free(d); break; }
        }
        free(d);
    }
    bb_free(&params); bb_free(&body);
    wclose(s);
}

/* ---------------------------------------------------------------- the server's loop */
static wsock listen_on(const char *addr, int port, int unixsock)
{
#ifndef _WIN32
    if (unixsock) {
        wsock s = socket(AF_UNIX, SOCK_STREAM, 0);
        struct sockaddr_un u; memset(&u, 0, sizeof u); u.sun_family = AF_UNIX;
        snprintf(u.sun_path, sizeof u.sun_path, "%s", addr);
        unlink(addr);
        if (s == WBAD || bind(s, (struct sockaddr *)&u, sizeof u) || listen(s, 64)) return WBAD;
        chmod(addr, 0666);
        return s;
    }
#else
    (void)unixsock;
#endif
    wsock s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == WBAD) return WBAD;
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    struct sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons((unsigned short)port);
    a.sin_addr.s_addr = inet_addr(addr && *addr ? addr : "127.0.0.1");
    if (bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 64)) { wclose(s); return WBAD; }
    return s;
}
/* ---------------------------------------------------------------- several requests at once (Phase 57b)
 * IIS runs the requests of an application on the threads of ASP at the same time, and VB6's DLL gives each thread its
 * own copy of the project's data (module variables, Sub Main) while the Application is one (oracle VB-TESTS/DEV-57/thr,
 * tools/p57b/thrclient.py). The runtime of LinBASIC is not thread-safe, so its server does the same with processes:
 * the master accepts the connections and gives each to a worker - a copy of the program (fork on Linux; on Windows the
 * program started again with -W) that serves its requests one after another, with its own module data, as a thread of
 * ASP does. A worker is made when a request finds every worker busy (at most -t COUNT, default 25: ASP's threads per
 * processor); -t 1: one process, the requests one at a time (the IDE's F5, as VB6's IDE runs them).
 *   - The Application lives in the master: a worker asks it for each value (Lock / UnLock as ASP's: the other workers
 *     wait; the end of a request unlocks). Its values are copied: numbers, strings, dates, arrays - not objects (ASP
 *     keeps no apartment-threaded object there either).
 *   - A Session stays in the worker that began it (as IIS keeps a session with an object of VB6 on its thread): the
 *     master sends the requests of its ASPSESSIONID there, one at a time, as ASP serializes a session's requests.
 * The channel of a worker: messages [type][length u32][bytes]; master -> worker: C a connection (Linux: its socket
 * with SCM_RIGHTS; Windows: WSADuplicateSocket's data), R the answer of a question; worker -> master: D done, B / U a
 * session begun / ended, S a new SessionID, A a question about the Application, H hello (Windows). */
static wsock wk_ch = WBAD;                      /* a worker: its channel to the master */
static int wk_max = 25;
static void peer_text(struct sockaddr_storage *peer, char *out, size_t cap)
{
    *out = 0;
    if (peer->ss_family == AF_INET) inet_ntop(AF_INET, &((struct sockaddr_in *)peer)->sin_addr, out, (socklen_t)cap);
    else if (peer->ss_family == AF_INET6) inet_ntop(AF_INET6, &((struct sockaddr_in6 *)peer)->sin6_addr, out, (socklen_t)cap);
}
static void put_u32le(bbuf *b, vb_u32 v) { unsigned char x[4] = { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16), (unsigned char)(v >> 24) }; bb_put(b, x, 4); }
static vb_u32 get_u32le(const unsigned char *p) { return (vb_u32)p[0] | (vb_u32)p[1] << 8 | (vb_u32)p[2] << 16 | (vb_u32)p[3] << 24; }
static int ch_send(wsock ch, int type, const void *p, size_t n)
{
    bbuf b = { 0 };
    unsigned char t = (unsigned char)type;
    bb_put(&b, &t, 1); put_u32le(&b, (vb_u32)n); if (n) bb_put(&b, p, n);
    int r = sock_send(ch, b.p, b.n);
    bb_free(&b);
    return r;
}
static int recv_full(wsock s, void *b, size_t n)
{
    char *q = (char *)b;
    while (n) { int k = (int)recv(s, q, (int)n, 0); if (k <= 0) return -1; q += k; n -= (size_t)k; }
    return 0;
}
/* a message; *fd: the socket that came with it (Linux) */
static int ch_recv(wsock ch, int *type, bbuf *pl, wsock *fd)
{
    unsigned char h[5];
    size_t got = 0;
    if (fd) *fd = WBAD;
#ifndef _WIN32
    if (fd) {                                   /* (the socket comes with the first byte) */
        struct msghdr m; memset(&m, 0, sizeof m);
        struct iovec io = { h, sizeof h };
        union { struct cmsghdr c; char b[CMSG_SPACE(sizeof(int))]; } cm;
        m.msg_iov = &io; m.msg_iovlen = 1; m.msg_control = cm.b; m.msg_controllen = sizeof cm.b;
        ssize_t k = recvmsg(ch, &m, 0);
        if (k <= 0) return -1;
        got = (size_t)k;
        struct cmsghdr *c = CMSG_FIRSTHDR(&m);
        if (c && c->cmsg_level == SOL_SOCKET && c->cmsg_type == SCM_RIGHTS) memcpy(fd, CMSG_DATA(c), sizeof(int));
    }
#endif
    if (got < sizeof h && recv_full(ch, h + got, sizeof h - got)) return -1;
    *type = h[0];
    vb_u32 n = get_u32le(h + 1);
    pl->n = 0;
    if (n > (64u << 20)) return -1;
    if (n) {
        if (pl->cap < n + 1) { pl->p = (char *)realloc(pl->p, n + 1); pl->cap = n + 1; }
        if (recv_full(ch, pl->p, n)) return -1;
        pl->n = n;
    }
    return 0;
}
static bbuf wk_reply;
/* a worker's question; the master's answer in wk_reply */
static int wk_ask(int type, const void *p, size_t n)
{
    if (ch_send(wk_ch, type, p, n)) return -1;
    int t = 0;
    if (ch_recv(wk_ch, &t, &wk_reply, 0) || t != 'R') return -1;
    return 0;
}
static vb_i32 wk_session_id(void)
{
    if (wk_ask('S', 0, 0) || wk_reply.n < 4) return 100000000;
    return (vb_i32)get_u32le((const unsigned char *)wk_reply.p);
}
static void wk_note(int type, const char *key) { ch_send(wk_ch, type, key, strlen(key)); }

/* the values of the Application between the processes */
static int ser_var(bbuf *b, vbvar v);
static int ser_elem(bbuf *b, int et, void *e)
{
    vbvar x = vb_v_empty();
    if (et == VT_VARIANT) return ser_var(b, *(vbvar *)e);
    if (et == VT_BSTR) return ser_var(b, vb_v_s(*(vbs *)e));
    if (et == VT_DISPATCH) return 0;
    x.vt = (vb_u16)et;
    switch (et) {
    case VT_I2: case VT_BOOL: memcpy(&x.u.i, e, 2); break;
    case VT_I4: case VT_ERROR: memcpy(&x.u.l, e, 4); break;
    case VT_R4: memcpy(&x.u.f, e, 4); break;
    case VT_R8: case VT_DATE: memcpy(&x.u.d, e, 8); break;
    case VT_CY: case VT_I8: memcpy(&x.u.cy, e, 8); break;
    case VT_UI1: x.u.b = *(vb_u8 *)e; break;
    default: return 0;
    }
    return ser_var(b, x);
}
static int ser_var(bbuf *b, vbvar v)            /* 0: an object (or a Type): not kept in the Application */
{
    unsigned char t[2] = { (unsigned char)v.vt, (unsigned char)(v.vt >> 8) };
    if (v.vt & VT_ARRAY) {
        vbarr *a = v.u.a;
        int et = v.vt & ~VT_ARRAY;
        if (et == VT_DISPATCH || et == VT_RECORD) return 0;
        bb_put(b, t, 2);
        int nd = a ? a->nd : 0;
        unsigned char d = (unsigned char)nd; bb_put(b, &d, 1);
        for (int k = 0; k < nd; k++) { put_u32le(b, (vb_u32)a->lb[k]); put_u32le(b, (vb_u32)a->ub[k]); }
        for (vb_i32 i = 0; nd && i < a->n; i++) if (!ser_elem(b, et, vb_aelem_lin(a, i))) return 0;
        return 1;
    }
    switch (v.vt) {
    case VT_EMPTY: case VT_NULL: bb_put(b, t, 2); return 1;
    case VT_I2: case VT_BOOL: bb_put(b, t, 2); bb_put(b, &v.u.i, 2); return 1;
    case VT_I4: case VT_ERROR: bb_put(b, t, 2); bb_put(b, &v.u.l, 4); return 1;
    case VT_R4: bb_put(b, t, 2); bb_put(b, &v.u.f, 4); return 1;
    case VT_R8: case VT_DATE: bb_put(b, t, 2); bb_put(b, &v.u.d, 8); return 1;
    case VT_CY: case VT_I8: bb_put(b, t, 2); bb_put(b, &v.u.cy, 8); return 1;
    case VT_UI1: bb_put(b, t, 2); bb_put(b, &v.u.b, 1); return 1;
    case VT_DECIMAL: { unsigned char pd[2] = { (unsigned char)v.pad, (unsigned char)(v.pad >> 8) };
                       bb_put(b, t, 2); bb_put(b, pd, 2); bb_put(b, &v.u.dec, 12); return 1; }
    case VT_BSTR: bb_put(b, t, 2); put_u32le(b, (vb_u32)v.u.s.len); if (v.u.s.len) bb_put(b, v.u.s.p, sizeof(vb_wchar) * (size_t)v.u.s.len); return 1;
    }
    return 0;
}
typedef struct { const unsigned char *p, *e; int bad; } rd;
static int rd_take(rd *r, void *out, size_t n) { if (r->bad || (size_t)(r->e - r->p) < n) { r->bad = 1; return 0; } memcpy(out, r->p, n); r->p += n; return 1; }
static vbvar de_var(rd *r)
{
    unsigned char t[2];
    vbvar v = vb_v_empty();
    if (!rd_take(r, t, 2)) return v;
    int vt = t[0] | t[1] << 8;
    if (vt & VT_ARRAY) {
        int et = vt & ~VT_ARRAY;
        unsigned char nd = 0; rd_take(r, &nd, 1);
        vb_i32 lb[8], ub[8];
        if (nd > 4) { r->bad = 1; return v; }
        for (int k = 0; k < nd; k++) { unsigned char x[8]; if (!rd_take(r, x, 8)) return v; lb[k] = (vb_i32)get_u32le(x); ub[k] = (vb_i32)get_u32le(x + 4); }
        vb_i32 kind = et == VT_VARIANT ? VBA_VAR : et == VT_BSTR ? VBA_STR : VBA_PLAIN;
        vb_i32 esz = et == VT_VARIANT ? (vb_i32)sizeof(vbvar) : et == VT_BSTR ? (vb_i32)sizeof(vbs) :
                     (et == VT_I2 || et == VT_BOOL) ? 2 : (et == VT_I4 || et == VT_R4 || et == VT_ERROR) ? 4 : et == VT_UI1 ? 1 : 8;
        vbarr a; memset(&a, 0, sizeof a);
        if (!nd) { vb_aempty(&a, esz, kind); a.nd = 0; }
        else if (nd == 1 && ub[0] < lb[0]) vb_aempty(&a, esz, kind);
        else switch (nd) {
            case 1: vb_adim(&a, esz, kind, 0, 1, lb[0], ub[0]); break;
            case 2: vb_adim(&a, esz, kind, 0, 2, lb[0], ub[0], lb[1], ub[1]); break;
            case 3: vb_adim(&a, esz, kind, 0, 3, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2]); break;
            default: vb_adim(&a, esz, kind, 0, 4, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2], lb[3], ub[3]); break;
        }
        for (vb_i32 i = 0; nd && i < a.n && !r->bad; i++) {
            vbvar e = de_var(r);
            void *p = vb_aelem_lin(&a, i);
            if (et == VT_VARIANT) vb_vset((vbvar *)p, e);
            else if (et == VT_BSTR) { if (e.vt == VT_BSTR) vb_sset((vbs *)p, e.u.s); }
            else if (e.vt == et) memcpy(p, &e.u, (size_t)esz);
        }
        v = vb_v_arr(&a, et);
        vb_afree(&a);
        return v;
    }
    v.vt = (vb_u16)vt;
    switch (vt) {
    case VT_EMPTY: case VT_NULL: break;
    case VT_I2: case VT_BOOL: rd_take(r, &v.u.i, 2); break;
    case VT_I4: case VT_ERROR: rd_take(r, &v.u.l, 4); break;
    case VT_R4: rd_take(r, &v.u.f, 4); break;
    case VT_R8: case VT_DATE: rd_take(r, &v.u.d, 8); break;
    case VT_CY: case VT_I8: rd_take(r, &v.u.cy, 8); break;
    case VT_UI1: rd_take(r, &v.u.b, 1); break;
    case VT_DECIMAL: { unsigned char pd[2]; rd_take(r, pd, 2); v.pad = (vb_u16)(pd[0] | pd[1] << 8); rd_take(r, &v.u.dec, 12); break; }
    case VT_BSTR: {
        unsigned char x[4]; if (!rd_take(r, x, 4)) return vb_v_empty();
        vb_u32 n = get_u32le(x);
        if ((size_t)(r->e - r->p) < sizeof(vb_wchar) * (size_t)n) { r->bad = 1; return vb_v_empty(); }
        vbs s = vb_stmp((vb_i32)n);
        if (n) memcpy(s.p, r->p, sizeof(vb_wchar) * (size_t)n);
        r->p += sizeof(vb_wchar) * (size_t)n;
        return vb_v_s(s);
    }
    default: r->bad = 1; return vb_v_empty();
    }
    return v;
}
/* the question 'A' of a worker: op, then the serialized key / value */
static vbvar wk_app_ask(int op, const vbvar *key, const vbvar *val, int *ok)
{
    bbuf b = { 0 };
    unsigned char o = (unsigned char)op;
    bb_put(&b, &o, 1);
    *ok = 1;
    if (key && !ser_var(&b, *key)) *ok = 0;
    if (*ok && val && !ser_var(&b, *val)) *ok = 0;
    if (!*ok) { bb_free(&b); return vb_v_empty(); }
    int r = wk_ask('A', b.p, b.n);
    bb_free(&b);
    if (r) { *ok = 0; return vb_v_empty(); }
    rd x = { (const unsigned char *)wk_reply.p, (const unsigned char *)wk_reply.p + wk_reply.n, 0 };
    return wk_reply.n ? de_var(&x) : vb_v_empty();
}
static void app_object_error(void)
{
    vb_raise_full((vb_i32)0x80004005, vb_sfromutf8("Application object"),
                  vb_sfromutf8("Cannot add object with apartment model behavior to the application intrinsic object."));
}
/* Application.Contents of a worker: the master's values */
static vbvar appc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vb_i32 appc_each_count(vbobj o)
{
    (void)o; int ok;
    vbvar n = wk_app_ask('c', 0, 0, &ok);
    return ok ? vb_v2l(n) : 0;
}
static vbvar appc_each_item(vbobj o, vb_i32 i)
{
    (void)o; int ok;
    vbvar k = vb_v_l(i + 1);
    return wk_app_ask('k', &k, 0, &ok);
}
const vb_class vb_cls_asp_appcontents = { "IVariantDictionary", sizeof(vbobjh), 0, 0, 0, 0, 0, "item", appc_each_count, appc_each_item, 0, appc_member };
static vbvar wk_app_item(vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    int ok;
    if (kind == VBM_LET || kind == VBM_SET) {
        if (argc < 2) return vb_v_empty();
        vbvar v = argv[argc - 1];
        if (v.vt == VT_DISPATCH || (v.vt & 0xFF) == VT_DISPATCH) { app_object_error(); return vb_v_empty(); }
        wk_app_ask('s', &argv[0], &v, &ok);
        if (!ok) app_object_error();
        return vb_v_empty();
    }
    vbvar r = wk_app_ask('g', &argv[0], 0, &ok);
    return r;
}
static vbvar appc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o;
    int ok;
    *found = 1;
    if (!*name || !strcmp(name, "item")) {
        if (missing(argc, argv, 0)) return vb_v_empty();
        return wk_app_item(kind, argc, argv);
    }
    if (!strcmp(name, "count")) return vb_v_l(appc_each_count(o));
    if (!strcmp(name, "key")) { if (missing(argc, argv, 0)) return vb_v_empty(); return wk_app_ask('k', &argv[0], 0, &ok); }
    if (!strcmp(name, "remove")) { if (!missing(argc, argv, 0)) wk_app_ask('r', &argv[0], 0, &ok); return vb_v_empty(); }
    if (!strcmp(name, "removeall")) { wk_app_ask('R', 0, 0, &ok); return vb_v_empty(); }
    if (!strcmp(name, "exists")) { if (missing(argc, argv, 0)) return vb_v_bool(0); return wk_app_ask('e', &argv[0], 0, &ok); }
    *found = 0;
    return vb_v_empty();
}
static vbvar wk_app_member(const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    int ok;
    *found = 1;
    if (!strcmp(name, "item") || !*name || !strcmp(name, "value") || !strcmp(name, "contents")) {
        if (missing(argc, argv, 0)) { vbobj d = onew_owned(&vb_cls_asp_appcontents); vbvar r = retobj(d); vb_orelease(d); return r; }
        return wk_app_item(kind, argc, argv);
    }
    if (!strcmp(name, "lock")) { wk_app_ask('L', 0, 0, &ok); return vb_v_empty(); }
    if (!strcmp(name, "unlock")) { wk_app_ask('U', 0, 0, &ok); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}

/* ---- the master */
typedef struct appent { char *mk; bbuf k, v; } appent;   /* mk: the key as it is compared (text: case ignored) */
static appent *appv; static int nappv;
typedef struct wkr { wsock ch; int busy, alive, ready; long pid; bbuf defer; int deferred;
#ifdef _WIN32
    HANDLE hp;
#endif
} wkr;
static wkr *wks; static int nwk;
typedef struct smap { char key[40]; int w; struct smap *next; } smap;
static smap *smaps;
typedef struct pconn { wsock s; bbuf head; char remote[64]; int target; struct pconn *next; } pconn;
static pconn *pend;
static int app_owner = -1;
static vb_i32 m_sess_counter;
static long m_done;

static char *app_mkey(const unsigned char *p, size_t n)
{
    bbuf b = { 0 };
    if (n >= 6 && (p[0] | p[1] << 8) == VT_BSTR) {   /* text: case ignored (CompareMode 1, as before) */
        vb_u32 len = get_u32le(p + 2);
        bb_puts(&b, "s:");
        for (vb_u32 i = 0; i < len && 6 + 2 * (size_t)i + 1 < n; i++) {
            vb_wchar c = (vb_wchar)(p[6 + 2 * i] | p[7 + 2 * i] << 8);
            c = wlow(c);
            char x[8]; snprintf(x, sizeof x, "%04x", (unsigned)c); bb_puts(&b, x);
        }
    } else {
        bb_puts(&b, "x:");
        for (size_t i = 0; i < n; i++) { char x[4]; snprintf(x, sizeof x, "%02x", p[i]); bb_puts(&b, x); }
    }
    bb_put(&b, "", 1);
    return b.p;
}
static size_t var_len(const unsigned char *p, size_t n)   /* the length of one serialized value */
{
    rd r = { p, p + n, 0 };
    vb_i32 m = vb_mark();
    de_var(&r);
    vb_release(m);
    return r.bad ? n : (size_t)(r.p - p);
}
static int app_find(const char *mk) { for (int i = 0; i < nappv; i++) if (!strcmp(appv[i].mk, mk)) return i; return -1; }
static void app_answer(int w, const unsigned char *p, size_t n)
{
    bbuf out = { 0 };
    int op = n ? p[0] : 0;
    p++; n = n ? n - 1 : 0;
    size_t kl = (op == 'g' || op == 's' || op == 'r' || op == 'k' || op == 'e') ? var_len(p, n) : 0;
    char *mk = kl ? app_mkey(p, kl) : 0;
    int i = mk ? app_find(mk) : -1;
    unsigned char empty[2] = { VT_EMPTY, 0 };
    switch (op) {
    case 'g': if (i >= 0) bb_put(&out, appv[i].v.p, appv[i].v.n); else bb_put(&out, empty, 2); break;
    case 'e': { unsigned char t[4] = { VT_BOOL, 0, i >= 0 ? 0xFF : 0, i >= 0 ? 0xFF : 0 }; bb_put(&out, t, 4); break; }
    case 's':
        if (i < 0) {
            appv = (appent *)realloc(appv, sizeof *appv * (size_t)(nappv + 1));
            i = nappv++; memset(&appv[i], 0, sizeof appv[i]);
            appv[i].mk = mk; mk = 0;
            bb_put(&appv[i].k, p, kl);
        }
        appv[i].v.n = 0; bb_put(&appv[i].v, p + kl, n - kl);
        break;
    case 'r':
        if (i >= 0) { free(appv[i].mk); bb_free(&appv[i].k); bb_free(&appv[i].v); memmove(&appv[i], &appv[i + 1], sizeof *appv * (size_t)(nappv - i - 1)); nappv--; }
        break;
    case 'R':
        for (int j = 0; j < nappv; j++) { free(appv[j].mk); bb_free(&appv[j].k); bb_free(&appv[j].v); }
        nappv = 0;
        break;
    case 'c': { unsigned char t[2] = { VT_I4, 0 }; vb_i32 c = nappv; bb_put(&out, t, 2); bb_put(&out, &c, 4); break; }
    case 'k': {                                 /* the key of the index (1, 2, ...) */
        rd r = { p, p + kl, 0 };
        vb_i32 m = vb_mark();
        vb_i32 ix = vb_v2l(de_var(&r));
        vb_release(m);
        if (ix >= 1 && ix <= nappv) bb_put(&out, appv[ix - 1].k.p, appv[ix - 1].k.n); else bb_put(&out, empty, 2);
        break;
    }
    case 'L': app_owner = w; break;
    case 'U': if (app_owner == w) app_owner = -1; break;
    }
    free(mk);
    ch_send(wks[w].ch, 'R', out.p, out.n);
    bb_free(&out);
}
static void app_undefer(void)                   /* the questions that waited for the lock */
{
    for (int i = 0; i < nwk && app_owner < 0; i++)
        if (wks[i].deferred) { wks[i].deferred = 0; app_answer(i, (unsigned char *)wks[i].defer.p, wks[i].defer.n); }
}
static void app_ask(int w, const unsigned char *p, size_t n)
{
    if (app_owner >= 0 && app_owner != w) {     /* (another worker holds Application.Lock) */
        wks[w].defer.n = 0; bb_put(&wks[w].defer, p, n); wks[w].deferred = 1;
        return;
    }
    app_answer(w, p, n);
    if (app_owner < 0) app_undefer();
}
static void smap_drop(int w, const char *key)
{
    for (smap **pp = &smaps; *pp;) {
        smap *m = *pp;
        if ((key && !strcmp(m->key, key)) || (!key && m->w == w)) { *pp = m->next; free(m); continue; }
        pp = &m->next;
    }
}
static int smap_find(const char *key) { for (smap *m = smaps; m; m = m->next) if (!strcmp(m->key, key)) return m->w; return -1; }
static void wk_gone(int w)
{
    if (!wks[w].alive) return;
    wks[w].alive = 0; wks[w].busy = 0; wks[w].ready = 0;
    if (wks[w].ch != WBAD) { wclose(wks[w].ch); wks[w].ch = WBAD; }
    smap_drop(w, 0);
    if (app_owner == w) { app_owner = -1; app_undefer(); }
    wks[w].deferred = 0;
    for (pconn *c = pend; c; c = c->next) if (c->target == w) c->target = -1;
}
/* the head of a request (HTTP: to the empty line; FastCGI: the records to the end of the first PARAMS) and the value of
   the session's cookie in it */
static int read_head(wsock s, int fcgi, bbuf *b, char *skey, size_t cap)
{
    *skey = 0;
#ifdef _WIN32
    DWORD to = 15000;
#else
    struct timeval to = { 15, 0 };
#endif
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to);
    char tmp[8192];
    bbuf cookies = { 0 };
    if (!fcgi) {
        for (;;) {
            int k = (int)recv(s, tmp, sizeof tmp, 0);
            if (k <= 0) break;
            bb_put(b, tmp, (size_t)k);
            bb_put(b, "", 1); b->n--;
            if (strstr(b->p, "\r\n\r\n") || b->n > (1 << 20)) break;
        }
        if (!b->n) return -1;
        bb_put(b, "", 1); b->n--;
        for (char *h = b->p; (h = strstr(h, "\r\n")) != 0; ) {
            h += 2;
            if (!strncasecmp(h, "Cookie:", 7)) { char *e = strstr(h, "\r\n"); bb_put(&cookies, h + 7, e ? (size_t)(e - h - 7) : strlen(h + 7)); bb_puts(&cookies, ";"); }
        }
    } else {
        bbuf params = { 0 };
        for (int end = 0; !end;) {
            unsigned char hd[8];
            if (recv_full(s, hd, 8)) break;
            bb_put(b, hd, 8);
            size_t len = (size_t)(hd[4] << 8 | hd[5]) + hd[6];
            char *d = (char *)malloc(len + 1);
            if (len && recv_full(s, d, len)) { free(d); break; }
            bb_put(b, d, len);
            if (hd[1] == 4) { if (hd[4] << 8 | hd[5]) bb_put(&params, d, (size_t)(hd[4] << 8 | hd[5])); else end = 1; }
            free(d);
            if (b->n > (1 << 20)) break;
        }
        for (size_t i = 0; i < params.n;) {
            unsigned char *q = (unsigned char *)params.p + i;
            size_t nl = q[0] & 0x80 ? ((size_t)(q[0] & 0x7F) << 24 | (size_t)q[1] << 16 | (size_t)q[2] << 8 | q[3]) : q[0];
            q += q[0] & 0x80 ? 4 : 1;
            size_t vl = q[0] & 0x80 ? ((size_t)(q[0] & 0x7F) << 24 | (size_t)q[1] << 16 | (size_t)q[2] << 8 | q[3]) : q[0];
            q += q[0] & 0x80 ? 4 : 1;
            if (nl == 11 && !memcmp(q, "HTTP_COOKIE", 11)) { bb_put(&cookies, q + nl, vl); bb_puts(&cookies, ";"); }
            i = (size_t)((char *)q + nl + vl - params.p);
        }
        bb_free(&params);
        if (!b->n) return -1;
    }
    if (cookies.n) {
        bb_put(&cookies, "", 1);
        const char *f = strstr(cookies.p, sess_cookie);
        if (f && f[strlen(sess_cookie)] == '=') {
            size_t j = 0;
            for (const char *q = f + strlen(sess_cookie) + 1; *q && *q != ';' && *q != ' ' && j + 1 < cap; q++) skey[j++] = *q;
            skey[j] = 0;
        }
    }
    bb_free(&cookies);
#ifdef _WIN32
    to = 0;
#else
    to.tv_sec = 0;
#endif
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to);
    return 0;
}
#ifdef _WIN32
static wsock m_ipc = WBAD;                      /* where the workers connect */
static char m_cmd[32768];                       /* the program's command line for a worker */
#endif
static wsock m_ls = WBAD;
/* a new worker: its index; -2 in the child of fork (it becomes the worker) */
static int wk_spawn(void)
{
    int w = -1;
    for (int i = 0; i < nwk; i++) if (!wks[i].alive) { w = i; break; }
    if (w < 0) {
        if (nwk >= wk_max) return -1;
        wks = (wkr *)realloc(wks, sizeof *wks * (size_t)(nwk + 1));
        w = nwk++;
        memset(&wks[w], 0, sizeof wks[w]);
    }
    wkr *k = &wks[w];
    k->ch = WBAD; k->busy = 0; k->deferred = 0; k->defer.n = 0;
#ifndef _WIN32
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv)) return -1;
    fflush(stdout); fflush(stderr);
    pid_t pid = fork();
    if (pid < 0) { close(sv[0]); close(sv[1]); return -1; }
    if (pid == 0) {                             /* the worker: a copy of the program as it is now */
        close(sv[0]);
        for (int i = 0; i < nwk; i++) if (i != w && wks[i].ch != WBAD) close(wks[i].ch);
        for (pconn *c = pend; c; c = c->next) close(c->s);
        if (m_ls != WBAD) close(m_ls);
        wk_ch = sv[1]; wk_role = 2;
        rnd_seed = (unsigned)time(0) ^ (unsigned)getpid() * 2654435761u;
        signal(SIGCHLD, SIG_DFL);
        return -2;
    }
    close(sv[1]);
    k->ch = sv[0]; k->pid = pid; k->alive = 1; k->ready = 1;
#else
    wchar_t *cl = (wchar_t *)malloc(sizeof(wchar_t) * 34000);
    struct sockaddr_in a; int al = sizeof a;
    getsockname(m_ipc, (struct sockaddr *)&a, &al);
    _snwprintf(cl, 34000, L"%hs -W %d %d %hs", m_cmd, (int)ntohs(a.sin_port), w, sess_cookie);
    STARTUPINFOW si; PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si); si.cb = sizeof si;
    BOOL ok = CreateProcessW(0, cl, 0, 0, FALSE, 0, 0, 0, &si, &pi);
    free(cl);
    if (!ok) return -1;
    CloseHandle(pi.hThread);
    k->hp = pi.hProcess; k->pid = (long)pi.dwProcessId; k->alive = 1; k->ready = 0;   /* (ready: its hello) */
#endif
    return w;
}
static int wk_give(int w, pconn *c, int lport)
{
    bbuf pl = { 0 };
#ifdef _WIN32
    WSAPROTOCOL_INFOW pi;
    if (WSADuplicateSocketW(c->s, (DWORD)wks[w].pid, &pi)) { bb_free(&pl); return -1; }
    bb_put(&pl, &pi, sizeof pi);
#endif
    unsigned char lp[2] = { (unsigned char)lport, (unsigned char)(lport >> 8) };
    bb_put(&pl, lp, 2);
    bb_put(&pl, c->remote, strlen(c->remote) + 1);
    bb_put(&pl, c->head.p, c->head.n);
    int r;
#ifndef _WIN32
    bbuf b = { 0 };
    unsigned char t = 'C';
    bb_put(&b, &t, 1); put_u32le(&b, (vb_u32)pl.n); bb_put(&b, pl.p, pl.n);
    struct msghdr m; memset(&m, 0, sizeof m);
    struct iovec io = { b.p, 1 };
    union { struct cmsghdr c; char buf[CMSG_SPACE(sizeof(int))]; } cm;
    memset(&cm, 0, sizeof cm);
    m.msg_iov = &io; m.msg_iovlen = 1; m.msg_control = cm.buf; m.msg_controllen = sizeof cm.buf;
    struct cmsghdr *h = CMSG_FIRSTHDR(&m);
    h->cmsg_level = SOL_SOCKET; h->cmsg_type = SCM_RIGHTS; h->cmsg_len = CMSG_LEN(sizeof(int));
    memcpy(CMSG_DATA(h), &c->s, sizeof(int));
    r = sendmsg(wks[w].ch, &m, MSG_NOSIGNAL) == 1 ? sock_send(wks[w].ch, b.p + 1, b.n - 1) : -1;
    bb_free(&b);
#else
    r = ch_send(wks[w].ch, 'C', pl.p, pl.n);
#endif
    bb_free(&pl);
    return r;
}
/* the waiting connections to the workers that can take them */
static int dispatch(int lport)
{
    int starting = 0;
    for (int i = 0; i < nwk; i++) if (wks[i].alive && !wks[i].ready) starting++;
    for (pconn **pp = &pend; *pp;) {
        pconn *c = *pp;
        int w = c->target;
        if (w >= 0 && (!wks[w].alive)) w = c->target = -1;
        if (w < 0) {
            for (int i = 0; i < nwk; i++) if (wks[i].alive && wks[i].ready && !wks[i].busy) { w = i; break; }
            if (w < 0) {
                if (starting > 0) { starting--; pp = &c->next; continue; }   /* (one is starting for it) */
                int n = wk_spawn();
                if (n == -2) return -2;
                if (n >= 0 && wks[n].ready) w = n;
                else { pp = &c->next; continue; }
            }
        }
        if (!wks[w].ready || wks[w].busy) { pp = &c->next; continue; }
        if (wk_give(w, c, lport)) { wk_gone(w); pp = &c->next; continue; }
        wks[w].busy = 1;
        *pp = c->next;
        wclose(c->s); bb_free(&c->head); free(c);
    }
    return 0;
}
static void wk_message(int w)
{
    int t = 0; bbuf pl = { 0 };
    if (ch_recv(wks[w].ch, &t, &pl, 0)) { wk_gone(w); bb_free(&pl); return; }
    char key[40];
    switch (t) {
    case 'D':
        wks[w].busy = 0; m_done++;
        if (app_owner == w) { app_owner = -1; app_undefer(); }   /* (the end of a page unlocks the Application) */
        break;
    case 'B': snprintf(key, sizeof key, "%.*s", (int)pl.n, pl.p); smap_drop(-1, key);
              { smap *m = (smap *)calloc(1, sizeof *m); snprintf(m->key, sizeof m->key, "%s", key); m->w = w; m->next = smaps; smaps = m; } break;
    case 'U': snprintf(key, sizeof key, "%.*s", (int)pl.n, pl.p); smap_drop(-1, key); break;
    case 'S': { vb_i32 id = 100000000 + (vb_i32)(++m_sess_counter * 7919 % 899999999);
                unsigned char x[4] = { (unsigned char)id, (unsigned char)(id >> 8), (unsigned char)(id >> 16), (unsigned char)(id >> 24) };
                ch_send(wks[w].ch, 'R', x, 4); break; }
    case 'A': app_ask(w, (unsigned char *)pl.p, pl.n); break;
    }
    bb_free(&pl);
}
/* the master's loop: returns when the server ends - or in a new worker (fork: wk_role 2) */
static void master_loop(wsock ls, int fcgi, int lport, long count)
{
    m_ls = ls;
#ifndef _WIN32
    signal(SIGCHLD, SIG_IGN);                   /* (the workers that end are reaped) */
#else
    m_ipc = listen_on("127.0.0.1", 0, 0);
    {   /* the command line of a worker: the program and its arguments as they were */
        wchar_t *cl = GetCommandLineW();
        WideCharToMultiByte(CP_UTF8, 0, cl, -1, m_cmd, sizeof m_cmd - 64, 0, 0);
    }
#endif
    long accepted = 0;
    for (;;) {
        int busy = 0;
        for (int i = 0; i < nwk; i++) if (wks[i].alive && wks[i].busy) busy = 1;
        if (count >= 0 && accepted >= count && !busy && !pend) break;
        fd_set rf; FD_ZERO(&rf);
        wsock mx = 0;
#define ADDFD(x) do { FD_SET((x), &rf); if ((x) > mx) mx = (x); } while (0)
        if (count < 0 || accepted < count) ADDFD(ls);
        for (int i = 0; i < nwk; i++) if (wks[i].alive && wks[i].ch != WBAD) ADDFD(wks[i].ch);
#ifdef _WIN32
        ADDFD(m_ipc);
#endif
        struct timeval tv = { 1, 0 };
        int r = select((int)mx + 1, &rf, 0, 0, &tv);
        if (r < 0) {
#ifndef _WIN32
            if (errno == EINTR) continue;
#endif
            break;
        }
#ifdef _WIN32
        for (int i = 0; i < nwk; i++)          /* (a worker that ended before its hello) */
            if (wks[i].alive && !wks[i].ready && WaitForSingleObject(wks[i].hp, 0) == WAIT_OBJECT_0) wk_gone(i);
#endif
        if (r == 0) { if (dispatch(lport) == -2) return; continue; }
        for (int i = 0; i < nwk; i++)           /* the workers first (B before the next request of its session) */
            if (wks[i].alive && wks[i].ch != WBAD && FD_ISSET(wks[i].ch, &rf)) wk_message(i);
#ifdef _WIN32
        if (FD_ISSET(m_ipc, &rf)) {             /* a worker's hello: H and its index */
            wsock s = accept(m_ipc, 0, 0);
            int t = 0; bbuf pl = { 0 };
            if (s != WBAD && !ch_recv(s, &t, &pl, 0) && t == 'H' && pl.n >= 4) {
                int w = (int)get_u32le((unsigned char *)pl.p);
                if (w >= 0 && w < nwk && wks[w].alive && !wks[w].ready) { wks[w].ch = s; wks[w].ready = 1; s = WBAD; }
            }
            if (s != WBAD) wclose(s);
            bb_free(&pl);
        }
#endif
        if ((count < 0 || accepted < count) && FD_ISSET(ls, &rf)) {
            struct sockaddr_storage peer; socklen_t pl = sizeof peer;
            memset(&peer, 0, sizeof peer);
            wsock s = accept(ls, (struct sockaddr *)&peer, &pl);
            if (s != WBAD) {
                pconn *c = (pconn *)calloc(1, sizeof *c);
                char skey[40];
                c->s = s; c->target = -1;
                peer_text(&peer, c->remote, sizeof c->remote);
                if (read_head(s, fcgi, &c->head, skey, sizeof skey)) { wclose(s); bb_free(&c->head); free(c); }
                else {
                    accepted++;
                    if (*skey) c->target = smap_find(skey);
                    pconn **pp = &pend; while (*pp) pp = &(*pp)->next; *pp = c;
                }
            }
        }
        if (dispatch(lport) == -2) return;
    }
    for (int i = 0; i < nwk; i++) if (wks[i].alive) {   /* the end: the workers end with their channels */
        if (wks[i].ch != WBAD) { wclose(wks[i].ch); wks[i].ch = WBAD; }
#ifdef _WIN32
        if (WaitForSingleObject(wks[i].hp, 5000) != WAIT_OBJECT_0) TerminateProcess(wks[i].hp, 0);
        CloseHandle(wks[i].hp);
#endif
        wks[i].alive = 0;
    }
}
/* a worker: the connections the master gives it, one after another */
static void worker_loop(int fcgi)
{
    bbuf pl = { 0 };
    for (;;) {
        int t = 0; wsock s = WBAD;
        if (ch_recv(wk_ch, &t, &pl, &s)) break;
        if (t != 'C') continue;
        const char *p = pl.p, *e = pl.p + pl.n;
#ifdef _WIN32
        if ((size_t)(e - p) < sizeof(WSAPROTOCOL_INFOW)) continue;
        WSAPROTOCOL_INFOW pi; memcpy(&pi, p, sizeof pi); p += sizeof pi;
        s = WSASocketW(FROM_PROTOCOL_INFO, FROM_PROTOCOL_INFO, FROM_PROTOCOL_INFO, &pi, 0, 0);
#endif
        if (s == WBAD || e - p < 3) continue;
        int lport = (unsigned char)p[0] | (unsigned char)p[1] << 8;
        p += 2;
        const char *remote = p;
        p += strnlen(p, (size_t)(e - p)) + 1;
        if (p > e) p = e;
        pre_p = p; pre_n = (size_t)(e - p);
        if (fcgi) fcgi_conn(s);
        else { http_one(s, remote, lport); wclose(s); }
        pre_n = 0;
        if (ch_send(wk_ch, 'D', 0, 0)) break;
    }
    bb_free(&pl);
}

/* LbWebClass_Serve factory: the Sub Main of the server lbvc makes; it returns when the server ends */
void vb_webclass_serve(vbobj factory)
{
    char **argv; int argc = vb_main_args(&argv);
    int port = 8080, fcgi = 0; long count = -1;
    const char *bind_addr = "127.0.0.1", *fsock = 0;
    int wport = 0, widx = -1;
    vb_oaddref(factory);
    wc_factory = factory;
    { vbs ap = vb_app_path(); snprintf(srv_root, sizeof srv_root, "%s", vb_stoutf8(ap)); }
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "-p") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(a, "-b") && i + 1 < argc) bind_addr = argv[++i];
        else if (!strcmp(a, "-r") && i + 1 < argc) snprintf(srv_root, sizeof srv_root, "%s", argv[++i]);
        else if (!strcmp(a, "-a") && i + 1 < argc) snprintf(srv_app, sizeof srv_app, "%s", argv[++i]);
        else if (!strcmp(a, "-n") && i + 1 < argc) count = atol(argv[++i]);
        else if (!strcmp(a, "-t") && i + 1 < argc) { wk_max = atoi(argv[++i]); if (wk_max < 1) wk_max = 1; }
        else if (!strcmp(a, "-q")) srv_quiet = 1;
        else if (!strcmp(a, "-f")) { fcgi = 1; if (i + 1 < argc && argv[i + 1][0] != '-') fsock = argv[++i]; }
        else if (!strcmp(a, "-W") && i + 3 < argc) {   /* (Windows: a worker the master started) */
            wport = atoi(argv[++i]); widx = atoi(argv[++i]); snprintf(sess_cookie, sizeof sess_cookie, "%s", argv[++i]);
        }
    }
    size_t al = strlen(srv_app);
    while (al && srv_app[al - 1] == '/') srv_app[--al] = 0;
    if (*srv_app && srv_app[0] != '/') { memmove(srv_app + 1, srv_app, strlen(srv_app) + 1); srv_app[0] = '/'; }
    size_t rl = strlen(srv_root);
    while (rl > 1 && (srv_root[rl - 1] == '/' || srv_root[rl - 1] == '\\')) srv_root[--rl] = 0;
#ifdef _WIN32
    WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd);
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    sess_cookie_init();
    if (getenv("VBRT_DEBUG")) wk_max = 1;       /* (under the IDE's debugger: one process) */
#ifdef _WIN32
    if (wport) {                                /* a worker: to the master, then its connections */
        wsock ch = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in a; memset(&a, 0, sizeof a);
        a.sin_family = AF_INET; a.sin_port = htons((unsigned short)wport); a.sin_addr.s_addr = inet_addr("127.0.0.1");
        if (ch != WBAD && !connect(ch, (struct sockaddr *)&a, sizeof a)) {
            unsigned char x[4] = { (unsigned char)widx, (unsigned char)(widx >> 8), (unsigned char)(widx >> 16), (unsigned char)(widx >> 24) };
            wk_ch = ch; wk_role = 2;
            rnd_seed = (unsigned)time(0) ^ (unsigned)GetCurrentProcessId() * 2654435761u;
            if (!ch_send(ch, 'H', x, 4)) worker_loop(fcgi);
            wclose(ch);
        }
        vb_orelease(factory);
        return;
    }
#else
    (void)wport; (void)widx;
#endif
    wsock ls;
    if (fcgi && !fsock) ls = 0;                 /* FCGI_LISTENSOCK_FILENO: the web server's socket */
    else if (fcgi && !strchr(fsock, ':')) ls = listen_on(fsock, 0, 1);
    else if (fcgi) { char h[256]; snprintf(h, sizeof h, "%s", fsock); char *c = strrchr(h, ':'); *c = 0; ls = listen_on(*h ? h : "127.0.0.1", atoi(c + 1), 0); }
    else ls = listen_on(bind_addr, port, 0);
    if (ls == WBAD) { fprintf(stderr, "%s: cannot listen (%s)\n", vb_argv0(), strerror(errno)); vb_orelease(factory); return; }
    if (!srv_quiet) {
        if (fcgi) fprintf(stderr, "FastCGI server of %s ready (%s)\n", srv_root, fsock ? fsock : "the web server's socket");
        else fprintf(stderr, "http://%s:%d%s/ - the WebClasses of %s\n", strcmp(bind_addr, "0.0.0.0") ? bind_addr : "localhost", port, srv_app, srv_root);
    }
    fflush(stderr);
    /* several requests at once: workers - not when the web server started this program on its socket (FastCGI
       without a socket of its own: the web server keeps its processes), nor with -t 1 */
    if (wk_max > 1 && !(fcgi && !fsock)) {
        wk_role = 1;
        master_loop(ls, fcgi, port, count);
        if (wk_role == 2) worker_loop(fcgi);    /* (the child of fork) */
        else wclose(ls);
        vb_orelease(factory);
        return;
    }
    while (count != 0) {
        struct sockaddr_storage peer; socklen_t pl = sizeof peer;
        memset(&peer, 0, sizeof peer);
        wsock s = accept(ls, (struct sockaddr *)&peer, &pl);
        if (s == WBAD) { if (errno == EINTR) continue; break; }
        if (fcgi) fcgi_conn(s);
        else { char remote[64]; peer_text(&peer, remote, sizeof remote); http_one(s, remote, port); wclose(s); }
        if (count > 0) count--;
    }
    wclose(ls);
    vb_orelease(factory);
}
