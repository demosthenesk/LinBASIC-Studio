/* execli.c - a client of the ActiveX EXE of the tests (Phase 21.6): what ExeCli.exe of VB6 (oracle DEV-21/axexe)
 * does with LbExe1 out of process, by IDispatch (COM's marshaling through the registered type library): MultiUse
 * objects in one process of the server, SingleUse ones in processes of their own (the first in the MultiUse one),
 * Sub Main in each, a ByRef argument, Command$ "-Embedding", a GlobalMultiUse class, events through a connection
 * point, CreateObject, an error raised by the server, a missing member. The lines are those of VB6's out.txt
 * (expected/execli.txt).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later. */
#define COBJMACROS
#include <windows.h>
#include <ole2.h>
#include <olectl.h>
#include <ocidl.h>
#include <stdio.h>
#include <string.h>

static FILE *out;
static char evlog[256];

static IDispatch *create(const WCHAR *progid)
{
    CLSID c; IDispatch *d = 0;
    if (FAILED(CLSIDFromProgID(progid, &c))) { fprintf(out, "%ls not registered\n", progid); return 0; }
    HRESULT hr = CoCreateInstance(&c, 0, CLSCTX_LOCAL_SERVER, &IID_IDispatch, (void **)&d);
    if (FAILED(hr)) { fprintf(out, "CoCreateInstance %ls: %08lx\n", progid, (unsigned long)hr); return 0; }
    return d;
}
static HRESULT call(IDispatch *d, const WCHAR *name, WORD flags, VARIANT *args, int n, VARIANT *res, EXCEPINFO *ei)
{
    DISPID id = 0;
    if (res) VariantInit(res);
    if (!d) return E_POINTER;
    HRESULT hr = IDispatch_GetIDsOfNames(d, &IID_NULL, (LPOLESTR *)&name, 1, 0, &id);
    if (FAILED(hr)) return hr;
    DISPPARAMS dp = { args, 0, (UINT)n, 0 };
    if (ei) memset(ei, 0, sizeof *ei);
    return IDispatch_Invoke(d, id, &IID_NULL, 0, flags, &dp, res, ei, 0);
}
static long lng(IDispatch *d, const WCHAR *name)
{
    VARIANT r, l; VariantInit(&l);
    if (FAILED(call(d, name, DISPATCH_METHOD | DISPATCH_PROPERTYGET, 0, 0, &r, 0))) return -1;
    long v = SUCCEEDED(VariantChangeType(&l, &r, 0, VT_I4)) ? l.lVal : -1;
    VariantClear(&r);
    return v;
}
static const char *tf(int b) { return b ? "True" : "False"; }

