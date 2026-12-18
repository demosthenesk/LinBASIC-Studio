/* daorepnet.inc - Internet synchronization of a replica set (Phase 53 part 3), included by daorep.inc after
 * daorepmsg.inc: Synchronize "http://server/dropbox/replica.mdb", dbRepSyncInternet (JRO jrSyncModeInternet) with the
 * replica an Internet Synchronizer manages - Replication Manager 4.0's (MSTRAI40 as a CGI of IIS) or LinBASIC's
 * (lbrdsd -Y -w): the messages of daorepmsg.inc (their header from 0x274, the database compressed: repzip.inc) put in
 * the server's dropbox by HTTP PUT or FTP, then GET http://server/<scripts>/mstrai40.exe?ERRORCODE=1001&MESSAGEFILE=
 * repXXXXXX.msg&MESSAGEDBFILE=JetXXXXXX.tmp& - the answer "ERRORCODE=0&MESSAGEFILE=...&MESSAGEDBFILE=...&" names the
 * server's message in its dropbox, an empty one ends the exchange (VB6 oracle DEV-53 n1, n2: IIS 7.5 + Replication
 * Manager 4.0 on Windows 7).
 * The server is found by the host of the address: the row of MSysTranspAddress whose InternetAddress it is (its
 * InternetDropbox and HttpScriptsFolder: the aliases); the replica by the name of the file among the replicas its
 * Synchronizer manages. Jet's errors: not http:// or no such server 3685 "Invalid HTTP address.", no such replica 3686
 * "Invalid replica path or name."; a replica of Jet 3.5: 3703 with DAO 3.6 / JRO, 3685 with DAO 3.51 (p13).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#include "repzip.inc"
#include "repinet.inc"

static void rn_tmpfile(char *out, int cap, const char *name)
{
    const char *td = vbos_getenv("TMPDIR");
#ifdef _WIN32
    if (!td) td = vbos_getenv("TEMP");
    if (!td) td = ".";
#else
    if (!td) td = "/tmp";
#endif
    snprintf(out, (size_t)cap, "%s/lbinet-%d-%s", td, (int)getpid(), name);
}
static int rn_query(const char *q, const char *key, char *out, int cap)    /* KEY=value of "A=1&B=2&" */
{
    size_t k = strlen(key);
    out[0] = 0;
    for (const char *p = q; p && *p; ) {
        if (!strncasecmp(p, key, k) && p[k] == '=') {
            const char *v = p + k + 1, *e = strchr(v, '&');
            int n = e ? (int)(e - v) : (int)strlen(v);
            if (n >= cap) n = cap - 1;
            memcpy(out, v, (size_t)n);
            out[n] = 0;
            while (n > 0 && (out[n - 1] == '\r' || out[n - 1] == '\n')) out[--n] = 0;
            return 0;
        }
        p = strchr(p, '&');
        if (p) p++;
    }
    return -1;
}

