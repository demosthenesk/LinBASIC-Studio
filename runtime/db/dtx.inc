/* dtx.inc - Phase 54: a database of the runtime in a transaction of COM+ (included by dao.c; the coordinator is
 * runtime/mts.c). A Connection of ADO or a Database of DAO that an object opens inside a transaction (an object of a
 * component with MTSTransactionMode 2 / 3 / 4, an object TransactionContext made) is enlisted in it at once, as
 * OLE DB's service components enlist a connection of SQL Server under MSDTC:
 *   - its changes from then on are one transaction of the database (the undo log of a Jet file other programs may
 *     share, or a SAVEPOINT): BeginTrans of the connection is refused (XACT_E_XTIONEXISTS), Close keeps the database
 *     open for the transaction until it ends;
 *   - phase 1 (prepare): a Jet file writes what it will be into <file>.lbtx (a copy of the file, then the export of
 *     the changes); the coordinator's log then names that file;
 *   - phase 2 (commit): the changes are committed and the Jet file written (or the ISAM's files); <file>.lbtx goes;
 *     an abort rolls the changes back and throws <file>.lbtx away;
 *   - recovery: a Jet file that has <file>.lbtx when it is opened (a program that ended between the phases) takes
 *     it when the coordinator's log commits it, else <file>.lbtx goes (presumed abort).
 * Microsoft's Jet provider takes no part in COM+ transactions (VB6 oracle DEV-54: its Open fails there with
 * E_NOINTERFACE); "OLE DB Services" without DBPROPVAL_OS_TXNENLISTMENT (-4, -6, 0 ...) opens a Connection of ADO that
 * is not enlisted.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

typedef struct dtxrm {
    vbobj db;                                   /* the database (counted while the transaction lasts) */
    int closed;                                 /* the program closed it: closed for good at the end */
    char *stage;                                /* phase 1: <file>.lbtx */
    void *tx; char *key;                        /* its transaction; the file (full path) and the Connect */
    int opens;                                  /* the connections of the program that have it (one database for all
                                                 * the connections of a transaction to a file, as SQL Server keeps one
                                                 * transaction for the sessions enlisted in it: they do not lock out
                                                 * each other) */
} dtxrm;
static dtxrm **dtxs; static int ndtxs;
static char *dtx_key(const char *path, const char *connect)
{
    char *np = native_path(path), full[4096];
    if (!full_path(np, full)) snprintf(full, sizeof full, "%s", np);
    free(np);
    size_t n = strlen(full) + strlen(connect ? connect : "") + 4;
    char *k = malloc(n);
    snprintf(k, n, "%s|%s", full, connect ? connect : "");
    return k;
}
/* the database a connection of the transaction of the code already has open for this file (no reference), or 0 */
vbobj dao_dtx_shared(const char *path, const char *connect)
{
    void *tx = vb_mts_tx_current();
    if (!tx || !ndtxs) return 0;
    char *k = dtx_key(path, connect);
    vbobj o = 0;
    for (int i = 0; i < ndtxs && !o; i++)
        if (dtxs[i]->tx == tx && !strcmp(dtxs[i]->key, k) && ((ddb *)vb_oid(dtxs[i]->db))->db) o = dtxs[i]->db;
    free(k);
    if (o) {
        dtxrm *r = ((ddb *)vb_oid(o))->dtx;
        r->opens++; r->closed = 0;
        ((ddb *)vb_oid(o))->closed = 0;
    }
    return o;
}

