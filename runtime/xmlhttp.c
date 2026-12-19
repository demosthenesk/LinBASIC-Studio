/* xmlhttp.c - XMLHTTP and ServerXMLHTTP of MSXML (msxml3.dll: IXMLHTTPRequest over WinINet, IServerXMLHTTPRequest
 * over WinHTTP) written again for LinBASIC Studio on Linux, over libcurl (dlopen): open, send (a String as UTF-8, a
 * Byte array, a number), setRequestHeader, status, statusText, readyState, responseText (the charset of the
 * Content-Type, a BOM, else UTF-8), responseBody, responseXML (a DOMDocument of xml.c), getResponseHeader,
 * getAllResponseHeaders (WinHTTP's order for ServerXMLHTTP), abort, credentials, redirects, an asynchronous send
 * (a thread; waitForResponse), setTimeouts, getOption / setOption; the errors (HRESULTs, texts) of msxml3.dll (VB6
 * oracle tests/dev/f_xmlhttp, VB-TESTS/DEV-20/f_xmlhttp in the Win7 VM). No COM and no Wine on Linux. On Windows
 * the classes give the program the XMLHTTP of Windows (New XMLHTTP of a program that references MSXML2).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#define _GNU_SOURCE                             /* (strcasestr) */
#endif
#include "vbrt_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>

extern const vb_class vb_cls_xml_xmlhttp, vb_cls_xml_serverxmlhttp;

#ifdef _WIN32
/* ---------------------------------------------------------------- Windows: the XMLHTTP of Windows, by COM */
typedef struct { vbobjh h; vbobj inner; } xhw;
int vb_xmlhttp_obj(vbobj o);
static void xhw_init(vbobj o, const char *progid)
{
    int found = 0;
    ((xhw *)o)->inner = vb_com_create(progid, vb_v_missing(), &found);
    if (((xhw *)o)->inner) vb_oaddref(((xhw *)o)->inner);
}
static void xh_init(vbobj o) { xhw_init(o, "MSXML2.XMLHTTP"); }
static void xs_init(vbobj o) { xhw_init(o, "MSXML2.ServerXMLHTTP"); }
static void xh_clear(vbobj o) { if (((xhw *)o)->inner) vb_orelease(((xhw *)o)->inner); ((xhw *)o)->inner = 0; }
/* the body of send, a DOMDocument of ours (xml.c, New DOMDocument30 of the program): the XMLHTTP of Windows asks
   it for IPersistStreamInit / IStream, which it does not have (430); so its xml as UTF-8 bytes, what send of a
   document of MSXML sends (as on Linux, body_of; oracle f_xmlhttp2 "200 <body 21> <doc><a>1</a></doc>") */
vbvar vb_xmlhttp_send_arg(vbvar v)
{
    extern int vb_xml_obj(vbobj o);
    if (v.vt != VT_DISPATCH) return v;
    vbobj d = vb_oid(v.u.o);
    if (!d || vb_is_com(d) || !vb_xml_obj(d) || vb_xmlhttp_obj(d)) return v;
    vbvar s = vb_late_o(d, "xml", VBM_GET, 0, 0);
    if (vb_errpend) return v;
    const char *u = vb_stoutf8(vb_v2s(s));
    vb_i32 n = (vb_i32)strlen(u);
    vbarr a; memset(&a, 0, sizeof a);
    if (n) { vb_adim(&a, 1, VBA_PLAIN, 0, 1, 0, n - 1); if (vb_errpend) return v; memcpy(a.data, u, (size_t)n); }
    else vb_aempty(&a, 1, VBA_PLAIN);
    vbvar r = vb_v_arr(&a, VT_UI1);
    vb_afree(&a);
    return r;
}
static vbvar xh_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    if (!((xhw *)o)->inner) { vb_raise(429); return vb_v_empty(); }
    if (argc > 0 && !strcasecmp(name, "send")) {
        vbvar b = vb_xmlhttp_send_arg(argv[0]);
        if (vb_errpend) return vb_v_empty();
        if (b.vt != argv[0].vt) return vb_late_o(((xhw *)o)->inner, name, kind, 1, &b);
    }
    return vb_late_o(((xhw *)o)->inner, name, kind, argc, argv);
}
const vb_class vb_cls_xml_xmlhttp = { "IXMLHTTPRequest", sizeof(xhw), xh_init, 0, xh_clear, 0, 0, 0, 0, 0, 0, xh_member };
const vb_class vb_cls_xml_serverxmlhttp = { "IServerXMLHTTPRequest", sizeof(xhw), xs_init, 0, xh_clear, 0, 0, 0, 0, 0, 0, xh_member };
const vb_class *vb_xmlhttp_progid(const char *low) { (void)low; return 0; }
int vb_xmlhttp_obj(vbobj o) { o = vb_oid(o); return o && (o->cls == &vb_cls_xml_xmlhttp || o->cls == &vb_cls_xml_serverxmlhttp); }
#else
#include <dlfcn.h>
#include <pthread.h>
#include <iconv.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>

/* ---------------------------------------------------------------- growing buffers */
typedef struct { char *p; long n, cap; } buf;
static void bput(buf *b, const void *d, long n)
{
    if (b->n + n + 1 > b->cap) { b->cap = (b->n + n + 1) * 2 + 64; b->p = realloc(b->p, (size_t)b->cap); }
    memcpy(b->p + b->n, d, (size_t)n); b->n += n; b->p[b->n] = 0;
}
static void bputs(buf *b, const char *s) { bput(b, s, (long)strlen(s)); }
static void bfree(buf *b) { free(b->p); b->p = 0; b->n = b->cap = 0; }
static char *sdup(const char *s) { if (!s) return 0; size_t n = strlen(s); char *r = malloc(n + 1); memcpy(r, s, n + 1); return r; }

