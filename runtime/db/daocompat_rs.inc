/* daocompat_rs.inc - Phase 43: the recordsets of the DAO 2.5/3.51 Compatibility Library (daocompat.inc)
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
 *
 * A recordset that CreateDynaset, CreateSnapshot, OpenTable, ListTables ... gave (r->compat: 1 dynaset, 2 snapshot,
 * 3 table) is one of DAO 2.x. VB6 oracle VB-TESTS/DEV-43 d3, d4 (DAO 2.5/3.51 Compatibility Library, Jet 3.5):
 *   - error 3251 for what DAO 2.x did not have: Type, AbsolutePosition, PercentPosition, Restartable, CacheSize,
 *     EditMode, ValidationRule, ValidationText, RecordStatus, BatchSize, StillExecuting, UpdateOptions,
 *     OpenRecordset; a table also Filter, Sort; a dynaset or snapshot also Index, DateCreated, LastUpdated,
 *     ListIndexes; a snapshot also Updatable, LockEdits, Edit
 *   - CreateDynaset, CreateSnapshot (its Filter and Sort, the Name it had), ListFields, ListIndexes (a table), Clone
 *   - a recordset of DAO 3.x (OpenRecordset): CreateDynaset ... are error 3251
 * Included by daors.c. */

void dao_rs_compat(vbobj o, int kind) { RS(o)->compat = kind; }

/* a snapshot of rows the runtime made (ListTables ...): the columns of these types, their Size and Attributes 0 */
vbobj dao_compat_rows(ddb *d, const char *src, int ncol, const char *const *names, const int *types, int nrows, vbvar *vals)
{
    char sql[1024]; int k = 0;
    k += snprintf(sql + k, sizeof sql - (size_t)k, "SELECT ");
    for (int i = 0; i < ncol && k < (int)sizeof sql - 64; i++)   /* (names unquoted: not taken for tables in use) */
        k += snprintf(sql + k, sizeof sql - (size_t)k, "%sNULL AS %s", i ? ", " : "", names[i]);
    snprintf(sql + k, sizeof sql - (size_t)k, " WHERE 0");
    vbobj o = rs_open_sqlite(d, sql, 0, dbOpenSnapshot, src, 0, 0);
    if (!o) return 0;
    drs *r = RS(o);
    for (int i = 0; i < r->ncols && i < ncol; i++) {
        r->cols[i].type = types[i]; r->cols[i].size = 0; r->cols[i].attrs = 0; r->cols[i].updatable = 0;
    }
    rdata *dd = r->d;
    for (int i = 0; i < dd->n; i++) { for (int c = 0; c < r->ncols; c++) vb_vfree(&dd->r[i].v[c]); free(dd->r[i].v); }
    free(dd->r);
    dd->r = calloc((size_t)(nrows ? nrows : 1), sizeof(rrow));
    dd->cap = nrows ? nrows : 1;
    for (int i = 0; i < nrows; i++) {
        dd->r[i].v = calloc((size_t)(r->ncols ? r->ncols : 1), sizeof(vbvar));
        for (int c = 0; c < r->ncols && c < ncol; c++) vb_vset(&dd->r[i].v[c], vals[i * ncol + c]);
        dd->r[i].rid = i + 1;
    }
    dd->n = nrows;
    r->cur = nrows ? 0 : -1;
    r->reached = nrows;
    return o;
}

static vbvar cp_get(vbvar obj, const char *member, vb_i32 argc, vbvar *argv)
{
    char low[64]; int i = 0;                    /* (the members of the runtime's objects by their lower names) */
    for (; member[i] && i < 63; i++) low[i] = (char)tolower((unsigned char)member[i]);
    low[i] = 0;
    return vb_late(obj, low, VBM_GET, argc, argv);
}

static vb_i16 cp_coll(vbvar f)                  /* CollatingOrder as DAO 2.x has it (General: 256) */
{
    vb_i32 c = vb_v2l(cp_get(f, "CollatingOrder", 0, 0));
    if (vb_errpend) { vb_err_clear_pending(); c = 1033; }
    return (vb_i16)(c == 1033 || c == 0 ? 256 : c);
}

/* ListFields: Name, Type, Size, CollatingOrder, SourceTable, SourceField, Attributes; mode 1 a dynaset (a query), 2 a
 * snapshot, 3 a table; 0: by the recordset's own type. Attributes: dbFixedField of the field, with dbUpdatableField
 * (a table, a dynaset) and 1024 (a dynaset); 0 for a field of an expression, whose Size is 0 if it is text */
