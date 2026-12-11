/* cng.inc - bcrypt (CNG) and the procedures of libsodium that wqweto's mdTlsSodium (VbAsyncSocket) takes, on Linux
 * with OpenSSL (Phase 37; included by winapi.inc after crypt.inc / cert.inc / tlsthunk.inc). Handles of algorithms,
 * keys and secrets are numbers of their own; the blobs are those of Windows (BCRYPT_ECCKEY_BLOB, BCRYPT_RSAKEY_BLOB,
 * the PRIVATEKEYBLOB of CryptoAPI as CAPIPRIVATEBLOB); results are NTSTATUS.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#define ST_OK 0
#define ST_INVALID_HANDLE ((vb_i32)0xC0000008)
#define ST_INVALID_PARAMETER ((vb_i32)0xC000000D)
#define ST_BUFFER_TOO_SMALL ((vb_i32)0xC0000023)
#define ST_NOT_SUPPORTED ((vb_i32)0xC00000BB)
#define ST_NOT_FOUND ((vb_i32)0xC0000225)
#define ST_INVALID_SIGNATURE ((vb_i32)0xC000A000)
#define ST_AUTH_TAG_MISMATCH ((vb_i32)0xC000A002)
#define ST_NO_MEMORY ((vb_i32)0xC0000017)

enum { CA_HASH = 1, CA_SYM, CA_RSA, CA_ECDSA, CA_ECDH, CA_RNG };
typedef struct { int used, kind, hmac, ks, nid, mode; vb_i32 calg; char name[32]; } calgo;   /* ks: bytes of a curve;
                                                                                    nid 1034: X25519; mode: 0 CBC 1 GCM 2 ECB 3 CFB */
typedef struct {
    int used, kind, ks, nid, mode, priv; vb_i32 calg;
    unsigned char sym[64]; int nsym;            /* a symmetric key */
    unsigned char x[66], y[66], d[66];          /* a key of a curve (big-endian; X25519: x and d little-endian) */
    rsakey rsa;
} cbkey;
typedef struct { int used; unsigned char s[66]; int n; } csecret;
#define CNG_MAX 256
static calgo cgalg[CNG_MAX];
static cbkey cgkey[CNG_MAX];
static csecret cgsec[CNG_MAX];
#define HALG_BASE 0x00CA0000
#define HBKEY_BASE 0x00CB0000
#define HSEC_BASE 0x00CC0000
static calgo *alg_of(vb_i64 h) { vb_i64 i = (h - HALG_BASE) / 8; return h >= HALG_BASE && i < CNG_MAX && (h - HALG_BASE) % 8 == 0 && cgalg[i].used ? &cgalg[i] : 0; }
static cbkey *bkey_of(vb_i64 h) { vb_i64 i = (h - HBKEY_BASE) / 8; return h >= HBKEY_BASE && i < CNG_MAX && (h - HBKEY_BASE) % 8 == 0 && cgkey[i].used ? &cgkey[i] : 0; }
static csecret *sec_of(vb_i64 h) { vb_i64 i = (h - HSEC_BASE) / 8; return h >= HSEC_BASE && i < CNG_MAX && (h - HSEC_BASE) % 8 == 0 && cgsec[i].used ? &cgsec[i] : 0; }
static vb_i32 bkey_new(cbkey **out)
{
    for (int i = 0; i < CNG_MAX; i++) if (!cgkey[i].used) { memset(&cgkey[i], 0, sizeof cgkey[i]); cgkey[i].used = 1; *out = &cgkey[i]; return HBKEY_BASE + 8 * i; }
    return 0;
}
static void bkey_drop(cbkey *k) { rsa_free(&k->rsa); memset(k, 0, sizeof *k); }

/* a wide string argument (a StrPtr, or a String ByVal), as ASCII */
static void cng_name(args *x, int i, char *out, size_t n)
{
    const vb_wchar *w = a_wstr(x, i, 1);
    size_t k = 0;
    if (w) for (; w[k] && k < n - 1; k++) out[k] = (char)(w[k] < 128 ? w[k] : '?');
    out[k] = 0;
}
static void cng_wname_at(vb_i32 addr, char *out, size_t n)
{
    const vb_wchar *w = addr ? (const vb_wchar *)vb_ptr_try(addr, 2) : 0;
    size_t k = 0;
    if (w) for (; w[k] && k < n - 1; k++) out[k] = (char)(w[k] < 128 ? w[k] : '?');
    out[k] = 0;
}
static void cng_put32(args *x, int i, vb_i32 v) { vb_i32 *p = (vb_i32 *)a_ptr(x, i, 4); if (p) *p = v; }
static vb_i32 hash_calg(const char *n)
{
    return !strcasecmp(n, "SHA1") ? CALG_SHA1 : !strcasecmp(n, "SHA256") ? CALG_SHA_256 : !strcasecmp(n, "SHA384") ? CALG_SHA_384 :
           !strcasecmp(n, "SHA512") ? CALG_SHA_512 : !strcasecmp(n, "MD5") ? CALG_MD5 : !strcasecmp(n, "MD4") ? CALG_MD4 :
           !strcasecmp(n, "MD2") ? CALG_MD2 : 0;
}

