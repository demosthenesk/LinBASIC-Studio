/* isamtext.c - the Text ISAM of Jet 4.0 (phase 28): a folder is the database, each .txt .csv .tab .asc file in it a
 * table ("a#csv"), schema.ini describes them (Format, ColNameHeader, MaxScanRows, CharacterSet, DateTimeFormat,
 * DecimalSymbol, Col1 ...). Rows are read and added; changing or deleting one is refused (3616 / 3617).
 * As VB6 shows it (VB-TESTS/DEV-28 i1, i2; Greek Windows 7): the types guessed from the first 25 rows (the majority,
 * a quoted value is text), the numbers and dates of the regional settings, what it writes.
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
enum { F_CSV = 0, F_TAB, F_DELIM, F_FIXED };

typedef struct cspec { char name[256]; int type, size, width; } cspec;
typedef struct tspec {
    int section;                        /* schema.ini has a section for the file */
    int fmt; char delim;
    int hdr, maxscan, cp;
    char dec, tdelim;                   /* DecimalSymbol (0: the regional one), TextDelimiter */
    char dtfmt[64];
    int digits;
    char cursym[16];
    cspec *cs; int ncs;
} tspec;

typedef struct tfile {                  /* itab.fmt */
    tspec sp;
    int endnl;                          /* the file ends with a line break */
    int empty;                          /* the file has nothing (not even a header) */
    char **add; int nadd;               /* the lines added, written by the commit */
    int nrec;                           /* the rows in the file */
} tfile;

static const char *const EXTS[] = { "txt", "csv", "tab", "asc", 0 };
static int ext_ok(const char *file)
{
    const char *d = strrchr(file, '.');
    if (!d) return 0;
    for (int i = 0; EXTS[i]; i++) if (!strcasecmp(d + 1, EXTS[i])) return 1;
    return 0;
}

/* ---------------------------------------------------------------- schema.ini */
typedef struct ini { char *text; } ini;
static char *read_all(const char *path, long *n)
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
static char *ini_path(isrc *s) { return isam_join(s->path, "schema.ini"); }
/* schema.ini as the program named its folder (Jet's messages) */
static void ini_shown(isrc *s, char *out, int cap)
{
    const char *p = s->shown;
    size_t n = strlen(p);
    int fwd = strchr(p, '/') && !strchr(p, '\\');
    snprintf(out, (size_t)cap, "%s%sschema.ini", p, n && (p[n - 1] == '\\' || p[n - 1] == '/') ? "" : fwd ? "/" : "\\");
}

/* the lines of a section (name: the file), each "key=value"; returns the count, *lines malloc'd */
static int ini_section(isrc *s, const char *file, char ***lines)
{
    *lines = 0;
    char *p = ini_path(s);
    long n;
    char *raw = read_all(p, &n);
    free(p);
    if (!raw) return -1;
    int dl;
    char *t = isam_decode(vb_codepage, (unsigned char *)raw, (int)n, &dl);
    free(raw);
    int found = 0, cnt = 0;
    char *save = 0;
    for (char *ln = strtok_r(t, "\r\n", &save); ln; ln = strtok_r(0, "\r\n", &save)) {
        while (*ln == ' ' || *ln == '\t') ln++;
        if (*ln == '[') {
            char *e = strchr(ln, ']');
            if (found) break;
            if (e) { *e = 0; if (!strcasecmp(ln + 1, file)) found = 1; }
            continue;
        }
        if (!found || !*ln || *ln == ';') continue;
        *lines = realloc(*lines, sizeof(char *) * (size_t)(cnt + 1));
        (*lines)[cnt++] = strdup(ln);
    }
    free(t);
    return found ? cnt : -1;
}
static void free_lines(char **l, int n) { for (int i = 0; i < n; i++) free(l[i]); free(l); }

static int type_of_name(const char *t, int *size)
{
    static const struct { const char *n; int t, s; } T[] = {
        { "Bit", dbBoolean, 1 }, { "Byte", dbByte, 1 }, { "Short", dbInteger, 2 }, { "Long", dbLong, 4 },
        { "Integer", dbLong, 4 }, { "Currency", dbCurrency, 8 }, { "Single", dbSingle, 4 }, { "Double", dbDouble, 8 },
        { "Float", dbDouble, 8 }, { "DateTime", dbDate, 8 }, { "Date", dbDate, 8 }, { "Text", dbText, 255 },
        { "Char", dbText, 255 }, { "Memo", dbMemo, 0 }, { "LongChar", dbMemo, 0 }, { 0, 0, 0 } };
    for (int i = 0; T[i].n; i++) if (!strcasecmp(t, T[i].n)) { *size = T[i].s; return T[i].t; }
    return 0;
}
static const char *name_of_type(int t)
{
    switch (t) {
    case dbBoolean: return "Bit"; case dbByte: return "Byte"; case dbInteger: return "Short"; case dbLong: return "Integer";
    case dbCurrency: return "Currency"; case dbSingle: return "Single"; case dbDouble: return "Float"; case dbDate: return "Date";
    case dbMemo: return "LongChar";
    }
    return "Char";
}

