/* daors.c - the DAO Recordset: the rows of a table, a query or a SELECT, read into memory, with
 * Jet's rules for moving (BOF/EOF, RecordCount of a dynaset), editing (Edit/AddNew/Update, the
 * errors of the Jet engine), Find (criteria in Jet SQL), Seek (table-type, by an index), Bookmark,
 * Clone, Sort/Filter and Requery. A change goes to the base table by its rowid.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "daoint.h"
#include "jetfile.h"                           /* (strndup on Windows) */
#include "jetlock.h"                           /* (phase 27: other programs on the same file) */
#include <ctype.h>

#define RS(o) ((drs *)vb_oid(o))
static const char *SRC = "DAO.Recordset";

static char *sdup(const char *s) { return s ? strdup(s) : 0; }
/* phase 27: the session of the database of a recordset's base table (the database itself, a linked table's) */
static djl *J(drs *r) { return r->db ? dao_jl_of(DB(r->db), r->bext) : 0; }

/* ---------------------------------------------------------------- rows */
static int alive(drs *r, int i) { return i >= 0 && i < r->d->n && !r->d->r[i].del; }
static int n_alive(drs *r) { int k = 0; for (int i = 0; i < r->d->n; i++) if (!r->d->r[i].del) k++; return k; }
static int first_alive(drs *r) { for (int i = 0; i < r->d->n; i++) if (!r->d->r[i].del) return i; return -1; }
static int last_alive(drs *r) { for (int i = r->d->n - 1; i >= 0; i--) if (!r->d->r[i].del) return i; return -1; }
static int is_bof(drs *r) { return r->cur < 0 || n_alive(r) == 0; }
static int is_eof(drs *r) { return r->cur >= r->d->n || n_alive(r) == 0; }
/* a sorted query that no index gives in order: Jet reads all its rows before the first, so RecordCount
 * counts them all (VB6 oracles: f_data ORDER BY a field without an index: all; d_dao1 ORDER BY an
 * indexed field: the rows reached) */
static int sorted_sql(ddb *d, const char *base, const char *sql)
{
    if (!sql) return 0;
    int depth = 0;
    const char *ob = 0;
    for (const char *p = sql; *p; p++) {
        if (*p == '\'' || *p == '"') { char q = *p; for (p++; *p && *p != q; p++) ; if (!*p) break; continue; }
        if (*p == '(') depth++;
        else if (*p == ')') depth--;
        else if (!depth && !strncasecmp(p, "ORDER BY", 8)) ob = p + 8;
    }
    if (!ob) return 0;
    if (!base || !d) return 1;
    /* the first sort column: "T"."c", "c", c */
    char col[256]; int n = 0;
    const char *p = ob;
    while (*p == ' ') p++;
    for (;;) {
        n = 0;
        if (*p == '"') { for (p++; *p && *p != '"' && n < 255; p++) col[n++] = *p; if (*p) p++; }
        else for (; *p && (isalnum((unsigned char)*p) || *p == '_') && n < 255; p++) col[n++] = *p;
        col[n] = 0;
        if (*p == '.') { p++; continue; }
        break;
    }
    if (!n) return 1;
    sqlite3_stmt *st;
    int indexed = 0;
    if (sqlite3_prepare_v2(d->db, "SELECT fields FROM MSysLB_Indexes WHERE tbl = ?1", -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, base, -1, SQLITE_STATIC);
        while (!indexed && sqlite3_step(st) == SQLITE_ROW) {
            const char *f = (const char *)sqlite3_column_text(st, 0);
            if (!f) continue;
            if (*f == '+' || *f == '-') f++;
            size_t k = strcspn(f, ";");
            if (k == (size_t)n && !strncasecmp(f, col, k)) indexed = 1;
        }
        sqlite3_finalize(st);
    }
    return !indexed;
}
static void reach(drs *r) { if (r->cur >= 0 && r->cur < r->d->n && r->cur + 1 > r->reached) r->reached = r->cur + 1; }

static void row_free(rrow *w, int ncols)
{
    if (!w->v) return;
    for (int i = 0; i < ncols; i++) vb_vfree(&w->v[i]);
    free(w->v);
    w->v = 0;
}
static void data_release(rdata *d, int ncols)
{
    if (!d || --d->refs > 0) return;
    for (int i = 0; i < d->n; i++) row_free(&d->r[i], ncols);
    free(d->r);
    free(d);
}
static rrow *data_add(rdata *d)
{
    if (d->n == d->cap) { d->cap = d->cap ? d->cap * 2 : 64; d->r = realloc(d->r, sizeof(rrow) * (size_t)d->cap); }
    rrow *w = &d->r[d->n++];
    memset(w, 0, sizeof *w);
    return w;
}

static void cols_free(rcol *c, int n)
{
    for (int i = 0; i < n; i++) { free(c[i].name); free(c[i].stable); free(c[i].sfield); free(c[i].defval); }
    free(c);
}

static void edit_clear(drs *r)
{
    if (r->ebuf) { for (int i = 0; i < r->ncols; i++) vb_vfree(&r->ebuf[i]); free(r->ebuf); free(r->edirty); }
    r->ebuf = 0; r->edirty = 0;
    r->editmode = 0;
    if (r->eorig) { for (int i = 0; i < r->ncols; i++) vb_vfree(&r->eorig[i]); free(r->eorig); r->eorig = 0; }
    if (r->locked && r->db && r->base) dao_unlock_page(J(r), r->base, r->lpage);   /* (an Edit's page) */
    r->locked = 0;
}

static void mirror_drop(drs *r)
{
    if (r->mirror) sqlite3_close(r->mirror);
    r->mirror = 0;
    r->mirror_ok = 0;
}

/* phase 27: the tables the recordset had open freed for the other programs */
static void rs_untables(drs *r)
{
    ddb *d = r->db ? DB(r->db) : 0;
    for (int i = 0; i < r->nlt; i++) {
        djl *j = d ? dao_jl_of(d, r->ltx ? r->ltx[i] : 0) : 0;
        if (j) { jl_untable(j->s, r->lt[i], 0); if (i == 0 && r->ldeny) jl_untable(j->s, r->lt[i], r->ldeny); }
        free(r->lt[i]);
    }
    free(r->lt); free(r->ltx); r->lt = 0; r->ltx = 0; r->nlt = 0; r->ldeny = 0;
}

static void xtab_drop(ddb *d, const char *tname);
void rs_clear(vbobj o)
{
    drs *r = (drs *)o;
    if (r->db && !r->closed) {                  /* the program let it go: out of Recordsets (it is not counted there) */
        dcoll *c = DB(r->db)->rss;
        for (int i = 0; c && i < c->n; i++)
            if (vb_oid(c->items[i]) == (vbobj)r) { memmove(c->items + i, c->items + i + 1, sizeof(vbobj) * (size_t)(c->n - i - 1)); c->n--; break; }
        r->closed = 1;
    }
    edit_clear(r);
    rs_untables(r);
    if (r->xtab && r->db && DB(r->db)->db) xtab_drop(DB(r->db), r->xtab);
    free(r->xjet); free(r->xtab); free(r->xbase); r->xjet = r->xtab = r->xbase = 0;
    edit_clear(r);
    mirror_drop(r);
    data_release(r->d, r->ncols);
    r->d = 0;
    cols_free(r->cols, r->ncols);
    r->cols = 0;
    free(r->source); free(r->sqlite); free(r->base); free(r->index); free(r->ixcols); free(r->ixdesc);
    r->source = r->sqlite = r->base = r->index = 0;
    vb_sfree(&r->filter); vb_sfree(&r->sort);
    if (r->fields) { vbobj f = (vbobj)r->fields; r->fields = 0; vb_orelease(f); }
    if (r->db) { vbobj d = r->db; r->db = 0; vb_orelease(d); }
    if (r->parent_qd) { vbobj q = r->parent_qd; r->parent_qd = 0; vb_orelease(q); }
}

void rs_close(drs *r)
{
    if (r->closed) return;
    if (r->db) {
        ddb *d = DB(r->db);
        if (d->rss) for (int i = 0; i < d->rss->n; i++)
            if (vb_oid(d->rss->items[i]) == (vbobj)r) { vb_oaddref((vbobj)r); coll_remove(d->rss, i); break; }   /* (not counted) */
    }
    r->closed = 1;
    edit_clear(r);
    rs_untables(r);
    mirror_drop(r);
}

/* ---------------------------------------------------------------- opening */
static int col_index(drs *r, const char *name)
{
    for (int i = 0; i < r->ncols; i++) if (!strcasecmp(r->cols[i].name, name)) return i;
    /* T.Name of a join, by the field name alone */
    for (int i = 0; i < r->ncols; i++) {
        const char *dot = strchr(r->cols[i].name, '.');
        if (dot && !strcasecmp(dot + 1, name)) return i;
    }
    return -1;
}

/* the type of a column with no declared type: from its values */
static void infer_type(drs *r, int c)
{
    int t = 0;
    for (int i = 0; i < r->d->n; i++) {
        vbvar v = r->d->r[i].v[c];
        int k = 0;
        switch (v.vt) {
        case VT_I2: k = dbInteger; break;
        case VT_I4: k = dbLong; break;
        case VT_R4: case VT_R8: k = dbDouble; break;
        case VT_CY: k = dbCurrency; break;
        case VT_DATE: k = dbDate; break;
        case VT_BOOL: k = dbBoolean; break;
        case VT_UI1: k = dbByte; break;
        case VT_BSTR: k = dbText; break;
        default: if (v.vt & VT_ARRAY) k = dbLongBinary;
        }
        if (!k) continue;
        if (!t) t = k;
        else if (t != k) {
            if ((t == dbLong && k == dbDouble) || (t == dbDouble && k == dbLong)) t = dbDouble;
            else t = dbText;
        }
    }
    if (!t) t = dbBinary;                       /* only Nulls: Jet says dbBinary */
    r->cols[c].type = t;
    switch (t) {
    case dbLong: case dbSingle: r->cols[c].size = 4; break;
    case dbInteger: r->cols[c].size = 2; break;
    case dbDouble: case dbCurrency: case dbDate: r->cols[c].size = 8; break;
    case dbText: r->cols[c].size = 255; break;
    case dbBoolean: case dbByte: r->cols[c].size = 1; break;
    case dbBinary: r->cols[c].size = 510; break;
    default: r->cols[c].size = 0;
    }
    r->cols[c].attrs = (t == dbText || t == dbMemo || t == dbBinary || t == dbLongBinary) ? dbVariableField : dbFixedField;
    /* the values as that type */
    for (int i = 0; i < r->d->n; i++) {
        vbvar *v = &r->d->r[i].v[c];
        if (v->vt == VT_NULL || v->vt == VT_EMPTY) continue;
        vb_i32 m = vb_mark();
        vbvar nv = t == dbText && v->vt != VT_BSTR ? vb_v_s(vb_v2s(*v)) : t == dbDouble && v->vt == VT_I4 ? vb_v_d(v->u.l) : *v;
        if (nv.vt != v->vt) vb_vset(v, nv);
        vb_release(m);
    }
}

static int load_rows(drs *r, sqlite3_stmt *st, int ridcol)
{
    int nc = sqlite3_column_count(st);
    /* (Jet 3.5 xBase: a Yes/No may be Null - in a dynaset; a snapshot has False, VB6 oracle DEV-28 i4 / i5) */
    int nb = r->type != dbOpenSnapshot && r->type != dbOpenForwardOnly && dao_isam_nullbool(DB(r->db));
    unsigned ep = jl_epoch();
    long long now = jl_now_ms();
    for (;;) {
        int rc = sqlite3_step(st);
        if (rc == SQLITE_DONE) break;
        if (rc != SQLITE_ROW) return rc;
        rrow *w = data_add(r->d);
        w->ep = ep; w->t = now;
        w->v = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(vbvar));
        vb_i32 m = vb_mark();
        for (int i = 0, k = 0; i < nc; i++) {
            if (i == ridcol) { w->rid = sqlite3_column_int64(st, i); continue; }
            vbvar v = nb && r->cols[k].type == dbBoolean && sqlite3_column_type(st, i) == SQLITE_NULL ? vb_v_null()
                                                                                                 : jet_column(st, i, r->cols[k].type);
            vb_vset(&w->v[k], v);
            k++;
        }
        vb_release(m);
    }
    return SQLITE_OK;
}

/* the types of the computed columns of the statement being opened (from jet_translate) */
static jctype *pend_ct; static int pend_nct;
static int pend_union;                          /* (the statement is a UNION) */
static int pend_bext;                   /* the base table is in the attached database "lbext<n>" */

/* the table a change goes to, in SQL */
static void base_q(jbuf *s, drs *r)
{
    if (r->bext > 0) jb_f(s, "\"lbext%d\".", r->bext);
    jb_qid(s, r->base, -1);
}
/* the queries on the schema of the base table go to its database */
static void base_schema(drs *r, int on)
{
    char q[32];
    snprintf(q, sizeof q, "lbext%d", r->bext);
    schema_qualify(on && r->bext > 0 ? q : 0);
}

/* the tables the statement names (its words that are tables): a column without a table is looked for in them first */
static char **ct_tabs; static int ct_ntabs;
static void ct_scan(ddb *d, const char *sql)
{
    for (int i = 0; i < ct_ntabs; i++) free(ct_tabs[i]);
    free(ct_tabs); ct_tabs = 0; ct_ntabs = 0;
    sqlite3_stmt *st = 0;
    if (!sql || sqlite3_prepare_v2(d->db, "SELECT name FROM MSysLB_Tables WHERE name = ?1", -1, &st, 0) != SQLITE_OK) return;
    const char *p = sql;
    char q = 0;
    while (*p) {
        const char *w = 0; int n = 0;
        if (*p == '\'' || *p == '"') { q = *p++; while (*p && *p != q) p++; if (*p) p++; continue; }
        if (*p == '[') { w = ++p; while (*p && *p != ']') p++; n = (int)(p - w); if (*p) p++; }
        else if (isalpha((unsigned char)*p) || *p == '_' || (unsigned char)*p >= 0x80) {
            w = p; while (isalnum((unsigned char)*p) || *p == '_' || (unsigned char)*p >= 0x80) p++; n = (int)(p - w);
        } else { p++; continue; }
        sqlite3_bind_text(st, 1, w, n, SQLITE_TRANSIENT);
        if (sqlite3_step(st) == SQLITE_ROW) {
            int dup = 0;
            for (int i = 0; i < ct_ntabs; i++) if (strlen(ct_tabs[i]) == (size_t)n && !strncasecmp(ct_tabs[i], w, (size_t)n)) dup = 1;
            if (!dup) { ct_tabs = realloc(ct_tabs, sizeof(char *) * (size_t)(ct_ntabs + 1)); ct_tabs[ct_ntabs++] = strndup(w, (size_t)n); }
        }
        sqlite3_reset(st);
    }
    sqlite3_finalize(st);
}
static int coltype(void *ctx, const char *qual, const char *col)
{
    ddb *d = ctx;
    sqlite3_stmt *st = 0;
    int t = 0;
    if (!qual)
        for (int i = 0; i < ct_ntabs && !t; i++) {
            if (sqlite3_prepare_v2(d->db, "SELECT type FROM MSysLB_Fields WHERE tbl = ?1 AND name = ?2", -1, &st, 0) != SQLITE_OK) break;
            sqlite3_bind_text(st, 1, ct_tabs[i], -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 2, col, -1, SQLITE_STATIC);
            if (sqlite3_step(st) == SQLITE_ROW) t = sqlite3_column_int(st, 0);
            sqlite3_finalize(st);
            if (t) return t;
        }
    if (qual && sqlite3_prepare_v2(d->db, "SELECT type FROM MSysLB_Fields WHERE tbl = ?1 AND name = ?2", -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, qual, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 2, col, -1, SQLITE_STATIC);
        if (sqlite3_step(st) == SQLITE_ROW) t = sqlite3_column_int(st, 0);
        sqlite3_finalize(st);
        if (t) return t;
    }
    if (sqlite3_prepare_v2(d->db, "SELECT type FROM MSysLB_Fields WHERE name = ?1 LIMIT 1", -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, col, -1, SQLITE_STATIC);
        if (sqlite3_step(st) == SQLITE_ROW) t = sqlite3_column_int(st, 0);
        sqlite3_finalize(st);
    }
    return t;
}
int dao_translate(ddb *d, const char *sql, jsql *j, const char *const *params)
{
    jet_coltype_fn = coltype; jet_coltype_ctx = d;
    ct_scan(d, sql);
    dao_translate_hooks(d, 1);
    int r = jet_translate(sql, j, params);
    dao_translate_hooks(d, 0);
    jet_coltype_fn = 0; jet_coltype_ctx = 0;
    return r;
}

