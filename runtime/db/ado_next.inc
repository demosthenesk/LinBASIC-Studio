/* ado_next.inc - the results of a batch or of a stored procedure through ODBC (Phase 64 part 2, included by
 * ado_odbc.inc): Recordset.NextRecordset, the closed recordsets of the statements without rows, RecordsAffected,
 * Nothing after the last result, the messages of each result in Connection.Errors and the InfoMessage event, the
 * output parameters and the return value of a Command. As VB6's ADO (MDAC 2.81 on Windows XP and Windows DAC 6.1 on
 * Windows 7 give the same) does it with SQL Server 7.0 (VB6 oracle tests/db/d_nextrs64, d_nextrsj64):
 *
 * - Execute / Open gives the first result: a recordset with its rows, or a closed one (State 0) for a statement that
 *   only changed rows (RecordsAffected its count). NextRecordset gives a NEW recordset each time (never the same
 *   object): rows, a closed one, or Nothing after the last (RecordsAffected -1; Errors then holds 265929 "No more
 *   results." of Source "Provider", and InfoMessage tells it). The old recordset closes - a client cursor's stays open.
 * - A recordset that has no results to come (Jet, MSPersist, one of the program's own, one the program closed or
 *   set apart from its connection): 3251 "Current provider does not support returning multiple recordsets from a single
 *   execution."; a change in progress: 3219.
 * - SQLOLEDB gives what SQL Server sends: each PRINT of the batch a closed result of its own, the row counts of the
 *   statements in a procedure, the messages of each result with it, an error of a later statement at NextRecordset.
 *   MSDASQL gives what the ODBC 2 driver gives: no results for the PRINTs or for the counts in a procedure, the messages
 *   after the first result lost, an error after a rowset at the MoveNext that reaches its end; a closed result more
 *   at the end of a procedure called with output parameters. The connections of SQLOLEDB are made through ODBC 3,
 *   whose results are SQLOLEDB's (lbo_connect_v), those of MSDASQL through ODBC 2.
 * - Another statement while results are pending: SQLOLEDB and the client cursors take them first (SQLOLEDB opens
 *   another connection); MSDASQL with a server cursor fails, "Connection is busy with results for another hstmt".
 * - The output parameters come when the recordset Execute gave is closed (or released) by the program, with
 *   adExecuteNoRecords, and (SQLOLEDB) at once when the procedure gave nothing but a closed result; never through
 *   NextRecordset (the parameters stay Empty, as in VB6).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

static vbvar par_coerce(int type, vbvar v);
static int odbc_fill(ars *r, acn *c, lbo_stmt *st, int nc, const char *sql, int *kept);
enum { OR_NONE, OR_ROWS, OR_COUNT, OR_ERROR, OR_END };
typedef struct oresult {
    int kind;
    long count;                         /* OR_COUNT: the rows changed (-1 not known) */
    long first;                         /* OR_ROWS: the row count the driver knew at its start (0: an empty SELECT) */
    vbobj rs;                           /* OR_ROWS taken out before their time: an ars with the rows (counted) */
    lbo_err *msgs; int nmsgs;           /* the messages that came with it */
    lbo_err *errs; int nerrs;           /* OR_ERROR: the errors */
    int positioned;                     /* OR_ERROR: the statement is already on the result after it */
} oresult;
typedef struct omulti {
    lbo_stmt *st;                       /* the statement (0: all of its results given or queued) */
    acn *c;                             /* the connection (not counted: odbc_close lets its statements go) */
    int ole;                            /* SQL Server's OLE DB provider (ODBC 3 results) */
    int proc;                           /* a call of a procedure */
    int params;                         /* parameters bound (MSDASQL: its messages are DB_S_ERRORSOCCURRED then) */
    int bycmd;                          /* run by a Command object (not Connection.Execute / Recordset.Open of a text) */
    acmd *cmd;                          /* the Command of output parameters (counted), or 0 */
    int *pmap; int npmap;               /* parameter (1-based) of the statement -> index in cmd->params */
    int outs;                           /* output parameters bound */
    vbvar *outv; int outready;          /* their values, once the statement ended */
    int cl, ct, lt;                     /* the cursor of the results to come */
    int changed;                        /* MSDASQL changed the server cursor of a batch (01S02 at each result) */
    int changedc;                       /* ... and its concurrency */
    long lastrows;                      /* the rows of the last rowset (SQLOLEDB: RecordsAffected of a messages-only result) */
    int tail;                           /* MSDASQL with output parameters: the closed result after the last one given */
    oresult nxt;                        /* the result after the one given last (OR_NONE: not looked at yet) */
    oresult *q; int nq, qpos, capq;     /* results taken out before their time */
    ars *cur;                           /* the recordset of the result given last (not counted) */
    ars *orig;                          /* the recordset Execute / Open gave (not counted), 0 when it went away */
} omulti;
static omulti **omultis; static int nomultis, capomultis;
static lbo_stmt *om_stmt(ars *r) { return r->om ? r->om->st : 0; }

