/* wininet.inc - WinINet for the Declares of programs on Linux (part of winapi.inc / dll.c): the HTTP(S) and FTP
 * procedures that VB6 programs call most (Planet Source Code corpus: InternetOpen 25 programs, InternetReadFile 22,
 * InternetOpenUrl 18, InternetConnect 12, HttpOpenRequest / HttpSendRequest 10, HttpQueryInfo 5, the Ftp... ones),
 * over the HTTP and FTP clients of the Inet control (inet.c), synchronous as WinINet is without
 * INTERNET_FLAG_ASYNC. The errors are those of WinINet (12007 name not resolved, 12029 cannot connect ...), in
 * Err.LastDllError. On Windows the program calls the real wininet.dll.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

/* inet.c */
void *lbinet_conn_new(void);
void lbinet_conn_free(void *c);
void *lbinet_http(void *conn, int https, int openurl, const char *method, const char *host, int port, const char *path,
                  const char *user, const char *pass, const char *hdrs, const char *data, int ndata, int timeout,
                  int access, const char *proxy);
void *lbinet_ftp(void *session, const char *op, const char *a1, const char *a2, int timeout);
void *lbinet_ftpurl(const char *host, int port, const char *path, const char *user, const char *pass, int timeout);
int lbinet_event(void *p);
int lbinet_done(void *p);
int lbinet_ok(void *p);
int lbinet_code(void *p);
const char *lbinet_info(void *p);
const char *lbinet_body(void *p, long *n);
const char *lbinet_headers(void *p);
void *lbinet_take_conn(void *p);
void *lbinet_take_ftp(void *p);
void lbinet_release(void *p);
void *lbinet_ftp_new(void);
void lbinet_ftp_free(void *f);
int lbinet_ftp_open(void *f, const char *host, int port, const char *user, const char *pass, int timeout);
void lbinet_ftp_passive(void *f, int on);
int lbinet_ftp_isopen(void *f);

enum { WI_SESSION = 1, WI_CONNECT, WI_REQUEST };
typedef struct wi_h {
    int kind, used;
    /* the session */
    char agent[256], proxy[512]; int access;
    /* the connection */
    int session, service, port;
    char host[256], user[256], pass[256];
    void *ftp;                                  /* FTP: the session of inet.c */
    /* the request */
    int conn, https;
    char method[32], path[2048];
    char *hdrs;                                 /* the headers to send */
    void *r;                                    /* the answer (inet.c) */
    long pos;                                   /* InternetReadFile */
} wi_h;
static wi_h *wi_tab;
static int wi_n;
static char wi_info[2048];                      /* InternetGetLastResponseInfo */
#define WI_BASE 0x00CC0000

