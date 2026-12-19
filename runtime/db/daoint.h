/* daoint.h - the DAO objects (dao.c, daoschema.c, daors.c).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef DAOINT_H
#define DAOINT_H
#include "vbdb.h"
#include <stdint.h>
#ifdef _WIN32
#include <string.h>
#include <ctype.h>
static inline char *lb_strcasestr(const char *h, const char *n)   /* mingw has no strcasestr */
{
    size_t k = strlen(n);
    for (; *h; h++)
        if (!strncasecmp(h, n, k)) return (char *)h;
    return k ? 0 : (char *)h;
}
#define strcasestr lb_strcasestr
#endif

extern const vb_class vb_cls_dao_dbengine, vb_cls_dao_workspace, vb_cls_dao_database, vb_cls_dao_tabledef,
    vb_cls_dao_field, vb_cls_dao_index, vb_cls_dao_relation, vb_cls_dao_querydef, vb_cls_dao_parameter,
    vb_cls_dao_recordset, vb_cls_dao_error, vb_cls_dao_coll, vb_cls_dao_property,
    vb_cls_dao_user, vb_cls_dao_group, vb_cls_dao_container, vb_cls_dao_document;   /* phase 39 */

/* RecordsetTypeEnum, options */
enum { dbOpenTable = 1, dbOpenDynaset = 2, dbOpenSnapshot = 4, dbOpenForwardOnly = 8, dbOpenDynamic = 16 };
enum { dbDenyWrite = 1, dbDenyRead = 2, dbReadOnly = 4, dbAppendOnly = 8, dbInconsistent = 16, dbConsistent = 32,
       dbSQLPassThrough = 64, dbFailOnError = 128, dbForwardOnly = 256, dbSeeChanges = 512 };
enum { dbEditNone = 0, dbEditInProgress = 1, dbEditAdd = 2 };
enum { dbSystemObject = (int)0x80000002, dbHiddenObject = 1, dbAttachedTable = 0x40000000, dbAttachedODBC = 0x20000000 };
#define LB_REMOTE_COPY 0x10000          /* MSysLB_Tables.attrs: the copy of a table of an ODBC data source */
enum { dbRelationUnique = 1, dbRelationDontEnforce = 2, dbRelationInherited = 4, dbRelationUpdateCascade = 256,
       dbRelationDeleteCascade = 4096, dbRelationLeft = 0x1000000, dbRelationRight = 0x2000000 };

/* ---------------------------------------------------------------- collections */
enum { C_WORKSPACES = 1, C_DATABASES, C_TABLEDEFS, C_QUERYDEFS, C_RELATIONS, C_RECORDSETS, C_FIELDS, C_INDEXES,
       C_IXFIELDS, C_RELFIELDS, C_RSFIELDS, C_PARAMS, C_ERRORS, C_PROPERTIES, C_CONTAINERS,
       /* phase 39 (workgroup security, daosec.inc): the accounts of a Workspace, a User's groups, a Group's
        * users, and the Documents of a Container */
       C_USERS, C_GROUPS, C_UGROUPS, C_GUSERS, C_DOCUMENTS };
typedef struct dcoll {
    vbobjh h;
    int kind;
    vbobj owner;                        /* not counted: the owner holds the collection */
    vbobj *items; int n, cap;
    int loaded;
    int extra;                          /* Properties of a Recordset: Jet's first Count is 2 more */
} dcoll;
dcoll *coll_new(int kind, vbobj owner);
void coll_add(dcoll *c, vbobj item);    /* takes a reference */
void coll_remove(dcoll *c, int i);
void coll_clear_items(dcoll *c);
int coll_find(dcoll *c, const char *name);
void dao_param_plain(const char *in, char *out, int cap);
const char *obj_name(vbobj o);

/* ---------------------------------------------------------------- objects */
typedef struct dws {
    vbobjh h;
    char *name, *user;
    dcoll *dbs;
    int trans;                          /* BeginTrans depth */
    dcoll *secu, *secg;                 /* phase 52: its Users / Groups, read once (as DAO keeps them) */
    int closed;                         /* Phase 53: Close of a workspace that is not the default one (3420 after) */
} dws;

