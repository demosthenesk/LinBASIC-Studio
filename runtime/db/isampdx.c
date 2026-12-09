/* isampdx.c - the Paradox ISAM of Jet (phase 28): the tables of Paradox 3.x, 4.x and 5.x (.DB), their memos (.MB)
 * and the primary index of a keyed table (.PX), read and written as Jet 4.0 and Jet 3.5 do it (VB6 oracle
 * VB-TESTS/DEV-28 i1, i8, i9, i10).
 * A folder is the database, each .DB in it a table (its name: the file's, 8 letters as Jet makes it). What Jet does:
 *  - a table without a primary key that has records is read-only: the first INSERT into an empty one, or a SELECT
 *    INTO, then 3073 (DELETE: 3086, Jet 3.5 3073; through a link 3207), a Recordset not updatable, ALTER 3370;
 *  - Jet 4 makes no keyed table (3125 '<the index>' is not a valid name; a plain index 3288); Jet 3.5 makes one
 *    when its primary key is named PrimaryKey, keeps its records in the order of the key (3022 for a key twice)
 *    and its .PX; Jet 4 changes a keyed table;
 *  - Paradox 3.x: no memo (3259; SELECT INTO: Text 255); 4.x: memo, OLE; 5.x: Long, Logical, Timestamp,
 *    Autoincrement, Bytes. A table of Jet 4: file version 9 (4.x) with the types of 5.x where they are;
 *  - the text in the OEM code page; a number big-endian with its sign bit turned; zero bytes are Null;
 *  - Jet does not show the fields Blob, Formatted Memo and Graphic; Money and BCD are Double; Time a Date (0:00
 *    Null); a Logical of zero bytes True (Jet 3.5: False).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include "vbos.h"
#include "isam.h"
#include <ctype.h>
#include <math.h>
#include <time.h>
#ifndef _WIN32
#include <strings.h>
#endif

enum { dbBoolean = 1, dbByte = 2, dbInteger = 3, dbLong = 4, dbCurrency = 5, dbSingle = 6, dbDouble = 7, dbDate = 8,
       dbBinary = 9, dbText = 10, dbLongBinary = 11, dbMemo = 12, dbGUID = 15 };
enum { PX_ALPHA = 1, PX_DATE = 2, PX_SHORT = 3, PX_LONG = 4, PX_MONEY = 5, PX_NUMBER = 6, PX_LOGICAL = 9,
       PX_MEMO = 0x0C, PX_BLOB = 0x0D, PX_FMEMO = 0x0E, PX_OLE = 0x0F, PX_GRAPHIC = 0x10, PX_TIME = 0x14,
       PX_STAMP = 0x15, PX_AUTO = 0x16, PX_BCD = 0x17, PX_BYTES = 0x18 };
#define ORD_1899 693594L                        /* (the day 1899-12-30 counted from 0001-01-01 as day 1) */

/* ---------------------------------------------------------------- the files */
typedef struct pxf {
    unsigned char t, sz;                        /* its type and the size the header gives */
    int off, store;                             /* its place in a record, its bytes */
    char name[64];
    int col;                                    /* the field Jet shows (icol), or -1 */
} pxf;
typedef struct pxfile {
    int ver, ftype, blk, recsz, nf, pk, hlen;
    unsigned char *hdr;                         /* the header as read (written again with the counts) */
    pxf *f;
    unsigned char *recs; int nrec;              /* the records in the order of the blocks (a keyed table: of its key) */
    int *ids; int maxid;                        /* the numbers of the rows (irow.rec) */
    char *mbfile; unsigned char *mb; long mblen; int mdirty;
    char *pxfile; unsigned char *pxhdr; int pxhlen;
    int reorder;                                /* the rows are not in the order of their numbers any more */
    int jet35;
    int names_end;                              /* the header: where the names of the fields end */
    int pxtype;                                 /* its primary index: 1 (.PX), 4 (.Ynn of a secondary index) */
    struct pxsec *sec; int nsec;                /* a keyed table: its secondary indexes */
    char *dir; char base[260];                  /* its folder, the name of its file without .DB */
} pxfile;
/* a secondary index of a keyed table (Jet 3.5, VB6 oracle DEV-28 i11): .Xnn - a keyed table of its fields, the key
 * of the table and the block of the record ("Hint") - and .Ynn, its primary index; nn the number of its field (02),
 * G0, G1 ... for one of more fields, which keeps its name (a field's is the field's) */
typedef struct pxsec { char name[64]; char ext[8]; int nk, kf[8], comp; } pxsec;

