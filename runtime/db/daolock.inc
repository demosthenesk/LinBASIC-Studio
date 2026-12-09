/* daolock.inc - phase 27: a Jet file other programs have open at the same time (included by dao.c).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION).
 *
 * The programs share the SQLite copy of the .mdb; jetlock.c gives the locks of Jet between them. Here, for the
 * database itself ("main") and for each attached Jet file ("lbext<n>": a linked table's, IN 'file'), a djl:
 *  - the page of a row (the rows a page of Jet holds: the sizes of its fields; a row of its own when the locks are of
 *    rows), its lock for Edit / Update / Delete (daors.c);
 *  - the temp triggers of the connection on each table: lb_lock() before a change of a row (a row of a page another
 *    session locked: skipped, as Jet's Execute skips it, or 3260 with dbFailOnError; a table another denies: 3262),
 *    and in a transaction the undo log (MSysLB_Undo, the old rows in MSysLB_Old_<table>, in the same file): each change
 *    is written at once, so the others can change the other pages, and a Rollback writes the old rows back; the pages
 *    it changed stay locked to its end;
 *  - the old rows of the others' transactions for what this session reads (temp tables, while a recordset is read:
 *    Jet's isolation);
 *  - the undo log of a program that ended in a transaction (no Rollback): written back by the next one. */
#include "jetlock.h"

djl *dao_jl_of(ddb *d, int ext)
{
    if (!d) return 0;
    if (ext <= 0) return d->jl;
    return ext <= DAO_MAXEXT ? d->xjl[ext - 1] : 0;
}
static jlsess *JS(ddb *d) { return d && d->jl ? d->jl->s : 0; }
/* every session of the connection */
#define EACH_JL(d, j) for (int _k = 0; _k <= (d)->next && _k <= DAO_MAXEXT; _k++) for (djl *j = dao_jl_of((d), _k); j; j = 0)

int dao_jl_others(djl *j)
{
    if (!j) return 0;
    long long now = jl_now_ms();
    if (!j->ot || now - j->ot > 200) { j->others = jl_others(j->s); j->ot = now ? now : 1; }
    return j->others;
}

/* ---------------------------------------------------------------- pages */
static int rpp_compute(djl *j, const char *table)
{
    int bytes = 4, nvar = 0, ncol = 0;
    sqlite3_stmt *st = 0;
    char sql[200];
    snprintf(sql, sizeof sql, "SELECT type, size FROM \"%s\".MSysLB_Fields WHERE tbl = ?1 COLLATE NOCASE", j->sch);
    if (sqlite3_prepare_v2(j->d->db, sql, -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, table, -1, SQLITE_STATIC);
        while (sqlite3_step(st) == SQLITE_ROW) {
            int t = sqlite3_column_int(st, 0), sz = sqlite3_column_int(st, 1);
            ncol++;
            switch (t) {
            case dbBoolean: case dbByte: bytes += 1; break;
            case dbInteger: bytes += 2; break;
            case dbLong: case dbSingle: bytes += 4; break;
            case dbCurrency: case dbDouble: case dbDate: bytes += 8; break;
            case dbGUID: bytes += 16; break;
            case dbDecimal: bytes += 17; break;
            case dbText: case dbBinary: bytes += sz > 0 ? sz : 255; nvar++; break;
            default: bytes += 12; nvar++;       /* Memo, OLE Object: a pointer to their pages */
            }
        }
        sqlite3_finalize(st);
    }
    bytes += (ncol + 7) / 8 + 2 * nvar + 2;
    int ver = 40;
    if (j->ext == 0) ver = j->d->version;
    else {
        snprintf(sql, sizeof sql, "SELECT value FROM \"%s\".MSysLB_Props WHERE name = 'Version'", j->sch);
        if (sqlite3_prepare_v2(j->d->db, sql, -1, &st, 0) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW)
            ver = (int)(atof((const char *)sqlite3_column_text(st, 0)) * 10 + 0.5);
        sqlite3_finalize(st);
    }
    int rpp = ((ver == 30 ? 2048 : 4096) - 14) / (bytes + 2);
    return rpp < 1 ? 1 : rpp > 255 ? 255 : rpp;
}
long long dao_page_of(djl *j, const char *table, sqlite3_int64 rid)
{
    if (!j || jl_rowlevel(j->s)) return rid;
    int rpp = 0;
    for (int i = 0; i < j->nrpp; i++) if (!strcasecmp(j->rpp[i].t, table)) { rpp = j->rpp[i].rpp; break; }
    if (!rpp) {
        rpp = rpp_compute(j, table);
        j->rpp = realloc(j->rpp, sizeof *j->rpp * (size_t)(j->nrpp + 1));
        j->rpp[j->nrpp].t = strdup(table); j->rpp[j->nrpp].rpp = rpp;
        j->nrpp++;
    }
    return rid < 1 ? 0 : (rid - 1) / rpp;
}
long long dao_page_new(djl *j, const char *table)
{
    jbuf s = { 0 };
    jb_f(&s, "SELECT max(rowid) FROM \"%s\".", j->sch); jb_qid(&s, table, -1);
    sqlite3_stmt *st = 0;
    sqlite3_int64 m = 0;
    if (sqlite3_prepare_v2(j->d->db, s.p, -1, &st, 0) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW) m = sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    jb_free(&s);
    return dao_page_of(j, table, m + 1);
}
int dao_lock_page(djl *j, const char *table, long long page, const char *src)
{
    if (!j) return 0;
    char msg[300];
    int e = jl_page(j->s, table, page, msg, sizeof msg);
    if (e) { dao_raise(e, src, "%s", msg); return -1; }
    return 0;
}
void dao_unlock_page(djl *j, const char *table, long long page) { if (j) jl_unpage(j->s, table, page); }
int dao_deny_state(djl *j, const char *table, int raise, const char *src)
{
    if (!j || !table) return 0;
    char msg[300];
    int st = jl_table_state(j->s, table, msg, sizeof msg);
    if (st && raise) dao_raise(st == 2 ? 3261 : 3262, src, "%s", msg);
    return st;
}
int dao_ddl_check(ddb *d, const char *table)
{
    if (!JS(d) || !table) return 0;
    char msg[300];
    int e = jl_ddl(JS(d), table, msg, sizeof msg);
    if (e) { dao_raise(e, "DAO.Database", "%s", msg); return -1; }
    return 0;
}

