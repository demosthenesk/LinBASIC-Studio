/* isamwk.c - the Lotus 1-2-3 ISAM of Jet 4.0 (Phase 52): "Lotus WK1;", "Lotus WK3;" (a worksheet file is the
 * database: each sheet "A:" / "t:" and each named range a table; written as Jet writes them) and "Lotus WK4;" (read
 * only). As VB6 + DAO 3.6 show it on Greek Windows 7 (VB-TESTS/DEV-52 lotus, p3):
 *   - a table Jet makes is a named range: WK1 below the last row used (a row between them), WK3 on a sheet of its own;
 *     its types in <file>.INI ([A:A1] Export=[Microsoft JET Created Table]NNN + a code a field: 07 Double, 10 Text,
 *     05 Currency, 08 Date, 01 Yes/No, 12 Memo); every number a Double, text 240 (WK1) / 255 characters;
 *   - rows are added (INSERT, AddNew); UPDATE / Edit 3164, DELETE 3617; DROP TABLE drops the range (the cells; a
 *     formatted one stays as a blank of that format in a WK1);
 *   - WK1: the cells sorted by row, NUMBER records with the format byte (a2 Currency, f2 Date, else ff), LABEL with
 *     ', the bytes 128-255 in the table Jet uses on Greek Windows (isamwk.inc); a new file at OpenDatabase;
 *   - WK3: NUMBER as an 80-bit real, LABEL; the count of saves of its BOF (3, then one a database / statement);
 *   - WK4: OpenDatabase of a file read only; a new one, SELECT ... INTO 3251;
 *   - the worksheets of others (Excel 9.0's x.wk1 / x.wk3 / x.wk4): their sheets and named ranges, the types from the
 *     first 8 rows (text > numbers: Text, a tie: the number; a date format: Date).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include "vbos.h"
#include "isam.h"
#include <ctype.h>
#ifndef _WIN32
#include <strings.h>
#endif
#include "isamwk.inc"

enum { dbBoolean = 1, dbByte = 2, dbInteger = 3, dbLong = 4, dbCurrency = 5, dbSingle = 6, dbDouble = 7, dbDate = 8,
       dbText = 10, dbMemo = 12 };

typedef struct wcell { int sh, col, row; int kind; double num; char *s; unsigned char fmt; } wcell;   /* kind 0 blank, 1 number, 2 label */
typedef struct wrng { char name[17]; int flags, sh, c1, r1, c2, r2; } wrng;
typedef struct wbook {
    int fver;                           /* the file's own: 1 WK1 (0x0406), 0 WKS (0x0404), 3 WK3, 4 WK4 */
    char *path, *ini;
    wcell *c; int nc;
    wrng *rg; int nrg;
    int nsheets, saves, bumped, exists, dirty;   /* dirty: written at the end of the session, as Jet does */
    int dmc, dmr;                       /* WK1: the dimension as the session found it (a DROP does not make it smaller) */
    unsigned char newsh[32];            /* WK3: the sheets this session made (named by their table, as Jet shows them until the end) */
    long long sz, mt;
    unsigned char *fmt3; int nfmt3;     /* WK3 / WK4: the formats of the cells read (sheet, row, col, fmt) x4 */
} wbook;

/* ---------------------------------------------------------------- bytes */
typedef struct bbuf { unsigned char *p; int n, cap; } bbuf;
static void bb_add(bbuf *b, const void *s, int n)
{
    if (b->n + n > b->cap) { b->cap = (b->n + n) * 2 + 256; b->p = realloc(b->p, (size_t)b->cap); }
    memcpy(b->p + b->n, s, (size_t)n); b->n += n;
}
static void bb_u8(bbuf *b, int v) { unsigned char c = (unsigned char)v; bb_add(b, &c, 1); }
static void bb_u16(bbuf *b, int v) { bb_u8(b, v & 0xFF); bb_u8(b, (v >> 8) & 0xFF); }
static void bb_rec(bbuf *b, int op, const bbuf *body) { bb_u16(b, op); bb_u16(b, body->n); bb_add(b, body->p, body->n); }
static int U16(const unsigned char *p) { return p[0] | p[1] << 8; }

/* the 80-bit real of a WK3 NUMBER */
static void ext_put(bbuf *b, double v)
{
    unsigned char e[10] = { 0 };
    if (v != 0 && isfinite(v)) {
        int sign = v < 0, ex;
        double m = frexp(fabs(v), &ex);         /* m in [0.5, 1) */
        unsigned long long mant = (unsigned long long)ldexp(m, 64);
        int exp = ex - 1 + 16383;
        for (int i = 0; i < 8; i++) e[i] = (unsigned char)(mant >> (8 * i));
        e[8] = (unsigned char)(exp & 0xFF); e[9] = (unsigned char)((exp >> 8) & 0x7F) | (sign ? 0x80 : 0);
    }
    bb_add(b, e, 10);
}
static double ext_get(const unsigned char *e)
{
    unsigned long long mant = 0;
    for (int i = 7; i >= 0; i--) mant = mant << 8 | e[i];
    int exp = (e[8] | (e[9] & 0x7F) << 8);
    if (!mant && !exp) return 0;
    double v = ldexp((double)mant, exp - 16383 - 63);
    return e[9] & 0x80 ? -v : v;
}
/* the 2-byte numbers of WK3 / WK4 (SMALLNUM) */
static double small_num(int v)
{
    static const double M[8] = { 5000, 500, 0.05, 0.005, 0.0005, 0.00005, 0.0625, 0.015625 };
    short s = (short)v;
    if (!(v & 1)) return (double)(s >> 1);
    return (double)(s >> 4) * M[(v >> 1) & 7];
}

