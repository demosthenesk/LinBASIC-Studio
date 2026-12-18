/* daorepjro.inc - the replication of Jet as JRO (Jet and Replication Objects 2.6, runtime/db/jro.inc in ado.c) uses it:
 * the state of a replica, MakeReplicable with or without column-level tracking, CreateReplica with a visibility and a
 * priority, Get/SetObjectReplicability, RetentionPeriod, the filters of a partial replica, the conflict tables
 * (Phase 53 part 2; VB6 oracle VB-TESTS/DEV-53 p8). Included by daorep.inc. The errors are raised as DAO's (the Jet
 * number and text); jro.inc gives them as the provider's.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

/* is the replica where its row of MSysReplicas says (Machinename + Pathname, or UNCPathname)? A copy elsewhere (a
 * compacted Design Master) is not the Design Master for JRO's ReplicaType (VB6 oracle p8 "mc") */
static int rep_loc_ok(sqlite3 *s, const char *id, const char *file)
{
    if (!file) return 1;
    char host[256], full[4096];
    rep_host(host, sizeof host);
#ifdef _WIN32
    if (!_fullpath(full, file, sizeof full)) snprintf(full, sizeof full, "%s", file);
#else
    if (file[0] == '/') snprintf(full, sizeof full, "%s", file);
    else {
        char cwd[2048];
        if (getcwd(cwd, sizeof cwd)) snprintf(full, sizeof full, "%s/%s", cwd, file); else snprintf(full, sizeof full, "%s", file);
    }
#endif
    char *m = rep_text(s, "SELECT Machinename FROM main.MSysReplicas WHERE ReplicaId = %Q", id);
    char *p = rep_text(s, "SELECT IFNULL(Pathname, UNCPathname) FROM main.MSysReplicas WHERE ReplicaId = %Q", id);
    int ok = 1;
    if (p && *p) ok = !strcasecmp(p, full);
    if (ok && m && *m && !((full[0] == '\\' && full[1] == '\\') || (full[0] == '/' && full[1] == '/'))) ok = !strcasecmp(m, host);
    free(m); free(p);
    return ok;
}

int dao_jro_state(ddb *d, dao_repstate *st)
{
    memset(st, 0, sizeof *st);
    if (!d || !d->db || d->closed || !rhas_table(d->db, "MSysReplicas")) return 0;
    repinfo ri;
    rep_info(d->db, &ri);
    if (!ri.on) return 0;
    st->on = 1;
    snprintf(st->id, sizeof st->id, "%s", ri.id);
    snprintf(st->dm, sizeof st->dm, "%s", ri.dm);
    st->prio = ri.prio;
    st->isdm = ri.isdm;
    st->partial = ri.partial;
    st->type = ri.partial ? 3 : ri.isdm && rep_loc_ok(d->db, ri.id, d->jetfile) ? 1 : 2;
    int at = (int)rep_int(d->db, 4096, "SELECT Attributes FROM main.MSysReplicas WHERE ReplicaId = %Q", ri.id);
    st->vis = (at >> 12) & 7;
    if (!st->vis) st->vis = 1;
    st->retention = (int)rep_int(d->db, 60, "SELECT Retention FROM main.MSysRepInfo LIMIT 1");
    return 1;
}

int dao_jro_makereplicable(ddb *d, int coltrack)
{
    if (!d->exclusive) {
        dao_raise(3578, "DAO.Database", "The database must be opened in exclusive mode before it can be replicated.");
        return -1;
    }
    rep_coltrack = coltrack;
    int r = rep_make_replicable(d);
    rep_coltrack = 1;
    if (!r) { d->jetbase = -1; db_export(d); }
    return r ? -1 : 0;
}

int dao_jro_createreplica(ddb *d, const char *path, const char *desc, int partial, int vis, int prio, int ro)
{
    repinfo ri;
    rep_info(d->db, &ri);
    int at = (int)rep_int(d->db, 4096, "SELECT Attributes FROM main.MSysReplicas WHERE ReplicaId = %Q", ri.id);
    if (at & 0x6000) {                          /* (a local or an anonymous replica makes no replica) */
        dao_raise(3667, "DAO.Database", "Cannot create this type of replica from the given source replica.");
        return -1;
    }
    if (prio != -1 && (prio < 0 || prio > 100)) { dao_raise(3001, "DAO.Database", "Invalid argument."); return -1; }
    rep_opt_vis = vis;
    rep_opt_prio = prio;
    int r = rep_make_replica(d, path, desc, (partial ? 1 : 0) | (ro ? 2 : 0));
    rep_opt_vis = 1;
    rep_opt_prio = -1;
    return r ? -1 : 0;
}

