/* lbdisperr.dll - a COM object (IDispatch, no type information) for the tests c_hrerr and c_case of LinBASIC Studio:
 * it fails its calls in the ways a server can (an HRESULT, DISP_E_EXCEPTION with the EXCEPINFO filled in one way or
 * another, IErrorInfo) and it tells the names GetIDsOfNames received, as they came (case-sensitive), so that what
 * VB6 makes of each one can be compared with what a LinBASIC program makes of it.
 *   ProgID LbDispErr.Probe, CLSID {6C1B5E20-7D3A-4C55-9E61-0B8F3A2D4C71}; registered per user (reg.bat)
 * Members (GetIDsOfNames; any other name gets an id of its own and its call returns the name it came with):
 *   Fail kind, code, desc, src, helpfile, helpcontext   (Null: no text); FailN (N 2..999): the same with DISPID N
 *     kind 0: returns code (SetErrorInfo(0, 0) first)           kind 1: DISP_E_EXCEPTION, scode = code
 *     kind 2: DISP_E_EXCEPTION, wCode = code, scode 0           kind 3: DISP_E_EXCEPTION, deferred fill-in (scode)
 *     kind 4: returns code with an IErrorInfo (desc, src ...)   kind 5: DISP_E_EXCEPTION, scode = code, wCode 1004
 *     kind 6: as 4, but ISupportErrorInfo answers S_FALSE       kind 7: DISP_E_EXCEPTION scode = code + an IErrorInfo
 *     kind 8: returns code, the EXCEPINFO filled in anyway      kind 9: as 4, without ISupportErrorInfo
 *   NameLog: the names received so far ("," between them)    ResetLog: clears it
 *   QiLog: the QueryInterface / InterfaceSupportsErrorInfo calls since the last QiLog
 *   ErrState: the error info of the thread (GetErrorInfo: "none" or its description)
 *   a name that starts with "nope" (any case): DISP_E_UNKNOWNNAME; "Gid" + 8 hex digits: GetIDsOfNames fails with it;
 *   "Gie" + 8 hex digits: the same with an IErrorInfo set. Named arguments of Fail: its parameter names above
 * Build: build.sh (mingw-w64: lbdisperr32.dll and lbdisperr64.dll). Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later. */
#define COBJMACROS
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <stddef.h>
#include <wchar.h>

static const CLSID CLSID_Probe = { 0x6C1B5E20, 0x7D3A, 0x4C55, { 0x9E, 0x61, 0x0B, 0x8F, 0x3A, 0x2D, 0x4C, 0x71 } };
static LONG g_locks;
static WCHAR g_log[8192];
static WCHAR *g_names[256];
static int g_nnames;
static int g_nosei;                                     /* kind 6: ISupportErrorInfo says S_FALSE; 9: no such interface */
static WCHAR g_qilog[4096];                             /* QueryInterface / InterfaceSupportsErrorInfo calls (QiLog) */
static HRESULT g_dsc; static BSTR g_dd, g_ds, g_dh; static DWORD g_dctx;   /* kind 3: the deferred fill-in */

typedef struct { IDispatch disp; ISupportErrorInfo sei; LONG refs; } Probe;
#define FROM_SEI(p) ((Probe *)((char *)(p) - offsetof(Probe, sei)))

static void log_name(const WCHAR *n)
{
    size_t l = wcslen(g_log);
    if (l + wcslen(n) + 2 >= sizeof g_log / sizeof g_log[0]) return;
    if (l) wcscat(g_log, L",");
    wcscat(g_log, n);
}

static void log_iid(const WCHAR *what, REFIID riid)
{
    WCHAR g[40];
    const WCHAR *n = IsEqualIID(riid, &IID_IUnknown) ? L"IUnknown" : IsEqualIID(riid, &IID_IDispatch) ? L"IDispatch"
                   : IsEqualIID(riid, &IID_ISupportErrorInfo) ? L"ISupportErrorInfo" : IsEqualIID(riid, &IID_NULL) ? L"" : 0;
    if (!n) { StringFromGUID2(riid, g, 40); n = g; }
    size_t l = wcslen(g_qilog);
    if (l + wcslen(what) + wcslen(n) + 4 >= sizeof g_qilog / sizeof g_qilog[0]) return;
    if (l) wcscat(g_qilog, L" ");
    wcscat(g_qilog, what); wcscat(g_qilog, L":"); wcscat(g_qilog, n);
}

