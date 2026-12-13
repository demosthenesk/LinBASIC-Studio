/* daocompat.inc - Phase 43: the Microsoft DAO 2.5/3.51 Compatibility Library (dao2535.tlb, GUID 00025E04)
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
 *
 * What VB6 adds to a project of VB3 that it opens (the "Add" of its DAO 2.5 question): the members of DAO 2.x that
 * DAO 3.x keeps hidden (restricted in DAO 3.51 and 3.6), on Jet 3.5. VB6 oracle VB-TESTS/DEV-43 d3, d4:
 *   Database   CreateDynaset, CreateSnapshot, OpenTable, ListTables, ListFields, ExecuteSQL, OpenQueryDef,
 *              DeleteQueryDef, BeginTrans, CommitTrans, Rollback
 *   QueryDef   CreateDynaset, CreateSnapshot, ListParameters
 *   DBEngine   FreeLocks, SetDefaultWorkspace, SetDataAccessOption
 *   Recordset  CreateDynaset, CreateSnapshot, ListFields, ListIndexes, Indexes (daocompat_rs.inc)
 * The recordsets these give are of DAO 2.x: Type, AbsolutePosition, EditMode ... are error 3251 on them, and only they
 * have CreateDynaset ... (daocompat_rs.inc). Included by dao.c. */

#define CP_OPTS (dbDenyWrite | dbDenyRead | dbReadOnly | dbAppendOnly | dbInconsistent | dbConsistent | \
                 dbSQLPassThrough | dbForwardOnly | dbSeeChanges)

static void compat_notfound(const char *nm)
{
    dao_raise(3011, "DAO.Database", "The Microsoft Jet database engine could not find the object '%s'.  Make sure the "
              "object exists and that you spell its name and the path name correctly.", nm);
}

static int compat_opts(ddb *d, int opts, int allowed)
{
    if ((opts & ~allowed) || ((opts & dbSQLPassThrough) && !d->odbc)) {   /* (Jet: no pass-through, VB6 d3 / d4) */
        dao_raise(3001, "DAO.Database", "Invalid argument.");
        return -1;
    }
    return 0;
}

static vbvar compat_ret(vbobj r, int kind)
{
    if (!r) return vb_v_empty();
    dao_rs_compat(r, kind);
    return dao_retobj(r);
}

