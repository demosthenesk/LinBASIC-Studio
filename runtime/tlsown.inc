/* tlsown.inc - the primitives of wqweto's mdTlsThunks (VbAsyncSocket's TLS of its own) without OpenSSL (Phase 50):
 * 64-bit Windows runs no x86 thunk and has no libcrypto, and its CNG (Windows 7) has neither X25519 nor
 * ChaCha20-Poly1305. Here: big numbers in Montgomery form (RSA's modular exponentiation, with the CRT when the
 * program gives the primes), the curves secp256r1 / secp384r1 (keys, ECDH, ECDSA, point decompression), X25519
 * (RFC 7748), ChaCha20-Poly1305 (RFC 8439), AES with GCM and CBC. Plain C with no state between calls (but tables
 * made once: AES, the multiples of the generators); the same arguments and results as the thunk's procedures (the
 * comments of mdTlsThunks). Included by tlsthunk.inc (Linux: with VBRT_TLS_OWN=1 instead of OpenSSL, to test it)
 * and by dll.c on 64-bit Windows.
 * Item 24 (speed): words of 64 bits where the compiler has a 128-bit product (gcc, mingw), fixed windows of 4 bits
 * for the exponents and the scalars (the entry taken by scanning the whole table), the generators' multiples
 * precomputed, X25519 in radix 2^51, AES with T-tables, GHASH with 4-bit tables. Not hardened against timing attacks
 * beyond that (the table lookups of AES and the early exits of the point addition remain).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <stdint.h>

/* ---------------------------------------------------------------- big numbers: little-endian words */
#if defined(__SIZEOF_INT128__) && !defined(TO_LIMB32)
typedef uint64_t to_w; typedef unsigned __int128 to_dw;
#define TO_WB 64
#else
typedef uint32_t to_w; typedef uint64_t to_dw;
#define TO_WB 32
#endif
#define TO_WBY (TO_WB / 8)
#define TO_MAXW (4352 / TO_WB)                  /* (4096-bit RSA and a little more: 136 words of 32 bits) */
#define TO_EW (384 / TO_WB)                     /* a coordinate of secp384r1 */
typedef struct { int n; to_w minv; to_w m[TO_MAXW], r2[TO_MAXW], one[TO_MAXW]; } to_mont;
static void to_from_be(to_w *w, int n, const unsigned char *b, int nb)
{
    memset(w, 0, sizeof(to_w) * (size_t)n);
    for (int i = 0; i < nb; i++) { int bit = (nb - 1 - i) * 8; if (bit / TO_WB < n) w[bit / TO_WB] |= (to_w)b[i] << (bit % TO_WB); }
}
static void to_to_be(unsigned char *b, int nb, const to_w *w, int n)
{
    for (int i = 0; i < nb; i++) { int bit = (nb - 1 - i) * 8; b[i] = bit / TO_WB < n ? (unsigned char)(w[bit / TO_WB] >> (bit % TO_WB)) : 0; }
}
static int to_cmp(const to_w *a, const to_w *b, int n)
{
    for (int i = n - 1; i >= 0; i--) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return 0;
}
static int to_iszero(const to_w *a, int n) { to_w o = 0; for (int i = 0; i < n; i++) o |= a[i]; return o == 0; }
static to_w to_add(to_w *r, const to_w *a, const to_w *b, int n)
{
    to_w c = 0;
    for (int i = 0; i < n; i++) { to_w x = a[i], s = x + b[i], c1 = s < x, s2 = s + c; r[i] = s2; c = c1 | (s2 < s); }
    return c;
}
static to_w to_sub(to_w *r, const to_w *a, const to_w *b, int n)
{
    to_w br = 0;
    for (int i = 0; i < n; i++) { to_w x = a[i], y = b[i], d = x - y, b1 = x < y, d2 = d - br; r[i] = d2; br = b1 | (d < br); }
    return br;
}
/* r = a * b / R mod m (CIOS; a < R, b < m) */
static void to_mul(const to_mont *c, to_w *r, const to_w *a, const to_w *b)
{
    int n = c->n;
    to_w t[TO_MAXW + 2];
    memset(t, 0, sizeof(to_w) * (size_t)(n + 2));
    for (int i = 0; i < n; i++) {
        to_dw C = 0; to_w bi = b[i];
        for (int j = 0; j < n; j++) { C += (to_dw)t[j] + (to_dw)a[j] * bi; t[j] = (to_w)C; C >>= TO_WB; }
        C += t[n]; t[n] = (to_w)C; t[n + 1] = (to_w)(C >> TO_WB);
        to_w m = t[0] * c->minv;
        C = (to_dw)t[0] + (to_dw)m * c->m[0]; C >>= TO_WB;
        for (int j = 1; j < n; j++) { C += (to_dw)t[j] + (to_dw)m * c->m[j]; t[j - 1] = (to_w)C; C >>= TO_WB; }
        C += t[n]; t[n - 1] = (to_w)C; C >>= TO_WB;
        t[n] = t[n + 1] + (to_w)C;
    }
    if (t[n] || to_cmp(t, c->m, n) >= 0) to_sub(t, t, c->m, n);
    memcpy(r, t, sizeof(to_w) * (size_t)n);
}
static void to_init(to_mont *c, const to_w *m, int n)     /* (m odd) */
{
    c->n = n; memcpy(c->m, m, sizeof(to_w) * (size_t)n);
    to_w inv = 1;
    for (int i = 0; i < 6; i++) inv *= 2 - m[0] * inv;
    c->minv = (to_w)0 - inv;
    to_w r[TO_MAXW];
    memset(r, 0, sizeof r); r[0] = 1;
    for (int i = 0; i < 2 * TO_WB * n; i++) {   /* 2^(wn) mod m, then 2^(2wn) mod m */
        to_w top = r[n - 1] >> (TO_WB - 1);
        for (int j = n - 1; j > 0; j--) r[j] = (r[j] << 1) | (r[j - 1] >> (TO_WB - 1));
        r[0] <<= 1;
        if (top || to_cmp(r, m, n) >= 0) to_sub(r, r, m, n);
        if (i == TO_WB * n - 1) memcpy(c->one, r, sizeof(to_w) * (size_t)n);
    }
    memcpy(c->r2, r, sizeof(to_w) * (size_t)n);
}
static void to_in(const to_mont *c, to_w *r, const to_w *a) { to_mul(c, r, a, c->r2); }
static void to_out(const to_mont *c, to_w *r, const to_w *a)
{
    to_w one[TO_MAXW]; memset(one, 0, sizeof(to_w) * (size_t)c->n); one[0] = 1;
    to_mul(c, r, a, one);
}
/* r = tab[idx] (cnt entries of n words), reading every entry */
static void to_sel(to_w *r, const to_w *tab, int cnt, int n, unsigned idx)
{
    memset(r, 0, sizeof(to_w) * (size_t)n);
    for (int k = 0; k < cnt; k++) {
        to_w mask = (to_w)0 - (to_w)((unsigned)k == idx);
        for (int j = 0; j < n; j++) r[j] |= tab[(size_t)k * (size_t)n + (size_t)j] & mask;
    }
}
/* the 4 bits of e at bit 4 i (4 divides the size of a word) */
#define TO_NIB(e, i) ((unsigned)((e)[((i) * 4) / TO_WB] >> (((i) * 4) % TO_WB)) & 15u)
/* r = a^e (Montgomery form in and out; e: words), fixed windows of 4 bits from the top set bit */
static void to_pow(const to_mont *c, to_w *r, const to_w *a, const to_w *e, int ne)
{
    int n = c->n;
    to_w tab[16 * TO_MAXW], x[TO_MAXW], t[TO_MAXW];
    memcpy(tab, c->one, sizeof(to_w) * (size_t)n);
    memcpy(tab + n, a, sizeof(to_w) * (size_t)n);
    for (int k = 2; k < 16; k++) to_mul(c, tab + (size_t)k * n, tab + (size_t)(k - 1) * n, a);
    int top = ne * TO_WB - 1;
    while (top >= 0 && !((e[top / TO_WB] >> (top % TO_WB)) & 1)) top--;
    if (top < 0) { memcpy(r, c->one, sizeof(to_w) * (size_t)n); return; }
    int nw = top / 4 + 1;
    to_sel(x, tab, 16, n, TO_NIB(e, nw - 1));
    for (int w = nw - 2; w >= 0; w--) {
        to_mul(c, x, x, x); to_mul(c, x, x, x); to_mul(c, x, x, x); to_mul(c, x, x, x);
        to_sel(t, tab, 16, n, TO_NIB(e, w));
        to_mul(c, x, x, t);
    }
    memcpy(r, x, sizeof(to_w) * (size_t)n);
}
static void to_madd(const to_mont *c, to_w *r, const to_w *a, const to_w *b)
{
    if (to_add(r, a, b, c->n) || to_cmp(r, c->m, c->n) >= 0) to_sub(r, r, c->m, c->n);
}
static void to_msub(const to_mont *c, to_w *r, const to_w *a, const to_w *b)
{
    if (to_sub(r, a, b, c->n)) to_add(r, r, c->m, c->n);
}
/* RsaModExp: out = base ^ exp mod modulus, all nb bytes big-endian */
static int own_modexp(unsigned char *out, const unsigned char *base, const unsigned char *exp, const unsigned char *mod, int nb)
{
    int n32 = (nb + 3) / 4, n = (nb + TO_WBY - 1) / TO_WBY;
    if (n32 < 1 || n32 > 134) return 0;
    to_mont *c = (to_mont *)calloc(1, sizeof *c);
    to_w m[TO_MAXW], b[TO_MAXW], e[TO_MAXW], x[TO_MAXW];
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
/* r = a mod m (a: na words, m: nm words, not 0), shift and subtract without branches on the values */
static void to_rem(to_w *r, const to_w *a, int na, const to_w *m, int nm)
{
    to_w x[TO_MAXW + 1], me[TO_MAXW + 1], d[TO_MAXW + 1];
    memset(x, 0, sizeof x); memcpy(me, m, sizeof(to_w) * (size_t)nm); me[nm] = 0;
    for (int i = na * TO_WB - 1; i >= 0; i--) {
        for (int j = nm; j > 0; j--) x[j] = (x[j] << 1) | (x[j - 1] >> (TO_WB - 1));
        x[0] = (x[0] << 1) | ((a[i / TO_WB] >> (i % TO_WB)) & 1);
        to_w br = to_sub(d, x, me, nm + 1), keep = (to_w)0 - br;   /* (x < 2m: one subtraction) */
        for (int j = 0; j <= nm; j++) x[j] = (x[j] & keep) | (d[j] & ~keep);
    }
    memcpy(r, x, sizeof(to_w) * (size_t)nm);
}
/* r = a b (n words each; r: 2n words) */
static void to_mulfull(to_w *r, const to_w *a, const to_w *b, int n)
{
    memset(r, 0, sizeof(to_w) * (size_t)(2 * n));
    for (int i = 0; i < n; i++) {
        to_dw C = 0;
        for (int j = 0; j < n; j++) { C += (to_dw)r[i + j] + (to_dw)a[j] * b[i]; r[i + j] = (to_w)C; C >>= TO_WB; }
        r[i + n] = (to_w)C;
    }
}
/* RsaCrtModExp: the same result through the primes (p q = modulus, coefficient = q^-1 mod p), each half its own
   exponent d mod (p - 1); anything that does not fit (sizes, p q, the coefficient) goes to own_modexp */
static int own_modexp_crt(unsigned char *out, const unsigned char *base, const unsigned char *exp, const unsigned char *mod,
                          const unsigned char *p1, const unsigned char *p2, const unsigned char *coef, int nb)
{
    int h = nb / 2, n = (nb + TO_WBY - 1) / TO_WBY, nh = (h + TO_WBY - 1) / TO_WBY;
    if (nb < 16 || (nb & 1) || !p1 || !p2 || !coef || (nb + 3) / 4 > 134) return own_modexp(out, base, exp, mod, nb);
    to_mont *cp = (to_mont *)calloc(2, sizeof *cp), *cq = cp + 1;
    if (!cp) return own_modexp(out, base, exp, mod, nb);
    to_w N[TO_MAXW], d[TO_MAXW], c[TO_MAXW], P[TO_MAXW], Q[TO_MAXW], qi[TO_MAXW], pq[TO_MAXW + 2], t[TO_MAXW + 2];
    to_w dp[TO_MAXW], dq[TO_MAXW], m1[TO_MAXW], m2[TO_MAXW], u[TO_MAXW], one[TO_MAXW];
    int ok = 0;
    to_from_be(N, n, mod, nb); to_from_be(d, n, exp, nb); to_from_be(c, n, base, nb);
    to_from_be(P, nh, p1, h); to_from_be(Q, nh, p2, h); to_from_be(qi, nh, coef, h);
    do {
        if (!(P[0] & 1) || !(Q[0] & 1) || !(N[0] & 1) || to_iszero(N, n)) break;
        memset(one, 0, sizeof one); one[0] = 1;
        if (to_cmp(P, one, nh) <= 0 || to_cmp(Q, one, nh) <= 0 || to_cmp(qi, P, nh) >= 0) break;
        to_mulfull(pq, P, Q, nh);               /* p q = N */
        memset(t, 0, sizeof(to_w) * (size_t)(2 * nh)); memcpy(t, N, sizeof(to_w) * (size_t)n);
        if (2 * nh < n || to_cmp(pq, t, 2 * nh)) break;
        to_init(cp, P, nh); to_init(cq, Q, nh);
        to_rem(u, Q, nh, P, nh); to_in(cp, u, u); to_in(cp, m1, qi); to_mul(cp, u, u, m1); to_out(cp, u, u);
        if (to_cmp(u, one, nh)) break;          /* q (q^-1) = 1 mod p */
        memcpy(t, P, sizeof(to_w) * (size_t)nh); t[0] -= 1; to_rem(dp, d, n, t, nh);
        memcpy(t, Q, sizeof(to_w) * (size_t)nh); t[0] -= 1; to_rem(dq, d, n, t, nh);
        if (to_iszero(dp, nh) || to_iszero(dq, nh)) break;
        to_rem(m1, c, n, P, nh); to_in(cp, m1, m1); to_pow(cp, m1, m1, dp, nh); to_out(cp, m1, m1);   /* c^dp mod p */
        to_rem(m2, c, n, Q, nh); to_in(cq, m2, m2); to_pow(cq, m2, m2, dq, nh); to_out(cq, m2, m2);   /* c^dq mod q */
        to_rem(u, m2, nh, P, nh); to_msub(cp, u, m1, u);                    /* m1 - m2 mod p */
        to_in(cp, t, qi); to_mul(cp, u, t, u);                              /* h = q^-1 (m1 - m2) mod p */
        to_mulfull(pq, u, Q, nh);                                           /* m2 + h q */
        memset(t, 0, sizeof(to_w) * (size_t)(2 * nh)); memcpy(t, m2, sizeof(to_w) * (size_t)nh);
        to_add(pq, pq, t, 2 * nh);
        to_to_be(out, nb, pq, 2 * nh);
        ok = 1;
    } while (0);
    free(cp);
    return ok ? 1 : own_modexp(out, base, exp, mod, nb);
}

/* ---------------------------------------------------------------- secp256r1 / secp384r1 (a = -3), Jacobian points */
typedef struct { int ks, n; to_mont p, q; to_w b[TO_EW], gx[TO_EW], gy[TO_EW]; } to_curve;   /* (p: the field, q: the order) */
typedef struct { to_w x[TO_EW], y[TO_EW], z[TO_EW]; } to_pt;  /* (Montgomery form; z = 0: infinity) */
static void to_hex(to_w *w, int n, const char *h)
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
    int n = ks / TO_WBY; to_w t[TO_EW];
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
    to_w d[TO_EW], g[TO_EW], be[TO_EW], al[TO_EW], t1[TO_EW], t2[TO_EW], x3[TO_EW], y3[TO_EW], z3[TO_EW];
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
    to_w z1z1[TO_EW], z2z2[TO_EW], u1[TO_EW], u2[TO_EW], s1[TO_EW], s2[TO_EW], h[TO_EW], i[TO_EW], j[TO_EW], rr[TO_EW], v[TO_EW], t[TO_EW];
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
/* r = tab[idx] of 16 points, reading all of them */
static void to_selpt(to_pt *r, const to_pt *tab, unsigned idx)
{
    to_sel((to_w *)r, (const to_w *)tab, 16, (int)(sizeof(to_pt) / sizeof(to_w)), idx);
}
/* r = k P (k: words, below the order): fixed windows of 4 bits */
static void to_smul(const to_curve *c, to_pt *r, const to_w *k, const to_pt *a)
{
    to_pt tab[16], acc, t;
    memset(&tab[0], 0, sizeof tab[0]); tab[1] = *a;
    for (int i = 2; i < 16; i++) { if (i & 1) to_padd(c, &tab[i], &tab[i - 1], a); else to_dbl(c, &tab[i], &tab[i / 2]); }
    int nw = c->n * TO_WB / 4;
    to_selpt(&acc, tab, TO_NIB(k, nw - 1));
    for (int w = nw - 2; w >= 0; w--) {
        to_dbl(c, &acc, &acc); to_dbl(c, &acc, &acc); to_dbl(c, &acc, &acc); to_dbl(c, &acc, &acc);
        to_selpt(&t, tab, TO_NIB(k, w));
        to_padd(c, &acc, &acc, &t);
    }
    *r = acc;
}
static void to_gen(const to_curve *c, to_pt *g)
{
    memcpy(g->x, c->gx, sizeof g->x); memcpy(g->y, c->gy, sizeof g->y); memcpy(g->z, c->p.one, sizeof g->z);
}
/* the generator's multiples d 16^j G (d 0..15) of each window j, made once */
static const to_pt *to_gtab(const to_curve *c)
{
    static to_pt *t256, *t384;
    to_pt **pp = c->ks == 32 ? &t256 : &t384;
    if (*pp) return *pp;
    int nw = c->n * TO_WB / 4;
    to_pt *t = (to_pt *)calloc((size_t)nw * 16, sizeof *t), base;
    if (!t) return 0;
    to_gen(c, &base);
    for (int j = 0; j < nw; j++) {
        to_pt *row = t + 16 * j;
        row[1] = base;
        for (int i = 2; i < 16; i++) to_padd(c, &row[i], &row[i - 1], &base);
        to_dbl(c, &base, &row[8]);              /* 16 times this window's base */
    }
    *pp = t;
    return t;
}
/* r = k G */
static void to_gsmul(const to_curve *c, to_pt *r, const to_w *k)
{
    const to_pt *tab = to_gtab(c);
    if (!tab) { to_pt g; to_gen(c, &g); to_smul(c, r, k, &g); return; }
    int nw = c->n * TO_WB / 4;
    to_pt acc, t;
    to_selpt(&acc, tab, TO_NIB(k, 0));
    for (int j = 1; j < nw; j++) { to_selpt(&t, tab + 16 * j, TO_NIB(k, j)); to_padd(c, &acc, &acc, &t); }
    *r = acc;
}
/* the affine x and y (normal form); 0 at infinity */
static int to_affine(const to_curve *c, const to_pt *a, to_w *x, to_w *y)
{
    const to_mont *p = &c->p; int n = c->n;
    if (to_iszero(a->z, n)) return 0;
    to_w e[TO_EW], zi[TO_EW], z2[TO_EW], two[TO_EW] = { 2 };
    to_sub(e, p->m, two, n);
    to_pow(p, zi, a->z, e, n);
    to_mul(p, z2, zi, zi);
    to_mul(p, x, a->x, z2); to_out(p, x, x);
    if (y) { to_mul(p, z2, z2, zi); to_mul(p, y, a->y, z2); to_out(p, y, y); }
    return 1;
}
/* y^2 = x^3 - 3x + b (Montgomery form) */
static void to_rhs(const to_curve *c, to_w *r, const to_w *x)
{
    const to_mont *p = &c->p;
    to_w t[TO_EW];
    to_mul(p, t, x, x); to_mul(p, t, t, x);
    to_msub(p, t, t, x); to_msub(p, t, t, x); to_msub(p, t, t, x);
    to_madd(p, r, t, c->b);
}
/* a public key (04 x y, or 02 / 03 x) as a point; 0 when it is not on the curve */
static int to_pub(const to_curve *c, const unsigned char *pub, to_pt *a)
{
    const to_mont *p = &c->p; int n = c->n, ks = c->ks;
    to_w x[TO_EW], y[TO_EW], r[TO_EW], y2[TO_EW];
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
        to_w e[TO_EW], one[TO_EW] = { 1 };
        to_add(e, p->m, one, n);
        for (int i = 0; i < n; i++) e[i] = (e[i] >> 2) | (i + 1 < n ? e[i + 1] << (TO_WB - 2) : 0);
        to_pow(p, y, r, e, n);
        to_w yn[TO_EW]; to_out(p, yn, y);
        if ((yn[0] & 1) != (to_w)(pub[0] & 1)) { to_w z[TO_EW] = { 0 }; to_msub(p, y, z, y); }
    }
    to_mul(p, y2, y, y);
    if (to_cmp(y2, r, n)) return 0;
    memcpy(a->x, x, sizeof a->x); memcpy(a->y, y, sizeof a->y); memcpy(a->z, p->one, sizeof a->z);
    return 1;
}
/* a scalar of ks bytes as words, 1 when it is in [1, order) */
static int to_scalar(const to_curve *c, to_w *k, const unsigned char *b)
{
    to_from_be(k, c->n, b, c->ks);
    return !to_iszero(k, c->n) && to_cmp(k, c->q.m, c->n) < 0;
}
static void to_put_pt(const to_curve *c, unsigned char *out, const to_w *x, const to_w *y)
{
    out[0] = 4; to_to_be(out + 1, c->ks, x, c->n); to_to_be(out + 1 + c->ks, c->ks, y, c->n);
}
static int own_ec_make_key(int ks, unsigned char *pub, const unsigned char *priv)
{
    const to_curve *c = to_curve_of(ks);
    to_w k[TO_EW], x[TO_EW], y[TO_EW]; to_pt r;
    if (!to_scalar(c, k, priv)) return 0;
    to_gsmul(c, &r, k);
    if (!to_affine(c, &r, x, y)) return 0;
    to_put_pt(c, pub, x, y);
    return 1;
}
static int own_ec_shared(int ks, const unsigned char *pub, const unsigned char *priv, unsigned char *out)
{
    const to_curve *c = to_curve_of(ks);
    to_w k[TO_EW], x[TO_EW]; to_pt q, r;
    if (!to_scalar(c, k, priv) || !to_pub(c, pub, &q)) return 0;
    to_smul(c, &r, k, &q);
    if (!to_affine(c, &r, x, 0)) return 0;
    to_to_be(out, ks, x, c->n);
    return 1;
}
static int own_ec_uncompress(int ks, const unsigned char *pub, unsigned char *out)
{
    const to_curve *c = to_curve_of(ks);
    to_pt q; to_w x[TO_EW], y[TO_EW];
    if (!to_pub(c, pub, &q)) return 0;
    to_out(&c->p, x, q.x); to_out(&c->p, y, q.y);
    to_put_pt(c, out, x, y);
    return 1;
}
/* x mod the order (x < p < 2 order) */
static void to_modq(const to_curve *c, to_w *x) { if (to_cmp(x, c->q.m, c->n) >= 0) to_sub(x, x, c->q.m, c->n); }
static void to_qinv(const to_curve *c, to_w *r, const to_w *a)   /* (Montgomery form mod the order) */
{
    to_w e[TO_EW], two[TO_EW] = { 2 };
    to_sub(e, c->q.m, two, c->n);
    to_pow(&c->q, r, a, e, c->n);
}
/* ECDSA with the random number the program gives: r = (k G).x mod q, s = (e + r d) / k mod q */
static int own_ec_sign(int ks, const unsigned char *priv, const unsigned char *hash, const unsigned char *rnd, unsigned char *sig)
{
    const to_curve *c = to_curve_of(ks); const to_mont *q = &c->q; int n = c->n;
    to_w d[TO_EW], k[TO_EW], e[TO_EW], rx[TO_EW], s[TO_EW], t[TO_EW]; to_pt R;
    if (!to_scalar(c, d, priv)) return 0;
    to_from_be(k, n, rnd, ks); to_modq(c, k);
    if (to_iszero(k, n)) return 0;
    to_gsmul(c, &R, k);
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
    to_w r[TO_EW], s[TO_EW], e[TO_EW], w[TO_EW], u1[TO_EW], u2[TO_EW], x[TO_EW]; to_pt Q, a, b;
    if (!to_pub(c, pub, &Q) || !to_scalar(c, r, sig) || !to_scalar(c, s, sig + ks)) return 0;
    to_from_be(e, n, hash, ks); to_modq(c, e);
    to_in(q, s, s); to_qinv(c, w, s);
    to_in(q, u1, e); to_mul(q, u1, u1, w); to_out(q, u1, u1);
    to_in(q, u2, r); to_mul(q, u2, u2, w); to_out(q, u2, u2);
    to_gsmul(c, &a, u1); to_smul(c, &b, u2, &Q); to_padd(c, &a, &a, &b);
    if (!to_affine(c, &a, x, 0)) return 0;
    to_modq(c, x);
    return !to_cmp(x, r, n);
}

