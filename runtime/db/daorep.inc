/* daorep.inc - the replication of Jet (Phase 42): the Replicable property, MakeReplica (full, partial, read-only),
 * Synchronize (direct: export, import, both), PopulatePartial, ReplicaID, DesignMasterID, ConflictTable and
 * ReplicaFilter, as Jet 4 / DAO 3.6 do them, kept in the file as Jet keeps them: the fields s_GUID, s_Lineage,
 * s_Generation and s_ColLineage of each replicated table, and the system tables MSysReplicas, MSysGenHistory,
 * MSysOthersHistory, MSysTombstone, MSysExchangeLog, MSysConflicts, MSysTableGuids, MSysRepInfo ... (the copy keeps
 * them as tables: mdbimport.c / mdbexport.c, mdb_rep_table). VB6 oracle VB-TESTS/DEV-42 (r1). Included by dao.c.
 *
 * A lineage is a list of (nickname of a replica, version) of 8 bytes, the newest first, then 8 zero bytes; a column
 * lineage one (nickname, version) per column of the user (ColLinPosition). A change made here gives the row the version
 * after the highest it has, with this replica's nickname, and the generation 0; a generation is closed (numbered,
 * MSysGenHistory) when the replica exchanges or makes a replica. An exchange sends the rows of the generations after
 * the last one sent to the other replica; a row whose lineage the other's dominates is old there, one whose lineage
 * dominates the other's replaces it, and two that changed apart are merged by columns, or the one of the replica of the
 * higher Priority wins (the loser goes to <table>_Conflict, MSysConflicts). A key both inserted: the same (3715).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <time.h>
#include <stdarg.h>
#ifndef _WIN32
#include <unistd.h>
#endif

/* ---------------------------------------------------------------- basics */
static int rep_quiet;                           /* the changes of an exchange: not tracked (the triggers check it) */
/* (Phase 53 part 2: JRO, daorepjro.inc) */
static int rep_coltrack = 1;                    /* MakeReplicable: column-level tracking (s_ColLineage) or by row */
static int rep_opt_vis = 1;                     /* CreateReplica: the visibility of the new replica (1, 2, 4) */
static double rep_opt_prio = -1;                /* ... its priority (-1: 90% of the source's) */
static int rep_jro;                             /* the texts of JRO's errors (Synchronize, PopulatePartial) */
static int rep_debug = -1;

static void rep_log(const char *fmt, ...)
{
    if (rep_debug < 0) rep_debug = getenv("LBREP_DEBUG") != 0;
    if (!rep_debug) return;
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "lbrep: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
}

static void rep_rand(unsigned char *b, int n)
{
    static int seeded;
    size_t got = 0;
    FILE *f = fopen("/dev/urandom", "rb");
    if (f) { got = fread(b, 1, (size_t)n, f); fclose(f); }
    if ((int)got >= n) return;
    if (!seeded) { srand((unsigned)time(0) ^ (unsigned)clock() ^ (unsigned)(uintptr_t)b); seeded = 1; }
    for (int i = 0; i < n; i++) b[i] = (unsigned char)(rand() >> 4);
}
static void rep_guid_text(const unsigned char *g, char out[40])
{
    snprintf(out, 40, "{%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X}", g[3], g[2], g[1], g[0],
             g[5], g[4], g[7], g[6], g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
}
static void rep_guid_new(char out[40])
{
    unsigned char g[16];
    rep_rand(g, 16);
    g[7] = (unsigned char)((g[7] & 0x0F) | 0x40);
    g[8] = (unsigned char)((g[8] & 0x3F) | 0x80);
    rep_guid_text(g, out);
}
static int hexv(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
/* "{guid {...}}", "{...}" or the 32 hex digits: the 16 bytes as the file has them */
static int rep_guid_bytes(const char *s, unsigned char g[16])
{
    if (!s) return -1;
    const char *p = strrchr(s, '{');
    p = p ? p + 1 : s;
    unsigned char h[16];
    int k = 0;
    for (; *p && k < 32; p++) {
        if (*p == '-') continue;
        int v = hexv((unsigned char)*p);
        if (v < 0) break;
        if (k & 1) h[k / 2] = (unsigned char)(h[k / 2] << 4 | v); else h[k / 2] = (unsigned char)v;
        k++;
    }
    if (k != 32) return -1;
    g[0] = h[3]; g[1] = h[2]; g[2] = h[1]; g[3] = h[0]; g[4] = h[5]; g[5] = h[4]; g[6] = h[7]; g[7] = h[6];
    memcpy(g + 8, h + 8, 8);
    return 0;
}
static int rep_guid_norm(const char *s, char out[40])   /* any form -> {XXXXXXXX-...} */
{
    unsigned char g[16];
    if (rep_guid_bytes(s, g)) { out[0] = 0; return -1; }
    rep_guid_text(g, out);
    return 0;
}

/* ---------------------------------------------------------------- lineages */
#define REP_MAXLIN 64
typedef struct rlin { int n; int32_t nick[REP_MAXLIN]; uint32_t ver[REP_MAXLIN]; } rlin;
/* (Phase 53 part 2) Jet 3.5: an entry of a lineage is (u16 nickname, u16 version), the end 4 zero bytes, a nickname of
 * MSysReplicas a SHORT (VB6 oracle DEV-53 p5); rep_register sets these for the database it is given */
static int rep_linw = 8, rep_nickw = 4, rep_v3 = 0;
static void lin_parse(const unsigned char *b, int n, rlin *l)
{
    l->n = 0;
    int w = rep_linw;
    for (int o = 0; b && o + w <= n && l->n < REP_MAXLIN; o += w) {
        int32_t k; uint32_t v;
        if (w == 4) { k = (int16_t)(b[o] | b[o + 1] << 8); v = (uint32_t)(b[o + 2] | b[o + 3] << 8); }
        else {
            k = (int32_t)((uint32_t)b[o] | (uint32_t)b[o + 1] << 8 | (uint32_t)b[o + 2] << 16 | (uint32_t)b[o + 3] << 24);
            v = (uint32_t)b[o + 4] | (uint32_t)b[o + 5] << 8 | (uint32_t)b[o + 6] << 16 | (uint32_t)b[o + 7] << 24;
        }
        if (!k && !v) break;
        l->nick[l->n] = k; l->ver[l->n] = v; l->n++;
    }
}
static void put32(unsigned char *b, uint32_t v) { b[0] = (unsigned char)v; b[1] = (unsigned char)(v >> 8); b[2] = (unsigned char)(v >> 16); b[3] = (unsigned char)(v >> 24); }
static unsigned char *lin_build(const rlin *l, int *n)       /* the entries, then a zero entry */
{
    int w = rep_linw;
    *n = (l->n + 1) * w;
    unsigned char *b = calloc((size_t)*n, 1);
    for (int i = 0; i < l->n; i++) {
        if (w == 4) { b[i * 4] = (unsigned char)l->nick[i]; b[i * 4 + 1] = (unsigned char)(l->nick[i] >> 8);
                      b[i * 4 + 2] = (unsigned char)l->ver[i]; b[i * 4 + 3] = (unsigned char)(l->ver[i] >> 8); }
        else { put32(b + i * 8, (uint32_t)l->nick[i]); put32(b + i * 8 + 4, l->ver[i]); }
    }
    return b;
}
static uint32_t lin_of(const rlin *l, int32_t nick) { for (int i = 0; i < l->n; i++) if (l->nick[i] == nick) return l->ver[i]; return 0; }
static uint32_t lin_max(const rlin *l) { uint32_t m = 0; for (int i = 0; i < l->n; i++) if (l->ver[i] > m) m = l->ver[i]; return m; }
/* a dominates b: a has seen every change b has */
static int lin_dom(const rlin *a, const rlin *b)
{
    for (int i = 0; i < b->n; i++) if (lin_of(a, b->nick[i]) < b->ver[i]) return 0;
    return 1;
}
static void lin_merge(const rlin *a, const rlin *b, rlin *out)     /* the newest of each, a's first */
{
    rlin r = *a;
    for (int i = 0; i < b->n; i++) {
        int k = -1;
        for (int j = 0; j < r.n; j++) if (r.nick[j] == b->nick[i]) k = j;
        if (k >= 0) { if (b->ver[i] > r.ver[k]) r.ver[k] = b->ver[i]; }
        else if (r.n < REP_MAXLIN) { r.nick[r.n] = b->nick[i]; r.ver[r.n] = b->ver[i]; r.n++; }
    }
    *out = r;
}
static void lin_bump(const rlin *a, int32_t nick, rlin *out)      /* this replica's change: (nick, highest + 1) first */
{
    rlin r;
    r.n = 1; r.nick[0] = nick; r.ver[0] = lin_max(a) + 1;
    for (int i = 0; i < a->n && r.n < REP_MAXLIN; i++) if (a->nick[i] != nick) { r.nick[r.n] = a->nick[i]; r.ver[r.n] = a->ver[i]; r.n++; }
    *out = r;
}

/* ---------------------------------------------------------------- the functions of the triggers */
static void f_guid(sqlite3_context *c, int n, sqlite3_value **v)
{
    (void)n; (void)v;
    char g[40];
    rep_guid_new(g);
    sqlite3_result_text(c, g, -1, SQLITE_TRANSIENT);
}
#define REP_W(c) int sw_ = rep_linw; rep_linw = (int)(intptr_t)sqlite3_user_data(c); if (!rep_linw) rep_linw = 8
#define REP_W_END rep_linw = sw_
static void f_lin(sqlite3_context *c, int n, sqlite3_value **v)          /* lb_rep_lin(nick, ver) */
{
    (void)n;
    REP_W(c);
    rlin l = { 1, { (int32_t)sqlite3_value_int64(v[0]) }, { (uint32_t)sqlite3_value_int64(v[1]) } };
    int k;
    unsigned char *b = lin_build(&l, &k);
    REP_W_END;
    sqlite3_result_blob(c, b, k, free);
}
static void f_collin(sqlite3_context *c, int n, sqlite3_value **v)       /* lb_rep_collin(nick, ver, columns) */
{
    (void)n;
    int cols = sqlite3_value_int(v[2]);
    if (cols < 1) cols = 1;
    unsigned char *b = malloc((size_t)cols * 8);
    for (int i = 0; i < cols; i++) { put32(b + i * 8, (uint32_t)sqlite3_value_int64(v[0])); put32(b + i * 8 + 4, (uint32_t)sqlite3_value_int64(v[1])); }
    sqlite3_result_blob(c, b, cols * 8, free);
}
static void f_bump(sqlite3_context *c, int n, sqlite3_value **v)         /* lb_rep_bump(lineage, nick) */
{
    (void)n;
    REP_W(c);
    rlin a, r;
    lin_parse(sqlite3_value_blob(v[0]), sqlite3_value_bytes(v[0]), &a);
    lin_bump(&a, (int32_t)sqlite3_value_int64(v[1]), &r);
    int k;
    unsigned char *b = lin_build(&r, &k);
    REP_W_END;
    sqlite3_result_blob(c, b, k, free);
}
/* lb_rep_colset(collineage, lineage, mask, columns): the columns of the mask get the first entry of the lineage */
static void f_colset(sqlite3_context *c, int n, sqlite3_value **v)
{
    (void)n;
    int cols = sqlite3_value_int(v[3]);
    if (cols < 1) cols = 1;
    sqlite3_int64 mask = sqlite3_value_int64(v[2]);
    rlin l;
    lin_parse(sqlite3_value_blob(v[1]), sqlite3_value_bytes(v[1]), &l);
    const unsigned char *old = sqlite3_value_blob(v[0]);
    int on = sqlite3_value_bytes(v[0]);
    unsigned char *b = calloc((size_t)cols, 8);
    for (int i = 0; i < cols; i++) {
        if (old && on >= (i + 1) * 8) memcpy(b + i * 8, old + i * 8, 8);
        if ((mask < 0 || (i < 62 && (mask >> i) & 1)) && l.n) { put32(b + i * 8, (uint32_t)l.nick[0]); put32(b + i * 8 + 4, l.ver[0]); }
    }
    sqlite3_result_blob(c, b, cols * 8, free);
}
static void f_tomb(sqlite3_context *c, int n, sqlite3_value **v)         /* lb_rep_tomb(lineage, collineage) */
{
    (void)n;
    int a = sqlite3_value_bytes(v[0]), k = sqlite3_value_bytes(v[1]);
    unsigned char *b = malloc((size_t)(8 + a + k + 1));
    put32(b, (uint32_t)a); put32(b + 4, (uint32_t)k);
    if (a) memcpy(b + 8, sqlite3_value_blob(v[0]), (size_t)a);
    if (k) memcpy(b + 8 + a, sqlite3_value_blob(v[1]), (size_t)k);
    sqlite3_result_blob(c, b, 8 + a + k, free);
}
static void f_quiet(sqlite3_context *c, int n, sqlite3_value **v) { (void)n; (void)v; sqlite3_result_int(c, rep_quiet); }
static int rep_is_v3(sqlite3 *s);
static void rep_register(sqlite3 *s)
{
    /* (the database's kind: Jet 3.5's lineages and nicknames, Phase 53 part 2) */
    rep_v3 = rep_is_v3(s);
    rep_linw = rep_v3 ? 4 : 8;
    rep_nickw = rep_v3 ? 2 : 4;
    void *w = (void *)(intptr_t)rep_linw;
    sqlite3_create_function(s, "lb_rep_guid", 0, SQLITE_UTF8, 0, f_guid, 0, 0);
    sqlite3_create_function(s, "lb_rep_lin", 2, SQLITE_UTF8, w, f_lin, 0, 0);
    sqlite3_create_function(s, "lb_rep_collin", 3, SQLITE_UTF8, 0, f_collin, 0, 0);
    sqlite3_create_function(s, "lb_rep_bump", 2, SQLITE_UTF8, w, f_bump, 0, 0);
    sqlite3_create_function(s, "lb_rep_colset", 4, SQLITE_UTF8, 0, f_colset, 0, 0);
    sqlite3_create_function(s, "lb_rep_tomb", 2, SQLITE_UTF8, 0, f_tomb, 0, 0);
    sqlite3_create_function(s, "lb_rep_quiet", 0, SQLITE_UTF8, 0, f_quiet, 0, 0);
}

/* ---------------------------------------------------------------- SQL helpers */
static int rep_x(sqlite3 *s, const char *fmt, ...)      /* sqlite3_mprintf formats (%Q %w); the result code */
{
    va_list ap;
    va_start(ap, fmt);
    char *q = sqlite3_vmprintf(fmt, ap);
    va_end(ap);
    char *em = 0;
    int rc = sqlite3_exec(s, q, 0, 0, &em);
    if (rc != SQLITE_OK) rep_log("%s\n   -> %s", q, em ? em : "?");
    sqlite3_free(em);
    sqlite3_free(q);
    return rc;
}
static sqlite3_stmt *rep_q(sqlite3 *s, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    char *q = sqlite3_vmprintf(fmt, ap);
    va_end(ap);
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(s, q, -1, &st, 0) != SQLITE_OK) { rep_log("%s\n   -> %s", q, sqlite3_errmsg(s)); st = 0; }
    sqlite3_free(q);
    return st;
}
static sqlite3_int64 rep_int(sqlite3 *s, sqlite3_int64 dflt, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    char *q = sqlite3_vmprintf(fmt, ap);
    va_end(ap);
    sqlite3_stmt *st = 0;
    sqlite3_int64 r = dflt;
    if (sqlite3_prepare_v2(s, q, -1, &st, 0) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW && sqlite3_column_type(st, 0) != SQLITE_NULL)
        r = sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    sqlite3_free(q);
    return r;
}
static char *rep_text(sqlite3 *s, const char *fmt, ...)    /* malloc, 0 if none */
{
    va_list ap;
    va_start(ap, fmt);
    char *q = sqlite3_vmprintf(fmt, ap);
    va_end(ap);
    sqlite3_stmt *st = 0;
    char *r = 0;
    if (sqlite3_prepare_v2(s, q, -1, &st, 0) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW && sqlite3_column_type(st, 0) != SQLITE_NULL)
        r = strdup((const char *)sqlite3_column_text(st, 0));
    sqlite3_finalize(st);
    sqlite3_free(q);
    return r;
}
static int rep_has_field(sqlite3 *s, const char *t, const char *f);
static void rep_loc_set(sqlite3 *s, const char *id, const char *file);
static int rhas_table(sqlite3 *s, const char *t)
{
    return rep_int(s, 0, "SELECT 1 FROM main.sqlite_master WHERE type = 'table' AND name = %Q COLLATE NOCASE", t) == 1;
}
static void rep_now(char out[24]) { jet_date_text(vb_now(), out); }
static void rep_host(char *out, int cap)
{
    const char *h = getenv("COMPUTERNAME");
    char b[256] = "";
#ifndef _WIN32
    if (!h || !*h) { if (gethostname(b, sizeof b - 1) == 0) h = b; }
#endif
    snprintf(out, (size_t)cap, "%s", h && *h ? h : "localhost");
}

/* ---------------------------------------------------------------- the properties Jet keeps */
static void rep_mirror(sqlite3 *s, char kind, const char *obj, const char *sub, const char *name, int type, const char *text)
{
    sqlite3_exec(s, "CREATE TABLE IF NOT EXISTS MSysLB_Properties (kind TEXT, obj TEXT COLLATE NOCASE, "
                 "sub TEXT COLLATE NOCASE, name TEXT COLLATE NOCASE, type INT, value TEXT)", 0, 0, 0);
    char ks[2] = { kind, 0 };
    rep_x(s, "DELETE FROM main.MSysLB_Properties WHERE kind = %Q AND obj = %Q AND sub = %Q AND name = %Q", ks, obj, sub, name);
    rep_x(s, "INSERT INTO main.MSysLB_Properties (kind, obj, sub, name, type, value) VALUES (%Q, %Q, %Q, %Q, %d, %Q)", ks, obj, sub, name, type, text);
}
/* a property as Jet writes it (type, flags, the bytes; a text in UTF-16LE), and as the program sees it */
static void rep_prop(sqlite3 *s, char kind, const char *obj, int bkind, const char *sub, const char *name, int type, int flags,
                     const void *v, int n)
{
    sqlite3_exec(s, "CREATE TABLE IF NOT EXISTS MSysLB_RawProps (kind TEXT, obj TEXT COLLATE NOCASE, bkind INT, "
                 "sub TEXT COLLATE NOCASE, name TEXT COLLATE NOCASE, type INT, flags INT, value BLOB)", 0, 0, 0);
    char ks[2] = { kind, 0 };
    rep_x(s, "DELETE FROM main.MSysLB_RawProps WHERE kind = %Q AND obj = %Q AND bkind = %d AND sub = %Q AND name = %Q", ks, obj, bkind, sub ? sub : "", name);
    sqlite3_stmt *st = rep_q(s, "INSERT INTO main.MSysLB_RawProps (kind, obj, bkind, sub, name, type, flags, value) VALUES (%Q, %Q, %d, %Q, %Q, %d, %d, ?1)",
                          ks, obj, bkind, sub ? sub : "", name, type, flags);
    if (st) { sqlite3_bind_blob(st, 1, v ? v : "", n, SQLITE_TRANSIENT); sqlite3_step(st); sqlite3_finalize(st); }
}
static int rep_is_v3(sqlite3 *s);
static void rep_prop_text(sqlite3 *s, char kind, const char *obj, int bkind, const char *sub, const char *name, int flags, const char *t)
{
    if (rep_is_v3(s)) {                         /* (Jet 3.5: a text property in the code page of the file) */
        rep_prop(s, kind, obj, bkind, sub, name, 10, flags, t ? t : "", t ? (int)strlen(t) : 0);
        if (strcasecmp(name, "DefaultValue")) rep_mirror(s, bkind == 1 ? 'F' : kind, obj, bkind == 1 ? sub : "", name, 10, t);
        return;
    }
    uint16_t *w = 0;
    int n = jet_utf8_to_utf16(t, &w);
    rep_prop(s, kind, obj, bkind, sub, name, 10, flags, w, n * 2);
    free(w);
    if (strcasecmp(name, "DefaultValue")) rep_mirror(s, bkind == 1 ? 'F' : kind, obj, bkind == 1 ? sub : "", name, 10, t);
}
static void rep_prop_bool(sqlite3 *s, char kind, const char *obj, int bkind, const char *sub, const char *name, int flags, int v)
{
    unsigned char c = v ? 0xFF : 0;
    rep_prop(s, kind, obj, bkind, sub, name, 1, flags, &c, 1);
    rep_mirror(s, bkind == 1 ? 'F' : kind, obj, bkind == 1 ? sub : "", name, 1, v ? "-1" : "0");
}
static void rep_prop_long(sqlite3 *s, char kind, const char *obj, int bkind, const char *sub, const char *name, int flags, int v)
{
    unsigned char b[4];
    put32(b, (uint32_t)v);
    rep_prop(s, kind, obj, bkind, sub, name, 4, flags, b, 4);
    char t[16];
    snprintf(t, sizeof t, "%d", v);
    rep_mirror(s, bkind == 1 ? 'F' : kind, obj, bkind == 1 ? sub : "", name, 4, t);
}
static void rep_prop_single(sqlite3 *s, char kind, const char *obj, const char *name, int flags, float f)
{
    rep_prop(s, kind, obj, 0, "", name, 6, flags, &f, 4);
    char t[32];
    snprintf(t, sizeof t, "%.9g", (double)f);
    rep_mirror(s, kind, obj, "", name, 6, t);
}
static void rep_prop_guid(sqlite3 *s, char kind, const char *obj, const char *name, int flags, const char *g)
{
    unsigned char b[16] = { 0 };
    if (g) rep_guid_bytes(g, b);
    rep_prop(s, kind, obj, 0, "", name, 15, flags, b, 16);
}
static int rep_prop_has(sqlite3 *s, char kind, const char *obj, const char *name)
{
    if (!rhas_table(s, "MSysLB_RawProps")) return 0;
    char ks[2] = { kind, 0 };
    return rep_int(s, 0, "SELECT 1 FROM main.MSysLB_RawProps WHERE kind = %Q AND obj = %Q AND name = %Q", ks, obj, name) == 1;
}
static int rep_prop_guidtext(sqlite3 *s, char kind, const char *obj, const char *name, char out[40])
{
    out[0] = 0;
    if (!rhas_table(s, "MSysLB_RawProps")) return -1;
    char ks[2] = { kind, 0 };
    sqlite3_stmt *st = rep_q(s, "SELECT value FROM main.MSysLB_RawProps WHERE kind = %Q AND obj = %Q AND name = %Q AND bkind = 0", ks, obj, name);
    int r = -1;
    if (st && sqlite3_step(st) == SQLITE_ROW && sqlite3_column_bytes(st, 0) == 16) { rep_guid_text(sqlite3_column_blob(st, 0), out); r = 0; }
    sqlite3_finalize(st);
    return r;
}
/* a text property of the program's (MSysLB_Properties) */
static char *rep_user_prop(sqlite3 *s, char kind, const char *obj, const char *sub, const char *name)
{
    char ks[2] = { kind, 0 };
    if (!rhas_table(s, "MSysLB_Properties")) return 0;
    return rep_text(s, "SELECT value FROM main.MSysLB_Properties WHERE kind = %Q AND obj = %Q AND sub = %Q AND name = %Q", ks, obj, sub, name);
}

/* ---------------------------------------------------------------- what a replica is */
typedef struct repinfo {
    int on;                                     /* replicable */
    char id[40], dm[40], set[40];               /* its ReplicaId, the Design Master's, the replica set's (GlobalDbid) */
    int32_t nick;
    int isdm, ro, partial;
    double prio;
} repinfo;
static int rep_is_v3(sqlite3 *s);
static void rep_info(sqlite3 *s, repinfo *ri)
{
    memset(ri, 0, sizeof *ri);
    if (rep_prop_guidtext(s, 'D', "", "ReplicaId", ri->id) || !rhas_table(s, "MSysReplicas")) return;
    ri->on = 1;
    sqlite3_stmt *st = rep_is_v3(s)              /* (Jet 3.5: no Attributes, Priority; a partial replica's ReplicaType 11) */
        ? rep_q(s, "SELECT Nickname, ReadOnly, CASE WHEN ReplicaType = 11 THEN 1 ELSE 0 END, 0 FROM main.MSysReplicas WHERE ReplicaId = %Q", ri->id)
        : rep_q(s, "SELECT Nickname, ReadOnly, Attributes, Priority FROM main.MSysReplicas WHERE ReplicaId = %Q", ri->id);
    if (st && sqlite3_step(st) == SQLITE_ROW) {
        ri->nick = (int32_t)sqlite3_column_int64(st, 0);
        const char *r = (const char *)sqlite3_column_text(st, 1);
        ri->ro = r && (*r == 'T' || *r == 't');
        ri->partial = (sqlite3_column_int(st, 2) & 1) != 0;
        ri->prio = sqlite3_column_double(st, 3);
    }
    sqlite3_finalize(st);
    char *dm = rep_text(s, "SELECT SchemaMaster FROM main.MSysRepInfo LIMIT 1");
    char *set = rep_text(s, "SELECT GlobalDbid FROM main.MSysRepInfo LIMIT 1");
    rep_guid_norm(dm, ri->dm);
    rep_guid_norm(set, ri->set);
    free(dm); free(set);
    ri->isdm = ri->dm[0] && !strcasecmp(ri->dm, ri->id);
}

/* the tables that replicate (MSysTableGuids), with their GUIDs; sys: the system ones too (MSysRepInfo ...) */
typedef struct reptab { char *name, *guid; int sys, ncols; } reptab;
static int rep_tables(sqlite3 *s, reptab **out, int sys)
{
    *out = 0;
    int n = 0;
    sqlite3_stmt *st = rep_q(s, "SELECT TableName, s_GUID FROM main.MSysTableGuids ORDER BY IFNULL(s_level, 0), rowid");
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *nm = (const char *)sqlite3_column_text(st, 0);
        if (!nm) continue;
        int isys = !strncasecmp(nm, "MSys", 4);
        if (isys && !sys) continue;
        if (!rhas_table(s, nm)) continue;
        *out = realloc(*out, sizeof(reptab) * (size_t)(n + 1));
        reptab *t = &(*out)[n++];
        t->name = strdup(nm);
        char g[40];
        rep_guid_norm((const char *)sqlite3_column_text(st, 1), g);
        t->guid = strdup(g);
        t->sys = isys;
        t->ncols = isys ? 0 : (int)rep_int(s, 0, "SELECT CAST(value AS INT) FROM main.MSysLB_Properties WHERE kind = 'T' AND obj = %Q AND sub = '' AND name = 'ColLinPositionsUsed'", nm);
    }
    sqlite3_finalize(st);
    return n;
}
static void rep_tables_free(reptab *t, int n) { for (int i = 0; i < n; i++) { free(t[i].name); free(t[i].guid); } free(t); }

