/* rds.inc - Remote Data Services of MDAC 2.x (RDS 6.0 on Windows 7; Phase 41), written again over the ADO of
 * LinBASIC Studio: RDS.DataControl, RDS.DataSpace and RDSServer.DataFactory, the objects DataSpace.CreateObject
 * gives (in the process, or a proxy of a server), and the RDS Transport Protocol of [MS-ADTG]: an HTTP POST to
 * /msadc/msadcs.dll/ProgID.Method whose body is the arguments as application/x-varg MIME parts (Variants in the
 * order opposite to the parameters'), a recordset as an Advanced Data TableGram (the ADTG). The client (a proxy,
 * a DataControl with Server, Connect and SQL) and the server (rds_serve: the tool lbrdsd) speak it as msadco.dll
 * and msadcs.dll do: the VB6 oracle tests/db/d_rds41 (VB-TESTS/DEV-41: VB6, IIS 7.5 and msadcs.dll on Windows 7,
 * the traffic recorded through a relay) gives the bytes, the defaults, the errors and the events.
 * Phase 51 (oracle tests/db/d_rds51, VB-TESTS/DEV-51: IIS 7.5 with http and https, MSDFMAP.Handler, a business object
 * of VB6): https:// servers (rdsnet.c), the handler of the server and its customization file (msdfmap.ini: [connect],
 * [sql], [userlist], [logs]) and its safe mode, ExecuteOptions = adcExecAsync (the request in a thread of its own,
 * its end delivered by DoEvents and the event loop: ReadyState, onreadystatechange, onerror, Cancel), business
 * objects of the server (DataSpace.CreateObject: the classes of ActiveX DLLs compiled into the server, lbvc --rdsd).
 * Included by ado.c (its recordsets: ars, the batch of changes, the rows in memory).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <time.h>
#include <stdint.h>
#ifndef _WIN32
#include <dirent.h>
#endif
/* the sockets and TLS (rdsnet.c) */
intptr_t rdsnet_connect(const char *host, const char *port);
intptr_t rdsnet_connect2(const char *host, const char *port, int *werr);
intptr_t rdsnet_connect_tls(const char *host, const char *port, int *werr);
int rdsnet_send(intptr_t s, const void *p, int n);
int rdsnet_recv(intptr_t s, void *p, int n, int timeout_ms);
void rdsnet_close(intptr_t s);
intptr_t rdsnet_listen_tls(const char *addr, int port, const char *cert, const char *key);
int rdsnet_wait(intptr_t *lh, int n, int *ready, int timeout_ms);
intptr_t rdsnet_accept(intptr_t ls, int timeout_ms);
void rdsnet_unlisten(intptr_t ls);
int rdsnet_thread(void (*fn)(void *), void *arg);
void rdsnet_signals(volatile int *stop);
#ifdef _WIN32
int rdsnet_wininet(int https, const char *host, int port, const char *path, const char *hdrs, const void *body, int n,
                   int timeout_ms, int *status, unsigned char **out, int *outn);
#endif
/* the background work of the runtime (lib.c: DoEvents and the event loop of the forms ask it) */
void vb_idle_add(int (*fn)(void));

extern const vb_class vb_cls_rds_datacontrol, vb_cls_rds_dataspace, vb_cls_rds_datafactory, vb_cls_rds_object;

#define SRC_RDS "Microsoft ADO/RDS"
#define RDS_E_INVALIDARGS 4116                  /* 0x800A1014: One or more arguments are invalid. */
#define RDS_E_NOTOPEN 4115                      /* 0x800A1013: Recordset is not open. */
#define RDS_E_METHODFAILED 4100                 /* 0x800A1004 */
static const char *MSG_RDS_ARGS = "One or more arguments are invalid.";
static const char *MSG_RDS_NOTOPEN = "Recordset is not open.";
#define RDS_E_PENDING 4113                      /* 0x800A1011 */
static const char *MSG_RDS_PENDING = "Operation cannot be performed while async operation is pending.";
#define HR_NOCONNECT ((vb_i32)0x80072EFD)       /* Internet Client Error: Cannot Connect to Server. (WinINet 12029) */
#define HR_DENIED ((vb_i32)0x80070005)          /* the handler of the server, a business object it does not launch */
static const char *MSG_DENIED = "RDS Server Error: The server has denied access to the RDS Handler used to access this "
                                "page. See the Server Administrator for more information about server security settings.";
static const char *MSG_DENIED_DEFAULT = "RDS Server Error: The server has denied access to the default RDS Handler used "
                                "to access this page. See the Server Administrator for more information about server "
                                "security settings.";
static const char *MSG_NOTSAFE = "RDS Server Error: The RDS Handler used to access this page is not recognized as a safe "
                                "handler by the server. See the Server Administrator for more information about server "
                                "security settings.";

/* ---------------------------------------------------------------- bytes */
typedef struct rb { unsigned char *p; size_t n, cap; } rb;
static void rb_put(rb *b, const void *d, size_t n)
{
    if (b->n + n + 1 > b->cap) {
        b->cap = (b->n + n + 1) * 2 + 64;
        b->p = realloc(b->p, b->cap);
    }
    if (n) memcpy(b->p + b->n, d, n);
    b->n += n;
}
static void rb_u8(rb *b, int v) { unsigned char c = (unsigned char)v; rb_put(b, &c, 1); }
static void rb_u16(rb *b, unsigned v) { unsigned char c[2] = { (unsigned char)v, (unsigned char)(v >> 8) }; rb_put(b, c, 2); }
static void rb_u32(rb *b, unsigned v) { unsigned char c[4] = { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16), (unsigned char)(v >> 24) }; rb_put(b, c, 4); }
static void rb_u64(rb *b, unsigned long long v) { rb_u32(b, (unsigned)v); rb_u32(b, (unsigned)(v >> 32)); }
static void rb_str(rb *b, const char *s) { rb_put(b, s, strlen(s)); }
static void rb_free(rb *b) { free(b->p); b->p = 0; b->n = b->cap = 0; }
static void rb_set16(rb *b, size_t at, unsigned v) { b->p[at] = (unsigned char)v; b->p[at + 1] = (unsigned char)(v >> 8); }

typedef struct rr { const unsigned char *p; size_t n, o; int bad; } rr;     /* a reader */
static int rr_need(rr *r, size_t k) { if (r->o + k > r->n) { r->bad = 1; return 0; } return 1; }
static unsigned rr_u8(rr *r) { if (!rr_need(r, 1)) return 0; return r->p[r->o++]; }
static unsigned rr_u16(rr *r) { if (!rr_need(r, 2)) return 0; unsigned v = r->p[r->o] | r->p[r->o + 1] << 8; r->o += 2; return v; }
static unsigned rr_u32(rr *r) { if (!rr_need(r, 4)) return 0; const unsigned char *q = r->p + r->o; r->o += 4; return q[0] | q[1] << 8 | q[2] << 16 | (unsigned)q[3] << 24; }
static unsigned long long rr_u64(rr *r) { unsigned long long lo = rr_u32(r); return lo | (unsigned long long)rr_u32(r) << 32; }
static const unsigned char *rr_raw(rr *r, size_t k) { if (!rr_need(r, k)) return 0; const unsigned char *q = r->p + r->o; r->o += k; return q; }

/* a String as UTF-16LE bytes, and back */
static void rb_wstr(rb *b, vbs s) { for (vb_i32 i = 0; i < s.len; i++) rb_u16(b, s.p[i]); }
static vbs ws_from(const unsigned char *q, size_t bytes)
{
    vbs s = vb_stmp((vb_i32)(bytes / 2));
    for (size_t i = 0; i < bytes / 2; i++) s.p[i] = (vb_wchar)(q[2 * i] | q[2 * i + 1] << 8);
    return s;
}
static void rb_wutf8(rb *b, const char *u) { rb_wstr(b, vb_sfromutf8(u ? u : "")); }

static const unsigned char CLSID_RECORDSET[16] = { 0x35, 0x05, 0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xaa, 0, 0x6d, 0x2e, 0xa4 };
static const unsigned char GUID_TG[16] = { 0xb6, 0x92, 0xf2, 0x3f, 0x04, 0xb2, 0xcf, 0x11, 0x8d, 0x23, 0, 0xaa, 0, 0x5f, 0xfe, 0x58 };
static const unsigned char GUID_RESULT[16] = { 0xd2, 0xad, 0x63, 0xf6, 0x02, 0xeb, 0xcf, 0x11, 0xb0, 0xe3, 0, 0xaa, 0, 0x3f, 0, 0x0f };
static const unsigned char DBPROPSET_ROWSET[16] = { 0xbe, 0x22, 0xb5, 0xc8, 0xf3, 0x5c, 0xce, 0x11, 0xad, 0xe5, 0, 0xaa, 0, 0x44, 0x77, 0x3d };
static const unsigned char DBPROPSET_ADC[16] = { 0xc1, 0x3c, 0x8e, 0xb6, 0xeb, 0x6d, 0xd0, 0x11, 0x8d, 0xf6, 0, 0xaa, 0, 0x5f, 0xfe, 0x58 };

/* ---------------------------------------------------------------- the TableGram (ADTG) */
/* DBTYPEs of the wire */
enum { DBT_STR = 129, DBT_WSTR = 130, DBT_BYTES = 128, DBT_NUMERIC = 131, DBT_DBDATE = 133, DBT_DBTIME = 134, DBT_DBTS = 135 };
enum { DBCF_MAYDEFER = 0x2, DBCF_WRITE = 0x4, DBCF_WRITEUNKNOWN = 0x8, DBCF_FIXED = 0x10, DBCF_ISNULLABLE = 0x20,
       DBCF_MAYBENULL = 0x40, DBCF_ISLONG = 0x80 };

typedef struct tgcol {
    char *name, *bname;                         /* the column, its name in the base table (or 0) */
    int bord;                                   /* its ordinal in the base table, 0 */
    int dbtype, size, prec, scale, flags;       /* what the wire says */
    int adtype;                                 /* the type of ADO */
    int iskey, autoinc;
    char *catalog;                              /* its base catalog (SQL Server: the database), 0 */
} tgcol;
typedef struct tgrow { int op; vbvar *orig; vbvar *now; int *dirty; } tgrow;   /* op: 0 unchanged, 1 new, 2 changed, 3 deleted */
typedef struct tgram {
    tgcol *cols; int ncols;
    char *table;                                /* the base table, 0 */
    char *catalog;                              /* ... its catalog, 0 (Phase 64 part 4, VB6 oracle d_save64s) */
    tgrow *rows; int nrows;
    int rowcount;                               /* what the result descriptor says (-1: the changes only) */
} tgram;

static char *ps_ndup2(const char *s, size_t n)  /* (strndup: not in mingw-w64) */
{
    char *p = malloc(n + 1);
    memcpy(p, s, n); p[n] = 0;
    return p;
}
static void tg_free(tgram *g)
{
    for (int i = 0; i < g->ncols; i++) { free(g->cols[i].name); free(g->cols[i].bname); free(g->cols[i].catalog); }
    for (int i = 0; i < g->nrows; i++) {
        for (int c = 0; c < g->ncols; c++) {
            if (g->rows[i].orig) vb_vfree(&g->rows[i].orig[c]);
            if (g->rows[i].now) vb_vfree(&g->rows[i].now[c]);
        }
        free(g->rows[i].orig); free(g->rows[i].now); free(g->rows[i].dirty);
    }
    free(g->cols); free(g->rows); free(g->table); free(g->catalog);
    memset(g, 0, sizeof *g);
}

/* the ADO type of a column of the wire, and the wire's of an ADO type */
static int ad_of_db(int dbtype, int flags)
{
    int fixed = flags & DBCF_FIXED, lng = flags & DBCF_ISLONG;
    switch (dbtype) {
    case DBT_STR: return lng ? adLongVarChar : fixed ? adChar : adVarChar;
    case DBT_WSTR: case 8: return lng ? adLongVarWChar : fixed ? adWChar : adVarWChar;
    case DBT_BYTES: return lng ? adLongVarBinary : fixed ? adBinary : adVarBinary;
    }
    return dbtype;
}
static int db_of_ad(int ad, int *flags)
{
    switch (ad) {
    case adVarChar: *flags &= ~DBCF_FIXED; return DBT_STR;
    case adLongVarChar: *flags = (*flags & ~DBCF_FIXED) | DBCF_ISLONG; return DBT_STR;
    case adChar: *flags |= DBCF_FIXED; return DBT_STR;
    case adVarWChar: case adBSTR: *flags &= ~DBCF_FIXED; return DBT_WSTR;
    case adLongVarWChar: *flags = (*flags & ~DBCF_FIXED) | DBCF_ISLONG; return DBT_WSTR;
    case adWChar: *flags |= DBCF_FIXED; return DBT_WSTR;
    case adVarBinary: *flags &= ~DBCF_FIXED; return DBT_BYTES;
    case adLongVarBinary: *flags = (*flags & ~DBCF_FIXED) | DBCF_ISLONG; return DBT_BYTES;
    case adBinary: *flags |= DBCF_FIXED; return DBT_BYTES;
    }
    return ad;
}
static int is_var_type(int db) { return db == DBT_STR || db == DBT_WSTR || db == DBT_BYTES || db == 8; }
static int fixed_size_of(int db)
{
    switch (db) {
    case adSmallInt: case adBoolean: case adUnsignedSmallInt: return 2;
    case adTinyInt: case adUnsignedTinyInt: return 1;
    case adInteger: case adUnsignedInt: case adSingle: case adError: return 4;
    case adDouble: case adCurrency: case adDate: case adBigInt: case 21: return 8;
    case adGUID: case adDecimal: case DBT_DBTS: return 16;
    case DBT_NUMERIC: return 19;
    case DBT_DBDATE: case DBT_DBTIME: return 6;
    }
    return 0;
}

