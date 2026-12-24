/* odbc.c - ODBC for the ADO provider MSDASQL (ado_odbc.inc): the driver manager of the system,
 * loaded when a program first connects (Linux: unixODBC, libodbc.so.2; Windows: odbc32.dll), so
 * that programs without ODBC need neither. The wide-character (W) functions are used on both
 * systems; strings are UTF-8 here. Apart from vbrt.h (windows.h names VT_EMPTY too).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#ifdef _WIN32
#include <windows.h>
#define strncasecmp _strnicmp
#else
#include <dlfcn.h>
#include <strings.h>
#endif
#if defined(_WIN32) || (defined(__has_include) && __has_include(<sqlext.h>))
#include <sql.h>
#include <sqlext.h>
#include <sqlucode.h>
#else
#include "odbc_types.h"                         /* a computer without the ODBC headers */
#endif
#include "odbc.h"

/* ---------------------------------------------------------------- the driver manager */
static struct {
    int tried, ok;
    SQLRETURN (SQL_API *AllocHandle)(SQLSMALLINT, SQLHANDLE, SQLHANDLE *);
    SQLRETURN (SQL_API *FreeHandle)(SQLSMALLINT, SQLHANDLE);
    SQLRETURN (SQL_API *SetEnvAttr)(SQLHENV, SQLINTEGER, SQLPOINTER, SQLINTEGER);
    SQLRETURN (SQL_API *DriverConnectW)(SQLHDBC, SQLHWND, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLSMALLINT *, SQLUSMALLINT);
    SQLRETURN (SQL_API *Disconnect)(SQLHDBC);
    SQLRETURN (SQL_API *GetInfoW)(SQLHDBC, SQLUSMALLINT, SQLPOINTER, SQLSMALLINT, SQLSMALLINT *);
    SQLRETURN (SQL_API *SetConnectAttrW)(SQLHDBC, SQLINTEGER, SQLPOINTER, SQLINTEGER);
    SQLRETURN (SQL_API *EndTran)(SQLSMALLINT, SQLHANDLE, SQLSMALLINT);
    SQLRETURN (SQL_API *PrepareW)(SQLHSTMT, SQLWCHAR *, SQLINTEGER);
    SQLRETURN (SQL_API *ExecDirectW)(SQLHSTMT, SQLWCHAR *, SQLINTEGER);
    SQLRETURN (SQL_API *Execute)(SQLHSTMT);
    SQLRETURN (SQL_API *NumParams)(SQLHSTMT, SQLSMALLINT *);
    SQLRETURN (SQL_API *DescribeParam)(SQLHSTMT, SQLUSMALLINT, SQLSMALLINT *, SQLULEN *, SQLSMALLINT *, SQLSMALLINT *);
    SQLRETURN (SQL_API *BindParameter)(SQLHSTMT, SQLUSMALLINT, SQLSMALLINT, SQLSMALLINT, SQLSMALLINT, SQLULEN, SQLSMALLINT, SQLPOINTER, SQLLEN, SQLLEN *);
    SQLRETURN (SQL_API *NumResultCols)(SQLHSTMT, SQLSMALLINT *);
    SQLRETURN (SQL_API *DescribeColW)(SQLHSTMT, SQLUSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLSMALLINT *, SQLSMALLINT *, SQLULEN *, SQLSMALLINT *, SQLSMALLINT *);
    SQLRETURN (SQL_API *ColAttributeW)(SQLHSTMT, SQLUSMALLINT, SQLUSMALLINT, SQLPOINTER, SQLSMALLINT, SQLSMALLINT *, SQLLEN *);
    SQLRETURN (SQL_API *RowCount)(SQLHSTMT, SQLLEN *);
    SQLRETURN (SQL_API *Fetch)(SQLHSTMT);
    SQLRETURN (SQL_API *GetData)(SQLHSTMT, SQLUSMALLINT, SQLSMALLINT, SQLPOINTER, SQLLEN, SQLLEN *);
    SQLRETURN (SQL_API *MoreResults)(SQLHSTMT);
    SQLRETURN (SQL_API *CloseCursor)(SQLHSTMT);
    SQLRETURN (SQL_API *GetDiagRecW)(SQLSMALLINT, SQLHANDLE, SQLSMALLINT, SQLWCHAR *, SQLINTEGER *, SQLWCHAR *, SQLSMALLINT, SQLSMALLINT *);
    SQLRETURN (SQL_API *TablesW)(SQLHSTMT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT);
    SQLRETURN (SQL_API *ColumnsW)(SQLHSTMT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT);
    SQLRETURN (SQL_API *PrimaryKeysW)(SQLHSTMT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT);
    SQLRETURN (SQL_API *StatisticsW)(SQLHSTMT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLUSMALLINT, SQLUSMALLINT);
    SQLRETURN (SQL_API *DriversW)(SQLHENV, SQLUSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLSMALLINT *, SQLWCHAR *, SQLSMALLINT, SQLSMALLINT *);
    /* the stored procedures (the UserConnection designer, Phase 31): a driver manager may not have them */
    SQLRETURN (SQL_API *ProceduresW)(SQLHSTMT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT);
    SQLRETURN (SQL_API *ProcedureColumnsW)(SQLHSTMT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT, SQLWCHAR *, SQLSMALLINT);
    SQLHENV env;
    SQLHENV env3;                       /* ODBC 3 (Phase 64 part 2: SQL Server's OLE DB providers, see lbo_connect_v) */
} O;

static void *sym(void *h, const char *n)
{
#ifdef _WIN32
    return (void *)GetProcAddress((HMODULE)h, n);
#else
    return dlsym(h, n);
#endif
}