/* ---------------------------------------------------------------- X25519 (RFC 7748) */
#if TO_WB == 64
/* the field 2^255 - 19 in five words of 51 bits (curve25519-donna-c64's arithmetic) */
typedef uint64_t to_fe[5];
#define TO_M51 0x7ffffffffffffULL
static uint64_t to_le64(const unsigned char *p) { uint64_t v = 0; for (int i = 7; i >= 0; i--) v = v << 8 | p[i]; return v; }
static void to_fe_load(to_fe h, const unsigned char *s)       /* (bit 255 already 0) */
{
    uint64_t a0 = to_le64(s), a1 = to_le64(s + 8), a2 = to_le64(s + 16), a3 = to_le64(s + 24);
    h[0] = a0 & TO_M51; h[1] = (a0 >> 51 | a1 << 13) & TO_M51; h[2] = (a1 >> 38 | a2 << 26) & TO_M51;
    h[3] = (a2 >> 25 | a3 << 39) & TO_M51; h[4] = (a3 >> 12) & TO_M51;
}
static void to_fe_mul(to_fe o, const to_fe a, const to_fe b)
{
    uint64_t r0 = b[0], r1 = b[1], r2 = b[2], r3 = b[3], r4 = b[4], s0 = a[0], s1 = a[1], s2 = a[2], s3 = a[3], s4 = a[4], c;
    to_dw t0, t1, t2, t3, t4;
    t0 = (to_dw)r0 * s0;
    t1 = (to_dw)r0 * s1 + (to_dw)r1 * s0;
    t2 = (to_dw)r0 * s2 + (to_dw)r2 * s0 + (to_dw)r1 * s1;
    t3 = (to_dw)r0 * s3 + (to_dw)r3 * s0 + (to_dw)r1 * s2 + (to_dw)r2 * s1;
    t4 = (to_dw)r0 * s4 + (to_dw)r4 * s0 + (to_dw)r3 * s1 + (to_dw)r1 * s3 + (to_dw)r2 * s2;
    r4 *= 19; r1 *= 19; r2 *= 19; r3 *= 19;
    t0 += (to_dw)r4 * s1 + (to_dw)r1 * s4 + (to_dw)r2 * s3 + (to_dw)r3 * s2;
    t1 += (to_dw)r4 * s2 + (to_dw)r2 * s4 + (to_dw)r3 * s3;
    t2 += (to_dw)r4 * s3 + (to_dw)r3 * s4;
    t3 += (to_dw)r4 * s4;
    r0 = (uint64_t)t0 & TO_M51; c = (uint64_t)(t0 >> 51);
    t1 += c; r1 = (uint64_t)t1 & TO_M51; c = (uint64_t)(t1 >> 51);
    t2 += c; r2 = (uint64_t)t2 & TO_M51; c = (uint64_t)(t2 >> 51);
    t3 += c; r3 = (uint64_t)t3 & TO_M51; c = (uint64_t)(t3 >> 51);
    t4 += c; r4 = (uint64_t)t4 & TO_M51; c = (uint64_t)(t4 >> 51);
    r0 += c * 19; c = r0 >> 51; r0 &= TO_M51; r1 += c;
    o[0] = r0; o[1] = r1; o[2] = r2; o[3] = r3; o[4] = r4;
}
static void to_fe_add(to_fe o, const to_fe a, const to_fe b) { for (int i = 0; i < 5; i++) o[i] = a[i] + b[i]; }
static void to_fe_sub(to_fe o, const to_fe a, const to_fe b)  /* (+ 2p) */
{
    o[0] = a[0] + 0xfffffffffffdaULL - b[0];
    for (int i = 1; i < 5; i++) o[i] = a[i] + 0xffffffffffffeULL - b[i];
}
static void to_fe_sqn(to_fe o, const to_fe a, int k) { to_fe_mul(o, a, a); while (--k > 0) to_fe_mul(o, o, o); }
static void to_fe_inv(to_fe o, const to_fe z)               /* z^(p - 2) */
{
    to_fe z2, z9, z11, a, b, c, t;
    to_fe_mul(z2, z, z); to_fe_sqn(t, z2, 2); to_fe_mul(z9, t, z); to_fe_mul(z11, z9, z2);
    to_fe_mul(t, z11, z11); to_fe_mul(a, t, z9);                    /* 2^5 - 1 */
    to_fe_sqn(t, a, 5); to_fe_mul(b, t, a);                         /* 2^10 - 1 */
    to_fe_sqn(t, b, 10); to_fe_mul(c, t, b);                        /* 2^20 - 1 */
    to_fe_sqn(t, c, 20); to_fe_mul(t, t, c);                        /* 2^40 - 1 */
    to_fe_sqn(t, t, 10); to_fe_mul(a, t, b);                        /* 2^50 - 1 */
    to_fe_sqn(t, a, 50); to_fe_mul(b, t, a);                        /* 2^100 - 1 */
    to_fe_sqn(t, b, 100); to_fe_mul(t, t, b);                       /* 2^200 - 1 */
    to_fe_sqn(t, t, 50); to_fe_mul(t, t, a);                        /* 2^250 - 1 */
    to_fe_sqn(t, t, 5); to_fe_mul(o, t, z11);                       /* 2^255 - 21 */
}
static void to_fe_store(unsigned char *s, const to_fe in)     /* the canonical value */
{
    uint64_t t[5]; memcpy(t, in, sizeof t);
#define TO_FC() t[1] += t[0] >> 51; t[0] &= TO_M51; t[2] += t[1] >> 51; t[1] &= TO_M51; t[3] += t[2] >> 51; t[2] &= TO_M51; t[4] += t[3] >> 51; t[3] &= TO_M51
#define TO_FCF() TO_FC(); t[0] += 19 * (t[4] >> 51); t[4] &= TO_M51
    TO_FCF(); TO_FCF();
    t[0] += 19; TO_FCF();
    t[0] += 0x8000000000000ULL - 19;
    for (int i = 1; i < 5; i++) t[i] += 0x8000000000000ULL - 1;
    TO_FC(); t[4] &= TO_M51;
#undef TO_FC
#undef TO_FCF
    uint64_t w[4] = { t[0] | t[1] << 51, t[1] >> 13 | t[2] << 38, t[2] >> 26 | t[3] << 25, t[3] >> 39 | t[4] << 12 };
    for (int i = 0; i < 32; i++) s[i] = (unsigned char)(w[i / 8] >> (8 * (i % 8)));
}
static int own_x25519(unsigned char *out, const unsigned char *scalar, const unsigned char *point)
{
    unsigned char k[32], u[32];
    memcpy(k, scalar, 32); k[0] &= 248; k[31] &= 127; k[31] |= 64;
    if (point) memcpy(u, point, 32); else { memset(u, 0, 32); u[0] = 9; }
    u[31] &= 127;
    to_fe x1, x2 = { 1 }, z2 = { 0 }, x3, z3 = { 1 }, A, AA, B, BB, E, C, D, DA, CB, t, a24 = { 121665 };
    to_fe_load(x1, u); memcpy(x3, x1, sizeof x3);
    uint64_t swap = 0;
    for (int i = 254; i >= 0; i--) {
        uint64_t bit = (k[i / 8] >> (i % 8)) & 1, mask;
        swap ^= bit; mask = 0 - swap;
        for (int j = 0; j < 5; j++) {
            uint64_t v = mask & (x2[j] ^ x3[j]); x2[j] ^= v; x3[j] ^= v;
            v = mask & (z2[j] ^ z3[j]); z2[j] ^= v; z3[j] ^= v;
        }
        swap = bit;
        to_fe_add(A, x2, z2); to_fe_mul(AA, A, A);
        to_fe_sub(B, x2, z2); to_fe_mul(BB, B, B);
        to_fe_sub(E, AA, BB);
        to_fe_add(C, x3, z3); to_fe_sub(D, x3, z3);
        to_fe_mul(DA, D, A); to_fe_mul(CB, C, B);
        to_fe_add(t, DA, CB); to_fe_mul(x3, t, t);
        to_fe_sub(t, DA, CB); to_fe_mul(t, t, t); to_fe_mul(z3, x1, t);
        to_fe_mul(x2, AA, BB);
        to_fe_mul(t, a24, E); to_fe_add(t, t, AA); to_fe_mul(z2, E, t);
    }
    {
        uint64_t mask = 0 - swap;
        for (int j = 0; j < 5; j++) {
            uint64_t v = mask & (x2[j] ^ x3[j]); x2[j] ^= v; x3[j] ^= v;
            v = mask & (z2[j] ^ z3[j]); z2[j] ^= v; z3[j] ^= v;
        }
    }
    to_fe_inv(t, z2); to_fe_mul(x2, x2, t);
    to_fe_store(out, x2);
    unsigned any = 0;
    for (int i = 0; i < 32; i++) any |= out[i];
    return any != 0;                            /* (an all-zero secret: a point of small order, refused as OpenSSL) */
}
#else
static int own_x25519(unsigned char *out, const unsigned char *scalar, const unsigned char *point)
{
    static to_mont p; static int done; static to_w a24[8];
    int n = 256 / TO_WB;
    if (!done) {
        to_w m[8]; memset(m, 0xFF, sizeof m); m[0] = (to_w)0xFFFFFFED; m[n - 1] = (to_w)0x7FFFFFFF;
        to_init(&p, m, n);
        memset(a24, 0, sizeof a24); a24[0] = 121665; to_in(&p, a24, a24);
        done = 1;
    }
    unsigned char k[32], u[32];
    memcpy(k, scalar, 32); k[0] &= 248; k[31] &= 127; k[31] |= 64;
    if (point) memcpy(u, point, 32); else { memset(u, 0, 32); u[0] = 9; }
    u[31] &= 127;
    to_w x1[8], x2[8], z2[8], x3[8], z3[8], A[8], AA[8], B[8], BB[8], E[8], C[8], D[8], DA[8], CB[8], t[8];
    for (int i = 0; i < 8; i++) x1[i] = (to_w)u[4 * i] | (to_w)u[4 * i + 1] << 8 | (to_w)u[4 * i + 2] << 16 | (to_w)u[4 * i + 3] << 24;
    if (to_cmp(x1, p.m, 8) >= 0) to_sub(x1, x1, p.m, 8);
    to_in(&p, x1, x1);
    memcpy(x2, p.one, sizeof x2); memset(z2, 0, sizeof z2); memcpy(x3, x1, sizeof x3); memcpy(z3, p.one, sizeof z3);
    to_w swap = 0;
    for (int i = 254; i >= 0; i--) {
        to_w bit = (k[i / 8] >> (i % 8)) & 1, mask;
        swap ^= bit; mask = (to_w)0 - swap;
        for (int j = 0; j < 8; j++) {
            to_w v = mask & (x2[j] ^ x3[j]); x2[j] ^= v; x3[j] ^= v;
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
        to_w mask = (to_w)0 - swap;
        for (int j = 0; j < 8; j++) {
            to_w v = mask & (x2[j] ^ x3[j]); x2[j] ^= v; x3[j] ^= v;
            v = mask & (z2[j] ^ z3[j]); z2[j] ^= v; z3[j] ^= v;
        }
    }
    to_w e[8], two[8] = { 2 };
    to_sub(e, p.m, two, 8);
    to_pow(&p, t, z2, e, 8); to_mul(&p, x2, x2, t); to_out(&p, x2, x2);
    uint32_t any = 0;
    for (int i = 0; i < 32; i++) { out[i] = (unsigned char)(x2[i / 4] >> (8 * (i % 4))); any |= out[i]; }
    return any != 0;                            /* (an all-zero secret: a point of small order, refused as OpenSSL) */
}
#endif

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

/* ---------------------------------------------------------------- AES (FIPS-197) with T-tables, GCM, CBC */
static unsigned char to_sbox[256], to_isbox[256];
static uint32_t to_te[4][256], to_td[4][256];
static unsigned char to_xt(unsigned char a) { return (unsigned char)((a << 1) ^ (a & 0x80 ? 0x1B : 0)); }
static unsigned char to_gm(unsigned char a, unsigned char b)
{
    unsigned char r = 0;
    while (b) { if (b & 1) r ^= a; a = to_xt(a); b >>= 1; }
    return r;
}
#define TO_ROR32(v, n) (((v) >> (n)) | ((v) << (32 - (n))))
static void to_aes_tables(void)
{
    static volatile int done;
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
    for (int i = 0; i < 256; i++) {
        unsigned char s = to_sbox[i], v = to_isbox[i];
        uint32_t e = (uint32_t)to_gm(s, 2) << 24 | (uint32_t)s << 16 | (uint32_t)s << 8 | to_gm(s, 3);
        uint32_t d = (uint32_t)to_gm(v, 14) << 24 | (uint32_t)to_gm(v, 9) << 16 | (uint32_t)to_gm(v, 13) << 8 | to_gm(v, 11);
        to_te[0][i] = e; to_te[1][i] = TO_ROR32(e, 8); to_te[2][i] = TO_ROR32(e, 16); to_te[3][i] = TO_ROR32(e, 24);
        to_td[0][i] = d; to_td[1][i] = TO_ROR32(d, 8); to_td[2][i] = TO_ROR32(d, 16); to_td[3][i] = TO_ROR32(d, 24);
    }
    done = 1;
}
typedef struct { int nr; uint32_t ek[60], dk[60]; } to_aes;
static uint32_t to_be32(const unsigned char *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static void to_stbe32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v; }
static void to_aes_key(to_aes *a, const unsigned char *key, int kl, int dec)
{
    to_aes_tables();
    int nk = kl / 4; a->nr = nk + 6;
    int words = 4 * (a->nr + 1);
    unsigned char rc = 1;
    for (int i = 0; i < nk; i++) a->ek[i] = to_be32(key + 4 * i);
    for (int i = nk; i < words; i++) {
        uint32_t t = a->ek[i - 1];
        if (i % nk == 0) {
            t = (uint32_t)to_sbox[(t >> 16) & 255] << 24 | (uint32_t)to_sbox[(t >> 8) & 255] << 16 | (uint32_t)to_sbox[t & 255] << 8 | to_sbox[t >> 24];
            t ^= (uint32_t)rc << 24; rc = to_xt(rc);
        } else if (nk > 6 && i % nk == 4)
            t = (uint32_t)to_sbox[t >> 24] << 24 | (uint32_t)to_sbox[(t >> 16) & 255] << 16 | (uint32_t)to_sbox[(t >> 8) & 255] << 8 | to_sbox[t & 255];
        a->ek[i] = a->ek[i - nk] ^ t;
    }
    if (!dec) return;
    for (int r = 0; r <= a->nr; r++)            /* the equivalent inverse cipher's keys */
        for (int j = 0; j < 4; j++) {
            uint32_t w = a->ek[4 * (a->nr - r) + j];
            if (r > 0 && r < a->nr)
                w = to_td[0][to_sbox[w >> 24]] ^ to_td[1][to_sbox[(w >> 16) & 255]] ^ to_td[2][to_sbox[(w >> 8) & 255]] ^ to_td[3][to_sbox[w & 255]];
            a->dk[4 * r + j] = w;
        }
}
static void to_aes_enc(const to_aes *a, unsigned char *out, const unsigned char *in)
{
    const uint32_t *rk = a->ek;
    uint32_t s0 = to_be32(in) ^ rk[0], s1 = to_be32(in + 4) ^ rk[1], s2 = to_be32(in + 8) ^ rk[2], s3 = to_be32(in + 12) ^ rk[3], t0, t1, t2, t3;
    for (int r = 1; r < a->nr; r++) {
        rk += 4;
        t0 = to_te[0][s0 >> 24] ^ to_te[1][(s1 >> 16) & 255] ^ to_te[2][(s2 >> 8) & 255] ^ to_te[3][s3 & 255] ^ rk[0];
        t1 = to_te[0][s1 >> 24] ^ to_te[1][(s2 >> 16) & 255] ^ to_te[2][(s3 >> 8) & 255] ^ to_te[3][s0 & 255] ^ rk[1];
        t2 = to_te[0][s2 >> 24] ^ to_te[1][(s3 >> 16) & 255] ^ to_te[2][(s0 >> 8) & 255] ^ to_te[3][s1 & 255] ^ rk[2];
        t3 = to_te[0][s3 >> 24] ^ to_te[1][(s0 >> 16) & 255] ^ to_te[2][(s1 >> 8) & 255] ^ to_te[3][s2 & 255] ^ rk[3];
        s0 = t0; s1 = t1; s2 = t2; s3 = t3;
    }
    rk += 4;
#define TO_SB(a, b, c, d) ((uint32_t)to_sbox[(a) >> 24] << 24 | (uint32_t)to_sbox[((b) >> 16) & 255] << 16 | (uint32_t)to_sbox[((c) >> 8) & 255] << 8 | to_sbox[(d) & 255])
    to_stbe32(out, TO_SB(s0, s1, s2, s3) ^ rk[0]); to_stbe32(out + 4, TO_SB(s1, s2, s3, s0) ^ rk[1]);
    to_stbe32(out + 8, TO_SB(s2, s3, s0, s1) ^ rk[2]); to_stbe32(out + 12, TO_SB(s3, s0, s1, s2) ^ rk[3]);
#undef TO_SB
}
static void to_aes_dec(const to_aes *a, unsigned char *out, const unsigned char *in)
{
    const uint32_t *rk = a->dk;
    uint32_t s0 = to_be32(in) ^ rk[0], s1 = to_be32(in + 4) ^ rk[1], s2 = to_be32(in + 8) ^ rk[2], s3 = to_be32(in + 12) ^ rk[3], t0, t1, t2, t3;
    for (int r = 1; r < a->nr; r++) {
        rk += 4;
        t0 = to_td[0][s0 >> 24] ^ to_td[1][(s3 >> 16) & 255] ^ to_td[2][(s2 >> 8) & 255] ^ to_td[3][s1 & 255] ^ rk[0];
        t1 = to_td[0][s1 >> 24] ^ to_td[1][(s0 >> 16) & 255] ^ to_td[2][(s3 >> 8) & 255] ^ to_td[3][s2 & 255] ^ rk[1];
        t2 = to_td[0][s2 >> 24] ^ to_td[1][(s1 >> 16) & 255] ^ to_td[2][(s0 >> 8) & 255] ^ to_td[3][s3 & 255] ^ rk[2];
        t3 = to_td[0][s3 >> 24] ^ to_td[1][(s2 >> 16) & 255] ^ to_td[2][(s1 >> 8) & 255] ^ to_td[3][s0 & 255] ^ rk[3];
        s0 = t0; s1 = t1; s2 = t2; s3 = t3;
    }
    rk += 4;
#define TO_ISB(a, b, c, d) ((uint32_t)to_isbox[(a) >> 24] << 24 | (uint32_t)to_isbox[((b) >> 16) & 255] << 16 | (uint32_t)to_isbox[((c) >> 8) & 255] << 8 | to_isbox[(d) & 255])
    to_stbe32(out, TO_ISB(s0, s3, s2, s1) ^ rk[0]); to_stbe32(out + 4, TO_ISB(s1, s0, s3, s2) ^ rk[1]);
    to_stbe32(out + 8, TO_ISB(s2, s1, s0, s3) ^ rk[2]); to_stbe32(out + 12, TO_ISB(s3, s2, s1, s0) ^ rk[3]);
#undef TO_ISB
}
/* GHASH with the 4-bit tables of H (Shoup): x = (x ^ block) * H in GF(2^128) */
typedef struct { uint64_t hh[16], hl[16]; } to_ghk;
static void to_ghash_key(to_ghk *g, const unsigned char h[16])
{
    uint64_t vh = 0, vl = 0;
    for (int i = 0; i < 8; i++) { vh = vh << 8 | h[i]; vl = vl << 8 | h[8 + i]; }
    g->hh[0] = g->hl[0] = 0; g->hh[8] = vh; g->hl[8] = vl;
    for (int i = 4; i > 0; i >>= 1) {
        uint64_t t = (vl & 1) * 0xe1000000ULL;
        vl = (vh << 63) | (vl >> 1); vh = (vh >> 1) ^ (t << 32);
        g->hh[i] = vh; g->hl[i] = vl;
    }
    for (int i = 2; i <= 8; i *= 2)
        for (int j = 1; j < i; j++) { g->hh[i + j] = g->hh[i] ^ g->hh[j]; g->hl[i + j] = g->hl[i] ^ g->hl[j]; }
}
static void to_gmul4(const to_ghk *g, unsigned char x[16])
{
    static const uint64_t last4[16] = { 0x0000, 0x1c20, 0x3840, 0x2460, 0x7080, 0x6ca0, 0x48c0, 0x54e0,
                                        0xe100, 0xfd20, 0xd940, 0xc560, 0x9180, 0x8da0, 0xa9c0, 0xb5e0 };
    unsigned lo = x[15] & 15, hi, rem;
    uint64_t zh = g->hh[lo], zl = g->hl[lo];
    for (int i = 15; i >= 0; i--) {
        lo = x[i] & 15; hi = (x[i] >> 4) & 15;
        if (i != 15) {
            rem = (unsigned)(zl & 15); zl = (zh << 60) | (zl >> 4); zh >>= 4; zh ^= last4[rem] << 48;
            zh ^= g->hh[lo]; zl ^= g->hl[lo];
        }
        rem = (unsigned)(zl & 15); zl = (zh << 60) | (zl >> 4); zh >>= 4; zh ^= last4[rem] << 48;
        zh ^= g->hh[hi]; zl ^= g->hl[hi];
    }
    for (int i = 0; i < 8; i++) { x[i] = (unsigned char)(zh >> (56 - 8 * i)); x[8 + i] = (unsigned char)(zl >> (56 - 8 * i)); }
}
static void to_ghash(unsigned char x[16], const to_ghk *g, const unsigned char *d, int n)
{
    for (int off = 0; off < n; off += 16) {
        int k = n - off < 16 ? n - off : 16;
        for (int i = 0; i < k; i++) x[i] ^= d[off + i];
        to_gmul4(g, x);
    }
}
static void to_gcm_ctr(const to_aes *a, const unsigned char j0[16], const unsigned char *in, int n, unsigned char *out)
{
    unsigned char cb[16], ks[16];
    memcpy(cb, j0, 16);
    uint32_t c = to_be32(cb + 12);
    for (int off = 0; off < n; off += 16) {
        c++; to_stbe32(cb + 12, c);
        to_aes_enc(a, ks, cb);
        int k = n - off < 16 ? n - off : 16;
        for (int i = 0; i < k; i++) out[off + i] = (unsigned char)(in[off + i] ^ ks[i]);
    }
}
static void to_gcm_tag(const to_aes *a, const unsigned char j0[16], const unsigned char *ad, int nad, const unsigned char *ct, int n, unsigned char tag[16])
{
    unsigned char h[16] = { 0 }, x[16] = { 0 }, len[16] = { 0 }, ek[16];
    to_ghk g;
    to_aes_enc(a, h, h);
    to_ghash_key(&g, h);
    if (nad > 0) to_ghash(x, &g, ad, nad);
    if (n > 0) to_ghash(x, &g, ct, n);
    uint64_t la = (uint64_t)(nad > 0 ? nad : 0) * 8, lc = (uint64_t)(n > 0 ? n : 0) * 8;
    for (int i = 0; i < 8; i++) { len[i] = (unsigned char)(la >> (56 - 8 * i)); len[8 + i] = (unsigned char)(lc >> (56 - 8 * i)); }
    to_ghash(x, &g, len, 16);
    to_aes_enc(a, ek, j0);
    for (int i = 0; i < 16; i++) tag[i] = (unsigned char)(x[i] ^ ek[i]);
}
static int own_aes_gcm(int enc, const unsigned char *key, int kl, const unsigned char *iv, const unsigned char *ad, int nad,
                       const unsigned char *in, int n, unsigned char *out, unsigned char *tag)
{
    if (kl != 16 && kl != 24 && kl != 32) return 0;
    to_aes a; to_aes_key(&a, key, kl, 0);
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
    to_aes a; to_aes_key(&a, key, kl, !enc);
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
