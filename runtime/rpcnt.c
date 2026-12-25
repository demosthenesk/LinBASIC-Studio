/* rpcnt.c - DCE/RPC (connection oriented, over TCP) with NTLMSSP: the transport of the Remote Automation and DCOM
 * clients of the Linux runtime (racli.c, dcomcli.c) and of the Automation Manager of Linux (lbautmgr.c); Phase 65
 * part 2. Everything here is our own code, written from the public descriptions: MD4 (RFC 1320), MD5 (RFC 1321),
 * HMAC (RFC 2104), RC4, NTLM v2 with extended session security, key exchange, signing and sealing (MS-NLMP), the
 * PDUs of connection-oriented DCE 1.1 RPC with the extensions of MS-RPCE, and the endpoint mapper's ept_map.
 * Windows builds compile nothing of it (there the system's RPC and DCOM are used).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#ifndef _WIN32
#include "rpcnt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <poll.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>

static int rn_trace = -1;
static void T(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void T(const char *fmt, ...)
{
    if (rn_trace < 0) { const char *e = getenv("LBVC_RA_TRACE"); rn_trace = e && *e && *e != '0'; }
    if (!rn_trace) return;
    va_list a; va_start(a, fmt);
    fprintf(stderr, "rpc: "); vfprintf(stderr, fmt, a); fputc('\n', stderr);
    va_end(a);
}

/* ================================================================ MD4 / MD5 */
typedef struct { uint32_t h[4]; uint64_t len; uint8_t blk[64]; size_t bn; int md4; } mdctx;
static uint32_t rol(uint32_t x, int s) { return (x << s) | (x >> (32 - s)); }
static void md4_block(uint32_t h[4], const uint8_t *b)
{
    uint32_t x[16], a = h[0], bb = h[1], c = h[2], d = h[3];
    for (int i = 0; i < 16; i++) x[i] = b[4 * i] | b[4 * i + 1] << 8 | (uint32_t)b[4 * i + 2] << 16 | (uint32_t)b[4 * i + 3] << 24;
#define F4(x, y, z) (((x) & (y)) | (~(x) & (z)))
#define G4(x, y, z) (((x) & (y)) | ((x) & (z)) | ((y) & (z)))
#define H4(x, y, z) ((x) ^ (y) ^ (z))
    static const int s1[4] = { 3, 7, 11, 19 }, s2[4] = { 3, 5, 9, 13 }, s3[4] = { 3, 9, 11, 15 };
    static const int o2[16] = { 0, 4, 8, 12, 1, 5, 9, 13, 2, 6, 10, 14, 3, 7, 11, 15 };
    static const int o3[16] = { 0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 };
    for (int i = 0; i < 16; i++) {
        uint32_t t = a + F4(bb, c, d) + x[i];
        t = rol(t, s1[i & 3]); a = d; d = c; c = bb; bb = t;
    }
    for (int i = 0; i < 16; i++) {
        uint32_t t = a + G4(bb, c, d) + x[o2[i]] + 0x5A827999u;
        t = rol(t, s2[i & 3]); a = d; d = c; c = bb; bb = t;
    }
    for (int i = 0; i < 16; i++) {
        uint32_t t = a + H4(bb, c, d) + x[o3[i]] + 0x6ED9EBA1u;
        t = rol(t, s3[i & 3]); a = d; d = c; c = bb; bb = t;
    }
    h[0] += a; h[1] += bb; h[2] += c; h[3] += d;
}
static void md5_block(uint32_t h[4], const uint8_t *b)
{
    static const uint32_t K[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
        0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
        0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
        0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
        0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
        0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
        0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391 };
    static const int S[64] = { 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
                               5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
                               4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
                               6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21 };
    uint32_t x[16], a = h[0], bb = h[1], c = h[2], d = h[3];
    for (int i = 0; i < 16; i++) x[i] = b[4 * i] | b[4 * i + 1] << 8 | (uint32_t)b[4 * i + 2] << 16 | (uint32_t)b[4 * i + 3] << 24;
    for (int i = 0; i < 64; i++) {
        uint32_t f; int g;
        if (i < 16) { f = (bb & c) | (~bb & d); g = i; }
        else if (i < 32) { f = (d & bb) | (~d & c); g = (5 * i + 1) & 15; }
        else if (i < 48) { f = bb ^ c ^ d; g = (3 * i + 5) & 15; }
        else { f = c ^ (bb | ~d); g = (7 * i) & 15; }
        uint32_t t = d; d = c; c = bb;
        bb = bb + rol(a + f + K[i] + x[g], S[i]);
        a = t;
    }
    h[0] += a; h[1] += bb; h[2] += c; h[3] += d;
}
static void md_init(mdctx *m, int md4)
{
    m->h[0] = 0x67452301; m->h[1] = 0xefcdab89; m->h[2] = 0x98badcfe; m->h[3] = 0x10325476;
    m->len = 0; m->bn = 0; m->md4 = md4;
}
static void md_update(mdctx *m, const void *d, size_t n)
{
    const uint8_t *p = (const uint8_t *)d;
    m->len += n;
    while (n) {
        size_t k = 64 - m->bn; if (k > n) k = n;
        memcpy(m->blk + m->bn, p, k); m->bn += k; p += k; n -= k;
        if (m->bn == 64) { (m->md4 ? md4_block : md5_block)(m->h, m->blk); m->bn = 0; }
    }
}
static void md_final(mdctx *m, uint8_t out[16])
{
    uint64_t bits = m->len * 8;
    uint8_t pad = 0x80, z = 0;
    md_update(m, &pad, 1);
    while (m->bn != 56) md_update(m, &z, 1);
    uint8_t l[8];
    for (int i = 0; i < 8; i++) l[i] = (uint8_t)(bits >> (8 * i));
    md_update(m, l, 8);
    for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) out[4 * i + k] = (uint8_t)(m->h[i] >> (8 * k));
}
void rn_md4(const void *d, size_t n, uint8_t out[16]) { mdctx m; md_init(&m, 1); md_update(&m, d, n); md_final(&m, out); }
void rn_md5(const void *d, size_t n, uint8_t out[16]) { mdctx m; md_init(&m, 0); md_update(&m, d, n); md_final(&m, out); }
void rn_hmac_md5_2(const uint8_t *key, size_t kl, const void *a, size_t an, const void *b, size_t bn, uint8_t out[16])
{
    uint8_t k[64], t[16];
    memset(k, 0, sizeof k);
    if (kl > 64) rn_md5(key, kl, k); else memcpy(k, key, kl);
    uint8_t ip[64], op[64];
    for (int i = 0; i < 64; i++) { ip[i] = k[i] ^ 0x36; op[i] = k[i] ^ 0x5c; }
    mdctx m;
    md_init(&m, 0); md_update(&m, ip, 64); if (an) md_update(&m, a, an); if (bn) md_update(&m, b, bn); md_final(&m, t);
    md_init(&m, 0); md_update(&m, op, 64); md_update(&m, t, 16); md_final(&m, out);
}
void rn_hmac_md5(const uint8_t *key, size_t kl, const void *d, size_t n, uint8_t out[16])
{
    rn_hmac_md5_2(key, kl, d, n, 0, 0, out);
}
void rn_rc4_init(rn_rc4s *r, const uint8_t *key, size_t kl)
{
    for (int i = 0; i < 256; i++) r->s[i] = (uint8_t)i;
    uint8_t j = 0;
    for (int i = 0; i < 256; i++) {
        j = (uint8_t)(j + r->s[i] + key[i % kl]);
        uint8_t t = r->s[i]; r->s[i] = r->s[j]; r->s[j] = t;
    }
    r->i = r->j = 0;
}
void rn_rc4(rn_rc4s *r, uint8_t *d, size_t n)
{
    for (size_t k = 0; k < n; k++) {
        r->i++; r->j = (uint8_t)(r->j + r->s[r->i]);
        uint8_t t = r->s[r->i]; r->s[r->i] = r->s[r->j]; r->s[r->j] = t;
        d[k] ^= r->s[(uint8_t)(r->s[r->i] + r->s[r->j])];
    }
}
void rn_random(void *p, size_t n)
{
    int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    size_t got = 0;
    if (fd >= 0) {
        while (got < n) { ssize_t k = read(fd, (char *)p + got, n - got); if (k <= 0) break; got += (size_t)k; }
        close(fd);
    }
    if (got < n) {                              /* (no /dev/urandom: the clock) */
        static uint32_t x; x ^= (uint32_t)time(0) ^ (uint32_t)getpid() << 16 ^ (uint32_t)clock();
        for (size_t k = got; k < n; k++) { x = x * 1103515245u + 12345u; ((uint8_t *)p)[k] = (uint8_t)(x >> 16); }
    }
}

