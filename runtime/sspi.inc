/* sspi.inc - ncrypt (keys of CNG by name) and secur32's SChannel (TLS of the security support provider interface) on
 * Linux, with OpenSSL's libssl over memory BIOs (Phase 37: wqweto's mdTlsNative of VbAsyncSocket; included by
 * winapi.inc after cng.inc). The handles of SSPI are the SecHandle of Windows (two Longs: the number of the
 * credentials / context and "LB"); the tokens and records are TLS's own bytes, as SChannel's.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

/* ---------------------------------------------------------------- ncrypt: the keys of a storage provider by name
   (in memory: mdTlsNative imports an ECC key of a certificate under a name, then deletes it) */
#define NTE_INVALID_HANDLE ((vb_i32)0x80090026)
#define NTE_INVALID_PARAMETER ((vb_i32)0x80090027)
#define NTE_NOT_SUPPORTED ((vb_i32)0x80090029)
#define NTE_BUFFER_TOO_SMALL ((vb_i32)0x80090028)
typedef struct { int used; char name[128]; cbkey k; } nkey;
static nkey cgnkey[64];
typedef struct { int used, slot; } nhandle;
static nhandle cgnh[256];
#define NPROV_HANDLE 0x00CE0008
#define NKEY_BASE 0x00CF0000
static nkey *nkey_named(const char *n) { for (int i = 0; i < 64; i++) if (cgnkey[i].used && !strcmp(cgnkey[i].name, n)) return &cgnkey[i]; return 0; }
static nkey *nkey_of(vb_i64 h)
{
    vb_i64 i = (h - NKEY_BASE) / 8;
    if (h < NKEY_BASE || i >= 256 || (h - NKEY_BASE) % 8 || !cgnh[i].used) return 0;
    nkey *k = &cgnkey[cgnh[i].slot];
    return k->used ? k : 0;
}
static vb_i32 nkey_handle(int slot)
{
    for (int i = 0; i < 256; i++) if (!cgnh[i].used) { cgnh[i].used = 1; cgnh[i].slot = slot; return NKEY_BASE + 8 * i; }
    return 0;
}
/* NCryptOpenStorageProvider(phProvider, pszProviderName, dwFlags) */
static vb_i64 n_OpenStorageProvider(args *x) { cng_put32(x, 0, NPROV_HANDLE); return cr_load() ? 0 : NTE_NOT_SUPPORTED; }
/* NCryptOpenKey(hProvider, phKey, pszKeyName, dwLegacyKeySpec, dwFlags) */
static vb_i64 n_OpenKey(args *x)
{
    if (a_int(x, 0) != NPROV_HANDLE) return NTE_INVALID_HANDLE;
    char n[128]; cng_name(x, 2, n, sizeof n);
    nkey *k = nkey_named(n);
    if (!k) return NTE_BAD_KEYSET;
    vb_i32 h = nkey_handle((int)(k - cgnkey));
    if (!h) return NTE_INVALID_PARAMETER;
    cng_put32(x, 1, h);
    return 0;
}
/* NCryptImportKey(hProvider, hImportKey, pszBlobType, pParameterList, phKey, pbData, cbData, dwFlags): the name of the
   key in the parameters (NCRYPTBUFFER_PKCS_KEY_NAME 45) */
static vb_i64 n_ImportKey(args *x)
{
    if (a_int(x, 0) != NPROV_HANDLE) return NTE_INVALID_HANDLE;
    char t[32]; cng_name(x, 2, t, sizeof t);
    char name[128] = "";
    const vb_i32 *pl = (x->a[3].kind == VBD_INT && !x->a[3].i) ? 0 : (const vb_i32 *)a_ptr(x, 3, 12);
    if (pl && pl[1] > 0) {
        const vb_i32 *bufs = (const vb_i32 *)vb_ptr_try(pl[2], 12 * pl[1]);
        for (int i = 0; bufs && i < pl[1]; i++) if (bufs[3 * i + 1] == 45) cng_wname_at(bufs[3 * i + 2], name, sizeof name);
    }
    vb_i32 n = (vb_i32)a_int(x, 6);
    const unsigned char *in = n > 0 ? (const unsigned char *)a_ptr(x, 5, n) : 0;
    if (!in || n < 8) return NTE_INVALID_PARAMETER;
    cbkey k; memset(&k, 0, sizeof k);
    vb_i32 mg, cb; memcpy(&mg, in, 4); memcpy(&cb, in + 4, 4);
    if (!strncasecmp(t, "ECC", 3)) {
        k.kind = (mg & 0xFFFF) == 0x4345 && ((mg >> 16) & 0xFF) == 'S' ? CA_ECDSA : CA_ECDH;
        k.ks = cb; k.nid = cb == 32 ? 415 : cb == 48 ? 715 : cb == 66 ? 716 : 0;
        k.priv = strstr(t, "PRIVATE") != 0;
        if (!k.nid || n < 8 + (k.priv ? 3 : 2) * cb) return NTE_INVALID_PARAMETER;
        memcpy(k.x, in + 8, (size_t)cb); memcpy(k.y, in + 8 + cb, (size_t)cb);
        if (k.priv) memcpy(k.d, in + 8 + 2 * cb, (size_t)cb);
    } else if (!strcasecmp(t, "CAPIPRIVATEBLOB") || !strcasecmp(t, "LEGACY_RSAPRIVATE_BLOB")) {
        vb_i32 alg; int priv;
        if (!rsa_from_blob(&k.rsa, in, n, &alg, &priv)) return NTE_INVALID_PARAMETER;
        k.kind = CA_RSA; k.priv = priv; k.ks = k.rsa.bytes;
    } else return NTE_NOT_SUPPORTED;
    k.used = 1;
    int slot = -1;
    nkey *old = name[0] ? nkey_named(name) : 0;
    if (old) {
        if (!(a_int(x, 7) & 0x80)) { rsa_free(&k.rsa); return NTE_EXISTS; }   /* NCRYPT_OVERWRITE_KEY_FLAG */
        slot = (int)(old - cgnkey); rsa_free(&old->k.rsa);
    } else for (int i = 0; i < 64 && slot < 0; i++) if (!cgnkey[i].used) slot = i;
    if (slot < 0) { rsa_free(&k.rsa); return NTE_INVALID_PARAMETER; }
    cgnkey[slot].used = 1; snprintf(cgnkey[slot].name, sizeof cgnkey[slot].name, "%s", name[0] ? name : "(ephemeral)");
    cgnkey[slot].k = k;
    vb_i32 h = nkey_handle(slot);
    cng_put32(x, 4, h);
    return 0;
}
static vb_i64 n_FreeObject(args *x)
{
    vb_i64 h = a_int(x, 0);
    if (h == NPROV_HANDLE) return 0;
    vb_i64 i = (h - NKEY_BASE) / 8;
    if (h < NKEY_BASE || i >= 256 || !cgnh[i].used) return NTE_INVALID_HANDLE;
    cgnh[i].used = 0;
    return 0;
}
static vb_i64 n_DeleteKey(args *x)
{
    nkey *k = nkey_of(a_int(x, 0));
    if (!k) return NTE_INVALID_HANDLE;
    int slot = (int)(k - cgnkey);
    rsa_free(&k->k.rsa); memset(k, 0, sizeof *k);
    for (int i = 0; i < 256; i++) if (cgnh[i].used && cgnh[i].slot == slot) cgnh[i].used = 0;
    return 0;
}
/* NCryptSignHash / NCryptDecrypt / NCryptExportKey: as BCrypt's, on the key's copy */
static vb_i64 n_with_key(args *x, vb_i64 (*fn)(args *))
{
    nkey *k = nkey_of(a_int(x, 0));
    if (!k) return NTE_INVALID_HANDLE;
    cbkey *t; vb_i32 h = bkey_new(&t);
    if (!h) return NTE_INVALID_PARAMETER;
    *t = k->k; t->used = 1; memset(&t->rsa, 0, sizeof t->rsa); rsa_copy(&t->rsa, &k->k.rsa);
    vb_dllarg save = x->a[0];
    x->a[0].kind = VBD_INT; x->a[0].i = h;
    vb_i64 r = fn(x);
    x->a[0] = save;
    bkey_drop(t);
    if (r == ST_INVALID_SIGNATURE) return (vb_i32)0x80090006;   /* NTE_BAD_SIGNATURE */
    if (r == ST_BUFFER_TOO_SMALL) return NTE_BUFFER_TOO_SMALL;
    return r ? NTE_INVALID_PARAMETER : 0;
}
static vb_i64 n_SignHash(args *x) { return n_with_key(x, b_SignHash); }
static vb_i64 n_VerifySignature(args *x) { return n_with_key(x, b_VerifySignature); }
static vb_i64 n_ExportKey(args *x) { return n_with_key(x, b_ExportKey); }
/* NCryptDecrypt(hKey, pbInput, cbInput, pPaddingInfo, pbOutput, cbOutput, pcbResult, dwFlags): as BCryptDecrypt
   without the IV */
