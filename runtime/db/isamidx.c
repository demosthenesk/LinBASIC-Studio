/* isamidx.c - the index files of the xBase ISAM (phase 28): dBASE III .ndx, dBASE IV / 5 .mdx, FoxPro .cdx, and the
 * .inf of Jet that names them. Read for their names, key expressions and unique flags (the copy of a table has its
 * indexes as DAO shows them); written again from the rows whenever the table changes, so that Jet and dBASE /
 * FoxPro find the rows by them.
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

int dbf_field_value(isrc *s, dbffile *df, icol *c, const unsigned char *rec, ival *v);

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
static long le32(const unsigned char *p) { return (long)(int)(p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned)p[3] << 24)); }
static int le16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static long be32(const unsigned char *p) { return (long)(int)(((unsigned)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]); }
static void put32(unsigned char *p, long v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static void put16(unsigned char *p, int v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }

static dbfix *add_ix(dbffile *df)
{
    df->ix = realloc(df->ix, sizeof(dbfix) * (size_t)(df->nix + 1));
    dbfix *x = &df->ix[df->nix++];
    memset(x, 0, sizeof *x);
    return x;
}
static void upcase(char *s) { for (; *s; s++) *s = (char)toupper((unsigned char)*s); }

/* ---------------------------------------------------------------- reading */
void dbf_ndx_load(isrc *s, itab *t, dbffile *df, const char *file)
{
    (void)t;
    char real[1024];
    if (!find_file(s, file, real, sizeof real)) return;
    char *path = isam_join(s->path, real);
    long n;
    unsigned char *b = load(path, &n);
    free(path);
    if (!b || n < 512) { free(b); return; }
    dbfix *x = add_ix(df);
    x->kind = IXK_NDX;
    snprintf(x->file, sizeof x->file, "%s", real);
    /* Jet 4: the name of its file in capitals; Jet 3.5: as the .inf names it (VB6 oracle DEV-28 i4: IxName) */
    const char *sl = strrchr(file, '/'), *bs = strrchr(file, '\\');
    if (bs > sl) sl = bs;
    snprintf(x->name, sizeof x->name, "%s", s->jet35 ? (sl ? sl + 1 : file) : real);
    char *d = strrchr(x->name, '.'); if (d) *d = 0;
    if (!s->jet35) upcase(x->name);
    x->klen = le16(b + 12);
    x->ktype = le16(b + 16) ? 'N' : 'C';
    x->unique = b[23] != 0;
    int k = 0;
    for (int i = 24; i < 512 && b[i] && k < 255; i++) x->expr[k++] = (char)b[i];
    x->expr[k] = 0;
    free(b);
}