int lbo_available(void)
{
    if (O.tried) return O.ok;
    O.tried = 1;
    void *h = 0;
#ifdef _WIN32
    h = (void *)LoadLibraryW(L"odbc32.dll");
#else
    const char *e = getenv("VBRT_ODBC_LIB");
    if (e && *e) h = dlopen(e, RTLD_NOW | RTLD_GLOBAL);
    if (!h) h = dlopen("libodbc.so.2", RTLD_NOW | RTLD_GLOBAL);
    if (!h) h = dlopen("libodbc.so", RTLD_NOW | RTLD_GLOBAL);
    if (!h) h = dlopen("libiodbc.so.2", RTLD_NOW | RTLD_GLOBAL);
#endif
    if (!h) return 0;
#define S(f, n) if (!(*(void **)&O.f = sym(h, n))) return 0;
    S(AllocHandle, "SQLAllocHandle") S(FreeHandle, "SQLFreeHandle") S(SetEnvAttr, "SQLSetEnvAttr")
    S(DriverConnectW, "SQLDriverConnectW") S(Disconnect, "SQLDisconnect") S(GetInfoW, "SQLGetInfoW")
    S(SetConnectAttrW, "SQLSetConnectAttrW") S(EndTran, "SQLEndTran") S(PrepareW, "SQLPrepareW")
    S(ExecDirectW, "SQLExecDirectW") S(Execute, "SQLExecute") S(NumParams, "SQLNumParams")
    S(DescribeParam, "SQLDescribeParam") S(BindParameter, "SQLBindParameter") S(NumResultCols, "SQLNumResultCols")
    S(DescribeColW, "SQLDescribeColW") S(ColAttributeW, "SQLColAttributeW") S(RowCount, "SQLRowCount")
    S(Fetch, "SQLFetch") S(GetData, "SQLGetData") S(MoreResults, "SQLMoreResults") S(CloseCursor, "SQLCloseCursor")
    S(GetDiagRecW, "SQLGetDiagRecW") S(TablesW, "SQLTablesW") S(ColumnsW, "SQLColumnsW")
    S(PrimaryKeysW, "SQLPrimaryKeysW") S(DriversW, "SQLDriversW") S(StatisticsW, "SQLStatisticsW")
#undef S
    *(void **)&O.ProceduresW = sym(h, "SQLProceduresW");
    *(void **)&O.ProcedureColumnsW = sym(h, "SQLProcedureColumnsW");
    if (!SQL_SUCCEEDED(O.AllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &O.env))) return 0;
    /* ODBC 2, as MSDASQL (VB6 oracle d_odbc1: the states are S1000 ...) */
    O.SetEnvAttr(O.env, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)(intptr_t)2, 0);
    return O.ok = 1;
}

