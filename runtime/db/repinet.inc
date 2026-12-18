/* repinet.inc - the transfers of Internet synchronization (Phase 53 part 3), included by daorepnet.inc: a client of
 * HTTP (the requests of Jet's TransporterClient) and of FTP (passive, anonymous), the files of a message in the
 * Internet Synchronizer's dropbox (HTTP PUT / GET / DELETE when the server takes a PUT, else FTP STOR / RETR / DELE,
 * VB6 oracle DEV-53 n1, n2: IIS 7.5 + Replication Manager 4.0).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

intptr_t rdsnet_connect(const char *host, const char *port);
int rdsnet_send(intptr_t h, const void *p, int n);
int rdsnet_recv(intptr_t h, void *p, int n, int timeout_ms);
void rdsnet_close(intptr_t h);

static int rn_timeout(void)                    /* (Jet's Timeout_Internet_Client: an hour; LINBASIC_SYNC_TIMEOUT) */
{
    const char *t = vbos_getenv("LINBASIC_SYNC_TIMEOUT");
    long s = t ? atol(t) : 300;
    return (int)(s > 0 && s < 86400 ? s * 1000 : 300000);
}
static int rn_sendall(intptr_t c, const void *p, int n)
{
    const char *b = (const char *)p;
    while (n > 0) {
        int k = rdsnet_send(c, b, n);
        if (k <= 0) return -1;
        b += k; n -= k;
    }
    return 0;
}

static char *rn_mem(const unsigned char *b, size_t n, const char *pat)   /* (memmem: not in mingw) */
{
    size_t k = strlen(pat);
    for (size_t i = 0; i + k <= n; i++) if (!memcmp(b + i, pat, k)) return (char *)b + i;
    return 0;
}

/* ---------------------------------------------------------------- HTTP */
typedef struct hresp { int status; unsigned char *body; int n; } hresp;
static void hr_free(hresp *r) { free(r->body); r->body = 0; r->n = 0; }
/* a request (one connection, closed after it): 0 with the answer, -1 no connection / no answer */
static int hc_req(const char *host, const char *port, const char *method, const char *path, const void *body, int n, hresp *r)
{
    memset(r, 0, sizeof *r);
    intptr_t c = rdsnet_connect(host, port);
    if (c == -1) return -1;
    char hd[2048];
    int hl;
    if (!strcmp(method, "GET") && !body)
        hl = snprintf(hd, sizeof hd, "GET %s HTTP/1.1\r\nUser-Agent: TransporterClient\r\nHost: %s%s%s\r\nCache-Control: no-cache\r\n"
                      "Connection: close\r\n\r\n", path, host, strcmp(port, "80") ? ":" : "", strcmp(port, "80") ? port : "");
    else
        hl = snprintf(hd, sizeof hd, "%s %s HTTP/1.1\r\nAccept: */*\r\nUser-Agent: TransporterClient\r\nHost: %s%s%s\r\nContent-Length: %d\r\n"
                      "Connection: close\r\nCache-Control: no-cache\r\n\r\n", method, path, host, strcmp(port, "80") ? ":" : "",
                      strcmp(port, "80") ? port : "", n);
    if (rn_sendall(c, hd, hl) || (n > 0 && rn_sendall(c, body, n))) { rdsnet_close(c); return -1; }
    size_t cap = 65536, len = 0;
    unsigned char *b = malloc(cap);
    int to = rn_timeout();
    for (;;) {
        if (len + 16384 > cap) { cap *= 2; b = realloc(b, cap); }
        int k = rdsnet_recv(c, b + len, 16384, to);
        if (k <= 0) break;
        len += (size_t)k;
        /* (a Content-Length answered whole: no need to wait for the close) */
        b[len] = 0;
        char *he = rn_mem(b, len, "\r\n\r\n");
        if (he) {
            const char *cl = 0;
            for (char *p = (char *)b; p < he; p++) if (!strncasecmp(p, "\r\nContent-Length:", 17)) { cl = p + 17; break; }
            if (cl && len >= (size_t)(he + 4 - (char *)b) + (size_t)atol(cl)) break;
        }
    }
    rdsnet_close(c);
    if (len < 12 || strncmp((char *)b, "HTTP/", 5)) { free(b); return -1; }
    b[len] = 0;
    r->status = atoi(strchr((char *)b, ' ') ? strchr((char *)b, ' ') + 1 : "0");
    char *he = rn_mem(b, len, "\r\n\r\n");
    size_t off = he ? (size_t)(he + 4 - (char *)b) : len;
    int chunked = 0;
    long clen = -1;
    for (char *p = (char *)b; he && p < he; p++) {
        if (!strncasecmp(p, "\r\nContent-Length:", 17)) clen = atol(p + 17);
        if (!strncasecmp(p, "\r\nTransfer-Encoding:", 20) && strstr(p, "chunked") && strstr(p, "chunked") < he) chunked = 1;
    }
    size_t bl = len - off;
    if (clen >= 0 && (size_t)clen < bl) bl = (size_t)clen;
    r->body = malloc(bl + 1);
    if (chunked) {                              /* (the sizes of the chunks out) */
        size_t o = 0, p = off;
        while (p < len) {
            long cs = strtol((char *)b + p, 0, 16);
            char *e = strstr((char *)b + p, "\r\n");
            if (cs <= 0 || !e) break;
            p = (size_t)(e + 2 - (char *)b);
            if (p + (size_t)cs > len) cs = (long)(len - p);
            memcpy(r->body + o, b + p, (size_t)cs);
            o += (size_t)cs; p += (size_t)cs + 2;
        }
        bl = o;
    } else memcpy(r->body, b + off, bl);
    r->body[bl] = 0;
    r->n = (int)bl;
    free(b);
    return 0;
}