struct drs;
#define DAO_MAXEXT 24
/* phase 27: a Jet file shared with other programs (dao.c, jetlock.c) */
struct jlsess;
struct ddb;
typedef struct djl {
    struct jlsess *s;                   /* the session (a Workspace of DAO, a Connection of ADO) */
    struct ddb *d;                      /* the connection */
    int ext;                            /* 0 the database itself, n: the attached database "lbext<n>" (a linked table's) */
    char sch[16];                       /* "main", "lbext<n>" */
    int ulvl;                           /* the depth of a transaction kept in the undo log (lb_txn()) */
    int trig;                           /* the temp triggers made: 1 of the locks, 2 and of the undo log */
    int replay, fail;                   /* rolling back (no triggers); the statement running has dbFailOnError */
    unsigned gen, cgen;                 /* the statements run, the one the cache of lb_lock is of */
    long long ct, cpage; char *ctab; int cothers, cstate, cres; char cmsg[300];
    long long ot; int others;           /* jl_others, cached */
    int sver;                           /* the schema_version the triggers are of */
    struct { char *t; int rpp; } *rpp; int nrpp;   /* the rows of a page of each table */
} djl;
djl *dao_jl_of(struct ddb *d, int ext); /* the session of the database itself (0) or of an attached one, or 0 */
int dao_jl_others(djl *j);              /* another session has the file open (cached) */
long long dao_page_of(djl *j, const char *table, sqlite3_int64 rid);   /* the page (or the row) of a row */
long long dao_page_new(djl *j, const char *table);   /* the page a new row goes to */
int dao_lock_page(djl *j, const char *table, long long page, const char *src);  /* 0, or 3260 / 3188 raised */
void dao_unlock_page(djl *j, const char *table, long long page);
int dao_deny_state(djl *j, const char *table, int raise, const char *src);    /* others' deny of the table */
int dao_ddl_check(struct ddb *d, const char *table);  /* 0, or 3211 raised */
/* the rows other sessions' transactions changed, as they were: temp tables (made for sql, or for one table / row of
 * a database); *out: the SQL that reads them (malloc), when it had to change (a table of an attached database) */
int dao_iso_begin(struct ddb *d, const char *sql, int ext, const char *table, sqlite3_int64 rid, char **out);
void dao_iso_end(struct ddb *d);
int dao_undo_trans(struct ddb *d, int what, int level);   /* 1: done in the undo log (the caller's SAVEPOINT not used) */
void dao_jl_after_ddl(struct ddb *d);
void dao_jl_prepare(struct ddb *d, int fail);   /* before a change: the triggers of tables made since, dbFailOnError */
typedef struct ddb {
    vbobjh h;
    sqlite3 *db;
    char *name;                         /* as the program gave it */
    char *file;                         /* the SQLite file */
    int ro, closed, version;            /* version: 30, 40 */
    int dao35;                          /* opened by a Data control: the texts of DAO 3.51 (jet35msg.inc) */
    vbobj ws;                           /* not counted */
    dcoll *tds, *qds, *rels, *rss;
    long affected;
    char *connect;
    int trans;
    /* a database in memory that stands for a server (ADO over ODBC): a change of a row goes to the
     * server first (op 1 insert, 2 update, 3 delete); -1 with the error raised stops it */
    int (*remote)(void *ctx, struct drs *r, int op);
    void *remote_ctx;
    /* the other databases its SQL and its linked tables name: attached as "lbext1" ... */
    struct { char *file; void *odbc; long long sz, mt; } ext[DAO_MAXEXT];   /* odbc: an ODBC data source (the copies of
                                                         * its tables); sz, mt: the copy of a Jet file when attached */
    int next;
    void *odbc;                         /* a database of an ODBC data source (daoodbc.inc): its copies are this file */
    char *jetfile;                      /* a Jet file: the .mdb its copy (file) is written back to (mdbexport.c) */
    long long jetbase;                  /* the changes of the copy (sqlite3_total_changes64) when last written */
    char *jetpw;                        /* its password (NewPassword needs it and an exclusive Open) */
    int exclusive;
    djl *jl;                            /* phase 27: a Jet file other programs may have open (its locks), 0 */
    djl *xjl[DAO_MAXEXT];               /* ... the attached Jet files (linked tables, IN 'file') */
    int ado;                            /* opened by ADO: a session of its own, the user "Admin" */
    int jlfun;                          /* the functions of the triggers registered on the connection */
    int txundo;                         /* the transaction is kept in the undo logs (1) or in a SAVEPOINT (0) */
    char **iso; int niso;               /* the temp tables of the old rows of others' transactions (dao_iso_begin) */
    void *sec;                          /* phase 39: its workgroup-security context (secdb*), or 0 */
    char *secuser;                      /* phase 39: the user of an ADO connection (User ID), else the workspace's */
    char **secdu; int nsecdu;           /* phase 39: the UserName of each Container / Document ("cont\tname", user) */
    void *dtx;                          /* Phase 54: enlisted in a transaction of COM+ (dtx.inc), or 0 */
} ddb;
int dao_dtx_enlist(vbobj db, const char *path, const char *connect);   /* Phase 54 (dtx.inc): in the transaction of COM+
                                                                          of the code that runs (1) */
