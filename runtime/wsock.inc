/* wsock.inc - Winsock (ws2_32 / wsock32) for the Declares of programs on Linux (part of dll.c, Phase 36).
 *
 * VB6 programs that call Winsock with Declare - WSAStartup, socket, bind, connect, send, recv, select, ioctlsocket,
 * gethostbyname, getaddrinfo, WSAAsyncSelect ... - get here what Windows gives them (VB6 oracles VB-TESTS/DEV-36
 * s1, s2 and s3 on Windows 7 and XP):
 *  - a socket is a handle of Windows (0x100, 0x104 ..., not used again soon), not a descriptor of Linux, so a
 *    closed one stays closed (10038) and select's FD_SET of Windows (count + 64 handles) holds them;
 *  - the errors are those of Windows in Err.LastDllError and WSAGetLastError: 10093 before WSAStartup, 10035 for a
 *    connect in progress, 10022 for listen without bind, 10057 / 10058 / 10040 ...; a connect that failed keeps its
 *    SO_ERROR, as Windows does;
 *  - the constants of Windows: SOL_SOCKET &HFFFF, SO_RCVTIMEO / SO_SNDTIMEO in milliseconds, SO_LINGER of two
 *    Integers, SO_KEEPALIVE / TCP_NODELAY read as one byte, AF_INET6 23, the IP options of ws2_32 and of wsock32
 *    (Winsock 1.1 numbers them differently), SO_RCVBUF / SO_SNDBUF as set (8192 before);
 *  - hostent, servent, protoent and addrinfo in the 32-bit layout of Windows, at numbers of the address map, so a
 *    program reads them with CopyMemory; inet_ntoa / gethostbyname give the same buffer each time, as Windows;
 *  - WSAAsyncSelect: FD_READ, FD_WRITE, FD_ACCEPT, FD_CONNECT, FD_CLOSE as messages to the window (the forms
 *    runtime's PostMessage, from a timer of 10 ms), each again only after the call that enables it (recv for
 *    FD_READ, accept for FD_ACCEPT, a send that would block for FD_WRITE); FD_CLOSE once, when all data is read;
 *    WSAAsyncGetHostByName and the other WSAAsyncGetXByY: the answer in the program's buffer, then the message.
 * Not there: WSAEventSelect / WSAWaitForMultipleEvents and overlapped I/O (no program of the catalog uses them),
 * the name services of WSALookupService (10108).
 *
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <sys/ioctl.h>

void (*vb_ws_timer_hook)(int on);

enum { FDR = 1, FDW = 2, FDO = 4, FDA = 8, FDC = 16, FDX = 32 };   /* FD_READ ... FD_CLOSE */
typedef struct {
    vb_i32 h; int fd, af, type;
    unsigned char bound, listening, connecting, connected, nb, shut_rd, shut_wr, reuse, excl, closed_ev;
    int conn_err;                               /* the error of a connect (SO_ERROR: kept, as Windows) */
    vb_i32 rcvbuf, sndbuf, rcvtimeo, sndtimeo, cond_accept;
    vb_i32 hwnd, msg, ev, armed;                /* WSAAsyncSelect: the window, the message, the events, those that may come */
} wsk;
static wsk **wsl; static int nwsl, capwsl;
static vb_i32 ws_nexth = 0x100;
static int ws_starts;                           /* WSAStartup less WSACleanup */
static vb_i32 ws_lasterr;                       /* WSAGetLastError */

static int ws_code(int e)
{
    switch (e) {
    case EAGAIN: case EINPROGRESS: return 10035;
    case EALREADY: return 10037;
    case ENOTSOCK: case EBADF: return 10038;
    case EDESTADDRREQ: return 10039;
    case EMSGSIZE: return 10040;
    case EPROTOTYPE: return 10041;
    case ENOPROTOOPT: return 10042;
    case EPROTONOSUPPORT: return 10043;
    case ESOCKTNOSUPPORT: return 10044;
    case EOPNOTSUPP: return 10045;
    case EPFNOSUPPORT: return 10046;
    case EAFNOSUPPORT: return 10047;
    case EADDRINUSE: return 10048;
    case EADDRNOTAVAIL: return 10049;
    case ENETDOWN: return 10050;
    case ENETUNREACH: return 10051;
    case ENETRESET: return 10052;
    case ECONNABORTED: return 10053;
    case ECONNRESET: case EPIPE: return 10054;
    case ENOBUFS: case ENOMEM: return 10055;
    case EISCONN: return 10056;
    case ENOTCONN: return 10057;
    case ESHUTDOWN: return 10058;
    case ETIMEDOUT: return 10060;
    case ECONNREFUSED: return 10061;
    case EHOSTDOWN: return 10064;
    case EHOSTUNREACH: return 10065;
    case EMFILE: case ENFILE: return 10024;
    case EACCES: case EPERM: return 10013;
    case EFAULT: return 10014;
    case EINTR: return 10004;
    }
    return 10022;
}
static vb_i64 ws_fail(int code, vb_i64 r) { ws_lasterr = code; emu_lasterr = code; return r; }
static vb_i64 ws_errno(vb_i64 r) { return ws_fail(ws_code(errno), r); }
/* a call starts with no error (VB6: Err.LastDllError 0 after a call that did not fail); 10093 before WSAStartup */
#define WS_BEGIN(fail) do { emu_lasterr = 0; if (!ws_starts) return ws_fail(10093, (fail)); } while (0)

static wsk *ws_get(vb_i64 h)
{
    for (int i = 0; i < nwsl; i++) if (wsl[i]->h == (vb_i32)h) return wsl[i];
    return 0;
}
#define WS_SOCK(k, i, fail) wsk *k = ws_get(a_int(x, (i))); if (!k) return ws_fail(10038, (fail))
static vb_i32 ws_add(int fd, int af, int type)
{
    if (nwsl == capwsl) {
        int nc = capwsl ? capwsl * 2 : 16;
        wsk **n = (wsk **)realloc(wsl, sizeof(wsk *) * (size_t)nc);
        if (!n) return 0;
        wsl = n; capwsl = nc;
    }
    wsk *k = (wsk *)calloc(1, sizeof(wsk));
    if (!k) return 0;
    for (;;) {                                  /* the next handle not in use (after a wrap) */
        vb_i32 h = ws_nexth;
        ws_nexth = ws_nexth >= 0x7FFFF000 ? 0x100 : ws_nexth + 4;
        if (!ws_get(h)) { k->h = h; break; }
    }
    k->fd = fd; k->af = af; k->type = type;
    k->rcvbuf = k->sndbuf = -1;
    wsl[nwsl++] = k;
    return k->h;
}
static void ws_remove(wsk *k)
{
    for (int i = 0; i < nwsl; i++)
        if (wsl[i] == k) { wsl[i] = wsl[--nwsl]; break; }
    if (k->fd >= 0) close(k->fd);
    free(k);
}

/* ---------------------------------------------------------------- addresses */
static int ws_af(vb_i64 waf) { return waf == 2 ? AF_INET : waf == 23 ? AF_INET6 : waf == 0 ? AF_UNSPEC : -1; }
/* a SOCKADDR of Windows (family 2 or 23 in its first Integer) as Linux's; 0, or the error */
static int ws_sa_in(const unsigned char *p, vb_i64 len, struct sockaddr_storage *ss, socklen_t *sl)
{
    if (!p) return 10014;
    memset(ss, 0, sizeof *ss);
    int fam = p[0] | p[1] << 8;
    if (fam == 2) {
        if (len < 16) return 10014;
        memcpy(ss, p, 16); ((struct sockaddr_in *)ss)->sin_family = AF_INET; *sl = sizeof(struct sockaddr_in);
        return 0;
    }
    if (fam == 23) {
        if (len < 28) return 10014;
        memcpy(ss, p, 28); ((struct sockaddr_in6 *)ss)->sin6_family = AF_INET6; *sl = sizeof(struct sockaddr_in6);
        return 0;
    }
    return 10047;
}
/* the length of a SOCKADDR (namelen / tolen): a Declare that has it ByRef (the cAsyncSocket of VbVncServer: "ByRef
   namelen As Long") gives Windows the address of the Long, a number far above 28 - the length is then enough, as there */
static vb_i64 ws_alen(args *x, int i)
{
    return i < x->n && x->a[i].kind == VBD_PTR ? 0x7FFFFFFF : a_int(x, i);
}
static int ws_sa_len(const struct sockaddr_storage *ss) { return ss->ss_family == AF_INET6 ? 28 : 16; }
/* Linux's address in the program's SOCKADDR of Windows (*plen: its room, then the length); 0 or 10014 */
static int ws_sa_out(const struct sockaddr_storage *ss, unsigned char *p, vb_i32 *plen)
{
    int need = ws_sa_len(ss);
    if (!p || !plen) return 0;
    if (*plen < need) return 10014;
    unsigned char t[28]; memset(t, 0, sizeof t);
    memcpy(t, ss, (size_t)need);
    t[0] = ss->ss_family == AF_INET6 ? 23 : 2; t[1] = 0;
    memcpy(p, t, (size_t)need);
    *plen = need;
    return 0;
}

/* ---------------------------------------------------------------- start, errors */
static vb_i64 ws2_WSAStartup(args *x)
{
    emu_lasterr = 0;
    vb_u32 v = (vb_u32)a_int(x, 0) & 0xFFFF;
    int maj = (int)(v & 0xFF), mn = (int)(v >> 8);
    unsigned char *d = (unsigned char *)a_ptr(x, 1, 396);
    if (!d) return 10014;
    if (!maj && !mn) return 10092;             /* WSAVERNOTSUPPORTED */
    vb_u16 w = (maj > 2 || (maj == 2 && mn > 2)) ? 0x0202 : (vb_u16)v, hi = 0x0202;
    memset(d, 0, 396);
    memcpy(d, &w, 2); memcpy(d + 2, &hi, 2);
    strcpy((char *)d + 4, "WinSock 2.0");
    strcpy((char *)d + 261, "Running");
    if (maj < 2) { vb_u16 ms = 32767, mu = 65467; memcpy(d + 390, &ms, 2); memcpy(d + 392, &mu, 2); }
    ws_starts++;
    return 0;
}
static vb_i64 ws2_WSACleanup(args *x)
{
    (void)x;
    WS_BEGIN(-1);
    if (--ws_starts == 0)                       /* the last one: the sockets of the program are closed */
        while (nwsl) ws_remove(wsl[nwsl - 1]);
    return 0;
}
static vb_i64 ws2_WSAGetLastError(args *x) { (void)x; emu_lasterr = 0; return ws_lasterr; }
static vb_i64 ws2_WSASetLastError(args *x) { ws_lasterr = (vb_i32)a_int(x, 0); emu_lasterr = ws_lasterr; return 0; }
static vb_i64 ws2_WSAIsBlocking(args *x) { (void)x; emu_lasterr = 0; return 0; }
static vb_i64 ws2_eopnotsupp(args *x) { (void)x; WS_BEGIN(-1); return ws_fail(10045, -1); }   /* (Winsock 2: the blocking hooks) */
static vb_i64 ws2_eopnotsupp0(args *x) { (void)x; WS_BEGIN(0); return ws_fail(10045, 0); }
static vb_i64 ws2_noservice(args *x) { (void)x; WS_BEGIN(-1); return ws_fail(10108, -1); }    /* WSASERVICE_NOT_FOUND */