/* BCryptOpenAlgorithmProvider(phAlgorithm, pszAlgId, pszImplementation, dwFlags) */
static vb_i64 b_OpenAlgorithmProvider(args *x)
{
    char n[32]; cng_name(x, 1, n, sizeof n);
    if (!cr_load()) return ST_NOT_FOUND;
    calgo a; memset(&a, 0, sizeof a);
    a.used = 1; snprintf(a.name, sizeof a.name, "%s", n);
    a.hmac = (a_int(x, 3) & 8) != 0;
    if ((a.calg = hash_calg(n))) a.kind = CA_HASH;
    else if (!strcasecmp(n, "AES")) { a.kind = CA_SYM; a.calg = CALG_AES; }
    else if (!strcasecmp(n, "3DES")) { a.kind = CA_SYM; a.calg = CALG_3DES; }
    else if (!strcasecmp(n, "3DES_112")) { a.kind = CA_SYM; a.calg = CALG_3DES_112; }
    else if (!strcasecmp(n, "DES")) { a.kind = CA_SYM; a.calg = CALG_DES; }
    else if (!strcasecmp(n, "RC4")) { a.kind = CA_SYM; a.calg = CALG_RC4; a.mode = 4; }
    else if (!strcasecmp(n, "RSA")) a.kind = CA_RSA;
    else if (!strcasecmp(n, "RNG")) a.kind = CA_RNG;
    else if (!strncasecmp(n, "ECDSA", 5) || !strncasecmp(n, "ECDH", 4)) {
        a.kind = toupper((unsigned char)n[2]) == 'D' && toupper((unsigned char)n[3]) == 'S' ? CA_ECDSA : CA_ECDH;
        const char *c = strchr(n, '_');
        if (!c) a.ks = 0;                       /* (the curve with ECCCurveName) */
        else if (!strcasecmp(c, "_P256")) { a.ks = 32; a.nid = 415; }
        else if (!strcasecmp(c, "_P384")) { a.ks = 48; a.nid = 715; }
        else if (!strcasecmp(c, "_P521")) { a.ks = 66; a.nid = 716; }
        else return ST_NOT_FOUND;
    } else return ST_NOT_FOUND;
    for (int i = 0; i < CNG_MAX; i++) if (!cgalg[i].used) { cgalg[i] = a; cng_put32(x, 0, HALG_BASE + 8 * i); return ST_OK; }
    return ST_NO_MEMORY;
}
static vb_i64 b_CloseAlgorithmProvider(args *x)
{
    calgo *a = alg_of(a_int(x, 0));
    if (!a) return ST_INVALID_HANDLE;
    memset(a, 0, sizeof *a);
    return ST_OK;
}
/* BCryptSetProperty(hObject, pszProperty, pbInput, cbInput, dwFlags): ChainingMode, ECCCurveName */
static vb_i64 b_SetProperty(args *x)
{
    char p[32], v[40]; cng_name(x, 1, p, sizeof p);
    vb_i64 h = a_int(x, 0);
    calgo *a = alg_of(h); cbkey *k = a ? 0 : bkey_of(h);
    if (!a && !k) return ST_INVALID_HANDLE;
    cng_name(x, 2, v, sizeof v);
    if (!strcasecmp(p, "ChainingMode")) {
        int m = !strcasecmp(v, "ChainingModeCBC") ? 0 : !strcasecmp(v, "ChainingModeGCM") ? 1 : !strcasecmp(v, "ChainingModeECB") ? 2 :
                !strcasecmp(v, "ChainingModeCFB") ? 3 : -1;
        if (m < 0) return ST_NOT_SUPPORTED;
        if (a) a->mode = m; else k->mode = m;
        return ST_OK;
    }
    if (!strcasecmp(p, "ECCCurveName") && a && (a->kind == CA_ECDH || a->kind == CA_ECDSA)) {
        if (!strcasecmp(v, "Curve25519") && a->kind == CA_ECDH) { a->ks = 32; a->nid = 1034; }
        else if (!strcasecmp(v, "nistP256") || !strcasecmp(v, "secP256r1")) { a->ks = 32; a->nid = 415; }
        else if (!strcasecmp(v, "nistP384") || !strcasecmp(v, "secP384r1")) { a->ks = 48; a->nid = 715; }
        else if (!strcasecmp(v, "nistP521") || !strcasecmp(v, "secP521r1")) { a->ks = 66; a->nid = 716; }
        else return ST_NOT_SUPPORTED;
        return ST_OK;
    }
    return ST_NOT_SUPPORTED;
}
/* BCryptGetProperty(hObject, pszProperty, pbOutput, cbOutput, pcbResult, dwFlags) */
static vb_i64 b_GetProperty(args *x)
{
    char p[32]; cng_name(x, 1, p, sizeof p);
    vb_i64 h = a_int(x, 0);
    calgo *a = alg_of(h); cbkey *k = a ? 0 : bkey_of(h);
    if (!a && !k) return ST_INVALID_HANDLE;
    vb_i32 calg = a ? a->calg : k->calg;
    int kind = a ? a->kind : k->kind;
    unsigned char b[16]; int n = 4; vb_i32 v = 0;
    int hs = 0, hb = 64;
    if (kind == CA_HASH) md_name(calg, &hs, &hb);
    if (!strcasecmp(p, "ObjectLength")) v = kind == CA_HASH ? 0x1A0 : 0x28E;
    else if (!strcasecmp(p, "HashDigestLength") && kind == CA_HASH) v = hs;
    else if (!strcasecmp(p, "BlockLength")) v = kind == CA_HASH ? hb : calg == CALG_AES ? 16 : calg == CALG_RC4 ? 1 : 8;
    else if (!strcasecmp(p, "KeyLength") && k) v = k->kind == CA_SYM ? k->nsym * 8 : k->kind == CA_RSA ? k->rsa.bytes * 8 : k->ks * 8;
    else if (!strcasecmp(p, "AuthTagLength")) { vb_i32 t[3] = { 12, 16, 1 }; memcpy(b, t, 12); n = 12; }
    else return ST_NOT_SUPPORTED;
    if (n == 4) memcpy(b, &v, 4);
    cng_put32(x, 4, n);
    vb_i32 cb = (vb_i32)a_int(x, 3);
    unsigned char *o = (unsigned char *)a_ptr(x, 2, n);
    if (!o) return ST_OK;
    if (cb < n) return ST_BUFFER_TOO_SMALL;
    memcpy(o, b, (size_t)n);
    return ST_OK;
}
/* BCryptGenerateSymmetricKey(hAlgorithm, phKey, pbKeyObject, cbKeyObject, pbSecret, cbSecret, dwFlags) */
static vb_i64 b_GenerateSymmetricKey(args *x)
{
    calgo *a = alg_of(a_int(x, 0));
    if (!a || a->kind != CA_SYM) return ST_INVALID_HANDLE;
    vb_i32 n = (vb_i32)a_int(x, 5);
    const unsigned char *s = n > 0 ? (const unsigned char *)a_ptr(x, 4, n) : 0;
    if (!s || n > 64) return ST_INVALID_PARAMETER;
    if (a->calg == CALG_AES && n != 16 && n != 24 && n != 32) return ST_INVALID_PARAMETER;
    cbkey *k; vb_i32 h = bkey_new(&k);
    if (!h) return ST_NO_MEMORY;
    k->kind = CA_SYM; k->calg = a->calg; k->mode = a->mode;
    memcpy(k->sym, s, (size_t)n); k->nsym = n;
    cng_put32(x, 1, h);
    return ST_OK;
}
static const char *cng_cipher(const cbkey *k)
{
    static char nm[32];
    if (k->calg == CALG_AES) {
        static const char *m[] = { "CBC", "GCM", "ECB", "CFB" };
        snprintf(nm, sizeof nm, "AES-%d-%s", k->nsym * 8, m[k->mode & 3]);
        return nm;
    }
    if (k->calg == CALG_RC4) return "RC4";
    const char *b = k->calg == CALG_DES ? "DES" : k->nsym == 16 ? "DES-EDE" : "DES-EDE3";
    snprintf(nm, sizeof nm, "%s%s", b, k->mode == 2 ? "-ECB" : k->mode == 3 ? "-CFB" : k->calg == CALG_DES ? "-CBC" : "-CBC");
    return nm;
}
/* BCryptEncrypt / BCryptDecrypt(hKey, pbInput, cbInput, pPaddingInfo, pbIV, cbIV, pbOutput, cbOutput, pcbResult,
   dwFlags): a symmetric key (BCRYPT_BLOCK_PADDING 1; GCM: BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO, one call), or RSA
   (BCRYPT_PAD_PKCS1 2, BCRYPT_PAD_OAEP 4 with SHA-1) */
