/* lbaddinhost.c - the host of an add-in compiled by VB6 (a COM DLL add-in) for the Windows IDE of LinBASIC Studio
 * (Phase 63).
 *
 *   lbaddinhost <ProgID>          (LBADDIN_PORT / LBADDIN_KEY in the environment, as for the add-ins of runtime/addin.c)
 *   lbaddinhost --shared          (Phase 63b: all the add-ins of one bitness in one process, as VB6 has them all in its
 *                                 own - AddIn.Object is shared between them: LBADDIN_PORT / LBADDIN_KEY are those of a
 *                                 control connection, on which the IDE asks "L <ProgID> <port> <key>" for each add-in,
 *                                 which then has a connection of its own; "Q" or the end of the control connection ends
 *                                 the process)
 *
 * VB6 loads an add-in DLL into its own process and gives it its extensibility objects (VBIDE: VBE, VBProjects,
 * CodeModule, CommandBars ...) as COM objects. The IDE of LinBASIC Studio is a Python program; this helper is the
 * process the add-in DLL is loaded into (in-process, CoCreateInstance of its Connect class): it makes the VBIDE and
 * Office command bar objects as real COM objects - the dual interfaces of VB6EXT.OLB and of the Office 8.0 Object
 * Library slot for slot, so an add-in that binds early calls the right member (tables: lbaddinhost_tab.inc, made by
 * mkaddinhost.py), IDispatch for late binding, connection points for WithEvents - and each member goes to the IDE
 * over the protocol of the add-ins written in BASIC (one line a message, fields by tabs; runtime/addin.c and
 * ide/lbstudio/addinhost.py):
 *   this helper to the IDE:  K <key> | C <id> <M|G|L|S> <member> <arg>... (-> OK <value> [<arg>|-]... | ER <n> <text>)
 *                            | R <id>
 *   the IDE to this helper:  X connect <vbe> <mode> <addininst> | X disconnect <mode> | X startup | X update |
 *                            X shutdown | X event <id> <event> <arg>... | X quit   (-> D <arg>... | ER <n> <text>)
 * The IDE's events (X event) are given to the add-in's sinks (IConnectionPoint::Advise of its WithEvents variables)
 * by IDispatch::Invoke with the DISPIDs of the event interfaces; their ByRef arguments (handled, CancelDefault,
 * Cancel) go back in the answer. A 32-bit add-in needs the 32-bit helper (the IDE picks it by the DLL's machine), also
 * from the 64-bit IDE.
 *
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <winsock2.h>
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <olectl.h>
#include <ocidl.h>
#include <shellapi.h>
#include <docobj.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

typedef struct { const char *name; LONG memid; char inv; const char *types; } AMember;
typedef struct AIface {
    const char *name;
    GUID iid;
    const struct AIface *base;
    const AMember *m;
    int n;
    void *const *vtbl;
} AIface;
typedef struct { const char *tname; const AIface *ifc; const AIface *evif; } ATypeMap;

static HRESULT STDMETHODCALLTYPE ao_QueryInterface(void *t, REFIID riid, void **ppv);
static ULONG STDMETHODCALLTYPE ao_AddRef(void *t);
static ULONG STDMETHODCALLTYPE ao_Release(void *t);
static HRESULT STDMETHODCALLTYPE ao_GetTypeInfoCount(void *t, UINT *n);
static HRESULT STDMETHODCALLTYPE ao_GetTypeInfo(void *t, UINT i, LCID lcid, ITypeInfo **ti);
static HRESULT STDMETHODCALLTYPE ao_GetIDsOfNames(void *t, REFIID riid, LPOLESTR *names, UINT n, LCID lcid, DISPID *ids);
static HRESULT STDMETHODCALLTYPE ao_Invoke(void *t, DISPID id, REFIID riid, LCID lcid, WORD flags, DISPPARAMS *dp,
                                           VARIANT *res, EXCEPINFO *ei, UINT *argerr);
static HRESULT ah_call(void *t, const AMember *m, VARIANT *v, int n, void *ret);
struct AObj;
static HRESULT addin_object(struct AObj *o, const AMember *m, VARIANT *v, int n, void *ret);
static HRESULT paste_face(struct AObj *o, const AMember *m);
static HRESULT copy_face(struct AObj *o, const AMember *m);
static void ah_ref(VARIANT *v, VARTYPE vt, void *p) { VariantInit(v); V_VT(v) = vt; v->byref = p; }

#include "lbaddinhost_tab.inc"

static void *const V_OBJ[7] = {
    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,
    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,
};
static const AIface I_OBJ = {"Object", {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}}, 0, 0, 0, V_OBJ};
/* IDTExtensibility2 (MSADDNDR, the Connect designer and Implements IDTExtensibility2) and VB5's IDTExtensibility */
static const GUID IID_IDTExt2 = {0xB65AD801, 0xABAF, 0x11D0, {0xBB, 0x8B, 0x00, 0xA0, 0xC9, 0x0F, 0x27, 0x44}};
static const GUID IID_IDTExt1 = {0x0002E151, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
/* our own: QueryInterface with it gives the helper's object (an object of the IDE) */
static const GUID IID_LbProxy = {0x6C62A63A, 0x0063, 0x4C42, {0x41, 0x44, 0x44, 0x49, 0x4E, 0x48, 0x53, 0x54}};
static const GUID IID_ISupportErrorInfo_ = {0xDF0B3D60, 0x548F, 0x101B, {0x8E, 0x65, 0x08, 0x00, 0x2B, 0x2B, 0xD1, 0x19}};
static const GUID IID_ICPC_ = {0xB196B284, 0xBAB4, 0x101A, {0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07}};
static const GUID IID_ICP_ = {0xB196B286, 0xBAB4, 0x101A, {0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07}};
static const GUID IID_IEnumVARIANT_ = {0x00020404, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

/* ---------------------------------------------------------------- text */
typedef struct { char *p; size_t n, cap; } sbuf;
static void sb_put(sbuf *b, const char *s, size_t n)
{
    if (b->n + n + 1 > b->cap) { b->cap = (b->n + n + 1) * 2; b->p = (char *)realloc(b->p, b->cap); }
    memcpy(b->p + b->n, s, n); b->n += n; b->p[b->n] = 0;
}
static void sb_s(sbuf *b, const char *s) { sb_put(b, s, strlen(s)); }
static void sb_text(sbuf *b, const char *s)
{
    for (; *s; s++) {
        if (*s == '\t') sb_s(b, "\\t");
        else if (*s == '\n') sb_s(b, "\\n");
        else if (*s == '\r') sb_s(b, "\\r");
        else if (*s == '\\') sb_s(b, "\\\\");
        else sb_put(b, s, 1);
    }
}
static char *utf8_of(const WCHAR *w, int wn)
{
    if (!w) return _strdup("");
    if (wn < 0) wn = (int)wcslen(w);
    int n = WideCharToMultiByte(CP_UTF8, 0, w, wn, 0, 0, 0, 0);
    char *s = (char *)malloc((size_t)n + 1);
    WideCharToMultiByte(CP_UTF8, 0, w, wn, s, n, 0, 0);
    s[n] = 0;
    return s;
}
static BSTR bstr_of(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, 0, 0);
    BSTR b = SysAllocStringLen(0, (UINT)(n > 0 ? n - 1 : 0));
    if (b && n > 1) MultiByteToWideChar(CP_UTF8, 0, s, -1, b, n);
    return b;
}

/* LBADDINHOST_LOG=<file>: what goes between the add-in and the IDE, the interfaces asked for that the objects do not have,
 * and a crash (for finding out what an add-in needs) */
static FILE *g_log;
static void trace(const char *fmt, ...)
{
    if (!g_log) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
}
static void trace_iid(const char *what, const char *tname, REFIID riid)
{
    if (!g_log) return;
    WCHAR w[64];
    StringFromGUID2(riid, w, 64);
    char *s = utf8_of(w, -1);
    trace("%s %s %s", what, tname, s);
    free(s);
}
static LONG WINAPI crashed(EXCEPTION_POINTERS *ep)
{
    trace("CRASH code 0x%08lX at %p", (unsigned long)ep->ExceptionRecord->ExceptionCode, ep->ExceptionRecord->ExceptionAddress);
    return EXCEPTION_CONTINUE_SEARCH;
}

/* ---------------------------------------------------------------- the connections to the IDE
 * One connection for each add-in (its objects' ids are its own); in a shared helper also the control connection. The
 * code below works on the current connection C (the g_ names are its fields): a line of a connection is handled with C
 * set to it, a call of an object goes over the connection of the object. */
struct AObj;
typedef struct Conn {
    SOCKET sock;
    WSAEVENT ev;
    char *in; size_t inn, incap;
    int quit, depth, dead, control;
    struct AObj *objs;                  /* the objects of the IDE it has */
    IUnknown *addin;                    /* the add-in's Connect object */
    void **ext;                         /* its IDTExtensibility2 (or VB5's IDTExtensibility) */
    int ext2;
    IDispatch *vb4;                     /* a VB4-style add-in: ConnectAddIn / DisconnectAddIn by name (Phase 63b) */
    HRESULT create_hr;
    char progid[256];
    struct Conn *next;
} Conn;
static Conn g_conn0, *C = &g_conn0, *g_conns;
static int g_closing, g_shared, g_exit;
#define g_sock (C->sock)
#define g_ev (C->ev)
#define g_in (C->in)
#define g_inn (C->inn)
#define g_incap (C->incap)
#define g_quit (C->quit)
#define g_objs (C->objs)
#define g_addin (C->addin)
#define g_ext (C->ext)
#define g_ext2 (C->ext2)
#define g_create_hr (C->create_hr)
#define g_progid (C->progid)

static void put(const char *s, size_t n)
{
    while (n > 0 && g_sock != INVALID_SOCKET) {
        int r = send(g_sock, s, (int)n, 0);
        if (r == SOCKET_ERROR) {
            if (WSAGetLastError() == WSAEWOULDBLOCK) { fd_set w; FD_ZERO(&w); FD_SET(g_sock, &w); select(0, 0, &w, 0, 0); continue; }
            closesocket(g_sock); g_sock = INVALID_SOCKET; return;
        }
        s += r; n -= (size_t)r;
    }
}
static void sb_send(sbuf *b)
{
    if (g_log) trace("%s> %.300s", C->control ? "ctl " : "", b->p ? b->p : "");
    sb_s(b, "\n"); put(b->p, b->n); free(b->p); b->p = 0; b->n = b->cap = 0;
}

/* what the socket has now (without waiting); 0 when the connection ended */
static int recv_some(void)
{
    if (g_sock == INVALID_SOCKET) return 0;
    for (;;) {
        char b[8192];
        int r = recv(g_sock, b, sizeof b, 0);
        if (r == SOCKET_ERROR) return WSAGetLastError() == WSAEWOULDBLOCK;
        if (r == 0) { closesocket(g_sock); g_sock = INVALID_SOCKET; return 0; }
        if (g_inn + (size_t)r > g_incap) { g_incap = (g_inn + (size_t)r) * 2; g_in = (char *)realloc(g_in, g_incap); }
        memcpy(g_in + g_inn, b, (size_t)r); g_inn += (size_t)r;
    }
}
static int has_line(void) { return g_in && g_inn && memchr(g_in, '\n', g_inn) != 0; }
static void serve_others(Conn *waiting);

/* a line (its fields unescaped, in *line which the caller frees); waits for it when wait; 0: none / the end */
static int take_line(char **f, int maxf, char **line, int wait)
{
    *line = 0;
    while (!has_line()) {
        if (g_sock == INVALID_SOCKET || !wait) return 0;
        /* (while the IDE answers, the messages other threads and processes send to this thread's windows are handled -
         * the IDE putting a tool window of this helper in its own window sends some: no deadlock; posted messages wait;
         * and what the IDE asks the other add-ins of a shared helper meanwhile - an event while it does what this one
         * asked - is done now, as VB6 does it on its one thread) */
        HANDLE evs[64];
        int ne = 0;
        evs[ne++] = g_ev;
        for (Conn *x = g_conns; x && ne < 64; x = x->next) if (x != C && x->sock != INVALID_SOCKET) evs[ne++] = x->ev;
        DWORD r = MsgWaitForMultipleObjectsEx((DWORD)ne, evs, 50, QS_SENDMESSAGE, 0);
        if (r < WAIT_OBJECT_0 + (DWORD)ne) WSAResetEvent(evs[r - WAIT_OBJECT_0]);
        else if (r == WAIT_OBJECT_0 + (DWORD)ne) { MSG m; PeekMessageW(&m, 0, 0, 0, PM_NOREMOVE | PM_QS_SENDMESSAGE); }
        if (g_conns) serve_others(C);
        if (!recv_some()) return 0;
    }
    char *nl = (char *)memchr(g_in, '\n', g_inn);
    size_t n = (size_t)(nl - g_in);
    char *s = (char *)malloc(n + 1);
    memcpy(s, g_in, n); s[n] = 0;
    memmove(g_in, nl + 1, g_inn - n - 1); g_inn -= n + 1;
    if (n && s[n - 1] == '\r') s[n - 1] = 0;
    if (g_log) trace("%s< %.300s", C->control ? "ctl " : "", s);
    int nf = 0;
    char *p = s;
    f[nf++] = p;
    for (; *p && nf < maxf; p++) if (*p == '\t') { *p = 0; f[nf++] = p + 1; }
    for (int i = 0; i < nf; i++) {
        char *a = f[i], *d = f[i];
        for (; *a; a++) {
            if (*a == '\\' && a[1]) { a++; *d++ = *a == 't' ? '\t' : *a == 'n' ? '\n' : *a == 'r' ? '\r' : *a; }
            else *d++ = *a;
        }
        *d = 0;
    }
    *line = s;
    return nf;
}

/* ---------------------------------------------------------------- errors */
static HRESULT hr_of(long n)
{
    if (n > 0 && n < 65536) return MAKE_HRESULT(SEVERITY_ERROR, FACILITY_CONTROL, n);
    if (n < 0) return (HRESULT)n;
    return E_FAIL;
}
static void set_errinfo(const char *desc, const GUID *iid)
{
    ICreateErrorInfo *cei;
    if (FAILED(CreateErrorInfo(&cei))) return;
    BSTR d = bstr_of(desc), s = SysAllocString(L"LinBASIC Studio");
    ICreateErrorInfo_SetDescription(cei, d);
    ICreateErrorInfo_SetSource(cei, s);
    if (iid) ICreateErrorInfo_SetGUID(cei, iid);
    SysFreeString(d); SysFreeString(s);
    IErrorInfo *ei;
    if (SUCCEEDED(ICreateErrorInfo_QueryInterface(cei, &IID_IErrorInfo, (void **)&ei))) {
        SetErrorInfo(0, ei);
        IErrorInfo_Release(ei);
    }
    ICreateErrorInfo_Release(cei);
}
/* the error of a call into the add-in, for the IDE: its number and description */
static void err_text(HRESULT hr, long *num, char **desc)
{
    IErrorInfo *ei = 0;
    BSTR d = 0;
    if (GetErrorInfo(0, &ei) == S_OK && ei) { IErrorInfo_GetDescription(ei, &d); IErrorInfo_Release(ei); }
    *num = HRESULT_FACILITY(hr) == FACILITY_CONTROL ? (long)HRESULT_CODE(hr) : (long)hr;
    if (d && *d) *desc = utf8_of(d, -1);
    else {
        char t[64];
        snprintf(t, sizeof t, "Automation error (0x%08lX)", (unsigned long)hr);
        *desc = _strdup(t);
    }
    SysFreeString(d);
}

/* ---------------------------------------------------------------- the objects of the IDE
 * one COM object for each object of the IDE (its id): the same object while the add-in holds it (Is works) */
#define MAXSINKS 16
typedef struct AObj {
    void *const *vtbl;                  /* the object's interface (dual): the object's pointer */
    const void *sei;                    /* ISupportErrorInfo */
    const void *cpc;                    /* IConnectionPointContainer (an event source) */
    const void *cp;                     /* its IConnectionPoint */
    LONG ref;
    long id;
    const AIface *ifc, *evif;
    char tname[64];
    IDispatch *sink[MAXSINKS];
    unsigned char byname[MAXSINKS];     /* a VB4 add-in's sink (ConnectEvents): its methods by name (Phase 63b) */
    Conn *c;                            /* the connection (add-in) it belongs to */
    struct AObj *next;
} AObj;

#define OBJ_OF(p, f) ((AObj *)((char *)(p) - offsetof(AObj, f)))

static const AIface *iface_named(const char *name)
{
    for (int i = 0; ALL_IFACES[i]; i++) if (!_stricmp(ALL_IFACES[i]->name, name)) return ALL_IFACES[i];
    return 0;
}
static const ATypeMap *typemap(const char *tname)
{
    for (int i = 0; TYPEMAP[i].tname; i++) if (!_stricmp(TYPEMAP[i].tname, tname)) return &TYPEMAP[i];
    return 0;
}
static int derives(const AIface *a, const AIface *b)
{
    for (; a; a = a->base) if (a == b) return 1;
    return 0;
}

static AObj *find_obj(long id)
{
    for (AObj *o = g_objs; o; o = o->next) if (o->id == id) return o;
    return 0;
}

static const void *SEI_VT[4], *CPC_VT[5], *CP_VT[8];

/* the object of the IDE with this id (a new reference); decl: the interface the member gives (its type) */
static AObj *proxy_get(long id, const char *tname, const AIface *decl)
{
    AObj *o = find_obj(id);
    if (o) { InterlockedIncrement(&o->ref); return o; }
    o = (AObj *)calloc(1, sizeof *o);
    const ATypeMap *tm = tname && *tname ? typemap(tname) : 0;
    o->ifc = tm ? tm->ifc : 0;
    o->evif = tm ? tm->evif : 0;
    if (decl && (!o->ifc || !derives(o->ifc, decl))) o->ifc = decl;   /* (the type the member gives wins) */
    if (!o->ifc || !o->ifc->vtbl) o->ifc = &I_OBJ;
    o->vtbl = o->ifc->vtbl;
    o->sei = SEI_VT;
    o->cpc = CPC_VT;
    o->cp = CP_VT;
    o->ref = 1;
    o->id = id;
    o->c = C;
    snprintf(o->tname, sizeof o->tname, "%s", tname && *tname ? tname : o->ifc->name);
    o->next = g_objs;
    g_objs = o;
    return o;
}

static void obj_free(AObj *o)
{
    Conn *save = C;
    C = o->c;
    for (AObj **pp = &g_objs; *pp; pp = &(*pp)->next) if (*pp == o) { *pp = o->next; break; }
    for (int i = 0; i < MAXSINKS; i++) if (o->sink[i]) IDispatch_Release(o->sink[i]);
    if (!g_closing && !C->dead && g_sock != INVALID_SOCKET && o->id > 0) {
        char b[48];
        snprintf(b, sizeof b, "R\t%ld\n", o->id);
        put(b, strlen(b));
    }
    free(o);
    C = save;
}

static HRESULT obj_qi(AObj *o, REFIID riid, void **ppv)
{
    *ppv = 0;
    /* (VB6's VBBuildEvents object has no IDispatch: Set x As Object = Events2.VBBuildEvents is error 13 - VB6 oracle
     * DEV-63b ora63e; WithEvents takes it through its connection point) */
    if (IsEqualIID(riid, &IID_IDispatch) && o->ifc == &I_U_VBBuildEvents) { trace_iid("QI-no", o->tname, riid); return E_NOINTERFACE; }
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IDispatch)) *ppv = &o->vtbl;
    else if (IsEqualIID(riid, &IID_LbProxy)) *ppv = o;
    else if (IsEqualIID(riid, &IID_ISupportErrorInfo_)) *ppv = &o->sei;
    else if (IsEqualIID(riid, &IID_ICPC_) && o->evif) *ppv = &o->cpc;
    else {
        for (const AIface *a = o->ifc; a; a = a->base) if (IsEqualIID(riid, &a->iid)) { *ppv = &o->vtbl; break; }
    }
    if (!*ppv) { trace_iid("QI-no", o->tname, riid); return E_NOINTERFACE; }
    InterlockedIncrement(&o->ref);
    return S_OK;
}
static ULONG obj_release(AObj *o)
{
    LONG r = InterlockedDecrement(&o->ref);
    if (r == 0) obj_free(o);
    return (ULONG)r;
}