/* the compact nodes of a .cdx: the keys and record numbers of a leaf */
typedef struct ckey { unsigned char key[256]; int klen; long rec; } ckey;
static int cdx_leaf(const unsigned char *node, int keylen, ckey *out, int cap)
{
    int nkeys = le16(node + 2);
    unsigned long recmask = (unsigned long)le32(node + 14);
    int dupmask = node[18], trailmask = node[19], recbits = node[20], dupbits = node[21], trailbits = node[22], bpe = node[23];
    (void)dupmask; (void)trailmask;
    const unsigned char *ent = node + 24;
    int kpos = 512;
    unsigned char prev[256]; memset(prev, ' ', sizeof prev);
    int n = 0;
    for (int i = 0; i < nkeys && n < cap; i++) {
        unsigned long long v = 0;
        for (int b = bpe - 1; b >= 0; b--) v = (v << 8) | ent[i * bpe + b];
        long rec = (long)(v & recmask);
        int dup = (int)((v >> recbits) & ((1u << dupbits) - 1));
        int trail = (int)((v >> (recbits + dupbits)) & ((1u << trailbits) - 1));
        int newb = keylen - dup - trail;
        if (newb < 0) newb = 0;
        kpos -= newb;
        unsigned char key[256];
        memcpy(key, prev, (size_t)dup);
        if (newb > 0 && kpos >= 24) memcpy(key + dup, node + kpos, (size_t)newb);
        memset(key + dup + newb, ' ', (size_t)trail);
        memcpy(out[n].key, key, (size_t)keylen); out[n].klen = keylen; out[n].rec = rec; n++;
        memcpy(prev, key, (size_t)keylen);
    }
    return n;
}
static void cdx_load(isrc *s, dbffile *df, const char *real)
{
    char *path = isam_join(s->path, real);
    long n;
    unsigned char *b = load(path, &n);
    if (!b || n < 1024) { free(b); free(path); return; }
    df->mdxfile = path;
    /* the tag directory: a compound index whose keys are the tags' names, their record numbers the headers */
    long root = le32(b);
    int keylen = le16(b + 12);
    if (keylen <= 0 || keylen > 240) { free(b); return; }
    long node = root;
    for (int guard = 0; guard < 64 && node > 0 && node + 512 <= n; guard++) {
        if (le16(b + node) & 2) break;          /* a leaf */
        node = be32(b + node + 12 + keylen + 4);    /* (an interior node: its first child) */
    }
    ckey keys[200];
    int k = 0;
    for (int guard = 0; guard < 64 && node > 0 && node + 512 <= n && k < 200; guard++) {
        k += cdx_leaf(b + node, keylen, keys + k, 200 - k);
        node = le32(b + node + 8);              /* (the leaf to its right) */
    }
    for (int i = 0; i < k; i++) {
        long hdr = keys[i].rec;
        if (hdr <= 0 || hdr + 1024 > n) continue;
        dbfix *x = add_ix(df);
        x->kind = IXK_CDX;
        int L = keylen; while (L > 0 && (keys[i].key[L - 1] == ' ' || keys[i].key[L - 1] == 0)) L--;
        snprintf(x->name, sizeof x->name, "%.*s", L, keys[i].key);
        x->klen = le16(b + hdr + 12);
        int opt = b[hdr + 14];
        x->unique = (opt & 1) != 0;
        x->desc = le16(b + hdr + 502) != 0;
        int el = le16(b + hdr + 510);           /* (the length of the key expression, its NUL too) */
        int q = 0;
        for (int j = 0; j < el && j < 255 && hdr + 512 + j < n && b[hdr + 512 + j]; j++) x->expr[q++] = (char)b[hdr + 512 + j];
        x->expr[q] = 0;
    }
    free(b);
}
void dbf_mdx_load(isrc *s, itab *t, dbffile *df, const char *name)
{
    (void)t;
    char want[1100], real[1100];
    int iscdx = s->ver >= 20;
    snprintf(want, sizeof want, "%s", name);
    const char *dot = strrchr(name, '.');
    if (!dot) snprintf(want, sizeof want, "%s.%s", name, iscdx ? "cdx" : "mdx");
    else iscdx = !strcasecmp(dot, ".cdx");
    if (!find_file(s, want, real, sizeof real)) return;
    if (iscdx) { cdx_load(s, df, real); return; }
    char *path = isam_join(s->path, real);
    long n;
    unsigned char *b = load(path, &n);
    if (!b || n < 1024) { free(b); free(path); return; }
    df->mdxfile = path;
    int ntags = le16(b + 28);
    for (int i = 0; i < ntags && i < 47; i++) {
        const unsigned char *e = b + 544 + 32 * i;
        long page = le32(e);
        if (page <= 0 || page * 512 + 512 > n) continue;
        const unsigned char *h = b + page * 512;
        dbfix *x = add_ix(df);
        x->kind = IXK_MDX;
        int k = 0;
        for (int j = 0; j < 11 && e[4 + j] && e[4 + j] != ' '; j++) x->name[k++] = (char)e[4 + j];
        x->name[k] = 0;
        x->ktype = h[9];
        x->klen = le16(h + 12);
        x->desc = (h[8] & 0x08) != 0;
        x->unique = (h[8] & 0x40) != 0;
        k = 0;
        for (int j = 24; j < 512 && h[j] && k < 255; j++) x->expr[k++] = (char)h[j];
        x->expr[k] = 0;
    }
    free(b);
}

/* ---------------------------------------------------------------- a new index */
static int key_field(itab *t, const char *expr)
{
    char w[64]; int k = 0;
    const char *p = expr;
    const char *lp = strchr(p, '(');
    if (lp) p = lp + 1;
    while (*p && (isalnum((unsigned char)*p) || *p == '_') && k < 63) w[k++] = *p++;
    w[k] = 0;
    for (int c = 0; c < t->ncols; c++) if (!strcasecmp(t->cols[c].name, w)) return c;
    return -1;
}
int dbf_add_index(isrc *s, itab *t, dbffile *df, const iidx *ix, const char *given, char *msg, int cap)
{
    /* the key: the field (fields of text joined with +) */
    char expr[256] = "";
    int ktype = 'C', klen = 0;
    for (int i = 0; i < ix->nf; i++) {
        int c = -1;
        for (int k = 0; k < t->ncols; k++) if (!strcasecmp(t->cols[k].name, ix->flds[i])) c = k;
        if (c < 0) return isam_err(msg, cap, 3265, "Item not found in this collection.");
        icol *ic = &t->cols[c];
        if (ix->nf > 1 && ic->ft != 'C') return isam_err(msg, cap, 3285, "Invalid index definition.");
        if (ic->ft == 'M' || ic->ft == 'G') return isam_err(msg, cap, 3285, "Invalid index definition.");
        snprintf(expr + strlen(expr), sizeof expr - strlen(expr), "%s%s", i ? "+" : "", ic->name);
        ktype = ic->ft == 'C' ? 'C' : ic->ft == 'D' ? 'D' : 'N';
        klen += ic->ft == 'C' ? ic->width : 8;
    }
    dbfix *x = add_ix(df);
    snprintf(x->name, sizeof x->name, "%s", ix->name);
    if (!s->jet35 || s->ver != 3) upcase(x->name);      /* (Jet 3.5, an .ndx: the name as given) */
    snprintf(x->expr, sizeof x->expr, "%s", expr);
    x->unique = ix->unique || ix->primary;
    x->primary = ix->primary;
    x->desc = ix->nf == 1 && ix->desc[0];
    x->ktype = ktype; x->klen = klen;
    if (s->ver == 3) {
        x->kind = IXK_NDX;
        char b[16]; int k = 0;
        for (const char *p = ix->name; *p && k < 8; p++) b[k++] = (char)toupper((unsigned char)*p);
        b[k] = 0;
        snprintf(x->file, sizeof x->file, "%s.NDX", b);
    } else {
        x->kind = s->ver >= 20 ? IXK_CDX : IXK_MDX;
        if (!df->mdx[0]) snprintf(df->mdx, sizeof df->mdx, "%s", given);
    }
    if (!df->infname[0]) snprintf(df->infname, sizeof df->infname, "%s", given);
    return 0;
}