static vb_i64 n_decrypt_args(args *x)
{
    vb_dllarg a[10]; memset(a, 0, sizeof a);
    a[0] = x->a[0]; a[1] = x->a[1]; a[2] = x->a[2]; a[3] = x->a[3];
    a[4].kind = VBD_INT; a[5].kind = VBD_INT;
    a[6] = x->a[4]; a[7] = x->a[5]; a[8] = x->a[6]; a[9] = x->a[7];
    args y = { a, 10, 0 };
    return b_Decrypt(&y);
}
static vb_i64 n_Decrypt(args *x) { return n_with_key(x, n_decrypt_args); }
/* NCryptGetProperty(hObject, pszProperty, pbOutput, cbOutput, pcbResult, dwFlags): "Algorithm Group", "Length",
   "Name" / "Unique Name", "Export Policy" */
static vb_i64 n_GetProperty(args *x)
{
    char p[40]; cng_name(x, 1, p, sizeof p);
    nkey *k = nkey_of(a_int(x, 0));
    unsigned char b[300]; int n = 0;
    if (!strcasecmp(p, "Export Policy")) { vb_i32 v = 3; memcpy(b, &v, 4); n = 4; }
    else if (!k) return a_int(x, 0) == NPROV_HANDLE ? NTE_NOT_SUPPORTED : NTE_INVALID_HANDLE;
    else if (!strcasecmp(p, "Length")) { vb_i32 v = k->k.kind == CA_RSA ? k->k.rsa.bytes * 8 : k->k.ks == 66 ? 521 : k->k.ks * 8; memcpy(b, &v, 4); n = 4; }
    else if (!strcasecmp(p, "Algorithm Group") || !strcasecmp(p, "Name") || !strcasecmp(p, "Unique Name")) {
        const char *s = !strcasecmp(p, "Algorithm Group") ? (k->k.kind == CA_RSA ? "RSA" : k->k.kind == CA_ECDSA ? "ECDSA" : "ECDH") : k->name;
        size_t l = strlen(s);
        for (size_t i = 0; i <= l && i < 140; i++) { b[2 * i] = (unsigned char)s[i]; b[2 * i + 1] = 0; }
        n = (int)(2 * (l + 1));
    } else return NTE_NOT_SUPPORTED;
    cng_put32(x, 4, n);
    unsigned char *o = (x->a[2].kind == VBD_INT && !x->a[2].i) ? 0 : (unsigned char *)a_ptr(x, 2, n);
    if (!o) return 0;
    if (a_int(x, 3) < n) return NTE_BUFFER_TOO_SMALL;
    memcpy(o, b, (size_t)n);
    return 0;
}

/* ---------------------------------------------------------------- libssl */
#define SSL_FNS \
    SSL_FN(const void *, TLS_method, (void)) \
    SSL_FN(void *, SSL_CTX_new, (const void *)) \
    SSL_FN(void, SSL_CTX_free, (void *)) \
    SSL_FN(long, SSL_CTX_ctrl, (void *, int, long, void *)) \
    SSL_FN(int, SSL_CTX_use_certificate, (void *, void *)) \
    SSL_FN(int, SSL_CTX_use_PrivateKey, (void *, void *)) \
    SSL_FN(void, SSL_CTX_set_verify, (void *, int, void *)) \
    SSL_FN(void, SSL_CTX_set_security_level, (void *, int)) \
    SSL_FN(int, SSL_CTX_set_cipher_list, (void *, const char *)) \
    SSL_FN(void, SSL_CTX_set_alpn_select_cb, (void *, void *, void *)) \
    SSL_FN(uint64_t, SSL_CTX_set_options, (void *, uint64_t)) \
    SSL_FN(void *, SSL_new, (void *)) \
    SSL_FN(void, SSL_free, (void *)) \
    SSL_FN(void, SSL_set_bio, (void *, void *, void *)) \
    SSL_FN(void, SSL_set_connect_state, (void *)) \
    SSL_FN(void, SSL_set_accept_state, (void *)) \
    SSL_FN(int, SSL_do_handshake, (void *)) \
    SSL_FN(int, SSL_get_error, (const void *, int)) \
    SSL_FN(int, SSL_read, (void *, void *, int)) \
    SSL_FN(int, SSL_write, (void *, const void *, int)) \
    SSL_FN(int, SSL_shutdown, (void *)) \
    SSL_FN(long, SSL_ctrl, (void *, int, long, void *)) \
    SSL_FN(int, SSL_set_alpn_protos, (void *, const unsigned char *, unsigned int)) \
    SSL_FN(void, SSL_get0_alpn_selected, (const void *, const unsigned char **, unsigned int *)) \
    SSL_FN(void *, SSL_get1_peer_certificate, (const void *)) \
    SSL_FN(void *, SSL_get_peer_cert_chain, (const void *)) \
    SSL_FN(int, SSL_version, (const void *)) \
    SSL_FN(const void *, SSL_get_current_cipher, (const void *)) \
    SSL_FN(uint32_t, SSL_CIPHER_get_id, (const void *)) \
    SSL_FN(const char *, SSL_CIPHER_get_name, (const void *)) \
    SSL_FN(const char *, SSL_CIPHER_standard_name, (const void *)) \
    SSL_FN(int, SSL_CIPHER_get_bits, (const void *, int *)) \
    SSL_FN(int, SSL_is_init_finished, (const void *)) \
    SSL_FN(int, SSL_get_shutdown, (const void *)) \
    SSL_FN(const void *, BIO_s_mem, (void)) \
    SSL_FN(void *, BIO_new, (const void *)) \
    SSL_FN(int, BIO_read, (void *, void *, int)) \
    SSL_FN(int, BIO_write, (void *, const void *, int)) \
    SSL_FN(long, BIO_ctrl, (void *, int, long, void *)) \
    SSL_FN(int, i2d_X509, (const void *, unsigned char **)) \
    SSL_FN(void *, EVP_PKEY_new, (void)) \
    SSL_FN(int, EVP_PKEY_set1_EC_KEY, (void *, void *))