/* ---------------------------------------------------------------- the functions of the triggers */
static djl *fn_jl(sqlite3_context *cx, int argc, sqlite3_value **v)
{
    ddb *d = sqlite3_user_data(cx);
    return dao_jl_of(d, argc > 0 ? sqlite3_value_int(v[argc - 1]) : 0);
}
static void f_lb_txn(sqlite3_context *cx, int argc, sqlite3_value **v)
{
    djl *j = fn_jl(cx, argc, v);
    sqlite3_result_int(cx, j && !j->replay ? j->ulvl : 0);
}
static void f_lb_sess(sqlite3_context *cx, int argc, sqlite3_value **v)
{
    djl *j = fn_jl(cx, argc, v);
    sqlite3_result_int64(cx, j ? jl_id(j->s) : 0);
}
/* lb_lock(table, rowid, n): 0 the row may change, 1 it is skipped (a page another session locked); an error: 3260 /
 * 3188 (dbFailOnError), 3262 / 3261 (another denies the table) */
static void f_lb_lock(sqlite3_context *cx, int argc, sqlite3_value **v)
{
    djl *j = fn_jl(cx, argc, v);
    const char *t = (const char *)sqlite3_value_text(v[0]);
    if (!j || j->replay || !t) { sqlite3_result_int(cx, 0); return; }
    long long now = jl_now_ms();
    if (j->cgen != j->gen || now - j->ct > 200 || !j->ctab || strcasecmp(j->ctab, t)) {
        free(j->ctab); j->ctab = strdup(t);
        j->cgen = j->gen; j->ct = now; j->cpage = -1;
        j->cothers = jl_others(j->s);
        j->cstate = j->cothers ? jl_table_state(j->s, t, j->cmsg, sizeof j->cmsg) : 0;
    }
    if (j->cstate) {
        char m[340];
        snprintf(m, sizeof m, "LBJ%d %s", j->cstate == 2 ? 3261 : 3262, j->cmsg);
        sqlite3_result_error(cx, m, -1);
        return;
    }
    if (sqlite3_value_type(v[1]) == SQLITE_NULL || (!j->cothers && !j->ulvl)) { sqlite3_result_int(cx, 0); return; }
    long long page = dao_page_of(j, t, sqlite3_value_int64(v[1]));
    if (page == j->cpage) { sqlite3_result_int(cx, j->cres); return; }
    char msg[300];
    jl_retry(0);                                /* (no waiting with SQLite's write lock held: the statement is tried again) */
    int e = j->ulvl > 0 ? jl_page_hold(j->s, t, page, msg, sizeof msg) : jl_page_test(j->s, t, page, msg, sizeof msg);
    jl_retry(-1);
    if (e && j->fail) {
        char m[340];
        snprintf(m, sizeof m, "LBJ%d %s", e, msg);
        sqlite3_result_error(cx, m, -1);
        return;
    }
    j->cpage = page; j->cres = e ? 1 : 0;
    sqlite3_result_int(cx, j->cres);
}
static void jl_functions(ddb *d)
{
    if (d->jlfun || !d->db) return;
    sqlite3_create_function(d->db, "lb_lock", 3, SQLITE_UTF8, d, f_lb_lock, 0, 0);
    sqlite3_create_function(d->db, "lb_txn", 1, SQLITE_UTF8, d, f_lb_txn, 0, 0);
    sqlite3_create_function(d->db, "lb_sess", 1, SQLITE_UTF8, d, f_lb_sess, 0, 0);
    d->jlfun = 1;
}