/* the columns of the user of a replicated table, in the order of ColLinPosition */
typedef struct repcols { int n; char **name; int *pos; } repcols;
static void rep_cols(sqlite3 *s, const char *t, repcols *c)
{
    memset(c, 0, sizeof *c);
    sqlite3_stmt *st = rep_q(s, "SELECT name FROM main.MSysLB_Fields WHERE tbl = %Q AND (IFNULL(misc, 0) & %d) = 0 ORDER BY ord, rowid", t, LB_FLD_JETSYS);
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *nm = (const char *)sqlite3_column_text(st, 0);
        if (!nm || !strcasecmp(nm, "ConflictRowGuid")) continue;
        c->name = realloc(c->name, sizeof(char *) * (size_t)(c->n + 1));
        c->pos = realloc(c->pos, sizeof(int) * (size_t)(c->n + 1));
        c->name[c->n] = strdup(nm);
        char *p = rep_user_prop(s, 'F', t, nm, "ColLinPosition");
        c->pos[c->n] = p ? atoi(p) : c->n;
        free(p);
        c->n++;
    }
    sqlite3_finalize(st);
}
static void rep_cols_free(repcols *c) { for (int i = 0; i < c->n; i++) free(c->name[i]); free(c->name); free(c->pos); }

/* ---------------------------------------------------------------- the triggers that track the changes */
static void rep_triggers(ddb *d)
{
    sqlite3 *s = d->db;
    repinfo ri;
    rep_info(s, &ri);
    if (!ri.on) return;
    rep_register(s);
    reptab *t;
    int n = rep_tables(s, &t, 0);
    for (int i = 0; i < n; i++) {
        repcols c;
        rep_cols(s, t[i].name, &c);
        int nc = t[i].ncols ? t[i].ncols : c.n;
        char tn[64];
        snprintf(tn, sizeof tn, "%d", i);
        rep_x(s, "DROP TRIGGER IF EXISTS temp.lbrep_i%s; DROP TRIGGER IF EXISTS temp.lbrep_u%s; DROP TRIGGER IF EXISTS temp.lbrep_d%s;"
              "DROP TRIGGER IF EXISTS temp.lbrep_ri%s; DROP TRIGGER IF EXISTS temp.lbrep_ru%s; DROP TRIGGER IF EXISTS temp.lbrep_rd%s", tn, tn, tn, tn, tn, tn);
        if (ri.ro) {                            /* a read-only replica: its replicated tables are not changed */
            static const char *const W[] = { "INSERT", "UPDATE", "DELETE" };
            for (int k = 0; k < 3; k++)
                rep_x(s, "CREATE TEMP TRIGGER lbrep_r%c%s BEFORE %s ON main.\"%w\" WHEN NOT lb_rep_quiet() BEGIN "
                      "SELECT RAISE(ABORT, 'LBJ3073 Operation must use an updateable query.'); END", "iud"[k], tn, W[k], t[i].name);
        }
        /* (the generation field of a Memo / OLE Object field: 0 when the field changes, Null for a new row without it;
         * Phase 53, VB6 oracle DEV-53 p2) */
        jbuf gi = { 0 }, gu = { 0 };
        for (int k = 0; k < c.n; k++) {
            char gn[300];
            snprintf(gn, sizeof gn, "Gen_%s", c.name[k]);
            if (!rep_has_field(s, t[i].name, gn)) continue;
            char *q = sqlite3_mprintf(", \"%w\" = CASE WHEN NEW.\"%w\" IS NULL THEN NULL ELSE 0 END", gn, c.name[k]);
            jb_s(&gi, q);
            sqlite3_free(q);
            q = sqlite3_mprintf(", \"%w\" = CASE WHEN OLD.\"%w\" IS NOT NEW.\"%w\" COLLATE BINARY THEN 0 ELSE \"%w\" END", gn, c.name[k], c.name[k], gn);
            jb_s(&gu, q);
            sqlite3_free(q);
        }
        int hcl = rep_has_field(s, t[i].name, "s_ColLineage");   /* (none: tracked by row, JRO's MakeReplicable False / Jet 3.5) */
        char clins[96] = "", clupd[160] = "";
        if (hcl) snprintf(clins, sizeof clins, ", s_ColLineage = lb_rep_collin(%d, 2, %d)", ri.nick, nc);
        rep_x(s, "CREATE TEMP TRIGGER lbrep_i%s AFTER INSERT ON main.\"%w\" WHEN NOT lb_rep_quiet() BEGIN "
              "UPDATE main.\"%w\" SET s_GUID = CASE WHEN NEW.s_GUID LIKE '{%%}' THEN NEW.s_GUID ELSE lb_rep_guid() END, s_Generation = 0, "
              "s_Lineage = lb_rep_lin(%d, %d)%s%s WHERE rowid = NEW.rowid; END",
           tn, t[i].name, t[i].name, ri.nick, rep_v3 ? 1 : 2, clins, gi.p ? gi.p : "");
        if (c.n) {
            jbuf of = { 0 }, ch = { 0 }, mk = { 0 };
            for (int k = 0; k < c.n; k++) {
                char *q = sqlite3_mprintf("\"%w\"", c.name[k]);
                jb_f(&of, "%s%s", k ? ", " : "", q);
                /* (BINARY: "one" -> "ONE" is a change, whatever the order of the texts) */
                jb_f(&ch, "%sOLD.%s IS NOT NEW.%s COLLATE BINARY", k ? " OR " : "", q, q);
                if (c.pos[k] < 62) jb_f(&mk, "%s(OLD.%s IS NOT NEW.%s COLLATE BINARY) * %lld", k ? " + " : "", q, q, 1LL << c.pos[k]);
                sqlite3_free(q);
            }
            char cltail[24] = "";
            if (hcl) {
                snprintf(clupd, sizeof clupd, ", s_ColLineage = lb_rep_colset(OLD.s_ColLineage, lb_rep_bump(OLD.s_Lineage, %d), ", ri.nick);
                snprintf(cltail, sizeof cltail, ", %d)", nc);
            }
            rep_x(s, "CREATE TEMP TRIGGER lbrep_u%s AFTER UPDATE OF %s ON main.\"%w\" WHEN NOT lb_rep_quiet() AND (%s) BEGIN "
                  "UPDATE main.\"%w\" SET s_Generation = 0, s_Lineage = lb_rep_bump(OLD.s_Lineage, %d)"
                  "%s%s%s%s WHERE rowid = NEW.rowid; END",
               tn, of.p, t[i].name, ch.p, t[i].name, ri.nick, clupd, hcl ? (mk.n ? mk.p : "-1") : "", cltail, gu.p ? gu.p : "");
            jb_free(&of); jb_free(&ch); jb_free(&mk);
        }
        jb_free(&gi); jb_free(&gu);
        if (rep_v3)                             /* (Jet 3.5: a tombstone without its lineage) */
            rep_x(s, "CREATE TEMP TRIGGER lbrep_d%s AFTER DELETE ON main.\"%w\" WHEN NOT lb_rep_quiet() BEGIN "
                  "INSERT INTO main.MSysTombstone (TableGuid, s_GUID, s_Generation, Version, Reason) "
                  "VALUES (%Q, OLD.s_GUID, 0, 1, 'User command'); END", tn, t[i].name, t[i].guid);
        else
        rep_x(s, "CREATE TEMP TRIGGER lbrep_d%s AFTER DELETE ON main.\"%w\" WHEN NOT lb_rep_quiet() BEGIN "
              "INSERT INTO main.MSysTombstone (TableGuid, s_GUID, s_Generation, Version, Reason, BaseRowLineage, ConflictDescCode) "
              "VALUES (%Q, OLD.s_GUID, 0, 1, 'User command', %s, 0); END",
           tn, t[i].name, t[i].guid, hcl ? "lb_rep_tomb(OLD.s_Lineage, OLD.s_ColLineage)" : "lb_rep_tomb(OLD.s_Lineage, NULL)");
        rep_cols_free(&c);
    }
    rep_tables_free(t, n);
}
/* a database just opened (or made replicable): its changes tracked */
static void rep_attach(ddb *d)
{
    if (!d || !d->db || d->closed || d->odbc || !d->jetfile) return;
    if (!rhas_table(d->db, "MSysReplicas")) return;
    rep_triggers(d);
}

/* ---------------------------------------------------------------- the system tables of a replica */
static const char *const REP_DDL[] = {
    "MSysConflicts", "CREATE TABLE MSysConflicts (s_Lineage LONGBINARY, s_GUID GUID, s_Generation LONG, ConflictIdGuid GUID, "
        "BaseTableGuid GUID, BaseRowGuid GUID, BaseGuidSrc GUID, ConflictDescCode LONG, Reason MEMO, InvolvedObjects MEMO, "
        "WinningRowGuid GUID, WinningGuidSrc GUID, LosingReplicaId GUID, WinningReplicaId GUID)",
    "MSysExchangeLog", "CREATE TABLE MSysExchangeLog (ExchangeID GUID, RemoteNickname LONG, TransporterId GUID, InitiatedHere BIT, "
        "Scheduled BIT, ExchangeType LONG, Status LONG, TransportType TEXT(255), ActualTransportType TEXT(255), MessageLimit LONG, "
        "Reason LONG, [Reason Description] TEXT(255), StartTime DATETIME, LastCommunication DATETIME, SendGen LONG, SchemaVersion LONG, "
        "TableCount LONG, RowsInserted LONG, RowsDeleted LONG, RowsUpdated LONG, RowsSent LONG, TombstonesSent LONG, "
        "ErrorsGenerated LONG, SideTableRows LONG, SchemaChangesSent LONG, SchemaChangesReceived LONG)",
    "MSysGenHistory", "CREATE TABLE MSysGenHistory (GuidSrc GUID, GuidLocal GUID, s_Generation LONG, Nicknames BINARY(255), [Date] DATETIME)",
    "MSysOthersHistory", "CREATE TABLE MSysOthersHistory (s_Generation LONG, GuidLocal GUID, Nickname LONG, [Date] DATETIME)",
    "MSysRepInfo", "CREATE TABLE MSysRepInfo (SchemaMaster GUID, GlobalDbid GUID, SetDescription TEXT(255), SingleMaster TEXT(255), "
        "Retention SHORT, s_GenGuid GUID, s_Lineage LONGBINARY, s_GUID GUID, s_Generation LONG)",
    "MSysReplicas", "CREATE TABLE MSysReplicas (ReplicaId GUID, TransporterId GUID, Description TEXT(255), Machinename TEXT(255), "
        "Pathname MEMO, UNCPathname MEMO, SchemaVersion LONG, SchemaGuid GUID, ProxyReplica GUID, ReplicaType LONG, ReadOnly TEXT(255), "
        "Nickname LONG, ISentGen LONG, ISentGuid GUID, IRecGen LONG, IRecGuid GUID, LastExchange DATETIME, LastScheduledExchange DATETIME, "
        "Priority SINGLE, Removed SHORT, Attributes LONG, HostInfo LONGBINARY, SynchHooks MEMO)",
    "MSysRepLock", "CREATE TABLE MSysRepLock (s_GUID GUID)",
    "MSysSchChange", "CREATE TABLE MSysSchChange (SchemaVersion LONG, SchemaGuid GUID, Type LONG, Text1 BINARY(255), Text2 BINARY(255), "
        "Text3 BINARY(255), Memo1 LONGBINARY, Memo2 LONGBINARY, Bin1 BINARY(255), Bin2 BINARY(255), Bin3 BINARY(255))",
    "MSysSchedule", "CREATE TABLE MSysSchedule (LocalTransporterId GUID, RemoteTransporterId GUID, Schedule BINARY(255), Disabled SHORT, "
        "TransportType TEXT(255), s_Lineage LONGBINARY, s_GUID GUID, s_Generation LONG)",
    "MSysSideTables", "CREATE TABLE MSysSideTables (TableGuid GUID, SideTable TEXT(255))",
    "MSysTableGuids", "CREATE TABLE MSysTableGuids (TableName TEXT(255), s_GUID GUID, s_level LONG, Nickname LONG, Leaf TEXT(255), Attributes LONG)",
    "MSysTombstone", "CREATE TABLE MSysTombstone (TableGuid GUID, s_GUID GUID, s_Generation LONG, Version LONG, Reason TEXT(255), "
        "BaseRowLineage LONGBINARY, ConflictDescCode LONG)",
    "MSysTranspAddress", "CREATE TABLE MSysTranspAddress (TransporterId GUID, TransporterDescription TEXT(255), Defunct SHORT, PublicFlag BIT, "
        "CMCAddress TEXT(255), CMCPassword TEXT(255), FSAddress MEMO, FSPassword TEXT(255), FSEnable BIT, InternetAddress TEXT(255), "
        "InternetDropbox TEXT(255), HttpScriptsFolder TEXT(255), CMCEnable BIT, HTTPEnable BIT, s_Lineage LONGBINARY, s_Generation LONG, "
        "Gen_FSAddress LONG)",
    0 };