/* ---------------------------------------------------------------- libcurl (dlopen) */
typedef void CURL;
struct curl_slist;
static struct {
    int tried, ok;
    CURL *(*init)(void);
    int (*setopt)(CURL *, int, ...);
    int (*perform)(CURL *);
    void (*cleanup)(CURL *);
    int (*getinfo)(CURL *, int, ...);
    struct curl_slist *(*append)(struct curl_slist *, const char *);
    void (*slist_free)(struct curl_slist *);
} cu;
static pthread_mutex_t cumu = PTHREAD_MUTEX_INITIALIZER;
static int curl_load(void)
{
    pthread_mutex_lock(&cumu);
    if (!cu.tried) {
        cu.tried = 1;
        const char *names[] = { "libcurl.so.4", "libcurl-gnutls.so.4", "libcurl-nss.so.4", "libcurl.so" };
        void *h = 0;
        for (unsigned i = 0; i < sizeof names / sizeof *names && !h; i++) h = dlopen(names[i], RTLD_NOW);
        if (h) {
            cu.init = (CURL *(*)(void))dlsym(h, "curl_easy_init");
            cu.setopt = (int (*)(CURL *, int, ...))dlsym(h, "curl_easy_setopt");
            cu.perform = (int (*)(CURL *))dlsym(h, "curl_easy_perform");
            cu.cleanup = (void (*)(CURL *))dlsym(h, "curl_easy_cleanup");
            cu.getinfo = (int (*)(CURL *, int, ...))dlsym(h, "curl_easy_getinfo");
            cu.append = (struct curl_slist *(*)(struct curl_slist *, const char *))dlsym(h, "curl_slist_append");
            cu.slist_free = (void (*)(struct curl_slist *))dlsym(h, "curl_slist_free_all");
            int (*gi)(long) = (int (*)(long))dlsym(h, "curl_global_init");
            cu.ok = cu.init && cu.setopt && cu.perform && cu.cleanup && cu.getinfo && cu.append && cu.slist_free;
            if (cu.ok && gi) gi(3);
        }
    }
    pthread_mutex_unlock(&cumu);
    return cu.ok;
}
enum { O_WRITEDATA = 10001, O_URL = 10002, O_POSTFIELDS = 10015, O_HTTPHEADER = 10023, O_HEADERDATA = 10029,
       O_CUSTOMREQUEST = 10036, O_CAINFO = 10065, O_USERAGENT = 10018, O_USERNAME = 10173, O_PASSWORD = 10174,
       O_WRITEFUNCTION = 20011, O_HEADERFUNCTION = 20079, O_XFERINFOFUNCTION = 20219, O_XFERINFODATA = 10057,
       O_NOPROGRESS = 43, O_NOBODY = 44, O_POST = 47, O_FOLLOWLOCATION = 52, O_POSTFIELDSIZE = 60,
       O_SSL_VERIFYPEER = 64, O_SSL_VERIFYHOST = 81, O_NOSIGNAL = 99, O_HTTPAUTH = 107, O_CONNECTTIMEOUT_MS = 156,
       O_MAXREDIRS = 68, O_PROXY = 10004, O_PROXYUSERNAME = 10175, O_PROXYPASSWORD = 10176 };
#define INFO_RESPONSE_CODE 0x200002

/* ---------------------------------------------------------------- the errors of msxml3.dll */
#define H_FAIL ((vb_i32)0x80004005u)            /* Unspecified error */
#define H_PENDING ((vb_i32)0x8000000Au)         /* the data ... is not yet available */
#define H_INVALIDARG ((vb_i32)0x80070057u)
#define H_NOTIMPL ((vb_i32)0x80004001u)
#define H_SYNTAX ((vb_i32)0x800401E4u)          /* MK_E_SYNTAX: XMLHTTP, a URL of no protocol it knows */
#define H_NORESOURCE ((vb_i32)0x800C0005u)      /* INET_E_RESOURCE_NOT_FOUND: XMLHTTP, no server */
#define H_TIMEOUT ((vb_i32)0x80072EE2u)
#define H_PROTOCOL ((vb_i32)0x80072EE6u)        /* WinHTTP: ERROR_WINHTTP_UNRECOGNIZED_SCHEME */
#define H_NAME ((vb_i32)0x80072EE7u)            /* ERROR_WINHTTP_NAME_NOT_RESOLVED */
#define H_CONNECT ((vb_i32)0x80072EFDu)         /* ERROR_WINHTTP_CANNOT_CONNECT */
#define H_BEFORESEND ((vb_i32)0x80072F45u)      /* ERROR_WINHTTP_CANNOT_CALL_BEFORE_SEND */
#define H_NOHEADER ((vb_i32)0x80072F76u)        /* ERROR_WINHTTP_HEADER_NOT_FOUND */
#define H_STATE ((vb_i32)0x80072EF3u)           /* ERROR_WINHTTP_INCORRECT_HANDLE_STATE */
#define H_SECURE ((vb_i32)0x80072F8Fu)          /* ERROR_WINHTTP_SECURE_FAILURE */
#define H_BADTEXT ((vb_i32)0xC00CE514u)         /* responseText of bytes that are not text (no description) */
static const char *htext(vb_i32 hr)
{
    switch ((unsigned)hr) {
    case 0x80004005u: return "Unspecified error";
    case 0x8000000Au: return "The data necessary to complete this operation is not yet available.";
    case 0x80070057u: return "The parameter is incorrect.";
    case 0x80004001u: return "Not implemented";
    case 0x800401E4u: return "Invalid syntax";
    case 0x800C0005u: return "The system cannot locate the resource specified.";
    case 0x80072EE2u: return "The operation timed out";
    case 0x80072EE6u: return "The URL does not use a recognized protocol";
    case 0x80072EE7u: return "The server name or address could not be resolved";
    case 0x80072EFDu: return "A connection with the server could not be established";
    case 0x80072F45u: return "This method cannot be called until the Send method has been called";
    case 0x80072F76u: return "The requested header was not found";
    case 0x80072EF3u: return "The handle is in the wrong state for the requested operation";
    case 0x80072F8Fu: return "A security error occurred";
    }
    return 0;
}
static void herr(vb_i32 hr)
{
    char t[160];
    const char *s = htext(hr);
    if (s) snprintf(t, sizeof t, "%s\r\n", s);
    else snprintf(t, sizeof t, "System error: %d.\r\n", (int)hr);
    vb_raise_srv(hr, vb_sfromutf8("msxml3.dll"), vb_sfromutf8(t), 0);
}

