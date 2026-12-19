/* lbcomhost.c - the COM host of the programs of LinBASIC Studio on Linux (Phase 15.6; decision 28/11/2026: the Wine
 * of a global setting, or of the program's own file). The program starts it in Wine with pipes on its stdin and
 * stdout and asks it for objects of COM (CreateObject, GetObject, New Lib.Class) and for calls of their members
 * (IDispatch); the host answers with the values (comhost_proto.h). Objects of the program given to COM (an argument,
 * an object of AddObject) are proxies here whose calls go back to the program; the events of the host's objects go
 * to the program. Only objects without windows of their own on a form (Scripting, MSXML, ScriptControl, WScript.Shell,
 * ADOX, a server such as Excel.Application ...): the ActiveX controls of the forms are the box of 15.4 on Linux.
 *
 * The thread of the host is an STA: a reader thread puts the messages of the program in a queue and the main thread
 * waits for them pumping its Windows messages (what some objects need while they work).
 * The calls follow com.c (the RCW of Windows) so that a program behaves the same on both: which arguments go ByRef,
 * the errors (the program turns them into Err as com.c does), TypeName, For Each, the source of the events.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ole2.h>
#include <oaidl.h>
#include <ocidl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "comhost_proto.h"
#include "picbits.h"

#define VT_UNCHANGED 0xFFFF                     /* an argument of RET that did not change */
static int trace;
#define TRACE(...) do { if (trace) { fprintf(stderr, "lbcomhost: " __VA_ARGS__); fflush(stderr); } } while (0)
static int fd_in = 0, fd_out = 1;              /* the pipes of the program (stdin / stdout go elsewhere) */

/* ---------------------------------------------------------------- buffers */
typedef struct { unsigned char *p; size_t n, cap; } wbuf;
typedef struct { const unsigned char *p; size_t n, pos; int bad; } rbuf;

static void put(wbuf *w, const void *d, size_t n)
{
    if (w->n + n > w->cap) {
        size_t c = w->cap ? w->cap * 2 : 256;
        while (c < w->n + n) c *= 2;
        w->p = (unsigned char *)realloc(w->p, c);
        w->cap = c;
    }
    memcpy(w->p + w->n, d, n);
    w->n += n;
}
static void put_u8(wbuf *w, unsigned v) { unsigned char b = (unsigned char)v; put(w, &b, 1); }
static void put_u16(wbuf *w, unsigned v) { unsigned short b = (unsigned short)v; put(w, &b, 2); }
static void put_u32(wbuf *w, unsigned long v) { unsigned int b = (unsigned int)v; put(w, &b, 4); }
static void put_str(wbuf *w, const char *s) { size_t n = s ? strlen(s) : 0; put_u32(w, (unsigned long)n); if (n) put(w, s, n); }
static void put_wstr(wbuf *w, const WCHAR *s)
{
    char *u = 0; int n = s ? WideCharToMultiByte(CP_UTF8, 0, s, -1, 0, 0, 0, 0) : 0;
    if (n > 0) { u = (char *)malloc((size_t)n); WideCharToMultiByte(CP_UTF8, 0, s, -1, u, n, 0, 0); }
    put_str(w, u); free(u);
}
static void get(rbuf *r, void *d, size_t n)
{
    if (r->pos + n > r->n) { r->bad = 1; memset(d, 0, n); r->pos = r->n; return; }
    memcpy(d, r->p + r->pos, n); r->pos += n;
}
static unsigned get_u8(rbuf *r) { unsigned char b; get(r, &b, 1); return b; }
static unsigned get_u16(rbuf *r) { unsigned short b; get(r, &b, 2); return b; }
static unsigned long get_u32(rbuf *r) { unsigned int b; get(r, &b, 4); return b; }
static char *get_str(rbuf *r)
{
    unsigned long n = get_u32(r);
    if (r->bad || r->pos + n > r->n) { r->bad = 1; return strdup(""); }
    char *s = (char *)malloc(n + 1);
    memcpy(s, r->p + r->pos, n); s[n] = 0; r->pos += n;
    return s;
}
static WCHAR *wide(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s ? s : "", -1, 0, 0);
    WCHAR *w = (WCHAR *)malloc(sizeof(WCHAR) * (size_t)(n > 0 ? n : 1));
    w[0] = 0;
    MultiByteToWideChar(CP_UTF8, 0, s ? s : "", -1, w, n);
    return w;
}
/* a path of Linux ("/home/...") as Wine sees it ("Z:\home\..."): kernel32 of Wine has the function */
static WCHAR *dos_path(const char *s)
{
    static WCHAR *(CDECL *wine_get_dos_file_name)(LPCSTR);
    static int tried;
    if (!tried) {
        tried = 1;
        FARPROC f = GetProcAddress(GetModuleHandleA("kernel32.dll"), "wine_get_dos_file_name");
        memcpy(&wine_get_dos_file_name, &f, sizeof f);
    }
    if (s[0] == '/' && wine_get_dos_file_name) {
        WCHAR *d = wine_get_dos_file_name(s);
        if (d) { WCHAR *r = _wcsdup(d); HeapFree(GetProcessHeap(), 0, d); return r; }
    }
    return wide(s);
}

/* ---------------------------------------------------------------- the pipes */
typedef struct qmsg { struct qmsg *next; unsigned type; unsigned char *p; size_t n; } qmsg;
static qmsg *qhead, *qtail;
static CRITICAL_SECTION qlock;
static HANDLE qevent;
static volatile int in_eof;

static int read_all(void *d, size_t n)
{
    size_t got = 0;
    while (got < n) {
        int k = _read(fd_in, (char *)d + got, (unsigned)(n - got));
        if (k <= 0) return 0;
        got += (size_t)k;
    }
    return 1;
}
static DWORD WINAPI reader(LPVOID unused)
{
    (void)unused;
    for (;;) {
        unsigned int len; unsigned char type;
        if (!read_all(&len, 4) || len < 1 || !read_all(&type, 1)) break;
        qmsg *m = (qmsg *)calloc(1, sizeof *m);
        m->type = type; m->n = len - 1;
        m->p = (unsigned char *)malloc(m->n ? m->n : 1);
        if (m->n && !read_all(m->p, m->n)) break;
        EnterCriticalSection(&qlock);
        if (qtail) qtail->next = m; else qhead = m;
        qtail = m;
        LeaveCriticalSection(&qlock);
        SetEvent(qevent);
    }
    in_eof = 1;
    SetEvent(qevent);
    return 0;
}
static void quit(void);
/* the next message of the program; the Windows messages of this thread meanwhile */
static qmsg *next_msg(void)
{
    for (;;) {
        EnterCriticalSection(&qlock);
        qmsg *m = qhead;
        if (m) { qhead = m->next; if (!qhead) qtail = 0; }
        LeaveCriticalSection(&qlock);
        if (m) return m;
        if (in_eof) quit();
        MsgWaitForMultipleObjects(1, &qevent, FALSE, INFINITE, QS_ALLINPUT);
        MSG wm;
        while (PeekMessageW(&wm, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&wm); DispatchMessageW(&wm); }
    }
}
static void write_all(const void *d, size_t n)
{
    size_t done = 0;
    while (done < n) {
        int k = _write(fd_out, (const char *)d + done, (unsigned)(n - done));
        if (k <= 0) { in_eof = 1; return; }
        done += (size_t)k;
    }
}
static void send_msg(unsigned type, wbuf *w)
{
    unsigned char head[5];
    unsigned int len = (unsigned int)(w ? w->n : 0) + 1;
    memcpy(head, &len, 4); head[4] = (unsigned char)type;
    write_all(head, 5);
    if (w && w->n) write_all(w->p, w->n);
}

/* ---------------------------------------------------------------- the objects of the host */
typedef struct sinkobj sinkobj;
typedef struct { IDispatch *d; unsigned long sent; sinkobj *sink; IConnectionPoint *cp; DWORD cookie; } hobj;
static hobj *objs; static unsigned nobjs;   /* id = index + 1; d = 0: free */

static char *utf8_name(BSTR name)              /* without the leading "_" of an interface (_Recordset: Recordset) */
{
    const WCHAR *s = name[0] == L'_' && name[1] ? name + 1 : name;
    int n = WideCharToMultiByte(CP_UTF8, 0, s, -1, 0, 0, 0, 0);
    char *r = (char *)malloc((size_t)(n > 0 ? n : 1));
    r[0] = 0;
    WideCharToMultiByte(CP_UTF8, 0, s, -1, r, n, 0, 0);
    return r;
}
/* TypeName (as com_type_name of com.c and VB6): the class (IProvideClassInfo), else its interface (RegExp: IRegExp2;
   an object of Wine that has no IProvideClassInfo shows its interface where Windows' own shows its class) */
static char *type_name(IDispatch *d)
{
    ITypeInfo *ti = 0; IProvideClassInfo *pci = 0;
    if (SUCCEEDED(IDispatch_QueryInterface(d, &IID_IProvideClassInfo, (void **)&pci)) && pci) {
        if (FAILED(IProvideClassInfo_GetClassInfo(pci, &ti))) ti = 0;
        IProvideClassInfo_Release(pci);
    }
    if (!ti && FAILED(IDispatch_GetTypeInfo(d, 0, LOCALE_USER_DEFAULT, &ti))) ti = 0;
    if (!ti) return strdup("");
    BSTR name = 0;
    char *r = 0;
    if (SUCCEEDED(ITypeInfo_GetDocumentation(ti, MEMBERID_NIL, &name, 0, 0, 0)) && name) { r = utf8_name(name); SysFreeString(name); }
    ITypeInfo_Release(ti);
    return r ? r : strdup("");
}
/* the same IDispatch, the same id. Not by the identity of COM: one object can have two interfaces of IDispatch (the
   locator and the attributes of Wine's SAX reader are one object), and each one is called through its own (VB6) */
static unsigned add_obj(IDispatch *d)          /* takes a reference */
{
    for (unsigned i = 0; i < nobjs; i++) if (objs[i].d == d) { IDispatch_Release(d); return i + 1; }
    unsigned i = 0;
    while (i < nobjs && objs[i].d) i++;
    if (i == nobjs) { objs = (hobj *)realloc(objs, sizeof *objs * (nobjs + 16)); memset(objs + nobjs, 0, sizeof *objs * 16); nobjs += 16; }
    memset(&objs[i], 0, sizeof objs[i]);
    objs[i].d = d;
    return i + 1;
}
static hobj *obj_of(unsigned long id) { return id >= 1 && id <= nobjs && objs[id - 1].d ? &objs[id - 1] : 0; }
static void unadvise(hobj *o);
static void drop(hobj *o)
{
    unadvise(o);
    IDispatch *d = o->d;
    o->d = 0; o->sent = 0;
    IDispatch_Release(d);
}

/* the program's objects: proxies whose calls go back to it */
struct tear;
typedef struct proxy {
    const IDispatchVtbl *vtbl; LONG refs; unsigned long id, recv; struct proxy *next;
    char **iids; int niids;                     /* the interfaces of type libraries its class Implements */
    struct tear *tears;                         /* (their vtables: tear_of) */
} proxy;
struct tear { void **vtbl; proxy *owner; struct iface *it; struct tear *next; };   /* proxy as one of iids */
static proxy *proxies;
static IDispatch *proxy_of(unsigned long id, char **iids, int niids);
static unsigned long proxy_id(IUnknown *u);

static int call_program(unsigned type, wbuf *req, VARIANT *ret, VARIANT *args, unsigned argc, EXCEPINFO *ei, HRESULT *hr);

