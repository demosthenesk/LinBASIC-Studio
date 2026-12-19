/* dao.c - Microsoft DAO 3.6 written again over SQLite: DBEngine, Workspace, Database, TableDef,
 * Field, Index, Relation, QueryDef, Parameter, Error and their collections, with the members, the
 * defaults, the errors (numbers, texts, Source) of the original. The collections are filled when the
 * program first uses them and stay as they are until Refresh, Append or Delete, as Jet's do (a table
 * made by db.Execute "CREATE TABLE" is not in a TableDefs read before it).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "daoint.h"
#include "mdbjet.h"                            /* (the Jet files: mdbexport.c, jetread.c, jetwrite.c) */
#include "../vbos.h"
#include "odbc.h"                              /* (RegisterDatabase; daoodbc.inc) */
#include "jetlock.h"                            /* (phase 27: other programs on the same file) */
static void odbc_forget_dsn(const char *dsn);   /* daoodbc.inc */
#include <ctype.h>
#include <sys/stat.h>
#include <utime.h>
#ifndef _WIN32
#include <dirent.h>
#endif

static int db_export(ddb *d);
static int dtx_close_later(ddb *d);            /* Phase 54 (dtx.inc) */
static void dtx_recover(const char *file);
static void jet_track(ddb *d);
static void jet_compact(const char *a, const char *b, int compact, int opts, const char *locale);
static char *jet_copy_path(const char *file);
static int jet_pw_ok(const char *file, const char *connect, char **pw_out);
/* Phase 42: replication (daorep.inc) */
static void rep_attach(ddb *d);
static int rep_ddl_check(ddb *d, const char *table, int create);
static vbvar rep_db_member(ddb *d, const char *name, int set, vb_i32 argc, vbvar *argv, int *found);
static vbvar rep_td_member(dtd *t, const char *name, int set, vb_i32 argc, vbvar *argv, int *found);
struct deng; struct dqd;                         /* phase 43 (daocompat.inc) */
static vbvar compat_member(vbobj o, ddb *d, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vbvar compat_qd_member(vbobj o, struct dqd *q, const char *name, vb_i32 argc, vbvar *argv, int *found);
static vbvar compat_engine_member(struct deng *e, const char *name, vb_i32 argc, vbvar *argv, int *found);
static int rep_props_append(dprop *p, vbobj owner);
static int rep_props_set(dprop *p);                 /* (Phase 53: TableDef Replicable) */
static vbvar rep_rel_partial(drel *r, int set, vb_i32 argc, vbvar *argv);

const char *dao_src = "DAO.Database";

/* ---------------------------------------------------------------- helpers */
int dao_missing(vb_i32 argc, vbvar *argv, int i) { return i >= argc || vb_ismissing(argv[i]); }
char *dao_str(vbvar v) { vbs s = vb_v2s(v); return vb_errpend ? (char *)"" : vb_stoutf8(s); }
char *dao_strdup_v(vbvar v) { return strdup(dao_str(v)); }
/* the sort order of a database (CollatingOrder): its file's (MSysLB_Props SortLCID), General 1033 */
static int db_sort(ddb *d);
void dao_db_order(ddb *d, int *lcid, int *jet4)
{
    *lcid = d ? db_sort(d) : 0x409;
    *jet4 = !d || d->version != 30;
}
static int db_sort(ddb *d)
{
    int v = 1033;
    sqlite3_stmt *st = 0;
    if (d && d->db && !d->closed && sqlite3_prepare_v2(d->db, "SELECT value FROM MSysLB_Props WHERE name = 'SortLCID'", -1, &st, 0) == SQLITE_OK) {
        if (sqlite3_step(st) == SQLITE_ROW && sqlite3_column_int(st, 0)) v = sqlite3_column_int(st, 0);
        sqlite3_finalize(st);
    }
    return v;
}
vbvar dao_vstr(const char *s)
{
    size_t l = s ? strlen(s) : 0;
    if (l >= 2 && !memcmp(s + l - 2, JET_NUL, 2)) {       /* a text Jet keeps with a NUL at its end: shown with it */
        char *c = strndup(s, l - 2);
        vbvar v = vb_v_s(vb_scat(vb_sfromutf8(c), vb_chrw(0)));
        free(c);
        return v;
    }
    return vb_v_s(vb_sfromutf8(s ? s : ""));
}
vbvar dao_retobj(vbobj o) { return vb_vtmp(vb_v_obj(o)); }
static vb_i32 along(vb_i32 argc, vbvar *argv, int i, vb_i32 d) { return dao_missing(argc, argv, i) ? d : vb_v2l(argv[i]); }
static char *sdup(const char *s) { return s ? strdup(s) : 0; }

/* ---------------------------------------------------------------- errors */
static vbobj engine;
static dcoll *err_list(void);

void dao_err_set(int number, const char *desc, const char *src)
{
    dcoll *c = err_list();
    coll_clear_items(c);
    derr *e = (derr *)vb_onew(&vb_cls_dao_error);
    e->number = number;
    e->desc = strdup(desc);
    e->src = strdup(src);
    coll_add(c, (vbobj)e);
}

/* ---- the messages of DAO 3.51 (Jet 3.5): the Data control of VB6 uses that DAO (VB6 oracle f_xtab26) */
#include "jet35msg.inc"
static int dao_v35;                     /* the call is of a Data control's objects */
static int dao_v35_force;               /* the Data control itself opens (lb_dao35 of the DBEngine) */
static int dao_jet35;                   /* the program references DAO 3.51 (Jet 3.5): vb_db_dao35, phase 28 */
void vb_db_dao35(void) { dao_jet35 = 1; jet_sql_jet35 = 1; }
int dao_is_jet35(ddb *d) { return dao_jet35 || dao_v35_force || dao_v35 || (d && d->dao35); }
/* t: a text with | (|1 ...) for the arguments; m: the message: its arguments into a[] (pointers into buf); 1 if it matches */
static int t_match(const char *t, const char *m, char a[][256], int *na)
{
    if (!*t) return !*m;
    if (*t == '|') {
        const char *rest = t + 1;
        while (isdigit((unsigned char)*rest)) rest++;
        for (const char *e = m; ; e++) {
            int k = *na;
            if (k < 8 && e - m < 255) {
                snprintf(a[k], 256, "%.*s", (int)(e - m), m);
                (*na)++;
                if (t_match(rest, e, a, na)) return 1;
                (*na)--;
            }
            if (!*e) return 0;
        }
    }
    return *t == *m && t_match(t + 1, m + 1, a, na);
}
static void jet35_text(int n, char *msg, int cap)
{
    for (int i = 0; JET35[i].n; i++) {
        if (JET35[i].n != n) continue;
        char a[8][256]; int na = 0;
        if (!t_match(JET35[i].t40, msg, a, &na)) continue;
        /* the arguments in the order of the 3.5 text: |1 .. by number, | by place */
        jbuf b = { 0 };
        int k = 0;
        for (const char *p = JET35[i].t35; *p; p++) {
            if (*p != '|') { jb_put(&b, p, 1); continue; }
            int idx = k++;
            if (isdigit((unsigned char)p[1])) { idx = p[1] - '1'; p++; if (idx < 0 || idx > 8) idx = 0; }
            if (idx < na) jb_s(&b, a[idx]);
        }
        snprintf(msg, (size_t)cap, "%s", b.p ? b.p : "");
        jb_free(&b);
        return;
    }
}

void dao_raise(int number, const char *source, const char *fmt, ...)
{
    char msg[1024];
    va_list ap; va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    if (dao_v35 || dao_v35_force || dao_jet35) jet35_text(number, msg, sizeof msg);
    if (!source) source = dao_src;
    dao_err_set(number, msg, source);
    vb_raise_full(number, vb_sfromutf8(source), vb_sfromutf8(msg));
}

/* a SQLite error as the Jet error it stands for */
int jet_sqlite_error(sqlite3 *db, int rc, char *msg, int cap)
{
    const char *m = sqlite3_errmsg(db);
    int ext = sqlite3_extended_errcode(db);
    if (!strncmp(m, "LBJ", 3) && isdigit((unsigned char)m[3])) {   /* lb_lock() of the triggers (daolock.inc) */
        const char *sp = strchr(m, ' ');
        snprintf(msg, (size_t)cap, "%s", sp ? sp + 1 : "");
        return atoi(m + 3);
    }
    if ((rc & 0xff) == SQLITE_CONSTRAINT || (ext & 0xff) == SQLITE_CONSTRAINT) {
        const char *lb = strstr(m, "LB");
        if (lb && isdigit((unsigned char)lb[2])) {
            int n = atoi(lb + 2);
            const char *arg = strchr(lb, ' ');
            arg = arg ? arg + 1 : "";
            switch (n) {
            case 3315: snprintf(msg, (size_t)cap, "Field '%s' cannot be a zero-length string.", arg); break;
            case 3058: snprintf(msg, (size_t)cap, "Index or primary key cannot contain a Null value."); break;
            case 3316: snprintf(msg, (size_t)cap, "Index or primary key cannot contain a Null value."); n = 3058; break;
            case 3201: snprintf(msg, (size_t)cap, "You cannot add or change a record because a related record is required in table '%s'.", arg); break;
            case 3200: snprintf(msg, (size_t)cap, "The record cannot be deleted or changed because table '%s' includes related records.", arg); break;
            case 33160: snprintf(msg, (size_t)cap, "%s", arg); n = 3316; break;   /* a validation rule's ValidationText */
            case 3022: snprintf(msg, (size_t)cap, "The changes you requested to the table were not successful because they would create duplicate values in the index, primary key, or relationship.  Change the data in the field or fields that contain duplicate data, remove the index, or redefine the index to permit duplicate entries and try again."); break;
            default: snprintf(msg, (size_t)cap, "%s", arg);
            }
            return n;
        }
        if (!strncmp(m, "NOT NULL constraint failed: ", 28)) {
            snprintf(msg, (size_t)cap, "The field '%s' cannot contain a Null value because the Required property for this field is set to True.  Enter a value in this field.", m + 28);
            return 3314;
        }
        if (!strncmp(m, "UNIQUE constraint failed", 24) || ext == SQLITE_CONSTRAINT_PRIMARYKEY) {
            snprintf(msg, (size_t)cap, "The changes you requested to the table were not successful because they would create duplicate values in the index, primary key, or relationship.  Change the data in the field or fields that contain duplicate data, remove the index, or redefine the index to permit duplicate entries and try again.");
            return 3022;
        }
    }
    if (!strncmp(m, "no such table: ", 15)) {
        const char *t = m + 15;
        if (!strncmp(t, "lbext", 5)) { const char *dot = strchr(t, '.'); if (dot) t = dot + 1; }   /* another database's */
        snprintf(msg, (size_t)cap, "The Microsoft Jet database engine cannot find the input table or query '%s'.  Make sure it exists and that its name is spelled correctly.", t);
        return 3078;
    }
    if (strstr(m, " columns but ") && strstr(m, " values were supplied")) {     /* INSERT ... VALUES */
        snprintf(msg, (size_t)cap, "Number of query values and destination fields are not the same.");
        return 3346;
    }
    if (!strncmp(m, "no such column: ", 16)) {
        snprintf(msg, (size_t)cap, "Too few parameters. Expected 1.");
        return 3061;
    }
    if (!strncmp(m, "no such function: jet_", 22)) {
        snprintf(msg, (size_t)cap, "Undefined function '%s' in expression.", m + 22);
        return 3085;
    }
    if (m[0] == '#') {                           /* a run-time error of a VBA function in the SQL */
        int n = atoi(m + 1);
        const char *t = strchr(m, ' ');
        snprintf(msg, (size_t)cap, "%s", t ? t + 1 : "");
        if (n == 13) { snprintf(msg, (size_t)cap, "Data type mismatch in criteria expression."); return 3464; }
        if (n == 11) { snprintf(msg, (size_t)cap, "Division by zero."); return 3071; }
        return n;
    }
    if (rc == SQLITE_READONLY) { snprintf(msg, (size_t)cap, "Cannot update.  Database or object is read-only."); return 3027; }
    if (rc == SQLITE_BUSY || rc == SQLITE_LOCKED) { snprintf(msg, (size_t)cap, "Could not update; currently locked."); return 3218; }
    if (rc == SQLITE_NOTADB || rc == SQLITE_CORRUPT) { snprintf(msg, (size_t)cap, "Unrecognized database format."); return 3343; }
    snprintf(msg, (size_t)cap, "%s", m);
    return 3146;
}

int dao_raise_sqlite(ddb *d, int rc, const char *src)
{
    char msg[1024];
    int n = jet_sqlite_error(d->db, rc, msg, sizeof msg);
    dao_raise(n, src, "%s", msg);
    return n;
}

int dao_exec(ddb *d, const char *sql)
{
    char *em = 0;
    int rc = sqlite3_exec(d->db, sql, 0, 0, &em);
    if (rc != SQLITE_OK) {
        sqlite3_free(em);
        return dao_raise_sqlite(d, rc, dao_src);
    }
    return 0;
}

int dao_check_db(ddb *d, const char *src)
{
    if (!d->closed) return 0;
    dao_raise(3420, src, "Object invalid or no longer set.");
    return 3420;
}

/* ---------------------------------------------------------------- collections */
static const char *const COLL_NAMES[] = { "", "Workspaces", "Databases", "TableDefs", "QueryDefs", "Relations", "Recordsets",
    "Fields", "Indexes", "Fields", "Fields", "Fields", "Parameters", "Errors", "Properties", "Containers",
    "Users", "Groups", "Groups", "Users", "Documents" };   /* phase 39: C_USERS..C_DOCUMENTS */

dcoll *coll_new(int kind, vbobj owner)
{
    dcoll *c = (dcoll *)vb_onew(&vb_cls_dao_coll);
    vb_oaddref((vbobj)c);
    c->kind = kind;
    c->owner = owner;
    return c;
}
void coll_add(dcoll *c, vbobj item)
{
    if (c->n == c->cap) { c->cap = c->cap ? c->cap * 2 : 8; c->items = realloc(c->items, sizeof(vbobj) * (size_t)c->cap); }
    c->items[c->n++] = item;
    vb_oaddref(item);
}
void coll_remove(dcoll *c, int i)
{
    vbobj o = c->items[i];
    memmove(c->items + i, c->items + i + 1, sizeof(vbobj) * (size_t)(c->n - i - 1));
    c->n--;
    vb_orelease(o);
}
void coll_clear_items(dcoll *c)
{
    while (c->n) coll_remove(c, c->n - 1);
}

const char *obj_name(vbobj o)
{
    o = vb_oid(o);
    const vb_class *k = o->cls;
    if (k == &vb_cls_dao_workspace) return ((dws *)o)->name;
    if (k == &vb_cls_dao_database) return ((ddb *)o)->name;
    if (k == &vb_cls_dao_tabledef) return ((dtd *)o)->name;
    if (k == &vb_cls_dao_field) return ((dfld *)o)->name;
    if (k == &vb_cls_dao_index) return ((dix *)o)->name;
    if (k == &vb_cls_dao_relation) return ((drel *)o)->name;
    if (k == &vb_cls_dao_querydef) return ((dqd *)o)->name;
    if (k == &vb_cls_dao_parameter) return ((dpar *)o)->name;
    if (k == &vb_cls_dao_recordset) return ((drs *)o)->source ? ((drs *)o)->source : "";
    if (k == &vb_cls_dao_property) return ((dprop *)o)->name;
    if (k == &vb_cls_dao_user) return ((duser *)o)->name;        /* phase 39 */
    if (k == &vb_cls_dao_group) return ((dgroup *)o)->name;
    if (k == &vb_cls_dao_container) return ((dcont *)o)->name;
    if (k == &vb_cls_dao_document) return ((ddoc *)o)->name;
    return "";
}
/* a parameter's name without its brackets: [Forms]![Dialog]![Date] -> Forms!Dialog!Date */
void dao_param_plain(const char *in, char *out, int cap)
{
    int k = 0;
    for (; *in && k < cap - 1; in++) if (*in != '[' && *in != ']') out[k++] = *in;
    out[k] = 0;
}
int coll_find(dcoll *c, const char *name)
{
    for (int i = 0; i < c->n; i++) {
        const char *n = obj_name(c->items[i]);
        if (!strcasecmp(n, name)) return i;
        /* a parameter declared [Min ID] is "Min ID" too */
        if (strchr(n, '[')) {
            char a[256], b[256];
            dao_param_plain(n, a, sizeof a); dao_param_plain(name, b, sizeof b);
            if (!strcasecmp(a, b)) return i;
        }
    }
    return -1;
}

static void coll_load(dcoll *c);
static int props_append(dcoll *c, vbobj it);     /* daoprops.inc */
static int props_delete(dcoll *c, int i);
static vbvar prop_create(vbobj owner, vb_i32 argc, vbvar *argv);
static vbvar props_get(vbobj owner, vb_i32 kind, vb_i32 argc, vbvar *argv);
static vbvar coll_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);

static void coll_clear(vbobj o)
{
    dcoll *c = (dcoll *)o;
    for (int i = 0; i < c->n; i++) vb_orelease(c->items[i]);
    free(c->items);
    c->items = 0; c->n = c->cap = 0;
}

static vb_i32 coll_each_count(vbobj o) { dcoll *c = (dcoll *)vb_oid(o); coll_load(c); return c->n; }
static vbvar coll_each_item(vbobj o, vb_i32 i)
{
    dcoll *c = (dcoll *)vb_oid(o);
    return i >= 0 && i < c->n ? dao_retobj(c->items[i]) : vb_v_empty();
}

static const char *coll_src(dcoll *c)
{
    static char buf[40];
    snprintf(buf, sizeof buf, "DAO.%s", COLL_NAMES[c->kind]);
    return buf;
}

static int coll_index(dcoll *c, vbvar key)
{
    if (key.vt == VT_BSTR) return coll_find(c, dao_str(key));
    vb_i32 save = vb_errpend;
    vb_i32 i = vb_v2l(key);
    if (vb_errpend && !save) return -1;
    return i >= 0 && i < c->n ? i : -1;
}

static ddb *coll_db(dcoll *c)
{
    vbobj o = c->owner;
    if (!o) return 0;
    if (o->cls == &vb_cls_dao_database) return (ddb *)o;
    if (o->cls == &vb_cls_dao_tabledef) return ((dtd *)o)->db ? DB(((dtd *)o)->db) : 0;
    return 0;
}