static lbo_err *errs_copy(const lbo_err *e, int n)
{
    if (n <= 0) return 0;
    lbo_err *x = malloc(sizeof *x * (size_t)n);
    memcpy(x, e, sizeof *x * (size_t)n);
    return x;
}
static void ores_free(oresult *x)
{
    if (x->rs) vb_orelease(x->rs);
    free(x->msgs); free(x->errs);
    memset(x, 0, sizeof *x);
}
static void om_end_stmt(omulti *m);
static void om_free(omulti *m, int fill);
static void om_fill_params(omulti *m)
{
    if (!m->cmd || !m->outready) return;
    for (int i = 0; i < m->npmap; i++) {
        int k = m->pmap[i];
        if (k < 0 || k >= m->cmd->params->n) continue;
        apar *p = (apar *)vb_oid(m->cmd->params->items[k]);
        if (p->dir == 1) continue;
        vb_vset(&p->value, m->outv[i]);
    }
}
/* the statement ended: the values of the output parameters, the statement let go */
static void om_end_stmt(omulti *m)
{
    if (!m->st) return;
    if (m->outs && !m->outready) {
        m->outv = calloc((size_t)(m->npmap ? m->npmap : 1), sizeof(vbvar));
        for (int i = 0; i < m->npmap; i++) {
            lbo_val v;
            if (lbo_param_get(m->st, i + 1, &v)) { m->outv[i] = vb_v_empty(); continue; }
            vbvar x = val_of(&v);
            apar *p = m->cmd && m->pmap[i] >= 0 && m->pmap[i] < m->cmd->params->n ? (apar *)vb_oid(m->cmd->params->items[m->pmap[i]]) : 0;
            vb_vset(&m->outv[i], p && x.vt != VT_NULL ? par_coerce(p->type, x) : x);
            lbo_val_free(&v);
        }
        m->outready = 1;
    }
    lbo_stmt_free(m->st);
    m->st = 0;
    if (m->c && m->c->sdioff) odbc_sdi_done(m->c, 0);   /* (a debugged call's results read: Phase 64 part 4) */
}
/* the statement is on a result: what it is (msgs: the messages that came with it) */
static void om_classify(omulti *m, const lbo_err *msgs, int nmsgs)
{
    oresult *x = &m->nxt;
    memset(x, 0, sizeof *x);
    int nc = lbo_ncols(m->st);
    if (nc > 0) { x->kind = OR_ROWS; x->first = lbo_rowcount(m->st); }
    else { x->kind = OR_COUNT; x->count = lbo_rowcount(m->st); }
    x->msgs = errs_copy(msgs, nmsgs); x->nmsgs = nmsgs;
}
static int errs_are_info(const lbo_err *e, int n)
{
    for (int i = 0; i < n; i++) if (strncmp(e[i].state, "01", 2)) return 0;
    return 1;
}
/* on from the result given last to the next one (m->nxt) */
static void om_advance(omulti *m)
{
    ores_free(&m->nxt);
    if (!m->st) {
        if (m->outs && !m->ole && !m->tail) { m->tail = 1; m->nxt.kind = OR_COUNT; m->nxt.count = -1; return; }
        m->nxt.kind = OR_END;
        return;
    }
    for (;;) {
        int r = lbo_more(m->st);
        if (r < 0) {
            lbo_err *e = errs_copy(lbo_errs(), lbo_nerr());
            int n = lbo_nerr();
            /* MSDASQL: the error of a statement after a rowset comes at the MoveNext that reaches the end of its rows
               (the ODBC driver of Windows gives it to SQLFetch there: VB6 oracle d_nextrs64 J) */
            if (!m->ole && m->cur && m->cur->odbc && !m->cur->eoferr && n) {
                oeof *f = calloc(1, sizeof *f);
                f->errs = e; f->n = n;
                m->cur->eoferr = f;
                continue;
            }
            m->nxt.kind = OR_ERROR; m->nxt.errs = e; m->nxt.nerrs = n;
            return;
        }
        if (r == 0) { om_end_stmt(m); om_advance(m); return; }
        int ni = lbo_ninfo();
        const lbo_err *in = lbo_infos();
        if (m->ole && ni && !errs_are_info(in, ni)) {      /* ODBC 3 gives an error of SQL Server with the result after it */
            m->nxt.kind = OR_ERROR; m->nxt.errs = errs_copy(in, ni); m->nxt.nerrs = ni; m->nxt.positioned = 1;
            return;
        }
        /* MSDASQL loses the messages that come after the first result (the ODBC 2 driver of Windows does not give them) */
        om_classify(m, in, m->ole ? ni : 0);
        return;
    }
}
static void om_add(omulti *m)
{
    if (nomultis == capomultis) { capomultis = capomultis ? capomultis * 2 : 8; omultis = realloc(omultis, sizeof *omultis * (size_t)capomultis); }
    omultis[nomultis++] = m;
}
/* the rest of the results read out of the statement (fill: then the output parameters into the Command) */
static void om_drain_all(omulti *m)
{
    while (m->st) {
        if (m->cur && m->cur->ost && m->cur->ost->st == m->st) { m->cur->ost->st = 0; odbc_stream_free(m->cur); }
        int r = lbo_more(m->st);
        if (r == 0) { om_end_stmt(m); break; }
    }
}
static void om_free(omulti *m, int fill)
{
    if (!m) return;
    if (fill) { om_drain_all(m); om_fill_params(m); }
    if (m->cur && m->cur->ost && m->st && m->cur->ost->st == m->st) m->cur->ost->st = 0;
    if (m->st) lbo_stmt_free(m->st);
    ores_free(&m->nxt);
    for (int i = m->qpos; i < m->nq; i++) ores_free(&m->q[i]);
    free(m->q);
    if (m->cmd) vb_orelease((vbobj)m->cmd);
    for (int i = 0; m->outv && i < m->npmap; i++) vb_vfree(&m->outv[i]);
    free(m->outv); free(m->pmap);
    if (m->cur && m->cur->om == m) m->cur->om = 0;
    if (m->orig && m->orig->om == m) m->orig->om = 0;
    for (int i = 0; i < nomultis; i++) if (omultis[i] == m) { omultis[i] = omultis[--nomultis]; break; }
    acn *mc = m->c;
    free(m);
    if (mc && mc->sdioff) odbc_sdi_done(mc, 0);
}
static void oeof_free(ars *r)
{
    oeof *f = r->eoferr;
    if (!f) return;
    free(f->errs); free(f);
    r->eoferr = 0;
}
/* a recordset goes (Close, its last reference, its rows dropped): its results to come too; the recordset Execute gave
   brings the output parameters of its Command (ADO closes it) */
