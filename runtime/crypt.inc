/* crypt.inc - the cryptography of Windows for the Declares on Linux (Phase 37; included by winapi.inc):
 *   advapi32  CryptoAPI 1 (CSPs: Base, Enhanced, Strong, Enhanced RSA and AES): contexts and key containers,
 *             hashes and HMAC, CryptDeriveKey, keys of RC2 / RC4 / DES / 3DES / AES / RSA, their blobs, encryption,
 *             signatures (crypt_a*)
 *   crypt32   certificates, stores, PFX, the encoding of ASN.1 structures (crypt_c*, cert.inc)
 * The algorithms are OpenSSL 3's (libcrypto.so.3, Apache 2.0), loaded the first time a program needs them: next to
 * the program, in the AppImage, or the system's (LINBASIC_LIBCRYPTO names another one); RC2, RC4 (legacy provider of
 * OpenSSL) and DES the legacy provider, MD2 and RC4 our own. What Windows does was measured with VB6 on Windows 7
 * (VB-TESTS/DEV-37 c1, c1b, c2: tests/dev/w_crypt1, w_crypt2).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

/* ---------------------------------------------------------------- OpenSSL 3, loaded with dlopen */
#define CR_FN(ret, name, params) static ret (*cr_##name) params;
#define CR_FNS \
    CR_FN(void *, OSSL_PROVIDER_load, (void *, const char *)) \
    CR_FN(int, OSSL_PROVIDER_set_default_search_path, (void *, const char *)) \
    CR_FN(void *, EVP_MD_fetch, (void *, const char *, const char *)) \
    CR_FN(int, EVP_MD_get_size, (const void *)) \
    CR_FN(void *, EVP_MD_CTX_new, (void)) \
    CR_FN(void, EVP_MD_CTX_free, (void *)) \
    CR_FN(int, EVP_DigestInit_ex, (void *, const void *, void *)) \
    CR_FN(int, EVP_DigestUpdate, (void *, const void *, size_t)) \
    CR_FN(int, EVP_DigestFinal_ex, (void *, unsigned char *, unsigned *)) \
    CR_FN(int, EVP_MD_CTX_copy_ex, (void *, const void *)) \
    CR_FN(void *, EVP_CIPHER_fetch, (void *, const char *, const char *)) \
    CR_FN(void *, EVP_CIPHER_CTX_new, (void)) \
    CR_FN(void, EVP_CIPHER_CTX_free, (void *)) \
    CR_FN(int, EVP_CipherInit_ex, (void *, const void *, void *, const unsigned char *, const unsigned char *, int)) \
    CR_FN(int, EVP_CIPHER_CTX_set_key_length, (void *, int)) \
    CR_FN(int, EVP_CIPHER_CTX_set_padding, (void *, int)) \
    CR_FN(int, EVP_CIPHER_CTX_ctrl, (void *, int, int, void *)) \
    CR_FN(int, EVP_CipherUpdate, (void *, unsigned char *, int *, const unsigned char *, int)) \
    CR_FN(int, EVP_CipherFinal_ex, (void *, unsigned char *, int *)) \
    CR_FN(int, RAND_bytes, (unsigned char *, int)) \
    CR_FN(void *, BN_new, (void)) \
    CR_FN(void, BN_free, (void *)) \
    CR_FN(void *, BN_bin2bn, (const unsigned char *, int, void *)) \
    CR_FN(int, BN_bn2binpad, (const void *, unsigned char *, int)) \
    CR_FN(int, BN_mod_exp, (void *, const void *, const void *, const void *, void *)) \
    CR_FN(void *, BN_CTX_new, (void)) \
    CR_FN(void, BN_CTX_free, (void *)) \
    CR_FN(int, BN_num_bits, (const void *)) \
    CR_FN(int, BN_ucmp, (const void *, const void *)) \
    CR_FN(void *, EVP_PKEY_Q_keygen, (void *, const char *, const char *, ...)) \
    CR_FN(int, EVP_PKEY_get_bn_param, (const void *, const char *, void **)) \
    CR_FN(void, EVP_PKEY_free, (void *)) \
    CR_FN(void *, d2i_PUBKEY, (void **, const unsigned char **, long)) \
    CR_FN(void *, d2i_AutoPrivateKey, (void **, const unsigned char **, long)) \
    CR_FN(int, i2d_PrivateKey, (const void *, unsigned char **)) \
    CR_FN(int, EVP_PKEY_get_id, (const void *)) \
    CR_FN(int, EVP_DigestVerifyInit, (void *, void **, const void *, void *, void *)) \
    CR_FN(int, EVP_DigestVerify, (void *, const unsigned char *, size_t, const unsigned char *, size_t)) \
    CR_FN(void *, d2i_X509, (void **, const unsigned char **, long)) \
    CR_FN(int, i2d_X509, (const void *, unsigned char **)) \
    CR_FN(void, X509_free, (void *)) \
    CR_FN(unsigned char *, X509_alias_get0, (void *, int *)) \
    CR_FN(void *, d2i_PKCS12, (void **, const unsigned char **, long)) \
    CR_FN(int, i2d_PKCS12, (void *, unsigned char **)) \
    CR_FN(void, PKCS12_free, (void *)) \
    CR_FN(int, PKCS12_parse, (void *, const char *, void **, void **, void **)) \
    CR_FN(void *, PKCS12_create, (const char *, const char *, void *, void *, void *, int, int, int, int, int)) \
    CR_FN(int, PKCS12_verify_mac, (void *, const char *, int)) \
    CR_FN(int, OPENSSL_sk_num, (const void *)) \
    CR_FN(void *, OPENSSL_sk_value, (const void *, int)) \
    CR_FN(void, OPENSSL_sk_free, (void *)) \
    CR_FN(void, CRYPTO_free, (void *, const char *, int)) \
    CR_FN(void *, EVP_PKEY_new_raw_private_key, (int, void *, const unsigned char *, size_t)) \
    CR_FN(void *, EVP_PKEY_new_raw_public_key, (int, void *, const unsigned char *, size_t)) \
    CR_FN(int, EVP_PKEY_get_raw_public_key, (const void *, unsigned char *, size_t *)) \
    CR_FN(void *, EVP_PKEY_CTX_new, (void *, void *)) \
    CR_FN(void, EVP_PKEY_CTX_free, (void *)) \
    CR_FN(int, EVP_PKEY_derive_init, (void *)) \
    CR_FN(int, EVP_PKEY_derive_set_peer, (void *, void *)) \
    CR_FN(int, EVP_PKEY_derive, (void *, unsigned char *, size_t *)) \
    CR_FN(void *, EC_KEY_new_by_curve_name, (int)) \
    CR_FN(void, EC_KEY_free, (void *)) \
    CR_FN(const void *, EC_KEY_get0_group, (const void *)) \
    CR_FN(int, EC_KEY_set_private_key, (void *, const void *)) \
    CR_FN(int, EC_KEY_set_public_key, (void *, const void *)) \
    CR_FN(void *, EC_POINT_new, (const void *)) \
    CR_FN(void, EC_POINT_free, (void *)) \
    CR_FN(int, EC_POINT_mul, (const void *, void *, const void *, const void *, const void *, void *)) \
    CR_FN(int, EC_POINT_oct2point, (const void *, void *, const unsigned char *, size_t, void *)) \
    CR_FN(size_t, EC_POINT_point2oct, (const void *, const void *, int, unsigned char *, size_t, void *)) \
    CR_FN(int, ECDH_compute_key, (void *, size_t, const void *, const void *, void *)) \
    CR_FN(void *, ECDSA_do_sign, (const unsigned char *, int, void *)) \
    CR_FN(int, ECDSA_do_verify, (const unsigned char *, int, const void *, void *)) \
    CR_FN(void *, ECDSA_SIG_new, (void)) \
    CR_FN(void, ECDSA_SIG_free, (void *)) \
    CR_FN(void, ECDSA_SIG_get0, (const void *, const void **, const void **)) \
    CR_FN(int, ECDSA_SIG_set0, (void *, void *, void *)) \
    CR_FN(int, BN_set_word, (void *, unsigned long)) \
    CR_FN(int, BN_sub, (void *, const void *, const void *)) \
    CR_FN(int, BN_mul, (void *, const void *, const void *, void *)) \
    CR_FN(void *, BN_mod_inverse, (void *, const void *, const void *, void *)) \
    CR_FN(int, PKCS5_PBKDF2_HMAC, (const char *, int, const unsigned char *, int, int, const void *, int, unsigned char *)) \
    CR_FN(int, X509_up_ref, (void *)) \
    CR_FN(unsigned long, ERR_get_error, (void)) \
    CR_FN(void, ERR_clear_error, (void))
CR_FNS
#undef CR_FN
static void *cr_lib;
static int cr_state;                            /* 0: not tried, 1: there, -1: missing */
static int cr_load(void)
{
    if (cr_state) return cr_state > 0;
    cr_state = -1;
    char path[1200], exe[1000];
    const char *env = getenv("LINBASIC_LIBCRYPTO"), *appdir = getenv("APPDIR");
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    exe[n > 0 ? n : 0] = 0;
    char *sl = strrchr(exe, '/'); if (sl) *sl = 0;
    const char *tries[6]; int k = 0; char p1[1100], p2[1100], p3[1100];
    if (env && *env) tries[k++] = env;
    snprintf(p1, sizeof p1, "%s/libcrypto.so.3", exe); tries[k++] = p1;
    snprintf(p2, sizeof p2, "%s/lib/libcrypto.so.3", exe); tries[k++] = p2;
    if (appdir && *appdir) { snprintf(p3, sizeof p3, "%s/usr/lib/libcrypto.so.3", appdir); tries[k++] = p3; }
    tries[k++] = "libcrypto.so.3";
    for (int i = 0; i < k && !cr_lib; i++) {
        struct stat st;
        if (i < k - 1 && stat(tries[i], &st) != 0) continue;
        cr_lib = dlopen(tries[i], RTLD_NOW | RTLD_LOCAL);
        if (cr_lib && i < k - 1) {              /* (its legacy provider next to it: ossl-modules/legacy.so) */
            snprintf(path, sizeof path, "%s", tries[i]);
            char *s2 = strrchr(path, '/'); if (s2) { strcpy(s2, "/ossl-modules"); if (stat(path, &st) == 0) setenv("OPENSSL_MODULES", path, 0); }
        }
    }
    if (!cr_lib) return 0;
#define CR_FN(ret, name, params) if (!(*(void **)&cr_##name = dlsym(cr_lib, #name))) return 0;
    CR_FNS
#undef CR_FN
    cr_OSSL_PROVIDER_load(0, "legacy");
    cr_OSSL_PROVIDER_load(0, "default");
    cr_state = 1;
    return 1;
}
static void cr_random(unsigned char *b, int n)
{
    if (n <= 0) return;
    if (cr_load() && cr_RAND_bytes(b, n) == 1) return;
    FILE *f = fopen("/dev/urandom", "rb");
    size_t k = f ? fread(b, 1, (size_t)n, f) : 0;
    if (f) fclose(f);
    for (; k < (size_t)n; k++) b[k] = (unsigned char)rand();
}

/* ---------------------------------------------------------------- errors of the CSPs */
#define NTE_BAD_HASH 0x80090002
#define NTE_BAD_KEY 0x80090003
#define NTE_BAD_LEN 0x80090004
#define NTE_BAD_DATA 0x80090005
#define NTE_BAD_SIGNATURE 0x80090006
#define NTE_BAD_ALGID 0x80090008
#define NTE_BAD_FLAGS 0x80090009
#define NTE_BAD_TYPE 0x8009000A
#define NTE_BAD_KEY_STATE 0x8009000B
#define NTE_BAD_HASH_STATE 0x8009000C
#define NTE_NO_KEY 0x8009000D
#define NTE_EXISTS 0x8009000F
#define NTE_BAD_KEYSET 0x80090016
#define NTE_PROV_TYPE_NOT_DEF 0x80090017
#define NTE_KEYSET_NOT_DEF 0x80090019
#define NTE_PROV_TYPE_NO_MATCH 0x8009001B
#define NTE_FAIL 0x80090020
#define CR_FAIL(e) seterr((vb_i32)(e), 0)