/* a collection read from the database the first time it is used */
static void coll_load(dcoll *c)
{
    if (c->kind >= C_USERS) { sec_coll_load(c); return; }   /* phase 39 (daosec.inc) */
    /* (TableDefs read when it was empty: read again - a table made since by SQL is in it; one made after it had
     * tables is not, until Refresh. VB6 oracle DEV-28 i15: a folder of an ISAM) */
    if (c->loaded && !(c->kind == C_TABLEDEFS && c->n == 0)) return;
    c->loaded = 1;
    ddb *d = c->owner && c->owner->cls == &vb_cls_dao_database ? (ddb *)c->owner : 0;
    if (!d || d->closed) return;
    switch (c->kind) {
    case C_TABLEDEFS: schema_list_tables(d, c); break;
    case C_QUERYDEFS: schema_list_queries(d, c); break;
    case C_RELATIONS: schema_list_relations(d, c); break;
    }
}

static int tabledef_append_field(dtd *t, dfld *f);
static int tabledef_append_index(dtd *t, dix *ix);
static int db_append_tabledef(ddb *d, dtd *t);
static int db_append_querydef(ddb *d, dqd *q);
static int db_append_relation(ddb *d, drel *r);

static vbvar coll_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    dcoll *c = (dcoll *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    ddb *d = coll_db(c);
    if (d && d->closed) { dao_raise(3420, coll_src(c), "Object invalid or no longer set."); return vb_v_empty(); }
    coll_load(c);
    if (!strcmp(name, "count")) { int n = c->n + c->extra; c->extra = 0; return vb_v_i((vb_i16)n); }
    if (!strcmp(name, "item") || !strcmp(name, "")) {
        if (argc < 1 && !set && c->kind == C_IXFIELDS) {
            /* the value of Index.Fields: "+A;-B" (VisData: idxTo.Fields = idxFrom.Fields) */
            jbuf b = { 0 };
            for (int i = 0; i < c->n; i++) {
                dfld *f = (dfld *)c->items[i];
                jb_s(&b, i ? ";" : ""); jb_s(&b, (f->attrs & dbDescending) ? "-" : "+"); jb_s(&b, f->name);
            }
            vbvar r = dao_vstr(b.p ? b.p : "");
            jb_free(&b);
            return r;
        }
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int i = coll_index(c, argv[0]);
        if (i < 0 && c->kind == C_PROPERTIES) { dao_raise(3270, coll_src(c), "Property not found."); return vb_v_empty(); }
        if (i < 0) { dao_raise(3265, coll_src(c), "Item not found in this collection."); return vb_v_empty(); }
        vbobj it = c->items[i];
        if (set || argc > 1) {                  /* Fields("x") = v, Parameters("p") = v: the default Value */
            return vb_late_o(it, "value", kind, argc - 1, argv + 1);
        }
        return dao_retobj(it);
    }
    if (!strcmp(name, "_newenum")) return dao_retobj(o);
    if (!strcmp(name, "refresh")) {
        if (c->kind == C_TABLEDEFS || c->kind == C_QUERYDEFS || c->kind == C_RELATIONS) {
            /* the objects already read stay; new ones are added, removed ones go */
            dcoll *fresh = coll_new(c->kind, c->owner);
            fresh->loaded = 0;
            coll_load(fresh);
            dcoll *keep = coll_new(c->kind, 0);
            keep->loaded = 1;
            if (c->kind == C_QUERYDEFS)         /* the QueryDefs read stay in their order, the new ones after them
                                                 * (VB6 oracle d_xtab26b: qX, qS as made) */
                for (int j = 0; j < c->n; j++) {
                    int i = coll_find(fresh, obj_name(c->items[j]));
                    if (i < 0) continue;
                    ((dqd *)vb_oid(c->items[j]))->type = ((dqd *)vb_oid(fresh->items[i]))->type;
                    coll_add(keep, c->items[j]);
                }
            for (int i = 0; i < fresh->n; i++) {
                if (c->kind == C_QUERYDEFS && coll_find(keep, obj_name(fresh->items[i])) >= 0) continue;
                int j = coll_find(c, obj_name(fresh->items[i]));
                if (j >= 0 && c->kind == C_QUERYDEFS)   /* (a crosstab: 0 when made, 16 after Refresh, d_xtab26b) */
                    ((dqd *)vb_oid(c->items[j]))->type = ((dqd *)vb_oid(fresh->items[i]))->type;
                coll_add(keep, j >= 0 ? c->items[j] : fresh->items[i]);
            }
            coll_clear_items(c);
            for (int i = 0; i < keep->n; i++) coll_add(c, keep->items[i]);
            vb_orelease((vbobj)keep);
            vb_orelease((vbobj)fresh);
        }
        return vb_v_empty();
    }
    if (!strcmp(name, "append")) {
        if (argc != 1) { vb_raise(450); return vb_v_empty(); }
        vbobj it = vb_v2obj(argv[0]);
        if (!it) return vb_v_empty();
        it = vb_oid(it);
        if (c->kind >= C_USERS) { sec_coll_append(c, it); return vb_v_empty(); }   /* phase 39 */
        if (c->kind == C_PROPERTIES) {          /* (daoprops.inc) */
            if (!props_append(c, it)) coll_add(c, it);
            return vb_v_empty();
        }
        if (coll_find(c, obj_name(it)) >= 0 && c->kind != C_ERRORS) {
            const char *cs = coll_src(c);
            if (c->kind == C_TABLEDEFS) dao_raise(3010, cs, "Table '%s' already exists.", obj_name(it));
            else if (c->kind == C_FIELDS || c->kind == C_IXFIELDS || c->kind == C_RELFIELDS) dao_raise(3191, cs, "Cannot define field more than once.");
            else dao_raise(3367, cs, "Cannot append. An object with that name already exists in the collection.");
            return vb_v_empty();
        }
        int r = 0;
        switch (c->kind) {
        case C_TABLEDEFS:
            if (it->cls != &vb_cls_dao_tabledef) { vb_raise(13); return vb_v_empty(); }
            r = db_append_tabledef((ddb *)c->owner, (dtd *)it);
            break;
        case C_QUERYDEFS:
            if (it->cls != &vb_cls_dao_querydef) { vb_raise(13); return vb_v_empty(); }
            r = db_append_querydef((ddb *)c->owner, (dqd *)it);
            break;
        case C_RELATIONS:
            if (it->cls != &vb_cls_dao_relation) { vb_raise(13); return vb_v_empty(); }
            r = db_append_relation((ddb *)c->owner, (drel *)it);
            break;
        case C_FIELDS:
            if (it->cls != &vb_cls_dao_field) { vb_raise(13); return vb_v_empty(); }
            r = tabledef_append_field((dtd *)c->owner, (dfld *)it);
            break;
        case C_INDEXES:
            if (it->cls != &vb_cls_dao_index) { vb_raise(13); return vb_v_empty(); }
            r = tabledef_append_index((dtd *)c->owner, (dix *)it);
            break;
        case C_IXFIELDS: case C_RELFIELDS: {
            if (it->cls != &vb_cls_dao_field) { vb_raise(13); return vb_v_empty(); }
            int appended = c->owner->cls == &vb_cls_dao_index ? ((dix *)c->owner)->appended : ((drel *)c->owner)->appended;
            if (appended) { dao_raise(3219, coll_src(c), "Invalid operation."); return vb_v_empty(); }
            if (c->kind == C_IXFIELDS && ((dfld *)it)->fk == FK_INDEX) ((dfld *)it)->appended = 1;  /* (its Attributes: 3219 from now on, VB6 oracle DEV-53 p9b) */
            break; }
        default:
            dao_raise(3219, coll_src(c), "Invalid operation.");
            return vb_v_empty();
        }
        if (!r) coll_add(c, it);
        return vb_v_empty();
    }
    if (!strcmp(name, "delete")) {
        if (argc != 1) { vb_raise(450); return vb_v_empty(); }
        char *nm = dao_str(argv[0]);
        if (c->kind >= C_USERS) { sec_coll_delete(c, nm); return vb_v_empty(); }   /* phase 39 */
        int i = coll_find(c, nm);
        if (i < 0 && c->kind == C_PROPERTIES) { dao_raise(3270, coll_src(c), "Property not found."); return vb_v_empty(); }
        if (i < 0) { dao_raise(3265, coll_src(c), "Item not found in this collection."); return vb_v_empty(); }
        int r = 0;
        switch (c->kind) {
        case C_PROPERTIES: r = props_delete(c, i); break;
        case C_TABLEDEFS: r = ((ddb *)c->owner)->odbc ? dao_odbc_drop_table((ddb *)c->owner, obj_name(c->items[i]))
                                                       : schema_drop_table((ddb *)c->owner, obj_name(c->items[i])); break;
        case C_QUERYDEFS: r = schema_drop_query((ddb *)c->owner, obj_name(c->items[i])); break;
        case C_RELATIONS: r = schema_drop_relation((ddb *)c->owner, obj_name(c->items[i])); break;
        case C_FIELDS: {
            dtd *t = (dtd *)c->owner;
            if (t->appended) r = DB(t->db)->odbc ? dao_odbc_drop_field(DB(t->db), t->name, obj_name(c->items[i])) : schema_drop_field(DB(t->db), t->name, obj_name(c->items[i]));
            break; }
        case C_INDEXES: {
            dtd *t = (dtd *)c->owner;
            if (t->appended) r = DB(t->db)->odbc ? dao_odbc_drop_index(DB(t->db), t->name, obj_name(c->items[i])) : schema_drop_index(DB(t->db), t->name, obj_name(c->items[i]));
            break; }
        case C_IXFIELDS: case C_RELFIELDS: break;
        default: dao_raise(3219, coll_src(c), "Invalid operation."); return vb_v_empty();
        }
        if (!r) coll_remove(c, i);
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- DBEngine */
typedef struct deng { vbobjh h; dcoll *wss, *errs; char *inipath, *systemdb, *defuser, *defpwd; int logintimeout, deftype, ws0init, v35; } deng;
static dws *ws_new(const char *name, const char *user);

static dcoll *err_list(void) { return ((deng *)vb_oid(dao_engine()))->errs; }

vbobj dao_engine(void)
{
    if (!engine) {
        deng *e = (deng *)vb_onew(&vb_cls_dao_dbengine);
        vb_oaddref((vbobj)e);
        e->wss = coll_new(C_WORKSPACES, (vbobj)e);
        e->wss->loaded = 1;
        e->errs = coll_new(C_ERRORS, (vbobj)e);
        e->errs->loaded = 1;
        e->inipath = strdup(""); e->systemdb = strdup(""); e->defuser = strdup("admin"); e->defpwd = strdup("");
        e->logintimeout = 20; e->deftype = 2;
        engine = (vbobj)e;
        dws *w = ws_new("#Default Workspace#", "admin");
        coll_add(e->wss, (vbobj)w);
        vb_orelease((vbobj)w);
    }
    return engine;
}
vbobj dao_workspace0(void) { return ((deng *)vb_oid(dao_engine()))->wss->items[0]; }
/* CreateObject("DAO.DBEngine.35") in a program of DAO 3.6: an engine of its own whose databases are DAO 3.51's (Jet 3.5's
 * texts and rules: VB6 oracle DEV-53 p13) */
static vbobj engine35;
static vbobj dao_engine35(void)
{
    if (!engine35) {
        deng *e = (deng *)vb_onew(&vb_cls_dao_dbengine);
        vb_oaddref((vbobj)e);
        e->wss = coll_new(C_WORKSPACES, (vbobj)e);
        e->wss->loaded = 1;
        e->errs = ((deng *)vb_oid(dao_engine()))->errs;
        vb_oaddref((vbobj)e->errs);
        e->inipath = strdup(""); e->systemdb = strdup(""); e->defuser = strdup("admin"); e->defpwd = strdup("");
        e->logintimeout = 20; e->deftype = 2; e->v35 = 1;
        engine35 = (vbobj)e;
        dws *w = ws_new("#Default Workspace#", "admin");
        coll_add(e->wss, (vbobj)w);
        vb_orelease((vbobj)w);
    }
    return engine35;
}

/* the members of the DBEngine a program uses without DBEngine. (OpenDatabase, BeginTrans ...) */
vbvar vb_dao_engine_member(const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    return vb_late_o(dao_engine(), name, kind, argc, argv);
}
vbobj vb_dao_dbengine(void) { return dao_engine(); }

static vbvar ws_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);

/* phase 39: the default workspace logs in with DefaultUser / DefaultPassword in the workgroup of SystemDB when the
 * program first uses it (3029 a wrong name or password, 3028 no workgroup file), as DAO does */
static void sec_login_raise(int rc, const char *src)
{
    if (rc == 3028) dao_raise(3028, src, "Cannot start your application. The workgroup information file is missing or opened exclusively by another user.");
    else dao_raise(rc, src, "Not a valid account name or password.");
}
static int ws0_ready(deng *e)
{
    if (e->ws0init) return 1;
    int rc = sec_login(e->defuser, e->defpwd);
    if (rc) { sec_login_raise(rc, "DAO.DBEngine"); return 0; }
    e->ws0init = 1;
    dws *w = (dws *)vb_oid(e->wss->items[0]);
    free(w->user); w->user = strdup(e->defuser && *e->defuser ? e->defuser : "admin");
    return 1;
}

static vbvar engine_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    deng *e = (deng *)vb_oid(o);
    if (e->v35 && !dao_v35_force) {             /* (DAO.DBEngine.35: its databases are DAO 3.51's) */
        dao_v35_force = 1;
        vbvar v = engine_member(o, name, kind, argc, argv, found);
        dao_v35_force = 0;
        vbobj dbo = vb_errpend || v.vt != VT_DISPATCH ? 0 : vb_v2obj(v);
        if (dbo && vb_oid(dbo) && vb_oid(dbo)->cls == &vb_cls_dao_database) ((ddb *)vb_oid(dbo))->dao35 = 1;
        return v;
    }
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    dao_src = "DAO.DBEngine";
    { int f2; vbvar cv = compat_engine_member(e, name, argc, argv, &f2); if (f2) return cv; }   /* phase 43 */
    if (!strcmp(name, "workspaces") || !strcmp(name, "")) {
        if (!ws0_ready(e)) return vb_v_empty();
        if (argc == 0) return dao_retobj((vbobj)e->wss);
        int found2;
        return coll_member((vbobj)e->wss, "item", kind, argc, argv, &found2);
    }
    if (!strcmp(name, "properties")) return props_get(o, kind, argc, argv);
    if (!strcmp(name, "errors")) {
        if (argc == 0) return dao_retobj((vbobj)e->errs);
        int found2;
        return coll_member((vbobj)e->errs, "item", kind, argc, argv, &found2);
    }
    if (!strcmp(name, "version")) return dao_vstr(dao_jet35 || e->v35 ? "3.51" : "3.6");
    if (!strcmp(name, "inipath") || !strcmp(name, "systemdb") || !strcmp(name, "defaultuser") || !strcmp(name, "defaultpassword")) {
        char **p = name[0] == 'i' ? &e->inipath : name[0] == 's' ? &e->systemdb : name[7] == 'u' ? &e->defuser : &e->defpwd;
        if (set) { free(*p); *p = dao_strdup_v(argv[argc - 1]); if (p == &e->systemdb) sec_set_systemdb(e->systemdb); return vb_v_empty(); }
        if (p == &e->systemdb && (!*p || !**p)) return dao_vstr("system.mdb");   /* (Jet's, VB6 d_dao4) */
        return dao_vstr(*p);
    }
    if (!strcmp(name, "logintimeout")) { if (set) { e->logintimeout = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_i((vb_i16)e->logintimeout); }
    if (!strcmp(name, "defaulttype")) { if (set) { e->deftype = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_l(e->deftype); }
    if (!strcmp(name, "createworkspace")) {
        char *n = argc > 0 ? dao_str(argv[0]) : "", *u = argc > 1 ? dao_str(argv[1]) : "admin";
        char *pw = argc > 2 ? dao_str(argv[2]) : "";
        { int rc = sec_login(u, pw); if (rc) { sec_login_raise(rc, "DAO.DBEngine"); return vb_v_empty(); } }
        dws *w = ws_new(n, u);
        return dao_retobj((vbobj)w);
    }
    if (!strcmp(name, "idle")) {             /* dbRefreshCache: the rows the others changed read again (jetlock.c) */
        if (argc < 1 || dao_missing(argc, argv, 0) || (vb_v2l(argv[0]) & 8)) jl_refresh();
        return vb_v_empty();
    }
    if (!strcmp(name, "setoption")) {        /* dbPageTimeout 6, dbLockRetry 57, dbLockDelay 63 (the others: Jet's tuning) */
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        long opt = vb_v2l(argv[0]), v = vb_v2l(argv[1]);
        if (opt == 6) jl_set(3, v); else if (opt == 57) jl_set(1, v); else if (opt == 63) jl_set(2, v);
        return vb_v_empty();
    }
    if (!strcmp(name, "registerdatabase")) {
        /* RegisterDatabase Dsn, Driver, Silent, Attributes: a data source of the user (odbc.c) */
        char *dsn = strdup(argc > 0 ? dao_str(argv[0]) : ""), *drv = strdup(argc > 1 ? dao_str(argv[1]) : "");
        char *attr = strdup(argc > 3 ? dao_str(argv[3]) : "");
        int ok = !vb_errpend && lbo_register(dsn, drv, attr);
        if (ok) odbc_forget_dsn(dsn);
        free(dsn); free(drv); free(attr);
        if (!vb_errpend && !ok) dao_raise(3146, "DAO.DbEngine", "ODBC--call failed.");   /* (as VB6 writes it) */
        return vb_v_empty();
    }
    if (!strcmp(name, "compactdatabase") || !strcmp(name, "repairdatabase")) {
        /* a Jet file: written again (jetwrite.c), to the new name or in its place; a SQLite file: VACUUM INTO the new
         * name, or nothing */
        char *src = argc > 0 ? dao_str(argv[0]) : "";
        char a[1024], b[1024];
        snprintf(a, sizeof a, "%s", src); snprintf(b, sizeof b, "%s", name[0] == 'c' && argc > 1 ? dao_str(argv[1]) : src);
#ifndef _WIN32
        for (char *p = a; *p; p++) if (*p == '\\') *p = '/';
        for (char *p = b; *p; p++) if (*p == '\\') *p = '/';
#endif
        {   /* (no such file: Jet's 3024, VB6 oracle DEV-53 p8) */
            FILE *tf = fopen(a, "rb");
            if (!tf) { dao_raise(3024, "DAO.DbEngine", "Could not find file '%s'.", src); return vb_v_empty(); }
            fclose(tf);
        }
        if (mdb_is_jet(a)) {
            int opts = name[0] == 'c' && argc > 3 && !dao_missing(argc, argv, 3) ? (int)vb_v2l(argv[3]) : 0;
            char *pwc = strdup(name[0] == 'c' && argc > 4 && !dao_missing(argc, argv, 4) ? dao_str(argv[4]) : "");
            if (!jet_pw_ok(a, pwc, 0)) dao_raise(3031, "DAO.DbEngine", "Not a valid password.");
            else jet_compact(a, b, name[0] == 'c', opts, name[0] == 'c' && argc > 2 && !dao_missing(argc, argv, 2) ? dao_str(argv[2]) : "");
            free(pwc);
            return vb_v_empty();
        }
        if (name[0] == 'c' && argc > 1) {
            sqlite3 *db;
            if (sqlite3_open_v2(a, &db, SQLITE_OPEN_READONLY, 0) == SQLITE_OK) {
                jbuf s = { 0 };
                jb_s(&s, "VACUUM INTO "); jb_qstr(&s, b, -1);
                sqlite3_exec(db, s.p, 0, 0, 0);
                jb_free(&s);
            }
            sqlite3_close(db);
        }
        return vb_v_empty();
    }
    /* the members of the default workspace */
    if (!ws0_ready(e)) return vb_v_empty();
    return ws_member(dao_workspace0(), name, kind, argc, argv, found);
}

/* ---------------------------------------------------------------- Workspace */
static dws *ws_new(const char *name, const char *user)
{
    dws *w = (dws *)vb_onew(&vb_cls_dao_workspace);
    vb_oaddref((vbobj)w);
    w->name = strdup(name);
    w->user = strdup(user);
    w->dbs = coll_new(C_DATABASES, (vbobj)w);
    w->dbs->loaded = 1;
    return w;
}

static void ws_clear(vbobj o)
{
    dws *w = (dws *)o;
    free(w->name); free(w->user);
    if (w->dbs) vb_orelease((vbobj)w->dbs);
    if (w->secu) vb_orelease((vbobj)w->secu);
    if (w->secg) vb_orelease((vbobj)w->secg);
}

static void db_close(ddb *d);
static vbobj db_open(dws *w, const char *path, int exclusive, int ro, const char *connect);
static vbobj db_create(dws *w, const char *path, const char *locale, int options);

#include "daolock.inc"

static void odbc_trans(ddb *d, int what);       /* daoodbc.inc */
static int ws_trans(dws *w, int what)
{
    /* 0 begin, 1 commit, 2 rollback: every open database of the workspace */
    if (what && w->trans == 0) {
        dao_raise(3034, "DAO.Workspace", "You tried to commit or rollback a transaction without first beginning a transaction.");
        return -1;
    }
    char sp[32];
    snprintf(sp, sizeof sp, "lbtrans%d", what ? w->trans : w->trans + 1);
    for (int i = 0; i < w->dbs->n; i++) {
        ddb *d = (ddb *)vb_oid(w->dbs->items[i]);
        if (d->closed || d->ado) continue;     /* (a Connection of ADO has its own transactions) */
        if (dao_undo_trans(d, what, what ? w->trans : w->trans + 1)) continue;   /* shared with other programs */
        char sql[80];
        if (what == 0) snprintf(sql, sizeof sql, "SAVEPOINT %s", sp);
        else if (what == 1) snprintf(sql, sizeof sql, "RELEASE %s", sp);
        else snprintf(sql, sizeof sql, "ROLLBACK TO %s; RELEASE %s", sp, sp);
        sqlite3_exec(d->db, sql, 0, 0, 0);
        odbc_trans(d, what);                    /* and the data sources of ODBC it uses */
    }
    w->trans += what ? -1 : 1;
    if (what == 1 && w->trans == 0)             /* committed: the Jet files written (one another program has open: the
                                                 * copy is the file while it is open, the last to close it writes it) */
        for (int i = 0; i < w->dbs->n; i++) { ddb *d = (ddb *)vb_oid(w->dbs->items[i]); if (!dao_jl_others(d->jl)) db_export(d); }
    return 0;
}

static vbvar ws_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    if (!strcmp(name, "lb_opendatabase35")) {  /* the Data control (data.inc): OpenDatabase of DAO 3.51 */
        int save = dao_v35_force;
        dao_v35_force = 1;
        vbvar v = ws_member(o, "opendatabase", kind, argc, argv, found);
        dao_v35_force = save;
        vbobj dbo = vb_errpend ? 0 : vb_v2obj(v);
        if (dbo && vb_oid(dbo)->cls == &vb_cls_dao_database) ((ddb *)vb_oid(dbo))->dao35 = 1;
        return v;
    }
    dws *w = (dws *)vb_oid(o);
    *found = 1;
    dao_src = "DAO.Workspace";
    if (w->closed) { dao_raise(3420, "DAO.Workspace", "Object invalid or no longer set."); return vb_v_empty(); }   /* (VB6 oracle DEV-53 p13) */
    if (!strcmp(name, "databases") || !strcmp(name, "")) {
        if (argc == 0) return dao_retobj((vbobj)w->dbs);
        int f2;
        return coll_member((vbobj)w->dbs, "item", kind, argc, argv, &f2);
    }
    if (!strcmp(name, "name")) return dao_vstr(w->name);
    if (!strcmp(name, "username")) return dao_vstr(w->user);
    if (!strcmp(name, "type")) return vb_v_l(2);                /* dbUseJet */
    if (!strcmp(name, "isolateodbctrans")) return vb_v_i(0);
    if (!strcmp(name, "logintimeout")) return vb_v_l(20);
    if (!strcmp(name, "defaultcursordriver")) return vb_v_l(0);
    if (!strcmp(name, "opendatabase")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *p = dao_str(argv[0]);
        int excl = 0, ro = 0;
        if (!dao_missing(argc, argv, 1)) excl = vb_v2bool(argv[1]) != 0 && argv[1].vt != VT_I4 ? 1 : 0;
        if (!dao_missing(argc, argv, 2)) ro = vb_v2bool(argv[2]) != 0;
        char *cn = dao_missing(argc, argv, 3) ? "" : dao_str(argv[3]);
        vbobj d = dao_dtx_shared(p, cn);        /* (Phase 54: the transaction of COM+ of the code has it open) */
        if (!d) {
            d = db_open(w, p, excl, ro, cn);
            if (d) dao_dtx_enlist(d, p, cn);    /* (in the transaction of COM+ of the code, if any) */
        }
        return d ? dao_retobj(d) : vb_v_empty();
    }
    if (!strcmp(name, "createdatabase")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        vbobj d = db_create(w, dao_str(argv[0]), dao_str(argv[1]), along(argc, argv, 2, 0));
        return d ? dao_retobj(d) : vb_v_empty();
    }
    if (!strcmp(name, "begintrans")) { ws_trans(w, 0); return vb_v_empty(); }
    if (!strcmp(name, "committrans")) { ws_trans(w, 1); return vb_v_empty(); }
    if (!strcmp(name, "rollback")) { ws_trans(w, 2); return vb_v_empty(); }
    if (!strcmp(name, "close")) {
        while (w->dbs->n) db_close((ddb *)vb_oid(w->dbs->items[0]));
        if (o != dao_workspace0()) w->closed = 1;
        return vb_v_empty();
    }
    if (!strcmp(name, "properties")) return props_get(o, kind, argc, argv);
    if (!strcmp(name, "users") || !strcmp(name, "groups")) {
        /* (phase 52: the workspace keeps them - read once, appended ones at the end, as DAO: VB6 oracle DEV-52 mdw) */
        dcoll **pc = name[0] == 'u' ? &w->secu : &w->secg;
        if (!*pc) *pc = sec_coll(name[0] == 'u' ? C_USERS : C_GROUPS, o);
        dcoll *c = *pc;
        vb_oaddref((vbobj)c);
        if (argc == 0) return dao_retobj((vbobj)c);
        int f2; vbvar v = coll_member((vbobj)c, "item", kind, argc, argv, &f2); vb_orelease((vbobj)c); return v;
    }
    if (!strcmp(name, "connections")) { dcoll *c = coll_new(C_PROPERTIES, 0); c->loaded = 1; return dao_retobj((vbobj)c); }
    if (!strcmp(name, "createuser")) return dao_retobj(sec_user_new(argc>0?dao_str(argv[0]):"", argc>1?dao_str(argv[1]):"", argc>2?dao_str(argv[2]):"", 0));
    if (!strcmp(name, "creategroup")) return dao_retobj(sec_group_new(argc>0?dao_str(argv[0]):"", argc>1?dao_str(argv[1]):"", 0));
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Database */
static char *native_path(const char *p)
{
    char *s = strdup(p);
#ifndef _WIN32
    for (char *q = s; *q; q++) if (*q == '\\') *q = '/';
    struct stat st;
    if (stat(s, &st) != 0) {
        /* a program of Windows names its files in any case ("biblio.mdb" for BIBLIO.MDB): each part
           of the path is looked for without regard to case */
        char out[4096] = "";
        const char *q = s;
        if (*q == '/') { strcpy(out, "/"); q++; }
        int ok = 1;
        while (*q && ok) {
            const char *e = strchr(q, '/');
            size_t n = e ? (size_t)(e - q) : strlen(q);
            char part[1024]; snprintf(part, sizeof part, "%.*s", (int)n, q);
            char trial[4096]; snprintf(trial, sizeof trial, "%s%s", out, part);
            if (stat(trial, &st) != 0) {
                DIR *dh = opendir(*out ? out : ".");
                struct dirent *de; int hit = 0;
                while (dh && (de = readdir(dh))) if (!strcasecmp(de->d_name, part)) { snprintf(part, sizeof part, "%s", de->d_name); hit = 1; break; }
                if (dh) closedir(dh);
                if (!hit) ok = 0;
            }
            size_t L = strlen(out);
            snprintf(out + L, sizeof out - L, "%s%s", part, e ? "/" : "");
            q = e ? e + 1 : q + n;
        }
        if (ok) { free(s); s = strdup(out); }
        else if (isalpha((unsigned char)p[0]) && p[1] == ':') {
            /* a Windows path ("C:\Program Files\...\NWind.mdb") on Linux: the file of that name next
               to the program, or in the current folder */
            const char *base = strrchr(s, '/');
            base = base ? base + 1 : s + 2;
            char *dir = vb_stoutf8(vb_app_path());
            const char *dirs[2] = { dir, "." };
            for (int k = 0; k < 2; k++) {
                char trial[4096]; snprintf(trial, sizeof trial, "%s/%s", dirs[k], base);
                char *r = native_path(trial);
                if (stat(r, &st) == 0) { free(s); return r; }
                free(r);
            }
        }
    }
#endif
    return s;
}
static int file_exists(const char *p) { struct stat st; return stat(p, &st) == 0 && !S_ISDIR(st.st_mode); }

static ddb *db_new(dws *w, const char *name)
{
    ddb *d = (ddb *)vb_onew(&vb_cls_dao_database);
    vb_oaddref((vbobj)d);
    d->name = strdup(name);
    d->ws = (vbobj)w;
    d->tds = coll_new(C_TABLEDEFS, (vbobj)d);
    d->qds = coll_new(C_QUERYDEFS, (vbobj)d);
    d->rels = coll_new(C_RELATIONS, (vbobj)d);
    d->rss = coll_new(C_RECORDSETS, (vbobj)d);
    d->rss->loaded = 1;
    d->connect = strdup("");
    d->version = 40;
    return d;
}

static int db_connect(ddb *d, const char *file, int ro, int create)
{
    int flags = ro ? SQLITE_OPEN_READONLY : SQLITE_OPEN_READWRITE;
    if (create) flags |= SQLITE_OPEN_CREATE;
    int rc = sqlite3_open_v2(file, &d->db, flags, 0);
    if (rc != SQLITE_OK) return rc;
    sqlite3_busy_timeout(d->db, 5000);
    jet_register(d->db);
    sqlite3_exec(d->db, "PRAGMA legacy_alter_table = ON; PRAGMA foreign_keys = OFF; PRAGMA recursive_triggers = OFF", 0, 0, 0);
    /* writes as Jet makes them: not forced to the disk one by one (Jet writes lazily), each still all or nothing
     * (the journal). Was: every Update of a Recordset synced to the disk, a few dozen a second (robot 2026-11-12:
     * a spell checker that adds 500,000 words with AddNew / Update). A power cut can damage the file, as an .mdb. */
    if (!ro) sqlite3_exec(d->db, "PRAGMA synchronous = OFF; PRAGMA journal_mode = TRUNCATE", 0, 0, 0);
    d->file = strdup(file);
    d->ro = ro;
    if (!ro && !create) { extern void schema_views_refresh(ddb *d); schema_views_refresh(d); }   /* (daoschema.c) */
    return SQLITE_OK;
}

/* the order of texts of the connection: the sort order of the database (ORDER BY, =, its indexes as Jet's); a copy
 * whose indexes were made in another order made again (REINDEX) */
static void db_order(ddb *d)
{
    int lcid = 0x409, keys = 0;
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(d->db, "SELECT name, value FROM MSysLB_Props WHERE name IN ('SortLCID', 'Collation')", -1, &st, 0) == SQLITE_OK) {
        while (sqlite3_step(st) == SQLITE_ROW) {
            const char *n = (const char *)sqlite3_column_text(st, 0), *v = (const char *)sqlite3_column_text(st, 1);
            if (n && v && !strcmp(n, "SortLCID") && atoi(v)) lcid = atoi(v);
            if (n && v && !strcmp(n, "Collation") && !strcmp(v, "keys1")) keys = 1;
        }
        sqlite3_finalize(st);
    }
    jet_collation(d->db, d->version == 30 ? 0x409 : lcid, d->version != 30, mdb_codepage());
    if (!keys && !d->ro) {
        sqlite3_exec(d->db, "REINDEX NOCASE", 0, 0, 0);
        sqlite3_exec(d->db, "INSERT OR REPLACE INTO MSysLB_Props VALUES ('Collation', 'keys1')", 0, 0, 0);
    }
}

static void read_version(ddb *d)
{
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(d->db, "SELECT value FROM MSysLB_Props WHERE name = 'Version'", -1, &st, 0) == SQLITE_OK) {
        if (sqlite3_step(st) == SQLITE_ROW) d->version = (int)(atof((const char *)sqlite3_column_text(st, 0)) * 10 + 0.5);
        sqlite3_finalize(st);
    }
    if (d->version) db_order(d);
}