/* ---------------------------------------------------------------- UTF-8 <-> SQLWCHAR (UTF-16) */
static SQLWCHAR *wz(const char *s)
{
    if (!s) s = "";
    size_t n = strlen(s);
    SQLWCHAR *w = (SQLWCHAR *)malloc(sizeof(SQLWCHAR) * (n * 2 + 2));
    size_t k = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        unsigned c = *p++;
        if (c >= 0xC0) {
            int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
            c &= 0x3F >> more;
            while (more-- && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
        }
        if (c >= 0x10000) { c -= 0x10000; w[k++] = (SQLWCHAR)(0xD800 + (c >> 10)); w[k++] = (SQLWCHAR)(0xDC00 + (c & 0x3FF)); }
        else w[k++] = (SQLWCHAR)c;
    }
    w[k] = 0;
    return w;
}
/* n: SQLWCHARs, -1: up to the 0 */
static char *uz(const SQLWCHAR *w, long n)
{
    if (n < 0) { n = 0; while (w[n]) n++; }
    char *s = (char *)malloc((size_t)n * 3 + 1);
    size_t k = 0;
    for (long i = 0; i < n; i++) {
        unsigned c = w[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n) { c = 0x10000 + ((c - 0xD800) << 10) + (w[i + 1] - 0xDC00); i++; }
        if (c < 0x80) s[k++] = (char)c;
        else if (c < 0x800) { s[k++] = (char)(0xC0 | c >> 6); s[k++] = (char)(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { s[k++] = (char)(0xE0 | c >> 12); s[k++] = (char)(0x80 | (c >> 6 & 0x3F)); s[k++] = (char)(0x80 | (c & 0x3F)); }
        else { s[k++] = (char)(0xF0 | c >> 18); s[k++] = (char)(0x80 | (c >> 12 & 0x3F)); s[k++] = (char)(0x80 | (c >> 6 & 0x3F)); s[k++] = (char)(0x80 | (c & 0x3F)); }
    }
    s[k] = 0;
    return s;
}

/* ---------------------------------------------------------------- errors */
static lbo_err errs[8];
static int nerrs;
int lbo_nerr(void) { return nerrs; }
const lbo_err *lbo_errs(void) { return errs; }
/* the diagnostics of the last call that succeeded with information (SQL_SUCCESS_WITH_INFO: PRINT, RAISERROR of a low
   severity, "Cursor type changed" ... - Phase 64 part 2) */
static lbo_err infos[16];
static int ninfos;
int lbo_ninfo(void) { return ninfos; }
const lbo_err *lbo_infos(void) { return infos; }

static int diag_into(SQLSMALLINT type, SQLHANDLE h, lbo_err *out, int max)
{
    int n = 0;
    for (SQLSMALLINT i = 1; i <= max; i++) {
        SQLWCHAR st[8], msg[1024];
        SQLINTEGER native = 0;
        SQLSMALLINT len = 0;
        if (!SQL_SUCCEEDED(O.GetDiagRecW(type, h, i, st, &native, msg, 1024, &len))) break;
        lbo_err *e = &out[n++];
        char *s = uz(st, 5), *m = uz(msg, len < 1024 ? len : 1023);
        snprintf(e->state, sizeof e->state, "%s", s);
        snprintf(e->msg, sizeof e->msg, "%s", m);
        e->native = (int)native;
        free(s); free(m);
    }
    return n;
}
static void diag(SQLSMALLINT type, SQLHANDLE h) { nerrs = diag_into(type, h, errs, 8); }
/* one error in place of those of the driver (ado_odbc.inc: SSPI through FreeTDS) */
void lbo_seterr(const char *state, int native, const char *msg)
{
    nerrs = 1;
    snprintf(errs[0].state, sizeof errs[0].state, "%s", state);
    snprintf(errs[0].msg, sizeof errs[0].msg, "%s", msg);
    errs[0].native = native;
}
static void fail(const char *state, const char *msg)
{
    nerrs = 1;
    snprintf(errs[0].state, sizeof errs[0].state, "%s", state);
    snprintf(errs[0].msg, sizeof errs[0].msg, "%s", msg);
    errs[0].native = 0;
}

/* ---------------------------------------------------------------- connections */
struct lbo_conn { SQLHDBC dbc; };
struct lbo_stmt {
    SQLHSTMT st;
    lbo_conn *c;
    struct pbuf { SQLLEN ind; void *data; int ctype, kind; SQLLEN cap; } **pb; int npb;  /* the values bound to the
                                                                parameters: each where the driver keeps its address
                                                                (ctype, kind, cap: an output parameter's buffer) */
    int nodata;
};

lbo_conn *lbo_connect(const char *cs, char *outcs, int outlen) { return lbo_connect_v(cs, outcs, outlen, 2); }
/* ver 3: through an environment of ODBC 3 - the results of a batch as SQL Server's OLE DB provider gives them (each
   PRINT of the batch a result of its own, the row counts of the statements in a procedure; the ODBC 2 behaviour of
   MSDASQL leaves them out: VB6 oracle tests/db/d_nextrs64, VB-TESTS/DEV-64B probe_ms2/3.txt) */
lbo_conn *lbo_connect_v(const char *cs, char *outcs, int outlen, int ver)
{
    nerrs = 0; ninfos = 0;
    if (!lbo_available()) {
#ifdef _WIN32
        fail("IM002", "[Microsoft][ODBC Driver Manager] Data source name not found and no default driver specified");
#else
        fail("IM002", "ODBC is not installed (unixODBC: sudo apt install unixodbc)");
#endif
        return 0;
    }
    SQLHDBC dbc;
    SQLHENV env = O.env;
    if (ver == 3) {
        if (!O.env3) {
            if (!SQL_SUCCEEDED(O.AllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &O.env3))) { O.env3 = 0; fail("HY001", "Memory allocation error"); return 0; }
            O.SetEnvAttr(O.env3, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)(intptr_t)3, 0);
        }
        env = O.env3;
    }
    if (!SQL_SUCCEEDED(O.AllocHandle(SQL_HANDLE_DBC, env, &dbc))) { diag(SQL_HANDLE_ENV, env); return 0; }
    SQLWCHAR *w = wz(cs), out[2048];
    SQLSMALLINT olen = 0;
    SQLRETURN r = O.DriverConnectW(dbc, 0, w, SQL_NTS, out, 2048, &olen, SQL_DRIVER_NOPROMPT);
    free(w);
    if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_DBC, dbc); O.FreeHandle(SQL_HANDLE_DBC, dbc); return 0; }
    if (outcs && outlen > 0) { char *o = uz(out, olen < 2048 ? olen : 2047); snprintf(outcs, (size_t)outlen, "%s", o); free(o); }
    lbo_conn *c = (lbo_conn *)calloc(1, sizeof *c);
    c->dbc = dbc;
    return c;
}
void lbo_disconnect(lbo_conn *c)
{
    if (!c) return;
    O.Disconnect(c->dbc);
    O.FreeHandle(SQL_HANDLE_DBC, c->dbc);
    free(c);
}
int lbo_info(lbo_conn *c, int what, char *buf, int len)
{
    SQLWCHAR w[512]; SQLSMALLINT n = 0;
    buf[0] = 0;
    if (!SQL_SUCCEEDED(O.GetInfoW(c->dbc, (SQLUSMALLINT)what, w, sizeof w, &n))) return -1;
    char *s = uz(w, n / (SQLSMALLINT)sizeof(SQLWCHAR));
    snprintf(buf, (size_t)len, "%s", s);
    free(s);
    return 0;
}
int lbo_info_int(lbo_conn *c, int what, long *out)
{
    union { SQLUINTEGER u; SQLUSMALLINT s; } v; SQLSMALLINT n = 0;
    v.u = 0;
    if (!SQL_SUCCEEDED(O.GetInfoW(c->dbc, (SQLUSMALLINT)what, &v, sizeof v, &n))) return -1;
    *out = n == 2 ? (long)v.s : (long)v.u;
    return 0;
}
int lbo_autocommit(lbo_conn *c, int on)
{
    SQLRETURN r = O.SetConnectAttrW(c->dbc, SQL_ATTR_AUTOCOMMIT, (SQLPOINTER)(intptr_t)(on ? SQL_AUTOCOMMIT_ON : SQL_AUTOCOMMIT_OFF), 0);
    if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_DBC, c->dbc); return -1; }
    return 0;
}
int lbo_endtran(lbo_conn *c, int commit)
{
    SQLRETURN r = O.EndTran(SQL_HANDLE_DBC, c->dbc, commit ? SQL_COMMIT : SQL_ROLLBACK);
    if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_DBC, c->dbc); return -1; }
    return 0;
}

