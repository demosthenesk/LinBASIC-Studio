/* adox.inc - Microsoft ADO Ext. 2.x for DDL and Security (ADOX), written again over the DAO of LinBASIC Studio:
 * Catalog, Tables, Table, Columns, Column, Indexes, Index, Keys, Key, Views, View, Procedures, Procedure, the
 * Properties of the Jet OLE DB provider, with the defaults, the orders and the errors of the original (VB6 oracle
 * tests/db/d_adox, decision 29/11/2026: ADOX of our own, so that it works with the ADO of LinBASIC Studio on every
 * system and needs neither MDAC nor Wine). Included by ado.c: a Catalog's connection is an ADODB.Connection of ado.c,
 * a View's or a Procedure's Command an ADODB.Command, the Properties those of ADO. Users and Groups: the workgroup
 * security of Jet (daosec.inc, phase 39), with a system database; without one their errors are Jet's.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

extern const vb_class vb_cls_adox_catalog, vb_cls_adox_table, vb_cls_adox_column, vb_cls_adox_index, vb_cls_adox_key,
    vb_cls_adox_view, vb_cls_adox_procedure, vb_cls_adox_tables, vb_cls_adox_columns, vb_cls_adox_indexes,
    vb_cls_adox_keys, vb_cls_adox_views, vb_cls_adox_procedures, vb_cls_adox_group, vb_cls_adox_user;
static const vb_class vb_cls_adox_ctx;
static vbvar secl_new(int kind, vbobj cat, const char *owner, vb_i32 ikind, vb_i32 argc, vbvar *argv);   /* (phase 39) */
int jet_strcasecmp8(const char *a, const char *b);   /* jetcp.c */
vbvar vb_dao_engine_member(const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv);   /* dao.c */

/* the ADO types ADOX adds (DataTypeEnum) */
enum { adxBSTR = 8, adxDecimal = 14, adxUnsignedSmallInt = 18, adxUnsignedInt = 19, adxBinary = 128 };
enum { adColFixed = 1, adColNullable = 2 };
enum { adKeyPrimary = 1, adKeyForeign = 2, adKeyUnique = 3 };
enum { adIndexNullsAllow = 0, adIndexNullsDisallow = 1, adIndexNullsIgnore = 2, adIndexNullsIgnoreAny = 4 };
#define LB_COMPRESSED 0x10000           /* MSysLB_Fields.misc of a text column: Jet 4's compressed Unicode */

static const char *MSG_XCONTEXT = "Operation is not allowed in this context.";
static const char *MSG_NOTVALID = "Object is no longer valid.";
static const char *MSG_NOTCAPABLE = "Object or provider is not capable of performing requested operation.";

/* ---------------------------------------------------------------- lists of objects */
typedef struct xlist { vbobj *it; int n, cap; } xlist;
static void xl_add(xlist *l, vbobj o)
{
    if (l->n == l->cap) { l->cap = l->cap ? l->cap * 2 : 8; l->it = realloc(l->it, sizeof(vbobj) * (size_t)l->cap); }
    vb_oaddref(o);
    l->it[l->n++] = o;
}
static void xl_del(xlist *l, int i)
{
    vb_orelease(l->it[i]);
    memmove(&l->it[i], &l->it[i + 1], sizeof(vbobj) * (size_t)(l->n - i - 1));
    l->n--;
}
static void xl_clear(xlist *l) { while (l->n) xl_del(l, l->n - 1); }
static void xl_free(xlist *l) { xl_clear(l); free(l->it); l->it = 0; l->cap = 0; }

/* the connection the objects of a catalog read and change the database through (not the catalog itself: a table
 * the program keeps does not keep its catalog) */
typedef struct xctx { vbobjh h; vbobj cn; } xctx;
static void ctx_clear(vbobj o) { xctx *x = (xctx *)o; if (x->cn) vb_orelease(x->cn); }
static xlist g_pend;                    /* the tables appended without columns, of every database (xtab.dbkey) */
static vbobj ctx_new(vbobj cn)
{
    xctx *x = (xctx *)vb_onew(&vb_cls_adox_ctx);
    vb_oaddref((vbobj)x);
    if (cn) { x->cn = cn; vb_oaddref(cn); }
    return (vbobj)x;
}
static acn *ctx_cn(vbobj ctx) { xctx *x = ctx ? (xctx *)vb_oid(ctx) : 0; return x && x->cn ? ACN(x->cn) : 0; }
static int ctx_open(vbobj ctx) { acn *c = ctx_cn(ctx); return c && c->state && c->db && !c->odbc; }
static ddb *ctx_db(vbobj ctx) { return DB(ctx_cn(ctx)->db); }
static vbobj ctx_dbo(vbobj ctx) { return ctx_cn(ctx)->db; }
static const char *db_key(vbobj ctx) { ddb *d = ctx_db(ctx); return d->jetfile ? d->jetfile : d->file ? d->file : ""; }

typedef struct xcat { vbobjh h; vbobj ctx; xlist tables, views, procs; int tl, vl, pl; int secmark; } xcat;   /* secmark: phase 39 */

typedef struct xtab {
    vbobjh h;
    vbobj ctx;                          /* a table of a database: its connection (counted), 0 for a new one */
    vbobj pcat;                         /* ParentCatalog (counted) */
    char *name, *type;
    xlist cols, idx, keys; int cl, il, kl;
    vb_date created, modified;
    char *link_ds, *remote, *link_prov, *vrule, *vtext;
    int create_link, hidden, excl, cache;
    int pending;                        /* appended without columns: made in the database with its first column */
    char *dbkey;                        /* ... in this database file */
} xtab;

typedef struct xcol {
    vbobjh h;
    vbobj ctx; char *table;             /* a column of a table of a database */
    vbobj pcat;                         /* ParentCatalog: the provider's properties are there */
    char *name;
    int type, size, prec, scale, attrs, sortorder;
    char *relcol;
    int touched;                        /* a property of the provider was set (Nullable is then True by default) */
    int autoinc, nullable, azl, comp, hyper;    /* -1: not set */
    vbvar defval;
    char *desc, *vrule, *vtext;
} xcol;

typedef struct xidx {
    vbobjh h;
    vbobj ctx; char *table;
    int inlist;                         /* appended to the Indexes of a table */
    char *name;
    int pk, unique, nulls, clustered;
    xlist cols;
} xidx;

typedef struct xkey {
    vbobjh h;
    vbobj ctx; char *table;
    int inlist;
    char *name, *reltable;
    int type, upd, del;
    xlist cols;
} xkey;

typedef struct xview { vbobjh h; vbobj ctx; char *name, *sql; int proc; vb_date created, modified; } xview;

enum { K_TABLES = 1, K_COLUMNS, K_INDEXES, K_KEYS, K_VIEWS, K_PROCS, K_IXCOLS, K_KEYCOLS };
typedef struct xcoll { vbobjh h; int kind; vbobj owner; } xcoll;   /* the owner (counted) keeps the items */

static const char *xsrc(int kind)
{
    switch (kind) {
    case K_TABLES: return "ADOX.Tables";
    case K_COLUMNS: case K_IXCOLS: case K_KEYCOLS: return "ADOX.Columns";
    case K_INDEXES: return "ADOX.Indexes";
    case K_KEYS: return "ADOX.Keys";
    case K_VIEWS: return "ADOX.Views";
    default: return "ADOX.Procedures";
    }
}
static char *x_strndup(const char *s, size_t n) { size_t k = strnlen(s, n); char *r = malloc(k + 1); memcpy(r, s, k); r[k] = 0; return r; }
static char *vdup(vbvar v) { return strdup(vb_stoutf8(vb_v2s(v))); }
static void setstr(char **p, const char *s) { free(*p); *p = strdup(s ? s : ""); }
static int v_bool(vbvar v) { return vb_v2bool(vb_v_letval(v)) != 0; }

/* a DAO error pending, raised again as Jet's OLE DB provider gives it (the DDL's own HRESULTs) */
static int xfailed(vbobj ctx)
{
    if (!vb_errpend) return 0;
    int jet = vb_err_number_pending();
    char *msg = strdup(vb_err_text_pending());
    vb_err_clear_pending();
    vb_i32 hr;
    switch (jet) {
    case 3010: hr = -2147217857; break;         /* DB_E_DUPLICATETABLEID: Table 'x' already exists. */
    case 3191: hr = -2147217858; break;         /* DB_E_DUPLICATECOLUMNID: Cannot define field more than once. */
    case 3204: hr = -2147217897; break;         /* Database already exists. */
    case 3375: case 3284: hr = -2147217868; break;   /* DB_E_DUPLICATEINDEXID */
    default: hr = hr_of(jet, 0);
    }
    provider_raise(ctx_cn(ctx), hr, jet, msg);
    free(msg);
    return 1;
}
static int need_ctx(vbobj ctx, const char *src)
{
    if (ctx_open(ctx)) return 0;
    raise(3709, src, MSG_NOCONN);
    return -1;
}

/* ---------------------------------------------------------------- types: ADOX <-> DAO */
static int x_dao_type(int t, int *fixed)
{
    *fixed = 0;
    switch (t) {
    case adSmallInt: return dbInteger;
    case adInteger: case adxUnsignedSmallInt: return dbLong;
    case adSingle: return dbSingle;
    case adDouble: case adxUnsignedInt: return dbDouble;
    case adCurrency: return dbCurrency;
    case adDate: case adDBDate: case adDBTime: case adDBTimeStamp: return dbDate;
    case adBoolean: return dbBoolean;
    case adTinyInt: case adUnsignedTinyInt: return dbByte;
    case adGUID: return dbGUID;
    case adxBinary: *fixed = 1; return dbBinary;
    case adVarBinary: return dbBinary;
    case adLongVarBinary: return dbLongBinary;
    case adChar: case adWChar: *fixed = 1; return dbText;
    case adVarChar: case adVarWChar: case adxBSTR: return dbText;
    case adLongVarChar: case adLongVarWChar: return dbMemo;
    case adNumeric: case adxDecimal: return dbDecimal;
    case adBigInt: return dbDecimal;
    }
    return 0;
}
static int x_ado_type(int t, int attrs)
{
    switch (t) {
    case dbBoolean: return adBoolean;
    case dbByte: return adUnsignedTinyInt;
    case dbInteger: return adSmallInt;
    case dbLong: return adInteger;
    case dbCurrency: return adCurrency;
    case dbSingle: return adSingle;
    case dbDouble: return adDouble;
    case dbDate: return adDate;
    case dbBinary: case dbVarBinary: return attrs & dbFixedField ? adxBinary : adVarBinary;
    case dbLongBinary: return adLongVarBinary;
    case dbMemo: return adLongVarWChar;
    case dbGUID: return adGUID;
    case dbDecimal: case dbNumeric: return adNumeric;
    case dbBigInt: return adBigInt;
    default: return attrs & dbFixedField ? adWChar : adVarWChar;
    }
}
static int x_fixed_type(int t) { return !(t == adVarWChar || t == adVarChar || t == adLongVarWChar || t == adLongVarChar || t == adVarBinary || t == adLongVarBinary || t == adxBSTR); }
static int x_variable_text(int t) { return t == adVarWChar || t == adVarChar || t == adLongVarWChar || t == adLongVarChar || t == adVarBinary || t == adLongVarBinary || t == adxBSTR; }
static int x_text(int t) { return t == adVarWChar || t == adVarChar || t == adWChar || t == adChar || t == adLongVarWChar || t == adLongVarChar || t == adxBSTR; }
static int x_prec(int t)
{
    switch (t) {
    case adInteger: return 10;
    case adSmallInt: return 5;
    case adUnsignedTinyInt: case adTinyInt: return 3;
    case adSingle: return 7;
    case adDouble: return 15;
    case adCurrency: return 19;
    }
    return 0;
}
static int x_defsize(int t, int size)
{
    if (t == adBoolean) return 2;
    if (t == adVarWChar || t == adWChar || t == adVarChar || t == adChar || t == adVarBinary || t == adxBinary) return size;
    return 0;
}

