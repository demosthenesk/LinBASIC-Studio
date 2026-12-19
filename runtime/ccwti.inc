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
typedef struct { const ITypeInfoVtbl *vtbl; LONG refs; WCHAR *name; IDispatch *d; } lb_cti;
static const GUID lb_cti_iid_ti = { 0x00020401, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID lb_cti_iid_unk = { 0, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID lb_cti_iid_null = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };
static HRESULT STDMETHODCALLTYPE cti_qi(ITypeInfo *This, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &lb_cti_iid_ti) || IsEqualGUID(r, &lb_cti_iid_unk)) { *pv = This; InterlockedIncrement(&((lb_cti *)This)->refs); return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE cti_addref(ITypeInfo *This) { return (ULONG)InterlockedIncrement(&((lb_cti *)This)->refs); }
static ULONG STDMETHODCALLTYPE cti_release(ITypeInfo *This)
{
    lb_cti *t = (lb_cti *)This;
    LONG n = InterlockedDecrement(&t->refs);
    if (n) return (ULONG)n;
    if (t->d) IDispatch_Release(t->d);
    free(t->name); free(t);
    return 0;
}
static HRESULT STDMETHODCALLTYPE cti_attr(ITypeInfo *This, TYPEATTR **a) { (void)This; *a = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_comp(ITypeInfo *This, ITypeComp **c) { (void)This; *c = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_func(ITypeInfo *This, UINT i, FUNCDESC **f) { (void)This; (void)i; *f = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_var(ITypeInfo *This, UINT i, VARDESC **v) { (void)This; (void)i; *v = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_names(ITypeInfo *This, MEMBERID m, BSTR *n, UINT c, UINT *got) { (void)This; (void)m; (void)n; (void)c; if (got) *got = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_reft(ITypeInfo *This, UINT i, HREFTYPE *h) { (void)This; (void)i; (void)h; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_implf(ITypeInfo *This, UINT i, INT *f) { (void)This; (void)i; (void)f; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_ids(ITypeInfo *This, LPOLESTR *n, UINT c, MEMBERID *ids)
{
    lb_cti *t = (lb_cti *)This;
    return t->d ? IDispatch_GetIDsOfNames(t->d, &lb_cti_iid_null, n, c, 0, ids) : E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE cti_invoke(ITypeInfo *This, PVOID p, MEMBERID m, WORD f, DISPPARAMS *dp, VARIANT *r, EXCEPINFO *e, UINT *a)
{ (void)This; (void)p; (void)m; (void)f; (void)dp; (void)r; (void)e; (void)a; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_doc(ITypeInfo *This, MEMBERID m, BSTR *name, BSTR *doc, DWORD *ctx, BSTR *hf)
{
    lb_cti *t = (lb_cti *)This;
    if (m != MEMBERID_NIL) return E_NOTIMPL;
    if (name) *name = LB_CTI_ALLOC(t->name, (UINT)wcslen(t->name));
    if (doc) *doc = 0;
    if (ctx) *ctx = 0;
    if (hf) *hf = 0;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE cti_dll(ITypeInfo *This, MEMBERID m, INVOKEKIND k, BSTR *d, BSTR *n, WORD *o) { (void)This; (void)m; (void)k; (void)d; (void)n; (void)o; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_refti(ITypeInfo *This, HREFTYPE h, ITypeInfo **t) { (void)This; (void)h; *t = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_addr(ITypeInfo *This, MEMBERID m, INVOKEKIND k, PVOID *p) { (void)This; (void)m; (void)k; (void)p; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_create(ITypeInfo *This, IUnknown *o, REFIID r, PVOID *p) { (void)This; (void)o; (void)r; *p = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_mops(ITypeInfo *This, MEMBERID m, BSTR *b) { (void)This; (void)m; *b = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cti_lib(ITypeInfo *This, ITypeLib **l, UINT *i) { (void)This; *l = 0; (void)i; return E_NOTIMPL; }
static void STDMETHODCALLTYPE cti_rattr(ITypeInfo *This, TYPEATTR *a) { (void)This; (void)a; }
static void STDMETHODCALLTYPE cti_rfunc(ITypeInfo *This, FUNCDESC *f) { (void)This; (void)f; }
static void STDMETHODCALLTYPE cti_rvar(ITypeInfo *This, VARDESC *v) { (void)This; (void)v; }
static const ITypeInfoVtbl lb_cti_vtbl = {
    cti_qi, cti_addref, cti_release, cti_attr, cti_comp, cti_func, cti_var, cti_names, cti_reft, cti_implf, cti_ids,
    cti_invoke, cti_doc, cti_dll, cti_refti, cti_addr, cti_create, cti_mops, cti_lib, cti_rattr, cti_rfunc, cti_rvar };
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
