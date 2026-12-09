/* isamdbf.c - the xBase ISAM of Jet (phase 28): dBASE III / IV / 5 (Jet 4.0) and FoxPro 2.x / 3.0 (Jet 3.5).
 * A folder is the database, each .dbf in it a table; its memo file (.dbt / .fpt), its .inf (the indexes Jet keeps:
 * NDX=, MDX=, UIDX=, PRIMARY=) and the index files (isamidx.c). As VB6 shows it (VB-TESTS/DEV-28 i1): the names of
 * tables (dBASE: as the file has them; FoxPro: Title Case) and fields in capitals, numbers N 20,5 (dBASE IV / 5) or
 * 19,5 (dBASE III) read as Double, the text in the OEM code page, a deleted row marked "*" and kept, the date
 * without its time.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include "vbos.h"
#include "isam.h"
#include "isamdbf.h"
#include <ctype.h>
#include <time.h>
#ifndef _WIN32
#include <strings.h>
#endif

enum { dbBoolean = 1, dbByte = 2, dbInteger = 3, dbLong = 4, dbCurrency = 5, dbSingle = 6, dbDouble = 7, dbDate = 8,
       dbBinary = 9, dbText = 10, dbLongBinary = 11, dbMemo = 12 };

static int fox(isrc *s) { return s->ver >= 20; }
static int vfp(isrc *s) { return s->ver >= 30; }

/* ---------------------------------------------------------------- files */
static unsigned char *load(const char *path, long *n)
{
    FILE *f = vbos_fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *b = malloc((size_t)sz + 1);
    long k = (long)fread(b, 1, (size_t)sz, f);
    fclose(f);
    *n = k;
    return b;
}
static int save(const char *path, const unsigned char *b, long n)
{
    FILE *f = vbos_fopen(path, "wb");
    if (!f) return -1;
    size_t w = fwrite(b, 1, (size_t)n, f);
    int r = fclose(f);
    return w == (size_t)n && !r ? 0 : -1;
}
static int find_file(isrc *s, const char *want, char *out, int cap)
{
    vbos_dir *d = vbos_opendir(s->path);
    if (!d) return 0;
    int found = 0, isdir;
    const char *n;
    while ((n = vbos_readdir(d, &isdir)) != 0)
        if (!isdir && !strcasecmp(n, want)) { snprintf(out, (size_t)cap, "%s", n); found = 1; break; }
    vbos_closedir(d);
    return found;
}
static void strip_ext(const char *f, char *out, int cap)
{
    snprintf(out, (size_t)cap, "%.*s", cap > 0 ? cap - 1 : 0, f);
    char *d = strrchr(out, '.');
    if (d) *d = 0;
}
/* the name Jet gives the table of a file: as the file has it (Jet 3.5: as its list has it) */
/* Jet 3.5 keeps a list of the tables of the folder (isrc.fmt): those it found, each put before the ones before it
 * (the reverse of the folder's order), and those made since, first, by the names they were made with, cut to 8
 * letters (VB6 oracle DEV-28 i4: [Copy1] [T2] [Long Nam] [People]; i5, a folder opened: [EXP] [PEOPLE] ...) */
typedef struct jcat { char **names; int n; int read; } jcat;
static jcat *cat_of(isrc *s) { if (!s->fmt) s->fmt = calloc(1, sizeof(jcat)); return s->fmt; }
static void cat_put(jcat *c, const char *name, int front)
{
    for (int i = 0; i < c->n; i++) if (!strcasecmp(c->names[i], name)) return;
    c->names = realloc(c->names, sizeof(char *) * (size_t)(c->n + 1));
    if (front) { memmove(c->names + 1, c->names, sizeof(char *) * (size_t)c->n); c->names[0] = strdup(name); }
    else c->names[c->n] = strdup(name);
    c->n++;
}
static void cat_remove(jcat *c, const char *name)
{
    for (int i = 0; i < c->n; i++) if (!strcasecmp(c->names[i], name)) {
        free(c->names[i]);
        memmove(c->names + i, c->names + i + 1, sizeof(char *) * (size_t)(c->n - i - 1));
        c->n--;
        return;
    }
}
static void dbf_src_free(isrc *s)
{
    jcat *c = s->fmt;
    if (!c) return;
    for (int i = 0; i < c->n; i++) free(c->names[i]);
    free(c->names); free(c);
    s->fmt = 0;
}
static int dbf_tables(isrc *s, char ***names);
static void table_shown(isrc *s, const char *file, char *out, int cap)
{
    strip_ext(file, out, cap);
    if (s->jet35 && !s->fmt) {                  /* (its list: the folder read first) */
        char **tn = 0; int k = dbf_tables(s, &tn);
        for (int i = 0; i < k; i++) free(tn[i]);
        free(tn);
    }
    if (!s->jet35 || !s->fmt) return;
    jcat *c = s->fmt;
    for (int i = 0; i < c->n; i++) if (!strcasecmp(c->names[i], out)) { snprintf(out, (size_t)cap, "%s", c->names[i]); return; }
}

