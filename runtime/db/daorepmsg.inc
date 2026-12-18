/* daorepmsg.inc - the indirect exchanges of a replica set (Phase 53 part 2): the messages of the Synchronizers through
 * their dropboxes, included by daorep.inc (after daorepnet.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION).
 *
 * A message is repXXXX.msg (its header, 1464 bytes) and, when it brings rows, repXXXX.mdb: a Jet database with the rows
 * of the generations it brings and the replica set's system tables (MSysGenHistory, MSysReplicas, MSysTombstone,
 * MSysTranspAddress ...), without MSysRepInfo, MSysTableGuids and the properties of the database. The header, as the
 * Synchronizer of Replication Manager 4.0 writes it (VB6 oracle DEV-53 x1, the messages of an exchange of two):
 *   0x000 u32 the time (seconds)      0x004 u32 1464       0x008 "FileSystem" (UTF-16)       0x028 "01.00.001"
 *   0x048 the name of the database that comes with it (UTF-16; none without rows)
 *   0x254 GUID the sender's Synchronizer, 0x264 the receiver's, 0x274 the exchange
 *   0x294 the sender (Synchronizer, replica), 0x2b4 the receiver (Synchronizer, replica)
 *   0x2d4 GUID A: the last generation of the receiver the sender has, 0x2e4 B: the last one of the sender's the receiver
 *         has, 0x304 C: the sender's last generation
 *   0x344 u8 the kind (8: a request or rows, 4: the end), u8 x3 the step (07 00 05 the first, 06 00 02 / 03 00 02 the
 *         rows, 00 00 00 the end); 0x348 u32 the generations of A, B, of the last row in the database (0: none), of C
 *   0x364 u32 4; 0x372 u16 0x40; 0x376 u16 0x40 (an answer) or 0x378 u16 0x1000 (the first); 0x388 5 x 8 bytes;
 *   0x3b0 the sender's dropbox (UTF-16, 260 characters)
 * An exchange: the initiator sends the first (no rows), the partner answers with its rows, the initiator takes them and
 * sends its own, the partner takes them and ends it. Each side's Synchronizer is the program that manages its replica:
 * LinBASIC's is the program itself (Synchronize ... jrSyncModeIndirect waits for the answers) or lbrdsd -Y (a partner's
 * exchange). The name, the dropbox and the GUID of LinBASIC's Synchronizer: the environment (LINBASIC_SYNCHRONIZER,
 * LINBASIC_DROPBOX as the others reach it, LINBASIC_SYNCHRONIZER_ID; LINBASIC_UNCMAP '\\server\share=/folder;...' the
 * folders here of the dropboxes of Windows' names). */

#include <dirent.h>                             /* (the dropboxes; mingw-w64 has it too) */
#ifdef _WIN32
#include <process.h>
#endif
#define RM_SIZE 1464
typedef struct repmsg repmsg;
static void rm_trace(const char *box, const char *msgpath, const repmsg *m);
static uint32_t rm_get32(const unsigned char *b) { return b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24; }
struct repmsg {
    char srcsync[40], dstsync[40], xid[40], srcrep[40], dstrep[40];
    char ga[40], gb[40], gc[40];
    int kind; unsigned char st[3];
    uint32_t na, nb, nc, nd;
    char att[80];                               /* the database that comes with it ("" none) */
    char ret[300];                              /* the sender's dropbox */
};

static void rm_w16(unsigned char *b, int off, int cap, const char *s)
{
    for (int i = 0; s && s[i] && off + 2 * i + 1 < off + cap; i++) { b[off + 2 * i] = (unsigned char)s[i]; b[off + 2 * i + 1] = 0; }
}
static void rm_r16(const unsigned char *b, int off, int cap, char *out, int oc)
{
    int k = 0;
    for (int i = 0; i + 1 < cap && k + 1 < oc; i += 2) {
        unsigned c = b[off + i] | (unsigned)b[off + i + 1] << 8;
        if (!c) break;
        out[k++] = c < 0x80 ? (char)c : '?';
    }
    out[k] = 0;
}
static void rm_wguid(unsigned char *b, int off, const char *g)
{
    if (g && *g) rep_guid_bytes(g, b + off);
}
static void rm_rguid(const unsigned char *b, int off, char out[40])
{
    static const unsigned char z[16];
    if (!memcmp(b + off, z, 16)) { out[0] = 0; return; }
    rep_guid_text(b + off, out);
}