/* ---------------------------------------------------------------- characters */
static char *text_in(const unsigned char *b, int n, int fver)
{
    vb_wchar *w = malloc(sizeof(vb_wchar) * (size_t)(n + 1));
    int k = 0;
    for (int i = 0; i < n; i++) {
        unsigned c = b[i];
        if (c == 0x01 && fver >= 3 && i + 1 < n) { w[k++] = b[++i]; continue; }   /* (WK3: a control character) */
        if (c < 0x80) { w[k++] = (vb_wchar)c; continue; }
        if (vb_codepage == 1253) {
            if (fver <= 1) { w[k++] = (vb_wchar)WK1_R1253[c - 0x80]; continue; }
            int a = -1;
            for (int j = 0; j < 128; j++) if (WK3_W1253[j] == c && c != 0x3f) { a = 0x80 + j; break; }
            if (a < 0) { w[k++] = '?'; continue; }
            unsigned char ab = (unsigned char)a; vb_wchar u; vb_cp_decode(1253, &ab, 1, &u); w[k++] = u; continue;
        }
        unsigned char ab = (unsigned char)c; vb_wchar u; vb_cp_decode(vb_codepage, &ab, 1, &u); w[k++] = u;
    }
    char *o = malloc((size_t)k * 3 + 1);
    int m = 0;
    for (int i = 0; i < k; i++) {
        unsigned c = w[i];
        if (c < 0x80) o[m++] = (char)c;
        else if (c < 0x800) { o[m++] = (char)(0xC0 | (c >> 6)); o[m++] = (char)(0x80 | (c & 0x3F)); }
        else { o[m++] = (char)(0xE0 | (c >> 12)); o[m++] = (char)(0x80 | ((c >> 6) & 0x3F)); o[m++] = (char)(0x80 | (c & 0x3F)); }
    }
    o[m] = 0;
    free(w);
    return o;
}
static unsigned char *text_out(const char *u8, int fver, int *len)
{
    int n;
    unsigned char *a = isam_encode(vb_codepage, u8, -1, &n);
    for (int i = 0; i < n; i++)
        if (a[i] >= 0x80 && vb_codepage == 1253) a[i] = fver <= 1 ? WK1_W1253[a[i] - 0x80] : WK3_W1253[a[i] - 0x80];
    if (fver >= 3) {                            /* (WK3: a control character after 0x01, as Jet writes it) */
        int c = 0;
        for (int i = 0; i < n; i++) if (a[i] < 0x20) c++;
        if (c) {
            unsigned char *b = malloc((size_t)(n + c) + 1);
            int k = 0;
            for (int i = 0; i < n; i++) { if (a[i] < 0x20) b[k++] = 0x01; b[k++] = a[i]; }
            b[k] = 0;
            free(a); a = b; n = k;
        }
    }
    *len = n;
    return a;
}

/* ---------------------------------------------------------------- the model */
static void wb_free(wbook *w)
{
    if (!w) return;
    for (int i = 0; i < w->nc; i++) free(w->c[i].s);
    free(w->c); free(w->rg); free(w->path); free(w->ini); free(w->fmt3);
    free(w);
}
static wcell *cell_at(wbook *w, int sh, int col, int row)
{
    for (int i = 0; i < w->nc; i++) if (w->c[i].sh == sh && w->c[i].col == col && w->c[i].row == row) return &w->c[i];
    return 0;
}
static wcell *cell_put(wbook *w, int sh, int col, int row)
{
    wcell *c = cell_at(w, sh, col, row);
    if (c) { free(c->s); c->s = 0; return c; }
    w->c = realloc(w->c, sizeof(wcell) * (size_t)(w->nc + 1));
    c = &w->c[w->nc++];
    memset(c, 0, sizeof *c);
    c->sh = sh; c->col = col; c->row = row; c->fmt = 0xff;
    return c;
}
static void cell_del(wbook *w, int i)
{
    free(w->c[i].s);
    memmove(&w->c[i], &w->c[i + 1], sizeof(wcell) * (size_t)(w->nc - i - 1));
    w->nc--;
}
static int cell_cmp(const void *a, const void *b)
{
    const wcell *x = a, *y = b;
    if (x->sh != y->sh) return x->sh - y->sh;
    if (x->row != y->row) return x->row - y->row;
    return x->col - y->col;
}
static int fmt3_of(wbook *w, int sh, int row, int col)
{
    for (int i = 0; i < w->nfmt3; i++) {
        unsigned char *f = w->fmt3 + 4 * i;
        if (f[0] == sh && (f[1] | f[2] << 8) == row && f[3] == col) return -1;   /* (unused) */
    }
    (void)sh; (void)row; (void)col;
    return 0xff;
}

static char *ini_of(const char *path)
{
    char *p = strdup(path);
    char *sl = strrchr(p, '/'), *dot = strrchr(p, '.');
#ifdef _WIN32
    char *bs = strrchr(p, '\\'); if (bs > sl) sl = bs;
#endif
    if (dot && (!sl || dot > sl)) *dot = 0;
    char *r = malloc(strlen(p) + 5);
    sprintf(r, "%s.INI", p);
    free(p);
#ifndef _WIN32
    /* (an INI of another case: the one there) */
    char *dir = strdup(r), *s2 = strrchr(dir, '/');
    if (s2) {
        *s2 = 0;
        vbos_dir *d = vbos_opendir(*dir ? dir : "/");
        if (d) {
            const char *n; int isd;
            while ((n = vbos_readdir(d, &isd)) != 0) if (!isd && !strcasecmp(n, s2 + 1)) {
                char *t = malloc(strlen(dir) + strlen(n) + 2); sprintf(t, "%s/%s", dir, n); free(r); r = t; break; }
            vbos_closedir(d);
        }
    }
    free(dir);
#endif
    return r;
}

/* the formats of a WK3 / WK4 (0x13 records): (sheet, row) -> the format of each column */
typedef struct frow { int sh, row; unsigned char f[256]; int n; } frow;
static void fmt3_parse(wbook *w, const unsigned char *b, int n, frow **rows, int *nrows)
{
    if (n < 4) return;
    int sh = b[0], typ = b[1], row = U16(b + 2);
    frow fr; memset(&fr, 0, sizeof fr); fr.sh = sh; fr.row = row;
    if (typ == 0) {
        int col = 0;
        for (int i = 4; i + 4 <= n && col < 256;) {
            unsigned char f = b[i]; int rep = 0;
            int flag = b[i + 3] & 0x80;
            i += 4;
            if (flag && i < n) rep = b[i++];
            for (int k = 0; k <= rep && col < 256; k++) fr.f[col++] = f;
        }
        fr.n = col;
    } else if (typ == 2 && n >= 8) {
        int ssh = b[4], srow = U16(b + 6);
        for (int i = 0; i < *nrows; i++) if ((*rows)[i].sh == ssh && (*rows)[i].row == srow) { memcpy(fr.f, (*rows)[i].f, 256); fr.n = (*rows)[i].n; }
    } else return;
    *rows = realloc(*rows, sizeof(frow) * (size_t)(*nrows + 1));
    (*rows)[(*nrows)++] = fr;
    (void)w;
}