/* ---------------------------------------------------------------- MD2 and RC4 (not in OpenSSL 3 / its default) */
typedef struct { unsigned char st[48], ck[16], buf[16]; int n; } md2ctx;
static const unsigned char md2_s[256] = {
    41, 46, 67, 201, 162, 216, 124, 1, 61, 54, 84, 161, 236, 240, 6, 19, 98, 167, 5, 243, 192, 199, 115, 140, 152, 147,
    43, 217, 188, 76, 130, 202, 30, 155, 87, 60, 253, 212, 224, 22, 103, 66, 111, 24, 138, 23, 229, 18, 190, 78, 196, 214,
    218, 158, 222, 73, 160, 251, 245, 142, 187, 47, 238, 122, 169, 104, 121, 145, 21, 178, 7, 63, 148, 194, 16, 137, 11, 34,
    95, 33, 128, 127, 93, 154, 90, 144, 50, 39, 53, 62, 204, 231, 191, 247, 151, 3, 255, 25, 48, 179, 72, 165, 181, 209,
    215, 94, 146, 42, 172, 86, 170, 198, 79, 184, 56, 210, 150, 164, 125, 182, 118, 252, 107, 226, 156, 116, 4, 241, 69,
    157, 112, 89, 100, 113, 135, 32, 134, 91, 207, 101, 230, 45, 168, 2, 27, 96, 37, 173, 174, 176, 185, 246, 28, 70, 97,
    105, 52, 64, 126, 15, 85, 71, 163, 35, 221, 81, 175, 58, 195, 92, 249, 206, 186, 197, 234, 38, 44, 83, 13, 110, 133,
    40, 132, 9, 211, 223, 205, 244, 65, 129, 77, 82, 106, 220, 55, 200, 108, 193, 171, 250, 36, 225, 123, 8, 12, 189, 177,
    74, 120, 136, 149, 139, 227, 99, 232, 109, 233, 203, 213, 254, 59, 0, 29, 57, 242, 239, 183, 14, 102, 88, 208, 228,
    166, 119, 114, 248, 235, 117, 75, 10, 49, 68, 80, 180, 143, 237, 31, 26, 219, 153, 141, 51, 159, 17, 131, 20 };
static void md2_block(md2ctx *c, const unsigned char *b)
{
    for (int j = 0; j < 16; j++) { c->st[16 + j] = b[j]; c->st[32 + j] = (unsigned char)(c->st[16 + j] ^ c->st[j]); }
    unsigned t = 0;
    for (int j = 0; j < 18; j++) { for (int k = 0; k < 48; k++) t = c->st[k] ^= md2_s[t]; t = (t + (unsigned)j) & 0xFF; }
    unsigned l = c->ck[15];
    for (int j = 0; j < 16; j++) l = c->ck[j] ^= md2_s[b[j] ^ l];
}
static void md2_update(md2ctx *c, const unsigned char *p, size_t n)
{
    while (n--) { c->buf[c->n++] = *p++; if (c->n == 16) { md2_block(c, c->buf); c->n = 0; } }
}
static void md2_final(md2ctx *c, unsigned char *out)
{
    unsigned char pad = (unsigned char)(16 - c->n), ck[16];
    for (int i = c->n; i < 16; i++) c->buf[i] = pad;
    md2_block(c, c->buf);
    memcpy(ck, c->ck, 16); md2_block(c, ck);
    memcpy(out, c->st, 16);
}
typedef struct { unsigned char s[256]; unsigned char i, j; } rc4ctx;
static void rc4_init(rc4ctx *c, const unsigned char *k, int n)
{
    for (int i = 0; i < 256; i++) c->s[i] = (unsigned char)i;
    unsigned char j = 0;
    for (int i = 0; i < 256; i++) { j = (unsigned char)(j + c->s[i] + k[i % n]); unsigned char t = c->s[i]; c->s[i] = c->s[j]; c->s[j] = t; }
    c->i = c->j = 0;
}
static void rc4_run(rc4ctx *c, unsigned char *d, size_t n)
{
    for (size_t k = 0; k < n; k++) {
        c->i++; c->j = (unsigned char)(c->j + c->s[c->i]);
        unsigned char t = c->s[c->i]; c->s[c->i] = c->s[c->j]; c->s[c->j] = t;
        d[k] ^= c->s[(unsigned char)(c->s[c->i] + c->s[c->j])];
    }
}

/* ---------------------------------------------------------------- hashes */
#define CALG_MD2 0x8001
#define CALG_MD4 0x8002
#define CALG_MD5 0x8003
#define CALG_SHA1 0x8004
#define CALG_MAC 0x8005
#define CALG_SSL3_SHAMD5 0x8008
#define CALG_HMAC 0x8009
#define CALG_SHA_256 0x800C
#define CALG_SHA_384 0x800D
#define CALG_SHA_512 0x800E
#define CALG_RC2 0x6602
#define CALG_RC4 0x6801
#define CALG_DES 0x6601
#define CALG_3DES 0x6603
#define CALG_3DES_112 0x6609
#define CALG_AES_128 0x660E
#define CALG_AES_192 0x660F
#define CALG_AES_256 0x6610
#define CALG_AES 0x6611
#define CALG_RSA_KEYX 0xA400
#define CALG_RSA_SIGN 0x2400
static const char *md_name(vb_i32 alg, int *size, int *block)
{
    int s = 0, b = 64; const char *n = 0;
    switch (alg) {
    case CALG_MD2: s = 16; b = 16; n = "MD2"; break;
    case CALG_MD4: s = 16; n = "MD4"; break;
    case CALG_MD5: s = 16; n = "MD5"; break;
    case CALG_SHA1: s = 20; n = "SHA1"; break;
    case CALG_SHA_256: s = 32; n = "SHA256"; break;
    case CALG_SHA_384: s = 48; b = 128; n = "SHA384"; break;
    case CALG_SHA_512: s = 64; b = 128; n = "SHA512"; break;
    }
    if (size) *size = s;
    if (block) *block = b;
    return n;
}
typedef struct { vb_i32 alg; void *ctx; md2ctx m2; } mdstate;   /* one running digest */
static int md_begin(mdstate *m, vb_i32 alg)
{
    memset(m, 0, sizeof *m);
    m->alg = alg;
    if (alg == CALG_MD2) return 1;
    const char *n = md_name(alg, 0, 0);
    if (!n || !cr_load()) return 0;
    static void *mds[16]; int ix = alg & 15;
    if (!mds[ix]) mds[ix] = cr_EVP_MD_fetch(0, n, 0);
    if (!mds[ix]) return 0;
    m->ctx = cr_EVP_MD_CTX_new();
    return m->ctx && cr_EVP_DigestInit_ex(m->ctx, mds[ix], 0) == 1;
}
static void md_add(mdstate *m, const void *p, size_t n)
{
    if (m->alg == CALG_MD2) md2_update(&m->m2, (const unsigned char *)p, n);
    else if (m->ctx && n) cr_EVP_DigestUpdate(m->ctx, p, n);
}
static int md_end(mdstate *m, unsigned char *out)
{
    int s = 0; md_name(m->alg, &s, 0);
    if (m->alg == CALG_MD2) md2_final(&m->m2, out);
    else if (m->ctx) { unsigned k = 0; cr_EVP_DigestFinal_ex(m->ctx, out, &k); cr_EVP_MD_CTX_free(m->ctx); m->ctx = 0; }
    return s;
}
static void md_copy(mdstate *d, const mdstate *s)
{
    *d = *s;
    if (s->ctx) { d->ctx = cr_EVP_MD_CTX_new(); cr_EVP_MD_CTX_copy_ex(d->ctx, s->ctx); }
}
static void md_drop(mdstate *m) { if (m->ctx) cr_EVP_MD_CTX_free(m->ctx); m->ctx = 0; }
static int md_once(vb_i32 alg, const void *p, size_t n, unsigned char *out)
{
    mdstate m;
    if (!md_begin(&m, alg)) return 0;
    md_add(&m, p, n);
    return md_end(&m, out);
}

