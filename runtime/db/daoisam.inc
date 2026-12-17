/* daoisam.inc - the installable ISAMs of Jet in DAO (phase 28): OpenDatabase(folder / workbook, , , "Text;" ...), a
 * linked table of one (Connect "dBASE IV;DATABASE=..."), [Excel 8.0;DATABASE=...].t and IN '' [Text;] in Jet SQL.
 * Included by daoodbc.inc: a source of an ISAM is a data source as ODBC's are - each table has a copy in a SQLite
 * file of the source's own, read again from its file when the file changed. The copy's triggers log each change
 * (MSysLB_IsamLog); after a statement, an Update / Delete of a recordset, a CommitTrans, the log goes to the files
 * row by row (isam.c and the formats). What an ISAM refuses the triggers refuse: 3616 / 3617 ...
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "isam.h"

static void isam_raise(int err, const char *src, const char *msg)
{
    coll_clear_items(err_list());
    dao_raise(err, src, "%s", msg);
}

/* the source of a Connect ("Text;", "dBASE IV;DATABASE=x"), the folder / workbook path: one for each, its copies in a
 * file of their own. 0 with the error raised */
static osrc *isam_src_open(const char *connect, const char *path, const char *src)
{
    char msg[1024];
    isrc *s = 0;
    int e = isam_open(connect, path, &s, msg, sizeof msg);
    if (e) { isam_raise(e, src, msg); return 0; }
    char full[4096];
    vbos_abspath(s->path, full, sizeof full);
    char key[4400];
    snprintf(key, sizeof key, "ISAM;%d;%d;%d;%d;%d;%s", s->kind, s->ver, s->hdr, s->imex, s->jet35, full);
#ifdef _WIN32
    for (char *p = key; *p; p++) *p = (char)tolower((unsigned char)*p);
#endif
    for (int i = 0; i < g_nos; i++)
        if (g_os[i]->is && !strcmp(g_os[i]->key, key)) {
            /* (the Connect as this program gave it) */
            isam_free(s);
            return g_os[i];
        }
    char *file = temp_file();
    ddb *mx = file ? db_new((dws *)vb_oid(dao_workspace0()), file) : 0;
    if (!mx || db_connect(mx, file, 0, 1) != SQLITE_OK) {
        if (file) remove(file);
        free(file);
        if (mx) vb_orelease((vbobj)mx);
        isam_free(s);
        dao_raise(3051, src, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", path ? path : "");
        return 0;
    }
    mx->ws = 0;
    sqlite3_exec(mx->db, "PRAGMA journal_mode = MEMORY", 0, 0, 0);
    schema_init(mx);
    sqlite3_exec(mx->db, "CREATE TABLE IF NOT EXISTS MSysLB_IsamLog (seq INTEGER PRIMARY KEY, tbl TEXT, op INT, rid INT)", 0, 0, 0);
    osrc *o = calloc(1, sizeof *o);
    o->key = strdup(key);
    o->connect = strdup(s->connect);
    o->dbname = strdup(s->shown);
    o->dbms = strdup("");
    o->quote = '"';
    o->file = file;
    o->mx = mx;
    o->is = s;
    if (!g_nos) atexit(os_cleanup);
    g_os = realloc(g_os, sizeof(osrc *) * (size_t)(g_nos + 1));
    g_os[g_nos++] = o;
    return o;
}

/* ---------------------------------------------------------------- values */
static vbvar iv_var(const ival *v)
{
    switch (v->k) {
    case IV_INT: return v->i >= -2147483647LL - 1 && v->i <= 2147483647LL ? vb_v_l((vb_i32)v->i) : vb_v_d((double)v->i);
    case IV_DBL: return vb_v_d(v->d);
    case IV_CY: return vb_v_c((vb_cy)v->i);
    case IV_DATE: return vb_v_date(v->d);
    case IV_BOOL: return vb_v_bool(v->i ? -1 : 0);
    case IV_TEXT: return vb_v_s(vb_sfromutf8(v->s ? v->s : ""));
    case IV_BIN: {
        vbarr *a = vb_atmp();
        if (v->n) { vb_adim(a, 1, VBA_PLAIN, 0, 1, 0, v->n - 1); memcpy(a->data, v->s, (size_t)v->n); }
        else vb_aempty(a, 1, VBA_PLAIN);
        return vb_v_arr(a, VT_UI1);
    }
    }
    return vb_v_null();
}
static void var_iv(vbvar x, ival *v)
{
    memset(v, 0, sizeof *v);
    vbvar w = vb_v_letval(x);
    switch (w.vt) {
    case VT_EMPTY: case VT_NULL: return;
    case VT_I2: case VT_I4: case VT_UI1: v->k = IV_INT; v->i = vb_v2l(w); return;
    case VT_R4: case VT_R8: case VT_DECIMAL: v->k = IV_DBL; v->d = vb_v2d(w); return;
    case VT_CY: v->k = IV_CY; v->i = (long long)w.u.cy; return;
    case VT_DATE: v->k = IV_DATE; v->d = w.u.d; return;
    case VT_BOOL: v->k = IV_BOOL; v->i = w.u.i != 0; return;
    case VT_BSTR: { const char *s = vb_stoutf8(w.u.s); iv_text(v, s, -1); return; }
    }
    if (w.vt == (VT_ARRAY | VT_UI1)) {
        vbarr *a = vb_v_arrptr(w);
        v->k = IV_BIN;
        v->n = a && a->nd ? (int)a->n : 0;
        v->s = malloc((size_t)v->n + 1);
        if (v->n) memcpy(v->s, a->data, (size_t)v->n);
        return;
    }
    if (w.vt == 20) { v->k = IV_DBL; v->d = (double)w.u.ll; return; }
    { const char *s = vb_stoutf8(vb_v2s(w)); iv_text(v, s, -1); }
}

/* ---------------------------------------------------------------- the copies */
static void isam_triggers(ddb *mx, otab *t)
{
    itab *it = t->it;
    jbuf s = { 0 }, n = { 0 };
    jb_qstr(&n, t->name, -1);
    const char *nm = n.p;
#define TRIG(kind_, when_, body_) do { jb_s(&s, "CREATE TRIGGER IF NOT EXISTS "); jb_qid(&s, kind_, -1); \
        jb_s(&s, " " when_ " ON "); jb_qid(&s, t->name, -1); jb_s(&s, " BEGIN "); jb_s(&s, body_); jb_s(&s, " END;"); } while (0)
    char tn[400];
    jbuf b = { 0 };
    snprintf(tn, sizeof tn, "lbi_i_%s", t->name);
    jb_s(&b, "INSERT INTO MSysLB_IsamLog (tbl, op, rid) VALUES ("); jb_s(&b, nm); jb_s(&b, ", 1, NEW.rowid);");
    TRIG(tn, "AFTER INSERT", b.p);
    b.n = 0; if (b.p) b.p[0] = 0;
    snprintf(tn, sizeof tn, "lbi_u_%s", t->name);
    jb_s(&b, "INSERT INTO MSysLB_IsamLog (tbl, op, rid) VALUES ("); jb_s(&b, nm); jb_s(&b, ", 2, NEW.rowid);");
    TRIG(tn, "AFTER UPDATE", b.p);
    b.n = 0; if (b.p) b.p[0] = 0;
    snprintf(tn, sizeof tn, "lbi_d_%s", t->name);
    jb_s(&b, "INSERT INTO MSysLB_IsamLog (tbl, op, rid) VALUES ("); jb_s(&b, nm); jb_s(&b, ", 3, OLD.rowid);");
    TRIG(tn, "BEFORE DELETE", b.p);
    if (it && (it->ro || it->noins)) {
        snprintf(tn, sizeof tn, "lbi_ri_%s", t->name);
        TRIG(tn, "BEFORE INSERT", it->ro ? "SELECT RAISE(ABORT, 'LBJ3027 Cannot update.  Database or object is read-only.');"
                                         : "SELECT RAISE(ABORT, 'LBJ3027 Cannot update.  Database or object is read-only.');");
    }
    if (it && (it->ro || it->noupd)) {
        snprintf(tn, sizeof tn, "lbi_ru_%s", t->name);
        TRIG(tn, "BEFORE UPDATE", it->ro ? "SELECT RAISE(ABORT, 'LBJ3027 Cannot update.  Database or object is read-only.');"
                                         : it->noupd == 3164 ? "SELECT RAISE(ABORT, 'LBJ3164 Field cannot be updated.');"
                                         : "SELECT RAISE(ABORT, 'LBJ3616 Updating data in a linked table is not supported by this ISAM.');");
    }
    if (it && it->rodata) {                     /* (Jet 3.5, Visual FoxPro: a table with records) */
        snprintf(tn, sizeof tn, "lbi_xi_%s", t->name);
        TRIG(tn, "BEFORE INSERT", "SELECT RAISE(ABORT, 'LBJ3073 Operation must use an updateable query.');");
        snprintf(tn, sizeof tn, "lbi_xu_%s", t->name);
        TRIG(tn, "BEFORE UPDATE", "SELECT RAISE(ABORT, 'LBJ3073 Operation must use an updateable query.');");
        snprintf(tn, sizeof tn, "lbi_xd_%s", t->name);
        TRIG(tn, "BEFORE DELETE", it->rodel == 3073 ? "SELECT RAISE(ABORT, 'LBJ3073 Operation must use an updateable query.');"
                                                    : "SELECT RAISE(ABORT, 'LBJ3086 Could not delete from specified tables.');");
    }
    if (it && (it->ro || it->nodel)) {
        snprintf(tn, sizeof tn, "lbi_rd_%s", t->name);
        TRIG(tn, "BEFORE DELETE", it->ro ? "SELECT RAISE(ABORT, 'LBJ3027 Cannot update.  Database or object is read-only.');"
                                         : "SELECT RAISE(ABORT, 'LBJ3617 Deleting data in a linked table is not supported by this ISAM.');");
    }
#undef TRIG
    sqlite3_exec(mx->db, s.p ? s.p : "", 0, 0, 0);
    jb_free(&s); jb_free(&n); jb_free(&b);
}