/* ---------------------------------------------------------------- the objects: new, freed */
static void cat_clear(vbobj o)
{
    xcat *c = (xcat *)o;
    xl_free(&c->tables); xl_free(&c->views); xl_free(&c->procs);
    if (c->ctx) vb_orelease(c->ctx);
}
static void tab_init(vbobj o)
{
    xtab *t = (xtab *)o;
    t->name = strdup(""); t->type = strdup("");
    t->link_ds = strdup(""); t->remote = strdup(""); t->link_prov = strdup(""); t->vrule = strdup(""); t->vtext = strdup("");
    t->cl = t->il = t->kl = 1;                  /* a new table: its lists are what the program appends */
}
static void tab_clear(vbobj o)
{
    xtab *t = (xtab *)o;
    free(t->name); free(t->type); free(t->link_ds); free(t->remote); free(t->link_prov); free(t->vrule); free(t->vtext);
    xl_free(&t->cols); xl_free(&t->idx); xl_free(&t->keys);
    free(t->dbkey);
    if (t->ctx) vb_orelease(t->ctx);
    if (t->pcat) vb_orelease(t->pcat);
}
static void col_init(vbobj o)
{
    xcol *c = (xcol *)o;
    c->name = strdup(""); c->relcol = strdup(""); c->desc = strdup(""); c->vrule = strdup(""); c->vtext = strdup("");
    c->type = adVarWChar; c->sortorder = 1;
    c->nullable = c->azl = c->comp = -1;
}
static void col_clear(vbobj o)
{
    xcol *c = (xcol *)o;
    free(c->name); free(c->relcol); free(c->desc); free(c->vrule); free(c->vtext); free(c->table);
    vb_vfree(&c->defval);
    if (c->ctx) vb_orelease(c->ctx);
    if (c->pcat) vb_orelease(c->pcat);
}
static void idx_init(vbobj o) { xidx *x = (xidx *)o; x->name = strdup(""); x->nulls = adIndexNullsDisallow; }
static void idx_clear(vbobj o)
{
    xidx *x = (xidx *)o;
    free(x->name); free(x->table); xl_free(&x->cols);
    if (x->ctx) vb_orelease(x->ctx);
}
static void key_init(vbobj o) { xkey *k = (xkey *)o; k->name = strdup(""); k->reltable = strdup(""); k->type = adKeyPrimary; }
static void key_clear(vbobj o)
{
    xkey *k = (xkey *)o;
    free(k->name); free(k->reltable); free(k->table); xl_free(&k->cols);
    if (k->ctx) vb_orelease(k->ctx);
}
static void view_clear(vbobj o)
{
    xview *v = (xview *)o;
    free(v->name); free(v->sql);
    if (v->ctx) vb_orelease(v->ctx);
}
static void coll_clear2(vbobj o) { xcoll *c = (xcoll *)o; if (c->owner) vb_orelease(c->owner); }

static vbvar xcoll_new(int kind, vbobj owner)
{
    const vb_class *k = kind == K_TABLES ? &vb_cls_adox_tables : kind == K_INDEXES ? &vb_cls_adox_indexes :
                        kind == K_KEYS ? &vb_cls_adox_keys : kind == K_VIEWS ? &vb_cls_adox_views :
                        kind == K_PROCS ? &vb_cls_adox_procedures : &vb_cls_adox_columns;
    xcoll *c = (xcoll *)vb_onew(k);
    c->kind = kind;
    c->owner = owner; vb_oaddref(owner);
    return retobj((vbobj)c);
}
/* a column, an index, a key of a table of a database (live) */
static void live_set(vbobj *ctx, char **table, vbobj nctx, const char *tname)
{
    if (nctx) vb_oaddref(nctx);
    if (*ctx) vb_orelease(*ctx);
    *ctx = nctx;
    free(*table); *table = tname ? strdup(tname) : 0;
}

/* ---------------------------------------------------------------- reading a database */
static int cmp_xname(const void *a, const void *b)
{
    const vbobj *x = a, *y = b;
    const char *n1 = (*x)->cls == &vb_cls_adox_table ? ((xtab *)*x)->name : (*x)->cls == &vb_cls_adox_column ? ((xcol *)*x)->name :
                     (*x)->cls == &vb_cls_adox_key ? ((xkey *)*x)->name : ((xview *)*x)->name;
    const char *n2 = (*y)->cls == &vb_cls_adox_table ? ((xtab *)*y)->name : (*y)->cls == &vb_cls_adox_column ? ((xcol *)*y)->name :
                     (*y)->cls == &vb_cls_adox_key ? ((xkey *)*y)->name : ((xview *)*y)->name;
    return strcasecmp(n1, n2);
}
static void xl_sort(xlist *l) { if (l->n > 1) qsort(l->it, (size_t)l->n, sizeof(vbobj), cmp_xname); }

/* a View: a query of rows without parameters; the others (parameters, actions) are Procedures */
static int is_view_sql(int type, const char *sql)
{
    (void)type;
    while (*sql && isspace((unsigned char)*sql)) sql++;
    if (strncasecmp(sql, "SELECT", 6) || !isspace((unsigned char)sql[6])) return 0;
    const char *from = strcasestr(sql, "FROM"), *into = strcasestr(sql, " INTO ");
    return !(into && (!from || into < from));       /* SELECT ... INTO: an action */
}
static void link_parts(xtab *t, const char *connect)
{
    const char *p = connect ? strcasestr(connect, "DATABASE=") : 0;
    if (p) {
        const char *e = strchr(p + 9, ';');
        char *ds = e ? x_strndup(p + 9, (size_t)(e - p - 9)) : strdup(p + 9);
        free(t->link_ds); t->link_ds = ds;
        int k = (int)(p - connect);
        while (k > 0 && connect[k - 1] == ';') k--;
        free(t->link_prov); t->link_prov = x_strndup(connect, (size_t)k);
    } else setstr(&t->link_prov, connect);
}
static void load_tables(xcat *c)
{
    xl_clear(&c->tables);
    c->tl = 1;
    if (!ctx_open(c->ctx)) return;
    ddb *d = ctx_db(c->ctx);
    dcoll *l = coll_new(C_TABLEDEFS, 0);
    schema_list_tables(d, l);
    for (int i = 0; i < l->n; i++) {
        dtd *s = (dtd *)vb_oid(l->items[i]);
        xtab *t = (xtab *)vb_onew(&vb_cls_adox_table);
        setstr(&t->name, s->name);
        int link = (s->connect && *s->connect) || (s->srcname && *s->srcname);
        setstr(&t->type, (s->attrs & 0x80000000) ? "SYSTEM TABLE" : link ? (s->connect && !strncasecmp(s->connect, "ODBC;", 5) ? "PASS-THROUGH" : "LINK") : "TABLE");
        t->created = s->created; t->modified = s->updated;
        if (link) { link_parts(t, s->connect); setstr(&t->remote, s->srcname); t->create_link = 1; }
        setstr(&t->vrule, s->vrule); setstr(&t->vtext, s->vtext);
        live_set(&t->ctx, &(char *){ 0 }, c->ctx, 0);
        t->cl = t->il = t->kl = 0;
        xl_add(&c->tables, (vbobj)t);
    }
    vb_orelease((vbobj)l);
    dcoll *q = coll_new(C_QUERYDEFS, 0);
    schema_list_queries(d, q);
    for (int i = 0; i < q->n; i++) {
        dqd *s = (dqd *)vb_oid(q->items[i]);
        if (!is_view_sql(s->type, s->sql ? s->sql : "")) continue;
        xtab *t = (xtab *)vb_onew(&vb_cls_adox_table);
        setstr(&t->name, s->name); setstr(&t->type, "VIEW");
        t->created = s->created; t->modified = s->updated;
        live_set(&t->ctx, &(char *){ 0 }, c->ctx, 0);
        t->cl = t->il = t->kl = 0;
        xl_add(&c->tables, (vbobj)t);
    }
    vb_orelease((vbobj)q);
    const char *key = db_key(c->ctx);
    for (int i = 0; i < g_pend.n; i++) {
        xtab *p = (xtab *)g_pend.it[i];
        if (strcmp(p->dbkey, key)) continue;
        setstr(&p->type, "TABLE");
        xl_add(&c->tables, (vbobj)p);
    }
    xl_sort(&c->tables);
}
static void load_queries(xcat *c, int proc)
{
    xlist *l = proc ? &c->procs : &c->views;
    xl_clear(l);
    if (proc) c->pl = 1; else c->vl = 1;
    if (!ctx_open(c->ctx)) return;
    dcoll *q = coll_new(C_QUERYDEFS, 0);
    schema_list_queries(ctx_db(c->ctx), q);
    for (int i = 0; i < q->n; i++) {
        dqd *s = (dqd *)vb_oid(q->items[i]);
        if (is_view_sql(s->type, s->sql ? s->sql : "") == proc) continue;
        xview *v = (xview *)vb_onew(proc ? &vb_cls_adox_procedure : &vb_cls_adox_view);
        v->name = strdup(s->name); v->sql = strdup(s->sql ? s->sql : ""); v->proc = proc;
        v->created = s->created; v->modified = s->updated;
        v->ctx = c->ctx; vb_oaddref(c->ctx);
        xl_add(l, (vbobj)v);
    }
    vb_orelease((vbobj)q);
    xl_sort(l);
}

/* the meta data LinBASIC Studio keeps of a column, beyond DAO's: misc (precision, scale, compression), Description */
static int field_misc(ddb *d, const char *table, const char *field)
{
    sqlite3_stmt *st = 0;
    int r = 0;
    if (sqlite3_prepare_v2(d->db, "SELECT IFNULL(misc, 0) FROM MSysLB_Fields WHERE tbl = ?1 AND name = ?2", -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, table, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 2, field, -1, SQLITE_STATIC);
        if (sqlite3_step(st) == SQLITE_ROW) r = sqlite3_column_int(st, 0);
    }
    sqlite3_finalize(st);
    return r;
}
static char *field_desc(ddb *d, const char *table, const char *field)
{
    sqlite3_stmt *st = 0;
    char *r = 0;
    if (sqlite3_prepare_v2(d->db, "SELECT value FROM MSysLB_Properties WHERE kind = 'F' AND obj = ?1 AND sub = ?2 AND name = 'Description'", -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, table, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 2, field, -1, SQLITE_STATIC);
        if (sqlite3_step(st) == SQLITE_ROW && sqlite3_column_text(st, 0)) r = strdup((const char *)sqlite3_column_text(st, 0));
    }
    sqlite3_finalize(st);
    return r ? r : strdup("");
}
static void set_field_desc(ddb *d, const char *table, const char *field, const char *desc)
{
    sqlite3_exec(d->db, "CREATE TABLE IF NOT EXISTS MSysLB_Properties (kind TEXT, obj TEXT COLLATE NOCASE, "
                 "sub TEXT COLLATE NOCASE, name TEXT COLLATE NOCASE, type INT, value TEXT)", 0, 0, 0);
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(d->db, "DELETE FROM MSysLB_Properties WHERE kind = 'F' AND obj = ?1 AND sub = ?2 AND name = 'Description'", -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, table, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 2, field, -1, SQLITE_STATIC);
        sqlite3_step(st);
    }
    sqlite3_finalize(st);
    st = 0;
    if (desc && *desc && sqlite3_prepare_v2(d->db, "INSERT INTO MSysLB_Properties (kind, obj, sub, name, type, value) VALUES ('F', ?1, ?2, 'Description', 10, ?3)", -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, table, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 2, field, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 3, desc, -1, SQLITE_STATIC);
        sqlite3_step(st);
    }
    sqlite3_finalize(st);
    schema_after_change(d);
}
static void set_field_misc(ddb *d, const char *table, const char *field, int misc)
{
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(d->db, "UPDATE MSysLB_Fields SET misc = ?3 WHERE tbl = ?1 AND name = ?2", -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, table, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 2, field, -1, SQLITE_STATIC);
        if (misc) sqlite3_bind_int(st, 3, misc); else sqlite3_bind_null(st, 3);
        sqlite3_step(st);
    }
    sqlite3_finalize(st);
}

