/* isam.c - the installable ISAMs of Jet (phase 28): what the formats share - the kinds of the Connect, values,
 * code pages, numbers and dates of the regional settings, the dispatch to the formats.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include "vbos.h"
#include "isam.h"
#include <ctype.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <strings.h>
#endif

/* ---------------------------------------------------------------- kinds */
static const struct { const char *name; int kind, ver; } kinds[] = {
    { "Text", IK_TEXT, 0 },
    { "dBASE III", IK_XBASE, 3 }, { "dBASE IV", IK_XBASE, 4 }, { "dBASE 5.0", IK_XBASE, 5 }, { "dBASE 5", IK_XBASE, 5 },
    { "FoxPro 2.0", IK_XBASE, 20 }, { "FoxPro 2.5", IK_XBASE, 25 }, { "FoxPro 2.6", IK_XBASE, 26 },
    { "FoxPro 3.0", IK_XBASE, 30 },
    { "Excel 3.0", IK_EXCEL, 3 }, { "Excel 4.0", IK_EXCEL, 4 }, { "Excel 5.0", IK_EXCEL, 5 }, { "Excel 8.0", IK_EXCEL, 8 },
    { "Excel 7.0", IK_EXCEL, 5 }, { "Excel 97", IK_EXCEL, 8 },
    { "Paradox 3.x", IK_PARADOX, 3 }, { "Paradox 4.x", IK_PARADOX, 4 }, { "Paradox 5.x", IK_PARADOX, 5 },
    { "Paradox 7.x", IK_PARADOX, 7 },
    { "HTML Import", IK_HTML, 0 }, { "HTML Export", IK_HTML, 1 },
    { "Lotus WK1", IK_LOTUS, 1 }, { "Lotus WK3", IK_LOTUS, 3 }, { "Lotus WK4", IK_LOTUS, 4 },
    { "Lotus WJ2", IK_LOTUS, 1 }, { "Lotus WJ3", IK_LOTUS, 3 },
    { 0, 0, 0 }
};

int isam_kind(const char *connect, int *ver)
{
    if (ver) *ver = 0;
    if (!connect) return IK_NONE;
    while (*connect == ' ') connect++;
    const char *e = strchr(connect, ';');
    int n = e ? (int)(e - connect) : (int)strlen(connect);
    while (n > 0 && connect[n - 1] == ' ') n--;
    if (n <= 0 || memchr(connect, '=', (size_t)n)) return IK_NONE;
    if ((n == 9 && !strncasecmp(connect, "MS Access", 9)) || (n == 3 && !strncasecmp(connect, "Jet", 3)) ||
        (n == 4 && !strncasecmp(connect, "ODBC", 4))) return IK_NONE;
    for (int i = 0; kinds[i].name; i++)
        if ((int)strlen(kinds[i].name) == n && !strncasecmp(connect, kinds[i].name, (size_t)n)) {
            if (ver) *ver = kinds[i].ver;
            return kinds[i].kind;
        }
    return IK_OTHER;
}

static const isam_ops *ops_of(int kind)
{
    switch (kind) {
    case IK_TEXT: return &isam_text_ops;
    case IK_XBASE: return &isam_dbf_ops;
    case IK_EXCEL: return &isam_xls_ops;
    case IK_PARADOX: return &isam_pdx_ops;
    case IK_HTML: return &isam_html_ops;
    case IK_LOTUS: return &isam_wk_ops;
    }
    return 0;
}

int isam_err(char *msg, int cap, int err, const char *fmt, ...)
{
    if (msg && cap > 0) {
        va_list ap; va_start(ap, fmt); vsnprintf(msg, (size_t)cap, fmt, ap); va_end(ap);
    }
    return err;
}

/* a key of a Connect ("HDR=No"), malloc'd, or 0 */
static char *con_value(const char *c, const char *key)
{
    size_t kl = strlen(key);
    for (const char *p = c; p && *p;) {
        while (*p == ';' || *p == ' ') p++;
        const char *eq = strchr(p, '='), *sc = strchr(p, ';');
        if (!eq || (sc && sc < eq)) { p = sc ? sc + 1 : 0; continue; }
        size_t n = (size_t)(eq - p);
        while (n && p[n - 1] == ' ') n--;
        const char *v = eq + 1, *ve = strchr(v, ';');
        if (!ve) ve = v + strlen(v);
        if (n == kl && !strncasecmp(p, key, kl)) {
            while (v < ve && *v == ' ') v++;
            char *r = malloc((size_t)(ve - v) + 1);
            memcpy(r, v, (size_t)(ve - v)); r[ve - v] = 0;
            return r;
        }
        p = *ve ? ve + 1 : ve;
    }
    return 0;
}