static void otab_clear(otab *t)
{
    for (int k = 0; k < t->ncols; k++) free(t->cols[k]);
    free(t->cols); free(t->types); free(t->iskey);
    t->cols = 0; t->types = 0; t->iskey = 0; t->ncols = 0;
    free(t->mrid); free(t->mrec); t->mrid = 0; t->mrec = 0; t->nmap = 0;
}

/* the copy of a table of the source (its fields and indexes; its rows by isam_load): 0 when the source has none */
static otab *isam_table(osrc *o, const char *name)
{
    for (int i = 0; i < o->ntabs; i++) if (!strcasecmp(o->tabs[i].name, name)) return &o->tabs[i];
    for (int i = 0; i < o->ntabs; i++) if (o->tabs[i].alias && !strcasecmp(o->tabs[i].alias, name)) return &o->tabs[i];
    if (!strncasecmp(name, "sqlite_", 7) || !strncasecmp(name, "MSysLB_", 7)) return 0;
    char real[1024];
    char msg[1024];
    if (!isam_table_name(o->is, name, real, sizeof real)) {
        /* (none: the error the format gives for it, 3011 ...) */
        itab *nt = 0;
        int e = isam_read(o->is, name, &nt, msg, sizeof msg);
        if (nt) isam_tab_free(nt);
        if (e) { o->ierr = e; snprintf(o->imsg, sizeof o->imsg, "%s", msg); }
        return 0;
    }
    for (int i = 0; i < o->ntabs; i++) if (!strcasecmp(o->tabs[i].name, real)) return &o->tabs[i];
    itab *it = 0;
    int e = isam_read(o->is, real, &it, msg, sizeof msg);
    if (e && !it) {
        /* (a file that is not a table of the ISAM: its error when the statement names it) */
        o->ierr = e; snprintf(o->imsg, sizeof o->imsg, "%s", msg);
        return 0;
    }
    if (!it) return 0;
    ddb *mx = o->mx;
    otab ot; memset(&ot, 0, sizeof ot);
    ot.name = strdup(it->name);
    ot.it = it;
    ot.autocol = -1;
    if (strcasecmp(name, it->name) && strcasecmp(name, real)) ot.alias = strdup(name);
    if (it->ncols == 0) {
        /* no fields (an error of its own): a table of TableDefs that cannot be read */
        sqlite3_stmt *u = 0;
        if (sqlite3_prepare_v2(mx->db, "INSERT OR REPLACE INTO MSysLB_Tables (name, attrs) VALUES (?1, ?2)", -1, &u, 0) == SQLITE_OK) {
            sqlite3_bind_text(u, 1, it->name, -1, SQLITE_STATIC); sqlite3_bind_int(u, 2, LB_REMOTE_COPY);
            sqlite3_step(u); sqlite3_finalize(u);
        }
        jbuf s = { 0 };
        jb_s(&s, "CREATE TABLE IF NOT EXISTS "); jb_qid(&s, it->name, -1); jb_s(&s, " (lbnone)");
        sqlite3_exec(mx->db, s.p, 0, 0, 0);
        jb_free(&s);
    } else {
        dtd *t = tabledef_new(it->name);
        ot.ncols = it->ncols;
        ot.cols = calloc((size_t)it->ncols, sizeof(char *));
        ot.types = calloc((size_t)it->ncols, sizeof(int));
        ot.iskey = calloc((size_t)it->ncols, sizeof(int));
        for (int i = 0; i < it->ncols; i++) {
            icol *c = &it->cols[i];
            dfld *f = field_new(FK_TABLE, (vbobj)t, c->name, c->type, c->size);
            f->required = 0;
            f->allowzero = 1;
            /* (Jet 3.5, FoxPro: a Yes/No not given stays Null) */
            if (c->type == dbBoolean && (o->is->kind == IK_EXCEL || o->is->kind == IK_LOTUS || (o->is->kind == IK_XBASE && (o->is->jet35 || o->is->ver >= 20)))) { free(f->defval); f->defval = strdup("Null"); }
            if (c->attrs) f->attrs = c->attrs;
            coll_add(t->fields, (vbobj)f);
            vb_orelease((vbobj)f);
            ot.cols[i] = strdup(c->name);
            ot.types[i] = c->type;
        }
        int r = schema_create_table(mx, t);
        vb_orelease((vbobj)t);
        if (r) {
            if (vb_errpend) vb_err_clear_pending();
            free(ot.name); free(ot.alias); otab_clear(&ot); isam_tab_free(it);
            return 0;
        }
        sqlite3_stmt *u = 0;
        if (sqlite3_prepare_v2(mx->db, "UPDATE MSysLB_Fields SET ord = ord + 1 WHERE tbl = ?1", -1, &u, 0) == SQLITE_OK) {
            sqlite3_bind_text(u, 1, it->name, -1, SQLITE_STATIC); sqlite3_step(u); sqlite3_finalize(u);
        }
        /* the sizes of memo fields as the ISAM gives them */
        if (sqlite3_prepare_v2(mx->db, "UPDATE MSysLB_Fields SET size = ?3 WHERE tbl = ?1 AND name = ?2", -1, &u, 0) == SQLITE_OK) {
            for (int i = 0; i < it->ncols; i++) if ((it->cols[i].type == dbMemo || it->cols[i].type == dbLongBinary) && it->cols[i].size) {
                sqlite3_reset(u);
                sqlite3_bind_text(u, 1, it->name, -1, SQLITE_STATIC); sqlite3_bind_text(u, 2, it->cols[i].name, -1, SQLITE_STATIC);
                sqlite3_bind_int(u, 3, it->cols[i].size); sqlite3_step(u);
            }
            sqlite3_finalize(u);
        }
        if (sqlite3_prepare_v2(mx->db, "UPDATE MSysLB_Tables SET attrs = attrs | ?2 WHERE name = ?1", -1, &u, 0) == SQLITE_OK) {
            sqlite3_bind_text(u, 1, it->name, -1, SQLITE_STATIC); sqlite3_bind_int(u, 2, LB_REMOTE_COPY); sqlite3_step(u); sqlite3_finalize(u);
        }
        /* the indexes of the file */
        if (it->nidx && sqlite3_prepare_v2(mx->db, "INSERT OR REPLACE INTO MSysLB_Indexes (tbl, name, fields, isprimary, isunique, required, ignorenulls, isforeign, ord) VALUES (?1, ?2, ?3, ?4, ?5, ?4, 0, 0, ?6)", -1, &u, 0) == SQLITE_OK) {
            for (int i = 0; i < it->nidx; i++) {
                iidx *x = &it->idx[i];
                jbuf fl = { 0 };
                for (int k = 0; k < x->nf; k++) { jb_s(&fl, k ? ";" : ""); jb_s(&fl, x->desc[k] ? "-" : "+"); jb_s(&fl, x->flds[k]); }
                sqlite3_reset(u);
                sqlite3_bind_text(u, 1, it->name, -1, SQLITE_STATIC); sqlite3_bind_text(u, 2, x->name, -1, SQLITE_STATIC);
                sqlite3_bind_text(u, 3, fl.p ? fl.p : "", -1, SQLITE_STATIC); sqlite3_bind_int(u, 4, x->primary);
                sqlite3_bind_int(u, 5, x->unique || x->primary); sqlite3_bind_int(u, 6, i);
                sqlite3_step(u);
                jb_free(&fl);
                for (int k = 0; k < x->nf; k++) for (int c = 0; c < ot.ncols; c++) if (x->primary && !strcasecmp(ot.cols[c], x->flds[k])) ot.iskey[c] = 1;
            }
            sqlite3_finalize(u);
        }
    }
    o->tabs = realloc(o->tabs, sizeof(otab) * (size_t)(o->ntabs + 1));
    o->tabs[o->ntabs] = ot;
    otab *t = &o->tabs[o->ntabs++];
    if (it->ncols) isam_triggers(mx, t);
    return t;
}

