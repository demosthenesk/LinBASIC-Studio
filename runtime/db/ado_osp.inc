/* ado_osp.inc - Phase 66: the OLE DB Simple Provider (Provider=MSDAOSP;Data Source=Project.Class) in the ADO of the
 * runtime. The Data Source is a class of the program or of a component (DataSourceBehavior = vbDataSource): its
 * GetDataMember gives, for the Source of Recordset.Open, an object that Implements OLEDBSimpleProvider (Microsoft OLE
 * DB Simple Provider 1.5 Library); the recordset reads and writes through its members, in the order and with the
 * errors VB6 gives with Microsoft's MSDAOSP (VB6 oracles tests/db/d_osp2, f_osp - each call the provider gets is
 * written by the provider itself):
 *  - Open: getRowCount, getColumnCount, isAsync (getEstimatedRows when asynchronous), addOLEDBSimpleProviderListener
 *    with a listener of the runtime, getColumnCount, the columns (getRWStatus(-1, c) and getVariant(0, c,
 *    OSPFORMAT_FORMATTED) of each - "A" below - and getRWStatus(-1, c) of each - "B"); an asynchronous provider is
 *    then asked getRowCount and getEstimatedRows until it calls transferComplete;
 *  - a server cursor (adUseServer: a dynamic cursor, adLockOptimistic, whatever was asked) reads each value from the
 *    provider when the program reads it (getVariant), writes a value at once (setVariant: EditMode stays
 *    adEditNone), AddNew is insertRows(count + 1, 1), Delete deleteRows(row, 1), Find the provider's find, a Filter
 *    reads the values it needs; Sort and Resync are not supported; Close removes the listener;
 *  - a client cursor (adUseClient) reads every value at Open (getVariant row by row), removes its listener and keeps
 *    the rows: its changes stay in the recordset (the Cursor Engine has no base table to write them to), Find,
 *    Sort, a Filter of criteria and Resync fail as in VB6.
 * The listener is an object of the runtime with the vtable of OLEDBSimpleProviderListener (COM on Windows): a
 * provider's own changes (cellChanged, deletedRows, insertedRows ...) reach the recordset and its bound controls.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#define OSP_IID "{E0E270C0-C0BE-11D0-8FE4-00A0C90A6341}"
#define OSPL_IID "{E0E270C1-C0BE-11D0-8FE4-00A0C90A6341}"
static const char *MSG_OSPMULTI = "Multiple-step OLE DB operation generated errors. Check each OLE DB status value, if available. No work was done.";
#define SRC_PROV "Provider"
#define SRC_CE "Microsoft Cursor Engine"

typedef struct aosp {
    int refs;
    vbobj osp;                          /* the provider (counted) */
    vbobj listener;                     /* the runtime's listener (counted) while the provider has it */
    int ncols; char **names; int *rw;   /* the columns: names, getRWStatus(-1, c) */
    int nrows;                          /* the rows a cursor walks (MSDAOSP's own count) */
    int count;                          /* RecordCount */
    int async, done;                    /* isAsync; transferComplete came */
    int own;                            /* a call of the recordset is running: the provider's notes about it are not counted */
    int client;                         /* a client cursor: the rows below */
    vbvar **rows; int caprows;
    ars *owner;                         /* the recordset the notes go to (not counted) */
} aosp;

typedef struct aospv {                  /* a recordset over a provider (a Clone shares the provider) */
    aosp *s;
    int cur;                            /* 0 BOF, 1..nrows, nrows + 1 EOF */
    int del;                            /* the current row was deleted (a move goes from its place) */
    int touched;                        /* the Fields collection was made (MSDAOSP: the columns once more) */
    int clone;
    int fcol, fop; vbvar fval; int flike; int fon;   /* Filter: column, operator, value */
    int edit; vbvar *buf;               /* a client cursor: an edit (1) or a new row (2) not updated yet */
} aospv;

static void osp_free(aosp *s);
void vb_err_pending_parts(vb_i32 *num, vbs *src, vbs *desc);   /* (core.c) */
static void ospl_note(aosp *s, int ev, vb_i32 a, vb_i32 b);

/* ---------------------------------------------------------------- the listener */
typedef struct aospl { vbobjh h; aosp *s; } aospl;
extern const vb_class vb_cls_osp_listener;
static vbvar ospl_call(vbobj o, int ev, vb_i32 argc, vbvar *argv)
{
    aospl *l = (aospl *)vb_oid(o);
    vb_i32 a = argc > 0 ? vb_v2l(argv[0]) : 0, b = argc > 1 ? vb_v2l(argv[1]) : 0;
    if (vb_errpend) return vb_v_empty();
    if (l && l->s) ospl_note(l->s, ev, a, b);
    return vb_v_empty();
}
#define OSPL_F(n) static vbvar ospl_f##n(vbobj o, vb_i32 argc, vbvar *argv) { return ospl_call(o, n, argc, argv); }
OSPL_F(0) OSPL_F(1) OSPL_F(2) OSPL_F(3) OSPL_F(4) OSPL_F(5) OSPL_F(6) OSPL_F(7)
#define OSPL_V(n) static vb_i32 VB_STDCALL ospl_v##n(void *t, int a, int b) { void *x[] = { &a, &b, 0 }; return vb_comvt_call(t, n, x); }
OSPL_V(0) OSPL_V(1) OSPL_V(2) OSPL_V(3) OSPL_V(4) OSPL_V(5) OSPL_V(6)
static vb_i32 VB_STDCALL ospl_v7(void *t, int a) { void *x[] = { &a, 0 }; return vb_comvt_call(t, 7, x); }
static const vb_comslot OSPL_SLOTS[] = {
    { "abouttochangecell", VBM_METHOD, ospl_f0, 1610678272, "ll", 0, 0 },
    { "cellchanged", VBM_METHOD, ospl_f1, 1610678273, "ll", 0, 0 },
    { "abouttodeleterows", VBM_METHOD, ospl_f2, 1610678274, "ll", 0, 0 },
    { "deletedrows", VBM_METHOD, ospl_f3, 1610678275, "ll", 0, 0 },
    { "abouttoinsertrows", VBM_METHOD, ospl_f4, 1610678276, "ll", 0, 0 },
    { "insertedrows", VBM_METHOD, ospl_f5, 1610678277, "ll", 0, 0 },
    { "rowsavailable", VBM_METHOD, ospl_f6, 1610678278, "ll", 0, 0 },
    { "transfercomplete", VBM_METHOD, ospl_f7, 1610678279, "l", 0, 0 },
};
static void *const OSPL_VTBL[] = { (void *)vb_comvt_qi, (void *)vb_comvt_addref, (void *)vb_comvt_release,
    (void *)ospl_v0, (void *)ospl_v1, (void *)ospl_v2, (void *)ospl_v3, (void *)ospl_v4, (void *)ospl_v5, (void *)ospl_v6,
    (void *)ospl_v7 };
static const vb_comvt OSPL_VT = { OSPL_IID, 0, 8, OSPL_SLOTS, OSPL_VTBL };
static const vb_comvt *const OSPL_VTS[] = { &OSPL_VT, 0 };
static vbvar ospl_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind;
    *found = 1;
    for (int i = 0; i < 8; i++) if (!strcmp(name, OSPL_SLOTS[i].name)) return ospl_call(o, i, argc, argv);
    *found = 0;
    return vb_v_empty();
}
const vb_class vb_cls_osp_listener = { "OLEDBSimpleProviderListener", sizeof(aospl), 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                       ospl_member, 0, 0, 0, OSPL_VTS, 0 };