/* the names of the drivers installed (one per line) */
/* ---------------------------------------------------------------- DBEngine.RegisterDatabase
 * a data source of the user: its driver (SQLWriteDSNToIni) and its attributes, "keyword=value" lines
 * (SQLWritePrivateProfileString in ODBC.INI); the installer library of the system (Linux: unixODBC's
 * libodbcinst.so.2, Windows: odbccp32.dll), loaded here. Without the driver's own setup dialog (Silent). */
int lbo_register(const char *dsn, const char *driver, const char *attrs)
{
#ifdef _WIN32
    HMODULE h = LoadLibraryW(L"odbccp32.dll");
    if (!h) return 0;
    BOOL (WINAPI *wdsn)(LPCWSTR, LPCWSTR);
    BOOL (WINAPI *wpps)(LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR);
    *(void **)&wdsn = (void *)GetProcAddress(h, "SQLWriteDSNToIniW");
    *(void **)&wpps = (void *)GetProcAddress(h, "SQLWritePrivateProfileStringW");
#else
    void *h = dlopen("libodbcinst.so.2", RTLD_NOW | RTLD_GLOBAL);
    if (!h) h = dlopen("libodbcinst.so", RTLD_NOW | RTLD_GLOBAL);
    if (!h) h = dlopen("libiodbcinst.so.2", RTLD_NOW | RTLD_GLOBAL);
    if (!h) return 0;
    int (*wdsn)(const char *, const char *);
    int (*wpps)(const char *, const char *, const char *, const char *);
    *(void **)&wdsn = dlsym(h, "SQLWriteDSNToIni");
    *(void **)&wpps = dlsym(h, "SQLWritePrivateProfileString");
#endif
    if (!wdsn || !wpps || !dsn || !*dsn || !driver || !*driver) return 0;
    {   /* a driver of the system (VB6 d_dao7: a driver that is not there, 3146) */
        char list[8192], *q;
        if (lbo_drivers(list, sizeof list) == 0) {
            size_t dn = strlen(driver);
            int found = 0;
            for (q = list; *q; ) {
                char *e = strchr(q, '\n');
                size_t n = e ? (size_t)(e - q) : strlen(q);
                if (n == dn && !strncasecmp(q, driver, n)) { found = 1; break; }
                q += n + (e ? 1 : 0);
            }
            if (!found) return 0;
        }
    }
#ifdef _WIN32
    SQLWCHAR *wd = wz(dsn), *wv = wz(driver);
    int ok = wdsn((LPCWSTR)wd, (LPCWSTR)wv);
    free(wv);
#else
    int ok = wdsn(dsn, driver);
#endif
    /* the attributes: lines (vbCr, vbLf) or ";" of keyword=value */
    const char *p = attrs ? attrs : "";
    while (ok && *p) {
        size_t n = strcspn(p, "\r\n;");
        if (n > 0) {
            char *kv = (char *)malloc(n + 1);
            memcpy(kv, p, n); kv[n] = 0;
            char *eq = strchr(kv, '=');
            if (eq) {
                *eq = 0;
                char *k = kv, *v = eq + 1;
                while (*k == ' ') k++;
#ifndef _WIN32
                /* a file as App.Path & "\x.db" gives it (as the connection strings of ado_odbc.inc) */
                if ((!strcasecmp(k, "Database") || !strcasecmp(k, "DBQ") || !strcasecmp(k, "DBNAME")) &&
                    (strchr(v, '/') || (v[0] && v[1] == ':')))
                    for (char *c = v; *c; c++) if (*c == '\\') *c = '/';
#endif
#ifdef _WIN32
                SQLWCHAR *wk = wz(k), *wval = wz(v), *wf = wz("ODBC.INI");
                ok = wpps((LPCWSTR)wd, (LPCWSTR)wk, (LPCWSTR)wval, (LPCWSTR)wf);
                free(wk); free(wval); free(wf);
#else
                ok = wpps(dsn, k, v, "ODBC.INI");
#endif
            }
            free(kv);
        }
        p += n;
        if (*p) p++;
    }
#ifdef _WIN32
    free(wd);
#else
    /* unixODBC keeps what it read of the files: the next connection reads the data source written now (its cache
     * goes by the time of the file, in seconds: two registrations in a second, VB6 d_dao7) */
    void (*clear)(void);
    *(void **)&clear = dlsym(h, "__clear_ini_cache");
    if (clear) clear();
#endif
    return ok ? 1 : 0;
}

int lbo_drivers(char *buf, int len)
{
    buf[0] = 0;
    if (!lbo_available()) return -1;
    SQLWCHAR d[256], a[1024];
    SQLSMALLINT dl, al;
    SQLUSMALLINT dir = SQL_FETCH_FIRST;
    size_t k = 0;
    while (SQL_SUCCEEDED(O.DriversW(O.env, dir, d, 256, &dl, a, 1024, &al))) {
        char *s = uz(d, -1);
        size_t n = strlen(s);
        if (k + n + 2 < (size_t)len) { memcpy(buf + k, s, n); k += n; buf[k++] = '\n'; buf[k] = 0; }
        free(s);
        dir = SQL_FETCH_NEXT;
    }
    return 0;
}

