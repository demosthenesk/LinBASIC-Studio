/* jro.inc - JRO, Microsoft Jet and Replication Objects 2.6 (msjro.dll) as VB6 programs see it: Replica (ActiveConnection,
 * ReplicaId, DesignMasterId, ReplicaType, Priority, RetentionPeriod, Visibility, ConflictFunction, ConflictTables,
 * Filters, CreateReplica, MakeReplicable, PopulatePartial, Synchronize direct / indirect / Internet, Get- and
 * SetObjectReplicability), Filters, Filter, JetEngine (CompactDatabase, RefreshCache). The replication is DAO's
 * (daorep.inc, daorepjro.inc); the errors are the provider's, as JRO gives them (VB6 oracle VB-TESTS/DEV-53 p8,
 * Phase 53 part 2). Included by ado.c.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
extern const vb_class vb_cls_jro_replica, vb_cls_jro_filters, vb_cls_jro_filter, vb_cls_jro_jetengine;

#define JRO_E_FAIL (-2147467259)
#define JRO_E_INVALIDARG (-2147024809)
#define JRO_SRC "Microsoft JET Database Engine"
static const char *JRO_BADPARAM = "The parameter is incorrect.";

typedef struct jfilt { vbobjh h; char *table, *crit; int type; } jfilt;
typedef struct jrep { vbobjh h; vbobj cn; vbobj filters; } jrep;
typedef struct jfilts { vbobjh h; vbobj rep; xlist items; int loaded; } jfilts;   /* rep: not counted (the replica keeps it) */
typedef struct jeng { vbobjh h; } jeng;

static void jfilt_clear(vbobj o) { jfilt *f = (jfilt *)o; free(f->table); free(f->crit); }
static void jrep_clear(vbobj o)
{
    jrep *r = (jrep *)o;
    if (r->filters) { ((jfilts *)r->filters)->rep = 0; vb_orelease(r->filters); }
    if (r->cn) vb_orelease(r->cn);
}
static void jfilts_clear(vbobj o) { xl_free(&((jfilts *)o)->items); }

/* the pending DAO error as the provider's (JRO), with this HRESULT (0: E_FAIL) */
static int jro_failed(vb_i32 hr)
{
    if (!vb_errpend) return 0;
    char *msg = strdup(vb_err_text_pending());
    vb_err_clear_pending();
    raise(hr ? hr : JRO_E_FAIL, JRO_SRC, msg);
    free(msg);
    return 1;
}
static acn *jro_cn(jrep *r) { return r->cn ? ACN(r->cn) : 0; }
static ddb *jro_db(jrep *r)
{
    acn *c = jro_cn(r);
    return c && c->state && c->db && !c->odbc ? DB(c->db) : 0;
}
/* the database of the replica, or 3709 (no connection) */
static ddb *jro_need(jrep *r)
{
    ddb *d = jro_db(r);
    if (!d) raise(3709, "Provider", MSG_NOCONN);
    return d;
}
/* ... a replicated one (3219 when it is not) */
static ddb *jro_need_rep(jrep *r, dao_repstate *st)
{
    ddb *d = jro_need(r);
    if (!d) return 0;
    if (!dao_jro_state(d, st)) { raise(3219, "Provider", MSG_XCONTEXT); return 0; }
    return d;
}
static void jro_set_cn(jrep *r, vbobj cn)
{
    if (r->filters) { ((jfilts *)r->filters)->rep = 0; vb_orelease(r->filters); r->filters = 0; }
    if (r->cn) vb_orelease(r->cn);
    r->cn = cn;
    if (cn) vb_oaddref(cn);
}
static vbvar jro_vguid(const char *g) { return vstr(g && *g ? g : ""); }