static vbvar compat_member(vbobj o, ddb *d, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    if (!strcmp(name, "createdynaset") || !strcmp(name, "createsnapshot") || !strcmp(name, "opentable")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int dyn = name[6] == 'd', tab = name[0] == 'o';
        const char *src = dao_str(argv[0]);
        int opts = along(argc, argv, 1, 0);
        if (dyn && argc > 2 && !dao_missing(argc, argv, 2) && vb_v2bool(argv[2])) opts |= dbInconsistent;
        if (compat_opts(d, opts, tab ? (dbDenyWrite | dbDenyRead | dbReadOnly) : CP_OPTS)) return vb_v_empty();
        if (sec_db_check_sql(d, src, "DAO.Database")) return vb_v_empty();
        if (tab) {                              /* a table of the database only: a query is 3219, else 3011 */
            coll_load(d->qds);
            if (coll_find(d->qds, src) >= 0) { dao_raise(3219, "DAO.Database", "Invalid operation."); return vb_v_empty(); }
            coll_load(d->tds);
            if (coll_find(d->tds, src) < 0) { compat_notfound(src); return vb_v_empty(); }
        }
        vbobj r = rs_open(d, src, tab ? dbOpenTable : dyn ? dbOpenDynaset : dbOpenSnapshot, opts, 0, 0, 0, 0);
        return compat_ret(r, tab ? 3 : dyn ? 1 : 2);
    }
    if (!strcmp(name, "listtables")) {
        /* Name, RecordCount, DateCreated, LastUpdated, Attributes, TableType: the tables and the queries by name */
        /* (read again, as Jet reads its system tables: what DDL made since TableDefs was read too) */
        dcoll *tds = coll_new(C_TABLEDEFS, o), *qds = coll_new(C_QUERYDEFS, o);
        coll_load(tds); coll_load(qds);
        int n = tds->n + qds->n, k = 0;
        vbvar *v = calloc((size_t)(n ? n : 1) * 6, sizeof(vbvar));
        const char **nm = calloc((size_t)(n ? n : 1), sizeof(char *));
        int *ord = calloc((size_t)(n ? n : 1), sizeof(int));
        for (int i = 0; i < tds->n; i++, k++) {
            dtd *t = (dtd *)vb_oid(tds->items[i]);
            int f2;
            nm[k] = t->name;
            vb_vset(&v[k * 6], dao_vstr(t->name));
            vbvar rc = tabledef_member((vbobj)t, "recordcount", VBM_GET, 0, 0, &f2);
            if (vb_errpend) { vb_err_clear_pending(); rc = vb_v_l(0); }
            vb_vset(&v[k * 6 + 1], vb_v_l(vb_v2l(rc)));
            vb_vset(&v[k * 6 + 2], tabledef_member((vbobj)t, "datecreated", VBM_GET, 0, 0, &f2));
            vb_vset(&v[k * 6 + 3], tabledef_member((vbobj)t, "lastupdated", VBM_GET, 0, 0, &f2));
            if (vb_errpend) vb_err_clear_pending();
            vb_vset(&v[k * 6 + 4], vb_v_l(t->attrs & ~2));   /* (a system table: dbSystemObject without its 2) */
            vb_vset(&v[k * 6 + 5], vb_v_l(t->attrs & dbAttachedODBC ? 4 : t->attrs & dbAttachedTable ? 6 : 1));
        }
        for (int i = 0; i < qds->n; i++) {
            dqd *q = (dqd *)vb_oid(qds->items[i]);
            if (!q->name || q->name[0] == '~') { n--; continue; }
            nm[k] = q->name;
            vb_vset(&v[k * 6], dao_vstr(q->name));
            vb_vset(&v[k * 6 + 1], vb_v_l(0));
            vb_vset(&v[k * 6 + 2], vb_v_date(q->created));
            vb_vset(&v[k * 6 + 3], vb_v_date(q->updated));
            vb_vset(&v[k * 6 + 4], vb_v_l(0));
            vb_vset(&v[k * 6 + 5], vb_v_l(5));
            k++;
        }
        for (int i = 0; i < n; i++) ord[i] = i;
        for (int i = 1; i < n; i++)             /* (by name, as Jet lists them: MSys... among the others) */
            for (int j = i; j > 0 && strcasecmp(nm[ord[j - 1]], nm[ord[j]]) > 0; j--) { int x = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = x; }
        vbvar *s = calloc((size_t)(n > 0 ? n : 1) * 6, sizeof(vbvar));
        for (int i = 0; i < n; i++) for (int c = 0; c < 6; c++) s[i * 6 + c] = v[ord[i] * 6 + c];
        static const char *const NM[] = { "Name", "RecordCount", "DateCreated", "LastUpdated", "Attributes", "TableType" };
        static const int TY[] = { dbText, dbLong, dbDate, dbDate, dbLong, dbLong };
        vbobj r = dao_compat_rows(d, "ListTables", 6, NM, TY, n, s);
        for (int i = 0; i < k * 6; i++) vb_vfree(&v[i]);
        free(v); free(s); free(nm); free(ord);
        vb_orelease((vbobj)tds); vb_orelease((vbobj)qds);
        return compat_ret(r, 2);
    }
    if (!strcmp(name, "listfields")) {         /* of a table (as a snapshot) or a query (as a dynaset) */
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        const char *src = dao_str(argv[0]);
        coll_load(d->tds); coll_load(d->qds);
        int q = coll_find(d->qds, src) >= 0;
        if (!q && coll_find(d->tds, src) < 0) { compat_notfound(src); return vb_v_empty(); }
        vbobj r = rs_open(d, src, q ? dbOpenDynaset : dbOpenSnapshot, 0, 0, 0, 0, 0);
        if (!r) return vb_v_empty();
        vb_oaddref(r);
        vbobj l = dao_compat_listfields(r, q ? 1 : 2);
        int f2; rs_member(r, "close", VBM_METHOD, 0, 0, &f2);
        vb_orelease(r);
        return compat_ret(l, 2);
    }
    if (!strcmp(name, "executesql")) {         /* SQL pass-through of DAO 2.x: of an ODBC database only */
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (!d->odbc) { dao_raise(3001, "DAO.Database", "Invalid argument."); return vb_v_empty(); }
        long n = 0;
        if (db_execute(d, dao_str(argv[0]), dbSQLPassThrough, 0, &n)) return vb_v_empty();
        d->affected = n;
        return vb_v_l((vb_i32)n);
    }
    if (!strcmp(name, "openquerydef") || !strcmp(name, "deletequerydef")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        const char *nm = dao_str(argv[0]);
        coll_load(d->qds);
        int i = coll_find(d->qds, nm);
        if (name[0] == 'o') {
            if (i < 0) { compat_notfound(nm); return vb_v_empty(); }
            return dao_retobj(d->qds->items[i]);
        }
        if (i < 0) { dao_raise(3265, "DAO.QueryDefs", "Item not found in this collection."); return vb_v_empty(); }
        int f2;
        return coll_member((vbobj)d->qds, "delete", VBM_METHOD, 1, argv, &f2);
    }
    if (!strcmp(name, "begintrans") || !strcmp(name, "committrans") || !strcmp(name, "rollback")) {
        /* of the database's workspace, as DAO 2.x had them */
        dws *w = (dws *)vb_oid(d->ws ? d->ws : dao_workspace0());
        ws_trans(w, name[0] == 'b' ? 0 : name[0] == 'c' ? 1 : 2);
        return vb_v_empty();
    }
    (void)o; (void)kind;
    *found = 0;
    return vb_v_empty();
}