/* ---------------------------------------------------------------- Variants */
static int vt_esz(VARTYPE t)
{
    switch (t) {
    case VT_I2: case VT_BOOL: return 2;
    case VT_I4: case VT_R4: case VT_ERROR: return 4;
    case VT_R8: case VT_CY: case VT_DATE: return 8;
    case VT_UI1: return 1;
    }
    return 0;
}
static void put_var(wbuf *w, VARIANT *v);
static void put_elem(wbuf *w, VARTYPE t, void *p)
{
    VARIANT v; VariantInit(&v);
    if (t == VT_VARIANT) { put_var(w, (VARIANT *)p); return; }
    v.vt = t;
    switch (t) {
    case VT_I2: case VT_BOOL: v.iVal = *(SHORT *)p; break;
    case VT_I4: case VT_ERROR: v.lVal = *(LONG *)p; break;
    case VT_INT: v.lVal = *(LONG *)p; v.vt = VT_I4; break;
    case VT_UI1: v.bVal = *(BYTE *)p; break;
    case VT_R4: v.fltVal = *(FLOAT *)p; break;
    case VT_R8: case VT_DATE: v.dblVal = *(DOUBLE *)p; break;
    case VT_CY: v.cyVal = *(CY *)p; break;
    case VT_BSTR: v.bstrVal = *(BSTR *)p; break;
    case VT_DISPATCH: case VT_UNKNOWN: v.punkVal = *(IUnknown **)p; break;
    case VT_DECIMAL: v.decVal = *(DECIMAL *)p; v.vt = VT_DECIMAL; break;
    default: v.vt = VT_EMPTY; break;
    }
    put_var(w, &v);                             /* (no VariantClear: the data stays the array's) */
}
static void put_var(wbuf *w, VARIANT *in)
{
    VARIANT *v = in;
    while (v->vt == (VT_BYREF | VT_VARIANT) && v->pvarVal) v = v->pvarVal;
    VARTYPE t = v->vt;
    if (t & VT_ARRAY) {
        SAFEARRAY *sa = (t & VT_BYREF) ? *v->pparray : v->parray;
        VARTYPE et = (VARTYPE)(t & VT_TYPEMASK);
        if (!sa) { put_u16(w, VT_EMPTY); return; }
        if (et == VT_EMPTY) SafeArrayGetVartype(sa, &et);
        if (et == VT_UNKNOWN) et = VT_DISPATCH;
        UINT dims = SafeArrayGetDim(sa);
        put_u16(w, (unsigned)(VT_ARRAY | et)); put_u8(w, dims);
        unsigned long total = 1;
        for (UINT d = 1; d <= dims; d++) {
            LONG lo = 0, hi = -1;
            SafeArrayGetLBound(sa, d, &lo); SafeArrayGetUBound(sa, d, &hi);
            put_u32(w, (unsigned long)lo); put_u32(w, (unsigned long)(hi - lo + 1));
            total *= (unsigned long)(hi - lo + 1);
        }
        char *data = 0;
        if (total && SUCCEEDED(SafeArrayAccessData(sa, (void **)&data))) {
            for (unsigned long i = 0; i < total; i++) put_elem(w, et, data + (size_t)i * sa->cbElements);
            SafeArrayUnaccessData(sa);
        } else for (unsigned long i = 0; i < total; i++) put_u16(w, VT_EMPTY);
        return;
    }
    int byref = (t & VT_BYREF) != 0;
    t = (VARTYPE)(t & ~VT_BYREF);
    switch (t) {
    case VT_EMPTY: case VT_NULL: put_u16(w, t); return;
    case VT_I2: case VT_BOOL: put_u16(w, t); { SHORT x = byref ? *v->piVal : v->iVal; put(w, &x, 2); } return;
    case VT_I4: case VT_ERROR: put_u16(w, t); { LONG x = byref ? *v->plVal : v->lVal; put(w, &x, 4); } return;
    case VT_INT: case VT_UINT: case VT_UI4: case VT_I1: case VT_UI2: case VT_I8: case VT_UI8: {
        VARIANT c; VariantInit(&c);             /* as com.c: what fits in a Long a Long, else a Double */
        if (SUCCEEDED(VariantChangeType(&c, v, 0, VT_I4))) put_var(w, &c);
        else if (SUCCEEDED(VariantChangeType(&c, v, 0, VT_R8))) put_var(w, &c);
        else put_u16(w, VT_EMPTY);
        return;
    }
    case VT_UI1: put_u16(w, t); put_u8(w, byref ? *v->pbVal : v->bVal); return;
    case VT_R4: put_u16(w, t); { FLOAT x = byref ? *v->pfltVal : v->fltVal; put(w, &x, 4); } return;
    case VT_R8: case VT_DATE: put_u16(w, t); { DOUBLE x = byref ? *v->pdblVal : v->dblVal; put(w, &x, 8); } return;
    case VT_CY: put_u16(w, t); { CY x = byref ? *v->pcyVal : v->cyVal; put(w, &x, 8); } return;
    case VT_DECIMAL: put_u16(w, t); { DECIMAL x = byref ? *v->pdecVal : v->decVal; x.wReserved = 0; put(w, &x, 16); } return;
    case VT_BSTR: {
        BSTR b = byref ? *v->pbstrVal : v->bstrVal;
        put_u16(w, t); put_u32(w, b ? SysStringByteLen(b) : 0); if (b) put(w, b, SysStringByteLen(b));
        return;
    }
    case VT_DISPATCH: case VT_UNKNOWN: {
        IUnknown *u = byref ? *v->ppunkVal : v->punkVal;
        put_u16(w, VT_DISPATCH);
        if (!u) { put_u8(w, 2); put_u32(w, 0); return; }
        unsigned long pid = proxy_id(u);
        if (pid) { put_u8(w, 1); put_u32(w, pid); return; }
        IDispatch *d = 0;                       /* (an IDispatch already: that one, the interface it was given as) */
        if (t == VT_DISPATCH) { d = (IDispatch *)u; IDispatch_AddRef(d); }
        else if (FAILED(IUnknown_QueryInterface(u, &IID_IDispatch, (void **)&d)) || !d) { put_u8(w, 2); put_u32(w, 0); return; }
        unsigned id = add_obj(d);
        hobj *o = &objs[id - 1];
        char *tn = type_name(o->d);
        o->sent++;
        put_u8(w, 0); put_u32(w, id); put_str(w, tn); free(tn);
        return;
    }
    default: put_u16(w, VT_EMPTY); return;
    }
}
static void get_var(rbuf *r, VARIANT *v);
static void get_elem(VARTYPE et, void *p, VARIANT *e)   /* a Variant into the storage of an element */
{
    if (et == VT_VARIANT) { *(VARIANT *)p = *e; VariantInit(e); return; }
    VARIANT c; VariantInit(&c);
    if (et == VT_DISPATCH && (e->vt == VT_DISPATCH || e->vt == VT_EMPTY)) { c = *e; VariantInit(e); }
    else if (FAILED(VariantChangeType(&c, e, 0, et))) return;
    if (et == VT_BSTR) *(BSTR *)p = c.bstrVal;
    else if (et == VT_DISPATCH) *(IDispatch **)p = c.vt == VT_DISPATCH ? c.pdispVal : 0;
    else if (et == VT_DECIMAL) *(DECIMAL *)p = c.decVal;
    else memcpy(p, &c.lVal, (size_t)vt_esz(et));
}
static void get_var(rbuf *r, VARIANT *v)
{
    VariantInit(v);
    VARTYPE t = (VARTYPE)get_u16(r);
    if (r->bad) return;
    if (t & VT_ARRAY) {
        VARTYPE et = (VARTYPE)(t & ~VT_ARRAY);
        unsigned dims = get_u8(r);
        if (!dims || dims > 60) { r->bad = 1; return; }
        SAFEARRAYBOUND b[64];
        unsigned long total = 1;
        for (unsigned d = 0; d < dims; d++) {
            b[d].lLbound = (LONG)get_u32(r); b[d].cElements = (ULONG)get_u32(r);
            total *= b[d].cElements;
        }
        if (et == VT_EMPTY) et = VT_VARIANT;
        if (et != VT_VARIANT && et != VT_BSTR && et != VT_DISPATCH && et != VT_DECIMAL && !vt_esz(et)) { r->bad = 1; return; }
        SAFEARRAY *sa = SafeArrayCreate(et, dims, b);   /* (as com.c: the bounds in the order of the program) */
        if (!sa) { r->bad = 1; return; }
        char *data = 0;
        if (total && FAILED(SafeArrayAccessData(sa, (void **)&data))) data = 0;
        for (unsigned long i = 0; i < total && !r->bad; i++) {
            VARIANT e; get_var(r, &e);
            if (data) get_elem(et, data + (size_t)i * sa->cbElements, &e);
            VariantClear(&e);
        }
        if (data) SafeArrayUnaccessData(sa);
        v->vt = (VARTYPE)(VT_ARRAY | et); v->parray = sa;
        return;
    }
    v->vt = t;
    switch (t) {
    case VT_EMPTY: case VT_NULL: return;
    case VT_I2: case VT_BOOL: get(r, &v->iVal, 2); return;
    case VT_I4: case VT_ERROR: get(r, &v->lVal, 4); return;
    case VT_UI1: v->bVal = (BYTE)get_u8(r); return;
    case VT_R4: get(r, &v->fltVal, 4); return;
    case VT_R8: case VT_DATE: get(r, &v->dblVal, 8); return;
    case VT_CY: get(r, &v->cyVal, 8); return;
    case VT_DECIMAL: { DECIMAL d; get(r, &d, 16); v->decVal = d; v->vt = VT_DECIMAL; return; }
    case VT_BSTR: {
        unsigned long n = get_u32(r);
        if (r->pos + n > r->n) { r->bad = 1; v->vt = VT_EMPTY; return; }
        v->bstrVal = SysAllocStringByteLen((const char *)r->p + r->pos, (UINT)n);
        r->pos += n;
        return;
    }
    case VT_DISPATCH: {
        unsigned owner = get_u8(r); unsigned long id = get_u32(r);
        if (owner == 0) { char *tn = get_str(r); free(tn); hobj *o = obj_of(id); v->pdispVal = o ? o->d : 0; if (v->pdispVal) IDispatch_AddRef(v->pdispVal); }
        else if (owner == 1) {
            int n = (int)get_u8(r);
            char **iids = n ? (char **)calloc((size_t)n, sizeof(char *)) : 0;
            for (int i = 0; i < n; i++) iids[i] = get_str(r);
            v->pdispVal = proxy_of(id, iids, n);
        }
        else v->pdispVal = 0;
        return;
    }
    default: r->bad = 1; v->vt = VT_EMPTY; return;
    }
}