/* a column of a table in the database, from its DAO field */
static void col_from_dao(xcol *c, dfld *f, ddb *d, const char *table)
{
    setstr(&c->name, f->name);
    c->type = x_ado_type(f->type, f->attrs);
    c->size = x_defsize(c->type, f->size);
    int misc = field_misc(d, table, f->name);
    if (c->type == adNumeric) { int ps = misc & 0xFFFF; c->prec = ps ? ps & 0xFF : 18; c->scale = ps ? (ps >> 8) & 0xFF : 0; }
    else c->prec = x_prec(c->type);
    c->autoinc = (f->attrs & dbAutoIncrField) != 0;
    c->nullable = !f->required;
    c->attrs = (x_fixed_type(c->type) ? adColFixed : 0) | (c->nullable && !c->autoinc && c->type != adBoolean ? adColNullable : 0);
    c->azl = f->allowzero != 0;
    c->comp = x_text(c->type) && (misc & LB_COMPRESSED) ? 1 : 0;
    c->hyper = (f->attrs & dbHyperlinkField) != 0;
    vb_vfree(&c->defval);
    c->defval = vb_v_empty();
    if (f->defval && *f->defval) vb_vset(&c->defval, vstr(f->defval));
    setstr(&c->vrule, f->vrule); setstr(&c->vtext, f->vtext);
    free(c->desc); c->desc = field_desc(d, table, f->name);
}
static dtd *tab_dao(xtab *t)
{
    ddb *d = ctx_db(t->ctx);
    char real[256];
    if (schema_link(d, t->name, real, sizeof real, 0, 0, 0, 0)) return schema_load_link(d, t->name);
    return schema_load_table(d, t->name);
}
static void load_cols(xtab *t)
{
    xl_clear(&t->cols);
    t->cl = 1;
    if (!ctx_open(t->ctx) || !strcmp(t->type, "VIEW")) return;
    ddb *d = ctx_db(t->ctx);
    dtd *s = tab_dao(t);
    if (!s) return;
    for (int i = 0; i < s->fields->n; i++) {
        xcol *c = (xcol *)vb_onew(&vb_cls_adox_column);
        col_from_dao(c, (dfld *)vb_oid(s->fields->items[i]), d, t->name);
        live_set(&c->ctx, &c->table, t->ctx, t->name);
        xl_add(&t->cols, (vbobj)c);
    }
    vb_orelease((vbobj)s);
    xl_sort(&t->cols);
}
static vbobj xcol_named(const char *name, int sortorder, const char *relcol)
{
    xcol *c = (xcol *)vb_onew(&vb_cls_adox_column);
    setstr(&c->name, name);
    c->sortorder = sortorder;
    setstr(&c->relcol, relcol);
    return (vbobj)c;
}
/* Jet gives the indexes of a table in the order they were made */
static int index_ord(ddb *d, const char *table, const char *name)
{
    sqlite3_stmt *st = 0;
    int r = 1 << 20;
    if (sqlite3_prepare_v2(d->db, "SELECT ord FROM MSysLB_Indexes WHERE tbl = ?1 AND name = ?2", -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, table, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 2, name, -1, SQLITE_STATIC);
        if (sqlite3_step(st) == SQLITE_ROW && sqlite3_column_type(st, 0) != SQLITE_NULL) r = sqlite3_column_int(st, 0);
    }
    sqlite3_finalize(st);
    return r;
}
static void load_idx(xtab *t)
{
    xl_clear(&t->idx);
    t->il = 1;
    if (!ctx_open(t->ctx) || !strcmp(t->type, "VIEW")) return;
    ddb *d = ctx_db(t->ctx);
    dtd *s = tab_dao(t);
    if (!s) return;
    int n = s->indexes->n, *ord = calloc((size_t)(n ? n : 1), sizeof(int)), *by = calloc((size_t)(n ? n : 1), sizeof(int));
    for (int i = 0; i < n; i++) { ord[i] = index_ord(d, t->name, ((dix *)vb_oid(s->indexes->items[i]))->name); by[i] = i; }
    for (int i = 1; i < n; i++)                 /* (stable: the same ord keeps DAO's order) */
        for (int j = i; j > 0 && ord[by[j]] < ord[by[j - 1]]; j--) { int x = by[j]; by[j] = by[j - 1]; by[j - 1] = x; }
    for (int k = 0; k < n; k++) {
        dix *s1 = (dix *)vb_oid(s->indexes->items[by[k]]);
        xidx *x = (xidx *)vb_onew(&vb_cls_adox_index);
        setstr(&x->name, s1->name);
        x->pk = s1->primary; x->unique = s1->unique || s1->primary; x->clustered = 0;
        x->nulls = s1->required || s1->primary ? adIndexNullsDisallow : s1->ignorenulls ? adIndexNullsIgnore : adIndexNullsAllow;
        for (int j = 0; j < s1->fields->n; j++) {
            dfld *f = (dfld *)vb_oid(s1->fields->items[j]);
            vbobj c = xcol_named(f->name, f->attrs & dbDescending ? 2 : 1, "");
            xl_add(&x->cols, c);
        }
        live_set(&x->ctx, &x->table, t->ctx, t->name);
        x->inlist = 1;
        xl_add(&t->idx, (vbobj)x);
    }
    free(ord); free(by);
    vb_orelease((vbobj)s);
}
static void load_keys(xtab *t)
{
    xl_clear(&t->keys);
    t->kl = 1;
    if (!ctx_open(t->ctx) || !strcmp(t->type, "VIEW")) return;
    ddb *d = ctx_db(t->ctx);
    dtd *s = tab_dao(t);
    if (s) {
        for (int i = 0; i < s->indexes->n; i++) {
            dix *s1 = (dix *)vb_oid(s->indexes->items[i]);
            if (s1->foreign || !(s1->primary || s1->unique)) continue;
            xkey *k = (xkey *)vb_onew(&vb_cls_adox_key);
            setstr(&k->name, s1->name);
            k->type = s1->primary ? adKeyPrimary : adKeyUnique;
            for (int j = 0; j < s1->fields->n; j++) {
                vbobj c = xcol_named(((dfld *)vb_oid(s1->fields->items[j]))->name, 1, "");
                xl_add(&k->cols, c);
            }
            live_set(&k->ctx, &k->table, t->ctx, t->name);
            k->inlist = 1;
            xl_add(&t->keys, (vbobj)k);
        }
        vb_orelease((vbobj)s);
    }
    dcoll *r = coll_new(C_RELATIONS, 0);
    schema_list_relations(d, r);
    for (int i = 0; i < r->n; i++) {
        drel *s1 = (drel *)vb_oid(r->items[i]);
        if (strcasecmp(s1->ftable, t->name)) continue;
        xkey *k = (xkey *)vb_onew(&vb_cls_adox_key);
        setstr(&k->name, s1->name);
        k->type = adKeyForeign;
        setstr(&k->reltable, s1->table);
        k->upd = (s1->attrs & dbRelationUpdateCascade) ? 1 : 0;
        k->del = (s1->attrs & dbRelationDeleteCascade) ? 1 : 0;
        for (int j = 0; j < s1->fields->n; j++) {
            dfld *f = (dfld *)vb_oid(s1->fields->items[j]);
            vbobj c = xcol_named(f->foreign && *f->foreign ? f->foreign : f->name, 1, f->name);
            xl_add(&k->cols, c);
        }
        live_set(&k->ctx, &k->table, t->ctx, t->name);
        k->inlist = 1;
        xl_add(&t->keys, (vbobj)k);
    }
    vb_orelease((vbobj)r);
    xl_sort(&t->keys);
}

/* ---------------------------------------------------------------- changing a database (through DAO) */
static void xdao_call(vbobj o, const char *coll, const char *method, vbvar arg)
{
    vbvar c = vb_late_o(o, coll, VBM_GET, 0, 0);
    if (vb_errpend) return;
    vb_late(c, method, VBM_METHOD, 1, &arg);
}
static vbobj dao_tabledef(vbobj ctx, const char *name)
{
    vbvar n = vstr(name);
    vbvar t = vb_late_o(ctx_dbo(ctx), "tabledefs", VBM_GET, 1, &n);
    if (vb_errpend || t.vt != VT_DISPATCH || !t.u.o) return 0;
    return t.u.o;
}
static vbvar dao_field(vbobj td, const char *name)
{
    vbvar n = vstr(name);
    return vb_late_o(td, "fields", VBM_GET, 1, &n);
}

/* Nullable when the program did not say: True once a property of the provider was set, else the attribute */
static int col_nullable(xcol *c) { return c->nullable >= 0 ? c->nullable : c->touched ? 1 : (c->attrs & adColNullable) != 0; }
/* Allow Zero Length: a new text or binary column of variable length allows "" (2: as a column of Jet's DDL) */
static int col_azl(xcol *c) { return c->azl >= 0 ? c->azl != 0 : x_variable_text(c->type) ? 2 : 0; }
static int col_comp(xcol *c) { return c->comp >= 0 ? c->comp != 0 : x_text(c->type); }

static dfld *dao_field_of(xcol *c, vbobj td)
{
    int fixed, dt = x_dao_type(c->type, &fixed);
    if (!dt) { dao_raise(3259, "DAO.Fields", "Invalid field data type."); return 0; }
    int size = (dt == dbText || dt == dbBinary) ? (c->size > 0 ? c->size : 255) : 0;
    dfld *f = field_new(FK_TABLE, td, c->name, dt, size);
    if (fixed) f->attrs = (f->attrs & ~dbVariableField) | dbFixedField;
    if (c->autoinc > 0) f->attrs |= dbAutoIncrField;
    if (c->hyper > 0 && dt == dbMemo) f->attrs |= dbHyperlinkField;
    f->required = !col_nullable(c);
    f->allowzero = col_azl(c);
    if (c->defval.vt != VT_EMPTY && c->defval.vt != VT_NULL) { free(f->defval); f->defval = vdup(c->defval); }
    free(f->vrule); f->vrule = strdup(c->vrule);
    free(f->vtext); f->vtext = strdup(c->vtext);
    if (dt == dbDecimal) f->numps = (c->prec > 0 ? c->prec : 18) | (c->scale & 0xFF) << 8;
    else if ((dt == dbText || dt == dbMemo) && col_comp(c)) f->numps = LB_COMPRESSED;
    return f;
}
static dix *dao_index_of(vbobj td, const char *name, int pk, int unique, int nulls, xlist *cols)
{
    dix *ix = index_new(td, name);
    ix->primary = pk;
    ix->unique = unique || pk;
    ix->required = pk || nulls == adIndexNullsDisallow;
    ix->ignorenulls = nulls == adIndexNullsIgnore || nulls == adIndexNullsIgnoreAny;
    for (int i = 0; i < cols->n; i++) {
        xcol *c = (xcol *)cols->it[i];
        dfld *g = field_new(FK_INDEX, (vbobj)ix, c->name, 0, 0);
        g->attrs = c->sortorder == 2 ? dbDescending : 0;
        coll_add(ix->fields, (vbobj)g);
        vb_orelease((vbobj)g);
    }
    return ix;
}
static void dao_relation_of(vbobj ctx, xkey *k, const char *table)
{
    int attrs = (k->upd == 1 ? dbRelationUpdateCascade : 0) | (k->del == 1 ? dbRelationDeleteCascade : 0);
    drel *r = relation_new(k->name, k->reltable, table, attrs);
    for (int i = 0; i < k->cols.n; i++) {
        xcol *c = (xcol *)k->cols.it[i];
        dfld *f = field_new(FK_REL, (vbobj)r, *c->relcol ? c->relcol : c->name, 0, 0);
        free(f->foreign); f->foreign = strdup(c->name);
        coll_add(r->fields, (vbobj)f);
        vb_orelease((vbobj)f);
    }
    xdao_call(ctx_dbo(ctx), "relations", "append", vb_v_obj((vbobj)r));
    vb_orelease((vbobj)r);
}
/* a key that is an index of its table (primary, unique), as DAO makes it */
static dix *dao_key_index(vbobj td, xkey *k)
{
    return dao_index_of(td, k->name, k->type == adKeyPrimary, 1, k->type == adKeyPrimary ? adIndexNullsDisallow : adIndexNullsAllow, &k->cols);
}
static void col_live(xcol *c, vbobj ctx, const char *table) { live_set(&c->ctx, &c->table, ctx, table); }

