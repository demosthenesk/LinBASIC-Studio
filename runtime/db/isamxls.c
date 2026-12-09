/* isamxls.c - the Excel ISAM of Jet (phase 28): workbooks of Excel 3.0 and 4.0 (BIFF3 / BIFF4, a worksheet in a file of
 * its own), Excel 5.0 / 7.0 (BIFF5, the "Book" stream of a compound file) and Excel 8.0 (BIFF8, "Workbook"), read and
 * written as Jet 4.0's Excel ISAM does it (VB6 oracle VB-TESTS/DEV-28 i1):
 *   - the tables: each worksheet ("Sheet1$"), then each name of a range ("People"); a range of a worksheet by its
 *     address ("Sheet1$A1:C3"); Excel 3.0 / 4.0 have the one worksheet, its tables are names of ranges in it;
 *   - the first row the names of the fields (HDR=No: F1, F2 ...); a field's type: the one Jet wrote in its record of
 *     the table ("[Microsoft JET Created Table]" + the count + the DAO type of each field), or guessed from the first
 *     8 rows (numbers Double, a currency format Currency, a date format Date, TRUE / FALSE Yes/No, text Text 255,
 *     longer than 255 Memo; IMEX=1: a field of mixed values Text); a value not of its field's type: 3349 when read;
 *   - INSERT adds rows below the table (a name grows with it), UPDATE changes cells, DELETE 3617, CREATE INDEX 3251,
 *     CREATE TABLE a new worksheet ("Second Sheet" -> "Second_Sheet") with a name for its range, DROP TABLE empties it.
 * A workbook is read whole and written whole; what LinBASIC does not change (formulas, formats, other records and
 * streams) is written back as it was.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include "vbos.h"
#include "isam.h"
#include <ctype.h>
#include <math.h>
#ifndef _WIN32
#include <strings.h>
#endif

enum { dbBoolean = 1, dbByte = 2, dbInteger = 3, dbLong = 4, dbCurrency = 5, dbSingle = 6, dbDouble = 7, dbDate = 8,
       dbText = 10, dbMemo = 12 };

/* ---------------------------------------------------------------- bytes */
static unsigned u16(const unsigned char *p) { return (unsigned)(p[0] | (p[1] << 8)); }
static unsigned long u32(const unsigned char *p) { return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24); }
static void p16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void p32(unsigned char *p, unsigned long v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }

typedef struct xbuf { unsigned char *p; long n, cap; } xbuf;
static void xb_need(xbuf *b, long k) { if (b->n + k > b->cap) { b->cap = (b->n + k) * 2 + 256; b->p = realloc(b->p, (size_t)b->cap); } }
static void xb_put(xbuf *b, const void *d, long k) { xb_need(b, k); if (k) memcpy(b->p + b->n, d, (size_t)k); b->n += k; }
static void xb_u8(xbuf *b, unsigned v) { unsigned char c = (unsigned char)v; xb_put(b, &c, 1); }
static void xb_u16(xbuf *b, unsigned v) { unsigned char c[2]; p16(c, v); xb_put(b, c, 2); }
static void xb_u32(xbuf *b, unsigned long v) { unsigned char c[4]; p32(c, v); xb_put(b, c, 4); }
static void xb_dbl(xbuf *b, double v) { xb_put(b, &v, 8); }   /* (little-endian hosts) */
static void xb_zero(xbuf *b, long k) { xb_need(b, k); memset(b->p + b->n, 0, (size_t)k); b->n += k; }

/* ---------------------------------------------------------------- the compound file (OLE2) */
typedef struct cfs { char name[64]; unsigned char *d; long n; } cfs;

#define ENDCHAIN 0xFFFFFFFEUL
#define FREESECT 0xFFFFFFFFUL
#define FATSECT 0xFFFFFFFDUL

static int cfb_read(const unsigned char *b, long n, cfs **out, int *nout)
{
    *out = 0; *nout = 0;
    if (n < 512 || memcmp(b, "\xD0\xCF\x11\xE0\xA1\xB1\x1A\xE1", 8)) return -1;
    long ss = 1L << u16(b + 30), mss = 1L << u16(b + 32);
    if (ss < 128 || ss > 65536 || mss < 16) return -1;
    unsigned long nfat = u32(b + 44), dirst = u32(b + 48), cutoff = u32(b + 56), mfst = u32(b + 60), dfst = u32(b + 68);
    unsigned long ndif = u32(b + 72);
    long nsec = (n - ss) / ss + 1;
    /* the FAT: its sectors from the DIFAT */
    unsigned long *fsec = calloc(nfat + 1, sizeof(unsigned long));
    unsigned long k = 0;
    for (int i = 0; i < 109 && k < nfat; i++) fsec[k++] = u32(b + 76 + 4 * i);
    for (unsigned long d = dfst, g = 0; k < nfat && d < (unsigned long)nsec && g < ndif + 1; g++) {
        const unsigned char *s = b + ss + (long)d * ss;
        for (long i = 0; i < ss / 4 - 1 && k < nfat; i++) fsec[k++] = u32(s + 4 * i);
        d = u32(s + ss - 4);
    }
    long nfe = (long)nfat * (ss / 4);
    unsigned long *fat = calloc((size_t)nfe + 1, sizeof(unsigned long));
    for (unsigned long i = 0; i < nfat; i++) {
        if (fsec[i] >= (unsigned long)nsec) continue;
        const unsigned char *s = b + ss + (long)fsec[i] * ss;
        for (long j = 0; j < ss / 4; j++) fat[(long)i * (ss / 4) + j] = u32(s + 4 * j);
    }
    free(fsec);
#define CHAIN(st, buf) do { xbuf *cb_ = (buf); unsigned long c_ = (st); long g_ = 0; \
        while (c_ < (unsigned long)nsec && c_ < (unsigned long)nfe && g_++ < nsec) { \
            long off_ = ss + (long)c_ * ss; if (off_ + ss > n) { xb_zero(cb_, ss); break; } \
            xb_put(cb_, b + off_, ss); c_ = fat[c_]; } } while (0)
    xbuf dir = { 0 };
    CHAIN(dirst, &dir);
    if (dir.n < 128) { free(fat); free(dir.p); return -1; }
    /* the mini stream (the root's) and the mini FAT */
    xbuf mini = { 0 }, mfat = { 0 };
    CHAIN(u32(dir.p + 116), &mini);
    CHAIN(mfst, &mfat);
    long nmf = mfat.n / 4;
    int ne = (int)(dir.n / 128);
    for (int i = 1; i < ne; i++) {
        const unsigned char *e = dir.p + 128L * i;
        if (e[66] != 2) continue;
        int nl = (int)u16(e + 64);
        char nm[64]; int q = 0;
        for (int j = 0; j + 1 < nl - 2 && j < 62 * 2 && q < 63; j += 2) { unsigned c = u16(e + j); nm[q++] = c < 128 ? (char)c : '?'; }
        nm[q] = 0;
        unsigned long st = u32(e + 116), sz = u32(e + 120);
        xbuf d = { 0 };
        if (sz < cutoff) {
            unsigned long c = st; long g = 0;
            while (c < (unsigned long)nmf && g++ < nmf && (long)(c + 1) * mss <= mini.n) { xb_put(&d, mini.p + (long)c * mss, mss); c = u32(mfat.p + 4 * c); }
        } else CHAIN(st, &d);
        if ((unsigned long)d.n < sz) xb_zero(&d, (long)sz - d.n);
        *out = realloc(*out, sizeof(cfs) * (size_t)(*nout + 1));
        cfs *o = &(*out)[(*nout)++];
        snprintf(o->name, sizeof o->name, "%s", nm);
        o->d = d.p; o->n = (long)sz;
    }
#undef CHAIN
    free(fat); free(dir.p); free(mini.p); free(mfat.p);
    return 0;
}

/* the directory as a balanced tree of the names (shorter first, then by their capitals) */
static int cf_cmp(const cfs *a, const cfs *b)
{
    size_t la = strlen(a->name), lb = strlen(b->name);
    if (la != lb) return la < lb ? -1 : 1;
    for (size_t i = 0; i < la; i++) {
        int x = toupper((unsigned char)a->name[i]), y = toupper((unsigned char)b->name[i]);
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}
static int cf_tree(int *ord, int lo, int hi, unsigned long *left, unsigned long *right)
{
    if (lo > hi) return -1;
    int mid = (lo + hi) / 2;
    int l = cf_tree(ord, lo, mid - 1, left, right), r = cf_tree(ord, mid + 1, hi, left, right);
    left[ord[mid]] = l < 0 ? FREESECT : (unsigned long)(ord[l] + 1);
    right[ord[mid]] = r < 0 ? FREESECT : (unsigned long)(ord[r] + 1);
    return mid;
}
static unsigned char *cfb_write(cfs *s, int ns, long *outn)
{
    const long SS = 512, MSS = 64, CUT = 4096;
    /* the small streams in the mini stream, the others in sectors of their own */
    xbuf mini = { 0 };
    unsigned long *mst = calloc((size_t)ns + 1, sizeof(unsigned long)), *bst = calloc((size_t)ns + 1, sizeof(unsigned long));
    xbuf mfat = { 0 };
    for (int i = 0; i < ns; i++) {
        if (s[i].n >= CUT || s[i].n == 0) { mst[i] = s[i].n ? 0 : ENDCHAIN; continue; }
        long k = (s[i].n + MSS - 1) / MSS;
        unsigned long first = (unsigned long)(mini.n / MSS);
        mst[i] = first;
        for (long j = 0; j < k; j++) xb_u32(&mfat, j + 1 < k ? first + (unsigned long)j + 1 : ENDCHAIN);
        xb_put(&mini, s[i].d, s[i].n);
        xb_zero(&mini, k * MSS - s[i].n);
    }
    long ndir = (ns + 1 + 3) / 4;                   /* (4 entries in a sector) */
    long nmf = (mfat.n + SS - 1) / SS, nmini = (mini.n + SS - 1) / SS;
    long nbig = 0;
    for (int i = 0; i < ns; i++) if (s[i].n >= CUT) nbig += (s[i].n + SS - 1) / SS;
    long ndata = ndir + nmf + nmini + nbig;
    long nfat = 1;
    while ((ndata + nfat) > nfat * (SS / 4)) nfat++;
    if (nfat > 109) { free(mst); free(bst); free(mini.p); free(mfat.p); return 0; }   /* (a workbook of 7 MB or more) */
    long total = ndata + nfat;
    unsigned long *fat = malloc(sizeof(unsigned long) * (size_t)(nfat * (SS / 4)));
    for (long i = 0; i < nfat * (SS / 4); i++) fat[i] = FREESECT;
    long at = 0;
#define RUN(count) do { for (long j_ = 0; j_ < (count); j_++) fat[at + j_] = j_ + 1 < (count) ? (unsigned long)(at + j_ + 1) : ENDCHAIN; at += (count); } while (0)
    long dir0 = at; RUN(ndir);
    long mf0 = at; if (nmf) RUN(nmf);
    long mi0 = at; if (nmini) RUN(nmini);
    for (int i = 0; i < ns; i++) if (s[i].n >= CUT) { bst[i] = (unsigned long)at; long k = (s[i].n + SS - 1) / SS; RUN(k); }
    long fat0 = at;
    for (long j = 0; j < nfat; j++) fat[at + j] = FATSECT;
#undef RUN
    xbuf o = { 0 };
    /* the header */
    xb_zero(&o, 512);
    unsigned char *h = o.p;
    memcpy(h, "\xD0\xCF\x11\xE0\xA1\xB1\x1A\xE1", 8);
    p16(h + 24, 0x3E); p16(h + 26, 3); p16(h + 28, 0xFFFE); p16(h + 30, 9); p16(h + 32, 6);
    p32(h + 44, (unsigned long)nfat); p32(h + 48, (unsigned long)dir0); p32(h + 56, (unsigned long)CUT);
    p32(h + 60, nmf ? (unsigned long)mf0 : ENDCHAIN); p32(h + 64, (unsigned long)nmf);
    p32(h + 68, ENDCHAIN); p32(h + 72, 0);
    for (int i = 0; i < 109; i++) p32(h + 76 + 4 * i, i < nfat ? (unsigned long)(fat0 + i) : FREESECT);
    /* the directory */
    int *ord = malloc(sizeof(int) * (size_t)(ns ? ns : 1));
    for (int i = 0; i < ns; i++) ord[i] = i;
    for (int i = 1; i < ns; i++) for (int j = i; j > 0 && cf_cmp(&s[ord[j - 1]], &s[ord[j]]) > 0; j--) { int t = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = t; }
    unsigned long *left = calloc((size_t)ns + 1, sizeof(unsigned long)), *right = calloc((size_t)ns + 1, sizeof(unsigned long));
    int root = cf_tree(ord, 0, ns - 1, left, right);
    long dpos = o.n;
    xb_zero(&o, ndir * SS);
    for (int i = 0; i <= ns; i++) {
        unsigned char *e = o.p + dpos + 128L * i;
        const char *nm = i ? s[i - 1].name : "Root Entry";
        int l = (int)strlen(nm);
        for (int j = 0; j < l && j < 31; j++) p16(e + 2 * j, (unsigned char)nm[j]);
        p16(e + 64, (unsigned)(2 * (l + 1)));
        e[66] = i ? 2 : 5; e[67] = 1;               /* (black) */
        p32(e + 68, i ? left[i - 1] : FREESECT); p32(e + 72, i ? right[i - 1] : FREESECT);
        p32(e + 76, i ? FREESECT : (root < 0 ? FREESECT : (unsigned long)(ord[root] + 1)));
        if (!i) {
            static const unsigned char clsid[16] = { 0x20, 0x08, 0x02, 0, 0, 0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46 };
            memcpy(e + 80, clsid, 16);
            p32(e + 116, nmini ? (unsigned long)mi0 : ENDCHAIN); p32(e + 120, (unsigned long)mini.n);
        } else {
            const cfs *x = &s[i - 1];
            p32(e + 116, x->n >= CUT ? bst[i - 1] : mst[i - 1]); p32(e + 120, (unsigned long)x->n);
        }
    }
    for (int i = ns + 1; i < ndir * 4; i++) {         /* (unused entries) */
        unsigned char *e = o.p + dpos + 128L * i;
        p32(e + 68, FREESECT); p32(e + 72, FREESECT); p32(e + 76, FREESECT);
    }
    /* the mini FAT, the mini stream, the streams, the FAT */
    xb_put(&o, mfat.p, mfat.n);
    if (mfat.n % SS) { long pad = SS - mfat.n % SS; for (long j = 0; j < pad / 4; j++) xb_u32(&o, FREESECT); }
    xb_put(&o, mini.p, mini.n);
    if (mini.n % SS) xb_zero(&o, SS - mini.n % SS);
    for (int i = 0; i < ns; i++) if (s[i].n >= CUT) { xb_put(&o, s[i].d, s[i].n); if (s[i].n % SS) xb_zero(&o, SS - s[i].n % SS); }
    for (long j = 0; j < nfat * (SS / 4); j++) xb_u32(&o, fat[j]);
    (void)total;
    free(fat); free(ord); free(left); free(right); free(mst); free(bst); free(mini.p); free(mfat.p);
    *outn = o.n;
    return o.p;
}

/* ---------------------------------------------------------------- the workbook */
typedef struct xrec { unsigned t; long n; unsigned char *d; } xrec;
typedef struct xcell {
    int r, c, xf;
    ival v;                             /* IV_NULL for a blank cell (a format only) */
    int fml;                            /* a formula: kept as it was (its records in raw), its value in v */
    unsigned char *raw; long nraw;      /* (the FORMULA record and its STRING, as they are in the file) */
    int err;                            /* an error value (#N/A ...): v is Null */
} xcell;
typedef struct xsheet {
    char name[256];                     /* UTF-8 */
    int flags;                          /* BOUNDSHEET: hidden, kind (0 worksheet) */
    xrec *recs; int nrecs;              /* the records of its substream but the cells (and ROW, DBCELL, INDEX) */
    int cellat;                         /* where the cells go among them */
    xcell *cells; int ncells, ccap;
    int *ghost; int nghost;             /* rows without cells that keep their ROW record (Excel 3 / 4: the rows of a
                                         * table Jet dropped, VB6 oracle DEV-28 i6); sorted */
} xsheet;
static void ghost_add(xsheet *s, int r);
typedef struct xname {
    char name[256];
    int flags;                          /* 0x8000: a table Jet dropped (VB6 oracle i1); 0x0020 a built-in name */
    int area, sheet, r0, r1, c0, c1;    /* area: the name is a range of a worksheet */
    xrec raw;                           /* the record as read (a name LinBASIC does not change) */
    int changed;
} xname;
typedef struct xbook {
    int biff;                           /* 3 4 5 8 */
    int cp;                             /* the code page of its 8-bit texts */
    int d1904;
    xrec *glob; int nglob;              /* the records of the workbook globals (BIFF5 / 8) but those LinBASIC writes */
    int nameat;                         /* where the names go among them; the sheets (BOUNDSHEET) before EOF */
    xsheet *sh; int nsh;
    xname *nm; int nnm;
    int *xffmt; int nxf;                /* the number format of each XF */
    int *fmtnum; char **fmtstr; int nfmt;   /* the formats: number -> text */
    int xf_gen, xf_date, xf_cur, xf_head;   /* the XFs LinBASIC gives new cells */
    cfs *other; int nother;             /* the other streams of the compound file */
    char stream[16];                    /* "Workbook" / "Book" */
    long long sz, mt;
    int fresh;                          /* not yet a file */
} xbook;

static void xrec_free(xrec *r) { free(r->d); r->d = 0; r->n = 0; }
static void cell_free(xcell *c) { iv_free(&c->v); free(c->raw); c->raw = 0; }
static void book_free(xbook *b)
{
    if (!b) return;
    for (int i = 0; i < b->nglob; i++) xrec_free(&b->glob[i]);
    free(b->glob);
    for (int i = 0; i < b->nsh; i++) {
        xsheet *s = &b->sh[i];
        for (int j = 0; j < s->nrecs; j++) xrec_free(&s->recs[j]);
        free(s->recs);
        for (int j = 0; j < s->ncells; j++) cell_free(&s->cells[j]);
        free(s->cells);
        free(s->ghost);
    }
    free(b->sh);
    for (int i = 0; i < b->nnm; i++) xrec_free(&b->nm[i].raw);
    free(b->nm);
    free(b->xffmt);
    for (int i = 0; i < b->nfmt; i++) free(b->fmtstr[i]);
    free(b->fmtnum); free(b->fmtstr);
    for (int i = 0; i < b->nother; i++) free(b->other[i].d);
    free(b->other);
    free(b);
}
static void rec_add(xrec **a, int *n, unsigned t, const unsigned char *d, long k)
{
    *a = realloc(*a, sizeof(xrec) * (size_t)(*n + 1));
    xrec *r = &(*a)[(*n)++];
    r->t = t; r->n = k; r->d = k ? malloc((size_t)k) : 0;
    if (k) memcpy(r->d, d, (size_t)k);
}
static void rec_insert(xrec **a, int *n, int at, unsigned t, const unsigned char *d, long k)
{
    rec_add(a, n, t, d, k);
    xrec r = (*a)[*n - 1];
    memmove(*a + at + 1, *a + at, sizeof(xrec) * (size_t)(*n - 1 - at));
    (*a)[at] = r;
}

/* a cell of a sheet (made when make) */
static int cell_cmp(const void *a, const void *b)
{
    const xcell *x = a, *y = b;
    return x->r != y->r ? (x->r < y->r ? -1 : 1) : x->c != y->c ? (x->c < y->c ? -1 : 1) : 0;
}
static xcell *cell_at(xsheet *s, int r, int c, int make)
{
    int lo = 0, hi = s->ncells - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        xcell *x = &s->cells[m];
        int d = x->r != r ? (x->r < r ? -1 : 1) : x->c != c ? (x->c < c ? -1 : 1) : 0;
        if (!d) return x;
        if (d < 0) lo = m + 1; else hi = m - 1;
    }
    if (!make) return 0;
    if (s->ncells == s->ccap) { s->ccap = s->ccap ? s->ccap * 2 : 64; s->cells = realloc(s->cells, sizeof(xcell) * (size_t)s->ccap); }
    memmove(&s->cells[lo + 1], &s->cells[lo], sizeof(xcell) * (size_t)(s->ncells - lo));
    s->ncells++;
    xcell *x = &s->cells[lo];
    memset(x, 0, sizeof *x);
    x->r = r; x->c = c; x->xf = -1;
    return x;
}
/* (while reading: cells come in order, mostly) */
static xcell *cell_add(xsheet *s, int r, int c)
{
    if (s->ncells && cell_cmp(&(xcell){ .r = r, .c = c }, &s->cells[s->ncells - 1]) > 0) {
        if (s->ncells == s->ccap) { s->ccap = s->ccap ? s->ccap * 2 : 64; s->cells = realloc(s->cells, sizeof(xcell) * (size_t)s->ccap); }
        xcell *x = &s->cells[s->ncells++];
        memset(x, 0, sizeof *x);
        x->r = r; x->c = c; x->xf = -1;
        return x;
    }
    xcell *x = cell_at(s, r, c, 1);
    cell_free(x);
    int rr = x->r, cc = x->c;
    memset(x, 0, sizeof *x);
    x->r = rr; x->c = cc; x->xf = -1;
    return x;
}