/* ---------------------------------------------------------------- calls of the provider */
static const char *const OSPL_IIDS[] = { OSPL_IID, 0 };
enum { O_ROWS, O_COLS, O_RW, O_GET, O_SET, O_LOCALE, O_DEL, O_INS, O_FIND, O_ADDL, O_REML, O_ASYNC, O_EST, O_STOP };
static const vb_comcall OSP_CALLS[] = {
    { OSP_IID, "getrowcount", 3, "", 'l', 0 },
    { OSP_IID, "getcolumncount", 4, "", 'l', 0 },
    { OSP_IID, "getrwstatus", 5, "ll", 'l', 0 },
    { OSP_IID, "getvariant", 6, "lll", 'v', 0 },
    { OSP_IID, "setvariant", 7, "lllv", 0, 0 },
    { OSP_IID, "getlocale", 8, "", 's', 0 },
    { OSP_IID, "deleterows", 9, "ll", 'l', 0 },
    { OSP_IID, "insertrows", 10, "ll", 'l', 0 },
    { OSP_IID, "find", 11, "llvll", 'l', 0 },
    { OSP_IID, "addoledbsimpleproviderlistener", 12, "o", 0, OSPL_IIDS },
    { OSP_IID, "removeoledbsimpleproviderlistener", 13, "o", 0, OSPL_IIDS },
    { OSP_IID, "isasync", 14, "", 'l', 0 },
    { OSP_IID, "getestimatedrows", 15, "", 'l', 0 },
    { OSP_IID, "stoptransfer", 16, "", 0, 0 },
};
/* a member of the provider: its value (a copy the caller frees), the provider's error pending */
static vbvar osp_do(aosp *s, int m, int argc, vbvar *argv)
{
    vbvar out = vb_v_empty();
    if (!s->osp) { vb_raise(91); return out; }
    vb_i32 mk = vb_mark();
    vbvar r = vb_com_call(s->osp, &OSP_CALLS[m], VBM_METHOD, argc, argv);
    if (!vb_errpend) vb_vset(&out, r);
    vb_release(mk);
    return out;
}
static vb_i32 osp_long(aosp *s, int m, int argc, vbvar *argv)
{
    vbvar v = osp_do(s, m, argc, argv);
    vb_i32 n = vb_errpend ? 0 : vb_v2l(v);
    vb_vfree(&v);
    return n;
}
/* the provider's error as MSDAOSP gives it: hr with the provider's Source and Description (E_FAIL ...), or (named
 * 0) its number with "Provider" and "Method '~' of object '~' failed" */
static void osp_fail(vb_i32 hr, int named)
{
    if (!vb_errpend) return;
    vb_i32 num; vbs src, desc;
    vb_err_pending_parts(&num, &src, &desc);
    vb_err_clear_pending();
    vb_i32 mk = vb_mark();
    if (named) vb_raise_full(hr, vb_scopy(src), vb_scopy(desc));
    else vb_raise_full(num, vb_sfromutf8(SRC_PROV), vb_sfromutf8("Method '~' of object '~' failed"));
    vb_sfree(&src); vb_sfree(&desc);
    vb_release(mk);
}
static void osp_listen(aosp *s, int on)
{
    if (!s->listener) return;
    vbvar a = vb_v_obj(s->listener);
    vbvar v = osp_do(s, on ? O_ADDL : O_REML, 1, &a);
    vb_vfree(&v);
}
static void osp_unlisten(aosp *s)
{
    if (!s->listener) return;
    void *e = vb_err_stash();                  /* (the error of an Open that failed stays) */
    osp_listen(s, 0);
    if (vb_errpend) vb_err_clear_pending();
    vb_err_unstash(e);
    ((aospl *)vb_oid(s->listener))->s = 0;
    vb_orelease(s->listener);
    s->listener = 0;
}
static vbvar osp_value(aosp *s, int row, int col, int fmt)
{
    vbvar a[3] = { vb_v_l(row), vb_v_l(col), vb_v_l(fmt) };
    return osp_do(s, O_GET, 3, a);
}
static vb_i32 osp_rw(aosp *s, int col)
{
    vbvar a[2] = { vb_v_l(-1), vb_v_l(col) };
    return osp_long(s, O_RW, 2, a);
}
/* the columns as MSDAOSP asks them: A (store: their names and kinds), B */
static int osp_cols_a(aosp *s, int store)
{
    for (int c = 1; c <= s->ncols; c++) {
        vb_i32 rw = osp_rw(s, c);
        if (vb_errpend) return -1;
        vbvar nm = osp_value(s, 0, c, 1);
        if (vb_errpend) return -1;
        if (store) {
            s->rw[c - 1] = rw;
            free(s->names[c - 1]);
            s->names[c - 1] = strdup(nm.vt == VT_EMPTY || nm.vt == VT_NULL ? "" : vb_stoutf8(vb_v2s(nm)));
            if (vb_errpend) vb_err_clear_pending();
        }
        vb_vfree(&nm);
    }
    return 0;
}
static int osp_cols_b(aosp *s)
{
    for (int c = 1; c <= s->ncols; c++) { osp_rw(s, c); if (vb_errpend) return -1; }
    return 0;
}
static void osp_cols_quiet(aosp *s)            /* (the columns again: their errors do not matter) */
{
    if (s->client) return;
    osp_cols_a(s, 0);
    if (vb_errpend) vb_err_clear_pending();
}

static void osp_rows_free(aosp *s)
{
    for (int i = 0; i < s->caprows; i++) if (s->rows[i]) { for (int c = 0; c < s->ncols; c++) vb_vfree(&s->rows[i][c]); free(s->rows[i]); }
    free(s->rows); s->rows = 0; s->caprows = 0;
}
static void osp_free(aosp *s)
{
    if (!s || --s->refs > 0) return;
    if (s->listener) { ((aospl *)vb_oid(s->listener))->s = 0; vb_orelease(s->listener); }
    if (s->osp) vb_orelease(s->osp);
    for (int i = 0; i < s->ncols; i++) free(s->names[i]);
    free(s->names); free(s->rw);
    osp_rows_free(s);
    free(s);
}

/* the provider of a data member: the DataSource's GetDataMember (MSDAOSP asks four times when it gives no object),
 * an object that Implements OLEDBSimpleProvider; 0 with the error raised */
static vbobj osp_member_object(vbobj dso, const char *member)
{
    extern vbobj vb_com_datamember(vbobj dso, const char *member, const char *iid, int *done);
    int done = 0, k;
    vbobj got = vb_com_datamember(dso, member, OSP_IID, &done);   /* (Windows: a COM object's msdatsrc DataSource: an
                                                                    * ActiveX DLL of VB6, as often as MSDAOSP asks) */
    if (done) {
        for (k = 1; k < 4 && !got && (done == 1 || done == 3); k++) {
            if (vb_errpend) vb_err_clear_pending();
            got = vb_com_datamember(dso, member, OSP_IID, &done);
        }
        if (got) {                              /* (an object that is no provider: the multiple-step error) */
            if (vb_errpend) vb_err_clear_pending();
            if (vb_typeof_iid(got, OSP_IID) && !vb_errpend) return got;
            if (vb_errpend) vb_err_clear_pending();
            vb_orelease(got);
            raise(-2147217887, SRC_PROV, MSG_OSPMULTI);
            return 0;
        }
        if (done == 3 && vb_errpend) { osp_fail(-2147217887, 1); return 0; }
        if (vb_errpend) vb_err_clear_pending();
        raise(-2147217887, SRC_PROV, MSG_OSPMULTI);
        return 0;
    }
    vbobj o = 0;
    void *err = 0;
    for (k = 0; k < 4; k++) {
        vb_i32 mk = vb_mark();
        vbvar a[2] = { vstr(member), vb_v_obj(0) };
        vb_late_o(dso, "lb_getdatamember", VBM_METHOD, 2, a);
        if (vb_errpend) {
            if (vb_err_number_pending() == 438) { vb_err_clear_pending(); vb_release(mk); break; }   /* not a data source */
            if (err) { void *e2 = vb_err_stash(); vb_err_unstash(err); vb_err_clear_pending(); err = e2; }
            else err = vb_err_stash();
            vb_release(mk);
            continue;
        }
        if (err) { vb_err_unstash(err); vb_err_clear_pending(); err = 0; }
        o = a[1].vt == VT_DISPATCH ? a[1].u.o : 0;
        if (o) { vb_oaddref(o); vb_release(mk); break; }
        vb_release(mk);
    }
    if (!o) {
        if (err) { vb_err_unstash(err); osp_fail(-2147217887, 1); }
        else raise(-2147217887, SRC_PROV, MSG_OSPMULTI);
        return 0;
    }
    if (err) { vb_err_unstash(err); vb_err_clear_pending(); }
    if (!vb_typeof_iid(o, OSP_IID) || vb_errpend) {
        if (vb_errpend) vb_err_clear_pending();
        vb_orelease(o);
        raise(-2147217887, SRC_PROV, MSG_OSPMULTI);
        return 0;
    }
    return o;
}