static HRESULT STDMETHODCALLTYPE P_QI(IDispatch *This, REFIID riid, void **pp)
{
    Probe *p = (Probe *)This;
    log_iid(L"QI", riid);
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IDispatch)) *pp = &p->disp;
    else if (IsEqualIID(riid, &IID_ISupportErrorInfo) && g_nosei != 2) *pp = &p->sei;
    else { *pp = 0; return E_NOINTERFACE; }
    InterlockedIncrement(&p->refs);
    return S_OK;
}
static ULONG STDMETHODCALLTYPE P_AddRef(IDispatch *This) { return (ULONG)InterlockedIncrement(&((Probe *)This)->refs); }
static ULONG STDMETHODCALLTYPE P_Release(IDispatch *This)
{
    Probe *p = (Probe *)This;
    LONG r = InterlockedDecrement(&p->refs);
    if (!r) { HeapFree(GetProcessHeap(), 0, p); InterlockedDecrement(&g_locks); }
    return (ULONG)r;
}
/* type information (TypeInfoMode n): 0 none, 1 a count of 1 but GetTypeInfo fails, 2 one made by CreateDispTypeInfo
   (the member Fail) */
static int g_timode;
static HRESULT STDMETHODCALLTYPE P_GetTypeInfoCount(IDispatch *This, UINT *n)
{ (void)This; log_iid(L"TIC", &IID_NULL); *n = g_timode ? 1 : 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE P_GetTypeInfo(IDispatch *This, UINT i, LCID l, ITypeInfo **t)
{
    (void)This; (void)l;
    log_iid(L"TI", &IID_NULL);
    *t = 0;
    if (!i && g_timode >= 3) {                          /* (a type library's): 3 stdole2's Font (dispinterface), 4
                                                           scrrun's IDictionary (dual: its dispatch part), 5 the same,
                                                           its vtable part, 6 msxml3's XMLDOMDocumentEvents
                                                           (dispinterface), 7 stdole2's IFont (interface, not dual),
                                                           8 scrrun's coclass Dictionary */
        static const GUID font = { 0xBEF6E003, 0xA874, 0x101A, { 0x8B, 0xBA, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } };
        static const GUID ifont = { 0xBEF6E002, 0xA874, 0x101A, { 0x8B, 0xBA, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } };
        static const GUID dict = { 0x42C642C1, 0x97E1, 0x11CF, { 0x97, 0x8F, 0x00, 0xA0, 0x24, 0x63, 0xE0, 0x6F } };
        static const GUID cdict = { 0xEE09B103, 0x97E0, 0x11CF, { 0x97, 0x8F, 0x00, 0xA0, 0x24, 0x63, 0xE0, 0x6F } };
        static const GUID xev = { 0x3EFAA427, 0x272F, 0x11D2, { 0x83, 0x6F, 0x00, 0x00, 0xF8, 0x7A, 0x77, 0x82 } };
        const WCHAR *lib = g_timode == 3 || g_timode == 7 ? L"stdole2.tlb" : g_timode == 6 ? L"msxml3.dll" : L"scrrun.dll";
        const GUID *g = g_timode == 3 ? &font : g_timode == 7 ? &ifont : g_timode == 6 ? &xev : g_timode == 8 ? &cdict : &dict;
        ITypeLib *tl = 0;
        HRESULT hr = LoadTypeLib(lib, &tl);
        if (FAILED(hr)) return hr;
        hr = ITypeLib_GetTypeInfoOfGuid(tl, g, t);
        ITypeLib_Release(tl);
        if (SUCCEEDED(hr) && g_timode == 5) {
            HREFTYPE r; ITypeInfo *v = 0;
            if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(*t, -1, &r)) && SUCCEEDED(ITypeInfo_GetRefTypeInfo(*t, r, &v)))
            { ITypeInfo_Release(*t); *t = v; }
        }
        return hr;
    }
    if (i || g_timode != 2) return g_timode ? E_NOTIMPL : DISP_E_BADINDEX;
    static PARAMDATA pd[6] = { { L"kind", VT_VARIANT }, { L"code", VT_VARIANT }, { L"desc", VT_VARIANT },
                               { L"src", VT_VARIANT }, { L"helpfile", VT_VARIANT }, { L"helpcontext", VT_VARIANT } };
    static METHODDATA md[1] = { { L"Fail", pd, 1, 0, CC_STDCALL, 6, DISPATCH_METHOD, VT_VARIANT } };
    static INTERFACEDATA id = { md, 1 };
    return CreateDispTypeInfo(&id, LOCALE_SYSTEM_DEFAULT, t);
}