/* ---------------------------------------------------------------- a request */
typedef struct { char *name, *value; } hdr;
typedef struct {                                 /* what one transfer gives (the thread of an asynchronous one) */
    int status; char *reason;
    hdr *h; int nh, ch;
    buf body, line;
    vb_i32 hr;                                   /* 0: done; else the error */
    int cancel, timedout; double last;
    long trecv;                                  /* ms without data before a time-out (0: none) */
} xres;
typedef struct {
    vbobjh h;
    int server;                                  /* ServerXMLHTTP (WinHTTP) / XMLHTTP (WinINet) */
    int state;                                   /* readyState 0 1 4 */
    char *method, *url, *user, *pass;
    int async;
    int failed, winerr;                          /* a send that failed: XMLHTTP's status is then WinINet's error */
    hdr *rq; int nrq, crq;                       /* the headers of the request, in order */
    xres r;
    long tresolve, tconnect, tsend, trecv;       /* setTimeouts (ms) */
    long opt_codepage, opt_escape, opt_certflags;
    char *proxy, *puser, *ppass;
    /* an asynchronous send */
    pthread_t th; int running; volatile int done;
    CURL *c; struct curl_slist *sl; buf out;
} xh;

vbobj vb_xml_doc_from(const unsigned char *p, long n, int parse);   /* (xml.c) */
static double now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void hdrs_free(hdr **h, int *n, int *c) { for (int i = 0; i < *n; i++) { free((*h)[i].name); free((*h)[i].value); } free(*h); *h = 0; *n = *c = 0; }
static void hdr_add(hdr **h, int *n, int *c, const char *name, int nl, const char *val, int vl)
{
    if (*n == *c) { *c = *c * 2 + 8; *h = realloc(*h, sizeof(hdr) * (size_t)*c); }
    char *a = malloc((size_t)nl + 1); memcpy(a, name, (size_t)nl); a[nl] = 0;
    char *b = malloc((size_t)vl + 1); memcpy(b, val, (size_t)vl); b[vl] = 0;
    (*h)[*n].name = a; (*h)[*n].value = b; (*n)++;
}
static void res_free(xres *r)
{
    free(r->reason); r->reason = 0;
    hdrs_free(&r->h, &r->nh, &r->ch);
    bfree(&r->body); bfree(&r->line);
    r->status = 0; r->hr = 0; r->cancel = r->timedout = 0;
}

static size_t cb_body(char *d, size_t a, size_t b, void *u)
{
    xres *r = (xres *)u;
    if (r->cancel) return 0;
    bput(&r->body, d, (long)(a * b));
    r->last = now_ms();
    return a * b;
}
static size_t cb_hdr(char *d, size_t a, size_t b, void *u)
{
    xres *r = (xres *)u;
    long n = (long)(a * b);
    r->last = now_ms();
    if (r->cancel) return 0;
    while (n > 0 && (d[n - 1] == '\n' || d[n - 1] == '\r')) n--;
    if (n >= 5 && !memcmp(d, "HTTP/", 5)) {          /* a status line: a new response (a redirect, 100 Continue) */
        hdrs_free(&r->h, &r->nh, &r->ch);
        bfree(&r->body);
        const char *sp = memchr(d, ' ', (size_t)n);
        int st = 0; const char *re = "";
        long rl = 0;
        if (sp) {
            st = atoi(sp + 1);
            const char *sp2 = memchr(sp + 1, ' ', (size_t)(n - (sp + 1 - d)));
            if (sp2) { re = sp2 + 1; rl = n - (sp2 + 1 - d); }
        }
        r->status = st;
        free(r->reason); r->reason = malloc((size_t)rl + 1); memcpy(r->reason, re, (size_t)rl); r->reason[rl] = 0;
        return a * b;
    }
    const char *col = memchr(d, ':', (size_t)n);
    if (col && n > 0) {
        const char *v = col + 1;
        while (v < d + n && (*v == ' ' || *v == '\t')) v++;
        hdr_add(&r->h, &r->nh, &r->ch, d, (int)(col - d), v, (int)(d + n - v));
    }
    return a * b;
}
static int cb_progress(void *u, long long dt, long long dn, long long ut, long long un)
{
    xres *r = (xres *)u;
    (void)dt; (void)dn; (void)ut; (void)un;
    if (r->cancel) return 1;
    if (r->trecv > 0 && now_ms() - r->last > (double)r->trecv) { r->timedout = 1; return 1; }
    return 0;
}