static const char *const REP_IDX[] = {
    "CREATE INDEX s_GUID ON MSysConflicts (s_GUID)", "CREATE INDEX s_Generation ON MSysConflicts (s_Generation)",
    "CREATE INDEX ConflictIdGuid ON MSysConflicts (ConflictIdGuid)", "CREATE INDEX BaseTableRowGuid ON MSysConflicts (BaseTableGuid, BaseRowGuid)",
    "CREATE INDEX BaseRowGuid ON MSysConflicts (BaseRowGuid)",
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
    "CREATE INDEX TableGuid ON MSysSideTables (TableGuid)", "CREATE INDEX SideTable ON MSysSideTables (SideTable)",
    "CREATE INDEX TableName ON MSysTableGuids (TableName)", "CREATE INDEX s_GUID ON MSysTableGuids (s_GUID)",
    "CREATE INDEX Nickname ON MSysTableGuids (Nickname)", "CREATE INDEX s_level ON MSysTableGuids (s_level)",
    "CREATE INDEX s_GUID ON MSysTombstone (s_GUID)", "CREATE INDEX s_Generation ON MSysTombstone (s_Generation)",
    "CREATE INDEX TableGuid ON MSysTombstone (TableGuid)",
    "CREATE INDEX TransporterId ON MSysTranspAddress (TransporterId)", "CREATE INDEX s_Generation ON MSysTranspAddress (s_Generation)",
    0 };

static int rep_ddl(ddb *d, const char *sql)
{
    long n;
    vb_i32 save = vb_errpend;
    int r = db_execute(d, sql, 0, 0, &n);
    if (r) {
        rep_log("DDL failed: %s: %d %s", sql, (int)vb_err_number_pending(), vb_stoutf8(vb_err_description()));
        if (!save) vb_err_clear_pending();      /* (the caller decides what it raises) */
    }
    return r;
}
/* a field made by the DDL marked as Jet marks the system fields of replication (and a GUID Jet fills) */
static void rep_sysfield(sqlite3 *s, const char *t, const char *f, int guidgen, int ord255)
{
    rep_x(s, "UPDATE main.MSysLB_Fields SET attrs = %d, misc = %d%s WHERE tbl = %Q AND name = %Q",
       dbSystemField | dbVariableField, LB_FLD_JETSYS | (guidgen ? LB_FLD_GUIDGEN : 0), ord255 ? ", ord = 255" : "", t, f);
}
static void rep_guidgen(sqlite3 *s, const char *t, const char *f)
{
    rep_x(s, "UPDATE main.MSysLB_Fields SET misc = IFNULL(misc, 0) | %d, defval = 'GenGUID()' WHERE tbl = %Q AND name = %Q", LB_FLD_GUIDGEN, t, f);
}

static int rep_make_systables3(ddb *d, int partial);
static int rep_make_systables(ddb *d, int partial)
{
    sqlite3 *s = d->db;
    if (rep_is_v3(s)) return rep_make_systables3(d, partial);   /* (Jet 3.5: daorep3.inc) */
    char made[32][32]; int nm = 0;
    for (int i = 0; REP_DDL[i]; i += 2) {
        if (rhas_table(s, REP_DDL[i])) continue;
        if (rep_ddl(d, REP_DDL[i + 1])) return -1;
        if (nm < 32) snprintf(made[nm++], 32, "%s", REP_DDL[i]);
    }
    for (int i = 0; REP_IDX[i]; i++) {          /* the indexes of the tables made now */
        const char *on = strstr(REP_IDX[i], " ON "), *par = on ? strchr(on, '(') : 0;
        if (!on || !par) continue;
        char tn[32];
        snprintf(tn, sizeof tn, "%.*s", (int)(par - on - 5), on + 4);
        for (int k = 0; k < nm; k++) if (!strcmp(made[k], tn)) { rep_ddl(d, REP_IDX[i]); break; }
    }
    if (partial) {
        if (!rhas_table(s, "MSysFilters")) {
            if (rep_ddl(d, "CREATE TABLE MSysFilters (TableGuid GUID, Filter MEMO, FilterType LONG)")) return -1;
            rep_ddl(d, "CREATE INDEX TableGuid ON MSysFilters (TableGuid)");
            rep_ddl(d, "CREATE INDEX TableGuidFilterType ON MSysFilters (TableGuid, FilterType)");
        }
        if (!rhas_table(s, "MSysContents")) {
            if (rep_ddl(d, "CREATE TABLE MSysContents (s_GUID GUID, TableGuid GUID)")) return -1;
            rep_ddl(d, "CREATE INDEX s_GUID ON MSysContents (s_GUID)");
        }
    }
    /* the fields as Jet has them in its system tables: ids 0 (255 the system ones), the fixed types in the variable part,
     * the binary ones 510 bytes */
    for (int k = 0; k < nm; k++) {
        rep_x(s, "UPDATE main.MSysLB_Fields SET ord = 0, misc = IFNULL(misc, 0) | %d WHERE tbl = %Q AND type IN (%d, %d, %d, %d, %d, %d, %d, %d)",
              LB_FLD_VARFIX, made[k], dbByte, dbLong, dbCurrency, dbSingle, dbDouble, dbDate, dbGUID, dbDecimal);
        rep_x(s, "UPDATE main.MSysLB_Fields SET ord = 0 WHERE tbl = %Q AND type NOT IN (%d, %d, %d, %d, %d, %d, %d, %d)",
              made[k], dbByte, dbLong, dbCurrency, dbSingle, dbDouble, dbDate, dbGUID, dbDecimal);
        rep_x(s, "UPDATE main.MSysLB_Fields SET size = 510 WHERE tbl = %Q AND type = %d", made[k], dbBinary);
    }
    rep_x(s, "UPDATE main.MSysLB_Tables SET attrs = %d WHERE name IN ('MSysConflicts', 'MSysExchangeLog', 'MSysGenHistory', "
          "'MSysOthersHistory', 'MSysRepInfo', 'MSysReplicas', 'MSysRepLock', 'MSysSchChange', 'MSysSchedule', 'MSysSideTables', "
          "'MSysTableGuids', 'MSysTombstone', 'MSysTranspAddress', 'MSysFilters', 'MSysContents')", (int)0x80000000);
    /* the GUIDs Jet fills (ColIsGuid) and the system fields of the replicated system tables */
    static const char *const G[] = { "MSysConflicts", "s_GUID", "MSysReplicas", "ReplicaId", "MSysSchChange", "SchemaGuid",
                                     "MSysTableGuids", "s_GUID", "MSysTranspAddress", "TransporterId", 0 };
    for (int i = 0; G[i]; i += 2) {
        rep_guidgen(s, G[i], G[i + 1]);
        rep_prop_text(s, 'T', G[i], 0, "", "ColIsGuid", 0x81, G[i + 1]);
        rep_prop_text(s, 'T', G[i], 1, G[i + 1], "DefaultValue", 1, "GenGUID()");
    }
    static const char *const R[] = { "MSysRepInfo", "MSysSchedule", "MSysTranspAddress", 0 };
    for (int i = 0; R[i]; i++) {
        rep_sysfield(s, R[i], "s_Lineage", 0, 1);
        rep_sysfield(s, R[i], "s_Generation", 0, 1);
        if (strcmp(R[i], "MSysTranspAddress")) {
            rep_sysfield(s, R[i], "s_GUID", 1, 1);
            rep_x(s, "UPDATE main.MSysLB_Fields SET defval = 'GenGUID()' WHERE tbl = %Q AND name = 's_GUID'", R[i]);
            rep_prop_text(s, 'T', R[i], 0, "", "ColIsGuid", 0x81, "s_GUID");
            rep_prop_text(s, 'T', R[i], 1, "s_GUID", "DefaultValue", 0x81, "GenGUID()");
        } else rep_sysfield(s, R[i], "Gen_FSAddress", 0, 1);
        rep_prop_text(s, 'T', R[i], 0, "", "Replicable", 0x80, "T");
        rep_prop_bool(s, 'T', R[i], 0, "", "ReplicableBool", 0x80, 1);
        rep_prop_bool(s, 'T', R[i], 0, "", "ColumnLevelTracking", 0x80, 0);
    }
    rep_prop_text(s, 'T', "MSysTranspAddress", 1, "FSAddress", "ColGeneration", 0x81, "Gen_FSAddress");
    return 0;
}

static int rep_has_field(sqlite3 *s, const char *t, const char *f)
{
    return rep_int(s, 0, "SELECT 1 FROM main.MSysLB_Fields WHERE tbl = %Q AND name = %Q", t, f) == 1;
}
/* a table of the user made a replicated one: the four fields, their indexes, the rows' first lineages; a Memo / OLE
 * Object field its generation field Gen_<field> (Phase 53, VB6 oracle DEV-53 p2). gen: the rows' generation (1 when
 * the database is made replicable, 0 for a table made replicable later in the Design Master) */
static int rep_make_table3(ddb *d, const char *t, int32_t nick, int gen);
static int rep_make_table(ddb *d, const char *t, int32_t nick, int gen)
{
    sqlite3 *s = d->db;
    if (rep_is_v3(s)) return rep_make_table3(d, t, nick, gen);   /* (Jet 3.5: daorep3.inc) */
    repcols c;
    rep_cols(s, t, &c);
    char sql[600];
    dao_rep_internal++;
    /* (in Jet's order in the file: s_Lineage, s_ColLineage, s_GUID, s_Generation) */
    static const char *const F[] = { "s_Lineage", "LONGBINARY", "s_ColLineage", "LONGBINARY", "s_GUID", "GUID", "s_Generation", "LONG", 0 };
    int coltrack = rep_coltrack && d->version != 30;
    {   /* (a table made replicable later: as the set, by its ColumnLevelTracking) */
        repinfo r0;
        rep_info(s, &r0);
        char *ct = r0.on ? rep_user_prop(s, 'D', "", "", "ColumnLevelTracking") : 0;
        if (ct) coltrack = d->version != 30 && strcmp(ct, "0") && strcasecmp(ct, "False");
        free(ct);
    }
    for (int i = 0; F[i]; i += 2) {
        if (!coltrack && !strcmp(F[i], "s_ColLineage")) continue;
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
        rep_sysfield(s, t, gn, 0, 1);
        rep_prop_text(s, 'T', t, 1, c.name[i], "ColGeneration", 0x81, gn);
        char *q = sqlite3_mprintf(", \"%w\" = %d", gn, gen);
        jb_s(&gens, q);
        sqlite3_free(q);
    }
    for (int i = 0; F[i]; i += 2) if (coltrack || strcmp(F[i], "s_ColLineage")) rep_sysfield(s, t, F[i], !strcmp(F[i], "s_GUID"), 1);
    rep_x(s, "UPDATE main.MSysLB_Fields SET defval = 'GenGUID()' WHERE tbl = %Q AND name = 's_GUID'", t);
    snprintf(sql, sizeof sql, "CREATE INDEX s_Generation ON [%s] (s_Generation)", t);
    rep_ddl(d, sql);
    snprintf(sql, sizeof sql, "CREATE UNIQUE INDEX s_GUID ON [%s] (s_GUID)", t);
    rep_ddl(d, sql);
    dao_rep_internal--;
    rep_quiet++;
    if (coltrack)
        rep_x(s, "UPDATE main.\"%w\" SET s_GUID = lb_rep_guid(), s_Generation = %d, s_Lineage = lb_rep_lin(%d, 1), s_ColLineage = lb_rep_collin(%d, 1, %d)%s",
           t, gen, nick, nick, c.n, gens.p ? gens.p : "");
    else
        rep_x(s, "UPDATE main.\"%w\" SET s_GUID = lb_rep_guid(), s_Generation = %d, s_Lineage = lb_rep_lin(%d, 1)%s", t, gen, nick, gens.p ? gens.p : "");
    jb_free(&gens);
    rep_quiet--;
    rep_prop_text(s, 'T', t, 0, "", "ColIsGuid", 0x81, "s_GUID");
    rep_prop_long(s, 'T', t, 0, "", "ColLinPositionsUsed", 0, c.n);
    rep_prop_long(s, 'T', t, 0, "", "CColumnsMissing", 0x80, 0);
    rep_prop_text(s, 'T', t, 0, "", "Replicable", 0x80, "T");
    rep_prop_bool(s, 'T', t, 0, "", "ReplicableBool", 0x80, 1);
    rep_prop_bool(s, 'T', t, 0, "", "ColumnLevelTracking", 0x80, coltrack);
    rep_prop_text(s, 'T', t, 1, "s_GUID", "DefaultValue", 0x81, "GenGUID()");
    if (coltrack) for (int i = 0; i < c.n; i++) rep_prop_long(s, 'T', t, 1, c.name[i], "ColLinPosition", 0x80, i);
    rep_cols_free(&c);
    return 0;
}

static void rep_nick_bytes(int32_t nick, unsigned char b[4]) { put32(b, (uint32_t)nick); }
static int32_t rep_new_nick(void)
{
    int32_t n = 0;
    if (rep_v3) { int16_t h = 0; while (!h) rep_rand((unsigned char *)&h, 2); return h; }   /* (Jet 3.5: a SHORT) */
    while (!n) rep_rand((unsigned char *)&n, 4);
    return n;
}

/* the Nicknames of a generation (MSysGenHistory): the replicas that have it, a set sorted as signed numbers (Jet 4: 4 bytes
 * each, Jet 3.5: 2) - VB6 oracle DEV-53 p9 (Phase 53 part 2); add: one more (0: none); out holds n + 1 entries */
static int rep_nickset2(const unsigned char *in, int n, int win, int32_t add, int w, unsigned char *out)
{
    int32_t v[260]; int k = 0;
    for (int i = 0; i + win <= n && k < 256; i += win) {
        int32_t x = win == 2 ? (int16_t)(in[i] | in[i + 1] << 8) : (int32_t)((uint32_t)in[i] | (uint32_t)in[i + 1] << 8 | (uint32_t)in[i + 2] << 16 | (uint32_t)in[i + 3] << 24);
        v[k++] = x;
    }
    if (add) v[k++] = add;
    for (int i = 1; i < k; i++) { int32_t x = v[i]; int j = i - 1; while (j >= 0 && v[j] > x) { v[j + 1] = v[j]; j--; } v[j + 1] = x; }
    int m = 0;
    for (int i = 0; i < k; i++) {
        if (i && v[i] == v[i - 1]) continue;
        if (w == 2) { out[m] = (unsigned char)v[i]; out[m + 1] = (unsigned char)(v[i] >> 8); }
        else put32(out + m, (uint32_t)v[i]);
        m += w;
    }
    return m;
}
static int rep_nickset(const unsigned char *in, int n, int32_t add, int w, unsigned char *out) { return rep_nickset2(in, n, w, add, w, out); }
static void rep_gen_rows(sqlite3 *s, int gen, const char *gl, const char *gs, const unsigned char *nicks, int nn, int32_t onick)
{
    char now[24];
    rep_now(now);
    unsigned char nb[1100];
    int m = rep_nickset2(nicks, nn > 1024 ? 1024 : nn, 4, 0, rep_nickw, nb);   /* (the callers' entries: 4 bytes) */
    sqlite3_stmt *st = rep_q(s, "INSERT INTO main.MSysGenHistory (GuidSrc, GuidLocal, s_Generation, Nicknames, [Date]) VALUES (%Q, %Q, %d, ?1, %Q)", gs, gl, gen, now);
    if (st) { sqlite3_bind_blob(st, 1, nb, m, SQLITE_TRANSIENT); sqlite3_step(st); sqlite3_finalize(st); }
    (void)onick;
}
/* a replica that has the generations after g0 up to g1 now (-1: all): its nickname in their Nicknames */
static void rep_gen_addnick(sqlite3 *s, int g0, int g1, int32_t nick)
{
    sqlite3_stmt *st = rep_q(s, "SELECT rowid, Nicknames FROM main.MSysGenHistory WHERE s_Generation > %d AND (%d < 0 OR s_Generation <= %d)", g0, g1, g1);
    sqlite3_stmt *up = rep_q(s, "UPDATE main.MSysGenHistory SET Nicknames = ?1 WHERE rowid = ?2");
    while (st && up && sqlite3_step(st) == SQLITE_ROW) {
        unsigned char nb[1100];
        int n = sqlite3_column_bytes(st, 1);
        int m = rep_nickset((const unsigned char *)sqlite3_column_blob(st, 1), n > 1024 ? 1024 : n, nick, rep_nickw, nb);
        sqlite3_bind_blob(up, 1, nb, m, SQLITE_TRANSIENT);
        sqlite3_bind_int64(up, 2, sqlite3_column_int64(st, 0));
        sqlite3_step(up);
        sqlite3_reset(up);
    }
    sqlite3_finalize(st); sqlite3_finalize(up);
}

static int rep_make_replicable3(ddb *d);
/* Replicable = "T": the database made the Design Master of a new replica set */
static int rep_make_replicable(ddb *d)
{
    sqlite3 *s = d->db;
    repinfo ri;
    rep_info(s, &ri);
    if (ri.on) return 0;
    if (d->version == 30) return rep_make_replicable3(d);   /* (Jet 3.5: daorep3.inc, Phase 53 part 2) */
    if (d->version != 40) {
        dao_raise(3251, "DAO.Properties", "Operation is not supported for this type of object.");
        return -1;
    }
    rep_register(s);
    char id[40], gen[40], ta[40], now[24], host[256];
    rep_guid_new(id); rep_guid_new(gen); rep_guid_new(ta);
    rep_now(now);
    rep_host(host, sizeof host);
    int32_t nick = rep_new_nick();
    if (rep_make_systables(d, 0)) return -1;
    /* the user's tables (not KeepLocal, not linked) */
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
    for (int i = 0; i < nt && !r; i++) r = rep_make_table(d, tabs[i], nick, 1);
    if (r) { for (int i = 0; i < nt; i++) free(tabs[i]); free(tabs); return -1; }
    /* the rows of the system tables */
    char g[40];
    static const char *const SYS[] = { "MSysRepInfo", "MSysSchedule", "MSysTranspAddress", 0 };
    for (int i = 0; SYS[i]; i++) { rep_guid_new(g); rep_x(s, "INSERT INTO main.MSysTableGuids (TableName, s_GUID) VALUES (%Q, %Q)", SYS[i], g); }
    for (int i = 0; i < nt; i++) { rep_guid_new(g); rep_x(s, "INSERT INTO main.MSysTableGuids (TableName, s_GUID) VALUES (%Q, %Q)", tabs[i], g); free(tabs[i]); }
    free(tabs);
    rep_quiet++;
    rep_guid_new(g);
    rep_x(s, "INSERT INTO main.MSysRepInfo (SchemaMaster, GlobalDbid, Retention, s_GenGuid, SingleMaster, s_Generation, s_GUID, s_Lineage) "
          "VALUES (%Q, %Q, 60, %Q, 'F', 1, %Q, lb_rep_lin(%d, 1))", id, id, gen, g, nick);
    rep_x(s, "INSERT INTO main.MSysReplicas (ReplicaId, TransporterId, Description, Machinename, UNCPathname, SchemaVersion, SchemaGuid, "
          "ReplicaType, ReadOnly, Nickname, ISentGen, ISentGuid, IRecGen, IRecGuid, LastExchange, Priority, Attributes) VALUES "
          "(%Q, %Q, 'No description', %Q, %Q, 0, '{00000000-0000-0000-0000-000000000000}', 0, 'F', %d, 1, %Q, 1, %Q, %Q, 90, 4096)",
       id, ta, host, d->jetfile, nick, gen, gen, now);
    rep_loc_set(s, id, d->jetfile);
    unsigned char nb[4];
    rep_nick_bytes(nick, nb);
    rep_gen_rows(s, 1, gen, gen, nb, 4, nick);
    rep_x(s, "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (1, %Q, %d, %Q)", gen, nick, now);
    const char *base = strrchr(d->jetfile, '/');
    const char *b2 = strrchr(d->jetfile, '\\');
    if (!base || (b2 && b2 > base)) base = b2;
    base = base ? base + 1 : d->jetfile;
    char bn[256];
    snprintf(bn, sizeof bn, "%s", base);
    char *dot = strrchr(bn, '.');
    if (dot) *dot = 0;
    char desc[600];
    snprintf(desc, sizeof desc, "Unmanaged '%s'\r\non %s", bn, host);
    rep_x(s, "INSERT INTO main.MSysTranspAddress (TransporterId, TransporterDescription, Defunct, PublicFlag, CMCEnable, FSEnable, HTTPEnable, "
          "s_Generation, s_Lineage) VALUES (%Q, %Q, 256, -1, 0, 0, 0, 0, lb_rep_lin(%d, 2))", ta, desc, nick);
    rep_x(s, "INSERT INTO main.MSysSchChange (SchemaVersion, SchemaGuid, Type) VALUES (0, '{00000000-0000-0000-0000-000000000000}', 0)");
    rep_quiet--;
    /* the properties of the database */
    rep_prop_guid(s, 'D', "", "ReplicaId", 0x80, id);
    rep_prop_guid(s, 'D', "", "DefaultPartner", 0x80, 0);
    rep_prop_single(s, 'D', "", "ReplicaPriority", 0x80, 90.0f);
    rep_prop_text(s, 'D', "", 0, "", "Replicable", 0x80, "T");
    rep_prop_bool(s, 'D', "", 0, "", "ReplicableBool", 0x80, 1);
    rep_prop_guid(s, 'D', "", "LastUpdater", 0x81, id);
    rep_prop_bool(s, 'D', "", 0, "", "ColumnLevelTracking", 0x81, rep_coltrack);
    if (d->tds) d->tds->loaded = 0;
    d->jetbase = -1;
    rep_triggers(d);
    return 0;
}