static HRESULT STDMETHODCALLTYPE ao_QueryInterface(void *t, REFIID riid, void **ppv) { return obj_qi((AObj *)t, riid, ppv); }
static ULONG STDMETHODCALLTYPE ao_AddRef(void *t) { return (ULONG)InterlockedIncrement(&((AObj *)t)->ref); }
static ULONG STDMETHODCALLTYPE ao_Release(void *t) { return obj_release((AObj *)t); }

/* ISupportErrorInfo: the errors of the members carry their description (Err.Description of the add-in) */
static HRESULT STDMETHODCALLTYPE sei_qi(void *t, REFIID riid, void **ppv) { return obj_qi(OBJ_OF(t, sei), riid, ppv); }
static ULONG STDMETHODCALLTYPE sei_addref(void *t) { return (ULONG)InterlockedIncrement(&OBJ_OF(t, sei)->ref); }
static ULONG STDMETHODCALLTYPE sei_release(void *t) { return obj_release(OBJ_OF(t, sei)); }
static HRESULT STDMETHODCALLTYPE sei_supports(void *t, REFIID riid) { (void)t; (void)riid; return S_OK; }
static const void *SEI_VT[4] = {(void *)sei_qi, (void *)sei_addref, (void *)sei_release, (void *)sei_supports};