vbobj dao_dtx_shared(const char *path, const char *connect);   /* the database of that transaction for the file, or 0 */
int dao_dtx_enlisted(vbobj db);

typedef struct dfld dfld;
typedef struct dtd {
    vbobjh h;
    vbobj db;                           /* ddb (counted), 0 before Append */
    char *name;
    int appended, attrs;
    dcoll *fields, *indexes;
    char *connect, *srcname, *vrule, *vtext;
    vb_date created, updated;
} dtd;

enum { FK_TABLE = 1, FK_INDEX, FK_REL, FK_RS, FK_QD };     /* FK_QD: a field of a QueryDef */
struct dfld {
    vbobjh h;
    int fk;                             /* the kind of field */
    vbobj owner;                        /* counted: tabledef / index / relation / recordset */
    char *name;
    int type, size, attrs, required, allowzero, ord, appended;
    char *defval, *vrule, *vtext, *foreign, *stable, *sfield;
    int col;                            /* FK_RS: the column */
    int dataupd;                        /* FK_QD: DataUpdatable */
    int numps;                          /* Decimal: precision | scale << 8 (0: 18, 0) */
};

typedef struct dix {
    vbobjh h;
    vbobj td;                           /* counted */
    char *name;
    dcoll *fields;
    int primary, unique, required, ignorenulls, foreign, clustered, appended;
    int remote;                         /* an index of a table of an ODBC data source opened by Jet (3365) */
} dix;

typedef struct drel {
    vbobjh h;
    vbobj db;                           /* counted, 0 before Append */
    char *name, *table, *ftable;
    int attrs, appended;
    dcoll *fields;
} drel;

typedef struct dpar {
    vbobjh h;
    char *name;                         /* as declared: "[Min ID]" */
    int type, dir;
    vbvar value;
} dpar;

typedef struct dqd {
    vbobjh h;
    vbobj db;                           /* counted */
    char *name, *sql;                   /* the Jet text, as Jet shows it */
    int appended, temp, type;
    dcoll *params;
    long affected;
    int maxrecords, odbctimeout;
    char *connect;
    vb_date created, updated;
} dqd;

/* a column of a recordset */
typedef struct rcol {
    char *name;
    int type, size, attrs;
    char *stable, *sfield;              /* the base column, or 0 */
    int updatable, required, allowzero;
    char *defval;
    int autoinc;
    int numps;                          /* Decimal: precision | scale << 8 (0: 18, 0) */
} rcol;
typedef struct rrow {
    vbvar *v; sqlite3_int64 rid; int del;
    int gone;                           /* deleted by another session (3167 when read) */
    unsigned ep; long long t;           /* read in this epoch of Idle dbRefreshCache, at this time (PageTimeout) */
} rrow;
typedef struct rdata { int refs; rrow *r; int n, cap; } rdata;

