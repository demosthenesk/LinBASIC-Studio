/* daorepsch.inc - the design changes of a replica set (Phase 53), included by daorep.inc. The Design Master writes each
 * change of the design of its replicated tables in MSysSchChange, as Jet 4 writes it (VB6 oracle VB-TESTS/DEV-53 p1, p2;
 * tools/p53/schdump.py): a row per step, numbered by SchemaVersion, with a Type and its arguments in Text1..3 (UTF-16),
 * Memo1..2 and Bin1..3. An exchange sends the rows the other replica has not (SchemaVersion after its own), and the other
 * makes the same steps in the same order, so a Jet replica takes the changes of a LinBASIC Design Master and the other
 * way round. The types:
 *    1 CreateTable (name, the table's GUID)      2 DropTable          3 RenameTable (old, new)
 *    4 AddColumn (table, column, JET_COLUMNDEF)  5 ColumnProp (PresentationOrder)   6 DropColumn   7 RenameColumn
 *    8 CreateIndex (table, index, "+a\0-b\0\0", flags 1 unique 2 primary 4 required 8 ignore nulls)
 *    9 IndexProp   10 DropIndex   12 SetProp ("Tables", object, field, name, value, type, flags)
 *   18 Owner  19 ACE (the permissions of a table)   20 CreateRelation (name, table, referenced table, fields, attrs)
 * A table becomes replicated by its Replicable property ("T") in the Design Master: Jet writes it whole (CreateTable,
 * its columns, properties, indexes and permissions); "F" makes it local there and drops it in the replicas.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

int dao_rep_replaying;                          /* the steps of another replica made here: not written again */

/* ---------------------------------------------------------------- bytes */
typedef struct sbuf { unsigned char *p; int n; } sbuf;
static void sb_put(sbuf *b, const void *v, int n)
{
    b->p = realloc(b->p, (size_t)(b->n + n + 1));
    if (n) memcpy(b->p + b->n, v, (size_t)n);
    b->n += n;
}
static void sb_u8(sbuf *b, unsigned v) { unsigned char c = (unsigned char)v; sb_put(b, &c, 1); }
static void sb_u16(sbuf *b, unsigned v) { unsigned char c[2] = { (unsigned char)v, (unsigned char)(v >> 8) }; sb_put(b, c, 2); }
static void sb_u32(sbuf *b, uint32_t v) { unsigned char c[4]; put32(c, v); sb_put(b, c, 4); }
static void sb_w(sbuf *b, const char *s)        /* UTF-16LE, no end (Jet 3.5: the bytes of the text) */
{
    if (rep_v3) { sb_put(b, s ? s : "", s ? (int)strlen(s) : 0); return; }
    uint16_t *w = 0;
    int n = jet_utf8_to_utf16(s ? s : "", &w);
    for (int i = 0; i < n; i++) sb_u16(b, w[i]);
    free(w);
    if (!b->p) sb_put(b, "", 0);
}
static void sb_z(sbuf *b) { if (rep_v3) sb_u8(b, 0); else sb_u16(b, 0); }   /* the end of a text */
static void sb_wz(sbuf *b, const char *s) { sb_w(b, s); sb_z(b); }
static void sb_free(sbuf *b) { free(b->p); b->p = 0; b->n = 0; }
static sbuf sbw(const char *s) { sbuf b = { 0, 0 }; sb_w(&b, s); return b; }
static sbuf sb32(uint32_t v) { sbuf b = { 0, 0 }; sb_u32(&b, v); return b; }

static char *rep_w2u(const unsigned char *p, int n)    /* UTF-16LE (to its first 0) -> UTF-8, malloc */
{
    if (rep_v3) {                               /* (Jet 3.5: the bytes, to the first 0) */
        int k = 0;
        while (k < n && p[k]) k++;
        char *r = malloc((size_t)k + 1);
        memcpy(r, p, (size_t)k);
        r[k] = 0;
        return r;
    }
    int k = n / 2, m = 0;
    uint16_t *w = malloc((size_t)(k + 1) * 2);
    for (int i = 0; i < k; i++) {
        uint16_t c = (uint16_t)(p[2 * i] | p[2 * i + 1] << 8);
        if (!c) break;
        w[m++] = c;
    }
    char *s = jet_utf16_to_utf8(w, m);
    free(w);
    return s ? s : strdup("");
}
static uint32_t rep_le(const unsigned char *p, int n)  /* a number of up to 4 bytes */
{
    uint32_t v = 0;
    for (int i = n < 4 ? n - 1 : 3; i >= 0; i--) v = v << 8 | p[i];
    return v;
}
/* "+a\0-b\0\0" (UTF-16): the names, each with its sign, in out[] (malloc) */
static int rep_wlist(const unsigned char *p, int n, char **out, int cap)
{
    int k = 0, i = 0;
    if (rep_v3) {                               /* (Jet 3.5: "+a\0-b\0\0" in bytes) */
        while (i < n && k < cap && p[i]) {
            int j = i;
            while (j < n && p[j]) j++;
            out[k++] = rep_w2u(p + i, j - i);
            i = j + 1;
        }
        return k;
    }
    while (i + 1 < n && k < cap) {
        int j = i;
        while (j + 1 < n && (p[j] | p[j + 1])) j += 2;
        if (j == i) break;
        out[k++] = rep_w2u(p + i, j - i);
        i = j + 2;
    }
    return k;
}

/* ---------------------------------------------------------------- the log */
static int rep_sch_max(sqlite3 *s)
{
    return rhas_table(s, "MSysSchChange") ? (int)rep_int(s, 0, "SELECT MAX(SchemaVersion) FROM main.MSysSchChange") : 0;
}
static void rep_sch_row(ddb *d, const repinfo *ri, int type, sbuf *t1, sbuf *t2, sbuf *t3, sbuf *m1, sbuf *m2, sbuf *b1, sbuf *b2, sbuf *b3)
{
    sqlite3 *s = d->db;
    int v = rep_sch_max(s) + 1;
    char g[40];
    rep_guid_new(g);
    sqlite3_stmt *st = rep_q(s, "INSERT INTO main.MSysSchChange (SchemaVersion, SchemaGuid, Type, Text1, Text2, Text3, Memo1, Memo2, Bin1, "
                             "Bin2, Bin3) VALUES (%d, %Q, %d, ?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)", v, g, type);
    sbuf *a[8] = { t1, t2, t3, m1, m2, b1, b2, b3 };
    for (int i = 0; st && i < 8; i++) {
        if (a[i]) sqlite3_bind_blob(st, i + 1, a[i]->p ? (const void *)a[i]->p : (const void *)"", a[i]->n, SQLITE_TRANSIENT);
        else sqlite3_bind_null(st, i + 1);
    }
    if (st) { sqlite3_step(st); sqlite3_finalize(st); }
    rep_x(s, "UPDATE main.MSysReplicas SET SchemaVersion = %d, SchemaGuid = %Q WHERE ReplicaId = %Q", v, g, ri->id);
    for (int i = 0; i < 8; i++) if (a[i]) sb_free(a[i]);
}