static void set_errinfo(BSTR d, BSTR s, BSTR h, DWORD ctx);
static const WCHAR *const pnames[6] = { L"kind", L"code", L"desc", L"src", L"helpfile", L"helpcontext" };

static HRESULT STDMETHODCALLTYPE P_GetIDsOfNames(IDispatch *This, REFIID riid, LPOLESTR *names, UINT c, LCID lcid, DISPID *ids)
{
    (void)This; (void)riid; (void)lcid;
    HRESULT hr = S_OK;
    for (UINT k = 1; k < c; k++) {                      /* the names of the parameters of Fail (named arguments) */
        ids[k] = DISPID_UNKNOWN;
        for (int j = 0; j < 6; j++) if (!_wcsicmp(names[k], pnames[j])) ids[k] = j;
        if (ids[k] == DISPID_UNKNOWN) hr = DISP_E_UNKNOWNNAME;
    }
    if (!c) return S_OK;
    const WCHAR *n = names[0];
    log_name(n);
    if (!wcsncmp(n, L"Gie", 3) && wcslen(n) == 11) {   /* as Gid, with an IErrorInfo set */
        BSTR d = SysAllocString(L"Gid info"), s = SysAllocString(L"Gid.Src");
        SetErrorInfo(0, 0); set_errinfo(d, s, 0, 0);
        SysFreeString(d); SysFreeString(s);
        ids[0] = DISPID_UNKNOWN; return (HRESULT)wcstoul(n + 3, 0, 16);
    }
    if (!_wcsnicmp(n, L"nope", 4)) { ids[0] = DISPID_UNKNOWN; return DISP_E_UNKNOWNNAME; }
    if (!wcsncmp(n, L"Gid", 3) && wcslen(n) == 11) { ids[0] = DISPID_UNKNOWN; return (HRESULT)wcstoul(n + 3, 0, 16); }
    if (!wcscmp(n, L"Fail")) ids[0] = 1;
    else if (!wcsncmp(n, L"Fail", 4) && n[4] >= '1' && n[4] <= '9' && wcslen(n) <= 7) ids[0] = (DISPID)wcstol(n + 4, 0, 10);
    else if (!wcscmp(n, L"NameLog")) ids[0] = 0x7001;
    else if (!wcscmp(n, L"ResetLog")) ids[0] = 0x7002;
    else if (!wcscmp(n, L"QiLog")) ids[0] = 0x7003;
    else if (!wcscmp(n, L"ErrState")) ids[0] = 0x7004;
    else if (!wcscmp(n, L"TypeInfoMode")) ids[0] = 0x7005;
    else {
        int i;
        for (i = 0; i < g_nnames; i++) if (!wcscmp(g_names[i], n)) break;
        if (i == g_nnames) {
            if (g_nnames == 256) return E_OUTOFMEMORY;
            g_names[g_nnames] = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, (wcslen(n) + 1) * sizeof(WCHAR));
            wcscpy(g_names[g_nnames++], n);
        }
        ids[0] = 0x8000 + i;
    }
    return hr;
}

static VARIANT *arg_at(DISPPARAMS *dp, UINT i)        /* the i-th argument (from the first; named ones too) */
{
    UINT npos = dp->cArgs - dp->cNamedArgs;
    for (UINT j = 0; j < dp->cNamedArgs; j++) if (dp->rgdispidNamedArgs[j] == (DISPID)i) return &dp->rgvarg[j];
    return i < npos ? &dp->rgvarg[dp->cArgs - 1 - i] : 0;
}
static BSTR arg_str(DISPPARAMS *dp, UINT i)            /* the i-th argument (from the first) as a text, Null: 0 */
{
    VARIANT v, *a = arg_at(dp, i); VariantInit(&v);
    if (!a || FAILED(VariantCopyInd(&v, a))) return 0;
    if (v.vt == VT_NULL || v.vt == VT_ERROR || v.vt == VT_EMPTY) { VariantClear(&v); return 0; }
    if (FAILED(VariantChangeType(&v, &v, 0, VT_BSTR))) { VariantClear(&v); return 0; }
    return v.bstrVal;
}
static LONG arg_long(DISPPARAMS *dp, UINT i)
{
    VARIANT v, *a = arg_at(dp, i); VariantInit(&v);
    if (!a || FAILED(VariantCopyInd(&v, a))) return 0;
    if (FAILED(VariantChangeType(&v, &v, 0, VT_I4))) { VariantClear(&v); return 0; }
    return v.lVal;
}