/* ---------------------------------------------------------------- sockets */
static vb_i64 ws_new(vb_i64 waf, vb_i64 type, vb_i64 proto)
{
    int af = ws_af(waf);
    if (af < 0 || af == AF_UNSPEC) return ws_fail(10047, -1);
    if (type < 1 || type > 3) return ws_fail(10044, -1);
    int fd = socket(af, (int)type | SOCK_CLOEXEC, (int)proto);
    if (fd < 0) return ws_errno(-1);
    int one = 1;
    if (type == SOCK_STREAM)                    /* Windows binds a port whose old connections are in TIME_WAIT */
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (af == AF_INET6) setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &one, sizeof one);   /* (Windows' default) */
    vb_i32 h = ws_add(fd, af, (int)type);
    if (!h) { close(fd); return ws_fail(10055, -1); }
    return h;
}
static vb_i64 ws2_socket(args *x) { WS_BEGIN(-1); return ws_new(a_int(x, 0), a_int(x, 1), a_int(x, 2)); }
static vb_i64 ws2_WSASocket(args *x) { WS_BEGIN(-1); return ws_new(a_int(x, 0), a_int(x, 1), a_int(x, 2)); }
static vb_i64 ws2_closesocket(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    ws_remove(k);
    return 0;
}
static vb_i64 ws2_bind(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    struct sockaddr_storage ss; socklen_t sl;
    int e = ws_sa_in((const unsigned char *)a_ptr(x, 1, 16), ws_alen(x, 2), &ss, &sl);
    if (e) return ws_fail(e, -1);
    if (k->bound) return ws_fail(10022, -1);
    if (ss.ss_family != k->af) return ws_fail(10047, -1);
    if (bind(k->fd, (struct sockaddr *)&ss, sl) < 0) return ws_errno(-1);
    k->bound = 1;
    return 0;
}
static vb_i64 ws2_listen(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    if (k->type != SOCK_STREAM) return ws_fail(10045, -1);
    if (k->connected || k->connecting) return ws_fail(10056, -1);
    if (!k->bound) return ws_fail(10022, -1);   /* (Linux would bind it to a port of its own) */
    int b = (int)a_int(x, 1);
    if (listen(k->fd, b < 1 ? 1 : b > 200 ? 200 : b) < 0) return ws_errno(-1);
    k->listening = 1;
    return 0;
}
static void ws_nonblock(wsk *k, int on)
{
    int fl = fcntl(k->fd, F_GETFL);
    if (fl >= 0) fcntl(k->fd, F_SETFL, on ? fl | O_NONBLOCK : fl & ~O_NONBLOCK);
    k->nb = (unsigned char)(on != 0);
}
static void ws_timer_on(void) { if (vb_ws_timer_hook) vb_ws_timer_hook(1); }
static vb_i64 ws2_accept(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    if (!k->listening) return ws_fail(10022, -1);
    unsigned char *pa = (unsigned char *)a_ptr(x, 1, 16);
    vb_i32 *pl = (vb_i32 *)a_ptr(x, 2, 4);
    if (pa && pl && *pl < 16) return ws_fail(10014, -1);
    struct sockaddr_storage ss; socklen_t sl = sizeof ss;
    int fd = accept4(k->fd, (struct sockaddr *)&ss, &sl, SOCK_CLOEXEC);
    k->armed |= FDA;                            /* (FD_ACCEPT again when another one waits) */
    if (fd < 0) return ws_errno(-1);
    vb_i32 h = ws_add(fd, k->af, SOCK_STREAM);
    if (!h) { close(fd); return ws_fail(10055, -1); }
    wsk *n = ws_get(h);
    n->bound = n->connected = 1;
    n->rcvbuf = k->rcvbuf; n->sndbuf = k->sndbuf;
    if (k->nb || k->ev) ws_nonblock(n, 1);
    if (k->ev) { n->hwnd = k->hwnd; n->msg = k->msg; n->ev = k->ev; n->armed = k->ev; }   /* (as the listening one) */
    if (pa) ws_sa_out(&ss, pa, pl);
    return h;
}
/* a connect in progress: done? (1: no longer in progress) */
static int ws_progress(wsk *k)
{
    if (!k->connecting) return 1;
    struct pollfd p = { k->fd, POLLOUT, 0 };
    if (poll(&p, 1, 0) <= 0 || !p.revents) return 0;
    int e = 0; socklen_t el = sizeof e;
    getsockopt(k->fd, SOL_SOCKET, SO_ERROR, &e, &el);
    k->connecting = 0;
    if (e) k->conn_err = ws_code(e); else k->connected = 1;
    return 1;
}
static vb_i64 ws2_connect(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    struct sockaddr_storage ss; socklen_t sl;
    int e = ws_sa_in((const unsigned char *)a_ptr(x, 1, 16), ws_alen(x, 2), &ss, &sl);
    if (e) return ws_fail(e, -1);
    if (k->listening) return ws_fail(10022, -1);
    if (k->type == SOCK_STREAM) {
        ws_progress(k);
        if (k->connected) return ws_fail(10056, -1);
        if (k->connecting) return ws_fail(10037, -1);
    }
    k->conn_err = 0;
    int r = connect(k->fd, (struct sockaddr *)&ss, sl);
    if (k->type != SOCK_STREAM) {
        if (r < 0) return ws_errno(-1);
        k->bound = 1; k->connected = 1;
        return 0;
    }
    k->bound = 1;
    if (k->nb) {                                /* Windows: always WSAEWOULDBLOCK, then FD_CONNECT / select */
        if (r < 0 && errno != EINPROGRESS) { k->conn_err = ws_code(errno); }
        k->connecting = 1;
        if (r == 0) { k->connecting = 0; k->connected = 1; k->armed |= FDC | FDW; }
        else if (k->conn_err) k->connecting = 0, k->armed |= FDC;
        else k->armed |= FDC | FDW;
        if (k->ev) ws_timer_on();
        return ws_fail(10035, -1);
    }
    if (r < 0) return ws_errno(-1);
    k->connected = 1;
    return 0;
}
static int ws_flags(vb_i64 f) { return (int)(f & 7) | MSG_NOSIGNAL; }   /* MSG_OOB 1, MSG_PEEK 2, MSG_DONTROUTE 4: the same */
static vb_i64 ws_sendcommon(wsk *k, const void *buf, vb_i64 n, vb_i64 flags, const struct sockaddr_storage *to, socklen_t tl)
{
    if (n < 0) return ws_fail(10014, -1);
    if (k->shut_wr) return ws_fail(10058, -1);
    if (k->type == SOCK_STREAM) {
        ws_progress(k);
        if (!k->connected) return ws_fail(10057, -1);
        to = 0;
    } else if (!to && !k->connected) return ws_fail(10057, -1);
    if (n && !buf) return ws_fail(10014, -1);
    ssize_t r = to ? sendto(k->fd, buf, (size_t)n, ws_flags(flags), (const struct sockaddr *)to, tl)
                   : send(k->fd, buf, (size_t)n, ws_flags(flags));
    if (r < 0) {
        if (errno == EAGAIN) k->armed |= FDW;   /* FD_WRITE when it can be sent */
        if (errno == EAGAIN && !k->nb && k->sndtimeo) return ws_fail(10060, -1);
        return ws_errno(-1);
    }
    if (to) k->bound = 1;
    return (vb_i64)r;
}
static vb_i64 ws2_send(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_i64 n = a_int(x, 2);
    return ws_sendcommon(k, n > 0 ? a_ptr(x, 1, (vb_i32)n) : 0, n, a_int(x, 3), 0, 0);
}
static vb_i64 ws2_sendto(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_i64 n = a_int(x, 2);
    const unsigned char *pa = (const unsigned char *)a_ptr(x, 4, 16);
    struct sockaddr_storage ss; socklen_t sl;
    if (k->type != SOCK_STREAM && pa) {
        int e = ws_sa_in(pa, ws_alen(x, 5), &ss, &sl);
        if (e) return ws_fail(e, -1);
        return ws_sendcommon(k, n > 0 ? a_ptr(x, 1, (vb_i32)n) : 0, n, a_int(x, 3), &ss, sl);
    }
    return ws_sendcommon(k, n > 0 ? a_ptr(x, 1, (vb_i32)n) : 0, n, a_int(x, 3), 0, 0);
}
/* recv / recvfrom / WSARecvEx: *partial 1 for a datagram bigger than the buffer (10040, or MSG_PARTIAL) */
static vb_i64 ws_recvcommon(wsk *k, void *buf, vb_i64 n, vb_i64 flags, struct sockaddr_storage *from, socklen_t *fl,
                            int *partial)
{
    if (partial) *partial = 0;
    if (n < 0 || (n && !buf)) return ws_fail(10014, -1);
    if (k->type == SOCK_STREAM) {
        ws_progress(k);
        if (!k->connected) return ws_fail(10057, -1);
    } else if (!k->bound) return ws_fail(10022, -1);
    if (k->shut_rd) return ws_fail(10058, -1);
    k->armed |= FDR;                            /* (FD_READ again while data waits) */
    int f = ws_flags(flags) & ~MSG_NOSIGNAL;
    if (k->type != SOCK_STREAM) f |= MSG_TRUNC;
    ssize_t r = from ? recvfrom(k->fd, buf, (size_t)n, f, (struct sockaddr *)from, fl) : recv(k->fd, buf, (size_t)n, f);
    if (r < 0) {
        if (errno == EAGAIN && !k->nb && k->rcvtimeo) return ws_fail(10060, -1);
        return ws_errno(-1);
    }
    if (k->type != SOCK_STREAM && r > n) {
        if (partial) *partial = 1;
        return n;
    }
    return (vb_i64)r;
}
static vb_i64 ws2_recv(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_i64 n = a_int(x, 2);
    int part = 0;
    vb_i64 r = ws_recvcommon(k, n > 0 ? a_ptr(x, 1, (vb_i32)n) : 0, n, a_int(x, 3), 0, 0, &part);
    return part ? ws_fail(10040, -1) : r;
}
static vb_i64 ws2_WSARecvEx(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_i64 n = a_int(x, 2);
    vb_i32 *pf = (vb_i32 *)a_ptr(x, 3, 4);
    int part = 0;
    vb_i64 r = ws_recvcommon(k, n > 0 ? a_ptr(x, 1, (vb_i32)n) : 0, n, pf ? *pf : 0, 0, 0, &part);
    if (pf && r >= 0) *pf = part ? 0x8000 : 0;   /* MSG_PARTIAL */
    return r;
}
static vb_i64 ws2_recvfrom(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_i64 n = a_int(x, 2);
    unsigned char *pa = (unsigned char *)a_ptr(x, 4, 16);
    vb_i32 *pl = (vb_i32 *)a_ptr(x, 5, 4);
    if (k->type != SOCK_STREAM && !k->bound) return ws_fail(10022, -1);   /* (before the length: Windows) */
    if (pa && pl && *pl < (k->af == AF_INET6 ? 28 : 16)) return ws_fail(10014, -1);
    struct sockaddr_storage ss; socklen_t sl = sizeof ss; memset(&ss, 0, sizeof ss);
    int part = 0;
    vb_i64 r = ws_recvcommon(k, n > 0 ? a_ptr(x, 1, (vb_i32)n) : 0, n, a_int(x, 3), &ss, &sl, &part);
    if (r >= 0 && pa && pl && ss.ss_family) ws_sa_out(&ss, pa, pl);
    return part ? ws_fail(10040, -1) : r;
}
static vb_i64 ws2_shutdown(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_i64 how = a_int(x, 1);
    if (how < 0 || how > 2) return ws_fail(10022, -1);
    ws_progress(k);
    if (k->type == SOCK_STREAM && !k->connected) return ws_fail(10057, -1);
    if (shutdown(k->fd, (int)how) < 0 && errno != ENOTCONN) return ws_errno(-1);
    if (how != 1) k->shut_rd = 1;
    if (how != 0) k->shut_wr = 1;
    return 0;
}
static vb_i64 ws_name(args *x, int peer)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    unsigned char *pa = (unsigned char *)a_ptr(x, 1, 16);
    vb_i32 *pl = (vb_i32 *)a_ptr(x, 2, 4);
    if (!pa || !pl) return ws_fail(10014, -1);
    if (peer) { ws_progress(k); if (!k->connected) return ws_fail(10057, -1); }
    else if (!k->bound) return ws_fail(10022, -1);
    struct sockaddr_storage ss; socklen_t sl = sizeof ss; memset(&ss, 0, sizeof ss);
    if ((peer ? getpeername(k->fd, (struct sockaddr *)&ss, &sl) : getsockname(k->fd, (struct sockaddr *)&ss, &sl)) < 0)
        return ws_errno(-1);
    int e = ws_sa_out(&ss, pa, pl);
    return e ? ws_fail(e, -1) : 0;
}
static vb_i64 ws2_getsockname(args *x) { return ws_name(x, 0); }
static vb_i64 ws2_getpeername(args *x) { return ws_name(x, 1); }