/* a field of a table (MSysLB_Fields) */
typedef struct repfld { int type, size, attrs, ord, misc; } repfld;
static int rep_fld(sqlite3 *s, const char *t, const char *f, repfld *o)
{
    sqlite3_stmt *st = rep_q(s, "SELECT type, size, attrs, ord, IFNULL(misc, 0) FROM main.MSysLB_Fields WHERE tbl = %Q AND name = %Q", t, f);
    int r = st && sqlite3_step(st) == SQLITE_ROW;
    if (r) { o->type = sqlite3_column_int(st, 0); o->size = sqlite3_column_int(st, 1); o->attrs = sqlite3_column_int(st, 2);
             o->ord = sqlite3_column_int(st, 3); o->misc = sqlite3_column_int(st, 4); }
    sqlite3_finalize(st);
    return r;
}
static int rep_jet_cb(int type, int size)       /* the bytes of a column of the type (cbMax) */
{
    switch (type) {
    case dbBoolean: case dbByte: return 1;
    case dbInteger: return 2;
    case dbLong: case dbSingle: return 4;
    case dbCurrency: case dbDouble: case dbDate: return 8;
    case dbGUID: return 16;
    case dbDecimal: return 17;
    case dbText: return (size ? size : 255) * (rep_v3 ? 1 : 2);
    case dbBinary: return size ? size : 255;
    default: return 0;
    }
}
/* JET_COLUMNDEF: cbStruct 24, columnid (its number, the type in the high byte), coltyp, the LCID, cbMax, grbit (1 fixed,
 * 0x2000 a system field, 0x200000 of replication, 0x800 a GUID Jet fills, 0x80000 a field of ALTER TABLE) */
static int rep_v3_collate;                      /* Jet 3.5: wCollate of the columns of a table's script (0x100) */
static void rep_coldef(sbuf *b, int colid, int type, int size, int fixed, uint32_t grx, int lcid, int cb)
{
    int jt = type == dbDecimal ? 16 : type;
    if (rep_v3) {                               /* (Jet 3.5: a JET_COLUMNDEF of 28 bytes, VB6 oracle DEV-53 p5) */
        sb_u32(b, 28);
        sb_u16(b, (unsigned)colid); sb_u8(b, 0); sb_u8(b, (unsigned)jt);
        sb_u32(b, (uint32_t)jt);
        sb_u16(b, 0); sb_u16(b, 0x409); sb_u16(b, 1252); sb_u16(b, (unsigned)rep_v3_collate);
        sb_u32(b, (uint32_t)(cb >= 0 ? cb : rep_jet_cb(type, size)));
        sb_u32(b, (fixed ? 1u : 0u) | (grx & ~0x280000u));
        return;
    }
    sb_u32(b, 24);
    sb_u16(b, (unsigned)colid); sb_u8(b, 0); sb_u8(b, (unsigned)jt);
    sb_u32(b, (uint32_t)jt);
    sb_u16(b, (unsigned)lcid); sb_u16(b, 0);
    sb_u32(b, (uint32_t)(cb >= 0 ? cb : rep_jet_cb(type, size)));
    sb_u32(b, (fixed ? 1u : 0u) | grx);
}
static void rep_sch_setprop(ddb *d, const repinfo *ri, const char *t, const char *sub, const char *name, sbuf val, int type, int flags)
{
    sbuf t1 = sbw("Tables"), t2 = sbw(t), t3 = sbw(sub), m1 = { 0, 0 }, b1 = sb32((uint32_t)type), b2 = sb32((uint32_t)flags);
    sb_wz(&m1, name);
    rep_sch_row(d, ri, 12, &t1, &t2, sub ? &t3 : 0, &m1, &val, &b1, &b2, 0);
    if (!sub) sb_free(&t3);
}
static void rep_sch_colprop(ddb *d, const repinfo *ri, const char *t, const char *c, int ord)
{
    sbuf t1 = sbw(t), t2 = sbw(c), t3 = sbw("PresentationOrder"), m1 = { 0, 0 };
    sb_u16(&m1, (unsigned)ord);
    rep_sch_row(d, ri, 5, &t1, &t2, &t3, &m1, 0, 0, 0, 0);
}
/* the fields of an index ("+a;-b") as Jet's list */
static void rep_ixlist(sbuf *b, const char *fields)
{
    char *cp = strdup(fields ? fields : ""), *save = 0;
    for (char *p = strtok_r(cp, ";", &save); p; p = strtok_r(0, ";", &save)) {
        char one[300];
        snprintf(one, sizeof one, "%s%s", (*p == '+' || *p == '-') ? "" : "+", p);
        sb_wz(b, one);
    }
    sb_z(b);
    free(cp);
}

/* the logging of a change: the database is the Design Master, the table is replicated */
static int rep_is_reptable(sqlite3 *s, const char *t)
{
    return t && rhas_table(s, "MSysTableGuids") && rep_int(s, 0, "SELECT 1 FROM main.MSysTableGuids WHERE TableName = %Q", t) == 1;
}
static int rep_colpos_next(sqlite3 *s, const char *t)
{
    return (int)rep_int(s, 0, "SELECT CAST(value AS INT) FROM main.MSysLB_Properties WHERE kind = 'T' AND obj = %Q AND sub = '' "
                              "AND name = 'ColLinPositionsUsed'", t);
}
static void rep_colpos_take(sqlite3 *s, const char *t, const char *c)
{
    int used = rep_colpos_next(s, t);
    rep_prop_long(s, 'T', t, 1, c, "ColLinPosition", 0x80, used);
    rep_prop_long(s, 'T', t, 0, "", "ColLinPositionsUsed", 0, used + 1);
}

/* the generation field of a Memo / OLE Object field (Gen_<field>), as Jet adds it */
static void rep_gen_field(ddb *d, const repinfo *ri, const char *t, const char *c, int logit)
{
    sqlite3 *s = d->db;
    char gn[300];
    snprintf(gn, sizeof gn, "Gen_%s", c);
    if (rep_has_field(s, t, gn)) return;
    dao_rep_internal++;
    dfld *f = field_new(FK_TABLE, 0, gn, dbLong, 4);
    vb_i32 save = vb_errpend;
    if (schema_add_field(d, t, f) && !save) vb_err_clear_pending();
    vb_orelease((vbobj)f);
    dao_rep_internal--;
    rep_sysfield(s, t, gn, 0, 1);
    rep_prop_text(s, 'T', t, 1, c, "ColGeneration", 0x81, gn);
    if (logit) {
        sbuf t1 = sbw(t), t2 = sbw(gn), b1 = { 0, 0 };
        rep_coldef(&b1, 0, dbLong, 4, 0, 0x202000, 0x409, rep_v3 ? 4 : 0);
        rep_sch_row(d, ri, 4, &t1, &t2, 0, 0, 0, &b1, 0, 0);
        rep_sch_colprop(d, ri, t, gn, 255);
        rep_sch_setprop(d, ri, t, c, "ColGeneration", sbw(gn), 10, 0x81);
    }
}