/* ---------------------------------------------------------------- RSA with OpenSSL's numbers */
typedef struct { int bytes; unsigned char *n, *d, *p, *q, *dp, *dq, *qi; vb_u32 e; } rsakey;   /* big-endian */
static void rsa_free(rsakey *r) { free(r->n); free(r->d); free(r->p); free(r->q); free(r->dp); free(r->dq); free(r->qi); memset(r, 0, sizeof *r); }
static void rsa_copy(rsakey *d, const rsakey *s)
{
    *d = *s;
    int h = s->bytes / 2;
    unsigned char **f[] = { &d->n, &d->d, &d->p, &d->q, &d->dp, &d->dq, &d->qi };
    int sz[] = { s->bytes, s->bytes, h, h, h, h, h };
    for (int i = 0; i < 7; i++) if (*f[i]) { unsigned char *c = (unsigned char *)malloc((size_t)sz[i]); memcpy(c, *f[i], (size_t)sz[i]); *f[i] = c; }
}
/* out = in ^ (priv ? d : e) mod n, all of key size */
static int rsa_op(const rsakey *k, const unsigned char *in, unsigned char *out, int priv)
{
    if (!cr_load() || !k->n || (priv && !k->d)) return 0;
    void *ctx = cr_BN_CTX_new(), *m = cr_BN_bin2bn(in, k->bytes, 0), *n = cr_BN_bin2bn(k->n, k->bytes, 0), *r = cr_BN_new(), *x;
    unsigned char eb[4] = { (unsigned char)(k->e >> 24), (unsigned char)(k->e >> 16), (unsigned char)(k->e >> 8), (unsigned char)k->e };
    x = priv ? cr_BN_bin2bn(k->d, k->bytes, 0) : cr_BN_bin2bn(eb, 4, 0);
    int ok = cr_BN_ucmp(m, n) < 0 && cr_BN_mod_exp(r, m, x, n, ctx) == 1 && cr_BN_bn2binpad(r, out, k->bytes) == k->bytes;
    cr_BN_free(m); cr_BN_free(n); cr_BN_free(r); cr_BN_free(x); cr_BN_CTX_free(ctx);
    return ok;
}
static int rsa_generate(rsakey *k, int bits)
{
    if (!cr_load()) return 0;
    void *pk = cr_EVP_PKEY_Q_keygen(0, 0, "RSA", (size_t)bits);
    if (!pk) return 0;
    memset(k, 0, sizeof *k);
    k->bytes = bits / 8; k->e = 65537;
    const char *names[] = { "n", "d", "rsa-factor1", "rsa-factor2", "rsa-exponent1", "rsa-exponent2", "rsa-coefficient1" };
    unsigned char **f[] = { &k->n, &k->d, &k->p, &k->q, &k->dp, &k->dq, &k->qi };
    int ok = 1;
    for (int i = 0; i < 7; i++) {
        void *bn = 0;
        int sz = i < 2 ? k->bytes : k->bytes / 2;
        *f[i] = (unsigned char *)calloc(1, (size_t)sz);
        if (cr_EVP_PKEY_get_bn_param(pk, names[i], &bn) != 1 || cr_BN_bn2binpad(bn, *f[i], sz) != sz) ok = 0;
        if (bn) cr_BN_free(bn);
    }
    cr_EVP_PKEY_free(pk);
    if (!ok) rsa_free(k);
    return ok;
}
static const unsigned char *digest_info(vb_i32 alg, int *n)
{
    static const unsigned char md2[] = { 0x30, 0x20, 0x30, 0x0c, 0x06, 0x08, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x02, 0x02, 0x05, 0x00, 0x04, 0x10 };
    static const unsigned char md4[] = { 0x30, 0x20, 0x30, 0x0c, 0x06, 0x08, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x02, 0x04, 0x05, 0x00, 0x04, 0x10 };
    static const unsigned char md5[] = { 0x30, 0x20, 0x30, 0x0c, 0x06, 0x08, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x02, 0x05, 0x05, 0x00, 0x04, 0x10 };
    static const unsigned char sha1[] = { 0x30, 0x21, 0x30, 0x09, 0x06, 0x05, 0x2b, 0x0e, 0x03, 0x02, 0x1a, 0x05, 0x00, 0x04, 0x14 };
    static const unsigned char s256[] = { 0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20 };
    static const unsigned char s384[] = { 0x30, 0x41, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x02, 0x05, 0x00, 0x04, 0x30 };
    static const unsigned char s512[] = { 0x30, 0x51, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x03, 0x05, 0x00, 0x04, 0x40 };
    switch (alg) {
    case CALG_MD2: *n = sizeof md2; return md2;
    case CALG_MD4: *n = sizeof md4; return md4;
    case CALG_MD5: *n = sizeof md5; return md5;
    case CALG_SHA1: *n = sizeof sha1; return sha1;
    case CALG_SHA_256: *n = sizeof s256; return s256;
    case CALG_SHA_384: *n = sizeof s384; return s384;
    case CALG_SHA_512: *n = sizeof s512; return s512;
    }
    *n = 0; return (const unsigned char *)"";
}
/* EM of PKCS #1 v1.5 for a signature (type 1) */
static int pkcs1_sig_em(unsigned char *em, int k, const unsigned char *pre, int np, const unsigned char *h, int nh)
{
    if (np + nh + 11 > k) return 0;
    em[0] = 0; em[1] = 1;
    memset(em + 2, 0xFF, (size_t)(k - 3 - np - nh));
    em[k - np - nh - 1] = 0;
    memcpy(em + k - np - nh, pre, (size_t)np); memcpy(em + k - nh, h, (size_t)nh);
    return 1;
}
static void mgf1(vb_i32 alg, const unsigned char *seed, int ns, unsigned char *mask, int nm)
{
    unsigned char c[4], h[64], buf[600]; int hs = 0; md_name(alg, &hs, 0);
    for (int i = 0, done = 0; done < nm; i++) {
        c[0] = (unsigned char)(i >> 24); c[1] = (unsigned char)(i >> 16); c[2] = (unsigned char)(i >> 8); c[3] = (unsigned char)i;
        memcpy(buf, seed, (size_t)ns); memcpy(buf + ns, c, 4);
        md_once(alg, buf, (size_t)ns + 4, h);
        for (int j = 0; j < hs && done < nm; j++) mask[done++] = h[j];
    }
}
/* encryption: PKCS #1 v1.5 type 2 or OAEP (SHA-1, no label) */
static int rsa_pad_enc(unsigned char *em, int k, const unsigned char *m, int nm, int oaep)
{
    if (!oaep) {
        if (nm > k - 11) return 0;
        em[0] = 0; em[1] = 2;
        int ps = k - 3 - nm;
        cr_random(em + 2, ps);
        for (int i = 0; i < ps; i++) while (!em[2 + i]) cr_random(em + 2 + i, 1);
        em[2 + ps] = 0; memcpy(em + 3 + ps, m, (size_t)nm);
        return 1;
    }
    int hl = 20;
    if (nm > k - 2 * hl - 2) return 0;
    unsigned char db[600], seed[20], mask[600];
    int ndb = k - hl - 1;
    md_once(CALG_SHA1, "", 0, db);
    memset(db + hl, 0, (size_t)(ndb - hl - nm - 1));
    db[ndb - nm - 1] = 1; memcpy(db + ndb - nm, m, (size_t)nm);
    cr_random(seed, hl);
    mgf1(CALG_SHA1, seed, hl, mask, ndb);
    for (int i = 0; i < ndb; i++) db[i] ^= mask[i];
    mgf1(CALG_SHA1, db, ndb, mask, hl);
    for (int i = 0; i < hl; i++) seed[i] ^= mask[i];
    em[0] = 0; memcpy(em + 1, seed, (size_t)hl); memcpy(em + 1 + hl, db, (size_t)ndb);
    return 1;
}
static int rsa_unpad_dec(const unsigned char *em, int k, unsigned char *m, int oaep)
{
    if (!oaep) {
        if (em[0] != 0 || em[1] != 2) return -1;
        int i = 2;
        while (i < k && em[i]) i++;
        if (i >= k || i < 10) return -1;
        memcpy(m, em + i + 1, (size_t)(k - i - 1));
        return k - i - 1;
    }
    int hl = 20, ndb = k - hl - 1;
    unsigned char seed[20], db[600], mask[600], lh[20];
    if (em[0] != 0) return -1;
    memcpy(seed, em + 1, (size_t)hl); memcpy(db, em + 1 + hl, (size_t)ndb);
    mgf1(CALG_SHA1, db, ndb, mask, hl);
    for (int i = 0; i < hl; i++) seed[i] ^= mask[i];
    mgf1(CALG_SHA1, seed, hl, mask, ndb);
    for (int i = 0; i < ndb; i++) db[i] ^= mask[i];
    md_once(CALG_SHA1, "", 0, lh);
    if (memcmp(db, lh, (size_t)hl)) return -1;
    int i = hl;
    while (i < ndb && !db[i]) i++;
    if (i >= ndb || db[i] != 1) return -1;
    memcpy(m, db + i + 1, (size_t)(ndb - i - 1));
    return ndb - i - 1;
}
static void rev(unsigned char *d, const unsigned char *s, int n)   /* little-endian <-> big-endian */
{
    for (int i = 0; i < n; i++) d[i] = s[n - 1 - i];
}

/* ---------------------------------------------------------------- the CSPs, contexts, keys, hashes */
typedef struct ckey ckey;
typedef struct {
    int used, cls;                              /* cls: 0 Base, 1 Enhanced / Strong, 2 RSA and AES */
    vb_i32 type, flags, refs;
    char name[128], cont[260];
    int verify;
    rsakey kx, sig;                             /* the key pairs of the container (AT_KEYEXCHANGE, AT_SIGNATURE) */
    int kx_exp, sig_exp;                        /* exportable */
} cprov;
struct ckey {
    int used; cprov *p; vb_i32 alg, spec;
    int bits, effbits, exportable, hmackey;
    unsigned char key[64]; int klen;             /* the key bytes (DES: with parity) */
    unsigned char salt[16]; int saltlen;
    int mode, padding, modebits, blk;           /* blk: bytes of a block (0: stream / RSA) */
    unsigned char iv[16], iv0[16];
    void *ectx, *dctx;                          /* ECB of one block */
    rc4ctx rc4; int rc4on;
    rsakey rsa; int pubonly;
};
typedef struct {
    int used; cprov *p; vb_i32 alg;
    mdstate md; int final;
    unsigned char val[64]; int vlen;
    ckey *hkey; vb_i32 hmacalg; int hmacset; unsigned char hk[128];
} chash;
#define CR_MAX 256
static cprov *cr_provs[CR_MAX]; static ckey *cr_keys[CR_MAX * 4]; static chash *cr_hashes[CR_MAX * 4];
#define HPROV_BASE 0x00C10000
#define HKEY_BASE 0x00C20000
#define HHASH_BASE 0x00C40000
static cprov *prov_of(vb_i64 h) { vb_i64 i = (h - HPROV_BASE) / 8; return h >= HPROV_BASE && i < CR_MAX && (h - HPROV_BASE) % 8 == 0 && cr_provs[i] && cr_provs[i]->used ? cr_provs[i] : 0; }
static ckey *key_of(vb_i64 h) { vb_i64 i = (h - HKEY_BASE) / 8; return h >= HKEY_BASE && i < CR_MAX * 4 && (h - HKEY_BASE) % 8 == 0 && cr_keys[i] && cr_keys[i]->used ? cr_keys[i] : 0; }
static chash *hash_of(vb_i64 h) { vb_i64 i = (h - HHASH_BASE) / 8; return h >= HHASH_BASE && i < CR_MAX * 4 && (h - HHASH_BASE) % 8 == 0 && cr_hashes[i] && cr_hashes[i]->used ? cr_hashes[i] : 0; }
static vb_i32 key_new(ckey **out)
{
    for (int i = 0; i < CR_MAX * 4; i++) if (!cr_keys[i] || !cr_keys[i]->used) {
        if (!cr_keys[i]) cr_keys[i] = (ckey *)malloc(sizeof(ckey));
        memset(cr_keys[i], 0, sizeof(ckey)); cr_keys[i]->used = 1;
        *out = cr_keys[i]; return HKEY_BASE + i * 8;
    }
    *out = 0; return 0;
}
static void key_drop(ckey *k)
{
    if (k->ectx) cr_EVP_CIPHER_CTX_free(k->ectx);
    if (k->dctx) cr_EVP_CIPHER_CTX_free(k->dctx);
    rsa_free(&k->rsa);
    memset(k, 0, sizeof *k);
}
static vb_i32 hash_new(chash **out)
{
    for (int i = 0; i < CR_MAX * 4; i++) if (!cr_hashes[i] || !cr_hashes[i]->used) {
        if (!cr_hashes[i]) cr_hashes[i] = (chash *)malloc(sizeof(chash));
        memset(cr_hashes[i], 0, sizeof(chash)); cr_hashes[i]->used = 1;
        *out = cr_hashes[i]; return HHASH_BASE + i * 8;
    }
    *out = 0; return 0;
}

/* the providers of Windows 7 (CryptEnumProviders) and those this runtime has */
static const struct { const char *name; vb_i32 type; int cls; } cr_provlist[] = {
    { "Microsoft Base Cryptographic Provider v1.0", 1, 0 },
    { "Microsoft Base DSS and Diffie-Hellman Cryptographic Provider", 13, -1 },
    { "Microsoft Base DSS Cryptographic Provider", 3, -1 },
    { "Microsoft Base Smart Card Crypto Provider", 1, -1 },
    { "Microsoft DH SChannel Cryptographic Provider", 18, -1 },
    { "Microsoft Enhanced Cryptographic Provider v1.0", 1, 1 },
    { "Microsoft Enhanced DSS and Diffie-Hellman Cryptographic Provider", 13, -1 },
    { "Microsoft Enhanced RSA and AES Cryptographic Provider", 24, 2 },
    { "Microsoft Exchange Cryptographic Provider v1.0", 5, -1 },
    { "Microsoft RSA SChannel Cryptographic Provider", 12, 2 },
    { "Microsoft Strong Cryptographic Provider", 1, 1 },
    { 0, 0, 0 } };