/* ---------------------------------------------------------------- the triggers */
static void sql_lit(jbuf *s, const char *t)
{
    jb_s(s, "'");
    for (; *t; t++) { if (*t == '\'') jb_s(s, "''"); else jb_put(s, t, 1); }
    jb_s(s, "'");
}
static char *old_name(const char *t)
{
    char *n = malloc(strlen(t) + 12);
    sprintf(n, "MSysLB_Old_%s", t);
    return n;
}
/* the columns of a table of a database of the connection (malloc'd names) */
static int table_cols(djl *j, const char *t, char ***out, char ***types)
{
    *out = 0; if (types) *types = 0;
    int n = 0;
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(j->d->db, "SELECT name, type FROM pragma_table_info(?1, ?2)", -1, &st, 0) != SQLITE_OK) return 0;
    sqlite3_bind_text(st, 1, t, -1, SQLITE_STATIC);
    sqlite3_bind_text(st, 2, j->sch, -1, SQLITE_STATIC);
    while (sqlite3_step(st) == SQLITE_ROW) {
        *out = realloc(*out, sizeof(char *) * (size_t)(n + 1));
        (*out)[n] = strdup((const char *)sqlite3_column_text(st, 0));
        if (types) {
            *types = realloc(*types, sizeof(char *) * (size_t)(n + 1));
            const char *ty = (const char *)sqlite3_column_text(st, 1);
            (*types)[n] = strdup(ty ? ty : "");
        }
        n++;
    }
    sqlite3_finalize(st);
    return n;
}
static void cols_free_n(char **c, int n) { for (int i = 0; i < n; i++) free(c[i]); free(c); }
static void cols_list(jbuf *s, char **c, int n, const char *pre)
{
    for (int i = 0; i < n; i++) { if (i) jb_s(s, ", "); if (pre) jb_s(s, pre); jb_qid(s, c[i], -1); }
}
static void sch_q(jbuf *s, djl *j, const char *name) { jb_f(s, "\"%s\".", j->sch); jb_qid(s, name, -1); }