static char *native(const char *p)
{
    char *r = strdup(p ? p : "");
#ifndef _WIN32
    for (char *q = r; *q; q++) if (*q == '\\') *q = '/';
    if (*r) vbos_ci_path(r);
#endif
    size_t n = strlen(r);
    while (n > 1 && (r[n - 1] == '/' || r[n - 1] == '\\') && !(n == 3 && r[1] == ':')) r[--n] = 0;
    return r;
}

int isam_jet35;
int isam_from_rs;
int isam_into_now;
int isam_open(const char *connect, const char *path, isrc **out, char *msg, int cap)
{
    *out = 0;
    int ver, kind = isam_kind(connect, &ver);
    if (kind == IK_NONE || kind == IK_OTHER || !ops_of(kind) || !ops_of(kind)->read ||
        (kind == IK_XBASE && ver >= 20 && !isam_jet35))         /* (FoxPro: Jet 3.5 only, VB6 oracle DEV-28 i1) */
        return isam_err(msg, cap, 3170, "Could not find installable ISAM.");
    if (kind == IK_PARADOX && ver >= 7 && isam_jet35)   /* (Paradox 7.x: Jet 3.5 3170, VB6 oracle DEV-28 i8) */
        return isam_err(msg, cap, 3170, "Could not find installable ISAM.");
    char *db = con_value(connect, "DATABASE");
    const char *given = db && *db ? db : path ? path : "";
    isrc *s = calloc(1, sizeof *s);
    s->kind = kind; s->ver = ver;
    s->jet35 = isam_jet35;
    s->path = native(given);
    s->shown = strdup(given);
    s->hdr = 1;
    char *h = con_value(connect, "HDR");
    if (h) { s->hdr = !(!strcasecmp(h, "No") || !strcmp(h, "0") || !strcasecmp(h, "False")); free(h); }
    char *im = con_value(connect, "IMEX");
    if (im) { s->imex = atoi(im); free(im); }
    if (kind == IK_EXCEL && s->imex == 1 && !s->jet35) s->ro = 1;   /* (IMEX=1: read-only (Jet 4), VB6 oracle DEV-28 i1, i6) */
    /* the Connect as Jet shows it: the kind, ";" and the rest as the program gave it */
    const char *sc = strchr(connect, ';');
    char *c = malloc(strlen(connect) + 2);
    strcpy(c, connect);
    if (!sc || ((kind == IK_HTML || kind == IK_LOTUS) && *connect && connect[strlen(connect) - 1] != ';')) strcat(c, ";");
    s->connect = c;
    free(db);
    long long sz, mt;
    int exists = isam_stat(s->path, &sz, &mt) == 0;
    if (kind == IK_HTML && ver == 0) {
        /* (phase 52: a file of HTML, read only) */
        s->rodb = 1;
        int e = isam_html_check(s, msg, cap);
        if (e) { isam_free(s); return e; }
    } else if (kind == IK_EXCEL || kind == IK_LOTUS) {
        /* a workbook that is not there: made by the first CREATE TABLE / SELECT INTO */
        if (!exists) {
            char *dir = strdup(s->path), *sl = strrchr(dir, '/');
#ifdef _WIN32
            char *bs = strrchr(dir, '\\'); if (bs > sl) sl = bs;
#endif
            int ok = 1;
            if (sl) { *sl = 0; ok = !*dir || vbos_realdir(dir) || isam_stat(dir, 0, 0) == 0; }
            free(dir);
            if (!ok) { int e = isam_err(msg, cap, 3044, "'%s' is not a valid path.  Make sure that the path name is spelled correctly and that you are connected to the server on which the file resides.", s->shown); isam_free(s); return e; }
        }
        if (kind == IK_LOTUS) {
            int e = isam_wk_open(s, msg, cap);
            if (e) { isam_free(s); return e; }
            if (ver == 1 && vbos_realdir(s->path)) {     /* (a folder: Jet names it with a \ at the end) */
                size_t L = strlen(s->shown);
                if (L && s->shown[L - 1] != '\\' && s->shown[L - 1] != '/') { char *t = malloc(L + 2); memcpy(t, s->shown, L); t[L] = '\\'; t[L + 1] = 0; free(s->shown); s->shown = t; }
            }
        }
    } else {
        if (!exists || !vbos_realdir(s->path)) {
            int e = isam_err(msg, cap, 3044, "'%s' is not a valid path.  Make sure that the path name is spelled correctly and that you are connected to the server on which the file resides.", s->shown);
            isam_free(s);
            return e;
        }
        /* (Paradox 7.x without the Borland Database Engine: Jet 4 3219 once the folder is there, VB6 oracle DEV-28 i1, DEV-52 isam) */
        if (kind == IK_PARADOX && ver >= 7) { isam_free(s); return isam_err(msg, cap, 3219, "Invalid operation."); }
    }
    *out = s;
    return 0;
}