/* the key containers: <data>/linbasic-studio/crypto/<name>.key - the PRIVATEKEYBLOBs of its two keys */
static const char *cr_dir(void)
{
    static char d[700];
    if (!d[0]) {
        const char *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME");
        if (x && *x) snprintf(d, sizeof d, "%s/linbasic-studio/crypto", x);
        else snprintf(d, sizeof d, "%s/.local/share/linbasic-studio/crypto", h ? h : "/tmp");
        for (char *p = d + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(d, 0700); *p = '/'; }
        mkdir(d, 0700);
    }
    return d;
}
static void cont_path(const char *cont, char *out, size_t n)
{
    char c[260]; size_t i = 0;
    for (; cont[i] && i < sizeof c - 1; i++) { unsigned char ch = (unsigned char)cont[i]; c[i] = (char)(ch == '/' || ch == '\\' ? '_' : tolower(ch)); }
    c[i] = 0;
    snprintf(out, n, "%s/%s.key", cr_dir(), c);
}
static int rsa_to_blob(const rsakey *k, vb_i32 alg, int priv, unsigned char *b);
static int rsa_from_blob(rsakey *k, const unsigned char *b, int n, vb_i32 *alg, int *priv);
static void cont_save(cprov *p)
{
    if (p->verify || !p->cont[0]) return;
    char path[900]; cont_path(p->cont, path, sizeof path);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    unsigned char b[2400];
    fwrite("LBK1", 1, 4, f);
    for (int s = 0; s < 2; s++) {
        rsakey *k = s ? &p->sig : &p->kx;
        vb_i32 n = k->n ? rsa_to_blob(k, s ? CALG_RSA_SIGN : CALG_RSA_KEYX, 1, b) : 0;
        vb_i32 ex = s ? p->sig_exp : p->kx_exp;
        fwrite(&n, 4, 1, f); fwrite(&ex, 4, 1, f);
        if (n) fwrite(b, 1, (size_t)n, f);
    }
    fclose(f);
}
static int cont_load(cprov *p)
{
    char path[900]; cont_path(p->cont, path, sizeof path);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char mg[4]; unsigned char b[2400];
    if (fread(mg, 1, 4, f) != 4 || memcmp(mg, "LBK1", 4)) { fclose(f); return 0; }
    for (int s = 0; s < 2; s++) {
        vb_i32 n = 0, ex = 0, alg; int priv;
        if (fread(&n, 4, 1, f) != 1 || fread(&ex, 4, 1, f) != 1) break;
        if (n > 0 && n <= (vb_i32)sizeof b && fread(b, 1, (size_t)n, f) == (size_t)n) {
            rsakey *k = s ? &p->sig : &p->kx;
            rsa_from_blob(k, b, n, &alg, &priv);
            if (s) p->sig_exp = ex; else p->kx_exp = ex;
        }
    }
    fclose(f);
    return 1;
}
static void cr_wide_to_ansi(const vb_wchar *w, char *out, size_t n)
{
    size_t i = 0;
    for (; w && w[i] && i < n - 1; i++) out[i] = (char)(w[i] < 256 ? w[i] : '?');
    out[i] = 0;
}
static vb_i64 cr_acquire(args *x, int wide)
{
    emu_lasterr = 0;
    vb_i32 *ph = a_long(x, 0);
    char cont[260] = "", pname[128] = "";
    int hascont = 0, hasname = 0;
    if (wide) {
        const vb_wchar *c = a_wstr(x, 1, 1), *pn = a_wstr(x, 2, 1);
        if (c) { cr_wide_to_ansi(c, cont, sizeof cont); hascont = 1; }
        if (pn) { cr_wide_to_ansi(pn, pname, sizeof pname); hasname = 1; }
    } else {
        const char *c = a_str(x, 1), *pn = a_str(x, 2);
        if (c) { snprintf(cont, sizeof cont, "%s", c); hascont = 1; }
        if (pn) { snprintf(pname, sizeof pname, "%s", pn); hasname = 1; }
    }
    vb_i32 type = (vb_i32)a_int(x, 3), fl = (vb_i32)a_int(x, 4);
    if (!ph) return CR_FAIL(87);
    if (fl & ~(0xF0000000u | 8 | 0x10 | 0x20 | 0x40)) return CR_FAIL(NTE_BAD_FLAGS);
    int cls = -1; const char *real = 0;
    if (hasname && pname[0]) {
        for (int i = 0; cr_provlist[i].name; i++) if (!strcasecmp(cr_provlist[i].name, pname)) { real = cr_provlist[i].name; cls = cr_provlist[i].cls; if (cr_provlist[i].type != type) return CR_FAIL(NTE_PROV_TYPE_NO_MATCH); }
        if (!strcasecmp(pname, "Microsoft Enhanced RSA and AES Cryptographic Provider (Prototype)")) { real = pname; cls = 2; if (type != 24) return CR_FAIL(NTE_PROV_TYPE_NO_MATCH); }
        if (!real) return CR_FAIL(NTE_KEYSET_NOT_DEF);
    } else {
        if (type == 1) { real = "Microsoft Strong Cryptographic Provider"; cls = 1; }
        else if (type == 24) { real = "Microsoft Enhanced RSA and AES Cryptographic Provider"; cls = 2; }
        else if (type == 12) { real = "Microsoft RSA SChannel Cryptographic Provider"; cls = 2; }
        else return CR_FAIL(NTE_PROV_TYPE_NOT_DEF);
    }
    if (cls < 0) cls = 1;                       /* (the others of the list: as the Enhanced one) */
    int verify = (fl & 0xF0000000u) == 0xF0000000u;
    if (!verify && (!hascont || !cont[0])) {    /* the default container: the user's */
        const char *u = getenv("USER");
        snprintf(cont, sizeof cont, "%s", u && *u ? u : "default");
    }
    if (fl & 0x10) {                            /* CRYPT_DELETEKEYSET */
        char path[900]; cont_path(cont, path, sizeof path);
        *ph = 0;
        if (remove(path) != 0) return CR_FAIL(NTE_BAD_KEYSET);
        return 1;
    }
    if (!verify) {
        char path[900]; cont_path(cont, path, sizeof path);
        struct stat st; int there = stat(path, &st) == 0;
        if ((fl & 8) && there) return CR_FAIL(NTE_EXISTS);
        if (!(fl & 8) && !there) return CR_FAIL(NTE_BAD_KEYSET);
    }
    int i = 0;
    for (; i < CR_MAX && cr_provs[i] && cr_provs[i]->used; i++) ;
    if (i == CR_MAX) return CR_FAIL(8);
    if (!cr_provs[i]) cr_provs[i] = (cprov *)malloc(sizeof(cprov));
    cprov *p = cr_provs[i];
    memset(p, 0, sizeof *p);
    p->used = 1; p->cls = cls; p->type = type; p->flags = fl; p->verify = verify; p->refs = 1;
    snprintf(p->name, sizeof p->name, "%s", real);
    if (!verify) {
        snprintf(p->cont, sizeof p->cont, "%s", cont);
        if (fl & 8) cont_save(p); else cont_load(p);
    }
    *ph = HPROV_BASE + i * 8;
    return 1;
}
static vb_i64 a_CryptAcquireContextA(args *x) { return cr_acquire(x, 0); }
static vb_i64 a_CryptAcquireContextW(args *x) { return cr_acquire(x, 1); }
static vb_i64 a_CryptReleaseContext(args *x)
{
    emu_lasterr = 0;
    cprov *p = prov_of(a_int(x, 0));
    if (!p) return CR_FAIL(87);
    if (--p->refs > 0) return 1;
    rsa_free(&p->kx); rsa_free(&p->sig);
    p->used = 0;
    return 1;
}
static vb_i64 a_CryptContextAddRef(args *x) { cprov *p = prov_of(a_int(x, 0)); if (!p) return CR_FAIL(87); p->refs++; emu_lasterr = 0; return 1; }
static vb_i64 a_CryptGenRandom(args *x)
{
    emu_lasterr = 0;
    vb_i32 n = (vb_i32)a_int(x, 1);
    unsigned char *b = n > 0 ? (unsigned char *)a_ptr(x, 2, n) : 0;
    if (!b) return n == 0 ? 1 : CR_FAIL(87);
    cr_random(b, n);
    return 1;
}
static vb_i64 cr_enum_providers(args *x, int wide)
{
    vb_i32 i = (vb_i32)a_int(x, 0);
    vb_i32 *pt = a_long(x, 3), *pn = a_long(x, 5);
    if (x->n > 1 && a_int(x, 1) != 0) return CR_FAIL(87);   /* pdwReserved: NULL (ERROR_INVALID_PARAMETER) */
    if (x->n > 2 && a_int(x, 2) != 0) return CR_FAIL(NTE_BAD_FLAGS);
    int cnt = 0; while (cr_provlist[cnt].name) cnt++;
    if (i < 0 || i >= cnt) return CR_FAIL(259);   /* ERROR_NO_MORE_ITEMS */
    emu_lasterr = 0;
    const char *nm = cr_provlist[i].name;
    vb_i32 need = (vb_i32)strlen(nm) + 1;
    if (pt) *pt = cr_provlist[i].type;
    if (!pn) return CR_FAIL(87);
    vb_i32 have = *pn;
    *pn = wide ? need * 2 : need;
    void *out = x->n > 4 && a_int(x, 4) != 0 ? a_ptr(x, 4, wide ? need * 2 : need) : (x->n > 4 && x->a[4].kind == VBD_STR ? x->ansi[4] : 0);
    if (!out) return 1;
    if (have < *pn) return CR_FAIL(234);
    if (wide) { vb_wchar *w = (vb_wchar *)out; for (int k = 0; k < need; k++) w[k] = (unsigned char)nm[k]; }
    else memcpy(out, nm, (size_t)need);
    return 1;
}
static vb_i64 a_CryptEnumProvidersA(args *x) { return cr_enum_providers(x, 0); }
static vb_i64 a_CryptEnumProvidersW(args *x) { return cr_enum_providers(x, 1); }
static vb_i64 cr_default_provider(args *x, int wide)
{
    vb_i32 type = (vb_i32)a_int(x, 0);
    vb_i32 *pn = a_long(x, 4);
    const char *nm = type == 1 ? "Microsoft Strong Cryptographic Provider" : type == 24 ? "Microsoft Enhanced RSA and AES Cryptographic Provider" : 0;
    if (!nm) return CR_FAIL(NTE_PROV_TYPE_NOT_DEF);
    if (!pn) return CR_FAIL(87);
    emu_lasterr = 0;
    vb_i32 need = (vb_i32)strlen(nm) + 1, have = *pn;
    *pn = wide ? need * 2 : need;
    void *out = x->n > 3 && a_int(x, 3) != 0 ? a_ptr(x, 3, *pn) : (x->n > 3 && x->a[3].kind == VBD_STR ? x->ansi[3] : 0);
    if (!out) return 1;
    if (have < *pn) return CR_FAIL(234);
    if (wide) { vb_wchar *w = (vb_wchar *)out; for (int k = 0; k < need; k++) w[k] = (unsigned char)nm[k]; }
    else memcpy(out, nm, (size_t)need);
    return 1;
}
static vb_i64 a_CryptGetDefaultProviderA(args *x) { return cr_default_provider(x, 0); }
static vb_i64 a_CryptGetDefaultProviderW(args *x) { return cr_default_provider(x, 1); }
/* a value out to (pbData, pdwDataLen): the size when pbData is null, ERROR_MORE_DATA when it does not fit */
static vb_i64 cr_out(args *x, int ib, int il, const void *v, vb_i32 n)
{
    vb_i32 *pl = a_long(x, il);
    if (!pl) return CR_FAIL(87);
    vb_i32 have = *pl;
    *pl = n;
    if (x->a[ib].kind == VBD_INT && x->a[ib].i == 0) return 1;
    if (have < n) return CR_FAIL(234);
    unsigned char *d = (unsigned char *)a_ptr(x, ib, n);
    if (!d && n) return CR_FAIL(87);
    if (n) memcpy(d, v, (size_t)n);
    return 1;
}
static vb_i64 a_CryptGetProvParam(args *x)
{
    emu_lasterr = 0;
    cprov *p = prov_of(a_int(x, 0));
    if (!p) return CR_FAIL(87);
    vb_i32 par = (vb_i32)a_int(x, 1), v;
    switch (par) {
    case 4: return cr_out(x, 2, 3, p->name, (vb_i32)strlen(p->name) + 1);           /* PP_NAME */
    case 5: v = 0x200; return cr_out(x, 2, 3, &v, 4);                               /* PP_VERSION */
    case 3: v = 1; return cr_out(x, 2, 3, &v, 4);                                   /* PP_IMPTYPE: hardware? no: software 2? */
    case 6: case 36:                                                                /* PP_CONTAINER, PP_UNIQUE_CONTAINER */
        if (p->verify) return CR_FAIL(NTE_BAD_KEYSET);
        return cr_out(x, 2, 3, p->cont, (vb_i32)strlen(p->cont) + 1);
    case 16: return cr_out(x, 2, 3, &p->type, 4);                                   /* PP_PROVTYPE */
    }
    return CR_FAIL(NTE_BAD_TYPE);
}

