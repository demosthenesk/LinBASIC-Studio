/* daorep3.inc - the replication of Jet 3.5 (DAO 3.51, a database of dbVersion30), as Jet 3.5 keeps it in the file and
 * exchanges it (Phase 53 part 2; VB6 oracle VB-TESTS/DEV-53 p5, the files p5/d). Included by daorep.inc.
 *  - the system tables of Jet 3.5 (MSysErrors; no MSysConflicts; MSysReplicas without Priority / Attributes; the
 *    nicknames SHORT), the fields s_Lineage, s_GUID, s_Generation, Gen_<memo> (no s_ColLineage) with OrdinalPosition 0,
 *    the user's fields from 1;
 *  - a lineage: (u16 nickname, u16 version) the newest first, then 4 zero bytes (rep_linw 4);
 *  - an exchange: the initiator's generations to the partner first, then the partner's (its own after what it got); the
 *    receiver makes one generation of its own for each generation it gets (GuidSrc the sender's), in their order;
 *  - a conflict by record: the version of the higher number wins, the same: the lower ReplicaID; the replica that gets
 *    the winner keeps the loser in <table>_Conflict of the replica that began the exchange (Jet 3.5 has no MSysConflicts);
 *    a received row that won a conflict gets the generation of the receiver in its Gen_ fields.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

static int rep_is_v3(sqlite3 *s)
{
    sqlite3_stmt *st = 0;
    int v3 = 0;
    if (sqlite3_prepare_v2(s, "SELECT value FROM main.MSysLB_Props WHERE name = 'Version'", -1, &st, 0) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW) {
        const char *v = (const char *)sqlite3_column_text(st, 0);
        v3 = v && v[0] == '3';
    }
    sqlite3_finalize(st);
    return v3;
}

static const char *const REP_DDL3[] = {
    "MSysExchangeLog", "CREATE TABLE MSysExchangeLog (ExchangeID GUID, RemoteNickname SHORT, TransporterId GUID, InitiatedHere BIT, "
        "Scheduled BIT, ExchangeType LONG, Status LONG, TransportType TEXT(255), ActualTransportType TEXT(255), MessageLimit LONG, "
        "Reason LONG, [Reason Description] TEXT(255), StartTime DATETIME, LastCommunication DATETIME, SendGen LONG, SchemaVersion LONG, "
        "TableCount LONG, RowsInserted LONG, RowsDeleted LONG, RowsUpdated LONG, RowsSent LONG, TombstonesSent LONG, "
        "ErrorsGenerated LONG, SideTableRows LONG, SchemaChangesSent LONG, SchemaChangesReceived LONG)",
    "MSysGenHistory", "CREATE TABLE MSysGenHistory (GuidSrc GUID, GuidLocal GUID, s_Generation LONG, Nicknames BINARY(255), [Date] DATETIME)",
    "MSysOthersHistory", "CREATE TABLE MSysOthersHistory (s_Generation LONG, GuidLocal GUID, Nickname SHORT, [Date] DATETIME)",
    "MSysRepInfo", "CREATE TABLE MSysRepInfo (SchemaMaster GUID, GlobalDbid GUID, SetDescription TEXT(255), SingleMaster TEXT(255), "
        "Retention SHORT, s_GenGuid GUID, s_Lineage LONGBINARY, s_GUID GUID, s_Generation LONG)",
    "MSysReplicas", "CREATE TABLE MSysReplicas (ReplicaId GUID, TransporterId GUID, Description TEXT(255), Machinename TEXT(255), "
        "Pathname MEMO, UNCPathname MEMO, SchemaVersion LONG, SchemaGuid GUID, ReplicaType LONG, ReadOnly TEXT(255), "
        "Nickname SHORT, ISentGen LONG, ISentGuid GUID, IRecGen LONG, IRecGuid GUID, LastExchange DATETIME, LastScheduledExchange DATETIME, "
        "Removed SHORT)",
    "MSysRepLock", "CREATE TABLE MSysRepLock (s_GUID GUID)",
    "MSysSchChange", "CREATE TABLE MSysSchChange (SchemaVersion LONG, SchemaGuid GUID, Type LONG, Text1 TEXT(255), Text2 TEXT(255), "
        "Text3 TEXT(255), Memo1 MEMO, Memo2 MEMO, Bin1 BINARY(255), Bin2 BINARY(255), Bin3 BINARY(255))",
    "MSysSchedule", "CREATE TABLE MSysSchedule (LocalTransporterId GUID, RemoteTransporterId GUID, Schedule BINARY(255), Disabled SHORT, "
        "TransportType TEXT(255), s_Lineage LONGBINARY, s_GUID GUID, s_Generation LONG)",
    "MSysTableGuids", "CREATE TABLE MSysTableGuids (TableName TEXT(255), s_GUID GUID, s_level LONG, Leaf TEXT(255))",
    "MSysTombstone", "CREATE TABLE MSysTombstone (TableGuid GUID, s_GUID GUID, s_Generation LONG, Version SHORT, Reason TEXT(255))",
    "MSysTranspAddress", "CREATE TABLE MSysTranspAddress (TransporterId GUID, TransporterDescription TEXT(255), Defunct SHORT, PublicFlag BIT, "
        "CMCAddress TEXT(255), CMCPassword TEXT(255), FSAddress MEMO, FSPassword TEXT(255), FSEnable BIT, CMCEnable BIT, "
        "s_Lineage LONGBINARY, s_Generation LONG, Gen_FSAddress LONG)",
    "MSysErrors", "CREATE TABLE MSysErrors (RowGuid GUID, AtReplica GUID, LastChange GUID, Version SHORT, TableGuid GUID, Reason LONG, "
        "ReasonText MEMO, Operation TEXT(255), OpCode SHORT, ResentData SHORT, s_Lineage LONGBINARY, s_GUID GUID, s_Generation LONG, "
        "Gen_ReasonText LONG)",
    0 };
static const char *const REP_IDX3[] = {
    "CREATE INDEX ExchangeID ON MSysExchangeLog (ExchangeID)", "CREATE INDEX StartTime ON MSysExchangeLog (StartTime)",
    "CREATE INDEX Status ON MSysExchangeLog (Status)",
    "CREATE INDEX GuidSrc ON MSysGenHistory (GuidSrc)", "CREATE INDEX GuidLocal ON MSysGenHistory (GuidLocal)",
    "CREATE INDEX s_Generation ON MSysGenHistory (s_Generation)",
    "CREATE INDEX GuidLocal ON MSysOthersHistory (GuidLocal)", "CREATE INDEX DateTime ON MSysOthersHistory ([Date])",
    "CREATE INDEX s_Generation ON MSysRepInfo (s_Generation)", "CREATE UNIQUE INDEX s_GUID ON MSysRepInfo (s_GUID)",
    "CREATE INDEX s_GUID ON MSysReplicas (ReplicaId)", "CREATE INDEX TransporterId ON MSysReplicas (TransporterId)",
    "CREATE INDEX Nickname ON MSysReplicas (Nickname)",
    "CREATE INDEX SchemaVersion ON MSysSchChange (SchemaVersion)",
    "CREATE INDEX LocalTransporterId ON MSysSchedule (LocalTransporterId)",
    "CREATE INDEX LocalTIDRemoteTId ON MSysSchedule (LocalTransporterId, RemoteTransporterId)",
    "CREATE INDEX s_Generation ON MSysSchedule (s_Generation)", "CREATE UNIQUE INDEX s_GUID ON MSysSchedule (s_GUID)",
    "CREATE INDEX TableName ON MSysTableGuids (TableName)", "CREATE INDEX s_GUID ON MSysTableGuids (s_GUID)",
    "CREATE INDEX s_level ON MSysTableGuids (s_level)",
    "CREATE INDEX s_GUID ON MSysTombstone (s_GUID)", "CREATE INDEX s_Generation ON MSysTombstone (s_Generation)",
    "CREATE INDEX TableGuid ON MSysTombstone (TableGuid)",
    "CREATE INDEX TransporterId ON MSysTranspAddress (TransporterId)", "CREATE INDEX s_Generation ON MSysTranspAddress (s_Generation)",
    "CREATE INDEX AtReplica ON MSysErrors (AtReplica)", "CREATE INDEX RowGuid ON MSysErrors (RowGuid, AtReplica)",
    "CREATE INDEX TableGuid ON MSysErrors (TableGuid)", "CREATE INDEX s_Generation ON MSysErrors (s_Generation)",
    "CREATE UNIQUE INDEX s_GUID ON MSysErrors (s_GUID)",
    0 };

static int rep_make_systables3(ddb *d, int partial)
{
    sqlite3 *s = d->db;
    char made[32][32]; int nm = 0;
    for (int i = 0; REP_DDL3[i]; i += 2) {
        if (rhas_table(s, REP_DDL3[i])) continue;
        if (rep_ddl(d, REP_DDL3[i + 1])) return -1;
        if (nm < 32) snprintf(made[nm++], 32, "%s", REP_DDL3[i]);
    }
    for (int i = 0; REP_IDX3[i]; i++) {
        const char *on = strstr(REP_IDX3[i], " ON "), *par = on ? strchr(on, '(') : 0;
        if (!on || !par) continue;
        char tn[32];
        snprintf(tn, sizeof tn, "%.*s", (int)(par - on - 5), on + 4);
        for (int k = 0; k < nm; k++) if (!strcmp(made[k], tn)) { rep_ddl(d, REP_IDX3[i]); break; }
    }
    if (partial) {
        if (!rhas_table(s, "MSysFilters")) {
            if (rep_ddl(d, "CREATE TABLE MSysFilters (TableGuid GUID, Filter MEMO, FilterType LONG)")) return -1;
            rep_ddl(d, "CREATE INDEX TableGuid ON MSysFilters (TableGuid)");
        }
        if (!rhas_table(s, "MSysContents")) {
            if (rep_ddl(d, "CREATE TABLE MSysContents (s_GUID GUID, TableGuid GUID)")) return -1;
            rep_ddl(d, "CREATE INDEX s_GUID ON MSysContents (s_GUID)");
        }
    }
    for (int k = 0; k < nm; k++) rep_x(s, "UPDATE main.MSysLB_Fields SET ord = 0 WHERE tbl = %Q", made[k]);
    rep_x(s, "UPDATE main.MSysLB_Tables SET attrs = %d WHERE name IN ('MSysExchangeLog', 'MSysGenHistory', 'MSysOthersHistory', "
          "'MSysRepInfo', 'MSysReplicas', 'MSysRepLock', 'MSysSchChange', 'MSysSchedule', 'MSysSideTables', 'MSysTableGuids', "
          "'MSysTombstone', 'MSysTranspAddress', 'MSysErrors', 'MSysFilters', 'MSysContents')", (int)0x80000000);
    static const char *const G[] = { "MSysReplicas", "ReplicaId", "MSysSchChange", "SchemaGuid", "MSysTableGuids", "s_GUID",
                                     "MSysTranspAddress", "TransporterId", 0 };
    for (int i = 0; G[i]; i += 2) {
        rep_guidgen(s, G[i], G[i + 1]);
        rep_prop_text(s, 'T', G[i], 0, "", "ColIsGuid", 0x81, G[i + 1]);
        rep_prop_text(s, 'T', G[i], 1, G[i + 1], "DefaultValue", 1, "GenGUID()");
    }
    static const char *const R[] = { "MSysRepInfo", "MSysSchedule", "MSysTranspAddress", "MSysErrors", 0 };
    for (int i = 0; R[i]; i++) {
        rep_sysfield(s, R[i], "s_Lineage", 0, 0);
        rep_sysfield(s, R[i], "s_Generation", 0, 0);
        if (strcmp(R[i], "MSysTranspAddress")) {
            rep_sysfield(s, R[i], "s_GUID", 1, 0);
            rep_x(s, "UPDATE main.MSysLB_Fields SET defval = 'GenGUID()' WHERE tbl = %Q AND name = 's_GUID'", R[i]);
            rep_prop_text(s, 'T', R[i], 0, "", "ColIsGuid", 0x81, "s_GUID");
            rep_prop_text(s, 'T', R[i], 1, "s_GUID", "DefaultValue", 0x81, "GenGUID()");
        }
        if (!strcmp(R[i], "MSysTranspAddress")) rep_sysfield(s, R[i], "Gen_FSAddress", 0, 0);
        if (!strcmp(R[i], "MSysErrors")) rep_sysfield(s, R[i], "Gen_ReasonText", 0, 0);
        rep_prop_text(s, 'T', R[i], 0, "", "Replicable", 0x80, "T");
        rep_prop_bool(s, 'T', R[i], 0, "", "ReplicableBool", 0x80, 1);
    }
    rep_prop_text(s, 'T', "MSysTranspAddress", 1, "FSAddress", "ColGeneration", 0x81, "Gen_FSAddress");
    rep_prop_text(s, 'T', "MSysErrors", 1, "ReasonText", "ColGeneration", 0x81, "Gen_ReasonText");
    return 0;
}

/* a table of the user made a replicated one in Jet 3.5: s_Lineage, s_GUID, s_Generation, Gen_<memo> with OrdinalPosition
 * 0, the user's fields 1, 2 ... (VB6 oracle p5) */