static void om_drop(ars *r, int closing)
{
    oeof_free(r);
    omulti *m = r->om;
    if (!m) return;
    r->om = 0;
    if (m->cur == r) m->cur = 0;
    om_free(m, closing && m->orig == r);
}

/* the messages of a result: into Errors, InfoMessage once with the first */
static aerr *msg_err(acn *c, const lbo_err *e, int params)
{
    aerr *x = (aerr *)vb_onew(&vb_cls_ado_error);
    char msg[1100];
    dm_text(e->msg, msg, sizeof msg);
    if (c->sqlsrc) {
        x->number = 0; x->desc = strdup(e->native ? sql_prov_text(msg) : msg); x->src = strdup(c->sqlsrc);
        x->state = strdup(sql_prov_state(e->state));
    } else {
        x->number = params ? 265946 : 0;        /* DB_S_ERRORSOCCURRED (VB6 oracle d_nextrs64 L, L3) */
        x->desc = strdup(msg); x->src = strdup(SRC_ODBC); x->state = strdup(e->state);
    }
    x->native = e->native;
    return x;
}
static void ev_infomessage(acn *c, aerr *e)
{
    if (!c->h.sinks || !e) return;
    vbobj hold = (vbobj)c; vb_oaddref(hold);
    vbvar a[3] = { vb_v_obj((vbobj)e), vb_v_l(adStatusOK), vb_v_obj((vbobj)c) };
    cn_fire(c, "infomessage", 3, a);
    vb_orelease(hold);
}
static void om_tell(omulti *m, const lbo_err *msgs, int n)
{
    acn *c = m->c;
    alist_clear(c->errs);
    lbo_err chg[2]; int nchg = 0;
    if (m->changed) {                           /* MSDASQL: a server cursor over a batch (VB6 oracle d_nextrs64 F) */
        memset(chg, 0, sizeof chg);
        snprintf(chg[0].state, sizeof chg[0].state, "01S02"); snprintf(chg[0].msg, sizeof chg[0].msg, "Cursor type changed");
        nchg = 1;
        if (m->changedc) { chg[1] = chg[0]; snprintf(chg[1].msg, sizeof chg[1].msg, "Cursor concurrency changed"); nchg = 2; }
    }
    for (int i = 0; i < nchg; i++) alist_add(c->errs, (vbobj)msg_err(c, &chg[i], 0));
    for (int i = 0; i < n; i++) alist_add(c->errs, (vbobj)msg_err(c, &msgs[i], m->params));
    if (c->errs->n) ev_infomessage(c, (aerr *)c->errs->items[0]);
}
static void om_tell_end(acn *c)
{
    alist_clear(c->errs);
    aerr *x = (aerr *)vb_onew(&vb_cls_ado_error);
    x->number = 265929; x->native = 265929;     /* DB_S_NORESULT (the Error of the collection has it as NativeError too) */
    x->desc = strdup("No more results."); x->src = strdup("Provider"); x->state = strdup("");
    alist_add(c->errs, (vbobj)x);
    if (c->h.sinks) {                           /* (the event's own Error: NativeError 0) */
        aerr *y = (aerr *)vb_onew(&vb_cls_ado_error);
        vb_oaddref((vbobj)y);
        y->number = 265929; y->native = 0; y->desc = strdup("No more results."); y->src = strdup("Provider"); y->state = strdup("");
        ev_infomessage(c, y);
        vb_orelease((vbobj)y);
    }
}