typedef struct drs {
    vbobjh h;
    vbobj db;                           /* counted */
    int type, options, lockedits;
    char *source;                       /* what was opened: a table, a query, Jet SQL */
    char *sqlite;                       /* the SQLite text of the rows */
    char *base;                         /* the table a change goes to, or 0 */
    int bext;                           /* ... in the attached database "lbext<bext>" (0: the database's own) */
    int ncols; rcol *cols;
    rdata *d;
    int cur;                            /* -1 before the first (BOF), d->n after the last (EOF) */
    int reached;                        /* rows read so far (RecordCount of a dynaset) */
    int added;                          /* rows added since */
    int editmode;
    vbvar *ebuf; int *edirty;
    int ebuf_row;                       /* AddNew: the row index the new row gets, Edit: cur */
    int lastmod;                        /* the row of LastModified, -1 */
    int nomatch;
    int closed;
    char *index;                        /* a table-type recordset: its Index */
    int *ixcols, *ixdesc, nix;
    vbs filter, sort;
    dcoll *fields;
    sqlite3 *mirror;                    /* the rows in memory, for Find (built when needed) */
    int mirror_ok;
    vbobj parent_qd;
    sqlite3_int64 new_counter;
    void (*watch)(void *ctx, int what, int action, int *arg);   /* a Data control (Validate, Reposition) */
    void *watch_ctx;
    char *xjet, *xtab;                  /* a crosstab: its Jet SQL and the temp table of its rows (dropped with r) */
    int xnamed;                         /* it reads saved crosstabs (their temp tables): no Requery */
    char *xbase;                        /* a crosstab of one table: that table (an ADO client cursor writes to it) */
    /* phase 27: the tables it has open (other programs see them in use), its dbDenyWrite / dbDenyRead, the page its
     * Edit locks, the values the row had at an optimistic Edit */
    char **lt; int *ltx, nlt, ldeny;     /* (ltx: the database of each, 0 or the attached one) */
    long long lpage; int locked;
    vbvar *eorig;
    int compat;                         /* phase 43: of DAO 2.x (CreateDynaset ...): 1 dynaset, 2 snapshot, 3 table */
} drs;

/* the saved crosstab queries a statement names: made into temp tables of their names (daors.c); 0 or -1 (raised) */
int dao_xtab_named(ddb *d, jsql *j, vbobj qd, int probe);
int jet_sql_is_transform(const char *s);   /* TRANSFORM (after PARAMETERS ...;) */

typedef struct derr { vbobjh h; vb_i32 number; char *desc, *src; } derr;

typedef struct dprop {                  /* a Property (daoprops.inc) */
    vbobjh h;
    char *name;
    vbvar value;                        /* a property of the program */
    int type, inherited;
    vbobj owner;                        /* counted: the object whose property it is */
    int err, how, user, appended;       /* built-in: Jet's error, how its value is read; user: CreateProperty */
} dprop;
vbvar dao_props_of(vbobj owner);        /* the Properties of a DAO object */
vbvar dao_props_get(vbobj owner, vb_i32 kind, vb_i32 argc, vbvar *argv);   /* .Properties / .Properties(x) */

/* ---------------------------------------------------------------- shared */
#define DB(o) ((ddb *)vb_oid(o))
vbobj dao_engine(void);
vbobj dao_workspace0(void);
char *dao_str(vbvar v);                 /* a temporary UTF-8 copy */
char *dao_strdup_v(vbvar v);            /* malloc */
vbvar dao_vstr(const char *s);          /* a temporary Variant string */
vbvar dao_retobj(vbobj o);
int dao_missing(vb_i32 argc, vbvar *argv, int i);
int dao_check_db(ddb *d, const char *src);   /* 0 if open; raises 3420 otherwise */
int dao_exec(ddb *d, const char *sql);       /* SQLite statements without results; 0 or the error raised */
int dao_raise_sqlite(ddb *d, int rc, const char *src);
void dao_err_set(int number, const char *desc, const char *src);

/* daoschema.c */
int schema_init(ddb *d);
int schema_has_table(ddb *d, const char *name, char *real, int cap);   /* 1 table, 2 query, 0 none */
dtd *schema_load_table(ddb *d, const char *name);
int schema_create_table(ddb *d, dtd *t);      /* a TableDef appended */
int schema_drop_table(ddb *d, const char *name);
int schema_add_field(ddb *d, const char *table, dfld *f);
int schema_drop_field(ddb *d, const char *table, const char *field);
int schema_rename_field(ddb *d, const char *table, const char *old, const char *nw);
int schema_create_index(ddb *d, const char *table, dix *ix);
int schema_drop_index(ddb *d, const char *table, const char *index);
int schema_drop_relation(ddb *d, const char *name);
void dao_db_order(ddb *d, int *lcid, int *jet4);     /* its sort order: LCID, Jet 4 or 3 */
int schema_drop_triggers(ddb *d);
int schema_set_meta(ddb *d, const char *table, const char *field, const char *col, const char *text, int ival, int rebuild);
int schema_create_relation(ddb *d, drel *r);
int schema_rename_table(ddb *d, const char *old, const char *nw);   /* TableDef.Name of an appended table (Phase 53) */
int schema_rebuild_table(ddb *d, const char *table);                /* its SQLite table made again (the order of its fields) */
int schema_ddl(ddb *d, jsql *q);              /* CREATE TABLE ... from SQL */
/* Phase 53: the design changes of a replicated database (daorepsch.inc): an event after each change of the schema */
enum { REPS_ADDCOL = 1, REPS_DROPCOL, REPS_ADDIDX, REPS_DROPIDX, REPS_DROPTAB, REPS_RENCOL, REPS_RENTAB, REPS_SETMETA,
       REPS_ADDREL, REPS_ALTERCOL };