static void jl_table_triggers(djl *j, const char *t, int undo)
{
    jbuf s = { 0 };
    static const char *const ops[3] = { "UPDATE", "DELETE", "INSERT" };
    static const char ch[3] = { 'u', 'd', 'i' };
    for (int k = 0; k < 3; k++) {
        jbuf nm = { 0 };
        jb_f(&nm, "lbk:%d:%s:%c", j->ext, t, ch[k]);
        jb_s(&s, "CREATE TEMP TRIGGER IF NOT EXISTS "); jb_qid(&s, nm.p, -1);
        jb_f(&s, " BEFORE %s ON ", ops[k]); sch_q(&s, j, t);
        jb_s(&s, " WHEN lb_lock("); sql_lit(&s, t); jb_f(&s, k == 2 ? ", NULL, %d)" : ", OLD.rowid, %d)", j->ext);
        jb_s(&s, " BEGIN SELECT RAISE(IGNORE); END;\n");
        jb_free(&nm);
    }
    if (undo) {
        char **c; int n = table_cols(j, t, &c, 0);
        char *o = old_name(t);
        jb_s(&s, "CREATE TABLE IF NOT EXISTS "); sch_q(&s, j, o); jb_s(&s, " (lb_seq INTEGER PRIMARY KEY");
        for (int i = 0; i < n; i++) { jb_s(&s, ", "); jb_qid(&s, c[i], -1); }
        jb_s(&s, ");\n");
        sqlite3_exec(j->d->db, s.p, 0, 0, 0);
        s.n = 0;
        /* (a table changed since: the columns the log of its old rows lacks) */
        char **oc; int on = table_cols(j, o, &oc, 0);
        for (int i = 0; i < n; i++) {
            int has = 0;
            for (int k = 0; k < on; k++) if (!strcasecmp(oc[k], c[i])) has = 1;
            if (!has) { jb_s(&s, "ALTER TABLE "); sch_q(&s, j, o); jb_s(&s, " ADD COLUMN "); jb_qid(&s, c[i], -1); jb_s(&s, ";\n"); }
        }
        cols_free_n(oc, on);
        for (int k = 0; k < 3; k++) {
            jbuf nm = { 0 };
            jb_f(&nm, "lbu:%d:%s:%c", j->ext, t, ch[k]);
            jb_s(&s, "CREATE TEMP TRIGGER IF NOT EXISTS "); jb_qid(&s, nm.p, -1);
            jb_f(&s, " AFTER %s ON ", ops[k]); sch_q(&s, j, t);
            jb_f(&s, " WHEN lb_txn(%d) > 0 BEGIN INSERT INTO \"%s\".MSysLB_Undo (sess, lvl, tbl, op, rid, orid) VALUES "
                     "(lb_sess(%d), lb_txn(%d), ", j->ext, j->sch, j->ext, j->ext);
            sql_lit(&s, t);
            jb_s(&s, k == 0 ? ", 'U', NEW.rowid, OLD.rowid);" : k == 1 ? ", 'D', OLD.rowid, OLD.rowid);" : ", 'I', NEW.rowid, NEW.rowid);");
            if (k < 2) {
                jb_s(&s, " INSERT INTO "); sch_q(&s, j, o); jb_s(&s, " (lb_seq, "); cols_list(&s, c, n, 0);
                jb_s(&s, ") VALUES (last_insert_rowid(), "); cols_list(&s, c, n, "OLD."); jb_s(&s, ");");
            }
            jb_s(&s, " END;\n");
            jb_free(&nm);
        }
        cols_free_n(c, n);
        free(o);
    }
    sqlite3_exec(j->d->db, s.p, 0, 0, 0);
    jb_free(&s);
}
/* the user tables of a database of the connection */
static int user_tables(djl *j, char ***out)
{
    *out = 0;
    int n = 0;
    char sql[200];
    snprintf(sql, sizeof sql, "SELECT name FROM \"%s\".sqlite_master WHERE type = 'table' AND name NOT LIKE 'MSys%%' AND name NOT LIKE 'sqlite!_%%' ESCAPE '!'", j->sch);
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(j->d->db, sql, -1, &st, 0) != SQLITE_OK) return 0;
    while (sqlite3_step(st) == SQLITE_ROW) {
        *out = realloc(*out, sizeof(char *) * (size_t)(n + 1));
        (*out)[n++] = strdup((const char *)sqlite3_column_text(st, 0));
    }
    sqlite3_finalize(st);
    return n;
}
static int schema_ver(djl *j)
{
    sqlite3_stmt *st = 0;
    int v = -1;
    char sql[80];
    snprintf(sql, sizeof sql, "PRAGMA \"%s\".schema_version", j->sch);
    if (sqlite3_prepare_v2(j->d->db, sql, -1, &st, 0) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW) v = sqlite3_column_int(st, 0);
    sqlite3_finalize(st);
    return v;
}
static void jl_triggers(djl *j, int level)
{
    ddb *d = j->d;
    if (d->ro || !d->db) return;
    if (level >= 2) {
        char sql[400];
        snprintf(sql, sizeof sql, "CREATE TABLE IF NOT EXISTS \"%s\".MSysLB_Undo (seq INTEGER PRIMARY KEY, sess INTEGER, lvl INTEGER, "
                                  "tbl TEXT, op TEXT, rid INTEGER, orid INTEGER);"
                                  "CREATE INDEX IF NOT EXISTS \"%s\".MSysLB_UndoSess ON MSysLB_Undo (sess, tbl)", j->sch, j->sch);
        sqlite3_exec(d->db, sql, 0, 0, 0);
    }
    char **t; int n = user_tables(j, &t);
    for (int i = 0; i < n; i++) jl_table_triggers(j, t[i], level >= 2);
    cols_free_n(t, n);
    j->trig = level;
    j->sver = schema_ver(j);
}
void dao_jl_after_ddl(ddb *d)
{
    EACH_JL(d, j) {
        for (int i = 0; i < j->nrpp; i++) free(j->rpp[i].t);
        free(j->rpp); j->rpp = 0; j->nrpp = 0;
        j->sver = -2;
    }
}
/* before a change: the triggers of tables made since (by this program or another), dbFailOnError, a new statement */
static void jl_ensure(djl *j)
{
    if (!j || !j->trig || j->d->ro || !j->d->db) return;
    if (schema_ver(j) == j->sver) return;
    for (int i = 0; i < j->nrpp; i++) free(j->rpp[i].t);
    free(j->rpp); j->rpp = 0; j->nrpp = 0;
    jl_triggers(j, j->trig);
}
void dao_jl_prepare(ddb *d, int fail)
{
    if (!d) return;
    EACH_JL(d, j) { jl_ensure(j); j->fail = fail; j->gen++; }
}

/* ---------------------------------------------------------------- the undo log */
static int has_undo(djl *j, long long sess, int any)
{
    sqlite3_stmt *st = 0;
    int r = 0;
    char sql[160];
    snprintf(sql, sizeof sql, any ? "SELECT 1 FROM \"%s\".MSysLB_Undo LIMIT 1" : "SELECT 1 FROM \"%s\".MSysLB_Undo WHERE sess = ?1 LIMIT 1", j->sch);
    if (sqlite3_prepare_v2(j->d->db, sql, -1, &st, 0) == SQLITE_OK) {
        if (!any) sqlite3_bind_int64(st, 1, sess);
        r = sqlite3_step(st) == SQLITE_ROW;
    }
    sqlite3_finalize(st);
    return r;
}
static int exec_b(sqlite3 *db, const char *sql, const char *t, long long a, long long b)
{
    sqlite3_stmt *st = 0;
    int rc = sqlite3_prepare_v2(db, sql, -1, &st, 0);
    if (rc != SQLITE_OK) return rc;
    int np = sqlite3_bind_parameter_count(st);
    if (np >= 1) { if (t) sqlite3_bind_text(st, 1, t, -1, SQLITE_STATIC); else sqlite3_bind_int64(st, 1, a); }
    if (np >= 2) sqlite3_bind_int64(st, 2, t ? a : b);
    if (np >= 3) sqlite3_bind_int64(st, 3, b);
    rc = sqlite3_step(st);
    sqlite3_finalize(st);
    return rc == SQLITE_DONE || rc == SQLITE_ROW ? SQLITE_OK : rc;
}
static int begin_immediate(sqlite3 *db)
{
    for (int i = 0; i < 20; i++) if (sqlite3_exec(db, "BEGIN IMMEDIATE", 0, 0, 0) == SQLITE_OK) return 0;
    return -1;
}