/* a value of a column onto the wire */
static void tg_put_value(rb *b, const tgcol *c, vbvar v)
{
    int t = c->dbtype;
    switch (t) {
    case adSmallInt: case adUnsignedSmallInt: rb_u16(b, (unsigned)(vb_i16)vb_v2l(v)); return;
    case adBoolean: rb_u16(b, vb_v2l(v) ? 0xFFFF : 0); return;
    case adTinyInt: case adUnsignedTinyInt: rb_u8(b, vb_v2l(v)); return;
    case adInteger: case adUnsignedInt: case adError: rb_u32(b, (unsigned)vb_v2l(v)); return;
    case adSingle: { float f = (float)vb_v2d(v); vb_u32 u; memcpy(&u, &f, 4); rb_u32(b, u); return; }
    case adDouble: case adDate: { double d = v.vt == VT_DATE ? v.u.d : vb_v2d(v); unsigned long long u; memcpy(&u, &d, 8); rb_u64(b, u); return; }
    case adCurrency: { vbvar c2 = vb_v_c(vb_ccur(vb_v2d(v))); if (v.vt == VT_CY) c2 = v; rb_u64(b, (unsigned long long)c2.u.cy); return; }
    case adBigInt: case 21: { double d = vb_v2d(v); rb_u64(b, (unsigned long long)(long long)d); return; }
    case adGUID: {                              /* "{xxxxxxxx-...}" as its 16 bytes */
        unsigned char g[16] = { 0 }; const char *s = vb_stoutf8(vb_v2s(v));
        unsigned a, bb, cc, d[8];
        if (sscanf(s, "{%8x-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x}", &a, &bb, &cc, &d[0], &d[1], &d[2], &d[3], &d[4], &d[5], &d[6], &d[7]) == 11) {
            g[0] = a; g[1] = a >> 8; g[2] = a >> 16; g[3] = a >> 24; g[4] = bb; g[5] = bb >> 8; g[6] = cc; g[7] = cc >> 8;
            for (int i = 0; i < 8; i++) g[8 + i] = (unsigned char)d[i];
        }
        rb_put(b, g, 16); return;
    }
    case adDecimal: {
        double d = vb_v2d(v); int neg = d < 0; if (neg) d = -d;
        unsigned long long m = (unsigned long long)(d * 10000.0 + 0.5);
        rb_u16(b, 0); rb_u8(b, 4); rb_u8(b, neg ? 0x80 : 0); rb_u32(b, 0); rb_u64(b, m); return;
    }
    case DBT_NUMERIC: {
        double d = vb_v2d(v); int neg = d < 0; if (neg) d = -d;
        int sc = c->scale > 0 && c->scale < 28 ? c->scale : 0;
        double m = d; for (int i = 0; i < sc; i++) m *= 10;
        unsigned long long u = (unsigned long long)(m + 0.5);
        rb_u8(b, c->prec > 0 && c->prec < 39 ? c->prec : 18); rb_u8(b, sc); rb_u8(b, neg ? 0 : 1);
        rb_u64(b, u); rb_u64(b, 0); return;
    }
    case DBT_DBDATE: case DBT_DBTIME: case DBT_DBTS: {
        double d = v.vt == VT_DATE ? v.u.d : vb_v2date(v);
        vb_i32 y = vb_year(d), mo = vb_month(d), dd = vb_day(d), h = vb_hour(d), mi = vb_minute(d), se = vb_second(d);
        if (t == DBT_DBDATE) { rb_u16(b, (unsigned)y); rb_u16(b, (unsigned)mo); rb_u16(b, (unsigned)dd); }
        else if (t == DBT_DBTIME) { rb_u16(b, (unsigned)h); rb_u16(b, (unsigned)mi); rb_u16(b, (unsigned)se); }
        else { rb_u16(b, (unsigned)y); rb_u16(b, (unsigned)mo); rb_u16(b, (unsigned)dd); rb_u16(b, (unsigned)h); rb_u16(b, (unsigned)mi); rb_u16(b, (unsigned)se); rb_u32(b, 0); }
        return;
    }
    }
    /* the variable types: the length (a byte under 256), the bytes */
    rb data = { 0 };
    if (t == DBT_BYTES) {
        if (v.vt & VT_ARRAY) { vbarr *a = vb_v_arrptr(v); if (a && a->n) rb_put(&data, a->data, (size_t)a->n); }
        else { vbs s = vb_v2s(v); rb_put(&data, s.p, (size_t)s.len * 2); }
    } else if (t == DBT_STR) {
        const char *u = vb_stoutf8(vb_v2s(v));         /* (ANSI: Latin-1 of the characters) */
        vbs s = vb_sfromutf8(u);
        for (vb_i32 i = 0; i < s.len; i++) rb_u8(&data, s.p[i] < 256 ? s.p[i] : '?');
    } else rb_wstr(&data, vb_v2s(v));
    if (c->flags & DBCF_FIXED) {
        size_t want = (size_t)c->size * (t == DBT_WSTR || t == 8 ? 2 : 1);
        while (data.n < want) { if (t == DBT_WSTR || t == 8) rb_u16(&data, ' '); else rb_u8(&data, t == DBT_STR ? ' ' : 0); }
        rb_put(b, data.p, want);
    } else {
        if (c->size < 256) rb_u8(b, (int)data.n); else rb_u32(b, (unsigned)data.n);
        rb_put(b, data.p, data.n);
    }
    rb_free(&data);
}
static vbvar tg_get_value(rr *r, const tgcol *c)
{
    int t = c->dbtype;
    switch (t) {
    case adSmallInt: return vb_v_i((vb_i16)rr_u16(r));
    case adUnsignedSmallInt: return vb_v_l((vb_i32)rr_u16(r));
    case adBoolean: return vb_v_bool(rr_u16(r) ? -1 : 0);
    case adTinyInt: return vb_v_i((vb_i16)(signed char)rr_u8(r));
    case adUnsignedTinyInt: return vb_v_byte((vb_u8)rr_u8(r));
    case adInteger: return vb_v_l((vb_i32)rr_u32(r));
    case adUnsignedInt: return vb_v_d((double)rr_u32(r));
    case adError: return vb_v_l((vb_i32)rr_u32(r));
    case adSingle: { vb_u32 u = rr_u32(r); float f; memcpy(&f, &u, 4); return vb_v_f(f); }
    case adDouble: { unsigned long long u = rr_u64(r); double d; memcpy(&d, &u, 8); return vb_v_d(d); }
    case adDate: { unsigned long long u = rr_u64(r); double d; memcpy(&d, &u, 8); return vb_v_date(d); }
    case adCurrency: return vb_v_c((vb_cy)rr_u64(r));
    case adBigInt: case 21: return vb_v_d((double)(long long)rr_u64(r));
    case adGUID: {
        const unsigned char *g = rr_raw(r, 16); char s[40];
        if (!g) return vb_v_null();
        snprintf(s, sizeof s, "{%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X}", g[3], g[2], g[1], g[0], g[5], g[4], g[7], g[6],
                 g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
        return vstr(s);
    }
    case adDecimal: {
        rr_u16(r); int sc = (int)rr_u8(r), sg = (int)rr_u8(r); rr_u32(r); unsigned long long m = rr_u64(r);
        double d = (double)m; for (int i = 0; i < sc; i++) d /= 10;
        return vb_v_d(sg & 0x80 ? -d : d);
    }
    case DBT_NUMERIC: {
        rr_u8(r); int sc = (int)rr_u8(r), sg = (int)rr_u8(r); unsigned long long m = rr_u64(r), hi = rr_u64(r);
        if (!hi && sc >= 0 && sc <= 28) {       /* a Decimal (as ADO gives it: d_save64) */
            char dg[64], tx[80]; int n = snprintf(dg, sizeof dg, "%llu", m), k = 0;
            if (!sg) tx[k++] = '-';
            if (n <= sc) { tx[k++] = '0'; tx[k++] = '.'; for (int i = n; i < sc; i++) tx[k++] = '0'; memcpy(tx + k, dg, (size_t)n); k += n; }
            else { memcpy(tx + k, dg, (size_t)(n - sc)); k += n - sc; if (sc) { tx[k++] = '.'; memcpy(tx + k, dg + n - sc, (size_t)sc); k += sc; } }
            tx[k] = 0;
            vbvar dv = vb_dec_from_ascii(tx);
            if (dv.vt == VT_DECIMAL) return dv;
        }
        double d = (double)m; for (int i = 0; i < sc; i++) d /= 10;
        return vb_v_d(sg ? d : -d);
    }
    case DBT_DBDATE: { int y = (vb_i16)rr_u16(r), mo = (int)rr_u16(r), d = (int)rr_u16(r); return vb_v_date(vb_dateserial(y, mo, d)); }
    case DBT_DBTIME: { int h = (int)rr_u16(r), mi = (int)rr_u16(r), s = (int)rr_u16(r); return vb_v_date(vb_timeserial(h, mi, s)); }
    case DBT_DBTS: {
        int y = (vb_i16)rr_u16(r), mo = (int)rr_u16(r), d = (int)rr_u16(r), h = (int)rr_u16(r), mi = (int)rr_u16(r), s = (int)rr_u16(r); rr_u32(r);
        return vb_v_date(vb_dateserial(y, mo, d) + vb_timeserial(h, mi, s));
    }
    }
    size_t n;
    if (c->flags & DBCF_FIXED) n = (size_t)c->size * (t == DBT_WSTR || t == 8 ? 2 : 1);
    else n = c->size < 256 ? rr_u8(r) : rr_u32(r);
    const unsigned char *q = rr_raw(r, n);
    if (!q) return vb_v_null();
    if (t == DBT_BYTES) {
        vbarr *a = vb_atmp();
        vb_adim(a, 1, VBA_PLAIN, 0, 1, 0, (vb_i32)n - 1);
        if (n) memcpy(a->data, q, n);
        return vb_v_arr(a, VT_UI1);
    }
    if (t == DBT_STR) {
        vbs s = vb_stmp((vb_i32)n);
        for (size_t i = 0; i < n; i++) s.p[i] = q[i];
        return vb_v_s(s);
    }
    return vb_v_s(ws_from(q, n));
}

static int tg_nullable(const tgcol *c) { return (c->flags & (DBCF_ISNULLABLE | DBCF_MAYBENULL)) != 0; }
static int tg_nnull(const tgram *g) { int k = 0; for (int i = 0; i < g->ncols; i++) if (tg_nullable(&g->cols[i])) k++; return k; }

static void rb_lps(rb *b, const char *u)       /* LENGTH-PREFIXED-STRING: characters, UTF-16 */
{
    vbs s = vb_sfromutf8(u ? u : "");
    rb_u16(b, (unsigned)s.len); rb_wstr(b, s);
}
static char *rr_lps(rr *r)
{
    unsigned n = rr_u16(r);
    const unsigned char *q = rr_raw(r, (size_t)n * 2);
    return strdup(q ? vb_stoutf8(ws_from(q, (size_t)n * 2)) : "");
}

/* the TableGram of g into b */
static void tg_write(rb *b, const tgram *g)
{
    rb_u8(b, 0x01); rb_u8(b, 7); rb_str(b, "TG!"); rb_u8(b, 0); rb_u8(b, 0); rb_u8(b, 0); rb_u8(b, 0);
    rb_u8(b, 0x02); rb_u16(b, 25); rb_put(b, GUID_TG, 16); rb_u8(b, 1); rb_u32(b, 0); rb_u32(b, 0);
    /* the result descriptor: the columns, the tables, the rows; its properties */
    rb_u8(b, 0x03); size_t at = b->n; rb_u16(b, 0);
    rb_put(b, GUID_RESULT, 16);
    rb_u8(b, 0); rb_u16(b, 0); rb_u16(b, (unsigned)g->ncols); rb_u32(b, (unsigned)g->ncols);
    rb_u32(b, g->table ? 1 : 0); rb_u32(b, (unsigned)g->rowcount);
    rb_u16(b, 1); rb_put(b, DBPROPSET_ADC, 16); rb_u16(b, 7);
    rb_u32(b, 0x0b); rb_u16(b, 4); rb_u32(b, 1);           /* Auto Recalc */
    rb_u32(b, 0x13); rb_u16(b, 4); rb_u32(b, 1);           /* Update Resync */
    rb_u32(b, 0x0d); rb_u16(b, 0); rb_u32(b, 0x0e); rb_u16(b, 0); rb_u32(b, 0x0f); rb_u16(b, 0);
    rb_u32(b, 0x10); rb_u16(b, 0); rb_u32(b, 0x12); rb_u16(b, 0);
    rb_set16(b, at, (unsigned)(b->n - at - 2));
    /* the recordset context: the properties of the recordset */
    rb_u8(b, 0x10); at = b->n; rb_u16(b, 0);
    rb_u16(b, 2);
    rb_put(b, DBPROPSET_ROWSET, 16); rb_u16(b, 4);
    rb_u32(b, 0x7f); rb_u16(b, 2); rb_u16(b, 0xFFFF);      /* IRowsetChange */
    rb_u32(b, 0x86); rb_u16(b, 2); rb_u16(b, 0xFFFF);      /* IRowsetUpdate */
    rb_u32(b, 0x22); rb_u16(b, 4); rb_u32(b, 0);           /* COMMANDTIMEOUT */
    rb_u32(b, 0x49); rb_u16(b, 4); rb_u32(b, 0);           /* MAXROWS */
    rb_put(b, DBPROPSET_ADC, 16); rb_u16(b, 5);
    rb_u32(b, 0x04); rb_u16(b, 4); rb_u32(b, 15);          /* Batch Size */
    rb_u32(b, 0x05); rb_u16(b, 4); rb_u32(b, 2);           /* Update Criteria: adCriteriaUpdCols */
    rb_u32(b, 0x03); rb_u16(b, 4); rb_u32(b, 15);          /* Background Fetch Size */
    rb_u32(b, 0x07); rb_u16(b, 4); rb_u32(b, 50);          /* Initial Fetch Size */
    rb_u32(b, 0x08); rb_u16(b, 4); rb_u32(b, 3);           /* Background Thread Priority */
    rb_set16(b, at, (unsigned)(b->n - at - 2));
    /* the base table: its name quoted and as it is, the columns, the key */
    if (g->table) {
        rb_u8(b, 0x05); at = b->n; rb_u16(b, 0);
        rb_u16(b, 1);
        char q[1024];                           /* (SQL Server's: "catalog".."table", VB6 oracle d_save64s) */
        if (g->catalog) snprintf(q, sizeof q, "\"%s\"..\"%s\"", g->catalog, g->table);
        else snprintf(q, sizeof q, "\"%s\"", g->table);
        rb_lps(b, q); rb_lps(b, g->table);
        int nk = 0; for (int i = 0; i < g->ncols; i++) if (g->cols[i].iskey) nk++;
        rb_u16(b, 0); rb_u16(b, (unsigned)g->ncols); rb_u16(b, (unsigned)nk);
        for (int i = 0; i < g->ncols; i++) if (g->cols[i].iskey) rb_u16(b, (unsigned)(i + 1));
        rb_set16(b, at, (unsigned)(b->n - at - 2));
    }
    for (int i = 0; i < g->ncols; i++) {
        const tgcol *c = &g->cols[i];
        rb_u8(b, 0x06); at = b->n; rb_u16(b, 0);
        int base = g->table && c->bname;
        int cat = base && c->catalog;
        rb_u8(b, base ? (cat ? 0xF2 : 0xF0) : 0x80); rb_u8(b, 0x01); rb_u8(b, 0x00);   /* the name (base table, column, name), IsAutoIncrement */
        rb_u16(b, (unsigned)(i + 1));
        rb_lps(b, c->name);
        if (base) { rb_u16(b, 1); rb_u16(b, (unsigned)(c->bord ? c->bord : i + 1)); rb_lps(b, c->bname); }
        rb_u16(b, (unsigned)c->dbtype); rb_u32(b, (unsigned)c->size); rb_u32(b, (unsigned)c->prec); rb_u32(b, (unsigned)c->scale);
        rb_u32(b, (unsigned)c->flags);
        if (cat) rb_lps(b, c->catalog);         /* (its base catalog) */
        rb_u16(b, c->autoinc ? 0xFFFF : 0);
        rb_u16(b, 0xFFFF);                      /* IsVisible */
        rb_set16(b, at, (unsigned)(b->n - at - 2));
    }
    int nb = (tg_nnull(g) + 7) / 8;
    for (int pass = 0; pass < 2; pass++)       /* the deleted rows first (VB6 oracle d_save64) */
    for (int k = 0; k < g->nrows; k++) {
        const tgrow *w = &g->rows[k];
        if ((w->op == 3) != (pass == 0)) continue;
        if (w->op != 1) {                       /* the row as it was: the presence of its nullable values, the values */
            const vbvar *o = w->orig;
            rb_u8(b, 0x07);
            unsigned char m[32] = { 0 }; int bit = 0;
            for (int c = 0; c < g->ncols; c++) {
                if (!tg_nullable(&g->cols[c])) continue;
                if (o[c].vt != VT_NULL && o[c].vt != VT_EMPTY) m[bit / 8] |= (unsigned char)(0x80 >> (bit % 8));
                bit++;
            }
            for (; bit < nb * 8; bit++) m[bit / 8] |= (unsigned char)(0x80 >> (bit % 8));   /* (the bits past them: 1, VB6 oracle d_save64) */
            rb_put(b, m, (size_t)nb);
            for (int c = 0; c < g->ncols; c++)
                if (!tg_nullable(&g->cols[c]) || (o[c].vt != VT_NULL && o[c].vt != VT_EMPTY)) tg_put_value(b, &g->cols[c], o[c]);
        }
        if (w->op == 3) { rb_u8(b, 0x0c); continue; }
        if (w->op == 1 || w->op == 2) {         /* the new values: which columns, which become Null */
            rb_u8(b, w->op == 1 ? 0x0d : 0x0a);
            int ncb = (g->ncols + 7) / 8;
            unsigned char um[32] = { 0 }, fm[32] = { 0 };
            for (int c = 0; c < g->ncols; c++) {
                int upd = w->op == 1 ? (w->now[c].vt != VT_EMPTY) : (w->dirty && w->dirty[c]);
                if (!upd) continue;
                um[c / 8] |= (unsigned char)(0x80 >> (c % 8));
                if (w->now[c].vt == VT_NULL) fm[c / 8] |= (unsigned char)(0x80 >> (c % 8));
            }
            rb_put(b, um, (size_t)ncb); rb_put(b, fm, (size_t)ncb);
            for (int c = 0; c < g->ncols; c++)
                if ((um[c / 8] & (0x80 >> (c % 8))) && !(fm[c / 8] & (0x80 >> (c % 8)))) tg_put_value(b, &g->cols[c], w->now[c]);
        }
    }
    rb_u8(b, 0x0f);
}

/* a TableGram read; 0, or -1 when it is not one */
static int tg_read(rr *r, tgram *g)
{
    memset(g, 0, sizeof *g);
    int ccap = 0;
    tgrow *last = 0;
    while (!r->bad && r->o < r->n) {
        unsigned t = rr_u8(r);
        if (t == 0x01) { unsigned n = rr_u8(r); const unsigned char *h = rr_raw(r, n); if (!h || n < 3 || memcmp(h, "TG!", 3)) return -1; continue; }
        if (t == 0x02 || t == 0x03 || t == 0x10) {
            unsigned n = rr_u16(r); size_t end = r->o + n;
            if (t == 0x03 && n >= 33) {
                rr_raw(r, 16); rr_u8(r); rr_u16(r); rr_u16(r); rr_u32(r); rr_u32(r);
                g->rowcount = (int)rr_u32(r);
            }
            r->o = end; continue;
        }
        if (t == 0x05) {
            unsigned n = rr_u16(r); size_t end = r->o + n;
            rr_u16(r);
            char *q = rr_lps(r), *nm = rr_lps(r);
            char *dd = q ? strstr(q, "\"..\"") : 0;  /* ("catalog".."table") */
            if (dd && q[0] == '"' && !g->catalog) g->catalog = ps_ndup2(q + 1, (size_t)(dd - q - 1));
            free(q);
            free(g->table); g->table = nm;
            rr_u16(r); rr_u16(r);
            unsigned nk = rr_u16(r);
            for (unsigned i = 0; i < nk && r->o + 2 <= end; i++) {
                unsigned k = rr_u16(r);
                if (k >= 1 && (int)k <= g->ncols) g->cols[k - 1].iskey = 1;
                else if (k >= 1) {                  /* (the columns come after: kept for them) */
                    if ((int)k > ccap) { g->cols = realloc(g->cols, sizeof(tgcol) * k); memset(g->cols + ccap, 0, sizeof(tgcol) * (k - (unsigned)ccap)); ccap = (int)k; }
                    g->cols[k - 1].iskey = 1;
                }
            }
            r->o = end; continue;
        }
        if (t == 0x06) {
            unsigned n = rr_u16(r); size_t end = r->o + n;
            unsigned pm = rr_u8(r) << 16; pm |= rr_u8(r) << 8; pm |= rr_u8(r);
            unsigned ord = rr_u16(r);
            if (ord < 1 || ord > 4096) return -1;
            if ((int)ord > ccap) { g->cols = realloc(g->cols, sizeof(tgcol) * ord); memset(g->cols + ccap, 0, sizeof(tgcol) * (ord - (unsigned)ccap)); ccap = (int)ord; }
            if ((int)ord > g->ncols) g->ncols = (int)ord;
            tgcol *c = &g->cols[ord - 1];
            c->name = pm & 0x800000 ? rr_lps(r) : strdup("");
            if (pm & 0x400000) rr_u16(r);
            if (pm & 0x200000) c->bord = (int)rr_u16(r);
            if (pm & 0x100000) c->bname = rr_lps(r);
            c->dbtype = (int)rr_u16(r); c->size = (int)rr_u32(r); c->prec = (int)rr_u32(r); c->scale = (int)rr_u32(r);
            c->flags = (int)rr_u32(r);
            if (pm & 0x020000) { free(c->catalog); c->catalog = rr_lps(r); }
            if (pm & 0x010000) free(rr_lps(r));
            if (pm & 0x008000) rr_u32(r);
            if (pm & 0x004000) rr_u32(r);
            if (pm & 0x002000) rr_u32(r);
            if (pm & 0x001000) rr_raw(r, 16);
            if (pm & 0x000100) c->autoinc = rr_u16(r) != 0;
            r->o = end;
            c->adtype = ad_of_db(c->dbtype, c->flags);
            continue;
        }
        if (t == 0x07 || t == 0x0d || t == 0x0a || t == 0x0c) {
            if (t == 0x0c) { if (last) last->op = 3; continue; }
            int nb = (tg_nnull(g) + 7) / 8, ncb = (g->ncols + 7) / 8;
            if (t == 0x0a) {                    /* the new values of the row before */
                if (!last) return -1;
                const unsigned char *um = rr_raw(r, (size_t)ncb), *fm = rr_raw(r, (size_t)ncb);
                if (!um || !fm) return -1;
                last->op = 2;
                last->now = calloc((size_t)g->ncols, sizeof(vbvar));
                last->dirty = calloc((size_t)g->ncols, sizeof(int));
                for (int c = 0; c < g->ncols; c++) {
                    vb_vset(&last->now[c], last->orig[c]);
                    if (!(um[c / 8] & (0x80 >> (c % 8)))) continue;
                    last->dirty[c] = 1;
                    if (fm[c / 8] & (0x80 >> (c % 8))) vb_vset(&last->now[c], vb_v_null());
                    else vb_vset(&last->now[c], tg_get_value(r, &g->cols[c]));
                }
                continue;
            }
            g->rows = realloc(g->rows, sizeof(tgrow) * (size_t)(g->nrows + 1));
            tgrow *w = &g->rows[g->nrows++];
            memset(w, 0, sizeof *w);
            vbvar *vals = calloc((size_t)(g->ncols ? g->ncols : 1), sizeof(vbvar));
            if (t == 0x07) {
                const unsigned char *pm = rr_raw(r, (size_t)nb);
                if (nb && !pm) return -1;
                int bit = 0;
                for (int c = 0; c < g->ncols; c++) {
                    int present = 1;
                    if (tg_nullable(&g->cols[c])) { present = (pm[bit / 8] & (0x80 >> (bit % 8))) != 0; bit++; }
                    vb_vset(&vals[c], present ? tg_get_value(r, &g->cols[c]) : vb_v_null());
                }
                w->op = 0; w->orig = vals;
            } else {
                const unsigned char *um = rr_raw(r, (size_t)ncb), *fm = rr_raw(r, (size_t)ncb);
                if (!um || !fm) return -1;
                for (int c = 0; c < g->ncols; c++) {
                    if (!(um[c / 8] & (0x80 >> (c % 8)))) { vals[c] = vb_v_empty(); continue; }
                    if (fm[c / 8] & (0x80 >> (c % 8))) vb_vset(&vals[c], vb_v_null());
                    else vb_vset(&vals[c], tg_get_value(r, &g->cols[c]));
                }
                w->op = 1; w->now = vals;
            }
            last = w;
            continue;
        }
        if (t == 0x0f) return 0;
        return -1;
    }
    return r->bad ? -1 : 0;
}

/* ---------------------------------------------------------------- a recordset of ours as a TableGram, and back */
static int rds_hold(void *ctx, drs *d, int op);
void vb_err_pending_parts(vb_i32 *num, vbs *src, vbs *desc);   /* (core.c) */

/* the columns of a recordset (its base: the order of its rows) */
static void tg_cols_of(ars *r, tgram *g)
{
    drs *b = VW(r);                                        /* (the rows the batch speaks of: the view's) */
    g->ncols = b->ncols;
    g->cols = calloc((size_t)(g->ncols ? g->ncols : 1), sizeof(tgcol));
    otarget *t = r->ot, *own_t = 0;
    const char *one = 0;                                   /* (SELECT TOP n ... of one table: that table, d_save64) */
    if (!t && !r->memdb && !b->base && !b->xbase && b->db) {
        for (int i = 0; i < b->ncols; i++) {
            if (!b->cols[i].stable) { one = 0; break; }
            if (!one) one = b->cols[i].stable;
            else if (strcasecmp(one, b->cols[i].stable)) { one = 0; break; }
        }
    }
    if (!t && !r->memdb && (b->base || one)) {             /* a recordset of Jet: its base table, its key */
        ars tmp; memset(&tmp, 0, sizeof tmp);
        if (one) b->base = (char *)one;
        jet_target(&tmp, DB(b->db), b);
        if (one) b->base = 0;
        t = tmp.ot;
        if (one) own_t = t;                     /* (for the TableGram only: such a cursor's changes go nowhere else) */
        else r->ot = t;
    }
    if (t && t->table) g->table = strdup(t->table);
    if (t && t->table && t->catalog) g->catalog = strdup(t->catalog);
    for (int i = 0; i < g->ncols; i++) {
        tgcol *c = &g->cols[i];
        c->name = strdup(r->memdb && r->defs && i < r->ndefs ? r->defs[i].name : b->cols[i].name);
        c->adtype = ado_type(r, i);
        c->size = defined_size(r, i);
        int exact = (r->odbc || r->exact || r->fab) && r->defs && i < r->ndefs;   /* (fab: d_save64) */
        c->prec = exact ? r->defs[i].prec : precision_of(c->adtype);
        c->scale = exact ? r->defs[i].scale : 255;
        c->flags = field_attrs(r, i);
        c->dbtype = db_of_ad(c->adtype, &c->flags);
        if (!is_var_type(c->dbtype)) c->size = fixed_size_of(c->dbtype) ? fixed_size_of(c->dbtype) : c->size;
        if (c->flags & DBCF_ISLONG) c->size = c->dbtype == DBT_BYTES ? 1073741823 : 536870910;
        if (t && i < t->ncols && t->cols[i]) {
            c->bname = strdup(t->cols[i]);
            if (t->catalog) c->catalog = strdup(t->catalog);
            c->iskey = t->iskey[i];
            c->autoinc = t->autocol == i;
        }
        if (!r->memdb && b->cols[i].autoinc) c->autoinc = 1;
    }
    acn *jc = r->memdb ? cn_of(r) : 0;                     /* (a Jet client batch cursor in memory: its connection's) */
    ddb *sd = !r->memdb ? DB(b->db) : jc && jc->db && !jc->odbc && !jc->mspersist && jc->state == 1 ? DB(jc->db) : 0;
    if (g->table && sd) {                                  /* the ordinals of the columns in the base table */
        dtd *td = schema_load_table(sd, g->table);
        if (td) {
            for (int i = 0; i < g->ncols; i++) {
                if (!g->cols[i].bname) continue;
                for (int k = 0; k < td->fields->n; k++)
                    if (!strcasecmp(((dfld *)vb_oid(td->fields->items[k]))->name, g->cols[i].bname)) { g->cols[i].bord = k + 1; break; }
            }
            vb_orelease((vbobj)td);
        }
    }
    if (own_t) ot_free(own_t);
}
/* the rows: all (changes 0) or those changed (changes 1); with their changes kept by the batch */
static void tg_rows_of(ars *r, tgram *g, int changes)
{
    drs *b = VW(r);
    int n = b->d->n;
    g->rows = calloc((size_t)(n + r->nbat + 1), sizeof(tgrow));
    char *seen = calloc((size_t)(r->nbat + 1), 1);
    int nall = n;
    /* rows in memory: a deleted row the view no longer has (a view rebuilt since the Delete) after the others */
    int extra = r->memdb && r->filter.vt != VT_BSTR && (!r->chcrit || !*r->chcrit);
    if (extra) nall += r->nbat;
    for (int i = 0; i < nall; i++) {
        struct abatch *bt = 0;
        rrow xr;
        if (i < n) {
            int k = bat_find(r, b, i);
            if (k >= 0) { bt = &r->bat[k]; seen[k] = 1; }
        } else {
            int k = i - n;
            if (seen[k] || r->bat[k].op != 3 || !r->bat[k].old) continue;
            bt = &r->bat[k];
        }
        rrow *rw = i < n ? &b->d->r[i] : &xr;
        if (i >= n) { memset(&xr, 0, sizeof xr); xr.v = bt->old; xr.del = 1; }
        int op = bt ? bt->op : 0;
        if (rw->del && op != 3) continue;
        if (changes && !op) continue;
        if (op == 1 && rw->del) continue;                   /* added and deleted again: nothing */
        tgrow *w = &g->rows[g->nrows++];
        w->op = op;
        vbvar *cur = rw->v;
        if (op == 0 || op == 3 || op == 2) {
            w->orig = calloc((size_t)g->ncols, sizeof(vbvar));
            for (int c = 0; c < g->ncols; c++) vb_vset(&w->orig[c], (op == 2 || op == 3) && bt->old ? bt->old[c] : cur[c]);
        }
        if (op == 1 || op == 2) {
            w->now = calloc((size_t)g->ncols, sizeof(vbvar));
            for (int c = 0; c < g->ncols; c++) {
                vb_vset(&w->now[c], cur[c]);
                if (op == 1 && cur[c].vt == VT_EMPTY) vb_vset(&w->now[c], vb_v_null());
                if (op == 1 && bt->dirty && !bt->dirty[c] && cur[c].vt == VT_NULL) vb_vset(&w->now[c], vb_v_empty());   /* (not given: d_save64) */
            }
            if (op == 2) {
                w->dirty = calloc((size_t)g->ncols, sizeof(int));
                for (int c = 0; c < g->ncols; c++) w->dirty[c] = bt->dirty ? bt->dirty[c] : 1;
            }
        }
    }
    free(seen);
    int live = 0;
    for (int i = 0; i < g->nrows; i++) if (g->rows[i].op != 3) live++;
    g->rowcount = changes ? -1 : live;           /* (the deleted rows not counted: d_save64) */
}
static void rds_tablegram(ars *r, rb *out, int changes)
{
    tgram g; memset(&g, 0, sizeof g);
    flush_edit(r);
    if (vb_errpend) vb_err_clear_pending();
    tg_cols_of(r, &g);
    tg_rows_of(r, &g, changes);
    tg_write(out, &g);
    tg_free(&g);
}

/* a recordset of ours with the columns and rows of a TableGram: a client cursor of its own (in memory), a batch
 * of changes kept for the server (rds_hold); the rows as they were, the changes of the TableGram kept again */
static int rds_rs_from(ars *r, tgram *g, int cursorloc)
{
    adef *defs = calloc((size_t)(g->ncols ? g->ncols : 1), sizeof(adef));
    for (int i = 0; i < g->ncols; i++) {
        tgcol *c = &g->cols[i];
        defs[i].name = c->name ? c->name : (char *)"";
        defs[i].type = c->adtype ? c->adtype : ad_of_db(c->dbtype, c->flags);
        defs[i].size = c->size;
        defs[i].attrs = c->flags;
        defs[i].prec = c->prec; defs[i].scale = c->scale;
    }
    int e = make_memory(r, defs, g->ncols);
    free(defs);
    if (e) return -1;
    r->exact = 1;
    r->state = 1; r->cursortype = adOpenStatic; r->locktype = adLockBatchOptimistic; r->cursorloc = cursorloc;
    r->rds = 1;
    drs *m = (drs *)vb_oid(r->base);
    ddb *d = DB(r->db);
    /* the rows, as they are on the server (the new ones too: their values) */
    jbuf s = { 0 };
    jb_s(&s, "INSERT INTO lbrs VALUES (");
    for (int c = 0; c < g->ncols; c++) jb_f(&s, c ? ", ?%d" : "?%d", c + 1);
    jb_s(&s, ")");
    sqlite3_stmt *st = 0;
    if (g->ncols && sqlite3_prepare_v2(d->db, s.p, -1, &st, 0) == SQLITE_OK) {
        for (int i = 0; i < g->nrows; i++) {
            tgrow *w = &g->rows[i];
            vbvar *v = (w->op == 1 || w->op == 2) && w->now ? w->now : w->orig;   /* (a change: as it is now) */
            sqlite3_reset(st);
            for (int c = 0; c < g->ncols; c++) jet_bind(st, c + 1, v[c].vt == VT_EMPTY ? vb_v_null() : v[c], m->cols[c].type);
            sqlite3_step(st);
        }
        sqlite3_finalize(st);
    }
    jb_free(&s);
    int f2;
    rs_member(r->base, "requery", VBM_METHOD, 0, 0, &f2);
    if (vb_errpend) vb_err_clear_pending();
    /* where the changes go: the base table and the key of the TableGram */
    ot_free(r->ot); r->ot = 0;
    if (g->table) {
        otarget *t = calloc(1, sizeof *t);
        t->table = strdup(g->table); t->ncols = g->ncols; t->autocol = -1;
        for (int i = 0; i < g->ncols && !t->catalog; i++) if (g->cols[i].catalog) t->catalog = strdup(g->cols[i].catalog);
        if (!t->catalog && g->catalog) t->catalog = strdup(g->catalog);
        t->cols = calloc((size_t)(g->ncols ? g->ncols : 1), sizeof(char *));
        t->iskey = calloc((size_t)(g->ncols ? g->ncols : 1), sizeof(int));
        for (int i = 0; i < g->ncols; i++) {
            if (g->cols[i].bname) t->cols[i] = strdup(g->cols[i].bname);
            t->iskey[i] = g->cols[i].iskey;
            if (g->cols[i].autoinc && t->autocol < 0) t->autocol = i;
        }
        r->ot = t;
    }
    d->remote = rds_hold; d->remote_ctx = r;
    /* the changes the TableGram carries: kept in the batch (the rows of the base are in its order) */
    batch_clear(r);
    drs *b = m;
    for (int i = 0; i < g->nrows && i < b->d->n; i++) {
        tgrow *w = &g->rows[i];
        if (w->op == 1) {                       /* (the columns it has values of) */
            int *dirty = calloc((size_t)(g->ncols ? g->ncols : 1), sizeof(int));
            for (int c = 0; c < g->ncols; c++) dirty[c] = w->now[c].vt != VT_EMPTY;
            batch_note(r, b, i, 1, 0, dirty);
        }
        else if (w->op == 2) {
            vbvar *old = calloc((size_t)g->ncols, sizeof(vbvar));
            int *dirty = calloc((size_t)g->ncols, sizeof(int));
            for (int c = 0; c < g->ncols; c++) {
                vb_vset(&old[c], w->orig[c]);
                dirty[c] = w->dirty ? w->dirty[c] : 0;
                vb_vset(&b->d->r[i].v[c], w->now[c]);
            }
            batch_note(r, b, i, 2, old, dirty);
        } else if (w->op == 3) {
            vbvar *old = calloc((size_t)g->ncols, sizeof(vbvar));
            for (int c = 0; c < g->ncols; c++) vb_vset(&old[c], w->orig[c]);
            batch_note(r, b, i, 3, old, 0);
            b->d->r[i].del = 1;
            char q[96];                         /* (lbrs: the rows as they are now - a view of them leaves it out) */
            snprintf(q, sizeof q, "DELETE FROM lbrs WHERE rowid = %lld", (long long)b->d->r[i].rid);
            sqlite3_exec(d->db, q, 0, 0, 0);
        }
    }
    rebuild_view(r);
    go_first(VW(r));
    return 0;
}

/* a change of a recordset of RDS: kept for SubmitChanges (a delete: what the row was) */
static int rds_hold(void *ctx, drs *d, int op)
{
    ars *r = (ars *)ctx;
    if (op != 3 || d->cur < 0 || d->cur >= d->d->n) return 0;
    int i = bat_find(r, d, d->cur);
    if (i >= 0 && r->bat[i].op == 1) { bat_drop(r, i); return 0; }   /* a new row deleted: no longer a change */
    if (i >= 0 && r->bat[i].op == 2 && r->bat[i].old) {   /* changed, then deleted: as it was */
        free(r->bat[i].dirty); r->bat[i].dirty = 0;
        r->bat[i].op = 3;
        return 0;
    }
    vbvar *old = row_copy(d, d->cur);
    batch_note(r, d, d->cur, 3, old, 0);
    return 0;
}
/* the changes went to the server: the rows as they are now are the rows */
static void rds_accept(ars *r)
{
    batch_clear(r);
}

/* ---------------------------------------------------------------- Variants of the wire (application/x-varg) */
static void xv_bstr(rb *b, vbs s)
{
    rb_u32(b, (unsigned)s.len * 2);
    if (s.len) rb_wstr(b, s); else rb_u8(b, 0);           /* (an empty String: a byte 0; Null: 1) */
}
static void xv_bstrn(rb *b, const char *u)              /* a String that may be Null (0) */
{
    if (!u) { rb_u32(b, 0); rb_u8(b, 1); return; }
    xv_bstr(b, vb_sfromutf8(u));
}
static int is_our_rs(vbobj o);
static void xv_put(rb *b, vbvar v);
static int xv_vfeat = 0x0880;
static int xv_depth;                            /* in an array: an error carries its ErrorInfo (SCODE2 ...) too */                   /* the features of a Variant array: the client's; the server's 0x2880 */
static void xv_array(rb *b, vbarr *a, int vt)
{
    int base = vt & 0xFFF;
    rb_u16(b, (unsigned)(VT_ARRAY | base));
    rb_u8(b, 0);
    rb_u16(b, (unsigned)a->nd);
    rb_u16(b, base == VT_VARIANT ? xv_vfeat : base == VT_BSTR ? 0x0180 : 0x2080);
    rb_u32(b, base == VT_VARIANT ? 16 : base == VT_BSTR ? 4 : (unsigned)a->esz);
    for (int d = a->nd - 1; d >= 0; d--) { rb_u32(b, (unsigned)(a->ub[d] - a->lb[d] + 1)); rb_u32(b, (unsigned)a->lb[d]); }
    for (vb_i32 i = 0; i < a->n; i++) {
        void *e = vb_aelem_lin(a, i);
        if (base == VT_VARIANT) { xv_depth++; xv_put(b, *(vbvar *)e); xv_depth--; continue; }
        if (base == VT_BSTR) { xv_bstr(b, *(vbs *)e); continue; }
        rb_put(b, e, (size_t)a->esz);
    }
}
static void xv_put(rb *b, vbvar v)
{
    while (v.vt == (VT_VARIANT | 0x4000)) v = *(vbvar *)v.u.o;      /* (ByRef) */
    if (v.vt & VT_ARRAY) {
        vbarr *a = vb_v_arrptr(v);
        if (vb_errpend) { vb_err_clear_pending(); rb_u16(b, VT_EMPTY); return; }
        xv_array(b, a, v.vt);
        return;
    }
    switch (v.vt) {
    case VT_EMPTY: rb_u16(b, VT_EMPTY); return;
    case VT_NULL: rb_u16(b, VT_NULL); return;
    case VT_I2: rb_u16(b, VT_I2); rb_u16(b, (unsigned)v.u.i); return;
    case VT_I4: rb_u16(b, VT_I4); rb_u32(b, (unsigned)v.u.l); return;
    case VT_R4: { rb_u16(b, VT_R4); vb_u32 u; memcpy(&u, &v.u.f, 4); rb_u32(b, u); return; }
    case VT_R8: case VT_DATE: { rb_u16(b, v.vt); unsigned long long u; memcpy(&u, &v.u.d, 8); rb_u64(b, u); return; }
    case VT_CY: rb_u16(b, VT_CY); rb_u64(b, (unsigned long long)v.u.cy); return;
    case VT_BSTR: rb_u16(b, VT_BSTR); xv_bstr(b, v.u.s); return;
    case VT_BOOL: rb_u16(b, VT_BOOL); rb_u16(b, v.u.i ? 0xFFFF : 0); return;
    case VT_UI1: rb_u16(b, VT_UI1); rb_u8(b, v.u.b); return;
    case VT_ERROR:
        rb_u16(b, VT_ERROR); rb_u32(b, (unsigned)v.u.l);
        /* its ErrorInfo: in an array, and (IIS) an error of its own part that is not 0 - VB6's client reads it there */
        if (xv_depth || v.u.l) { rb_u32(b, 0); xv_bstrn(b, 0); xv_bstrn(b, 0); xv_bstrn(b, 0); }
        return;
    case VT_DECIMAL: { rb_u16(b, VT_DECIMAL); rb_u16(b, 0); rb_u8(b, v.pad & 0xFF); rb_u8(b, v.pad & 0x8000 ? 0x80 : 0);
                       rb_u32(b, v.u.dec.hi); rb_u32(b, v.u.dec.lo); rb_u32(b, v.u.dec.mid); return; }
    case VT_DISPATCH: {
        vbobj o = v.u.o ? vb_oid(v.u.o) : 0;
        rb_u16(b, VT_DISPATCH);
        if (!o || !is_our_rs(o)) { rb_u8(b, 1); return; }   /* Nothing (an object the wire cannot carry too) */
        rb_u8(b, 0); rb_put(b, CLSID_RECORDSET, 16); rb_put(b, GUID_TG, 16);
        rds_tablegram(ARS(o), b, ARS(o)->changes_only);
        return;
    }
    }
    if (v.vt == 20) { rb_u16(b, 20); rb_u64(b, (unsigned long long)v.u.ll); return; }
    rb_u16(b, VT_EMPTY);
}
/* a Variant of the wire; a recordset becomes one of ours (cursorloc of the client: adUseClient) */
static vbvar xv_get(rr *r, int *err);
static void xv_errinfo(rr *r, vb_i32 *scode2, char **src, char **desc)
{
    *scode2 = (vb_i32)rr_u32(r);
    for (int k = 0; k < 3; k++) {
        unsigned n = rr_u32(r);
        char *s = 0;
        if (n == 0) { unsigned ind = rr_u8(r); s = ind ? 0 : strdup(""); }
        else { const unsigned char *q = rr_raw(r, n); s = strdup(q ? vb_stoutf8(ws_from(q, n)) : ""); }
        if (k == 0) *src = s; else if (k == 1) *desc = s; else free(s);
    }
}
static vbvar xv_get(rr *r, int *err)
{
    unsigned vt = rr_u16(r);
    if (r->bad) { *err = 1; return vb_v_empty(); }
    if (vt & VT_ARRAY) {
        unsigned base = vt & 0xFFF;
        rr_u8(r);
        unsigned nd = rr_u16(r); rr_u16(r); unsigned esz = rr_u32(r);
        if (nd < 1 || nd > 8) { *err = 1; return vb_v_empty(); }
        vb_i32 lb[8], ub[8];
        for (int d = (int)nd - 1; d >= 0; d--) { unsigned cnt = rr_u32(r); lb[d] = (vb_i32)rr_u32(r); ub[d] = lb[d] + (vb_i32)cnt - 1; }
        vbarr *a = vb_atmp();
        int kind = base == VT_VARIANT ? VBA_VAR : base == VT_BSTR ? VBA_STR : VBA_PLAIN;
        int ez = base == VT_VARIANT ? (int)sizeof(vbvar) : base == VT_BSTR ? (int)sizeof(vbs) : (int)esz;
        switch (nd) {
        case 1: vb_adim(a, ez, kind, 0, 1, lb[0], ub[0]); break;
        case 2: vb_adim(a, ez, kind, 0, 2, lb[0], ub[0], lb[1], ub[1]); break;
        default: vb_adim(a, ez, kind, 0, 3, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2]); break;
        }
        for (vb_i32 i = 0; i < a->n && !*err; i++) {
            void *e = vb_aelem_lin(a, i);
            if (base == VT_VARIANT) { xv_depth++; vb_vset((vbvar *)e, xv_get(r, err)); xv_depth--; }
            else if (base == VT_BSTR) {
                unsigned n = rr_u32(r);
                if (n == 0) { rr_u8(r); vb_sset((vbs *)e, vb_sfromutf8("")); }
                else { const unsigned char *q = rr_raw(r, n); if (q) vb_sset((vbs *)e, ws_from(q, n)); }
            } else { const unsigned char *q = rr_raw(r, esz); if (q) memcpy(e, q, esz); }
        }
        return vb_v_arr(a, (vb_i32)base);
    }
    switch (vt) {
    case VT_EMPTY: return vb_v_empty();
    case VT_NULL: return vb_v_null();
    case VT_I2: return vb_v_i((vb_i16)rr_u16(r));
    case VT_I4: return vb_v_l((vb_i32)rr_u32(r));
    case VT_R4: { vb_u32 u = rr_u32(r); float f; memcpy(&f, &u, 4); return vb_v_f(f); }
    case VT_R8: { unsigned long long u = rr_u64(r); double d; memcpy(&d, &u, 8); return vb_v_d(d); }
    case VT_DATE: { unsigned long long u = rr_u64(r); double d; memcpy(&d, &u, 8); return vb_v_date(d); }
    case VT_CY: return vb_v_c((vb_cy)rr_u64(r));
    case VT_BOOL: return vb_v_bool(rr_u16(r) ? -1 : 0);
    case VT_UI1: return vb_v_byte((vb_u8)rr_u8(r));
    case 20: { vbvar x; x.vt = 20; x.pad = 0; x.u.ll = (vb_i64)rr_u64(r); return x; }
    case VT_BSTR: {
        unsigned n = rr_u32(r);
        if (n == 0) { unsigned ind = rr_u8(r); return ind ? vb_v_null() : vstr(""); }
        const unsigned char *q = rr_raw(r, n);
        if (!q) { *err = 1; return vb_v_empty(); }
        return vb_v_s(ws_from(q, n));
    }
    case VT_ERROR: {
        vbvar x; x.vt = VT_ERROR; x.pad = 0; x.u.l = (vb_i32)rr_u32(r);
        vb_i32 s2; char *src = 0, *desc = 0;
        if (xv_depth) { xv_errinfo(r, &s2, &src, &desc); free(src); free(desc); }
        return x;
    }
    case VT_DECIMAL: {
        vbvar x; x.vt = VT_DECIMAL; rr_u16(r); unsigned sc = rr_u8(r), sg = rr_u8(r);
        x.pad = (vb_u16)(sc | (sg & 0x80 ? 0x8000 : 0));
        x.u.dec.hi = rr_u32(r); x.u.dec.lo = rr_u32(r); x.u.dec.mid = rr_u32(r);
        return x;
    }
    case VT_DISPATCH: {
        unsigned ind = rr_u8(r);
        if (ind) return vb_v_obj(0);
        rr_raw(r, 32);                                   /* the CLSID of the Recordset, of the TableGram */
        tgram g;
        if (tg_read(r, &g)) { tg_free(&g); *err = 1; return vb_v_obj(0); }
        ars *n = (ars *)rs_new_for(0);
        int e = rds_rs_from(n, &g, adUseClient);
        tg_free(&g);
        if (e) { vb_orelease((vbobj)n); *err = 1; return vb_v_obj(0); }
        vbvar x = retobj((vbobj)n);
        vb_orelease((vbobj)n);
        return x;
    }
    }
    *err = 1;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the messages (MIME multipart of x-varg) */
static void boundary_new(char *out, size_t n)
{
    static const char ch[] = "abcdefghijklmnopqrstuvwxyz0123456789+(,-=?/:)'";
    static unsigned seed;
    if (!seed) seed = (unsigned)time(0) ^ (unsigned)getpid();
    size_t k = 0;
    for (; k < 24 && k + 1 < n; k++) { seed = seed * 1103515245u + 12345u; out[k] = ch[(seed >> 16) % (sizeof ch - 1)]; }
    out[k] = 0;
}
/* the body: its head (a request: ADCClientVersion first), the Variants; a recordset in its own part. split: the
 * Variant that begins a part of its own (the value of a business object's method, after its parameters), -1 */
static void msg_build(rb *out, int request, const char *bnd, int nargs, vbvar *vals, int nvals, int split)
{
    if (request) rb_str(out, "ADCClientVersion:01.06\r\n");
    char h[256];
    snprintf(h, sizeof h, "Content-Type: multipart/mixed; boundary=%s; num-args=%d\r\n\r\n", bnd, nargs);
    rb_str(out, h);
    int i = 0;
    while (i < nvals) {
        rb part = { 0 };
        /* an object, an array, an error: a part of its own (without Content-Length); the others together */
#define OWN_PART(v_) ((v_).vt == VT_DISPATCH || ((v_).vt & VT_ARRAY) || (v_).vt == VT_ERROR)
        int obj = OWN_PART(vals[i]);
        if (obj) xv_put(&part, vals[i++]);
        else do xv_put(&part, vals[i++]); while (i < nvals && !OWN_PART(vals[i]) && i != split);
        rb_str(out, "--"); rb_str(out, bnd); rb_str(out, "\r\nContent-Type: application/x-varg\r\n");
        if (!obj) { snprintf(h, sizeof h, "Content-Length: %d\r\n", (int)part.n); rb_str(out, h); }
        rb_str(out, "\r\n");
        rb_put(out, part.p, part.n);
        rb_str(out, "\r\n");
        rb_free(&part);
    }
    rb_str(out, "--"); rb_str(out, bnd); rb_str(out, "--\r\n");
}
static const unsigned char *mem_find(const unsigned char *h, size_t hn, const char *needle, size_t nn)
{
    if (nn == 0 || hn < nn) return 0;
    for (size_t i = 0; i + nn <= hn; i++) if (h[i] == (unsigned char)needle[0] && !memcmp(h + i, needle, nn)) return h + i;
    return 0;
}
/* the Variants of a body (in their order on the wire); its boundary. 0, -1: not a message. A body that is one
 * Variant (an error: Content-Type: application/x-varg alone): *single 1 */
typedef struct xvlist { vbvar *v; int n, cap; } xvlist;
static void xvl_add(xvlist *l, vbvar v)
{
    if (l->n == l->cap) { l->cap = l->cap ? l->cap * 2 : 8; l->v = realloc(l->v, sizeof(vbvar) * (size_t)l->cap); }
    l->v[l->n] = vb_v_empty();
    vb_vset(&l->v[l->n++], v);
}
static void xvl_free(xvlist *l) { for (int i = 0; i < l->n; i++) vb_vfree(&l->v[i]); free(l->v); memset(l, 0, sizeof *l); }
static int msg_parse(const unsigned char *p, size_t n, xvlist *out, char *bnd, size_t bndn, int *nargs, rb *rawerr)
{
    const unsigned char *he = mem_find(p, n, "\r\n\r\n", 4);
    if (!he) return -1;
    size_t hn = (size_t)(he - p);
    char *head = malloc(hn + 1); memcpy(head, p, hn); head[hn] = 0;
    const unsigned char *body = he + 4; size_t bn = n - (size_t)(body - p);
    char *b = strstr(head, "boundary=");
    *nargs = 0;
    char *na = strstr(head, "num-args=");
    if (na) *nargs = atoi(na + 9);
    if (!b) {                                   /* one Variant: an error */
        free(head);
        if (rawerr) rb_put(rawerr, body, bn);
        rr r = { body, bn, 0, 0 };
        int e = 0;
        xvl_add(out, xv_get(&r, &e));
        if (bnd && bndn) bnd[0] = 0;
        return e ? -1 : 1;
    }
    b += 9;
    size_t k = strcspn(b, ";\r\n");
    char bd[200]; snprintf(bd, sizeof bd, "--%.*s", (int)(k < 190 ? k : 190), b);
    if (bnd) snprintf(bnd, bndn, "%.*s", (int)(k < 190 ? k : 190), b);
    free(head);
    size_t bl = strlen(bd);
    const unsigned char *q = mem_find(body, bn, bd, bl);
    while (q) {
        q += bl;
        if ((size_t)(q - body) + 2 <= bn && q[0] == '-' && q[1] == '-') break;
        const unsigned char *ph = mem_find(q, bn - (size_t)(q - body), "\r\n\r\n", 4);
        if (!ph) return -1;
        const unsigned char *d = ph + 4;
        const unsigned char *nx = mem_find(d, bn - (size_t)(d - body), bd, bl);
        size_t dn = nx ? (size_t)(nx - d) : bn - (size_t)(d - body);
        /* Content-Length, when the part has it; else up to the boundary (less its CRLF) */
        size_t phn = (size_t)(ph - q);
        char *ph2 = malloc(phn + 1); memcpy(ph2, q, phn); ph2[phn] = 0;
        char *cl = strstr(ph2, "Content-Length:");
        if (dn >= 2 && d[dn - 2] == '\r' && d[dn - 1] == '\n') dn -= 2;
        (void)cl;
        free(ph2);
        rr r = { d, dn, 0, 0 };
        while (r.o < r.n && !r.bad) {
            int e = 0;
            vbvar v = xv_get(&r, &e);
            if (e) return -1;
            xvl_add(out, v);
            if (v.vt == VT_ERROR && r.n - r.o >= 19) {   /* (IIS: an error of its own part has its ErrorInfo too) */
                vb_i32 s2; char *src = 0, *desc = 0;
                xv_errinfo(&r, &s2, &src, &desc);
                free(src); free(desc);
            }
        }
        q = nx;
    }
    return 0;
}

/* ---------------------------------------------------------------- HTTP: the client */
typedef intptr_t rsock;
static int send_all(rsock s, const unsigned char *p, size_t n)
{
    while (n) {
        int k = rdsnet_send(s, p, (int)(n > 65536 ? 65536 : n));
        if (k <= 0) return -1;
        p += k; n -= (size_t)k;
    }
    return 0;
}
/* a whole HTTP message read: the head, the body (Content-Length, chunked, or up to the end) */
static int http_read(rsock s, rb *head, rb *body, int timeout_ms)
{
    rb in = { 0 };
    char buf[16384];
    size_t hend = 0; long clen = -1; int chunked = 0;
    for (;;) {
        int k = rdsnet_recv(s, buf, (int)sizeof buf, timeout_ms);
        if (k == -2) { rb_free(&in); return -2; }
        if (k < 0) { rb_free(&in); return -1; }
        if (k > 0) rb_put(&in, buf, (size_t)k);
        if (in.n && in.p[0] == 0x16) { rb_free(&in); return -1; }  /* (a TLS handshake on the port of http) */
        if (!hend) {
            const unsigned char *e = mem_find(in.p, in.n, "\r\n\r\n", 4);
            if (e) {
                hend = (size_t)(e - in.p) + 4;
                char *h = malloc(hend + 1); memcpy(h, in.p, hend); h[hend] = 0;
                for (char *p = h; *p; p++) *p = (char)tolower((unsigned char)*p);
                char *c = strstr(h, "\ncontent-length:");
                if (c) clen = atol(c + 16);
                if (strstr(h, "\ntransfer-encoding: chunked")) chunked = 1;
                free(h);
            }
        }
        if (hend && clen >= 0 && in.n >= hend + (size_t)clen) break;
        if (hend && chunked && mem_find(in.p + hend, in.n - hend, "\r\n0\r\n", 5)) break;
        if (k == 0) break;
        if (hend && clen < 0 && !chunked && !strncmp((char *)in.p, "POST", 4)) break;   /* (a request without a body) */
    }
    if (!hend) { rb_free(&in); return -1; }
    rb_put(head, in.p, hend);
    if (chunked) {
        size_t o = hend;
        while (o < in.n) {
            long sz = strtol((char *)in.p + o, 0, 16);
            const unsigned char *e = mem_find(in.p + o, in.n - o, "\r\n", 2);
            if (!e || sz <= 0) break;
            o = (size_t)(e - in.p) + 2;
            if (o + (size_t)sz > in.n) break;
            rb_put(body, in.p + o, (size_t)sz);
            o += (size_t)sz + 2;
        }
    } else rb_put(body, in.p + hend, clen >= 0 && in.n >= hend + (size_t)clen ? (size_t)clen : in.n - hend);
    rb_free(&in);
    return 0;
}
/* a POST to the server of RDS (http://host[:port], https://host[:port]; port 443 is https, as WinINet takes it): the
 * body of its answer in resp, *status its HTTP status. 0, or the error of WinINet (12029 cannot connect, 12038 a
 * certificate of another name ...). Nothing of the runtime: the thread of an asynchronous request runs it */
static int http_do(const char *url, const char *path, const unsigned char *req, size_t n, rb *resp, int timeout_ms,
                   int *status)
{
    char host[256] = "", port[16];
    const char *u = url;
    int https = 0;
    *status = 0;
    if (!strncasecmp(u, "http://", 7)) u += 7;
    else if (!strncasecmp(u, "https://", 8)) { u += 8; https = 1; }
    snprintf(port, sizeof port, "%s", https ? "443" : "80");
    size_t hn = strcspn(u, ":/");
    snprintf(host, sizeof host, "%.*s", (int)(hn < 255 ? hn : 255), u);
    if (u[hn] == ':') { size_t pn = strspn(u + hn + 1, "0123456789"); snprintf(port, sizeof port, "%.*s", (int)(pn < 15 ? pn : 15), u + hn + 1); }
    int tls = https || !strcmp(port, "443");
    if (timeout_ms <= 0) timeout_ms = 300000;
#ifdef _WIN32
    if (tls) {                                  /* (WinINet: its TLS, its errors, as msadco.dll) */
        unsigned char *o = 0; int on = 0;
        int e = rdsnet_wininet(1, host, atoi(port), path, "Cache-Control: no-cache\r\n", req, (int)n, timeout_ms, status, &o, &on);
        if (!e && o) rb_put(resp, o, (size_t)on);
        free(o);
        return e;
    }
#endif
    int werr = 12029;
    intptr_t s = tls ? rdsnet_connect_tls(host, port, &werr) : rdsnet_connect2(host, port, &werr);
    if (s == -1) return werr;
    rb h = { 0 };
    char line[1024];
    int defport = !strcmp(port, tls ? "443" : "80");
    snprintf(line, sizeof line, "POST %s HTTP/1.1\r\nUser-Agent: ACTIVEDATA\r\nHost: %s%s%s\r\nContent-Length: %d\r\n"
             "Connection: close\r\nCache-Control: no-cache\r\n\r\n", path, host, defport ? "" : ":", defport ? "" : port, (int)n);
    rb_str(&h, line);
    int e = send_all(s, h.p, h.n) || send_all(s, req, n);
    rb_free(&h);
    rb rh = { 0 };
    if (!e) e = http_read(s, &rh, resp, timeout_ms);
    rdsnet_close(s);
    if (e) { rb_free(&rh); return 12029; }
    *status = rh.n > 12 ? atoi((char *)rh.p + 9) : 0;
    rb_free(&rh);
    return 0;
}
/* the error of WinINet (http_do) raised as msadco.dll raises it */
static void raise_inet(int werr)
{
    char m[64];
    vb_i32 hr = (vb_i32)(0x80070000u | (unsigned)werr);
    if (werr == 12029 || werr == 12007) { raise(hr, SRC_RDS, "Internet Client Error: Cannot Connect to Server."); return; }
    snprintf(m, sizeof m, "Internet Client Error. (0x%08x)", (unsigned)hr);
    raise(hr, SRC_RDS, m);
}
/* an HTTP status that is not 200, without a body */
static int raise_status(int status, rb *resp)
{
    if (status == 200 || resp->n) return 0;
    char m[96]; snprintf(m, sizeof m, "Internet Server Error: HTTP %d.", status);
    raise(-2147012744, SRC_RDS, m);                 /* (0x80072F78 ERROR_INTERNET_INVALID_SERVER_RESPONSE) */
    return -1;
}
/* a POST to the server of RDS; the body of its answer. 0, or -1 with the error raised */
static int http_post(const char *url, const char *path, rb *req, rb *resp, int timeout_ms)
{
    int status = 0;
    int e = http_do(url, path, req->p, req->n, resp, timeout_ms, &status);
    if (e) { raise_inet(e); return -1; }
    return raise_status(status, resp);
}

/* ---------------------------------------------------------------- the errors on the wire */
static void raise_error_variant(rr *r)
{
    vb_i32 scode = (vb_i32)rr_u32(r), s2 = 0;
    char *src = 0, *desc = 0;
    if (r->o + 4 <= r->n) xv_errinfo(r, &s2, &src, &desc);
    vb_i32 hr = s2 ? s2 : scode;
    /* the errors of IDispatch::Invoke of a business object: the client raises VB's own (o.Title, a property: 450) */
    if (!s2 && (scode == (vb_i32)0x8002000E || scode == (vb_i32)0x80020003 || scode == (vb_i32)0x80020005 ||
                scode == (vb_i32)0x8002000F)) {
        vb_raise(scode == (vb_i32)0x8002000E ? 450 : scode == (vb_i32)0x80020003 ? 438 : scode == (vb_i32)0x80020005 ? 13 : 449);
        free(src); free(desc);
        return;
    }
    if ((hr & 0xFFFF0000) == (vb_i32)0x800A0000) hr &= 0xFFFF;     /* (a VB error number) */
    char m[64];
    snprintf(m, sizeof m, "Unexpected error. (0x%08x)", (unsigned)(s2 ? s2 : scode));
    raise(hr, src && *src ? src : SRC_RDS, desc && *desc ? desc : m);
    free(src); free(desc);
}
/* rdsErrorInformation (an Execute, a Synchronize): the first error of the array of error records */
static int raise_errinfo(vbvar info)
{
    if (!(info.vt & VT_ARRAY)) return 0;
    vbarr *a = vb_v_arrptr(info);
    if (!a || a->n < 2 || a->kind != VBA_VAR) return 0;
    vbvar *e0 = (vbvar *)vb_aelem_lin(a, 0), *e1 = (vbvar *)vb_aelem_lin(a, 1);
    vb_i32 hr = e0->vt == VT_ERROR ? e0->u.l : 0;
    if (!hr) return 0;
    int some = hr == (vb_i32)0x00040EDA;        /* DB_S_ERRORSOCCURRED (a Synchronize whose rows failed): VB6's client
                                                   raises DB_E_ERRORSOCCURRED with the text of the first record */
    const char *desc = "Unknown error has occurred.", *src = SRC_RDS;
    char *d2 = 0, *s2 = 0;
    if (e1->vt & VT_ARRAY) {
        vbarr *b = vb_v_arrptr(*e1);
        if (b && b->n && b->kind == VBA_VAR) {
            vbvar *rec = (vbvar *)vb_aelem_lin(b, 0);
            if (rec->vt & VT_ARRAY) {
                vbarr *c = vb_v_arrptr(*rec);
                if (c && c->n >= 11 && c->kind == VBA_VAR) {
                    vbvar *f = (vbvar *)c->data;
                    if (f[0].vt == VT_I4) hr = some ? (vb_i32)0x80040E21 : f[0].u.l;
                    if (f[6].vt == VT_BSTR) { d2 = strdup(vb_stoutf8(f[6].u.s)); desc = d2; }
                    if (f[10].vt == VT_BSTR) { s2 = strdup(vb_stoutf8(f[10].u.s)); src = s2; }
                }
            }
        }
    }
    raise(hr, src, desc);
    free(d2); free(s2);
    return 1;
}
/* an error raised (pending) as an rdsErrorInformation array */
static vbvar errinfo_of2(vb_i32 tophr, vb_i32 hr, const char *desc, const char *src, int jet);
static vbvar errinfo_of(vb_i32 hr, const char *desc, const char *src, int jet) { return errinfo_of2(hr, hr, desc, src, jet); }
/* top: the error of the call (DB_S_ERRORSOCCURRED of a Synchronize whose rows failed), hr: the record's */
static vbvar errinfo_of2(vb_i32 tophr, vb_i32 hr, const char *desc, const char *src, int jet)
{
    vbarr *rec = vb_atmp();
    vb_adim(rec, sizeof(vbvar), VBA_VAR, 0, 1, 0, 12);
    vbvar *f = (vbvar *)rec->data;
    char st[16]; snprintf(st, sizeof st, "%d", jet);
    vb_vset(&f[0], vb_v_l(hr)); vb_vset(&f[1], vb_v_l(jet ? native_of(jet) : 0));
    vb_vset(&f[2], vstr("{DEE35070-506B-11CF-B1AA-00AA00B8DE95}")); vb_vset(&f[3], vstr("{0C733A63-2A1C-11CE-ADE5-00AA0044773D}"));
    vb_vset(&f[4], vb_v_l(0)); vb_vset(&f[5], vb_v_l(1033)); vb_vset(&f[6], vstr(desc));
    vb_vset(&f[7], vstr("{0C733A63-2A1C-11CE-ADE5-00AA0044773D}")); vb_vset(&f[8], vb_v_l(jet ? 5000000 + jet : 0));
    vb_vset(&f[9], vb_v_null()); vb_vset(&f[10], vstr(src)); vb_vset(&f[11], vb_v_l(jet ? native_of(jet) : 0));
    vb_vset(&f[12], vstr(st));
    vbarr *recs = vb_atmp();
    vb_adim(recs, sizeof(vbvar), VBA_VAR, 0, 1, 0, 0);
    vb_vset((vbvar *)recs->data, vb_v_arr(rec, VT_VARIANT));
    vbarr *top = vb_atmp();
    vb_adim(top, sizeof(vbvar), VBA_VAR, 0, 1, 0, 1);
    vbvar e; e.vt = VT_ERROR; e.pad = 0; e.u.l = tophr;
    vb_vset((vbvar *)top->data, e);
    vb_vset((vbvar *)top->data + 1, vb_v_arr(recs, VT_VARIANT));
    return vb_v_arr(top, VT_VARIANT);
}

/* the request of a call of a method on a server: its path and body (the arguments in the order of the wire) */
static void rds_request(const char *progid, const char *method, int argc, vbvar *argv, rb *req, char *path, size_t pn)
{
    if (argc < 0) argc = 0;
    while (argc > 0 && vb_ismissing(argv[argc - 1])) argc--;
    vbvar *rev = calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    for (int i = 0; i < argc; i++) rev[i] = vb_ismissing(argv[argc - 1 - i]) ? vb_v_empty() : argv[argc - 1 - i];
    char bnd[64]; boundary_new(bnd, sizeof bnd);
    msg_build(req, 1, bnd, argc, rev, argc, -1);
    free(rev);
    snprintf(path, pn, "/msadc/msadcs.dll/%s.%s", progid, method);
}
/* the answer of a call: its value, the values the parameters give back (in the order of the arguments, when outs is
 * not 0). 0, or -1 with the error raised; quiet: the errors of a method or ProgID the server does not have
 * (0x800A1005, 0x800A1004) give Empty without an error, as VB6's proxy of a business object */
static int rds_answer(rb *resp, vbvar *ret, xvlist *outs, int quiet)
{
    *ret = vb_v_empty();
    xvlist l = { 0 };
    int nargs = 0;
    rb raw = { 0 };
    int k = msg_parse(resp->p, resp->n, &l, 0, 0, &nargs, &raw);
    if (k < 0) {
        rb_free(&raw); xvl_free(&l);
        raise(-2147467259, SRC_RDS, "Unknown error has occurred.");
        return -1;
    }
    if (k == 1) {                               /* an error instead of the answer */
        rr r = { raw.p, raw.n, 2, 0 };
        if (raw.n >= 6 && raw.p[0] == VT_ERROR) {
            vb_i32 sc = (vb_i32)(raw.p[2] | raw.p[3] << 8 | raw.p[4] << 16 | (unsigned)raw.p[5] << 24);
            if (quiet && (sc == (vb_i32)0x800A1005 || sc == (vb_i32)0x800A1004)) { rb_free(&raw); xvl_free(&l); return 0; }
            raise_error_variant(&r);
        } else raise(-2147467259, SRC_RDS, "Unknown error has occurred.");
        rb_free(&raw); xvl_free(&l);
        return -1;
    }
    rb_free(&raw);
    /* the arguments back (opposite order), then the value */
    if (l.n > nargs) vb_vset(ret, l.v[l.n - 1]);
    if (outs) for (int i = nargs - 1; i >= 0; i--) xvl_add(outs, i < l.n ? l.v[i] : vb_v_empty());
    xvl_free(&l);
    return 0;
}
/* a call of a method on a server: the arguments (in their order), its value. 0, or -1 with the error raised.
 * outs: the values the answer gives back (in the order of the arguments), when not 0 */
static int rds_call_q(const char *url, const char *progid, const char *method, int argc, vbvar *argv, vbvar *ret,
                      xvlist *outs, int timeout_ms, int quiet)
{
    *ret = vb_v_empty();
    rb req = { 0 }, resp = { 0 };
    char path[512];
    rds_request(progid, method, argc, argv, &req, path, sizeof path);
    int e = http_post(url, path, &req, &resp, timeout_ms);
    rb_free(&req);
    if (!e) e = rds_answer(&resp, ret, outs, quiet);
    rb_free(&resp);
    return e;
}
static int rds_call(const char *url, const char *progid, const char *method, int argc, vbvar *argv, vbvar *ret, xvlist *outs, int timeout_ms)
{
    return rds_call_q(url, progid, method, argc, argv, ret, outs, timeout_ms, 0);
}

/* ---------------------------------------------------------------- the data factory: its work, in the process */
static int is_our_rs(vbobj o) { return o && o->cls == &vb_cls_ado_recordset; }
static ars *rs_arg(vbvar v)
{
    while (v.vt == (VT_VARIANT | 0x4000)) v = *(vbvar *)v.u.o;
    if (!vb_isobject(v)) return 0;
    vbobj o = vb_v2obj(v);
    o = o ? vb_oid(o) : 0;
    return is_our_rs(o) ? ARS(o) : 0;
}
/* a query: its rows as a recordset of RDS (through the TableGram, as the server gives it) */
static vbobj df_query(const char *cs, const char *sql)
{
    acn *c = (acn *)vb_onew(&vb_cls_ado_connection);
    vb_oaddref((vbobj)c);
    free(c->cs); c->cs = strdup(cs);
    if (cn_open(c)) { vb_orelease((vbobj)c); return 0; }
    ars *r = (ars *)rs_new_for(c);
    r->cursorloc = adUseClient; r->cursortype = adOpenStatic; r->locktype = adLockBatchOptimistic;
    vbvar a[2] = { vstr(sql), vb_v_obj((vbobj)c) };
    rs_open_m(r, 2, a);
    if (vb_errpend) { vb_orelease((vbobj)r); cn_close(c); vb_orelease((vbobj)c); return 0; }
    rb tg = { 0 };
    rds_tablegram(r, &tg, 0);
    vb_orelease((vbobj)r);
    cn_close(c);
    vb_orelease((vbobj)c);
    rr rd = { tg.p, tg.n, 0, 0 };
    tgram g;
    ars *n = 0;
    if (!tg_read(&rd, &g)) {
        n = (ars *)rs_new_for(0);
        if (rds_rs_from(n, &g, adUseClient)) { vb_orelease((vbobj)n); n = 0; }
    }
    tg_free(&g);
    rb_free(&tg);
    if (!n && !vb_errpend) raise(-2147467259, SRC_RDS, "Unknown error has occurred.");
    return (vbobj)n;
}
/* the changes of a recordset to the database of cs: the batch through the cursor engine's writer */
/* the batch of changes of a recordset of RDS written through the connection c (the cursor engine's writer) */
static int rds_write_batch(acn *c, ars *r)
{
    vbobj keepcn = r->cn; int keeploc = r->cursorloc;
    r->cn = (vbobj)c;
    r->cursorloc = adUseClient;
    ddb *d = DB(r->db);
    void *keepctx = d->remote_ctx;
    drs *v = VW(r);
    int nb = r->nbat;
    vbvar **keepv = calloc((size_t)(nb ? nb : 1), sizeof(vbvar *));
    int *keeprow = calloc((size_t)(nb ? nb : 1), sizeof(int));
    for (int i = 0; i < nb && !r->memdb; i++)              /* a deleted row: found by what it was (rows in memory:
                                                            * update_batch_mem does it) */
        if (r->bat[i].op == 3 && r->bat[i].old && r->bat[i].row >= 0 && r->bat[i].row < v->d->n) {
            keeprow[i] = r->bat[i].row;
            keepv[i] = row_copy(v, keeprow[i]);
            for (int c2 = 0; c2 < v->ncols; c2++) vb_vset(&v->d->r[keeprow[i]].v[c2], r->bat[i].old[c2]);
        }
    d->remote = cursor_write; d->remote_ctx = r;
    int e = update_batch(r);
    d->remote = rds_hold; d->remote_ctx = keepctx;
    for (int i = 0; i < nb; i++)
        if (keepv[i]) {
            for (int c2 = 0; c2 < v->ncols; c2++) { vb_vset(&v->d->r[keeprow[i]].v[c2], keepv[i][c2]); vb_vfree(&keepv[i][c2]); }
            free(keepv[i]);
        }
    free(keepv); free(keeprow);
    r->cn = keepcn; r->cursorloc = keeploc;
    return e;
}
static int df_submit(const char *cs, ars *r)
{
    flush_edit(r);
    if (vb_errpend) return -1;
    if (!r->nbat) return 0;
    acn *c = (acn *)vb_onew(&vb_cls_ado_connection);
    vb_oaddref((vbobj)c);
    free(c->cs); c->cs = strdup(cs);
    if (cn_open(c)) { vb_orelease((vbobj)c); return -1; }
    int e = rds_write_batch(c, r);
    cn_close(c);
    vb_orelease((vbobj)c);
    return e;
}
/* UpdateBatch of a recordset of RDS that has an ActiveConnection (a business object's: rs.ActiveConnection = cn,
 * rs.UpdateBatch, VB6 oracle d_rds51): its changes to that database; without one they stay (SubmitChanges) */
static int rds_update_batch(ars *r)
{
    if (!r->cn || ((acn *)vb_oid(r->cn))->state != 1) return update_batch(r);
    flush_edit(r);
    if (vb_errpend) return -1;
    if (!r->nbat) return 0;
    int e = rds_write_batch((acn *)vb_oid(r->cn), r);
    if (!e) rds_accept(r);
    return e;
}
/* CreateRecordSet: the columns (Name, Type, Size, Nullable) as a recordset with no rows (cursorloc: of where) */
static vbobj df_create(vbvar cols, int cursorloc)
{
    while (cols.vt == (VT_VARIANT | 0x4000)) cols = *(vbvar *)cols.u.o;
    vbarr *a = (cols.vt & VT_ARRAY) ? vb_v_arrptr(cols) : 0;
    if (vb_errpend) vb_err_clear_pending();
    if (!a || a->kind != VBA_VAR || a->nd != 1 || a->n < 1) { vb_raise(5); return 0; }
    tgram g; memset(&g, 0, sizeof g);
    g.ncols = a->n;
    g.cols = calloc((size_t)g.ncols, sizeof(tgcol));
    for (int i = 0; i < g.ncols; i++) {
        vbvar *e = (vbvar *)vb_aelem_lin(a, i);
        vbarr *ci = (e->vt & VT_ARRAY) ? vb_v_arrptr(*e) : 0;
        if (vb_errpend) vb_err_clear_pending();
        if (!ci || ci->kind != VBA_VAR || ci->n < 4) { tg_free(&g); vb_raise(5); return 0; }
        vbvar *f = (vbvar *)ci->data;
        tgcol *c = &g.cols[i];
        c->name = strdup(vb_stoutf8(vb_v2s(f[0])));
        int t = vb_v2l(f[1]), sz = vb_v2l(f[2]), nul = vb_v2l(f[3]) != 0;
        if (vb_errpend) { vb_err_clear_pending(); tg_free(&g); vb_raise(5); return 0; }
        int fx = fixed_size_of(t);
        int known = fx || t == adVarChar || t == adChar || t == adVarWChar || t == adWChar || t == adBSTR || t == adVarBinary ||
                    t == adBinary || t == adLongVarChar || t == adLongVarWChar || t == adLongVarBinary;
        if (!known) { tg_free(&g); vb_raise(5); return 0; }
        c->adtype = t == adBSTR ? adVarWChar : t;
        c->flags = DBCF_WRITE | (nul ? DBCF_ISNULLABLE | DBCF_MAYBENULL : 0) | (fx ? DBCF_FIXED : 0);
        c->dbtype = db_of_ad(c->adtype, &c->flags);
        c->size = fx ? fx : sz > 0 ? sz : 255;
        if (c->flags & DBCF_ISLONG) c->size = c->dbtype == DBT_BYTES ? 1073741823 : 536870910;
        c->prec = precision_of(t); c->scale = 255;
    }
    ars *n = (ars *)rs_new_for(0);
    int e = rds_rs_from(n, &g, cursorloc);
    tg_free(&g);
    if (e) { vb_orelease((vbobj)n); return 0; }
    return (vbobj)n;
}

/* ---------------------------------------------------------------- RDSServer.DataFactory, and what
 * DataSpace.CreateObject gives (TypeName "Object"): a data factory here (url 0), or a proxy of a server */
typedef struct rdf { vbobjh h; char *url, *progid; int timeout; vbobj inner; } rdf;
static int rds_serve_cmd(const char *cmd);
static void rdf_clear(vbobj o) { rdf *f = (rdf *)o; free(f->url); free(f->progid); if (f->inner) vb_orelease(f->inner); }
/* the arguments a proxy cannot send (VB6's msadco.dll): a Decimal, an object that is not a recordset */
static int proxy_args_ok(int argc, vbvar *argv)
{
    for (int i = 0; i < argc; i++) {
        vbvar v = argv[i];
        while (v.vt == (VT_VARIANT | 0x4000)) v = *(vbvar *)v.u.o;
        if (v.vt == VT_DECIMAL) { raise((vb_i32)0x80070032, SRC_RDS, "Unexpected error. (0x80070032)"); return 0; }
        if (v.vt == VT_DISPATCH && v.u.o) {
            vbobj x = vb_oid(v.u.o);
            if (x && !is_our_rs(x)) { raise((vb_i32)0x80004002, SRC_RDS, "No such interface is supported."); return 0; }
        }
    }
    return 1;
}
static vbvar rdf_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    rdf *f = (rdf *)vb_oid(o);
    *found = 1;
    (void)kind;
    if (f->inner) return vb_late_o(f->inner, name, kind, argc, argv);   /* a business object of this computer */
    if (f->url) {                               /* a proxy: every method goes to the server */
        if (kind != VBM_METHOD && kind != VBM_GET) { *found = 0; return vb_v_empty(); }
        static const char *const M[] = { "query", "Query", "submitchanges", "SubmitChanges", "createrecordset", "CreateRecordSet",
                                         "convertostring", "ConvertToString", "execute", "Execute", "synchronize", "Synchronize", 0 };
        const char *mname = name;
        int factory = 0;
        for (int i = 0; M[i]; i += 2) if (!strcmp(name, M[i])) { mname = M[i + 1]; factory = 1; break; }
        factory = factory && (!strncasecmp(f->progid, "RDSServer.DataFactory", 21) || !strcasecmp(f->progid, "AdvancedDataFactory"));
        if (!proxy_args_ok(argc, argv)) return vb_v_empty();
        vbvar ret;
        xvlist outs = { 0 };
        if (rds_call_q(f->url, f->progid, mname, argc, argv, &ret, factory ? 0 : &outs, f->timeout, !factory)) {
            xvl_free(&outs);
            return vb_v_empty();
        }
        for (int i = 0; i < argc && i < outs.n; i++)       /* (ByRef: what the method left in its parameters) */
            if (outs.v[i].vt != VT_EMPTY && !vb_ismissing(argv[i])) vb_vset(&argv[i], outs.v[i]);
        xvl_free(&outs);
        if (!strcmp(name, "submitchanges")) {   /* the changes are on the server: they are the rows now */
            ars *r = argc >= 2 ? rs_arg(argv[1]) : 0;
            if (r) rds_accept(r);
        }
        if (ret.vt == VT_ERROR && ret.u.l == 0) return vb_v_empty();
        return vb_vtmp(ret);
    }
    if (!strcmp(name, "query")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *cs = strdup(vb_stoutf8(vb_v2s(argv[0])));
        char *sql = strdup(vb_stoutf8(vb_v2s(argv[1])));
        vbobj r = vb_errpend ? 0 : df_query(cs, sql);
        free(cs); free(sql);
        if (!r) return vb_v_empty();
        vbvar v = retobj(r);
        vb_orelease(r);
        return v;
    }
    if (!strcmp(name, "submitchanges")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        ars *r = rs_arg(argv[1]);
        if (!r) { vb_raise(13); return vb_v_empty(); }
        char *cs = strdup(vb_stoutf8(vb_v2s(argv[0])));
        if (!df_submit(cs, r)) rds_accept(r);
        free(cs);
        return vb_v_empty();
    }
    if (!strcmp(name, "createrecordset")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbobj r = df_create(argv[0], adUseServer);
        if (!r) return vb_v_empty();
        vbvar v = retobj(r);
        vb_orelease(r);
        return v;
    }
    if (!strcmp(name, "lbserve")) {             /* (the Sub Main of a server made by lbvc --rdsd: lbrdsd's command line) */
        int e = rds_serve_cmd(argc ? vb_stoutf8(vb_v2s(argv[0])) : "");
        return vb_v_l(e);
    }
    if (!strcmp(name, "converttostring")) {     /* the TableGram as text (base64, the MIME of RDS) */
        ars *r = argc ? rs_arg(argv[0]) : 0;
        if (!r) { vb_raise(13); return vb_v_empty(); }
        rb tg = { 0 };
        rds_tablegram(r, &tg, 0);
        static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        rb out = { 0 };
        rb_str(&out, "MIME-Version: 1.0\r\nContent-Type: application/x-rowset\r\nContent-Transfer-Encoding: base64\r\n\r\n");
        for (size_t i = 0, col = 0; i < tg.n; i += 3) {
            unsigned v = tg.p[i] << 16 | (i + 1 < tg.n ? tg.p[i + 1] << 8 : 0) | (i + 2 < tg.n ? tg.p[i + 2] : 0);
            char q[4] = { B64[v >> 18 & 63], B64[v >> 12 & 63], i + 1 < tg.n ? B64[v >> 6 & 63] : '=', i + 2 < tg.n ? B64[v & 63] : '=' };
            rb_put(&out, q, 4);
            if ((col += 4) >= 76) { rb_str(&out, "\r\n"); col = 0; }
        }
        rb_u8(&out, 0);
        vbvar v = vstr((char *)out.p);
        rb_free(&tg); rb_free(&out);
        return v;
    }
    *found = 0;
    return vb_v_empty();
}
static vbobj rdf_new(const char *url, const char *progid)
{
    rdf *f = (rdf *)vb_onew(&vb_cls_rds_object);
    f->url = url ? strdup(url) : 0;
    f->progid = strdup(progid ? progid : "RDSServer.DataFactory");
    return (vbobj)f;
}