/* the result after the one given last: from the queue, else from the statement */
static oresult om_take(omulti *m)
{
    oresult x;
    if (m->qpos < m->nq) { x = m->q[m->qpos++]; memset(&m->q[m->qpos - 1], 0, sizeof x); return x; }
    if (m->nxt.kind == OR_NONE) om_advance(m);
    x = m->nxt;
    memset(&m->nxt, 0, sizeof m->nxt);
    return x;
}
/* the rows of the result the statement is on, into r (stream: a forward-only read-only server cursor may keep the
   statement for the rest of them); then on to the next result once they are all read. 0, or -1 with the error raised */
static int om_rows_into(omulti *m, ars *r, int stream, const char *sql)
{
    int kept = 0;
    int nc = lbo_ncols(m->st);
    odbc_stream_req = stream;
    m->cur = r;
    int e = odbc_fill(r, m->c, m->st, nc, sql, &kept);     /* (sql: where its changes go - the first result only) */
    odbc_stream_req = 0;
    if (e) return -1;
    if (!kept) { m->lastrows = r->ocount; om_advance(m); }
    return 0;
}
/* a stream of rows came to its end (odbc_stream_free): the statement stays the multi's, on to the next result */
static void om_stream_done(ars *r)
{
    omulti *m = r->om;
    if (!m || !m->st) return;
    m->lastrows = r->ocount;
    if (m->nxt.kind == OR_NONE) om_advance(m);
}

/* another statement on the connection: the results still pending take their place first */
static void om_queue(omulti *m, oresult *x)
{
    if (m->nq == m->capq) { m->capq = m->capq ? m->capq * 2 : 8; m->q = realloc(m->q, sizeof *m->q * (size_t)m->capq); }
    m->q[m->nq++] = *x;
    memset(x, 0, sizeof *x);
}
static void om_drain(omulti *m)
{
    if (m->cur && m->cur->ost && m->cur->ost->st == m->st) odbc_stream_finish(m->cur);   /* (the rows of a stream first) */
    if (m->nxt.kind == OR_NONE) om_advance(m);
    while (m->st || (m->nxt.kind != OR_END && m->nxt.kind != OR_NONE)) {
        if (m->nxt.kind == OR_END) break;
        if (m->nxt.kind == OR_ROWS && !m->nxt.rs && m->st) {
            ars *t = (ars *)rs_new_for(m->c);
            t->cursorloc = adUseClient;
            int kept = 0;
            odbc_stream_req = 0;
            ars *keepcur = m->cur;
            m->cur = t;
            if (!odbc_fill(t, m->c, m->st, lbo_ncols(m->st), "", &kept)) { t->state = 1; if (VW(t)) go_first(VW(t)); }
            if (vb_errpend) vb_err_clear_pending();
            m->lastrows = t->ocount;
            m->nxt.rs = (vbobj)t;
            oresult x = m->nxt; memset(&m->nxt, 0, sizeof m->nxt);
            om_queue(m, &x);
            om_advance(m);
            if (m->cur == t) m->cur = keepcur;
            continue;
        }
        if (m->nxt.kind == OR_ERROR && m->nxt.positioned) {
            oresult x = m->nxt; memset(&m->nxt, 0, sizeof m->nxt);
            om_queue(m, &x);
            om_classify(m, 0, 0);
            continue;
        }
        oresult x = m->nxt; memset(&m->nxt, 0, sizeof m->nxt);
        om_queue(m, &x);
        om_advance(m);
    }
}
static int om_before_other(acn *c)
{
    /* MSDASQL opens another connection for the statement (as SQLOLEDB does) unless a Command object is bound to the
       connection and the results pending are those of Connection.Execute / Recordset.Open (VB6 oracle VB-TESTS/DEV-64B
       w7/busy: V1-V11) */
    int bycmd = 0;
    for (int i = 0; i < nomultis; i++) if (omultis[i]->c == c && omultis[i]->st && omultis[i]->bycmd) bycmd = 1;
    for (int i = nomultis - 1; i >= 0; i--) {
        if (i >= nomultis) continue;
        omulti *m = omultis[i];
        if (m->c != c || !m->st) continue;
        if (m->ole || m->cl == adUseClient || !c->oneact || bycmd || !c->ncmds) { om_drain(m); continue; }
#ifdef _WIN32
        return 0;                               /* (the ODBC driver of SQL Server says it itself) */
#else
        /* MSDASQL, a server cursor: the driver of SQL Server allows one statement with results pending (VB6 oracle
           d_nextrs64 P, P3) */
        char t[300];
        snprintf(t, sizeof t, "%sConnection is busy with results for another hstmt", c->freetds ? "[FreeTDS][SQL Server]" : "");
        lbo_seterr("S1000", 0, t);
        odbc_raise(c);
        return -1;
#endif
    }
    return 0;
}
/* odbc_close: the statements of the connection go before it */
static void om_close_conn(acn *c)
{
    for (int i = 0; i < nomultis; i++) {
        omulti *m = omultis[i];
        if (m->c != c) continue;
        if (m->cur && m->cur->ost && m->st && m->cur->ost->st == m->st) m->cur->ost->st = 0;
        if (m->st) { lbo_stmt_free(m->st); m->st = 0; }
        ores_free(&m->nxt);
        m->nxt.kind = OR_END;
    }
}

