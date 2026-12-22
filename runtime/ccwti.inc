/* ccwti.inc (included by com.c and lbcomhost.c) - the type information an object of the program gives a COM client
 * (IDispatch::GetTypeInfo of the wrapper COM holds: the CCW of com.c, the proxy of lbcomhost.c), as VB6's own objects
 * give it: an ITypeInfo whose only answers are its name - GetDocumentation(MEMBERID_NIL) is the class ("Host", "Form1",
 * "TextBox"), no documentation string, help context 0 - and GetIDsOfNames (the DISPIDs of the object); GetTypeAttr,
 * the documentation of a member, GetFuncDesc, GetContainingTypeLib ... E_NOTIMPL. VBScript's TypeName asks it so (no
 * IProvideClassInfo: GetTypeInfo(0), then its name). Measured with VB6 on Win7-32: VB-TESTS/DEV-COM438b insp
 * (LbInspect.Probe: what VB6's objects answer).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef LB_CTI_ALLOC
#define LB_CTI_ALLOC(p, n) SysAllocStringLen(p, n)
#endif
/* (Phase 59b) ITypeInfo2 too, for GetFuncIndexOfMemId: WebView2's host objects (AddHostObjectToScript, wqweto's
 * cWebView2: chrome.webview.hostObjects.sync.vbHost.SetFuncObj(...), tst.Ping('42')) ask the object's ITypeInfo for
 * ITypeInfo2 and call a member as a method only when it says so; without it each call was a property get without
 * arguments - error 450 in the program. LB_CTI_FIDX(d, memid, invkind, &index): the includer's answer (com.c: the
 * members of the object's class), 0 or not defined: TYPE_E_ELEMENTNOTFOUND / E_NOTIMPL. The rest of ITypeInfo2:
 * GetTypeKind TKIND_DISPATCH, GetTypeFlags 0, the others E_NOTIMPL */