#define SSL_FN(ret, name, params) static ret (*sl_##name) params;
SSL_FNS
#undef SSL_FN
static void *sl_lib;
static int sl_state;
static int sl_load(void)
{
    if (sl_state) return sl_state > 0;
    sl_state = -1;
    if (!cr_load()) return 0;
    char exe[1000], p1[1100], p2[1100], p3[1100];
    const char *env = getenv("LINBASIC_LIBSSL"), *appdir = getenv("APPDIR");
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    exe[n > 0 ? n : 0] = 0;
    char *sl = strrchr(exe, '/'); if (sl) *sl = 0;
    const char *tries[6]; int k = 0;
    if (env && *env) tries[k++] = env;
    snprintf(p1, sizeof p1, "%s/libssl.so.3", exe); tries[k++] = p1;
    snprintf(p2, sizeof p2, "%s/lib/libssl.so.3", exe); tries[k++] = p2;
    if (appdir && *appdir) { snprintf(p3, sizeof p3, "%s/usr/lib/libssl.so.3", appdir); tries[k++] = p3; }
    tries[k++] = "libssl.so.3";
    for (int i = 0; i < k && !sl_lib; i++) {
        struct stat st;
        if (i < k - 1 && stat(tries[i], &st) != 0) continue;
        sl_lib = dlopen(tries[i], RTLD_NOW | RTLD_LOCAL);
    }
    if (!sl_lib) return 0;
#define SSL_FN(ret, name, params) if (!(*(void **)&sl_##name = dlsym(sl_lib, #name)) && !(*(void **)&sl_##name = dlsym(cr_lib, #name))) return 0;
    SSL_FNS
#undef SSL_FN
    sl_state = 1;
    return 1;
}

/* ---------------------------------------------------------------- SSPI */
#define SEC_OK 0
#define SEC_I_CONTINUE_NEEDED 0x00090312
#define SEC_I_CONTEXT_EXPIRED 0x00090317
#define SEC_E_INVALID_HANDLE ((vb_i32)0x80090301)
#define SEC_E_UNSUPPORTED_FUNCTION ((vb_i32)0x80090302)
#define SEC_E_INTERNAL_ERROR ((vb_i32)0x80090304)
#define SEC_E_SECPKG_NOT_FOUND ((vb_i32)0x80090305)
#define SEC_E_INVALID_TOKEN ((vb_i32)0x80090308)
#define SEC_E_NO_CREDENTIALS ((vb_i32)0x8009030E)
#define SEC_E_MESSAGE_ALTERED ((vb_i32)0x8009030F)
#define SEC_E_INCOMPLETE_MESSAGE ((vb_i32)0x80090318)
#define SEC_E_BUFFER_TOO_SMALL ((vb_i32)0x80090321)
#define SEC_E_WRONG_PRINCIPAL ((vb_i32)0x80090322)
#define SEC_E_ILLEGAL_MESSAGE ((vb_i32)0x80090326)
#define SEC_E_CERT_UNKNOWN ((vb_i32)0x80090327)
#define SEC_E_ALGORITHM_MISMATCH ((vb_i32)0x80090331)
#define SEC_E_DECRYPT_FAILURE ((vb_i32)0x80090330)
#define SB_EMPTY 0
#define SB_DATA 1
#define SB_TOKEN 2
#define SB_MISSING 4
#define SB_EXTRA 5
#define SB_TRAILER 6
#define SB_HEADER 7
#define SB_ALPN 18
#define SSPI_MAGIC 0x00004C42                   /* (dwUpper: "LB") */

typedef struct { int used, server; int minv, maxv; void *x509, *pkey; void *chain[8]; int nchain; } scred;
typedef struct {
    int used, server, done, closed; vb_i32 cred;
    void *ctx, *ssl, *rbio, *wbio;
    unsigned char alpn[256]; int nalpn;         /* the server's protocols (ALPN), wire format */
} sctx;
static scred sp_cred[64];
static sctx sp_ctx[128];
static scred *cred_at(const vb_i32 *h) { if (!h || h[1] != SSPI_MAGIC || h[0] < 1 || h[0] > 64 || !sp_cred[h[0] - 1].used) return 0; return &sp_cred[h[0] - 1]; }
static sctx *ctx_at(const vb_i32 *h) { if (!h || h[1] != SSPI_MAGIC || h[0] < 1 || h[0] > 128 || !sp_ctx[h[0] - 1].used) return 0; return &sp_ctx[h[0] - 1]; }
/* the SecHandle an argument points to: ByRef (a Currency) or its VarPtr */
static vb_i32 *sec_handle(args *x, int i) { if (x->a[i].kind == VBD_INT && !x->a[i].i) return 0; return (vb_i32 *)a_ptr(x, i, 8); }

/* the private key of a certificate for OpenSSL: its CryptoAPI key (KEY_PROV_INFO / the handle of a provider), or a key
   of ncrypt by its name */
