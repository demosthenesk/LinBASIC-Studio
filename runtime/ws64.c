/* ws64.c - Winsock (ws2_32 / wsock32) and iphlpapi for the Declares of VB6 programs on 64-bit Windows (Phase 50).
 *
 * A VB6 program reads what Winsock gives it in the layout of 32-bit Windows, with CopyMemory and Long pointers:
 * WSADATA (lpVendorInfo at the end, 400 bytes), HOSTENT / SERVENT / PROTOENT and ADDRINFO (pointers of 4 bytes),
 * FD_SET (a count and 64 handles of 4 bytes), the string of inet_ntoa, IP_ADAPTER_INFO (640 bytes). 64-bit Windows
 * has 8-byte pointers and handles in them, and its pointers above 4 GB do not fit in a Long. The procedures here call
 * the real ws2_32 / iphlpapi and give the program the 32-bit layout, its pointers numbers of the address map
 * (vb_varptr), as the emulation of Linux does (wsock.inc). The rest of Winsock (socket, connect, send, recv,
 * WSAAsyncSelect, setsockopt ...) has the same layout and is called as it is. WSAAsyncGetHostByName and the other
 * WSAAsyncGetXByY: the answer at once in the program's buffer (32-bit layout), then the message, as on Linux.
 * winui.c lbw_x64 calls lbw_ws64 for these libraries; the arguments are already the real addresses.
 *
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#if defined(_WIN32) && defined(_WIN64)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

extern int vb_varptr(const void *p, int size);                 /* (dll.c) */
extern void vb_ws64_post(int hwnd, int msg, long long wp, long long lp);   /* (dll.c: a window of Windows or of the program) */

static int name_is(const char *a, const char *b) { return !_stricmp(a, b); }
#define P(i) ((unsigned char *)(ULONG_PTR)q[i])
static void put32(unsigned char *d, int off, int v) { memcpy(d + off, &v, 4); }
static void put16(unsigned char *d, int off, int v) { unsigned short s = (unsigned short)v; memcpy(d + off, &s, 2); }

/* ---------------------------------------------------------------- HOSTENT / SERVENT / PROTOENT of 32-bit Windows */
/* the size of the list of strings (NULL-ended) */
static int strs_size(char **l, int *n)
{
    int k = 0, s = 0;
    for (; l && l[k] && k < 32; k++) s += (int)strlen(l[k]) + 1;
    *n = k;
    return s;
}
/* a HOSTENT of 32-bit Windows in buf (cap bytes), its pointers numbers from base (the number of buf[0]): the size it
   needs (more than cap: nothing written) */
static int hostent_put(unsigned char *buf, int cap, int base, const struct hostent *h)
{
    int na, nd = 0;
    int sa = strs_size(h->h_aliases, &na), len = h->h_length > 0 && h->h_length <= 16 ? h->h_length : 4;
    while (h->h_addr_list && h->h_addr_list[nd] && nd < 32) nd++;
    int off_alias = 16, off_addrl = off_alias + 4 * (na + 1), off_addr = off_addrl + 4 * (nd + 1);
    int off_str = off_addr + len * nd, need = off_str + (int)strlen(h->h_name ? h->h_name : "") + 1 + sa;
    if (need > cap || !buf) return need;
    memset(buf, 0, (size_t)need);
    int sp = off_str;
    put32(buf, 0, base + sp); strcpy((char *)buf + sp, h->h_name ? h->h_name : ""); sp += (int)strlen((char *)buf + sp) + 1;
    put32(buf, 4, base + off_alias);
    put16(buf, 8, h->h_addrtype); put16(buf, 10, len);
    put32(buf, 12, base + off_addrl);
    for (int i = 0; i < na; i++) {
        put32(buf, off_alias + 4 * i, base + sp);
        strcpy((char *)buf + sp, h->h_aliases[i]); sp += (int)strlen(h->h_aliases[i]) + 1;
    }
    for (int i = 0; i < nd; i++) {
        memcpy(buf + off_addr + len * i, h->h_addr_list[i], (size_t)len);
        put32(buf, off_addrl + 4 * i, base + off_addr + len * i);
    }
    return need;
}
/* SERVENT (name, aliases, port, proto: 16 bytes) / PROTOENT (name, aliases, number: 12) of 32-bit Windows */
static int servent_put(unsigned char *buf, int cap, int base, const char *name, char **aliases, int num, const char *proto, int is_proto)
{
    int na, sa = strs_size(aliases, &na), head = is_proto ? 12 : 16;
    int off_alias = head, off_str = off_alias + 4 * (na + 1);
    int need = off_str + (int)strlen(name ? name : "") + 1 + sa + (is_proto ? 0 : (int)strlen(proto ? proto : "") + 1);
    if (need > cap || !buf) return need;
    memset(buf, 0, (size_t)need);
    int sp = off_str;
    put32(buf, 0, base + sp); strcpy((char *)buf + sp, name ? name : ""); sp += (int)strlen((char *)buf + sp) + 1;
    put32(buf, 4, base + off_alias);
    put16(buf, 8, num);
    for (int i = 0; i < na; i++) {
        put32(buf, off_alias + 4 * i, base + sp);
        strcpy((char *)buf + sp, aliases[i]); sp += (int)strlen(aliases[i]) + 1;
    }
    if (!is_proto) { put32(buf, 12, base + sp); strcpy((char *)buf + sp, proto ? proto : ""); }
    return need;
}
static unsigned char h_buf[2048], s_buf[512], p_buf[512];   /* (one of each, as Windows' own per thread) */
static long long hostent_ret(const struct hostent *h)
{
    int base = vb_varptr(h_buf, (int)sizeof h_buf);
    if (hostent_put(h_buf, (int)sizeof h_buf, base, h) > (int)sizeof h_buf) { WSASetLastError(WSAENOBUFS); return 0; }
    return base;
}