/* the transfer of an asynchronous provider: getRowCount, getEstimatedRows until transferComplete */
static int osp_wait(aosp *s, vb_i32 *rows)
{
    int guard = 0;
    do {
        *rows = osp_long(s, O_ROWS, 0, 0);
        if (vb_errpend) return -1;
        vb_i32 e = osp_long(s, O_EST, 0, 0);
        (void)e;
        if (vb_errpend) return -1;
        if (++guard > 100000) break;
        vb_comhost_poll();
    } while (!s->done);
    return 0;
}

/* Open (and Requery): the calls of MSDAOSP; 0, or -1 with the error raised */
static int osp_load(aosp *s)
{
    if (!s->listener) {                         /* (a provider that fails before addOLEDBSimpleProviderListener gets
                                                 * removeOLEDBSimpleProviderListener all the same: oracle d_osp2) */
        aospl *l = (aospl *)vb_onew(&vb_cls_osp_listener);
        vb_oaddref((vbobj)l);
        l->s = s;
        s->listener = (vbobj)l;
    }
    vb_i32 rows = osp_long(s, O_ROWS, 0, 0);
    if (vb_errpend) { osp_unlisten(s); osp_fail(0, 0); return -1; }
    vb_i32 cols = osp_long(s, O_COLS, 0, 0);
    if (vb_errpend) { osp_unlisten(s); osp_fail(0, 0); return -1; }
    s->async = osp_long(s, O_ASYNC, 0, 0) != 0;
    if (vb_errpend) { osp_unlisten(s); osp_fail(-2147467259, 1); return -1; }
    s->done = !s->async;
    if (s->async) { osp_long(s, O_EST, 0, 0); if (vb_errpend) { osp_unlisten(s); osp_fail(-2147467259, 1); return -1; } }
    osp_listen(s, 1);
    if (vb_errpend) { vb_err_clear_pending(); osp_unlisten(s); raise(-2147217915, SRC_PROV, "Object was open."); return -1; }
    cols = osp_long(s, O_COLS, 0, 0);
    if (vb_errpend) { osp_unlisten(s); osp_fail(0, 0); return -1; }
    if (cols < 0) cols = 0;
    if (cols != s->ncols) {
        for (int i = 0; i < s->ncols; i++) free(s->names[i]);
        free(s->names); free(s->rw);
        osp_rows_free(s);
        s->ncols = cols;
        s->names = calloc((size_t)(cols ? cols : 1), sizeof(char *));
        s->rw = calloc((size_t)(cols ? cols : 1), sizeof(int));
    }
    if (osp_cols_a(s, 1) || osp_cols_b(s)) { osp_unlisten(s); osp_fail(-2147467259, 1); return -1; }
    if (s->async && osp_wait(s, &rows)) { osp_unlisten(s); osp_fail(-2147467259, 1); return -1; }
    if (osp_cols_a(s, 0)) { osp_unlisten(s); osp_fail(-2147467259, 1); return -1; }
    if (rows < 0) rows = 0;
    s->nrows = s->count = rows;
    if (!s->client) {
        if (osp_cols_a(s, 0)) { osp_unlisten(s); osp_fail(-2147467259, 1); return -1; }
        return 0;
    }
    /* a client cursor: every value now, then the listener goes */
    osp_rows_free(s);
    s->caprows = rows + 8;
    s->rows = calloc((size_t)s->caprows, sizeof(vbvar *));
    for (int r = 1; r <= rows; r++) {
        s->rows[r - 1] = calloc((size_t)(cols ? cols : 1), sizeof(vbvar));
        for (int c = 1; c <= cols; c++) {
            vbvar v = osp_value(s, r, c, 0);
            if (vb_errpend) { osp_unlisten(s); osp_fail(-2147467259, 1); return -1; }
            s->rows[r - 1][c - 1] = v;
        }
    }
    osp_unlisten(s);
    return 0;
}

/* ---------------------------------------------------------------- the connection */
static void osp_cn_close(acn *c)
{
    for (int i = 0; i < c->nospm; i++) { vb_orelease(c->ospm[i]); free(c->ospmn[i]); }
    free(c->ospm); free(c->ospmn);
    c->ospm = 0; c->ospmn = 0; c->nospm = 0;
    if (c->ospdso) { vbobj d = c->ospdso; c->ospdso = 0; vb_orelease(d); }
}
static int osp_cn_open(acn *c)
{
    char *pv = cs_get(c->cs ? c->cs : "", "Provider");
    int is = pv && !strncasecmp(pv, "MSDAOSP", 7);
    free(pv);
    if (!is) return 0;
    char *ds = cs_get(c->cs, "Data Source");
    vbobj o = 0;
    if (ds && *ds) {
        o = vb_createobject(vb_sfromutf8(ds), vb_v_missing());
        if (vb_errpend) { vb_err_clear_pending(); o = 0; }
    }
    if (!o) { free(ds); raise(-2147217887, SRC_PROV, MSG_OSPMULTI); return 1; }
    vb_oaddref(o);
    c->ospdso = o;
    free(c->provider); c->provider = strdup("MSDAOSP.1");
    free(c->dsrc); c->dsrc = ds;
    c->state = 1;
    c->trans = 0;
    return 1;
}

/* ---------------------------------------------------------------- the recordset */
static aospv *OV(ars *r) { return r->osp; }
static int osp_open(ars *r) { return r->osp && r->state == 1; }
static int ov_bof(aospv *v) { return v->s->client && v->edit == 2 ? 0 : v->cur < 1 || v->s->nrows == 0; }
static int ov_eof(aospv *v) { return v->s->client && v->edit == 2 ? 0 : v->cur > v->s->nrows || v->s->nrows == 0; }
static int ov_count(aospv *v) { return v->s->count + (v->s->client && v->edit == 2 ? 1 : 0); }

static void ov_free(ars *r)
{
    aospv *v = r->osp;
    if (!v) return;
    r->osp = 0;
    if (v->buf) { for (int c = 0; c < v->s->ncols; c++) vb_vfree(&v->buf[c]); free(v->buf); }
    vb_vfree(&v->fval);
    if (!v->clone && !v->s->client) osp_unlisten(v->s);
    if (v->s->owner == r) v->s->owner = 0;
    osp_free(v->s);
    free(v);
}

static vbvar rs_open_osp(ars *r, acn *c, const char *member)
{
    /* the data members the connection has had: their providers again, without GetDataMember (oracle d_osp2) */
    vbobj o = 0;
    for (int i = 0; i < c->nospm; i++) if (!strcmp(c->ospmn[i], member)) { o = c->ospm[i]; vb_oaddref(o); break; }
    if (!o) {
        o = osp_member_object(c->ospdso, member);
        if (!o) return vb_v_empty();
        c->ospm = realloc(c->ospm, sizeof(vbobj) * (size_t)(c->nospm + 1));
        c->ospmn = realloc(c->ospmn, sizeof(char *) * (size_t)(c->nospm + 1));
        c->ospm[c->nospm] = o; vb_oaddref(o);
        c->ospmn[c->nospm] = strdup(member);
        c->nospm++;
    }
    aosp *s = calloc(1, sizeof *s);
    s->refs = 1;
    s->osp = o;
    s->client = r->cursorloc == adUseClient;
    if (osp_load(s)) { osp_free(s); return vb_v_empty(); }
    rs_drop_rows(r);
    aospv *v = calloc(1, sizeof *v);
    v->s = s;
    s->owner = r;
    r->osp = v;
    v->cur = s->nrows ? 1 : 0;
    if (s->client) r->cursortype = adOpenStatic;
    else { r->cursortype = adOpenDynamic; r->locktype = adLockOptimistic; }
    free(r->source); r->source = strdup(member);
    vb_vset(&r->filter, vb_v_l(0));
    free(r->sort); r->sort = strdup("");
    r->state = 1;
    /* (the ADO Data control of VB6 oracle f_osp: WillMove, MoveComplete twice) */
    ev_willmove(r, adRsnMove, adStatusCantDeny);
    ev_movecomplete(r, adRsnMove);
    ev_willmove(r, adRsnMove, adStatusOK);
    ev_movecomplete(r, adRsnMove);
    note_fill(r);
    return vb_v_empty();
}