/* the known headers of a request keep the name the program gave; XMLHTTP sends the others in lower case */
static int known_req(const char *n)
{
    static const char *k[] = { "accept", "accept-charset", "accept-encoding", "accept-language", "authorization",
        "cache-control", "connection", "content-length", "content-type", "content-encoding", "content-language",
        "cookie", "date", "expect", "from", "host", "if-match", "if-modified-since", "if-none-match", "if-range",
        "if-unmodified-since", "max-forwards", "pragma", "proxy-authorization", "range", "referer", "te",
        "upgrade", "user-agent", "via", "warning", "soapaction" };
    for (size_t i = 0; i < sizeof k / sizeof *k; i++) if (!strcasecmp(n, k[i])) return 1;
    return 0;
}
static int rq_find(xh *x, const char *n) { for (int i = 0; i < x->nrq; i++) if (!strcasecmp(x->rq[i].name, n)) return i; return -1; }

/* the transfer (on the thread of the program, or its own for an asynchronous send) */
static void transfer(xh *x)
{
    xres *r = &x->r;
    r->last = now_ms();
    r->trecv = x->trecv;
    int rc = cu.perform(x->c);
    long code = 0;
    cu.getinfo(x->c, INFO_RESPONSE_CODE, &code);
    if (rc == 0) { if (code) r->status = (int)code; r->hr = 0; }
    else if (r->timedout || rc == 28) r->hr = H_TIMEOUT;
    else if (r->cancel) r->hr = H_FAIL;
    else if (rc == 1) r->hr = x->server ? H_PROTOCOL : H_SYNTAX;              /* CURLE_UNSUPPORTED_PROTOCOL */
    else if (rc == 3) r->hr = x->server ? H_PROTOCOL : H_SYNTAX;              /* CURLE_URL_MALFORMAT */
    else if (rc == 6) r->hr = x->server ? H_NAME : H_NORESOURCE;              /* COULDNT_RESOLVE_HOST */
    else if (rc == 35 || rc == 51 || rc == 58 || rc == 60 || rc == 77 || rc == 83 || rc == 90 || rc == 91)
        r->hr = x->server ? H_SECURE : H_NORESOURCE;                          /* TLS, certificates */
    else r->hr = x->server ? H_CONNECT : H_NORESOURCE;
    cu.cleanup(x->c); x->c = 0;
    if (x->sl) cu.slist_free(x->sl);
    x->sl = 0;
    bfree(&x->out);
}
static void *thread_main(void *u)
{
    xh *x = (xh *)u;
    transfer(x);
    __atomic_store_n(&x->done, 1, __ATOMIC_RELEASE);
    return 0;
}
/* an asynchronous send that ended: its result taken (readyState 4) */
static void settle(xh *x)
{
    if (!x->running) return;
    if (!__atomic_load_n(&x->done, __ATOMIC_ACQUIRE)) return;
    pthread_join(x->th, 0);
    x->running = 0;
    x->state = x->r.hr && x->server ? 1 : 4;
    if (x->r.hr) { x->failed = 1; x->winerr = x->r.hr == H_TIMEOUT ? 12002 : x->r.hr == H_NAME ? 12007 : 12029; }
}
static void stop(xh *x)                          /* abort / a new open / the end of the object */
{
    if (x->running) {
        x->r.cancel = 1;
        pthread_join(x->th, 0);
        x->running = 0;
    }
}

static void xh_clear(vbobj o)
{
    xh *x = (xh *)o;
    stop(x);
    res_free(&x->r);
    hdrs_free(&x->rq, &x->nrq, &x->crq);
    free(x->method); free(x->url); free(x->user); free(x->pass); free(x->proxy); free(x->puser); free(x->ppass);
    x->method = x->url = x->user = x->pass = x->proxy = x->puser = x->ppass = 0;
}
static void xh_init(vbobj o) { xh *x = (xh *)o; x->tconnect = 0; x->trecv = 0; }
static void xs_init(vbobj o)
{
    xh *x = (xh *)o;
    x->server = 1;
    x->tresolve = 0; x->tconnect = 60000; x->tsend = 30000; x->trecv = 30000;      /* (WinHTTP's) */
    x->opt_codepage = 65001; x->opt_certflags = 13056;
}

static char *argstr(vbvar v) { vbs s = vb_v2s(v); return vb_errpend ? sdup("") : sdup(vb_stoutf8(s)); }
static int has_scheme(const char *u, const char *s) { size_t n = strlen(s); return !strncasecmp(u, s, n); }