/* the changes of a session at transaction levels from minlvl written back (newest first), its log of them deleted */
static void undo_replay(djl *j, long long sess, int minlvl)
{
    sqlite3 *db = j->d->db;
    struct ent { long long seq, rid; char op; char *t; } *e = 0;
    int n = 0;
    sqlite3_stmt *st = 0;
    char sql[200];
    snprintf(sql, sizeof sql, "SELECT seq, tbl, op, rid FROM \"%s\".MSysLB_Undo WHERE sess = ?1 AND lvl >= ?2 ORDER BY seq DESC", j->sch);
    if (sqlite3_prepare_v2(db, sql, -1, &st, 0) != SQLITE_OK) return;
    sqlite3_bind_int64(st, 1, sess); sqlite3_bind_int(st, 2, minlvl);
    while (sqlite3_step(st) == SQLITE_ROW) {
        e = realloc(e, sizeof *e * (size_t)(n + 1));
        e[n].seq = sqlite3_column_int64(st, 0);
        const char *t = (const char *)sqlite3_column_text(st, 1), *op = (const char *)sqlite3_column_text(st, 2);
        e[n].t = strdup(t ? t : "");
        e[n].op = op ? op[0] : 'U';
        e[n].rid = sqlite3_column_int64(st, 3);
        n++;
    }
    sqlite3_finalize(st);
    int was = 1;
    sqlite3_db_config(db, SQLITE_DBCONFIG_ENABLE_TRIGGER, -1, &was);
    sqlite3_db_config(db, SQLITE_DBCONFIG_ENABLE_TRIGGER, 0, (int *)0);
    j->replay = 1;
    int tx = sqlite3_get_autocommit(db) && begin_immediate(db) == 0;
    char *ct = 0; char **c = 0; int nc = 0;
    for (int i = 0; i < n; i++) {
        if (!ct || strcmp(ct, e[i].t)) { cols_free_n(c, nc); free(ct); ct = strdup(e[i].t); nc = table_cols(j, ct, &c, 0); }
        char *o = old_name(ct);
        jbuf s = { 0 };
        if (e[i].op == 'I') { jb_s(&s, "DELETE FROM "); sch_q(&s, j, ct); jb_s(&s, " WHERE rowid = ?1"); exec_b(db, s.p, 0, e[i].rid, 0); }
        else if (nc) {
            if (e[i].op == 'U') {
                jb_s(&s, "UPDATE "); sch_q(&s, j, ct); jb_s(&s, " SET ("); cols_list(&s, c, nc, 0);
                jb_s(&s, ") = (SELECT "); cols_list(&s, c, nc, 0); jb_s(&s, " FROM "); sch_q(&s, j, o);
                jb_s(&s, " WHERE lb_seq = ?1) WHERE rowid = ?2");
            } else {
                jb_s(&s, "INSERT OR REPLACE INTO "); sch_q(&s, j, ct); jb_s(&s, " (rowid, "); cols_list(&s, c, nc, 0);
                jb_s(&s, ") SELECT ?2, "); cols_list(&s, c, nc, 0); jb_s(&s, " FROM "); sch_q(&s, j, o); jb_s(&s, " WHERE lb_seq = ?1");
            }
            exec_b(db, s.p, 0, e[i].seq, e[i].rid);
            s.n = 0;
            jb_s(&s, "DELETE FROM "); sch_q(&s, j, o); jb_s(&s, " WHERE lb_seq = ?1");
            exec_b(db, s.p, 0, e[i].seq, 0);
        }
        jb_free(&s);
        free(o);
    }
    cols_free_n(c, nc); free(ct);
    snprintf(sql, sizeof sql, "DELETE FROM \"%s\".MSysLB_Undo WHERE sess = ?1 AND lvl >= ?2", j->sch);
    exec_b(db, sql, 0, sess, minlvl);
    if (tx) sqlite3_exec(db, "COMMIT", 0, 0, 0);
    j->replay = 0;
    sqlite3_db_config(db, SQLITE_DBCONFIG_ENABLE_TRIGGER, was, (int *)0);
    for (int i = 0; i < n; i++) free(e[i].t);
    free(e);
}
/* a commit: the log of the level kept by the outer one, or (the outermost) deleted */
static void undo_commit2(djl *j, long long sess, int level);
static void undo_commit(djl *j, long long sess, int level)
{
    long long t0 = jl_now_ms();
    undo_commit2(j, sess, level);
    jl_trace("commit", t0);
}
static void undo_commit2(djl *j, long long sess, int level)
{
    sqlite3 *db = j->d->db;
    char sql[200];
    if (level > 1) {
        sqlite3_stmt *st = 0;
        snprintf(sql, sizeof sql, "UPDATE \"%s\".MSysLB_Undo SET lvl = ?2 WHERE sess = ?1 AND lvl >= ?3", j->sch);
        if (sqlite3_prepare_v2(db, sql, -1, &st, 0) == SQLITE_OK) {
            sqlite3_bind_int64(st, 1, sess); sqlite3_bind_int(st, 2, level - 1); sqlite3_bind_int(st, 3, level);
            sqlite3_step(st);
        }
        sqlite3_finalize(st);
        return;
    }
    if (!has_undo(j, sess, 0)) return;
    int tx = sqlite3_get_autocommit(db) && begin_immediate(db) == 0;
    char **t = 0; int n = 0;
    sqlite3_stmt *st = 0;
    snprintf(sql, sizeof sql, "SELECT DISTINCT tbl FROM \"%s\".MSysLB_Undo WHERE sess = ?1", j->sch);
    if (sqlite3_prepare_v2(db, sql, -1, &st, 0) == SQLITE_OK) {
        sqlite3_bind_int64(st, 1, sess);
        while (sqlite3_step(st) == SQLITE_ROW) {
            t = realloc(t, sizeof(char *) * (size_t)(n + 1));
            t[n++] = strdup((const char *)sqlite3_column_text(st, 0));
        }
    }
    sqlite3_finalize(st);
    for (int i = 0; i < n; i++) {
        char *o = old_name(t[i]);
        jbuf s = { 0 };
        jb_s(&s, "DELETE FROM "); sch_q(&s, j, o);
        jb_f(&s, " WHERE lb_seq IN (SELECT seq FROM \"%s\".MSysLB_Undo WHERE tbl = ?1 AND sess = ?2)", j->sch);
        exec_b(db, s.p, t[i], sess, 0);
        jb_free(&s);
        free(o);
    }
    cols_free_n(t, n);
    snprintf(sql, sizeof sql, "DELETE FROM \"%s\".MSysLB_Undo WHERE sess = ?1", j->sch);
    exec_b(db, sql, 0, sess, 0);
    if (tx) sqlite3_exec(db, "COMMIT", 0, 0, 0);
}
/* a database whose changes the undo log keeps: a Jet file others may open (not exclusively, not read-only) */
static int undo_capable(djl *j) { return j && !j->d->ro && !jl_excl(j->s); }
/* a transaction of the connection: in the undo logs when every database of it can keep one (the database itself and
 * the attached ones: Jet files shared with other programs), otherwise in a SAVEPOINT as before */