static int rep_make_table3(ddb *d, const char *t, int32_t nick, int gen)
{
    sqlite3 *s = d->db;
    repcols c;
    rep_cols(s, t, &c);
    dao_rep_internal++;
    static const char *const F[] = { "s_Lineage", "LONGBINARY", "s_GUID", "GUID", "s_Generation", "LONG", 0 };
    for (int i = 0; F[i]; i += 2) {
        if (rep_has_field(s, t, F[i])) continue;
        char *q = sqlite3_mprintf("ALTER TABLE [%s] ADD COLUMN %s %s", t, F[i], F[i + 1]);
        int r = rep_ddl(d, q);
        sqlite3_free(q);
        if (r) { rep_cols_free(&c); dao_rep_internal--; return -1; }
    }
    jbuf gens = { 0 };
    for (int i = 0; i < c.n; i++) {
        int ty = (int)rep_int(s, 0, "SELECT type FROM main.MSysLB_Fields WHERE tbl = %Q AND name = %Q", t, c.name[i]);
        if (ty != dbMemo && ty != dbLongBinary) continue;
        char gn[300];
        snprintf(gn, sizeof gn, "Gen_%s", c.name[i]);
        if (!rep_has_field(s, t, gn)) {
            char *q = sqlite3_mprintf("ALTER TABLE [%s] ADD COLUMN [%s] LONG", t, gn);
            rep_ddl(d, q);
            sqlite3_free(q);
        }
        rep_sysfield(s, t, gn, 0, 0);
        rep_prop_text(s, 'T', t, 1, c.name[i], "ColGeneration", 0x81, gn);
        char *q = sqlite3_mprintf(", \"%w\" = %d", gn, gen);
        jb_s(&gens, q);
        sqlite3_free(q);
    }
    for (int i = 0; F[i]; i += 2) rep_sysfield(s, t, F[i], !strcmp(F[i], "s_GUID"), 0);
    /* (the user's fields after the system ones: OrdinalPosition 1, 2 ...) */
    rep_x(s, "UPDATE main.MSysLB_Fields SET ord = ord + 1 WHERE tbl = %Q AND (IFNULL(misc, 0) & %d) = 0", t, LB_FLD_JETSYS);
    rep_x(s, "UPDATE main.MSysLB_Fields SET ord = 0 WHERE tbl = %Q AND (IFNULL(misc, 0) & %d) <> 0", t, LB_FLD_JETSYS);
    rep_x(s, "UPDATE main.MSysLB_Fields SET defval = 'GenGUID()' WHERE tbl = %Q AND name = 's_GUID'", t);
    schema_rebuild_table(d, t);                 /* (SELECT *: the system fields first, as Jet 3.5) */
    char sql[600];
    snprintf(sql, sizeof sql, "CREATE INDEX s_Generation ON [%s] (s_Generation)", t);
    rep_ddl(d, sql);
    snprintf(sql, sizeof sql, "CREATE UNIQUE INDEX s_GUID ON [%s] (s_GUID)", t);
    rep_ddl(d, sql);
    dao_rep_internal--;
    rep_quiet++;
    rep_x(s, "UPDATE main.\"%w\" SET s_GUID = lb_rep_guid(), s_Generation = %d, s_Lineage = lb_rep_lin(%d, 1)%s", t, gen, nick, gens.p ? gens.p : "");
    jb_free(&gens);
    rep_quiet--;
    rep_prop_text(s, 'T', t, 0, "", "ColIsGuid", 0x81, "s_GUID");
    rep_prop_text(s, 'T', t, 0, "", "Replicable", 0x80, "T");
    rep_prop_bool(s, 'T', t, 0, "", "ReplicableBool", 0x80, 1);
    rep_prop_text(s, 'T', t, 1, "s_GUID", "DefaultValue", 0x81, "GenGUID()");
    rep_cols_free(&c);
    return 0;
}