/* ---------------------------------------------------------------- the keys */
typedef struct ikey { unsigned char k[256]; double d; long rec; } ikey;
static int key_cmp_c(const void *a, const void *b)
{
    const ikey *x = a, *y = b;
    int c = memcmp(x->k, y->k, 256);
    return c ? c : (x->rec > y->rec) - (x->rec < y->rec);
}
static int key_cmp_n(const void *a, const void *b)
{
    const ikey *x = a, *y = b;
    if (x->d != y->d) return x->d < y->d ? -1 : 1;
    return (x->rec > y->rec) - (x->rec < y->rec);
}
/* the keys of every record (deleted too: dBASE keeps them in its indexes) in their order */
static ikey *make_keys(isrc *s, itab *t, dbffile *df, dbfix *x, int *nk)
{
    ikey *k = calloc((size_t)(df->nrec ? df->nrec : 1), sizeof(ikey));
    int cols[8], nc = 0;
    const char *p = x->expr;
    while (*p && nc < 8) {
        int c = key_field(t, p);
        if (c >= 0) cols[nc++] = c;
        const char *pl = strchr(p, '+');
        if (!pl) break;
        p = pl + 1;
    }
    for (int r = 0; r < df->nrec; r++) {
        const unsigned char *rec = df->recs + (size_t)r * (size_t)df->reclen;
        k[r].rec = r + 1;
        memset(k[r].k, ' ', sizeof k[r].k);
        if (x->ktype == 'C') {
            int at = 0;
            for (int i = 0; i < nc; i++) {
                icol *ic = &t->cols[cols[i]];
                memcpy(k[r].k + at, rec + ic->off, (size_t)ic->width);
                if (!strncasecmp(x->expr, "UPPER(", 6)) for (int j = 0; j < ic->width; j++) k[r].k[at + j] = (unsigned char)toupper(k[r].k[at + j]);
                at += ic->width;
            }
        } else if (nc) {
            ival v; dbf_field_value(s, df, &t->cols[cols[0]], rec, &v);
            k[r].d = v.k == IV_DBL || v.k == IV_DATE ? v.d : v.k == IV_CY ? v.i / 10000.0 : v.k == IV_NULL ? 0 : (double)v.i;
            if (x->ktype == 'D' && v.k == IV_DATE) k[r].d = v.d + 2415019.0;   /* (the Julian day) */
            if (x->ktype == 'D' && v.k == IV_NULL) k[r].d = 0;
            iv_free(&v);
        }
    }
    qsort(k, (size_t)df->nrec, sizeof(ikey), x->ktype == 'C' ? key_cmp_c : key_cmp_n);
    *nk = df->nrec;
    return k;
}

