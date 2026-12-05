/* comcli.c - a C client of the Phase 21 oracle server LbSrv1 (DEV-21/axdll): the calls a VB6 client compiled against
 * the type library makes (the vtable of the dual interfaces, events by IConnectionPoint, a record, IErrorInfo), and the
 * output of DEV-21/client1 out.txt. Built for win32 and win64 (tests/comsrv). */
#define COBJMACROS
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <olectl.h>
#include <stdio.h>
#include <string.h>

typedef HRESULT (STDMETHODCALLTYPE *F0)(void *);
#define SLOT(o, n) ((*(void ***)(o))[n])
static void *iface_of(IUnknown *u, const GUID *iid) { void *p = 0; IUnknown_QueryInterface(u, iid, &p); return p; }
static char *u8(BSTR b) { static char buf[4][512]; static int k; k = (k + 1) & 3; buf[k][0] = 0;
    if (b) WideCharToMultiByte(CP_UTF8, 0, b, -1, buf[k], 512, 0, 0); return buf[k]; }

/* the default interface of a coclass, and its source interface, from the registered type library */
static int ifaces(const char *progid, CLSID *clsid, IID *def, IID *src)
{
    WCHAR w[128]; MultiByteToWideChar(CP_ACP, 0, progid, -1, w, 128);
    if (FAILED(CLSIDFromProgID(w, clsid))) return 0;
    WCHAR key[128], val[64]; LONG n = sizeof val;
    StringFromGUID2(clsid, val, 64);
    swprintf(key, 128, L"CLSID\\%ls\\TypeLib", val);
    if (RegQueryValueW(HKEY_CLASSES_ROOT, key, val, &n) != ERROR_SUCCESS) { printf("no typelib key\n"); return 0; }
    GUID lib; CLSIDFromString(val, &lib);
    ITypeLib *tl = 0;
    HRESULT lr = LoadRegTypeLib(&lib, 1, 0, 0, &tl); if (FAILED(lr)) { printf("LoadRegTypeLib %08lx\n", (unsigned long)lr); return 0; }
    ITypeInfo *ti = 0;
    if (FAILED(ITypeLib_GetTypeInfoOfGuid(tl, clsid, &ti))) return 0;
    TYPEATTR *ta; ITypeInfo_GetTypeAttr(ti, &ta);
    memset(src, 0, sizeof *src);
    for (int i = 0; i < ta->cImplTypes; i++) {
        HREFTYPE h; INT fl; ITypeInfo *it; TYPEATTR *a;
        ITypeInfo_GetRefTypeOfImplType(ti, i, &h); ITypeInfo_GetImplTypeFlags(ti, i, &fl);
        ITypeInfo_GetRefTypeInfo(ti, h, &it); ITypeInfo_GetTypeAttr(it, &a);
        if (fl & IMPLTYPEFLAG_FSOURCE) *src = a->guid; else if (fl & IMPLTYPEFLAG_FDEFAULT) *def = a->guid;
        ITypeInfo_ReleaseTypeAttr(it, a); ITypeInfo_Release(it);
    }
    ITypeInfo_ReleaseTypeAttr(ti, ta); ITypeInfo_Release(ti); ITypeLib_Release(tl);
    return 1;
}