/* Replicable = "T" on a database of Jet 3.5 */
static int rep_make_replicable3(ddb *d)
{
    sqlite3 *s = d->db;
    rep_v3 = 1; rep_linw = 4; rep_nickw = 2;
    char id[40], gen[40], ta[40], now[24], host[256], g[40];
    rep_guid_new(id); rep_guid_new(gen); rep_guid_new(ta);
    rep_now(now);
    rep_host(host, sizeof host);
    int32_t nick = rep_new_nick();
    if (rep_make_systables3(d, 0)) return -1;
    rep_register(s);
    char **tabs = 0; int nt = 0;
    sqlite3_stmt *st = rep_q(s, "SELECT name FROM main.MSysLB_Tables WHERE IFNULL(connect, '') = '' AND (attrs & %d) = 0 ORDER BY rowid", (int)0x80000000);
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *nm = (const char *)sqlite3_column_text(st, 0);
        if (!nm || !strncasecmp(nm, "MSys", 4)) continue;
        char *kl = rep_user_prop(s, 'T', nm, "", "KeepLocal");
        int local = kl && (*kl == 'T' || *kl == 't');
        free(kl);
        if (local) continue;
        tabs = realloc(tabs, sizeof(char *) * (size_t)(nt + 1));
        tabs[nt++] = strdup(nm);
    }
    sqlite3_finalize(st);
    int r = 0;
    for (int i = 0; i < nt && !r; i++) r = rep_make_table3(d, tabs[i], nick, 1);
    if (r) { for (int i = 0; i < nt; i++) free(tabs[i]); free(tabs); return -1; }
    static const char *const SYS[] = { "MSysErrors", "MSysRepInfo", "MSysSchedule", "MSysTranspAddress", 0 };
    for (int i = 0; SYS[i]; i++) { rep_guid_new(g); rep_x(s, "INSERT INTO main.MSysTableGuids (TableName, s_GUID, s_level, Leaf) VALUES (%Q, %Q, 0, 'T')", SYS[i], g); }
    for (int i = 0; i < nt; i++) { rep_guid_new(g); rep_x(s, "INSERT INTO main.MSysTableGuids (TableName, s_GUID, s_level, Leaf) VALUES (%Q, %Q, 0, 'T')", tabs[i], g); free(tabs[i]); }
    free(tabs);
    rep_quiet++;
    rep_guid_new(g);
    rep_x(s, "INSERT INTO main.MSysRepInfo (SchemaMaster, GlobalDbid, Retention, s_GenGuid, SingleMaster, s_Generation, s_GUID, s_Lineage) "
          "VALUES (%Q, %Q, 60, %Q, 'F', 1, %Q, lb_rep_lin(%d, 1))", id, id, gen, g, nick);
    rep_x(s, "INSERT INTO main.MSysReplicas (ReplicaId, TransporterId, Description, Machinename, UNCPathname, SchemaVersion, SchemaGuid, "
          "ReplicaType, ReadOnly, Nickname, ISentGen, ISentGuid, IRecGen, IRecGuid, LastExchange) VALUES "
          "(%Q, %Q, 'No description', %Q, %Q, 0, '{00000000-0000-0000-0000-000000000000}', 0, 'F', %d, 1, %Q, 1, %Q, %Q)",
       id, ta, host, d->jetfile, nick, gen, gen, now);
    rep_loc_set(s, id, d->jetfile);
    unsigned char nb[4];
    rep_nick_bytes(nick, nb);
    rep_gen_rows(s, 1, gen, gen, nb, 4, nick);
    rep_x(s, "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (1, %Q, %d, %Q)", gen, nick, now);
    char desc[600];
    rep_transp_desc(d->jetfile, desc, sizeof desc);
    rep_x(s, "INSERT INTO main.MSysTranspAddress (TransporterId, TransporterDescription, Defunct, PublicFlag, CMCEnable, FSEnable, "
          "s_Generation, s_Lineage) VALUES (%Q, %Q, 256, -1, 0, 0, 0, lb_rep_lin(%d, 1))", ta, desc, nick);
    rep_x(s, "INSERT INTO main.MSysSchChange (SchemaVersion, SchemaGuid, Type) VALUES (0, '{00000000-0000-0000-0000-000000000000}', 0)");
    rep_quiet--;
    rep_prop_guid(s, 'D', "", "ReplicaId", 0x80, id);
    rep_prop_guid(s, 'D', "", "DefaultPartner", 0x80, 0);
    rep_prop_text(s, 'D', "", 0, "", "Replicable", 0x80, "T");
    rep_prop_bool(s, 'D', "", 0, "", "ReplicableBool", 0x80, 1);
    rep_prop_guid(s, 'D', "", "LastUpdater", 0x81, id);
    if (d->tds) d->tds->loaded = 0;
    d->jetbase = -1;
    rep_triggers(d);
    return 0;
}