vbobj dao_compat_listfields(vbobj o, int mode)
{
    drs *r = RS(o);
    if (!mode) mode = r->type == dbOpenTable ? 3 : r->type == dbOpenDynaset ? 1 : 2;
    int n = r->ncols;
    vbvar *v = calloc((size_t)(n ? n : 1) * 7, sizeof(vbvar));
    for (int i = 0; i < n; i++) {
        vbvar f = dao_retobj(r->fields->items[i]);
        vb_i32 ty = vb_v2l(cp_get(f, "Type", 0, 0)), sz = vb_v2l(cp_get(f, "Size", 0, 0));
        vb_i32 at = vb_v2l(cp_get(f, "Attributes", 0, 0));
        vbvar st = cp_get(f, "SourceTable", 0, 0), sf = cp_get(f, "SourceField", 0, 0);
        vb_i16 co = cp_coll(f);
        if (vb_errpend) vb_err_clear_pending();
        int expr = !r->cols[i].stable || !*r->cols[i].stable;
        vb_i32 a = expr ? 0 : (at & 1) | (mode != 2 ? 32 : 0) | (mode == 1 ? 1024 : 0);
        if (expr && (ty == dbText || ty == dbMemo)) sz = 0;
        vb_vset(&v[i * 7], dao_vstr(r->cols[i].name));
        vb_vset(&v[i * 7 + 1], vb_v_l(ty));
        vb_vset(&v[i * 7 + 2], vb_v_l(sz));
        vb_vset(&v[i * 7 + 3], vb_v_i(co));
        vb_vset(&v[i * 7 + 4], st);
        vb_vset(&v[i * 7 + 5], sf);
        vb_vset(&v[i * 7 + 6], vb_v_l(a));
    }
    static const char *const NM[] = { "Name", "Type", "Size", "CollatingOrder", "SourceTable", "SourceField", "Attributes" };
    static const int TY[] = { dbText, dbLong, dbLong, dbInteger, dbText, dbText, dbLong };
    vbobj l = dao_compat_rows(DB(r->db), "ListFields", 7, NM, TY, n, v);
    for (int i = 0; i < n * 7; i++) vb_vfree(&v[i]);
    free(v);
    return l;
}

/* the Indexes of a table-type recordset: its TableDef's */
static vbvar cp_indexes(drs *r)
{
    vbvar db = dao_retobj(r->db);
    vbvar nm = dao_vstr(r->base ? r->base : r->source ? r->source : "");
    vbvar t = cp_get(db, "TableDefs", 1, &nm);
    if (vb_errpend) return vb_v_empty();
    return cp_get(t, "Indexes", 0, 0);
}

/* ListIndexes of a table: Indexname, IndexAttributes (unique 1, primary 2, required 4, ignore nulls 8), FieldCount,
 * FieldOrder, FieldType, FieldCollatingOrder, FieldAttributes (descending 1), FieldName: a row for each field of each
 * index, the indexes by name */
static vbobj cp_listindexes(drs *r)
{
    vbvar ixs = vb_v_empty();
    vbvar db = dao_retobj(r->db);
    vbvar nm = dao_vstr(r->base ? r->base : r->source ? r->source : "");
    vbvar tdf = vb_v_empty(); vb_vset(&tdf, cp_get(db, "TableDefs", 1, &nm));
    if (vb_errpend) { vb_vfree(&tdf); return 0; }
    vb_vset(&ixs, cp_get(tdf, "Indexes", 0, 0));
    int ni = vb_v2l(cp_get(ixs, "Count", 0, 0));
    char **names = calloc((size_t)(ni ? ni : 1), sizeof(char *));
    int *ord = calloc((size_t)(ni ? ni : 1), sizeof(int));
    for (int i = 0; i < ni; i++) {
        vbvar k = vb_v_l(i);
        names[i] = strdup(dao_str(cp_get(cp_get(ixs, "", 1, &k), "Name", 0, 0)));
        ord[i] = i;
    }
    for (int i = 1; i < ni; i++)
        for (int j = i; j > 0 && strcasecmp(names[ord[j - 1]], names[ord[j]]) > 0; j--) { int x = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = x; }
    vbvar *v = 0; int nr = 0;
    for (int ii = 0; ii < ni; ii++) {
        vbvar k = vb_v_l(ord[ii]);
        vbvar ix = vb_v_empty(); vb_vset(&ix, cp_get(ixs, "", 1, &k));
        vb_i32 ia = (vb_v2bool(cp_get(ix, "Unique", 0, 0)) ? 1 : 0) | (vb_v2bool(cp_get(ix, "Primary", 0, 0)) ? 2 : 0) |
                    (vb_v2bool(cp_get(ix, "Required", 0, 0)) ? 4 : 0) | (vb_v2bool(cp_get(ix, "IgnoreNulls", 0, 0)) ? 8 : 0);
        vbvar fs = vb_v_empty(); vb_vset(&fs, cp_get(ix, "Fields", 0, 0));
        int nf = vb_v2l(cp_get(fs, "Count", 0, 0));
        for (int fi = 0; fi < nf; fi++) {
            vbvar fk = vb_v_l(fi);
            vbvar xf = vb_v_empty(); vb_vset(&xf, cp_get(fs, "", 1, &fk));
            vbvar fn = vb_v_empty(); vb_vset(&fn, cp_get(xf, "Name", 0, 0));
            vbvar tf = vb_v_empty(); vb_vset(&tf, cp_get(cp_get(tdf, "Fields", 0, 0), "", 1, &fn));
            v = realloc(v, sizeof(vbvar) * (size_t)(nr + 1) * 8);
            memset(&v[nr * 8], 0, sizeof(vbvar) * 8);
            vb_vset(&v[nr * 8], dao_vstr(names[ord[ii]]));
            vb_vset(&v[nr * 8 + 1], vb_v_l(ia));
            vb_vset(&v[nr * 8 + 2], vb_v_l(nf));
            vb_vset(&v[nr * 8 + 3], vb_v_l(fi));
            vb_vset(&v[nr * 8 + 4], vb_v_l(vb_v2l(cp_get(tf, "Type", 0, 0))));
            vb_vset(&v[nr * 8 + 5], vb_v_i(cp_coll(tf)));
            vb_vset(&v[nr * 8 + 6], vb_v_l(vb_v2l(cp_get(xf, "Attributes", 0, 0)) & 1));
            vb_vset(&v[nr * 8 + 7], fn);
            nr++;
            vb_vfree(&xf); vb_vfree(&fn); vb_vfree(&tf);
            if (vb_errpend) vb_err_clear_pending();
        }
        vb_vfree(&fs); vb_vfree(&ix);
    }
    static const char *const NM[] = { "Indexname", "IndexAttributes", "FieldCount", "FieldOrder", "FieldType",
                                      "FieldCollatingOrder", "FieldAttributes", "FieldName" };
    static const int TY[] = { dbText, dbLong, dbLong, dbLong, dbLong, dbInteger, dbLong, dbText };
    vbobj l = dao_compat_rows(DB(r->db), "ListIndexes", 8, NM, TY, nr, v);
    for (int i = 0; i < nr * 8; i++) vb_vfree(&v[i]);
    free(v);
    for (int i = 0; i < ni; i++) free(names[i]);
    free(names); free(ord);
    vb_vfree(&ixs); vb_vfree(&tdf);
    return l;
}