static vbvar compat_qd_member(vbobj o, dqd *q, const char *name, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    ddb *d = q->db ? DB(q->db) : 0;
    if (!strcmp(name, "createdynaset") || !strcmp(name, "createsnapshot")) {
        int dyn = name[6] == 'd';
        if (!d) { dao_raise(3219, "DAO.QueryDef", "Invalid operation."); return vb_v_empty(); }
        int opts = along(argc, argv, 0, 0);
        if (dyn && argc > 1 && !dao_missing(argc, argv, 1) && vb_v2bool(argv[1])) opts |= dbInconsistent;
        if (compat_opts(d, opts, CP_OPTS)) return vb_v_empty();
        vbobj r = rs_open(d, q->sql, dyn ? dbOpenDynaset : dbOpenSnapshot, opts, 0, o, 0, 0);
        return compat_ret(r, dyn ? 1 : 2);
    }
    if (!strcmp(name, "listparameters")) {     /* Name (as declared: "[P1]"), Type */
        if (!d) { dao_raise(3219, "DAO.QueryDef", "Invalid operation."); return vb_v_empty(); }
        int n = q->params->n;                   /* (made with the QueryDef, as Parameters gives them) */
        vbvar *v = calloc((size_t)(n ? n : 1) * 2, sizeof(vbvar));
        for (int i = 0; i < n; i++) {
            dpar *p = (dpar *)vb_oid(q->params->items[i]);
            vb_vset(&v[i * 2], dao_vstr(p->name));
            vb_vset(&v[i * 2 + 1], vb_v_l(p->type));
        }
        static const char *const NM[] = { "Name", "Type" };
        static const int TY[] = { dbText, dbLong };
        vbobj r = dao_compat_rows(d, "ListParameters", 2, NM, TY, n, v);
        for (int i = 0; i < n * 2; i++) vb_vfree(&v[i]);
        free(v);
        return compat_ret(r, 2);
    }
    *found = 0;
    return vb_v_empty();
}

static vbvar compat_engine_member(deng *e, const char *name, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    if (!strcmp(name, "freelocks") || !strcmp(name, "setdataaccessoption")) return vb_v_empty();   /* (Jet 3.5: nothing) */
    if (!strcmp(name, "setdefaultworkspace")) {    /* the user and password of the workspaces made from now on */
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        free(e->defuser); e->defuser = dao_strdup_v(argv[0]);
        free(e->defpwd); e->defpwd = dao_strdup_v(argv[1]);
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}