/* ================================================================ buffers */
void rn_put(rn_buf *b, const void *d, size_t n)
{
    if (b->err) return;
    if (b->n + n > b->cap) {
        size_t c = b->cap ? b->cap * 2 : 256;
        while (c < b->n + n) c *= 2;
        uint8_t *np = (uint8_t *)realloc(b->p, c);
        if (!np) { b->err = 1; return; }
        b->p = np; b->cap = c;
    }
    if (d) memcpy(b->p + b->n, d, n); else memset(b->p + b->n, 0, n);
    b->n += n;
}
void rn_put8(rn_buf *b, unsigned v) { uint8_t x = (uint8_t)v; rn_put(b, &x, 1); }
void rn_put16(rn_buf *b, unsigned v) { uint8_t x[2] = { (uint8_t)v, (uint8_t)(v >> 8) }; rn_put(b, x, 2); }
void rn_put32(rn_buf *b, uint32_t v)
{
    uint8_t x[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) }; rn_put(b, x, 4);
}
void rn_put64(rn_buf *b, uint64_t v) { rn_put32(b, (uint32_t)v); rn_put32(b, (uint32_t)(v >> 32)); }
void rn_zero(rn_buf *b, size_t n) { rn_put(b, 0, n); }
void rn_align(rn_buf *b, size_t a) { while (b->n % a) rn_put8(b, 0); }
void rn_free(rn_buf *b) { free(b->p); b->p = 0; b->n = b->cap = 0; b->err = 0; }
unsigned rn_get8(rn_rd *r) { if (r->pos + 1 > r->n) { r->bad = 1; return 0; } return r->p[r->pos++]; }
unsigned rn_get16(rn_rd *r)
{
    if (r->pos + 2 > r->n) { r->bad = 1; r->pos = r->n; return 0; }
    unsigned v = r->p[r->pos] | r->p[r->pos + 1] << 8; r->pos += 2; return v;
}
uint32_t rn_get32(rn_rd *r)
{
    if (r->pos + 4 > r->n) { r->bad = 1; r->pos = r->n; return 0; }
    const uint8_t *p = r->p + r->pos; r->pos += 4;
    return p[0] | p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
uint64_t rn_get64(rn_rd *r) { uint64_t lo = rn_get32(r); return lo | (uint64_t)rn_get32(r) << 32; }
const uint8_t *rn_getp(rn_rd *r, size_t n)
{
    if (n > r->n - r->pos || r->pos > r->n) { r->bad = 1; r->pos = r->n; return 0; }
    const uint8_t *p = r->p + r->pos; r->pos += n; return p;
}
void rn_ralign(rn_rd *r, size_t a) { while (r->pos % a && r->pos < r->n) r->pos++; if (r->pos % a) r->bad = 1; }

/* ================================================================ text */
void rn_utf16(rn_buf *b, const char *s, int upper)
{
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        uint32_t c = *p++;
        if (c >= 0xC0 && (*p & 0xC0) == 0x80) {
            int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
            c &= 0x3F >> n;
            while (n-- && (*p & 0xC0) == 0x80) c = c << 6 | (*p++ & 0x3F);
        }
        if (upper) {
            if (c < 128) c = (uint32_t)toupper((int)c);
            else if (c >= 0xE0 && c <= 0xFE && c != 0xF7) c -= 0x20;              /* Latin-1 */
            else if (c >= 0x3B1 && c <= 0x3C9 && c != 0x3C2) c -= 0x20;           /* Greek */
            else if (c >= 0x3AC && c <= 0x3AF) c = c == 0x3AC ? 0x386 : c - 0x25; /* (accented) */
            else if (c >= 0x430 && c <= 0x44F) c -= 0x20;                         /* Cyrillic */
        }
        if (c >= 0x10000) { c -= 0x10000; rn_put16(b, 0xD800 | (c >> 10)); rn_put16(b, 0xDC00 | (c & 0x3FF)); }
        else rn_put16(b, c);
    }
}
char *rn_utf8(const uint8_t *p, size_t bytes)
{
    size_t n = bytes / 2;
    char *o = (char *)malloc(n * 3 + 1), *q = o;
    if (!o) return 0;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = p[2 * i] | p[2 * i + 1] << 8;
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n) {
            uint32_t d = p[2 * i + 2] | p[2 * i + 3] << 8;
            if (d >= 0xDC00 && d < 0xE000) { c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00); i++; }
        }
        if (c < 0x80) *q++ = (char)c;
        else if (c < 0x800) { *q++ = (char)(0xC0 | c >> 6); *q++ = (char)(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { *q++ = (char)(0xE0 | c >> 12); *q++ = (char)(0x80 | ((c >> 6) & 0x3F)); *q++ = (char)(0x80 | (c & 0x3F)); }
        else {
            size_t at = (size_t)(q - o);
            char *nq = (char *)realloc(o, n * 3 + 8 + at); if (!nq) break;   /* (rare) */
            q = nq + at; o = nq;
            *q++ = (char)(0xF0 | c >> 18); *q++ = (char)(0x80 | ((c >> 12) & 0x3F));
            *q++ = (char)(0x80 | ((c >> 6) & 0x3F)); *q++ = (char)(0x80 | (c & 0x3F));
        }
    }
    *q = 0;
    return o;
}
static int hexv(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
int rn_guid_parse(const char *s, uint8_t g[16])
{
    uint8_t raw[16]; int k = 0;
    if (*s == '{') s++;
    for (; *s && *s != '}' && k < 32; s++) {
        if (*s == '-') continue;
        int v = hexv((unsigned char)*s);
        if (v < 0) return 0;
        if (k & 1) raw[k / 2] |= (uint8_t)v; else raw[k / 2] = (uint8_t)(v << 4);
        k++;
    }
    if (k != 32) return 0;
    g[0] = raw[3]; g[1] = raw[2]; g[2] = raw[1]; g[3] = raw[0]; g[4] = raw[5]; g[5] = raw[4]; g[6] = raw[7]; g[7] = raw[6];
    memcpy(g + 8, raw + 8, 8);
    return 1;
}
void rn_guid_text(const uint8_t g[16], char out[39])
{
    snprintf(out, 39, "{%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X}", g[3], g[2], g[1], g[0],
             g[5], g[4], g[7], g[6], g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
}

/* ================================================================ credentials
 * The file (LBVC_RA_CREDENTIALS, else $XDG_CONFIG_HOME/linbasic-studio/ra-credentials): lines key=value - user=,
 * password=<the password>, domain= (user=DOMAIN\name too); lines before any [section] are for every server, a [server] section
 * (the name or address as the program gives it) overrides them for that server. It must be readable by its owner
 * only (chmod 600): otherwise it is not used. Nothing of it is ever written anywhere. */
static void cred_set(rn_cred *c, const char *k, const char *v)
{
    char *dst = !strcasecmp(k, "user") ? c->user : !strcasecmp(k, "password") ? c->password : !strcasecmp(k, "domain") ? c->domain : 0;
    if (!dst) return;
    snprintf(dst, 256, "%s", v);
    if (dst == c->user) {
        char *bs = strchr(c->user, '\\');
        if (bs) { *bs = 0; snprintf(c->domain, 256, "%s", c->user); memmove(c->user, bs + 1, strlen(bs + 1) + 1); }
    }
}
int rn_cred_load(rn_cred *c, const char *server)
{
    memset(c, 0, sizeof *c);
    char path[4096];
    const char *e = getenv("LBVC_RA_CREDENTIALS");
    if (e && *e) snprintf(path, sizeof path, "%s", e);
    else {
        const char *x = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
        if (x && *x) snprintf(path, sizeof path, "%s/linbasic-studio/ra-credentials", x);
        else snprintf(path, sizeof path, "%s/.config/linbasic-studio/ra-credentials", h ? h : ".");
    }
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) { T("no credentials file"); return 0; }
    struct stat st;
    if (fstat(fd, &st) || (st.st_mode & 077)) {
        static int warned;
        if (!warned++) fprintf(stderr, "linbasic: %s is readable by others (chmod 600): not used\n", path);
        close(fd); return 0;
    }
    char buf[8192]; ssize_t n = read(fd, buf, sizeof buf - 1);
    close(fd);
    if (n <= 0) return 0;
    buf[n] = 0;
    rn_cred sec; memset(&sec, 0, sizeof sec);
    int in_sec = 0, match = 0, any_sec = 0;
    for (char *line = strtok(buf, "\r\n"); line; line = strtok(0, "\r\n")) {
        while (*line == ' ' || *line == '\t') line++;
        if (!*line || *line == '#' || *line == ';') continue;
        if (*line == '[') {
            char *end = strchr(line, ']'); if (end) *end = 0;
            in_sec = 1; match = server && !strcasecmp(line + 1, server);
            if (match) any_sec = 1;
            continue;
        }
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *k = line, *v = eq + 1;
        size_t kl = strlen(k); while (kl && (k[kl - 1] == ' ' || k[kl - 1] == '\t')) k[--kl] = 0;
        if (!in_sec) cred_set(c, k, v);
        else if (match) cred_set(&sec, k, v);
    }
    if (any_sec) {
        if (sec.user[0]) { memcpy(c->user, sec.user, 256); memcpy(c->domain, sec.domain, 256); }
        if (sec.password[0]) memcpy(c->password, sec.password, 256);
        if (sec.domain[0]) memcpy(c->domain, sec.domain, 256);
    }
    memset(buf, 0, sizeof buf); rn_cred_clear(&sec);
    c->ok = c->user[0] != 0;
    return c->ok;
}
void rn_cred_clear(rn_cred *c) { volatile char *p = (volatile char *)c; for (size_t i = 0; i < sizeof *c; i++) p[i] = 0; }

/* ================================================================ NTLMSSP (MS-NLMP) */
#define NF_UNICODE 0x1u
#define NF_OEM 0x2u
#define NF_REQ_TARGET 0x4u
#define NF_SIGN 0x10u
#define NF_SEAL 0x20u
#define NF_NTLM 0x200u
#define NF_ALWAYS_SIGN 0x8000u
#define NF_TYPE_DOMAIN 0x10000u
#define NF_ESS 0x80000u
#define NF_TARGET_INFO 0x800000u
#define NF_VERSION 0x2000000u
#define NF_128 0x20000000u
#define NF_KEY_EXCH 0x40000000u
#define NF_56 0x80000000u
static const uint8_t SIG[8] = { 'N', 'T', 'L', 'M', 'S', 'S', 'P', 0 };
static const uint8_t VERS[8] = { 6, 1, 0xB1, 0x1D, 0, 0, 0, 15 };   /* 6.1 build 7601, NTLMSSP revision 15 */

void rn_ntlm_negotiate(rn_ntlm *n, rn_buf *o)
{
    memset(n, 0, sizeof *n);
    n->flags = NF_56 | NF_KEY_EXCH | NF_128 | NF_VERSION | NF_ESS | NF_ALWAYS_SIGN | NF_NTLM | NF_SEAL | NF_SIGN
             | NF_REQ_TARGET | NF_OEM | NF_UNICODE;
    rn_put(o, SIG, 8); rn_put32(o, 1); rn_put32(o, n->flags);
    rn_put16(o, 0); rn_put16(o, 0); rn_put32(o, 40);     /* domain */
    rn_put16(o, 0); rn_put16(o, 0); rn_put32(o, 40);     /* workstation */
    rn_put(o, VERS, 8);
}
static void field(rn_buf *o, size_t len, size_t off) { rn_put16(o, (unsigned)len); rn_put16(o, (unsigned)len); rn_put32(o, (uint32_t)off); }
static int getfield(const uint8_t *m, size_t mn, size_t at, const uint8_t **p, size_t *len)
{
    if (at + 8 > mn) return 0;
    size_t l = m[at] | m[at + 1] << 8, off = m[at + 4] | m[at + 5] << 8 | (size_t)m[at + 6] << 16 | (size_t)m[at + 7] << 24;
    if (off > mn || l > mn - off) return 0;
    *p = m + off; *len = l;
    return 1;
}
static void ntowfv2(const char *user, const char *domain, const char *password, uint8_t out[16])
{
    rn_buf pw = { 0 }, ud = { 0 };
    uint8_t h[16];
    rn_utf16(&pw, password, 0);
    rn_md4(pw.p ? pw.p : (const uint8_t *)"", pw.n, h);
    rn_utf16(&ud, user, 1); rn_utf16(&ud, domain, 0);
    rn_hmac_md5(h, 16, ud.p ? ud.p : (const uint8_t *)"", ud.n, out);
    if (pw.p) memset(pw.p, 0, pw.n);
    memset(h, 0, sizeof h);
    rn_free(&pw); rn_free(&ud);
}
static void derive_keys(rn_ntlm *n, int client)
{
    static const char cs[] = "session key to client-to-server signing key magic constant";
    static const char sc[] = "session key to server-to-client signing key magic constant";
    static const char ce[] = "session key to client-to-server sealing key magic constant";
    static const char se[] = "session key to server-to-client sealing key magic constant";
    uint8_t buf[16 + 64], k1[16], k2[16];
    size_t kl = (n->flags & NF_128) ? 16 : (n->flags & NF_56) ? 7 : 5;
    memcpy(buf, n->session, 16);
    memcpy(buf + 16, cs, sizeof cs); rn_md5(buf, 16 + sizeof cs, client ? n->sign_out : n->sign_in);
    memcpy(buf + 16, sc, sizeof sc); rn_md5(buf, 16 + sizeof sc, client ? n->sign_in : n->sign_out);
    memcpy(buf, n->session, kl);
    memcpy(buf + kl, ce, sizeof ce); rn_md5(buf, kl + sizeof ce, k1);
    memcpy(buf + kl, se, sizeof se); rn_md5(buf, kl + sizeof se, k2);
    rn_rc4_init(client ? &n->seal_out : &n->seal_in, k1, 16);
    rn_rc4_init(client ? &n->seal_in : &n->seal_out, k2, 16);
    n->seq_out = n->seq_in = 0;
    n->keys = 1;
}
static uint64_t filetime_now(void)
{
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    return ((uint64_t)ts.tv_sec + 11644473600ull) * 10000000ull + (uint64_t)ts.tv_nsec / 100;
}
int rn_ntlm_authenticate(rn_ntlm *n, const rn_cred *c, const uint8_t *m, size_t mn, rn_buf *o)
{
    if (mn < 32 || memcmp(m, SIG, 8) || m[8] != 2) return 0;
    uint32_t sflags = m[20] | m[21] << 8 | (uint32_t)m[22] << 16 | (uint32_t)m[23] << 24;
    memcpy(n->chal, m + 24, 8);
    const uint8_t *ti = 0; size_t tin = 0;
    if (mn >= 48) getfield(m, mn, 40, &ti, &tin);
    n->flags = (n->flags & sflags) | (sflags & NF_TARGET_INFO);
    if (!(n->flags & NF_UNICODE)) n->flags |= NF_UNICODE;
    uint64_t ts = 0;
    for (size_t p = 0; ti && p + 4 <= tin;) {               /* MsvAvTimestamp (7) */
        unsigned id = ti[p] | ti[p + 1] << 8, len = ti[p + 2] | ti[p + 3] << 8;
        if (id == 0 || p + 4 + len > tin) break;
        if (id == 7 && len == 8) for (int i = 7; i >= 0; i--) ts = ts << 8 | ti[p + 4 + i];
        p += 4 + len;
    }
    int has_ts = ts != 0;
    if (!ts) ts = filetime_now();
    uint8_t key[16], cc[8], proof[16], base[16];
    ntowfv2(c->user, c->domain, c->password, key);
    rn_random(cc, 8);
    rn_buf temp = { 0 };
    rn_put8(&temp, 1); rn_put8(&temp, 1); rn_zero(&temp, 6); rn_put64(&temp, ts); rn_put(&temp, cc, 8); rn_zero(&temp, 4);
    if (tin) rn_put(&temp, ti, tin); else { rn_put32(&temp, 0); }
    rn_zero(&temp, 4);
    rn_hmac_md5_2(key, 16, n->chal, 8, temp.p, temp.n, proof);
    rn_hmac_md5(key, 16, proof, 16, base);
    uint8_t lm[24];
    if (has_ts) memset(lm, 0, 24);
    else { rn_hmac_md5_2(key, 16, n->chal, 8, cc, 8, lm); memcpy(lm + 16, cc, 8); }
    uint8_t enc[16];
    if (n->flags & NF_KEY_EXCH) {
        rn_random(n->session, 16);
        memcpy(enc, n->session, 16);
        rn_rc4s r; rn_rc4_init(&r, base, 16); rn_rc4(&r, enc, 16);
    } else memcpy(n->session, base, 16);
    rn_buf dom = { 0 }, usr = { 0 }, ws = { 0 };
    rn_utf16(&dom, c->domain, 0); rn_utf16(&usr, c->user, 0);
    char host[256] = "LINUX"; gethostname(host, sizeof host - 1); host[sizeof host - 1] = 0;
    { char *dot = strchr(host, '.'); if (dot) *dot = 0; }
    rn_utf16(&ws, host, 1);
    size_t off = 72, ntn = 16 + temp.n, kx = (n->flags & NF_KEY_EXCH) ? 16 : 0;
    rn_put(o, SIG, 8); rn_put32(o, 3);
    field(o, 24, off);
    field(o, ntn, off + 24);
    field(o, dom.n, off + 24 + ntn);
    field(o, usr.n, off + 24 + ntn + dom.n);
    field(o, ws.n, off + 24 + ntn + dom.n + usr.n);
    field(o, kx, off + 24 + ntn + dom.n + usr.n + ws.n);
    rn_put32(o, n->flags);
    rn_put(o, VERS, 8);
    rn_put(o, lm, 24); rn_put(o, proof, 16); rn_put(o, temp.p, temp.n);
    rn_put(o, dom.p, dom.n); rn_put(o, usr.p, usr.n); rn_put(o, ws.p, ws.n);
    if (kx) rn_put(o, enc, 16);
    memset(key, 0, 16); memset(base, 0, 16);
    rn_free(&temp); rn_free(&dom); rn_free(&usr); rn_free(&ws);
    derive_keys(n, 1);
    return !o->err;
}

/* the server: CHALLENGE for a NEGOTIATE, then the check of AUTHENTICATE */
static void avpair(rn_buf *b, unsigned id, const char *s)
{
    rn_buf v = { 0 }; rn_utf16(&v, s, 0);
    rn_put16(b, id); rn_put16(b, (unsigned)v.n); rn_put(b, v.p, v.n);
    rn_free(&v);
}
void rn_ntlm_challenge(rn_ntlm *n, const uint8_t *neg, size_t nn, const char *computer, rn_buf *o)
{
    memset(n, 0, sizeof *n);
    uint32_t cf = nn >= 16 ? (neg[12] | neg[13] << 8 | (uint32_t)neg[14] << 16 | (uint32_t)neg[15] << 24) : NF_UNICODE;
    n->flags = (cf & (NF_56 | NF_KEY_EXCH | NF_128 | NF_ESS | NF_ALWAYS_SIGN | NF_SEAL | NF_SIGN | NF_UNICODE | NF_VERSION))
             | NF_NTLM | NF_TARGET_INFO | NF_REQ_TARGET | NF_TYPE_DOMAIN | NF_UNICODE;
    rn_random(n->chal, 8);
    char name[64]; snprintf(name, sizeof name, "%s", computer && *computer ? computer : "LINUX");
    for (char *p = name; *p; p++) *p = (char)toupper((unsigned char)*p);
    rn_buf tn = { 0 }, ti = { 0 };
    rn_utf16(&tn, name, 0);
    avpair(&ti, 2, name); avpair(&ti, 1, name); avpair(&ti, 4, name); avpair(&ti, 3, name);
    rn_put16(&ti, 7); rn_put16(&ti, 8); rn_put64(&ti, filetime_now());
    rn_put32(&ti, 0);
    rn_put(o, SIG, 8); rn_put32(o, 2);
    field(o, tn.n, 56);
    rn_put32(o, n->flags);
    rn_put(o, n->chal, 8); rn_zero(o, 8);
    field(o, ti.n, 56 + tn.n);
    rn_put(o, VERS, 8);
    rn_put(o, tn.p, tn.n); rn_put(o, ti.p, ti.n);
    rn_free(&tn); rn_free(&ti);
}
int rn_ntlm_accept(rn_ntlm *n, const uint8_t *m, size_t mn, rn_pwlookup look, void *ctx)
{
    const uint8_t *lm, *nt, *dom, *usr, *ws, *kx;
    size_t lmn, ntn, domn, usrn, wsn, kxn = 0;
    if (mn < 64 || memcmp(m, SIG, 8) || m[8] != 3) return 0;
    if (!getfield(m, mn, 12, &lm, &lmn) || !getfield(m, mn, 20, &nt, &ntn) || !getfield(m, mn, 28, &dom, &domn)
        || !getfield(m, mn, 36, &usr, &usrn) || !getfield(m, mn, 44, &ws, &wsn)) return 0;
    getfield(m, mn, 52, &kx, &kxn);
    uint32_t af = m[60] | m[61] << 8 | (uint32_t)m[62] << 16 | (uint32_t)m[63] << 24;
    char *u = rn_utf8(usr, usrn), *d = rn_utf8(dom, domn);
    if (!u || !d) { free(u); free(d); return 0; }
    snprintf(n->user, sizeof n->user, "%s", u); snprintf(n->domain, sizeof n->domain, "%s", d);
    const char *pw = ntn >= 48 ? look(u, d, ctx) : 0;
    int ok = 0;
    if (pw) {
        uint8_t key[16], proof[16], base[16];
        /* the user's domain as the client wrote it (NTOWFv2 uses it) */
        ntowfv2(u, d, pw, key);
        rn_hmac_md5_2(key, 16, n->chal, 8, nt + 16, ntn - 16, proof);
        ok = !memcmp(proof, nt, 16);
        if (ok) {
            rn_hmac_md5(key, 16, proof, 16, base);
            n->flags = af ? (n->flags & af) | (af & NF_KEY_EXCH) : n->flags;
            if ((n->flags & NF_KEY_EXCH) && kxn == 16) {
                memcpy(n->session, kx, 16);
                rn_rc4s r; rn_rc4_init(&r, base, 16); rn_rc4(&r, n->session, 16);
            } else memcpy(n->session, base, 16);
            derive_keys(n, 0);
        }
        memset(key, 0, 16); memset(base, 0, 16);
    }
    free(u); free(d);
    return ok;
}
static void mac(rn_ntlm *n, int out, const uint8_t *msg, size_t mn, uint8_t sig[16])
{
    uint32_t seq = out ? n->seq_out++ : n->seq_in++;
    uint8_t s4[4] = { (uint8_t)seq, (uint8_t)(seq >> 8), (uint8_t)(seq >> 16), (uint8_t)(seq >> 24) }, h[16];
    rn_hmac_md5_2(out ? n->sign_out : n->sign_in, 16, s4, 4, msg, mn, h);
    sig[0] = 1; sig[1] = sig[2] = sig[3] = 0;
    memcpy(sig + 4, h, 8);
    if (n->flags & NF_KEY_EXCH) rn_rc4(out ? &n->seal_out : &n->seal_in, sig + 4, 8);
    memcpy(sig + 12, s4, 4);
}
void rn_ntlm_wrap(rn_ntlm *n, int seal, uint8_t *data, size_t dn, const uint8_t *sp, size_t sn, uint8_t sig[16])
{
    /* the checksum of the plain message first, then the data sealed, then the checksum sealed (one RC4 stream) */
    uint32_t seq = n->seq_out++;
    uint8_t s4[4] = { (uint8_t)seq, (uint8_t)(seq >> 8), (uint8_t)(seq >> 16), (uint8_t)(seq >> 24) }, h[16];
    rn_hmac_md5_2(n->sign_out, 16, s4, 4, sp, sn, h);
    if (seal && dn) rn_rc4(&n->seal_out, data, dn);
    sig[0] = 1; sig[1] = sig[2] = sig[3] = 0;
    memcpy(sig + 4, h, 8);
    if (n->flags & NF_KEY_EXCH) rn_rc4(&n->seal_out, sig + 4, 8);
    memcpy(sig + 12, s4, 4);
}
int rn_ntlm_unwrap(rn_ntlm *n, int seal, uint8_t *data, size_t dn, const uint8_t *sp, size_t sn, const uint8_t sig[16])
{
    if (seal && dn) rn_rc4(&n->seal_in, data, dn);
    uint8_t want[16];
    mac(n, 0, sp, sn, want);
    return !memcmp(want, sig, 16);
}

/* ================================================================ DCE/RPC connection-oriented PDUs */
enum { P_REQUEST = 0, P_RESPONSE = 2, P_FAULT = 3, P_BIND = 11, P_BIND_ACK = 12, P_BIND_NAK = 13, P_ALTER = 14,
       P_ALTER_RESP = 15, P_AUTH3 = 16, P_SHUTDOWN = 17 };
#define PFC_FIRST 1
#define PFC_LAST 2
#define PFC_OBJECT 0x80
static const uint8_t NDR_UUID[16] = { 0x04, 0x5d, 0x88, 0x8a, 0xeb, 0x1c, 0xc9, 0x11, 0x9f, 0xe8, 0x08, 0x00, 0x2b, 0x10, 0x48, 0x60 };

static void hdr(rn_buf *b, unsigned ptype, unsigned flags, uint32_t call)
{
    rn_put8(b, 5); rn_put8(b, 0); rn_put8(b, ptype); rn_put8(b, flags);
    rn_put8(b, 0x10); rn_put8(b, 0); rn_put8(b, 0); rn_put8(b, 0);
    rn_put16(b, 0); rn_put16(b, 0); rn_put32(b, call);     /* (frag / auth length: fixed at the end) */
}
static void set_len(rn_buf *b, size_t authlen)
{
    if (b->err || b->n < 16) return;
    b->p[8] = (uint8_t)b->n; b->p[9] = (uint8_t)(b->n >> 8);
    b->p[10] = (uint8_t)authlen; b->p[11] = (uint8_t)(authlen >> 8);
}
static int send_all(int fd, const uint8_t *p, size_t n)
{
    while (n) {
        ssize_t k = send(fd, p, n, MSG_NOSIGNAL);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) return 0;
        p += k; n -= (size_t)k;
    }
    return 1;
}
static int recv_all(int fd, uint8_t *p, size_t n)
{
    while (n) {
        ssize_t k = recv(fd, p, n, 0);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) return 0;
        p += k; n -= (size_t)k;
    }
    return 1;
}
/* one PDU: malloc'd in *pdu */
static int recv_pdu(int fd, uint8_t **pdu, size_t *len)
{
    uint8_t h[16];
    *pdu = 0;
    if (!recv_all(fd, h, 16)) return 0;
    if (h[0] != 5 || !(h[4] & 0x10)) return 0;                 /* (little-endian data only) */
    size_t fl = h[8] | h[9] << 8;
    if (fl < 16) return 0;
    uint8_t *p = (uint8_t *)malloc(fl);
    if (!p) return 0;
    memcpy(p, h, 16);
    if (!recv_all(fd, p + 16, fl - 16)) { free(p); return 0; }
    *pdu = p; *len = fl;
    return 1;
}
static unsigned u16at(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t u32at(const uint8_t *p) { return p[0] | p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

int rn_resolve4(const char *host, uint8_t ip[4])
{
    struct addrinfo hints, *res = 0;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, 0, &hints, &res) || !res) return 0;
    memcpy(ip, &((struct sockaddr_in *)res->ai_addr)->sin_addr, 4);
    freeaddrinfo(res);
    return 1;
}
int rn_connect(rn_conn *c, const char *host, int port, uint32_t *hr)
{
    memset(c, 0, sizeof *c);
    c->fd = -1; c->call_id = 1; c->level = 1;
    snprintf(c->host, sizeof c->host, "%s", host);
    uint8_t ip[4];
    if (!rn_resolve4(host, ip)) { T("cannot resolve %s", host); *hr = RN_SERVER_UNAVAILABLE; return 0; }
    int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) { *hr = RN_SERVER_UNAVAILABLE; return 0; }
    struct sockaddr_in sa; memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET; sa.sin_port = htons((uint16_t)port); memcpy(&sa.sin_addr, ip, 4);
    int fl = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, fl | O_NONBLOCK);
    int r = connect(fd, (struct sockaddr *)&sa, sizeof sa);
    if (r < 0 && errno == EINPROGRESS) {
        struct pollfd pf = { fd, POLLOUT, 0 };
        int to = 20000; const char *e = getenv("LBVC_RA_CONNECT_TIMEOUT"); if (e && atoi(e) > 0) to = atoi(e) * 1000;
        if (poll(&pf, 1, to) == 1) {
            int err = 0; socklen_t el = sizeof err;
            getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &el);
            r = err ? -1 : 0;
        }
    }
    if (r < 0) { T("cannot connect to %s:%d", host, port); close(fd); *hr = RN_SERVER_UNAVAILABLE; return 0; }
    fcntl(fd, F_SETFL, fl);
    int one = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
    c->fd = fd;
    c->max_xmit = c->max_recv = 5840;
    T("connected to %s:%d", host, port);
    return 1;
}
void rn_close(rn_conn *c)
{
    if (c->fd >= 0) close(c->fd);
    c->fd = -1;
    memset(&c->ntlm, 0, sizeof c->ntlm);
}
static void sec_trailer(rn_buf *b, int level, unsigned pad, uint32_t ctx)
{
    rn_put8(b, 10); rn_put8(b, (unsigned)level); rn_put8(b, pad); rn_put8(b, 0); rn_put32(b, ctx);
}
static void bind_body(rn_buf *b, const rn_conn *c, int ctxid, const uint8_t iid[16], unsigned vmaj, unsigned vmin)
{
    rn_put16(b, c->max_xmit); rn_put16(b, c->max_recv); rn_put32(b, 0);
    rn_put8(b, 1); rn_put8(b, 0); rn_put16(b, 0);
    rn_put16(b, (unsigned)ctxid); rn_put8(b, 1); rn_put8(b, 0);
    rn_put(b, iid, 16); rn_put16(b, vmaj); rn_put16(b, vmin);
    rn_put(b, NDR_UUID, 16); rn_put32(b, 2);
}
/* the result of a bind_ack / alter_context_resp; the auth token in *tok */
static int bind_result(rn_conn *c, const uint8_t *p, size_t n, const uint8_t **tok, size_t *tokn, uint32_t *hr)
{
    *tok = 0; *tokn = 0;
    if (p[2] == P_BIND_NAK) { T("bind_nak reason %u", n >= 18 ? u16at(p + 16) : 0); *hr = RN_ACCESS_DENIED; return 0; }
    if ((p[2] != P_BIND_ACK && p[2] != P_ALTER_RESP) || n < 26) { *hr = RN_PROTOCOL_ERROR; return 0; }
    size_t alen = u16at(p + 10);
    rn_rd r = { p, n - (alen ? alen + 8 : 0), 16, 0 };
    unsigned mx = rn_get16(&r), mr = rn_get16(&r); rn_get32(&r);
    if (mr >= 1024 && mr < c->max_xmit) c->max_xmit = (uint16_t)mr;  /* (what the server receives) */
    if (mx >= 1024 && mx < c->max_recv) c->max_recv = (uint16_t)mx;
    unsigned sl = rn_get16(&r); rn_getp(&r, sl); rn_ralign(&r, 4);
    unsigned nres = rn_get8(&r); rn_get8(&r); rn_get16(&r);
    unsigned res = nres ? rn_get16(&r) : 1;
    if (r.bad || res != 0) { T("presentation context rejected (%u)", res); *hr = 0x800706B5u; return 0; }  /* RPC_S_UNKNOWN_IF */
    if (alen && alen + 8 <= n) { *tok = p + n - alen; *tokn = alen; }
    return 1;
}
int rn_bind(rn_conn *c, const uint8_t iid[16], unsigned vmaj, unsigned vmin, int level, const rn_cred *cred, uint32_t *hr)
{
    c->level = level < 1 ? 1 : level;
    rn_buf b = { 0 };
    hdr(&b, P_BIND, PFC_FIRST | PFC_LAST, c->call_id);
    bind_body(&b, c, 0, iid, vmaj, vmin);
    size_t alen = 0;
    c->auth_ctx = 79231;
    if (c->level >= 2) {
        if (!cred || !cred->ok) { rn_free(&b); *hr = RN_ACCESS_DENIED; return 0; }
        rn_buf t = { 0 };
        rn_ntlm_negotiate(&c->ntlm, &t);
        sec_trailer(&b, c->level, 0, c->auth_ctx);
        rn_put(&b, t.p, t.n); alen = t.n;
        rn_free(&t);
    }
    set_len(&b, alen);
    int ok = !b.err && send_all(c->fd, b.p, b.n);
    rn_free(&b);
    uint8_t *p = 0; size_t n = 0;
    if (!ok || !recv_pdu(c->fd, &p, &n)) { free(p); *hr = RN_SERVER_UNAVAILABLE; return 0; }
    const uint8_t *tok; size_t tokn;
    if (!bind_result(c, p, n, &tok, &tokn, hr)) { free(p); return 0; }
    c->nctx = 1; memcpy(c->ctx[0].iid, iid, 16); c->ctx[0].vmaj = (uint16_t)vmaj; c->ctx[0].vmin = (uint16_t)vmin;
    if (c->level >= 2) {
        rn_buf a = { 0 };
        if (!tok || !rn_ntlm_authenticate(&c->ntlm, cred, tok, tokn, &a)) { free(p); rn_free(&a); *hr = RN_ACCESS_DENIED; return 0; }
        free(p);
        rn_buf b3 = { 0 };
        hdr(&b3, P_AUTH3, PFC_FIRST | PFC_LAST, c->call_id);
        rn_put32(&b3, 0);
        sec_trailer(&b3, c->level, 0, c->auth_ctx);
        rn_put(&b3, a.p, a.n);
        set_len(&b3, a.n);
        ok = !b3.err && send_all(c->fd, b3.p, b3.n);
        rn_free(&a); rn_free(&b3);
        if (!ok) { *hr = RN_SERVER_UNAVAILABLE; return 0; }
        c->authed = 1;
    } else free(p);
    c->call_id++;
    T("bound (level %d)", c->level);
    return 1;
}
int rn_alter(rn_conn *c, const uint8_t iid[16], unsigned vmaj, unsigned vmin, int *ctxid, uint32_t *hr)
{
    for (int i = 0; i < c->nctx; i++)
        if (!memcmp(c->ctx[i].iid, iid, 16) && c->ctx[i].vmaj == vmaj) { *ctxid = i; return 1; }
    if (c->nctx >= RN_MAXCTX) { *hr = RN_PROTOCOL_ERROR; return 0; }
    rn_buf b = { 0 };
    hdr(&b, P_ALTER, PFC_FIRST | PFC_LAST, c->call_id);
    bind_body(&b, c, c->nctx, iid, vmaj, vmin);
    set_len(&b, 0);
    int ok = !b.err && send_all(c->fd, b.p, b.n);
    rn_free(&b);
    uint8_t *p = 0; size_t n = 0;
    if (!ok || !recv_pdu(c->fd, &p, &n)) { free(p); *hr = RN_SERVER_UNAVAILABLE; return 0; }
    const uint8_t *tok; size_t tokn;
    ok = bind_result(c, p, n, &tok, &tokn, hr);
    free(p);
    if (!ok) return 0;
    memcpy(c->ctx[c->nctx].iid, iid, 16); c->ctx[c->nctx].vmaj = (uint16_t)vmaj; c->ctx[c->nctx].vmin = (uint16_t)vmin;
    *ctxid = c->nctx++;
    c->call_id++;
    return 1;
}
static uint32_t fault_hr(uint32_t st)
{
    switch (st) {
    case 5: return RN_ACCESS_DENIED;
    case 0x1c010003u: return 0x800706B5u;       /* nca_s_unk_if */
    case 0x1c010002u: return 0x800706D1u;       /* nca_s_op_rng_error: RPC_S_PROCNUM_OUT_OF_RANGE */
    case 0x1c00001bu: return 0x800706F7u;       /* nca_s_fault_ndr */
    case 0x6f7: return 0x800706F7u;
    }
    if (st && st < 0x10000) return 0x80070000u | st;
    if ((st & 0x80000000u)) return st;          /* (an HRESULT) */
    return RN_CALL_FAILED;
}
/* the stub of a response fragment, verified / unsealed */
static int frag_stub(rn_conn *c, uint8_t *p, size_t n, const uint8_t **stub, size_t *sn)
{
    size_t alen = u16at(p + 10), hl = 24;
    if (n < hl) return 0;
    if (!alen) { *stub = p + hl; *sn = n - hl; return 1; }
    if (alen + 8 + hl > n) return 0;
    size_t tr = n - alen - 8;
    unsigned pad = p[tr + 2];
    if (tr < hl + pad) return 0;
    if (c->level >= 4 && c->ntlm.keys && alen >= 16) {
        if (!rn_ntlm_unwrap(&c->ntlm, c->level >= 6, p + hl, tr - hl, p, tr + 8, p + tr + 8)) { T("bad signature"); return 0; }
    }
    *stub = p + hl; *sn = tr - hl - pad;
    return 1;
}
int rn_call(rn_conn *c, int ctxid, unsigned opnum, const uint8_t *object, const uint8_t *in, size_t inn, rn_buf *out,
            uint32_t *hr)
{
    uint32_t call = c->call_id++;
    int sign = c->level >= 4 && c->ntlm.keys;
    size_t hl = 24 + (object ? 16 : 0);
    size_t room = c->max_xmit - hl - (sign ? 8 + 16 : 0);
    room &= sign ? ~(size_t)15 : ~(size_t)7;
    size_t off = 0;
    do {                                        /* the request, in fragments */
        size_t k = inn - off < room ? inn - off : room;
        unsigned fl = (off == 0 ? PFC_FIRST : 0) | (off + k >= inn ? PFC_LAST : 0) | (object ? PFC_OBJECT : 0);
        rn_buf b = { 0 };
        hdr(&b, P_REQUEST, fl, call);
        rn_put32(&b, (uint32_t)(inn - off)); rn_put16(&b, (unsigned)ctxid); rn_put16(&b, opnum);
        if (object) rn_put(&b, object, 16);
        rn_put(&b, in + off, k);
        size_t alen = 0;
        if (sign) {
            unsigned pad = (unsigned)((16 - k % 16) % 16);
            rn_zero(&b, pad);
            sec_trailer(&b, c->level, pad, c->auth_ctx);
            rn_zero(&b, 16); alen = 16;
            set_len(&b, alen);
            if (!b.err) {
                uint8_t sig[16];
                rn_ntlm_wrap(&c->ntlm, c->level >= 6, b.p + hl, k + pad, b.p, b.n - 16, sig);
                memcpy(b.p + b.n - 16, sig, 16);
            }
        } else set_len(&b, 0);
        int ok = !b.err && send_all(c->fd, b.p, b.n);
        rn_free(&b);
        if (!ok) { *hr = RN_SERVER_UNAVAILABLE; return 0; }
        off += k;
    } while (off < inn);
    for (;;) {                                  /* the response, its fragments */
        uint8_t *p = 0; size_t n = 0;
        if (!recv_pdu(c->fd, &p, &n)) { *hr = RN_CALL_FAILED; return 0; }
        if (u32at(p + 12) != call) { free(p); continue; }
        if (p[2] == P_FAULT) {
            uint32_t st = n >= 28 ? u32at(p + 24) : 0;
            T("fault %#x", st);
            free(p); *hr = fault_hr(st); return 0;
        }
        if (p[2] != P_RESPONSE) { free(p); *hr = RN_PROTOCOL_ERROR; return 0; }
        const uint8_t *st; size_t sn;
        if (!frag_stub(c, p, n, &st, &sn)) { free(p); *hr = RN_CALL_FAILED; return 0; }
        rn_put(out, st, sn);
        int last = p[3] & PFC_LAST;
        free(p);
        if (last) break;
    }
    *hr = 0;
    return !out->err;
}