/* ---------------------------------------------------------------- the client */
static void inet_done(rmtr *t) { (void)t; }
static int inet_send(rmtr *t, rmx *x, repmsg *m, const char *db, int first, int wait, repmsg *reply, char *rdb)
{
    (void)x; (void)wait;
    rinet *n = (rinet *)t->net;
    m->inet = 1;
    snprintf(m->srcsync, 40, "%s", t->them.id); snprintf(m->dstsync, 40, "%s", t->them.id);
    char mname[64], dname[64] = "", mfile[4300], dfile[4300] = "";
    ri_tmpname(mname, sizeof mname, "rep", "msg");
    rn_tmpfile(mfile, sizeof mfile, mname);
    if (rm_write(mfile, m, first)) return -1;
    int r = 0;
    if (db && *db) {
        snprintf(dname, sizeof dname, "Jet%s", mname + 3);
        char *dot = strrchr(dname, '.');
        if (dot) strcpy(dot, ".tmp");
        rn_tmpfile(dfile, sizeof dfile, dname);
        r = rz_pack(db, dfile);
    }
    if (!r && !n->mode) r = ri_open(n);
    if (!r) r = ri_put(n, mname, mfile);
    if (!r && dname[0]) r = ri_put(n, dname, dfile);
    remove(mfile);
    if (dfile[0]) remove(dfile);
    if (r) return -1;
    char path[1200];
    snprintf(path, sizeof path, "/%s/mstrai40.exe?ERRORCODE=1001&MESSAGEFILE=%s&MESSAGEDBFILE=%s&", n->scripts, mname, dname);
    hresp h;
    if (hc_req(n->host, n->port, "GET", path, 0, 0, &h)) return -1;
    if (h.status != 200) { hr_free(&h); return -1; }
    char ec[32], rm[128], rd[128];
    int empty = !h.n || rn_query((const char *)h.body, "ERRORCODE", ec, sizeof ec);
    if (!empty) { rn_query((const char *)h.body, "MESSAGEFILE", rm, sizeof rm); rn_query((const char *)h.body, "MESSAGEDBFILE", rd, sizeof rd); }
    hr_free(&h);
    if (empty) return 1;
    if (atoi(ec) != 0) return -1;
    if (!rm[0]) return 1;
    char lm[4300];
    rn_tmpfile(lm, sizeof lm, rm);
    if (ri_take(n, rm, lm)) return -1;
    r = rm_read(lm, reply);
    remove(lm);
    if (r) return -1;
    rdb[0] = 0;
    if (rd[0]) {
        char lp[4300];
        rn_tmpfile(lp, sizeof lp, rd);
        if (ri_take(n, rd, lp)) return -1;
        snprintf(rdb, 4200, "%s.mdb", lp);
        r = rz_unpack(lp, rdb);
        remove(lp);
        if (r) { remove(rdb); rdb[0] = 0; return -1; }
    }
    return 0;
}