static int cp_in(const char *name, const char *const *list)
{
    for (int i = 0; list[i]; i++) if (!strcmp(name, list[i])) return 1;
    return 0;
}

static vbvar cp_ret(vbobj n, int kind)
{
    if (!n) return vb_v_empty();
    RS(n)->compat = kind;
    return dao_retobj(n);
}

/* 1 if it is a member of DAO 2.x (or one a recordset of DAO 2.x does not have), its result in *out */
static int rs_compat_member(vbobj o, drs *r, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vbvar *out)
{
    static const char *const OLD[] = { "createdynaset", "createsnapshot", "listfields", "listindexes", 0 };
    static const char *const NONE[] = { "type", "absoluteposition", "percentposition", "restartable", "cachesize",
                                        "editmode", "validationrule", "validationtext", "recordstatus", "batchsize",
                                        "stillexecuting", "updateoptions", "openrecordset", 0 };
    static const char *const NONE_TAB[] = { "filter", "sort", 0 };
    static const char *const NONE_DYN[] = { "index", "datecreated", "lastupdated", "listindexes", 0 };
    static const char *const NONE_SNAP[] = { "updatable", "lockedits", "edit", 0 };
    int c = r->compat;
    (void)kind; (void)o;
    *out = vb_v_empty();
    if (!strcmp(name, "indexes") && r->type == dbOpenTable) { *out = cp_indexes(r); return 1; }   /* (hidden in DAO 3.5) */
    if (!c) {
        if (!cp_in(name, OLD)) return 0;
        dao_raise(3251, SRC, "Operation is not supported for this type of object.");
        return 1;
    }
    if (cp_in(name, NONE) || (c == 3 && cp_in(name, NONE_TAB)) || (c != 3 && cp_in(name, NONE_DYN)) ||
        (c == 2 && cp_in(name, NONE_SNAP))) {
        dao_raise(3251, SRC, "Operation is not supported for this type of object.");
        return 1;
    }
    if (!strcmp(name, "clone")) { *out = cp_ret(do_clone(r), c); return 1; }
    if (!strcmp(name, "createdynaset") || !strcmp(name, "createsnapshot")) {
        int dyn = name[6] == 'd';
        *out = cp_ret(do_openrs(r, dyn ? dbOpenDynaset : dbOpenSnapshot), dyn ? 1 : 2);
        return 1;
    }
    if (!strcmp(name, "listfields")) { *out = cp_ret(dao_compat_listfields(o, 0), 2); return 1; }
    if (!strcmp(name, "listindexes")) { *out = cp_ret(cp_listindexes(r), 2); return 1; }
    (void)argc; (void)argv;
    return 0;
}
