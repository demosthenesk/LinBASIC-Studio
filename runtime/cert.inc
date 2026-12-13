/* cert.inc - crypt32 on Linux (Phase 37; included by winapi.inc after crypt.inc): X.509 certificates as Windows gives
 * them (CERT_CONTEXT / CERT_INFO in the 32-bit layout, at addresses of the map), their properties, stores (memory,
 * the system stores MY / ROOT / CA ... kept in <data>/linbasic-studio/crypto/stores, ROOT with the CAs of the system),
 * X.500 names (CertStrToName / CertNameToStr / CertGetNameString), CryptDecodeObjectEx / CryptEncodeObjectEx of the
 * structures programs use, PFX (PKCS #12 with OpenSSL), CertCreateSelfSignCertificate, chains and their policies.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#define CRYPT_E_NOT_FOUND 0x80092004
#define CRYPT_E_EXISTS 0x80092005
#define CRYPT_E_NO_MATCH 0x80092009
#define CRYPT_E_ASN1_BADTAG 0x8009310B
#define CRYPT_E_ASN1_EOD 0x80093102
#define CRYPT_E_INVALID_X500_STRING 0x80092023
#define CRYPT_E_NO_KEY_PROPERTY 0x8009200B
#define CRYPT_E_ASN1_CORRUPT 0x80093100

static char *cr_u8(vbs s) { return strdup(vb_stoutf8(s)); }        /* (malloc'd copies of the temporaries) */
static char *cr_ansi(vbs s) { return strdup(vb_stoansi(s, 0)); }

/* ---------------------------------------------------------------- DER */
typedef struct { const unsigned char *p; int n; } dspan;          /* a TLV: p its first byte, n its whole length */
static int der_get(const unsigned char *p, int n, int *tag, int *hl, int *len)
{
    if (n < 2) return 0;
    int t = p[0], l = p[1], h = 2;
    if (l & 0x80) {
        int k = l & 0x7F;
        if (k < 1 || k > 4 || n < 2 + k) return 0;
        l = 0;
        for (int i = 0; i < k; i++) l = (l << 8) | p[2 + i];
        h = 2 + k;
    }
    if (l < 0 || h + l > n) return 0;
    *tag = t; *hl = h; *len = l;
    return 1;
}
/* the elements of a constructed TLV, one after another: it = the content, *e the next element */
static int der_next(dspan *it, dspan *e, int *tag)
{
    int t, h, l;
    if (it->n <= 0 || !der_get(it->p, it->n, &t, &h, &l)) return 0;
    e->p = it->p; e->n = h + l;
    if (tag) *tag = t;
    it->p += h + l; it->n -= h + l;
    return 1;
}
static dspan der_content(dspan e)
{
    int t, h, l; dspan c = { e.p, 0 };
    if (der_get(e.p, e.n, &t, &h, &l)) { c.p = e.p + h; c.n = l; }
    return c;
}
typedef struct { unsigned char *b; int n, cap; } dbuf;
static void db_put(dbuf *d, const void *p, int n)
{
    if (d->n + n > d->cap) { d->cap = (d->n + n) * 2 + 64; d->b = (unsigned char *)realloc(d->b, (size_t)d->cap); }
    if (n) memcpy(d->b + d->n, p, (size_t)n);
    d->n += n;
}
static void db_byte(dbuf *d, int c) { unsigned char b = (unsigned char)c; db_put(d, &b, 1); }
static void db_tlv(dbuf *d, int tag, const void *p, int n)
{
    db_byte(d, tag);
    if (n < 128) db_byte(d, n);
    else if (n < 256) { db_byte(d, 0x81); db_byte(d, n); }
    else if (n < 65536) { db_byte(d, 0x82); db_byte(d, n >> 8); db_byte(d, n); }
    else { db_byte(d, 0x83); db_byte(d, n >> 16); db_byte(d, n >> 8); db_byte(d, n); }
    db_put(d, p, n);
}
static void db_wrap(dbuf *d, int tag, dbuf *in) { db_tlv(d, tag, in->b, in->n); free(in->b); in->b = 0; in->n = in->cap = 0; }
static void db_int(dbuf *d, const unsigned char *be, int n)   /* a positive INTEGER from big-endian bytes */
{
    while (n > 1 && !be[0]) { be++; n--; }
    unsigned char t[1100];
    int k = 0;
    if (n && (be[0] & 0x80)) t[k++] = 0;
    memcpy(t + k, be, (size_t)n);
    db_tlv(d, 0x02, t, n + k);
}
static void db_small(dbuf *d, long v)
{
    unsigned char b[8]; int n = 0;
    for (int i = 7; i >= 0; i--) { unsigned char c = (unsigned char)(v >> (i * 8)); if (n || c || i == 0) b[n++] = c; }
    unsigned char t[9]; int k = 0;
    if (b[0] & 0x80) t[k++] = 0;
    memcpy(t + k, b, (size_t)n);
    db_tlv(d, 0x02, t, n + k);
}
/* OIDs: dotted text <-> DER content */
static int oid_enc(const char *s, unsigned char *out)
{
    unsigned long v[64]; int n = 0;
    while (*s && n < 64) {
        char *e; v[n++] = strtoul(s, &e, 10);
        if (e == s) return 0;
        s = *e == '.' ? e + 1 : e;
        if (*e && *e != '.') return 0;
    }
    if (n < 2) return 0;
    int k = 0;
    unsigned long first[1] = { v[0] * 40 + v[1] };
    for (int i = 1; i < n; i++) {
        unsigned long x = i == 1 ? first[0] : v[i];
        unsigned char t[10]; int m = 0;
        do { t[m++] = (unsigned char)(x & 0x7F); x >>= 7; } while (x);
        while (m--) out[k++] = (unsigned char)(t[m] | (m ? 0x80 : 0));
    }
    return k;
}
static void oid_dec(const unsigned char *p, int n, char *out, size_t cap)
{
    size_t o = 0; unsigned long x = 0; int first = 1;
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        x = (x << 7) | (p[i] & 0x7F);
        if (!(p[i] & 0x80)) {
            if (first) { unsigned long a = x < 80 ? x / 40 : 2; o += (size_t)snprintf(out + o, cap - o, "%lu.%lu", a, x - a * 40); first = 0; }
            else o += (size_t)snprintf(out + o, cap - o, ".%lu", x);
            x = 0;
            if (o >= cap) { out[cap - 1] = 0; return; }
        }
    }
}
static void db_oid(dbuf *d, const char *oid) { unsigned char t[80]; int n = oid_enc(oid, t); db_tlv(d, 0x06, t, n); }
/* times: UTCTime / GeneralizedTime <-> FILETIME (100 ns since 1601) */
static long long cr_days(int y, int m, int d)
{
    y -= m <= 2; long long era = (y >= 0 ? y : y - 399) / 400; int yoe = (int)(y - era * 400);
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
static vb_i64 asn_time(dspan e)
{
    int t, h, l; if (!der_get(e.p, e.n, &t, &h, &l)) return 0;
    const unsigned char *s = e.p + h; int y, k = 0;
    #define D2(i) ((s[i] - '0') * 10 + (s[i + 1] - '0'))
    if (t == 0x17) { y = D2(0); y += y < 50 ? 2000 : 1900; k = 2; } else { y = D2(0) * 100 + D2(2); k = 4; }
    int mo = D2(k), da = D2(k + 2), hh = D2(k + 4), mi = D2(k + 6), se = l > k + 8 && s[k + 8] != 'Z' ? D2(k + 8) : 0;
    #undef D2
    long long days = cr_days(y, mo, da) + 134774;      /* 1601-01-01 .. 1970-01-01 */
    return ((days * 86400 + hh * 3600 + mi * 60 + se) * 10000000LL);
}
static void db_time(dbuf *d, vb_i64 ft)
{
    long long secs = ft / 10000000LL - 134774LL * 86400;
    time_t tt = (time_t)secs; struct tm g; gmtime_r(&tt, &g);
    char b[64];
    if (g.tm_year + 1900 >= 1950 && g.tm_year + 1900 < 2050) {
        snprintf(b, sizeof b, "%02d%02d%02d%02d%02d%02dZ", (g.tm_year + 1900) % 100, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec);
        db_tlv(d, 0x17, b, 13);
    } else {
        snprintf(b, sizeof b, "%04d%02d%02d%02d%02d%02dZ", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec);
        db_tlv(d, 0x18, b, 15);
    }
}
static vb_i64 ft_now(void)
{
    struct timeval tv; gettimeofday(&tv, 0);
    return ((long long)tv.tv_sec + 134774LL * 86400) * 10000000LL + tv.tv_usec * 10LL;
}

/* ---------------------------------------------------------------- memory the program reads: a block at a mapped address */
typedef struct { unsigned char *b; int n, cap; int fix[1024][2]; int nfix; } lay;
static int lay_put(lay *l, const void *p, int n, int align)
{
    while (l->n % align) { if (l->n + 1 > l->cap) { l->cap = l->cap * 2 + 256; l->b = (unsigned char *)realloc(l->b, (size_t)l->cap); } l->b[l->n++] = 0; }
    if (l->n + n > l->cap) { l->cap = (l->n + n) * 2 + 256; l->b = (unsigned char *)realloc(l->b, (size_t)l->cap); }
    int o = l->n;
    if (p) memcpy(l->b + o, p, (size_t)n); else memset(l->b + o, 0, (size_t)n);
    l->n += n;
    return o;
}
static void lay_ptr(lay *l, int slot, int target) { if (l->nfix < 1024) { l->fix[l->nfix][0] = slot; l->fix[l->nfix][1] = target; l->nfix++; } }
static void lay_long(lay *l, int slot, vb_i32 v) { memcpy(l->b + slot, &v, 4); }
static int lay_str(lay *l, const char *s) { return lay_put(l, s, (int)strlen(s) + 1, 1); }
static int lay_wstr(lay *l, const char *utf8)   /* a string of the program as UTF-16 */
{
    vbs w = vb_sfromutf8(utf8);
    int o = lay_put(l, w.p, (w.len + 1) * 2, 2);
    return o;
}
/* the block at its address: base, with its pointers set (real: where it is) */
static vb_i32 lay_place(lay *l, unsigned char *at, vb_i32 base)
{
    memcpy(at, l->b, (size_t)l->n);
    for (int i = 0; i < l->nfix; i++) { vb_i32 v = base + l->fix[i][1]; memcpy(at + l->fix[i][0], &v, 4); }
    return base;
}
static vb_i32 lay_done(lay *l, unsigned char **real)
{
    unsigned char *m = (unsigned char *)calloc(1, (size_t)l->n + 16);
    vb_i32 base = map_addr(m, l->n + 8);
    lay_place(l, m, base);
    if (real) *real = m;
    free(l->b); memset(l, 0, sizeof *l);
    return base;
}
/* a block of LocalAlloc (CRYPT_DECODE_ALLOC_FLAG: the program frees it with LocalFree) */
static vb_i32 cr_localalloc(int n, unsigned char **real)
{
    vb_dllarg d[2]; memset(d, 0, sizeof d);
    d[0].kind = VBD_INT; d[0].i = 0x40; d[1].kind = VBD_INT; d[1].i = n;
    args y = { d, 2, 0 };
    vb_i32 h = (vb_i32)k_GlobalAlloc(&y);
    *real = h ? (unsigned char *)vb_ptr_try(h, n) : 0;
    return *real ? h : 0;
}
static vb_i32 cr_rd32(vb_i32 addr) { const unsigned char *p = addr ? (const unsigned char *)vb_ptr_try(addr, 4) : 0; vb_i32 v = 0; if (p) memcpy(&v, p, 4); return v; }
static const unsigned char *cr_mem(vb_i32 addr, vb_i32 n) { return addr && n >= 0 ? (const unsigned char *)vb_ptr_try(addr, n ? n : 1) : 0; }

/* ---------------------------------------------------------------- X.500 names */
static const struct { const char *key, *oid; } x500_keys[] = {
    { "CN", "2.5.4.3" }, { "L", "2.5.4.7" }, { "O", "2.5.4.10" }, { "OU", "2.5.4.11" }, { "E", "1.2.840.113549.1.9.1" },
    { "C", "2.5.4.6" }, { "S", "2.5.4.8" }, { "STREET", "2.5.4.9" }, { "T", "2.5.4.12" }, { "G", "2.5.4.42" },
    { "I", "2.5.4.43" }, { "SN", "2.5.4.4" }, { "DC", "0.9.2342.19200300.100.1.25" }, { "SERIALNUMBER", "2.5.4.5" },
    { "Description", "2.5.4.13" }, { "PostalCode", "2.5.4.17" }, { "POBox", "2.5.4.18" }, { "Phone", "2.5.4.20" },
    { "X21Address", "2.5.4.24" }, { "dnQualifier", "2.5.4.46" }, { "Email", "1.2.840.113549.1.9.1" }, { "ST", "2.5.4.8" },
    { "Title", "2.5.4.12" }, { "GivenName", "2.5.4.42" }, { "Initials", "2.5.4.43" }, { "UID", "0.9.2342.19200300.100.1.1" },
    { "SubjectKeyIdentifier", 0 }, { 0, 0 } };
static const char *x500_key_of(const char *oid)
{
    for (int i = 0; x500_keys[i].key; i++) if (x500_keys[i].oid && !strcmp(x500_keys[i].oid, oid)) return x500_keys[i].key;
    return 0;
}
static int printable_ch(unsigned c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || strchr(" '()+,-./:=?", (int)c) != 0;
}
/* an attribute value as the program sees it (UTF-8 here) and its type: CERT_RDN_* */
static int rdn_type(int tag)
{
    switch (tag) {
    case 0x12: return 3; case 0x13: return 4; case 0x14: return 5; case 0x15: return 6; case 0x16: return 7;
    case 0x19: return 8; case 0x1A: return 9; case 0x1B: return 10; case 0x1C: return 11; case 0x1E: return 12; case 0x0C: return 13;
    case 0x04: return 2;
    }
    return 1;
}
static char *rdn_text(int tag, const unsigned char *p, int n)   /* malloc'd UTF-8 */
{
    dbuf d = { 0, 0, 0 };
    if (tag == 0x1E) {
        for (int i = 0; i + 1 < n; i += 2) { vb_u32 c = (vb_u32)(p[i] << 8 | p[i + 1]); char u[5]; int k = 0;
            if (c < 0x80) u[k++] = (char)c; else if (c < 0x800) { u[k++] = (char)(0xC0 | c >> 6); u[k++] = (char)(0x80 | (c & 0x3F)); }
            else { u[k++] = (char)(0xE0 | c >> 12); u[k++] = (char)(0x80 | ((c >> 6) & 0x3F)); u[k++] = (char)(0x80 | (c & 0x3F)); }
            db_put(&d, u, k); }
    } else if (tag == 0x1C) {
        for (int i = 0; i + 3 < n; i += 4) { vb_u32 c = (vb_u32)(p[i + 2] << 8 | p[i + 3]); char u[5]; int k = 0;
            if (c < 0x80) u[k++] = (char)c; else if (c < 0x800) { u[k++] = (char)(0xC0 | c >> 6); u[k++] = (char)(0x80 | (c & 0x3F)); }
            else { u[k++] = (char)(0xE0 | c >> 12); u[k++] = (char)(0x80 | ((c >> 6) & 0x3F)); u[k++] = (char)(0x80 | (c & 0x3F)); }
            db_put(&d, u, k); }
    } else if (tag == 0x14 || tag == 0x0C ? 0 : 0) {
    } else if (tag == 0x14) {
        for (int i = 0; i < n; i++) { unsigned c = p[i]; if (c < 0x80) db_byte(&d, (int)c); else { db_byte(&d, 0xC0 | (int)(c >> 6)); db_byte(&d, 0x80 | (int)(c & 0x3F)); } }
    } else db_put(&d, p, n);
    db_byte(&d, 0);
    return (char *)d.b;
}
typedef struct { char oid[64]; int tag; dspan val; int rdn; } nattr;
static int name_attrs(dspan name, nattr *out, int max)
{
    dspan seq = der_content(name), rdn, at;
    int n = 0, ri = 0;
    while (der_next(&seq, &rdn, 0)) {
        dspan set = der_content(rdn);
        while (der_next(&set, &at, 0) && n < max) {
            dspan av = der_content(at), oe, ve; int vt;
            if (!der_next(&av, &oe, 0) || !der_next(&av, &ve, &vt)) continue;
            dspan oc = der_content(oe);
            oid_dec(oc.p, oc.n, out[n].oid, sizeof out[n].oid);
            out[n].tag = vt; out[n].val = der_content(ve); out[n].rdn = ri;
            n++;
        }
        ri++;
    }
    return n;
}
static int needs_quote(const char *v)
{
    if (!*v) return 1;
    if (*v == ' ' || v[strlen(v) - 1] == ' ' || *v == '#') return 1;
    for (const char *p = v; *p; p++) if (strchr(",+=\"\n<>#;", *p)) return 1;
    return 0;
}
/* CertNameToStr: CERT_SIMPLE_NAME_STR 1, CERT_OID_NAME_STR 2, CERT_X500_NAME_STR 3, with the flags */
static char *name_to_str(dspan name, vb_i32 type)
{
    nattr a[64]; int n = name_attrs(name, a, 64);
    int t = type & 0xFF, rev = (type & 0x2000000) != 0;
    const char *sep = (type & 0x40000000) ? "; " : (type & 0x8000000) ? "\r\n" : ", ";
    const char *plus = (type & 0x20000000) ? ", " : " + ";
    dbuf d = { 0, 0, 0 };
    for (int k = 0; k < n; k++) {
        int i = rev ? n - 1 - k : k;
        if (k) { int same = rev ? a[i].rdn == a[i + 1].rdn : a[i].rdn == a[i - 1].rdn; const char *s = same ? plus : sep; db_put(&d, s, (int)strlen(s)); }
        char *v = rdn_text(a[i].tag, a[i].val.p, a[i].val.n);
        if (t == 2 || t == 3) {
            const char *key = t == 3 ? x500_key_of(a[i].oid) : 0;
            if (key) db_put(&d, key, (int)strlen(key));
            else { if (t == 3) db_put(&d, "OID.", 4); db_put(&d, a[i].oid, (int)strlen(a[i].oid)); }
            db_byte(&d, '=');
        }
        if (t != 1 && !(type & 0x10000000) && needs_quote(v)) {
            db_byte(&d, '"');
            for (char *p = v; *p; p++) { if (*p == '"') db_byte(&d, '"'); db_byte(&d, *p); }
            db_byte(&d, '"');
        } else db_put(&d, v, (int)strlen(v));
        free(v);
    }
    db_byte(&d, 0);
    return (char *)d.b;
}
/* CertStrToName: the text (UTF-8 here) to an encoded Name; err: the offset of the bad part */
static int str_to_name(const char *s, vb_i32 type, dbuf *out, int *err)
{
    int semi = (type & 0x40000000) != 0, crlf = (type & 0x8000000) != 0, noplus = (type & 0x20000000) != 0;
    int utf8 = (type & 0x40000) != 0;
    if ((type & 0xFF) == 1) { *err = 0; return 0; }
    typedef struct { char oid[64]; char *val; int rdn; } av;
    av a[64]; int n = 0, rdn = 0;
    const char *p = s;
    *err = -1;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        const char *ks = p;
        while (*p && *p != '=' && !(semi ? *p == ';' : crlf ? (*p == '\r' || *p == '\n') : (*p == ',' || *p == ';'))) p++;
        if (*p != '=') { *err = (int)(ks - s); goto bad; }
        char key[64]; int kl = (int)(p - ks);
        while (kl && (ks[kl - 1] == ' ')) kl--;
        if (kl <= 0 || kl > 63) { *err = (int)(ks - s); goto bad; }
        memcpy(key, ks, (size_t)kl); key[kl] = 0;
        const char *oid = 0;
        if (!strncasecmp(key, "OID.", 4)) oid = key + 4;
        else if (isdigit((unsigned char)key[0])) oid = key;
        else for (int i = 0; x500_keys[i].key; i++) if (x500_keys[i].oid && !strcasecmp(x500_keys[i].key, key)) { oid = x500_keys[i].oid; break; }
        if (!oid) { *err = (int)(ks - s); goto bad; }
        p++;
        while (*p == ' ') p++;
        dbuf v = { 0, 0, 0 };
        if (*p == '"') {
            p++;
            for (;;) {
                if (!*p) { *err = (int)(p - s); free(v.b); goto bad; }
                if (*p == '"') { if (p[1] == '"') { db_byte(&v, '"'); p += 2; continue; } p++; break; }
                db_byte(&v, *p++);
            }
            while (*p == ' ') p++;
        } else {
            const char *vs = p;
            while (*p && !(semi ? *p == ';' : crlf ? (*p == '\r' || *p == '\n') : (*p == ',' || *p == ';')) && !(!noplus && *p == '+')) p++;
            int vl = (int)(p - vs);
            while (vl && vs[vl - 1] == ' ') vl--;
            db_put(&v, vs, vl);
        }
        db_byte(&v, 0);
        if (n < 64) { snprintf(a[n].oid, sizeof a[n].oid, "%s", oid); a[n].val = (char *)v.b; a[n].rdn = rdn; n++; } else free(v.b);
        if (*p == '+' && !noplus) { p++; continue; }
        if (*p) { p++; while (*p == '\r' || *p == '\n') p++; }
        rdn++;
    }
    {
        dbuf seq = { 0, 0, 0 };
        for (int r = 0; r < rdn; r++) {
            dbuf parts[64]; int np = 0;
            for (int i = 0; i < n; i++) if (a[i].rdn == r) {
                dbuf one = { 0, 0, 0 }, inner = { 0, 0, 0 };
                db_oid(&inner, a[i].oid);
                const char *v = a[i].val; int asc = 1, pr = 1;
                for (const unsigned char *q = (const unsigned char *)v; *q; q++) { if (*q >= 0x80) asc = 0; if (!printable_ch(*q)) pr = 0; }
                int email = !strcmp(a[i].oid, "1.2.840.113549.1.9.1") || !strcmp(a[i].oid, "0.9.2342.19200300.100.1.25");
                if (email && asc) db_tlv(&inner, 0x16, v, (int)strlen(v));
                else if (pr) db_tlv(&inner, 0x13, v, (int)strlen(v));
                else if (utf8) db_tlv(&inner, 0x0C, v, (int)strlen(v));
                else {                          /* BMPString */
                    vbs w = vb_sfromutf8(v); dbuf b = { 0, 0, 0 };
                    for (int k = 0; k < w.len; k++) { db_byte(&b, w.p[k] >> 8); db_byte(&b, w.p[k] & 0xFF); }
                    db_tlv(&inner, 0x1E, b.b, b.n); free(b.b);
                }
                db_wrap(&one, 0x30, &inner);
                parts[np++] = one;
            }
            for (int i = 1; i < np; i++)        /* SET OF: in the order of their encodings */
                for (int j = i; j > 0; j--) {
                    int m = parts[j - 1].n < parts[j].n ? parts[j - 1].n : parts[j].n, c = memcmp(parts[j - 1].b, parts[j].b, (size_t)m);
                    if (c > 0 || (c == 0 && parts[j - 1].n > parts[j].n)) { dbuf t = parts[j]; parts[j] = parts[j - 1]; parts[j - 1] = t; } else break;
                }
            dbuf set = { 0, 0, 0 };
            for (int i = 0; i < np; i++) { db_put(&set, parts[i].b, parts[i].n); free(parts[i].b); }
            db_wrap(&seq, 0x31, &set);
        }
        db_wrap(out, 0x30, &seq);
    }
    for (int i = 0; i < n; i++) free(a[i].val);
    return 1;
bad:
    for (int i = 0; i < n; i++) free(a[i].val);
    return 0;
}