/* ================================================================ the endpoint mapper (ept_map) */
static const uint8_t EPM_UUID[16] = { 0x08, 0x83, 0xaf, 0xe1, 0x1f, 0x5d, 0xc9, 0x11, 0x91, 0xa4, 0x08, 0x00, 0x2b, 0x14, 0xa0, 0xfa };
/* the endpoint mapper's port: 135 (LBVC_RPC_EPMAP_PORT another one: a server whose port 135 an administrator
   redirects to a port a user may listen on, lbautmgr --epmap-port; the tests) */
int rn_epmap_port(void)
{
    const char *e = getenv("LBVC_RPC_EPMAP_PORT");
    int p = e ? atoi(e) : 0;
    return p > 0 && p < 65536 ? p : 135;
}
int rn_epmap(const char *host, const uint8_t iid[16], unsigned vmaj, unsigned vmin, int *port, uint32_t *hr)
{
    rn_conn c;
    uint8_t ip[4];
    if (!rn_resolve4(host, ip)) { *hr = RN_SERVER_UNAVAILABLE; return 0; }
    if (!rn_connect(&c, host, rn_epmap_port(), hr)) return 0;
    if (!rn_bind(&c, EPM_UUID, 3, 0, 1, 0, hr)) { rn_close(&c); return 0; }
    rn_buf t = { 0 }, b = { 0 }, o = { 0 };
    rn_put16(&t, 5);                            /* the tower: 5 floors */
    rn_put16(&t, 19); rn_put8(&t, 0x0d); rn_put(&t, iid, 16); rn_put16(&t, vmaj); rn_put16(&t, 2); rn_put16(&t, vmin);
    rn_put16(&t, 19); rn_put8(&t, 0x0d); rn_put(&t, NDR_UUID, 16); rn_put16(&t, 2); rn_put16(&t, 2); rn_put16(&t, 0);
    rn_put16(&t, 1); rn_put8(&t, 0x0b); rn_put16(&t, 2); rn_put16(&t, 0);
    rn_put16(&t, 1); rn_put8(&t, 0x07); rn_put16(&t, 2); rn_put8(&t, 0); rn_put8(&t, 135);
    rn_put16(&t, 1); rn_put8(&t, 0x09); rn_put16(&t, 4); rn_put(&t, ip, 4);
    rn_put32(&b, 1); rn_zero(&b, 16);           /* object: a null UUID */
    rn_put32(&b, 2); rn_put32(&b, (uint32_t)t.n); rn_put32(&b, (uint32_t)t.n); rn_put(&b, t.p, t.n); rn_align(&b, 4);
    rn_zero(&b, 20);                            /* entry handle */
    rn_put32(&b, 4);                            /* max towers */
    int ok = rn_call(&c, 0, 3, 0, b.p, b.n, &o, hr);
    rn_close(&c);
    rn_free(&t); rn_free(&b);
    if (!ok) { rn_free(&o); return 0; }
    rn_rd r = { o.p, o.n, 0, 0 };
    rn_getp(&r, 20);
    uint32_t num = rn_get32(&r);
    rn_get32(&r); rn_get32(&r); rn_get32(&r);   /* max, offset, actual */
    for (uint32_t i = 0; i < num; i++) rn_get32(&r);   /* referents */
    *port = 0;
    for (uint32_t i = 0; i < num && !r.bad && !*port; i++) {
        uint32_t tl = rn_get32(&r); rn_get32(&r);
        const uint8_t *tw = rn_getp(&r, tl);
        rn_ralign(&r, 4);
        if (!tw) break;
        rn_rd q = { tw, tl, 0, 0 };
        unsigned floors = rn_get16(&q);
        for (unsigned f = 0; f < floors && !q.bad; f++) {
            unsigned ll = rn_get16(&q); const uint8_t *lhs = rn_getp(&q, ll);
            unsigned rl = rn_get16(&q); const uint8_t *rhs = rn_getp(&q, rl);
            if (lhs && rhs && ll == 1 && lhs[0] == 0x07 && rl == 2) *port = rhs[0] << 8 | rhs[1];
        }
    }
    r.pos = o.n >= 4 ? o.n - 4 : 0;
    uint32_t st = rn_get32(&r);
    rn_free(&o);
    if (!*port) { T("ept_map: not registered (%#x)", st); *hr = RN_NO_ENDPOINTS; return 0; }
    T("ept_map: port %d", *port);
    return 1;
}

