/* tlsthunk.inc - the x86 thunk of wqweto's mdTlsThunks (VbAsyncSocket's TLS of its own) on Linux (Phase 37; included
 * by winapi.inc after crypt.inc). The program copies the thunk into memory of VirtualAlloc; its first Longs are the
 * offsets of its procedures (UcsThunkPfnIndexEnum: X25519, secp256r1 / secp384r1, SHA-2, ChaCha20-Poly1305, AES-GCM,
 * AES-CBC, RSA), and it calls them through procedures patched into trampolines (cgen tramp_prologue). Here each
 * procedure is done with OpenSSL, with the arguments the thunk's C code takes (the comments of mdTlsThunks).
 * Phase 50: 64-bit Windows too (dll.c includes it with TLS_OWN_ONLY: no OpenSSL there), with the procedures of
 * tlsown.inc; on Linux VBRT_TLS_OWN=1 takes those instead of OpenSSL (to test them: tools/vbtls37.sh).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "tlsown.inc"
#ifdef TLS_OWN_ONLY
#define tls_own() 1
#else
static int tls_own(void)
{
    static int v = -1;
    if (v < 0) { const char *e = getenv("VBRT_TLS_OWN"); v = e && *e && *e != '0'; }
    return v;
}
#endif

/* ---------------------------------------------------------------- SHA-2 with its state in the program's context
   (the context may be copied by the program: all of it is in its 200 bytes - h, the count, the block) */
