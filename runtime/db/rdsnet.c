/* rdsnet.c - the sockets of RDS (rds.inc, Phases 41 and 51): a TCP connection of a client, a listening socket of the
 * server, and https:// - TLS over them (Linux: OpenSSL's libssl, loaded when it is first needed, as the TLS of
 * Phases 36-37; Windows: the client's requests through WinINet, as msadco.dll makes them). Apart from ado.c, whose
 * headers do not go with those of Winsock.
 * The client's TLS is that of MDAC's client on Windows 7 (VB6 oracle d_rds51, WinINet): a certificate this computer
 * does not trust gives 12045 (ERROR_INTERNET_INVALID_CA; Linux: the certificates of the system, or SSL_CERT_FILE),
 * one out of its dates 12037, one of another name 12038 (ERROR_INTERNET_SEC_CERT_CN_INVALID); TLS 1.0 servers (IIS
 * 7.5 of Windows 7) too.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <wininet.h>
#define BAD INVALID_SOCKET
#define SHUT SD_SEND
typedef SOCKET sk;
static void sk_close(sk s) { closesocket(s); }
#else
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <unistd.h>
#include <dlfcn.h>
#define BAD (-1)
#define SHUT SHUT_WR
typedef int sk;
static void sk_close(sk s) { close(s); }
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

/* a connection: its socket, and its TLS (0: plain) */
typedef struct rconn { sk s; void *ssl; } rconn;

static int net_init(void)
{
#ifdef _WIN32
    static int done;
    if (!done) { WSADATA w; if (WSAStartup(MAKEWORD(2, 2), &w)) return -1; done = 1; }
#endif
    return 0;
}
static int wait_in(sk s, int timeout_ms)
{
#ifdef _WIN32
    fd_set fs; FD_ZERO(&fs); FD_SET(s, &fs);
    struct timeval tv = { timeout_ms / 1000, (timeout_ms % 1000) * 1000 };
    return select(0, &fs, 0, 0, &tv) > 0;
#else
    struct pollfd pf = { s, POLLIN, 0 };
    return poll(&pf, 1, timeout_ms) > 0;
#endif
}