/* <table>_Conflict of Jet 3.5: the table's fields (the system ones too), an index of s_GUID, KeepLocal "T" */
static int rep_conflict_table3(ddb *d, const char *t, const char *tguid)
{
    sqlite3 *s = d->db;
    char ct[300];
    snprintf(ct, sizeof ct, "%s_Conflict", t);
    if (rhas_table(s, ct)) return 0;
    jbuf q = { 0 };
    jb_f(&q, "CREATE TABLE [%s] (", ct);
    sqlite3_stmt *st = rep_q(s, "SELECT name, type, size FROM main.MSysLB_Fields WHERE tbl = %Q ORDER BY ord, rowid", t);
    int n = 0;
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *nm = (const char *)sqlite3_column_text(st, 0);
        int ty = sqlite3_column_int(st, 1), sz = sqlite3_column_int(st, 2);
        const char *tn = ty == dbBoolean ? "BIT" : ty == dbByte ? "BYTE" : ty == dbInteger ? "SHORT" : ty == dbLong ? "LONG" :
                         ty == dbCurrency ? "CURRENCY" : ty == dbSingle ? "SINGLE" : ty == dbDouble ? "DOUBLE" : ty == dbDate ? "DATETIME" :
                         ty == dbGUID ? "GUID" : ty == dbMemo ? "MEMO" : ty == dbLongBinary ? "LONGBINARY" : ty == dbBinary ? "BINARY" : "TEXT";
        char sb[32] = "";
        if (ty == dbText || ty == dbBinary) snprintf(sb, sizeof sb, "(%d)", sz ? sz : 255);
        jb_f(&q, "%s[%s] %s%s", n++ ? ", " : "", nm, tn, sb);
    }
    sqlite3_finalize(st);
    jb_s(&q, ")");
    dao_rep_internal++;
    int r = rep_ddl(d, q.p);
    jb_free(&q);
    if (!r) {
        char ix[400];
        snprintf(ix, sizeof ix, "CREATE INDEX s_GUID ON [%s] (s_GUID)", ct);
        rep_ddl(d, ix);
        rep_x(s, "UPDATE main.MSysLB_Fields SET ord = (SELECT f.ord FROM main.MSysLB_Fields f WHERE f.tbl = %Q AND f.name = MSysLB_Fields.name), "
                 "attrs = (SELECT f.attrs FROM main.MSysLB_Fields f WHERE f.tbl = %Q AND f.name = MSysLB_Fields.name), "
                 "misc = (SELECT IFNULL(f.misc, 0) & %d FROM main.MSysLB_Fields f WHERE f.tbl = %Q AND f.name = MSysLB_Fields.name) WHERE tbl = %Q",
              t, t, LB_FLD_JETSYS, t, ct);
    }
    dao_rep_internal--;
    if (r) return -1;
    rep_prop_text(s, 'T', ct, 0, "", "KeepLocal", 0, "T");
    if (!rhas_table(s, "MSysSideTables")) {
        rep_ddl(d, "CREATE TABLE MSysSideTables (TableGuid GUID, SideTable TEXT(255))");
        rep_ddl(d, "CREATE INDEX TableGuid ON MSysSideTables (TableGuid)");
        rep_x(s, "UPDATE main.MSysLB_Tables SET attrs = %d WHERE name = 'MSysSideTables'", (int)0x80000000);
        rep_x(s, "UPDATE main.MSysLB_Fields SET ord = 0 WHERE tbl = 'MSysSideTables'");
    }
    rep_x(s, "INSERT INTO main.MSysSideTables (TableGuid, SideTable) VALUES (%Q, %Q)", tguid, ct);
    if (d->tds) d->tds->loaded = 0;
    return 0;
}