static int tab_create(vbobj ctx, xtab *t);
static void pend_drop(xtab *t)
{
    t->pending = 0;
    for (int i = 0; i < g_pend.n; i++) if (g_pend.it[i] == (vbobj)t) { xl_del(&g_pend, i); return; }
}
static int tab_exists(vbobj ctx, const char *name)
{
    char msg[400];
    snprintf(msg, sizeof msg, "Table '%s' already exists.", name);
    provider_raise(ctx_cn(ctx), -2147217857, 3010, msg);
    return -1;
}
static int tab_append(xcat *cat, xtab *t)
{
    vbobj ctx = cat->ctx;
    if (need_ctx(ctx, "ADOX.Tables")) return -1;
    char real[256];
    if (!*t->name) { provider_raise(ctx_cn(ctx), -2147217860, 3125, "Table ID is invalid."); return -1; }   /* DB_E_BADTABLEID */
    if (t->ctx || schema_has_table(ctx_db(ctx), t->name, real, sizeof real)) return tab_exists(ctx, t->name);
    if (!t->create_link && t->cols.n == 0 && *t->name) {
        /* Jet makes a table without columns; the SQLite of LinBASIC Studio needs one: it is made with its first */
        const char *key = db_key(ctx);
        for (int i = 0; i < g_pend.n; i++) {
            xtab *p = (xtab *)g_pend.it[i];
            if (!strcmp(p->dbkey, key) && !strcasecmp(p->name, t->name)) return tab_exists(ctx, t->name);
        }
        live_set(&t->ctx, &(char *){ 0 }, ctx, 0);
        t->pending = 1;
        setstr(&t->dbkey, key);
        xl_add(&g_pend, (vbobj)t);
        if (cat->tl) xl_add(&cat->tables, (vbobj)t);
        return 0;
    }
    if (tab_create(ctx, t)) return -1;
    if (cat->tl) xl_add(&cat->tables, (vbobj)t);
    return 0;
}
static int tab_create(vbobj ctx, xtab *t)
{
    dtd *td = tabledef_new(t->name);
    if (t->create_link) {
        char *cn = malloc(strlen(t->link_prov) + strlen(t->link_ds) + 16);
        sprintf(cn, "%s;DATABASE=%s", t->link_prov, t->link_ds);
        free(td->connect); td->connect = cn;
        free(td->srcname); td->srcname = strdup(*t->remote ? t->remote : t->name);
    } else {
        for (int i = 0; i < t->cols.n && !vb_errpend; i++) {
            dfld *f = dao_field_of((xcol *)t->cols.it[i], (vbobj)td);
            if (!f) break;
            xdao_call((vbobj)td, "fields", "append", vb_v_obj((vbobj)f));
            vb_orelease((vbobj)f);
        }
        for (int i = 0; i < t->keys.n && !vb_errpend; i++) {
            xkey *k = (xkey *)t->keys.it[i];
            if (k->type == adKeyForeign) continue;
            dix *ix = dao_key_index((vbobj)td, k);
            xdao_call((vbobj)td, "indexes", "append", vb_v_obj((vbobj)ix));
            vb_orelease((vbobj)ix);
        }
        for (int i = 0; i < t->idx.n && !vb_errpend; i++) {
            xidx *x = (xidx *)t->idx.it[i];
            dix *ix = dao_index_of((vbobj)td, x->name, x->pk, x->unique, x->nulls, &x->cols);
            xdao_call((vbobj)td, "indexes", "append", vb_v_obj((vbobj)ix));
            vb_orelease((vbobj)ix);
        }
        free(td->vrule); td->vrule = strdup(t->vrule);
        free(td->vtext); td->vtext = strdup(t->vtext);
    }
    if (!vb_errpend) xdao_call(ctx_dbo(ctx), "tabledefs", "append", vb_v_obj((vbobj)td));
    vb_orelease((vbobj)td);
    if (xfailed(ctx)) return -1;
    ddb *d = ctx_db(ctx);
    for (int i = 0; i < t->cols.n; i++) {
        xcol *c = (xcol *)t->cols.it[i];
        if (*c->desc) set_field_desc(d, t->name, c->name, c->desc);
        col_live(c, ctx, t->name);
    }
    for (int i = 0; i < t->keys.n && !vb_errpend; i++) {
        xkey *k = (xkey *)t->keys.it[i];
        if (k->type == adKeyForeign) dao_relation_of(ctx, k, t->name);
    }
    live_set(&t->ctx, &(char *){ 0 }, ctx, 0);
    for (int i = 0; i < t->idx.n; i++) { xidx *x = (xidx *)t->idx.it[i]; live_set(&x->ctx, &x->table, ctx, t->name); }
    for (int i = 0; i < t->keys.n; i++) { xkey *k = (xkey *)t->keys.it[i]; live_set(&k->ctx, &k->table, ctx, t->name); }
    return xfailed(ctx) ? -1 : 0;
}
static int col_append_live(xtab *t, xcol *c)
{
    vbobj td = dao_tabledef(t->ctx, t->name);
    if (xfailed(t->ctx) || !td) return -1;
    dfld *f = dao_field_of(c, td);
    if (f) { xdao_call(td, "fields", "append", vb_v_obj((vbobj)f)); vb_orelease((vbobj)f); }
    if (xfailed(t->ctx)) return -1;
    if (*c->desc) set_field_desc(ctx_db(t->ctx), t->name, c->name, c->desc);
    col_live(c, t->ctx, t->name);
    return 0;
}
static int idx_append_live(xtab *t, xidx *x)
{
    vbobj td = dao_tabledef(t->ctx, t->name);
    if (xfailed(t->ctx) || !td) return -1;
    dix *ix = dao_index_of(td, x->name, x->pk, x->unique, x->nulls, &x->cols);
    xdao_call(td, "indexes", "append", vb_v_obj((vbobj)ix));
    vb_orelease((vbobj)ix);
    if (xfailed(t->ctx)) return -1;
    live_set(&x->ctx, &x->table, t->ctx, t->name);
    return 0;
}
static int key_append_live(xtab *t, xkey *k)
{
    if (k->type == adKeyForeign) dao_relation_of(t->ctx, k, t->name);
    else {
        vbobj td = dao_tabledef(t->ctx, t->name);
        if (xfailed(t->ctx) || !td) return -1;
        dix *ix = dao_key_index(td, k);
        xdao_call(td, "indexes", "append", vb_v_obj((vbobj)ix));
        vb_orelease((vbobj)ix);
    }
    if (xfailed(t->ctx)) return -1;
    live_set(&k->ctx, &k->table, t->ctx, t->name);
    return 0;
}

/* a property of a column of the database changed: its DAO field */
static int col_set_live(xcol *c, const char *dao_name, vbvar v)
{
    vbobj td = dao_tabledef(c->ctx, c->table);
    if (xfailed(c->ctx) || !td) return -1;
    vbvar f = dao_field(td, c->name);
    if (!xfailed(c->ctx)) vb_late(f, dao_name, VBM_LET, 1, &v);
    return xfailed(c->ctx) ? -1 : 0;
}

/* ---------------------------------------------------------------- the Properties of the provider */
static void xprop_add(alist *l, vbobj owner, const char *name, int type, int (*hook)(vbobj, const char *, vbvar *, int))
{
    aprop *p = (aprop *)vb_onew(&vb_cls_ado_property);
    p->name = strdup(name); p->type = type; p->attrs = 1537;   /* adPropRequired | adPropRead | adPropWrite */
    p->owner = owner; vb_oaddref(owner);
    p->hook = hook;
    vbvar v = vb_v_empty();
    if (!hook(owner, name, &v, 0)) vb_vset(&p->value, v);
    alist_add(l, (vbobj)p);
}
static int col_hook(vbobj o, const char *name, vbvar *v, int set)
{
    xcol *c = (xcol *)vb_oid(o);
    int live = c->ctx != 0;
    if (!strcasecmp(name, "Autoincrement")) {
        if (!set) { *v = vb_v_bool(c->autoinc > 0 ? -1 : 0); return 0; }
        if (live) { raise(3219, "ADOX.Column", MSG_XCONTEXT); return -1; }
        c->autoinc = v_bool(*v); c->touched = 1; return 0;
    }
    if (!strcasecmp(name, "Default")) {
        if (!set) { *v = c->defval; return 0; }
        if (live && col_set_live(c, "defaultvalue", vb_v_s(vb_v2s(*v)))) return -1;
        vb_vset(&c->defval, *v); c->touched = 1; return 0;
    }
    if (!strcasecmp(name, "Description")) {
        if (!set) { *v = vstr(c->desc); return 0; }
        setstr(&c->desc, vb_stoutf8(vb_v2s(*v))); c->touched = 1;
        if (live) set_field_desc(ctx_db(c->ctx), c->table, c->name, c->desc);
        return 0;
    }
    if (!strcasecmp(name, "Nullable")) {
        if (!set) { *v = vb_v_bool(col_nullable(c) ? -1 : 0); return 0; }
        int n = v_bool(*v);
        if (live && col_set_live(c, "required", vb_v_bool(n ? 0 : -1))) return -1;
        c->nullable = n; c->touched = 1; return 0;
    }
    if (!strcasecmp(name, "Fixed Length")) { if (!set) *v = vb_v_bool(c->type == adWChar || c->type == adChar || c->type == adxBinary ? -1 : 0); return 0; }
    if (!strcasecmp(name, "Seed") || !strcasecmp(name, "Increment")) { if (!set) *v = vb_v_l(1); else c->touched = 1; return 0; }
    if (!strcasecmp(name, "Jet OLEDB:Column Validation Text")) {
        if (!set) { *v = vstr(c->vtext); return 0; }
        if (live && col_set_live(c, "validationtext", *v)) return -1;
        setstr(&c->vtext, vb_stoutf8(vb_v2s(*v))); c->touched = 1; return 0;
    }
    if (!strcasecmp(name, "Jet OLEDB:Column Validation Rule")) {
        if (!set) { *v = vstr(c->vrule); return 0; }
        if (live && col_set_live(c, "validationrule", *v)) return -1;
        setstr(&c->vrule, vb_stoutf8(vb_v2s(*v))); c->touched = 1; return 0;
    }
    if (!strcasecmp(name, "Jet OLEDB:Compressed UNICODE Strings")) {
        if (!set) { *v = vb_v_bool(col_comp(c) ? -1 : 0); return 0; }
        if (live) { raise(3219, "ADOX.Column", MSG_XCONTEXT); return -1; }
        c->comp = v_bool(*v); c->touched = 1; return 0;
    }
    if (!strcasecmp(name, "Jet OLEDB:Allow Zero Length")) {
        if (!set) { *v = vb_v_bool(col_azl(c) ? -1 : 0); return 0; }
        int z = v_bool(*v);
        if (live && col_set_live(c, "allowzerolength", vb_v_bool(z ? -1 : 0))) return -1;
        c->azl = z; c->touched = 1; return 0;
    }
    if (!strcasecmp(name, "Jet OLEDB:Hyperlink")) {
        if (!set) { *v = vb_v_bool(c->hyper > 0 ? -1 : 0); return 0; }
        c->hyper = v_bool(*v); c->touched = 1; return 0;
    }
    if (!set) *v = vb_v_bool(0);                /* IISAM Not Last Column, AutoGenerate, One BLOB per Page */
    else c->touched = 1;
    return 0;
}
static const char *const COL_PROPS[] = { "Autoincrement", "Default", "Description", "Nullable", "Fixed Length", "Seed",
    "Increment", "Jet OLEDB:Column Validation Text", "Jet OLEDB:Column Validation Rule", "Jet OLEDB:IISAM Not Last Column",
    "Jet OLEDB:AutoGenerate", "Jet OLEDB:One BLOB per Page", "Jet OLEDB:Compressed UNICODE Strings",
    "Jet OLEDB:Allow Zero Length", "Jet OLEDB:Hyperlink" };
static const int COL_PTYPES[] = { 11, 12, 8, 11, 11, 3, 3, 8, 8, 11, 11, 11, 11, 11, 11 };

static int tab_hook(vbobj o, const char *name, vbvar *v, int set)
{
    xtab *t = (xtab *)vb_oid(o);
    struct { const char *n; char **s; int *b; } m[] = {
        { "Jet OLEDB:Table Validation Text", &t->vtext, 0 }, { "Jet OLEDB:Table Validation Rule", &t->vrule, 0 },
        { "Jet OLEDB:Cache Link Name/Password", 0, &t->cache }, { "Jet OLEDB:Remote Table Name", &t->remote, 0 },
        { "Jet OLEDB:Link Provider String", &t->link_prov, 0 }, { "Jet OLEDB:Link Datasource", &t->link_ds, 0 },
        { "Jet OLEDB:Exclusive Link", 0, &t->excl }, { "Jet OLEDB:Create Link", 0, &t->create_link },
        { "Jet OLEDB:Table Hidden In Access", 0, &t->hidden } };
    for (size_t i = 0; i < sizeof m / sizeof m[0]; i++) {
        if (strcasecmp(name, m[i].n)) continue;
        if (!set) { *v = m[i].s ? vstr(*m[i].s) : vb_v_bool(*m[i].b ? -1 : 0); return 0; }
        if (t->ctx && strcmp(t->type, "TABLE") && strcmp(t->type, "LINK")) { raise(3219, "ADOX.Table", MSG_XCONTEXT); return -1; }
        if (t->ctx && m[i].s && (m[i].s == &t->vrule || m[i].s == &t->vtext)) {
            vbobj td = dao_tabledef(t->ctx, t->name);
            if (xfailed(t->ctx) || !td) return -1;
            vb_late_o(td, m[i].s == &t->vrule ? "validationrule" : "validationtext", VBM_LET, 1, v);
            if (xfailed(t->ctx)) return -1;
        }
        if (m[i].s) setstr(m[i].s, vb_stoutf8(vb_v2s(*v))); else *m[i].b = v_bool(*v);
        return 0;
    }
    if (!set) *v = vb_v_bool(0);                /* Temporary Table */
    return 0;
}
static const char *const TAB_PROPS[] = { "Temporary Table", "Jet OLEDB:Table Validation Text", "Jet OLEDB:Table Validation Rule",
    "Jet OLEDB:Cache Link Name/Password", "Jet OLEDB:Remote Table Name", "Jet OLEDB:Link Provider String",
    "Jet OLEDB:Link Datasource", "Jet OLEDB:Exclusive Link", "Jet OLEDB:Create Link", "Jet OLEDB:Table Hidden In Access" };
