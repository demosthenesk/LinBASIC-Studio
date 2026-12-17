/* tlsown.inc - the primitives of wqweto's mdTlsThunks (VbAsyncSocket's TLS of its own) without OpenSSL (Phase 50):
 * 64-bit Windows runs no x86 thunk and has no libcrypto, and its CNG (Windows 7) has neither X25519 nor
 * ChaCha20-Poly1305. Here: big numbers in Montgomery form (RSA's modular exponentiation), the curves secp256r1 /
 * secp384r1 (keys, ECDH, ECDSA, point decompression), X25519 (RFC 7748), ChaCha20-Poly1305 (RFC 8439), AES with GCM
 * and CBC. Plain C with no state between calls; the same arguments and results as the thunk's procedures (the
 * comments of mdTlsThunks). Included by tlsthunk.inc (Linux: with VBRT_TLS_OWN=1 instead of OpenSSL, to test it)
 * and by dll.c on 64-bit Windows. Not hardened against timing attacks beyond the ladder of X25519.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <stdint.h>

/* ---------------------------------------------------------------- big numbers: little-endian words of 32 bits */
#define TO_MAXW 136                             /* (4096-bit RSA: 128 words) */
typedef struct { int n; uint32_t minv; uint32_t m[TO_MAXW], r2[TO_MAXW], one[TO_MAXW]; } to_mont;
static void to_from_be(uint32_t *w, int n, const unsigned char *b, int nb)
{
    memset(w, 0, 4 * (size_t)n);
    for (int i = 0; i < nb; i++) { int bit = (nb - 1 - i) * 8; if (bit / 32 < n) w[bit / 32] |= (uint32_t)b[i] << (bit % 32); }
}
static void to_to_be(unsigned char *b, int nb, const uint32_t *w, int n)
{
    for (int i = 0; i < nb; i++) { int bit = (nb - 1 - i) * 8; b[i] = bit / 32 < n ? (unsigned char)(w[bit / 32] >> (bit % 32)) : 0; }
}
static int to_cmp(const uint32_t *a, const uint32_t *b, int n)
{
    for (int i = n - 1; i >= 0; i--) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return 0;
}
static int to_iszero(const uint32_t *a, int n) { uint32_t o = 0; for (int i = 0; i < n; i++) o |= a[i]; return o == 0; }
static uint32_t to_add(uint32_t *r, const uint32_t *a, const uint32_t *b, int n)
{
    uint64_t c = 0;
    for (int i = 0; i < n; i++) { c += (uint64_t)a[i] + b[i]; r[i] = (uint32_t)c; c >>= 32; }
    return (uint32_t)c;
}
static uint32_t to_sub(uint32_t *r, const uint32_t *a, const uint32_t *b, int n)
{
    uint64_t br = 0;
    for (int i = 0; i < n; i++) { uint64_t t = (uint64_t)a[i] - b[i] - br; r[i] = (uint32_t)t; br = (t >> 63) & 1; }
    return (uint32_t)br;
}
/* r = a * b / R mod m (CIOS; a < R, b < m) */
static void to_mul(const to_mont *c, uint32_t *r, const uint32_t *a, const uint32_t *b)
{
    int n = c->n;
    uint32_t t[TO_MAXW + 2];
    memset(t, 0, 4 * (size_t)(n + 2));
    for (int i = 0; i < n; i++) {
        uint64_t C = 0;
        for (int j = 0; j < n; j++) { C += (uint64_t)t[j] + (uint64_t)a[j] * b[i]; t[j] = (uint32_t)C; C >>= 32; }
        C += t[n]; t[n] = (uint32_t)C; t[n + 1] = (uint32_t)(C >> 32);
        uint32_t m = t[0] * c->minv;
        C = (uint64_t)t[0] + (uint64_t)m * c->m[0]; C >>= 32;
        for (int j = 1; j < n; j++) { C += (uint64_t)t[j] + (uint64_t)m * c->m[j]; t[j - 1] = (uint32_t)C; C >>= 32; }
        C += t[n]; t[n - 1] = (uint32_t)C; C >>= 32;
        t[n] = t[n + 1] + (uint32_t)C;
    }
    if (t[n] || to_cmp(t, c->m, n) >= 0) to_sub(t, t, c->m, n);
    memcpy(r, t, 4 * (size_t)n);
}
static void to_init(to_mont *c, const uint32_t *m, int n)     /* (m odd) */
{
    c->n = n; memcpy(c->m, m, 4 * (size_t)n);
    uint32_t inv = 1;
    for (int i = 0; i < 5; i++) inv *= 2 - m[0] * inv;
    c->minv = 0u - inv;
    uint32_t r[TO_MAXW];
    memset(r, 0, sizeof r); r[0] = 1;
    for (int i = 0; i < 64 * n; i++) {          /* 2^(32n) mod m, then 2^(64n) mod m */
        uint32_t top = r[n - 1] >> 31;
        for (int j = n - 1; j > 0; j--) r[j] = (r[j] << 1) | (r[j - 1] >> 31);
        r[0] <<= 1;
        if (top || to_cmp(r, m, n) >= 0) to_sub(r, r, m, n);
        if (i == 32 * n - 1) memcpy(c->one, r, 4 * (size_t)n);
    }
    memcpy(c->r2, r, 4 * (size_t)n);
}
static void to_in(const to_mont *c, uint32_t *r, const uint32_t *a) { to_mul(c, r, a, c->r2); }
static void to_out(const to_mont *c, uint32_t *r, const uint32_t *a)
{
    uint32_t one[TO_MAXW]; memset(one, 0, 4 * (size_t)c->n); one[0] = 1;
    to_mul(c, r, a, one);
}
/* r = a^e (Montgomery form in and out; e: words, the bits from the top) */
static void to_pow(const to_mont *c, uint32_t *r, const uint32_t *a, const uint32_t *e, int ne)
{
    uint32_t x[TO_MAXW], b[TO_MAXW];
    memcpy(b, a, 4 * (size_t)c->n); memcpy(x, c->one, 4 * (size_t)c->n);
    for (int i = ne * 32 - 1; i >= 0; i--) {
        to_mul(c, x, x, x);
        if ((e[i / 32] >> (i % 32)) & 1) to_mul(c, x, x, b);
    }
    memcpy(r, x, 4 * (size_t)c->n);
}
static void to_madd(const to_mont *c, uint32_t *r, const uint32_t *a, const uint32_t *b)
{
    if (to_add(r, a, b, c->n) || to_cmp(r, c->m, c->n) >= 0) to_sub(r, r, c->m, c->n);
}
static void to_msub(const to_mont *c, uint32_t *r, const uint32_t *a, const uint32_t *b)
{
    if (to_sub(r, a, b, c->n)) to_add(r, r, c->m, c->n);
}
/* RsaModExp: out = base ^ exp mod modulus, all nb bytes big-endian */
static int own_modexp(unsigned char *out, const unsigned char *base, const unsigned char *exp, const unsigned char *mod, int nb)
{
    int n = (nb + 3) / 4;
    if (n < 1 || n > TO_MAXW - 2) return 0;
    to_mont *c = (to_mont *)calloc(1, sizeof *c);
    uint32_t m[TO_MAXW], b[TO_MAXW], e[TO_MAXW], x[TO_MAXW];
    if (!c) return 0;
    to_from_be(m, n, mod, nb);
    if (!(m[0] & 1) || to_iszero(m, n)) { free(c); return 0; }
    to_init(c, m, n);
    to_from_be(b, n, base, nb); to_from_be(e, n, exp, nb);
    to_in(c, b, b);
    to_pow(c, x, b, e, n);
    to_out(c, x, x);
    to_to_be(out, nb, x, n);
    free(c);
    return 1;
}

