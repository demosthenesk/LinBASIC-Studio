/* isam.h - the installable ISAMs of Jet (phase 28): the files of Text, dBASE, FoxPro, Excel and Paradox, read and
 * written as Jet 4.0's ISAMs do it (VB6 oracle VB-TESTS/DEV-28). The formats only: DAO puts each table in a copy of
 * its own (daoisam.inc) and gives the changes back here row by row.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef ISAM_H
#define ISAM_H

/* the kinds (the first word of a Connect) */
enum { IK_NONE = 0, IK_TEXT, IK_XBASE, IK_EXCEL, IK_PARADOX, IK_HTML, IK_LOTUS, IK_OTHER };   /* (HTML: ver 0 Import, 1 Export; Lotus: ver 1 WK1, 3 WK3, 4 WK4 - phase 52) */

/* a value: k 0 Null, 1 integer (i), 2 double (d), 3 currency (i: 1/10000), 4 date (d: the days of VB), 5 boolean (i),
 * 6 text (s: UTF-8, n bytes), 7 binary (s, n) */
typedef struct ival { int k; long long i; double d; char *s; int n; } ival;
enum { IV_NULL = 0, IV_INT, IV_DBL, IV_CY, IV_DATE, IV_BOOL, IV_TEXT, IV_BIN };

/* a field as Jet shows it: the DAO type (dbText 10 ...), its size, attributes */
typedef struct icol {
    char name[256];
    int type, size, attrs;
    /* the format's own: */
    char ft;                            /* dBASE field type C N F D L M ...; Text: 0 guessed, 1 from schema.ini */
    int width, dec, off;                /* its width, decimals and offset in a record */
} icol;

typedef struct iidx {
    char name[64];
    char flds[8][256]; int desc[8]; int nf;
    int unique, primary;
    char expr[256];                     /* dBASE: the key expression */
    char file[1024];                    /* dBASE III: its .ndx */
    char given[256];                    /* the table as the statement named it (dBASE: the name of the .inf) */
} iidx;

typedef struct isrc isrc;
typedef struct itab itab;

struct isrc {
    int kind, ver;                      /* ver: dBASE 3 4 5, FoxPro 20 25 26 30, Excel 3 4 5 8, Paradox 3 4 5 */
    char *path;                         /* the folder (Text, xBase, Paradox) or the workbook (Excel), native */
    char *shown;                        /* the database as the program named it */
    char *connect;                      /* the Connect as Jet shows it */
    int hdr, imex;                      /* Excel: HDR=Yes/No, IMEX=1 */
    int ro;                             /* opened read-only */
    int rodb;                           /* the database is not updatable (HTML Import, WK4: phase 52) */
    int jet35;                          /* the ISAM of Jet 3.5 (DAO 3.51): FoxPro, the ways of Jet 3.5 */
    void *fmt;                          /* the format's own (Excel: the workbook) */
    char **bad; int nbad;               /* Text: the files a CREATE TABLE failed to make (3441): "Could not find
                                         * file ''" for them while the database is open (VB6 oracle DEV-28 i13) */
};
extern int isam_jet35;                  /* the next isam_open is of Jet 3.5 (dao.c) */
extern int isam_from_rs;                /* the changes written now are those of a Recordset's Update (daors.c) */
extern int isam_into_now;              /* the table made now is one of SELECT ... INTO (daoisam.inc) */

typedef struct irow { int rec; ival *v; } irow;

struct itab {
    isrc *s;
    char *name;                         /* the table as Jet names it ("a#csv", "PEOPLE", "Sheet1$" ...) */
    char *file;                         /* its file (native) */
    icol *cols; int ncols;
    iidx *idx; int nidx;
    irow *rows; int nrows;              /* the live rows; rec: its number in the file (1 ...) */
    int noupd, nodel, noins, ro;        /* what the ISAM refuses: 3616, 3617, (insert), read-only */
    int rodata;                         /* Jet 3.5, Visual FoxPro: a table with records is not updatable (3073, 3086) */
    int err; char msg[512];             /* an error the table gives when it is read (3441 ...) */
    long long sz, mt;                   /* the file when it was read */
    void *fmt;                          /* the format's own */
    int dirty;
    int nfile;                          /* the records of the file, deleted ones too (dBASE: a table's RecordCount) */
    int reload;                         /* its rows again from the file before the next statement (a keyed Paradox table:
                                         * the order of its key) */
    int rodel, rolink;                  /* rodata: the error of a DELETE (0: 3086), of an INSERT through a link (0: 3073) */
    int rsro;                           /* a Recordset does not change it (a Paradox table without a key, empty too) */
    int wo;                             /* phase 52: rows may only be added (a table HTML Export makes): 3251 else */
};

/* the kind and version of a Connect ("Text;", "dBASE IV;HDR=..."): IK_NONE for none (Jet), IK_OTHER for one that
 * LinBASIC does not have (3170) */