static void *cert_pkey(ccert *c)
{
    void *pk = 0;
    cprop *kp = prop_get(c, 2);
    if (kp && kp->n >= 28) {
        const vb_i32 *k = (const vb_i32 *)kp->b;
        if (k[2] == 0 && k[0]) {                /* CNG */
            vbs w; w.p = (vb_wchar *)(kp->b + k[0]); w.len = wlen(w.p);
            char *u = cr_u8(w);
            nkey *nk = nkey_named(u);
            free(u);
            if (nk && nk->k.kind == CA_RSA && nk->k.rsa.d) {
                dbuf d = { 0, 0, 0 }; der_rsa_private(&nk->k.rsa, &d);
                const unsigned char *q = d.b; pk = cr_d2i_AutoPrivateKey(0, &q, d.n); free(d.b);
            } else if (nk && (nk->k.kind == CA_ECDSA || nk->k.kind == CA_ECDH)) {
                void *ek;
                if (ec_key_of(nk->k.nid, nk->k.d, nk->k.ks, &ek)) {
                    pk = sl_EVP_PKEY_new();
                    if (pk && sl_EVP_PKEY_set1_EC_KEY(pk, ek) != 1) { cr_EVP_PKEY_free(pk); pk = 0; }
                    cr_EC_KEY_free(ek);
                }
            }
            return pk;
        }
    }
    vb_i32 hp = 0, spec = 0, fr = 0;
    vb_dllarg d[6]; memset(d, 0, sizeof d);
    d[0].kind = VBD_INT; d[0].i = c->addr; d[1].kind = VBD_INT; d[2].kind = VBD_INT;
    d[3].kind = VBD_PTR; d[3].p = &hp; d[4].kind = VBD_PTR; d[4].p = &spec; d[5].kind = VBD_PTR; d[5].p = &fr;
    args y = { d, 6, 0 };
    if (c_CryptAcquireCertificatePrivateKey(&y)) {
        cprov *p = prov_of(hp);
        rsakey *r = p ? (spec == 2 ? &p->sig : &p->kx) : 0;
        if (r && !r->d && p) r = spec == 2 ? &p->kx : &p->sig;
        if (r && r->d) {
            dbuf pkd = { 0, 0, 0 }; der_rsa_private(r, &pkd);
            const unsigned char *q = pkd.b; pk = cr_d2i_AutoPrivateKey(0, &q, pkd.n); free(pkd.b);
        }
        if (fr && p) { vb_dllarg z[1]; z[0].kind = VBD_INT; z[0].i = hp; args yy = { z, 1, 0 }; a_CryptReleaseContext(&yy); }
    }
    return pk;
}
static int proto_ver(vb_i32 bit)                /* SP_PROT_* -> TLS1_x_VERSION */
{
    return (bit & 0x3000) ? 0x304 : (bit & 0xC00) ? 0x303 : (bit & 0x300) ? 0x302 : (bit & 0xC0) ? 0x301 : 0;
}
/* AcquireCredentialsHandleA(pszPrincipal, pszPackage, fCredentialUse, pvLogonId, pAuthData, pGetKeyFn,
   pvGetKeyArgument, phCredential, ptsExpiry): SCHANNEL_CRED (4) or SCH_CREDENTIALS (5) of Unified Security Protocol
   Provider / Microsoft Unified Security Protocol Provider / Schannel */