/* ---------------------------------------------------------------- .ndx (dBASE III): 512-byte blocks */
static int ndx_write(isrc *s, itab *t, dbffile *df, dbfix *x)
{
    int nk;
    ikey *k = make_keys(s, t, df, x, &nk);
    int klen = x->ktype == 'C' ? x->klen : 8;
    int esz = 8 + ((klen + 3) & ~3);
    int maxk = (512 - 4) / esz;
    /* the leaves, then the levels above them: each node is a block */
    int cap = 4, nb = 1;                        /* (block 0: the header) */
    unsigned char *f = calloc((size_t)cap, 512);
#define NEWBLK() (nb >= cap ? (cap *= 2, f = realloc(f, (size_t)cap * 512), memset(f + (size_t)nb * 512, 0, (size_t)(cap - nb) * 512), nb++) : nb++)
    typedef struct lvl { long blk; ikey last; } lvl;
    int nl = 0;
    lvl *level = calloc((size_t)(nk / (maxk > 1 ? maxk : 1) + 2), sizeof(lvl));
    int i = 0;
    do {
        long b = NEWBLK();
        unsigned char *p = f + (size_t)b * 512;
        int cnt = 0;
        while (i < nk && cnt < maxk) {
            unsigned char *e = p + 4 + cnt * esz;
            put32(e, 0); put32(e + 4, k[i].rec);
            if (x->ktype == 'C') memcpy(e + 8, k[i].k, (size_t)klen);
            else memcpy(e + 8, &k[i].d, 8);
            level[nl].last = k[i];
            cnt++; i++;
        }
        put32(p, cnt);
        level[nl].blk = b;
        nl++;
    } while (i < nk);
    while (nl > 1) {
        int up = 0;
        lvl *nxt = calloc((size_t)(nl / maxk + 2), sizeof(lvl));
        for (int j = 0; j < nl;) {
            long b = NEWBLK();
            unsigned char *p = f + (size_t)b * 512;
            int cnt = 0;
            while (j < nl && cnt < maxk) {
                unsigned char *e = p + 4 + cnt * esz;
                put32(e, level[j].blk); put32(e + 4, 0);
                if (x->ktype == 'C') memcpy(e + 8, level[j].last.k, (size_t)klen);
                else memcpy(e + 8, &level[j].last.d, 8);
                nxt[up].last = level[j].last;
                cnt++; j++;
            }
            /* (the last child: a pointer without a key) */
            put32(p, cnt - 1);
            nxt[up].blk = b;
            up++;
        }
        free(level);
        level = nxt; nl = up;
    }
    long root = level[0].blk;
    free(level);
#undef NEWBLK
    unsigned char *h = f;
    put32(h, root); put32(h + 4, nb);
    h[9] = (unsigned char)(x->ktype == 'C' ? 'C' : 'N');
    put16(h + 12, klen); put16(h + 14, maxk); put16(h + 16, x->ktype == 'C' ? 0 : 1); put16(h + 18, esz);
    h[23] = (unsigned char)(x->unique ? 1 : 0);
    snprintf((char *)h + 24, 488, "%s", x->expr);
    char *path = isam_join(s->path, x->file);
    int r = save(path, f, (long)nb * 512);
    free(path); free(f); free(k);
    return r;
}

/* ---------------------------------------------------------------- the .inf */
static int inf_write(isrc *s, dbffile *df, itab *t)
{
    char b[8192]; int k = 0;
    k += snprintf(b + k, sizeof b - (size_t)k, "[dbase]\r\n");
    /* Jet 3.5: MEMOFILE= of a table with memos, MDX= with its extension, an .ndx by the index's name, no PRIMARY=
     * (VB6 oracle DEV-28 i4) */
    const char *given = df->infname[0] ? df->infname : t->name;
    if (s->jet35 && !df->infmemo[0] && df->memo) snprintf(df->infmemo, sizeof df->infmemo, "%s.%s", given, s->ver >= 20 ? "FPT" : "DBT");
    if (df->infmemo[0]) k += snprintf(b + k, sizeof b - (size_t)k, "MEMOFILE=%s\r\n", df->infmemo);
    int nndx = 0;
    for (int i = 0; i < df->nix; i++) if (df->ix[i].kind == IXK_NDX) nndx++;
    int kn = 0;
    for (int i = 0; i < df->nix; i++) if (df->ix[i].kind == IXK_NDX) {
        kn++;
        char nf[300]; snprintf(nf, sizeof nf, s->jet35 ? "%s.NDX" : "%s", s->jet35 ? df->ix[i].name : df->ix[i].file);
        if (nndx == 1) k += snprintf(b + k, sizeof b - (size_t)k, "NDX=%s\r\n", nf);
        else k += snprintf(b + k, sizeof b - (size_t)k, "NDX%d=%s\r\n", kn, nf);
    }
    int prod = 0;
    for (int i = 0; i < df->nix; i++) if (df->ix[i].kind != IXK_NDX) prod = 1;
    if (prod && df->mdx[0]) {
        if (s->ver >= 20) {
            const char *dot = strrchr(df->mdx, '.');
            k += snprintf(b + k, sizeof b - (size_t)k, "MDX=%s%s\r\n", df->mdx, dot ? "" : ".CDX");
        } else {
            const char *dot = strrchr(df->mdx, '.');
            k += snprintf(b + k, sizeof b - (size_t)k, "MDX=%s%s\r\n", df->mdx, s->jet35 && !dot ? ".MDX" : "");
        }
    }
    int nu = 0;
    for (int i = 0; i < df->nix; i++) if (df->ix[i].unique) nu++;
    int ku = 0;
    for (int i = 0; i < df->nix; i++) if (df->ix[i].unique) {
        ku++;
        if (nu == 1) k += snprintf(b + k, sizeof b - (size_t)k, "UIDX=%s\r\n", df->ix[i].name);
        else k += snprintf(b + k, sizeof b - (size_t)k, "UIDX%d=%s\r\n", ku, df->ix[i].name);
    }
    for (int i = 0; i < df->nix && !s->jet35; i++) if (df->ix[i].primary) k += snprintf(b + k, sizeof b - (size_t)k, "PRIMARY=%s\r\n", df->ix[i].name);
    char *path = df->inf ? strdup(df->inf) : 0;
    if (!path) {
        char nm[300]; snprintf(nm, sizeof nm, "%s.INF", df->infname[0] ? df->infname : t->name);
        path = isam_join(s->path, nm);
        df->inf = strdup(path);
    }
    int r;
    if (!df->infmemo[0] && !df->nix) { vbos_remove(path); free(df->inf); df->inf = 0; r = 0; }
    else r = save(path, (unsigned char *)b, k);
    free(path);
    return r;
}

