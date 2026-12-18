/* daorepmsg.inc - the indirect exchanges of a replica set (Phase 53 part 2, part 3): the messages of the Synchronizers
 * through their dropboxes, the engine of a message exchange (also of the Internet's, daorepnet.inc), included by
 * daorep.inc.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION).
 *
 * A message is repXXXX.msg (its header) and, when it brings rows, a Jet database with the rows of the generations it
 * brings and the replica set's system tables (MSysGenHistory, MSysReplicas, MSysTombstone, MSysTranspAddress ...),
 * without MSysRepInfo, MSysTableGuids and the properties of the database. The header, as Replication Manager 4.0's
 * Synchronizer writes it (VB6 oracle DEV-53 x1, i2: the FS transport; n1, n2: the Internet's, which has the part from
 * 0x274 only, 836 bytes):
 *   0x000 u32 the time (seconds)      0x004 u32 1464       0x008 "FileSystem" (UTF-16)       0x028 "01.00.001"
 *   0x048 the name of the database that comes with it (UTF-16; none without rows)
 *   0x254 GUID the sender's Synchronizer, 0x264 the receiver's                       (the FS transport's part)
 *   0x274 GUID the exchange
 *   0x294 the sender (Synchronizer, replica), 0x2b4 the receiver (Synchronizer, replica) - on the Internet both
 *         Synchronizers are the server's
 *   0x2d4 GUID A: the last generation of the receiver the sender has, 0x2e4 B: the last one of the sender's the receiver
 *         has, 0x304 C: the sender's last generation
 *   0x344 u8 the kind, u8 x3 the step; 0x348 u32 the generations of A, B, C when rows come (else 0), C
 *   0x364 u32 the exchange's type (4 both ways, 1 export, 2 import); 0x372 0x40 (FS) / 0x10 (Internet); 0x376 the same
 *         but in the first message; 0x379 0x10 in the first message (FS); 0x380 (Internet) the check (rm_crc)
 *   0x3b0 the sender's dropbox (UTF-16, 260 characters)
 * The kinds and steps (i2 and n2 agree): the initiator sends 8 "07 00 03" with its rows (both ways), 8 "03 00 03" (an
 * export) or 8 "05 00 01" without rows (an import); the partner takes the rows and answers 8 "04 00 02" with its own
 * (or "04 00 00" without a database when it has no generation the initiator lacks), or 4 after an export; the
 * initiator ends with 4 - or, when the partner's rows made it record conflicts, sends 8 "03 00 02" with the generation
 * of them and the partner ends with 4. An Internet server that does not know the replica answers 5 with its
 * MSysGenHistory and MSysOthersHistory; the client then says what each has of the other (6 "01 00 00"), the server sends
 * its rows (8 "06 00 02"), the client its own (8 "03 00 02"), and when generations come without their rows the server
 * asks for them again (8 "02 00 10", the client 8 "03 00 12"). 3: an error (0x368 a reason, 0x36c Jet's code).
 * The generations (VB6 oracle DEV-53 i2, n2): each side puts its own changes in a generation of its own before it
 * takes the other's; each generation it receives (MSysGenHistory GuidSrc: where it was made) that it has not yet becomes
 * one of its own (GuidSrc kept, Nicknames the sender's and its own); the rows of the generations it got from the partner
 * do not go back to it, and in the database of a message a generation whose rows are not in it has the Date 0. When the
 * rows of both sides changed, the winner (the higher Priority, then the lower ReplicaId) is taken by the one whose row
 * lost: it records the conflict (<table>_Conflict, MSysConflicts) and puts the winning row, with the merged lineage, in a
 * new generation of its own that goes to the other; the winner keeps its row. The MSysExchangeLog of each side: one row
 * for the exchange (RowsSent: the rows of the replicated tables in the messages it sent, not the conflict rows).
 * Each side's Synchronizer is the program that manages its replica: LinBASIC's is the program itself (Synchronize ...
 * jrSyncModeIndirect waits for the answers) or lbrdsd -Y (the exchanges others begin). The name, the dropbox and the
 * GUID of LinBASIC's Synchronizer: the environment (LINBASIC_SYNCHRONIZER, LINBASIC_DROPBOX as the others reach it,
 * LINBASIC_SYNCHRONIZER_ID; LINBASIC_UNCMAP '\\server\share=/folder;...' the folders here of Windows' names). */

#include <dirent.h>                             /* (the dropboxes; mingw-w64 has it too) */
#ifdef _WIN32
#include <process.h>
#endif
#define RM_SIZE 1464
#define RM_INET 0x274                           /* (an Internet message: the header from here, 836 bytes) */
typedef struct repmsg repmsg;
static void rm_trace(const char *box, const char *msgpath, const repmsg *m);
static uint32_t rm_get32(const unsigned char *b) { return b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24; }
struct repmsg {
    char srcsync[40], dstsync[40], xid[40], srcrep[40], dstrep[40];
    char ga[40], gb[40], gc[40];
    int kind; unsigned char st[3];
    uint32_t na, nb, nc, nd;
    int xtype;                                  /* the exchange's type (4, 1, 2) */
    int inet;                                   /* an Internet message */
    int err1, err2;                             /* (3: the reason, the code) */
    char att[80];                               /* the database that comes with it ("" none) */
    char ret[300];                              /* the sender's dropbox */
};