/* the cell of a client cursor's row (1-based) */
static vbvar *ov_cell(aospv *v, int row, int col) { return &v->s->rows[row - 1][col]; }

/* Filter: "Field op value" (=, <>, <, <=, >, >=, LIKE), AND of such; one comparison here, as ADO's criteria */
static int ov_crit(aospv *v, const char *crit, int *col, int *op, vbvar *val, int *like)
{
    const char *p = crit;
    while (isspace((unsigned char)*p)) p++;
    char fname[256]; int n = 0;
    if (*p == '[') { p++; while (*p && *p != ']' && n < 255) fname[n++] = *p++; if (*p == ']') p++; }
    else while (*p && !isspace((unsigned char)*p) && !strchr("=<>", *p) && n < 255) fname[n++] = *p++;
    fname[n] = 0;
    while (isspace((unsigned char)*p)) p++;
    *like = 0;
    if (!strncmp(p, "<>", 2)) { *op = 6; p += 2; }
    else if (!strncmp(p, "<=", 2)) { *op = 3; p += 2; }
    else if (!strncmp(p, ">=", 2)) { *op = 4; p += 2; }
    else if (*p == '<') { *op = 2; p++; }
    else if (*p == '>') { *op = 5; p++; }
    else if (*p == '=') { *op = 1; p++; }
    else if (!strncasecmp(p, "like", 4)) { *op = 4; *like = 1; p += 4; }
    else return -1;
    while (isspace((unsigned char)*p)) p++;
    char buf[1024]; int k = 0;
    if (*p == '\'' || *p == '#' || *p == '"') {
        char q = *p++;
        while (*p && k < 1023) { if (*p == q) { if (p[1] == q) { buf[k++] = q; p += 2; continue; } break; } buf[k++] = *p++; }
    } else while (*p && k < 1023) buf[k++] = *p++;
    while (k && isspace((unsigned char)buf[k - 1])) k--;
    buf[k] = 0;
    *col = -1;
    for (int c = 0; c < v->s->ncols; c++) if (!strcasecmp(v->s->names[c], fname)) { *col = c + 1; break; }
    if (*col < 0) return -1;
    *val = vb_v_s(vb_sfromutf8(buf));
    return 0;
}
static int like_ok(const char *pat, const char *s);
/* does row match the Filter (reading its value from the provider) */
static int ov_match(aospv *v, int row)
{
    vbvar x = v->s->client ? vb_vtmp(*ov_cell(v, row, v->fcol - 1)) : osp_value(v->s, row, v->fcol, 0);
    if (vb_errpend) { vb_err_clear_pending(); return 0; }
    int ok = 0;
    if (x.vt != VT_NULL && x.vt != VT_EMPTY) {
        if (v->flike) ok = like_ok(vb_stoutf8(v->fval.u.s), vb_stoutf8(vb_v2s(x)));
        else {
            int cmp;
            if (x.vt == VT_BSTR) cmp = vb_strcomp(vb_v2s(x), v->fval.u.s, 1);
            else { double a = vb_v2d(x), b = vb_v2d(v->fval); cmp = a < b ? -1 : a > b; }
            if (vb_errpend) { vb_err_clear_pending(); cmp = 2; }
            switch (v->fop) {
            case 1: ok = cmp == 0; break; case 2: ok = cmp == -1; break; case 3: ok = cmp <= 0 && cmp != 2; break;
            case 4: ok = cmp >= 0 && cmp != 2; break; case 5: ok = cmp == 1; break; case 6: ok = cmp != 0 && cmp != 2; break;
            }
        }
    }
    if (!v->s->client) vb_vfree(&x);
    return ok;
}
static int like_ok(const char *pat, const char *s)
{
    for (; *pat; pat++, s++) {
        if (*pat == '*' || *pat == '%') {
            pat++;
            if (!*pat) return 1;
            for (; *s; s++) if (like_ok(pat, s)) return 1;
            return 0;
        }
        if (!*s) return 0;
        if (*pat != '?' && *pat != '_' && tolower((unsigned char)*pat) != tolower((unsigned char)*s)) return 0;
    }
    return !*s;
}
/* the next row of the Filter from row (dir 1 / -1), reading the value of each */
static int ov_scan(aospv *v, int row, int dir)
{
    for (; row >= 1 && row <= v->s->nrows; row += dir) if (ov_match(v, row)) return row;
    return dir > 0 ? v->s->nrows + 1 : 0;
}

/* a client cursor: the edit into its row (Update, a move) */
static int ov_commit(aospv *v)
{
    aosp *s = v->s;
    if (!v->edit) return 0;
    if (v->edit == 2) {
        if (s->nrows + 1 > s->caprows) {
            s->rows = realloc(s->rows, sizeof(vbvar *) * (size_t)(s->caprows + 16));
            memset(s->rows + s->caprows, 0, sizeof(vbvar *) * 16);
            s->caprows += 16;
        }
        s->rows[s->nrows] = v->buf;
        s->nrows++; s->count++;
        v->cur = s->nrows;
    } else {
        for (int c = 0; c < s->ncols; c++) { vb_vfree(ov_cell(v, v->cur, c)); *ov_cell(v, v->cur, c) = v->buf[c]; }
        free(v->buf);
    }
    v->buf = 0;
    v->edit = 0;
    return 0;
}
static void ov_cancel(aospv *v)
{
    if (!v->edit) return;
    for (int c = 0; c < v->s->ncols; c++) vb_vfree(&v->buf[c]);
    free(v->buf); v->buf = 0;
    v->edit = 0;
}

/* the fields and values of AddNew / Update: each pair into the row */
static int ov_set(ars *r, int col, vbvar val);
static int ov_pairs(ars *r, vb_i32 argc, vbvar *argv)
{
    vbvar f = argv[0];
    if (f.vt & VT_ARRAY) {
        vbarr *fa = vb_v_arrptr(f), *va = vb_v_arrptr(argv[1]);
        if (!fa || !va) return -1;
        for (int i = fa->lb[0]; i <= fa->ub[0]; i++) {
            int c = col_of(r, *(vbvar *)vb_aelem1(fa, i), SRC_FLDS);
            if (c < 0 || ov_set(r, c, *(vbvar *)vb_aelem1(va, i - fa->lb[0] + va->lb[0]))) return -1;
        }
        return 0;
    }
    int c = col_of(r, f, SRC_FLDS);
    return c < 0 || ov_set(r, c, argc > 1 ? argv[1] : vb_v_null()) ? -1 : 0;
}