/* the columns of the statement; names as Jet gives them (T.ID for a name two tables have) */
static void make_cols(drs *r, ddb *d, sqlite3_stmt *st, int ridcol)
{
    int nc = sqlite3_column_count(st);
    r->ncols = nc - (ridcol >= 0 ? 1 : 0);
    r->cols = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(rcol));
    for (int i = 0, k = 0; i < nc; i++) {
        if (i == ridcol) continue;
        rcol *c = &r->cols[k++];
        c->name = sdup(sqlite3_column_name(st, i));
        int size = 0, attrs = 0;
        c->type = jet_decl_type(sqlite3_column_decltype(st, i), &size, &attrs);
        c->size = size; c->attrs = attrs;
        if (!c->type)
            for (int k2 = 0; k2 < pend_nct; k2++)
                if (!strcasecmp(pend_ct[k2].name, c->name)) {
                    c->type = pend_ct[k2].type;
                    switch (c->type) {
                    case dbText: c->size = 0; c->attrs = dbVariableField; break;   /* (a text Jet works out: 0, VB6 oracle DEV-28 i8, i10) */
                    case dbMemo: case dbLongBinary: c->size = 0; c->attrs = dbVariableField; break;
                    case dbBinary: c->size = 510; c->attrs = dbVariableField; break;
                    case dbBoolean: case dbByte: c->size = 1; c->attrs = dbFixedField; break;
                    case dbInteger: c->size = 2; c->attrs = dbFixedField; break;
                    case dbLong: case dbSingle: c->size = 4; c->attrs = dbFixedField; break;
                    case dbDecimal: c->size = 16; c->attrs = dbFixedField; break;
                    default: c->size = 8; c->attrs = dbFixedField;
                    }
                }
        const char *tn = sqlite3_column_table_name(st, i), *on = sqlite3_column_origin_name(st, i);
        if (tn && on) {
            const char *dn = sqlite3_column_database_name(st, i);
            int ext = dn && !strncmp(dn, "lbext", 5) ? atoi(dn + 5) : 0;
            char tnb[300], dnb[32];
            if (!strncmp(tn, "lbiso", 5) && isdigit((unsigned char)tn[5]) && strchr(tn, '_')) {
                /* (the temp table of the old rows of a table of an attached database: dao_iso_begin) */
                ext = atoi(tn + 5);
                snprintf(tnb, sizeof tnb, "%s", strchr(tn, '_') + 1); tn = tnb;
                snprintf(dnb, sizeof dnb, "lbext%d", ext); dn = dnb;
            }
            c->stable = sdup(tn); c->sfield = sdup(on);
            schema_qualify(ext ? dn : 0);
            if (schema_field_info(d, tn, on, c)) {
                if (c->autoinc) c->attrs |= dbAutoIncrField;
            }
            schema_qualify(0);
            c->updatable = r->base && !strcasecmp(r->base, tn) && ext == r->bext;
        }
        if (pend_union && c->type == dbText) c->size = dao_is_jet35(d) ? 0 : 255;   /* (a UNION: VB6 oracle DEV-28 i5) */
    }
    /* SQLite names a second "ID" "ID:1": the name itself */
    for (int k = 0; k < r->ncols; k++) {
        char *colon = strrchr(r->cols[k].name, ':');
        if (colon && isdigit((unsigned char)colon[1]) && r->cols[k].sfield && !strncasecmp(r->cols[k].name, r->cols[k].sfield, (size_t)(colon - r->cols[k].name)))
            *colon = 0;
    }
    /* a name two tables have: Table.Field */
    int *dup = calloc(r->ncols > 0 ? (size_t)r->ncols : 1, sizeof(int));
    for (int k = 0; k < r->ncols; k++)
        for (int j = 0; j < r->ncols; j++) if (j != k && !strcasecmp(r->cols[j].name, r->cols[k].name)) dup[k] = 1;
    for (int k = 0; k < r->ncols; k++) {
        rcol *c = &r->cols[k];
        if (dup[k] && c->stable) {
            char *nm = malloc(strlen(c->stable) + strlen(c->name) + 2);
            sprintf(nm, "%s.%s", c->stable, c->name);
            free(c->name); c->name = nm;
        }
    }
    free(dup);
}

static void make_fields(drs *r)
{
    r->fields = coll_new(C_RSFIELDS, (vbobj)r);
    for (int i = 0; i < r->ncols; i++) {
        dfld *f = field_new(FK_RS, 0, r->cols[i].name, 0, 0);
        f->owner = (vbobj)r;                    /* not counted: the recordset holds its fields */
        f->col = i;
        f->appended = 1;
        coll_add(r->fields, (vbobj)f);
        vb_orelease((vbobj)f);
    }
}

static int fill(drs *r, ddb *d, const char *sql, int nbinds, vbvar *binds)
{
    sqlite3_stmt *st = 0;
    char *alt = 0;                              /* (the rows other sessions' transactions changed: as they were) */
    long long t0 = jl_now_ms();
    int iso = dao_iso_begin(d, sql, 0, 0, 0, &alt);
    jl_trace("iso", t0);
    int rc = sqlite3_prepare_v2(d->db, alt ? alt : sql, -1, &st, 0);
    free(alt);
    if (rc != SQLITE_OK) { if (iso) dao_iso_end(d); return rc; }
    for (int i = 0; i < nbinds; i++) jet_bind(st, i + 1, binds[i], 0);
    int ridcol = -1;
    for (int i = 0; i < sqlite3_column_count(st); i++) if (!strcmp(sqlite3_column_name(st, i), "_lbrid")) ridcol = i;
    if (!r->cols) make_cols(r, d, st, ridcol);
    rc = load_rows(r, st, ridcol);
    if (rc != SQLITE_OK) { sqlite3_reset(st); }
    sqlite3_finalize(st);
    if (iso) dao_iso_end(d);
    if (rc != SQLITE_OK) return rc;
    for (int i = 0; i < r->ncols; i++) if (!r->cols[i].type) infer_type(r, i);
    return SQLITE_OK;
}

static int rs_error_from_sqlite(ddb *d, int rc)
{
    return dao_raise_sqlite(d, rc, "DAO.Database");
}

static int pend_opts;                   /* the options of the recordset being opened (dbDenyWrite ...) */
/* phase 27: the tables of a recordset in use; another program's dbDenyRead (3261), dbDenyWrite (a table-type
 * recordset 3262), this one's dbDenyWrite / dbDenyRead (3262 when another has the table open); 0 or -1 raised */
static int rs_tables(drs *r, ddb *d, const char *sql, int type)
{
    char **t = 0; int *tx = 0, n = 0;
    if (r->base) {
        if (!dao_jl_of(d, r->bext)) return 0;
        t = malloc(sizeof(char *)); tx = malloc(sizeof(int));
        t[0] = strdup(r->base); tx[0] = r->bext; n = 1;
    } else if (sql) {                           /* the tables the SQL names ("T", "lbext2"."T" in the SQL of SQLite) */
        for (int k = 0; k <= d->next && k <= DAO_MAXEXT; k++) {
            djl *j = dao_jl_of(d, k);
            if (!j) continue;
            char q[200];
            snprintf(q, sizeof q, "SELECT name FROM \"%s\".MSysLB_Tables", j->sch);
            sqlite3_stmt *st = 0;
            if (sqlite3_prepare_v2(d->db, q, -1, &st, 0) != SQLITE_OK) continue;
            while (sqlite3_step(st) == SQLITE_ROW) {
                const char *nm = (const char *)sqlite3_column_text(st, 0);
                if (!nm) continue;
                char qn[300];
                if (k) snprintf(qn, sizeof qn, "\"%s\".\"%s\"", j->sch, nm); else snprintf(qn, sizeof qn, "\"%s\"", nm);
                if (!strcasestr(sql, qn)) continue;
                t = realloc(t, sizeof(char *) * (size_t)(n + 1)); tx = realloc(tx, sizeof(int) * (size_t)(n + 1));
                t[n] = strdup(nm); tx[n] = k; n++;
            }
            sqlite3_finalize(st);
        }
    }
    char msg[300];
    for (int i = 0; i < n; i++) {
        int st = jl_table_state(dao_jl_of(d, tx[i])->s, t[i], msg, sizeof msg);
        if (st == 2 || (st == 1 && type == dbOpenTable)) {
            dao_raise(st == 2 ? 3261 : 3262, "DAO.Database", "%s", msg);
            for (int k = 0; k < n; k++) free(t[k]);
            free(t); free(tx);
            return -1;
        }
    }
    int deny = r->base ? (pend_opts & dbDenyRead ? 2 : pend_opts & dbDenyWrite ? 1 : 0) : 0;
    if (deny) {
        int e = jl_table(dao_jl_of(d, tx[0])->s, t[0], deny, msg, sizeof msg);
        if (e) { dao_raise(e, "DAO.Database", "%s", msg); for (int k = 0; k < n; k++) free(t[k]); free(t); free(tx); return -1; }
        r->ldeny = deny;
    }
    for (int i = 0; i < n; i++) jl_table(dao_jl_of(d, tx[i])->s, t[i], 0, msg, sizeof msg);
    r->lt = t; r->ltx = tx; r->nlt = n;
    return 0;
}

vbobj rs_open_sqlite(ddb *d, const char *sqlite_sql, const char *base, int type, const char *source, int nbinds, vbvar *binds)
{
    drs *r = (drs *)vb_onew(&vb_cls_dao_recordset);
    r->db = (vbobj)d; vb_oaddref((vbobj)d);
    r->type = type;
    r->source = sdup(source);
    r->base = base && dao_isam_rodata(d, base) ? 0 : sdup(base);   /* (Jet 3.5 Visual FoxPro: not updatable) */
    r->bext = r->base ? pend_bext : 0;
    r->sqlite = sdup(sqlite_sql);
    r->d = calloc(1, sizeof(rdata));
    r->d->refs = 1;
    r->lastmod = -1;
    vb_sset(&r->filter, vb_sfromutf8("")); vb_sset(&r->sort, vb_sfromutf8(""));
    if (rs_tables(r, d, sqlite_sql, type)) return 0;   /* (r: a temporary, freed at the statement's end) */
    int rc = fill(r, d, sqlite_sql, nbinds, binds);
    if (rc != SQLITE_OK) {
        rs_error_from_sqlite(d, rc);
        return 0;
    }
    if (r->ncols == 1 && r->cols[0].name && !strcmp(r->cols[0].name, "lbnone")) {   /* (an ISAM table of fields Jet does not
                                                 * show only: Paradox Blob, VB6 oracle DEV-28 i9) */
        dao_raise(3066, "DAO.Database", "Query must have at least one destination field.");
        return 0;
    }
    make_fields(r);
    r->cur = first_alive(r) >= 0 ? 0 : -1;
    if (r->cur >= 0) reach(r);
    if (r->type == dbOpenTable || sorted_sql(d, r->base, r->sqlite)) r->reached = r->d->n;
    coll_add(d->rss, (vbobj)r);
    vb_orelease((vbobj)r);                      /* (Recordsets does not keep it: closed when the program lets it go, as
                                                 * VB6 closes a recordset out of scope; its locks freed: phase 27) */
    return (vbobj)r;
}

/* the query text of a saved query */
static char *query_sql(ddb *d, const char *name)
{
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(d->db, "SELECT sql FROM MSysLB_Queries WHERE name = ?1", -1, &st, 0) != SQLITE_OK) return 0;
    sqlite3_bind_text(st, 1, name, -1, SQLITE_STATIC);
    char *s = 0;
    if (sqlite3_step(st) == SQLITE_ROW) s = sdup((const char *)sqlite3_column_text(st, 0));
    sqlite3_finalize(st);
    return s;
}

static int starts_sql(const char *s)
{
    while (*s && isspace((unsigned char)*s)) s++;
    static const char *const K[] = { "select", "transform", "parameters", "insert", "update", "delete", "create", "drop", "alter", 0 };
    for (int i = 0; K[i]; i++) {
        size_t n = strlen(K[i]);
        if (!strncasecmp(s, K[i], n) && (isspace((unsigned char)s[n]) || s[n] == '(' || s[n] == '[' || s[n] == '*' || !s[n])) return 1;
    }
    return *s == '(';
}

/* the parameters of a query: their values by name; 0 or Jet's error (Too few parameters) */
static int param_values(jsql *j, vbobj qd, vbvar **vals)
{
    *vals = calloc((size_t)(j->nbinds ? j->nbinds : 1), sizeof(vbvar));
    int missing = 0;
    for (int i = 0; i < j->nbinds; i++) {
        int found = 0;
        if (qd) {
            dqd *q = (dqd *)vb_oid(qd);
            for (int k = 0; k < q->params->n; k++) {
                dpar *p = (dpar *)q->params->items[k];
                char pn[256];
                dao_param_plain(p->name, pn, sizeof pn);
                if (!strcasecmp(pn, j->binds[i])) {
                    if (p->value.vt != VT_EMPTY) { (*vals)[i] = p->value; found = 1; }
                    break;
                }
            }
        }
        if (!found) missing++;
    }
    return missing;
}

/* ---------------------------------------------------------------- crosstab queries (Phase 26)
 * TRANSFORM ... PIVOT (jetsql.c parse_transform gives its parts): made here into a table of the connection's temp
 * schema, which the recordset (read-only) or another query then reads. As Jet does (VB6 oracle DEV-26/x1): a row for
 * each group of the GROUP BY, in its order (or the ORDER BY's); the row headings, then a column for each value of the
 * PIVOT in its order ("<>" for Null, first) or for each value of IN (...) in that order; the value of a cell is the
 * TRANSFORM's aggregate over the rows of its group and value, Null where there are none. A text of a group or a
 * column is written as the first of its rows has it, the rows taken in the order of the groups and then of the
 * PIVOT's values (Plum / plum). */