/* ---------------------------------------------------------------- a table made replicated (Replicable "T") */
static const unsigned char REP_SID_ADMIN[8] = { 0x9d, 0x51, 0x8f, 0x8b, 0x8d, 0x0b, 0xfe, 0x62 };
static const unsigned char REP_SID_USERS[8] = { 0x97, 0x4e, 0x3c, 0x53, 0x5c, 0x66, 0x12, 0x3c };
/* the steps Jet writes for it: the table, its columns, properties, indexes, owner and permissions */
static void rep_sch_script(ddb *d, const repinfo *ri, const char *t, const char *guid)
{
    sqlite3 *s = d->db;
    unsigned char gb[16];
    rep_guid_bytes(guid, gb);
    {
        sbuf t1 = sbw(t), b1 = { 0, 0 }, b2 = sb32(0), b3 = sb32(1);
        sb_put(&b1, gb, 16);
        rep_sch_row(d, ri, 1, &t1, 0, 0, 0, 0, &b1, &b2, &b3);
    }
    /* the columns: the user's by OrdinalPosition, then the system fields by name; their numbers in the file: the user's,
     * s_Lineage, s_ColLineage, s_GUID, s_Generation, the Gen_ fields */
    int nuser = (int)rep_int(s, 0, "SELECT count(*) FROM main.MSysLB_Fields WHERE tbl = %Q AND (IFNULL(misc, 0) & %d) = 0", t, LB_FLD_JETSYS);
    sqlite3_stmt *st = rep_v3                   /* (Jet 3.5: by OrdinalPosition, the system fields 0, by name) */
        ? rep_q(s, "SELECT name, type, size, attrs, ord, IFNULL(misc, 0) & %d FROM main.MSysLB_Fields WHERE tbl = %Q ORDER BY ord, name COLLATE NOCASE",
                LB_FLD_JETSYS, t)
        : rep_q(s, "SELECT name, type, size, attrs, ord, IFNULL(misc, 0) & %d FROM main.MSysLB_Fields WHERE tbl = %Q "
                             "ORDER BY (IFNULL(misc, 0) & %d) <> 0, CASE WHEN (IFNULL(misc, 0) & %d) = 0 THEN ord END, name COLLATE NOCASE",
                          LB_FLD_JETSYS, t, LB_FLD_JETSYS, LB_FLD_JETSYS);
    rep_v3_collate = rep_v3 ? 0x100 : 0;
    int k = 0, ngen = 0;
    char **lv = 0; int nlv = 0;
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *nm = (const char *)sqlite3_column_text(st, 0);
        int ty = sqlite3_column_int(st, 1), sz = sqlite3_column_int(st, 2), at = sqlite3_column_int(st, 3), ord = sqlite3_column_int(st, 4);
        int sys = sqlite3_column_int(st, 5) != 0;
        int colid;
        if (!sys) colid = k++;
        else if (!strcasecmp(nm, "s_Lineage")) colid = nuser;
        else if (!strcasecmp(nm, "s_ColLineage")) colid = nuser + 1;
        else if (!strcasecmp(nm, "s_GUID")) colid = nuser + (rep_v3 ? 1 : 2);
        else if (!strcasecmp(nm, "s_Generation")) colid = nuser + (rep_v3 ? 2 : 3);
        else colid = nuser + (rep_v3 ? 3 : 4) + ngen++;
        sbuf t1 = sbw(t), t2 = sbw(nm), b1 = { 0, 0 }, b2 = { 0, 0 }, b3 = sb32(1);
        sb_u8(&b2, 0);
        rep_coldef(&b1, colid, ty, sz, (at & dbFixedField) != 0 && ty != dbText && ty != dbMemo && ty != dbBinary && ty != dbLongBinary,
                   sys ? (!strcasecmp(nm, "s_GUID") ? 0x202800u : 0x202000u) : 0, 0x409, -1);
        rep_sch_row(d, ri, 4, &t1, &t2, 0, 0, 0, &b1, &b2, &b3);
        rep_sch_colprop(d, ri, t, nm, ord);
        if (!sys && (ty == dbMemo || ty == dbLongBinary)) { lv = realloc(lv, sizeof(char *) * (size_t)(nlv + 1)); lv[nlv++] = strdup(nm); }
    }
    sqlite3_finalize(st);
    rep_v3_collate = 0;
    if (rep_v3) {                               /* (Jet 3.5: ColIsGuid, the default of s_GUID, the generation fields) */
        rep_sch_setprop(d, ri, t, 0, "ColIsGuid", sbw("s_GUID"), 10, 0x81);
        rep_sch_setprop(d, ri, t, "s_GUID", "DefaultValue", sbw("GenGUID()"), 10, 0x81);
        for (int i = 0; i < nlv; i++) {
            char gn[300];
            snprintf(gn, sizeof gn, "Gen_%s", lv[i]);
            rep_sch_setprop(d, ri, t, lv[i], "ColGeneration", sbw(gn), 10, 0x81);
            free(lv[i]);
        }
        free(lv);
        lv = 0; nlv = 0;
        goto indexes;
    }
    int used = rep_colpos_next(s, t);
    rep_sch_setprop(d, ri, t, 0, "ColIsGuid", sbw("s_GUID"), 10, 0x81);
    rep_sch_setprop(d, ri, t, 0, "ColLinPositionsUsed", sb32((uint32_t)used), 4, 0);
    rep_sch_setprop(d, ri, t, 0, "CColumnsMissing", sb32(0), 4, 0x80);
    { sbuf one = { 0, 0 }; sb_u8(&one, 1); rep_sch_setprop(d, ri, t, 0, "ColumnLevelTracking", one, 1, 0x80); }
    rep_sch_setprop(d, ri, t, "s_GUID", "DefaultValue", sbw("GenGUID()"), 10, 0x81);
    for (int i = 0; i < nlv; i++) {
        char gn[300];
        snprintf(gn, sizeof gn, "Gen_%s", lv[i]);
        rep_sch_setprop(d, ri, t, lv[i], "ColGeneration", sbw(gn), 10, 0x81);
        char *p = rep_user_prop(s, 'F', t, lv[i], "ColLinPosition");
        rep_sch_setprop(d, ri, t, lv[i], "ColLinPosition", sb32((uint32_t)(p ? atoi(p) : 0)), 4, 0x80);
        free(p);
    }
    st = rep_q(s, "SELECT name, type FROM main.MSysLB_Fields WHERE tbl = %Q AND (IFNULL(misc, 0) & %d) = 0 ORDER BY ord, rowid", t, LB_FLD_JETSYS);
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *nm = (const char *)sqlite3_column_text(st, 0);
        int ty = sqlite3_column_int(st, 1);
        if (ty == dbMemo || ty == dbLongBinary) continue;
        char *p = rep_user_prop(s, 'F', t, nm, "ColLinPosition");
        rep_sch_setprop(d, ri, t, nm, "ColLinPosition", sb32((uint32_t)(p ? atoi(p) : 0)), 4, 0x80);
        free(p);
    }
    sqlite3_finalize(st);
    for (int i = 0; i < nlv; i++) free(lv[i]);
    free(lv);