static vb_i64 b_crypt(args *x, int enc)
{
    cbkey *k = bkey_of(a_int(x, 0));
    if (!k) return ST_INVALID_HANDLE;
    vb_i32 n = (vb_i32)a_int(x, 2), cbo = (vb_i32)a_int(x, 7), fl = (vb_i32)a_int(x, 9);
    const unsigned char *in = n > 0 ? (const unsigned char *)a_ptr(x, 1, n) : 0;
    if (n > 0 && !in) return ST_INVALID_PARAMETER;
    if (k->kind == CA_RSA) {
        int kb = k->rsa.bytes;
        if (!enc && !k->rsa.d) return ST_INVALID_PARAMETER;
        unsigned char *em = (unsigned char *)calloc(1, (size_t)kb), *m = (unsigned char *)calloc(1, (size_t)kb);
        vb_i32 r = ST_OK, outn = 0;
        if (enc) {
            outn = kb;
            unsigned char *o = cbo >= kb ? (unsigned char *)a_ptr(x, 6, kb) : 0;
            if (o) {
                if (!rsa_pad_enc(em, kb, in, n, (fl & 4) != 0) || !rsa_op(&k->rsa, em, o, 0)) r = ST_INVALID_PARAMETER;
            } else if (a_int(x, 6) || x->a[6].kind == VBD_PTR) r = ST_BUFFER_TOO_SMALL;
        } else {
            if (n != kb || !rsa_op(&k->rsa, in, em, 1)) r = ST_INVALID_PARAMETER;
            else if ((outn = rsa_unpad_dec(em, kb, m, (fl & 4) != 0)) < 0) r = ST_INVALID_PARAMETER;
            else { unsigned char *o = outn > 0 ? (unsigned char *)a_ptr(x, 6, outn) : 0; if (o && cbo >= outn) memcpy(o, m, (size_t)outn); else if (o) r = ST_BUFFER_TOO_SMALL; }
        }
        free(em); free(m);
        cng_put32(x, 8, outn < 0 ? 0 : outn);
        return r;
    }
    if (k->kind != CA_SYM) return ST_INVALID_PARAMETER;
    void *c = cr_EVP_CIPHER_fetch(0, cng_cipher(k), 0);
    if (!c) return ST_NOT_SUPPORTED;
    if (k->mode == 1) {                         /* GCM */
        const unsigned char *pi = (const unsigned char *)a_ptr(x, 3, 64);
        if (!pi) return ST_INVALID_PARAMETER;
        vb_i32 f[16]; memcpy(f, pi, 64);
        const unsigned char *nonce = cr_mem(f[2], f[3]), *ad = f[5] > 0 ? cr_mem(f[4], f[5]) : 0;
        unsigned char *tag = (unsigned char *)(intptr_t)0;
        if (f[6]) tag = (unsigned char *)vb_ptr_try(f[6], f[7] > 0 ? f[7] : 16);
        if (!nonce || !tag) return ST_INVALID_PARAMETER;
        unsigned char *o = n > 0 ? (unsigned char *)a_ptr(x, 6, n) : 0;
        cng_put32(x, 8, n);
        if (n > 0 && !o) return ST_OK;
        if (cbo < n) return ST_BUFFER_TOO_SMALL;
        char nm[16]; snprintf(nm, sizeof nm, "AES-%d-GCM", k->nsym * 8);
        unsigned char *tmp = (unsigned char *)malloc((size_t)n + 16);
        int ok = aead(nm, enc, k->sym, nonce, ad, f[5], in, n, tmp, tag);   /* (12-byte nonces, 16-byte tags) */
        if (ok && n > 0) memcpy(o, tmp, (size_t)n);
        free(tmp);
        return ok ? ST_OK : enc ? ST_INVALID_PARAMETER : ST_AUTH_TAG_MISMATCH;
    }
    int pad = (fl & 1) != 0, bs = k->calg == CALG_RC4 ? 1 : k->calg == CALG_AES ? 16 : 8;
    vb_i32 outn = enc ? (pad ? (n / bs + 1) * bs : n) : n;
    if (!pad && bs > 1 && n % bs) return ST_INVALID_PARAMETER;
    unsigned char *o = outn > 0 ? (unsigned char *)a_ptr(x, 6, outn) : 0;
    if (!o) { cng_put32(x, 8, outn); return ST_OK; }
    if (cbo < (enc ? outn : (pad ? n - bs : n)) && !(cbo >= 0 && !enc && pad && cbo >= n - bs)) { cng_put32(x, 8, outn); return ST_BUFFER_TOO_SMALL; }
    vb_i32 niv = (vb_i32)a_int(x, 5);
    unsigned char *iv = niv > 0 ? (unsigned char *)a_ptr(x, 4, niv) : 0;
    void *ctx = cr_EVP_CIPHER_CTX_new();
    unsigned char *tmp = (unsigned char *)malloc((size_t)n + 32);
    int o1 = 0, o2 = 0;
    int ok = cr_EVP_CipherInit_ex(ctx, c, 0, k->sym, k->mode == 2 ? 0 : iv, enc) == 1;
    if (ok) cr_EVP_CIPHER_CTX_set_padding(ctx, pad);
    ok = ok && (n == 0 || cr_EVP_CipherUpdate(ctx, tmp, &o1, in, n) == 1) && cr_EVP_CipherFinal_ex(ctx, tmp + o1, &o2) == 1;
    if (ok) {
        memcpy(o, tmp, (size_t)(o1 + o2));
        /* the IV goes on (CBC: the last block of the cipher text), as Windows leaves it */
        if (iv && niv == bs && k->mode == 0 && n >= bs) memcpy(iv, enc ? tmp + o1 + o2 - bs : in + n - bs, (size_t)bs);
    }
    free(tmp);
    cr_EVP_CIPHER_CTX_free(ctx);
    cng_put32(x, 8, ok ? o1 + o2 : 0);
    return ok ? ST_OK : ST_INVALID_PARAMETER;
}
static vb_i64 b_Encrypt(args *x) { return b_crypt(x, 1); }
static vb_i64 b_Decrypt(args *x) { return b_crypt(x, 0); }

/* the public point of a key of a curve from its private one */
static int ec_fill_public(cbkey *k)
{
    if (k->nid == 1034) { unsigned char p[32]; if (!x25519(p, k->d, 0)) return 0; memcpy(k->x, p, 32); return 1; }
    unsigned char pub[133];
    if (!ec_make_key(k->nid, k->ks, pub, k->d)) return 0;
    memcpy(k->x, pub + 1, (size_t)k->ks); memcpy(k->y, pub + 1 + k->ks, (size_t)k->ks);
    return 1;
}
/* BCryptGenerateKeyPair(hAlgorithm, phKey, dwLength, dwFlags), BCryptFinalizeKeyPair(hKey, dwFlags) */
static vb_i64 b_GenerateKeyPair(args *x)
{
    calgo *a = alg_of(a_int(x, 0));
    if (!a || (a->kind != CA_RSA && a->kind != CA_ECDH && a->kind != CA_ECDSA)) return ST_INVALID_HANDLE;
    vb_i32 bits = (vb_i32)a_int(x, 2);
    cbkey *k; vb_i32 h = bkey_new(&k);
    if (!h) return ST_NO_MEMORY;
    k->kind = a->kind; k->ks = a->ks; k->nid = a->nid; k->priv = 1;
    if (a->kind == CA_RSA) k->ks = bits / 8;
    else if (!a->ks) { bkey_drop(k); return ST_INVALID_PARAMETER; }
    cng_put32(x, 1, h);
    return ST_OK;
}
static vb_i64 b_FinalizeKeyPair(args *x)
{
    cbkey *k = bkey_of(a_int(x, 0));
    if (!k) return ST_INVALID_HANDLE;
    if (k->kind == CA_RSA) return rsa_generate(&k->rsa, k->ks * 8) ? ST_OK : ST_INVALID_PARAMETER;
    for (int t = 0; t < 32; t++) {
        cr_random(k->d, k->ks);
        if (k->nid == 1034) { k->d[0] &= 0xF8; k->d[31] = (k->d[31] & 0x7F) | 0x40; }
        if (k->nid == 716) k->d[0] &= 1;
        if (ec_fill_public(k)) return ST_OK;
    }
    return ST_INVALID_PARAMETER;
}
#define ECC_PUB_MAGIC(nid, dsa) ((nid) == 415 ? ((dsa) ? 0x31534345 : 0x314B4345) : (nid) == 715 ? ((dsa) ? 0x33534345 : 0x334B4345) : \
                                 (nid) == 716 ? ((dsa) ? 0x35534345 : 0x354B4345) : 0x504B4345)