/* the index files of a table again from its records, and its .inf */
int dbf_mdx_write(isrc *s, itab *t, dbffile *df);
int dbf_index_write(isrc *s, itab *t, dbffile *df)
{
    int r = 0;
    for (int i = 0; i < df->nix && !r; i++) if (df->ix[i].kind == IXK_NDX) r = ndx_write(s, t, df, &df->ix[i]);
    int prod = 0;
    for (int i = 0; i < df->nix; i++) if (df->ix[i].kind != IXK_NDX) prod = 1;
    if (!r && (prod || df->mdxfile)) r = dbf_mdx_write(s, t, df);
    if (!r) r = inf_write(s, df, t);
    /* the production-index flag of the .dbf */
    if (!r && s->ver != 3 && t->file[0]) {
        FILE *f = vbos_fopen(t->file, "r+b");
        if (f) {                                /* (only when it changes: the file keeps its time) */
            fseek(f, 28, SEEK_SET);
            int was = fgetc(f);
            if (was != (prod ? 1 : 0)) { fseek(f, 28, SEEK_SET); fputc(prod ? 1 : 0, f); }
            fclose(f);
        }
    }
    return r;
}

/* ---------------------------------------------------------------- .mdx (dBASE IV / 5): 1024-byte blocks
 * As Jet 4 writes it (VB-TESTS/DEV-28 i3): the file header and the tag table (pages 0-3), each tag's header block,
 * its leaves and the nodes above them; numeric keys in 12 bytes of BCD, dates the Julian day as a Double (a blank
 * one 1E+100), text the field as it is. */
static void mdx_num(double v, unsigned char *k)
{
    memset(k, 0, 12);
    if (v == 0) { k[0] = 0x34; k[1] = 0x01; return; }
    int neg = v < 0;
    char b[64];
    snprintf(b, sizeof b, "%.15e", fabs(v));    /* d.ddddddddddddddde+XX */
    int ex = atoi(strchr(b, 'e') + 1) + 1;      /* the digits before the point */
    char dg[32]; int n = 0;
    for (const char *p = b; *p && *p != 'e'; p++) if (isdigit((unsigned char)*p)) dg[n++] = *p;
    while (n > 0 && dg[n - 1] == '0') n--;
    if (n > 20) n = 20;
    int integral = fabs(v) == floor(fabs(v)) && fabs(v) < 1e15;
    k[0] = (unsigned char)(0x34 + ex);
    k[1] = (unsigned char)(((integral ? 10 : n) << 2) | 1 | (neg ? 0x80 : 0));
    for (int i = 0; i < n; i++) {
        int d = dg[i] - '0';
        if (i % 2 == 0) k[2 + i / 2] |= (unsigned char)(d << 4); else k[2 + i / 2] |= (unsigned char)d;
    }
}
typedef struct obuf { unsigned char *p; long n, cap; } obuf;
static long ob_block(obuf *o, int size)
{
    if (o->n + size > o->cap) { o->cap = (o->n + size) * 2; o->p = realloc(o->p, (size_t)o->cap); }
    memset(o->p + o->n, 0, (size_t)size);
    long at = o->n;
    o->n += size;
    return at;
}
static int mdx_tag(isrc *s, itab *t, dbffile *df, dbfix *x, obuf *o, long *hdrpage)
{
    int nk;
    ikey *k = make_keys(s, t, df, x, &nk);
    int klen = x->ktype == 'C' ? x->klen : x->ktype == 'D' ? 8 : 12;
    int isz = 4 + ((klen + 3) & ~3);
    int maxk = (1024 - 8) / isz;
    long hdr = ob_block(o, 1024);
    *hdrpage = hdr / 512;
    unsigned char kb[256];
#define KEYOF(e_) do { if (x->ktype == 'C') memcpy(kb, (e_)->k, (size_t)klen); \
        else if (x->ktype == 'D') { double dd = (e_)->d ? (e_)->d : 1e100; memcpy(kb, &dd, 8); } \
        else mdx_num((e_)->d, kb); } while (0)
    typedef struct lvl { long page; ikey last; } lvl;
    lvl *level = calloc((size_t)(nk / maxk + 2), sizeof(lvl));
    int nl = 0, i = 0;
    long firstleaf = 0;
    do {
        long at = ob_block(o, 1024);
        if (!firstleaf) firstleaf = at / 512;
        unsigned char *p = o->p + at;
        int cnt = 0;
        while (i < nk && cnt < maxk) {
            unsigned char *e = p + 8 + cnt * isz;
            put32(e, k[i].rec);
            KEYOF(&k[i]); memcpy(e + 4, kb, (size_t)klen);
            level[nl].last = k[i];
            cnt++; i++;
        }
        put32(p, cnt);
        level[nl].page = at / 512;
        nl++;
    } while (i < nk);
    while (nl > 1) {
        lvl *nx = calloc((size_t)(nl / maxk + 2), sizeof(lvl));
        int up = 0;
        for (int j = 0; j < nl;) {
            long at = ob_block(o, 1024);
            unsigned char *p = o->p + at;
            int cnt = 0;
            while (j < nl && cnt < maxk) {
                unsigned char *e = p + 8 + cnt * isz;
                put32(e, level[j].page);
                KEYOF(&level[j].last); memcpy(e + 4, kb, (size_t)klen);
                nx[up].last = level[j].last;
                cnt++; j++;
            }
            put32(p, cnt - 1);                  /* (the last child: its pointer only) */
            nx[up].page = at / 512;
            up++;
        }
        free(level);
        level = nx; nl = up;
    }