static int xt_seq;
static int xt_text(int t) { return t == dbText || t == dbMemo; }
static void xt_coll(jbuf *b, const char *sql, int type)
{
    jb_s(b, sql);
    if (xt_text(type)) jb_s(b, " COLLATE NOCASE");
}
static void xt_gorder(jbuf *b, jxtab *x, int sub)       /* the GROUP BY expressions (sub: _g0, _g1 ...) */
{
    for (int i = 0; i < x->ng; i++) {
        if (i) jb_s(b, ", ");
        if (sub) { char n[16]; snprintf(n, sizeof n, "_g%d", i); xt_coll(b, n, x->g[i].type); }
        else xt_coll(b, x->g[i].sql, x->g[i].type);
    }
}
static void xt_pi(jbuf *b, jxtab *x, const char *pv)     /* the number of the column of a row's PIVOT value */
{
    if (x->nin >= 0) {
        jb_s(b, "CASE");
        for (int k = 0; k < x->nin; k++) {
            jb_s(b, " WHEN ("); jb_s(b, pv); jb_s(b, ") = ("); jb_s(b, x->in[k]); jb_s(b, ")");
            if (xt_text(x->ptype)) jb_s(b, " COLLATE NOCASE");
            jb_f(b, " THEN %d", k + 1);
        }
        jb_s(b, " END");
    } else {
        jb_s(b, "dense_rank() OVER (ORDER BY ");
        xt_coll(b, pv, x->ptype);
        jb_s(b, ")");
    }
}
static int xt_prepare(ddb *d, const char *sql, sqlite3_stmt **st, int nbinds, vbvar *vals)
{
    int rc = sqlite3_prepare_v2(d->db, sql, -1, st, 0);
    if (rc != SQLITE_OK) return rc;
    int n = sqlite3_bind_parameter_count(*st);
    for (int i = 1; i <= n && i <= nbinds; i++) jet_bind(*st, i, vals[i - 1], 0);
    return SQLITE_OK;
}

/* the crosstab of j into the temp table tname (j->sql then reads it); 0 or SQLite's error (raised by the caller) */
static int xtab_run(ddb *d, jsql *j, const char *tname, int nbinds, vbvar *vals)
{
    jxtab *x = j->xt;
    jbuf a = { 0 }, bq = { 0 }, c = { 0 };
    sqlite3_stmt *st = 0;
    int rc = SQLITE_OK, G = 0, P = 0, nagg = 0;
    vbvar *head = 0, *agg = 0, *cell = 0, *pvv = 0;
    int *gseq = 0, *ghave = 0, *phave = 0;
    vb_i32 m = vb_mark();
    /* C: the groups in their order, with the aggregates of the SELECT list */
    jb_s(&c, "SELECT dense_rank() OVER (ORDER BY "); xt_gorder(&c, x, 0); jb_s(&c, ") AS _gi");
    for (int i = 0; i < x->nitems; i++) { jb_s(&c, ", "); jb_s(&c, x->items[i].sql); jb_s(&c, " AS "); jb_qid(&c, x->items[i].name, -1); }
    jb_s(&c, x->from); jb_s(&c, " GROUP BY "); xt_gorder(&c, x, 0);
    if (x->order) { jb_s(&c, x->order); jb_s(&c, ", 1"); } else jb_s(&c, " ORDER BY 1");
    if ((rc = xt_prepare(d, c.p, &st, nbinds, vals)) != SQLITE_OK) goto out;
    for (int cap = 0;;) {
        int r = sqlite3_step(st);
        if (r == SQLITE_DONE) break;
        if (r != SQLITE_ROW) { rc = r; goto out; }
        if (G == cap) {
            cap = cap ? cap * 2 : 16;
            gseq = realloc(gseq, sizeof(int) * (size_t)cap);
            agg = realloc(agg, sizeof(vbvar) * (size_t)cap * (size_t)(x->nitems ? x->nitems : 1));
        }
        gseq[G] = sqlite3_column_int(st, 0);
        for (int i = 0; i < x->nitems; i++) {
            vbvar *v = &agg[(size_t)G * (size_t)x->nitems + (size_t)i];
            memset(v, 0, sizeof *v);
            if (x->items[i].agg) { vb_vset(v, jet_column(st, i + 1, x->items[i].type)); nagg++; }
        }
        G++;
    }
    sqlite3_finalize(st); st = 0;
    /* A: the rows themselves, in the order of the groups and the PIVOT's values: the texts of the groups and of the
       columns as their first rows have them */
    jb_s(&a, "SELECT dense_rank() OVER (ORDER BY "); xt_gorder(&a, x, 0); jb_s(&a, ") AS _gi, ");
    xt_pi(&a, x, x->pv); jb_s(&a, " AS _pi, "); jb_s(&a, x->pv); jb_s(&a, " AS _pv");
    for (int i = 0; i < x->nitems; i++) if (!x->items[i].agg) { jb_f(&a, ", "); jb_s(&a, x->items[i].sql); }
    /* (with IN too in the order of the values, not of the list: VB6 oracles d_xtab26, f_xtab26) */
    jb_s(&a, x->from); jb_s(&a, " ORDER BY 1, "); xt_coll(&a, x->pv, x->ptype);
    if ((rc = xt_prepare(d, a.p, &st, nbinds, vals)) != SQLITE_OK) goto out;
    head = calloc((size_t)(G + 1) * (size_t)(x->nitems ? x->nitems : 1), sizeof(vbvar));
    ghave = calloc((size_t)(G + 1), sizeof(int));
    int pcap = x->nin >= 0 ? x->nin : 16;
    pvv = calloc((size_t)pcap + 1, sizeof(vbvar)); phave = calloc((size_t)pcap + 1, sizeof(int));
    if (x->nin >= 0) P = x->nin;
    for (;;) {
        int r = sqlite3_step(st);
        if (r == SQLITE_DONE) break;
        if (r != SQLITE_ROW) { rc = r; goto out; }
        int gi = sqlite3_column_int(st, 0);
        int pnull = sqlite3_column_type(st, 1) == SQLITE_NULL, pi = sqlite3_column_int(st, 1);
        if (gi >= 1 && gi <= G && !ghave[gi]) {
            ghave[gi] = 1;
            for (int i = 0, k = 3; i < x->nitems; i++)
                if (!x->items[i].agg) vb_vset(&head[(size_t)gi * (size_t)x->nitems + (size_t)i], jet_column(st, k++, x->items[i].type));
        }
        if (!pnull && pi >= 1) {
            if (x->nin < 0 && pi > pcap) {
                int nc = pi * 2;
                pvv = realloc(pvv, sizeof(vbvar) * (size_t)(nc + 1)); phave = realloc(phave, sizeof(int) * (size_t)(nc + 1));
                memset(pvv + pcap + 1, 0, sizeof(vbvar) * (size_t)(nc - pcap)); memset(phave + pcap + 1, 0, sizeof(int) * (size_t)(nc - pcap));
                pcap = nc;
            }
            if (x->nin < 0 && pi > P) P = pi;
            if (pi <= pcap && !phave[pi]) { phave[pi] = 1; vb_vset(&pvv[pi], jet_column(st, 2, x->ptype == dbDate ? dbDate : 0)); }
        }
    }
    sqlite3_finalize(st); st = 0;
    /* B: the value of each cell */
    jb_s(&bq, "SELECT dense_rank() OVER (ORDER BY "); xt_gorder(&bq, x, 1); jb_s(&bq, ") AS _gi, ");
    xt_pi(&bq, x, "_pv"); jb_s(&bq, " AS _pi, _val FROM (SELECT ");
    for (int i = 0; i < x->ng; i++) { jb_s(&bq, x->g[i].sql); jb_f(&bq, " AS _g%d, ", i); }
    jb_s(&bq, x->pv); jb_s(&bq, " AS _pv, "); jb_s(&bq, x->val); jb_s(&bq, " AS _val");
    jb_s(&bq, x->from); jb_s(&bq, " GROUP BY "); xt_gorder(&bq, x, 0); jb_s(&bq, ", "); xt_coll(&bq, x->pv, x->ptype);
    jb_s(&bq, ")");
    if ((rc = xt_prepare(d, bq.p, &st, nbinds, vals)) != SQLITE_OK) goto out;
    cell = calloc((size_t)(G + 1) * (size_t)(P + 1), sizeof(vbvar));
    for (;;) {
        int r = sqlite3_step(st);
        if (r == SQLITE_DONE) break;
        if (r != SQLITE_ROW) { rc = r; goto out; }
        if (sqlite3_column_type(st, 1) == SQLITE_NULL) continue;
        int gi = sqlite3_column_int(st, 0), pi = sqlite3_column_int(st, 1);
        if (gi >= 1 && gi <= G && pi >= 1 && pi <= P) {
            vbvar v = jet_column(st, 2, x->vtype);
            if (v.vt == VT_BSTR && !v.u.s.len) v = vb_v_null();     /* Jet: a cell of "" is Null (First(Null & '')) */
            vb_vset(&cell[(size_t)gi * (size_t)(P + 1) + (size_t)pi], v);
        }
    }
    sqlite3_finalize(st); st = 0;
    /* the table: the row headings, then the columns of the PIVOT */
    {
        jbuf t = { 0 }, ins = { 0 };
        char buf[64];
        jb_s(&t, "DROP TABLE IF EXISTS temp."); jb_qid(&t, tname, -1);
        sqlite3_exec(d->db, t.p, 0, 0, 0);
        t.n = 0; t.p[0] = 0;
        jb_s(&t, "CREATE TEMP TABLE "); jb_qid(&t, tname, -1); jb_s(&t, " (");
        jb_s(&ins, "INSERT INTO temp."); jb_qid(&ins, tname, -1); jb_s(&ins, " VALUES (");
        int ncol = 0;
        for (int i = 0; i < x->nitems; i++, ncol++) {
            if (ncol) { jb_s(&t, ", "); jb_s(&ins, ", "); }
            jb_qid(&t, x->items[i].name, -1);
            if (x->items[i].type) { jb_s(&t, " "); jb_s(&t, jet_type_decl(x->items[i].type, 0, buf, sizeof buf)); }
            jb_f(&ins, "?%d", ncol + 1);
        }
        for (int k = 1; k <= P; k++, ncol++) {
            const char *nm;
            char *own = 0;
            if (x->nin >= 0) nm = x->inname[k - 1];
            else if (pvv[k].vt == VT_NULL || pvv[k].vt == VT_EMPTY) nm = "<>";
            else { vb_i32 mm = vb_mark(); own = strdup(vb_stoutf8(vb_v2s(pvv[k]))); vb_release(mm); nm = own; }
            if (ncol) { jb_s(&t, ", "); jb_s(&ins, ", "); }
            jb_qid(&t, nm, -1);
            if (x->vtype) { jb_s(&t, " "); jb_s(&t, jet_type_decl(x->vtype, 0, buf, sizeof buf)); }
            jb_f(&ins, "?%d", ncol + 1);
            free(own);
        }
        jb_s(&t, ")"); jb_s(&ins, ")");
        rc = sqlite3_exec(d->db, t.p, 0, 0, 0);
        if (rc == SQLITE_OK) rc = sqlite3_prepare_v2(d->db, ins.p, -1, &st, 0);
        jb_free(&t); jb_free(&ins);
        if (rc != SQLITE_OK) goto out;
        for (int g = 0; g < G; g++) {
            int gi = gseq[g];
            sqlite3_reset(st);
            int col = 1;
            for (int i = 0; i < x->nitems; i++, col++) {
                vbvar v = x->items[i].agg ? agg[(size_t)g * (size_t)x->nitems + (size_t)i]
                                          : (gi >= 1 && gi <= G ? head[(size_t)gi * (size_t)x->nitems + (size_t)i] : vb_v_null());
                if (v.vt == VT_EMPTY) v = vb_v_null();
                jet_bind(st, col, v, x->items[i].type);
            }
            for (int k = 1; k <= P; k++, col++) {
                vbvar v = gi >= 1 && gi <= G ? cell[(size_t)gi * (size_t)(P + 1) + (size_t)k] : vb_v_null();
                if (v.vt == VT_EMPTY) v = vb_v_null();
                jet_bind(st, col, v, x->vtype);
            }
            int r = sqlite3_step(st);
            if (r != SQLITE_DONE) { rc = r; goto out; }
        }
        sqlite3_finalize(st); st = 0;
    }
out:
    if (st) sqlite3_finalize(st);
    jb_free(&a); jb_free(&bq); jb_free(&c);
    (void)nagg;
    if (agg) for (int i = 0; i < G * (x->nitems ? x->nitems : 1); i++) vb_vfree(&agg[i]);
    if (head) for (int i = 0; i < (G + 1) * (x->nitems ? x->nitems : 1); i++) vb_vfree(&head[i]);
    if (cell) for (int i = 0; i < (G + 1) * (P + 1); i++) vb_vfree(&cell[i]);
    if (pvv) for (int i = 0; i <= (x->nin >= 0 ? x->nin : P); i++) vb_vfree(&pvv[i]);
    free(agg); free(head); free(cell); free(pvv); free(gseq); free(ghave); free(phave);
    vb_release(m);
    return rc;
}

/* a crosstab: made into a temp table, j becomes the SELECT of it (no base table: read-only); 0 or -1 (raised) */
static int xtab_select(ddb *d, jsql *j, const char *tname, int nbinds, vbvar *vals)
{
    int rc = xtab_run(d, j, tname, nbinds, vals);
    if (rc != SQLITE_OK) {
        const char *m = sqlite3_errmsg(d->db);
        if (m && !strncmp(m, "no such column: ", 16)) {    /* Jet: 3070, the name as a query would write it */
            char cb[256];
            const char *c = m + 16;
            if (*c == '"') {                    /* "Nope" - should this be a string literal ...? */
                const char *e = strchr(c + 1, '"');
                snprintf(cb, sizeof cb, "%.*s", e ? (int)(e - c - 1) : (int)strlen(c + 1), c + 1);
                c = cb;
            }
            int plain = isalpha((unsigned char)*c) || *c == '_';
            for (const char *t = c; *t; t++) if (!isalnum((unsigned char)*t) && *t != '_' && *t != '.') plain = 0;
            dao_raise(3070, "DAO.Database", plain ? "The Microsoft Jet database engine does not recognize '%s' as a valid field name or expression."
                                                  : "The Microsoft Jet database engine does not recognize '[%s]' as a valid field name or expression.", c);
        } else dao_raise_sqlite(d, rc, "DAO.Database");
        return -1;
    }
    jbuf s = { 0 };
    jb_s(&s, "SELECT * FROM temp."); jb_qid(&s, tname, -1);
    free(j->sql); j->sql = s.p;
    j->kind = J_SELECT;
    free(j->base); j->base = 0; free(j->base_alias); j->base_alias = 0; free(j->base_src); j->base_src = 0;
    return 0;
}
static void xtab_drop(ddb *d, const char *tname)
{
    jbuf t = { 0 };
    jb_s(&t, "DROP TABLE IF EXISTS temp."); jb_qid(&t, tname, -1);
    sqlite3_exec(d->db, t.p, 0, 0, 0);
    jb_free(&t);
}
/* a parameter of a crosstab must be declared (PARAMETERS): Jet does not take one it does not know (3070) */
static int xtab_params_ok(jsql *j)
{
    for (int i = 0; i < j->nbinds; i++) {
        char a[256]; int ok = 0;
        dao_param_plain(j->binds[i], a, sizeof a);
        for (int k = 0; k < j->nparams && !ok; k++) {
            char b[256];
            dao_param_plain(j->params[k].name, b, sizeof b);
            if (!strcasecmp(a, b)) ok = 1;
        }
        if (!ok) {
            dao_raise(3070, "DAO.Database", "The Microsoft Jet database engine does not recognize '[%s]' as a valid field name or expression.", a);
            return 0;
        }
    }
    return 1;
}