/* ---------------------------------------------------------------- Filters */
static int jfilts_load(jfilts *fs, int raise_it)
{
    jrep *r = fs->rep ? (jrep *)fs->rep : 0;
    dao_repstate st;
    ddb *d = r ? jro_need_rep(r, &st) : 0;
    if (!d) { if (!r) raise(3709, "Provider", MSG_NOCONN); return -1; }
    if (!st.partial) { raise(JRO_E_INVALIDARG, JRO_SRC, "The replica is not a partial replica."); return -1; }
    if (fs->loaded) return 0;
    char **t, **c; int *ty;
    int n = dao_jro_filters(d, &t, &ty, &c);
    if (n < 0) { jro_failed(JRO_E_INVALIDARG); return -1; }
    xl_clear(&fs->items);
    for (int i = 0; i < n; i++) {
        jfilt *f = (jfilt *)vb_onew(&vb_cls_jro_filter);
        f->table = t[i]; f->crit = c[i]; f->type = ty[i];
        xl_add(&fs->items, (vbobj)f);
    }
    free(t); free(c); free(ty);
    fs->loaded = 1;
    (void)raise_it;
    return 0;
}
static int jfilts_find(jfilts *fs, vbvar ix)
{
    ix = vb_v_letval(ix);
    if (ix.vt == VT_BSTR) {
        const char *nm = vb_stoutf8(ix.u.s);
        for (int i = 0; i < fs->items.n; i++) if (!strcasecmp(((jfilt *)fs->items.it[i])->table, nm)) return i;
        return -1;
    }
    int k = (int)vb_v2l(ix);
    return k >= 0 && k < fs->items.n ? k : -1;
}
static vb_i32 jfilts_count(vbobj o) { jfilts *fs = (jfilts *)vb_oid(o); return jfilts_load(fs, 0) ? 0 : fs->items.n; }
static vbvar jfilts_each(vbobj o, vb_i32 i)
{
    jfilts *fs = (jfilts *)vb_oid(o);
    return i >= 0 && i < fs->items.n ? retobj(fs->items.it[i]) : vb_v_empty();
}
static vbvar jfilts_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    jfilts *fs = (jfilts *)vb_oid(o);
    *found = 1;
    if (!strcmp(name, "count")) { if (jfilts_load(fs, 1)) return vb_v_empty(); return vb_v_l(fs->items.n); }
    if (!strcmp(name, "item") || !strcmp(name, "")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (jfilts_load(fs, 1)) return vb_v_empty();
        int k = jfilts_find(fs, argv[0]);
        if (k < 0) { raise(3265, "Provider", "Item cannot be found in the collection corresponding to the requested name or ordinal."); return vb_v_empty(); }
        return retobj(fs->items.it[k]);
    }
    if (!strcmp(name, "refresh")) {
        fs->loaded = 0;
        jfilts_load(fs, 1);
        return vb_v_empty();
    }
    if (!strcmp(name, "append")) {
        if (argc < 3) { vb_raise(450); return vb_v_empty(); }
        if (jfilts_load(fs, 1)) return vb_v_empty();
        char *t = vdup(argv[0]), *c = vdup(argv[2]);
        int ty = (int)vb_v2l(argv[1]);
        if (ty != 1 && ty != 2) { raise(JRO_E_INVALIDARG, "Provider", JRO_BADPARAM); free(t); free(c); return vb_v_empty(); }
        int r = dao_jro_filter_add(jro_db((jrep *)fs->rep), t, ty, c);
        if (r == -2) { vb_err_clear_pending(); raise(JRO_E_INVALIDARG, "Provider", JRO_BADPARAM); }
        else if (r) jro_failed(JRO_E_FAIL);
        else {
            jfilt *f = (jfilt *)vb_onew(&vb_cls_jro_filter);
            char *rn = 0;
            f->table = t; f->crit = c; f->type = ty;
            t = c = 0;
            free(rn);
            xl_add(&fs->items, (vbobj)f);
        }
        free(t); free(c);
        return vb_v_empty();
    }
    if (!strcmp(name, "delete")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (jfilts_load(fs, 1)) return vb_v_empty();
        int k = jfilts_find(fs, argv[0]);
        if (k < 0) { raise(3265, "Provider", "Item cannot be found in the collection corresponding to the requested name or ordinal."); return vb_v_empty(); }
        jfilt *f = (jfilt *)fs->items.it[k];
        if (dao_jro_filter_del(jro_db((jrep *)fs->rep), f->table, f->type, f->crit)) { jro_failed(JRO_E_FAIL); return vb_v_empty(); }
        xl_del(&fs->items, k);
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}
static vbvar jfilt_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    jfilt *f = (jfilt *)vb_oid(o);
    (void)argc; (void)argv;
    *found = 1;
    if (is_set(kind)) { raise(3001, "Provider", MSG_ARGS); return vb_v_empty(); }
    if (!strcmp(name, "tablename") || !strcmp(name, "")) return vstr(f->table);
    if (!strcmp(name, "filtertype")) return vb_v_l(f->type);
    if (!strcmp(name, "filtercriteria")) return vstr(f->crit);
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Replica */
/* ConflictTables: a Recordset of TABLE_NAME, CONFLICT_TABLE_NAME */
static vbvar jro_conflict_tables(ddb *d)
{
    vbobj rs = vb_onew(&vb_cls_ado_recordset);
    vb_oaddref(rs);
    vbvar fl = vb_late_o(rs, "fields", VBM_GET, 0, 0);
    static const char *const N[2] = { "TABLE_NAME", "CONFLICT_TABLE_NAME" };
    for (int i = 0; i < 2; i++) {
        vbvar a[3] = { vstr(N[i]), vb_v_l(202), vb_v_l(64) };
        vb_late(fl, "append", VBM_METHOD, 3, a);
    }
    vb_late_o(rs, "open", VBM_METHOD, 0, 0);
    char **t = 0;
    int n = d ? dao_jro_conflicts(d, &t) : 0;
    for (int i = 0; i < n; i++) {
        char ct[300];
        snprintf(ct, sizeof ct, "%s_Conflict", t[i]);
        vb_late_o(rs, "addnew", VBM_METHOD, 0, 0);
        for (int k = 0; k < 2; k++) {
            vbvar ix = vb_v_l(k);
            vbvar f = vb_late(vb_late_o(rs, "fields", VBM_GET, 0, 0), "item", VBM_GET, 1, &ix);
            vbvar v = vstr(k ? ct : t[i]);
            vb_late(f, "value", VBM_LET, 1, &v);
        }
        vb_late_o(rs, "update", VBM_METHOD, 0, 0);
        free(t[i]);
    }
    free(t);
    if (n) vb_late_o(rs, "movefirst", VBM_METHOD, 0, 0);
    vbvar r = retobj(rs);
    vb_orelease(rs);
    return r;
}