/* ---------------------------------------------------------------- statements */
lbo_stmt *lbo_stmt_new(lbo_conn *c)
{
    SQLHSTMT st;
    if (!SQL_SUCCEEDED(O.AllocHandle(SQL_HANDLE_STMT, c->dbc, &st))) { diag(SQL_HANDLE_DBC, c->dbc); return 0; }
    lbo_stmt *s = (lbo_stmt *)calloc(1, sizeof *s);
    s->st = st; s->c = c;
    return s;
}
static void free_params(lbo_stmt *s)
{
    for (int i = 0; i < s->npb; i++) { free(s->pb[i]->data); free(s->pb[i]); }
    free(s->pb); s->pb = 0; s->npb = 0;
}
void lbo_stmt_free(lbo_stmt *s)
{
    if (!s) return;
    O.FreeHandle(SQL_HANDLE_STMT, s->st);
    free_params(s);
    free(s);
}
static int check(lbo_stmt *s, SQLRETURN r)
{
    if (r == SQL_NO_DATA) { s->nodata = 1; return 0; }
    if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_STMT, s->st); return -1; }
    if (r == SQL_SUCCESS_WITH_INFO) { nerrs = 0; ninfos = diag_into(SQL_HANDLE_STMT, s->st, infos, 16); }
    return 0;
}
int lbo_prepare(lbo_stmt *s, const char *sql)
{
    nerrs = 0; ninfos = 0; s->nodata = 0;
    SQLWCHAR *w = wz(sql);
    SQLRETURN r = O.PrepareW(s->st, w, SQL_NTS);
    free(w);
    return check(s, r);
}
int lbo_exec_direct(lbo_stmt *s, const char *sql)
{
    nerrs = 0; ninfos = 0; s->nodata = 0;
    SQLWCHAR *w = wz(sql);
    SQLRETURN r = O.ExecDirectW(s->st, w, SQL_NTS);
    free(w);
    return check(s, r);
}
int lbo_execute(lbo_stmt *s) { nerrs = 0; ninfos = 0; s->nodata = 0; return check(s, O.Execute(s->st)); }
/* the statement gave nothing at all (SQL_NO_DATA of SQLExecute / SQLExecDirect: a procedure without results, ODBC 3) */
int lbo_nodata(lbo_stmt *s) { return s->nodata; }
int lbo_nparams(lbo_stmt *s) { SQLSMALLINT n = 0; if (!SQL_SUCCEEDED(O.NumParams(s->st, &n))) return -1; return n; }
int lbo_describe_param(lbo_stmt *s, int i, int *sqltype, unsigned long *size, int *dec, int *nullable)
{
    SQLSMALLINT t = 0, d = 0, nl = 0; SQLULEN z = 0;
    if (!SQL_SUCCEEDED(O.DescribeParam(s->st, (SQLUSMALLINT)i, &t, &z, &d, &nl))) return -1;
    *sqltype = t; *size = (unsigned long)z; *dec = d; *nullable = nl;
    return 0;
}

/* a value for parameter i (1-based) */
int lbo_bind(lbo_stmt *s, int i, int kind, long long iv, double dv, const char *text, int len, int sqltype)
{
    if (i > s->npb) {
        s->pb = (struct pbuf **)realloc(s->pb, sizeof *s->pb * (size_t)i);
        for (int k = s->npb; k < i; k++) s->pb[k] = (struct pbuf *)calloc(1, sizeof **s->pb);
        s->npb = i;
    }
    struct pbuf *b = s->pb[i - 1];
    free(b->data); b->data = 0;
    SQLSMALLINT ctype, stype;
    SQLULEN col = 0;
    switch (kind) {
    case LBO_NULL:
        b->ind = SQL_NULL_DATA;
        return check(s, O.BindParameter(s->st, (SQLUSMALLINT)i, SQL_PARAM_INPUT, SQL_C_CHAR, sqltype ? (SQLSMALLINT)sqltype : SQL_VARCHAR, 1, 0, 0, 0, &b->ind));
    case LBO_INT: case LBO_BOOL:
        b->data = malloc(sizeof(long long)); *(long long *)b->data = iv; b->ind = 0;
        ctype = SQL_C_SBIGINT; stype = kind == LBO_BOOL ? SQL_BIT : sqltype ? (SQLSMALLINT)sqltype : SQL_INTEGER;
        if (stype == SQL_INTEGER && (iv > 2147483647LL || iv < -2147483648LL)) stype = SQL_BIGINT;
        break;
    case LBO_DBL:
        b->data = malloc(sizeof(double)); *(double *)b->data = dv; b->ind = 0;
        ctype = SQL_C_DOUBLE; stype = SQL_DOUBLE;
        break;
    case LBO_BIN:
        b->data = malloc((size_t)len + 1); memcpy(b->data, text, (size_t)len); b->ind = len;
        ctype = SQL_C_BINARY; stype = SQL_LONGVARBINARY; col = (SQLULEN)(len ? len : 1);
        break;
    default: {                                  /* text, a date as text, a decimal as text */
        SQLWCHAR *w = wz(text);
        long n = 0; while (w[n]) n++;
        b->data = w; b->ind = (SQLLEN)(n * (long)sizeof(SQLWCHAR));
        ctype = SQL_C_WCHAR;
        stype = kind == LBO_DATE ? 11 /* SQL_TIMESTAMP */ : kind == LBO_DEC ? SQL_NUMERIC : SQL_WVARCHAR;
        col = (SQLULEN)(n ? n : 1);
        if (kind == LBO_DATE) {                 /* a date, a time or both: as the column has it */
            int dt = sqltype == 9 || sqltype == 91, tm = sqltype == 10 || sqltype == 92;
            stype = dt ? 9 : tm ? 10 : 11;
            col = dt ? 10 : tm ? 8 : 19;
        }
        if (kind == LBO_DEC) col = 38;
        if (kind == LBO_TEXT && sqltype && sqltype != SQL_WVARCHAR) stype = (SQLSMALLINT)sqltype;
        break;
    }
    }
    return check(s, O.BindParameter(s->st, (SQLUSMALLINT)i, SQL_PARAM_INPUT, ctype, stype, col,
                                    (SQLSMALLINT)(kind == LBO_DEC ? 10 : 0), b->data, b->ind > 0 ? b->ind : 0, &b->ind));
}

/* an output parameter i (io: 2 input and output, 4 output; SQL_PARAM_INPUT_OUTPUT / SQL_PARAM_OUTPUT) of the kind
   LBO_INT / LBO_BOOL / LBO_DBL / LBO_BIN, else text (a date, a decimal, a string: as the driver writes them); size:
   of a string or binary value, 0 for the default (Phase 64 part 2: Command parameters adParamOutput, adParamInputOutput,
   adParamReturnValue) */