/* BCryptExportKey(hKey, hExportKey, pszBlobType, pbOutput, cbOutput, pcbResult, dwFlags) */
static vb_i64 b_ExportKey(args *x)
{
    cbkey *k = bkey_of(a_int(x, 0));
    if (!k) return ST_INVALID_HANDLE;
    char t[32]; cng_name(x, 2, t, sizeof t);
    unsigned char b[2600]; int n = 0;
    int priv = strstr(t, "PRIVATE") != 0;
    if (priv && !k->priv) return ST_INVALID_PARAMETER;
    if (!strncasecmp(t, "ECC", 3) && (k->kind == CA_ECDH || k->kind == CA_ECDSA)) {
        vb_i32 mg = ECC_PUB_MAGIC(k->nid, k->kind == CA_ECDSA) + (priv ? (k->nid == 1034 ? 0x06000000 : 0x01000000) : 0);
        vb_i32 cb = k->ks;
        memcpy(b, &mg, 4); memcpy(b + 4, &cb, 4);
        memcpy(b + 8, k->x, (size_t)cb); memcpy(b + 8 + cb, k->y, (size_t)cb);
        n = 8 + 2 * cb;
        if (priv) { memcpy(b + n, k->d, (size_t)cb); n += cb; }
    } else if (k->kind == CA_RSA && (!strcasecmp(t, "CAPIPRIVATEBLOB") || !strcasecmp(t, "CAPIPUBLICBLOB") || !strcasecmp(t, "LEGACY_RSAPRIVATE_BLOB") || !strcasecmp(t, "LEGACY_RSAPUBLIC_BLOB"))) {
        n = rsa_to_blob(&k->rsa, CALG_RSA_KEYX, priv, b);
    } else if (k->kind == CA_RSA && !strncasecmp(t, "RSA", 3)) {
        int full = !strcasecmp(t, "RSAFULLPRIVATEBLOB"), kb = k->rsa.bytes, hb = kb / 2;
        unsigned char eb[4] = { (unsigned char)(k->rsa.e >> 24), (unsigned char)(k->rsa.e >> 16), (unsigned char)(k->rsa.e >> 8), (unsigned char)k->rsa.e };
        int ne = 4, s = 0; while (s < 3 && !eb[s]) s++; ne -= s;
        vb_i32 h[6] = { priv ? (full ? 0x33415352 : 0x32415352) : 0x31415352, kb * 8, ne, kb, priv ? hb : 0, priv ? hb : 0 };
        memcpy(b, h, 24); n = 24;
        memcpy(b + n, eb + s, (size_t)ne); n += ne;
        memcpy(b + n, k->rsa.n, (size_t)kb); n += kb;
        if (priv) {
            memcpy(b + n, k->rsa.p, (size_t)hb); n += hb; memcpy(b + n, k->rsa.q, (size_t)hb); n += hb;
            if (full) {
                memcpy(b + n, k->rsa.dp, (size_t)hb); n += hb; memcpy(b + n, k->rsa.dq, (size_t)hb); n += hb;
                memcpy(b + n, k->rsa.qi, (size_t)hb); n += hb; memcpy(b + n, k->rsa.d, (size_t)kb); n += kb;
            }
        }
    } else return ST_NOT_SUPPORTED;
    cng_put32(x, 5, n);
    vb_i32 cbo = (vb_i32)a_int(x, 4);
    unsigned char *o = (x->a[3].kind == VBD_INT && !x->a[3].i) ? 0 : (unsigned char *)a_ptr(x, 3, n);
    if (!o) return ST_OK;
    if (cbo < n) return ST_BUFFER_TOO_SMALL;
    memcpy(o, b, (size_t)n);
    return ST_OK;
}
/* BCryptImportKeyPair(hAlgorithm, hImportKey, pszBlobType, phKey, pbInput, cbInput, dwFlags) */
static vb_i64 b_ImportKeyPair(args *x)
{
    calgo *a = alg_of(a_int(x, 0));
    if (!a) return ST_INVALID_HANDLE;
    char t[32]; cng_name(x, 2, t, sizeof t);
    vb_i32 n = (vb_i32)a_int(x, 5);
    const unsigned char *in = n > 0 ? (const unsigned char *)a_ptr(x, 4, n) : 0;
    if (!in || n < 8) return ST_INVALID_PARAMETER;
    cbkey *k; vb_i32 h = bkey_new(&k);
    if (!h) return ST_NO_MEMORY;
    k->kind = a->kind; k->nid = a->nid; k->ks = a->ks;
    int ok = 0;
    if (!strncasecmp(t, "ECC", 3) && (a->kind == CA_ECDH || a->kind == CA_ECDSA)) {
        vb_i32 mg, cb; memcpy(&mg, in, 4); memcpy(&cb, in + 4, 4);
        k->priv = strstr(t, "PRIVATE") != 0;
        if (!k->nid) {                          /* the generic ECDH of a curve named on the algorithm */
            k->nid = a->nid; k->ks = a->ks;
        }
        if (k->ks && cb == k->ks && n >= 8 + (k->priv ? 3 : 2) * cb && cb <= 66) {
            memcpy(k->x, in + 8, (size_t)cb); memcpy(k->y, in + 8 + cb, (size_t)cb);
            if (k->priv) memcpy(k->d, in + 8 + 2 * cb, (size_t)cb);
            ok = 1;
        }
    } else if (a->kind == CA_RSA && (!strcasecmp(t, "CAPIPRIVATEBLOB") || !strcasecmp(t, "CAPIPUBLICBLOB") || !strcasecmp(t, "LEGACY_RSAPRIVATE_BLOB") || !strcasecmp(t, "LEGACY_RSAPUBLIC_BLOB"))) {
        vb_i32 alg; int priv;
        ok = rsa_from_blob(&k->rsa, in, n, &alg, &priv);
        k->priv = priv; k->ks = k->rsa.bytes;
    } else if (a->kind == CA_RSA && !strncasecmp(t, "RSA", 3) && n >= 24) {
        vb_i32 hd[6]; memcpy(hd, in, 24);
        int kb = hd[3], ne = hd[2], hb = hd[4], pos = 24;
        if (kb > 0 && kb <= 2048 && ne > 0 && ne <= 8 && n >= 24 + ne + kb) {
            rsakey *r = &k->rsa;
            r->bytes = kb; r->e = 0;
            for (int i = 0; i < ne; i++) r->e = r->e << 8 | in[pos + i];
            pos += ne;
            r->n = (unsigned char *)malloc((size_t)kb); memcpy(r->n, in + pos, (size_t)kb); pos += kb;
            ok = 1;
            if (hd[0] != 0x31415352 && hb > 0 && n >= pos + 2 * hb) {
                r->p = (unsigned char *)calloc(1, (size_t)kb / 2); r->q = (unsigned char *)calloc(1, (size_t)kb / 2);
                memcpy(r->p + kb / 2 - hb, in + pos, (size_t)hb); pos += hb; memcpy(r->q + kb / 2 - hb, in + pos, (size_t)hb); pos += hb;
                k->priv = 1;
                if (hd[0] == 0x33415352 && n >= pos + 3 * hb + kb) {
                    r->dp = (unsigned char *)malloc((size_t)hb); memcpy(r->dp, in + pos, (size_t)hb); pos += hb;
                    r->dq = (unsigned char *)malloc((size_t)hb); memcpy(r->dq, in + pos, (size_t)hb); pos += hb;
                    r->qi = (unsigned char *)malloc((size_t)hb); memcpy(r->qi, in + pos, (size_t)hb); pos += hb;
                    r->d = (unsigned char *)malloc((size_t)kb); memcpy(r->d, in + pos, (size_t)kb);
                } else {                        /* d = e^-1 mod (p-1)(q-1) */
                    void *ctx = cr_BN_CTX_new(), *p = cr_BN_bin2bn(r->p, kb / 2, 0), *q = cr_BN_bin2bn(r->q, kb / 2, 0), *one = cr_BN_new();
                    unsigned char eb[4] = { (unsigned char)(r->e >> 24), (unsigned char)(r->e >> 16), (unsigned char)(r->e >> 8), (unsigned char)r->e };
                    void *e = cr_BN_bin2bn(eb, 4, 0), *phi = cr_BN_new(), *d;
                    cr_BN_set_word(one, 1); cr_BN_sub(p, p, one); cr_BN_sub(q, q, one); cr_BN_mul(phi, p, q, ctx);
                    d = cr_BN_mod_inverse(0, e, phi, ctx);
                    r->d = (unsigned char *)calloc(1, (size_t)kb);
                    if (d) { cr_BN_bn2binpad(d, r->d, kb); cr_BN_free(d); } else ok = 0;
                    cr_BN_free(p); cr_BN_free(q); cr_BN_free(one); cr_BN_free(e); cr_BN_free(phi); cr_BN_CTX_free(ctx);
                }
            }
            k->ks = kb;
        }
    }
    if (!ok) { bkey_drop(k); return ST_INVALID_PARAMETER; }
    cng_put32(x, 3, h);
    return ST_OK;
}
static vb_i64 b_DestroyKey(args *x) { cbkey *k = bkey_of(a_int(x, 0)); if (!k) return ST_INVALID_HANDLE; bkey_drop(k); return ST_OK; }
static vb_i64 b_DestroySecret(args *x) { csecret *s = sec_of(a_int(x, 0)); if (!s) return ST_INVALID_HANDLE; memset(s, 0, sizeof *s); return ST_OK; }

