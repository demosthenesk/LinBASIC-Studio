/* crypt64.c - crypt32 / ncrypt for the Declares of VB6 programs on 64-bit Windows (Phase 50).
 *
 * A VB6 program reads and builds the structures of crypt32 in the layout of 32-bit Windows (CERT_CONTEXT of 20 bytes,
 * CERT_INFO of 112, blobs of 8, pointers of 4) with CopyMemory: wqweto's VbAsyncSocket (cTlsSocket, mdTlsThunks) its
 * certificates, keys, chains and their policies. 64-bit Windows has pointers of 8 bytes in them. The procedures here
 * call the real crypt32 and give the program a copy of what it returns in the 32-bit layout (a "shadow": one block
 * of memory at a number of the address map, its data copied into it), and take the structures the program builds in
 * the 32-bit layout to Windows' own; a shadow the program passes back stands for the real structure it copies.
 * The structures that are only lists of fields are described by a schema (sc_*); contexts and chains by hand.
 * winui.c lbw_x64 calls lbw_crypt64 for crypt32 / ncrypt (and kernel32's LocalFree of a shadow); the arguments are
 * already the real addresses (a shadow's number: the address of its block).
 *
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#if defined(_WIN32) && defined(_WIN64)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define CERT_CHAIN_PARA_HAS_EXTRA_FIELDS
#include <windows.h>
#include <wincrypt.h>
#include <ncrypt.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

extern int vb_varptr(const void *p, int size);                 /* (dll.c) */
typedef void *(*lbw_res)(int addr);
static int name_is(const char *a, const char *b) { return !_stricmp(a, b); }
#define Q(i) ((unsigned char *)(ULONG_PTR)q[i])
static int rd32(const unsigned char *p, int off) { int v; memcpy(&v, p + off, 4); return v; }
static void wr32(unsigned char *p, int off, int v) { memcpy(p + off, &v, 4); }
static int c64_trace(void) { static int t = -1; if (t < 0) t = getenv("VBRT_TRACE") != NULL; return t; }

/* crypt32 / ncrypt by LoadLibrary (the programs are not linked with them): CF("crypt32", Name)(...) */
static void *c64_proc(const char *dll, const char *name)
{
    HMODULE m = GetModuleHandleA(dll);
    if (!m) m = LoadLibraryA(dll);
    return m ? (void *)GetProcAddress(m, name) : NULL;
}
#define CF(dll, fn) ((__typeof__(&fn))c64_proc(dll, #fn))

/* ---------------------------------------------------------------- the shadows */
typedef struct { unsigned char *mem; int size, fake, kind, parent; void *real; int naka; struct { int off; void *real; } aka[4]; } shblk;
enum { SH_CERT = 1, SH_CHAIN, SH_DECODED };
static shblk *shs; static int nshs, capshs;
/* a block of n bytes for a shadow (its number: vb_varptr) */
static shblk *sh_new(int n, int kind, void *real)
{
    if (nshs == capshs) {
        int nc = capshs ? capshs * 2 : 32;
        shblk *x = (shblk *)realloc(shs, sizeof *x * (size_t)nc);
        if (!x) return NULL;
        shs = x; capshs = nc;
    }
    unsigned char *m = (unsigned char *)calloc(1, (size_t)(n > 0 ? n : 4) + 8);
    if (!m) return NULL;
    shblk *b = &shs[nshs++];
    memset(b, 0, sizeof *b);
    b->mem = m; b->size = n; b->kind = kind; b->real = real;
    b->fake = vb_varptr(m, n > 0 ? n : 4);
    b->aka[0].off = 0; b->aka[0].real = real; b->naka = 1;
    return b;
}
static void sh_aka(shblk *b, int off, void *real) { if (b && b->naka < 4) { b->aka[b->naka].off = off; b->aka[b->naka].real = real; b->naka++; } }
static shblk *sh_at(const void *p)              /* the shadow p is in */
{
    for (int i = nshs - 1; i >= 0; i--)
        if ((const unsigned char *)p >= shs[i].mem && (const unsigned char *)p < shs[i].mem + (shs[i].size > 0 ? shs[i].size : 4)) return &shs[i];
    return NULL;
}
/* the real structure a pointer stands for: a shadow (its start, or a part of it that stands for one), or itself */
static void *sh_real(const void *p, int kind)
{
    shblk *b = p ? sh_at(p) : NULL;
    if (!b || (kind && b->kind != kind)) return (void *)p;
    int off = (int)((const unsigned char *)p - b->mem);
    for (int k = 0; k < b->naka; k++) if (b->aka[k].off == off) return b->aka[k].real;
    return (void *)p;
}
static void sh_free(shblk *b)
{
    if (!b) return;
    free(b->mem);
    int i = (int)(b - shs);
    shs[i] = shs[--nshs];
}

/* ---------------------------------------------------------------- schemas of plain structures
   D a DWORD (4 / 4); H a handle (4 / 8); S an LPSTR, W an LPWSTR (4 / 8); B a blob: DWORD cb, BYTE *pb (8 / 16);
   T a bit blob: cb, pb, cUnusedBits (12 / 24); F a FILETIME (8 / 8); R(..) a pointer to an array of the structure in
   the brackets, as many as the D just before; P(..) a pointer to one (or NULL). 32-bit: all at 4; 64-bit: natural */
static const char *sc_end(const char *s)        /* the ')' that closes the '(' at s */
{
    int d = 0;
    for (; *s; s++) { if (*s == '(') d++; else if (*s == ')' && --d == 0) return s; }
    return s;
}
static void sc_size(const char *s, const char *e, int *n32, int *n64, int *al64)
{
    int o32 = 0, o64 = 0, al = 4;
    for (; s < e; s++) {
        int a = 4, w32 = 4, w64 = 4;
        switch (*s) {
        case 'D': break;
        case 'H': case 'S': case 'W': a = 8; w64 = 8; break;
        case 'B': a = 8; w32 = 8; w64 = 16; break;
        case 'T': a = 8; w32 = 12; w64 = 24; break;
        case 'U': a = 8; w32 = 8; w64 = 16; break;
        case 'F': w32 = 8; w64 = 8; break;
        case 'R': case 'P': a = 8; w64 = 8; s = sc_end(s + 1); break;
        default: continue;
        }
        if (a > al) al = a;
        o64 = (o64 + a - 1) & ~(a - 1);
        o32 += w32; o64 += w64;
    }
    o64 = (o64 + al - 1) & ~(al - 1);
    *n32 = o32; *n64 = o64; if (al64) *al64 = al;
}
/* 64 -> 32: the structure at src (schema s..e) into d (the block's memory at o, its number fake); *tail: the next free
   byte of the block for what its pointers point to (dry: d NULL - only *tail grows) */