/* ---------------------------------------------------------------- texts */
/* a string of BIFF8: flags (compressed / unicode, rich, far east) and its characters (cch given), from p; the bytes
 * used in *used; across CONTINUE records the caller joined them (cont: where they break, -1 none) */
static char *str8(const unsigned char *p, long avail, int cch, long *used, const long *cont, int ncont, long base)
{
    if (avail < 1) { *used = avail; return strdup(""); }
    int fl = p[0];
    long k = 1;
    int nrt = 0; long nfe = 0;
    if (fl & 8) { if (k + 2 > avail) { *used = avail; return strdup(""); } nrt = (int)u16(p + k); k += 2; }
    if (fl & 4) { if (k + 4 > avail) { *used = avail; return strdup(""); } nfe = (long)u32(p + k); k += 4; }
    int wide = fl & 1;
    xbuf o = { 0 };
    for (int i = 0; i < cch && k < avail; i++) {
        /* a CONTINUE in the middle of the characters starts with a flags byte of its own */
        for (int j = 0; j < ncont; j++) if (cont[j] == base + k) { wide = p[k] & 1; k++; break; }
        unsigned ch;
        if (wide) { if (k + 2 > avail) break; ch = u16(p + k); k += 2; }
        else { ch = p[k]; k++; }
        if (ch >= 0xD800 && ch < 0xDC00 && k + 2 <= avail && wide) {
            unsigned lo = u16(p + k);
            if (lo >= 0xDC00 && lo < 0xE000) { ch = 0x10000 + ((ch - 0xD800) << 10) + (lo - 0xDC00); k += 2; i++; }
        }
        char u[4]; int m;
        if (ch < 0x80) { u[0] = (char)ch; m = 1; }
        else if (ch < 0x800) { u[0] = (char)(0xC0 | (ch >> 6)); u[1] = (char)(0x80 | (ch & 63)); m = 2; }
        else if (ch < 0x10000) { u[0] = (char)(0xE0 | (ch >> 12)); u[1] = (char)(0x80 | ((ch >> 6) & 63)); u[2] = (char)(0x80 | (ch & 63)); m = 3; }
        else { u[0] = (char)(0xF0 | (ch >> 18)); u[1] = (char)(0x80 | ((ch >> 12) & 63)); u[2] = (char)(0x80 | ((ch >> 6) & 63)); u[3] = (char)(0x80 | (ch & 63)); m = 4; }
        xb_put(&o, u, m);
    }
    k += 4L * nrt + nfe;
    *used = k > avail ? avail : k;
    xb_u8(&o, 0);
    return (char *)o.p;
}
/* UTF-8 -> UTF-16 units (malloc), their count in *n */
static unsigned short *utf16(const char *s, int *n)
{
    int L = (int)strlen(s);
    unsigned short *w = malloc(sizeof(unsigned short) * (size_t)(2 * L + 1));
    int k = 0;
    for (int i = 0; i < L;) {
        unsigned char c = (unsigned char)s[i];
        unsigned ch; int m;
        if (c < 0x80) { ch = c; m = 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < L) { ch = ((c & 31u) << 6) | (s[i + 1] & 63u); m = 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < L) { ch = ((c & 15u) << 12) | ((s[i + 1] & 63u) << 6) | (s[i + 2] & 63u); m = 3; }
        else if ((c & 0xF8) == 0xF0 && i + 3 < L) { ch = ((c & 7u) << 18) | ((s[i + 1] & 63u) << 12) | ((s[i + 2] & 63u) << 6) | (s[i + 3] & 63u); m = 4; }
        else { ch = '?'; m = 1; }
        if (ch >= 0x10000) { ch -= 0x10000; w[k++] = (unsigned short)(0xD800 + (ch >> 10)); w[k++] = (unsigned short)(0xDC00 + (ch & 1023)); }
        else w[k++] = (unsigned short)ch;
        i += m;
    }
    *n = k;
    return w;
}
/* a string of BIFF8 as written: cch (16 bits when len16, else 8), the flags, the characters (compressed when all are
 * below 256) */
static void put_str8(xbuf *o, const char *s, int len16, int maxch)
{
    int n; unsigned short *w = utf16(s, &n);
    if (n > maxch) n = maxch;
    int wide = 0;
    for (int i = 0; i < n; i++) if (w[i] > 255) wide = 1;
    if (len16) xb_u16(o, (unsigned)n); else xb_u8(o, (unsigned)n);
    xb_u8(o, wide ? 1 : 0);
    for (int i = 0; i < n; i++) { if (wide) xb_u16(o, w[i]); else xb_u8(o, w[i]); }
    free(w);
}

/* ---------------------------------------------------------------- number formats */
enum { NF_GEN = 0, NF_DATE, NF_CUR };
/* the kind of a format: a date (d m y h s outside quotes / brackets), a currency (a currency sign), else a number */
static int fmt_kind_str(const char *f)
{
    if (!f || !*f || !strcasecmp(f, "General")) return NF_GEN;
    int q = 0, br = 0, date = 0, cur = 0;
    for (const unsigned char *p = (const unsigned char *)f; *p; p++) {
        if (*p == '"') { q = !q; continue; }
        if (*p == '\\' && p[1]) { if (p[1] == '$') cur = 1; p++; continue; }
        if (*p == '[' && !q) { br = 1; if (p[1] == '$') cur = 1; continue; }
        if (*p == ']' && br) { br = 0; continue; }
        if (q) { if (*p == '$' || *p >= 0x80) cur = 1; continue; }     /* ("€" in quotes) */
        if (br) continue;
        if (*p == '_' || *p == '*') { if (p[1]) p++; continue; }
        int c = tolower(*p);
        if (c == 'd' || c == 'm' || c == 'y' || c == 'h' || c == 's') date = 1;
        if (*p == '$' || *p >= 0x80) cur = 1;
    }
    return date ? NF_DATE : cur ? NF_CUR : NF_GEN;
}
static int fmt_kind(xbook *b, int fmt)
{
    for (int i = 0; i < b->nfmt; i++) if (b->fmtnum[i] == fmt) return fmt_kind_str(b->fmtstr[i]);
    if (b->biff >= 5) {                         /* the built-in formats */
        if (fmt >= 5 && fmt <= 8) return NF_CUR;
        if ((fmt >= 14 && fmt <= 22) || (fmt >= 45 && fmt <= 47)) return NF_DATE;
        if (fmt == 42 || fmt == 44) return NF_CUR;
    }
    return NF_GEN;
}
static int xf_kind(xbook *b, int xf) { return xf >= 0 && xf < b->nxf ? fmt_kind(b, b->xffmt[xf]) : NF_GEN; }

/* ---------------------------------------------------------------- reading */
static double rk_value(unsigned long rk)
{
    double d;
    if (rk & 2) d = (double)((long)rk >> 2);
    else { unsigned long long x = (unsigned long long)(rk & 0xFFFFFFFCUL) << 32; memcpy(&d, &x, 8); }
    return (rk & 1) ? d / 100 : d;
}
static char *str_cp(xbook *b, const unsigned char *p, int n)
{
    int k;
    return isam_decode(b->cp, p, n, &k);
}
/* a cell's value of a record of cells (r, c, xf already there) */
static void cell_num(xcell *x, double d) { x->v.k = IV_DBL; x->v.d = d; }
static void cell_text(xcell *x, char *u) { x->v.k = IV_TEXT; x->v.s = u; x->v.n = (int)strlen(u); }

#define MARK_SHEETS 0x10001u
#define MARK_NAMES 0x10002u
#define MARK_SST 0x10003u

/* the records of a stream, CONTINUE joined to the one before them (their places in cont) */
typedef struct brec { unsigned t; long n; const unsigned char *d; unsigned char *own; long *cont; int ncont; long pos; } brec;
static long next_rec(const unsigned char *w, long n, long at, brec *r)
{
    memset(r, 0, sizeof *r);
    if (at + 4 > n) return -1;
    r->pos = at;
    r->t = u16(w + at); r->n = (long)u16(w + at + 2);
    if (at + 4 + r->n > n) r->n = n - at - 4;
    r->d = w + at + 4;
    long nx = at + 4 + r->n;
    if ((r->t == 0x00FC || r->t == 0x0018 || r->t == 0x0006) && nx + 4 <= n && u16(w + nx) == 0x003C) {
        xbuf j = { 0 };
        xb_put(&j, r->d, r->n);
        while (nx + 4 <= n && u16(w + nx) == 0x003C) {
            long k = (long)u16(w + nx + 2);
            if (nx + 4 + k > n) k = n - nx - 4;
            r->cont = realloc(r->cont, sizeof(long) * (size_t)(r->ncont + 1));
            r->cont[r->ncont++] = j.n;
            xb_put(&j, w + nx + 4, k);
            nx += 4 + k;
        }
        r->own = j.p; r->d = j.p; r->n = j.n;
    }
    return nx;
}
static void brec_free(brec *r) { free(r->own); free(r->cont); }