/* ---------------------------------------------------------------- errors */
static void send_err(HRESULT hr, int vbnum, const WCHAR *src, const WCHAR *desc)
{
    wbuf w = { 0 };
    WCHAR sys[512]; DWORD n = 0;
    if (!vbnum) {                               /* the system's text (as raise_com: "Automation error" + it) */
        n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK, 0,
                           (DWORD)hr, 0, sys, 511, 0);   /* (one line, as VB6: com.c raise_com) */
    }
    sys[n] = 0;
    put_u32(&w, (unsigned long)hr); put_u32(&w, (unsigned long)vbnum); put_wstr(&w, src); put_wstr(&w, desc); put_wstr(&w, sys);
    send_msg(CH_ERR, &w); free(w.p);
    TRACE("error %08lx (%d)\n", (unsigned long)hr, vbnum);
}
static void send_hr(HRESULT hr, EXCEPINFO *ei)
{
    if (ei && hr == DISP_E_EXCEPTION) {
        if (ei->pfnDeferredFillIn) ei->pfnDeferredFillIn(ei);
        HRESULT sc = ei->scode ? ei->scode : (ei->wCode ? (HRESULT)(0x800A0000u | ei->wCode) : hr);
        send_err(sc, 0, ei->bstrSource, ei->bstrDescription);
        SysFreeString(ei->bstrSource); SysFreeString(ei->bstrDescription); SysFreeString(ei->bstrHelpFile);
        return;
    }
    IErrorInfo *e = 0; BSTR s = 0, d = 0;
    if (GetErrorInfo(0, &e) == S_OK && e) { IErrorInfo_GetSource(e, &s); IErrorInfo_GetDescription(e, &d); IErrorInfo_Release(e); }
    send_err(hr, 0, s, d);
    SysFreeString(s); SysFreeString(d);
}
/* the error of a late-bound call (GetIDsOfNames / Invoke) as VB6 makes it (comerr.inc; the program raises it:
   comhost.c raise_err) - after the fields of ERR: u8 kind + 1, i32 number, u8 flags (1 a source, 2 a description,
   4 a help file), str help file, u32 help context; the BSTRs of the EXCEPINFO freed */
#define VB6_SYSFREE(b) SysFreeString(b)
#include "comerr.inc"
static void send_disp(HRESULT hr, EXCEPINFO *ei, IDispatch *d, DISPID id, int cbn)
{
    vb6err e;
    vb6_disp_err(hr, hr == DISP_E_EXCEPTION ? ei : 0, d, id, cbn, &e);
    wbuf w = { 0 };
    WCHAR sys[512]; DWORD n = 0;
    if (e.kind == VE_AUTO_SYS)
        n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK, 0,
                           (DWORD)e.num, 0, sys, 511, 0);
    sys[n] = 0;
    put_u32(&w, (unsigned long)hr); put_u32(&w, 0); put_wstr(&w, e.src);
    put_wstr(&w, e.kind == VE_SERVER ? e.desc : 0); put_wstr(&w, sys);
    put_u8(&w, (unsigned)e.kind + 1); put_u32(&w, (unsigned long)e.num);
    put_u8(&w, (e.src ? 1u : 0) | (e.kind == VE_SERVER ? 2u : 0) | (e.hfile ? 4u : 0));
    put_wstr(&w, e.hfile); put_u32(&w, e.ctx);
    send_msg(CH_ERR, &w); free(w.p);
    TRACE("dispatch error %08lx -> %ld (%d)\n", (unsigned long)hr, e.num, e.kind);
    if (hr == DISP_E_EXCEPTION && ei) {
        SysFreeString(ei->bstrSource); SysFreeString(ei->bstrDescription); SysFreeString(ei->bstrHelpFile);
        ei->bstrSource = ei->bstrDescription = ei->bstrHelpFile = 0;
    }
}
static void send_empty(void)
{
    wbuf w = { 0 }; put_u16(&w, VT_EMPTY); put_u32(&w, 0); send_msg(CH_RET, &w); free(w.p);
}
static void send_unk(IUnknown *u)              /* RET: an object (takes the reference) */
{
    wbuf w = { 0 };
    VARIANT v; VariantInit(&v); v.vt = VT_UNKNOWN; v.punkVal = u;
    put_var(&w, &v);
    IUnknown_Release(u);
    put_u32(&w, 0);
    send_msg(CH_RET, &w); free(w.p);
}

/* ---------------------------------------------------------------- INVOKE (as com_invoke of com.c) */
/* the parameters that are ByRef (bit i: the i-th argument); (unsigned)-1: not known */
static unsigned byref_mask(IDispatch *d, DISPID id, WORD flags, unsigned argc)
{
    ITypeInfo *ti = 0; TYPEATTR *ta = 0; unsigned mask = (unsigned)-1;
    if (FAILED(IDispatch_GetTypeInfo(d, 0, LOCALE_USER_DEFAULT, &ti)) || !ti) return mask;
    if (SUCCEEDED(ITypeInfo_GetTypeAttr(ti, &ta)) && ta) {
        INVOKEKIND want = (flags & DISPATCH_PROPERTYPUTREF) ? INVOKE_PROPERTYPUTREF : (flags & DISPATCH_PROPERTYPUT)
                          ? INVOKE_PROPERTYPUT : 0;
        for (UINT k = 0; k < ta->cFuncs && mask == (unsigned)-1; k++) {
            FUNCDESC *fd = 0;
            if (FAILED(ITypeInfo_GetFuncDesc(ti, k, &fd)) || !fd) continue;
            int match = fd->memid == id && (want ? fd->invkind == want
                                                 : (fd->invkind == INVOKE_FUNC || fd->invkind == INVOKE_PROPERTYGET));
            if (match) {
                mask = 0;
                for (SHORT p = 0, n = 0; p < fd->cParams && (unsigned)n < argc && n < 32; p++) {
                    ELEMDESC *e = &fd->lprgelemdescParam[p];
                    if (e->paramdesc.wParamFlags & (PARAMFLAG_FLCID | PARAMFLAG_FRETVAL)) continue;
                    VARTYPE vt = e->tdesc.vt;
                    int ref = (e->paramdesc.wParamFlags & PARAMFLAG_FOUT) || (vt == VT_PTR && e->tdesc.lptdesc &&
                              e->tdesc.lptdesc->vt != VT_USERDEFINED) || (vt == VT_PTR && e->tdesc.lptdesc &&
                              e->tdesc.lptdesc->vt == VT_PTR);
                    if (ref) mask |= 1u << n;
                    n++;
                }
            }
            ITypeInfo_ReleaseFuncDesc(ti, fd);
        }
        ITypeInfo_ReleaseTypeAttr(ti, ta);
    }
    ITypeInfo_Release(ti);
    return mask;
}