void dao_rep_schema(ddb *d, int ev, const char *table, const char *a, const char *b);
/* Phase 53 part 2: JRO (jro.inc in ado.c) - the replication of a connection's database (daorepjro.inc); -1: raised */
typedef struct dao_repstate { int on, type, vis, retention, isdm, partial; double prio; char id[40], dm[40]; } dao_repstate;
int dao_jro_state(ddb *d, dao_repstate *st);
int dao_jro_makereplicable(ddb *d, int coltrack);
int dao_jro_createreplica(ddb *d, const char *path, const char *desc, int partial, int vis, int prio, int ro);
int dao_jro_setdm(ddb *d, const char *guid);
int dao_jro_retention(ddb *d, int days);
int dao_jro_getrep(ddb *d, const char *obj, const char *type);
int dao_jro_setrep(ddb *d, const char *obj, const char *type, int on);
int dao_jro_filters(ddb *d, char ***tab, int **type, char ***crit);
int dao_jro_filter_add(ddb *d, const char *t, int type, const char *crit);   /* -2: one of the table and type already */
int dao_jro_filter_del(ddb *d, const char *t, int type, const char *crit);
int dao_jro_conflicts(ddb *d, char ***tabs);
int dao_jro_sync(ddb *d, const char *target, int type, int mode);          /* type 1, 2, 3; mode 1 indirect, 2 direct, 3 Internet */
int dao_rep_serve(const char **paths, int n);                            /* lbrdsd -Y: a pass of LinBASIC's Synchronizer (daorepmsg.inc) */
int dao_jro_populate(ddb *d, const char *full);
char *dao_native_path(const char *p);                                     /* a file named as Windows names it, here (malloc) */
extern int dao_schema_sql;                    /* the change comes from SQL (ALTER TABLE ...: Jet's OrdinalPosition rule) */
extern int dao_rep_internal;                  /* a change replication makes itself (its system fields): no SQL rule */
void schema_list_tables(ddb *d, dcoll *c);
void schema_list_queries(ddb *d, dcoll *c);
void schema_list_relations(ddb *d, dcoll *c);
int schema_field_info(ddb *d, const char *table, const char *field, rcol *out);
void schema_qualify(const char *schema);      /* the schema queries go to another database ("lbextN"), 0: back */
const char *schema_qualifier(void);
int schema_link(ddb *d, const char *name, char *real, int cap, char *src, int scap, char *connect, int ccap);
dtd *schema_load_link(ddb *d, const char *name);
int schema_create_link(ddb *d, dtd *t);
/* another database (dao.c): attached, its schema number (0: the database itself), -1 with *err / msg */
int dao_ext_schema(ddb *d, const char *path, const char *connect, int *err, char *msg, int cap);
int dao_ext_link(ddb *d, const char *connect, int *err, char *msg, int cap);   /* the database of a Connect */
int dao_ext_table(ddb *d, int n, const char *table);   /* an ODBC source: the copy of its table made (1) or none (0) */
const char *dao_ext_connect(ddb *d, int n);             /* an ODBC source: its full Connect, or 0 */
int dao_ext_isam(ddb *d, int n);                        /* an installable ISAM (phase 28) */
int dao_isam_nfile(ddb *d, const char *table);
int dao_isam_alias(ddb *d, const char *name, char *real, int cap);          /* the records of an ISAM table's file (deleted too), or 0 */
int dao_isam_rodata(ddb *d, const char *table);
int dao_isam_rodb(ddb *d);                               /* phase 52: HTML Import, WK4: Updatable False */
int dao_isam_noedit(ddb *d, const char *table);         /* phase 52: Lotus Edit 3164 (raised) */
int dao_isam_roerr(ddb *d, const char *table, int kind, char *msg, int cap);   /* its error: 3073, 3086, 3207 */
int dao_isam_xbase(ddb *d);
int dao_isam_missing(ddb *d, const char *name, char *msg, int cap);
int dao_isam_ext_missing(ddb *d, int n, const char *name, char *msg, int cap);         /* Jet 3.5 Visual FoxPro: a table not updatable */
int dao_is_jet35(ddb *d);                               /* the database is of Jet 3.5 (DAO 3.51, a Data control) */
int dao_isam_nullbool(ddb *d);                          /* Jet 3.5 xBase, FoxPro: a Yes/No may be Null */
extern int isam_from_rs;                                /* isam.c: a Recordset's Update is being written */
void dao_isam_order(ddb *d, dcoll *c);                  /* TableDefs in the order of a Jet 3.5 xBase ISAM */
/* DAO over ODBC (daoodbc.inc) */
vbobj dao_odbc_passthrough(ddb *d, const char *sql, int type, int options, vbobj qd, int *handled);
void dao_odbc_table(ddb *d, const char *name);
int dao_odbc_before_table(ddb *d, int ext, const char *name);
int dao_odbc_before(ddb *d, jsql *j);
void dao_isam_closed(ddb *d);
void dao_odbc_sync(ddb *d);
int dao_odbc_create_table(ddb *d, dtd *t);
int dao_odbc_drop_table(ddb *d, const char *name);
int dao_odbc_create_index(ddb *d, const char *table, dix *ix);
int dao_odbc_drop_index(ddb *d, const char *table, const char *index);
int dao_odbc_add_field(ddb *d, const char *table, dfld *f);
int dao_odbc_drop_field(ddb *d, const char *table, const char *field);
long dao_odbc_select_into(ddb *d, jsql *j, vbvar *vals);
int dao_odbc_into(ddb *d, jsql *j);
int dao_isam_flush(ddb *d);
int dao_isam_db(ddb *d);                /* the database is a folder / workbook of an installable ISAM */             /* phase 28: the changes of the copies of the ISAMs to their files (daoisam.inc) */
int schema_counter_next(ddb *d, const char *table, sqlite3_int64 *next);   /* 1 if the table has a counter */
void schema_counter_bump(ddb *d, const char *table);
int schema_save_query(ddb *d, dqd *q, int replace);
int schema_drop_query(ddb *d, const char *name);
char *jet_pretty_sql(const char *sql);        /* the SQL text as Jet keeps it */
int schema_text_size(ddb *d, const char *table, const char *field);
void schema_after_change(ddb *d);
int schema_build_all(ddb *d);
int schema_after_import(ddb *d);
dfld *field_new(int fk, vbobj owner, const char *name, int type, int size);
dix *index_new(vbobj td, const char *name);
dtd *tabledef_new(const char *name);
drel *relation_new(const char *name, const char *table, const char *ftable, int attrs);
dqd *querydef_new(vbobj db, const char *name, const char *sql);
dpar *param_new(const char *name, int type);
void querydef_parse_params(dqd *q);
void dao_field_init(vbobj o);
void dao_index_init(vbobj o);
void dao_tabledef_init(vbobj o);
void dao_relation_init(vbobj o);
void dao_querydef_init(vbobj o);
void dao_field_settype(dfld *f, int type);