/* the log of the copies' changes has rows of a table */
static int log_has(ddb *d, const char *schema, const char *table)
{
    jbuf s = { 0 };
    jb_f(&s, "SELECT 1 FROM \"%s\".MSysLB_IsamLog", schema);
    if (table) { jb_s(&s, " WHERE tbl = "); jb_qstr(&s, table, -1); }
    jb_s(&s, " LIMIT 1");
    sqlite3_stmt *st = 0;
    int has = 0;
    if (sqlite3_prepare_v2(d->db, s.p, -1, &st, 0) == SQLITE_OK) { has = sqlite3_step(st) == SQLITE_ROW; sqlite3_finalize(st); }
    jb_free(&s);
    return has;
}

/* the rows of the file into the copy (the triggers off), each with its number as the rowid */
static int isam_load(ddb *d, const char *schema, osrc *o, otab *t)
{
    itab *it = t->it;
    int was = 1;
    sqlite3_db_config(d->db, SQLITE_DBCONFIG_ENABLE_TRIGGER, -1, &was);
    sqlite3_db_config(d->db, SQLITE_DBCONFIG_ENABLE_TRIGGER, 0, (int *)0);
    jbuf s = { 0 };
    jb_f(&s, "DELETE FROM \"%s\".", schema); jb_qid(&s, t->name, -1);
    sqlite3_exec(d->db, s.p, 0, 0, 0);
    s.n = 0;
    jb_f(&s, "INSERT INTO \"%s\".", schema); jb_qid(&s, t->name, -1); jb_s(&s, " (rowid");
    for (int i = 0; i < t->ncols; i++) { jb_s(&s, ", "); jb_qid(&s, t->cols[i], -1); }
    jb_s(&s, ") VALUES (?1");
    for (int i = 0; i < t->ncols; i++) jb_f(&s, ", ?%d", i + 2);
    jb_s(&s, ")");
    sqlite3_stmt *ins = 0;
    int rc = sqlite3_prepare_v2(d->db, s.p, -1, &ins, 0);
    jb_free(&s);
    sqlite3_exec(d->db, "SAVEPOINT lbisamload", 0, 0, 0);
    for (int r = 0; ins && r < it->nrows; r++) {
        vb_i32 mk = vb_mark();
        sqlite3_reset(ins);
        sqlite3_bind_int64(ins, 1, it->rows[r].rec);
        for (int c = 0; c < t->ncols; c++) {
            ival *v = &it->rows[r].v[c];
            int ty = t->types[c];
            if (v->k == IV_TEXT && ty != dbText && ty != dbMemo) sqlite3_bind_text(ins, c + 2, v->s, v->n, SQLITE_TRANSIENT);   /* (not of the type: 3349 when read) */
            else jet_bind(ins, c + 2, iv_var(v), ty);
        }
        sqlite3_step(ins);
        vb_release(mk);
    }
    sqlite3_exec(d->db, "RELEASE lbisamload", 0, 0, 0);
    if (ins) sqlite3_finalize(ins);
    sqlite3_db_config(d->db, SQLITE_DBCONFIG_ENABLE_TRIGGER, was, (int *)0);
    free(t->mrid); free(t->mrec); t->mrid = 0; t->mrec = 0; t->nmap = 0;
    (void)o;
    return rc == SQLITE_OK ? 0 : -1;
}