/* EMSA-PSS (RFC 8017 9.1.1) with MGF1 of the same hash, of a hash already made */
static int pss_encode(unsigned char *em, int embits, vb_i32 alg, const unsigned char *mh, int hl, int sl)
{
    int emlen = (embits + 7) / 8;
    if (emlen < hl + sl + 2) return 0;
    unsigned char salt[64], mp[8 + 64 + 64], h[64];
    cr_random(salt, sl);
    memset(mp, 0, 8); memcpy(mp + 8, mh, (size_t)hl); memcpy(mp + 8 + hl, salt, (size_t)sl);
    md_once(alg, mp, (size_t)(8 + hl + sl), h);
    int dl = emlen - hl - 1;
    unsigned char *db = (unsigned char *)calloc(1, (size_t)dl), *mask = (unsigned char *)malloc((size_t)dl);
    db[dl - sl - 1] = 1; memcpy(db + dl - sl, salt, (size_t)sl);
    mgf1(alg, h, hl, mask, dl);
    for (int i = 0; i < dl; i++) db[i] ^= mask[i];
    db[0] &= (unsigned char)(0xFF >> (8 * emlen - embits));
    memcpy(em, db, (size_t)dl); memcpy(em + dl, h, (size_t)hl); em[emlen - 1] = 0xBC;
    free(db); free(mask);
    return emlen;
}
static int pss_verify(const unsigned char *em, int embits, vb_i32 alg, const unsigned char *mh, int hl, int sl)
{
    int emlen = (embits + 7) / 8;
    if (emlen < hl + sl + 2 || em[emlen - 1] != 0xBC) return -1;   /* (not a PSS encoding: Windows' INVALID_PARAMETER) */
    int dl = emlen - hl - 1;
    const unsigned char *h = em + dl;
    unsigned char *db = (unsigned char *)malloc((size_t)dl), mp[8 + 64 + 64], h2[64];
    mgf1(alg, h, hl, db, dl);
    for (int i = 0; i < dl; i++) db[i] ^= em[i];
    db[0] &= (unsigned char)(0xFF >> (8 * emlen - embits));
    int ok = 1;
    for (int i = 0; i < dl - sl - 1; i++) if (db[i]) ok = -1;
    if (db[dl - sl - 1] != 1) ok = -1;
    if (ok < 0) { free(db); return -1; }
    memset(mp, 0, 8); memcpy(mp + 8, mh, (size_t)hl); memcpy(mp + 8 + hl, db + dl - sl, (size_t)sl);
    md_once(alg, mp, (size_t)(8 + hl + sl), h2);
    if (memcmp(h, h2, (size_t)hl)) ok = 0;
    free(db);
    return ok;
}
static int rsa_bits_of(const rsakey *r) { int b = r->bytes * 8; for (int i = 0; i < r->bytes && !r->n[i]; i++) b -= 8; if (r->bytes && r->n) { int i = 0; while (i < r->bytes && !r->n[i]) i++; if (i < r->bytes) { unsigned c = r->n[i]; int z = 0; while (!(c & 0x80)) { c <<= 1; z++; } b -= z; } } return b; }
/* the padding information of a signature: its hash (BCRYPT_PKCS1_PADDING_INFO / BCRYPT_PSS_PADDING_INFO) */
static vb_i32 pad_info(args *x, int i, int *salt)
{
    const vb_i32 *pi = (x->a[i].kind == VBD_INT && !x->a[i].i) ? 0 : (const vb_i32 *)a_ptr(x, i, 8);
    if (!pi) return 0;
    char n[16]; cng_wname_at(pi[0], n, sizeof n);
    if (salt) *salt = pi[1];
    return hash_calg(n);
}
/* BCryptSignHash(hKey, pPaddingInfo, pbInput, cbInput, pbOutput, cbOutput, pcbResult, dwFlags) */
static vb_i64 b_SignHash(args *x)
{
    cbkey *k = bkey_of(a_int(x, 0));
    if (!k || !k->priv) return ST_INVALID_HANDLE;
    vb_i32 nh = (vb_i32)a_int(x, 3), cbo = (vb_i32)a_int(x, 5), fl = (vb_i32)a_int(x, 7);
    const unsigned char *hsh = nh > 0 ? (const unsigned char *)a_ptr(x, 2, nh) : 0;
    if (!hsh) return ST_INVALID_PARAMETER;
    int sz = k->kind == CA_RSA ? k->rsa.bytes : 2 * k->ks;
    cng_put32(x, 6, sz);
    unsigned char *o = (x->a[4].kind == VBD_INT && !x->a[4].i) ? 0 : (unsigned char *)a_ptr(x, 4, sz);
    if (!o) return ST_OK;
    if (cbo < sz) return ST_BUFFER_TOO_SMALL;
    if (k->kind == CA_RSA) {
        unsigned char *em = (unsigned char *)calloc(1, (size_t)sz);
        int ok = 0, salt = 0;
        vb_i32 alg = pad_info(x, 1, &salt);
        if (fl & 8) {                           /* BCRYPT_PAD_PSS */
            int bits = rsa_bits_of(&k->rsa), hl = 0;
            md_name(alg, &hl, 0);
            int off = sz - (bits - 1 + 7) / 8;
            ok = alg && hl == nh && pss_encode(em + off, bits - 1, alg, hsh, hl, salt) && rsa_op(&k->rsa, em, o, 1);
        } else {                                /* BCRYPT_PAD_PKCS1 (no hash: the bytes as they are) */
            int np = 0; const unsigned char *pre = alg ? digest_info(alg, &np) : (const unsigned char *)"";
            ok = pkcs1_sig_em(em, sz, pre, np, hsh, nh) && rsa_op(&k->rsa, em, o, 1);
        }
        free(em);
        return ok ? ST_OK : ST_INVALID_PARAMETER;
    }
    if (k->kind != CA_ECDSA && k->kind != CA_ECDH) return ST_NOT_SUPPORTED;
    void *ek;
    if (!ec_key_of(k->nid, k->d, k->ks, &ek)) return ST_INVALID_PARAMETER;
    void *s = cr_ECDSA_do_sign(hsh, nh, ek);
    int ok = 0;
    if (s) {
        const void *r = 0, *ss = 0;
        cr_ECDSA_SIG_get0(s, &r, &ss);
        ok = cr_BN_bn2binpad(r, o, k->ks) == k->ks && cr_BN_bn2binpad(ss, o + k->ks, k->ks) == k->ks;
        cr_ECDSA_SIG_free(s);
    }
    cr_EC_KEY_free(ek);
    return ok ? ST_OK : ST_INVALID_PARAMETER;
}
/* BCryptVerifySignature(hKey, pPaddingInfo, pbHash, cbHash, pbSignature, cbSignature, dwFlags) */
static vb_i64 b_VerifySignature(args *x)
{
    cbkey *k = bkey_of(a_int(x, 0));
    if (!k) return ST_INVALID_HANDLE;
    vb_i32 nh = (vb_i32)a_int(x, 3), ns = (vb_i32)a_int(x, 5), fl = (vb_i32)a_int(x, 6);
    const unsigned char *hsh = nh > 0 ? (const unsigned char *)a_ptr(x, 2, nh) : 0, *sg = ns > 0 ? (const unsigned char *)a_ptr(x, 4, ns) : 0;
    if (!hsh || !sg) return ST_INVALID_PARAMETER;
    if (k->kind == CA_RSA) {
        int sz = k->rsa.bytes, salt = 0, ok = 0;
        if (ns != sz) return ST_INVALID_SIGNATURE;
        vb_i32 alg = pad_info(x, 1, &salt);
        unsigned char *em = (unsigned char *)calloc(1, (size_t)sz), *ex = (unsigned char *)calloc(1, (size_t)sz);
        if (rsa_op(&k->rsa, sg, em, 0)) {
            if (fl & 8) {
                int bits = rsa_bits_of(&k->rsa), hl = 0; md_name(alg, &hl, 0);
                ok = alg ? pss_verify(em + sz - (bits - 1 + 7) / 8, bits - 1, alg, hsh, hl, salt) : 0;
                if (ok < 0) { free(em); free(ex); return ST_INVALID_PARAMETER; }
            }
            else { int np = 0; const unsigned char *pre = alg ? digest_info(alg, &np) : (const unsigned char *)""; ok = pkcs1_sig_em(ex, sz, pre, np, hsh, nh) && !memcmp(em, ex, (size_t)sz); }
        }
        free(em); free(ex);
        return ok ? ST_OK : ST_INVALID_SIGNATURE;
    }
    if (ns != 2 * k->ks) return ST_INVALID_SIGNATURE;
    unsigned char pub[133]; pub[0] = 4; memcpy(pub + 1, k->x, (size_t)k->ks); memcpy(pub + 1 + k->ks, k->y, (size_t)k->ks);
    void *ek = cr_EC_KEY_new_by_curve_name(k->nid);
    if (!ek) return ST_NOT_SUPPORTED;
    void *pt = ec_point_of(cr_EC_KEY_get0_group(ek), pub, 2 * k->ks + 1);
    int ok = 0;
    if (pt && cr_EC_KEY_set_public_key(ek, pt) == 1) {
        void *s = cr_ECDSA_SIG_new();
        cr_ECDSA_SIG_set0(s, cr_BN_bin2bn(sg, k->ks, 0), cr_BN_bin2bn(sg + k->ks, k->ks, 0));
        ok = cr_ECDSA_do_verify(hsh, nh, s, ek) == 1;
        cr_ECDSA_SIG_free(s);
    }
    if (pt) cr_EC_POINT_free(pt);
    cr_EC_KEY_free(ek);
    return ok ? ST_OK : ST_INVALID_SIGNATURE;
}
/* BCryptSecretAgreement(hPrivKey, hPubKey, phAgreedSecret, dwFlags) */
static vb_i64 b_SecretAgreement(args *x)
{
    cbkey *pk = bkey_of(a_int(x, 0)), *qk = bkey_of(a_int(x, 1));
    if (!pk || !qk || !pk->priv || pk->kind != CA_ECDH || qk->nid != pk->nid) return ST_INVALID_HANDLE;
    csecret s; memset(&s, 0, sizeof s);
    s.used = 1; s.n = pk->ks;
    int ok;
    if (pk->nid == 1034) ok = x25519(s.s, pk->d, qk->x);
    else {
        unsigned char pub[133]; pub[0] = 4; memcpy(pub + 1, qk->x, (size_t)qk->ks); memcpy(pub + 1 + qk->ks, qk->y, (size_t)qk->ks);
        ok = ec_shared(pk->nid, pk->ks, pub, pk->d, s.s);
    }
    if (!ok) return ST_INVALID_PARAMETER;
    for (int i = 0; i < CNG_MAX; i++) if (!cgsec[i].used) { cgsec[i] = s; cng_put32(x, 2, HSEC_BASE + 8 * i); return ST_OK; }
    return ST_NO_MEMORY;
}
/* BCryptDeriveKey(hSharedSecret, pwszKDF, pParameterList, pbDerivedKey, cbDerivedKey, pcbResult, dwFlags): TRUNCATE
   gives the secret with its bytes reversed (little-endian, as Windows), HASH (the default) its SHA-1 */