static void spec_default(tspec *sp)
{
    memset(sp, 0, sizeof *sp);
    sp->fmt = F_CSV; sp->delim = ',';
    sp->hdr = 1; sp->maxscan = 25; sp->cp = vb_codepage;
    sp->tdelim = '"';
    sp->digits = 2;
    snprintf(sp->cursym, sizeof sp->cursym, "%s", vb_lc_cursym ? vb_lc_cursym : "$");
}
static int truthy(const char *v) { return !strcasecmp(v, "True") || !strcasecmp(v, "Yes") || !strcmp(v, "1") || !strcasecmp(v, "On"); }
static void spec_read(isrc *s, const char *file, tspec *sp)
{
    spec_default(sp);
    char **l; int n = ini_section(s, file, &l);
    if (n < 0) return;
    sp->section = 1;
    for (int i = 0; i < n; i++) {
        char *eq = strchr(l[i], '=');
        if (!eq) continue;
        *eq = 0;
        char *k = l[i], *v = eq + 1;
        size_t kl = strlen(k);
        while (kl && k[kl - 1] == ' ') k[--kl] = 0;
        while (*v == ' ') v++;
        if (!strcasecmp(k, "Format")) {
            if (!strcasecmp(v, "CSVDelimited")) { sp->fmt = F_CSV; sp->delim = ','; }
            else if (!strcasecmp(v, "TabDelimited")) { sp->fmt = F_TAB; sp->delim = '\t'; }
            else if (!strcasecmp(v, "FixedLength")) { sp->fmt = F_FIXED; sp->delim = 0; }
            else if (!strncasecmp(v, "Delimited(", 10)) { sp->fmt = F_DELIM; sp->delim = v[10] && v[10] != ')' ? v[10] : ','; }
        } else if (!strcasecmp(k, "ColNameHeader")) sp->hdr = truthy(v);
        else if (!strcasecmp(k, "MaxScanRows")) sp->maxscan = atoi(v);
        else if (!strcasecmp(k, "CharacterSet")) {
            if (!strcasecmp(v, "ANSI")) sp->cp = vb_codepage;
            else if (!strcasecmp(v, "OEM")) sp->cp = isam_oem_cp();
            else if (!strcasecmp(v, "UNICODE")) sp->cp = 1200;
            else if (atoi(v) > 0) sp->cp = atoi(v);
        } else if (!strcasecmp(k, "DecimalSymbol")) sp->dec = *v;
        else if (!strcasecmp(k, "TextDelimiter")) sp->tdelim = !strcasecmp(v, "none") ? 0 : *v;
        else if (!strcasecmp(k, "DateTimeFormat")) snprintf(sp->dtfmt, sizeof sp->dtfmt, "%s", v);
        else if (!strcasecmp(k, "NumberDigits")) sp->digits = atoi(v);
        else if (!strcasecmp(k, "CurrencySymbol")) snprintf(sp->cursym, sizeof sp->cursym, "%s", v);
        else if (!strncasecmp(k, "Col", 3) && isdigit((unsigned char)k[3])) {
            int no = atoi(k + 3);
            if (no < 1 || no > 255) continue;
            if (no > sp->ncs) {
                sp->cs = realloc(sp->cs, sizeof(cspec) * (size_t)no);
                memset(sp->cs + sp->ncs, 0, sizeof(cspec) * (size_t)(no - sp->ncs));
                sp->ncs = no;
            }
            cspec *c = &sp->cs[no - 1];
            /* Name Type [Width n]; the name may be quoted */
            char *p = v;
            if (*p == '"') { char *e = strchr(p + 1, '"'); if (e) { snprintf(c->name, sizeof c->name, "%.*s", (int)(e - p - 1), p + 1); p = e + 1; } }
            else {
                /* the name runs to the last word that is a type */
                char *words[16]; int nw = 0;
                char *q = p;
                while (*q && nw < 16) { while (*q == ' ') q++; if (!*q) break; words[nw++] = q; while (*q && *q != ' ') q++; }
                int ti = -1;
                for (int w = 1; w < nw; w++) { char tb[32]; int sz; int L = 0; while (words[w][L] && words[w][L] != ' ' && L < 31) { tb[L] = words[w][L]; L++; } tb[L] = 0; if (type_of_name(tb, &sz)) { ti = w; break; } }
                if (ti < 0) { snprintf(c->name, sizeof c->name, "%s", p); p = p + strlen(p); }
                else { int L = (int)(words[ti] - p); while (L > 0 && p[L - 1] == ' ') L--; snprintf(c->name, sizeof c->name, "%.*s", L, p); p = words[ti]; }
            }
            while (*p == ' ') p++;
            char tb[32] = ""; int L = 0;
            while (*p && *p != ' ' && L < 31) tb[L++] = *p++;
            tb[L] = 0;
            int sz = 255;
            c->type = type_of_name(tb, &sz);
            if (!c->type) { c->type = dbText; sz = 255; }
            c->size = sz;
            while (*p == ' ') p++;
            if (!strncasecmp(p, "Width", 5)) { c->width = atoi(p + 5); if (c->type == dbText) c->size = c->width; }
        }
    }
    free_lines(l, n);
}