/* ---------------------------------------------------------------- FTP (anonymous, passive) */
typedef struct ftpc { intptr_t c; char host[256]; char in[8192]; int inn; char last[512]; } ftpc;
static int fc_line(ftpc *f, char *out, int cap)
{
    for (;;) {
        char *nl = memchr(f->in, '\n', (size_t)f->inn);
        if (nl) {
            int k = (int)(nl - f->in) + 1, m = k < cap ? k : cap - 1;
            memcpy(out, f->in, (size_t)m);
            out[m] = 0;
            while (m > 0 && (out[m - 1] == '\n' || out[m - 1] == '\r')) out[--m] = 0;
            memmove(f->in, f->in + k, (size_t)(f->inn - k));
            f->inn -= k;
            return 0;
        }
        if (f->inn >= (int)sizeof f->in - 1) f->inn = 0;
        int k = rdsnet_recv(f->c, f->in + f->inn, (int)sizeof f->in - 1 - f->inn, rn_timeout());
        if (k <= 0) return -1;
        f->inn += k;
    }
}
static int fc_reply(ftpc *f)                   /* the code of the next reply (its lines "123-" ... "123 ") */
{
    char ln[1024];
    if (fc_line(f, ln, sizeof ln)) return -1;
    int code = atoi(ln);
    snprintf(f->last, sizeof f->last, "%s", ln);
    if (strlen(ln) > 3 && ln[3] == '-') {
        char end[8];
        snprintf(end, sizeof end, "%.3s ", ln);
        do { if (fc_line(f, ln, sizeof ln)) return -1; } while (strncmp(ln, end, 4));
        snprintf(f->last, sizeof f->last, "%s", ln);
    }
    return code;
}
static int fc_cmd(ftpc *f, const char *fmt, ...)
{
    char b[1200];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(b, sizeof b - 2, fmt, ap);
    va_end(ap);
    if (n < 0 || n > (int)sizeof b - 3) return -1;
    b[n++] = '\r'; b[n++] = '\n';
    if (rn_sendall(f->c, b, n)) return -1;
    return fc_reply(f);
}
static void fc_close(ftpc *f)
{
    if (f->c && f->c != -1) { fc_cmd(f, "QUIT"); rdsnet_close(f->c); }
    f->c = 0;
}
static int fc_open(ftpc *f, const char *host)
{
    memset(f, 0, sizeof *f);
    snprintf(f->host, sizeof f->host, "%s", host);
    char h[256];
    snprintf(h, sizeof h, "%s", host);
    char *colon = strchr(h, ':');               /* (the FTP of a server is on its port 21) */
    if (colon) *colon = 0;
    snprintf(f->host, sizeof f->host, "%s", h);
    f->c = rdsnet_connect(h, "21");
    if (f->c == -1) { f->c = 0; return -1; }
    if (fc_reply(f) != 220) { fc_close(f); return -1; }
    int r = fc_cmd(f, "USER anonymous");
    if (r == 331) r = fc_cmd(f, "PASS IEUser@");
    if (r != 230) { fc_close(f); return -1; }
    return 0;
}
static intptr_t fc_pasv(ftpc *f)
{
    if (fc_cmd(f, "TYPE I") != 200) return -1;
    if (fc_cmd(f, "PASV") != 227) return -1;
    const char *p = strchr(f->last, '(');
    int a[6];
    if (!p || sscanf(p + 1, "%d,%d,%d,%d,%d,%d", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5]) != 6) return -1;
    char ip[64], port[16];
    snprintf(ip, sizeof ip, "%d.%d.%d.%d", a[0], a[1], a[2], a[3]);
    if (!strcmp(ip, "0.0.0.0") || !strncmp(ip, "127.", 4)) snprintf(ip, sizeof ip, "%s", f->host);
    snprintf(port, sizeof port, "%d", a[4] * 256 + a[5]);
    return rdsnet_connect(ip, port);
}
static int fc_stor(ftpc *f, const char *dir, const char *name, const unsigned char *data, int n)
{
    if (fc_cmd(f, "CWD /%s", dir) != 250) return -1;
    intptr_t d = fc_pasv(f);
    if (d == -1) return -1;
    int r = fc_cmd(f, "STOR %s", name);
    if (r != 150 && r != 125) { rdsnet_close(d); return -1; }
    int e = rn_sendall(d, data, n);
    rdsnet_close(d);
    r = fc_reply(f);
    return e || (r != 226 && r != 250) ? -1 : 0;
}
/* 0 the file, -2 not there (550), -1 an error */
static int fc_retr(ftpc *f, const char *dir, const char *name, unsigned char **out, int *outn)
{
    *out = 0; *outn = 0;
    if (fc_cmd(f, "CWD /%s", dir) != 250) return -1;
    intptr_t d = fc_pasv(f);
    if (d == -1) return -1;
    int r = fc_cmd(f, "RETR %s", name);
    if (r == 550) { rdsnet_close(d); return -2; }
    if (r != 150 && r != 125) { rdsnet_close(d); return -1; }
    size_t cap = 65536, len = 0;
    unsigned char *b = malloc(cap);
    for (;;) {
        if (len + 16384 > cap) { cap *= 2; b = realloc(b, cap); }
        int k = rdsnet_recv(d, b + len, 16384, rn_timeout());
        if (k <= 0) break;
        len += (size_t)k;
    }
    rdsnet_close(d);
    r = fc_reply(f);
    if (r != 226 && r != 250) { free(b); return -1; }
    *out = b; *outn = (int)len;
    return 0;
}