static void do_invoke(rbuf *r)
{
    unsigned long id = get_u32(r);
    char *name = get_str(r);
    unsigned kind = get_u8(r);
    int cbn = (kind & 0x80) != 0;               /* (a call of CallByName: comhost.c ch_invoke) */
    int early = (kind & 0x40) != 0;             /* (early bound: its errors as a call through a vtable, IErrorInfo) */
    kind &= 0x3F;
    unsigned long argc = get_u32(r);
    VARIANT *vals = (VARIANT *)calloc(argc ? argc : 1, sizeof(VARIANT));
    for (unsigned long i = 0; i < argc; i++) get_var(r, &vals[i]);
    hobj *o = obj_of(id);
    IDispatch *d = o ? o->d : 0;
    unsigned long nn = r->pos < r->n ? get_u32(r) : 0;   /* named arguments: the last nn (vb_com_named) */
    if (nn > argc) r->bad = 1;
    if (!d || r->bad) { send_err(E_POINTER, 91, 0, 0); goto out; }
    if (nn) {
        LPOLESTR *w = (LPOLESTR *)calloc(nn + 1, sizeof *w);
        DISPID *ids = (DISPID *)calloc(nn + 1, sizeof *ids);
        VARIANT *rg = (VARIANT *)calloc(argc ? argc : 1, sizeof(VARIANT));
        w[0] = wide(name);
        for (unsigned long i = 0; i < nn; i++) { char *s = get_str(r); w[i + 1] = wide(s); free(s); }
        HRESULT hr = IDispatch_GetIDsOfNames(d, &IID_NULL, w, (UINT)nn + 1, LOCALE_USER_DEFAULT, ids);
        if (FAILED(hr)) {
            if (ids[0] == DISPID_UNKNOWN) send_disp(hr, 0, d, DISPID_UNKNOWN, 0); else send_err(hr, 448, 0, 0);   /* Named argument not found */
        } else {
            unsigned long npos = argc - nn;
            for (unsigned long k = 0; k < nn; k++) rg[k] = vals[npos + k];
            for (unsigned long j = 0; j < npos; j++) rg[nn + j] = vals[npos - 1 - j];
            DISPPARAMS dp = { rg, ids + 1, (UINT)argc, (UINT)nn };
            VARIANT res; VariantInit(&res);
            EXCEPINFO ei; memset(&ei, 0, sizeof ei);
            UINT argerr = 0;
            hr = IDispatch_Invoke(d, ids[0], &IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD | DISPATCH_PROPERTYGET, &dp, &res, &ei, &argerr);
            if (FAILED(hr)) send_disp(hr, &ei, d, ids[0], 0);
            else {
                wbuf b = { 0 };
                put_var(&b, &res); put_u32(&b, argc);
                for (unsigned long i = 0; i < argc; i++) put_u16(&b, VT_UNCHANGED);
                send_msg(CH_RET, &b); free(b.p);
            }
            VariantClear(&res);
        }
        for (unsigned long i = 0; i <= nn; i++) free(w[i]);
        free(w); free(ids); free(rg);
        goto out;
    }
    IDispatch_AddRef(d);                        /* (an event procedure may let the object go meanwhile) */
    DISPID did = DISPID_VALUE;
    HRESULT hr = S_OK;
    if (*name) {
        WCHAR *wn = wide(name);
        hr = IDispatch_GetIDsOfNames(d, &IID_NULL, &wn, 1, LOCALE_USER_DEFAULT, &did);
        free(wn);
        if (FAILED(hr)) { TRACE("no member %s of %lu\n", name, id); if (early) send_hr(hr, 0); else send_disp(hr, 0, d, DISPID_UNKNOWN, cbn); IDispatch_Release(d); goto out; }
    }
    WORD flags = kind == 4 ? DISPATCH_PROPERTYPUT : kind == 8 ? DISPATCH_PROPERTYPUTREF : (WORD)(DISPATCH_METHOD | DISPATCH_PROPERTYGET);
    int put_ = (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0;
    unsigned mask = byref_mask(d, did, flags, argc);
    VARIANT *rg = (VARIANT *)calloc(argc ? argc : 1, sizeof(VARIANT));
    VARIANT *before = (VARIANT *)calloc(argc ? argc : 1, sizeof(VARIANT));
    char *rg_byref = (char *)calloc(argc ? argc : 1, 1);
    for (unsigned long i = 0; i < argc; i++) {   /* rgvarg: the last argument first */
        VARIANT *a = &rg[argc - 1 - i], *v = &vals[i];
        before[i] = *v;                         /* (its bits: what the server changes goes back) */
        int pass_ref = !(put_ && i == argc - 1) && v->vt != VT_EMPTY && v->vt != VT_NULL && v->vt != VT_ERROR &&
                       (mask == (unsigned)-1 || (i < 32 && (mask >> i) & 1));
        rg_byref[i] = (char)pass_ref;
        if (pass_ref) {
            VariantInit(a);
            a->vt = (VARTYPE)(VT_BYREF | v->vt);
            if (v->vt == VT_DECIMAL) a->pdecVal = &v->decVal;
            else a->byref = &v->lVal;           /* (every value of the union starts there; an array: &parray) */
        } else *a = *v;
    }
    DISPID put_id = DISPID_PROPERTYPUT;
    DISPPARAMS dp = { rg, 0, (UINT)argc, 0 };
    if (put_) { dp.rgdispidNamedArgs = &put_id; dp.cNamedArgs = 1; }
    VARIANT res; VariantInit(&res);
    EXCEPINFO ei; memset(&ei, 0, sizeof ei);
    UINT argerr = 0;
    hr = IDispatch_Invoke(d, did, &IID_NULL, LOCALE_USER_DEFAULT, flags, &dp, put_ ? 0 : &res, &ei, &argerr);
    if (hr == DISP_E_MEMBERNOTFOUND && (flags & DISPATCH_PROPERTYPUTREF)) {   /* Set of a property that has only Let */
        memset(&ei, 0, sizeof ei);
        hr = IDispatch_Invoke(d, did, &IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYPUT, &dp, 0, &ei, &argerr);
    }
    __asm__ volatile("fnclex");                 /* the FPU's exception flags the method left: cleared, as VB6 does */
    free(rg);
    if (FAILED(hr) && early) send_hr(hr, hr == DISP_E_EXCEPTION ? &ei : 0);
    else if (FAILED(hr)) send_disp(hr, &ei, d, did, cbn);
    else {
        wbuf w = { 0 };
        put_var(&w, &res);
        put_u32(&w, argc);                      /* what the server changed in the ByRef arguments (as com.c) */
        for (unsigned long i = 0; i < argc; i++)
            if ((rg_byref[i]) && memcmp(&before[i], &vals[i], sizeof(VARIANT))) put_var(&w, &vals[i]);
            else put_u16(&w, VT_UNCHANGED);
        send_msg(CH_RET, &w); free(w.p);
    }
    free(before); free(rg_byref);
    VariantClear(&res);
    IDispatch_Release(d);
out:
    for (unsigned long i = 0; i < argc; i++) VariantClear(&vals[i]);
    free(vals); free(name);
}

static void do_create(rbuf *r)
{
    char *pid = get_str(r), *server = get_str(r);
    WCHAR *w = wide(pid);
    CLSID cl;
    HRESULT hr = w[0] == L'{' ? CLSIDFromString(w, &cl) : CLSIDFromProgID(w, &cl);
    IUnknown *u = 0;
    if (FAILED(hr)) { send_err(hr, -1, 0, 0); goto out; }   /* not registered: the program raises 429 */
    if (*server) {                              /* CreateObject(class, servername): DCOM */
        COSERVERINFO si; memset(&si, 0, sizeof si);
        WCHAR *ws = wide(server); si.pwszName = ws;
        MULTI_QI qi = { &IID_IUnknown, 0, S_OK };
        hr = CoCreateInstanceEx(&cl, 0, CLSCTX_REMOTE_SERVER, &si, 1, &qi);
        if (SUCCEEDED(hr)) { hr = qi.hr; u = qi.pItf; }
        free(ws);
    } else hr = CoCreateInstance(&cl, 0, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, &IID_IUnknown, (void **)&u);
    TRACE("create %s: %08lx\n", pid, (unsigned long)hr);
    if (FAILED(hr) || !u) send_hr(FAILED(hr) ? hr : E_NOINTERFACE, 0);
    else send_unk(u);
out:
    free(w); free(pid); free(server);
}

/* GetObject (as vb_getobject of com.c): a file through its moniker, the running object of a class, a new object of
   the class that loads the file; a path of Linux is given to Wine as its own */
static void do_getobj(rbuf *r)
{
    char *path = get_str(r); unsigned hasp = get_u8(r); char *cls = get_str(r); unsigned hasc = get_u8(r);
    HRESULT hr = E_FAIL; IUnknown *u = 0; CLSID cl;
    if (hasc) {
        WCHAR *w = wide(cls);
        hr = w[0] == L'{' ? CLSIDFromString(w, &cl) : CLSIDFromProgID(w, &cl);
        free(w);
        if (FAILED(hr)) { send_err(hr, 429, 0, 0); goto out; }
        if (hasp && *path) {
            hr = CoCreateInstance(&cl, 0, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, &IID_IUnknown, (void **)&u);
            if (SUCCEEDED(hr)) {
                IPersistFile *pf = 0;
                hr = IUnknown_QueryInterface(u, &IID_IPersistFile, (void **)&pf);
                if (SUCCEEDED(hr)) { WCHAR *fw = dos_path(path); hr = IPersistFile_Load(pf, fw, 0); free(fw); IPersistFile_Release(pf); }
                if (FAILED(hr)) { IUnknown_Release(u); u = 0; }
            }
            if (FAILED(hr) || !u) { send_err(hr, 432, 0, 0); goto out; }
        } else {
            hr = GetActiveObject(&cl, 0, &u);
            if (FAILED(hr) || !u) { send_err(hr, 429, 0, 0); goto out; }
        }
    } else {
        WCHAR *fw = dos_path(path);
        hr = CoGetObject(fw, 0, &IID_IUnknown, (void **)&u);
        free(fw);
        if (FAILED(hr) || !u) { send_err(hr, 432, 0, 0); goto out; }
    }
    send_unk(u);
out:
    free(path); free(cls);
}

/* RegisterActiveObject / RevokeActiveObject of a program (wqweto's RotServer): the proxy of its object in the running
   object table of Wine - another program's host (the same prefix) finds it with GetActiveObject (do_getobj) and its
   calls come here through COM, then to the program (CALL) */
static struct { DWORD cookie; IDispatch *d; } *actives; static unsigned nactives;
static void do_regactive(rbuf *r)
{
    VARIANT v; VariantInit(&v);
    get_var(r, &v);
    char *cls = get_str(r); unsigned long flags = get_u32(r);
    WCHAR *w = wide(cls); CLSID cl; DWORD cookie = 0;
    HRESULT hr = CLSIDFromString(w, &cl);
    if (SUCCEEDED(hr) && (v.vt != VT_DISPATCH || !v.pdispVal)) hr = E_INVALIDARG;
    if (SUCCEEDED(hr)) hr = RegisterActiveObject((IUnknown *)v.pdispVal, &cl, flags, &cookie);
    TRACE("register active %s: %08lx (%lu)\n", cls, (unsigned long)hr, (unsigned long)cookie);
    if (SUCCEEDED(hr)) {                        /* (the proxy lives while it is registered) */
        actives = realloc(actives, sizeof *actives * (nactives + 1));
        actives[nactives].cookie = cookie; actives[nactives].d = v.pdispVal; nactives++;
        v.vt = VT_EMPTY;
        wbuf b = { 0 }; put_u16(&b, VT_I4); put_u32(&b, cookie); put_u32(&b, 0);
        send_msg(CH_RET, &b); free(b.p);
    } else send_err(hr, 0, 0, 0);
    VariantClear(&v);
    free(w); free(cls);
}
static void do_revoke(rbuf *r)
{
    DWORD cookie = (DWORD)get_u32(r);
    HRESULT hr = RevokeActiveObject(cookie, 0);
    TRACE("revoke active %lu: %08lx\n", (unsigned long)cookie, (unsigned long)hr);
    for (unsigned i = 0; i < nactives; i++)
        if (actives[i].cookie == cookie) { IDispatch *d = actives[i].d; actives[i] = actives[--nactives]; IDispatch_Release(d); break; }
    send_empty();
}

static void do_enum(rbuf *r)
{
    hobj *o = obj_of(get_u32(r));
    if (!o) { send_err(E_POINTER, 91, 0, 0); return; }
    DISPPARAMS dp = { 0, 0, 0, 0 };
    VARIANT res; VariantInit(&res);
    EXCEPINFO ei; memset(&ei, 0, sizeof ei);
    HRESULT hr = IDispatch_Invoke(o->d, DISPID_NEWENUM, &IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD | DISPATCH_PROPERTYGET, &dp, &res, &ei, 0);
    if (FAILED(hr)) { send_disp(hr, &ei, o->d, DISPID_NEWENUM, 0); return; }
    IEnumVARIANT *ev = 0;
    if (!(res.vt == VT_UNKNOWN || res.vt == VT_DISPATCH) || !res.punkVal ||
        FAILED(IUnknown_QueryInterface(res.punkVal, &IID_IEnumVARIANT, (void **)&ev)) || !ev) {
        VariantClear(&res); send_err(DISP_E_NOTACOLLECTION, 451, 0, 0); return;
    }
    VariantClear(&res);
    wbuf items = { 0 }; unsigned long n = 0;
    for (;;) {
        VARIANT v; VariantInit(&v); ULONG got = 0;
        if (IEnumVARIANT_Next(ev, 1, &v, &got) != S_OK || got != 1) break;
        put_var(&items, &v); VariantClear(&v); n++;
    }
    IEnumVARIANT_Release(ev);
    wbuf w = { 0 };
    put_u16(&w, VT_EMPTY); put_u32(&w, n); if (items.n) put(&w, items.p, items.n);
    send_msg(CH_RET, &w); free(w.p); free(items.p);
}

/* ---------------------------------------------------------------- events: a sink on the source interface */
struct sinkobj { const IDispatchVtbl *vtbl; LONG refs; unsigned long id; IID iid; ITypeInfo *ti; };
static HRESULT STDMETHODCALLTYPE sk_qi(IDispatch *This, REFIID riid, void **pv)
{
    sinkobj *k = (sinkobj *)This;
    if (IsEqualGUID(riid, &IID_IUnknown) || IsEqualGUID(riid, &IID_IDispatch) || IsEqualGUID(riid, &k->iid)) { *pv = This; IDispatch_AddRef(This); return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE sk_addref(IDispatch *This) { return (ULONG)InterlockedIncrement(&((sinkobj *)This)->refs); }
static ULONG STDMETHODCALLTYPE sk_release(IDispatch *This)
{
    sinkobj *k = (sinkobj *)This; LONG n = InterlockedDecrement(&k->refs);
    if (!n) { if (k->ti) ITypeInfo_Release(k->ti); free(k); }
    return (ULONG)n;
}
static HRESULT STDMETHODCALLTYPE sk_tic(IDispatch *This, UINT *n) { (void)This; *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE sk_ti(IDispatch *This, UINT i, LCID l, ITypeInfo **t) { (void)This; (void)i; (void)l; *t = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE sk_ids(IDispatch *This, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *ids)
{ (void)This; (void)r; (void)n; (void)l; for (UINT i = 0; i < c; i++) ids[i] = DISPID_UNKNOWN; return DISP_E_UNKNOWNNAME; }
static HRESULT STDMETHODCALLTYPE sk_invoke(IDispatch *This, DISPID id, REFIID riid, LCID lcid, WORD flags,
                                           DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *argerr)
{
    (void)riid; (void)lcid; (void)flags; (void)argerr; (void)ei;
    sinkobj *k = (sinkobj *)This;
    if (!k->id) return S_OK;                    /* (disconnected) */
    BSTR b = 0; UINT got = 0;
    if (k->ti && (FAILED(ITypeInfo_GetNames(k->ti, id, &b, 1, &got)) || !got)) b = 0;
    wbuf w = { 0 };
    put_u32(&w, k->id); put_wstr(&w, b); put_u32(&w, (unsigned long)id);
    SysFreeString(b);
    unsigned argc = dp ? dp->cArgs : 0;
    VARIANT *args = (VARIANT *)calloc(argc ? argc : 1, sizeof(VARIANT));
    for (unsigned i = 0; i < argc; i++) args[i] = dp->rgvarg[argc - 1 - i];   /* (not owned) */
    HRESULT hr = S_OK;
    IDispatch_AddRef(This);
    call_program(CH_EVENT, &w, 0, args, argc, 0, &hr);
    IDispatch_Release(This);
    free(args); free(w.p);
    if (res) VariantInit(res);
    return S_OK;
}
static const IDispatchVtbl sk_vtbl = { sk_qi, sk_addref, sk_release, sk_tic, sk_ti, sk_ids, sk_invoke };

/* the source interface: the one the compiler named (its IID; the names of the events from the type library of the
   object), else the default source of the class (IProvideClassInfo) */
static int ev_source(hobj *o, const char *siid, IID *iid, ITypeInfo **st)
{
    *st = 0;
    if (*siid) {
        WCHAR *w = wide(siid);
        HRESULT hr = CLSIDFromString(w, iid);
        free(w);
        if (FAILED(hr)) return 0;
        ITypeInfo *ti = 0; ITypeLib *tl = 0; UINT ix;
        if (SUCCEEDED(IDispatch_GetTypeInfo(o->d, 0, LOCALE_USER_DEFAULT, &ti)) && ti) {
            if (SUCCEEDED(ITypeInfo_GetContainingTypeLib(ti, &tl, &ix)) && tl) {
                if (FAILED(ITypeLib_GetTypeInfoOfGuid(tl, iid, st))) *st = 0;
                ITypeLib_Release(tl);
            }
            ITypeInfo_Release(ti);
        }
        return 1;
    }
    IProvideClassInfo *pci = 0; ITypeInfo *cti = 0; int ok = 0;
    if (FAILED(IDispatch_QueryInterface(o->d, &IID_IProvideClassInfo, (void **)&pci)) || !pci) return 0;
    HRESULT hr = IProvideClassInfo_GetClassInfo(pci, &cti);
    IProvideClassInfo_Release(pci);
    if (FAILED(hr) || !cti) return 0;
    TYPEATTR *ta = 0;
    if (SUCCEEDED(ITypeInfo_GetTypeAttr(cti, &ta)) && ta) {
        for (UINT i = 0; i < ta->cImplTypes && !ok; i++) {
            INT fl = 0; HREFTYPE h; ITypeInfo *s = 0;
            if (FAILED(ITypeInfo_GetImplTypeFlags(cti, i, &fl)) || !(fl & IMPLTYPEFLAG_FSOURCE) || !(fl & IMPLTYPEFLAG_FDEFAULT)) continue;
            if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(cti, i, &h)) && SUCCEEDED(ITypeInfo_GetRefTypeInfo(cti, h, &s)) && s) {
                TYPEATTR *sa = 0;
                if (SUCCEEDED(ITypeInfo_GetTypeAttr(s, &sa)) && sa) { *iid = sa->guid; ITypeInfo_ReleaseTypeAttr(s, sa); ok = 1; *st = s; }
                else ITypeInfo_Release(s);
            }
        }
        ITypeInfo_ReleaseTypeAttr(cti, ta);
    }
    ITypeInfo_Release(cti);
    return ok;
}

static void do_advise(rbuf *r)
{
    unsigned long id = get_u32(r);
    char *siid = get_str(r);
    hobj *o = obj_of(id);
    IID iid; ITypeInfo *st = 0;
    if (o && !o->sink && ev_source(o, siid, &iid, &st)) {
        IConnectionPointContainer *cpc = 0; IConnectionPoint *cp = 0;
        if (SUCCEEDED(IDispatch_QueryInterface(o->d, &IID_IConnectionPointContainer, (void **)&cpc)) && cpc) {
            if (SUCCEEDED(IConnectionPointContainer_FindConnectionPoint(cpc, &iid, &cp)) && cp) {
                sinkobj *k = (sinkobj *)calloc(1, sizeof *k);
                k->vtbl = &sk_vtbl; k->refs = 1; k->id = id; k->iid = iid; k->ti = st; st = 0;
                if (SUCCEEDED(IConnectionPoint_Advise(cp, (IUnknown *)k, &o->cookie))) { o->sink = k; o->cp = cp; cp = 0; }
                else IDispatch_Release((IDispatch *)k);
            }
            IConnectionPointContainer_Release(cpc);
        }
        if (cp) IConnectionPoint_Release(cp);
    }
    if (st) ITypeInfo_Release(st);
    TRACE("advise %lu: %s\n", id, o && o->sink ? "connected" : "no events");
    free(siid);
    send_empty();
}
static void unadvise(hobj *o)
{
    if (!o->sink) return;
    sinkobj *k = o->sink;
    o->sink = 0; k->id = 0;
    if (o->cp) { IConnectionPoint_Unadvise(o->cp, o->cookie); IConnectionPoint_Release(o->cp); o->cp = 0; }
    IDispatch_Release((IDispatch *)k);
}

/* ---------------------------------------------------------------- the program's objects (proxies) */
static LPOLESTR *pnames; static unsigned npnames;   /* DISPID - 1000 -> name, for all the proxies */
static void *tear_of(proxy *p, REFIID riid);
static HRESULT STDMETHODCALLTYPE px_qi(IDispatch *This, REFIID riid, void **pv)
{
    if (IsEqualGUID(riid, &IID_IUnknown) || IsEqualGUID(riid, &IID_IDispatch)) { *pv = This; IDispatch_AddRef(This); return S_OK; }
    *pv = tear_of((proxy *)This, riid);         /* an interface of a type library its class Implements */
    if (*pv) { IDispatch_AddRef(This); return S_OK; }
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE px_addref(IDispatch *This) { return (ULONG)InterlockedIncrement(&((proxy *)This)->refs); }
static ULONG STDMETHODCALLTYPE px_release(IDispatch *This)
{
    proxy *p = (proxy *)This; LONG n = InterlockedDecrement(&p->refs);
    if (n) return (ULONG)n;
    for (proxy **q = &proxies; *q; q = &(*q)->next) if (*q == p) { *q = p->next; break; }
    wbuf w = { 0 }; put_u32(&w, p->id); put_u32(&w, p->recv); send_msg(CH_FREE, &w); free(w.p);
    while (p->tears) { struct tear *t = p->tears; p->tears = t->next; free(t); }
    for (int i = 0; i < p->niids; i++) free(p->iids[i]);
    free(p->iids);
    free(p);
    return 0;
}
#include "ccwti.inc"
/* the type information of an object of the program: one that gives its class's name ("#Class" after its IIDs:
   comhost.c), as VB6's objects (ccwti.inc) */
static const char *px_class(proxy *p) { for (int i = 0; i < p->niids; i++) if (p->iids[i][0] == '#') return p->iids[i] + 1; return 0; }
static HRESULT STDMETHODCALLTYPE px_tic(IDispatch *This, UINT *n) { *n = px_class((proxy *)This) ? 1 : 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE px_ti(IDispatch *This, UINT i, LCID l, ITypeInfo **t)
{
    (void)l;
    *t = 0;
    const char *cn = px_class((proxy *)This);
    if (!cn) return E_NOTIMPL;
    if (i != 0) return DISP_E_BADINDEX;
    *t = lb_cti_new(cn, This);
    return *t ? S_OK : E_OUTOFMEMORY;
}
static HRESULT STDMETHODCALLTYPE px_ids(IDispatch *This, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *ids)
{
    (void)This; (void)r; (void)l;
    HRESULT hr = S_OK;
    for (UINT i = 0; i < c; i++) {
        if (i) { ids[i] = DISPID_UNKNOWN; hr = DISP_E_UNKNOWNNAME; continue; }   /* (named arguments: none, as com.c) */
        unsigned k = 0;
        while (k < npnames && _wcsicmp(pnames[k], n[i])) k++;
        if (k == npnames) { pnames = (LPOLESTR *)realloc(pnames, sizeof *pnames * (npnames + 1)); pnames[npnames++] = _wcsdup(n[i]); }
        ids[i] = (DISPID)(1000 + k);
    }
    return hr;
}
/* a call of the program: name, kind, the interface of a type library it goes through ("": late binding) */
static HRESULT call_member(proxy *p, const WCHAR *name, unsigned kind, const char *iid, VARIANT *args, unsigned argc,
                           VARIANT *res, EXCEPINFO *ei)
{
    wbuf w = { 0 };
    put_u32(&w, p->id); put_wstr(&w, name); put_u8(&w, kind); put_str(&w, iid);
    HRESULT hr = S_OK;
    IDispatch_AddRef((IDispatch *)p);
    call_program(CH_CALL, &w, res, args, argc, ei, &hr);
    IDispatch_Release((IDispatch *)p);
    free(w.p);
    return hr;
}
/* For Each of COM over an object of the program (VBScript's For Each in msxsl:script, Phase 33): an IEnumVARIANT whose
   items come from the program (its class's For Each: "__lbeach_count", "__lbeach_item" of serve() in comhost.c) */
typedef struct { const IEnumVARIANTVtbl *vtbl; LONG refs; proxy *p; long at, n; } penum;
static const IEnumVARIANTVtbl pe_vtbl;
static IEnumVARIANT *penum_new(proxy *p, long at, long n)
{
    penum *e = (penum *)calloc(1, sizeof *e);
    e->vtbl = &pe_vtbl; e->refs = 1; e->p = p; e->at = at; e->n = n;
    IDispatch_AddRef((IDispatch *)p);
    return (IEnumVARIANT *)e;
}
static HRESULT STDMETHODCALLTYPE pe_qi(IEnumVARIANT *This, REFIID riid, void **pv)
{
    if (IsEqualGUID(riid, &IID_IUnknown) || IsEqualGUID(riid, &IID_IEnumVARIANT)) { *pv = This; IEnumVARIANT_AddRef(This); return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE pe_addref(IEnumVARIANT *This) { return (ULONG)InterlockedIncrement(&((penum *)This)->refs); }
static ULONG STDMETHODCALLTYPE pe_release(IEnumVARIANT *This)
{
    penum *e = (penum *)This; LONG n = InterlockedDecrement(&e->refs);
    if (!n) { IDispatch_Release((IDispatch *)e->p); free(e); }
    return (ULONG)n;
}
static HRESULT call_member(proxy *p, const WCHAR *name, unsigned kind, const char *iid, VARIANT *args, unsigned argc,
                           VARIANT *res, EXCEPINFO *ei);
static HRESULT STDMETHODCALLTYPE pe_next(IEnumVARIANT *This, ULONG celt, VARIANT *rg, ULONG *fetched)
{
    penum *e = (penum *)This; ULONG k = 0;
    for (; k < celt && e->at < e->n; k++, e->at++) {
        VARIANT a; VariantInit(&a); V_VT(&a) = VT_I4; V_I4(&a) = e->at;
        EXCEPINFO ei; memset(&ei, 0, sizeof ei);
        VariantInit(&rg[k]);
        if (FAILED(call_member(e->p, L"__lbeach_item", 2, "", &a, 1, &rg[k], &ei))) break;
    }
    if (fetched) *fetched = k;
    return k == celt ? S_OK : S_FALSE;
}
static HRESULT STDMETHODCALLTYPE pe_skip(IEnumVARIANT *This, ULONG celt) { penum *e = (penum *)This; e->at += (long)celt; if (e->at > e->n) { e->at = e->n; return S_FALSE; } return S_OK; }
static HRESULT STDMETHODCALLTYPE pe_reset(IEnumVARIANT *This) { ((penum *)This)->at = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE pe_clone(IEnumVARIANT *This, IEnumVARIANT **out) { penum *e = (penum *)This; *out = penum_new(e->p, e->at, e->n); return S_OK; }
static const IEnumVARIANTVtbl pe_vtbl = { pe_qi, pe_addref, pe_release, pe_next, pe_skip, pe_reset, pe_clone };
static HRESULT STDMETHODCALLTYPE px_invoke(IDispatch *This, DISPID id, REFIID riid, LCID lcid, WORD flags,
                                           DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *argerr)
{
    (void)riid; (void)lcid; (void)argerr;
    proxy *p = (proxy *)This;
    if (id == DISPID_NEWENUM) {
        VARIANT c; VariantInit(&c);
        HRESULT hr = call_member(p, L"__lbeach_count", 2, "", 0, 0, &c, ei);
        if (FAILED(hr)) return hr;
        long n = V_VT(&c) == VT_I4 ? V_I4(&c) : 0;
        VariantClear(&c);
        if (!res) return S_OK;
        VariantInit(res); V_VT(res) = VT_UNKNOWN; V_UNKNOWN(res) = (IUnknown *)penum_new(p, 0, n);
        return S_OK;
    }
    const WCHAR *name = id == DISPID_VALUE ? L"" : id >= 1000 && (unsigned)(id - 1000) < npnames ? pnames[id - 1000] : 0;
    if (!name) return DISP_E_MEMBERNOTFOUND;
    unsigned kind = (flags & DISPATCH_PROPERTYPUTREF) ? 8 : (flags & DISPATCH_PROPERTYPUT) ? 4 : (flags & DISPATCH_PROPERTYGET) ? 2 : 1;
    unsigned argc = dp ? dp->cArgs : 0;
    VARIANT *args = (VARIANT *)calloc(argc ? argc : 1, sizeof(VARIANT));
    for (unsigned i = 0; i < argc; i++) args[i] = dp->rgvarg[argc - 1 - i];
    HRESULT hr = call_member(p, name, kind, "", args, argc, res, ei);
    free(args);
    return hr;
}
static const IDispatchVtbl px_vtbl = { px_qi, px_addref, px_release, px_tic, px_ti, px_ids, px_invoke };
static IDispatch *proxy_of(unsigned long id, char **iids, int niids)   /* takes iids */
{
    proxy *p;
    for (p = proxies; p; p = p->next) if (p->id == id) break;
    if (p) { p->recv++; IDispatch_AddRef((IDispatch *)p); }
    else {
        p = (proxy *)calloc(1, sizeof *p);
        p->vtbl = &px_vtbl; p->refs = 1; p->id = id; p->recv = 1; p->next = proxies; proxies = p;
    }
    if (!p->iids && niids) { p->iids = iids; p->niids = niids; }
    else { for (int i = 0; i < niids; i++) free(iids[i]); free(iids); }
    return (IDispatch *)p;
}
static unsigned long proxy_id(IUnknown *u)
{
    for (proxy *p = proxies; p; p = p->next) {
        if ((IUnknown *)p == u) return p->id;
        for (struct tear *t = p->tears; t; t = t->next) if ((IUnknown *)t == u) return p->id;
    }
    return 0;
}

/* ---------------------------------------------------------------- the program's Implements Lib.IFace
 * COM asks an object of the program for an interface of a type library its class Implements (a SAX handler ...):
 * the host makes the vtable of that interface from the type library (registered in Wine), one small thunk for each
 * function (x86: stdcall; x64: the arguments in the registers spilled to their home), and each call goes to the
 * program with the name of the function and the IID: the procedure of the program that implements it (as
 * vb_comvt_call of com.c on Windows). A dual interface answers its IDispatch half the same way. */
typedef struct iface iface;
typedef struct pslot {
    iface *it;
    ITypeInfo *ti;                              /* the interface the function is in (its own or a base) */
    FUNCDESC *fd;
    BSTR name;
    unsigned kind;
    int off[32];                                /* where each parameter is, from `this` */
} pslot;
struct iface {
    IID iid; char siid[40];
    ITypeInfo *ti;                              /* the vtable interface */
    void **vtbl; int nslots;
    pslot *slots; int nps;
    iface *next;
};
typedef struct tear tear;
static iface *ifaces;

static void guid_str(REFIID g, char *out)
{
    sprintf(out, "{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", (unsigned long)g->Data1, g->Data2, g->Data3,
            g->Data4[0], g->Data4[1], g->Data4[2], g->Data4[3], g->Data4[4], g->Data4[5], g->Data4[6], g->Data4[7]);
}

/* a TYPEDESC without aliases and enums: what it really is; *iface_ti: the interface of a VT_USERDEFINED one */
static VARTYPE real_vt(ITypeInfo *ti, TYPEDESC *td, TYPEDESC **out, GUID *iface_guid)
{
    for (int depth = 0; depth < 8; depth++) {
        if (out) *out = td;
        if (td->vt != VT_USERDEFINED) return td->vt;
        ITypeInfo *r = 0; TYPEATTR *ta = 0; VARTYPE vt = VT_EMPTY;
        if (FAILED(ITypeInfo_GetRefTypeInfo(ti, td->hreftype, &r)) || !r) return VT_EMPTY;
        if (SUCCEEDED(ITypeInfo_GetTypeAttr(r, &ta)) && ta) {
            if (ta->typekind == TKIND_ENUM) vt = VT_I4;
            else if (ta->typekind == TKIND_INTERFACE || ta->typekind == TKIND_DISPATCH || ta->typekind == TKIND_COCLASS) {
                /* an interface that is an IDispatch (dual, a dispinterface): the pointer is the IDispatch to call */
                vt = ta->typekind == TKIND_DISPATCH || (ta->wTypeFlags & TYPEFLAG_FDISPATCHABLE) ? VT_DISPATCH : VT_UNKNOWN;
                if (iface_guid) *iface_guid = ta->guid;
                if (ta->typekind == TKIND_COCLASS && iface_guid) {   /* a coclass: its default interface */
                    for (UINT i = 0; i < ta->cImplTypes; i++) {
                        INT fl = 0; HREFTYPE h; ITypeInfo *d = 0; TYPEATTR *da = 0;
                        if (FAILED(ITypeInfo_GetImplTypeFlags(r, i, &fl)) || !(fl & IMPLTYPEFLAG_FDEFAULT) || (fl & IMPLTYPEFLAG_FSOURCE)) continue;
                        if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(r, i, &h)) && SUCCEEDED(ITypeInfo_GetRefTypeInfo(r, h, &d)) && d) {
                            if (SUCCEEDED(ITypeInfo_GetTypeAttr(d, &da)) && da) { *iface_guid = da->guid; ITypeInfo_ReleaseTypeAttr(d, da); }
                            ITypeInfo_Release(d);
                        }
                        break;
                    }
                }
            } else if (ta->typekind == TKIND_ALIAS) {
                static TYPEDESC keep[64]; static int nkeep;   /* (the alias's TYPEDESC outlives its TYPEATTR) */
                TYPEDESC *a = &keep[nkeep++ % 64]; *a = ta->tdescAlias;
                ITypeInfo_ReleaseTypeAttr(r, ta);
                VARTYPE x = real_vt(r, a, out, iface_guid);
                ITypeInfo_Release(r);
                return x;
            }
            ITypeInfo_ReleaseTypeAttr(r, ta);
        }
        ITypeInfo_Release(r);
        return vt;
    }
    return VT_EMPTY;
}
#ifndef _WIN64
static int x86_size(VARTYPE vt)
{
    switch (vt) {
    case VT_R8: case VT_DATE: case VT_CY: case VT_I8: case VT_UI8: return 8;
    case VT_VARIANT: case VT_DECIMAL: return 16;
    }
    return 4;
}
#endif
static int scalar_size(VARTYPE vt)
{
    switch (vt) {
    case VT_UI1: case VT_I1: return 1;
    case VT_I2: case VT_BOOL: case VT_UI2: return 2;
    case VT_R8: case VT_DATE: case VT_CY: case VT_I8: case VT_UI8: return 8;
    }
    return 4;
}

/* a parameter (p: where its value is) as a Variant the program gets (not owned: nothing to clear) */
static void arg_in(ITypeInfo *ti, TYPEDESC *td, void *p, VARIANT *v)
{
    VariantInit(v);
    TYPEDESC *rt;
    VARTYPE vt = real_vt(ti, td, &rt, 0);
    switch (vt) {
    case VT_I2: case VT_BOOL: v->vt = vt; v->iVal = *(SHORT *)p; return;
    case VT_UI1: v->vt = vt; v->bVal = *(BYTE *)p; return;
    case VT_I4: case VT_INT: case VT_HRESULT: v->vt = VT_I4; v->lVal = *(LONG *)p; return;
    case VT_ERROR: v->vt = VT_ERROR; v->lVal = *(LONG *)p; return;
    case VT_UI4: case VT_UINT: v->vt = VT_UI4; v->ulVal = *(ULONG *)p; return;
    case VT_R4: v->vt = vt; v->fltVal = *(FLOAT *)p; return;
    case VT_R8: case VT_DATE: v->vt = vt; v->dblVal = *(DOUBLE *)p; return;
    case VT_CY: v->vt = vt; v->cyVal = *(CY *)p; return;
    case VT_I8: v->vt = vt; v->llVal = *(LONGLONG *)p; return;
    case VT_BSTR: v->vt = vt; v->bstrVal = *(BSTR *)p; return;
    case VT_DISPATCH: case VT_UNKNOWN: v->vt = vt; v->punkVal = *(IUnknown **)p; return;
#ifdef _WIN64
    case VT_VARIANT: *v = **(VARIANT **)p; return;
    case VT_DECIMAL: v->decVal = **(DECIMAL **)p; v->vt = VT_DECIMAL; return;
#else
    case VT_VARIANT: *v = *(VARIANT *)p; return;
    case VT_DECIMAL: v->decVal = *(DECIMAL *)p; v->vt = VT_DECIMAL; return;
#endif
    case VT_SAFEARRAY: { VARTYPE et = real_vt(ti, rt->lptdesc, 0, 0); v->vt = (VARTYPE)(VT_ARRAY | et); v->parray = *(SAFEARRAY **)p; return; }
    case VT_PTR: {
        TYPEDESC *bt; GUID g;
        VARTYPE b = real_vt(ti, rt->lptdesc, &bt, &g);
        if ((b == VT_UNKNOWN || b == VT_DISPATCH) && bt->vt == VT_USERDEFINED) { v->vt = b; v->punkVal = *(IUnknown **)p; return; }   /* IFoo *: an object */
        void *q = *(void **)p;
        if (!q) return;
        if (b == VT_VARIANT) { v->vt = VT_BYREF | VT_VARIANT; v->pvarVal = (VARIANT *)q; return; }
        if (b == VT_PTR) {                      /* IFoo **: an object ByRef */
            VARTYPE bb = real_vt(ti, bt->lptdesc, 0, 0);
            if (bb == VT_UNKNOWN || bb == VT_DISPATCH) { v->vt = VT_BYREF | VT_UNKNOWN; v->ppunkVal = (IUnknown **)q; }
            return;
        }
        if (b == VT_SAFEARRAY) { VARTYPE et = real_vt(ti, bt->lptdesc, 0, 0); v->vt = (VARTYPE)(VT_BYREF | VT_ARRAY | et); v->pparray = (SAFEARRAY **)q; return; }
        if (b == VT_INT || b == VT_HRESULT) b = VT_I4;
        v->vt = (VARTYPE)(VT_BYREF | b); v->byref = q;
        return;
    }
    }
}
/* the value of the procedure into the [out, retval] parameter (out: where it goes) */
static void ret_out(ITypeInfo *ti, TYPEDESC *td, void *out, VARIANT *res)
{
    TYPEDESC *rt; GUID g; memset(&g, 0, sizeof g);
    VARTYPE vt = real_vt(ti, td, &rt, &g);
    if (!out) return;
    if (vt == VT_VARIANT) { *(VARIANT *)out = *res; VariantInit(res); return; }
    if (vt == VT_UNKNOWN || vt == VT_DISPATCH) {
        IUnknown *u = (res->vt == VT_UNKNOWN || res->vt == VT_DISPATCH) ? res->punkVal : 0, *q = 0;
        if (u) IUnknown_QueryInterface(u, rt->vt == VT_USERDEFINED ? &g : vt == VT_DISPATCH ? &IID_IDispatch : &IID_IUnknown, (void **)&q);
        *(IUnknown **)out = q;
        return;
    }
    if (vt == VT_SAFEARRAY) { if (res->vt & VT_ARRAY) { *(SAFEARRAY **)out = res->parray; res->vt = VT_EMPTY; } return; }
    VARIANT c; VariantInit(&c);
    if (vt == VT_INT || vt == VT_HRESULT) vt = VT_I4;
    if (FAILED(VariantChangeType(&c, res, 0, vt))) return;
    if (vt == VT_BSTR) { *(BSTR *)out = c.bstrVal; return; }
    if (vt == VT_DECIMAL) { *(DECIMAL *)out = c.decVal; return; }
    memcpy(out, &c.lVal, (size_t)scalar_size(vt));
}

/* our error as the HRESULT and IErrorInfo of a vtable call (VB6: 0x800A0000 | number) */
static HRESULT error_out(EXCEPINFO *ei)
{
    ICreateErrorInfo *ce = 0;
    if (SUCCEEDED(CreateErrorInfo(&ce)) && ce) {
        ICreateErrorInfo_SetSource(ce, ei->bstrSource); ICreateErrorInfo_SetDescription(ce, ei->bstrDescription);
        IErrorInfo *e = 0;
        if (SUCCEEDED(ICreateErrorInfo_QueryInterface(ce, &IID_IErrorInfo, (void **)&e)) && e) { SetErrorInfo(0, e); IErrorInfo_Release(e); }
        ICreateErrorInfo_Release(ce);
    }
    SysFreeString(ei->bstrSource); SysFreeString(ei->bstrDescription); SysFreeString(ei->bstrHelpFile);
    return ei->scode ? ei->scode : E_FAIL;
}

/* a function of the vtable: base points at `this`, then the parameters as the convention placed them */
static HRESULT __cdecl slot_call(pslot *s, char *base)
{
    tear *t = *(tear **)base;
    FUNCDESC *fd = s->fd;
    int n = fd->cParams, nret = n && (fd->lprgelemdescParam[n - 1].paramdesc.wParamFlags & PARAMFLAG_FRETVAL) ? 1 : 0;
    int argc = n - nret;
    if (n > 32) return E_NOTIMPL;
    VARIANT args[32];
    for (int i = 0; i < argc; i++) arg_in(s->ti, &fd->lprgelemdescParam[i].tdesc, base + s->off[i], &args[i]);
    if (trace) { char a[256]; WideCharToMultiByte(CP_UTF8, 0, s->name, -1, a, sizeof a, 0, 0); TRACE("vtable %s.%s\n", s->it->siid, a); }
    VARIANT res; VariantInit(&res);
    EXCEPINFO ei; memset(&ei, 0, sizeof ei);
    HRESULT hr = call_member(t->owner, s->name, s->kind, s->it->siid, args, (unsigned)argc, &res, &ei);
    if (hr == DISP_E_EXCEPTION) hr = error_out(&ei);
    else if (SUCCEEDED(hr) && nret) {
        TYPEDESC *td = &fd->lprgelemdescParam[n - 1].tdesc;
        if (td->vt == VT_PTR) ret_out(s->ti, td->lptdesc, *(void **)(base + s->off[n - 1]), &res);
    }
    VariantClear(&res);
    return hr;
}

/* the IUnknown and IDispatch halves of a tear-off */
static HRESULT STDMETHODCALLTYPE tq_qi(tear *t, REFIID riid, void **pv)
{
    if (IsEqualGUID(riid, &t->it->iid)) { *pv = t; IDispatch_AddRef((IDispatch *)t->owner); return S_OK; }
    return px_qi((IDispatch *)t->owner, riid, pv);
}
static ULONG STDMETHODCALLTYPE tq_addref(tear *t) { return px_addref((IDispatch *)t->owner); }
static ULONG STDMETHODCALLTYPE tq_release(tear *t) { return px_release((IDispatch *)t->owner); }
static HRESULT STDMETHODCALLTYPE tq_tic(tear *t, UINT *n) { (void)t; *n = 1; return S_OK; }
static HRESULT STDMETHODCALLTYPE tq_ti(tear *t, UINT i, LCID l, ITypeInfo **ti)
{ (void)i; (void)l; *ti = t->it->ti; ITypeInfo_AddRef(*ti); return S_OK; }
static HRESULT STDMETHODCALLTYPE tq_ids(tear *t, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *ids)
{ (void)r; (void)l; return ITypeInfo_GetIDsOfNames(t->it->ti, n, c, ids); }
static HRESULT STDMETHODCALLTYPE tq_invoke(tear *t, DISPID id, REFIID riid, LCID lcid, WORD flags,
                                           DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *argerr)
{
    (void)riid; (void)lcid; (void)argerr;
    int put_ = (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0;
    for (int i = 0; i < t->it->nps; i++) {
        pslot *s = &t->it->slots[i];
        if (s->fd->memid != id || put_ != (s->fd->invkind == INVOKE_PROPERTYPUT || s->fd->invkind == INVOKE_PROPERTYPUTREF)) continue;
        unsigned argc = dp ? dp->cArgs : 0;
        VARIANT *args = (VARIANT *)calloc(argc ? argc : 1, sizeof(VARIANT));
        for (unsigned k = 0; k < argc; k++) args[k] = dp->rgvarg[argc - 1 - k];
        HRESULT hr = call_member(t->owner, s->name, s->kind, t->it->siid, args, argc, res, ei);
        free(args);
        return hr;
    }
    return DISP_E_MEMBERNOTFOUND;
}

/* the thunk of a slot: `this` and the parameters where slot_call finds them, then slot_call */
static unsigned char *thunk(unsigned char *c, pslot *s, int nbytes, const VARTYPE *vts)
{
    void *fn = (void *)slot_call;
#ifdef _WIN64
    static const unsigned char gp[4][5] = { { 0x48, 0x89, 0x4C, 0x24, 0x08 }, { 0x48, 0x89, 0x54, 0x24, 0x10 },
                                            { 0x4C, 0x89, 0x44, 0x24, 0x18 }, { 0x4C, 0x89, 0x4C, 0x24, 0x20 } };
    for (int k = 0; k < 4; k++) {               /* the four registers to their home (a float: its xmm) */
        VARTYPE vt = k ? vts[k - 1] : VT_UNKNOWN;
        if (k && (vt == VT_R4 || vt == VT_R8 || vt == VT_DATE)) {
            *c++ = vt == VT_R4 ? 0xF3 : 0xF2; *c++ = 0x0F; *c++ = 0x11; *c++ = (unsigned char)(0x44 | (k << 3)); *c++ = 0x24;
            *c++ = (unsigned char)(8 + 8 * k);
        } else { memcpy(c, gp[k], 5); c += 5; }
    }
    static const unsigned char lea_rdx[] = { 0x48, 0x8D, 0x54, 0x24, 0x08 };
    memcpy(c, lea_rdx, 5); c += 5;
    *c++ = 0x48; *c++ = 0xB9; memcpy(c, &s, 8); c += 8;            /* mov rcx, s */
    *c++ = 0x48; *c++ = 0xB8; memcpy(c, &fn, 8); c += 8;           /* mov rax, slot_call */
    static const unsigned char tail[] = { 0x48, 0x83, 0xEC, 0x28, 0xFF, 0xD0, 0x48, 0x83, 0xC4, 0x28, 0xC3 };
    memcpy(c, tail, sizeof tail); c += sizeof tail;               /* sub rsp,40; call rax; add rsp,40; ret */
    (void)nbytes;
#else
    (void)vts;
    static const unsigned char head[] = { 0x8D, 0x44, 0x24, 0x04, 0x50 };   /* lea eax,[esp+4]; push eax */
    memcpy(c, head, sizeof head); c += sizeof head;
    *c++ = 0x68; memcpy(c, &s, 4); c += 4;                         /* push s */
    *c++ = 0xB8; memcpy(c, &fn, 4); c += 4;                        /* mov eax, slot_call */
    static const unsigned char call[] = { 0xFF, 0xD0, 0x83, 0xC4, 0x08 };   /* call eax; add esp, 8 */
    memcpy(c, call, sizeof call); c += sizeof call;
    *c++ = 0xC2; unsigned short nb = (unsigned short)nbytes; memcpy(c, &nb, 2); c += 2;   /* ret nbytes */
#endif
    return c;
}

/* the functions of an interface and of its bases (not IUnknown / IDispatch), into the slots */
static void collect(iface *it, ITypeInfo *ti, int *dual)
{
    TYPEATTR *ta = 0;
    if (FAILED(ITypeInfo_GetTypeAttr(ti, &ta)) || !ta) return;
    if (IsEqualGUID(&ta->guid, &IID_IDispatch)) { *dual = 1; ITypeInfo_ReleaseTypeAttr(ti, ta); return; }
    if (IsEqualGUID(&ta->guid, &IID_IUnknown)) { ITypeInfo_ReleaseTypeAttr(ti, ta); return; }
    for (UINT i = 0; i < ta->cImplTypes; i++) {
        HREFTYPE h; ITypeInfo *b = 0;
        if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(ti, i, &h)) && SUCCEEDED(ITypeInfo_GetRefTypeInfo(ti, h, &b)) && b) {
            collect(it, b, dual); ITypeInfo_Release(b);
        }
    }
    for (UINT f = 0; f < ta->cFuncs; f++) {
        FUNCDESC *fd = 0;
        if (FAILED(ITypeInfo_GetFuncDesc(ti, f, &fd)) || !fd) continue;
        it->slots = (pslot *)realloc(it->slots, sizeof *it->slots * (size_t)(it->nps + 1));
        pslot *s = &it->slots[it->nps++];
        memset(s, 0, sizeof *s);
        s->it = it; s->ti = ti; ITypeInfo_AddRef(ti); s->fd = fd;
        UINT got = 0;
        ITypeInfo_GetNames(ti, fd->memid, &s->name, 1, &got);
        if (!got) s->name = SysAllocString(L"");
        s->kind = fd->invkind == INVOKE_PROPERTYGET ? 2 : fd->invkind == INVOKE_PROPERTYPUT ? 4 : fd->invkind == INVOKE_PROPERTYPUTREF ? 8 : 1;
    }
    ITypeInfo_ReleaseTypeAttr(ti, ta);
}

/* the type information of an interface: through its type library in the registry of Wine */
static ITypeInfo *iface_info(REFIID riid)
{
    char s[40]; guid_str(riid, s);
    char key[128]; sprintf(key, "Interface\\%s\\TypeLib", s);
    HKEY k;
    if (RegOpenKeyExA(HKEY_CLASSES_ROOT, key, 0, KEY_READ, &k)) return 0;
    char lib[64] = "", ver[32] = "";
    DWORD n = sizeof lib;
    RegQueryValueExA(k, 0, 0, 0, (BYTE *)lib, &n);
    n = sizeof ver;
    RegQueryValueExA(k, "Version", 0, 0, (BYTE *)ver, &n);
    RegCloseKey(k);
    WCHAR wl[64]; MultiByteToWideChar(CP_ACP, 0, lib, -1, wl, 64);
    GUID lg; unsigned maj = 1, min = 0;
    if (FAILED(CLSIDFromString(wl, &lg))) return 0;
    sscanf(ver, "%x.%x", &maj, &min);
    ITypeLib *tl = 0; ITypeInfo *ti = 0;
    if (FAILED(LoadRegTypeLib(&lg, (WORD)maj, (WORD)min, 0, &tl)) || !tl) return 0;
    if (FAILED(ITypeLib_GetTypeInfoOfGuid(tl, riid, &ti))) ti = 0;
    ITypeLib_Release(tl);
    if (ti) {                                   /* a dual dispinterface: its vtable half */
        TYPEATTR *ta = 0; HREFTYPE h; ITypeInfo *v = 0;
        if (SUCCEEDED(ITypeInfo_GetTypeAttr(ti, &ta)) && ta) {
            int disp = ta->typekind == TKIND_DISPATCH && (ta->wTypeFlags & TYPEFLAG_FDUAL);
            ITypeInfo_ReleaseTypeAttr(ti, ta);
            if (disp && SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(ti, (UINT)-1, &h)) && SUCCEEDED(ITypeInfo_GetRefTypeInfo(ti, h, &v)) && v) {
                ITypeInfo_Release(ti); ti = v;
            }
        }
    }
    return ti;
}

static iface *iface_of(REFIID riid)
{
    for (iface *it = ifaces; it; it = it->next) if (IsEqualGUID(&it->iid, riid)) return it;
    ITypeInfo *ti = iface_info(riid);
    if (!ti) { if (trace) { char s[40]; guid_str(riid, s); TRACE("no type information of %s\n", s); } return 0; }
    iface *it = (iface *)calloc(1, sizeof *it);
    it->iid = *riid; guid_str(riid, it->siid); it->ti = ti;
    int dual = 0;
    collect(it, ti, &dual);
    int max = dual ? 7 : 3;
    for (int i = 0; i < it->nps; i++) { int k = (int)(it->slots[i].fd->oVft / (SHORT)sizeof(void *)) + 1; if (k > max) max = k; }
    it->nslots = max;
    it->vtbl = (void **)calloc((size_t)max, sizeof(void *));
    it->vtbl[0] = (void *)tq_qi; it->vtbl[1] = (void *)tq_addref; it->vtbl[2] = (void *)tq_release;
    if (dual) { it->vtbl[3] = (void *)tq_tic; it->vtbl[4] = (void *)tq_ti; it->vtbl[5] = (void *)tq_ids; it->vtbl[6] = (void *)tq_invoke; }
    unsigned char *code = (unsigned char *)VirtualAlloc(0, (size_t)(it->nps ? it->nps : 1) * 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    unsigned char *c = code;
    for (int i = 0; i < it->nps && code; i++) {
        pslot *s = &it->slots[i];
        int slot = s->fd->oVft / (SHORT)sizeof(void *);
        if (slot < (dual ? 7 : 3) || slot >= max || s->fd->cParams > 32) continue;
        VARTYPE vts[32] = { 0 }; int at = (int)sizeof(void *);
        for (int k = 0; k < s->fd->cParams; k++) {
            vts[k] = real_vt(s->ti, &s->fd->lprgelemdescParam[k].tdesc, 0, 0);
            s->off[k] = at;
#ifdef _WIN64
            at += 8;
#else
            at += x86_size(vts[k]);
#endif
        }
        it->vtbl[slot] = c;
        c = thunk(c, s, at, vts);
    }
    if (code) FlushInstructionCache(GetCurrentProcess(), code, (size_t)(c - code));
    it->next = ifaces; ifaces = it;
    TRACE("vtable of %s: %d functions%s\n", it->siid, it->nps, dual ? " (dual)" : "");
    return it;
}

static void *tear_of(proxy *p, REFIID riid)
{
    char s[40]; guid_str(riid, s);
    int i;
    for (i = 0; i < p->niids; i++) if (!_stricmp(p->iids[i], s)) break;
    if (i == p->niids) return 0;
    for (tear *t = p->tears; t; t = t->next) if (IsEqualGUID(&t->it->iid, riid)) return t;
    iface *it = iface_of(riid);
    if (!it) return 0;
    tear *t = (tear *)calloc(1, sizeof *t);
    t->vtbl = it->vtbl; t->owner = p; t->it = it;
    t->next = p->tears; p->tears = t;
    return t;
}

/* ---------------------------------------------------------------- the main loop */
static void serve(qmsg *m);

/* ask the program (EVENT, CALL) and serve what it asks meanwhile, until its answer; ByRef values back into args */
static int call_program(unsigned type, wbuf *req, VARIANT *ret, VARIANT *args, unsigned argc, EXCEPINFO *ei, HRESULT *hr)
{
    put_u32(req, argc);
    for (unsigned i = 0; i < argc; i++) put_var(req, &args[i]);
    send_msg(type, req);
    for (;;) {
        qmsg *m = next_msg();
        if (m->type == CH_RET) {
            rbuf r = { m->p, m->n, 0, 0 };
            VARIANT v; get_var(&r, &v);
            if (ret) *ret = v; else VariantClear(&v);
            unsigned long n = get_u32(&r);
            for (unsigned long i = 0; i < n && !r.bad; i++) {
                if (r.pos + 2 <= r.n && r.p[r.pos] == 0xFF && r.p[r.pos + 1] == 0xFF) { r.pos += 2; continue; }   /* not changed */
                VARIANT nv; get_var(&r, &nv);
                VARIANT *a = i < argc ? &args[i] : 0;
                if (a && (a->vt & VT_BYREF)) {
                    if (a->vt == (VT_BYREF | VT_VARIANT)) { VariantClear(a->pvarVal); *a->pvarVal = nv; continue; }
                    VARIANT c; VariantInit(&c);
                    if (SUCCEEDED(VariantChangeType(&c, &nv, 0, (VARTYPE)(a->vt & ~VT_BYREF)))) {
                        switch (a->vt & ~VT_BYREF) {
                        case VT_I2: *a->piVal = c.iVal; break;
                        case VT_I4: *a->plVal = c.lVal; break;
                        case VT_R4: *a->pfltVal = c.fltVal; break;
                        case VT_R8: *a->pdblVal = c.dblVal; break;
                        case VT_BOOL: *a->pboolVal = c.boolVal; break;
                        case VT_UI1: *a->pbVal = c.bVal; break;
                        case VT_CY: *a->pcyVal = c.cyVal; break;
                        case VT_DATE: *a->pdate = c.date; break;
                        case VT_BSTR: SysFreeString(*a->pbstrVal); *a->pbstrVal = c.bstrVal; c.vt = VT_EMPTY; break;
                        case VT_UNKNOWN: case VT_DISPATCH:
                            if (*a->ppunkVal) IUnknown_Release(*a->ppunkVal);
                            *a->ppunkVal = c.punkVal; c.vt = VT_EMPTY; break;
                        }
                    }
                    VariantClear(&c);
                }
                VariantClear(&nv);
            }
            free(m->p); free(m);
            *hr = S_OK;
            return 1;
        }
        if (m->type == CH_ERR) {
            rbuf r = { m->p, m->n, 0, 0 };
            HRESULT h = (HRESULT)get_u32(&r); long num = (long)get_u32(&r);
            char *src = get_str(&r), *desc = get_str(&r);
            if (ei) {                           /* (as ccw_invoke of com.c) */
                memset(ei, 0, sizeof *ei);
                ei->scode = num > 0 && num < 65536 ? (HRESULT)(0x800A0000u | (unsigned)num) : (num ? (HRESULT)num : h);
                WCHAR *ws = wide(src), *wd = wide(desc);
                ei->bstrSource = SysAllocString(ws); ei->bstrDescription = SysAllocString(wd);
                free(ws); free(wd);
                *hr = DISP_E_EXCEPTION;
            } else *hr = h ? h : E_FAIL;
            free(src); free(desc); free(m->p); free(m);
            return 0;
        }
        serve(m);
    }
}

static void quit(void)
{
    for (unsigned i = 0; i < nactives; i++) RevokeActiveObject(actives[i].cookie, 0);   /* (RegisterActiveObject) */
    for (unsigned i = 0; i < nobjs; i++) if (objs[i].d) drop(&objs[i]);   /* a server of its own (Excel) ends too */
    CoUninitialize();
    ExitProcess(0);
}

static void serve(qmsg *m)
{
    rbuf r = { m->p, m->n, 0, 0 };
    switch (m->type) {
    case CH_CREATE: do_create(&r); break;
    case CH_GETOBJ: do_getobj(&r); break;
    case CH_REGACTIVE: do_regactive(&r); break;
    case CH_REVOKE: do_revoke(&r); break;
    case CH_INVOKE: do_invoke(&r); break;
    case CH_ENUM: do_enum(&r); break;
    case CH_ADVISE: do_advise(&r); break;
    case CH_QI: {                               /* TypeOf x Is Lib.IFace */
        hobj *o = obj_of(get_u32(&r));
        char *si = get_str(&r);
        WCHAR *w = wide(si); IID g; IUnknown *u = 0;
        int yes = o && SUCCEEDED(CLSIDFromString(w, &g)) && SUCCEEDED(IDispatch_QueryInterface(o->d, &g, (void **)&u)) && u;
        if (u) IUnknown_Release(u);
        free(w); free(si);
        wbuf b = { 0 }; put_u16(&b, VT_BOOL); { SHORT x = yes ? -1 : 0; put(&b, &x, 2); } put_u32(&b, 0);
        send_msg(CH_RET, &b); free(b.p);
        break;
    }
    case CH_PICBITS: {                          /* Set UserControl.Picture = RC6's Srf.Picture of a program on Linux */
        hobj *o = obj_of(get_u32(&r));
        int w = 0, h = 0;
        unsigned *px = o ? picbits_render((IUnknown *)o->d, &w, &h) : 0;
        VARIANT v; VariantInit(&v);
        if (px) {
            SAFEARRAY *sa = SafeArrayCreateVector(VT_I4, 0, (ULONG)(2 + (size_t)w * h));
            LONG *d = 0;
            if (sa && SUCCEEDED(SafeArrayAccessData(sa, (void **)&d))) {
                d[0] = w; d[1] = h; memcpy(d + 2, px, (size_t)w * h * 4);
                SafeArrayUnaccessData(sa);
                v.vt = VT_ARRAY | VT_I4; v.parray = sa;
            }
            free(px);
        }
        wbuf b = { 0 }; put_var(&b, &v); put_u32(&b, 0);
        send_msg(CH_RET, &b); free(b.p);
        VariantClear(&v);
        break;
    }
    case CH_UNADVISE: {
        hobj *o = obj_of(get_u32(&r));
        if (o) unadvise(o);
        send_empty();
        break;
    }
    case CH_RELEASE: {
        unsigned long id = get_u32(&r), n = get_u32(&r);
        hobj *o = obj_of(id);
        if (o) { o->sent = o->sent > n ? o->sent - n : 0; if (!o->sent) drop(o); }
        break;
    }
    case CH_BYE: free(m->p); free(m); quit(); break;
    default: break;
    }
    free(m->p); free(m);
}

int main(void)
{
    trace = getenv("VBRT_TRACE") != 0;
    /* the pipes are the program's alone: what an object prints goes to stderr, what it reads finds nothing */
    fd_in = _dup(0); fd_out = _dup(1);
    _setmode(fd_in, _O_BINARY); _setmode(fd_out, _O_BINARY);
    _dup2(2, 1);
    int nul = _open("NUL", _O_RDONLY);
    if (nul >= 0) { _dup2(nul, 0); _close(nul); }
    SetStdHandle(STD_OUTPUT_HANDLE, GetStdHandle(STD_ERROR_HANDLE));
    if (FAILED(OleInitialize(0))) CoInitializeEx(0, COINIT_APARTMENTTHREADED);
    InitializeCriticalSection(&qlock);
    qevent = CreateEventW(0, FALSE, FALSE, 0);
    CreateThread(0, 0, reader, 0, 0, 0);
    TRACE("ready\n");
    for (;;) serve(next_msg());
}