indexes:
    /* the indexes, by name */
    int rows = (int)rep_int(s, 0, "SELECT count(*) FROM main.\"%w\"", t);
    st = rep_q(s, "SELECT name, fields, isprimary, isunique, required, ignorenulls FROM main.MSysLB_Indexes WHERE tbl = %Q "
                  "AND IFNULL(isforeign, 0) = 0 ORDER BY name COLLATE NOCASE", t);
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *nm = (const char *)sqlite3_column_text(st, 0);
        int pk = sqlite3_column_int(st, 2);
        uint32_t fl = (sqlite3_column_int(st, 3) || pk ? 1u : 0u) | (pk ? 2u : 0u) | (sqlite3_column_int(st, 4) || pk ? 4u : 0u) |
                      (sqlite3_column_int(st, 5) ? 8u : 0u);
        sbuf t1 = sbw(t), t2 = sbw(nm), m1 = { 0, 0 }, b1 = sb32(fl), b3 = sb32(1);
        rep_ixlist(&m1, (const char *)sqlite3_column_text(st, 1));
        rep_sch_row(d, ri, 8, &t1, &t2, 0, &m1, 0, &b1, 0, &b3);
        sbuf u1 = sbw(t), u2 = sbw(nm), u3 = sbw("RmtInfoShort"), um = { 0, 0 };
        if (rows) { sb_u32(&um, pk ? 0 : 1); sb_u32(&um, 1); } else sb_u32(&um, 0);
        rep_sch_row(d, ri, 9, &u1, &u2, &u3, &um, 0, 0, 0, 0);
    }
    sqlite3_finalize(st);
    /* the owner and the permissions (admin, Users) */
    {
        sbuf t1 = sbw("Tables"), t2 = sbw(t), t3 = { 0, 0 }, b3 = sb32(2);
        sb_put(&t3, REP_SID_ADMIN, 8);
        rep_sch_row(d, ri, 18, &t1, &t2, &t3, 0, 0, 0, 0, &b3);
    }
    for (int i = 0; i < 2; i++) {
        sbuf t1 = sbw("Tables"), t2 = sbw(t), t3 = { 0, 0 }, b1 = sb32(i ? (rep_v3 ? 0x000FFFFFu : 0x000FFEFFu) : 0x000F00FEu), b2 = { 0, 0 }, b3 = sb32(2);
        sb_put(&t3, i ? REP_SID_USERS : REP_SID_ADMIN, 8);
        sb_u8(&b2, 0);
        rep_sch_row(d, ri, 19, &t1, &t2, &t3, 0, 0, &b1, &b2, &b3);
    }
}

/* Replicable of a TableDef set: "T" makes a table of the Design Master a replicated one (its rows a new change: the
 * generation 0), "F" a local one (its fields of replication but s_GUID dropped; the replicas drop the table). 1: done */
static int rep_table_replicable(ddb *d, const char *t, int on)
{
    sqlite3 *s = d->db;
    repinfo ri;
    rep_info(s, &ri);
    if (!ri.on || !ri.isdm) return 0;
    int is = rep_is_reptable(s, t);
    rep_register(s);
    if (on) {
        if (is) return 0;
        char g[40];
        rep_guid_new(g);
        if (rep_make_table(d, t, ri.nick, 0)) return -1;
        rep_x(s, "INSERT INTO main.MSysTableGuids (TableName, s_GUID) VALUES (%Q, %Q)", t, g);
        rep_sch_script(d, &ri, t, g);
    } else {
        if (!is) return 0;
        /* (an enforced relationship with a replicated table keeps it replicated: VB6 oracle DEV-53 i1) */
        if (rhas_table(s, "MSysLB_Relations") &&
            rep_int(s, 0, "SELECT 1 FROM main.MSysLB_Relations r WHERE (IFNULL(r.attrs, 0) & %d) = 0 AND ((r.tbl = %Q COLLATE NOCASE AND r.ftbl IN "
                          "(SELECT TableName FROM main.MSysTableGuids)) OR (r.ftbl = %Q COLLATE NOCASE AND r.tbl IN (SELECT TableName FROM "
                          "main.MSysTableGuids)))", dbRelationDontEnforce, t, t) == 1) {
            dao_raise(3453, "DAO.Property", "You cannot establish or maintain an enforced relationship between a replicated table and a local table.");
            return -1;
        }
        dao_rep_internal++;
        vb_i32 save = vb_errpend;
        char **gen = 0; int ng = 0;
        sqlite3_stmt *st = rep_q(s, "SELECT name FROM main.MSysLB_Fields WHERE tbl = %Q AND (IFNULL(misc, 0) & %d) <> 0 AND name <> 's_GUID' "
                                 "COLLATE NOCASE", t, LB_FLD_JETSYS);
        while (st && sqlite3_step(st) == SQLITE_ROW) { gen = realloc(gen, sizeof(char *) * (size_t)(ng + 1)); gen[ng++] = strdup((const char *)sqlite3_column_text(st, 0)); }
        sqlite3_finalize(st);
        schema_drop_index(d, t, "s_Generation");
        for (int i = 0; i < ng; i++) { schema_drop_field(d, t, gen[i]); free(gen[i]); }
        free(gen);
        if (!save) vb_err_clear_pending();
        dao_rep_internal--;
        rep_x(s, "DELETE FROM main.MSysTableGuids WHERE TableName = %Q", t);
        rep_x(s, "DELETE FROM main.MSysLB_RawProps WHERE kind = 'T' AND obj = %Q AND name IN ('ColLinPositionsUsed', 'CColumnsMissing', "
                 "'ColumnLevelTracking', 'ColLinPosition', 'ColGeneration')", t);
        rep_x(s, "DELETE FROM main.MSysLB_Properties WHERE obj = %Q AND name IN ('ColLinPositionsUsed', 'CColumnsMissing', "
                 "'ColumnLevelTracking', 'ColLinPosition', 'ColGeneration')", t);
        rep_prop_text(s, 'T', t, 0, "", "Replicable", 0x80, "F");
        rep_prop_bool(s, 'T', t, 0, "", "ReplicableBool", 0x80, 0);
        sbuf t1 = sbw(t), b1 = sb32(1);
        rep_sch_row(d, &ri, 2, &t1, 0, 0, 0, 0, &b1, 0, 0);
    }
    if (d->tds) d->tds->loaded = 0;
    d->jetbase = -1;
    rep_triggers(d);
    return 1;
}
/* db.Properties / td.Properties: Append of "Replicable" (daorep.inc rep_props_append) or its Value set */
static int rep_props_set(dprop *p)
{
    vbobj owner = p->owner ? vb_oid(p->owner) : 0;
    if (!owner || owner->cls != &vb_cls_dao_tabledef || !p->name || strcasecmp(p->name, "Replicable")) return 0;
    dtd *td = (dtd *)owner;
    if (!td->appended || !td->db) return 0;
    ddb *d = DB(td->db);
    if (!d || d->closed || !d->jetfile || !rhas_table(d->db, "MSysReplicas")) return 0;
    const char *v = vb_stoutf8(vb_v2s(p->value));
    if (vb_errpend) { vb_err_clear_pending(); return 0; }
    return rep_table_replicable(d, td->name, v[0] == 'T' || v[0] == 't');
}