/* ioctlsocket: FIONBIO, FIONREAD, SIOCATMARK */
static vb_i64 ws2_ioctlsocket(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_u32 cmd = (vb_u32)a_int(x, 1);
    vb_i32 *p = (vb_i32 *)a_ptr(x, 2, 4);
    if (!p) return ws_fail(10014, -1);
    if (cmd == 0x8004667Eu) {                   /* FIONBIO: not back to blocking while WSAAsyncSelect */
        if (!*p && k->ev) return ws_fail(10022, -1);
        ws_nonblock(k, *p != 0);
        return 0;
    }
    if (cmd == 0x4004667Fu) {                   /* FIONREAD */
        int n = 0;
        if (k->listening) { *p = 0; return 0; }
        if (ioctl(k->fd, FIONREAD, &n) < 0) return ws_errno(-1);
        *p = n;
        return 0;
    }
    if (cmd == 0x40047307u) { *p = 1; return 0; }   /* SIOCATMARK: no urgent data */
    return ws_fail(10022, -1);
}

/* ---------------------------------------------------------------- options */
/* an IP option of Windows as Linux's; wsock32 (Winsock 1.1) numbers them otherwise */
static int ws_ipopt(vb_i64 o, int v1)
{
    if (v1) switch (o) {
        case 1: return IP_OPTIONS; case 2: return IP_MULTICAST_IF; case 3: return IP_MULTICAST_TTL;
        case 4: return IP_MULTICAST_LOOP; case 5: return IP_ADD_MEMBERSHIP; case 6: return IP_DROP_MEMBERSHIP;
        case 7: return IP_TTL; case 8: return IP_TOS; case 9: return IP_MTU_DISCOVER;
        }
    else switch (o) {
        case 1: return IP_OPTIONS; case 2: return IP_HDRINCL; case 3: return IP_TOS; case 4: return IP_TTL;
        case 9: return IP_MULTICAST_IF; case 10: return IP_MULTICAST_TTL; case 11: return IP_MULTICAST_LOOP;
        case 12: return IP_ADD_MEMBERSHIP; case 13: return IP_DROP_MEMBERSHIP; case 14: return IP_MTU_DISCOVER;
        }
    return -1;
}
static int ws_ip6opt(vb_i64 o)
{
    switch (o) {
    case 4: return IPV6_UNICAST_HOPS; case 9: return IPV6_MULTICAST_IF; case 10: return IPV6_MULTICAST_HOPS;
    case 11: return IPV6_MULTICAST_LOOP; case 12: return IPV6_ADD_MEMBERSHIP; case 13: return IPV6_DROP_MEMBERSHIP;
    case 27: return IPV6_V6ONLY;
    }
    return -1;
}
static vb_i32 ws_rd32(const unsigned char *p, vb_i64 n)
{
    vb_i32 v = 0;
    memcpy(&v, p, (size_t)(n >= 4 ? 4 : n > 0 ? n : 0));
    if (n == 1) v = p[0];
    if (n == 2) { vb_u16 s; memcpy(&s, p, 2); v = s; }
    return v;
}
static vb_i64 ws_setopt(args *x, int v1)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_i64 lev = a_int(x, 1) & 0xFFFFFFFF, opt = a_int(x, 2) & 0xFFFFFFFF, n = a_int(x, 4);
    const unsigned char *p = (const unsigned char *)a_ptr(x, 3, n > 0 && n < 64 ? (vb_i32)n : 4);
    if (!p || n < 1) return ws_fail(10014, -1);
    vb_i32 v = ws_rd32(p, n);
    int iv = v != 0, r = 0;
    if (lev == 0xFFFF) {
        switch (opt) {
        case 0x0001: return 0;                  /* SO_DEBUG */
        case 0x0004:                            /* SO_REUSEADDR */
            k->reuse = (unsigned char)iv;
            if (k->type != SOCK_STREAM) setsockopt(k->fd, SOL_SOCKET, SO_REUSEADDR, &iv, sizeof iv);
            return 0;
        case 0xFFFFFFFB: k->excl = (unsigned char)iv; return 0;   /* SO_EXCLUSIVEADDRUSE */
        case 0x0008: if (k->type != SOCK_STREAM) return ws_fail(10042, -1);
            r = setsockopt(k->fd, SOL_SOCKET, SO_KEEPALIVE, &iv, sizeof iv); break;
        case 0x0010: r = setsockopt(k->fd, SOL_SOCKET, SO_DONTROUTE, &iv, sizeof iv); break;
        case 0x0020: if (k->type == SOCK_STREAM) return ws_fail(10042, -1);
            r = setsockopt(k->fd, SOL_SOCKET, SO_BROADCAST, &iv, sizeof iv); break;
        case 0x0080: {                          /* SO_LINGER: two Integers */
            if (k->type != SOCK_STREAM) return ws_fail(10042, -1);
            if (n < 4) return ws_fail(10014, -1);
            vb_u16 on, sec; memcpy(&on, p, 2); memcpy(&sec, p + 2, 2);
            struct linger l = { on != 0, sec };
            r = setsockopt(k->fd, SOL_SOCKET, SO_LINGER, &l, sizeof l); break; }
        case 0xFFFFFF7F: {                      /* SO_DONTLINGER */
            if (k->type != SOCK_STREAM) return ws_fail(10042, -1);
            struct linger l = { 0, 0 }; socklen_t ll = sizeof l;
            getsockopt(k->fd, SOL_SOCKET, SO_LINGER, &l, &ll);
            l.l_onoff = !iv;
            r = setsockopt(k->fd, SOL_SOCKET, SO_LINGER, &l, sizeof l); break; }
        case 0x0100: r = setsockopt(k->fd, SOL_SOCKET, SO_OOBINLINE, &iv, sizeof iv); break;
        case 0x1001: case 0x1002: {             /* SO_SNDBUF, SO_RCVBUF: kept as set (Linux doubles them) */
            if (n < 4) return ws_fail(10014, -1);
            int b = v < 0 ? 0 : v;
            if (opt == 0x1001) k->sndbuf = v; else k->rcvbuf = v;
            if (b > 0) setsockopt(k->fd, SOL_SOCKET, opt == 0x1001 ? SO_SNDBUF : SO_RCVBUF, &b, sizeof b);
            return 0; }
        case 0x1005: case 0x1006: {             /* SO_SNDTIMEO, SO_RCVTIMEO: milliseconds */
            if (n < 4) return ws_fail(10014, -1);
            struct timeval tv = { v / 1000, (v % 1000) * 1000 };
            if (v < 0) tv.tv_sec = tv.tv_usec = 0;
            if (opt == 0x1005) k->sndtimeo = v; else k->rcvtimeo = v;
            r = setsockopt(k->fd, SOL_SOCKET, opt == 0x1005 ? SO_SNDTIMEO : SO_RCVTIMEO, &tv, sizeof tv); break; }
        case 0x3002: k->cond_accept = iv; return 0;   /* SO_CONDITIONAL_ACCEPT */
        case 0x700B: case 0x7010: return 0;     /* SO_UPDATE_ACCEPT_CONTEXT, SO_UPDATE_CONNECT_CONTEXT */
        default: return ws_fail(10042, -1);
        }
    } else if (lev == 6) {                      /* IPPROTO_TCP */
        if (k->type != SOCK_STREAM) return ws_fail(10042, -1);
        if (opt == 1) r = setsockopt(k->fd, IPPROTO_TCP, TCP_NODELAY, &iv, sizeof iv);
        else return ws_fail(10042, -1);
    } else if (lev == 0) {                      /* IPPROTO_IP */
        int o = ws_ipopt(opt, v1);
        if (o < 0) return ws_fail(10042, -1);
        if (o == IP_ADD_MEMBERSHIP || o == IP_DROP_MEMBERSHIP) {
            if (n < 8) return ws_fail(10014, -1);
            r = setsockopt(k->fd, IPPROTO_IP, o, p, 8);
        } else if (o == IP_MULTICAST_IF) r = setsockopt(k->fd, IPPROTO_IP, o, p, 4);
        else if (o == IP_MTU_DISCOVER) { int d = v ? IP_PMTUDISC_DO : IP_PMTUDISC_DONT; r = setsockopt(k->fd, IPPROTO_IP, o, &d, sizeof d); }
        else r = setsockopt(k->fd, IPPROTO_IP, o, &v, sizeof v);
    } else if (lev == 41) {                     /* IPPROTO_IPV6 */
        int o = ws_ip6opt(opt);
        if (o < 0 || k->af != AF_INET6) return ws_fail(10042, -1);
        if (o == IPV6_ADD_MEMBERSHIP || o == IPV6_DROP_MEMBERSHIP) {
            if (n < 20) return ws_fail(10014, -1);
            r = setsockopt(k->fd, IPPROTO_IPV6, o, p, 20);
        } else r = setsockopt(k->fd, IPPROTO_IPV6, o, &v, sizeof v);
    } else return ws_fail(10022, -1);
    return r < 0 ? ws_errno(-1) : 0;
}
static vb_i64 ws_getopt(args *x, int v1)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_i64 lev = a_int(x, 1) & 0xFFFFFFFF, opt = a_int(x, 2) & 0xFFFFFFFF;
    vb_i32 *pl = (vb_i32 *)a_ptr(x, 4, 4);
    if (!pl) return ws_fail(10014, -1);
    unsigned char *p = (unsigned char *)a_ptr(x, 3, *pl > 0 && *pl < 64 ? *pl : 4);
    if (!p) return ws_fail(10014, -1);
    int v = 0, bytes = 4; socklen_t vl = sizeof v;
    #define WSGET(L, O) do { if (getsockopt(k->fd, (L), (O), &v, &vl) < 0) return ws_errno(-1); } while (0)
    if (lev == 0xFFFF) {
        switch (opt) {
        case 0x0001: v = 0; break;
        case 0x0002: v = k->listening; break;  /* SO_ACCEPTCONN */
        case 0x0004: v = k->reuse; break;
        case 0xFFFFFFFB: v = k->excl; break;
        case 0x0008: if (k->type != SOCK_STREAM) return ws_fail(10042, -1);
            WSGET(SOL_SOCKET, SO_KEEPALIVE); bytes = 1; break;   /* (Windows writes one byte) */
        case 0x0010: WSGET(SOL_SOCKET, SO_DONTROUTE); break;
        case 0x0020: if (k->type == SOCK_STREAM) return ws_fail(10042, -1);
            WSGET(SOL_SOCKET, SO_BROADCAST); break;
        case 0x0080: case 0xFFFFFF7F: {
            if (k->type != SOCK_STREAM) return ws_fail(10042, -1);
            struct linger l = { 0, 0 }; socklen_t ll = sizeof l;
            if (getsockopt(k->fd, SOL_SOCKET, SO_LINGER, &l, &ll) < 0) return ws_errno(-1);
            if (opt == 0xFFFFFF7F) { v = !l.l_onoff; break; }
            if (*pl < 4) return ws_fail(10014, -1);
            vb_u16 on = (vb_u16)(l.l_onoff != 0), sec = (vb_u16)l.l_linger;
            memcpy(p, &on, 2); memcpy(p + 2, &sec, 2); *pl = 4;
            return 0; }
        case 0x0100: WSGET(SOL_SOCKET, SO_OOBINLINE); break;
        case 0x1001: v = k->sndbuf >= 0 ? k->sndbuf : 8192; break;
        case 0x1002: v = k->rcvbuf >= 0 ? k->rcvbuf : 8192; break;
        case 0x1005: v = k->sndtimeo; break;
        case 0x1006: v = k->rcvtimeo; break;
        case 0x1007:                            /* SO_ERROR: a failed connect stays */
            ws_progress(k);
            if (k->conn_err) { v = k->conn_err; break; }
            WSGET(SOL_SOCKET, SO_ERROR); v = v ? ws_code(v) : 0; break;
        case 0x1008: v = k->type; break;
        case 0x2003: v = k->type == SOCK_DGRAM ? 65507 : 0x7FFFFFFF; break;   /* SO_MAX_MSG_SIZE */
        case 0x3002: v = k->cond_accept; break;
        case 0x700C: v = k->connected ? 0 : -1; break;   /* SO_CONNECT_TIME (seconds) */
        default: return ws_fail(10042, -1);
        }
    } else if (lev == 6) {
        if (k->type != SOCK_STREAM || opt != 1) return ws_fail(10042, -1);
        WSGET(IPPROTO_TCP, TCP_NODELAY); bytes = 1;
    } else if (lev == 0) {
        int o = ws_ipopt(opt, v1);
        if (o < 0) return ws_fail(10042, -1);
        if (o == IP_MULTICAST_IF) {
            struct in_addr a; socklen_t al = sizeof a; memset(&a, 0, sizeof a);
            if (getsockopt(k->fd, IPPROTO_IP, o, &a, &al) < 0) return ws_errno(-1);
            memcpy(&v, &a, 4);
        } else if (o == IP_MTU_DISCOVER) { WSGET(IPPROTO_IP, o); v = v == IP_PMTUDISC_DO; }
        else WSGET(IPPROTO_IP, o);
    } else if (lev == 41) {
        int o = ws_ip6opt(opt);
        if (o < 0 || k->af != AF_INET6) return ws_fail(10042, -1);
        WSGET(IPPROTO_IPV6, o);
    } else return ws_fail(10022, -1);
    #undef WSGET
    if (*pl < bytes) return ws_fail(10014, -1);
    memcpy(p, &v, (size_t)bytes);
    if (bytes == 4) *pl = 4;
    return 0;
}
static vb_i64 ws2_setsockopt(args *x) { return ws_setopt(x, 0); }
static vb_i64 ws2_getsockopt(args *x) { return ws_getopt(x, 0); }
static vb_i64 ws1_setsockopt(args *x) { return ws_setopt(x, 1); }
static vb_i64 ws1_getsockopt(args *x) { return ws_getopt(x, 1); }