static HRESULT STDMETHODCALLTYPE deferred(EXCEPINFO *ei)
{
    ei->scode = g_dsc;
    ei->bstrDescription = g_dd; ei->bstrSource = g_ds; ei->bstrHelpFile = g_dh; ei->dwHelpContext = g_dctx;
    g_dd = g_ds = g_dh = 0;
    ei->pfnDeferredFillIn = 0;
    return S_OK;
}

static void set_errinfo(BSTR d, BSTR s, BSTR h, DWORD ctx)
{
    ICreateErrorInfo *c = 0; IErrorInfo *e = 0;
    if (FAILED(CreateErrorInfo(&c)) || !c) return;
    if (d) ICreateErrorInfo_SetDescription(c, d);
    if (s) ICreateErrorInfo_SetSource(c, s);
    if (h) ICreateErrorInfo_SetHelpFile(c, h);
    ICreateErrorInfo_SetHelpContext(c, ctx);
    if (SUCCEEDED(ICreateErrorInfo_QueryInterface(c, &IID_IErrorInfo, (void **)&e)) && e) { SetErrorInfo(0, e); IErrorInfo_Release(e); }
    ICreateErrorInfo_Release(c);
}

static HRESULT STDMETHODCALLTYPE P_Invoke(IDispatch *This, DISPID id, REFIID riid, LCID lcid, WORD flags,
                                          DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *argerr)
{
    (void)This; (void)riid; (void)lcid; (void)argerr;
    g_nosei = 0;
    if (id == 0x7001) { if (res) { res->vt = VT_BSTR; res->bstrVal = SysAllocString(g_log); } return S_OK; }
    if (id == 0x7002) { g_log[0] = 0; return S_OK; }
    if (id == 0x7005) { g_timode = (int)arg_long(dp, 0); return S_OK; }
    if (id == 0x7003) { if (res) { res->vt = VT_BSTR; res->bstrVal = SysAllocString(g_qilog); } g_qilog[0] = 0; return S_OK; }
    if (id == 0x7004) {                                      /* the error info of the thread (taken: GetErrorInfo) */
        IErrorInfo *e = 0; BSTR d = 0; WCHAR b[300] = L"none";
        if (GetErrorInfo(0, &e) == S_OK && e) {
            IErrorInfo_GetDescription(e, &d);
            _snwprintf(b, 300, L"desc=[%ls]", d ? d : L"(null)"); b[299] = 0;
            SysFreeString(d); IErrorInfo_Release(e);
        }
        if (res) { res->vt = VT_BSTR; res->bstrVal = SysAllocString(b); }
        return S_OK;
    }
    if (id == DISPID_VALUE) {                           /* o!Name: the text it got */
        BSTR a = arg_str(dp, 0);
        if (res) { WCHAR b[300]; _snwprintf(b, 300, L"value:%ls", a ? a : L""); b[299] = 0; res->vt = VT_BSTR; res->bstrVal = SysAllocString(b); }
        SysFreeString(a);
        return S_OK;
    }
    if (id >= 0x8000 && id < 0x8000 + g_nnames) {
        if (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) return S_OK;
        if (res) { res->vt = VT_BSTR; res->bstrVal = SysAllocString(g_names[id - 0x8000]); }
        return S_OK;
    }
    if (id < 1 || id > 9999) return DISP_E_MEMBERNOTFOUND;   /* Fail, FailN (DISPID N) */
    LONG kind = arg_long(dp, 0);
    HRESULT code = (HRESULT)arg_long(dp, 1);
    BSTR d = arg_str(dp, 2), s = arg_str(dp, 3), h = arg_str(dp, 4);
    DWORD ctx = (DWORD)arg_long(dp, 5);
    HRESULT ret = DISP_E_EXCEPTION;
    if (kind == 0 || kind == 4 || kind == 6 || kind == 8 || kind == 9) SetErrorInfo(0, 0);
    switch (kind) {
    case 0: ret = code; break;
    case 1: case 5: case 7: case 8:
        if (!ei) { ret = E_POINTER; break; }
        memset(ei, 0, sizeof *ei);
        ei->scode = code; ei->wCode = kind == 5 ? 1004 : 0;
        ei->bstrDescription = d; ei->bstrSource = s; ei->bstrHelpFile = h; ei->dwHelpContext = ctx;
        if (kind == 7) {
            BSTR d2 = SysAllocString(L"From IErrorInfo"), s2 = SysAllocString(L"Info.Src");
            set_errinfo(d2, s2, 0, 0);
            SysFreeString(d2); SysFreeString(s2);
        }
        if (kind == 8) ret = code;
        d = s = h = 0;
        break;
    case 2:
        if (!ei) { ret = E_POINTER; break; }
        memset(ei, 0, sizeof *ei);
        ei->wCode = (WORD)code; ei->scode = 0;
        ei->bstrDescription = d; ei->bstrSource = s; ei->bstrHelpFile = h; ei->dwHelpContext = ctx;
        d = s = h = 0;
        break;
    case 3:
        if (!ei) { ret = E_POINTER; break; }
        memset(ei, 0, sizeof *ei);
        SysFreeString(g_dd); SysFreeString(g_ds); SysFreeString(g_dh);
        g_dsc = code; g_dd = d; g_ds = s; g_dh = h; g_dctx = ctx;
        d = s = h = 0;
        ei->pfnDeferredFillIn = deferred;
        break;
    case 4: case 6: case 9:
        set_errinfo(d, s, h, ctx);
        if (kind == 6) g_nosei = 1;
        if (kind == 9) g_nosei = 2;
        ret = code;
        break;
    default: ret = E_INVALIDARG;
    }
    SysFreeString(d); SysFreeString(s); SysFreeString(h);
    return ret;
}