/* ---------------------------------------------------------------- certificates */
typedef struct cprop { vb_i32 id; unsigned char *b; int n; struct cprop *next; } cprop;
typedef struct ccert {
    int used, refs; vb_i32 addr;                /* addr: the CERT_CONTEXT of the program */
    unsigned char *blk;                         /* its memory */
    unsigned char *der; int nder;
    dspan tbs, issuer, subject, spki, serial, sigalg, sig, exts;
    vb_i64 nb, na;
    vb_i32 store;                               /* the store it is in (0: none) */
    cprop *props;
    char sigoid[64];
} ccert;
#define CC_MAX 2048
static ccert *cr_certs[CC_MAX];
static ccert *cert_of(vb_i32 addr)
{
    if (!addr) return 0;
    for (int i = 0; i < CC_MAX; i++) if (cr_certs[i] && cr_certs[i]->used && cr_certs[i]->addr == addr) return cr_certs[i];
    return 0;
}
static int cert_parse(ccert *c)
{
    dspan all = { c->der, c->nder }, it, e;
    int t;
    if (!der_next(&all, &e, &t) || t != 0x30) return 0;
    it = der_content(e);
    if (!der_next(&it, &c->tbs, &t) || t != 0x30 || !der_next(&it, &c->sigalg, 0) || !der_next(&it, &c->sig, 0)) return 0;
    dspan tb = der_content(c->tbs), f;
    int ver = 0;
    memset(&c->exts, 0, sizeof c->exts);
    if (!der_next(&tb, &f, &t)) return 0;
    if (t == 0xA0) { dspan v = der_content(der_content(f)); if (v.n == 1) ver = v.p[0]; if (!der_next(&tb, &f, &t)) return 0; }
    (void)ver;
    c->serial = f;
    dspan sa, val;
    if (!der_next(&tb, &sa, 0) || !der_next(&tb, &c->issuer, 0) || !der_next(&tb, &val, 0) || !der_next(&tb, &c->subject, 0) || !der_next(&tb, &c->spki, 0)) return 0;
    dspan vi = der_content(val), t1, t2;
    if (!der_next(&vi, &t1, 0) || !der_next(&vi, &t2, 0)) return 0;
    c->nb = asn_time(t1); c->na = asn_time(t2);
    while (der_next(&tb, &f, &t)) if (t == 0xA3) c->exts = der_content(f);
    dspan so = der_content(c->sigalg), oe; der_next(&so, &oe, 0);
    dspan oc = der_content(oe); oid_dec(oc.p, oc.n, c->sigoid, sizeof c->sigoid);
    return 1;
}
static int cert_version(ccert *c)
{
    dspan tb = der_content(c->tbs), f; int t;
    if (der_next(&tb, &f, &t) && t == 0xA0) { dspan v = der_content(der_content(f)); return v.n == 1 ? v.p[0] : 0; }
    return 0;
}
/* CERT_CONTEXT (20) + CERT_INFO (112) + what they point to, at one address */
static int lay_oid(lay *l, dspan oide) { char s[128]; dspan c = der_content(oide); oid_dec(c.p, c.n, s, sizeof s); return lay_str(l, s); }
static const unsigned char *nc_lo; static int nc_n; static vb_i32 nc_fake;   /* CRYPT_DECODE_NOCOPY_FLAG: the input */
static void lay_blob(lay *l, int at, const unsigned char *p, int n)
{
    lay_long(l, at, n);
    if (!n) return;
    if (nc_lo && p >= nc_lo && p + n <= nc_lo + nc_n) { vb_i32 a = nc_fake + (vb_i32)(p - nc_lo); memcpy(l->b + at + 4, &a, 4); return; }
    int o = lay_put(l, p, n, 4); lay_ptr(l, at + 4, o);
}

static void lay_algid(lay *l, int at, dspan alg)          /* CRYPT_ALGORITHM_IDENTIFIER at offset at */
{
    dspan it = der_content(alg), oe, pe;
    if (der_next(&it, &oe, 0)) { int o = lay_oid(l, oe); lay_ptr(l, at, o); }
    if (der_next(&it, &pe, 0)) lay_blob(l, at + 4, pe.p, pe.n);
}
static void lay_info(lay *l, int ci, ccert *c)            /* CERT_INFO at offset ci */
{
    lay_long(l, ci, cert_version(c));
    dspan sv = der_content(c->serial);
    unsigned char sr[256]; int sn = sv.n > 256 ? 256 : sv.n;
    rev(sr, sv.p, sn);
    lay_blob(l, ci + 4, sr, sn);
    dspan tb = der_content(c->tbs), f; int t;
    der_next(&tb, &f, &t); if (t == 0xA0) der_next(&tb, &f, &t);
    dspan sa; der_next(&tb, &sa, 0);
    lay_algid(l, ci + 12, sa);
    lay_blob(l, ci + 24, c->issuer.p, c->issuer.n);
    memcpy(l->b + ci + 32, &c->nb, 8); memcpy(l->b + ci + 40, &c->na, 8);
    lay_blob(l, ci + 48, c->subject.p, c->subject.n);
    dspan pk = der_content(c->spki), ae, be;
    der_next(&pk, &ae, 0); der_next(&pk, &be, 0);
    lay_algid(l, ci + 56, ae);
    dspan bits = der_content(be);
    if (bits.n > 0) { lay_blob(l, ci + 68, bits.p + 1, bits.n - 1); lay_long(l, ci + 76, bits.p[0]); }
    if (c->exts.n) {
        dspan seq = der_content(c->exts), ex; int ne = 0;
        dspan s2 = seq; while (der_next(&s2, &ex, 0)) ne++;
        int arr = lay_put(l, 0, ne * 16, 4);
        lay_long(l, ci + 104, ne); lay_ptr(l, ci + 108, arr);
        for (int i = 0; der_next(&seq, &ex, 0); i++) {
            dspan in = der_content(ex), oe, x2; int tt;
            der_next(&in, &oe, 0);
            int crit = 0;
            der_next(&in, &x2, &tt);
            if (tt == 0x01) { dspan b = der_content(x2); crit = b.n && b.p[0]; der_next(&in, &x2, &tt); }
            int os = lay_oid(l, oe); lay_ptr(l, arr + i * 16, os);
            lay_long(l, arr + i * 16 + 4, crit);
            dspan v = der_content(x2);
            lay_blob(l, arr + i * 16 + 8, v.p, v.n);
        }
    }
}
static ccert *cert_new(const unsigned char *der, int n, vb_i32 store)
{
    int i = 0;
    for (; i < CC_MAX && cr_certs[i] && cr_certs[i]->used; i++) ;
    if (i == CC_MAX) return 0;
    if (!cr_certs[i]) cr_certs[i] = (ccert *)calloc(1, sizeof(ccert));
    ccert *c = cr_certs[i];
    memset(c, 0, sizeof *c);
    lay l; memset(&l, 0, sizeof l);
    int cc = lay_put(&l, 0, 20, 4), ci = lay_put(&l, 0, 112, 4), dd = lay_put(&l, der, n, 4);
    lay_long(&l, cc, 0x10001 & 0xFFFF ? 1 : 1);
    lay_ptr(&l, cc + 4, dd); lay_long(&l, cc + 8, n); lay_ptr(&l, cc + 12, ci); lay_long(&l, cc + 16, store);
    c->der = (unsigned char *)malloc((size_t)n); memcpy(c->der, der, (size_t)n); c->nder = n;
    if (!cert_parse(c)) { free(c->der); free(l.b); return 0; }
    lay_info(&l, ci, c);
    c->addr = lay_done(&l, &c->blk);
    c->used = 1; c->refs = 1; c->store = store;
    return c;
}
static void cert_release(ccert *c)
{
    if (!c || --c->refs > 0) return;
    for (cprop *p = c->props, *q; p; p = q) { q = p->next; free(p->b); free(p); }
    free(c->der);
    c->used = 0; c->props = 0;   /* (the block stays: the map keeps its address) */
}
static cprop *prop_get(ccert *c, vb_i32 id) { for (cprop *p = c->props; p; p = p->next) if (p->id == id) return p; return 0; }
static void prop_set(ccert *c, vb_i32 id, const void *b, int n)
{
    cprop **pp = &c->props;
    while (*pp && (*pp)->id != id) pp = &(*pp)->next;
    if (!b) { if (*pp) { cprop *q = *pp; *pp = q->next; free(q->b); free(q); } return; }
    if (!*pp) { *pp = (cprop *)calloc(1, sizeof(cprop)); (*pp)->id = id; }
    free((*pp)->b); (*pp)->b = (unsigned char *)malloc((size_t)n + 1); memcpy((*pp)->b, b, (size_t)n); (*pp)->n = n;
}
static void props_copy(ccert *d, ccert *s) { for (cprop *p = s->props; p; p = p->next) prop_set(d, p->id, p->b, p->n); }