/* ---------------------------------------------------------------- select: FD_SETs of Windows (count, 64 handles) */
static vb_i64 ws2_select(args *x)
{
    WS_BEGIN(-1);
    vb_u32 *set[3];
    for (int i = 0; i < 3; i++) set[i] = (vb_u32 *)a_ptr(x, 1 + i, 4);
    const vb_i32 *tv = (const vb_i32 *)a_ptr(x, 4, 8);
    int total = 0;
    for (int i = 0; i < 3; i++) {
        if (!set[i]) continue;
        if (set[i][0] > 64) return ws_fail(10022, -1);
        total += (int)set[i][0];
        for (vb_u32 j = 0; j < set[i][0]; j++) if (!ws_get((vb_i32)set[i][1 + j])) return ws_fail(10038, -1);
    }
    if (!total) return ws_fail(10022, -1);      /* (Windows: no socket at all) */
    long ms = tv ? (long)tv[0] * 1000 + (tv[1] + 999) / 1000 : -1;
    if (tv && (tv[0] < 0 || tv[1] < 0)) return ws_fail(10022, -1);
    struct timespec t0; clock_gettime(CLOCK_MONOTONIC, &t0);
    vb_u32 res[3][65];
    for (;;) {
        struct pollfd pf[192]; int np = 0;
        for (int i = 0; i < 3; i++) {
            if (!set[i]) continue;
            for (vb_u32 j = 0; j < set[i][0]; j++) {
                wsk *k = ws_get((vb_i32)set[i][1 + j]);
                pf[np].fd = k->fd; pf[np].revents = 0;
                pf[np].events = (short)(i == 0 ? POLLIN : i == 1 ? POLLOUT : POLLPRI);
                np++;
            }
        }
        long wait = ms;
        if (ms > 0) {                           /* what is left of the time */
            struct timespec t1; clock_gettime(CLOCK_MONOTONIC, &t1);
            long gone = (long)((t1.tv_sec - t0.tv_sec) * 1000 + (t1.tv_nsec - t0.tv_nsec) / 1000000);
            wait = ms - gone; if (wait < 0) wait = 0;
        }
        vb_files_flush();
        int pr = poll(pf, (nfds_t)np, (int)(wait > 1000 ? 1000 : wait < 0 ? 1000 : wait));
        if (pr < 0 && errno != EINTR) return ws_errno(-1);
        int found = 0, q = 0;
        for (int i = 0; i < 3; i++) {
            res[i][0] = 0;
            if (!set[i]) continue;
            for (vb_u32 j = 0; j < set[i][0]; j++, q++) {
                wsk *k = ws_get((vb_i32)set[i][1 + j]);
                short rv = pf[q].revents;
                int ok = 0;
                if (i == 1 || i == 2) ws_progress(k);
                if (i == 0) ok = (rv & (POLLIN | POLLHUP | POLLERR)) != 0;
                else if (i == 1) ok = !k->connecting && !k->conn_err && (rv & (POLLOUT | POLLERR | POLLHUP)) != 0 &&
                                      (k->type != SOCK_STREAM || k->connected);
                else ok = (rv & POLLPRI) != 0 || (k->conn_err && !k->connected);   /* (a failed connect: here) */
                if (ok) res[i][1 + res[i][0]++] = set[i][1 + j];
            }
            found += (int)res[i][0];
        }
        if (found || (ms >= 0 && pr >= 0 && wait <= 1000 && (ms == 0 || wait == 0 || pr == 0))) {
            if (!found && ms > 0) {             /* (the wait of poll was cut to 1 s: go on while time is left) */
                struct timespec t1; clock_gettime(CLOCK_MONOTONIC, &t1);
                long gone = (long)((t1.tv_sec - t0.tv_sec) * 1000 + (t1.tv_nsec - t0.tv_nsec) / 1000000);
                if (gone < ms) continue;
            }
            for (int i = 0; i < 3; i++)
                if (set[i]) memcpy(set[i], res[i], sizeof(vb_u32) * (1 + res[i][0]));
            return found;
        }
    }
}
static vb_i64 ws2_FDIsSet(args *x)              /* __WSAFDIsSet(s, set) */
{
    const vb_u32 *set = (const vb_u32 *)a_ptr(x, 1, 4);
    if (!set) return 0;
    for (vb_u32 j = 0; j < set[0] && j < 64; j++) if (set[1 + j] == (vb_u32)a_int(x, 0)) return 1;
    return 0;
}