/* ---------------------------------------------------------------- the events of daoschema.c */
static const char *rep_meta_prop(const char *col, int *type)
{
    if (!col) return 0;
    if (!strcmp(col, "defval")) { *type = 12; return "DefaultValue"; }
    if (!strcmp(col, "vrule")) { *type = 12; return "ValidationRule"; }
    if (!strcmp(col, "vtext")) { *type = 12; return "ValidationText"; }
    if (!strcmp(col, "required")) { *type = 1; return "Required"; }
    if (!strcmp(col, "allowzero")) { *type = 1; return "AllowZeroLength"; }
    return 0;
}
void dao_rep_schema(ddb *d, int ev, const char *table, const char *a, const char *b)
{
    if (dao_rep_internal || !d || !d->db || d->closed || !d->jetfile || d->odbc) return;
    sqlite3 *s = d->db;
    if (!rhas_table(s, "MSysReplicas")) return;
    repinfo ri;
    rep_info(s, &ri);
    if (!ri.on) return;
    rep_register(s);
    int reptab = rep_is_reptable(s, ev == REPS_RENTAB ? a : table);
    if (!reptab && ev != REPS_ADDREL) return;
    int logit = reptab && ri.isdm && !dao_rep_replaying;
    switch (ev) {
    case REPS_ADDCOL: {
        repfld f;
        if (!rep_fld(s, table, a, &f) || (f.misc & LB_FLD_JETSYS)) break;
        rep_colpos_take(s, table, a);
        if (logit) {
            int sql = b != 0;
            sbuf t1 = sbw(table), t2 = sbw(a), b1 = { 0, 0 };
            int lcid = sql || f.type == dbText || f.type == dbMemo ? 0x409 : 0;
            rep_coldef(&b1, 0, f.type, f.size, (f.attrs & dbFixedField) != 0 && f.type != dbText && f.type != dbBinary,
                       sql ? 0x80000u : 0, lcid, f.type == dbMemo && sql ? 4 : -1);
            rep_sch_row(d, &ri, 4, &t1, &t2, 0, 0, 0, &b1, 0, 0);
            if (sql && rep_v3) rep_sch_colprop(d, &ri, table, a, f.ord);   /* (Jet 3.5 writes its position after SQL too) */
            if (!sql) {
                rep_sch_colprop(d, &ri, table, a, f.ord);
                int req = (int)rep_int(s, 0, "SELECT required FROM main.MSysLB_Fields WHERE tbl = %Q AND name = %Q", table, a);
                sbuf v = { 0, 0 };
                sb_u8(&v, req ? 0xFF : 0);
                rep_sch_setprop(d, &ri, table, a, "Required", v, 1, 1);
            }
        }
        if ((f.type == dbMemo || f.type == dbLongBinary) && !dao_rep_replaying) rep_gen_field(d, &ri, table, a, logit);
        break;
    }
    case REPS_DROPCOL:
        rep_x(s, "DELETE FROM main.MSysLB_RawProps WHERE kind = 'T' AND obj = %Q AND bkind = 1 AND sub = %Q", table, a);
        if (logit) { sbuf t1 = sbw(table), t2 = sbw(a), b1 = sb32(0); rep_sch_row(d, &ri, 6, &t1, &t2, 0, 0, 0, &b1, 0, 0); }
        break;
    case REPS_ADDIDX: {
        sqlite3_stmt *st = rep_q(s, "SELECT fields, isprimary, isunique, required, ignorenulls, IFNULL(isforeign, 0) FROM main.MSysLB_Indexes "
                                    "WHERE tbl = %Q AND name = %Q", table, a);
        if (logit && st && sqlite3_step(st) == SQLITE_ROW && !sqlite3_column_int(st, 5)) {
            int pk = sqlite3_column_int(st, 1);
            uint32_t fl = (sqlite3_column_int(st, 2) || pk ? 1u : 0u) | (pk ? 2u : 0u) | (sqlite3_column_int(st, 3) || pk ? 4u : 0u) |
                          (sqlite3_column_int(st, 4) ? 8u : 0u);
            sbuf t1 = sbw(table), t2 = sbw(a), m1 = { 0, 0 }, b1 = sb32(fl), b2 = sb32(b ? 0 : 0x32);
            rep_ixlist(&m1, (const char *)sqlite3_column_text(st, 0));
            rep_sch_row(d, &ri, 8, &t1, &t2, 0, &m1, 0, &b1, &b2, 0);
        }
        sqlite3_finalize(st);
        break;
    }
    case REPS_DROPIDX:
        if (logit) { sbuf t1 = sbw(table), t2 = sbw(a); rep_sch_row(d, &ri, 10, &t1, &t2, 0, 0, 0, 0, 0, 0); }
        break;
    case REPS_DROPTAB:
        if (logit) { sbuf t1 = sbw(table), b1 = sb32(1); rep_sch_row(d, &ri, 2, &t1, 0, 0, 0, 0, &b1, 0, 0); }
        rep_x(s, "DELETE FROM main.MSysTableGuids WHERE TableName = %Q", table);
        rep_x(s, "DELETE FROM main.MSysLB_RawProps WHERE kind = 'T' AND obj = %Q", table);
        break;
    case REPS_RENCOL:
        rep_x(s, "UPDATE main.MSysLB_RawProps SET sub = %Q WHERE kind = 'T' AND obj = %Q AND sub = %Q", b, table, a);
        if (logit) { sbuf t1 = sbw(table), t2 = sbw(a), t3 = sbw(b); rep_sch_row(d, &ri, 7, &t1, &t2, &t3, 0, 0, 0, 0, 0); }
        break;
    case REPS_RENTAB:                           /* (table: the new name, a: the old) */
        rep_x(s, "UPDATE main.MSysTableGuids SET TableName = %Q WHERE TableName = %Q", table, a);
        if (logit) { sbuf t1 = sbw(a), t2 = sbw(table), b1 = sb32(1); rep_sch_row(d, &ri, 3, &t1, &t2, 0, 0, 0, &b1, 0, 0); }
        break;
    case REPS_SETMETA: {
        int type = 0;
        const char *pn = rep_meta_prop(b, &type);
        if (!logit || !pn) break;
        sbuf v = { 0, 0 };
        if (type == 1) {
            int iv = a ? (int)rep_int(s, 0, "SELECT \"%w\" FROM main.MSysLB_Fields WHERE tbl = %Q AND name = %Q", b, table, a) : 0;
            sb_u8(&v, iv ? 0xFF : 0);
        } else {
            char *tx = a ? rep_text(s, "SELECT \"%w\" FROM main.MSysLB_Fields WHERE tbl = %Q AND name = %Q", b, table, a)
                         : rep_text(s, "SELECT \"%w\" FROM main.MSysLB_Tables WHERE name = %Q", b, table);
            if (tx) { size_t l = strlen(tx); if (l >= 2 && !memcmp(tx + l - 2, JET_NUL, 2)) tx[l - 2] = 0; }
            sb_w(&v, tx ? tx : "");
            if (strcmp(b, "defval")) sb_z(&v);          /* (ValidationRule / Text with their 0, DefaultValue without) */
            free(tx);
        }
        rep_sch_setprop(d, &ri, table, a, pn, v, type, 1);
        break;
    }
    case REPS_ADDREL: {                         /* (table: the foreign table, a: the relation, b: the referenced table) */
        if (!(reptab && rep_is_reptable(s, b) && ri.isdm && !dao_rep_replaying)) break;
        char *fl = rep_text(s, "SELECT fields FROM main.MSysLB_Relations WHERE name = %Q", a);
        int attrs = (int)rep_int(s, 0, "SELECT attrs FROM main.MSysLB_Relations WHERE name = %Q", a);
        sbuf t1 = sbw(a), t2 = sbw(table), t3 = sbw(b), m1 = { 0, 0 }, m2 = { 0, 0 }, b1 = sb32((uint32_t)attrs);
        char *cp = strdup(fl ? fl : ""), *save = 0;
        for (char *p = strtok_r(cp, ";", &save); p; p = strtok_r(0, ";", &save)) {
            char *eq = strchr(p, '=');
            if (eq) *eq++ = 0; else eq = p;
            sb_wz(&m1, eq);
            sb_wz(&m2, p);
        }
        sb_z(&m1); sb_z(&m2);
        free(cp); free(fl);
        rep_sch_row(d, &ri, 20, &t1, &t2, &t3, &m1, &m2, &b1, 0, 0);
        {   /* its owner and permissions (admin, Users), as Jet writes them */
            sbuf o1 = sbw("Relationships"), o2 = sbw(a), o3 = { 0, 0 }, o4 = sb32(2);
            sb_put(&o3, REP_SID_ADMIN, 8);
            rep_sch_row(d, &ri, 18, &o1, &o2, &o3, 0, 0, 0, 0, &o4);
            for (int i = 0; i < 2; i++) {
                sbuf c1 = sbw("Relationships"), c2 = sbw(a), c3 = { 0, 0 }, cb1 = sb32(i ? 0x000FFFFFu : 0x000F00FEu), cb2 = { 0, 0 }, cb3 = sb32(2);
                sb_put(&c3, i ? REP_SID_USERS : REP_SID_ADMIN, 8);
                sb_u8(&cb2, 0);
                rep_sch_row(d, &ri, 19, &c1, &c2, &c3, 0, 0, &cb1, &cb2, &cb3);
            }
        }
        break;
    }
    case REPS_ALTERCOL: {
        /* Jet: a new field, the values copied (a change of each row), the old one dropped, the new one renamed */
        repfld f;
        if (!rep_fld(s, table, a, &f)) break;
        int pos = rep_colpos_next(s, table);
        rep_colpos_take(s, table, a);
        if (!ri.isdm || dao_rep_replaying) break;
        rep_quiet++;
        int ncols = rep_colpos_next(s, table);
        long long mask = pos < 62 ? 1LL << pos : 0;
        rep_x(s, "UPDATE main.\"%w\" SET s_Generation = 0, s_Lineage = lb_rep_bump(s_Lineage, %d), "
                 "s_ColLineage = lb_rep_colset(s_ColLineage, lb_rep_bump(s_Lineage, %d), %lld, %d)", table, ri.nick, ri.nick, mask, ncols);
        rep_quiet--;
        if (logit) {
            char tmp[40];
            unsigned char r4[4];
            rep_rand(r4, 4);
            snprintf(tmp, sizeof tmp, "TmpCol_%02X%02X%02X%02X", r4[0], r4[1], r4[2], r4[3]);
            sbuf t1 = sbw(table), t2 = sbw(tmp), b1 = { 0, 0 };
            rep_coldef(&b1, 0, f.type, f.size, 0, f.type == dbText || f.type == dbBinary || f.type == dbMemo ? 0x20u : 1u, 0x409, -1);
            rep_sch_row(d, &ri, 4, &t1, &t2, 0, 0, 0, &b1, 0, 0);
            rep_sch_colprop(d, &ri, table, tmp, f.ord);
            /* (the indexes of the field: dropped before it and made again after, as Jet writes them) */
            char *ixn[32], *ixf[32]; uint32_t ixfl[32]; int nix = 0;
            sqlite3_stmt *st = rep_q(s, "SELECT name, fields, isprimary, isunique, required, ignorenulls FROM main.MSysLB_Indexes WHERE tbl = %Q "
                                        "AND IFNULL(isforeign, 0) = 0 AND (';' || fields || ';') LIKE '%%;_' || %Q || ';%%' ORDER BY rowid", table, a);
            while (st && sqlite3_step(st) == SQLITE_ROW && nix < 32) {
                int pk = sqlite3_column_int(st, 2);
                ixn[nix] = strdup((const char *)sqlite3_column_text(st, 0));
                ixf[nix] = strdup((const char *)sqlite3_column_text(st, 1));
                ixfl[nix] = (sqlite3_column_int(st, 3) || pk ? 1u : 0u) | (pk ? 2u : 0u) | (sqlite3_column_int(st, 4) || pk ? 4u : 0u) |
                            (sqlite3_column_int(st, 5) ? 8u : 0u);
                nix++;
            }
            sqlite3_finalize(st);
            for (int i = 0; i < nix; i++) { sbuf x1 = sbw(table), x2 = sbw(ixn[i]); rep_sch_row(d, &ri, 10, &x1, &x2, 0, 0, 0, 0, 0, 0); }
            sbuf u1 = sbw(table), u2 = sbw(a), ub = sb32(0);
            rep_sch_row(d, &ri, 6, &u1, &u2, 0, 0, 0, &ub, 0, 0);
            sbuf v1 = sbw(table), v2 = sbw(tmp), v3 = sbw(a);
            rep_sch_row(d, &ri, 7, &v1, &v2, &v3, 0, 0, 0, 0, 0);
            for (int i = 0; i < nix; i++) {
                sbuf x1 = sbw(table), x2 = sbw(ixn[i]), xm = { 0, 0 }, xb1 = sb32(ixfl[i]), xb2 = sb32(0);
                rep_ixlist(&xm, ixf[i]);
                rep_sch_row(d, &ri, 8, &x1, &x2, 0, &xm, 0, &xb1, &xb2, 0);
                free(ixn[i]); free(ixf[i]);
            }
        }
        break;
    }
    }
    if (reptab) { if (d->tds) d->tds->loaded = 0; d->jetbase = -1; if (!dao_rep_replaying) rep_triggers(d); }
}