/* ---------------------------------------------------------------- TLS (Linux: libssl) */
#ifndef _WIN32
static struct {
    int tried, ok;
    int (*init)(uint64_t, const void *);
    const void *(*client_method)(void), *(*server_method)(void);
    void *(*ctx_new)(const void *);
    long (*ctx_ctrl)(void *, int, long, void *);
    int (*ctx_ciphers)(void *, const char *);
    int (*ctx_cert)(void *, const char *);
    int (*ctx_key)(void *, const char *, int);
    int (*ctx_check)(const void *);
    int (*ctx_paths)(void *);
    long (*verify_result)(const void *);
    void *(*new_)(void *);
    void (*free_)(void *);
    int (*set_fd)(void *, int);
    long (*ctrl)(void *, int, long, void *);
    int (*connect_)(void *), (*accept_)(void *);
    int (*read_)(void *, void *, int), (*write_)(void *, const void *, int);
    int (*shutdown_)(void *);
    int (*pending)(const void *);
    void *(*peer)(const void *);
    int (*check_host)(void *, const char *, size_t, unsigned, char **);
    int (*ext_by_nid)(const void *, int, int);
    void (*x509_free)(void *);
} O;
static void *sym(void *h, const char *n) { return dlsym(h, n); }
static int ssl_load(void)
{
    if (O.tried) return O.ok;
    O.tried = 1;
    static const char *const libs[] = { "libssl.so.3", "libssl.so.1.1", "libssl.so", 0 };
    void *h = 0;
    for (int i = 0; libs[i] && !h; i++) h = dlopen(libs[i], RTLD_NOW | RTLD_GLOBAL);
    if (!h) return 0;
    *(void **)&O.init = sym(h, "OPENSSL_init_ssl");
    *(void **)&O.client_method = sym(h, "TLS_client_method");
    *(void **)&O.server_method = sym(h, "TLS_server_method");
    *(void **)&O.ctx_new = sym(h, "SSL_CTX_new");
    *(void **)&O.ctx_ctrl = sym(h, "SSL_CTX_ctrl");
    *(void **)&O.ctx_ciphers = sym(h, "SSL_CTX_set_cipher_list");
    *(void **)&O.ctx_cert = sym(h, "SSL_CTX_use_certificate_chain_file");
    *(void **)&O.ctx_key = sym(h, "SSL_CTX_use_PrivateKey_file");
    *(void **)&O.ctx_check = sym(h, "SSL_CTX_check_private_key");
    *(void **)&O.ctx_paths = sym(h, "SSL_CTX_set_default_verify_paths");
    *(void **)&O.verify_result = sym(h, "SSL_get_verify_result");
    *(void **)&O.new_ = sym(h, "SSL_new");
    *(void **)&O.free_ = sym(h, "SSL_free");
    *(void **)&O.set_fd = sym(h, "SSL_set_fd");
    *(void **)&O.ctrl = sym(h, "SSL_ctrl");
    *(void **)&O.connect_ = sym(h, "SSL_connect");
    *(void **)&O.accept_ = sym(h, "SSL_accept");
    *(void **)&O.read_ = sym(h, "SSL_read");
    *(void **)&O.write_ = sym(h, "SSL_write");
    *(void **)&O.shutdown_ = sym(h, "SSL_shutdown");
    *(void **)&O.pending = sym(h, "SSL_pending");
    *(void **)&O.peer = sym(h, "SSL_get1_peer_certificate");
    if (!O.peer) *(void **)&O.peer = sym(h, "SSL_get_peer_certificate");
    *(void **)&O.check_host = sym(h, "X509_check_host");
    *(void **)&O.ext_by_nid = sym(h, "X509_get_ext_by_NID");
    *(void **)&O.x509_free = sym(h, "X509_free");
    O.ok = O.client_method && O.server_method && O.ctx_new && O.ctx_ctrl && O.ctx_ciphers && O.new_ && O.free_ &&
           O.set_fd && O.ctrl && O.connect_ && O.accept_ && O.read_ && O.write_ && O.shutdown_ && O.peer &&
           O.check_host && O.x509_free && O.ctx_paths && O.verify_result;
    if (O.ok && O.init) O.init(0, 0);
    return O.ok;
}
/* a context: TLS 1.0 and up, every cipher the library has (the servers of RDS are Windows 7 / 2008 R2) */
static void *ssl_ctx(int server)
{
    void *c = O.ctx_new(server ? O.server_method() : O.client_method());
    if (!c) return 0;
    O.ctx_ctrl(c, 123, 0x0301, 0);              /* SSL_CTRL_SET_MIN_PROTO_VERSION, TLS1_VERSION */
    O.ctx_ciphers(c, "DEFAULT:@SECLEVEL=0");
    return c;
}
static int is_ip(const char *h)
{
    unsigned char b[16];
    return inet_pton(AF_INET, h, b) == 1 || inet_pton(AF_INET6, h, b) == 1;
}
#endif

/* ---------------------------------------------------------------- the client */
static int tcp_err;                             /* (the last tcp_connect: 12007 the name is not known, 12029) */
static sk tcp_connect(const char *host, const char *port)
{
    struct addrinfo hints, *ai = 0;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_STREAM;
    tcp_err = 12007;
    if (getaddrinfo(host, port, &hints, &ai) || !ai) return BAD;
    tcp_err = 12029;
    sk s = BAD;
    for (struct addrinfo *a = ai; a; a = a->ai_next) {
        s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (s == BAD) continue;
        if (connect(s, a->ai_addr, (int)a->ai_addrlen) == 0) break;
        sk_close(s); s = BAD;
    }
    freeaddrinfo(ai);
    return s;
}
intptr_t rdsnet_connect(const char *host, const char *port);
intptr_t rdsnet_connect2(const char *host, const char *port, int *werr)
{
    intptr_t c = rdsnet_connect(host, port);
    *werr = c == -1 ? tcp_err : 0;
    return c;
}
intptr_t rdsnet_connect(const char *host, const char *port)
{
    if (net_init()) return -1;
    sk s = tcp_connect(host, port);
    if (s == BAD) return -1;
    rconn *c = (rconn *)calloc(1, sizeof *c);
    c->s = s;
    return (intptr_t)c;
}
/* a TLS connection to host:port; -1 with *werr the error of WinINet: 12029 (no connection, no TLS there), 12038
 * (the certificate is not of that name), 12157 (no TLS on this computer) */