/* a field: its value now (a copy the caller frees) */
static int ov_get(ars *r, int col, vbvar *out)
{
    aospv *v = OV(r);
    *out = vb_v_empty();
    if (v->s->client && v->edit) { vb_vset(out, v->buf[col]); return 0; }
    if (ov_bof(v) || ov_eof(v) || v->del) { raise(3021, SRC_FLD, MSG_BOFEOF); return -1; }
    if (v->s->client) { vb_vset(out, *ov_cell(v, v->cur, col)); return 0; }
    *out = osp_value(v->s, v->cur, col + 1, 0);
    /* the provider's error: the value is Empty, the error stays in Err (VB6: the component raised it in the program's
       thread; MSDAOSP gives the field's status only - oracle d_osp2, a row the provider does not have) */
    if (vb_errpend) { vb_err_take(0); *out = vb_v_empty(); }
    return 0;
}
static int ov_set(ars *r, int col, vbvar val)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    vbvar x = vb_v_letval(val);
    if (s->client) {
        if (!s->rw[col]) { raise(-2147217887, SRC_CE, MSG_MULTISTEP); return -1; }
        if (!v->edit) {
            if (ov_bof(v) || ov_eof(v) || v->del) { raise(3021, SRC_RS, MSG_BOFEOF); return -1; }
            v->buf = calloc((size_t)(s->ncols ? s->ncols : 1), sizeof(vbvar));
            for (int c = 0; c < s->ncols; c++) vb_vset(&v->buf[c], *ov_cell(v, v->cur, c));
            v->edit = 1;
        }
        vb_vset(&v->buf[col], x);
        return 0;
    }
    if (ov_bof(v) || ov_eof(v) || v->del) { raise(3021, SRC_RS, MSG_BOFEOF); return -1; }
    if (!s->rw[col]) { raise(-2147217887, SRC_PROV, MSG_OSPMULTI); return -1; }
    vbvar a[4] = { vb_v_l(v->cur), vb_v_l(col + 1), vb_v_l(0), x };
    s->own++;
    vbvar rv = osp_do(s, O_SET, 4, a);
    s->own--;
    vb_vfree(&rv);
    if (vb_errpend) { osp_fail(-2147217887, 1); return -1; }
    return 0;
}

/* the rows' events of a move, the bound controls (note_save before, note_fill after) */
static int ov_move(ars *r, int how, int n)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    static const int reason[] = { adRsnMove, adRsnMoveFirst, adRsnMovePrevious, adRsnMoveNext, adRsnMoveLast, adRsnMove };
    if (how == 3 && ov_eof(v) && !v->del) { raise(3021, SRC_RS, MSG_BOFEOF); return -1; }
    if (how == 2 && ov_bof(v) && !v->del) { raise(3021, SRC_RS, MSG_BOFEOF); return -1; }
    if (ev_willmove(r, reason[how], adStatusOK) == adStatusCancel) { raise(-2147217842, SRC_RS, "Operation was canceled."); return -1; }
    note_save(r);
    if (vb_errpend) return -1;
    if (s->client && v->edit) ov_commit(v);
    int wasdel = v->del;
    int cur = v->cur;
    switch (how) {
    case 1: cur = v->fon ? ov_scan(v, 1, 1) : (s->nrows ? 1 : 0); break;
    case 4: cur = v->fon ? ov_scan(v, s->nrows, -1) : s->nrows; break;
    case 3:
        if (v->fon) { if (!v->del && cur >= 1 && cur <= s->nrows) ov_match(v, cur); cur = ov_scan(v, v->del ? cur : cur + 1, 1); }
        else cur = v->del ? cur : cur + 1;
        break;
    case 2:
        if (v->fon) { if (!v->del && cur >= 1 && cur <= s->nrows) ov_match(v, cur); cur = ov_scan(v, cur - 1, -1); }
        else cur = cur - 1;
        break;
    case 5: cur = cur + n; break;
    }
    if (cur > s->nrows) cur = s->nrows + 1;
    if (cur < 0) cur = 0;
    if (s->nrows == 0) cur = 0;
    v->cur = cur;
    v->del = 0;
    ev_movecomplete(r, reason[how]);
    note_fill(r);
    if (wasdel && how == 3 && !s->client) {     /* from a deleted row: the move once more (VB6 oracle f_osp) */
        ev_willmove(r, reason[how], adStatusOK);
        ev_movecomplete(r, reason[how]);
        note_fill(r);
    }
    return 0;
}

static int ov_addnew(ars *r, vb_i32 argc, vbvar *argv)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    if (s->client) {
        note_save(r);
        if (vb_errpend) return -1;
        if (v->edit) ov_commit(v);
        v->buf = calloc((size_t)(s->ncols ? s->ncols : 1), sizeof(vbvar));
        for (int c = 0; c < s->ncols; c++) v->buf[c] = vb_v_null();
        v->edit = 2;
        v->del = 0;
        if (argc >= 2 && !missing(argc, argv, 0)) {
            if (ov_pairs(r, argc, argv)) return -1;
            ov_commit(v);
        }
        note_fill(r);
        return 0;
    }
    if (ev_willmove(r, adRsnMove, adStatusOK) == adStatusCancel) { raise(-2147217842, SRC_RS, "Operation was canceled."); return -1; }
    note_save(r);
    if (vb_errpend) return -1;
    int keep = v->cur, keepdel = v->del;
    vbvar a[2] = { vb_v_l(s->nrows + 1), vb_v_l(1) };
    s->own++;
    vb_i32 got = osp_long(s, O_INS, 2, a);
    s->own--;
    (void)got;
    if (vb_errpend) { osp_fail(-2147467259, 1); return -1; }
    s->nrows++; s->count++;
    v->cur = s->nrows;
    v->del = 0;
    if (argc >= 2 && !missing(argc, argv, 0)) {
        {
            if (ov_pairs(r, argc, argv)) {    /* the new row goes again (deleteRows), the error stays */
                void *e = vb_err_stash();
                vbvar d[2] = { vb_v_l(s->nrows), vb_v_l(1) };
                s->own++;
                osp_long(s, O_DEL, 2, d);
                s->own--;
                if (vb_errpend) vb_err_clear_pending();
                vb_err_unstash(e);
                s->nrows--; s->count--;
                v->cur = keep; v->del = keepdel;
                return -1;
            }
        }
    }
    ev_willchangerecord(r, adRsnAddNew);
    ev_recordchangecomplete(r, adRsnAddNew);
    ev_movecomplete(r, adRsnMove);
    note_fill(r);
    return 0;
}

static int ov_delete(ars *r)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    if (s->client && v->edit) ov_cancel(v);
    if (ov_bof(v) || ov_eof(v) || v->del) { raise(3021, SRC_RS, MSG_BOFEOF); return -1; }
    if (s->client) {
        if (ev_willchangerecord(r, adRsnDelete)) return -1;
        for (int c = 0; c < s->ncols; c++) vb_vfree(ov_cell(v, v->cur, c));
        free(s->rows[v->cur - 1]);
        memmove(&s->rows[v->cur - 1], &s->rows[v->cur], sizeof(vbvar *) * (size_t)(s->nrows - v->cur));
        s->rows[s->nrows - 1] = 0;
        s->nrows--; s->count--;
        v->del = 1;
        ev_recordchangecomplete(r, adRsnDelete);
        note_fill(r);
        return 0;
    }
    vbvar a[2] = { vb_v_l(v->cur), vb_v_l(1) };
    s->own++;
    osp_long(s, O_DEL, 2, a);
    s->own--;
    if (vb_errpend) { osp_fail(-2147217887, 1); return -1; }
    s->nrows--; s->count--;
    v->del = 1;
    ev_willchangerecord(r, adRsnDelete);
    ev_recordchangecomplete(r, adRsnDelete);
    note_fill(r);
    return 0;
}

/* Find: the provider's find from the current row (the value as a string, as MSDAOSP passes it); LIKE 'x*': OSPCOMP_GE
 * from "x", the row's formatted value tells */
