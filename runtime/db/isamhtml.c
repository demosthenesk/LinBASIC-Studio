/* isamhtml.c - the HTML ISAMs of Jet 4.0 (Phase 52): "HTML Import;" (a file: each <TABLE> of it a table, read only)
 * and "HTML Export;" (a folder: a table made by SELECT ... INTO or CREATE TABLE is a new .htm file, written as Jet
 * writes it, with a section of schema.ini). As VB6 + DAO 3.6 show it on Greek Windows 7 (VB-TESTS/DEV-52 html, p2):
 *   - import: the tables in the order their </TABLE> comes, named by <CAPTION>, else by <TITLE>, else "Table" (a
 *     name twice: "People1"); a table without rows is not one; the first row the names (HDR=No: F1 ...; an empty one
 *     NoName; the cells beyond them F<n>); COLSPAN / ROWSPAN repeat the cell; <BR> a line break; the whitespace of the
 *     text one space, trimmed; the types from the first 25 rows: any text -> Text (255), else numbers against dates
 *     (a tie to the numbers), among the numbers Currency when it has more than the integers and at least as many as
 *     the decimals, else Double with any decimal, else Long; "1,5" (h,mm) is a time to Jet.
 *   - export: <HTML DIR=LTR> ... <TABLE DIR=LTR BORDER> ... byte for byte; numbers with the regional settings (two
 *     decimals cut, not rounded; an exponent when the digits run out), Currency rounded with its symbol, dates
 *     d/M/yyyy H:mm:ss; a file of no rows is empty; written once (SELECT INTO) or while the database that made it is
 *     open (CREATE TABLE + INSERT); read / delete / insert into another: 3251.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include "vbos.h"
#include "isam.h"
#include <ctype.h>
#ifndef _WIN32
#include <strings.h>
#endif

enum { dbBoolean = 1, dbByte = 2, dbInteger = 3, dbLong = 4, dbCurrency = 5, dbSingle = 6, dbDouble = 7, dbDate = 8,
       dbText = 10, dbMemo = 12 };

/* ---------------------------------------------------------------- text */
typedef struct sbuf { char *p; int n, cap; } sbuf;
static void sb_add(sbuf *b, const char *s, int n)
{
    if (n < 0) n = (int)strlen(s);
    if (b->n + n + 1 > b->cap) { b->cap = (b->n + n + 1) * 2 + 64; b->p = realloc(b->p, (size_t)b->cap); }
    memcpy(b->p + b->n, s, (size_t)n); b->n += n; b->p[b->n] = 0;
}
static void sb_c(sbuf *b, char c) { sb_add(b, &c, 1); }
static void sb_f(sbuf *b, const char *fmt, ...)
{
    char t[1024];
    va_list ap; va_start(ap, fmt); vsnprintf(t, sizeof t, fmt, ap); va_end(ap);
    sb_add(b, t, -1);
}
static void sb_u8(sbuf *b, unsigned c)
{
    char o[4]; int k;
    if (c < 0x80) { o[0] = (char)c; k = 1; }
    else if (c < 0x800) { o[0] = (char)(0xC0 | (c >> 6)); o[1] = (char)(0x80 | (c & 0x3F)); k = 2; }
    else { o[0] = (char)(0xE0 | (c >> 12)); o[1] = (char)(0x80 | ((c >> 6) & 0x3F)); o[2] = (char)(0x80 | (c & 0x3F)); k = 3; }
    sb_add(b, o, k);
}
static char *read_file(const char *path, long *n)
{
    FILE *f = vbos_fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = malloc((size_t)sz + 1);
    long k = (long)fread(b, 1, (size_t)sz, f);
    fclose(f);
    b[k] = 0;
    if (n) *n = k;
    return b;
}

/* ---------------------------------------------------------------- import: the tables of a file */
typedef struct hcell { char *s; int col; int span, rspan; } hcell;
typedef struct hrow { hcell *c; int n; } hrow;
typedef struct htab {
    char *caption; int hascap;
    hrow *r; int nr;
    int cellopen, rowopen;
    sbuf cell; int cspan, rspan;
} htab;
typedef struct hdoc {
    char **names; htab **t; int nt;      /* in the order of their </TABLE> */
    char *title;
} hdoc;

static const struct { const char *n; unsigned c; } ENT[] = {
    { "amp", '&' }, { "lt", '<' }, { "gt", '>' }, { "quot", '"' }, { "apos", '\'' }, { "nbsp", 0xA0 }, { "copy", 0xA9 },
    { "reg", 0xAE }, { "deg", 0xB0 }, { "plusmn", 0xB1 }, { "middot", 0xB7 }, { "laquo", 0xAB }, { "raquo", 0xBB },
    { "euro", 0x20AC }, { "pound", 0xA3 }, { "yen", 0xA5 }, { "sect", 0xA7 }, { "para", 0xB6 }, { "times", 0xD7 },
    { "divide", 0xF7 }, { "Alpha", 0x391 }, { "Beta", 0x392 }, { "Gamma", 0x393 }, { "Delta", 0x394 }, { "Epsilon", 0x395 },
    { "Zeta", 0x396 }, { "Eta", 0x397 }, { "Theta", 0x398 }, { "Iota", 0x399 }, { "Kappa", 0x39A }, { "Lambda", 0x39B },
    { "Mu", 0x39C }, { "Nu", 0x39D }, { "Xi", 0x39E }, { "Omicron", 0x39F }, { "Pi", 0x3A0 }, { "Rho", 0x3A1 },
    { "Sigma", 0x3A3 }, { "Tau", 0x3A4 }, { "Upsilon", 0x3A5 }, { "Phi", 0x3A6 }, { "Chi", 0x3A7 }, { "Psi", 0x3A8 },
    { "Omega", 0x3A9 }, { "alpha", 0x3B1 }, { "beta", 0x3B2 }, { "gamma", 0x3B3 }, { "delta", 0x3B4 }, { "epsilon", 0x3B5 },
    { "zeta", 0x3B6 }, { "eta", 0x3B7 }, { "theta", 0x3B8 }, { "iota", 0x3B9 }, { "kappa", 0x3BA }, { "lambda", 0x3BB },
    { "mu", 0x3BC }, { "nu", 0x3BD }, { "xi", 0x3BE }, { "omicron", 0x3BF }, { "pi", 0x3C0 }, { "rho", 0x3C1 },
    { "sigmaf", 0x3C2 }, { "sigma", 0x3C3 }, { "tau", 0x3C4 }, { "upsilon", 0x3C5 }, { "phi", 0x3C6 }, { "chi", 0x3C7 },
    { "psi", 0x3C8 }, { "omega", 0x3C9 }, { 0, 0 } };