/* dao.c, for ADO */
vbobj dao_open_path(const char *path, int ro, const char *pwd);   /* pwd: the password of a Jet file, or 0 */
vbobj dao_open_path_ado(const char *path, int ro, const char *pwd, int excl, int denywrite, const char *ext);
vbobj dao_memory_db(void);
int dao_execute_qd(ddb *d, const char *sql, vbobj qd, long *affected);
void dao_db_close(vbobj o);
void dao_db_export(vbobj o);                  /* a Jet file written again from its copy, if it changed */
int dao_translate(ddb *d, const char *sql, jsql *j, const char *const *params);
void dao_translate_hooks(ddb *d, int on);   /* other databases, linked tables (dao.c) */

/* daors.c */
vbobj rs_open(ddb *d, const char *source, int type, int options, int lockedits, vbobj qd, vbvar *pvals, int npvals);
vbobj rs_open_sqlite(ddb *d, const char *sqlite_sql, const char *base, int type, const char *source, int nbinds, vbvar *binds);
vbvar rs_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
/* phase 43: the DAO 2.5/3.51 Compatibility Library (daocompat.inc, daocompat_rs.inc) */
void dao_rs_compat(vbobj o, int kind);
vbobj dao_compat_rows(ddb *d, const char *src, int ncol, const char *const *names, const int *types, int nrows, vbvar *vals);
vbobj dao_compat_listfields(vbobj rs, int mode);
vbvar rs_field_value(drs *r, int col, int *err);
int rs_field_let(drs *r, int col, vbvar v);
void rs_close(drs *r);
void rs_clear(vbobj o);
int rs_fresh(drs *r, int i);             /* phase 27: a row the others may have changed read again; -1: 3167 */