/* ---------------------------------------------------------------- addresses as text */
/* inet_addr as Windows reads it: 1 to 4 parts, decimal / octal (0..) / hex (0x..), the last fills the rest, after it
   only the end or a space ("10.0.0.1 " is one, " 10.0.0.1" and "10.0.0.1x" are not); INADDR_NONE otherwise */
static int ws_aton(const char *s, vb_u32 *out)
{
    vb_u32 part[4]; int n = 0;
    const unsigned char *p = (const unsigned char *)s;
    if (!p || !*p) return 0;
    for (;;) {
        if (!isdigit(*p)) return 0;
        unsigned long long v = 0; int base = 10;
        if (*p == '0') {
            if (p[1] == 'x' || p[1] == 'X') { base = 16; p += 2; if (!isxdigit(*p)) return 0; }
            else base = 8;
        }
        for (;; p++) {
            int c = *p, d;
            if (base == 16 && isxdigit(c)) d = isdigit(c) ? c - '0' : tolower(c) - 'a' + 10;
            else if (isdigit(c)) { if (base == 8 && c > '7') return 0; d = c - '0'; }
            else break;
            v = v * (unsigned)base + (unsigned)d;
            if (v > 0xFFFFFFFFull) return 0;
        }
        if (n == 4) return 0;
        part[n++] = (vb_u32)v;
        if (*p == '.') { p++; continue; }
        break;
    }
    if (*p && !isspace(*p)) return 0;
    vb_u32 r = 0;
    switch (n) {
    case 1: r = part[0]; break;
    case 2: if (part[0] > 255 || part[1] > 0xFFFFFF) return 0; r = part[0] << 24 | part[1]; break;
    case 3: if (part[0] > 255 || part[1] > 255 || part[2] > 0xFFFF) return 0; r = part[0] << 24 | part[1] << 16 | part[2]; break;
    default: for (int i = 0; i < 4; i++) if (part[i] > 255) return 0;
        r = part[0] << 24 | part[1] << 16 | part[2] << 8 | part[3];
    }
    *out = htonl(r);
    return 1;
}
static vb_i64 ws2_inet_addr(args *x)
{
    vb_u32 a;
    emu_lasterr = 0;
    return ws_aton(a_str(x, 0), &a) ? (vb_i32)a : (vb_i32)0xFFFFFFFF;
}
static char ws_ntoa_buf[20];
static vb_i64 ws2_inet_ntoa(args *x)
{
    vb_u32 a = (vb_u32)a_int(x, 0);
    const unsigned char *b = (const unsigned char *)&a;
    emu_lasterr = 0;
    snprintf(ws_ntoa_buf, sizeof ws_ntoa_buf, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    return vb_varptr(ws_ntoa_buf, (vb_i32)sizeof ws_ntoa_buf);   /* (the same buffer each time, as Windows) */
}
static vb_i64 ws2_inet_pton(args *x)
{
    emu_lasterr = 0;
    int af = ws_af(a_int(x, 0));
    if (af != AF_INET && af != AF_INET6) return ws_fail(10047, -1);
    const char *s = a_str(x, 1);
    void *d = a_ptr(x, 2, af == AF_INET ? 4 : 16);
    if (!s || !d) return ws_fail(10014, -1);
    return inet_pton(af, s, d) == 1 ? 1 : 0;
}
static vb_i64 ws2_inet_ntop(args *x)
{
    emu_lasterr = 0;
    int af = ws_af(a_int(x, 0));
    if (af != AF_INET && af != AF_INET6) return ws_fail(10047, 0);
    const void *a = a_ptr(x, 1, af == AF_INET ? 4 : 16);
    char *buf = a_str(x, 2);
    vb_i64 n = a_int(x, 3);
    char t[64];
    if (!a || !buf || !inet_ntop(af, a, t, sizeof t)) return ws_fail(10014, 0);
    if ((vb_i64)strlen(t) + 1 > n) return ws_fail(10022, 0);
    strcpy(buf, t);
    return vb_varptr(buf, (vb_i32)n);
}
/* "a.b.c.d:port" / "[v6]:port" of a SOCKADDR */
static int ws_satext(const struct sockaddr_storage *ss, char *t, size_t n)
{
    char a[64];
    if (ss->ss_family == AF_INET) {
        const struct sockaddr_in *s = (const struct sockaddr_in *)ss;
        inet_ntop(AF_INET, &s->sin_addr, a, sizeof a);
        if (s->sin_port) snprintf(t, n, "%s:%u", a, ntohs(s->sin_port)); else snprintf(t, n, "%s", a);
        return 1;
    }
    if (ss->ss_family == AF_INET6) {
        const struct sockaddr_in6 *s = (const struct sockaddr_in6 *)ss;
        inet_ntop(AF_INET6, &s->sin6_addr, a, sizeof a);
        if (s->sin6_port) snprintf(t, n, "[%s]:%u", a, ntohs(s->sin6_port)); else snprintf(t, n, "%s", a);
        return 1;
    }
    return 0;
}
static vb_i64 ws2_WSAAddressToStringA(args *x)
{
    WS_BEGIN(-1);
    struct sockaddr_storage ss; socklen_t sl;
    int e = ws_sa_in((const unsigned char *)a_ptr(x, 0, 16), ws_alen(x, 1), &ss, &sl);
    if (e) return ws_fail(e == 10047 ? 10022 : e, -1);
    char t[96];
    ws_satext(&ss, t, sizeof t);
    char *buf = a_str(x, 3);
    vb_i32 *pl = (vb_i32 *)a_ptr(x, 4, 4);
    if (!pl) return ws_fail(10014, -1);
    vb_i32 need = (vb_i32)strlen(t) + 1;
    if (!buf || *pl < need) { *pl = need; return ws_fail(10014, -1); }
    memcpy(buf, t, (size_t)need);
    *pl = need;
    return 0;
}
static vb_i64 ws2_WSAStringToAddressA(args *x)
{
    WS_BEGIN(-1);
    const char *s = a_str(x, 0);
    int af = ws_af(a_int(x, 1));
    vb_i32 *pl = (vb_i32 *)a_ptr(x, 4, 4);
    unsigned char *out = (unsigned char *)a_ptr(x, 3, 16);
    if (!s || !pl) return ws_fail(10014, -1);
    if (af != AF_INET && af != AF_INET6) return ws_fail(10047, -1);
    int need = af == AF_INET ? 16 : 28;
    if (!out || *pl < need) { *pl = need; return ws_fail(10014, -1); }
    char h[128]; unsigned port = 0;
    snprintf(h, sizeof h, "%s", s);
    char *host = h;
    if (af == AF_INET) {
        char *c = strchr(h, ':');
        if (c) { *c = 0; char *end; port = (unsigned)strtoul(c + 1, &end, 10); if (*end || port > 65535) return ws_fail(10022, -1); }
        struct in_addr a;
        if (inet_pton(AF_INET, host, &a) != 1) return ws_fail(10022, -1);
        memset(out, 0, 16); out[0] = 2;
        vb_u16 np = htons((vb_u16)port); memcpy(out + 2, &np, 2); memcpy(out + 4, &a, 4);
        *pl = 16;
        return 0;
    }
    if (h[0] == '[') {
        char *e = strchr(h, ']');
        if (!e) return ws_fail(10022, -1);
        *e = 0; host = h + 1;
        if (e[1] == ':') { char *end; port = (unsigned)strtoul(e + 2, &end, 10); if (*end || port > 65535) return ws_fail(10022, -1); }
        else if (e[1]) return ws_fail(10022, -1);
    }
    struct in6_addr a6;
    if (inet_pton(AF_INET6, host, &a6) != 1) return ws_fail(10022, -1);
    memset(out, 0, 28); out[0] = 23;
    vb_u16 np = htons((vb_u16)port); memcpy(out + 2, &np, 2); memcpy(out + 8, &a6, 16);
    *pl = 28;
    return 0;
}

/* ---------------------------------------------------------------- names: hostent / servent / protoent of Windows */
/* a list of names and IPv4 addresses for one host */
typedef struct { char name[256]; char alias[4][128]; int nalias; unsigned char addr[16][4]; int naddr; } ws_host;
static int ws_gai_code(int e)
{
    switch (e) {
    case EAI_NONAME: return 11001;              /* WSAHOST_NOT_FOUND */
    case EAI_AGAIN: return 11002;
#ifdef EAI_NODATA
    case EAI_NODATA: return 11004;
#endif
    case EAI_FAIL: return 11003;
    case EAI_SERVICE: return 10109;             /* WSATYPE_NOT_FOUND */
    case EAI_FAMILY: return 10047;
    case EAI_MEMORY: return 8;
    case EAI_BADFLAGS: return 10022;
    case EAI_SOCKTYPE: return 10044;
    }
    return 11003;
}
static int ws_lookup(const char *name, ws_host *h)  /* 0, or the error of Windows */
{
    memset(h, 0, sizeof *h);
    vb_u32 a;
    char local[256];
    if (!name || !*name) {                      /* "": this computer */
        if (gethostname(local, sizeof local - 1) < 0) strcpy(local, "localhost");
        local[sizeof local - 1] = 0;
        name = local;
    }
    if (ws_aton(name, &a) && strchr(name, '.')) {   /* a dotted number: itself, without asking */
        snprintf(h->name, sizeof h->name, "%s", name);
        memcpy(h->addr[0], &a, 4); h->naddr = 1;
        return 0;
    }
    struct addrinfo hints, *res = 0, *r;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM; hints.ai_flags = AI_CANONNAME;
    int e = getaddrinfo(name, 0, &hints, &res);
    if (e) {
        if (name == local) {                    /* (this computer without a name in DNS: its loopback) */
            snprintf(h->name, sizeof h->name, "%s", name);
            h->addr[0][0] = 127; h->addr[0][3] = 1; h->naddr = 1;
            return 0;
        }
        return ws_gai_code(e);
    }
    snprintf(h->name, sizeof h->name, "%s", res->ai_canonname && *res->ai_canonname ? res->ai_canonname : name);
    for (r = res; r && h->naddr < 16; r = r->ai_next) {
        const unsigned char *b = (const unsigned char *)&((struct sockaddr_in *)r->ai_addr)->sin_addr;
        int dup = 0;
        for (int i = 0; i < h->naddr; i++) if (!memcmp(h->addr[i], b, 4)) dup = 1;
        if (!dup) memcpy(h->addr[h->naddr++], b, 4);
    }
    freeaddrinfo(res);
    return h->naddr ? 0 : 11004;
}
/* a HOSTENT of 32-bit Windows in buf (cap bytes), its pointers numbers from base (the number of buf[0]): the size it
   needs (more than cap: nothing written) */
static int ws_hostent_put(unsigned char *buf, int cap, vb_i32 base, const ws_host *h)
{
    int na = h->nalias, nd = h->naddr;
    int off_alias = 16, off_addrl = off_alias + 4 * (na + 1), off_addr = off_addrl + 4 * (nd + 1);
    int off_str = off_addr + 4 * nd, need = off_str + (int)strlen(h->name) + 1;
    for (int i = 0; i < na; i++) need += (int)strlen(h->alias[i]) + 1;
    if (need > cap || !buf) return need;
    memset(buf, 0, (size_t)need);
    vb_i32 v;
    int sp = off_str;
    v = base + sp; memcpy(buf, &v, 4); strcpy((char *)buf + sp, h->name); sp += (int)strlen(h->name) + 1;
    v = base + off_alias; memcpy(buf + 4, &v, 4);
    vb_u16 t = 2, l = 4; memcpy(buf + 8, &t, 2); memcpy(buf + 10, &l, 2);
    v = base + off_addrl; memcpy(buf + 12, &v, 4);
    for (int i = 0; i < na; i++) {
        v = base + sp; memcpy(buf + off_alias + 4 * i, &v, 4);
        strcpy((char *)buf + sp, h->alias[i]); sp += (int)strlen(h->alias[i]) + 1;
    }
    for (int i = 0; i < nd; i++) {
        memcpy(buf + off_addr + 4 * i, h->addr[i], 4);
        v = base + off_addr + 4 * i; memcpy(buf + off_addrl + 4 * i, &v, 4);
    }
    return need;
}
static unsigned char ws_hbuf[2048];             /* the HOSTENT of gethostbyname / gethostbyaddr: one, as Windows */
static vb_i64 ws_hostent_ret(const ws_host *h)
{
    vb_i32 base = vb_varptr(ws_hbuf, (vb_i32)sizeof ws_hbuf);
    if (ws_hostent_put(ws_hbuf, (int)sizeof ws_hbuf, base, h) > (int)sizeof ws_hbuf) return ws_fail(10055, 0);
    return base;
}
static vb_i64 ws2_gethostbyname(args *x)
{
    WS_BEGIN(0);
    ws_host h;
    int e = ws_lookup(a_str(x, 0), &h);
    if (e) return ws_fail(e, 0);
    return ws_hostent_ret(&h);
}
static int ws_reverse(const unsigned char *a4, ws_host *h)
{
    memset(h, 0, sizeof *h);
    struct sockaddr_in s; memset(&s, 0, sizeof s);
    s.sin_family = AF_INET; memcpy(&s.sin_addr, a4, 4);
    if (getnameinfo((struct sockaddr *)&s, sizeof s, h->name, sizeof h->name, 0, 0, NI_NAMEREQD)) return 11004;
    memcpy(h->addr[0], a4, 4); h->naddr = 1;
    return 0;
}
static vb_i64 ws2_gethostbyaddr(args *x)
{
    WS_BEGIN(0);
    const unsigned char *a = (const unsigned char *)a_ptr(x, 0, 4);
    if (!a) return ws_fail(10014, 0);
    if (a_int(x, 2) != 2) return ws_fail(10047, 0);
    ws_host h;
    int e = ws_reverse(a, &h);
    if (e) return ws_fail(e, 0);
    return ws_hostent_ret(&h);
}
static vb_i64 ws2_gethostname(args *x)
{
    WS_BEGIN(-1);
    char *buf = a_str(x, 0), h[256];
    vb_i64 n = a_int(x, 1);
    if (gethostname(h, sizeof h - 1) < 0) strcpy(h, "localhost");
    h[sizeof h - 1] = 0;
    if (!buf || (vb_i64)strlen(h) + 1 > n) return ws_fail(10014, -1);
    strcpy(buf, h);
    return 0;
}
/* services and protocols: those of Linux (/etc/services, /etc/protocols), else the common ones */
static const struct { const char *name; int port; const char *proto; } ws_svc0[] = {
    { "echo", 7, "tcp" }, { "echo", 7, "udp" }, { "discard", 9, "tcp" }, { "daytime", 13, "tcp" }, { "ftp-data", 20, "tcp" },
    { "ftp", 21, "tcp" }, { "ssh", 22, "tcp" }, { "telnet", 23, "tcp" }, { "smtp", 25, "tcp" }, { "time", 37, "tcp" },
    { "domain", 53, "tcp" }, { "domain", 53, "udp" }, { "bootps", 67, "udp" }, { "tftp", 69, "udp" }, { "gopher", 70, "tcp" },
    { "finger", 79, "tcp" }, { "http", 80, "tcp" }, { "pop3", 110, "tcp" }, { "nntp", 119, "tcp" }, { "ntp", 123, "udp" },
    { "imap", 143, "tcp" }, { "snmp", 161, "udp" }, { "irc", 194, "tcp" }, { "ldap", 389, "tcp" }, { "https", 443, "tcp" },
    { "smtps", 465, "tcp" }, { "submission", 587, "tcp" }, { "imaps", 993, "tcp" }, { "pop3s", 995, "tcp" }, { 0, 0, 0 } };
static const struct { const char *name; int num; } ws_proto0[] = {
    { "ip", 0 }, { "icmp", 1 }, { "igmp", 2 }, { "ggp", 3 }, { "tcp", 6 }, { "pup", 12 }, { "udp", 17 }, { "idp", 22 },
    { "ipv6", 41 }, { "ipv6-icmp", 58 }, { "raw", 255 }, { 0, 0 } };
/* a SERVENT (name, aliases, port, proto) / PROTOENT (name, aliases, number) of 32-bit Windows in buf */
static int ws_servent_put(unsigned char *buf, int cap, vb_i32 base, const char *name, int port_net, const char *proto, int is_proto)
{
    int head = is_proto ? 12 : 16, need = head + 4 + (int)strlen(name) + 1 + (is_proto ? 0 : (int)strlen(proto) + 1);
    if (need > cap || !buf) return need;
    memset(buf, 0, (size_t)need);
    vb_i32 v = base + head + 4; memcpy(buf, &v, 4);   /* (the name after the empty list of aliases) */
    v = base + head; memcpy(buf + 4, &v, 4);
    strcpy((char *)buf + head + 4, name);
    vb_u16 pn = (vb_u16)port_net; memcpy(buf + 8, &pn, 2);
    if (!is_proto) {
        int sp = head + 4 + (int)strlen(name) + 1;
        v = base + sp; memcpy(buf + 12, &v, 4);
        strcpy((char *)buf + sp, proto);
    }
    return need;
}
static int ws_service(const char *name, int port_host, const char *proto, char *oname, int *oport, char *oproto)
{
    struct servent *se = name ? getservbyname(name, proto) : getservbyport(htons((vb_u16)port_host), proto);
    if (se) {
        snprintf(oname, 64, "%s", se->s_name); *oport = ntohs((vb_u16)se->s_port); snprintf(oproto, 16, "%s", se->s_proto);
        return 1;
    }
    for (int i = 0; ws_svc0[i].name; i++)
        if ((name ? !strcasecmp(ws_svc0[i].name, name) : ws_svc0[i].port == port_host) &&
            (!proto || !strcasecmp(ws_svc0[i].proto, proto))) {
            snprintf(oname, 64, "%s", ws_svc0[i].name); *oport = ws_svc0[i].port; snprintf(oproto, 16, "%s", ws_svc0[i].proto);
            return 1;
        }
    return 0;
}
static int ws_protocol(const char *name, int num, char *oname, int *onum)
{
    struct protoent *pe = name ? getprotobyname(name) : getprotobynumber(num);
    if (pe) { snprintf(oname, 64, "%s", pe->p_name); *onum = pe->p_proto; return 1; }
    for (int i = 0; ws_proto0[i].name; i++)
        if (name ? !strcasecmp(ws_proto0[i].name, name) : ws_proto0[i].num == num) {
            snprintf(oname, 64, "%s", ws_proto0[i].name); *onum = ws_proto0[i].num; return 1;
        }
    return 0;
}
static unsigned char ws_sbuf[256], ws_pbuf[256];
static vb_i64 ws_servret(const char *name, int port, const char *proto)
{
    vb_i32 base = vb_varptr(ws_sbuf, (vb_i32)sizeof ws_sbuf);
    ws_servent_put(ws_sbuf, (int)sizeof ws_sbuf, base, name, htons((vb_u16)port), proto, 0);
    return base;
}
static vb_i64 ws2_getservbyname(args *x)
{
    WS_BEGIN(0);
    const char *n = a_str(x, 0), *p = a_str(x, 1);
    char on[64], op[16]; int port;
    if (!n) return ws_fail(10014, 0);
    if (!ws_service(n, 0, p, on, &port, op)) return ws_fail(11004, 0);
    return ws_servret(on, port, op);
}
static vb_i64 ws2_getservbyport(args *x)
{
    WS_BEGIN(0);
    const char *p = a_str(x, 1);
    char on[64], op[16]; int port;
    if (!ws_service(0, ntohs((vb_u16)a_int(x, 0)), p, on, &port, op)) return ws_fail(11004, 0);
    return ws_servret(on, port, op);
}
static vb_i64 ws_protoret(const char *name, int num)
{
    vb_i32 base = vb_varptr(ws_pbuf, (vb_i32)sizeof ws_pbuf);
    ws_servent_put(ws_pbuf, (int)sizeof ws_pbuf, base, name, num, 0, 1);
    return base;
}
static vb_i64 ws2_getprotobyname(args *x)
{
    WS_BEGIN(0);
    const char *n = a_str(x, 0);
    char on[64]; int num;
    if (!n) return ws_fail(10014, 0);
    if (!ws_protocol(n, 0, on, &num)) return ws_fail(11004, 0);
    return ws_protoret(on, num);
}
static vb_i64 ws2_getprotobynumber(args *x)
{
    WS_BEGIN(0);
    char on[64]; int num;
    if (!ws_protocol(0, (int)a_int(x, 0), on, &num)) return ws_fail(11004, 0);
    return ws_protoret(on, num);
}

/* getaddrinfo / freeaddrinfo: ADDRINFO of 32-bit Windows (flags, family, socktype, protocol, addrlen, canonname, addr,
   next), one per address; the blocks are used again after freeaddrinfo (their numbers stay in the address map) */
typedef struct ws_aiblk { struct ws_aiblk *next_free; vb_i32 fake; unsigned char d[32 + 28 + 256]; } ws_aiblk;
static ws_aiblk *ws_ai_free;
static ws_aiblk **ws_ai_all; static int ws_ai_n, ws_ai_cap;
static ws_aiblk *ws_ai_new(void)
{
    ws_aiblk *b = ws_ai_free;
    if (b) { ws_ai_free = b->next_free; memset(b->d, 0, sizeof b->d); return b; }
    b = (ws_aiblk *)calloc(1, sizeof *b);
    if (!b) return 0;
    if (ws_ai_n == ws_ai_cap) {
        int nc = ws_ai_cap ? ws_ai_cap * 2 : 16;
        ws_aiblk **n = (ws_aiblk **)realloc(ws_ai_all, sizeof(*n) * (size_t)nc);
        if (!n) { free(b); return 0; }
        ws_ai_all = n; ws_ai_cap = nc;
    }
    ws_ai_all[ws_ai_n++] = b;
    b->fake = vb_varptr(b->d, (vb_i32)sizeof b->d);
    return b;
}
static ws_aiblk *ws_ai_of(vb_i32 fake)
{
    for (int i = 0; i < ws_ai_n; i++) if (ws_ai_all[i]->fake == fake) return ws_ai_all[i];
    return 0;
}
static vb_i64 ws2_freeaddrinfo(args *x)
{
    vb_i32 f = (vb_i32)a_int(x, 0);
    emu_lasterr = 0;
    while (f) {
        ws_aiblk *b = ws_ai_of(f);
        if (!b) break;
        memcpy(&f, b->d + 28, 4);               /* ai_next */
        b->next_free = ws_ai_free; ws_ai_free = b;
    }
    return 0;
}
static vb_i64 ws2_getaddrinfo(args *x)
{
    emu_lasterr = 0;
    if (!ws_starts) return ws_fail(10093, 10093);
    const char *node = a_str(x, 0), *svc = a_str(x, 1);
    const vb_i32 *hw = (const vb_i32 *)a_ptr(x, 2, 32);
    vb_i32 *pres = (vb_i32 *)a_ptr(x, 3, 4);
    if (!pres) return ws_fail(10014, 10014);
    *pres = 0;
    struct addrinfo hints, *res = 0, *r;
    memset(&hints, 0, sizeof hints);
    int wsock = 0, wproto = 0;
    if (hw) {
        int f = hw[0];
        hints.ai_flags = (f & 7) | ((f & 8) ? AI_NUMERICSERV : 0) | ((f & 0x400) ? AI_ADDRCONFIG : 0) |
                         ((f & 0x800) ? AI_V4MAPPED : 0) | ((f & 0x100) ? AI_ALL : 0);
        int af = ws_af(hw[1]);
        if (af < 0) return ws_fail(10047, 10047);
        hints.ai_family = af; hints.ai_socktype = hw[2]; hints.ai_protocol = hw[3];
        wsock = hw[2]; wproto = hw[3];
    }
    if (!node && !svc) return ws_fail(11001, 11001);
    int e = getaddrinfo(node, svc, &hints, &res);
    if (e) {
        int c = ws_gai_code(e);
        if (c == 11001 && (!hw || !hw[1])) c = 11004;   /* (Windows 7, any family: WSANO_DATA) */
        return ws_fail(c, c);
    }
    vb_i32 first = 0; unsigned char *prev = 0;
    for (r = res; r; r = r->ai_next) {
        if (r->ai_family != AF_INET && r->ai_family != AF_INET6) continue;
        int dup = 0;                            /* Windows: one per address when no type was asked */
        if (!wsock)
            for (struct addrinfo *q = res; q != r; q = q->ai_next)
                if (q->ai_family == r->ai_family && q->ai_addrlen == r->ai_addrlen && !memcmp(q->ai_addr, r->ai_addr, r->ai_addrlen)) dup = 1;
        if (dup) continue;
        ws_aiblk *b = ws_ai_new();
        if (!b) break;
        struct sockaddr_storage ss; memset(&ss, 0, sizeof ss); memcpy(&ss, r->ai_addr, r->ai_addrlen);
        vb_i32 alen = 28;
        ws_sa_out(&ss, b->d + 32, &alen);
        vb_i32 v[8] = { (vb_i32)(r->ai_flags & 7), r->ai_family == AF_INET6 ? 23 : 2, wsock ? r->ai_socktype : 0,
                        wproto, alen, 0, b->fake + 32, 0 };
        if (r->ai_canonname && r == res) {
            snprintf((char *)b->d + 60, 256, "%s", r->ai_canonname);
            v[5] = b->fake + 60;
        }
        memcpy(b->d, v, 32);
        if (prev) memcpy(prev + 28, &b->fake, 4); else first = b->fake;
        prev = b->d;
    }
    freeaddrinfo(res);
    *pres = first;
    return 0;
}

/* ---------------------------------------------------------------- WSAAsyncSelect: FD_* as messages */
static void ws_post(vb_i32 hwnd, vb_i32 msg, vb_i64 wp, vb_i64 lp)
{
    static vb_apiext pm;
    if (!pm && vb_api_hook) pm = vb_api_hook("user32", "PostMessageA");
    if (!pm) return;
    vb_dllarg a[4];
    memset(a, 0, sizeof a);
    for (int i = 0; i < 4; i++) a[i].kind = VBD_INT;
    a[0].i = hwnd; a[1].i = msg; a[2].i = wp; a[3].i = lp;
    pm(4, a);
}
static int ws_poll1(wsk *k);
static vb_i64 ws2_WSAAsyncSelect(args *x)
{
    WS_BEGIN(-1);
    WS_SOCK(k, 0, -1);
    vb_i32 hwnd = (vb_i32)a_int(x, 1), msg = (vb_i32)a_int(x, 2), ev = (vb_i32)a_int(x, 3);
    if (ev && !hwnd) return ws_fail(10022, -1);
    ws_nonblock(k, 1);                          /* (Windows: non-blocking from now on) */
    k->hwnd = ev ? hwnd : 0; k->msg = msg; k->ev = ev;
    k->armed = ev; k->closed_ev = 0;
    if (k->connecting) k->armed &= ~FDW;        /* (FD_WRITE after FD_CONNECT) */
    if (ev) { ws_timer_on(); ws_poll1(k); }      /* (Windows: what is so now, at once - FD_WRITE of a UDP socket) */
    return 0;
}
/* the events of one socket that came: posted (0: the socket has none to wait for) */
static int ws_poll1(wsk *k)
{
    if (!k->ev || !k->hwnd) return 0;
    vb_i32 h = k->h, hw = k->hwnd, msg = k->msg;
    if (k->listening) {
        if ((k->armed & k->ev & FDA)) {
            struct pollfd p = { k->fd, POLLIN, 0 };
            if (poll(&p, 1, 0) > 0 && (p.revents & POLLIN)) { k->armed &= ~FDA; ws_post(hw, msg, h, FDA); }
        }
        return 1;
    }
    if (k->connecting) {
        if (!ws_progress(k)) return 1;
        if (k->ev & FDC) ws_post(hw, msg, h, FDC | (k->conn_err << 16));
        k->armed &= ~FDC;
        if (k->conn_err) return 1;
        k->armed |= FDW;
    } else if (k->type == SOCK_STREAM && !k->connected) return 1;
    if (k->type == SOCK_STREAM) {
        unsigned char c; int pending = 0, eof = 0, err = 0;
        ssize_t r = recv(k->fd, &c, 1, MSG_PEEK | MSG_DONTWAIT);
        if (r > 0) pending = 1;
        else if (r == 0) eof = 1;
        else if (errno != EAGAIN) { eof = 1; err = errno == ECONNRESET ? 10054 : ws_code(errno); }
        if (pending && (k->armed & k->ev & FDR) && !k->shut_rd) { k->armed &= ~FDR; ws_post(hw, msg, h, FDR); }
        if (!pending && eof && !k->closed_ev) {
            k->closed_ev = 1;
            if (k->ev & FDX) ws_post(hw, msg, h, FDX | (err << 16));
        }
    } else {
        struct pollfd p = { k->fd, POLLIN, 0 };
        if ((k->armed & k->ev & FDR) && k->bound && poll(&p, 1, 0) > 0 && (p.revents & POLLIN)) {
            k->armed &= ~FDR; ws_post(hw, msg, h, FDR);
        }
    }
    if ((k->armed & k->ev & FDW) && !k->closed_ev) {
        struct pollfd p = { k->fd, POLLOUT, 0 };
        if (poll(&p, 1, 0) > 0 && (p.revents & POLLOUT)) { k->armed &= ~FDW; ws_post(hw, msg, h, FDW); }
    }
    return 1;
}
/* one turn of the timer: the connects that ended first, then the others, the listening sockets last (VB6 oracle s2:
   the client's FD_CONNECT came before the server's FD_ACCEPT, so the data the client sent at once was there when the
   server's accepted socket got WSAAsyncSelect) */
void vb_ws_poll(void)
{
    int any = 0;
    for (int pass = 0; pass < 3; pass++)
        for (int i = 0; i < nwsl; i++) {
            wsk *k = wsl[i];
            if ((k->connecting ? 0 : k->listening ? 2 : 1) == pass) any |= ws_poll1(k);
        }
    if (!any && vb_ws_timer_hook) vb_ws_timer_hook(0);
}

/* WSAAsyncGetHostByName and the others: the answer at once in the program's buffer, then the message (wParam the
   handle, lParam its size or the error << 16); WSACancelAsyncRequest finds nothing left to cancel (10022) */
static vb_i32 ws_task = 0x5A10;
static vb_i64 ws_async_done(vb_i32 hwnd, vb_i32 msg, int err, int need, int cap)
{
    vb_i32 t = ws_task; ws_task = ws_task >= 0x7FFF0000 ? 0x5A10 : ws_task + 1;
    vb_i64 lp = err ? (vb_i64)((vb_u32)err << 16) : need > cap ? (vb_i64)((vb_u32)10055 << 16 | (vb_u32)need) : need;
    ws_post(hwnd, msg, t, lp);
    return t;
}
static vb_i32 ws_bufbase(args *x, int i, void *p, vb_i32 n)
{
    vb_dllarg *a = &x->a[i];
    if (a->kind == VBD_INT) return (vb_i32)a->i;   /* (a VarPtr number) */
    return vb_varptr(p, n);
}
static vb_i64 ws2_WSAAsyncGetHostByName(args *x)
{
    WS_BEGIN(0);
    vb_i32 n = (vb_i32)a_int(x, 4);
    unsigned char *buf = (unsigned char *)a_ptr(x, 3, n > 0 ? n : 1);
    if (!buf || n <= 0) return ws_fail(10014, 0);
    ws_host h;
    int e = ws_lookup(a_str(x, 2), &h), need = 0;
    if (!e) need = ws_hostent_put(buf, n, ws_bufbase(x, 3, buf, n), &h);
    return ws_async_done((vb_i32)a_int(x, 0), (vb_i32)a_int(x, 1), e, need, n);
}
static vb_i64 ws2_WSAAsyncGetHostByAddr(args *x)
{
    WS_BEGIN(0);
    vb_i32 n = (vb_i32)a_int(x, 6);
    unsigned char *buf = (unsigned char *)a_ptr(x, 5, n > 0 ? n : 1);
    const unsigned char *a = (const unsigned char *)a_ptr(x, 2, 4);
    if (!buf || !a || n <= 0) return ws_fail(10014, 0);
    if (a_int(x, 4) != 2) return ws_fail(10047, 0);
    ws_host h;
    int e = ws_reverse(a, &h), need = 0;
    if (!e) need = ws_hostent_put(buf, n, ws_bufbase(x, 5, buf, n), &h);
    return ws_async_done((vb_i32)a_int(x, 0), (vb_i32)a_int(x, 1), e, need, n);
}
static vb_i64 ws_async_serv(args *x, int byport)
{
    WS_BEGIN(0);
    vb_i32 n = (vb_i32)a_int(x, 5);
    unsigned char *buf = (unsigned char *)a_ptr(x, 4, n > 0 ? n : 1);
    if (!buf || n <= 0) return ws_fail(10014, 0);
    char on[64], op[16]; int port, e = 0, need = 0;
    if (byport ? !ws_service(0, ntohs((vb_u16)a_int(x, 2)), a_str(x, 3), on, &port, op)
               : !ws_service(a_str(x, 2), 0, a_str(x, 3), on, &port, op)) e = 11004;
    else need = ws_servent_put(buf, n, ws_bufbase(x, 4, buf, n), on, htons((vb_u16)port), op, 0);
    return ws_async_done((vb_i32)a_int(x, 0), (vb_i32)a_int(x, 1), e, need, n);
}
static vb_i64 ws2_WSAAsyncGetServByName(args *x) { return ws_async_serv(x, 0); }
static vb_i64 ws2_WSAAsyncGetServByPort(args *x) { return ws_async_serv(x, 1); }
static vb_i64 ws_async_proto(args *x, int bynum)
{
    WS_BEGIN(0);
    vb_i32 n = (vb_i32)a_int(x, 4);
    unsigned char *buf = (unsigned char *)a_ptr(x, 3, n > 0 ? n : 1);
    if (!buf || n <= 0) return ws_fail(10014, 0);
    char on[64]; int num, e = 0, need = 0;
    if (bynum ? !ws_protocol(0, (int)a_int(x, 2), on, &num) : !ws_protocol(a_str(x, 2), 0, on, &num)) e = 11004;
    else need = ws_servent_put(buf, n, ws_bufbase(x, 3, buf, n), on, num, 0, 1);
    return ws_async_done((vb_i32)a_int(x, 0), (vb_i32)a_int(x, 1), e, need, n);
}
static vb_i64 ws2_WSAAsyncGetProtoByName(args *x) { return ws_async_proto(x, 0); }
static vb_i64 ws2_WSAAsyncGetProtoByNumber(args *x) { return ws_async_proto(x, 1); }
static vb_i64 ws2_WSACancelAsyncRequest(args *x) { (void)x; WS_BEGIN(-1); return ws_fail(10022, -1); }

#define WS_API(name, fn) { "ws2_32", name, fn }, { "wsock32", name, fn }
#define WS_APIS \
    WS_API("WSAStartup", ws2_WSAStartup), WS_API("WSACleanup", ws2_WSACleanup), \
    WS_API("WSAGetLastError", ws2_WSAGetLastError), WS_API("WSASetLastError", ws2_WSASetLastError), \
    WS_API("WSAIsBlocking", ws2_WSAIsBlocking), WS_API("WSACancelBlockingCall", ws2_eopnotsupp), \
    WS_API("WSASetBlockingHook", ws2_eopnotsupp0), WS_API("WSAUnhookBlockingHook", ws2_eopnotsupp), \
    WS_API("socket", ws2_socket), WS_API("WSASocketA", ws2_WSASocket), WS_API("WSASocketW", ws2_WSASocket), \
    WS_API("closesocket", ws2_closesocket), WS_API("bind", ws2_bind), WS_API("listen", ws2_listen), \
    WS_API("accept", ws2_accept), WS_API("connect", ws2_connect), WS_API("send", ws2_send), WS_API("recv", ws2_recv), \
    WS_API("sendto", ws2_sendto), WS_API("recvfrom", ws2_recvfrom), WS_API("WSARecvEx", ws2_WSARecvEx), \
    WS_API("shutdown", ws2_shutdown), WS_API("getsockname", ws2_getsockname), WS_API("getpeername", ws2_getpeername), \
    WS_API("ioctlsocket", ws2_ioctlsocket), WS_API("select", ws2_select), WS_API("__WSAFDIsSet", ws2_FDIsSet), \
    { "ws2_32", "setsockopt", ws2_setsockopt }, { "ws2_32", "getsockopt", ws2_getsockopt }, \
    { "wsock32", "setsockopt", ws1_setsockopt }, { "wsock32", "getsockopt", ws1_getsockopt }, \
    WS_API("inet_addr", ws2_inet_addr), WS_API("inet_ntoa", ws2_inet_ntoa), \
    { "ws2_32", "inet_pton", ws2_inet_pton }, { "ws2_32", "inet_ntop", ws2_inet_ntop }, \
    { "ws2_32", "InetPtonA", ws2_inet_pton }, { "ws2_32", "InetNtopA", ws2_inet_ntop }, \
    { "ws2_32", "WSAAddressToStringA", ws2_WSAAddressToStringA }, { "ws2_32", "WSAStringToAddressA", ws2_WSAStringToAddressA }, \
    WS_API("gethostbyname", ws2_gethostbyname), WS_API("gethostbyaddr", ws2_gethostbyaddr), \
    WS_API("gethostname", ws2_gethostname), WS_API("getservbyname", ws2_getservbyname), \
    WS_API("getservbyport", ws2_getservbyport), WS_API("getprotobyname", ws2_getprotobyname), \
    WS_API("getprotobynumber", ws2_getprotobynumber), \
    { "ws2_32", "getaddrinfo", ws2_getaddrinfo }, { "ws2_32", "freeaddrinfo", ws2_freeaddrinfo }, \
    WS_API("WSAAsyncSelect", ws2_WSAAsyncSelect), WS_API("WSAAsyncGetHostByName", ws2_WSAAsyncGetHostByName), \
    WS_API("WSAAsyncGetHostByAddr", ws2_WSAAsyncGetHostByAddr), WS_API("WSAAsyncGetServByName", ws2_WSAAsyncGetServByName), \
    WS_API("WSAAsyncGetServByPort", ws2_WSAAsyncGetServByPort), WS_API("WSAAsyncGetProtoByName", ws2_WSAAsyncGetProtoByName), \
    WS_API("WSAAsyncGetProtoByNumber", ws2_WSAAsyncGetProtoByNumber), WS_API("WSACancelAsyncRequest", ws2_WSACancelAsyncRequest), \
    { "ws2_32", "WSALookupServiceBeginA", ws2_noservice }, { "ws2_32", "WSALookupServiceNextA", ws2_noservice }, \
    { "ws2_32", "WSALookupServiceEnd", ws2_noservice }, { "ws2_32", "WSALookupServiceBeginW", ws2_noservice }, \
    { "ws2_32", "WSALookupServiceNextW", ws2_noservice },
#endif
