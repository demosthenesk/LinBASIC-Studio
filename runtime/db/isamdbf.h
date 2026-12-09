/* isamdbf.h - a table of the xBase ISAM (isamdbf.c) and its index files (isamidx.c): phase 28.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef ISAMDBF_H
#define ISAMDBF_H
#include "isam.h"

enum { M_NONE = 0, M_DBT3, M_DBT4, M_FPT };
enum { IXK_NDX = 1, IXK_MDX, IXK_CDX };

typedef struct dbfix {
    char name[64];                      /* the index (a tag of an .mdx / .cdx, the name of an .ndx) */
    char expr[256];                     /* its key expression */
    char file[256];                     /* .ndx: its file */
    int kind, unique, primary, desc;
    int ktype;                          /* 'C' 'N' 'D' */
    int klen;
    void *keys;                         /* (unused) */
} dbfix;

typedef struct dbffile {                /* itab.fmt */
    unsigned char *hdr; int hlen;       /* the header as read */
    int reclen, nrec, ver, flags, cp, vfp;
    unsigned char *recs;                /* all the records (deleted too) */
    int memo, mblock;
    char *mfile;
    unsigned char *mem; long mlen; int mdirty;
    char *inf;                          /* its .inf */
    char infname[256];                  /* the name the .inf has (the table as the program named it) */
    char infmemo[256];
    char mdx[256];                      /* MDX= of the .inf (dBASE IV / 5), the .cdx (FoxPro) */
    char *mdxfile;
    int autoprod;                       /* a production index found without an .inf */
    dbfix *ix; int nix;
    int lastimg;                        /* Jet 4: the record a Recordset changed last; its next new record starts as it */
} dbffile;

/* isamidx.c */
void dbf_ndx_load(isrc *s, itab *t, dbffile *df, const char *file);
void dbf_mdx_load(isrc *s, itab *t, dbffile *df, const char *name);
int dbf_add_index(isrc *s, itab *t, dbffile *df, const iidx *ix, const char *given, char *msg, int cap);
int dbf_index_write(isrc *s, itab *t, dbffile *df);
#endif