static int wi_new(int kind)
{
    for (int i = 0; i < wi_n; i++) if (!wi_tab[i].used) { memset(&wi_tab[i], 0, sizeof *wi_tab); wi_tab[i].used = 1; wi_tab[i].kind = kind; return i; }
    wi_h *t = (wi_h *)realloc(wi_tab, sizeof *wi_tab * (size_t)(wi_n + 16));
    if (!t) return -1;
    wi_tab = t;
    memset(wi_tab + wi_n, 0, sizeof *wi_tab * 16);
    wi_n += 16;
    return wi_new(kind);
}
static wi_h *wi_get(vb_i64 h, int kind)
{
    vb_i64 i = h - WI_BASE;
    if (i < 0 || i >= wi_n || !wi_tab[i].used || (kind && wi_tab[i].kind != kind)) return 0;
    return &wi_tab[i];
}
static vb_i64 wi_handle(int i) { return i < 0 ? 0 : WI_BASE + i; }
static void wi_free(wi_h *h)
{
    if (h->r) lbinet_release(h->r);
    if (h->ftp) lbinet_ftp_free(h->ftp);
    free(h->hdrs);
    memset(h, 0, sizeof *h);
}
/* inet.c's AccessType: 0 the system's, 1 direct, 2 a named proxy (WinINet: 0 / 4 preconfig, 1 direct, 3 proxy) */
static int wi_access(int a) { return a == 1 ? 1 : a == 3 ? 2 : 0; }
/* a request of inet.c to its end (WinINet is synchronous) */
static void *wi_wait(void *r)
{
    while (!lbinet_done(r)) {
        while (lbinet_event(r) >= 0) {}
        usleep(5000);
    }
    while (lbinet_event(r) >= 0) {}
    snprintf(wi_info, sizeof wi_info, "%s", lbinet_info(r));
    return r;
}
/* "http://user:pass@host:port/path" */
static int wi_url(const char *url, char *scheme, char *host, int *port, char *path, char *user, char *pass)
{
    const char *p = strstr(url, "://");
    if (!p) return 0;
    snprintf(scheme, 16, "%.*s", (int)(p - url) < 15 ? (int)(p - url) : 15, url);
    for (char *q = scheme; *q; q++) *q = (char)tolower((unsigned char)*q);
    p += 3;
    const char *slash = strchr(p, '/'), *end = slash ? slash : p + strlen(p);
    const char *at = memchr(p, '@', (size_t)(end - p));
    user[0] = pass[0] = 0;
    if (at) {
        const char *colon = memchr(p, ':', (size_t)(at - p));
        if (colon) { snprintf(user, 256, "%.*s", (int)(colon - p), p); snprintf(pass, 256, "%.*s", (int)(at - colon - 1), colon + 1); }
        else snprintf(user, 256, "%.*s", (int)(at - p), p);
        p = at + 1;
    }
    const char *colon = memchr(p, ':', (size_t)(end - p));
    *port = !strcmp(scheme, "https") ? 443 : !strcmp(scheme, "ftp") ? 21 : 80;
    if (colon) { snprintf(host, 256, "%.*s", (int)(colon - p), p); *port = atoi(colon + 1); }
    else snprintf(host, 256, "%.*s", (int)(end - p), p);
    snprintf(path, 2048, "%s", slash ? slash : "/");
    return host[0] != 0;
}
static char *wi_hdrs(args *x, int i, int ilen)
{
    const char *h = a_str(x, i);
    if (!h || !*h) return 0;
    vb_i64 n = a_int(x, ilen);
    size_t l = n < 0 || n > (vb_i64)strlen(h) ? strlen(h) : (size_t)n;
    char *o = (char *)malloc(l + 3);
    memcpy(o, h, l); o[l] = 0;
    if (l < 2 || strcmp(o + l - 2, "\r\n")) strcat(o, "\r\n");
    return o;
}