/* ---------------------------------------------------------------- ADDRINFO of 32-bit Windows (flags, family, socktype,
   protocol, addrlen, canonname, addr, next: 32 bytes), one block per entry; the blocks are used again after freeaddrinfo */
typedef struct aiblk { struct aiblk *next_free; int fake, used; unsigned char d[32 + 28 + 256]; } aiblk;
static aiblk *ai_free;
static aiblk **ai_all; static int ai_n, ai_cap;
static aiblk *ai_new(void)
{
    aiblk *b = ai_free;
    if (b) { ai_free = b->next_free; memset(b->d, 0, sizeof b->d); b->used = 1; return b; }
    b = (aiblk *)calloc(1, sizeof *b);
    if (!b) return 0;
    if (ai_n == ai_cap) {
        int nc = ai_cap ? ai_cap * 2 : 16;
        aiblk **n = (aiblk **)realloc(ai_all, sizeof(*n) * (size_t)nc);
        if (!n) { free(b); return 0; }
        ai_all = n; ai_cap = nc;
    }
    ai_all[ai_n++] = b;
    b->fake = vb_varptr(b->d, (int)sizeof b->d);
    b->used = 1;
    return b;
}
static aiblk *ai_of(int fake)
{
    for (int i = 0; i < ai_n; i++) if (ai_all[i]->fake == fake && ai_all[i]->used) return ai_all[i];
    return 0;
}
static long long ws_getaddrinfo(int argc, long long *q)
{
    if (argc != 4 || !q[3]) return WSAEFAULT;
    int *pres = (int *)P(3);
    *pres = 0;
    struct addrinfo hints, *res = 0, *r;
    memset(&hints, 0, sizeof hints);
    const int *hw = (const int *)P(2);
    if (hw) { hints.ai_flags = hw[0]; hints.ai_family = hw[1]; hints.ai_socktype = hw[2]; hints.ai_protocol = hw[3]; }
    int e = getaddrinfo((const char *)P(0), (const char *)P(1), hw ? &hints : NULL, &res);
    if (e) return e;
    int first = 0; unsigned char *prev = 0;
    for (r = res; r; r = r->ai_next) {
        aiblk *b = ai_new();
        if (!b) break;
        int alen = (int)r->ai_addrlen > 28 ? 28 : (int)r->ai_addrlen;
        memcpy(b->d + 32, r->ai_addr, (size_t)alen);
        int v[8] = { r->ai_flags, r->ai_family, r->ai_socktype, r->ai_protocol, alen, 0, b->fake + 32, 0 };
        if (r->ai_canonname) { snprintf((char *)b->d + 60, 256, "%s", r->ai_canonname); v[5] = b->fake + 60; }
        memcpy(b->d, v, 32);
        if (prev) memcpy(prev + 28, &b->fake, 4); else first = b->fake;
        prev = b->d;
    }
    freeaddrinfo(res);
    *pres = first;
    return 0;
}
static void ws_freeaddrinfo(int f)
{
    while (f) {
        aiblk *b = ai_of(f);
        if (!b) break;
        memcpy(&f, b->d + 28, 4);               /* ai_next */
        b->used = 0; b->next_free = ai_free; ai_free = b;
    }
}