static void isam_forget(osrc *o, const char *name);
/* before a statement names a table: the error of its file, its rows again when the file changed */
static int isam_reload(ddb *d, const char *schema, osrc *o, otab *t, const char *src)
{
    itab *it = t->it;
    if (!it) return 0;
    if (it->err) { isam_raise(it->err, src, it->msg); return -1; }
    int changed = it->file[0] && isam_changed(it);
    if (t->loaded && !changed) return 0;
    if (changed && log_has(d, schema, t->name)) return 0;      /* (its changes not yet written: the copy is newer) */
    if (changed) {
        char msg[1024];
        itab *nt = 0;
        int e = isam_read(o->is, t->name, &nt, msg, sizeof msg);
        if (e || !nt) { if (nt) isam_tab_free(nt); if (e) { isam_raise(e, src, msg); return -1; } return 0; }
        /* the same fields: the rows again; else the copy made again */
        int same = nt->ncols == t->ncols && !nt->err;
        for (int i = 0; same && i < nt->ncols; i++) same = !strcasecmp(nt->cols[i].name, t->cols[i]) && nt->cols[i].type == t->types[i];
        if (!same) {
            isam_tab_free(nt);
            char nm[1024]; snprintf(nm, sizeof nm, "%s", t->name);
            isam_forget(o, nm);
            otab *t2 = isam_table(o, nm);
            if (!t2) return 0;
            if (t2->it && t2->it->err) { isam_raise(t2->it->err, src, t2->it->msg); return -1; }
            t2->loaded = 1;
            return isam_load(d, schema, o, t2);
        }
        isam_tab_free(t->it);
        t->it = nt;
    }
    t->loaded = 1;
    return isam_load(d, schema, o, t);
}

static int map_rec(otab *t, sqlite3_int64 rid)
{
    for (int i = 0; i < t->nmap; i++) if (t->mrid[i] == rid) return t->mrec[i];
    return (int)rid;
}
static void map_add(otab *t, sqlite3_int64 rid, int rec)
{
    t->mrid = realloc(t->mrid, sizeof(sqlite3_int64) * (size_t)(t->nmap + 1));
    t->mrec = realloc(t->mrec, sizeof(int) * (size_t)(t->nmap + 1));
    t->mrid[t->nmap] = rid; t->mrec[t->nmap] = rec; t->nmap++;
}

/* the changes the log has, to the files. 0, or -1 with the error raised */
/* the copy of a row written to its file: what the file keeps of it (Jet reads a dBASE date without its time ...) */
static void isam_row_back(ddb *d, const char *schema, otab *t, sqlite3_int64 rid, int rec)
{
    int i = isam_row_index(t->it, rec);
    if (i < 0 || !t->ncols) return;
    jbuf s = { 0 };
    jb_f(&s, "UPDATE \"%s\".", schema); jb_qid(&s, t->name, -1); jb_s(&s, " SET ");
    for (int c = 0; c < t->ncols; c++) { if (c) jb_s(&s, ", "); jb_qid(&s, t->cols[c], -1); jb_f(&s, " = ?%d", c + 1); }
    jb_f(&s, " WHERE rowid = ?%d", t->ncols + 1);
    sqlite3_stmt *st = 0;
    int was = 1;
    sqlite3_db_config(d->db, SQLITE_DBCONFIG_ENABLE_TRIGGER, -1, &was);
    sqlite3_db_config(d->db, SQLITE_DBCONFIG_ENABLE_TRIGGER, 0, (int *)0);
    if (sqlite3_prepare_v2(d->db, s.p, -1, &st, 0) == SQLITE_OK) {
        vb_i32 mk = vb_mark();
        for (int c = 0; c < t->ncols; c++) {
            ival *v = &t->it->rows[i].v[c];
            int ty = t->types[c];
            if (v->k == IV_TEXT && ty != dbText && ty != dbMemo) sqlite3_bind_text(st, c + 1, v->s, v->n, SQLITE_TRANSIENT);
            else jet_bind(st, c + 1, iv_var(v), ty);
        }
        sqlite3_bind_int64(st, t->ncols + 1, rid);
        sqlite3_step(st);
        sqlite3_finalize(st);
        vb_release(mk);
    }
    sqlite3_db_config(d->db, SQLITE_DBCONFIG_ENABLE_TRIGGER, was, (int *)0);
    jb_free(&s);
}