int dao_jro_setdm(ddb *d, const char *guid)
{
    repinfo ri;
    rep_info(d->db, &ri);
    if (ri.isdm && !d->exclusive) {
        dao_raise(3578, "DAO.Database", "The database must be opened in exclusive mode before it can be replicated.");
        return -1;
    }
    int found;
    vbvar v = dao_vstr(guid);
    rep_db_member(d, "designmasterid", 1, 1, &v, &found);
    if (vb_errpend) return -1;
    d->jetbase = -1;
    db_export(d);
    return 0;
}

int dao_jro_retention(ddb *d, int days)
{
    repinfo ri;
    rep_info(d->db, &ri);
    if (!ri.isdm) { dao_raise(3452, "DAO.Database", "You cannot make changes to the design of the database at this replica."); return -1; }
    rep_register(d->db);
    rep_x(d->db, "UPDATE main.MSysRepInfo SET Retention = %d, s_Generation = 0, s_Lineage = lb_rep_bump(s_Lineage, %d)", days, ri.nick);
    d->jetbase = -1;
    db_export(d);
    return 0;
}

/* GetObjectReplicability / SetObjectReplicability: a table ("Tables") of the database; a replicated database: is it in
 * the set; one not replicated yet: will it be (KeepLocal) */
static int rep_jro_obj(ddb *d, const char *obj, const char *type)
{
    if (!type || strcasecmp(type, "Tables")) {
        dao_raise(3011, "DAO.Database", "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", type ? type : "");
        return -1;
    }
    if (!obj || rep_int(d->db, 0, "SELECT 1 FROM main.MSysLB_Tables WHERE name = %Q COLLATE NOCASE", obj) != 1) {
        dao_raise(3011, "DAO.Database", "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", obj ? obj : "");
        return -1;
    }
    return 0;
}
int dao_jro_getrep(ddb *d, const char *obj, const char *type)
{
    if (rep_jro_obj(d, obj, type)) return -1;
    repinfo ri;
    rep_info(d->db, &ri);
    if (ri.on) return rep_int(d->db, 0, "SELECT 1 FROM main.MSysTableGuids WHERE TableName = %Q COLLATE NOCASE", obj) == 1;
    char *kl = rep_user_prop(d->db, 'T', obj, "", "KeepLocal");
    int local = kl && (*kl == 'T' || *kl == 't');
    free(kl);
    return !local;
}
int dao_jro_setrep(ddb *d, const char *obj, const char *type, int on)
{
    if (rep_jro_obj(d, obj, type)) return -1;
    char real[256];
    snprintf(real, sizeof real, "%s", obj);
    char *rn = rep_text(d->db, "SELECT name FROM main.MSysLB_Tables WHERE name = %Q COLLATE NOCASE", obj);
    if (rn) { snprintf(real, sizeof real, "%s", rn); free(rn); }
    repinfo ri;
    rep_info(d->db, &ri);
    if (ri.on && !ri.isdm) { dao_raise(3452, "DAO.Database", "You cannot make changes to the design of the database at this replica."); return -1; }
    char *kl = rep_user_prop(d->db, 'T', real, "", "KeepLocal");
    if (ri.on) {
        if (rep_table_replicable(d, real, on) < 0) { free(kl); return -1; }
        if (kl) rep_prop_text(d->db, 'T', real, 0, "", "KeepLocal", 0, on ? "F" : "T");
    } else rep_prop_text(d->db, 'T', real, 0, "", "KeepLocal", 0, on ? "F" : "T");
    free(kl);
    if (d->tds) d->tds->loaded = 0;
    d->jetbase = -1;
    db_export(d);
    return 0;
}