/* ---------------------------------------------------------------- an exchange of Jet 3.5 */
typedef struct rep3map { int ga, gb; } rep3map;
typedef struct repex3 {
    repex x;                                    /* a, b, ai, bi, ga, hw, the counts */
    ddb *init;                                  /* the replica that began the exchange (its conflict tables) */
    rep3map *map; int nmap;                     /* a's generations sent, b's that it made of each */
    int last;                                   /* b's last generation made */
    int recv;                                   /* the last of a's generations b had received (its IRecGen) */
} repex3;

static int rep3_gb(repex3 *e, int ga)          /* b's generation of a's (0: not sent) */
{
    for (int i = 0; i < e->nmap; i++) if (e->map[i].ga == ga) return e->map[i].gb;
    return 0;
}
static int rep3_wins(repex3 *e, const rlin *la, const rlin *lb)   /* 1: a's version wins */
{
    uint32_t va = lin_max(la), vb = lin_max(lb);
    if (va != vb) return va > vb;
    /* the same: the replica of the lower ReplicaID (as GUIDs are written) */
    const char *ia = e->x.ai->id, *ib = e->x.bi->id;
    if (la->n) { char *t = rep_text(e->x.a->db, "SELECT ReplicaId FROM main.MSysReplicas WHERE Nickname = %d", la->nick[0]);
                 static char ta[40]; rep_guid_norm(t, ta); free(t); if (ta[0]) ia = ta; }
    char tbb[40] = "";
    if (lb->n) { char *t = rep_text(e->x.b->db, "SELECT ReplicaId FROM main.MSysReplicas WHERE Nickname = %d", lb->nick[0]);
                 rep_guid_norm(t, tbb); free(t); if (tbb[0]) ib = tbb; }
    return strcasecmp(ia, ib) < 0;
}
/* the loser (b's row) in b's <table>_Conflict: the replica that took the winner keeps it (VB6 oracle p5t) */
static void rep3_conflict(repex3 *e, const char *t, const char *tguid, sqlite3 *src, sqlite3_int64 row)
{
    ddb *d = e->x.b;
    if (rep_conflict_table3(d, t, tguid)) return;
    char ct[300];
    snprintf(ct, sizeof ct, "%s_Conflict", t);
    jbuf cols = { 0 };
    sqlite3_stmt *pi = rep_q(d->db, "PRAGMA main.table_info(\"%w\")", ct);
    while (pi && sqlite3_step(pi) == SQLITE_ROW) {
        const char *cn = (const char *)sqlite3_column_text(pi, 1);
        if (!cn || !rep_has_field(src, t, cn)) continue;
        char *q = sqlite3_mprintf("\"%w\"", cn);
        jb_f(&cols, "%s%s", cols.n ? ", " : "", q);
        sqlite3_free(q);
    }
    sqlite3_finalize(pi);
    if (!cols.p) return;
    sqlite3_stmt *rd = rep_q(src, "SELECT %s FROM main.\"%w\" WHERE rowid = %lld", cols.p, t, row);
    if (rd && sqlite3_step(rd) == SQLITE_ROW) {
        jbuf ins = { 0 };
        int nc = sqlite3_column_count(rd);
        jb_f(&ins, "INSERT INTO main.\"%s\" (%s) VALUES (", ct, cols.p);
        for (int i = 0; i < nc; i++) jb_f(&ins, "%s?%d", i ? ", " : "", i + 1);
        jb_s(&ins, ")");
        sqlite3_stmt *wr = 0;
        if (sqlite3_prepare_v2(d->db, ins.p, -1, &wr, 0) == SQLITE_OK) {
            for (int i = 0; i < nc; i++) sqlite3_bind_value(wr, i + 1, sqlite3_column_value(rd, i));
            rep_quiet++;
            sqlite3_step(wr);
            rep_quiet--;
        }
        sqlite3_finalize(wr);
        jb_free(&ins);
    }
    sqlite3_finalize(rd);
    jb_free(&cols);
    e->x.side++;
}