static void read_cells(xbook *b, xsheet *s, brec *r, char **sst, long nsst, const unsigned char *w, long n, long *atp)
{
    const unsigned char *d = r->d;
    unsigned t = r->t;
    if (r->n < 6 && t != 0x00BD && t != 0x00BE) return;
    int row = (int)u16(d), col = (int)u16(d + 2);
    int biff = b->biff;
    switch (t) {
    case 0x0203: case 0x0003: {                 /* NUMBER (BIFF2: 0x0003) */
        xcell *x = cell_add(s, row, col);
        x->xf = t == 0x0003 ? 15 : (int)u16(d + 4);
        if (r->n >= (t == 0x0003 ? 15 : 14)) { double v; memcpy(&v, d + (t == 0x0003 ? 7 : 6), 8); cell_num(x, v); }
        break; }
    case 0x027E: {                              /* RK */
        xcell *x = cell_add(s, row, col);
        x->xf = (int)u16(d + 4);
        if (r->n >= 10) cell_num(x, rk_value(u32(d + 6)));
        break; }
    case 0x00BD: {                              /* MULRK */
        if (r->n < 6) break;
        int last = (int)u16(d + r->n - 2);
        for (int c = col, k = 4; c <= last && k + 6 <= r->n - 2; c++, k += 6) {
            xcell *x = cell_add(s, row, c);
            x->xf = (int)u16(d + k);
            cell_num(x, rk_value(u32(d + k + 2)));
        }
        break; }
    case 0x0204: case 0x0004: case 0x00D6: {    /* LABEL, RSTRING */
        xcell *x = cell_add(s, row, col);
        x->xf = t == 0x0004 ? 15 : (int)u16(d + 4);
        int off = t == 0x0004 ? 7 : 6;
        if (biff == 8 && t != 0x0004) {
            int cch = r->n >= off + 2 ? (int)u16(d + off) : 0;
            long used;
            cell_text(x, str8(d + off + 2, r->n - off - 2, cch, &used, 0, 0, 0));
        } else {
            int cch = t == 0x0004 ? (r->n > 7 ? d[7] : 0) : (r->n >= off + 2 ? (int)u16(d + off) : 0);
            int st = t == 0x0004 ? 8 : off + 2;
            if (st + cch > r->n) cch = (int)r->n - st;
            if (cch < 0) cch = 0;
            cell_text(x, str_cp(b, d + st, cch));
        }
        if (x->v.n == 0) { iv_free(&x->v); }       /* (an empty text: a blank) */
        break; }
    case 0x00FD: {                              /* LABELSST */
        xcell *x = cell_add(s, row, col);
        x->xf = (int)u16(d + 4);
        long i = r->n >= 10 ? (long)u32(d + 6) : -1;
        if (i >= 0 && i < nsst && sst[i] && *sst[i]) cell_text(x, strdup(sst[i]));
        break; }
    case 0x0205: case 0x0005: {                 /* BOOLERR */
        xcell *x = cell_add(s, row, col);
        x->xf = t == 0x0005 ? 15 : (int)u16(d + 4);
        int o = t == 0x0005 ? 7 : 6;
        if (r->n >= o + 2) {
            if (d[o + 1]) x->err = 1;
            else { x->v.k = IV_BOOL; x->v.i = d[o] != 0; }
        }
        break; }
    case 0x0201: case 0x0001: {                 /* BLANK */
        xcell *x = cell_add(s, row, col);
        x->xf = t == 0x0001 ? 15 : (int)u16(d + 4);
        break; }
    case 0x00BE: {                              /* MULBLANK */
        if (r->n < 6) break;
        int last = (int)u16(d + r->n - 2);
        for (int c = col, k = 4; c <= last && k + 2 <= r->n - 2; c++, k += 2) { xcell *x = cell_add(s, row, c); x->xf = (int)u16(d + k); }
        break; }
    case 0x0006: case 0x0206: case 0x0406: {    /* FORMULA: its value; its records kept */
        xcell *x = cell_add(s, row, col);
        x->xf = (int)u16(d + 4);
        x->fml = 1;
        xbuf raw = { 0 };
        xb_u16(&raw, t); xb_u16(&raw, (unsigned)r->n); xb_put(&raw, r->d, r->n);
        const unsigned char *v = d + 6;
        if (r->n >= 14) {
            if (u16(v + 6) == 0xFFFF) {
                if (v[0] == 1) { x->v.k = IV_BOOL; x->v.i = v[2] != 0; }
                else if (v[0] == 2) x->err = 1;
                else if (v[0] == 0) {               /* a text: the STRING record after it */
                    long at = *atp;
                    brec sr;
                    long nx = next_rec(w, n, at, &sr);
                    while (nx > 0 && sr.t != 0x0207 && sr.t != 0x0007 && (sr.t == 0x04BC || sr.t == 0x0221 || sr.t == 0x0236)) {   /* (SHRFMLA, ARRAY, TABLE) */
                        xb_u16(&raw, sr.t); xb_u16(&raw, (unsigned)sr.n); xb_put(&raw, sr.d, sr.n);
                        brec_free(&sr); at = nx; nx = next_rec(w, n, at, &sr);
                    }
                    if (nx > 0 && (sr.t == 0x0207 || sr.t == 0x0007)) {
                        xb_u16(&raw, sr.t); xb_u16(&raw, (unsigned)sr.n); xb_put(&raw, sr.d, sr.n);
                        if (biff == 8) { long used; int cch = sr.n >= 2 ? (int)u16(sr.d) : 0; cell_text(x, str8(sr.d + 2, sr.n - 2, cch, &used, 0, 0, 0)); }
                        else {
                            int cch = biff >= 5 ? (sr.n >= 2 ? (int)u16(sr.d) : 0) : (sr.n >= 1 ? sr.d[0] : 0), st = biff >= 5 ? 2 : 1;
                            if (st + cch > sr.n) cch = (int)sr.n - st;
                            cell_text(x, str_cp(b, sr.d + st, cch < 0 ? 0 : cch));
                        }
                        *atp = nx;
                    }
                    brec_free(&sr);
                }
            } else { double dv; memcpy(&dv, v, 8); cell_num(x, dv); }
        }
        x->raw = raw.p; x->nraw = raw.n;
        break; }
    }
}

/* a NAME: its text and whether it is a range of a worksheet (BIFF8 ptgArea3d, BIFF5 ptgArea3d, BIFF3/4 ptgArea) */
static void read_name(xbook *b, brec *r, int *xti_sheet, int nxti, int *ext5, int next5)
{
    const unsigned char *d = r->d;
    xname nm; memset(&nm, 0, sizeof nm);
    nm.raw.t = r->t; nm.raw.n = r->n; nm.raw.d = malloc((size_t)(r->n ? r->n : 1)); memcpy(nm.raw.d, d, (size_t)r->n);
    nm.sheet = -1;
    if (b->biff >= 5 && r->n >= 14) {
        nm.flags = (int)u16(d);
        int cch = d[3], cce = (int)u16(d + 4);
        long k = 14;
        if (b->biff == 8) {
            long used;
            char *s = str8(d + k, r->n - k, cch, &used, 0, 0, 0);
            snprintf(nm.name, sizeof nm.name, "%s", s); free(s);
            k += used;
        } else {
            if (k + cch <= r->n) { char *s = str_cp(b, d + k, cch); snprintf(nm.name, sizeof nm.name, "%s", s); free(s); }
            k += cch;
        }
        const unsigned char *f = d + k;
        if (b->biff == 8 && cce == 11 && k + 11 <= r->n && (f[0] == 0x3B || f[0] == 0x5B || f[0] == 0x7B)) {
            int ixti = (int)u16(f + 1);
            nm.sheet = ixti < nxti ? xti_sheet[ixti] : -1;
            nm.r0 = (int)u16(f + 3); nm.r1 = (int)u16(f + 5); nm.c0 = (int)(u16(f + 7) & 0x3FFF); nm.c1 = (int)(u16(f + 9) & 0x3FFF);
            nm.area = nm.sheet >= 0;
        } else if (b->biff == 5 && cce == 21 && k + 21 <= r->n && (f[0] == 0x3B || f[0] == 0x5B || f[0] == 0x7B)) {
            int ix = -(short)u16(f + 1) - 1;
            int tab = (int)u16(f + 11);
            nm.sheet = ix >= 0 && ix < next5 && ext5[ix] >= 0 ? ext5[ix] : tab;
            nm.r0 = (int)u16(f + 15); nm.r1 = (int)u16(f + 17); nm.c0 = f[19]; nm.c1 = f[20];
            nm.area = nm.sheet >= 0 && nm.sheet < b->nsh;
        }
    } else if (b->biff <= 4 && r->n >= 6) {
        nm.flags = (int)u16(d);
        int cch = d[3], cce = (int)u16(d + 4);
        if (6 + cch <= r->n) { char *s = str_cp(b, d + 6, cch); snprintf(nm.name, sizeof nm.name, "%s", s); free(s); }
        const unsigned char *f = d + 6 + cch;
        if (cce == 7 && 6 + cch + 7 <= r->n && (f[0] == 0x25 || f[0] == 0x2D || f[0] == 0x45 || f[0] == 0x65)) {
            nm.sheet = 0;
            nm.r0 = (int)u16(f + 1); nm.r1 = (int)u16(f + 3); nm.c0 = f[5]; nm.c1 = f[6];
            nm.area = 1;
        }
    }
    b->nm = realloc(b->nm, sizeof(xname) * (size_t)(b->nnm + 1));
    b->nm[b->nnm++] = nm;
}

/* the substream of a sheet from at (its BOF): records, cells */
static long read_sheet(xbook *b, xsheet *s, const unsigned char *w, long n, long at, char **sst, long nsst)
{
    brec r;
    long nx = next_rec(w, n, at, &r);
    if (nx < 0) return -1;
    rec_add(&s->recs, &s->nrecs, r.t, r.d, r.n);    /* (BOF) */
    brec_free(&r);
    s->cellat = -1;
    at = nx;
    while ((nx = next_rec(w, n, at, &r)) > 0) {
        unsigned t = r.t;
        long here = nx;
        switch (t) {
        case 0x0203: case 0x027E: case 0x00BD: case 0x0204: case 0x00FD: case 0x00D6: case 0x0205: case 0x0201:
        case 0x00BE: case 0x0006: case 0x0206: case 0x0406: case 0x0003: case 0x0004: case 0x0005: case 0x0001:
            read_cells(b, s, &r, sst, nsst, w, n, &here);
            break;
        case 0x0207: case 0x0007:               /* (a STRING without its formula) */
        case 0x0208: case 0x00D7: case 0x020B:  /* ROW, DBCELL, INDEX: written again */
            break;
        case 0x0200: case 0x0000:               /* DIMENSIONS: the cells go after it */
            if (s->cellat < 0) s->cellat = s->nrecs;
            break;
        default:
            if (t == 0x023E || t == 0x003E) { if (s->cellat < 0) s->cellat = s->nrecs; }   /* (WINDOW2 without DIMENSIONS) */
            rec_add(&s->recs, &s->nrecs, t, r.d, r.n);
        }
        brec_free(&r);
        at = here;
        if (t == 0x000A) break;                 /* EOF */
    }
    if (s->cellat < 0) s->cellat = s->nrecs > 1 ? s->nrecs - 1 : 1;
    return at;
}

/* a Jet record of a table ("[Microsoft JET Created Table]" + the count + the types): 0x0034 (BIFF5 / 8), a NOTE
 * 0x001C (BIFF3 / 4); row, column, its length, its text */
static unsigned jet_rec(xbook *b) { return b->biff >= 5 ? 0x0034 : 0x001C; }
static const char JETSIG[] = "[Microsoft JET Created Table]";
/* (Excel 3 / 4: Jet's NOTE is right after DIMENSIONS, before the cells, the newest first; one after the cells
 * Jet does not see: VB6 oracle DEV-28 i7) */
static int jet_note(xbook *b, const xrec *x)
{
    int sl = (int)strlen(JETSIG);
    return b->biff <= 4 && x->t == 0x001C && x->n >= 6 + sl && !memcmp(x->d + 6, JETSIG, (size_t)sl);
}
static int jet_types(xbook *b, int sheet, int r0, int c0, int *types, int max)
{
    xsheet *s = &b->sh[sheet];
    for (int i = 0; i < s->nrecs; i++) {
        xrec *x = &s->recs[i];
        if (x->t != jet_rec(b) || x->n < 6) continue;
        if ((int)u16(x->d) != r0 || (int)u16(x->d + 2) != c0) continue;
        int L = (int)u16(x->d + 4);
        if (6 + L > x->n) L = (int)x->n - 6;
        const char *t = (const char *)x->d + 6;
        int sl = (int)strlen(JETSIG);
        if (L < sl + 3 || memcmp(t, JETSIG, (size_t)sl)) continue;
        t += sl; L -= sl;
        int cnt = (t[0] - '0') * 100 + (t[1] - '0') * 10 + (t[2] - '0');
        if (cnt <= 0 || cnt > max || L < 3 + 2 * cnt) return 0;
        for (int k = 0; k < cnt; k++) types[k] = (t[3 + 2 * k] - '0') * 10 + (t[4 + 2 * k] - '0');
        return cnt;
    }
    return 0;
}
static void jet_set(xbook *b, int sheet, int r0, int c0, const int *types, int cnt)
{
    xsheet *s = &b->sh[sheet];
    for (int i = 0; i < s->nrecs; i++) {         /* (the one there was) */
        xrec *x = &s->recs[i];
        if (x->t == jet_rec(b) && x->n >= 6 && (int)u16(x->d) == r0 && (int)u16(x->d + 2) == c0) {
            xrec_free(x);
            memmove(x, x + 1, sizeof(xrec) * (size_t)(s->nrecs - i - 1));
            s->nrecs--;
            if (s->cellat > i) s->cellat--;
            i--;
        }
    }
    if (!types) return;
    char txt[400];
    int k = snprintf(txt, sizeof txt, "%s%03d", JETSIG, cnt);
    for (int i = 0; i < cnt && k < (int)sizeof txt - 3; i++) k += snprintf(txt + k, sizeof txt - (size_t)k, "%02d", types[i] % 100);
    xbuf o = { 0 };
    xb_u16(&o, (unsigned)r0); xb_u16(&o, (unsigned)c0); xb_u16(&o, (unsigned)k); xb_put(&o, txt, k);
    /* before WINDOW2 (where Jet has it); Excel 3 / 4: the first after DIMENSIONS (put_sheet) */
    int at = s->nrecs - 1;
    for (int i = 0; i < s->nrecs; i++) if (s->recs[i].t == 0x023E || s->recs[i].t == 0x003E) { at = i; break; }
    if (at < s->cellat || (b->biff <= 4 && s->cellat >= 0)) at = s->cellat;
    rec_insert(&s->recs, &s->nrecs, at, jet_rec(b), o.p, o.n);
    free(o.p);
}