static int sc_take(int *tail, int n) { int at = (*tail + 3) & ~3; *tail = at + n; return at; }
static void sc_out(const char *s, const char *e, const unsigned char *src, unsigned char *d, int o, int fake, int *tail)
{
    int o64 = 0, last = 0;
    for (; s < e; s++) {
        int a = 4;
        switch (*s) {
        case 'H': case 'S': case 'W': case 'B': case 'T': case 'U': case 'R': case 'P': a = 8; break;
        case 'D': case 'F': break;
        default: continue;
        }
        o64 = (o64 + a - 1) & ~(a - 1);
        const unsigned char *f = src + o64;
        switch (*s) {
        case 'D': memcpy(&last, f, 4); if (d) memcpy(d + o, f, 4); o += 4; o64 += 4; break;
        case 'F': if (d) memcpy(d + o, f, 8); o += 8; o64 += 8; break;
        case 'H': { ULONG_PTR h; memcpy(&h, f, 8); if (d) wr32(d, o, (int)h); o += 4; o64 += 8; break; }
        case 'S': case 'W': {
            const char *p; memcpy(&p, f, 8);
            int n = !p ? 0 : *s == 'S' ? (int)strlen(p) + 1 : (int)(wcslen((const wchar_t *)p) + 1) * 2;
            int at = n ? sc_take(tail, n) : 0;
            if (d) { if (n) memcpy(d + at, p, (size_t)n); wr32(d, o, n ? fake + at : 0); }
            o += 4; o64 += 8; break;
        }
        case 'B': case 'T': {
            DWORD cb; const unsigned char *pb; memcpy(&cb, f, 4); memcpy(&pb, f + 8, 8);
            int at = pb && cb ? sc_take(tail, (int)cb) : 0;
            if (d) { wr32(d, o, (int)cb); if (pb && cb) memcpy(d + at, pb, cb); wr32(d, o + 4, pb && cb ? fake + at : 0);
                     if (*s == 'T') memcpy(d + o + 8, f + 16, 4); }
            o += *s == 'T' ? 12 : 8; o64 += *s == 'T' ? 24 : 16; break;
        }
        case 'U': {                             /* the union of CERT_ALT_NAME_ENTRY, by the choice before it */
            const char *u = last == 5 || last == 8 ? "B" : last == 2 || last == 3 || last == 7 ? "W" : last == 9 ? "S" : last == 1 ? "P(SB)" : NULL;
            if (d) { wr32(d, o, 0); wr32(d, o + 4, 0); }
            if (u) sc_out(u, u + strlen(u), f, d, o, fake, tail);
            o += 8; o64 += 16; break;
        }
        case 'R': case 'P': {
            const char *se = sc_end(s + 1);
            int n32, n64, al; sc_size(s + 2, se, &n32, &n64, &al);
            const unsigned char *p; memcpy(&p, f, 8);
            int cnt = *s == 'P' ? (p ? 1 : 0) : (p ? last : 0);
            int at = cnt > 0 ? sc_take(tail, n32 * cnt) : 0;
            for (int k = 0; k < cnt; k++) sc_out(s + 2, se, p + (size_t)n64 * k, d, at + n32 * k, fake, tail);
            if (d) wr32(d, o, cnt > 0 ? fake + at : 0);
            o += 4; o64 += 8; s = se; break;
        }
        }
    }
}
/* 32 -> 64: the program's structure at src (schema) into d (its 64-bit size); what its pointers point to: res() (the
   program's own memory), the arrays and structures in new memory listed in *keep (freed after the call) */
typedef struct { void *p[64]; int n; } keep_t;
static void *keep_alloc(keep_t *k, size_t n) { void *p = calloc(1, n + 8); if (p && k->n < 64) k->p[k->n++] = p; return p; }
static void keep_free(keep_t *k) { for (int i = 0; i < k->n; i++) free(k->p[i]); k->n = 0; }
static void sc_in(const char *s, const char *e, const unsigned char *src, unsigned char *d, lbw_res res, keep_t *kp)
{
    int o32 = 0, o64 = 0, last = 0;
    for (; s < e; s++) {
        int a = 4;
        switch (*s) {
        case 'H': case 'S': case 'W': case 'B': case 'T': case 'U': case 'R': case 'P': a = 8; break;
        case 'D': case 'F': break;
        default: continue;
        }
        o64 = (o64 + a - 1) & ~(a - 1);
        unsigned char *f = d + o64;
        switch (*s) {
        case 'D': last = rd32(src, o32); memcpy(f, &last, 4); o32 += 4; o64 += 4; break;
        case 'F': memcpy(f, src + o32, 8); o32 += 8; o64 += 8; break;
        case 'H': { ULONG_PTR h = (ULONG_PTR)(unsigned)rd32(src, o32); memcpy(f, &h, 8); o32 += 4; o64 += 8; break; }
        case 'S': case 'W': { int v = rd32(src, o32); void *p = v ? res(v) : NULL; memcpy(f, &p, 8); o32 += 4; o64 += 8; break; }
        case 'B': case 'T': {
            int cb = rd32(src, o32), v = rd32(src, o32 + 4);
            void *p = v ? res(v) : NULL;
            memcpy(f, &cb, 4); memcpy(f + 8, &p, 8);
            if (*s == 'T') memcpy(f + 16, src + o32 + 8, 4);
            o32 += *s == 'T' ? 12 : 8; o64 += *s == 'T' ? 24 : 16; break;
        }
        case 'U': {
            const char *u = last == 5 || last == 8 ? "B" : last == 2 || last == 3 || last == 7 ? "W" : last == 9 ? "S" : last == 1 ? "P(SB)" : NULL;
            if (u) sc_in(u, u + strlen(u), src + o32, f, res, kp);
            o32 += 8; o64 += 16; break;
        }
        case 'R': case 'P': {
            const char *se = sc_end(s + 1);
            int n32, n64, al; sc_size(s + 2, se, &n32, &n64, &al);
            int v = rd32(src, o32), cnt = *s == 'P' ? (v ? 1 : 0) : (v ? last : 0);
            unsigned char *arr = NULL;
            if (cnt > 0 && cnt < 4096) {
                const unsigned char *ps = (const unsigned char *)res(v);
                arr = (unsigned char *)keep_alloc(kp, (size_t)n64 * (size_t)cnt);
                if (arr && ps) for (int k = 0; k < cnt; k++) sc_in(s + 2, se, ps + (size_t)n32 * k, arr + (size_t)n64 * k, res, kp);
            }
            memcpy(f, &arr, 8);
            o32 += 4; o64 += 8; s = se; break;
        }
        }
    }
}
static void *sc_in_new(const char *s, const unsigned char *src, lbw_res res, keep_t *kp)
{
    if (!src) return NULL;
    int n32, n64, al; sc_size(s, s + strlen(s), &n32, &n64, &al);
    unsigned char *d = (unsigned char *)keep_alloc(kp, (size_t)n64);
    if (d) sc_in(s, s + strlen(s), src, d, res, kp);
    return d;
}

#define SC_ALGID "SB"
#define SC_SPKI "SBT"
#define SC_EXT "SDB"
#define SC_CERT_INFO "DBSBBFFBSBTTTDR(SDB)"
/* the schema of a structure of CryptDecodeObjectEx / CryptEncodeObjectEx by its type (lpszStructType: a number, or
   the OID of an extension); "" a flat structure (the same bytes), NULL: not known (the bytes as they are) */