void isam_free(isrc *s)
{
    if (!s) return;
    const isam_ops *o = ops_of(s->kind);
    if (o && o->src_free) o->src_free(s);
    free(s->path); free(s->shown); free(s->connect);
    for (int i = 0; i < s->nbad; i++) free(s->bad[i]);
    free(s->bad);
    free(s);
}

static int cmp_names(const void *a, const void *b) { return strcasecmp(*(char *const *)a, *(char *const *)b); }
int isam_tables(isrc *s, char ***names)
{
    *names = 0;
    const isam_ops *o = ops_of(s->kind);
    int n = o && o->tables ? o->tables(s, names) : 0;
    if (n > 1 && s->kind != IK_EXCEL && s->kind != IK_LOTUS && !(s->kind == IK_HTML && s->ver == 0) &&
        !((s->kind == IK_XBASE || s->kind == IK_PARADOX) && s->jet35)) qsort(*names, (size_t)n, sizeof(char *), cmp_names);
    return n;
}
int isam_read(isrc *s, const char *name, itab **out, char *msg, int cap)
{
    *out = 0;
    const isam_ops *o = ops_of(s->kind);
    return o && o->read ? o->read(s, name, out, msg, cap) : 0;
}
int isam_table_name(isrc *s, const char *given, char *out, int cap)
{
    const isam_ops *o = ops_of(s->kind);
    return o && o->table_name ? o->table_name(s, given, out, cap) : 0;
}
void isam_tab_free(itab *t)
{
    if (!t) return;
    const isam_ops *o = ops_of(t->s->kind);
    if (o && o->tab_free) o->tab_free(t);
    for (int i = 0; i < t->nrows; i++) {
        for (int k = 0; k < t->ncols; k++) iv_free(&t->rows[i].v[k]);
        free(t->rows[i].v);
    }
    free(t->rows); free(t->cols); free(t->idx); free(t->name); free(t->file);
    free(t);
}
int isam_changed(itab *t)
{
    if (t->reload) { t->reload = 0; return 1; }
    long long sz = -1, mt = -1;
    if (isam_stat(t->file, &sz, &mt)) sz = mt = -1;
    return sz != t->sz || mt != t->mt;
}
#define DISPATCH(fn, ...) do { const isam_ops *o = ops_of(t->s->kind); \
    if (!o || !o->fn) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); \
    return o->fn(__VA_ARGS__); } while (0)
int isam_insert(itab *t, ival *v, int *rec, char *msg, int cap) { DISPATCH(insert, t, v, rec, msg, cap); }
int isam_update(itab *t, int rec, ival *v, char *msg, int cap) { DISPATCH(update, t, rec, v, msg, cap); }
int isam_delete(itab *t, int rec, char *msg, int cap) { DISPATCH(del, t, rec, msg, cap); }
int isam_commit(itab *t, char *msg, int cap)
{
    const isam_ops *o = ops_of(t->s->kind);
    int r = o && o->commit ? o->commit(t, msg, cap) : 0;
    if (!r) isam_stat(t->file, &t->sz, &t->mt);
    t->dirty = 0;
    return r;
}
int isam_index(itab *t, iidx *ix, char *msg, int cap) { DISPATCH(index, t, ix, msg, cap); }
int isam_drop_index(itab *t, const char *name, char *msg, int cap) { DISPATCH(drop_index, t, name, msg, cap); }
int isam_add_field(itab *t, icol *c, char *msg, int cap) { DISPATCH(add_field, t, c, msg, cap); }
int isam_drop_field(itab *t, const char *name, char *msg, int cap) { DISPATCH(drop_field, t, name, msg, cap); }
int isam_create(isrc *s, const char *name, icol *cols, int ncols, iidx *idx, int nidx, char *msg, int cap)
{
    const isam_ops *o = ops_of(s->kind);
    if (!o || !o->create) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
    return o->create(s, name, cols, ncols, idx, nidx, msg, cap);
}
int isam_drop(isrc *s, const char *name, char *msg, int cap)
{
    const isam_ops *o = ops_of(s->kind);
    if (!o || !o->drop) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
    return o->drop(s, name, msg, cap);
}