static xbook *book_read(isrc *src, char *msg, int cap, int *err)
{
    *err = 0;
    long long sz, mt;
    xbook *b = calloc(1, sizeof *b);
    b->biff = src->ver; b->cp = 1252; b->xf_gen = 15;
    if (isam_stat(src->path, &sz, &mt)) { b->fresh = 1; return b; }
    b->sz = sz; b->mt = mt;
    FILE *f = vbos_fopen(src->path, "rb");
    if (!f) { *err = isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", src->shown); book_free(b); return 0; }
    unsigned char *fb = malloc((size_t)sz + 1);
    long n = (long)fread(fb, 1, (size_t)sz, f);
    fclose(f);
    unsigned char *w = fb; long wn = n;
    cfs *st = 0; int nst = 0;
    if (cfb_read(fb, n, &st, &nst) == 0) {
        w = 0;
        for (int i = 0; i < nst; i++) {
            if (!w && (!strcasecmp(st[i].name, "Workbook") || !strcasecmp(st[i].name, "Book"))) {
                w = st[i].d; wn = st[i].n; snprintf(b->stream, sizeof b->stream, "%s", st[i].name);
                st[i].d = 0;
            } else {
                b->other = realloc(b->other, sizeof(cfs) * (size_t)(b->nother + 1));
                b->other[b->nother++] = st[i];
            }
        }
        free(st);
        free(fb); fb = 0;
        if (!w) { *err = isam_err(msg, cap, 3274, "External table isn't in the expected format."); book_free(b); return 0; }
    }
    /* the version of the file */
    int fv = 0;
    if (wn >= 8) {
        unsigned t = u16(w);
        if (t == 0x0809) fv = u16(w + 4) == 0x0600 ? 8 : 5;
        else if (t == 0x0409) fv = 4;
        else if (t == 0x0209) fv = 3;
        else if (t == 0x0009) fv = 2;
    }
    if (!fv || (fv >= 5) != (src->ver >= 5) || fv == 2) {
        *err = isam_err(msg, cap, 3274, "External table isn't in the expected format.");
        free(fb ? fb : w); book_free(b); return 0;
    }
    b->biff = fv;
    if (fv <= 4) {
        /* BIFF3 / 4: the one worksheet; its records before the cells are the "globals" */
        b->sh = calloc(1, sizeof(xsheet)); b->nsh = 1;
        xsheet *s = &b->sh[0];
        char stem[256]; const char *sl = strrchr(src->path, '/'), *bs = strrchr(src->path, '\\');
        if (bs > sl) sl = bs;
        snprintf(stem, sizeof stem, "%s", sl ? sl + 1 : src->path);
        char *dot = strrchr(stem, '.'); if (dot) *dot = 0;
        snprintf(s->name, sizeof s->name, "%s", stem);
        brec r; long at = 0, nx;
        int named = 0;
        s->cellat = -1;
        while ((nx = next_rec(w, wn, at, &r)) > 0) {
            unsigned t = r.t;
            long here = nx;
            switch (t) {
            case 0x0042: if (r.n >= 2) { b->cp = (int)u16(r.d); if (b->cp == 0x8000 || b->cp == 0x8001) b->cp = 1252; if (b->cp == 1200) b->cp = 1252; } goto keep;
            case 0x0022: if (r.n >= 2) b->d1904 = (int)u16(r.d); goto keep;
            case 0x001E: case 0x041E: {             /* FORMAT (positional in BIFF3 / 4) */
                int o = t == 0x041E ? 2 : 0;
                if (r.n > o) {
                    int cch = r.d[o];
                    if (o + 1 + cch > r.n) cch = (int)r.n - o - 1;
                    b->fmtnum = realloc(b->fmtnum, sizeof(int) * (size_t)(b->nfmt + 1));
                    b->fmtstr = realloc(b->fmtstr, sizeof(char *) * (size_t)(b->nfmt + 1));
                    b->fmtnum[b->nfmt] = b->nfmt; b->fmtstr[b->nfmt] = str_cp(b, r.d + o + 1, cch); b->nfmt++;
                }
                goto keep; }
            case 0x0243: case 0x0443: {             /* XF3 / XF4: font, format */
                b->xffmt = realloc(b->xffmt, sizeof(int) * (size_t)(b->nxf + 1));
                b->xffmt[b->nxf++] = r.n >= 2 ? r.d[1] : 0;
                goto keep; }
            case 0x0218: {                          /* NAME */
                if (!named) { rec_add(&s->recs, &s->nrecs, MARK_NAMES, 0, 0); named = 1; }
                read_name(b, &r, 0, 0, 0, 0);
                break; }
            case 0x0203: case 0x027E: case 0x00BD: case 0x0204: case 0x00D6: case 0x0205: case 0x0201: case 0x00BE:
            case 0x0206: case 0x0406: case 0x0006:
                read_cells(b, s, &r, 0, 0, w, wn, &here);
                break;
            case 0x0208: if (r.n >= 2) ghost_add(s, (int)u16(r.d)); break;   /* (rows: the cells' or none) */
            case 0x0207: case 0x00D7: case 0x020B: break;
            case 0x0200: if (s->cellat < 0) s->cellat = s->nrecs; break;
            default:
            keep:
                if ((t == 0x023E || t == 0x003E) && s->cellat < 0) s->cellat = s->nrecs;
                if (t == 0x023E || t == 0x003E) { if (!named) { rec_add(&s->recs, &s->nrecs, MARK_NAMES, 0, 0); named = 1; } }
                rec_add(&s->recs, &s->nrecs, t, r.d, r.n);
            }
            brec_free(&r);
            at = here;
            if (t == 0x000A) break;
        }
        if (s->cellat < 0) s->cellat = s->nrecs > 1 ? s->nrecs - 1 : 1;
        /* (MARK_NAMES must be before the cells: a name read after them goes where the first one was) */
        free(fb);
        return b;
    }
    /* BIFF5 / 8: the globals, then each sheet */
    char **sst = 0; long nsst = 0;
    int *xti = 0, nxti = 0;                     /* BIFF8: EXTERNSHEET -> the sheet of each XTI */
    int *ext5 = 0, next5 = 0;                   /* BIFF5: EXTERNSHEET (one each) -> its sheet */
    char **ext5n = 0;
    long *shpos = 0;
    brec r; long at = 0, nx;
    int marks = 0;                              /* 1 sheets, 2 names, 4 sst */
    brec *names = 0; int nnames = 0;            /* (read once the sheets are known) */
    int supbooks = 0, internal_sb = -1;
    while ((nx = next_rec(w, wn, at, &r)) > 0) {
        unsigned t = r.t;
        int keep = 1;
        switch (t) {
        case 0x0042: if (r.n >= 2) { b->cp = (int)u16(r.d); if (b->cp == 1200 || b->cp == 0x8000 || b->cp == 0x8001) b->cp = 1252; } break;
        case 0x0022: if (r.n >= 2) b->d1904 = (int)u16(r.d); break;
        case 0x041E: {
            if (r.n < 3) break;
            int num = (int)u16(r.d);
            char *s;
            if (fv == 8) { long used; s = str8(r.d + 4, r.n - 4, r.n >= 4 ? (int)u16(r.d + 2) : 0, &used, 0, 0, 0); }
            else { int cch = r.d[2]; if (3 + cch > r.n) cch = (int)r.n - 3; s = str_cp(b, r.d + 3, cch); }
            b->fmtnum = realloc(b->fmtnum, sizeof(int) * (size_t)(b->nfmt + 1));
            b->fmtstr = realloc(b->fmtstr, sizeof(char *) * (size_t)(b->nfmt + 1));
            b->fmtnum[b->nfmt] = num; b->fmtstr[b->nfmt] = s; b->nfmt++;
            break; }
        case 0x00E0:
            b->xffmt = realloc(b->xffmt, sizeof(int) * (size_t)(b->nxf + 1));
            b->xffmt[b->nxf++] = r.n >= 4 ? (int)u16(r.d + 2) : 0;
            break;
        case 0x0085: {                          /* BOUNDSHEET */
            keep = 0;
            if (!(marks & 1)) { rec_add(&b->glob, &b->nglob, MARK_SHEETS, 0, 0); marks |= 1; }
            if (r.n < 7) break;
            b->sh = realloc(b->sh, sizeof(xsheet) * (size_t)(b->nsh + 1));
            shpos = realloc(shpos, sizeof(long) * (size_t)(b->nsh + 1));
            xsheet *s = &b->sh[b->nsh];
            memset(s, 0, sizeof *s);
            shpos[b->nsh] = (long)u32(r.d);
            s->flags = (int)u16(r.d + 4);
            int cch = r.d[6];
            if (fv == 8) { long used; char *nm = str8(r.d + 7, r.n - 7, cch, &used, 0, 0, 0); snprintf(s->name, sizeof s->name, "%s", nm); free(nm); }
            else { if (7 + cch > r.n) cch = (int)r.n - 7; char *nm = str_cp(b, r.d + 7, cch); snprintf(s->name, sizeof s->name, "%s", nm); free(nm); }
            b->nsh++;
            break; }
        case 0x0018: case 0x0017: case 0x01AE:  /* NAME, EXTERNSHEET, SUPBOOK */
            keep = 0;
            if (!(marks & 2)) { rec_add(&b->glob, &b->nglob, MARK_NAMES, 0, 0); marks |= 2; }
            if (t == 0x01AE) {
                if (r.n >= 4 && u16(r.d + 2) == 0x0401 && internal_sb < 0) internal_sb = supbooks;
                supbooks++;
            }
            if (t == 0x0017 && fv == 8 && r.n >= 2) {
                int cnt = (int)u16(r.d);
                for (int i = 0; i < cnt && 2 + 6 * i + 6 <= r.n; i++) {
                    int sb = (int)u16(r.d + 2 + 6 * i), tab = (int)u16(r.d + 4 + 6 * i);
                    xti = realloc(xti, sizeof(int) * (size_t)(nxti + 1));
                    xti[nxti++] = sb == internal_sb ? tab : -1;
                }
            }
            if (t == 0x0017 && fv == 5) {           /* (one sheet each: its name after the code 03) */
                ext5 = realloc(ext5, sizeof(int) * (size_t)(next5 + 1));
                ext5n = realloc(ext5n, sizeof(char *) * (size_t)(next5 + 1));
                int cch = r.n >= 1 ? r.d[0] : 0;
                ext5[next5] = -1;
                if (r.n >= 2 + cch && r.d[1] == 3) ext5n[next5] = str_cp(b, r.d + 2, cch);
                else ext5n[next5] = 0;
                next5++;
            }
            {                                   /* (the block as it was: written back when nothing changed) */
                names = realloc(names, sizeof(brec) * (size_t)(nnames + 1));
                brec c = r; c.own = malloc((size_t)(r.n ? r.n : 1)); memcpy(c.own, r.d, (size_t)r.n); c.d = c.own; c.cont = 0; c.ncont = 0;
                names[nnames++] = c;
            }
            break;
        case 0x00FC: {                          /* SST */
            keep = 0;
            if (!(marks & 4)) { rec_add(&b->glob, &b->nglob, MARK_SST, 0, 0); marks |= 4; }
            if (r.n < 8) break;
            long cnt = (long)u32(r.d + 4);
            long k = 8;
            for (long i = 0; i < cnt && k + 3 <= r.n; i++) {
                int cch = (int)u16(r.d + k);
                long used;
                char *s = str8(r.d + k + 2, r.n - k - 2, cch, &used, r.cont, r.ncont, k + 2);
                sst = realloc(sst, sizeof(char *) * (size_t)(nsst + 1));
                sst[nsst++] = s;
                k += 2 + used;
            }
            break; }
        case 0x00FF: keep = 0; break;           /* EXTSST: written again */
        }
        if (keep) rec_add(&b->glob, &b->nglob, t, r.d, r.n);
        brec_free(&r);
        at = nx;
        if (t == 0x000A) break;
    }
    if (fv == 5)                                /* (EXTERNSHEET of BIFF5 names a sheet) */
        for (int i = 0; i < next5; i++) {
            if (!ext5n[i]) continue;
            for (int j = 0; j < b->nsh; j++) if (!strcmp(b->sh[j].name, ext5n[i])) { ext5[i] = j; break; }
        }
    for (int i = 0; i < nnames; i++) {
        brec *q = &names[i];
        if (q->t == 0x0018) read_name(b, q, xti, nxti, ext5, next5);
        else {                                  /* (EXTERNSHEET, SUPBOOK kept as records of the names) */
            b->nm = realloc(b->nm, sizeof(xname) * (size_t)(b->nnm + 1));
            xname *x = &b->nm[b->nnm++];
            memset(x, 0, sizeof *x);
            x->raw.t = q->t; x->raw.n = q->n; x->raw.d = malloc((size_t)(q->n ? q->n : 1)); memcpy(x->raw.d, q->d, (size_t)q->n);
            x->flags = -1;                      /* (not a name) */
            x->sheet = -1;
        }
        free(q->own);
    }
    free(names);
    for (int i = 0; i < b->nsh; i++) if (shpos[i] > 0 && shpos[i] < wn) read_sheet(b, &b->sh[i], w, wn, shpos[i], sst, nsst);
    for (long i = 0; i < nsst; i++) free(sst[i]);
    free(sst); free(xti); free(ext5); free(shpos);
    for (int i = 0; i < next5; i++) free(ext5n[i]);
    free(ext5n);
    free(w);
    return b;
}

/* ---------------------------------------------------------------- writing */
/* a record; a long one in CONTINUE records (BIFF8: 8224 bytes each, BIFF5: 2080) */
static void put_rec(xbuf *o, unsigned t, const unsigned char *d, long n, int biff)
{
    long max = biff == 8 ? 8224 : 2080;
    long k = n < max ? n : max;
    xb_u16(o, t); xb_u16(o, (unsigned)k); xb_put(o, d, k);
    for (long at = k; at < n; at += k) {
        k = n - at < max ? n - at : max;
        xb_u16(o, 0x003C); xb_u16(o, (unsigned)k); xb_put(o, d + at, k);
    }
}
/* the text of a value as a cell of text has it */
static void put_label8(xbuf *o, const char *s) { put_str8(o, s, 1, 32767); }

typedef struct sstb { char **s; int n, cap; long total; } sstb;
static int sst_index(sstb *t, const char *s)
{
    t->total++;
    for (int i = 0; i < t->n; i++) if (!strcmp(t->s[i], s)) return i;   /* (small tables: a plain search) */
    if (t->n == t->cap) { t->cap = t->cap ? t->cap * 2 : 64; t->s = realloc(t->s, sizeof(char *) * (size_t)t->cap); }
    t->s[t->n] = strdup(s);
    return t->n++;
}

static void ghost_add(xsheet *s, int r)
{
    int i = 0;
    while (i < s->nghost && s->ghost[i] < r) i++;
    if (i < s->nghost && s->ghost[i] == r) return;
    s->ghost = realloc(s->ghost, sizeof(int) * (size_t)(s->nghost + 1));
    memmove(s->ghost + i + 1, s->ghost + i, sizeof(int) * (size_t)(s->nghost - i));
    s->ghost[i] = r; s->nghost++;
}

/* the cells of a sheet: ROW blocks of 32 rows, their cells, DBCELL (BIFF5 / 8); the offsets of the DBCELLs for INDEX */
static void put_cells(xbook *b, xsheet *s, xbuf *o, sstb *sst, long base, long **dbc, int *ndbc, int *rmin, int *rmax, int *cmin, int *cmax)
{
    *rmin = *cmin = 0x7FFFFFFF; *rmax = *cmax = -1;
    for (int i = 0; i < s->ncells; i++) {
        xcell *x = &s->cells[i];
        if (x->r < *rmin) *rmin = x->r;
        if (x->r > *rmax) *rmax = x->r;
        if (x->c < *cmin) *cmin = x->c;
        if (x->c > *cmax) *cmax = x->c;
    }
    for (int g = 0; g < s->nghost; g++) {     /* (the rows without cells count, VB6 oracle DEV-28 i6) */
        if (s->ghost[g] < *rmin) *rmin = s->ghost[g];
        if (s->ghost[g] > *rmax) *rmax = s->ghost[g];
    }
    if (*cmax < 0) { *cmin = 0; *cmax = -1; }
    int biff = b->biff;
    int nrows = 0, *rows = malloc(sizeof(int) * (size_t)(s->ncells + s->nghost + 1));
    for (int a = 0, g = 0; a < s->ncells || g < s->nghost;) {
        int r = (g >= s->nghost || (a < s->ncells && s->cells[a].r <= s->ghost[g])) ? s->cells[a].r : s->ghost[g];
        if (!nrows || rows[nrows - 1] != r) rows[nrows++] = r;
        while (a < s->ncells && s->cells[a].r == r) a++;
        while (g < s->nghost && s->ghost[g] == r) g++;
    }
    int ci = 0;
    for (int ri = 0; ri < nrows;) {
        int blk = rows[ri] / 32, rj = ri;
        while (rj < nrows && rows[rj] / 32 == blk) rj++;
        /* ROW records (a row without cells: columns 0 to 0) */
        long rowpos = o->n;
        for (int q = ri, k = ci; q < rj; q++) {
            int r = rows[q], c0 = 0, c1 = -1;
            if (k < s->ncells && s->cells[k].r == r) {
                c0 = c1 = s->cells[k].c;
                for (; k < s->ncells && s->cells[k].r == r; k++) if (s->cells[k].c > c1) c1 = s->cells[k].c;
            }
            unsigned char rd[16]; memset(rd, 0, sizeof rd);
            p16(rd, (unsigned)r); p16(rd + 2, (unsigned)c0); p16(rd + 4, (unsigned)(c1 + 1)); p16(rd + 6, 0xFF);
            if (biff >= 5) p16(rd + 14, 0x000F);
            put_rec(o, 0x0208, rd, 16, biff);
        }
        long firstcell = o->n;
        int nrc = rj - ri;
        long *rowcell = malloc(sizeof(long) * (size_t)nrc);
        for (int q = ri; q < rj; q++) {
            rowcell[q - ri] = o->n;             /* (a row without cells: where the next cells are) */
            for (; ci < s->ncells && s->cells[ci].r == rows[q]; ci++) {
                xcell *x = &s->cells[ci];
                int xf = x->xf >= 0 ? x->xf : b->xf_gen;
                xbuf c = { 0 };
                xb_u16(&c, (unsigned)x->r); xb_u16(&c, (unsigned)x->c); xb_u16(&c, (unsigned)xf);
                if (x->fml && x->raw) { xb_put(o, x->raw, x->nraw); free(c.p); continue; }
                switch (x->v.k) {
                case IV_NULL:
                    if (x->err) { xb_u8(&c, 0x2A); xb_u8(&c, 1); put_rec(o, 0x0205, c.p, c.n, biff); }   /* (#N/A) */
                    else put_rec(o, 0x0201, c.p, c.n, biff);
                    break;
                case IV_BOOL: xb_u8(&c, x->v.i ? 1 : 0); xb_u8(&c, 0); put_rec(o, 0x0205, c.p, c.n, biff); break;
                case IV_TEXT:
                    if (biff == 8) { xb_u32(&c, (unsigned long)sst_index(sst, x->v.s)); put_rec(o, 0x00FD, c.p, c.n, biff); }
                    else {
                        int k2; unsigned char *e = isam_encode(b->cp, x->v.s, x->v.n, &k2);
                        if (k2 > 255) k2 = 255;
                        xb_u16(&c, (unsigned)k2); xb_put(&c, e, k2); free(e);
                        put_rec(o, 0x0204, c.p, c.n, biff);
                    }
                    break;
                default: {
                    double v = x->v.k == IV_INT ? (double)x->v.i : x->v.k == IV_CY ? (double)x->v.i / 10000.0 : x->v.d;
                    xb_dbl(&c, v);
                    put_rec(o, 0x0203, c.p, c.n, biff);
                }
                }
                free(c.p);
            }
        }
        if (biff <= 4) {                        /* (BIFF3 / 4: INDEX has the place of the first ROW of each block; each ROW
                                                 * the way to its first cell, as DBCELL later: Jet reads the cells so) */
            *dbc = realloc(*dbc, sizeof(long) * (size_t)(*ndbc + 1));
            (*dbc)[(*ndbc)++] = rowpos - base;
            for (int q = 0; q < nrc; q++)
                p16(o->p + rowpos + 20L * q + 4 + 10, (unsigned)(q ? rowcell[q] - rowcell[q - 1] : rowcell[0] - (rowpos + 20)));
        }
        if (biff >= 5) {                        /* DBCELL: back to the first ROW; each row's first cell */
            long here = o->n;
            *dbc = realloc(*dbc, sizeof(long) * (size_t)(*ndbc + 1));
            (*dbc)[(*ndbc)++] = here - base;
            xbuf d = { 0 };
            xb_u32(&d, (unsigned long)(here - rowpos));
            /* (the first: from the second ROW record to the first cell; then from cell to cell) */
            for (int q = 0; q < nrc; q++) xb_u16(&d, (unsigned)(q ? rowcell[q] - rowcell[q - 1] : rowcell[0] - (rowpos + 20)));
            (void)firstcell;
            put_rec(o, 0x00D7, d.p, d.n, biff);
            free(d.p);
        }
        free(rowcell);
        ri = rj;
    }
    free(rows);
    if (*rmax < 0) { *rmin = 0; *rmax = -1; *cmin = 0; *cmax = -1; }
}

static void put_names(xbook *b, xbuf *o);
/* a sheet's substream (its BOF at o->n): INDEX after BOF, DIMENSIONS where it was, the cells after it */
static void put_sheet(xbook *b, xsheet *s, xbuf *o, sstb *sst)
{
    int biff = b->biff;
    long base = o->n;
    long idxpos = -1;
    int rmin = 0, rmax = -1, cmin = 0, cmax = -1;
    long *dbc = 0; int ndbc = 0;
    for (int i = 0; i < s->nrecs; i++) {
        xrec *x = &s->recs[i];
        if (i == s->cellat) {
            /* DIMENSIONS, then the cells */
            long dimpos = o->n;
            if (biff == 8) { unsigned char d[14]; memset(d, 0, sizeof d); put_rec(o, 0x0200, d, 14, biff); }
            else { unsigned char d[10]; memset(d, 0, sizeof d); put_rec(o, 0x0200, d, 10, biff); }
            for (int k = 0; k < s->nrecs; k++) if (jet_note(b, &s->recs[k])) put_rec(o, 0x001C, s->recs[k].d, s->recs[k].n, biff);
            put_cells(b, s, o, sst, base, &dbc, &ndbc, &rmin, &rmax, &cmin, &cmax);
            unsigned char *dd = o->p + dimpos + 4;
            if (biff == 8) { p32(dd, (unsigned long)rmin); p32(dd + 4, (unsigned long)(rmax + 1)); p16(dd + 8, (unsigned)cmin); p16(dd + 10, (unsigned)(cmax + 1)); }
            else { p16(dd, (unsigned)rmin); p16(dd + 2, (unsigned)(rmax + 1)); p16(dd + 4, (unsigned)cmin); p16(dd + 6, (unsigned)(cmax + 1)); }
        }
        if (x->t == MARK_NAMES) { put_names(b, o); continue; }   /* (BIFF3 / 4: the names among the sheet's records) */
        if (jet_note(b, x)) continue;           /* (written after DIMENSIONS) */
        put_rec(o, x->t, x->d, x->n, biff);
        if (i == 0) {                           /* INDEX (its DBCELLs / ROW blocks known later) */
            idxpos = o->n;
            xbuf d = { 0 };
            xb_u32(&d, 0);
            if (biff == 8) { xb_u32(&d, 0); xb_u32(&d, 0); } else { xb_u16(&d, 0); xb_u16(&d, 0); }
            xb_u32(&d, 0);
            put_rec(o, 0x020B, d.p, d.n, biff);
            free(d.p);
        }
    }
    if (idxpos >= 0) {                          /* INDEX again, with the offsets (the length grew: rewritten) */
        xbuf d = { 0 };
        xb_u32(&d, 0);
        if (biff == 8) { xb_u32(&d, (unsigned long)(rmax >= 0 ? rmin : 0)); xb_u32(&d, (unsigned long)(rmax + 1)); }
        else { xb_u16(&d, (unsigned)(rmax >= 0 ? rmin : 0)); xb_u16(&d, (unsigned)(rmax + 1)); }
        xb_u32(&d, 0);
        long grow = 4L * ndbc;
        for (int i = 0; i < ndbc; i++) xb_u32(&d, (unsigned long)(base + dbc[i] + grow));
        long oldlen = (biff == 8 ? 16 : 12) + 4;
        xbuf n2 = { 0 };
        xb_put(&n2, o->p, idxpos);
        put_rec(&n2, 0x020B, d.p, d.n, biff);
        xb_put(&n2, o->p + idxpos + oldlen, o->n - idxpos - oldlen);
        free(o->p); *o = n2;
        free(d.p);
    }
    free(dbc);
}

/* ---------------------------------------------------------------- names */
static void name_rec(xbook *b, xname *nm, int ixti, xbuf *o)
{
    xbuf d = { 0 };
    if (b->biff == 8) {
        int n; unsigned short *w = utf16(nm->name, &n);
        int wide = 0;
        for (int i = 0; i < n; i++) if (w[i] > 255) wide = 1;
        xb_u16(&d, (unsigned)nm->flags); xb_u8(&d, 0); xb_u8(&d, (unsigned)n); xb_u16(&d, 11); xb_u16(&d, 0); xb_u16(&d, 0); xb_u32(&d, 0);
        xb_u8(&d, wide ? 1 : 0);
        for (int i = 0; i < n; i++) { if (wide) xb_u16(&d, w[i]); else xb_u8(&d, w[i]); }
        free(w);
        xb_u8(&d, 0x3B); xb_u16(&d, (unsigned)ixti); xb_u16(&d, (unsigned)nm->r0); xb_u16(&d, (unsigned)nm->r1);
        xb_u16(&d, (unsigned)nm->c0); xb_u16(&d, (unsigned)nm->c1);
        put_rec(o, 0x0018, d.p, d.n, 8);
    } else if (b->biff == 5) {
        int k; unsigned char *e = isam_encode(b->cp, nm->name, -1, &k);
        if (k > 255) k = 255;
        xb_u16(&d, (unsigned)nm->flags); xb_u8(&d, 0); xb_u8(&d, (unsigned)k); xb_u16(&d, 21); xb_u16(&d, 0); xb_u16(&d, 0); xb_u32(&d, 0);
        xb_put(&d, e, k); free(e);
        xb_u8(&d, 0x3B); xb_u16(&d, (unsigned)(-(ixti + 1)) & 0xFFFF); xb_zero(&d, 8);
        xb_u16(&d, (unsigned)nm->sheet); xb_u16(&d, (unsigned)nm->sheet); xb_u16(&d, (unsigned)nm->r0); xb_u16(&d, (unsigned)nm->r1);
        xb_u8(&d, (unsigned)nm->c0); xb_u8(&d, (unsigned)nm->c1);
        put_rec(o, 0x0018, d.p, d.n, 5);
    } else {
        int k; unsigned char *e = isam_encode(b->cp, nm->name, -1, &k);
        if (k > 255) k = 255;
        xb_u16(&d, (unsigned)nm->flags); xb_u8(&d, 0); xb_u8(&d, (unsigned)k); xb_u16(&d, 7);
        xb_put(&d, e, k); free(e);
        xb_u8(&d, 0x2D); xb_u16(&d, (unsigned)nm->r0); xb_u16(&d, (unsigned)nm->r1); xb_u8(&d, (unsigned)nm->c0); xb_u8(&d, (unsigned)nm->c1);
        put_rec(o, 0x0218, d.p, d.n, b->biff);
    }
    free(d.p);
}
/* the names (and what they need: SUPBOOK and EXTERNSHEET of BIFF8, EXTERNSHEET of BIFF5); those not changed as they
 * were, the references the workbook had kept in their places */
static void put_names(xbook *b, xbuf *o)
{
    int changed = 0;
    for (int i = 0; i < b->nnm; i++) if (b->nm[i].changed) changed = 1;
    if (!changed) { for (int i = 0; i < b->nnm; i++) put_rec(o, b->nm[i].raw.t, b->nm[i].raw.d, b->nm[i].raw.n, b->biff); return; }
    if (b->biff == 8) {
        /* the SUPBOOKs as they were (the one of this workbook with the count of its sheets now), EXTERNSHEET with an
         * XTI for each sheet a name needs */
        int isb = -1, nsb = 0;
        int (*xt)[3] = 0; int nxt = 0;
        for (int i = 0; i < b->nnm; i++) {
            xname *x = &b->nm[i];
            if (x->flags != -1) continue;
            if (x->raw.t == 0x01AE) { if (x->raw.n >= 4 && u16(x->raw.d + 2) == 0x0401 && isb < 0) isb = nsb; nsb++; }
            if (x->raw.t == 0x0017 && x->raw.n >= 2) {
                int cnt = (int)u16(x->raw.d);
                for (int k = 0; k < cnt && 2 + 6 * k + 6 <= x->raw.n; k++) {
                    xt = realloc(xt, sizeof *xt * (size_t)(nxt + 1));
                    xt[nxt][0] = (int)u16(x->raw.d + 2 + 6 * k); xt[nxt][1] = (int)u16(x->raw.d + 4 + 6 * k); xt[nxt][2] = (int)u16(x->raw.d + 6 + 6 * k);
                    nxt++;
                }
            }
        }
        int newsb = isb < 0;
        if (newsb) isb = nsb;
        int *ixti = calloc((size_t)b->nnm + 1, sizeof(int));
        for (int i = 0; i < b->nnm; i++) {
            xname *x = &b->nm[i];
            if (x->flags == -1 || !x->area) continue;
            int f = -1;
            for (int k = 0; k < nxt; k++) if (xt[k][0] == isb && xt[k][1] == x->sheet && xt[k][2] == x->sheet) { f = k; break; }
            if (f < 0) { xt = realloc(xt, sizeof *xt * (size_t)(nxt + 1)); xt[nxt][0] = isb; xt[nxt][1] = x->sheet; xt[nxt][2] = x->sheet; f = nxt++; }
            ixti[i] = f;
        }
        for (int i = 0; i < b->nnm; i++) {
            xname *x = &b->nm[i];
            if (x->flags != -1 || x->raw.t != 0x01AE) continue;
            if (x->raw.n >= 4 && u16(x->raw.d + 2) == 0x0401) { p16(x->raw.d, (unsigned)b->nsh); }
            put_rec(o, 0x01AE, x->raw.d, x->raw.n, 8);
        }
        if (newsb) { unsigned char sb[4]; p16(sb, (unsigned)b->nsh); p16(sb + 2, 0x0401); put_rec(o, 0x01AE, sb, 4, 8); }
        if (nxt) {
            xbuf e = { 0 };
            xb_u16(&e, (unsigned)nxt);
            for (int k = 0; k < nxt; k++) { xb_u16(&e, (unsigned)xt[k][0]); xb_u16(&e, (unsigned)xt[k][1]); xb_u16(&e, (unsigned)xt[k][2]); }
            put_rec(o, 0x0017, e.p, e.n, 8);
            free(e.p);
        }
        for (int i = 0; i < b->nnm; i++) {
            xname *x = &b->nm[i];
            if (x->flags == -1) continue;
            if (x->changed && x->area) name_rec(b, x, ixti[i], o);
            else put_rec(o, x->raw.t, x->raw.d, x->raw.n, 8);
        }
        free(ixti); free(xt);
    } else if (b->biff == 5) {
        /* the EXTERNSHEETs as they were, one more for each sheet a name needs that has none */
        int *es = 0, nes = 0;
        for (int i = 0; i < b->nnm; i++) {
            xname *x = &b->nm[i];
            if (x->flags != -1 || x->raw.t != 0x0017) continue;
            int sh = -1;
            if (x->raw.n >= 2 && x->raw.d[1] == 3) {
                int cch = x->raw.d[0];
                if (2 + cch <= x->raw.n) {
                    char *nm = str_cp(b, x->raw.d + 2, cch);
                    for (int j = 0; j < b->nsh; j++) if (!strcmp(b->sh[j].name, nm)) sh = j;
                    free(nm);
                }
            }
            es = realloc(es, sizeof(int) * (size_t)(nes + 1)); es[nes++] = sh;
            put_rec(o, 0x0017, x->raw.d, x->raw.n, 5);
        }
        int *ix = calloc((size_t)b->nnm + 1, sizeof(int));
        for (int i = 0; i < b->nnm; i++) {
            xname *x = &b->nm[i];
            if (x->flags == -1 || !x->area) continue;
            int f = -1;
            for (int k = 0; k < nes; k++) if (es[k] == x->sheet) { f = k; break; }
            if (f < 0) {
                xbuf e = { 0 };
                int k; unsigned char *enc = isam_encode(b->cp, b->sh[x->sheet].name, -1, &k);
                xb_u8(&e, (unsigned)k); xb_u8(&e, 3); xb_put(&e, enc, k); free(enc);
                put_rec(o, 0x0017, e.p, e.n, 5); free(e.p);
                es = realloc(es, sizeof(int) * (size_t)(nes + 1)); es[nes] = x->sheet; f = nes++;
            }
            ix[i] = f;
        }
        for (int i = 0; i < b->nnm; i++) {
            xname *x = &b->nm[i];
            if (x->flags == -1) continue;
            if (x->changed && x->area) name_rec(b, x, ix[i], o);
            else put_rec(o, x->raw.t, x->raw.d, x->raw.n, 5);
        }
        free(ix); free(es);
    } else {
        for (int i = 0; i < b->nnm; i++) {
            xname *x = &b->nm[i];
            if (x->changed && x->area) name_rec(b, x, 0, o);
            else put_rec(o, x->raw.t, x->raw.d, x->raw.n, b->biff);
        }
    }
}

/* the SST of BIFF8 (CONTINUE records where it is long: a string may go on in the next with a flags byte of its own),
 * then EXTSST: the place of every dsst-th string (Jet 3.5 reads the strings by it: VB6 oracle DEV-28 i7) */
static void put_sst(xbuf *o, sstb *t)
{
    xbuf cur = { 0 };
    xb_u32(&cur, (unsigned long)t->total); xb_u32(&cur, (unsigned long)t->n);
    int first = 1;
    int dsst = (t->n + 127) / 128; if (dsst < 8) dsst = 8;
    xbuf ext = { 0 };
    xb_u16(&ext, (unsigned)dsst);
    for (int i = 0; i < t->n; i++) {
        xbuf s = { 0 };
        put_str8(&s, t->s[i], 1, 32767);
        /* (a string that does not fit: its header and some characters here, the rest in a CONTINUE) */
        long at = 0;
        while (at < s.n) {
            long room = 8224 - cur.n;
            long need = s.n - at;
            if (at == 0 && room < 3 + 1) room = 0;      /* (cch and flags together, and a character) */
            if (at == 0 && room > 0 && i % dsst == 0) {   /* (the string starts here: its place in the stream, in its record) */
                xb_u32(&ext, (unsigned long)(o->n + 4 + cur.n)); xb_u16(&ext, (unsigned)(4 + cur.n)); xb_u16(&ext, 0);
            }
            if (need <= room) { xb_put(&cur, s.p + at, need); at = s.n; break; }
            int wide = s.p[2] & 1;
            long take = room;
            if (at == 0) { if (take > 3) { long chars = (take - 3) / (wide ? 2 : 1); take = 3 + chars * (wide ? 2 : 1); } else take = 0; }
            else { take = (take / (wide ? 2 : 1)) * (wide ? 2 : 1); }
            xb_put(&cur, s.p + at, take);
            at += take;
            put_rec(o, first ? 0x00FC : 0x003C, cur.p, cur.n, 8);   /* (exactly 8224 at most: one record) */
            first = 0;
            cur.n = 0;
            if (at > 0 && at < s.n) xb_u8(&cur, (unsigned)wide);  /* (the characters go on: their flags) */
        }
        free(s.p);
    }
    put_rec(o, first ? 0x00FC : 0x003C, cur.p, cur.n, 8);
    free(cur.p);
    put_rec(o, 0x00FF, ext.p, ext.n, 8);
    free(ext.p);
}

/* ---------------------------------------------------------------- a new workbook (as Jet makes one) */
static void hexrec(xrec **a, int *n, unsigned t, const char *hex)
{
    size_t L = strlen(hex) / 2;
    unsigned char *d = malloc(L + 1);
    for (size_t i = 0; i < L; i++) { unsigned v; sscanf(hex + 2 * i, "%2x", &v); d[i] = (unsigned char)v; }
    rec_add(a, n, t, d, (long)L);
    free(d);
}
/* the formats of the currency of the regional settings (5 - 8, as Jet writes them) */
static void cur_formats(char out[4][96])
{
    char sym[16];
    snprintf(sym, sizeof sym, "%s", vb_lc_cursym ? vb_lc_cursym : "$");
    const char *pat = vb_lc_curpos ? vb_lc_curpos : "$n";
    int after = pat[0] == 'n';                  /* ("n $": the symbol after the number) */
    const char *sp = after && strchr(pat, ' ') ? "\\ " : "";
    if (after) {
        snprintf(out[0], 96, "#,##0%s\"%s\";\\-#,##0%s\"%s\"", sp, sym, sp, sym);
        snprintf(out[1], 96, "#,##0%s\"%s\";[Red]\\-#,##0%s\"%s\"", sp, sym, sp, sym);
        snprintf(out[2], 96, "#,##0.00%s\"%s\";\\-#,##0.00%s\"%s\"", sp, sym, sp, sym);
        snprintf(out[3], 96, "#,##0.00%s\"%s\";[Red]\\-#,##0.00%s\"%s\"", sp, sym, sp, sym);
    } else {
        snprintf(out[0], 96, "\"%s\"#,##0_);\\(\"%s\"#,##0\\)", sym, sym);
        snprintf(out[1], 96, "\"%s\"#,##0_);[Red]\\(\"%s\"#,##0\\)", sym, sym);
        snprintf(out[2], 96, "\"%s\"#,##0.00_);\\(\"%s\"#,##0.00\\)", sym, sym);
        snprintf(out[3], 96, "\"%s\"#,##0.00_);[Red]\\(\"%s\"#,##0.00\\)", sym, sym);
    }
}
static void fresh_book(xbook *b, isrc *src)
{
    int v = b->biff;
    b->cp = vb_codepage ? vb_codepage : 1252;
    char cf[4][96];
    cur_formats(cf);
    xrec **g = &b->glob; int *ng = &b->nglob;
    xsheet *s0 = 0;
    if (v <= 4) {                               /* the one worksheet: all its records */
        b->sh = calloc(1, sizeof(xsheet)); b->nsh = 1;
        s0 = &b->sh[0];
        char stem[256]; const char *sl = strrchr(src->path, '/'), *bs = strrchr(src->path, '\\');
        if (bs > sl) sl = bs;
        snprintf(stem, sizeof stem, "%s", sl ? sl + 1 : src->path);
        char *dot = strrchr(stem, '.'); if (dot) *dot = 0;
        snprintf(s0->name, sizeof s0->name, "%s", stem);
        g = &s0->recs; ng = &s0->nrecs;
        hexrec(g, ng, v == 4 ? 0x0409 : 0x0209, v == 4 ? "00001000f605" : "00001000b904");
    } else if (v == 5) hexrec(g, ng, 0x0809, "000505006809c907");
    else hexrec(g, ng, 0x0809, "00060500d709cb07");
    unsigned char cp[2]; p16(cp, v == 8 ? 1200 : (unsigned)b->cp);
    if (v == 8) { hexrec(g, ng, 0x00E1, "b004"); hexrec(g, ng, 0x00C1, "0000"); hexrec(g, ng, 0x00E2, ""); }
    rec_add(g, ng, 0x0042, cp, 2);
    if (v >= 5) {
        hexrec(g, ng, 0x0019, "0000"); hexrec(g, ng, 0x0012, "0000"); hexrec(g, ng, 0x0013, "0000");
        hexrec(g, ng, 0x003D, "00003c009f24671138000000000001005802");
        hexrec(g, ng, 0x0040, "0000"); hexrec(g, ng, 0x008D, "0000"); hexrec(g, ng, 0x0022, "0000"); hexrec(g, ng, 0x000E, "0100");
        hexrec(g, ng, 0x00DA, "0000");
        const char *f8 = "c8000000ff7f900100000020a1cc0d014d0053002000530061006e007300200053006500720069006600";
        const char *f5 = "c8000000ff7f900100000020a1a40d4d532053616e73205365726966";
        for (int i = 0; i < 5; i++) {
            char h[200]; snprintf(h, sizeof h, "%s", v == 8 ? f8 : f5);
            if (i == 1 || i == 3) { memcpy(h + 12, "bc02", 4); }    /* (bold) */
            hexrec(g, ng, 0x0031, h);
        }
        for (int k = 0; k < 4; k++) {           /* FORMAT 5 - 8: the currency */
            xbuf d = { 0 };
            xb_u16(&d, (unsigned)(5 + k));
            if (v == 8) put_str8(&d, cf[k], 1, 255);
            else { int L; unsigned char *e = isam_encode(b->cp, cf[k], -1, &L); xb_u8(&d, (unsigned)L); xb_put(&d, e, L); free(e); }
            rec_add(g, ng, 0x041E, d.p, d.n); free(d.p);
        }
        /* XF: 15 of the styles, the cell 15, then 16 general, 17 date (14), 18 currency (7) */
        const char *st8 = "00000000f5ff200000f40000000000000000c020", *st5 = "00000000f5ff20f4c020000000000000";
        hexrec(g, ng, 0x00E0, v == 8 ? "00000000f5ff200000000000000000000000c020" : "00000000f5ff2000c020000000000000");
        for (int i = 1; i < 15; i++) hexrec(g, ng, 0x00E0, v == 8 ? st8 : st5);
        hexrec(g, ng, 0x00E0, v == 8 ? "000000000100200000000000000000000000c020" : "0000000001002000c020000000000000");
        hexrec(g, ng, 0x00E0, v == 8 ? "000000000100200000040000000000000000c020" : "0000000001002000c020000000000000");
        hexrec(g, ng, 0x00E0, v == 8 ? "00000e000100200000040000000000000000c020" : "00000e0001002000c020000000000000");
        hexrec(g, ng, 0x00E0, v == 8 ? "000007000100200000040000000000000000c020" : "0000070001002000c020000000000000");
        hexrec(g, ng, 0x0293, "008000ff");
        if (v == 8) hexrec(g, ng, 0x0160, "0100");
        rec_add(g, ng, MARK_SHEETS, 0, 0);
        hexrec(g, ng, 0x008C, "1e001e00");
        rec_add(g, ng, MARK_NAMES, 0, 0);
        if (v == 8) rec_add(g, ng, MARK_SST, 0, 0);
        hexrec(g, ng, 0x000A, "");
        b->nxf = 19; b->xffmt = calloc(19, sizeof(int)); b->xffmt[17] = 14; b->xffmt[18] = 7;
        for (int k = 0; k < 4; k++) {
            b->fmtnum = realloc(b->fmtnum, sizeof(int) * (size_t)(b->nfmt + 1));
            b->fmtstr = realloc(b->fmtstr, sizeof(char *) * (size_t)(b->nfmt + 1));
            b->fmtnum[b->nfmt] = 5 + k; b->fmtstr[b->nfmt] = strdup(cf[k]); b->nfmt++;
        }
        snprintf(b->stream, sizeof b->stream, "%s", v == 8 ? "Workbook" : "Book");
        return;
    }
    /* BIFF3 / 4: the records of the worksheet */
    hexrec(g, ng, 0x000E, "0100"); hexrec(g, ng, 0x0022, "0000"); hexrec(g, ng, 0x008D, "0000");
    for (int i = 0; i < 5; i++) hexrec(g, ng, 0x0231, i == 1 || i == 3 ? "c8000120a17f0d4d532053616e73205365726966" : "c8000020a17f0d4d532053616e73205365726966");
    static const char *f34[] = { "General", "0", "0.00", "#,##0", "#,##0.00", 0, 0, 0, 0, "0%", "0.00%", "0.00E+00",
                                 "m/d/yy", "d-mmm-yy", "h:mm", "h:mm:ss", "m/d/yy h:mm" };
    int nf = (int)(sizeof f34 / sizeof *f34);
    for (int k = 0; k < nf; k++) {
        const char *s = f34[k] ? f34[k] : cf[k - 5];
        xbuf d = { 0 };
        if (v == 4) xb_u16(&d, 0);
        int L; unsigned char *e = isam_encode(b->cp, s, -1, &L);
        xb_u8(&d, (unsigned)L); xb_put(&d, e, L); free(e);
        rec_add(g, ng, v == 4 ? 0x041E : 0x001E, d.p, d.n); free(d.p);
        b->fmtnum = realloc(b->fmtnum, sizeof(int) * (size_t)(b->nfmt + 1));
        b->fmtstr = realloc(b->fmtstr, sizeof(char *) * (size_t)(b->nfmt + 1));
        b->fmtnum[b->nfmt] = k; b->fmtstr[b->nfmt] = strdup(s); b->nfmt++;
    }
    rec_add(g, ng, MARK_NAMES, 0, 0);
    unsigned xt = v == 4 ? 0x0443 : 0x0243;
    const char *xs = v == 4 ? "0000f5ff200000ce00000000" : "00000500f0ff00ce00000000";
    const char *xs1 = v == 4 ? "0000f5ff20f400ce00000000" : "000005f4f0ff00ce00000000";
    hexrec(g, ng, xt, xs);
    for (int i = 1; i < 15; i++) hexrec(g, ng, xt, xs1);
    const char *xc = v == 4 ? "00000100200000ce00000000" : "00000100000000ce00000000";
    hexrec(g, ng, xt, xc); hexrec(g, ng, xt, xc);
    hexrec(g, ng, xt, v == 4 ? "00100100200000ce00000000" : "000c0100000000ce00000000");   /* 17: m/d/yy h:mm (16) / m/d/yy */
    hexrec(g, ng, xt, v == 4 ? "00070100200000ce00000000" : "00070100000000ce00000000");   /* 18: the currency (7) */
    b->nxf = 19; b->xffmt = calloc(19, sizeof(int)); b->xffmt[17] = v == 4 ? 16 : 12; b->xffmt[18] = 7;
    hexrec(g, ng, 0x0293, "008000ff");
    hexrec(g, ng, 0x0055, "0800");
    s0->cellat = s0->nrecs;
    hexrec(g, ng, 0x003D, v == 4 ? "78001e001b216a0e0000" : "f00087001b21690f00");
    hexrec(g, ng, 0x023E, "b6000000000000000000");
    hexrec(g, ng, 0x000A, "");
}
/* a new worksheet (BIFF5 / 8) */
static int sheet_new(xbook *b, const char *name)
{
    b->sh = realloc(b->sh, sizeof(xsheet) * (size_t)(b->nsh + 1));
    xsheet *s = &b->sh[b->nsh];
    memset(s, 0, sizeof *s);
    snprintf(s->name, sizeof s->name, "%.255s", name);
    hexrec(&s->recs, &s->nrecs, 0x0809, b->biff == 8 ? "00061000d709cb07" : "000510006809c907");
    hexrec(&s->recs, &s->nrecs, 0x000D, "0100"); hexrec(&s->recs, &s->nrecs, 0x000C, "6400"); hexrec(&s->recs, &s->nrecs, 0x000F, "0100");
    hexrec(&s->recs, &s->nrecs, 0x0011, "0000"); hexrec(&s->recs, &s->nrecs, 0x0010, "fca9f1d24d62503f"); hexrec(&s->recs, &s->nrecs, 0x005F, "0100");
    hexrec(&s->recs, &s->nrecs, 0x002A, "0000"); hexrec(&s->recs, &s->nrecs, 0x002B, "0000"); hexrec(&s->recs, &s->nrecs, 0x0082, "0100");
    hexrec(&s->recs, &s->nrecs, 0x0080, "0000000000000000"); hexrec(&s->recs, &s->nrecs, 0x0225, "0000ff00"); hexrec(&s->recs, &s->nrecs, 0x0081, "c104");
    hexrec(&s->recs, &s->nrecs, 0x0055, "0800");
    s->cellat = s->nrecs;
    hexrec(&s->recs, &s->nrecs, 0x023E, b->biff == 8 ? "b60600000000400000000000000000000000" : "b6000000000000000000");
    hexrec(&s->recs, &s->nrecs, 0x000A, "");
    return b->nsh++;
}

/* the whole workbook as a stream; its file */
static int book_write(isrc *src, xbook *b, char *msg, int cap)
{
    xbuf o = { 0 };
    int biff = b->biff;
    if (biff <= 4) {
        xsheet *s = &b->sh[0];
        sstb t = { 0 };
        put_sheet(b, s, &o, &t);
    } else {
        sstb sst = { 0 };
        /* the sheets first (their texts in the SST), then the globals in front of them */
        xbuf sheets = { 0 };
        long *pos = calloc((size_t)b->nsh + 1, sizeof(long));
        for (int i = 0; i < b->nsh; i++) { pos[i] = sheets.n; put_sheet(b, &b->sh[i], &sheets, &sst); }
        /* the globals; BOUNDSHEET with the places of the sheets (known once the globals' length is) */
        long bspos = -1;
        for (int i = 0; i < b->nglob; i++) {
            xrec *x = &b->glob[i];
            if (x->t == MARK_SHEETS) {
                bspos = o.n;
                for (int k = 0; k < b->nsh; k++) {
                    xbuf d = { 0 };
                    xb_u32(&d, 0); xb_u16(&d, (unsigned)b->sh[k].flags);
                    if (biff == 8) put_str8(&d, b->sh[k].name, 0, 31);
                    else { int L; unsigned char *e = isam_encode(b->cp, b->sh[k].name, -1, &L); if (L > 31) L = 31; xb_u8(&d, (unsigned)L); xb_put(&d, e, L); free(e); }
                    put_rec(&o, 0x0085, d.p, d.n, biff);
                    free(d.p);
                }
            } else if (x->t == MARK_NAMES) put_names(b, &o);
            else if (x->t == MARK_SST) { if (biff == 8) put_sst(&o, &sst); }
            else put_rec(&o, x->t, x->d, x->n, biff);
        }
        /* the places of the sheets: after the globals; the INDEX records in the sheets have places from 0: moved */
        long gl = o.n;
        if (bspos >= 0) {
            long at = bspos;
            for (int k = 0; k < b->nsh; k++) { p32(o.p + at + 4, (unsigned long)(gl + pos[k])); at += 4 + u16(o.p + at + 2); }
        }
        /* INDEX: its DBCELL places + gl (each sheet's INDEX is just after its BOF) */
        for (int k = 0; k < b->nsh; k++) {
            long at = pos[k];
            at += 4 + u16(sheets.p + at + 2);       /* (BOF) */
            if (at + 4 <= sheets.n && u16(sheets.p + at) == 0x020B) {
                long n = u16(sheets.p + at + 2);
                long first = biff == 8 ? 16 : 12;
                for (long q = first; q + 4 <= n; q += 4) p32(sheets.p + at + 4 + q, u32(sheets.p + at + 4 + q) + (unsigned long)gl);
            }
        }
        xb_put(&o, sheets.p, sheets.n);
        free(sheets.p); free(pos);
        for (int i = 0; i < sst.n; i++) free(sst.s[i]);
        free(sst.s);
    }
    unsigned char *file = o.p; long fn = o.n;
    if (biff >= 5) {
        /* (a stream shorter than 4096 bytes would go in the mini stream: Excel and Jet want it in sectors) */
        if (o.n < 4096) xb_zero(&o, 4096 - o.n);
        cfs *all = calloc((size_t)b->nother + 1, sizeof(cfs));
        snprintf(all[0].name, sizeof all[0].name, "%s", b->stream[0] ? b->stream : (biff == 8 ? "Workbook" : "Book"));
        all[0].d = o.p; all[0].n = o.n;
        for (int i = 0; i < b->nother; i++) all[i + 1] = b->other[i];
        file = cfb_write(all, b->nother + 1, &fn);
        free(all);
        free(o.p);
        if (!file) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", src->shown);
    }
    char tmp[4200]; snprintf(tmp, sizeof tmp, "%s.lbtmp", src->path);
    FILE *f = vbos_fopen(tmp, "wb");
    int ok = f && fwrite(file, 1, (size_t)fn, f) == (size_t)fn;
    if (f && fclose(f)) ok = 0;
    free(file);
#ifdef _WIN32
    if (ok) vbos_remove(src->path);
#endif
    if (!ok || vbos_rename(tmp, src->path)) {
        vbos_remove(tmp);
        return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", src->shown);
    }
    isam_stat(src->path, &b->sz, &b->mt);
    b->fresh = 0;
    for (int i = 0; i < b->nnm; i++) {         /* (the names as written: their records again when read) */
        if (!b->nm[i].changed) continue;
        b->nm[i].changed = 0;
        xbuf d = { 0 };
        name_rec(b, &b->nm[i], 0, &d);
        /* (only to keep the record of a BIFF3/4 name: BIFF5/8 references are made again at each write) */
        xrec_free(&b->nm[i].raw);
        b->nm[i].raw.t = (unsigned)u16(d.p); b->nm[i].raw.n = (long)u16(d.p + 2);
        b->nm[i].raw.d = malloc((size_t)b->nm[i].raw.n + 1); memcpy(b->nm[i].raw.d, d.p + 4, (size_t)b->nm[i].raw.n);
        b->nm[i].changed = biff >= 5;           /* (their XTI may differ next time: keep making them) */
        free(d.p);
    }
    return 0;
}

/* ---------------------------------------------------------------- the ISAM */
static int used_area(xsheet *s, int *r0, int *r1, int *c0, int *c1);
typedef struct xtab { int sheet, r0, r1, c0, c1, name, hdr; int *ctype; } xtab;

/* the workbook of the source, read again when its file changed */
static xbook *book_of(isrc *s, char *msg, int cap, int *err)
{
    *err = 0;
    xbook *b = s->fmt;
    if (b && !b->fresh) {
        long long sz, mt;
        if (isam_stat(s->path, &sz, &mt) == 0 && sz == b->sz && mt == b->mt) return b;
        if (isam_stat(s->path, &sz, &mt) != 0) { book_free(b); s->fmt = 0; b = 0; }
    } else if (b && b->fresh) {
        if (!isam_file_exists(s->path)) return b;
    }
    xbook *nb = book_read(s, msg, cap, err);
    if (!nb) return 0;
    book_free(b);
    s->fmt = nb;
    return nb;
}
static void pick_xfs(xbook *b)
{
    b->xf_date = b->xf_cur = -1;
    if (b->xf_gen < 0 || b->xf_gen >= b->nxf) b->xf_gen = b->nxf > 15 ? 15 : 0;
    for (int i = 15; i < b->nxf; i++) {         /* (cell XFs after the 15 of the styles) */
        int k = fmt_kind(b, b->xffmt[i]);
        if (k == NF_DATE && b->xf_date < 0) b->xf_date = i;
        if (k == NF_CUR && b->xf_cur < 0) b->xf_cur = i;
    }
}
/* the name Jet gives a sheet as a table: Sheet1$ ('My Sheet$' with other characters) */
static void sheet_table(const char *sheet, char *out, int cap)
{
    int plain = 1;
    for (const unsigned char *p = (const unsigned char *)sheet; *p; p++) if (!(isalnum(*p) || *p == '_' || *p >= 0x80)) plain = 0;
    if (plain) snprintf(out, (size_t)cap, "%s$", sheet);
    else snprintf(out, (size_t)cap, "'%s$'", sheet);
}
/* a table's name in Jet's form: spaces and other marks become _ */
static void jet_name(const char *in, char *out, int cap)
{
    int k = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && k < cap - 1; p++)
        out[k++] = (char)(isalnum(*p) || *p >= 0x80 || *p == '_' ? *p : '_');
    out[k] = 0;
}
static int name_listed(xname *n) { return n->flags != -1 && n->area && !(n->flags & 0x8000) && !(n->flags & 0x0021); }
/* a name in the list of tables: not one of a single cell (a table of one field without rows: listed when it grows, VB6
 * oracle DEV-28 i15 / i16) */