static const vb_u32 sha256_k[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
    0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
    0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
    0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
static const vb_u64 sha512_k[80] = {
    0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL, 0xe9b5dba58189dbbcULL, 0x3956c25bf348b538ULL,
    0x59f111f1b605d019ULL, 0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL, 0xd807aa98a3030242ULL, 0x12835b0145706fbeULL,
    0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL, 0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL,
    0xc19bf174cf692694ULL, 0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL, 0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL,
    0x2de92c6f592b0275ULL, 0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL, 0x983e5152ee66dfabULL,
    0xa831c66d2db43210ULL, 0xb00327c898fb213fULL, 0xbf597fc7beef0ee4ULL, 0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL,
    0x06ca6351e003826fULL, 0x142929670a0e6e70ULL, 0x27b70a8546d22ffcULL, 0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL,
    0x53380d139d95b3dfULL, 0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL, 0x92722c851482353bULL,
    0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL, 0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL, 0xd192e819d6ef5218ULL,
    0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL, 0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL,
    0x2748774cdf8eeb99ULL, 0x34b0bcb5e19b48a8ULL, 0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL, 0x5b9cca4f7763e373ULL,
    0x682e6ff3d6b2b8a3ULL, 0x748f82ee5defb2fcULL, 0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL,
    0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL, 0xc67178f2e372532bULL, 0xca273eceea26619cULL,
    0xd186b8c721c0c207ULL, 0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL, 0x06f067aa72176fbaULL, 0x0a637dc5a2c898a6ULL,
    0x113f9804bef90daeULL, 0x1b710b35131c471bULL, 0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL,
    0x431d67c49c100d4cULL, 0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL, 0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL };
#define ROR32(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
#define ROR64(x, n) (((x) >> (n)) | ((x) << (64 - (n))))
static void sha256_block(vb_u32 *h, const unsigned char *b)
{
    vb_u32 w[64], a, bb, c, d, e, f, g, hh;
    for (int i = 0; i < 16; i++) w[i] = (vb_u32)b[i * 4] << 24 | (vb_u32)b[i * 4 + 1] << 16 | (vb_u32)b[i * 4 + 2] << 8 | b[i * 4 + 3];
    for (int i = 16; i < 64; i++) {
        vb_u32 s0 = ROR32(w[i - 15], 7) ^ ROR32(w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = ROR32(w[i - 2], 17) ^ ROR32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = h[0]; bb = h[1]; c = h[2]; d = h[3]; e = h[4]; f = h[5]; g = h[6]; hh = h[7];
    for (int i = 0; i < 64; i++) {
        vb_u32 t1 = hh + (ROR32(e, 6) ^ ROR32(e, 11) ^ ROR32(e, 25)) + ((e & f) ^ (~e & g)) + sha256_k[i] + w[i];
        vb_u32 t2 = (ROR32(a, 2) ^ ROR32(a, 13) ^ ROR32(a, 22)) + ((a & bb) ^ (a & c) ^ (bb & c));
        hh = g; g = f; f = e; e = d + t1; d = c; c = bb; bb = a; a = t1 + t2;
    }
    h[0] += a; h[1] += bb; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}
static void sha512_block(vb_u64 *h, const unsigned char *b)
{
    vb_u64 w[80], a, bb, c, d, e, f, g, hh;
    for (int i = 0; i < 16; i++) { w[i] = 0; for (int j = 0; j < 8; j++) w[i] = w[i] << 8 | b[i * 8 + j]; }
    for (int i = 16; i < 80; i++) {
        vb_u64 s0 = ROR64(w[i - 15], 1) ^ ROR64(w[i - 15], 8) ^ (w[i - 15] >> 7), s1 = ROR64(w[i - 2], 19) ^ ROR64(w[i - 2], 61) ^ (w[i - 2] >> 6);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = h[0]; bb = h[1]; c = h[2]; d = h[3]; e = h[4]; f = h[5]; g = h[6]; hh = h[7];
    for (int i = 0; i < 80; i++) {
        vb_u64 t1 = hh + (ROR64(e, 14) ^ ROR64(e, 18) ^ ROR64(e, 41)) + ((e & f) ^ (~e & g)) + sha512_k[i] + w[i];
        vb_u64 t2 = (ROR64(a, 28) ^ ROR64(a, 34) ^ ROR64(a, 39)) + ((a & bb) ^ (a & c) ^ (bb & c));
        hh = g; g = f; f = e; e = d + t1; d = c; c = bb; bb = a; a = t1 + t2;
    }
    h[0] += a; h[1] += bb; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}
/* the context: [0, 64) h (8 x u32 or u64), [64, 72) the count of bytes, [72, 200) the bytes of the block so far */
static void sha2_init(unsigned char *ctx, int bits)
{
    static const vb_u32 i256[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    static const vb_u64 i384[8] = { 0xcbbb9d5dc1059ed8ULL, 0x629a292a367cd507ULL, 0x9159015a3070dd17ULL, 0x152fecd8f70e5939ULL,
                                    0x67332667ffc00b31ULL, 0x8eb44a8768581511ULL, 0xdb0c2e0d64f98fa7ULL, 0x47b5481dbefa4fa4ULL };
    static const vb_u64 i512[8] = { 0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL, 0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
                                    0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL, 0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL };
    memset(ctx, 0, 200);
    if (bits == 256) memcpy(ctx, i256, 32); else memcpy(ctx, bits == 384 ? i384 : i512, 64);
}
static void sha2_update(unsigned char *ctx, int bits, const unsigned char *p, size_t n)
{
    int bs = bits == 256 ? 64 : 128;
    vb_u64 cnt; memcpy(&cnt, ctx + 64, 8);
    while (n) {
        int have = (int)(cnt % (vb_u64)bs), take = bs - have;
        if ((size_t)take > n) take = (int)n;
        memcpy(ctx + 72 + have, p, (size_t)take);
        p += take; n -= (size_t)take; cnt += (vb_u64)take;
        if (have + take == bs) {
            if (bits == 256) { vb_u32 h[8]; memcpy(h, ctx, 32); sha256_block(h, ctx + 72); memcpy(ctx, h, 32); }
            else { vb_u64 h[8]; memcpy(h, ctx, 64); sha512_block(h, ctx + 72); memcpy(ctx, h, 64); }
        }
    }
    memcpy(ctx + 64, &cnt, 8);
}
static void sha2_final(unsigned char *ctx, int bits, unsigned char *out)
{
    int bs = bits == 256 ? 64 : 128, ll = bits == 256 ? 8 : 16;
    vb_u64 cnt; memcpy(&cnt, ctx + 64, 8);
    vb_u64 bitsn = cnt * 8;
    unsigned char pad[256] = { 0x80 };
    int have = (int)(cnt % (vb_u64)bs), np = (have < bs - ll) ? bs - ll - have : 2 * bs - ll - have;
    unsigned char len[16] = { 0 };
    for (int i = 0; i < 8; i++) len[ll - 1 - i] = (unsigned char)(bitsn >> (i * 8));
    sha2_update(ctx, bits, pad, (size_t)np);
    sha2_update(ctx, bits, len, (size_t)ll);
    if (bits == 256) { vb_u32 h[8]; memcpy(h, ctx, 32); for (int i = 0; i < 8; i++) for (int j = 0; j < 4; j++) out[i * 4 + j] = (unsigned char)(h[i] >> (24 - j * 8)); }
    else { vb_u64 h[8]; memcpy(h, ctx, 64); for (int i = 0; i < bits / 64; i++) for (int j = 0; j < 8; j++) out[i * 8 + j] = (unsigned char)(h[i] >> (56 - j * 8)); }
}

#ifndef TLS_OWN_ONLY
/* ---------------------------------------------------------------- the curves */
static int ec_key_of(int nid, const unsigned char *priv, int n, void **key)
{
    void *k = cr_EC_KEY_new_by_curve_name(nid);
    if (!k) return 0;
    void *bn = cr_BN_bin2bn(priv, n, 0), *ctx = cr_BN_CTX_new();
    const void *g = cr_EC_KEY_get0_group(k);
    void *pt = cr_EC_POINT_new(g);
    int ok = cr_EC_KEY_set_private_key(k, bn) == 1 && cr_EC_POINT_mul(g, pt, bn, 0, 0, ctx) == 1 && cr_EC_KEY_set_public_key(k, pt) == 1;
    cr_EC_POINT_free(pt); cr_BN_free(bn); cr_BN_CTX_free(ctx);
    if (!ok) { cr_EC_KEY_free(k); return 0; }
    *key = k;
    return 1;
}
static void *ec_point_of(const void *g, const unsigned char *pub, int n)
{
    void *pt = cr_EC_POINT_new(g), *ctx = cr_BN_CTX_new();
    int ok = cr_EC_POINT_oct2point(g, pt, pub, (size_t)n, ctx) == 1;
    cr_BN_CTX_free(ctx);
    if (!ok) { cr_EC_POINT_free(pt); return 0; }
    return pt;
}
static int ec_pub_len(const unsigned char *pub, int ks) { return pub[0] == 4 ? 2 * ks + 1 : ks + 1; }
static int ossl_ec_make_key(int nid, int ks, unsigned char *pub, const unsigned char *priv)
{
    void *k;
    if (!ec_key_of(nid, priv, ks, &k)) return 0;
    const void *g = cr_EC_KEY_get0_group(k);
    void *pt = cr_EC_POINT_new(g), *bn = cr_BN_bin2bn(priv, ks, 0), *ctx = cr_BN_CTX_new();
    cr_EC_POINT_mul(g, pt, bn, 0, 0, ctx);
    size_t n = cr_EC_POINT_point2oct(g, pt, 4, pub, (size_t)(2 * ks + 1), ctx);
    cr_EC_POINT_free(pt); cr_BN_free(bn); cr_BN_CTX_free(ctx); cr_EC_KEY_free(k);
    return n == (size_t)(2 * ks + 1);
}
static int ossl_ec_shared(int nid, int ks, const unsigned char *pub, const unsigned char *priv, unsigned char *out)
{
    void *k;
    if (!ec_key_of(nid, priv, ks, &k)) return 0;
    void *pt = ec_point_of(cr_EC_KEY_get0_group(k), pub, ec_pub_len(pub, ks));
    int r = pt ? cr_ECDH_compute_key(out, (size_t)ks, pt, k, 0) : 0;
    if (pt) cr_EC_POINT_free(pt);
    cr_EC_KEY_free(k);
    return r == ks;
}
static int ossl_ec_uncompress(int nid, int ks, const unsigned char *pub, unsigned char *out)
{
    void *k = cr_EC_KEY_new_by_curve_name(nid);
    if (!k) return 0;
    const void *g = cr_EC_KEY_get0_group(k);
    void *pt = ec_point_of(g, pub, ec_pub_len(pub, ks)), *ctx = cr_BN_CTX_new();
    size_t n = pt ? cr_EC_POINT_point2oct(g, pt, 4, out, (size_t)(2 * ks + 1), ctx) : 0;
    if (pt) cr_EC_POINT_free(pt);
    cr_BN_CTX_free(ctx); cr_EC_KEY_free(k);
    return n == (size_t)(2 * ks + 1);
}
static int ossl_ec_sign(int nid, int ks, const unsigned char *priv, const unsigned char *hash, unsigned char *sig)
{
    void *k;
    if (!ec_key_of(nid, priv, ks, &k)) return 0;
    void *s = cr_ECDSA_do_sign(hash, ks, k);
    int ok = 0;
    if (s) {
        const void *r = 0, *ss = 0;
        cr_ECDSA_SIG_get0(s, &r, &ss);
        ok = cr_BN_bn2binpad(r, sig, ks) == ks && cr_BN_bn2binpad(ss, sig + ks, ks) == ks;
        cr_ECDSA_SIG_free(s);
    }
    cr_EC_KEY_free(k);
    return ok;
}
static int ossl_ec_verify(int nid, int ks, const unsigned char *pub, const unsigned char *hash, const unsigned char *sig)
{
    void *k = cr_EC_KEY_new_by_curve_name(nid);
    if (!k) return 0;
    void *pt = ec_point_of(cr_EC_KEY_get0_group(k), pub, ec_pub_len(pub, ks));
    int ok = 0;
    if (pt && cr_EC_KEY_set_public_key(k, pt) == 1) {
        void *s = cr_ECDSA_SIG_new();
        cr_ECDSA_SIG_set0(s, cr_BN_bin2bn(sig, ks, 0), cr_BN_bin2bn(sig + ks, ks, 0));
        ok = cr_ECDSA_do_verify(hash, ks, s, k) == 1;
        cr_ECDSA_SIG_free(s);
    }
    if (pt) cr_EC_POINT_free(pt);
    cr_EC_KEY_free(k);
    return ok;
}
static int ossl_x25519(unsigned char *out, const unsigned char *scalar, const unsigned char *point)
{
    void *pk = cr_EVP_PKEY_new_raw_private_key(1034, 0, scalar, 32);
    if (!pk) return 0;
    size_t n = 32; int ok;
    if (!point) ok = cr_EVP_PKEY_get_raw_public_key(pk, out, &n) == 1;
    else {
        void *peer = cr_EVP_PKEY_new_raw_public_key(1034, 0, point, 32), *ctx = cr_EVP_PKEY_CTX_new(pk, 0);
        ok = peer && ctx && cr_EVP_PKEY_derive_init(ctx) == 1 && cr_EVP_PKEY_derive_set_peer(ctx, peer) == 1 && cr_EVP_PKEY_derive(ctx, out, &n) == 1;
        if (!ok) memset(out, 0, 32);
        if (ctx) cr_EVP_PKEY_CTX_free(ctx);
        if (peer) cr_EVP_PKEY_free(peer);
    }
    cr_EVP_PKEY_free(pk);
    return ok;
}

/* ---------------------------------------------------------------- AEAD and AES-CBC */
static int ossl_aead(const char *name, int enc, const unsigned char *key, const unsigned char *iv, const unsigned char *ad, int nad,
                const unsigned char *in, int n, unsigned char *out, unsigned char *tag)
{
    void *c = cr_EVP_CIPHER_fetch(0, name, 0);
    if (!c) return 0;
    void *ctx = cr_EVP_CIPHER_CTX_new();
    int ok = cr_EVP_CipherInit_ex(ctx, c, 0, 0, 0, enc) == 1;
    ok = ok && cr_EVP_CIPHER_CTX_ctrl(ctx, 0x9, 12, 0) == 1;        /* EVP_CTRL_AEAD_SET_IVLEN */
    ok = ok && cr_EVP_CipherInit_ex(ctx, 0, 0, key, iv, enc) == 1;
    if (ok && !enc) ok = cr_EVP_CIPHER_CTX_ctrl(ctx, 0x11, 16, (void *)tag) == 1;   /* EVP_CTRL_AEAD_SET_TAG */
    int o = 0;
    if (ok && nad > 0) ok = cr_EVP_CipherUpdate(ctx, 0, &o, ad, nad) == 1;
    unsigned char *tmp = (unsigned char *)malloc((size_t)n + 32);
    int k = 0;
    if (ok && n > 0) { ok = cr_EVP_CipherUpdate(ctx, tmp, &o, in, n) == 1; k = o; }
    if (ok) { ok = cr_EVP_CipherFinal_ex(ctx, tmp + k, &o) == 1; k += o; }
    if (ok) memcpy(out, tmp, (size_t)n);
    if (ok && enc) ok = cr_EVP_CIPHER_CTX_ctrl(ctx, 0x10, 16, tag) == 1;   /* EVP_CTRL_AEAD_GET_TAG */
    free(tmp);
    cr_EVP_CIPHER_CTX_free(ctx);
    return ok;
}
static void ossl_aes_cbc(int enc, unsigned char *out, const unsigned char *in, int n, const unsigned char *iv, const unsigned char *key, int kl)
{
    void *c = cr_EVP_CIPHER_fetch(0, kl == 16 ? "AES-128-CBC" : kl == 24 ? "AES-192-CBC" : "AES-256-CBC", 0);
    if (!c || n <= 0) return;
    void *ctx = cr_EVP_CIPHER_CTX_new();
    unsigned char *tmp = (unsigned char *)malloc((size_t)n + 32);
    int o = 0;
    cr_EVP_CipherInit_ex(ctx, c, 0, key, iv, enc);
    cr_EVP_CIPHER_CTX_set_padding(ctx, 0);
    cr_EVP_CipherUpdate(ctx, tmp, &o, in, n);
    memcpy(out, tmp, (size_t)n);
    free(tmp);
    cr_EVP_CIPHER_CTX_free(ctx);
}

#endif
/* ---------------------------------------------------------------- OpenSSL, or tlsown.inc (64-bit Windows, VBRT_TLS_OWN) */
#ifdef TLS_OWN_ONLY
#define TLS_OSSL(call) (void)0
#else
#define TLS_OSSL(call) if (!tls_own()) return call
#endif
static int ec_make_key(int nid, int ks, unsigned char *pub, const unsigned char *priv)
{ TLS_OSSL(ossl_ec_make_key(nid, ks, pub, priv)); (void)nid; return own_ec_make_key(ks, pub, priv); }
static int ec_shared(int nid, int ks, const unsigned char *pub, const unsigned char *priv, unsigned char *out)
{ TLS_OSSL(ossl_ec_shared(nid, ks, pub, priv, out)); (void)nid; return own_ec_shared(ks, pub, priv, out); }
static int ec_uncompress(int nid, int ks, const unsigned char *pub, unsigned char *out)
{ TLS_OSSL(ossl_ec_uncompress(nid, ks, pub, out)); (void)nid; return own_ec_uncompress(ks, pub, out); }
/* (OpenSSL: its own random number; tlsown.inc: the program's, as the thunk) */
static int ec_sign(int nid, int ks, const unsigned char *priv, const unsigned char *hash, const unsigned char *rnd, unsigned char *sig)
{ TLS_OSSL(ossl_ec_sign(nid, ks, priv, hash, sig)); (void)nid; return rnd ? own_ec_sign(ks, priv, hash, rnd, sig) : 0; }
static int ec_verify(int nid, int ks, const unsigned char *pub, const unsigned char *hash, const unsigned char *sig)
{ TLS_OSSL(ossl_ec_verify(nid, ks, pub, hash, sig)); (void)nid; return own_ec_verify(ks, pub, hash, sig); }
static int x25519(unsigned char *out, const unsigned char *scalar, const unsigned char *point)
{
    TLS_OSSL(ossl_x25519(out, scalar, point));
    int ok = own_x25519(out, scalar, point);
    if (!ok && point) memset(out, 0, 32);
    return ok;
}
static int aead(const char *name, int enc, const unsigned char *key, const unsigned char *iv, const unsigned char *ad, int nad,
                const unsigned char *in, int n, unsigned char *out, unsigned char *tag)
{
    TLS_OSSL(ossl_aead(name, enc, key, iv, ad, nad, in, n, out, tag));
    if (!strncmp(name, "ChaCha", 6)) return own_chacha_aead(enc, key, iv, ad, nad, in, n, out, tag);
    int kl = !strncmp(name, "AES-128", 7) ? 16 : !strncmp(name, "AES-192", 7) ? 24 : 32;
    return own_aes_gcm(enc, key, kl, iv, ad, nad, in, n, out, tag);
}
static void aes_cbc(int enc, unsigned char *out, const unsigned char *in, int n, const unsigned char *iv, const unsigned char *key, int kl)
{
#ifndef TLS_OWN_ONLY
    if (!tls_own()) { ossl_aes_cbc(enc, out, in, n, iv, key, kl); return; }
#endif
    own_aes_cbc(enc, out, in, n, iv, key, kl);
}
/* ---------------------------------------------------------------- the dispatch */
/* t: the thunk's memory, tnum its number for the program, tsize its size (its first Longs: the offsets of its
   procedures); pfn: the number the program calls. TLS_PTR(v, sz): the memory of a number the program passes */
#ifndef TLS_PTR
#define TLS_PTR(v, sz) vb_ptr_try((v), (sz))
#endif
/* the memory of argument i (sz bytes): VBRT_TRACE prints a number that is no memory of the program */
static unsigned char *tls_arg(int idx, int i, const vb_i64 *a, const char *k, int sz)
{
    if (k[i] == 'p') return (unsigned char *)(intptr_t)a[i];
    unsigned char *p = (unsigned char *)TLS_PTR(a[i], sz > 0 ? sz : 1);
    if (!p && a[i] && getenv("VBRT_TRACE")) { fprintf(stderr, "tls: procedure %d, argument %d: %lld (%d bytes) is no memory\n", idx, i, (long long)a[i], sz); fflush(stderr); }
    return p;
}
static vb_i64 tls_dispatch(const unsigned char *t, vb_i32 tnum, vb_i32 tsize, vb_i32 pfn, int n, const vb_i64 *a, const char *k)
{
    int idx = 0;
    for (int i = 1; i < 32 && (i + 1) * 4 <= tsize; i++) {
        vb_i32 off; memcpy(&off, t + i * 4, 4);
        if (off > 0 && (vb_i32)((vb_u32)tnum + (vb_u32)off) == pfn) { idx = i; break; }
    }
    #define P(i, sz) tls_arg(idx, (i), a, k, (sz))
    #define V(i) ((vb_i32)a[i])
    switch (idx) {
    case 1: x25519(P(0, 32), P(1, 32), P(2, 32)); return 0;                                   /* Curve25519ScalarMultiply */
    case 2: x25519(P(0, 32), P(1, 32), 0); return 0;                                          /* Curve25519ScalarMultBase */
    case 3: case 8: { int ks = idx == 3 ? 32 : 48, nid = idx == 3 ? 415 : 715;              /* SecpMakeKey(pub, priv) */
        return ec_make_key(nid, ks, P(0, 2 * ks + 1), P(1, ks)) ? 1 : 0; }
    case 4: case 9: { int ks = idx == 4 ? 32 : 48, nid = idx == 4 ? 415 : 715;              /* SharedSecret(pub, priv, secret) */
        return ec_shared(nid, ks, P(0, ks + 1), P(1, ks), P(2, ks)) ? 1 : 0; }
    case 5: case 10: { int ks = idx == 5 ? 32 : 48, nid = idx == 5 ? 415 : 715;             /* UncompressKey(pub, out) */
        return ec_uncompress(nid, ks, P(0, ks + 1), P(1, 2 * ks + 1)) ? 1 : 0; }
    case 6: case 11: { int ks = idx == 6 ? 32 : 48, nid = idx == 6 ? 415 : 715;             /* Sign(priv, hash, random, sig) */
        return ec_sign(nid, ks, P(0, ks), P(1, ks), P(2, ks), P(3, 2 * ks)) ? 1 : 0; }
    case 7: case 12: { int ks = idx == 7 ? 32 : 48, nid = idx == 7 ? 415 : 715;             /* Verify(pub, hash, sig) */
        return ec_verify(nid, ks, P(0, ks + 1), P(1, ks), P(2, 2 * ks)) ? 1 : 0; }
    case 13: case 16: case 19: { int bits = idx == 13 ? 256 : idx == 16 ? 384 : 512;        /* Sha2Init(ctx) */
        unsigned char *c = P(0, 200); if (c) sha2_init(c, bits); return 0; }
    case 14: case 17: case 20: { int bits = idx == 14 ? 256 : idx == 17 ? 384 : 512;        /* Sha2Update(ctx, data, n) */
        unsigned char *c = P(0, 200); int nn = V(2); const unsigned char *d = nn > 0 ? P(1, nn) : 0;
        if (c && (d || nn <= 0)) sha2_update(c, bits, d, (size_t)(nn > 0 ? nn : 0));
        return 0; }
    case 15: case 18: case 21: { int bits = idx == 15 ? 256 : idx == 18 ? 384 : 512;        /* Sha2Final(ctx, hash) */
        unsigned char *c = P(0, 200), h[64];
        if (c) { sha2_final(c, bits, h); unsigned char *o = P(1, bits / 8); if (o) memcpy(o, h, (size_t)bits / 8); }
        return 0; }
    case 22: {                                                                                /* Chacha20Poly1305Encrypt */
        int nh = V(3), nm = V(5);
        aead("ChaCha20-Poly1305", 1, P(0, 32), P(1, 12), nh > 0 ? P(2, nh) : 0, nh, P(4, nm), nm, P(6, nm), P(7, 16));
        return 0; }
    case 23: {                                                                                /* Chacha20Poly1305Decrypt: 0 ok */
        int nh = V(3), nm = V(5);
        return aead("ChaCha20-Poly1305", 0, P(0, 32), P(1, 12), nh > 0 ? P(2, nh) : 0, nh, P(4, nm), nm, P(7, nm), P(6, 16)) ? 0 : 1; }
    case 24: {                                                                                /* AesGcmEncrypt(c, mac, m, mlen, ad, adlen, npub, k, klen) */
        int nm = V(3), nad = V(5), kl = V(8);
        aead(kl == 16 ? "AES-128-GCM" : kl == 24 ? "AES-192-GCM" : "AES-256-GCM", 1, P(7, kl), P(6, 12), nad > 0 ? P(4, nad) : 0, nad, P(2, nm), nm, P(0, nm), P(1, 16));
        return 0; }
    case 25: {                                                                                /* AesGcmDecrypt(m, c, clen, mac, ad, adlen, npub, k, klen): 0 ok */
        int nc = V(2), nad = V(5), kl = V(8);
        return aead(kl == 16 ? "AES-128-GCM" : kl == 24 ? "AES-192-GCM" : "AES-256-GCM", 0, P(7, kl), P(6, 12), nad > 0 ? P(4, nad) : 0, nad, P(1, nc), nc, P(0, nc), P(3, 16)) ? 0 : 1; }
    case 26: case 27: {                                                                       /* AesCbc(out, in, n, iv, k, klen) */
        int nn = V(2), kl = V(5);
        aes_cbc(idx == 26, P(0, nn), P(1, nn), nn, P(3, 16), P(4, kl), kl);
        return 0; }
    case 28: case 29: {                                                                       /* RsaModExp / RsaCrtModExp: big-endian */
        int nb = V(0);
        unsigned char *mod = P(3, nb), *ex = P(2, nb), *out = P(idx == 28 ? 4 : 7, nb), *in = P(1, nb);
        if (nb <= 0 || !mod || !ex || !out || !in) return 0;
#ifndef TLS_OWN_ONLY
        if (!tls_own()) {
            void *ctx = cr_BN_CTX_new(), *m = cr_BN_bin2bn(in, nb, 0), *nn = cr_BN_bin2bn(mod, nb, 0), *x = cr_BN_bin2bn(ex, nb, 0), *res = cr_BN_new();
            if (cr_BN_mod_exp(res, m, x, nn, ctx) == 1) cr_BN_bn2binpad(res, out, nb);
            cr_BN_free(m); cr_BN_free(nn); cr_BN_free(x); cr_BN_free(res); cr_BN_CTX_free(ctx);
            return 0;
        }
#endif
        if (idx == 29 && !(nb & 1)) own_modexp_crt(out, in, ex, mod, P(4, nb / 2), P(5, nb / 2), P(6, nb / 2), nb);   /* (item 24) */
        else own_modexp(out, in, ex, mod, nb);
        return 0; }
    }
    #undef P
    #undef V
    (void)n;
    return 0;
}
#ifndef TLS_OWN_ONLY
static vb_i64 tramp_linux(vb_i32 pfn, int n, const vb_i64 *a, const char *k)
{
    int b = -1;
    for (int i = 0; i < nthmem; i++) if (pfn >= thmem[i].num && pfn < thmem[i].num + thmem[i].size) b = i;
    if (b < 0 || (!tls_own() && !cr_load())) return 0;
    return tls_dispatch((const unsigned char *)thmem[b].real, thmem[b].num, thmem[b].size, pfn, n, a, k);
}
vb_i64 vb_tramp_call(vb_i32 pfn, int n, const vb_i64 *a, const char *kinds) { return tramp_linux(pfn, n, a, kinds); }
#endif