/* ---------------------------------------------------------------- stores */
typedef struct {
    int used, kind;                             /* 1 memory, 2 system (kept in a folder), 3 collection */
    vb_i32 refs; char name[64];
    ccert **c; int n, cap;
    int ro, sysroots;                           /* ROOT: the CAs of the system read */
} cstore;
#define HSTORE_BASE 0x00C80000
static cstore *cr_stores[256];
static cstore *store_of(vb_i32 h) { vb_i32 i = (h - HSTORE_BASE) / 8; return h >= HSTORE_BASE && i < 256 && (h - HSTORE_BASE) % 8 == 0 && cr_stores[i] && cr_stores[i]->used ? cr_stores[i] : 0; }
static vb_i32 store_new(int kind, cstore **out)
{
    for (int i = 0; i < 256; i++) if (!cr_stores[i] || !cr_stores[i]->used) {
        if (!cr_stores[i]) cr_stores[i] = (cstore *)calloc(1, sizeof(cstore));
        cstore *s = cr_stores[i];
        free(s->c); memset(s, 0, sizeof *s);
        s->used = 1; s->kind = kind; s->refs = 1;
        *out = s; return HSTORE_BASE + i * 8;
    }
    *out = 0; return 0;
}
static vb_i32 store_handle(cstore *s) { for (int i = 0; i < 256; i++) if (cr_stores[i] == s) return HSTORE_BASE + i * 8; return 0; }
static void store_append(cstore *s, ccert *c)
{
    if (s->n == s->cap) { s->cap = s->cap * 2 + 8; s->c = (ccert **)realloc(s->c, sizeof(ccert *) * (size_t)s->cap); }
    s->c[s->n++] = c;
}
static void sha1_of(const unsigned char *p, int n, unsigned char *out) { md_once(CALG_SHA1, p, (size_t)n, out); }
static void store_dir(const char *name, char *out, size_t n)
{
    char up[64]; size_t i = 0;
    for (; name[i] && i < sizeof up - 1; i++) up[i] = (char)toupper((unsigned char)name[i]);
    up[i] = 0;
    snprintf(out, n, "%s/stores", cr_dir()); mkdir(out, 0700);
    snprintf(out, n, "%s/stores/%s", cr_dir(), up); mkdir(out, 0700);
}
static void store_file(cstore *s, ccert *c, char *out, size_t n)
{
    char d[800]; unsigned char h[20]; char hx[41];
    store_dir(s->name, d, sizeof d);
    sha1_of(c->der, c->nder, h);
    for (int i = 0; i < 20; i++) snprintf(hx + i * 2, 3, "%02X", h[i]);
    snprintf(out, n, "%s/%s.crt", d, hx);
}
static void store_save_cert(cstore *s, ccert *c)   /* a certificate of a system store and its properties: one file */
{
    if (s->kind != 2 || s->ro) return;
    char path[900]; store_file(s, c, path, sizeof path);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fwrite("LBC1", 1, 4, f); fwrite(&c->nder, 4, 1, f); fwrite(c->der, 1, (size_t)c->nder, f);
    for (cprop *p = c->props; p; p = p->next) if (p->id != 1 && p->id != 78) { fwrite(&p->id, 4, 1, f); fwrite(&p->n, 4, 1, f); fwrite(p->b, 1, (size_t)p->n, f); }
    fclose(f);
}
static void store_forget_cert(cstore *s, ccert *c)
{
    if (s->kind != 2 || s->ro) return;
    char path[900]; store_file(s, c, path, sizeof path);
    remove(path);
}
static ccert *cert_in(cstore *s, const unsigned char *der, int n)
{
    ccert *c = cert_new(der, n, store_handle(s));
    if (c) store_append(s, c);
    return c;
}
static int b64_decode(const char *s, int n, unsigned char *out);
static void store_load_sys_roots(cstore *s)
{
    const char *files[] = { "/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt", "/etc/ssl/ca-bundle.pem", 0 };
    for (int i = 0; files[i]; i++) {
        FILE *f = fopen(files[i], "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
        char *t = (char *)malloc((size_t)n + 1);
        if (fread(t, 1, (size_t)n, f) != (size_t)n) n = 0;
        t[n] = 0; fclose(f);
        for (char *p = t; (p = strstr(p, "-----BEGIN CERTIFICATE-----")); ) {
            p += 27;
            char *e = strstr(p, "-----END CERTIFICATE-----");
            if (!e) break;
            unsigned char *der = (unsigned char *)malloc((size_t)(e - p));
            int k = b64_decode(p, (int)(e - p), der);
            if (k > 0) { ccert *c = cert_in(s, der, k); if (c) c->refs = 1; }
            free(der); p = e;
        }
        free(t);
        break;
    }
}
static void store_load(cstore *s)
{
    char d[800]; store_dir(s->name, d, sizeof d);
    DIR *dir = opendir(d);
    if (dir) {
        struct dirent *e;
        while ((e = readdir(dir))) {
            if (!strstr(e->d_name, ".crt")) continue;
            char path[1200]; snprintf(path, sizeof path, "%s/%s", d, e->d_name);
            FILE *f = fopen(path, "rb");
            if (!f) continue;
            char mg[4]; int n = 0;
            if (fread(mg, 1, 4, f) == 4 && !memcmp(mg, "LBC1", 4) && fread(&n, 4, 1, f) == 1 && n > 0 && n < 1 << 20) {
                unsigned char *der = (unsigned char *)malloc((size_t)n);
                if (fread(der, 1, (size_t)n, f) == (size_t)n) {
                    ccert *c = cert_in(s, der, n);
                    vb_i32 id, pn;
                    while (c && fread(&id, 4, 1, f) == 1 && fread(&pn, 4, 1, f) == 1 && pn >= 0 && pn < 1 << 20) {
                        unsigned char *b = (unsigned char *)malloc((size_t)pn + 1);
                        if (fread(b, 1, (size_t)pn, f) == (size_t)pn) prop_set(c, id, b, pn);
                        free(b);
                    }
                }
                free(der);
            }
            fclose(f);
        }
        closedir(dir);
    }
    if (!strcasecmp(s->name, "ROOT")) { s->sysroots = 1; store_load_sys_roots(s); }
}
static void store_remove_at(cstore *s, int i)
{
    ccert *c = s->c[i];
    memmove(s->c + i, s->c + i + 1, sizeof(ccert *) * (size_t)(s->n - i - 1));
    s->n--;
    store_forget_cert(s, c);
    c->store = 0;
    cert_release(c);
}
static vb_i64 c_CertOpenStore(args *x)
{
    emu_lasterr = 0;
    vb_i64 prov = a_int(x, 0);
    vb_i32 fl = (vb_i32)a_int(x, 3);
    char name[64] = "";
    int kind = 0;
    const char *ps = prov > 0xFFFF ? (const char *)ptr_arg(prov, 1) : 0;
    if (prov == 2 || (ps && !strcasecmp(ps, "Memory"))) kind = 1;
    else if (prov == 9 || prov == 10 || prov == 13 || prov == 14 || (ps && (!strcasecmp(ps, "System") || !strcasecmp(ps, "System Registry")))) {
        kind = 2;
        if (prov == 9 || prov == 13) { const char *a = (const char *)ptr_arg(a_int(x, 4), 1); if (a) snprintf(name, sizeof name, "%s", a); }
        else { const vb_wchar *w = a_wstr(x, 4, 1); if (w) cr_wide_to_ansi(w, name, sizeof name); }
        if (!name[0]) return CR_FAIL(87);
    } else if (prov == 11 || (ps && !strcasecmp(ps, "Collection"))) kind = 3;
    else return CR_FAIL(CRYPT_E_NOT_FOUND);
    if (kind == 2) {
        static const char *known[] = { "MY", "ROOT", "CA", "TRUST", "TrustedPeople", "AddressBook", "Disallowed", "AuthRoot", "TrustedPublisher", "REQUEST", "SmartCardRoot", "UserDS", 0 };
        int k = 0;
        for (int i = 0; known[i]; i++) if (!strcasecmp(known[i], name)) k = 1;
        char d[800]; snprintf(d, sizeof d, "%s/stores/%s", cr_dir(), name);
        for (char *p = d + strlen(cr_dir()) + 8; *p; p++) *p = (char)toupper((unsigned char)*p);
        struct stat st;
        if (!k && (fl & 0x4000) && stat(d, &st) != 0) return CR_FAIL(2);
    }
    cstore *s; vb_i32 h = store_new(kind, &s);
    if (!s) return CR_FAIL(8);
    snprintf(s->name, sizeof s->name, "%s", name);
    s->ro = (fl & 0x8000) != 0;
    if (kind == 2) store_load(s);
    return h;
}
static vb_i64 c_CertOpenSystemStore(args *x, int wide)
{
    emu_lasterr = 0;
    char name[64] = "";
    if (wide) { const vb_wchar *w = a_wstr(x, 1, 1); if (w) cr_wide_to_ansi(w, name, sizeof name); }
    else { const char *a = a_str(x, 1); if (a) snprintf(name, sizeof name, "%s", a); }
    if (!name[0]) return CR_FAIL(87);
    cstore *s; vb_i32 h = store_new(2, &s);
    if (!s) return CR_FAIL(8);
    snprintf(s->name, sizeof s->name, "%s", name);
    store_load(s);
    return h;
}
static vb_i64 c_CertOpenSystemStoreA(args *x) { return c_CertOpenSystemStore(x, 0); }
static vb_i64 c_CertOpenSystemStoreW(args *x) { return c_CertOpenSystemStore(x, 1); }
static vb_i64 c_CertCloseStore(args *x)
{
    emu_lasterr = 0;
    cstore *s = store_of((vb_i32)a_int(x, 0));
    if (!s) return a_int(x, 0) ? CR_FAIL(87) : 1;
    if (--s->refs > 0) return 1;
    for (int i = 0; i < s->n; i++) { s->c[i]->store = s->c[i]->refs > 1 ? s->c[i]->store : 0; cert_release(s->c[i]); }
    s->n = 0; s->used = 0;
    return 1;
}
static vb_i64 c_CertDuplicateStore(args *x) { cstore *s = store_of((vb_i32)a_int(x, 0)); if (!s) return 0; s->refs++; return a_int(x, 0); }
static int cert_same(ccert *a, ccert *b) { return a->nder == b->nder && !memcmp(a->der, b->der, (size_t)a->nder); }
/* the add disposition: 1 NEW, 2 USE_EXISTING, 3 REPLACE_EXISTING, 4 ALWAYS, 5 REPLACE_EXISTING_INHERIT_PROPERTIES, 6 NEWER */
static vb_i64 add_to_store(cstore *s, const unsigned char *der, int n, ccert *from, vb_i32 disp, vb_i32 *pp)
{
    int ex = -1;
    ccert tmp; memset(&tmp, 0, sizeof tmp); tmp.der = (unsigned char *)der; tmp.nder = n;
    for (int i = 0; i < s->n; i++) if (cert_same(s->c[i], &tmp)) { ex = i; break; }
    if (pp) *pp = 0;
    if (ex >= 0) {
        if (disp == 1 || disp == 6) return CR_FAIL(CRYPT_E_EXISTS);
        if (disp == 2) {
            ccert *c = s->c[ex];
            if (from) props_copy(c, from);
            store_save_cert(s, c);
            if (pp) { c->refs++; *pp = c->addr; }
            return 1;
        }
        if (disp == 3 || disp == 5) {
            ccert *old = s->c[ex]; old->refs++;
            for (int i = s->n - 1; i >= 0; i--) if (cert_same(s->c[i], &tmp)) store_remove_at(s, i);
            ccert *c = cert_in(s, der, n);
            if (!c) { cert_release(old); return CR_FAIL(CRYPT_E_ASN1_CORRUPT); }
            if (disp == 5) props_copy(c, old);
            if (from) props_copy(c, from);
            cert_release(old);
            store_save_cert(s, c);
            if (pp) { c->refs++; *pp = c->addr; }
            return 1;
        }
    }
    ccert *c = cert_in(s, der, n);
    if (!c) return CR_FAIL(CRYPT_E_ASN1_EOD);
    if (from) props_copy(c, from);
    store_save_cert(s, c);
    if (pp) { c->refs++; *pp = c->addr; }
    return 1;
}
static vb_i64 c_CertAddCertificateContextToStore(args *x)
{
    emu_lasterr = 0;
    cstore *s = store_of((vb_i32)a_int(x, 0));
    ccert *c = cert_of((vb_i32)a_int(x, 1));
    vb_i32 *pp = x->n > 3 && !(x->a[3].kind == VBD_INT && x->a[3].i == 0) ? a_long(x, 3) : 0;
    if (!c) return CR_FAIL(87);
    if (!a_int(x, 0)) { if (pp) { c->refs++; *pp = c->addr; } return 1; }
    if (!s) return CR_FAIL(87);
    if (s->ro) return CR_FAIL(5);
    return add_to_store(s, c->der, c->nder, c, (vb_i32)a_int(x, 2), pp);
}
static vb_i64 c_CertAddEncodedCertificateToStore(args *x)
{
    emu_lasterr = 0;
    cstore *s = store_of((vb_i32)a_int(x, 0));
    vb_i32 n = (vb_i32)a_int(x, 3);
    const unsigned char *der = n > 0 ? (const unsigned char *)a_ptr(x, 2, n) : 0;
    vb_i32 *pp = x->n > 5 && !(x->a[5].kind == VBD_INT && x->a[5].i == 0) ? a_long(x, 5) : 0;
    if (!der) return CR_FAIL(87);
    if (!a_int(x, 0)) {                         /* no store: a context alone */
        ccert *c = cert_new(der, n, 0);
        if (!c) return CR_FAIL(CRYPT_E_ASN1_EOD);
        if (pp) *pp = c->addr; else cert_release(c);
        return 1;
    }
    if (!s) return CR_FAIL(87);
    return add_to_store(s, der, n, 0, (vb_i32)a_int(x, 4), pp);
}
static vb_i64 c_CertCreateCertificateContext(args *x)
{
    emu_lasterr = 0;
    vb_i32 n = (vb_i32)a_int(x, 2);
    const unsigned char *der = n > 0 ? (const unsigned char *)a_ptr(x, 1, n) : 0;
    if (!der) return CR_FAIL(87);
    cstore *s; vb_i32 h = store_new(1, &s);    /* (each context has a store of its own, as Windows') */
    if (!s) return CR_FAIL(8);
    ccert *c = cert_in(s, der, n);
    if (!c) { s->used = 0; return CR_FAIL(CRYPT_E_ASN1_EOD); }
    c->refs++; s->refs = 0;                      /* (the store goes with its last context) */
    (void)h;
    return c->addr;
}
static vb_i64 c_CertFreeCertificateContext(args *x)
{
    emu_lasterr = 0;
    ccert *c = cert_of((vb_i32)a_int(x, 0));
    if (c) cert_release(c);
    return 1;
}
static vb_i64 c_CertDuplicateCertificateContext(args *x)
{
    emu_lasterr = 0;
    ccert *c = cert_of((vb_i32)a_int(x, 0));
    if (!c) return 0;
    c->refs++;
    return c->addr;
}
static vb_i64 c_CertEnumCertificatesInStore(args *x)
{
    emu_lasterr = 0;
    cstore *s = store_of((vb_i32)a_int(x, 0));
    ccert *prev = cert_of((vb_i32)a_int(x, 1));
    if (!s) return CR_FAIL(87);
    int i = 0;
    if (prev) { for (; i < s->n && s->c[i] != prev; i++) ; i++; cert_release(prev); }
    if (i >= s->n || i < 0) return CR_FAIL(CRYPT_E_NOT_FOUND);
    s->c[i]->refs++;
    return s->c[i]->addr;
}
static vb_i64 c_CertDeleteCertificateFromStore(args *x)
{
    emu_lasterr = 0;
    ccert *c = cert_of((vb_i32)a_int(x, 0));
    if (!c) return CR_FAIL(87);
    cstore *s = store_of(c->store);
    if (s) for (int i = 0; i < s->n; i++) if (s->c[i] == c) { if (s->ro) { cert_release(c); return CR_FAIL(5); } store_remove_at(s, i); break; }
    cert_release(c);
    return 1;
}
static vb_i64 c_CertCompareCertificate(args *x)
{
    emu_lasterr = 0;
    vb_i32 a = (vb_i32)a_int(x, 1), b = (vb_i32)a_int(x, 2);
    vb_i32 sa = cr_rd32(a + 4), sb = cr_rd32(b + 4), ia = cr_rd32(a + 24), ib = cr_rd32(b + 24);
    const unsigned char *pa = cr_mem(cr_rd32(a + 8), sa), *pb = cr_mem(cr_rd32(b + 8), sb), *qa = cr_mem(cr_rd32(a + 28), ia), *qb = cr_mem(cr_rd32(b + 28), ib);
    if (!pa || !pb || !qa || !qb) return 0;
    return sa == sb && ia == ib && !memcmp(pa, pb, (size_t)sa) && !memcmp(qa, qb, (size_t)ia);
}

/* ---------------------------------------------------------------- names of certificates */
static vb_i64 c_CertNameToStr(args *x, int wide)
{
    emu_lasterr = 0;
    const vb_i32 *blob = (const vb_i32 *)a_ptr(x, 1, 8);
    vb_i32 type = (vb_i32)a_int(x, 2), cap = (vb_i32)a_int(x, 4);
    if (!blob) return CR_FAIL(87);
    const unsigned char *p = cr_mem(blob[1], blob[0]);
    dspan nm = { p, blob[0] };
    char *s = p ? name_to_str(nm, type) : strdup("");
    vbs w = vb_sfromutf8(s); free(s);
    vb_i32 need = w.len + 1;
    if (cap > 0 && x->n > 3) {
        if (wide) {
            vb_wchar *d = (vb_wchar *)a_ptr(x, 3, cap * 2);
            if (d) { int k = need < cap ? need : cap; memcpy(d, w.p, (size_t)(k - 1) * 2); d[k - 1] = 0; need = k; }
        } else {
            char *d = x->a[3].kind == VBD_STR ? x->ansi[3] : (char *)a_ptr(x, 3, cap);
            if (d) {
                char *an = cr_ansi(w);
                int k = (int)strlen(an) + 1; if (k > cap) k = cap;
                memcpy(d, an, (size_t)k - 1); d[k - 1] = 0; need = k;
                free(an);
            }
        }
    } else if (!wide) { char *an = cr_ansi(w); need = (vb_i32)strlen(an) + 1; free(an); }
    return need;
}
static vb_i64 c_CertNameToStrA(args *x) { return c_CertNameToStr(x, 0); }
static vb_i64 c_CertNameToStrW(args *x) { return c_CertNameToStr(x, 1); }
static vb_i64 c_CertStrToName(args *x, int wide)
{
    emu_lasterr = 0;
    vb_i32 type = (vb_i32)a_int(x, 2);
    vb_i32 *pl = a_long(x, 5);
    char *u8 = 0;
    if (wide) {
        const vb_wchar *w = a_wstr(x, 1, 1);
        if (!w) return CR_FAIL(87);
        vbs t; t.p = (vb_wchar *)w; t.len = wlen(w);
        u8 = cr_u8(t);
    } else {
        const char *a = a_str(x, 1);
        if (!a) return CR_FAIL(87);
        vbs t = vb_sfromansi(a, (vb_i32)strlen(a));
        u8 = cr_u8(t);
    }
    if (!pl) { free(u8); return CR_FAIL(87); }
    dbuf d = { 0, 0, 0 }; int err;
    int ok = str_to_name(u8, type, &d, &err);
    free(u8);
    vb_i32 *pe = x->n > 6 && !(x->a[6].kind == VBD_INT && x->a[6].i == 0) ? a_long(x, 6) : 0;
    if (!ok) {
        if (pe) *pe = err >= 0 ? (wide ? (vb_i32)a_int(x, 1) + err * 2 : (x->a[1].kind == VBD_STR ? 1 : (vb_i32)a_int(x, 1) + err)) : 0;
        free(d.b);
        return CR_FAIL((type & 0xFF) == 1 ? 0x80070057 : CRYPT_E_INVALID_X500_STRING);
    }
    if (pe) *pe = 0;
    vb_i64 r = cr_out(x, 4, 5, d.b, d.n);
    free(d.b);
    return r;
}
static vb_i64 c_CertStrToNameA(args *x) { return c_CertStrToName(x, 0); }
static vb_i64 c_CertStrToNameW(args *x) { return c_CertStrToName(x, 1); }
/* the attribute oid of a Name (the last one when oid is null) */
static char *name_attr(dspan name, const char *oid)
{
    nattr a[64]; int n = name_attrs(name, a, 64);
    for (int i = n - 1; i >= 0; i--) if (!oid || !strcmp(a[i].oid, oid)) return rdn_text(a[i].tag, a[i].val.p, a[i].val.n);
    return 0;
}
static dspan cert_ext(ccert *c, const char *oid)
{
    dspan seq = der_content(c->exts), ex, none = { 0, 0 };
    while (c->exts.n && der_next(&seq, &ex, 0)) {
        dspan in = der_content(ex), oe, v; int t;
        der_next(&in, &oe, 0);
        char s[64]; dspan oc = der_content(oe); oid_dec(oc.p, oc.n, s, sizeof s);
        if (strcmp(s, oid)) continue;
        der_next(&in, &v, &t);
        if (t == 0x01) der_next(&in, &v, &t);
        return der_content(v);
    }
    return none;
}
static char *san_first(ccert *c, int choice)      /* the first entry of the subject's alternative names: [choice-1] */
{
    dspan v = cert_ext(c, "2.5.29.17");
    if (!v.n) return 0;
    dspan seq = der_content(v), e; int t;
    while (der_next(&seq, &e, &t)) if ((t & 0x1F) == choice - 1) { dspan cnt = der_content(e); char *s = (char *)malloc((size_t)cnt.n + 1); memcpy(s, cnt.p, (size_t)cnt.n); s[cnt.n] = 0; return s; }
    return 0;
}
static char *cert_name_string(ccert *c, vb_i32 type, vb_i32 fl, vb_i32 para)
{
    dspan nm = (fl & 1) ? c->issuer : c->subject;
    char *s = 0;
    switch (type) {
    case 1: s = (fl & 1) ? 0 : san_first(c, 2); if (!s) s = name_attr(nm, "1.2.840.113549.1.9.1"); break;   /* EMAIL */
    case 2: { vb_i32 t = para ? cr_rd32(para) : 1; s = name_to_str(nm, t); break; }                     /* RDN */
    case 3: { const char *oid = para ? (const char *)cr_mem(para, 1) : 0; s = name_attr(nm, oid); break; }   /* ATTR */
    case 5: if (!(fl & 1)) { cprop *p = prop_get(c, 11); if (p && p->n >= 2) { vbs w; w.p = (vb_wchar *)p->b; w.len = wlen((vb_wchar *)p->b); s = cr_u8(w); break; } }
            /* fall through */
    case 4:                                                                                             /* SIMPLE_DISPLAY */
        if (!(s = name_attr(nm, "2.5.4.3")) && !(s = name_attr(nm, "2.5.4.11")) && !(s = name_attr(nm, "2.5.4.10")) && !(fl & 1)) s = san_first(c, 2);
        if (!s) s = name_attr(nm, "1.2.840.113549.1.9.1");
        break;
    case 6: s = (fl & 1) ? 0 : san_first(c, 3); if (!s) s = name_attr(nm, "2.5.4.3"); break;           /* DNS */
    case 7: s = (fl & 1) ? 0 : san_first(c, 7); break;                                                  /* URL */
    case 8: break;                                                                                      /* UPN */
    }
    return s ? s : strdup("");
}
static vb_i64 c_CertGetNameString(args *x, int wide)
{
    emu_lasterr = 0;
    ccert *c = cert_of((vb_i32)a_int(x, 0));
    vb_i32 type = (vb_i32)a_int(x, 1), fl = (vb_i32)a_int(x, 2), cap = (vb_i32)a_int(x, 5);
    vb_i32 para = x->a[3].kind == VBD_PTR ? vb_varptr(x->a[3].p, 4) : (vb_i32)a_int(x, 3);
    if (x->a[3].kind == VBD_STR) para = vb_varptr(x->ansi[3], (vb_i32)strlen(x->ansi[3]) + 1);
    if (!c) return CR_FAIL(87);
    char *s = cert_name_string(c, type, fl, para);
    vbs w = vb_sfromutf8(s); free(s);
    vb_i32 need;
    if (wide) {
        need = w.len + 1;
        vb_wchar *d = cap > 0 ? (vb_wchar *)a_ptr(x, 4, cap * 2) : 0;
        if (d) { int k = need < cap ? need : cap; memcpy(d, w.p, (size_t)(k - 1) * 2); d[k - 1] = 0; need = k; }
    } else {
        char *an = cr_ansi(w);
        need = (vb_i32)strlen(an) + 1;
        char *d = cap > 0 ? (x->a[4].kind == VBD_STR ? x->ansi[4] : (char *)a_ptr(x, 4, cap)) : 0;
        if (d) { int k = need < cap ? need : cap; memcpy(d, an, (size_t)k - 1); d[k - 1] = 0; need = k; }
        free(an);
    }
    return need;
}
static vb_i64 c_CertGetNameStringA(args *x) { return c_CertGetNameString(x, 0); }
static vb_i64 c_CertGetNameStringW(args *x) { return c_CertGetNameString(x, 1); }

/* ---------------------------------------------------------------- properties */
static int key_prov_info_blob(const vb_i32 *kpi, dbuf *out)     /* CRYPT_KEY_PROV_INFO with its strings after it */
{
    const vb_wchar *cn = (const vb_wchar *)cr_mem(kpi[0], 2), *pn = (const vb_wchar *)cr_mem(kpi[1], 2);
    int lc = cn ? wlen(cn) + 1 : 0, lp = pn ? wlen(pn) + 1 : 0;
    vb_i32 h[7]; memcpy(h, kpi, 28);
    h[0] = cn ? 28 : 0; h[1] = pn ? 28 + lc * 2 : 0; h[4] = 0; h[5] = 0;
    db_put(out, h, 28);
    if (cn) db_put(out, cn, lc * 2);
    if (pn) db_put(out, pn, lp * 2);
    return 1;
}
static vb_i64 c_CertSetCertificateContextProperty(args *x)
{
    emu_lasterr = 0;
    ccert *c = cert_of((vb_i32)a_int(x, 0));
    vb_i32 id = (vb_i32)a_int(x, 1);
    if (!c) return CR_FAIL(87);
    int null = x->a[3].kind == VBD_INT && x->a[3].i == 0;
    if (id == 1 || id == 78) {                  /* KEY_PROV_HANDLE / NCRYPT_KEY_HANDLE: the handle itself */
        vb_i32 h = null ? 0 : (vb_i32)(x->a[3].kind == VBD_INT ? x->a[3].i : cr_rd32(vb_varptr(x->a[3].p, 4)));
        if (x->a[3].kind == VBD_PTR) memcpy(&h, x->a[3].p, 4);
        if (!h) prop_set(c, id, 0, 0); else prop_set(c, id, &h, 4);
        return 1;
    }
    if (null) { prop_set(c, id, 0, 0); store_save_cert(store_of(c->store) ? store_of(c->store) : (cstore *)0, c); return 1; }
    const vb_i32 *d = (const vb_i32 *)a_ptr(x, 3, 28);
    if (!d) return CR_FAIL(87);
    if (id == 2) {                              /* KEY_PROV_INFO */
        dbuf b = { 0, 0, 0 }; key_prov_info_blob(d, &b);
        prop_set(c, 2, b.b, b.n); free(b.b);
    } else if (id == 20 || id == 3 || id == 4 || id == 11 || id < 0x10000) {   /* a CRYPT_DATA_BLOB */
        const unsigned char *v = cr_mem(d[1], d[0]);
        if (d[0] && !v) return CR_FAIL(87);
        prop_set(c, id, v ? v : (const unsigned char *)"", d[0]);
    }
    cstore *s = store_of(c->store);
    if (s) store_save_cert(s, c);
    return 1;
}
static vb_i64 c_CertGetCertificateContextProperty(args *x)
{
    emu_lasterr = 0;
    ccert *c = cert_of((vb_i32)a_int(x, 0));
    vb_i32 id = (vb_i32)a_int(x, 1);
    if (!c) return CR_FAIL(87);
    unsigned char h[64];
    cprop *p = prop_get(c, id);
    if (id == 3 || id == 4 || id == 20 || id == 15) {
        if (!p) {
            if (id == 3) sha1_of(c->der, c->nder, h);
            else if (id == 4) md_once(CALG_MD5, c->der, (size_t)c->nder, h);
            else if (id == 15) { dspan tb = c->tbs; sha1_of(tb.p, tb.n, h); }
            else {
                dspan ski = cert_ext(c, "2.5.29.14");
                if (ski.n) { dspan v = der_content(ski); memcpy(h, v.p, v.n > 64 ? 64 : (size_t)v.n); prop_set(c, 20, h, v.n); p = prop_get(c, 20); }
                else sha1_of(c->spki.p, c->spki.n, h);  /* (the SubjectPublicKeyInfo) */
            }
            if (!p) { prop_set(c, id, h, id == 4 ? 16 : 20); p = prop_get(c, id); }
        }
    }
    if (id == 2 && p) {                         /* KEY_PROV_INFO: its strings at addresses of the program's buffer */
        vb_i32 *pl = a_long(x, 3);
        if (!pl) return CR_FAIL(87);
        vb_i32 have = *pl; *pl = p->n;
        if (x->a[2].kind == VBD_INT && x->a[2].i == 0) return 1;
        if (have < p->n) return CR_FAIL(234);
        unsigned char *d = (unsigned char *)a_ptr(x, 2, p->n);
        if (!d) return CR_FAIL(87);
        memcpy(d, p->b, (size_t)p->n);
        vb_i32 base = x->a[2].kind == VBD_PTR ? vb_varptr(d, p->n) : (vb_i32)a_int(x, 2), v;
        memcpy(&v, d, 4); if (v) { v += base; memcpy(d, &v, 4); }
        memcpy(&v, d + 4, 4); if (v) { v += base; memcpy(d + 4, &v, 4); }
        return 1;
    }
    if (!p) return CR_FAIL(CRYPT_E_NOT_FOUND);
    return cr_out(x, 2, 3, p->b, p->n);
}
static vb_i64 c_CertEnumCertificateContextProperties(args *x)
{
    ccert *c = cert_of((vb_i32)a_int(x, 0));
    vb_i32 id = (vb_i32)a_int(x, 1), best = 0;
    if (!c) return 0;
    for (cprop *p = c->props; p; p = p->next) if (p->id > id && (!best || p->id < best)) best = p->id;
    return best;
}

/* ---------------------------------------------------------------- finding */
static int ci_contains(const char *hay, const char *needle)
{
    if (!*needle) return 1;
    for (const char *h = hay; *h; h++) {
        const char *a = h, *b = needle;
        while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) { a++; b++; }
        if (!*b) return 1;
    }
    return 0;
}
static int cert_matches(ccert *c, vb_i32 type, vb_i32 para, args *x)
{
    vb_i32 cmp = type >> 16, info = type & 0xFFFF;
    dspan nm = info == 4 ? c->issuer : c->subject;
    unsigned char h[64];
    switch (cmp) {
    case 0: return 1;                                                   /* ANY */
    case 1: case 4: case 14: {                                          /* SHA1_HASH, MD5_HASH, SIGNATURE_HASH */
        vb_i32 cb = cr_rd32(para), pb = cr_rd32(para + 4);
        const unsigned char *v = cr_mem(pb, cb);
        if (!v) return 0;
        if (cmp == 4) md_once(CALG_MD5, c->der, (size_t)c->nder, h); else if (cmp == 14) sha1_of(c->tbs.p, c->tbs.n, h); else sha1_of(c->der, c->nder, h);
        return cb == (cmp == 4 ? 16 : 20) && !memcmp(v, h, (size_t)cb); }
    case 2: {                                                           /* NAME (blob) */
        vb_i32 cb = cr_rd32(para), pb = cr_rd32(para + 4);
        const unsigned char *v = cr_mem(pb, cb);
        return v && cb == nm.n && !memcmp(v, nm.p, (size_t)cb); }
    case 7: case 8: {                                                   /* NAME_STR_A / _W: a part of any value */
        char *want = 0;
        if (cmp == 7) { const char *a = (const char *)cr_mem(para, 1); if (!a) return 0; vbs t = vb_sfromansi(a, (vb_i32)strlen(a)); want = cr_u8(t); }
        else { const vb_wchar *w = (const vb_wchar *)cr_mem(para, 2); if (!w) return 0; vbs t; t.p = (vb_wchar *)w; t.len = wlen(w); want = cr_u8(t); }
        char *s = name_to_str(nm, 1 | 0x10000000);
        int r = ci_contains(s, want);
        nattr a[64]; int na = name_attrs(nm, a, 64);
        for (int i = 0; !r && i < na; i++) { char *v = rdn_text(a[i].tag, a[i].val.p, a[i].val.n); r = ci_contains(v, want); free(v); }
        free(s); free(want);
        return r; }
    case 3: {                                                           /* ATTR: CERT_RDN { cRDNAttr, rgRDNAttr } */
        vb_i32 cnt = cr_rd32(para), rg = cr_rd32(para + 4);
        nattr a[64]; int na = name_attrs(nm, a, 64);
        for (int k = 0; k < cnt; k++) {
            vb_i32 at = rg + k * 16;
            const char *oid = (const char *)cr_mem(cr_rd32(at), 1);
            vb_i32 vcb = cr_rd32(at + 8), vpb = cr_rd32(at + 12), vt = cr_rd32(at + 4);
            const unsigned char *val = cr_mem(vpb, vcb);
            int found = 0;
            for (int i = 0; i < na && !found; i++) {
                if (oid && *oid && strcmp(oid, a[i].oid)) continue;
                char *v = rdn_text(a[i].tag, a[i].val.p, a[i].val.n);
                if (vt == 12 || vt == 13 || (x && (x->a[4].kind == VBD_PTR))) {   /* a Unicode value */
                    vbs w = vb_sfromutf8(v);
                    found = val && vcb == w.len * 2 && !memcmp(val, w.p, (size_t)vcb);
                    if (!found && val) { vbs t; t.p = (vb_wchar *)val; t.len = vcb / 2; char *u = cr_u8(t); found = !strcasecmp(u, v); free(u); }
                } else found = val && (int)strlen(v) == vcb && !memcmp(val, v, (size_t)vcb);
                free(v);
            }
            if (!found) return 0;
        }
        return 1; }
    case 13: { ccert *o = cert_of(para); return o && cert_same(o, c); }   /* EXISTING */
    case 11: {                                                          /* SUBJECT_CERT: CERT_INFO issuer + serial */
        vb_i32 icb = cr_rd32(para + 24), ipb = cr_rd32(para + 28), scb = cr_rd32(para + 4), spb = cr_rd32(para + 8);
        const unsigned char *iv = cr_mem(ipb, icb), *sv = cr_mem(spb, scb);
        dspan sr = der_content(c->serial); unsigned char rs[256]; int sn = sr.n > 256 ? 256 : sr.n; rev(rs, sr.p, sn);
        return iv && sv && icb == c->issuer.n && !memcmp(iv, c->issuer.p, (size_t)icb) && scb == sn && !memcmp(sv, rs, (size_t)sn); }
    case 15: {                                                          /* KEY_IDENTIFIER */
        vb_i32 cb = cr_rd32(para), pb = cr_rd32(para + 4);
        const unsigned char *v = cr_mem(pb, cb);
        sha1_of(c->spki.p, c->spki.n, h);
        dspan ski = cert_ext(c, "2.5.29.14");
        if (ski.n) { dspan sv2 = der_content(ski); return v && cb == sv2.n && !memcmp(v, sv2.p, (size_t)cb); }
        return v && cb == 20 && !memcmp(v, h, 20); }
    case 5: return prop_get(c, cr_rd32(para)) != 0 || (para && prop_get(c, para));   /* PROPERTY */
    case 21: return prop_get(c, 2) || prop_get(c, 1) || prop_get(c, 78);            /* HAS_PRIVATE_KEY */
    }
    return 0;
}
static vb_i64 c_CertFindCertificateInStore(args *x)
{
    emu_lasterr = 0;
    cstore *s = store_of((vb_i32)a_int(x, 0));
    vb_i32 type = (vb_i32)a_int(x, 3);
    ccert *prev = cert_of((vb_i32)a_int(x, 5));
    if (!s) return CR_FAIL(87);
    vb_i32 para;
    if (x->a[4].kind == VBD_INT) para = (vb_i32)x->a[4].i;
    else if (x->a[4].kind == VBD_STR) para = vb_varptr(x->ansi[4], (vb_i32)strlen(x->ansi[4]) + 1);
    else para = vb_varptr(x->a[4].p, 128);
    int i = 0;
    if (prev) { for (; i < s->n && s->c[i] != prev; i++) ; i++; cert_release(prev); }
    for (; i < s->n; i++) if (cert_matches(s->c[i], type, para, x)) { s->c[i]->refs++; return s->c[i]->addr; }
    return CR_FAIL(CRYPT_E_NOT_FOUND);
}
static vb_i64 c_CertFindExtension(args *x)
{
    emu_lasterr = 0;
    const char *oid = a_str(x, 0);
    vb_i32 n = (vb_i32)a_int(x, 1), rg = (vb_i32)a_int(x, 2);
    if (!oid) return 0;
    for (int i = 0; i < n; i++) {
        const char *o = (const char *)cr_mem(cr_rd32(rg + i * 16), 1);
        if (o && !strcmp(o, oid)) return rg + i * 16;
    }
    return 0;
}
static vb_i64 c_CertGetPublicKeyLength(args *x)
{
    emu_lasterr = 0;
    vb_i32 pi = (vb_i32)a_int(x, 1);
    const char *oid = (const char *)cr_mem(cr_rd32(pi), 1);
    vb_i32 cb = cr_rd32(pi + 12), pb = cr_rd32(pi + 16);
    const unsigned char *k = cr_mem(pb, cb);
    if (!oid || !k) return 0;
    if (!strcmp(oid, "1.2.840.113549.1.1.1")) {
        dspan all = { k, cb }, seq, n; int t;
        if (!der_next(&all, &seq, &t)) return 0;
        dspan in = der_content(seq);
        if (!der_next(&in, &n, &t)) return 0;
        dspan v = der_content(n);
        int len = v.n; const unsigned char *p = v.p;
        while (len > 0 && !*p) { p++; len--; }
        int bits = len * 8;
        if (len) { unsigned char b = p[0]; while (!(b & 0x80)) { bits--; b <<= 1; } }
        return bits;
    }
    if (!strcmp(oid, "1.2.840.10045.2.1")) return cb == 65 ? 256 : cb == 97 ? 384 : cb == 133 ? 521 : (cb - 1) * 4;
    return 0;
}