static const char *sc_of_type(ULONG_PTR t)
{
    if (t > 0xFFFF) {
        const char *o = (const char *)t;
        if (!strcmp(o, szOID_SUBJECT_ALT_NAME2) || !strcmp(o, szOID_ISSUER_ALT_NAME2) || !strcmp(o, szOID_SUBJECT_ALT_NAME) ||
            !strcmp(o, szOID_ISSUER_ALT_NAME)) t = 12;
        else if (!strcmp(o, szOID_BASIC_CONSTRAINTS2)) t = 15;
        else if (!strcmp(o, szOID_ENHANCED_KEY_USAGE)) t = 36;
        else if (!strcmp(o, szOID_KEY_USAGE)) t = 14;
        else return NULL;
    }
    switch (t) {
    case 1: return "BSBT";                      /* X509_CERT: CERT_SIGNED_CONTENT_INFO */
    case 2: return SC_CERT_INFO;                /* X509_CERT_TO_BE_SIGNED */
    case 5: return "DR(SDB)";                   /* X509_EXTENSIONS */
    case 7: case 9: return "DR(DR(SDB))";       /* X509_NAME, X509_UNICODE_NAME */
    case 8: return SC_SPKI;                     /* X509_PUBLIC_KEY_INFO */
    case 12: return "DR(DU)";                   /* X509_ALTERNATE_NAME (U: the union of CERT_ALT_NAME_ENTRY) */
    case 14: return "T";                        /* X509_KEY_USAGE */
    case 15: return "DDD";                      /* X509_BASIC_CONSTRAINTS2 */
    case 25: return "B";                        /* X509_OCTET_STRING */
    case 27: return "D";                        /* X509_INTEGER */
    case 28: case 38: return "B";               /* X509_MULTI_BYTE_INTEGER / UINT */
    case 34: return "DR(B)";                    /* X509_SEQUENCE_OF_ANY */
    case 36: return "DR(S)";                    /* X509_ENHANCED_KEY_USAGE */
    case 44: return "DSBBP(DR(SDR(B)))";        /* PKCS_PRIVATE_KEY_INFO */
    case 45: return "SBB";                      /* PKCS_ENCRYPTED_PRIVATE_KEY_INFO */
    case 47: return "BB";                       /* X509_ECC_SIGNATURE */
    case 73: return "S";                        /* X509_OBJECT_IDENTIFIER */
    case 82: return "DBST";                     /* X509_ECC_PRIVATE_KEY */
    case 19: case 43: case 32: return "";       /* RSA_CSP_PUBLICKEYBLOB, PKCS_RSA_PRIVATE_KEY, X509_ENUMERATED */
    }
    return NULL;
}

/* ---------------------------------------------------------------- CERT_CONTEXT (20 bytes) and its CERT_INFO (112) */
static int ctx_shadow_p(PCCERT_CONTEXT c, int parent)
{
    static int checked;
    if (!checked++) {
        int n32, n64, al; sc_size(SC_CERT_INFO, SC_CERT_INFO + strlen(SC_CERT_INFO), &n32, &n64, &al);
        if ((n32 != 112 || n64 != (int)sizeof(CERT_INFO)) && c64_trace()) { fprintf(stderr, "crypt64: CERT_INFO %d / %d (%d)\n", n32, n64, (int)sizeof(CERT_INFO)); fflush(stderr); }
    }
    if (!c || !c->pCertInfo) return 0;
    const char *ci = SC_CERT_INFO, *ce = ci + strlen(ci);
    int tail = 20 + 112;
    sc_out(ci, ce, (const unsigned char *)c->pCertInfo, NULL, 20, 0, &tail);
    sc_take(&tail, (int)c->cbCertEncoded);
    shblk *b = sh_new(tail, SH_CERT, (void *)c);
    if (!b) return 0;
    b->parent = parent;
    tail = 20 + 112;
    sc_out(ci, ce, (const unsigned char *)c->pCertInfo, b->mem, 20, b->fake, &tail);
    int at = sc_take(&tail, (int)c->cbCertEncoded);
    memcpy(b->mem + at, c->pbCertEncoded, c->cbCertEncoded);
    wr32(b->mem, 0, (int)c->dwCertEncodingType); wr32(b->mem, 4, b->fake + at); wr32(b->mem, 8, (int)c->cbCertEncoded);
    wr32(b->mem, 12, b->fake + 20); wr32(b->mem, 16, (int)(LONG_PTR)c->hCertStore);
    sh_aka(b, 20, c->pCertInfo);
    sh_aka(b, 20 + 56, &c->pCertInfo->SubjectPublicKeyInfo);
    int rg = rd32(b->mem, 20 + 108);
    if (rg) sh_aka(b, rg - b->fake, c->pCertInfo->rgExtension);
    return b->fake;
}
static int ctx_shadow(PCCERT_CONTEXT c) { return ctx_shadow_p(c, 0); }
static PCCERT_CONTEXT ctx_real(const void *p) { return (PCCERT_CONTEXT)sh_real(p, 0); }
static void ctx_unshadow(const void *p)         /* (the context p stood for was freed by Windows) */
{
    shblk *b = p ? sh_at(p) : NULL;
    if (b && b->kind == SH_CERT && b->mem == (const unsigned char *)p && !b->parent) sh_free(b);
}

/* ---------------------------------------------------------------- CERT_CHAIN_CONTEXT (56 bytes in 32-bit Windows 7),
   CERT_SIMPLE_CHAIN (32), CERT_CHAIN_ELEMENT (32); the contexts of its elements: shadows of their own */