/* open(method, url, async, user, password) */
static void x_open(xh *x, vb_i32 argc, vbvar *argv)
{
    if (argc < 2) { vb_raise(450); return; }
    stop(x);
    res_free(&x->r);
    hdrs_free(&x->rq, &x->nrq, &x->crq);
    char *m = argstr(argv[0]), *u = argstr(argv[1]);
    if (vb_errpend) { free(m); free(u); return; }
    int async = argc > 2 && !vb_ismissing(argv[2]) ? vb_v2bool(argv[2]) != 0 : (x->server ? 0 : 1);
    char *user = argc > 3 && !vb_ismissing(argv[3]) && argv[3].vt != VT_NULL ? argstr(argv[3]) : 0;
    char *pass = argc > 4 && !vb_ismissing(argv[4]) && argv[4].vt != VT_NULL ? argstr(argv[4]) : 0;
    if (x->server && !has_scheme(u, "http://") && !has_scheme(u, "https://")) {
        free(m); free(u); free(user); free(pass);
        x->state = 0;
        herr(H_PROTOCOL);
        return;
    }
    free(x->method); free(x->url); free(x->user); free(x->pass);
    x->method = m; x->url = u; x->user = user; x->pass = pass; x->async = async;
    x->state = 1; x->failed = 0;
}

static void x_setheader(xh *x, vb_i32 argc, vbvar *argv)
{
    if (argc < 2) { vb_raise(450); return; }
    if (x->state != 1 || x->running) { herr(H_FAIL); return; }
    char *n = argstr(argv[0]), *v = argstr(argv[1]);
    if (!x->server && !known_req(n)) for (char *p = n; *p; p++) *p = (char)tolower((unsigned char)*p);
    int k = rq_find(x, n);
    if (k >= 0 && x->server) { free(x->rq[k].value); x->rq[k].value = v; free(n); return; }
    if (k >= 0) {                                /* (WinINet adds the value to the header there) */
        size_t a = strlen(x->rq[k].value), b = strlen(v);
        x->rq[k].value = realloc(x->rq[k].value, a + b + 3);
        memcpy(x->rq[k].value + a, ", ", 2); memcpy(x->rq[k].value + a + 2, v, b + 1);
        free(n); free(v); return;
    }
    if (x->nrq == x->crq) { x->crq = x->crq * 2 + 8; x->rq = realloc(x->rq, sizeof(hdr) * (size_t)x->crq); }
    x->rq[x->nrq].name = n; x->rq[x->nrq].value = v; x->nrq++;
}

/* the body of send: bytes; *text: a String (or a number) as UTF-8, *ascii: only characters < 128 */
static int body_of(vbvar v, buf *out, int *text, int *ascii)
{
    *text = 0; *ascii = 1;
    if (vb_ismissing(v) || v.vt == VT_EMPTY || v.vt == VT_NULL) return 1;
    if (v.vt == (VT_ARRAY | VT_UI1)) {
        vbarr *a = vb_v_arrptr(v);
        if (vb_errpend) return 0;
        if (a && a->nd && a->n > 0) bput(out, a->data, a->n);
        return 1;
    }
    if (v.vt & VT_ARRAY) { herr(H_INVALIDARG); return 0; }
    if (v.vt == VT_DISPATCH) {                   /* a DOMDocument: its xml */
        vbvar s = vb_late_o(v.u.o, "xml", VBM_GET, 0, 0);
        if (vb_errpend) return 0;
        bputs(out, vb_stoutf8(vb_v2s(s)));
        return 1;
    }
    vbs s = vb_v2s(v);
    if (vb_errpend) return 0;
    const char *u = vb_stoutf8(s);
    for (const unsigned char *p = (const unsigned char *)u; *p; p++) if (*p >= 0x80) { *ascii = 0; break; }
    bputs(out, u);
    *text = 1;
    return 1;
}