static const int TAB_PTYPES[] = { 11, 8, 8, 11, 8, 8, 8, 11, 11, 11 };

static int idx_hook(vbobj o, const char *name, vbvar *v, int set)
{
    xidx *x = (xidx *)vb_oid(o);
    if (set) {
        if (x->ctx) { raise(3219, "ADOX.Index", MSG_XCONTEXT); return -1; }
        if (!strcasecmp(name, "Primary Key")) x->pk = v_bool(*v);
        else if (!strcasecmp(name, "Unique")) x->unique = v_bool(*v);
        else if (!strcasecmp(name, "NULL Keys")) x->nulls = vb_v2l(*v);
        else if (!strcasecmp(name, "Clustered")) x->clustered = v_bool(*v);
        return 0;
    }
    if (!strcasecmp(name, "Auto-Update")) *v = vb_v_bool(-1);
    else if (!strcasecmp(name, "Clustered")) *v = vb_v_bool(x->clustered ? -1 : 0);
    else if (!strcasecmp(name, "Fill Factor")) *v = vb_v_l(100);
    else if (!strcasecmp(name, "Initial Size")) *v = vb_v_l(4096);
    else if (!strcasecmp(name, "NULL Collation")) *v = vb_v_l(4);
    else if (!strcasecmp(name, "NULL Keys")) *v = vb_v_l(x->nulls);
    else if (!strcasecmp(name, "Primary Key")) *v = vb_v_bool(x->pk ? -1 : 0);
    else if (!strcasecmp(name, "Index Type")) *v = vb_v_l(1);
    else if (!strcasecmp(name, "Unique")) *v = vb_v_bool(x->unique || x->pk ? -1 : 0);
    else *v = vb_v_bool(0);                     /* Sort Bookmarks, Temporary Index */
    return 0;
}
static const char *const IDX_PROPS[] = { "Auto-Update", "Clustered", "Fill Factor", "Initial Size", "NULL Collation",
    "NULL Keys", "Primary Key", "Sort Bookmarks", "Index Type", "Unique", "Temporary Index" };
static const int IDX_PTYPES[] = { 11, 11, 3, 3, 3, 3, 11, 11, 3, 11, 11 };

/* .Properties / .Properties(x) of an object of ADOX: the provider's (none before it knows its catalog) */
static vbvar xprops(vbobj o, int with, const char *const *names, const int *types, int n,
                    int (*hook)(vbobj, const char *, vbvar *, int), vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    alist *l = alist_new(L_PROPS);
    if (with) for (int i = 0; i < n; i++) xprop_add(l, o, names[i], types[i], hook);
    vbvar r;
    if (argc == 0 || (is_set(kind) && argc == 1)) r = retobj((vbobj)l);
    else { int f2; r = alist_member((vbobj)l, "item", kind, argc, argv, &f2); }
    vb_orelease((vbobj)l);
    return r;
}