static int chain_shadow(PCCERT_CHAIN_CONTEXT ch)
{
    if (!ch) return 0;
    int tail = 56;
    sc_take(&tail, 4 * (int)ch->cChain);
    for (DWORD i = 0; i < ch->cChain; i++) {
        const CERT_SIMPLE_CHAIN *s = ch->rgpChain[i];
        sc_take(&tail, 32); sc_take(&tail, 4 * (int)s->cElement);
        for (DWORD j = 0; j < s->cElement; j++) {
            const CERT_CHAIN_ELEMENT *el = s->rgpElement[j];
            sc_take(&tail, 32);
            const char *u = "P(DR(S))";
            sc_out(u, u + strlen(u), (const unsigned char *)&el->pIssuanceUsage, NULL, 0, 0, &tail);
            sc_out(u, u + strlen(u), (const unsigned char *)&el->pApplicationUsage, NULL, 0, 0, &tail);
            if (el->pwszExtendedErrorInfo) sc_take(&tail, (int)(wcslen(el->pwszExtendedErrorInfo) + 1) * 2);
        }
    }
    shblk *b = sh_new(tail, SH_CHAIN, (void *)ch);
    if (!b) return 0;
    unsigned char *d = b->mem; int fk = b->fake;
    tail = 56;
    wr32(d, 0, 56); wr32(d, 4, (int)ch->TrustStatus.dwErrorStatus); wr32(d, 8, (int)ch->TrustStatus.dwInfoStatus);
    wr32(d, 12, (int)ch->cChain);
    wr32(d, 28, ch->fHasRevocationFreshnessTime); wr32(d, 32, (int)ch->dwRevocationFreshnessTime);
    if (ch->cbSize >= offsetof(CERT_CHAIN_CONTEXT, ChainId) + sizeof(GUID)) { wr32(d, 36, (int)ch->dwCreateFlags); memcpy(d + 40, &ch->ChainId, 16); }
    int arr = sc_take(&tail, 4 * (int)ch->cChain);
    wr32(d, 16, ch->cChain ? fk + arr : 0);
    for (DWORD i = 0; i < ch->cChain; i++) {
        const CERT_SIMPLE_CHAIN *s = ch->rgpChain[i];
        int so = sc_take(&tail, 32);
        wr32(d, arr + 4 * (int)i, fk + so);
        wr32(d, so, 32); wr32(d, so + 4, (int)s->TrustStatus.dwErrorStatus); wr32(d, so + 8, (int)s->TrustStatus.dwInfoStatus);
        wr32(d, so + 12, (int)s->cElement); wr32(d, so + 24, s->fHasRevocationFreshnessTime); wr32(d, so + 28, (int)s->dwRevocationFreshnessTime);
        int ea = sc_take(&tail, 4 * (int)s->cElement);
        wr32(d, so + 16, s->cElement ? fk + ea : 0);
        for (DWORD j = 0; j < s->cElement; j++) {
            const CERT_CHAIN_ELEMENT *el = s->rgpElement[j];
            int eo = sc_take(&tail, 32);
            wr32(d, ea + 4 * (int)j, fk + eo);
            wr32(d, eo, 32); wr32(d, eo + 4, ctx_shadow_p(el->pCertContext, fk));
            wr32(d, eo + 8, (int)el->TrustStatus.dwErrorStatus); wr32(d, eo + 12, (int)el->TrustStatus.dwInfoStatus);
            const char *u = "P(DR(S))";
            sc_out(u, u + strlen(u), (const unsigned char *)&el->pIssuanceUsage, d, eo + 20, fk, &tail);
            sc_out(u, u + strlen(u), (const unsigned char *)&el->pApplicationUsage, d, eo + 24, fk, &tail);
            if (el->pwszExtendedErrorInfo) {
                int n = (int)(wcslen(el->pwszExtendedErrorInfo) + 1) * 2, at = sc_take(&tail, n);
                memcpy(d + at, el->pwszExtendedErrorInfo, (size_t)n); wr32(d, eo + 28, fk + at);
            }
        }
    }
    return fk;
}
static void chain_unshadow(const void *p)
{
    shblk *b = p ? sh_at(p) : NULL;
    if (!b || b->kind != SH_CHAIN || b->mem != (const unsigned char *)p) return;
    int fk = b->fake;
    sh_free(b);
    for (int i = nshs - 1; i >= 0; i--) if (shs[i].parent == fk) sh_free(&shs[i]);
}

/* ---------------------------------------------------------------- what the program writes out: a number in a Long */
static void put_num(unsigned char *p, int v) { if (p) memcpy(p, &v, 4); }
#define SC_KPI "WWDDDR(DHDD)D"                  /* CRYPT_KEY_PROV_INFO (its CRYPT_KEY_PROV_PARAMs: pbData as a number) */
/* a structure of a schema into the program's buffer (pv, *pcb) as Windows does: the size asked, ERROR_MORE_DATA */
static BOOL out_to_buffer(const char *sc, const unsigned char *src64, unsigned char *pv, DWORD *pcb, int head_fix)
{
    const char *se = sc + strlen(sc);
    int n32, n64, al; sc_size(sc, se, &n32, &n64, &al);
    int tail = n32;
    sc_out(sc, se, src64, NULL, 0, 0, &tail);
    if (!pcb) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    if (!pv) { *pcb = (DWORD)tail; return TRUE; }
    if (*pcb < (DWORD)tail) { *pcb = (DWORD)tail; SetLastError(ERROR_MORE_DATA); return FALSE; }
    int base = vb_varptr(pv, (int)*pcb);
    memset(pv, 0, (size_t)tail);
    int t2 = n32;
    sc_out(sc, se, src64, pv, 0, base, &t2);
    if (head_fix) wr32(pv, 0, head_fix);
    *pcb = (DWORD)tail;
    return TRUE;
}