/* ---------------------------------------------------------------- FD_SET of 32-bit Windows: a count, 64 handles */
static void fds_in(const unsigned char *s, fd_set *f)
{
    unsigned n; memcpy(&n, s, 4);
    if (n > FD_SETSIZE) n = FD_SETSIZE;
    f->fd_count = n;
    for (unsigned i = 0; i < n; i++) { unsigned v; memcpy(&v, s + 4 + 4 * i, 4); f->fd_array[i] = (SOCKET)v; }
}
static void fds_out(const fd_set *f, unsigned char *s)
{
    unsigned n = f->fd_count;
    memcpy(s, &n, 4);
    for (unsigned i = 0; i < n; i++) { unsigned v = (unsigned)f->fd_array[i]; memcpy(s + 4 + 4 * i, &v, 4); }
}

/* ---------------------------------------------------------------- WSAAsyncGetXByY: at once, then the message */
static int async_task = 0x5A10;
static long long async_done(long long *q, int err, int need, int cap)
{
    int t = async_task; async_task = async_task >= 0x7FFF0000 ? 0x5A10 : async_task + 1;
    long long lp = err ? (long long)((unsigned)err << 16) : need > cap ? (long long)((unsigned)WSAENOBUFS << 16 | (unsigned)need) : need;
    vb_ws64_post((int)q[0], (int)q[1], t, lp);
    return t;
}

/* ---------------------------------------------------------------- IP_ADAPTER_INFO of 32-bit Windows (640 bytes;
   IP_ADDR_STRING 40: next, address, mask, context) */
static int ips_extra(const IP_ADDR_STRING *s) { int n = 0; for (s = s->Next; s; s = s->Next) n++; return n; }
static int ips_put(unsigned char *buf, int off, int *tail, int base, const IP_ADDR_STRING *s)
{
    memcpy(buf + off + 4, s->IpAddress.String, 16); memcpy(buf + off + 20, s->IpMask.String, 16);
    put32(buf, off + 36, (int)s->Context);
    int at = off;
    for (s = s->Next; s; s = s->Next) {
        put32(buf, at, base + *tail);
        at = *tail; *tail += 40;
        memset(buf + at, 0, 40);
        memcpy(buf + at + 4, s->IpAddress.String, 16); memcpy(buf + at + 20, s->IpMask.String, 16);
        put32(buf, at + 36, (int)s->Context);
    }
    return 0;
}
static long long ip_GetAdaptersInfo(int argc, long long *q)
{
    if (argc != 2 || !q[1]) return ERROR_INVALID_PARAMETER;
    ULONG *psize = (ULONG *)P(1), n64 = 0;
    /* (iphlpapi by LoadLibrary: the programs are not linked with it) */
    static DWORD (WINAPI *GetAdaptersInfo)(PIP_ADAPTER_INFO, PULONG);
    if (!GetAdaptersInfo) {
        HMODULE m = LoadLibraryA("iphlpapi.dll");
        GetAdaptersInfo = m ? (DWORD (WINAPI *)(PIP_ADAPTER_INFO, PULONG))(void *)GetProcAddress(m, "GetAdaptersInfo") : NULL;
        if (!GetAdaptersInfo) return ERROR_NOT_SUPPORTED;
    }
    DWORD r = GetAdaptersInfo(NULL, &n64);
    if (r != ERROR_BUFFER_OVERFLOW) return r;
    IP_ADAPTER_INFO *a = (IP_ADAPTER_INFO *)malloc(n64 + 16);
    if (!a) return ERROR_NOT_ENOUGH_MEMORY;
    r = GetAdaptersInfo(a, &n64);
    if (r) { free(a); return r; }
    int need = 0;
    for (IP_ADAPTER_INFO *i = a; i; i = i->Next)
        need += 640 + 40 * (ips_extra(&i->IpAddressList) + ips_extra(&i->GatewayList) + ips_extra(&i->DhcpServer) +
                            ips_extra(&i->PrimaryWinsServer) + ips_extra(&i->SecondaryWinsServer));
    unsigned char *buf = P(0);
    if (!buf || *psize < (ULONG)need) { *psize = (ULONG)need; free(a); return ERROR_BUFFER_OVERFLOW; }
    memset(buf, 0, (size_t)need);
    int base = vb_varptr(buf, need), off = 0, tail = 0;
    int nad = 0;
    for (IP_ADAPTER_INFO *i = a; i; i = i->Next) nad++;
    tail = 640 * nad;                           /* (the adapters first, then the further addresses of the lists) */
    for (IP_ADAPTER_INFO *i = a; i; i = i->Next, off += 640) {
        unsigned char *d = buf + off;
        put32(d, 0, i->Next ? base + off + 640 : 0);
        put32(d, 4, (int)i->ComboIndex);
        memcpy(d + 8, i->AdapterName, 260); memcpy(d + 268, i->Description, 132);
        put32(d, 400, (int)i->AddressLength); memcpy(d + 404, i->Address, 8);
        put32(d, 412, (int)i->Index); put32(d, 416, (int)i->Type); put32(d, 420, (int)i->DhcpEnabled);
        put32(d, 424, i->CurrentIpAddress ? base + off + 428 : 0);
        ips_put(buf, off + 428, &tail, base, &i->IpAddressList);
        ips_put(buf, off + 468, &tail, base, &i->GatewayList);
        ips_put(buf, off + 508, &tail, base, &i->DhcpServer);
        put32(d, 548, (int)i->HaveWins);
        ips_put(buf, off + 552, &tail, base, &i->PrimaryWinsServer);
        ips_put(buf, off + 592, &tail, base, &i->SecondaryWinsServer);
        put32(d, 632, (int)i->LeaseObtained); put32(d, 636, (int)i->LeaseExpires);
    }
    free(a);
    return 0;
}