/* ---------------------------------------------------------------- secp256r1 / secp384r1 (a = -3), Jacobian points */
typedef struct { int ks, n; to_mont p, q; uint32_t b[12], gx[12], gy[12]; } to_curve;   /* (p: the field, q: the order) */
typedef struct { uint32_t x[12], y[12], z[12]; } to_pt;  /* (Montgomery form; z = 0: infinity) */
static void to_hex(uint32_t *w, int n, const char *h)
{
    unsigned char b[48]; int nb = (int)strlen(h) / 2;
    for (int i = 0; i < nb; i++) { unsigned v; sscanf(h + 2 * i, "%2x", &v); b[i] = (unsigned char)v; }
    to_from_be(w, n, b, nb);
}
static const to_curve *to_curve_of(int ks)
{
    static to_curve c256, c384; static int done256, done384;
    to_curve *c = ks == 32 ? &c256 : &c384;
    int *done = ks == 32 ? &done256 : &done384;
    if (*done) return c;
    int n = ks / 4; uint32_t t[12];
    c->ks = ks; c->n = n;
    if (ks == 32) {
        to_hex(t, n, "FFFFFFFF00000001000000000000000000000000FFFFFFFFFFFFFFFFFFFFFFFF"); to_init(&c->p, t, n);
        to_hex(t, n, "FFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551"); to_init(&c->q, t, n);
        to_hex(c->b, n, "5AC635D8AA3A93E7B3EBBD55769886BC651D06B0CC53B0F63BCE3C3E27D2604B");
        to_hex(c->gx, n, "6B17D1F2E12C4247F8BCE6E563A440F277037D812DEB33A0F4A13945D898C296");
        to_hex(c->gy, n, "4FE342E2FE1A7F9B8EE7EB4A7C0F9E162BCE33576B315ECECBB6406837BF51F5");
    } else {
        to_hex(t, n, "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFFFF0000000000000000FFFFFFFF"); to_init(&c->p, t, n);
        to_hex(t, n, "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFC7634D81F4372DDF581A0DB248B0A77AECEC196ACCC52973"); to_init(&c->q, t, n);
        to_hex(c->b, n, "B3312FA7E23EE7E4988E056BE3F82D19181D9C6EFE8141120314088F5013875AC656398D8A2ED19D2A85C8EDD3EC2AEF");
        to_hex(c->gx, n, "AA87CA22BE8B05378EB1C71EF320AD746E1D3B628BA79B9859F741E082542A385502F25DBF55296C3A545E3872760AB7");
        to_hex(c->gy, n, "3617DE4A96262C6F5D9E98BF9292DC29F8F41DBD289A147CE9DA3113B5F0B8C00A60B1CE1D7E819D7A431D7C90EA0E5F");
    }
    to_in(&c->p, c->b, c->b); to_in(&c->p, c->gx, c->gx); to_in(&c->p, c->gy, c->gy);
    *done = 1;
    return c;
}
static void to_dbl(const to_curve *c, to_pt *r, const to_pt *a)
{
    const to_mont *p = &c->p; int n = c->n;
    if (to_iszero(a->z, n)) { *r = *a; return; }
    uint32_t d[12], g[12], be[12], al[12], t1[12], t2[12], x3[12], y3[12], z3[12];
    to_mul(p, d, a->z, a->z);                   /* delta = Z^2 */
    to_mul(p, g, a->y, a->y);                   /* gamma = Y^2 */
    to_mul(p, be, a->x, g);                     /* beta = X * gamma */
    to_msub(p, t1, a->x, d); to_madd(p, t2, a->x, d); to_mul(p, al, t1, t2);
    to_madd(p, t1, al, al); to_madd(p, al, t1, al);   /* alpha = 3 (X - delta)(X + delta) */
    to_mul(p, x3, al, al);
    to_madd(p, t1, be, be); to_madd(p, t1, t1, t1); to_madd(p, t2, t1, t1);   /* t1 = 4 beta, t2 = 8 beta */
    to_msub(p, x3, x3, t2);                     /* X3 = alpha^2 - 8 beta */
    to_madd(p, z3, a->y, a->z); to_mul(p, z3, z3, z3); to_msub(p, z3, z3, g); to_msub(p, z3, z3, d);
    to_msub(p, t1, t1, x3); to_mul(p, y3, al, t1);
    to_mul(p, t2, g, g); to_madd(p, t2, t2, t2); to_madd(p, t2, t2, t2); to_madd(p, t2, t2, t2);
    to_msub(p, y3, y3, t2);                     /* Y3 = alpha (4 beta - X3) - 8 gamma^2 */
    memcpy(r->x, x3, sizeof x3); memcpy(r->y, y3, sizeof y3); memcpy(r->z, z3, sizeof z3);
}
static void to_padd(const to_curve *c, to_pt *r, const to_pt *a, const to_pt *b)
{
    const to_mont *p = &c->p; int n = c->n;
    if (to_iszero(a->z, n)) { *r = *b; return; }
    if (to_iszero(b->z, n)) { *r = *a; return; }
    uint32_t z1z1[12], z2z2[12], u1[12], u2[12], s1[12], s2[12], h[12], i[12], j[12], rr[12], v[12], t[12];
    to_mul(p, z1z1, a->z, a->z); to_mul(p, z2z2, b->z, b->z);
    to_mul(p, u1, a->x, z2z2); to_mul(p, u2, b->x, z1z1);
    to_mul(p, s1, a->y, b->z); to_mul(p, s1, s1, z2z2);
    to_mul(p, s2, b->y, a->z); to_mul(p, s2, s2, z1z1);
    to_msub(p, h, u2, u1); to_msub(p, rr, s2, s1);
    if (to_iszero(h, n)) {
        if (to_iszero(rr, n)) { to_dbl(c, r, a); return; }
        memset(r, 0, sizeof *r); return;        /* P + (-P) */
    }
    to_madd(p, rr, rr, rr);
    to_madd(p, i, h, h); to_mul(p, i, i, i);    /* I = (2H)^2 */
    to_mul(p, j, h, i); to_mul(p, v, u1, i);
    to_pt o;
    to_mul(p, o.x, rr, rr); to_msub(p, o.x, o.x, j); to_msub(p, o.x, o.x, v); to_msub(p, o.x, o.x, v);
    to_msub(p, t, v, o.x); to_mul(p, o.y, rr, t);
    to_mul(p, t, s1, j); to_madd(p, t, t, t); to_msub(p, o.y, o.y, t);
    to_madd(p, t, a->z, b->z); to_mul(p, t, t, t); to_msub(p, t, t, z1z1); to_msub(p, t, t, z2z2); to_mul(p, o.z, t, h);
    *r = o;
}
/* r = k P (k: words, below the order) */
static void to_smul(const to_curve *c, to_pt *r, const uint32_t *k, const to_pt *a)
{
    to_pt acc, t; memset(&acc, 0, sizeof acc);
    for (int i = c->n * 32 - 1; i >= 0; i--) {
        to_dbl(c, &acc, &acc);
        to_padd(c, &t, &acc, a);
        if ((k[i / 32] >> (i % 32)) & 1) acc = t;
    }
    *r = acc;
}
static void to_gen(const to_curve *c, to_pt *g)
{
    memcpy(g->x, c->gx, sizeof g->x); memcpy(g->y, c->gy, sizeof g->y); memcpy(g->z, c->p.one, sizeof g->z);
}
/* the affine x and y (normal form); 0 at infinity */
static int to_affine(const to_curve *c, const to_pt *a, uint32_t *x, uint32_t *y)
{
    const to_mont *p = &c->p; int n = c->n;
    if (to_iszero(a->z, n)) return 0;
    uint32_t e[12], zi[12], z2[12], two[12] = { 2 };
    to_sub(e, p->m, two, n);
    to_pow(p, zi, a->z, e, n);
    to_mul(p, z2, zi, zi);
    to_mul(p, x, a->x, z2); to_out(p, x, x);
    if (y) { to_mul(p, z2, z2, zi); to_mul(p, y, a->y, z2); to_out(p, y, y); }
    return 1;
}
/* y^2 = x^3 - 3x + b (Montgomery form) */
static void to_rhs(const to_curve *c, uint32_t *r, const uint32_t *x)
{
    const to_mont *p = &c->p;
    uint32_t t[12];
    to_mul(p, t, x, x); to_mul(p, t, t, x);
    to_msub(p, t, t, x); to_msub(p, t, t, x); to_msub(p, t, t, x);
    to_madd(p, r, t, c->b);
}
/* a public key (04 x y, or 02 / 03 x) as a point; 0 when it is not on the curve */
static int to_pub(const to_curve *c, const unsigned char *pub, to_pt *a)
{
    const to_mont *p = &c->p; int n = c->n, ks = c->ks;
    uint32_t x[12], y[12], r[12], y2[12];
    if (pub[0] != 4 && pub[0] != 2 && pub[0] != 3) return 0;
    to_from_be(x, n, pub + 1, ks);
    if (to_cmp(x, p->m, n) >= 0) return 0;
    to_in(p, x, x);
    to_rhs(c, r, x);
    if (pub[0] == 4) {
        to_from_be(y, n, pub + 1 + ks, ks);
        if (to_cmp(y, p->m, n) >= 0) return 0;
        to_in(p, y, y);
    } else {                                    /* y = r^((p+1)/4) (p = 3 mod 4), its parity as asked */
        uint32_t e[12], one[12] = { 1 };
        to_add(e, p->m, one, n);
        for (int i = 0; i < n; i++) e[i] = (e[i] >> 2) | (i + 1 < n ? e[i + 1] << 30 : 0);
        to_pow(p, y, r, e, n);
        uint32_t yn[12]; to_out(p, yn, y);
        if ((yn[0] & 1) != (uint32_t)(pub[0] & 1)) { uint32_t z[12] = { 0 }; to_msub(p, y, z, y); }
    }
    to_mul(p, y2, y, y);
    if (to_cmp(y2, r, n)) return 0;
    memcpy(a->x, x, sizeof a->x); memcpy(a->y, y, sizeof a->y); memcpy(a->z, p->one, sizeof a->z);
    return 1;
}
/* a scalar of ks bytes as words, 1 when it is in [1, order) */
static int to_scalar(const to_curve *c, uint32_t *k, const unsigned char *b)
{
    to_from_be(k, c->n, b, c->ks);
    return !to_iszero(k, c->n) && to_cmp(k, c->q.m, c->n) < 0;
}
static void to_put_pt(const to_curve *c, unsigned char *out, const uint32_t *x, const uint32_t *y)
{
    out[0] = 4; to_to_be(out + 1, c->ks, x, c->n); to_to_be(out + 1 + c->ks, c->ks, y, c->n);
}
static int own_ec_make_key(int ks, unsigned char *pub, const unsigned char *priv)
{
    const to_curve *c = to_curve_of(ks);
    uint32_t k[12], x[12], y[12]; to_pt g, r;
    if (!to_scalar(c, k, priv)) return 0;
    to_gen(c, &g); to_smul(c, &r, k, &g);
    if (!to_affine(c, &r, x, y)) return 0;
    to_put_pt(c, pub, x, y);
    return 1;
}
static int own_ec_shared(int ks, const unsigned char *pub, const unsigned char *priv, unsigned char *out)
{
    const to_curve *c = to_curve_of(ks);
    uint32_t k[12], x[12]; to_pt q, r;
    if (!to_scalar(c, k, priv) || !to_pub(c, pub, &q)) return 0;
    to_smul(c, &r, k, &q);
    if (!to_affine(c, &r, x, 0)) return 0;
    to_to_be(out, ks, x, c->n);
    return 1;
}
static int own_ec_uncompress(int ks, const unsigned char *pub, unsigned char *out)
{
    const to_curve *c = to_curve_of(ks);
    to_pt q; uint32_t x[12], y[12];
    if (!to_pub(c, pub, &q)) return 0;
    to_out(&c->p, x, q.x); to_out(&c->p, y, q.y);
    to_put_pt(c, out, x, y);
    return 1;
}
/* x mod the order (x < p < 2 order) */
static void to_modq(const to_curve *c, uint32_t *x) { if (to_cmp(x, c->q.m, c->n) >= 0) to_sub(x, x, c->q.m, c->n); }
static void to_qinv(const to_curve *c, uint32_t *r, const uint32_t *a)   /* (Montgomery form mod the order) */
{
    uint32_t e[12], two[12] = { 2 };
    to_sub(e, c->q.m, two, c->n);
    to_pow(&c->q, r, a, e, c->n);
}
/* ECDSA with the random number the program gives: r = (k G).x mod q, s = (e + r d) / k mod q */
static int own_ec_sign(int ks, const unsigned char *priv, const unsigned char *hash, const unsigned char *rnd, unsigned char *sig)
{
    const to_curve *c = to_curve_of(ks); const to_mont *q = &c->q; int n = c->n;
    uint32_t d[12], k[12], e[12], rx[12], s[12], t[12]; to_pt g, R;
    if (!to_scalar(c, d, priv)) return 0;
    to_from_be(k, n, rnd, ks); to_modq(c, k);
    if (to_iszero(k, n)) return 0;
    to_gen(c, &g); to_smul(c, &R, k, &g);
    if (!to_affine(c, &R, rx, 0)) return 0;
    to_modq(c, rx);
    if (to_iszero(rx, n)) return 0;
    to_from_be(e, n, hash, ks); to_modq(c, e);
    to_in(q, t, rx); to_in(q, d, d); to_mul(q, t, t, d);           /* r d */
    to_in(q, e, e); to_madd(q, t, t, e);                           /* e + r d */
    to_in(q, k, k); to_qinv(c, s, k); to_mul(q, s, s, t); to_out(q, s, s);
    if (to_iszero(s, n)) return 0;
    to_to_be(sig, ks, rx, n); to_to_be(sig + ks, ks, s, n);
    return 1;
}
static int own_ec_verify(int ks, const unsigned char *pub, const unsigned char *hash, const unsigned char *sig)
{
    const to_curve *c = to_curve_of(ks); const to_mont *q = &c->q; int n = c->n;
    uint32_t r[12], s[12], e[12], w[12], u1[12], u2[12], x[12]; to_pt Q, g, a, b;
    if (!to_pub(c, pub, &Q) || !to_scalar(c, r, sig) || !to_scalar(c, s, sig + ks)) return 0;
    to_from_be(e, n, hash, ks); to_modq(c, e);
    to_in(q, s, s); to_qinv(c, w, s);
    to_in(q, u1, e); to_mul(q, u1, u1, w); to_out(q, u1, u1);
    to_in(q, u2, r); to_mul(q, u2, u2, w); to_out(q, u2, u2);
    to_gen(c, &g); to_smul(c, &a, u1, &g); to_smul(c, &b, u2, &Q); to_padd(c, &a, &a, &b);
    if (!to_affine(c, &a, x, 0)) return 0;
    to_modq(c, x);
    return !to_cmp(x, r, n);
}