static int name_table(xname *n) { return name_listed(n) && !(n->r0 == n->r1 && n->c0 == n->c1); }

static int xls_tables(isrc *s, char ***names)
{
    char msg[512]; int err;
    xbook *b = book_of(s, msg, sizeof msg, &err);
    *names = 0;
    if (!b || b->fresh) return 0;
    int n = 0;
    for (int i = 0; i < b->nsh; i++) {
        if (b->biff >= 5 && (b->sh[i].flags >> 8) != 0) continue;      /* (charts, modules) */
        if (b->biff <= 4) {                     /* (Excel 3.0 / 4.0: the worksheet that is one table only is that table,
                                                 * VB6 oracle DEV-28 i1: [People], later [x4$] [Second_Sheet] [Copy1]) */
            int r0, r1, c0, c1, nl = 0, same = 0;
            int any = used_area(&b->sh[0], &r0, &r1, &c0, &c1);
            for (int k = 0; k < b->nnm; k++) if (name_table(&b->nm[k])) {
                nl++;
                xname *x = &b->nm[k];
                if (x->r0 == r0 && x->r1 == r1 && x->c0 == c0 && x->c1 == c1) same = 1;
            }
            if (!any || (nl == 1 && same)) continue;
        }
        char nm[300]; sheet_table(b->sh[i].name, nm, sizeof nm);
        *names = realloc(*names, sizeof(char *) * (size_t)(n + 1)); (*names)[n++] = strdup(nm);
    }
    for (int i = 0; i < b->nnm; i++) {
        if (!name_table(&b->nm[i])) continue;
        *names = realloc(*names, sizeof(char *) * (size_t)(n + 1)); (*names)[n++] = strdup(b->nm[i].name);
    }
    return n;
}