static vbobj db_create(dws *w, const char *path, const char *locale, int options)
{
    (void)locale;
    char *file = native_path(path);
    if (file_exists(file)) {
        free(file);
        dao_raise(3204, "DAO.Workspace", "Database already exists.");
        return 0;
    }
    /* a Jet file (as Jet makes it), the program working on its SQLite copy next to it */
    ddb *d = db_new(w, path);
    char *copy = jet_copy_path(file);
    remove(copy);
    int rc = db_connect(d, copy, 0, 1);
    free(copy);
    if (rc != SQLITE_OK) {
        free(file);
        vb_orelease((vbobj)d);
        dao_raise(3044, "DAO.Workspace", "'%s' isn't a valid path.  Make sure that the path name is spelled correctly and that you are connected to the server on which the file resides.", path);
        return 0;
    }
    d->version = (options & (1 | 8 | 16 | 32)) ? 30 : 40;     /* dbVersion10 1, 11 8, 20 16, 30 32; dbVersion40 64 */
    schema_init(d);
    char sql[200];
    snprintf(sql, sizeof sql, "INSERT OR REPLACE INTO MSysLB_Props VALUES ('Version', '%d.0')", d->version / 10);
    sqlite3_exec(d->db, sql, 0, 0, 0);
    /* the locale: ";LANGID=0x0408;CP=1253;COUNTRY=0" (the sort order of a Jet 4 file: its keys), ";pwd=..." */
    char pwd[64] = "";
    int lcid = 0;
    for (const char *p = locale ? locale : ""; *p; ) {
        const char *e = strchr(p, ';');
        int n = e ? (int)(e - p) : (int)strlen(p);
        if (n > 7 && !strncasecmp(p, "LANGID=", 7)) lcid = (int)strtol(p + 7, 0, 0);
        else if (n >= 4 && !strncasecmp(p, "pwd=", 4)) snprintf(pwd, sizeof pwd, "%.*s", n - 4, p + 4);
        if (!e) break;
        p = e + 1;
    }
    if (lcid && lcid != 0x409 && d->version == 40) {
        snprintf(sql, sizeof sql, "INSERT OR REPLACE INTO MSysLB_Props VALUES ('SortLCID', '%d')", lcid);
        sqlite3_exec(d->db, sql, 0, 0, 0);
    }
    db_order(d);
    if (*pwd) {
        sqlite3_stmt *st = 0;
        if (sqlite3_prepare_v2(d->db, "INSERT OR REPLACE INTO MSysLB_Props VALUES ('Password', ?1)", -1, &st, 0) == SQLITE_OK) {
            sqlite3_bind_text(st, 1, pwd, -1, SQLITE_STATIC);
            sqlite3_step(st);
        }
        sqlite3_finalize(st);
    }
    d->jetfile = file;
    d->jetbase = -1;
    d->jetpw = strdup(pwd);
    d->exclusive = 1;                           /* (a new database is open exclusively: NewPassword works) */
    if (db_export(d)) {
        vb_orelease((vbobj)d);
        dao_raise(3044, "DAO.Workspace", "'%s' isn't a valid path.  Make sure that the path name is spelled correctly and that you are connected to the server on which the file resides.", path);
        return 0;
    }
    jet_track(d);
    d->tds->loaded = 0;
    coll_add(w->dbs, (vbobj)d);
    vb_orelease((vbobj)d);
    return (vbobj)d;
}

/* the SQLite copy of a Jet file: next to it, or in the user's cache when that folder is read-only */
static char *jet_copy_path(const char *file)
{
    size_t n = strlen(file);
    char *p = malloc(n + 8);
    sprintf(p, "%s.lbdb", file);
    return p;
}