/* the file of a table name ("a#csv", "a.csv"); 0 when it has no extension */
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
/* the file in the folder with that name, without case: its name as it is on the disk */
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

static int txt_tables(isrc *s, char ***names)
{
    vbos_dir *d = vbos_opendir(s->path);
    if (!d) return 0;
    int n = 0, isdir;
    const char *f;
    while ((f = vbos_readdir(d, &isdir)) != 0) {
        if (isdir || !ext_ok(f)) continue;
        char nm[1024];
        name_of(f, nm, sizeof nm);
        *names = realloc(*names, sizeof(char *) * (size_t)(n + 1));
        (*names)[n++] = strdup(nm);
    }
    vbos_closedir(d);
    return n;
}
static int txt_table_name(isrc *s, const char *given, char *out, int cap)
{
    char f[1024], real[1024];
    if (!file_of(given, f, sizeof f)) return 0;
    if (!find_file(s, f, real, sizeof real)) return 0;
    name_of(real, out, cap);
    return 1;
}

/* ---------------------------------------------------------------- reading */
typedef struct fld { char *s; int n; int quoted; } fld;
typedef struct rec { fld *f; int nf; } rec;

/* the records of a delimited text: fields, quotes ("" in them), line breaks inside quotes */
static int split_delim(const char *t, int n, char delim, char q, rec **out, int *endnl)
{
    int nr = 0, cap = 0;
    *out = 0;
    int i = 0;
    *endnl = n > 0 && (t[n - 1] == '\n' || t[n - 1] == '\r');
    while (i < n) {
        rec r = { 0, 0 };
        int fcap = 0;
        for (;;) {
            fld f = { 0, 0, 0 };
            char *b = malloc((size_t)(n - i) + 1); int k = 0;
            while (i < n && t[i] == ' ' && delim != ' ' && q && i + 1 < n && 0) i++;
            if (q && i < n && t[i] == q) {
                f.quoted = 1; i++;
                while (i < n) {
                    if (t[i] == q) { if (i + 1 < n && t[i + 1] == q) { b[k++] = q; i += 2; continue; } i++; break; }
                    b[k++] = t[i++];
                }
                while (i < n && t[i] != delim && t[i] != '\n' && t[i] != '\r') b[k++] = t[i++];   /* (after the quote) */
            } else {
                while (i < n && t[i] != delim && t[i] != '\n' && t[i] != '\r') b[k++] = t[i++];
            }
            b[k] = 0; f.s = b; f.n = k;
            if (r.nf >= fcap) { fcap = fcap ? fcap * 2 : 8; r.f = realloc(r.f, sizeof(fld) * (size_t)fcap); }
            r.f[r.nf++] = f;
            if (i < n && t[i] == delim) { i++; continue; }
            break;
        }
        if (i < n && t[i] == '\r') i++;
        if (i < n && t[i] == '\n') i++;
        if (nr >= cap) { cap = cap ? cap * 2 : 64; *out = realloc(*out, sizeof(rec) * (size_t)cap); }
        (*out)[nr++] = r;
    }
    return nr;
}
static void free_recs(rec *r, int n)
{
    for (int i = 0; i < n; i++) { for (int k = 0; k < r[i].nf; k++) free(r[i].f[k].s); free(r[i].f); }
    free(r);
}
/* the records of a fixed-length text: each line cut at the widths */
static int split_fixed(const char *t, int n, cspec *cs, int ncs, rec **out, int *endnl)
{
    int nr = 0, cap = 0, i = 0;
    *out = 0;
    *endnl = n > 0 && (t[n - 1] == '\n' || t[n - 1] == '\r');
    while (i < n) {
        int s = i;
        while (i < n && t[i] != '\n' && t[i] != '\r') i++;
        int e = i;
        if (i < n && t[i] == '\r') i++;
        if (i < n && t[i] == '\n') i++;
        rec r = { calloc((size_t)ncs, sizeof(fld)), ncs };
        int p = s;
        for (int c = 0; c < ncs; c++) {
            /* the widths count characters: step over UTF-8 sequences */
            int q = p, w = 0;
            while (q < e && w < cs[c].width) { unsigned char ch = (unsigned char)t[q]; q += ch < 0x80 ? 1 : ch < 0xE0 ? 2 : ch < 0xF0 ? 3 : 4; w++; }
            if (q > e) q = e;
            int a = p, b = q;
            while (a < b && t[a] == ' ') a++;
            while (b > a && t[b - 1] == ' ') b--;
            r.f[c].s = malloc((size_t)(b - a) + 1);
            memcpy(r.f[c].s, t + a, (size_t)(b - a)); r.f[c].s[b - a] = 0; r.f[c].n = b - a;
            p = q;
        }
        if (nr >= cap) { cap = cap ? cap * 2 : 64; *out = realloc(*out, sizeof(rec) * (size_t)cap); }
        (*out)[nr++] = r;
    }
    return nr;
}