/* ---------------------------------------------------------------- the steps made in another replica */
typedef struct reppend {                        /* a table of a CreateTable not made yet (its columns come) */
    dtd *td;
    char guid[40];
    int n;
    char *name[128]; int ord[128], sys[128], guidgen[128];
} reppend;

static void rep_pend_flush(ddb *d, reppend *p)
{
    if (!p->td) return;
    sqlite3 *s = d->db;
    vb_i32 save = vb_errpend;
    int r = schema_create_table(d, p->td);
    if (r && !save) vb_err_clear_pending();
    const char *t = p->td->name;
    if (!r) {
        for (int i = 0; i < p->n; i++) {
            if (p->sys[i]) rep_sysfield(s, t, p->name[i], p->guidgen[i], 0);
            rep_x(s, "UPDATE main.MSysLB_Fields SET ord = %d WHERE tbl = %Q AND name = %Q", p->ord[i], t, p->name[i]);
            if (p->guidgen[i]) rep_x(s, "UPDATE main.MSysLB_Fields SET defval = 'GenGUID()' WHERE tbl = %Q AND name = %Q", t, p->name[i]);
        }
        rep_x(s, "INSERT INTO main.MSysTableGuids (TableName, s_GUID) VALUES (%Q, %Q)", t, p->guid);
        rep_prop_text(s, 'T', t, 0, "", "Replicable", 0x80, "T");
        rep_prop_bool(s, 'T', t, 0, "", "ReplicableBool", 0x80, 1);
    } else rep_log("design change: table %s not made", t);
    for (int i = 0; i < p->n; i++) free(p->name[i]);
    vb_orelease((vbobj)p->td);
    memset(p, 0, sizeof *p);
}

typedef struct schrow { int ver, type; const unsigned char *x[8]; int n[8]; } schrow;
static char *sr_text(const schrow *r, int i) { return r->n[i] >= 0 && r->x[i] ? rep_w2u(r->x[i], r->n[i]) : 0; }