static int ov_find(ars *r, vb_i32 argc, vbvar *argv)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    if (s->client) {
        raise(-2147217881, SRC_CE, "Find cannot be performed over the specified column, or compare operator is invalid.");
        return -1;
    }
    if (argc < 1) { vb_raise(450); return -1; }
    int col, op, like; vbvar val = vb_v_empty();
    char *crit = strdup(vb_stoutf8(vb_v2s(argv[0])));
    if (ov_crit(v, crit, &col, &op, &val, &like)) { free(crit); raise(3001, SRC_RS, MSG_ARGS); return -1; }
    free(crit);
    int skip = along(argc, argv, 1, 0), dir = along(argc, argv, 2, 1);
    note_save(r);
    if (vb_errpend) { vb_vfree(&val); return -1; }
    int start = v->cur < 1 ? 1 : v->cur;
    if (!missing(argc, argv, 3)) start = (int)vb_v2d(argv[3]);
    start += dir < 0 ? -skip : skip;
    vbvar pat = vb_v_empty();
    if (like) {
        vb_vset(&pat, val);
        char *t = strdup(vb_stoutf8(val.u.s));
        size_t k = strcspn(t, "*%?_");
        t[k] = 0;
        vb_vfree(&val);
        val = vb_v_s(vb_sfromutf8(t));
        free(t);
    }
    int found = -1;
    for (;;) {
        vbvar a[5] = { vb_v_l(start), vb_v_l(col), val, vb_v_l(dir < 0 ? 1 : 0), vb_v_l(op) };
        found = osp_long(s, O_FIND, 5, a);
        if (vb_errpend) { vb_vfree(&val); vb_vfree(&pat); osp_fail(-2147467259, 1); return -1; }
        if (found < 1 || !like) break;
        vbvar x = osp_value(s, found, col, 1);
        if (vb_errpend) { vb_err_clear_pending(); found = -1; break; }
        int ok = like_ok(vb_stoutf8(pat.u.s), vb_stoutf8(vb_v2s(x)));
        vb_vfree(&x);
        if (ok) break;
        start = found + (dir < 0 ? -1 : 1);
    }
    vb_vfree(&val); vb_vfree(&pat);
    v->cur = found >= 1 ? found : dir < 0 ? 0 : s->nrows + 1;
    v->del = 0;
    note_fill(r);
    return 0;
}

static vbvar ov_fieldobj(ars *r, int col)
{
    aospv *v = OV(r);
    if (!v->touched) { v->touched = 1; osp_cols_quiet(v->s); }
    return field_obj(r, col);
}
static void ov_touch(ars *r) { aospv *v = OV(r); if (!v->touched) { v->touched = 1; osp_cols_quiet(v->s); } }

/* Save: the rows into a recordset in memory, which persist.inc writes */
static vbvar ov_save(ars *r, vb_i32 argc, vbvar *argv)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    osp_cols_quiet(s);
    ars *t = (ars *)vb_onew(&vb_cls_ado_recordset);
    vb_oaddref((vbobj)t);
    adef *defs = calloc((size_t)(s->ncols ? s->ncols : 1), sizeof(adef));
    for (int c = 0; c < s->ncols; c++) { defs[c].name = s->names[c]; defs[c].type = adVarWChar; defs[c].size = 255; defs[c].attrs = s->rw[c] ? 0x76 : 0x72; }
    vbvar out = vb_v_empty();
    if (!make_memory(t, defs, s->ncols)) {
        drs *m = (drs *)vb_oid(t->base);
        ddb *d = DB(t->db);
        jbuf q = { 0 };
        jb_s(&q, "INSERT INTO lbrs VALUES (");
        for (int c = 0; c < s->ncols; c++) jb_f(&q, c ? ", ?%d" : "?%d", c + 1);
        jb_s(&q, ")");
        sqlite3_stmt *st = 0;
        if (sqlite3_prepare_v2(d->db, q.p, -1, &st, 0) == SQLITE_OK) {
            for (int row = 1; row <= s->nrows; row++) {
                sqlite3_reset(st);
                for (int c = 0; c < s->ncols; c++) {
                    vbvar x = s->client ? vb_vtmp(*ov_cell(v, row, c)) : osp_value(s, row, c + 1, 0);
                    if (vb_errpend) { vb_err_clear_pending(); x = vb_v_null(); }
                    vbvar sx = (x.vt == VT_NULL || x.vt == VT_EMPTY) ? vb_v_null() : vb_v_s(vb_v2s(x));
                    jet_bind(st, c + 1, sx, m->cols[c].type);
                    if (!s->client) vb_vfree(&x);
                }
                sqlite3_step(st);
            }
            sqlite3_finalize(st);
        }
        jb_free(&q);
        int f2;
        rs_member(t->base, "requery", VBM_METHOD, 0, 0, &f2);
        if (vb_errpend) vb_err_clear_pending();
        rebuild_view(t);
        t->state = 1; t->cursorloc = adUseClient; t->cursortype = adOpenStatic; t->locktype = r->locktype;
        free(t->source); t->source = strdup(r->source ? r->source : "");
        out = rs_save(t, argc, argv);
    }
    free(defs);
    vb_orelease((vbobj)t);
    return out;
}

static vbvar ov_clone(ars *r)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    ars *c = (ars *)rs_new_for(cn_of(r));
    aospv *w = calloc(1, sizeof *w);
    if (s->client) {                            /* a client cursor: the rows are the clone's too (a copy here) */
        aosp *n = calloc(1, sizeof *n);
        n->refs = 1; n->client = 1; n->ncols = s->ncols; n->nrows = s->nrows; n->count = s->count;
        n->osp = s->osp; if (n->osp) vb_oaddref(n->osp);
        n->names = calloc((size_t)(s->ncols ? s->ncols : 1), sizeof(char *));
        n->rw = calloc((size_t)(s->ncols ? s->ncols : 1), sizeof(int));
        for (int i = 0; i < s->ncols; i++) { n->names[i] = strdup(s->names[i]); n->rw[i] = s->rw[i]; }
        n->caprows = s->nrows + 8;
        n->rows = calloc((size_t)n->caprows, sizeof(vbvar *));
        for (int i = 0; i < s->nrows; i++) {
            n->rows[i] = calloc((size_t)(s->ncols ? s->ncols : 1), sizeof(vbvar));
            for (int k = 0; k < s->ncols; k++) vb_vset(&n->rows[i][k], s->rows[i][k]);
        }
        w->s = n;
    } else {
        osp_cols_quiet(s);
        s->refs++;
        w->s = s;
        w->clone = 1;
    }
    w->cur = w->s->nrows ? 1 : 0;
    c->osp = w;
    c->cursortype = r->cursortype; c->locktype = r->locktype; c->cursorloc = r->cursorloc;
    free(c->source); c->source = strdup(r->source ? r->source : "");
    vb_vset(&c->filter, vb_v_l(0));
    free(c->sort); c->sort = strdup("");
    c->state = 1;
    vbvar out = retobj((vbobj)c);
    vb_orelease((vbobj)c);
    return out;
}

static int ov_requery(ars *r)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    note_save(r);
    if (vb_errpend) return -1;
    ev_willmove(r, adRsnRequery, adStatusOK);
    ev_movecomplete(r, adRsnRequery);
    if (s->client) ov_cancel(v);
    else if (s->listener) { osp_listen(s, 0); if (vb_errpend) vb_err_clear_pending(); }
    if (osp_load(s)) return -1;
    v->cur = s->nrows ? 1 : 0;
    v->del = 0; v->touched = 0; v->fon = 0;
    vb_vset(&r->filter, vb_v_l(0));
    ev_willmove(r, adRsnMove, adStatusCantDeny);
    ev_movecomplete(r, adRsnMove);
    ev_willmove(r, adRsnMove, adStatusOK);
    ev_movecomplete(r, adRsnMove);
    note_fill(r);
    return 0;
}

static int ov_supports(aospv *v, vb_i32 opt)
{
    vb_i32 yes = 0x1000400 | 0x1000800 | 0x1008000 | 0x2000 | 0x80000 | 0x200 | 0x4000 | 0x100 | 0x40000;
    if (v->s->client) yes |= 0x20000 | 0x10000;
    return (opt & ~yes) == 0;
}