/* ---------------------------------------------------------------- symmetric keys */
static int sym_info(vb_i32 alg, int cls, int *defbits, int *blk)
{
    switch (alg) {
    case CALG_RC2: *defbits = cls ? 128 : 40; *blk = 8; return 1;
    case CALG_RC4: *defbits = cls ? 128 : 40; *blk = 0; return 1;
    case CALG_DES: *defbits = 64; *blk = 8; return 1;
    case CALG_3DES: if (!cls) return 0; *defbits = 192; *blk = 8; return 1;
    case CALG_3DES_112: if (!cls) return 0; *defbits = 128; *blk = 8; return 1;
    case CALG_AES_128: if (cls < 2) return 0; *defbits = 128; *blk = 16; return 1;
    case CALG_AES_192: if (cls < 2) return 0; *defbits = 192; *blk = 16; return 1;
    case CALG_AES_256: if (cls < 2) return 0; *defbits = 256; *blk = 16; return 1;
    }
    return 0;
}
/* the key length of the flags (high word): 0 = the default; -1 = not allowed */
static int sym_bits(vb_i32 alg, int cls, vb_i32 fl, int defbits)
{
    int b = (int)(((vb_u32)fl) >> 16);
    if (!b) return defbits;
    switch (alg) {
    case CALG_RC2: case CALG_RC4: return b >= 40 && b <= (cls ? 128 : 56) && b % 8 == 0 ? b : -1;
    case CALG_DES: return b == 56 || b == 64 ? 64 : -1;
    case CALG_3DES: return b == 168 || b == 192 ? 192 : -1;
    case CALG_3DES_112: return b == 112 || b == 128 ? 128 : -1;
    default: return b == defbits ? b : -1;
    }
}
static void des_parity(unsigned char *k, int n)
{
    for (int i = 0; i < n; i++) {
        unsigned char b = k[i] & 0xFE; int c = 0;
        for (int j = 1; j < 8; j++) c += (b >> j) & 1;
        k[i] = (unsigned char)(b | ((c & 1) ? 0 : 1));
    }
}
static const char *sym_cipher(vb_i32 alg, int klen)
{
    switch (alg) {
    case CALG_RC2: return "RC2-ECB";
    case CALG_DES: return "DES-ECB";
    case CALG_3DES: return "DES-EDE3-ECB";
    case CALG_3DES_112: return "DES-EDE-ECB";
    case CALG_AES_128: case CALG_AES_192: case CALG_AES_256: case CALG_AES:
        return klen == 16 ? "AES-128-ECB" : klen == 24 ? "AES-192-ECB" : "AES-256-ECB";
    }
    return 0;
}
/* the key as the algorithm takes it (with the salt), and its contexts of one block */
static int sym_setup(ckey *k)
{
    if (k->ectx) { cr_EVP_CIPHER_CTX_free(k->ectx); k->ectx = 0; }
    if (k->dctx) { cr_EVP_CIPHER_CTX_free(k->dctx); k->dctx = 0; }
    unsigned char full[80]; int n = k->klen;
    memcpy(full, k->key, (size_t)n);
    if (k->saltlen && (k->alg == CALG_RC2 || k->alg == CALG_RC4)) { memcpy(full + n, k->salt, (size_t)k->saltlen); n += k->saltlen; }
    if (k->alg == CALG_RC4) { rc4_init(&k->rc4, full, n); k->rc4on = 1; return 1; }
    if (!cr_load()) return 0;
    const char *cn = sym_cipher(k->alg, k->klen);
    void *c = cn ? cr_EVP_CIPHER_fetch(0, cn, 0) : 0;
    if (!c) return 0;
    for (int e = 0; e < 2; e++) {
        void *ctx = cr_EVP_CIPHER_CTX_new();
        if (k->alg == CALG_RC2) {
            cr_EVP_CipherInit_ex(ctx, c, 0, 0, 0, !e ? 1 : 0);
            cr_EVP_CIPHER_CTX_set_key_length(ctx, n);
            cr_EVP_CIPHER_CTX_ctrl(ctx, 3, k->effbits, 0);   /* EVP_CTRL_SET_RC2_KEY_BITS */
            cr_EVP_CipherInit_ex(ctx, 0, 0, full, 0, !e ? 1 : 0);
        } else cr_EVP_CipherInit_ex(ctx, c, 0, full, 0, !e ? 1 : 0);
        cr_EVP_CIPHER_CTX_set_padding(ctx, 0);
        if (!e) k->ectx = ctx; else k->dctx = ctx;
    }
    return 1;
}
static void blk_run(ckey *k, const unsigned char *in, unsigned char *out, int enc)
{
    int o = 0;
    cr_EVP_CipherUpdate(enc ? k->ectx : k->dctx, out, &o, in, k->blk);
}
static ckey *sym_new(cprov *p, vb_i32 alg, int bits, vb_i32 *h)
{
    ckey *k; *h = key_new(&k);
    if (!k) return 0;
    int def, blk; sym_info(alg, p->cls, &def, &blk);
    k->p = p; k->alg = alg; k->bits = bits; k->blk = blk;
    k->klen = bits / 8;
    k->effbits = alg == CALG_RC2 ? (p->cls ? bits : 40) : alg == CALG_DES ? 56 : alg == CALG_3DES ? 168 : alg == CALG_3DES_112 ? 112 : bits;
    k->mode = blk ? 1 : 0; k->padding = blk ? 1 : 0; k->modebits = blk ? 8 : 0;
    return k;
}
/* CryptDeriveKey: the key bytes of a hash value (the extension of Microsoft's: H(0x36 ^ h) || H(0x5C ^ h) when the
   hash is shorter than the key, or for AES of a hash that is not SHA-2) */
static vb_i64 a_CryptDeriveKey(args *x)
{
    emu_lasterr = 0;
    cprov *p = prov_of(a_int(x, 0));
    vb_i32 alg = (vb_i32)a_int(x, 1), fl = (vb_i32)a_int(x, 3);
    chash *h = hash_of(a_int(x, 2));
    vb_i32 *ph = a_long(x, 4);
    if (!p || !h || !ph) return CR_FAIL(87);
    int def, blk;
    if (alg == CALG_AES) alg = CALG_AES_128;
    if (!sym_info(alg, p->cls, &def, &blk)) return CR_FAIL(NTE_BAD_ALGID);
    if (fl & ~0xFFFF0000u & ~(1 | 0x10 | 0x80 | 0x100 | 0x200 | 0x800)) return CR_FAIL(NTE_BAD_FLAGS);
    int bits = sym_bits(alg, p->cls, fl, def);
    if (bits < 0) return CR_FAIL(NTE_BAD_FLAGS);
    if (!h->final) {                             /* (the value of the hash, which ends it) */
        if (h->alg == CALG_HMAC) return CR_FAIL(NTE_BAD_HASH);
        h->vlen = md_end(&h->md, h->val); h->final = 1;
    }
    int nb = bits / 8, hs = h->vlen;
    unsigned char kb[128];
    int sha2 = h->alg == CALG_SHA_256 || h->alg == CALG_SHA_384 || h->alg == CALG_SHA_512;
    int aes = alg == CALG_AES_128 || alg == CALG_AES_192 || alg == CALG_AES_256;
    if (nb > hs || (aes && !sha2)) {
        unsigned char b1[64], b2[64];
        memset(b1, 0x36, 64); memset(b2, 0x5C, 64);
        for (int i = 0; i < hs && i < 64; i++) { b1[i] ^= h->val[i]; b2[i] ^= h->val[i]; }
        int a = md_once(h->alg, b1, 64, kb);
        md_once(h->alg, b2, 64, kb + a);
    } else memcpy(kb, h->val, (size_t)hs);
    vb_i32 hk;
    ckey *k = sym_new(p, alg, bits, &hk);
    if (!k) return CR_FAIL(8);
    memcpy(k->key, kb, (size_t)nb);
    if (alg == CALG_DES || alg == CALG_3DES || alg == CALG_3DES_112) des_parity(k->key, nb);
    if (bits == 40 && (alg == CALG_RC2 || alg == CALG_RC4) && !(fl & 0x10)) { k->saltlen = 11; memset(k->salt, 0, 11); }
    k->exportable = fl & 1;
    if (!sym_setup(k)) { key_drop(k); return CR_FAIL(NTE_BAD_ALGID); }
    *ph = hk;
    return 1;
}
static int rsa_bits_ok(int bits) { return bits >= 384 && bits <= 16384 && bits % 8 == 0; }
static vb_i64 a_CryptGenKey(args *x)
{
    emu_lasterr = 0;
    cprov *p = prov_of(a_int(x, 0));
    vb_i32 alg = (vb_i32)a_int(x, 1), fl = (vb_i32)a_int(x, 2);
    vb_i32 *ph = a_long(x, 3);
    if (!p || !ph) return CR_FAIL(87);
    if (alg == 1 || alg == 2 || alg == CALG_RSA_KEYX || alg == CALG_RSA_SIGN) {
        int spec = alg == 2 || alg == CALG_RSA_SIGN ? 2 : 1;
        int bits = (int)(((vb_u32)fl) >> 16);
        if (!bits) bits = p->cls ? 1024 : 512;
        if (!rsa_bits_ok(bits)) return CR_FAIL(NTE_BAD_FLAGS);
        rsakey r;
        if (!rsa_generate(&r, bits)) return CR_FAIL(NTE_FAIL);
        rsakey *slot = spec == 2 ? &p->sig : &p->kx;
        rsa_free(slot); *slot = r;
        if (spec == 2) p->sig_exp = fl & 1; else p->kx_exp = fl & 1;
        cont_save(p);
        vb_i32 hk; ckey *k; hk = key_new(&k);
        if (!k) return CR_FAIL(8);
        k->p = p; k->alg = spec == 2 ? CALG_RSA_SIGN : CALG_RSA_KEYX; k->spec = spec; k->bits = bits;
        rsa_copy(&k->rsa, slot); k->exportable = fl & 1;
        *ph = hk;
        return 1;
    }
    int def, blk;
    if (alg == CALG_AES) alg = CALG_AES_128;
    if (!sym_info(alg, p->cls, &def, &blk)) return CR_FAIL(NTE_BAD_ALGID);
    int bits = sym_bits(alg, p->cls, fl, def);
    if (bits < 0) return CR_FAIL(NTE_BAD_FLAGS);
    vb_i32 hk;
    ckey *k = sym_new(p, alg, bits, &hk);
    if (!k) return CR_FAIL(8);
    cr_random(k->key, bits / 8);
    if (alg == CALG_DES || alg == CALG_3DES || alg == CALG_3DES_112) des_parity(k->key, bits / 8);
    if (bits == 40 && (alg == CALG_RC2 || alg == CALG_RC4) && !(fl & 0x10)) { k->saltlen = 11; cr_random(k->salt, 11); }
    k->exportable = fl & 1;
    if (!sym_setup(k)) { key_drop(k); return CR_FAIL(NTE_BAD_ALGID); }
    *ph = hk;
    return 1;
}
static vb_i64 a_CryptGetUserKey(args *x)
{
    emu_lasterr = 0;
    cprov *p = prov_of(a_int(x, 0));
    vb_i32 spec = (vb_i32)a_int(x, 1);
    vb_i32 *ph = a_long(x, 2);
    if (!p || !ph) return CR_FAIL(87);
    rsakey *r = spec == 2 ? &p->sig : spec == 1 ? &p->kx : 0;
    if (!r) return CR_FAIL(87);
    if (!r->n) return CR_FAIL(NTE_NO_KEY);
    vb_i32 hk; ckey *k; hk = key_new(&k);
    if (!k) return CR_FAIL(8);
    k->p = p; k->alg = spec == 2 ? CALG_RSA_SIGN : CALG_RSA_KEYX; k->spec = spec; k->bits = r->bytes * 8;
    rsa_copy(&k->rsa, r); k->exportable = spec == 2 ? p->sig_exp : p->kx_exp;
    *ph = hk;
    return 1;
}
static vb_i64 a_CryptDestroyKey(args *x)
{
    emu_lasterr = 0;
    ckey *k = key_of(a_int(x, 0));
    if (!k) return CR_FAIL(87);
    key_drop(k);
    return 1;
}
static vb_i64 a_CryptDuplicateKey(args *x)
{
    emu_lasterr = 0;
    ckey *k = key_of(a_int(x, 0));
    vb_i32 *ph = a_long(x, 3);
    if (!k || !ph) return CR_FAIL(87);
    ckey *n; vb_i32 h = key_new(&n);
    if (!n) return CR_FAIL(8);
    *n = *k; n->used = 1; n->ectx = n->dctx = 0;
    rsa_copy(&n->rsa, &k->rsa);
    if (k->blk || k->alg == CALG_RC4) sym_setup(n);
    if (k->alg == CALG_RC4) n->rc4 = k->rc4;
    *ph = h;
    return 1;
}