/* the SQLite copy of a Jet file, made again when the .mdb is newer (malloc), 0 if it cannot be read */
static char *jet_sqlite_copy(const char *file, int may)
{
    char *copy = jet_copy_path(file);
    struct stat a, b;
    int fresh = stat(copy, &b) == 0 && stat(file, &a) == 0 && b.st_mtime >= a.st_mtime;
#ifndef _WIN32
    /* (the same second: by the nanoseconds - a file made again at once after a copy of an older one, Phase 53 part 2) */
    if (fresh && b.st_mtime == a.st_mtime && b.st_mtim.tv_nsec < a.st_mtim.tv_nsec) fresh = 0;
#endif
    if (!may && stat(copy, &b) == 0) fresh = 1;   /* (another program has it open: the copy is the file now) */
    if (!fresh) {
        char err[512];
        if (mdb_import(file, copy, err, sizeof err)) { free(copy); return 0; }
    }
    return copy;
}

/* ---------------------------------------------------------------- the Jet file written back
 * The program changes the copy; the .mdb is written again from it (mdbexport.c) when the database is closed, when the
 * outermost transaction is committed and when the program ends. The copy then is as new as the file (not imported
 * again). A copy that could not be written keeps the changes (it is newer than the file: the next Open uses it). */
static long long file_mtime(const char *p, long long *sz)
{
    struct stat st;
    if (stat(p, &st)) { *sz = -1; return -1; }
    *sz = (long long)st.st_size;
#ifdef __linux__
    return (long long)st.st_mtim.tv_sec * 1000000000LL + st.st_mtim.tv_nsec;
#else
    /* (whole seconds here: a change in the second of the attach was not seen, Wine d_jetlink; the change counter of
     * the SQLite file, bytes 24..27 of its header, tells it) */
    long long cc = 0;
    FILE *f = fopen(p, "rb");
    if (f) {
        unsigned char h[28];
        if (fread(h, 1, 28, f) == 28 && !memcmp(h, "SQLite format 3", 15))
            cc = (long long)((unsigned)h[24] << 24 | (unsigned)h[25] << 16 | (unsigned)h[26] << 8 | h[27]) % 1000000000LL;
        fclose(f);
    }
    return (long long)st.st_mtime * 1000000000LL + cc;
#endif
}
static void copy_touch(const char *copy) { utime(copy, 0); }

static int db_export(ddb *d)
{
    if (!d->jetfile || d->ro || !d->db || d->closed || !sqlite3_get_autocommit(d->db)) return 0;
    if (sqlite3_total_changes64(d->db) == d->jetbase) return 0;
    if (!jl_may_export(d)) return 0;            /* a transaction of a session is open: its end writes the file */
    char err[512];
    jl_lock_other(JS(d), 0, 1);                 /* (one program at a time writes it) */
    int r = mdb_export(d->db, d->jetfile, err, sizeof err);
    jl_lock_other(JS(d), 0, 0);
    if (r) fprintf(stderr, "LinBASIC: %s was not written: %s (the changes are kept in %s)\n", d->jetfile, err, d->file);
    else {
        if (*err) fprintf(stderr, "LinBASIC: %s: %s\n", d->jetfile, err);
        d->jetbase = sqlite3_total_changes64(d->db);
        copy_touch(d->file);
    }
    return r;
}

/* the copies of other Jet files the SQL changed (IN 'file', linked tables), after the database closed */
static void ext_export(ddb *d)
{
    for (int i = 0; i < d->next; i++) {
        const char *f = d->ext[i].file;
        size_t n = f ? strlen(f) : 0;
        if (d->ext[i].odbc || n < 6 || strcmp(f + n - 5, ".lbdb")) continue;
        long long sz, mt = file_mtime(f, &sz);
        if (mt == d->ext[i].mt && sz == d->ext[i].sz) continue;
        char *mdb = strndup(f, n - 5);
        sqlite3 *s = 0;
        if (mdb_is_jet(mdb) && sqlite3_open_v2(f, &s, SQLITE_OPEN_READWRITE, 0) == SQLITE_OK) {
            jet_register(s);
            sqlite3_busy_timeout(s, 5000);
            /* (phase 27: a transaction of another program open in it: that program writes it at its end) */
            sqlite3_stmt *u = 0;
            int pending = sqlite3_prepare_v2(s, "SELECT 1 FROM main.MSysLB_Undo LIMIT 1", -1, &u, 0) == SQLITE_OK && sqlite3_step(u) == SQLITE_ROW;
            sqlite3_finalize(u);
            jlsess *xs = d->xjl[i] ? d->xjl[i]->s : 0;
            char err[512];
            if (!pending) {
                jl_lock_other(xs, 0, 1);
                if (mdb_export(s, mdb, err, sizeof err)) fprintf(stderr, "LinBASIC: %s was not written: %s\n", mdb, err);
                else copy_touch(f);
                jl_lock_other(xs, 0, 0);
            }
        }
        sqlite3_close(s);
        free(mdb);
        d->ext[i].mt = file_mtime(f, &d->ext[i].sz);
    }
}

/* the open databases of Jet files, written at the program's end (exit) */
static ddb **jet_dbs; static int jet_ndbs;
static void jet_at_end(void)
{
    for (int i = 0; i < jet_ndbs; i++) { jl_before_close(jet_dbs[i]); db_export(jet_dbs[i]); ext_export(jet_dbs[i]); }
}
static void jet_track(ddb *d)
{
    static int hooked;
    if (!hooked) { atexit(jet_at_end); hooked = 1; }
    jet_dbs = realloc(jet_dbs, sizeof(ddb *) * (size_t)(jet_ndbs + 1));
    jet_dbs[jet_ndbs++] = d;
}
static void jet_untrack(ddb *d)
{
    for (int i = 0; i < jet_ndbs; i++) if (jet_dbs[i] == d) { jet_dbs[i] = jet_dbs[--jet_ndbs]; return; }
}

/* CompactDatabase / RepairDatabase of a Jet file: read and written whole (as compact as Jet writes it); another
 * version (dbVersion30 / 40 in the options) through a copy written as a new file of that version */
/* LANGID and pwd of a locale argument (";LANGID=0x0408;CP=1253;COUNTRY=0;pwd=x"): *lcid 0 / *pwd "" when not there */
static void locale_parts(const char *locale, int *lcid, char *pwd, int cap, int *haspwd)
{
    *lcid = 0; *pwd = 0; *haspwd = 0;
    for (const char *p = locale ? locale : ""; *p; ) {
        const char *e = strchr(p, ';');
        int n = e ? (int)(e - p) : (int)strlen(p);
        if (n > 7 && !strncasecmp(p, "LANGID=", 7)) *lcid = (int)strtol(p + 7, 0, 0);
        else if (n >= 4 && !strncasecmp(p, "pwd=", 4)) { snprintf(pwd, (size_t)cap, "%.*s", n - 4, p + 4); *haspwd = 1; }
        if (!e) break;
        p = e + 1;
    }
}

static void jet_compact(const char *a, const char *b, int compact, int opts, const char *locale)
{
    for (int i = 0; i < jet_ndbs; i++) if (jet_dbs[i]->jetfile && !strcmp(jet_dbs[i]->jetfile, a)) db_export(jet_dbs[i]);
    char err[512];
    {   /* another program has it open: as Jet, not compacted (phase 27) */
        int e; char m[600]; static int key;
        jlsess *s = jl_open(a, a, 0, &key, 1, 0, 0, &e, m, sizeof m);
        if (!s) { dao_raise(e, "DAO.DbEngine", "%s", m); return; }
        jl_close(s);
    }
    if (compact && file_exists(b)) { dao_raise(3204, "DAO.DbEngine", "Database already exists."); return; }
    int ver = mdb_is_jet(a), want = opts & (1 | 8 | 16 | 32) ? 3 : opts & 64 ? 4 : ver;
    if (ver == 4 && want == 3) {                /* Jet 4 into an older format: never (VB6 oracle d_jetdec) */
        dao_raise(3301, "DAO.DbEngine", "Cannot perform this operation; features in this version are not available in databases with older formats.");
        return;
    }
    int lcid, haspwd;
    char npw[64];
    locale_parts(locale, &lcid, npw, sizeof npw, &haspwd);
    if (want == ver && !lcid && !haspwd) {
        jdb *db = jet_read(a, mdb_codepage(), err, sizeof err);
        if (!db || jet_write(db, b, err, sizeof err)) {
            jet_free(db);
            dao_raise(3049, "DAO.DbEngine", "Can't open database '%s'.  It may not be a database that your application recognizes, or the file may be corrupt.", a);
            return;
        }
        jet_free(db);
        return;
    }
    char *tmp = malloc(strlen(b) + 16);
    sprintf(tmp, "%s.lbdb.part", b);
    int r = mdb_import(a, tmp, err, sizeof err);
    if (!r) {
        sqlite3 *s = 0;
        r = sqlite3_open_v2(tmp, &s, SQLITE_OPEN_READWRITE, 0) != SQLITE_OK;
        if (!r) {
            jet_register(s);
            sqlite3_exec(s, want == 3 ? "UPDATE MSysLB_Props SET value = '3.0' WHERE name = 'Version'" : "UPDATE MSysLB_Props SET value = '4.0' WHERE name = 'Version'", 0, 0, 0);
            /* another sort order (the keys of the new file follow it), a new password */
            if (lcid) {
                char q[120];
                snprintf(q, sizeof q, "INSERT OR REPLACE INTO MSysLB_Props VALUES ('SortLCID', '%d')", lcid);
                sqlite3_exec(s, q, 0, 0, 0);
            }
            if (haspwd) {
                sqlite3_stmt *st = 0;
                if (sqlite3_prepare_v2(s, "INSERT OR REPLACE INTO MSysLB_Props VALUES ('Password', ?1)", -1, &st, 0) == SQLITE_OK) {
                    sqlite3_bind_text(st, 1, npw, -1, SQLITE_STATIC);
                    sqlite3_step(st);
                }
                sqlite3_finalize(st);
            }
            r = mdb_export(s, b, err, sizeof err);
        }
        sqlite3_close(s);
    }
    remove(tmp);
    free(tmp);
    if (r) dao_raise(3049, "DAO.DbEngine", "Can't open database '%s'.  It may not be a database that your application recognizes, or the file may be corrupt.", a);
}

#include "daoodbc.inc"

/* ---------------------------------------------------------------- other databases (IN 'file', links) */
/* the kind of a Connect: "" (Jet's own, Microsoft Access), "ODBC", or an installable ISAM (dBASE ...) */
static void connect_kind(const char *c, char *kind, int cap)
{
    const char *e = c ? strchr(c, ';') : 0;
    int n = c ? (e ? (int)(e - c) : (int)strlen(c)) : 0;
    while (n > 0 && c[0] == ' ') { c++; n--; }
    while (n > 0 && c[n - 1] == ' ') n--;
    if (n > 0 && strchr(c, '=') && (!e || strchr(c, '=') < e)) n = 0;     /* "DATABASE=..." first: Jet's own */
    snprintf(kind, (size_t)cap, "%.*s", n, c ? c : "");
    if (!strcasecmp(kind, "MS Access") || !strcasecmp(kind, "Jet")) kind[0] = 0;
}
static char *connect_db(const char *c)
{
    const char *p = c;
    while (p && *p) {
        while (*p == ';' || *p == ' ') p++;
        if (!strncasecmp(p, "database", 8)) {
            const char *q = p + 8;
            while (*q == ' ') q++;
            if (*q == '=') {
                q++;
                const char *e = strchr(q, ';');
                int n = e ? (int)(e - q) : (int)strlen(q);
                char *r = malloc((size_t)n + 1);
                memcpy(r, q, (size_t)n); r[n] = 0;
                return r;
            }
        }
        p = strchr(p, ';');
    }
    return strdup("");
}
/* PWD= of a Connect (malloc; "" none) */
static char *connect_pwd(const char *c)
{
    const char *p = c;
    while (p && *p) {
        while (*p == ';' || *p == ' ') p++;
        if (!strncasecmp(p, "pwd", 3)) {
            const char *q = p + 3;
            while (*q == ' ') q++;
            if (*q == '=') {
                q++;
                const char *e = strchr(q, ';');
                return strndup(q, e ? (size_t)(e - q) : strlen(q));
            }
        }
        p = strchr(p, ';');
    }
    return strdup("");
}
/* a Jet file with a password: the one of the Connect, or 3031 */
static int jet_pw_ok(const char *file, const char *connect, char **pw_out)
{
    char pw[128];
    if (pw_out) *pw_out = 0;
    if (mdb_password(file, pw, sizeof pw)) return 1;
    char *want = connect_pwd(connect);
    int ok = !*pw || !strcmp(pw, want);
    free(want);
    if (ok && pw_out) *pw_out = strdup(pw);
    return ok;
}

static int full_path(const char *p, char out[4096])
{
#ifdef _WIN32
    return _fullpath(out, p, 4096) != 0;
#else
    return realpath(p, out) != 0;
#endif
}
static int same_file(const char *a, const char *b)
{
#ifdef _WIN32
    return !strcasecmp(a, b);
#else
    return !strcmp(a, b);
#endif
}
int dao_ext_schema(ddb *d, const char *path, const char *connect, int *err, char *msg, int cap)
{
    char kind[64];
    connect_kind(connect, kind, sizeof kind);
    int iver, ik = *kind ? isam_kind(connect, &iver) : IK_NONE;
    if (!strcasecmp(kind, "ODBC") || (ik != IK_NONE && ik != IK_OTHER)) {
        /* a data source of ODBC: the file of the copies of its tables (daoodbc.inc); an installable ISAM (phase 28:
         * daoisam.inc) the same way */
        isam_jet35 = dao_jet35 || dao_v35_force || dao_v35 || d->dao35;
        osrc *o = strcasecmp(kind, "ODBC") ? isam_src_open(connect, path, "DAO.Database") : osrc_open(connect, "DAO.Database");
        if (!o) {
            *err = vb_err_number_pending();
            { const char *pt = vb_err_text_pending(); snprintf(msg, (size_t)cap, "%s", pt && *pt ? pt : vb_stoutf8(vb_err_description())); }
            vb_err_clear_pending();
            if (!*err) *err = 3146;
            return -1;
        }
        for (int i = 0; i < d->next; i++) if (d->ext[i].odbc == o) return i + 1;
        if (d->next >= DAO_MAXEXT) { *err = 3048; snprintf(msg, (size_t)cap, "Can't open any more databases."); return -1; }
        int n = d->next + 1;
        char sql[64]; snprintf(sql, sizeof sql, "ATTACH DATABASE ?1 AS \"lbext%d\"", n);
        sqlite3_stmt *st = 0;
        int rc = sqlite3_prepare_v2(d->db, sql, -1, &st, 0);
        if (rc == SQLITE_OK) { sqlite3_bind_text(st, 1, o->file, -1, SQLITE_STATIC); rc = sqlite3_step(st); sqlite3_finalize(st); }
        if (rc != SQLITE_DONE && rc != SQLITE_OK) { *err = 3146; snprintf(msg, (size_t)cap, "ODBC--call failed."); return -1; }
        snprintf(sql, sizeof sql, "PRAGMA \"lbext%d\".journal_mode = MEMORY", n);   /* (see daoodbc.inc) */
        sqlite3_exec(d->db, sql, 0, 0, 0);
        d->ext[d->next].file = strdup(o->file);
        d->ext[d->next++].odbc = o;
        if (!o->is && !d->remote) { d->remote = odbc_remote; d->remote_ctx = d; }
        return n;
    }
    if (*kind) {
        /* Btrieve, Lotus, HTML, Exchange ...: the installable ISAMs LinBASIC does not have (phase 28: Text, dBASE,
         * FoxPro, Excel and Paradox it has) */
        *err = 3170; snprintf(msg, (size_t)cap, "Could not find installable ISAM.");
        return -1;
    }
    if (!path || !*path) { *err = 3024; snprintf(msg, (size_t)cap, "Could not find file '%s'.", path ? path : ""); return -1; }
    char *file = native_path(path);
    if (!file_exists(file)) {
        free(file);
        *err = 3024; snprintf(msg, (size_t)cap, "Could not find file '%s'.", path);
        return -1;
    }
    /* the database itself */
    char *mine = native_path(d->name);
    char ra[4096], rb[4096];
    if (full_path(file, ra) && full_path(mine, rb) && same_file(ra, rb)) { free(file); free(mine); return 0; }
    free(mine);
    char *use = file;
    jlsess *xs = 0;                             /* (phase 27: the session of the Jet file, as the other programs see it) */
    if (mdb_is_jet(file)) {
        char *cp = jet_copy_path(file), rcp[4096];
        if (!full_path(cp, rcp)) snprintf(rcp, sizeof rcp, "%s", cp);
        free(cp);
        for (int i = 0; i < d->next; i++) if (same_file(d->ext[i].file, rcp)) { free(file); return i + 1; }
        xs = jl_attach_ext(d, file, path, err, msg, cap);
        if (!xs) { free(file); return -1; }
        use = jet_sqlite_copy(file, !jl_others(xs));
        if (!use) { jl_close(xs); free(file); *err = 3343; snprintf(msg, (size_t)cap, "Unrecognized database format '%s'.", path); return -1; }
        free(file);
    } else {
        char head[16] = { 0 };
        FILE *f = fopen(file, "rb");
        if (f) { if (fread(head, 1, 16, f) < 16) head[0] = 0; fclose(f); }
        if (memcmp(head, "SQLite format 3", 15)) {
            free(file);
            *err = 3343; snprintf(msg, (size_t)cap, "Unrecognized database format '%s'.", path);
            return -1;
        }
    }
    char real[4096];
    if (!full_path(use, real)) snprintf(real, sizeof real, "%s", use);
    for (int i = 0; i < d->next; i++)
        if (same_file(d->ext[i].file, real)) { free(use); jl_close(xs); return i + 1; }
    if (d->next >= DAO_MAXEXT) {
        free(use);
        jl_close(xs);
        *err = 3048; snprintf(msg, (size_t)cap, "Can't open any more databases.");
        return -1;
    }
    int n = d->next + 1;
    char sql[64]; snprintf(sql, sizeof sql, "ATTACH DATABASE ?1 AS \"lbext%d\"", n);
    sqlite3_stmt *st = 0;
    int rc = sqlite3_prepare_v2(d->db, sql, -1, &st, 0);
    if (rc == SQLITE_OK) {
        sqlite3_bind_text(st, 1, real, -1, SQLITE_STATIC);
        rc = sqlite3_step(st);
        sqlite3_finalize(st);
    }
    free(use);
    if (rc != SQLITE_DONE && rc != SQLITE_OK) {
        jl_close(xs);
        *err = 3051;
        snprintf(msg, (size_t)cap, "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", path);
        return -1;
    }
    d->ext[d->next].file = strdup(real);
    d->ext[d->next].mt = file_mtime(real, &d->ext[d->next].sz);
    d->next++;
    jl_attached(d, xs, n);                      /* (its triggers, its locks: phase 27) */
    return n;
}
int dao_ext_link(ddb *d, const char *connect, int *err, char *msg, int cap)
{
    char kind[64];
    connect_kind(connect, kind, sizeof kind);
    if (*kind) return dao_ext_schema(d, "", connect, err, msg, cap);
    char *path = connect_db(connect);
    int n = dao_ext_schema(d, path, connect, err, msg, cap);
    free(path);
    return n;
}
int dao_ext_table(ddb *d, int n, const char *table)
{
    osrc *o = ext_osrc(d, n);
    return o && n > 0 ? osrc_table(o, table) != 0 : 0;
}
int dao_ext_isam(ddb *d, int n)
{
    osrc *o = n > 0 ? ext_osrc(d, n) : 0;
    return o && o->is;
}
const char *dao_ext_connect(ddb *d, int n)
{
    osrc *o = n > 0 ? ext_osrc(d, n) : 0;
    return o ? o->connect : 0;
}
/* the callbacks of jet_translate */
static int ext_cb(void *ctx, const char *path, const char *connect, int *err, char *msg, int cap)
{
    return dao_ext_schema((ddb *)ctx, path, connect, err, msg, cap);
}
static int link_cb(void *ctx, const char *name, char *src, int cap, int *err, char *msg, int mcap)
{
    ddb *d = ctx;
    char con[1024];
    if (!schema_link(d, name, 0, 0, src, cap, con, sizeof con)) {
        src[0] = 0;
        if (dao_isam_db(d)) dao_isam_alias(d, name, src, cap);    /* (an ISAM's table by another name: phase 28) */
        return 0;
    }
    int n = dao_ext_link(d, con, err, msg, mcap);
    if (n == 0) { src[0] = 0; return 0; }       /* (a link to a table of the database itself) */
    return n;
}
static int tabcol_cb(void *ctx, int ext, const char *table, const char *col, int idx)
{
    ddb *d = ctx;
    char sq[300];
    if (ext > 0) snprintf(sq, sizeof sq, "SELECT type FROM \"lbext%d\".MSysLB_Fields WHERE tbl = ?1 %s", ext, col ? "AND name = ?2" : "ORDER BY ord LIMIT 1 OFFSET ?2");
    else snprintf(sq, sizeof sq, "SELECT type FROM MSysLB_Fields WHERE tbl = ?1 %s", col ? "AND name = ?2" : "ORDER BY ord LIMIT 1 OFFSET ?2");
    sqlite3_stmt *st = 0;
    int t = 0;
    if (!d || !d->db || sqlite3_prepare_v2(d->db, sq, -1, &st, 0) != SQLITE_OK) return 0;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_STATIC);
    if (col) sqlite3_bind_text(st, 2, col, -1, SQLITE_STATIC); else sqlite3_bind_int(st, 2, idx);
    if (sqlite3_step(st) == SQLITE_ROW) t = sqlite3_column_int(st, 0);
    sqlite3_finalize(st);
    return t;
}
void dao_translate_hooks(ddb *d, int on)
{
    jet_ext_fn = on ? ext_cb : 0;
    jet_link_fn = on ? link_cb : 0;
    jet_tabcol_fn = on ? tabcol_cb : 0;
    jet_ext_ctx = on ? d : 0;
}