/* ---------------------------------------------------------------- the dropbox of an Internet Synchronizer */
typedef struct rinet {
    char host[256], port[16];                   /* the server (InternetAddress: host[:port]) */
    char drop[256], scripts[256];               /* the aliases of its dropbox and its scripts (MSysTranspAddress) */
    int mode;                                   /* 1 HTTP (PUT), 2 FTP */
    ftpc ftp;
} rinet;
static void ri_close(rinet *x) { if (x->mode == 2) fc_close(&x->ftp); x->mode = 0; }
static void ri_tmpname(char *out, int cap, const char *pfx, const char *ext)
{
    static unsigned seq;
    unsigned v = ((unsigned)time(0) * 2654435761u ^ (unsigned)rand() << 4 ^ ++seq) & 0xffffff;
    snprintf(out, (size_t)cap, "%s%06x.%s", pfx, v, ext);
}
/* how the files go to the server: HTTP when it takes a PUT of the test file, else FTP (Jet's test: PUT, GET, DELETE
 * of tstXXXXXX.tmp, 16 bytes; then STOR / SIZE / RETR / DELE by FTP) */
static int ri_open(rinet *x)
{
    char nm[64], path[600];
    unsigned char t[16];
    rep_rand(t, 16);
    ri_tmpname(nm, sizeof nm, "tst", "tmp");
    snprintf(path, sizeof path, "/%s/%s", x->drop, nm);
    hresp r;
    if (hc_req(x->host, x->port, "PUT", path, t, 16, &r)) return -1;   /* (no server there) */
    int put = r.status >= 200 && r.status < 300;
    hr_free(&r);
    if (put) {
        int ok = !hc_req(x->host, x->port, "GET", path, 0, 0, &r) && r.status == 200 && r.n == 16 && !memcmp(r.body, t, 16);
        hr_free(&r);
        hc_req(x->host, x->port, "DELETE", path, 0, 0, &r);
        hr_free(&r);
        if (ok) { x->mode = 1; return 0; }
    } else {
        hc_req(x->host, x->port, "GET", path, 0, 0, &r); hr_free(&r);
        hc_req(x->host, x->port, "DELETE", path, 0, 0, &r); hr_free(&r);
    }
    if (fc_open(&x->ftp, x->host)) return -1;
    x->mode = 2;
    unsigned char *b = 0; int n = 0;
    int ok = !fc_stor(&x->ftp, x->drop, nm, t, 16) && !fc_retr(&x->ftp, x->drop, nm, &b, &n) && n == 16 && !memcmp(b, t, 16);
    free(b);
    fc_cmd(&x->ftp, "DELE %s", nm);
    if (!ok) { ri_close(x); return -1; }
    return 0;
}
static int ri_put(rinet *x, const char *name, const char *file)
{
    FILE *f = fopen(file, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *b = malloc((size_t)(n > 0 ? n : 1));
    int r = n >= 0 && fread(b, 1, (size_t)n, f) == (size_t)n ? 0 : -1;
    fclose(f);
    if (!r) {
        if (x->mode == 1) {
            char path[600];
            snprintf(path, sizeof path, "/%s/%s", x->drop, name);
            hresp h;
            r = hc_req(x->host, x->port, "PUT", path, b, (int)n, &h) || h.status < 200 || h.status >= 300 ? -1 : 0;
            hr_free(&h);
        } else r = fc_stor(&x->ftp, x->drop, name, b, (int)n);
    }
    free(b);
    return r;
}
/* a file of the dropbox into a file here, then away from the dropbox: 0, -2 not there, -1 */
static int ri_take(rinet *x, const char *name, const char *file)
{
    unsigned char *b = 0;
    int n = 0, r;
    if (x->mode == 1) {
        char path[600];
        snprintf(path, sizeof path, "/%s/%s", x->drop, name);
        hresp h;
        r = hc_req(x->host, x->port, "GET", path, 0, 0, &h);
        if (!r && h.status == 404) r = -2;
        else if (!r && h.status != 200) r = -1;
        if (!r) { b = h.body; n = h.n; h.body = 0; }
        hr_free(&h);
        if (!r) { hc_req(x->host, x->port, "DELETE", path, 0, 0, &h); hr_free(&h); }
    } else {
        r = fc_retr(&x->ftp, x->drop, name, &b, &n);
        if (!r) fc_cmd(&x->ftp, "DELE %s", name);
    }
    if (!r) {
        FILE *f = fopen(file, "wb");
        if (!f || fwrite(b, 1, (size_t)n, f) != (size_t)n) r = -1;
        if (f && fclose(f)) r = -1;
    }
    free(b);
    return r;
}