static vb_i64 s_AcquireCredentialsHandle(args *x)
{
    const char *pkg = a_str(x, 1);
    if (!pkg || (strcasecmp(pkg, "Microsoft Unified Security Protocol Provider") && strcasecmp(pkg, "Schannel") &&
                 strcasecmp(pkg, "Microsoft TLS 1.0") && strcasecmp(pkg, "Default TLS SSP"))) return SEC_E_SECPKG_NOT_FOUND;
    if (!sl_load()) return SEC_E_SECPKG_NOT_FOUND;
    vb_i32 use = (vb_i32)a_int(x, 2);
    const vb_i32 *cr = (x->a[4].kind == VBD_INT && !x->a[4].i) ? 0 : (const vb_i32 *)a_ptr(x, 4, 56);
    vb_i32 *ph = (vb_i32 *)a_ptr(x, 7, 8);
    if (!ph) return SEC_E_INTERNAL_ERROR;
    int k = 0;
    while (k < 64 && sp_cred[k].used) k++;
    if (k == 64) return SEC_E_INTERNAL_ERROR;
    scred *c = &sp_cred[k];
    memset(c, 0, sizeof *c);
    c->server = (use & 1) != 0;                 /* SECPKG_CRED_INBOUND */
    vb_i32 ncreds = 0, pacred = 0, prot = 0;
    if (cr && cr[0] == 4) { ncreds = cr[1]; pacred = cr[2]; prot = cr[8]; }
    else if (cr && cr[0] == 5) {                /* SCH_CREDENTIALS: dwVersion, dwCredFormat, cCreds, paCred, ... */
        ncreds = cr[2]; pacred = cr[3];
        if (cr[9] > 0) { const vb_i32 *tp = (const vb_i32 *)vb_ptr_try(cr[10], 20); if (tp) prot = ~tp[3] & 0x3FC0; }
    }
    if (prot) {
        int lo = 0, hi = 0;
        for (vb_i32 b = 0x40; b <= 0x2000; b <<= 1) if (prot & b) { int v = proto_ver(b); if (!lo || v < lo) lo = v; if (v > hi) hi = v; }
        c->minv = lo; c->maxv = hi;
    }
    if (ncreds > 0 && pacred) {
        const vb_i32 *pa = (const vb_i32 *)vb_ptr_try(pacred, 4 * ncreds);
        ccert *cc = pa ? cert_of(pa[0]) : 0;
        if (cc) {
            const unsigned char *q = cc->der;
            c->x509 = cr_d2i_X509(0, &q, cc->nder);
            c->pkey = cert_pkey(cc);
            if (!c->x509 || !c->pkey) {
                if (c->x509) cr_X509_free(c->x509);
                if (c->pkey) cr_EVP_PKEY_free(c->pkey);
                memset(c, 0, sizeof *c);
                return SEC_E_NO_CREDENTIALS;
            }
            /* the certificates of its chain in its store: sent with it */
            cstore *st = store_of(cc->store);
            for (int i = 0; st && i < st->n && c->nchain < 8; i++) if (st->c[i] != cc) {
                const unsigned char *q2 = st->c[i]->der;
                void *ch = cr_d2i_X509(0, &q2, st->c[i]->nder);
                if (ch) c->chain[c->nchain++] = ch;
            }
        }
    }
    if (c->server && !c->x509) { memset(c, 0, sizeof *c); return SEC_E_NO_CREDENTIALS; }
    c->used = 1;
    ph[0] = k + 1; ph[1] = SSPI_MAGIC;
    return SEC_OK;
}
static void ctx_free(sctx *s)
{
    if (s->ssl) sl_SSL_free(s->ssl);           /* (the BIOs with it) */
    if (s->ctx) sl_SSL_CTX_free(s->ctx);
    memset(s, 0, sizeof *s);
}
static vb_i64 s_FreeCredentialsHandle(args *x)
{
    vb_i32 *h = sec_handle(x, 0);
    scred *c = cred_at(h);
    if (!c) return SEC_E_INVALID_HANDLE;
    if (c->x509) cr_X509_free(c->x509);
    if (c->pkey) cr_EVP_PKEY_free(c->pkey);
    for (int i = 0; i < c->nchain; i++) cr_X509_free(c->chain[i]);
    memset(c, 0, sizeof *c);
    return SEC_OK;
}
static vb_i64 s_DeleteSecurityContext(args *x)
{
    vb_i32 *h = sec_handle(x, 0);
    sctx *s = ctx_at(h);
    if (!s) return SEC_E_INVALID_HANDLE;
    ctx_free(s);
    return SEC_OK;
}
/* the memory of a token SSPI gives (ISC_REQ_ALLOCATE_MEMORY): FreeContextBuffer lets it go */
static struct { vb_i32 num; void *p; } sp_mem[256];
static vb_i32 sp_alloc(const void *b, int n)
{
    unsigned char *p = (unsigned char *)malloc((size_t)(n > 0 ? n : 1));
    if (!p) return 0;
    if (n > 0) memcpy(p, b, (size_t)n);
    vb_i32 num = vb_varptr(p, n > 0 ? n : 1);
    for (int i = 0; i < 256; i++) if (!sp_mem[i].p) { sp_mem[i].num = num; sp_mem[i].p = p; return num; }
    return num;                                 /* (not kept: not freed) */
}
static vb_i64 s_FreeContextBuffer(args *x)
{
    vb_i32 v = (vb_i32)a_int(x, 0);
    for (int i = 0; i < 256; i++) if (sp_mem[i].p && sp_mem[i].num == v) { free(sp_mem[i].p); sp_mem[i].p = 0; sp_mem[i].num = 0; return SEC_OK; }
    return SEC_OK;
}
/* the buffers of a SecBufferDesc (ulVersion, cBuffers, pBuffers): SecBuffer = cbBuffer, BufferType, pvBuffer */
static vb_i32 *sec_bufs(const vb_i32 *desc, int *n)
{
    *n = 0;
    if (!desc || desc[1] <= 0 || desc[1] > 16) return 0;
    vb_i32 *b = (vb_i32 *)vb_ptr_try(desc[2], 12 * desc[1]);
    if (b) *n = desc[1];
    return b;
}
static int sp_alpn_cb(void *ssl, const unsigned char **out, unsigned char *outlen, const unsigned char *in, unsigned int inlen, void *arg)
{
    (void)ssl;
    sctx *s = (sctx *)arg;
    for (int i = 0; i < s->nalpn; i += 1 + s->alpn[i])         /* the server's order */
        for (unsigned int j = 0; j < inlen; j += 1u + in[j])
            if (in[j] == s->alpn[i] && j + 1 + in[j] <= inlen && !memcmp(in + j + 1, s->alpn + i + 1, in[j])) {
                *out = in + j + 1; *outlen = in[j]; return 0;   /* SSL_TLSEXT_ERR_OK */
            }
    return 3;                                   /* SSL_TLSEXT_ERR_NOACK */
}
static sctx *ctx_new(scred *c, int server, const char *host)
{
    int k = 0;
    while (k < 128 && sp_ctx[k].used) k++;
    if (k == 128) return 0;
    sctx *s = &sp_ctx[k];
    memset(s, 0, sizeof *s);
    s->ctx = sl_SSL_CTX_new(sl_TLS_method());
    if (!s->ctx) return 0;
    sl_SSL_CTX_set_security_level(s->ctx, 0);  /* (Windows' certificates of 1024 bits, SHA-1 signatures) */
    sl_SSL_CTX_set_options(s->ctx, 0x00000800u | 0x00004000u);   /* DONT_INSERT_EMPTY_FRAGMENTS, NO_TICKET */
    sl_SSL_CTX_set_cipher_list(s->ctx, "DEFAULT:@SECLEVEL=0");
    sl_SSL_CTX_ctrl(s->ctx, 123, c->minv ? c->minv : 0x301, 0);   /* SSL_CTRL_SET_MIN_PROTO_VERSION */
    if (c->maxv) sl_SSL_CTX_ctrl(s->ctx, 124, c->maxv, 0);
    sl_SSL_CTX_set_verify(s->ctx, 0, 0);       /* (SCH_CRED_MANUAL_CRED_VALIDATION: the program checks) */
    if (c->x509) {
        sl_SSL_CTX_use_certificate(s->ctx, c->x509);
        sl_SSL_CTX_use_PrivateKey(s->ctx, c->pkey);
        for (int i = 0; i < c->nchain; i++) { cr_X509_up_ref(c->chain[i]); sl_SSL_CTX_ctrl(s->ctx, 14, 0, c->chain[i]); }   /* SSL_CTRL_EXTRA_CHAIN_CERT */
    }
    if (server) sl_SSL_CTX_set_alpn_select_cb(s->ctx, (void *)sp_alpn_cb, s);
    s->ssl = sl_SSL_new(s->ctx);
    s->rbio = sl_BIO_new(sl_BIO_s_mem()); s->wbio = sl_BIO_new(sl_BIO_s_mem());
    sl_SSL_set_bio(s->ssl, s->rbio, s->wbio);
    if (server) sl_SSL_set_accept_state(s->ssl);
    else {
        sl_SSL_set_connect_state(s->ssl);
        if (host && *host && !strchr(host, ':') && strspn(host, "0123456789.") != strlen(host))
            sl_SSL_ctrl(s->ssl, 55, 0, (void *)host);   /* SSL_CTRL_SET_TLSEXT_HOSTNAME */
    }
    s->used = 1; s->server = server;
    return s;
}
static int bio_pending(void *b) { return (int)sl_BIO_ctrl(b, 10, 0, 0); }   /* BIO_CTRL_PENDING */
/* the bytes OpenSSL wrote: into the output token (allocated, or the program's buffer) */
static vb_i32 put_token(sctx *s, const vb_i32 *odesc, int alloc)
{
    int n = bio_pending(s->wbio), nb;
    vb_i32 *ob = sec_bufs(odesc, &nb);
    if (!ob || nb < 1) { if (n > 0) { unsigned char *t = (unsigned char *)malloc((size_t)n); sl_BIO_read(s->wbio, t, n); free(t); } return SEC_OK; }
    for (int i = 0; i < nb; i++) if (ob[3 * i + 1] == SB_TOKEN || i == 0) {
        if (n <= 0) { ob[3 * i] = 0; if (alloc) ob[3 * i + 2] = 0; ob[3 * i + 1] = SB_TOKEN; return SEC_OK; }
        unsigned char *t = (unsigned char *)malloc((size_t)n);
        sl_BIO_read(s->wbio, t, n);
        vb_i32 r = SEC_OK;
        if (alloc) { ob[3 * i + 2] = sp_alloc(t, n); ob[3 * i] = n; }
        else {
            unsigned char *d = ob[3 * i] >= n ? (unsigned char *)vb_ptr_try(ob[3 * i + 2], n) : 0;
            if (d) { memcpy(d, t, (size_t)n); ob[3 * i] = n; } else r = SEC_E_BUFFER_TOO_SMALL;
        }
        ob[3 * i + 1] = SB_TOKEN;
        free(t);
        return r;
    }
    return SEC_OK;
}
/* one step of the handshake (Initialize / AcceptSecurityContext) */
static vb_i64 sp_step(args *x, int server, int icred, int ictx, int iin, int ireq, int inew, int iout, int iattr, const char *host)
{
    if (!sl_load()) return SEC_E_INTERNAL_ERROR;
    scred *c = cred_at(sec_handle(x, icred));
    vb_i32 *hctx = (x->a[ictx].kind == VBD_INT && !x->a[ictx].i) ? 0 : (vb_i32 *)a_ptr(x, ictx, 8);
    sctx *s = hctx ? ctx_at(hctx) : 0;
    if (hctx && !s) return SEC_E_INVALID_HANDLE;
    vb_i32 req = (vb_i32)a_int(x, ireq);
    int alloc = (req & 0x100) != 0;             /* ISC_REQ_ALLOCATE_MEMORY / ASC_REQ_ALLOCATE_MEMORY */
    const vb_i32 *idesc = (x->a[iin].kind == VBD_INT && !x->a[iin].i) ? 0 : (const vb_i32 *)a_ptr(x, iin, 12);
    const vb_i32 *odesc = (x->a[iout].kind == VBD_INT && !x->a[iout].i) ? 0 : (const vb_i32 *)a_ptr(x, iout, 12);
    int nin = 0; vb_i32 *ib = sec_bufs(idesc, &nin);
    if (!s) {
        if (!c) return SEC_E_INVALID_HANDLE;
        if (!(s = ctx_new(c, server, host))) return SEC_E_INTERNAL_ERROR;
        s->cred = (vb_i32)(c - sp_cred) + 1;
        for (int i = 0; ib && i < nin; i++) if (ib[3 * i + 1] == SB_ALPN && ib[3 * i] > 10) {   /* SEC_APPLICATION_PROTOCOLS */
            const unsigned char *a = (const unsigned char *)vb_ptr_try(ib[3 * i + 2], ib[3 * i]);
            vb_i32 ext; vb_u16 ln;
            if (!a) continue;
            memcpy(&ext, a + 4, 4); memcpy(&ln, a + 8, 2);
            if (ext == 2 && ln > 0 && ln < sizeof s->alpn && 10 + ln <= ib[3 * i]) {   /* SecApplicationProtocolNegotiationExt_ALPN */
                memcpy(s->alpn, a + 10, ln); s->nalpn = ln;
                if (!server) sl_SSL_set_alpn_protos(s->ssl, s->alpn, (unsigned)s->nalpn);
            }
        }
        vb_i32 *hn = (vb_i32 *)a_ptr(x, inew, 8);
        if (hn) { hn[0] = (vb_i32)(s - sp_ctx) + 1; hn[1] = SSPI_MAGIC; }
    }
    if (s->done && s->closed) {                 /* after ApplyControlToken(SCHANNEL_SHUTDOWN): the close_notify */
        sl_SSL_shutdown(s->ssl);
        vb_i32 r = put_token(s, odesc, alloc);
        return r ? r : SEC_I_CONTEXT_EXPIRED;
    }
    /* the input token: to OpenSSL (all of it; what is left after the handshake: SECBUFFER_EXTRA) */
    int tokidx = -1;
    for (int i = 0; ib && i < nin; i++) if (ib[3 * i + 1] == SB_TOKEN && ib[3 * i] > 0) {
        const unsigned char *d = (const unsigned char *)vb_ptr_try(ib[3 * i + 2], ib[3 * i]);
        if (d) sl_BIO_write(s->rbio, d, ib[3 * i]);
        tokidx = i;
        break;
    }
    int rc = sl_SSL_do_handshake(s->ssl);
    vb_i32 *attr = (x->a[iattr].kind == VBD_INT && !x->a[iattr].i) ? 0 : (vb_i32 *)a_ptr(x, iattr, 4);
    if (attr) *attr = req & 0x0003C11C;
    if (rc == 1) {
        s->done = 1;
        vb_i32 r = put_token(s, odesc, alloc);
        int left = bio_pending(s->rbio);
        if (left > 0 && ib && tokidx >= 0) {    /* the bytes after the handshake: given back */
            unsigned char *t = (unsigned char *)malloc((size_t)left);
            sl_BIO_read(s->rbio, t, left);
            free(t);
            for (int i = 0; i < nin; i++) if (i != tokidx && (ib[3 * i + 1] == SB_EMPTY || ib[3 * i + 1] == SB_EXTRA)) {
                ib[3 * i + 1] = SB_EXTRA; ib[3 * i] = left; ib[3 * i + 2] = 0; break;
            }
        }
        return r ? r : SEC_OK;
    }
    int e = sl_SSL_get_error(s->ssl, rc);
    if (e == 2 || e == 3) {                     /* SSL_ERROR_WANT_READ / WANT_WRITE: more of the other side */
        vb_i32 r = put_token(s, odesc, alloc);
        return r ? r : SEC_I_CONTINUE_NEEDED;
    }
    put_token(s, odesc, alloc);                 /* (an alert for the other side) */
    unsigned long ec = cr_ERR_get_error();
    int reason = (int)(ec & 0x7FFFFF);
    cr_ERR_clear_error();
    /* SSL_R_NO_SHARED_CIPHER 193, UNSUPPORTED_PROTOCOL 258, NO_PROTOCOLS_AVAILABLE 191, WRONG_VERSION_NUMBER 267,
       TLSV1_ALERT_PROTOCOL_VERSION 1070, SSLV3_ALERT_HANDSHAKE_FAILURE 1040 */
    if (reason == 193 || reason == 258 || reason == 191 || reason == 1070 || reason == 1040 || reason == 267) return SEC_E_ALGORITHM_MISMATCH;
    return SEC_E_ILLEGAL_MESSAGE;
}
/* InitializeSecurityContextA(phCredential, phContext, pszTargetName, fContextReq, Reserved1, TargetDataRep, pInput,
   Reserved2, phNewContext, pOutput, pfContextAttr, ptsExpiry) */