int isam_kind(const char *connect, int *ver);
/* the source of a Connect: the folder / workbook in path (as the program named it). 0, or an error number with msg */
int isam_open(const char *connect, const char *path, isrc **out, char *msg, int cap);
void isam_free(isrc *s);
/* the tables (malloc'd names, sorted as Jet lists them) */
int isam_tables(isrc *s, char ***names);
/* a table read (its fields, indexes and rows): 0, or an error number with msg; *out 0 when there is none */
int isam_read(isrc *s, const char *name, itab **out, char *msg, int cap);
void isam_tab_free(itab *t);
/* the stamp of a table's file: 1 when it changed since it was read */
int isam_changed(itab *t);
/* the changes of a table: a new row (its number in *rec), a row changed, a row deleted; written by isam_commit */
int isam_insert(itab *t, ival *v, int *rec, char *msg, int cap);
int isam_update(itab *t, int rec, ival *v, char *msg, int cap);
int isam_delete(itab *t, int rec, char *msg, int cap);
int isam_commit(itab *t, char *msg, int cap);
/* DDL: a new table (cols; its indexes), dropped, an index added / dropped, a field added */
int isam_create(isrc *s, const char *name, icol *cols, int ncols, iidx *idx, int nidx, char *msg, int cap);
int isam_drop(isrc *s, const char *name, char *msg, int cap);
int isam_index(itab *t, iidx *ix, char *msg, int cap);
int isam_drop_index(itab *t, const char *name, char *msg, int cap);
int isam_add_field(itab *t, icol *c, char *msg, int cap);
int isam_drop_field(itab *t, const char *name, char *msg, int cap);
/* the name Jet gives a table the program names ("a.csv" -> "a#csv", "people" -> "PEOPLE"); 0 when it has none */
int isam_table_name(isrc *s, const char *given, char *out, int cap);

/* values */
void iv_free(ival *v);
void iv_text(ival *v, const char *s, int n);
int isam_oem_cp(void);                  /* the OEM code page of the locale (437, 737, 850 ...) */
char *isam_decode(int cp, const unsigned char *b, int n, int *len);    /* bytes of a code page -> UTF-8 (malloc) */
unsigned char *isam_encode(int cp, const char *u8, int n, int *len);  /* UTF-8 -> bytes of a code page (malloc) */
void isam_oem35(isrc *s, int cp, char *u8, int *len);                /* Jet 3.5: OEM text as OemToChar gives it */
int isam_stat(const char *path, long long *sz, long long *mt);       /* 0, or -1: no file */
char *isam_join(const char *dir, const char *name);                  /* dir/name (malloc) */
int isam_file_exists(const char *path);

/* the formats (isamtext.c, isamdbf.c, isamxls.c, isampdx.c) */
typedef struct isam_ops {
    int (*tables)(isrc *s, char ***names);
    int (*read)(isrc *s, const char *name, itab **out, char *msg, int cap);
    int (*insert)(itab *t, ival *v, int *rec, char *msg, int cap);
    int (*update)(itab *t, int rec, ival *v, char *msg, int cap);
    int (*del)(itab *t, int rec, char *msg, int cap);
    int (*commit)(itab *t, char *msg, int cap);
    int (*create)(isrc *s, const char *name, icol *cols, int ncols, iidx *idx, int nidx, char *msg, int cap);
    int (*drop)(isrc *s, const char *name, char *msg, int cap);
    int (*index)(itab *t, iidx *ix, char *msg, int cap);
    int (*drop_index)(itab *t, const char *name, char *msg, int cap);
    int (*add_field)(itab *t, icol *c, char *msg, int cap);
    int (*table_name)(isrc *s, const char *given, char *out, int cap);
    void (*tab_free)(itab *t);
    void (*src_free)(isrc *s);
    int (*drop_field)(itab *t, const char *name, char *msg, int cap);     /* (0: 3251) */
} isam_ops;
extern const isam_ops isam_text_ops, isam_dbf_ops, isam_xls_ops, isam_pdx_ops, isam_html_ops, isam_wk_ops;
/* phase 52: HTML Import's check of its file, the end of a database of HTML Export (its tables written), Lotus */
int isam_html_check(isrc *s, char *msg, int cap);
void isam_html_closed(isrc *s);
int isam_wk_open(isrc *s, char *msg, int cap);
void isam_wk_session(isrc *s);

/* helpers for the formats */
itab *isam_tab_new(isrc *s, const char *name, const char *file);
icol *isam_add_col(itab *t, const char *name, int type, int size);
irow *isam_add_row(itab *t, int rec);
int isam_row_index(itab *t, int rec);                       /* -1 when the table has no such row */
int isam_err(char *msg, int cap, int err, const char *fmt, ...);
/* numbers and dates as the regional settings (or a schema.ini) have them */
int isam_parse_num(const char *s, char dec, char grp, const char *cursym, double *out, int *flags);   /* flags 1 dec, 2 grp, 4 cur */
int isam_parse_date(const char *s, double *out, int *hastime);
void isam_fmt_date(double d, const char *fmt, char *out, int cap);    /* fmt: a Jet/VB date format (d/M/yyyy H:mm:ss ...) */
void isam_fmt_num(double v, int digits, char dec, char *out, int cap);
void isam_cstr(const ival *v, char *out, int cap);            /* the text of a value as Jet converts it (CStr) */
#endif