static void x_send(xh *x, vb_i32 argc, vbvar *argv)
{
    if (x->state != 1 || x->running) { herr(H_FAIL); return; }
    if (!curl_load()) { herr(x->server ? H_CONNECT : H_NORESOURCE); return; }
    buf body = { 0 };
    int text = 0, ascii = 1;
    if (!body_of(argc > 0 ? argv[0] : vb_v_missing(), &body, &text, &ascii)) { bfree(&body); return; }
    int with_body = body.n > 0 || (argc > 0 && !vb_ismissing(argv[0]) && argv[0].vt != VT_EMPTY && argv[0].vt != VT_NULL);
    int head = !strcasecmp(x->method, "HEAD"), get = !strcasecmp(x->method, "GET");
    if (get || head) with_body = 0;
    res_free(&x->r);
    CURL *c = cu.init();
    if (!c) { bfree(&body); herr(H_FAIL); return; }
    x->c = c;
    cu.setopt(c, O_URL, x->url);
    cu.setopt(c, O_NOSIGNAL, 1L);
    cu.setopt(c, O_FOLLOWLOCATION, 1L);
    cu.setopt(c, O_MAXREDIRS, 10L);
    cu.setopt(c, O_WRITEFUNCTION, cb_body); cu.setopt(c, O_WRITEDATA, &x->r);
    cu.setopt(c, O_HEADERFUNCTION, cb_hdr); cu.setopt(c, O_HEADERDATA, &x->r);
    cu.setopt(c, O_NOPROGRESS, 0L);
    cu.setopt(c, O_XFERINFOFUNCTION, cb_progress); cu.setopt(c, O_XFERINFODATA, &x->r);
    cu.setopt(c, O_USERAGENT, x->server ? "Mozilla/4.0 (compatible; Win32; WinHttp.WinHttpRequest.5)"
                                        : "Mozilla/4.0 (compatible; MSIE 7.0; Windows NT 6.1; Trident/7.0)");
    if (x->tconnect > 0) cu.setopt(c, O_CONNECTTIMEOUT_MS, x->tconnect);
    if (head) cu.setopt(c, O_NOBODY, 1L);
    else if (!get) cu.setopt(c, O_CUSTOMREQUEST, x->method);
    if (x->user) {
        cu.setopt(c, O_USERNAME, x->user);
        cu.setopt(c, O_PASSWORD, x->pass ? x->pass : "");
        cu.setopt(c, O_HTTPAUTH, (long)~16L);    /* CURLAUTH_ANY (not the DIGEST_IE bit) */
    }
    if (x->proxy) {
        cu.setopt(c, O_PROXY, x->proxy);
        if (x->puser) { cu.setopt(c, O_PROXYUSERNAME, x->puser); cu.setopt(c, O_PROXYPASSWORD, x->ppass ? x->ppass : ""); }
    }
    const char *ca = getenv("VBRT_CA_FILE");     /* (the certificates the tests trust) */
    if (ca && *ca) cu.setopt(c, O_CAINFO, ca);
    if (x->server && (x->opt_certflags & 13056) == 13056) { cu.setopt(c, O_SSL_VERIFYPEER, 0L); cu.setopt(c, O_SSL_VERIFYHOST, 0L); }
    /* the headers: ServerXMLHTTP sends the Content-Type first (with "; Charset=UTF-8" for a String of ASCII) */
    struct curl_slist *sl = 0;
    char line[4096];
    int ct = rq_find(x, "Content-Type");
    if (x->server && with_body) {
        if (ct >= 0) {
            const char *v = x->rq[ct].value;
            if (text && ascii && !strcasestr(v, "charset")) snprintf(line, sizeof line, "Content-Type: %s; Charset=UTF-8", v);
            else snprintf(line, sizeof line, "Content-Type: %s", v);
            sl = cu.append(sl, line);
        } else if (text && ascii) sl = cu.append(sl, "Content-Type: text/plain; Charset=UTF-8");
    }
    for (int i = 0; i < x->nrq; i++) {
        if (x->server && with_body && i == ct) continue;
        snprintf(line, sizeof line, "%s: %s", x->rq[i].name, x->rq[i].value);
        sl = cu.append(sl, line);
    }
    if (ct < 0 || !with_body) sl = cu.append(sl, "Content-Type:");    /* (none of curl's own) */
    sl = cu.append(sl, "Expect:");
    if (!with_body && !get && !head && rq_find(x, "Content-Length") < 0) sl = cu.append(sl, "Content-Length: 0");
    x->sl = sl;
    cu.setopt(c, O_HTTPHEADER, sl);
    x->out = body;
    if (with_body) {
        if (!x->out.p) bput(&x->out, "", 0);
        cu.setopt(c, O_POSTFIELDSIZE, (long)x->out.n);
        cu.setopt(c, O_POSTFIELDS, x->out.p);
        if (!strcasecmp(x->method, "POST")) cu.setopt(c, O_POST, 1L);
    }
    if (x->async && x->server) {             /* (XMLHTTP: the transfer now, readyState 4 when send returns: a
                                                program polls readyState with DoEvents until then) */
        x->done = 0;
        if (pthread_create(&x->th, 0, thread_main, x) == 0) { x->running = 1; return; }
    }
    transfer(x);
    if (x->r.hr) {
        x->state = x->server ? 1 : 4;
        x->failed = 1;
        x->winerr = x->r.hr == H_TIMEOUT ? 12002 : x->r.hr == H_NORESOURCE && strstr(x->url, "://") ? 12029 : 0;
        herr(x->r.hr);
        return;
    }
    x->state = 4;
}

/* ---------------------------------------------------------------- the response */
static const char *resp_header(xh *x, const char *name)
{
    for (int i = 0; i < x->r.nh; i++) if (!strcasecmp(x->r.h[i].name, name)) return x->r.h[i].value;
    return 0;
}
/* WinHTTP gives the headers it knows in the order of HTTP_HEADER_ID (http.h), the others as they came */
static int winhttp_rank(const char *n)
{
    static const char *k[] = { "cache-control", "connection", "date", "keep-alive", "pragma", "trailer",
        "transfer-encoding", "upgrade", "via", "warning", "allow", "content-length", "content-type",
        "content-encoding", "content-language", "content-location", "content-md5", "content-range", "expires",
        "last-modified", "accept-ranges", "age", "etag", "location", "proxy-authenticate", "retry-after", "server",
        "set-cookie", "vary", "www-authenticate" };
    for (int i = 0; i < (int)(sizeof k / sizeof *k); i++) if (!strcasecmp(n, k[i])) return i;
    return 1000;
}
static vbvar all_headers(xh *x)
{
    buf b = { 0 };
    bputs(&b, "");
    if (!x->server) {
        for (int i = 0; i < x->r.nh; i++) { bputs(&b, x->r.h[i].name); bputs(&b, ": "); bputs(&b, x->r.h[i].value); bputs(&b, "\r\n"); }
    } else {
        for (int rk = 0; rk <= 30; rk++)          /* (30: the others) */
            for (int i = 0; i < x->r.nh; i++) {
                int k = winhttp_rank(x->r.h[i].name);
                if (k != rk && !(rk == 30 && k == 1000)) continue;
                bputs(&b, x->r.h[i].name); bputs(&b, ": "); bputs(&b, x->r.h[i].value); bputs(&b, "\r\n");
            }
    }
    bputs(&b, "\r\n");
    vbvar r = vb_v_s(vb_sfromutf8(b.p));
    bfree(&b);
    return r;
}

