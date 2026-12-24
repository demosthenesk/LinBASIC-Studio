/* lbsdicli.c - LinBASIC Studio: the client object that SQL Server's debugging interface (SDI.DLL, loaded by
 * sp_sdidebug) calls back while it debugs a procedure on the server (Phase 64 part 3; the T-SQL Debugger's "server
 * mode"). A COM local server of its own class (CLSID_LBSDI) with the event interface SDI expects (IID {124765A9-...},
 * dual, marshaled by OLE Automation); it is our own code, written from the interface's layout (no file of Visual
 * Basic or SQL Server is used or shipped).
 *
 * The IDE (Linux or Windows) runs "sp_sdidebug 'on', 'SDI', '<machine>', n, n, <blob>" on the debugged connection,
 * the blob naming this class: SDI (in the SQL Server service, which must run under a user account) creates the object
 * on <machine> - the SQL Server machine itself (the "relay": the call stays local, no client has to let SQL Server's
 * anonymous DCOM call in, and the IDE may run on Linux) or the IDE's Windows machine (as VB6's vbsdicli.exe). The
 * events are notifications (each answered at once, as VB6's object answers them); this program LISTENS on a TCP port
 * (47164, or /port N) and the IDE connects after sp_sdidebug 'on' and sends {"spid":N}: the events of that spid are
 * sent to it as JSON lines (those that came before first), and the IDE's {"call":dispid,"args":[...],"id":k} are run
 * on the debugger's command object that SDI gave with SetCallback (1 Continue, 3 SetLocalsAndParams, 4 GetGlobal), the
 * answer {"id":k,"hr":..,"res":..} sent back. It ends 5 seconds after its last object and connection have gone.
 *
 *   lbsdicli.exe /regserver [/machine] [/interactive] [/port N] [/log]
 *                                        register (per user, or for all users - what the SQL Server service needs -;
 *                                        RunAs Interactive User), and the event interface's type library when the
 *                                        machine has none (made here with ICreateTypeLib2)
 *   lbsdicli.exe /unregserver [/machine] remove what /regserver wrote
 *   lbsdicli.exe -Embedding               started by COM
 *   lbsdicli.exe /forward {CLSID}         (tests) registered as "TreatAs" of another class: each event is logged
 *                                        (beside this program) and passed on to that class
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <ole2.h>
#include <oaidl.h>
#include <oleauto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <shellapi.h>

static const GUID IID_ISDIEvent = {0x124765A9, 0x7866, 0x11CF, {0xBF, 0x3B, 0x00, 0xA0, 0xD1, 0x00, 0x03, 0xFA}};
static const GUID CLSID_LBSDI = {0x12182DA2, 0x3BE7, 0x44FE, {0x88, 0x58, 0xCA, 0xEE, 0x30, 0x9F, 0x38, 0x22}};
static const GUID LIBID_LBSDI = {0x6013BB65, 0x6977, 0x4AF0, {0xAF, 0xA3, 0xA1, 0xE8, 0x04, 0x86, 0x27, 0x83}};
#define CLSID_LBSDI_S L"{12182DA2-3BE7-44FE-8858-CAEE309F3822}"
#define LIBID_LBSDI_S L"{6013BB65-6977-4AF0-AFA3-A1E804862783}"
#define IID_ISDIEVENT_S L"{124765A9-7866-11CF-BF3B-00A0D10003FA}"
#define PROGID_S L"LinBASIC.SDIEvent"

/* ---------------------------------------------------------------- log */
static FILE *logf;
static CRITICAL_SECTION logcs;
static void logw(const char *fmt, ...)
{
    va_list ap;
    if (!logf) return;
    EnterCriticalSection(&logcs);
    {
        SYSTEMTIME t; GetLocalTime(&t);
        fprintf(logf, "%02d:%02d:%02d.%03d [%lu] ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, GetCurrentThreadId());
    }
    va_start(ap, fmt); vfprintf(logf, fmt, ap); va_end(ap);
    fputc('\n', logf); fflush(logf);
    LeaveCriticalSection(&logcs);
}
static void open_log(int always)
{
    char p[MAX_PATH + 32];
    DWORD n = GetEnvironmentVariableA("LBSDI_LOG", p, MAX_PATH);
    if (!n || n >= MAX_PATH) {
        char *dot;
        if (!always) return;                                   /* /forward: lbsdicli.log beside the program */
        n = GetModuleFileNameA(NULL, p, MAX_PATH);
        if (!n || n >= MAX_PATH - 8) return;
        dot = strrchr(p, '.');
        strcpy(dot ? dot : p + n, ".log");
    }
    logf = fopen(p, "a");
}

/* ---------------------------------------------------------------- JSON out (one line) */
typedef struct { char *p; size_t n, cap; } sbuf;
static void sb_put(sbuf *b, const char *s, size_t n)
{
    if (b->n + n + 1 > b->cap) {
        size_t c = b->cap ? b->cap * 2 : 256;
        while (c < b->n + n + 1) c *= 2;
        b->p = realloc(b->p, c); b->cap = c;
    }
    memcpy(b->p + b->n, s, n); b->n += n; b->p[b->n] = 0;
}
static void sb_s(sbuf *b, const char *s) { sb_put(b, s, strlen(s)); }
static void sb_f(sbuf *b, const char *fmt, ...)
{
    char t[128]; va_list ap; int n;
    va_start(ap, fmt); n = _vsnprintf(t, sizeof t - 1, fmt, ap); va_end(ap);
    if (n < 0) n = sizeof t - 1;
    t[n] = 0; sb_put(b, t, (size_t)n);
}
static void sb_wstr(sbuf *b, const WCHAR *w, int len)          /* a JSON string (UTF-8) */
{
    int i;
    sb_put(b, "\"", 1);
    for (i = 0; i < len; i++) {
        unsigned c = w[i];
        char t[8];
        if (c == '"' || c == '\\') { t[0] = '\\'; t[1] = (char)c; sb_put(b, t, 2); }
        else if (c < 0x20) { sb_f(b, "\\u%04x", c); }
        else if (c < 0x80) { t[0] = (char)c; sb_put(b, t, 1); }
        else if (c < 0x800) { t[0] = (char)(0xC0 | (c >> 6)); t[1] = (char)(0x80 | (c & 63)); sb_put(b, t, 2); }
        else { t[0] = (char)(0xE0 | (c >> 12)); t[1] = (char)(0x80 | ((c >> 6) & 63)); t[2] = (char)(0x80 | (c & 63)); sb_put(b, t, 3); }
    }
    sb_put(b, "\"", 1);
}
static void sb_bstr(sbuf *b, BSTR s) { if (!s) sb_s(b, "\"\""); else sb_wstr(b, s, (int)SysStringLen(s)); }

static void sb_scalar(sbuf *b, VARTYPE vt, void *p)            /* the value of one element of type vt at p */
{
    switch (vt) {
    case VT_EMPTY: sb_s(b, "null"); break;
    case VT_NULL: sb_s(b, "{\"null\":1}"); break;
    case VT_I1: sb_f(b, "%d", *(signed char *)p); break;
    case VT_UI1: sb_f(b, "%u", *(unsigned char *)p); break;
    case VT_I2: sb_f(b, "%d", *(SHORT *)p); break;
    case VT_UI2: sb_f(b, "%u", *(USHORT *)p); break;
    case VT_BOOL: sb_s(b, *(VARIANT_BOOL *)p ? "true" : "false"); break;
    case VT_I4: case VT_INT: case VT_ERROR: sb_f(b, "%ld", (long)*(LONG *)p); break;
    case VT_UI4: case VT_UINT: sb_f(b, "%lu", (unsigned long)*(ULONG *)p); break;
    case VT_R4: sb_f(b, "%.9g", *(float *)p); break;
    case VT_R8: sb_f(b, "%.17g", *(double *)p); break;
    case VT_BSTR: sb_bstr(b, *(BSTR *)p); break;
    default: {                                                  /* anything else: its text by VariantChangeType */
        VARIANT v, s; VariantInit(&v); VariantInit(&s);
        if (vt == VT_VARIANT) { VARIANT *pv = p; sb_s(b, "{\"t\":"); sb_f(b, "%u", pv->vt); sb_s(b, ",\"v\":");
            if (pv->vt & VT_ARRAY) { extern void sb_variant(sbuf *, VARIANT *); sb_variant(b, pv); }
            else if (pv->vt & VT_BYREF) sb_scalar(b, pv->vt & ~VT_BYREF, pv->byref);
            else sb_scalar(b, pv->vt, &pv->lVal);
            sb_s(b, "}"); break; }
        v.vt = vt; memcpy(&v.lVal, p, vt == VT_DECIMAL ? 0 : 8);
        if (vt == VT_DECIMAL) { memcpy(&v, p, sizeof(DECIMAL)); v.vt = VT_DECIMAL; }
        if (SUCCEEDED(VariantChangeType(&s, &v, 0, VT_BSTR))) { sb_s(b, "{\"s\":"); sb_bstr(b, s.bstrVal); sb_f(b, ",\"vt\":%u}", vt); VariantClear(&s); }
        else sb_f(b, "{\"vt\":%u}", vt);
        break; }
    }
}
void sb_variant(sbuf *b, VARIANT *v)                           /* {"t":vt,"v":...}; arrays: "dims", "lb", "a" */
{
    VARTYPE vt = v->vt;
    if (vt & VT_ARRAY) {
        SAFEARRAY *sa = (vt & VT_BYREF) ? *v->pparray : v->parray;
        VARTYPE et = vt & VT_TYPEMASK;
        sb_f(b, "{\"t\":%u", vt & ~VT_BYREF);
        if (!sa) { sb_s(b, ",\"a\":null}"); return; }
        {
            UINT d, nd = SafeArrayGetDim(sa); long total = 1, i;
            sb_s(b, ",\"dims\":[");
            for (d = 1; d <= nd; d++) { long lo, hi; SafeArrayGetLBound(sa, d, &lo); SafeArrayGetUBound(sa, d, &hi);
                sb_f(b, "%s%ld", d > 1 ? "," : "", hi - lo + 1); total *= hi - lo + 1; }
            sb_s(b, "],\"lb\":[");
            for (d = 1; d <= nd; d++) { long lo; SafeArrayGetLBound(sa, d, &lo); sb_f(b, "%s%ld", d > 1 ? "," : "", lo); }
            sb_s(b, "],\"a\":[");
            if (SUCCEEDED(SafeArrayLock(sa))) {
                for (i = 0; i < total; i++) {
                    if (i) sb_s(b, ",");
                    sb_scalar(b, et, (char *)sa->pvData + (size_t)i * sa->cbElements);
                }
                SafeArrayUnlock(sa);
            }
            sb_s(b, "]}");
        }
        return;
    }
    sb_f(b, "{\"t\":%u,\"v\":", vt);
    if (vt & VT_BYREF) sb_scalar(b, vt & ~VT_BYREF, v->byref);
    else if (vt == VT_DISPATCH || vt == VT_UNKNOWN) sb_s(b, v->punkVal ? "\"object\"" : "null");
    else sb_scalar(b, vt, &v->lVal);
    sb_s(b, "}");
}

/* ---------------------------------------------------------------- JSON in (the IDE's answers) */
typedef struct { const char *s; int bad; } jin;
static void j_ws(jin *j) { while (*j->s == ' ' || *j->s == '\t' || *j->s == '\r' || *j->s == '\n') j->s++; }
static int j_lit(jin *j, const char *l) { size_t n = strlen(l); if (!strncmp(j->s, l, n)) { j->s += n; return 1; } return 0; }
static BSTR j_string(jin *j)                                   /* "..." -> BSTR (UTF-8 in) */
{
    sbuf u = {0}; BSTR r; int n;
    if (*j->s != '"') { j->bad = 1; return SysAllocString(L""); }
    j->s++;
    while (*j->s && *j->s != '"') {
        if (*j->s == '\\') {
            j->s++;
            switch (*j->s) {
            case 'n': sb_put(&u, "\n", 1); break;
            case 'r': sb_put(&u, "\r", 1); break;
            case 't': sb_put(&u, "\t", 1); break;
            case 'u': { unsigned c = 0; int k; char t[4];
                for (k = 1; k <= 4 && j->s[k]; k++) { char h = j->s[k]; c = c * 16 + (unsigned)(h <= '9' ? h - '0' : (h | 32) - 'a' + 10); }
                j->s += 4;
                if (c < 0x80) { t[0] = (char)c; sb_put(&u, t, 1); }
                else if (c < 0x800) { t[0] = (char)(0xC0 | (c >> 6)); t[1] = (char)(0x80 | (c & 63)); sb_put(&u, t, 2); }
                else { t[0] = (char)(0xE0 | (c >> 12)); t[1] = (char)(0x80 | ((c >> 6) & 63)); t[2] = (char)(0x80 | (c & 63)); sb_put(&u, t, 3); }
                break; }
            default: sb_put(&u, j->s, 1); break;
            }
            if (*j->s) j->s++;
        } else { sb_put(&u, j->s, 1); j->s++; }
    }
    if (*j->s == '"') j->s++; else j->bad = 1;
    n = u.n ? MultiByteToWideChar(CP_UTF8, 0, u.p, (int)u.n, NULL, 0) : 0;
    r = SysAllocStringLen(NULL, (UINT)n);
    if (n) MultiByteToWideChar(CP_UTF8, 0, u.p, (int)u.n, r, n);
    free(u.p);
    return r;
}
static void j_skip(jin *j);
static void j_value(jin *j, VARIANT *v)                        /* a number, string, true/false/null, or {"t":vt,"v":x} */
{
    VariantInit(v);
    j_ws(j);
    if (*j->s == '"') { v->vt = VT_BSTR; v->bstrVal = j_string(j); return; }
    if (j_lit(j, "true")) { v->vt = VT_BOOL; v->boolVal = VARIANT_TRUE; return; }
    if (j_lit(j, "false")) { v->vt = VT_BOOL; v->boolVal = VARIANT_FALSE; return; }
    if (j_lit(j, "null")) return;
    if (*j->s == '{') {                                        /* {"t":vt,"v":value} - the value changed to vt */
        VARTYPE vt = VT_EMPTY; VARIANT x; unsigned char *bytes = NULL; long nb = -1;
        VariantInit(&x);
        j->s++;
        for (;;) {
            BSTR k; j_ws(j);
            if (*j->s == '}') { j->s++; break; }
            k = j_string(j); j_ws(j);
            if (*j->s == ':') j->s++;
            if (!wcscmp(k, L"t")) { VARIANT t; j_value(j, &t); if (t.vt == VT_R8) vt = (VARTYPE)t.dblVal; else if (t.vt == VT_I4) vt = (VARTYPE)t.lVal; }
            else if (!wcscmp(k, L"v")) { VariantClear(&x); j_value(j, &x); }
            else if (!wcscmp(k, L"a") && (j_ws(j), *j->s == '[')) {   /* the elements of a byte array */
                long cap = 64; bytes = realloc(bytes, (size_t)cap); nb = 0; j->s++;
                for (;;) { char *e; long b; j_ws(j); if (*j->s == ']') { j->s++; break; }
                    b = strtol(j->s, &e, 10); if (e == j->s) { j->bad = 1; break; } j->s = e;
                    if (nb == cap) { cap *= 2; bytes = realloc(bytes, (size_t)cap); }
                    bytes[nb++] = (unsigned char)b; j_ws(j); if (*j->s == ',') j->s++; }
            }
            else j_skip(j);
            SysFreeString(k);
            j_ws(j);
            if (*j->s == ',') j->s++;
            if (j->bad || !*j->s) break;
        }
        if (nb >= 0) {
            SAFEARRAY *sa = SafeArrayCreateVector(VT_UI1, 0, (ULONG)nb);
            if (sa && nb) { void *d; SafeArrayAccessData(sa, &d); memcpy(d, bytes, (size_t)nb); SafeArrayUnaccessData(sa); }
            free(bytes); VariantClear(&x);
            v->vt = VT_ARRAY | VT_UI1; v->parray = sa; return;
        }
        if (vt == VT_NULL) { v->vt = VT_NULL; VariantClear(&x); return; }
        if (vt == VT_EMPTY) { *v = x; return; }
        if (FAILED(VariantChangeType(v, &x, 0, vt))) *v = x; else VariantClear(&x);
        return;
    }
    {                                                          /* a number: I4 if it is whole and fits, else R8 */
        char *e; double d = strtod(j->s, &e);
        if (e == j->s) { j->bad = 1; return; }
        j->s = e;
        if (d == (double)(LONG)d) { v->vt = VT_I4; v->lVal = (LONG)d; } else { v->vt = VT_R8; v->dblVal = d; }
    }
}
static void j_skip(jin *j) { VARIANT v; j_ws(j); if (*j->s == '[') { j->s++; while (*j->s && *j->s != ']') { j_value(j, &v); VariantClear(&v); j_ws(j); if (*j->s == ',') j->s++; else break; } if (*j->s == ']') j->s++; } else { j_value(j, &v); VariantClear(&v); } }

static LONG evseq;

/* ---------------------------------------------------------------- the event object */
typedef struct Ev Ev;
typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(Ev *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *AddRef)(Ev *);
    ULONG (STDMETHODCALLTYPE *Release)(Ev *);
    HRESULT (STDMETHODCALLTYPE *GetTypeInfoCount)(Ev *, UINT *);
    HRESULT (STDMETHODCALLTYPE *GetTypeInfo)(Ev *, UINT, LCID, ITypeInfo **);
    HRESULT (STDMETHODCALLTYPE *GetIDsOfNames)(Ev *, REFIID, LPOLESTR *, UINT, LCID, DISPID *);
    HRESULT (STDMETHODCALLTYPE *Invoke)(Ev *, DISPID, REFIID, LCID, WORD, DISPPARAMS *, VARIANT *, EXCEPINFO *, UINT *);
    HRESULT (STDMETHODCALLTYPE *NewSPID)(Ev *, LONG spid, LONG pid, BSTR db, SHORT cb, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *NewBatch)(Ev *, LONG spid, BSTR cmd, SHORT cb, SHORT nlvl, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *Breakpoint)(Ev *, LONG spid, LONG pid, LONG tid, LONG procid, LONG idx, LONG off, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *CloseSPID)(Ev *, LONG spid, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *PopLvl)(Ev *, LONG spid, LONG pid, LONG tid, SHORT nlvl, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *SetParams)(Ev *, VARIANT v, SHORT nlvl, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *SetLocals)(Ev *, VARIANT v, SHORT nlvl, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *SetGlobals)(Ev *, VARIANT v, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *SetCallback)(Ev *, IDispatch *cb, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *NewSP)(Ev *, LONG spid, LONG procid, BSTR db, SHORT cb, SHORT nlvl, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *SingleStep)(Ev *, LONG spid, LONG pid, LONG tid, LONG procid, SHORT idx, SHORT off, VARIANT *r);
    HRESULT (STDMETHODCALLTYPE *Error)(Ev *, LONG spid, LONG pid, LONG tid, BSTR db, LONG procid, SHORT idx, SHORT off,
                                       LONG num, BSTR err, LONG cberr, SHORT *r);
    HRESULT (STDMETHODCALLTYPE *Ping)(Ev *, SHORT *r);
} EvVtbl;
struct Ev {
    const EvVtbl *lpVtbl; LONG refs;
    LONG spid;                                 /* of NewSPID (-1 before it) */
    IDispatch *cb;                             /* the command object of SetCallback */
    SOCKET sock;                               /* the IDE's connection */
    sbuf pending;                              /* the events before the IDE came */
    CRITICAL_SECTION cs;
    Ev *next;
};
static Ev *inner;                                              /* /forward: the object the events go on to */
static ITypeInfo *evti;                                        /* the interface's type info (IDispatch of the object) */
static LONG objects, locks;
static DWORD mainthread;
static void server_check(void) { PostThreadMessage(mainthread, WM_USER, 0, 0); }