/* ---------------------------------------------------------------- tables */
itab *isam_tab_new(isrc *s, const char *name, const char *file)
{
    itab *t = calloc(1, sizeof *t);
    t->s = s;
    t->name = strdup(name);
    t->file = strdup(file ? file : "");
    return t;
}
icol *isam_add_col(itab *t, const char *name, int type, int size)
{
    t->cols = realloc(t->cols, sizeof(icol) * (size_t)(t->ncols + 1));
    icol *c = &t->cols[t->ncols++];
    memset(c, 0, sizeof *c);
    snprintf(c->name, sizeof c->name, "%s", name);
    c->type = type; c->size = size;
    return c;
}
irow *isam_add_row(itab *t, int rec)
{
    t->rows = realloc(t->rows, sizeof(irow) * (size_t)(t->nrows + 1));
    irow *r = &t->rows[t->nrows++];
    r->rec = rec;
    r->v = calloc((size_t)(t->ncols ? t->ncols : 1), sizeof(ival));
    return r;
}
int isam_row_index(itab *t, int rec)
{
    /* (the rows are in the order of their numbers: a binary search) */
    int lo = 0, hi = t->nrows - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (t->rows[m].rec == rec) return m;
        if (t->rows[m].rec < rec) lo = m + 1; else hi = m - 1;
    }
    for (int i = 0; i < t->nrows; i++) if (t->rows[i].rec == rec) return i;
    return -1;
}

/* ---------------------------------------------------------------- values */
void iv_free(ival *v)
{
    if (v->k == IV_TEXT || v->k == IV_BIN) free(v->s);
    memset(v, 0, sizeof *v);
}
void iv_text(ival *v, const char *s, int n)
{
    v->k = IV_TEXT;
    if (n < 0) n = (int)strlen(s);
    v->s = malloc((size_t)n + 1);
    memcpy(v->s, s, (size_t)n); v->s[n] = 0;
    v->n = n;
}

/* ---------------------------------------------------------------- code pages */
int isam_oem_cp(void)
{
    switch (vb_lcid) {
    case 1033: return 437;
    case 1032: return 737;
    case 1049: return 866;
    case 1045: return 852;
    case 1055: return 857;
    case 1041: return 932;
    case 2052: return 936;
    case 1042: return 949;
    case 2070: return 850;
    }
    return 850;
}
static int put_utf8(char *o, unsigned c)
{
    if (c < 0x80) { o[0] = (char)c; return 1; }
    if (c < 0x800) { o[0] = (char)(0xC0 | (c >> 6)); o[1] = (char)(0x80 | (c & 0x3F)); return 2; }
    if (c < 0x10000) { o[0] = (char)(0xE0 | (c >> 12)); o[1] = (char)(0x80 | ((c >> 6) & 0x3F)); o[2] = (char)(0x80 | (c & 0x3F)); return 3; }
    o[0] = (char)(0xF0 | (c >> 18)); o[1] = (char)(0x80 | ((c >> 12) & 0x3F)); o[2] = (char)(0x80 | ((c >> 6) & 0x3F)); o[3] = (char)(0x80 | (c & 0x3F));
    return 4;
}
static int get_utf8(const unsigned char *s, int n, int *used)
{
    unsigned c = s[0];
    int k = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    if (k > n || (c >= 0x80 && c < 0xC0)) { *used = 1; return c; }
    unsigned r = k == 1 ? c : k == 2 ? c & 0x1F : k == 3 ? c & 0x0F : c & 0x07;
    for (int i = 1; i < k; i++) r = (r << 6) | (s[i] & 0x3F);
    *used = k;
    return (int)r;
}
char *isam_decode(int cp, const unsigned char *b, int n, int *len)
{
    char *o;
    int k = 0;
    if (cp == 65001) {
        o = malloc((size_t)n + 1); memcpy(o, b, (size_t)n); k = n;
    } else if (cp == 1200) {                    /* UTF-16 LE */
        o = malloc((size_t)n * 2 + 4);
        for (int i = 0; i + 1 < n; i += 2) {
            unsigned c = b[i] | (b[i + 1] << 8);
            if (c >= 0xD800 && c < 0xDC00 && i + 3 < n) {
                unsigned d = b[i + 2] | (b[i + 3] << 8);
                if (d >= 0xDC00 && d < 0xE000) { c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00); i += 2; }
            }
            k += put_utf8(o + k, c);
        }
    } else {
        vb_wchar *w = malloc(sizeof(vb_wchar) * (size_t)(n + 1));
        int m = vb_cp_decode(cp, b, n, w);
        o = malloc((size_t)m * 3 + 1);
        for (int i = 0; i < m; i++) k += put_utf8(o + k, w[i]);
        free(w);
    }
    o[k] = 0;
    if (len) *len = k;
    return o;
}
/* Jet 3.5: the text of a file in the OEM code page as OemToChar gives it - a character the ANSI code page does not
 * have as Windows' best fit, else '_' (VB6 oracle DEV-28 i11: box drawing - + _ L T); in place (UTF-8, shorter) */