static vbobj db_open(dws *w, const char *path, int exclusive, int ro, const char *connect)
{
    char kind[64];
    connect_kind(connect, kind, sizeof kind);
    if (!strcasecmp(kind, "ODBC")) return odbc_db_open(w, connect, ro);   /* a data source of ODBC (daoodbc.inc) */
    if (*kind) {
        /* Text, dBASE, FoxPro, Excel, Paradox: the installable ISAMs (phase 28, daoisam.inc); others: 3170 */
        int iver, ik = isam_kind(connect, &iver);
        isam_jet35 = dao_jet35 || dao_v35_force || dao_v35;
        if (ik != IK_NONE && ik != IK_OTHER) return isam_db_open(w, path, connect, ro);
        dao_raise(3170, "DAO.Workspace", "Could not find installable ISAM.");
        return 0;
    }
    char *file = native_path(path);
    if (!file_exists(file)) {
        free(file);
        dao_raise(3024, "DAO.Workspace", "Could not find file '%s'.", path);
        return 0;
    }
    ddb *d = db_new(w, path);
    free(d->connect); d->connect = strdup(connect ? connect : "");
    char head[16] = { 0 };
    FILE *f = fopen(file, "rb");
    if (f) { if (fread(head, 1, 16, f) < 16) head[0] = 0; fclose(f); }
    char *use = file;
    int jet = mdb_is_jet(file);
    char *jetpw = 0;
    if (jet) dtx_recover(file);                 /* (Phase 54: a transaction that ended between its two phases) */
    if (jet && !jet_pw_ok(file, connect, &jetpw)) {
        free(file);
        vb_orelease((vbobj)d);
        dao_raise(3031, "DAO.Workspace", "Not a valid password.");
        return 0;
    }
    if (jet && jl_attach(d, file, path, w, exclusive, ro)) {   /* the other programs that have it open */
        free(file); free(jetpw);
        vb_orelease((vbobj)d);
        return 0;
    }
    if (jet) {
        /* a Jet file: read through its SQLite copy (made again when the .mdb is newer) */
        jl_mutex(JS(d), 1);
        char *copy = jet_sqlite_copy(file, !dao_jl_others(d->jl));
        jl_mutex(JS(d), 0);
        if (!copy) {
            free(file);
            vb_orelease((vbobj)d);
            dao_raise(3343, "DAO.Workspace", "Unrecognized database format '%s'.", path);
            return 0;
        }
        use = copy;
        d->version = jet == 3 ? 30 : 40;
    } else if (memcmp(head, "SQLite format 3", 15)) {
        free(file);
        vb_orelease((vbobj)d);
        dao_raise(3343, "DAO.Workspace", "Unrecognized database format '%s'.", path);
        return 0;
    }
    int rc = db_connect(d, use, ro, 0);
    if (use != file) free(use);
    free(file);
    if (rc != SQLITE_OK) {
        vb_orelease((vbobj)d);
        dao_raise(3051, "DAO.Workspace", "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", path);
        return 0;
    }
    if (!ro) schema_init(d);
    if (!jet) read_version(d);
    else db_order(d);                           /* (before jetbase: its REINDEX is not a change of the file) */
    jl_connected(d);
    if (jet && !ro) {
        d->jetfile = native_path(path);
        d->jetbase = sqlite3_total_changes64(d->db);
        d->jetpw = jetpw; jetpw = 0;
        d->exclusive = exclusive;
        jet_track(d);
        rep_attach(d);                          /* (Phase 42: a replica's changes tracked) */
    }
    free(jetpw);
    if (jet) {                                   /* phase 39: workgroup security of the .mdb */
        char *mp = native_path(path);
        if (sec_pending_user) { free(d->secuser); d->secuser = strdup(sec_pending_user); }
        sec_db_note_mdb(d, mp);
        free(mp);
        if (sec_db_open_check(d, path)) {
            sec_db_free(d);
            d->closed = 1;
            vb_orelease((vbobj)d);
            return 0;
        }
    }
    coll_add(w->dbs, (vbobj)d);
    vb_orelease((vbobj)d);
    return (vbobj)d;
}

static void db_close(ddb *d)
{
    if (d->closed) return;
    if (dtx_close_later(d)) return;             /* (enlisted in a transaction of COM+: closed at its end) */
    while (d->rss->n) rs_close((drs *)vb_oid(d->rss->items[0]));
    if (!d->trans && sqlite3_get_autocommit(d->db)) {
        /* (an error of the flush is not raised by Close; an error raised before stays) */
        vb_i32 save = vb_errpend;
        dao_isam_flush(d);
        if (vb_errpend && !save) vb_err_clear_pending();
    }
    dao_isam_closed(d);
    jl_before_close(d);
    if (d->trans) sqlite3_exec(d->db, "ROLLBACK", 0, 0, 0);
    if (!sqlite3_get_autocommit(d->db)) sqlite3_exec(d->db, "ROLLBACK", 0, 0, 0);   /* (a transaction not committed) */
    db_export(d);
    sqlite3_close_v2(d->db);
    d->db = 0;
    d->closed = 1;
    jl_detach(d);
    ext_export(d);
    jl_detach_ext(d);
    jet_untrack(d);
    dws *w = (dws *)d->ws;
    if (w) for (int i = 0; i < w->dbs->n; i++) if (vb_oid(w->dbs->items[i]) == (vbobj)d) { vb_oaddref((vbobj)d); coll_remove(w->dbs, i); vb_orelease((vbobj)d); break; }
}

static void db_clear(vbobj o)
{
    ddb *d = (ddb *)o;
    if (!d->closed && d->db) {
        jl_before_close(d);
        db_export(d);
        sqlite3_close_v2(d->db); d->db = 0;
        ext_export(d);
    }
    jl_detach(d);
    jl_detach_ext(d);
    jet_untrack(d);
    free(d->name); free(d->file); free(d->connect); free(d->jetfile); free(d->jetpw); free(d->secuser); sec_db_clear(d);
    for (int i = 0; i < d->next; i++) free(d->ext[i].file);
    d->next = 0;
    if (d->tds) vb_orelease((vbobj)d->tds);
    if (d->qds) vb_orelease((vbobj)d->qds);
    if (d->rels) vb_orelease((vbobj)d->rels);
    if (d->rss) vb_orelease((vbobj)d->rss);
}

static int is_select(const char *s)
{
    while (*s && (isspace((unsigned char)*s) || *s == '(')) s++;
    return !strncasecmp(s, "select", 6) || !strncasecmp(s, "parameters", 10);
}

/* an INSERT that names the counter of the table in its columns (VB6 oracle d_ado1) */
static int insert_names_counter(ddb *d, const char *table, const char *sql)
{
    sqlite3_stmt *st = 0;
    int r = 0;
    if (sqlite3_prepare_v2(d->db, "SELECT name FROM MSysLB_Fields WHERE tbl = ?1 AND (attrs & 16) <> 0", -1, &st, 0) != SQLITE_OK) return 0;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_STATIC);
    if (sqlite3_step(st) == SQLITE_ROW) {
        char q[300];
        snprintf(q, sizeof q, "\"%s\"", (const char *)sqlite3_column_text(st, 0));
        const char *open = strchr(sql, '('), *vals = strstr(sql, ") VALUES");
        if (!vals) vals = strstr(sql, ") SELECT");
        const char *hit = open ? strcasestr(open, q) : 0;
        r = hit && vals && hit < vals;
    }
    sqlite3_finalize(st);
    return r;
}

/* Execute: an action query (or DDL); the changes of the copies of ISAMs written to their files (phase 28) */
static int db_execute2(ddb *d, const char *sql, int options, vbobj qd, long *affected);
static long dao_last_affected = 0;              /* the RecordsAffected of the last statement that did not fail */
static int db_execute(ddb *d, const char *sql, int options, vbobj qd, long *affected)
{
    int r = db_execute2(d, sql, options, qd, affected);
    if (!r && dao_isam_flush(d)) return -1;
    if (!r) dao_last_affected = *affected;
    return r;
}
static int db_execute2(ddb *d, const char *sql, int options, vbobj qd, long *affected)
{
    *affected = 0;
    {   /* pass-through: the SQL to the data source of ODBC as it is (RecordsAffected 0, as Jet gives it) */
        dqd *pq = qd ? (dqd *)vb_oid(qd) : 0;
        osrc *po = 0;
        if (pq && pq->connect && !strncasecmp(pq->connect, "ODBC", 4) && !(po = qd_osrc(qd))) return -1;
        if (!po && (options & dbSQLPassThrough) && d->odbc && !((osrc *)d->odbc)->is) po = (osrc *)d->odbc;
        if (po) return odbc_pt_exec(po, sql, "DAO.QueryDef");
    }
    char real[256];
    const char *text = sql;
    char *saved = 0;
    if (!is_select(sql) && schema_has_table(d, sql, real, sizeof real) == 2) {
        /* the name of a saved action query */
        sqlite3_stmt *st = 0;
        if (sqlite3_prepare_v2(d->db, "SELECT sql FROM MSysLB_Queries WHERE name = ?1", -1, &st, 0) == SQLITE_OK) {
            sqlite3_bind_text(st, 1, real, -1, SQLITE_STATIC);
            if (sqlite3_step(st) == SQLITE_ROW) saved = strdup((const char *)sqlite3_column_text(st, 0));
            sqlite3_finalize(st);
        }
        if (saved) text = saved;
    }
    const char *params[64]; int np = 0;
    static char pbuf[64][256];
    if (qd) {
        dqd *q = (dqd *)vb_oid(qd);
        for (int k = 0; k < q->params->n && np < 63; k++) {
            const char *pn = ((dpar *)q->params->items[k])->name;
            size_t pl = strlen(pn);
            (void)pl; dao_param_plain(pn, pbuf[np], 256); pn = pbuf[np];
            params[np++] = pn;
        }
    }
    params[np] = 0;
    jsql j;
    if (dao_translate(d, text, &j, np ? params : 0) < 0) {
        dao_raise(j.err, "DAO.Database", "%s", j.errmsg);
        jsql_free(&j); free(saved);
        return -1;
    }
    free(saved);
    if (odbc_before(d, &j)) { jsql_free(&j); return -1; }   /* the tables of ODBC it names: their rows again */
    char extq[32] = "";
    if (j.table_ext > 0 && !j.table_src) snprintf(extq, sizeof extq, "lbext%d", j.table_ext);
    int r = 0;
    if (j.kind >= J_CREATE_TABLE && j.kind <= J_DROP_CONSTRAINT) {
        if (d->ro) { dao_raise(3027, "DAO.Database", "Cannot update.  Database or object is read-only."); jsql_free(&j); return -1; }
        if (rep_ddl_check(d, j.table, j.kind == J_CREATE_TABLE)) { jsql_free(&j); return -1; }   /* (Phase 42) */
        r = schema_ddl(d, &j);
        jsql_free(&j);
        /* (DDL on an ISAM: RecordsAffected the engine's last, of any database (VB6 oracle DEV-28 i8: 150 after a SELECT
         * INTO of 150 rows elsewhere); on a Jet database it stays as it was, VB6 oracle DEV-28 i1, i5) */
        if (!r) *affected = dao_isam_db(d) ? (d->ado ? 0 : dao_last_affected) : d->affected;   /* (ADO: 0, VB6 oracle i13) */
        return r ? -1 : 0;
    }
    if ((j.kind == J_SELECT || j.kind == J_TRANSFORM) && j.returns) {
        jsql_free(&j);
        dao_raise(3065, "DAO.Database", "Cannot execute a select query.");
        return -1;
    }
    if (d->ro) { dao_raise(3027, "DAO.Database", "Cannot update.  Database or object is read-only."); jsql_free(&j); return -1; }
    /* the table of an INSERT / UPDATE / DELETE must exist */
    int has_table = 1;
    if (j.table) {
        schema_qualify(extq);                   /* a table of another database: there */
        has_table = schema_has_table(d, j.table_ext == 0 && j.table_src ? j.table_src : j.table, real, sizeof real) == 1;
        schema_qualify(0);
    }
    if (has_table && j.table && (j.kind == J_INSERT || j.kind == J_UPDATE || j.kind == J_DELETE)) {
        /* (Jet 3.5 Visual FoxPro, Paradox without a key: VB6 oracle DEV-28 i4, i8) */
        char rm[256];
        int rk = j.kind == J_INSERT ? 0 : j.kind == J_UPDATE ? 1 : 2;
        int re = dao_isam_roerr(d, j.table, rk, rm, sizeof rm);     /* (the name: a link's too) */
        if (!re && j.table_src) re = dao_isam_roerr(d, j.table_src, rk, rm, sizeof rm);
        if (re) { dao_raise(re, "DAO.Database", "%s", rm); jsql_free(&j); return -1; }
    }
    if (!has_table) {
        if (j.kind == J_INSERT && !d->odbc && !dao_jet35) dao_raise(3192, "DAO.Database", "Could not find output table '%s'.", j.table);
        else dao_raise(3078, "DAO.Database", "The Microsoft Jet database engine cannot find the input table or query '%s'.  Make sure it exists and that its name is spelled correctly.", j.table);
        jsql_free(&j);
        return -1;
    }
    /* the parameter values */
    vbvar *vals = calloc((size_t)(j.nbinds ? j.nbinds : 1), sizeof(vbvar));
    int missing = 0;
    for (int i = 0; i < j.nbinds; i++) {
        int ok = 0;
        if (qd) {
            dqd *q = (dqd *)vb_oid(qd);
            int k = coll_find(q->params, j.binds[i]);
            if (k >= 0 && ((dpar *)q->params->items[k])->value.vt != VT_EMPTY) { vals[i] = ((dpar *)q->params->items[k])->value; ok = 1; }
        }
        if (!ok) missing++;
    }
    if (missing) {
        dao_raise(3061, "DAO.Database", "Too few parameters. Expected %d.", missing);
        free(vals); jsql_free(&j);
        return -1;
    }
    jbuf s = { 0 };
    if (dao_odbc_into(d, &j)) {                 /* SELECT ... INTO a table of a data source of ODBC */
        long n = dao_odbc_select_into(d, &j, vals);
        free(vals); jsql_free(&j);
        if (n < 0) return -1;
        *affected = n;
        return 0;
    }
    if (j.into) {
        /* SELECT ... INTO t: the new table has the types of the columns */
        char intoq[32] = "";
        if (j.into_ext > 0) snprintf(intoq, sizeof intoq, "lbext%d", j.into_ext);
        schema_qualify(intoq);
        int exists = schema_has_table(d, j.into, real, sizeof real);
        schema_qualify(0);
        if (exists) {
            dao_raise(3010, "DAO.Database", "Table '%s' already exists.", j.into);
            free(vals); jsql_free(&j);
            return -1;
        }
        sqlite3_stmt *st = 0;
        int rc = sqlite3_prepare_v2(d->db, j.sql, -1, &st, 0);
        if (rc != SQLITE_OK) { dao_raise_sqlite(d, rc, "DAO.Database"); free(vals); jsql_free(&j); return -1; }
        dtd *t = tabledef_new(j.into);
        for (int i = 0; i < sqlite3_column_count(st); i++) {
            int size, attrs;
            int type = jet_decl_type(sqlite3_column_decltype(st, i), &size, &attrs);
            rcol c; memset(&c, 0, sizeof c);
            const char *tn = sqlite3_column_table_name(st, i), *on = sqlite3_column_origin_name(st, i);
            const char *dn = sqlite3_column_database_name(st, i);
            schema_qualify(dn && !strncmp(dn, "lbext", 5) ? dn : 0);
            if (tn && on && schema_field_info(d, tn, on, &c)) { type = c.type; size = c.size; }
            schema_qualify(0);
            free(c.defval);
            if (!type) type = dbText, size = 255;
            dfld *f = field_new(FK_TABLE, (vbobj)t, sqlite3_column_name(st, i), type, size);
            if (c.autoinc) {}                   /* a counter becomes a Long */
            f->allowzero = 2;
            coll_add(t->fields, (vbobj)f); vb_orelease((vbobj)f);
        }
        sqlite3_finalize(st);
        if (j.into_ext > 0) {
            /* the table in the other database: made there (its own connection), filled through this one */
            ddb *x = db_new((dws *)d->ws, d->ext[j.into_ext - 1].file);
            r = db_connect(x, d->ext[j.into_ext - 1].file, 0, 0) != SQLITE_OK;
            if (r) dao_raise(3051, "DAO.Database", "The Microsoft Jet database engine cannot open the file '%s'.  It is already opened exclusively by another user, or you need permission to view its data.", d->ext[j.into_ext - 1].file);
            else { schema_init(x); r = schema_create_table(x, t); }
            if (x->db) sqlite3_close_v2(x->db);
            x->db = 0; x->closed = 1;
            vb_orelease((vbobj)x);
        } else r = schema_create_table(d, t);
        vb_orelease((vbobj)t);
        if (r) { free(vals); jsql_free(&j); return -1; }
        jb_s(&s, "INSERT INTO ");
        if (j.into_ext > 0) jb_f(&s, "\"lbext%d\".", j.into_ext);
        jb_qid(&s, j.into, -1); jb_s(&s, " "); jb_s(&s, j.sql);
    } else jb_s(&s, j.sql);
    dao_jl_prepare(d, (options & dbFailOnError) != 0);   /* phase 27: tables other programs deny, rows they locked */
    if (j.table && !extq[0] && dao_deny_state(d->jl, real, 1, "DAO.Database")) { jb_free(&s); free(vals); jsql_free(&j); return -1; }
    ocap cap;
    ocap_begin(d, &j, &cap);                    /* a table of ODBC: its changes logged, to go to the server */
    sqlite3_stmt *st = 0;
    int rc = sqlite3_prepare_v2(d->db, s.p, -1, &st, 0);
    jb_free(&s);
    if (rc != SQLITE_OK) { ocap_end(d, &cap, 0, ""); dao_raise_sqlite(d, rc, "DAO.Database"); free(vals); jsql_free(&j); return -1; }
    for (int i = 0; i < j.nbinds; i++) jet_bind(st, i + 1, vals[i], 0);
    free(vals);
    long long t0 = jl_now_ms();
    rc = sqlite3_step(st);
    jl_trace("execute", t0);
    /* a row of a page another program locked (dbFailOnError): the statement again, LockRetry times (phase 27) */
    for (long tries = 0; rc != SQLITE_DONE && tries < jl_get(1); tries++) {
        const char *m = sqlite3_errmsg(d->db);
        if (strncmp(m, "LBJ3260", 7) && strncmp(m, "LBJ3188", 7)) break;
        sqlite3_reset(st);
        jl_sleep(jl_get(2));
        dao_jl_prepare(d, (options & dbFailOnError) != 0);
        rc = sqlite3_step(st);
    }
    if (rc == SQLITE_DONE) *affected = sqlite3_changes(d->db);
    char emsg[1024]; int enr = 0, lbj = 0;
    if (rc != SQLITE_DONE) { lbj = !strncmp(sqlite3_errmsg(d->db), "LBJ", 3); enr = jet_sqlite_error(d->db, rc, emsg, sizeof emsg); }
    sqlite3_finalize(st);
    if (cap.on && ocap_end(d, &cap, rc == SQLITE_DONE, d->odbc && !j.table_src ? "???" : j.table)) { *affected = 0; jsql_free(&j); return -1; }
    if (rc != SQLITE_DONE) {
        if (j.kind == J_INSERT && !j.table_ext && !insert_names_counter(d, real, j.sql))
            schema_counter_bump(d, real);       /* Jet used up the counter value (not when the INSERT gave it) */
        int fail = (options & dbFailOnError) || !((rc & 0xff) == SQLITE_CONSTRAINT) || lbj;
        if (fail) { dao_raise(enr, "DAO.Database", "%s", emsg); jsql_free(&j); return -1; }
    }
    jsql_free(&j);
    return 0;
}