/* the last column and row with a value (not the blanks, not the ranges: VB6 oracle DEV-52 lotus) */
static void wb_dims(wbook *w, int *mc, int *mr)
{
    *mc = *mr = 0;
    for (int i = 0; i < w->nc; i++) if (w->c[i].kind) {
        if (w->c[i].col > *mc) *mc = w->c[i].col;
        if (w->c[i].row > *mr) *mr = w->c[i].row;
    }
}
static int wb_read(wbook *w, char *msg, int cap)
{
    long sz = 0;
    FILE *f = vbos_fopen(w->path, "rb");
    if (!f) { w->exists = 0; return 0; }
    fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *d = malloc((size_t)sz + 1);
    long got = (long)fread(d, 1, (size_t)sz, f);
    fclose(f);
    w->exists = 1;
    isam_stat(w->path, &w->sz, &w->mt);
    if (got < 6 || U16(d) != 0) { free(d); return isam_err(msg, cap, 3274, "External table is not in the expected format."); }
    int bl = U16(d + 2);
    if (bl == 2) w->fver = U16(d + 4) == 0x0404 ? 0 : 1;
    else if (bl >= 6) { w->fver = U16(d + 4) == 0x1000 ? 3 : 4; if (bl >= 14) { w->nsheets = d[4 + 10] + 1; w->saves = U16(d + 4 + 12); } }
    else { free(d); return isam_err(msg, cap, 3274, "External table is not in the expected format."); }
    frow *fr = 0; int nfr = 0;
    for (long i = 0; i + 4 <= got;) {
        int op = U16(d + i), n = U16(d + i + 2);
        const unsigned char *b = d + i + 4;
        if (i + 4 + n > got) break;
        i += 4 + n;
        if (op == 0x01) break;                  /* (EOF: what follows is an older file's - Jet does not cut it) */
        if (w->fver <= 1) {
            if ((op >= 0x0c && op <= 0x10) && n >= 5) {
                wcell *c = cell_put(w, 0, U16(b + 1), U16(b + 3));
                c->fmt = b[0];
                if (op == 0x0c) c->kind = 0;
                else if (op == 0x0d && n >= 7) { c->kind = 1; c->num = (short)U16(b + 5); }
                else if ((op == 0x0e || op == 0x10) && n >= 13) { c->kind = 1; double v; memcpy(&v, b + 5, 8); c->num = v; }
                else if (op == 0x0f && n >= 6) {
                    c->kind = 2;
                    int L = n - 5; const unsigned char *s = b + 5;
                    while (L > 0 && s[L - 1] == 0) L--;
                    if (L > 0 && (s[0] == '\'' || s[0] == '"' || s[0] == '^' || s[0] == '\\')) { s++; L--; }
                    c->s = text_in(s, L, w->fver);
                }
            } else if (op == 0x0b && n >= 24) {
                w->rg = realloc(w->rg, sizeof(wrng) * (size_t)(w->nrg + 1));
                wrng *r = &w->rg[w->nrg++]; memset(r, 0, sizeof *r);
                memcpy(r->name, b, 16); r->name[16] = 0;
                r->c1 = U16(b + 16); r->r1 = U16(b + 18); r->c2 = U16(b + 20); r->r2 = U16(b + 22);
            }
        } else {
            if ((op == 0x16 || op == 0x17 || op == 0x18 || op == 0x19) && n >= 4) {
                wcell *c = cell_put(w, b[2], b[3], U16(b));
                if (op == 0x16) {
                    c->kind = 2;
                    int L = n - 4; const unsigned char *s = b + 4;
                    while (L > 0 && s[L - 1] == 0) L--;
                    if (L > 0 && (s[0] == '\'' || s[0] == '"' || s[0] == '^' || s[0] == '\\')) { s++; L--; }
                    c->s = text_in(s, L, w->fver);
                } else if (op == 0x18 && n >= 6) { c->kind = 1; c->num = small_num(U16(b + 4)); }
                else if (n >= 14) { c->kind = 1; c->num = ext_get(b + 4); }
                if (b[2] + 1 > w->nsheets) w->nsheets = b[2] + 1;
            } else if (op == 0x09 && n >= 26) {
                w->rg = realloc(w->rg, sizeof(wrng) * (size_t)(w->nrg + 1));
                wrng *r = &w->rg[w->nrg++]; memset(r, 0, sizeof *r);
                r->flags = U16(b);
                memcpy(r->name, b + 2, 16); r->name[16] = 0;
                r->r1 = U16(b + 18); r->sh = b[20]; r->c1 = b[21]; r->r2 = U16(b + 22); r->c2 = b[25];
            } else if (op == 0x13) fmt3_parse(w, b, n, &fr, &nfr);
        }
    }
    free(d);
    /* the formats of the cells of WK3 / WK4 */
    for (int i = 0; i < nfr; i++)
        for (int k = 0; k < w->nc; k++)
            if (w->c[k].sh == fr[i].sh && w->c[k].row == fr[i].row && w->c[k].col < fr[i].n) w->c[k].fmt = fr[i].f[w->c[k].col];
    free(fr);
    if (!w->nsheets) w->nsheets = 1;
    wb_dims(w, &w->dmc, &w->dmr);
    return 0;
}

static int wb_write(wbook *w, char *msg, int cap);
static wbook *wb_open(isrc *s, const char *path, char *msg, int cap, int *err)
{
    *err = 0;
    wbook *w = s->fmt;
    if (w && strcmp(w->path, path) && w->dirty) { wb_write(w, msg, cap); w->dirty = 0; }   /* (another file of a folder) */
    if (w && !strcmp(w->path, path)) {
        if (w->dirty) return w;                 /* (its changes not yet written: the model is newer than the file) */
        long long sz, mt;
        int ex = isam_stat(path, &sz, &mt) == 0;
        if (ex == w->exists && (!ex || (sz == w->sz && mt == w->mt))) return w;
        int bumped = w->bumped;
        unsigned char nsh[32]; memcpy(nsh, w->newsh, sizeof nsh);
        wb_free(w); s->fmt = 0;
        w = calloc(1, sizeof *w);
        w->bumped = bumped;
        memcpy(w->newsh, nsh, sizeof nsh);
    } else {
        if (w) wb_free(w);
        s->fmt = 0;
        w = calloc(1, sizeof *w);
    }
    w->path = strdup(path);
    w->ini = ini_of(path);
    w->fver = s->ver == 1 ? 1 : s->ver;
    *err = wb_read(w, msg, cap);
    if (*err) { wb_free(w); return 0; }
    s->fmt = w;
    return w;
}

