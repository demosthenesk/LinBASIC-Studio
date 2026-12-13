/* rdsnet.c - the sockets of RDS (rds.inc, Phase 41): a TCP connection of a client, a listening socket of the
 * server; apart from ado.c, whose headers do not go with those of Winsock.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#define BAD INVALID_SOCKET
#define SHUT SD_SEND
typedef SOCKET sk;
static void sk_close(sk s) { closesocket(s); }
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <unistd.h>
#define BAD (-1)
#define SHUT SHUT_WR
typedef int sk;
static void sk_close(sk s) { close(s); }
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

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

intptr_t rdsnet_connect(const char *host, const char *port)
{
    if (net_init()) return -1;
    struct addrinfo hints, *ai = 0;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &ai) || !ai) return -1;
    sk s = BAD;
    for (struct addrinfo *a = ai; a; a = a->ai_next) {
        s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (s == BAD) continue;
        if (connect(s, a->ai_addr, (int)a->ai_addrlen) == 0) break;
        sk_close(s); s = BAD;
    }
    freeaddrinfo(ai);
    return s == BAD ? -1 : (intptr_t)s;
}
int rdsnet_send(intptr_t s, const void *p, int n) { return (int)send((sk)s, (const char *)p, n, MSG_NOSIGNAL); }
/* bytes read; 0 the end; -1 an error; -2 nothing within the time */
int rdsnet_recv(intptr_t s, void *p, int n, int timeout_ms)
{
    if (!wait_in((sk)s, timeout_ms)) return -2;
    int k = (int)recv((sk)s, (char *)p, n, 0);
    return k < 0 ? -1 : k;
}
void rdsnet_close(intptr_t s) { shutdown((sk)s, SHUT); sk_close((sk)s); }
intptr_t rdsnet_listen(const char *addr, int port)
{
    if (net_init()) return -1;
    sk ls = socket(AF_INET, SOCK_STREAM, 0);
    if (ls == BAD) return -1;
    int one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    struct sockaddr_in sa; memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET; sa.sin_port = htons((unsigned short)port);
    sa.sin_addr.s_addr = addr && *addr ? inet_addr(addr) : htonl(INADDR_ANY);
    if (bind(ls, (struct sockaddr *)&sa, sizeof sa) || listen(ls, 16)) { sk_close(ls); return -1; }
    return (intptr_t)ls;
}
intptr_t rdsnet_accept(intptr_t ls, int timeout_ms)
{
    if (!wait_in((sk)ls, timeout_ms)) return -1;
    sk s = accept((sk)ls, 0, 0);
    return s == BAD ? -1 : (intptr_t)s;
}