#include "dtx.inc"                             /* Phase 54: the transactions of COM+ */

/* ---------------------------------------------------------------- for ADO (ado.c) */
/* a database file opened as DAO opens it: the Database (borrowed: Workspaces(0).Databases keeps it) or 0 */
vbobj dao_open_path(const char *path, int ro, const char *pwd)
{
    jbuf c = { 0 };
    if (pwd && *pwd) { jb_s(&c, ";PWD="); jb_s(&c, pwd); }
    vbobj d = db_open((dws *)vb_oid(dao_workspace0()), path, 0, ro, c.p ? c.p : "");
    jb_free(&c);
    return d;
}
/* ADO's (a Connection of Jet OLEDB): its own session (the user "Admin"); Mode adModeShareExclusive, ...DenyWrite */
vbobj dao_open_path_ado(const char *path, int ro, const char *pwd, int excl, int denywrite, const char *ext)
{
    jbuf c = { 0 };
    /* Jet OLEDB's Extended Properties: an installable ISAM ("dBASE IV", "Excel 8.0;HDR=Yes": phase 28, VB6 oracle
     * DEV-28 i13), the Connect of DAO */
    if (ext && *ext) { jb_s(&c, ext); if (!strchr(ext, ';')) jb_s(&c, ";"); }
    if (pwd && *pwd) { jb_s(&c, ";PWD="); jb_s(&c, pwd); }
    open_engine = 1; open_denywrite = denywrite;
    vbobj d = db_open((dws *)vb_oid(dao_workspace0()), path, excl, ro, c.p ? c.p : "");
    open_engine = 0; open_denywrite = 0;
    if (d) DB(d)->ado = 1;
    jb_free(&c);
    return d;
}
/* a database in memory (a recordset of ADO without a connection): an owned reference */
vbobj dao_memory_db(void)
{
    ddb *d = db_new((dws *)vb_oid(dao_workspace0()), "");
    if (db_connect(d, ":memory:", 0, 1) != SQLITE_OK) { vb_orelease((vbobj)d); return 0; }
    d->ws = 0;
    schema_init(d);
    return (vbobj)d;
}
int dao_execute_qd(ddb *d, const char *sql, vbobj qd, long *affected)
{
    return db_execute(d, sql, dbFailOnError, qd, affected);
}
void dao_db_close(vbobj o) { db_close((ddb *)vb_oid(o)); }
void dao_db_export(vbobj o) { db_export((ddb *)vb_oid(o)); }

static vbvar db_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    ddb *d = (ddb *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    (void)0;
    dao_src = "DAO.Database";
    /* (Close of a closed database too: 3420, VB6 oracle DEV-53 p13) */
    if (d->closed) { dao_raise(3420, "DAO.Database", "Object invalid or no longer set."); return vb_v_empty(); }
    if (!strcmp(name, "tabledefs") || !strcmp(name, "")) {
        if (argc == 0) return dao_retobj((vbobj)d->tds);
        int f2;
        return coll_member((vbobj)d->tds, "item", kind, argc, argv, &f2);
    }
    if (!strcmp(name, "querydefs")) {
        if (argc == 0) return dao_retobj((vbobj)d->qds);
        int f2; return coll_member((vbobj)d->qds, "item", kind, argc, argv, &f2);
    }
    if (!strcmp(name, "relations")) {
        if (argc == 0) return dao_retobj((vbobj)d->rels);
        int f2; return coll_member((vbobj)d->rels, "item", kind, argc, argv, &f2);
    }
    if (!strcmp(name, "recordsets")) {
        if (argc == 0) return dao_retobj((vbobj)d->rss);
        int f2; return coll_member((vbobj)d->rss, "item", kind, argc, argv, &f2);
    }
    if (!strcmp(name, "properties")) return props_get(o, kind, argc, argv);
    if (!strcmp(name, "containers")) {
        dcoll *c = coll_new(C_CONTAINERS, 0);
        c->loaded = 1;
        static const char *const CN[] = { "Databases", "Tables", "Relations", "Scripts", "SysRel", "Forms", "Modules", "Reports", 0 };
        for (int i = 0; CN[i]; i++) { const char *cn = !strcmp(CN[i],"Tables")?"Tables":!strcmp(CN[i],"Relations")?"Relationships":CN[i]; vbobj co = sec_cont_new(o, cn); coll_add(c, co); vb_orelease(co); }
        if (argc == 0) { vbvar v = dao_retobj((vbobj)c); vb_orelease((vbobj)c); return v; }
        int f2; vbvar v = coll_member((vbobj)c, "item", kind, argc, argv, &f2); vb_orelease((vbobj)c); return v;
    }
    if (!strcmp(name, "name")) return dao_vstr(d->name);
    if (!strcmp(name, "connect")) { if (set) { free(d->connect); d->connect = dao_strdup_v(argv[argc - 1]); return vb_v_empty(); } return dao_vstr(d->connect); }
    if (!strcmp(name, "updatable")) return vb_v_bool(d->ro || dao_isam_rodb(d) ? 0 : -1);
    if (!strcmp(name, "version")) { char v[8]; snprintf(v, sizeof v, "%d.0", d->version / 10); return dao_vstr(v); }
    if (!strcmp(name, "recordsaffected")) return vb_v_l((vb_i32)d->affected);
    if (!strcmp(name, "transactions")) return vb_v_bool(-1);
    if (!strcmp(name, "collatingorder")) return vb_v_l(db_sort(d));
    if (!strcmp(name, "querytimeout")) return vb_v_i(60);
    if (!strcmp(name, "replicaid") || !strcmp(name, "designmasterid") || !strcmp(name, "makereplica") ||
        !strcmp(name, "synchronize") || !strcmp(name, "populatepartial")) {       /* Phase 42 (daorep.inc) */
        int f2;
        return rep_db_member(d, name, set, argc, argv, &f2);
    }
    if (!strcmp(name, "close")) { db_close(d); return vb_v_empty(); }
    if (!strcmp(name, "execute")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (sec_db_check_sql(d, dao_str(argv[0]), "DAO.Database")) return vb_v_empty();   /* phase 39 */
        long n;
        if (db_execute(d, dao_str(argv[0]), along(argc, argv, 1, 0), 0, &n) == 0) d->affected = n;
        else d->affected = 0;
        return vb_v_empty();
    }
    if (!strcmp(name, "openrecordset")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (sec_db_check_sql(d, dao_str(argv[0]), "DAO.Database")) return vb_v_empty();   /* phase 39 */
        vbobj r = rs_open(d, dao_str(argv[0]), along(argc, argv, 1, 0), along(argc, argv, 2, 0), along(argc, argv, 3, 0), 0, 0, 0);
        return r ? dao_retobj(r) : vb_v_empty();
    }
    if (!strcmp(name, "createtabledef")) {
        dtd *t = tabledef_new(dao_missing(argc, argv, 0) ? "" : dao_str(argv[0]));
        t->db = o; vb_oaddref(o);
        t->attrs = along(argc, argv, 1, 0);
        if (!dao_missing(argc, argv, 2)) { free(t->srcname); t->srcname = dao_strdup_v(argv[2]); }
        if (!dao_missing(argc, argv, 3)) { free(t->connect); t->connect = dao_strdup_v(argv[3]); }
        vbvar v = dao_retobj((vbobj)t);
        vb_orelease((vbobj)t);
        return v;
    }
    if (!strcmp(name, "createquerydef")) {
        const char *nm = dao_missing(argc, argv, 0) ? "" : dao_str(argv[0]);
        const char *sql = dao_missing(argc, argv, 1) ? "" : dao_str(argv[1]);
        int temp = !*nm;
        if (!temp && d->odbc) {                 /* a database of ODBC keeps no queries */
            dao_raise(3251, "DAO.QueryDefs", "Operation is not supported for this type of object.");
            return vb_v_empty();
        }
        if (!temp) {
            coll_load(d->qds);
            if (coll_find(d->qds, nm) >= 0 || schema_has_table(d, nm, 0, 0)) {
                dao_raise(3012, "DAO.QueryDefs", "Object '%s' already exists.", nm);
                return vb_v_empty();
            }
        }
        char *pretty = *sql ? jet_pretty_sql(sql) : strdup("");
        dqd *q = querydef_new(o, temp ? "#Temporary QueryDef#" : nm, pretty);
        free(pretty);
        q->temp = temp;
        if (*sql) {
            jsql j;
            if (jet_translate(sql, &j, 0) < 0 && j.err != 3061) {
                dao_raise(j.err, "DAO.Database", "%s", j.errmsg);
                jsql_free(&j);
                vb_orelease((vbobj)q);
                return vb_v_empty();
            }
            jsql_free(&j);
        }
        if (!temp) {                            /* (a QueryDef with a name is appended at once, its SQL or not) */
            if (schema_save_query(d, q, 0)) { vb_orelease((vbobj)q); return vb_v_empty(); }
            q->appended = 1;
            coll_load(d->qds);
            coll_add(d->qds, (vbobj)q);
        }
        vbvar v = dao_retobj((vbobj)q);
        vb_orelease((vbobj)q);
        return v;
    }
    if (!strcmp(name, "createrelation")) {
        drel *r = relation_new(dao_missing(argc, argv, 0) ? "" : dao_str(argv[0]), dao_missing(argc, argv, 1) ? "" : dao_str(argv[1]),
                               dao_missing(argc, argv, 2) ? "" : dao_str(argv[2]), along(argc, argv, 3, 0));
        r->db = o; vb_oaddref(o);
        vbvar v = dao_retobj((vbobj)r);
        vb_orelease((vbobj)r);
        return v;
    }
    if (!strcmp(name, "createproperty")) return prop_create(o, argc, argv);
    if (!strcmp(name, "newpassword")) {
        /* NewPassword Old, New of a Jet file: an exclusive Open, the old one, at most 20 characters (VB6 oracle
         * d_jetpw); written to the file at once */
        if (!d->jetfile || d->closed) return vb_v_empty();
        char *old = strdup(argc > 0 ? dao_str(argv[0]) : ""), *nw = strdup(argc > 1 ? dao_str(argv[1]) : "");
        uint16_t *w;
        int n = jet_utf8_to_utf16(nw, &w);
        free(w);
        if (!d->exclusive) dao_raise(3621, "DAO.Database", "Cannot change password on a shared open database.");
        else if (strcmp(old, d->jetpw ? d->jetpw : "") || n > 20) dao_raise(3031, "DAO.Database", "Not a valid password.");
        else {
            sqlite3_stmt *st = 0;
            if (sqlite3_prepare_v2(d->db, "INSERT OR REPLACE INTO MSysLB_Props VALUES ('Password', ?1)", -1, &st, 0) == SQLITE_OK) {
                sqlite3_bind_text(st, 1, nw, -1, SQLITE_STATIC);
                sqlite3_step(st);
            }
            sqlite3_finalize(st);
            free(d->jetpw); d->jetpw = strdup(nw);
            d->jetbase = -1;
            db_export(d);
        }
        free(old); free(nw);
        return vb_v_empty();
    }
    {                                           /* DAO 2.x: CreateDynaset ... (phase 43, daocompat.inc) */
        int f2; vbvar cv = compat_member(o, d, name, kind, argc, argv, &f2);
        if (f2) return cv;
    }
    *found = 0;
    return vb_v_empty();
}

static int db_append_tabledef(ddb *d, dtd *t)
{
    if (dao_check_db(d, "DAO.TableDefs")) return -1;
    if (t->appended) { dao_raise(3367, "DAO.TableDefs", "Cannot append. An object with that name already exists in the collection."); return -1; }
    if (!t->db) { t->db = (vbobj)d; vb_oaddref((vbobj)d); }
    if ((t->connect && *t->connect) || (t->srcname && *t->srcname)) return schema_create_link(d, t) ? -1 : 0;
    if (d->odbc) return dao_odbc_create_table(d, t) ? -1 : 0;     /* a database of ODBC: on the server */
    return schema_create_table(d, t) ? -1 : 0;
}
static int db_append_querydef(ddb *d, dqd *q)
{
    if (dao_check_db(d, "DAO.QueryDefs")) return -1;
    if (q->appended) { dao_raise(3367, "DAO.QueryDefs", "Cannot append. An object with that name already exists in the collection."); return -1; }
    if (!*q->name || q->temp) { dao_raise(3219, "DAO.QueryDefs", "Invalid operation."); return -1; }
    if (schema_save_query(d, q, 0)) return -1;
    q->appended = 1;
    return 0;
}
static int db_append_relation(ddb *d, drel *r)
{
    if (dao_check_db(d, "DAO.Relations")) return -1;
    if (schema_create_relation(d, r)) return -1;
    if (!r->db) { r->db = (vbobj)d; vb_oaddref((vbobj)d); }
    return 0;
}

/* ---------------------------------------------------------------- TableDef */
static void tabledef_clear(vbobj o)
{
    dtd *t = (dtd *)o;
    free(t->name); free(t->connect); free(t->srcname); free(t->vrule); free(t->vtext);
    if (t->fields) vb_orelease((vbobj)t->fields);
    if (t->indexes) vb_orelease((vbobj)t->indexes);
    if (t->db) vb_orelease(t->db);
}

static int tabledef_append_field(dtd *t, dfld *f)
{
    if (f->fk != FK_TABLE && f->fk != 0) { dao_raise(3219, "DAO.Fields", "Invalid operation."); return -1; }
    if (!f->type) { dao_raise(3259, "DAO.Fields", "Invalid field data type."); return -1; }
    if (!*f->name) { dao_raise(3264, "DAO.Fields", "No field defined--cannot append TableDef or Index."); return -1; }
    if (t->appended) {
        if (DB(t->db)->odbc ? dao_odbc_add_field(DB(t->db), t->name, f) : schema_add_field(DB(t->db), t->name, f)) return -1;
    }
    if (f->owner != (vbobj)t) { if (f->owner) vb_orelease(f->owner); f->owner = (vbobj)t; vb_oaddref((vbobj)t); }
    f->ord = t->fields->n;
    return 0;
}
static int tabledef_append_index(dtd *t, dix *ix)
{
    if (t->appended) {
        if (DB(t->db)->odbc ? dao_odbc_create_index(DB(t->db), t->name, ix) : schema_create_index(DB(t->db), t->name, ix)) return -1;
    }
    if (!ix->td) { ix->td = (vbobj)t; vb_oaddref((vbobj)t); }
    if (ix->primary) { ix->unique = 1; ix->required = 1; }
    return 0;
}