/* the events of a CTime (ESink of ExeCli: WithEvents T As CTime, T_Tick) */
static IID evt_iid;
static HRESULT STDMETHODCALLTYPE snk_qi(IDispatch *This, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IDispatch) || IsEqualGUID(r, &evt_iid)) { *pv = This; return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE snk_ar(IDispatch *This) { (void)This; return 2; }
static ULONG STDMETHODCALLTYPE snk_rl(IDispatch *This) { (void)This; return 1; }
static HRESULT STDMETHODCALLTYPE snk_tic(IDispatch *This, UINT *n) { (void)This; *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE snk_ti(IDispatch *This, UINT i, LCID l, ITypeInfo **t) { (void)This; (void)i; (void)l; *t = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE snk_ids(IDispatch *This, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *id)
{ (void)This; (void)r; (void)n; (void)c; (void)l; *id = DISPID_UNKNOWN; return DISP_E_UNKNOWNNAME; }
static HRESULT STDMETHODCALLTYPE snk_invoke(IDispatch *This, DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *dp, VARIANT *res,
                                            EXCEPINFO *ei, UINT *ae)
{
    (void)This; (void)r; (void)l; (void)f; (void)res; (void)ei; (void)ae;
    if (id == 1 && dp && dp->cArgs == 1) {      /* Tick(ByVal n As Long) */
        VARIANT v; VariantInit(&v);
        if (SUCCEEDED(VariantChangeType(&v, &dp->rgvarg[0], 0, VT_I4)))
            snprintf(evlog + strlen(evlog), sizeof evlog - strlen(evlog), "[tick %ld]", (long)v.lVal);
    }
    return S_OK;
}
static const IDispatchVtbl snk_vtbl = { snk_qi, snk_ar, snk_rl, snk_tic, snk_ti, snk_ids, snk_invoke };
static struct { const IDispatchVtbl *v; } sink = { &snk_vtbl };

static void pump(void)
{
    MSG m;
    for (int i = 0; i < 20; i++) {
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        Sleep(10);
    }
}

int main(int argc, char **argv)
{
    out = argc > 1 ? fopen(argv[1], "w") : stdout;
    if (!out) return 2;
    setvbuf(out, 0, _IONBF, 0);
    CoInitialize(0);
    IDispatch *a = create(L"LbExe1.CTime"), *b = create(L"LbExe1.CTime");
    IDispatch *s1 = create(L"LbExe1.CSingle"), *s2 = create(L"LbExe1.CSingle");
    if (!a || !b || !s1 || !s2) return 1;
    long me = (long)GetCurrentProcessId();
    long pa = lng(a, L"Pid"), pb = lng(b, L"Pid"), p1 = lng(s1, L"Pid"), p2 = lng(s2, L"Pid");
    fprintf(out, "other process: %s\n", tf(pa != me));
    fprintf(out, "multiuse same process: %s\n", tf(pa == pb));
    long b1 = lng(a, L"Bump"), b2 = lng(b, L"Bump");
    fprintf(out, "bump: %ld %ld\n", b1, b2);
    fprintf(out, "started: %ld\n", lng(a, L"Started"));
    fprintf(out, "single: %s %s %s\n", tf(p1 != p2), tf(p1 != pa), tf(p2 != pa));
    long c1 = lng(s1, L"Bump"), c2 = lng(s2, L"Bump"), c3 = lng(s1, L"Bump");
    fprintf(out, "single bump: %ld %ld %ld\n", c1, c2, c3);
    {                                           /* Echo("x", n): n ByRef */
        long n = 5;
        VARIANT args[2], r;
        VariantInit(&args[1]); args[1].vt = VT_BSTR; args[1].bstrVal = SysAllocString(L"x");
        VariantInit(&args[0]); args[0].vt = VT_I4 | VT_BYREF; args[0].plVal = &n;
        HRESULT hr = call(a, L"Echo", DISPATCH_METHOD, args, 2, &r, 0);
        fprintf(out, "echo: %ls %ld\n", SUCCEEDED(hr) && r.vt == VT_BSTR ? r.bstrVal : L"(error)", n);
        VariantClear(&r); VariantClear(&args[1]);
    }
    {
        VARIANT r;
        call(a, L"CmdLine", DISPATCH_METHOD, 0, 0, &r, 0);
        fprintf(out, "cmdline: [%ls]\n", r.vt == VT_BSTR ? r.bstrVal : L"(error)");
        VariantClear(&r);
    }
    {
        IDispatch *g = create(L"LbExe1.CGlob");
        VARIANT a1, r, l; VariantInit(&a1); VariantInit(&l); a1.vt = VT_I4; a1.lVal = 21;
        call(g, L"Twice", DISPATCH_METHOD, &a1, 1, &r, 0);
        fprintf(out, "global: %ld\n", SUCCEEDED(VariantChangeType(&l, &r, 0, VT_I4)) ? l.lVal : -1L);
        VariantClear(&r);
        if (g) IDispatch_Release(g);
    }
    {                                           /* Set sk.T = a: a's events */
        IProvideClassInfo2 *pci = 0; IConnectionPointContainer *cpc = 0; IConnectionPoint *cp = 0; DWORD ck = 0;
        if (SUCCEEDED(IDispatch_QueryInterface(a, &IID_IProvideClassInfo2, (void **)&pci))) {
            IProvideClassInfo2_GetGUID(pci, GUIDKIND_DEFAULT_SOURCE_DISP_IID, &evt_iid);
            IProvideClassInfo2_Release(pci);
        }
        if (SUCCEEDED(IDispatch_QueryInterface(a, &IID_IConnectionPointContainer, (void **)&cpc)) &&
            SUCCEEDED(IConnectionPointContainer_FindConnectionPoint(cpc, &evt_iid, &cp)))
            IConnectionPoint_Advise(cp, (IUnknown *)&sink, &ck);
        lng(a, L"Bump");
        lng(b, L"Bump");
        pump();
        fprintf(out, "events: %s\n", evlog);
        if (cp) { IConnectionPoint_Unadvise(cp, ck); IConnectionPoint_Release(cp); }
        if (cpc) IConnectionPointContainer_Release(cpc);
    }
    {                                           /* CreateObject("LbExe1.CTime") */
        IDispatch *o = create(L"LbExe1.CTime");
        long ob = lng(o, L"Bump");
        BSTR name = 0; ITypeInfo *ti = 0;
        if (o && SUCCEEDED(IDispatch_GetTypeInfo(o, 0, 0, &ti)) && ti) { ITypeInfo_GetDocumentation(ti, MEMBERID_NIL, &name, 0, 0, 0); ITypeInfo_Release(ti); }
        const WCHAR *nm = name ? (name[0] == L'_' ? name + 1 : name) : L"?";
        fprintf(out, "late: %ld %ls %s\n", ob, nm, tf(lng(o, L"Pid") == pa));
        SysFreeString(name);
        EXCEPINFO ei; VARIANT r;
        HRESULT hr = call(a, L"Fail", DISPATCH_METHOD, 0, 0, &r, &ei);
        if (hr == DISP_E_EXCEPTION) {
            if (ei.pfnDeferredFillIn) ei.pfnDeferredFillIn(&ei);
            fprintf(out, "err: %ld %ls %ls\n", (long)(ei.scode - 0x80040000L), ei.bstrSource ? ei.bstrSource : L"",
                    ei.bstrDescription ? ei.bstrDescription : L"");
            SysFreeString(ei.bstrSource); SysFreeString(ei.bstrDescription); SysFreeString(ei.bstrHelpFile);
        } else fprintf(out, "err: %08lx\n", (unsigned long)hr);
        hr = call(o, L"Nope", DISPATCH_METHOD, 0, 0, &r, 0);
        fprintf(out, "late missing: %s\n", hr == DISP_E_UNKNOWNNAME ? "438 Object doesn't support this property or method" : "?");
        if (o) IDispatch_Release(o);
    }
    IDispatch_Release(a); IDispatch_Release(b); IDispatch_Release(s1); IDispatch_Release(s2);
    fprintf(out, "end\n");
    CoUninitialize();
    return 0;
}