#undef KEYOF
    long root = level[0].page;
    free(level); free(k);
    unsigned char *h = o->p + hdr;
    put32(h, root);
    put32(h + 4, (long)((o->n - hdr) / 512));
    h[8] = (unsigned char)(0x10 | (x->desc ? 0x08 : 0));
    h[9] = (unsigned char)x->ktype;
    put16(h + 12, klen); put16(h + 14, maxk);
    put16(h + 16, x->ktype == 'D' ? 1 : 0);
    put16(h + 18, isz);
    put16(h + 20, nk);
    snprintf((char *)h + 24, 200, "%s", x->expr);
    put16(h + 0xF6, 1); put32(h + 0xF8, root); put32(h + 0xFC, firstleaf);
    return 0;
}
static int mdx_write(isrc *s, itab *t, dbffile *df)
{
    obuf o = { 0 };
    ob_block(&o, 2048);                         /* the header and the tag table */
    int nt = 0;
    long pages[48]; dbfix *tags[48];
    for (int i = 0; i < df->nix && nt < 47; i++) if (df->ix[i].kind == IXK_MDX) { tags[nt] = &df->ix[i]; mdx_tag(s, t, df, &df->ix[i], &o, &pages[nt]); nt++; }
    unsigned char *h = o.p;
    h[0] = 2;
    time_t now = time(0); struct tm tm; localtime_r(&now, &tm);
    h[1] = (unsigned char)tm.tm_year; h[2] = (unsigned char)(tm.tm_mon + 1); h[3] = (unsigned char)tm.tm_mday;
    char base[300]; snprintf(base, sizeof base, "%s", t->file);
    const char *sl = strrchr(base, '/'); const char *bs = strrchr(base, '\\');
    const char *nm = sl > bs ? sl + 1 : bs ? bs + 1 : base;
    for (int i = 0; i < 16 && nm[i] && nm[i] != '.'; i++) h[4 + i] = (unsigned char)toupper((unsigned char)nm[i]);
    put16(h + 20, 2); put16(h + 22, 1024);
    h[24] = 1; h[25] = 0x30; h[26] = 0x20;
    put16(h + 28, nt);
    put32(h + 32, o.n / 512);
    h[44] = h[1]; h[45] = h[2]; h[46] = h[3];
    h[512 + 17] = 1;
    /* the tags: a binary tree of their names (as Jet threads them, in the order they were made) */
    for (int i = 0; i < nt; i++) {
        unsigned char *e = h + 544 + 32 * i;
        put32(e, pages[i]);
        for (int j = 0; j < 11 && tags[i]->name[j]; j++) e[4 + j] = (unsigned char)toupper((unsigned char)tags[i]->name[j]);
        e[15] = 0x10; e[19] = 0x02; e[20] = (unsigned char)tags[i]->ktype;
        if (i == 0) continue;
        int at = 0;
        for (;;) {
            unsigned char *a = h + 544 + 32 * at;
            int lt = strcasecmp(tags[i]->name, tags[at]->name) < 0;
            int nx = lt ? a[16] : a[17];
            if (!nx) { if (lt) a[16] = (unsigned char)(i + 1); else a[17] = (unsigned char)(i + 1); e[18] = (unsigned char)(at + 1); break; }
            at = nx - 1;
        }
    }
    if (!df->mdxfile) {
        char nmx[300]; snprintf(nmx, sizeof nmx, "%.*s.MDX", (int)(strchr(nm, '.') ? strchr(nm, '.') - nm : (long)strlen(nm)), nm);
        for (char *p = nmx; *p; p++) *p = (char)toupper((unsigned char)*p);
        df->mdxfile = isam_join(s->path, nmx);
    }
    /* the file does not get smaller: the pages of a dropped tag stay (VB6 oracle DEV-28 i4: 6144 after DROP INDEX) */
    long long old = 0;
    if (isam_stat(df->mdxfile, &old, 0) == 0 && old > o.n && old < 64L * 1024 * 1024) {
        while (o.n < old) ob_block(&o, 512);
        put32(o.p + 32, o.n / 512);
    }
    int r = save(df->mdxfile, o.p, o.n);
    free(o.p);
    return r;
}