static vb_i64 s_InitializeSecurityContext(args *x)
{
    const char *host = a_str(x, 2);
    return sp_step(x, 0, 0, 1, 6, 3, 8, 9, 10, host);
}
/* AcceptSecurityContext(phCredential, phContext, pInput, fContextReq, TargetDataRep, phNewContext, pOutput,
   pfContextAttr, ptsExpiry) */
static vb_i64 s_AcceptSecurityContext(args *x) { return sp_step(x, 1, 0, 1, 2, 3, 5, 6, 7, 0); }
/* ApplyControlToken(phContext, pInput): SCHANNEL_SHUTDOWN (1) - the next Initialize/Accept gives the close_notify */
static vb_i64 s_ApplyControlToken(args *x)
{
    sctx *s = ctx_at(sec_handle(x, 0));
    if (!s) return SEC_E_INVALID_HANDLE;
    int n; vb_i32 *b = sec_bufs((const vb_i32 *)a_ptr(x, 1, 12), &n);
    const vb_i32 *t = b && n > 0 && b[0] >= 4 ? (const vb_i32 *)vb_ptr_try(b[2], 4) : 0;
    if (!t) return SEC_E_INVALID_TOKEN;
    if (*t == 1) s->closed = 1;
    return SEC_OK;
}
/* ALG_IDs of the connection (SecPkgContext_ConnectionInfo) */
static void conn_info(sctx *s, vb_i32 *o)
{
    int v = sl_SSL_version(s->ssl), bits = 0;
    const void *ci = sl_SSL_get_current_cipher(s->ssl);
    const char *nm = ci ? sl_SSL_CIPHER_get_name(ci) : "";
    if (ci) sl_SSL_CIPHER_get_bits(ci, &bits);
    o[0] = v == 0x304 ? (s->server ? 0x1000 : 0x2000) : v == 0x303 ? (s->server ? 0x400 : 0x800) : v == 0x302 ? (s->server ? 0x100 : 0x200) : (s->server ? 0x40 : 0x80);
    o[1] = strstr(nm, "AES") ? (bits == 128 ? 0x660E : bits == 192 ? 0x660F : 0x6610) : strstr(nm, "CHACHA") ? 0x6614 : strstr(nm, "DES") ? 0x6603 : 0x6801;
    o[2] = bits;
    o[3] = strstr(nm, "SHA384") ? 0x800D : strstr(nm, "SHA256") || v == 0x304 ? 0x800C : 0x8004;
    o[4] = o[3] == 0x800D ? 384 : o[3] == 0x800C ? 256 : 160;
    o[5] = strstr(nm, "ECDHE") || v == 0x304 ? 0xAE06 : strstr(nm, "DHE") ? 0xAA02 : 0xA400;
    o[6] = o[5] == 0xA400 ? 2048 : 256;
}
/* QueryContextAttributesA(phContext, ulAttribute, pBuffer) */
static vb_i64 s_QueryContextAttributes(args *x)
{
    sctx *s = ctx_at(sec_handle(x, 0));
    if (!s || !s->ssl) return SEC_E_INVALID_HANDLE;
    vb_i32 at = (vb_i32)a_int(x, 1);
    switch (at) {
    case 4: {                                   /* SECPKG_ATTR_STREAM_SIZES */
        vb_i32 *o = (vb_i32 *)a_ptr(x, 2, 20); if (!o) return SEC_E_INTERNAL_ERROR;
        o[0] = 5; o[1] = 128; o[2] = 16384; o[3] = 4; o[4] = 16;
        return SEC_OK; }
    case 0x5A: {                                /* SECPKG_ATTR_CONNECTION_INFO */
        vb_i32 *o = (vb_i32 *)a_ptr(x, 2, 28); if (!o) return SEC_E_INTERNAL_ERROR;
        conn_info(s, o);
        return SEC_OK; }
    case 0x64: {                                /* SECPKG_ATTR_CIPHER_INFO: dwVersion, dwProtocol, dwCipherSuite,
                                                   dwBaseCipherSuite, szCipherSuite[64], szCipher[64] ... (WCHAR) */
        unsigned char *o = (unsigned char *)a_ptr(x, 2, 920); if (!o) return SEC_E_INTERNAL_ERROR;
        memset(o, 0, 920);
        const void *ci = sl_SSL_get_current_cipher(s->ssl);
        vb_i32 h[4] = { 1, 0, ci ? (vb_i32)(sl_SSL_CIPHER_get_id(ci) & 0xFFFF) : 0, 0 };
        vb_i32 ciw[7]; conn_info(s, ciw); h[1] = ciw[0]; h[3] = h[2];
        memcpy(o, h, 16);
        const char *nm = ci ? sl_SSL_CIPHER_standard_name(ci) : "";
        for (int i = 0; nm && nm[i] && i < 63; i++) o[16 + 2 * i] = (unsigned char)nm[i];
        return SEC_OK; }
    case 0x53: {                                /* SECPKG_ATTR_REMOTE_CERT_CONTEXT: the peer's certificate, its chain in
                                                   a store of memory (hCertStore) */
        vb_i32 *o = (vb_i32 *)a_ptr(x, 2, 4); if (!o) return SEC_E_INTERNAL_ERROR;
        void *pc = sl_SSL_get1_peer_certificate(s->ssl);
        if (!pc) { *o = 0; return (vb_i32)0x80090305 == 0 ? 0 : SEC_E_NO_CREDENTIALS; }
        cstore *st; vb_i32 hs = store_new(1, &st);
        vb_i32 leaf = 0;
        unsigned char *der = 0; int n = sl_i2d_X509(pc, &der);
        if (hs && n > 0) add_to_store(st, der, n, 0, 4, &leaf);
        if (der) cr_CRYPTO_free(der, "", 0);
        cr_X509_free(pc);
        void *sk = sl_SSL_get_peer_cert_chain(s->ssl);
        for (int i = 0; sk && i < cr_OPENSSL_sk_num(sk); i++) {
            unsigned char *d2 = 0; int n2 = sl_i2d_X509(cr_OPENSSL_sk_value(sk, i), &d2);
            if (n2 > 0) add_to_store(st, d2, n2, 0, 2, 0);
            if (d2) cr_CRYPTO_free(d2, "", 0);
        }
        if (st) { if (--st->refs <= 0) st->refs = 1; }   /* (the store lives while the context of its certificate does) */
        *o = leaf;
        return leaf ? SEC_OK : SEC_E_INTERNAL_ERROR; }
    case 35: {                                  /* SECPKG_ATTR_APPLICATION_PROTOCOL: ProtoNegoStatus, ProtoNegoExt,
                                                   ProtocolIdSize (a byte), ProtocolId[255] */
        unsigned char *o = (unsigned char *)a_ptr(x, 2, 264); if (!o) return SEC_E_INTERNAL_ERROR;
        memset(o, 0, 264);
        const unsigned char *p = 0; unsigned int n = 0;
        sl_SSL_get0_alpn_selected(s->ssl, &p, &n);
        vb_i32 st = n ? 1 : 2, ext = 2;         /* Success / SelectedClientOnly-None */
        memcpy(o, &st, 4); memcpy(o + 4, &ext, 4); o[8] = (unsigned char)n;
        if (n) memcpy(o + 9, p, n);
        return SEC_OK; }
    case 0x59: {                                /* SECPKG_ATTR_ISSUER_LIST_EX: none */
        vb_i32 *o = (vb_i32 *)a_ptr(x, 2, 8); if (!o) return SEC_E_INTERNAL_ERROR;
        o[0] = 0; o[1] = 0;
        return SEC_OK; }
    }
    return SEC_E_UNSUPPORTED_FUNCTION;
}
/* EncryptMessage(phContext, fQOP, pMessage, MessageSeqNo): STREAM_HEADER, DATA, STREAM_TRAILER - the record OpenSSL
   makes of the data, in the three (the program sends their bytes one after the other) */