/* Synchronize "http://server/dropbox/replica.mdb", dbRepSyncInternet */
static int rep_sync_internet(ddb *d, const char *addr, int type)
{
    sqlite3 *s = d->db;
    if (s && rep_is_v3(s)) {                   /* (a replica of Jet 3.5: VB6 oracle DEV-53 p13) */
        if (dao_is_jet35(d)) dao_raise(3685, "DAO.Database", "Invalid HTTP address.");
        else dao_raise(3703, "DAO.Database", "Operation not supported on replicable databases that have not been converted to the current version.");
        return -1;
    }
    if (!addr || strncasecmp(addr, "http://", 7) || !s || !rhas_table(s, "MSysTranspAddress")) {
        dao_raise(3685, "DAO.Database", "Invalid HTTP address.");
        return -1;
    }
    char host[300] = "", file[300] = "";
    const char *h = addr + 7, *sl = strchr(h, '/');
    snprintf(host, sizeof host, "%.*s", sl ? (int)(sl - h) : (int)strlen(h), h);
    if (sl && strchr(sl + 1, '/')) {            /* (the file: after the last /; "http://host/x" has none) */
        const char *f = strrchr(sl, '/') + 1;
        snprintf(file, sizeof file, "%s", f);
        char *q = strpbrk(file, "?#");
        if (q) *q = 0;
    }
    char *tid = rep_text(s, "SELECT TransporterId FROM main.MSysTranspAddress WHERE InternetAddress = %Q COLLATE NOCASE", host);
    if (!tid) { dao_raise(3685, "DAO.Database", "Invalid HTTP address."); return -1; }
    repinfo ri;
    rep_info(s, &ri);
    char *prep = 0;
    if (file[0]) {
        sqlite3_stmt *st = rep_q(s, "SELECT ReplicaId, Pathname, UNCPathname FROM main.MSysReplicas WHERE TransporterId = %Q AND ReplicaId <> %Q", tid, ri.id);
        while (st && !prep && sqlite3_step(st) == SQLITE_ROW) {
            const char *p = (const char *)sqlite3_column_text(st, 1);
            if (!p || !*p) p = (const char *)sqlite3_column_text(st, 2);
            if (p && !strcasecmp(rep_base(p), file)) prep = strdup((const char *)sqlite3_column_text(st, 0));
        }
        sqlite3_finalize(st);
    }
    if (!prep) { free(tid); dao_raise(3686, "DAO.Database", "Invalid replica path or name."); return -1; }
    rinet net;
    memset(&net, 0, sizeof net);
    char *colon = strrchr(host, ':');
    if (colon && !strchr(host, ']')) { snprintf(net.port, sizeof net.port, "%s", colon + 1); *colon = 0; }
    else snprintf(net.port, sizeof net.port, "80");
    snprintf(net.host, sizeof net.host, "%s", host);
    char *dr = rep_text(s, "SELECT InternetDropbox FROM main.MSysTranspAddress WHERE TransporterId = %Q", tid);
    char *sc = rep_text(s, "SELECT HttpScriptsFolder FROM main.MSysTranspAddress WHERE TransporterId = %Q", tid);
    snprintf(net.drop, sizeof net.drop, "%s", dr && *dr ? dr : "repdrop");
    snprintf(net.scripts, sizeof net.scripts, "%s", sc && *sc ? sc : "msrepl");
    free(dr); free(sc);
    rmtr t;
    memset(&t, 0, sizeof t);
    t.inet = 1; t.send = inet_send; t.done = inet_done; t.net = &net;
    rep_guid_norm(tid, t.them.id);
    free(tid);
    char xid[40];
    rep_guid_new(xid);
    srand((unsigned)time(0) ^ (unsigned)getpid() << 8);
    rmx x;
    rmx_init(&x, d, prep, xid, type ? type : 4, 1, "INET", "INET");
    free(prep);
    int r = rmx_begin(&x, &t);
    ri_close(&net);
    if (r) {
        dao_raise(3685, "DAO.Database", "Invalid HTTP address.");
        return -1;
    }
    return 0;
}

/* ---------------------------------------------------------------- the server (lbrdsd -Y -w) */
intptr_t rdsnet_listen(const char *addr, int port);
int rdsnet_wait(intptr_t *lh, int n, int *ready, int timeout_ms);
intptr_t rdsnet_accept(intptr_t lh, int timeout_ms);
void rdsnet_unlisten(intptr_t lh);
void rdsnet_signals(volatile int *stop);