/* ---------------------------------------------------------------- Catalog */
static void cat_set_conn(xcat *c, vbobj cn)
{
    xl_clear(&c->tables); xl_clear(&c->views); xl_clear(&c->procs);
    c->tl = c->vl = c->pl = 0;
    if (c->ctx) vb_orelease(c->ctx);
    c->ctx = cn ? ctx_new(cn) : 0;
}
/* a connection string: a new Connection opened with it (Let ActiveConnection, Create) */
static vbobj open_conn(const char *cs)
{
    acn *n = (acn *)vb_onew(&vb_cls_ado_connection);
    vb_oaddref((vbobj)n);
    free(n->cs); n->cs = strdup(cs);
    if (cn_open(n)) { vb_orelease((vbobj)n); return 0; }
    return (vbobj)n;
}
static vbvar cat_create(xcat *c, vbvar csv)
{
    char *cs = vdup(csv);
    char *path = cs_get(cs, "Data Source");
    if (!path) { free(cs); raise(3001, "ADOX.Catalog", MSG_ARGS); return vb_v_empty(); }
    char *eng = cs_get(cs, "Jet OLEDB:Engine Type"), *pw = cs_get(cs, "Jet OLEDB:Database Password"), *lc = cs_get(cs, "Locale Identifier");
    int jet3 = eng && atoi(eng) > 0 && atoi(eng) < 5;
    char *sys = cs_get(cs, "Jet OLEDB:Create System Database");
    if (sys && (!strcasecmp(sys, "True") || !strcmp(sys, "-1") || !strcmp(sys, "1") || !strcasecmp(sys, "Yes"))) {
        /* Phase 52: a new workgroup information file - always of Jet 4 (Engine Type 4 too); Jet 2.x and older refused
         * (VB6 oracle DEV-52 mdw) */
        free(sys);
        int et = eng ? atoi(eng) : 0;
        char msg[400];
        int e = 0;
        if (et >= 1 && et <= 3) { e = 3219; snprintf(msg, sizeof msg, "Cannot open a database created with a previous version of your application."); }
        else e = sec_mdw_create(path, pw && *pw ? pw : 0, msg, sizeof msg);
        free(eng); free(pw); free(lc); free(path);
        if (e) {
            provider_raise(0, e == 3204 ? -2147217897 : -2147467259, e, msg);
            free(cs);
            return vb_v_empty();
        }
        vbobj cn = open_conn(cs);
        free(cs);
        if (!cn) return vb_v_empty();
        cat_set_conn(c, cn);
        vb_orelease(cn);
        return retobj(c->ctx ? ((xctx *)c->ctx)->cn : 0);
    }
    free(sys);
    char locale[160];
    int lcid = lc ? atoi(lc) : 0x409;
    snprintf(locale, sizeof locale, ";LANGID=0x%04X;CP=1252;COUNTRY=0%s%s", lcid ? lcid : 0x409, pw && *pw ? ";pwd=" : "", pw && *pw ? pw : "");
    vbvar a[3] = { vstr(path), vstr(locale), vb_v_l(jet3 ? 32 : 64) };   /* dbVersion30 / dbVersion40 */
    vbvar d = vb_dao_engine_member("createdatabase", VBM_METHOD, 3, a);
    free(eng); free(pw); free(lc); free(path);
    if (vb_errpend) {
        int jet = vb_err_number_pending();
        char *msg = strdup(vb_err_text_pending());
        vb_err_clear_pending();
        provider_raise(0, jet == 3204 ? -2147217897 : hr_of(jet, 0), jet, msg);
        free(msg); free(cs);
        return vb_v_empty();
    }
    if (d.vt == VT_DISPATCH && d.u.o) vb_late_o(d.u.o, "close", VBM_METHOD, 0, 0);
    vbobj cn = open_conn(cs);
    free(cs);
    if (!cn) return vb_v_empty();
    cat_set_conn(c, cn);
    vb_orelease(cn);
    return retobj(c->ctx ? ((xctx *)c->ctx)->cn : 0);
}
static vbvar cat_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xcat *c = (xcat *)vb_oid(o);
    int set = is_set(kind);
    *found = 1;
    if (!strcmp(name, "activeconnection")) {
        if (!set) return retobj(c->ctx ? ((xctx *)c->ctx)->cn : 0);
        vbvar v = argv[argc - 1];
        if (v.vt == VT_DISPATCH) {             /* a Connection (Set, or Let with one) */
            vbobj cn = v.u.o ? vb_oid(v.u.o) : 0;
            if (cn && cn->cls != &vb_cls_ado_connection) { raise(3001, "ADOX.Catalog", MSG_ARGS); return vb_v_empty(); }
            if (cn && !ACN(cn)->state) { raise(3709, "ADOX.Catalog", MSG_NOCONN); return vb_v_empty(); }
            cat_set_conn(c, cn);
            return vb_v_empty();
        }
        if (v.vt == VT_EMPTY || v.vt == VT_NULL) { cat_set_conn(c, 0); return vb_v_empty(); }
        char *cs = vdup(v);
        vbobj cn = open_conn(cs);
        free(cs);
        if (!cn) return vb_v_empty();
        cat_set_conn(c, cn);
        vb_orelease(cn);
        return vb_v_empty();
    }
    if (!strcmp(name, "tables") || !strcmp(name, "")) {
        if (argc == 0) return xcoll_new(K_TABLES, o);
        vbvar t = xcoll_new(K_TABLES, o);
        return vb_late(t, "item", kind, argc, argv);
    }
    if (!strcmp(name, "views") || !strcmp(name, "procedures")) {
        int k = name[0] == 'v' ? K_VIEWS : K_PROCS;
        if (argc == 0) return xcoll_new(k, o);
        vbvar t = xcoll_new(k, o);
        return vb_late(t, "item", kind, argc, argv);
    }
    if (!strcmp(name, "users") || !strcmp(name, "groups")) {
        if (!c->ctx || !ctx_open(c->ctx) || !secx_available()) { raise(3251, "Provider", MSG_NOTCAPABLE); return vb_v_empty(); }
        return secl_new(name[0] == 'u' ? 1 : 2, o, 0, kind, argc, argv);
    }
    if (!strcmp(name, "create")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        return cat_create(c, argv[0]);
    }
    if (!strcmp(name, "getobjectowner") || !strcmp(name, "setobjectowner")) {
        char cwd[2048] = "", msg[2300];
        if (!getcwd(cwd, sizeof cwd)) strcpy(cwd, ".");
#ifdef _WIN32
        snprintf(msg, sizeof msg, "Could not find file '%s\\system.mdb'.", cwd);
#else
        snprintf(msg, sizeof msg, "Could not find file '%s/system.mdb'.", cwd);
#endif
        provider_raise(c->ctx ? ctx_cn(c->ctx) : 0, -2147467259, 3044, msg);
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Table */
static void tab_set_pcat(xtab *t, vbobj cat)
{
    if (cat) vb_oaddref(cat);
    if (t->pcat) vb_orelease(t->pcat);
    t->pcat = cat;
    for (int i = 0; i < t->cols.n; i++) {          /* its columns know the provider now */
        xcol *c = (xcol *)t->cols.it[i];
        if (cat) vb_oaddref(cat);
        if (c->pcat) vb_orelease(c->pcat);
        c->pcat = cat;
    }
}
static vbvar tab_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xtab *t = (xtab *)vb_oid(o);
    int set = is_set(kind);
    *found = 1;
    if (!strcmp(name, "name") || !strcmp(name, "")) {
        if (!set) return vstr(t->name);
        char *nn = vdup(argv[argc - 1]);
        if (t->ctx) {
            vbobj td = dao_tabledef(t->ctx, t->name);
            if (!xfailed(t->ctx) && td) vb_late_o(td, "name", VBM_LET, 1, &argv[argc - 1]);
            if (xfailed(t->ctx)) { free(nn); return vb_v_empty(); }
            for (int i = 0; i < t->cols.n; i++) { xcol *c = (xcol *)t->cols.it[i]; setstr(&c->table, nn); }
        }
        free(t->name); t->name = nn;
        return vb_v_empty();
    }
    if (!strcmp(name, "type")) return vstr(t->type);
    if (!strcmp(name, "columns") || !strcmp(name, "indexes") || !strcmp(name, "keys")) {
        int k = name[0] == 'c' ? K_COLUMNS : name[0] == 'i' ? K_INDEXES : K_KEYS;
        if (argc == 0) return xcoll_new(k, o);
        vbvar l = xcoll_new(k, o);
        return vb_late(l, "item", kind, argc, argv);
    }
    if (!strcmp(name, "properties"))
        return xprops(o, t->pcat || t->ctx, TAB_PROPS, TAB_PTYPES, 10, tab_hook, kind, argc, argv);
    if (!strcmp(name, "datecreated")) return t->ctx ? vb_v_date(t->created) : vb_v_null();
    if (!strcmp(name, "datemodified")) return t->ctx ? vb_v_date(t->modified) : vb_v_null();
    if (!strcmp(name, "parentcatalog")) {
        if (set) {
            vbvar v = argv[argc - 1];
            vbobj cat = v.vt == VT_DISPATCH && v.u.o ? vb_oid(v.u.o) : 0;
            if (cat && cat->cls != &vb_cls_adox_catalog) { raise(3001, "ADOX.Table", MSG_ARGS); return vb_v_empty(); }
            tab_set_pcat(t, cat);
            return vb_v_empty();
        }
        if (!t->pcat) { raise(3420, "ADOX.Table", MSG_NOTVALID); return vb_v_empty(); }
        return retobj(t->pcat);
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Column */
static vbvar col_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xcol *c = (xcol *)vb_oid(o);
    int set = is_set(kind);
    *found = 1;
    if (set && c->ctx && strcmp(name, "name") && strcmp(name, "") && strcmp(name, "parentcatalog")) {
        raise(3219, "ADOX.Column", MSG_XCONTEXT);       /* the type, the size ... of a column of the database */
        return vb_v_empty();
    }
    vbvar v = set ? argv[argc - 1] : vb_v_empty();
    if (!strcmp(name, "name") || !strcmp(name, "")) {
        if (!set) return vstr(c->name);
        if (c->ctx && c->table) {
            vbobj td = dao_tabledef(c->ctx, c->table);
            if (!xfailed(c->ctx) && td) { vbvar f = dao_field(td, c->name); if (!xfailed(c->ctx)) vb_late(f, "name", VBM_LET, 1, &v); }
            if (xfailed(c->ctx)) return vb_v_empty();
        }
        setstr(&c->name, vb_stoutf8(vb_v2s(v)));
        return vb_v_empty();
    }
    if (!strcmp(name, "type")) { if (set) c->type = vb_v2l(v); else return vb_v_l(c->type); return vb_v_empty(); }
    if (!strcmp(name, "definedsize")) { if (set) c->size = vb_v2l(v); else return vb_v_l(c->size); return vb_v_empty(); }
    if (!strcmp(name, "attributes")) { if (set) c->attrs = vb_v2l(v); else return vb_v_l(c->attrs); return vb_v_empty(); }
    if (!strcmp(name, "precision")) { if (set) c->prec = vb_v2l(v); else return vb_v_l(c->prec); return vb_v_empty(); }
    if (!strcmp(name, "numericscale")) { if (set) c->scale = vb_v2l(v); else return vb_v_byte((vb_u8)c->scale); return vb_v_empty(); }
    if (!strcmp(name, "sortorder")) { if (set) c->sortorder = vb_v2l(v); else return vb_v_l(c->sortorder); return vb_v_empty(); }
    if (!strcmp(name, "relatedcolumn")) { if (set) setstr(&c->relcol, vb_stoutf8(vb_v2s(v))); else return vstr(c->relcol); return vb_v_empty(); }
    if (!strcmp(name, "properties"))
        return xprops(o, c->pcat || c->ctx, COL_PROPS, COL_PTYPES, 15, col_hook, kind, argc, argv);
    if (!strcmp(name, "parentcatalog")) {
        if (set) {
            vbobj cat = v.vt == VT_DISPATCH && v.u.o ? vb_oid(v.u.o) : 0;
            if (cat && cat->cls != &vb_cls_adox_catalog) { raise(3001, "ADOX.Column", MSG_ARGS); return vb_v_empty(); }
            if (cat) vb_oaddref(cat);
            if (c->pcat) vb_orelease(c->pcat);
            c->pcat = cat;
            return vb_v_empty();
        }
        if (!c->pcat) { raise(3420, "ADOX.Column", MSG_NOTVALID); return vb_v_empty(); }
        return retobj(c->pcat);
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Index, Key */
static vbvar idx_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xidx *x = (xidx *)vb_oid(o);
    int set = is_set(kind);
    *found = 1;
    if (set && x->ctx) { raise(3219, "ADOX.Index", MSG_XCONTEXT); return vb_v_empty(); }
    vbvar v = set ? argv[argc - 1] : vb_v_empty();
    if (!strcmp(name, "name") || !strcmp(name, "")) { if (set) setstr(&x->name, vb_stoutf8(vb_v2s(v))); else return vstr(x->name); return vb_v_empty(); }
    if (!strcmp(name, "primarykey")) { if (set) x->pk = v_bool(v); else return vb_v_bool(x->pk ? -1 : 0); return vb_v_empty(); }
    if (!strcmp(name, "unique")) { if (set) x->unique = v_bool(v); else return vb_v_bool(x->unique || x->pk ? -1 : 0); return vb_v_empty(); }
    if (!strcmp(name, "clustered")) { if (set) x->clustered = v_bool(v); else return vb_v_bool(x->clustered ? -1 : 0); return vb_v_empty(); }
    if (!strcmp(name, "indexnulls")) { if (set) x->nulls = vb_v2l(v); else return vb_v_l(x->nulls); return vb_v_empty(); }
    if (!strcmp(name, "columns")) {
        if (argc == 0) return xcoll_new(K_IXCOLS, o);
        vbvar l = xcoll_new(K_IXCOLS, o);
        return vb_late(l, "item", kind, argc, argv);
    }
    if (!strcmp(name, "properties")) return xprops(o, 1, IDX_PROPS, IDX_PTYPES, 11, idx_hook, kind, argc, argv);
    *found = 0;
    return vb_v_empty();
}
static vbvar key_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xkey *k = (xkey *)vb_oid(o);
    int set = is_set(kind);
    *found = 1;
    if (set && (k->ctx || k->inlist)) { raise(3219, "ADOX.Key", MSG_XCONTEXT); return vb_v_empty(); }
    vbvar v = set ? argv[argc - 1] : vb_v_empty();
    if (!strcmp(name, "name") || !strcmp(name, "")) { if (set) setstr(&k->name, vb_stoutf8(vb_v2s(v))); else return vstr(k->name); return vb_v_empty(); }
    if (!strcmp(name, "type")) { if (set) k->type = vb_v2l(v); else return vb_v_l(k->type); return vb_v_empty(); }
    if (!strcmp(name, "relatedtable")) { if (set) setstr(&k->reltable, vb_stoutf8(vb_v2s(v))); else return vstr(k->reltable); return vb_v_empty(); }
    if (!strcmp(name, "updaterule")) { if (set) k->upd = vb_v2l(v); else return vb_v_l(k->upd); return vb_v_empty(); }
    if (!strcmp(name, "deleterule")) { if (set) k->del = vb_v2l(v); else return vb_v_l(k->del); return vb_v_empty(); }
    if (!strcmp(name, "columns")) {
        if (argc == 0) return xcoll_new(K_KEYCOLS, o);
        vbvar l = xcoll_new(K_KEYCOLS, o);
        return vb_late(l, "item", kind, argc, argv);
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- View, Procedure */
static int ado_param_type(int dao, int *size)
{
    switch (dao) {
    case dbBoolean: *size = 2; return adBoolean;
    case dbByte: *size = 1; return adUnsignedTinyInt;
    case dbInteger: *size = 2; return adSmallInt;
    case dbLong: *size = 4; return adInteger;
    case dbCurrency: *size = 8; return adCurrency;
    case dbSingle: *size = 4; return adSingle;
    case dbDouble: *size = 8; return adDouble;
    case dbDate: *size = 8; return adDate;
    case dbGUID: *size = 16; return adGUID;
    case dbMemo: *size = 0; return adLongVarWChar;
    case dbBinary: case dbLongBinary: *size = 0; return adLongVarBinary;
    case dbDecimal: *size = 19; return adNumeric;
    default: *size = 255; return adVarWChar;
    }
}
static vbvar view_command(xview *v)
{
    acmd *cmd = (acmd *)vb_onew(&vb_cls_ado_command);
    free(cmd->text); cmd->text = strdup(v->sql);
    acn *cn = ctx_cn(v->ctx);
    if (cn) { cmd->cn = (vbobj)cn; vb_oaddref((vbobj)cn); }
    if (ctx_open(v->ctx)) {                      /* its parameters, as Jet gives them */
        dqd *q = querydef_new(ctx_dbo(v->ctx), v->name, v->sql);
        querydef_parse_params(q);
        for (int i = 0; i < q->params->n; i++) {
            dpar *s = (dpar *)vb_oid(q->params->items[i]);
            apar *p = (apar *)vb_onew(&vb_cls_ado_parameter);
            free(p->name); p->name = strdup(s->name);
            p->type = ado_param_type(s->type, &p->size);
            p->dir = 1;
            alist_add(cmd->params, (vbobj)p);
        }
        vb_orelease((vbobj)q);
    }
    return retobj((vbobj)cmd);
}
static vbvar view_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xview *v = (xview *)vb_oid(o);
    const char *src = v->proc ? "ADOX.Procedure" : "ADOX.View";
    *found = 1;
    if (!strcmp(name, "name") || !strcmp(name, "")) { if (is_set(kind)) { raise(3219, src, MSG_XCONTEXT); return vb_v_empty(); } return vstr(v->name); }
    if (!strcmp(name, "datecreated")) return vb_v_date(v->created);
    if (!strcmp(name, "datemodified")) return vb_v_date(v->modified);
    if (!strcmp(name, "command")) {
        if (!is_set(kind)) return view_command(v);
        vbvar c = argv[argc - 1];
        vbobj co = c.vt == VT_DISPATCH && c.u.o ? vb_oid(c.u.o) : 0;
        if (!co || co->cls != &vb_cls_ado_command) { raise(3001, src, MSG_ARGS); return vb_v_empty(); }
        if (need_ctx(v->ctx, src)) return vb_v_empty();
        vbvar n = vstr(v->name);
        vbvar q = vb_late_o(ctx_dbo(v->ctx), "querydefs", VBM_GET, 1, &n);
        if (!xfailed(v->ctx)) { vbvar s = vstr(((acmd *)co)->text); vb_late(q, "sql", VBM_LET, 1, &s); }
        if (xfailed(v->ctx)) return vb_v_empty();
        vbvar s2 = vb_late(q, "sql", VBM_GET, 0, 0);
        free(v->sql); v->sql = vdup(s2);
        return vb_v_empty();
    }
    if (!strcmp(name, "properties")) return xprops(o, 0, 0, 0, 0, 0, kind, argc, argv);
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the collections */
static const char *xname_of(vbobj o)
{
    o = vb_oid(o);
    if (o->cls == &vb_cls_adox_table) return ((xtab *)o)->name;
    if (o->cls == &vb_cls_adox_column) return ((xcol *)o)->name;
    if (o->cls == &vb_cls_adox_index) return ((xidx *)o)->name;
    if (o->cls == &vb_cls_adox_key) return ((xkey *)o)->name;
    return ((xview *)o)->name;
}
/* the items of a collection, read from the database the first time; 0: none (no open connection) */
static xlist *xc_list(xcoll *c)
{
    vbobj o = vb_oid(c->owner);
    switch (c->kind) {
    case K_TABLES: case K_VIEWS: case K_PROCS: {
        xcat *x = (xcat *)o;
        if (!ctx_open(x->ctx)) return 0;
        if (c->kind == K_TABLES) { if (!x->tl) load_tables(x); return &x->tables; }
        if (c->kind == K_VIEWS) { if (!x->vl) load_queries(x, 0); return &x->views; }
        if (!x->pl) load_queries(x, 1);
        return &x->procs;
    }
    case K_COLUMNS: case K_INDEXES: case K_KEYS: {
        xtab *t = (xtab *)o;
        if (t->ctx && !ctx_open(t->ctx)) return 0;
        if (c->kind == K_COLUMNS) { if (!t->cl) load_cols(t); return &t->cols; }
        if (c->kind == K_INDEXES) { if (!t->il) load_idx(t); return &t->idx; }
        if (!t->kl) load_keys(t);
        return &t->keys;
    }
    case K_IXCOLS: return &((xidx *)o)->cols;
    default: return &((xkey *)o)->cols;
    }
}
static int xc_index(xcoll *c, xlist *l, vbvar key)
{
    vbvar k = vb_v_letval(key);
    if (!l) return -1;
    if (k.vt == VT_BSTR) {
        const char *nm = vb_stoutf8(k.u.s);
        for (int i = 0; i < l->n; i++) if (!strcasecmp(xname_of(l->it[i]), nm)) return i;
        return -1;
    }
    (void)c;
    vb_i32 i = vb_v2l(k);
    return i >= 0 && i < l->n ? i : -1;
}
static vb_i32 xc_each_count(vbobj o) { xlist *l = xc_list((xcoll *)vb_oid(o)); return l ? l->n : 0; }
static vbvar xc_each_item(vbobj o, vb_i32 i)
{
    xlist *l = xc_list((xcoll *)vb_oid(o));
    return l && i >= 0 && i < l->n ? retobj(l->it[i]) : vb_v_empty();
}
/* Columns.Append "Name" / Indexes.Append "Name", Columns: the names of an array or one name */
static void add_named_cols(xlist *l, vbvar names)
{
    if (names.vt & VT_ARRAY) {
        vbarr *a = vb_v_arrptr(names);
        for (int i = a->lb[0]; i <= a->ub[0]; i++) {
            vbvar x = *(vbvar *)vb_aelem1(a, i);
            vbobj c = xcol_named(vb_stoutf8(vb_v2s(x)), 1, "");
            xl_add(l, c);
        }
        return;
    }
    vbobj c = xcol_named(vb_stoutf8(vb_v2s(names)), 1, "");
    xl_add(l, c);
}
static vbobj arg_obj(vbvar v, const vb_class *cls)
{
    if (v.vt != VT_DISPATCH || !v.u.o) return 0;
    vbobj o = vb_oid(v.u.o);
    return o->cls == cls ? o : 0;
}
static vbvar xc_append(xcoll *c, vb_i32 argc, vbvar *argv)
{
    const char *src = xsrc(c->kind);
    vbobj o = vb_oid(c->owner);
    if (argc < 1) { vb_raise(450); return vb_v_empty(); }
    vbvar a0 = argv[0];
    switch (c->kind) {
    case K_TABLES: {
        xtab *t = (xtab *)arg_obj(a0, &vb_cls_adox_table);
        if (!t) { raise(3001, src, MSG_ARGS); return vb_v_empty(); }
        tab_append((xcat *)o, t);
        return vb_v_empty();
    }
    case K_COLUMNS: case K_IXCOLS: case K_KEYCOLS: {
        xcol *col = (xcol *)arg_obj(a0, &vb_cls_adox_column);
        if (!col && vb_isobject(a0)) { raise(3001, src, MSG_ARGS); return vb_v_empty(); }
        if (c->kind != K_COLUMNS && ((c->kind == K_IXCOLS ? ((xidx *)o)->ctx : ((xkey *)o)->ctx) != 0)) {
            raise(3219, src, MSG_XCONTEXT); return vb_v_empty();
        }
        vbobj made = 0;
        if (!col) {
            col = (xcol *)xcol_named(vb_stoutf8(vb_v2s(a0)), 1, "");
            made = (vbobj)col;
            if (!missing(argc, argv, 1)) col->type = vb_v2l(argv[1]);
            if (!missing(argc, argv, 2)) col->size = vb_v2l(argv[2]);
        }
        if (c->kind == K_COLUMNS && !*col->name) { raise(3001, src, MSG_ARGS); return vb_v_empty(); }   /* (d_adox) */
        xlist *l = xc_list(c);
        if (c->kind == K_COLUMNS) {
            xtab *t = (xtab *)o;
            if (t->pcat && !col->pcat) { col->pcat = t->pcat; vb_oaddref(t->pcat); }
            if (t->ctx && t->pending) {          /* a table without columns: made now */
                xl_add(&t->cols, (vbobj)col);
                vbobj ctx = t->ctx;
                vb_oaddref(ctx);
                int bad = tab_create(ctx, t);
                vb_orelease(ctx);
                if (bad) { xl_del(&t->cols, t->cols.n - 1); return vb_v_empty(); }
                pend_drop(t);
                return vb_v_empty();
            }
            if (t->ctx) {
                if (!l) { raise(3709, src, MSG_NOCONN); return vb_v_empty(); }
                if (col_append_live(t, col)) return vb_v_empty();
            }
        }
        if (l) xl_add(l, (vbobj)col);
        (void)made;
        return vb_v_empty();
    }
    case K_INDEXES: {
        xtab *t = (xtab *)o;
        xidx *x = (xidx *)arg_obj(a0, &vb_cls_adox_index);
        if (!x && vb_isobject(a0)) { raise(3001, src, MSG_ARGS); return vb_v_empty(); }
        if (!x) { x = (xidx *)vb_onew(&vb_cls_adox_index); setstr(&x->name, vb_stoutf8(vb_v2s(a0))); }
        if (!missing(argc, argv, 1)) add_named_cols(&x->cols, argv[1]);
        xlist *l = xc_list(c);
        if (t->ctx && !t->pending) {
            if (!l) { raise(3709, src, MSG_NOCONN); return vb_v_empty(); }
            if (idx_append_live(t, x)) return vb_v_empty();
        }
        x->inlist = 1;
        if (l) xl_add(l, (vbobj)x);
        return vb_v_empty();
    }
    case K_KEYS: {
        xtab *t = (xtab *)o;
        xkey *k = (xkey *)arg_obj(a0, &vb_cls_adox_key);
        if (!k && vb_isobject(a0)) { raise(3001, src, MSG_ARGS); return vb_v_empty(); }
        if (!k) {
            k = (xkey *)vb_onew(&vb_cls_adox_key);
            setstr(&k->name, vb_stoutf8(vb_v2s(a0)));
            if (!missing(argc, argv, 1)) k->type = vb_v2l(argv[1]);
            if (!missing(argc, argv, 2)) add_named_cols(&k->cols, argv[2]);
            if (!missing(argc, argv, 3)) setstr(&k->reltable, vb_stoutf8(vb_v2s(argv[3])));
            if (!missing(argc, argv, 4)) {                 /* RelatedColumn: of each column, in order */
                vbvar rc = argv[4];
                for (int i = 0; i < k->cols.n; i++) {
                    xcol *kc = (xcol *)k->cols.it[i];
                    if (rc.vt & VT_ARRAY) {
                        vbarr *a = vb_v_arrptr(rc);
                        if (a->lb[0] + i <= a->ub[0]) setstr(&kc->relcol, vb_stoutf8(vb_v2s(*(vbvar *)vb_aelem1(a, a->lb[0] + i))));
                    } else if (i == 0) setstr(&kc->relcol, vb_stoutf8(vb_v2s(rc)));
                }
            }
        }
        xlist *l = xc_list(c);
        if (t->ctx && !t->pending) {
            if (!l) { raise(3709, src, MSG_NOCONN); return vb_v_empty(); }
            if (key_append_live(t, k)) return vb_v_empty();
        }
        k->inlist = 1;
        if (l) xl_add(l, (vbobj)k);
        return vb_v_empty();
    }
    default: {                                  /* Views, Procedures: Append Name, Command */
        xcat *x = (xcat *)o;
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        vbobj co = arg_obj(argv[1], &vb_cls_ado_command);
        if (!co) { raise(3001, src, MSG_ARGS); return vb_v_empty(); }
        if (need_ctx(x->ctx, src)) return vb_v_empty();
        vbvar a[2] = { vb_v_s(vb_v2s(a0)), vstr(((acmd *)co)->text) };
        vbvar q = vb_late_o(ctx_dbo(x->ctx), "createquerydef", VBM_METHOD, 2, a);
        if (xfailed(x->ctx)) return vb_v_empty();
        xlist *l = xc_list(c);
        if (l) {
            xview *v = (xview *)vb_onew(c->kind == K_PROCS ? &vb_cls_adox_procedure : &vb_cls_adox_view);
            v->name = vdup(a0);
            vbvar s = vb_late(q, "sql", VBM_GET, 0, 0);
            v->sql = vb_errpend ? strdup(((acmd *)co)->text) : vdup(s);
            vb_err_clear_pending();
            v->proc = c->kind == K_PROCS;
            v->created = v->modified = vb_now();
            v->ctx = x->ctx; vb_oaddref(x->ctx);
            xl_add(l, (vbobj)v);
        }
        return vb_v_empty();
    }
    }
}
/* a View deleted: from the other list that has it too (Tables, Views), when that list was read */
static void drop_named(xlist *l, const char *name)
{
    for (int i = 0; i < l->n; i++) if (!strcasecmp(xname_of(l->it[i]), name)) { xl_del(l, i); return; }
}
static vbvar xc_delete(xcoll *c, vb_i32 argc, vbvar *argv)
{
    const char *src = xsrc(c->kind);
    vbobj o = vb_oid(c->owner);
    if (argc < 1) { vb_raise(450); return vb_v_empty(); }
    xlist *l = xc_list(c);
    int i = xc_index(c, l, argv[0]);
    if (i < 0) { raise(3265, src, MSG_NOTFOUND); return vb_v_empty(); }
    vbobj it = l->it[i];
    vbvar nm = vstr(xname_of(it));
    switch (c->kind) {
    case K_TABLES: {
        xcat *x = (xcat *)o;
        xtab *t = (xtab *)it;
        if (t->pending) { pend_drop(t); break; }
        xdao_call(ctx_dbo(x->ctx), !strcmp(t->type, "VIEW") ? "querydefs" : "tabledefs", "delete", nm);
        if (xfailed(x->ctx)) return vb_v_empty();
        if (!strcmp(t->type, "VIEW")) drop_named(&x->views, t->name);
        break;
    }
    case K_VIEWS: case K_PROCS: {
        xcat *x = (xcat *)o;
        xdao_call(ctx_dbo(x->ctx), "querydefs", "delete", nm);
        if (xfailed(x->ctx)) return vb_v_empty();
        if (c->kind == K_VIEWS) drop_named(&x->tables, xname_of(it));
        break;
    }
    case K_COLUMNS: case K_INDEXES: case K_KEYS: {
        xtab *t = (xtab *)o;
        if (!t->ctx) break;
        if (c->kind == K_KEYS && ((xkey *)it)->type == adKeyForeign) xdao_call(ctx_dbo(t->ctx), "relations", "delete", nm);
        else {
            vbobj td = dao_tabledef(t->ctx, t->name);
            if (!xfailed(t->ctx) && td) xdao_call(td, c->kind == K_COLUMNS ? "fields" : "indexes", "delete", nm);
        }
        if (xfailed(t->ctx)) return vb_v_empty();
        if (c->kind != K_COLUMNS) t->il = t->kl = 0;    /* an index is a key too */
        break;
    }
    default:
        if ((c->kind == K_IXCOLS ? ((xidx *)o)->ctx : ((xkey *)o)->ctx) != 0) { raise(3219, src, MSG_XCONTEXT); return vb_v_empty(); }
    }
    xl_del(l, i);                               /* (a list marked to be read again is read at its next use) */
    return vb_v_empty();
}
static vbvar xc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xcoll *c = (xcoll *)vb_oid(o);
    const char *src = xsrc(c->kind);
    *found = 1;
    if (!strcmp(name, "count")) { xlist *l = xc_list(c); return vb_v_l(l ? l->n : 0); }
    if (!strcmp(name, "item") || !strcmp(name, "")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        xlist *l = xc_list(c);
        int i = xc_index(c, l, argv[0]);
        if (i < 0) { raise(3265, src, MSG_NOTFOUND); return vb_v_empty(); }
        if (is_set(kind) || argc > 1)            /* Tables("x")("y") ...: the item's own default member */
            return vb_late(retobj(l->it[i]), "", kind, argc - 1, argv + 1);
        return retobj(l->it[i]);
    }
    if (!strcmp(name, "append")) return xc_append(c, argc, argv);
    if (!strcmp(name, "delete")) return xc_delete(c, argc, argv);
    if (!strcmp(name, "refresh")) {
        vbobj ow = vb_oid(c->owner);
        switch (c->kind) {
        case K_TABLES: ((xcat *)ow)->tl = 0; break;
        case K_VIEWS: ((xcat *)ow)->vl = 0; break;
        case K_PROCS: ((xcat *)ow)->pl = 0; break;
        case K_COLUMNS: if (((xtab *)ow)->ctx) ((xtab *)ow)->cl = 0; break;
        case K_INDEXES: if (((xtab *)ow)->ctx) ((xtab *)ow)->il = 0; break;
        case K_KEYS: if (((xtab *)ow)->ctx) ((xtab *)ow)->kl = 0; break;
        }
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Users, Groups (phase 39)
 * With a workgroup file (Jet OLEDB:System database, DBEngine.SystemDB) the accounts of daosec.inc (dao.c): Users and
 * Groups of the Catalog sorted by name, the users of a group in the order of the file, Append / Delete,
 * ChangePassword, GetPermissions / SetPermissions with the rights of ADOX (VB6 oracle tests/db/d_sec39). Without one,
 * the errors of Jet without a system database (d_adox). */
typedef struct xsec { vbobjh h; char *name; vbobj cat; } xsec;     /* cat: the Catalog (counted), 0 a new one */
typedef struct xsecl { vbobjh h; int kind; vbobj cat; char *owner; } xsecl;   /* 1 Users, 2 Groups, 3 a user's Groups, 4 a group's Users */
extern const vb_class vb_cls_adox_users, vb_cls_adox_groups;
static void sec_init(vbobj o) { ((xsec *)o)->name = strdup(""); }
static void sec_clear(vbobj o) { xsec *s = (xsec *)o; free(s->name); if (s->cat) vb_orelease(s->cat); }
static void secl_clear(vbobj o) { xsecl *l = (xsecl *)o; free(l->owner); if (l->cat) vb_orelease(l->cat); }
static int secl_group(xsecl *l) { return l->kind == 2 || l->kind == 3; }
static const char *secl_src(xsecl *l) { return secl_group(l) ? "ADOX.Groups" : "ADOX.Users"; }
static acn *sec_cn(vbobj cat) { xcat *c = cat ? (xcat *)vb_oid(cat) : 0; return c && c->ctx ? ctx_cn(c->ctx) : 0; }
static ddb *sec_db(vbobj cat) { xcat *c = cat ? (xcat *)vb_oid(cat) : 0; return c && c->ctx && ctx_open(c->ctx) ? ctx_db(c->ctx) : 0; }
static vbvar secl_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
/* a Users / Groups collection; with arguments its Item (called directly: the arguments stay the caller's, whose
 * ByRef values the late call copies back) */
static vbvar secl_new(int kind, vbobj cat, const char *owner, vb_i32 ikind, vb_i32 argc, vbvar *argv)
{
    xsecl *l = (xsecl *)vb_onew(kind == 2 || kind == 3 ? &vb_cls_adox_groups : &vb_cls_adox_users);
    l->kind = kind; l->cat = cat; vb_oaddref(cat); l->owner = owner ? strdup(owner) : 0;
    if (!argc) return retobj((vbobj)l);
    vb_oaddref((vbobj)l);
    int f;
    vbvar r = secl_member((vbobj)l, "item", ikind, argc, argv, &f);
    vb_orelease((vbobj)l);
    return r;
}
static vbobj sec_obj(const char *name, int group, vbobj cat)
{
    xsec *s = (xsec *)vb_onew(group ? &vb_cls_adox_group : &vb_cls_adox_user);
    setstr(&s->name, name);
    if (cat) { s->cat = cat; vb_oaddref(cat); }
    return (vbobj)s;
}
static int secl_names(xsecl *l, char ***v)
{
    if (l->kind <= 2) {
        xcat *c = (xcat *)vb_oid(l->cat);
        if (c->secmark < 0) c->secmark = secx_mark();
        return secx_names(l->kind == 2, c->secmark, v);
    }
    return secx_members(l->owner, l->kind == 4, v);
}
static void names_free(char **v, int n) { for (int i = 0; i < n; i++) free(v[i]); free(v); }
static vb_i32 secl_count(vbobj o) { char **v; int n = secl_names((xsecl *)vb_oid(o), &v); names_free(v, n); return n; }
static vbvar secl_item_at(xsecl *l, int i)
{
    char **v; int n = secl_names(l, &v);
    vbvar r = vb_v_empty();
    if (i >= 0 && i < n) r = retobj(sec_obj(v[i], l->kind == 2 || l->kind == 3, l->cat));
    names_free(v, n);
    return r;
}
static vbvar secl_each(vbobj o, vb_i32 i) { return secl_item_at((xsecl *)vb_oid(o), i); }
static int secl_find(xsecl *l, vbvar key)
{
    char **v; int n = secl_names(l, &v), k = -1;
    vbvar kv = vb_v_letval(key);
    if (kv.vt == VT_BSTR) { const char *nm = vb_stoutf8(vb_v2s(kv)); for (int i = 0; i < n && k < 0; i++) if (!jet_strcasecmp8(v[i], nm)) k = i; }
    else { long i = vb_v2l(kv); if (i >= 0 && i < n) k = (int)i; }
    names_free(v, n);
    return k;
}
static const char *sec_arg_name(vbvar v, int *group_obj)
{
    v = vb_v_letval(v);
    if (v.vt == VT_DISPATCH && v.u.o) {
        vbobj o = vb_oid(v.u.o);
        if (o->cls == &vb_cls_adox_user || o->cls == &vb_cls_adox_group) { if (group_obj) *group_obj = o->cls == &vb_cls_adox_group; return ((xsec *)o)->name; }
    }
    return vb_stoutf8(vb_v2s(v));
}
static vbvar secl_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xsecl *l = (xsecl *)vb_oid(o);
    *found = 1;
    if (!strcmp(name, "count")) return vb_v_l(secl_count(o));
    if (!strcmp(name, "item") || !strcmp(name, "")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int i = secl_find(l, argv[0]);
        if (i < 0) { raise(3265, secl_src(l), MSG_NOTFOUND); return vb_v_empty(); }
        vbvar it = secl_item_at(l, i);
        if (is_set(kind) || argc > 1) return vb_late(it, "", kind, argc - 1, argv + 1);
        return it;
    }
    if (!strcmp(name, "refresh")) return vb_v_empty();
    if (!strcmp(name, "append")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *nm = strdup(sec_arg_name(argv[0], 0));
        int e = 0;
        if (l->kind <= 2) {
            char *pw = strdup(argc > 1 && !missing(argc, argv, 1) ? vb_stoutf8(vb_v2s(argv[1])) : "");
            e = secx_exists(nm, -1) ? 3390 : secx_add(nm, pw, l->kind == 2);
            free(pw);
        } else e = l->kind == 3 ? secx_member(l->owner, nm) : secx_member(nm, l->owner);
        if (e == 3390) provider_raise(sec_cn(l->cat), -2147467259, 3390, "Account name already exists.");
        else if (e == 3030) provider_raise(sec_cn(l->cat), -2147467259, 3030, "Not a valid account name.");   /* (the name: Jet's 3030) */
        else if (e) provider_raise(sec_cn(l->cat), -2147467259, e, "Cannot perform this operation.");
        free(nm);
        return vb_v_empty();
    }
    if (!strcmp(name, "delete")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int i = secl_find(l, argv[0]);
        if (i < 0) { raise(3265, secl_src(l), MSG_NOTFOUND); return vb_v_empty(); }
        if (l->kind <= 2) {
            char **v; int n = secl_names(l, &v);
            int e = secx_delete(v[i], l->kind == 2);
            names_free(v, n);
            if (e) provider_raise(sec_cn(l->cat), -2147467259, e, "Cannot perform this operation.");
        }
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}
static vbvar sec_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xsec *s = (xsec *)vb_oid(o);
    int grp = o->cls == &vb_cls_adox_group;
    *found = 1;
    if (!strcmp(name, "name") || !strcmp(name, "")) {
        if (is_set(kind)) { setstr(&s->name, vb_stoutf8(vb_v2s(argv[argc - 1]))); return vb_v_empty(); }
        return vstr(s->name);
    }
    if (!strcmp(name, "properties")) return xprops(o, 0, 0, 0, 0, 0, kind, argc, argv);
    if (!strcmp(name, "parentcatalog")) {
        if (is_set(kind)) return vb_v_empty();
        if (s->cat) return retobj(s->cat);
        raise(3420, grp ? "ADOX.Group" : "ADOX.User", MSG_NOTVALID);
        return vb_v_empty();
    }
    if (!s->cat) { raise(3251, "Provider", MSG_NOTCAPABLE); return vb_v_empty(); }
    if (!strcmp(name, "groups") && !grp) {
        return secl_new(3, s->cat, s->name, kind, argc, argv);
    }
    if (!strcmp(name, "users") && grp) {
        return secl_new(4, s->cat, s->name, kind, argc, argv);
    }
    if (!strcmp(name, "changepassword") && !grp) {
        int e = secx_password(s->name, argc > 0 ? vb_stoutf8(vb_v2s(argv[0])) : "", argc > 1 ? vb_stoutf8(vb_v2s(argv[1])) : "");
        if (e) provider_raise(sec_cn(s->cat), -2147217843, 3029, "Not a valid password.");
        return vb_v_empty();
    }
    if (!strcmp(name, "getpermissions") || !strcmp(name, "setpermissions")) {
        if (argc < (name[0] == 'g' ? 2 : 4)) { vb_raise(450); return vb_v_empty(); }
        vbvar ov = vb_v_letval(argv[0]);
        char *obj = ov.vt == VT_NULL || ov.vt == VT_EMPTY ? 0 : strdup(vb_stoutf8(vb_v2s(ov)));
        int type = (int)vb_v2l(argv[1]);
        ddb *d = sec_db(s->cat);
        vbvar r = vb_v_empty();
        if (name[0] == 'g') {
            int e = 0; long p = secx_getperm(d, obj, type, s->name, &e);
            if (e) provider_raise(sec_cn(s->cat), -2147217865, e, "The Microsoft Jet database engine cannot find the input table or query.");
            else r = vb_v_l(p);
        } else {
            int e = secx_setperm(d, obj, type, s->name, (int)vb_v2l(argv[2]), (uint32_t)vb_v2l(argv[3]));
            if (e) provider_raise(sec_cn(s->cat), -2147217865, e, "The Microsoft Jet database engine cannot find the input table or query.");
        }
        free(obj);
        return r;
    }
    raise(3251, "Provider", MSG_NOTCAPABLE);
    return vb_v_empty();
}

static void cat_init(vbobj o) { ((xcat *)o)->secmark = -1; }
#define XB(f) 0, 0, 0, f
static const vb_class vb_cls_adox_ctx = { "Connection", sizeof(xctx), 0, 0, ctx_clear, 0, 0, 0, XB(0) };
const vb_class vb_cls_adox_catalog = { "Catalog", sizeof(xcat), cat_init, 0, cat_clear, 0, 0, "tables", XB(cat_member) };
const vb_class vb_cls_adox_table = { "Table", sizeof(xtab), tab_init, 0, tab_clear, 0, 0, "name", XB(tab_member) };
const vb_class vb_cls_adox_column = { "Column", sizeof(xcol), col_init, 0, col_clear, 0, 0, "name", XB(col_member) };
const vb_class vb_cls_adox_index = { "Index", sizeof(xidx), idx_init, 0, idx_clear, 0, 0, "name", XB(idx_member) };
const vb_class vb_cls_adox_key = { "Key", sizeof(xkey), key_init, 0, key_clear, 0, 0, "name", XB(key_member) };
const vb_class vb_cls_adox_view = { "View", sizeof(xview), 0, 0, view_clear, 0, 0, "name", XB(view_member) };
const vb_class vb_cls_adox_procedure = { "Procedure", sizeof(xview), 0, 0, view_clear, 0, 0, "name", XB(view_member) };
const vb_class vb_cls_adox_tables = { "Tables", sizeof(xcoll), 0, 0, coll_clear2, 0, 0, "item", xc_each_count, xc_each_item, 0, xc_member };
const vb_class vb_cls_adox_columns = { "Columns", sizeof(xcoll), 0, 0, coll_clear2, 0, 0, "item", xc_each_count, xc_each_item, 0, xc_member };
const vb_class vb_cls_adox_indexes = { "Indexes", sizeof(xcoll), 0, 0, coll_clear2, 0, 0, "item", xc_each_count, xc_each_item, 0, xc_member };
const vb_class vb_cls_adox_keys = { "Keys", sizeof(xcoll), 0, 0, coll_clear2, 0, 0, "item", xc_each_count, xc_each_item, 0, xc_member };
const vb_class vb_cls_adox_views = { "Views", sizeof(xcoll), 0, 0, coll_clear2, 0, 0, "item", xc_each_count, xc_each_item, 0, xc_member };
const vb_class vb_cls_adox_procedures = { "Procedures", sizeof(xcoll), 0, 0, coll_clear2, 0, 0, "item", xc_each_count, xc_each_item, 0, xc_member };
const vb_class vb_cls_adox_group = { "Group", sizeof(xsec), sec_init, 0, sec_clear, 0, 0, "name", XB(sec_member) };
const vb_class vb_cls_adox_user = { "User", sizeof(xsec), sec_init, 0, sec_clear, 0, 0, "name", XB(sec_member) };
const vb_class vb_cls_adox_users = { "Users", sizeof(xsecl), 0, 0, secl_clear, 0, 0, "item", secl_count, secl_each, 0, secl_member };
const vb_class vb_cls_adox_groups = { "Groups", sizeof(xsecl), 0, 0, secl_clear, 0, 0, "item", secl_count, secl_each, 0, secl_member };

/* CreateObject("ADOX.Catalog") ... */
static vbobj adox_createobject(const char *progid)
{
    if (strncmp(progid, "adox.", 5)) return 0;
    const char *c = progid + 5;
    size_t n = strcspn(c, ".");
    static const struct { const char *n; const vb_class *k; } T[] = {
        { "catalog", &vb_cls_adox_catalog }, { "table", &vb_cls_adox_table }, { "column", &vb_cls_adox_column },
        { "index", &vb_cls_adox_index }, { "key", &vb_cls_adox_key }, { "group", &vb_cls_adox_group },
        { "user", &vb_cls_adox_user } };
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++)
        if (strlen(T[i].n) == n && !strncmp(c, T[i].n, n)) return vb_onew(T[i].k);
    return 0;
}