static int rm_write(const char *path, const repmsg *m, int first)
{
    unsigned char b[RM_SIZE];
    memset(b, 0, sizeof b);
    put32(b, (uint32_t)time(0));
    put32(b + 4, RM_SIZE);
    rm_w16(b, 0x08, 0x20, "FileSystem");
    rm_w16(b, 0x28, 0x1a, "01.00.001");
    if (m->att[0]) rm_w16(b, 0x48, 0x200, m->att);
    rm_wguid(b, 0x254, m->srcsync); rm_wguid(b, 0x264, m->dstsync); rm_wguid(b, 0x274, m->xid);
    rm_wguid(b, 0x294, m->srcsync); rm_wguid(b, 0x2a4, m->srcrep);
    rm_wguid(b, 0x2b4, m->dstsync); rm_wguid(b, 0x2c4, m->dstrep);
    rm_wguid(b, 0x2d4, m->ga); rm_wguid(b, 0x2e4, m->gb); rm_wguid(b, 0x304, m->gc);
    b[0x344] = (unsigned char)m->kind; b[0x345] = m->st[0]; b[0x346] = m->st[1]; b[0x347] = m->st[2];
    put32(b + 0x348, m->na); put32(b + 0x34c, m->nb); put32(b + 0x350, m->nc); put32(b + 0x354, m->nd);
    put32(b + 0x364, 4);
    b[0x372] = 0x40;
    if (first) b[0x379] = 0x10; else b[0x376] = 0x40;
    static const unsigned char pat[8] = { 0x69, 0x52, 0xad, 0x67, 0xf3, 0xd5, 0xe1, 0xe6 };
    for (int i = 0; i < 5; i++) memcpy(b + 0x388 + 8 * i, pat, 8);
    rm_w16(b, 0x3b0, 520, m->ret);
    char tmp[4200];
    snprintf(tmp, sizeof tmp, "%s.part", path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return -1;
    int r = fwrite(b, 1, sizeof b, f) == sizeof b ? 0 : -1;
    if (fclose(f)) r = -1;
    if (!r) { remove(path); r = rename(tmp, path); }
    if (r) remove(tmp);
    return r;
}
static int rm_read(const char *path, repmsg *m)
{
    unsigned char b[RM_SIZE];
    memset(m, 0, sizeof *m);
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    size_t n = fread(b, 1, sizeof b, f);
    fclose(f);
    if (n != sizeof b || rm_get32(b + 4) != RM_SIZE) return -1;
    rm_rguid(b, 0x254, m->srcsync); rm_rguid(b, 0x264, m->dstsync); rm_rguid(b, 0x274, m->xid);
    rm_rguid(b, 0x2a4, m->srcrep); rm_rguid(b, 0x2c4, m->dstrep);
    rm_rguid(b, 0x2d4, m->ga); rm_rguid(b, 0x2e4, m->gb); rm_rguid(b, 0x304, m->gc);
    m->kind = b[0x344]; m->st[0] = b[0x345]; m->st[1] = b[0x346]; m->st[2] = b[0x347];
    m->na = rm_get32(b + 0x348); m->nb = rm_get32(b + 0x34c); m->nc = rm_get32(b + 0x350); m->nd = rm_get32(b + 0x354);
    /* (the name of the database: a message without one leaves whatever the memory had there) */
    char a[80];
    rm_r16(b, 0x48, 0x40, a, sizeof a);
    size_t al = strlen(a);
    if (al > 4 && !strncasecmp(a, "rep", 3) && !strcasecmp(a + al - 4, ".mdb")) snprintf(m->att, sizeof m->att, "%s", a);
    rm_r16(b, 0x3b0, 520, m->ret, sizeof m->ret);
    return 0;
}

/* ---------------------------------------------------------------- the Synchronizers */
typedef struct repsync { char id[40], name[128], addr[600]; } repsync;

/* the folder here of a dropbox's address (\\server\share\... through LINBASIC_UNCMAP) - malloc */
static char *rm_local(const char *addr)
{
    const char *map = vbos_getenv("LINBASIC_UNCMAP");
    for (const char *p = map ? map : ""; *p; ) {
        const char *e = strchr(p, ';');
        int n = e ? (int)(e - p) : (int)strlen(p);
        const char *eq = memchr(p, '=', (size_t)n);
        if (eq) {
            int kl = (int)(eq - p), i = 0;
            for (; i < kl && addr[i]; i++) {
                char a = addr[i] == '/' ? '\\' : addr[i], k = p[i] == '/' ? '\\' : p[i];
                if (tolower((unsigned char)a) != tolower((unsigned char)k)) break;
            }
            if (i == kl && (!addr[i] || addr[i] == '\\' || addr[i] == '/')) {
                char buf[4096];
                snprintf(buf, sizeof buf, "%.*s%s", n - kl - 1, eq + 1, addr + i);
                return native_path(buf);
            }
        }
        if (!e) break;
        p = e + 1;
    }
    return native_path(addr);
}
static void rm_name_guid(const char *name, char out[40])     /* a GUID of the name (FNV-1a), when none is given */
{
    unsigned char b[16];
    uint64_t h1 = 1469598103934665603ULL, h2 = 1099511628211ULL ^ 0x5bd1e995ULL;
    for (const char *p = name; *p; p++) {
        h1 = (h1 ^ (unsigned char)tolower((unsigned char)*p)) * 1099511628211ULL;
        h2 = (h2 ^ (unsigned char)toupper((unsigned char)*p)) * 1099511628211ULL + 0x9e37;
    }
    memcpy(b, &h1, 8); memcpy(b + 8, &h2, 8);
    b[7] = (unsigned char)((b[7] & 0x0f) | 0x40); b[8] = (unsigned char)((b[8] & 0x3f) | 0x80);
    rep_guid_text(b, out);
}
static int rep_own_sync(repsync *me)
{
    memset(me, 0, sizeof *me);
    const char *n = vbos_getenv("LINBASIC_SYNCHRONIZER"), *a = vbos_getenv("LINBASIC_DROPBOX"), *g = vbos_getenv("LINBASIC_SYNCHRONIZER_ID");
    if (!n || !*n || !a || !*a) return -1;
    snprintf(me->name, sizeof me->name, "%s", n);
    snprintf(me->addr, sizeof me->addr, "%s", a);
    if (!g || rep_guid_norm(g, me->id)) rm_name_guid(n, me->id);
    return 0;
}
/* the replica is managed by this Synchronizer: its address in MSysTranspAddress, its TransporterId in MSysReplicas
 * (they go to the others with the rows) */
static void rep_own_transp(ddb *d, const repinfo *ri, const repsync *me)
{
    sqlite3 *s = d->db;
    if (!rhas_table(s, "MSysTranspAddress")) return;
    /* (a row of a replicated system table: in the next generation, with a lineage of this replica's) */
    int ver = (int)rep_int(s, 0, "SELECT 1 FROM main.MSysTranspAddress WHERE TransporterId = %Q", me->id) == 1 ? 3 : 2;
    unsigned char lin[16] = { 0 };
    put32(lin, (uint32_t)ri->nick); put32(lin + 4, (uint32_t)ver);
    rep_quiet++;
    if (ver == 2)
        rep_x(s, "INSERT INTO main.MSysTranspAddress (TransporterId, TransporterDescription, FSAddress, FSEnable, PublicFlag, Defunct, CMCEnable, "
                 "HTTPEnable, s_Generation, Gen_FSAddress) VALUES (%Q, %Q, %Q, -1, -1, 0, 0, 0, 0, 0)", me->id, me->name, me->addr);
    else if (rep_int(s, 0, "SELECT 1 FROM main.MSysTranspAddress WHERE TransporterId = %Q AND FSAddress = %Q AND TransporterDescription = %Q "
                           "AND s_Lineage IS NOT NULL", me->id, me->addr, me->name) != 1)
        rep_x(s, "UPDATE main.MSysTranspAddress SET FSAddress = %Q, TransporterDescription = %Q, FSEnable = -1, s_Generation = 0, Gen_FSAddress = 0 "
                 "WHERE TransporterId = %Q", me->addr, me->name, me->id);
    else ver = 0;
    if (ver) {
        sqlite3_stmt *u = rep_q(s, "UPDATE main.MSysTranspAddress SET s_Lineage = ?1 WHERE TransporterId = %Q", me->id);
        if (u) { sqlite3_bind_blob(u, 1, lin, rep_v3 ? 8 : 16, SQLITE_TRANSIENT); sqlite3_step(u); }
        sqlite3_finalize(u);
    }
    rep_quiet--;
    char *t = rep_text(s, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", ri->id);
    char tg[40] = "";
    if (t) rep_guid_norm(t, tg);
    free(t);
    if (strcasecmp(tg, me->id)) rep_x(s, "UPDATE main.MSysReplicas SET TransporterId = %Q WHERE ReplicaId = %Q", me->id, ri->id);
}

/* ---------------------------------------------------------------- the database of a message */
static const char *rm_skip_tables[] = { "MSysRepInfo", "MSysTableGuids", "MSysOthersHistory", "MSysExchangeLog", "MSysSchemaProb",
                                        "MSysSchedule", "MSysRepLock", 0 };
static void rm_drop_table(sqlite3 *s, const char *t)
{
    rep_x(s, "DROP TABLE IF EXISTS main.\"%w\"", t);
    rep_x(s, "DELETE FROM main.MSysLB_Tables WHERE name = %Q", t);
    rep_x(s, "DELETE FROM main.MSysLB_Fields WHERE tbl = %Q", t);
    rep_x(s, "DELETE FROM main.MSysLB_Indexes WHERE tbl = %Q", t);
    rep_x(s, "DELETE FROM main.MSysLB_RawProps WHERE obj = %Q", t);
    rep_x(s, "DELETE FROM main.MSysLB_Properties WHERE obj = %Q", t);
}
/* the rows of d of the generations after hw, in a new Jet file: the last generation in it (0: nothing to send, no file) */
static int rm_build(ddb *d, int hw, const char *out)
{
    sqlite3 *D = d->db;
    int last = (int)rep_int(D, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    if (last <= hw) return 0;
    char tmp[4200];
    snprintf(tmp, sizeof tmp, "%s.lbdb.part", out);
    remove(tmp);
    if (rep_x(D, "VACUUM main INTO %Q", tmp) != SQLITE_OK) return -1;
    sqlite3 *s = 0;
    if (sqlite3_open_v2(tmp, &s, SQLITE_OPEN_READWRITE, 0) != SQLITE_OK) { sqlite3_close(s); remove(tmp); return -1; }
    jet_register(s);
    reptab *tt;
    int n = rep_tables(s, &tt, 1);
    for (int i = 0; i < n; i++) {
        int skip = 0;
        for (int k = 0; rm_skip_tables[k]; k++) if (!strcasecmp(tt[i].name, rm_skip_tables[k])) skip = 1;
        if (skip || !rep_has_field(s, tt[i].name, "s_Generation")) continue;
        rep_x(s, "DELETE FROM main.\"%w\" WHERE s_Generation <= %d", tt[i].name, hw);
    }
    rep_tables_free(tt, n);
    rep_x(s, "DELETE FROM main.MSysTombstone WHERE s_Generation <= %d", hw);
    rep_x(s, "DELETE FROM main.MSysGenHistory WHERE s_Generation < %d", hw);
    char z[24];
    jet_date_text(0, z);
    rep_x(s, "UPDATE main.MSysGenHistory SET [Date] = %Q WHERE s_Generation = %d", z, hw);
    /* (the conflict tables of the rows stay at home) */
    sqlite3_stmt *ct = rep_q(s, "SELECT name FROM main.sqlite_master WHERE type = 'table' AND name LIKE '%%\\_Conflict' ESCAPE '\\'");
    char **cn = 0; int nc = 0;
    while (ct && sqlite3_step(ct) == SQLITE_ROW) { cn = realloc(cn, sizeof(char *) * (size_t)(nc + 1)); cn[nc++] = strdup((const char *)sqlite3_column_text(ct, 0)); }
    sqlite3_finalize(ct);
    for (int i = 0; i < nc; i++) { rm_drop_table(s, cn[i]); free(cn[i]); }
    free(cn);
    for (int k = 0; rm_skip_tables[k]; k++) rm_drop_table(s, rm_skip_tables[k]);
    if (rhas_table(s, "MSysSchChange")) {
        rep_x(s, "DELETE FROM main.MSysSchChange");
        rep_x(s, "INSERT INTO main.MSysSchChange (SchemaGuid, SchemaVersion, Type) VALUES ('{00000000-0000-0000-0000-000000000000}', 0, 0)");
    }
    rep_x(s, "DELETE FROM main.MSysLB_RawProps WHERE kind = 'D'");
    rep_x(s, "DELETE FROM main.MSysLB_Properties WHERE kind = 'D'");
    char err[512];
    int r = mdb_export(s, out, err, sizeof err);
    sqlite3_close(s);
    remove(tmp);
    if (r) { fprintf(stderr, "LinBASIC: %s was not written: %s\n", out, err); return -1; }
    return last;
}

/* the Nicknames of a replica set are each replica's own (a Synchronizer that meets a replica first in a message gives it
 * a Nickname of its own): those of the sender's message become the receiver's, by ReplicaId - in the lineages of the
 * rows, the tombstones, the Nicknames of the generations, MSysReplicas (VB6 oracle DEV-53 x1: the messages of LBSYNC) */
typedef struct rmnick { int32_t from, to; } rmnick;
static int32_t rm_map1(const rmnick *mp, int n, int32_t v)
{
    for (int i = 0; i < n; i++) if (mp[i].from == v) return mp[i].to;
    return v;
}
static void rm_map_col(sqlite3 *P, const char *t, const char *c, int stride, const rmnick *mp, int n)
{
    if (!rep_has_field(P, t, c)) return;
    sqlite3_stmt *rd = rep_q(P, "SELECT rowid, \"%w\" FROM main.\"%w\" WHERE \"%w\" IS NOT NULL", c, t, c);
    sqlite3_int64 *ids = 0; unsigned char **bl = 0; int *ln = 0, k = 0;
    while (rd && sqlite3_step(rd) == SQLITE_ROW) {
        int L = sqlite3_column_bytes(rd, 1);
        const unsigned char *b = sqlite3_column_blob(rd, 1);
        if (!b || L < 4) continue;
        unsigned char *nb = malloc((size_t)L + 8);
        memcpy(nb, b, (size_t)L);
        int ch = 0;
        for (int i = 0; i + 4 <= L; i += stride) {
            int32_t v = (int32_t)rm_get32(nb + i);
            if (!v) continue;
            int32_t w = rm_map1(mp, n, v);
            if (w != v) { put32(nb + i, (uint32_t)w); ch = 1; }
        }
        if (!ch) { free(nb); continue; }
        if (stride == 4) {                      /* (a set of Nicknames: sorted again) */
            unsigned char *srt = malloc((size_t)L + 8);
            L = rep_nickset2(nb, L, 4, 0, 4, srt);
            free(nb); nb = srt;
        }
        ids = realloc(ids, sizeof *ids * (size_t)(k + 1)); bl = realloc(bl, sizeof *bl * (size_t)(k + 1)); ln = realloc(ln, sizeof *ln * (size_t)(k + 1));
        ids[k] = sqlite3_column_int64(rd, 0); bl[k] = nb; ln[k] = L; k++;
    }
    sqlite3_finalize(rd);
    for (int i = 0; i < k; i++) {
        sqlite3_stmt *u = rep_q(P, "UPDATE main.\"%w\" SET \"%w\" = ?1 WHERE rowid = %lld", t, c, (long long)ids[i]);
        if (u) { sqlite3_bind_blob(u, 1, bl[i], ln[i], SQLITE_TRANSIENT); sqlite3_step(u); }
        sqlite3_finalize(u);
        free(bl[i]);
    }
    free(ids); free(bl); free(ln);
}
static void rm_nicknames(sqlite3 *D, sqlite3 *P)
{
    if (rep_v3 || !rhas_table(P, "MSysReplicas")) return;
    rmnick mp[256]; int n = 0;
    sqlite3_stmt *st = rep_q(P, "SELECT ReplicaId, Nickname FROM main.MSysReplicas");
    while (st && sqlite3_step(st) == SQLITE_ROW && n < 256) {
        const char *id = (const char *)sqlite3_column_text(st, 0);
        int32_t ns = (int32_t)sqlite3_column_int64(st, 1);
        if (!id || !ns) continue;
        sqlite3_int64 nd = rep_int(D, 0, "SELECT Nickname FROM main.MSysReplicas WHERE ReplicaId = %Q", id);
        if (!nd) {                              /* a replica d does not know: its Nickname, if no other has it */
            if (rep_int(D, 0, "SELECT 1 FROM main.MSysReplicas WHERE Nickname = %d", ns) != 1) continue;
            int32_t nn;
            do nn = rep_new_nick(); while (rep_int(D, 0, "SELECT 1 FROM main.MSysReplicas WHERE Nickname = %d", nn) == 1);
            nd = nn;
        }
        if ((int32_t)nd != ns) { mp[n].from = ns; mp[n].to = (int32_t)nd; n++; }
    }
    sqlite3_finalize(st);
    if (!n) return;
    rep_quiet++;
    reptab *tt;
    int nt = rep_tables(P, &tt, 1);
    for (int i = 0; i < nt; i++) {
        rm_map_col(P, tt[i].name, "s_Lineage", 8, mp, n);
        rm_map_col(P, tt[i].name, "s_ColLineage", 8, mp, n);
    }
    rep_tables_free(tt, nt);
    rm_map_col(P, "MSysTombstone", "BaseRowLineage", 8, mp, n);
    rm_map_col(P, "MSysGenHistory", "Nicknames", 4, mp, n);
    for (int i = 0; i < n; i++)                 /* (through a value no replica has: two may trade theirs) */
        rep_x(P, "UPDATE main.MSysReplicas SET Nickname = %d WHERE Nickname = %d", -(i + 1) * 7919, mp[i].from);
    for (int i = 0; i < n; i++)
        rep_x(P, "UPDATE main.MSysReplicas SET Nickname = %d WHERE Nickname = %d", mp[i].to, -(i + 1) * 7919);
    rep_quiet--;
}

/* a message's database into d: what Jet's message has not (the replica set's tables, the sender's ReplicaId) from d,
 * then an exchange that imports */
static int rm_apply(ddb *d, repinfo *ri, const repmsg *m, const char *mdb, const char *transp)
{
    const char *td = vbos_getenv("TMPDIR");
#ifdef _WIN32
    if (!td) td = vbos_getenv("TEMP");
    if (!td) td = ".";
#else
    if (!td) td = "/tmp";
#endif
    char tmp[4200];
    snprintf(tmp, sizeof tmp, "%s/lbrepmsg-%d-%u.mdb", td, (int)getpid(), (unsigned)rand());
    if (rep_copy_file(mdb, tmp)) return -1;
    d->jetbase = -1;
    db_export(d);
    vbobj o = db_open((dws *)vb_oid(dao_workspace0()), tmp, 0, 0, "");
    if (!o) { remove(tmp); return -1; }
    ddb *p = (ddb *)vb_oid(o);
    vb_oaddref(o);
    sqlite3 *P = p->db;
    rep_x(P, "ATTACH DATABASE %Q AS lbsrc", d->file);
    sqlite3_stmt *st = rep_q(d->db, "SELECT name, sql FROM main.sqlite_master WHERE type = 'table' AND name LIKE 'MSys%%' AND name NOT LIKE 'MSysLB\\_%%' ESCAPE '\\'");
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *t = (const char *)sqlite3_column_text(st, 0), *sql = (const char *)sqlite3_column_text(st, 1);
        if (!t || !sql || rhas_table(P, t)) continue;
        sqlite3_exec(P, sql, 0, 0, 0);
        rep_x(P, "INSERT OR REPLACE INTO main.MSysLB_Tables SELECT * FROM lbsrc.MSysLB_Tables WHERE name = %Q", t);
        rep_x(P, "INSERT OR REPLACE INTO main.MSysLB_Fields SELECT * FROM lbsrc.MSysLB_Fields WHERE tbl = %Q", t);
        rep_x(P, "INSERT OR REPLACE INTO main.MSysLB_Indexes SELECT * FROM lbsrc.MSysLB_Indexes WHERE tbl = %Q", t);
        if (!strcasecmp(t, "MSysRepInfo") || !strcasecmp(t, "MSysTableGuids"))
            rep_x(P, "INSERT INTO main.\"%w\" SELECT * FROM lbsrc.\"%w\"", t, t);
    }
    sqlite3_finalize(st);
    rep_x(P, "DELETE FROM main.MSysLB_Properties WHERE kind = 'T'");
    rep_x(P, "INSERT INTO main.MSysLB_Properties SELECT * FROM lbsrc.MSysLB_Properties WHERE kind = 'T'");
    rep_x(P, "DETACH DATABASE lbsrc");
    rm_nicknames(d->db, P);
    rep_prop_guid(P, 'D', "", "ReplicaId", 128, m->srcrep);
    repinfo pi;
    rep_info(P, &pi);
    if (!pi.nick) pi.nick = (int32_t)rep_int(P, 0, "SELECT Nickname FROM main.MSysReplicas WHERE ReplicaId = %Q COLLATE NOCASE", m->srcrep);
    if (!pi.nick) pi.nick = (int32_t)rep_int(d->db, 0, "SELECT Nickname FROM main.MSysReplicas WHERE ReplicaId = %Q COLLATE NOCASE", m->srcrep);
    int r = 0;
    if (!pi.on || strcasecmp(pi.id, m->srcrep)) r = -1;
    else rep_exchange(d, ri, p, &pi, 2, transp);
    p->jetbase = -1;
    p->ro = 1;                                  /* (the copy is not written back) */
    db_close(p);
    vb_orelease(o);
    char lb[4300];
    snprintf(lb, sizeof lb, "%s.lbdb", tmp); remove(lb);
    snprintf(lb, sizeof lb, "%s.lbdb-lock", tmp); remove(lb);
    snprintf(lb, sizeof lb, "%s.lbdb-journal", tmp); remove(lb);
    remove(tmp);
    if (!r) { d->jetbase = -1; db_export(d); }
    return r;
}

/* ---------------------------------------------------------------- the steps */
typedef struct rmside {                         /* one side of an exchange of messages */
    ddb *d; repinfo ri;
    repsync me, them;
    char prep[40];                              /* the partner's replica */
    char xid[40];
    char *mybox, *theirbox;                     /* the folders here */
} rmside;

static void rm_gens(rmside *x, repmsg *m)      /* A, B, C of the sender x */
{
    sqlite3 *s = x->d->db;
    char *t;
    m->na = (uint32_t)rep_int(s, 0, "SELECT IRecGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    t = rep_text(s, "SELECT IRecGuid FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    if (t && m->na) rep_guid_norm(t, m->ga);
    free(t);
    m->nb = (uint32_t)rep_int(s, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    t = rep_text(s, "SELECT ISentGuid FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    if (t && m->nb) rep_guid_norm(t, m->gb);
    free(t);
    m->nd = (uint32_t)rep_int(s, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    t = rep_gen_guid(s, (int)m->nd);
    if (t) rep_guid_norm(t, m->gc);
    free(t);
}
static int rm_send(rmside *x, int kind, int s0, int s2, int rows, int first)
{
    repmsg m;
    memset(&m, 0, sizeof m);
    snprintf(m.srcsync, 40, "%s", x->me.id); snprintf(m.dstsync, 40, "%s", x->them.id);
    snprintf(m.xid, 40, "%s", x->xid);
    snprintf(m.srcrep, 40, "%s", x->ri.id); snprintf(m.dstrep, 40, "%s", x->prep);
    m.kind = kind; m.st[0] = (unsigned char)s0; m.st[2] = (unsigned char)s2;
    snprintf(m.ret, sizeof m.ret, "%s", x->me.addr);
    rep_register(x->d->db);
    rep_close_gen(x->d->db, &x->ri);
    rm_gens(x, &m);
    if (first) { m.nb = 0; m.gb[0] = 0; m.nd = 0; }
    char base[4200], path[4300];
    for (int k = 0; k < 64; k++) {
        snprintf(base, sizeof base, "%s/rep%04X", x->theirbox, (unsigned)(rand() & 0xffff));
        snprintf(path, sizeof path, "%s.msg", base);
        if (!rep_file_exists(path)) break;
    }
    if (rows) {
        char mdb[4300];
        snprintf(mdb, sizeof mdb, "%s.mdb", base);
        int last = rm_build(x->d, (int)m.nb, mdb);
        if (last < 0) return -1;
        if (last > 0) {
            m.nc = (uint32_t)last;
            const char *b = strrchr(mdb, '/');
#ifdef _WIN32
            const char *b2 = strrchr(mdb, '\\');
            if (b2 > b) b = b2;
#endif
            snprintf(m.att, sizeof m.att, "%s", b ? b + 1 : mdb);
        }
    }
    int r = rm_write(path, &m, first);
    if (!r) rm_trace(x->theirbox, path, &m);
    return r;
}
/* the next message of the exchange in the dropbox (its database, if any, in *att): 0, -1 none yet */
static int rm_next(const char *box, const char *xid, const char *rep, repmsg *m, char *msgpath, int cap)
{
    DIR *dh = opendir(box);
    if (!dh) return -1;
    struct dirent *de;
    int r = -1;
    while ((de = readdir(dh))) {
        size_t n = strlen(de->d_name);
        if (n < 8 || strncasecmp(de->d_name, "rep", 3) || strcasecmp(de->d_name + n - 4, ".msg")) continue;
        snprintf(msgpath, (size_t)cap, "%s/%s", box, de->d_name);
        if (rm_read(msgpath, m)) continue;
        if ((xid && strcasecmp(m->xid, xid)) || (rep && strcasecmp(m->dstrep, rep))) continue;
        r = 0;
        break;
    }
    closedir(dh);
    return r;
}
/* LINBASIC_SYNC_TRACE=folder: a copy of each message there (and its database) */
static void rm_trace(const char *box, const char *msgpath, const repmsg *m)
{
    const char *tr = vbos_getenv("LINBASIC_SYNC_TRACE");
    if (!tr || !*tr) return;
    static int seq;
    const char *b = strrchr(msgpath, '/');
    char dst[4400];
    snprintf(dst, sizeof dst, "%s/%03d-%s", tr, ++seq, b ? b + 1 : msgpath);
    rep_copy_file(msgpath, dst);
    if (m && m->att[0]) {
        char a[4300];
        snprintf(a, sizeof a, "%s/%s", box, m->att);
        snprintf(dst, sizeof dst, "%s/%03d-%s", tr, seq, m->att);
        rep_copy_file(a, dst);
    }
}
static void rm_remove(const char *box, const char *msgpath, const repmsg *m)
{
    rm_trace(box, msgpath, m);
    if (m->att[0]) { char a[4300]; snprintf(a, sizeof a, "%s/%s", box, m->att); remove(a); }
    remove(msgpath);
}
static void rm_sent_ack(rmside *x, const repmsg *m)   /* the partner has our generations up to m's A */
{
    sqlite3 *s = x->d->db;
    int old = (int)rep_int(s, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    if (!m->na || !m->ga[0]) {                  /* the partner has none of ours (it did not know this replica): all again */
        if (m->kind == 8 && old) rep_x(s, "UPDATE main.MSysReplicas SET ISentGen = 0, ISentGuid = NULL WHERE ReplicaId = %Q", x->prep);
        return;
    }
    char now[24];
    rep_now(now);
    if ((int)m->na > old) {
        int32_t pn = (int32_t)rep_int(s, 0, "SELECT Nickname FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
        rep_gen_addnick(s, old, (int)m->na, pn);
    }
    rep_x(s, "UPDATE main.MSysReplicas SET ISentGen = %u, ISentGuid = %Q, LastExchange = %Q WHERE ReplicaId = %Q", m->na, m->ga, now, x->prep);
}
static int rm_take(rmside *x, const repmsg *m, const char *transp)
{
    int r = 0;
    if (m->att[0]) {
        char a[4300];
        snprintf(a, sizeof a, "%s/%s", x->mybox, m->att);
        for (int k = 0; k < 50 && !rep_file_exists(a); k++) jl_sleep(100);   /* (the database comes with the message) */
        r = rm_apply(x->d, &x->ri, m, a, transp);
        rep_info(x->d->db, &x->ri);
    }
    rm_sent_ack(x, m);
    x->d->jetbase = -1;
    db_export(x->d);
    return r;
}
static void rm_wingman(const char *box, const char *name)
{
    char p[4300], had[200] = "";
    snprintf(p, sizeof p, "%s/wingman.sgn", box);
    FILE *f = fopen(p, "rb");
    if (f) { size_t n = fread(had, 1, sizeof had - 1, f); had[n] = 0; fclose(f); if (!strcmp(had, name)) return; }
    f = fopen(p, "wb");
    if (f) { fwrite(name, 1, strlen(name) + 1, f); fclose(f); }
}

/* Synchronize Synchronizer, jrSyncModeIndirect: the target is the name of the partner's Synchronizer (MSysTranspAddress) */
static int rep_sync_indirect(ddb *d, const char *target, int type)
{
    (void)type;
    rmside x;
    memset(&x, 0, sizeof x);
    x.d = d;
    rep_info(d->db, &x.ri);
    sqlite3 *s = d->db;
    if (!s || !rhas_table(s, "MSysTranspAddress") || !target ||
        rep_int(s, 0, "SELECT 1 FROM main.MSysTranspAddress WHERE TransporterDescription = %Q COLLATE NOCASE", target) != 1) {
        dao_raise(3687, "DAO.Database", "Could not find Synchronizer in the MSysTranspAddress table.");
        return -1;
    }
    if (rep_own_sync(&x.me)) {
        dao_raise(3687, "DAO.Database", "Could not find Synchronizer in the MSysTranspAddress table.");
        return -1;
    }
    char *tid = rep_text(s, "SELECT TransporterId FROM main.MSysTranspAddress WHERE TransporterDescription = %Q COLLATE NOCASE", target);
    char *fa = rep_text(s, "SELECT FSAddress FROM main.MSysTranspAddress WHERE TransporterDescription = %Q COLLATE NOCASE", target);
    rep_guid_norm(tid ? tid : "", x.them.id);
    snprintf(x.them.name, sizeof x.them.name, "%s", target);
    snprintf(x.them.addr, sizeof x.them.addr, "%s", fa ? fa : "");
    free(tid); free(fa);
    char *pr = rep_text(s, "SELECT ReplicaId FROM main.MSysReplicas WHERE TransporterId = %Q AND ReplicaId <> %Q ORDER BY IFNULL(LastExchange, '') DESC LIMIT 1", x.them.id, x.ri.id);
    if (!pr || !x.them.addr[0]) {
        free(pr);
        dao_raise(3687, "DAO.Database", "Could not find Synchronizer in the MSysTranspAddress table.");
        return -1;
    }
    rep_guid_norm(pr, x.prep);
    free(pr);
    rep_register(s);
    rep_own_transp(d, &x.ri, &x.me);
    rep_guid_new(x.xid);
    srand((unsigned)time(0) ^ (unsigned)getpid() << 8);
    x.mybox = rm_local(x.me.addr);
    x.theirbox = rm_local(x.them.addr);
    rm_wingman(x.mybox, x.me.name);
    int r = rm_send(&x, 8, 7, 5, 0, 1);
    const char *to = vbos_getenv("LINBASIC_SYNC_TIMEOUT");
    long waitms = (to ? atol(to) : 120) * 1000L;
    int done = 0;
    for (long t = 0; !r && !done && t < waitms; ) {
        repmsg m;
        char mp[4300];
        if (rm_next(x.mybox, x.xid, x.ri.id, &m, mp, sizeof mp)) { jl_sleep(250); t += 250; continue; }
        jl_sleep(200);                          /* (its database is written before it) */
        if (m.kind == 8) {                      /* the partner's rows: ours back */
            r = rm_take(&x, &m, "YOUPICK /FS");
            rm_remove(x.mybox, mp, &m);
            if (!r && (type == 4 || type == 1 || type == 3)) r = rm_send(&x, 8, 3, 2, 1, 0);
            if (type == 2) done = 1;
        } else if (m.kind == 4 || m.kind == 5) {   /* the end (5: with the partner's rows) */
            r = rm_take(&x, &m, "YOUPICK /FS");
            rm_remove(x.mybox, mp, &m);
            done = 1;
        } else {                                /* 3: the partner's Synchronizer could not go on (a code of Jet's) */
            rm_remove(x.mybox, mp, &m);
            dao_raise(3687, "DAO.Database", "The Synchronizer '%s' ended the exchange (message %d).", x.them.name, m.kind);
            free(x.mybox); free(x.theirbox);
            return -1;
        }
        t = 0;
    }
    free(x.mybox); free(x.theirbox);
    if (!r && !done) {
        dao_raise(3687, "DAO.Database", "Could not find Synchronizer in the MSysTranspAddress table.");
        return -1;
    }
    if (d->tds) d->tds->loaded = 0;
    d->jetbase = -1;
    db_export(d);
    return r;
}

/* lbrdsd -Y: LinBASIC's Synchronizer for the replicas it manages - the exchanges the others begin (and the steps of
 * them): one pass over the dropbox, the number of messages it took */
int dao_rep_serve(const char **paths, int n)
{
    repsync me;
    if (rep_own_sync(&me)) return -1;
    char *box = rm_local(me.addr);
    rm_wingman(box, me.name);
    static int seeded;
    if (!seeded++) srand((unsigned)time(0) ^ (unsigned)getpid() << 8);
    int took = 0;
    for (int i = 0; i < n; i++) {
        vbobj o = db_open((dws *)vb_oid(dao_workspace0()), paths[i], 0, 0, "");
        if (!o) { if (vb_errpend) vb_err_clear_pending(); continue; }
        ddb *d = (ddb *)vb_oid(o);
        vb_oaddref(o);
        rmside x;
        memset(&x, 0, sizeof x);
        x.d = d;
        rep_info(d->db, &x.ri);
        x.me = me;
        x.mybox = box;
        repmsg m;
        char mp[4300];
        while (x.ri.on && !rm_next(box, 0, x.ri.id, &m, mp, sizeof mp)) {
            jl_sleep(200);
            snprintf(x.xid, 40, "%s", m.xid);
            snprintf(x.prep, 40, "%s", m.srcrep);
            snprintf(x.them.id, 40, "%s", m.srcsync);
            char *fa = rep_text(d->db, "SELECT FSAddress FROM main.MSysTranspAddress WHERE TransporterId = %Q", m.srcsync);
            snprintf(x.them.addr, sizeof x.them.addr, "%s", fa && *fa ? fa : m.ret);
            free(fa);
            x.theirbox = rm_local(x.them.addr);
            rep_register(d->db);
            rep_own_transp(d, &x.ri, &me);
            if (m.kind == 8 && m.st[0] == 7) {    /* the first (with the initiator's rows, or none): ours */
                rm_take(&x, &m, "FS/FS");
                rm_remove(box, mp, &m);
                rm_send(&x, 8, 6, 2, 1, 0);
            } else if (m.kind == 8) {           /* the initiator's rows: the end */
                rm_take(&x, &m, "FS/FS");
                rm_remove(box, mp, &m);
                rm_send(&x, 4, 0, 0, 0, 0);
            } else {
                rm_take(&x, &m, "FS/FS");
                rm_remove(box, mp, &m);
            }
            free(x.theirbox); x.theirbox = 0;
            took++;
            if (vb_errpend) vb_err_clear_pending();
        }
        d->jetbase = -1;
        db_close(d);
        vb_orelease(o);
        if (vb_errpend) vb_err_clear_pending();
    }
    free(box);
    return took;
}