/* the text of a cell: whitespace one space, the entities, <BR> a line break (as \x01, put back at the end) */
static void text_add(sbuf *b, const char *s, int n)
{
    for (int i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (b->n && b->p[b->n - 1] == ' ') continue;
            sb_c(b, ' ');
            continue;
        }
        if (c == '&') {
            int k = i + 1;
            while (k < n && k - i < 12 && s[k] != ';' && (isalnum((unsigned char)s[k]) || s[k] == '#')) k++;
            if (k < n && s[k] == ';' && k > i + 1) {
                char nm[16]; snprintf(nm, sizeof nm, "%.*s", k - i - 1, s + i + 1);
                unsigned u = 0; int ok = 0;
                if (nm[0] == '#') { u = (unsigned)atoi(nm + 1); ok = 1; }        /* (&#x42; is 0 to Jet: a space) */
                else for (int e = 0; ENT[e].n; e++) if (!strcmp(ENT[e].n, nm)) { u = ENT[e].c; ok = 1; break; }
                if (ok) {
                    if (u == 13) sb_c(b, '\x02');
                    else if (u == 10) sb_c(b, '\x03');
                    else if (u < 32) sb_c(b, '\x04');                          /* (a space that stays) */
                    else sb_u8(b, u);
                    i = k;
                    continue;
                }
            }
        }
        sb_c(b, (char)c);
    }
}
/* the cell's text as Jet keeps it: trimmed (spaces, no-break spaces), the line breaks back */
static char *text_done(sbuf *b)
{
    char *s = b->p ? b->p : (char *)"";
    int a = 0, e = b->n;
    for (;;) {
        if (a < e && s[a] == ' ') { a++; continue; }
        if (a + 1 < e && (unsigned char)s[a] == 0xC2 && (unsigned char)s[a + 1] == 0xA0) { a += 2; continue; }
        break;
    }
    for (;;) {
        if (e > a && s[e - 1] == ' ') { e--; continue; }
        if (e - 1 > a && (unsigned char)s[e - 2] == 0xC2 && (unsigned char)s[e - 1] == 0xA0) { e -= 2; continue; }
        break;
    }
    sbuf o = { 0 };
    sb_add(&o, "", 0);
    for (int i = a; i < e; i++) {
        char c = s[i];
        if (c == '\x01') sb_add(&o, "\r\n", 2);
        else if (c == '\x02') sb_c(&o, '\r');
        else if (c == '\x03') sb_c(&o, '\n');
        else if (c == '\x04') sb_c(&o, ' ');
        else sb_c(&o, c);
    }
    return o.p;
}

static void cell_close(htab *t)
{
    if (!t->cellopen) return;
    t->cellopen = 0;
    if (!t->nr) { t->r = realloc(t->r, sizeof(hrow) * (size_t)(t->nr + 1)); memset(&t->r[t->nr++], 0, sizeof(hrow)); }
    hrow *r = &t->r[t->nr - 1];
    r->c = realloc(r->c, sizeof(hcell) * (size_t)(r->n + 1));
    hcell *c = &r->c[r->n++];
    c->s = text_done(&t->cell);
    c->span = t->cspan > 0 ? t->cspan : 1; c->rspan = t->rspan > 0 ? t->rspan : 1;
    free(t->cell.p); memset(&t->cell, 0, sizeof t->cell);
}
static void row_open(htab *t)
{
    cell_close(t);
    t->r = realloc(t->r, sizeof(hrow) * (size_t)(t->nr + 1));
    memset(&t->r[t->nr++], 0, sizeof(hrow));
    t->rowopen = 1;
}
static int attr_int(const char *a, int n, const char *name)
{
    for (int i = 0; i + (int)strlen(name) < n; i++) {
        if (strncasecmp(a + i, name, strlen(name))) continue;
        int k = i + (int)strlen(name);
        while (k < n && a[k] == ' ') k++;
        if (k >= n || a[k] != '=') continue;
        k++;
        while (k < n && (a[k] == ' ' || a[k] == '"' || a[k] == '\'')) k++;
        return atoi(a + k);
    }
    return 0;
}
static void htab_free(htab *t)
{
    if (!t) return;
    for (int i = 0; i < t->nr; i++) { for (int k = 0; k < t->r[i].n; k++) free(t->r[i].c[k].s); free(t->r[i].c); }
    free(t->r); free(t->caption); free(t->cell.p); free(t);
}
static void hdoc_free(hdoc *d)
{
    if (!d) return;
    for (int i = 0; i < d->nt; i++) { htab_free(d->t[i]); free(d->names[i]); }
    free(d->t); free(d->names); free(d->title); free(d);
}