typedef struct { const ITypeInfo2Vtbl *vtbl; LONG refs; WCHAR *name; IDispatch *d; } lb_cti;
static const GUID lb_cti_iid_ti = { 0x00020401, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID lb_cti_iid_ti2 = { 0x00020412, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID lb_cti_iid_unk = { 0, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID lb_cti_iid_null = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };
static HRESULT STDMETHODCALLTYPE cti_qi(ITypeInfo2 *This, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &lb_cti_iid_ti) || IsEqualGUID(r, &lb_cti_iid_ti2) || IsEqualGUID(r, &lb_cti_iid_unk)) { *pv = This; InterlockedIncrement(&((lb_cti *)This)->refs); return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE cti_addref(ITypeInfo2 *This) { return (ULONG)InterlockedIncrement(&((lb_cti *)This)->refs); }
static ULONG STDMETHODCALLTYPE cti_release(ITypeInfo2 *This)
{
    lb_cti *t = (lb_cti *)This;
    LONG n = InterlockedDecrement(&t->refs);
    if (n) return (ULONG)n;
    if (t->d) IDispatch_Release(t->d);
    free(t->name); free(t);
    return 0;
}
static HRESULT STDMETHODCALLTYPE cti_attr(ITypeInfo2 *This, TYPEATTR **a) { (void)This; *a = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_comp(ITypeInfo2 *This, ITypeComp **c) { (void)This; *c = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_func(ITypeInfo2 *This, UINT i, FUNCDESC **f) { (void)This; (void)i; *f = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_var(ITypeInfo2 *This, UINT i, VARDESC **v) { (void)This; (void)i; *v = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_names(ITypeInfo2 *This, MEMBERID m, BSTR *n, UINT c, UINT *got) { (void)This; (void)m; (void)n; (void)c; if (got) *got = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_reft(ITypeInfo2 *This, UINT i, HREFTYPE *h) { (void)This; (void)i; (void)h; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_implf(ITypeInfo2 *This, UINT i, INT *f) { (void)This; (void)i; (void)f; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_ids(ITypeInfo2 *This, LPOLESTR *n, UINT c, MEMBERID *ids)
{
    lb_cti *t = (lb_cti *)This;
    return t->d ? IDispatch_GetIDsOfNames(t->d, &lb_cti_iid_null, n, c, 0, ids) : E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE cti_invoke(ITypeInfo2 *This, PVOID p, MEMBERID m, WORD f, DISPPARAMS *dp, VARIANT *r, EXCEPINFO *e, UINT *a)
{ (void)This; (void)p; (void)m; (void)f; (void)dp; (void)r; (void)e; (void)a; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_doc(ITypeInfo2 *This, MEMBERID m, BSTR *name, BSTR *doc, DWORD *ctx, BSTR *hf)
{
    lb_cti *t = (lb_cti *)This;
    if (m != MEMBERID_NIL) return E_NOTIMPL;
    if (name) *name = LB_CTI_ALLOC(t->name, (UINT)wcslen(t->name));
    if (doc) *doc = 0;
    if (ctx) *ctx = 0;
    if (hf) *hf = 0;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE cti_dll(ITypeInfo2 *This, MEMBERID m, INVOKEKIND k, BSTR *d, BSTR *n, WORD *o) { (void)This; (void)m; (void)k; (void)d; (void)n; (void)o; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_refti(ITypeInfo2 *This, HREFTYPE h, ITypeInfo **t) { (void)This; (void)h; *t = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_addr(ITypeInfo2 *This, MEMBERID m, INVOKEKIND k, PVOID *p) { (void)This; (void)m; (void)k; (void)p; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_create(ITypeInfo2 *This, IUnknown *o, REFIID r, PVOID *p) { (void)This; (void)o; (void)r; *p = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_mops(ITypeInfo2 *This, MEMBERID m, BSTR *b) { (void)This; (void)m; *b = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_lib(ITypeInfo2 *This, ITypeLib **l, UINT *i) { (void)This; *l = 0; (void)i; return E_NOTIMPL; }
static void STDMETHODCALLTYPE cti_rattr(ITypeInfo2 *This, TYPEATTR *a) { (void)This; (void)a; }
static void STDMETHODCALLTYPE cti_rfunc(ITypeInfo2 *This, FUNCDESC *f) { (void)This; (void)f; }
static void STDMETHODCALLTYPE cti_rvar(ITypeInfo2 *This, VARDESC *v) { (void)This; (void)v; }
static HRESULT STDMETHODCALLTYPE cti_tkind(ITypeInfo2 *This, TYPEKIND *k) { (void)This; *k = TKIND_DISPATCH; return S_OK; }
static HRESULT STDMETHODCALLTYPE cti_tflags(ITypeInfo2 *This, ULONG *f) { (void)This; *f = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE cti_fidx(ITypeInfo2 *This, MEMBERID m, INVOKEKIND k, UINT *i)
{
    *i = 0;
#ifdef LB_CTI_FIDX
    lb_cti *t = (lb_cti *)This;
    return t->d && LB_CTI_FIDX(t->d, m, k, i) ? S_OK : TYPE_E_ELEMENTNOTFOUND;
#else
    (void)This; (void)m; (void)k;
    return E_NOTIMPL;
#endif
}
static HRESULT STDMETHODCALLTYPE cti_vidx(ITypeInfo2 *This, MEMBERID m, UINT *i) { (void)This; (void)m; *i = 0; return TYPE_E_ELEMENTNOTFOUND; }
static HRESULT STDMETHODCALLTYPE cti_cdata(ITypeInfo2 *This, REFGUID g, VARIANT *v) { (void)This; (void)g; (void)v; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_fcdata(ITypeInfo2 *This, UINT i, REFGUID g, VARIANT *v) { (void)This; (void)i; (void)g; (void)v; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_pcdata(ITypeInfo2 *This, UINT i, UINT j, REFGUID g, VARIANT *v) { (void)This; (void)i; (void)j; (void)g; (void)v; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_vcdata(ITypeInfo2 *This, UINT i, REFGUID g, VARIANT *v) { (void)This; (void)i; (void)g; (void)v; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_icdata(ITypeInfo2 *This, UINT i, REFGUID g, VARIANT *v) { (void)This; (void)i; (void)g; (void)v; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_doc2(ITypeInfo2 *This, MEMBERID m, LCID l, BSTR *s, DWORD *c, BSTR *d)
{ (void)This; (void)m; (void)l; (void)s; (void)c; (void)d; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_acdata(ITypeInfo2 *This, CUSTDATA *c) { (void)This; (void)c; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_afcdata(ITypeInfo2 *This, UINT i, CUSTDATA *c) { (void)This; (void)i; (void)c; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_apcdata(ITypeInfo2 *This, UINT i, UINT j, CUSTDATA *c) { (void)This; (void)i; (void)j; (void)c; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_avcdata(ITypeInfo2 *This, UINT i, CUSTDATA *c) { (void)This; (void)i; (void)c; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_aicdata(ITypeInfo2 *This, UINT i, CUSTDATA *c) { (void)This; (void)i; (void)c; return E_NOTIMPL; }
static const ITypeInfo2Vtbl lb_cti_vtbl = {
    cti_qi, cti_addref, cti_release, cti_attr, cti_comp, cti_func, cti_var, cti_names, cti_reft, cti_implf, cti_ids,
    cti_invoke, cti_doc, cti_dll, cti_refti, cti_addr, cti_create, cti_mops, cti_lib, cti_rattr, cti_rfunc, cti_rvar,
    cti_tkind, cti_tflags, cti_fidx, cti_vidx, cti_cdata, cti_fcdata, cti_pcdata, cti_vcdata, cti_icdata, cti_doc2,
    cti_acdata, cti_afcdata, cti_apcdata, cti_avcdata, cti_aicdata };
/* a new one: name (UTF-8), the object's IDispatch for GetIDsOfNames (AddRef'd here) */
static ITypeInfo *lb_cti_new(const char *name, IDispatch *d)
{
    lb_cti *t = (lb_cti *)calloc(1, sizeof *t);
    if (!t) return 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, name ? name : "", -1, 0, 0);
    t->name = (WCHAR *)calloc((size_t)(n > 0 ? n : 1), sizeof(WCHAR));
    if (!t->name) { free(t); return 0; }
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, name ? name : "", -1, t->name, n);
    t->vtbl = &lb_cti_vtbl; t->refs = 1; t->d = d;
    if (d) IDispatch_AddRef(d);
    return (ITypeInfo *)t;
}