intptr_t rdsnet_connect_tls(const char *host, const char *port, int *werr)
{
    *werr = 12029;
#ifdef _WIN32
    (void)host; (void)port;
    return -1;                                  /* (Windows: rdsnet_wininet) */
#else
    if (net_init()) return -1;
    if (!ssl_load()) { *werr = 12157; return -1; }
    static void *ctx;
    if (!ctx && (ctx = ssl_ctx(0))) O.ctx_paths(ctx);   /* (the certificates the system trusts; SSL_CERT_FILE) */
    if (!ctx) { *werr = 12157; return -1; }
    sk s = tcp_connect(host, port);
    if (s == BAD) { *werr = tcp_err; return -1; }
    struct timeval tv = { 30, 0 };              /* (a server that never answers the handshake) */
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    void *ssl = O.new_(ctx);
    O.set_fd(ssl, s);
    if (!is_ip(host)) O.ctrl(ssl, 55, 0, (void *)host);    /* SSL_set_tlsext_host_name (SNI) */
    if (O.connect_(ssl) != 1) { O.free_(ssl); sk_close(s); return -1; }
    long vr = O.verify_result(ssl);             /* (X509_V_OK 0; out of its dates: 9, 10, 13, 14) */
    if (vr) {
        O.shutdown_(ssl); O.free_(ssl); sk_close(s);
        *werr = vr == 9 || vr == 10 || vr == 13 || vr == 14 ? 12037 : 12045;
        return -1;
    }
    void *cert = O.peer(ssl);
    int ok = 0;
    if (cert) {
        unsigned fl = O.ext_by_nid && O.ext_by_nid(cert, 85, -1) >= 0 ? 0x20 : 0;  /* (a subjectAltName: its names, not CN) */
        ok = O.check_host(cert, host, strlen(host), fl, 0) == 1;
        O.x509_free(cert);
    }
    if (!ok) { O.shutdown_(ssl); O.free_(ssl); sk_close(s); *werr = 12038; return -1; }
    tv.tv_sec = 0;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    rconn *c = (rconn *)calloc(1, sizeof *c);
    c->s = s; c->ssl = ssl;
    *werr = 0;
    return (intptr_t)c;
#endif
}
int rdsnet_send(intptr_t h, const void *p, int n)
{
    rconn *c = (rconn *)h;
#ifndef _WIN32
    if (c->ssl) return O.write_(c->ssl, p, n);
#endif
    return (int)send(c->s, (const char *)p, n, MSG_NOSIGNAL);
}
/* bytes read; 0 the end; -1 an error; -2 nothing within the time */
int rdsnet_recv(intptr_t h, void *p, int n, int timeout_ms)
{
    rconn *c = (rconn *)h;
#ifndef _WIN32
    if (c->ssl) {
        if (!(O.pending && O.pending(c->ssl) > 0) && !wait_in(c->s, timeout_ms)) return -2;
        int k = O.read_(c->ssl, p, n);
        return k < 0 ? 0 : k;                   /* (a peer that closes without close_notify: the end) */
    }
#endif
    if (!wait_in(c->s, timeout_ms)) return -2;
    int k = (int)recv(c->s, (char *)p, n, 0);
    return k < 0 ? -1 : k;
}
void rdsnet_close(intptr_t h)
{
    if (h == -1 || !h) return;
    rconn *c = (rconn *)h;
#ifndef _WIN32
    if (c->ssl) { O.shutdown_(c->ssl); O.free_(c->ssl); }
#endif
    shutdown(c->s, SHUT);
    sk_close(c->s);
    free(c);
}