enum { V_EMPTY = 0, V_LONG, V_DBL, V_CUR, V_DATE, V_TEXT };
static int classify(const fld *f, char dec, char grp, const char *cursym, double *num)
{
    if (!f->n) return V_EMPTY;
    if (f->quoted) return V_TEXT;
    int fl;
    if (!isam_parse_num(f->s, dec, grp, cursym, num, &fl)) {
        if (fl & 4) return V_CUR;
        if (fl & 3) return V_DBL;
        if (*num >= -2147483648.0 && *num <= 2147483647.0) return V_LONG;
        return V_DBL;
    }
    double d; int ht;
    if (!isam_parse_date(f->s, &d, &ht)) return V_DATE;
    return V_TEXT;
}

static char eff_dec(const tspec *sp) { return sp->dec ? sp->dec : vb_lc_dec; }
static char eff_grp(const tspec *sp)
{
    char d = eff_dec(sp);
    char g = vb_lc_grp;
    if (g == d) g = d == '.' ? ',' : '.';
    return g;
}

/* a value of the file as the type of its column; a value that is not of the type: text kept (Jet: 3349 when read) */
static void convert(const fld *f, int type, const tspec *sp, ival *v)
{
    memset(v, 0, sizeof *v);
    if (!f->n) return;
    double num;
    int fl;
    switch (type) {
    case dbText: case dbMemo: iv_text(v, f->s, f->n); return;
    case dbBoolean:
        if (!strcasecmp(f->s, "True") || !strcasecmp(f->s, "Yes") || !strcasecmp(f->s, "On")) { v->k = IV_BOOL; v->i = 1; return; }
        if (!strcasecmp(f->s, "False") || !strcasecmp(f->s, "No") || !strcasecmp(f->s, "Off")) { v->k = IV_BOOL; v->i = 0; return; }
        if (!isam_parse_num(f->s, eff_dec(sp), eff_grp(sp), sp->cursym, &num, &fl)) { v->k = IV_BOOL; v->i = num != 0; return; }
        break;
    case dbDate: {
        double d; int ht;
        if (sp->dtfmt[0]) {
            /* a DateTimeFormat: the digits of the picture (yyyy mm dd hh nn ss) */
            int y = 0, m = 0, dd = 0, h = 0, mi = 0, se = 0, ok = 1;
            const char *p = sp->dtfmt, *q = f->s;
            int afterh = 0;
            while (*p && ok) {
                char c = (char)tolower((unsigned char)*p); int n = 1;
                while (tolower((unsigned char)p[n]) == c) n++;
                if (strchr("ymdhns", c)) {
                    int val = 0, L = 0;
                    int want = n == 1 ? 2 : n;
                    while (L < want && isdigit((unsigned char)*q)) { val = val * 10 + (*q - '0'); q++; L++; if (n == 1 && !isdigit((unsigned char)*q)) break; }
                    if (!L) ok = 0;
                    if (c == 'y') y = val < 100 && n <= 2 ? val + (val < 30 ? 2000 : 1900) : val;
                    else if (c == 'm') { if (afterh) mi = val; else m = val; }
                    else if (c == 'd') dd = val;
                    else if (c == 'h') { h = val; afterh = 1; }
                    else if (c == 'n') mi = val;
                    else if (c == 's') se = val;
                    p += n;
                } else { if (*q == *p) q++; p++; }
            }
            if (ok && y && m && dd) {
                char b[64]; snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02d", y, m, dd, h, mi, se);
                if (!isam_parse_date(b, &d, &ht)) { v->k = IV_DATE; v->d = d; return; }
            }
        }
        if (!isam_parse_date(f->s, &d, &ht)) { v->k = IV_DATE; v->d = d; return; }
        break;
    }
    default:
        if (!isam_parse_num(f->s, eff_dec(sp), eff_grp(sp), sp->cursym, &num, &fl)) {
            switch (type) {
            case dbByte: if (num < 0 || num > 255) break; v->k = IV_INT; v->i = (long long)floor(num + 0.5); return;
            case dbInteger: if (num < -32768 || num > 32767) break; v->k = IV_INT; v->i = (long long)floor(num + 0.5); return;
            case dbLong: if (num < -2147483648.0 || num > 2147483647.0) break; v->k = IV_INT; v->i = (long long)floor(num + 0.5); return;
            case dbCurrency: v->k = IV_CY; v->i = (long long)llround(num * 10000.0); return;
            default: v->k = IV_DBL; v->d = num; return;
            }
        }
    }
    iv_text(v, f->s, f->n);                     /* (not of the column's type) */
}