/* the text is one SELECT or one EXEC of a procedure, what SQL Server's sp_cursoropen takes for a server cursor of
   SQLOLEDB (its words outside strings, comments, quoted names and parentheses) */
static int tsql_single(const char *sql)
{
    static const char *const starts[] = { "select", "insert", "update", "delete", "exec", "execute", "set", "declare",
        "print", "raiserror", "create", "drop", "alter", "if", "while", "begin", "return", "waitfor", "use", "truncate",
        "grant", "revoke", "deny", "dbcc", "goto", "commit", "rollback", "save", "open", "fetch", "close", "deallocate",
        "kill", "backup", "restore", "readtext", "writetext", "updatetext", "checkpoint", "break", "continue", "bulk",
        "reconfigure", "shutdown", "setuser", "load", "dump", 0 };
    const char *p = sql;
    int depth = 0, n = 0, after_semi = 0;
    char prev[32] = "", first[32] = "";
    while (*p) {
        unsigned char ch = (unsigned char)*p;
        if (isspace(ch)) { p++; continue; }
        if (ch == '-' && p[1] == '-') { while (*p && *p != '\n') p++; continue; }
        if (ch == '/' && p[1] == '*') {
            int lv = 0;
            while (*p) {
                if (*p == '/' && p[1] == '*') { lv++; p += 2; continue; }
                if (*p == '*' && p[1] == '/') { lv--; p += 2; if (!lv) break; continue; }
                p++;
            }
            continue;
        }
        if (ch == '\'' || ch == '"' || ch == '[') {
            char q = ch == '[' ? ']' : (char)ch;
            p++;
            while (*p) { if (*p == q) { if (p[1] == q) { p += 2; continue; } p++; break; } p++; }
            snprintf(prev, sizeof prev, "'");
            continue;
        }
        if (ch == '(') { depth++; snprintf(prev, sizeof prev, "("); p++; continue; }
        if (ch == ')') { if (depth) depth--; snprintf(prev, sizeof prev, ")"); p++; continue; }
        if (ch == ';' && !depth) { after_semi = 1; prev[0] = 0; p++; continue; }
        if (ch == '{' && !n) { n = 1; snprintf(first, sizeof first, "exec"); p++; continue; }
        if (isalnum(ch) || ch == '_' || ch == '@' || ch == '#' || ch == '$') {
            char w[32]; int k = 0;
            while (*p && (isalnum((unsigned char)*p) || *p == '_' || *p == '@' || *p == '#' || *p == '$')) {
                if (k < 31) w[k++] = (char)tolower((unsigned char)*p);
                p++;
            }
            w[k] = 0;
            if (!depth) {
                int st = 0;
                for (int i = 0; starts[i]; i++) if (!strcmp(w, starts[i])) { st = 1; break; }
                if (st && !after_semi) {
                    if (!strcmp(w, "select") && (!strcmp(prev, "union") || !strcmp(prev, "all") || !strcmp(prev, "except") ||
                                                 !strcmp(prev, "intersect"))) st = 0;
                    if (!strcmp(w, "update") && !strcmp(prev, "for")) st = 0;
                }
                if (st || after_semi) {
                    if (!n) snprintf(first, sizeof first, "%s", w);
                    n++;
                    after_semi = 0;
                }
            }
            snprintf(prev, sizeof prev, "%s", w);
            continue;
        }
        snprintf(prev, sizeof prev, "%c", ch);
        p++;
    }
    return n == 1 && (!strcmp(first, "select") || !strcmp(first, "exec") || !strcmp(first, "execute"));
}

/* ---------------------------------------------------------------- running a statement */
/* run sql (the values of the parameters vals; cmd: the Command, for its output parameters) and give its first result
   into r: rows (*rows 1), or a closed one (*affected: its count). The statement stays with r (r->om) while results may
   follow, when the driver gives several (SQL_MULT_RESULT_SETS). cl/ct/lt: the cursor asked for. 0, or -1 with the
   error raised (r closed) */
static int odbc_dbg_hook(acn *c, const char *sql, vbvar *vals, int nvals);
static int odbc_exec2(acn *c, const char *sql, vbvar *vals, int nvals, acmd *cmd, ars *r, long *affected, int *rows,
                      int cl, int ct, int lt, int stream);