int lbo_bind_out(lbo_stmt *s, int i, int io, int kind, long long iv, double dv, const char *text, int len, int sqltype, long size)
{
    if (i > s->npb) {
        s->pb = (struct pbuf **)realloc(s->pb, sizeof *s->pb * (size_t)i);
        for (int k = s->npb; k < i; k++) s->pb[k] = (struct pbuf *)calloc(1, sizeof **s->pb);
        s->npb = i;
    }
    struct pbuf *b = s->pb[i - 1];
    free(b->data); b->data = 0;
    int null = kind == LBO_NULL;
    SQLSMALLINT ctype, stype;
    SQLULEN col = 0;
    SQLSMALLINT dec = 0;
    if (null) kind = sqltype == SQL_INTEGER || sqltype == SQL_SMALLINT || sqltype == SQL_TINYINT || sqltype == SQL_BIGINT ? LBO_INT :
                     sqltype == SQL_BIT ? LBO_BOOL : sqltype == SQL_DOUBLE || sqltype == SQL_REAL || sqltype == SQL_FLOAT ? LBO_DBL :
                     sqltype == SQL_BINARY || sqltype == SQL_VARBINARY || sqltype == SQL_LONGVARBINARY ? LBO_BIN : LBO_TEXT;
    switch (kind) {
    case LBO_INT: case LBO_BOOL:
        b->cap = sizeof(long long); b->data = calloc(1, (size_t)b->cap); *(long long *)b->data = iv;
        ctype = SQL_C_SBIGINT; stype = kind == LBO_BOOL ? SQL_BIT : sqltype ? (SQLSMALLINT)sqltype : SQL_INTEGER;
        break;
    case LBO_DBL:
        b->cap = sizeof(double); b->data = calloc(1, (size_t)b->cap); *(double *)b->data = dv;
        ctype = SQL_C_DOUBLE; stype = sqltype ? (SQLSMALLINT)sqltype : SQL_DOUBLE;
        break;
    case LBO_BIN: {
        long n = size > 0 ? size : 8000;
        if (len > n) n = len;
        b->cap = n; b->data = calloc(1, (size_t)n + 1);
        if (text && len > 0) memcpy(b->data, text, (size_t)len);
        ctype = SQL_C_BINARY; stype = SQL_VARBINARY; col = (SQLULEN)n;
        break;
    }
    default: {
        long n = size > 0 ? size : 4000;
        SQLWCHAR *w = wz(text && !null ? text : "");
        long wl = 0; while (w[wl]) wl++;
        if (wl > n) n = wl;
        b->cap = (SQLLEN)((n + 1) * (long)sizeof(SQLWCHAR));
        b->data = calloc(1, (size_t)b->cap);
        memcpy(b->data, w, (size_t)wl * sizeof(SQLWCHAR));
        free(w);
        ctype = SQL_C_WCHAR;
        stype = sqltype ? (SQLSMALLINT)sqltype : SQL_WVARCHAR;
        col = (SQLULEN)n;
        if (stype == SQL_NUMERIC || stype == SQL_DECIMAL) { col = 38; dec = 10; }
        if (stype == SQL_TIMESTAMP || stype == SQL_TYPE_TIMESTAMP) { col = 23; dec = 3; }
        len = (int)(wl * (long)sizeof(SQLWCHAR));
        break;
    }
    }
    b->ctype = ctype; b->kind = kind;
    b->ind = null || io == 4 ? SQL_NULL_DATA : kind == LBO_INT || kind == LBO_BOOL || kind == LBO_DBL ? 0 : (SQLLEN)len;
    return check(s, O.BindParameter(s->st, (SQLUSMALLINT)i, (SQLSMALLINT)io, ctype, stype, col, dec, b->data, b->cap, &b->ind));
}
/* the value of output parameter i after the statement (all of its results read) */
int lbo_param_get(lbo_stmt *s, int i, lbo_val *v)
{
    memset(v, 0, sizeof *v);
    if (i < 1 || i > s->npb || !s->pb[i - 1]->data || !s->pb[i - 1]->ctype) return -1;
    struct pbuf *b = s->pb[i - 1];
    if (b->ind == SQL_NULL_DATA) { v->kind = LBO_NULL; return 0; }
    switch (b->ctype) {
    case SQL_C_SBIGINT: v->kind = b->kind == LBO_BOOL ? LBO_BOOL : LBO_INT; v->iv = *(long long *)b->data; return 0;
    case SQL_C_DOUBLE: v->kind = LBO_DBL; v->dv = *(double *)b->data; return 0;
    case SQL_C_BINARY: {
        long n = b->ind > b->cap ? (long)b->cap : (long)b->ind;
        v->kind = LBO_BIN; v->s = malloc((size_t)n + 1); memcpy(v->s, b->data, (size_t)n); v->len = (int)n;
        return 0;
    }
    default: {
        long n = (b->ind > b->cap - (SQLLEN)sizeof(SQLWCHAR) ? (long)b->cap - (long)sizeof(SQLWCHAR) : (long)b->ind) / (long)sizeof(SQLWCHAR);
        v->kind = LBO_TEXT; v->s = uz((SQLWCHAR *)b->data, n < 0 ? 0 : n); v->len = (int)strlen(v->s);
        return 0;
    }
    }
}

int lbo_ncols(lbo_stmt *s) { SQLSMALLINT n = 0; if (!SQL_SUCCEEDED(O.NumResultCols(s->st, &n))) { diag(SQL_HANDLE_STMT, s->st); return -1; } return n; }
long lbo_rowcount(lbo_stmt *s) { SQLLEN n = -1; if (!SQL_SUCCEEDED(O.RowCount(s->st, &n))) return -1; return (long)n; }

