/* repzip.inc - the compression of the databases of the Internet Synchronizer's messages (Phase 53 part 3), included by
 * daorepinet.inc: blocks of at most 28672 bytes, each "u32 the size + 8, u32 the size of the block, u32 the size",
 * then "CK" and a raw deflate stream of the block (the MSZIP of cabinets; each block on its own). A decoder of deflate
 * (RFC 1951: stored, fixed and dynamic Huffman blocks) and an encoder (LZ77 + the fixed Huffman codes), written here.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

/* ---------------------------------------------------------------- inflate */
typedef struct zin {
    const unsigned char *in; size_t n, pos;
    uint32_t bb; int bc;
    unsigned char *out; size_t on, ocap;
} zin;
typedef struct zhuff { short count[16], sym[320]; } zhuff;

static int zi_bits(zin *s, int need, int *v)
{
    uint32_t b = s->bb;
    while (s->bc < need) {
        if (s->pos >= s->n) return -1;
        b |= (uint32_t)s->in[s->pos++] << s->bc;
        s->bc += 8;
    }
    *v = (int)(b & ((1u << need) - 1));
    s->bb = b >> need;
    s->bc -= need;
    return 0;
}
static int zi_build(zhuff *h, const short *len, int n)
{
    short offs[16];
    memset(h->count, 0, sizeof h->count);
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    if (h->count[0] == n) return 0;
    int left = 1;
    for (int l = 1; l < 16; l++) { left <<= 1; left -= h->count[l]; if (left < 0) return -1; }
    offs[1] = 0;
    for (int l = 1; l < 15; l++) offs[l + 1] = (short)(offs[l] + h->count[l]);
    for (int i = 0; i < n; i++) if (len[i]) h->sym[offs[len[i]]++] = (short)i;
    return left;
}
static int zi_decode(zin *s, const zhuff *h)
{
    int code = 0, first = 0, index = 0;
    for (int l = 1; l < 16; l++) {
        int b;
        if (zi_bits(s, 1, &b)) return -1;
        code |= b;
        int c = h->count[l];
        if (code - c < first) return h->sym[index + (code - first)];
        index += c; first += c; first <<= 1; code <<= 1;
    }
    return -1;
}
static int zi_put(zin *s, unsigned char c)
{
    if (s->on >= s->ocap) return -1;
    s->out[s->on++] = c;
    return 0;
}
static const short zl_base[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
static const short zl_extra[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
static const short zd_base[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073,
                                   4097, 6145, 8193, 12289, 16385, 24577 };
static const short zd_extra[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
static int zi_codes(zin *s, const zhuff *lh, const zhuff *dh)
{
    for (;;) {
        int sym = zi_decode(s, lh);
        if (sym < 0) return -1;
        if (sym < 256) { if (zi_put(s, (unsigned char)sym)) return -1; continue; }
        if (sym == 256) return 0;
        sym -= 257;
        if (sym >= 29) return -1;
        int e, len, dist;
        if (zi_bits(s, zl_extra[sym], &e)) return -1;
        len = zl_base[sym] + e;
        int ds = zi_decode(s, dh);
        if (ds < 0 || ds >= 30) return -1;
        if (zi_bits(s, zd_extra[ds], &e)) return -1;
        dist = zd_base[ds] + e;
        if ((size_t)dist > s->on) return -1;
        for (int i = 0; i < len; i++) if (zi_put(s, s->out[s->on - (size_t)dist])) return -1;
    }
}
/* a raw deflate stream into out (cap bytes): the bytes made, -1 an error */
static long rz_inflate(const unsigned char *in, size_t n, unsigned char *out, size_t cap)
{
    zin s;
    memset(&s, 0, sizeof s);
    s.in = in; s.n = n; s.out = out; s.ocap = cap;
    int last;
    do {
        int type;
        if (zi_bits(&s, 1, &last) || zi_bits(&s, 2, &type)) return -1;
        if (type == 0) {                        /* stored */
            s.bb = 0; s.bc = 0;
            if (s.pos + 4 > s.n) return -1;
            unsigned len = s.in[s.pos] | (unsigned)s.in[s.pos + 1] << 8;
            s.pos += 4;
            if (s.pos + len > s.n || s.on + len > s.ocap) return -1;
            memcpy(s.out + s.on, s.in + s.pos, len);
            s.on += len; s.pos += len;
        } else if (type == 1) {                 /* the fixed codes */
            static zhuff fl, fd;
            static int made;
            if (!made) {
                short l[288];
                int i = 0;
                for (; i < 144; i++) l[i] = 8;
                for (; i < 256; i++) l[i] = 9;
                for (; i < 280; i++) l[i] = 7;
                for (; i < 288; i++) l[i] = 8;
                zi_build(&fl, l, 288);
                for (i = 0; i < 30; i++) l[i] = 5;
                zi_build(&fd, l, 30);
                made = 1;
            }
            if (zi_codes(&s, &fl, &fd)) return -1;
        } else if (type == 2) {                 /* dynamic */
            static const short ord[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
            int nlen, ndist, ncode;
            if (zi_bits(&s, 5, &nlen) || zi_bits(&s, 5, &ndist) || zi_bits(&s, 4, &ncode)) return -1;
            nlen += 257; ndist += 1; ncode += 4;
            if (nlen > 286 || ndist > 30) return -1;
            short len[320];
            memset(len, 0, sizeof len);
            for (int i = 0; i < ncode; i++) { int v; if (zi_bits(&s, 3, &v)) return -1; len[ord[i]] = (short)v; }
            zhuff lc, lh, dh;
            if (zi_build(&lc, len, 19) != 0) return -1;
            int i = 0;
            while (i < nlen + ndist) {
                int sym = zi_decode(&s, &lc), rep, v;
                if (sym < 0) return -1;
                if (sym < 16) { len[i++] = (short)sym; continue; }
                short prev = 0;
                if (sym == 16) { if (!i) return -1; prev = len[i - 1]; if (zi_bits(&s, 2, &v)) return -1; rep = 3 + v; }
                else if (sym == 17) { if (zi_bits(&s, 3, &v)) return -1; rep = 3 + v; }
                else { if (zi_bits(&s, 7, &v)) return -1; rep = 11 + v; }
                if (i + rep > nlen + ndist) return -1;
                while (rep--) len[i++] = prev;
            }
            if (zi_build(&lh, len, nlen) < 0 || zi_build(&dh, len + nlen, ndist) < 0) return -1;
            if (zi_codes(&s, &lh, &dh)) return -1;
        } else return -1;
    } while (!last);
    return (long)s.on;
}

/* ---------------------------------------------------------------- deflate (LZ77 + the fixed codes) */
typedef struct zout { unsigned char *p; size_t n, cap; uint32_t bb; int bc; } zout;
static void zo_byte(zout *o, unsigned char c)
{
    if (o->n >= o->cap) { o->cap = o->cap ? o->cap * 2 : 4096; o->p = realloc(o->p, o->cap); }
    o->p[o->n++] = c;
}
static void zo_bits(zout *o, uint32_t v, int n)       /* LSB first */
{
    o->bb |= v << o->bc;
    o->bc += n;
    while (o->bc >= 8) { zo_byte(o, (unsigned char)o->bb); o->bb >>= 8; o->bc -= 8; }
}
static void zo_code(zout *o, uint32_t code, int n)     /* a Huffman code: its first bit first */
{
    uint32_t r = 0;
    for (int i = 0; i < n; i++) r |= ((code >> i) & 1u) << (n - 1 - i);
    zo_bits(o, r, n);
}
static void zo_lit(zout *o, int sym)
{
    if (sym < 144) zo_code(o, 0x30u + (uint32_t)sym, 8);
    else if (sym < 256) zo_code(o, 0x190u + (uint32_t)(sym - 144), 9);
    else if (sym < 280) zo_code(o, (uint32_t)(sym - 256), 7);
    else zo_code(o, 0xc0u + (uint32_t)(sym - 280), 8);
}
static void zo_match(zout *o, int len, int dist)
{
    int li = 28;
    while (li > 0 && zl_base[li] > len) li--;
    zo_lit(o, 257 + li);
    if (zl_extra[li]) zo_bits(o, (uint32_t)(len - zl_base[li]), zl_extra[li]);
    int di = 29;
    while (di > 0 && zd_base[di] > dist) di--;
    zo_code(o, (uint32_t)di, 5);
    if (zd_extra[di]) zo_bits(o, (uint32_t)(dist - zd_base[di]), zd_extra[di]);
}
/* one block of data as a raw deflate stream (one final block of the fixed codes) */
static void rz_deflate(const unsigned char *d, int n, zout *o)
{
    enum { HB = 14, WIN = 32768, MAXC = 64 };
    static int head[1 << HB];
    int *prev = malloc(sizeof(int) * (size_t)(n ? n : 1));
    for (int i = 0; i < (1 << HB); i++) head[i] = -1;
    zo_bits(o, 1, 1); zo_bits(o, 1, 2);         /* BFINAL, BTYPE 01 */
    int i = 0;
    while (i < n) {
        int best = 0, bd = 0;
        if (i + 2 < n) {
            unsigned h = ((unsigned)d[i] << 10 ^ (unsigned)d[i + 1] << 5 ^ d[i + 2]) & ((1u << HB) - 1);
            int c = head[h], k = 0;
            while (c >= 0 && i - c <= WIN && k++ < MAXC) {
                int l = 0, lim = n - i < 258 ? n - i : 258;
                while (l < lim && d[c + l] == d[i + l]) l++;
                if (l > best) { best = l; bd = i - c; if (l == lim) break; }
                c = prev[c];
            }
            prev[i] = head[h]; head[h] = i;
        }
        if (best >= 3) {
            zo_match(o, best, bd);
            for (int k = 1; k < best; k++) {    /* (the positions inside the match: in the chains too) */
                int j = i + k;
                if (j + 2 < n) {
                    unsigned h = ((unsigned)d[j] << 10 ^ (unsigned)d[j + 1] << 5 ^ d[j + 2]) & ((1u << HB) - 1);
                    prev[j] = head[h]; head[h] = j;
                }
            }
            i += best;
        } else { zo_lit(o, d[i]); i++; }
    }
    zo_lit(o, 256);
    if (o->bc) zo_bits(o, 0, 8 - o->bc);
    free(prev);
}

/* ---------------------------------------------------------------- the files */
#define RZ_BLOCK 28672
/* the file of a message's database, compressed: 0, -1 */
static int rz_pack(const char *src, const char *dst)
{
    FILE *f = fopen(src, "rb");
    if (!f) return -1;
    FILE *g = fopen(dst, "wb");
    if (!g) { fclose(f); return -1; }
    unsigned char *buf = malloc(RZ_BLOCK);
    int r = 0;
    for (;;) {
        size_t k = fread(buf, 1, RZ_BLOCK, f);
        if (!k) break;
        zout o = { 0 };
        zo_byte(&o, 'C'); zo_byte(&o, 'K');
        rz_deflate(buf, (int)k, &o);
        unsigned char h[12];
        put32(h, (uint32_t)o.n + 8); put32(h + 4, (uint32_t)k); put32(h + 8, (uint32_t)o.n);
        if (fwrite(h, 1, 12, g) != 12 || fwrite(o.p, 1, o.n, g) != o.n) r = -1;
        free(o.p);
        if (r || k < RZ_BLOCK) break;
    }
    free(buf);
    fclose(f);
    if (fclose(g)) r = -1;
    return r;
}
/* a compressed message's database into the file dst: 0, -1 */
static int rz_unpack(const char *src, const char *dst)
{
    FILE *f = fopen(src, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *d = malloc((size_t)(n > 0 ? n : 1));
    if (n <= 0 || fread(d, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(d); return -1; }
    fclose(f);
    FILE *g = fopen(dst, "wb");
    if (!g) { free(d); return -1; }
    unsigned char *out = malloc(65536);
    int r = 0;
    for (long p = 0; p + 12 <= n && !r; ) {
        uint32_t u = (uint32_t)(d[p + 4] | d[p + 5] << 8 | d[p + 6] << 16 | (uint32_t)d[p + 7] << 24);
        uint32_t c = (uint32_t)(d[p + 8] | d[p + 9] << 8 | d[p + 10] << 16 | (uint32_t)d[p + 11] << 24);
        if (u > 65536 || p + 12 + (long)c > n || c < 2 || d[p + 12] != 'C' || d[p + 13] != 'K') { r = -1; break; }
        long k = rz_inflate(d + p + 14, c - 2, out, 65536);
        if (k != (long)u || fwrite(out, 1, (size_t)k, g) != (size_t)k) r = -1;
        p += 12 + (long)c;
    }
    free(out); free(d);
    if (fclose(g)) r = -1;
    return r;
}