/* the saved crosstab queries a statement names (SELECT * FROM qXtab): each made into a temp table of its name, which
 * SQLite takes before the database's own names; their parameters from qd (by name). The number made, or -1 (raised).
 * probe: the parameters without a value are Null (ADO looks at the statement before it has the values) */
int dao_xtab_named(ddb *d, jsql *j, vbobj qd, int probe)
{
    int made = 0;
    for (int i = 0; i < j->ntabs; i++) {
        if (j->tabext && j->tabext[i]) continue;
        char real[256];
        if (schema_has_table(d, j->tabs[i], real, sizeof real) != 2) continue;
        char *q = query_sql(d, real);
        if (!q || !jet_sql_is_transform(q)) { free(q); continue; }
        jsql x;
        if (dao_translate(d, q, &x, 0) < 0) { dao_raise(x.err, "DAO.Database", "%s", x.errmsg); jsql_free(&x); free(q); return -1; }
        free(q);
        if (x.kind != J_TRANSFORM) { jsql_free(&x); continue; }
        vbvar *vals = calloc((size_t)(x.nbinds ? x.nbinds : 1), sizeof(vbvar));
        int missing = 0;
        for (int k = 0; k < x.nbinds; k++) {
            char a[256]; dao_param_plain(x.binds[k], a, sizeof a);
            int found = 0;
            if (qd) {
                dqd *pq = (dqd *)vb_oid(qd);
                for (int m = 0; m < pq->params->n && !found; m++) {
                    dpar *pp = (dpar *)pq->params->items[m];
                    char b[256]; dao_param_plain(pp->name, b, sizeof b);
                    if (!strcasecmp(a, b) && pp->value.vt != VT_EMPTY) { vals[k] = pp->value; found = 1; }
                }
            }
            if (!found) { missing++; vals[k] = vb_v_null(); }
        }
        if (missing && !probe) {                /* Jet: "Expected 0." (VB6 oracle d_xtab26b) */
            dao_raise(3061, "DAO.Database", "Too few parameters. Expected 0.");
            free(vals); jsql_free(&x);
            return -1;
        }
        int rc = xtab_run(d, &x, real, x.nbinds, vals);
        free(vals);
        jsql_free(&x);
        if (rc != SQLITE_OK) { dao_raise_sqlite(d, rc, "DAO.Database"); return -1; }
        made++;
    }
    return made;
}

static vbobj rs_open2(ddb *d, const char *source, int type, int options, int lockedits, vbobj qd, vbvar *pvals, int npvals);
vbobj rs_open(ddb *d, const char *source, int type, int options, int lockedits, vbobj qd, vbvar *pvals, int npvals)
{
    int keep = pend_opts;
    pend_opts = options;
    vbobj o = rs_open2(d, source, type, options, lockedits, qd, pvals, npvals);
    pend_opts = keep;
    if (o) {                                    /* phase 43 (VB6 oracle DEV-43 d5): dbReadOnly, dbAppendOnly */
        drs *r = RS(o);
        if ((options & dbReadOnly) && r->base) { free(r->base); r->base = 0; }   /* Edit: 3027, Updatable False */
        if ((options & dbAppendOnly) && r->type == dbOpenDynaset) {             /* none of the records: new ones only */
            for (int i = 0; i < r->d->n; i++) { for (int c = 0; c < r->ncols; c++) vb_vfree(&r->d->r[i].v[c]); free(r->d->r[i].v); }
            r->d->n = 0; r->cur = -1; r->reached = 0;
        }
    }
    return o;
}
static vbobj rs_open2(ddb *d, const char *source, int type, int options, int lockedits, vbobj qd, vbvar *pvals, int npvals)
{
    (void)pvals; (void)npvals;
    char real[256];
    {   /* pass-through (dbSQLPassThrough, a QueryDef with an ODBC Connect): the rows of the data source */
        int handled;
        vbobj o = dao_odbc_passthrough(d, source, type, options, qd, &handled);
        if (handled) return o;
    }
    if (d->odbc && !starts_sql(source)) dao_odbc_table(d, source);   /* a table of the data source: its copy */
    int what = starts_sql(source) ? 0 : schema_has_table(d, source, real, sizeof real);
    char *sql = 0;
    vbobj qd_used = qd;
    if (!starts_sql(source) && !what) {
        char im[1024];                          /* (an ISAM: its format's error, 3011 ..., VB6 oracle DEV-28 i8) */
        int ie = dao_isam_missing(d, source, im, sizeof im);
        if (ie) { dao_raise(ie, "DAO.Database", "%s", im); return 0; }
        dao_raise(3078, "DAO.Database", "The Microsoft Jet database engine cannot find the input table or query '%s'.  Make sure it exists and that its name is spelled correctly.", source);
        return 0;
    }
    char lsrc[256], lcon[1024];
    if (what == 1 && schema_link(d, real, 0, 0, lsrc, sizeof lsrc, lcon, sizeof lcon)) {
        /* a linked table: a dynaset over the table of the other database (no table-type recordset) */
        if (type == dbOpenTable) { dao_raise(3219, "DAO.Database", "Invalid operation."); return 0; }
        if (!type) type = dbOpenDynaset;
        int err = 0; char msg[400];
        int n = dao_ext_link(d, lcon, &err, msg, sizeof msg);
        if (n < 0) { dao_raise(err, "DAO.Database", "%s", msg); return 0; }
        if (dao_odbc_before_table(d, n, lsrc)) return 0;     /* a table of ODBC: its rows again */
        jbuf s = { 0 };
        jb_s(&s, "SELECT rowid AS _lbrid, * FROM ");
        if (n > 0) jb_f(&s, "\"lbext%d\".", n);
        jb_qid(&s, lsrc, -1);
        pend_bext = n;
        vbobj o = rs_open_sqlite(d, s.p, d->ro || type == dbOpenSnapshot ? 0 : lsrc, type, real, 0, 0);
        pend_bext = 0;
        jb_free(&s);
        if (o) { drs *r = (drs *)o; r->options = options; r->lockedits = lockedits; }
        return o;
    }
    if (what == 1 && d->odbc) {                 /* a table of a database of ODBC: a dynaset of its copy */
        int isam = dao_isam_db(d);              /* (an installable ISAM: a table-type recordset too, phase 28) */
        if (type == dbOpenTable && !isam) { dao_raise(3001, "DAO.Database", "Invalid argument."); return 0; }
        if (!type) type = isam ? dbOpenTable : dbOpenDynaset;
        if (dao_odbc_before_table(d, 0, real)) return 0;
    }
    if (what == 1) {                            /* a table */
        if (!type) type = dbOpenTable;
        jbuf s = { 0 };
        jb_s(&s, "SELECT rowid AS _lbrid, * FROM "); jb_qid(&s, real, -1);
        vbobj o = rs_open_sqlite(d, s.p, d->ro ? 0 : real, type, real, 0, 0);
        jb_free(&s);
        if (o) {
            drs *r = (drs *)o;
            r->options = options; r->lockedits = lockedits;
            for (int i = 0; i < r->ncols; i++) r->cols[i].updatable = !d->ro;
        }
        return o;
    }
    if (what == 2) {                            /* a saved query */
        sql = query_sql(d, real);
        if (!sql) {                             /* a view of another program */
            jbuf s = { 0 };
            jb_s(&s, "SELECT * FROM "); jb_qid(&s, real, -1);
            sql = s.p;
        }
        if (!qd_used) {
            /* opened by name: the query's parameters have no values */
            dqd *tmp = querydef_new((vbobj)d, real, sql);
            qd_used = (vbobj)tmp;
            vbobj o = rs_open(d, sql, type, options, lockedits, qd_used, 0, 0);
            if (o) { free(RS(o)->source); RS(o)->source = sdup(real); }
            vb_orelease(qd_used);
            free(sql);
            return o;
        }
        source = sql;
    }
    if (type == dbOpenTable) {
        free(sql);
        dao_raise(3219, SRC, "Invalid operation.");
        return 0;
    }
    if (!type) type = dbOpenDynaset;
    const char *params[64]; int np = 0;
    if (qd_used) {
        dqd *q = (dqd *)vb_oid(qd_used);
        for (int k = 0; k < q->params->n && np < 63; k++) {
            const char *pn = ((dpar *)q->params->items[k])->name;
            static char buf[64][256];
            size_t pl = strlen(pn);
            (void)pl; dao_param_plain(pn, buf[np], 256); pn = buf[np];
            params[np++] = pn;
        }
    }
    params[np] = 0;
    jsql j;
    if (dao_translate(d, source, &j, np ? params : 0) < 0) {
        dao_raise(j.err, "DAO.Database", "%s", j.errmsg);
        jsql_free(&j); free(sql);
        return 0;
    }
    if ((j.kind != J_SELECT && j.kind != J_TRANSFORM) || !j.returns) {
        jsql_free(&j); free(sql);
        dao_raise(3219, "DAO.Database", "Invalid operation.");
        return 0;
    }
    if (j.kind == J_TRANSFORM && !xtab_params_ok(&j)) { jsql_free(&j); free(sql); return 0; }
    int xnamed = dao_xtab_named(d, &j, qd_used, 0);
    if (xnamed < 0) { jsql_free(&j); free(sql); return 0; }
    if (dao_odbc_before(d, &j)) { jsql_free(&j); free(sql); return 0; }   /* the tables of ODBC: their rows again */
    vbvar *vals;
    int missing = param_values(&j, qd_used, &vals);
    if (missing) {
        dao_raise(3061, "DAO.Database", "Too few parameters. Expected %d.", missing);
        free(vals); jsql_free(&j); free(sql);
        return 0;
    }
    char xname[32] = "";
    int nb = j.nbinds;
    if (j.kind == J_TRANSFORM) {               /* a crosstab: its rows into a temp table, read from there */
        snprintf(xname, sizeof xname, "lbxt%d", ++xt_seq);
        if (xtab_select(d, &j, xname, j.nbinds, vals) < 0) { xtab_drop(d, xname); free(vals); jsql_free(&j); free(sql); return 0; }
        nb = 0;
    }
    const char *base = j.base_src ? j.base_src : j.base;
    char basebuf[256];
    if (base) {
        char q[32]; snprintf(q, sizeof q, "lbext%d", j.base_ext);
        schema_qualify(j.base_ext > 0 ? q : 0);
        if (schema_has_table(d, base, basebuf, sizeof basebuf) != 1) base = 0;
        schema_qualify(0);
    }
    if (base) base = basebuf;
    jbuf s = { 0 };
    if (base && type != dbOpenSnapshot && !d->ro) {
        /* the rowid of each row: SELECT <alias>.rowid AS _lbrid, ... */
        jb_s(&s, "SELECT ");
        jb_qid(&s, j.base_alias ? j.base_alias : j.base, -1);
        jb_s(&s, ".rowid AS _lbrid, ");
        jb_s(&s, j.sql + 7);
    } else {
        jb_s(&s, j.sql);
        base = 0;
    }
    if (!xname[0]) { pend_ct = j.ctypes; pend_nct = j.nctypes; pend_bext = j.base_ext; pend_union = j.is_union; }
    vbobj o = rs_open_sqlite(d, s.p, base, type, qd_used && what == 2 ? source : source, nb, vals);
    pend_ct = 0; pend_nct = 0; pend_bext = 0; pend_union = 0;
    jb_free(&s);
    if (!o && xname[0]) xtab_drop(d, xname);
    if (o) {
        drs *r = (drs *)o;
        r->options = options; r->lockedits = lockedits;
        if (xname[0]) {
            r->xjet = sdup(source); r->xtab = sdup(xname);
            /* the row headings that are columns of the one table of FROM: their base column (the Cursor Engine of
             * ADO writes them, VB6 oracle d_xtab26b); the others have none */
            jxtab *x = j.xt;
            r->xbase = x && x->btable ? sdup(x->btable) : 0;
            for (int i = 0; i < r->ncols; i++) {
                rcol *c = &r->cols[i];
                free(c->stable); free(c->sfield); c->stable = c->sfield = 0;
                if (x && r->xbase && i < x->nitems && x->items[i].bcol) { c->stable = sdup(r->xbase); c->sfield = sdup(x->items[i].bcol); }
            }
        }
        r->xnamed = xnamed > 0;
        if (qd_used) { r->parent_qd = qd_used; vb_oaddref(qd_used); }
    }
    free(vals);
    jsql_free(&j);
    free(sql);
    return o;
}

/* ---------------------------------------------------------------- values */
static int need_current(drs *r, const char *src)
{
    if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return -1; }
    if (!alive(r, r->cur)) { dao_raise(3021, src, "No current record."); return -1; }
    return 0;
}

/* DAO shows a GUID as Jet gives it: {guid {xxxxxxxx-xxxx-...}} (VB6 oracle d_jet); the database keeps {xxxxxxxx-...} */
static vbvar guid_shown(vbvar v)
{
    if (v.vt != VT_BSTR || v.u.s.len != 38 || v.u.s.p[0] != '{') return v;
    char b[64];
    snprintf(b, sizeof b, "{guid %s}", vb_stoutf8(v.u.s));
    return dao_vstr(b);
}
static char *guid_stored(const char *s)       /* "{guid {x}}" -> "{x}" (malloc) */
{
    size_t n = strlen(s);
    if (n > 8 && !strncasecmp(s, "{guid ", 6) && s[n - 1] == '}') return strndup(s + 6, n - 7);
    return strdup(s);
}

vbvar rs_field_value(drs *r, int col, int *err)
{
    *err = 0;
    if (r->closed) { dao_raise(3420, "DAO.Field", "Object invalid or no longer set."); *err = 1; return vb_v_empty(); }
    if (col < 0 || col >= r->ncols) { dao_raise(3265, "DAO.Fields", "Item not found in this collection."); *err = 1; return vb_v_empty(); }
    int guid = r->cols[col].type == dbGUID;
    if (r->editmode && r->ebuf) return guid ? guid_shown(r->ebuf[col]) : vb_vtmp(r->ebuf[col]);
    if (!alive(r, r->cur)) { dao_raise(3021, "DAO.Field", "No current record."); *err = 1; return vb_v_empty(); }
    if (rs_fresh(r, r->cur)) { *err = 1; return vb_v_empty(); }   /* (deleted by another: 3167) */
    {   /* text in a number field of a table (a file of an installable ISAM: phase 28): what Jet gives reading it */
        vbvar *v = &r->d->r[r->cur].v[col];
        int t = r->cols[col].type;
        if (v->vt == VT_BSTR && r->cols[col].sfield && (t == dbByte || t == dbInteger || t == dbLong || t == dbCurrency ||
            t == dbSingle || t == dbDouble || t == dbDate || t == dbBoolean)) { dao_raise(3349, "DAO.Field", "Numeric field overflow."); *err = 1; return vb_v_empty(); }
    }
    return guid ? guid_shown(r->d->r[r->cur].v[col]) : vb_vtmp(r->d->r[r->cur].v[col]);
}