/* ---------------------------------------------------------------- key blobs */
/* PUBLICKEYBLOB / PRIVATEKEYBLOB of RSA: BLOBHEADER, RSAPUBKEY ("RSA1" / "RSA2", bits, e), little-endian numbers */
static int rsa_to_blob(const rsakey *k, vb_i32 alg, int priv, unsigned char *b)
{
    int nb = k->bytes, h = nb / 2, o = 0;
    b[o++] = (unsigned char)(priv ? 7 : 6); b[o++] = 2; b[o++] = 0; b[o++] = 0;
    memcpy(b + o, &alg, 4); o += 4;
    memcpy(b + o, priv ? "RSA2" : "RSA1", 4); o += 4;
    vb_i32 bits = nb * 8; memcpy(b + o, &bits, 4); o += 4;
    memcpy(b + o, &k->e, 4); o += 4;
    rev(b + o, k->n, nb); o += nb;
    if (priv) {
        const unsigned char *parts[] = { k->p, k->q, k->dp, k->dq, k->qi };
        for (int i = 0; i < 5; i++) { if (parts[i]) rev(b + o, parts[i], h); else memset(b + o, 0, (size_t)h); o += h; }
        rev(b + o, k->d, nb); o += nb;
    }
    return o;
}
static int rsa_from_blob(rsakey *k, const unsigned char *b, int n, vb_i32 *alg, int *priv)
{
    if (n < 20) return 0;
    int t = b[0];
    if ((t != 6 && t != 7) || (memcmp(b + 8, "RSA1", 4) && memcmp(b + 8, "RSA2", 4))) return 0;
    vb_i32 bits; memcpy(&bits, b + 12, 4);
    int nb = bits / 8, h = nb / 2;
    *priv = t == 7;
    if (n < 20 + nb + (*priv ? 5 * h + nb : 0)) return 0;
    memcpy(alg, b + 4, 4);
    memset(k, 0, sizeof *k);
    k->bytes = nb; memcpy(&k->e, b + 16, 4);
    k->n = (unsigned char *)malloc((size_t)nb); rev(k->n, b + 20, nb);
    if (*priv) {
        unsigned char **parts[] = { &k->p, &k->q, &k->dp, &k->dq, &k->qi };
        int o = 20 + nb;
        for (int i = 0; i < 5; i++) { *parts[i] = (unsigned char *)malloc((size_t)h); rev(*parts[i], b + o, h); o += h; }
        k->d = (unsigned char *)malloc((size_t)nb); rev(k->d, b + o, nb);
    }
    return 1;
}
static vb_i64 a_CryptExportKey(args *x)
{
    emu_lasterr = 0;
    ckey *k = key_of(a_int(x, 0));
    ckey *ek = a_int(x, 1) ? key_of(a_int(x, 1)) : 0;
    vb_i32 type = (vb_i32)a_int(x, 2), fl = (vb_i32)a_int(x, 3);
    if (!k || (a_int(x, 1) && !ek)) return CR_FAIL(87);
    unsigned char b[2600]; int n = 0;
    switch (type) {
    case 6:                                     /* PUBLICKEYBLOB */
        if (!k->rsa.n) return CR_FAIL(NTE_BAD_KEY);
        n = rsa_to_blob(&k->rsa, k->alg, 0, b);
        break;
    case 7:                                     /* PRIVATEKEYBLOB */
        if (!k->rsa.n || !k->rsa.d || !k->exportable) return CR_FAIL(NTE_BAD_KEY_STATE);
        n = rsa_to_blob(&k->rsa, k->alg, 1, b);
        break;
    case 8:                                     /* PLAINTEXTKEYBLOB */
        if (k->rsa.n || !k->klen) return CR_FAIL(NTE_BAD_KEY);
        if (!k->exportable) return CR_FAIL(NTE_BAD_KEY_STATE);
        b[0] = 8; b[1] = 2; b[2] = b[3] = 0; memcpy(b + 4, &k->alg, 4);
        { vb_i32 kl = k->klen; memcpy(b + 8, &kl, 4); }
        memcpy(b + 12, k->key, (size_t)k->klen); n = 12 + k->klen;
        break;
    case 1: {                                   /* SIMPLEBLOB: the key encrypted with the RSA key of hExpKey */
        if (k->rsa.n || !k->klen) return CR_FAIL(NTE_BAD_KEY);
        if (!ek || !ek->rsa.n) return CR_FAIL(NTE_BAD_KEY);
        if (!k->exportable) return CR_FAIL(NTE_BAD_KEY_STATE);
        int kb = ek->rsa.bytes;
        b[0] = 1; b[1] = 2; b[2] = b[3] = 0; memcpy(b + 4, &k->alg, 4);
        vb_i32 ea = CALG_RSA_KEYX; memcpy(b + 8, &ea, 4);
        n = 12 + kb;
        if (x->a[4].kind == VBD_INT && x->a[4].i == 0) break;
        unsigned char em[1024], c[1024], m[80]; int nm = k->klen;
        memcpy(m, k->key, (size_t)nm);
        if (k->saltlen) { memcpy(m + nm, k->salt, (size_t)k->saltlen); nm += k->saltlen; }
        if (!rsa_pad_enc(em, kb, m, nm, (fl & 0x40) != 0) || !rsa_op(&ek->rsa, em, c, 0)) return CR_FAIL(NTE_BAD_KEY);
        rev(b + 12, c, kb);
        break; }
    default: return CR_FAIL(NTE_BAD_TYPE);
    }
    return cr_out(x, 4, 5, b, n);
}
static vb_i64 a_CryptImportKey(args *x)
{
    emu_lasterr = 0;
    cprov *p = prov_of(a_int(x, 0));
    vb_i32 n = (vb_i32)a_int(x, 2), fl = (vb_i32)a_int(x, 4);
    ckey *ik = a_int(x, 3) ? key_of(a_int(x, 3)) : 0;
    vb_i32 *ph = a_long(x, 5);
    const unsigned char *b = n > 0 ? (const unsigned char *)a_ptr(x, 1, n) : 0;
    if (!p || !b || !ph || n < 8) return CR_FAIL(87);
    vb_i32 alg; memcpy(&alg, b + 4, 4);
    int type = b[0];
    if (type == 6 || type == 7) {
        rsakey r; int priv; vb_i32 a2;
        if (!rsa_from_blob(&r, b, n, &a2, &priv)) return CR_FAIL(NTE_BAD_DATA);
        vb_i32 hk; ckey *k; hk = key_new(&k);
        if (!k) { rsa_free(&r); return CR_FAIL(8); }
        k->p = p; k->alg = alg; k->bits = r.bytes * 8; k->exportable = fl & 1;
        k->spec = alg == CALG_RSA_SIGN ? 2 : 1;
        k->rsa = r; k->pubonly = !priv;
        if (priv) {                             /* a key pair: the container's */
            rsakey *slot = k->spec == 2 ? &p->sig : &p->kx;
            rsa_free(slot); rsa_copy(slot, &r);
            if (k->spec == 2) p->sig_exp = fl & 1; else p->kx_exp = fl & 1;
            cont_save(p);
        }
        *ph = hk;
        return 1;
    }
    int def, blk;
    if (alg == CALG_AES) alg = CALG_AES_128;
    if (type == 8) {                            /* PLAINTEXTKEYBLOB */
        if (n < 12) return CR_FAIL(NTE_BAD_DATA);
        vb_i32 kl; memcpy(&kl, b + 8, 4);
        if (kl < 0 || kl > 64 || 12 + kl > n) return CR_FAIL(NTE_BAD_DATA);
        int hmac = (fl & 0x100) != 0;
        if (!sym_info(alg, p->cls, &def, &blk)) return CR_FAIL(NTE_BAD_ALGID);
        vb_i32 hk; ckey *k = sym_new(p, alg, kl * 8, &hk);
        if (!k) return CR_FAIL(8);
        memcpy(k->key, b + 12, (size_t)kl); k->klen = kl; k->bits = kl * 8; k->hmackey = hmac;
        if (alg == CALG_RC2) k->effbits = p->cls ? kl * 8 : 40;
        k->exportable = fl & 1;
        if (!hmac && !sym_setup(k)) { key_drop(k); return CR_FAIL(NTE_BAD_DATA); }
        if (hmac && kl <= 16 && kl > 0) sym_setup(k);
        *ph = hk;
        return 1;
    }
    if (type == 1) {                            /* SIMPLEBLOB */
        if (!ik || !ik->rsa.d) return CR_FAIL(NTE_BAD_KEY);
        int kb = ik->rsa.bytes;
        if (n < 12 + kb) return CR_FAIL(NTE_BAD_DATA);
        if (!sym_info(alg, p->cls, &def, &blk)) return CR_FAIL(NTE_BAD_ALGID);
        unsigned char c[1024], em[1024], m[1024];
        rev(c, b + 12, kb);
        if (!rsa_op(&ik->rsa, c, em, 1)) return CR_FAIL(NTE_BAD_DATA);
        int nm = rsa_unpad_dec(em, kb, m, (fl & 0x40) != 0);
        if (nm <= 0 || nm > 64) return CR_FAIL(NTE_BAD_DATA);
        int bits = alg == CALG_RC2 || alg == CALG_RC4 ? (nm == 16 && !p->cls ? 40 : nm * 8) : def;
        vb_i32 hk; ckey *k = sym_new(p, alg, bits, &hk);
        if (!k) return CR_FAIL(8);
        k->klen = bits / 8;
        memcpy(k->key, m, (size_t)k->klen);
        if (nm > k->klen) { k->saltlen = nm - k->klen; memcpy(k->salt, m + k->klen, (size_t)k->saltlen); }
        k->exportable = fl & 1;
        sym_setup(k);
        *ph = hk;
        return 1;
    }
    return CR_FAIL(NTE_BAD_TYPE);
}