static void rep_send_table3(repex3 *e, const reptab *tt, const char *filter)
{
    repex *x = &e->x;
    sqlite3 *A = x->a->db, *B = x->b->db;
    const char *t = tt->name;
    char key[64];
    rep_keycol(A, t, key);
    if (!rhas_table(B, t)) return;
    char **cn = 0; int nc = 0;
    sqlite3_stmt *pq = rep_q(A, "PRAGMA main.table_info(\"%w\")", t);
    while (pq && sqlite3_step(pq) == SQLITE_ROW) {
        const char *c = (const char *)sqlite3_column_text(pq, 1);
        if (!c || !rep_has_field(B, t, c)) continue;
        cn = realloc(cn, sizeof(char *) * (size_t)(nc + 1));
        cn[nc++] = strdup(c);
    }
    sqlite3_finalize(pq);
    int ig = -1, il = -1, igen = -1;
    int *isgen = calloc((size_t)(nc + 1), sizeof(int));
    jbuf cl = { 0 };
    for (int i = 0; i < nc; i++) {
        char *q = sqlite3_mprintf("\"%w\"", cn[i]);
        jb_f(&cl, "%s%s", i ? ", " : "", q);
        sqlite3_free(q);
        if (!strcasecmp(cn[i], key)) ig = i;
        else if (!strcasecmp(cn[i], "s_Lineage")) il = i;
        else if (!strcasecmp(cn[i], "s_Generation")) igen = i;
        else if (!strncasecmp(cn[i], "Gen_", 4)) isgen[i] = 1;
    }
    if (ig >= 0 && il >= 0 && igen >= 0) {
        jbuf sel = { 0 };
        jb_f(&sel, "SELECT rowid, %s FROM main.\"%s\" WHERE s_Generation > %d", cl.p, t, x->hw);
        if (filter && *filter) jb_f(&sel, " AND (%s)", filter);
        jb_s(&sel, " ORDER BY s_Generation, rowid");
        sqlite3_stmt *rs = 0;
        if (sqlite3_prepare_v2(A, sel.p, -1, &rs, 0) != SQLITE_OK) rs = 0;
        jb_free(&sel);
        jbuf ins = { 0 }, upd = { 0 };
        jb_f(&ins, "INSERT INTO main.\"%s\" (%s) VALUES (", t, cl.p);
        jb_f(&upd, "UPDATE main.\"%s\" SET ", t);
        for (int i = 0; i < nc; i++) {
            jb_f(&ins, "%s?%d", i ? ", " : "", i + 1);
            char *q = sqlite3_mprintf("\"%w\"", cn[i]);
            jb_f(&upd, "%s%s = ?%d", i ? ", " : "", q, i + 1);
            sqlite3_free(q);
        }
        jb_s(&ins, ")");
        jb_f(&upd, " WHERE rowid = ?%d", nc + 1);
        while (rs && sqlite3_step(rs) == SQLITE_ROW) {
            int gb = rep3_gb(e, sqlite3_column_int(rs, igen + 1));
            if (!gb) continue;                  /* (a generation b has: not sent) */
            const char *guid = (const char *)sqlite3_column_text(rs, ig + 1);
            if (!guid) continue;
            if (!tt->sys) x->sent++;
            sqlite3_int64 arow = sqlite3_column_int64(rs, 0);
            rlin la, lb;
            lin_parse(sqlite3_column_blob(rs, il + 1), sqlite3_column_bytes(rs, il + 1), &la);
            sqlite3_stmt *fb = rep_q(B, "SELECT rowid, %s FROM main.\"%w\" WHERE \"%w\" = %Q", cl.p, t, key, guid);
            if (!fb || sqlite3_step(fb) != SQLITE_ROW) {
                sqlite3_finalize(fb);
                if (rep_int(B, 0, "SELECT 1 FROM main.MSysTombstone WHERE s_GUID = %Q", guid) == 1) continue;   /* (deleted there) */
                sqlite3_stmt *wi = 0;
                sqlite3_prepare_v2(B, ins.p, -1, &wi, 0);
                for (int i = 0; wi && i < nc; i++) {
                    if (i == igen || (isgen[i] && sqlite3_column_type(rs, i + 1) != SQLITE_NULL)) sqlite3_bind_int(wi, i + 1, gb);
                    else sqlite3_bind_value(wi, i + 1, sqlite3_column_value(rs, i + 1));
                }
                rep_quiet++;
                if (wi && sqlite3_step(wi) == SQLITE_DONE) { if (!tt->sys) x->ins++; } else { x->errs++; rep_log("insert into %s: %s", t, sqlite3_errmsg(B)); }
                rep_quiet--;
                sqlite3_finalize(wi);
                continue;
            }
            sqlite3_int64 brow = sqlite3_column_int64(fb, 0);
            lin_parse(sqlite3_column_blob(fb, il + 1), sqlite3_column_bytes(fb, il + 1), &lb);
            int conflict = 0;
            if (lin_dom(&lb, &la)) { sqlite3_finalize(fb); continue; }        /* b has it */
            if (!lin_dom(&la, &lb)) {                                         /* both changed it */
                if (!rep3_wins(e, &la, &lb)) { sqlite3_finalize(fb); continue; }   /* b's stays (its own goes back later) */
                conflict = 1;
                if (!tt->sys) rep3_conflict(e, t, tt->guid, B, brow);
            }
            /* (the row and its lineage as they came: the loser's change is not in it - VB6 oracle p5t) */
            sqlite3_stmt *wu = 0;
            sqlite3_prepare_v2(B, upd.p, -1, &wu, 0);
            for (int i = 0; wu && i < nc; i++) {
                if (i == igen) sqlite3_bind_int(wu, i + 1, gb);
                else if (isgen[i]) {
                    /* (the field changed since what b had of a, or the row won a conflict: b's generation) */
                    if (sqlite3_column_type(rs, i + 1) == SQLITE_NULL) sqlite3_bind_null(wu, i + 1);
                    else if (conflict || sqlite3_column_int(rs, i + 1) > e->recv) sqlite3_bind_int(wu, i + 1, gb);
                    else sqlite3_bind_value(wu, i + 1, sqlite3_column_value(fb, i + 1));
                } else sqlite3_bind_value(wu, i + 1, sqlite3_column_value(rs, i + 1));
            }
            if (wu) sqlite3_bind_int64(wu, nc + 1, brow);
            rep_quiet++;
            if (wu && sqlite3_step(wu) == SQLITE_DONE) { if (!tt->sys) x->upd++; } else x->errs++;
            rep_quiet--;
            sqlite3_finalize(wu);
            sqlite3_finalize(fb);
            (void)arow;
        }
        sqlite3_finalize(rs);
        jb_free(&ins); jb_free(&upd);
    }
    jb_free(&cl);
    for (int i = 0; i < nc; i++) free(cn[i]);
    free(cn); free(isgen);
}