static vb_i64 s_EncryptMessage(args *x)
{
    sctx *s = ctx_at(sec_handle(x, 0));
    if (!s || !s->done) return SEC_E_INVALID_HANDLE;
    int n; vb_i32 *b = sec_bufs((const vb_i32 *)a_ptr(x, 2, 12), &n);
    int ih = -1, id = -1, it = -1;
    for (int i = 0; b && i < n; i++) {
        if (b[3 * i + 1] == SB_HEADER && ih < 0) ih = i;
        else if (b[3 * i + 1] == SB_DATA && id < 0) id = i;
        else if (b[3 * i + 1] == SB_TRAILER && it < 0) it = i;
    }
    if (ih < 0 || id < 0 || it < 0) return SEC_E_INVALID_TOKEN;
    vb_i32 nd = b[3 * id];
    unsigned char *pd = nd > 0 ? (unsigned char *)vb_ptr_try(b[3 * id + 2], nd) : 0;
    if (nd > 0 && !pd) return SEC_E_INVALID_TOKEN;
    if (nd > 0 && sl_SSL_write(s->ssl, pd, nd) <= 0) { cr_ERR_clear_error(); return SEC_E_INTERNAL_ERROR; }
    int rn = bio_pending(s->wbio);
    unsigned char *r = (unsigned char *)malloc((size_t)(rn > 0 ? rn : 1));
    if (rn > 0) sl_BIO_read(s->wbio, r, rn);
    vb_i32 hcap = b[3 * ih], tcap = b[3 * it];
    int nh = rn < hcap ? rn : hcap, ndd = rn - nh < nd ? rn - nh : nd, nt = rn - nh - ndd;
    unsigned char *ph = nh > 0 ? (unsigned char *)vb_ptr_try(b[3 * ih + 2], nh) : 0, *pt = nt > 0 ? (unsigned char *)vb_ptr_try(b[3 * it + 2], nt) : 0;
    if (nt > tcap || (nh > 0 && !ph) || (nt > 0 && !pt)) { free(r); return SEC_E_BUFFER_TOO_SMALL; }
    if (nh > 0) memcpy(ph, r, (size_t)nh);
    if (ndd > 0) memcpy(pd, r + nh, (size_t)ndd);
    if (nt > 0) memcpy(pt, r + nh + ndd, (size_t)nt);
    b[3 * ih] = nh; b[3 * id] = ndd; b[3 * it] = nt;
    free(r);
    return SEC_OK;
}
/* DecryptMessage(phContext, pMessage, MessageSeqNo, pfQOP): one record of the DATA buffer, in place - STREAM_HEADER,
   DATA (the plain text), STREAM_TRAILER, EXTRA (the bytes after it); SEC_E_INCOMPLETE_MESSAGE (MISSING) when the
   record is not all there; SEC_I_CONTEXT_EXPIRED for the close_notify */