/* ---------------------------------------------------------------- phase 27: the changes of other sessions */
static int reload_row(drs *r, int idx);
static int shared_rs(drs *r)
{
    ddb *d = r->db ? DB(r->db) : 0;
    return d && J(r) && r->base && (r->type == dbOpenDynaset || r->type == dbOpenTable || r->type == dbOpenDynamic);
}
/* a row of a dynaset read again when the others may have changed it (Idle dbRefreshCache, PageTimeout): 0, or 3167
 * raised (another deleted it) */
int rs_fresh(drs *r, int i)
{
    if (!shared_rs(r) || i < 0 || i >= r->d->n) return 0;
    rrow *w = &r->d->r[i];
    if (!w->gone && dao_jl_others(J(r))) {
        long long now = jl_now_ms();
        if (w->ep != jl_epoch() || now - w->t > jl_get(3)) {
            reload_row(r, i);
            w->ep = jl_epoch(); w->t = now;
        }
    }
    if (w->gone) { dao_raise(3167, SRC, "Record is deleted."); return -1; }
    return 0;
}
/* an Edit: the table not denied by another (3027), the page locked (pessimistic, 3260 / 3188), the row as it is now
 * (3167); 0 or -1 raised */
static int edit_lock(drs *r)
{
    if (!shared_rs(r)) return 0;
    djl *jd = J(r);
    if (dao_deny_state(jd, r->base, 0, SRC)) {
        dao_raise(3027, SRC, "Cannot update.  Database or object is read-only.");
        return -1;
    }
    rrow *w = &r->d->r[r->cur];
    if (w->gone) { dao_raise(3167, SRC, "Record is deleted."); return -1; }
    int pess = r->lockedits == 0 || r->lockedits == 2;
    if (pess) {
        long long pg = dao_page_of(jd, r->base, w->rid);
        if (dao_lock_page(jd, r->base, pg, SRC)) return -1;
        r->lpage = pg; r->locked = 1;
    }
    {                                           /* (always: another program may have opened it a moment ago) */
        reload_row(r, r->cur);
        w->ep = jl_epoch(); w->t = jl_now_ms();
        if (w->gone) {
            if (r->locked) { dao_unlock_page(jd, r->base, r->lpage); r->locked = 0; }
            dao_raise(3167, SRC, "Record is deleted.");
            return -1;
        }
    }
    return 0;
}

/* a value as the type of the column; 0 or the Jet error */
static int convert(rcol *c, vbvar v, vbvar *out)
{
    *out = v;
    if (v.vt == VT_NULL || v.vt == VT_EMPTY) { *out = vb_v_null(); return 0; }
    vb_i32 save = vb_errpend;
    switch (c->type) {
    case dbBoolean: *out = vb_v_bool(vb_v2bool(v) ? -1 : 0); break;
    case dbByte: case dbInteger: case dbLong: {
        double d = vb_v2d(v);
        if (vb_errpend && !save) break;
        double rr = vb_round_even(d);
        if ((c->type == dbByte && (rr < 0 || rr > 255)) || (c->type == dbInteger && (rr < -32768 || rr > 32767)) ||
            (c->type == dbLong && (rr < -2147483648.0 || rr > 2147483647.0))) {
            return 3349;
        }
        *out = c->type == dbByte ? vb_v_byte((vb_u8)rr) : c->type == dbInteger ? vb_v_i((vb_i16)rr) : vb_v_l((vb_i32)rr);
        break; }
    case dbCurrency: *out = vb_v_c(vb_v2c(v)); break;
    case dbSingle: *out = vb_v_f(vb_v2f(v)); break;
    case dbDouble: case dbFloat: *out = vb_v_d(vb_v2d(v)); break;
    case dbDecimal: case dbNumeric: {          /* exact: a Variant Decimal; more decimals than the field's scale: 3759 */
        *out = vb_cdec(v);
        if (vb_errpend && !save) break;
        if (vb_dec_cmp(vb_dec_round(*out, (c->numps >> 8) & 0xFF), *out) != 0) return 3759;
        break; }
    case dbDate: *out = vb_v_date(vb_v2date(v)); break;
    case dbText: case dbMemo: *out = vb_v_s(vb_v2s(v)); break;
    case dbGUID: {
        char *g = guid_stored(vb_stoutf8(vb_v2s(v)));
        *out = dao_vstr(g);
        free(g);
        break; }
    }
    if (vb_errpend && !save) { vb_err_clear_pending(); return 3421; }
    if (c->type == dbText && c->size > 0 && out->vt == VT_BSTR && out->u.s.len > c->size) return 3163;
    return 0;
}

int rs_field_let(drs *r, int col, vbvar v)
{
    if (r->closed) { dao_raise(3420, "DAO.Field", "Object invalid or no longer set."); return -1; }
    if (col < 0 || col >= r->ncols) { dao_raise(3265, "DAO.Fields", "Item not found in this collection."); return -1; }
    if (!r->editmode && !r->base && r->type == dbOpenDynaset && dao_isam_db(DB(r->db))) {   /* (not updatable: VB6 oracle DEV-28 i4) */
        dao_raise(3027, "DAO.Field", "Cannot update.  Database or object is read-only.");
        return -1;
    }
    if (!r->editmode) { dao_raise(3020, "DAO.Field", "Update or CancelUpdate without AddNew or Edit."); return -1; }
    rcol *c = &r->cols[col];
    /* (an AutoNumber takes a value in AddNew: VB6 oracle f_xtab26, DAO 3.51 and 3.6) */
    if (!c->updatable || ((c->attrs & dbAutoIncrField) && r->editmode != dbEditAdd)) { dao_raise(3164, "DAO.Field", "Field cannot be updated."); return -1; }
    vbvar cv;
    int e = convert(c, v, &cv);
    if (e == 3421) { dao_raise(3421, "DAO.Field", "Data type conversion error."); return -1; }
    if (e == 3349) { dao_raise(3349, "DAO.Field", "Numeric field overflow."); return -1; }
    if (e == 3759) { dao_raise(3759, "DAO.Field", "Scaling of decimal value resulted in data truncation."); return -1; }
    if (e == 3163) { dao_raise(3163, "DAO.Field", "The field is too small to accept the amount of data you attempted to add.  Try inserting or pasting less data."); return -1; }
    vb_vset(&r->ebuf[col], cv);
    r->edirty[col] = 1;
    return 0;
}

/* ---------------------------------------------------------------- editing */
static int check_updatable(drs *r)
{
    if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return -1; }
    if (r->type == dbOpenSnapshot || r->type == dbOpenForwardOnly) { dao_raise(3251, SRC, "Operation is not supported for this type of object."); return -1; }
    if (!r->base || DB(r->db)->ro) {            /* (a Data control's recordset: DAO 3.51 says "Can't", VB6 oracle f_xtab26) */
        dao_raise(3027, SRC, "Cannot update.  Database or object is read-only.");   /* (DAO 3.51: jet35msg.inc) */
        return -1;
    }
    return 0;
}

static void edit_begin(drs *r, int add)
{
    edit_clear(r);
    r->ebuf = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(vbvar));
    r->edirty = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(int));
    r->editmode = add ? dbEditAdd : dbEditInProgress;
    if (!add) for (int i = 0; i < r->ncols; i++) vb_vset(&r->ebuf[i], r->d->r[r->cur].v[i]);
    else for (int i = 0; i < r->ncols; i++) r->ebuf[i] = vb_v_null();
}

/* the default values of a new record (Jet fills them in at AddNew) */
static void defaults(drs *r)
{
    ddb *d = DB(r->db);
    for (int i = 0; i < r->ncols; i++) {
        rcol *c = &r->cols[i];
        if (c->attrs & dbAutoIncrField) {
            sqlite3_int64 n;
            base_schema(r, 1);
            int has = schema_counter_next(d, r->base, &n);
            base_schema(r, 0);
            if (has) { r->ebuf[i] = vb_v_l((vb_i32)n); r->new_counter = n; }
            continue;
        }
        if (c->type == dbBoolean && c->sfield) r->ebuf[i] = vb_v_bool(0);
        if (!c->defval || !*c->defval) continue;
        jbuf e = { 0 };
        char err[200];
        if (jet_expr(c->defval, &e, 0, err, sizeof err) == 0) {
            jbuf s = { 0 };
            jb_s(&s, "SELECT "); jb_put(&s, e.p, e.n);
            sqlite3_stmt *st = 0;
            if (sqlite3_prepare_v2(d->db, s.p, -1, &st, 0) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW) {
                vb_i32 m = vb_mark();
                vbvar v = jet_column(st, 0, c->type), cv;
                if (convert(c, v, &cv) == 0) vb_vset(&r->ebuf[i], cv);
                vb_release(m);
            }
            sqlite3_finalize(st);
            jb_free(&s);
        }
        jb_free(&e);
    }
}

/* the row again from its table (another session deleted it: gone) */
static int reload_row(drs *r, int idx)
{
    ddb *d = DB(r->db);
    rrow *w = &r->d->r[idx];
    int found = 1;
    jbuf s = { 0 };
    jb_s(&s, "SELECT ");
    int any = 0;
    for (int i = 0; i < r->ncols; i++) {
        if (!r->cols[i].sfield || !r->cols[i].stable || strcasecmp(r->cols[i].stable, r->base)) continue;
        if (any++) jb_s(&s, ", ");
        jb_qid(&s, r->cols[i].sfield, -1);
    }
    if (!any) { jb_free(&s); return 1; }
    jb_s(&s, " FROM "); base_q(&s, r); jb_s(&s, " WHERE rowid = ?1");
    sqlite3_stmt *st = 0;
    char *alt = 0;
    int iso = dao_iso_begin(d, s.p, r->bext, r->base, w->rid, &alt);
    int prc = sqlite3_prepare_v2(d->db, alt ? alt : s.p, -1, &st, 0);
    free(alt);
    if (prc == SQLITE_OK) {
        sqlite3_bind_int64(st, 1, w->rid);
        int rc = sqlite3_step(st);
        if (rc == SQLITE_DONE && J(r)) { found = 0; w->gone = 1; }
        if (rc == SQLITE_ROW) {
            vb_i32 m = vb_mark();
            for (int i = 0, k = 0; i < r->ncols; i++) {
                if (!r->cols[i].sfield || !r->cols[i].stable || strcasecmp(r->cols[i].stable, r->base)) continue;
                int nbk = r->cols[i].type == dbBoolean && sqlite3_column_type(st, k) == SQLITE_NULL && r->type != dbOpenSnapshot &&
                          dao_isam_nullbool(DB(r->db));
                vb_vset(&w->v[i], nbk ? vb_v_null() : jet_column(st, k, r->cols[i].type));
                k++;
            }
            vb_release(m);
        }
        sqlite3_finalize(st);
    }
    if (iso) dao_iso_end(d);
    jb_free(&s);
    return found;
}

static int vcmp(vbvar a, vbvar b);
static void sort_by_index(drs *r);
static int do_update2(drs *r);

/* phase 27: an Update of a shared file: the page locked for the write (AddNew: the last page; optimistic: the row's,
 * 3197 when another changed the row since the Edit); 0, 1 (a page to free after it), -1 raised */
static int update_lock(drs *r, long long *pg)
{
    ddb *d = DB(r->db);
    if (!shared_rs(r)) return 0;
    djl *jd = J(r);
    dao_jl_prepare(d, 1);
    if (r->editmode == dbEditAdd) {
        if (dao_deny_state(jd, r->base, 0, SRC)) { dao_raise(3027, SRC, "Cannot update.  Database or object is read-only."); return -1; }
        *pg = dao_page_new(jd, r->base);
        return dao_lock_page(jd, r->base, *pg, SRC) ? -1 : 1;
    }
    if (r->locked || !r->eorig) return 0;       /* (pessimistic: locked at Edit) */
    rrow *w = &r->d->r[r->cur];
    *pg = dao_page_of(jd, r->base, w->rid);
    if (dao_lock_page(jd, r->base, *pg, SRC)) return -1;
    reload_row(r, r->cur);
    int changed = w->gone;
    for (int i = 0; i < r->ncols && !changed; i++)
        if (r->cols[i].sfield && vcmp(w->v[i], r->eorig[i]) != 0) changed = 1;
    if (changed) {
        dao_unlock_page(jd, r->base, *pg);
        if (w->gone) dao_raise(3167, SRC, "Record is deleted.");
        else dao_raise(3197, SRC, "The Microsoft Jet database engine stopped the process because you and another user are attempting to change the same data at the same time.");
        return -1;
    }
    return 1;
}