void isam_oem35(isrc *s, int cp, char *u8, int *len)
{
    if (!s || !s->jet35 || cp == vb_codepage || !u8) return;
    int n = len ? *len : (int)strlen(u8), k = 0;
    for (int i = 0; i < n;) {
        int used, c = get_utf8((const unsigned char *)u8 + i, n - i, &used);
        i += used;
        if (c >= 0x80 && c < 0x10000 && vb_cp_code(vb_codepage, (vb_wchar)c, 0) < 0) {
            int b = vb_cp_code(vb_codepage, (vb_wchar)c, 1);
            if (b >= 0 && b < 0x100) { unsigned char bb = (unsigned char)b; vb_wchar w; vb_cp_decode(vb_codepage, &bb, 1, &w); c = w; }
            else c = '_';
        }
        k += put_utf8(u8 + k, (unsigned)c);
    }
    u8[k] = 0;
    if (len) *len = k;
}
unsigned char *isam_encode(int cp, const char *u8, int n, int *len)
{
    if (n < 0) n = (int)strlen(u8);
    unsigned char *o;
    int k = 0;
    if (cp == 65001) {
        o = malloc((size_t)n + 1); memcpy(o, u8, (size_t)n); k = n;
    } else {
        vb_wchar *w = malloc(sizeof(vb_wchar) * (size_t)(n * 2 + 1));
        int m = 0;
        for (int i = 0; i < n;) {
            int used; unsigned c = (unsigned)get_utf8((const unsigned char *)u8 + i, n - i, &used);
            i += used;
            if (c >= 0x10000) { c -= 0x10000; w[m++] = (vb_wchar)(0xD800 + (c >> 10)); w[m++] = (vb_wchar)(0xDC00 + (c & 0x3FF)); }
            else w[m++] = (vb_wchar)c;
        }
        if (cp == 1200) {
            o = malloc((size_t)m * 2 + 1);
            for (int i = 0; i < m; i++) { o[k++] = (unsigned char)(w[i] & 0xFF); o[k++] = (unsigned char)(w[i] >> 8); }
        } else {
            o = malloc((size_t)m * 2 + 1);
            k = vb_cp_encode(cp, w, m, o);
        }
        free(w);
    }
    o[k] = 0;
    if (len) *len = k;
    return o;
}

/* ---------------------------------------------------------------- files */
int isam_stat(const char *path, long long *sz, long long *mt)
{
#ifdef _WIN32
    long long s, m;
    if (vbos_stat(path, &s, &m, 0)) return -1;
    if (sz) *sz = s;
    if (mt) *mt = m;
    return 0;
#else
    struct stat st;
    if (stat(path, &st)) return -1;
    if (sz) *sz = (long long)st.st_size;
    if (mt) *mt = (long long)st.st_mtim.tv_sec * 1000000000LL + st.st_mtim.tv_nsec;
    return 0;
#endif
}
int isam_file_exists(const char *path) { long long s; return isam_stat(path, &s, 0) == 0; }
char *isam_join(const char *dir, const char *name)
{
    size_t a = strlen(dir), b = strlen(name);
    char *r = malloc(a + b + 2);
    memcpy(r, dir, a);
#ifdef _WIN32
    char sep = '\\';
#else
    char sep = '/';
#endif
    size_t k = a;
    if (a && dir[a - 1] != '/' && dir[a - 1] != '\\') r[k++] = sep;
    memcpy(r + k, name, b); r[k + b] = 0;
    return r;
}