#include "daorepsch.inc"                       /* (Phase 53: the design changes, PartialReplica of a relation) */

/* ---------------------------------------------------------------- generations */
/* the generation fields of a table (Gen_<field>) changed since the last generation (0): the new one */
static void rep_gen_close(sqlite3 *s, const char *t, int g)
{
    sqlite3_stmt *st = rep_q(s, "SELECT name FROM main.MSysLB_Fields WHERE tbl = %Q AND name LIKE 'Gen\\_%%' ESCAPE '\\' AND (IFNULL(misc, 0) & %d) <> 0",
                          t, LB_FLD_JETSYS);
    char **gn = 0; int n = 0;
    while (st && sqlite3_step(st) == SQLITE_ROW) { gn = realloc(gn, sizeof(char *) * (size_t)(n + 1)); gn[n++] = strdup((const char *)sqlite3_column_text(st, 0)); }
    sqlite3_finalize(st);
    for (int i = 0; i < n; i++) { rep_x(s, "UPDATE main.\"%w\" SET \"%w\" = %d WHERE \"%w\" = 0", t, gn[i], g, gn[i]); free(gn[i]); }
    free(gn);
}
/* the changes not yet in a generation (s_Generation 0) put in a new one; the replica's last generation */
static int rep_close_gen(sqlite3 *s, const repinfo *ri)
{
    int gmax = (int)rep_int(s, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    reptab *t;
    int n = rep_tables(s, &t, 1), pending = 0;
    for (int i = 0; i < n && !pending; i++) pending = rep_int(s, 0, "SELECT 1 FROM main.\"%w\" WHERE s_Generation = 0 LIMIT 1", t[i].name) == 1;
    if (!pending) pending = rep_int(s, 0, "SELECT 1 FROM main.MSysTombstone WHERE s_Generation = 0 LIMIT 1") == 1;
    if (pending) {
        int g = gmax + 1;
        rep_quiet++;
        for (int i = 0; i < n; i++) {
            rep_x(s, "UPDATE main.\"%w\" SET s_Generation = %d WHERE s_Generation = 0", t[i].name, g);
            rep_gen_close(s, t[i].name, g);
        }
        rep_x(s, "UPDATE main.MSysTombstone SET s_Generation = %d WHERE s_Generation = 0", g);
        /* the conflicts an exchange by messages recorded (MSysConflicts, the conflict tables) */
        if (rhas_table(s, "MSysConflicts")) rep_x(s, "UPDATE main.MSysConflicts SET s_Generation = %d WHERE s_Generation = 0", g);
        if (rhas_table(s, "MSysSideTables")) {
            sqlite3_stmt *st = rep_q(s, "SELECT DISTINCT SideTable FROM main.MSysSideTables");
            while (st && sqlite3_step(st) == SQLITE_ROW) {
                const char *ct = (const char *)sqlite3_column_text(st, 0);
                if (ct && rhas_table(s, ct) && rep_has_field(s, ct, "s_Generation"))
                    rep_x(s, "UPDATE main.\"%w\" SET s_Generation = %d WHERE s_Generation = 0", ct, g);
            }
            sqlite3_finalize(st);
        }
        rep_quiet--;
        char gl[40], now[24];
        rep_guid_new(gl);
        rep_now(now);
        unsigned char nb[4];
        rep_nick_bytes(ri->nick, nb);
        rep_gen_rows(s, g, gl, gl, nb, 4, ri->nick);
        rep_x(s, "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (%d, %Q, %d, %Q)", g, gl, ri->nick, now);
        gmax = g;
    }
    rep_tables_free(t, n);
    return gmax;
}
static char *rep_gen_guid(sqlite3 *s, int gen)
{
    return rep_text(s, "SELECT GuidLocal FROM main.MSysGenHistory WHERE s_Generation = %d ORDER BY rowid DESC LIMIT 1", gen);
}

/* ---------------------------------------------------------------- files */
static int rep_copy_file(const char *a, const char *b)
{
    FILE *f = fopen(a, "rb"), *g = f ? fopen(b, "wb") : 0;
    if (!f || !g) { if (f) fclose(f); return -1; }
    char buf[65536];
    size_t n;
    int r = 0;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) if (fwrite(buf, 1, n, g) != n) { r = -1; break; }
    fclose(f);
    if (fclose(g)) r = -1;
    return r;
}
static int rep_file_exists(const char *p) { FILE *f = fopen(p, "rb"); if (f) fclose(f); return f != 0; }
static const char *rep_base(const char *p)
{
    const char *a = strrchr(p, '/'), *b = strrchr(p, '\\');
    if (!a || (b && b > a)) a = b;
    return a ? a + 1 : p;
}
/* where a replica is, as Jet keeps it in MSysReplicas: a file of this computer its name (Machinename) and the full path
 * (Pathname), one of a share (\\server\share\...) the server and the path (UNCPathname) - VB6 oracle DEV-53 p1, p3. (Jet
 * gives a replica whose place differs, a file moved or copied, a new ReplicaID at its next exchange, and a Design Master
 * so moved is no longer one.) */
static void rep_loc_set(sqlite3 *s, const char *id, const char *file)
{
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
    if ((full[0] == '\\' && full[1] == '\\') || (full[0] == '/' && full[1] == '/')) {
        char srv[256];
        int i = 0;
        const char *p = full + 2;
        while (*p && *p != '\\' && *p != '/' && i < 255) srv[i++] = *p++;
        srv[i] = 0;
        rep_x(s, "UPDATE main.MSysReplicas SET Machinename = %Q, UNCPathname = %Q, Pathname = NULL WHERE ReplicaId = %Q", srv, full, id);
    } else rep_x(s, "UPDATE main.MSysReplicas SET Machinename = %Q, Pathname = %Q, UNCPathname = NULL WHERE ReplicaId = %Q", host, full, id);
}
static void rep_transp_desc(const char *file, char *out, int cap)
{
    char host[256], bn[256];
    rep_host(host, sizeof host);
    snprintf(bn, sizeof bn, "%s", rep_base(file));
    char *dot = strrchr(bn, '.');
    if (dot) *dot = 0;
    snprintf(out, (size_t)cap, "Unmanaged '%s'\r\non %s", bn, host);
}
static void rep_dao_guid(const char *g, char *out, int cap)     /* DAO's text of a GUID: {guid {...}} */
{
    if (g && *g) snprintf(out, (size_t)cap, "{guid %s}", g); else if (cap) *out = 0;
}

/* ---------------------------------------------------------------- MakeReplica */
static int rep_make_replica(ddb *d, const char *path, const char *desc, int opts)
{
    sqlite3 *s = d->db;
    repinfo ri;
    rep_info(s, &ri);
    if (!ri.on) { dao_raise(3485, "DAO.Database", "The object cannot be replicated because the database is not replicated."); return -1; }
    char *np = native_path(path);
    if (rep_file_exists(np)) { free(np); dao_raise(3204, "DAO.Database", "Database already exists."); return -1; }
    int partial = (opts & 1) != 0, ro = (opts & 2) != 0;
    char id2[40], ta2[40], gg[40], now[24], host[256], td[600];
    rep_guid_new(id2); rep_guid_new(ta2); rep_guid_new(gg);
    rep_now(now);
    rep_host(host, sizeof host);
    int32_t nick2 = rep_new_nick();
    float prio2 = rep_opt_vis != 1 ? 0.0f : rep_opt_prio >= 0 ? (float)rep_opt_prio : (float)(ri.prio * 0.9);   /* (JRO: local, anonymous 0) */
    rep_register(s);
    /* the source: a new generation for the new replica, the replica in its list */
    /* (Jet: the changes not yet in a generation and the new replica in one generation, VB6 oracle DEV-53 p2) */
    int g0 = (int)rep_int(s, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    int g = rep_close_gen(s, &ri);
    rep_gen_addnick(s, -1, -1, nick2);          /* (the new replica has all the generations: its nickname in each) */
    unsigned char nb[8];
    rep_nick_bytes(nick2, nb); rep_nick_bytes(ri.nick, nb + 4);
    /* (no change waiting: no new generation, the new replica's row waits for the next one - VB6 oracle DEV-53 n2) */
    char *gl = rep_gen_guid(s, g);
    rep_guid_norm(gl, gg);
    free(gl);
    (void)g0;
    /* (the design the new replica has: the Design Master's last change, Phase 53) */
    int sv = rep_sch_max(s);
    char *sg = sv ? rep_text(s, "SELECT SchemaGuid FROM main.MSysSchChange WHERE SchemaVersion = %d", sv) : 0;
    char sgn[40];
    if (rep_guid_norm(sg, sgn)) snprintf(sgn, sizeof sgn, "{00000000-0000-0000-0000-000000000000}");
    free(sg);
    if (rep_v3)                                 /* (Jet 3.5: no Priority, Attributes; a partial replica's type 11) */
        rep_x(s, "INSERT INTO main.MSysReplicas (ReplicaId, TransporterId, Description, Machinename, UNCPathname, SchemaVersion, SchemaGuid, "
              "ReplicaType, ReadOnly, Nickname, ISentGen, ISentGuid, IRecGen, IRecGuid, LastExchange, Removed) VALUES "
              "(%Q, %Q, %Q, %Q, %Q, %d, %Q, %d, %Q, %d, %d, %Q, %d, %Q, %Q, 0)",
           id2, ta2, desc && *desc ? desc : "No description", host, np, sv, sgn, partial ? 11 : 0, ro ? "T" : "F", nick2, g, gg, g, gg, now);
    else
    rep_x(s, "INSERT INTO main.MSysReplicas (ReplicaId, TransporterId, Description, Machinename, UNCPathname, SchemaVersion, SchemaGuid, "
          "ReplicaType, ReadOnly, Nickname, ISentGen, ISentGuid, IRecGen, IRecGuid, LastExchange, Priority, Removed, Attributes) VALUES "
          "(%Q, %Q, %Q, %Q, %Q, %d, %Q, %d, %Q, %d, %d, %Q, %d, %Q, %Q, %.9g, 0, %d)",
       id2, ta2, desc && *desc ? desc : "No description", host, np, sv, sgn, partial ? 11 : 0, ro ? "T" : "F", nick2, g, gg, g, gg, now, (double)prio2,
       (rep_opt_vis << 12) | (partial ? 1 : 0) | (ro ? 2 : 0));
    if (rep_opt_vis != 1) rep_x(s, "UPDATE main.MSysReplicas SET ProxyReplica = %Q WHERE ReplicaId = %Q", ri.id, id2);   /* (its parent) */
    rep_loc_set(s, id2, np);
    rep_x(s, "UPDATE main.MSysReplicas SET ISentGen = %d, ISentGuid = %Q, IRecGen = %d, IRecGuid = %Q, LastExchange = %Q WHERE ReplicaId = %Q",
       g, gg, g, gg, now, ri.id);
    rep_transp_desc(np, td, sizeof td);
    rep_quiet++;
    if (rep_v3)
        rep_x(s, "INSERT INTO main.MSysTranspAddress (TransporterId, TransporterDescription, Defunct, PublicFlag, CMCEnable, FSEnable, "
              "s_Generation, s_Lineage) VALUES (%Q, %Q, 256, -1, 0, 0, 0, lb_rep_lin(%d, 1))", ta2, td, ri.nick);
    else
    rep_x(s, "INSERT INTO main.MSysTranspAddress (TransporterId, TransporterDescription, Defunct, PublicFlag, CMCEnable, FSEnable, HTTPEnable, "
          "s_Generation, s_Lineage) VALUES (%Q, %Q, 256, -1, 0, 0, 0, 0, lb_rep_lin(%d, 2))", ta2, td, ri.nick);   /* (a change: 0) */
    rep_levels(s);
    rep_quiet--;
    if (!rep_v3) {
        rep_prop_text(s, 'D', "", 0, "", "ReorderTables", 0x80, "F");
        rep_prop_guid(s, 'D', "", "MostRecentSyncPartner", 0, id2);
    }
    d->jetbase = -1;
    if (db_export(d) || rep_copy_file(d->jetfile, np)) {
        free(np);
        dao_raise(3044, "DAO.Database", "'%s' isn't a valid path.  Make sure that the path name is spelled correctly and that you are connected to the server on which the file resides.", path);
        return -1;
    }
    /* the new replica */
    vbobj o = db_open((dws *)vb_oid(dao_workspace0()), np, 1, 0, "");
    if (!o) { free(np); return -1; }
    ddb *n = (ddb *)vb_oid(o);
    vb_oaddref(o);
    sqlite3 *t = n->db;
    rep_register(t);
    rep_quiet++;
    rep_prop_guid(t, 'D', "", "ReplicaId", 0x80, id2);
    if (!rep_v3) {
        rep_prop_single(t, 'D', "", "ReplicaPriority", 0x80, prio2);
        rep_prop_guid(t, 'D', "", "MostRecentSyncPartner", 0, ri.id);
    }
    if (partial) rep_prop_text(t, 'D', "", 0, "", "PartialClean", 0x80, "T");
    /* (the new replica's own address: its change there, as Jet) */
    rep_x(t, "UPDATE main.MSysTranspAddress SET s_Generation = 0, s_Lineage = lb_rep_lin(%d, %d) WHERE TransporterId = %Q", nick2, rep_v3 ? 1 : 2, ta2);
    rep_x(t, "UPDATE main.MSysReplicas SET ISentGen = %d, ISentGuid = %Q, IRecGen = %d, IRecGuid = %Q WHERE ReplicaId = %Q", g, gg, g, gg, ri.id);
    rep_x(t, "DELETE FROM main.MSysExchangeLog");
    {   /* the tables of this database alone (KeepLocal) are not in the replica */
        char **loc = 0; int nl = 0;
        sqlite3_stmt *lq = rep_q(t, "SELECT name FROM main.MSysLB_Tables WHERE IFNULL(connect, '') = '' AND (attrs & %d) = 0 AND name NOT IN "
                                    "(SELECT TableName FROM main.MSysTableGuids) ORDER BY rowid", (int)0x80000000);
        int hside = rhas_table(t, "MSysSideTables");
        while (lq && sqlite3_step(lq) == SQLITE_ROW) {
            const char *nm = (const char *)sqlite3_column_text(lq, 0);
            if (!nm || !strncasecmp(nm, "MSys", 4)) continue;
            /* (the conflict tables go to the new replica - VB6 oracle DEV-53 n2) */
            if (hside && rep_int(t, 0, "SELECT 1 FROM main.MSysSideTables WHERE SideTable = %Q LIMIT 1", nm) == 1) continue;
            loc = realloc(loc, sizeof(char *) * (size_t)(nl + 1));
            loc[nl++] = strdup(nm);
        }
        sqlite3_finalize(lq);
        for (int i = 0; i < nl; i++) {
            char *q = sqlite3_mprintf("DROP TABLE [%s]", loc[i]);
            rep_ddl(n, q);
            sqlite3_free(q);
            free(loc[i]);
        }
        free(loc);
    }
    if (partial) {
        reptab *rt;
        int nn = rep_tables(t, &rt, 0);
        for (int i = nn - 1; i >= 0; i--) rep_x(t, "DELETE FROM main.\"%w\"", rt[i].name);   /* (the foreign tables first) */
        rep_tables_free(rt, nn);
        rep_make_systables(n, 1);
    }
    rep_quiet--;
    n->jetbase = -1;
    db_close(n);
    vb_orelease(o);
    free(np);
    rep_triggers(d);
    return 0;
}

/* ---------------------------------------------------------------- conflicts */
/* <table>_Conflict: the losing rows (ConflictRowGuid, the table's fields) */
static int rep_conflict_table(ddb *d, const char *t, const char *tguid)
{
    sqlite3 *s = d->db;
    char ct[300];
    snprintf(ct, sizeof ct, "%s_Conflict", t);
    if (rhas_table(s, ct)) return 0;
    jbuf q = { 0 };
    jb_f(&q, "CREATE TABLE [%s] (ConflictRowGuid GUID", ct);
    sqlite3_stmt *st = rep_q(s, "SELECT name, type, size FROM main.MSysLB_Fields WHERE tbl = %Q ORDER BY ord, rowid", t);
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *nm = (const char *)sqlite3_column_text(st, 0);
        int ty = sqlite3_column_int(st, 1), sz = sqlite3_column_int(st, 2);
        const char *tn = ty == dbBoolean ? "BIT" : ty == dbByte ? "BYTE" : ty == dbInteger ? "SHORT" : ty == dbLong ? "LONG" :
                         ty == dbCurrency ? "CURRENCY" : ty == dbSingle ? "SINGLE" : ty == dbDouble ? "DOUBLE" : ty == dbDate ? "DATETIME" :
                         ty == dbBinary ? "BINARY" : ty == dbText ? "TEXT" : ty == dbLongBinary ? "LONGBINARY" : ty == dbMemo ? "MEMO" :
                         ty == dbGUID ? "GUID" : ty == dbDecimal ? "DECIMAL" : "LONG";
        if (ty == dbText || ty == dbBinary) jb_f(&q, ", [%s] %s(%d)", nm, tn, sz ? sz : 255);
        else jb_f(&q, ", [%s] %s", nm, tn);
    }
    sqlite3_finalize(st);
    jb_s(&q, ")");
    int r = rep_ddl(d, q.p);
    jb_free(&q);
    if (r) return -1;
    char sql[400];
    snprintf(sql, sizeof sql, "CREATE INDEX ConflictRowGuid ON [%s] (ConflictRowGuid)", ct); rep_ddl(d, sql);
    snprintf(sql, sizeof sql, "CREATE INDEX s_Generation ON [%s] (s_Generation)", ct); rep_ddl(d, sql);
    snprintf(sql, sizeof sql, "CREATE INDEX s_GUID ON [%s] (s_GUID)", ct); rep_ddl(d, sql);
    rep_x(s, "UPDATE main.MSysLB_Fields SET ord = 0 WHERE tbl = %Q AND name = 'ConflictRowGuid'", ct);
    static const char *const F[] = { "s_ColLineage", "s_Generation", "s_GUID", "s_Lineage", 0 };
    for (int i = 0; F[i]; i++) if (rep_has_field(s, ct, F[i])) rep_sysfield(s, ct, F[i], 0, 1);
    rep_prop_text(s, 'T', ct, 0, "", "KeepLocal", 0x80, "T");
    rep_prop_text(s, 'T', ct, 0, "", "ReplicableConflictTable", 0x80, "T");
    rep_x(s, "INSERT INTO main.MSysSideTables (TableGuid, SideTable) VALUES (%Q, %Q)", tguid, ct);
    if (d->tds) d->tds->loaded = 0;
    return 0;
}