static int is_bad(isrc *s, const char *f)
{
    for (int i = 0; i < s->nbad; i++) if (!strcasecmp(s->bad[i], f)) return 1;
    return 0;
}
static int txt_read(isrc *s, const char *name, itab **out, char *msg, int cap)
{
    char f[1024], real[1024];
    if (!file_of(name, f, sizeof f)) return 0;
    if (!find_file(s, f, real, sizeof real) && is_bad(s, f))
        return isam_err(msg, cap, 3024, "Could not find file ''.");
    if (!find_file(s, f, real, sizeof real))
        return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", f);
    if (!ext_ok(real)) return isam_err(msg, cap, 3027, "Cannot update.  Database or object is read-only.");
    char tn[1024];
    name_of(real, tn, sizeof tn);
    char *path = isam_join(s->path, real);
    itab *t = isam_tab_new(s, tn, path);
    tfile *tf = calloc(1, sizeof *tf);
    t->fmt = tf;
    t->noupd = t->nodel = 1;
    isam_stat(path, &t->sz, &t->mt);
    tspec *sp = &tf->sp;
    spec_read(s, real, sp);
    long n = 0;
    char *raw = read_all(path, &n);
    free(path);
    if (!raw) raw = calloc(1, 1);
    int dl;
    const unsigned char *rb = (unsigned char *)raw; int rn = (int)n;
    if (sp->cp == 1200 && rn >= 2 && rb[0] == 0xFF && rb[1] == 0xFE) { rb += 2; rn -= 2; }
    if (rn >= 3 && rb[0] == 0xEF && rb[1] == 0xBB && rb[2] == 0xBF && (sp->cp == 65001)) { rb += 3; rn -= 3; }
    char *txt = isam_decode(sp->cp, rb, rn, &dl);
    free(raw);
    tf->empty = dl == 0;
    if (sp->section && sp->fmt != F_FIXED && (sp->delim == eff_dec(sp) || (sp->tdelim && sp->delim == sp->tdelim))) {
        t->err = 3441;
        snprintf(t->msg, sizeof t->msg, "Text file specification field separator matches decimal separator or text delimiter.");
        free(txt);
        *out = t;
        return 0;
    }
    rec *rs = 0; int nr;
    if (sp->fmt == F_FIXED) {
        int widths = 0;
        for (int i = 0; i < sp->ncs; i++) if (sp->cs[i].width > 0) widths++;
        if (!widths) {
            char ip[1200]; ini_shown(s, ip, sizeof ip);
            t->err = 3443;
            snprintf(t->msg, sizeof t->msg, "The fixed width specification '%.440s' contains no column widths.", ip);
            free(txt);
            *out = t;
            return 0;
        }
        nr = split_fixed(txt, dl, sp->cs, sp->ncs, &rs, &tf->endnl);
    } else nr = split_delim(txt, dl, sp->delim, sp->tdelim, &rs, &tf->endnl);
    free(txt);
    int first = 0;
    /* the columns: the specs of schema.ini, else the header (F1 ... for those without a name) */
    int ncols = 0;
    for (int i = 0; i < nr; i++) if (rs[i].nf > ncols) ncols = rs[i].nf;
    if (sp->ncs > 0) ncols = sp->ncs > ncols ? sp->ncs : ncols;
    if (sp->hdr && nr > 0) first = 1;
    char (*names)[256] = calloc((size_t)(ncols ? ncols : 1), 256);
    for (int c = 0; c < ncols; c++) {
        if (c < sp->ncs && sp->cs[c].name[0]) snprintf(names[c], 256, "%s", sp->cs[c].name);
        else if (sp->hdr && nr > 0 && c < rs[0].nf && rs[0].f[c].n) snprintf(names[c], 256, "%s", rs[0].f[c].s);
        else snprintf(names[c], 256, "F%d", c + 1);
        /* (a name twice: the second gets the F name) */
        for (int k = 0; k < c; k++) if (!strcasecmp(names[k], names[c])) { snprintf(names[c], 256, "F%d", c + 1); break; }
    }
    /* the types: the specs, else the majority of the first MaxScanRows rows */
    char dec = eff_dec(sp), grp = eff_grp(sp);
    for (int c = 0; c < ncols; c++) {
        int type = 0, size = 0;
        if (c < sp->ncs && sp->cs[c].type) { type = sp->cs[c].type; size = sp->cs[c].size; }
        else {
            int votes[6] = { 0 }, maxlen = 0;
            int lim = sp->maxscan > 0 ? sp->maxscan : nr;
            for (int i = first, seen = 0; i < nr && seen < lim; i++, seen++) {
                if (c >= rs[i].nf) continue;
                double num;
                votes[classify(&rs[i].f[c], dec, grp, sp->cursym, &num)]++;
                int L = 0;
                for (int b = 0; b < rs[i].f[c].n; b++) if (((unsigned char)rs[i].f[c].s[b] & 0xC0) != 0x80) L++;
                if (L > maxlen) maxlen = L;
            }
            int numv = votes[V_LONG] + votes[V_DBL] + votes[V_CUR];
            if (!numv && !votes[V_DATE] && !votes[V_TEXT]) type = dbText;
            else if (numv >= votes[V_DATE] && numv > votes[V_TEXT]) type = votes[V_DBL] ? dbDouble : votes[V_CUR] && !votes[V_LONG] ? dbCurrency : votes[V_CUR] ? dbDouble : dbLong;
            else if (votes[V_DATE] > votes[V_TEXT] && votes[V_DATE] > numv) type = dbDate;
            else type = dbText;
            if (type == dbText) {
                /* longer than 255 in the rows scanned: a memo */
                int memo = 0;
                for (int i = first; i < nr; i++) if (c < rs[i].nf && rs[i].f[c].n > 255) {
                    int L = 0;
                    for (int b = 0; b < rs[i].f[c].n; b++) if (((unsigned char)rs[i].f[c].s[b] & 0xC0) != 0x80) L++;
                    if (L > 255) memo = 1;
                }
                if (memo) { type = dbMemo; size = maxlen * 2; } else size = 255;
            }
            if (!size) size = type == dbLong ? 4 : type == dbText ? 255 : 8;
        }
        if (type == dbByte) size = 1; else if (type == dbInteger) size = 2; else if (type == dbLong || type == dbSingle) size = 4;
        else if (type == dbBoolean) size = 1; else if (type == dbDouble || type == dbCurrency || type == dbDate) size = 8;
        icol *ic = isam_add_col(t, names[c], type, size);
        ic->attrs = type == dbText || type == dbMemo ? 2 : 1;
        ic->ft = c < sp->ncs && sp->cs[c].type ? 1 : 0;
        ic->width = c < sp->ncs ? sp->cs[c].width : 0;
    }
    free(names);
    for (int i = first; i < nr; i++) {
        irow *r = isam_add_row(t, i - first + 1);
        for (int c = 0; c < ncols; c++) {
            if (c >= rs[i].nf) continue;
            convert(&rs[i].f[c], t->cols[c].type, sp, &r->v[c]);
        }
    }
    tf->nrec = nr - first;
    free_recs(rs, nr);
    *out = t;
    return 0;
}