int dao_undo_trans(ddb *d, int what, int level)
{
    if (!d || !d->db) return 0;
    if (what == 0 && level == 1) {
        int ok = undo_capable(d->jl) && d->jetfile;
        for (int i = 0; ok && i < d->next; i++) if (!undo_capable(d->xjl[i])) ok = 0;
        d->txundo = ok;
    }
    if (!d->txundo) return 0;
    EACH_JL(d, j) {
        if (what == 0) {
            if (j->trig < 2) jl_triggers(j, 2);
            else jl_ensure(j);
            j->ulvl = level;
            jl_level(j->s, level);
            continue;
        }
        if (j->ulvl < level) continue;          /* (attached inside the transaction: nothing of it here) */
        if (what == 1) undo_commit(j, jl_id(j->s), level);
        else undo_replay(j, jl_id(j->s), level);
        j->ulvl = level - 1;
        jl_level(j->s, level - 1);
    }
    if (what && level == 1) d->txundo = 0;
    return 1;
}
/* the logs of the sessions of programs that ended (or of this engine's slot before it was taken now) */
static void jl_recover(djl *j)
{
    if (!undo_capable(j)) return;
    long long *ids = 0; int n = 0;
    sqlite3_stmt *st = 0;
    char sql[120];
    snprintf(sql, sizeof sql, "SELECT DISTINCT sess FROM \"%s\".MSysLB_Undo", j->sch);
    if (sqlite3_prepare_v2(j->d->db, sql, -1, &st, 0) != SQLITE_OK) return;
    while (sqlite3_step(st) == SQLITE_ROW) { ids = realloc(ids, sizeof *ids * (size_t)(n + 1)); ids[n++] = sqlite3_column_int64(st, 0); }
    sqlite3_finalize(st);
    jlsess *s = j->s;
    long long me = jl_id(s);
    int fresh = jl_fresh(s);
    for (int i = 0; i < n; i++) {
        if (ids[i] == me) continue;
        int slot = (int)(ids[i] >> 40);
        if ((fresh >= 0 && slot == fresh) || !jl_session_alive(s, ids[i])) {
            jl_lock_other(s, 1, 1);
            undo_replay(j, ids[i], 0);
            jl_lock_other(s, 1, 0);
        }
    }
    free(ids);
}