/* the tables (isam_tables sorts them by name; Jet 3.5: the order of its list, jcat) */
static int dbf_tables(isrc *s, char ***names)
{
    vbos_dir *d = vbos_opendir(s->path);
    if (!d) return 0;
    int n = 0, isdir;
    const char *f;
    char **l = 0;
    while ((f = vbos_readdir(d, &isdir)) != 0) {
        const char *e = strrchr(f, '.');
        if (isdir || !e || strcasecmp(e, ".dbf")) continue;
        char nm[1024];
        strip_ext(f, nm, sizeof nm);
        l = realloc(l, sizeof(char *) * (size_t)(n + 1));
        l[n++] = strdup(nm);
    }
    vbos_closedir(d);
    if (s->jet35) {
        jcat *c = cat_of(s);
        for (int i = 0; i < n; i++) cat_put(c, l[i], 1);         /* (new to it: before the others) */
        for (int i = 0; i < c->n; i++) {                        /* (gone from the folder: out) */
            int there = 0;
            for (int j = 0; j < n && !there; j++) there = !strcasecmp(l[j], c->names[i]);
            if (!there) { cat_remove(c, c->names[i]); i--; }
        }
        for (int i = 0; i < n; i++) free(l[i]);
        free(l);
        *names = c->n ? malloc(sizeof(char *) * (size_t)c->n) : 0;
        for (int i = 0; i < c->n; i++) (*names)[i] = strdup(c->names[i]);
        return c->n;
    }
    *names = l;
    return n;
}
/* the .dbf of a table name ("People", "PEOPLE", "people.dbf", "Long Name Table": LONG NAM.DBF) */
static int dbf_file(isrc *s, const char *name, char *out, int cap)
{
    char want[1100];
    const char *e = strrchr(name, '.');
    const char *h = strrchr(name, '#');
    if (e && !strcasecmp(e, ".dbf")) snprintf(want, sizeof want, "%s", name);
    else if (h && !strcasecmp(h, "#dbf")) snprintf(want, sizeof want, "%.*s.dbf", (int)(h - name), name);
    else {
        snprintf(want, sizeof want, "%s.dbf", name);
        if (find_file(s, want, out, cap)) return 1;
        char b[16]; int k = 0;
        for (const char *p = name; *p && k < 8; p++) b[k++] = *p;
        b[k] = 0;
        snprintf(want, sizeof want, "%s.dbf", b);
    }
    return find_file(s, want, out, cap);
}
static int dbf_table_name(isrc *s, const char *given, char *out, int cap)
{
    char f[1024];
    if (!dbf_file(s, given, f, sizeof f)) return 0;
    table_shown(s, f, out, cap);
    return 1;
}

/* ---------------------------------------------------------------- the code page of a .dbf (its language driver) */
static int ldid_cp(int ld)
{
    switch (ld) {
    case 0x01: return 437; case 0x02: return 850; case 0x03: return 1252;
    case 0x08: case 0x09: case 0x0A: case 0x0B: case 0x0D: case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12:
    case 0x14: case 0x15: case 0x16: case 0x17: case 0x18: case 0x19: case 0x1A: case 0x1B: return 850;
    case 0x1F: case 0x22: case 0x23: case 0x40: case 0x64: return 852;
    case 0x26: case 0x65: return 866;
    case 0x6A: case 0x86: return 737;
    case 0x6B: case 0x87: return 857;
    case 0x57: case 0x58: case 0x59: return 1252;
    case 0xC8: return 1250; case 0xC9: return 1251; case 0xCA: return 1254; case 0xCB: return 1253;
    case 0x7B: return 932; case 0x7A: return 936; case 0x79: return 949; case 0x78: return 950;
    }
    return 0;
}