/* ---------------------------------------------------------------- the procedures */
typedef BOOL (WINAPI *decfn)(DWORD, LPCSTR, const BYTE *, DWORD, DWORD, PCRYPT_DECODE_PARA, void *, DWORD *);
static long long c_decode(long long *q, lbw_res res)
{
    ULONG_PTR type = (ULONG_PTR)q[1];
    const char *sc = sc_of_type(type);
    DWORD flags = (DWORD)q[4], *pcb = (DWORD *)Q(7);
    unsigned char *pv = Q(6);
    (void)res;
    if (flags & CRYPT_DECODE_ALLOC_FLAG) {
        void *out = NULL; DWORD n = 0;
        BOOL ok = CF("crypt32", CryptDecodeObjectEx)((DWORD)q[0], (LPCSTR)type, Q(2), (DWORD)q[3], flags, (PCRYPT_DECODE_PARA)Q(5), &out, &n);
        DWORD le = GetLastError();
        if (!ok) { put_num(pv, 0); SetLastError(le); return 0; }
        if (!sc || !*sc) {                      /* (flat: Windows' memory itself, LocalFree takes it) */
            put_num(pv, vb_varptr(out, (int)n)); if (pcb) *pcb = n;
            SetLastError(le); return 1;
        }
        const char *se = sc + strlen(sc);
        int n32, n64, al; sc_size(sc, se, &n32, &n64, &al);
        int tail = n32;
        sc_out(sc, se, (const unsigned char *)out, NULL, 0, 0, &tail);
        shblk *b = sh_new(tail, SH_DECODED, NULL);
        if (!b) { LocalFree(out); SetLastError(ERROR_NOT_ENOUGH_MEMORY); return 0; }
        int t2 = n32;
        sc_out(sc, se, (const unsigned char *)out, b->mem, 0, b->fake, &t2);
        LocalFree(out);
        put_num(pv, b->fake); if (pcb) *pcb = (DWORD)tail;
        SetLastError(le); return 1;
    }
    if (!sc || !*sc) return -1;                 /* (flat into the program's buffer: the real call) */
    void *out = NULL; DWORD n = 0;
    BOOL ok = CF("crypt32", CryptDecodeObjectEx)((DWORD)q[0], (LPCSTR)type, Q(2), (DWORD)q[3], flags | CRYPT_DECODE_ALLOC_FLAG, NULL, &out, &n);
    DWORD le = GetLastError();
    if (!ok) { SetLastError(le); return 0; }
    ok = out_to_buffer(sc, (const unsigned char *)out, pv, pcb, 0);
    le = GetLastError();
    LocalFree(out);
    SetLastError(le);
    return ok;
}
static long long c_encode(long long *q, lbw_res res)
{
    ULONG_PTR type = (ULONG_PTR)q[1];
    const char *sc = sc_of_type(type);
    keep_t k; k.n = 0;
    const void *in = Q(2);
    if (sc && *sc && in) {
        shblk *b = sh_at(in);
        in = sc_in_new(sc, (const unsigned char *)in, res, &k);
        (void)b;
    }
    DWORD flags = (DWORD)q[3];
    BOOL ok;
    DWORD le;
    if (flags & CRYPT_ENCODE_ALLOC_FLAG) {
        void *out = NULL; DWORD n = 0;
        ok = CF("crypt32", CryptEncodeObjectEx)((DWORD)q[0], (LPCSTR)type, in, flags, (PCRYPT_ENCODE_PARA)Q(4), &out, &n);
        le = GetLastError();
        put_num(Q(5), ok ? vb_varptr(out, (int)n) : 0);
        if (ok && q[6]) *(DWORD *)Q(6) = n;
    } else {
        ok = CF("crypt32", CryptEncodeObjectEx)((DWORD)q[0], (LPCSTR)type, in, flags, (PCRYPT_ENCODE_PARA)Q(4), Q(5), (DWORD *)Q(6));
        le = GetLastError();
    }
    keep_free(&k);
    SetLastError(le);
    return ok;
}
/* the parameter of CertFindCertificateInStore by the type of the search */
static const void *find_para(DWORD type, const unsigned char *p, lbw_res res, keep_t *k)
{
    if (!p) return NULL;
    switch (type >> 16) {
    case CERT_COMPARE_EXISTING: return ctx_real(p);
    case CERT_COMPARE_SUBJECT_CERT: return sh_real(p, 0);
    case CERT_COMPARE_SHA1_HASH: case CERT_COMPARE_MD5_HASH: case CERT_COMPARE_SIGNATURE_HASH: case CERT_COMPARE_KEY_IDENTIFIER:
    case CERT_COMPARE_NAME: case CERT_COMPARE_PUBKEY_MD5_HASH: case 21:   /* (CERT_COMPARE_SHA256_HASH) */
        return sc_in_new("B", p, res, k);
    case CERT_COMPARE_PUBLIC_KEY: { const void *r = sh_real(p, 0); return r != (const void *)p ? r : sc_in_new(SC_SPKI, p, res, k); }
    }
    return p;                                   /* (strings, none) */
}
static long long c_chain(long long *q, lbw_res res)
{
    /* CERT_CHAIN_PARA of 32-bit Windows: cbSize, RequestedUsage (dwType, cUsageIdentifier, rgpszUsageIdentifier),
       [RequestedIssuancePolicy (the same), dwUrlRetrievalTimeout, fCheckRevocationFreshnessTime,
       dwRevocationFreshnessTime] */
    CERT_CHAIN_PARA cp; memset(&cp, 0, sizeof cp);
    keep_t k; k.n = 0;
    const unsigned char *p = Q(4);
    if (p) {
        int cb = rd32(p, 0);
        for (int u = 0; u < 2 && cb >= 16 + 12 * u; u++) {
            CERT_USAGE_MATCH *m = u ? &cp.RequestedIssuancePolicy : &cp.RequestedUsage;
            const unsigned char *s = p + 4 + 12 * u;
            m->dwType = (DWORD)rd32(s, 0); m->Usage.cUsageIdentifier = (DWORD)rd32(s, 4);
            int rg = rd32(s, 8), n = (int)m->Usage.cUsageIdentifier;
            if (rg && n > 0 && n < 256) {
                const int *a = (const int *)res(rg);
                LPSTR *l = (LPSTR *)keep_alloc(&k, sizeof(LPSTR) * (size_t)n);
                for (int i = 0; a && l && i < n; i++) l[i] = a[i] ? (LPSTR)res(a[i]) : NULL;
                m->Usage.rgpszUsageIdentifier = l;
            }
        }
        if (cb >= 32) cp.dwUrlRetrievalTimeout = (DWORD)rd32(p, 28);
        if (cb >= 36) cp.fCheckRevocationFreshnessTime = rd32(p, 32);
        if (cb >= 40) cp.dwRevocationFreshnessTime = (DWORD)rd32(p, 36);
        cp.cbSize = cb >= 40 ? offsetof(CERT_CHAIN_PARA, pftCacheResync) : cb >= 36 ? offsetof(CERT_CHAIN_PARA, dwRevocationFreshnessTime) :
                    cb >= 32 ? offsetof(CERT_CHAIN_PARA, fCheckRevocationFreshnessTime) : cb >= 28 ? offsetof(CERT_CHAIN_PARA, dwUrlRetrievalTimeout) :
                    offsetof(CERT_CHAIN_PARA, RequestedIssuancePolicy);
    }
    PCCERT_CHAIN_CONTEXT ch = NULL;
    BOOL ok = CF("crypt32", CertGetCertificateChain)((HCERTCHAINENGINE)(ULONG_PTR)q[0], ctx_real(Q(1)), (LPFILETIME)Q(2),
                                      (HCERTSTORE)(ULONG_PTR)q[3], p ? &cp : NULL, (DWORD)q[5], NULL, &ch);
    DWORD le = GetLastError();
    keep_free(&k);
    put_num(Q(7), ok ? chain_shadow(ch) : 0);
    SetLastError(le);
    return ok;
}
static long long c_engine(long long *q, lbw_res res)
{
    /* CERT_CHAIN_ENGINE_CONFIG of 32-bit Windows: cbSize, hRestrictedRoot, hRestrictedTrust, hRestrictedOther,
       cAdditionalStore, rghAdditionalStore, dwFlags, dwUrlRetrievalTimeout, MaximumCachedCertificates,
       CycleDetectionModulus, [hExclusiveRoot, hExclusiveTrustedPeople], [dwExclusiveFlags] */
    const unsigned char *p = Q(0);
    if (!p) return -1;
    struct { DWORD cbSize; HCERTSTORE r, t, o; DWORD c; HCERTSTORE *rg; DWORD fl, url, maxc, cyc; HCERTSTORE er, etp; DWORD ef; } e;
    memset(&e, 0, sizeof e);
    int cb = rd32(p, 0);
    HCERTSTORE add[32];
    e.r = (HCERTSTORE)(ULONG_PTR)(unsigned)rd32(p, 4); e.t = (HCERTSTORE)(ULONG_PTR)(unsigned)rd32(p, 8);
    e.o = (HCERTSTORE)(ULONG_PTR)(unsigned)rd32(p, 12); e.c = (DWORD)rd32(p, 16);
    if (e.c && e.c <= 32 && rd32(p, 20)) {
        const int *a = (const int *)res(rd32(p, 20));
        for (DWORD i = 0; a && i < e.c; i++) add[i] = (HCERTSTORE)(ULONG_PTR)(unsigned)a[i];
        e.rg = add;
    } else e.c = 0;
    e.fl = (DWORD)rd32(p, 24); e.url = (DWORD)rd32(p, 28); e.maxc = (DWORD)rd32(p, 32); e.cyc = (DWORD)rd32(p, 36);
    e.cbSize = offsetof(__typeof__(e), er);
    if (cb >= 48) { e.er = (HCERTSTORE)(ULONG_PTR)(unsigned)rd32(p, 40); e.etp = (HCERTSTORE)(ULONG_PTR)(unsigned)rd32(p, 44); e.cbSize = offsetof(__typeof__(e), ef); }
    if (cb >= 52) { e.ef = (DWORD)rd32(p, 48); e.cbSize = sizeof e; }
    BOOL ok = CF("crypt32", CertCreateCertificateChainEngine)((PCERT_CHAIN_ENGINE_CONFIG)&e, (HCERTCHAINENGINE *)Q(1));
    return ok;
}
static long long c_policy(long long *q, lbw_res res)
{
    /* CERT_CHAIN_POLICY_PARA (cbSize, dwFlags, pvExtraPolicyPara) and _STATUS (cbSize, dwError, lChainIndex,
       lElementIndex, pvExtraPolicyStatus) of 32-bit Windows; SSL_EXTRA_CERT_CHAIN_POLICY_PARA (cbSize, dwAuthType,
       fdwChecks, pwszServerName) */
    LPCSTR oid = (LPCSTR)(ULONG_PTR)q[0];
    const unsigned char *pp = Q(2); unsigned char *ps = Q(3);
    CERT_CHAIN_POLICY_PARA para; CERT_CHAIN_POLICY_STATUS st; SSL_EXTRA_CERT_CHAIN_POLICY_PARA ssl;
    memset(&para, 0, sizeof para); memset(&st, 0, sizeof st); memset(&ssl, 0, sizeof ssl);
    para.cbSize = sizeof para; st.cbSize = sizeof st;
    if (pp) {
        para.dwFlags = (DWORD)rd32(pp, 4);
        int x = rd32(pp, 8);
        if (x && oid == CERT_CHAIN_POLICY_SSL) {
            const unsigned char *s = (const unsigned char *)res(x);
            if (s) {
                ssl.cbSize = sizeof ssl; ssl.dwAuthType = (DWORD)rd32(s, 4); ssl.fdwChecks = (DWORD)rd32(s, 8);
                int w = rd32(s, 12); ssl.pwszServerName = w ? (WCHAR *)res(w) : NULL;
                para.pvExtraPolicyPara = &ssl;
            }
        } else if (x) para.pvExtraPolicyPara = res(x);
    }
    BOOL ok = CF("crypt32", CertVerifyCertificateChainPolicy)(oid, (PCCERT_CHAIN_CONTEXT)sh_real(Q(1), SH_CHAIN), pp ? &para : NULL, &st);
    DWORD le = GetLastError();
    if (ps) { wr32(ps, 4, (int)st.dwError); wr32(ps, 8, st.lChainIndex); wr32(ps, 12, st.lElementIndex); }
    SetLastError(le);
    return ok;
}
static long long c_findext(long long *q, lbw_res res)
{
    int n = (int)q[1];
    const unsigned char *p = Q(2);
    if (!p || n <= 0) return 0;
    shblk *b = sh_at(p);
    const CERT_EXTENSION *arr = (const CERT_EXTENSION *)sh_real(p, 0);
    keep_t k; k.n = 0;
    int base;
    if (b && (const void *)arr != (const void *)p) base = b->fake + (int)(p - b->mem);
    else {                                      /* (an array the program made) */
        CERT_EXTENSION *a = (CERT_EXTENSION *)keep_alloc(&k, sizeof *a * (size_t)n);
        for (int i = 0; a && i < n; i++) sc_in(SC_EXT, SC_EXT + 3, p + 16 * i, (unsigned char *)&a[i], res, &k);
        arr = a; base = vb_varptr(p, 16 * n);
    }
    PCERT_EXTENSION r = arr ? CF("crypt32", CertFindExtension)((LPCSTR)Q(0), (DWORD)n, (CERT_EXTENSION *)arr) : NULL;
    long long ret = r ? base + 16 * (int)(r - arr) : 0;
    keep_free(&k);
    return ret;
}