static vb_i64 b_DeriveKey(args *x)
{
    csecret *s = sec_of(a_int(x, 0));
    if (!s) return ST_INVALID_HANDLE;
    char kdf[32]; cng_name(x, 1, kdf, sizeof kdf);
    unsigned char b[66]; int n;
    if (!strcasecmp(kdf, "TRUNCATE")) { n = s->n; for (int i = 0; i < n; i++) b[i] = s->s[n - 1 - i]; }
    else if (!kdf[0] || !strcasecmp(kdf, "HASH")) { n = 20; md_once(CALG_SHA1, s->s, (size_t)s->n, b); }
    else return ST_NOT_SUPPORTED;
    cng_put32(x, 5, n);
    vb_i32 cbo = (vb_i32)a_int(x, 4);
    unsigned char *o = (x->a[3].kind == VBD_INT && !x->a[3].i) ? 0 : (unsigned char *)a_ptr(x, 3, n);
    if (!o) return ST_OK;
    if (cbo < n) return ST_BUFFER_TOO_SMALL;
    memcpy(o, b, (size_t)n);
    return ST_OK;
}
/* BCryptDeriveKeyPBKDF2(hPrf, pbPassword, cbPassword, pbSalt, cbSalt, cIterations (ULONGLONG: two Longs), pbDerivedKey,
   cbDerivedKey, dwFlags) */