/* the provider's notes (its own changes): MSDAOSP's counts; the bound controls show them */
static void ospl_note(aosp *s, int ev, vb_i32 a, vb_i32 b)
{
    if (s->own) return;
    ars *r = s->owner;
    switch (ev) {
    case 1:                                     /* cellChanged */
        if (r && osp_open(r)) note_fill(r);
        break;
    case 3:                                     /* deletedRows */
        s->nrows -= b; s->count -= b;
        if (s->nrows < 0) s->nrows = 0;
        if (s->count < 0) s->count = 0;
        if (r && OV(r) && OV(r)->cur > s->nrows + 1) OV(r)->cur = s->nrows + 1;
        if (r && osp_open(r)) note_fill(r);
        break;
    case 5: {                                   /* insertedRows: getEstimatedRows */
        vb_i32 e = osp_long(s, O_EST, 0, 0);
        if (vb_errpend) { vb_err_clear_pending(); break; }
        s->nrows = e + b;
        (void)a;
        if (r && osp_open(r)) note_fill(r);
        break;
    }
    case 6:                                     /* rowsAvailable: getEstimatedRows while the transfer runs */
        if (s->async && !s->done) { osp_long(s, O_EST, 0, 0); if (vb_errpend) vb_err_clear_pending(); }
        break;
    case 7: {                                   /* transferComplete: getRowCount */
        vb_i32 n = osp_long(s, O_ROWS, 0, 0);
        if (vb_errpend) { vb_err_clear_pending(); n = s->nrows; }
        if (s->done) s->nrows = n;
        s->done = 1;
        if (r && osp_open(r)) note_fill(r);
        break;
    }
    }
}

/* the members of a recordset over a provider; *found 0: the common members of ado.c */
static vbvar rs_member_osp(ars *r, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    int set = is_set(kind);
    *found = 1;
    if (!strcmp(name, "state")) return vb_v_l(r->state);
    if (!strcmp(name, "cursortype") || !strcmp(name, "locktype") || !strcmp(name, "cursorlocation")) {
        if (set) { raise(3705, SRC_RS, MSG_OPEN); return vb_v_empty(); }
        return vb_v_l(name[1] == 'u' && name[6] == 't' ? r->cursortype : name[0] == 'l' ? r->locktype : r->cursorloc);
    }
    if (!strcmp(name, "fields") || !strcmp(name, "")) {
        if (argc == 0) { ov_touch(r); return fields_obj(r); }
        ov_touch(r);
        int c = col_of(r, argv[0], SRC_FLDS);
        if (c < 0) return vb_v_empty();
        if (set) { ov_set(r, c, argv[argc - 1]); return vb_v_empty(); }
        return field_obj(r, c);
    }
    if (!strcmp(name, "collect")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int c = col_of(r, argv[0], SRC_FLDS);
        if (c < 0) return vb_v_empty();
        if (set) { ov_set(r, c, argv[argc - 1]); return vb_v_empty(); }
        vbvar x; if (ov_get(r, c, &x)) return vb_v_empty();
        vbvar t = vb_vtmp(x); vb_vfree(&x); return t;
    }
    if (!strcmp(name, "supports")) return vb_v_bool(ov_supports(v, along(argc, argv, 0, 0)) ? -1 : 0);
    if (!strcmp(name, "bof")) return vb_v_bool(ov_bof(v) ? -1 : 0);
    if (!strcmp(name, "eof")) return vb_v_bool(ov_eof(v) ? -1 : 0);
    if (!strcmp(name, "recordcount")) {
        if (v->fon && !s->client) {             /* the rows of the Filter: each read, the last once more */
            int n = 0;
            for (int i = 1; i <= s->nrows; i++) if (ov_match(v, i)) n++;
            if (s->nrows) ov_match(v, s->nrows);
            return vb_v_l(n);
        }
        return vb_v_l(ov_count(v));
    }
    if (!strcmp(name, "editmode")) return vb_v_l(s->client ? (v->edit == 2 ? adEditAdd : v->edit ? adEditInProgress : adEditNone) : adEditNone);
    if (!strcmp(name, "absoluteposition")) {
        if (set) {
            int p = vb_v2l(argv[argc - 1]);
            if (p < 1 || p > s->nrows) { raise(3001, SRC_RS, MSG_ARGS); return vb_v_empty(); }
            note_save(r);
            if (vb_errpend) return vb_v_empty();
            if (s->client && v->edit) ov_commit(v);
            v->cur = p; v->del = 0;
            note_fill(r);
            return vb_v_empty();
        }
        if (s->client && v->edit == 2) return vb_v_l(s->nrows + 1);
        return vb_v_l(ov_bof(v) ? -2 : ov_eof(v) ? -3 : v->cur);
    }
    if (!strcmp(name, "bookmark")) {
        if (set) {
            int p = (int)vb_v2d(argv[argc - 1]);
            if (vb_errpend) return vb_v_empty();
            if (p < 1 || p > s->nrows) { raise(3001, SRC_RS, MSG_ARGS); return vb_v_empty(); }
            note_save(r);
            if (vb_errpend) return vb_v_empty();
            if (s->client && v->edit) ov_commit(v);
            v->cur = p; v->del = 0;
            note_fill(r);
            return vb_v_empty();
        }
        if (ov_bof(v) || ov_eof(v)) { raise(3021, SRC_RS, MSG_BOFEOF); return vb_v_empty(); }
        return vb_v_d(v->cur);
    }
    if (!strcmp(name, "movenext")) { ov_move(r, 3, 0); return vb_v_empty(); }
    if (!strcmp(name, "moveprevious")) { ov_move(r, 2, 0); return vb_v_empty(); }
    if (!strcmp(name, "movefirst")) { ov_move(r, 1, 0); return vb_v_empty(); }
    if (!strcmp(name, "movelast")) { ov_move(r, 4, 0); return vb_v_empty(); }
    if (!strcmp(name, "move")) {
        int n = along(argc, argv, 0, 0);
        if (!missing(argc, argv, 1)) { v->cur = (int)vb_v2d(argv[1]); v->del = 0; }
        ov_move(r, 5, n);
        return vb_v_empty();
    }
    if (!strcmp(name, "addnew")) { ov_addnew(r, argc, argv); return vb_v_empty(); }
    if (!strcmp(name, "update")) {
        if (argc >= 2 && !missing(argc, argv, 0)) {
            if (ov_pairs(r, argc, argv)) return vb_v_empty();
        }
        if (s->client && v->edit) {
            ev_willchangerecord(r, v->edit == 2 ? adRsnAddNew : adRsnUpdate);
            int was = v->edit;
            ov_commit(v);
            ev_recordchangecomplete(r, was == 2 ? adRsnAddNew : adRsnUpdate);
            note_fill(r);
        }
        return vb_v_empty();
    }
    if (!strcmp(name, "cancelupdate")) { if (s->client) ov_cancel(v); note_fill(r); return vb_v_empty(); }
    if (!strcmp(name, "updatebatch") || !strcmp(name, "cancelbatch")) {
        if (!s->client) { raise(3251, SRC_RS, "Current Recordset does not support updating. This may be a limitation of the provider, or of the selected locktype."); return vb_v_empty(); }
        if (name[0] == 'c') ov_cancel(v); else ov_commit(v);
        return vb_v_empty();
    }
    if (!strcmp(name, "delete")) { ov_delete(r); return vb_v_empty(); }
    if (!strcmp(name, "find")) { ov_find(r, argc, argv); return vb_v_empty(); }
    if (!strcmp(name, "sort")) {
        if (!set) return vstr(r->sort);
        char *t = strdup(vb_stoutf8(vb_v2s(argv[argc - 1])));
        if (*t && !s->client) { free(t); raise(3251, SRC_RS, "Current provider does not support the necessary interfaces for sorting or filtering."); return vb_v_empty(); }
        if (*t) { free(t); raise(-2147217824, SRC_CE, "Sort order cannot be applied."); return vb_v_empty(); }
        free(r->sort); r->sort = t;
        return vb_v_empty();
    }
    if (!strcmp(name, "filter")) {
        if (!set) return vb_vtmp(r->filter);
        vbvar a = vb_v_letval(argv[argc - 1]);
        note_save(r);
        if (vb_errpend) return vb_v_empty();
        if (a.vt != VT_BSTR || !vb_len(a.u.s)) {
            vb_i32 k = a.vt == VT_BSTR ? 0 : vb_v2l(a);
            if (k) { raise(3001, SRC_RS, MSG_ARGS); return vb_v_empty(); }
            vb_vset(&r->filter, vb_v_l(0));
            v->fon = 0;
            note_fill(r);
            return vb_v_empty();
        }
        if (s->client) { raise(-2147217825, SRC_PROV, "Filter cannot be opened."); return vb_v_empty(); }
        char *crit = strdup(vb_stoutf8(a.u.s));
        int col, op, like; vbvar val = vb_v_empty();
        if (ov_crit(v, crit, &col, &op, &val, &like)) { free(crit); raise(3001, SRC_RS, MSG_ARGS); return vb_v_empty(); }
        free(crit);
        vb_vfree(&v->fval);
        v->fval = vb_v_empty();
        vb_vset(&v->fval, val);
        v->fcol = col; v->fop = like ? 1 : op; v->flike = like; v->fon = 1;
        vb_vset(&r->filter, a);
        v->cur = ov_scan(v, 1, 1);
        v->del = 0;
        note_fill(r);
        return vb_v_empty();
    }
    if (!strcmp(name, "requery")) { ov_requery(r); return vb_v_empty(); }
    if (!strcmp(name, "resync")) {
        if (s->client) raise(-2147467259, SRC_CE, "Insufficient base table information for updating or refreshing.");
        else raise(3251, SRC_RS, "Current provider does not support refreshing underlying values.");
        return vb_v_empty();
    }
    if (!strcmp(name, "save")) return ov_save(r, argc, argv);
    if (!strcmp(name, "clone")) return ov_clone(r);
    if (!strcmp(name, "close")) {
        if (s->client && v->edit) ov_cancel(v);
        ov_free(r);
        r->state = 0;
        note_fill(r);
        ev_recordsetchangecomplete(r, adRsnClose);
        return vb_v_empty();
    }
    if (!strcmp(name, "open")) { raise(3705, SRC_RS, MSG_OPEN); return vb_v_empty(); }
    if (!strcmp(name, "getrows") || !strcmp(name, "getstring") || !strcmp(name, "nextrecordset") || !strcmp(name, "status")) {
        if (!strcmp(name, "status")) return vb_v_l(0);
        raise(3251, SRC_RS, "Object or provider is not capable of performing requested operation.");
        return vb_v_empty();
    }
    if (!strcmp(name, "pagecount")) { int ps = r->pagesize ? r->pagesize : 10; return vb_v_l((ov_count(v) + ps - 1) / ps); }
    if (!strcmp(name, "absolutepage")) {
        int ps = r->pagesize ? r->pagesize : 10;
        if (set) return vb_v_empty();
        return vb_v_l(ov_bof(v) ? -2 : ov_eof(v) ? -3 : (v->cur - 1) / ps + 1);
    }
    *found = 0;                                 /* (Source, ActiveConnection, CacheSize ... : ado.c's) */
    return vb_v_empty();
}