/* the text of the body: the charset of the Content-Type, else a BOM, else UTF-8 (bytes that are not: error) */
static char *conv(const char *from, const char *p, long n, int *ok)
{
    *ok = 0;
    iconv_t cd = iconv_open("UTF-8", from);
    if (cd == (iconv_t)-1) return 0;
    size_t cap = (size_t)n * 4 + 16, il = (size_t)n, ol = cap;
    char *out = malloc(cap + 1), *op = out;
    char *ip = (char *)p;
    if (iconv(cd, &ip, &il, &op, &ol) == (size_t)-1) { iconv_close(cd); free(out); return 0; }
    iconv_close(cd);
    *op = 0;
    *ok = 1;
    return out;
}
static int utf8_ok(const unsigned char *p, long n)
{
    for (long i = 0; i < n;) {
        unsigned c = p[i];
        int k = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
        if (k < 0 || (k == 1 && c < 0xC2)) return 0;
        for (int j = 1; j <= k; j++) if (i + j >= n || (p[i + j] & 0xC0) != 0x80) return 0;
        i += k + 1;
    }
    return 1;
}
static vbvar response_text(xh *x)
{
    const char *p = x->r.body.p ? x->r.body.p : "";
    long n = x->r.body.n;
    const char *ct = resp_header(x, "Content-Type");
    char cs[64] = "";
    const char *q = ct ? strcasestr(ct, "charset=") : 0;
    if (q) {
        q += 8;
        if (*q == '"') q++;
        int k = 0;
        while (q[k] && q[k] != ';' && q[k] != '"' && q[k] != ' ' && k < 63) { cs[k] = q[k]; k++; }
        cs[k] = 0;
    }
    const unsigned char *u = (const unsigned char *)p;
    if (n >= 2 && ((u[0] == 0xFF && u[1] == 0xFE) || (u[0] == 0xFE && u[1] == 0xFF))) {
        int ok; char *t = conv(u[0] == 0xFF ? "UTF-16LE" : "UTF-16BE", p + 2, n - 2, &ok);
        if (ok) { vbvar r = vb_v_s(vb_sfromutf8(t)); free(t); return r; }
    }
    if (n >= 3 && u[0] == 0xEF && u[1] == 0xBB && u[2] == 0xBF) { p += 3; n -= 3; cs[0] = 0; }
    if (cs[0] && strcasecmp(cs, "utf-8") && strcasecmp(cs, "utf8")) {
        int ok; char *t = conv(cs, p, n, &ok);
        if (ok) { vbvar r = vb_v_s(vb_sfromutf8(t)); free(t); return r; }
    }
    if (!utf8_ok((const unsigned char *)p, n) || memchr(p, 0, (size_t)n)) { herr(H_BADTEXT); return vb_v_empty(); }
    return vb_v_s(vb_sfromutf8(p));
}
static vbvar response_body(xh *x)
{
    long n = x->r.body.n;
    vbarr a = { 0 };
    if (n == 0) {
        if (x->server || strcasecmp(x->method, "HEAD")) return vb_v_empty();
        vb_aempty(&a, 1, VBA_PLAIN);             /* (XMLHTTP, HEAD: an array of no bytes) */
    } else {
        vb_adim(&a, 1, VBA_PLAIN, 0, 1, (vb_i32)0, (vb_i32)(n - 1));
        memcpy(a.data, x->r.body.p, (size_t)n);
    }
    vbvar r = vb_v_arr(&a, VT_UI1);
    vb_afree(&a);
    return r;
}
static vbvar response_xml(xh *x)
{
    const char *ct = resp_header(x, "Content-Type");
    int isxml = ct && (strcasestr(ct, "/xml") || strcasestr(ct, "+xml"));
    vbobj d = vb_xml_doc_from((const unsigned char *)(x->r.body.p ? x->r.body.p : ""), x->r.body.n, isxml);
    return vb_vtmp(vb_v_obj(d));
}