static void rep_send_tombstones3(repex3 *e)
{
    repex *x = &e->x;
    sqlite3 *A = x->a->db, *B = x->b->db;
    reptab *bt;
    int nbt = rep_tables(B, &bt, 1);
    sqlite3_stmt *ts = rep_q(A, "SELECT TableGuid, s_GUID, Version, Reason, s_Generation FROM main.MSysTombstone WHERE s_Generation > %d", x->hw);
    while (ts && sqlite3_step(ts) == SQLITE_ROW) {
        int gb = rep3_gb(e, sqlite3_column_int(ts, 4));
        if (!gb) continue;
        char tg[40];
        rep_guid_norm((const char *)sqlite3_column_text(ts, 0), tg);
        const char *guid = (const char *)sqlite3_column_text(ts, 1);
        if (!guid) continue;
        x->tomb++;
        if (rep_int(B, 0, "SELECT 1 FROM main.MSysTombstone WHERE s_GUID = %Q", guid) == 1) continue;
        const char *tn = 0;
        for (int i = 0; i < nbt; i++) if (!strcasecmp(bt[i].guid, tg)) tn = bt[i].name;
        if (tn) {
            rep_quiet++;
            if (rep_x(B, "DELETE FROM main.\"%w\" WHERE s_GUID = %Q", tn, guid) == SQLITE_OK && sqlite3_changes(B)) x->del++;
            rep_quiet--;
        }
        sqlite3_stmt *w = rep_q(B, "INSERT INTO main.MSysTombstone (TableGuid, s_GUID, s_Generation, Version, Reason) VALUES (%Q, %Q, %d, ?1, ?2)", tg, guid, gb);
        if (w) {
            sqlite3_bind_value(w, 1, sqlite3_column_value(ts, 2));
            sqlite3_bind_value(w, 2, sqlite3_column_value(ts, 3));
            rep_quiet++;
            sqlite3_step(w);
            rep_quiet--;
        }
        sqlite3_finalize(w);
    }
    sqlite3_finalize(ts);
    rep_tables_free(bt, nbt);
}