/* the filters of a partial replica (MSysFilters): the tables' first, in the order they were made */
int dao_jro_filters(ddb *d, char ***tab, int **type, char ***crit)
{
    *tab = 0; *type = 0; *crit = 0;
    repinfo ri;
    rep_info(d->db, &ri);
    if (!ri.partial) { dao_raise(3478, "DAO.Database", "The replica is not a partial replica."); return -1; }
    if (!rhas_table(d->db, "MSysFilters")) return 0;
    sqlite3_stmt *st = rep_q(d->db, "SELECT g.TableName, f.FilterType, f.Filter FROM main.MSysFilters f JOIN main.MSysTableGuids g ON "
                                    "g.s_GUID = f.TableGuid ORDER BY f.FilterType, f.rowid");
    int n = 0;
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        *tab = realloc(*tab, sizeof(char *) * (size_t)(n + 1));
        *type = realloc(*type, sizeof(int) * (size_t)(n + 1));
        *crit = realloc(*crit, sizeof(char *) * (size_t)(n + 1));
        const char *a = (const char *)sqlite3_column_text(st, 0), *c = (const char *)sqlite3_column_text(st, 2);
        (*tab)[n] = strdup(a ? a : "");
        (*type)[n] = sqlite3_column_int(st, 1);
        (*crit)[n] = strdup(c ? c : "");
        n++;
    }
    sqlite3_finalize(st);
    return n;
}
int dao_jro_filter_add(ddb *d, const char *t, int type, const char *crit)
{
    repinfo ri;
    rep_info(d->db, &ri);
    if (!ri.partial) { dao_raise(3478, "DAO.Database", "The replica is not a partial replica."); return -1; }
    char *tg = rep_text(d->db, "SELECT s_GUID FROM main.MSysTableGuids WHERE TableName = %Q COLLATE NOCASE", t ? t : "");
    char g[40];
    if (rep_guid_norm(tg, g)) {
        free(tg);
        dao_raise(3011, "DAO.Database", "The Microsoft Jet database engine could not find the object '%s'.  Make sure the object exists and that you spell its name and the path name correctly.", t ? t : "");
        return -1;
    }
    free(tg);
    if (!rhas_table(d->db, "MSysFilters")) rep_make_systables(d, 1);
    if (type == 2) {                            /* a relationship: of this table as its foreign table */
        if (!rhas_table(d->db, "MSysLB_Relations") ||
            rep_int(d->db, 0, "SELECT 1 FROM main.MSysLB_Relations WHERE name = %Q COLLATE NOCASE AND ftbl = %Q COLLATE NOCASE", crit ? crit : "", t) != 1) {
            dao_raise(3602, "DAO.Database", "The relationship '%s' in the partial filter expression is invalid.", crit ? crit : "");
            return -1;
        }
    }
    if (rep_int(d->db, 0, "SELECT 1 FROM main.MSysFilters WHERE TableGuid = %Q AND FilterType = %d AND (%d = 1 OR Filter = %Q COLLATE NOCASE)",
                g, type, type, crit ? crit : "") == 1) {
        dao_raise(3001, "DAO.Database", "The parameter is incorrect.");
        return -2;                              /* (jro.inc: the provider's E_INVALIDARG) */
    }
    rep_x(d->db, "INSERT INTO main.MSysFilters (TableGuid, Filter, FilterType) VALUES (%Q, %Q, %d)", g, crit ? crit : "", type);
    rep_prop_text(d->db, 'D', "", 0, "", "FiltersOutOfSync", 0x80, "T");
    d->jetbase = -1;
    db_export(d);
    return 0;
}
int dao_jro_filter_del(ddb *d, const char *t, int type, const char *crit)
{
    char *tg = rep_text(d->db, "SELECT s_GUID FROM main.MSysTableGuids WHERE TableName = %Q COLLATE NOCASE", t ? t : "");
    char g[40];
    rep_guid_norm(tg, g);
    free(tg);
    rep_x(d->db, "DELETE FROM main.MSysFilters WHERE rowid = (SELECT rowid FROM main.MSysFilters WHERE TableGuid = %Q AND FilterType = %d "
                 "AND Filter = %Q LIMIT 1)", g, type, crit ? crit : "");
    rep_prop_text(d->db, 'D', "", 0, "", "FiltersOutOfSync", 0x80, "T");
    d->jetbase = -1;
    db_export(d);
    return 0;
}

/* the replicated tables that have a conflict table */
int dao_jro_conflicts(ddb *d, char ***tabs)
{
    *tabs = 0;
    if (!rhas_table(d->db, "MSysTableGuids")) return 0;
    reptab *tt;
    int n = rep_tables(d->db, &tt, 0), k = 0;
    for (int i = 0; i < n; i++) {
        char ct[300];
        snprintf(ct, sizeof ct, "%s_Conflict", tt[i].name);
        if (!rhas_table(d->db, ct)) continue;
        *tabs = realloc(*tabs, sizeof(char *) * (size_t)(k + 1));
        (*tabs)[k++] = strdup(tt[i].name);
    }
    rep_tables_free(tt, n);
    return k;
}

int dao_jro_sync(ddb *d, const char *target, int type, int mode)
{
    int t = type == 3 ? 4 : type;
    rep_jro++;
    int r;
    if (mode == 3) r = rep_sync_internet(d, target, t);
    else if (mode == 1) r = rep_sync_indirect(d, target, t);
    else r = rep_synchronize(d, target, t);
    rep_jro--;
    return r;
}
int dao_jro_populate(ddb *d, const char *full)
{
    rep_jro++;
    int r = rep_populate(d, full);
    rep_jro--;
    return r;
}
char *dao_native_path(const char *p) { return native_path(p); }   /* (malloc) */