typedef struct repex {                         /* one direction of an exchange */
    ddb *a, *b;                                 /* from, to */
    repinfo *ai, *bi;
    int hw;                                     /* the last generation of a sent to b */
    int ga; char *gaguid;                       /* a's last generation */
    int gb; char gbguid[40];                    /* the generation of b the rows go in (0: not yet made) */
    int skipa;                                  /* a's generation that came from b in this exchange: not sent back */
    int ins, upd, del, sent, tomb, side, errs;
    int nmerge; char (*merge)[2][300];          /* the rows both changed (merged): table, s_GUID (Phase 53) */
    int oneway;                                 /* an export or an import only: a's rows stay as they are (VB6 p8) */
    int hi;                                     /* (a message, Phase 53 part 3: a's generations up to this one only) */
    int msg;                                    /* a is a message of a Synchronizer: a's side is not written; a row of b's
                                                 * that loses is recorded in b only, its winner pending in b (restamp) */
    int restamp;                                /* the conflicts b recorded (its generation of them is due) */
} repex;

static int rep_gen_b(repex *x)                  /* b's generation for what it receives (made the first time) */
{
    if (x->gb) return x->gb;
    sqlite3 *s = x->b->db;
    x->gb = (int)rep_int(s, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory") + 1;
    rep_guid_new(x->gbguid);
    unsigned char nb[8];
    rep_nick_bytes(x->ai->nick, nb); rep_nick_bytes(x->bi->nick, nb + 4);
    rep_gen_rows(s, x->gb, x->gbguid, x->gaguid ? x->gaguid : x->gbguid, nb, 8, x->bi->nick);
    char now[24];
    rep_now(now);
    rep_x(s, "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (%d, %Q, %d, %Q)",
       x->ga, x->gaguid ? x->gaguid : x->gbguid, x->ai->nick, now);
    return x->gb;
}

static double rep_prio_of(sqlite3 *s, int32_t nick, char *id, int cap)
{
    sqlite3_stmt *st = rep_q(s, "SELECT Priority, ReplicaId FROM main.MSysReplicas WHERE Nickname = %d", nick);
    double p = 0;
    if (cap) *id = 0;
    if (st && sqlite3_step(st) == SQLITE_ROW) {
        p = sqlite3_column_double(st, 0);
        if (cap) rep_guid_norm((const char *)sqlite3_column_text(st, 1), id);
    }
    sqlite3_finalize(st);
    return p;
}
/* the winner of two versions of a row: the replica that made the newest change of each, the higher Priority; the
 * same: the lower ReplicaId. 1: x (a's) wins */
static int rep_wins(repex *x, const rlin *la, const rlin *lb, char *wid, char *lid)
{
    char ia[40], ib[40];
    double pa = la->n ? rep_prio_of(x->a->db, la->nick[0], ia, 40) : 0, pb = lb->n ? rep_prio_of(x->b->db, lb->nick[0], ib, 40) : 0;
    if (!la->n) { pa = x->ai->prio; snprintf(ia, 40, "%s", x->ai->id); }
    if (!lb->n) { pb = x->bi->prio; snprintf(ib, 40, "%s", x->bi->id); }
    if (!ia[0]) snprintf(ia, 40, "%s", x->ai->id);
    if (!ib[0]) snprintf(ib, 40, "%s", x->bi->id);
    int aw = pa != pb ? pa > pb : strcasecmp(ia, ib) < 0;
    snprintf(wid, 40, "%s", aw ? ia : ib);
    snprintf(lid, 40, "%s", aw ? ib : ia);
    return aw;
}

/* the losing version of a row (its values in a row of db's table) in the conflict table of both, MSysConflicts */
static void rep_record_conflict(repex *x, const char *t, const char *tguid, ddb *src, sqlite3_int64 srcrow, const char *lguid,
                                const char *wguid, int code, const char *wid, const char *lid)
{
    static const char *const R3713 = "Update/update conflict. Another replica also updated this record.  This record lost the conflict.  Either resubmit your update or delete this conflict record.";
    static const char *const R3715 = "Unique key violation. This record has the same key value as another record, whereas only unique values are permitted.  Either change the key value in this conflict record or the winning record and then resubmit this record, or delete this conflict record.";
    char cid[40];
    rep_guid_new(cid);
    ddb *both[2] = { x->a, x->b };
    for (int k = 0; k < 2; k++) {
        ddb *d = both[k];
        if (x->msg && d != x->b) continue;      /* (a message: the replica whose row lost records it) */
        sqlite3 *s = d->db;
        if (rep_conflict_table(d, t, tguid)) continue;
        char ct[300];
        snprintf(ct, sizeof ct, "%s_Conflict", t);
        /* the columns both have */
        jbuf cols = { 0 };
        sqlite3_stmt *pi = rep_q(s, "PRAGMA main.table_info(\"%w\")", ct);
        while (pi && sqlite3_step(pi) == SQLITE_ROW) {
            const char *cn = (const char *)sqlite3_column_text(pi, 1);
            if (!cn || !strcasecmp(cn, "ConflictRowGuid")) continue;
            char *q = sqlite3_mprintf("\"%w\"", cn);
            jb_f(&cols, "%s%s", cols.n ? ", " : "", q);
            sqlite3_free(q);
        }
        sqlite3_finalize(pi);
        sqlite3_stmt *rd = rep_q(src->db, "SELECT %s FROM main.\"%w\" WHERE rowid = %lld", cols.p ? cols.p : "1", t, srcrow);
        if (rd && sqlite3_step(rd) == SQLITE_ROW) {
            jbuf ins = { 0 };
            jb_f(&ins, "INSERT INTO main.\"%s\" (ConflictRowGuid, %s) VALUES (?1", ct, cols.p);
            int nc = sqlite3_column_count(rd);
            for (int i = 0; i < nc; i++) jb_f(&ins, ", ?%d", i + 2);
            jb_s(&ins, ")");
            sqlite3_stmt *wr = 0;
            if (sqlite3_prepare_v2(s, ins.p, -1, &wr, 0) == SQLITE_OK) {
                sqlite3_bind_text(wr, 1, cid, -1, SQLITE_TRANSIENT);
                for (int i = 0; i < nc; i++) sqlite3_bind_value(wr, i + 2, sqlite3_column_value(rd, i));
                rep_quiet++;
                if (sqlite3_step(wr) != SQLITE_DONE) rep_log("conflict row: %s", sqlite3_errmsg(s));
                /* (a message: the conflict goes in the replica's next generation with the winner - VB6 oracle n2) */
                if (x->msg && rep_has_field(s, ct, "s_Generation"))
                    rep_x(s, "UPDATE main.\"%w\" SET s_Generation = 0 WHERE ConflictRowGuid = %Q", ct, cid);
                rep_quiet--;
            }
            sqlite3_finalize(wr);
            jb_free(&ins);
        }
        sqlite3_finalize(rd);
        jb_free(&cols);
        repinfo *ri = d == x->a ? x->ai : x->bi;
        int gen = x->msg ? 0 : d == x->b ? rep_gen_b(x) : x->ga;
        rep_quiet++;
        rep_x(s, "INSERT INTO main.MSysConflicts (s_Lineage, s_GUID, s_Generation, ConflictIdGuid, BaseTableGuid, BaseRowGuid, BaseGuidSrc, "
              "ConflictDescCode, Reason, LosingReplicaId, WinningReplicaId, WinningRowGuid, WinningGuidSrc) VALUES "
              "(lb_rep_lin(%d, 1), %Q, %d, %Q, %Q, %Q, %Q, %d, %Q, %Q, %Q, %Q, %Q)",
           ri->nick, cid, gen, cid, tguid, lguid, x->gaguid ? x->gaguid : cid, code, code == 3713 ? R3713 : R3715, lid, wid, wguid,
           x->gaguid ? x->gaguid : cid);
        rep_quiet--;
        x->side++;
    }
}

/* a row deleted by the exchange (the loser of a key): its tombstone, Jet's "Error CleanUp" */
static void rep_cleanup_row(ddb *d, const char *t, const char *tguid, sqlite3_int64 row, int gen)
{
    sqlite3 *s = d->db;
    rep_quiet++;
    rep_x(s, "INSERT INTO main.MSysTombstone (TableGuid, s_GUID, s_Generation, Version, Reason, BaseRowLineage, ConflictDescCode) "
          "SELECT %Q, s_GUID, %d, 1, 'Error CleanUp', lb_rep_tomb(s_Lineage, s_ColLineage), -20190 FROM main.\"%w\" WHERE rowid = %lld",
       tguid, gen, t, row);
    rep_x(s, "DELETE FROM main.\"%w\" WHERE rowid = %lld", t, row);
    rep_quiet--;
}

static int blob_eq(sqlite3_value *a, sqlite3_value *b)
{
    int ta = sqlite3_value_type(a), tb = sqlite3_value_type(b);
    if (ta == SQLITE_NULL || tb == SQLITE_NULL) return ta == tb;
    if (ta == SQLITE_INTEGER && tb == SQLITE_INTEGER) return sqlite3_value_int64(a) == sqlite3_value_int64(b);
    if ((ta == SQLITE_FLOAT || ta == SQLITE_INTEGER) && (tb == SQLITE_FLOAT || tb == SQLITE_INTEGER)) return sqlite3_value_double(a) == sqlite3_value_double(b);
    int na = sqlite3_value_bytes(a), nb = sqlite3_value_bytes(b);
    return na == nb && !memcmp(sqlite3_value_blob(a), sqlite3_value_blob(b), (size_t)na);
}

/* one table of one direction */
/* the GUID that names a row of a replicated table (ColIsGuid): s_GUID, TransporterId of MSysTranspAddress */
static void rep_keycol(sqlite3 *s, const char *t, char out[64])
{
    char *k = rep_user_prop(s, 'T', t, "", "ColIsGuid");
    snprintf(out, 64, "%s", k && *k && rep_has_field(s, t, k) ? k : !strcasecmp(t, "MSysTranspAddress") ? "TransporterId" : "s_GUID");
    free(k);
}
static void rep_send_table(repex *x, const reptab *tt, const char *filter)
{
    sqlite3 *A = x->a->db, *B = x->b->db;
    const char *t = tt->name;
    char key[64];
    rep_keycol(A, t, key);
    if (!rhas_table(B, t)) return;
    /* the columns both have */
    char **cn = 0; int nc = 0;
    sqlite3_stmt *pi = rep_q(B, "PRAGMA main.table_info(\"%w\")", t);
    while (pi && sqlite3_step(pi) == SQLITE_ROW) {
        const char *c = (const char *)sqlite3_column_text(pi, 1);
        if (!c || !rep_has_field(A, t, c)) continue;
        cn = realloc(cn, sizeof(char *) * (size_t)(nc + 1));
        cn[nc++] = strdup(c);
    }
    sqlite3_finalize(pi);
    int ig = -1, il = -1, icl = -1, igen = -1;
    int *isgen = calloc((size_t)(nc + 1), sizeof(int));     /* the generation fields of Memo / OLE fields (Phase 53) */
    for (int i = 0; i < nc; i++) isgen[i] = !strncasecmp(cn[i], "Gen_", 4) && rep_int(A, 0, "SELECT IFNULL(misc, 0) & %d FROM main.MSysLB_Fields "
                                                         "WHERE tbl = %Q AND name = %Q", LB_FLD_JETSYS, t, cn[i]) != 0;
    jbuf cl = { 0 };
    for (int i = 0; i < nc; i++) {
        char *q = sqlite3_mprintf("\"%w\"", cn[i]);
        jb_f(&cl, "%s%s", i ? ", " : "", q);
        sqlite3_free(q);
        if (!strcasecmp(cn[i], key)) ig = i;
        else if (!strcasecmp(cn[i], "s_Lineage")) il = i;
        else if (!strcasecmp(cn[i], "s_ColLineage")) icl = i;
        else if (!strcasecmp(cn[i], "s_Generation")) igen = i;
    }
    if (ig < 0 || il < 0 || igen < 0) goto done;
    repcols uc;
    rep_cols(A, t, &uc);
    int *ucol = calloc((size_t)(uc.n + 1), sizeof(int));      /* the index in cn of each user column */
    for (int k = 0; k < uc.n; k++) { ucol[k] = -1; for (int i = 0; i < nc; i++) if (!strcasecmp(cn[i], uc.name[k])) ucol[k] = i; }
    jbuf sel = { 0 };
    jb_f(&sel, "SELECT rowid, %s FROM main.\"%s\" WHERE s_Generation > %d", cl.p, t, x->hw);
    if (x->hi) jb_f(&sel, " AND s_Generation <= %d", x->hi);
    if (x->skipa) jb_f(&sel, " AND s_Generation <> %d", x->skipa);
    if (filter && *filter) jb_f(&sel, " AND (%s)", filter);
    sqlite3_stmt *rs = 0;
    if (sqlite3_prepare_v2(A, sel.p, -1, &rs, 0) != SQLITE_OK) { rep_log("%s: %s", sel.p, sqlite3_errmsg(A)); rs = 0; }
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
        x->sent++;
        sqlite3_int64 arow = sqlite3_column_int64(rs, 0);
        const char *guid = (const char *)sqlite3_column_text(rs, ig + 1);
        if (!guid) continue;
        rlin la;
        lin_parse(sqlite3_column_blob(rs, il + 1), sqlite3_column_bytes(rs, il + 1), &la);
        /* b's version */
        jbuf fq = { 0 };
        jb_f(&fq, "SELECT rowid, %s FROM main.\"%s\" WHERE \"%s\" = ?1", cl.p, t, key);
        sqlite3_stmt *fb = 0;
        sqlite3_prepare_v2(B, fq.p, -1, &fb, 0);
        jb_free(&fq);
        if (fb) sqlite3_bind_text(fb, 1, guid, -1, SQLITE_TRANSIENT);
        int found = fb && sqlite3_step(fb) == SQLITE_ROW;
        int gb = rep_gen_b(x);
        if (!found) {
            /* deleted there already (its tombstone's lineage newer)? */
            sqlite3_stmt *ts = rep_q(B, "SELECT BaseRowLineage FROM main.MSysTombstone WHERE s_GUID = %Q", guid);
            int dead = 0;
            if (ts && sqlite3_step(ts) == SQLITE_ROW) {
                const unsigned char *b = sqlite3_column_blob(ts, 0);
                int n = sqlite3_column_bytes(ts, 0);
                if (b && n >= 8) {
                    uint32_t l1 = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
                    rlin lt;
                    lin_parse(b + 8, (int)l1 <= n - 8 ? (int)l1 : n - 8, &lt);
                    dead = lin_dom(&lt, &la);
                } else dead = 1;
            }
            sqlite3_finalize(ts);
            if (dead) { sqlite3_finalize(fb); continue; }
            sqlite3_stmt *wi = 0;
            sqlite3_prepare_v2(B, ins.p, -1, &wi, 0);
            for (int i = 0; wi && i < nc; i++) {
                if (i == igen || isgen[i]) sqlite3_bind_int(wi, i + 1, gb);
                else sqlite3_bind_value(wi, i + 1, sqlite3_column_value(rs, i + 1));
            }
            rep_quiet++;
            int rc = wi ? sqlite3_step(wi) : SQLITE_ERROR;
            rep_quiet--;
            sqlite3_finalize(wi);
            if (rc == SQLITE_DONE) { x->ins++; sqlite3_finalize(fb); continue; }
            /* a key of b's other row (3715): the newest change of the replica of the higher Priority wins */
            int ext = sqlite3_extended_errcode(B);
            if ((ext & 0xff) != SQLITE_CONSTRAINT) { x->errs++; rep_log("insert into %s: %s", t, sqlite3_errmsg(B)); sqlite3_finalize(fb); continue; }
            /* which row of b: one with the same values in a unique index (the primary key first) */
            sqlite3_int64 brow = -1;
            sqlite3_stmt *ix = rep_q(B, "SELECT fields FROM main.MSysLB_Indexes WHERE tbl = %Q AND (isprimary <> 0 OR isunique <> 0) ORDER BY isprimary DESC", t);
            while (brow < 0 && ix && sqlite3_step(ix) == SQLITE_ROW) {
                const char *f = (const char *)sqlite3_column_text(ix, 0);
                if (!f) continue;
                jbuf w = { 0 };
                jb_f(&w, "SELECT rowid FROM main.\"%s\" WHERE 1", t);
                char *fl = strdup(f);
                int ok = 1, nb = 0;
                int bi[10];
                for (char *p = fl, *nx; p && *p && nb < 10; p = nx) {   /* "+a;-b": the fields of the index */
                    nx = strchr(p, ';');
                    if (nx) *nx++ = 0;
                    if (*p == '+' || *p == '-') p++;
                    int k = -1;
                    for (int i = 0; i < nc; i++) if (!strcasecmp(cn[i], p)) k = i;
                    if (k < 0 || k == ig) { ok = 0; break; }
                    char *q = sqlite3_mprintf("\"%w\"", p);
                    jb_f(&w, " AND %s = ?%d", q, nb + 1);
                    sqlite3_free(q);
                    bi[nb++] = k;
                }
                free(fl);
                if (ok && nb) {
                    sqlite3_stmt *fs = 0;
                    if (sqlite3_prepare_v2(B, w.p, -1, &fs, 0) == SQLITE_OK) {
                        for (int i = 0; i < nb; i++) sqlite3_bind_value(fs, i + 1, sqlite3_column_value(rs, bi[i] + 1));
                        if (sqlite3_step(fs) == SQLITE_ROW) brow = sqlite3_column_int64(fs, 0);
                    }
                    sqlite3_finalize(fs);
                }
                jb_free(&w);
            }
            sqlite3_finalize(ix);
            if (brow < 0) { x->errs++; sqlite3_finalize(fb); continue; }
            rlin lb;
            sqlite3_stmt *bl = rep_q(B, "SELECT s_Lineage, s_GUID FROM main.\"%w\" WHERE rowid = %lld", t, brow);
            char bguid[40] = "";
            if (bl && sqlite3_step(bl) == SQLITE_ROW) {
                lin_parse(sqlite3_column_blob(bl, 0), sqlite3_column_bytes(bl, 0), &lb);
                snprintf(bguid, sizeof bguid, "%s", sqlite3_column_text(bl, 1) ? (const char *)sqlite3_column_text(bl, 1) : "");
            } else lb.n = 0;
            sqlite3_finalize(bl);
            char wid[40], lid[40];
            int awin = rep_wins(x, &la, &lb, wid, lid);
            if (x->msg && !awin) { sqlite3_finalize(fb); continue; }   /* (a message's row lost: the sender records it) */
            if (awin) {
                rep_record_conflict(x, t, tt->guid, x->b, brow, bguid, guid, 3715, wid, lid);
                if (x->msg) x->restamp++;
                rep_cleanup_row(x->b, t, tt->guid, brow, gb);
                sqlite3_prepare_v2(B, ins.p, -1, &wi, 0);
                for (int i = 0; wi && i < nc; i++) {
                    if (i == igen || isgen[i]) sqlite3_bind_int(wi, i + 1, gb);
                    else sqlite3_bind_value(wi, i + 1, sqlite3_column_value(rs, i + 1));
                }
                rep_quiet++;
                if (wi && sqlite3_step(wi) == SQLITE_DONE) x->ins++; else x->errs++;
                rep_quiet--;
                sqlite3_finalize(wi);
            } else {
                rep_record_conflict(x, t, tt->guid, x->a, arow, guid, bguid, 3715, wid, lid);
                /* the loser goes from a too, its tombstone in both */
                rep_quiet++;
                rep_x(B, "INSERT INTO main.MSysTombstone (TableGuid, s_GUID, s_Generation, Version, Reason, BaseRowLineage, ConflictDescCode) "
                      "VALUES (%Q, %Q, %d, 1, 'Error CleanUp', ?, -20190)", tt->guid, guid, gb);
                rep_quiet--;
                rep_cleanup_row(x->a, t, tt->guid, arow, x->ga);
            }
            sqlite3_finalize(fb);
            continue;
        }
        sqlite3_int64 brow = sqlite3_column_int64(fb, 0);
        rlin lb;
        lin_parse(sqlite3_column_blob(fb, il + 1), sqlite3_column_bytes(fb, il + 1), &lb);
        if (lin_dom(&lb, &la)) { sqlite3_finalize(fb); continue; }     /* b has it already */
        if (lin_dom(&la, &lb) && x->msg && icl >= 0) {
            /* (a message: a row whose fields b has all seen - the winner of a conflict sent back with the loser's lineage
             * - changes nothing there: VB6 oracle DEV-53 i2, n2) */
            static const unsigned char Z8b[8];
            const unsigned char *ca = sqlite3_column_blob(rs, icl + 1), *cb = sqlite3_column_blob(fb, icl + 1);
            int ka = sqlite3_column_bytes(rs, icl + 1), kb = sqlite3_column_bytes(fb, icl + 1), newer = 0;
            for (int p = 0; ca && p + 8 <= ka && !newer; p += 8) {
                const unsigned char *pb = cb && kb >= p + 8 ? cb + p : Z8b;
                if (!memcmp(ca + p, pb, 8)) continue;
                rlin ea;
                lin_parse(ca + p, 8, &ea);
                if (ea.n && lin_of(&lb, ea.nick[0]) < ea.ver[0]) newer = 1;
            }
            if (!newer) { sqlite3_finalize(fb); continue; }
        }
        if (lin_dom(&la, &lb)) {                                       /* newer: b's row replaced */
            sqlite3_stmt *wu = 0;
            sqlite3_prepare_v2(B, upd.p, -1, &wu, 0);
            for (int i = 0; wu && i < nc; i++) {
                if (i == igen) sqlite3_bind_int(wu, i + 1, gb);
                else if (isgen[i]) {            /* (the field came: this generation; else as it was) */
                    if (sqlite3_column_int(rs, i + 1) > x->hw) sqlite3_bind_int(wu, i + 1, gb);
                    else sqlite3_bind_value(wu, i + 1, sqlite3_column_value(fb, i + 1));
                }
                else sqlite3_bind_value(wu, i + 1, sqlite3_column_value(rs, i + 1));
            }
            if (wu) sqlite3_bind_int64(wu, nc + 1, brow);
            rep_quiet++;
            if (wu && sqlite3_step(wu) == SQLITE_DONE) x->upd++; else { x->errs++; rep_log("update %s: %s", t, sqlite3_errmsg(B)); }
            rep_quiet--;
            sqlite3_finalize(wu);
            sqlite3_finalize(fb);
            continue;
        }
        /* both changed: by columns (s_ColLineage); a column changed on both sides: the winner's */
        rlin lm;
        lin_merge(&la, &lb, &lm);
        int k8 = icl >= 0 ? sqlite3_column_bytes(rs, icl + 1) : 0, b8 = icl >= 0 ? sqlite3_column_bytes(fb, icl + 1) : 0;
        const unsigned char *ca = icl >= 0 ? sqlite3_column_blob(rs, icl + 1) : 0, *cb = icl >= 0 ? sqlite3_column_blob(fb, icl + 1) : 0;
        int clash = icl < 0 && !tt->sys;        /* (a system table's row: the newest, no conflict) */
        int na = icl < 0 ? 0 : uc.n;
        x->merge = realloc(x->merge, sizeof *x->merge * (size_t)(x->nmerge + 1));
        snprintf(x->merge[x->nmerge][0], 300, "%s", t);
        snprintf(x->merge[x->nmerge][1], 300, "%s", guid);
        x->nmerge++;
        int *takea = calloc((size_t)(na + 1), sizeof(int));
        static const unsigned char Z8[8];
        for (int k = 0; k < na && !clash; k++) {
            int p = uc.pos[k];
            if (!ca || !cb) { clash = 1; break; }
            /* (an entry one side has not yet: a field added since, never changed there, Phase 53) */
            const unsigned char *pa = k8 >= (p + 1) * 8 ? ca + p * 8 : Z8, *pb = b8 >= (p + 1) * 8 ? cb + p * 8 : Z8;
            if (!memcmp(pa, pb, 8)) continue;
            rlin ea, eb;
            lin_parse(pa, 8, &ea); lin_parse(pb, 8, &eb);
            int aseen = ea.n && lin_of(&lb, ea.nick[0]) >= ea.ver[0];      /* b has seen a's change of it */
            int bseen = eb.n && lin_of(&la, eb.nick[0]) >= eb.ver[0];
            if (!eb.n || !ea.n) takea[k] = !eb.n;      /* (one side never had the field changed: the other's) */
            else if (!aseen && !bseen) {
                /* the same value both: no conflict */
                if (ucol[k] >= 0 && blob_eq(sqlite3_column_value(rs, ucol[k] + 1), sqlite3_column_value(fb, ucol[k] + 1))) takea[k] = 0;
                else clash = 1;
            } else takea[k] = !aseen;
        }
        char wid[40], lid[40];
        int aw = 1;
        if (clash || icl < 0) aw = rep_wins(x, &la, &lb, wid, lid);
        if (x->msg && !aw) {                    /* (a message whose row lost: b keeps its own, the sender records it) */
            x->nmerge--;
            free(takea);
            sqlite3_finalize(fb);
            continue;
        }
        if (x->msg) lin_merge(&lb, &la, &lm);   /* (b's own entries first: VB6 oracle DEV-53 i2) */
        /* the row of both: the winner's values (or the merge), the merged lineage */
        unsigned char *cm = 0;
        int cmn = 0;
        if (icl >= 0 && ca && cb) {
            cmn = k8 > b8 ? k8 : b8;
            cm = calloc((size_t)cmn, 1);
            memcpy(cm, aw ? ca : cb, (size_t)(aw ? k8 : b8));
            if (!clash) for (int k = 0; k < na; k++) {
                int p = uc.pos[k];
                if ((p + 1) * 8 > cmn) continue;
                const unsigned char *pa = k8 >= (p + 1) * 8 ? ca + p * 8 : Z8, *pb = b8 >= (p + 1) * 8 ? cb + p * 8 : Z8;
                memcpy(cm + p * 8, takea[k] ? pa : pb, 8);
            }
        }
        int ln;
        unsigned char *lbuf = lin_build(&lm, &ln);
        if (clash) {
            if (aw) rep_record_conflict(x, t, tt->guid, x->b, brow, guid, guid, 3713, wid, lid);
            else rep_record_conflict(x, t, tt->guid, x->a, arow, guid, guid, 3713, wid, lid);
            if (x->msg) x->restamp++;
        }
        /* b: */
        sqlite3_stmt *wu = 0;
        sqlite3_prepare_v2(B, upd.p, -1, &wu, 0);
        for (int i = 0; wu && i < nc; i++) {
            int uk = -1;
            for (int k = 0; k < na; k++) if (ucol[k] == i) uk = k;
            if (i == igen) sqlite3_bind_int(wu, i + 1, x->msg ? 0 : gb);     /* (a message: pending, b sends it) */
            else if (isgen[i]) {
                if (x->msg) sqlite3_bind_int(wu, i + 1, 0);
                else if (sqlite3_column_int(rs, i + 1) > x->hw) sqlite3_bind_int(wu, i + 1, gb);
                else sqlite3_bind_value(wu, i + 1, sqlite3_column_value(fb, i + 1));
            }
            else if (i == il) sqlite3_bind_blob(wu, i + 1, lbuf, ln, SQLITE_TRANSIENT);
            else if (i == icl && cm) sqlite3_bind_blob(wu, i + 1, cm, cmn, SQLITE_TRANSIENT);
            else if (uk >= 0 && !clash) sqlite3_bind_value(wu, i + 1, takea[uk] ? sqlite3_column_value(rs, i + 1) : sqlite3_column_value(fb, i + 1));
            else sqlite3_bind_value(wu, i + 1, aw ? sqlite3_column_value(rs, i + 1) : sqlite3_column_value(fb, i + 1));
        }
        if (wu) sqlite3_bind_int64(wu, nc + 1, brow);
        rep_quiet++;
        if (wu && sqlite3_step(wu) == SQLITE_DONE) x->upd++; else x->errs++;
        sqlite3_finalize(wu);
        /* a: the same values (the next exchange need not send them back) */
        jbuf ua = { 0 };
        jb_f(&ua, "UPDATE main.\"%s\" SET ", t);
        int first = 1;
        for (int i = 0; i < nc; i++) {
            if (i == igen || isgen[i]) continue;
            char *q = sqlite3_mprintf("\"%w\"", cn[i]);
            jb_f(&ua, "%s%s = ?%d", first ? "" : ", ", q, i + 1);
            sqlite3_free(q);
            first = 0;
        }
        jb_f(&ua, " WHERE rowid = ?%d", nc + 1);
        sqlite3_stmt *wa = 0;
        if (!x->oneway && !x->msg && sqlite3_prepare_v2(A, ua.p, -1, &wa, 0) == SQLITE_OK) {
            for (int i = 0; i < nc; i++) {
                if (i == igen || isgen[i]) continue;
                int uk = -1;
                for (int k = 0; k < na; k++) if (ucol[k] == i) uk = k;
                if (i == il) sqlite3_bind_blob(wa, i + 1, lbuf, ln, SQLITE_TRANSIENT);
                else if (i == icl && cm) sqlite3_bind_blob(wa, i + 1, cm, cmn, SQLITE_TRANSIENT);
                else if (uk >= 0 && !clash) sqlite3_bind_value(wa, i + 1, takea[uk] ? sqlite3_column_value(rs, i + 1) : sqlite3_column_value(fb, i + 1));
                else sqlite3_bind_value(wa, i + 1, aw ? sqlite3_column_value(rs, i + 1) : sqlite3_column_value(fb, i + 1));
            }
            sqlite3_bind_int64(wa, nc + 1, arow);
            sqlite3_step(wa);
        }
        sqlite3_finalize(wa);
        jb_free(&ua);
        rep_quiet--;
        free(lbuf); free(cm); free(takea);
        sqlite3_finalize(fb);
    }
    sqlite3_finalize(rs);
    jb_free(&ins); jb_free(&upd);
    free(ucol);
    rep_cols_free(&uc);
done:
    jb_free(&cl);
    for (int i = 0; i < nc; i++) free(cn[i]);
    free(cn);
    free(isgen);
}