static void rm_w16(unsigned char *b, int off, int cap, const char *s)
{
    for (int i = 0; s && s[i] && 2 * i + 1 < cap; i++) { b[off + 2 * i] = (unsigned char)s[i]; b[off + 2 * i + 1] = 0; }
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

/* the check of an Internet message (0x380: CRC-16, polynomial 0x8005, of its 836 bytes with this field 0; the
 * Internet Synchronizer ignores a message whose check is wrong - VB6 oracle DEV-53 n2) */
static uint32_t rm_crc(const unsigned char *p, int n)
{
    uint32_t a = 0;
    while (n-- > 0) {
        unsigned c = ((a >> 8) ^ *p++) & 0xff;
        for (int k = 0; k < 8; k++) { a <<= 1; if (c & 0x80) a ^= 0x8005; c = (c << 1) & 0xff; }
    }
    return a & 0xffff;
}

/* the header of a message in b (RM_SIZE bytes; an Internet one from RM_INET) */
static void rm_fill(unsigned char *b, const repmsg *m, int first)
{
    memset(b, 0, RM_SIZE);
    if (!m->inet) {
        put32(b, (uint32_t)time(0));
        put32(b + 4, RM_SIZE);
        rm_w16(b, 0x08, 0x20, "FileSystem");
        rm_w16(b, 0x28, 0x1a, "01.00.001");
        if (m->att[0]) rm_w16(b, 0x48, 0x200, m->att);
        rm_wguid(b, 0x254, m->srcsync); rm_wguid(b, 0x264, m->dstsync);
        static const unsigned char pat[8] = { 0x69, 0x52, 0xad, 0x67, 0xf3, 0xd5, 0xe1, 0xe6 };
        for (int i = 0; i < 5; i++) memcpy(b + 0x388 + 8 * i, pat, 8);
        rm_w16(b, 0x3b0, 520, m->ret);
    }
    rm_wguid(b, 0x274, m->xid);
    rm_wguid(b, 0x294, m->srcsync); rm_wguid(b, 0x2a4, m->srcrep);
    rm_wguid(b, 0x2b4, m->dstsync); rm_wguid(b, 0x2c4, m->dstrep);
    rm_wguid(b, 0x2d4, m->ga); rm_wguid(b, 0x2e4, m->gb); rm_wguid(b, 0x304, m->gc);
    b[0x344] = (unsigned char)m->kind; b[0x345] = m->st[0]; b[0x346] = m->st[1]; b[0x347] = m->st[2];
    put32(b + 0x348, m->na); put32(b + 0x34c, m->nb); put32(b + 0x350, m->nc); put32(b + 0x354, m->nd);
    put32(b + 0x364, (uint32_t)(m->xtype ? m->xtype : 4));
    if (m->kind == 3) { put32(b + 0x368, (uint32_t)m->err1); put32(b + 0x36c, (uint32_t)m->err2); }
    unsigned char fl = m->inet ? 0x10 : 0x40;
    b[0x372] = fl;
    if (first) { if (!m->inet) b[0x379] = 0x10; } else b[0x376] = fl;
    if (m->inet) put32(b + 0x380, rm_crc(b + RM_INET, RM_SIZE - RM_INET));
}
static int rm_write(const char *path, const repmsg *m, int first)
{
    unsigned char b[RM_SIZE];
    rm_fill(b, m, first);
    char tmp[4200];
    snprintf(tmp, sizeof tmp, "%s.part", path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return -1;
    int off = m->inet ? RM_INET : 0, n = RM_SIZE - off;
    int r = fwrite(b + off, 1, (size_t)n, f) == (size_t)n ? 0 : -1;
    if (fclose(f)) r = -1;
    if (!r) { remove(path); r = rename(tmp, path); }
    if (r) remove(tmp);
    return r;
}
static int rm_read(const char *path, repmsg *m)
{
    unsigned char b[RM_SIZE];
    memset(m, 0, sizeof *m);
    memset(b, 0, sizeof b);
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    size_t n = fread(b, 1, sizeof b, f);
    fclose(f);
    if (n == RM_SIZE - RM_INET) {               /* (an Internet message: the part from 0x274) */
        memmove(b + RM_INET, b, n);
        memset(b, 0, RM_INET);
        m->inet = 1;
        uint32_t ck = rm_get32(b + 0x380);
        memset(b + 0x380, 0, 4);
        if (ck != rm_crc(b + RM_INET, (int)n)) return -1;
    } else if (n != sizeof b || rm_get32(b + 4) != RM_SIZE) return -1;
    rm_rguid(b, 0x294, m->srcsync); rm_rguid(b, 0x2b4, m->dstsync); rm_rguid(b, 0x274, m->xid);
    rm_rguid(b, 0x2a4, m->srcrep); rm_rguid(b, 0x2c4, m->dstrep);
    rm_rguid(b, 0x2d4, m->ga); rm_rguid(b, 0x2e4, m->gb); rm_rguid(b, 0x304, m->gc);
    m->kind = b[0x344]; m->st[0] = b[0x345]; m->st[1] = b[0x346]; m->st[2] = b[0x347];
    m->na = rm_get32(b + 0x348); m->nb = rm_get32(b + 0x34c); m->nc = rm_get32(b + 0x350); m->nd = rm_get32(b + 0x354);
    m->xtype = (int)rm_get32(b + 0x364);
    m->err1 = (int)rm_get32(b + 0x368); m->err2 = (int)rm_get32(b + 0x36c);
    if (!m->inet) {
        if (!m->srcsync[0]) rm_rguid(b, 0x254, m->srcsync);
        if (!m->dstsync[0]) rm_rguid(b, 0x264, m->dstsync);
        /* (the name of the database: a message without one leaves whatever the memory had there) */
        char a[80];
        rm_r16(b, 0x48, 0x40, a, sizeof a);
        size_t al = strlen(a);
        if (al > 4 && !strncasecmp(a, "rep", 3) && !strcasecmp(a + al - 4, ".mdb")) snprintf(m->att, sizeof m->att, "%s", a);
        rm_r16(b, 0x3b0, 520, m->ret, sizeof m->ret);
    }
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
/* the Internet addresses of LinBASIC's Synchronizer (lbrdsd -Y -w): LINBASIC_INET_ADDRESS (host[:port] as clients reach
 * it), LINBASIC_INET_DROPBOX, LINBASIC_INET_SCRIPTS (the aliases: repdrop, msrepl) */
static const char *rm_inet_addr(void) { return vbos_getenv("LINBASIC_INET_ADDRESS"); }
static const char *rm_inet_drop(void) { const char *v = vbos_getenv("LINBASIC_INET_DROPBOX"); return v && *v ? v : "repdrop"; }
static const char *rm_inet_scripts(void) { const char *v = vbos_getenv("LINBASIC_INET_SCRIPTS"); return v && *v ? v : "msrepl"; }
/* the replica is managed by this Synchronizer: its address in MSysTranspAddress (and its Internet addresses when it is an
 * Internet Synchronizer), its TransporterId in MSysReplicas (they go to the others with the rows) */
static void rep_own_transp(ddb *d, const repinfo *ri, const repsync *me)
{
    sqlite3 *s = d->db;
    if (!rhas_table(s, "MSysTranspAddress")) return;
    const char *ia = rm_inet_addr();
    int http = ia && *ia;
    /* (a row of a replicated system table: in the next generation, with a lineage of this replica's) */
    int had = (int)rep_int(s, 0, "SELECT 1 FROM main.MSysTranspAddress WHERE TransporterId = %Q", me->id) == 1;
    unsigned char lin[16] = { 0 };
    rep_quiet++;
    if (!had) {
        rep_x(s, "INSERT INTO main.MSysTranspAddress (TransporterId, TransporterDescription, FSAddress, FSEnable, PublicFlag, Defunct, CMCEnable, "
                 "HTTPEnable, InternetAddress, InternetDropbox, HttpScriptsFolder, s_Generation, Gen_FSAddress) VALUES (%Q, %Q, %Q, -1, -1, 0, 0, %d, "
                 "%Q, %Q, %Q, 0, 0)", me->id, me->name, me->addr, http ? -1 : 0, http ? ia : 0, http ? rm_inet_drop() : 0, http ? rm_inet_scripts() : 0);
        put32(lin, (uint32_t)ri->nick); put32(lin + 4, 2);
        sqlite3_stmt *u = rep_q(s, "UPDATE main.MSysTranspAddress SET s_Lineage = ?1 WHERE TransporterId = %Q", me->id);
        if (u) { sqlite3_bind_blob(u, 1, lin, rep_v3 ? 8 : 16, SQLITE_TRANSIENT); sqlite3_step(u); }
        sqlite3_finalize(u);
    } else if (rep_int(s, 0, "SELECT 1 FROM main.MSysTranspAddress WHERE TransporterId = %Q AND FSAddress = %Q AND TransporterDescription = %Q "
                           "AND s_Lineage IS NOT NULL AND (%d = 0 OR (InternetAddress = %Q AND InternetDropbox = %Q AND HttpScriptsFolder = %Q "
                           "AND HTTPEnable <> 0))", me->id, me->addr, me->name, http, http ? ia : "", rm_inet_drop(), rm_inet_scripts()) != 1) {
        if (http)
            rep_x(s, "UPDATE main.MSysTranspAddress SET FSAddress = %Q, TransporterDescription = %Q, FSEnable = -1, HTTPEnable = -1, InternetAddress = %Q, "
                     "InternetDropbox = %Q, HttpScriptsFolder = %Q, s_Generation = 0, Gen_FSAddress = 0 WHERE TransporterId = %Q",
                  me->addr, me->name, ia, rm_inet_drop(), rm_inet_scripts(), me->id);
        else
            rep_x(s, "UPDATE main.MSysTranspAddress SET FSAddress = %Q, TransporterDescription = %Q, FSEnable = -1, s_Generation = 0, Gen_FSAddress = 0 "
                     "WHERE TransporterId = %Q", me->addr, me->name, me->id);
        rep_x(s, "UPDATE main.MSysTranspAddress SET s_Lineage = lb_rep_bump(s_Lineage, %d) WHERE TransporterId = %Q", ri->nick, me->id);
    }
    rep_quiet--;
    char *t = rep_text(s, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", ri->id);
    char tg[40] = "";
    if (t) rep_guid_norm(t, tg);
    free(t);
    if (strcasecmp(tg, me->id)) rep_x(s, "UPDATE main.MSysReplicas SET TransporterId = %Q WHERE ReplicaId = %Q", me->id, ri->id);
}

/* ---------------------------------------------------------------- one side of an exchange of messages */
typedef struct rmx {
    ddb *d; repinfo ri;
    char prep[40];                              /* the partner's replica */
    int32_t pnick;
    char xid[40];
    int type, here;                             /* the exchange's type (4, 1, 2); begun here */
    const char *transp, *atransp;               /* MSysExchangeLog: TransportType, ActualTransportType */
    int ins, upd, del, sent, tomb, side, errs;  /* (the counts of the exchange, all its messages) */
    int sentupto;                               /* the last generation whose rows went in a message of this exchange */
    int restamp;                                /* the last message taken made conflicts here (their generation is due) */
    int missing;                                /* it had generations without their rows */
    int rows;                                   /* it brought generations this replica had not */
    char start[24];
} rmx;
static int rm_sched;                            /* (an exchange of a schedule: daorepsched.inc) */

static int rm_dated(const char *dt)            /* (a Date of MSysGenHistory that is not 0) */
{
    if (dt && dt[0] == 1) dt++;                 /* (LinBASIC's mark of a date) */
    return dt && strcmp(dt, "1900") > 0;
}
static void rmx_init(rmx *x, ddb *d, const char *prep, const char *xid, int type, int here, const char *transp, const char *atransp)
{
    memset(x, 0, sizeof *x);
    x->d = d;
    rep_info(d->db, &x->ri);
    rep_guid_norm(prep, x->prep);
    x->pnick = (int32_t)rep_int(d->db, 0, "SELECT Nickname FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    snprintf(x->xid, sizeof x->xid, "%s", xid);
    x->type = type ? type : 4;
    x->here = here;
    x->transp = transp; x->atransp = atransp;
    rep_now(x->start);
    /* (an exchange begun before, by another message: its counts so far) */
    sqlite3_stmt *st = rhas_table(d->db, "MSysExchangeLog") ?
        rep_q(d->db, "SELECT RowsInserted, RowsUpdated, RowsDeleted, RowsSent, TombstonesSent, SideTableRows, ErrorsGenerated, StartTime "
                     "FROM main.MSysExchangeLog WHERE ExchangeID = %Q", x->xid) : 0;
    if (st && sqlite3_step(st) == SQLITE_ROW) {
        x->ins = sqlite3_column_int(st, 0); x->upd = sqlite3_column_int(st, 1); x->del = sqlite3_column_int(st, 2);
        x->sent = sqlite3_column_int(st, 3); x->tomb = sqlite3_column_int(st, 4); x->side = sqlite3_column_int(st, 5);
        x->errs = sqlite3_column_int(st, 6);
        if (sqlite3_column_text(st, 7)) snprintf(x->start, sizeof x->start, "%s", sqlite3_column_text(st, 7));
    }
    sqlite3_finalize(st);
}
/* the exchange's row of MSysExchangeLog (Status 1 while it goes on, 2 done, 3 failed) */
static void rmx_log(rmx *x, int status)
{
    sqlite3 *s = x->d->db;
    if (!rhas_table(s, "MSysExchangeLog")) return;
    char now[24];
    rep_now(now);
    char *rta = rep_text(s, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    int sendgen = (int)rep_int(s, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    if (rep_int(s, 0, "SELECT 1 FROM main.MSysExchangeLog WHERE ExchangeID = %Q", x->xid) == 1)
        rep_x(s, "UPDATE main.MSysExchangeLog SET Status = %d, LastCommunication = %Q, SendGen = %d, RowsInserted = %d, RowsDeleted = %d, "
                 "RowsUpdated = %d, RowsSent = %d, TombstonesSent = %d, ErrorsGenerated = %d, SideTableRows = %d WHERE ExchangeID = %Q",
              status, now, sendgen, x->ins, x->del, x->upd, x->sent, x->tomb, x->errs, x->side, x->xid);
    else
        rep_x(s, "INSERT INTO main.MSysExchangeLog (ExchangeID, RemoteNickname, TransporterId, InitiatedHere, Scheduled, ExchangeType, Status, "
                 "TransportType, ActualTransportType, StartTime, LastCommunication, SendGen, SchemaVersion, TableCount, RowsInserted, RowsDeleted, "
                 "RowsUpdated, RowsSent, TombstonesSent, ErrorsGenerated, SideTableRows, SchemaChangesSent, SchemaChangesReceived) VALUES "
                 "(%Q, %d, %Q, %d, %d, %d, %d, %Q || %s, %Q, %Q, %Q, %d, %d, 0, %d, %d, %d, %d, %d, %d, %d, 0, 0)",
              x->xid, x->pnick, rta ? rta : "{00000000-0000-0000-0000-000000000000}", x->here ? -1 : 0,
              (x->type & 0x20000) ? -1 : 0, x->type, status, x->transp,
              !strcmp(x->transp, "YOUPICK") ? "char(0)" : "''", x->atransp,
              x->start, now, sendgen, rep_sch_max(s), x->ins, x->del, x->upd, x->sent, x->tomb, x->errs, x->side);
    free(rta);
}

/* ---------------------------------------------------------------- the database of a message */
static const char *rm_skip_tables[] = { "MSysRepInfo", "MSysTableGuids", "MSysOthersHistory", "MSysExchangeLog", "MSysSchemaProb",
                                        "MSysRepLock", 0 };
static void rm_drop_table(sqlite3 *s, const char *t)
{
    rep_x(s, "DROP TABLE IF EXISTS main.\"%w\"", t);
    rep_x(s, "DELETE FROM main.MSysLB_Tables WHERE name = %Q", t);
    rep_x(s, "DELETE FROM main.MSysLB_Fields WHERE tbl = %Q", t);
    rep_x(s, "DELETE FROM main.MSysLB_Indexes WHERE tbl = %Q", t);
    rep_x(s, "DELETE FROM main.MSysLB_RawProps WHERE obj = %Q", t);
    rep_x(s, "DELETE FROM main.MSysLB_Properties WHERE obj = %Q", t);
}
static int rm_side_table(sqlite3 *s, const char *t)   /* a conflict table or MSysConflicts (not counted as rows sent) */
{
    size_t n = strlen(t);
    return !strcasecmp(t, "MSysConflicts") || (n > 9 && !strcasecmp(t + n - 9, "_Conflict") &&
           rep_int(s, 0, "SELECT 1 FROM main.MSysSideTables WHERE SideTable = %Q", t) == 1) || (n > 9 && !strcasecmp(t + n - 9, "_Conflict"));
}
/* a generation the partner pnick has already (its Nickname in the Nicknames: it came from there, or went there) */
static int rm_partner_has(const unsigned char *nb, int n, int32_t pnick)
{
    for (int i = 0; pnick && nb && i + 4 <= n; i += 4) if ((int32_t)rm_get32(nb + i) == pnick) return 1;
    return 0;
}
/* the database of a message to the partner: MSysGenHistory from the generation hw (Date 0 there), the rows of the
 * generations after it - not those of the generations the partner sent, nor (unless full) those an earlier message of
 * the exchange took (their Date 0); the replicated tables that have rows. 1 when it has no generation after hw (no
 * file), 0 written, -1 */
static int rm_build(rmx *x, int hw, int full, const char *out)
{
    ddb *d = x->d;
    sqlite3 *D = d->db;
    int last = (int)rep_int(D, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    if (last <= hw) return 1;
    char tmp[4200];
    snprintf(tmp, sizeof tmp, "%s.lbdb.part", out);
    remove(tmp);
    if (rep_x(D, "VACUUM main INTO %Q", tmp) != SQLITE_OK) return -1;
    sqlite3 *s = 0;
    if (sqlite3_open_v2(tmp, &s, SQLITE_OPEN_READWRITE, 0) != SQLITE_OK) { sqlite3_close(s); remove(tmp); return -1; }
    jet_register(s);
    /* the generations whose rows stay out: the partner's, those already sent in this exchange */
    rep_x(s, "CREATE TEMP TABLE lb_out (g INTEGER PRIMARY KEY)");
    sqlite3_stmt *gs = rep_q(D, "SELECT s_Generation, Nicknames FROM main.MSysGenHistory WHERE s_Generation > %d", hw);
    while (gs && sqlite3_step(gs) == SQLITE_ROW) {
        int g = sqlite3_column_int(gs, 0);
        if (!full && (g <= x->sentupto || rm_partner_has(sqlite3_column_blob(gs, 1), sqlite3_column_bytes(gs, 1), x->pnick)))
            rep_x(s, "INSERT OR IGNORE INTO temp.lb_out VALUES (%d)", g);
    }
    sqlite3_finalize(gs);
    reptab *tt;
    int n = rep_tables(s, &tt, 1), nrows = 0, ntomb = 0;
    for (int i = 0; i < n; i++) {
        int skip = 0;
        for (int k = 0; rm_skip_tables[k]; k++) if (!strcasecmp(tt[i].name, rm_skip_tables[k])) skip = 1;
        if (skip || !rep_has_field(s, tt[i].name, "s_Generation")) continue;
        rep_x(s, "DELETE FROM main.\"%w\" WHERE s_Generation <= %d OR s_Generation IN (SELECT g FROM temp.lb_out)", tt[i].name, hw);
        int k = (int)rep_int(s, 0, "SELECT COUNT(*) FROM main.\"%w\"", tt[i].name);
        if (!rm_side_table(s, tt[i].name)) nrows += k;
    }
    rep_x(s, "DELETE FROM main.MSysTombstone WHERE s_Generation <= %d OR s_Generation IN (SELECT g FROM temp.lb_out)", hw);
    ntomb = (int)rep_int(s, 0, "SELECT COUNT(*) FROM main.MSysTombstone");
    rep_x(s, "DELETE FROM main.MSysGenHistory WHERE s_Generation < %d", hw);
    char z[24];
    jet_date_text(0, z);
    rep_x(s, "UPDATE main.MSysGenHistory SET [Date] = %Q WHERE s_Generation = %d OR s_Generation IN (SELECT g FROM temp.lb_out)", z, hw);
    /* (the conflict tables without rows stay at home; the replicated tables without rows too) */
    for (int i = 0; i < n; i++) {
        if (!strcasecmp(tt[i].name, "MSysGenHistory") || !strcasecmp(tt[i].name, "MSysReplicas") || !strcasecmp(tt[i].name, "MSysSchChange") ||
            !strcasecmp(tt[i].name, "MSysConflicts") || !strcasecmp(tt[i].name, "MSysSideTables")) continue;
        int skip = 0;
        for (int k = 0; rm_skip_tables[k]; k++) if (!strcasecmp(tt[i].name, rm_skip_tables[k])) skip = 1;
        if (skip) continue;
        if (rep_int(s, 0, "SELECT COUNT(*) FROM main.\"%w\"", tt[i].name) == 0) rm_drop_table(s, tt[i].name);
    }
    rep_tables_free(tt, n);
    sqlite3_stmt *ct = rep_q(s, "SELECT name FROM main.sqlite_master WHERE type = 'table' AND name LIKE '%%\\_Conflict' ESCAPE '\\'");
    char **cn = 0; int nc = 0;
    while (ct && sqlite3_step(ct) == SQLITE_ROW) { cn = realloc(cn, sizeof(char *) * (size_t)(nc + 1)); cn[nc++] = strdup((const char *)sqlite3_column_text(ct, 0)); }
    sqlite3_finalize(ct);
    for (int i = 0; i < nc; i++) {
        if (rep_int(s, 0, "SELECT COUNT(*) FROM main.\"%w\"", cn[i]) == 0) rm_drop_table(s, cn[i]);
        free(cn[i]);
    }
    free(cn);
    if (!nrows && !ntomb) rm_drop_table(s, "MSysTombstone");
    for (int k = 0; rm_skip_tables[k]; k++) rm_drop_table(s, rm_skip_tables[k]);
    if (rhas_table(s, "MSysSchChange")) {
        rep_x(s, "DELETE FROM main.MSysSchChange");
        rep_x(s, "INSERT INTO main.MSysSchChange (SchemaGuid, SchemaVersion, Type) VALUES ('{00000000-0000-0000-0000-000000000000}', 0, 0)");
    }
    rep_x(s, "DELETE FROM main.MSysLB_RawProps WHERE kind = 'D'");
    rep_x(s, "DELETE FROM main.MSysLB_Properties WHERE kind = 'D'");
    rep_x(s, "DROP TABLE temp.lb_out");
    char err[512];
    int r = mdb_export(s, out, err, sizeof err);
    sqlite3_close(s);
    remove(tmp);
    if (r) { fprintf(stderr, "LinBASIC: %s was not written: %s\n", out, err); return -1; }
    x->sent += nrows; x->tomb += ntomb;
    if (last > x->sentupto) x->sentupto = last;
    if (x->pnick) rep_gen_addnick(D, hw, last, x->pnick);   /* (they go there: VB6 oracle DEV-53 n2) */
    return 0;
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

/* a message's database opened as a replica (what Jet's message has not - the replica set's tables, the sender's
 * ReplicaId - from d): the object (released by rm_db_close), 0 */
static vbobj rm_db_open(ddb *d, const repmsg *m, const char *mdb, char *tmp, int cap)
{
    const char *td = vbos_getenv("TMPDIR");
#ifdef _WIN32
    if (!td) td = vbos_getenv("TEMP");
    if (!td) td = ".";
#else
    if (!td) td = "/tmp";
#endif
    snprintf(tmp, (size_t)cap, "%s/lbrepmsg-%d-%u.mdb", td, (int)getpid(), (unsigned)rand());
    if (rep_copy_file(mdb, tmp)) return 0;
    d->jetbase = -1;
    db_export(d);
    vbobj o = db_open((dws *)vb_oid(dao_workspace0()), tmp, 0, 0, "");
    if (!o) { remove(tmp); return 0; }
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
    return o;
}
static void rm_db_close(vbobj o, const char *tmp)
{
    ddb *p = (ddb *)vb_oid(o);
    p->jetbase = -1;
    p->ro = 1;                                  /* (the copy is not written back) */
    db_close(p);
    vb_orelease(o);
    char lb[4300];
    snprintf(lb, sizeof lb, "%s.lbdb", tmp); remove(lb);
    snprintf(lb, sizeof lb, "%s.lbdb-lock", tmp); remove(lb);
    snprintf(lb, sizeof lb, "%s.lbdb-journal", tmp); remove(lb);
    remove(tmp);
}

/* the rows of a message (its database mdb) into x's replica: one generation of its own for each generation it had not
 * (in their order), the conflicts whose winner came; x->rows, x->restamp, x->missing */
static int rmx_take(rmx *x, const repmsg *m, const char *mdb)
{
    ddb *d = x->d;
    char tmp[4200];
    vbobj o = rm_db_open(d, m, mdb, tmp, sizeof tmp);
    if (!o) return -1;
    ddb *p = (ddb *)vb_oid(o);
    sqlite3 *P = p->db, *D = d->db;
    repinfo pi;
    rep_info(P, &pi);
    if (!pi.nick) pi.nick = (int32_t)rep_int(P, 0, "SELECT Nickname FROM main.MSysReplicas WHERE ReplicaId = %Q COLLATE NOCASE", m->srcrep);
    if (!pi.nick) pi.nick = x->pnick;
    rep_register(D); rep_register(P);
    rep_merge_replicas(P, D);                   /* (the replicas the sender knows) */
    if (!x->pnick) x->pnick = (int32_t)rep_int(D, 0, "SELECT Nickname FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    x->restamp = 0; x->missing = 0; x->rows = 0;
    /* the conflict tables the sender has: here too */
    reptab *tt;
    int n = rep_tables(P, &tt, 1);
    for (int i = 0; i < n; i++) {
        char ct[300];
        snprintf(ct, sizeof ct, "%s_Conflict", tt[i].name);
        if (!tt[i].sys && rhas_table(P, ct) && !rhas_table(D, ct) && rhas_table(D, tt[i].name)) rep_conflict_table(d, tt[i].name, tt[i].guid);
    }
    sqlite3_stmt *gs = rep_q(P, "SELECT s_Generation, GuidSrc, GuidLocal, Nicknames, [Date] FROM main.MSysGenHistory WHERE s_Generation > %u "
                                "ORDER BY s_Generation", m->nb);
    while (gs && sqlite3_step(gs) == SQLITE_ROW) {
        int g = sqlite3_column_int(gs, 0);
        char src[40] = "", loc[40] = "";
        rep_guid_norm((const char *)sqlite3_column_text(gs, 1), src);
        rep_guid_norm((const char *)sqlite3_column_text(gs, 2), loc);
        if (!src[0]) continue;
        if (rep_int(D, 0, "SELECT 1 FROM main.MSysGenHistory WHERE GuidSrc = %Q COLLATE NOCASE OR GuidLocal = %Q COLLATE NOCASE", src, src) == 1) continue;
        if (!rm_dated((const char *)sqlite3_column_text(gs, 4))) { x->missing = 1; break; }   /* (its rows are not here: Date 0) */
        /* a generation of its own for it */
        int L = (int)rep_int(D, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory") + 1;
        char gl[40], now[24];
        rep_guid_new(gl);
        rep_now(now);
        unsigned char nb[1100];
        int nn = sqlite3_column_bytes(gs, 3);
        int k = rep_nickset((const unsigned char *)sqlite3_column_blob(gs, 3), nn > 1024 ? 1024 : nn, x->ri.nick, rep_nickw, nb);
        sqlite3_stmt *ins = rep_q(D, "INSERT INTO main.MSysGenHistory (GuidSrc, GuidLocal, s_Generation, Nicknames, [Date]) VALUES (%Q, %Q, %d, ?1, %Q)",
                                  src, gl, L, now);
        if (ins) { sqlite3_bind_blob(ins, 1, nb, k, SQLITE_TRANSIENT); sqlite3_step(ins); }
        sqlite3_finalize(ins);
        rep_x(D, "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (%d, %Q, %d, %Q)", g, loc[0] ? loc : src, pi.nick, now);
        repex e;
        memset(&e, 0, sizeof e);
        e.a = p; e.b = d; e.ai = &pi; e.bi = &x->ri;
        e.hw = g - 1; e.hi = g; e.gb = L; snprintf(e.gbguid, sizeof e.gbguid, "%s", gl);
        e.ga = g; e.gaguid = loc[0] ? loc : src;
        e.msg = 1;
        for (int i = 0; i < n; i++) {
            int c0[4] = { e.ins, e.upd, e.del, e.side };
            rep_send_table(&e, &tt[i], 0);
            if (rm_side_table(P, tt[i].name)) { e.ins = c0[0]; e.upd = c0[1]; e.del = c0[2]; }
        }
        rep_send_tombstones(&e);
        free(e.merge);
        x->ins += e.ins; x->upd += e.upd; x->del += e.del; x->errs += e.errs; x->side += e.side;
        x->restamp += e.restamp;
        x->rows = 1;
    }
    sqlite3_finalize(gs);
    rep_tables_free(tt, n);
    rep_copy_conflicts(P, D);
    /* the sender's last generation (C) is in its history here too, also when its rows were here already (VB6 oracle
     * DEV-53 n2: what a copy of the sender then says the server has of it) */
    if (!x->missing && m->nd && m->gc[0] && pi.nick && rep_int(D, 0, "SELECT 1 FROM main.MSysOthersHistory WHERE GuidLocal = %Q COLLATE NOCASE", m->gc) != 1) {
        char now[24];
        rep_now(now);
        rep_x(D, "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (%u, %Q, %d, %Q)", m->nd, m->gc, pi.nick, now);
    }
    rm_db_close(o, tmp);
    d->jetbase = -1;
    db_export(d);
    if (d->tds) d->tds->loaded = 0;
    return 0;
}

/* what the partner says it has (A: of this replica's generations) and what came (C, when its rows came) */
static void rmx_acks(rmx *x, const repmsg *m, int rows)
{
    sqlite3 *s = x->d->db;
    char now[24];
    rep_now(now);
    if (!x->pnick) x->pnick = (int32_t)rep_int(s, 0, "SELECT Nickname FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    int old = (int)rep_int(s, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    if (m->na && m->ga[0] && (int)m->na >= old) {
        if ((int)m->na > old && x->pnick) rep_gen_addnick(s, old, (int)m->na, x->pnick);
        rep_x(s, "UPDATE main.MSysReplicas SET ISentGen = %u, ISentGuid = %Q WHERE ReplicaId = %Q", m->na, m->ga, x->prep);
    }
    if (rows && m->nd && m->gc[0])
        rep_x(s, "UPDATE main.MSysReplicas SET IRecGen = %u, IRecGuid = %Q WHERE ReplicaId = %Q", m->nd, m->gc, x->prep);
    rep_x(s, "UPDATE main.MSysReplicas SET LastExchange = %Q WHERE ReplicaId = %Q", now, x->prep);
}
/* a message of x: A, B, C from its MSysReplicas and generations */
static void rmx_hdr(rmx *x, repmsg *m, int kind, int s0, int s1, int s2)
{
    sqlite3 *s = x->d->db;
    char *t;
    m->kind = kind; m->st[0] = (unsigned char)s0; m->st[1] = (unsigned char)s1; m->st[2] = (unsigned char)s2;
    snprintf(m->xid, 40, "%s", x->xid);
    snprintf(m->srcrep, 40, "%s", x->ri.id); snprintf(m->dstrep, 40, "%s", x->prep);
    m->xtype = x->type;
    m->na = (uint32_t)rep_int(s, 0, "SELECT IRecGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    t = rep_text(s, "SELECT IRecGuid FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    m->ga[0] = 0;
    if (t && m->na) rep_guid_norm(t, m->ga);
    free(t);
    m->nb = (uint32_t)rep_int(s, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    t = rep_text(s, "SELECT ISentGuid FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    m->gb[0] = 0;
    if (t && m->nb) rep_guid_norm(t, m->gb);
    free(t);
    m->nd = (uint32_t)rep_int(s, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    t = rep_gen_guid(s, (int)m->nd);
    m->gc[0] = 0;
    if (t) rep_guid_norm(t, m->gc);
    free(t);
    m->nc = 0;
}

/* ---------------------------------------------------------------- the steps of an exchange */
/* the partner's answer to the message m (its database mdb, 0 none): *out (kind 0: no answer), its database written to
 * outdb (outdb[0] 0 when none) */
static int rmx_answer(rmx *x, const repmsg *m, const char *mdb, repmsg *out, char *outdb)
{
    memset(out, 0, sizeof *out);
    out->inet = m->inet;
    sqlite3 *s = x->d->db;
    int status = 1;
    char db[4200];
    snprintf(db, sizeof db, "%s", outdb);
    outdb[0] = 0;
    rep_register(s);
    if (m->kind == 8) {
        int first = m->st[0] == 7 || m->st[0] == 5 || (m->st[0] == 3 && m->st[2] == 3);
        if (first) rep_close_gen(s, &x->ri);   /* (its own changes first: VB6 oracle DEV-53 i2) */
        if (mdb && *mdb) rmx_take(x, m, mdb);
        rmx_acks(x, m, mdb && *mdb && !x->missing);
        if (x->missing) {                       /* generations without their rows: again, with them */
            rmx_hdr(x, out, 8, 2, 0, 0x10);
        } else {
            if (x->restamp) rep_close_gen(s, &x->ri);
            if ((m->st[0] == 3 && !first) || (x->type & 0xffff) == 1) { rmx_hdr(x, out, 4, 0, 0, 0); status = 2; }
            else {
                int r = rm_build(x, (int)m->na, 0, db);
                rmx_hdr(x, out, 8, 4, 0, r ? 0 : 2);
                if (!r) { snprintf(outdb, 4200, "%s", db); out->nc = out->nd; }
            }
        }
    } else if (m->kind == 4) {
        rmx_acks(x, m, 0);
        status = 2;
    } else if (m->kind == 3) status = 3;
    out->inet = m->inet;
    rmx_log(x, status);
    x->d->jetbase = -1;
    db_export(x->d);
    return 0;
}

/* the transport of the side that begins: sends m (its database db, "" none); with wait, the answer in *reply (its
 * database in rdb, "" none): 0, 1 no answer (the end), -1 */
typedef struct rmtr rmtr;
struct rmtr {
    int (*send)(rmtr *t, rmx *x, repmsg *m, const char *db, int first, int wait, repmsg *reply, char *rdb);
    void (*done)(rmtr *t);
    int inet;
    /* FS */
    repsync me, them; char *mybox, *theirbox; char lastmsg[4300]; repmsg last;
    /* Internet */
    void *net;
};

/* after a first contact (an Internet server's 5, with its MSysGenHistory in mdb): what each has of the other's */
static void rmx_contact(rmx *x, const char *mdb)
{
    sqlite3 *D = x->d->db;
    char tmp[4200];
    repmsg z;
    memset(&z, 0, sizeof z);
    snprintf(z.srcrep, 40, "%s", x->prep);
    vbobj o = rm_db_open(x->d, &z, mdb, tmp, sizeof tmp);
    if (!o) return;
    sqlite3 *P = ((ddb *)vb_oid(o))->db;
    int a = 0, b = 0;
    char ga[40] = "", gb[40] = "";
    sqlite3_stmt *st = rep_q(P, "SELECT s_Generation, GuidSrc, GuidLocal FROM main.MSysGenHistory ORDER BY s_Generation DESC");
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *gs = (const char *)sqlite3_column_text(st, 1);
        if (gs && rep_int(D, 0, "SELECT 1 FROM main.MSysGenHistory WHERE GuidSrc = %Q COLLATE NOCASE OR GuidLocal = %Q COLLATE NOCASE", gs, gs) == 1) {
            a = sqlite3_column_int(st, 0);
            rep_guid_norm((const char *)sqlite3_column_text(st, 2), ga);
            break;
        }
    }
    sqlite3_finalize(st);
    st = rep_q(D, "SELECT s_Generation, GuidSrc, GuidLocal FROM main.MSysGenHistory ORDER BY s_Generation DESC");
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *gs = (const char *)sqlite3_column_text(st, 1), *gl = (const char *)sqlite3_column_text(st, 2);
        if ((gs && rep_int(P, 0, "SELECT 1 FROM main.MSysGenHistory WHERE GuidSrc = %Q COLLATE NOCASE OR GuidLocal = %Q COLLATE NOCASE", gs, gs) == 1) ||
            (gl && rep_int(P, 0, "SELECT 1 FROM main.MSysGenHistory WHERE GuidSrc = %Q COLLATE NOCASE OR GuidLocal = %Q COLLATE NOCASE", gl, gl) == 1)) {
            b = sqlite3_column_int(st, 0);
            rep_guid_norm(gl, gb);
            break;
        }
    }
    sqlite3_finalize(st);
    rm_db_close(o, tmp);
    rep_x(D, "UPDATE main.MSysReplicas SET IRecGen = %d, IRecGuid = %Q, ISentGen = %d, ISentGuid = %Q WHERE ReplicaId = %Q", a, ga, b, gb, x->prep);
}

/* the exchange, begun here (Synchronize ... jrSyncModeIndirect / jrSyncModeInternet): 0, -1 (the partner failed) */
static int rmx_begin(rmx *x, rmtr *t)
{
    sqlite3 *s = x->d->db;
    rep_register(s);
    rep_close_gen(s, &x->ri);
    repmsg m, r;
    char db[4200], rdb[4200];
    memset(&m, 0, sizeof m);
    m.inet = t->inet;
    const char *td = vbos_getenv("TMPDIR");
#ifdef _WIN32
    if (!td) td = vbos_getenv("TEMP");
    if (!td) td = ".";
#else
    if (!td) td = "/tmp";
#endif
    snprintf(db, sizeof db, "%s/lbrepout-%d-%u.mdb", td, (int)getpid(), (unsigned)rand());
    int hw = (int)rep_int(s, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
    int have = 0;
    if ((x->type & 0xffff) == 2) rmx_hdr(x, &m, 8, 5, 0, 1);
    else {
        have = rm_build(x, hw, 0, db) == 0;
        rmx_hdr(x, &m, 8, (x->type & 0xffff) == 1 ? 3 : 7, 0, 3);
        if (have) m.nc = m.nd;
    }
    rmx_log(x, 1);
    int first = 1, rc = 0, status = 2;
    for (int step = 0; step < 16; step++) {
        int g = t->send(t, x, &m, have ? db : "", first, 1, &r, rdb);
        remove(db);
        first = 0;
        if (g < 0) { rc = -1; status = 3; break; }
        if (g == 1) break;                      /* (no answer: the end) */
        memset(&m, 0, sizeof m);
        m.inet = t->inet;
        have = 0;
        if (r.kind == 8 && r.st[0] == 4) {      /* the partner's rows: the end, or the conflicts made here */
            if (rdb[0]) rmx_take(x, &r, rdb);
            rmx_acks(x, &r, rdb[0] != 0);
            if (x->restamp) {
                rep_close_gen(s, &x->ri);
                hw = (int)rep_int(s, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
                have = rm_build(x, hw, 0, db) == 0;
                rmx_hdr(x, &m, 8, 3, 0, 2);
                if (have) m.nc = m.nd;
                continue;
            }
            rmx_hdr(x, &m, 4, 0, 0, 0);
            t->send(t, x, &m, "", 0, t->inet, &r, rdb);   /* (FS: no answer comes; the Internet's: an empty one) */
            break;
        }
        if (r.kind == 8 && r.st[0] == 6) {      /* after a first contact: the server's rows; ours */
            if (rdb[0]) rmx_take(x, &r, rdb);
            rmx_acks(x, &r, rdb[0] != 0);
            hw = (int)rep_int(s, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
            have = rm_build(x, hw, 0, db) == 0;
            rmx_hdr(x, &m, 8, 3, 0, 2);
            if (have) m.nc = m.nd;
            continue;
        }
        if (r.kind == 8 && r.st[0] == 2 && (r.st[2] & 0x10)) {   /* generations it did not get: all again */
            rmx_acks(x, &r, 0);
            hw = (int)rep_int(s, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->prep);
            have = rm_build(x, hw, 1, db) == 0;
            rmx_hdr(x, &m, 8, 3, 0, 0x12);
            if (have) m.nc = m.nd;
            continue;
        }
        if (r.kind == 5) {                      /* the server does not know this replica */
            if (rdb[0]) rmx_contact(x, rdb);
            rmx_hdr(x, &m, 6, 1, 0, 0);
            first = 1;
            continue;
        }
        if (r.kind == 4) { rmx_acks(x, &r, 0); break; }
        rc = -1; status = 3;                    /* 3: the partner could not go on */
        break;
    }
    remove(db);
    if (t->done) t->done(t);
    rmx_log(x, status);
    x->d->jetbase = -1;
    db_export(x->d);
    if (x->d->tds) x->d->tds->loaded = 0;
    return rc;
}

/* ---------------------------------------------------------------- the dropboxes (FS) */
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
        if (rm_read(msgpath, m) || m->inet) continue;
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
static void rm_wingman(const char *box, const char *name)
{
    char p[4300], had[200] = "";
    snprintf(p, sizeof p, "%s/wingman.sgn", box);
    FILE *f = fopen(p, "rb");
    if (f) { size_t n = fread(had, 1, sizeof had - 1, f); had[n] = 0; fclose(f); if (!strcmp(had, name)) return; }
    f = fopen(p, "wb");
    if (f) { fwrite(name, 1, strlen(name) + 1, f); fclose(f); }
}
/* a message into a dropbox: repXXXX.msg, its database repXXXX.mdb (db: the file of it, "" none) */
static int rm_put(const char *box, repmsg *m, const char *db, int first)
{
    char base[4200], path[4300];
    for (int k = 0; k < 64; k++) {
        snprintf(base, sizeof base, "%s/rep%04X", box, (unsigned)(rand() & 0xffff));
        snprintf(path, sizeof path, "%s.msg", base);
        if (!rep_file_exists(path)) break;
    }
    m->att[0] = 0;
    if (db && *db) {
        char a[4300];
        snprintf(a, sizeof a, "%s.mdb", base);
        if (rep_copy_file(db, a)) return -1;
        const char *b = strrchr(a, '/');
#ifdef _WIN32
        const char *b2 = strrchr(a, '\\');
        if (b2 > b) b = b2;
#endif
        snprintf(m->att, sizeof m->att, "%s", b ? b + 1 : a);
    }
    int r = rm_write(path, m, first);
    if (!r) rm_trace(box, path, m);
    return r;
}
static void fs_done(rmtr *t)
{
    if (t->lastmsg[0]) { rm_remove(t->mybox, t->lastmsg, &t->last); t->lastmsg[0] = 0; }
}
static int fs_send(rmtr *t, rmx *x, repmsg *m, const char *db, int first, int wait, repmsg *reply, char *rdb)
{
    fs_done(t);
    snprintf(m->srcsync, 40, "%s", t->me.id); snprintf(m->dstsync, 40, "%s", t->them.id);
    snprintf(m->ret, sizeof m->ret, "%s", t->me.addr);
    if (rm_put(t->theirbox, m, db, first)) return -1;
    if (!wait) return 1;
    const char *to = vbos_getenv("LINBASIC_SYNC_TIMEOUT");
    long waitms = (to ? atol(to) : 120) * 1000L;
    for (long w = 0; w < waitms; ) {
        if (rm_next(t->mybox, x->xid, x->ri.id, reply, t->lastmsg, sizeof t->lastmsg)) { jl_sleep(250); w += 250; continue; }
        jl_sleep(200);                          /* (its database is written before it) */
        t->last = *reply;
        rdb[0] = 0;
        if (reply->att[0]) {
            snprintf(rdb, 4200, "%s/%s", t->mybox, reply->att);
            for (int k = 0; k < 50 && !rep_file_exists(rdb); k++) jl_sleep(100);
        }
        return 0;
    }
    t->lastmsg[0] = 0;
    return -1;
}

/* Synchronize Synchronizer, jrSyncModeIndirect: the target is the name of the partner's Synchronizer (MSysTranspAddress) */
static int rep_sync_indirect(ddb *d, const char *target, int type)
{
    repinfo ri;
    rep_info(d->db, &ri);
    sqlite3 *s = d->db;
    rmtr t;
    memset(&t, 0, sizeof t);
    /* (a replica of Jet 3.5: Replication Manager 4.0 does not manage it, so it has no Synchronizer's row; VB6 oracle DEV-53
     * p13, i2) */
    if (!s || rep_is_v3(s) || !rhas_table(s, "MSysTranspAddress") || !target ||
        rep_int(s, 0, "SELECT 1 FROM main.MSysTranspAddress WHERE TransporterDescription = %Q COLLATE NOCASE", target) != 1 || rep_own_sync(&t.me)) {
        dao_raise(3687, "DAO.Database", "Could not find Synchronizer in the MSysTranspAddress table.");
        return -1;
    }
    char *tid = rep_text(s, "SELECT TransporterId FROM main.MSysTranspAddress WHERE TransporterDescription = %Q COLLATE NOCASE", target);
    char *fa = rep_text(s, "SELECT FSAddress FROM main.MSysTranspAddress WHERE TransporterDescription = %Q COLLATE NOCASE", target);
    rep_guid_norm(tid ? tid : "", t.them.id);
    snprintf(t.them.name, sizeof t.them.name, "%s", target);
    snprintf(t.them.addr, sizeof t.them.addr, "%s", fa ? fa : "");
    free(tid); free(fa);
    char *pr = rep_text(s, "SELECT ReplicaId FROM main.MSysReplicas WHERE TransporterId = %Q AND ReplicaId <> %Q ORDER BY IFNULL(LastExchange, '') DESC LIMIT 1", t.them.id, ri.id);
    if (!pr || !t.them.addr[0]) {
        free(pr);
        dao_raise(3687, "DAO.Database", "Could not find Synchronizer in the MSysTranspAddress table.");
        return -1;
    }
    rep_register(s);
    rep_own_transp(d, &ri, &t.me);
    char xid[40];
    rep_guid_new(xid);
    srand((unsigned)time(0) ^ (unsigned)getpid() << 8);
    rmx x;
    if (rm_sched)                               /* (a Synchronizer's exchange of a schedule: FS, 0x20004 - i2/sch) */
        rmx_init(&x, d, pr, xid, (type ? type : 4) | 0x20000, 1, "FS", "FS");
    else rmx_init(&x, d, pr, xid, type ? type : 4, 1, "YOUPICK", "FS");   /* ("YOUPICK" and a NUL: VB6 oracle DEV-53 i2) */
    free(pr);
    t.send = fs_send; t.done = fs_done;
    t.mybox = rm_local(t.me.addr);
    t.theirbox = rm_local(t.them.addr);
    rm_wingman(t.mybox, t.me.name);
    int r = rmx_begin(&x, &t);
    free(t.mybox); free(t.theirbox);
    if (rm_sched) {                             /* (the partner's last scheduled exchange: this one's StartTime) */
        rep_x(s, "UPDATE main.MSysReplicas SET LastScheduledExchange = %Q WHERE ReplicaId = %Q", x.start, x.prep);
        d->jetbase = -1;
        db_export(d);
    }
    if (r) {
        dao_raise(3687, "DAO.Database", "The Synchronizer '%s' could not finish the exchange.", target);
        return -1;
    }
    return 0;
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
        repinfo ri;
        rep_info(d->db, &ri);
        repmsg m;
        char mp[4300];
        if (ri.on && !rep_is_v3(d->db)) {       /* (Replication Manager 4.0 leaves a replica of Jet 3.5 alone: p13) */
            rep_register(d->db);
            rep_own_transp(d, &ri, &me);
        }
        while (ri.on && !rep_is_v3(d->db) && !rm_next(box, 0, ri.id, &m, mp, sizeof mp)) {
            jl_sleep(200);
            rmx x;
            rmx_init(&x, d, m.srcrep, m.xid, m.xtype, 0, "FS", "FS");
            char mdb[4300] = "";
            if (m.att[0]) {
                snprintf(mdb, sizeof mdb, "%s/%s", box, m.att);
                for (int k = 0; k < 50 && !rep_file_exists(mdb); k++) jl_sleep(100);
            }
            char *fa = rep_text(d->db, "SELECT FSAddress FROM main.MSysTranspAddress WHERE TransporterId = %Q", m.srcsync);
            char *theirbox = rm_local(fa && *fa ? fa : m.ret);
            free(fa);
            repmsg out;
            char odb[4200];
            snprintf(odb, sizeof odb, "%s/lbrepans-%d-%u.mdb", box, (int)getpid(), (unsigned)rand());
            rmx_answer(&x, &m, m.att[0] ? mdb : 0, &out, odb);
            rm_remove(box, mp, &m);
            if (out.kind) {
                snprintf(out.srcsync, 40, "%s", me.id); snprintf(out.dstsync, 40, "%s", m.srcsync);
                snprintf(out.ret, sizeof out.ret, "%s", me.addr);
                rm_put(theirbox, &out, odb, 0);
            }
            if (odb[0]) remove(odb);
            free(theirbox);
            took++;
            if (vb_errpend) vb_err_clear_pending();
            rep_info(d->db, &ri);
        }
        /* (written back only when it changed: a program may have changed the file meanwhile, as Jet does it) */
        db_close(d);
        vb_orelease(o);
        if (vb_errpend) vb_err_clear_pending();
    }
    free(box);
    return took;
}