static unsigned char *load(const char *path, long *n)
{
    FILE *f = vbos_fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *b = malloc((size_t)(sz > 0 ? sz : 0) + 1);
    long k = sz > 0 ? (long)fread(b, 1, (size_t)sz, f) : 0;
    fclose(f);
    *n = k;
    return b;
}
static int save(const char *path, const unsigned char *b, long n)
{
    FILE *f = vbos_fopen(path, "wb");
    if (!f) return -1;
    size_t w = n > 0 ? fwrite(b, 1, (size_t)n, f) : 0;
    int r = fclose(f);
    return w == (size_t)(n > 0 ? n : 0) && !r ? 0 : -1;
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
    const char *b = strrchr(f, '/');
#ifdef _WIN32
    const char *bs = strrchr(f, '\\'); if (bs > b) b = bs;
#endif
    snprintf(out, (size_t)cap, "%s", b ? b + 1 : f);
    char *d = strrchr(out, '.');
    if (d) *d = 0;
}
static unsigned u16le(const unsigned char *p) { return (unsigned)(p[0] | (p[1] << 8)); }
static unsigned long u32le(const unsigned char *p) { return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24); }
static void p16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void p32(unsigned char *p, unsigned long v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static int allzero(const unsigned char *p, int n) { for (int i = 0; i < n; i++) if (p[i]) return 0; return 1; }

/* a number: big-endian, the sign bit turned (a negative one: every bit) */
static double get_num(const unsigned char *p)
{
    unsigned char b[8];
    if (p[0] & 0x80) { memcpy(b, p, 8); b[0] &= 0x7F; }
    else for (int i = 0; i < 8; i++) b[i] = (unsigned char)~p[i];
    unsigned long long u = 0;
    for (int i = 0; i < 8; i++) u = (u << 8) | b[i];
    double d; memcpy(&d, &u, 8);
    return d;
}
static void put_num(unsigned char *p, double v)
{
    if (v == 0) v = 0;                          /* (-0: 0) */
    unsigned long long u; memcpy(&u, &v, 8);
    for (int i = 7; i >= 0; i--) { p[i] = (unsigned char)u; u >>= 8; }
    if (v >= 0) p[0] ^= 0x80;
    else for (int i = 0; i < 8; i++) p[i] = (unsigned char)~p[i];
}
static long get_be32(const unsigned char *p) { return (long)(int)((((unsigned)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]) ^ 0x80000000u); }
static void put_be32(unsigned char *p, long v) { unsigned u = (unsigned)v ^ 0x80000000u; p[0] = (unsigned char)(u >> 24); p[1] = (unsigned char)(u >> 16); p[2] = (unsigned char)(u >> 8); p[3] = (unsigned char)u; }
static int get_be16(const unsigned char *p) { return (int)(short)(((p[0] << 8) | p[1]) ^ 0x8000); }
static void put_be16(unsigned char *p, int v) { unsigned u = ((unsigned)v & 0xFFFF) ^ 0x8000; p[0] = (unsigned char)(u >> 8); p[1] = (unsigned char)u; }

/* VB's dates: the days and the time of a day */
static double vb_of(double ord, double ms)       /* ord: the day (0001-01-01 = 1), ms: its time */
{
    double days = ord - ORD_1899, f = ms / 86400000.0;
    return days >= 0 ? days + f : days - f;
}
static void of_vb(double v, long *ord, double *ms)
{
    double day = v >= 0 ? floor(v) : ceil(v), f = fabs(v - day);
    if (v < 0 && f > 0 && day == 0) day = 0;
    *ord = (long)day + ORD_1899;
    *ms = floor(f * 86400000.0 + 0.5);
    if (*ms >= 86400000.0) { *ms -= 86400000.0; (*ord)++; }
}

/* ---------------------------------------------------------------- the header */
static int pdx_jet_type(isrc *s, const pxf *f, int *size)
{
    (void)s;
    switch (f->t) {
    case PX_ALPHA: *size = f->sz; return dbText;
    case PX_DATE: case PX_TIME: case PX_STAMP: *size = 8; return dbDate;
    case PX_SHORT: *size = 2; return dbInteger;
    case PX_LONG: case PX_AUTO: *size = 4; return dbLong;
    case PX_MONEY: case PX_NUMBER: case PX_BCD: *size = 8; return dbDouble;
    case PX_LOGICAL: *size = 1; return dbBoolean;
    case PX_MEMO: *size = 0; return dbMemo;
    case PX_OLE: *size = 0; return dbLongBinary;
    case PX_BYTES: *size = f->sz; return dbBinary;
    }
    return 0;                                   /* (Blob, Formatted Memo, Graphic: Jet does not show them, VB6 oracle i9) */
}
static int store_of(int t, int sz) { return t == PX_BCD ? 17 : sz; }

/* the fields and records of a .DB; 0, or -1 */
static int px_parse(const unsigned char *b, long n, pxfile *p)
{
    if (n < 0x58) return -1;
    p->recsz = (int)u16le(b);
    p->hlen = (int)u16le(b + 2);
    p->ftype = b[4];
    p->blk = b[5] ? b[5] : 1;
    p->nf = (int)u16le(b + 0x21);
    p->pk = (int)u16le(b + 0x23);
    p->ver = b[0x39];
    if (p->hlen < 0x58 || p->hlen > n || p->nf <= 0 || p->nf > 255 || p->recsz <= 0) return -1;
    int o = p->ver >= 5 ? 0x78 : 0x58;
    if (o + 2 * p->nf > p->hlen) return -1;
    p->f = calloc((size_t)p->nf, sizeof(pxf));
    int off = 0;
    for (int i = 0; i < p->nf; i++) {
        p->f[i].t = b[o + 2 * i]; p->f[i].sz = b[o + 2 * i + 1];
        p->f[i].store = store_of(p->f[i].t, p->f[i].sz);
        p->f[i].off = off; p->f[i].col = -1;
        off += p->f[i].store;
    }
    o += 2 * p->nf + 4 + 4 * p->nf;
    o += p->ver >= 12 ? 261 : 79;
    for (int i = 0; i < p->nf; i++) {
        int k = 0;
        while (o < p->hlen && b[o]) { if (k < 63) p->f[i].name[k++] = (char)b[o]; o++; }
        p->f[i].name[k] = 0;
        o++;
        if (o > p->hlen) return -1;
    }
    p->names_end = o;
    p->hdr = malloc((size_t)p->hlen);
    memcpy(p->hdr, b, (size_t)p->hlen);
    /* the records: block by block from the first */
    long bs = (long)p->blk * 1024;
    int blkno = (int)u16le(b + 0x0E), guard = 0;
    long cap = 0;
    while (blkno > 0 && guard++ < 65536) {
        long bo = p->hlen + (long)(blkno - 1) * bs;
        if (bo + 6 > n) break;
        int next = (int)u16le(b + bo);
        int add = (int)(short)u16le(b + bo + 4);
        int cnt = add >= 0 ? add / p->recsz + 1 : 0;
        if (bo + 6 + (long)cnt * p->recsz > n) cnt = (int)((n - bo - 6) / p->recsz);
        if (cnt > 0) {
            if ((long)(p->nrec + cnt) * p->recsz > cap) { cap = ((long)(p->nrec + cnt) * p->recsz) * 2; p->recs = realloc(p->recs, (size_t)cap); }
            memcpy(p->recs + (long)p->nrec * p->recsz, b + bo + 6, (size_t)cnt * (size_t)p->recsz);
            p->nrec += cnt;
        }
        blkno = next;
    }
    p->ids = malloc(sizeof(int) * (size_t)(p->nrec + 1));
    for (int i = 0; i < p->nrec; i++) p->ids[i] = i + 1;
    p->maxid = p->nrec;
    return 0;
}

/* ---------------------------------------------------------------- the memos (.MB) */
/* the .MB of a new table: its first block (VB6 oracle DEV-28 i8: as Jet makes it) */
static const unsigned char MB_HEAD[0x38] = {
    0x00, 0x01, 0x00, 0x01, 0x00, 0x82, 0x73, 0x02, 0x00, 0x29, 0x00, 0x00, 0x10, 0x00, 0x10, 0x00,
    0x10, 0x40, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xA1, 0x02, 0x00, 0x00, 0x00, 0x00, 0xA1,
    0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01 };
static void mb_new(pxfile *p)
{
    free(p->mb);
    p->mblen = 4096;
    p->mb = calloc(1, (size_t)p->mblen);
    memcpy(p->mb, MB_HEAD, sizeof MB_HEAD);
    p->mdirty = 1;
}
/* a blob's bytes: in its leader, a block of its own (2) or a part of a block (3) */
static unsigned char *blob_get(pxfile *p, const unsigned char *fld, int store, int *n)
{
    int lead = store - 10;
    unsigned long at = u32le(fld + lead), len = u32le(fld + lead + 4);
    *n = 0;
    if (len == 0) return 0;
    unsigned char *r = malloc(len + 1);
    if (at == 0 || len <= (unsigned long)lead) {    /* (all of it in the leader) */
        unsigned long k = len <= (unsigned long)lead ? len : (unsigned long)lead;
        memcpy(r, fld, k); *n = (int)k; r[k] = 0;
        return r;
    }
    long blk = (long)(at & ~0xFFUL);
    int idx = (int)(at & 0xFF);
    if (!p->mb || blk + 12 > p->mblen) { memcpy(r, fld, (size_t)lead); *n = lead; return r; }
    const unsigned char *b = p->mb + blk;
    if (idx == 0xFF || b[0] == 2) {             /* (a block of its own: its data after 9 bytes) */
        long k = (long)len;
        if (blk + 9 + k > p->mblen) k = p->mblen - blk - 9;
        if (k < 0) k = 0;
        memcpy(r, b + 9, (size_t)k); *n = (int)k; r[k] = 0;
        return r;
    }
    const unsigned char *e = b + 12 + 5 * idx;
    long from = blk + (long)e[0] * 16;
    long k = (long)len;
    if (from + k > p->mblen) k = p->mblen - from;
    if (k < 0) k = 0;
    memcpy(r, p->mb + from, (size_t)k); *n = (int)k; r[k] = 0;
    return r;
}
/* a blob stored: in the leader when it is as long as that, else in the .MB (a part of a block: the last free of
 * 64 entries first, as Jet; a long one in blocks of its own); the descriptor in fld */
static void blob_put(pxfile *p, unsigned char *fld, int store, const unsigned char *d, int n)
{
    int lead = store - 10;
    memset(fld, 0, (size_t)store);
    if (p->jet35) n &= 0xFFFF;                 /* (Jet 3.5 keeps 16 bits of the length: 70000 is 4464, VB6 oracle i10) */
    if (n <= 0) return;
    memcpy(fld, d, (size_t)(n < lead ? n : lead));
    if (n <= lead) { p32(fld + lead, 0); p32(fld + lead + 4, (unsigned long)n); p16(fld + lead + 8, 0); return; }
    if (!p->mb) mb_new(p);
    unsigned mod = u16le(p->mb + 3);
    p16(p->mb + 3, mod + 1);
    long paras = (n + 15) / 16;
    unsigned char rem = (unsigned char)(n % 16 ? n % 16 : 16);
    unsigned long at = 0;
    if (n < 2048) {                             /* (VB6 oracle DEV-28 i10: 2000 bytes in a part, 2048 a block of its own) */
        /* a block of parts with room: its entries from 63 down, its data from paragraph 21 up */
        for (long bo = 4096; bo + 4096 <= p->mblen && !at; bo += 4096) {
            unsigned char *b = p->mb + bo;
            if (b[0] != 3) continue;
            int used = 21, freei = -1;
            for (int i = 0; i < 64; i++) {
                unsigned char *e = b + 12 + 5 * i;
                if (e[0]) { if (e[0] + e[1] > used) used = e[0] + e[1]; }
                else if (freei < 0 || i > freei) freei = i;
            }
            if (freei < 0 || used + paras > 256) continue;
            unsigned char *e = b + 12 + 5 * freei;
            e[0] = (unsigned char)used; e[1] = (unsigned char)paras; p16(e + 2, mod); e[4] = rem;
            memcpy(b + used * 16, d, (size_t)n);
            at = (unsigned long)bo | (unsigned long)freei;
            p32(p->mb + 0x38, (unsigned long)bo + 2); p32(p->mb + 0x3C, (unsigned long)(256 - used - paras));
        }
        if (!at) {
            long bo = p->mblen;
            p->mblen += 4096;
            p->mb = realloc(p->mb, (size_t)p->mblen);
            memset(p->mb + bo, 0, 4096);
            unsigned char *b = p->mb + bo;
            b[0] = 3; p16(b + 1, 1);
            unsigned char *e = b + 12 + 5 * 63;
            e[0] = 21; e[1] = (unsigned char)paras; p16(e + 2, mod); e[4] = rem;
            memcpy(b + 21 * 16, d, (size_t)n);
            at = (unsigned long)bo | 63UL;
            p32(p->mb + 0x38, (unsigned long)bo + 2); p32(p->mb + 0x3C, (unsigned long)(256 - 21 - paras));
        }
    } else {
        long nb = (9 + n + 4095) / 4096;
        long bo = p->mblen;
        p->mblen += nb * 4096;
        p->mb = realloc(p->mb, (size_t)p->mblen);
        memset(p->mb + bo, 0, (size_t)(nb * 4096));
        unsigned char *b = p->mb + bo;
        b[0] = 2; p16(b + 1, (unsigned)nb); p32(b + 3, (unsigned long)n); p16(b + 7, mod);
        memcpy(b + 9, d, (size_t)n);
        at = (unsigned long)bo | 0xFFUL;
    }
    p->mdirty = 1;
    p32(fld + lead, at); p32(fld + lead + 4, (unsigned long)n); p16(fld + lead + 8, mod);
}

/* ---------------------------------------------------------------- values */
static double bcd_get(const unsigned char *p)
{
    int neg = !(p[0] & 0x80), dec = p[0] & 0x3F;
    double v = 0;
    for (int i = 1; i < 17; i++) {
        int hi = p[i] >> 4, lo = p[i] & 15;
        if (neg) { hi ^= 15; lo ^= 15; }
        v = v * 100 + hi * 10 + lo;
    }
    v /= pow(10, dec);
    return neg ? -v : v;
}
static void field_value(isrc *s, pxfile *p, const pxf *f, const unsigned char *rec, ival *v)
{
    memset(v, 0, sizeof *v);
    const unsigned char *d = rec + f->off;
    switch (f->t) {
    case PX_ALPHA: {
        int k = 0;
        while (k < f->store && d[k]) k++;
        while (k > 0 && d[k - 1] == ' ') k--;   /* (Jet keeps "row 30 " in the file, gives 'row 30': VB6 oracle i8) */
        if (!k) return;
        int len; char *u = isam_decode(isam_oem_cp(), d, k, &len);
        isam_oem35(s, isam_oem_cp(), u, &len);
        v->k = IV_TEXT; v->s = u; v->n = len;
        return; }
    case PX_DATE: {
        if (allzero(d, 4)) return;
        v->k = IV_DATE; v->d = vb_of((double)get_be32(d), 0);
        return; }
    case PX_TIME: {
        if (allzero(d, 4)) return;
        long ms = get_be32(d);
        if (ms == 0) return;                    /* (0:00:00: Null, VB6 oracle DEV-28 i9) */
        v->k = IV_DATE; v->d = ms / 86400000.0;
        return; }
    case PX_STAMP: {
        if (allzero(d, 8)) return;
        double ms = get_num(d), ord = floor(ms / 86400000.0);
        v->k = IV_DATE; v->d = vb_of(ord, ms - ord * 86400000.0);
        return; }
    case PX_SHORT:
        if (allzero(d, 2)) return;
        v->k = IV_INT; v->i = get_be16(d);
        return;
    case PX_LONG: case PX_AUTO:
        if (allzero(d, 4)) return;
        v->k = IV_INT; v->i = get_be32(d);
        return;
    case PX_MONEY: case PX_NUMBER:
        if (allzero(d, 8)) return;
        v->k = IV_DBL; v->d = get_num(d);
        return;
    case PX_BCD:
        v->k = IV_DBL; v->d = bcd_get(d);
        return;
    case PX_LOGICAL:
        v->k = IV_BOOL; v->i = d[0] == 0 ? (s->jet35 ? 0 : -1) : d[0] != 0x80 ? -1 : 0;   /* (VB6 oracle i9) */
        return;
    case PX_BYTES:
        v->k = IV_BIN; v->s = malloc((size_t)f->store + 1); memcpy(v->s, d, (size_t)f->store); v->n = f->store;
        return;
    case PX_MEMO: case PX_OLE: case PX_FMEMO: case PX_BLOB: case PX_GRAPHIC: {
        int n; unsigned char *b = blob_get(p, d, f->store, &n);
        if (!b) return;
        if (f->t == PX_MEMO || f->t == PX_FMEMO) {
            int len; char *u = isam_decode(isam_oem_cp(), b, n, &len);
            free(b);
            isam_oem35(s, isam_oem_cp(), u, &len);
            v->k = IV_TEXT; v->s = u; v->n = len;
        } else { v->k = IV_BIN; v->s = (char *)b; v->n = n; }
        return; }
    }
}
static void put_field(isrc *s, pxfile *p, const pxf *f, unsigned char *rec, const ival *v)
{
    unsigned char *d = rec + f->off;
    memset(d, 0, (size_t)f->store);
    if (v->k == IV_NULL) return;
    double dv = 0; long long iv = 0;
    char txt[64];
    switch (v->k) {
    case IV_INT: iv = v->i; dv = (double)v->i; break;
    case IV_BOOL: iv = v->i ? -1 : 0; dv = (double)iv; break;
    case IV_CY: dv = (double)v->i / 10000.0; iv = (long long)llround(dv); break;
    case IV_DBL: case IV_DATE: dv = v->d; iv = (long long)llround(v->d); break;
    case IV_TEXT: dv = atof(v->s ? v->s : "0"); iv = (long long)llround(dv); break;
    default: break;
    }
    switch (f->t) {
    case PX_ALPHA: {
        const char *src = v->s; int sn = v->n;
        if (v->k != IV_TEXT && v->k != IV_BIN) { isam_cstr(v, txt, sizeof txt); src = txt; sn = (int)strlen(txt); }
        int len; unsigned char *e = v->k == IV_BIN ? 0 : isam_encode(isam_oem_cp(), src, sn, &len);
        if (v->k == IV_BIN) { len = sn; memcpy(d, src, (size_t)(len < f->store ? len : f->store)); return; }
        memcpy(d, e, (size_t)(len < f->store ? len : f->store));
        free(e);
        return; }
    case PX_DATE: { long ord; double ms; of_vb(dv, &ord, &ms); put_be32(d, ord); return; }
    case PX_TIME: { long ord; double ms; of_vb(dv, &ord, &ms); put_be32(d, (long)ms); return; }
    case PX_STAMP: { long ord; double ms; of_vb(dv, &ord, &ms); put_num(d, (double)ord * 86400000.0 + ms); return; }
    case PX_SHORT: put_be16(d, (int)iv); return;
    case PX_LONG: case PX_AUTO: put_be32(d, (long)iv); return;
    case PX_MONEY: case PX_NUMBER: put_num(d, dv); return;
    case PX_LOGICAL: d[0] = iv ? 0x81 : 0x80; return;
    case PX_BYTES: if (v->k == IV_BIN || v->k == IV_TEXT) memcpy(d, v->s, (size_t)(v->n < f->store ? v->n : f->store)); return;
    case PX_MEMO: case PX_FMEMO: {
        const char *src = v->s; int sn = v->n;
        if (v->k != IV_TEXT) { isam_cstr(v, txt, sizeof txt); src = txt; sn = (int)strlen(txt); }
        int len; unsigned char *e = isam_encode(isam_oem_cp(), src, sn, &len);
        blob_put(p, d, f->store, e, len);
        free(e);
        return; }
    case PX_OLE: case PX_BLOB: case PX_GRAPHIC:
        if (v->k == IV_BIN || v->k == IV_TEXT) blob_put(p, d, f->store, (const unsigned char *)v->s, v->n);
        return;
    }
    (void)s;
}

/* ---------------------------------------------------------------- the tables */
/* Jet 3.5: the tables in the reverse of the folder's order (VB6 oracle DEV-28 i8: as its dBASE, isamdbf.c) */
static int pdx_tables(isrc *s, char ***names)
{
    *names = 0;
    vbos_dir *d = vbos_opendir(s->path);
    if (!d) return 0;
    int n = 0, isdir;
    const char *f;
    char **l = 0;
    while ((f = vbos_readdir(d, &isdir)) != 0) {
        const char *e = strrchr(f, '.');
        if (isdir || !e || strcasecmp(e, ".db")) continue;
        char nm[1024];
        strip_ext(f, nm, sizeof nm);
        l = realloc(l, sizeof(char *) * (size_t)(n + 1));
        if (s->jet35) { memmove(l + 1, l, sizeof(char *) * (size_t)n); l[0] = strdup(nm); }
        else l[n] = strdup(nm);
        n++;
    }
    vbos_closedir(d);
    *names = l;
    return n;
}
/* the .DB of a table name ("People", "PEOPLE", "People.db", "People#DB", "LongTableName1": LongTabl.DB) */
static int pdx_file(isrc *s, const char *name, char *out, int cap)
{
    char want[1100];
    const char *e = strrchr(name, '.');
    const char *h = strrchr(name, '#');
    if (e && !strcasecmp(e, ".db")) snprintf(want, sizeof want, "%s", name);
    else if (h && !strcasecmp(h, "#db")) snprintf(want, sizeof want, "%.*s.DB", (int)(h - name), name);
    else {
        snprintf(want, sizeof want, "%s.DB", name);
        if (find_file(s, want, out, cap)) return 1;
        snprintf(want, sizeof want, "%.8s.DB", name);
    }
    return find_file(s, want, out, cap);
}
static int pdx_table_name(isrc *s, const char *given, char *out, int cap)
{
    char f[1024];
    if (!pdx_file(s, given, f, sizeof f)) return 0;
    strip_ext(f, out, cap);
    return 1;
}
static int not_found(isrc *s, const char *name, char *msg, int cap)
{
    if (s->jet35)                               /* (Jet 3.5: the file, VB6 oracle DEV-28 i8) */
        return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s\\%.8s.DB'.  Make sure the object exists and that you spell its name and the path name correctly.", s->shown, name);
    return isam_err(msg, cap, 3011, "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", name);
}

static void pdx_tab_free(itab *t)
{
    pxfile *p = t->fmt;
    if (!p) return;
    free(p->hdr); free(p->f); free(p->recs); free(p->ids); free(p->mbfile); free(p->mb); free(p->pxfile); free(p->pxhdr);
    free(p->sec); free(p->dir);
    free(p);
    t->fmt = 0;
}
static void key_names(itab *t, pxfile *p);
static void sec_read(itab *t, pxfile *p);
static int pdx_read(isrc *s, const char *name, itab **out, char *msg, int cap)
{
    *out = 0;
    char f[1024];
    if (!pdx_file(s, name, f, sizeof f)) return not_found(s, name, msg, cap);
    char *path = isam_join(s->path, f);
    long n;
    unsigned char *b = load(path, &n);
    pxfile *p = calloc(1, sizeof *p);
    if (!b || px_parse(b, n, p)) {
        free(b); free(path); free(p->hdr); free(p->f); free(p->recs); free(p->ids); free(p);
        return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", f);
    }
    free(b);
    p->jet35 = s->jet35;
    p->dir = strdup(s->path);
    strip_ext(f, p->base, sizeof p->base);
    char tn[1024]; strip_ext(f, tn, sizeof tn);
    itab *t = isam_tab_new(s, tn, path);
    t->fmt = p;
    isam_stat(path, &t->sz, &t->mt);
    for (int i = 0; i < p->nf; i++) {
        int size, type = pdx_jet_type(s, &p->f[i], &size);
        if (!type) continue;
        p->f[i].col = t->ncols;
        icol *c = isam_add_col(t, p->f[i].name, type, size);
        c->ft = (char)p->f[i].t; c->width = p->f[i].store; c->off = p->f[i].off;
        c->attrs = type == dbText || type == dbMemo || type == dbBinary || type == dbLongBinary ? 2 : 1;
        if (p->f[i].t == PX_AUTO) c->attrs |= 16;
    }
    /* the memo file */
    int hasblob = 0;
    for (int i = 0; i < p->nf; i++) if (p->f[i].t >= PX_MEMO && p->f[i].t <= PX_GRAPHIC) hasblob = 1;
    char base[1024]; strip_ext(f, base, sizeof base);
    if (hasblob) {
        char mf[1100], real[1100];
        snprintf(mf, sizeof mf, "%s.MB", base);
        if (!find_file(s, mf, real, sizeof real)) snprintf(real, sizeof real, "%s.MB", base);
        p->mbfile = isam_join(s->path, real);
        p->mb = load(p->mbfile, &p->mblen);
        if (!p->mb) p->mblen = 0;
    }
    /* a keyed table: its primary index (.PX) */
    if (p->ftype == 0 && p->pk > 0) {
        char xf[1100], real[1100];
        snprintf(xf, sizeof xf, "%s.PX", base);
        if (!find_file(s, xf, real, sizeof real)) snprintf(real, sizeof real, "%s.PX", base);
        p->pxfile = isam_join(s->path, real);
        long xn; unsigned char *xb = load(p->pxfile, &xn);
        if (xb && xn >= 4) { int hl = (int)u16le(xb + 2); if (hl > xn) hl = (int)xn; p->pxhdr = malloc((size_t)hl); memcpy(p->pxhdr, xb, (size_t)hl); p->pxhlen = hl; }
        free(xb);
        key_names(t, p);
        sec_read(t, p);
    }
    for (int r = 0; r < p->nrec; r++) {
        irow *row = isam_add_row(t, p->ids[r]);
        const unsigned char *rec = p->recs + (long)r * p->recsz;
        for (int i = 0; i < p->nf; i++) if (p->f[i].col >= 0) field_value(s, p, &p->f[i], rec, &row->v[p->f[i].col]);
    }
    t->nfile = p->nrec;
    /* (a table without a key that has records: read-only, VB6 oracle DEV-28 i8) */
    t->rodata = p->ftype != 0 && p->nrec > 0;
    t->rodel = s->jet35 ? 3073 : 0;            /* (a DELETE: Jet 3.5 3073, Jet 4 3086; an INSERT through a link 3207) */
    t->rolink = 3207;
    t->rsro = p->ftype != 0;                    /* (a Recordset: not updatable, VB6 oracle DEV-28 i9: an empty one too) */
    *out = t;
    return 0;
}
/* the primary index as Jet shows it: "<table>#PX", its fields ascending, primary and unique (VB6 oracle i9) */
static void key_names(itab *t, pxfile *p)
{
    t->idx = realloc(t->idx, sizeof(iidx) * (size_t)(t->nidx + 1));
    iidx *x = &t->idx[t->nidx];
    memset(x, 0, sizeof *x);
    char base[1024]; strip_ext(t->file, base, sizeof base);
    snprintf(x->name, sizeof x->name, "%.58s#PX", base);
    for (int i = 0; i < p->pk && i < p->nf && x->nf < 8; i++) snprintf(x->flds[x->nf++], sizeof x->flds[0], "%s", p->f[i].name);
    x->primary = x->unique = 1;
    t->nidx++;
}

/* ---------------------------------------------------------------- changes */
/* the order of a key: its bytes ("ascii": 'B' before 'a', Null first; numbers with their sign bit turned are in the
 * order of their values; VB6 oracle DEV-28 i10) */
static int key_cmp(isrc *s, pxfile *p, const unsigned char *a, const unsigned char *b)
{
    (void)s;
    int n = 0;
    for (int i = 0; i < p->pk && i < p->nf; i++) n += p->f[i].store;
    return memcmp(a, b, (size_t)n);
}
static void row_store(itab *t, int id, const unsigned char *rec)
{
    pxfile *p = t->fmt;
    int i = isam_row_index(t, id);
    irow *r = i >= 0 ? &t->rows[i] : isam_add_row(t, id);
    for (int k = 0; k < p->nf; k++) {
        if (p->f[k].col < 0) continue;
        iv_free(&r->v[p->f[k].col]);
        field_value(t->s, p, &p->f[k], rec, &r->v[p->f[k].col]);
    }
}
static int rec_of(pxfile *p, int id)
{
    for (int i = 0; i < p->nrec; i++) if (p->ids[i] == id) return i;
    return -1;
}
static void fill(itab *t, pxfile *p, unsigned char *r, const ival *v)
{
    memset(r, 0, (size_t)p->recsz);
    for (int k = 0; k < p->nf; k++) {
        if (p->f[k].col < 0) continue;
        const ival *x = &v[p->f[k].col];
        if (p->f[k].t == PX_AUTO && x->k == IV_NULL) {     /* (an autoincrement not given: the next) */
            long mx = 0;
            for (int i = 0; i < p->nrec; i++) { const unsigned char *d = p->recs + (long)i * p->recsz + p->f[k].off; if (!allzero(d, 4) && get_be32(d) > mx) mx = get_be32(d); }
            put_be32(r + p->f[k].off, mx + 1);
            continue;
        }
        put_field(t->s, p, &p->f[k], r, x);
    }
}
static int place(itab *t, pxfile *p, const unsigned char *r, int skip)
{
    int at = p->nrec;
    if (p->ftype == 0 && p->pk > 0) {
        for (int i = 0; i < p->nrec; i++) {
            if (i == skip) continue;
            int c = key_cmp(t->s, p, r, p->recs + (long)i * p->recsz);
            if (c == 0) return -2;
            if (c < 0) { at = i; break; }
        }
    }
    return at;
}
static int dup_err(char *msg, int cap)
{
    return isam_err(msg, cap, 3022, "The changes you requested to the table were not successful because they would create duplicate values in the index, primary key, or relationship.  Change the data in the field or fields that contain duplicate data, remove the index, or redefine the index to permit duplicate entries and try again.");
}
static int pdx_insert(itab *t, ival *v, int *rec, char *msg, int cap)
{
    pxfile *p = t->fmt;
    unsigned char *r = malloc((size_t)p->recsz);
    fill(t, p, r, v);
    int at = place(t, p, r, -1);
    if (at == -2) { free(r); return dup_err(msg, cap); }
    p->recs = realloc(p->recs, (size_t)(p->nrec + 1) * (size_t)p->recsz);
    p->ids = realloc(p->ids, sizeof(int) * (size_t)(p->nrec + 1));
    memmove(p->recs + (long)(at + 1) * p->recsz, p->recs + (long)at * p->recsz, (size_t)(p->nrec - at) * (size_t)p->recsz);
    memmove(p->ids + at + 1, p->ids + at, sizeof(int) * (size_t)(p->nrec - at));
    memcpy(p->recs + (long)at * p->recsz, r, (size_t)p->recsz);
    p->ids[at] = ++p->maxid;
    if (at < p->nrec) p->reorder = 1;
    p->nrec++;
    free(r);
    t->nfile = p->nrec;
    if (p->ftype != 0) t->rodata = 1;
    *rec = p->ids[at];
    row_store(t, *rec, p->recs + (long)at * p->recsz);
    t->dirty = 1;
    return 0;
}
static int pdx_update(itab *t, int rec, ival *v, char *msg, int cap)
{
    pxfile *p = t->fmt;
    int i = rec_of(p, rec);
    if (i < 0) return isam_err(msg, cap, 3167, "Record is deleted.");
    unsigned char *r = malloc((size_t)p->recsz);
    memcpy(r, p->recs + (long)i * p->recsz, (size_t)p->recsz);
    int ri = isam_row_index(t, rec);
    for (int k = 0; k < p->nf; k++) {
        if (p->f[k].col < 0) continue;
        const ival *x = &v[p->f[k].col];
        if (p->f[k].t >= PX_MEMO && p->f[k].t <= PX_GRAPHIC && ri >= 0) {     /* (a memo that did not change: as it was) */
            ival *o = &t->rows[ri].v[p->f[k].col];
            if (o->k == x->k && o->n == x->n && (o->k == IV_NULL || (o->s && x->s && !memcmp(o->s, x->s, (size_t)o->n)))) continue;
        }
        put_field(t->s, p, &p->f[k], r, x);
    }
    if (p->ftype == 0 && p->pk > 0 && key_cmp(t->s, p, r, p->recs + (long)i * p->recsz)) {   /* (its key changed: its place) */
        int at = place(t, p, r, i);
        if (at == -2) { free(r); return dup_err(msg, cap); }
        int id = p->ids[i];
        memmove(p->recs + (long)i * p->recsz, p->recs + (long)(i + 1) * p->recsz, (size_t)(p->nrec - i - 1) * (size_t)p->recsz);
        memmove(p->ids + i, p->ids + i + 1, sizeof(int) * (size_t)(p->nrec - i - 1));
        if (at > i) at--;
        memmove(p->recs + (long)(at + 1) * p->recsz, p->recs + (long)at * p->recsz, (size_t)(p->nrec - 1 - at) * (size_t)p->recsz);
        memmove(p->ids + at + 1, p->ids + at, sizeof(int) * (size_t)(p->nrec - 1 - at));
        memcpy(p->recs + (long)at * p->recsz, r, (size_t)p->recsz);
        p->ids[at] = id;
        p->reorder = 1;
        i = at;
    } else memcpy(p->recs + (long)i * p->recsz, r, (size_t)p->recsz);
    free(r);
    row_store(t, rec, p->recs + (long)i * p->recsz);
    t->dirty = 1;
    return 0;
}
static int pdx_delete(itab *t, int rec, char *msg, int cap)
{
    pxfile *p = t->fmt;
    int i = rec_of(p, rec);
    if (i < 0) return isam_err(msg, cap, 3167, "Record is deleted.");
    memmove(p->recs + (long)i * p->recsz, p->recs + (long)(i + 1) * p->recsz, (size_t)(p->nrec - i - 1) * (size_t)p->recsz);
    memmove(p->ids + i, p->ids + i + 1, sizeof(int) * (size_t)(p->nrec - i - 1));
    p->nrec--;
    t->nfile = p->nrec;
    int ri = isam_row_index(t, rec);
    if (ri >= 0) {
        for (int c = 0; c < t->ncols; c++) iv_free(&t->rows[ri].v[c]);
        free(t->rows[ri].v);
        memmove(&t->rows[ri], &t->rows[ri + 1], sizeof(irow) * (size_t)(t->nrows - ri - 1));
        t->nrows--;
    }
    t->dirty = 1;
    return 0;
}

/* ---------------------------------------------------------------- writing a .DB */
/* the header of a new table (VB6 oracle DEV-28 i8: as Jet 4 / Jet 3.5 make it, byte for byte but the name and time) */
static unsigned char *new_header(isrc *s, const char *file, pxf *f, int nf, int ver, int keyed, int *hlen)
{
    (void)s;
    int v4 = ver >= 5;
    unsigned char *h = calloc(1, 0x800);
    *hlen = 0x800;
    int recsz = 0;
    for (int i = 0; i < nf; i++) recsz += f[i].store;
    p16(h, (unsigned)recsz); p16(h + 2, 0x800);
    h[4] = keyed ? 0 : 2; h[5] = 2;
    p16(h + 0x12, v4 ? 0x42 : 0x20);
    p16(h + 0x21, (unsigned)nf);
    p16(h + 0x23, (unsigned)keyed);
    if (v4) { h[0x26] = 0xFF; h[0x28] = 0xFF; }
    h[0x2D] = 0xD4; h[0x2E] = 0xD3;
    h[0x39] = (unsigned char)ver;
    h[0x3E] = 0x1F; h[0x3F] = 0x0F;
    p32(h + 0x49, 1);
    if (v4) p16(h + 0x56, 0x20);
    int o = v4 ? 0x78 : 0x58;
    for (int i = 0; i < nf; i++) { h[o++] = f[i].t; h[o++] = f[i].sz; }
    o += 4 + 4 * nf;
    char tn[80]; int k = 0;
    for (const char *q = file; *q && k < 78; q++) tn[k++] = (char)toupper((unsigned char)*q);
    tn[k] = 0;
    memcpy(h + o, tn, (size_t)k); o += 79;
    for (int i = 0; i < nf; i++) {
        int len; unsigned char *e = isam_encode(isam_oem_cp(), f[i].name, -1, &len);
        if (len > 25) len = 25;
        if (o + len + 1 < 0x7F0) { memcpy(h + o, e, (size_t)len); o += len + 1; }
        free(e);
    }
    int names_end = o;
    if (v4) {
        for (int i = 0; i < nf; i++) { p16(h + o, (unsigned)(i + 1)); o += 2; }
        memcpy(h + o, "ascii", 6); o += 6;
        p16(h + 0x51, (unsigned)o);
        h[0x58] = 0x09; h[0x59] = 0x01; h[0x5A] = 0x09; h[0x5B] = 0x01;
        time_t now = time(0);
        p32(h + 0x60, (unsigned long)now);
        p16(h + 0x64, (unsigned)(nf + 1)); p16(h + 0x66, (unsigned)(names_end - 0x58));
        h[0x6C] = 1; h[0x6D] = 1;
        p16(h + 0x6E, (unsigned)(names_end - 0x58 + 2 * nf));
    }
    return h;
}
/* the .PX of a keyed table: for each block of records an entry (its first key, the block, its records, 0); while
 * they are more than a block of the index holds, a level above (an entry for each block below: its first key, the
 * block, the records under it). The header: its root block (0x1E), its levels (0x20), the fields of the key (0x21)
 * (VB6 oracle DEV-28 i9, i10: KB.PX of two levels) */
static int write_px(isrc *s, pxfile *p, const unsigned char *db, int nblocks)
{
    (void)s;
    if (!p->pxfile) return 0;
    int keysz = 0;
    for (int i = 0; i < p->pk && i < p->nf; i++) keysz += p->f[i].store;
    int esz = keysz + 6, bs = 2048, eper = (bs - 6) / esz;
    long dbs = (long)p->blk * 1024;
    unsigned char *blocks = 0;
    int nb = 0, levels = 0, root = 0;
    if (nblocks > 0) {
        int ncur = nblocks;
        unsigned char *cur = calloc((size_t)ncur, (size_t)esz);
        for (int b = 0; b < nblocks; b++) {
            const unsigned char *bk = db + p->hlen + (long)b * dbs;
            unsigned char *e = cur + (long)b * esz;
            memcpy(e, bk + 6, (size_t)keysz);
            put_be16(e + keysz, b + 1); put_be16(e + keysz + 2, (int)(short)u16le(bk + 4) / p->recsz + 1); put_be16(e + keysz + 4, 0);
        }
        for (;;) {
            int nbl = (ncur + eper - 1) / eper;
            unsigned char *up = calloc((size_t)nbl, (size_t)esz);
            int first = nb + 1;
            blocks = realloc(blocks, (size_t)(nb + nbl) * (size_t)bs);
            for (int k = 0; k < nbl; k++) {
                unsigned char *bk = blocks + (long)(nb + k) * bs;
                memset(bk, 0, (size_t)bs);
                int from = k * eper, cnt = ncur - from < eper ? ncur - from : eper;
                p16(bk, k + 1 < nbl ? (unsigned)(first + k + 1) : 0); p16(bk + 2, k ? (unsigned)(first + k - 1) : 0);
                p16(bk + 4, (unsigned)((cnt - 1) * esz));
                memcpy(bk + 6, cur + (long)from * esz, (size_t)cnt * (size_t)esz);
                unsigned char *e = up + (long)k * esz;
                memcpy(e, cur + (long)from * esz, (size_t)keysz);
                int sum = 0;
                for (int q = 0; q < cnt; q++) sum += get_be16(cur + (long)(from + q) * esz + keysz + 2);
                put_be16(e + keysz, first + k); put_be16(e + keysz + 2, sum); put_be16(e + keysz + 4, 0);
            }
            nb += nbl;
            levels++;
            free(cur);
            cur = up; ncur = nbl;
            if (nbl == 1) { root = nb; break; }
        }
        free(cur);
    }
    /* the header: as it was, or as Jet 3.5 makes it (K.PX of VB6 oracle i9) */
    int hl = 0x800;
    unsigned char *h = calloc(1, (size_t)hl);
    if (p->pxhdr && p->pxhlen <= hl) memcpy(h, p->pxhdr, (size_t)p->pxhlen);
    else {
        p16(h + 0x12, p->pxtype == 4 ? 0x46 : 0x43);
        h[0x2C] = p->pxtype == 4 ? 0x64 : 0xD4; h[0x2D] = 0x01;
        h[0x39] = (unsigned char)p->ver;
        int o = 0x58;
        for (int i = 0; i < p->pk; i++) { h[o++] = p->f[i].t; h[o++] = p->f[i].sz; }
        o += 4;
        const char *sl = strrchr(p->pxfile, '/');
#ifdef _WIN32
        const char *bs = strrchr(p->pxfile, '\\'); if (bs > sl) sl = bs;
#endif
        char tn[80]; snprintf(tn, sizeof tn, "%.70s", sl ? sl + 1 : p->pxfile);
        for (char *q = tn; *q; q++) *q = (char)toupper((unsigned char)*q);
        memcpy(h + o, tn, strlen(tn)); o += 79;
        p16(h + 0x51, (unsigned)o);
    }
    p16(h, (unsigned)esz); p16(h + 2, (unsigned)hl); h[4] = (unsigned char)(p->pxtype ? p->pxtype : 1); h[5] = 2;
    p32(h + 6, (unsigned long)nblocks);
    p16(h + 0x0A, (unsigned)nb); p16(h + 0x0C, (unsigned)nb);
    p16(h + 0x0E, nb ? 1u : 0u); p16(h + 0x10, (unsigned)nb);
    p16(h + 0x1E, (unsigned)root); h[0x20] = (unsigned char)levels; p16(h + 0x21, (unsigned)p->pk);
    p16(h + 0x3A, (unsigned)nb);
    p32(h + 0x49, u32le(h + 0x49) + 1);
    long on = hl + (long)nb * bs;
    unsigned char *out = malloc((size_t)on);
    memcpy(out, h, (size_t)hl);
    if (nb) memcpy(out + hl, blocks, (size_t)nb * (size_t)bs);
    int r = save(p->pxfile, out, on);
    free(out); free(h); free(blocks);
    return r;
}
static int write_db(isrc *s, const char *path, pxfile *p)
{
    long bs = (long)p->blk * 1024;
    int per = (int)((bs - 6) / p->recsz);
    if (per < 1) per = 1;
    int nb = p->nrec ? (p->nrec + per - 1) / per : 0;
    long n = p->hlen + (long)nb * bs;
    unsigned char *b = calloc(1, (size_t)n + 1);
    memcpy(b, p->hdr, (size_t)p->hlen);
    p32(b + 6, (unsigned long)p->nrec);
    p16(b + 0x0A, (unsigned)nb); p16(b + 0x0C, (unsigned)nb);
    p16(b + 0x0E, nb ? 1u : 0u); p16(b + 0x10, (unsigned)nb);
    p16(b + 0x3A, (unsigned)nb);
    if (p->ver < 5 || p->ftype == 5 || p->ftype == 8) p32(b + 0x49, (unsigned long)(p->nrec + 1));
    else if (p->hlen >= 0x78) { p32(b + 0x70, p->nrec ? 1u : 0u); p32(b + 0x74, p->nrec ? 1u : 0u); }
    for (int k = 0; k < nb; k++) {
        unsigned char *bk = b + p->hlen + (long)k * bs;
        int from = k * per, cnt = p->nrec - from < per ? p->nrec - from : per;
        p16(bk, k + 1 < nb ? (unsigned)(k + 2) : 0); p16(bk + 2, (unsigned)k);
        p16(bk + 4, (unsigned)((cnt - 1) * p->recsz));
        memcpy(bk + 6, p->recs + (long)from * p->recsz, (size_t)cnt * (size_t)p->recsz);
    }
    int r = save(path, b, n);
    if (!r && p->ftype == 0 && p->pk > 0) r = write_px(s, p, b, nb);
    free(b);
    return r;
}
/* ---------------------------------------------------------------- secondary indexes (Jet 3.5) */
static int sec_klen;
static int sec_cmp(const void *a, const void *b) { return memcmp(a, b, (size_t)sec_klen); }
static char *sec_path(pxfile *p, const char *ext, char kind)
{
    char f[300]; snprintf(f, sizeof f, "%s.%c%s", p->base, kind, ext + 1);
    char real[300];
    vbos_dir *d = vbos_opendir(p->dir);
    if (d) {
        int isdir; const char *n;
        while ((n = vbos_readdir(d, &isdir)) != 0) if (!isdir && !strcasecmp(n, f)) { snprintf(real, sizeof real, "%s", n); snprintf(f, sizeof f, "%s", real); break; }
        vbos_closedir(d);
    }
    return isam_join(p->dir, f);
}
/* .Xnn and .Ynn of an index again from the records (VB6 oracle DEV-28 i11: K.X02, K.XG0 byte for byte but time) */
static int sec_write(isrc *s, pxfile *p, const pxsec *x)
{
    int nf = x->nk + p->pk + 1;
    pxf *f = calloc((size_t)nf, sizeof(pxf));
    for (int k = 0; k < x->nk; k++) { f[k] = p->f[x->kf[k]]; if (!x->comp) snprintf(f[k].name, sizeof f[k].name, "Sec Key"); }
    for (int k = 0; k < p->pk; k++) f[x->nk + k] = p->f[k];
    f[nf - 1].t = PX_SHORT; f[nf - 1].sz = 2; f[nf - 1].store = 2; snprintf(f[nf - 1].name, sizeof f[0].name, "Hint");
    int off = 0;
    for (int k = 0; k < nf; k++) { f[k].off = off; off += f[k].store; f[k].col = -1; }
    int recsz = off;
    long bs = (long)p->blk * 1024;
    int per = (int)((bs - 6) / p->recsz); if (per < 1) per = 1;
    unsigned char *recs = calloc((size_t)(p->nrec ? p->nrec : 1), (size_t)recsz);
    for (int i = 0; i < p->nrec; i++) {
        const unsigned char *r = p->recs + (long)i * p->recsz;
        unsigned char *o = recs + (long)i * recsz;
        for (int k = 0; k < nf - 1; k++) {
            const pxf *src = k < x->nk ? &p->f[x->kf[k]] : &p->f[k - x->nk];
            memcpy(o + f[k].off, r + src->off, (size_t)src->store);
        }
        put_be16(o + recsz - 2, i / per + 1);
    }
    sec_klen = recsz - 2;
    if (p->nrec > 1) qsort(recs, (size_t)p->nrec, (size_t)recsz, sec_cmp);
    char *xp = sec_path(p, x->ext, 'X'), *yp = sec_path(p, x->ext, 'Y');
    const char *sl = strrchr(xp, '/');
#ifdef _WIN32
    const char *bsl = strrchr(xp, '\\'); if (bsl > sl) sl = bsl;
#endif
    pxfile q; memset(&q, 0, sizeof q);
    q.hdr = new_header(s, sl ? sl + 1 : xp, f, nf, p->ver, x->nk + p->pk, &q.hlen);
    unsigned char *h = q.hdr;
    h[4] = (unsigned char)(x->comp ? 8 : 5);
    p16(h + 0x12, 0x45);
    h[0x15] = (unsigned char)(x->kf[0] + 1);
    h[0x2C] = 0xFF; h[0x2D] = 0x64; h[0x2E] = 0x63; h[0x2F] = 0xD4;
    if (p->ver >= 5) {
        int ne = 0x58 + (int)u16le(h + 0x66);
        for (int k = 0; k < nf; k++) p16(h + ne + 2 * k, (unsigned)(k < x->nk ? x->kf[k] + 1 : k + 1));
        if (x->comp) {                          /* (its name after the sort order) */
            int at = ne + 2 * nf + 6, L = (int)strlen(x->name);
            if (at + L + 1 < 0x7F0) { memcpy(h + at, x->name, (size_t)L); h[at + L] = 0; p16(h + 0x68, (unsigned)(at - 0x58)); p16(h + 0x51, (unsigned)(at + L + 1)); }
        }
    }
    q.ver = p->ver; q.ftype = x->comp ? 8 : 5; q.blk = 2; q.recsz = recsz; q.nf = nf; q.pk = x->nk + p->pk; q.f = f;
    q.recs = recs; q.nrec = p->nrec; q.jet35 = p->jet35; q.pxtype = 4; q.pxfile = yp;
    long ybn = 0; unsigned char *ybuf = 0;
    int r = write_db(s, xp, &q);
    if (!r) {                                   /* (its .Ynn from the blocks of the .Xnn) */
        ybuf = load(xp, &ybn);
        int nb = q.nrec ? (q.nrec + (int)((2048 - 6) / recsz) - 1) / (int)((2048 - 6) / recsz) : 0;
        r = ybuf ? write_px(s, &q, ybuf, nb) : -1;
    }
    free(ybuf); free(q.hdr); free(recs); free(f); free(xp); free(yp);
    return r;
}
/* the secondary indexes of a keyed table (its .Xnn) as the table has them */
static void sec_read(itab *t, pxfile *p)
{
    vbos_dir *d = vbos_opendir(p->dir);
    if (!d) return;
    int isdir; const char *n;
    char **found = 0; int nfound = 0;
    size_t bl = strlen(p->base);
    while ((n = vbos_readdir(d, &isdir)) != 0) {
        if (isdir || strlen(n) != bl + 4 || strncasecmp(n, p->base, bl) || n[bl] != '.' || (n[bl + 1] != 'x' && n[bl + 1] != 'X')) continue;
        found = realloc(found, sizeof(char *) * (size_t)(nfound + 1)); found[nfound++] = strdup(n);
    }
    vbos_closedir(d);
    for (int i = 1; i < nfound; i++)          /* (by their names: .X02 .X03 .XG0, VB6 oracle DEV-28 i11) */
        for (int j = i; j > 0 && strcasecmp(found[j - 1], found[j]) > 0; j--) { char *x = found[j]; found[j] = found[j - 1]; found[j - 1] = x; }
    for (int i = 0; i < nfound; i++) {
        char *path = isam_join(p->dir, found[i]);
        long xn; unsigned char *xb = load(path, &xn);
        pxfile x; memset(&x, 0, sizeof x);
        if (xb && !px_parse(xb, xn, &x) && (x.ftype == 5 || x.ftype == 8 || x.ftype == 3 || x.ftype == 6) && x.pk > p->pk && x.ver >= 5) {
            pxsec sc; memset(&sc, 0, sizeof sc);
            sc.nk = x.pk - p->pk; if (sc.nk > 8) sc.nk = 8;
            sc.comp = toupper((unsigned char)found[i][bl + 2]) >= 'G';
            snprintf(sc.ext, sizeof sc.ext, ".%c%c", toupper((unsigned char)found[i][bl + 2]), toupper((unsigned char)found[i][bl + 3]));
            int ok = 1;
            for (int k = 0; k < sc.nk; k++) {
                int fnum = x.names_end + 2 * k + 1 < x.hlen ? (int)u16le(xb + x.names_end + 2 * k) : 0;
                if (fnum < 1 || fnum > p->nf) ok = 0; else sc.kf[k] = fnum - 1;
            }
            if (ok) {
                if (sc.comp) {
                    int at = x.names_end + 2 * x.nf;
                    while (at < x.hlen && xb[at]) at++;            /* (the sort order) */
                    at++;
                    int k = 0;
                    while (at < x.hlen && xb[at] && k < 63) sc.name[k++] = (char)xb[at++];
                    sc.name[k] = 0;
                }
                if (!sc.name[0]) snprintf(sc.name, sizeof sc.name, "%s", p->f[sc.kf[0]].name);
                p->sec = realloc(p->sec, sizeof(pxsec) * (size_t)(p->nsec + 1)); p->sec[p->nsec++] = sc;
                t->idx = realloc(t->idx, sizeof(iidx) * (size_t)(t->nidx + 1));
                iidx *ix = &t->idx[t->nidx++];
                memset(ix, 0, sizeof *ix);
                snprintf(ix->name, sizeof ix->name, "%s", sc.name);
                for (int k = 0; k < sc.nk; k++) snprintf(ix->flds[ix->nf++], sizeof ix->flds[0], "%s", p->f[sc.kf[k]].name);
            }
        }
        free(xb); free(path); free(x.hdr); free(x.f); free(x.recs); free(x.ids);
        free(found[i]);
    }
    free(found);
}

static int pdx_commit(itab *t, char *msg, int cap)
{
    pxfile *p = t->fmt;
    int r = write_db(t->s, t->file, p);
    for (int i = 0; i < p->nsec && !r; i++) r = sec_write(t->s, p, &p->sec[i]);
    if (!r && p->mdirty && p->mbfile) { r = save(p->mbfile, p->mb, p->mblen); p->mdirty = 0; }
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", t->file);
    if (p->reorder) { t->reload = 1; p->reorder = 0; }   /* (the rows in the order of the key: read again) */
    return 0;
}

/* ---------------------------------------------------------------- DDL */
/* the file Jet makes for a new table: the name as given, 8 letters */
static void file_name(const char *name, char *out, int cap) { snprintf(out, (size_t)cap, "%.8s.DB", name); }
/* the field of a Jet type in a table of a version (VB6 oracle DEV-28 i8): 0, or the error */
static int field_of_type(isrc *s, const icol *in, pxf *f)
{
    memset(f, 0, sizeof *f);
    snprintf(f->name, sizeof f->name, "%.25s", in->name);
    int v5 = s->ver >= 5, v3 = s->ver <= 3;
    int blobsz = s->jet35 ? 36 : 26;
    switch (in->type) {
    case dbText: f->t = PX_ALPHA; f->sz = (unsigned char)(in->size > 0 && in->size <= 255 ? in->size : 255); break;
    case dbMemo:
        if (v3) { if (!isam_into_now || s->jet35) return 3259; f->t = PX_ALPHA; f->sz = 255; break; }   /* (SELECT INTO: Text 255) */
        f->t = PX_MEMO; f->sz = (unsigned char)blobsz; break;
    case dbLongBinary:
        if (v3) return 3259;
        f->t = PX_OLE; f->sz = (unsigned char)blobsz; break;
    case dbBinary: case dbGUID:
        if (v5) { f->t = PX_BYTES; f->sz = (unsigned char)(in->size > 0 && in->size <= 255 ? in->size : 255); }
        else { int n = in->size > 0 && in->size <= 255 ? in->size : 255; if (!s->jet35) n = (n + 1) / 2; f->t = PX_ALPHA; f->sz = (unsigned char)n; }
        break;
    case dbBoolean: if (v5) { f->t = PX_LOGICAL; f->sz = 1; } else { f->t = PX_SHORT; f->sz = 2; } break;
    case dbByte: case dbInteger: f->t = PX_SHORT; f->sz = 2; break;
    case dbLong:
        if (v5 && (in->attrs & 16)) { f->t = PX_AUTO; f->sz = 4; }
        else if (v5) { f->t = PX_LONG; f->sz = 4; }
        else { f->t = PX_NUMBER; f->sz = 8; }
        break;
    case dbDate: if (v5) { f->t = PX_STAMP; f->sz = 8; } else { f->t = PX_DATE; f->sz = 4; } break;
    default: f->t = PX_NUMBER; f->sz = 8; break;
    }
    f->store = store_of(f->t, f->sz);
    return 0;
}
static int pdx_create(isrc *s, const char *name, icol *cols, int ncols, iidx *idx, int nidx, char *msg, int cap)
{
    char real[1024];
    if (pdx_file(s, name, real, sizeof real)) return isam_err(msg, cap, 3010, "Table '%s' already exists.", name);
    /* the key: Jet 4 none (3125), Jet 3.5 its PrimaryKey on the first fields (else 3285, VB6 oracle DEV-28 i8, i10) */
    int keyed = 0;
    for (int i = 0; i < nidx; i++) {
        iidx *x = &idx[i];
        if (!x->primary && !x->unique) return isam_err(msg, cap, 3288, "Paradox index is not primary.");
        if (!s->jet35 || strcasecmp(x->name, "PrimaryKey") || !x->primary || keyed)
            return isam_err(msg, cap, 3125, "'%s' is not a valid name.  Make sure that it does not include invalid characters or punctuation and that it is not too long.", x->name);
        for (int q = 0; q < x->nf; q++)
            if (q >= ncols || strcasecmp(cols[q].name, x->flds[q])) return isam_err(msg, cap, 3285, "Invalid index definition.");
        keyed = x->nf;
    }
    pxf *f = calloc((size_t)(ncols ? ncols : 1), sizeof(pxf));
    int off = 0;
    for (int i = 0; i < ncols; i++) {
        int e = field_of_type(s, &cols[i], &f[i]);
        if (e) {
            free(f);
            int blobs = 1;
            for (int q = 0; q < ncols; q++) if (cols[q].type != dbMemo && cols[q].type != dbLongBinary) blobs = 0;
            if (s->jet35 && (isam_into_now || blobs)) return not_found(s, name, msg, cap);   /* (Jet 3.5: the file it did not make, VB6 oracle i8) */
            return isam_err(msg, cap, 3259, "Invalid field data type.");
        }
        f[i].off = off; off += f[i].store;
    }
    char fn[1024]; file_name(name, fn, sizeof fn);
    char *path = isam_join(s->path, fn);
    int ver = s->ver <= 3 ? 3 : 9;
    pxfile p; memset(&p, 0, sizeof p);
    p.hdr = new_header(s, fn, f, ncols, ver, keyed, &p.hlen);
    p.ver = ver; p.ftype = keyed ? 0 : 2; p.blk = 2; p.recsz = off; p.nf = ncols; p.pk = keyed; p.f = f; p.jet35 = s->jet35;
    int r = write_db(s, path, &p);
    int hasblob = 0;
    for (int i = 0; i < ncols; i++) if (f[i].t >= PX_MEMO && f[i].t <= PX_GRAPHIC) hasblob = 1;
    if (!r && hasblob) {
        char mf[1100]; snprintf(mf, sizeof mf, "%.8s.MB", name);
        char *mp = isam_join(s->path, mf);
        mb_new(&p);
        r = save(mp, p.mb, p.mblen);
        free(mp);
    }
    if (!r && keyed) {
        char xf[1100]; snprintf(xf, sizeof xf, "%.8s.PX", name);
        p.pxfile = isam_join(s->path, xf);
        r = write_px(s, &p, p.hdr, 0);
    }
    free(path); free(p.hdr); free(p.mb); free(p.pxfile); free(f);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", fn);
    return 0;
}
static int pdx_drop(isrc *s, const char *name, char *msg, int cap)
{
    char f[1024];
    if (!pdx_file(s, name, f, sizeof f)) return isam_err(msg, cap, 3376, "Table '%s' doesn't exist.", name);
    char base[1024]; strip_ext(f, base, sizeof base);
    char *p = isam_join(s->path, f); vbos_remove(p); free(p);
    /* its memos, its indexes (.PX, .Xnn / .Ynn) */
    vbos_dir *d = vbos_opendir(s->path);
    if (d) {
        int isdir; const char *n;
        char **gone = 0; int ng = 0;
        while ((n = vbos_readdir(d, &isdir)) != 0) {
            if (isdir) continue;
            const char *e = strrchr(n, '.');
            if (!e || (size_t)(e - n) != strlen(base) || strncasecmp(n, base, strlen(base))) continue;
            if (!strcasecmp(e, ".mb") || !strcasecmp(e, ".px") || ((e[1] == 'x' || e[1] == 'X' || e[1] == 'y' || e[1] == 'Y') && isalnum((unsigned char)e[2]) && isalnum((unsigned char)e[3]) && !e[4])) {
                gone = realloc(gone, sizeof(char *) * (size_t)(ng + 1)); gone[ng++] = strdup(n);
            }
        }
        vbos_closedir(d);
        for (int i = 0; i < ng; i++) { char *q = isam_join(s->path, gone[i]); vbos_remove(q); free(q); free(gone[i]); }
        free(gone);
    }
    return 0;
}
/* an index: a table without a key takes none but (Jet 3.5, empty) its PrimaryKey on its first fields, which makes it
 * keyed; a keyed table no other (VB6 oracle DEV-28 i8, i10: 3288, 3125, 3282, 3285, 3287) */
static int pdx_index(itab *t, iidx *ix, char *msg, int cap)
{
    pxfile *p = t->fmt;
    int keyed = p->ftype == 0 && p->pk > 0;
    if (keyed && t->s->jet35 && !ix->primary) {    /* (Jet 3.5: a secondary index of a keyed table, VB6 oracle i11) */
        pxsec sc; memset(&sc, 0, sizeof sc);
        for (int q = 0; q < ix->nf && q < 8; q++) {
            if (ix->desc[q]) return isam_err(msg, cap, 3251, "Operation is not supported for this type of object.");
            int k = -1;
            for (int c = 0; c < p->nf; c++) if (!strcasecmp(p->f[c].name, ix->flds[q])) k = c;
            if (k < 0) return isam_err(msg, cap, 3265, "Item not found in this collection.");
            if (p->f[k].t >= PX_MEMO && p->f[k].t <= PX_GRAPHIC) return isam_err(msg, cap, 3287, "Can't create index on the given field.");
            sc.kf[sc.nk++] = k;
        }
        sc.comp = sc.nk > 1;
        for (int i = 0; i < p->nsec; i++)
            if ((!sc.comp && !p->sec[i].comp && p->sec[i].kf[0] == sc.kf[0]) || !strcasecmp(p->sec[i].name, ix->name))
                return isam_err(msg, cap, 3375, "Table '%s' already has an index named '%s'.", t->name, ix->name);
        if (sc.comp) {
            snprintf(sc.name, sizeof sc.name, "%.63s", ix->name);
            for (char L = 'G'; L <= 'Z' && !sc.ext[0]; L++)
                for (char dgt = '0'; dgt <= '9' && !sc.ext[0]; dgt++) {
                    int used = 0;
                    for (int i = 0; i < p->nsec; i++) if (p->sec[i].ext[1] == L && p->sec[i].ext[2] == dgt) used = 1;
                    if (!used) snprintf(sc.ext, sizeof sc.ext, ".%c%c", L, dgt);
                }
        } else {
            snprintf(sc.name, sizeof sc.name, "%s", p->f[sc.kf[0]].name);
            snprintf(sc.ext, sizeof sc.ext, ".%02X", sc.kf[0] + 1);
        }
        int r = sec_write(t->s, p, &sc);
        if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", t->file);
        p->sec = realloc(p->sec, sizeof(pxsec) * (size_t)(p->nsec + 1)); p->sec[p->nsec++] = sc;
        return 0;
    }
    if (!ix->primary && !ix->unique) {
        if (!keyed) return isam_err(msg, cap, 3288, "Paradox index is not primary.");
        return isam_err(msg, cap, 3125, "'%s' is not a valid name.  Make sure that it does not include invalid characters or punctuation and that it is not too long.", ix->name);
    }
    if (t->s->jet35 && p->nrec > 0) return isam_err(msg, cap, 3282, "Operation not supported on a table that contains data.");
    if (!t->s->jet35 || keyed || !ix->primary || strcasecmp(ix->name, "PrimaryKey"))
        return isam_err(msg, cap, 3125, "'%s' is not a valid name.  Make sure that it does not include invalid characters or punctuation and that it is not too long.", ix->name);
    for (int q = 0; q < ix->nf; q++)
        if (q >= p->nf || strcasecmp(p->f[q].name, ix->flds[q])) return isam_err(msg, cap, 3285, "Invalid index definition.");
    /* (the table again, keyed) */
    const char *sl = strrchr(t->file, '/');
#ifdef _WIN32
    const char *bs = strrchr(t->file, '\\'); if (bs > sl) sl = bs;
#endif
    pxfile q; memset(&q, 0, sizeof q);
    q.hdr = new_header(t->s, sl ? sl + 1 : t->file, p->f, p->nf, p->ver, ix->nf, &q.hlen);
    q.ver = p->ver; q.ftype = 0; q.blk = p->blk; q.recsz = p->recsz; q.nf = p->nf; q.pk = ix->nf; q.f = p->f; q.jet35 = p->jet35;
    char base[1024]; strip_ext(t->file, base, sizeof base);
    char xf[1100]; snprintf(xf, sizeof xf, "%s.PX", base);
    q.pxfile = isam_join(t->s->path, xf);
    int r = write_db(t->s, t->file, &q);
    if (!r) r = write_px(t->s, &q, q.hdr, 0);
    free(q.hdr); free(q.pxfile);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", t->file);
    return 0;
}
static int pdx_drop_index(itab *t, const char *name, char *msg, int cap)
{
    pxfile *p = t->fmt;
    for (int i = 0; i < p->nsec; i++) if (!strcasecmp(p->sec[i].name, name)) {   /* (a secondary index: its files) */
        char *xp = sec_path(p, p->sec[i].ext, 'X'), *yp = sec_path(p, p->sec[i].ext, 'Y');
        vbos_remove(xp); vbos_remove(yp); free(xp); free(yp);
        memmove(&p->sec[i], &p->sec[i + 1], sizeof(pxsec) * (size_t)(p->nsec - i - 1));
        p->nsec--;
        return 0;
    }
    return isam_err(msg, cap, 3372, "No such index '%s' on table '%s'.", name, t->name);   /* (VB6 oracle DEV-28 i11) */
}
static int pdx_add_field(itab *t, icol *c, char *msg, int cap)
{
    pxfile *p = t->fmt;
    if (p->nrec > 0) return isam_err(msg, cap, 3370, "Cannot modify the design of table '%s'.  It is in a read-only database.", t->name);
    pxf *f = calloc((size_t)p->nf + 1, sizeof(pxf));
    memcpy(f, p->f, sizeof(pxf) * (size_t)p->nf);
    int e = field_of_type(t->s, c, &f[p->nf]);
    if (e) { free(f); return isam_err(msg, cap, 3259, "Invalid field data type."); }
    f[p->nf].off = p->recsz;
    int nf = p->nf + 1;
    char fn[1024]; const char *sl = strrchr(t->file, '/');
#ifdef _WIN32
    const char *bs = strrchr(t->file, '\\'); if (bs > sl) sl = bs;
#endif
    snprintf(fn, sizeof fn, "%s", sl ? sl + 1 : t->file);
    pxfile q; memset(&q, 0, sizeof q);
    q.hdr = new_header(t->s, fn, f, nf, p->ver, p->ftype == 0 ? p->pk : 0, &q.hlen);
    q.ver = p->ver; q.ftype = p->ftype; q.blk = p->blk; q.recsz = p->recsz + f[p->nf].store; q.nf = nf; q.pk = p->pk; q.f = f;
    int r = write_db(t->s, t->file, &q);
    int blob = f[p->nf].t >= PX_MEMO && f[p->nf].t <= PX_GRAPHIC;
    if (!r && blob && !p->mbfile) {
        char base[1024]; strip_ext(t->file, base, sizeof base);
        char mf[1100]; snprintf(mf, sizeof mf, "%s.MB", base);
        char *mp = isam_join(t->s->path, mf);
        mb_new(&q);
        r = save(mp, q.mb, q.mblen);
        free(mp); free(q.mb);
    }
    free(q.hdr); free(f);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", t->file);
    return 0;
}
/* a field dropped: a table with records 3370 (VB6 oracle DEV-28 i8); an empty one made again without it */
static int pdx_drop_field(itab *t, const char *name, char *msg, int cap)
{
    pxfile *p = t->fmt;
    if (p->nrec > 0) return isam_err(msg, cap, 3370, "Cannot modify the design of table '%s'.  It is in a read-only database.", t->name);
    int k = -1;
    for (int i = 0; i < p->nf; i++) if (!strcasecmp(p->f[i].name, name)) k = i;
    if (k < 0) return isam_err(msg, cap, 3265, "Item not found in this collection.");
    if (k < p->pk || p->nf == 1) return isam_err(msg, cap, 3280, "Can't delete a field that is part of an index or is needed by the system.");
    pxf *f = calloc((size_t)p->nf, sizeof(pxf));
    int nf = 0, off = 0;
    for (int i = 0; i < p->nf; i++) if (i != k) { f[nf] = p->f[i]; f[nf].off = off; off += f[nf].store; nf++; }
    const char *sl = strrchr(t->file, '/');
#ifdef _WIN32
    const char *bs = strrchr(t->file, '\\'); if (bs > sl) sl = bs;
#endif
    pxfile q; memset(&q, 0, sizeof q);
    q.hdr = new_header(t->s, sl ? sl + 1 : t->file, f, nf, p->ver, p->ftype == 0 ? p->pk : 0, &q.hlen);
    q.ver = p->ver; q.ftype = p->ftype; q.blk = p->blk; q.recsz = off; q.nf = nf; q.pk = p->pk; q.f = f; q.jet35 = p->jet35;
    int r = write_db(t->s, t->file, &q);
    free(q.hdr); free(f);
    if (r) return isam_err(msg, cap, 3051, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", t->file);
    return 0;
}
static void pdx_src_free(isrc *s) { (void)s; }

const isam_ops isam_pdx_ops = {
    pdx_tables, pdx_read, pdx_insert, pdx_update, pdx_delete, pdx_commit, pdx_create, pdx_drop, pdx_index,
    pdx_drop_index, pdx_add_field, pdx_table_name, pdx_tab_free, pdx_src_free, pdx_drop_field
};