static void hs_send(intptr_t c, int status, const char *ctype, const void *body, int n)
{
    const char *txt = status == 200 ? "OK" : status == 201 ? "Created" : status == 204 ? "No Content" : status == 404 ? "Not Found" :
                      status == 400 ? "Bad Request" : "Error";
    char hd[512];
    int k = snprintf(hd, sizeof hd, "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nServer: LinBASIC lbrdsd\r\nConnection: close\r\nContent-Length: %d\r\n\r\n",
                     status, txt, ctype, n);
    rn_sendall(c, hd, k);
    if (n > 0) rn_sendall(c, body, n);
}
static int hs_name_ok(const char *n)            /* (a file of the dropbox: no folders) */
{
    return *n && !strchr(n, '/') && !strchr(n, '\\') && strcmp(n, ".") && strcmp(n, "..");
}
/* the first contact of a replica the server does not know: 5 with its MSysGenHistory and MSysOthersHistory */
static int inet_contact_db(ddb *d, const char *out)
{
    char tmp[4200];
    snprintf(tmp, sizeof tmp, "%s.lbdb.part", out);
    remove(tmp);
    if (rep_x(d->db, "VACUUM main INTO %Q", tmp) != SQLITE_OK) return -1;
    sqlite3 *s = 0;
    if (sqlite3_open_v2(tmp, &s, SQLITE_OPEN_READWRITE, 0) != SQLITE_OK) { sqlite3_close(s); remove(tmp); return -1; }
    jet_register(s);
    sqlite3_stmt *st = rep_q(s, "SELECT name FROM main.sqlite_master WHERE type = 'table' AND name NOT LIKE 'MSysLB\\_%%' ESCAPE '\\' "
                                "AND name NOT IN ('MSysGenHistory', 'MSysOthersHistory') AND name NOT LIKE 'sqlite\\_%%' ESCAPE '\\'");
    char **tn = 0; int k = 0;
    while (st && sqlite3_step(st) == SQLITE_ROW) { tn = realloc(tn, sizeof(char *) * (size_t)(k + 1)); tn[k++] = strdup((const char *)sqlite3_column_text(st, 0)); }
    sqlite3_finalize(st);
    for (int i = 0; i < k; i++) { rm_drop_table(s, tn[i]); free(tn[i]); }
    free(tn);
    rep_x(s, "DELETE FROM main.MSysLB_RawProps WHERE kind = 'D'");
    rep_x(s, "DELETE FROM main.MSysLB_Properties WHERE kind = 'D'");
    char err[512];
    int r = mdb_export(s, out, err, sizeof err);
    sqlite3_close(s);
    remove(tmp);
    return r ? -1 : 0;
}
/* a message of a client (in the dropbox box): the answer (the server's message there), its text in *resp (malloc) */
static void inet_cgi(const char *box, const char **paths, int npaths, const char *query, char **resp)
{
    *resp = strdup("");
    char mf[256], df[256];
    if (rn_query(query, "MESSAGEFILE", mf, sizeof mf) || !hs_name_ok(mf)) return;
    rn_query(query, "MESSAGEDBFILE", df, sizeof df);
    char mp[4300], dp[4300] = "", mdb[4300] = "";
    snprintf(mp, sizeof mp, "%s/%s", box, mf);
    repmsg m;
    if (rm_read(mp, &m)) return;
    rm_trace(box, mp, &m);
    remove(mp);
    if (df[0] && hs_name_ok(df)) {
        snprintf(dp, sizeof dp, "%s/%s", box, df);
        rn_tmpfile(mdb, sizeof mdb, df);
        strcat(mdb, ".mdb");
        if (rz_unpack(dp, mdb)) { remove(mdb); mdb[0] = 0; }
        remove(dp);
    }
    for (int i = 0; i < npaths; i++) {
        vbobj o = db_open((dws *)vb_oid(dao_workspace0()), paths[i], 0, 0, "");
        if (!o) { if (vb_errpend) vb_err_clear_pending(); continue; }
        ddb *d = (ddb *)vb_oid(o);
        vb_oaddref(o);
        repinfo ri;
        rep_info(d->db, &ri);
        if (ri.on && !rep_is_v3(d->db) && !strcasecmp(ri.id, m.dstrep)) {
            rep_register(d->db);
            rmx x;
            rmx_init(&x, d, m.srcrep, m.xid, m.xtype, 0, "INET", "INET");
            repmsg out;
            memset(&out, 0, sizeof out);
            char odb[4300];
            rn_tmpfile(odb, sizeof odb, "answer.mdb");
            int known = rep_int(d->db, 0, "SELECT 1 FROM main.MSysReplicas WHERE ReplicaId = %Q", x.prep) == 1;
            if (!known && m.kind == 8) {        /* a replica it does not know: 5 (and the replicas the client knows) */
                if (mdb[0]) {
                    char tmp[4200];
                    vbobj po = rm_db_open(d, &m, mdb, tmp, sizeof tmp);
                    if (po) { rep_merge_replicas(((ddb *)vb_oid(po))->db, d->db); rm_db_close(po, tmp); }
                }
                x.pnick = (int32_t)rep_int(d->db, 0, "SELECT Nickname FROM main.MSysReplicas WHERE ReplicaId = %Q", x.prep);
                rmx_hdr(&x, &out, 5, 0, 0, 0);
                out.na = out.nb = 0; out.ga[0] = out.gb[0] = 0;
                if (inet_contact_db(d, odb)) odb[0] = 0;
                rmx_log(&x, 1);
            } else if (m.kind == 6) {           /* what each has: the server's rows after them */
                rep_x(d->db, "UPDATE main.MSysReplicas SET ISentGen = %u, ISentGuid = %Q, IRecGen = %u, IRecGuid = %Q WHERE ReplicaId = %Q",
                      m.na, m.ga, m.nb, m.gb, x.prep);
                rep_close_gen(d->db, &x.ri);
                int r = rm_build(&x, (int)m.na, 0, odb);
                rmx_hdr(&x, &out, 8, 6, 0, r ? 0 : 2);
                if (r) odb[0] = 0; else out.nc = out.nd;
                rmx_log(&x, 1);
                d->jetbase = -1;
                db_export(d);
            } else rmx_answer(&x, &m, mdb[0] ? mdb : 0, &out, odb);
            if (out.kind) {
                out.inet = 1;
                snprintf(out.srcsync, 40, "%s", m.dstsync); snprintf(out.dstsync, 40, "%s", m.srcsync);
                char on[64], dn[64] = "", op[4300], dpth[4300];
                ri_tmpname(on, sizeof on, "rep", "msg");
                snprintf(op, sizeof op, "%s/%s", box, on);
                if (odb[0]) {
                    snprintf(dn, sizeof dn, "Jet%s", on + 3);
                    char *dot = strrchr(dn, '.');
                    if (dot) strcpy(dot, ".tmp");
                    snprintf(dpth, sizeof dpth, "%s/%s", box, dn);
                    if (rz_pack(odb, dpth)) dn[0] = 0;
                    remove(odb);
                }
                rm_write(op, &out, out.kind == 5 || out.kind == 6);
                rm_trace(box, op, &out);
                free(*resp);
                *resp = malloc(600);
                snprintf(*resp, 600, "ERRORCODE=0&MESSAGEFILE=%s&MESSAGEDBFILE=%s&", on, dn);
            }
            d->jetbase = -1;
        }
        db_close(d);
        vb_orelease(o);
        if (vb_errpend) vb_err_clear_pending();
    }
    if (mdb[0]) remove(mdb);
}
static void inet_serve1(intptr_t c, const char *box, const char **paths, int n)
{
    size_t cap = 65536, len = 0;
    unsigned char *b = malloc(cap + 1);
    char *he = 0;
    long clen = 0;
    for (;;) {                                  /* the head, then the body (Content-Length) */
        if (len + 16384 > cap) { cap *= 2; b = realloc(b, cap + 1); }
        int k = rdsnet_recv(c, b + len, 16384, 30000);
        if (k <= 0) break;
        len += (size_t)k;
        b[len] = 0;
        if (!he && (he = rn_mem(b, len, "\r\n\r\n"))) {
            for (char *p = (char *)b; p < he; p++) if (!strncasecmp(p, "\r\nContent-Length:", 17)) clen = atol(p + 17);
        }
        if (he && len >= (size_t)(he + 4 - (char *)b) + (size_t)clen) break;
    }
    if (!he) { free(b); return; }
    char method[16] = "", target[1200] = "";
    sscanf((char *)b, "%15s %1199s", method, target);
    const unsigned char *body = (unsigned char *)he + 4;
    int bn = (int)(len - (size_t)((char *)body - (char *)b));
    if (bn > clen) bn = (int)clen;
    char *q = strchr(target, '?');
    if (q) *q++ = 0;
    char dpre[300], spath[300];
    snprintf(dpre, sizeof dpre, "/%s/", rm_inet_drop());
    snprintf(spath, sizeof spath, "/%s/mstrai40.exe", rm_inet_scripts());
    if (!strncasecmp(target, dpre, strlen(dpre)) && hs_name_ok(target + strlen(dpre))) {
        char fp[4300];
        snprintf(fp, sizeof fp, "%s/%s", box, target + strlen(dpre));
        if (!strcmp(method, "PUT")) {
            FILE *f = fopen(fp, "wb");
            int ok = f && fwrite(body, 1, (size_t)bn, f) == (size_t)bn;
            if (f && fclose(f)) ok = 0;
            hs_send(c, ok ? 201 : 500, "text/plain", "", 0);
        } else if (!strcmp(method, "GET")) {
            FILE *f = fopen(fp, "rb");
            if (!f) hs_send(c, 404, "text/plain", "", 0);
            else {
                fseek(f, 0, SEEK_END);
                long fl = ftell(f);
                fseek(f, 0, SEEK_SET);
                unsigned char *d = malloc((size_t)(fl > 0 ? fl : 1));
                size_t got = fread(d, 1, (size_t)(fl > 0 ? fl : 0), f);
                fclose(f);
                hs_send(c, 200, "application/octet-stream", d, (int)got);
                free(d);
            }
        } else if (!strcmp(method, "DELETE")) hs_send(c, remove(fp) ? 404 : 200, "text/plain", "", 0);
        else hs_send(c, 400, "text/plain", "", 0);
    } else if (!strcmp(method, "GET") && !strcasecmp(target, spath)) {
        char *resp = 0;
        inet_cgi(box, paths, n, q ? q : "", &resp);
        hs_send(c, 200, "text/plain", resp, (int)strlen(resp));
        free(resp);
    } else hs_send(c, 404, "text/plain", "", 0);
    free(b);
}