/* ---------------------------------------------------------------- writing */
static void jb_add(char **b, int *n, int *cap, const char *s, int len)
{
    if (len < 0) len = (int)strlen(s);
    if (*n + len + 1 > *cap) { *cap = (*n + len + 1) * 2; *b = realloc(*b, (size_t)*cap); }
    memcpy(*b + *n, s, (size_t)len); *n += len; (*b)[*n] = 0;
}
static void quoted(char **b, int *n, int *cap, const char *s, int len, char q)
{
    if (!q) { jb_add(b, n, cap, s, len); return; }
    char qs[2] = { q, 0 };
    jb_add(b, n, cap, qs, 1);
    for (int i = 0; i < len; i++) { if (s[i] == q) jb_add(b, n, cap, qs, 1); jb_add(b, n, cap, s + i, 1); }
    jb_add(b, n, cap, qs, 1);
}
static void cur_text(double v, const tspec *sp, char *out, int cap)
{
    char num[128];
    isam_fmt_num(fabs(v), sp->digits, eff_dec(sp), num, sizeof num);
    const char *pat = v < 0 ? (vb_lc_curneg ? vb_lc_curneg : "($n)") : (vb_lc_curpos ? vb_lc_curpos : "$n");
    int k = 0;
    for (const char *p = pat; *p && k < cap - 40; p++) {
        if (*p == 'n') k += snprintf(out + k, (size_t)(cap - k), "%s", num);
        else if (*p == '$') k += snprintf(out + k, (size_t)(cap - k), "%s", sp->cursym);
        else out[k++] = *p;
    }
    out[k] = 0;
}
/* a value of a row in the text of its column */
static void field_text(const icol *c, const ival *v, const tspec *sp, char *out, int cap, int *isq)
{
    *isq = 0;
    out[0] = 0;
    if (v->k == IV_NULL) return;
    switch (c->type) {
    case dbText: case dbMemo: isam_cstr(v, out, cap); *isq = 1; return;
    case dbBoolean: {
        int b = v->k == IV_TEXT ? (!strcasecmp(v->s, "True") || atoi(v->s) != 0) : v->k == IV_DBL || v->k == IV_DATE ? v->d != 0 : v->i != 0;
        snprintf(out, (size_t)cap, "%d", b ? 1 : 0); return;
    }
    case dbByte: case dbInteger: case dbLong: {
        long long x = v->k == IV_DBL || v->k == IV_DATE ? (long long)llround(v->d) : v->k == IV_CY ? (long long)llround(v->i / 10000.0) : v->i;
        if (v->k == IV_TEXT) x = atoll(v->s);
        snprintf(out, (size_t)cap, "%lld", x); return;
    }
    case dbCurrency: {
        double d = v->k == IV_CY ? v->i / 10000.0 : v->k == IV_DBL || v->k == IV_DATE ? v->d : (double)v->i;
        cur_text(d, sp, out, cap); return;
    }
    case dbSingle: case dbDouble: {
        double d = v->k == IV_CY ? v->i / 10000.0 : v->k == IV_DBL || v->k == IV_DATE ? v->d : (double)v->i;
        isam_fmt_num(d, sp->digits, eff_dec(sp), out, cap); return;
    }
    case dbDate: {
        double d = v->k == IV_DATE || v->k == IV_DBL ? v->d : (double)v->i;
        if (sp->dtfmt[0]) { isam_fmt_date(d, sp->dtfmt, out, cap); return; }
        char a[128], b[64];
        isam_fmt_date(d, vb_lc_sdate ? vb_lc_sdate : "M/d/yyyy", a, sizeof a);
        isam_fmt_date(d, "H:mm:ss", b, sizeof b);
        snprintf(out, (size_t)cap, "%s %s", a, b);
        return;
    }
    }
    isam_cstr(v, out, cap);
}
/* a record: its line (without the line break) */
static char *record_line(itab *t, ival *v, const tspec *sp)
{
    char *b = 0; int n = 0, cap = 0;
    jb_add(&b, &n, &cap, "", 0);
    for (int c = 0; c < t->ncols; c++) {
        char txt[4096]; int isq;
        field_text(&t->cols[c], &v[c], sp, txt, sizeof txt, &isq);
        if (sp->fmt == F_FIXED) {
            int w = t->cols[c].width > 0 ? t->cols[c].width : (int)strlen(txt);
            /* the width in characters */
            int L = 0, bytes = 0;
            const char *p = txt;
            while (p[bytes] && L < w) { unsigned char ch = (unsigned char)p[bytes]; bytes += ch < 0x80 ? 1 : ch < 0xE0 ? 2 : ch < 0xF0 ? 3 : 4; L++; }
            jb_add(&b, &n, &cap, txt, bytes);
            for (; L < w; L++) jb_add(&b, &n, &cap, " ", 1);
            continue;
        }
        if (c) { char d[2] = { sp->delim, 0 }; jb_add(&b, &n, &cap, d, 1); }
        if (isq) quoted(&b, &n, &cap, txt, (int)strlen(txt), sp->tdelim);
        else jb_add(&b, &n, &cap, txt, -1);
    }
    return b;
}