/* ---------------------------------------------------------------- .cdx (FoxPro): 512-byte nodes, compact leaves
 * As Jet 3.5 writes it (i3): the tag directory (a compound index of the tags' names, their headers' offsets), each tag
 * a header of 1024 bytes and its tree; numbers and dates as Doubles in order (the sign bit turned, a negative one
 * all bits), text as it is; a leaf keeps the bytes a key shares with the one before it and its trailing blanks out. */
typedef struct ck { unsigned char k[256]; long rec; } ck;
static int bits_for(long v) { int b = 0; while ((1L << b) <= v) b++; return b ? b : 1; }
/* leaves and the nodes above them; returns the root's offset */
static long cdx_tree(obuf *o, ck *k, int nk, int klen, int pad, int isroot_leaf_attr)
{
    (void)isroot_leaf_attr;
    int db = bits_for(klen), tb = db;
    int bpe = 3;
    while (bpe * 8 - db - tb < bits_for(nk + 1) && bpe < 8) bpe++;
    int rb = bpe * 8 - db - tb;
    typedef struct lvl { long off; ck last; } lvl;
    lvl *level = calloc((size_t)nk + 2, sizeof(lvl));
    int nl = 0, i = 0;
    long prevleaf = -1;
    do {
        long at = ob_block(o, 512);
        unsigned char *p = o->p + at;
        int cnt = 0, kpos = 512;
        unsigned char prev[256]; memset(prev, pad, sizeof prev);
        int first = 1;
        while (i < nk) {
            int dup = 0, trail = 0;
            if (!first) while (dup < klen && k[i].k[dup] == prev[dup]) dup++;
            while (trail < klen - dup && k[i].k[klen - 1 - trail] == (unsigned char)pad) trail++;
            int nb = klen - dup - trail;
            if (24 + (cnt + 1) * bpe > kpos - nb) break;     /* (the node is full) */
            kpos -= nb;
            memcpy(p + kpos, k[i].k + dup, (size_t)nb);
            unsigned long long v = (unsigned long long)k[i].rec | ((unsigned long long)dup << rb) | ((unsigned long long)trail << (rb + db));
            for (int b = 0; b < bpe; b++) p[24 + cnt * bpe + b] = (unsigned char)(v >> (8 * b));
            memcpy(prev, k[i].k, (size_t)klen);
            level[nl].last = k[i];
            cnt++; i++; first = 0;
        }
        put16(p, 2); put16(p + 2, cnt);
        put32(p + 4, prevleaf); put32(p + 8, -1);
        if (prevleaf >= 0) put32(o->p + prevleaf + 8, at);
        put16(p + 12, kpos - 24 - cnt * bpe);
        put32(p + 14, (long)((1UL << rb) - 1));
        p[18] = (unsigned char)((1 << db) - 1); p[19] = (unsigned char)((1 << tb) - 1);
        p[20] = (unsigned char)rb; p[21] = (unsigned char)db; p[22] = (unsigned char)tb; p[23] = (unsigned char)bpe;
        level[nl].off = at;
        nl++;
        prevleaf = at;
    } while (i < nk);
    int maxk = (512 - 12) / (klen + 8);
    while (nl > 1) {
        lvl *nx = calloc((size_t)nl + 2, sizeof(lvl));
        int up = 0;
        long prev = -1;
        for (int j = 0; j < nl;) {
            long at = ob_block(o, 512);
            unsigned char *p = o->p + at;
            int cnt = 0;
            while (j < nl && cnt < maxk) {
                unsigned char *e = p + 12 + cnt * (klen + 8);
                memcpy(e, level[j].last.k, (size_t)klen);
                unsigned char *q = e + klen;
                long rec = level[j].last.rec, off = level[j].off;
                q[0] = (unsigned char)(rec >> 24); q[1] = (unsigned char)(rec >> 16); q[2] = (unsigned char)(rec >> 8); q[3] = (unsigned char)rec;
                q[4] = (unsigned char)(off >> 24); q[5] = (unsigned char)(off >> 16); q[6] = (unsigned char)(off >> 8); q[7] = (unsigned char)off;
                nx[up].last = level[j].last;
                cnt++; j++;
            }
            put16(p, 0); put16(p + 2, cnt);
            put32(p + 4, prev); put32(p + 8, -1);
            if (prev >= 0) put32(o->p + prev + 8, at);
            nx[up].off = at;
            prev = at;
            up++;
        }
        free(level);
        level = nx; nl = up;
    }
    long root = level[0].off;
    free(level);
    /* the root: its flag */
    unsigned char *r = o->p + root;
    put16(r, le16(r) | 1);
    return root;
}
static void cdx_key(dbfix *x, const ikey *e, unsigned char *out)
{
    if (x->ktype == 'C') { memcpy(out, e->k, (size_t)x->klen); return; }
    double d = e->d;
    unsigned char b[8];
    memcpy(b, &d, 8);
    unsigned char be[8];
    for (int i = 0; i < 8; i++) be[i] = b[7 - i];
    if (be[0] & 0x80) for (int i = 0; i < 8; i++) be[i] = (unsigned char)~be[i];
    else be[0] |= 0x80;
    memcpy(out, be, 8);
}
static int cdx_write(isrc *s, itab *t, dbffile *df)
{
    obuf o = { 0 };
    ob_block(&o, 1024);                         /* the header of the tag directory */
    int nt = 0;
    ck names[48]; long hdrs[48];
    for (int i = 0; i < df->nix && nt < 47; i++) {
        dbfix *x = &df->ix[i];
        if (x->kind != IXK_CDX) continue;
        int nk;
        ikey *k = make_keys(s, t, df, x, &nk);
        int klen = x->ktype == 'C' ? x->klen : 8;
        ck *c = calloc((size_t)(nk ? nk : 1), sizeof(ck));
        for (int j = 0; j < nk; j++) { cdx_key(x, &k[j], c[j].k); c[j].rec = k[j].rec; }
        /* (in the order of the keys as FoxPro compares them: their bytes, then the record) */
        for (int a = 1; a < nk; a++) {
            ck tmp = c[a]; int b = a - 1;
            while (b >= 0 && (memcmp(c[b].k, tmp.k, (size_t)klen) > 0 || (!memcmp(c[b].k, tmp.k, (size_t)klen) && c[b].rec > tmp.rec))) { c[b + 1] = c[b]; b--; }
            c[b + 1] = tmp;
        }
        free(k);
        long hdr = ob_block(&o, 1024);
        long root = cdx_tree(&o, c, nk, klen, x->ktype == 'C' ? ' ' : 0, 0);
        free(c);
        unsigned char *h = o.p + hdr;
        put32(h, root); put32(h + 4, -1); put32(h + 8, 0);
        put16(h + 12, klen); h[14] = (unsigned char)(0x60 | (x->unique ? 1 : 0)); h[15] = 1;
        put16(h + 502, x->desc ? 1 : 0);
        int el = (int)strlen(x->expr) + 1;
        put16(h + 510, el);
        memcpy(h + 512, x->expr, (size_t)el);
        memset(names[nt].k, ' ', sizeof names[nt].k);
        for (int j = 0; j < 10 && x->name[j]; j++) names[nt].k[j] = (unsigned char)toupper((unsigned char)x->name[j]);
        names[nt].rec = hdr;
        hdrs[nt] = hdr;
        nt++;
    }
    (void)hdrs;
    for (int a = 1; a < nt; a++) { ck tmp = names[a]; int b = a - 1; while (b >= 0 && memcmp(names[b].k, tmp.k, 10) > 0) { names[b + 1] = names[b]; b--; } names[b + 1] = tmp; }
    long droot = cdx_tree(&o, names, nt, 10, ' ', 0);
    unsigned char *h = o.p;
    put32(h, droot); put32(h + 4, -1); put32(h + 8, 0);
    put16(h + 12, 10); h[14] = 0xE0; h[15] = 1;
    put16(h + 504, 1); put16(h + 506, 1); put16(h + 510, 1);
    if (!df->mdxfile) {
        char base[300]; snprintf(base, sizeof base, "%s", t->file);
        char *dot = strrchr(base, '.'); if (dot) *dot = 0;
        char nm[320]; snprintf(nm, sizeof nm, "%s.CDX", base);
        df->mdxfile = strdup(nm);
    }
    long long old = 0;                          /* (as an .mdx: the file does not get smaller) */
    if (isam_stat(df->mdxfile, &old, 0) == 0 && old > o.n && old < 64L * 1024 * 1024) while (o.n < old) ob_block(&o, 512);
    int r = save(df->mdxfile, o.p, o.n);
    free(o.p);
    return r;
}

int dbf_mdx_write(isrc *s, itab *t, dbffile *df)
{
    int prod = 0;
    for (int i = 0; i < df->nix; i++) if (df->ix[i].kind != IXK_NDX) prod = 1;
    if (!prod) {
        if (df->mdxfile) { vbos_remove(df->mdxfile); free(df->mdxfile); df->mdxfile = 0; }
        df->mdx[0] = 0;
        return 0;
    }
    return s->ver >= 20 ? cdx_write(s, t, df) : mdx_write(s, t, df);
}