/* ================================================================ the server side: one connection */
static int send_fault(rn_conn *c, uint32_t call, uint32_t status)
{
    rn_buf b = { 0 };
    hdr(&b, P_FAULT, PFC_FIRST | PFC_LAST, call);
    rn_put32(&b, 0); rn_put16(&b, 0); rn_put8(&b, 0); rn_put8(&b, 0); rn_put32(&b, status); rn_put32(&b, 0);
    set_len(&b, 0);
    int ok = !b.err && send_all(c->fd, b.p, b.n);
    rn_free(&b);
    return ok;
}
static int send_response(rn_conn *c, uint32_t call, int ctxid, const uint8_t *st, size_t sn)
{
    int sign = c->level >= 4 && c->ntlm.keys;
    size_t room = c->max_xmit - 24 - (sign ? 24 : 0);
    room &= sign ? ~(size_t)15 : ~(size_t)7;
    size_t off = 0;
    do {
        size_t k = sn - off < room ? sn - off : room;
        unsigned fl = (off == 0 ? PFC_FIRST : 0) | (off + k >= sn ? PFC_LAST : 0);
        rn_buf b = { 0 };
        hdr(&b, P_RESPONSE, fl, call);
        rn_put32(&b, (uint32_t)(sn - off)); rn_put16(&b, (unsigned)ctxid); rn_put8(&b, 0); rn_put8(&b, 0);
        rn_put(&b, st + off, k);
        if (sign) {
            unsigned pad = (unsigned)((16 - k % 16) % 16);
            rn_zero(&b, pad); sec_trailer(&b, c->level, pad, c->auth_ctx); rn_zero(&b, 16);
            set_len(&b, 16);
            if (!b.err) {
                uint8_t sig[16];
                rn_ntlm_wrap(&c->ntlm, c->level >= 6, b.p + 24, k + pad, b.p, b.n - 16, sig);
                memcpy(b.p + b.n - 16, sig, 16);
            }
        } else set_len(&b, 0);
        int ok = !b.err && send_all(c->fd, b.p, b.n);
        rn_free(&b);
        if (!ok) return 0;
        off += k;
    } while (off < sn);
    return 1;
}
static int srv_bind(rn_srv *s, rn_conn *c, const uint8_t *p, size_t n, int alter)
{
    size_t alen = u16at(p + 10);
    uint32_t call = u32at(p + 12);
    rn_rd r = { p, n - (alen ? alen + 8 : 0), 16, 0 };
    unsigned mx = rn_get16(&r), mr = rn_get16(&r); rn_get32(&r);
    if (!alter) { c->max_xmit = (uint16_t)(mr && mr < 5840 ? mr : 5840); c->max_recv = (uint16_t)(mx && mx < 5840 ? mx : 5840); }
    unsigned nctx = rn_get8(&r); rn_get8(&r); rn_get16(&r);
    rn_buf res = { 0 };
    int accepted = 0;
    for (unsigned i = 0; i < nctx && !r.bad; i++) {
        unsigned id = rn_get16(&r), ntr = rn_get8(&r); rn_get8(&r);
        const uint8_t *iid = rn_getp(&r, 16); unsigned vmaj = rn_get16(&r), vmin = rn_get16(&r);
        int ok_if = iid && (!s->iid || (!memcmp(iid, s->iid, 16) && vmaj == s->vmaj));
        int ndr = 0;
        for (unsigned t = 0; t < ntr && !r.bad; t++) {
            const uint8_t *ts = rn_getp(&r, 16); uint32_t tv = rn_get32(&r);
            if (ts && !memcmp(ts, NDR_UUID, 16) && tv == 2) ndr = 1;
        }
        if (ok_if && ndr && c->nctx < RN_MAXCTX) {
            memcpy(c->ctx[c->nctx].iid, iid, 16); c->ctx[c->nctx].vmaj = (uint16_t)vmaj; c->ctx[c->nctx].vmin = (uint16_t)vmin;
            c->ctx[c->nctx].id = (uint16_t)id;
            c->nctx++; accepted++;
            rn_put16(&res, 0); rn_put16(&res, 0); rn_put(&res, NDR_UUID, 16); rn_put32(&res, 2);
        } else {
            rn_put16(&res, 2); rn_put16(&res, ok_if ? 2 : 1); rn_zero(&res, 20);   /* provider rejection */
        }
    }
    rn_buf tok = { 0 };
    if (alen && alen + 8 <= n) {                /* NTLMSSP NEGOTIATE in the trailer */
        const uint8_t *tr = p + n - alen - 8;
        if (tr[0] == 10) {
            c->level = tr[1]; c->auth_ctx = u32at(tr + 4);
            rn_ntlm_challenge(&c->ntlm, p + n - alen, alen, s->computer, &tok);
        }
    }
    rn_buf b = { 0 };
    hdr(&b, alter ? P_ALTER_RESP : P_BIND_ACK, PFC_FIRST | PFC_LAST, call);
    rn_put16(&b, c->max_xmit); rn_put16(&b, c->max_recv); rn_put32(&b, 0x12345);
    if (alter) { rn_put16(&b, 0); }
    else {
        char port[16]; struct sockaddr_in sa; socklen_t sl = sizeof sa;
        snprintf(port, sizeof port, "0");
        if (!getsockname(c->fd, (struct sockaddr *)&sa, &sl)) snprintf(port, sizeof port, "%u", ntohs(sa.sin_port));
        rn_put16(&b, (unsigned)strlen(port) + 1); rn_put(&b, port, strlen(port) + 1);
    }
    rn_align(&b, 4);
    rn_put8(&b, nctx); rn_put8(&b, 0); rn_put16(&b, 0);
    rn_put(&b, res.p, res.n);
    if (tok.n) { sec_trailer(&b, c->level, 0, c->auth_ctx); rn_put(&b, tok.p, tok.n); }
    set_len(&b, tok.n);
    int ok = !b.err && send_all(c->fd, b.p, b.n);
    rn_free(&b); rn_free(&res); rn_free(&tok);
    (void)accepted;
    return ok;
}
struct rn_sconn {
    rn_conn c;
    int auth_failed;
    rn_buf req;
    uint8_t obj[16]; int has_obj; unsigned opnum; int ctxid;
};
rn_sconn *rn_sconn_new(int fd)
{
    rn_sconn *sc = (rn_sconn *)calloc(1, sizeof *sc);
    if (!sc) return 0;
    sc->c.fd = fd; sc->c.level = 1; sc->c.max_xmit = sc->c.max_recv = 5840;
    return sc;
}
rn_conn *rn_sconn_conn(rn_sconn *sc) { return &sc->c; }
/* one PDU of the client (blocking until it is whole): 0 when the connection is over */
int rn_sconn_step(rn_srv *s, rn_sconn *sc)
{
    rn_conn *c = &sc->c;
    uint8_t *p = 0; size_t n = 0;
    if (!recv_pdu(c->fd, &p, &n)) return 0;
    unsigned pt = p[2], fl = p[3];
    uint32_t call = u32at(p + 12);
    int keep = 1;
    if (pt == P_BIND || pt == P_ALTER) {
        if (!srv_bind(s, c, p, n, pt == P_ALTER)) keep = 0;
    } else if (pt == P_AUTH3) {
        size_t alen = u16at(p + 10);
        if (alen && alen + 8 <= n && rn_ntlm_accept(&c->ntlm, p + n - alen, alen, s->look, s->lookctx)) {
            c->authed = 1; T("authenticated %s\\%s", c->ntlm.domain, c->ntlm.user);
        } else { sc->auth_failed = 1; T("authentication failed"); }
    } else if (pt == P_REQUEST) {
        size_t hl = 24 + ((fl & PFC_OBJECT) ? 16 : 0);
        if (n < hl) { free(p); return 0; }
        if (fl & PFC_FIRST) {
            rn_free(&sc->req); sc->has_obj = (fl & PFC_OBJECT) != 0;
            if (sc->has_obj) memcpy(sc->obj, p + 24, 16);
            sc->opnum = u16at(p + 22); sc->ctxid = (int)u16at(p + 20);
        }
        size_t alen = u16at(p + 10);
        const uint8_t *st = p + hl; size_t sn = n - hl;
        int bad = 0;
        if (alen) {
            if (alen + 8 + hl > n) bad = 1;
            else {
                size_t tr = n - alen - 8; unsigned pad = p[tr + 2];
                if (c->level >= 4 && c->ntlm.keys && alen >= 16)
                    bad = !rn_ntlm_unwrap(&c->ntlm, c->level >= 6, p + hl, tr - hl, p, tr + 8, p + tr + 8);
                sn = tr - hl >= pad ? tr - hl - pad : 0;
            }
        } else if (c->level >= 4 && c->authed) bad = 1;     /* (a request without its verifier) */
        if (!bad) rn_put(&sc->req, st, sn);
        if (bad) { send_fault(c, call, 5); rn_free(&sc->req); }
        else if (fl & PFC_LAST) {
            uint32_t status;
            if (sc->auth_failed || (!c->authed && !s->allow_noauth)) status = 5;   /* (as Windows: access denied) */
            else {
                rn_buf out = { 0 };
                c->cur = 0;
                for (int k = 0; k < c->nctx; k++) if (c->ctx[k].id == sc->ctxid) { c->cur = k; break; }
                status = s->request(s, c, sc->opnum, sc->has_obj ? sc->obj : 0, sc->req.p, sc->req.n, &out);
                if (!status && !send_response(c, call, sc->ctxid, out.p, out.n)) keep = 0;
                rn_free(&out);
            }
            if (status && keep) send_fault(c, call, status);
            rn_free(&sc->req);
        }
    } else if (pt == P_SHUTDOWN) keep = 0;
    free(p);
    return keep;
}
void rn_sconn_free(rn_srv *s, rn_sconn *sc)
{
    rn_free(&sc->req);
    if (s->closed) s->closed(s, &sc->c);
    if (sc->c.fd >= 0) close(sc->c.fd);
    memset(&sc->c.ntlm, 0, sizeof sc->c.ntlm);
    free(sc);
}
void rn_serve(rn_srv *s, int fd)
{
    rn_sconn *sc = rn_sconn_new(fd);
    if (!sc) { close(fd); return; }
    while (rn_sconn_step(s, sc)) { }
    rn_sconn_free(s, sc);
}
#endif /* !_WIN32 */
