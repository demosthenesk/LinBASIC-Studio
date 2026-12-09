/* jetlock.h - one .mdb used by several programs at the same time (phase 27): the locks of Jet between the programs
 * of LinBASIC Studio (jetlock.c).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef JETLOCK_H
#define JETLOCK_H

typedef struct jlsess jlsess;

/* a session of a program on a Jet file (a Workspace of DAO, a Connection of ADO: key): its open mode checked against
 * the other programs, its record in the .ldb; 0 with *err (3045, 3356) and msg when it cannot be opened.
 * engine: 0 DAO (user "admin"), 1 ADO (user "Admin"); shown: the path as the program gave it */
jlsess *jl_open(const char *mdb, const char *shown, int engine, const void *key, int excl, int ro, int denywrite,
                int *err, char *msg, int cap);
void jl_close(jlsess *s);
long long jl_id(jlsess *s);             /* the session's number, unique among the programs that have the file open */
int jl_fresh(jlsess *s);                /* the slot of its engine was taken by this session (-1): its old undo log is of a
                                         * program that ended */
int jl_excl(jlsess *s);                 /* the file is open exclusively by this program */
int jl_rowlevel(jlsess *s);             /* the locks are of rows (the first program to open the file was ADO's) */
int jl_others(jlsess *s);               /* another program, or another session of this one, has the file open */
int jl_other_programs(jlsess *s);       /* another program has the file open */
int jl_session_alive(jlsess *s, long long id);   /* a session number still in use (its program runs) */
void jl_mutex(jlsess *s, int on);       /* the file's mutex between the programs (nested) */
void jl_lock_other(jlsess *s, int which, int on);   /* 0 the export of the .mdb, 1 the recovery of undo logs */
void jl_retry(long n);                  /* the tries of a lock of a page (-1: LockRetry; 0 inside a statement of SQLite) */

/* the lock of a page (or row) of a table: 0, or 3260 / 3188 with the text (after LockRetry tries) */
int jl_page(jlsess *s, const char *table, long long page, char *msg, int cap);
int jl_page_test(jlsess *s, const char *table, long long page, char *msg, int cap);   /* without taking it */
int jl_page_hold(jlsess *s, const char *table, long long page, char *msg, int cap);   /* taken to the end of the
                                         * transaction (a statement's row), or tested when there is none */
void jl_unpage(jlsess *s, const char *table, long long page);
int jl_page_any(jlsess *s, const char *table);   /* another session holds a page of the table */
void jl_level(jlsess *s, int level);    /* the depth of the session's transaction: locks taken in one are kept to its end */

/* a table in use: how 0 a recordset of it is open, 1 dbDenyWrite, 2 dbDenyRead; 0 or 3262 with the text */
int jl_table(jlsess *s, const char *table, int how, char *msg, int cap);
void jl_untable(jlsess *s, const char *table, int how);
/* what the other sessions hold on the table: 0 nothing, 1 dbDenyWrite (msg: 3262), 2 dbDenyRead (msg: 3261) */
int jl_table_state(jlsess *s, const char *table, char *msg, int cap);
int jl_ddl(jlsess *s, const char *table, char *msg, int cap);   /* 0 or 3211: the table is in use by another */

/* settings (SetOption): LockRetry, LockDelay (ms), PageTimeout (ms); the refresh of Idle dbRefreshCache */
void jl_set(int what, long v);          /* 1 LockRetry, 2 LockDelay, 3 PageTimeout */
long jl_get(int what);
void jl_refresh(void);
unsigned jl_epoch(void);                /* incremented by jl_refresh */
long long jl_now_ms(void);
void jl_sleep(long ms);
void jl_trace(const char *what, long long t0);   /* LB_JLTRACE=<file>: what took more than 100 ms */
#endif