static int odbc_exec(acn *c, const char *sql, vbvar *vals, int nvals, acmd *cmd, ars *r, long *affected, int *rows,
                     int cl, int ct, int lt, int stream)
{
    int sdi = odbc_dbg_hook(c, sql, vals, nvals);   /* (Phase 64 part 4: SQL Server may debug the call itself) */
    int e = odbc_exec2(c, sql, vals, nvals, cmd, r, affected, rows, cl, ct, lt, stream);
    if (sdi) c->sdioff = 1;
    if (c->sdioff) {                            /* sp_sdidebug 'off' now, or once the call's results are all read */
        void *pe = vb_err_stash();
        odbc_sdi_done(c, 0);
        if (pe) { if (vb_errpend) vb_err_clear_pending(); vb_err_unstash(pe); }
    }
    return e;
}
static int odbc_exec2(acn *c, const char *sql, vbvar *vals, int nvals, acmd *cmd, ars *r, long *affected, int *rows,
                      int cl, int ct, int lt, int stream)
{
    if (affected) *affected = -1;
    if (rows) *rows = 0;
    alist_clear(c->errs);
    if (om_before_other(c)) return -1;
    odbc_stream_req = 0;
    odbc_streams_finish(c);
    lbo_stmt *st = lbo_stmt_new(c->odbc);
    if (!st) { odbc_raise(c); return -1; }
    int e, outs = 0;
    int *pmap = 0, np = 0;
    if (nvals > 0) {
        e = lbo_prepare(st, sql);
        pmap = calloc((size_t)nvals, sizeof(int));
        for (int i = 0; !e && i < nvals; i++) {
            apar *p = cmd && i < cmd->params->n ? (apar *)vb_oid(cmd->params->items[i]) : 0;
            pmap[np++] = p ? i : -1;
            if (p && p->dir != 1) {             /* adParamOutput 2, adParamInputOutput 3, adParamReturnValue 4 */
                outs = 1;
                int io = p->dir == 3 ? 2 : 4;
                vbvar v = vb_v_letval(vals[i]);
                int kind; long long iv = 0; double dv = 0; const char *txt = 0; int len = 0, sqlt = 0;
                switch (p->type) {
                case adInteger: case adSmallInt: case adTinyInt: case adUnsignedTinyInt: case adUnsignedSmallInt:
                case adUnsignedInt: case adBigInt: kind = LBO_INT; sqlt = p->type == adSmallInt ? LBS_SMALLINT :
                    p->type == adTinyInt || p->type == adUnsignedTinyInt ? LBS_TINYINT : p->type == adBigInt ? LBS_BIGINT : LBS_INTEGER; break;
                case adBoolean: kind = LBO_BOOL; sqlt = LBS_BIT; break;
                case adSingle: case adDouble: kind = LBO_DBL; sqlt = p->type == adSingle ? LBS_REAL : LBS_DOUBLE; break;
                case adCurrency: case adDecimal: case adNumeric: kind = LBO_DEC; sqlt = LBS_NUMERIC; break;
                case adDate: case adDBDate: case adDBTime: case adDBTimeStamp: kind = LBO_DATE; sqlt = LBS_TIMESTAMP; break;
                case adBinary: case adVarBinary: case adLongVarBinary: kind = LBO_BIN; sqlt = LBS_VARBINARY; break;
                case adWChar: case adVarWChar: case adLongVarWChar: case adBSTR: kind = LBO_TEXT; sqlt = LBS_WVARCHAR; break;
                default: kind = LBO_TEXT; sqlt = LBS_VARCHAR; break;
                }
                vb_i32 mk = vb_mark();
                char b[64];
                if (io == 4 || v.vt == VT_NULL || v.vt == VT_EMPTY) kind = io == 4 ? kind : LBO_NULL;
                else if (kind == LBO_INT || kind == LBO_BOOL) iv = kind == LBO_BOOL ? (vb_v2bool(v) ? 1 : 0) : (long long)vb_v2d(v);
                else if (kind == LBO_DBL) dv = vb_v2d(v);
                else if (kind == LBO_DATE) {
                    vb_date d = vb_v2date(v);
                    snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02d", vb_year(d), vb_month(d), vb_day(d), vb_hour(d), vb_minute(d), vb_second(d));
                    txt = b;
                } else if (kind == LBO_DEC) { snprintf(b, sizeof b, "%.4f", vb_v2d(v)); txt = b; }
                else if (kind == LBO_BIN && v.vt == (VT_ARRAY | VT_UI1)) { vbarr *a = vb_v_arrptr(v); txt = a && a->nd ? a->data : ""; len = a && a->nd ? a->n : 0; }
                else txt = vb_stoutf8(vb_v2s(v));
                e = lbo_bind_out(st, i + 1, io, kind, iv, dv, txt, txt && kind != LBO_BIN ? (int)strlen(txt) : len, sqlt, p->size);
                vb_release(mk);
            } else e = bind_val(st, i + 1, vals[i], 0);
        }
        if (!e) e = lbo_execute(st);
    } else e = lbo_exec_direct(st, sql);
    if (e) { free(pmap); odbc_raise(c); lbo_stmt_free(st); return -1; }
    int ni = lbo_ninfo();
    lbo_err *msgs = errs_copy(lbo_infos(), ni);
    if (c->sqlsrc && ni && !errs_are_info(msgs, ni)) {   /* ODBC 3: an error of SQL Server with the result after it - SQLOLEDB
                                                            fails the Execute (VB6 oracle d_nextrs64 K) */
        int k = 0;
        for (int i = 0; i < ni; i++) if (strncmp(msgs[i].state, "01", 2)) msgs[k++] = msgs[i];
        lbo_seterr(msgs[0].state, msgs[0].native, msgs[0].msg);
        free(msgs); free(pmap);
        odbc_raise(c);
        lbo_stmt_free(st);
        return -1;
    }
    omulti *m = calloc(1, sizeof *m);
    m->st = st; m->c = c; m->ole = c->sqlsrc != 0; m->params = nvals > 0; m->outs = outs; m->bycmd = cmd != 0;
    m->pmap = pmap; m->npmap = np;
    if (outs && cmd) { m->cmd = cmd; vb_oaddref((vbobj)cmd); }
    {
        const char *q = sql; while (isspace((unsigned char)*q)) q++;
        m->proc = *q == '{' || starts_word(q, "exec") || starts_word(q, "execute");
    }
    m->cl = cl; m->ct = ct; m->lt = lt;
    m->lastrows = -1;
    om_add(m);
    if (lbo_nodata(st)) {                       /* nothing at all (ODBC 3, a procedure without results): a closed result */
        om_end_stmt(m);
        m->nxt.kind = OR_COUNT; m->nxt.count = -1;
        m->nxt.msgs = msgs; m->nxt.nmsgs = ni; msgs = 0;
    } else {
        om_classify(m, msgs, ni);
    }
    free(msgs);
    /* MSDASQL, a server cursor that is not forward-only read-only over a batch: the driver changes it (its first look
       at the next result tells) */
    oresult x = om_take(m);
    int res = 0;
    if (x.kind == OR_ROWS) {
        if (rows) *rows = 1;
        /* RecordsAffected of a SELECT: 0 when the driver already knows it has no rows (VB6 oracle d_nextrs64 T) */
        if (affected) *affected = c->multres && x.first == 0 ? 0 : -1;
        if (om_rows_into(m, r, stream, sql)) res = -1;
    } else if (x.kind == OR_COUNT) {
        long n = x.count;
        if (m->ole && n < 0 && x.nmsgs && m->lastrows >= 0) n = m->lastrows;
        if (m->proc && m->outs && n == 0) n = -1;
        if (affected) *affected = n;
        m->cur = 0;
        om_advance(m);
    }
    if (!res && !c->sqlsrc && cl != adUseClient && !(ct == adOpenForwardOnly && lt == adLockReadOnly) &&
        (m->qpos < m->nq || (m->nxt.kind != OR_END && m->nxt.kind != OR_NONE))) {
        m->changed = ct != adOpenForwardOnly;
        m->changedc = lt != adLockReadOnly;
        if (!m->changed) m->changed = m->changedc;
    }
    if (!res && m->changed && rows && *rows) r->ocount = -1;    /* (RecordCount -1: VB6 oracle d_nextrs64 F) */
    if (!res) om_tell(m, x.msgs, x.nmsgs);
    ores_free(&x);
    if (res) { om_free(m, 0); return -1; }
    if (!c->multres) { om_free(m, 0); return 0; }  /* (a driver of one result per statement: nothing to come) */
    r->om = m;
    m->orig = r;
    if (m->cur != r) m->cur = r->state == 1 ? r : 0;
    /* SQLOLEDB: a procedure that gave only a closed result has its output parameters at once (VB6 oracle d_nextrs64 L4) */
    if (m->ole && m->outs && !(rows && *rows) && m->nxt.kind == OR_END && m->qpos >= m->nq) om_fill_params(m);
    return 0;
}