static vbvar tabledef_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    dtd *t = (dtd *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    dao_src = "DAO.TableDef";
    if (t->db && DB(t->db)->closed) { dao_raise(3420, "DAO.TableDef", "Object invalid or no longer set."); return vb_v_empty(); }
    if (!strcmp(name, "fields") || !strcmp(name, "")) {
        t->fields->loaded = 1;
        if (argc == 0) return dao_retobj((vbobj)t->fields);
        int f2; return coll_member((vbobj)t->fields, "item", kind, argc, argv, &f2);
    }
    if (!strcmp(name, "indexes")) {
        t->indexes->loaded = 1;
        if (argc == 0) return dao_retobj((vbobj)t->indexes);
        int f2; return coll_member((vbobj)t->indexes, "item", kind, argc, argv, &f2);
    }
    if (!strcmp(name, "name")) {
        if (set) {
            char *nn = dao_str(argv[argc - 1]);
            if (t->appended) {
                ddb *d = DB(t->db);
                if (rep_ddl_check(d, t->name, 0)) return vb_v_empty();     /* (a replica that is not the Design Master: 3452) */
                if (schema_rename_table(d, t->name, nn)) return vb_v_empty();
            }
            free(t->name); t->name = strdup(nn);
            return vb_v_empty();
        }
        return dao_vstr(t->name);
    }
    if (!strcmp(name, "attributes")) { if (set) { t->attrs = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_l(t->attrs); }
    if (!strcmp(name, "updatable")) return vb_v_bool(t->attrs & (dbSystemObject | dbAttachedTable | dbAttachedODBC) || (t->db && dao_isam_rodb(DB(t->db))) ? 0 : -1);
    if (!strcmp(name, "recordcount")) {
        if (!t->appended || (t->attrs & (dbSystemObject | dbAttachedTable | dbAttachedODBC))) return vb_v_l(t->appended ? 0 : -1);
        ddb *d = DB(t->db);
        jbuf s = { 0 };
        jb_s(&s, "SELECT count(*) FROM "); jb_qid(&s, t->name, -1);
        sqlite3_stmt *st = 0;
        vb_i32 n = 0;
        if (sqlite3_prepare_v2(d->db, s.p, -1, &st, 0) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW) n = sqlite3_column_int(st, 0);
        sqlite3_finalize(st);
        jb_free(&s);
        return vb_v_l(n);
    }
    if (!strcmp(name, "connect") || !strcmp(name, "sourcetablename") || !strcmp(name, "validationrule") || !strcmp(name, "validationtext")) {
        char **p = name[0] == 'c' ? &t->connect : name[0] == 's' ? &t->srcname : name[10] == 'r' ? &t->vrule : &t->vtext;
        if (set) {
            free(*p); *p = dao_strdup_v(argv[argc - 1]);
            if (name[0] == 'v' && t->appended && t->db && !DB(t->db)->closed && !DB(t->db)->odbc)   /* kept in the database (and its .mdb) */
                schema_set_meta(DB(t->db), t->name, 0, name[10] == 'r' ? "vrule" : "vtext", *p ? *p : "", 0, 0);
            return vb_v_empty();
        }
        return dao_vstr(*p);
    }
    if (!strcmp(name, "datecreated")) return vb_v_date(t->created);
    if (!strcmp(name, "lastupdated")) return vb_v_date(t->updated);
    if (!strcmp(name, "conflicttable") || !strcmp(name, "replicafilter")) {    /* Phase 42 (daorep.inc) */
        int f2;
        return rep_td_member(t, name, set, argc, argv, &f2);
    }
    if (!strcmp(name, "createfield")) {
        int type = along(argc, argv, 1, 0);
        if (type == dbDecimal) { dao_raise(3259, "DAO.Field", "Invalid field data type."); return vb_v_empty(); }   /* (DAO 3.6: d_jetdec) */
        dfld *f = field_new(FK_TABLE, 0, dao_missing(argc, argv, 0) ? "" : dao_str(argv[0]), type, along(argc, argv, 2, 0));
        vbvar v = dao_retobj((vbobj)f);
        vb_orelease((vbobj)f);
        return v;
    }
    if (!strcmp(name, "createindex")) {
        dix *ix = index_new(0, dao_missing(argc, argv, 0) ? "" : dao_str(argv[0]));
        vbvar v = dao_retobj((vbobj)ix);
        vb_orelease((vbobj)ix);
        return v;
    }
    if (!strcmp(name, "openrecordset")) {
        if (!t->appended) { dao_raise(3219, "DAO.TableDef", "Invalid operation."); return vb_v_empty(); }
        vbobj r = rs_open(DB(t->db), t->name, along(argc, argv, 0, 0), along(argc, argv, 1, 0), 0, 0, 0, 0);
        return r ? dao_retobj(r) : vb_v_empty();
    }
    if (!strcmp(name, "refreshlink")) {
        /* the database it links to again (another file perhaps: its Connect) */
        if (!(t->attrs & (dbAttachedTable | dbAttachedODBC)) || !t->db) return vb_v_empty();
        ddb *d = DB(t->db);
        int err = 0; char msg[400];
        if (dao_ext_link(d, t->connect, &err, msg, sizeof msg) < 0) { dao_raise(err, "DAO.TableDef", "%s", msg); return vb_v_empty(); }
        sqlite3_stmt *st = 0;
        if (sqlite3_prepare_v2(d->db, "UPDATE MSysLB_Tables SET connect = ?2, srcname = ?3 WHERE name = ?1", -1, &st, 0) == SQLITE_OK) {
            sqlite3_bind_text(st, 1, t->name, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 2, t->connect, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 3, t->srcname, -1, SQLITE_STATIC);
            sqlite3_step(st);
            sqlite3_finalize(st);
        }
        return vb_v_empty();
    }
    if (!strcmp(name, "createproperty")) return prop_create(o, argc, argv);
    if (!strcmp(name, "properties")) return props_get(o, kind, argc, argv);
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Field */
static void field_clear(vbobj o)
{
    dfld *f = (dfld *)o;
    free(f->name); free(f->defval); free(f->vrule); free(f->vtext); free(f->foreign); free(f->stable); free(f->sfield);
    if (f->owner && f->fk != FK_RS) vb_orelease(f->owner);
}

static vbvar field_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    dfld *f = (dfld *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    dao_src = "DAO.Field";
    if (f->fk == FK_RS) {
        drs *r = (drs *)f->owner;
        rcol *c = f->col >= 0 && f->col < r->ncols ? &r->cols[f->col] : 0;
        if (!strcmp(name, "value") || !strcmp(name, "")) {
            if (set) { rs_field_let(r, f->col, vb_v_letval(argv[argc - 1])); return vb_v_empty(); }
            int err;
            return rs_field_value(r, f->col, &err);
        }
        if (r->closed) { dao_raise(3420, "DAO.Field", "Object invalid or no longer set."); return vb_v_empty(); }
        if (!c) { *found = 0; return vb_v_empty(); }
        if (!strcmp(name, "name")) return dao_vstr(c->name);
        if (!strcmp(name, "type")) return vb_v_i((vb_i16)c->type);
        if (!strcmp(name, "size")) return vb_v_l(c->size);
        if (!strcmp(name, "attributes")) return vb_v_l(c->attrs | (c->updatable && r->base && r->type != dbOpenSnapshot ? dbUpdatableField : 0));
        if (!strcmp(name, "sourcetable")) return dao_vstr(c->stable ? c->stable : "");
        if (!strcmp(name, "sourcefield")) return dao_vstr(c->sfield ? c->sfield : "");
        if (!strcmp(name, "dataupdatable")) return vb_v_bool(c->updatable && r->base && r->type != dbOpenSnapshot ? -1 : 0);
        if (!strcmp(name, "required")) return vb_v_bool(c->required ? -1 : 0);
        if (!strcmp(name, "allowzerolength")) return vb_v_bool(c->allowzero ? -1 : 0);
        if (!strcmp(name, "ordinalposition")) return vb_v_i((vb_i16)f->col);
        if (!strcmp(name, "defaultvalue")) return dao_vstr(c->defval ? c->defval : "");
        if (!strcmp(name, "validationrule") || !strcmp(name, "validationtext") || !strcmp(name, "foreignname")) return dao_vstr("");
        if (!strcmp(name, "collatingorder")) return vb_v_l(r->db ? db_sort(DB(r->db)) : 1033);
        if (!strcmp(name, "fieldsize")) {
            int err; vbvar v = rs_field_value(r, f->col, &err);
            if (err) return vb_v_empty();
            if (v.vt == VT_BSTR) return vb_v_l(v.u.s.len);
            if (v.vt & VT_ARRAY) { vbarr *a = vb_v_arrptr(v); return vb_v_l(a ? a->n : 0); }
            return vb_v_l(0);
        }
        if (!strcmp(name, "getchunk")) {
            int err; vbvar v = rs_field_value(r, f->col, &err);
            if (err) return vb_v_empty();
            vb_i32 off = along(argc, argv, 0, 0), n = along(argc, argv, 1, 0);
            if (v.vt == VT_BSTR) return vb_v_s(vb_mid(v.u.s, off + 1, n));
            return v;
        }
        if (!strcmp(name, "appendchunk")) {
            int err; vbvar v = rs_field_value(r, f->col, &err);
            if (err) return vb_v_empty();
            vbvar nv = v.vt == VT_NULL ? argv[0] : vb_v_cat(v, argv[0]);
            rs_field_let(r, f->col, nv);
            return vb_v_empty();
        }
        if (!strcmp(name, "properties")) return props_get(o, kind, argc, argv);
        *found = 0;
        return vb_v_empty();
    }
    /* a field of a TableDef, an Index or a Relation */
    int appended = f->appended && f->fk == FK_TABLE;
    if (!strcmp(name, "name")) {
        if (set) {
            char *nn = dao_strdup_v(argv[argc - 1]);
            if (appended) {                     /* a field of a table of the database: renamed there */
                dtd *ft = (dtd *)vb_oid(f->owner);
                if (!ft->appended || !ft->db || schema_rename_field(DB(ft->db), ft->name, f->name, nn)) { free(nn); return vb_v_empty(); }
            }
            free(f->name); f->name = nn;
            return vb_v_empty();
        }
        return dao_vstr(f->name);
    }
    if (!strcmp(name, "type")) {
        if (set) { if (appended) { dao_raise(3219, "DAO.Field", "Invalid operation."); return vb_v_empty(); }
            dao_field_settype(f, vb_v2l(argv[argc - 1])); return vb_v_empty(); }
        return vb_v_i((vb_i16)f->type);
    }
    if (!strcmp(name, "size")) {
        if (set) { if (appended) { dao_raise(3219, "DAO.Field", "Invalid operation."); return vb_v_empty(); } f->size = vb_v2l(argv[argc - 1]); return vb_v_empty(); }
        return vb_v_l(f->fk == FK_TABLE || f->fk == FK_QD ? f->size : 0);
    }
    if (!strcmp(name, "attributes")) {
        if (set) {
            /* a field in the Fields of an Index: Invalid operation (dbDescending is set before ix.Fields.Append) */
            if (f->fk == FK_INDEX && f->appended) { dao_raise(3219, "DAO.Field", "Invalid operation."); return vb_v_empty(); }
            f->attrs = vb_v2l(argv[argc - 1]); return vb_v_empty();
        }
        return vb_v_l(f->attrs);
    }
    dtd *ft = appended && f->owner ? (dtd *)f->owner : 0;     /* an appended field's table: a change kept in the database */
    int keep = ft && ft->appended && ft->db && !DB(ft->db)->closed && !DB(ft->db)->odbc && !(ft->attrs & (dbAttachedTable | dbAttachedODBC));
    if (!strcmp(name, "required")) {
        if (set) {
            f->required = vb_v2bool(argv[argc - 1]) != 0;
            if (keep) schema_set_meta(DB(ft->db), ft->name, f->name, "required", 0, f->required, 0);     /* (Phase 53: kept, as Jet) */
            return vb_v_empty();
        }
        return vb_v_bool(f->required ? -1 : 0);
    }
    if (!strcmp(name, "allowzerolength")) {
        if (set) {
            f->allowzero = vb_v2bool(argv[argc - 1]) != 0;
            if (keep) schema_set_meta(DB(ft->db), ft->name, f->name, "allowzero", 0, f->allowzero, 0);
            return vb_v_empty();
        }
        return vb_v_bool(f->allowzero == 1 ? -1 : 0);
    }
    if (!strcmp(name, "ordinalposition")) { if (set) { f->ord = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_i((vb_i16)f->ord); }
    if (!strcmp(name, "defaultvalue") || !strcmp(name, "validationrule") || !strcmp(name, "validationtext") || !strcmp(name, "foreignname")) {
        char **p = name[0] == 'd' ? &f->defval : name[0] == 'f' ? &f->foreign : name[10] == 'r' ? &f->vrule : &f->vtext;
        if (set) {
            free(*p); *p = dao_strdup_v(argv[argc - 1]);
            if (keep && name[0] == 'v' && name[10] == 'r' && **p) {   /* Jet keeps it with a NUL at its end (d_jetrule) */
                size_t l = strlen(*p);
                *p = realloc(*p, l + sizeof JET_NUL);
                memcpy(*p + l, JET_NUL, sizeof JET_NUL);
            }
            if (keep && name[0] != 'f') schema_set_meta(DB(ft->db), ft->name, f->name, name[0] == 'd' ? "defval" : name[10] == 'r' ? "vrule" : "vtext", *p ? *p : "", 0, name[0] == 'd');
            return vb_v_empty();
        }
        return dao_vstr(*p);
    }
    if (f->fk == FK_QD && !strcmp(name, "sourcetable")) return dao_vstr(f->stable);
    if (f->fk == FK_QD && !strcmp(name, "sourcefield")) return dao_vstr(f->sfield);
    if (!strcmp(name, "sourcetable")) {
        dtd *ot = f->fk == FK_TABLE && f->owner ? (dtd *)f->owner : 0;
        return dao_vstr(!ot ? "" : (ot->attrs & (dbAttachedTable | dbAttachedODBC)) && ot->srcname && *ot->srcname ? ot->srcname : ot->name);
    }
    if (!strcmp(name, "sourcefield")) return dao_vstr(f->fk == FK_TABLE ? f->name : "");
    if (!strcmp(name, "dataupdatable")) return vb_v_bool(f->fk == FK_QD && f->dataupd ? -1 : 0);
    if (!strcmp(name, "collatingorder")) {
        dtd *ot = f->fk == FK_TABLE && f->owner ? (dtd *)f->owner : 0;
        return vb_v_l(ot && ot->db ? db_sort(DB(ot->db)) : 1033);
    }
    if (!strcmp(name, "value")) { dao_raise(3219, "DAO.Field", "Invalid operation."); return vb_v_empty(); }
    if (!strcmp(name, "createproperty")) return prop_create(o, argc, argv);
    if (!strcmp(name, "properties")) return props_get(o, kind, argc, argv);
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Index */
static void index_clear(vbobj o)
{
    dix *ix = (dix *)o;
    free(ix->name);
    if (ix->fields) vb_orelease((vbobj)ix->fields);
    if (ix->td) vb_orelease(ix->td);
}
/* DistinctCount: the different values of the index's fields in its table */
static long index_distinct(dix *ix)
{
    if (!ix->appended || !ix->td) return 0;
    dtd *t = (dtd *)vb_oid(ix->td);
    if (!t->appended || !t->db || !ix->fields || !ix->fields->n) return 0;
    ddb *d = DB(t->db);
    jbuf s = { 0 };
    jb_s(&s, "SELECT COUNT(*) FROM (SELECT DISTINCT ");
    for (int i = 0; i < ix->fields->n; i++) {
        if (i) jb_s(&s, ", ");
        jb_qid(&s, obj_name(ix->fields->items[i]), -1);
    }
    jb_s(&s, " FROM "); jb_qid(&s, t->name, -1); jb_s(&s, ")");
    long n = 0;
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(d->db, s.p, -1, &st, 0) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW) n = sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    jb_free(&s);
    return n;
}

static vbvar index_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    dix *ix = (dix *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    dao_src = "DAO.Index";
    if (!strcmp(name, "fields")) {
        ix->fields->loaded = 1;
        if (set) {                              /* ix.Fields = "+A;-B" */
            if (ix->appended) { dao_raise(3219, "DAO.Index", "Invalid operation."); return vb_v_empty(); }
            coll_clear_items(ix->fields);
            char *s = dao_strdup_v(argv[argc - 1]), *save = 0;
            for (char *p = strtok_r(s, ";", &save); p; p = strtok_r(0, ";", &save)) {
                while (*p == ' ') p++;
                int desc = *p == '-';
                if (*p == '+' || *p == '-') p++;
                dfld *g = field_new(FK_INDEX, (vbobj)ix, p, 0, 0);
                g->attrs = desc ? dbDescending : 0;
                coll_add(ix->fields, (vbobj)g); vb_orelease((vbobj)g);
            }
            free(s);
            return vb_v_empty();
        }
        if (argc == 0) return dao_retobj((vbobj)ix->fields);
        int f2; return coll_member((vbobj)ix->fields, "item", kind, argc, argv, &f2);
    }
    if (!strcmp(name, "name")) { if (set) { free(ix->name); ix->name = dao_strdup_v(argv[argc - 1]); return vb_v_empty(); } return dao_vstr(ix->name); }
    if (!strcmp(name, "primary") && !set && ix->remote) {
        dao_raise(3365, "DAO.Index", "Property value not valid for REMOTE objects.");
        return vb_v_empty();
    }
    int *flag = !strcmp(name, "primary") ? &ix->primary : !strcmp(name, "unique") ? &ix->unique : !strcmp(name, "required") ? &ix->required :
                !strcmp(name, "ignorenulls") ? &ix->ignorenulls : !strcmp(name, "clustered") ? &ix->clustered : 0;
    if (flag) {
        if (set) {
            if (ix->appended) { dao_raise(3219, "DAO.Index", "Invalid operation."); return vb_v_empty(); }
            *flag = vb_v2bool(argv[argc - 1]) != 0;
            if (flag == &ix->primary && *flag) { ix->unique = 1; ix->required = 1; }
            return vb_v_empty();
        }
        return vb_v_bool(*flag ? -1 : 0);
    }
    if (!strcmp(name, "foreign")) return vb_v_bool(ix->foreign ? -1 : 0);
    if (!strcmp(name, "distinctcount")) return vb_v_l(index_distinct(ix));
    if (!strcmp(name, "createfield")) {
        dfld *f = field_new(FK_INDEX, 0, dao_missing(argc, argv, 0) ? "" : dao_str(argv[0]), 0, 0);
        vbvar v = dao_retobj((vbobj)f);
        vb_orelease((vbobj)f);
        return v;
    }
    if (!strcmp(name, "createproperty")) return prop_create(o, argc, argv);
    if (!strcmp(name, "properties")) return props_get(o, kind, argc, argv);
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Relation */
static void relation_clear(vbobj o)
{
    drel *r = (drel *)o;
    free(r->name); free(r->table); free(r->ftable);
    if (r->fields) vb_orelease((vbobj)r->fields);
    if (r->db) vb_orelease(r->db);
}
static vbvar relation_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    drel *r = (drel *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    dao_src = "DAO.Relation";
    if (!strcmp(name, "properties")) return props_get(o, kind, argc, argv);
    if (!strcmp(name, "fields")) {
        r->fields->loaded = 1;
        if (argc == 0) return dao_retobj((vbobj)r->fields);
        int f2; return coll_member((vbobj)r->fields, "item", kind, argc, argv, &f2);
    }
    char **p = !strcmp(name, "name") ? &r->name : !strcmp(name, "table") ? &r->table : !strcmp(name, "foreigntable") ? &r->ftable : 0;
    if (p) {
        if (set) { if (r->appended) { dao_raise(3219, "DAO.Relation", "Invalid operation."); return vb_v_empty(); } free(*p); *p = dao_strdup_v(argv[argc - 1]); return vb_v_empty(); }
        return dao_vstr(*p);
    }
    if (!strcmp(name, "attributes")) { if (set) { r->attrs = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_l(r->attrs); }
    if (!strcmp(name, "partialreplica")) return rep_rel_partial(r, set, argc, argv);     /* (Phase 53, daorepsch.inc) */
    if (!strcmp(name, "createfield")) {
        dfld *f = field_new(FK_REL, 0, dao_missing(argc, argv, 0) ? "" : dao_str(argv[0]), 0, 0);
        vbvar v = dao_retobj((vbobj)f);
        vb_orelease((vbobj)f);
        return v;
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- QueryDef, Parameter */
static void querydef_clear(vbobj o)
{
    dqd *q = (dqd *)o;
    free(q->name); free(q->sql); free(q->connect);
    if (q->params) vb_orelease((vbobj)q->params);
    if (q->db) vb_orelease(q->db);
}
/* the fields of a QueryDef: the columns of its result, as Fields of a TableDef read them (Value: Invalid operation) */
static void qd_fields(ddb *d, dqd *q, dcoll *c)
{
    vb_i32 save = vb_errpend;
    vbobj r0 = rs_open(d, q->sql, dbOpenDynaset, 0, 0, 0, 0, 0);
    if (!r0) { if (vb_errpend && !save) vb_err_clear_pending(); return; }
    drs *r = (drs *)vb_oid(r0);
    for (int i = 0; i < r->ncols; i++) {
        rcol *rc = &r->cols[i];
        dfld *f = field_new(FK_QD, 0, rc->name, rc->type, rc->size);
        f->type = rc->type; f->size = rc->size;
        int upd = rc->updatable && r->base;
        f->attrs = rc->attrs | (upd ? dbUpdatableField : 0);
        f->dataupd = upd;
        f->required = rc->required; f->allowzero = rc->allowzero ? 1 : 0;
        f->ord = i;
        free(f->stable); f->stable = strdup(rc->stable ? rc->stable : "");
        free(f->sfield); f->sfield = strdup(rc->sfield ? rc->sfield : "");
        f->appended = 1;
        coll_add(c, (vbobj)f);
        vb_orelease((vbobj)f);
    }
    vb_late_o(r0, "close", VBM_METHOD, 0, 0);    /* (rs_open gives a temporary: the end of the statement frees it) */
    if (vb_errpend && !save) vb_err_clear_pending();
}

static vbvar querydef_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    dqd *q = (dqd *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    dao_src = "DAO.QueryDef";
    ddb *d = q->db ? DB(q->db) : 0;
    if (d && d->closed) { dao_raise(3420, "DAO.QueryDef", "Object invalid or no longer set."); return vb_v_empty(); }
    { int f2; vbvar cv = compat_qd_member(o, q, name, argc, argv, &f2); if (f2) return cv; }   /* phase 43 */
    if (!strcmp(name, "parameters") || !strcmp(name, "")) {
        q->params->loaded = 1;
        if (argc == 0) return dao_retobj((vbobj)q->params);
        int f2; return coll_member((vbobj)q->params, "item", kind, argc, argv, &f2);
    }
    if (!strcmp(name, "name")) {
        if (set) { free(q->name); q->name = dao_strdup_v(argv[argc - 1]); return vb_v_empty(); }
        return dao_vstr(q->name);
    }
    if (!strcmp(name, "sql")) {
        if (set) {
            char *s = dao_str(argv[argc - 1]);
            char *pretty = jet_pretty_sql(s);
            free(q->sql); q->sql = pretty;
            querydef_parse_params(q);
            if (q->appended && d) schema_save_query(d, q, 1);
            return vb_v_empty();
        }
        return dao_vstr(q->sql);
    }
    if (!strcmp(name, "type")) return vb_v_i((vb_i16)q->type);
    if (!strcmp(name, "returnsrecords")) { if (set) return vb_v_empty(); return vb_v_bool(-1); }
    if (!strcmp(name, "updatable")) return vb_v_bool(-1);
    if (!strcmp(name, "connect")) { if (set) { free(q->connect); q->connect = dao_strdup_v(argv[argc - 1]); return vb_v_empty(); } return dao_vstr(q->connect); }
    if (!strcmp(name, "recordsaffected")) return vb_v_l((vb_i32)q->affected);
    if (!strcmp(name, "odbctimeout")) { if (set) { q->odbctimeout = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_i((vb_i16)q->odbctimeout); }
    if (!strcmp(name, "maxrecords")) { if (set) { q->maxrecords = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_l(q->maxrecords); }
    if (!strcmp(name, "datecreated")) return vb_v_date(q->created);
    if (!strcmp(name, "lastupdated")) return vb_v_date(q->updated);
    if (!strcmp(name, "fields")) {                  /* the columns of its result (phase 12.4) */
        dcoll *c = coll_new(C_FIELDS, 0); c->loaded = 1;
        if (d && q->sql && !q->params->n) qd_fields(d, q, c);
        vbvar v;
        if (argc > 0) { int f2; v = coll_member((vbobj)c, "item", kind, argc, argv, &f2); }
        else v = dao_retobj((vbobj)c);
        vb_orelease((vbobj)c);
        return v;
    }
    if (!strcmp(name, "openrecordset")) {
        if (!d) { dao_raise(3219, "DAO.QueryDef", "Invalid operation."); return vb_v_empty(); }
        vbobj r = rs_open(d, q->sql, along(argc, argv, 0, 0), along(argc, argv, 1, 0), along(argc, argv, 2, 0), o, 0, 0);
        return r ? dao_retobj(r) : vb_v_empty();
    }
    if (!strcmp(name, "execute")) {
        if (!d) { dao_raise(3219, "DAO.QueryDef", "Invalid operation."); return vb_v_empty(); }
        long n;
        if (db_execute(d, q->sql, along(argc, argv, 0, 0), o, &n) == 0) { q->affected = n; d->affected = n; }
        return vb_v_empty();
    }
    if (!strcmp(name, "close")) return vb_v_empty();
    if (!strcmp(name, "cancel")) return vb_v_empty();
    if (!strcmp(name, "createproperty")) return prop_create(o, argc, argv);
    if (!strcmp(name, "properties")) return props_get(o, kind, argc, argv);
    *found = 0;
    return vb_v_empty();
}

static void param_clear(vbobj o) { dpar *p = (dpar *)o; free(p->name); vb_vfree(&p->value); }
static vbvar param_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    dpar *p = (dpar *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!strcmp(name, "value") || !strcmp(name, "")) {
        if (set) { vb_vset(&p->value, vb_v_letval(argv[argc - 1])); return vb_v_empty(); }
        return vb_vtmp(p->value);
    }
    if (!strcmp(name, "name")) return dao_vstr(p->name);
    if (!strcmp(name, "type")) { if (set) { p->type = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_i((vb_i16)p->type); }
    if (!strcmp(name, "direction")) { if (set) { p->dir = vb_v2l(argv[argc - 1]); return vb_v_empty(); } return vb_v_i((vb_i16)p->dir); }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- Error */
static void error_clear(vbobj o) { derr *e = (derr *)o; free(e->desc); free(e->src); }
static vbvar error_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind; (void)argc; (void)argv;
    derr *e = (derr *)vb_oid(o);
    *found = 1;
    if (!strcmp(name, "number")) return vb_v_l(e->number);
    if (!strcmp(name, "description") || !strcmp(name, "")) return dao_vstr(e->desc);
    if (!strcmp(name, "source")) return dao_vstr(e->src);
    if (!strcmp(name, "helpcontext")) return vb_v_l(5000000 + e->number);
    if (!strcmp(name, "helpfile")) return dao_vstr("jeterr40.chm");
    *found = 0;
    return vb_v_empty();
}

static void engine_clear(vbobj o)
{
    deng *e = (deng *)o;
    if (e->wss) vb_orelease((vbobj)e->wss);
    if (e->errs) vb_orelease((vbobj)e->errs);
    free(e->inipath); free(e->systemdb); free(e->defuser); free(e->defpwd);
}

static void rsclear(vbobj o) { rs_clear(o); }

#include "daoprops.inc"
#include "daosec.inc"
#include "daorep.inc"                         /* (Phase 42: replication) */

/* ---------------------------------------------------------------- the classes */
/* the objects of a Data control's database: the calls on them give DAO 3.51's texts */
static int obj35(vbobj o)
{
    o = vb_oid(o);
    if (!o) return 0;
    if (o->cls == &vb_cls_dao_database) return ((ddb *)o)->dao35;
    if (o->cls == &vb_cls_dao_recordset) { drs *r = (drs *)o; return r->db && DB(r->db)->dao35; }
    if (o->cls == &vb_cls_dao_querydef) { dqd *q = (dqd *)o; return q->db && DB(q->db)->dao35; }
    if (o->cls == &vb_cls_dao_tabledef) { dtd *t = (dtd *)o; return t->db && DB(t->db)->dao35; }
    if (o->cls == &vb_cls_dao_field) { dfld *f = (dfld *)o; return f->owner && obj35(f->owner); }
    return 0;
}
#define W35(f) static vbvar f##35(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found) \
    { int save = dao_v35; dao_v35 = save || obj35(o); vbvar v = f(o, name, kind, argc, argv, found); dao_v35 = save; return v; }
W35(db_member)
W35(rs_member)
W35(field_member)
W35(querydef_member)
W35(tabledef_member)
#define FB(f) 0, 0, 0, f
const vb_class vb_cls_dao_dbengine = { "DBEngine", sizeof(deng), 0, 0, engine_clear, 0, 0, "workspaces", FB(engine_member) };
const vb_class vb_cls_dao_workspace = { "Workspace", sizeof(dws), 0, 0, ws_clear, 0, 0, "databases", FB(ws_member) };
const vb_class vb_cls_dao_database = { "Database", sizeof(ddb), 0, 0, db_clear, 0, 0, "tabledefs", FB(db_member35) };
const vb_class vb_cls_dao_tabledef = { "TableDef", sizeof(dtd), dao_tabledef_init, 0, tabledef_clear, 0, 0, "fields", FB(tabledef_member35) };
const vb_class vb_cls_dao_field = { "Field", sizeof(dfld), dao_field_init, 0, field_clear, 0, 0, "value", FB(field_member35) };
const vb_class vb_cls_dao_index = { "Index", sizeof(dix), dao_index_init, 0, index_clear, 0, 0, "name", FB(index_member) };
const vb_class vb_cls_dao_relation = { "Relation", sizeof(drel), dao_relation_init, 0, relation_clear, 0, 0, "fields", FB(relation_member) };
const vb_class vb_cls_dao_querydef = { "QueryDef", sizeof(dqd), dao_querydef_init, 0, querydef_clear, 0, 0, "parameters", FB(querydef_member35) };
const vb_class vb_cls_dao_parameter = { "Parameter", sizeof(dpar), 0, 0, param_clear, 0, 0, "value", FB(param_member) };
const vb_class vb_cls_dao_recordset = { "Recordset", sizeof(drs), 0, 0, rsclear, 0, 0, "fields", FB(rs_member35) };
const vb_class vb_cls_dao_error = { "Error", sizeof(derr), 0, 0, error_clear, 0, 0, "description", FB(error_member) };
const vb_class vb_cls_dao_coll = { "Collection", sizeof(dcoll), 0, 0, coll_clear, 0, 0, "item", coll_each_count, coll_each_item, 0, coll_member };
const vb_class vb_cls_dao_property = { "Property", sizeof(dprop), 0, 0, prop_clear, 0, 0, "value", FB(prop_member) };
const vb_class vb_cls_dao_user = { "User", sizeof(duser), 0, 0, user_clear, 0, 0, "name", FB(user_member) };
const vb_class vb_cls_dao_group = { "Group", sizeof(dgroup), 0, 0, group_clear, 0, 0, "name", FB(group_member) };
const vb_class vb_cls_dao_container = { "Container", sizeof(dcont), 0, 0, cont_clear, 0, 0, "name", FB(container_member) };
const vb_class vb_cls_dao_document = { "Document", sizeof(ddoc), 0, 0, doc_clear, 0, 0, "name", FB(document_member) };
vbvar dao_props_of(vbobj owner) { return props_of(owner); }
vbvar dao_props_get(vbobj owner, vb_i32 kind, vb_i32 argc, vbvar *argv) { return props_get(owner, kind, argc, argv); }

/* ---------------------------------------------------------------- the hooks of the rest of the runtime */
static void rs_watch(vbobj o, void (*cb)(void *, int, int, int *), void *ctx)
{
    o = vb_oid(o);
    if (!o || o->cls != &vb_cls_dao_recordset) return;
    drs *r = (drs *)o;
    r->watch = cb; r->watch_ctx = ctx;
}
static vbobj createobject(const char *progid)
{
    if (!strcmp(progid, "dao.dbengine") || !strcmp(progid, "dao.privatedbengine")) return dao_engine();
    if (!strcmp(progid, "dao.dbengine.35")) return dao_engine35();
    extern vbobj ado_createobject(const char *progid), bind_createobject(const char *progid), rdo_createobject(const char *progid);
    vbobj o = ado_createobject(progid);
    if (!o) o = rdo_createobject(progid);
    return o ? o : bind_createobject(progid);
}
extern void ado_listen(vbobj o, void (*fn)(void *, vbobj, const char *, int, vbvar *), void *ctx, int on);
extern int ado_is_rs(vbobj o);
extern void bind_prop_changed(vbobj o, const char *name);
extern int ado_shape(vbobj o, int *ncols, int *cur);
extern vbvar ado_cell(vbobj o, int row, int col);
extern const char *ado_colname(vbobj o, int col);
extern int ado_coltype(vbobj o, int col);
extern int ado_goto(vbobj o, int row);
extern void ado_consumer(vbobj o);
extern vbvar ado_bookmark(vbobj o, int row);
extern int ado_bmrow(vbobj o, vbvar bm);
extern int dao_rs_shape(vbobj o, int *ncols, int *cur);
extern vbvar dao_rs_cell(vbobj o, int row, int col);
extern const char *dao_rs_colname(vbobj o, int col);
extern int dao_rs_coltype(vbobj o, int col);
extern vbvar dao_rs_bookmark(vbobj o, int row);
extern int dao_rs_bmrow(vbobj o, vbvar bm);
static int is_dao_rs(vbobj o) { o = o ? vb_oid(o) : 0; return o && o->cls == &vb_cls_dao_recordset; }
/* TypeName of a collection of DAO: TableDefs, Fields, Indexes ... as VB6 gives it (VB6 oracle DEV-43 d5: rs.Indexes) */
static const char *dao_typename(vbobj o)
{
    if (o->cls != &vb_cls_dao_coll) return 0;
    dcoll *c = (dcoll *)o;
    if (c->kind <= 0 || c->kind >= (int)(sizeof COLL_NAMES / sizeof COLL_NAMES[0]) || c->kind == C_IXFIELDS) return 0;
    return *COLL_NAMES[c->kind] ? COLL_NAMES[c->kind] : 0;
}

void vb_db_init(void)
{
    vb_otypename_hook = dao_typename;
    vb_dbhooks.is_dao_rs = is_dao_rs;
    vb_dbhooks.dao_shape = dao_rs_shape;
    vb_dbhooks.dao_cell = dao_rs_cell;
    vb_dbhooks.dao_colname = dao_rs_colname;
    vb_dbhooks.dao_coltype = dao_rs_coltype;
    vb_dbhooks.dao_bookmark = dao_rs_bookmark;
    vb_dbhooks.dao_bmrow = dao_rs_bmrow;
    vb_dbhooks.ado_shape = ado_shape;
    vb_dbhooks.ado_cell = ado_cell;
    vb_dbhooks.ado_colname = ado_colname;
    vb_dbhooks.ado_coltype = ado_coltype;
    vb_dbhooks.ado_goto = ado_goto;
    vb_dbhooks.ado_consumer = ado_consumer;
    vb_dbhooks.ado_bookmark = ado_bookmark;
    vb_dbhooks.ado_bmrow = ado_bmrow;
    vb_dbhooks.ado_listen = ado_listen;
    vb_dbhooks.is_ado_rs = ado_is_rs;
    vb_dbhooks.prop_changed = bind_prop_changed;
    vb_dbhooks.engine = dao_engine;
    vb_dbhooks.rs_watch = rs_watch;
    vb_dbhooks.createobject = createobject;
    extern vbobj rdo_rs_inner(vbobj o);
    vb_dbhooks.rdo_inner = rdo_rs_inner;
}

#include "daocompat.inc"                     /* phase 43: the DAO 2.5/3.51 Compatibility Library */