static hdoc *html_parse(const char *u8)
{
    hdoc *d = calloc(1, sizeof *d);
    htab *stack[64]; int ns = 0;
    sbuf title = { 0 }, cap = { 0 };
    int intitle = 0, incap = 0;
    const char *p = u8;
    while (*p) {
        if (*p == '<') {
            if (!strncmp(p, "<!--", 4)) { const char *e = strstr(p + 4, "-->"); p = e ? e + 3 : p + strlen(p); continue; }
            const char *e = strchr(p, '>');
            if (!e) break;
            int close = p[1] == '/';
            const char *nm = p + 1 + close;
            int nl = 0;
            while (isalnum((unsigned char)nm[nl])) nl++;
            const char *at = nm + nl;
            int an = (int)(e - at);
#define TAG(x) (nl == (int)strlen(x) && !strncasecmp(nm, x, (size_t)nl))
            htab *t = ns ? stack[ns - 1] : 0;
            if (TAG("table")) {
                if (!close) {
                    if (ns < 64) { stack[ns++] = calloc(1, sizeof(htab)); }
                } else if (ns) {
                    htab *x = stack[--ns];
                    cell_close(x);
                    /* (rows of no cells are no rows) */
                    int k = 0;
                    for (int i = 0; i < x->nr; i++) if (x->r[i].n) x->r[k++] = x->r[i]; else free(x->r[i].c);
                    x->nr = k;
                    d->t = realloc(d->t, sizeof(htab *) * (size_t)(d->nt + 1));
                    d->names = realloc(d->names, sizeof(char *) * (size_t)(d->nt + 1));
                    d->t[d->nt] = x; d->names[d->nt] = 0; d->nt++;
                }
            } else if (TAG("caption") && t) {
                if (!close) { incap = 1; free(cap.p); memset(&cap, 0, sizeof cap); }
                else if (incap) { incap = 0; free(t->caption); t->caption = text_done(&cap); t->hascap = 1; free(cap.p); memset(&cap, 0, sizeof cap); }
            } else if (TAG("title")) {
                if (!close) { intitle = 1; free(title.p); memset(&title, 0, sizeof title); }
                else if (intitle) { intitle = 0; free(d->title); d->title = text_done(&title); }
            } else if (TAG("tr") && t) {
                if (!close) row_open(t); else { cell_close(t); t->rowopen = 0; }
            } else if ((TAG("td") || TAG("th")) && t) {
                if (!close) {
                    cell_close(t);
                    if (!t->rowopen) row_open(t);      /* (a cell after </TR>: a new row - Jet's own export has them) */
                    t->cellopen = 1;
                    memset(&t->cell, 0, sizeof t->cell);
                    t->cspan = attr_int(at, an, "colspan");
                    t->rspan = attr_int(at, an, "rowspan");
                } else cell_close(t);
            } else if (TAG("br")) {
                if (t && t->cellopen) {
                    if (t->cell.n && t->cell.p[t->cell.n - 1] == ' ') t->cell.n--;     /* (no space around it) */
                    sb_c(&t->cell, '\x01');
                }
            }
#undef TAG
            p = e + 1;
            continue;
        }
        const char *q = p;
        while (*q && *q != '<') q++;
        htab *t = ns ? stack[ns - 1] : 0;
        if (intitle) text_add(&title, p, (int)(q - p));
        else if (incap) text_add(&cap, p, (int)(q - p));
        else if (t && t->cellopen) {
            if (t->cell.n && t->cell.p[t->cell.n - 1] == '\x01') { const char *r = p; while (r < q && isspace((unsigned char)*r)) r++; text_add(&t->cell, r, (int)(q - r)); }
            else text_add(&t->cell, p, (int)(q - p));
        }
        p = q;
    }
    while (ns) htab_free(stack[--ns]);
    free(title.p); free(cap.p);
    /* the names: the caption, the title, "Table"; a name twice: "People1" */
    int k = 0;
    for (int i = 0; i < d->nt; i++) {
        if (!d->t[i]->nr) { htab_free(d->t[i]); continue; }
        d->t[k] = d->t[i];
        const char *base = d->t[i]->hascap && d->t[i]->caption && *d->t[i]->caption ? d->t[i]->caption : d->title && *d->title ? d->title : "Table";
        char nm[300];
        snprintf(nm, sizeof nm, "%s", base);
        for (int n = 1;; n++) {
            int dup = 0;
            for (int j = 0; j < k; j++) if (!strcasecmp(d->names[j], nm)) dup = 1;
            if (!dup) break;
            snprintf(nm, sizeof nm, "%s%d", base, n);
        }
        d->names[k] = strdup(nm);
        k++;
    }
    d->nt = k;
    return d;
}