static void rep_sch_apply(ddb *d, const schrow *r, reppend *pd)
{
    sqlite3 *s = d->db;
    char *t1 = sr_text(r, 0), *t2 = sr_text(r, 1);
    int pending = pd->td && t1 && !strcasecmp(pd->td->name, t1);
    if (pd->td && !(pending && (r->type == 4 || r->type == 5 || r->type == 8 || r->type == 9))) { rep_pend_flush(d, pd); pending = 0; }
    vb_i32 save = vb_errpend;
    switch (r->type) {
    case 1:                                     /* CreateTable */
        if (t1 && r->n[5] == 16) {
            pd->td = tabledef_new(t1);
            rep_guid_text(r->x[5], pd->guid);
        }
        break;
    case 2: if (t1) schema_drop_table(d, t1); break;
    case 3: if (t1 && t2) schema_rename_table(d, t1, t2); break;
    case 4: {                                   /* AddColumn */
        if (!t1 || !t2 || r->n[5] < 24) break;
        const unsigned char *c = r->x[5];
        int c28 = rep_le(c, 4) == 28 && r->n[5] >= 28;   /* (Jet 3.5's definition of 28 bytes) */
        int jt = (int)rep_le(c + 8, 4), cb = (int)rep_le(c + (c28 ? 20 : 16), 4);
        uint32_t grbit = rep_le(c + (c28 ? 24 : 20), 4);
        int type = jt == 16 ? dbDecimal : jt;
        int size = type == dbText ? (c28 ? cb : cb / 2) : type == dbBinary ? cb : 0;
        int sys = (grbit & 0x2000) != 0, gg = type == dbGUID && (grbit & 0x800) && sys;
        if (pending) {
            dfld *f = field_new(FK_TABLE, (vbobj)pd->td, t2, type, size);
            if ((type == dbText || type == dbBinary) && (grbit & 1)) f->attrs |= dbFixedField;
            coll_add(pd->td->fields, (vbobj)f);
            vb_orelease((vbobj)f);
            if (pd->n < 128) { pd->name[pd->n] = strdup(t2); pd->ord[pd->n] = pd->n; pd->sys[pd->n] = sys; pd->guidgen[pd->n] = gg; pd->n++; }
            break;
        }
        dfld *f = field_new(FK_TABLE, 0, t2, type, size);
        if ((type == dbText || type == dbBinary) && (grbit & 1)) f->attrs |= dbFixedField;
        if (sys) dao_rep_internal++;
        int ssql = dao_schema_sql;
        dao_schema_sql = (grbit & 0x80000) && !sys;
        schema_add_field(d, t1, f);
        dao_schema_sql = ssql;
        if (sys) { dao_rep_internal--; rep_sysfield(s, t1, t2, gg, !rep_v3); }
        vb_orelease((vbobj)f);
        break;
    }
    case 5: {                                   /* ColumnProp: PresentationOrder */
        char *t3 = sr_text(r, 2);
        if (t2 && t3 && !strcasecmp(t3, "PresentationOrder") && r->n[3] > 0) {
            int o = (int)rep_le(r->x[3], r->n[3] < 2 ? r->n[3] : 2);
            if (pending) { for (int i = 0; i < pd->n; i++) if (!strcasecmp(pd->name[i], t2)) pd->ord[i] = o; }
            else rep_x(s, "UPDATE main.MSysLB_Fields SET ord = %d WHERE tbl = %Q AND name = %Q", o, t1, t2);
        }
        free(t3);
        break;
    }
    case 6: if (t1 && t2) schema_drop_field(d, t1, t2); break;
    case 7: { char *t3 = sr_text(r, 2); if (t1 && t2 && t3) schema_rename_field(d, t1, t2, t3); free(t3); break; }
    case 8: {                                   /* CreateIndex */
        if (!t1 || !t2 || r->n[3] < 2) break;
        char *fl[16];
        int nf = rep_wlist(r->x[3], r->n[3], fl, 16);
        uint32_t flags = r->n[5] > 0 ? rep_le(r->x[5], r->n[5]) : 0;
        dix *ix = index_new(0, t2);
        ix->unique = (flags & 1) != 0; ix->primary = (flags & 2) != 0; ix->required = (flags & 4) != 0; ix->ignorenulls = (flags & 8) != 0;
        for (int i = 0; i < nf; i++) {
            const char *nm = (fl[i][0] == '+' || fl[i][0] == '-') ? fl[i] + 1 : fl[i];
            dfld *g = field_new(FK_INDEX, (vbobj)ix, nm, 0, 0);
            if (fl[i][0] == '-') g->attrs |= dbDescending;
            coll_add(ix->fields, (vbobj)g);
            vb_orelease((vbobj)g);
            free(fl[i]);
        }
        if (pending) coll_add(pd->td->indexes, (vbobj)ix);
        else schema_create_index(d, t1, ix);
        vb_orelease((vbobj)ix);
        break;
    }
    case 10: if (t1 && t2) schema_drop_index(d, t1, t2); break;
    case 12: {                                  /* SetProp */
        char *t3 = sr_text(r, 2), *nm = r->n[3] > 0 ? rep_w2u(r->x[3], r->n[3]) : 0;
        int type = r->n[5] > 0 ? (int)rep_le(r->x[5], r->n[5]) : 0, flags = r->n[6] > 0 ? (int)rep_le(r->x[6], r->n[6]) : 0;
        const unsigned char *v = r->x[4];
        int vn = r->n[4] > 0 ? r->n[4] : 0;
        if (t2 && nm) {
            static const char *const META[] = { "DefaultValue", "defval", "ValidationRule", "vrule", "ValidationText", "vtext",
                                                "Required", "required", "AllowZeroLength", "allowzero", 0 };
            const char *col = 0;
            for (int i = 0; META[i]; i += 2) if (!strcasecmp(nm, META[i])) col = META[i + 1];
            if ((flags & 1) && col) {
                if (type == 1) schema_set_meta(d, t2, t3, col, 0, vn && v[0] ? 1 : 0, 0);
                else {
                    char *tx = vn ? rep_w2u(v, vn) : strdup("");
                    if ((rep_v3 ? vn >= 1 && !v[vn - 1] : vn >= 2 && !v[vn - 1] && !v[vn - 2]) && strcmp(col, "defval")) {   /* (kept with its NUL, as Jet) */
                        size_t l = strlen(tx);
                        tx = realloc(tx, l + sizeof JET_NUL);
                        memcpy(tx + l, JET_NUL, sizeof JET_NUL);
                    }
                    schema_set_meta(d, t2, t3, col, tx, 0, !strcmp(col, "defval"));
                    free(tx);
                }
            } else if (type == 10 || type == 12) {
                char *tx = vn ? rep_w2u(v, vn) : strdup("");
                rep_prop_text(s, 'T', t2, t3 ? 1 : 0, t3 ? t3 : "", nm, flags, tx);
                free(tx);
            } else if (type == 4) rep_prop_long(s, 'T', t2, t3 ? 1 : 0, t3 ? t3 : "", nm, flags, vn ? (int)rep_le(v, vn) : 0);
            else if (type == 1) rep_prop_bool(s, 'T', t2, t3 ? 1 : 0, t3 ? t3 : "", nm, flags, vn && v[0]);
            else rep_prop(s, 'T', t2, t3 ? 1 : 0, t3 ? t3 : "", nm, type, flags, v, vn);
        }
        free(t3); free(nm);
        break;
    }
    case 20: {                                  /* CreateRelation: name, the foreign table, the referenced one */
        char *t3 = sr_text(r, 2);
        if (t1 && t2 && t3) {
            char *ff[16], *pf[16];
            int nf = r->n[3] > 0 ? rep_wlist(r->x[3], r->n[3], ff, 16) : 0, np = r->n[4] > 0 ? rep_wlist(r->x[4], r->n[4], pf, 16) : 0;
            int attrs = r->n[5] > 0 ? (int)rep_le(r->x[5], r->n[5]) : 0;
            drel *rl = relation_new(t1, t3, t2, attrs);
            for (int i = 0; i < nf && i < np; i++) {
                dfld *g = field_new(FK_REL, (vbobj)rl, pf[i], 0, 0);
                free(g->foreign); g->foreign = strdup(ff[i]);
                coll_add(rl->fields, (vbobj)g);
                vb_orelease((vbobj)g);
            }
            schema_create_relation(d, rl);
            vb_orelease((vbobj)rl);
            for (int i = 0; i < nf; i++) free(ff[i]);
            for (int i = 0; i < np; i++) free(pf[i]);
        }
        free(t3);
        break;
    }
    default: break;                             /* 9 IndexProp, 18 Owner, 19 ACE: nothing to do here */
    }
    if (vb_errpend && !save) {
        rep_log("design change %d (type %d): %d %s", r->ver, r->type, (int)vb_err_number_pending(), vb_stoutf8(vb_err_description()));
        vb_err_clear_pending();
    }
    free(t1); free(t2);
}