static int isam_flush_src(ddb *d, const char *schema, osrc *o, const char *src)
{
    if (o->trans > 0) return 0;                 /* (in a transaction: at its CommitTrans) */
    if (!log_has(d, schema, 0)) return 0;
    jbuf q = { 0 };
    jb_f(&q, "SELECT seq, tbl, op, rid FROM \"%s\".MSysLB_IsamLog ORDER BY seq", schema);
    sqlite3_stmt *lg = 0;
    if (sqlite3_prepare_v2(d->db, q.p, -1, &lg, 0) != SQLITE_OK) { jb_free(&q); return 0; }
    jb_free(&q);
    otab **touched = 0; int ntouched = 0;
    int fail = 0; char msg[1024] = ""; int err = 0;
    sqlite3_int64 *skip = 0; otab **skipt = 0; int nskip = 0;   /* rows added and deleted before they were written */
    while (!fail && sqlite3_step(lg) == SQLITE_ROW) {
        const char *tn = (const char *)sqlite3_column_text(lg, 1);
        int op = sqlite3_column_int(lg, 2);
        sqlite3_int64 rid = sqlite3_column_int64(lg, 3);
        otab *t = 0;
        for (int i = 0; i < o->ntabs && !t; i++) if (!strcasecmp(o->tabs[i].name, tn)) t = &o->tabs[i];
        if (!t || !t->it) continue;
        int seen = 0;
        for (int i = 0; i < ntouched; i++) if (touched[i] == t) seen = 1;
        if (!seen) { touched = realloc(touched, sizeof(otab *) * (size_t)(ntouched + 1)); touched[ntouched++] = t; }
        int skipped = 0;
        for (int i = 0; i < nskip; i++) if (skip[i] == rid && skipt[i] == t) skipped = 1;
        if (op == 3) {
            if (skipped) continue;
            err = isam_delete(t->it, map_rec(t, rid), msg, sizeof msg);
            if (err) fail = 1;
            continue;
        }
        /* the row as the copy has it now */
        jbuf s = { 0 };
        jb_s(&s, "SELECT ");
        for (int i = 0; i < t->ncols; i++) { if (i) jb_s(&s, ", "); jb_qid(&s, t->cols[i], -1); }
        jb_f(&s, " FROM \"%s\".", schema); jb_qid(&s, t->name, -1); jb_s(&s, " WHERE rowid = ?1");
        sqlite3_stmt *st = 0;
        if (sqlite3_prepare_v2(d->db, s.p, -1, &st, 0) != SQLITE_OK) { jb_free(&s); continue; }
        jb_free(&s);
        sqlite3_bind_int64(st, 1, rid);
        if (sqlite3_step(st) != SQLITE_ROW) {
            sqlite3_finalize(st);
            if (op == 1) {
                skip = realloc(skip, sizeof(sqlite3_int64) * (size_t)(nskip + 1));
                skipt = realloc(skipt, sizeof(otab *) * (size_t)(nskip + 1));
                skip[nskip] = rid; skipt[nskip++] = t;
            }
            continue;
        }
        vb_i32 mk = vb_mark();
        ival *v = calloc((size_t)t->ncols, sizeof(ival));
        for (int i = 0; i < t->ncols; i++) {
            if (sqlite3_column_type(st, i) == SQLITE_NULL) { memset(&v[i], 0, sizeof v[i]); continue; }   /* (a Yes/No too) */
            var_iv(jet_column(st, i, t->types[i]), &v[i]);
        }
        sqlite3_finalize(st);
        int wrec = 0;
        if (op == 1) {
            err = isam_insert(t->it, v, &wrec, msg, sizeof msg);
            if (!err && wrec != rid) map_add(t, rid, wrec);
        } else if (!skipped) { wrec = map_rec(t, rid); err = isam_update(t->it, wrec, v, msg, sizeof msg); }
        if (err) fail = 1;
        else if (wrec > 0) isam_row_back(d, schema, t, rid, wrec);
        for (int i = 0; i < t->ncols; i++) iv_free(&v[i]);
        free(v);
        vb_release(mk);
    }
    sqlite3_finalize(lg);
    free(skip); free(skipt);
    for (int i = 0; i < ntouched && !fail; i++) {
        err = isam_commit(touched[i]->it, msg, sizeof msg);
        if (err) fail = 1;
        else if (touched[i]->it->rodata) isam_triggers(o->mx, touched[i]);   /* (from now on not updatable) */
    }
    jbuf c = { 0 };
    jb_f(&c, "DELETE FROM \"%s\".MSysLB_IsamLog", schema);
    sqlite3_exec(d->db, c.p, 0, 0, 0);
    jb_free(&c);
    if (fail) {
        /* (a statement that failed leaves its tables as their files have them: 3022 of a keyed Paradox table, VB6
         * oracle DEV-28 i9) */
        for (int i = 0; i < ntouched; i++) {
            otab *t = touched[i];
            char m2[1024]; itab *nt = 0;
            if (isam_read(o->is, t->name, &nt, m2, sizeof m2) || !nt) { if (nt) isam_tab_free(nt); continue; }
            if (nt->ncols != t->ncols) { isam_tab_free(nt); continue; }
            isam_tab_free(t->it);
            t->it = nt;
            isam_load(d, schema, o, t);
        }
        free(touched);
        isam_raise(err, src, msg);
        return -1;
    }
    free(touched);
    return 0;
}