/* ---------------------------------------------------------------- what this session reads of the others' transactions */
/* the name in the SQL of a table of an attached database ("lbext2"."T"), replaced by the temp table of its old rows */
static char *sql_replace_ci(const char *sql, const char *from, const char *to)
{
    jbuf b = { 0 };
    size_t fl = strlen(from);
    const char *p = sql;
    for (;;) {
        const char *h = strcasestr(p, from);
        if (!h) break;
        jb_put(&b, p, (int)(h - p));
        jb_s(&b, to);
        p = h + fl;
    }
    jb_s(&b, p);
    return b.p ? b.p : strdup("");
}
int dao_iso_begin(ddb *d, const char *sql, int ext, const char *table, sqlite3_int64 rid, char **out)
{
    if (out) *out = 0;
    if (!d || !d->db) return 0;
    int made = 0;
    char *cur = 0;                              /* (the SQL as changed so far) */
    for (int k = 0; k <= d->next && k <= DAO_MAXEXT; k++) {
        djl *j = dao_jl_of(d, k);
        if (!j || (table && k != ext) || !jl_others(j->s)) continue;
        long long me = jl_id(j->s);
        sqlite3_stmt *st = 0;
        char q[160];
        snprintf(q, sizeof q, "SELECT DISTINCT tbl FROM \"%s\".MSysLB_Undo WHERE sess <> ?1", j->sch);
        if (sqlite3_prepare_v2(d->db, q, -1, &st, 0) != SQLITE_OK) continue;
        sqlite3_bind_int64(st, 1, me);
        /* (one snapshot: a transaction that ends between the rows and the log would lose its rows) */
        sqlite3_exec(d->db, "SAVEPOINT lbiso", 0, 0, 0);
        char **t = 0; int n = 0;
        while (sqlite3_step(st) == SQLITE_ROW) {
            const char *nm = (const char *)sqlite3_column_text(st, 0);
            if (!nm) continue;
            if (table) { if (strcasecmp(nm, table)) continue; }
            else {
                char qn[300];
                if (k) snprintf(qn, sizeof qn, "\"%s\".\"%s\"", j->sch, nm); else snprintf(qn, sizeof qn, "\"%s\"", nm);
                if (!(sql && strcasestr(sql, qn))) continue;
            }
            t = realloc(t, sizeof(char *) * (size_t)(n + 1));
            t[n++] = strdup(nm);
        }
        sqlite3_finalize(st);
        for (int i = 0; i < n; i++) {
            char **c, **ty; int nc = table_cols(j, t[i], &c, &ty);
            char *o = old_name(t[i]);
            char tmp[300];
            if (k) snprintf(tmp, sizeof tmp, "lbiso%d_%s", k, t[i]); else snprintf(tmp, sizeof tmp, "%s", t[i]);
            jbuf s = { 0 };
            jb_s(&s, "DROP TABLE IF EXISTS temp."); jb_qid(&s, tmp, -1); jb_s(&s, "; CREATE TEMP TABLE "); jb_qid(&s, tmp, -1); jb_s(&s, " (");
            for (int c2 = 0; c2 < nc; c2++) { if (c2) jb_s(&s, ", "); jb_qid(&s, c[c2], -1); if (*ty[c2]) { jb_s(&s, " "); jb_s(&s, ty[c2]); } }
            jb_s(&s, ")");
            if (nc && sqlite3_exec(d->db, s.p, 0, 0, 0) == SQLITE_OK) {
                d->iso = realloc(d->iso, sizeof(char *) * (size_t)(d->niso + 1));
                d->iso[d->niso++] = strdup(tmp);
                made++;
                s.n = 0;
                jb_s(&s, "INSERT INTO temp."); jb_qid(&s, tmp, -1); jb_s(&s, " (rowid, "); cols_list(&s, c, nc, 0);
                jb_s(&s, ") SELECT rowid, "); cols_list(&s, c, nc, 0); jb_s(&s, " FROM "); sch_q(&s, j, t[i]);
                jb_f(&s, " WHERE rowid NOT IN (SELECT rid FROM \"%s\".MSysLB_Undo WHERE tbl = ?1 AND sess <> ?2)", j->sch);
                if (rid) jb_s(&s, " AND rowid = ?3");
                exec_b(d->db, s.p, t[i], me, rid);
                s.n = 0;
                jb_s(&s, "INSERT OR REPLACE INTO temp."); jb_qid(&s, tmp, -1); jb_s(&s, " (rowid, "); cols_list(&s, c, nc, 0);
                jb_s(&s, ") SELECT u.orid, "); cols_list(&s, c, nc, "o."); jb_f(&s, " FROM \"%s\".MSysLB_Undo u JOIN ", j->sch); sch_q(&s, j, o);
                jb_f(&s, " o ON o.lb_seq = u.seq WHERE u.tbl = ?1 AND u.sess <> ?2 AND u.op <> 'I' AND u.seq = "
                         "(SELECT min(seq) FROM \"%s\".MSysLB_Undo WHERE tbl = ?1 AND sess = u.sess AND rid = u.rid)", j->sch);
                if (rid) jb_s(&s, " AND u.orid = ?3");
                exec_b(d->db, s.p, t[i], me, rid);
                if (k && sql && out) {           /* ("lbextN"."T" of the SQL: temp."lbisoN_T") */
                    char from[300], to[320];
                    snprintf(from, sizeof from, "\"%s\".\"%s\"", j->sch, t[i]);
                    snprintf(to, sizeof to, "temp.\"%s\"", tmp);
                    char *nx = sql_replace_ci(cur ? cur : sql, from, to);
                    free(cur); cur = nx;
                }
            }
            jb_free(&s);
            free(o);
            cols_free_n(c, nc); cols_free_n(ty, nc);
        }
        cols_free_n(t, n);
        sqlite3_exec(d->db, "RELEASE lbiso", 0, 0, 0);
    }
    if (out) *out = cur; else free(cur);
    return made;
}
void dao_iso_end(ddb *d)
{
    if (!d || !d->niso) return;
    for (int i = 0; i < d->niso; i++) {
        jbuf s = { 0 };
        jb_s(&s, "DROP TABLE IF EXISTS temp."); jb_qid(&s, d->iso[i], -1);
        sqlite3_exec(d->db, s.p, 0, 0, 0);
        jb_free(&s);
        free(d->iso[i]);
    }
    free(d->iso); d->iso = 0; d->niso = 0;
}