/* 1 when p is in a shadow of this file (dll.c hreal_add: such a number is not a handle of crypt32's own; item 24) */
int lbw_crypt64_shadow(const void *p) { return p && sh_at(p) != NULL; }

/* lib: the library in lower case without .dll; q: the 64-bit arguments (real addresses); 1 with *ret: done here */
int lbw_crypt64(const char *lib, const char *e, int argc, long long *q, const int *sz, lbw_res res, long long *ret)
{
    (void)sz;
    if (!strcmp(lib, "kernel32")) {             /* LocalFree of a decoded structure's shadow */
        if (name_is(e, "LocalFree") && argc == 1 && q[0]) {
            shblk *b = sh_at(Q(0));
            if (b && b->kind == SH_DECODED && b->mem == Q(0)) { sh_free(b); *ret = 0; return 1; }
        }
        return 0;
    }
    if (!strcmp(lib, "ncrypt")) {
        if (name_is(e, "NCryptSignHash") && argc == 8 && q[1]) {
            /* BCRYPT_PKCS1_PADDING_INFO (pszAlgId) / BCRYPT_PSS_PADDING_INFO (pszAlgId, cbSalt) of 32-bit Windows */
            const unsigned char *pp = Q(1);
            struct { LPCWSTR alg; ULONG salt; } pad;
            int w = rd32(pp, 0);
            pad.alg = w ? (LPCWSTR)res(w) : NULL; pad.salt = ((DWORD)q[7] & 8) ? (ULONG)rd32(pp, 4) : 0;
            *ret = CF("ncrypt", NCryptSignHash)((NCRYPT_KEY_HANDLE)(ULONG_PTR)q[0], &pad, Q(2), (DWORD)q[3], Q(4), (DWORD)q[5], (DWORD *)Q(6), (DWORD)q[7]);
            return 1;
        }
        if (name_is(e, "NCryptGetProperty") && argc == 6 && q[1] && q[3] == 4 && q[2]) {
            /* a handle the program reads into a Long ("Provider Handle") */
            const WCHAR *nm = (const WCHAR *)Q(1);
            if (!wcscmp(nm, NCRYPT_PROVIDER_HANDLE_PROPERTY) || !wcscmp(nm, NCRYPT_WINDOW_HANDLE_PROPERTY)) {
                ULONG_PTR h = 0; DWORD n = 0;
                *ret = CF("ncrypt", NCryptGetProperty)((NCRYPT_HANDLE)(ULONG_PTR)q[0], nm, (PBYTE)&h, sizeof h, &n, (DWORD)q[5]);
                if (*ret == 0) { put_num(Q(2), (int)h); if (q[4]) *(DWORD *)Q(4) = 4; }
                return 1;
            }
        }
        return 0;
    }
    if (strcmp(lib, "crypt32")) return 0;
    keep_t k; k.n = 0;
    if (name_is(e, "CertCreateCertificateContext") && argc == 3) {
        PCCERT_CONTEXT c = CF("crypt32", CertCreateCertificateContext)((DWORD)q[0], Q(1), (DWORD)q[2]);
        DWORD le = GetLastError();
        *ret = ctx_shadow(c); SetLastError(le); return 1;
    }
    if (name_is(e, "CertFreeCertificateContext") && argc == 1) {
        PCCERT_CONTEXT c = ctx_real(Q(0));
        *ret = CF("crypt32", CertFreeCertificateContext)(c);
        if ((const void *)c != (const void *)Q(0)) ctx_unshadow(Q(0));
        return 1;
    }
    if (name_is(e, "CertDuplicateCertificateContext") && argc == 1) {
        *ret = ctx_shadow(CF("crypt32", CertDuplicateCertificateContext)(ctx_real(Q(0)))); return 1;
    }
    if (name_is(e, "CertEnumCertificatesInStore") && argc == 2) {
        PCCERT_CONTEXT c = CF("crypt32", CertEnumCertificatesInStore)((HCERTSTORE)(ULONG_PTR)q[0], ctx_real(Q(1)));
        DWORD le = GetLastError();
        ctx_unshadow(Q(1));
        *ret = ctx_shadow(c); SetLastError(le); return 1;
    }
    if (name_is(e, "CertFindCertificateInStore") && argc == 6) {
        PCCERT_CONTEXT c = CF("crypt32", CertFindCertificateInStore)((HCERTSTORE)(ULONG_PTR)q[0], (DWORD)q[1], (DWORD)q[2], (DWORD)q[3],
                                                      find_para((DWORD)q[3], Q(4), res, &k), ctx_real(Q(5)));
        DWORD le = GetLastError();
        keep_free(&k); ctx_unshadow(Q(5));
        *ret = ctx_shadow(c); SetLastError(le); return 1;
    }
    if (name_is(e, "CertAddEncodedCertificateToStore") && argc == 6) {
        PCCERT_CONTEXT c = NULL;
        *ret = CF("crypt32", CertAddEncodedCertificateToStore)((HCERTSTORE)(ULONG_PTR)q[0], (DWORD)q[1], Q(2), (DWORD)q[3], (DWORD)q[4], q[5] ? &c : NULL);
        DWORD le = GetLastError();
        if (q[5]) put_num(Q(5), *ret ? ctx_shadow(c) : 0);
        SetLastError(le); return 1;
    }
    if (name_is(e, "CertAddCertificateContextToStore") && argc == 4) {
        PCCERT_CONTEXT c = NULL;
        *ret = CF("crypt32", CertAddCertificateContextToStore)((HCERTSTORE)(ULONG_PTR)q[0], ctx_real(Q(1)), (DWORD)q[2], q[3] ? &c : NULL);
        DWORD le = GetLastError();
        if (q[3]) put_num(Q(3), *ret ? ctx_shadow(c) : 0);
        SetLastError(le); return 1;
    }
    if (name_is(e, "CertOpenStore") && argc == 5 && (q[0] == 5 || q[0] == 6) && q[4]) {   /* PKCS7 / SERIALIZED: a blob */
        HCERTSTORE h = CF("crypt32", CertOpenStore)((LPCSTR)(ULONG_PTR)q[0], (DWORD)q[1], (HCRYPTPROV_LEGACY)(ULONG_PTR)q[2], (DWORD)q[3],
                                     sc_in_new("B", Q(4), res, &k));
        DWORD le = GetLastError(); keep_free(&k);
        *ret = (long long)(LONG_PTR)h; SetLastError(le); return 1;
    }
    if (name_is(e, "PFXImportCertStore") && argc == 3) {
        HCERTSTORE h = CF("crypt32", PFXImportCertStore)((CRYPT_DATA_BLOB *)sc_in_new("B", Q(0), res, &k), (LPCWSTR)Q(1), (DWORD)q[2]);
        DWORD le = GetLastError(); keep_free(&k);
        *ret = (long long)(LONG_PTR)h; SetLastError(le); return 1;
    }
    if (name_is(e, "PFXIsPFXBlob") && argc == 1) {
        *ret = CF("crypt32", PFXIsPFXBlob)((CRYPT_DATA_BLOB *)sc_in_new("B", Q(0), res, &k)); keep_free(&k); return 1;
    }
    if (name_is(e, "PFXVerifyPassword") && argc == 3) {
        *ret = CF("crypt32", PFXVerifyPassword)((CRYPT_DATA_BLOB *)sc_in_new("B", Q(0), res, &k), (LPCWSTR)Q(1), (DWORD)q[2]); keep_free(&k); return 1;
    }
    if (name_is(e, "CertGetCertificateContextProperty") && argc == 4) {
        PCCERT_CONTEXT c = ctx_real(Q(0));
        DWORD prop = (DWORD)q[1], *pcb = (DWORD *)Q(3);
        if (prop == CERT_KEY_PROV_INFO_PROP_ID || prop == CERT_KEY_CONTEXT_PROP_ID) {
            DWORD n = 0;
            if (!CF("crypt32", CertGetCertificateContextProperty)(c, prop, NULL, &n)) { *ret = 0; return 1; }
            unsigned char *t = (unsigned char *)calloc(1, n + 8);
            if (!t || !CF("crypt32", CertGetCertificateContextProperty)(c, prop, t, &n)) { DWORD le = GetLastError(); free(t); *ret = 0; SetLastError(le); return 1; }
            *ret = prop == CERT_KEY_PROV_INFO_PROP_ID ? out_to_buffer(SC_KPI, t, Q(2), pcb, 0) : out_to_buffer("DHD", t, Q(2), pcb, 12);
            DWORD le = GetLastError(); free(t); SetLastError(le);
            return 1;
        }
        if (prop == CERT_KEY_PROV_HANDLE_PROP_ID || prop == CERT_NCRYPT_KEY_HANDLE_PROP_ID || prop == CERT_HCRYPTPROV_OR_NCRYPT_KEY_HANDLE_PROP_ID) {
            ULONG_PTR h = 0; DWORD n = sizeof h;
            *ret = CF("crypt32", CertGetCertificateContextProperty)(c, prop, &h, &n);
            DWORD le = GetLastError();
            if (*ret && pcb) { if (Q(2) && *pcb >= 4) put_num(Q(2), (int)h); *pcb = 4; }
            SetLastError(le); return 1;
        }
        *ret = CF("crypt32", CertGetCertificateContextProperty)(c, prop, Q(2), pcb);
        return 1;
    }
    if (name_is(e, "CertSetCertificateContextProperty") && argc == 4) {
        PCCERT_CONTEXT c = ctx_real(Q(0));
        DWORD prop = (DWORD)q[1];
        const void *pv = Q(3);
        if (pv) {
            if (prop == CERT_KEY_PROV_INFO_PROP_ID) pv = sc_in_new(SC_KPI, Q(3), res, &k);
            else if (prop == CERT_KEY_CONTEXT_PROP_ID) { CERT_KEY_CONTEXT *kc = (CERT_KEY_CONTEXT *)sc_in_new("DHD", Q(3), res, &k); if (kc) kc->cbSize = sizeof *kc; pv = kc; }
            else if (prop == CERT_KEY_PROV_HANDLE_PROP_ID || prop == CERT_NCRYPT_KEY_HANDLE_PROP_ID ||
                     prop == CERT_HCRYPTPROV_OR_NCRYPT_KEY_HANDLE_PROP_ID || prop == CERT_KEY_SPEC_PROP_ID) ;   /* (the value / a DWORD) */
            else pv = sc_in_new("B", Q(3), res, &k);   /* (the others: a CRYPT_DATA_BLOB) */
        }
        *ret = CF("crypt32", CertSetCertificateContextProperty)(c, prop, (DWORD)q[2], pv);
        DWORD le = GetLastError(); keep_free(&k); SetLastError(le);
        return 1;
    }
    if (name_is(e, "CryptAcquireCertificatePrivateKey") && argc == 6) {
        *ret = CF("crypt32", CryptAcquireCertificatePrivateKey)(ctx_real(Q(0)), (DWORD)q[1], Q(2), (HCRYPTPROV_OR_NCRYPT_KEY_HANDLE *)Q(3), (DWORD *)Q(4), (BOOL *)Q(5));
        return 1;
    }
    if (name_is(e, "CertCreateSelfSignCertificate") && argc == 8) {
        PCCERT_CONTEXT c = CF("crypt32", CertCreateSelfSignCertificate)((HCRYPTPROV_OR_NCRYPT_KEY_HANDLE)(ULONG_PTR)q[0],
            (CERT_NAME_BLOB *)sc_in_new("B", Q(1), res, &k), (DWORD)q[2], (PCRYPT_KEY_PROV_INFO)sc_in_new(SC_KPI, Q(3), res, &k),
            (PCRYPT_ALGORITHM_IDENTIFIER)sc_in_new(SC_ALGID, Q(4), res, &k), (PSYSTEMTIME)Q(5), (PSYSTEMTIME)Q(6),
            (PCERT_EXTENSIONS)sc_in_new("DR(SDB)", Q(7), res, &k));
        DWORD le = GetLastError(); keep_free(&k);
        *ret = ctx_shadow(c); SetLastError(le); return 1;
    }
    if (name_is(e, "CryptDecodeObjectEx") && argc == 8) { long long r = c_decode(q, res); if (r < 0) return 0; *ret = r; return 1; }
    if (name_is(e, "CryptEncodeObjectEx") && argc == 7) { *ret = c_encode(q, res); return 1; }
    if (name_is(e, "CryptImportPublicKeyInfo") && argc == 4) {
        const void *pi = sh_real(Q(2), 0);
        if (pi == (const void *)Q(2)) pi = sc_in_new(SC_SPKI, Q(2), res, &k);
        *ret = CF("crypt32", CryptImportPublicKeyInfo)((HCRYPTPROV)(ULONG_PTR)q[0], (DWORD)q[1], (PCERT_PUBLIC_KEY_INFO)pi, (HCRYPTKEY *)Q(3));
        DWORD le = GetLastError(); keep_free(&k); SetLastError(le);
        return 1;
    }
    if (name_is(e, "CertFindExtension") && argc == 3) { *ret = c_findext(q, res); return 1; }
    if (name_is(e, "CertGetCertificateChain") && argc == 8) { *ret = c_chain(q, res); return 1; }
    if (name_is(e, "CertFreeCertificateChain") && argc == 1) {
        PCCERT_CHAIN_CONTEXT ch = (PCCERT_CHAIN_CONTEXT)sh_real(Q(0), SH_CHAIN);
        if (ch) CF("crypt32", CertFreeCertificateChain)(ch);
        if ((const void *)ch != (const void *)Q(0)) chain_unshadow(Q(0));
        *ret = 0; return 1;
    }
    if (name_is(e, "CertDuplicateCertificateChain") && argc == 1) {
        *ret = chain_shadow(CF("crypt32", CertDuplicateCertificateChain)((PCCERT_CHAIN_CONTEXT)sh_real(Q(0), SH_CHAIN))); return 1;
    }
    if (name_is(e, "CertCreateCertificateChainEngine") && argc == 2) { long long r = c_engine(q, res); if (r < 0) return 0; *ret = r; return 1; }
    if (name_is(e, "CertVerifyCertificateChainPolicy") && argc == 4) { *ret = c_policy(q, res); return 1; }
    if (name_is(e, "CryptQueryObject") && argc == 11 && q[0] == CERT_QUERY_OBJECT_BLOB && q[1]) {
        const void *ctx = NULL;
        *ret = CF("crypt32", CryptQueryObject)((DWORD)q[0], sc_in_new("B", Q(1), res, &k), (DWORD)q[2], (DWORD)q[3], (DWORD)q[4], (DWORD *)Q(5),
                                (DWORD *)Q(6), (DWORD *)Q(7), (HCERTSTORE *)Q(8), (HCRYPTMSG *)Q(9), q[10] ? &ctx : NULL);
        DWORD le = GetLastError(); keep_free(&k);
        if (q[10]) put_num(Q(10), *ret && ctx ? ctx_shadow((PCCERT_CONTEXT)ctx) : 0);   /* (a certificate's: the others are not read) */
        SetLastError(le);
        return 1;
    }
    if (c64_trace() && (name_is(e, "CertGetNameStringA") || name_is(e, "CertGetNameStringW") || name_is(e, "CertNameToStrA") ||
                        name_is(e, "CertNameToStrW"))) {
        /* (CERT_NAME_BLOB * / a context: the real ones) */
    }
    if ((name_is(e, "CertGetNameStringA") || name_is(e, "CertGetNameStringW")) && argc == 6) {
        *ret = e[17] == 'W' ? CF("crypt32", CertGetNameStringW)(ctx_real(Q(0)), (DWORD)q[1], (DWORD)q[2], Q(3), (LPWSTR)Q(4), (DWORD)q[5])
                            : CF("crypt32", CertGetNameStringA)(ctx_real(Q(0)), (DWORD)q[1], (DWORD)q[2], Q(3), (LPSTR)Q(4), (DWORD)q[5]);
        return 1;
    }
    if ((name_is(e, "CertNameToStrA") || name_is(e, "CertNameToStrW")) && argc == 5) {
        const void *nb = sh_real(Q(1), 0);
        if (nb == (const void *)Q(1)) nb = sc_in_new("B", Q(1), res, &k);
        *ret = e[13] == 'W' ? CF("crypt32", CertNameToStrW)((DWORD)q[0], (PCERT_NAME_BLOB)nb, (DWORD)q[2], (LPWSTR)Q(3), (DWORD)q[4])
                            : CF("crypt32", CertNameToStrA)((DWORD)q[0], (PCERT_NAME_BLOB)nb, (DWORD)q[2], (LPSTR)Q(3), (DWORD)q[4]);
        keep_free(&k);
        return 1;
    }
    if (name_is(e, "CertCompareCertificate") && argc == 3) {
        *ret = CF("crypt32", CertCompareCertificate)((DWORD)q[0], (PCERT_INFO)sh_real(Q(1), 0), (PCERT_INFO)sh_real(Q(2), 0)); return 1;
    }
    if (name_is(e, "CertVerifyTimeValidity") && argc == 2) {
        *ret = CF("crypt32", CertVerifyTimeValidity)((LPFILETIME)Q(0), (PCERT_INFO)sh_real(Q(1), 0)); return 1;
    }
    return 0;
}
#else
typedef int crypt64_unused;                     /* (32-bit Windows and Linux: nothing here) */
#endif