/* ---------------------------------------------------------------- public keys */
static int rsa_pub_from_der(const unsigned char *p, int n, rsakey *k)   /* RSAPublicKey */
{
    dspan all = { p, n }, seq, ne, ee;
    if (!der_next(&all, &seq, 0)) return 0;
    dspan in = der_content(seq);
    if (!der_next(&in, &ne, 0) || !der_next(&in, &ee, 0)) return 0;
    dspan nv = der_content(ne), ev = der_content(ee);
    while (nv.n > 0 && !nv.p[0]) { nv.p++; nv.n--; }
    memset(k, 0, sizeof *k);
    k->bytes = nv.n;
    k->n = (unsigned char *)malloc((size_t)nv.n); memcpy(k->n, nv.p, (size_t)nv.n);
    for (int i = 0; i < ev.n; i++) k->e = (k->e << 8) | ev.p[i];
    return 1;
}
static vb_i64 c_CryptImportPublicKeyInfo(args *x)
{
    emu_lasterr = 0;
    cprov *p = prov_of(a_int(x, 0));
    vb_i32 pi = x->a[2].kind == VBD_PTR ? vb_varptr(x->a[2].p, 20) : (vb_i32)a_int(x, 2);
    vb_i32 *ph = a_long(x, 3);
    if (!p || !ph) return CR_FAIL(87);
    const char *oid = (const char *)cr_mem(cr_rd32(pi), 1);
    vb_i32 cb = cr_rd32(pi + 12), pb = cr_rd32(pi + 16);
    const unsigned char *kb = cr_mem(pb, cb);
    if (!oid || !kb) return CR_FAIL(87);
    if (strcmp(oid, "1.2.840.113549.1.1.1") && strcmp(oid, "1.2.840.113549.1.1.5")) return CR_FAIL(NTE_BAD_ALGID);
    rsakey r;
    if (!rsa_pub_from_der(kb, cb, &r)) return CR_FAIL(CRYPT_E_ASN1_EOD);
    vb_i32 hk; ckey *k; hk = key_new(&k);
    if (!k) return CR_FAIL(8);
    k->p = p; k->alg = CALG_RSA_KEYX; k->bits = r.bytes * 8; k->rsa = r; k->pubonly = 1; k->spec = 1;
    *ph = hk;
    return 1;
}
/* the signature of a certificate (or another signed thing) with OpenSSL: the TBS, its algorithm, the key */
static int sig_verify(dspan tbs, const char *sigoid, dspan sigbits, const unsigned char *spki, int nspki)
{
    if (!cr_load()) return 0;
    const char *md = 0;
    if (strstr(sigoid, "113549.1.1.5") || !strcmp(sigoid, "1.3.14.3.2.29") || !strcmp(sigoid, "1.2.840.10045.4.1")) md = "SHA1";
    else if (strstr(sigoid, "113549.1.1.11") || !strcmp(sigoid, "1.2.840.10045.4.3.2")) md = "SHA256";
    else if (strstr(sigoid, "113549.1.1.12") || !strcmp(sigoid, "1.2.840.10045.4.3.3")) md = "SHA384";
    else if (strstr(sigoid, "113549.1.1.13") || !strcmp(sigoid, "1.2.840.10045.4.3.4")) md = "SHA512";
    else if (strstr(sigoid, "113549.1.1.4")) md = "MD5";
    else if (strstr(sigoid, "113549.1.1.2")) md = "MD2";
    if (!md || !strcmp(md, "MD2")) return 0;
    const unsigned char *q = spki;
    void *pk = cr_d2i_PUBKEY(0, &q, nspki);
    if (!pk) return 0;
    void *ctx = cr_EVP_MD_CTX_new(), *mdp = cr_EVP_MD_fetch(0, md, 0);
    int ok = mdp && cr_EVP_DigestVerifyInit(ctx, 0, mdp, 0, pk) == 1 &&
             cr_EVP_DigestVerify(ctx, sigbits.p + 1, (size_t)sigbits.n - 1, tbs.p, (size_t)tbs.n) == 1;
    cr_EVP_MD_CTX_free(ctx); cr_EVP_PKEY_free(pk);
    return ok;
}
static vb_i64 c_CryptVerifyCertificateSignature(args *x)
{
    emu_lasterr = 0;
    vb_i32 n = (vb_i32)a_int(x, 3), pi = x->a[4].kind == VBD_PTR ? vb_varptr(x->a[4].p, 20) : (vb_i32)a_int(x, 4);
    const unsigned char *d = n > 0 ? (const unsigned char *)a_ptr(x, 2, n) : 0;
    if (!d) return CR_FAIL(87);
    dspan all = { d, n }, e, tbs, alg, sig;
    if (!der_next(&all, &e, 0)) return CR_FAIL(CRYPT_E_ASN1_EOD);
    dspan in = der_content(e);
    if (!der_next(&in, &tbs, 0) || !der_next(&in, &alg, 0) || !der_next(&in, &sig, 0)) return CR_FAIL(CRYPT_E_ASN1_EOD);
    char oid[64]; dspan ao = der_content(alg), oe; der_next(&ao, &oe, 0); dspan oc = der_content(oe); oid_dec(oc.p, oc.n, oid, sizeof oid);
    /* the SubjectPublicKeyInfo of the CERT_PUBLIC_KEY_INFO */
    const char *ko = (const char *)cr_mem(cr_rd32(pi), 1);
    vb_i32 pcb = cr_rd32(pi + 4), ppb = cr_rd32(pi + 8), kcb = cr_rd32(pi + 12), kpb = cr_rd32(pi + 16), ku = cr_rd32(pi + 20);
    const unsigned char *pp = cr_mem(ppb, pcb), *kp = cr_mem(kpb, kcb);
    if (!ko || !kp) return CR_FAIL(87);
    dbuf a2 = { 0, 0, 0 }, sp = { 0, 0, 0 }, bits = { 0, 0, 0 };
    db_oid(&a2, ko); if (pp && pcb) db_put(&a2, pp, pcb);
    db_wrap(&sp, 0x30, &a2);
    db_byte(&bits, ku); db_put(&bits, kp, kcb);
    db_tlv(&sp, 0x03, bits.b, bits.n); free(bits.b);
    dbuf spki = { 0, 0, 0 }; db_wrap(&spki, 0x30, &sp);
    int ok = sig_verify(tbs, oid, der_content(sig), spki.b, spki.n);
    free(spki.b);
    return ok ? 1 : CR_FAIL(0xC000A000);
}