static void attr_str(lbo_stmt *s, int i, int what, char *out, int len)
{
    SQLWCHAR w[512]; SQLSMALLINT n = 0;
    out[0] = 0;
    if (!SQL_SUCCEEDED(O.ColAttributeW(s->st, (SQLUSMALLINT)i, (SQLUSMALLINT)what, w, sizeof w, &n, 0))) return;
    char *u = uz(w, n / (SQLSMALLINT)sizeof(SQLWCHAR));
    snprintf(out, (size_t)len, "%s", u);
    free(u);
}
static long attr_num(lbo_stmt *s, int i, int what)
{
    SQLLEN v = 0;
    if (!SQL_SUCCEEDED(O.ColAttributeW(s->st, (SQLUSMALLINT)i, (SQLUSMALLINT)what, 0, 0, 0, &v))) return -1;
    return (long)v;
}
int lbo_colinfo_get(lbo_stmt *s, int i, lbo_colinfo *ci)
{
    memset(ci, 0, sizeof *ci);
    SQLWCHAR w[512]; SQLSMALLINT nl = 0, t = 0, d = 0, nu = 0; SQLULEN z = 0;
    if (!SQL_SUCCEEDED(O.DescribeColW(s->st, (SQLUSMALLINT)i, w, 512, &nl, &t, &z, &d, &nu))) { diag(SQL_HANDLE_STMT, s->st); return -1; }
    char *u = uz(w, nl < 512 ? nl : 511);
    snprintf(ci->name, sizeof ci->name, "%s", u);
    free(u);
    ci->sqltype = t; ci->size = (unsigned long)z; ci->decimals = d; ci->nullable = nu;
    attr_str(s, i, SQL_DESC_BASE_TABLE_NAME, ci->basetable, sizeof ci->basetable);
    if (!ci->basetable[0]) attr_str(s, i, SQL_DESC_TABLE_NAME, ci->basetable, sizeof ci->basetable);
    attr_str(s, i, SQL_DESC_BASE_COLUMN_NAME, ci->basecol, sizeof ci->basecol);
    ci->autoinc = attr_num(s, i, SQL_DESC_AUTO_UNIQUE_VALUE) == SQL_TRUE;
    ci->unsignd = attr_num(s, i, SQL_DESC_UNSIGNED) == SQL_TRUE;
    long up = attr_num(s, i, SQL_DESC_UPDATABLE);
    ci->updatable = up < 0 ? 1 : up != SQL_ATTR_READONLY;
    long oct = attr_num(s, i, SQL_DESC_OCTET_LENGTH);
    ci->octets = oct > 0 ? (unsigned long)oct : 0;
    return 0;
}

int lbo_fetch(lbo_stmt *s)
{
    SQLRETURN r = O.Fetch(s->st);
    if (r == SQL_NO_DATA) return 0;
    if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_STMT, s->st); return -1; }
    return 1;
}
/* the next result of the statement: 1 there is one (its messages in lbo_infos), 0 no more, -1 an error (lbo_errs) -
   SQLMoreResults goes on to the result after a failed statement on the next call */
int lbo_more(lbo_stmt *s)
{
    nerrs = 0; ninfos = 0;
    SQLRETURN r = O.MoreResults(s->st);
    if (r == SQL_NO_DATA) return 0;
    if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_STMT, s->st); return -1; }
    if (r == SQL_SUCCESS_WITH_INFO) ninfos = diag_into(SQL_HANDLE_STMT, s->st, infos, 16);
    return 1;
}
void lbo_close_cursor(lbo_stmt *s) { O.CloseCursor(s->st); }

static int get_long(lbo_stmt *s, int i, SQLSMALLINT ctype, lbo_val *v)
{
    size_t cap = 1024, n = 0;
    char *buf = (char *)malloc(cap);
    int unit = ctype == SQL_C_WCHAR ? (int)sizeof(SQLWCHAR) : 1;
    for (;;) {
        SQLLEN ind = 0;
        SQLLEN room = (SQLLEN)(cap - n);
        SQLRETURN r = O.GetData(s->st, (SQLUSMALLINT)i, ctype, buf + n, room, &ind);
        if (r == SQL_NO_DATA) break;
        if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_STMT, s->st); free(buf); return -1; }
        if (ind == SQL_NULL_DATA) { free(buf); v->kind = LBO_NULL; return 0; }
        size_t got;
        if (r == SQL_SUCCESS_WITH_INFO && (ind == SQL_NO_TOTAL || ind >= room - (ctype == SQL_C_WCHAR ? unit : 0))) {
            got = (size_t)room - (ctype == SQL_C_WCHAR ? (size_t)unit : 0);
            got -= got % (size_t)unit;
            n += got;
            cap = cap * 2 + (ind > 0 ? (size_t)ind : 0);
            buf = (char *)realloc(buf, cap);
            continue;
        }
        n += (size_t)ind;
        break;
    }
    if (ctype == SQL_C_WCHAR) {
        v->s = uz((SQLWCHAR *)buf, (long)(n / (size_t)unit));
        v->len = (int)strlen(v->s);
        free(buf);
    } else { v->s = buf; v->len = (int)n; }
    return 0;
}