/* Recordset.NextRecordset */
static vbvar rs_nextrecordset(ars *r, vb_i32 argc, vbvar *argv)
{
    omulti *m = r->om;
    if (!m) {
        if (cn_of(r)) alist_clear(cn_of(r)->errs);      /* (VB6 oracle d_nextrs64 F: Errors empty after it) */
        raise(3251, SRC_RS, "Current provider does not support returning multiple recordsets from a single execution.");
        return vb_v_empty();
    }
    if (r->state == 1 && is_open(r)) {
        drs *v = VW(r);
        if (v && v->editmode) { raise(3219, SRC_RS, MSG_CONTEXT); return vb_v_empty(); }
    }
    acn *c = m->c;
    if (r->ost && m->st && r->ost->st == m->st) {   /* rows of a stream not read: the statement goes on without them */
        r->ost->st = 0;
        odbc_stream_free(r);
        m->lastrows = r->ocount;
    }
    if (m->nxt.kind == OR_NONE && m->qpos >= m->nq) om_advance(m);
    oeof_free(r);
    /* the old recordset: a server cursor closes, a client cursor's rows stay */
    r->om = 0;
    if (m->cur == r) m->cur = 0;
    if (r->cursorloc != adUseClient && r->state == 1) {
        rs_drop_rows(r);
        r->state = 0;
        note_fill(r);
    }
    oresult x = om_take(m);
    vbvar ret = vb_v_empty();
    long ra = -1;
    if (x.kind == OR_END) {
        om_tell_end(c);
        if (m->orig == r) m->orig = 0;
        om_free(m, 0);
        if (argc > 0 && !vb_ismissing(argv[0])) vb_vset(&argv[0], vb_v_l(-1));
        ores_free(&x);
        return retobj(0);
    }
    if (x.kind == OR_ERROR) {                   /* (no results after it: NextRecordset again gives 3251, VB6 oracle
                                                   d_nextrs64 T) */
        lbo_seterr(x.errs[0].state, x.errs[0].native, x.errs[0].msg);
        ores_free(&x);
        if (m->orig == r) m->orig = 0;
        om_free(m, 0);
        odbc_raise(c);
        return vb_v_empty();
    }
    ars *nr;
    if (x.kind == OR_ROWS && x.rs) { nr = (ars *)vb_oid(x.rs); x.rs = 0; }   /* rows taken out before (its reference) */
    else nr = (ars *)rs_new_for(c);
    nr->om = m;
    if (m->orig == r) m->orig = 0;
    int client = m->cl == adUseClient;
    nr->cursorloc = client ? adUseClient : adUseServer;
    nr->cursortype = client ? adOpenStatic : m->changed ? adOpenStatic : adOpenForwardOnly;
    nr->locktype = client ? m->lt : m->changed ? adLockBatchOptimistic : adLockReadOnly;
    int res = 0;
    if (x.kind == OR_ROWS) {
        ra = x.first >= 0 ? x.first : -1;
        if (nr->state == 1 && nr->db) {         /* taken out before: that recordset, with the cursor of the results */
            if (!client) oserver_add(nr);
            if (VW(nr)) go_first(VW(nr));
            m->lastrows = nr->ocount;
        } else if (m->st) {
            m->cur = nr;
            res = om_rows_into(m, nr, !client && nr->cursortype == adOpenForwardOnly && nr->locktype == adLockReadOnly, "");
            nr->cursortype = client ? adOpenStatic : m->changed ? adOpenStatic : adOpenForwardOnly;
            nr->locktype = client ? m->lt : m->changed ? adLockBatchOptimistic : adLockReadOnly;
            nr->cursorloc = client ? adUseClient : adUseServer;
            if (m->changed) nr->ocount = -1;
        }
        if (!res) {
            nr->state = 1;
            free(nr->source); nr->source = strdup(r->source ? r->source : "");
            vb_vset(&nr->filter, vb_v_l(0));
        }
        if (m->cur != nr && !nr->ost) m->cur = nr;
    } else {                                    /* a closed result */
        ra = x.count;
        if (m->ole && ra < 0 && x.nmsgs && m->lastrows >= 0) ra = m->lastrows;   /* (SQLOLEDB: a PRINT after a rowset, VB6
                                                                                     oracle d_nextrs64 I, L) */
        if (m->proc && m->outs && ra == 0) ra = -1;
        nr->cursortype = adOpenForwardOnly; nr->locktype = adLockReadOnly;
        if (client) { nr->cursortype = adOpenStatic; nr->locktype = m->lt; }
        m->cur = 0;
        om_advance(m);
    }
    if (res) { ores_free(&x); vb_orelease((vbobj)nr); return vb_v_empty(); }
    om_tell(m, x.msgs, x.nmsgs);
    ores_free(&x);
    if (argc > 0 && !vb_ismissing(argv[0])) vb_vset(&argv[0], vb_v_l((vb_i32)ra));
    ret = retobj((vbobj)nr);
    vb_orelease((vbobj)nr);
    return ret;
}

/* MoveNext reached the end of the rows: the error that came after them (MSDASQL) */
static void om_eof_check(ars *r)
{
    oeof *f = r->eoferr;
    if (!f) return;
    r->eoferr = 0;
    acn *c = cn_of(r);
    if (c) alist_clear(c->errs);
    char first[1100] = "Unspecified error";
    for (int i = 0; i < f->n; i++) {
        char msg[1100];
        dm_text(f->errs[i].msg, msg, sizeof msg);
        if (!i) snprintf(first, sizeof first, "%s", msg);
        if (c) {
            aerr *x = (aerr *)vb_onew(&vb_cls_ado_error);
            x->number = -2147467259; x->native = f->errs[i].native;
            x->desc = strdup(msg); x->src = strdup(SRC_ODBC); x->state = strdup(f->errs[i].state);
            alist_add(c->errs, (vbobj)x);
        }
    }
    free(f->errs); free(f);
    raise(-2147467259, SRC_ODBC, first);        /* E_FAIL (VB6 oracle d_nextrs64 J of MSDASQL) */
}