/* phase 39: workgroup security (daosec.inc) -- after ddb/dcoll are defined */
/* phase 39: workgroup security (daosec.inc) */
enum { dbSecCreate = 1, dbSecDeleteData = 0x80, dbSecReadDef = 4, dbSecWriteDef = 0xFF1C, dbSecRetrieveData = 0x14,
       dbSecInsertData = 0x20, dbSecReplaceData = 0x40, dbSecReadSec = 0x20000, dbSecWriteSec = 0x40000,
       dbSecWriteOwner = 0x80000, dbSecDBCreate = 1, dbSecDBOpen = 2, dbSecDBExclusive = 4, dbSecDBAdmin = 8, dbSecFullAccess = 0xFFFFF };
typedef struct duser { vbobjh h; char *name, *pid, *pwd; int appended; dcoll *ugroups; } duser;   /* (ugroups: its Groups, read once) */
typedef struct dgroup { vbobjh h; char *name, *pid; int appended; dcoll *gusers; } dgroup;   /* (gusers: its Users, read once) */
typedef struct dcont { vbobjh h; vbobj db; char *name; } dcont;      /* a Container of a Database */
typedef struct ddoc { vbobjh h; vbobj db; char *cont, *name; char *username; } ddoc;   /* a Document, + its current UserName */
const char *sec_curuser(ddb *d);            /* the user a database was opened as (the workspace's) */
int sec_db_perm_check(ddb *d, const char *table, int need, const char *src);   /* 0, or the Jet error raised */
int sec_db_secured(ddb *d);                 /* the .mdb has user-level security (an Admins ACE that is not the default) */
void sec_db_note_mdb(ddb *d, const char *mdbpath);   /* remember the real .mdb path for its MSys* / owners */
void sec_db_free(ddb *d);
void sec_db_clear(ddb *d);                  /* its UserNames, when the database object goes */
int sec_db_open_check(ddb *d, const char *path);      /* 0 ok, 3033 if the user may not open it */
int sec_db_check_sql(ddb *d, const char *sql, const char *src);   /* 0 ok, or the Jet error raised */
void sec_set_systemdb(const char *path);
int sec_mdw_create(const char *path, const char *pwd, char *msg, int cap);   /* phase 52: a new workgroup file (ADOX) */
int sec_login(const char *user, const char *pwd);     /* 0 ok, 3029 (3028: no workgroup file) */
extern char *sec_pending_user;              /* the user the next Jet database is opened as (ADO), or 0 */
int sec_systemdb_is(const char *path);       /* 1 if that is the workgroup file in use */
/* phase 39, ADOX's Users / Groups (daosec.inc) */
int secx_available(void);
int secx_mark(void);
int secx_names(int group, int mark, char ***out);
int secx_members(const char *name, int of_group, char ***out);
int secx_exists(const char *name, int group);
int secx_add(const char *name, const char *pwd, int group);
int secx_delete(const char *name, int group);
int secx_member(const char *user, const char *group);
int secx_password(const char *user, const char *oldpw, const char *newpw);
long secx_getperm(ddb *d, const char *obj, int type, const char *who, int *err);
int secx_setperm(ddb *d, const char *obj, int type, const char *who, int action, uint32_t rights);
dcoll *sec_coll(int kind, vbobj owner);
vbobj sec_user_new(const char *name, const char *pid, const char *pwd, int appended);
vbobj sec_group_new(const char *name, const char *pid, int appended);
vbobj sec_cont_new(vbobj db, const char *name);
void sec_coll_load(dcoll *c);
int sec_coll_append(dcoll *c, vbobj item);
int sec_coll_delete(dcoll *c, const char *name);
#endif