static IDispatchVtbl probe_vt = { P_QI, P_AddRef, P_Release, P_GetTypeInfoCount, P_GetTypeInfo, P_GetIDsOfNames, P_Invoke };

static HRESULT STDMETHODCALLTYPE S_QI(ISupportErrorInfo *This, REFIID riid, void **pp) { return P_QI(&FROM_SEI(This)->disp, riid, pp); }
static ULONG STDMETHODCALLTYPE S_AddRef(ISupportErrorInfo *This) { return P_AddRef(&FROM_SEI(This)->disp); }
static ULONG STDMETHODCALLTYPE S_Release(ISupportErrorInfo *This) { return P_Release(&FROM_SEI(This)->disp); }
static HRESULT STDMETHODCALLTYPE S_Supports(ISupportErrorInfo *This, REFIID riid)
{ (void)This; log_iid(L"SEI", riid); return g_nosei ? S_FALSE : S_OK; }
static ISupportErrorInfoVtbl sei_vt = { S_QI, S_AddRef, S_Release, S_Supports };

/* the class factory */
static HRESULT STDMETHODCALLTYPE F_QI(IClassFactory *This, REFIID riid, void **pp)
{
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IClassFactory)) { *pp = This; return S_OK; }
    *pp = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE F_AddRef(IClassFactory *This) { (void)This; return 2; }
static ULONG STDMETHODCALLTYPE F_Release(IClassFactory *This) { (void)This; return 1; }
static HRESULT STDMETHODCALLTYPE F_Create(IClassFactory *This, IUnknown *outer, REFIID riid, void **pp)
{
    (void)This;
    *pp = 0;
    if (outer) return CLASS_E_NOAGGREGATION;
    Probe *p = (Probe *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *p);
    if (!p) return E_OUTOFMEMORY;
    p->disp.lpVtbl = &probe_vt; p->sei.lpVtbl = &sei_vt; p->refs = 1;
    InterlockedIncrement(&g_locks);
    HRESULT hr = P_QI(&p->disp, riid, pp);
    P_Release(&p->disp);
    return hr;
}
static HRESULT STDMETHODCALLTYPE F_Lock(IClassFactory *This, BOOL l)
{ (void)This; if (l) InterlockedIncrement(&g_locks); else InterlockedDecrement(&g_locks); return S_OK; }
static IClassFactoryVtbl fact_vt = { F_QI, F_AddRef, F_Release, F_Create, F_Lock };
static IClassFactory g_fact = { &fact_vt };

__declspec(dllexport) HRESULT WINAPI DllGetClassObject(REFCLSID c, REFIID riid, void **pp)
{
    if (!IsEqualCLSID(c, &CLSID_Probe)) { *pp = 0; return CLASS_E_CLASSNOTAVAILABLE; }
    return F_QI(&g_fact, riid, pp);
}
__declspec(dllexport) HRESULT WINAPI DllCanUnloadNow(void) { return g_locks ? S_FALSE : S_OK; }