/* ---------------------------------------------------------------- numbers */
int isam_parse_num(const char *s, char dec, char grp, const char *cursym, double *out, int *flags)
{
    int f = 0;
    while (*s == ' ' || *s == '\t') s++;
    int neg = 0, paren = 0;
    const char *p = s;
    char buf[400]; int k = 0, digits = 0, seendec = 0, exp = 0;
    size_t cl = cursym ? strlen(cursym) : 0;
    if (*p == '(') { paren = 1; p++; }
    for (; *p; ) {
        if (cl && !strncmp(p, cursym, cl)) { f |= 4; p += cl; continue; }
        unsigned char c = (unsigned char)*p;
        if (c == ' ' || c == 0xA0) { p++; continue; }
        if (c == 0xC2 && (unsigned char)p[1] == 0xA0) { p += 2; continue; }
        if ((c == '-' || c == '+') && !digits && !seendec && k == 0) { if (c == '-') neg = !neg; p++; continue; }
        if ((c == '-') && (digits || seendec) && !p[1]) { neg = !neg; p++; continue; }   /* 12- */
        if (c >= '0' && c <= '9') { if (k < 380) buf[k++] = (char)c; digits++; p++; continue; }
        if (c == (unsigned char)dec && !seendec && !exp) { seendec = 1; f |= 1; if (k < 380) buf[k++] = '.'; p++; continue; }
        if (c == (unsigned char)grp && !seendec && !exp && digits) { f |= 2; p++; continue; }
        if ((c == 'e' || c == 'E') && digits && !exp && (isdigit((unsigned char)p[1]) || ((p[1] == '-' || p[1] == '+') && isdigit((unsigned char)p[2])))) {
            exp = 1; f |= 1; buf[k++] = 'e'; p++; if (*p == '-' || *p == '+') buf[k++] = *p++; continue;
        }
        if (c == ')' && paren) { paren = 2; p++; continue; }
        return -1;
    }
    if (!digits || paren == 1) return -1;
    buf[k] = 0;
    double v = strtod(buf, 0);
    if (neg || paren == 2) v = -v;
    *out = v;
    if (flags) *flags = f;
    return 0;
}