/* ---------------------------------------------------------------- X25519 (RFC 7748) */
static int own_x25519(unsigned char *out, const unsigned char *scalar, const unsigned char *point)
{
    static to_mont p; static int done; static uint32_t a24[8];
    if (!done) {
        uint32_t m[8]; memset(m, 0xFF, sizeof m); m[0] = 0xFFFFFFED; m[7] = 0x7FFFFFFF;
        to_init(&p, m, 8);
        memset(a24, 0, sizeof a24); a24[0] = 121665; to_in(&p, a24, a24);
        done = 1;
    }
    unsigned char k[32], u[32];
    memcpy(k, scalar, 32); k[0] &= 248; k[31] &= 127; k[31] |= 64;
    if (point) memcpy(u, point, 32); else { memset(u, 0, 32); u[0] = 9; }
    u[31] &= 127;
    uint32_t x1[8], x2[8], z2[8], x3[8], z3[8], A[8], AA[8], B[8], BB[8], E[8], C[8], D[8], DA[8], CB[8], t[8];
    for (int i = 0; i < 8; i++) x1[i] = (uint32_t)u[4 * i] | (uint32_t)u[4 * i + 1] << 8 | (uint32_t)u[4 * i + 2] << 16 | (uint32_t)u[4 * i + 3] << 24;
    if (to_cmp(x1, p.m, 8) >= 0) to_sub(x1, x1, p.m, 8);
    to_in(&p, x1, x1);
    memcpy(x2, p.one, 32); memset(z2, 0, 32); memcpy(x3, x1, 32); memcpy(z3, p.one, 32);
    uint32_t swap = 0;
    for (int i = 254; i >= 0; i--) {
        uint32_t bit = (k[i / 8] >> (i % 8)) & 1, mask;
        swap ^= bit; mask = 0u - swap;
        for (int j = 0; j < 8; j++) {
            uint32_t v = mask & (x2[j] ^ x3[j]); x2[j] ^= v; x3[j] ^= v;
            v = mask & (z2[j] ^ z3[j]); z2[j] ^= v; z3[j] ^= v;
        }
        swap = bit;
        to_madd(&p, A, x2, z2); to_mul(&p, AA, A, A);
        to_msub(&p, B, x2, z2); to_mul(&p, BB, B, B);
        to_msub(&p, E, AA, BB);
        to_madd(&p, C, x3, z3); to_msub(&p, D, x3, z3);
        to_mul(&p, DA, D, A); to_mul(&p, CB, C, B);
        to_madd(&p, t, DA, CB); to_mul(&p, x3, t, t);
        to_msub(&p, t, DA, CB); to_mul(&p, t, t, t); to_mul(&p, z3, x1, t);
        to_mul(&p, x2, AA, BB);
        to_mul(&p, t, a24, E); to_madd(&p, t, t, AA); to_mul(&p, z2, E, t);
    }
    {
        uint32_t mask = 0u - swap;
        for (int j = 0; j < 8; j++) {
            uint32_t v = mask & (x2[j] ^ x3[j]); x2[j] ^= v; x3[j] ^= v;
            v = mask & (z2[j] ^ z3[j]); z2[j] ^= v; z3[j] ^= v;
        }
    }
    uint32_t e[8], two[8] = { 2 };
    to_sub(e, p.m, two, 8);
    to_pow(&p, t, z2, e, 8); to_mul(&p, x2, x2, t); to_out(&p, x2, x2);
    uint32_t any = 0;
    for (int i = 0; i < 32; i++) { out[i] = (unsigned char)(x2[i / 4] >> (8 * (i % 4))); any |= out[i]; }
    return any != 0;                            /* (an all-zero secret: a point of small order, refused as OpenSSL) */
}