/* the tombstones of one direction */
static void rep_send_tombstones(repex *x)
{
    sqlite3 *A = x->a->db, *B = x->b->db;
    reptab *bt;
    int nbt = rep_tables(B, &bt, 1);
    char skip[48] = "";
    if (x->skipa) snprintf(skip, sizeof skip, " AND s_Generation <> %d", x->skipa);
    char hi[48] = "";
    if (x->hi) snprintf(hi, sizeof hi, " AND s_Generation <= %d", x->hi);
    sqlite3_stmt *ts = rep_q(A, "SELECT TableGuid, s_GUID, Version, Reason, BaseRowLineage, ConflictDescCode FROM main.MSysTombstone "
                             "WHERE s_Generation > %d%s%s", x->hw, skip, hi);
    while (ts && sqlite3_step(ts) == SQLITE_ROW) {
        x->tomb++;
        char tg[40];
        rep_guid_norm((const char *)sqlite3_column_text(ts, 0), tg);
        const char *guid = (const char *)sqlite3_column_text(ts, 1);
        if (!guid) continue;
        if (rep_int(B, 0, "SELECT 1 FROM main.MSysTombstone WHERE s_GUID = %Q", guid) == 1) continue;
        int gb = rep_gen_b(x);
        const unsigned char *b = sqlite3_column_blob(ts, 4);
        int n = sqlite3_column_bytes(ts, 4);
        rlin lt = { 0 };
        if (b && n >= 8) {
            uint32_t l1 = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
            lin_parse(b + 8, (int)l1 <= n - 8 ? (int)l1 : n - 8, &lt);
        }
        const char *tn = 0;
        for (int i = 0; i < nbt; i++) if (!strcasecmp(bt[i].guid, tg)) tn = bt[i].name;
        int keep = 0;
        if (tn) {
            sqlite3_stmt *r = rep_q(B, "SELECT rowid, s_Lineage FROM main.\"%w\" WHERE s_GUID = %Q", tn, guid);
            if (r && sqlite3_step(r) == SQLITE_ROW) {
                rlin lb;
                lin_parse(sqlite3_column_blob(r, 1), sqlite3_column_bytes(r, 1), &lb);
                if (lin_dom(&lt, &lb)) {
                    rep_quiet++;
                    rep_x(B, "DELETE FROM main.\"%w\" WHERE rowid = %lld", tn, sqlite3_column_int64(r, 0));
                    rep_quiet--;
                    x->del++;
                } else keep = 1;               /* changed there after: the row stays */
            }
            sqlite3_finalize(r);
        }
        if (keep) continue;
        sqlite3_stmt *w = rep_q(B, "INSERT INTO main.MSysTombstone (TableGuid, s_GUID, s_Generation, Version, Reason, BaseRowLineage, ConflictDescCode) "
                                "VALUES (%Q, %Q, %d, ?1, ?2, ?3, ?4)", tg, guid, gb);
        if (w) {
            sqlite3_bind_value(w, 1, sqlite3_column_value(ts, 2));
            sqlite3_bind_value(w, 2, sqlite3_column_value(ts, 3));
            sqlite3_bind_value(w, 3, sqlite3_column_value(ts, 4));
            sqlite3_bind_value(w, 4, sqlite3_column_value(ts, 5));
            rep_quiet++;
            sqlite3_step(w);
            rep_quiet--;
        }
        sqlite3_finalize(w);
    }
    sqlite3_finalize(ts);
    rep_tables_free(bt, nbt);
}

/* the rows of a table a has that b has not (by the key column): conflict tables, MSysConflicts, tombstones */
static void rep_copy_missing(sqlite3 *A, sqlite3 *B, const char *t, const char *key)
{
    if (!rhas_table(A, t) || !rhas_table(B, t)) return;
    char **cn = 0; int nc = 0;
    sqlite3_stmt *pi = rep_q(B, "PRAGMA main.table_info(\"%w\")", t);
    while (pi && sqlite3_step(pi) == SQLITE_ROW) {
        const char *c = (const char *)sqlite3_column_text(pi, 1);
        if (!c || !rep_has_field(A, t, c)) continue;
        cn = realloc(cn, sizeof(char *) * (size_t)(nc + 1));
        cn[nc++] = strdup(c);
    }
    sqlite3_finalize(pi);
    int ik = -1;
    jbuf cl = { 0 }, ins = { 0 };
    for (int k = 0; k < nc; k++) {
        char *q = sqlite3_mprintf("\"%w\"", cn[k]);
        jb_f(&cl, "%s%s", k ? ", " : "", q);
        sqlite3_free(q);
        if (!strcasecmp(cn[k], key)) ik = k;
    }
    if (ik >= 0) {
        jb_f(&ins, "INSERT INTO main.\"%s\" (%s) VALUES (", t, cl.p);
        for (int k = 0; k < nc; k++) jb_f(&ins, "%s?%d", k ? ", " : "", k + 1);
        jb_s(&ins, ")");
        sqlite3_stmt *rd = rep_q(A, "SELECT %s FROM main.\"%w\"", cl.p, t);
        sqlite3_stmt *ex = rep_q(B, "SELECT 1 FROM main.\"%w\" WHERE \"%w\" = ?1", t, key);
        sqlite3_stmt *wr = 0;
        sqlite3_prepare_v2(B, ins.p, -1, &wr, 0);
        rep_quiet++;
        while (rd && ex && wr && sqlite3_step(rd) == SQLITE_ROW) {
            sqlite3_bind_value(ex, 1, sqlite3_column_value(rd, ik));
            int have = sqlite3_step(ex) == SQLITE_ROW;
            sqlite3_reset(ex);
            if (have) continue;
            for (int k = 0; k < nc; k++) sqlite3_bind_value(wr, k + 1, sqlite3_column_value(rd, k));
            sqlite3_step(wr);
            sqlite3_reset(wr);
        }
        rep_quiet--;
        sqlite3_finalize(rd); sqlite3_finalize(ex); sqlite3_finalize(wr);
    }
    jb_free(&cl); jb_free(&ins);
    for (int k = 0; k < nc; k++) free(cn[k]);
    free(cn);
}
/* the conflicts a has: in b too (the conflict tables of its replicated tables, MSysConflicts) */
static void rep_copy_conflicts(sqlite3 *A, sqlite3 *B)
{
    reptab *tt;
    int n = rep_tables(A, &tt, 0);
    for (int i = 0; i < n; i++) {
        char ct[300];
        snprintf(ct, sizeof ct, "%s_Conflict", tt[i].name);
        rep_copy_missing(A, B, ct, "ConflictRowGuid");
    }
    rep_tables_free(tt, n);
    rep_copy_missing(A, B, "MSysConflicts", "ConflictIdGuid");
}

/* the replicas a knows that b does not: in b's list */
static void rep_merge_replicas(sqlite3 *A, sqlite3 *B)
{
    /* (the columns both have: Jet 3.5's MSysReplicas has fewer) */
    jbuf cl = { 0 };
    int n = 0;
    sqlite3_stmt *pi = rep_q(A, "PRAGMA main.table_info(MSysReplicas)");
    while (pi && sqlite3_step(pi) == SQLITE_ROW) {
        const char *c = (const char *)sqlite3_column_text(pi, 1);
        if (!c || !strcasecmp(c, "ISentGen") || !strcasecmp(c, "ISentGuid") || !strcasecmp(c, "IRecGen") || !strcasecmp(c, "IRecGuid") ||
            !strcasecmp(c, "HostInfo") || !strcasecmp(c, "SynchHooks") || !strcasecmp(c, "LastScheduledExchange") || !rep_has_field(B, "MSysReplicas", c)) continue;
        char *q = sqlite3_mprintf("\"%w\"", c);
        jb_f(&cl, "%s%s", n++ ? ", " : "", q);
        sqlite3_free(q);
    }
    sqlite3_finalize(pi);
    if (!n) return;
    sqlite3_stmt *st = rep_q(A, "SELECT rowid, ReplicaId FROM main.MSysReplicas");
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *id = (const char *)sqlite3_column_text(st, 1);
        if (!id || rep_int(B, 0, "SELECT 1 FROM main.MSysReplicas WHERE ReplicaId = %Q", id) == 1) continue;
        sqlite3_stmt *rd = rep_q(A, "SELECT %s FROM main.MSysReplicas WHERE rowid = %lld", cl.p, sqlite3_column_int64(st, 0));
        if (rd && sqlite3_step(rd) == SQLITE_ROW) {
            jbuf ins = { 0 };
            jb_f(&ins, "INSERT INTO main.MSysReplicas (%s, ISentGen, ISentGuid, IRecGen, IRecGuid) VALUES (", cl.p);
            for (int i = 0; i < n; i++) jb_f(&ins, "?%d, ", i + 1);
            jb_s(&ins, "0, '{00000000-0000-0000-0000-000000000000}', 0, '{00000000-0000-0000-0000-000000000000}')");
            sqlite3_stmt *w = 0;
            if (sqlite3_prepare_v2(B, ins.p, -1, &w, 0) == SQLITE_OK) {
                for (int i = 0; i < n; i++) sqlite3_bind_value(w, i + 1, sqlite3_column_value(rd, i));
                sqlite3_step(w);
            }
            sqlite3_finalize(w);
            jb_free(&ins);
        }
        sqlite3_finalize(rd);
    }
    sqlite3_finalize(st);
    jb_free(&cl);
}

/* one replica's row of an exchange: x what it received (the rows inserted, updated, deleted there), y what it sent (Jet's
 * RowsSent, TombstonesSent: VB6 oracle DEV-53 p9) */