static vb_i64 b_DeriveKeyPBKDF2(args *x)
{
    calgo *a = alg_of(a_int(x, 0));
    if (!a || a->kind != CA_HASH) return ST_INVALID_HANDLE;
    int iterhi = x->n >= 10;                    /* (the 64-bit count as two Longs, or as a Currency) */
    vb_i32 np = (vb_i32)a_int(x, 2), ns = (vb_i32)a_int(x, 4);
    vb_i64 it = a_int(x, 5);
    if (!iterhi && x->a[5].kind == VBD_DBL) it = (vb_i64)x->a[5].d;
    int ko = iterhi ? 7 : 6;
    vb_i32 nk = (vb_i32)a_int(x, ko + 1);
    const unsigned char *pw = np > 0 ? (const unsigned char *)a_ptr(x, 1, np) : (const unsigned char *)"";
    const unsigned char *sa = ns > 0 ? (const unsigned char *)a_ptr(x, 3, ns) : (const unsigned char *)"";
    unsigned char *o = nk > 0 ? (unsigned char *)a_ptr(x, ko, nk) : 0;
    if (!o || it <= 0) return ST_INVALID_PARAMETER;
    const char *mn = md_name(a->calg, 0, 0);
    void *md = mn ? cr_EVP_MD_fetch(0, mn, 0) : 0;
    if (!md) return ST_NOT_SUPPORTED;
    return cr_PKCS5_PBKDF2_HMAC((const char *)pw, np, sa, ns, (int)it, md, nk, o) == 1 ? ST_OK : ST_INVALID_PARAMETER;
}
/* BCryptGenRandom(hAlgorithm, pbBuffer, cbBuffer, dwFlags) */
static vb_i64 b_GenRandom(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 2);
    unsigned char *o = n > 0 ? (unsigned char *)a_ptr(x, 1, n) : 0;
    if (n > 0 && !o) return ST_INVALID_PARAMETER;
    if (o) cr_random(o, n);
    return ST_OK;
}
/* BCryptCreateHash / HashData / FinishHash / DestroyHash: on the digests of crypt.inc (HMAC with a key) */
typedef struct { int used; mdstate m, outer; int hmac; vb_i32 alg; } cbhash;
static cbhash cghash[CNG_MAX];
#define HBHASH_BASE 0x00CD0000
static cbhash *bhash_of(vb_i64 h) { vb_i64 i = (h - HBHASH_BASE) / 8; return h >= HBHASH_BASE && i < CNG_MAX && (h - HBHASH_BASE) % 8 == 0 && cghash[i].used ? &cghash[i] : 0; }
static vb_i64 b_CreateHash(args *x)
{
    calgo *a = alg_of(a_int(x, 0));
    if (!a || a->kind != CA_HASH) return ST_INVALID_HANDLE;
    int i = 0;
    while (i < CNG_MAX && cghash[i].used) i++;
    if (i == CNG_MAX) return ST_NO_MEMORY;
    cbhash *h = &cghash[i];
    memset(h, 0, sizeof *h);
    if (!md_begin(&h->m, a->calg)) return ST_NOT_SUPPORTED;
    h->used = 1; h->alg = a->calg; h->hmac = a->hmac;
    if (a->hmac) {
        vb_i32 nk = (vb_i32)a_int(x, 5);
        const unsigned char *key = nk > 0 ? (const unsigned char *)a_ptr(x, 4, nk) : (const unsigned char *)"";
        int hs = 0, bl = 64; md_name(a->calg, &hs, &bl);
        unsigned char kb[128] = { 0 }, pad[128];
        if (nk > bl) md_once(a->calg, key, (size_t)nk, kb); else memcpy(kb, key, (size_t)(nk > 0 ? nk : 0));
        for (int j = 0; j < bl; j++) pad[j] = kb[j] ^ 0x36;
        md_add(&h->m, pad, (size_t)bl);
        md_begin(&h->outer, a->calg);
        for (int j = 0; j < bl; j++) pad[j] = kb[j] ^ 0x5C;
        md_add(&h->outer, pad, (size_t)bl);
    }
    cng_put32(x, 1, HBHASH_BASE + 8 * i);
    return ST_OK;
}
static vb_i64 b_HashData(args *x)
{
    cbhash *h = bhash_of(a_int(x, 0));
    if (!h) return ST_INVALID_HANDLE;
    vb_i32 n = (vb_i32)a_int(x, 2);
    const unsigned char *p = n > 0 ? (const unsigned char *)a_ptr(x, 1, n) : 0;
    if (n > 0 && !p) return ST_INVALID_PARAMETER;
    if (p) md_add(&h->m, p, (size_t)n);
    return ST_OK;
}
static vb_i64 b_FinishHash(args *x)
{
    cbhash *h = bhash_of(a_int(x, 0));
    if (!h) return ST_INVALID_HANDLE;
    int hs = 0; md_name(h->alg, &hs, 0);
    vb_i32 n = (vb_i32)a_int(x, 2);
    unsigned char *o = n > 0 ? (unsigned char *)a_ptr(x, 1, n) : 0;
    if (!o || n != hs) return ST_INVALID_PARAMETER;
    unsigned char d[64];
    md_end(&h->m, d);
    if (h->hmac) { md_add(&h->outer, d, (size_t)hs); md_end(&h->outer, d); }
    memcpy(o, d, (size_t)hs);
    return ST_OK;
}
static vb_i64 b_DestroyHash(args *x)
{
    cbhash *h = bhash_of(a_int(x, 0));
    if (!h) return ST_INVALID_HANDLE;
    md_drop(&h->m); md_drop(&h->outer);
    memset(h, 0, sizeof *h);
    return ST_OK;
}
/* BCryptHash(hAlgorithm, pbSecret, cbSecret, pbInput, cbInput, pbOutput, cbOutput) (Windows 10) */
static vb_i64 b_Hash(args *x)
{
    calgo *a = alg_of(a_int(x, 0));
    if (!a || a->kind != CA_HASH) return ST_INVALID_HANDLE;
    int hs = 0, bl = 64; md_name(a->calg, &hs, &bl);
    vb_i32 nk = (vb_i32)a_int(x, 2), n = (vb_i32)a_int(x, 4), no = (vb_i32)a_int(x, 6);
    const unsigned char *key = nk > 0 ? (const unsigned char *)a_ptr(x, 1, nk) : (const unsigned char *)"";
    const unsigned char *in = n > 0 ? (const unsigned char *)a_ptr(x, 3, n) : (const unsigned char *)"";
    unsigned char *o = no > 0 ? (unsigned char *)a_ptr(x, 5, no) : 0;
    if (!o || no != hs) return ST_INVALID_PARAMETER;
    mdstate m; unsigned char d[64];
    if (!md_begin(&m, a->calg)) return ST_NOT_SUPPORTED;
    if (a->hmac) {
        unsigned char kb[128] = { 0 }, pad[128];
        if (nk > bl) md_once(a->calg, key, (size_t)nk, kb); else memcpy(kb, key, (size_t)(nk > 0 ? nk : 0));
        for (int j = 0; j < bl; j++) pad[j] = kb[j] ^ 0x36;
        md_add(&m, pad, (size_t)bl); md_add(&m, in, (size_t)(n > 0 ? n : 0)); md_end(&m, d);
        md_begin(&m, a->calg);
        for (int j = 0; j < bl; j++) pad[j] = kb[j] ^ 0x5C;
        md_add(&m, pad, (size_t)bl); md_add(&m, d, (size_t)hs);
    } else md_add(&m, in, (size_t)(n > 0 ? n : 0));
    md_end(&m, d);
    memcpy(o, d, (size_t)hs);
    return ST_OK;
}

/* ---------------------------------------------------------------- libsodium (the 32-bit Windows DLL's arguments: a
   64-bit length is two Longs; c gets the cipher text and its 16-byte tag) */