static int is_dir(const char *p) { return vbos_realdir(p); }
static hdoc *doc_of(isrc *s, char *msg, int cap, int *err)
{
    *err = 0;
    long n = 0;
    char *raw = read_file(s->path, &n);
    if (!raw) { *err = isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", s->shown); return 0; }
    if (n == 0) { free(raw); *err = isam_err(msg, cap, 3274, "External table is not in the expected format."); return 0; }
    int bin = 0;
    for (long i = 0; i < n && i < 4096; i++) if (!raw[i]) bin = 1;
    if (bin || !memchr(raw, '<', (size_t)n)) {
        free(raw);
        *err = isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", s->shown);
        return 0;
    }
    int dl;
    char *u8 = isam_decode(vb_codepage, (const unsigned char *)raw, (int)n, &dl);   /* (Jet reads it in the ANSI code page) */
    free(raw);
    hdoc *d = html_parse(u8);
    free(u8);
    return d;
}

/* OpenDatabase of "HTML Import;": the file must be one (3011 none, 3051 a folder or not HTML, 3274 empty) */
int isam_html_check(isrc *s, char *msg, int cap)
{
    if (is_dir(s->path))
        return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", s->shown);
    int e;
    hdoc *d = doc_of(s, msg, cap, &e);
    hdoc_free(d);
    return e;
}

/* ---------------------------------------------------------------- import: the types */
enum { K_NONE = 0, K_L, K_F, K_C, K_D, K_X };
static int month_of(const char *s)
{
    static const char *const M[] = { "jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec" };
    for (int i = 0; i < 12; i++) if (!strncasecmp(s, M[i], 3)) return i + 1;
    return 0;
}
/* a date or a time as Jet's HTML ISAM reads it: "1,5" (h,mm), the regional order, y-m-d, "Jan 5, 2003" */
static int html_date(const char *s, double *out)
{
    int h, m, k;
    if (sscanf(s, "%d,%d%n", &h, &m, &k) == 2 && !s[k] && isdigit((unsigned char)s[0]) && h >= 0 && h <= 23 && m >= 0 && m <= 59) {
        const char *c = strchr(s, ',');
        if (strlen(c + 1) <= 2 && (int)(c - s) <= 2) { *out = (h * 60 + m) / 1440.0; return 0; }
    }
    int ht;
    if (!isam_parse_date(s, out, &ht)) return 0;
    /* Mon d, yyyy / d Mon yyyy */
    int mo = 0, d = 0, y = 0;
    char w[16];
    if (sscanf(s, "%15[A-Za-z] %d, %d%n", w, &d, &y, &k) == 3 && !s[k] && (mo = month_of(w)) && strlen(w) >= 3) { }
    else if (sscanf(s, "%d %15[A-Za-z] %d%n", &d, w, &y, &k) == 3 && !s[k] && (mo = month_of(w)) && strlen(w) >= 3) { }
    else return -1;
    char b[64];
    snprintf(b, sizeof b, "%04d-%02d-%02d", y < 100 ? y + (y < 30 ? 2000 : 1900) : y, mo, d);
    return isam_parse_date(b, out, &ht);
}
static int html_num(const char *s, double *out, int *flags)
{
    const char *cur = vb_lc_cursym ? vb_lc_cursym : "$";
    /* (spaces only beside a currency symbol: "1 000" is a text) */
    for (const char *p = s; *p; p++)
        if (*p == ' ' && p > s && isdigit((unsigned char)p[-1]) && isdigit((unsigned char)p[1])) return -1;
    int fl = 0;
    if (!isam_parse_num(s, vb_lc_dec, vb_lc_grp == vb_lc_dec ? (vb_lc_dec == '.' ? ',' : '.') : vb_lc_grp, cur, out, &fl)) { *flags = fl; return 0; }
    if (!isam_parse_num(s, vb_lc_dec, vb_lc_grp == vb_lc_dec ? (vb_lc_dec == '.' ? ',' : '.') : vb_lc_grp, "$", out, &fl)) { *flags = fl | 4; return 0; }
    return -1;
}
static int classify(const char *s)
{
    if (!s || !*s) return K_NONE;
    double v;
    int h, m, k;
    if (sscanf(s, "%d,%d%n", &h, &m, &k) == 2 && !s[k] && html_date(s, &v) == 0) return K_D;   /* ("1,5": a time) */
    int fl;
    if (!html_num(s, &v, &fl)) {
        int n = (int)strlen(s);
        if ((fl & 4) || s[0] == '(' || (n > 1 && s[n - 1] == '-')) return K_C;
        if (fl & 3) return K_F;
        if (v < -2147483648.0 || v > 2147483647.0) return K_F;
        return K_L;
    }
    if (!html_date(s, &v)) return K_D;
    return K_X;
}
static int guess(htab *t, int col, int first)
{
    int c[6] = { 0 };
    for (int i = first, seen = 0; i < t->nr && seen < 25; i++, seen++) {
        hrow *r = &t->r[i];
        for (int k = 0; k < r->n; k++) if (r->c[k].col == col) { c[classify(r->c[k].s)]++; break; }
    }
    if (c[K_X]) return dbText;
    int n = c[K_L] + c[K_F] + c[K_C];
    if (!n && !c[K_D]) return dbText;
    if (c[K_D] > n) return dbDate;
    if (c[K_C] > c[K_L] && c[K_C] >= c[K_F]) return dbCurrency;
    return c[K_F] ? dbDouble : dbLong;
}
static void convert(const char *s, int type, ival *v)
{
    memset(v, 0, sizeof *v);
    if (!s || !*s) return;
    double x;
    int fl;
    switch (type) {
    case dbText: {                              /* (255 characters at most, as Jet reads them) */
        int n = 0, k = 0;
        while (s[k] && n < 255) { unsigned char c = (unsigned char)s[k]; k += c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; n++; }
        iv_text(v, s, k);
        return;
    }
    case dbDate: if (!html_date(s, &x)) { v->k = IV_DATE; v->d = x; return; } break;
    case dbLong:
        if (classify(s) != K_C && !html_num(s, &x, &fl) && x >= -2147483648.0 && x < 2147483648.0) { v->k = IV_INT; v->i = (long long)x; return; }
        break;
    case dbCurrency: if (!html_num(s, &x, &fl)) { v->k = IV_CY; v->i = llround(x * 10000.0); return; } break;
    case dbDouble: if (classify(s) != K_C && !html_num(s, &x, &fl)) { v->k = IV_DBL; v->d = x; return; } break;
    }
    iv_text(v, s, -1);                          /* (not of the column's type: 3349 when read) */
}

/* the grid of a table: the cells in their columns, COLSPAN / ROWSPAN repeated */
static int grid(htab *t)
{
    int maxc = 0;
    int *pend = calloc(512, sizeof(int)); char **pv = calloc(512, sizeof(char *));    /* rowspan carried down */
    for (int i = 0; i < t->nr; i++) {
        hrow *r = &t->r[i];
        hcell *out = 0; int no = 0, col = 0;
        for (int k = 0; k <= r->n; k++) {
            while (col < 512 && pend[col] > 0) {
                out = realloc(out, sizeof(hcell) * (size_t)(no + 1));
                out[no].s = strdup(pv[col]); out[no].col = col; out[no].span = out[no].rspan = 1; no++;
                if (--pend[col] == 0) { free(pv[col]); pv[col] = 0; }
                col++;
            }
            if (k == r->n) break;
            hcell *c = &r->c[k];
            for (int s = 0; s < c->span && col < 512; s++, col++) {
                out = realloc(out, sizeof(hcell) * (size_t)(no + 1));
                out[no].s = strdup(c->s); out[no].col = col; out[no].span = out[no].rspan = 1; no++;
                if (c->rspan > 1) { free(pv[col]); pv[col] = strdup(c->s); pend[col] = c->rspan - 1; }
            }
        }
        for (int k = 0; k < r->n; k++) free(r->c[k].s);
        free(r->c);
        r->c = out; r->n = no;
        if (col > maxc) maxc = col;
    }
    for (int i = 0; i < 512; i++) free(pv[i]);
    free(pend); free(pv);
    return maxc;
}

/* ---------------------------------------------------------------- export: the tables made */
typedef struct xtab {
    char *file;                         /* its name in the folder (T.htm) */
    icol *cols; int ncols;
    ival **rows; int nrows;
    int open;                           /* rows may be added (made by CREATE TABLE while the database is open) */
    int into;                           /* made by SELECT ... INTO: closed when its rows are written */
} xtab;
typedef struct xsrc { xtab **t; int nt; } xsrc;
static xsrc *xs(isrc *s) { if (!s->fmt) s->fmt = calloc(1, sizeof(xsrc)); return s->fmt; }
static xtab *xfind(isrc *s, const char *file)
{
    xsrc *x = xs(s);
    for (int i = 0; i < x->nt; i++) if (!strcasecmp(x->t[i]->file, file)) return x->t[i];
    return 0;
}
static void xtab_rows_free(xtab *t)
{
    for (int i = 0; i < t->nrows; i++) { for (int k = 0; k < t->ncols; k++) iv_free(&t->rows[i][k]); free(t->rows[i]); }
    free(t->rows); t->rows = 0; t->nrows = 0;
}

/* "T#htm" / "T.htm" -> T.htm; 0 when it has no extension */
static int file_of(const char *name, char *out, int cap)
{
    snprintf(out, (size_t)cap, "%s", name);
    char *h = strrchr(out, '#');
    if (h && !strchr(h, '.')) *h = '.';
    return strchr(out, '.') != 0;
}
static void name_of(const char *file, char *out, int cap)
{
    snprintf(out, (size_t)cap, "%s", file);
    char *d = strrchr(out, '.');
    if (d) *d = '#';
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
static int ext_is(const char *f, const char *e)
{
    const char *d = strrchr(f, '.');
    return d && !strcasecmp(d + 1, e);
}

/* ---------------------------------------------------------------- the ops */
static int html_tables(isrc *s, char ***names)
{
    *names = 0;
    if (s->ver == 0) {
        char msg[300]; int e;
        hdoc *d = doc_of(s, msg, sizeof msg, &e);
        if (!d) return 0;
        for (int i = 0; i < d->nt; i++) { *names = realloc(*names, sizeof(char *) * (size_t)(i + 1)); (*names)[i] = strdup(d->names[i]); }
        int n = d->nt;
        hdoc_free(d);
        return n;
    }
    /* export: the files of "*.htm" and of "*.html" - Windows gives the .html ones to "*.htm" too (VB6 oracle: the
     * .html files twice in TableDefs) */
    int n = 0;
    static const char *const EX[2] = { "htm", "html" };
    for (int e = 0; e < 2; e++) {
        vbos_dir *d = vbos_opendir(s->path);
        if (!d) break;
        const char *f; int isdir;
        while ((f = vbos_readdir(d, &isdir)) != 0) {
            if (isdir) continue;
            if (!(ext_is(f, EX[e]) || (e == 0 && ext_is(f, "html")))) continue;
            char nm[1024]; name_of(f, nm, sizeof nm);
            *names = realloc(*names, sizeof(char *) * (size_t)(n + 1));
            (*names)[n++] = strdup(nm);
        }
        vbos_closedir(d);
    }
    return n;
}
static int html_table_name(isrc *s, const char *given, char *out, int cap)
{
    if (s->ver == 0) {
        char **names = 0;
        int n = html_tables(s, &names), hit = 0;
        for (int i = 0; i < n; i++) { if (!hit && !strcasecmp(names[i], given)) { snprintf(out, (size_t)cap, "%s", names[i]); hit = 1; } free(names[i]); }
        free(names);
        return hit;
    }
    char f[1024], real[1024];
    if (!file_of(given, f, sizeof f)) return 0;
    if (!find_file(s, f, real, sizeof real)) return 0;
    name_of(real, out, cap);
    return 1;
}

static int html_read(isrc *s, const char *name, itab **out, char *msg, int cap)
{
    *out = 0;
    if (s->ver == 1) {
        char f[1024], real[1024];
        if (!file_of(name, f, sizeof f)) {
            char probe[1100]; snprintf(probe, sizeof probe, "%s.htm", name);
            if (find_file(s, probe, real, sizeof real)) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
            return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", probe);
        }
        if (!find_file(s, f, real, sizeof real))
            return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", f);
        char tn[1024]; name_of(real, tn, sizeof tn);
        char *path = isam_join(s->path, real);
        itab *t = isam_tab_new(s, tn, path);
        free(path);
        xtab *x = xfind(s, real);
        if (!x || !x->open) {
            /* (a table of the folder: not read, not written - Jet's HTML Export only makes them) */
            t->err = 3251;
            snprintf(t->msg, sizeof t->msg, "Operation is not supported for this type of object.");
            *out = t;
            return 0;
        }
        for (int i = 0; i < x->ncols; i++) {
            icol *c = isam_add_col(t, x->cols[i].name, x->cols[i].type, x->cols[i].size);
            c->attrs = x->cols[i].attrs;
        }
        t->nodel = t->noupd = 1;
        t->wo = 1;
        t->fmt = x;
        *out = t;
        return 0;
    }
    char msg2[300]; int e;
    hdoc *d = doc_of(s, msg2, sizeof msg2, &e);
    if (!d) return isam_err(msg, cap, e, "%s", msg2);
    int ti = -1;
    for (int i = 0; i < d->nt; i++) if (!strcasecmp(d->names[i], name)) { ti = i; break; }
    if (ti < 0) {
        hdoc_free(d);
        return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", name);
    }
    htab *h = d->t[ti];
    int ncol = grid(h);
    itab *t = isam_tab_new(s, d->names[ti], s->path);
    isam_stat(s->path, &t->sz, &t->mt);
    int first = s->hdr ? 1 : 0;
    for (int c = 0; c < ncol; c++) {
        char nm[300];
        const char *hn = 0;
        if (s->hdr) for (int k = 0; k < h->r[0].n; k++) if (h->r[0].c[k].col == c) { hn = h->r[0].c[k].s; break; }
        if (!s->hdr || !hn) snprintf(nm, sizeof nm, "F%d", c + 1);
        else if (!*hn) snprintf(nm, sizeof nm, "NoName");
        else snprintf(nm, sizeof nm, "%s", hn);
        int type = s->hdr ? guess(h, c, first) : dbText;
        int dup = 0;
        for (int k = 0; k < t->ncols; k++) if (!strcasecmp(t->cols[k].name, nm)) dup = 1;
        if (dup) continue;                      /* (Jet keeps the second hidden: not a field of the table) */
        icol *ic = isam_add_col(t, nm, type, type == dbText ? 255 : type == dbLong ? 4 : 8);
        ic->attrs = type == dbText ? 2 : 1;
        ic->off = c;
    }
    for (int i = first; i < h->nr; i++) {
        irow *r = isam_add_row(t, i - first + 1);
        for (int c = 0; c < t->ncols; c++) {
            const char *v = 0;
            for (int k = 0; k < h->r[i].n; k++) if (h->r[i].c[k].col == t->cols[c].off) { v = h->r[i].c[k].s; break; }
            convert(v, t->cols[c].type, &r->v[c]);
        }
    }
    t->nfile = t->nrows;
    t->rodata = 1;                              /* (3073 / 3086: Jet's HTML Import is read only) */
    t->rsro = 1;
    hdoc_free(d);
    *out = t;
    return 0;
}

/* ---------------------------------------------------------------- export: writing */
/* a number as Jet's Text / HTML writer puts it: two decimals cut (not rounded) while the precision has them, else an
 * exponent (1,0e+20; 1,2345e-05); prec 15 a Double, 7 a Single (VB6 oracle DEV-52 p2) */
static void num_text(double v, int prec, char *out, int cap)
{
    char dec = vb_lc_dec ? vb_lc_dec : '.';
    if (v == 0) { snprintf(out, (size_t)cap, "0%c00", dec); return; }
    double a = fabs(v);
    char e[64];
    snprintf(e, sizeof e, "%.*e", prec - 1, a);              /* d.ddddde+XX: the significant digits */
    int ex = atoi(strchr(e, 'e') + 1);
    int intd = ex >= 0 ? ex + 1 : 1;
    int decs = prec - intd;
    if (decs > 2) decs = 2;
    int expo = decs < 1;
    char b[400];
    if (!expo) {
        /* the digits of the precision, then cut to the decimals */
        char digits[64]; int nd = 0;
        for (const char *p = e; *p && *p != 'e'; p++) if (isdigit((unsigned char)*p)) digits[nd++] = *p;
        /* the value as digits[0..nd) * 10^(ex - nd + 1): its integer part and its decimals */
        int k = 0;
        if (ex < 0) { b[k++] = '0'; }
        else for (int i = 0; i <= ex; i++) b[k++] = i < nd ? digits[i] : '0';
        b[k++] = dec;
        int nz = 0;
        for (int i = 0; i < decs; i++) {
            int pos = ex + 1 + i;               /* the digit of 10^-(i+1) */
            char c = pos >= 0 && pos < nd ? digits[pos] : '0';
            b[k++] = c;
            if (c != '0') nz = 1;
        }
        b[k] = 0;
        int ip = 0;
        for (int i = 0; i < k && b[i] != dec; i++) if (b[i] != '0') ip = 1;
        if (!ip && !nz) expo = 1;               /* (0,00 of a small number: the exponent) */
    }
    if (expo) {
        char m[64]; snprintf(m, sizeof m, "%.*e", prec - 1, a);
        char *ep = strchr(m, 'e');
        int x = atoi(ep + 1);
        *ep = 0;
        int L = (int)strlen(m);
        while (L > 3 && m[L - 1] == '0') m[--L] = 0;          /* (at least one decimal: 1.0) */
        for (char *q = m; *q; q++) if (*q == '.') *q = dec;
        snprintf(b, sizeof b, "%se%c%02d", m, x < 0 ? '-' : '+', abs(x));
    }
    snprintf(out, (size_t)cap, "%s%s", v < 0 ? "-" : "", b);
}
static void cur_text(long long cy, char *out, int cap)
{
    char num[128];
    long long a = cy < 0 ? -cy : cy, c = (a + 50) / 100;           /* (two decimals, half away from zero) */
    snprintf(num, sizeof num, "%lld%c%02lld", c / 100, vb_lc_dec ? vb_lc_dec : '.', c % 100);
    double v = cy < 0 ? -1 : 1;
    const char *pat = v < 0 ? (vb_lc_curneg ? vb_lc_curneg : "($n)") : (vb_lc_curpos ? vb_lc_curpos : "$n");
    const char *sym = vb_lc_cursym ? vb_lc_cursym : "$";
    int k = 0;
    for (const char *p = pat; *p && k < cap - 40; p++) {
        if (*p == 'n') k += snprintf(out + k, (size_t)(cap - k), "%s", num);
        else if (*p == '$') k += snprintf(out + k, (size_t)(cap - k), "%s", sym);
        else out[k++] = *p;
    }
    out[k] = 0;
}
static double num_of(const ival *v)
{
    switch (v->k) {
    case IV_INT: case IV_BOOL: return (double)v->i;
    case IV_CY: return (double)v->i / 10000.0;
    case IV_DBL: case IV_DATE: return v->d;
    case IV_TEXT: return atof(v->s ? v->s : "0");
    }
    return 0;
}
static void esc_add(sbuf *b, const char *s)
{
    for (; *s; s++) {
        switch (*s) {
        case '&': sb_add(b, "&amp;", 5); break;
        case '<': sb_add(b, "&lt;", 4); break;
        case '>': sb_add(b, "&gt;", 4); break;
        case '"': sb_add(b, "&quot;", 6); break;
        case '\r': sb_add(b, "&#13;", 5); break;
        case '\n': sb_add(b, "&#10;<BR>", 9); break;
        default:
            if ((unsigned char)*s < 32) sb_f(b, "&#%02d;", (unsigned char)*s);
            else sb_c(b, *s);
        }
    }
}
static void cell_add(sbuf *b, const icol *c, const ival *v)
{
    if (v->k == IV_NULL || (v->k == IV_TEXT && (!v->s || !*v->s))) { sb_add(b, "<TD></TD>\r\n", -1); return; }
    char t[600];
    switch (c->type) {
    case dbText: case dbMemo: {
        char *s;
        if (v->k == IV_TEXT) s = strdup(v->s);
        else { char x[400]; isam_cstr(v, x, sizeof x); s = strdup(x); }
        sb_add(b, "<TD DIR=LTR ALIGN=LEFT>", -1); esc_add(b, s); sb_add(b, "</TD>\r\n", -1);
        free(s);
        return;
    }
    case dbBoolean: snprintf(t, sizeof t, "%d", num_of(v) != 0 ? 1 : 0); break;
    case dbByte: case dbInteger: case dbLong: snprintf(t, sizeof t, "%lld", (long long)llround(num_of(v))); break;
    case dbCurrency: cur_text(v->k == IV_CY ? v->i : llround(num_of(v) * 10000.0), t, sizeof t); break;
    case dbSingle: num_text((double)(float)num_of(v), 7, t, sizeof t); break;
    case dbDate: {
        double d = num_of(v);
        double ip = d < 0 ? ceil(d) : floor(d), fr = fabs(d - ip);
        char a[128] = "", tm[64] = "";
        if (ip != 0) isam_fmt_date(d, vb_lc_sdate ? vb_lc_sdate : "M/d/yyyy", a, sizeof a);
        if (fr != 0 || ip == 0) isam_fmt_date(d, "H:mm:ss", tm, sizeof tm);
        snprintf(t, sizeof t, "%s%s%s", a, *a && *tm ? " " : "", tm);
        break;
    }
    default: num_text(num_of(v), 15, t, sizeof t); break;
    }
    sb_add(b, "<TD DIR=LTR ALIGN=RIGHT>", -1); esc_add(b, t); sb_add(b, "</TD>\r\n", -1);
}
static int write_table(isrc *s, xtab *x, char *msg, int cap)
{
    sbuf b = { 0 };
    sb_add(&b, "", 0);
    if (x->nrows) {
        char title[1024];
        snprintf(title, sizeof title, "%s", x->file);
        char *dot = strrchr(title, '.'); if (dot) *dot = 0;
        char cs[64];
        snprintf(cs, sizeof cs, "windows-%d", vb_codepage);
        sb_f(&b, "<HTML DIR=LTR>\r\n<HEAD>\r\n<META HTTP-EQUIV=\"Content-Type\" CONTENT=\"text/html; charset=%s\">\r\n<TITLE>", cs);
        esc_add(&b, title); sb_add(&b, "</TITLE>\r\n</HEAD>\r\n<BODY>\r\n<TABLE DIR=LTR BORDER>\r\n<CAPTION>", -1);
        esc_add(&b, title); sb_add(&b, "</CAPTION>\r\n<TR>\r\n", -1);
        for (int i = 0; i < x->ncols; i++) { sb_add(&b, "<TH>", 4); esc_add(&b, x->cols[i].name); sb_add(&b, "</TH>\r\n", -1); }
        sb_add(&b, "</TR>\r\n", -1);
        for (int r = 0; r < x->nrows; r++) {
            if (r) sb_add(&b, "<TR>\r\n", -1);                  /* (the first row has none: as Jet writes it) */
            for (int i = 0; i < x->ncols; i++) cell_add(&b, &x->cols[i], &x->rows[r][i]);
            sb_add(&b, "</TR>\r\n", -1);
        }
        sb_add(&b, "</TABLE>\r\n</BODY>\r\n</HTML>\r\n", -1);
    }
    int bl;
    unsigned char *enc = isam_encode(vb_codepage, b.p, b.n, &bl);
    free(b.p);
    char *path = isam_join(s->path, x->file);
    FILE *f = vbos_fopen(path, "wb");
    free(path);
    if (!f) { free(enc); return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", x->file); }
    size_t w = fwrite(enc, 1, (size_t)bl, f);
    fclose(f);
    free(enc);
    return w == (size_t)bl ? 0 : isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", x->file);
}

/* schema.ini: its section for the file, at the end */
static void ini_section(isrc *s, const char *file, const icol *cols, int ncols, int remove)
{
    char *p = isam_join(s->path, "schema.ini");
    long n = 0;
    char *raw = read_file(p, &n);
    sbuf o = { 0 };
    sb_add(&o, "", 0);
    if (raw) {
        int skip = 0;
        for (char *ln = raw; *ln;) {
            char *e = ln; while (*e && *e != '\n') e++;
            int len = (int)(e - ln) + (*e ? 1 : 0);
            if (*ln == '[') {
                char *rb = memchr(ln, ']', (size_t)(e - ln));
                skip = rb && (int)(rb - ln - 1) == (int)strlen(file) && !strncasecmp(ln + 1, file, (size_t)(rb - ln - 1));
            }
            if (!skip) sb_add(&o, ln, len);
            ln += len;
            if (!len) break;
        }
        free(raw);
    }
    if (!remove) {
        if (o.n && o.p[o.n - 1] != '\n') sb_add(&o, "\r\n", 2);
        sb_f(&o, "[%s]\r\nColNameHeader=True\r\nCharacterSet=%d\r\nFormat=HTML\r\n", file, vb_codepage);
        for (int i = 0; i < ncols; i++) {
            const char *nm = cols[i].name;
            char q[300];
            if (strchr(nm, ' ')) snprintf(q, sizeof q, "\"%s\"", nm); else snprintf(q, sizeof q, "%s", nm);
            switch (cols[i].type) {
            case dbText: sb_f(&o, "Col%d=%s Char Width %d\r\n", i + 1, q, cols[i].size > 0 ? cols[i].size : 255); break;
            case dbMemo: sb_f(&o, "Col%d=%s LongChar Attribute 32\r\n", i + 1, q); break;
            case dbBoolean: sb_f(&o, "Col%d=%s Bit\r\n", i + 1, q); break;
            case dbByte: sb_f(&o, "Col%d=%s Byte\r\n", i + 1, q); break;
            case dbInteger: sb_f(&o, "Col%d=%s Short\r\n", i + 1, q); break;
            case dbLong: sb_f(&o, "Col%d=%s Integer\r\n", i + 1, q); break;
            case dbCurrency: sb_f(&o, "Col%d=%s Currency\r\n", i + 1, q); break;
            case dbSingle: sb_f(&o, "Col%d=%s Single\r\n", i + 1, q); break;
            case dbDate: sb_f(&o, "Col%d=%s Date\r\n", i + 1, q); break;
            default: sb_f(&o, "Col%d=%s Float\r\n", i + 1, q); break;
            }
        }
    }
    FILE *f = vbos_fopen(p, "wb");
    if (f) {
        int bl; unsigned char *enc = isam_encode(vb_codepage, o.p, o.n, &bl);
        fwrite(enc, 1, (size_t)bl, f); fclose(f); free(enc);
    }
    free(o.p); free(p);
}

static int html_create(isrc *s, const char *name, icol *cols, int ncols, iidx *idx, int nidx, char *msg, int cap)
{
    (void)idx; (void)nidx;
    if (s->ver == 0) return isam_err(msg, cap, 3370, "Cannot modify the design of table '%s'.  It is in a read-only database.", name);
    char f[1024], real[1024];
    if (!file_of(name, f, sizeof f)) {
        if (isam_into_now) return isam_err(msg, cap, 3027, "Cannot update.  Database or object is read-only.");
        return isam_err(msg, cap, 3370, "Cannot modify the design of table '%s'.  It is in a read-only database.", name);
    }
    if (find_file(s, f, real, sizeof real)) return isam_err(msg, cap, 3010, "Table '%s' already exists.", name);
    xsrc *xx = xs(s);
    xtab *x = xfind(s, f);
    if (!x) { xx->t = realloc(xx->t, sizeof(xtab *) * (size_t)(xx->nt + 1)); x = xx->t[xx->nt++] = calloc(1, sizeof(xtab)); x->file = strdup(f); }
    else { xtab_rows_free(x); free(x->cols); x->cols = 0; }
    x->cols = calloc((size_t)(ncols ? ncols : 1), sizeof(icol));
    memcpy(x->cols, cols, sizeof(icol) * (size_t)ncols);
    x->ncols = ncols;
    for (int i = 0; i < ncols; i++) x->cols[i].attrs = cols[i].type == dbText || cols[i].type == dbMemo ? 2 : 1;
    x->open = 1;
    x->into = isam_into_now;
    ini_section(s, f, cols, ncols, 0);
    char *path = isam_join(s->path, f);
    FILE *fp = vbos_fopen(path, "wb");          /* (no rows: an empty file) */
    if (fp) fclose(fp);
    free(path);
    return 0;
}
static int html_drop(isrc *s, const char *name, char *msg, int cap)
{
    if (s->ver == 0) return isam_err(msg, cap, 3370, "Cannot modify the design of table '%s'.  It is in a read-only database.", name);
    char f[1024], real[1024];
    if (!file_of(name, f, sizeof f) || !find_file(s, f, real, sizeof real)) return isam_err(msg, cap, 3376, "Table '%s' doesn't exist.", name);
    char *path = isam_join(s->path, real);
    int r = vbos_remove(path);
    free(path);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", real);
    ini_section(s, real, 0, 0, 1);
    xtab *x = xfind(s, real);
    if (x) { x->open = 0; xtab_rows_free(x); }
    return 0;
}
static int html_insert(itab *t, ival *v, int *rec, char *msg, int cap)
{
    xtab *x = t->fmt;
    if (!x || !x->open) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
    ival *r = calloc((size_t)(x->ncols ? x->ncols : 1), sizeof(ival));
    for (int i = 0; i < x->ncols && i < t->ncols; i++) {
        r[i] = v[i];
        if (v[i].k == IV_TEXT || v[i].k == IV_BIN) { r[i].s = malloc((size_t)v[i].n + 1); memcpy(r[i].s, v[i].s, (size_t)v[i].n); r[i].s[v[i].n] = 0; }
    }
    x->rows = realloc(x->rows, sizeof(ival *) * (size_t)(x->nrows + 1));
    x->rows[x->nrows++] = r;
    *rec = x->nrows;
    irow *ir = isam_add_row(t, *rec);
    for (int i = 0; i < t->ncols; i++) {
        ir->v[i] = v[i];
        if (v[i].k == IV_TEXT || v[i].k == IV_BIN) { ir->v[i].s = malloc((size_t)v[i].n + 1); memcpy(ir->v[i].s, v[i].s, (size_t)v[i].n); ir->v[i].s[v[i].n] = 0; }
    }
    t->dirty = 1;
    return 0;
}
static int html_update(itab *t, int rec, ival *v, char *msg, int cap)
{
    (void)t; (void)rec; (void)v;
    return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
}
static int html_delete(itab *t, int rec, char *msg, int cap)
{
    (void)t; (void)rec;
    return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
}
static int html_commit(itab *t, char *msg, int cap)
{
    xtab *x = t->fmt;
    if (!x || t->s->ver != 1) return 0;
    int r = write_table(t->s, x, msg, cap);
    if (x->into) x->open = 0;                   /* (SELECT ... INTO: written once) */
    return r;
}
static int unsup_idx(itab *t, iidx *ix, char *msg, int cap) { (void)t; (void)ix; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static int unsup_didx(itab *t, const char *n, char *msg, int cap) { (void)t; (void)n; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static int unsup_fld(itab *t, icol *c, char *msg, int cap) { (void)t; (void)c; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static void html_tab_free(itab *t) { (void)t; }    /* (the export's table lives in its source) */
static void html_src_free(isrc *s)
{
    xsrc *x = s->fmt;
    if (!x) return;
    for (int i = 0; i < x->nt; i++) { xtab_rows_free(x->t[i]); free(x->t[i]->cols); free(x->t[i]->file); free(x->t[i]); }
    free(x->t); free(x);
    s->fmt = 0;
}
/* the database that made tables closed: they are written, no more rows (dao_isam_closed) */
void isam_html_closed(isrc *s)
{
    xsrc *x = s && s->kind == IK_HTML ? s->fmt : 0;
    if (!x) return;
    for (int i = 0; i < x->nt; i++) { x->t[i]->open = 0; xtab_rows_free(x->t[i]); }
}

const isam_ops isam_html_ops = {
    html_tables, html_read, html_insert, html_update, html_delete, html_commit, html_create, html_drop, unsup_idx,
    unsup_didx, unsup_fld, html_table_name, html_tab_free, html_src_free, 0
};