/* ---------------------------------------------------------------- the private key of a certificate */
static vb_i64 c_CryptAcquireCertificatePrivateKey(args *x)
{
    emu_lasterr = 0;
    ccert *c = cert_of((vb_i32)a_int(x, 0));
    vb_i32 *ph = a_long(x, 3), *spec = a_long(x, 4), *fr = a_long(x, 5);
    if (!c || !ph) return CR_FAIL(87);
    cprop *h = prop_get(c, 1), *kp = prop_get(c, 2);
    if (h && h->n == 4) {
        memcpy(ph, h->b, 4);
        if (spec) { const vb_i32 *k = kp ? (const vb_i32 *)kp->b : 0; *spec = k ? k[6] : 1; }
        if (fr) *fr = 0;
        return 1;
    }
    if (!kp) return CR_FAIL(CRYPT_E_NO_KEY_PROPERTY);
    const vb_i32 *k = (const vb_i32 *)kp->b;
    vb_dllarg d[5]; memset(d, 0, sizeof d);
    vb_i32 hp = 0;
    d[0].kind = VBD_PTR; d[0].p = &hp;
    d[1].kind = VBD_PTR; d[1].p = k[0] ? kp->b + k[0] : 0; if (!k[0]) { d[1].kind = VBD_INT; d[1].i = 0; }
    d[2].kind = VBD_PTR; d[2].p = k[1] ? kp->b + k[1] : 0; if (!k[1]) { d[2].kind = VBD_INT; d[2].i = 0; }
    d[3].kind = VBD_INT; d[3].i = k[2]; d[4].kind = VBD_INT; d[4].i = k[3] & ~8;
    args y = { d, 5, 0 };
    if (!cr_acquire(&y, 1)) return 0;
    *ph = hp;
    if (spec) *spec = k[6];
    if (fr) *fr = 1;
    return 1;
}

/* ---------------------------------------------------------------- self-signed certificates */
static void db_rsa_spki(dbuf *out, const rsakey *r)
{
    dbuf in = { 0, 0, 0 }, key = { 0, 0, 0 }, bits = { 0, 0, 0 }, alg = { 0, 0, 0 };
    db_int(&in, r->n, r->bytes);
    unsigned char eb[4] = { (unsigned char)(r->e >> 24), (unsigned char)(r->e >> 16), (unsigned char)(r->e >> 8), (unsigned char)r->e };
    db_int(&in, eb, 4);
    db_wrap(&key, 0x30, &in);
    db_byte(&bits, 0); db_put(&bits, key.b, key.n); free(key.b);
    db_oid(&alg, "1.2.840.113549.1.1.1"); db_tlv(&alg, 0x05, "", 0);
    dbuf sp = { 0, 0, 0 };
    db_wrap(&sp, 0x30, &alg);
    db_tlv(&sp, 0x03, bits.b, bits.n); free(bits.b);
    db_wrap(out, 0x30, &sp);
}
static int rsa_sign_hash(const rsakey *r, vb_i32 alg, const unsigned char *h, int nh, unsigned char *sig)
{
    int np; const unsigned char *pre = digest_info(alg, &np);
    unsigned char em[2048];
    return pkcs1_sig_em(em, r->bytes, pre, np, h, nh) && rsa_op(r, em, sig, 1);
}
static vb_i64 c_CertCreateSelfSignCertificate(args *x)
{
    emu_lasterr = 0;
    vb_i64 hpv = a_int(x, 0);
    const vb_i32 *blob = (const vb_i32 *)a_ptr(x, 1, 8);
    vb_i32 fl = (vb_i32)a_int(x, 2);
    int nokpi = x->a[3].kind == VBD_INT && x->a[3].i == 0;
    const vb_i32 *kpi = nokpi ? 0 : (const vb_i32 *)a_ptr(x, 3, 28);
    if (!blob) return CR_FAIL(87);
    const unsigned char *name = cr_mem(blob[1], blob[0]);
    if (!name) return CR_FAIL(87);
    cprov *p = hpv ? prov_of(hpv) : 0;
    vb_i32 spec = kpi ? kpi[6] : 2, own = 0;
    if (!p) {                                   /* the container of pKeyProvInfo, or a new one */
        vb_dllarg d[5]; memset(d, 0, sizeof d); vb_i32 hp = 0; char gu[64];
        d[0].kind = VBD_PTR; d[0].p = &hp;
        if (kpi && kpi[0]) { d[1].kind = VBD_PTR; d[1].p = (void *)cr_mem(kpi[0], 2); }
        else { unsigned char r[16]; cr_random(r, 16); snprintf(gu, sizeof gu, "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x", r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12], r[13], r[14], r[15]);
               vbs w = vb_sfromutf8(gu); static vb_wchar gw[64]; memcpy(gw, w.p, (size_t)(w.len + 1) * 2); d[1].kind = VBD_PTR; d[1].p = gw; }
        if (kpi && kpi[1]) { d[2].kind = VBD_PTR; d[2].p = (void *)cr_mem(kpi[1], 2); } else { d[2].kind = VBD_INT; d[2].i = 0; }
        d[3].kind = VBD_INT; d[3].i = kpi ? kpi[2] : 1; d[4].kind = VBD_INT; d[4].i = kpi ? kpi[3] : 0;
        args y = { d, 5, 0 };
        if (!cr_acquire(&y, 1)) { d[4].i |= 8; if (!cr_acquire(&y, 1)) return 0; }
        p = prov_of(hp); own = hp;
    }
    rsakey *r = spec == 2 ? &p->sig : &p->kx;
    if (!r->n) { if (!rsa_generate(r, 2048)) return CR_FAIL(NTE_FAIL); if (spec == 2) p->sig_exp = 1; else p->kx_exp = 1; cont_save(p); }
    /* TBSCertificate: v3, a serial of 16 bytes, sha1RSA, the name as issuer and subject, a year */
    dbuf tbs = { 0, 0, 0 }, v = { 0, 0, 0 }, t;
    db_small(&v, 2); db_tlv(&tbs, 0xA0, v.b, v.n); free(v.b);
    unsigned char ser[16]; cr_random(ser, 16); ser[0] &= 0x7F; if (!ser[0]) ser[0] = 0x11;
    db_tlv(&tbs, 0x02, ser, 16);
    dbuf alg = { 0, 0, 0 }; db_oid(&alg, "1.2.840.113549.1.1.5"); db_tlv(&alg, 0x05, "", 0);
    dbuf algseq = { 0, 0, 0 }; db_wrap(&algseq, 0x30, &alg);
    db_put(&tbs, algseq.b, algseq.n);
    db_put(&tbs, name, blob[0]);
    vb_i64 nb = ft_now(), na;
    const unsigned char *st = x->n > 5 && !(x->a[5].kind == VBD_INT && x->a[5].i == 0) ? (const unsigned char *)a_ptr(x, 5, 16) : 0;
    const unsigned char *en = x->n > 6 && !(x->a[6].kind == VBD_INT && x->a[6].i == 0) ? (const unsigned char *)a_ptr(x, 6, 16) : 0;
    if (st) {                                   /* SYSTEMTIME */
        vb_u16 s[8]; memcpy(s, st, 16);
        nb = (cr_days(s[0], s[1], s[3]) + 134774) * 864000000000LL + ((vb_i64)s[4] * 3600 + s[5] * 60 + s[6]) * 10000000LL;
    }
    {
        time_t tt = (time_t)(nb / 10000000LL - 134774LL * 86400); struct tm g; gmtime_r(&tt, &g);
        na = (cr_days(g.tm_year + 1901, g.tm_mon + 1, g.tm_mday) + 134774) * 864000000000LL + ((vb_i64)g.tm_hour * 3600 + g.tm_min * 60 + g.tm_sec) * 10000000LL;
    }
    if (en) { vb_u16 s[8]; memcpy(s, en, 16); na = (cr_days(s[0], s[1], s[3]) + 134774) * 864000000000LL + ((vb_i64)s[4] * 3600 + s[5] * 60 + s[6]) * 10000000LL; }
    dbuf val = { 0, 0, 0 }; db_time(&val, nb); db_time(&val, na);
    db_wrap(&tbs, 0x30, &val);
    db_put(&tbs, name, blob[0]);
    dbuf spki = { 0, 0, 0 }; db_rsa_spki(&spki, r);
    db_put(&tbs, spki.b, spki.n); free(spki.b);
    dbuf tbsseq = { 0, 0, 0 }; db_wrap(&tbsseq, 0x30, &tbs);
    unsigned char h[20], sig[2048];
    sha1_of(tbsseq.b, tbsseq.n, h);
    if (!rsa_sign_hash(r, CALG_SHA1, h, 20, sig)) { free(tbsseq.b); free(algseq.b); return CR_FAIL(NTE_FAIL); }
    dbuf cert = { 0, 0, 0 }, bits = { 0, 0, 0 };
    db_put(&cert, tbsseq.b, tbsseq.n); db_put(&cert, algseq.b, algseq.n);
    db_byte(&bits, 0); db_put(&bits, sig, r->bytes);
    db_tlv(&cert, 0x03, bits.b, bits.n); free(bits.b);
    t.b = 0; t.n = t.cap = 0; db_wrap(&t, 0x30, &cert);
    free(tbsseq.b); free(algseq.b);
    cstore *s; store_new(1, &s);
    ccert *c = s ? cert_in(s, t.b, t.n) : 0;
    free(t.b);
    if (!c) return CR_FAIL(NTE_FAIL);
    c->refs++; s->refs = 0;
    if (!(fl & 2)) {                            /* CERT_CREATE_SELFSIGN_NO_KEY_INFO */
        vb_i32 k7[7] = { 0, 0, p->type, 0, 0, 0, spec };
        vbs cw = vb_sfromutf8(p->cont), pw = vb_sfromutf8(p->name);
        dbuf b = { 0, 0, 0 };
        k7[0] = p->cont[0] ? 28 : 0; k7[1] = 28 + (p->cont[0] ? (cw.len + 1) * 2 : 0);
        if (kpi) k7[3] = kpi[3];
        db_put(&b, k7, 28);
        if (p->cont[0]) db_put(&b, cw.p, (cw.len + 1) * 2);
        db_put(&b, pw.p, (pw.len + 1) * 2);
        prop_set(c, 2, b.b, b.n); free(b.b);
    }
    if (own) { vb_dllarg d[1]; d[0].kind = VBD_INT; d[0].i = own; args y = { d, 1, 0 }; a_CryptReleaseContext(&y); }
    emu_lasterr = 0;
    return c->addr;
}