static void rep_log_exchange(ddb *d, const char *xid, int32_t rnick, const char *rta, int here, int type, const char *start, repex *x, int sendgen,
                             int schsent, int schrecv, const char *transp, repex *y)
{
    if (!transp) transp = "DIRECT";
    char now[24];
    rep_now(now);
    rep_x(d->db, "INSERT INTO main.MSysExchangeLog (ExchangeID, RemoteNickname, TransporterId, InitiatedHere, Scheduled, ExchangeType, Status, "
              "TransportType, ActualTransportType, StartTime, LastCommunication, SendGen, SchemaVersion, TableCount, RowsInserted, RowsDeleted, "
              "RowsUpdated, RowsSent, TombstonesSent, ErrorsGenerated, SideTableRows, SchemaChangesSent, SchemaChangesReceived) VALUES "
              "(%Q, %d, %Q, %d, 0, %d, 2, %Q, %Q, %Q, %Q, %d, %d, 0, %d, %d, %d, %d, %d, %d, %d, %d, %d)",
       xid, rnick, rta ? rta : "{00000000-0000-0000-0000-000000000000}", here ? -1 : 0, type, transp, transp, start, now, sendgen, rep_sch_max(d->db),
       x ? x->ins : 0, x ? x->del : 0, x ? x->upd : 0, y ? y->sent : 0, y ? y->tomb : 0, x ? x->errs : 0, x ? x->side : 0, schsent, schrecv);
}

/* the filter of a partial replica for a table (SQLite text, malloc), 0: no row: its ReplicaFilter, or the records of a
 * relationship whose PartialReplica is True (MSysFilters FilterType 2: those whose record of the referenced table is in
 * the replica, Phase 53) */
static char *rep_filter_sql2(sqlite3 *s, const char *tguid, int depth, const char *self)
{
    if (!rhas_table(s, "MSysFilters") || depth > 8) return 0;
    jbuf all = { 0 };
    char *f = rep_text(s, "SELECT Filter FROM main.MSysFilters WHERE TableGuid = %Q AND FilterType = 1", tguid);
    if (f) {
        jbuf out = { 0 };
        char em[256];
        if (jet_expr(f, &out, 1, em, sizeof em) == 0 && out.p) jb_f(&all, "(%s)", out.p);
        jb_free(&out);
        free(f);
    }
    char *tn = rep_text(s, "SELECT TableName FROM main.MSysTableGuids WHERE s_GUID = %Q COLLATE NOCASE", tguid);
    sqlite3_stmt *st = tn && rhas_table(s, "MSysLB_Relations") ?
        rep_q(s, "SELECT r.tbl, r.fields, g.s_GUID FROM main.MSysFilters f JOIN main.MSysLB_Relations r ON r.name = f.Filter COLLATE NOCASE "
                 "JOIN main.MSysTableGuids g ON g.TableName = r.tbl COLLATE NOCASE WHERE f.TableGuid = %Q AND f.FilterType = 2 "
                 "AND r.ftbl = %Q COLLATE NOCASE", tguid, tn) : 0;
    while (st && sqlite3_step(st) == SQLITE_ROW) {
        const char *pt = (const char *)sqlite3_column_text(st, 0), *fl = (const char *)sqlite3_column_text(st, 1);
        char pg[40];
        rep_guid_norm((const char *)sqlite3_column_text(st, 2), pg);
        char alias[16];
        snprintf(alias, sizeof alias, "lbp%d", depth);
        char *pf = rep_filter_sql2(s, pg, depth + 1, alias);
        if (!pf || !pt || !fl) { free(pf); continue; }
        char *q = sqlite3_mprintf("EXISTS (SELECT 1 FROM main.\"%w\" lbp%d WHERE 1", pt, depth);
        jbuf c = { 0 };
        jb_s(&c, q);
        sqlite3_free(q);
        char *cp = strdup(fl), *save = 0;
        for (char *p = strtok_r(cp, ";", &save); p; p = strtok_r(0, ";", &save)) {
            char *eq = strchr(p, '=');
            if (eq) *eq++ = 0; else eq = p;
            q = self ? sqlite3_mprintf(" AND lbp%d.\"%w\" = %s.\"%w\"", depth, p, self, eq)
                     : sqlite3_mprintf(" AND lbp%d.\"%w\" = main.\"%w\".\"%w\"", depth, p, tn, eq);
            jb_s(&c, q);
            sqlite3_free(q);
        }
        free(cp);
        jb_f(&c, " AND (%s))", pf);
        jb_f(&all, "%s%s", all.n ? " OR " : "", c.p);
        jb_free(&c);
        free(pf);
    }
    sqlite3_finalize(st);
    free(tn);
    char *r = all.p ? strdup(all.p) : 0;
    jb_free(&all);
    return r;
}
static char *rep_filter_sql(sqlite3 *s, const char *tguid) { return rep_filter_sql2(s, tguid, 0, 0); }

/* a partial replica: the rows of the filter it has not (a record that came into the filter, the records of the
 * relations of it), and out the ones that are no longer in it (VB6 oracle DEV-53 p1). out: the second pass */
static void rep_partial_fill(repex *x, const reptab *tt, const char *flt, int out)
{
    sqlite3 *A = x->a->db, *B = x->b->db;
    const char *t = tt->name;
    if (!rhas_table(B, t) || !rhas_table(A, t)) return;
    if (out) {
        sqlite3_stmt *rb = rep_q(B, "SELECT rowid, s_GUID FROM main.\"%w\"", t);
        sqlite3_int64 *gone = 0; int ng = 0;
        while (rb && sqlite3_step(rb) == SQLITE_ROW) {
            const char *g = (const char *)sqlite3_column_text(rb, 1);
            if (!g) continue;
            if (rep_int(A, 0, "SELECT 1 FROM main.\"%w\" WHERE s_GUID = %Q", t, g) != 1) continue;
            if (flt && rep_int(A, 0, "SELECT 1 FROM main.\"%w\" WHERE s_GUID = %Q AND (%s)", t, g, flt) == 1) continue;
            gone = realloc(gone, sizeof(sqlite3_int64) * (size_t)(ng + 1));
            gone[ng++] = sqlite3_column_int64(rb, 0);
        }
        sqlite3_finalize(rb);
        rep_quiet++;
        for (int i = 0; i < ng; i++) rep_x(B, "DELETE FROM main.\"%w\" WHERE rowid = %lld", t, (long long)gone[i]);
        rep_quiet--;
        free(gone);
        return;
    }
    if (!flt) return;
    char **cn = 0; int nc = 0;
    sqlite3_stmt *pq = rep_q(B, "PRAGMA main.table_info(\"%w\")", t);
    while (pq && sqlite3_step(pq) == SQLITE_ROW) {
        const char *c = (const char *)sqlite3_column_text(pq, 1);
        if (!c || !rep_has_field(A, t, c)) continue;
        cn = realloc(cn, sizeof(char *) * (size_t)(nc + 1));
        cn[nc++] = strdup(c);
    }
    sqlite3_finalize(pq);
    jbuf cl = { 0 }, ins = { 0 };
    int ig = -1, igen = -1;
    for (int k = 0; k < nc; k++) {
        char *q = sqlite3_mprintf("\"%w\"", cn[k]);
        jb_f(&cl, "%s%s", k ? ", " : "", q);
        sqlite3_free(q);
        if (!strcasecmp(cn[k], "s_GUID")) ig = k;
        if (!strcasecmp(cn[k], "s_Generation") || !strncasecmp(cn[k], "Gen_", 4)) igen = k;
    }
    if (ig >= 0) {
        jb_f(&ins, "INSERT INTO main.\"%s\" (%s) VALUES (", t, cl.p);
        for (int k = 0; k < nc; k++) jb_f(&ins, "%s?%d", k ? ", " : "", k + 1);
        jb_s(&ins, ")");
        sqlite3_stmt *rd = rep_q(A, "SELECT %s FROM main.\"%w\" WHERE (%s)", cl.p, t, flt);
        sqlite3_stmt *wr = 0;
        sqlite3_prepare_v2(B, ins.p, -1, &wr, 0);
        while (rd && wr && sqlite3_step(rd) == SQLITE_ROW) {
            const char *g = (const char *)sqlite3_column_text(rd, ig);
            if (!g || rep_int(B, 0, "SELECT 1 FROM main.\"%w\" WHERE s_GUID = %Q", t, g) == 1) continue;
            if (rep_int(B, 0, "SELECT 1 FROM main.MSysTombstone WHERE s_GUID = %Q", g) == 1) continue;
            int gb = rep_gen_b(x);
            for (int k = 0; k < nc; k++) {
                if (!strcasecmp(cn[k], "s_Generation") || (!strncasecmp(cn[k], "Gen_", 4) && sqlite3_column_type(rd, k) != SQLITE_NULL))
                    sqlite3_bind_int(wr, k + 1, gb);
                else sqlite3_bind_value(wr, k + 1, sqlite3_column_value(rd, k));
            }
            rep_quiet++;
            if (sqlite3_step(wr) == SQLITE_DONE) x->ins++;
            rep_quiet--;
            sqlite3_reset(wr);
            if (vb_errpend) vb_err_clear_pending();
        }
        sqlite3_finalize(rd); sqlite3_finalize(wr);
    }
    (void)igen;
    jb_free(&cl); jb_free(&ins);
    for (int k = 0; k < nc; k++) free(cn[k]);
    free(cn);
}