static int txt_insert(itab *t, ival *v, int *rec, char *msg, int cap)
{
    tfile *tf = t->fmt;
    if (t->err) return isam_err(msg, cap, t->err, "%s", t->msg);
    if (!t->ncols) return isam_err(msg, cap, 3346, "Number of query values and destination fields are not the same.");
    char *line = record_line(t, v, &tf->sp);
    tf->add = realloc(tf->add, sizeof(char *) * (size_t)(tf->nadd + 1));
    tf->add[tf->nadd++] = line;
    *rec = ++tf->nrec;
    irow *r = isam_add_row(t, *rec);
    for (int c = 0; c < t->ncols; c++) {
        r->v[c] = v[c];
        if (v[c].k == IV_TEXT || v[c].k == IV_BIN) { r->v[c].s = malloc((size_t)v[c].n + 1); memcpy(r->v[c].s, v[c].s, (size_t)v[c].n); r->v[c].s[v[c].n] = 0; }
    }
    t->dirty = 1;
    return 0;
}
static int txt_update(itab *t, int rec, ival *v, char *msg, int cap)
{
    (void)t; (void)rec; (void)v;
    return isam_err(msg, cap, 3616, "Updating data in a linked table is not supported by this ISAM.");
}
static int txt_delete(itab *t, int rec, char *msg, int cap)
{
    (void)t; (void)rec;
    return isam_err(msg, cap, 3617, "Deleting data in a linked table is not supported by this ISAM.");
}
static int write_bytes(const char *path, const char *mode, const char *u8, int n, int cp)
{
    int bl;
    unsigned char *b = isam_encode(cp, u8, n, &bl);
    FILE *f = vbos_fopen(path, mode);
    if (!f) { free(b); return -1; }
    size_t w = fwrite(b, 1, (size_t)bl, f);
    int r = fclose(f);
    free(b);
    return (w == (size_t)bl && !r) ? 0 : -1;
}
static int txt_commit(itab *t, char *msg, int cap)
{
    tfile *tf = t->fmt;
    if (!tf->nadd) return 0;
    char *b = 0; int n = 0, bc = 0;
    jb_add(&b, &n, &bc, "", 0);
    if (!tf->empty && !tf->endnl) jb_add(&b, &n, &bc, "\r\n", 2);
    for (int i = 0; i < tf->nadd; i++) { jb_add(&b, &n, &bc, tf->add[i], -1); jb_add(&b, &n, &bc, "\r\n", 2); free(tf->add[i]); }
    free(tf->add); tf->add = 0; tf->nadd = 0;
    int r = write_bytes(t->file, "ab", b, n, tf->sp.cp);
    free(b);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", t->file);
    tf->empty = 0; tf->endnl = 1;
    return 0;
}