/* ---------------------------------------------------------------- the objects and the IDE's connections
 * The relay listens on a TCP port (47164, or "/port N" of its command line); the IDE connects after its
 * sp_sdidebug 'on' and says which SPID it debugs: {"spid":N}. The events of the object of that SPID go to it as JSON
 * lines (those that came before are kept and sent first); the IDE's calls of the command object come back:
 * {"call":dispid,"args":[...],"id":k} -> {"id":k,"hr":hr,"res":value}. SDI's events are notifications (VB6's object
 * answers each at once); the server goes on after a SingleStep when the client calls Continue (dispid 1). */
static Ev *objlist;
static CRITICAL_SECTION objcs;
static int listen_port = 47164;
static LONG conns;
static void obj_send(Ev *o, const char *s, size_t n)            /* (o->cs held) */
{
    if (o->sock == INVALID_SOCKET) { sb_put(&o->pending, s, n); return; }
    while (n) { int k = send(o->sock, s, (int)n, 0); if (k <= 0) break; s += k; n -= (size_t)k; }
}
static void obj_event(Ev *o, sbuf *ev)
{
    sb_f(ev, ",\"seq\":%ld}\n", InterlockedIncrement(&evseq));
    logw("event %.*s", (int)(ev->n > 400 ? 400 : ev->n - 1), ev->p);
    EnterCriticalSection(&o->cs);
    obj_send(o, ev->p, ev->n);
    LeaveCriticalSection(&o->cs);
}
static HRESULT cb_invoke(IDispatch *d, DISPID id, VARIANT *args, int nargs, VARIANT *res)
{
    DISPPARAMS dp; EXCEPINFO ei; UINT ae = 0; HRESULT hr; int i; VARIANT rev[16];
    VariantInit(res);
    if (!d) return E_POINTER;
    if (nargs > 16) nargs = 16;
    for (i = 0; i < nargs; i++) rev[i] = args[nargs - 1 - i];
    dp.rgvarg = rev; dp.cArgs = (UINT)nargs; dp.rgdispidNamedArgs = NULL; dp.cNamedArgs = 0;
    memset(&ei, 0, sizeof ei);
    hr = IDispatch_Invoke(d, id, &IID_NULL, 0, DISPATCH_METHOD, &dp, res, &ei, &ae);
    if (ei.bstrSource) SysFreeString(ei.bstrSource);
    if (ei.bstrDescription) SysFreeString(ei.bstrDescription);
    if (ei.bstrHelpFile) SysFreeString(ei.bstrHelpFile);
    return hr;
}
static Ev *obj_find(LONG spid)                                 /* (AddRef'd) */
{
    Ev *o;
    EnterCriticalSection(&objcs);
    for (o = objlist; o; o = o->next) if (o->spid == spid && o->sock == INVALID_SOCKET) break;
    if (o) InterlockedIncrement(&o->refs);
    LeaveCriticalSection(&objcs);
    return o;
}
static DWORD WINAPI conn_thread(void *arg)                     /* one connection of the IDE */
{
    SOCKET s = (SOCKET)(UINT_PTR)arg;
    char *buf = malloc(1 << 16); size_t n = 0; Ev *o = NULL; int i;
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    for (;;) {
        char *nl = memchr(buf, '\n', n);
        if (!nl) {
            int k;
            if (n == (1 << 16)) n = 0;
            k = recv(s, buf + n, (int)((1 << 16) - n), 0);
            if (k <= 0) break;
            n += (size_t)k;
            continue;
        }
        *nl = 0;
        {
            jin j = {buf, 0}; LONG spid = -1, id = 0; DISPID did = 0; int iscall = 0, na = 0; VARIANT args[16];
            j_ws(&j);
            if (*j.s == '{') {
                j.s++;
                for (;;) {
                    BSTR k; j_ws(&j);
                    if (*j.s == '}' || !*j.s) break;
                    k = j_string(&j); j_ws(&j); if (*j.s == ':') j.s++;
                    j_ws(&j);
                    if (!wcscmp(k, L"spid") || !wcscmp(k, L"call") || !wcscmp(k, L"id")) {
                        VARIANT v; j_value(&j, &v);
                        LONG x = v.vt == VT_I4 ? v.lVal : v.vt == VT_R8 ? (LONG)v.dblVal : 0;
                        if (!wcscmp(k, L"spid")) spid = x; else if (!wcscmp(k, L"call")) { did = x; iscall = 1; } else id = x;
                        VariantClear(&v);
                    } else if (!wcscmp(k, L"args") && *j.s == '[') {
                        j.s++;
                        for (;;) { j_ws(&j); if (*j.s == ']') { j.s++; break; }
                            if (na < 16) j_value(&j, &args[na++]); else j_skip(&j);
                            j_ws(&j); if (*j.s == ',') j.s++; else if (*j.s == ']') { j.s++; break; } else break; }
                    } else j_skip(&j);
                    SysFreeString(k); j_ws(&j); if (*j.s == ',') j.s++;
                    if (j.bad) break;
                }
            }
            if (spid >= 0 && !o) {                              /* the hello: the object of that SPID */
                for (i = 0; i < 100 && !(o = obj_find(spid)); i++) Sleep(50);
                if (o) {
                    EnterCriticalSection(&o->cs);
                    o->sock = s;
                    { const char *h = "{\"hello\":1}\n"; send(s, h, (int)strlen(h), 0); }
                    if (o->pending.n) { obj_send(o, o->pending.p, o->pending.n); o->pending.n = 0; }
                    LeaveCriticalSection(&o->cs);
                    logw("the IDE attached to SPID %ld", (long)spid);
                } else {
                    const char *h = "{\"hello\":0}\n"; send(s, h, (int)strlen(h), 0);
                    logw("no object for SPID %ld", (long)spid);
                }
            } else if (iscall) {
                VARIANT res; HRESULT hr; sbuf out = {0};
                hr = cb_invoke(o ? o->cb : NULL, did, args, na, &res);
                sb_f(&out, "{\"id\":%ld,\"hr\":%ld,\"res\":", (long)id, (long)hr); sb_variant(&out, &res); sb_s(&out, "}\n");
                logw("call %ld (%d args) -> %.300s", (long)did, na, out.p);
                if (o) { EnterCriticalSection(&o->cs); obj_send(o, out.p, out.n); LeaveCriticalSection(&o->cs); }
                else send(s, out.p, (int)out.n, 0);
                free(out.p); VariantClear(&res);
            }
            for (i = 0; i < na; i++) VariantClear(&args[i]);
        }
        memmove(buf, nl + 1, n - (size_t)(nl + 1 - buf)); n -= (size_t)(nl + 1 - buf);
    }
    logw("the IDE's connection closed");
    if (o) {
        EnterCriticalSection(&o->cs); o->sock = INVALID_SOCKET; o->spid = -2; LeaveCriticalSection(&o->cs);
        IUnknown_Release((IUnknown *)o);
    }
    closesocket(s); free(buf);
    InterlockedDecrement(&conns);
    PostThreadMessage(mainthread, WM_USER, 0, 0);
    CoUninitialize();
    return 0;
}
static DWORD WINAPI listen_thread(void *arg)
{
    SOCKET l = (SOCKET)(UINT_PTR)arg;
    for (;;) {
        SOCKET s = accept(l, NULL, NULL);
        if (s == INVALID_SOCKET) break;
        { int one = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one); }
        InterlockedIncrement(&conns);
        CloseHandle(CreateThread(NULL, 0, conn_thread, (void *)(UINT_PTR)s, 0, NULL));
    }
    return 0;
}
static SOCKET start_listener(void)
{
    WSADATA wd; SOCKET l; struct sockaddr_in sa; int one = 1;
    WSAStartup(MAKEWORD(2, 2), &wd);
    l = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (l == INVALID_SOCKET) return l;
    setsockopt(l, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&one, sizeof one);
    memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET; sa.sin_port = htons((u_short)listen_port); sa.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(l, (struct sockaddr *)&sa, sizeof sa) || listen(l, 8)) {
        logw("cannot listen on port %d (%d)", listen_port, WSAGetLastError());
        closesocket(l); return INVALID_SOCKET;
    }
    logw("listening on port %d", listen_port);
    CloseHandle(CreateThread(NULL, 0, listen_thread, (void *)(UINT_PTR)l, 0, NULL));
    return l;
}