/* "A1" -> row, column (0-based); the characters used, 0 when none */
static int cell_ref(const char *p, int *r, int *c)
{
    int k = 0, col = 0, row = 0;
    if (p[k] == '$') k++;
    int nl = 0;
    while (isalpha((unsigned char)p[k]) && nl < 3) { col = col * 26 + (toupper((unsigned char)p[k]) - 'A' + 1); k++; nl++; }
    if (!nl) return 0;
    if (p[k] == '$') k++;
    int nd = 0;
    while (isdigit((unsigned char)p[k])) { row = row * 10 + (p[k] - '0'); k++; nd++; }
    if (!nd || row < 1) return 0;
    *r = row - 1; *c = col - 1;
    return k;
}
/* what a table's name names: a sheet, a range of one, a name; -1 none, with Jet's error */
typedef struct xwhere { int sheet, r0, r1, c0, c1, name, whole; } xwhere;
static int resolve(isrc *s, xbook *b, const char *given, xwhere *w, char *msg, int cap)
{
    (void)s;
    memset(w, 0, sizeof *w); w->name = -1; w->sheet = -1;
    char g[600]; snprintf(g, sizeof g, "%s", given);
    size_t L = strlen(g);
    if (L >= 2 && g[0] == '\'' ) { memmove(g, g + 1, L); L--; char *q = strrchr(g, '\''); if (q) memmove(q, q + 1, strlen(q)); L = strlen(g); }
    char *dol = strchr(g, '$');
    if (dol) {
        *dol = 0;
        const char *addr = dol + 1;
        if (b->biff <= 4) {
            if (*addr) return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", given);
            if (strcasecmp(g, b->sh[0].name)) return isam_err(msg, cap, 3125, "'%s' is not a valid name.  Make sure that it does not include invalid characters or punctuation and that it is not too long.", given);
            w->sheet = 0; w->whole = 1;
            return 0;
        }
        for (int i = 0; i < b->nsh; i++) if (!strcasecmp(b->sh[i].name, g)) w->sheet = i;
        if (w->sheet < 0) return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", given);
        if (!*addr) { w->whole = 1; return 0; }
        int r0, c0, r1, c1, k = cell_ref(addr, &r0, &c0);
        if (!k) return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", given);
        if (addr[k] == ':') { int k2 = cell_ref(addr + k + 1, &r1, &c1); if (!k2) return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", given); }
        else { r1 = r0; c1 = c0; }
        w->r0 = r0 < r1 ? r0 : r1; w->r1 = r0 < r1 ? r1 : r0; w->c0 = c0 < c1 ? c0 : c1; w->c1 = c0 < c1 ? c1 : c0;
        return 0;
    }
    char jn[600]; jet_name(g, jn, sizeof jn);
    for (int i = 0; i < b->nnm; i++) {
        xname *n = &b->nm[i];
        if (!name_listed(n) || n->sheet < 0 || n->sheet >= b->nsh) continue;
        if (strcasecmp(n->name, g) && strcasecmp(n->name, jn)) continue;
        w->name = i; w->sheet = n->sheet; w->r0 = n->r0; w->r1 = n->r1; w->c0 = n->c0; w->c1 = n->c1;
        return 0;
    }
    return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", given);
}
static int xls_table_name(isrc *s, const char *given, char *out, int cap)
{
    char msg[512]; int err;
    xbook *b = book_of(s, msg, sizeof msg, &err);
    if (!b || b->fresh) return 0;
    xwhere w;
    if (resolve(s, b, given, &w, msg, sizeof msg)) return 0;
    if (w.name >= 0) snprintf(out, (size_t)cap, "%s", b->nm[w.name].name);
    else if (w.whole) sheet_table(b->sh[w.sheet].name, out, cap);
    else snprintf(out, (size_t)cap, "%s", given);
    return 1;
}

/* the value of a cell for a field of a type */
static double serial_date(xbook *b, double d) { return b->d1904 ? d + 1462 : d; }
static void cell_value(xbook *b, xcell *x, int type, ival *out)
{
    memset(out, 0, sizeof *out);
    if (!x || x->err || x->v.k == IV_NULL) return;
    ival *v = &x->v;
    int fk = xf_kind(b, x->xf);
    switch (type) {
    case dbText: case dbMemo:
        if (v->k == IV_TEXT) { iv_text(out, v->s, v->n); return; }
        if (v->k == IV_BOOL) { iv_text(out, v->i ? "True" : "False", -1); return; }
        {
            ival t = *v;
            if (v->k == IV_DBL && fk == NF_DATE) { t.k = IV_DATE; t.d = serial_date(b, v->d); }
            char buf[64]; isam_cstr(&t, buf, sizeof buf); iv_text(out, buf, -1);
        }
        return;
    case dbBoolean:
        if (v->k == IV_BOOL) { *out = *v; return; }
        if (v->k == IV_DBL) { out->k = IV_BOOL; out->i = v->d != 0; return; }
        iv_text(out, v->s, v->n);
        return;
    case dbDate:
        if (v->k == IV_DBL) { out->k = IV_DATE; out->d = serial_date(b, v->d); return; }
        if (v->k == IV_BOOL) { out->k = IV_DATE; out->d = v->i ? -1 : 0; return; }
        iv_text(out, v->s, v->n);
        return;
    case dbCurrency:
        if (v->k == IV_DBL) { out->k = IV_CY; out->i = (long long)llround(v->d * 10000.0); return; }
        if (v->k == IV_BOOL) { out->k = IV_CY; out->i = v->i ? -10000 : 0; return; }
        iv_text(out, v->s, v->n);
        return;
    default:
        if (v->k == IV_DBL) { out->k = IV_DBL; out->d = (v->k == IV_DBL && fk == NF_DATE) ? serial_date(b, v->d) : v->d; return; }
        if (v->k == IV_BOOL) { out->k = IV_DBL; out->d = v->i ? -1 : 0; return; }
        iv_text(out, v->s, v->n);
    }
}

/* the area a sheet's cells take */
static int used_area(xsheet *s, int *r0, int *r1, int *c0, int *c1)
{
    *r0 = *c0 = 0x7FFFFFFF; *r1 = *c1 = -1;
    for (int i = 0; i < s->ncells; i++) {
        xcell *x = &s->cells[i];
        if (x->r < *r0) *r0 = x->r;
        if (x->r > *r1) *r1 = x->r;
        if (x->c < *c0) *c0 = x->c;
        if (x->c > *c1) *c1 = x->c;
    }
    if (*r1 >= 0) for (int g = 0; g < s->nghost; g++) {     /* (and the rows without cells: DIMENSIONS, as Jet) */
        if (s->ghost[g] < *r0) *r0 = s->ghost[g];
        if (s->ghost[g] > *r1) *r1 = s->ghost[g];
    }
    if (*r1 < 0) { *r0 = *r1 = *c0 = *c1 = 0; return 0; }
    return 1;
}
/* Jet 3.5: the types of the tables it made in Excel 5 / 8 (CREATE TABLE; no record in the file): what the engine
 * remembers while the program runs, of the file whatever the connection (HDR=No too: VB6 oracle DEV-28 i6) */
static struct jmem { char *path; char name[256]; int *types; int n; } *jmem; static int njmem;
static void jmem_add(const char *path, const char *name, int *types, int n)
{
    for (int i = 0; i < njmem; i++) if (!strcmp(jmem[i].path, path) && !strcasecmp(jmem[i].name, name)) {
        free(jmem[i].types); jmem[i].types = types; jmem[i].n = n; return;
    }
    jmem = realloc(jmem, sizeof *jmem * (size_t)(njmem + 1));
    jmem[njmem].path = strdup(path);
    snprintf(jmem[njmem].name, sizeof jmem[njmem].name, "%.255s", name);
    jmem[njmem].types = types; jmem[njmem].n = n; njmem++;
}
static int jet_size(xbook *b, int type, int jet35)
{
    switch (type) {
    case dbText: return 255;
    case dbMemo: return jet35 ? (b->biff == 8 ? 65535 : 255) : (b->biff == 8 ? 65534 : 510);   /* (VB6 oracle DEV-28 i6) */
    case dbBoolean: return 1;
    default: return 8;
    }
}

static int xls_read(isrc *s, const char *name, itab **out, char *msg, int cap)
{
    *out = 0;
    int err;
    xbook *b = book_of(s, msg, cap, &err);
    if (!b) return err;
    if (b->fresh) return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", name);
    pick_xfs(b);
    xwhere w;
    int e = resolve(s, b, name, &w, msg, cap);
    if (e) return e;
    xsheet *sh = &b->sh[w.sheet];
    if (w.whole) { if (!used_area(sh, &w.r0, &w.r1, &w.c0, &w.c1)) { w.r0 = w.r1 = w.c0 = w.c1 = 0; } }
    char shown[600];
    if (w.name >= 0) snprintf(shown, sizeof shown, "%s", b->nm[w.name].name);
    else if (w.whole) sheet_table(sh->name, shown, sizeof shown);
    else snprintf(shown, sizeof shown, "%s", name);
    itab *t = isam_tab_new(s, shown, s->path);
    xtab *xt = calloc(1, sizeof *xt);
    xt->sheet = w.sheet; xt->r0 = w.r0; xt->r1 = w.r1; xt->c0 = w.c0; xt->c1 = w.c1; xt->name = w.name; xt->hdr = s->hdr;
    t->fmt = xt;
    t->nodel = 1;                               /* (DELETE: 3617) */
    t->ro = s->imex == 1 && !s->jet35;
    isam_stat(s->path, &t->sz, &t->mt);
    int nc = w.c1 - w.c0 + 1;
    if (nc < 1) nc = 1;
    xt->ctype = calloc((size_t)nc, sizeof(int));
    char *guessed = calloc((size_t)nc, 1);
    int first = w.r0 + (s->hdr ? 1 : 0);
    /* the types: Jet's record of the table, else the first 8 rows */
    int jt[256], njt = s->imex == 1 ? 0 : jet_types(b, w.sheet, w.r0, w.c0, jt, 256);
    if (!njt && s->jet35 && s->imex != 1 && b->biff >= 5) {    /* (Jet 3.5: what it knows of a table it made) */
        const char *key = w.name >= 0 ? b->nm[w.name].name : b->sh[w.sheet].name;
        for (int i = 0; i < njmem; i++) if (!strcmp(jmem[i].path, s->path) && !strcasecmp(jmem[i].name, key) && jmem[i].n <= 256) { njt = jmem[i].n; memcpy(jt, jmem[i].types, sizeof(int) * (size_t)njt); }
    }
    for (int c = 0; c < nc; c++) {
        int type = dbText;
        int maxlen = 0;
        if (njt == nc) type = jt[c];
        else {
            guessed[c] = 1;
            int cnt[6] = { 0 };                 /* 0 text 1 number 2 currency 3 date 4 bool */
            /* (the first 8 rows of the sheet, empty ones too; a blank cell with a date / currency format counts as
             * one; the same count: a number before a text: VB6 oracle DEV-28 i7) */
            for (int r = first; r <= w.r1 && r < first + 8; r++) {
                xcell *x = cell_at(sh, r, w.c0 + c, 0);
                if (!x || x->err) continue;
                if (x->v.k == IV_NULL) {
                    if (x->xf >= 0 && !x->fml) { int k = xf_kind(b, x->xf); if (k == NF_DATE) cnt[3]++; else if (k == NF_CUR) cnt[2]++; }
                    continue;
                }
                if (x->v.k == IV_TEXT) { cnt[0]++; if (x->v.n > maxlen) maxlen = x->v.n; }
                else if (x->v.k == IV_BOOL) cnt[4]++;
                else { int k = xf_kind(b, x->xf); cnt[k == NF_DATE ? 3 : k == NF_CUR ? 2 : 1]++; }
            }
            int kinds = 0, best = 0;
            for (int k = 0; k < 5; k++) {
                if (cnt[k]) kinds++;
                if (cnt[k] > cnt[best] || (best == 0 && k > 0 && cnt[k] && cnt[k] == cnt[best])) best = k;
            }
            if (s->imex == 1 && kinds > 1) best = 0;
            type = best == 0 ? dbText : best == 1 ? dbDouble : best == 2 ? dbCurrency : best == 3 ? dbDate : dbBoolean;
            if (type == dbText && maxlen > 255) type = dbMemo;
        }
        if (type != dbText && type != dbMemo && type != dbCurrency && type != dbDate && type != dbBoolean) type = dbDouble;
        xt->ctype[c] = type;
        char cn[300];
        snprintf(cn, sizeof cn, "F%d", c + 1);
        if (s->hdr) {
            xcell *h = cell_at(sh, w.r0, w.c0 + c, 0);
            if (h && !h->err && h->v.k == IV_TEXT) {   /* (a number there: F2 ...) */
                ival hv; cell_value(b, h, dbText, &hv);
                if (hv.k == IV_TEXT && hv.n > 0) {
                    snprintf(cn, sizeof cn, "%s", hv.s);
                    for (char *p = cn; *p; p++) if (*p == '.') *p = '#';     /* (Jet: no dots in a name) */
                }
                iv_free(&hv);
            }
        }
        icol *ic = isam_add_col(t, cn, type, jet_size(b, type, s->jet35));
        ic->attrs = type == dbText || type == dbMemo ? 2 : 1;
    }
    /* the rows: their numbers the rows of the sheet (1 ...) */
    for (int r = first; r <= w.r1; r++) {
        irow *row = isam_add_row(t, r + 1);
        for (int c = 0; c < nc; c++) {
            ival *v = &row->v[c];
            cell_value(b, cell_at(sh, r, w.c0 + c, 0), xt->ctype[c], v);
            /* (a text in a field of another type: 3349 when read; Excel 3 / 4, the type guessed: Null, VB6 oracle
             * DEV-28 i6 / i7) */
            if (guessed[c] && b->biff <= 4 && v->k == IV_TEXT && xt->ctype[c] != dbText && xt->ctype[c] != dbMemo) { iv_free(v); memset(v, 0, sizeof *v); }
        }
    }
    free(guessed);
    *out = t;
    return 0;
}

/* a value into a cell: its XF as the field's type wants it */
static void cell_put(xbook *b, xsheet *sh, int r, int c, int type, const ival *v)
{
    if (v->k == IV_NULL) {
        xcell *x = cell_at(sh, r, c, 0);
        if (x && !x->fml) { cell_free(x); int i = (int)(x - sh->cells); memmove(x, x + 1, sizeof(xcell) * (size_t)(sh->ncells - i - 1)); sh->ncells--; }
        return;
    }
    xcell *x = cell_at(sh, r, c, 1);
    int keepxf = x->xf;
    cell_free(x);
    x->fml = 0; x->err = 0;
    memset(&x->v, 0, sizeof x->v);
    switch (v->k) {
    case IV_TEXT: {
        int n = v->n;
        if (b->biff < 8) {                      /* (a text of Excel 5 or before: 255 characters at most) */
            int chars = 0, k = 0;
            while (k < n && chars < 255) { unsigned char ch = (unsigned char)v->s[k]; k += ch < 0x80 ? 1 : ch < 0xE0 ? 2 : ch < 0xF0 ? 3 : 4; chars++; }
            if (k < n) n = k;
        }
        iv_text(&x->v, v->s, n);
        x->xf = type == dbDate ? b->xf_gen : (keepxf >= 0 ? keepxf : b->xf_gen);
        break; }
    case IV_BOOL: x->v.k = IV_BOOL; x->v.i = v->i != 0; x->xf = keepxf >= 0 ? keepxf : b->xf_gen; break;
    case IV_DATE: x->v.k = IV_DBL; x->v.d = b->d1904 ? v->d - 1462 : v->d; x->xf = b->xf_date >= 0 ? b->xf_date : b->xf_gen; break;
    case IV_CY: x->v.k = IV_DBL; x->v.d = (double)v->i / 10000.0; x->xf = b->xf_cur >= 0 ? b->xf_cur : (keepxf >= 0 ? keepxf : b->xf_gen); break;
    case IV_INT: x->v.k = IV_DBL; x->v.d = (double)v->i; x->xf = keepxf >= 0 ? keepxf : b->xf_gen; break;
    default: x->v.k = IV_DBL; x->v.d = v->d; x->xf = keepxf >= 0 ? keepxf : b->xf_gen;
    }
    if (type == dbCurrency && b->xf_cur >= 0 && x->v.k == IV_DBL) x->xf = b->xf_cur;
    if (type == dbDate && b->xf_date >= 0 && x->v.k == IV_DBL) x->xf = b->xf_date;
}
static void row_keep(itab *t, int rec, ival *v)
{
    int i = isam_row_index(t, rec);
    irow *r = i >= 0 ? &t->rows[i] : isam_add_row(t, rec);
    for (int c = 0; c < t->ncols; c++) {
        iv_free(&r->v[c]);
        r->v[c] = v[c];
        if (v[c].k == IV_TEXT || v[c].k == IV_BIN) { r->v[c].s = malloc((size_t)v[c].n + 1); memcpy(r->v[c].s, v[c].s, (size_t)v[c].n); r->v[c].s[v[c].n] = 0; }
    }
}
static int xls_insert(itab *t, ival *v, int *rec, char *msg, int cap)
{
    int err; xbook *b = book_of(t->s, msg, cap, &err);
    if (!b) return err;
    pick_xfs(b);
    xtab *xt = t->fmt;
    if (xt->sheet >= b->nsh) return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", t->name);
    xsheet *sh = &b->sh[xt->sheet];
    int r = xt->r1 + 1;
    if (!t->nrows && !xt->hdr && sh->ncells == 0) r = xt->r0;    /* (an empty sheet without a header) */
    for (int c = 0; c < t->ncols; c++) cell_put(b, sh, r, xt->c0 + c, xt->ctype[c], &v[c]);
    /* (the name of the table grows with it; a name of the same range too) */
    for (int i = 0; i < b->nnm; i++) {
        xname *n = &b->nm[i];
        if (i != xt->name && !(n->flags != -1 && n->area && n->sheet == xt->sheet && n->r0 == xt->r0 && n->r1 == xt->r1 && n->c0 == xt->c0 && n->c1 == xt->c1)) continue;
        n->r1 = r; n->changed = 1;
    }
    xt->r1 = r;
    *rec = r + 1;
    row_keep(t, *rec, v);
    t->dirty = 1;
    return 0;
}
static int xls_update(itab *t, int rec, ival *v, char *msg, int cap)
{
    int err; xbook *b = book_of(t->s, msg, cap, &err);
    if (!b) return err;
    pick_xfs(b);
    xtab *xt = t->fmt;
    if (xt->sheet >= b->nsh) return isam_err(msg, cap, 3167, "Record is deleted.");
    xsheet *sh = &b->sh[xt->sheet];
    int i = isam_row_index(t, rec);
    for (int c = 0; c < t->ncols; c++) {
        if (i >= 0) {                           /* (a field that did not change keeps its cell: a formula too) */
            ival *o = &t->rows[i].v[c];
            if (o->k == v[c].k && o->i == v[c].i && o->d == v[c].d && o->n == v[c].n && (o->k != IV_TEXT || !memcmp(o->s, v[c].s, (size_t)o->n))) continue;
        }
        cell_put(b, sh, rec - 1, xt->c0 + c, xt->ctype[c], &v[c]);
    }
    row_keep(t, rec, v);
    t->dirty = 1;
    return 0;
}
static int xls_delete(itab *t, int rec, char *msg, int cap)
{
    (void)t; (void)rec;
    return isam_err(msg, cap, 3617, "Deleting data in a linked table is not supported by this ISAM.");
}
static int xls_commit(itab *t, char *msg, int cap)
{
    if (!t->dirty) return 0;
    xbook *b = t->s->fmt;
    if (!b) return 0;
    int e = book_write(t->s, b, msg, cap);
    if (!e) t->dirty = 0;
    return e;
}

/* CREATE TABLE: a worksheet of its own (Excel 3.0 / 4.0: below the tables there are), its first row the names of the
 * fields, a name for the range, Jet's record of the types */
static int xls_create(isrc *s, const char *name, icol *cols, int ncols, iidx *idx, int nidx, char *msg, int cap)
{
    (void)idx;
    if (nidx) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
    int err;
    xbook *b = book_of(s, msg, cap, &err);
    if (!b) return err;
    if (s->imex == 1 || s->ro) return isam_err(msg, cap, 3027, "Cannot update.  Database or object is read-only.");
    if (b->fresh && !b->nglob && !b->nsh) fresh_book(b, s);
    pick_xfs(b);
    char jn[300]; jet_name(name, jn, sizeof jn);
    for (int i = 0; i < b->nnm; i++) if (name_listed(&b->nm[i]) && !strcasecmp(b->nm[i].name, jn)) return isam_err(msg, cap, 3010, "Table '%s' already exists.", name);
    int sheet, r0 = 0;
    if (b->biff >= 5) {
        sheet = -1;
        for (int i = 0; i < b->nsh; i++) if (!strcasecmp(b->sh[i].name, jn)) sheet = i;
        if (sheet >= 0 && b->sh[sheet].ncells) {
            int any = 0;
            for (int i = 0; i < b->sh[sheet].ncells; i++) if (b->sh[sheet].cells[i].v.k != IV_NULL) any = 1;
            if (any) return isam_err(msg, cap, 3010, "Table '%s' already exists.", name);
        }
        if (sheet < 0) sheet = sheet_new(b, jn);
    } else {
        sheet = 0;
        int a0, a1, c0, c1;
        if (used_area(&b->sh[0], &a0, &a1, &c0, &c1)) r0 = a1 + 2;
        for (int i = 0; i < b->nnm; i++) if (b->nm[i].area && b->nm[i].r1 + 2 > r0) r0 = b->nm[i].r1 + 2;
    }
    xsheet *sh = &b->sh[sheet];
    int *types = calloc((size_t)(ncols ? ncols : 1), sizeof(int));
    for (int c = 0; c < ncols; c++) {
        int t = cols[c].type;
        types[c] = t == dbText || t == dbMemo || t == dbCurrency || t == dbDate || t == dbBoolean ? t : dbDouble;
        ival v; memset(&v, 0, sizeof v); iv_text(&v, cols[c].name, -1);
        cell_put(b, sh, r0, c, dbText, &v);
        iv_free(&v);
    }
    if (!s->jet35 || b->biff <= 4) jet_set(b, sheet, r0, 0, types, ncols);   /* (Jet 3.5: in Excel 5 / 8 no record) */
    else if (!isam_into_now) {
        jmem_add(s->path, jn, types, ncols);
        types = 0;
    }
    free(types);
    /* the name of the range (a name Jet dropped with that name: used again) */
    xname *nm = 0;
    for (int i = 0; i < b->nnm; i++) if (b->nm[i].flags != -1 && !strcasecmp(b->nm[i].name, jn)) nm = &b->nm[i];
    if (!nm) {
        b->nm = realloc(b->nm, sizeof(xname) * (size_t)(b->nnm + 1));
        nm = &b->nm[b->nnm++];
        memset(nm, 0, sizeof *nm);
        snprintf(nm->name, sizeof nm->name, "%.255s", jn);
        if (b->biff <= 4) {                     /* (BIFF3/4: the names among the records: MARK_NAMES there) */
            int has = 0;
            for (int i = 0; i < b->sh[0].nrecs; i++) if (b->sh[0].recs[i].t == MARK_NAMES) has = 1;
            if (!has) rec_insert(&b->sh[0].recs, &b->sh[0].nrecs, 1, MARK_NAMES, 0, 0), b->sh[0].cellat++;
        } else {
            int has = 0;
            for (int i = 0; i < b->nglob; i++) if (b->glob[i].t == MARK_NAMES) has = 1;
            if (!has) {                         /* (after the sheets: BIFF8; before them: BIFF5) */
                int at = b->nglob - 1;
                for (int i = 0; i < b->nglob; i++) if (b->glob[i].t == MARK_SHEETS) at = b->biff == 8 ? i + 1 : i;
                rec_insert(&b->glob, &b->nglob, at, MARK_NAMES, 0, 0);
            }
        }
    }
    nm->flags = 0; nm->area = 1; nm->sheet = sheet; nm->r0 = nm->r1 = r0; nm->c0 = 0; nm->c1 = ncols > 0 ? ncols - 1 : 0;
    nm->changed = 1;
    for (int i = 0; i < b->nnm; i++) if (b->nm[i].flags != -1) b->nm[i].changed = 1;
    return book_write(s, b, msg, cap);
}
/* DROP TABLE: its cells emptied, its name kept as Jet keeps it (not listed) */
static int xls_drop(isrc *s, const char *name, char *msg, int cap)
{
    int err;
    xbook *b = book_of(s, msg, cap, &err);
    if (!b) return err;
    if (b->fresh) return isam_err(msg, cap, 3376, "Table '%s' doesn't exist.", name);
    xwhere w;
    if (resolve(s, b, name, &w, msg, cap)) return isam_err(msg, cap, 3376, "Table '%s' doesn't exist.", name);
    xsheet *sh = &b->sh[w.sheet];
    if (w.whole) used_area(sh, &w.r0, &w.r1, &w.c0, &w.c1);
    pick_xfs(b);
    for (int i = 0; i < sh->ncells; i++) {
        xcell *x = &sh->cells[i];
        if (x->r < w.r0 || x->r > w.r1 || x->c < w.c0 || x->c > w.c1) continue;
        if (b->biff >= 5 && x->xf >= 0 && xf_kind(b, x->xf) != NF_GEN) {  /* (a date / currency cell: its format stays, VB6 oracle i1) */
            int xf = x->xf; cell_free(x); memset(&x->v, 0, sizeof x->v); x->fml = 0; x->err = 0; x->xf = xf;
            continue;
        }
        cell_free(x);
        memmove(x, x + 1, sizeof(xcell) * (size_t)(sh->ncells - i - 1));
        sh->ncells--; i--;
    }
    if (b->biff <= 4) for (int r = w.r0; r <= w.r1; r++) ghost_add(sh, r);   /* (Excel 3 / 4: the rows stay, without cells,
                                                                             * VB6 oracle DEV-28 i6) */
    jet_set(b, w.sheet, w.r0, w.c0, 0, 0);
    if (w.name >= 0) b->nm[w.name].flags |= 0x8000;
    for (int i = 0; i < b->nnm; i++) if (b->nm[i].flags != -1) b->nm[i].changed = 1;
    return book_write(s, b, msg, cap);
}
static int xls_unsupported(itab *t, iidx *ix, char *msg, int cap) { (void)t; (void)ix; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static int xls_no_drop_index(itab *t, const char *n, char *msg, int cap) { (void)t; (void)n; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static int xls_no_field(itab *t, icol *c, char *msg, int cap) { (void)t; (void)c; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static void xls_tab_free(itab *t) { xtab *xt = t->fmt; if (xt) { free(xt->ctype); free(xt); } t->fmt = 0; }
static void xls_src_free(isrc *s) { book_free(s->fmt); s->fmt = 0; }

const isam_ops isam_xls_ops = {
    xls_tables, xls_read, xls_insert, xls_update, xls_delete, xls_commit, xls_create, xls_drop, xls_unsupported,
    xls_no_drop_index, xls_no_field, xls_table_name, xls_tab_free, xls_src_free
};