/* ---------------------------------------------------------------- open, close */
static int open_engine, open_denywrite;         /* the next db_open is ADO's (dao_open_path_ado) */

static djl *jl_new(ddb *d, jlsess *s, int ext)
{
    djl *j = calloc(1, sizeof(djl));
    j->s = s; j->d = d; j->ext = ext;
    if (ext) snprintf(j->sch, sizeof j->sch, "lbext%d", ext); else snprintf(j->sch, sizeof j->sch, "main");
    return j;
}
static void jl_free(djl *j)
{
    if (!j) return;
    jl_close(j->s);
    for (int i = 0; i < j->nrpp; i++) free(j->rpp[i].t);
    free(j->rpp); free(j->ctab);
    free(j);
}
/* the session of a Jet file before its copy is used: 0, or -1 with the error raised */
static int jl_attach(ddb *d, const char *file, const char *shown, dws *w, int exclusive, int ro)
{
    int err; char msg[600];
    jlsess *s = jl_open(file, shown, open_engine, open_engine ? (const void *)d : (const void *)w, exclusive, ro,
                        open_denywrite, &err, msg, sizeof msg);
    if (!s) { dao_raise(err, "DAO.Workspace", "%s", msg); return -1; }
    d->jl = jl_new(d, s, 0);
    d->ado = open_engine;
    return 0;
}
/* an attached Jet file (a linked table's, IN 'file'): its session, before its copy is used; 0 or -1 with *err, msg */
static jlsess *jl_attach_ext(ddb *d, const char *file, const char *shown, int *err, char *msg, int cap)
{
    return jl_open(file, shown, d->ado, d->ado ? (const void *)d : (const void *)d->ws, 0, d->ro, 0, err, msg, cap);
}
/* ... attached as "lbext<n>": its triggers, the logs of programs that ended, the transaction it joins */
static void jl_attached(ddb *d, jlsess *s, int n)
{
    if (!s || n < 1 || n > DAO_MAXEXT) { if (s) jl_close(s); return; }
    djl *j = jl_new(d, s, n);
    d->xjl[n - 1] = j;
    jl_functions(d);
    if (!undo_capable(j)) return;
    jl_recover(j);
    int lvl = d->jl ? d->jl->ulvl : 0;
    jl_triggers(j, d->txundo && lvl ? 2 : 1);
    if (d->txundo && lvl) { j->ulvl = lvl; jl_level(j->s, lvl); }
}
/* after the copy is open: the functions and triggers of the connection, the logs of programs that ended */
static void jl_connected(ddb *d)
{
    if (!d->jl || !d->db) return;
    jl_functions(d);
    if (!undo_capable(d->jl)) return;
    jl_recover(d->jl);
    jl_triggers(d->jl, 1);
}
/* before the connection closes: a transaction not committed rolled back (every database of it) */
static void jl_before_close(ddb *d)
{
    if (!d->db) return;
    dao_iso_end(d);
    EACH_JL(d, j) if (j->ulvl > 0) { undo_replay(j, jl_id(j->s), 1); j->ulvl = 0; jl_level(j->s, 0); }
    d->txundo = 0;
}
static void jl_detach(ddb *d)
{
    jl_free(d->jl);
    d->jl = 0;
}
static void jl_detach_ext(ddb *d)
{
    for (int i = 0; i < DAO_MAXEXT; i++) { jl_free(d->xjl[i]); d->xjl[i] = 0; }
}
/* the Jet file may be written from the copy: no transaction of any session in the undo log (those of programs that
 * ended written back first) */
static int jl_may_export(ddb *d)
{
    if (!d->jl || !has_undo(d->jl, 0, 1)) return 1;
    jl_recover(d->jl);
    return !has_undo(d->jl, 0, 1);
}