/* ---------------------------------------------------------------- INI */
static char *read_text(const char *p, long *n)
{
    FILE *f = vbos_fopen(p, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = malloc((size_t)sz + 1);
    long k = (long)fread(b, 1, (size_t)sz, f);
    fclose(f);
    b[k] = 0;
    if (n) *n = k;
    return b;
}
static void addr_of(int sh, int col, int row, char *out, int cap)
{
    char cl[8]; int k = 0;
    int c = col;
    char t[8]; int m = 0;
    do { t[m++] = (char)('A' + c % 26); c = c / 26 - 1; } while (c >= 0 && m < 7);
    while (m) cl[k++] = t[--m];
    cl[k] = 0;
    snprintf(out, (size_t)cap, "%c:%s%d", 'A' + sh, cl, row + 1);
}
/* the codes of the INI's section of a range (0 none) */
static int ini_codes(wbook *w, wrng *r, int *codes, int max)
{
    char *t = read_text(w->ini, 0);
    if (!t) return 0;
    char sec[64]; addr_of(r->sh, r->c1, r->r1, sec, sizeof sec);
    int n = 0, in = 0;
    for (char *ln = strtok(t, "\r\n"); ln; ln = strtok(0, "\r\n")) {
        if (*ln == '[') { char *e = strchr(ln, ']'); in = e && (int)(e - ln - 1) == (int)strlen(sec) && !strncasecmp(ln + 1, sec, strlen(sec)); continue; }
        if (!in || strncasecmp(ln, "Export=", 7)) continue;
        const char *p = strstr(ln, "]");
        if (!p) continue;
        p++;
        if (strlen(p) < 3) continue;
        int cnt = (p[0] - '0') * 100 + (p[1] - '0') * 10 + (p[2] - '0');
        p += 3;
        for (int i = 0; i < cnt && i < max && p[0] && p[1]; i++, p += 2) codes[n++] = (p[0] - '0') * 10 + (p[1] - '0');
        break;
    }
    free(t);
    return n;
}
static void ini_set(wbook *w, wrng *r, const int *codes, int n, int remove)
{
    long len = 0;
    char *t = read_text(w->ini, &len);
    char sec[64]; addr_of(r->sh, r->c1, r->r1, sec, sizeof sec);
    bbuf o = { 0 };
    if (t) {
        int skip = 0;
        for (char *ln = t; *ln;) {
            char *e = ln; while (*e && *e != '\n') e++;
            int L = (int)(e - ln) + (*e ? 1 : 0);
            if (*ln == '[') { char *rb = memchr(ln, ']', (size_t)(e - ln)); skip = rb && (int)(rb - ln - 1) == (int)strlen(sec) && !strncasecmp(ln + 1, sec, strlen(sec)); }
            if (!skip) bb_add(&o, ln, L);
            ln += L;
        }
        free(t);
    }
    if (!remove) {
        char line[1200];
        int k = snprintf(line, sizeof line, "[%s]\r\nExport=[Microsoft JET Created Table]%03d", sec, n);
        for (int i = 0; i < n && k < (int)sizeof line - 8; i++) k += snprintf(line + k, sizeof line - (size_t)k, "%02d", codes[i]);
        k += snprintf(line + k, sizeof line - (size_t)k, "\r\n");
        bb_add(&o, line, k);
    }
    if (!o.n && remove) { vbos_remove(w->ini); return; }
    FILE *f = vbos_fopen(w->ini, "wb");
    if (f) { fwrite(o.p, 1, (size_t)o.n, f); fclose(f); }
    free(o.p);
}

/* ---------------------------------------------------------------- writing a file */
static void fmt_runs(bbuf *b, const unsigned char *f, int n)
{
    for (int i = 0; i < n;) {
        int k = i;
        while (k + 1 < n && f[k + 1] == f[i]) k++;
        int rep = k - i;
        bb_u8(b, f[i]); bb_u8(b, 0); bb_u8(b, 0); bb_u8(b, rep ? 0x80 : 0);
        if (rep) bb_u8(b, rep);
        i = k + 1;
    }
}
static int wb_write(wbook *w, char *msg, int cap)
{
    qsort(w->c, (size_t)w->nc, sizeof(wcell), cell_cmp);
    bbuf o = { 0 }, r = { 0 };
    if (w->fver <= 1) {
        bb_u16(&o, 0); bb_u16(&o, 2); bb_u16(&o, w->fver == 0 ? 0x0404 : 0x0406);
        int mc = 0, mr = 0;
        wb_dims(w, &mc, &mr);
        if (w->dmc > mc) mc = w->dmc;
        if (w->dmr > mr) mr = w->dmr;
        bb_u16(&o, 6); bb_u16(&o, 8); bb_u16(&o, 0); bb_u16(&o, 0); bb_u16(&o, mc); bb_u16(&o, mr);
        bb_add(&o, WK1_MID, sizeof WK1_MID);
        for (int i = 0; i < w->nrg; i++) {
            r.n = 0;
            unsigned char nm[16] = { 0 }; memcpy(nm, w->rg[i].name, strlen(w->rg[i].name) < 16 ? strlen(w->rg[i].name) : 15);
            bb_add(&r, nm, 16); bb_u16(&r, w->rg[i].c1); bb_u16(&r, w->rg[i].r1); bb_u16(&r, w->rg[i].c2); bb_u16(&r, w->rg[i].r2);
            bb_rec(&o, 0x0b, &r);
        }
        bb_add(&o, WK1_TAIL, sizeof WK1_TAIL);
        for (int i = 0; i < w->nc; i++) {
            wcell *c = &w->c[i];
            r.n = 0;
            bb_u8(&r, c->fmt); bb_u16(&r, c->col); bb_u16(&r, c->row);
            if (c->kind == 0) { if (c->fmt == 0xff) continue; bb_rec(&o, 0x0c, &r); }
            else if (c->kind == 1) { bb_add(&r, &c->num, 8); bb_rec(&o, 0x0e, &r); }
            else {
                int L; unsigned char *t = text_out(c->s ? c->s : "", w->fver, &L);
                if (L > 240) L = 240;
                bb_u8(&r, '\''); bb_add(&r, t, L); bb_u8(&r, 0);
                free(t);
                bb_rec(&o, 0x0f, &r);
            }
        }
        bb_u16(&o, 1); bb_u16(&o, 0);
    } else {
        unsigned char bof[sizeof WK3_BOF];
        memcpy(bof, WK3_BOF, sizeof bof);
        bof[4 + 10] = (unsigned char)(w->nsheets ? w->nsheets - 1 : 0);
        bof[4 + 12] = (unsigned char)(w->saves & 0xFF); bof[4 + 13] = (unsigned char)(w->saves >> 8);
        bb_add(&o, bof, sizeof bof);
        bb_add(&o, WK3_PRE, sizeof WK3_PRE);
        for (int i = 0; i < w->nrg; i++) {
            r.n = 0;
            unsigned char nm[16] = { 0 }; memcpy(nm, w->rg[i].name, strlen(w->rg[i].name) < 16 ? strlen(w->rg[i].name) : 15);
            bb_u16(&r, w->rg[i].flags); bb_add(&r, nm, 16);
            bb_u16(&r, w->rg[i].r1); bb_u8(&r, w->rg[i].sh); bb_u8(&r, w->rg[i].c1);
            bb_u16(&r, w->rg[i].r2); bb_u8(&r, w->rg[i].sh); bb_u8(&r, w->rg[i].c2);
            bb_rec(&o, 0x09, &r);
        }
        bb_add(&o, WK3_POST, sizeof WK3_POST);
        /* the formats: a row's, or "as that row" (the format records Jet makes: not all of its ways known) */
        unsigned char prev[256]; int pn = -1, psh = -1, prow = -1;
        for (int i = 0; i < w->nc;) {
            int sh = w->c[i].sh, row = w->c[i].row, k = i;
            unsigned char f[256]; memset(f, 0xff, sizeof f); int n = 0;
            for (; k < w->nc && w->c[k].sh == sh && w->c[k].row == row; k++)
                if (w->c[k].col < 256) { f[w->c[k].col] = w->c[k].fmt; if (w->c[k].fmt != 0xff && w->c[k].col + 1 > n) n = w->c[k].col + 1; }
            i = k;
            if (!n) continue;
            r.n = 0;
            if (pn == n && psh == sh && !memcmp(prev, f, (size_t)n)) {
                bb_u8(&r, sh); bb_u8(&r, 2); bb_u16(&r, row); bb_u8(&r, sh); bb_u8(&r, 0); bb_u16(&r, prow);
            } else {
                bb_u8(&r, sh); bb_u8(&r, 0); bb_u16(&r, row);
                fmt_runs(&r, f, n);
            }
            bb_rec(&o, 0x13, &r);
            memcpy(prev, f, 256); pn = n; psh = sh; prow = row;
        }
        for (int i = 0; i < w->nc; i++) {
            wcell *c = &w->c[i];
            if (c->kind == 0) continue;
            r.n = 0;
            bb_u16(&r, c->row); bb_u8(&r, c->sh); bb_u8(&r, c->col);
            if (c->kind == 1) { ext_put(&r, c->num); bb_u16(&r, 0); bb_u16(&r, 0); bb_rec(&o, 0x17, &r); }
            else {
                int L; unsigned char *t = text_out(c->s ? c->s : "", w->fver, &L);
                if (L > 511) L = 511;
                bb_u8(&r, '\''); bb_add(&r, t, L); bb_u8(&r, 0);
                free(t);
                bb_rec(&o, 0x16, &r);
            }
        }
        bb_add(&o, WK3_TRAIL, sizeof WK3_TRAIL);
        bb_u16(&o, 1); bb_u16(&o, 0);
    }
    free(r.p);
    /* (over the file there: Jet does not cut a longer one - the old bytes stay after the EOF record) */
    FILE *f = w->exists ? vbos_fopen(w->path, "r+b") : 0;
    if (!f) f = vbos_fopen(w->path, "wb");
    if (!f) { free(o.p); return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", w->path); }
    size_t wr = fwrite(o.p, 1, (size_t)o.n, f);
    fclose(f);
    free(o.p);
    w->exists = 1;
    isam_stat(w->path, &w->sz, &w->mt);
    return wr ? 0 : isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", w->path);
}
/* a write of this session: WK3 counts its saves (3 for a new file, then one a database opened / a statement) */
static void wb_saved(wbook *w)
{
    if (w->fver < 3) return;
    if (!w->exists) { w->saves = 3; w->bumped = 1; return; }
    if (!w->bumped) { w->saves++; w->bumped = 1; }
}

/* ---------------------------------------------------------------- the ops */
static const char *base_name(const char *path, char *out, int cap)
{
    const char *sl = strrchr(path, '/');
#ifdef _WIN32
    const char *bs = strrchr(path, '\\'); if (bs > sl) sl = bs;
#endif
    snprintf(out, (size_t)cap, "%s", sl ? sl + 1 : path);
    char *dot = strrchr(out, '.');
    if (dot) *dot = 0;
    return out;
}
static int folder_mode(isrc *s) { return vbos_realdir(s->path); }
static char *table_file(isrc *s, const char *name)
{
    if (!folder_mode(s)) return strdup(s->path);
    char f[600];
    snprintf(f, sizeof f, "%s.%s", name, s->ver == 3 ? "WK3" : "WK1");
    return isam_join(s->path, f);
}
static int sheet_named(wbook *w, int sh, char *out, int cap)
{
    if (w->fver <= 1) { char b[300]; base_name(w->path, b, sizeof b); snprintf(out, (size_t)cap, "%s:", b); return 1; }
    /* a sheet after the first with a table of Jet at its A1: the table's name */
    /* (only while the session that made it lasts: read again, a sheet is named by its letter, VB6 oracle DEV-52 rev) */
    for (int i = 0; sh > 0 && sh < 256 && (w->newsh[sh >> 3] & (1 << (sh & 7))) && i < w->nrg; i++)
        if (!w->rg[i].flags && w->rg[i].sh == sh && w->rg[i].c1 == 0 && w->rg[i].r1 == 0) { snprintf(out, (size_t)cap, "%s:", w->rg[i].name); return 1; }
    snprintf(out, (size_t)cap, "%c:", 'A' + sh);
    return 1;
}
/* a named range is a table while its first row has a label (WK1: DROP TABLE leaves the name) */
static int range_live(wbook *w, const wrng *r)
{
    if (r->flags) return 0;
    for (int i = 0; i < w->nc; i++)
        if (w->c[i].sh == r->sh && w->c[i].row == r->r1 && w->c[i].col >= r->c1 && w->c[i].col <= r->c2 && w->c[i].kind == 2) return 1;
    return 0;
}
static int wk_tables(isrc *s, char ***names)
{
    *names = 0;
    if (folder_mode(s)) return 0;
    char msg[300]; int e;
    wbook *w = wb_open(s, s->path, msg, sizeof msg, &e);
    if (!w || !w->exists) return 0;
    int n = 0;
    int nsh = w->fver <= 1 ? 1 : w->nsheets;
    for (int sh = 0; sh < nsh; sh++) {
        int has = 0;
        for (int i = 0; i < w->nc && !has; i++) if (w->c[i].sh == sh && w->c[i].kind) has = 1;
        if (!has) continue;                     /* (an empty sheet is no table) */
        char nm[300]; sheet_named(w, sh, nm, sizeof nm);
        *names = realloc(*names, sizeof(char *) * (size_t)(n + 1));
        (*names)[n++] = strdup(nm);
    }
    for (int i = 0; i < w->nrg; i++) {
        if (!range_live(w, &w->rg[i]) || strchr(w->rg[i].name, '.')) continue;   /* ("X.WK1", a folder's table: not listed, VB6 oracle DEV-52 rev) */
        *names = realloc(*names, sizeof(char *) * (size_t)(n + 1));
        (*names)[n++] = strdup(w->rg[i].name);
    }
    return n;
}
/* the range of a table name: a named range (rg >= 0), a sheet "A:" ("t:"), else -1 */
static int find_table(wbook *w, const char *name, wrng *out)
{
    for (int i = 0; i < w->nrg; i++) if (range_live(w, &w->rg[i]) && !strcasecmp(w->rg[i].name, name)) { *out = w->rg[i]; return i; }
    /* (a table of a folder: its range named as its file, "X.WK1") */
    const char *fn = strrchr(w->path, '/');
#ifdef _WIN32
    { const char *bs = strrchr(w->path, '\\'); if (bs && (!fn || bs > fn)) fn = bs; }
#endif
    fn = fn ? fn + 1 : w->path;
    size_t L = strlen(name);
    if (!strncasecmp(fn, name, L) && fn[L] == '.')
        for (int i = 0; i < w->nrg; i++) if (range_live(w, &w->rg[i]) && !strcasecmp(w->rg[i].name, fn)) { *out = w->rg[i]; return i; }
    int nsh = w->fver <= 1 ? 1 : w->nsheets;
    for (int sh = 0; sh < nsh; sh++) {
        char nm[300]; sheet_named(w, sh, nm, sizeof nm);
        if (strcasecmp(nm, name)) continue;
        memset(out, 0, sizeof *out);
        out->sh = sh; out->c1 = 0; out->r1 = 0; out->c2 = 0; out->r2 = 0;
        int any = 0;
        for (int i = 0; i < w->nc; i++) if (w->c[i].sh == sh && w->c[i].kind) {   /* (not the blanks: VB6 oracle DEV-52 rev) */
            if (w->c[i].col > out->c2) out->c2 = w->c[i].col;
            if (w->c[i].row > out->r2) out->r2 = w->c[i].row;
            any = 1;
        }
        if (!any) continue;
        snprintf(out->name, sizeof out->name, "%.16s", nm);
        return -2;
    }
    return -1;
}
static int wk_table_name(isrc *s, const char *given, char *out, int cap)
{
    if (folder_mode(s)) {
        char *f = table_file(s, given);
        int ex = isam_file_exists(f);
        free(f);
        if (ex) snprintf(out, (size_t)cap, "%s", given);
        return ex;
    }
    char msg[300]; int e;
    wbook *w = wb_open(s, s->path, msg, sizeof msg, &e);
    if (!w || !w->exists) return 0;
    wrng r;
    if (find_table(w, given, &r) == -1) return 0;
    if (find_table(w, given, &r) >= 0) snprintf(out, (size_t)cap, "%s", w->rg[find_table(w, given, &r)].name);
    else snprintf(out, (size_t)cap, "%s", r.name);
    return 1;
}

static void cell_value(wcell *x, int ty, int typed, ival *v)
{
    memset(v, 0, sizeof *v);
    if (!x || !x->kind) return;
    if (x->kind == 2 && typed && ty != dbText && ty != dbMemo) return;  /* (a field of the .INI: a text in it Null, VB6 oracle DEV-52 rev) */
    if (x->kind == 2) { iv_text(v, x->s, -1); return; }    /* (a text in a field of numbers: 3349 when read) */
    switch (ty) {
    case dbText: case dbMemo: { char b[64]; vb_fmt_real(x->num, 15, VB_FMT_LOCALE, b); iv_text(v, b, -1); break; }
    case dbDate: v->k = IV_DATE; v->d = x->num; break;
    case dbCurrency: v->k = IV_CY; v->i = llround(x->num * 10000.0); break;
    case dbBoolean: v->k = IV_BOOL; v->i = x->num != 0; break;
    default: v->k = IV_DBL; v->d = x->num; break;
    }
}
static int is_date_fmt(int f)
{
    f &= 0x7f;
    if ((f >> 4) != 7) return 0;
    int k = f & 0x0f;
    return k == 2 || k == 3 || k == 4 || k == 7 || k == 8 || k == 9 || k == 10;
}
static int is_cur_fmt(int f) { return f != 0xff && ((f & 0x7f) >> 4) == 2; }
typedef struct wtab { int ri; int sh, c1, r1, c2; int rows; int nc; } wtab;   /* nc: the fields typed by the .INI */   /* itab.fmt: where the table is */
static int wk_read(isrc *s, const char *name, itab **out, char *msg, int cap)
{
    *out = 0;
    char *path = table_file(s, name);
    int e;
    wbook *w = wb_open(s, path, msg, cap, &e);
    if (!w) { free(path); return e; }
    wrng r;
    int ri = w->exists ? find_table(w, name, &r) : -1;
    if (ri == -1) {
        free(path);
        return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", name);
    }
    itab *t = isam_tab_new(s, folder_mode(s) ? name : ri >= 0 ? w->rg[ri].name : r.name, path);
    free(path);
    isam_stat(t->file, &t->sz, &t->mt);
    int codes[256], nc = ri >= 0 || (r.c1 == 0 && r.r1 == 0) ? ini_codes(w, &r, codes, 256) : 0;
    int ncols = r.c2 - r.c1 + 1;
    for (int c = 0; c < ncols; c++) {
        wcell *h = cell_at(w, r.sh, r.c1 + c, r.r1);
        char nm[300];
        if (s->hdr && h && h->kind == 2 && h->s && *h->s) snprintf(nm, sizeof nm, "%s", h->s);
        else snprintf(nm, sizeof nm, "F%d", c + 1);
        int type, size;
        if (c < nc) {
            int k = codes[c];
            type = k == 10 ? dbText : k == 12 ? dbMemo : k == 5 ? dbCurrency : k == 8 ? dbDate : k == 1 ? dbBoolean : dbDouble;
        } else {
            /* (the 8 rows: their values, and the formats of numbers and blanks - a currency format a Currency,
               an empty field a Double: VB6 oracle DEV-52 rev) */
            int num = 0, txt = 0, dat = 0, cur = 0, fdat = 0, fcur = 0;
            for (int row = r.r1 + (s->hdr ? 1 : 0), seen = 0; row <= r.r2 && seen < 8; row++, seen++) {
                wcell *x = cell_at(w, r.sh, r.c1 + c, row);
                if (!x) continue;
                if (!x->kind) { if (is_date_fmt(x->fmt)) fdat++; else if (is_cur_fmt(x->fmt)) fcur++; continue; }
                if (x->kind == 2) txt++; else { num++; if (is_date_fmt(x->fmt)) dat++; else if (is_cur_fmt(x->fmt)) cur++; }
            }
            type = txt > num ? dbText : !num && !txt ? (fdat ? dbDate : fcur ? dbCurrency : dbDouble) :
                   dat && dat * 2 >= num ? dbDate : cur && cur * 2 >= num ? dbCurrency : dbDouble;
        }
        size = type == dbText ? (w->fver <= 1 ? 240 : 255) : type == dbMemo ? (w->fver <= 1 ? 480 : 1022) : type == dbBoolean ? 1 : 8;
        icol *ic = isam_add_col(t, nm, type, size);
        ic->attrs = type == dbText || type == dbMemo ? 2 : 1;
        ic->off = r.c1 + c;
    }
    int first = r.r1 + (s->hdr ? 1 : 0);
    for (int row = first; row <= r.r2; row++) {
        irow *ir = isam_add_row(t, row - first + 1);
        for (int c = 0; c < t->ncols; c++) cell_value(cell_at(w, r.sh, t->cols[c].off, row), t->cols[c].type, c < nc, &ir->v[c]);
    }
    wtab *wt = calloc(1, sizeof *wt);
    wt->ri = ri; wt->sh = r.sh; wt->c1 = r.c1; wt->r1 = r.r1; wt->c2 = r.c2; wt->rows = r.r2 - r.r1; wt->nc = nc;
    t->fmt = wt;
    t->noupd = 3164;                            /* (UPDATE, Edit: "Field cannot be updated.") */
    t->nodel = 1;
    if (w->fver == 4 || s->ver == 4) { t->rodata = 1; t->rsro = 1; }
    t->nfile = t->nrows;
    *out = t;
    return 0;
}

static void put_value(wbook *w, int sh, int col, int row, int type, const ival *v)
{
    if (v->k == IV_NULL) return;
    if (type == dbText || type == dbMemo) {
        char b[600];
        const char *s = b;
        if (v->k == IV_TEXT) s = v->s ? v->s : "";
        else isam_cstr(v, b, sizeof b);
        int L = (int)strlen(s);
        while (L > 0 && s[L - 1] == ' ') L--;   /* (the spaces at the end: Jet drops them) */
        if (!L) return;
        if (w->fver <= 1) {                     /* (a WK1 label: 240 characters at most) */
            int n = 0, k = 0;
            while (k < L && n < 240) { unsigned char ch = (unsigned char)s[k]; k += ch < 0x80 ? 1 : ch < 0xE0 ? 2 : ch < 0xF0 ? 3 : 4; n++; }
            L = k;
        }
        wcell *c = cell_put(w, sh, col, row);
        c->kind = 2; c->fmt = 0xff;
        c->s = malloc((size_t)L + 1); memcpy(c->s, s, (size_t)L); c->s[L] = 0;
        return;
    }
    double d;
    switch (v->k) {
    case IV_INT: case IV_BOOL: d = (double)v->i; break;
    case IV_CY: d = (double)v->i / 10000.0; break;
    case IV_DBL: case IV_DATE: d = v->d; break;
    case IV_TEXT: d = atof(v->s ? v->s : "0"); break;
    default: return;
    }
    if (type == dbBoolean) d = d != 0 ? 1 : 0;
    if (type == dbSingle) d = (double)(float)d;
    wcell *c = cell_put(w, sh, col, row);
    c->kind = 1; c->num = d;
    c->fmt = type == dbCurrency ? 0xa2 : type == dbDate ? 0xf2 : 0xff;
}
static int wk_insert(itab *t, ival *v, int *rec, char *msg, int cap)
{
    wtab *wt = t->fmt;
    isrc *s = t->s;
    if (s->ver == 4) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
    int e;
    wbook *w = wb_open(s, t->file, msg, cap, &e);
    if (!w) return e;
    int row = wt->r1 + wt->rows + 1;
    if (wt->ri >= 0)                            /* (a named range with cells below it: Jet does not move them) */
        for (int i = 0; i < w->nc; i++)
            if (w->c[i].sh == wt->sh && w->c[i].row == row && w->c[i].col >= wt->c1 && w->c[i].col <= wt->c2 && w->c[i].kind)
                return isam_err(msg, cap, 3434, "Cannot expand named range.");
    for (int c = 0; c < t->ncols; c++) put_value(w, wt->sh, t->cols[c].off, row, t->cols[c].type, &v[c]);
    wt->rows++;
    if (wt->ri >= 0 && wt->ri < w->nrg) w->rg[wt->ri].r2 = row;
    *rec = wt->rows;
    irow *ir = isam_add_row(t, *rec);           /* (the row as the file keeps it: trimmed, cut ...) */
    for (int c = 0; c < t->ncols; c++) cell_value(cell_at(w, wt->sh, t->cols[c].off, row), t->cols[c].type, c < wt->nc, &ir->v[c]);
    t->dirty = 1;
    return 0;
}
static int wk_update(itab *t, int rec, ival *v, char *msg, int cap)
{
    (void)t; (void)rec; (void)v;
    return isam_err(msg, cap, 3164, "Field cannot be updated.");
}
static int wk_delete(itab *t, int rec, char *msg, int cap)
{
    (void)t; (void)rec;
    return isam_err(msg, cap, 3617, "Deleting data in a linked table is not supported by this ISAM.");
}
static int wk_commit(itab *t, char *msg, int cap)
{
    if (!t->dirty) return 0;
    int e;
    wbook *w = wb_open(t->s, t->file, msg, cap, &e);
    if (!w) return e;
    wb_saved(w);
    w->dirty = 1;                               /* (written at the end of the session: isam_wk_session) */
    return 0;
}

static int ini_code(int type)
{
    switch (type) {
    case dbText: return 10;
    case dbMemo: return 12;
    case dbCurrency: return 5;
    case dbDate: return 8;
    case dbBoolean: return 1;
    }
    return 7;
}
static int wk_create(isrc *s, const char *name, icol *cols, int ncols, iidx *idx, int nidx, char *msg, int cap)
{
    (void)idx; (void)nidx;
    if (s->ver == 4) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
    char *path = table_file(s, name);
    int e;
    wbook *w = wb_open(s, path, msg, cap, &e);
    free(path);
    if (!w) return e;
    wrng r; memset(&r, 0, sizeof r);
    if (w->exists && find_table(w, name, &r) != -1) return isam_err(msg, cap, 3010, "Table '%s' already exists.", name);
    memset(&r, 0, sizeof r);
    snprintf(r.name, sizeof r.name, "%.15s", name);
    if (folder_mode(s) && w->fver <= 1) {      /* (as its file, VB6 oracle DEV-52 lotus) */
        char fn[300]; snprintf(fn, sizeof fn, "%.200s.WK1", name);
        snprintf(r.name, sizeof r.name, "%.15s", fn);
    }
    if (w->fver <= 1) {
        int used = -1;
        for (int i = 0; i < w->nc; i++) if (w->c[i].row > used) used = w->c[i].row;
        for (int i = 0; i < w->nrg; i++) if (w->rg[i].r2 > used) used = w->rg[i].r2;
        r.sh = 0; r.r1 = used < 0 ? 0 : used + 2;
    } else {
        int any = w->nc > 0 || w->nrg > 0;
        r.sh = any ? w->nsheets : 0;
        w->nsheets = r.sh + 1;
        if (r.sh < 256) w->newsh[r.sh >> 3] |= (unsigned char)(1 << (r.sh & 7));
        r.r1 = 0;
    }
    r.c1 = 0; r.c2 = ncols - 1; r.r2 = r.r1;
    for (int c = 0; c < ncols; c++) {
        wcell *x = cell_put(w, r.sh, c, r.r1);
        x->kind = 2; x->fmt = 0xff; x->s = strdup(cols[c].name);
    }
    w->rg = realloc(w->rg, sizeof(wrng) * (size_t)(w->nrg + 1));
    w->rg[w->nrg++] = r;
    int codes[256], n = 0;
    for (int c = 0; c < ncols && c < 256; c++) codes[n++] = ini_code(cols[c].type);
    ini_set(w, &r, codes, n, 0);
    wb_saved(w);
    if (!w->exists) return wb_write(w, msg, cap);   /* (a new file: there now) */
    w->dirty = 1;
    return 0;
}
static int wk_drop(isrc *s, const char *name, char *msg, int cap)
{
    char *path = table_file(s, name);
    int e;
    wbook *w = wb_open(s, path, msg, cap, &e);
    free(path);
    if (!w) return e;
    wrng r;
    int ri = w->exists ? find_table(w, name, &r) : -1;
    if (ri < 0) return isam_err(msg, cap, 3376, "Table '%s' doesn't exist.", name);
    for (int i = w->nc - 1; i >= 0 && w->fver <= 1; i--) {      /* (WK3: the cells stay, the name goes) */
        wcell *c = &w->c[i];
        if (c->sh != r.sh || c->col < r.c1 || c->col > r.c2 || c->row < r.r1 || c->row > r.r2) continue;
        if (c->fmt != 0xff && c->kind == 1) { c->kind = 0; continue; }     /* (its format stays: a blank) */
        if (w->fver > 1 && c->fmt != 0xff) { c->kind = 0; free(c->s); c->s = 0; continue; }
        cell_del(w, i);
    }
    ini_set(w, &r, 0, 0, 1);
    if (w->fver > 1) w->rg[ri].flags = 1;       /* (WK3: the name stays, undefined; WK1: the name stays, its labels gone) */
    wb_saved(w);
    w->dirty = 1;
    return 0;
}
static int wk_idx(itab *t, iidx *ix, char *msg, int cap) { (void)t; (void)ix; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static int wk_didx(itab *t, const char *n, char *msg, int cap) { (void)t; (void)n; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static int wk_fld(itab *t, icol *c, char *msg, int cap) { (void)t; (void)c; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static void wk_tab_free(itab *t) { free(t->fmt); t->fmt = 0; }
static void wk_src_free(isrc *s) { isam_wk_session(s); wb_free(s->fmt); s->fmt = 0; }

/* OpenDatabase: WK1 a new worksheet when there is none (Jet writes it then); WK4 only one there */
int isam_wk_open(isrc *s, char *msg, int cap)
{
    if (vbos_realdir(s->path)) {
        if (s->ver == 1) return 0;               /* (a folder: its worksheets by the tables' names) */
        return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", s->shown);
    }
    int ex = isam_file_exists(s->path);
    if (s->ver == 4) {
        if (!ex) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
        s->rodb = 1;
        return 0;
    }
    if (!ex && s->ver == 1) {
        int e;
        wbook *w = wb_open(s, s->path, msg, cap, &e);
        if (!w) return e;
        return wb_write(w, msg, cap);
    }
    return 0;
}
/* the end of a session of the database (or of a statement of another): WK3 counts its next save */
void isam_wk_session(isrc *s)
{
    wbook *w = s && s->kind == IK_LOTUS ? s->fmt : 0;
    if (!w) return;
    if (w->dirty) { char msg[300]; wb_write(w, msg, sizeof msg); w->dirty = 0; }
    w->bumped = 0;
    memset(w->newsh, 0, sizeof w->newsh);
    wb_dims(w, &w->dmc, &w->dmr);
}

const isam_ops isam_wk_ops = {
    wk_tables, wk_read, wk_insert, wk_update, wk_delete, wk_commit, wk_create, wk_drop, wk_idx,
    wk_didx, wk_fld, wk_table_name, wk_tab_free, wk_src_free, 0
};