int dao_isam_db(ddb *d) { return d && d->odbc && ((osrc *)d->odbc)->is; }
/* a database of an ISAM closed: the files a CREATE TABLE of it failed to make are forgotten (Text, 3024) */
void dao_isam_closed(ddb *d)
{
    if (!dao_isam_db(d)) return;
    isrc *s = ((osrc *)d->odbc)->is;
    isam_html_closed(s);                        /* (phase 52: the tables HTML Export made are written, closed) */
    isam_wk_session(s);
    for (int i = 0; i < s->nbad; i++) free(s->bad[i]);
    free(s->bad); s->bad = 0; s->nbad = 0;
}
int dao_isam_xbase(ddb *d) { return dao_isam_db(d) && ((osrc *)d->odbc)->is->kind == IK_XBASE; }
/* the same of a database it links to (lbext<n>) */
int dao_isam_ext_missing(ddb *d, int n, const char *name, char *msg, int cap)
{
    osrc *o = n > 0 && n <= d->next ? (osrc *)d->ext[n - 1].odbc : (osrc *)d->odbc;
    if (!o || !o->is) return 0;
    itab *t = 0;
    int e = isam_read(o->is, name, &t, msg, cap);
    if (t) isam_tab_free(t);
    return e;
}
/* the error of a table the ISAM does not have, as its format gives it (3011 ...); 0 when it has it */
int dao_isam_missing(ddb *d, const char *name, char *msg, int cap)
{
    if (!dao_isam_db(d)) return 0;
    itab *t = 0;
    int e = isam_read(((osrc *)d->odbc)->is, name, &t, msg, cap);
    if (t) isam_tab_free(t);
    return e;
}
/* the table of an ISAM a statement names by another name ("Second Sheet" for Second_Sheet, "a.csv" for a#csv) */
int dao_isam_alias(ddb *d, const char *name, char *real, int cap)
{
    osrc *o = d && d->odbc ? d->odbc : 0;
    if (!o || !o->is || !name) return 0;
    otab *t = isam_table(o, name);
    if (!t || !t->name || !strcasecmp(t->name, name)) return 0;
    snprintf(real, (size_t)cap, "%s", t->name);
    return 1;
}
void dao_isam_order(ddb *d, dcoll *c)
{
    osrc *o = d && d->odbc ? d->odbc : 0;
    if (o && o->is && (o->is->kind == IK_HTML || o->is->kind == IK_LOTUS)) {
        /* (phase 52: the order of the ISAM, nothing else; HTML Export lists an .html file twice, as Jet) */
        char **names = 0;
        int n = isam_tables(o->is, &names);
        vbobj *out = calloc((size_t)(n + 1), sizeof(vbobj));
        int k = 0;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < c->n; j++) if (!strcasecmp(obj_name(c->items[j]), names[i])) { out[k++] = c->items[j]; vb_oaddref(c->items[j]); break; }
            free(names[i]);
        }
        free(names);
        for (int j = 0; j < c->n; j++) {
            /* (the system tables first, as the collection had them) */
            const char *nm = obj_name(c->items[j]);
            if (!strncasecmp(nm, "MSys", 4)) { vb_oaddref(c->items[j]); memmove(out + 1, out, sizeof(vbobj) * (size_t)k); out[0] = c->items[j]; k++; }
        }
        for (int j = 0; j < c->n; j++) vb_orelease(c->items[j]);
        if (k > c->cap) { c->cap = k; c->items = realloc(c->items, sizeof(vbobj) * (size_t)k); }
        memcpy(c->items, out, sizeof(vbobj) * (size_t)k);
        c->n = k;
        free(out);
        return;
    }
    if (!o || !o->is || !((o->is->jet35 && o->is->kind == IK_XBASE) || o->is->kind == IK_EXCEL)) return;
    char **names = 0;
    int n = isam_tables(o->is, &names);
    vbobj *out = calloc((size_t)c->n, sizeof(vbobj));
    char *used = calloc((size_t)c->n, 1);
    int k = 0;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < c->n; j++) if (!used[j] && !strcasecmp(obj_name(c->items[j]), names[i])) { out[k++] = c->items[j]; used[j] = 1; break; }
        free(names[i]);
    }
    free(names);
    int listed = k;
    for (int j = 0; j < c->n; j++) if (!used[j]) out[k++] = c->items[j];
    memcpy(c->items, out, sizeof(vbobj) * (size_t)c->n);
    if (o->is->kind == IK_EXCEL)                /* (a range by its address is not a table Jet lists) */
        while (c->n > listed) { vb_orelease(c->items[c->n - 1]); c->n--; }
    free(out); free(used);
}
/* phase 52: a database of an ISAM that is not updatable (HTML Import, Lotus WK4) */
int dao_isam_rodb(ddb *d) { return dao_isam_db(d) && ((osrc *)d->odbc)->is->rodb; }
/* phase 52: Edit of a row the ISAM does not change (Lotus: 3164) - 0, or the error raised */
int dao_isam_noedit(ddb *d, const char *table)
{
    if (!d || !table) return 0;
    char src[300];
    if (schema_link(d, table, 0, 0, src, sizeof src, 0, 0) && *src) table = src;
    for (int k = -1; k < d->next; k++) {
        osrc *o = k < 0 ? (osrc *)d->odbc : (osrc *)d->ext[k].odbc;
        if (!o || !o->is) continue;
        for (int i = 0; i < o->ntabs; i++)
            if (!strcasecmp(o->tabs[i].name, table) || (o->tabs[i].alias && !strcasecmp(o->tabs[i].alias, table)))
                if (o->tabs[i].it && o->tabs[i].it->noupd == 3164) { coll_clear_items(err_list()); dao_raise(3164, "DAO.Recordset", "Field cannot be updated."); return 3164; }
    }
    return 0;
}
int dao_isam_rodata(ddb *d, const char *table)
{
    if (!d || !table) return 0;
    char src[300];
    if (schema_link(d, table, 0, 0, src, sizeof src, 0, 0) && *src) table = src;   /* (a link: its table) */
    for (int k = -1; k < d->next; k++) {       /* (the database itself, or one it links to / reads with IN) */
        osrc *o = k < 0 ? (osrc *)d->odbc : (osrc *)d->ext[k].odbc;
        if (!o || !o->is) continue;
        for (int i = 0; i < o->ntabs; i++)
            if (!strcasecmp(o->tabs[i].name, table) || (o->tabs[i].alias && !strcasecmp(o->tabs[i].alias, table)))
                if (o->tabs[i].it && (o->tabs[i].it->rodata || o->tabs[i].it->rsro)) return 1;
    }
    return 0;
}
/* the error of an INSERT (0), UPDATE (1), DELETE (2) of a table that is not updatable (rodata): 0, or its number with
 * its message (Paradox: DELETE 3073 in Jet 3.5, an INSERT through a link 3207, VB6 oracle DEV-28 i8) */
int dao_isam_roerr(ddb *d, const char *table, int kind, char *msg, int cap)
{
    if (!d || !table) return 0;
    char src[300];
    int link = schema_link(d, table, 0, 0, src, sizeof src, 0, 0) && *src;
    if (link) table = src;
    for (int k = -1; k < d->next; k++) {
        osrc *o = k < 0 ? (osrc *)d->odbc : (osrc *)d->ext[k].odbc;
        if (!o || !o->is) continue;
        for (int i = 0; i < o->ntabs; i++) {
            if (strcasecmp(o->tabs[i].name, table) && !(o->tabs[i].alias && !strcasecmp(o->tabs[i].alias, table))) continue;
            itab *it = o->tabs[i].it;
            if (!it || !it->rodata) continue;
            if (kind == 0 && link && it->rolink == 3207) { snprintf(msg, (size_t)cap, "Operation not supported on a Paradox table with no primary key."); return 3207; }
            if (kind == 2 && it->rodel != 3073) { snprintf(msg, (size_t)cap, "Could not delete from specified tables."); return 3086; }
            snprintf(msg, (size_t)cap, "Operation must use an updateable query.");
            return 3073;
        }
    }
    return 0;
}
int dao_isam_nullbool(ddb *d)
{
    if (!d) return 0;
    for (int i = -1; i < d->next; i++) {       /* (the database itself, or one it links to / reads with IN) */
        osrc *o = i < 0 ? (osrc *)d->odbc : (osrc *)d->ext[i].odbc;
        if (o && o->is && ((o->is->kind == IK_XBASE && (o->is->jet35 || o->is->ver >= 20)) || o->is->kind == IK_EXCEL || o->is->kind == IK_LOTUS)) return 1;
    }
    return 0;
}
int dao_isam_nfile(ddb *d, const char *table)
{
    osrc *o = d && d->odbc ? d->odbc : 0;
    if (!o || !o->is || !table) return 0;
    for (int i = 0; i < o->ntabs; i++)
        if (!strcasecmp(o->tabs[i].name, table) || (o->tabs[i].alias && !strcasecmp(o->tabs[i].alias, table)))
            return o->tabs[i].it ? o->tabs[i].it->nfile : 0;
    return 0;
}
/* each ISAM source of a connection: its changes to the files */
int dao_isam_flush(ddb *d)
{
    if (!d || !d->db) return 0;
    int r = 0;
    for (int i = -1; i < d->next && !r; i++) {
        osrc *o = i < 0 ? (osrc *)d->odbc : (osrc *)d->ext[i].odbc;
        if (!o || !o->is) continue;
        char sch[32]; schema_name(i < 0 ? 0 : i + 1, sch);
        r = isam_flush_src(d, sch, o, "DAO.Database");
        if (i >= 0) isam_wk_session(o->is);     /* (a statement through another database: a session of its own) */
    }
    return r;
}