/* ---------------------------------------------------------------- numbers of the files */
static long le32(const unsigned char *p) { return (long)(int)(p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned)p[3] << 24)); }
static int le16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static long be32(const unsigned char *p) { return (long)(int)(((unsigned)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]); }
static int be16(const unsigned char *p) { return (p[0] << 8) | p[1]; }
static void put32(unsigned char *p, long v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static void put16(unsigned char *p, int v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void putbe32(unsigned char *p, long v) { p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v; }

static double ymd_days(int y, int m, int d)
{
    long yy = y, mm = m;
    yy -= mm <= 2;
    long era = (yy >= 0 ? yy : yy - 399) / 400;
    long yoe = yy - era * 400;
    long doy = (153 * (mm + (mm > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (double)(era * 146097 + doe - 719468 + 25569);
}
static void days_ymd(double v, int *y, int *m, int *d)
{
    long z = (long)floor(v);
    z -= 25569; z += 719468;
    long era = (z >= 0 ? z : z - 146096) / 146097;
    long doe = z - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long yy = yoe + era * 400;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long mp = (5 * doy + 2) / 153;
    *d = (int)(doy - (153 * mp + 2) / 5 + 1);
    *m = (int)(mp < 10 ? mp + 3 : mp - 9);
    *y = (int)(yy + (*m <= 2));
}

/* ---------------------------------------------------------------- memo files */
static unsigned char *memo_get(dbffile *df, long blk, int *n)
{
    *n = 0;
    if (!df->mem || blk <= 0) return 0;
    long off = blk * (long)df->mblock;
    if (off >= df->mlen) return 0;
    const unsigned char *p = df->mem + off;
    long left = df->mlen - off;
    if (df->memo == M_FPT) {
        if (left < 8) return 0;
        long len = be32(p + 4);
        if (len < 0 || len > left - 8) len = left - 8;
        unsigned char *r = malloc((size_t)len + 1); memcpy(r, p + 8, (size_t)len); *n = (int)len;
        return r;
    }
    if (left >= 8 && p[0] == 0xFF && p[1] == 0xFF && p[2] == 0x08 && p[3] == 0x00) {     /* dBASE IV */
        long len = le32(p + 4) - 8;
        if (len < 0 || len > left - 8) len = left - 8;
        unsigned char *r = malloc((size_t)len + 1); memcpy(r, p + 8, (size_t)len); *n = (int)len;
        return r;
    }
    long k = 0;                                 /* dBASE III: up to 0x1A */
    while (k < left && p[k] != 0x1A) k++;
    unsigned char *r = malloc((size_t)k + 1); memcpy(r, p, (size_t)k); *n = (int)k;
    return r;
}
static long memo_put(dbffile *df, const char *data, int n, int binary)
{
    int bl;
    unsigned char *b;
    if (binary) { b = malloc((size_t)n + 1); memcpy(b, data, (size_t)n); bl = n; }
    else b = isam_encode(df->cp, data, n, &bl);
    if (!df->mem) {
        df->mlen = 512;
        df->mem = calloc(1, 512);
        if (df->memo == M_FPT) { putbe32(df->mem, 512 / df->mblock); df->mem[6] = (unsigned char)(df->mblock >> 8); df->mem[7] = (unsigned char)df->mblock; }
        else if (df->memo == M_DBT4) { put32(df->mem, 1); df->mem[18] = 0x02; df->mem[19] = 0x01; put16(df->mem + 20, df->mblock); }
        else put32(df->mem, 1);
    }
    long next = df->memo == M_FPT ? be32(df->mem) : le32(df->mem);
    long minnext = (df->mlen + df->mblock - 1) / df->mblock;
    if (next < minnext) next = minnext;
    long off = next * df->mblock;
    long body = df->memo == M_DBT3 ? bl + 2 : bl + 8;
    long blocks = (body + df->mblock - 1) / df->mblock;
    if (blocks < 1) blocks = 1;
    long end = off + blocks * df->mblock;
    df->mem = realloc(df->mem, (size_t)end);
    if (end > df->mlen) memset(df->mem + df->mlen, 0, (size_t)(end - df->mlen));
    unsigned char *p = df->mem + off;
    if (df->memo == M_FPT) { putbe32(p, binary ? 0 : 1); putbe32(p + 4, bl); memcpy(p + 8, b, (size_t)bl); }
    else if (df->memo == M_DBT4) { p[0] = 0xFF; p[1] = 0xFF; p[2] = 0x08; p[3] = 0x00; put32(p + 4, bl + 8); memcpy(p + 8, b, (size_t)bl); }
    else { memcpy(p, b, (size_t)bl); p[bl] = 0x1A; p[bl + 1] = 0x1A; }
    free(b);
    df->mlen = off + body;                      /* (the file ends with the text, as Jet leaves it) */
    long nfree = off / df->mblock + blocks;
    if (df->memo == M_FPT) putbe32(df->mem, nfree); else put32(df->mem, nfree);
    df->mdirty = 1;
    return next;
}

/* ---------------------------------------------------------------- fields */
static void field_value(isrc *s, dbffile *df, icol *c, const unsigned char *rec, ival *v)
{
    memset(v, 0, sizeof *v);
    const unsigned char *p = rec + c->off;
    int w = c->width;
    char buf[400];
    switch (c->ft) {
    case 'C': {
        int n = w;
        while (n > 0 && (p[n - 1] == ' ' || p[n - 1] == 0)) n--;
        if (!n) return;                         /* (blank: Null) */
        int k;
        char *u = isam_decode(df->cp, p, n, &k);
        isam_oem35(s, df->cp, u, &k);
        v->k = IV_TEXT; v->s = u; v->n = k;
        return;
    }
    case 'N': case 'F': {
        int a = 0, b = w;
        while (a < b && p[a] == ' ') a++;
        while (b > a && (p[b - 1] == ' ' || p[b - 1] == 0)) b--;
        if (a >= b || b - a > 390) return;
        memcpy(buf, p + a, (size_t)(b - a)); buf[b - a] = 0;
        if (buf[0] == '*') return;
        char *e;
        double d = strtod(buf, &e);
        if (e == buf) return;
        v->k = IV_DBL; v->d = d;
        return;
    }
    case 'D': {
        if (w < 8) return;
        int y = 0, m = 0, d = 0;
        for (int i = 0; i < 4; i++) { if (!isdigit(p[i])) return; y = y * 10 + p[i] - '0'; }
        for (int i = 4; i < 6; i++) { if (!isdigit(p[i])) return; m = m * 10 + p[i] - '0'; }
        for (int i = 6; i < 8; i++) { if (!isdigit(p[i])) return; d = d * 10 + p[i] - '0'; }
        if (!y || m < 1 || m > 12 || d < 1 || d > 31) return;
        v->k = IV_DATE; v->d = ymd_days(y, m, d);
        return;
    }
    case 'L': {
        int ch = p[0];
        if (ch == 'T' || ch == 't' || ch == 'Y' || ch == 'y') { v->k = IV_BOOL; v->i = 1; return; }
        if (ch == 'F' || ch == 'f' || ch == 'N' || ch == 'n') { v->k = IV_BOOL; v->i = 0; return; }
        if (!fox(s) && !s->jet35) { v->k = IV_BOOL; v->i = 0; }     /* (Jet 4: a blank logical reads False; Jet 3.5: Null) */
        return;
    }
    case 'M': case 'G': case 'P': {
        long blk = 0;
        if (w == 4) blk = le32(p);
        else {
            int a = 0;
            while (a < w && p[a] == ' ') a++;
            if (a >= w) return;
            for (int i = a; i < w && isdigit(p[i]); i++) blk = blk * 10 + (p[i] - '0');
        }
        int n;
        unsigned char *m = memo_get(df, blk, &n);
        if (!m) return;
        if (c->type == dbMemo) { int k; char *u = isam_decode(df->cp, m, n, &k); free(m); isam_oem35(s, df->cp, u, &k); v->k = IV_TEXT; v->s = u; v->n = k; }
        else { v->k = IV_BIN; v->s = (char *)m; v->n = n; }
        return;
    }
    case 'I': v->k = IV_INT; v->i = le32(p); return;
    case 'Y': { long long x = 0; for (int i = 7; i >= 0; i--) x = (x << 8) | p[i]; v->k = IV_CY; v->i = x; return; }
    case 'B': { double d; memcpy(&d, p, 8); v->k = IV_DBL; v->d = d; return; }
    case 'T': {
        long jd = le32(p), ms = le32(p + 4);
        if (!jd && !ms) return;
        v->k = IV_DATE; v->d = (double)(jd - 2415019) + ms / 86400000.0;
        return;
    }
    }
}
/* the type Jet gives a field (dBASE: Jet 4.0; FoxPro: Jet 3.5) */
static void field_type(icol *c)
{
    switch (c->ft) {
    case 'C': c->type = dbText; c->size = c->width; break;
    case 'N': case 'F': case 'B': c->type = dbDouble; c->size = 8; break;
    case 'D': case 'T': c->type = dbDate; c->size = 8; break;
    case 'L': c->type = dbBoolean; c->size = 1; break;
    case 'M': c->type = dbMemo; c->size = 0; break;
    case 'G': case 'P': c->type = dbLongBinary; c->size = 0; break;
    case 'I': c->type = dbLong; c->size = 4; break;
    case 'Y': c->type = dbCurrency; c->size = 8; break;
    default: c->type = dbText; c->size = c->width; break;
    }
    c->attrs = c->type == dbText || c->type == dbMemo || c->type == dbLongBinary ? 2 : 1;
}

static void put_field(isrc *s, dbffile *df, icol *c, unsigned char *rec, const ival *v)
{
    unsigned char *p = rec + c->off;
    int w = c->width;
    char buf[512];
    switch (c->ft) {
    case 'C': {
        memset(p, ' ', (size_t)w);
        if (v->k == IV_NULL) return;
        char *t = malloc((size_t)(v->k == IV_TEXT ? v->n : 0) + 256);
        if (v->k == IV_TEXT) { memcpy(t, v->s, (size_t)v->n); t[v->n] = 0; } else isam_cstr(v, t, 256);
        int bl;
        unsigned char *b = isam_encode(df->cp, t, -1, &bl);
        memcpy(p, b, (size_t)(bl < w ? bl : w));
        free(b); free(t);
        return;
    }
    case 'N': case 'F': {
        memset(p, ' ', (size_t)w);
        if (v->k == IV_NULL) return;
        double d = v->k == IV_CY ? v->i / 10000.0 : v->k == IV_DBL || v->k == IV_DATE ? v->d : v->k == IV_TEXT ? atof(v->s) : (double)v->i;
        int n = snprintf(buf, sizeof buf, "%*.*f", w, c->dec, d);
        if (n > w) { memset(p, '*', (size_t)w); return; }
        memcpy(p, buf, (size_t)w);
        return;
    }
    case 'D': {
        memset(p, ' ', (size_t)w);
        if (v->k == IV_NULL) return;
        double d = v->k == IV_DATE || v->k == IV_DBL ? v->d : (double)v->i;
        int y, m, dd; days_ymd(d, &y, &m, &dd);
        snprintf(buf, sizeof buf, "%04d%02d%02d", y, m, dd);
        memcpy(p, buf, 8);
        return;
    }
    case 'L':
        if (v->k == IV_NULL) { p[0] = ' '; return; }
        p[0] = (v->k == IV_DBL ? v->d != 0 : v->k == IV_TEXT ? (v->n && (v->s[0] == 'T' || v->s[0] == 't' || v->s[0] == '-' || atoi(v->s))) : v->i != 0) ? 'T' : 'F';
        return;
    case 'M': case 'G': case 'P': {
        if (v->k == IV_NULL) { if (w == 4) memset(p, 0, 4); else memset(p, ' ', (size_t)w); return; }
        long blk;
        if (v->k == IV_BIN) blk = memo_put(df, v->s, v->n, 1);
        else {
            char *t = malloc((size_t)(v->k == IV_TEXT ? v->n : 0) + 256);
            if (v->k == IV_TEXT) { memcpy(t, v->s, (size_t)v->n); t[v->n] = 0; } else isam_cstr(v, t, 256);
            blk = memo_put(df, t, (int)strlen(t), 0);
            free(t);
        }
        if (w == 4) put32(p, blk);
        else { snprintf(buf, sizeof buf, "%0*ld", w, blk); memcpy(p, buf, (size_t)w); }
        return;
    }
    case 'I': put32(p, v->k == IV_NULL ? 0 : v->k == IV_DBL ? (long)llround(v->d) : v->k == IV_CY ? (long)(v->i / 10000) : (long)v->i); return;
    case 'Y': {
        long long x = v->k == IV_CY ? v->i : v->k == IV_DBL ? llround(v->d * 10000.0) : v->i * 10000;
        if (v->k == IV_NULL) x = 0;
        for (int i = 0; i < 8; i++) { p[i] = (unsigned char)(x & 0xFF); x >>= 8; }
        return;
    }
    case 'B': { double d = v->k == IV_NULL ? 0 : v->k == IV_CY ? v->i / 10000.0 : v->k == IV_DBL || v->k == IV_DATE ? v->d : (double)v->i; memcpy(p, &d, 8); return; }
    case 'T': {
        if (v->k == IV_NULL) { memset(p, 0, 8); return; }
        double d = v->k == IV_DATE || v->k == IV_DBL ? v->d : (double)v->i;
        double ip = floor(d);
        put32(p, (long)ip + 2415019);
        put32(p + 4, (long)llround((d - ip) * 86400000.0));
        return;
    }
    }
    memset(p, ' ', (size_t)w);
}

/* ---------------------------------------------------------------- .inf */
typedef struct infd { char **k, **v; int n; } infd;
static void inf_free(infd *f) { for (int i = 0; i < f->n; i++) { free(f->k[i]); free(f->v[i]); } free(f->k); free(f->v); memset(f, 0, sizeof *f); }
static void inf_read(const char *path, infd *f)
{
    memset(f, 0, sizeof *f);
    long n;
    unsigned char *b = load(path, &n);
    if (!b) return;
    b[n] = 0;
    char *save_ = 0;
    for (char *ln = strtok_r((char *)b, "\r\n", &save_); ln; ln = strtok_r(0, "\r\n", &save_)) {
        char *eq = strchr(ln, '=');
        if (!eq || *ln == '[') continue;
        *eq = 0;
        f->k = realloc(f->k, sizeof(char *) * (size_t)(f->n + 1));
        f->v = realloc(f->v, sizeof(char *) * (size_t)(f->n + 1));
        f->k[f->n] = strdup(ln); f->v[f->n] = strdup(eq + 1); f->n++;
    }
    free(b);
}

/* the fields of a key expression: NAME, UPPER(NAME), NAME+STR(ID,20,5), DTOS(BORN) ... */
static int expr_fields(itab *t, const char *ex, iidx *x)
{
    x->nf = 0;
    const char *p = ex;
    while (*p && x->nf < 8) {
        while (*p && !isalpha((unsigned char)*p) && *p != '_') p++;
        const char *s0 = p;
        while (*p && (isalnum((unsigned char)*p) || *p == '_')) p++;
        if (p == s0) break;
        char w[64]; int n = (int)(p - s0) < 63 ? (int)(p - s0) : 63;
        memcpy(w, s0, (size_t)n); w[n] = 0;
        for (int c = 0; c < t->ncols; c++)
            if (!strcasecmp(t->cols[c].name, w)) { snprintf(x->flds[x->nf], sizeof x->flds[0], "%s", t->cols[c].name); x->desc[x->nf] = 0; x->nf++; break; }
    }
    return x->nf;
}

/* ---------------------------------------------------------------- reading */
static int dbf_read(isrc *s, const char *name, itab **out, char *msg, int cap)
{
    char f[1024];
    if (!dbf_file(s, name, f, sizeof f))
        return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", name);
    char *path = isam_join(s->path, f);
    long n;
    unsigned char *b = load(path, &n);
    if (!b || n < 32) {
        free(b); free(path);
        return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", f);
    }
    char tn[1024];
    table_shown(s, f, tn, sizeof tn);
    itab *t = isam_tab_new(s, tn, path);
    dbffile *df = calloc(1, sizeof *df);
    t->fmt = df;
    isam_stat(path, &t->sz, &t->mt);
    df->ver = b[0];
    df->nrec = (int)le32(b + 4);
    df->hlen = le16(b + 8);
    df->reclen = le16(b + 10);
    df->flags = b[28];
    df->cp = ldid_cp(b[29]);
    if (!df->cp) df->cp = isam_oem_cp();
    df->vfp = df->ver == 0x30 || df->ver == 0x31 || df->ver == 0x32;
    if (df->hlen > n) df->hlen = (int)n;
    df->hdr = malloc((size_t)df->hlen + 1);
    memcpy(df->hdr, b, (size_t)df->hlen);
    int off = 1;
    for (int p = 32; p + 32 <= df->hlen && b[p] != 0x0D; p += 32) {
        char fn[12]; memcpy(fn, b + p, 11); fn[11] = 0;
        icol *c = isam_add_col(t, fn, 0, 0);
        c->ft = (char)b[p + 11];
        c->width = b[p + 16];
        c->dec = b[p + 17];
        c->off = df->vfp ? (int)le32(b + p + 12) : off;
        off += c->width;
        field_type(c);
    }
    if (df->nrec < 0) df->nrec = 0;
    if (df->reclen > 0 && (long)df->hlen + (long)df->nrec * df->reclen > n) df->nrec = (int)((n - df->hlen) / df->reclen);
    if (df->reclen <= 0) df->nrec = 0;
    df->recs = malloc((size_t)df->nrec * (size_t)(df->reclen > 0 ? df->reclen : 1) + 1);
    if (df->nrec) memcpy(df->recs, b + df->hlen, (size_t)df->nrec * (size_t)df->reclen);
    free(b);
    /* the memo file */
    int hasmemo = 0;
    for (int i = 0; i < t->ncols; i++) if (t->cols[i].ft == 'M' || t->cols[i].ft == 'G' || t->cols[i].ft == 'P') hasmemo = 1;
    char base[1024]; strip_ext(f, base, sizeof base);
    if (hasmemo) {
        char mf[1100], real[1100];
        int isfpt = fox(s) || df->vfp || df->ver == 0xF5;
        snprintf(mf, sizeof mf, "%s.%s", base, isfpt ? "fpt" : "dbt");
        if (!find_file(s, mf, real, sizeof real)) {
            snprintf(mf, sizeof mf, "%s.%s", base, isfpt ? "dbt" : "fpt");
            if (find_file(s, mf, real, sizeof real)) isfpt = !isfpt;
            else snprintf(real, sizeof real, "%s.%s", base, isfpt ? "FPT" : "DBT");
        }
        df->mfile = isam_join(s->path, real);
        df->mem = load(df->mfile, &df->mlen);
        if (isfpt) { df->memo = M_FPT; df->mblock = df->mem && df->mlen >= 8 ? be16(df->mem + 6) : 64; }
        else if (df->ver == 0x8B || df->ver == 0x8E) { df->memo = M_DBT4; df->mblock = df->mem && df->mlen >= 22 ? le16(df->mem + 20) : 512; }
        else { df->memo = M_DBT3; df->mblock = 512; }
        if (df->mblock <= 0) df->mblock = df->memo == M_FPT ? 64 : 512;
    }
    /* the .inf and the indexes */
    char inff[1100], infreal[1100];
    snprintf(inff, sizeof inff, "%s.inf", base);
    if (find_file(s, inff, infreal, sizeof infreal)) {
        df->inf = isam_join(s->path, infreal);
        strip_ext(infreal, df->infname, sizeof df->infname);
        infd in;
        inf_read(df->inf, &in);
        for (int i = 0; i < in.n; i++) {
            if (!strcasecmp(in.k[i], "MEMOFILE")) snprintf(df->infmemo, sizeof df->infmemo, "%s", in.v[i]);
            else if (!strncasecmp(in.k[i], "NDX", 3)) dbf_ndx_load(s, t, df, in.v[i]);
            else if (!strncasecmp(in.k[i], "MDX", 3) || !strncasecmp(in.k[i], "CDX", 3)) snprintf(df->mdx, sizeof df->mdx, "%s", in.v[i]);
        }
        if (df->mdx[0]) dbf_mdx_load(s, t, df, df->mdx);
        for (int i = 0; i < in.n; i++) {
            int u = !strncasecmp(in.k[i], "UIDX", 4), pk = !strcasecmp(in.k[i], "PRIMARY");
            if (!u && !pk) continue;
            for (int k = 0; k < df->nix; k++) if (!strcasecmp(df->ix[k].name, in.v[i])) { if (u) df->ix[k].unique = 1; if (pk) df->ix[k].primary = 1; }
        }
        inf_free(&in);
    }
    for (int i = 0; i < df->nix; i++) {
        dbfix *x = &df->ix[i];
        t->idx = realloc(t->idx, sizeof(iidx) * (size_t)(t->nidx + 1));
        iidx *ii = &t->idx[t->nidx];
        memset(ii, 0, sizeof *ii);
        snprintf(ii->name, sizeof ii->name, "%s", x->name);
        snprintf(ii->expr, sizeof ii->expr, "%s", x->expr);
        ii->unique = x->unique; ii->primary = x->primary;
        if (expr_fields(t, x->expr, ii)) { if (x->desc) ii->desc[0] = 1; t->nidx++; }
    }
    /* the rows: those not deleted */
    for (int r = 0; r < df->nrec; r++) {
        const unsigned char *rec = df->recs + (size_t)r * (size_t)df->reclen;
        if (rec[0] == '*') continue;
        irow *row = isam_add_row(t, r + 1);
        for (int c = 0; c < t->ncols; c++) field_value(s, df, &t->cols[c], rec, &row->v[c]);
    }
    t->nfile = df->nrec;
    t->rodata = vfp(s) && df->nrec > 0;        /* (VB6 oracle DEV-28 i4: the first INSERT, then 3073) */
    *out = t;
    return 0;
}

/* ---------------------------------------------------------------- changes */
/* the row as the record has it now (a date without its time, a number rounded to its decimals, a text cut to its
 * width); a memo as it was given */
static void row_store(itab *t, int rec, ival *v)
{
    dbffile *df = t->fmt;
    int i = isam_row_index(t, rec);
    irow *r = i >= 0 ? &t->rows[i] : isam_add_row(t, rec);
    const unsigned char *rb = df->recs + (size_t)(rec - 1) * (size_t)df->reclen;
    for (int c = 0; c < t->ncols; c++) {
        iv_free(&r->v[c]);
        icol *ic = &t->cols[c];
        int memo = ic->ft == 'M' || ic->ft == 'G' || ic->ft == 'P' || (ic->ft == 'B' && !vfp(t->s));
        if (!memo || v[c].k == IV_NULL) { field_value(t->s, df, ic, rb, &r->v[c]); continue; }
        r->v[c] = v[c];
        if (v[c].k == IV_TEXT || v[c].k == IV_BIN) { r->v[c].s = malloc((size_t)v[c].n + 1); memcpy(r->v[c].s, v[c].s, (size_t)v[c].n); r->v[c].s[v[c].n] = 0; }
    }
}
static int dbf_insert(itab *t, ival *v, int *rec, char *msg, int cap)
{
    (void)msg; (void)cap;
    dbffile *df = t->fmt;
    df->recs = realloc(df->recs, (size_t)(df->nrec + 1) * (size_t)df->reclen + 1);
    unsigned char *r = df->recs + (size_t)df->nrec * (size_t)df->reclen;
    memset(r, ' ', (size_t)df->reclen);
    /* Jet 4 (dBASE): a Recordset's AddNew after its Edit starts as the record it changed (deleted since, or not) -
     * the fields the new one does not give keep its values (VB6 oracle DEV-28 i4, i5; an INSERT, Jet 3.5: Null) */
    const unsigned char *img = isam_from_rs && df->lastimg > 0 && df->lastimg <= df->nrec && !t->s->jet35 && !fox(t->s)
                             ? df->recs + (size_t)(df->lastimg - 1) * (size_t)df->reclen : 0;
    df->lastimg = 0;
    for (int c = 0; c < t->ncols; c++) {
        if (img && (v[c].k == IV_NULL || (v[c].k == IV_BOOL && !v[c].i))) {   /* (a Yes/No not given: False in the copy) */ memcpy(r + t->cols[c].off, img + t->cols[c].off, (size_t)t->cols[c].width); continue; }
        put_field(t->s, df, &t->cols[c], r, &v[c]);
    }
    df->nrec++;
    t->nfile = df->nrec;
    if (vfp(t->s)) t->rodata = 1;
    *rec = df->nrec;
    row_store(t, *rec, v);
    t->dirty = 1;
    return 0;
}
static int dbf_update(itab *t, int rec, ival *v, char *msg, int cap)
{
    dbffile *df = t->fmt;
    if (rec < 1 || rec > df->nrec) return isam_err(msg, cap, 3167, "Record is deleted.");
    unsigned char *r = df->recs + (size_t)(rec - 1) * (size_t)df->reclen;
    if (isam_from_rs) df->lastimg = rec;
    int i = isam_row_index(t, rec);
    for (int c = 0; c < t->ncols; c++) {
        icol *ic = &t->cols[c];
        if ((ic->ft == 'M' || ic->ft == 'G' || ic->ft == 'P') && i >= 0) {      /* (a memo that did not change keeps its block) */
            ival *o = &t->rows[i].v[c];
            if (o->k == v[c].k && o->n == v[c].n && (o->k == IV_NULL || (o->s && v[c].s && !memcmp(o->s, v[c].s, (size_t)o->n)))) continue;
        }
        put_field(t->s, df, ic, r, &v[c]);
    }
    row_store(t, rec, v);
    t->dirty = 1;
    return 0;
}
static int dbf_delete(itab *t, int rec, char *msg, int cap)
{
    dbffile *df = t->fmt;
    if (rec < 1 || rec > df->nrec) return isam_err(msg, cap, 3167, "Record is deleted.");
    df->recs[(size_t)(rec - 1) * (size_t)df->reclen] = '*';
    int i = isam_row_index(t, rec);
    if (i >= 0) {
        for (int c = 0; c < t->ncols; c++) iv_free(&t->rows[i].v[c]);
        free(t->rows[i].v);
        memmove(&t->rows[i], &t->rows[i + 1], sizeof(irow) * (size_t)(t->nrows - i - 1));
        t->nrows--;
    }
    t->dirty = 1;
    return 0;
}
static int dbf_commit(itab *t, char *msg, int cap)
{
    dbffile *df = t->fmt;
    time_t now = time(0); struct tm tm; localtime_r(&now, &tm);
    df->hdr[1] = (unsigned char)tm.tm_year; df->hdr[2] = (unsigned char)(tm.tm_mon + 1); df->hdr[3] = (unsigned char)tm.tm_mday;
    put32(df->hdr + 4, df->nrec);
    long n = df->hlen + (long)df->nrec * df->reclen + 1;
    unsigned char *b = malloc((size_t)n);
    memcpy(b, df->hdr, (size_t)df->hlen);
    if (df->nrec) memcpy(b + df->hlen, df->recs, (size_t)df->nrec * (size_t)df->reclen);
    b[n - 1] = 0x1A;
    int r = save(t->file, b, n);
    free(b);
    if (!r && df->mdirty && df->mfile) { r = save(df->mfile, df->mem, df->mlen); df->mdirty = 0; }
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", t->file);
    if (df->nix) dbf_index_write(t->s, t, df);
    return 0;
}

/* ---------------------------------------------------------------- DDL */
/* the file Jet makes for a new table: 8 characters, in capitals */
static void file_name(const char *name, char *out, int cap)
{
    char b[16]; int k = 0;
    for (const char *p = name; *p && k < 8; p++) b[k++] = (char)toupper((unsigned char)*p);
    b[k] = 0;
    snprintf(out, (size_t)cap, "%s.DBF", b);
}
static void field_of_type(isrc *s, const icol *in, icol *c)
{
    memset(c, 0, sizeof *c);
    int k = 0;
    for (const char *p = in->name; *p && k < 10; p++) c->name[k++] = (char)toupper((unsigned char)*p);
    c->name[k] = 0;
    int fx = fox(s) || s->jet35, v = vfp(s), d3 = s->ver == 3;   /* (Jet 3.5: N 11 / 6 / 4 as FoxPro, VB6 oracle DEV-28 i4) */
    switch (in->type) {
    case dbText: c->ft = 'C'; c->width = in->size > 0 && in->size <= 254 ? in->size : 254; break;
    case dbMemo: c->ft = 'M'; c->width = v ? 4 : 10; break;
    case dbLongBinary: case dbBinary: c->ft = v ? 'G' : 'M'; c->width = v ? 4 : 10; break;
    case dbBoolean: c->ft = 'L'; c->width = 1; break;
    case dbDate: c->ft = v ? 'T' : 'D'; c->width = 8; break;
    case dbLong: if (v) { c->ft = 'I'; c->width = 4; } else if (fx) { c->ft = 'N'; c->width = 11; } else { c->ft = 'N'; c->width = d3 ? 19 : 20; c->dec = 5; } break;
    case dbInteger: if (v) { c->ft = 'I'; c->width = 4; } else if (fx) { c->ft = 'N'; c->width = 6; } else { c->ft = 'N'; c->width = d3 ? 19 : 20; c->dec = 5; } break;
    case dbByte: if (v) { c->ft = 'I'; c->width = 4; } else if (fx) { c->ft = 'N'; c->width = 4; } else { c->ft = 'N'; c->width = d3 ? 19 : 20; c->dec = 5; } break;
    case dbCurrency: if (v) { c->ft = 'Y'; c->width = 8; } else { c->ft = 'N'; c->width = d3 ? 19 : 20; c->dec = 5; } break;
    default: if (v) { c->ft = 'B'; c->width = 8; c->dec = 5; } else { c->ft = 'N'; c->width = d3 ? 19 : 20; c->dec = 5; } break;
    }
    field_type(c);
}
static int write_new(isrc *s, const char *path, icol *cols, int ncols, int hasindex, unsigned char ver_override)
{
    int v = vfp(s);
    int memo = 0;
    for (int i = 0; i < ncols; i++) if (cols[i].ft == 'M' || cols[i].ft == 'G') memo = 1;
    int hlen = 32 + 32 * ncols + 1 + (v ? 263 : 0);
    int reclen = 1;
    for (int i = 0; i < ncols; i++) { cols[i].off = reclen; reclen += cols[i].width; }
    long n = hlen;
    unsigned char *b = calloc(1, (size_t)n + 1);
    b[0] = ver_override ? ver_override : v ? 0x30 : memo ? (fox(s) ? 0xF5 : s->ver == 3 ? 0x83 : 0x8B) : 0x03;
    time_t now = time(0); struct tm tm; localtime_r(&now, &tm);
    b[1] = (unsigned char)tm.tm_year; b[2] = (unsigned char)(tm.tm_mon + 1); b[3] = (unsigned char)tm.tm_mday;
    put32(b + 4, 0); put16(b + 8, hlen); put16(b + 10, reclen);
    b[28] = (unsigned char)((hasindex && s->ver != 3 ? 1 : 0) | (v && memo ? 2 : 0));
    for (int i = 0; i < ncols; i++) {
        unsigned char *p = b + 32 + 32 * i;
        memcpy(p, cols[i].name, strlen(cols[i].name) > 10 ? 10 : strlen(cols[i].name));
        p[11] = (unsigned char)cols[i].ft;
        if (v) put32(p + 12, cols[i].off);
        p[16] = (unsigned char)cols[i].width; p[17] = (unsigned char)cols[i].dec;
    }
    b[32 + 32 * ncols] = 0x0D;
    int r = save(path, b, n);
    free(b);
    return r;
}
static int dbf_create(isrc *s, const char *name, icol *cols, int ncols, iidx *idx, int nidx, char *msg, int cap)
{
    char f[1024], real[1024];
    if (dbf_file(s, name, real, sizeof real)) return isam_err(msg, cap, 3010, "Table '%s' already exists.", name);
    if (vfp(s) && nidx) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
    file_name(name, f, sizeof f);
    icol *dc = calloc((size_t)(ncols ? ncols : 1), sizeof(icol));
    for (int i = 0; i < ncols; i++) field_of_type(s, &cols[i], &dc[i]);
    char *path = isam_join(s->path, f);
    int r = write_new(s, path, dc, ncols, nidx > 0, 0);
    free(path);
    free(dc);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", f);
    if (s->jet35) {                             /* (Jet 3.5: the name it was made with, first) */
        char **tn = 0; int k = dbf_tables(s, &tn);          /* (the folder read first) */
        for (int i = 0; i < k; i++) free(tn[i]);
        free(tn);
        jcat *c = cat_of(s);
        char nm[16]; int q = 0;
        for (const char *p = name; *p && q < 8; p++) nm[q++] = *p;
        nm[q] = 0;
        cat_remove(c, nm);
        cat_put(c, nm, 1);
    }
    if (nidx) {
        itab *t = 0;
        char m2[512];
        int e = dbf_read(s, name, &t, m2, sizeof m2);
        if (e || !t) return isam_err(msg, cap, e ? e : 3011, "%s", m2);
        dbffile *df = t->fmt;
        snprintf(df->infname, sizeof df->infname, "%s", name);
        for (int i = 0; i < nidx && !e; i++) e = dbf_add_index(s, t, df, &idx[i], name, m2, sizeof m2);
        if (!e) e = dbf_index_write(s, t, df);
        isam_tab_free(t);
        if (e) return isam_err(msg, cap, e, "%s", m2);
    }
    return 0;
}
static int dbf_drop(isrc *s, const char *name, char *msg, int cap)
{
    itab *t = 0;
    char m2[512];
    int e = dbf_read(s, name, &t, m2, sizeof m2);
    if (e || !t) return isam_err(msg, cap, 3376, "Table '%s' doesn't exist.", name);
    dbffile *df = t->fmt;
    vbos_remove(t->file);
    if (df->mfile) vbos_remove(df->mfile);
    for (int i = 0; i < df->nix; i++) if (df->ix[i].kind == IXK_NDX) { char *p = isam_join(s->path, df->ix[i].file); vbos_remove(p); free(p); }
    if (df->mdxfile) vbos_remove(df->mdxfile);
    if (df->inf) vbos_remove(df->inf);
    if (s->jet35 && s->fmt) { char nm[1024]; strip_ext(t->file, nm, sizeof nm); const char *b = strrchr(nm, '/'); cat_remove(s->fmt, b ? b + 1 : nm); }
    isam_tab_free(t);
    return 0;
}
static int dbf_index(itab *t, iidx *ix, char *msg, int cap)
{
    dbffile *df = t->fmt;
    if (df->vfp) return isam_err(msg, cap, 3370, "Can't modify the design of table '%s'.  It's in a read-only database.", t->name);
    for (int i = 0; i < ix->nf; i++) if (ix->desc[i] && ix->nf > 1) return isam_err(msg, cap, 3285, "Invalid index definition.");
    for (int i = 0; i < df->nix; i++) if (!strcasecmp(df->ix[i].name, ix->name)) return isam_err(msg, cap, 3284, "Index already exists.");
    int e = dbf_add_index(t->s, t, df, ix, df->infname[0] ? df->infname : ix->given[0] ? ix->given : t->name, msg, cap);
    if (!e) e = dbf_index_write(t->s, t, df);
    return e;
}
static int dbf_drop_index(itab *t, const char *name, char *msg, int cap)
{
    dbffile *df = t->fmt;
    if (df->vfp) return isam_err(msg, cap, 3370, "Can't modify the design of table '%s'.  It's in a read-only database.", t->name);
    for (int i = 0; i < df->nix; i++) if (!strcasecmp(df->ix[i].name, name)) {
        if (df->ix[i].kind == IXK_NDX) { char *p = isam_join(t->s->path, df->ix[i].file); vbos_remove(p); free(p); }
        memmove(&df->ix[i], &df->ix[i + 1], sizeof(dbfix) * (size_t)(df->nix - i - 1));
        df->nix--;
        return dbf_index_write(t->s, t, df);
    }
    return isam_err(msg, cap, 3265, "Item not found in this collection.");
}
static int dbf_add_field(itab *t, icol *c, char *msg, int cap)
{
    dbffile *df = t->fmt;
    if (df->vfp) return isam_err(msg, cap, 3370, "Can't modify the design of table '%s'.  It's in a read-only database.", t->name);
    if (df->nrec > 0) return isam_err(msg, cap, 3282, "Operation not supported on a table that contains data.");
    icol *cols = calloc((size_t)t->ncols + 1, sizeof(icol));
    memcpy(cols, t->cols, sizeof(icol) * (size_t)t->ncols);
    field_of_type(t->s, c, &cols[t->ncols]);
    int memo = 0;
    for (int i = 0; i <= t->ncols; i++) if (cols[i].ft == 'M') memo = 1;
    unsigned char ver = memo && df->ver == 0x03 ? (fox(t->s) ? 0xF5 : t->s->ver == 3 ? 0x83 : 0x8B) : (unsigned char)df->ver;
    int r = write_new(t->s, t->file, cols, t->ncols + 1, df->flags & 1, ver);
    free(cols);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", t->file);
    return 0;
}
static void dbf_tab_free(itab *t)
{
    dbffile *df = t->fmt;
    if (!df) return;
    free(df->hdr); free(df->recs); free(df->mem); free(df->mfile); free(df->inf); free(df->mdxfile);
    free(df->ix);
    free(df);
}

/* (for isamidx.c) */
int dbf_field_value(isrc *s, dbffile *df, icol *c, const unsigned char *rec, ival *v) { field_value(s, df, c, rec, v); return 0; }

const isam_ops isam_dbf_ops = {
    dbf_tables, dbf_read, dbf_insert, dbf_update, dbf_delete, dbf_commit, dbf_create, dbf_drop, dbf_index,
    dbf_drop_index, dbf_add_field, dbf_table_name, dbf_tab_free, dbf_src_free
};