/* one direction: a's generations after the last it sent b (those not from b) each made one of b's, then the rows */
static void rep_direction3(repex3 *e)
{
    repex *x = &e->x;
    sqlite3 *A = x->a->db, *B = x->b->db;
    x->hw = (int)rep_int(A, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->bi->id);
    e->recv = (int)rep_int(B, 0, "SELECT IRecGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->ai->id);
    x->ga = (int)rep_int(A, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    sqlite3_stmt *gs = rep_q(A, "SELECT s_Generation, GuidLocal, GuidSrc FROM main.MSysGenHistory WHERE s_Generation > %d ORDER BY s_Generation", x->hw);
    char now[24];
    rep_now(now);
    while (gs && sqlite3_step(gs) == SQLITE_ROW) {
        int g = sqlite3_column_int(gs, 0);
        char gl[40], gsrc[40];
        rep_guid_norm((const char *)sqlite3_column_text(gs, 1), gl);
        rep_guid_norm((const char *)sqlite3_column_text(gs, 2), gsrc);
        if (rep_int(B, 0, "SELECT 1 FROM main.MSysGenHistory WHERE GuidLocal = %Q OR GuidSrc = %Q OR GuidLocal = %Q", gsrc, gl, gl) == 1) continue;
        int gb = (int)rep_int(B, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory") + 1;
        char gnew[40];
        rep_guid_new(gnew);
        unsigned char nb[8];
        rep_nick_bytes(x->ai->nick, nb); rep_nick_bytes(x->bi->nick, nb + 4);
        rep_gen_rows(B, gb, gnew, gl, nb, 8, x->bi->nick);
        rep_x(B, "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (%d, %Q, %d, %Q)", g, gl, x->ai->nick, now);
        e->map = realloc(e->map, sizeof *e->map * (size_t)(e->nmap + 1));
        e->map[e->nmap].ga = g; e->map[e->nmap].gb = gb;
        e->nmap++;
        e->last = gb;
        x->gb = gb;
        snprintf(x->gbguid, sizeof x->gbguid, "%s", gnew);
    }
    sqlite3_finalize(gs);
    reptab *tt;
    int n = rep_tables(A, &tt, 1);
    for (int i = 0; i < n; i++) {
        char *flt = x->bi->partial ? rep_filter_sql(B, tt[i].guid) : 0;
        if (x->bi->partial && !tt[i].sys && !flt) continue;
        rep_send_table3(e, &tt[i], flt);
        free(flt);
    }
    rep_tables_free(tt, n);
    rep_send_tombstones3(e);
    if (x->ga > x->hw) rep_gen_addnick(A, x->hw, x->ga, x->bi->nick);
    char *gag = rep_gen_guid(A, x->ga);
    char gagn[40];
    rep_guid_norm(gag, gagn);
    free(gag);
    rep_x(A, "UPDATE main.MSysReplicas SET ISentGen = %d, ISentGuid = %Q, LastExchange = %Q WHERE ReplicaId = %Q", x->ga, gagn, now, x->bi->id);
    rep_x(B, "UPDATE main.MSysReplicas SET IRecGen = %d, IRecGuid = %Q, LastExchange = %Q WHERE ReplicaId = %Q", x->ga, gagn, now, x->ai->id);
    /* (b's generations made of a's: b has nothing more of its own for a) */
    int bs = (int)rep_int(B, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->ai->id);
    int bmax = (int)rep_int(B, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    if (e->nmap && rep_int(B, 0, "SELECT COUNT(*) FROM main.MSysGenHistory WHERE s_Generation > %d AND GuidLocal = GuidSrc", bs) == 0) {
        char *bg = rep_gen_guid(B, bmax);
        char bgn[40];
        rep_guid_norm(bg, bgn);
        free(bg);
        rep_x(B, "UPDATE main.MSysReplicas SET ISentGen = %d, ISentGuid = %Q WHERE ReplicaId = %Q", bmax, bgn, x->ai->id);
    }
}

/* Synchronize of two replicas of Jet 3.5 (both open): the initiator's changes first */
static void rep_exchange3(ddb *d, repinfo *rip, ddb *p, repinfo *pip, int type, const char *transp)
{
    repinfo ri = *rip, pi = *pip;
    rep_register(d->db); rep_register(p->db);
    char xid[40], start[24];
    rep_guid_new(xid);
    rep_now(start);
    int sch_p = 0, sch_d = 0;
    if (type == 1 || type == 4) sch_p = rep_sch_exchange(d, p, &ri, &pi);
    if (type == 2 || type == 4) sch_d = rep_sch_exchange(p, d, &pi, &ri);
    rep_levels(d->db); rep_levels(p->db);
    rep_merge_replicas(d->db, p->db);
    rep_merge_replicas(p->db, d->db);
    repex3 e1, e2;
    memset(&e1, 0, sizeof e1); memset(&e2, 0, sizeof e2);
    e1.init = e2.init = d;
    int ga = rep_close_gen(d->db, &ri);
    if (type == 1 || type == 4) {
        e1.x.a = d; e1.x.b = p; e1.x.ai = &ri; e1.x.bi = &pi;
        rep_direction3(&e1);
    }
    int gp = rep_close_gen(p->db, &pi);
    if (type == 2 || type == 4) {
        e2.x.a = p; e2.x.b = d; e2.x.ai = &pi; e2.x.bi = &ri;
        rep_direction3(&e2);
    }
    (void)ga; (void)gp;
    char *rta = rep_text(p->db, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", pi.id);
    char *lta = rep_text(d->db, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", ri.id);
    int sd = (int)rep_int(d->db, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", pi.id);
    int sp = (int)rep_int(p->db, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", ri.id);
    rep_log_exchange(d, xid, pi.nick, rta, 1, type, start, &e2.x, sd, sch_p, sch_d, transp, &e1.x);
    rep_log_exchange(p, xid, ri.nick, lta, 0, type, start, &e1.x, sp, sch_d, sch_p, transp, &e2.x);
    free(rta); free(lta);
    free(e1.map); free(e2.map);
    if (d->tds) d->tds->loaded = 0;
    if (p->tds) p->tds->loaded = 0;
}