/* days from 1899-12-30 */
static long days_civil(long y, int m, int d)
{
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468 + 25569;  /* 1970-01-01 is 25569 */
}
static void civil_of(long z, int *y, int *m, int *d)
{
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
static int mdays(int y, int m)
{
    static const int md[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m == 2) return (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 29 : 28;
    return md[m - 1];
}
static int valid_ymd(int y, int m, int d) { return y >= 100 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= mdays(y, m); }

int isam_parse_date(const char *s, double *out, int *hastime)
{
    while (*s == ' ') s++;
    int nums[3], nn = 0, ylen[3] = { 0, 0, 0 };
    const char *p = s;
    int ht = 0;
    double frac = 0;
    /* the date part: up to three numbers separated by / - . */
    while (nn < 3 && isdigit((unsigned char)*p)) {
        int v = 0, l = 0;
        while (isdigit((unsigned char)*p)) { v = v * 10 + (*p - '0'); p++; l++; if (l > 8) return -1; }
        if (*p == ':' && nn == 0) { p -= l; break; }          /* a time only */
        nums[nn] = v; ylen[nn] = l; nn++;
        if (nn < 3 && (*p == '/' || *p == '-' || *p == '.') && isdigit((unsigned char)p[1])) { p++; continue; }
        break;
    }
    if (nn == 1 || nn == 2) return -1;                         /* (VB would take d/M; Jet wants a whole date) */
    long day = 0;
    int havedate = 0;
    if (nn == 3) {
        int y, m, d, ok = 0;
        int order = 0;                                         /* 0 d/M/y, 1 M/d/y, 2 y/M/d */
        const char *sd = vb_lc_sdate ? vb_lc_sdate : "M/d/yyyy";
        if (sd[0] == 'd' || sd[0] == 'D') order = 0; else if (sd[0] == 'y' || sd[0] == 'Y') order = 2; else order = 1;
        if (ylen[0] >= 3) order = 2;
        int tries[3] = { order, order == 0 ? 1 : 0, 2 };
        for (int t = 0; t < 3 && !ok; t++) {
            int o = tries[t], yl;
            if (o == 0) { d = nums[0]; m = nums[1]; y = nums[2]; yl = ylen[2]; }
            else if (o == 1) { m = nums[0]; d = nums[1]; y = nums[2]; yl = ylen[2]; }
            else { y = nums[0]; m = nums[1]; d = nums[2]; yl = ylen[0]; }
            if (yl <= 2) y += y < 30 ? 2000 : 1900;
            if (valid_ymd(y, m, d)) ok = 1;
        }
        if (!ok) return -1;
        day = days_civil(y, m, d);
        havedate = 1;
        while (*p == ' ' || *p == 'T') p++;
    }
    /* the time */
    if (isdigit((unsigned char)*p)) {
        int h = 0, mi = 0, se = 0, l = 0;
        while (isdigit((unsigned char)*p)) { h = h * 10 + (*p - '0'); p++; if (++l > 2) return -1; }
        if (*p != ':') return -1;
        p++; l = 0;
        while (isdigit((unsigned char)*p)) { mi = mi * 10 + (*p - '0'); p++; if (++l > 2) return -1; }
        if (!l) return -1;
        if (*p == ':') {
            p++; l = 0;
            while (isdigit((unsigned char)*p)) { se = se * 10 + (*p - '0'); p++; if (++l > 2) return -1; }
            if (!l) return -1;
        }
        while (*p == ' ') p++;
        if (*p) {
            /* AM / PM, or the symbols of the locale */
            int pm = -1;
            if (!strncasecmp(p, "AM", 2) || !strncasecmp(p, "A", 1)) pm = 0;
            if (!strncasecmp(p, "PM", 2) || !strncasecmp(p, "P", 1)) pm = 1;
            if (vb_lc_am && *vb_lc_am && !strncmp(p, vb_lc_am, strlen(vb_lc_am))) pm = 0;
            if (vb_lc_pm && *vb_lc_pm && !strncmp(p, vb_lc_pm, strlen(vb_lc_pm))) pm = 1;
            if (pm < 0) return -1;
            if (h > 12) return -1;
            if (pm == 1 && h < 12) h += 12;
            if (pm == 0 && h == 12) h = 0;
            p += pm == 1 ? (vb_lc_pm && !strncmp(p, vb_lc_pm, strlen(vb_lc_pm)) ? strlen(vb_lc_pm) : (toupper((unsigned char)p[1]) == 'M' ? 2 : 1))
                         : (vb_lc_am && !strncmp(p, vb_lc_am, strlen(vb_lc_am)) ? strlen(vb_lc_am) : (toupper((unsigned char)p[1]) == 'M' ? 2 : 1));
            while (*p == ' ') p++;
        }
        if (h > 23 || mi > 59 || se > 59) return -1;
        frac = (h * 3600 + mi * 60 + se) / 86400.0;
        ht = 1;
    }
    if (*p) return -1;
    if (!havedate && !ht) return -1;
    double v = (double)day;
    if (v >= 0) v += frac; else v -= frac;
    *out = v;
    if (hastime) *hastime = ht;
    return 0;
}

/* a date in a picture of Windows (d dd M MM yyyy yy h hh H HH m mm s ss tt) or of a schema.ini (VB's: mm is the
 * month unless it follows the hours, n / nn the minutes) */
void isam_fmt_date(double v, const char *fmt, char *out, int cap)
{
    long day = (long)floor(v);
    double fr = fabs(v - (double)(long)v);
    if (v < 0) day = (long)ceil(v);
    int y, m, d;
    civil_of(day, &y, &m, &d);
    long secs = (long)floor(fr * 86400.0 + 0.5);
    if (secs >= 86400) secs = 86399;
    int H = (int)(secs / 3600), Mi = (int)(secs / 60 % 60), S = (int)(secs % 60);
    int k = 0, afterh = 0;
    for (const char *p = fmt; *p && k < cap - 16;) {
        char c = *p;
        int n = 1;
        while (p[n] == c) n++;
        if (c == '\'') {                                   /* a literal */
            p++;
            while (*p && *p != '\'' && k < cap - 2) out[k++] = *p++;
            if (*p) p++;
            continue;
        }
        switch (c) {
        case 'd': if (n >= 3) { const char *dn = vb_lc_day((int)((day + 6) % 7 + 7) % 7, n == 3); k += snprintf(out + k, (size_t)(cap - k), "%s", dn ? dn : ""); }
                  else k += snprintf(out + k, (size_t)(cap - k), n == 2 ? "%02d" : "%d", d);
                  break;
        case 'M': if (n >= 3) { const char *mn = vb_lc_month(m, n == 3 ? 1 : 0); k += snprintf(out + k, (size_t)(cap - k), "%s", mn ? mn : ""); }
                  else k += snprintf(out + k, (size_t)(cap - k), n == 2 ? "%02d" : "%d", m);
                  break;
        case 'm': if (afterh) { k += snprintf(out + k, (size_t)(cap - k), n == 2 ? "%02d" : "%d", Mi); afterh = 0; }
                  else k += snprintf(out + k, (size_t)(cap - k), n == 2 ? "%02d" : "%d", m);
                  break;
        case 'n': k += snprintf(out + k, (size_t)(cap - k), n == 2 ? "%02d" : "%d", Mi); break;
        case 'y': if (n >= 3) k += snprintf(out + k, (size_t)(cap - k), "%04d", y); else k += snprintf(out + k, (size_t)(cap - k), "%02d", y % 100); break;
        case 'h': { int h12 = H % 12; if (!h12) h12 = 12; k += snprintf(out + k, (size_t)(cap - k), n == 2 ? "%02d" : "%d", h12); afterh = 1; break; }
        case 'H': k += snprintf(out + k, (size_t)(cap - k), n == 2 ? "%02d" : "%d", H); afterh = 1; break;
        case 's': k += snprintf(out + k, (size_t)(cap - k), n == 2 ? "%02d" : "%d", S); break;
        case 't': k += snprintf(out + k, (size_t)(cap - k), "%s", H < 12 ? (vb_lc_am ? vb_lc_am : "AM") : (vb_lc_pm ? vb_lc_pm : "PM")); break;
        default:
            for (int i = 0; i < n && k < cap - 1; i++) out[k++] = c;
        }
        p += n;
    }
    out[k] = 0;
}

void isam_fmt_num(double v, int digits, char dec, char *out, int cap)
{
    char b[400];
    snprintf(b, sizeof b, "%.*f", digits, v);
    if (!strcmp(b, "-0.00") || !strcmp(b, "-0")) memmove(b, b + 1, strlen(b));
    for (char *p = b; *p; p++) if (*p == '.') *p = dec;
    snprintf(out, (size_t)cap, "%s", b);
}

/* the shortest text of a number with 15 digits, as CStr gives it (the regional separator) */
static void real_text(double v, char *out, int cap)
{
    char b[64];
    vb_fmt_real(v, 15, VB_FMT_LOCALE, b);
    snprintf(out, (size_t)cap, "%s", b);
}
void isam_cstr(const ival *v, char *out, int cap)
{
    switch (v->k) {
    case IV_NULL: out[0] = 0; return;
    case IV_INT: snprintf(out, (size_t)cap, "%lld", v->i); return;
    case IV_DBL: real_text(v->d, out, cap); return;
    case IV_CY: real_text((double)v->i / 10000.0, out, cap); return;
    case IV_BOOL: snprintf(out, (size_t)cap, "%d", v->i ? -1 : 0); return;
    case IV_DATE: {
        double d = v->d;
        double ip = d < 0 ? ceil(d) : floor(d), fr = fabs(d - ip);
        char a[128] = "", b[128] = "";
        if (ip != 0 || fr == 0) isam_fmt_date(d, vb_lc_sdate ? vb_lc_sdate : "M/d/yyyy", a, sizeof a);
        if (fr != 0) isam_fmt_date(d, vb_lc_ltime ? vb_lc_ltime : "h:mm:ss tt", b, sizeof b);
        snprintf(out, (size_t)cap, "%s%s%s", a, *a && *b ? " " : "", b);
        return;
    }
    case IV_TEXT: case IV_BIN: snprintf(out, (size_t)cap, "%.*s", v->n, v->s ? v->s : ""); return;
    }
    out[0] = 0;
}