/* lbrdsd -Y -w PORT: LinBASIC's Internet Synchronizer (and its FS one): the replicas it manages get its addresses, then
 * the requests of the clients and the messages of the dropbox until it is stopped */
int dao_rep_sched(const char **paths, int n);
int dao_rep_inet_serve(const char **paths, int n, const char *addr, int port)
{
    repsync me;
    if (rep_own_sync(&me)) return -1;
    char *box = rm_local(me.addr);
    rm_wingman(box, me.name);
    srand((unsigned)time(0) ^ (unsigned)getpid() << 8);
    for (int i = 0; i < n; i++) {               /* (its addresses in the replicas it manages, as Replication Manager's does) */
        vbobj o = db_open((dws *)vb_oid(dao_workspace0()), paths[i], 0, 0, "");
        if (!o) { if (vb_errpend) vb_err_clear_pending(); continue; }
        ddb *d = (ddb *)vb_oid(o);
        vb_oaddref(o);
        repinfo ri;
        rep_info(d->db, &ri);
        if (ri.on && !rep_is_v3(d->db)) { rep_register(d->db); rep_own_transp(d, &ri, &me); }
        d->jetbase = -1;
        db_close(d);
        vb_orelease(o);
        if (vb_errpend) vb_err_clear_pending();
    }
    intptr_t lh = rdsnet_listen(addr, port);
    if (lh == -1) { free(box); fprintf(stderr, "lbrdsd: port %d: cannot listen\n", port); return -2; }
    static volatile int stop;
    rdsnet_signals(&stop);
    fprintf(stderr, "lbrdsd: the Internet Synchronizer '%s' on port %d, dropbox %s\n", me.name, port, box);
    while (!stop) {
        int ready = 0;
        if (rdsnet_wait(&lh, 1, &ready, 1000) > 0 && ready) {
            intptr_t c = rdsnet_accept(lh, 1000);
            if (c != -1) { inet_serve1(c, box, paths, n); rdsnet_close(c); }
            continue;
        }
        dao_rep_serve(paths, n);                /* (the FS dropbox too) */
        dao_rep_sched(paths, n);                /* (the exchanges of the schedules) */
    }
    rdsnet_unlisten(lh);
    free(box);
    return 0;
}