static int dtx_prepare(void *p, char *err, int cap)
{
    dtxrm *r = p;
    ddb *d = (ddb *)vb_oid(r->db);
    if (!d->db) { snprintf(err, (size_t)cap, "%s: the database is closed", d->name ? d->name : ""); return -1; }
    /* a SQLite file, an ISAM, a Jet file another program has open (its undo log is the transaction): nothing apart */
    if (!d->jetfile || d->ro || dao_jl_others(d->jl)) return 0;
    size_t n = strlen(d->jetfile);
    char *stage = malloc(n + 8);
    snprintf(stage, n + 8, "%s.lbtx", d->jetfile);
    vbos_remove(stage);
    if (vbos_copyfile(d->jetfile, stage)) {
        snprintf(err, (size_t)cap, "%s cannot be written", stage);
        free(stage);
        return -1;
    }
    jl_lock_other(JS(d), 0, 1);
    int rc = mdb_export(d->db, stage, err, cap);
    jl_lock_other(JS(d), 0, 0);
    if (rc) { vbos_remove(stage); free(stage); return -1; }
    r->stage = stage;
    return 0;
}
static const char *dtx_stage(void *p) { return ((dtxrm *)p)->stage; }
static void dtx_end(dtxrm *r, int commit)
{
    ddb *d = (ddb *)vb_oid(r->db);
    if (d->db) {
        if (!dao_undo_trans(d, commit ? 1 : 2, 1))
            sqlite3_exec(d->db, commit ? "RELEASE lbdtc" : "ROLLBACK TO lbdtc; RELEASE lbdtc", 0, 0, 0);
    }
    d->dtx = 0;
    if (commit && d->db) {
        dao_isam_flush(d);                      /* (an ISAM: its files) */
        int failed = 0;
        if (!dao_jl_others(d->jl)) failed = db_export(d);
        if (r->stage && !failed) { vbos_remove(r->stage); vb_mts_tx_stage_done(r->stage); }
    } else if (r->stage) vbos_remove(r->stage);
    for (int i = 0; i < ndtxs; i++) if (dtxs[i] == r) { dtxs[i] = dtxs[--ndtxs]; break; }
    if (r->closed) { d->closed = 0; db_close(d); }
    vb_orelease(r->db);
    free(r->stage); free(r->key);
    free(r);
}
static void dtx_commit(void *p) { dtx_end(p, 1); }
static void dtx_abort(void *p) { dtx_end(p, 0); }
static const vb_rm_ops dtx_ops = { dtx_prepare, dtx_commit, dtx_abort, dtx_stage, 0 };

/* a database the code of a transaction opened (path, connect: as it was opened): enlisted in it (1) */
int dao_dtx_enlist(vbobj o, const char *path, const char *connect)
{
    void *tx = vb_mts_tx_current();
    if (!tx || !o) return 0;
    ddb *d = (ddb *)vb_oid(o);
    if (!d->db || d->ro || d->dtx || (d->odbc && !dao_isam_db(d))) return 0;
    if (!dao_undo_trans(d, 0, 1)) sqlite3_exec(d->db, "SAVEPOINT lbdtc", 0, 0, 0);
    dtxrm *r = calloc(1, sizeof *r);
    r->db = o;
    vb_oaddref(o);
    r->tx = tx; r->key = dtx_key(path, connect); r->opens = 1;
    dtxs = realloc(dtxs, sizeof *dtxs * (size_t)(ndtxs + 1));
    dtxs[ndtxs++] = r;
    d->dtx = r;
    if (vb_mts_tx_enlist(tx, &dtx_ops, r)) { dtx_end(r, 0); return 0; }
    return 1;
}
int dao_dtx_enlisted(vbobj o) { return o && ((ddb *)vb_oid(o))->dtx != 0; }

/* Close of an enlisted database: it stays open for its transaction (1) */
static int dtx_close_later(ddb *d)
{
    dtxrm *r = d->dtx;
    if (!r || r->closed) return 0;
    if (--r->opens > 0) return 1;               /* (another connection of the transaction has it) */
    r->closed = 1;
    d->closed = 1;
    dws *w = (dws *)d->ws;
    if (w) for (int i = 0; i < w->dbs->n; i++) if (vb_oid(w->dbs->items[i]) == (vbobj)d) { vb_oaddref((vbobj)d); coll_remove(w->dbs, i); vb_orelease((vbobj)d); break; }
    return 1;
}

/* recovery: <file>.lbtx of a Jet file that is opened */
static void dtx_recover(const char *file)
{
    size_t n = strlen(file);
    char *stage = malloc(n + 8);
    snprintf(stage, n + 8, "%s.lbtx", file);
    long long sz, mt; int a;
    if (!vbos_stat(stage, &sz, &mt, &a)) {
        if (vb_mts_tx_committed_stage(stage)) {
            if (!vbos_copyfile(stage, file)) { vbos_remove(stage); vb_mts_tx_stage_done(stage); }
            else fprintf(stderr, "LinBASIC: %s: the committed changes of %s could not be written\n", file, stage);
        } else vbos_remove(stage);
    }
    free(stage);
}