static int do_update(drs *r)
{
    ddb *d = DB(r->db);
    if (!r->editmode) { dao_raise(3020, SRC, "Update or CancelUpdate without AddNew or Edit."); return -1; }
    long long lpg = 0;
    int lk = update_lock(r, &lpg);
    if (lk < 0) return -1;
    int res = do_update2(r);
    if (lk > 0) dao_unlock_page(J(r), r->base, lpg);
    return res;
}
static int do_update2(drs *r)
{
    ddb *d = DB(r->db);
    int rr = d->remote ? d->remote(d->remote_ctx, r, r->editmode == dbEditAdd ? 1 : 2) : 0;
    if (rr && rr != 2) return -1;               /* (2: done there, with an error raised: done here too) */
    jbuf s = { 0 };
    int n = 0;
    int *map = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(int));
    if (r->editmode == dbEditAdd) {
        jb_s(&s, "INSERT INTO "); base_q(&s, r); jb_s(&s, " (");
        for (int i = 0; i < r->ncols; i++) {
            rcol *c = &r->cols[i];
            if (!c->sfield || (!c->updatable && !(c->attrs & dbAutoIncrField))) continue;
            if (!r->edirty[i] && !(c->attrs & dbAutoIncrField) && (r->ebuf[i].vt == VT_NULL || r->ebuf[i].vt == VT_EMPTY)) continue;
            if (n) jb_s(&s, ", ");
            jb_qid(&s, c->sfield, -1);
            map[n++] = i;
        }
        if (!n) { jb_s(&s, ") DEFAULT VALUES"); s.p[s.n - 17] = ' '; }
        else {
            jb_s(&s, ") VALUES (");
            for (int k = 0; k < n; k++) jb_f(&s, "%s?%d", k ? ", " : "", k + 1);
            jb_s(&s, ")");
        }
        if (!n) { s.n = 0; jb_s(&s, "INSERT INTO "); base_q(&s, r); jb_s(&s, " DEFAULT VALUES"); }
    } else {
        jb_s(&s, "UPDATE "); base_q(&s, r); jb_s(&s, " SET ");
        for (int i = 0; i < r->ncols; i++) {
            if (!r->edirty[i]) continue;
            if (n) jb_s(&s, ", ");
            jb_qid(&s, r->cols[i].sfield, -1); jb_f(&s, " = ?%d", n + 1);
            map[n++] = i;
        }
        jb_f(&s, " WHERE rowid = ?%d", n + 1);
        if (!n) { jb_free(&s); free(map); edit_clear(r); r->lastmod = r->cur; return 0; }
    }
    sqlite3_stmt *st = 0;
    int rc = sqlite3_prepare_v2(d->db, s.p, -1, &st, 0);
    jb_free(&s);
    if (rc != SQLITE_OK) { free(map); dao_raise_sqlite(d, rc, SRC); return -1; }
    for (int k = 0; k < n; k++) jet_bind(st, k + 1, r->ebuf[map[k]], r->cols[map[k]].type);
    if (r->editmode == dbEditInProgress) sqlite3_bind_int64(st, n + 1, r->d->r[r->cur].rid);
    rc = sqlite3_step(st);
    char emsg[1024]; int enr = 0;
    if (rc != SQLITE_DONE) enr = jet_sqlite_error(d->db, rc, emsg, sizeof emsg);
    sqlite3_finalize(st);
    free(map);
    if (rc != SQLITE_DONE) { dao_raise(enr, SRC, "%s", emsg); return -1; }
    r->mirror_ok = 0;
    if (r->editmode == dbEditAdd) {
        sqlite3_int64 rid = sqlite3_last_insert_rowid(d->db);
        int had_all = r->reached >= r->d->n;
        rrow *w = data_add(r->d);
        w->v = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(vbvar));
        w->rid = rid;
        for (int i = 0; i < r->ncols; i++) vb_vset(&w->v[i], r->ebuf[i]);
        int idx = r->d->n - 1;
        reload_row(r, idx);
        if (had_all) r->reached = r->d->n; else r->added++;
        r->lastmod = idx;
        if (r->type == dbOpenTable && r->nix) {
            sqlite3_int64 cur_rid = alive(r, r->cur) ? r->d->r[r->cur].rid : 0;
            sort_by_index(r);
            for (int i = 0; i < r->d->n; i++) {
                if (r->d->r[i].rid == rid) r->lastmod = i;
                if (cur_rid && r->d->r[i].rid == cur_rid) r->cur = i;
            }
        }
    } else {
        reload_row(r, r->cur);
        r->lastmod = r->cur;
    }
    edit_clear(r);
    return rr == 2 ? -1 : 0;
}

static int do_delete2(drs *r);
static int do_delete(drs *r)
{
    if (check_updatable(r) || need_current(r, SRC)) return -1;
    if (!shared_rs(r)) return do_delete2(r);
    ddb *d = DB(r->db);
    rrow *w = &r->d->r[r->cur];
    if (w->gone) { dao_raise(3167, SRC, "Record is deleted."); return -1; }
    djl *jd = J(r);
    if (dao_deny_state(jd, r->base, 0, SRC)) { dao_raise(3027, SRC, "Cannot update.  Database or object is read-only."); return -1; }
    dao_jl_prepare(d, 1);
    long long pg = dao_page_of(jd, r->base, w->rid);
    if (dao_lock_page(jd, r->base, pg, SRC)) return -1;
    int res = do_delete2(r);
    dao_unlock_page(jd, r->base, pg);
    return res;
}
static int do_delete2(drs *r)
{
    if (check_updatable(r) || need_current(r, SRC)) return -1;
    ddb *d = DB(r->db);
    int rr = d->remote ? d->remote(d->remote_ctx, r, 3) : 0;
    if (rr && rr != 2) return -1;
    jbuf s = { 0 };
    jb_s(&s, "DELETE FROM "); base_q(&s, r); jb_s(&s, " WHERE rowid = ?1");
    sqlite3_stmt *st = 0;
    int rc = sqlite3_prepare_v2(d->db, s.p, -1, &st, 0);
    jb_free(&s);
    if (rc != SQLITE_OK) { dao_raise_sqlite(d, rc, SRC); return -1; }
    sqlite3_bind_int64(st, 1, r->d->r[r->cur].rid);
    rc = sqlite3_step(st);
    char emsg[1024]; int enr = 0;
    if (rc != SQLITE_DONE) enr = jet_sqlite_error(d->db, rc, emsg, sizeof emsg);
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) { dao_raise(enr, SRC, "%s", emsg); return -1; }
    r->d->r[r->cur].del = 1;
    edit_clear(r);
    r->mirror_ok = 0;
    return rr == 2 ? -1 : 0;
}

/* ---------------------------------------------------------------- moving */
static int count(drs *r)
{
    if (r->type == dbOpenTable) {
        /* a dBASE table: the records of its file, the deleted ones too (VB6 oracle DEV-28 i4) */
        int nf = dao_isam_db(DB(r->db)) ? dao_isam_nfile(DB(r->db), r->base ? r->base : r->source) : 0;
        return nf > 0 ? nf : n_alive(r);
    }
    int k = 0;
    for (int i = 0; i < r->reached && i < r->d->n; i++) if (!r->d->r[i].del) k++;
    return k + r->added;
}
static int abs_pos(drs *r)
{
    if (!alive(r, r->cur)) return -1;
    int k = 0;
    for (int i = 0; i < r->cur; i++) if (!r->d->r[i].del) k++;
    return k;
}
static void move_to(drs *r, int i)
{
    if (r->editmode) edit_clear(r);
    r->cur = i;
    reach(r);
    /* a dynaset reads the record again when it comes to it: what other connections changed (Jet; VB6 oracle
     * f_dfmt: the Data control sees a change of the ADO Data control) */
    if (r->type == dbOpenDynaset && r->base && alive(r, i)) reload_row(r, i);
}
static int do_move(drs *r, int n)
{
    if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return -1; }
    if (n_alive(r) == 0) { dao_raise(3021, SRC, "No current record."); return -1; }
    if (n == 0) { if (!alive(r, r->cur)) { dao_raise(3021, SRC, "No current record."); return -1; } return 0; }
    if (n > 0 && is_eof(r)) { dao_raise(3021, SRC, "No current record."); return -1; }
    if (n < 0 && is_bof(r)) { dao_raise(3021, SRC, "No current record."); return -1; }
    int i = r->cur;
    if (n > 0) {
        while (n > 0) { i++; if (i >= r->d->n) break; if (!r->d->r[i].del) n--; }
        if (i >= r->d->n) { if (r->editmode) edit_clear(r); r->cur = r->d->n; r->reached = r->d->n; return 0; }
    } else {
        while (n < 0) { i--; if (i < 0) break; if (!r->d->r[i].del) n++; }
        if (i < 0) { if (r->editmode) edit_clear(r); r->cur = -1; return 0; }
    }
    move_to(r, i);
    return 0;
}

static vbvar bookmark_of(int idx)
{
    vbarr a; memset(&a, 0, sizeof a);
    vb_adim(&a, 1, VBA_PLAIN, 0, 1, 0, 3);
    vb_u32 v = (vb_u32)(idx + 1);
    memcpy(a.data, &v, 4);
    vbvar r = vb_v_arr(&a, VT_UI1);
    vb_afree(&a);
    return r;
}
static int bookmark_row(drs *r, vbvar v)
{
    if (!(v.vt & VT_ARRAY)) return -1;
    vb_i32 save = vb_errpend;
    vbarr *a = vb_v_arrptr(v);
    if (vb_errpend && !save) { vb_err_clear_pending(); return -1; }
    if (!a || !a->data || a->esz != 1 || a->n < 4) return -1;
    vb_u32 x; memcpy(&x, a->data, 4);
    int i = (int)x - 1;
    return i >= 0 && i < r->d->n ? i : -1;
}

/* ---------------------------------------------------------------- values compared as Jet does */
static int numeric_vt(int vt) { return vt == VT_I2 || vt == VT_I4 || vt == VT_R4 || vt == VT_R8 || vt == VT_CY || vt == VT_BOOL || vt == VT_UI1 || vt == VT_DATE; }
static int vc_lcid = 0x409, vc_jet4 = 1;      /* the sort order texts are compared in (the table's database) */
static void vcmp_order(drs *r)
{
    vc_lcid = 0x409; vc_jet4 = 1;
    if (r && r->db) dao_db_order(DB(r->db), &vc_lcid, &vc_jet4);
}
static int vcmp(vbvar a, vbvar b)
{
    int an = a.vt == VT_NULL || a.vt == VT_EMPTY, bn = b.vt == VT_NULL || b.vt == VT_EMPTY;
    if (an || bn) return an && bn ? 0 : an ? -1 : 1;
    vb_i32 m = vb_mark();
    int r;
    if (numeric_vt(a.vt) && numeric_vt(b.vt)) {
        double x = vb_v2d(a), y = vb_v2d(b);
        r = x < y ? -1 : x > y;
    } else if (numeric_vt(a.vt) && b.vt == VT_BSTR) {
        vb_i32 save = vb_errpend;
        double y = vb_v2d(b);
        if (vb_errpend && !save) { vb_err_clear_pending(); r = -1; }
        else { double x = vb_v2d(a); r = x < y ? -1 : x > y; }
    } else if (a.vt == VT_BSTR && numeric_vt(b.vt)) {
        r = -vcmp(b, a);
    } else {
        vbs x = vb_v2s(a), y = vb_v2s(b);
        char *xs = strdup(vb_stoutf8(x)), *ys = strdup(vb_stoutf8(y));
        r = jet_compare_text(vc_lcid, vc_jet4, xs, ys);     /* as the index orders them (d_jetsort) */
        free(xs); free(ys);
        r = r < 0 ? -1 : r > 0;
    }
    vb_release(m);
    return r;
}

static drs *sort_rs;
static int sort_cmp(const void *pa, const void *pb)
{
    const rrow *a = pa, *b = pb;
    drs *r = sort_rs;
    for (int k = 0; k < r->nix; k++) {
        int c = vcmp(a->v[r->ixcols[k]], b->v[r->ixcols[k]]);
        if (c) return r->ixdesc[k] ? -c : c;
    }
    return a->rid < b->rid ? -1 : a->rid > b->rid;
}
static void sort_by_index(drs *r)
{
    vcmp_order(r);
    sort_rs = r;
    qsort(r->d->r, (size_t)r->d->n, sizeof(rrow), sort_cmp);
    r->mirror_ok = 0;
}

static int set_index(drs *r, const char *name)
{
    if (r->type != dbOpenTable) { dao_raise(3251, SRC, "Operation is not supported for this type of object."); return -1; }
    ddb *d = DB(r->db);
    if (!*name) {
        free(r->index); r->index = 0; r->nix = 0;
        return 0;
    }
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(d->db, "SELECT name, fields FROM MSysLB_Indexes WHERE tbl = ?1 AND name = ?2", -1, &st, 0) != SQLITE_OK) return -1;
    sqlite3_bind_text(st, 1, r->base ? r->base : r->source, -1, SQLITE_STATIC);
    sqlite3_bind_text(st, 2, name, -1, SQLITE_STATIC);
    if (sqlite3_step(st) != SQLITE_ROW) {
        sqlite3_finalize(st);
        if (dao_isam_db(d) && dao_is_jet35(d)) dao_raise(3015, SRC, "'%s' isn't an index in this table.  Look in the Indexes collection of the TableDef object to determine the valid index names.", name);
        else if (dao_isam_db(d)) dao_raise(3015, SRC, "Index not found.");     /* (an ISAM: VB6 oracle DEV-28 i8) */
        else dao_raise(3800, SRC, "'%s' is not an index in this table.", name);
        return -1;
    }
    free(r->index); r->index = strdup((const char *)sqlite3_column_text(st, 0));
    char *fl = strdup((const char *)sqlite3_column_text(st, 1)), *save = 0;
    sqlite3_finalize(st);
    free(r->ixcols); free(r->ixdesc);
    r->ixcols = 0; r->ixdesc = 0; r->nix = 0;
    for (char *p = strtok_r(fl, ";", &save); p; p = strtok_r(0, ";", &save)) {
        int desc = *p == '-';
        if (*p == '+' || *p == '-') p++;
        int c = col_index(r, p);
        if (c < 0) continue;
        r->ixcols = realloc(r->ixcols, sizeof(int) * (size_t)(r->nix + 1));
        r->ixdesc = realloc(r->ixdesc, sizeof(int) * (size_t)(r->nix + 1));
        r->ixcols[r->nix] = c; r->ixdesc[r->nix] = desc; r->nix++;
    }
    free(fl);
    if (r->editmode) edit_clear(r);
    sort_by_index(r);
    r->cur = first_alive(r);
    return 0;
}

static int do_seek(drs *r, vb_i32 argc, vbvar *argv)
{
    if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return -1; }
    if (r->type != dbOpenTable) { dao_raise(3251, SRC, "Operation is not supported for this type of object."); return -1; }
    if (!r->index) { dao_raise(3019, SRC, "Operation invalid without a current index."); return -1; }
    if (argc < 2) { vb_raise(450); return -1; }
    char *op = dao_str(argv[0]);
    while (*op == ' ') op++;
    int kind;
    if (!strcmp(op, "=")) kind = 0;
    else if (!strcmp(op, ">=")) kind = 1;
    else if (!strcmp(op, ">")) kind = 2;
    else if (!strcmp(op, "<=")) kind = 3;
    else if (!strcmp(op, "<")) kind = 4;
    else { dao_raise(3001, SRC, "Invalid argument."); return -1; }
    int nk = argc - 1 < r->nix ? argc - 1 : r->nix;
    if (r->editmode) edit_clear(r);
    vcmp_order(r);
    int found = -1;
    if (kind <= 2) {
        for (int i = 0; i < r->d->n && found < 0; i++) {
            if (r->d->r[i].del) continue;
            int c = 0;
            for (int k = 0; k < nk && !c; k++) { c = vcmp(r->d->r[i].v[r->ixcols[k]], argv[k + 1]); if (r->ixdesc[k]) c = -c; }
            if ((kind == 0 && c == 0) || (kind == 1 && c >= 0) || (kind == 2 && c > 0)) found = i;
        }
    } else {
        for (int i = r->d->n - 1; i >= 0 && found < 0; i--) {
            if (r->d->r[i].del) continue;
            int c = 0;
            for (int k = 0; k < nk && !c; k++) { c = vcmp(r->d->r[i].v[r->ixcols[k]], argv[k + 1]); if (r->ixdesc[k]) c = -c; }
            if ((kind == 3 && c <= 0) || (kind == 4 && c < 0)) found = i;
        }
    }
    r->nomatch = found < 0;
    if (found >= 0) move_to(r, found);
    return 0;
}