/* lib: the library in lower case without .dll; q: the 64-bit arguments (real addresses); sz: the sizes of Types;
   1 with *ret: done here */
int lbw_ws64(const char *lib, const char *e, int argc, long long *q, const int *sz, long long *ret)
{
    (void)sz;
    if (!strcmp(lib, "iphlpapi")) {
        if (name_is(e, "GetAdaptersInfo")) { *ret = ip_GetAdaptersInfo(argc, q); SetLastError((DWORD)*ret); return 1; }
        return 0;
    }
    if (strcmp(lib, "ws2_32") && strcmp(lib, "wsock32")) return 0;
    if (name_is(e, "WSACleanup") && argc == 0) {
        *ret = WSACleanup();
        if (getenv("VBRT_TRACE")) { fprintf(stderr, "ws64: WSACleanup %lld\n", *ret); fflush(stderr); }
        return 1;
    }
    if (name_is(e, "WSAStartup") && argc == 2 && q[1]) {
        WSADATA w; memset(&w, 0, sizeof w);
        int r = WSAStartup((WORD)q[0], &w);
        unsigned char d[400]; memset(d, 0, sizeof d);
        put16(d, 0, w.wVersion); put16(d, 2, w.wHighVersion);
        memcpy(d + 4, w.szDescription, 257); memcpy(d + 261, w.szSystemStatus, 129);
        put16(d, 390, w.iMaxSockets); put16(d, 392, w.iMaxUdpDg);
        memcpy(P(1), d, 400);
        *ret = r;
        if (getenv("VBRT_TRACE")) { fprintf(stderr, "ws64: WSAStartup %d\n", r); fflush(stderr); }
        return 1;
    }
    if (name_is(e, "inet_ntoa") && argc == 1) {
        static char nbuf[20];
        struct in_addr a; a.S_un.S_addr = (ULONG)q[0];
        const char *s = inet_ntoa(a);
        if (!s) { *ret = 0; return 1; }
        snprintf(nbuf, sizeof nbuf, "%s", s);
        *ret = vb_varptr(nbuf, (int)sizeof nbuf);
        return 1;
    }
    if (name_is(e, "inet_ntop") && argc == 4) {
        const char *s = inet_ntop((int)q[0], (void *)P(1), (char *)P(2), (size_t)q[3]);
        DWORD le = GetLastError();
        *ret = s ? vb_varptr(P(2), (int)q[3]) : 0;
        SetLastError(le);
        return 1;
    }
    if ((name_is(e, "gethostbyname") && argc == 1) || (name_is(e, "gethostbyaddr") && argc == 3)) {
        struct hostent *h = argc == 1 ? gethostbyname((const char *)P(0)) : gethostbyaddr((const char *)P(0), (int)q[1], (int)q[2]);
        DWORD le = GetLastError();
        *ret = h ? hostent_ret(h) : 0;
        if (h && *ret) SetLastError(le);
        return 1;
    }
    if ((name_is(e, "getservbyname") || name_is(e, "getservbyport")) && argc == 2) {
        struct servent *s = e[9] == 'n' || e[9] == 'N' ? getservbyname((const char *)P(0), (const char *)P(1))
                                                       : getservbyport((int)q[0], (const char *)P(1));
        DWORD le = GetLastError();
        *ret = 0;
        if (s) {
            int base = vb_varptr(s_buf, (int)sizeof s_buf);
            if (servent_put(s_buf, (int)sizeof s_buf, base, s->s_name, s->s_aliases, (unsigned short)s->s_port, s->s_proto, 0) <= (int)sizeof s_buf)
                *ret = base;
        }
        SetLastError(le);
        return 1;
    }
    if ((name_is(e, "getprotobyname") || name_is(e, "getprotobynumber")) && argc == 1) {
        struct protoent *p = e[10] == 'n' && e[11] == 'a' ? getprotobyname((const char *)P(0)) : getprotobynumber((int)q[0]);
        DWORD le = GetLastError();
        *ret = 0;
        if (p) {
            int base = vb_varptr(p_buf, (int)sizeof p_buf);
            if (servent_put(p_buf, (int)sizeof p_buf, base, p->p_name, p->p_aliases, p->p_proto, 0, 1) <= (int)sizeof p_buf)
                *ret = base;
        }
        SetLastError(le);
        return 1;
    }
    if (name_is(e, "getaddrinfo") && argc == 4) { *ret = ws_getaddrinfo(argc, q); WSASetLastError((int)*ret); return 1; }
    if (name_is(e, "freeaddrinfo") && argc == 1) { ws_freeaddrinfo((int)q[0]); *ret = 0; return 1; }
    if (name_is(e, "select") && argc == 5) {
        fd_set f[3]; unsigned char *s[3] = { P(1), P(2), P(3) };
        for (int i = 0; i < 3; i++) if (s[i]) fds_in(s[i], &f[i]);
        int r = select(0, s[0] ? &f[0] : NULL, s[1] ? &f[1] : NULL, s[2] ? &f[2] : NULL, (const struct timeval *)P(4));
        DWORD le = GetLastError();
        if (r != SOCKET_ERROR) for (int i = 0; i < 3; i++) if (s[i]) fds_out(&f[i], s[i]);
        SetLastError(le);
        *ret = r;
        return 1;
    }
    if (name_is(e, "__WSAFDIsSet") && argc == 2) {
        const unsigned char *s = P(1);
        unsigned n = 0, v;
        *ret = 0;
        if (s) memcpy(&n, s, 4);
        for (unsigned i = 0; s && i < n && i < 64; i++) { memcpy(&v, s + 4 + 4 * i, 4); if (v == (unsigned)q[0]) { *ret = 1; break; } }
        return 1;
    }
    /* the asynchronous lookups: (hWnd, wMsg, what..., buf, buflen) */
    int ah = name_is(e, "WSAAsyncGetHostByName"), aa = name_is(e, "WSAAsyncGetHostByAddr");
    int asn = name_is(e, "WSAAsyncGetServByName"), asp = name_is(e, "WSAAsyncGetServByPort");
    int apn = name_is(e, "WSAAsyncGetProtoByName"), apu = name_is(e, "WSAAsyncGetProtoByNumber");
    if ((ah && argc == 5) || (aa && argc == 7) || ((asn || asp) && argc == 6) || ((apn || apu) && argc == 5)) {
        int ib = argc - 2, cap = (int)q[argc - 1];
        unsigned char *buf = P(ib);
        if (!buf || cap <= 0) { WSASetLastError(WSAEFAULT); *ret = 0; return 1; }
        int base = vb_varptr(buf, cap), err = 0, need = 0;
        if (ah || aa) {
            struct hostent *h = ah ? gethostbyname((const char *)P(2)) : gethostbyaddr((const char *)P(2), (int)q[3], (int)q[4]);
            if (!h) err = WSAGetLastError(); else need = hostent_put(buf, cap, base, h);
        } else if (asn || asp) {
            struct servent *s = asn ? getservbyname((const char *)P(2), (const char *)P(3)) : getservbyport((int)q[2], (const char *)P(3));
            if (!s) err = WSAGetLastError();
            else need = servent_put(buf, cap, base, s->s_name, s->s_aliases, (unsigned short)s->s_port, s->s_proto, 0);
        } else {
            struct protoent *p = apn ? getprotobyname((const char *)P(2)) : getprotobynumber((int)q[2]);
            if (!p) err = WSAGetLastError();
            else need = servent_put(buf, cap, base, p->p_name, p->p_aliases, p->p_proto, 0, 1);
        }
        if (err == 0 && need == 0) err = WSANO_DATA;
        *ret = async_done(q, err, need, cap);
        SetLastError(0);
        return 1;
    }
    if (name_is(e, "WSACancelAsyncRequest") && argc == 1) { WSASetLastError(WSAEINVAL); *ret = SOCKET_ERROR; return 1; }
    return 0;
}
#else
typedef int ws64_unused;                        /* (32-bit Windows and Linux: nothing here) */
#endif