static HRESULT STDMETHODCALLTYPE ev_qi(Ev *t, REFIID r, void **pp)
{
    if (IsEqualIID(r, &IID_IUnknown) || IsEqualIID(r, &IID_IDispatch) || IsEqualIID(r, &IID_ISDIEvent)) {
        *pp = t; InterlockedIncrement(&t->refs); return S_OK;
    }
    *pp = NULL; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE ev_addref(Ev *t) { return (ULONG)InterlockedIncrement(&t->refs); }
static ULONG STDMETHODCALLTYPE ev_release(Ev *t)
{
    LONG n = InterlockedDecrement(&t->refs);
    if (!n) {
        Ev **pp;
        logw("object released");
        if (inner) { IUnknown_Release((IUnknown *)inner); inner = NULL; }
        EnterCriticalSection(&objcs);
        for (pp = &objlist; *pp; pp = &(*pp)->next) if (*pp == t) { *pp = t->next; break; }
        LeaveCriticalSection(&objcs);
        if (t->cb) IDispatch_Release(t->cb);
        if (t->sock != INVALID_SOCKET) shutdown(t->sock, SD_BOTH);
        free(t->pending.p); DeleteCriticalSection(&t->cs);
        free(t); InterlockedDecrement(&objects); server_check();
    }
    return (ULONG)n;
}
static HRESULT STDMETHODCALLTYPE ev_gtic(Ev *t, UINT *n) {  *n = evti ? 1 : 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE ev_gti(Ev *t, UINT i, LCID l, ITypeInfo **pp)
{
     (void)i; (void)l;
    if (!evti) return E_NOTIMPL;
    ITypeInfo_AddRef(evti); *pp = evti; return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_gidn(Ev *t, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *id)
{  (void)r; (void)l; return evti ? DispGetIDsOfNames(evti, n, c, id) : E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ev_inv(Ev *t, DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *ae)
{ (void)r; (void)l; return evti ? DispInvoke(t, evti, id, f, dp, res, ei, ae) : E_NOTIMPL; }

#define EVSTART(name) sbuf e = {0}; sb_s(&e, "{\"ev\":\"" name "\",\"args\":[")
#define EVEND() sb_s(&e, "]")
static HRESULT STDMETHODCALLTYPE ev_newspid(Ev *t, LONG spid, LONG pid, BSTR db, SHORT cb, SHORT *r)
{
    EVSTART("NewSPID");
    t->spid = spid;
    sb_f(&e, "%ld,%ld,", (long)spid, (long)pid); sb_bstr(&e, db); sb_f(&e, ",%d", cb); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->NewSPID(inner, spid, pid, db, cb, r); logw("NewSPID %.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_newbatch(Ev *t, LONG spid, BSTR cmd, SHORT cb, SHORT nlvl, SHORT *r)
{
    EVSTART("NewBatch"); 
    sb_f(&e, "%ld,", (long)spid); sb_bstr(&e, cmd); sb_f(&e, ",%d,%d", cb, nlvl); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->NewBatch(inner, spid, cmd, cb, nlvl, r); logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_breakpoint(Ev *t, LONG spid, LONG pid, LONG tid, LONG procid, LONG idx, LONG off, SHORT *r)
{
    EVSTART("Breakpoint"); 
    sb_f(&e, "%ld,%ld,%ld,%ld,%ld,%ld", (long)spid, (long)pid, (long)tid, (long)procid, (long)idx, (long)off); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->Breakpoint(inner, spid, pid, tid, procid, idx, off, r); logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_closespid(Ev *t, LONG spid, SHORT *r)
{
    EVSTART("CloseSPID"); 
    sb_f(&e, "%ld", (long)spid); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->CloseSPID(inner, spid, r); logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_poplvl(Ev *t, LONG spid, LONG pid, LONG tid, SHORT nlvl, SHORT *r)
{
    EVSTART("PopLvl"); 
    sb_f(&e, "%ld,%ld,%ld,%d", (long)spid, (long)pid, (long)tid, nlvl); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->PopLvl(inner, spid, pid, tid, nlvl, r); logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_setparams(Ev *t, VARIANT v, SHORT nlvl, SHORT *r)
{
    EVSTART("SetParams"); 
    sb_variant(&e, &v); sb_f(&e, ",%d", nlvl); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->SetParams(inner, v, nlvl, r); logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_setlocals(Ev *t, VARIANT v, SHORT nlvl, SHORT *r)
{
    EVSTART("SetLocals"); 
    sb_variant(&e, &v); sb_f(&e, ",%d", nlvl); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->SetLocals(inner, v, nlvl, r); logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_setglobals(Ev *t, VARIANT v, SHORT *r)
{
    EVSTART("SetGlobals"); 
    sb_variant(&e, &v); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->SetGlobals(inner, v, r); logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}

/* /forward: the command object given on to the other class, its calls logged */
typedef struct { const IDispatchVtbl *lpVtbl; LONG refs; IDispatch *real; } Wrap;
static HRESULT STDMETHODCALLTYPE w_qi(IDispatch *t, REFIID r, void **pp)
{
    if (IsEqualIID(r, &IID_IUnknown) || IsEqualIID(r, &IID_IDispatch)) { *pp = t; InterlockedIncrement(&((Wrap *)t)->refs); return S_OK; }
    *pp = NULL; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE w_addref(IDispatch *t) { return (ULONG)InterlockedIncrement(&((Wrap *)t)->refs); }
static ULONG STDMETHODCALLTYPE w_release(IDispatch *t)
{
    Wrap *w = (Wrap *)t; LONG n = InterlockedDecrement(&w->refs);
    if (!n) { IDispatch_Release(w->real); free(w); }
    return (ULONG)n;
}
static HRESULT STDMETHODCALLTYPE w_gtic(IDispatch *t, UINT *n) { return IDispatch_GetTypeInfoCount(((Wrap *)t)->real, n); }
static HRESULT STDMETHODCALLTYPE w_gti(IDispatch *t, UINT i, LCID l, ITypeInfo **pp) { return IDispatch_GetTypeInfo(((Wrap *)t)->real, i, l, pp); }
static HRESULT STDMETHODCALLTYPE w_gidn(IDispatch *t, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *id)
{
    HRESULT hr = IDispatch_GetIDsOfNames(((Wrap *)t)->real, r, n, c, l, id);
    logw("callback GetIDsOfNames %ls -> hr %lx id %ld", c ? n[0] : L"", hr, SUCCEEDED(hr) ? (long)id[0] : 0L);
    return hr;
}
static HRESULT STDMETHODCALLTYPE w_inv(IDispatch *t, DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *ae)
{
    sbuf b = {0}; UINT i; HRESULT hr;
    for (i = 0; dp && i < dp->cArgs; i++) { if (i) sb_s(&b, ","); sb_variant(&b, &dp->rgvarg[dp->cArgs - 1 - i]); }
    hr = IDispatch_Invoke(((Wrap *)t)->real, id, r, l, f, dp, res, ei, ae);
    if (res) { sb_s(&b, " -> "); sb_variant(&b, res); }
    logw("callback Invoke id %ld flags %u args [%s] hr %lx", (long)id, f, b.p ? b.p : "", hr);
    free(b.p);
    return hr;
}
static const IDispatchVtbl wrapvt = {w_qi, w_addref, w_release, w_gtic, w_gti, w_gidn, w_inv};

static HRESULT STDMETHODCALLTYPE ev_setcallback(Ev *t, IDispatch *cb, SHORT *r)
{
    EVSTART("SetCallback"); 
    sb_s(&e, cb ? "\"object\"" : "null"); EVEND();
    if (inner) {
        Wrap *w = NULL; HRESULT hr;
        if (cb) { w = calloc(1, sizeof *w); w->lpVtbl = &wrapvt; w->refs = 1; w->real = cb; IDispatch_AddRef(cb); }
        { ITypeInfo *ti = NULL; UINT n = 0;
          if (cb && SUCCEEDED(IDispatch_GetTypeInfoCount(cb, &n)) && n && SUCCEEDED(IDispatch_GetTypeInfo(cb, 0, 0, &ti))) {
              TYPEATTR *ta; if (SUCCEEDED(ITypeInfo_GetTypeAttr(ti, &ta))) { UINT k;
                  for (k = 0; k < ta->cFuncs; k++) { FUNCDESC *fd; BSTR nm[17]; UINT nn = 0, q;
                      if (SUCCEEDED(ITypeInfo_GetFuncDesc(ti, k, &fd))) {
                          ITypeInfo_GetNames(ti, fd->memid, nm, 17, &nn);
                          { sbuf s = {0}; for (q = 0; q < nn; q++) { sb_f(&s, "%s%ls", q ? (q == 1 ? "(" : ",") : "", nm[q]); SysFreeString(nm[q]); }
                            for (q = 0; q < (UINT)fd->cParams; q++) sb_f(&s, " vt%u/%u", fd->lprgelemdescParam[q].tdesc.vt, fd->lprgelemdescParam[q].paramdesc.wParamFlags);
                            logw("callback type: id %ld inv %d ret vt %u %s)", (long)fd->memid, fd->invkind, fd->elemdescFunc.tdesc.vt, s.p ? s.p : ""); free(s.p); }
                          ITypeInfo_ReleaseFuncDesc(ti, fd); } }
                  ITypeInfo_ReleaseTypeAttr(ti, ta); }
              ITypeInfo_Release(ti);
          } else logw("callback: no type info (%u)", n); }
        hr = inner->lpVtbl->SetCallback(inner, w ? (IDispatch *)w : NULL, r);
        logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1);
        if (w) IDispatch_Release((IDispatch *)w);
        free(e.p); return hr;
    }
    EnterCriticalSection(&t->cs);
    if (t->cb) IDispatch_Release(t->cb);
    t->cb = cb; if (cb) IDispatch_AddRef(cb);
    LeaveCriticalSection(&t->cs);
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_newsp(Ev *t, LONG spid, LONG procid, BSTR db, SHORT cb, SHORT nlvl, SHORT *r)
{
    EVSTART("NewSP"); 
    sb_f(&e, "%ld,%ld,", (long)spid, (long)procid); sb_bstr(&e, db); sb_f(&e, ",%d,%d", cb, nlvl); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->NewSP(inner, spid, procid, db, cb, nlvl, r); logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_singlestep(Ev *t, LONG spid, LONG pid, LONG tid, LONG procid, SHORT idx, SHORT off, VARIANT *r)
{
    EVSTART("SingleStep"); 
    sb_f(&e, "%ld,%ld,%ld,%ld,%d,%d", (long)spid, (long)pid, (long)tid, (long)procid, idx, off); EVEND();
    if (inner) {
        HRESULT hr = inner->lpVtbl->SingleStep(inner, spid, pid, tid, procid, idx, off, r);
        sbuf b = {0}; if (r) sb_variant(&b, r);
        logw("%.*s -> hr %lx ret %s", (int)e.n, e.p, hr, b.p ? b.p : "?"); free(b.p); free(e.p); return hr;
    }
    obj_event(t, &e); VariantInit(r); r->vt = VT_ARRAY | VT_UI1; r->parray = NULL; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_error(Ev *t, LONG spid, LONG pid, LONG tid, BSTR db, LONG procid, SHORT idx, SHORT off,
                                          LONG num, BSTR err, LONG cberr, SHORT *r)
{
    EVSTART("Error"); 
    sb_f(&e, "%ld,%ld,%ld,", (long)spid, (long)pid, (long)tid); sb_bstr(&e, db);
    sb_f(&e, ",%ld,%d,%d,%ld,", (long)procid, idx, off, (long)num); sb_bstr(&e, err); sb_f(&e, ",%ld", (long)cberr); EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->Error(inner, spid, pid, tid, db, procid, idx, off, num, err, cberr, r); logw("%.*s -> hr %lx ret %d", (int)e.n, e.p, hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static HRESULT STDMETHODCALLTYPE ev_ping(Ev *t, SHORT *r)
{
    EVSTART("Ping");  EVEND();
    if (inner) { HRESULT hr = inner->lpVtbl->Ping(inner, r); logw("Ping -> hr %lx ret %d", hr, r ? *r : -1); free(e.p); return hr; }
    obj_event(t, &e); *r = 1; free(e.p); return S_OK;
}
static const EvVtbl evvt = {ev_qi, ev_addref, ev_release, ev_gtic, ev_gti, ev_gidn, ev_inv, ev_newspid, ev_newbatch,
    ev_breakpoint, ev_closespid, ev_poplvl, ev_setparams, ev_setlocals, ev_setglobals, ev_setcallback, ev_newsp,
    ev_singlestep, ev_error, ev_ping};

/* ---------------------------------------------------------------- the class object */
static CLSID fwd_clsid; static int forward;
static void treatas(int on)                                    /* /forward: HKLM ...\CLSID\{other}\TreatAs */
{
    WCHAR k[128], g[64];
    StringFromGUID2(&fwd_clsid, g, 64);
    _snwprintf(k, 127, L"Software\\Classes\\CLSID\\%ls\\TreatAs", g); k[127] = 0;
    if (on) { HKEY h; if (!RegCreateKeyExW(HKEY_LOCAL_MACHINE, k, 0, NULL, 0, KEY_WRITE, NULL, &h, NULL)) {
        RegSetValueExW(h, NULL, 0, REG_SZ, (const BYTE *)CLSID_LBSDI_S, (DWORD)sizeof CLSID_LBSDI_S); RegCloseKey(h); } }
    else RegDeleteKeyW(HKEY_LOCAL_MACHINE, k);
}
typedef struct { const IClassFactoryVtbl *lpVtbl; } Fac;
static HRESULT STDMETHODCALLTYPE f_qi(IClassFactory *t, REFIID r, void **pp)
{
    if (IsEqualIID(r, &IID_IUnknown) || IsEqualIID(r, &IID_IClassFactory)) { *pp = t; return S_OK; }
    *pp = NULL; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE f_addref(IClassFactory *t) {  return 2; }
static ULONG STDMETHODCALLTYPE f_release(IClassFactory *t) {  return 1; }
static HRESULT STDMETHODCALLTYPE f_create(IClassFactory *t, IUnknown *outer, REFIID r, void **pp)
{
    Ev *e; HRESULT hr;
    
    *pp = NULL;
    if (outer) return CLASS_E_NOAGGREGATION;
    if (forward && !inner) {
        treatas(0);
        hr = CoCreateInstance(&fwd_clsid, NULL, CLSCTX_LOCAL_SERVER, &IID_ISDIEvent, (void **)&inner);
        treatas(1);
        logw("forward: created the other object hr %lx", hr);
        if (FAILED(hr)) { inner = NULL; return hr; }
    }
    e = calloc(1, sizeof *e);
    e->lpVtbl = &evvt; e->refs = 1; e->spid = -1; e->sock = INVALID_SOCKET;
    InitializeCriticalSection(&e->cs);
    EnterCriticalSection(&objcs); e->next = objlist; objlist = e; LeaveCriticalSection(&objcs);
    InterlockedIncrement(&objects);
    hr = ev_qi(e, r, pp);
    ev_release(e);
    { WCHAR g[64]; StringFromGUID2(r, g, 64); logw("object created for %ls hr %lx", g, hr); }
    return hr;
}
static HRESULT STDMETHODCALLTYPE f_lock(IClassFactory *t, BOOL l)
{  if (l) InterlockedIncrement(&locks); else { InterlockedDecrement(&locks); server_check(); } return S_OK; }
static const IClassFactoryVtbl facvt = {f_qi, f_addref, f_release, f_create, f_lock};
static Fac fac = {&facvt};

/* ---------------------------------------------------------------- the type library of the interface */
static int iface_typelib(GUID *lib, WORD *maj, WORD *min)       /* the library registered for IID_ISDIEvent */
{
    WCHAR v[64]; LONG n = sizeof v; HKEY h;
    if (RegOpenKeyExW(HKEY_CLASSES_ROOT, L"Interface\\" IID_ISDIEVENT_S L"\\TypeLib", 0, KEY_READ, &h)) return 0;
    { DWORD t, c = sizeof v; if (RegQueryValueExW(h, NULL, NULL, &t, (BYTE *)v, &c)) { RegCloseKey(h); return 0; } }
    if (FAILED(CLSIDFromString(v, lib))) { RegCloseKey(h); return 0; }
    *maj = 1; *min = 0;
    { DWORD t, c = sizeof v; if (!RegQueryValueExW(h, L"Version", NULL, &t, (BYTE *)v, &c)) { WCHAR *d; *maj = (WORD)wcstoul(v, &d, 16); if (*d == '.') *min = (WORD)wcstoul(d + 1, NULL, 16); } }
    RegCloseKey(h); (void)n;
    return 1;
}
static void load_evti(void)
{
    GUID lib; WORD ma, mi; ITypeLib *tl; ITypeInfo *ti; TYPEATTR *ta;
    if (!iface_typelib(&lib, &ma, &mi) || FAILED(LoadRegTypeLib(&lib, ma, mi, 0, &tl))) { logw("no type library for the interface"); return; }
    if (SUCCEEDED(ITypeLib_GetTypeInfoOfGuid(tl, &IID_ISDIEvent, &ti))) {
        if (SUCCEEDED(ITypeInfo_GetTypeAttr(ti, &ta))) {
            if (ta->typekind == TKIND_DISPATCH) {               /* a dual interface: its vtable half */
                HREFTYPE h; ITypeInfo *vt;
                if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(ti, (UINT)-1, &h)) && SUCCEEDED(ITypeInfo_GetRefTypeInfo(ti, h, &vt))) {
                    ITypeInfo_ReleaseTypeAttr(ti, ta); ITypeInfo_Release(ti); ti = vt; ITypeInfo_GetTypeAttr(ti, &ta);
                }
            }
            ITypeInfo_ReleaseTypeAttr(ti, ta);
        }
        evti = ti;
    }
    ITypeLib_Release(tl);
}
/* our own type library of the interface (for a machine without one): ICreateTypeLib2, no compiler needed */
typedef struct { const WCHAR *name; DISPID id; const char *args; const WCHAR *const *names; VARTYPE ret; } fdef;
static const WCHAR *const n_spid[] = {L"NewSPID", L"spid", L"pid", L"dbName", L"cbName", L"result"};
static const WCHAR *const n_batch[] = {L"NewBatch", L"spid", L"cmd", L"cbCmd", L"level", L"result"};
static const WCHAR *const n_bp[] = {L"Breakpoint", L"spid", L"pid", L"tid", L"procid", L"index", L"offset", L"result"};
static const WCHAR *const n_close[] = {L"CloseSPID", L"spid", L"result"};
static const WCHAR *const n_pop[] = {L"PopLvl", L"spid", L"pid", L"tid", L"level", L"result"};
static const WCHAR *const n_par[] = {L"SetParams", L"params", L"level", L"result"};
static const WCHAR *const n_loc[] = {L"SetLocals", L"locals", L"level", L"result"};
static const WCHAR *const n_glo[] = {L"SetGlobals", L"globals", L"result"};
static const WCHAR *const n_cb[] = {L"SetCallback", L"callback", L"result"};
static const WCHAR *const n_sp[] = {L"NewSP", L"spid", L"procid", L"dbName", L"cbDbName", L"level", L"result"};
static const WCHAR *const n_step[] = {L"SingleStep", L"spid", L"pid", L"tid", L"procid", L"index", L"offset", L"result"};
static const WCHAR *const n_err[] = {L"Error", L"spid", L"pid", L"tid", L"dbName", L"procid", L"index", L"offset", L"number", L"text", L"cbText", L"result"};
static const WCHAR *const n_ping[] = {L"Ping", L"result"};
/* args: l = long, s = BSTR, h = short, v = VARIANT, d = IDispatch */
static const fdef fdefs[] = {
    {0, 1, "llsh", n_spid, VT_I2}, {0, 2, "lshh", n_batch, VT_I2}, {0, 3, "llllll", n_bp, VT_I2}, {0, 4, "l", n_close, VT_I2},
    {0, 5, "lllh", n_pop, VT_I2}, {0, 6, "vh", n_par, VT_I2}, {0, 7, "vh", n_loc, VT_I2}, {0, 8, "v", n_glo, VT_I2},
    {0, 9, "d", n_cb, VT_I2}, {0, 10, "llshh", n_sp, VT_I2}, {0, 11, "llllhh", n_step, VT_VARIANT},
    {0, 12, "lllslhhlsl", n_err, VT_I2}, {0, 13, "", n_ping, VT_I2}};
static HRESULT make_typelib(const WCHAR *path)
{
    ICreateTypeLib2 *ctl; ICreateTypeInfo *cti; ITypeLib *std; ITypeInfo *disp; HREFTYPE href; HRESULT hr; UINT i;
    static const GUID IID_StdOle = {0x00020430, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
    hr = CreateTypeLib2(sizeof(void *) == 8 ? SYS_WIN64 : SYS_WIN32, path, &ctl);
    if (FAILED(hr)) return hr;
    ICreateTypeLib2_SetGuid(ctl, &LIBID_LBSDI);
    ICreateTypeLib2_SetName(ctl, (LPOLESTR)L"LBSDIClient");
    ICreateTypeLib2_SetVersion(ctl, 1, 0);
    ICreateTypeLib2_SetLcid(ctl, 0);
    hr = LoadRegTypeLib(&IID_StdOle, 2, 0, 0, &std);
    if (FAILED(hr)) { ICreateTypeLib2_Release(ctl); return hr; }
    ITypeLib_GetTypeInfoOfGuid(std, &IID_IDispatch, &disp);
    hr = ICreateTypeLib2_CreateTypeInfo(ctl, (LPOLESTR)L"ISDIEvent", TKIND_INTERFACE, &cti);
    if (FAILED(hr)) { ITypeLib_Release(std); ICreateTypeLib2_Release(ctl); return hr; }
    ICreateTypeInfo_SetGuid(cti, &IID_ISDIEvent);
    ICreateTypeInfo_SetTypeFlags(cti, TYPEFLAG_FDUAL | TYPEFLAG_FOLEAUTOMATION | TYPEFLAG_FDISPATCHABLE);
    ICreateTypeInfo_AddRefTypeInfo(cti, disp, &href);
    ICreateTypeInfo_AddImplType(cti, 0, href);
    for (i = 0; i < sizeof fdefs / sizeof fdefs[0]; i++) {
        const fdef *f = &fdefs[i]; FUNCDESC fd; ELEMDESC el[12]; TYPEDESC rt; int k, n = (int)strlen(f->args);
        memset(&fd, 0, sizeof fd); memset(el, 0, sizeof el);
        for (k = 0; k < n; k++) {
            switch (f->args[k]) { case 'l': el[k].tdesc.vt = VT_I4; break; case 's': el[k].tdesc.vt = VT_BSTR; break;
                case 'h': el[k].tdesc.vt = VT_I2; break; case 'v': el[k].tdesc.vt = VT_VARIANT; break; default: el[k].tdesc.vt = VT_DISPATCH; }
            el[k].paramdesc.wParamFlags = PARAMFLAG_FIN;
        }
        rt.vt = f->ret;
        el[n].tdesc.vt = VT_PTR; el[n].tdesc.lptdesc = &rt; el[n].paramdesc.wParamFlags = PARAMFLAG_FOUT | PARAMFLAG_FRETVAL;
        fd.memid = f->id; fd.funckind = FUNC_PUREVIRTUAL; fd.invkind = INVOKE_FUNC; fd.callconv = CC_STDCALL;
        fd.cParams = (SHORT)(n + 1); fd.lprgelemdescParam = el; fd.elemdescFunc.tdesc.vt = VT_HRESULT;
        hr = ICreateTypeInfo_AddFuncDesc(cti, i, &fd);
        if (SUCCEEDED(hr)) hr = ICreateTypeInfo_SetFuncAndParamNames(cti, i, (LPOLESTR *)f->names, (UINT)(n + 2));
        if (FAILED(hr)) break;
    }
    if (SUCCEEDED(hr)) hr = ICreateTypeInfo_LayOut(cti);
    ICreateTypeInfo_Release(cti);
    if (SUCCEEDED(hr)) hr = ICreateTypeLib2_SaveAllChanges(ctl);
    ICreateTypeLib2_Release(ctl); ITypeInfo_Release(disp); ITypeLib_Release(std);
    return hr;
}

/* ---------------------------------------------------------------- registration */
static LONG setkey(HKEY root, const WCHAR *path, const WCHAR *name, const WCHAR *val)
{
    HKEY h; LONG r = RegCreateKeyExW(root, path, 0, NULL, 0, KEY_WRITE, NULL, &h, NULL);
    if (r) return r;
    r = RegSetValueExW(h, name, 0, REG_SZ, (const BYTE *)val, (DWORD)((wcslen(val) + 1) * sizeof(WCHAR)));
    RegCloseKey(h);
    return r;
}
static void delkey(HKEY root, const WCHAR *path)                /* a key and its subkeys */
{
    HKEY h; WCHAR sub[256]; DWORD n;
    if (!RegOpenKeyExW(root, path, 0, KEY_READ | KEY_WRITE, &h)) {
        for (;;) { WCHAR p[512]; n = 256; if (RegEnumKeyExW(h, 0, sub, &n, NULL, NULL, NULL, NULL)) break;
            _snwprintf(p, 511, L"%ls\\%ls", path, sub); p[511] = 0; delkey(root, p); }
        RegCloseKey(h);
    }
    RegDeleteKeyW(root, path);
}
static int reg_port = 47164, reg_log;
typedef HRESULT (WINAPI *regtl_fn)(ITypeLib *, LPOLESTR, LPOLESTR);
typedef HRESULT (WINAPI *unregtl_fn)(REFGUID, WORD, WORD, LCID, SYSKIND);
static int do_register(int machine, int unreg, int interactive, const WCHAR *fwd)
{
    HKEY root = machine ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
    WCHAR exe[MAX_PATH], cmd[MAX_PATH + 80], tlb[MAX_PATH + 40], *sl;
    const WCHAR *C = L"Software\\Classes\\CLSID\\" CLSID_LBSDI_S;
    HMODULE oa = GetModuleHandleW(L"oleaut32.dll");
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    wcscpy(tlb, exe); sl = wcsrchr(tlb, L'\\'); if (sl) wcscpy(sl + 1, L"lbsdicli.tlb");
    if (!machine) {                                            /* per user: the library in %APPDATA%\LinBASIC Studio */
        WCHAR ad[MAX_PATH]; DWORD n = GetEnvironmentVariableW(L"APPDATA", ad, MAX_PATH);
        if (n && n < MAX_PATH - 40) { _snwprintf(tlb, MAX_PATH + 39, L"%ls\\LinBASIC Studio", ad); tlb[MAX_PATH + 39] = 0;
            CreateDirectoryW(tlb, NULL); wcscat(tlb, L"\\lbsdicli.tlb"); }
    }
    if (unreg) {
        GUID lib; WORD ma, mi;
        delkey(root, C);
        delkey(root, L"Software\\Classes\\AppID\\" CLSID_LBSDI_S);
        delkey(root, L"Software\\Classes\\" PROGID_S);
        if (fwd) { fwd_clsid = *(const GUID *)fwd; treatas(0); }
        if (iface_typelib(&lib, &ma, &mi) && IsEqualGUID(&lib, &LIBID_LBSDI)) {
            unregtl_fn f = (unregtl_fn)(void (*)(void))GetProcAddress(oa, machine ? "UnRegisterTypeLib" : "UnRegisterTypeLibForUser");
            if (f) f(&LIBID_LBSDI, 1, 0, 0, sizeof(void *) == 8 ? SYS_WIN64 : SYS_WIN32);
            DeleteFileW(tlb);
        }
        printf("lbsdicli: unregistered (%s)\n", machine ? "all users" : "this user");
        return 0;
    }
    if (fwd) _snwprintf(cmd, MAX_PATH + 79, L"\"%ls\" /forward %ls", exe, (const WCHAR *)fwd + 8);
    else if (reg_port != 47164) _snwprintf(cmd, MAX_PATH + 79, L"\"%ls\" /port %d%ls", exe, reg_port, reg_log ? L" /log" : L"");
    else _snwprintf(cmd, MAX_PATH + 79, L"\"%ls\"%ls", exe, reg_log ? L" /log" : L"");
    cmd[MAX_PATH + 79] = 0;
    if (setkey(root, C, NULL, L"LinBASIC Studio T-SQL Debugger events") ||
        setkey(root, L"Software\\Classes\\CLSID\\" CLSID_LBSDI_S L"\\LocalServer32", NULL, cmd) ||
        setkey(root, L"Software\\Classes\\CLSID\\" CLSID_LBSDI_S L"\\ProgID", NULL, PROGID_S) ||
        setkey(root, C, L"AppID", CLSID_LBSDI_S) ||
        setkey(root, L"Software\\Classes\\" PROGID_S L"\\CLSID", NULL, CLSID_LBSDI_S) ||
        setkey(root, L"Software\\Classes\\AppID\\" CLSID_LBSDI_S, NULL, L"LinBASIC Studio T-SQL Debugger events")) {
        printf("lbsdicli: cannot write the registry (%s)\n", machine ? "all users: run it as an administrator" : "this user");
        return 1;
    }
    if (interactive) setkey(root, L"Software\\Classes\\AppID\\" CLSID_LBSDI_S, L"RunAs", L"Interactive User");
    {
        GUID lib; WORD ma, mi;
        if (!iface_typelib(&lib, &ma, &mi) || IsEqualGUID(&lib, &LIBID_LBSDI)) {   /* none yet (or ours): make ours */
            ITypeLib *tl; HRESULT hr = make_typelib(tlb);
            if (SUCCEEDED(hr)) hr = LoadTypeLibEx(tlb, REGKIND_NONE, &tl);
            if (SUCCEEDED(hr)) {
                regtl_fn f = (regtl_fn)(void (*)(void))GetProcAddress(oa, machine ? "RegisterTypeLib" : "RegisterTypeLibForUser");
                hr = f ? f(tl, tlb, NULL) : E_NOTIMPL;
                ITypeLib_Release(tl);
            }
            printf("lbsdicli: type library of the event interface %ls: hr %lx\n", tlb, (unsigned long)hr);
        } else printf("lbsdicli: the event interface's type library is already registered\n");
    }
    if (fwd) treatas(1);
    printf("lbsdicli: registered (%s) %ls\n", machine ? "all users" : "this user", cmd);
    return 0;
}

/* ---------------------------------------------------------------- main */
int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cl, int show)
{
    int argc, i, embed = 0, reg = 0, unreg = 0, machine = 0, interactive = 0, dolog = 0;
    WCHAR **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    const WCHAR *fwdarg = NULL;
    MSG m; DWORD cookie; HRESULT hr; SOCKET lsock;
    (void)hi; (void)hp; (void)cl; (void)show;
    InitializeCriticalSection(&logcs); InitializeCriticalSection(&objcs);
    for (i = 1; i < argc; i++) {
        const WCHAR *a = argv[i];
        if (*a == L'-' || *a == L'/') a++;
        if (!_wcsicmp(a, L"Embedding") || !_wcsicmp(a, L"Automation")) embed = 1;
        else if (!_wcsicmp(a, L"regserver")) reg = 1;
        else if (!_wcsicmp(a, L"unregserver")) unreg = 1;
        else if (!_wcsicmp(a, L"machine")) machine = 1;
        else if (!_wcsicmp(a, L"interactive")) interactive = 1;
        else if (!_wcsicmp(a, L"log")) dolog = 1;
        else if (!_wcsicmp(a, L"port") && i + 1 < argc) listen_port = _wtoi(argv[++i]);
        else if (!_wcsicmp(a, L"forward") && i + 1 < argc) { forward = 1; fwdarg = argv[++i]; }
    }
    if (listen_port <= 0 || listen_port > 65535) listen_port = 47164;
    if (forward && FAILED(CLSIDFromString((LPOLESTR)fwdarg, &fwd_clsid))) forward = 0;
    if (reg || unreg) {
        static struct { GUID g; WCHAR s[40]; } fw;              /* (do_register reads the GUID, then the string at +8 WCHARs) */
        int r;
        CoInitialize(NULL);
        if (forward) { fw.g = fwd_clsid; wcsncpy(fw.s, fwdarg, 39); }
        if (AttachConsole((DWORD)-1)) freopen("CONOUT$", "w", stdout);   /* the console of the one who ran it */
        reg_port = listen_port; reg_log = dolog;
        r = do_register(machine || forward, unreg, interactive, forward ? (const WCHAR *)&fw : NULL);
        CoUninitialize();
        return r;
    }
    open_log(forward || dolog);
    logw("start%s", forward ? " (forward)" : "");
    if (!embed) { logw("not started by COM"); return 2; }
    mainthread = GetCurrentThreadId();
    PeekMessage(&m, NULL, 0, 0, PM_NOREMOVE);
    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) return 3;
    /* SDI calls with authentication level NONE (anonymous): this process accepts every caller of its own object */
    CoInitializeSecurity(NULL, -1, NULL, NULL, RPC_C_AUTHN_LEVEL_NONE, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE, NULL);
    load_evti();
    lsock = forward ? INVALID_SOCKET : start_listener();
    hr = CoRegisterClassObject(&CLSID_LBSDI, (IUnknown *)&fac, CLSCTX_LOCAL_SERVER, REGCLS_MULTIPLEUSE, &cookie);
    logw("class registered hr %lx", hr);
    SetTimer(NULL, 1, 60000, NULL);                            /* nobody asked for an object in a minute: end */
    while (GetMessage(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_TIMER) {
            if (!objects && !conns && !locks) break;
            KillTimer(NULL, 1);
        } else if (m.message == WM_USER) {                     /* an object or a connection ended: the last one? */
            if (!objects && !conns && !locks) SetTimer(NULL, 1, 5000, NULL);
        }
        DispatchMessage(&m);
    }
    CoRevokeClassObject(cookie);
    if (lsock != INVALID_SOCKET) closesocket(lsock);
    logw("end");
    CoUninitialize();
    return 0;
}