static void isam_forget(osrc *o, const char *name)
{
    for (int i = 0; i < o->ntabs; i++) {
        if (strcasecmp(o->tabs[i].name, name)) continue;
        otab *t = &o->tabs[i];
        isam_tab_free(t->it);
        otab_clear(t);
        free(t->name); free(t->alias);
        memmove(&o->tabs[i], &o->tabs[i + 1], sizeof(otab) * (size_t)(o->ntabs - i - 1));
        o->ntabs--;
        break;
    }
    char real[256];
    if (schema_has_table(o->mx, name, real, sizeof real) == 1) {
        schema_drop_table(o->mx, real);
        if (vb_errpend) vb_err_clear_pending();
    } else {
        jbuf s = { 0 };
        jb_s(&s, "DROP TABLE IF EXISTS "); jb_qid(&s, name, -1); jb_s(&s, "; DELETE FROM MSysLB_Tables WHERE name = "); jb_qstr(&s, name, -1);
        sqlite3_exec(o->mx->db, s.p, 0, 0, 0);
        jb_free(&s);
    }
    jbuf s = { 0 };
    jb_s(&s, "DELETE FROM MSysLB_IsamLog WHERE tbl = "); jb_qstr(&s, name, -1);
    sqlite3_exec(o->mx->db, s.p, 0, 0, 0);
    jb_free(&s);
}