/* ---------------------------------------------------------------- key parameters */
static vb_i64 a_CryptGetKeyParam(args *x)
{
    emu_lasterr = 0;
    ckey *k = key_of(a_int(x, 0));
    vb_i32 par = (vb_i32)a_int(x, 1), v;
    if (!k) return CR_FAIL(87);
    switch (par) {
    case 1: if (!k->blk) return CR_FAIL(NTE_BAD_TYPE); return cr_out(x, 2, 3, k->iv, k->blk);   /* KP_IV */
    case 2: case 10: return cr_out(x, 2, 3, k->salt, k->saltlen);                            /* KP_SALT */
    case 3: v = k->padding; return cr_out(x, 2, 3, &v, 4);                                   /* KP_PADDING */
    case 4: v = k->mode; return cr_out(x, 2, 3, &v, 4);                                      /* KP_MODE */
    case 5: v = k->modebits; return cr_out(x, 2, 3, &v, 4);                                  /* KP_MODE_BITS */
    case 6: v = k->exportable ? 0x3F : 0x3B; return cr_out(x, 2, 3, &v, 4);                 /* KP_PERMISSIONS */
    case 7: v = k->alg; return cr_out(x, 2, 3, &v, 4);                                       /* KP_ALGID */
    case 8: v = k->rsa.n ? k->bits : k->blk * 8; return cr_out(x, 2, 3, &v, 4);              /* KP_BLOCKLEN */
    case 9: v = k->bits; return cr_out(x, 2, 3, &v, 4);                                      /* KP_KEYLEN */
    case 19: if (!k->blk) return CR_FAIL(NTE_BAD_KEY); v = k->effbits; return cr_out(x, 2, 3, &v, 4);   /* KP_EFFECTIVE_KEYLEN */
    }
    return CR_FAIL(NTE_BAD_TYPE);
}
static vb_i64 a_CryptSetKeyParam(args *x)
{
    emu_lasterr = 0;
    ckey *k = key_of(a_int(x, 0));
    vb_i32 par = (vb_i32)a_int(x, 1);
    if (!k) return CR_FAIL(87);
    const unsigned char *d = (const unsigned char *)a_ptr(x, 2, 4);
    if (!d) return CR_FAIL(87);
    vb_i32 v; memcpy(&v, d, 4);
    switch (par) {
    case 1:                                     /* KP_IV */
        if (!k->blk) return CR_FAIL(NTE_BAD_TYPE);
        d = (const unsigned char *)a_ptr(x, 2, k->blk);
        memcpy(k->iv, d, (size_t)k->blk); memcpy(k->iv0, d, (size_t)k->blk);
        return 1;
    case 2:                                     /* KP_SALT: as long as it was */
        d = (const unsigned char *)a_ptr(x, 2, k->saltlen ? k->saltlen : 1);
        if (k->saltlen) memcpy(k->salt, d, (size_t)k->saltlen);
        sym_setup(k);
        return 1;
    case 10: {                                  /* KP_SALT_EX: CRYPT_DATA_BLOB */
        vb_i32 cb, pb; memcpy(&cb, d, 4); d = (const unsigned char *)a_ptr(x, 2, 8); memcpy(&pb, d + 4, 4);
        const unsigned char *s = cb > 0 && cb <= 16 ? (const unsigned char *)ptr_arg(pb, cb) : 0;
        k->saltlen = s ? cb : 0;
        if (s) memcpy(k->salt, s, (size_t)cb);
        sym_setup(k);
        return 1; }
    case 3: if (v != 1 && v != 2 && v != 3) return CR_FAIL(NTE_BAD_DATA); k->padding = v; return 1;
    case 4: if (!k->blk) return CR_FAIL(NTE_BAD_TYPE); if (v < 1 || v > 5) return CR_FAIL(NTE_BAD_DATA); k->mode = v; return 1;
    case 5: if (v != 8 && v != k->blk * 8) return CR_FAIL(NTE_BAD_DATA); k->modebits = v; return 1;
    case 6: return 1;
    case 19: if (k->alg != CALG_RC2 || v < 1 || v > 1024) return CR_FAIL(NTE_BAD_DATA); k->effbits = v; sym_setup(k); return 1;
    }
    return CR_FAIL(NTE_BAD_TYPE);
}

/* ---------------------------------------------------------------- hashes */
static vb_i64 a_CryptCreateHash(args *x)
{
    emu_lasterr = 0;
    cprov *p = prov_of(a_int(x, 0));
    vb_i32 alg = (vb_i32)a_int(x, 1);
    ckey *k = a_int(x, 2) ? key_of(a_int(x, 2)) : 0;
    vb_i32 *ph = a_long(x, 4);
    if (!p || !ph || (a_int(x, 2) && !k)) return CR_FAIL(87);
    if ((alg == CALG_SHA_256 || alg == CALG_SHA_384 || alg == CALG_SHA_512) && p->cls < 2) return CR_FAIL(NTE_BAD_ALGID);
    int hs;
    if (alg == CALG_HMAC) {
        if (!k || k->rsa.n) return CR_FAIL(NTE_BAD_KEY);
    } else if (alg != CALG_SSL3_SHAMD5 && !md_name(alg, &hs, 0)) return CR_FAIL(NTE_BAD_ALGID);
    chash *h; vb_i32 hh = hash_new(&h);
    if (!h) return CR_FAIL(8);
    h->p = p; h->alg = alg; h->hkey = k;
    if (alg != CALG_HMAC && alg != CALG_SSL3_SHAMD5 && !md_begin(&h->md, alg)) { h->used = 0; return CR_FAIL(NTE_BAD_ALGID); }
    *ph = hh;
    return 1;
}
static void hmac_start(chash *h)
{
    int hs, bs; md_name(h->hmacalg, &hs, &bs);
    unsigned char k[256]; int kl = h->hkey->klen;
    memset(h->hk, 0, sizeof h->hk);
    if (kl > bs) kl = md_once(h->hmacalg, h->hkey->key, (size_t)kl, h->hk);
    else memcpy(h->hk, h->hkey->key, (size_t)kl);
    for (int i = 0; i < bs; i++) k[i] = (unsigned char)(h->hk[i] ^ 0x36);
    md_begin(&h->md, h->hmacalg);
    md_add(&h->md, k, (size_t)bs);
    h->hmacset = 1;
}
static int hash_finish(chash *h)
{
    if (h->final) return 1;
    if (h->alg == CALG_HMAC) {
        if (!h->hmacset) return 0;
        int hs, bs; md_name(h->hmacalg, &hs, &bs);
        unsigned char in[64], k[256];
        md_end(&h->md, in);
        for (int i = 0; i < bs; i++) k[i] = (unsigned char)(h->hk[i] ^ 0x5C);
        mdstate o; md_begin(&o, h->hmacalg); md_add(&o, k, (size_t)bs); md_add(&o, in, (size_t)hs);
        h->vlen = md_end(&o, h->val);
    } else if (h->alg == CALG_SSL3_SHAMD5) {
        return 0;
    } else h->vlen = md_end(&h->md, h->val);
    h->final = 1;
    return 1;
}
static vb_i64 a_CryptHashData(args *x)
{
    emu_lasterr = 0;
    chash *h = hash_of(a_int(x, 0));
    vb_i32 n = (vb_i32)a_int(x, 2);
    if (!h) return CR_FAIL(87);
    if (h->final) return CR_FAIL(NTE_BAD_HASH_STATE);
    if (h->alg == CALG_SSL3_SHAMD5) return CR_FAIL(NTE_BAD_ALGID);
    if (h->alg == CALG_HMAC && !h->hmacset) return CR_FAIL(NTE_BAD_HASH_STATE);
    const void *d = n > 0 ? a_ptr(x, 1, n) : 0;
    if (n > 0 && !d) return CR_FAIL(87);
    if (n > 0) md_add(&h->md, d, (size_t)n);
    return 1;
}
static vb_i64 a_CryptHashSessionKey(args *x)
{
    emu_lasterr = 0;
    chash *h = hash_of(a_int(x, 0));
    ckey *k = key_of(a_int(x, 1));
    if (!h || !k) return CR_FAIL(87);
    if (h->final) return CR_FAIL(NTE_BAD_HASH_STATE);
    unsigned char t[64];
    for (int i = 0; i < k->klen; i++) t[i] = k->key[(a_int(x, 2) & 1) ? i : k->klen - 1 - i];   /* CRYPT_LITTLE_ENDIAN */
    md_add(&h->md, t, (size_t)k->klen);
    return 1;
}
static vb_i64 a_CryptGetHashParam(args *x)
{
    emu_lasterr = 0;
    chash *h = hash_of(a_int(x, 0));
    vb_i32 par = (vb_i32)a_int(x, 1), v;
    if (!h) return CR_FAIL(87);
    int hs = 0;
    if (h->alg == CALG_HMAC) md_name(h->hmacalg, &hs, 0);
    else if (h->alg == CALG_SSL3_SHAMD5) hs = 36;
    else md_name(h->alg, &hs, 0);
    switch (par) {
    case 1: v = h->alg; return cr_out(x, 2, 3, &v, 4);                  /* HP_ALGID */
    case 4: v = hs; return cr_out(x, 2, 3, &v, 4);                      /* HP_HASHSIZE */
    case 2: {                                                           /* HP_HASHVAL */
        vb_i32 *pl = a_long(x, 3);
        if (!pl) return CR_FAIL(87);
        if (x->a[2].kind == VBD_INT && x->a[2].i == 0) { *pl = hs; return 1; }
        if (*pl < hs) { *pl = hs; return CR_FAIL(234); }
        if (!hash_finish(h)) return CR_FAIL(NTE_BAD_HASH_STATE);
        return cr_out(x, 2, 3, h->val, h->vlen); }
    }
    return CR_FAIL(NTE_BAD_TYPE);
}
static vb_i64 a_CryptSetHashParam(args *x)
{
    emu_lasterr = 0;
    chash *h = hash_of(a_int(x, 0));
    vb_i32 par = (vb_i32)a_int(x, 1);
    if (!h) return CR_FAIL(87);
    if (par == 5) {                             /* HP_HMAC_INFO: the algorithm (the pads: the standard ones) */
        const unsigned char *d = (const unsigned char *)a_ptr(x, 2, 20);
        if (!d || h->alg != CALG_HMAC) return CR_FAIL(87);
        vb_i32 alg; memcpy(&alg, d, 4);
        if (!md_name(alg, 0, 0)) return CR_FAIL(NTE_BAD_ALGID);
        h->hmacalg = alg;
        hmac_start(h);
        return 1;
    }
    if (par == 2) {                             /* HP_HASHVAL: the value itself */
        int hs = h->alg == CALG_SSL3_SHAMD5 ? 36 : 0;
        if (!hs) md_name(h->alg == CALG_HMAC ? h->hmacalg : h->alg, &hs, 0);
        const unsigned char *d = (const unsigned char *)a_ptr(x, 2, hs);
        if (!d) return CR_FAIL(87);
        md_drop(&h->md);
        memcpy(h->val, d, (size_t)hs); h->vlen = hs; h->final = 1;
        return 1;
    }
    return CR_FAIL(NTE_BAD_TYPE);
}
static vb_i64 a_CryptDestroyHash(args *x)
{
    emu_lasterr = 0;
    chash *h = hash_of(a_int(x, 0));
    if (!h) return CR_FAIL(87);
    md_drop(&h->md);
    h->used = 0;
    return 1;
}
static vb_i64 a_CryptDuplicateHash(args *x)
{
    emu_lasterr = 0;
    chash *h = hash_of(a_int(x, 0));
    vb_i32 *ph = a_long(x, 3);
    if (!h || !ph) return CR_FAIL(87);
    chash *n; vb_i32 hh = hash_new(&n);
    if (!n) return CR_FAIL(8);
    *n = *h; n->used = 1;
    md_copy(&n->md, &h->md);
    *ph = hh;
    return 1;
}