/* ---------------------------------------------------------------- Find: the rows in a memory database */
static int build_mirror(drs *r)
{
    if (r->mirror && r->mirror_ok) return 0;
    mirror_drop(r);
    if (sqlite3_open(":memory:", &r->mirror) != SQLITE_OK) return -1;
    jet_register(r->mirror);
    jbuf s = { 0 };
    jb_s(&s, "CREATE TABLE rs (_pos INTEGER PRIMARY KEY");
    for (int i = 0; i < r->ncols; i++) {
        jb_s(&s, ", "); jb_qid(&s, r->cols[i].name, -1);
        if (r->cols[i].type == dbText || r->cols[i].type == dbMemo) jb_s(&s, " TEXT COLLATE NOCASE");
        if (r->cols[i].sfield && strcasecmp(r->cols[i].sfield, r->cols[i].name)) {
            /* the field's own name works too when it is shown as T.Name */
        }
    }
    jb_s(&s, ")");
    int rc = sqlite3_exec(r->mirror, s.p, 0, 0, 0);
    s.n = 0;
    if (rc == SQLITE_OK) {
        jb_s(&s, "INSERT INTO rs VALUES (?1");
        for (int i = 0; i < r->ncols; i++) jb_f(&s, ", ?%d", i + 2);
        jb_s(&s, ")");
        sqlite3_stmt *st = 0;
        rc = sqlite3_prepare_v2(r->mirror, s.p, -1, &st, 0);
        if (rc == SQLITE_OK) {
            sqlite3_exec(r->mirror, "BEGIN", 0, 0, 0);
            for (int i = 0; i < r->d->n; i++) {
                if (r->d->r[i].del) continue;
                vb_i32 m = vb_mark();
                sqlite3_bind_int(st, 1, i);
                for (int k = 0; k < r->ncols; k++) jet_bind(st, k + 2, r->d->r[i].v[k], 0);
                sqlite3_step(st);
                sqlite3_reset(st);
                vb_release(m);
            }
            sqlite3_exec(r->mirror, "COMMIT", 0, 0, 0);
            sqlite3_finalize(st);
        }
    }
    jb_free(&s);
    r->mirror_ok = rc == SQLITE_OK;
    return rc == SQLITE_OK ? 0 : -1;
}

static int criteria_error(sqlite3 *db, int rc, const char *crit)
{
    const char *m = sqlite3_errmsg(db);
    if (rc == SQLITE_ERROR && !strncmp(m, "no such column: ", 16)) {
        char nm[256];
        const char *n = m + 16;
        if (*n == '"') { const char *e = strchr(n + 1, '"'); snprintf(nm, sizeof nm, "%.*s", e ? (int)(e - n - 1) : 0, n + 1); }
        else { const char *dot = strrchr(n, '.'); snprintf(nm, sizeof nm, "%s", dot ? dot + 1 : n); }
        dao_raise(3070, SRC, "The Microsoft Jet database engine does not recognize '%s' as a valid field name or expression.", nm);
    } else if (m[0] == '#') {
        int num = atoi(m + 1);
        const char *t = strchr(m, ' ');
        dao_raise(num, SRC, "%s", t ? t + 1 : "");
    } else dao_raise(3077, SRC, "Syntax error in expression.");
    (void)crit;
    return -1;
}

static int do_find(drs *r, int how, vbvar crit)
{
    if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return -1; }
    if (r->type == dbOpenTable || r->type == dbOpenForwardOnly) { dao_raise(3251, SRC, "Operation is not supported for this type of object."); return -1; }
    char *c = dao_str(crit);
    jbuf e = { 0 };
    char err[400];
    int en = jet_expr(c, &e, 1, err, sizeof err);
    if (en) { jb_free(&e); dao_raise(en == 3075 ? 3077 : en, SRC, "%s", en == 3075 ? "Syntax error in expression." : err); return -1; }
    if (build_mirror(r)) { jb_free(&e); dao_raise(3001, SRC, "Invalid argument."); return -1; }
    jbuf s = { 0 };
    jb_s(&s, "SELECT _pos FROM rs WHERE (");
    jb_put(&s, e.p, e.n);
    jb_s(&s, ")");
    int start = r->cur;
    if (how == 2) jb_f(&s, " AND _pos > %d ORDER BY _pos LIMIT 1", start);
    else if (how == 3) jb_f(&s, " AND _pos < %d ORDER BY _pos DESC LIMIT 1", start);
    else if (how == 0) jb_s(&s, " ORDER BY _pos LIMIT 1");
    else jb_s(&s, " ORDER BY _pos DESC LIMIT 1");
    jb_free(&e);
    sqlite3_stmt *st = 0;
    int rc = sqlite3_prepare_v2(r->mirror, s.p, -1, &st, 0);
    jb_free(&s);
    if (rc != SQLITE_OK) return criteria_error(r->mirror, rc, c);
    rc = sqlite3_step(st);
    int found = -1;
    if (rc == SQLITE_ROW) found = sqlite3_column_int(st, 0);
    else if (rc != SQLITE_DONE) { sqlite3_finalize(st); return criteria_error(r->mirror, rc, c); }
    sqlite3_finalize(st);
    if (r->editmode) edit_clear(r);
    r->nomatch = found < 0;
    if (found >= 0) move_to(r, found);
    else if (how == 0) { int f = first_alive(r); if (f >= 0) move_to(r, f); }
    else if (how == 1) { int l = last_alive(r); if (l >= 0) move_to(r, l); }
    return 0;
}

/* ---------------------------------------------------------------- Clone, Requery, OpenRecordset */
static vbobj do_clone(drs *r)
{
    drs *c = (drs *)vb_onew(&vb_cls_dao_recordset);
    c->db = r->db; vb_oaddref(r->db);
    c->type = r->type; c->options = r->options; c->lockedits = r->lockedits;
    c->source = sdup(r->source); c->sqlite = sdup(r->sqlite); c->base = sdup(r->base); c->bext = r->bext;
    c->ncols = r->ncols;
    c->cols = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(rcol));
    for (int i = 0; i < r->ncols; i++) {
        c->cols[i] = r->cols[i];
        c->cols[i].name = sdup(r->cols[i].name); c->cols[i].stable = sdup(r->cols[i].stable);
        c->cols[i].sfield = sdup(r->cols[i].sfield); c->cols[i].defval = sdup(r->cols[i].defval);
    }
    c->d = r->d; r->d->refs++;
    c->cur = first_alive(r);
    c->reached = r->d->n;
    c->lastmod = -1;
    vb_sset(&c->filter, vb_sfromutf8("")); vb_sset(&c->sort, vb_sfromutf8(""));
    if (r->index) {
        c->index = strdup(r->index);
        c->nix = r->nix;
        c->ixcols = malloc(sizeof(int) * (size_t)(r->nix ? r->nix : 1)); memcpy(c->ixcols, r->ixcols, sizeof(int) * (size_t)r->nix);
        c->ixdesc = malloc(sizeof(int) * (size_t)(r->nix ? r->nix : 1)); memcpy(c->ixdesc, r->ixdesc, sizeof(int) * (size_t)r->nix);
    }
    make_fields(c);
    if (r->nlt) {                               /* (phase 27: the tables it reads are in use while it is open) */
        char m[300];
        c->lt = malloc(sizeof(char *) * (size_t)r->nlt);
        c->ltx = malloc(sizeof(int) * (size_t)r->nlt);
        for (int i = 0; i < r->nlt; i++) {
            c->lt[i] = strdup(r->lt[i]); c->ltx[i] = r->ltx ? r->ltx[i] : 0;
            djl *j = dao_jl_of(DB(r->db), c->ltx[i]);
            if (j) jl_table(j->s, c->lt[i], 0, m, sizeof m);
        }
        c->nlt = r->nlt;
    }
    coll_add(DB(r->db)->rss, (vbobj)c);
    vb_orelease((vbobj)c);                      /* (Recordsets does not keep it: closed when the program lets it go) */
    return (vbobj)c;
}

static int do_requery(drs *r)
{
    if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return -1; }
    if (r->xtab || r->xnamed) {                 /* a crosstab (or a query of one): Jet has no Requery (d_xtab26b) */
        dao_raise(3251, SRC, "Operation is not supported for this type of object.");
        return -1;
    }
    ddb *d = DB(r->db);
    edit_clear(r);
    mirror_drop(r);
    data_release(r->d, r->ncols);
    r->d = calloc(1, sizeof(rdata));
    r->d->refs = 1;
    /* the parameters again from the QueryDef */
    vbvar *vals = 0; int nb = 0;
    if (r->parent_qd) {
        dqd *q = (dqd *)vb_oid(r->parent_qd);
        const char *params[64]; int np = 0;
        static char buf[64][256];
        for (int k = 0; k < q->params->n && np < 63; k++) {
            const char *pn = ((dpar *)q->params->items[k])->name;
            size_t pl = strlen(pn);
            (void)pl; dao_param_plain(pn, buf[np], 256); pn = buf[np];
            params[np++] = pn;
        }
        params[np] = 0;
        jsql j;
        if (dao_translate(DB(r->db), q->sql, &j, np ? params : 0) == 0) { param_values(&j, r->parent_qd, &vals); nb = j.nbinds; }
        jsql_free(&j);
    }
    int rc = fill(r, d, r->sqlite, nb, vals);
    free(vals);
    if (rc != SQLITE_OK) { dao_raise_sqlite(d, rc, SRC); return -1; }
    if (r->nix) sort_by_index(r);
    r->cur = first_alive(r);
    r->reached = 0; r->added = 0;
    if (r->cur >= 0) reach(r);
    if (r->type == dbOpenTable || sorted_sql(d, r->base, r->sqlite)) r->reached = r->d->n;
    return 0;
}

/* Sort "Born DESC, Name" as SQLite ORDER BY */
static int sort_sql(const char *sort, jbuf *out, char *err, int cap)
{
    const char *p = sort;
    int first = 1;
    while (*p) {
        const char *b = p;
        int depth = 0; char q = 0;
        while (*p && (depth || q || *p != ',')) {
            if (q) { if (*p == q) q = 0; }
            else if (*p == '\'' || *p == '"') q = *p;
            else if (*p == '[') { while (*p && *p != ']') p++; if (!*p) break; }
            else if (*p == '(') depth++;
            else if (*p == ')') depth--;
            p++;
        }
        char part[512]; snprintf(part, sizeof part, "%.*s", (int)(p - b), b);
        if (*p == ',') p++;
        int n = (int)strlen(part);
        while (n && isspace((unsigned char)part[n - 1])) part[--n] = 0;
        int desc = 0;
        if (n > 5 && !strcasecmp(part + n - 5, " desc")) { desc = 1; part[n - 5] = 0; }
        else if (n > 4 && !strcasecmp(part + n - 4, " asc")) part[n - 4] = 0;
        jbuf e = { 0 };
        int en = jet_expr(part, &e, 0, err, cap);
        if (en) { jb_free(&e); return en; }
        if (!first) jb_s(out, ", ");
        jb_put(out, e.p, e.n);
        if (desc) jb_s(out, " DESC");
        jb_free(&e);
        first = 0;
    }
    return 0;
}

static vbobj do_openrs(drs *r, int type)
{
    if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return 0; }
    ddb *d = DB(r->db);
    jbuf s = { 0 };
    char err[400];
    jb_s(&s, "SELECT * FROM ("); jb_s(&s, r->sqlite); jb_s(&s, ")");
    if (r->filter.len) {
        jbuf e = { 0 };
        int en = jet_expr(vb_stoutf8(r->filter), &e, 1, err, sizeof err);
        if (en) { jb_free(&e); jb_free(&s); dao_raise(en, SRC, "%s", err); return 0; }
        jb_s(&s, " WHERE "); jb_put(&s, e.p, e.n);
        jb_free(&e);
    }
    if (r->sort.len) {
        jbuf o = { 0 };
        int en = sort_sql(vb_stoutf8(r->sort), &o, err, sizeof err);
        if (en) { jb_free(&o); jb_free(&s); dao_raise(en, SRC, "%s", err); return 0; }
        jb_s(&s, " ORDER BY "); jb_put(&s, o.p, o.n);
        jb_free(&o);
    }
    if (!type) type = r->type == dbOpenTable ? dbOpenDynaset : r->type;
    vbvar *vals = 0; int nb = 0;
    if (r->parent_qd) {
        dqd *q = (dqd *)vb_oid(r->parent_qd);
        const char *params[64]; int np = 0;
        static char buf[64][256];
        for (int k = 0; k < q->params->n && np < 63; k++) {
            const char *pn = ((dpar *)q->params->items[k])->name;
            size_t pl = strlen(pn);
            (void)pl; dao_param_plain(pn, buf[np], 256); pn = buf[np];
            params[np++] = pn;
        }
        params[np] = 0;
        jsql j;
        if (dao_translate(DB(r->db), q->sql, &j, np ? params : 0) == 0) { param_values(&j, r->parent_qd, &vals); nb = j.nbinds; }
        jsql_free(&j);
    }
    jctype *ct = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(jctype));
    for (int i = 0; i < r->ncols; i++) { snprintf(ct[i].name, sizeof ct[i].name, "%s", r->cols[i].name); ct[i].type = r->cols[i].type; }
    pend_ct = ct; pend_nct = r->ncols;
    pend_bext = r->bext;
    vbobj o = rs_open_sqlite(d, s.p, type == dbOpenSnapshot ? 0 : r->base, type, r->source, nb, vals);
    pend_bext = 0;
    pend_ct = 0; pend_nct = 0;
    free(ct);
    free(vals);
    jb_free(&s);
    if (o) {
        drs *n = (drs *)o;
        for (int i = 0; i < n->ncols && i < r->ncols; i++) n->cols[i].updatable = r->cols[i].updatable && type != dbOpenSnapshot;
    }
    return o;
}

/* GetRows: a Variant array (field, row) from the current record on */
static vbvar do_getrows(drs *r, int n)
{
    if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return vb_v_empty(); }
    int rows = 0;
    int idx[4096];
    int i = r->cur;
    if (i < 0) i = first_alive(r);
    for (; i >= 0 && i < r->d->n && rows < n && rows < 4096; i++) if (!r->d->r[i].del) idx[rows++] = i;
    vbarr a; memset(&a, 0, sizeof a);
    if (!rows) { vb_aempty(&a, sizeof(vbvar), VBA_VAR); }
    else {
        vb_adim(&a, sizeof(vbvar), VBA_VAR, 0, 2, 0, r->ncols - 1, 0, rows - 1);
        for (int k = 0; k < rows; k++)
            for (int c = 0; c < r->ncols; c++) vb_vset((vbvar *)vb_aelem(&a, 2, c, k), r->d->r[idx[k]].v[c]);
    }
    vbvar v = vb_v_arr(&a, VT_VARIANT);
    vb_afree(&a);
    if (rows) {
        int last = idx[rows - 1];
        int nx = last + 1;
        while (nx < r->d->n && r->d->r[nx].del) nx++;
        r->cur = nx;
        if (nx < r->d->n) reach(r); else r->reached = r->d->n;
    }
    return v;
}

/* ---------------------------------------------------------------- a Data control watching */
enum { ACT_CANCEL = 0, ACT_FIRST = 1, ACT_PREV, ACT_NEXT, ACT_LAST, ACT_ADDNEW, ACT_UPDATE, ACT_DELETE, ACT_FIND,
       ACT_BOOKMARK, ACT_CLOSE, ACT_UNLOAD };