/* the sink of the events (__CCalc): Changed(ByVal NewValue As Long, Cancel As Boolean) */
typedef struct sink { IDispatchVtbl *v; LONG refs; IID iid; char log[256]; int cancel_next; } sink;
static HRESULT STDMETHODCALLTYPE s_qi(IDispatch *t, REFIID r, void **pv)
{ sink *s = (sink *)t; if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IDispatch) || IsEqualGUID(r, &s->iid)) { *pv = t; s->refs++; return S_OK; } *pv = 0; return E_NOINTERFACE; }
static ULONG STDMETHODCALLTYPE s_ar(IDispatch *t) { return ++((sink *)t)->refs; }
static ULONG STDMETHODCALLTYPE s_rl(IDispatch *t) { return --((sink *)t)->refs; }
static HRESULT STDMETHODCALLTYPE s_tic(IDispatch *t, UINT *n) { *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE s_ti(IDispatch *t, UINT i, LCID l, ITypeInfo **p) { *p = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE s_ids(IDispatch *t, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *d) { return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE s_inv(IDispatch *t, DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *ae)
{
    sink *s = (sink *)t;
    if (id != 1 || dp->cArgs != 2) return DISP_E_MEMBERNOTFOUND;
    VARIANT *nv = &dp->rgvarg[1], *cancel = &dp->rgvarg[0];
    char b[64]; sprintf(b, "[changed %ld]", (long)(nv->vt == VT_I4 ? nv->lVal : -1));
    strcat(s->log, b);
    if (cancel->vt != (VT_BYREF | VT_BOOL)) { strcat(s->log, "(cancel not byref bool)"); return S_OK; }
    if (s->cancel_next) *cancel->pboolVal = VARIANT_TRUE;
    return S_OK;
}
static IDispatchVtbl s_vtbl = { s_qi, s_ar, s_rl, s_tic, s_ti, s_ids, s_inv };

typedef struct CalcPair { LONG A; double B; BSTR Name; } CalcPair;
#pragma pack(push, 4)
typedef struct CalcPair4 { LONG A; double B; BSTR Name; } CalcPair4;
#pragma pack(pop)

static void err_out(const char *what, HRESULT hr, IUnknown *o, const IID *iid)
{
    ISupportErrorInfo *se = iface_of(o, &IID_ISupportErrorInfo);
    IErrorInfo *ei = 0; BSTR src = 0, desc = 0;
    int sup = se && ISupportErrorInfo_InterfaceSupportsErrorInfo(se, iid) == S_OK;
    if (se) ISupportErrorInfo_Release(se);
    if (sup && GetErrorInfo(0, &ei) == S_OK && ei) { IErrorInfo_GetSource(ei, &src); IErrorInfo_GetDescription(ei, &desc); IErrorInfo_Release(ei); }
    printf("%s: %ld %s %s\n", what, (long)(hr - 0x80040000), u8(src), u8(desc));
}

int main(void)
{
    CoInitialize(0);
    CLSID clsid; IID icalc, ievt, inone;
    if (!ifaces("LbSrv1.CCalc", &clsid, &icalc, &ievt)) { printf("no server\n"); return 1; }
    IUnknown *c = 0;
    HRESULT hr = CoCreateInstance(&clsid, 0, CLSCTX_INPROC_SERVER, &icalc, (void **)&c);
    if (FAILED(hr)) { printf("create: %08lx\n", (unsigned long)hr); return 1; }
    /* the vtable of _CCalc: 7 Tag get, 8 Tag let, 9 Value get, 10 Value let, 11 Mode get, 12 Mode let, 13 Add, 14 Calc,
       15 Twice, 16 Sum, 17 MakeArray, 18 Total, 19 Pair, 20 Fail, 21 MakeHidden, 22 Items */
    LONG l = 0; double d = 0; BSTR b = 0;
    ITypeInfo *ti = 0; IDispatch_GetTypeInfo((IDispatch *)c, 0, 0, &ti);
    if (ti) { ITypeInfo_GetDocumentation(ti, MEMBERID_NIL, &b, 0, 0, 0); printf("typename: %s\n", u8(b) + (u8(b)[0] == '_')); ITypeInfo_Release(ti); }
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG, LONG, LONG *))SLOT(c, 13))(c, 2, 3, &l);
    printf("add: %ld\n", (long)l);
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG))SLOT(c, 10))(c, 7);
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG *))SLOT(c, 9))(c, &l);
    printf("default: %ld\n", (long)l);
    typedef HRESULT (STDMETHODCALLTYPE *CALC)(void *, double, double, VARIANT *, double *);
    VARIANT miss; VariantInit(&miss); miss.vt = VT_ERROR; miss.scode = DISP_E_PARAMNOTFOUND;
    VARIANT ten; VariantInit(&ten); ten.vt = VT_I4; ten.lVal = 10;
    double d1, d2, d3;
    ((CALC)SLOT(c, 14))(c, 1.5, 2.0, &miss, &d1); ((CALC)SLOT(c, 14))(c, 1.5, 3, &miss, &d2); ((CALC)SLOT(c, 14))(c, 1, 2, &ten, &d3);
    printf("calc: %g %g %g\n", d1, d2, d3);
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG))SLOT(c, 12))(c, 2);
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG *))SLOT(c, 11))(c, &l);
    ((CALC)SLOT(c, 14))(c, 4, 5, &miss, &d1);
    printf("mode: %ld %g\n", (long)l, d1);
    LONG n = 21; BSTR s = SysAllocString(L"ab");
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG *, BSTR *))SLOT(c, 15))(c, &n, &s);
    printf("byref: %ld %s\n", (long)n, u8(s));
    SAFEARRAYBOUND sb = { 3, 0 }; SAFEARRAY *pa = SafeArrayCreate(VT_VARIANT, 1, &sb);
    VARIANT *pv; SafeArrayAccessData(pa, (void **)&pv);
    pv[0].vt = VT_I4; pv[0].lVal = 1; pv[1].vt = VT_R8; pv[1].dblVal = 2.5; pv[2].vt = VT_BSTR; pv[2].bstrVal = SysAllocString(L"3");
    SafeArrayUnaccessData(pa);
    ((HRESULT (STDMETHODCALLTYPE *)(void *, SAFEARRAY **, double *))SLOT(c, 16))(c, &pa, &d);
    printf("sum: %g\n", d);
    SAFEARRAY *arr = 0;
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG, SAFEARRAY **))SLOT(c, 17))(c, 4, &arr);
    LONG lb = 0, ub = -1, e4 = 0, ix = 4; VARTYPE vt = 0;
    if (arr) { SafeArrayGetLBound(arr, 1, &lb); SafeArrayGetUBound(arr, 1, &ub); SafeArrayGetElement(arr, &ix, &e4); SafeArrayGetVartype(arr, &vt); }
    ((HRESULT (STDMETHODCALLTYPE *)(void *, SAFEARRAY **, LONG *))SLOT(c, 18))(c, &arr, &l);
    printf("array: %ld %ld %ld total %ld (vt %d)\n", (long)lb, (long)ub, (long)e4, (long)l, vt);
    CalcPair4 pr; memset(&pr, 0, sizeof pr);
    hr = ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG, CalcPair4 *))SLOT(c, 19))(c, 10, &pr);
    printf("udt: %ld %g %s (%08lx)\n", (long)pr.A, pr.B, u8(pr.Name), (unsigned long)hr);
    hr = ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG, LONG *))SLOT(c, 20))(c, 2, &l);
    err_out("err", hr, c, &icalc);
    IUnknown *h = 0;
    ((HRESULT (STDMETHODCALLTYPE *)(void *, BSTR, IUnknown **))SLOT(c, 21))(c, SysAllocString(L"abc"), &h);
    b = 0; if (h) ((HRESULT (STDMETHODCALLTYPE *)(void *, BSTR *))SLOT(h, 9))(h, &b);   /* _CHidden: 7 Text get, 8 let, 9 Upper */
    printf("hidden: %s\n", u8(b));
    IUnknown *it = 0;
    ((HRESULT (STDMETHODCALLTYPE *)(void *, IUnknown **))SLOT(c, 22))(c, &it);
    /* _CItems: 7 AddItem, 8 Item, 9 Count get, 10 NewEnum */
    const WCHAR *names[] = { L"one", L"two", L"three" };
    for (int i = 0; i < 3; i++) ((HRESULT (STDMETHODCALLTYPE *)(void *, BSTR))SLOT(it, 7))(it, SysAllocString(names[i]));
    IUnknown *en = 0; char fe[128] = "";
    ((HRESULT (STDMETHODCALLTYPE *)(void *, IUnknown **))SLOT(it, 10))(it, &en);
    IEnumVARIANT *ev = en ? iface_of(en, &IID_IEnumVARIANT) : 0;
    VARIANT x; ULONG got;
    while (ev && IEnumVARIANT_Next(ev, 1, &x, &got) == S_OK) { strcat(fe, u8(x.bstrVal)); strcat(fe, ","); VariantClear(&x); }
    VARIANT two; VariantInit(&two); two.vt = VT_I4; two.lVal = 2; b = 0;
    ((HRESULT (STDMETHODCALLTYPE *)(void *, VARIANT, BSTR *))SLOT(it, 8))(it, two, &b);
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG *))SLOT(it, 9))(it, &l);
    printf("foreach: %s count %ld item %s\n", fe, (long)l, u8(b));
    CLSID cg; IID ig, iz;
    if (ifaces("LbSrv1.CGlobal", &cg, &ig, &iz)) {
        IUnknown *g = 0; CoCreateInstance(&cg, 0, CLSCTX_INPROC_SERVER, &ig, (void **)&g);
        b = 0; d = 0;
        if (g) { ((HRESULT (STDMETHODCALLTYPE *)(void *, double, double *))SLOT(g, 7))(g, 1.5, &d);
                 ((HRESULT (STDMETHODCALLTYPE *)(void *, BSTR *))SLOT(g, 8))(g, &b); }
        printf("global: %g %s\n", d, u8(b));
    }
    ((HRESULT (STDMETHODCALLTYPE *)(void *, BSTR))SLOT(c, 8))(c, SysAllocString(L"tagged"));
    b = 0; ((HRESULT (STDMETHODCALLTYPE *)(void *, BSTR *))SLOT(c, 7))(c, &b);
    printf("tag: %s\n", u8(b));
    /* events */
    sink sk = { &s_vtbl, 1, ievt, "", 0 };
    IConnectionPointContainer *cpc = iface_of(c, &IID_IConnectionPointContainer);
    IConnectionPoint *cp = 0; DWORD cookie = 0;
    if (cpc && SUCCEEDED(IConnectionPointContainer_FindConnectionPoint(cpc, &ievt, &cp)) && cp)
        hr = IConnectionPoint_Advise(cp, (IUnknown *)&sk, &cookie);
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG))SLOT(c, 10))(c, 5);
    sk.cancel_next = 1;
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG))SLOT(c, 10))(c, 99);
    ((HRESULT (STDMETHODCALLTYPE *)(void *, LONG *))SLOT(c, 9))(c, &l);
    printf("events: %s value %ld\n", sk.log, (long)l);
    if (cp) { IConnectionPoint_Unadvise(cp, cookie); IConnectionPoint_Release(cp); }
    if (cpc) IConnectionPointContainer_Release(cpc);
    /* not creatable, private */
    CLSID ch; IID ih, ih2;
    if (ifaces("LbSrv1.CHidden", &ch, &ih, &ih2)) {
        IUnknown *z = 0; hr = CoCreateInstance(&ch, 0, CLSCTX_INPROC_SERVER, &IID_IUnknown, (void **)&z);
        printf("notcreatable: %08lx\n", (unsigned long)hr);
    }
    WCHAR wp[] = L"LbSrv1.CPriv"; CLSID cpv;
    printf("private: %08lx\n", (unsigned long)CLSIDFromProgID(wp, &cpv));
    IUnknown_Release(c);
    printf("end\n");
    (void)inone;
    return 0;
}