static vb_i64 s_DecryptMessage(args *x)
{
    sctx *s = ctx_at(sec_handle(x, 0));
    if (!s || !s->done) return SEC_E_INVALID_HANDLE;
    int n; vb_i32 *b = sec_bufs((const vb_i32 *)a_ptr(x, 1, 12), &n);
    int id = -1;
    for (int i = 0; b && i < n; i++) if (b[3 * i + 1] == SB_DATA) { id = i; break; }
    if (id < 0 || n < 4) return SEC_E_INVALID_TOKEN;
    vb_i32 nin = b[3 * id], vin = b[3 * id + 2];
    unsigned char *in = nin > 0 ? (unsigned char *)vb_ptr_try(vin, nin) : 0;
    int others[3], no = 0;
    for (int i = 0; i < n && no < 3; i++) if (i != id) others[no++] = i;
    if (nin < 5 || !in) {
        b[3 * others[0] + 1] = SB_MISSING; b[3 * others[0]] = 5 - (nin > 0 ? nin : 0);
        return SEC_E_INCOMPLETE_MESSAGE;
    }
    int rl = 5 + (in[3] << 8 | in[4]);
    if (nin < rl) { b[3 * others[0] + 1] = SB_MISSING; b[3 * others[0]] = rl - nin; return SEC_E_INCOMPLETE_MESSAGE; }
    sl_BIO_write(s->rbio, in, rl);
    unsigned char *pt = (unsigned char *)malloc((size_t)rl + 16384);
    int got = 0, k;
    vb_i64 res = SEC_OK;
    while ((k = sl_SSL_read(s->ssl, pt + got, rl + 16384 - got)) > 0) got += k;
    int e = sl_SSL_get_error(s->ssl, k);
    if (e == 6) res = SEC_I_CONTEXT_EXPIRED;    /* SSL_ERROR_ZERO_RETURN: close_notify */
    else if (e != 2 && e != 3) { cr_ERR_clear_error(); free(pt); return got ? SEC_OK : SEC_E_DECRYPT_FAILURE; }
    if (got > rl - 5) got = rl - 5;
    if (got > 0) memcpy(in + 5, pt, (size_t)got);
    free(pt);
    /* the buffers as SChannel leaves them */
    b[3 * id + 1] = SB_HEADER; b[3 * id] = 5;
    b[3 * others[0] + 1] = SB_DATA; b[3 * others[0]] = got; b[3 * others[0] + 2] = vin + 5;
    b[3 * others[1] + 1] = SB_TRAILER; b[3 * others[1]] = rl - 5 - got; b[3 * others[1] + 2] = vin + 5 + got;
    if (nin > rl) { b[3 * others[2] + 1] = SB_EXTRA; b[3 * others[2]] = nin - rl; b[3 * others[2] + 2] = vin + rl; }
    else { b[3 * others[2] + 1] = SB_EMPTY; b[3 * others[2]] = 0; b[3 * others[2] + 2] = 0; }
    return res;
}

#define SSPI_APIS \
    { "ncrypt", "NCryptOpenStorageProvider", n_OpenStorageProvider }, { "ncrypt", "NCryptOpenKey", n_OpenKey }, \
    { "ncrypt", "NCryptImportKey", n_ImportKey }, { "ncrypt", "NCryptFreeObject", n_FreeObject }, \
    { "ncrypt", "NCryptDeleteKey", n_DeleteKey }, { "ncrypt", "NCryptSignHash", n_SignHash }, \
    { "ncrypt", "NCryptVerifySignature", n_VerifySignature }, { "ncrypt", "NCryptExportKey", n_ExportKey }, \
    { "ncrypt", "NCryptDecrypt", n_Decrypt }, { "ncrypt", "NCryptGetProperty", n_GetProperty }, \
    { "secur32", "AcquireCredentialsHandleA", s_AcquireCredentialsHandle }, \
    { "secur32", "AcquireCredentialsHandle", s_AcquireCredentialsHandle }, \
    { "secur32", "FreeCredentialsHandle", s_FreeCredentialsHandle }, \
    { "secur32", "InitializeSecurityContextA", s_InitializeSecurityContext }, \
    { "secur32", "InitializeSecurityContext", s_InitializeSecurityContext }, \
    { "secur32", "AcceptSecurityContext", s_AcceptSecurityContext }, \
    { "secur32", "DeleteSecurityContext", s_DeleteSecurityContext }, \
    { "secur32", "FreeContextBuffer", s_FreeContextBuffer }, \
    { "secur32", "QueryContextAttributesA", s_QueryContextAttributes }, \
    { "secur32", "QueryContextAttributes", s_QueryContextAttributes }, \
    { "secur32", "EncryptMessage", s_EncryptMessage }, { "secur32", "DecryptMessage", s_DecryptMessage }, \
    { "secur32", "ApplyControlToken", s_ApplyControlToken },