/* ---------------------------------------------------------------- DDL */
static void cols_of_dtd(dtd *t, icol **out, int *n)
{
    *n = t->fields->n;
    *out = calloc((size_t)(*n ? *n : 1), sizeof(icol));
    for (int i = 0; i < *n; i++) {
        dfld *f = (dfld *)t->fields->items[i];
        snprintf((*out)[i].name, sizeof (*out)[i].name, "%s", f->name);
        (*out)[i].type = f->type;
        (*out)[i].size = f->size;
    }
}
static void idx_of_dix(dix *ix, iidx *x)
{
    memset(x, 0, sizeof *x);
    snprintf(x->name, sizeof x->name, "%s", ix->name ? ix->name : "");
    x->unique = ix->unique; x->primary = ix->primary;
    for (int k = 0; k < ix->fields->n && k < 8; k++) {
        dfld *f = (dfld *)ix->fields->items[k];
        snprintf(x->flds[k], sizeof x->flds[k], "%s", f->name);
        x->desc[k] = (f->attrs & dbDescending) != 0;
        x->nf++;
    }
}
static int isam_create_table(osrc *o, dtd *t, const char *src)
{
    if (!t->name || !*t->name || t->fields->n == 0) { dao_raise(3264, src, "No field defined--cannot append TableDef or Index."); return -1; }
    char real[1024];
    if (isam_table_name(o->is, t->name, real, sizeof real)) { dao_raise(3010, src, "Table '%s' already exists.", t->name); return -1; }
    icol *cols; int n;
    cols_of_dtd(t, &cols, &n);
    iidx *ix = calloc((size_t)(t->indexes->n ? t->indexes->n : 1), sizeof(iidx));
    for (int i = 0; i < t->indexes->n; i++) idx_of_dix((dix *)t->indexes->items[i], &ix[i]);
    char msg[1024];
    int e = isam_create(o->is, t->name, cols, n, ix, t->indexes->n, msg, sizeof msg);
    free(cols); free(ix);
    if (e) { isam_raise(e, src, msg); return -1; }
    isam_forget(o, t->name);
    t->appended = 1;
    for (int i = 0; i < t->fields->n; i++) ((dfld *)t->fields->items[i])->appended = 1;
    for (int i = 0; i < t->indexes->n; i++) ((dix *)t->indexes->items[i])->appended = 1;
    return isam_table(o, t->name) ? 0 : -1;
}
static int isam_drop_table(osrc *o, const char *name, const char *src)
{
    char msg[1024];
    otab *t = isam_table(o, name);
    char real[1024];
    snprintf(real, sizeof real, "%s", t ? t->name : name);
    int e = isam_drop(o->is, real, msg, sizeof msg);
    if (e) { isam_raise(e, src, msg); return -1; }
    isam_forget(o, real);
    return 0;
}
static int isam_create_index(osrc *o, const char *table, dix *ix, const char *src)
{
    otab *t = isam_table(o, table);
    if (!t || !t->it) { dao_raise(3371, src, "Cannot find table or constraint."); return -1; }
    iidx x; idx_of_dix(ix, &x);
    snprintf(x.given, sizeof x.given, "%s", table);
    char msg[1024];
    int e = isam_index(t->it, &x, msg, sizeof msg);
    if (e) { isam_raise(e, src, msg); return -1; }
    char nm[1024]; snprintf(nm, sizeof nm, "%s", t->name);
    isam_forget(o, nm);
    isam_table(o, nm);
    ix->appended = 1;
    return 0;
}
static int isam_drop_index2(osrc *o, const char *table, const char *index, const char *src)
{
    otab *t = isam_table(o, table);
    if (!t || !t->it) { dao_raise(3371, src, "Cannot find table or constraint."); return -1; }
    char msg[1024];
    int e = isam_drop_index(t->it, index, msg, sizeof msg);
    if (e) { isam_raise(e, src, msg); return -1; }
    char nm[1024]; snprintf(nm, sizeof nm, "%s", t->name);
    isam_forget(o, nm);
    isam_table(o, nm);
    return 0;
}
static int isam_add_field2(osrc *o, const char *table, dfld *fl, const char *src)
{
    otab *t = isam_table(o, table);
    if (!t || !t->it) { dao_raise(3371, src, "Cannot find table or constraint."); return -1; }
    icol c; memset(&c, 0, sizeof c);
    snprintf(c.name, sizeof c.name, "%s", fl->name);
    c.type = fl->type; c.size = fl->size;
    char msg[1024];
    int e = isam_add_field(t->it, &c, msg, sizeof msg);
    if (e) { isam_raise(e, src, msg); return -1; }
    char nm[1024]; snprintf(nm, sizeof nm, "%s", t->name);
    isam_forget(o, nm);
    isam_table(o, nm);
    fl->appended = 1;
    return 0;
}
static int isam_drop_field2(osrc *o, const char *table, const char *field, const char *src)
{
    otab *t = isam_table(o, table);
    if (!t || !t->it) { dao_raise(3371, src, "Cannot find table or constraint."); return -1; }
    char msg[1024];
    int e = isam_drop_field(t->it, field, msg, sizeof msg);
    if (e) { isam_raise(e, src, msg); return -1; }
    char nm[1024]; snprintf(nm, sizeof nm, "%s", t->name);
    isam_forget(o, nm);
    isam_table(o, nm);
    return 0;
}
/* SELECT ... INTO a table of an ISAM: the file made with the columns of the result, its rows added */
static long isam_select_into(ddb *d, osrc *o, jsql *j, vbvar *vals)
{
    char real[1024];
    if (isam_table_name(o->is, j->into, real, sizeof real)) { dao_raise(3010, "DAO.Database", "Table '%s' already exists.", j->into); return -1; }
    sqlite3_stmt *st = 0;
    int rc = sqlite3_prepare_v2(d->db, j->sql, -1, &st, 0);
    if (rc != SQLITE_OK) { dao_raise_sqlite(d, rc, "DAO.Database"); return -1; }
    for (int i = 0; i < j->nbinds; i++) jet_bind(st, i + 1, vals[i], 0);
    int nc = sqlite3_column_count(st);
    icol *cols = calloc((size_t)(nc ? nc : 1), sizeof(icol));
    for (int i = 0; i < nc; i++) {
        int size, attrs;
        int type = jet_decl_type(sqlite3_column_decltype(st, i), &size, &attrs);
        rcol c; memset(&c, 0, sizeof c);
        const char *tn = sqlite3_column_table_name(st, i), *on = sqlite3_column_origin_name(st, i);
        const char *dn = sqlite3_column_database_name(st, i);
        schema_qualify(dn && !strncmp(dn, "lbext", 5) ? dn : 0);
        if (tn && on && schema_field_info(d, tn, on, &c)) { type = c.type; size = c.size; }
        schema_qualify(0);
        free(c.defval);
        if (!type) for (int k = 0; k < j->nctypes; k++)     /* (a computed column: its type, phase 52) */
            if (!strcasecmp(j->ctypes[k].name, sqlite3_column_name(st, i))) { type = j->ctypes[k].type; size = type == dbText ? 255 : 0; break; }
        if (!type) type = dbText, size = 255;
        snprintf(cols[i].name, sizeof cols[i].name, "%s", sqlite3_column_name(st, i));
        cols[i].type = type; cols[i].size = size;
    }
    char msg[1024];
    isam_into_now = 1;
    int e = isam_create(o->is, j->into, cols, nc, 0, 0, msg, sizeof msg);
    isam_into_now = 0;
    if (e) { free(cols); sqlite3_finalize(st); isam_raise(e, "DAO.Database", msg); return -1; }
    free(cols);
    isam_forget(o, j->into);
    otab *t = isam_table(o, j->into);
    /* (the types of the columns written: Jet's, not those read again from the new file) */
    if (t && t->it) for (int i = 0; i < t->it->ncols && i < nc; i++) {
        int size, attrs;
        int type = jet_decl_type(sqlite3_column_decltype(st, i), &size, &attrs);
        rcol c; memset(&c, 0, sizeof c);
        const char *tn = sqlite3_column_table_name(st, i), *on = sqlite3_column_origin_name(st, i);
        const char *dn = sqlite3_column_database_name(st, i);
        schema_qualify(dn && !strncmp(dn, "lbext", 5) ? dn : 0);
        if (tn && on && schema_field_info(d, tn, on, &c)) { type = c.type; size = c.size; }
        schema_qualify(0);
        free(c.defval);
        if (!type) for (int k = 0; k < j->nctypes; k++)
            if (!strcasecmp(j->ctypes[k].name, sqlite3_column_name(st, i))) { type = j->ctypes[k].type; break; }
        if (type) { t->it->cols[i].type = type; t->types[i] = type; }
    }
    if (!t || !t->it) { sqlite3_finalize(st); dao_raise(3011, "DAO.Database", "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", j->into); return -1; }
    if (t->it->err) { sqlite3_finalize(st); isam_raise(t->it->err, "DAO.Database", t->it->msg); return -1; }
    long n = 0;
    while (sqlite3_step(st) == SQLITE_ROW) {
        vb_i32 mk = vb_mark();
        ival *v = calloc((size_t)(t->ncols ? t->ncols : 1), sizeof(ival));
        for (int i = 0; i < t->ncols && i < nc; i++) var_iv(jet_column(st, i, t->types[i]), &v[i]);
        int rec;
        e = isam_insert(t->it, v, &rec, msg, sizeof msg);
        for (int i = 0; i < t->ncols; i++) iv_free(&v[i]);
        free(v);
        vb_release(mk);
        if (e) break;
        n++;
    }
    sqlite3_finalize(st);
    if (!e) e = isam_commit(t->it, msg, sizeof msg);
    if (e) { isam_raise(e, "DAO.Database", msg); return -1; }
    /* the copy again from the file */
    char nm[1024]; snprintf(nm, sizeof nm, "%s", t->name);
    isam_forget(o, nm);
    if (o != d->odbc) isam_wk_session(o->is);  /* (phase 52: a statement through another database) */
    return n;
}
/* the tables of the source (TableDefs) */
static void isam_sync(osrc *o)
{
    char **names = 0;
    int n = isam_tables(o->is, &names);
    for (int i = 0; i < n; i++) { isam_table(o, names[i]); free(names[i]); }
    free(names);
}

/* OpenDatabase(path, , , "Text;" ...) */
static vbobj isam_db_open(dws *w, const char *path, const char *connect, int ro)
{
    osrc *o = isam_src_open(connect, path, "DAO.Workspace");
    if (!o) return 0;
    ddb *d = db_new(w, o->dbname);
    /* (the Connect as this OpenDatabase gave it; the copy written by this connection too: read-only as Jet says it) */
    free(d->connect);
    d->connect = malloc(strlen(connect) + 2);
    strcpy(d->connect, connect);
    if (!strchr(connect, ';') || ((o->is->kind == IK_HTML || o->is->kind == IK_LOTUS) && *connect && connect[strlen(connect) - 1] != ';'))
        strcat(d->connect, ";");                /* (HTML, Lotus: Jet ends it with ";" - phase 52) */
    if (db_connect(d, o->file, 0, 0) != SQLITE_OK) {
        vb_orelease((vbobj)d);
        dao_raise(3051, "DAO.Workspace", "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", o->file);
        return 0;
    }
    sqlite3_exec(d->db, "PRAGMA journal_mode = MEMORY", 0, 0, 0);
    if (ro || o->is->ro) d->ro = 1;
    d->odbc = o;
    d->remote = 0;
    coll_add(w->dbs, (vbobj)d);
    vb_orelease((vbobj)d);
    return (vbobj)d;
}