/* ---------------------------------------------------------------- PFX (PKCS #12) */
static void der_rsa_private(const rsakey *r, dbuf *out)   /* RSAPrivateKey (PKCS #1) */
{
    dbuf in = { 0, 0, 0 };
    db_small(&in, 0);
    db_int(&in, r->n, r->bytes);
    unsigned char eb[4] = { (unsigned char)(r->e >> 24), (unsigned char)(r->e >> 16), (unsigned char)(r->e >> 8), (unsigned char)r->e };
    db_int(&in, eb, 4);
    db_int(&in, r->d, r->bytes);
    int h = r->bytes / 2;
    db_int(&in, r->p, h); db_int(&in, r->q, h); db_int(&in, r->dp, h); db_int(&in, r->dq, h); db_int(&in, r->qi, h);
    db_wrap(out, 0x30, &in);
}
static int rsa_private_from_der(const unsigned char *p, int n, rsakey *k)
{
    dspan all = { p, n }, seq, e[9];
    if (!der_next(&all, &seq, 0)) return 0;
    dspan in = der_content(seq);
    for (int i = 0; i < 9; i++) if (!der_next(&in, &e[i], 0)) return 0;
    dspan nv = der_content(e[1]);
    while (nv.n > 0 && !nv.p[0]) { nv.p++; nv.n--; }
    memset(k, 0, sizeof *k);
    k->bytes = nv.n;
    int h = nv.n / 2;
    unsigned char **f[] = { &k->n, &k->d, &k->p, &k->q, &k->dp, &k->dq, &k->qi };
    int idx[] = { 1, 3, 4, 5, 6, 7, 8 };
    for (int i = 0; i < 7; i++) {
        int sz = i < 2 ? k->bytes : h;
        dspan v = der_content(e[idx[i]]);
        while (v.n > sz && !v.p[0]) { v.p++; v.n--; }
        if (v.n > sz) { rsa_free(k); return 0; }
        *f[i] = (unsigned char *)calloc(1, (size_t)sz);
        memcpy(*f[i] + sz - v.n, v.p, (size_t)v.n);
    }
    dspan ev = der_content(e[2]);
    for (int i = 0; i < ev.n; i++) k->e = (k->e << 8) | ev.p[i];
    return 1;
}
static char *pfx_pass(vb_i32 addr, int *null)
{
    const vb_wchar *w = addr ? (const vb_wchar *)cr_mem(addr, 2) : 0;
    *null = !w;
    if (!w) return strdup("");
    vbs t; t.p = (vb_wchar *)w; t.len = wlen(w);
    return cr_u8(t);
}
static unsigned char *pfx_last; static int pfx_nlast;
static vb_i64 c_PFXExportCertStoreEx(args *x)
{
    emu_lasterr = 0;
    cstore *s = store_of((vb_i32)a_int(x, 0));
    vb_i32 *blob = (vb_i32 *)a_ptr(x, 1, 8);
    vb_i32 fl = (vb_i32)a_int(x, 4);
    if (!s || !blob || !cr_load()) return CR_FAIL(87);
    if (blob[1] && pfx_last && blob[0] >= pfx_nlast) {     /* the second call: the bytes of the first */
        unsigned char *d = (unsigned char *)cr_mem(blob[1], pfx_nlast);
        if (!d) return CR_FAIL(87);
        memcpy(d, pfx_last, (size_t)pfx_nlast); blob[0] = pfx_nlast;
        return 1;
    }
    int nul; char *pw = pfx_pass((vb_i32)a_int(x, 2), &nul);
    void *pkey = 0, *cert = 0; char alias[256] = "";
    for (int i = 0; i < s->n && !cert; i++) {
        ccert *c = s->c[i];
        const unsigned char *q = c->der;
        cert = cr_d2i_X509(0, &q, c->nder);
        cprop *fn = prop_get(c, 11);
        if (fn) { vbs w; w.p = (vb_wchar *)fn->b; w.len = wlen((vb_wchar *)fn->b); char *u = cr_u8(w); snprintf(alias, sizeof alias, "%s", u); free(u); }
        if (fl & 4) {                           /* EXPORT_PRIVATE_KEYS */
            vb_i32 hp = 0, spec = 0, fr = 0;
            vb_dllarg d[6]; memset(d, 0, sizeof d);
            d[0].kind = VBD_INT; d[0].i = c->addr; d[1].kind = VBD_INT; d[2].kind = VBD_INT;
            d[3].kind = VBD_PTR; d[3].p = &hp; d[4].kind = VBD_PTR; d[4].p = &spec; d[5].kind = VBD_PTR; d[5].p = &fr;
            args y = { d, 6, 0 };
            if (c_CryptAcquireCertificatePrivateKey(&y)) {
                cprov *p = prov_of(hp);
                rsakey *r = p ? (spec == 2 ? &p->sig : &p->kx) : 0;
                if (r && r->d) {
                    dbuf pk = { 0, 0, 0 }; der_rsa_private(r, &pk);
                    const unsigned char *q2 = pk.b;
                    pkey = cr_d2i_AutoPrivateKey(0, &q2, pk.n);
                    free(pk.b);
                }
                if (fr && p) { vb_dllarg z[1]; z[0].kind = VBD_INT; z[0].i = hp; args yy = { z, 1, 0 }; a_CryptReleaseContext(&yy); }
            }
        }
    }
    void *p12 = cert ? cr_PKCS12_create(nul ? 0 : pw, alias[0] ? alias : 0, pkey, cert, 0, 146, 146, 2000, 2000, 0) : 0;   /* 3DES */
    free(pw);
    if (pkey) cr_EVP_PKEY_free(pkey);
    if (cert) cr_X509_free(cert);
    if (!p12) return CR_FAIL(NTE_FAIL);
    unsigned char *der = 0;
    int n = cr_i2d_PKCS12(p12, &der);
    cr_PKCS12_free(p12);
    if (n <= 0) return CR_FAIL(NTE_FAIL);
    free(pfx_last); pfx_last = (unsigned char *)malloc((size_t)n); memcpy(pfx_last, der, (size_t)n); pfx_nlast = n;
    cr_CRYPTO_free(der, "", 0);
    if (!blob[1]) { blob[0] = n; return 1; }
    if (blob[0] < n) { blob[0] = n; return CR_FAIL(234); }
    unsigned char *d = (unsigned char *)cr_mem(blob[1], n);
    if (!d) return CR_FAIL(87);
    memcpy(d, pfx_last, (size_t)n); blob[0] = n;
    return 1;
}
static void *pfx_open(args *x, int i)
{
    const vb_i32 *blob = (const vb_i32 *)a_ptr(x, i, 8);
    if (!blob || !cr_load()) return 0;
    const unsigned char *d = cr_mem(blob[1], blob[0]);
    if (!d) return 0;
    return cr_d2i_PKCS12(0, &d, blob[0]);
}
static vb_i64 c_PFXIsPFXBlob(args *x)
{
    emu_lasterr = 0;
    void *p = pfx_open(x, 0);
    if (!p) return 0;
    cr_PKCS12_free(p);
    return 1;
}
static vb_i64 c_PFXVerifyPassword(args *x)
{
    emu_lasterr = 0;
    void *p = pfx_open(x, 0);
    if (!p) return 0;
    int nul; char *pw = pfx_pass((vb_i32)a_int(x, 1), &nul);
    int ok = cr_PKCS12_verify_mac(p, nul ? 0 : pw, nul ? 0 : (int)strlen(pw)) == 1;
    if (!ok && !nul && !*pw) ok = cr_PKCS12_verify_mac(p, 0, 0) == 1;
    free(pw); cr_PKCS12_free(p);
    return ok;
}
static vb_i64 c_PFXImportCertStore(args *x)
{
    emu_lasterr = 0;
    void *p = pfx_open(x, 0);
    vb_i32 fl = (vb_i32)a_int(x, 2);
    if (!p) return CR_FAIL(CRYPT_E_ASN1_EOD);
    int nul; char *pw = pfx_pass((vb_i32)a_int(x, 1), &nul);
    void *pkey = 0, *cert = 0, *ca = 0;
    int ok = cr_PKCS12_parse(p, nul ? 0 : pw, &pkey, &cert, &ca) == 1;
    if (!ok && !nul && !*pw) ok = cr_PKCS12_parse(p, 0, &pkey, &cert, &ca) == 1;
    free(pw); cr_PKCS12_free(p);
    if (!ok) return CR_FAIL(86);                /* ERROR_INVALID_PASSWORD */
    cstore *s; vb_i32 hs = store_new(1, &s);
    if (!s) return CR_FAIL(8);
    unsigned char *der = 0; int n;
    if (cert && (n = cr_i2d_X509(cert, &der)) > 0) {
        ccert *c = cert_in(s, der, n);
        cr_CRYPTO_free(der, "", 0); der = 0;
        int al = 0; unsigned char *alias = c ? cr_X509_alias_get0(cert, &al) : 0;
        if (alias && al > 0) {
            char a2[512]; snprintf(a2, sizeof a2, "%.*s", al, (const char *)alias);
            vbs w = vb_sfromutf8(a2); prop_set(c, 11, w.p, (w.len + 1) * 2);
        }
        if (c && pkey && cr_EVP_PKEY_get_id(pkey) == 6) {   /* EVP_PKEY_RSA: the key in a new container */
            unsigned char *kd = 0; int kn = cr_i2d_PrivateKey(pkey, &kd);
            rsakey r;
            if (kn > 0 && rsa_private_from_der(kd, kn, &r)) {
                unsigned char g[16]; char gu[80]; cr_random(g, 16);
                snprintf(gu, sizeof gu, "{%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X}", g[0], g[1], g[2], g[3], g[4], g[5], g[6], g[7], g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
                int i = 0;
                for (; i < CR_MAX && cr_provs[i] && cr_provs[i]->used; i++) ;
                if (i < CR_MAX) {
                    if (!cr_provs[i]) cr_provs[i] = (cprov *)malloc(sizeof(cprov));
                    cprov *pv = cr_provs[i]; memset(pv, 0, sizeof *pv);
                    pv->used = 1; pv->cls = 0; pv->type = 1; pv->refs = 1;
                    snprintf(pv->name, sizeof pv->name, "Microsoft Base Cryptographic Provider v1.0");
                    snprintf(pv->cont, sizeof pv->cont, "%s", gu);
                    pv->kx = r; pv->kx_exp = fl & 1;
                    vb_i32 hp = HPROV_BASE + i * 8;
                    if (!(fl & 0x8000)) { cont_save(pv); }
                    else prop_set(c, 1, &hp, 4);   /* PKCS12_NO_PERSIST_KEY: the handle */
                    vb_i32 k7[7] = { 28, 0, 1, 0, 0, 0, 1 };
                    vbs cw = vb_sfromutf8(gu), pw2 = vb_sfromutf8(pv->name);
                    k7[1] = 28 + (cw.len + 1) * 2;
                    dbuf b = { 0, 0, 0 };
                    db_put(&b, k7, 28); db_put(&b, cw.p, (cw.len + 1) * 2); db_put(&b, pw2.p, (pw2.len + 1) * 2);
                    prop_set(c, 2, b.b, b.n); free(b.b);
                    if (!(fl & 0x8000)) { rsakey keep; rsa_copy(&keep, &r); pv->kx = keep; rsa_free(&r); pv->used = 0; rsa_free(&pv->kx); }
                } else rsa_free(&r);
            }
            if (kd) cr_CRYPTO_free(kd, "", 0);
        }
    }
    for (int i = 0; ca && i < cr_OPENSSL_sk_num(ca); i++) {
        void *cc = cr_OPENSSL_sk_value(ca, i);
        if ((n = cr_i2d_X509(cc, &der)) > 0) { cert_in(s, der, n); cr_CRYPTO_free(der, "", 0); der = 0; }
        cr_X509_free(cc);
    }
    if (ca) cr_OPENSSL_sk_free(ca);
    if (cert) cr_X509_free(cert);
    if (pkey) cr_EVP_PKEY_free(pkey);
    return hs;
}

/* ---------------------------------------------------------------- CryptQueryObject */
static int b64_decode(const char *s, int n, unsigned char *out)
{
    int v = 0, bits = 0, k = 0;
    for (int i = 0; i < n; i++) {
        int c = (unsigned char)s[i], d;
        if (c >= 'A' && c <= 'Z') d = c - 'A'; else if (c >= 'a' && c <= 'z') d = c - 'a' + 26;
        else if (c >= '0' && c <= '9') d = c - '0' + 52; else if (c == '+') d = 62; else if (c == '/') d = 63;
        else if (c == '=') break; else continue;
        v = (v << 6) | d; bits += 6;
        if (bits >= 8) { bits -= 8; out[k++] = (unsigned char)(v >> bits); }
    }
    return k;
}
static vb_i64 c_CryptQueryObject(args *x)
{
    emu_lasterr = 0;
    vb_i32 ot = (vb_i32)a_int(x, 0);
    vb_i32 *penc = a_long(x, 5), *pct = a_long(x, 6), *pft = a_long(x, 7), *pst = a_long(x, 8), *pmsg = a_long(x, 9), *pctx = a_long(x, 10);
    unsigned char *data = 0; int n = 0, own = 0;
    if (ot == 2) {
        const vb_i32 *b = (const vb_i32 *)a_ptr(x, 1, 8);
        if (!b) return CR_FAIL(87);
        data = (unsigned char *)cr_mem(b[1], b[0]); n = b[0];
    } else if (ot == 1) {
        const vb_wchar *w = (const vb_wchar *)(x->a[1].kind == VBD_INT ? cr_mem((vb_i32)x->a[1].i, 2) : a_ptr(x, 1, 2));
        if (!w) return CR_FAIL(87);
        vbs t; t.p = (vb_wchar *)w; t.len = wlen(w);
        char *an = cr_ansi(t), path[1500];
        lpath(an, path, sizeof path); free(an);
        FILE *f = fopen(path, "rb");
        if (!f) return CR_FAIL(2);
        fseek(f, 0, SEEK_END); n = (int)ftell(f); fseek(f, 0, SEEK_SET);
        data = (unsigned char *)malloc((size_t)n + 1); own = 1;
        if (fread(data, 1, (size_t)n, f) != (size_t)n) n = 0;
        fclose(f);
    } else return CR_FAIL(87);
    if (!data || n <= 0) { if (own) free(data); return CR_FAIL(CRYPT_E_NO_MATCH); }
    int fmt = 1;
    unsigned char *der = data; int nd = n;
    const char *pem = (const char *)memchr(data, '-', (size_t)(n > 64 ? 64 : n));
    if (pem && n > 27 && strstr((const char *)data, "-----BEGIN")) {
        char *t = (char *)malloc((size_t)n + 1); memcpy(t, data, (size_t)n); t[n] = 0;
        char *b = strstr(t, "-----BEGIN"), *e;
        b = b ? strchr(b + 10, '\n') : 0;
        e = b ? strstr(b, "-----END") : 0;
        if (b && e) { der = (unsigned char *)malloc((size_t)(e - b)); nd = b64_decode(b, (int)(e - b), der); fmt = 2; }
        free(t);
    }
    int ct = 0;
    ccert *c = 0; void *p12 = 0;
    if (nd > 4 && der[0] == 0x30) {
        c = cert_new(der, nd, 0);
        if (c) ct = 1;                          /* CERT_QUERY_CONTENT_CERT */
        else if (cr_load()) { const unsigned char *q = der; p12 = cr_d2i_PKCS12(0, &q, nd); if (p12) { ct = 12; cr_PKCS12_free(p12); } }
    }
    if (!ct) { if (fmt == 2) free(der); if (own) free(data); return CR_FAIL(CRYPT_E_NO_MATCH); }
    if (penc) *penc = 0x10001 & (ct == 1 ? 1 : 0x10001);
    if (pct) *pct = ct;
    if (pft) *pft = fmt;
    if (pmsg) *pmsg = 0;
    if (ct == 1) {
        if (pst) { cstore *s; vb_i32 hs = store_new(1, &s); if (s) cert_in(s, der, nd); *pst = hs; }
        if (pctx) *pctx = c->addr; else cert_release(c);
    } else { if (pst) *pst = 0; if (pctx) *pctx = 0; }
    if (penc) *penc = ct == 1 ? 1 : 0;
    if (fmt == 2) free(der);
    if (own) free(data);
    return 1;
}
static vb_i64 c_CryptMsgClose(args *x) { (void)x; return 1; }

/* ---------------------------------------------------------------- chains */
typedef struct { int used; vb_i32 addr; unsigned char *blk; ccert *els[16]; int n; } cchain;
static cchain cr_chains[64];
static int cert_signed_by(ccert *c, ccert *issuer)
{
    if (c->issuer.n != issuer->subject.n || memcmp(c->issuer.p, issuer->subject.p, (size_t)c->issuer.n)) return 0;
    return sig_verify(c->tbs, c->sigoid, der_content(c->sig), issuer->spki.p, issuer->spki.n);
}
/* the issuer: one of the trusted roots first, as the chain engine of Windows prefers - a server that sends its root
   cross-signed by an older one (cert-test.sandbox.google.com: GTS Root R1 by GlobalSign Root CA, which Ubuntu no longer
   has) ends at the root of the system, not "The certificate chain is not complete" (wqweto's test/Secure, 2026-12-13) */
static ccert *find_issuer(ccert *c, cstore **st, int nst, int *trusted)
{
    for (int pass = 0; pass < 2; pass++)        /* (pass 0: ROOT; pass 1: the others) */
        for (int k = 0; k < nst; k++) {
            cstore *s = st[k];
            int root = s && !strcasecmp(s->name, "ROOT");
            if (!s || root == pass) continue;
            for (int i = 0; i < s->n; i++)
                if (s->c[i] != c && cert_signed_by(c, s->c[i])) { if (trusted) *trusted = root; return s->c[i]; }
        }
    return 0;
}
static vb_i64 c_CertGetCertificateChain(args *x)
{
    emu_lasterr = 0;
    ccert *c = cert_of((vb_i32)a_int(x, 1));
    vb_i32 *pp = a_long(x, 7);
    if (!c || !pp) return CR_FAIL(87);
    int ci = 0;
    for (; ci < 64 && cr_chains[ci].used; ci++) ;
    if (ci == 64) return CR_FAIL(8);
    cchain *ch = &cr_chains[ci];
    memset(ch, 0, sizeof *ch);
    /* the stores to look in: the additional one, CA, ROOT, and the certificate's own (its hCertStore: Windows looks
       there too - cTlsSocket puts the server's certificates in a memory store and passes no additional store) */
    cstore *st[4] = { store_of((vb_i32)a_int(x, 3)), 0, 0, store_of(c->store) };
    if (st[3] == st[0]) st[3] = 0;
    vb_i32 hca = 0, hroot = 0;
    { cstore *s; hca = store_new(2, &s); if (s) { snprintf(s->name, sizeof s->name, "CA"); store_load(s); st[1] = s; } }
    { cstore *s; hroot = store_new(2, &s); if (s) { snprintf(s->name, sizeof s->name, "ROOT"); store_load(s); st[2] = s; } }
    vb_i32 err = 0, info = 0, einfo[16] = { 0 }, eerr[16] = { 0 };
    int trusted = 0;
    ccert *cur = c;
    c->refs++; ch->els[ch->n++] = c;
    vb_i64 now = ft_now();
    for (;;) {
        if (now < cur->nb || now > cur->na) eerr[ch->n - 1] |= 1;
        int self = cur->issuer.n == cur->subject.n && !memcmp(cur->issuer.p, cur->subject.p, (size_t)cur->issuer.n);
        if (self) {
            einfo[ch->n - 1] |= 0x4 | 0x8 | 0x100;
            if (!sig_verify(cur->tbs, cur->sigoid, der_content(cur->sig), cur->spki.p, cur->spki.n)) eerr[ch->n - 1] |= 8;
            int inroot = 0;
            for (int i = 0; st[2] && i < st[2]->n; i++) if (cert_same(st[2]->c[i], cur)) inroot = 1;
            if (!inroot && !trusted) eerr[ch->n - 1] |= 0x20;
            break;
        }
        int tr = 0;
        ccert *is = ch->n < 16 ? find_issuer(cur, st, 4, &tr) : 0;
        if (!is) { eerr[ch->n - 1] |= 0x10000; err |= 0x10000; break; }
        einfo[ch->n - 1] |= 0x4 | 0x100;
        is->refs++; ch->els[ch->n++] = is; cur = is;
        if (tr) trusted = 1;
    }
    for (int i = 0; i < ch->n; i++) err |= eerr[i];
    info = 0x100;
    /* CERT_CHAIN_CONTEXT (32) -> one CERT_SIMPLE_CHAIN (28) -> CERT_CHAIN_ELEMENT (32) * n */
    lay l; memset(&l, 0, sizeof l);
    int cc = lay_put(&l, 0, 40, 4), sp = lay_put(&l, 0, 4, 4), sc = lay_put(&l, 0, 28, 4), ep = lay_put(&l, 0, 4 * ch->n, 4);
    int el = lay_put(&l, 0, 32 * ch->n, 4);
    lay_long(&l, cc, 40); lay_long(&l, cc + 4, err); lay_long(&l, cc + 8, info); lay_long(&l, cc + 12, 1); lay_ptr(&l, cc + 16, sp);
    lay_ptr(&l, sp, sc);
    lay_long(&l, sc, 28); lay_long(&l, sc + 4, err); lay_long(&l, sc + 8, info); lay_long(&l, sc + 12, ch->n); lay_ptr(&l, sc + 16, ep);
    for (int i = 0; i < ch->n; i++) {
        lay_ptr(&l, ep + i * 4, el + i * 32);
        lay_long(&l, el + i * 32, 32); lay_long(&l, el + i * 32 + 4, ch->els[i]->addr);
        lay_long(&l, el + i * 32 + 8, eerr[i]); lay_long(&l, el + i * 32 + 12, einfo[i] | (i == 0 ? 0 : 0));
    }
    ch->addr = lay_done(&l, &ch->blk);
    ch->used = 1;
    vb_dllarg z[2]; z[0].kind = VBD_INT; z[1].kind = VBD_INT; z[1].i = 0;
    args y = { z, 2, 0 };
    z[0].i = hca; c_CertCloseStore(&y); z[0].i = hroot; c_CertCloseStore(&y);
    *pp = ch->addr;
    return 1;
}
static vb_i64 c_CertFreeCertificateChain(args *x)
{
    vb_i32 a = (vb_i32)a_int(x, 0);
    for (int i = 0; i < 64; i++) if (cr_chains[i].used && cr_chains[i].addr == a) {
        for (int k = 0; k < cr_chains[i].n; k++) cert_release(cr_chains[i].els[k]);
        cr_chains[i].used = 0;
    }
    return 0;
}
static cchain *chain_of(vb_i32 a) { for (int i = 0; i < 64; i++) if (cr_chains[i].used && cr_chains[i].addr == a) return &cr_chains[i]; return 0; }
static vb_i64 c_CertVerifyCertificateChainPolicy(args *x)
{
    emu_lasterr = 0;
    vb_i32 pol = (vb_i32)a_int(x, 0);
    cchain *ch = chain_of((vb_i32)a_int(x, 1));
    vb_i32 *st = (vb_i32 *)a_ptr(x, 3, 20);
    const vb_i32 *pp = x->a[2].kind == VBD_INT && x->a[2].i == 0 ? 0 : (const vb_i32 *)a_ptr(x, 2, 12);
    if (!ch || !st) return CR_FAIL(87);
    vb_i32 err = cr_rd32(ch->addr + 4), e = 0;
    st[2] = 0; st[3] = 0;
    if (err & 0x10000) e = 0x800B010A;              /* CERT_E_CHAINING */
    else if (err & 8) e = 0x80096004;               /* TRUST_E_CERT_SIGNATURE */
    else if (err & 0x20) e = 0x800B0109;            /* CERT_E_UNTRUSTEDROOT */
    else if (err & 1) e = 0x800B0101;               /* CERT_E_EXPIRED */
    if (pp && pp[1] & 0x10) { if (e == 0x800B0109) e = 0; }   /* CERT_CHAIN_POLICY_ALLOW_UNKNOWN_CA_FLAG */
    if (pp && pp[1] & 0x7) { if (e == 0x800B0101) e = 0; }    /* IGNORE_*_NOT_TIME_VALID */
    if (!e && pol == 4 && pp && pp[2]) {            /* SSL: the server name of SSL_EXTRA_CERT_CHAIN_POLICY_PARA */
        vb_i32 ex = pp[2];
        vb_i32 auth = cr_rd32(ex + 4), checks = cr_rd32(ex + 8);
        const vb_wchar *sn = (const vb_wchar *)cr_mem(cr_rd32(ex + 12), 2);
        if (auth == 2 && sn && !(checks & 0x1000)) {
            vbs t; t.p = (vb_wchar *)sn; t.len = wlen(sn); char *host = cr_u8(t);
            ccert *leaf = ch->els[0]; int ok = 0;
            dspan v = cert_ext(leaf, "2.5.29.17");
            if (v.n) { dspan seq = der_content(v), en; int tg;
                while (der_next(&seq, &en, &tg)) if ((tg & 0x1F) == 2) { dspan cn = der_content(en); char d[256]; snprintf(d, sizeof d, "%.*s", cn.n, (const char *)cn.p);
                    if (!strcasecmp(d, host) || (d[0] == '*' && d[1] == '.' && strchr(host, '.') && !strcasecmp(d + 1, strchr(host, '.')))) ok = 1; } }
            else { char *cn = name_attr(leaf->subject, "2.5.4.3"); if (cn && !strcasecmp(cn, host)) ok = 1; free(cn); }
            if (!ok) e = 0x800B010F;                /* CERT_E_CN_NO_MATCH */
            free(host);
        }
    }
    st[1] = e;
    if (e && err) { st[2] = 0; st[3] = ch->n - 1; if (e == 0x800B010F || e == 0x800B0101) st[3] = 0; }
    if (e == 0x800B0109) st[3] = 0;
    return 1;
}
static vb_i64 c_CertCreateCertificateChainEngine(args *x) { vb_i32 *p = a_long(x, 1); if (!p) return CR_FAIL(87); *p = 0x00C90001; emu_lasterr = 0; return 1; }
static vb_i64 c_CertFreeCertificateChainEngine(args *x) { (void)x; return 0; }

/* ---------------------------------------------------------------- CryptDecodeObjectEx / CryptEncodeObjectEx */
/* the struct type: a number, or an OID string of the extensions */
static int struct_type(args *x, int i)
{
    vb_i64 v = x->a[i].kind == VBD_STR ? -1 : a_int(x, i);
    const char *s = x->a[i].kind == VBD_STR ? x->ansi[i] : v > 0xFFFF ? (const char *)ptr_arg(v, 1) : 0;
    if (!s) return (int)v;
    if (!strcmp(s, "2.5.29.17") || !strcmp(s, "2.5.29.18") || !strcmp(s, "2.5.29.7") || !strcmp(s, "2.5.29.8")) return 12;
    if (!strcmp(s, "2.5.29.19")) return 15;
    if (!strcmp(s, "2.5.29.15")) return 14;
    if (!strcmp(s, "2.5.29.37")) return 36;
    if (!strcmp(s, "2.5.29.14")) return 25;
    if (!strcmp(s, "1.2.840.113549.1.1.1")) return 19;
    return -2;
}
static int a4(int n) { return (n + 3) & ~3; }
static void lay_bebytes_le(lay *l, int at, const unsigned char *p, int n)   /* an INTEGER content, little-endian, no 0 in front */
{
    while (n > 1 && !p[0]) { p++; n--; }
    unsigned char t[1100]; rev(t, p, n);
    lay_blob(l, at, t, n);
}
/* the structure of the program for an encoding: a lay at offset 0; 0 = not a type of this runtime */
static int decode_struct(int type, dspan e, lay *l, int *werr)
{
    int t, h, len;
    if (!der_get(e.p, e.n, &t, &h, &len)) { *werr = CRYPT_E_ASN1_EOD; return 0; }
    dspan c = der_content(e), it = c, f;
    switch (type) {
    case 19: {                                  /* RSA_CSP_PUBLICKEYBLOB */
        rsakey r; if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        if (!rsa_pub_from_der(e.p, e.n, &r)) { *werr = CRYPT_E_ASN1_EOD; return 0; }
        unsigned char b[1200]; int n = rsa_to_blob(&r, CALG_RSA_KEYX, 0, b); rsa_free(&r);
        lay_put(l, b, n, 1); return 1; }
    case 43: {                                  /* PKCS_RSA_PRIVATE_KEY -> PRIVATEKEYBLOB */
        rsakey r; if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        if (!rsa_private_from_der(e.p, e.n, &r)) { *werr = CRYPT_E_ASN1_EOD; return 0; }
        unsigned char b[2600]; int n = rsa_to_blob(&r, CALG_RSA_KEYX, 1, b); rsa_free(&r);
        lay_put(l, b, n, 1); return 1; }
    case 44: {                                  /* PKCS_PRIVATE_KEY_INFO */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        lay_put(l, 0, 28, 4);
        dspan ve, ae, ke; int kt, vt, at;
        if (!der_next(&it, &ve, &vt) || !der_next(&it, &ae, &at) || !der_next(&it, &ke, &kt)) { *werr = CRYPT_E_ASN1_EOD; return 0; }
        if (vt != 0x02 || at != 0x30 || kt != 0x04) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }   /* (not an ECPrivateKey) */
        dspan vv = der_content(ve); lay_long(l, 0, vv.n ? vv.p[vv.n - 1] : 0);
        lay_algid(l, 4, ae);
        dspan kv = der_content(ke); lay_blob(l, 16, kv.p, kv.n);
        return 1; }
    case 45: {                                  /* PKCS_ENCRYPTED_PRIVATE_KEY_INFO */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        lay_put(l, 0, 20, 4);
        dspan ae, de; int at2, dt2;
        if (!der_next(&it, &ae, &at2) || !der_next(&it, &de, &dt2)) { *werr = CRYPT_E_ASN1_EOD; return 0; }
        if (at2 != 0x30 || dt2 != 0x04) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        lay_algid(l, 0, ae);
        dspan dv = der_content(de); lay_blob(l, 12, dv.p, dv.n);
        return 1; }
    case 47: {                                  /* X509_ECC_SIGNATURE: r, s little-endian */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        lay_put(l, 0, 16, 4);
        dspan re, se;
        if (!der_next(&it, &re, 0) || !der_next(&it, &se, 0)) { *werr = CRYPT_E_ASN1_EOD; return 0; }
        dspan rv = der_content(re), sv = der_content(se);
        lay_bebytes_le(l, 0, rv.p, rv.n); lay_bebytes_le(l, 8, sv.p, sv.n);
        return 1; }
    case 82: {                                  /* X509_ECC_PRIVATE_KEY (SEC 1) */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        lay_put(l, 0, 28, 4);
        dspan ve, pe; int ft, vt2, pt2;
        if (!der_next(&it, &ve, &vt2) || !der_next(&it, &pe, &pt2)) { *werr = CRYPT_E_ASN1_EOD; return 0; }
        if (vt2 != 0x02 || pt2 != 0x04) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        dspan vv = der_content(ve), pv = der_content(pe);
        lay_long(l, 0, vv.n ? vv.p[vv.n - 1] : 0);
        lay_blob(l, 4, pv.p, pv.n);
        while (der_next(&it, &f, &ft)) {
            dspan in = der_content(f), y;
            if (ft == 0xA0 && der_next(&in, &y, 0)) { int o = lay_oid(l, y); lay_ptr(l, 12, o); }
            if (ft == 0xA1 && der_next(&in, &y, 0)) { dspan b = der_content(y); if (b.n) { lay_blob(l, 16, b.p + 1, b.n - 1); lay_long(l, 24, b.p[0]); } }
        }
        return 1; }
    case 73: {                                  /* X509_OBJECT_IDENTIFIER: LPSTR */
        if (t != 0x06) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        lay_put(l, 0, 8, 4);
        int o = lay_oid(l, e); lay_ptr(l, 0, o);
        return 1; }
    case 8: {                                   /* X509_PUBLIC_KEY_INFO */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        lay_put(l, 0, 24, 4);
        dspan ae, be;
        if (!der_next(&it, &ae, 0) || !der_next(&it, &be, 0)) { *werr = CRYPT_E_ASN1_EOD; return 0; }
        lay_algid(l, 0, ae);
        dspan bv = der_content(be);
        if (bv.n) { lay_blob(l, 12, bv.p + 1, bv.n - 1); lay_long(l, 20, bv.p[0]); }
        return 1; }
    case 7: {                                   /* X509_NAME: CERT_NAME_INFO */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        nattr a[64]; int n = name_attrs(e, a, 64), nr = n ? a[n - 1].rdn + 1 : 0;
        lay_put(l, 0, 8, 4);
        int rdns = lay_put(l, 0, 8 * nr, 4);
        lay_long(l, 0, nr); if (nr) lay_ptr(l, 4, rdns);
        for (int r = 0; r < nr; r++) {
            int cnt = 0; for (int i = 0; i < n; i++) if (a[i].rdn == r) cnt++;
            int ats = lay_put(l, 0, 16 * cnt, 4);
            lay_long(l, rdns + r * 8, cnt); lay_ptr(l, rdns + r * 8 + 4, ats);
            for (int i = 0, k = 0; i < n; i++) if (a[i].rdn == r) {
                int at = ats + 16 * k++;
                int o = lay_str(l, a[i].oid); lay_ptr(l, at, o);
                int vt = rdn_type(a[i].tag); lay_long(l, at + 4, vt);
                if (vt >= 11) {                 /* the Unicode types: UTF-16 */
                    char *u = rdn_text(a[i].tag, a[i].val.p, a[i].val.n); vbs w = vb_sfromutf8(u); free(u);
                    int vo = lay_put(l, w.p, (w.len + 1) * 2, 2); lay_long(l, at + 8, w.len * 2); lay_ptr(l, at + 12, vo);
                } else { int vo = lay_put(l, a[i].val.p, a[i].val.n + 1, 1); l->b[vo + a[i].val.n] = 0; lay_long(l, at + 8, a[i].val.n); lay_ptr(l, at + 12, vo); }
            }
        }
        return 1; }
    case 12: {                                  /* X509_ALTERNATE_NAME: CERT_ALT_NAME_INFO */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        int n = 0; dspan i2 = it; while (der_next(&i2, &f, 0)) n++;
        lay_put(l, 0, 8, 4);
        int arr = lay_put(l, 0, 12 * n, 4);
        lay_long(l, 0, n); if (n) lay_ptr(l, 4, arr);
        for (int i = 0; der_next(&it, &f, &t); i++) {
            int ch = (t & 0x1F) + 1, at = arr + i * 12;
            dspan v = der_content(f);
            lay_long(l, at, ch);
            if (ch == 2 || ch == 3 || ch == 7) {
                char s[1024]; snprintf(s, sizeof s, "%.*s", v.n, (const char *)v.p);
                int o = lay_wstr(l, s); lay_ptr(l, at + 4, o);
            } else if (ch == 9) { int o = lay_oid(l, f); lay_ptr(l, at + 4, o); }
            else lay_blob(l, at + 4, v.p, v.n);
        }
        return 1; }
    case 34: {                                  /* X509_SEQUENCE_OF_ANY */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        int n = 0; dspan i2 = it; while (der_next(&i2, &f, 0)) n++;
        lay_put(l, 0, 8, 4);
        int arr = lay_put(l, 0, 8 * n, 4);
        lay_long(l, 0, n); if (n) lay_ptr(l, 4, arr);
        for (int i = 0; der_next(&it, &f, 0); i++) lay_blob(l, arr + i * 8, f.p, f.n);
        return 1; }
    case 25: {                                  /* X509_OCTET_STRING */
        if (t != 0x04) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        lay_put(l, 0, 8, 4); lay_blob(l, 0, c.p, c.n); return 1; }
    case 27: {                                  /* X509_INTEGER: an int */
        if (t != 0x02 || c.n > 4) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        vb_i32 v = c.n && (c.p[0] & 0x80) ? -1 : 0;
        for (int i = 0; i < c.n; i++) v = (vb_i32)(((vb_u32)v << 8) | c.p[i]);
        lay_put(l, &v, 4, 4); return 1; }
    case 15: {                                  /* X509_BASIC_CONSTRAINTS2 */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        vb_i32 v[3] = { 0, 0, 0 }; int ft;
        while (der_next(&it, &f, &ft)) { dspan b = der_content(f); if (ft == 1) v[0] = b.n && b.p[0]; if (ft == 2) { v[1] = 1; for (int i = 0; i < b.n; i++) v[2] = (v[2] << 8) | b.p[i]; } }
        lay_put(l, v, 12, 4); return 1; }
    case 14: {                                  /* X509_KEY_USAGE: CRYPT_BIT_BLOB */
        if (t != 0x03) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        lay_put(l, 0, 12, 4);
        if (c.n) { lay_blob(l, 0, c.p + 1, c.n - 1); lay_long(l, 8, c.p[0]); }
        return 1; }
    case 36: {                                  /* X509_ENHANCED_KEY_USAGE: CTL_USAGE */
        if (t != 0x30) { *werr = CRYPT_E_ASN1_BADTAG; return 0; }
        int n = 0; dspan i2 = it; while (der_next(&i2, &f, 0)) n++;
        lay_put(l, 0, 8, 4);
        int arr = lay_put(l, 0, 4 * n, 4);
        lay_long(l, 0, n); if (n) lay_ptr(l, 4, arr);
        for (int i = 0; der_next(&it, &f, 0); i++) { int o = lay_oid(l, f); lay_ptr(l, arr + i * 4, o); }
        return 1; }
    }
    *werr = 2;                                  /* (as Windows for a type it does not have) */
    return 0;
}
static vb_i64 c_CryptDecodeObjectEx(args *x)
{
    emu_lasterr = 0;
    int type = struct_type(x, 1);
    vb_i32 n = (vb_i32)a_int(x, 3), fl = (vb_i32)a_int(x, 4);
    const unsigned char *d = n > 0 ? (const unsigned char *)a_ptr(x, 2, n) : 0;
    vb_i32 *pl = x->n > 7 && !(x->a[7].kind == VBD_INT && x->a[7].i == 0) ? a_long(x, 7) : 0;
    if (!d) return CR_FAIL(CRYPT_E_ASN1_EOD);
    dspan e = { d, n };
    lay l; memset(&l, 0, sizeof l);
    int werr = 0;
    if (fl & 1) { nc_lo = d; nc_n = n; nc_fake = x->a[2].kind == VBD_PTR ? vb_varptr((void *)d, n) : (vb_i32)a_int(x, 2); }
    int ok = decode_struct(type, e, &l, &werr);
    nc_lo = 0;
    if (!ok) { free(l.b); return CR_FAIL(werr); }
    int size = a4(l.n);
    if (fl & 0x8000) {                          /* CRYPT_DECODE_ALLOC_FLAG */
        unsigned char *real; vb_i32 h = cr_localalloc(size, &real);
        if (!h) { free(l.b); return CR_FAIL(8); }
        lay_place(&l, real, h);
        free(l.b);
        vb_i32 *pp = a_long(x, 6);
        if (pp) *pp = h;
        if (pl) *pl = size;
        return 1;
    }
    if (!pl) { free(l.b); return CR_FAIL(87); }
    vb_i32 have = *pl;
    *pl = size;
    if (x->a[6].kind == VBD_INT && x->a[6].i == 0) { free(l.b); return 1; }
    if (have < size) { free(l.b); return CR_FAIL(234); }
    unsigned char *out = (unsigned char *)a_ptr(x, 6, size);
    if (!out) { free(l.b); return CR_FAIL(87); }
    vb_i32 base = x->a[6].kind == VBD_PTR ? vb_varptr(out, size) : (vb_i32)a_int(x, 6);
    lay_place(&l, out, base);
    free(l.b);
    return 1;
}
static vb_i64 c_CryptDecodeObject(args *x)    /* (dwFlags, then pvStructInfo, pcbStructInfo: no ALLOC) */
{
    vb_dllarg d[8]; memcpy(d, x->a, sizeof(vb_dllarg) * 7);
    d[4].i &= ~0x8000;
    memcpy(&d[7], &x->a[6], sizeof(vb_dllarg)); memcpy(&d[6], &x->a[5], sizeof(vb_dllarg));
    d[5].kind = VBD_INT; d[5].i = 0;
    char *ans[8] = { 0 }; if (x->ansi) for (int i = 0; i < 7; i++) ans[i] = x->ansi[i];
    ans[7] = ans[6]; ans[6] = ans[5]; ans[5] = 0;
    args y = { d, 8, ans };
    return c_CryptDecodeObjectEx(&y);
}
static void db_lebig(dbuf *d, const unsigned char *le, int n)   /* an INTEGER from little-endian bytes */
{
    unsigned char b[1100]; rev(b, le, n); db_int(d, b, n);
}
static int encode_struct(int type, vb_i32 a, const unsigned char *raw, int nraw, dbuf *out)
{
    switch (type) {
    case 19: {                                  /* RSA_CSP_PUBLICKEYBLOB */
        rsakey r; vb_i32 al; int pv;
        if (!raw || !rsa_from_blob(&r, raw, nraw, &al, &pv)) return 0;
        dbuf in = { 0, 0, 0 };
        db_int(&in, r.n, r.bytes);
        unsigned char eb[4] = { (unsigned char)(r.e >> 24), (unsigned char)(r.e >> 16), (unsigned char)(r.e >> 8), (unsigned char)r.e };
        db_int(&in, eb, 4);
        db_wrap(out, 0x30, &in); rsa_free(&r); return 1; }
    case 43: {                                  /* PKCS_RSA_PRIVATE_KEY from a PRIVATEKEYBLOB */
        rsakey r; vb_i32 al; int pv;
        if (!raw || !rsa_from_blob(&r, raw, nraw, &al, &pv) || !pv) return 0;
        der_rsa_private(&r, out); rsa_free(&r); return 1; }
    case 44: {                                  /* PKCS_PRIVATE_KEY_INFO */
        dbuf in = { 0, 0, 0 }, alg = { 0, 0, 0 };
        db_small(&in, cr_rd32(a));
        const char *oid = (const char *)cr_mem(cr_rd32(a + 4), 1);
        if (!oid) return 0;
        db_oid(&alg, oid);
        vb_i32 pcb = cr_rd32(a + 8); const unsigned char *pp = cr_mem(cr_rd32(a + 12), pcb);
        if (pp && pcb) db_put(&alg, pp, pcb);
        db_wrap(&in, 0x30, &alg);
        vb_i32 kcb = cr_rd32(a + 16); const unsigned char *kp = cr_mem(cr_rd32(a + 20), kcb);
        db_tlv(&in, 0x04, kp ? kp : (const unsigned char *)"", kp ? kcb : 0);
        db_wrap(out, 0x30, &in); return 1; }
    case 47: {                                  /* X509_ECC_SIGNATURE */
        dbuf in = { 0, 0, 0 };
        vb_i32 rcb = cr_rd32(a), scb = cr_rd32(a + 8);
        const unsigned char *rp = cr_mem(cr_rd32(a + 4), rcb), *sp = cr_mem(cr_rd32(a + 12), scb);
        if (!rp || !sp) return 0;
        db_lebig(&in, rp, rcb); db_lebig(&in, sp, scb);
        db_wrap(out, 0x30, &in); return 1; }
    case 82: {                                  /* X509_ECC_PRIVATE_KEY */
        dbuf in = { 0, 0, 0 };
        db_small(&in, cr_rd32(a));
        vb_i32 pcb = cr_rd32(a + 4); const unsigned char *pp = cr_mem(cr_rd32(a + 8), pcb);
        db_tlv(&in, 0x04, pp ? pp : (const unsigned char *)"", pp ? pcb : 0);
        const char *oid = (const char *)cr_mem(cr_rd32(a + 12), 1);
        if (oid && *oid) { dbuf o = { 0, 0, 0 }; db_oid(&o, oid); db_wrap(&in, 0xA0, &o); }
        vb_i32 kcb = cr_rd32(a + 16); const unsigned char *kp = cr_mem(cr_rd32(a + 20), kcb);
        if (kp && kcb) { dbuf b = { 0, 0, 0 }, o = { 0, 0, 0 }; db_byte(&b, cr_rd32(a + 24)); db_put(&b, kp, kcb); db_tlv(&o, 0x03, b.b, b.n); free(b.b); db_wrap(&in, 0xA1, &o); }
        db_wrap(out, 0x30, &in); return 1; }
    case 73: { const char *oid = (const char *)cr_mem(cr_rd32(a), 1); if (!oid) return 0; db_oid(out, oid); return 1; }
    case 25: { vb_i32 cb = cr_rd32(a); const unsigned char *p = cr_mem(cr_rd32(a + 4), cb); db_tlv(out, 0x04, p ? p : (const unsigned char *)"", p ? cb : 0); return 1; }
    case 27: { vb_i32 v = cr_rd32(a); unsigned char b[4] = { (unsigned char)(v >> 24), (unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v };
               int k = 0; while (k < 3 && ((b[k] == 0 && !(b[k + 1] & 0x80)) || (b[k] == 0xFF && (b[k + 1] & 0x80)))) k++;
               db_tlv(out, 0x02, b + k, 4 - k); return 1; }
    }
    return 0;
}
static vb_i64 c_CryptEncodeObjectEx(args *x)
{
    emu_lasterr = 0;
    int type = struct_type(x, 1);
    vb_i32 fl = (vb_i32)a_int(x, 3);
    vb_i32 a;
    const unsigned char *raw = 0; int nraw = 0;
    if (x->a[2].kind == VBD_PTR) {
        a = vb_varptr(x->a[2].p, 256);   /* (the whole Type: its fields are read at their offsets) */
        raw = (const unsigned char *)x->a[2].p; nraw = 4096;
        if (type == 19 || type == 43) { vb_i32 bits; memcpy(&bits, raw + 12, 4); nraw = 20 + bits / 8 + (type == 43 ? bits / 16 * 5 + bits / 8 : 0); }
    } else { a = (vb_i32)a_int(x, 2); if (type == 19 || type == 43) { const unsigned char *h = cr_mem(a, 20); vb_i32 bits = 0; if (h) memcpy(&bits, h + 12, 4); nraw = 20 + bits / 8 + (type == 43 ? bits / 16 * 5 + bits / 8 : 0); raw = cr_mem(a, nraw); } }
    dbuf d = { 0, 0, 0 };
    if (!encode_struct(type, a, raw, nraw, &d)) { free(d.b); return CR_FAIL(type < 0 ? 2 : CRYPT_E_ASN1_EOD); }
    vb_i64 r;
    if (fl & 0x8000) {                          /* CRYPT_ENCODE_ALLOC_FLAG */
        unsigned char *real; vb_i32 h = cr_localalloc(d.n, &real);
        if (h) memcpy(real, d.b, (size_t)d.n);
        vb_i32 *pp = a_long(x, 5), *pl = a_long(x, 6);
        if (pp) *pp = h;
        if (pl) *pl = d.n;
        r = h ? 1 : CR_FAIL(8);
    } else r = cr_out(x, 5, 6, d.b, d.n);
    free(d.b);
    return r;
}
static vb_i64 c_CryptEncodeObject(args *x)
{
    vb_dllarg d[7]; memcpy(d, x->a, sizeof(vb_dllarg) * 5);
    memcpy(&d[5], &x->a[3], sizeof(vb_dllarg)); memcpy(&d[6], &x->a[4], sizeof(vb_dllarg));
    d[3].kind = VBD_INT; d[3].i = 0; d[4].kind = VBD_INT; d[4].i = 0;
    char *ans[7] = { 0 }; if (x->ansi) { ans[0] = x->ansi[0]; ans[1] = x->ansi[1]; ans[2] = x->ansi[2]; ans[5] = x->ansi[3]; }
    args y = { d, 7, ans };
    return c_CryptEncodeObjectEx(&y);
}
static vb_i64 c_CertSelectCertificate(args *x) { (void)x; return CR_FAIL(1223); }   /* (cryptdlg's dialog: cancelled) */

#define CERT_APIS \
    { "crypt32", "CertOpenStore", c_CertOpenStore }, { "crypt32", "CertCloseStore", c_CertCloseStore }, \
    { "crypt32", "CertOpenSystemStoreA", c_CertOpenSystemStoreA }, { "crypt32", "CertOpenSystemStoreW", c_CertOpenSystemStoreW }, \
    { "crypt32", "CertOpenSystemStore", c_CertOpenSystemStoreA }, { "crypt32", "CertDuplicateStore", c_CertDuplicateStore }, \
    { "crypt32", "CertAddCertificateContextToStore", c_CertAddCertificateContextToStore }, \
    { "crypt32", "CertAddEncodedCertificateToStore", c_CertAddEncodedCertificateToStore }, \
    { "crypt32", "CertCreateCertificateContext", c_CertCreateCertificateContext }, \
    { "crypt32", "CertFreeCertificateContext", c_CertFreeCertificateContext }, \
    { "crypt32", "CertDuplicateCertificateContext", c_CertDuplicateCertificateContext }, \
    { "crypt32", "CertEnumCertificatesInStore", c_CertEnumCertificatesInStore }, \
    { "crypt32", "CertFindCertificateInStore", c_CertFindCertificateInStore }, \
    { "crypt32", "CertDeleteCertificateFromStore", c_CertDeleteCertificateFromStore }, \
    { "crypt32", "CertCompareCertificate", c_CertCompareCertificate }, \
    { "crypt32", "CertNameToStrA", c_CertNameToStrA }, { "crypt32", "CertNameToStrW", c_CertNameToStrW }, \
    { "crypt32", "CertNameToStr", c_CertNameToStrA }, \
    { "crypt32", "CertStrToNameA", c_CertStrToNameA }, { "crypt32", "CertStrToNameW", c_CertStrToNameW }, \
    { "crypt32", "CertStrToName", c_CertStrToNameA }, \
    { "crypt32", "CertGetNameStringA", c_CertGetNameStringA }, { "crypt32", "CertGetNameStringW", c_CertGetNameStringW }, \
    { "crypt32", "CertGetNameString", c_CertGetNameStringA }, \
    { "crypt32", "CertSetCertificateContextProperty", c_CertSetCertificateContextProperty }, \
    { "crypt32", "CertGetCertificateContextProperty", c_CertGetCertificateContextProperty }, \
    { "crypt32", "CertEnumCertificateContextProperties", c_CertEnumCertificateContextProperties }, \
    { "crypt32", "CertFindExtension", c_CertFindExtension }, { "crypt32", "CertGetPublicKeyLength", c_CertGetPublicKeyLength }, \
    { "crypt32", "CryptImportPublicKeyInfo", c_CryptImportPublicKeyInfo }, \
    { "crypt32", "CryptVerifyCertificateSignature", c_CryptVerifyCertificateSignature }, \
    { "crypt32", "CryptAcquireCertificatePrivateKey", c_CryptAcquireCertificatePrivateKey }, \
    { "crypt32", "CertCreateSelfSignCertificate", c_CertCreateSelfSignCertificate }, \
    { "crypt32", "PFXExportCertStoreEx", c_PFXExportCertStoreEx }, { "crypt32", "PFXImportCertStore", c_PFXImportCertStore }, \
    { "crypt32", "PFXIsPFXBlob", c_PFXIsPFXBlob }, { "crypt32", "PFXVerifyPassword", c_PFXVerifyPassword }, \
    { "crypt32", "CryptQueryObject", c_CryptQueryObject }, { "crypt32", "CryptMsgClose", c_CryptMsgClose }, \
    { "crypt32", "CertGetCertificateChain", c_CertGetCertificateChain }, \
    { "crypt32", "CertFreeCertificateChain", c_CertFreeCertificateChain }, \
    { "crypt32", "CertVerifyCertificateChainPolicy", c_CertVerifyCertificateChainPolicy }, \
    { "crypt32", "CertCreateCertificateChainEngine", c_CertCreateCertificateChainEngine }, \
    { "crypt32", "CertFreeCertificateChainEngine", c_CertFreeCertificateChainEngine }, \
    { "crypt32", "CryptDecodeObjectEx", c_CryptDecodeObjectEx }, { "crypt32", "CryptDecodeObject", c_CryptDecodeObject }, \
    { "crypt32", "CryptEncodeObjectEx", c_CryptEncodeObjectEx }, { "crypt32", "CryptEncodeObject", c_CryptEncodeObject }, \
    { "cryptdlg", "CertSelectCertificateA", c_CertSelectCertificate }, { "cryptdlg", "CertSelectCertificateW", c_CertSelectCertificate },