static vbvar jrep_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    jrep *r = (jrep *)vb_oid(o);
    int set = is_set(kind);
    dao_repstate st;
    *found = 1;
    if (!strcmp(name, "activeconnection")) {
        if (!set) return retobj(r->cn);
        vbvar v = argv[argc - 1];
        if (v.vt == VT_DISPATCH) {
            vbobj cn = v.u.o ? vb_oid(v.u.o) : 0;
            if (cn && cn->cls != &vb_cls_ado_connection) { raise(3001, "Provider", MSG_ARGS); return vb_v_empty(); }
            if (cn && !ACN(cn)->state) { raise(3709, "Provider", MSG_NOCONN); return vb_v_empty(); }
            jro_set_cn(r, cn);
            return vb_v_empty();
        }
        if (v.vt == VT_EMPTY || v.vt == VT_NULL) { jro_set_cn(r, 0); return vb_v_empty(); }
        char *cs = vdup(v);
        vbobj cn = open_conn(cs);
        free(cs);
        if (!cn) return vb_v_empty();
        jro_set_cn(r, cn);
        vb_orelease(cn);
        return vb_v_empty();
    }
    if (!strcmp(name, "filters")) {
        if (!r->filters) {
            jfilts *fs = (jfilts *)vb_onew(&vb_cls_jro_filters);
            vb_oaddref((vbobj)fs);
            fs->rep = (vbobj)r;
            r->filters = (vbobj)fs;
        }
        if (argc) return vb_late(retobj(r->filters), "item", kind, argc, argv);
        return retobj(r->filters);
    }
    if (!strcmp(name, "makereplicable")) {
        char *cs = argc > 0 && !missing(argc, argv, 0) ? vdup(argv[0]) : strdup("");
        int ct = argc > 1 && !missing(argc, argv, 1) ? v_bool(argv[1]) : 1;
        ddb *d;
        if (*cs) {
            if (jro_db(r)) {                    /* (the replica's connection holds its file: Jet's error, p8) */
                free(cs);
                raise(JRO_E_FAIL, JRO_SRC, "Could not use ''; file already in use.");
                return vb_v_empty();
            }
            jbuf b = { 0 };
            jb_s(&b, cs);
            jb_s(&b, ";Mode=Share Exclusive");
            vbobj cn = open_conn(b.p);
            jb_free(&b);
            free(cs);
            if (!cn) return vb_v_empty();
            jro_set_cn(r, cn);
            vb_orelease(cn);
        } else free(cs);
        if (!(d = jro_need(r))) return vb_v_empty();
        if (dao_jro_state(d, &st)) return vb_v_empty();
        if (dao_jro_makereplicable(d, ct)) jro_failed(JRO_E_FAIL);
        return vb_v_empty();
    }
    if (!strcmp(name, "createreplica")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        ddb *d = jro_need_rep(r, &st);
        if (!d) return vb_v_empty();
        int ty = (int)along(argc, argv, 2, 2), vis = (int)along(argc, argv, 3, 1), pr = (int)along(argc, argv, 4, -1),
            upd = (int)along(argc, argv, 5, 0);
        if ((ty != 2 && ty != 3) || (vis != 1 && vis != 2 && vis != 4) || (upd != 0 && upd != 2)) {
            raise(JRO_E_INVALIDARG, "Provider", JRO_BADPARAM);
            return vb_v_empty();
        }
        char *path = vdup(argv[0]), *desc = vdup(argv[1]);
        int e = dao_jro_createreplica(d, path, desc, ty == 3, vis, pr, upd == 2);
        free(path); free(desc);
        if (e) {
            int jet = vb_err_number_pending();
            jro_failed(jet == 3204 ? -2147217897 : JRO_E_FAIL);
        }
        return vb_v_empty();
    }
    if (!strcmp(name, "synchronize")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        ddb *d = jro_need_rep(r, &st);
        if (!d) return vb_v_empty();
        int ty = (int)along(argc, argv, 1, 3), mode = (int)along(argc, argv, 2, 1);
        if (ty < 1 || ty > 3 || mode < 1 || mode > 3) { raise(JRO_E_INVALIDARG, "Provider", JRO_BADPARAM); return vb_v_empty(); }
        char *t = vdup(argv[0]);
        int e = dao_jro_sync(d, t, ty, mode);
        free(t);
        if (e) jro_failed(vb_err_number_pending() == 3687 ? JRO_E_INVALIDARG : JRO_E_FAIL);
        return vb_v_empty();
    }
    if (!strcmp(name, "populatepartial")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        ddb *d = jro_need_rep(r, &st);
        if (!d) return vb_v_empty();
        char *t = vdup(argv[0]);
        int e = dao_jro_populate(d, t);
        free(t);
        if (e) jro_failed(JRO_E_FAIL);
        if (r->filters) ((jfilts *)r->filters)->loaded = 0;
        return vb_v_empty();
    }
    if (!strcmp(name, "getobjectreplicability") || !strcmp(name, "setobjectreplicability")) {
        if (argc < (name[0] == 'g' ? 2 : 3)) { vb_raise(450); return vb_v_empty(); }
        ddb *d = jro_need(r);
        if (!d) return vb_v_empty();
        char *obj = vdup(argv[0]), *ty = vdup(argv[1]);
        int v = name[0] == 'g' ? dao_jro_getrep(d, obj, ty) : dao_jro_setrep(d, obj, ty, v_bool(argv[2]));
        free(obj); free(ty);
        if (v < 0) {
            jro_failed(vb_err_number_pending() == 3011 ? -2147217860 : JRO_E_FAIL);
            return vb_v_empty();
        }
        return name[0] == 'g' ? vb_v_bool(v ? -1 : 0) : vb_v_empty();
    }
    if (!strcmp(name, "conflicttables")) {
        if (set) { raise(3001, "Provider", MSG_ARGS); return vb_v_empty(); }
        ddb *d = jro_need_rep(r, &st);
        if (!d) return vb_v_empty();
        return jro_conflict_tables(d);
    }
    /* the properties */
    if (!strcmp(name, "replicatype")) {
        if (set) { raise(3001, "Provider", MSG_ARGS); return vb_v_empty(); }
        ddb *d = jro_need(r);
        if (!d) return vb_v_empty();
        return vb_v_l(dao_jro_state(d, &st) ? st.type : 0);
    }
    if (!strcmp(name, "replicaid") || !strcmp(name, "designmasterid") || !strcmp(name, "priority") || !strcmp(name, "retentionperiod") ||
        !strcmp(name, "visibility") || !strcmp(name, "conflictfunction")) {
        ddb *d = jro_need_rep(r, &st);
        if (!d) return vb_v_empty();
        if (!strcmp(name, "conflictfunction")) {
            raise(JRO_E_FAIL, JRO_SRC, "The Microsoft Jet database engine could not find the object 'UserDefined'.  Make sure the object exists and that you spell its name and the path name correctly.");
            return vb_v_empty();
        }
        if (set) {
            vbvar v = vb_v_letval(argv[argc - 1]);
            if (!strcmp(name, "retentionperiod")) {
                long days = vb_v2l(v);
                if (vb_errpend) return vb_v_empty();
                if (days < 5 || days > 32000) { raise(JRO_E_INVALIDARG, "Provider", JRO_BADPARAM); return vb_v_empty(); }
                if (dao_jro_retention(d, (int)days)) jro_failed(JRO_E_FAIL);
                return vb_v_empty();
            }
            if (!strcmp(name, "designmasterid")) {
                char g[60];
                snprintf(g, sizeof g, "%s", v.vt == VT_BSTR ? vb_stoutf8(v.u.s) : "");
                size_t gl = strlen(g);
                int ok = gl == 38 && g[0] == '{' && g[37] == '}';
                for (size_t i = 1; ok && i < 37; i++) ok = (i == 9 || i == 14 || i == 19 || i == 24) ? g[i] == '-' : isxdigit((unsigned char)g[i]) != 0;
                if (!ok) {
                    raise(-2147217887, JRO_SRC, "Multiple-step OLE DB operation generated errors. Check each OLE DB status value, if available. No work was done.");
                    return vb_v_empty();
                }
                if (dao_jro_setdm(d, g)) jro_failed(JRO_E_FAIL);
                return vb_v_empty();
            }
            raise(3001, "Provider", MSG_ARGS);
            return vb_v_empty();
        }
        if (!strcmp(name, "replicaid")) return jro_vguid(st.id);
        if (!strcmp(name, "designmasterid")) return jro_vguid(st.dm);
        if (!strcmp(name, "priority")) return vb_v_l((vb_i32)(st.prio + 0.5));
        if (!strcmp(name, "retentionperiod")) return vb_v_l(st.retention);
        return vb_v_l(st.vis);
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- JetEngine */
static vbvar jeng_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)kind;
    *found = 1;
    if (!strcmp(name, "refreshcache")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbobj cn = vb_v2obj(argv[0]);
        cn = cn ? vb_oid(cn) : 0;
        if (!cn || cn->cls != &vb_cls_ado_connection) { raise(3001, "Provider", MSG_ARGS); return vb_v_empty(); }
        if (!ACN(cn)->state) { raise(3709, "Provider", MSG_NOCONN); return vb_v_empty(); }
        return vb_v_empty();                    /* (the database of a connection is current: no cache of pages) */
    }
    if (!strcmp(name, "compactdatabase")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *src = vdup(argv[0]), *dst = vdup(argv[1]);
        char *sp = cs_get(src, "Data Source"), *dp = cs_get(dst, "Data Source");
        char *spw = cs_get(src, "Jet OLEDB:Database Password"), *dpw = cs_get(dst, "Jet OLEDB:Database Password");
        char *et = cs_get(dst, "Jet OLEDB:Engine Type"), *lc = cs_get(dst, "Locale Identifier");
        int eng = et ? atoi(et) : 5;
        vbvar r = vb_v_empty();
        if (!sp || !dp) { raise(3001, "Provider", MSG_ARGS); goto done; }
        if (eng >= 1 && eng <= 4) {             /* to a Jet 3 file: of a Jet 4 one Jet refuses it (p8) */
            char *np = dao_native_path(sp);
            FILE *f = fopen(np, "rb");
            free(np);
            unsigned char h[0x18] = { 0 };
            if (f) { if (fread(h, 1, sizeof h, f) != sizeof h) memset(h, 0, sizeof h); fclose(f); }
            if (f && h[0x14] >= 1) {
                raise(JRO_E_FAIL, JRO_SRC, "Cannot perform this operation; features in this version are not available in databases with older formats.");
                goto done;
            }
        }
        {
            char locale[160];
            int lcid = lc ? atoi(lc) : 0;
            if (lcid) snprintf(locale, sizeof locale, ";LANGID=0x%04X;CP=1252;COUNTRY=0%s%s", lcid, dpw && *dpw ? ";pwd=" : "", dpw && *dpw ? dpw : "");
            else snprintf(locale, sizeof locale, "%s%s", dpw && *dpw ? ";pwd=" : "", dpw && *dpw ? dpw : "");
            vbvar a[5] = { vstr(sp), vstr(dp), vstr(locale), vb_v_l(eng >= 1 && eng <= 4 ? 32 : 64), vstr(spw && *spw ? ";pwd=" : "") };
            if (spw && *spw) { char b[300]; snprintf(b, sizeof b, ";pwd=%s", spw); a[4] = vstr(b); }
            vb_dao_engine_member("compactdatabase", VBM_METHOD, 5, a);
            if (vb_errpend) {
                int jet = vb_err_number_pending();
                char *msg = strdup(vb_err_text_pending());
                vb_err_clear_pending();
                raise(jet == 3204 ? -2147217897 : JRO_E_FAIL, JRO_SRC, msg);
                free(msg);
            }
        }
    done:
        free(src); free(dst); free(sp); free(dp); free(spw); free(dpw); free(et); free(lc);
        return r;
    }
    *found = 0;
    return vb_v_empty();
}

const vb_class vb_cls_jro_replica = { "IReplica", sizeof(jrep), 0, 0, jrep_clear, 0, 0, 0, XB(jrep_member) };
const vb_class vb_cls_jro_jetengine = { "IJetEngine", sizeof(jeng), 0, 0, 0, 0, 0, 0, XB(jeng_member) };
const vb_class vb_cls_jro_filters = { "Filters", sizeof(jfilts), 0, 0, jfilts_clear, 0, 0, "item", jfilts_count, jfilts_each, 0, jfilts_member };
const vb_class vb_cls_jro_filter = { "Filter", sizeof(jfilt), 0, 0, jfilt_clear, 0, 0, "tablename", XB(jfilt_member) };

/* CreateObject("JRO.Replica"), ("JRO.JetEngine") */
static vbobj jro_createobject(const char *progid)
{
    if (strncmp(progid, "jro.", 4)) return 0;
    const char *c = progid + 4;
    if (!strncmp(c, "replica", 7) && (!c[7] || c[7] == '.')) return vb_onew(&vb_cls_jro_replica);
    if (!strncmp(c, "jetengine", 9) && (!c[9] || c[9] == '.')) return vb_onew(&vb_cls_jro_jetengine);
    return 0;
}