/* ---------------------------------------------------------------- RDS.DataSpace */
typedef struct rdsp { vbobjh h; int timeout; } rdsp;
static void rdsp_init(vbobj o) { ((rdsp *)o)->timeout = 300000; }
static vbvar rdsp_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    rdsp *s = (rdsp *)vb_oid(o);
    *found = 1;
    if (!strcmp(name, "internettimeout")) {
        if (is_set(kind)) { s->timeout = vb_v2l(argv[argc - 1]); return vb_v_empty(); }
        return vb_v_l(s->timeout);
    }
    if (!strcmp(name, "createobject")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *pid = strdup(vb_stoutf8(vb_v2s(argv[0])));
        char *cn = strdup(vb_stoutf8(vb_v2s(argv[1])));
        if (vb_errpend) { free(pid); free(cn); return vb_v_empty(); }
        vbobj r = 0;
        if (*cn) {                              /* a server (http://...): a proxy, the server is not asked yet */
            r = rdf_new(cn, pid);
            ((rdf *)r)->timeout = s->timeout;
        } else if (!strcasecmp(pid, "RDSServer.DataFactory") || !strncasecmp(pid, "RDSServer.DataFactory.", 22) ||
                   !strcasecmp(pid, "AdvancedDataFactory")) r = rdf_new(0, pid);
        else {
            vb_i32 m = vb_mark();
            vbobj x = vb_createobject(vb_sfromutf8(pid), vb_v_missing());   /* a business object of this computer */
            if (vb_errpend) {
                vb_err_clear_pending();
                raise(RDS_E_METHODFAILED, SRC_RDS, "Method '~' of object '~' failed");
            } else if (x) {                     /* (VB6: TypeName "Object", the object behind it kept) */
                vb_oaddref(x);
                vb_release(m);
                rdf *w = (rdf *)vb_onew(&vb_cls_rds_object);
                w->progid = strdup(pid);
                w->inner = x;
                free(pid); free(cn);
                return vb_v_obj((vbobj)w);
            }
            vb_release(m);
        }
        free(pid); free(cn);
        if (!r) return vb_v_empty();
        return vb_v_obj(r);
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- RDS.DataControl */
/* the Connect of a DataControl as msadco.dll sends it (VB6 oracle d_rds51, the traffic): its entries trimmed, the keys
 * of OLE DB's initialization in their own spelling and after the others ("Data Source = R51;Extra=1" -> "Extra=1;Data
 * Source=R51"); *bad: no entry at all (a bare "R51": the client's own MSDASQL refuses it) */
static char *trim_dup(const char *p, size_t n);
static char *conn_norm(const char *cs, int *bad)
{
    static const char *const KNOWN[] = { "Provider", "Data Source", "User ID", "Password", "Initial Catalog", "Location",
                                         "Mode", "Persist Security Info", "Extended Properties", "Connect Timeout",
                                         "Prompt", "Locale Identifier", 0 };
    jbuf u = { 0 }, k = { 0 };
    *bad = *cs && !strchr(cs, '=');
    for (const char *p = cs; *p; ) {
        const char *e = strchr(p, ';');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        const char *eq = memchr(p, '=', n);
        if (eq) {
            char *key = trim_dup(p, (size_t)(eq - p)), *val = trim_dup(eq + 1, n - (size_t)(eq + 1 - p));
            int known = -1;
            for (int i = 0; KNOWN[i]; i++) if (!strcasecmp(key, KNOWN[i])) known = i;
            jbuf *t = known >= 0 ? &k : &u;
            if (t->p && *t->p) jb_s(t, ";");
            jb_s(t, known >= 0 ? KNOWN[known] : key); jb_s(t, "="); jb_s(t, val);
            free(key); free(val);
        }
        if (!e) break;
        p = e + 1;
    }
    if (u.p && *u.p && k.p && *k.p) jb_s(&u, ";");
    if (k.p) jb_s(&u, k.p);
    jb_free(&k);
    return u.p ? u.p : strdup("");
}
/* the SQL of an Execute, and the forms msadco.dll tries after a DB_E_ERRORSINCOMMAND (0x80040E14) of the first:
 * "{ call SQL }", "select * from SQL" (a table, a saved query: DataControl.SQL = "Customers") */
static char *sql_form(const char *sql, int at)
{
    jbuf b = { 0 };
    if (at == 1) { jb_s(&b, "{ call "); jb_s(&b, sql); jb_s(&b, " }"); }
    else if (at == 2) { jb_s(&b, "select * from "); jb_s(&b, sql); }
    else jb_s(&b, sql);
    return b.p ? b.p : strdup("");
}
/* the HRESULT of rdsErrorInformation (its first record's), 0 */
static vb_i32 errinfo_hr(vbvar info)
{
    if (!(info.vt & VT_ARRAY)) return 0;
    vbarr *a = vb_v_arrptr(info);
    if (vb_errpend) vb_err_clear_pending();
    if (!a || a->n < 2 || a->kind != VBA_VAR) return 0;
    vbvar *e0 = (vbvar *)vb_aelem_lin(a, 0), *e1 = (vbvar *)vb_aelem_lin(a, 1);
    if (e0->vt != VT_ERROR || !e0->u.l) return 0;
    if (e1->vt & VT_ARRAY) {
        vbarr *b = vb_v_arrptr(*e1);
        if (b && b->n && b->kind == VBA_VAR) {
            vbvar *rec = (vbvar *)vb_aelem_lin(b, 0);
            if (rec->vt & VT_ARRAY) {
                vbarr *c = vb_v_arrptr(*rec);
                if (c && c->n >= 11 && c->kind == VBA_VAR && ((vbvar *)c->data)[0].vt == VT_I4) return ((vbvar *)c->data)[0].u.l;
            }
        }
    }
    return e0->u.l;
}
struct rjob;
typedef struct rdc {
    vbobjh h;
    char *sql, *server, *connect, *handler, *url;
    char *sortcol, *filtcol, *filtcrit, *filtval;
    int sortasc, execopt, fetchopt, ready, timeout;
    vbobj rs;                                   /* its recordset (counted) */
    vbobj alias;                                /* what Recordset gives: another reference of rs (counted) */
    struct rjob *job;                           /* an asynchronous Refresh that goes on (the control counted by it) */
} rdc;

/* ---------------------------------------------------------------- an asynchronous Refresh (adcExecAsync): the request
 * goes in a thread of its own (http_do: nothing of the runtime there); DoEvents and the event loop of the forms take
 * its end (rds_poll): the recordset, ReadyState 4, onreadystatechange, onerror. Without a server the query is made
 * then. Cancel leaves the thread to end by itself (its answer is dropped) */
typedef struct rjob {
    struct rjob *next;
    rdc *dc;                                    /* 0: cancelled */
    char *url, *path;
    rb req, resp;
    int timeout, status, werr;
    int local;                                  /* no server: the query in the program, when the job is taken (2: a
                                                   Connect msadco.dll refuses) */
    int attempt;                                /* the form of the SQL (sql_form) */
    vbvar first;                                /* the error of the first form (rdsErrorInformation) */
    volatile int done;
} rjob;
static rjob *rjobs;
static void rjob_free(rjob *j) { free(j->url); free(j->path); rb_free(&j->req); rb_free(&j->resp); vb_vfree(&j->first); free(j); }
static void rjob_run(void *p)
{
    rjob *j = (rjob *)p;
    j->werr = http_do(j->url, j->path, j->req.p, j->req.n, &j->resp, j->timeout, &j->status);
    __atomic_store_n(&j->done, 1, __ATOMIC_RELEASE);
}
static int rdc_finish(rdc *d, rjob *j);
static int rds_poll(void)
{
    int waiting = 0;
    for (rjob **pp = &rjobs; *pp; ) {
        rjob *j = *pp;
        if (!__atomic_load_n(&j->done, __ATOMIC_ACQUIRE)) { waiting++; pp = &j->next; continue; }
        *pp = j->next;                          /* (taken first: its events may call DoEvents) */
        rdc *d = j->dc;
        if (d && rdc_finish(d, j)) continue;    /* (the request again, with the next form of its SQL) */
        if (d) vb_orelease((vbobj)d);
        rjob_free(j);
    }
    return waiting;
}
static void rjob_start(rjob *j)
{
    static int added;
    if (!added) { vb_idle_add(rds_poll); added = 1; }
    j->next = rjobs; rjobs = j;
    if (j->local || rdsnet_thread(rjob_run, j)) {     /* (no thread: the request when the job is taken) */
        if (!j->local) rjob_run(j);
        j->done = 1;
    }
    vb_idle_add(rds_poll);                      /* (wakes the event loop of the forms) */
}
static void rdc_init(vbobj o)
{
    rdc *d = (rdc *)o;
    d->sql = strdup(""); d->server = strdup(""); d->connect = strdup(""); d->handler = strdup(""); d->url = strdup("");
    d->sortcol = strdup(""); d->filtcol = strdup(""); d->filtcrit = strdup(""); d->filtval = strdup("");
    d->sortasc = -1; d->execopt = 2; d->fetchopt = 3; d->ready = 4; d->timeout = 300000;
}
static void rdc_clear(vbobj o)
{
    rdc *d = (rdc *)o;
    if (d->job) d->job->dc = 0;
    free(d->sql); free(d->server); free(d->connect); free(d->handler); free(d->url);
    free(d->sortcol); free(d->filtcol); free(d->filtcrit); free(d->filtval);
    if (d->rs) vb_orelease(d->rs);
    if (d->alias) vb_orelease(d->alias);
}
static void rdc_state(rdc *d, int st)
{
    d->ready = st;
    fire((vbobj)d, "onreadystatechange", 0, 0);
}
/* an error: onerror (SCode: the low word of the HRESULT), then raised as it was */
static void rdc_failed(rdc *d)
{
    if (!vb_errpend) return;
    if (!d->h.sinks) return;
    vb_i32 n; vbs es, ed;
    vb_err_pending_parts(&n, &es, &ed);
    char *msg = strdup(vb_stoutf8(ed));
    char *src = strdup(vb_stoutf8(es));
    vb_i32 hr = n >= 0 && n < 65536 ? (vb_i32)(0x800A0000 | (unsigned)n) : n;
    vb_err_clear_pending();
    vbvar a[4] = { vb_v_i((vb_i16)(hr & 0xFFFF)), vstr(msg), vstr(src), vb_v_bool(-1) };
    fire((vbobj)d, "onerror", 4, a);
    if (!vb_errpend) raise(n, src, msg);
    free(msg); free(src);
}
/* an error of an asynchronous Refresh: onerror only (nobody to raise it to) */
static void rdc_failed_async(rdc *d)
{
    if (!vb_errpend) return;
    if (d->h.sinks) {
        vb_i32 n; vbs es, ed;
        vb_err_pending_parts(&n, &es, &ed);
        char *msg = strdup(vb_stoutf8(ed));
        char *src = strdup(vb_stoutf8(es));
        vb_i32 hr = n >= 0 && n < 65536 ? (vb_i32)(0x800A0000 | (unsigned)n) : n;
        vb_err_clear_pending();
        vbvar a[4] = { vb_v_i((vb_i16)(hr & 0xFFFF)), vstr(msg), vstr(src), vb_v_bool(-1) };
        fire((vbobj)d, "onerror", 4, a);
        free(msg); free(src);
    }
    if (vb_errpend) vb_err_clear_pending();
}
/* an asynchronous Refresh goes on: 4113, onerror, raised */
static int rdc_busy(rdc *d)
{
    if (!d->job) return 0;
    raise(RDS_E_PENDING, SRC_RDS, MSG_RDS_PENDING);
    rdc_failed(d);
    return 1;
}
static void rdc_setrs(rdc *d, vbobj rs)
{
    if (rs) vb_oaddref(rs);
    if (d->rs) vb_orelease(d->rs);
    if (d->alias) vb_orelease(d->alias);
    d->rs = rs; d->alias = 0;
    if (rs) {
        ars *a = (ars *)vb_onew(&vb_cls_ado_recordset);
        vb_oaddref((vbobj)a);
        a->alias = rs; vb_oaddref(rs);
        d->alias = (vbobj)a;
    }
}
static void sset(char **p, vbvar v) { free(*p); *p = strdup(vb_stoutf8(vb_v2s(v))); }
static int rdc_need_rs(rdc *d)
{
    if (d->rs && ARS(d->rs)->state == 1) return 0;
    raise(RDS_E_NOTOPEN, SRC_RDS, MSG_RDS_NOTOPEN);
    return -1;
}
/* the arguments of AdvancedDataFactory.Execute of a Refresh */
static void rdc_execute_args(rdc *d, vbvar *a, int at)
{
    int bad;
    char *cn = conn_norm(d->connect, &bad), *sq = sql_form(d->sql, at);
    vbvar c = vstr(cn), q = vstr(sq);
    free(cn); free(sq);
    vbvar v[10] = { c, vstr(d->handler), q, vb_v_l(1),
                    vstr("Command Time Out=~30;Batch Size=~15;Update Criteria=~2;Background Fetch Size=~15;Initial Fetch Size=~50;"
                         "Background thread Priority=~3;Auto Recalc=~1;Update Resync=~1"),
                    vb_v_empty(), vb_v_l(4), vb_v_empty(), vb_v_l(1033), vb_v_empty() };
    memcpy(a, v, sizeof v);
}
/* the answer of an Execute (of the form at of its SQL): its recordset in *got (or the error raised); 1: the caller
 * tries the next form (first: the error of the first form, kept) */
static int exec_answer(rb *resp, int at, vbvar *first, vbobj *got);
/* a Connect msadco.dll does not send (no entry) */
static void raise_badconn(void)
{
    raise(-2147467259, "Microsoft OLE DB Provider for ODBC Drivers",
          "[Microsoft][ODBC Driver Manager] Data source name not found and no default driver specified");
}
/* what Execute gave: its recordset (counted), or 0 with the error raised */
static vbobj rdc_execute_result(vbvar ret, xvlist *outs)
{
    vbobj got = 0;
    if (outs->n >= 10 && raise_errinfo(outs->v[9])) ;
    else if (vb_isobject(ret) && vb_v2obj(ret)) { got = vb_v2obj(ret); vb_oaddref(got); }
    else raise(-2147467259, SRC_RDS, "Unknown error has occurred.");
    return got;
}
static vbvar rdc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static int exec_answer(rb *resp, int at, vbvar *first, vbobj *got)
{
    vbvar ret; xvlist outs = { 0 };
    int retry = 0;
    *got = 0;
    if (!rds_answer(resp, &ret, &outs, 0)) {
        vbvar info = outs.n >= 10 ? outs.v[9] : vb_v_empty();
        vb_i32 hr = errinfo_hr(info);
        if (hr == (vb_i32)0x80040E14 && at < 2) {
            if (at == 0) vb_vset(first, info);
            retry = 1;
        } else if (hr && at > 0 && first->vt != VT_EMPTY) raise_errinfo(*first);   /* (the first form's error) */
        else *got = rdc_execute_result(ret, &outs);
    }
    xvl_free(&outs);
    return retry;
}
/* the end of an asynchronous Refresh: its recordset (or its error), ReadyState 4, the events; 1: the request goes
 * again (the next form of its SQL: the job stays) */
static int rdc_finish(rdc *d, rjob *j)
{
    vb_i32 m = vb_mark();
    void *outer = vb_err_stash();               /* (an error of the code DoEvents interrupted: kept) */
    vbobj got = 0;
    if (j->local == 1) got = df_query(d->connect, d->sql);
    else if (j->local == 2) raise_badconn();
    else if (j->werr) raise_inet(j->werr);
    else if (!raise_status(j->status, &j->resp)) {
        if (exec_answer(&j->resp, j->attempt, &j->first, &got)) {
            vbvar a[10];
            rdc_execute_args(d, a, ++j->attempt);
            char path[512];
            rb_free(&j->req); rb_free(&j->resp);
            rds_request("AdvancedDataFactory", "Execute", 10, a, &j->req, path, sizeof path);
            j->status = j->werr = 0;
            j->done = 0;
            j->next = rjobs; rjobs = j;
            if (rdsnet_thread(rjob_run, j)) { rjob_run(j); j->done = 1; }
            vb_err_unstash(outer);
            vb_release(m);
            return 1;
        }
    }
    if (d->job == j) d->job = 0;
    void *pend = vb_err_stash();
    d->ready = 4;
    if (got) {
        rdc_setrs(d, got); vb_orelease(got);
        if (*d->sortcol || *d->filtcol) { int f; rdc_member((vbobj)d, "reset", VBM_METHOD, 0, 0, &f); if (vb_errpend) vb_err_clear_pending(); }
    }
    fire((vbobj)d, "onreadystatechange", 0, 0);
    if (vb_errpend) vb_err_clear_pending();
    vb_err_unstash(pend);
    rdc_failed_async(d);
    vb_err_unstash(outer);
    vb_release(m);
    return 0;
}
static vbvar rdc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    rdc *d = (rdc *)vb_oid(o);
    int set = is_set(kind);
    *found = 1;
#define STRPROP(n_, f_) if (!strcmp(name, n_)) { if (set) { sset(&d->f_, argv[argc - 1]); return vb_v_empty(); } return vstr(d->f_); }
#define STRPROPB(n_, f_) if (!strcmp(name, n_)) { if (set) { if (!rdc_busy(d)) sset(&d->f_, argv[argc - 1]); return vb_v_empty(); } return vstr(d->f_); }
    STRPROPB("sql", sql) STRPROPB("server", server) STRPROPB("connect", connect) STRPROPB("handler", handler) STRPROP("url", url)
    STRPROP("sortcolumn", sortcol) STRPROP("filtercolumn", filtcol) STRPROP("filtervalue", filtval)
    if (!strcmp(name, "dataspace")) return vstr("");
    if (!strcmp(name, "filtercriterion")) {
        if (set) {
            const char *c = vb_stoutf8(vb_v2s(argv[argc - 1]));
            static const char *const OK[] = { "<", "<=", ">", ">=", "=", "<>", "", 0 };
            int ok = 0;
            for (int i = 0; OK[i]; i++) if (!strcmp(c, OK[i])) ok = 1;
            if (!ok) { raise(RDS_E_INVALIDARGS, SRC_RDS, MSG_RDS_ARGS); return vb_v_empty(); }
            free(d->filtcrit); d->filtcrit = strdup(c);
            return vb_v_empty();
        }
        return vstr(d->filtcrit);
    }
    if (!strcmp(name, "sortdirection")) { if (set) { d->sortasc = vb_v2l(argv[argc - 1]) ? -1 : 0; return vb_v_empty(); } return vb_v_bool(d->sortasc); }
    if (!strcmp(name, "executeoptions")) {
        if (set) { if (rdc_busy(d)) return vb_v_empty(); int v = vb_v2l(argv[argc - 1]); if (v == 1 || v == 2) d->execopt = v; return vb_v_empty(); }
        return vb_v_i((vb_i16)d->execopt);
    }
    if (!strcmp(name, "fetchoptions")) {
        if (set) { if (rdc_busy(d)) return vb_v_empty(); int v = vb_v2l(argv[argc - 1]); if (v >= 1 && v <= 3) d->fetchopt = v; return vb_v_empty(); }
        return vb_v_i((vb_i16)d->fetchopt);
    }
    if (!strcmp(name, "readystate")) return vb_v_l(d->ready);
    if (!strcmp(name, "internettimeout")) { if (set) { d->timeout = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_l(d->timeout); }
    if (!strcmp(name, "recordset")) {
        if (argc && d->rs) return rs_member2(d->rs, "", kind, argc, argv, found);   /* dc.Recordset!Price = x, dc.Recordset(0) */
        return retobj(d->alias);
    }
    if (!strcmp(name, "sourcerecordset")) {
        if (!set) { vb_raise(451); return vb_v_empty(); }
        ars *r = rs_arg(argv[argc - 1]);
        if (!r) {                               /* Nothing: no recordset */
            if (vb_isobject(argv[argc - 1]) && !vb_v2obj(argv[argc - 1])) { rdc_setrs(d, 0); return vb_v_empty(); }
            raise(RDS_E_INVALIDARGS, SRC_RDS, MSG_RDS_ARGS); rdc_failed(d); return vb_v_empty();
        }
        if (r->alias) r = ARS(r->alias);
        rdc_state(d, 2);
        if (!r->rds && r->memdb) { r->rds = 1; DB(r->db)->remote = rds_hold; DB(r->db)->remote_ctx = r; }
        rdc_setrs(d, (vbobj)r);
        rdc_state(d, 4);
        return vb_v_empty();
    }
    if (!strcmp(name, "createrecordset")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbobj r = df_create(argv[0], adUseServer);
        if (!r) return vb_v_empty();
        vbvar v = retobj(r);
        vb_orelease(r);
        return v;
    }
    if (!strcmp(name, "refresh")) {
        if (rdc_busy(d)) return vb_v_empty();
        vbobj got = 0;
        if (!*d->sql || !*d->connect) { rdc_state(d, 2); rdc_state(d, 4); raise(RDS_E_INVALIDARGS, SRC_RDS, MSG_RDS_ARGS); rdc_failed(d); return vb_v_empty(); }
        rdc_setrs(d, 0);                        /* (the recordset of the last Refresh goes: Nothing until the new one) */
        rdc_state(d, 2);
        if (d->execopt == 2) {                  /* adcExecAsync: Refresh returns now (ReadyState 2) */
            rjob *j = calloc(1, sizeof *j);
            j->dc = d; vb_oaddref((vbobj)d);
            j->timeout = d->timeout;
            int bad = 0;
            if (*d->server) { char *cn = conn_norm(d->connect, &bad); free(cn); }
            if (bad) j->local = 2;
            else if (*d->server) {
                vbvar a[10];
                rdc_execute_args(d, a, 0);
                char path[512];
                rds_request("AdvancedDataFactory", "Execute", 10, a, &j->req, path, sizeof path);
                j->url = strdup(d->server); j->path = strdup(path);
            } else j->local = 1;
            d->job = j;
            rjob_start(j);
            return vb_v_empty();
        }
        if (*d->server) {                       /* AdvancedDataFactory.Execute on the server */
            int bad;
            char *cn = conn_norm(d->connect, &bad);
            free(cn);
            if (bad) raise_badconn();
            vbvar first = vb_v_empty();
            for (int at = 0; at < 3 && !bad; at++) {
                vbvar a[10];
                rdc_execute_args(d, a, at);
                rb req = { 0 }, resp = { 0 };
                char path[512];
                rds_request("AdvancedDataFactory", "Execute", 10, a, &req, path, sizeof path);
                int e = http_post(d->server, path, &req, &resp, d->timeout);
                rb_free(&req);
                int again = !e && exec_answer(&resp, at, &first, &got);
                rb_free(&resp);
                if (!again) break;
            }
            vb_vfree(&first);
        } else got = df_query(d->connect, d->sql);
        void *pend = vb_err_stash();            /* (the events of the state come before the error's) */
        rdc_state(d, 4);
        vb_err_unstash(pend);
        if (got) {
            rdc_setrs(d, got); vb_orelease(got);
            if (*d->sortcol || *d->filtcol) { int f; rdc_member(o, "reset", VBM_METHOD, 0, 0, &f); }
        } else rdc_failed(d);
        return vb_v_empty();
    }
    if (!strcmp(name, "submitchanges")) {
        if (rdc_busy(d)) return vb_v_empty();
        if (rdc_need_rs(d)) { rdc_failed(d); return vb_v_empty(); }
        ars *r = ARS(d->rs);
        flush_edit(r);
        if (vb_errpend) { rdc_failed(d); return vb_v_empty(); }
        if (!r->nbat) return vb_v_empty();
        if (*d->server) {                       /* AdvancedDataFactory.Synchronize: the rows changed */
            int bad;
            char *cn = conn_norm(d->connect, &bad);
            vbvar a[7] = { vstr(cn), vstr(d->handler), vb_v_l(1), vb_v_obj(d->rs), vb_v_empty(), vb_v_l(1033), vb_v_empty() };
            free(cn);
            /* (the recordset of the changes only: a TableGram of them) */
            vbvar ret; xvlist outs = { 0 };
            r->changes_only = 1;
            int e = rds_call(d->server, "AdvancedDataFactory", "Synchronize", 7, a, &ret, &outs, d->timeout);
            r->changes_only = 0;
            if (!e) {
                if (outs.n >= 7 && raise_errinfo(outs.v[6])) ;
                else if (ret.vt == VT_ERROR && ret.u.l) raise(ret.u.l, SRC_RDS, "Unknown error has occurred.");
                else rds_accept(r);
            }
            xvl_free(&outs);
        } else if (*d->connect) { if (!df_submit(d->connect, r)) rds_accept(r); }
        if (vb_errpend) rdc_failed(d);
        return vb_v_empty();
    }
    if (!strcmp(name, "cancelupdate")) {
        if (rdc_need_rs(d)) { rdc_failed(d); return vb_v_empty(); }
        int f;
        rs_member2(d->rs, "cancelbatch", VBM_METHOD, 0, 0, &f);
        if (vb_errpend) rdc_failed(d);
        return vb_v_empty();
    }
    if (!strcmp(name, "reset")) {               /* SortColumn, FilterColumn ... onto the recordset */
        if (!d->rs) return vb_v_empty();
        int refilter = argc ? vb_v2l(argv[0]) != 0 : 1;
        ars *r = ARS(d->rs);
        int f;
        if (*d->sortcol) {
            char s[512]; snprintf(s, sizeof s, "%s %s", d->sortcol, d->sortasc ? "ASC" : "DESC");
            vbvar v = vstr(s);
            rs_member2(d->rs, "sort", VBM_LET, 1, &v, &f);
        }
        if (*d->filtcol && *d->filtcrit) {
            char s[1024];
            const char *val = d->filtval;
            int num = *val && strspn(val, "0123456789.-+eE") == strlen(val);
            snprintf(s, sizeof s, num ? "%s %s %s" : "%s %s '%s'", d->filtcol, d->filtcrit, val);
            vbvar old = r->filter;
            char both[2200];
            if (refilter && old.vt == VT_BSTR && old.u.s.len) {
                snprintf(both, sizeof both, "(%s) AND (%s)", vb_stoutf8(old.u.s), s);
            } else snprintf(both, sizeof both, "%s", s);
            vbvar v = vstr(refilter ? both : s);
            rs_member2(d->rs, "filter", VBM_LET, 1, &v, &f);
        }
        if (vb_errpend) rdc_failed(d);
        return vb_v_empty();
    }
    if (!strcmp(name, "cancel")) {              /* an asynchronous Refresh given up: ReadyState 4, no recordset */
        if (!d->job) return vb_v_empty();
        d->job->dc = 0;
        d->job = 0;
        d->ready = 4;
        fire((vbobj)d, "onreadystatechange", 0, 0);
        vb_orelease((vbobj)d);                  /* (the job's reference) */
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the server (lbrdsd): one request, its answer */
/* the folders of the clients' connection strings on this computer (lbrdsd -m 'C:\data=/srv/data'): Data Source */
static char *rmap_from[16], *rmap_to[16];
static int nrmap;
void rds_map(const char *from, const char *to)
{
    if (nrmap < 16) { rmap_from[nrmap] = strdup(from); rmap_to[nrmap] = strdup(to); nrmap++; }
}
static char *cs_mapped(const char *cs)
{
    const char *k = 0;
    for (const char *p = cs; *p; p++) if (!strncasecmp(p, "data source=", 12)) { k = p + 12; break; }
    if (!k || !nrmap) return strdup(cs);
    size_t vn = strcspn(k, ";");
    for (int i = 0; i < nrmap; i++) {
        size_t fn = strlen(rmap_from[i]);
        if (fn > vn) continue;
        int same = 1;
        for (size_t j = 0; j < fn && same; j++) {
            char a = k[j] == '/' ? '\\' : (char)tolower((unsigned char)k[j]);
            char b = rmap_from[i][j] == '/' ? '\\' : (char)tolower((unsigned char)rmap_from[i][j]);
            same = a == b;
        }
        if (!same) continue;
        jbuf o = { 0 };
        size_t pn = (size_t)(k - cs);
        char *pre = malloc(pn + 1); memcpy(pre, cs, pn); pre[pn] = 0;
        jb_s(&o, pre); free(pre);
        jb_s(&o, rmap_to[i]);
        for (size_t j = fn; j < vn; j++) { char c[2] = { k[j] == '\\' ? '/' : k[j], 0 }; jb_s(&o, c); }
        jb_s(&o, k + vn);
        return o.p;
    }
    return strdup(cs);
}
/* an error instead of the answer (rdsMethodResponseError); helpnull: its HelpFile Null, as a business object's */
static char *rds_cs_mapped(const char *cs) { return nrmap ? cs_mapped(cs) : 0; }
static void srv_error_body2(rb *out, vb_i32 scode, vb_i32 hr, const char *src, const char *desc, int helpnull)
{
    rb v = { 0 };
    rb_u16(&v, VT_ERROR); rb_u32(&v, (unsigned)scode); rb_u32(&v, (unsigned)hr);
    xv_bstrn(&v, src); xv_bstrn(&v, desc);
    if (helpnull) { rb_u32(&v, 0); rb_u8(&v, 1); } else { rb_u32(&v, 0); rb_u8(&v, 0); rb_u8(&v, 1); }
    char h[96]; snprintf(h, sizeof h, "Content-Type: application/x-varg\r\nContent-Length: %d\r\n\r\n", 6);
    rb_str(out, h);
    rb_put(out, v.p, v.n);
    rb_free(&v);
}
static void srv_error_body(rb *out, vb_i32 hr, const char *src, const char *desc)
{
    srv_error_body2(out, (vb_i32)0x80020009, hr, src, desc, 0);
}
/* the error pending: its HRESULT, Source, Description (and the Jet number) */
static void srv_err_of(vb_i32 *hr, char **src, char **desc, int *jet)
{
    vb_i32 n; vbs es, ed;
    vb_err_pending_parts(&n, &es, &ed);
    *desc = strdup(vb_stoutf8(ed));
    *src = strdup(vb_stoutf8(es));
    vb_err_clear_pending();
    *jet = 0;
    if (n > 0 && n < 65536) { *jet = n >= 3000 && n < 4000 ? n : 0; n = (vb_i32)(0x800A0000 | (unsigned)n); }
    *hr = n;
}

/* ---------------------------------------------------------------- the settings of the server (lbrdsd) */
static int srv_hreq;                            /* -S: the handler is required (HandlerRequired 1; DefaultHandler
                                                   MSDFMAP.Handler: msdfmap.ini for the calls without a handler) */
static char *srv_inidir;                        /* -i: the folder of msdfmap.ini and the other customization files */
static char *srv_objs[64];                      /* -o: the business objects the server launches (IIS: ADCLaunch) */
static int srv_nobjs;
static const char *SRV_USER = "IUSR";           /* the user of a request (IIS: its anonymous user) */

/* ---------------------------------------------------------------- the customization file of MSDFMAP.Handler */
typedef struct ini_kv { char *sec, *key, *val; } ini_kv;
typedef struct ini { ini_kv *kv; int n; } ini;
static char *trim_dup(const char *p, size_t n)
{
    while (n && isspace((unsigned char)*p)) { p++; n--; }
    while (n && isspace((unsigned char)p[n - 1])) n--;
    char *r = malloc(n + 1); memcpy(r, p, n); r[n] = 0;
    return r;
}
static void ini_free(ini *f)
{
    for (int i = 0; i < f->n; i++) { free(f->kv[i].sec); free(f->kv[i].key); free(f->kv[i].val); }
    free(f->kv); memset(f, 0, sizeof *f);
}
/* a file of the folder, its name in any case */
static char *file_ci(const char *dir, const char *name)
{
    size_t n = strlen(dir) + strlen(name) + 2;
    char *p = malloc(n);
    snprintf(p, n, "%s/%s", dir, name);
    FILE *t = fopen(p, "rb");
    if (t) { fclose(t); return p; }
#ifndef _WIN32
    DIR *d = opendir(dir);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d))) if (!strcasecmp(e->d_name, name)) { snprintf(p, n, "%s/%s", dir, e->d_name); closedir(d); return p; }
        closedir(d);
    }