/* a field of a recordset over a provider */
static vbvar fld_member_osp(ars *r, int c, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    aospv *v = OV(r);
    aosp *s = v->s;
    *found = 1;
    if (c < 0 || c >= s->ncols) { raise(3265, SRC_FLDS, MSG_NOTFOUND); return vb_v_empty(); }
    if (!strcmp(name, "value") || !strcmp(name, "")) {
        if (is_set(kind)) { ov_set(r, c, argv[argc - 1]); return vb_v_empty(); }
        vbvar x; if (ov_get(r, c, &x)) return vb_v_empty();
        vbvar t = vb_vtmp(x); vb_vfree(&x); return t;
    }
    if (!strcmp(name, "name")) return vstr(s->names[c]);
    if (!strcmp(name, "type")) return vb_v_l(adVariant);
    if (!strcmp(name, "definedsize")) return vb_v_l(16);
    if (!strcmp(name, "attributes")) return vb_v_l(s->rw[c] ? 0x76 : 0x72);
    if (!strcmp(name, "precision") || !strcmp(name, "numericscale")) return vb_v_byte(255);
    if (!strcmp(name, "actualsize")) {
        vbvar x; if (ov_get(r, c, &x)) return vb_v_empty();
        int n = x.vt == VT_NULL || x.vt == VT_EMPTY ? -1 : 16;
        vb_vfree(&x);
        return vb_v_l(n);
    }
    if (!strcmp(name, "originalvalue")) {
        if (s->client) {
            if (v->edit == 2) return vb_v_null();
            if (ov_bof(v) || ov_eof(v) || v->del) { raise(3021, SRC_FLD, MSG_BOFEOF); return vb_v_empty(); }
            return vb_vtmp(*ov_cell(v, v->cur, c));
        }
        vbvar x; if (ov_get(r, c, &x)) return vb_v_empty();
        vbvar t = vb_vtmp(x); vb_vfree(&x); return t;
    }
    if (!strcmp(name, "underlyingvalue")) {
        if (!s->client) { raise(3251, SRC_FLD, "Current provider does not support refreshing underlying values."); return vb_v_empty(); }
        if (ov_bof(v) || ov_eof(v) || v->del) { raise(3021, SRC_FLD, MSG_BOFEOF); return vb_v_empty(); }
        return vb_vtmp(*ov_cell(v, v->cur, c));
    }
    if (!strcmp(name, "properties")) { alist *l = alist_new(L_PROPS); vbvar w = retobj((vbobj)l); vb_orelease((vbobj)l); return w; }
    if (!strcmp(name, "status")) return vb_v_l(0);
    if (!strcmp(name, "dataformat")) return retobj(0);
    *found = 0;
    return vb_v_empty();
}

/* for the bound grids and lists (ado.c's vb_dbhooks functions) */
static int ov_shape(ars *r, int *ncols, int *cur)
{
    aospv *v = OV(r);
    if (ncols) *ncols = v->s->ncols;
    int n = v->s->nrows;
    if (cur) *cur = v->s->client && v->edit == 2 ? n : (ov_bof(v) || ov_eof(v) ? -1 : v->cur - 1);
    return n;
}
static vbvar ov_cellv(ars *r, int row, int col)
{
    aospv *v = OV(r);
    if (col < 0 || col >= v->s->ncols || row < -1 || row >= v->s->nrows + (v->edit == 2)) return vb_v_empty();
    if (v->s->client) {
        if (v->edit && (row == -1 || (v->edit == 1 && row == v->cur - 1) || (v->edit == 2 && row == v->s->nrows)))
            return vb_vtmp(v->buf[col]);
        return row < 0 ? vb_v_empty() : vb_vtmp(*ov_cell(v, row + 1, col));
    }
    if (row < 0) row = v->cur - 1;
    vbvar x = osp_value(v->s, row + 1, col + 1, 0);
    if (vb_errpend) { vb_err_clear_pending(); return vb_v_empty(); }
    vbvar t = vb_vtmp(x); vb_vfree(&x);
    return t;
}
static int ov_goto(ars *r, int row)
{
    aospv *v = OV(r);
    if (row < 0 || row >= v->s->nrows) return -1;
    if (row + 1 == v->cur && !v->edit && !v->del) return 0;
    if (ev_willmove(r, adRsnMove, adStatusOK) == adStatusCancel) return -1;
    note_save(r);
    if (vb_errpend) return -1;
    if (v->s->client && v->edit) ov_commit(v);
    v->cur = row + 1; v->del = 0;
    ev_movecomplete(r, adRsnMove);
    note_fill(r);
    return 0;
}

static int osp_ncols(ars *r) { return r->osp ? r->osp->s->ncols : 0; }
static const char *ov_colname(ars *r, int col) { aospv *v = OV(r); return col >= 0 && col < v->s->ncols ? v->s->names[col] : ""; }
static int osp_col_of(ars *r, vbvar key, const char *src)
{
    aospv *v = OV(r);
    vbvar k = vb_v_letval(key);
    if (k.vt == VT_BSTR) {
        char *nm = vb_stoutf8(k.u.s);
        for (int i = 0; i < v->s->ncols; i++) if (!strcasecmp(v->s->names[i], nm)) return i;
    } else {
        vb_i32 save = vb_errpend;
        vb_i32 i = vb_v2l(k);
        if (vb_errpend && !save) { vb_err_clear_pending(); i = -1; }
        if (i >= 0 && i < v->s->ncols) return i;
    }
    raise(3265, src, MSG_NOTFOUND);
    return -1;
}