/* ---------------------------------------------------------------- the server */
typedef struct rlisten { sk s; void *ctx; } rlisten;
/* a listening socket; with cert and key (PEM files): https (-2: TLS cannot be made here, or the files are wrong) */
intptr_t rdsnet_listen_tls(const char *addr, int port, const char *cert, const char *key)
{
    if (net_init()) return -1;
    void *ctx = 0;
    if (cert) {
#ifdef _WIN32
        (void)key;
        return -2;
#else
        if (!ssl_load() || !O.ctx_cert || !O.ctx_key) return -2;
        ctx = ssl_ctx(1);
        if (!ctx || O.ctx_cert(ctx, cert) != 1 || O.ctx_key(ctx, key && *key ? key : cert, 1) != 1 ||
            (O.ctx_check && O.ctx_check(ctx) != 1)) return -2;
#endif
    }
    sk ls = socket(AF_INET, SOCK_STREAM, 0);
    if (ls == BAD) return -1;
    int one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    struct sockaddr_in sa; memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET; sa.sin_port = htons((unsigned short)port);
    sa.sin_addr.s_addr = addr && *addr ? inet_addr(addr) : htonl(INADDR_ANY);
    if (bind(ls, (struct sockaddr *)&sa, sizeof sa) || listen(ls, 16)) { sk_close(ls); return -1; }
    rlisten *l = (rlisten *)calloc(1, sizeof *l);
    l->s = ls; l->ctx = ctx;
    return (intptr_t)l;
}
intptr_t rdsnet_listen(const char *addr, int port) { return rdsnet_listen_tls(addr, port, 0, 0); }
/* the sockets that have a client waiting (ready[i] 1), within timeout_ms; the number of them */
int rdsnet_wait(intptr_t *lh, int n, int *ready, int timeout_ms)
{
    int k = 0;
#ifdef _WIN32
    fd_set fs; FD_ZERO(&fs);
    for (int i = 0; i < n; i++) if (lh[i] != -1) FD_SET(((rlisten *)lh[i])->s, &fs);
    struct timeval tv = { timeout_ms / 1000, (timeout_ms % 1000) * 1000 };
    if (select(0, &fs, 0, 0, &tv) <= 0) { for (int i = 0; i < n; i++) ready[i] = 0; return 0; }
    for (int i = 0; i < n; i++) { ready[i] = lh[i] != -1 && FD_ISSET(((rlisten *)lh[i])->s, &fs); k += ready[i]; }
#else
    struct pollfd pf[4];
    for (int i = 0; i < n && i < 4; i++) { pf[i].fd = lh[i] != -1 ? ((rlisten *)lh[i])->s : -1; pf[i].events = POLLIN; pf[i].revents = 0; }
    if (poll(pf, (nfds_t)(n < 4 ? n : 4), timeout_ms) <= 0) { for (int i = 0; i < n; i++) ready[i] = 0; return 0; }
    for (int i = 0; i < n && i < 4; i++) { ready[i] = (pf[i].revents & POLLIN) != 0; k += ready[i]; }
#endif
    return k;
}
/* a client (its TLS handshake made: -1 when it fails) */
intptr_t rdsnet_accept(intptr_t lh, int timeout_ms)
{
    rlisten *l = (rlisten *)lh;
    if (!wait_in(l->s, timeout_ms)) return -1;
    sk s = accept(l->s, 0, 0);
    if (s == BAD) return -1;
    rconn *c = (rconn *)calloc(1, sizeof *c);
    c->s = s;
#ifndef _WIN32
    if (l->ctx) {
        struct timeval tv = { 10, 0 };          /* (a client that never finishes its handshake) */
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        c->ssl = O.new_(l->ctx);
        O.set_fd(c->ssl, s);
        if (O.accept_(c->ssl) != 1) { O.free_(c->ssl); c->ssl = 0; rdsnet_close((intptr_t)c); return -1; }
        tv.tv_sec = 0;
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    }
#endif
    return (intptr_t)c;
}
void rdsnet_unlisten(intptr_t lh)
{
    if (lh == -1 || !lh) return;
    rlisten *l = (rlisten *)lh;
    sk_close(l->s);
    free(l);
}

/* ---------------------------------------------------------------- the end of the server: Ctrl+C, kill (*stop 1) */
#include <signal.h>
static volatile int *sig_stop;
static void on_signal(int s) { (void)s; if (sig_stop) *sig_stop = 1; }
void rdsnet_signals(volatile int *stop)
{
    sig_stop = stop;
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
#ifdef SIGPIPE
    signal(SIGPIPE, SIG_IGN);
#endif
}