/* the value of column i (1-based) of the current row, by its SQL type */
int lbo_get(lbo_stmt *s, int i, int sqltype, lbo_val *v)
{
    memset(v, 0, sizeof *v);
    SQLLEN ind = 0;
    switch (sqltype) {
    case SQL_TINYINT: case SQL_SMALLINT: case SQL_INTEGER: case SQL_BIGINT: case SQL_BIT: {
        long long x = 0;
        SQLRETURN r = O.GetData(s->st, (SQLUSMALLINT)i, SQL_C_SBIGINT, &x, 0, &ind);
        if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_STMT, s->st); return -1; }
        if (ind == SQL_NULL_DATA) { v->kind = LBO_NULL; return 0; }
        v->kind = sqltype == SQL_BIT ? LBO_BOOL : LBO_INT; v->iv = x;
        return 0;
    }
    case SQL_REAL: case SQL_FLOAT: case SQL_DOUBLE: {
        double x = 0;
        SQLRETURN r = O.GetData(s->st, (SQLUSMALLINT)i, SQL_C_DOUBLE, &x, 0, &ind);
        if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_STMT, s->st); return -1; }
        if (ind == SQL_NULL_DATA) { v->kind = LBO_NULL; return 0; }
        v->kind = LBO_DBL; v->dv = x;
        return 0;
    }
    case SQL_TYPE_DATE: case SQL_TYPE_TIME: case SQL_TYPE_TIMESTAMP: case SQL_DATE: case SQL_TIME: case SQL_TIMESTAMP: {
        SQL_TIMESTAMP_STRUCT ts; memset(&ts, 0, sizeof ts);
        SQLRETURN r = O.GetData(s->st, (SQLUSMALLINT)i, 11 /* SQL_C_TIMESTAMP (ODBC 2) */, &ts, sizeof ts, &ind);
        if (!SQL_SUCCEEDED(r)) { diag(SQL_HANDLE_STMT, s->st); return -1; }
        if (ind == SQL_NULL_DATA) { v->kind = LBO_NULL; return 0; }
        char b[64];
        snprintf(b, sizeof b, "%04d-%02u-%02u %02u:%02u:%02u", ts.year, ts.month, ts.day, ts.hour, ts.minute, ts.second);
        v->kind = LBO_DATE; v->s = strdup(b); v->len = (int)strlen(b);
        return 0;
    }
    case SQL_BINARY: case SQL_VARBINARY: case SQL_LONGVARBINARY:
        v->kind = LBO_BIN;
        return get_long(s, i, SQL_C_BINARY, v);
    case SQL_NUMERIC: case SQL_DECIMAL:
        v->kind = LBO_DEC;
        return get_long(s, i, SQL_C_WCHAR, v);
    default:
        v->kind = LBO_TEXT;
        return get_long(s, i, SQL_C_WCHAR, v);
    }
}
void lbo_val_free(lbo_val *v) { free(v->s); v->s = 0; }

/* ---------------------------------------------------------------- the catalog */
static SQLWCHAR *wn(const char *s) { return s ? wz(s) : 0; }
int lbo_tables(lbo_stmt *s, const char *cat, const char *sch, const char *tab, const char *types)
{
    SQLWCHAR *a = wn(cat), *b = wn(sch), *c = wn(tab), *d = wn(types);
    SQLRETURN r = O.TablesW(s->st, a, a ? SQL_NTS : 0, b, b ? SQL_NTS : 0, c, c ? SQL_NTS : 0, d, d ? SQL_NTS : 0);
    free(a); free(b); free(c); free(d);
    return check(s, r);
}
int lbo_columns(lbo_stmt *s, const char *cat, const char *sch, const char *tab, const char *col)
{
    SQLWCHAR *a = wn(cat), *b = wn(sch), *c = wn(tab), *d = wn(col);
    SQLRETURN r = O.ColumnsW(s->st, a, a ? SQL_NTS : 0, b, b ? SQL_NTS : 0, c, c ? SQL_NTS : 0, d, d ? SQL_NTS : 0);
    free(a); free(b); free(c); free(d);
    return check(s, r);
}
int lbo_primary_keys(lbo_stmt *s, const char *cat, const char *sch, const char *tab)
{
    SQLWCHAR *a = wn(cat), *b = wn(sch), *c = wn(tab);
    SQLRETURN r = O.PrimaryKeysW(s->st, a, a ? SQL_NTS : 0, b, b ? SQL_NTS : 0, c, c ? SQL_NTS : 0);
    free(a); free(b); free(c);
    return check(s, r);
}
/* the stored procedures of the database (SQLProcedures: 3 PROCEDURE_NAME), the parameters and columns of one
 * (SQLProcedureColumns: 4 COLUMN_NAME, 5 COLUMN_TYPE, 6 DATA_TYPE); -1 when the driver manager has none */
int lbo_procedures(lbo_stmt *s, const char *proc)
{
    if (!O.ProceduresW) return -1;
    SQLWCHAR *c = wn(proc);
    SQLRETURN r = O.ProceduresW(s->st, 0, 0, 0, 0, c, c ? SQL_NTS : 0);
    free(c);
    return check(s, r);
}
int lbo_procedure_columns(lbo_stmt *s, const char *proc)
{
    if (!O.ProcedureColumnsW) return -1;
    SQLWCHAR *c = wn(proc);
    SQLRETURN r = O.ProcedureColumnsW(s->st, 0, 0, 0, 0, c, c ? SQL_NTS : 0, 0, 0);
    free(c);
    return check(s, r);
}
/* the indexes of a table (SQLStatistics; unique_only: SQL_INDEX_UNIQUE) */
int lbo_statistics(lbo_stmt *s, const char *cat, const char *sch, const char *tab, int unique_only)
{
    SQLWCHAR *a = wn(cat), *b = wn(sch), *c = wn(tab);
    SQLRETURN r = O.StatisticsW(s->st, a, a ? SQL_NTS : 0, b, b ? SQL_NTS : 0, c, c ? SQL_NTS : 0,
                                (SQLUSMALLINT)(unique_only ? 0 : 1), (SQLUSMALLINT)1);   /* SQL_INDEX_UNIQUE / ALL, SQL_ENSURE */
    free(a); free(b); free(c);
    return check(s, r);
}