#endif
    free(p);
    return 0;
}
/* the sections ("connect r51": the type and the name, lower case, one space between) and their entries */
static int ini_load(const char *name, ini *f)
{
    memset(f, 0, sizeof *f);
    if (strchr(name, '/') || strchr(name, '\\')) return -1;
    char *path = file_ci(srv_inidir && *srv_inidir ? srv_inidir : ".", name);
    FILE *fp = path ? fopen(path, "rb") : 0;
    free(path);
    if (!fp) return -1;
    char line[2048], sec[512] = "";
    while (fgets(line, sizeof line, fp)) {
        char *p = line;
        while (isspace((unsigned char)*p)) p++;
        if (*p == ';' || !*p) continue;
        if (*p == '[') {
            char *e = strchr(p, ']');
            if (!e) continue;
            size_t k = 0;
            for (char *q = p + 1; q < e && k + 1 < sizeof sec; q++) {
                if (isspace((unsigned char)*q)) { if (k && sec[k - 1] != ' ') sec[k++] = ' '; }
                else sec[k++] = (char)tolower((unsigned char)*q);
            }
            while (k && sec[k - 1] == ' ') k--;
            sec[k] = 0;
            continue;
        }
        char *eq = strchr(p, '=');
        if (!eq || !*sec) continue;
        char *val = trim_dup(eq + 1, strlen(eq + 1));
        size_t vn = strlen(val);
        if (vn >= 2 && val[0] == '"' && val[vn - 1] == '"') { memmove(val, val + 1, vn - 2); val[vn - 2] = 0; }
        f->kv = realloc(f->kv, sizeof(ini_kv) * (size_t)(f->n + 1));
        ini_kv *kv = &f->kv[f->n++];
        kv->sec = strdup(sec); kv->key = trim_dup(p, (size_t)(eq - p)); kv->val = val;
    }
    fclose(fp);
    return 0;
}
static const char *ini_get(const ini *f, const char *type, const char *name, const char *key)
{
    char sec[600];
    snprintf(sec, sizeof sec, "%s %s", type, name);
    for (char *q = sec; *q; q++) *q = (char)tolower((unsigned char)*q);
    for (int i = 0; i < f->n; i++)
        if (!strcmp(f->kv[i].sec, sec) && !strcasecmp(f->kv[i].key, key)) return f->kv[i].val;
    return 0;
}
static int access_of(const char *v)
{
    if (!v) return 0;
    if (!strcasecmp(v, "ReadWrite") || !strcasecmp(v, "MaxAccess")) return 2;
    if (!strcasecmp(v, "ReadOnly")) return 1;
    return 0;
}
/* [logs] err=FILE: a line for each request the handler denies */
static void hnd_log(const ini *f, vb_i32 hr)
{
    const char *lp = ini_get(f, "logs", "", "err");
    if (!lp) {                                  /* ("[logs]": the section without a name) */
        for (int i = 0; i < f->n; i++) if (!strcmp(f->kv[i].sec, "logs") && !strcasecmp(f->kv[i].key, "err")) { lp = f->kv[i].val; break; }
    }
    if (!lp || !*lp) return;
    jbuf t = { 0 };
    jb_s(&t, "Data Source="); jb_s(&t, lp);
    char *m = cs_mapped(t.p);
    jb_free(&t);
    FILE *fp = fopen(m + 12, "ab");
    free(m);
    if (!fp) return;
    static const char *const DY[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static const char *const MO[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    time_t now = time(0);
    struct tm *tm = localtime(&now);
    fprintf(fp, "user=%s, hr=%08X, datetime=%s %s%3d %02d:%02d:%02d %d\r\n", SRV_USER, (unsigned)hr, DY[tm->tm_wday],
            MO[tm->tm_mon], tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec, tm->tm_year + 1900);
    fclose(fp);
}
/* the client's SQL as the [sql ...] sections change it: Name(arg, arg) -> the Sql of [sql Name], each ? an argument;
 * a SQL no section names -> the Sql of [sql default]; 0: no change */
static char *hnd_sql(const ini *f, const char *sql)
{
    while (isspace((unsigned char)*sql)) sql++;
    const char *op = strchr(sql, '(');
    char *nm = trim_dup(sql, op ? (size_t)(op - sql) : strlen(sql));
    int ident = *nm != 0;
    for (char *q = nm; *q; q++) if (!isalnum((unsigned char)*q) && *q != '_') ident = 0;
    const char *repl = ident ? ini_get(f, "sql", nm, "sql") : 0;
    char *args[32]; int na = 0;
    if (repl && *repl && op) {                  /* the arguments: between ( and the last ) */
        const char *cl = strrchr(op, ')');
        const char *e = cl ? cl : op + strlen(op);
        const char *a = op + 1;
        while (a <= e && na < 32) {
            const char *c = memchr(a, ',', (size_t)(e - a));
            const char *z = c ? c : e;
            args[na++] = trim_dup(a, (size_t)(z - a));
            if (!c) break;
            a = c + 1;
        }
    }
    free(nm);
    if (!repl || !*repl) {
        repl = ini_get(f, "sql", "default", "sql");
        na = 0;
        if (!repl || !*repl) return 0;
    }
    jbuf o = { 0 };
    int k = 0;
    for (const char *p = repl; *p; p++) {
        if (*p == '?') { if (k < na) jb_s(&o, args[k]); k++; continue; }
        char c[2] = { *p, 0 };
        jb_s(&o, c);
    }
    for (int i = 0; i < na; i++) free(args[i]);
    if (!o.p) return strdup("");
    return o.p;
}
/* the handler of a call (the Handler argument of AdvancedDataFactory, msdfmap.ini for the default handler of a server
 * in safe mode): the connection and the SQL the server uses (*ocs, *osql: malloc; sql 0: a call without SQL), or its
 * denial: 0, or 6 (the handler denies the access), 2 (not a safe handler), 8 (the default handler denies it).
 * write: a call that changes data (SubmitChanges, Synchronize) */
static int hnd_apply(const char *handler, const char *cs, const char *sql, int write, char **ocs, char **osql)
{
    *ocs = strdup(cs ? cs : "");
    *osql = sql ? strdup(sql) : 0;
    char *h = trim_dup(handler ? handler : "", strlen(handler ? handler : ""));
    int isdef = 0;
    if (!*h) {
        if (!srv_hreq) { free(h); return 0; }  /* (no handler: the client's connection and SQL) */
        free(h); h = strdup("MSDFMAP.Handler");
        isdef = 1;
    }
    char *comma = strchr(h, ',');
    char *name = trim_dup(h, comma ? (size_t)(comma - h) : strlen(h));
    char *file = comma ? trim_dup(comma + 1, strlen(comma + 1)) : strdup("msdfmap.ini");
    int known = !strcasecmp(name, "MSDFMAP.Handler");
    free(name); free(h);
    if (!known) { free(file); return 2; }
    ini f;
    int deny = isdef ? 8 : 6;
    if (ini_load(file, &f)) { free(file); return deny; }
    free(file);
    /* [connect ...]: by the client's Data Source */
    char *ds = 0;
    for (const char *p = cs; p && *p; ) {
        const char *e = strchr(p, ';');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        const char *eq = memchr(p, '=', n);
        if (eq) {
            char *k = trim_dup(p, (size_t)(eq - p));
            if (!strcasecmp(k, "data source")) { free(ds); ds = trim_dup(eq + 1, n - (size_t)(eq + 1 - p)); }
            free(k);
        }
        p = e ? e + 1 : 0;
    }
    int access = 2;
    if (ds) {
        const char *sec = ini_get(&f, "connect", ds, "access") ? ds : ini_get(&f, "connect", "default", "access") ? "default" : 0;
        if (sec) {
            access = access_of(ini_get(&f, "connect", sec, "access"));
            const char *u = ini_get(&f, "userlist", sec, SRV_USER);
            if (u) access = access_of(u);
            const char *c = ini_get(&f, "connect", sec, "connect");
            if (c && *c) { free(*ocs); *ocs = strdup(c); }
        }
        free(ds);
    }
    if (access == 0 || (write && access < 2)) { hnd_log(&f, HR_DENIED); ini_free(&f); return deny; }
    if (sql) {
        char *ns = hnd_sql(&f, sql);
        if (ns) { free(*osql); *osql = ns; }
    }
    ini_free(&f);
    return 0;
}
static const char *deny_text(int code) { return code == 2 ? MSG_NOTSAFE : code == 8 ? MSG_DENIED_DEFAULT : MSG_DENIED; }
/* a denial of the handler as rdsErrorInformation (an Execute, a Synchronize: a record of 11) */
static vbvar errinfo_denied(int code)
{
    vbarr *rec = vb_atmp();
    vb_adim(rec, sizeof(vbvar), VBA_VAR, 0, 1, 0, 10);
    vbvar *f = (vbvar *)rec->data;
    vb_vset(&f[0], vb_v_l(HR_DENIED)); vb_vset(&f[1], vb_v_l(code));
    vb_vset(&f[2], vstr("{9381D8F5-0288-11D0-9501-00AA00B911A5}")); vb_vset(&f[3], vstr("{070669EB-B52F-11D1-9270-00C04FBBBFB3}"));
    vb_vset(&f[4], vb_v_l(0)); vb_vset(&f[5], vb_v_l(1033)); vb_vset(&f[6], vstr(deny_text(code)));
    vb_vset(&f[7], vstr("{070669EB-B52F-11D1-9270-00C04FBBBFB3}")); vb_vset(&f[8], vb_v_l(0));
    vb_vset(&f[9], vb_v_null()); vb_vset(&f[10], vstr("RDSServer.DataFactory"));
    vbarr *recs = vb_atmp();
    vb_adim(recs, sizeof(vbvar), VBA_VAR, 0, 1, 0, 0);
    vb_vset((vbvar *)recs->data, vb_v_arr(rec, VT_VARIANT));
    vbarr *top = vb_atmp();
    vb_adim(top, sizeof(vbvar), VBA_VAR, 0, 1, 0, 1);
    vbvar e; e.vt = VT_ERROR; e.pad = 0; e.u.l = HR_DENIED;
    vb_vset((vbvar *)top->data, e);
    vb_vset((vbvar *)top->data + 1, vb_v_arr(recs, VT_VARIANT));
    return vb_v_arr(top, VT_VARIANT);
}

/* ---------------------------------------------------------------- business objects (DataSpace.CreateObject(ProgID,
 * server)): a class of an ActiveX DLL compiled into the server (lbvc --rdsd), made for each call as msadcs.dll does;
 * the answer: the parameters back (what a ByRef one was left with, else Empty), then the value (none when Empty) */
static int same_value(vbvar a, vbvar b)
{
    if (a.vt != b.vt) return 0;
    if (a.vt == VT_BSTR) return a.u.s.len == b.u.s.len && (!a.u.s.len || !memcmp(a.u.s.p, b.u.s.p, (size_t)a.u.s.len * sizeof(vb_wchar)));
    if (a.vt == VT_DISPATCH || a.vt == 13) return a.u.o == b.u.o;
    if (a.vt & VT_ARRAY) return vb_v_arrptr(a) == vb_v_arrptr(b);
    return a.u.ll == b.u.ll;
}
static int srv_allowed(const char *progid)
{
    for (int i = 0; i < srv_nobjs; i++) if (!strcasecmp(srv_objs[i], progid)) return 1;
    return 0;
}
static void srv_object(const char *progid, const char *method, xvlist *l, int nargs, const char *bnd, rb *out)
{
    char low[256];
    snprintf(low, sizeof low, "%s", method);
    for (char *q = low; *q; q++) *q = (char)tolower((unsigned char)*q);
    vbobj o = vb_createobject(vb_sfromutf8(progid), vb_v_missing());
    if (vb_errpend || !o) {                     /* a ProgID the server does not have */
        if (vb_errpend) vb_err_clear_pending();
        srv_error_body2(out, (vb_i32)0x800A1004, 0, 0, 0, 1);
        return;
    }
    vb_oaddref(o);
    if (!srv_allowed(progid)) {                 /* (not launched: IIS's ADCLaunch) */
        vb_orelease(o);
        srv_error_body2(out, HR_DENIED, 0, 0, 0, 1);
        return;
    }
    const vb_class *c = vb_oid(o)->cls;
    int meth = 0, prop = 0;
    for (vb_i32 i = 0; i < c->nmembers; i++)
        if (!strcmp(c->members[i].name, low)) { if (c->members[i].kind & VBM_METHOD) meth = 1; else prop = 1; }
    if (!meth && !c->fallback) {                /* a property (Invoke with DISPATCH_METHOD), a name it has not */
        vb_orelease(o);
        srv_error_body2(out, prop ? (vb_i32)0x8002000E : (vb_i32)0x800A1005, 0, 0, 0, 1);
        return;
    }
    int n = l->n;
    vbvar *a = calloc((size_t)(n ? n : 1), sizeof(vbvar)), *orig = calloc((size_t)(n ? n : 1), sizeof(vbvar));
    for (int i = 0; i < n; i++) { vb_vset(&a[i], l->v[n - 1 - i]); vb_vset(&orig[i], l->v[n - 1 - i]); }
    vbvar r = vb_late_o(o, low, VBM_METHOD, n, a);
    vbvar ret = vb_v_empty();
    vb_vset(&ret, r);
    if (vb_errpend) {
        vb_i32 hr; char *src, *desc; int jet;
        srv_err_of(&hr, &src, &desc, &jet);
        srv_error_body2(out, (vb_i32)0x80020009, hr, src, desc, 1);
        free(src); free(desc);
    } else {
        vbvar *vals = calloc((size_t)(n + 1), sizeof(vbvar));
        for (int i = 0; i < n; i++) vals[n - 1 - i] = same_value(a[i], orig[i]) ? vb_v_empty() : a[i];
        int hasret = ret.vt != VT_EMPTY;
        if (hasret) vals[n] = ret;
        xv_vfeat = 0x0880;
        msg_build(out, 0, bnd, nargs ? nargs : n, vals, n + hasret, n);
        free(vals);
    }
    for (int i = 0; i < n; i++) { vb_vfree(&a[i]); vb_vfree(&orig[i]); }
    vb_vfree(&ret);
    free(a); free(orig);
    vb_orelease(o);
}

/* one request of the RDS Transport Protocol: path (/msadc/msadcs.dll/ProgID.Method), its body; the answer's body */
static void rds_handle(const char *path, const unsigned char *body, size_t bn, rb *out)
{
    vb_i32 mk = vb_mark();
    const char *q = strstr(path, "msadcs.dll/");
    const char *pm = q ? q + 11 : path;
    const char *dot = strrchr(pm, '.');
    char progid[128] = "", method[64] = "";
    if (dot) { snprintf(progid, sizeof progid, "%.*s", (int)(dot - pm < 127 ? dot - pm : 127), pm); snprintf(method, sizeof method, "%s", dot + 1); }
    xvlist l = { 0 };
    char bnd[200] = "";
    int nargs = 0;
    if (!dot) {
        srv_error_body(out, (vb_i32)0x80070057, SRC_RDS, "One or more arguments are invalid.");
        vb_release(mk); return;
    }
    if (msg_parse(body, bn, &l, bnd, sizeof bnd, &nargs, 0) != 0) {
        srv_error_body(out, (vb_i32)0x80070057, SRC_RDS, "One or more arguments are invalid.");
        xvl_free(&l); vb_release(mk); return;
    }
    if (!*bnd) boundary_new(bnd, sizeof bnd);
    if (strcasecmp(progid, "RDSServer.DataFactory") && strcasecmp(progid, "AdvancedDataFactory")) {
        srv_object(progid, method, &l, nargs, bnd, out);
        xvl_free(&l);
        if (vb_errpend) vb_err_clear_pending();
        vb_release(mk); return;
    }
    /* the arguments in the order of the parameters */
    int n = l.n;
    vbvar *a = calloc((size_t)(n ? n : 1), sizeof(vbvar));
    for (int i = 0; i < n; i++) a[i] = l.v[n - 1 - i];
#define ARG_S(i_) ((i_) < n ? vb_stoutf8(vb_v2s(a[(i_)])) : (char *)"")
    vbvar ret = vb_v_empty();
    int hasret = 1;
    vbvar *echo = calloc((size_t)(n + 1), sizeof(vbvar));      /* what the parameters give back: Empty */
    for (int i = 0; i < n; i++) echo[i] = vb_v_empty();
    int adv = !strcasecmp(progid, "AdvancedDataFactory");
    char *hcs = 0, *hsql = 0;
    if (!strcasecmp(method, "Query") || !strcasecmp(method, "Execute") || !strcasecmp(method, "Execute21")) {
        int ex = strcasecmp(method, "Query") != 0;
        char *ccs = strdup(ARG_S(0)), *csql = strdup(ARG_S(ex ? 2 : 1));
        int deny = hnd_apply(ex && adv ? ARG_S(1) : "", ccs, csql, 0, &hcs, &hsql);
        free(ccs); free(csql);
        vbobj r = 0;
        if (deny) {
            if (!ex) {                          /* (Query: the method's error) */
                srv_error_body2(out, (vb_i32)0x80020009, HR_DENIED, "RDSServer.DataFactory", deny_text(deny), 1);
                free(hcs); free(hsql); free(a); free(echo); xvl_free(&l); vb_release(mk); return;
            }
            if (n >= 10) vb_vset(&echo[9], errinfo_denied(deny));
            ret = vb_v_obj(0);
        } else {
            char *cs = cs_mapped(hcs);
            r = df_query(cs, hsql);
            free(cs);
            if (r) { ret = vb_v_obj(r); vb_otmp(r); }
            else if (!ex) {                     /* rdsMethodResponseError */
                vb_i32 hr; char *src, *desc; int jet;
                srv_err_of(&hr, &src, &desc, &jet);
                srv_error_body(out, hr, src, desc);
                free(src); free(desc); free(hcs); free(hsql); free(a); free(echo); xvl_free(&l); vb_release(mk); return;
            } else {                            /* rdsErrorInformation in pInformation; the value Nothing */
                vb_i32 hr; char *src, *desc; int jet;
                srv_err_of(&hr, &src, &desc, &jet);
                if (n >= 10) vb_vset(&echo[9], errinfo_of(hr, desc, src, jet));
                free(src); free(desc);
                ret = vb_v_obj(0);
            }
        }
    } else if (!strcasecmp(method, "SubmitChanges") || !strcasecmp(method, "Synchronize") || !strcasecmp(method, "Synchronize21")) {
        int sy = strcasecmp(method, "SubmitChanges") != 0;
        ars *r = rs_arg(a[sy ? 3 : 1]);
        int deny = hnd_apply(sy && adv ? ARG_S(1) : "", ARG_S(0), 0, 1, &hcs, &hsql);
        if (deny) {
            if (!sy) {
                srv_error_body2(out, (vb_i32)0x80020009, HR_DENIED, "RDSServer.DataFactory", deny_text(deny), 1);
                free(hcs); free(hsql); free(a); free(echo); xvl_free(&l); vb_release(mk); return;
            }
            if (n >= 4) echo[3] = vb_v_obj(0);
            if (n >= 7) vb_vset(&echo[6], errinfo_denied(deny));
            vbvar e; e.vt = VT_ERROR; e.pad = 0; e.u.l = HR_DENIED;
            ret = e;
        } else {
            char *cs = cs_mapped(hcs);
            if (!r) vb_raise(13);
            else df_submit(cs, r);
            free(cs);
            if (sy) {
                if (n >= 5) {                   /* pStatusArray: one status per row, 0 */
                    vbarr *st = vb_atmp();
                    vb_adim(st, 4, VBA_PLAIN, 0, 1, 0, 0);
                    vb_vset(&echo[4], vb_v_arr(st, VT_I4));
                }
                if (n >= 4) echo[3] = vb_v_obj(0);
                vbvar ok; ok.vt = VT_ERROR; ok.pad = 0; ok.u.l = 0;
                if (vb_errpend) {                /* (IIS: DB_S_ERRORSOCCURRED, the row's status 19, the error's record) */
                    vb_i32 hr; char *src, *desc; int jet;
                    srv_err_of(&hr, &src, &desc, &jet);
                    if (n >= 7) vb_vset(&echo[6], errinfo_of2((vb_i32)0x00040EDA, hr, desc, src, jet));
                    if (n >= 5) {
                        vbarr *st = vb_atmp();
                        vb_adim(st, 4, VBA_PLAIN, 0, 1, 0, 0);
                        *(vb_i32 *)st->data = 19;
                        vb_vset(&echo[4], vb_v_arr(st, VT_I4));
                    }
                    ok.u.l = (vb_i32)0x00040EDA;
                    free(src); free(desc);
                }
                ret = ok;
            } else {
                hasret = 0;
                if (vb_errpend) {
                    vb_i32 hr; char *src, *desc; int jet;
                    srv_err_of(&hr, &src, &desc, &jet);
                    srv_error_body(out, hr, src, desc);
                    free(src); free(desc); free(hcs); free(hsql); free(a); free(echo); xvl_free(&l); vb_release(mk); return;
                }
            }
        }
    } else if (!strcasecmp(method, "CreateRecordSet")) {
        vbobj r = n ? df_create(a[0], adUseClient) : 0;
        if (!r) {
            vb_i32 hr; char *src, *desc; int jet;
            if (!vb_errpend) vb_raise(5);
            srv_err_of(&hr, &src, &desc, &jet);
            srv_error_body(out, hr, src, desc);
            free(src); free(desc); free(a); free(echo); xvl_free(&l); vb_release(mk); return;
        }
        ret = vb_v_obj(r); vb_otmp(r);
    } else {
        srv_error_body(out, (vb_i32)0x80040002, SRC_RDS, "Unknown name.");   /* (rdsMethodName unknown) */
        free(a); free(echo); xvl_free(&l); vb_release(mk); return;
    }
    free(hcs); free(hsql);
    /* the answer: the parameters back (opposite order), the value */
    vbvar *vals = calloc((size_t)(n + 1), sizeof(vbvar));
    for (int i = 0; i < n; i++) vals[i] = echo[n - 1 - i];
    if (hasret) vals[n] = ret;
    xv_vfeat = 0x2880;
    msg_build(out, 0, bnd, nargs ? nargs : n, vals, n + (hasret ? 1 : 0), -1);
    xv_vfeat = 0x0880;
    for (int i = 0; i < n; i++) vb_vfree(&echo[i]);
    free(vals); free(echo); free(a);
    xvl_free(&l);
    if (vb_errpend) vb_err_clear_pending();
    vb_release(mk);
}

/* the server: HTTP on port, HTTPS on sport (bound to addr, 0: all; a port 0: none), the requests one after the other;
 * log: a line per request. Runs until *stop or an error of the socket. 0, -1 (a port), -2 (TLS, the certificate) */
static int rds_serve2(const char *addr, int port, int sport, const char *cert, const char *key, volatile int *stop, FILE *log)
{
    intptr_t ls[2] = { -1, -1 };
    if (port) { ls[0] = rdsnet_listen_tls(addr, port, 0, 0); if (ls[0] == -1) return -1; }
    if (sport) {
        ls[1] = rdsnet_listen_tls(addr, sport, cert, key);
        if (ls[1] == -1 || ls[1] == -2) { int e = (int)ls[1]; rdsnet_unlisten(ls[0]); return e; }
    }
    if (log) {
        if (port) fprintf(log, "lbrdsd: listening on http://%s:%d\n", addr && *addr ? addr : "0.0.0.0", port);
        if (sport) fprintf(log, "lbrdsd: listening on https://%s:%d\n", addr && *addr ? addr : "0.0.0.0", sport);
        fflush(log);
    }
    while (!stop || !*stop) {
        int ready[2] = { 0, 0 };
        if (rdsnet_wait(ls, 2, ready, 500) <= 0) continue;
        for (int w = 0; w < 2; w++) {
            if (!ready[w]) continue;
            rsock s = rdsnet_accept(ls[w], 0);
            if (s == -1) continue;
            rb head = { 0 }, body = { 0 }, out = { 0 }, resp = { 0 };
            if (!http_read(s, &head, &body, 30000)) {
                char path[512] = "";
                sscanf((char *)head.p, "%*s %511s", path);
                if (strncasecmp((char *)head.p, "POST", 4)) {
                    rb_str(&resp, "HTTP/1.1 405 Method Not Allowed\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                } else {
                    rds_handle(path, body.p, body.n, &out);     /* (its body begins with its MIME head) */
                    char h[256];
                    snprintf(h, sizeof h, "HTTP/1.1 200 OK\r\nServer: LinBASIC-RDS/1.0\r\nContent-Length: %d\r\nConnection: close\r\n\r\n", (int)out.n);
                    rb_str(&resp, h);
                    rb_put(&resp, out.p, out.n);
                }
                if (log) { fprintf(log, "lbrdsd: POST %s%s -> %d bytes\n", w ? "(https) " : "", path, (int)out.n); fflush(log); }
                send_all(s, resp.p, resp.n);
            }
            rb_free(&head); rb_free(&body); rb_free(&out); rb_free(&resp);
            rdsnet_close(s);
        }
    }
    rdsnet_unlisten(ls[0]);
    rdsnet_unlisten(ls[1]);
    return 0;
}
int rds_serve(const char *addr, int port, volatile int *stop, FILE *log) { return rds_serve2(addr, port, 0, 0, 0, stop, log); }

/* lbrdsd: its command line (the tool runtime/db/lbrdsd; a server of business objects made by lbvc --rdsd) */
static volatile int rds_stop;
static const char *RDS_USAGE =
    "usage: lbrdsd [-a ADDRESS] [-p PORT] [-s HTTPSPORT -c CERT.pem [-k KEY.pem]] [-m CLIENTFOLDER=FOLDER]...\n"
    "              [-i INIFOLDER] [-S] [-o PROGID]... [-q]\n"
    "  -p  the port of http (80; with -s alone: none)    -s  the port of https (its certificate and key: -c, -k)\n"
    "  -m  a folder of the clients' connection strings (Data Source=C:\\data\\x.mdb) is this folder here\n"
    "  -i  the folder of msdfmap.ini and the other customization files of MSDFMAP.Handler (.)\n"
    "  -S  the safe mode: every call goes through a handler (msdfmap.ini when the client names none)\n"
    "  -o  a business object the server makes for its clients (a class of an ActiveX DLL compiled into it)\n"
    "  -q  no log on stderr\n";
int rds_main(int argc, char **argv)
{
    const char *addr = 0, *cert = 0, *key = 0;
    int port = -1, sport = 0, quiet = 0;
    for (int i = 1; i < argc; i++) {
        const char *o = argv[i];
        int more = i + 1 < argc;
        if (!strcmp(o, "-p") && more) port = atoi(argv[++i]);
        else if (!strcmp(o, "-s") && more) sport = atoi(argv[++i]);
        else if (!strcmp(o, "-c") && more) cert = argv[++i];
        else if (!strcmp(o, "-k") && more) key = argv[++i];
        else if (!strcmp(o, "-a") && more) addr = argv[++i];
        else if (!strcmp(o, "-i") && more) { free(srv_inidir); srv_inidir = strdup(argv[++i]); }
        else if (!strcmp(o, "-o") && more) { if (srv_nobjs < 64) srv_objs[srv_nobjs++] = strdup(argv[++i]); else ++i; }
        else if (!strcmp(o, "-S")) srv_hreq = 1;
        else if (!strcmp(o, "-q")) quiet = 1;
        else if (!strcmp(o, "-m") && more && strchr(argv[i + 1], '=')) {
            char *m = strdup(argv[++i]), *eq = strchr(m, '=');
            *eq = 0;
            rds_map(m, eq + 1);
            free(m);
        } else { fputs(RDS_USAGE, stderr); return 2; }
    }
    if (port < 0) port = sport ? 0 : 80;
    if (sport && !cert) { fputs("lbrdsd: -s needs the certificate (-c CERT.pem)\n", stderr); return 2; }
    rdsnet_signals(&rds_stop);
    int e = rds_serve2(addr, port, sport, cert, key, &rds_stop, quiet ? 0 : stderr);
    if (e == -2) { fprintf(stderr, "lbrdsd: TLS: no libssl, or the certificate / key cannot be used (%s)\n", cert ? cert : ""); return 1; }
    if (e) { perror("lbrdsd"); return 1; }
    return 0;
}
/* a server made by lbvc --rdsd (its Sub Main: DataFactory.LbServe "-o Lib.Class ..."): those words (in "" a word with
 * spaces), then the command line of the program */
static int rds_serve_cmd(const char *cmd)
{
    char *buf = strdup(cmd ? cmd : ""), *argv[256];
    int argc = 0;
    argv[argc++] = "lbrdsd";
    char *p = buf;
    while (*p && argc < 127) {
        while (isspace((unsigned char)*p)) p++;
        if (!*p) break;
        char *w = p, *d = p;
        int q = 0;
        while (*p && (q || !isspace((unsigned char)*p))) {
            if (*p == '"') { q = !q; p++; continue; }
            *d++ = *p++;
        }
        if (*p) p++;
        *d = 0;
        argv[argc++] = w;
    }
    char **pa;
    int pn = vb_main_args(&pa);
    for (int i = 1; i < pn && argc < 255; i++) argv[argc++] = pa[i];
    argv[argc] = 0;
    int e = rds_main(argc, argv);
    free(buf);
    return e;
}

const vb_class vb_cls_rds_datacontrol = { "DataControl", sizeof(rdc), rdc_init, 0, rdc_clear, 0, 0, 0, FB(rdc_member) };
const vb_class vb_cls_rds_dataspace = { "DataSpace", sizeof(rdsp), rdsp_init, 0, 0, 0, 0, 0, FB(rdsp_member) };
const vb_class vb_cls_rds_datafactory = { "DataFactory", sizeof(rdf), 0, 0, rdf_clear, 0, 0, 0, FB(rdf_member) };
const vb_class vb_cls_rds_object = { "Object", sizeof(rdf), 0, 0, rdf_clear, 0, 0, 0, FB(rdf_member) };

vbobj rds_createobject(const char *progid)
{
    if (!strncmp(progid, "rds.datacontrol", 15)) return vb_onew(&vb_cls_rds_datacontrol);
    if (!strncmp(progid, "rds.dataspace", 13)) return vb_onew(&vb_cls_rds_dataspace);
    if (!strncmp(progid, "rdsserver.datafactory", 21)) return vb_onew(&vb_cls_rds_datafactory);
    return 0;
}