static int rep_direction(repex *x)
{
    sqlite3 *A = x->a->db, *B = x->b->db;
    x->hw = (int)rep_int(A, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", x->bi->id);
    reptab *tt;
    int n = rep_tables(A, &tt, 1);
    for (int i = 0; i < n; i++) {               /* the conflict tables a has: b has them too */
        char ct[300];
        snprintf(ct, sizeof ct, "%s_Conflict", tt[i].name);
        if (!tt[i].sys && rhas_table(A, ct) && !rhas_table(B, ct) && rhas_table(B, tt[i].name)) rep_conflict_table(x->b, tt[i].name, tt[i].guid);
    }
    for (int i = 0; i < n; i++) {
        char *flt = x->bi->partial ? rep_filter_sql(B, tt[i].guid) : 0;
        if (x->bi->partial && !tt[i].sys && !flt) { continue; }   /* a partial replica: only the tables of its filters */
        int c0[4] = { x->ins, x->upd, x->del, x->sent };
        rep_send_table(x, &tt[i], flt);
        if (tt[i].sys) { x->ins = c0[0]; x->upd = c0[1]; x->del = c0[2]; x->sent = c0[3]; }   /* (Jet counts the user's rows only: p9) */
        if (x->bi->partial && !x->ai->partial && !tt[i].sys) rep_partial_fill(x, &tt[i], flt, 0);
        free(flt);
    }
    if (x->bi->partial && !x->ai->partial)      /* (the records out of the filter: the foreign tables first) */
        for (int i = n - 1; i >= 0; i--) {
            if (tt[i].sys) continue;
            char *flt = rep_filter_sql(B, tt[i].guid);
            rep_partial_fill(x, &tt[i], flt, 1);
            free(flt);
        }
    rep_tables_free(tt, n);
    rep_send_tombstones(x);
    rep_copy_conflicts(A, B);
    char now[24];
    rep_now(now);
    if (x->ga > x->hw) rep_gen_addnick(A, x->hw, x->ga, x->bi->nick);   /* (b has a's generations now: Jet's Nicknames) */
    rep_x(A, "UPDATE main.MSysReplicas SET ISentGen = %d, ISentGuid = %Q, LastExchange = %Q WHERE ReplicaId = %Q", x->ga, x->gaguid ? x->gaguid : "", now, x->bi->id);
    rep_x(B, "UPDATE main.MSysReplicas SET IRecGen = %d, IRecGuid = %Q, LastExchange = %Q WHERE ReplicaId = %Q", x->ga, x->gaguid ? x->gaguid : "", now, x->ai->id);
    return 0;
}

#include "daorep3.inc"                         /* (Phase 53 part 2: the replication of Jet 3.5) */
/* what each of two replicas has received of the other's generations (its IRecGen): the other's Nicknames of them (Jet marks
 * them at the next exchange, VB6 oracle DEV-53 p9) */
static void rep_gen_known(sqlite3 *D, const repinfo *di, sqlite3 *P, const repinfo *pi)
{
    int dr = (int)rep_int(D, 0, "SELECT IRecGen FROM main.MSysReplicas WHERE ReplicaId = %Q", pi->id);
    int pr = (int)rep_int(P, 0, "SELECT IRecGen FROM main.MSysReplicas WHERE ReplicaId = %Q", di->id);
    if (dr > 0) rep_gen_addnick(P, -1, dr, di->nick);
    if (pr > 0) rep_gen_addnick(D, -1, pr, pi->nick);
}
static int rep_sync_internet(ddb *d, const char *addr, int type);    /* (daorepnet.inc) */
static void rep_exchange(ddb *d, repinfo *rip, ddb *p, repinfo *pip, int type, const char *transp);
static void rep_merge_gen(ddb *d, repinfo *di, ddb *p, repinfo *pi, repex *e1, repex *e2)
{
    sqlite3 *D = d->db, *P = p->db;
    int g = (int)rep_int(D, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory"), g2 = (int)rep_int(P, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
    if (g2 > g) g = g2;
    g++;
    char gl[40], now[24];
    rep_guid_new(gl);
    rep_now(now);
    repex *ex[2] = { e2, e1 };
    int32_t who = e2->nmerge ? pi->nick : di->nick;     /* (the replica whose change met the other's) */
    unsigned char nb[8];
    rep_nick_bytes(pi->nick, nb); rep_nick_bytes(di->nick, nb + 4);
    sqlite3 *both[2] = { D, P };
    repex *one = e1->a && e1->oneway ? e1 : e2->a && e2->oneway ? e2 : 0;   /* (an export or import: the receiver only) */
    for (int k = 0; k < 2; k++) {
        if (one && both[k] != one->b->db) continue;
        rep_gen_rows(both[k], g, gl, gl, nb, 8, who);
        rep_x(both[k], "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (%d, %Q, %d, %Q)", g, gl, who, now);
    }
    rep_quiet++;
    for (int e = 0; e < 2; e++) {
        repex *x = ex[e];
        if (!x->a) continue;
        for (int i = 0; i < x->nmerge; i++) {
            const char *t = x->merge[i][0], *gu = x->merge[i][1];
            /* the merged row: the same in both (b has it), this generation */
            char **cn = 0; int nc = 0;
            sqlite3_stmt *pq = rep_q(x->a->db, "PRAGMA main.table_info(\"%w\")", t);
            while (pq && sqlite3_step(pq) == SQLITE_ROW) {
                const char *c = (const char *)sqlite3_column_text(pq, 1);
                if (!c || !rep_has_field(x->b->db, t, c) || !strcasecmp(c, "s_Generation")) continue;
                cn = realloc(cn, sizeof(char *) * (size_t)(nc + 1));
                cn[nc++] = strdup(c);
            }
            sqlite3_finalize(pq);
            jbuf sel = { 0 }, upd = { 0 };
            jb_s(&sel, "SELECT ");
            jb_f(&upd, "UPDATE main.\"%s\" SET s_Generation = %d", t, g);
            for (int c = 0; c < nc; c++) {
                char *q = sqlite3_mprintf("\"%w\"", cn[c]);
                jb_f(&sel, "%s%s", c ? ", " : "", q);
                jb_f(&upd, ", %s = ?%d", q, c + 1);
                sqlite3_free(q);
            }
            char key[64];
            rep_keycol(x->b->db, t, key);
            jb_f(&sel, " FROM main.\"%s\" WHERE \"%s\" = ?1", t, key);
            jb_f(&upd, " WHERE \"%s\" = ?%d", key, nc + 1);
            sqlite3_stmt *rd = 0, *wr = 0;
            if (nc && sqlite3_prepare_v2(x->b->db, sel.p, -1, &rd, 0) == SQLITE_OK) {
                sqlite3_bind_text(rd, 1, gu, -1, SQLITE_TRANSIENT);
                if (sqlite3_step(rd) == SQLITE_ROW) {
                    for (int k = 0; k < 2; k++) {
                        if (x->oneway && both[k] != x->b->db) continue;   /* (one way: the sender's row stays, p8) */
                        if (sqlite3_prepare_v2(both[k], upd.p, -1, &wr, 0) != SQLITE_OK) continue;
                        for (int c = 0; c < nc; c++) sqlite3_bind_value(wr, c + 1, sqlite3_column_value(rd, c));
                        sqlite3_bind_text(wr, nc + 1, gu, -1, SQLITE_TRANSIENT);
                        sqlite3_step(wr);
                        sqlite3_finalize(wr);
                    }
                }
            }
            sqlite3_finalize(rd);
            jb_free(&sel); jb_free(&upd);
            for (int c = 0; c < nc; c++) free(cn[c]);
            free(cn);
        }
    }
    rep_quiet--;
    if (one) return;
    rep_x(D, "UPDATE main.MSysReplicas SET ISentGen = %d, ISentGuid = %Q, IRecGen = %d, IRecGuid = %Q WHERE ReplicaId = %Q", g, gl, g, gl, pi->id);
    rep_x(P, "UPDATE main.MSysReplicas SET ISentGen = %d, ISentGuid = %Q, IRecGen = %d, IRecGuid = %Q WHERE ReplicaId = %Q", g, gl, g, gl, di->id);
}
/* Synchronize path, exchange (dbRepExportChanges 1, dbRepImportChanges 2, dbRepImpExpChanges 4) */
static int rep_synchronize(ddb *d, const char *path, int type)
{
    repinfo ri;
    rep_info(d->db, &ri);
    /* (Phase 53: an exchange over the Internet, dbRepSyncInternet 16; an address of the Internet without it is not a
     * name of a file: VB6 oracle DEV-53 p1) */
    if (type & 16) return rep_sync_internet(d, path, type & ~16);
    if (strstr(path, "://")) {
        dao_raise(3125, "DAO.Database", "'%s' is not a valid name.  Make sure that it does not include invalid characters or punctuation and that it is not too long.", path);
        return -1;
    }
    /* (a replica of Jet 3.5 through Jet 4 - DAO 3.6, JRO: not exchanged; VB6 oracle DEV-53 p13) */
    if (ri.on && rep_is_v3(d->db) && !dao_is_jet35(d)) {
        dao_raise(3703, "DAO.Database", "Operation not supported on replicable databases that have not been converted to the current version.");
        return -1;
    }
    char *np = native_path(path);
    if (!rep_file_exists(np)) {
        /* (DAO 3.51: a name without an extension is of a .mdb file - "Couldn't find file 'NAME.mdb'.", p13) */
        const char *b = strrchr(path, '\\'), *b2 = strrchr(path, '/');
        if (b2 > b) b = b2;
        b = b ? b + 1 : path;
        if (dao_is_jet35(d) && !strchr(b, '.')) dao_raise(3024, "DAO.Database", "Could not find file '%s.mdb'.", path);
        else dao_raise(3024, "DAO.Database", "Could not find file '%s'.", path);
        free(np);
        return -1;
    }
    if (!ri.on) { free(np); dao_raise(3485, "DAO.Database", "The object cannot be replicated because the database is not replicated."); return -1; }
    if (!type) type = 4;
    d->jetbase = -1;
    db_export(d);
    vbobj o = db_open((dws *)vb_oid(dao_workspace0()), np, 0, 0, "");
    free(np);
    if (!o) return -1;
    ddb *p = (ddb *)vb_oid(o);
    vb_oaddref(o);
    repinfo pi;
    rep_info(p->db, &pi);
    int r = 0;
    if (rep_jro && !pi.on) {
        dao_raise(3486, "DAO.Database", "Synchronizing with a non-replicated database is not allowed. The '%s' database is not a Design Master or replica.", path);
        r = -1;
    } else if (rep_jro && strcasecmp(pi.set, ri.set)) {
        dao_raise(3486, "DAO.Database", "The two replicas you are attempting to synchronize are from different replica sets.");
        r = -1;
    } else if (!pi.on || strcasecmp(pi.set, ri.set)) {
        dao_raise(3486, "DAO.Database", "You cannot synchronize replicas that belong to different replica sets.");
        r = -1;
    } else if (!strcasecmp(pi.id, ri.id)) {
        dao_raise(3560, "DAO.Database", "The two members of the replica set you are attempting to synchronize have the same ReplicaID.");
        r = -1;
    } else if (pi.isdm && ri.isdm) {
        dao_raise(3561, "DAO.Database", "The two members of the replica set you are attempting to synchronize are both Design Masters.");
        r = -1;
    }
    if (!r) rep_exchange(d, &ri, p, &pi, type, "DIRECT");
    p->jetbase = -1;
    db_close(p);
    vb_orelease(o);
    if (!r) { d->jetbase = -1; db_export(d); }
    return r;
}

/* an exchange of two replicas of a set (both open): the design, the rows both ways or one, the logs (Phase 53 part 2: of
 * Synchronize, the indirect and Internet exchanges, PopulatePartial) */
static void rep_exchange(ddb *d, repinfo *rip, ddb *p, repinfo *pip, int type, const char *transp)
{
    if (rep_is_v3(d->db)) { rep_exchange3(d, rip, p, pip, type, transp); return; }   /* (Jet 3.5: daorep3.inc) */
    repinfo ri = *rip, pi = *pip;
    {
        rep_register(d->db); rep_register(p->db);
        char xid[40], start[24];
        rep_guid_new(xid);
        rep_now(start);
        /* the design changes first (Phase 53): the one whose design is newer sends its steps */
        int sch_p = 0, sch_d = 0;
        if (type == 1 || type == 4) sch_p = rep_sch_exchange(d, p, &ri, &pi);
        if (type == 2 || type == 4) sch_d = rep_sch_exchange(p, d, &pi, &ri);
        rep_levels(d->db); rep_levels(p->db);
        int ga = rep_close_gen(d->db, &ri), gp = rep_close_gen(p->db, &pi);
        rep_merge_replicas(d->db, p->db);
        rep_merge_replicas(p->db, d->db);
        rep_gen_known(d->db, &ri, p->db, &pi);
        repex e1 = { 0 }, e2 = { 0 };
        int got = 0;                            /* d's generation of what came from p (not sent back) */
        e1.oneway = e2.oneway = type != 4;
        if (type == 2 || type == 4) {
            e2.a = p; e2.b = d; e2.ai = &pi; e2.bi = &ri;
            e2.ga = gp; e2.gaguid = rep_gen_guid(p->db, gp);
            if (ri.ro || 1) rep_direction(&e2);
            got = e2.gb;
        }
        if (type == 1 || type == 4) {
            if (!pi.ro || 1) {
                e1.a = d; e1.b = p; e1.ai = &ri; e1.bi = &pi;
                e1.ga = e2.gb ? e2.gb : ga; e1.gaguid = rep_gen_guid(d->db, e1.ga);
                e1.skipa = got;
                rep_direction(&e1);
            }
        }
        /* the rows both had changed (merged): a generation of their own in both, as Jet makes it (VB6 oracle DEV-53 p2) */
        if (e1.nmerge || e2.nmerge) rep_merge_gen(d, &ri, p, &pi, &e1, &e2);
        free(e1.merge); free(e2.merge);
        char *rta = rep_text(p->db, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", pi.id);
        char *lta = rep_text(d->db, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", ri.id);
        /* (SendGen: the initiator's own last generation, the partner's last one: VB6 oracle DEV-53 p9) */
        int sendgen = ga, psendgen = (int)rep_int(p->db, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory");
        rep_log_exchange(d, xid, pi.nick, rta, 1, type, start, &e2, sendgen, sch_p, sch_d, transp, &e1);
        rep_log_exchange(p, xid, ri.nick, lta, 0, type, start, &e1, psendgen, sch_d, sch_p, transp, &e2);
        free(rta); free(lta);
        free(e1.gaguid); free(e2.gaguid);
        rep_prop_guid(d->db, 'D', "", "MostRecentSyncPartner", 0, pi.id);
        rep_prop_guid(p->db, 'D', "", "MostRecentSyncPartner", 0, ri.id);
        if (d->tds) d->tds->loaded = 0;
        if (p->tds) p->tds->loaded = 0;
    }
}

/* PopulatePartial path: the rows of the filters from a full replica, the others out */
static int rep_populate(ddb *d, const char *path)
{
    repinfo ri;
    rep_info(d->db, &ri);
    if (!ri.on || !ri.partial) {
        if (rep_jro) dao_raise(3478, "DAO.Database", "The replica is not a partial replica.");
        else dao_raise(3593, "DAO.Database", "You cannot populate a replica that is not a partial replica.");
        return -1;
    }
    char *np = native_path(path);
    if (!rep_file_exists(np)) { dao_raise(3024, "DAO.Database", "Could not find file '%s'.", path); free(np); return -1; }
    vbobj o = db_open((dws *)vb_oid(dao_workspace0()), np, 0, 0, "");
    free(np);
    if (!o) return -1;
    ddb *p = (ddb *)vb_oid(o);
    vb_oaddref(o);
    repinfo pi;
    rep_info(p->db, &pi);
    int r = 0;
    if (!pi.on || pi.partial || strcasecmp(pi.set, ri.set)) {
        dao_raise(3486, "DAO.Database", "You cannot synchronize replicas that belong to different replica sets.");
        r = -1;
    } else {
        rep_register(d->db); rep_register(p->db);
        rep_levels(d->db); rep_levels(p->db);
        /* (the design of the full replica first: Jet 3.5's partial replica gets its new tables and fields, VB6 oracle p5) */
        rep_sch_exchange(p, d, &pi, &ri);
        rep_levels(d->db);
        /* first the partial replica's own changes go to the full replica: an exchange (type 1, export) that both log, the
         * partial replica's generation (made even when it has no change), the full one's of what it got, as Jet (VB6
         * oracle DEV-53 p9, Phase 53 part 2) */
        {
            char xid[40], start[24];
            rep_guid_new(xid); rep_now(start);
            int ga = rep_close_gen(d->db, &ri);
            if (ga <= (int)rep_int(d->db, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", pi.id)) {
                char gl[40], now[24];
                unsigned char nb[4];
                ga = (int)rep_int(d->db, 0, "SELECT MAX(s_Generation) FROM main.MSysGenHistory") + 1;
                rep_guid_new(gl); rep_now(now);
                rep_nick_bytes(ri.nick, nb);
                rep_gen_rows(d->db, ga, gl, gl, nb, 4, ri.nick);
                rep_x(d->db, "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (%d, %Q, %d, %Q)", ga, gl, ri.nick, now);
            }
            rep_close_gen(p->db, &pi);
            rep_gen_known(d->db, &ri, p->db, &pi);      /* (the lists of replicas are not merged: d_rep42) */
            repex e1 = { 0 };
            e1.a = d; e1.b = p; e1.ai = &ri; e1.bi = &pi;
            e1.ga = ga; e1.gaguid = rep_gen_guid(d->db, ga);
            if (rep_v3) {                       /* (Jet 3.5: its exchange, daorep3.inc) */
                repex3 e3;
                memset(&e3, 0, sizeof e3);
                e3.x = e1; e3.init = d;
                rep_direction3(&e3);
                free(e3.map);
                e1 = e3.x;
            } else {
                rep_direction(&e1);
                if (e1.ga > e1.hw && !e1.gb) rep_gen_b(&e1);
            }
            int psend = (int)rep_int(p->db, 0, "SELECT ISentGen FROM main.MSysReplicas WHERE ReplicaId = %Q", ri.id);
            char *rta = rep_text(p->db, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", pi.id);
            char *lta = rep_text(d->db, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", ri.id);
            rep_log_exchange(d, xid, pi.nick, rta, 1, 1, start, 0, ga, 0, 0, "DIRECT", &e1);
            rep_log_exchange(p, xid, ri.nick, lta, 0, 1, start, &e1, psend, 0, 0, "DIRECT", 0);
            free(rta); free(lta); free(e1.gaguid); free(e1.merge);
            if (e1.gb) {                       /* (both know the generation the full replica made of it) */
                rep_x(d->db, "UPDATE main.MSysReplicas SET ISentGen = %d, ISentGuid = %Q, IRecGen = %d, IRecGuid = %Q WHERE ReplicaId = %Q",
                      e1.gb, e1.gbguid, e1.gb, e1.gbguid, pi.id);
                rep_x(d->db, "UPDATE main.MSysReplicas SET ISentGen = %d, ISentGuid = %Q WHERE ReplicaId = %Q", e1.gb, e1.gbguid, ri.id);
            }
            rep_prop_guid(d->db, 'D', "", "MostRecentSyncPartner", 0, pi.id);
            p->jetbase = -1;
        }
        reptab *tt;
        int n = rep_tables(d->db, &tt, 0);
        rep_quiet++;
        rep_x(d->db, "DELETE FROM main.MSysContents");
        for (int i = n - 1; i >= 0; i--) rep_x(d->db, "DELETE FROM main.\"%w\"", tt[i].name);   /* (the foreign tables first) */
        for (int i = 0; i < n; i++) {
            char ct[300];                       /* (the full replica's conflict tables; Jet 3.5: the initiator's only) */
            snprintf(ct, sizeof ct, "%s_Conflict", tt[i].name);
            if (!rep_v3 && rhas_table(p->db, ct) && !rhas_table(d->db, ct)) rep_conflict_table(d, tt[i].name, tt[i].guid);
            char *flt = rep_filter_sql(d->db, tt[i].guid);
            if (flt) {
                /* the full replica's rows of the filter */
                char **cn = 0; int nc = 0;
                sqlite3_stmt *pq = rep_q(d->db, "PRAGMA main.table_info(\"%w\")", tt[i].name);
                while (pq && sqlite3_step(pq) == SQLITE_ROW) {
                    const char *c = (const char *)sqlite3_column_text(pq, 1);
                    if (!c || !rep_has_field(p->db, tt[i].name, c)) continue;
                    cn = realloc(cn, sizeof(char *) * (size_t)(nc + 1));
                    cn[nc++] = strdup(c);
                }
                sqlite3_finalize(pq);
                jbuf cl = { 0 }, ins = { 0 };
                for (int k = 0; k < nc; k++) { char *q = sqlite3_mprintf("\"%w\"", cn[k]); jb_f(&cl, "%s%s", k ? ", " : "", q); sqlite3_free(q); }
                jb_f(&ins, "INSERT INTO main.\"%s\" (%s) VALUES (", tt[i].name, cl.p);
                for (int k = 0; k < nc; k++) jb_f(&ins, "%s?%d", k ? ", " : "", k + 1);
                jb_s(&ins, ")");
                sqlite3_stmt *rd = rep_q(p->db, "SELECT %s FROM main.\"%w\" WHERE (%s) ORDER BY rowid", cl.p, tt[i].name, flt);
                sqlite3_stmt *wr = 0;
                sqlite3_prepare_v2(d->db, ins.p, -1, &wr, 0);
                while (rd && wr && sqlite3_step(rd) == SQLITE_ROW) {
                    for (int k = 0; k < nc; k++) sqlite3_bind_value(wr, k + 1, sqlite3_column_value(rd, k));
                    sqlite3_step(wr);
                    sqlite3_reset(wr);
                }
                sqlite3_finalize(rd); sqlite3_finalize(wr);
                rep_x(d->db, "INSERT INTO main.MSysContents (s_GUID, TableGuid) SELECT s_GUID, %Q FROM main.\"%w\"", tt[i].guid, tt[i].name);
                jb_free(&cl); jb_free(&ins);
                for (int k = 0; k < nc; k++) free(cn[k]);
                free(cn);
            }
            free(flt);
        }
        rep_quiet--;
        rep_tables_free(tt, n);
        if (!rep_v3) rep_copy_conflicts(p->db, d->db);
        rep_copy_missing(p->db, d->db, "MSysTombstone", "s_GUID");
        /* the partial replica's rows are the full one's now: so are its generations (Jet copies MSysGenHistory and
         * MSysOthersHistory, VB6 oracle DEV-53 p9) */
        rep_x(d->db, "DELETE FROM main.MSysGenHistory");
        rep_x(d->db, "DELETE FROM main.MSysOthersHistory");
        rep_copy_missing(p->db, d->db, "MSysGenHistory", "GuidLocal");
        {
            sqlite3_stmt *oh = rep_q(p->db, "SELECT s_Generation, GuidLocal, Nickname, [Date] FROM main.MSysOthersHistory ORDER BY rowid");
            sqlite3_stmt *ow = rep_q(d->db, "INSERT INTO main.MSysOthersHistory (s_Generation, GuidLocal, Nickname, [Date]) VALUES (?1, ?2, ?3, ?4)");
            while (oh && ow && sqlite3_step(oh) == SQLITE_ROW) {
                for (int k = 0; k < 4; k++) sqlite3_bind_value(ow, k + 1, sqlite3_column_value(oh, k));
                sqlite3_step(ow);
                sqlite3_reset(ow);
            }
            sqlite3_finalize(oh); sqlite3_finalize(ow);
        }
        {   /* (its own address: a change of its own after the fill, as Jet: its next exchange makes a generation, p9) */
            char *ta = rep_text(d->db, "SELECT TransporterId FROM main.MSysReplicas WHERE ReplicaId = %Q", ri.id);
            if (ta) rep_x(d->db, "UPDATE main.MSysTranspAddress SET s_Generation = 0, s_Lineage = lb_rep_bump(s_Lineage, %d) WHERE TransporterId = %Q", ri.nick, ta);
            free(ta);
        }
        rep_prop_text(d->db, 'D', "", 0, "", "PartialClean", 0x80, "F");
        rep_prop_text(d->db, 'D', "", 0, "", "FiltersOutOfSync", 0x80, "F");
        d->jetbase = -1;
    }
    if (!r) p->jetbase = -1;
    db_close(p);
    vb_orelease(o);
    if (!r) db_export(d);
    return r;
}

/* ---------------------------------------------------------------- DAO */
/* a DDL statement on a replicated object of a replica that is not the Design Master (3452) */
static int rep_ddl_check(ddb *d, const char *table, int create)
{
    if (!d || !d->db || !rhas_table(d->db, "MSysReplicas")) return 0;
    repinfo ri;
    rep_info(d->db, &ri);
    if (!ri.on || ri.isdm || create || !table || dao_rep_replaying) return 0;
    if (rep_int(d->db, 0, "SELECT 1 FROM main.MSysTableGuids WHERE TableName = %Q", table) != 1) return 0;
    dao_raise(3452, "DAO.Database", "You cannot make changes to the design of the database at this replica.");
    return 3452;
}

static vbvar rep_db_member(ddb *d, const char *name, int set, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    if (!strcmp(name, "replicaid")) {
        repinfo ri;
        rep_info(d->db, &ri);
        char b[60];
        rep_dao_guid(ri.on ? ri.id : 0, b, sizeof b);
        return dao_vstr(b);
    }
    if (!strcmp(name, "designmasterid")) {
        repinfo ri;
        rep_info(d->db, &ri);
        if (set) {
            if (!ri.on) { dao_raise(3485, "DAO.Database", "The object cannot be replicated because the database is not replicated."); return vb_v_empty(); }
            char g[40];
            if (rep_guid_norm(dao_str(argv[argc - 1]), g)) { dao_raise(3421, "DAO.Database", "Data type conversion error."); return vb_v_empty(); }
            rep_register(d->db);
            rep_x(d->db, "UPDATE main.MSysRepInfo SET SchemaMaster = %Q, s_Generation = 0, s_Lineage = lb_rep_bump(s_Lineage, %d)", g, ri.nick);
            d->jetbase = -1;
            if (d->tds) d->tds->loaded = 0;
            return vb_v_empty();
        }
        char b[60];
        rep_dao_guid(ri.on ? ri.dm : 0, b, sizeof b);
        return dao_vstr(b);
    }
    if (!strcmp(name, "makereplica")) {
        rep_make_replica(d, argc > 0 ? dao_str(argv[0]) : "", argc > 1 && !dao_missing(argc, argv, 1) ? dao_str(argv[1]) : "",
                         along(argc, argv, 2, 0));
        return vb_v_empty();
    }
    if (!strcmp(name, "synchronize")) {
        rep_synchronize(d, argc > 0 ? dao_str(argv[0]) : "", along(argc, argv, 1, 4));
        return vb_v_empty();
    }
    if (!strcmp(name, "populatepartial")) {
        rep_populate(d, argc > 0 ? dao_str(argv[0]) : "");
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

static vbvar rep_td_member(dtd *t, const char *name, int set, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    ddb *d = t->appended && t->db ? DB(t->db) : 0;
    if (!strcmp(name, "conflicttable")) {
        char ct[300];
        snprintf(ct, sizeof ct, "%s_Conflict", t->name);
        return dao_vstr(d && !d->closed && rhas_table(d->db, ct) ? ct : "");
    }
    if (!strcmp(name, "replicafilter")) {
        repinfo ri;
        if (!d || d->closed) return vb_v_empty();
        rep_info(d->db, &ri);
        if (!ri.on) return vb_v_empty();        /* (not a replica: Empty, as DAO) */
        char *tg = rep_text(d->db, "SELECT s_GUID FROM main.MSysTableGuids WHERE TableName = %Q", t->name);
        if (!ri.partial || !tg) {
            free(tg);
            dao_raise(3478, "DAO.TableDef", "'%s' is not a valid name.", "ReplicaFilter");
            return vb_v_empty();
        }
        char g[40];
        rep_guid_norm(tg, g);
        free(tg);
        if (set) {
            vbvar v = argv[argc - 1];
            rep_x(d->db, "DELETE FROM main.MSysFilters WHERE TableGuid = %Q AND FilterType = 1", g);
            if (v.vt == VT_BSTR) rep_x(d->db, "INSERT INTO main.MSysFilters (TableGuid, Filter, FilterType) VALUES (%Q, %Q, 1)", g, dao_str(v));
            else if (vb_v2l(v)) rep_x(d->db, "INSERT INTO main.MSysFilters (TableGuid, Filter, FilterType) VALUES (%Q, 'True', 1)", g);
            rep_prop_text(d->db, 'D', "", 0, "", "FiltersOutOfSync", 0x80, "T");
            d->jetbase = -1;
            return vb_v_empty();
        }
        char *f = rep_text(d->db, "SELECT Filter FROM main.MSysFilters WHERE TableGuid = %Q AND FilterType = 1", g);
        if (!f) return vb_v_bool(0);
        vbvar r = !strcasecmp(f, "True") ? vb_v_bool(-1) : dao_vstr(f);
        free(f);
        return r;
    }
    *found = 0;
    return vb_v_empty();
}

/* db.Properties.Append of "Replicable" ("T"): the database made replicable */
static int rep_props_append(dprop *p, vbobj owner)
{
    owner = vb_oid(owner);
    if (owner && owner->cls == &vb_cls_dao_tabledef) return rep_props_set(p);     /* (Phase 53) */
    if (!owner || owner->cls != &vb_cls_dao_database || !p->name) return 0;
    if (strcasecmp(p->name, "Replicable") && strcasecmp(p->name, "ReplicableBool")) return 0;
    const char *v = vb_stoutf8(vb_v2s(p->value));
    int on = !strcasecmp(p->name, "Replicable") ? (v[0] == 'T' || v[0] == 't') : vb_v2l(p->value) != 0;
    if (vb_errpend) { vb_err_clear_pending(); on = 0; }
    if (!on) return 0;
    ddb *d = (ddb *)owner;
    if (!d->jetfile || d->closed) return 0;
    return rep_make_replicable(d) ? -1 : 1;     /* 1: done (the property is the database's now) */
}

#include "daorepmsg.inc"                       /* (Phase 53 part 2, 3: the messages of the Synchronizers) */
#include "daorepnet.inc"                       /* (Phase 53 part 3: Internet exchanges) */
#include "daorepsched.inc"                     /* (Phase 53 part 3: the schedules of LinBASIC's Synchronizer) */
#include "daorepjro.inc"                       /* (Phase 53 part 2: JRO) */