static vb_i64 s_sodium_init(args *x) { (void)x; static int once; if (!cr_load()) return -1; return once++ ? 1 : 0; }
static vb_i64 s_scalarmult(args *x)
{
    unsigned char *o = (unsigned char *)a_ptr(x, 0, 32);
    const unsigned char *n = (const unsigned char *)a_ptr(x, 1, 32), *p = (const unsigned char *)a_ptr(x, 2, 32);
    if (!o || !n || !p || !cr_load()) return -1;
    if (!x25519(o, n, p)) return -1;
    unsigned char z = 0; for (int i = 0; i < 32; i++) z |= o[i];
    return z ? 0 : -1;
}
static vb_i64 s_scalarmult_base(args *x)
{
    unsigned char *o = (unsigned char *)a_ptr(x, 0, 32);
    const unsigned char *n = (const unsigned char *)a_ptr(x, 1, 32);
    if (!o || !n || !cr_load()) return -1;
    return x25519(o, n, 0) ? 0 : -1;
}
/* encrypt(c, clen_p, m, mlen, mlen_hi, ad, adlen, adlen_hi, nsec, npub, k) */
static vb_i64 s_aead_enc(args *x, const char *cipher)
{
    vb_i32 n = (vb_i32)a_int(x, 3), nad = (vb_i32)a_int(x, 6);
    unsigned char *c = (unsigned char *)a_ptr(x, 0, n + 16);
    const unsigned char *m = n > 0 ? (const unsigned char *)a_ptr(x, 2, n) : (const unsigned char *)"";
    const unsigned char *ad = nad > 0 ? (const unsigned char *)a_ptr(x, 5, nad) : 0;
    const unsigned char *npub = (const unsigned char *)a_ptr(x, 9, 12), *k = (const unsigned char *)a_ptr(x, 10, 32);
    if (!c || !m || !npub || !k || !cr_load()) return -1;
    unsigned char tag[16], *tmp = (unsigned char *)malloc((size_t)n + 16);
    int ok = aead(cipher, 1, k, npub, ad, nad, m, n, tmp, tag);
    if (ok) { memcpy(c, tmp, (size_t)n); memcpy(c + n, tag, 16); }
    free(tmp);
    if (ok && !(x->a[1].kind == VBD_INT && !x->a[1].i)) { unsigned char *cl = (unsigned char *)a_ptr(x, 1, 8); if (cl) { vb_i64 l = n + 16; memcpy(cl, &l, 8); } }
    return ok ? 0 : -1;
}
/* decrypt(m, mlen_p, nsec, c, clen, clen_hi, ad, adlen, adlen_hi, npub, k): 0, or -1 when the tag is wrong */
static vb_i64 s_aead_dec(args *x, const char *cipher)
{
    vb_i32 nc = (vb_i32)a_int(x, 4), nad = (vb_i32)a_int(x, 7);
    if (nc < 16) return -1;
    vb_i32 n = nc - 16;
    unsigned char *m = (unsigned char *)a_ptr(x, 0, n > 0 ? n : 1);
    const unsigned char *c = (const unsigned char *)a_ptr(x, 3, nc);
    const unsigned char *ad = nad > 0 ? (const unsigned char *)a_ptr(x, 6, nad) : 0;
    const unsigned char *npub = (const unsigned char *)a_ptr(x, 9, 12), *k = (const unsigned char *)a_ptr(x, 10, 32);
    if (!m || !c || !npub || !k || !cr_load()) return -1;
    unsigned char tag[16], *tmp = (unsigned char *)malloc((size_t)nc + 16);
    memcpy(tag, c + n, 16);
    int ok = aead(cipher, 0, k, npub, ad, nad, c, n, tmp, tag);
    if (ok && n > 0) memcpy(m, tmp, (size_t)n);
    free(tmp);
    if (ok && !(x->a[1].kind == VBD_INT && !x->a[1].i)) { unsigned char *ml = (unsigned char *)a_ptr(x, 1, 8); if (ml) { vb_i64 l = n; memcpy(ml, &l, 8); } }
    return ok ? 0 : -1;
}
static vb_i64 s_chacha_enc(args *x) { return s_aead_enc(x, "ChaCha20-Poly1305"); }
static vb_i64 s_chacha_dec(args *x) { return s_aead_dec(x, "ChaCha20-Poly1305"); }
static vb_i64 s_gcm_enc(args *x) { return s_aead_enc(x, "AES-256-GCM"); }
static vb_i64 s_gcm_dec(args *x) { return s_aead_dec(x, "AES-256-GCM"); }
static vb_i64 s_gcm_avail(args *x) { (void)x; return cr_load() ? 1 : 0; }
static vb_i64 s_randombytes_buf(args *x) { vb_i32 n = (vb_i32)a_int(x, 1); unsigned char *o = n > 0 ? (unsigned char *)a_ptr(x, 0, n) : 0; if (o) cr_random(o, n); return 0; }

/* ---------------------------------------------------------------- version.dll, wide: the version of a system DLL
   (kernel32.dll: 6.1.7601, as GetVersion - wqweto's RealOsVersion) */
static vb_i64 v_GetFileVersionInfoSizeW(args *x)
{
    const vb_wchar *w = a_wstr(x, 0, 1);
    char n[260]; size_t k = 0; if (w) for (; w[k] && k < sizeof n - 1; k++) n[k] = (char)tolower(w[k] < 128 ? w[k] : '?'); n[k] = 0;
    if (!strstr(n, ".dll") || strchr(n, '/')) { emu_lasterr = 1813; return 0; }
    return (vb_i64)sizeof res_ver;
}
static vb_i64 v_GetFileVersionInfoW(args *x)
{
    if (!v_GetFileVersionInfoSizeW(x)) return 0;
    vb_i32 n = (vb_i32)a_int(x, 2);
    unsigned char *o = n > 0 ? (unsigned char *)a_ptr(x, 3, n) : 0;
    if (!o) return 0;
    vb_dllarg a1; memset(&a1, 0, sizeof a1); a1.kind = VBD_INT; a1.i = RES_VER;
    args t; memset(&t, 0, sizeof t); t.n = 1; t.a = &a1;
    k_LockResource(&t);
    memcpy(o, res_ver, (size_t)(n < (vb_i32)sizeof res_ver ? n : (vb_i32)sizeof res_ver));
    return 1;
}
/* VerQueryValueW(pBlock, lpSubBlock, lplpBuffer, puLen): "\" - the VS_FIXEDFILEINFO (offset 40 of the block) */
static vb_i64 v_VerQueryValueW(args *x)
{
    unsigned char *b = (unsigned char *)a_ptr(x, 0, 92);
    const vb_wchar *w = a_wstr(x, 1, 1);
    if (!b || !w || w[0] != '\\' || w[1]) return 0;
    cng_put32(x, 2, (vb_i32)vb_varptr(b + 40, 52));
    cng_put32(x, 3, 52);
    return 1;
}

#define CNG_APIS \
    { "bcrypt", "BCryptOpenAlgorithmProvider", b_OpenAlgorithmProvider }, { "bcrypt", "BCryptCloseAlgorithmProvider", b_CloseAlgorithmProvider }, \
    { "bcrypt", "BCryptSetProperty", b_SetProperty }, { "bcrypt", "BCryptGetProperty", b_GetProperty }, \
    { "bcrypt", "BCryptGenerateSymmetricKey", b_GenerateSymmetricKey }, { "bcrypt", "BCryptEncrypt", b_Encrypt }, \
    { "bcrypt", "BCryptDecrypt", b_Decrypt }, { "bcrypt", "BCryptGenerateKeyPair", b_GenerateKeyPair }, \
    { "bcrypt", "BCryptFinalizeKeyPair", b_FinalizeKeyPair }, { "bcrypt", "BCryptExportKey", b_ExportKey }, \
    { "bcrypt", "BCryptImportKeyPair", b_ImportKeyPair }, { "bcrypt", "BCryptDestroyKey", b_DestroyKey }, \
    { "bcrypt", "BCryptDestroySecret", b_DestroySecret }, { "bcrypt", "BCryptSignHash", b_SignHash }, \
    { "bcrypt", "BCryptVerifySignature", b_VerifySignature }, { "bcrypt", "BCryptSecretAgreement", b_SecretAgreement }, \
    { "bcrypt", "BCryptDeriveKey", b_DeriveKey }, { "bcrypt", "BCryptDeriveKeyPBKDF2", b_DeriveKeyPBKDF2 }, \
    { "bcrypt", "BCryptGenRandom", b_GenRandom }, { "bcrypt", "BCryptCreateHash", b_CreateHash }, \
    { "bcrypt", "BCryptHashData", b_HashData }, { "bcrypt", "BCryptFinishHash", b_FinishHash }, \
    { "bcrypt", "BCryptDestroyHash", b_DestroyHash }, { "bcrypt", "BCryptHash", b_Hash }, \
    { "libsodium", "sodium_init", s_sodium_init }, { "libsodium", "crypto_scalarmult_curve25519", s_scalarmult }, \
    { "libsodium", "crypto_scalarmult_curve25519_base", s_scalarmult_base }, \
    { "libsodium", "crypto_aead_chacha20poly1305_ietf_encrypt", s_chacha_enc }, \
    { "libsodium", "crypto_aead_chacha20poly1305_ietf_decrypt", s_chacha_dec }, \
    { "libsodium", "crypto_aead_aes256gcm_is_available", s_gcm_avail }, \
    { "libsodium", "crypto_aead_aes256gcm_encrypt", s_gcm_enc }, { "libsodium", "crypto_aead_aes256gcm_decrypt", s_gcm_dec }, \
    { "libsodium", "randombytes_buf", s_randombytes_buf }, \
    { "version", "GetFileVersionInfoSizeW", v_GetFileVersionInfoSizeW }, { "version", "GetFileVersionInfoW", v_GetFileVersionInfoW }, \
    { "version", "VerQueryValueW", v_VerQueryValueW },