/* ---------------------------------------------------------------- a thread of its own (an asynchronous request) */
#ifdef _WIN32
typedef struct { void (*fn)(void *); void *arg; } thr;
static DWORD WINAPI thr_main(LPVOID p) { thr t = *(thr *)p; free(p); t.fn(t.arg); return 0; }
int rdsnet_thread(void (*fn)(void *), void *arg)
{
    thr *t = (thr *)malloc(sizeof *t);
    t->fn = fn; t->arg = arg;
    HANDLE h = CreateThread(0, 0, thr_main, t, 0, 0);
    if (!h) { free(t); return -1; }
    CloseHandle(h);
    return 0;
}
#else
#include <pthread.h>
typedef struct { void (*fn)(void *); void *arg; } thr;
static void *thr_main(void *p) { thr t = *(thr *)p; free(p); t.fn(t.arg); return 0; }
int rdsnet_thread(void (*fn)(void *), void *arg)
{
    thr *t = (thr *)malloc(sizeof *t);
    t->fn = fn; t->arg = arg;
    pthread_t th;
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    int e = pthread_create(&th, &a, thr_main, t);
    pthread_attr_destroy(&a);
    if (e) { free(t); return -1; }
    return 0;
}
#endif

#ifdef _WIN32
/* ---------------------------------------------------------------- Windows: a request through WinINet (https://, and
 * http:// on port 443, which WinINet makes https as msadco.dll gets it). 0, or the error of WinINet; *out: the body
 * of the answer (malloc), *status its HTTP status */
int rdsnet_wininet(int https, const char *host, int port, const char *path, const char *hdrs, const void *body, int n,
                   int timeout_ms, int *status, unsigned char **out, int *outn)
{
    *out = 0; *outn = 0; *status = 0;
    HINTERNET in = InternetOpenA("ACTIVEDATA", INTERNET_OPEN_TYPE_PRECONFIG, 0, 0, 0);
    if (!in) return (int)GetLastError();
    DWORD to = (DWORD)(timeout_ms > 0 ? timeout_ms : 300000);
    InternetSetOptionA(in, INTERNET_OPTION_RECEIVE_TIMEOUT, &to, sizeof to);
    InternetSetOptionA(in, INTERNET_OPTION_SEND_TIMEOUT, &to, sizeof to);
    HINTERNET cn = InternetConnectA(in, host, (INTERNET_PORT)port, 0, 0, INTERNET_SERVICE_HTTP, 0, 0);
    int e = 0;
    HINTERNET rq = 0;
    DWORD fl = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_PRAGMA_NOCACHE | INTERNET_FLAG_NO_UI |
               (https || port == 443 ? INTERNET_FLAG_SECURE : 0);
    if (!cn) { e = (int)GetLastError(); goto done; }
    rq = HttpOpenRequestA(cn, "POST", path, 0, 0, 0, fl, 0);
    if (!rq) { e = (int)GetLastError(); goto done; }
    if (!HttpSendRequestA(rq, hdrs, (DWORD)-1, (void *)body, (DWORD)n)) { e = (int)GetLastError(); goto done; }
    DWORD st = 0, sl = sizeof st;
    HttpQueryInfoA(rq, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &st, &sl, 0);
    *status = (int)st;
    size_t cap = 0, len = 0;
    unsigned char *b = 0;
    for (;;) {
        char tmp[16384]; DWORD got = 0;
        if (!InternetReadFile(rq, tmp, sizeof tmp, &got)) { e = (int)GetLastError(); break; }
        if (!got) break;
        if (len + got + 1 > cap) { cap = (len + got + 1) * 2; b = (unsigned char *)realloc(b, cap); }
        memcpy(b + len, tmp, got); len += got;
    }
    if (!e) { *out = b; *outn = (int)len; } else free(b);
done:
    if (rq) InternetCloseHandle(rq);
    if (cn) InternetCloseHandle(cn);
    InternetCloseHandle(in);
    return e;
}
#endif