/* ---------------------------------------------------------------- DDL */
static int ini_write_section(isrc *s, const char *file, const char *body, int remove)
{
    char *p = ini_path(s);
    long n = 0;
    char *raw = read_all(p, &n);
    int dl = 0;
    char *t = raw ? isam_decode(vb_codepage, (unsigned char *)raw, (int)n, &dl) : strdup("");
    free(raw);
    /* the text without the old section */
    char *o = 0; int on = 0, oc = 0;
    jb_add(&o, &on, &oc, "", 0);
    int skip = 0;
    for (char *ln = t; *ln;) {
        char *e = ln; while (*e && *e != '\n') e++;
        int len = (int)(e - ln);
        char *q = ln; while (q < e && (*q == ' ' || *q == '\t')) q++;
        if (q < e && *q == '[') {
            char *rb = memchr(q, ']', (size_t)(e - q));
            skip = rb && (int)(rb - q - 1) == (int)strlen(file) && !strncasecmp(q + 1, file, (size_t)(rb - q - 1));
        }
        if (!skip) { jb_add(&o, &on, &oc, ln, len); if (*e) jb_add(&o, &on, &oc, "\n", 1); }
        ln = *e ? e + 1 : e;
    }
    free(t);
    if (!remove) {
        if (on && o[on - 1] != '\n') jb_add(&o, &on, &oc, "\r\n", 2);
        jb_add(&o, &on, &oc, body, -1);
    }
    int r = write_bytes(p, "wb", o, on, vb_codepage);
    free(o); free(p);
    return r;
}
static int txt_create(isrc *s, const char *name, icol *cols, int ncols, iidx *idx, int nidx, char *msg, int cap)
{
    (void)idx; (void)nidx;
    char f[1024];
    if (!file_of(name, f, sizeof f) || !ext_ok(f)) {
        char shown[1024]; name_of(name, shown, sizeof shown);
        if (!strchr(name, '#') && !strchr(name, '.')) snprintf(shown, sizeof shown, "%s", name);
        return isam_err(msg, cap, 3370, "Cannot modify the design of table '%s'.  It is in a read-only database.", shown);
    }
    char real[1024];
    if (find_file(s, f, real, sizeof real)) {
        char nm[1024]; name_of(name, nm, sizeof nm);
        return isam_err(msg, cap, 3010, "Table '%s' already exists.", nm);
    }
    tspec sp;
    spec_read(s, f, &sp);
    if (sp.fmt == F_FIXED) {
        int widths = 0;
        for (int i = 0; i < sp.ncs; i++) if (sp.cs[i].width > 0) widths++;
        if (!widths) { char ip[1200]; ini_shown(s, ip, sizeof ip); int e = isam_err(msg, cap, 3443, "The fixed width specification '%s' contains no column widths.", ip); free(sp.cs); return e; }
    } else if (sp.delim == eff_dec(&sp) || (sp.tdelim && sp.delim == sp.tdelim)) {
        free(sp.cs);
        if (!is_bad(s, f)) { s->bad = realloc(s->bad, sizeof(char *) * (size_t)(s->nbad + 1)); s->bad[s->nbad++] = strdup(f); }
        return isam_err(msg, cap, 3441, "Text file specification field separator matches decimal separator or text delimiter.");
    }
    if (!sp.section) {
        /* a section of its own: its format and columns */
        char *b = 0; int n = 0, bc = 0;
        char line[600];
        snprintf(line, sizeof line, "[%s]\r\nColNameHeader=True\r\nCharacterSet=ANSI\r\nFormat=CSVDelimited\r\n", f);
        jb_add(&b, &n, &bc, line, -1);
        for (int i = 0; i < ncols; i++) {
            if (cols[i].type == dbText) snprintf(line, sizeof line, "Col%d=%s Char Width %d\r\n", i + 1, cols[i].name, cols[i].size > 0 ? cols[i].size : 255);
            else snprintf(line, sizeof line, "Col%d=%s %s\r\n", i + 1, cols[i].name, name_of_type(cols[i].type));
            jb_add(&b, &n, &bc, line, -1);
        }
        ini_write_section(s, f, b, 0);
        free(b);
    }
    /* the file: the header */
    char *b = 0; int n = 0, bc = 0;
    jb_add(&b, &n, &bc, "", 0);
    if (sp.hdr && sp.fmt != F_FIXED) {
        for (int i = 0; i < ncols; i++) {
            if (i) { char d[2] = { sp.delim, 0 }; jb_add(&b, &n, &bc, d, 1); }
            quoted(&b, &n, &bc, cols[i].name, (int)strlen(cols[i].name), sp.tdelim ? sp.tdelim : '"');
        }
        jb_add(&b, &n, &bc, "\r\n", 2);
    }
    char *path = isam_join(s->path, f);
    int r = write_bytes(path, "wb", b, n, sp.cp);
    free(path); free(b); free(sp.cs);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", f);
    return 0;
}
static int txt_drop(isrc *s, const char *name, char *msg, int cap)
{
    char f[1024], real[1024];
    if (!file_of(name, f, sizeof f) || !find_file(s, f, real, sizeof real))
        return isam_err(msg, cap, 3376, "Table '%s' doesn't exist.", name);
    char *path = isam_join(s->path, real);
    int r = vbos_remove(path);
    free(path);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", real);
    char **l; int n = ini_section(s, real, &l);
    if (n >= 0) { free_lines(l, n); ini_write_section(s, real, "", 1); }
    return 0;
}
static int txt_index(itab *t, iidx *ix, char *msg, int cap) { (void)t; (void)ix; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static int txt_drop_index(itab *t, const char *n, char *msg, int cap) { (void)t; (void)n; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static int txt_add_field(itab *t, icol *c, char *msg, int cap) { (void)t; (void)c; return isam_err(msg, cap, 3251, "Operation is not supported for this type of object."); }
static void txt_tab_free(itab *t)
{
    tfile *tf = t->fmt;
    if (!tf) return;
    for (int i = 0; i < tf->nadd; i++) free(tf->add[i]);
    free(tf->add); free(tf->sp.cs);
    free(tf);
}

const isam_ops isam_text_ops = {
    txt_tables, txt_read, txt_insert, txt_update, txt_delete, txt_commit, txt_create, txt_drop, txt_index,
    txt_drop_index, txt_add_field, txt_table_name, txt_tab_free, 0
};