/* Validate: 0 to go on, 1 if the program cancelled the action */
static int validate(drs *r, int action)
{
    if (!r->watch) return 0;
    int cancel = 0;
    vbobj keep = (vbobj)r;
    vb_oaddref(keep);
    r->watch(r->watch_ctx, 1, action, &cancel);
    vb_orelease(keep);
    return cancel || vb_errpend;
}
static void reposition(drs *r)
{
    if (!r->watch) return;
    vbobj keep = (vbobj)r;
    vb_oaddref(keep);
    r->watch(r->watch_ctx, 2, 0, 0);
    vb_orelease(keep);
}
/* the rows changed and the recordset did not move (Delete): the grids bound to the Data control read them */
static void rows_changed(drs *r, int action)
{
    if (!r->watch) return;
    vbobj keep = (vbobj)r;
    vb_oaddref(keep);
    r->watch(r->watch_ctx, 3, action, 0);
    vb_orelease(keep);
}

/* ---------------------------------------------------------------- members */
static int name_is(const char *a, const char *b) { return !strcmp(a, b); }

static int rs_compat_member(vbobj o, drs *r, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vbvar *out);
vbvar rs_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    drs *r = RS(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    dao_src = SRC;
    /* rs("Name"), rs!Name, rs(0): the default member is Fields */
    if (name_is(name, "fields") || name_is(name, "")) {
        if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return vb_v_empty(); }
        if (argc == 0 || (set && argc == 1)) {
            if (set) { vb_raise(450); return vb_v_empty(); }
            return dao_retobj((vbobj)r->fields);
        }
        vbvar key = argv[0];
        int col;
        if (key.vt == VT_BSTR) col = col_index(r, dao_str(key));
        else { col = vb_v2l(key); if (col >= r->ncols) col = -1; }
        if (col < 0) { dao_raise(3265, "DAO.Fields", "Item not found in this collection."); return vb_v_empty(); }
        if (set) { rs_field_let(r, col, vb_v_letval(argv[argc - 1])); return vb_v_empty(); }
        if (argc == 1) return dao_retobj(r->fields->items[col]);
        vb_raise(450);
        return vb_v_empty();
    }
    if (name_is(name, "close")) {              /* (closed already: 3420, VB6 oracle DEV-27 l4) */
        if (r->closed) { dao_raise(3420, SRC, "Object invalid or no longer set."); return vb_v_empty(); }
        rs_close(r);
        return vb_v_empty();
    }
    if (r->closed && !name_is(name, "name")) { dao_raise(3420, SRC, "Object invalid or no longer set."); return vb_v_empty(); }
    { vbvar cv; if (rs_compat_member(o, r, name, kind, argc, argv, &cv)) return cv; }   /* DAO 2.x (phase 43) */
    if (name_is(name, "bof")) return vb_v_bool(is_bof(r) ? -1 : 0);
    if (name_is(name, "eof")) return vb_v_bool(is_eof(r) ? -1 : 0);
    if (name_is(name, "recordcount")) return vb_v_l(count(r));
    if (name_is(name, "type")) return vb_v_i((vb_i16)r->type);
    if (name_is(name, "name")) {
        const char *n = r->source ? r->source : "";
        char buf[257]; snprintf(buf, sizeof buf, "%s", n);
        return dao_vstr(buf);
    }
    if (name_is(name, "updatable")) return vb_v_bool(r->base && r->type != dbOpenSnapshot && r->type != dbOpenForwardOnly && !DB(r->db)->ro ? -1 : 0);
    if (name_is(name, "editmode")) return vb_v_i((vb_i16)r->editmode);
    if (name_is(name, "nomatch")) return vb_v_bool(r->nomatch ? -1 : 0);
    if (name_is(name, "bookmarkable")) return vb_v_bool(-1);
    if (name_is(name, "transactions")) return vb_v_bool(r->type != dbOpenSnapshot ? -1 : 0);
    if (name_is(name, "restartable")) return vb_v_bool(-1);
    if (name_is(name, "lockedits")) {     /* True: pessimistic (Jet's default, VB6 d_dao4); the LockEdits argument of
                                             OpenRecordset: dbPessimistic 2, dbOptimistic 3 ... */
        if (set) { r->lockedits = vb_v2bool(argv[argc - 1]) != 0 ? 2 : 3; return vb_v_empty(); }
        return vb_v_bool(r->lockedits == 0 || r->lockedits == 2 ? -1 : 0);
    }
    if (name_is(name, "validationrule") || name_is(name, "validationtext")) return dao_vstr("");
    if (name_is(name, "cachesize")) return vb_v_l(0);
    if (name_is(name, "stillexecuting")) return vb_v_bool(0);
    if (name_is(name, "absoluteposition")) {
        if (set) {
            vb_i32 p = vb_v2l(argv[argc - 1]);
            int k = -1;
            if (p >= 0) for (int i = 0; i < r->d->n; i++) if (!r->d->r[i].del && ++k == p) { move_to(r, i); return vb_v_empty(); }
            dao_raise(3001, SRC, "Invalid argument.");
            return vb_v_empty();
        }
        return vb_v_l(abs_pos(r));
    }
    if (name_is(name, "percentposition")) {
        int n = count(r);
        if (set) {
            double pc = vb_v2d(argv[argc - 1]);
            int tot = n_alive(r), target = (int)(pc * tot / 100.0);
            if (target >= tot) target = tot - 1;
            int k = -1;
            for (int i = 0; i < r->d->n; i++) if (!r->d->r[i].del && ++k == target) { move_to(r, i); break; }
            return vb_v_empty();
        }
        int p = abs_pos(r);
        return vb_v_f(p < 0 || n == 0 ? 0.0f : (float)(p * 100.0 / n));
    }
    if (name_is(name, "bookmark")) {
        if (set) {
            int i = bookmark_row(r, argv[argc - 1]);
            if (i < 0 || r->d->r[i].del) { dao_raise(3159, SRC, "Not a valid bookmark."); return vb_v_empty(); }
            if (validate(r, ACT_BOOKMARK)) return vb_v_empty();
            move_to(r, i);
            reposition(r);
            return vb_v_empty();
        }
        if (!alive(r, r->cur)) { dao_raise(3021, SRC, "No current record."); return vb_v_empty(); }
        return bookmark_of(r->cur);
    }
    if (name_is(name, "lastmodified")) {
        if (r->lastmod < 0) { dao_raise(3021, SRC, "No current record."); return vb_v_empty(); }
        return bookmark_of(r->lastmod);
    }
    if (name_is(name, "index")) {
        if (set && r->type == dbOpenTable && !r->base && dao_isam_xbase(DB(r->db))) {   /* (Jet 3.5 Visual FoxPro) */
            dao_raise(3219, SRC, "Invalid operation.");
            return vb_v_empty();
        }
        if (set) { set_index(r, dao_str(argv[argc - 1])); return vb_v_empty(); }
        if (r->type != dbOpenTable) { dao_raise(3251, SRC, "Operation is not supported for this type of object."); return vb_v_empty(); }
        return dao_vstr(r->index ? r->index : "");
    }
    if (name_is(name, "filter") || name_is(name, "sort")) {
        vbs *t = name[0] == 'f' ? &r->filter : &r->sort;
        if (set) { vbs s = vb_v2s(argv[argc - 1]); if (!vb_errpend) vb_sset(t, s); return vb_v_empty(); }
        return vb_v_s(vb_scopy(*t));
    }
    if (name_is(name, "datecreated") || name_is(name, "lastupdated")) return vb_v_date(vb_now());
    /* methods */
    if (name_is(name, "movefirst") || name_is(name, "movelast")) {
        if (n_alive(r) == 0) { dao_raise(3021, SRC, "No current record."); return vb_v_empty(); }
        if (validate(r, name[4] == 'f' ? ACT_FIRST : ACT_LAST)) return vb_v_empty();
        move_to(r, name[4] == 'f' ? first_alive(r) : last_alive(r));
        if (name[4] == 'l') r->reached = r->d->n;
        reposition(r);
        return vb_v_empty();
    }
    if (name_is(name, "movenext") || name_is(name, "moveprevious")) {
        int fwd = name[4] == 'n';
        if (r->watch && ((fwd && is_eof(r)) || (!fwd && is_bof(r)) || n_alive(r) == 0)) { do_move(r, fwd ? 1 : -1); return vb_v_empty(); }
        if (validate(r, fwd ? ACT_NEXT : ACT_PREV)) return vb_v_empty();
        if (do_move(r, fwd ? 1 : -1) == 0) reposition(r);
        return vb_v_empty();
    }
    if (name_is(name, "move")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vb_i32 n = vb_v2l(argv[0]);
        if (argc > 1 && !dao_missing(argc, argv, 1)) {
            int i = bookmark_row(r, argv[1]);
            if (i < 0) { dao_raise(3159, SRC, "Not a valid bookmark."); return vb_v_empty(); }
            r->cur = i;
        }
        if (validate(r, n > 0 ? ACT_NEXT : ACT_PREV)) return vb_v_empty();
        if (do_move(r, n) == 0) reposition(r);
        return vb_v_empty();
    }
    if (name_is(name, "addnew")) {
        if (check_updatable(r)) return vb_v_empty();
        if (shared_rs(r) && dao_deny_state(J(r), r->base, 0, SRC)) {   /* another program's dbDenyWrite (VB6 oracle l4) */
            dao_raise(3027, SRC, "Cannot update.  Database or object is read-only.");
            return vb_v_empty();
        }
        if (validate(r, ACT_ADDNEW)) return vb_v_empty();
        edit_begin(r, 1);
        defaults(r);
        reposition(r);
        return vb_v_empty();
    }
    if (name_is(name, "edit")) {
        if (check_updatable(r) || need_current(r, SRC)) return vb_v_empty();
        if (dao_isam_noedit(DB(r->db), r->base ? r->base : r->source)) return vb_v_empty();   /* (Lotus: 3164) */
        if (r->editmode) edit_clear(r);
        if (edit_lock(r)) return vb_v_empty();  /* (phase 27: the page locked, the row as it is now) */
        int lk = r->locked; long long pg = r->lpage;
        r->locked = 0;
        edit_begin(r, 0);
        r->locked = lk; r->lpage = pg;
        if (shared_rs(r) && r->lockedits != 0 && r->lockedits != 2) {   /* optimistic: the row as it was, for Update */
            r->eorig = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(vbvar));
            for (int i = 0; i < r->ncols; i++) vb_vset(&r->eorig[i], r->d->r[r->cur].v[i]);
        }
        return vb_v_empty();
    }
    if (name_is(name, "update")) {
        int em = r->editmode;
        if (em && validate(r, ACT_UPDATE)) return vb_v_empty();
        int fl = 0;
        if (do_update(r) == 0) { isam_from_rs = 1; fl = dao_isam_flush(DB(r->db)); isam_from_rs = 0; }
        if (fl) return vb_v_empty();               /* (an ISAM: to its file) */
        /* AddNew: back to the record before it (VB6 oracle f_data); Edit: the same record again, its new values
         * (VB6 oracle f_dbgrid: Validate 6, then Reposition) */
        if (em && !vb_errpend) reposition(r);
        return vb_v_empty();
    }
    if (name_is(name, "cancelupdate")) {       /* nothing to cancel: 3020 (VB6 oracle f_xtab26) */
        if (!r->editmode && !r->closed) { dao_raise(3020, SRC, "Update or CancelUpdate without AddNew or Edit."); return vb_v_empty(); }
        edit_clear(r);
        return vb_v_empty();
    }
    if (name_is(name, "delete")) {
        if (alive(r, r->cur) && validate(r, ACT_DELETE)) return vb_v_empty();
        if (do_delete(r) == 0) { rows_changed(r, ACT_DELETE); dao_isam_flush(DB(r->db)); }
        return vb_v_empty();
    }
    if (name_is(name, "findfirst") || name_is(name, "findlast") || name_is(name, "findnext") || name_is(name, "findprevious")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int how = name[4] == 'f' ? 0 : name[4] == 'l' ? 1 : name[4] == 'n' ? 2 : 3;
        if (validate(r, ACT_FIND)) return vb_v_empty();
        int before = r->cur;
        if (do_find(r, how, argv[0]) == 0 && (r->cur != before || !r->nomatch)) reposition(r);
        return vb_v_empty();
    }
    if (name_is(name, "seek")) { do_seek(r, argc, argv); return vb_v_empty(); }
    if (name_is(name, "clone")) return dao_retobj(do_clone(r));
    if (name_is(name, "requery")) { if (do_requery(r) == 0) reposition(r); return vb_v_empty(); }
    if (name_is(name, "openrecordset")) {
        vbobj n = do_openrs(r, argc > 0 && !dao_missing(argc, argv, 0) ? vb_v2l(argv[0]) : 0);
        return n ? dao_retobj(n) : vb_v_empty();
    }
    if (name_is(name, "getrows")) return do_getrows(r, argc > 0 && !dao_missing(argc, argv, 0) ? vb_v2l(argv[0]) : 1);
    if (name_is(name, "fillcache") || name_is(name, "cancel")) return vb_v_empty();
    if (name_is(name, "properties")) return dao_props_get(o, kind, argc, argv);
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the rows for the grids and the lists (phase 7.6) */
/* the k-th record that is not deleted: its index in the rows, -1 */
static int row_index(drs *r, int k)
{
    if (k < 0) return -1;
    for (int i = 0; i < r->d->n; i++) if (!r->d->r[i].del && k-- == 0) return i;
    return -1;
}
int dao_rs_shape(vbobj o, int *ncols, int *cur)
{
    drs *r = RS(o);
    if (r->closed) { if (ncols) *ncols = 0; if (cur) *cur = -1; return -1; }
    int n = n_alive(r);
    if (ncols) *ncols = r->ncols;
    if (cur) *cur = r->editmode == dbEditAdd ? n : alive(r, r->cur) ? abs_pos(r) : -1;
    return n;
}
vbvar dao_rs_cell(vbobj o, int row, int col)
{
    drs *r = RS(o);
    if (r->closed || col < 0 || col >= r->ncols) return vb_v_empty();
    if (row < 0) return r->editmode && r->ebuf ? vb_vtmp(r->ebuf[col]) : vb_v_empty();
    int i = row_index(r, row);
    return i < 0 ? vb_v_empty() : vb_vtmp(r->d->r[i].v[col]);
}
const char *dao_rs_colname(vbobj o, int col)
{
    drs *r = RS(o);
    return col >= 0 && col < r->ncols && r->cols[col].name ? r->cols[col].name : "";
}
int dao_rs_coltype(vbobj o, int col)
{
    drs *r = RS(o);
    return col >= 0 && col < r->ncols ? r->cols[col].type : 0;
}
vbvar dao_rs_bookmark(vbobj o, int row)
{
    drs *r = RS(o);
    int i = r->closed ? -1 : row_index(r, row);
    return i < 0 ? vb_v_null() : bookmark_of(i);
}
int dao_rs_bmrow(vbobj o, vbvar bm)
{
    drs *r = RS(o);
    if (r->closed) return -1;
    int i = bookmark_row(r, bm);
    if (i < 0 || r->d->r[i].del) return -1;
    int k = 0;
    for (int j = 0; j < i; j++) if (!r->d->r[j].del) k++;
    return k;
}

#include "daocompat_rs.inc"                  /* phase 43: the recordsets of DAO 2.x */