/* ---------------------------------------------------------------- encryption */
/* the blocks in the key's mode; the chaining value goes on from call to call until Final */
static void sym_blocks(ckey *k, unsigned char *d, int n, int enc)
{
    int b = k->blk;
    unsigned char t[16], o[16];
    for (int i = 0; i < n; i += b) {
        unsigned char *p = d + i;
        switch (k->mode) {
        case 2: blk_run(k, p, p, enc); break;                           /* ECB */
        case 4: case 3: {                                               /* CFB / OFB, 8 bits */
            if (k->modebits == b * 8) {
                blk_run(k, k->iv, o, 1);
                if (k->mode == 3) { memcpy(k->iv, o, (size_t)b); for (int j = 0; j < b; j++) p[j] ^= o[j]; }
                else if (enc) { for (int j = 0; j < b; j++) p[j] ^= o[j]; memcpy(k->iv, p, (size_t)b); }
                else { memcpy(t, p, (size_t)b); for (int j = 0; j < b; j++) p[j] ^= o[j]; memcpy(k->iv, t, (size_t)b); }
                break;
            }
            for (int j = 0; j < b; j++) {
                blk_run(k, k->iv, o, 1);
                unsigned char c = (unsigned char)(p[j] ^ o[0]);
                unsigned char fb = k->mode == 3 ? o[0] : enc ? c : p[j];
                memmove(k->iv, k->iv + 1, (size_t)b - 1); k->iv[b - 1] = fb;
                p[j] = c;
            }
            break; }
        default:                                                        /* CBC */
            if (enc) { for (int j = 0; j < b; j++) p[j] ^= k->iv[j]; blk_run(k, p, p, 1); memcpy(k->iv, p, (size_t)b); }
            else { memcpy(t, p, (size_t)b); blk_run(k, p, p, 0); for (int j = 0; j < b; j++) p[j] ^= k->iv[j]; memcpy(k->iv, t, (size_t)b); }
        }
    }
}
static void sym_reset(ckey *k)
{
    if (k->blk) memcpy(k->iv, k->iv0, (size_t)k->blk);
    else if (k->alg == CALG_RC4) sym_setup(k);
}
static vb_i64 a_CryptEncrypt(args *x)
{
    emu_lasterr = 0;
    ckey *k = key_of(a_int(x, 0));
    chash *h = a_int(x, 1) ? hash_of(a_int(x, 1)) : 0;
    int fin = a_int(x, 2) != 0;
    vb_i32 fl = (vb_i32)a_int(x, 3);
    vb_i32 *pl = a_long(x, 5), buflen = (vb_i32)a_int(x, 6);
    /* (dwBufLen ByRef in the Declare - wqweto's VbVncServer: Windows gets the address of the Long, a number above any
       length) */
    if (x->n > 6 && x->a[6].kind == VBD_PTR) buflen = 0x7FFFFFFF;
    if (!k || !pl || (a_int(x, 1) && !h)) return CR_FAIL(87);
    vb_i32 n = *pl;
    int nullbuf = x->a[4].kind == VBD_INT && x->a[4].i == 0;
    if (k->rsa.n) {                             /* RSA: the encrypted bytes little-endian */
        int kb = k->rsa.bytes;
        *pl = kb;
        if (nullbuf) return 1;
        if (buflen < kb) return CR_FAIL(234);
        unsigned char *d = (unsigned char *)a_ptr(x, 4, kb), em[2048], c[2048];
        if (!d) return CR_FAIL(87);
        if (!rsa_pad_enc(em, kb, d, n, (fl & 0x40) != 0)) { *pl = n; return CR_FAIL(NTE_BAD_LEN); }
        if (!rsa_op(&k->rsa, em, c, 0)) return CR_FAIL(NTE_FAIL);
        rev(d, c, kb);
        return 1;
    }
    int b = k->blk;
    if (b && !fin && n % b) return CR_FAIL(NTE_BAD_DATA);
    vb_i32 out = b && fin && k->padding == 1 ? (n / b + 1) * b : n;
    if (nullbuf) { *pl = out; return 1; }
    if (out > buflen) { *pl = out; return CR_FAIL(234); }
    unsigned char *d = (unsigned char *)a_ptr(x, 4, out > 0 ? out : 1);
    if (!d && out) return CR_FAIL(87);
    if (h) { if (h->final) return CR_FAIL(NTE_BAD_HASH_STATE); md_add(&h->md, d, (size_t)n); }
    if (!b) {
        if (k->alg == CALG_RC4) rc4_run(&k->rc4, d, (size_t)n);
    } else {
        if (out > n) memset(d + n, (int)(out - n), (size_t)(out - n));
        else if (fin && n % b) return CR_FAIL(NTE_BAD_DATA);
        sym_blocks(k, d, out, 1);
    }
    *pl = out;
    if (fin) sym_reset(k);
    return 1;
}
static vb_i64 a_CryptDecrypt(args *x)
{
    emu_lasterr = 0;
    ckey *k = key_of(a_int(x, 0));
    chash *h = a_int(x, 1) ? hash_of(a_int(x, 1)) : 0;
    int fin = a_int(x, 2) != 0;
    vb_i32 fl = (vb_i32)a_int(x, 3);
    vb_i32 *pl = a_long(x, 5);
    if (!k || !pl || (a_int(x, 1) && !h)) return CR_FAIL(87);
    vb_i32 n = *pl;
    unsigned char *d = (unsigned char *)a_ptr(x, 4, n > 0 ? n : 1);
    if (!d && n) return CR_FAIL(87);
    if (k->rsa.n) {
        int kb = k->rsa.bytes;
        if (!k->rsa.d) return CR_FAIL(NTE_BAD_KEY);
        if (n != kb) return CR_FAIL(NTE_BAD_DATA);
        unsigned char c[2048], em[2048], m[2048];
        rev(c, d, kb);
        if (!rsa_op(&k->rsa, c, em, 1)) return CR_FAIL(NTE_BAD_DATA);
        int nm = rsa_unpad_dec(em, kb, m, (fl & 0x40) != 0);
        if (nm < 0) return CR_FAIL(NTE_BAD_DATA);
        memcpy(d, m, (size_t)nm);
        *pl = nm;
        return 1;
    }
    int b = k->blk;
    if (b && n % b) return CR_FAIL(NTE_BAD_DATA);
    if (!b) { if (k->alg == CALG_RC4) rc4_run(&k->rc4, d, (size_t)n); }
    else sym_blocks(k, d, n, 0);
    if (b && fin && k->padding == 1) {
        int pad = n ? d[n - 1] : 0, ok = pad >= 1 && pad <= b && pad <= n;
        for (int i = 0; ok && i < pad; i++) if (d[n - 1 - i] != pad) ok = 0;
        if (!ok) { sym_reset(k); return CR_FAIL(NTE_BAD_DATA); }
        n -= pad;
    }
    if (h) { if (h->final) return CR_FAIL(NTE_BAD_HASH_STATE); md_add(&h->md, d, (size_t)n); }
    *pl = n;
    if (fin) sym_reset(k);
    return 1;
}

/* ---------------------------------------------------------------- signatures: PKCS #1 v1.5, little-endian */
static vb_i64 a_CryptSignHash(args *x, int wide)
{
    (void)wide;
    emu_lasterr = 0;
    chash *h = hash_of(a_int(x, 0));
    vb_i32 spec = (vb_i32)a_int(x, 1), fl = (vb_i32)a_int(x, 3);
    vb_i32 *pl = a_long(x, 5);
    if (!h || !pl) return CR_FAIL(87);
    rsakey *r = spec == 2 ? &h->p->sig : spec == 1 ? &h->p->kx : 0;
    if (!r) return CR_FAIL(87);
    if (!r->n || !r->d) return CR_FAIL(NTE_BAD_KEYSET);
    int kb = r->bytes;
    if (x->a[4].kind == VBD_INT && x->a[4].i == 0) { *pl = kb; return 1; }
    if (*pl < kb) { *pl = kb; return CR_FAIL(234); }
    if (!hash_finish(h)) return CR_FAIL(NTE_BAD_HASH_STATE);
    int np; const unsigned char *pre = digest_info(h->alg == CALG_HMAC ? h->hmacalg : h->alg, &np);
    if (fl & 1) np = 0;                         /* CRYPT_NOHASHOID */
    unsigned char em[2048], s[2048];
    if (!pkcs1_sig_em(em, kb, pre, np, h->val, h->vlen) || !rsa_op(r, em, s, 1)) return CR_FAIL(NTE_BAD_LEN);
    unsigned char *d = (unsigned char *)a_ptr(x, 4, kb);
    if (!d) return CR_FAIL(87);
    rev(d, s, kb);
    *pl = kb;
    return 1;
}
static vb_i64 a_CryptSignHashA(args *x) { return a_CryptSignHash(x, 0); }
static vb_i64 a_CryptSignHashW(args *x) { return a_CryptSignHash(x, 1); }
static vb_i64 a_CryptVerifySignature(args *x)
{
    emu_lasterr = 0;
    chash *h = hash_of(a_int(x, 0));
    vb_i32 n = (vb_i32)a_int(x, 2), fl = (vb_i32)a_int(x, 5);
    ckey *k = key_of(a_int(x, 3));
    if (!h || !k) return CR_FAIL(87);
    if (!k->rsa.n) return CR_FAIL(NTE_BAD_KEY);
    int kb = k->rsa.bytes;
    const unsigned char *sig = n > 0 ? (const unsigned char *)a_ptr(x, 1, n) : 0;
    if (!sig) return CR_FAIL(87);
    if (n != kb) return CR_FAIL(NTE_BAD_SIGNATURE);
    if (!hash_finish(h)) return CR_FAIL(NTE_BAD_HASH_STATE);
    unsigned char s[2048], em[2048], want[2048];
    rev(s, sig, kb);
    if (!rsa_op(&k->rsa, s, em, 0)) return CR_FAIL(NTE_BAD_SIGNATURE);
    int np; const unsigned char *pre = digest_info(h->alg == CALG_HMAC ? h->hmacalg : h->alg, &np);
    if (fl & 1) np = 0;
    if (!pkcs1_sig_em(want, kb, pre, np, h->val, h->vlen) || memcmp(em, want, (size_t)kb)) return CR_FAIL(NTE_BAD_SIGNATURE);
    return 1;
}

#define CRYPT_APIS \
    { "advapi32", "CryptAcquireContextA", a_CryptAcquireContextA }, { "advapi32", "CryptAcquireContextW", a_CryptAcquireContextW }, \
    { "advapi32", "CryptAcquireContext", a_CryptAcquireContextA }, \
    { "advapi32", "CryptReleaseContext", a_CryptReleaseContext }, { "advapi32", "CryptContextAddRef", a_CryptContextAddRef }, \
    { "advapi32", "CryptGenRandom", a_CryptGenRandom }, \
    { "advapi32", "CryptEnumProvidersA", a_CryptEnumProvidersA }, { "advapi32", "CryptEnumProvidersW", a_CryptEnumProvidersW }, \
    { "advapi32", "CryptGetDefaultProviderA", a_CryptGetDefaultProviderA }, { "advapi32", "CryptGetDefaultProviderW", a_CryptGetDefaultProviderW }, \
    { "advapi32", "CryptGetProvParam", a_CryptGetProvParam }, \
    { "advapi32", "CryptCreateHash", a_CryptCreateHash }, { "advapi32", "CryptHashData", a_CryptHashData }, \
    { "advapi32", "CryptHashSessionKey", a_CryptHashSessionKey }, \
    { "advapi32", "CryptGetHashParam", a_CryptGetHashParam }, { "advapi32", "CryptSetHashParam", a_CryptSetHashParam }, \
    { "advapi32", "CryptDestroyHash", a_CryptDestroyHash }, { "advapi32", "CryptDuplicateHash", a_CryptDuplicateHash }, \
    { "advapi32", "CryptDeriveKey", a_CryptDeriveKey }, { "advapi32", "CryptGenKey", a_CryptGenKey }, \
    { "advapi32", "CryptGetUserKey", a_CryptGetUserKey }, { "advapi32", "CryptDestroyKey", a_CryptDestroyKey }, \
    { "advapi32", "CryptDuplicateKey", a_CryptDuplicateKey }, \
    { "advapi32", "CryptExportKey", a_CryptExportKey }, { "advapi32", "CryptImportKey", a_CryptImportKey }, \
    { "advapi32", "CryptGetKeyParam", a_CryptGetKeyParam }, { "advapi32", "CryptSetKeyParam", a_CryptSetKeyParam }, \
    { "advapi32", "CryptEncrypt", a_CryptEncrypt }, { "advapi32", "CryptDecrypt", a_CryptDecrypt }, \
    { "advapi32", "CryptSignHashA", a_CryptSignHashA }, { "advapi32", "CryptSignHashW", a_CryptSignHashW }, \
    { "advapi32", "CryptSignHash", a_CryptSignHashA }, \
    { "advapi32", "CryptVerifySignatureA", a_CryptVerifySignature }, { "advapi32", "CryptVerifySignatureW", a_CryptVerifySignature }, \
    { "advapi32", "CryptVerifySignature", a_CryptVerifySignature },