/* InternetOpenA(agent, access, proxy, bypass, flags) */
static vb_i64 wi_InternetOpenA(args *x)
{
    int i = wi_new(WI_SESSION);
    if (i < 0) return seterr(8, 0);
    const char *a = a_str(x, 0), *p = a_str(x, 2);
    snprintf(wi_tab[i].agent, sizeof wi_tab[i].agent, "%s", a ? a : "");
    snprintf(wi_tab[i].proxy, sizeof wi_tab[i].proxy, "%s", p ? p : "");
    wi_tab[i].access = (int)a_int(x, 1);
    return seterr(0, wi_handle(i));
}
/* an HTTP request of a request handle, sent */
static int wi_send(wi_h *q, const char *data, int ndata, int openurl)
{
    wi_h *c = wi_get(q->conn, WI_CONNECT);
    wi_h *s = c ? wi_get(c->session, WI_SESSION) : 0;
    if (!c || !s) return 6;
    if (q->r) { lbinet_release(q->r); q->r = 0; }
    q->pos = 0;
    void *r = lbinet_http(0, q->https, openurl, q->method[0] ? q->method : "GET", c->host, c->port, q->path, c->user,
                          c->pass, q->hdrs ? q->hdrs : "", data, ndata, 60, wi_access(s->access), s->proxy);
    wi_wait(r);
    if (!lbinet_ok(r)) { int e = lbinet_code(r); lbinet_release(r); return e ? e : 12029; }
    void *kept = lbinet_take_conn(r);
    if (kept) lbinet_conn_free(kept);
    q->r = r;
    return 0;
}
/* InternetOpenUrlA(session, url, headers, headers length, flags, context): http(s) and ftp */
static vb_i64 wi_InternetOpenUrlA(args *x)
{
    wi_h *s = wi_get(a_int(x, 0), WI_SESSION);
    const char *url = a_str(x, 1);
    if (!s || !url) return seterr(6, 0);
    char scheme[16], host[256], path[2048], user[256], pass[256];
    int port;
    if (!wi_url(url, scheme, host, &port, path, user, pass)) return seterr(12006, 0);   /* UNRECOGNIZED_SCHEME */
    vb_i64 sh = a_int(x, 0);
    if (!strcmp(scheme, "ftp")) {
        int i = wi_new(WI_REQUEST);
        if (i < 0) return seterr(8, 0);
        void *r = wi_wait(lbinet_ftpurl(host, port, path, user[0] ? user : "anonymous", pass, 60));
        if (!lbinet_ok(r)) { int e = lbinet_code(r); lbinet_release(r); wi_tab[i].used = 0; return seterr(e ? e : 12029, 0); }
        wi_tab[i].r = r;
        return seterr(0, wi_handle(i));
    }
    if (strcmp(scheme, "http") && strcmp(scheme, "https")) return seterr(12006, 0);
    int ci = wi_new(WI_CONNECT);
    if (ci < 0) return seterr(8, 0);
    int qi = wi_new(WI_REQUEST);               /* (both first: wi_new may move the table) */
    if (qi < 0) { wi_free(&wi_tab[ci]); return seterr(8, 0); }
    wi_h *c = &wi_tab[ci], *q = &wi_tab[qi];
    c->session = (int)sh; c->service = 3; c->port = port;
    snprintf(c->host, sizeof c->host, "%s", host);
    snprintf(c->user, sizeof c->user, "%s", user);
    snprintf(c->pass, sizeof c->pass, "%s", pass);
    q->conn = (int)wi_handle(ci); q->https = !strcmp(scheme, "https");
    snprintf(q->method, sizeof q->method, "GET");
    snprintf(q->path, sizeof q->path, "%s", path);
    q->hdrs = wi_hdrs(x, 2, 3);
    int e = wi_send(q, 0, 0, 1);
    q->conn = 0;
    wi_free(&wi_tab[ci]);                       /* (the request keeps what it needs: its answer) */
    if (e) { wi_free(q); return seterr(e, 0); }
    return seterr(0, wi_handle(qi));
}
/* InternetReadFile(handle, buffer, bytes to read, ByRef bytes read) */
static vb_i64 wi_InternetReadFile(args *x)
{
    wi_h *q = wi_get(a_int(x, 0), WI_REQUEST);
    vb_i64 n = a_int(x, 2);
    char *buf = (char *)a_ptr(x, 1, (vb_i32)(n > 0 ? n : 1));
    vb_i32 *got = a_long(x, 3);
    if (got) *got = 0;
    if (!q || !q->r) return seterr(6, 0);
    long len;
    const char *body = lbinet_body(q->r, &len);
    long k = len - q->pos;
    if (k > n) k = (long)n;
    if (k < 0) k = 0;
    if (k && buf) memcpy(buf, body + q->pos, (size_t)k);
    q->pos += k;
    if (got) *got = (vb_i32)k;
    return seterr(0, 1);
}
/* InternetCloseHandle(handle): a session closes its connections, a connection its requests */
static vb_i64 wi_InternetCloseHandle(args *x)
{
    vb_i64 h = a_int(x, 0);
    wi_h *w = wi_get(h, 0);
    if (!w) return seterr(6, 0);
    for (int i = 0; i < wi_n; i++) {
        wi_h *o = &wi_tab[i];
        if (o->used && ((o->kind == WI_CONNECT && o->session == h) || (o->kind == WI_REQUEST && o->conn == h))) {
            vb_i64 oh = wi_handle(i);
            for (int j = 0; j < wi_n; j++) if (wi_tab[j].used && wi_tab[j].kind == WI_REQUEST && wi_tab[j].conn == oh) wi_free(&wi_tab[j]);
            wi_free(o);
        }
    }
    wi_free(w);
    return seterr(0, 1);
}
/* InternetConnectA(session, server, port, user, password, service: 1 FTP 3 HTTP, flags, context) */
static vb_i64 wi_InternetConnectA(args *x)
{
    vb_i64 sh = a_int(x, 0);
    wi_h *s = wi_get(sh, WI_SESSION);
    const char *server = a_str(x, 1), *u = a_str(x, 3), *p = a_str(x, 4);
    if (!s || !server) return seterr(6, 0);
    int i = wi_new(WI_CONNECT);
    if (i < 0) return seterr(8, 0);
    wi_h *c = &wi_tab[i];
    c->session = (int)sh; c->service = (int)a_int(x, 5);
    int port = (int)a_int(x, 2);
    c->port = port ? port : c->service == 1 ? 21 : 80;
    snprintf(c->host, sizeof c->host, "%s", server);
    snprintf(c->user, sizeof c->user, "%s", u ? u : "");
    snprintf(c->pass, sizeof c->pass, "%s", p ? p : "");
    if (c->service == 1) {                      /* FTP: the session opens now, as WinINet does */
        c->ftp = lbinet_ftp_new();
        int e = lbinet_ftp_open(c->ftp, c->host, c->port, c->user[0] ? c->user : "anonymous", c->pass, 60);
        if (e) { wi_free(c); return seterr(e, 0); }
        lbinet_ftp_passive(c->ftp, (a_int(x, 6) & 0x08000000) != 0);      /* INTERNET_FLAG_PASSIVE */
    }
    return seterr(0, wi_handle(i));
}
/* HttpOpenRequestA(connection, verb, object, version, referrer, accept types, flags, context) */
static vb_i64 wi_HttpOpenRequestA(args *x)
{
    vb_i64 ch = a_int(x, 0);
    wi_h *c = wi_get(ch, WI_CONNECT);
    if (!c) return seterr(6, 0);
    int i = wi_new(WI_REQUEST);
    if (i < 0) return seterr(8, 0);
    wi_h *q = &wi_tab[i];
    const char *verb = a_str(x, 1), *obj = a_str(x, 2), *ref = a_str(x, 4);
    q->conn = (int)ch;
    q->https = (a_int(x, 6) & 0x00800000) != 0 || c->port == 443;          /* INTERNET_FLAG_SECURE */
    snprintf(q->method, sizeof q->method, "%s", verb && *verb ? verb : "GET");
    snprintf(q->path, sizeof q->path, "%s%s", obj && *obj == '/' ? "" : "/", obj ? obj : "");
    if (ref && *ref) {
        size_t l = strlen(ref) + 16;
        q->hdrs = (char *)malloc(l);
        snprintf(q->hdrs, l, "Referer: %s\r\n", ref);
    }
    return seterr(0, wi_handle(i));
}
/* HttpAddRequestHeadersA(request, headers, length, modifiers) */
static vb_i64 wi_HttpAddRequestHeadersA(args *x)
{
    wi_h *q = wi_get(a_int(x, 0), WI_REQUEST);
    if (!q) return seterr(6, 0);
    char *h = wi_hdrs(x, 1, 2);
    if (!h) return seterr(87, 0);
    size_t a = q->hdrs ? strlen(q->hdrs) : 0;
    char *n = (char *)realloc(q->hdrs, a + strlen(h) + 1);
    if (!n) { free(h); return seterr(8, 0); }
    memcpy(n + a, h, strlen(h) + 1);
    q->hdrs = n;
    free(h);
    return seterr(0, 1);
}
/* HttpSendRequestA(request, headers, headers length, optional data, its length) */
static vb_i64 wi_HttpSendRequestA(args *x)
{
    wi_h *q = wi_get(a_int(x, 0), WI_REQUEST);
    if (!q) return seterr(6, 0);
    char *h = wi_hdrs(x, 1, 2);
    if (h) {
        size_t a = q->hdrs ? strlen(q->hdrs) : 0;
        char *n = (char *)realloc(q->hdrs, a + strlen(h) + 1);
        if (n) { memcpy(n + a, h, strlen(h) + 1); q->hdrs = n; }
        free(h);
    }
    int nd = (int)a_int(x, 4);
    const char *data = nd > 0 ? (const char *)a_ptr(x, 3, nd) : 0;
    int e = wi_send(q, data, data ? nd : 0, 0);
    return e ? seterr(e, 0) : seterr(0, 1);
}
/* HttpQueryInfoA(request, level, buffer, ByRef its length, ByRef index) */
static vb_i64 wi_HttpQueryInfoA(args *x)
{
    static const char *names[] = { "MIME-Version", "Content-Type", "Content-Transfer-Encoding", "Content-ID",
        "Content-Description", "Content-Length", "Content-Language", "Allow", "Public", "Date", "Expires",
        "Last-Modified", "Message-ID", "URI", "Derived-From", "Cost", "Link", "Pragma", 0, 0, 0, 0, 0, "Connection",
        "Accept", "Accept-Charset", "Accept-Encoding", "Accept-Language", "Authorization", "Content-Encoding",
        "Forwarded", "From", "If-Modified-Since", "Location", "Orig-URI", "Referer", "Retry-After", "Server", "Title",
        "User-Agent", "WWW-Authenticate", "Proxy-Authenticate", "Accept-Ranges", "Set-Cookie", "Cookie", 0, "Refresh",
        "Content-Disposition", "Age", "Cache-Control", "Content-Base", "Content-Location", "Content-MD5",
        "Content-Range", "ETag", "Host", "If-Match", "If-None-Match", "If-Range", "If-Unmodified-Since", "Max-Forwards",
        "Proxy-Authorization", "Range", "Transfer-Encoding", "Upgrade", "Vary", "Via", "Warning", "Expect",
        "Proxy-Connection", "Unless-Modified-Since" };
    wi_h *q = wi_get(a_int(x, 0), WI_REQUEST);
    vb_i64 level = a_int(x, 1);
    vb_i32 *len = a_long(x, 3);
    if (!q || !q->r || !len) return seterr(6, 0);
    char *buf = (char *)a_ptr(x, 2, *len > 0 ? *len : 1);
    int info = (int)(level & 0xFFFF), number = (level & 0x20000000) != 0;
    if (level & 0x80000000) return seterr(12150, 0);              /* the headers sent: not kept */
    const char *all = lbinet_headers(q->r);
    char out[8192]; out[0] = 0;
    const char *eol = strstr(all, "\r\n");
    char status[512]; snprintf(status, sizeof status, "%.*s", eol ? (int)(eol - all) : (int)strlen(all), all);
    if (info == 19) { const char *sp = strchr(status, ' '); snprintf(out, sizeof out, "%d", sp ? atoi(sp + 1) : 0); }
    else if (info == 20) { const char *sp = strchr(status, ' '); sp = sp ? strchr(sp + 1, ' ') : 0; snprintf(out, sizeof out, "%s", sp ? sp + 1 : ""); }
    else if (info == 18) { const char *sp = strchr(status, ' '); snprintf(out, sizeof out, "%.*s", sp ? (int)(sp - status) : 0, status); }
    else if (info == 45) snprintf(out, sizeof out, "%s", q->method);
    else if (info == 21 || info == 22) {       /* RAW_HEADERS (each ends with 0) / RAW_HEADERS_CRLF */
        size_t n = strlen(all);
        if (n >= sizeof out - 2) n = sizeof out - 3;
        memcpy(out, all, n); out[n] = 0;
        if (info == 21) {
            size_t k = 0;
            for (size_t i = 0; i < n; i++) {
                if (out[i] == '\r' && i + 1 < n && out[i + 1] == '\n') { out[k++] = 0; i++; }
                else out[k++] = out[i];
            }
            out[k++] = 0;
            vb_i32 need = (vb_i32)k;
            if (!buf || *len < need) { *len = need; return seterr(122, 0); }
            memcpy(buf, out, (size_t)need); *len = need - 1;
            return seterr(0, 1);
        }
    } else {
        const char *name = info == 65535 ? buf : info < (int)(sizeof names / sizeof *names) ? names[info] : 0;
        char nm[256]; snprintf(nm, sizeof nm, "%s", name ? name : "");
        if (!nm[0]) return seterr(12150, 0);
        vb_i32 *index = a_long(x, 4);
        int want = index ? *index : 0, seen = 0, found = 0;
        for (const char *l = eol ? eol + 2 : all; *l; ) {
            const char *e = strstr(l, "\r\n");
            size_t ll = e ? (size_t)(e - l) : strlen(l);
            size_t nl = strlen(nm);
            if (ll > nl && !strncasecmp(l, nm, nl) && l[nl] == ':') {
                if (seen++ == want) {
                    const char *v = l + nl + 1;
                    while (*v == ' ') v++;
                    snprintf(out, sizeof out, "%.*s", (int)(ll - (size_t)(v - l)), v);
                    found = 1;
                    break;
                }
            }
            if (!e) break;
            l = e + 2;
        }
        if (!found) return seterr(12150, 0);    /* ERROR_HTTP_HEADER_NOT_FOUND */
        if (index) *index = want + 1;
    }
    if (number) {                               /* (the length stays as it was: VB6 oracle f_inetapi) */
        if (!buf || *len < 4) { *len = 4; return seterr(122, 0); }
        vb_i32 v = (vb_i32)strtol(out, 0, 10);
        memcpy(buf, &v, 4);
        return seterr(0, 1);
    }
    vb_i32 need = (vb_i32)strlen(out) + 1;
    if (!buf || *len < need) { *len = need; return seterr(122, 0); }      /* ERROR_INSUFFICIENT_BUFFER */
    memcpy(buf, out, (size_t)need);
    *len = need - 1;
    return seterr(0, 1);
}
/* an FTP operation on the session of a connection */
static vb_i64 wi_ftp(args *x, const char *op, const char *a1, const char *a2)
{
    wi_h *c = wi_get(a_int(x, 0), WI_CONNECT);
    if (!c || !c->ftp) return seterr(6, 0);
    if (!lbinet_ftp_isopen(c->ftp)) return seterr(12030, 0);       /* ERROR_INTERNET_CONNECTION_ABORTED */
    void *r = wi_wait(lbinet_ftp(c->ftp, op, a1, a2, 60));
    void *f = lbinet_take_ftp(r);
    if (f) c->ftp = f;
    int ok = lbinet_ok(r), e = lbinet_code(r);
    if (!strcmp(op, "PWD") && ok) {
        long n; const char *b = lbinet_body(r, &n);
        snprintf(wi_info, sizeof wi_info, "%.*s", (int)n, b);
    }
    lbinet_release(r);
    return ok ? seterr(0, 1) : seterr(e ? e : 12003, 0);
}
static vb_i64 wi_FtpGetFileA(args *x)               /* (connection, remote, local, fail if exists, attributes, flags, context) */
{
    char local[1500];
    const char *l = a_str(x, 2);
    if (!l) return seterr(87, 0);
    lpath(l, local, sizeof local);
    /* the local file is checked here: the Inet control would end the session (WinINet keeps it) */
    struct stat st;
    if (!stat(local, &st)) {
        if (a_int(x, 3)) return seterr(80, 0);      /* FailIfExists: ERROR_FILE_EXISTS */
        unlink(local);                              /* else the file is replaced */
    }
    return wi_ftp(x, "GET", a_str(x, 1), local);
}
static vb_i64 wi_FtpPutFileA(args *x)               /* (connection, local, remote, flags, context) */
{
    char local[1500];
    const char *l = a_str(x, 1);
    if (!l) return seterr(87, 0);
    lpath(l, local, sizeof local);
    struct stat st;
    if (stat(local, &st)) return seterr(2, 0);      /* ERROR_FILE_NOT_FOUND (the session stays) */
    return wi_ftp(x, "PUT", local, a_str(x, 2));
}
static vb_i64 wi_FtpSetCurrentDirectoryA(args *x) { return wi_ftp(x, "CD", a_str(x, 1), ""); }
static vb_i64 wi_FtpCreateDirectoryA(args *x) { return wi_ftp(x, "MKDIR", a_str(x, 1), ""); }
static vb_i64 wi_FtpRemoveDirectoryA(args *x) { return wi_ftp(x, "RMDIR", a_str(x, 1), ""); }
static vb_i64 wi_FtpDeleteFileA(args *x) { return wi_ftp(x, "DELETE", a_str(x, 1), ""); }
static vb_i64 wi_FtpRenameFileA(args *x) { return wi_ftp(x, "RENAME", a_str(x, 1), a_str(x, 2)); }
static vb_i64 wi_FtpGetCurrentDirectoryA(args *x)   /* (connection, buffer, ByRef its length) */
{
    if (!wi_ftp(x, "PWD", "", "")) return 0;
    vb_i32 *len = a_long(x, 2);
    if (!len) return seterr(87, 0);
    char *buf = (char *)a_ptr(x, 1, *len > 0 ? *len : 1);
    vb_i32 need = (vb_i32)strlen(wi_info) + 1;
    if (!buf || *len < need) { *len = need; return seterr(122, 0); }
    memcpy(buf, wi_info, (size_t)need);
    *len = need - 1;
    return seterr(0, 1);
}
/* InternetGetLastResponseInfoA(ByRef error, buffer, ByRef its length) */
static vb_i64 wi_InternetGetLastResponseInfoA(args *x)
{
    vb_i32 *err = a_long(x, 0), *len = a_long(x, 2);
    if (err) *err = 0;
    if (!len) return seterr(87, 0);
    char *buf = (char *)a_ptr(x, 1, *len > 0 ? *len : 1);
    vb_i32 need = (vb_i32)strlen(wi_info) + 1;
    if (!buf || *len < need) { *len = need; return seterr(122, 0); }
    memcpy(buf, wi_info, (size_t)need);
    *len = need - 1;
    return seterr(0, 1);
}
/* InternetGetConnectedStateExA(ByRef flags, name, name length, reserved) */
static vb_i64 wi_InternetGetConnectedStateExA(args *x)
{
    vb_i32 *fl = a_long(x, 0);
    if (fl) *fl = 0x02;                             /* INTERNET_CONNECTION_LAN */
    char *name = a_str(x, 1);
    vb_i64 n = a_int(x, 2);
    if (name && n > 3) snprintf(name, (size_t)n, "LAN");
    return 1;
}