static vbvar xh_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xh *x = (xh *)o;
    *found = 1;
    if (!strcmp(name, "open")) { x_open(x, argc, argv); return vb_v_empty(); }
    if (!strcmp(name, "send")) { x_send(x, argc, argv); return vb_v_empty(); }
    if (!strcmp(name, "setrequestheader")) { x_setheader(x, argc, argv); return vb_v_empty(); }
    if (!strcmp(name, "readystate")) { settle(x); return vb_v_l(x->state); }
    if (!strcmp(name, "abort")) {
        stop(x);
        res_free(&x->r);
        x->state = 0; x->failed = 0;
        return vb_v_empty();
    }
    /* what the response pieces give: before open, before send, while an asynchronous send goes, after a send that
       failed (XMLHTTP: WinINet's error as the status and nothing else; ServerXMLHTTP: errors), after the response */
    int resp = !strcmp(name, "status") ? 1 : !strcmp(name, "statustext") ? 2 : !strcmp(name, "responsetext") ? 3 :
               !strcmp(name, "responsebody") ? 4 : !strcmp(name, "responsexml") ? 5 : !strcmp(name, "getallresponseheaders") ? 6 :
               !strcmp(name, "getresponseheader") ? 7 : !strcmp(name, "responsestream") ? 8 : 0;
    if (resp) {
        if (resp == 7 && argc < 1) { vb_raise(450); return vb_v_empty(); }
        settle(x);
        if (resp == 8) { herr(H_NOTIMPL); return vb_v_empty(); }
        if (x->failed && !x->running) {
            if (!x->server) {
                switch (resp) {
                case 1: return vb_v_l(x->winerr);
                case 4: return vb_v_empty();
                case 5: return vb_vtmp(vb_v_obj(vb_xml_doc_from((const unsigned char *)"", 0, 0)));
                default: return vb_v_s(vb_sfromutf8(""));
                }
            }
            herr(resp <= 2 ? H_PENDING : resp >= 6 ? H_STATE : H_FAIL);
            return vb_v_empty();
        }
        if (x->state != 4 || x->running) {
            vb_i32 hr = H_FAIL;
            if (x->state == 0 && !x->server && (resp >= 3 && resp <= 5)) hr = H_PENDING;
            else if (x->state == 1 && x->server && (resp <= 2 || resp == 7)) hr = x->running ? H_PENDING : H_BEFORESEND;
            herr(hr);
            return vb_v_empty();
        }
        switch (resp) {
        case 1: return vb_v_l(x->r.status);
        case 2: return vb_v_s(vb_sfromutf8(x->r.reason ? x->r.reason : ""));
        case 3: return response_text(x);
        case 4: return response_body(x);
        case 5: return response_xml(x);
        case 6: return all_headers(x);
        default: {
            char *n = argstr(argv[0]);
            const char *v = resp_header(x, n);
            free(n);
            if (!v && x->server) { herr(H_NOHEADER); return vb_v_empty(); }
            return vb_v_s(vb_sfromutf8(v ? v : ""));
        }
        }
    }
    if (!strcmp(name, "onreadystatechange")) return vb_v_empty();
    if (x->server) {
        if (!strcmp(name, "settimeouts")) {
            if (argc < 4) { vb_raise(450); return vb_v_empty(); }
            long t[4];
            for (int i = 0; i < 4; i++) t[i] = vb_v2l(argv[i]);
            if (vb_errpend) return vb_v_empty();
            x->tresolve = t[0]; x->tconnect = t[1]; x->tsend = t[2]; x->trecv = t[3];
            return vb_v_empty();
        }
        if (!strcmp(name, "waitforresponse")) {
            double secs = argc > 0 && !vb_ismissing(argv[0]) ? vb_v2d(argv[0]) : -1;
            if (!x->running) { settle(x); return vb_v_bool(-1); }
            double end = now_ms() + secs * 1000;
            while (!__atomic_load_n(&x->done, __ATOMIC_ACQUIRE)) {
                if (secs >= 0 && now_ms() >= end) return vb_v_bool(0);
                usleep(5000);
            }
            settle(x);
            return vb_v_bool(-1);
        }
        if (!strcmp(name, "getoption") || !strcmp(name, "setoption")) {
            if (argc < (name[0] == 's' ? 2 : 1)) { vb_raise(450); return vb_v_empty(); }
            vb_i32 k = vb_v2l(argv[0]);
            if (vb_errpend) return vb_v_empty();
            long *p = k == 0 ? &x->opt_codepage : k == 1 ? &x->opt_escape : k == 2 ? &x->opt_certflags : 0;
            if (!p) { herr(H_INVALIDARG); return vb_v_empty(); }
            if (name[0] == 's') { *p = k == 1 ? (vb_v2bool(argv[1]) != 0) : vb_v2l(argv[1]); return vb_v_empty(); }
            return k == 1 ? vb_v_bool(*p ? -1 : 0) : vb_v_l((vb_i32)*p);
        }
        if (!strcmp(name, "setproxy")) {
            free(x->proxy); x->proxy = 0;
            if (argc > 1 && !vb_ismissing(argv[1])) {
                char *s = argstr(argv[1]);
                if (vb_v2l(argv[0]) == 2 && *s) x->proxy = s; else free(s);
            }
            return vb_v_empty();
        }
        if (!strcmp(name, "setproxycredentials")) {
            if (argc < 2) { vb_raise(450); return vb_v_empty(); }
            free(x->puser); free(x->ppass);
            x->puser = argstr(argv[0]); x->ppass = argstr(argv[1]);
            return vb_v_empty();
        }
    }
    (void)kind;
    *found = 0;
    return vb_v_empty();
}

const vb_class vb_cls_xml_xmlhttp = { "IXMLHTTPRequest", sizeof(xh), xh_init, 0, xh_clear, 0, 0, 0, 0, 0, 0, xh_member };
const vb_class vb_cls_xml_serverxmlhttp = { "IServerXMLHTTPRequest", sizeof(xh), xs_init, 0, xh_clear, 0, 0, 0, 0, 0, 0, xh_member };

/* CreateObject("Microsoft.XMLHTTP", "MSXML2.ServerXMLHTTP.6.0" ...): the class, or 0 (low: lower case) */
const vb_class *vb_xmlhttp_progid(const char *low)
{
    char p[128]; snprintf(p, sizeof p, "%s", low);
    for (int k = 0; k < 2; k++) {               /* ".3.0", ".6.0", ".3": the version does not matter */
        size_t n = strlen(p);
        if (n > 2 && p[n - 2] == '.' && isdigit((unsigned char)p[n - 1])) p[n - 2] = 0;
    }
    if (!strcmp(p, "microsoft.xmlhttp") || !strcmp(p, "msxml2.xmlhttp") || !strcmp(p, "msxml.xmlhttprequest"))
        return &vb_cls_xml_xmlhttp;
    if (!strcmp(p, "msxml2.serverxmlhttp")) return &vb_cls_xml_serverxmlhttp;
    return 0;
}
int vb_xmlhttp_obj(vbobj o) { const vb_class *c = o ? o->cls : 0; return c == &vb_cls_xml_xmlhttp || c == &vb_cls_xml_serverxmlhttp; }
#endif