/* IConnectionPointContainer / IConnectionPoint: the event interface of the object (WithEvents) */
static HRESULT STDMETHODCALLTYPE cpc_qi(void *t, REFIID riid, void **ppv) { return obj_qi(OBJ_OF(t, cpc), riid, ppv); }
static ULONG STDMETHODCALLTYPE cpc_addref(void *t) { return (ULONG)InterlockedIncrement(&OBJ_OF(t, cpc)->ref); }
static ULONG STDMETHODCALLTYPE cpc_release(void *t) { return obj_release(OBJ_OF(t, cpc)); }
static HRESULT STDMETHODCALLTYPE cpc_enum(void *t, void **pp) { (void)t; *pp = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cpc_find(void *t, REFIID riid, void **ppcp)
{
    AObj *o = OBJ_OF(t, cpc);
    *ppcp = 0;
    if (!o->evif || !(IsEqualIID(riid, &o->evif->iid) || IsEqualIID(riid, &IID_IDispatch))) return CONNECT_E_NOCONNECTION;
    *ppcp = &o->cp;
    InterlockedIncrement(&o->ref);
    return S_OK;
}
static const void *CPC_VT[5] = {(void *)cpc_qi, (void *)cpc_addref, (void *)cpc_release, (void *)cpc_enum, (void *)cpc_find};

static HRESULT STDMETHODCALLTYPE cp_qi(void *t, REFIID riid, void **ppv)
{
    AObj *o = OBJ_OF(t, cp);
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_ICP_)) {
        *ppv = t; InterlockedIncrement(&o->ref); return S_OK;
    }
    *ppv = 0;
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE cp_addref(void *t) { return (ULONG)InterlockedIncrement(&OBJ_OF(t, cp)->ref); }
static ULONG STDMETHODCALLTYPE cp_release(void *t) { return obj_release(OBJ_OF(t, cp)); }
static HRESULT STDMETHODCALLTYPE cp_iface(void *t, IID *iid) { AObj *o = OBJ_OF(t, cp); *iid = o->evif->iid; return S_OK; }
static HRESULT STDMETHODCALLTYPE cp_container(void *t, void **pp)
{
    AObj *o = OBJ_OF(t, cp);
    *pp = &o->cpc; InterlockedIncrement(&o->ref);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE cp_advise(void *t, IUnknown *sink, DWORD *cookie)
{
    AObj *o = OBJ_OF(t, cp);
    IDispatch *d = 0;
    *cookie = 0;
    if (!sink) return E_POINTER;
    if (FAILED(IUnknown_QueryInterface(sink, &o->evif->iid, (void **)&d)) &&
        FAILED(IUnknown_QueryInterface(sink, &IID_IDispatch, (void **)&d))) return CONNECT_E_CANNOTCONNECT;
    for (int i = 0; i < MAXSINKS; i++)
        if (!o->sink[i]) { o->sink[i] = d; *cookie = (DWORD)(i + 1); return S_OK; }
    IDispatch_Release(d);
    return CONNECT_E_ADVISELIMIT;
}
static HRESULT STDMETHODCALLTYPE cp_unadvise(void *t, DWORD cookie)
{
    AObj *o = OBJ_OF(t, cp);
    if (cookie < 1 || cookie > MAXSINKS || !o->sink[cookie - 1]) return CONNECT_E_NOCONNECTION;
    IDispatch *d = o->sink[cookie - 1];
    o->sink[cookie - 1] = 0;
    IDispatch_Release(d);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE cp_enumc(void *t, void **pp) { (void)t; *pp = 0; return E_NOTIMPL; }
static const void *CP_VT[8] = {(void *)cp_qi, (void *)cp_addref, (void *)cp_release, (void *)cp_iface,
                               (void *)cp_container, (void *)cp_advise, (void *)cp_unadvise, (void *)cp_enumc};

/* GetTypeInfo: a type description with the IDE's TypeName (TypeName(VBInstance) = "VBE", as in VB6) */
static ICreateTypeLib2 *g_ctl;
typedef struct TI { char name[64]; ITypeInfo *ti; struct TI *next; } TI;
static TI *g_tis;
static ITypeInfo *typeinfo_named(const char *name)
{
    for (TI *x = g_tis; x; x = x->next) if (!strcmp(x->name, name)) return x->ti;
    if (!g_ctl) {
#ifdef _WIN64
        if (FAILED(CreateTypeLib2(SYS_WIN64, L"lbaddinhost.tlb", &g_ctl))) return 0;
#else
        if (FAILED(CreateTypeLib2(SYS_WIN32, L"lbaddinhost.tlb", &g_ctl))) return 0;
#endif
        ICreateTypeLib2_SetName(g_ctl, L"LinBASICStudio");
    }
    BSTR w = bstr_of(name);
    ICreateTypeInfo *cti = 0;
    HRESULT hr = ICreateTypeLib2_CreateTypeInfo(g_ctl, w, TKIND_DISPATCH, &cti);
    SysFreeString(w);
    if (FAILED(hr)) return 0;
    ICreateTypeInfo_LayOut(cti);
    ITypeInfo *ti = 0;
    ICreateTypeInfo_QueryInterface(cti, &IID_ITypeInfo, (void **)&ti);
    ICreateTypeInfo_Release(cti);
    if (!ti) return 0;
    TI *x = (TI *)calloc(1, sizeof *x);
    snprintf(x->name, sizeof x->name, "%s", name);
    x->ti = ti;
    x->next = g_tis;
    g_tis = x;
    return ti;
}
static HRESULT STDMETHODCALLTYPE ao_GetTypeInfoCount(void *t, UINT *n) { (void)t; *n = 1; return S_OK; }
static HRESULT STDMETHODCALLTYPE ao_GetTypeInfo(void *t, UINT i, LCID lcid, ITypeInfo **pti)
{
    (void)lcid;
    *pti = 0;
    if (i != 0) return DISP_E_BADINDEX;
    ITypeInfo *ti = typeinfo_named(((AObj *)t)->tname);
    if (!ti) return E_NOTIMPL;
    ITypeInfo_AddRef(ti);
    *pti = ti;
    return S_OK;
}

/* ---------------------------------------------------------------- For Each: an enumerator of the items */
typedef struct { const void *vtbl; LONG ref; ULONG pos, n; VARIANT *items; } AEnum;
static const void *ENUM_VT[7];
static AEnum *enum_new(VARIANT *items, ULONG n, ULONG pos)
{
    AEnum *e = (AEnum *)calloc(1, sizeof *e);
    e->vtbl = ENUM_VT; e->ref = 1; e->n = n; e->pos = pos;
    e->items = (VARIANT *)calloc(n ? n : 1, sizeof(VARIANT));
    for (ULONG i = 0; i < n; i++) { VariantInit(&e->items[i]); VariantCopy(&e->items[i], &items[i]); }
    return e;
}
static HRESULT STDMETHODCALLTYPE en_qi(void *t, REFIID riid, void **ppv)
{
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IEnumVARIANT_)) {
        *ppv = t; InterlockedIncrement(&((AEnum *)t)->ref); return S_OK;
    }
    *ppv = 0;
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE en_addref(void *t) { return (ULONG)InterlockedIncrement(&((AEnum *)t)->ref); }
static ULONG STDMETHODCALLTYPE en_release(void *t)
{
    AEnum *e = (AEnum *)t;
    LONG r = InterlockedDecrement(&e->ref);
    if (r == 0) {
        for (ULONG i = 0; i < e->n; i++) VariantClear(&e->items[i]);
        free(e->items); free(e);
    }
    return (ULONG)r;
}
static HRESULT STDMETHODCALLTYPE en_next(void *t, ULONG c, VARIANT *v, ULONG *got)
{
    AEnum *e = (AEnum *)t;
    ULONG k = 0;
    for (; k < c && e->pos < e->n; k++, e->pos++) { VariantInit(&v[k]); VariantCopy(&v[k], &e->items[e->pos]); }
    if (got) *got = k;
    return k == c ? S_OK : S_FALSE;
}
static HRESULT STDMETHODCALLTYPE en_skip(void *t, ULONG c)
{
    AEnum *e = (AEnum *)t;
    e->pos = e->pos + c > e->n ? e->n : e->pos + c;
    return e->pos < e->n ? S_OK : S_FALSE;
}
static HRESULT STDMETHODCALLTYPE en_reset(void *t) { ((AEnum *)t)->pos = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE en_clone(void *t, void **pp)
{
    AEnum *e = (AEnum *)t;
    *pp = enum_new(e->items, e->n, e->pos);
    return S_OK;
}
static const void *ENUM_VT[7] = {(void *)en_qi, (void *)en_addref, (void *)en_release, (void *)en_next,
                                 (void *)en_skip, (void *)en_reset, (void *)en_clone};

/* ---------------------------------------------------------------- values (as runtime/addin.c writes them) */
static AObj *proxy_of(IUnknown *u)
{
    AObj *o = 0;
    if (u && SUCCEEDED(IUnknown_QueryInterface(u, &IID_LbProxy, (void **)&o)) && o) {
        obj_release(o);                         /* (the reference QueryInterface gave) */
        return o;
    }
    return 0;
}

static void sb_value(sbuf *b, const VARIANT *v0)
{
    char t[96];
    VARIANT v;
    VariantInit(&v);
    /* a NULL BSTR (vbNullString, a String never set) is "z", not "": VB6 tells it apart - Member.Description =
       vbNullString leaves the description, ReplaceLine / InsertLines refuse it (VB6 oracles DEV-ADDINS oras, orat) */
    const VARIANT *p0 = v0;
    while (V_VT(p0) == (VT_BYREF | VT_VARIANT) && V_VARIANTREF(p0)) p0 = V_VARIANTREF(p0);
    if ((V_VT(p0) == VT_BSTR && !V_BSTR(p0)) || (V_VT(p0) == (VT_BYREF | VT_BSTR) && V_BSTRREF(p0) && !*V_BSTRREF(p0))) {
        sb_s(b, "z");
        return;
    }
    if (V_VT(v0) & VT_BYREF) { if (FAILED(VariantCopyInd(&v, (VARIANT *)v0))) { sb_s(b, "e"); return; } }
    else if (FAILED(VariantCopy(&v, (VARIANT *)v0))) { sb_s(b, "e"); return; }
    switch (V_VT(&v)) {
    case VT_EMPTY: sb_s(b, "e"); break;
    case VT_NULL: sb_s(b, "n"); break;
    case VT_ERROR: sb_s(b, V_ERROR(&v) == DISP_E_PARAMNOTFOUND ? "m" : "e"); break;
    case VT_I2: snprintf(t, sizeof t, "h:%d", V_I2(&v)); sb_s(b, t); break;
    case VT_I4: snprintf(t, sizeof t, "i:%ld", (long)V_I4(&v)); sb_s(b, t); break;
    case VT_INT: snprintf(t, sizeof t, "i:%ld", (long)V_INT(&v)); sb_s(b, t); break;
    case VT_R4: snprintf(t, sizeof t, "f:%.9g", V_R4(&v)); sb_s(b, t); break;
    case VT_R8: snprintf(t, sizeof t, "d:%.17g", V_R8(&v)); sb_s(b, t); break;
    case VT_DATE: snprintf(t, sizeof t, "t:%.17g", V_DATE(&v)); sb_s(b, t); break;
    case VT_CY: { double d; VarR8FromCy(V_CY(&v), &d); snprintf(t, sizeof t, "c:%.17g", d); sb_s(b, t); break; }
    case VT_BOOL: sb_s(b, V_BOOL(&v) ? "b:1" : "b:0"); break;
    case VT_UI1: snprintf(t, sizeof t, "y:%d", V_UI1(&v)); sb_s(b, t); break;
    case VT_DISPATCH: case VT_UNKNOWN: {
        AObj *o = proxy_of(V_UNKNOWN(&v));      /* (an object of the add-in itself: the IDE gets Nothing; one of
                                                   another add-in's connection too) */
        snprintf(t, sizeof t, "o:%ld", o && o->c == C ? o->id : 0L);
        sb_s(b, t);
        break;
    }
    case VT_BSTR: { char *s = utf8_of(V_BSTR(&v), (int)SysStringLen(V_BSTR(&v))); sb_s(b, "s:"); sb_text(b, s); free(s); break; }
    default:
        if (SUCCEEDED(VariantChangeType(&v, &v, 0, VT_BSTR))) {
            char *s = utf8_of(V_BSTR(&v), -1);
            sb_s(b, "s:"); sb_text(b, s); free(s);
        } else sb_s(b, "e");
    }
    VariantClear(&v);
}

/* a value of the IDE as a VARIANT (an object: a new reference to its COM object; decl: the type the member gives) */
static void value_of(const char *a, VARIANT *v, const AIface *decl)
{
    char k = a[0];
    const char *s = k && a[1] == ':' ? a + 2 : "";
    VariantInit(v);
    switch (k) {
    case 'm': V_VT(v) = VT_ERROR; V_ERROR(v) = DISP_E_PARAMNOTFOUND; break;
    case 'n': V_VT(v) = VT_NULL; break;
    case 's': V_VT(v) = VT_BSTR; V_BSTR(v) = bstr_of(s); break;
    case 'h': V_VT(v) = VT_I2; V_I2(v) = (SHORT)atoi(s); break;
    case 'i': V_VT(v) = VT_I4; V_I4(v) = (LONG)atol(s); break;
    case 'f': V_VT(v) = VT_R4; V_R4(v) = (float)atof(s); break;
    case 'd': V_VT(v) = VT_R8; V_R8(v) = atof(s); break;
    case 't': V_VT(v) = VT_DATE; V_DATE(v) = atof(s); break;
    case 'c': V_VT(v) = VT_CY; VarCyFromR8(atof(s), &V_CY(v)); break;
    case 'b': V_VT(v) = VT_BOOL; V_BOOL(v) = atoi(s) ? VARIANT_TRUE : VARIANT_FALSE; break;
    case 'y': V_VT(v) = VT_UI1; V_UI1(v) = (BYTE)atoi(s); break;
    case 'o': {
        long id = atol(s);
        const char *tn = strchr(s, ':');
        V_VT(v) = VT_DISPATCH;
        V_DISPATCH(v) = id > 0 ? (IDispatch *)&proxy_get(id, tn ? tn + 1 : "", decl)->vtbl : 0;
        break;
    }
    case 'a': {                                 /* a String() (VB4's FileControl events, Phase 63c): "a:<n>" then each
                                                   item after a 0x1F; lower bound 0, as VB6 passes it */
        long n = atol(s);
        SAFEARRAY *sa = SafeArrayCreateVector(VT_BSTR, 0, (ULONG)(n > 0 ? n : 0));
        const char *p = strchr(s, 0x1F);
        for (long i = 0; sa && i < n; i++) {
            const char *e = p ? strchr(p + 1, 0x1F) : 0;
            char tmp[1024] = "";
            if (p) {
                size_t l = e ? (size_t)(e - p - 1) : strlen(p + 1);
                if (l >= sizeof tmp) l = sizeof tmp - 1;
                memcpy(tmp, p + 1, l);
                tmp[l] = 0;
            }
            BSTR w = bstr_of(tmp);
            SafeArrayPutElement(sa, &i, w);     /* (copies the BSTR) */
            SysFreeString(w);
            p = e;
        }
        if (sa) { V_VT(v) = VT_ARRAY | VT_BSTR; V_ARRAY(v) = sa; }
        break;
    }
    default: break;
    }
}

/* a value into the storage of a ByRef argument (its type kept) */
static void put_byref(VARIANT *a, VARIANT *val)
{
    VARTYPE vt = (VARTYPE)(V_VT(a) & ~VT_BYREF);
    if (vt == VT_VARIANT) { VariantClear(V_VARIANTREF(a)); VariantCopy(V_VARIANTREF(a), val); return; }
    VARIANT c;
    VariantInit(&c);
    if (vt == VT_DISPATCH || vt == VT_UNKNOWN) {
        if (V_VT(val) != VT_DISPATCH && V_VT(val) != VT_UNKNOWN && V_VT(val) != VT_EMPTY) return;
        IUnknown *old = *(IUnknown **)a->byref;
        IUnknown *nu = V_VT(val) == VT_EMPTY ? 0 : V_UNKNOWN(val);
        if (nu) IUnknown_AddRef(nu);
        *(IUnknown **)a->byref = nu;
        if (old) IUnknown_Release(old);
        return;
    }
    if (FAILED(VariantChangeType(&c, val, 0, vt))) return;
    switch (vt) {
    case VT_BSTR: SysFreeString(*V_BSTRREF(a)); *V_BSTRREF(a) = V_BSTR(&c); V_VT(&c) = VT_EMPTY; break;
    case VT_I4: *V_I4REF(a) = V_I4(&c); break;
    case VT_I2: *V_I2REF(a) = V_I2(&c); break;
    case VT_BOOL: *V_BOOLREF(a) = V_BOOL(&c); break;
    case VT_R8: *V_R8REF(a) = V_R8(&c); break;
    case VT_R4: *V_R4REF(a) = V_R4(&c); break;
    case VT_UI1: *V_UI1REF(a) = V_UI1(&c); break;
    default: break;
    }
    VariantClear(&c);
}

/* ---------------------------------------------------------------- members of the objects: to the IDE */
static void handle_ide(char **f, int nf);

/* C <id> <kind> <member> <args>: the answer of the IDE into *res; ByRef arguments back; S_OK or the error */
static HRESULT call_ide_(AObj *o, char kind, const char *name, VARIANT *args, int n, VARIANT *res, const AIface *decl);
static HRESULT call_ide(AObj *o, char kind, const char *name, VARIANT *args, int n, VARIANT *res, const AIface *decl)
{
    Conn *save = C;
    C = o->c;
    C->depth++;
    HRESULT hr = call_ide_(o, kind, name, args, n, res, decl);
    C->depth--;
    C = save;
    return hr;
}
static HRESULT call_ide_(AObj *o, char kind, const char *name, VARIANT *args, int n, VARIANT *res, const AIface *decl)
{
    VariantInit(res);
    if (g_sock == INVALID_SOCKET) { set_errinfo("The IDE is not there any more", 0); return hr_of(440); }
    sbuf b = {0};
    char t[64];
    snprintf(t, sizeof t, "C\t%ld\t%c\t", o->id, kind);
    sb_s(&b, t);
    sb_text(&b, name);
    for (int i = 0; i < n; i++) { sb_s(&b, "\t"); sb_value(&b, &args[i]); }
    sb_send(&b);
    for (;;) {
        char *f[64], *line;
        int nf = take_line(f, 64, &line, 1);
        if (nf == 0) { set_errinfo("The IDE is not there any more", 0); return hr_of(440); }
        if (!strcmp(f[0], "OK")) {
            if (nf > 1) value_of(f[1], res, decl);
            for (int i = 2; i < nf && i - 2 < n; i++) {
                if (!strcmp(f[i], "-") || !(V_VT(&args[i - 2]) & VT_BYREF)) continue;
                VARIANT bv;
                value_of(f[i], &bv, 0);
                put_byref(&args[i - 2], &bv);
                VariantClear(&bv);
            }
            free(line);
            return S_OK;
        }
        if (!strcmp(f[0], "ER")) {
            long num = nf > 1 ? atol(f[1]) : 5;
            set_errinfo(nf > 2 ? f[2] : "", &o->ifc->iid);
            free(line);
            return hr_of(num);
        }
        if (!strcmp(f[0], "X")) handle_ide(f, nf);     /* (the IDE calls the add-in while it answers) */
        free(line);
    }
}

/* the items of a collection for For Each: Count, then _EnumItem(1..Count) - the IDE's order of For Each, which is not
   Item's for VB6's Members (third-party add-ins test, VB6 oracle DEV-ADDINS oram) -, Item(1..Count) if the IDE has no
   _EnumItem for it */
static HRESULT make_enum(AObj *o, IUnknown **out)
{
    VARIANT c;
    HRESULT hr = call_ide(o, 'G', "count", 0, 0, &c, 0);
    if (FAILED(hr)) return hr;
    VariantChangeType(&c, &c, 0, VT_I4);
    LONG n = V_VT(&c) == VT_I4 ? V_I4(&c) : 0;
    VariantClear(&c);
    VARIANT *items = (VARIANT *)calloc(n > 0 ? (size_t)n : 1, sizeof(VARIANT));
    const char *get = "_enumitem";
    for (LONG i = 0; i < n; i++) {
        VARIANT a;
        V_VT(&a) = VT_I4; V_I4(&a) = i + 1;
        hr = call_ide(o, 'M', get, &a, 1, &items[i], 0);
        if (FAILED(hr) && i == 0 && get[0] == '_') {
            get = "item";
            hr = call_ide(o, 'M', get, &a, 1, &items[i], 0);
        }
        if (FAILED(hr)) { for (LONG j = 0; j < i; j++) VariantClear(&items[j]); free(items); return hr; }
    }
    AEnum *e = enum_new(items, (ULONG)n, 0);
    for (LONG i = 0; i < n; i++) VariantClear(&items[i]);
    free(items);
    *out = (IUnknown *)e;
    return S_OK;
}

static const char *ret_type(const char *types)
{
    const char *r = strstr(types, "r");
    while (r && r != types && r[-1] != ',') r = strstr(r + 1, "r");
    return r ? r + 1 : 0;
}

/* the return value of a member into its out parameter, as its type is */
static HRESULT store_ret(VARIANT *res, const char *rt, void *ret)
{
    if (!rt || !ret) return S_OK;
    const char *c = rt[0] == 'p' ? rt + 1 : rt;
    VARIANT x;
    VariantInit(&x);
    switch (c[0]) {
    case 'V': VariantInit((VARIANT *)ret); return VariantCopy((VARIANT *)ret, res);
    case 'O': case 'U':
        if (V_VT(res) == VT_DISPATCH || V_VT(res) == VT_UNKNOWN) {
            *(IUnknown **)ret = V_UNKNOWN(res);
            if (V_UNKNOWN(res)) IUnknown_AddRef(V_UNKNOWN(res));
        } else *(IUnknown **)ret = 0;
        return S_OK;
    case 'S':
        if (FAILED(VariantChangeType(&x, res, 0, VT_BSTR))) { *(BSTR *)ret = SysAllocString(L""); return S_OK; }
        *(BSTR *)ret = V_BSTR(&x);
        return S_OK;
    case 'L': if (SUCCEEDED(VariantChangeType(&x, res, 0, VT_I4))) *(LONG *)ret = V_I4(&x); else *(LONG *)ret = 0; return S_OK;
    case 'I': if (SUCCEEDED(VariantChangeType(&x, res, 0, VT_I2))) *(SHORT *)ret = V_I2(&x); else *(SHORT *)ret = 0; return S_OK;
    case 'B': if (SUCCEEDED(VariantChangeType(&x, res, 0, VT_BOOL))) *(VARIANT_BOOL *)ret = V_BOOL(&x); else *(VARIANT_BOOL *)ret = 0; return S_OK;
    case 'D': if (SUCCEEDED(VariantChangeType(&x, res, 0, VT_R8))) *(DOUBLE *)ret = V_R8(&x); else *(DOUBLE *)ret = 0; return S_OK;
    case 'F': if (SUCCEEDED(VariantChangeType(&x, res, 0, VT_R4))) *(FLOAT *)ret = V_R4(&x); else *(FLOAT *)ret = 0; return S_OK;
    default: return S_OK;
    }
}

/* the parameters of a member (its return value not counted) */
static int nparams(const char *types)
{
    int n = 0;
    for (const char *p = types; p && *p; ) {
        if (*p != 'r') n++;
        p = strchr(p, ',');
        if (p) p++;
    }
    return n;
}

static char kind_of(char inv) { return inv == 'g' ? 'G' : inv == 'l' ? 'L' : inv == 's' ? 'S' : 'M'; }

/* a late-bound call: VB6's VBIDE takes it through its type library, which changes each ByVal argument to the type of
   its parameter first, in the caller's locale - Member.HelpContextID = "7" is 7, = True is -1, = "abc" is a type
   mismatch (error 13) and nothing changes (VB6 oracle DEV-ADDINS orau; the early-bound slots get them typed already).
   The changed ones are marked in owned (to be cleared after the call); -1: a type mismatch */
static int coerce_args(const AMember *m, VARIANT *args, int n, LCID lcid, unsigned char *owned)
{
    const char *p = m->types;
    int i = 0;
    while (i < n && i < 16 && p && *p) {
        size_t l = strcspn(p, ",");
        char c0 = p[0] == 'o' ? p[1] : p[0];
        int ret = p[0] == 'r';
        p = p[l] ? p + l + 1 : p + l;
        if (ret) continue;
        VARIANT *a = &args[i++];
        VARTYPE vt = c0 == 'S' ? VT_BSTR : c0 == 'L' ? VT_I4 : c0 == 'I' ? VT_I2 : c0 == 'B' ? VT_BOOL :
                     c0 == 'D' ? VT_R8 : c0 == 'F' ? VT_R4 : 0;     /* ('p': ByRef, 'V', 'O' objects: as they are) */
        if (!vt || V_VT(a) == vt || (V_VT(a) == VT_ERROR && V_ERROR(a) == DISP_E_PARAMNOTFOUND)) continue;
        if (V_VT(a) == (VT_BYREF | VT_BSTR) && vt == VT_BSTR && V_BSTRREF(a) && !*V_BSTRREF(a)) continue;  /* (NULL) */
        VARIANT x;
        VariantInit(&x);
        if (FAILED(VariantChangeTypeEx(&x, a, lcid ? lcid : LOCALE_USER_DEFAULT, 0, vt))) {
            for (int j = 0; j < i - 1; j++) if (owned[j]) { VariantClear(&args[j]); owned[j] = 0; }
            return -1;
        }
        *a = x;
        owned[i - 1] = 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- Windows.CreateToolWindow
 * the add-in's user document (an ActiveX document of the DLL, its ProgID) in a window of this helper, activated as VB6's
 * tool windows activate it: a DocObject site (IOleClientSite, IOleDocumentSite: ActivateMe -> the view in place,
 * IOleInPlaceSite, a frame); the IDE makes that window the child of a dockable window of its own and gives the Window
 * object; the add-in gets the user document itself in DocObj (its own object: its members are called directly) */
typedef struct TW {
    const void *cs, *ds, *ips, *ipf;            /* IOleClientSite, IOleDocumentSite, IOleInPlaceSite, IOleInPlaceFrame */
    LONG ref;
    HWND hwnd;
    IOleObject *obj;
    IOleDocumentView *view;
    IOleInPlaceActiveObject *active;
} TW;
#define TW_OF(p, f) ((TW *)((char *)(p) - offsetof(TW, f)))
static const void *CS_VT[9], *DS_VT[4], *IPS_VT[15], *IPF_VT[15];

static void tw_resize(TW *t)
{
    RECT rc;
    GetClientRect(t->hwnd, &rc);
    if (t->view) IOleDocumentView_SetRect(t->view, &rc);
    else if (t->obj) {
        IOleInPlaceObject *ip = 0;
        if (SUCCEEDED(IOleObject_QueryInterface(t->obj, &IID_IOleInPlaceObject, (void **)&ip)) && ip) {
            IOleInPlaceObject_SetObjectRects(ip, &rc, &rc);
            IOleInPlaceObject_Release(ip);
        }
    }
}

static LRESULT CALLBACK tw_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    TW *t = (TW *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (msg == WM_SIZE && t) { tw_resize(t); return 0; }
    if (msg == WM_SETFOCUS && t && t->view) { IOleDocumentView_UIActivate(t->view, TRUE); return 0; }
    return DefWindowProcW(h, msg, wp, lp);
}

static HRESULT tw_qi(TW *t, REFIID riid, void **ppv)
{
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IOleClientSite)) *ppv = &t->cs;
    else if (IsEqualIID(riid, &IID_IOleDocumentSite)) *ppv = &t->ds;
    else if (IsEqualIID(riid, &IID_IOleInPlaceSite) || IsEqualIID(riid, &IID_IOleWindow)) *ppv = &t->ips;
    else if (IsEqualIID(riid, &IID_IOleInPlaceFrame) || IsEqualIID(riid, &IID_IOleInPlaceUIWindow)) *ppv = &t->ipf;
    else { *ppv = 0; return E_NOINTERFACE; }
    InterlockedIncrement(&t->ref);
    return S_OK;
}
static ULONG tw_release(TW *t)
{
    LONG r = InterlockedDecrement(&t->ref);
    return (ULONG)(r > 0 ? r : 0);              /* (the site lives as long as the helper: its window may outlive refs) */
}
#define TW_IUNK(pre, f) \
    static HRESULT STDMETHODCALLTYPE pre##_qi(void *p, REFIID r, void **v) { return tw_qi(TW_OF(p, f), r, v); } \
    static ULONG STDMETHODCALLTYPE pre##_addref(void *p) { return (ULONG)InterlockedIncrement(&TW_OF(p, f)->ref); } \
    static ULONG STDMETHODCALLTYPE pre##_release(void *p) { return tw_release(TW_OF(p, f)); }
TW_IUNK(cs, cs)
TW_IUNK(ds, ds)
TW_IUNK(ips, ips)
TW_IUNK(ipf, ipf)

/* IOleClientSite */
static HRESULT STDMETHODCALLTYPE cs_save(void *p) { (void)p; return S_OK; }
static HRESULT STDMETHODCALLTYPE cs_moniker(void *p, DWORD a, DWORD w, IMoniker **m) { (void)p; (void)a; (void)w; *m = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cs_container(void *p, IOleContainer **c) { (void)p; *c = 0; return E_NOINTERFACE; }
static HRESULT STDMETHODCALLTYPE cs_show(void *p) { (void)p; return S_OK; }
static HRESULT STDMETHODCALLTYPE cs_onshow(void *p, BOOL f) { (void)p; (void)f; return S_OK; }
static HRESULT STDMETHODCALLTYPE cs_layout(void *p) { (void)p; return E_NOTIMPL; }
static const void *CS_VT[9] = {(void *)cs_qi, (void *)cs_addref, (void *)cs_release, (void *)cs_save, (void *)cs_moniker,
                               (void *)cs_container, (void *)cs_show, (void *)cs_onshow, (void *)cs_layout};

/* IOleDocumentSite: the document asks to be activated - its view in place, shown */
static HRESULT STDMETHODCALLTYPE ds_activateme(void *p, IOleDocumentView *view)
{
    TW *t = TW_OF(p, ds);
    if (view) {
        IOleDocumentView_AddRef(view);
        IOleDocumentView_SetInPlaceSite(view, (IOleInPlaceSite *)&t->ips);
    } else {
        IOleDocument *doc = 0;
        if (FAILED(IOleObject_QueryInterface(t->obj, &IID_IOleDocument, (void **)&doc)) || !doc) return E_FAIL;
        HRESULT hr = IOleDocument_CreateView(doc, (IOleInPlaceSite *)&t->ips, 0, 0, &view);
        IOleDocument_Release(doc);
        if (FAILED(hr) || !view) return hr;
    }
    if (t->view) IOleDocumentView_Release(t->view);
    t->view = view;
    IOleDocumentView_UIActivate(view, TRUE);
    tw_resize(t);
    IOleDocumentView_Show(view, TRUE);
    trace("tool window: document view active");
    return S_OK;
}
static const void *DS_VT[4] = {(void *)ds_qi, (void *)ds_addref, (void *)ds_release, (void *)ds_activateme};

/* IOleInPlaceSite */
static HRESULT STDMETHODCALLTYPE ips_getwindow(void *p, HWND *h) { *h = TW_OF(p, ips)->hwnd; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_ctxhelp(void *p, BOOL f) { (void)p; (void)f; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ips_can(void *p) { (void)p; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_onactivate(void *p) { (void)p; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_onuiactivate(void *p) { (void)p; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_context(void *p, IOleInPlaceFrame **fr, IOleInPlaceUIWindow **doc, LPRECT pos,
                                             LPRECT clip, LPOLEINPLACEFRAMEINFO fi)
{
    TW *t = TW_OF(p, ips);
    *fr = (IOleInPlaceFrame *)&t->ipf;
    InterlockedIncrement(&t->ref);
    *doc = 0;
    GetClientRect(t->hwnd, pos);
    *clip = *pos;
    if (fi) { fi->fMDIApp = FALSE; fi->hwndFrame = t->hwnd; fi->haccel = 0; fi->cAccelEntries = 0; }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ips_scroll(void *p, SIZE s) { (void)p; (void)s; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ips_onuideactivate(void *p, BOOL f) { (void)p; (void)f; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_ondeactivate(void *p) { (void)p; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_discard(void *p) { (void)p; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ips_deactundo(void *p) { (void)p; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ips_posrect(void *p, LPCRECT r) { (void)p; (void)r; return S_OK; }
static const void *IPS_VT[15] = {(void *)ips_qi, (void *)ips_addref, (void *)ips_release, (void *)ips_getwindow,
                                 (void *)ips_ctxhelp, (void *)ips_can, (void *)ips_onactivate, (void *)ips_onuiactivate,
                                 (void *)ips_context, (void *)ips_scroll, (void *)ips_onuideactivate,
                                 (void *)ips_ondeactivate, (void *)ips_discard, (void *)ips_deactundo, (void *)ips_posrect};

/* IOleInPlaceFrame (no menus, toolbars or status bar of the document here) */
static HRESULT STDMETHODCALLTYPE ipf_getwindow(void *p, HWND *h) { *h = TW_OF(p, ipf)->hwnd; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipf_ctxhelp(void *p, BOOL f) { (void)p; (void)f; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ipf_getborder(void *p, LPRECT r) { (void)p; (void)r; return INPLACE_E_NOTOOLSPACE; }
static HRESULT STDMETHODCALLTYPE ipf_reqborder(void *p, LPCBORDERWIDTHS b) { (void)p; (void)b; return INPLACE_E_NOTOOLSPACE; }
static HRESULT STDMETHODCALLTYPE ipf_setborder(void *p, LPCBORDERWIDTHS b) { (void)p; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipf_setactive(void *p, IOleInPlaceActiveObject *a, LPCOLESTR n)
{
    TW *t = TW_OF(p, ipf);
    (void)n;
    if (a) IOleInPlaceActiveObject_AddRef(a);
    if (t->active) IOleInPlaceActiveObject_Release(t->active);
    t->active = a;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ipf_insertmenus(void *p, HMENU m, LPOLEMENUGROUPWIDTHS w) { (void)p; (void)m; (void)w; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipf_setmenu(void *p, HMENU m, HOLEMENU h, HWND w) { (void)p; (void)m; (void)h; (void)w; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipf_removemenus(void *p, HMENU m) { (void)p; (void)m; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipf_status(void *p, LPCOLESTR s) { (void)p; (void)s; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipf_modeless(void *p, BOOL f) { (void)p; (void)f; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipf_accel(void *p, LPMSG m, WORD id) { (void)p; (void)m; (void)id; return S_FALSE; }
static const void *IPF_VT[15] = {(void *)ipf_qi, (void *)ipf_addref, (void *)ipf_release, (void *)ipf_getwindow,
                                 (void *)ipf_ctxhelp, (void *)ipf_getborder, (void *)ipf_reqborder, (void *)ipf_setborder,
                                 (void *)ipf_setactive, (void *)ipf_insertmenus, (void *)ipf_setmenu,
                                 (void *)ipf_removemenus, (void *)ipf_status, (void *)ipf_modeless, (void *)ipf_accel};

static BOOL CALLBACK tw_trace(HWND h, LPARAM lp)
{
    char cls[64];
    RECT r;
    GetClassNameA(h, cls, 64);
    GetWindowRect(h, &r);
    trace("  child %p %s style %08lX visible %d %ldx%ld", (void *)h, cls, (unsigned long)GetWindowLongA(h, GWL_STYLE),
          IsWindowVisible(h), r.right - r.left, r.bottom - r.top);
    (void)lp;
    return TRUE;
}

/* the keys of a tool window's document first (Tab, its accelerators) */
static TW *g_tws[16];
static BOOL tw_pretranslate(MSG *m)
{
    for (int i = 0; i < 16; i++) {
        TW *t = g_tws[i];
        if (t && t->active && (m->hwnd == t->hwnd || IsChild(t->hwnd, m->hwnd)) && m->message >= WM_KEYFIRST &&
            m->message <= WM_KEYLAST)
            return IOleInPlaceActiveObject_TranslateAccelerator(t->active, m) == S_OK;
    }
    return FALSE;
}

static HRESULT create_toolwindow(AObj *o, const AMember *m, VARIANT *v, int n, void *ret)
{
    static int registered;
    if (!registered) {
        registered = 1;
        WNDCLASSW wc;
        memset(&wc, 0, sizeof wc);
        wc.lpfnWndProc = tw_proc;
        wc.hInstance = GetModuleHandleW(0);
        wc.hCursor = LoadCursor(0, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"LbAddinToolWindow";
        RegisterClassW(&wc);
    }
    BSTR progid = V_VT(&v[1]) == VT_BSTR ? V_BSTR(&v[1]) : 0, caption = V_VT(&v[2]) == VT_BSTR ? V_BSTR(&v[2]) : 0;
    LONG pw = 0, ph = 0;
    CLSID clsid;
    HRESULT hr = progid ? CLSIDFromProgID(progid, &clsid) : E_INVALIDARG;
    TW *t = (TW *)calloc(1, sizeof *t);
    t->cs = CS_VT; t->ds = DS_VT; t->ips = IPS_VT; t->ipf = IPF_VT;
    t->ref = 1;
    t->hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, L"LbAddinToolWindow", caption ? caption : L"",
                              WS_POPUP | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 320, 400, 0, 0, GetModuleHandleW(0), 0);
    SetWindowLongPtrW(t->hwnd, GWLP_USERDATA, (LONG_PTR)t);
    if (SUCCEEDED(hr)) hr = CoCreateInstance(&clsid, 0, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, &IID_IOleObject, (void **)&t->obj);
    if (SUCCEEDED(hr)) {
        IOleObject_SetClientSite(t->obj, (IOleClientSite *)&t->cs);
        IPersistStreamInit *ps = 0;          /* (a new document: InitNew) */
        if (SUCCEEDED(IOleObject_QueryInterface(t->obj, &IID_IPersistStreamInit, (void **)&ps)) && ps) {
            IPersistStreamInit_InitNew(ps);
            IPersistStreamInit_Release(ps);
        }
        /* the document's own size in pixels, before it is put in the window (the IDE makes the tool window that size
         * the first time, as VB6: 256 x 234 for a document of 240 x 200 - Phase 63b) */
        SIZEL ext = {0, 0};
        if (SUCCEEDED(IOleObject_GetExtent(t->obj, DVASPECT_CONTENT, &ext)) && ext.cx > 0 && ext.cy > 0) {
            HDC dc = GetDC(0);
            pw = MulDiv(ext.cx, GetDeviceCaps(dc, LOGPIXELSX), 2540);
            ph = MulDiv(ext.cy, GetDeviceCaps(dc, LOGPIXELSY), 2540);
            ReleaseDC(0, dc);
        }
        RECT rc;
        GetClientRect(t->hwnd, &rc);
        hr = IOleObject_DoVerb(t->obj, OLEIVERB_SHOW, 0, (IOleClientSite *)&t->cs, 0, t->hwnd, &rc);
        if (FAILED(hr)) hr = IOleObject_DoVerb(t->obj, OLEIVERB_INPLACEACTIVATE, 0, (IOleClientSite *)&t->cs, 0, t->hwnd, &rc);
    }
    trace("CreateToolWindow %p hr 0x%08lX view %p", (void *)t->hwnd, (unsigned long)hr, (void *)t->view);
    if (g_log && t->hwnd) EnumChildWindows(t->hwnd, tw_trace, 0);
    if (FAILED(hr)) {
        if (t->obj) { IOleObject_Close(t->obj, OLECLOSE_NOSAVE); IOleObject_Release(t->obj); }
        if (t->hwnd) DestroyWindow(t->hwnd);
        free(t);
        set_errinfo("The user document could not be made", 0);
        return hr_of(429);
    }
    for (int i = 0; i < 16; i++) if (!g_tws[i]) { g_tws[i] = t; break; }
    VARIANT a[8];
    for (int i = 0; i < 4 && i < n; i++) a[i] = v[i];
    V_VT(&a[4]) = VT_DISPATCH; V_DISPATCH(&a[4]) = 0;           /* (DocObj: given back here) */
    V_VT(&a[5]) = VT_I4; V_I4(&a[5]) = (LONG)(LONG_PTR)t->hwnd;   /* (window handles are 32-bit values) */
    V_VT(&a[6]) = VT_I4; V_I4(&a[6]) = pw;
    V_VT(&a[7]) = VT_I4; V_I4(&a[7]) = ph;
    trace("tool window document %ldx%ld px", (long)pw, (long)ph);
    VARIANT res;
    hr = call_ide(o, 'M', m->name, a, 8, &res, iface_named("Window"));
    if (FAILED(hr)) return hr;
    IDispatch *d = 0;
    IOleObject_QueryInterface(t->obj, &IID_IDispatch, (void **)&d);
    if (n > 4 && V_VT(&v[4]) == (VT_BYREF | VT_DISPATCH) && v[4].ppdispVal) {
        if (*v[4].ppdispVal) IDispatch_Release(*v[4].ppdispVal);
        *v[4].ppdispVal = d;
    } else if (n > 4 && V_VT(&v[4]) == (VT_BYREF | VT_VARIANT) && v[4].pvarVal) {     /* (late bound) */
        VariantClear(v[4].pvarVal);
        V_VT(v[4].pvarVal) = VT_DISPATCH;
        V_DISPATCH(v[4].pvarVal) = d;
    } else if (d) IDispatch_Release(d);
    hr = store_ret(&res, "pO:Window", ret);
    VariantClear(&res);
    return hr;
}

/* AddIn.Object: the object an add-in gives its AddIn, for the other add-ins (VB6 oracle DEV-63b ora63e / ora63f: one
 * add-in sees the object of the other - VBE.Addins("X").Object -, uses it late bound, Is gives True; Nothing before it is
 * set). Kept here by the add-in's ProgID: every add-in of the process sees it (a shared helper has them all, as VB6's
 * process; an add-in of the other bitness, in the other helper, does not). It goes with the add-in that set it. */
typedef struct { char progid[256]; IDispatch *obj; Conn *owner; } AddInObj;
#define MAXAOBJ 64
static AddInObj g_aobj[MAXAOBJ];
static HRESULT addin_object(struct AObj *o, const AMember *m, VARIANT *v, int n, void *ret)
{
    VARIANT pid;
    char key[256] = "";
    if (SUCCEEDED(call_ide(o, 'G', "ProgId", 0, 0, &pid, 0)) && V_VT(&pid) == VT_BSTR) {
        char *u = utf8_of(V_BSTR(&pid), -1);
        snprintf(key, sizeof key, "%s", u);
        free(u);
    }
    VariantClear(&pid);
    if (!key[0]) snprintf(key, sizeof key, "#%p:%ld", (void *)o->c, o->id);
    int k = 0;
    while (k < MAXAOBJ && !(g_aobj[k].progid[0] && !_stricmp(g_aobj[k].progid, key))) k++;
    if (m->inv == 'g') {
        IDispatch *d = k < MAXAOBJ ? g_aobj[k].obj : 0;
        if (d) IDispatch_AddRef(d);
        if (ret) *(IDispatch **)ret = d;
        return S_OK;
    }
    if (k == MAXAOBJ) for (k = 0; k < MAXAOBJ && g_aobj[k].progid[0]; k++) ;
    if (k == MAXAOBJ) { set_errinfo("Too many add-in objects", 0); return hr_of(7); }
    IDispatch *nu = n > 0 && (V_VT(&v[0]) == VT_DISPATCH || V_VT(&v[0]) == VT_UNKNOWN) ? V_DISPATCH(&v[0]) : 0;
    if (nu) IDispatch_AddRef(nu);
    if (g_aobj[k].obj) IDispatch_Release(g_aobj[k].obj);
    snprintf(g_aobj[k].progid, sizeof g_aobj[k].progid, "%s", key);
    g_aobj[k].obj = nu;
    g_aobj[k].owner = o->c;
    if (!nu) g_aobj[k].progid[0] = 0;
    return S_OK;
}

/* VB4's ConnectEvents (a MenuLine, the ProjectTemplate, the FileControl): the add-in's object is kept here as a sink whose
 * methods are called by name (AfterClick ...); the cookie is its place */
static int vb4_events_object(AObj *o)
{
    return o->ifc == &I_U_MenuLine || o->ifc == &I_U_ProjectTemplate || o->ifc == &I_U_FileControl;
}
static HRESULT vb4_connect_events(AObj *o, VARIANT *v, int n, LONG *cookie)
{
    VARIANT x;
    VariantInit(&x);
    if (n < 1 || FAILED(VariantCopyInd(&x, &v[0])) || (V_VT(&x) != VT_DISPATCH && V_VT(&x) != VT_UNKNOWN) || !V_UNKNOWN(&x)) {
        VariantClear(&x);
        set_errinfo("Invalid procedure call or argument", 0);
        return hr_of(5);
    }
    IDispatch *d = 0;
    HRESULT hr = IUnknown_QueryInterface(V_UNKNOWN(&x), &IID_IDispatch, (void **)&d);
    VariantClear(&x);
    if (FAILED(hr) || !d) { set_errinfo("Object required", 0); return hr_of(424); }
    for (int i = 0; i < MAXSINKS; i++)
        if (!o->sink[i]) {
            o->sink[i] = d;
            o->byname[i] = 1;
            if (cookie) *cookie = (LONG)((o->id << 4) | (i + 1));
            /* kept while connected (Phase 63c): VB6's FileControl / MenuLine stay when the add-in lets go of the
               object it connected (gApp.FileControl.ConnectEvents Me) - the IDE's events still find the sink */
            InterlockedIncrement(&o->ref);
            return S_OK;
        }
    IDispatch_Release(d);
    set_errinfo("Too many connections", 0);
    return hr_of(7);
}
static HRESULT vb4_disconnect_events(AObj *o, VARIANT *v, int n)
{
    VARIANT x;
    VariantInit(&x);
    if (n < 1 || FAILED(VariantChangeType(&x, &v[0], 0, VT_I4))) { set_errinfo("Invalid procedure call or argument", 0); return hr_of(5); }
    int i = (int)(V_I4(&x) & 15) - 1;
    if (i < 0 || i >= MAXSINKS || !o->sink[i]) { set_errinfo("Invalid procedure call or argument", 0); return hr_of(5); }
    IDispatch *d = o->sink[i];
    o->sink[i] = 0;
    o->byname[i] = 0;
    IDispatch_Release(d);
    obj_release(o);                             /* (the reference ConnectEvents kept) */
    return S_OK;
}

/* CommandBarButton.PasteFace / CopyFace as Office does them in VB6's process (Phase 63b, VB6 oracle DEV-63b ora63h).
 * PasteFace: the clipboard's bitmap (CF_BITMAP first: an add-in that sets it without emptying the clipboard leaves the
 * DIB the system made of the one before - VB6's T-SQL Debugger does) read as a 32-bit DIB and given to the IDE as the
 * bytes of a .bmp, in hex; nothing there: Office's error (E_FAIL). CopyFace: the IDE gives the face (.bmp in hex, "" for
 * a command without one) and it goes onto the clipboard as a bitmap of the screen's format - a blank face is filled with
 * COLOR_BTNFACE, as Office's (VB6's Wizard Manager takes that bitmap, draws its icon into it and pastes it back). */
static char *hex_of(const BYTE *p, size_t n)
{
    char *hex = (char *)malloc(n * 2 + 1), *q = hex;
    for (size_t i = 0; i < n; i++, q += 2) sprintf(q, "%02x", p[i]);
    *q = 0;
    return hex;
}

/* a bitmap as the bytes of a 32-bit .bmp (bottom-up, BI_RGB) */
static char *bmp_hex_of_bitmap(HBITMAP hb)
{
    BITMAP bm;
    if (!hb || !GetObjectA(hb, sizeof bm, &bm) || bm.bmWidth <= 0 || bm.bmHeight <= 0) return 0;
    BITMAPINFOHEADER bi;
    memset(&bi, 0, sizeof bi);
    bi.biSize = sizeof bi;
    bi.biWidth = bm.bmWidth;
    bi.biHeight = bm.bmHeight;
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;
    DWORD size = (DWORD)bm.bmWidth * 4 * (DWORD)bm.bmHeight;
    BYTE *buf = (BYTE *)calloc(1, 14 + sizeof bi + size);
    HDC dc = GetDC(0);
    int got = GetDIBits(dc, hb, 0, (UINT)bm.bmHeight, buf + 14 + sizeof bi, (BITMAPINFO *)&bi, DIB_RGB_COLORS);
    ReleaseDC(0, dc);
    char *hex = 0;
    if (got > 0) {
        DWORD total = (DWORD)(14 + sizeof bi + size), off = (DWORD)(14 + sizeof bi);
        buf[0] = 'B'; buf[1] = 'M';
        memcpy(buf + 2, &total, 4);
        memcpy(buf + 10, &off, 4);
        bi.biSizeImage = size;
        memcpy(buf + 14, &bi, sizeof bi);
        hex = hex_of(buf, total);
    }
    free(buf);
    return hex;
}

static HRESULT face_failed(const char *member)
{
    char t[96];
    snprintf(t, sizeof t, "Method '%s' of object '_CommandBarButton' failed", member);
    set_errinfo(t, 0);
    return E_FAIL;
}

static HRESULT paste_face(struct AObj *o, const AMember *m)
{
    char *hex = 0;
    if (OpenClipboard(0)) {
        if (g_log)
            for (UINT f = EnumClipboardFormats(0); f; f = EnumClipboardFormats(f)) trace("  clipboard format %u", f);
        HBITMAP hb = (HBITMAP)GetClipboardData(CF_BITMAP);
        if (hb) {
            BITMAP bm;
            if (g_log && GetObjectA(hb, sizeof bm, &bm)) trace("  CF_BITMAP %ldx%ld %d bpp", bm.bmWidth, bm.bmHeight, bm.bmBitsPixel);
            hex = bmp_hex_of_bitmap(hb);
        }
        if (!hex) {                             /* (no bitmap: a DIB only) */
            HANDLE h = GetClipboardData(CF_DIB);
            const BYTE *p = h ? (const BYTE *)GlobalLock(h) : 0;
            if (p) {
                SIZE_T n = GlobalSize(h);
                const BITMAPINFOHEADER *bi = (const BITMAPINFOHEADER *)p;
                DWORD colors = bi->biClrUsed ? bi->biClrUsed : (bi->biBitCount <= 8 ? 1u << bi->biBitCount : 0);
                DWORD off = 14 + bi->biSize + colors * 4 + (bi->biCompression == BI_BITFIELDS ? 12 : 0);
                BYTE *buf = (BYTE *)malloc(14 + n);
                DWORD total = (DWORD)(14 + n);
                memset(buf, 0, 14);
                buf[0] = 'B'; buf[1] = 'M';
                memcpy(buf + 2, &total, 4);
                memcpy(buf + 10, &off, 4);
                memcpy(buf + 14, p, n);
                hex = hex_of(buf, total);
                free(buf);
                GlobalUnlock(h);
            }
        }
        CloseClipboard();
    }
    if (!hex) return face_failed("PasteFace");
    VARIANT a, res;
    V_VT(&a) = VT_BSTR;
    V_BSTR(&a) = bstr_of(hex);
    free(hex);
    HRESULT hr = call_ide(o, 'M', m->name, &a, 1, &res, 0);
    SysFreeString(V_BSTR(&a));
    VariantClear(&res);
    return hr;
}

static HRESULT copy_face(struct AObj *o, const AMember *m)
{
    VARIANT res;
    HRESULT hr = call_ide(o, 'M', m->name, 0, 0, &res, 0);
    if (FAILED(hr)) return hr;
    HBITMAP hb = 0;
    HDC dc = GetDC(0);
    if (V_VT(&res) == VT_BSTR && SysStringLen(V_BSTR(&res)) > 2 * 54) {
        char *s = utf8_of(V_BSTR(&res), -1);
        size_t n = strlen(s) / 2;
        BYTE *b = (BYTE *)malloc(n);
        for (size_t i = 0; i < n; i++) { unsigned v = 0; sscanf(s + 2 * i, "%2x", &v); b[i] = (BYTE)v; }
        DWORD off;
        memcpy(&off, b + 10, 4);
        const BITMAPINFOHEADER *bi = (const BITMAPINFOHEADER *)(b + 14);
        if (b[0] == 'B' && b[1] == 'M' && off < n)
            hb = CreateDIBitmap(dc, bi, CBM_INIT, b + off, (const BITMAPINFO *)bi, DIB_RGB_COLORS);
        free(b);
        free(s);
    }
    if (!hb) {                                  /* (a command without a picture: a blank face, COLOR_BTNFACE) */
        hb = CreateCompatibleBitmap(dc, 16, 16);
        HDC mdc = CreateCompatibleDC(dc);
        HGDIOBJ old = SelectObject(mdc, hb);
        RECT rc = {0, 0, 16, 16};
        FillRect(mdc, &rc, GetSysColorBrush(COLOR_BTNFACE));
        SelectObject(mdc, old);
        DeleteDC(mdc);
    }
    ReleaseDC(0, dc);
    VariantClear(&res);
    if (!OpenClipboard(0)) { DeleteObject(hb); return face_failed("CopyFace"); }
    EmptyClipboard();
    if (!SetClipboardData(CF_BITMAP, hb)) DeleteObject(hb);   /* (the clipboard owns it now) */
    CloseClipboard();
    trace("  CopyFace: a bitmap on the clipboard");
    return S_OK;
}

/* a slot of an interface (lbaddinhost_tab.inc's thunks) */
static HRESULT ah_call(void *t, const AMember *m, VARIANT *v, int n, void *ret)
{
    AObj *o = (AObj *)t;
    if (!strcmp(m->name, "_NewEnum")) return ret ? make_enum(o, (IUnknown **)ret) : E_POINTER;
    if (!strcmp(m->name, "CreateToolWindow") && n >= 5) return create_toolwindow(o, m, v, n, ret);
    if (!strcmp(m->name, "Object") && o->ifc == &I_AddIn) return addin_object(o, m, v, n, ret);
    if (!strcmp(m->name, "PasteFace") && n == 0) return paste_face(o, m);
    if (!strcmp(m->name, "CopyFace") && n == 0) return copy_face(o, m);
    if (!strcmp(m->name, "ConnectEvents") && vb4_events_object(o)) return vb4_connect_events(o, v, n, (LONG *)ret);
    if (!strcmp(m->name, "DisconnectEvents") && vb4_events_object(o)) return vb4_disconnect_events(o, v, n);
    const char *rt = ret_type(m->types);
    const AIface *decl = rt && !strncmp(rt, "pO:", 3) && rt[3] ? iface_named(rt + 3) : 0;
    VARIANT res;
    HRESULT hr = call_ide(o, kind_of(m->inv), m->name, v, n, &res, decl);
    if (SUCCEEDED(hr) && ret) hr = store_ret(&res, rt, ret);
    VariantClear(&res);
    return hr;
}

/* ---------------------------------------------------------------- IDispatch (late binding: Dim o As Object) */
#define DYNID 0x7F000000
static char **g_names; static int g_nnames;     /* names not in the interface: DYNID + index, by name to the IDE */

static const AMember *member_by_name(const AIface *a, const char *name)
{
    for (; a; a = a->base) for (int i = 0; i < a->n; i++) if (!_stricmp(a->m[i].name, name)) return &a->m[i];
    return 0;
}
static const AMember *member_by_id(const AIface *a, DISPID id, char inv)
{
    const AMember *any = 0;
    for (; a; a = a->base)
        for (int i = 0; i < a->n; i++)
            if (a->m[i].memid == id) {
                if (!inv || a->m[i].inv == inv) return &a->m[i];
                if (!any) any = &a->m[i];
            }
    return any;
}

static HRESULT STDMETHODCALLTYPE ao_GetIDsOfNames(void *t, REFIID riid, LPOLESTR *names, UINT n, LCID lcid, DISPID *ids)
{
    (void)riid; (void)lcid;
    AObj *o = (AObj *)t;
    if (n == 0) return S_OK;
    char *s = utf8_of(names[0], -1);
    if (o->ifc == &I_Events2 && !_stricmp(s, "VBBuildEvents")) {
        /* (late bound VB6 does not know it: the dispatch type of its Events object is Events - 438, oracle ora63e) */
        free(s);
        ids[0] = DISPID_UNKNOWN;
        return DISP_E_UNKNOWNNAME;
    }
    const AMember *m = member_by_name(o->ifc, s);
    if (m) ids[0] = m->memid;
    else {
        int i = 0;
        while (i < g_nnames && _stricmp(g_names[i], s)) i++;
        if (i == g_nnames) { g_names = (char **)realloc(g_names, sizeof(char *) * (size_t)(g_nnames + 1)); g_names[g_nnames++] = _strdup(s); }
        ids[0] = DYNID + i;
    }
    free(s);
    for (UINT k = 1; k < n; k++) ids[k] = DISPID_UNKNOWN;
    return n > 1 ? DISP_E_UNKNOWNNAME : S_OK;
}

static HRESULT STDMETHODCALLTYPE ao_Invoke(void *t, DISPID id, REFIID riid, LCID lcid, WORD flags, DISPPARAMS *dp,
                                           VARIANT *res, EXCEPINFO *ei, UINT *argerr)
{
    (void)riid; (void)lcid; (void)argerr;
    AObj *o = (AObj *)t;
    char inv = flags & DISPATCH_PROPERTYPUTREF ? 's' : flags & DISPATCH_PROPERTYPUT ? 'l' :
               flags & DISPATCH_METHOD ? 0 : 'g';
    const char *name;
    char kind;
    const AMember *m = 0;
    if (id >= DYNID && id < DYNID + g_nnames) {
        name = g_names[id - DYNID];
        kind = inv == 's' ? 'S' : inv == 'l' ? 'L' : flags & DISPATCH_METHOD ? 'M' : 'G';
    } else {
        m = member_by_id(o->ifc, id, inv);
        if (!m && id == DISPID_NEWENUM) {
            IUnknown *u = 0;
            HRESULT hr = make_enum(o, &u);
            if (SUCCEEDED(hr) && res) { VariantInit(res); V_VT(res) = VT_UNKNOWN; V_UNKNOWN(res) = u; }
            else if (u) IUnknown_Release(u);
            return hr;
        }
        if (!m && id != DISPID_VALUE) return DISP_E_MEMBERNOTFOUND;
        name = m ? m->name : "";
        if (m && !strcmp(m->name, "Object") && o->ifc == &I_AddIn) {       /* (AddInInst.Object = Me, late bound) */
            UINT na0 = dp ? dp->cArgs : 0;
            VARIANT val;
            VariantInit(&val);
            if (inv == 'l' || inv == 's') {
                if (na0) VariantCopyInd(&val, &dp->rgvarg[0]);
                AMember mm = *m;
                mm.inv = 'l';
                HRESULT hr = addin_object(o, &mm, &val, na0 ? 1 : 0, 0);
                VariantClear(&val);
                return hr;
            }
            IDispatch *d = 0;
            AMember mm = *m;
            mm.inv = 'g';
            addin_object(o, &mm, 0, 0, &d);
            if (res) { VariantInit(res); V_VT(res) = VT_DISPATCH; V_DISPATCH(res) = d; }
            else if (d) IDispatch_Release(d);
            return S_OK;
        }
        if (m && !strcmp(m->name, "PasteFace") && (!dp || dp->cArgs == 0)) return paste_face(o, m);
        if (m && !strcmp(m->name, "CopyFace") && (!dp || dp->cArgs == 0)) return copy_face(o, m);
        if (m && vb4_events_object(o) && (!strcmp(m->name, "ConnectEvents") || !strcmp(m->name, "DisconnectEvents"))) {
            UINT na0 = dp ? dp->cArgs : 0;
            VARIANT a0[1];
            if (na0) a0[0] = dp->rgvarg[na0 - 1];
            LONG cookie = 0;
            HRESULT hr = !strcmp(m->name, "ConnectEvents") ? vb4_connect_events(o, a0, (int)na0, &cookie)
                                                           : vb4_disconnect_events(o, a0, (int)na0);
            if (SUCCEEDED(hr) && res && !strcmp(m->name, "ConnectEvents")) { VariantInit(res); V_VT(res) = VT_I4; V_I4(res) = cookie; }
            return hr;
        }
        if (m && !strcmp(m->name, "CreateToolWindow")) {
            UINT na0 = dp ? dp->cArgs : 0;
            VARIANT *a0 = (VARIANT *)calloc(na0 ? na0 : 1, sizeof(VARIANT));
            for (UINT i = 0; i < na0; i++) a0[i] = dp->rgvarg[na0 - 1 - i];
            IDispatch *w = 0;
            HRESULT hr = na0 >= 5 ? create_toolwindow(o, m, a0, (int)na0, &w) : DISP_E_BADPARAMCOUNT;
            free(a0);
            if (SUCCEEDED(hr) && res) { VariantInit(res); V_VT(res) = VT_DISPATCH; V_DISPATCH(res) = w; }
            else if (w) IDispatch_Release(w);
            return hr;
        }
        if (m && !strcmp(m->name, "_NewEnum")) {
            IUnknown *u = 0;
            HRESULT hr = make_enum(o, &u);
            if (SUCCEEDED(hr) && res) { VariantInit(res); V_VT(res) = VT_UNKNOWN; V_UNKNOWN(res) = u; }
            else if (u) IUnknown_Release(u);
            return hr;
        }
        kind = inv == 's' ? 'S' : inv == 'l' ? 'L' : m ? (m->inv == 'g' ? 'G' : 'M') : 'G';
    }
    /* the arguments in their order (rgvarg is reversed; a property's new value is the named DISPID_PROPERTYPUT) */
    UINT na = dp ? dp->cArgs : 0, nn = dp ? dp->cNamedArgs : 0;
    VARIANT *args = (VARIANT *)calloc(na ? na : 1, sizeof(VARIANT));
    UINT k = 0;
    int put = nn > 0 && dp->rgdispidNamedArgs[0] == DISPID_PROPERTYPUT;
    for (UINT i = na; i > (put ? 1u : 0u); i--) args[k++] = dp->rgvarg[i - 1];
    if (put) args[k++] = dp->rgvarg[0];
    const char *rt = m ? ret_type(m->types) : 0;
    const AIface *decl = rt && !strncmp(rt, "pO:", 3) && rt[3] ? iface_named(rt + 3) : 0;
    VARIANT r;
    HRESULT hr;
    int np = m ? nparams(m->types) : -1;
    unsigned char owned[16] = {0};
    if (m && coerce_args(m, args, (int)k < np ? (int)k : np, lcid, owned) < 0) {
        free(args);
        if (argerr) *argerr = 0;
        return DISP_E_TYPEMISMATCH;
    }
    if (m && (int)k > np && kind == 'G' && rt && rt[0] == 'p' && rt[1] == 'O') {
        /* o.VBProjects(1): arguments for a property that has none go to the default member (Item) of its object, as
         * VB6's late binding does (VB6 oracle DEV-63: o.VBProjects(1).VBComponents("Module1") ...) */
        VARIANT coll;
        hr = call_ide(o, kind, name, args, np, &coll, decl);
        if (SUCCEEDED(hr)) {
            AObj *c = V_VT(&coll) == VT_DISPATCH ? proxy_of(V_UNKNOWN(&coll)) : 0;
            if (c) hr = call_ide(c, 'G', "", args + np, (int)k - np, &r, 0);
            else { set_errinfo("Object required", 0); hr = hr_of(424); }
            VariantClear(&coll);
        }
    } else hr = call_ide(o, kind, name, args, (int)k, &r, decl);
    for (UINT i = 0; i < k && i < sizeof owned; i++) if (owned[i]) VariantClear(&args[i]);
    free(args);                                 /* (ByRef ones were written through their pointers) */
    if (FAILED(hr)) {
        if (ei) {
            long num; char *desc;
            err_text(hr, &num, &desc);
            memset(ei, 0, sizeof *ei);
            ei->scode = hr;
            ei->bstrSource = SysAllocString(L"LinBASIC Studio");
            ei->bstrDescription = bstr_of(desc);
            free(desc);
            return DISP_E_EXCEPTION;
        }
        return hr;
    }
    if (res) { VariantInit(res); *res = r; }
    else VariantClear(&r);
    return S_OK;
}

/* ---------------------------------------------------------------- the IDE calls the add-in */

typedef HRESULT (STDMETHODCALLTYPE *OnConnectionF)(void *, IDispatch *, LONG, IDispatch *, SAFEARRAY **);
typedef HRESULT (STDMETHODCALLTYPE *OnDisconnectionF)(void *, LONG, SAFEARRAY **);
typedef HRESULT (STDMETHODCALLTYPE *OnCustomF)(void *, SAFEARRAY **);

static void answer_hr(HRESULT hr)
{
    long num; char *desc;
    err_text(hr, &num, &desc);
    sbuf b = {0};
    char t[48];
    snprintf(t, sizeof t, "ER\t%ld\t", num);
    sb_s(&b, t);
    sb_text(&b, desc);
    sb_send(&b);
    free(desc);
}

/* X event <id> <name> <args>: the add-in's sinks of that object, by the DISPID of the event; the arguments after it */
static void fire_event(char **f, int nf)
{
    AObj *o = find_obj(atol(f[2]));
    const char *ev = f[3];
    int na = nf - 4;
    if (na < 0) na = 0;
    VARIANT *val = (VARIANT *)calloc((size_t)na + 1, sizeof(VARIANT));
    VARIANT *rg = (VARIANT *)calloc((size_t)na + 1, sizeof(VARIANT));
    const AMember *m = o && o->evif ? member_by_name(o->evif, ev) : 0;
    const char *ty = m ? m->types : "";
    for (int i = 0; i < na; i++) {
        /* the type of the i-th parameter of the event: its token of the types */
        const char *p = ty;
        for (int j = 0; j < i && p; j++) { p = strchr(p, ','); if (p) p++; }
        char tok[80] = "";
        if (p) { size_t l = strcspn(p, ","); if (l >= sizeof tok) l = sizeof tok - 1; memcpy(tok, p, l); tok[l] = 0; }
        const char *core = tok[0] == 'o' ? tok + 1 : tok;
        int byref = core[0] == 'p';
        if (byref) core++;
        const AIface *decl = !strncmp(core, "O:", 2) && core[2] ? iface_named(core + 2) : 0;
        value_of(f[4 + i], &val[i], decl);
        VARTYPE vt = core[0] == 'S' ? VT_BSTR : core[0] == 'L' ? VT_I4 : core[0] == 'I' ? VT_I2 : core[0] == 'B' ? VT_BOOL :
                     core[0] == 'D' ? VT_R8 : core[0] == 'F' ? VT_R4 : 0;
        if (vt && V_VT(&val[i]) != vt) VariantChangeType(&val[i], &val[i], 0, vt);
        VARIANT *a = &rg[na - 1 - i];
        if (byref && V_VT(&val[i]) != VT_EMPTY) { VariantInit(a); V_VT(a) = (VARTYPE)(V_VT(&val[i]) | VT_BYREF); a->byref = &val[i].lVal; }
        else *a = val[i];
    }
    for (int s = 0; o && s < MAXSINKS; s++) {
        if (!o->sink[s] || (!m && !o->byname[s])) continue;
        {
            IDispatch *d = o->sink[s];
            DISPID id = m ? m->memid : DISPID_UNKNOWN;
            if (o->byname[s]) {                 /* (VB4: its own method of that name) */
                BSTR w = bstr_of(ev);
                LPOLESTR nm = w;
                HRESULT h2 = IDispatch_GetIDsOfNames(d, &IID_NULL, &nm, 1, 0, &id);
                SysFreeString(w);
                if (FAILED(h2)) continue;
            }
            IDispatch_AddRef(d);
            DISPPARAMS dp = {rg, 0, (UINT)na, 0};
            EXCEPINFO ei;
            memset(&ei, 0, sizeof ei);
            IDispatch_Invoke(d, id, &IID_NULL, 0, DISPATCH_METHOD, &dp, 0, &ei, 0);
            SysFreeString(ei.bstrSource); SysFreeString(ei.bstrDescription); SysFreeString(ei.bstrHelpFile);
            IDispatch_Release(d);
        }
    }
    sbuf b = {0};
    sb_s(&b, "D");
    for (int i = 0; i < na; i++) { sb_s(&b, "\t"); sb_value(&b, &val[i]); }
    for (int i = 0; i < na; i++) VariantClear(&val[i]);
    free(val); free(rg);
    sb_send(&b);
}

static void handle_ide(char **f, int nf)
{
    const char *op = nf > 1 ? f[1] : "";
    if (!strcmp(op, "event") && nf > 3) { fire_event(f, nf); return; }
    if (!strcmp(op, "quit")) { g_quit = 1; return; }    /* (no answer: runtime/addin.c) */
    HRESULT hr = S_OK;
    if (!strcmp(op, "kind")) {                  /* (Phase 63b: ext2 | ext1 | vb4 | none) */
        sbuf b = {0};
        sb_s(&b, "D\ts:");
        sb_s(&b, g_ext ? (g_ext2 ? "ext2" : "ext1") : C->vb4 ? "vb4" : "none");
        sb_send(&b);
        return;
    }
    if (C->vb4 && !g_ext) {
        /* a VB4-style add-in (VB6 oracle DEV-63b ora63g: after "could not be loaded ... Remove it?" - No - VB6 calls its
         * ConnectAddIn with VBIDE.Application; DisconnectAddIn not even when VB6 closes): its methods by name */
        if (!strcmp(op, "connect4")) {
            VARIANT app;
            value_of(nf > 2 ? f[2] : "e", &app, iface_named("Application"));
            WCHAR *nm = L"ConnectAddIn";
            DISPID id;
            hr = IDispatch_GetIDsOfNames(C->vb4, &IID_NULL, &nm, 1, 0, &id);
            IDispatch *pd = V_VT(&app) == VT_DISPATCH ? V_DISPATCH(&app) : 0;
            VARIANT arg;                        /* (VBInst As Object: ByRef) */
            VariantInit(&arg);
            V_VT(&arg) = VT_BYREF | VT_DISPATCH;
            arg.ppdispVal = &pd;
            if (SUCCEEDED(hr)) {
                DISPPARAMS dp = {&arg, 0, 1, 0};
                EXCEPINFO ei;
                memset(&ei, 0, sizeof ei);
                hr = IDispatch_Invoke(C->vb4, id, &IID_NULL, 0, DISPATCH_METHOD, &dp, 0, &ei, 0);
                if (hr == DISP_E_EXCEPTION) { set_errinfo(ei.bstrDescription ? "Automation error" : "", 0); hr = ei.scode ? ei.scode : E_FAIL; }
                SysFreeString(ei.bstrSource); SysFreeString(ei.bstrDescription); SysFreeString(ei.bstrHelpFile);
            }
            VariantClear(&app);
        }
        if (FAILED(hr)) { answer_hr(hr); return; }
        sbuf b = {0};
        sb_s(&b, "D");
        sb_send(&b);
        return;
    }
    void **EXT_VT = g_ext ? *(void ***)g_ext : 0;      /* (the vtable of its IDTExtensibility2) */
    SAFEARRAY *custom = 0;                      /* (VB6 gives custom() without bounds: LBound -> error 9) */
    if (!g_ext) {
        char t[400];
        snprintf(t, sizeof t, "The add-in %s could not be created (0x%08lX)", g_progid, (unsigned long)g_create_hr);
        set_errinfo(t, 0);
        answer_hr(hr_of(429));
        return;
    }
    if (!strcmp(op, "connect")) {
        VARIANT app, mode, inst;
        value_of(nf > 2 ? f[2] : "e", &app, iface_named("VBE"));
        value_of(nf > 3 ? f[3] : "i:0", &mode, 0);
        value_of(nf > 4 ? f[4] : "e", &inst, iface_named("AddIn"));
        VariantChangeType(&mode, &mode, 0, VT_I4);
        hr = ((OnConnectionF)EXT_VT[7])(g_ext, V_VT(&app) == VT_DISPATCH ? V_DISPATCH(&app) : 0, V_I4(&mode),
                                       V_VT(&inst) == VT_DISPATCH ? V_DISPATCH(&inst) : 0, &custom);
        VariantClear(&app); VariantClear(&inst);
    } else if (!strcmp(op, "disconnect")) {
        VARIANT mode;
        value_of(nf > 2 ? f[2] : "i:1", &mode, 0);
        VariantChangeType(&mode, &mode, 0, VT_I4);
        hr = ((OnDisconnectionF)EXT_VT[8])(g_ext, V_VT(&mode) == VT_I4 ? V_I4(&mode) : 1, &custom);
    } else if (!strcmp(op, "update")) {
        hr = ((OnCustomF)EXT_VT[9])(g_ext, &custom);
    } else if (!strcmp(op, "startup")) {
        hr = ((OnCustomF)EXT_VT[10])(g_ext, &custom);
    } else if (!strcmp(op, "shutdown")) {
        if (g_ext2) hr = ((OnCustomF)EXT_VT[11])(g_ext, &custom);
    }
    if (custom) SafeArrayDestroy(custom);
    if (FAILED(hr)) { answer_hr(hr); return; }
    sbuf b = {0};
    sb_s(&b, "D");
    sb_send(&b);
}

/* ---------------------------------------------------------------- the component manager of the helper
 * A form of a VB6 DLL is shown modeless only when the host has a component manager (IMsoComponentManager, which VB6
 * finds through the thread's COM message filter: IServiceProvider::QueryService(SID_SMsoComponentManager)); without
 * one VB6 raises 406 "Non-modal forms cannot be displayed in this host application". This one keeps the components
 * that register (the DLL's runtime), gives them the messages first (FPreTranslateMessage: Tab, the accelerators of its
 * forms), their idle time, and runs the message loops they push (DoEvents, a modal form). Written from the published
 * description of the interface (its slots: QueryService, FDebugMessage, FRegisterComponent ... FGetActiveComponent). */
static const GUID IID_IMsoComponentManager_ = {0x000C0601, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
static const GUID SID_SMsoComponentManager_ = {0x000C060B, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
static const GUID IID_IServiceProvider_ = {0x6D5140C1, 0x7436, 0x11CE, {0x80, 0x34, 0x00, 0xAA, 0x00, 0x60, 0x09, 0xFA}};
static const GUID IID_IMessageFilter_ = {0x00000016, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
#define MSOLOOP_DOEVENTS 2
#define MSOLOOP_DOEVENTSMODAL ((ULONG)-2)
typedef struct { ULONG cbSize, uIdleTimeInterval, grfcrf, grfcadvf; } CRINFO;
typedef struct { void **comp; CRINFO info; ULONG_PTR id; } CMComp;
#define MAXCOMPS 16
static CMComp g_comps[MAXCOMPS];
static ULONG_PTR g_compid, g_active, g_tracking;
static ULONG g_cmstate;

/* the slots of IMsoComponent */
typedef BOOL (STDMETHODCALLTYPE *PreTranslateF)(void *, MSG *);
typedef void (STDMETHODCALLTYPE *OnEnterStateF)(void *, ULONG, BOOL);
typedef BOOL (STDMETHODCALLTYPE *DoIdleF)(void *, ULONG);
typedef BOOL (STDMETHODCALLTYPE *ContinueLoopF)(void *, ULONG, void *, MSG *);
#define COMP_VT(c) (*(void ***)(c))

static CMComp *comp_of(ULONG_PTR id)
{
    for (int i = 0; i < MAXCOMPS; i++) if (g_comps[i].comp && g_comps[i].id == id) return &g_comps[i];
    return 0;
}

/* a message for the components first: TRUE when one took it */
static BOOL cm_pretranslate(MSG *m, ULONG_PTR prefer)
{
    CMComp *c = comp_of(g_tracking);
    if (!c) c = comp_of(g_active);
    if (!c) c = comp_of(prefer);
    if (c) return ((PreTranslateF)COMP_VT(c->comp)[4])(c->comp, m);
    for (int i = 0; i < MAXCOMPS; i++)
        if (g_comps[i].comp && ((PreTranslateF)COMP_VT(g_comps[i].comp)[4])(g_comps[i].comp, m)) return TRUE;
    return FALSE;
}
/* idle time for every component: TRUE when one wants more */
static BOOL cm_idle(void)
{
    BOOL more = FALSE;
    for (int i = 0; i < MAXCOMPS; i++)
        if (g_comps[i].comp && ((DoIdleF)COMP_VT(g_comps[i].comp)[9])(g_comps[i].comp, (ULONG)-1)) more = TRUE;
    return more;
}
static int cm_any(void)
{
    for (int i = 0; i < MAXCOMPS; i++) if (g_comps[i].comp) return 1;
    return 0;
}

static HRESULT STDMETHODCALLTYPE cm_qi(void *t, REFIID riid, void **ppv)
{
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IMsoComponentManager_)) { *ppv = t; return S_OK; }
    *ppv = 0;
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE cm_addref(void *t) { (void)t; return 2; }
static ULONG STDMETHODCALLTYPE cm_release(void *t) { (void)t; return 1; }
static HRESULT STDMETHODCALLTYPE cm_queryservice(void *t, REFGUID sid, REFIID riid, void **ppv)
{
    if (IsEqualGUID(sid, &SID_SMsoComponentManager_)) return cm_qi(t, riid, ppv);
    *ppv = 0;
    return E_NOINTERFACE;
}
static BOOL STDMETHODCALLTYPE cm_debugmessage(void *t, void *h, UINT msg, WPARAM wp, LPARAM lp) { (void)t; (void)h; (void)msg; (void)wp; (void)lp; return TRUE; }
static BOOL STDMETHODCALLTYPE cm_register(void *t, void *comp, const CRINFO *ci, ULONG_PTR *id)
{
    (void)t;
    if (!comp || !ci || !id) return FALSE;
    for (int i = 0; i < MAXCOMPS; i++)
        if (!g_comps[i].comp) {
            IUnknown_AddRef((IUnknown *)comp);
            g_comps[i].comp = (void **)comp;
            memset(&g_comps[i].info, 0, sizeof g_comps[i].info);
            memcpy(&g_comps[i].info, ci, ci->cbSize < sizeof(CRINFO) ? ci->cbSize : sizeof(CRINFO));
            g_comps[i].id = *id = ++g_compid;
            trace("component %lu registered", (unsigned long)g_compid);
            return TRUE;
        }
    return FALSE;
}
static BOOL STDMETHODCALLTYPE cm_revoke(void *t, ULONG_PTR id)
{
    (void)t;
    CMComp *c = comp_of(id);
    if (!c) return FALSE;
    void **comp = c->comp;
    c->comp = 0;
    if (g_active == id) g_active = 0;
    if (g_tracking == id) g_tracking = 0;
    IUnknown_Release((IUnknown *)comp);
    return TRUE;
}
static BOOL STDMETHODCALLTYPE cm_update(void *t, ULONG_PTR id, const CRINFO *ci)
{
    (void)t;
    CMComp *c = comp_of(id);
    if (!c || !ci) return FALSE;
    memcpy(&c->info, ci, ci->cbSize < sizeof(CRINFO) ? ci->cbSize : sizeof(CRINFO));
    return TRUE;
}
static BOOL STDMETHODCALLTYPE cm_activate(void *t, ULONG_PTR id) { (void)t; if (!comp_of(id)) return FALSE; g_active = id; return TRUE; }
static BOOL STDMETHODCALLTYPE cm_tracking(void *t, ULONG_PTR id, BOOL f)
{
    (void)t;
    if (!comp_of(id)) return FALSE;
    if (f) g_tracking = id; else if (g_tracking == id) g_tracking = 0;
    return TRUE;
}
static void STDMETHODCALLTYPE cm_enterstate(void *t, ULONG_PTR id, ULONG st, ULONG ctx, ULONG n, void **ex, DWORD r)
{
    (void)t; (void)ctx; (void)n; (void)ex; (void)r;
    g_cmstate = st;
    for (int i = 0; i < MAXCOMPS; i++)
        if (g_comps[i].comp && g_comps[i].id != id) ((OnEnterStateF)COMP_VT(g_comps[i].comp)[5])(g_comps[i].comp, st, TRUE);
}
static BOOL STDMETHODCALLTYPE cm_exitstate(void *t, ULONG_PTR id, ULONG st, ULONG ctx, ULONG n, void **ex)
{
    (void)t; (void)ctx; (void)n; (void)ex;
    if (g_cmstate == st) g_cmstate = 0;
    for (int i = 0; i < MAXCOMPS; i++)
        if (g_comps[i].comp && g_comps[i].id != id) ((OnEnterStateF)COMP_VT(g_comps[i].comp)[5])(g_comps[i].comp, st, FALSE);
    return FALSE;                               /* (no state of its kind is left) */
}
static BOOL STDMETHODCALLTYPE cm_instate(void *t, ULONG st, void *pv) { (void)t; (void)pv; return g_cmstate == st; }
static BOOL STDMETHODCALLTYPE cm_continueidle(void *t)
{
    (void)t;
    MSG m;
    return !PeekMessageW(&m, 0, 0, 0, PM_NOREMOVE);
}
/* a message loop a component pushes (DoEvents, a modal form ...): until its FContinueMessageLoop says no */
static BOOL STDMETHODCALLTYPE cm_pushloop(void *t, ULONG_PTR id, ULONG reason, void *pv)
{
    (void)t;
    CMComp *c = comp_of(id);
    if (!c) return FALSE;
    void **comp = c->comp;
    IUnknown_AddRef((IUnknown *)comp);
    ULONG_PTR old_active = g_active;
    g_active = id;
    BOOL ok = TRUE;
    for (;;) {
        MSG m;
        if (PeekMessageW(&m, 0, 0, 0, PM_NOREMOVE)) {
            if (!((ContinueLoopF)COMP_VT(comp)[10])(comp, reason, pv, &m)) break;
            if (!GetMessageW(&m, 0, 0, 0)) { PostQuitMessage((int)m.wParam); ok = FALSE; break; }
            if (!cm_pretranslate(&m, id)) { TranslateMessage(&m); DispatchMessageW(&m); }
        } else {
            if (reason == MSOLOOP_DOEVENTS || reason == MSOLOOP_DOEVENTSMODAL) break;
            BOOL more = cm_idle();
            if (!((ContinueLoopF)COMP_VT(comp)[10])(comp, reason, pv, 0)) break;
            if (more) MsgWaitForMultipleObjectsEx(0, 0, 100, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            else if (!PeekMessageW(&m, 0, 0, 0, PM_NOREMOVE)) WaitMessage();
        }
    }
    g_active = old_active;
    IUnknown_Release((IUnknown *)comp);
    return ok;
}
static BOOL STDMETHODCALLTYPE cm_createsub(void *t, IUnknown *o, IUnknown *sp, REFIID riid, void **ppv) { (void)t; (void)o; (void)sp; (void)riid; *ppv = 0; return FALSE; }
static BOOL STDMETHODCALLTYPE cm_parent(void *t, void **pp) { (void)t; *pp = 0; return FALSE; }
static BOOL STDMETHODCALLTYPE cm_getactive(void *t, DWORD gac, void **ppic, CRINFO *ci, DWORD r)
{
    (void)t; (void)r;
    CMComp *c = gac == 1 ? comp_of(g_tracking) : gac == 2 ? (comp_of(g_tracking) ? comp_of(g_tracking) : comp_of(g_active)) : comp_of(g_active);
    if (!c) { if (ppic) *ppic = 0; return FALSE; }
    if (ci) memcpy(ci, &c->info, ci->cbSize < sizeof(CRINFO) ? ci->cbSize : sizeof(CRINFO));
    if (ppic) { *ppic = c->comp; IUnknown_AddRef((IUnknown *)c->comp); }
    return TRUE;
}
static const void *CM_VT[18] = {
    (void *)cm_qi, (void *)cm_addref, (void *)cm_release, (void *)cm_queryservice, (void *)cm_debugmessage,
    (void *)cm_register, (void *)cm_revoke, (void *)cm_update, (void *)cm_activate, (void *)cm_tracking,
    (void *)cm_enterstate, (void *)cm_exitstate, (void *)cm_instate, (void *)cm_continueidle, (void *)cm_pushloop,
    (void *)cm_createsub, (void *)cm_parent, (void *)cm_getactive,
};
static struct { const void *vt; } g_cm = {CM_VT};

/* the thread's COM message filter: COM's defaults, and IServiceProvider for the component manager */
typedef struct { const void *mf; const void *sp; } MsgFilter;
static MsgFilter g_mf;
static HRESULT STDMETHODCALLTYPE mf_qi(void *t, REFIID riid, void **ppv)
{
    (void)t;
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IMessageFilter_)) *ppv = &g_mf.mf;
    else if (IsEqualIID(riid, &IID_IServiceProvider_)) *ppv = &g_mf.sp;
    else { *ppv = 0; return E_NOINTERFACE; }
    return S_OK;
}
static ULONG STDMETHODCALLTYPE mf_addref(void *t) { (void)t; return 2; }
static ULONG STDMETHODCALLTYPE mf_release(void *t) { (void)t; return 1; }
static DWORD STDMETHODCALLTYPE mf_incoming(void *t, DWORD type, HTASK h, DWORD tick, void *ii) { (void)t; (void)type; (void)h; (void)tick; (void)ii; return SERVERCALL_ISHANDLED; }
static DWORD STDMETHODCALLTYPE mf_retry(void *t, HTASK h, DWORD tick, DWORD rej) { (void)t; (void)h; (void)tick; (void)rej; return (DWORD)-1; }
static DWORD STDMETHODCALLTYPE mf_pending(void *t, HTASK h, DWORD tick, DWORD type) { (void)t; (void)h; (void)tick; (void)type; return PENDINGMSG_WAITDEFPROCESS; }
static HRESULT STDMETHODCALLTYPE sp_queryservice(void *t, REFGUID sid, REFIID riid, void **ppv)
{
    (void)t;
    if (IsEqualGUID(sid, &SID_SMsoComponentManager_)) return cm_qi(&g_cm, riid, ppv);
    *ppv = 0;
    return E_NOINTERFACE;
}
static const void *MF_VT[6] = {(void *)mf_qi, (void *)mf_addref, (void *)mf_release, (void *)mf_incoming, (void *)mf_retry, (void *)mf_pending};
static const void *SP_VT[4] = {(void *)mf_qi, (void *)mf_addref, (void *)mf_release, (void *)sp_queryservice};

/* LBADDINHOST_DIALOGS=close (the tests): a message box of the add-in (#32770) is written into the log and closed, so a
 * test of an add-in that reports an error does not wait for a user */
static BOOL CALLBACK dlg_text(HWND h, LPARAM lp)
{
    WCHAR cls[32], t[512];
    GetClassNameW(h, cls, 32);
    if (!wcscmp(cls, L"Static") && GetWindowTextW(h, t, 512) > 0) {
        char *u = utf8_of(t, -1);
        trace("  dialog text: %s", u);
        free(u);
    }
    (void)lp;
    return TRUE;
}
static BOOL CALLBACK dlg_find(HWND h, LPARAM lp)
{
    DWORD pid = 0;
    WCHAR cls[32], t[256];
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || !IsWindowVisible(h)) return TRUE;
    GetClassNameW(h, cls, 32);
    if (wcscmp(cls, L"#32770")) return TRUE;
    GetWindowTextW(h, t, 256);
    char *u = utf8_of(t, -1);
    trace("DIALOG %s (closed)", u);
    free(u);
    EnumChildWindows(h, dlg_text, 0);
    PostMessageW(h, WM_COMMAND, IDOK, 0);
    PostMessageW(h, WM_CLOSE, 0, 0);
    (void)lp;
    return TRUE;
}
static DWORD WINAPI dlg_closer(void *p)
{
    (void)p;
    for (;;) { Sleep(700); EnumWindows(dlg_find, 0); }
    return 0;
}

/* ---------------------------------------------------------------- its windows in front
   A window the add-in shows (a dialog, a form, a message box) comes to the front, as in VB6 where it is a window of
   the IDE's own process: the IDE lets this process take the foreground (AllowSetForegroundWindow before each call),
   the window is put there when it is shown (an event of the window, from this process only). */
static void CALLBACK fg_shown(HWINEVENTHOOK h, DWORD ev, HWND hwnd, LONG obj, LONG child, DWORD tid, DWORD t)
{
    (void)h; (void)ev; (void)child; (void)tid; (void)t;
    if (obj != OBJID_WINDOW || !hwnd || GetAncestor(hwnd, GA_ROOT) != hwnd || !IsWindowVisible(hwnd)) return;
    LONG st = GetWindowLongW(hwnd, GWL_STYLE);
    if ((st & WS_CHILD) || (st & WS_CAPTION) != WS_CAPTION) return;
    if (GetForegroundWindow() == hwnd) return;
    BOOL ok = SetForegroundWindow(hwnd);
    trace("foreground %p %d", (void *)hwnd, ok);
}

/* ---------------------------------------------------------------- the start */
static void create_addin(void)
{
    WCHAR w[256];
    CLSID clsid;
    MultiByteToWideChar(CP_UTF8, 0, g_progid, -1, w, 256);
    HRESULT hr = w[0] == L'{' ? CLSIDFromString(w, &clsid) : CLSIDFromProgID(w, &clsid);
    if (SUCCEEDED(hr))
        hr = CoCreateInstance(&clsid, 0, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, &IID_IUnknown, (void **)&g_addin);
    if (SUCCEEDED(hr)) {
        void *p = 0;
        if (SUCCEEDED(IUnknown_QueryInterface(g_addin, &IID_IDTExt2, &p))) { g_ext = (void **)p; g_ext2 = 1; }
        else if (SUCCEEDED(IUnknown_QueryInterface(g_addin, &IID_IDTExt1, &p))) g_ext = (void **)p;
        else if (SUCCEEDED(IUnknown_QueryInterface(g_addin, &IID_IDispatch, &p)) && p) {
            /* (VB4's add-ins: a class with ConnectAddIn / DisconnectAddIn - Phase 63b) */
            WCHAR *nm = L"ConnectAddIn";
            DISPID id;
            if (SUCCEEDED(IDispatch_GetIDsOfNames((IDispatch *)p, &IID_NULL, &nm, 1, 0, &id))) C->vb4 = (IDispatch *)p;
            else { IDispatch_Release((IDispatch *)p); hr = E_NOINTERFACE; }
        }
        else hr = E_NOINTERFACE;
    }
    g_create_hr = hr;
    if (FAILED(hr)) fprintf(stderr, "lbaddinhost: %s: 0x%08lX\n", g_progid, (unsigned long)hr);
}

/* a connection to the IDE on that port (its socket non-blocking, an event for it); 0 when it cannot connect */
static Conn *conn_open(const char *port, int control)
{
    SOCKET so = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET;
    sa.sin_port = htons((u_short)atoi(port));
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (so == INVALID_SOCKET || connect(so, (struct sockaddr *)&sa, sizeof sa) != 0) {
        if (so != INVALID_SOCKET) closesocket(so);
        return 0;
    }
    int one = 1;
    setsockopt(so, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
    Conn *c = (Conn *)calloc(1, sizeof *c);
    c->sock = so;
    c->control = control;
    c->create_hr = S_OK;
    c->ev = WSACreateEvent();
    WSAEventSelect(so, c->ev, FD_READ | FD_CLOSE);   /* (the socket is non-blocking from now on) */
    Conn **pp = &g_conns;
    while (*pp) pp = &(*pp)->next;
    *pp = c;
    return c;
}

/* an add-in that ended (X quit): its objects for the others released, the add-in released, the connection closed */
static void conn_close(Conn *c)
{
    Conn *save = C;
    C = c;
    c->dead = 1;
    for (int k = 0; k < MAXAOBJ; k++)
        if (g_aobj[k].owner == c && g_aobj[k].obj) {
            IDispatch_Release(g_aobj[k].obj);
            g_aobj[k].obj = 0;
            g_aobj[k].progid[0] = 0;
        }
    if (g_ext) ((IUnknown *)g_ext)->lpVtbl->Release((IUnknown *)g_ext);
    if (c->vb4) IDispatch_Release(c->vb4);
    if (g_addin) IUnknown_Release(g_addin);
    g_ext = 0; g_addin = 0; c->vb4 = 0;
    if (g_sock != INVALID_SOCKET) closesocket(g_sock);
    g_sock = INVALID_SOCKET;
    trace("add-in %s ended", g_progid);
    C = save;
    CoFreeUnusedLibraries();
}

/* the control connection of a shared helper: L <ProgID> <port> <key> - an add-in of its own connection; Q - the end */
static void handle_control(char **f, int nf)
{
    if (!strcmp(f[0], "Q")) { g_exit = 1; return; }
    if (strcmp(f[0], "L") || nf < 4) return;
    Conn *ctl = C;
    Conn *c = conn_open(f[2], 0);
    if (!c) {
        sbuf b = {0};
        sb_s(&b, "ER\t3\tcannot connect to the IDE");
        sb_send(&b);
        return;
    }
    C = c;
    snprintf(g_progid, sizeof g_progid, "%s", f[1]);
    trace("lbaddinhost %s (shared)", g_progid);
    create_addin();
    sbuf b = {0};
    sb_s(&b, "K\t");
    sb_text(&b, f[3]);
    sb_send(&b);
    C = ctl;
    sbuf d = {0};
    sb_s(&d, "D");
    sb_send(&d);
}

/* the lines a connection has (C) that ask something: X ... of an add-in's connection, anything of the control one;
 * an answer (OK / ER) stays for the call that waits for it */
static void serve_lines(void)
{
    while (has_line() && !g_exit) {
        if (!C->control && !(g_inn > 1 && g_in[0] == 'X' && g_in[1] == '\t')) return;
        char *f[64], *line;
        int nf = take_line(f, 64, &line, 0);
        if (nf) {
            if (C->control) handle_control(f, nf);
            else {
                C->depth++;
                handle_ide(f, nf);
                C->depth--;
            }
        }
        free(line);
    }
}

/* while a connection waits for the IDE: what the IDE asks on the others (the add-ins of a shared helper) */
static void serve_others(Conn *waiting)
{
    Conn *save = C;
    for (Conn *x = g_conns; x; x = x->next) {
        if (x == waiting || x->dead || x->sock == INVALID_SOCKET) continue;
        C = x;
        recv_some();
        serve_lines();
    }
    C = save;
}

int main(void)
{
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    const char *port = getenv("LBADDIN_PORT"), *key = getenv("LBADDIN_KEY");
    if (argc < 2 || !port || !*port) {
        fprintf(stderr, "usage: lbaddinhost <ProgID> | --shared (started by the Add-In Manager of LinBASIC Studio)\n");
        return 2;
    }
    g_shared = !wcscmp(argv[1], L"--shared");
    char first[256];
    WideCharToMultiByte(CP_UTF8, 0, argv[1], -1, first, sizeof first, 0, 0);
    const char *lg = getenv("LBADDINHOST_LOG");
    if (lg && *lg) { g_log = fopen(lg, "a"); SetUnhandledExceptionFilter(crashed); trace("lbaddinhost %s", first); }
    const char *dc = getenv("LBADDINHOST_DIALOGS");
    if (dc && !strcmp(dc, "close")) CloseHandle(CreateThread(0, 0, dlg_closer, 0, 0, 0));
    OleInitialize(0);                           /* (an STA, with drag and drop and the clipboard for its forms) */
    g_mf.mf = MF_VT;
    g_mf.sp = SP_VT;
    CoRegisterMessageFilter((LPMESSAGEFILTER)&g_mf.mf, 0);   /* (the component manager for its modeless forms) */
    SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, 0, fg_shown, GetCurrentProcessId(), 0, WINEVENT_OUTOFCONTEXT);
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    Conn *c0 = conn_open(port, g_shared);
    if (!c0) {
        fprintf(stderr, "lbaddinhost: cannot connect to the IDE\n");
        return 3;
    }
    C = c0;
    if (!g_shared) {                            /* (one add-in: the connection is its own) */
        snprintf(g_progid, sizeof g_progid, "%s", first);
        create_addin();
    }
    sbuf b = {0};
    sb_s(&b, "K\t");
    sb_text(&b, key ? key : "");
    sb_send(&b);
    /* the IDE's requests and the add-ins' windows: until the add-in ends (X quit), or for a shared helper until the IDE
     * says Q or goes */
    for (;;) {
        for (Conn *x = g_conns; x; x = x->next) {
            if (x->dead) continue;
            C = x;
            serve_lines();
            if (x->quit && !x->depth && !x->control) conn_close(x);
            else if (x->sock == INVALID_SOCKET && !x->control) { x->quit = 1; conn_close(x); }
        }
        C = c0;
        if (g_exit || c0->sock == INVALID_SOCKET || (!g_shared && c0->dead)) break;
        HANDLE evs[64];
        int ne = 0;
        for (Conn *x = g_conns; x && ne < 64; x = x->next) if (!x->dead && x->sock != INVALID_SOCKET) evs[ne++] = x->ev;
        DWORD r = MsgWaitForMultipleObjectsEx((DWORD)ne, evs, cm_any() && cm_idle() ? 100 : INFINITE, QS_ALLINPUT,
                                              MWMO_INPUTAVAILABLE);
        if (r == WAIT_TIMEOUT) continue;
        if (r < WAIT_OBJECT_0 + (DWORD)ne) {
            for (Conn *x = g_conns; x; x = x->next) {
                if (x->dead || x->ev != evs[r - WAIT_OBJECT_0]) continue;
                WSANETWORKEVENTS ne_;
                WSAEnumNetworkEvents(x->sock, x->ev, &ne_);
                C = x;
                recv_some();
            }
            C = c0;
            continue;
        }
        MSG msg;
        int quit = 0;
        while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { quit = 1; break; }
            if (tw_pretranslate(&msg)) continue;                  /* (a tool window's user document) */
            if (cm_any() && cm_pretranslate(&msg, 0)) continue;   /* (the DLL's forms: Tab, accelerators) */
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (quit) break;
    }
    g_closing = 1;
    for (Conn *x = g_conns; x; x = x->next) if (!x->dead && !x->control) conn_close(x);
    if (c0->sock != INVALID_SOCKET) closesocket(c0->sock);
    CoFreeUnusedLibraries();
    OleUninitialize();
    WSACleanup();
    return 0;
}