/* ---------------------------------------------------------------- ChaCha20-Poly1305 (RFC 8439) */
static uint32_t to_le32(const unsigned char *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void to_st32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
#define TO_ROTL(v, n) (((v) << (n)) | ((v) >> (32 - (n))))
#define TO_QR(a, b, c, d) a += b; d ^= a; d = TO_ROTL(d, 16); c += d; b ^= c; b = TO_ROTL(b, 12); \
                          a += b; d ^= a; d = TO_ROTL(d, 8); c += d; b ^= c; b = TO_ROTL(b, 7)
static void to_chacha_block(unsigned char out[64], const unsigned char key[32], uint32_t ctr, const unsigned char nonce[12])
{
    uint32_t s[16], x[16];
    s[0] = 0x61707865; s[1] = 0x3320646e; s[2] = 0x79622d32; s[3] = 0x6b206574;
    for (int i = 0; i < 8; i++) s[4 + i] = to_le32(key + 4 * i);
    s[12] = ctr; s[13] = to_le32(nonce); s[14] = to_le32(nonce + 4); s[15] = to_le32(nonce + 8);
    memcpy(x, s, sizeof x);
    for (int i = 0; i < 10; i++) {
        TO_QR(x[0], x[4], x[8], x[12]); TO_QR(x[1], x[5], x[9], x[13]); TO_QR(x[2], x[6], x[10], x[14]); TO_QR(x[3], x[7], x[11], x[15]);
        TO_QR(x[0], x[5], x[10], x[15]); TO_QR(x[1], x[6], x[11], x[12]); TO_QR(x[2], x[7], x[8], x[13]); TO_QR(x[3], x[4], x[9], x[14]);
    }
    for (int i = 0; i < 16; i++) to_st32(out + 4 * i, x[i] + s[i]);
}
static void to_chacha_xor(unsigned char *out, const unsigned char *in, size_t n, const unsigned char key[32], uint32_t ctr, const unsigned char nonce[12])
{
    unsigned char ks[64];
    for (size_t off = 0; off < n; off += 64, ctr++) {
        to_chacha_block(ks, key, ctr, nonce);
        size_t k = n - off < 64 ? n - off : 64;
        for (size_t i = 0; i < k; i++) out[off + i] = in[off + i] ^ ks[i];
    }
}
/* Poly1305 (26-bit limbs) over a list of pieces, each padded to 16 bytes when pad */
typedef struct { uint32_t r[5], s[4], h[5]; } to_poly;
static void to_poly_init(to_poly *p, const unsigned char key[32])
{
    p->r[0] = to_le32(key) & 0x3ffffff; p->r[1] = (to_le32(key + 3) >> 2) & 0x3ffff03; p->r[2] = (to_le32(key + 6) >> 4) & 0x3ffc0ff;
    p->r[3] = (to_le32(key + 9) >> 6) & 0x3f03fff; p->r[4] = (to_le32(key + 12) >> 8) & 0x00fffff;
    for (int i = 0; i < 4; i++) p->s[i] = to_le32(key + 16 + 4 * i);
    memset(p->h, 0, sizeof p->h);
}
static void to_poly_block(to_poly *p, const unsigned char b[16], uint32_t hibit)
{
    uint32_t r0 = p->r[0], r1 = p->r[1], r2 = p->r[2], r3 = p->r[3], r4 = p->r[4];
    uint32_t s1 = r1 * 5, s2 = r2 * 5, s3 = r3 * 5, s4 = r4 * 5;
    uint32_t h0 = p->h[0], h1 = p->h[1], h2 = p->h[2], h3 = p->h[3], h4 = p->h[4];
    h0 += to_le32(b) & 0x3ffffff; h1 += (to_le32(b + 3) >> 2) & 0x3ffffff; h2 += (to_le32(b + 6) >> 4) & 0x3ffffff;
    h3 += (to_le32(b + 9) >> 6) & 0x3ffffff; h4 += (to_le32(b + 12) >> 8) | hibit;
    uint64_t d0 = (uint64_t)h0 * r0 + (uint64_t)h1 * s4 + (uint64_t)h2 * s3 + (uint64_t)h3 * s2 + (uint64_t)h4 * s1;
    uint64_t d1 = (uint64_t)h0 * r1 + (uint64_t)h1 * r0 + (uint64_t)h2 * s4 + (uint64_t)h3 * s3 + (uint64_t)h4 * s2;
    uint64_t d2 = (uint64_t)h0 * r2 + (uint64_t)h1 * r1 + (uint64_t)h2 * r0 + (uint64_t)h3 * s4 + (uint64_t)h4 * s3;
    uint64_t d3 = (uint64_t)h0 * r3 + (uint64_t)h1 * r2 + (uint64_t)h2 * r1 + (uint64_t)h3 * r0 + (uint64_t)h4 * s4;
    uint64_t d4 = (uint64_t)h0 * r4 + (uint64_t)h1 * r3 + (uint64_t)h2 * r2 + (uint64_t)h3 * r1 + (uint64_t)h4 * r0;
    uint32_t c;
    c = (uint32_t)(d0 >> 26); h0 = (uint32_t)d0 & 0x3ffffff;
    d1 += c; c = (uint32_t)(d1 >> 26); h1 = (uint32_t)d1 & 0x3ffffff;
    d2 += c; c = (uint32_t)(d2 >> 26); h2 = (uint32_t)d2 & 0x3ffffff;
    d3 += c; c = (uint32_t)(d3 >> 26); h3 = (uint32_t)d3 & 0x3ffffff;
    d4 += c; c = (uint32_t)(d4 >> 26); h4 = (uint32_t)d4 & 0x3ffffff;
    h0 += c * 5; c = h0 >> 26; h0 &= 0x3ffffff; h1 += c;
    p->h[0] = h0; p->h[1] = h1; p->h[2] = h2; p->h[3] = h3; p->h[4] = h4;
}
static void to_poly_data(to_poly *p, const unsigned char *m, size_t n, int pad)
{
    while (n >= 16) { to_poly_block(p, m, 1u << 24); m += 16; n -= 16; }
    if (n) {
        unsigned char b[16]; memset(b, 0, 16); memcpy(b, m, n);
        if (pad) to_poly_block(p, b, 1u << 24);  /* (zeros up to 16: a full block) */
        else { b[n] = 1; to_poly_block(p, b, 0); }
    }
}
static void to_poly_final(to_poly *p, unsigned char tag[16])
{
    uint32_t h0 = p->h[0], h1 = p->h[1], h2 = p->h[2], h3 = p->h[3], h4 = p->h[4], c, g0, g1, g2, g3, g4, mask;
    c = h1 >> 26; h1 &= 0x3ffffff; h2 += c; c = h2 >> 26; h2 &= 0x3ffffff; h3 += c; c = h3 >> 26; h3 &= 0x3ffffff;
    h4 += c; c = h4 >> 26; h4 &= 0x3ffffff; h0 += c * 5; c = h0 >> 26; h0 &= 0x3ffffff; h1 += c;
    g0 = h0 + 5; c = g0 >> 26; g0 &= 0x3ffffff; g1 = h1 + c; c = g1 >> 26; g1 &= 0x3ffffff;
    g2 = h2 + c; c = g2 >> 26; g2 &= 0x3ffffff; g3 = h3 + c; c = g3 >> 26; g3 &= 0x3ffffff;
    g4 = h4 + c - (1u << 26);
    mask = (g4 >> 31) - 1;
    g0 &= mask; g1 &= mask; g2 &= mask; g3 &= mask; g4 &= mask; mask = ~mask;
    h0 = (h0 & mask) | g0; h1 = (h1 & mask) | g1; h2 = (h2 & mask) | g2; h3 = (h3 & mask) | g3; h4 = (h4 & mask) | g4;
    h0 = h0 | (h1 << 26); h1 = (h1 >> 6) | (h2 << 20); h2 = (h2 >> 12) | (h3 << 14); h3 = (h3 >> 18) | (h4 << 8);
    uint64_t f;
    f = (uint64_t)h0 + p->s[0]; h0 = (uint32_t)f;
    f = (uint64_t)h1 + p->s[1] + (f >> 32); h1 = (uint32_t)f;
    f = (uint64_t)h2 + p->s[2] + (f >> 32); h2 = (uint32_t)f;
    f = (uint64_t)h3 + p->s[3] + (f >> 32); h3 = (uint32_t)f;
    to_st32(tag, h0); to_st32(tag + 4, h1); to_st32(tag + 8, h2); to_st32(tag + 12, h3);
}
static void to_aead_tag(const unsigned char *key, const unsigned char *nonce, const unsigned char *ad, int nad,
                        const unsigned char *ct, int n, unsigned char tag[16])
{
    unsigned char pk[64], len[16];
    to_chacha_block(pk, key, 0, nonce);
    to_poly p; to_poly_init(&p, pk);
    if (nad > 0) to_poly_data(&p, ad, (size_t)nad, 1);
    if (n > 0) to_poly_data(&p, ct, (size_t)n, 1);
    memset(len, 0, 16); to_st32(len, (uint32_t)(nad > 0 ? nad : 0)); to_st32(len + 8, (uint32_t)(n > 0 ? n : 0));
    to_poly_data(&p, len, 16, 1);
    to_poly_final(&p, tag);
}
static int own_chacha_aead(int enc, const unsigned char *key, const unsigned char *nonce, const unsigned char *ad, int nad,
                           const unsigned char *in, int n, unsigned char *out, unsigned char *tag)
{
    if (enc) {
        if (n > 0) to_chacha_xor(out, in, (size_t)n, key, 1, nonce);
        to_aead_tag(key, nonce, ad, nad, out, n, tag);
        return 1;
    }
    unsigned char t[16]; unsigned d = 0;
    to_aead_tag(key, nonce, ad, nad, in, n, t);
    for (int i = 0; i < 16; i++) d |= (unsigned)(t[i] ^ tag[i]);
    if (d) return 0;
    if (n > 0) to_chacha_xor(out, in, (size_t)n, key, 1, nonce);
    return 1;
}

/* ---------------------------------------------------------------- AES (FIPS-197), GCM, CBC */
static unsigned char to_sbox[256], to_isbox[256];
static void to_aes_tables(void)
{
    static int done;
    if (done) return;
    unsigned char p = 1, q = 1;                 /* p over the generator 3, q its inverse */
    do {
        p = (unsigned char)(p ^ (p << 1) ^ (p & 0x80 ? 0x1B : 0));
        q ^= (unsigned char)(q << 1); q ^= (unsigned char)(q << 2); q ^= (unsigned char)(q << 4);
        if (q & 0x80) q ^= 0x09;
        unsigned char x = (unsigned char)(q ^ (q << 1 | q >> 7) ^ (q << 2 | q >> 6) ^ (q << 3 | q >> 5) ^ (q << 4 | q >> 4));
        to_sbox[p] = (unsigned char)(x ^ 0x63);
    } while (p != 1);
    to_sbox[0] = 0x63;
    for (int i = 0; i < 256; i++) to_isbox[to_sbox[i]] = (unsigned char)i;
    done = 1;
}
static unsigned char to_xt(unsigned char a) { return (unsigned char)((a << 1) ^ (a & 0x80 ? 0x1B : 0)); }
static unsigned char to_gm(unsigned char a, unsigned char b)
{
    unsigned char r = 0;
    while (b) { if (b & 1) r ^= a; a = to_xt(a); b >>= 1; }
    return r;
}
typedef struct { int nr; unsigned char rk[240]; } to_aes;
static void to_aes_key(to_aes *a, const unsigned char *key, int kl)
{
    to_aes_tables();
    int nk = kl / 4; a->nr = nk + 6;
    int words = 4 * (a->nr + 1);
    unsigned char rc = 1;
    memcpy(a->rk, key, (size_t)kl);
    for (int i = nk; i < words; i++) {
        unsigned char t[4]; memcpy(t, a->rk + 4 * (i - 1), 4);
        if (i % nk == 0) {
            unsigned char u = t[0]; t[0] = to_sbox[t[1]]; t[1] = to_sbox[t[2]]; t[2] = to_sbox[t[3]]; t[3] = to_sbox[u];
            t[0] ^= rc; rc = to_xt(rc);
        } else if (nk > 6 && i % nk == 4) for (int j = 0; j < 4; j++) t[j] = to_sbox[t[j]];
        for (int j = 0; j < 4; j++) a->rk[4 * i + j] = (unsigned char)(a->rk[4 * (i - nk) + j] ^ t[j]);
    }
}
static void to_aes_enc(const to_aes *a, unsigned char *out, const unsigned char *in)
{
    unsigned char s[16], t[16];
    for (int i = 0; i < 16; i++) s[i] = (unsigned char)(in[i] ^ a->rk[i]);
    for (int r = 1; r <= a->nr; r++) {
        for (int c = 0; c < 4; c++) for (int k = 0; k < 4; k++) t[4 * c + k] = to_sbox[s[4 * ((c + k) & 3) + k]];   /* SubBytes, ShiftRows */
        if (r < a->nr)
            for (int c = 0; c < 4; c++) {
                unsigned char *w = t + 4 * c, a0 = w[0], a1 = w[1], a2 = w[2], a3 = w[3];
                w[0] = (unsigned char)(to_xt(a0) ^ to_xt(a1) ^ a1 ^ a2 ^ a3);
                w[1] = (unsigned char)(a0 ^ to_xt(a1) ^ to_xt(a2) ^ a2 ^ a3);
                w[2] = (unsigned char)(a0 ^ a1 ^ to_xt(a2) ^ to_xt(a3) ^ a3);
                w[3] = (unsigned char)(to_xt(a0) ^ a0 ^ a1 ^ a2 ^ to_xt(a3));
            }
        for (int i = 0; i < 16; i++) s[i] = (unsigned char)(t[i] ^ a->rk[16 * r + i]);
    }
    memcpy(out, s, 16);
}
static void to_aes_dec(const to_aes *a, unsigned char *out, const unsigned char *in)
{
    unsigned char s[16], t[16];
    for (int i = 0; i < 16; i++) s[i] = (unsigned char)(in[i] ^ a->rk[16 * a->nr + i]);
    for (int r = a->nr - 1; r >= 0; r--) {
        for (int c = 0; c < 4; c++) for (int k = 0; k < 4; k++) t[4 * ((c + k) & 3) + k] = to_isbox[s[4 * c + k]];   /* InvShiftRows, InvSubBytes */
        for (int i = 0; i < 16; i++) t[i] ^= a->rk[16 * r + i];
        if (r > 0)
            for (int c = 0; c < 4; c++) {
                unsigned char *w = t + 4 * c, a0 = w[0], a1 = w[1], a2 = w[2], a3 = w[3];
                w[0] = (unsigned char)(to_gm(a0, 14) ^ to_gm(a1, 11) ^ to_gm(a2, 13) ^ to_gm(a3, 9));
                w[1] = (unsigned char)(to_gm(a0, 9) ^ to_gm(a1, 14) ^ to_gm(a2, 11) ^ to_gm(a3, 13));
                w[2] = (unsigned char)(to_gm(a0, 13) ^ to_gm(a1, 9) ^ to_gm(a2, 14) ^ to_gm(a3, 11));
                w[3] = (unsigned char)(to_gm(a0, 11) ^ to_gm(a1, 13) ^ to_gm(a2, 9) ^ to_gm(a3, 14));
            }
        memcpy(s, t, 16);
    }
    memcpy(out, s, 16);
}
/* GHASH: x = (x ^ block) * H in GF(2^128) */
static void to_gmul(unsigned char x[16], const unsigned char h[16])
{
    uint64_t zh = 0, zl = 0, vh = 0, vl = 0;
    for (int i = 0; i < 8; i++) { vh = vh << 8 | h[i]; vl = vl << 8 | h[8 + i]; }
    for (int i = 0; i < 128; i++) {
        if ((x[i / 8] >> (7 - i % 8)) & 1) { zh ^= vh; zl ^= vl; }
        int lsb = (int)(vl & 1);
        vl = vl >> 1 | vh << 63; vh >>= 1;
        if (lsb) vh ^= 0xE100000000000000ULL;
    }
    for (int i = 0; i < 8; i++) { x[i] = (unsigned char)(zh >> (56 - 8 * i)); x[8 + i] = (unsigned char)(zl >> (56 - 8 * i)); }
}
static void to_ghash(unsigned char x[16], const unsigned char h[16], const unsigned char *d, int n)
{
    for (int off = 0; off < n; off += 16) {
        int k = n - off < 16 ? n - off : 16;
        for (int i = 0; i < k; i++) x[i] ^= d[off + i];
        to_gmul(x, h);
    }
}
static void to_gcm_ctr(const to_aes *a, const unsigned char j0[16], const unsigned char *in, int n, unsigned char *out)
{
    unsigned char cb[16], ks[16];
    memcpy(cb, j0, 16);
    for (int off = 0; off < n; off += 16) {
        uint32_t c = (uint32_t)cb[12] << 24 | (uint32_t)cb[13] << 16 | (uint32_t)cb[14] << 8 | cb[15];
        c++; cb[12] = (unsigned char)(c >> 24); cb[13] = (unsigned char)(c >> 16); cb[14] = (unsigned char)(c >> 8); cb[15] = (unsigned char)c;
        to_aes_enc(a, ks, cb);
        int k = n - off < 16 ? n - off : 16;
        for (int i = 0; i < k; i++) out[off + i] = (unsigned char)(in[off + i] ^ ks[i]);
    }
}
static void to_gcm_tag(const to_aes *a, const unsigned char j0[16], const unsigned char *ad, int nad, const unsigned char *ct, int n, unsigned char tag[16])
{
    unsigned char h[16] = { 0 }, x[16] = { 0 }, len[16] = { 0 }, ek[16];
    to_aes_enc(a, h, h);
    if (nad > 0) to_ghash(x, h, ad, nad);
    if (n > 0) to_ghash(x, h, ct, n);
    uint64_t la = (uint64_t)(nad > 0 ? nad : 0) * 8, lc = (uint64_t)(n > 0 ? n : 0) * 8;
    for (int i = 0; i < 8; i++) { len[i] = (unsigned char)(la >> (56 - 8 * i)); len[8 + i] = (unsigned char)(lc >> (56 - 8 * i)); }
    to_ghash(x, h, len, 16);
    to_aes_enc(a, ek, j0);
    for (int i = 0; i < 16; i++) tag[i] = (unsigned char)(x[i] ^ ek[i]);
}
static int own_aes_gcm(int enc, const unsigned char *key, int kl, const unsigned char *iv, const unsigned char *ad, int nad,
                       const unsigned char *in, int n, unsigned char *out, unsigned char *tag)
{
    if (kl != 16 && kl != 24 && kl != 32) return 0;
    to_aes a; to_aes_key(&a, key, kl);
    unsigned char j0[16];
    memcpy(j0, iv, 12); j0[12] = j0[13] = j0[14] = 0; j0[15] = 1;
    if (enc) {
        if (n > 0) to_gcm_ctr(&a, j0, in, n, out);
        to_gcm_tag(&a, j0, ad, nad, out, n, tag);
        return 1;
    }
    unsigned char t[16]; unsigned d = 0;
    to_gcm_tag(&a, j0, ad, nad, in, n, t);
    for (int i = 0; i < 16; i++) d |= (unsigned)(t[i] ^ tag[i]);
    if (d) return 0;
    if (n > 0) to_gcm_ctr(&a, j0, in, n, out);
    return 1;
}
static void own_aes_cbc(int enc, unsigned char *out, const unsigned char *in, int n, const unsigned char *iv, const unsigned char *key, int kl)
{
    if ((kl != 16 && kl != 24 && kl != 32) || n <= 0) return;
    to_aes a; to_aes_key(&a, key, kl);
    unsigned char prev[16], cur[16];
    memcpy(prev, iv, 16);
    for (int off = 0; off + 16 <= n; off += 16) {
        if (enc) {
            for (int i = 0; i < 16; i++) cur[i] = (unsigned char)(in[off + i] ^ prev[i]);
            to_aes_enc(&a, out + off, cur);
            memcpy(prev, out + off, 16);
        } else {
            memcpy(cur, in + off, 16);
            to_aes_dec(&a, out + off, cur);
            for (int i = 0; i < 16; i++) out[off + i] ^= prev[i];
            memcpy(prev, cur, 16);
        }
    }
}