/* a's design changes b has not (their SchemaVersion after b's): made in b, in order; the count */
static int rep_sch_exchange(ddb *a, ddb *b, const repinfo *ai, const repinfo *bi)
{
    int va = rep_sch_max(a->db), vb = rep_sch_max(b->db);
    if (va <= vb || !rhas_table(b->db, "MSysSchChange")) return 0;
    sqlite3_stmt *st = rep_q(a->db, "SELECT SchemaVersion, SchemaGuid, Type, Text1, Text2, Text3, Memo1, Memo2, Bin1, Bin2, Bin3 "
                                    "FROM main.MSysSchChange WHERE SchemaVersion > %d ORDER BY SchemaVersion", vb);
    reppend pd;
    memset(&pd, 0, sizeof pd);
    int n = 0, last = vb;
    char lastg[40] = "";
    dao_rep_replaying++;
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        schrow r;
        r.ver = sqlite3_column_int(st, 0);
        r.type = sqlite3_column_int(st, 2);
        unsigned char *copy[8];
        for (int i = 0; i < 8; i++) {
            int k = i + 3;
            if (sqlite3_column_type(st, k) == SQLITE_NULL) { r.x[i] = 0; r.n[i] = -1; copy[i] = 0; continue; }
            int nb = sqlite3_column_bytes(st, k);
            copy[i] = malloc((size_t)nb + 2);
            memcpy(copy[i], sqlite3_column_blob(st, k), (size_t)nb);
            copy[i][nb] = copy[i][nb + 1] = 0;
            r.x[i] = copy[i]; r.n[i] = nb;
        }
        rep_sch_apply(b, &r, &pd);
        sqlite3_stmt *w = rep_q(b->db, "INSERT INTO main.MSysSchChange (SchemaVersion, SchemaGuid, Type, Text1, Text2, Text3, Memo1, Memo2, "
                                       "Bin1, Bin2, Bin3) VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11)");
        for (int i = 0; w && i < 11; i++) sqlite3_bind_value(w, i + 1, sqlite3_column_value(st, i));
        if (w) { sqlite3_step(w); sqlite3_finalize(w); }
        last = r.ver;
        rep_guid_norm((const char *)sqlite3_column_text(st, 1), lastg);
        for (int i = 0; i < 8; i++) free(copy[i]);
        n++;
    }
    sqlite3_finalize(st);
    rep_pend_flush(b, &pd);
    dao_rep_replaying--;
    if (n) {
        rep_x(b->db, "UPDATE main.MSysReplicas SET SchemaVersion = %d, SchemaGuid = %Q WHERE ReplicaId IN (%Q, %Q)", last, lastg, bi->id, ai->id);
        rep_x(a->db, "UPDATE main.MSysReplicas SET SchemaVersion = %d, SchemaGuid = %Q WHERE ReplicaId = %Q", last, lastg, bi->id);
        if (b->tds) b->tds->loaded = 0;
        b->jetbase = -1;
        rep_triggers(b);
    }
    return n;
}

/* ---------------------------------------------------------------- PartialReplica of a Relation (53f) */
/* in a partial replica: the rows of its foreign table whose record of the referenced table is in the replica
 * (MSysFilters: the foreign table's GUID, the relation's name, FilterType 2); 3478 in a replica that is not partial */
static vbvar rep_rel_partial(drel *r, int set, vb_i32 argc, vbvar *argv)
{
    ddb *d = r->db ? DB(r->db) : 0;
    if (!d || d->closed || !r->appended || !d->db || !rhas_table(d->db, "MSysReplicas")) return vb_v_bool(0);
    repinfo ri;
    rep_info(d->db, &ri);
    if (!ri.on) return vb_v_bool(0);
    if (!ri.partial) { dao_raise(3478, "DAO.Relation", "The replica is not a partial replica."); return vb_v_empty(); }
    char *tg = rep_text(d->db, "SELECT s_GUID FROM main.MSysTableGuids WHERE TableName = %Q", r->ftable ? r->ftable : "");
    char g[40];
    rep_guid_norm(tg, g);
    free(tg);
    if (!g[0]) return vb_v_bool(0);
    if (set) {
        int on = vb_v2l(argv[argc - 1]) != 0;
        if (vb_errpend) return vb_v_empty();
        rep_x(d->db, "DELETE FROM main.MSysFilters WHERE TableGuid = %Q AND FilterType = 2 AND Filter = %Q", g, r->name);
        if (on) rep_x(d->db, "INSERT INTO main.MSysFilters (TableGuid, Filter, FilterType) VALUES (%Q, %Q, 2)", g, r->name);
        rep_prop_text(d->db, 'D', "", 0, "", "FiltersOutOfSync", 0x80, "T");
        d->jetbase = -1;
        return vb_v_empty();
    }
    return vb_v_bool(rep_int(d->db, 0, "SELECT 1 FROM main.MSysFilters WHERE TableGuid = %Q AND FilterType = 2 AND Filter = %Q", g, r->name) == 1 ? -1 : 0);
}

/* the levels of the replicated tables by their relationships (MSysTableGuids s_level: the longest way from a table no
 * relationship makes a foreign one; Leaf "F" when it is the referenced table of one), as Jet keeps them */
static void rep_levels(sqlite3 *s)
{
    if (!rhas_table(s, "MSysLB_Relations")) { rep_x(s, "UPDATE main.MSysTableGuids SET s_level = 0, Leaf = 'T' WHERE s_level IS NULL"); return; }
    rep_x(s, "UPDATE main.MSysTableGuids SET s_level = 0, Leaf = CASE WHEN EXISTS (SELECT 1 FROM main.MSysLB_Relations r WHERE "
             "r.tbl = MSysTableGuids.TableName COLLATE NOCASE AND r.ftbl <> r.tbl AND r.ftbl IN (SELECT TableName FROM main.MSysTableGuids)) "
             "THEN 'F' ELSE 'T' END");
    for (int pass = 0; pass < 16; pass++) {
        rep_x(s, "UPDATE main.MSysTableGuids SET s_level = (SELECT MAX(p.s_level) + 1 FROM main.MSysLB_Relations r JOIN main.MSysTableGuids p "
                 "ON p.TableName = r.tbl COLLATE NOCASE WHERE r.ftbl = MSysTableGuids.TableName COLLATE NOCASE AND r.tbl <> r.ftbl) "
                 "WHERE EXISTS (SELECT 1 FROM main.MSysLB_Relations r JOIN main.MSysTableGuids p ON p.TableName = r.tbl COLLATE NOCASE "
                 "WHERE r.ftbl = MSysTableGuids.TableName COLLATE NOCASE AND r.tbl <> r.ftbl AND p.s_level + 1 > MSysTableGuids.s_level)");
        if (!sqlite3_changes(s)) break;
    }
}
