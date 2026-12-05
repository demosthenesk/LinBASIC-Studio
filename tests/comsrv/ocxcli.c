/* ocxcli.c - a small container of OLE controls for the test of an .ocx made by LinBASIC (Phase 21.7): what a form of
 * VB6 (oracle DEV-21/axocx, OcxCli.exe) does with LbCtl1.UCDemo, without VB6's runtime:
 *   - its site (IOleClientSite, IOleInPlaceSite, IOleControlSite with the extended control: Extender.Name; IDispatch
 *     with the ambient properties UserMode and Font);
 *   - the properties VB6 kept for UCDemo1 (its stream: the bytes in OcxCli.exe) by IPersistStreamInit::Load, a new
 *     control by InitNew (Controls.Add), the events by its connection point, in-place activation, then a Save and
 *     a Load of the saved stream into a third control.
 * The lines it writes are those of VB6's out.txt (expected/ocxcli.txt) and a few of its own.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later. */
#define COBJMACROS
#include <windows.h>
#include <ole2.h>
#include <olectl.h>
#include <ocidl.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static const unsigned char VB6_STREAM[176] = {   /* Caption "hello", Value 5, BackColor &HFFC0C0, 3000 x 1200 twips */
    0x93, 0xb2, 0x00, 0x00, 0xb0, 0x00, 0x00, 0x00, 0x03, 0x00, 0x08, 0x00, 0x0b, 0xf2, 0x57, 0x47,
    0x20, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x65, 0x00, 0x78, 0x00, 0x74, 0x00, 0x65, 0x00, 0x6e, 0x00,
    0x74, 0x00, 0x78, 0x00, 0xac, 0x14, 0x00, 0x00, 0x03, 0x00, 0x08, 0x00, 0x0a, 0xf2, 0x57, 0x47,
    0x20, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x65, 0x00, 0x78, 0x00, 0x74, 0x00, 0x65, 0x00, 0x6e, 0x00,
    0x74, 0x00, 0x79, 0x00, 0x45, 0x08, 0x00, 0x00, 0x08, 0x00, 0x07, 0x00, 0xad, 0x1a, 0x15, 0xa3,
    0x28, 0x00, 0x00, 0x00, 0x63, 0x00, 0x61, 0x00, 0x70, 0x00, 0x74, 0x00, 0x69, 0x00, 0x6f, 0x00,
    0x6e, 0x00, 0x05, 0x00, 0x00, 0x00, 0x68, 0x00, 0x65, 0x00, 0x6c, 0x00, 0x6c, 0x00, 0x6f, 0x00,
    0x03, 0x00, 0x05, 0x00, 0xe4, 0x90, 0x6e, 0xb7, 0x1c, 0x00, 0x00, 0x00, 0x76, 0x00, 0x61, 0x00,
    0x6c, 0x00, 0x75, 0x00, 0x65, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x09, 0x00,
    0x26, 0x75, 0x25, 0xbe, 0x7c, 0xff, 0xff, 0xff, 0x62, 0x00, 0x61, 0x00, 0x63, 0x00, 0x6b, 0x00,
    0x63, 0x00, 0x6f, 0x00, 0x6c, 0x00, 0x6f, 0x00, 0x72, 0x00, 0xc0, 0xc0, 0xff, 0x00, 0x00, 0x00,
};

static HWND form;
static char evlog[512];
static int focus_in;

/* ---------------------------------------------------------------- the site of a control */
typedef struct site {
    const IOleClientSiteVtbl *cs;
    const IOleInPlaceSiteVtbl *ips;
    const IOleControlSiteVtbl *ocs;
    const IDispatchVtbl *amb;
    const IDispatchVtbl *ext;
    WCHAR name[32];
    RECT pos;
} site;
#define SITE(p, f) ((site *)((char *)(p) - offsetof(site, f)))
static HRESULT site_qi(site *s, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IOleClientSite)) *pv = &s->cs;
    else if (IsEqualGUID(r, &IID_IOleWindow) || IsEqualGUID(r, &IID_IOleInPlaceSite)) *pv = &s->ips;
    else if (IsEqualGUID(r, &IID_IOleControlSite)) *pv = &s->ocs;
    else if (IsEqualGUID(r, &IID_IDispatch)) *pv = &s->amb;
    else { *pv = 0; return E_NOINTERFACE; }
    return S_OK;
}
#define UNK(I, f) \
    static HRESULT STDMETHODCALLTYPE f##_qi(I *This, REFIID r, void **pv) { return site_qi(SITE(This, f), r, pv); } \
    static ULONG STDMETHODCALLTYPE f##_ar(I *This) { (void)This; return 2; } \
    static ULONG STDMETHODCALLTYPE f##_rl(I *This) { (void)This; return 1; }
UNK(IOleClientSite, cs)
UNK(IOleInPlaceSite, ips)
UNK(IOleControlSite, ocs)
UNK(IDispatch, amb)

static HRESULT STDMETHODCALLTYPE cs_SaveObject(IOleClientSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE cs_GetMoniker(IOleClientSite *This, DWORD a, DWORD w, IMoniker **m) { (void)This; (void)a; (void)w; *m = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE cs_GetContainer(IOleClientSite *This, IOleContainer **c) { (void)This; *c = 0; return E_NOINTERFACE; }
static HRESULT STDMETHODCALLTYPE cs_ShowObject(IOleClientSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE cs_OnShowWindow(IOleClientSite *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE cs_RequestNewObjectLayout(IOleClientSite *This) { (void)This; return E_NOTIMPL; }
static const IOleClientSiteVtbl cs_vtbl = { cs_qi, cs_ar, cs_rl, cs_SaveObject, cs_GetMoniker, cs_GetContainer,
                                            cs_ShowObject, cs_OnShowWindow, cs_RequestNewObjectLayout };

static HRESULT STDMETHODCALLTYPE ips_GetWindow(IOleInPlaceSite *This, HWND *h) { (void)This; *h = form; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_CSH(IOleInPlaceSite *This, BOOL b) { (void)This; (void)b; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ips_Can(IOleInPlaceSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnIPA(IOleInPlaceSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnUIA(IOleInPlaceSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_GetWindowContext(IOleInPlaceSite *This, IOleInPlaceFrame **f, IOleInPlaceUIWindow **d,
                                                      LPRECT pos, LPRECT clip, LPOLEINPLACEFRAMEINFO fi)
{
    site *s = SITE(This, ips);
    *f = 0; *d = 0; *pos = s->pos; *clip = s->pos;
    if (fi) { fi->fMDIApp = FALSE; fi->hwndFrame = form; fi->haccel = 0; fi->cAccelEntries = 0; }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ips_Scroll(IOleInPlaceSite *This, SIZE e) { (void)This; (void)e; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnUID(IOleInPlaceSite *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnIPD(IOleInPlaceSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_Discard(IOleInPlaceSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_DAU(IOleInPlaceSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnPosRectChange(IOleInPlaceSite *This, LPCRECT r) { SITE(This, ips)->pos = *r; return S_OK; }
static const IOleInPlaceSiteVtbl ips_vtbl = { ips_qi, ips_ar, ips_rl, ips_GetWindow, ips_CSH, ips_Can, ips_OnIPA, ips_OnUIA,
                                              ips_GetWindowContext, ips_Scroll, ips_OnUID, ips_OnIPD, ips_Discard, ips_DAU,
                                              ips_OnPosRectChange };

static HRESULT STDMETHODCALLTYPE ocs_OnControlInfoChanged(IOleControlSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ocs_Lock(IOleControlSite *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE ocs_GetExtendedControl(IOleControlSite *This, IDispatch **d)
{
    *d = (IDispatch *)&SITE(This, ocs)->ext;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ocs_Transform(IOleControlSite *This, POINTL *a, POINTF *b, DWORD f) { (void)This; (void)a; (void)b; (void)f; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ocs_TA(IOleControlSite *This, MSG *m, DWORD k) { (void)This; (void)m; (void)k; return S_FALSE; }
static HRESULT STDMETHODCALLTYPE ocs_OnFocus(IOleControlSite *This, BOOL f) { (void)This; if (f) focus_in++; return S_OK; }
static HRESULT STDMETHODCALLTYPE ocs_Show(IOleControlSite *This) { (void)This; return E_NOTIMPL; }
static const IOleControlSiteVtbl ocs_vtbl = { ocs_qi, ocs_ar, ocs_rl, ocs_OnControlInfoChanged, ocs_Lock, ocs_GetExtendedControl,
                                              ocs_Transform, ocs_TA, ocs_OnFocus, ocs_Show };

/* the ambient properties */
static HRESULT STDMETHODCALLTYPE d_tic(IDispatch *This, UINT *n) { (void)This; *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE d_ti(IDispatch *This, UINT i, LCID l, ITypeInfo **t) { (void)This; (void)i; (void)l; *t = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE amb_ids(IDispatch *This, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *id)
{ (void)This; (void)r; (void)n; (void)c; (void)l; *id = DISPID_UNKNOWN; return DISP_E_UNKNOWNNAME; }
static HRESULT STDMETHODCALLTYPE amb_invoke(IDispatch *This, DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *dp, VARIANT *res,
                                            EXCEPINFO *ei, UINT *ae)
{
    (void)This; (void)r; (void)l; (void)f; (void)dp; (void)ei; (void)ae;
    if (!res) return E_POINTER;
    VariantInit(res);
    if (id == DISPID_AMBIENT_USERMODE) { res->vt = VT_BOOL; res->boolVal = VARIANT_TRUE; return S_OK; }
    if (id == DISPID_AMBIENT_FONT) {
        FONTDESC fd; memset(&fd, 0, sizeof fd);
        fd.cbSizeofstruct = sizeof fd; fd.lpstrName = (LPOLESTR)L"MS Sans Serif"; fd.cySize.int64 = 82500; fd.sWeight = 400;
        IDispatch *font = 0;
        if (FAILED(OleCreateFontIndirect(&fd, &IID_IFontDisp, (void **)&font))) return E_FAIL;
        res->vt = VT_DISPATCH; res->pdispVal = font;
        return S_OK;
    }
    return DISP_E_MEMBERNOTFOUND;
}
static const IDispatchVtbl amb_vtbl = { amb_qi, amb_ar, amb_rl, d_tic, d_ti, amb_ids, amb_invoke };

/* the extended control (Extender): its Name */
static HRESULT STDMETHODCALLTYPE ext_qi(IDispatch *This, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IDispatch)) { *pv = This; return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE ext_ar(IDispatch *This) { (void)This; return 2; }
static ULONG STDMETHODCALLTYPE ext_rl(IDispatch *This) { (void)This; return 1; }
static HRESULT STDMETHODCALLTYPE ext_ids(IDispatch *This, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *id)
{
    (void)This; (void)r; (void)l;
    for (UINT i = 0; i < c; i++) id[i] = !_wcsicmp(n[i], L"Name") ? 1 : DISPID_UNKNOWN;
    return id[0] == 1 ? S_OK : DISP_E_UNKNOWNNAME;
}
static HRESULT STDMETHODCALLTYPE ext_invoke(IDispatch *This, DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *dp, VARIANT *res,
                                            EXCEPINFO *ei, UINT *ae)
{
    (void)r; (void)l; (void)f; (void)dp; (void)ei; (void)ae;
    if (id != 1 || !res) return DISP_E_MEMBERNOTFOUND;
    VariantInit(res);
    res->vt = VT_BSTR; res->bstrVal = SysAllocString(SITE(This, ext)->name);
    return S_OK;
}
static const IDispatchVtbl ext_vtbl = { ext_qi, ext_ar, ext_rl, d_tic, d_ti, ext_ids, ext_invoke };

/* ---------------------------------------------------------------- the events (UCDemo1_Changed) */
static IID evt_iid;
static HRESULT STDMETHODCALLTYPE snk_qi(IDispatch *This, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IDispatch) || IsEqualGUID(r, &evt_iid)) { *pv = This; return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static HRESULT STDMETHODCALLTYPE snk_invoke(IDispatch *This, DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *dp, VARIANT *res,
                                            EXCEPINFO *ei, UINT *ae)
{
    (void)This; (void)r; (void)l; (void)f; (void)res; (void)ei; (void)ae;
    if (id == 2 && dp && dp->cArgs == 1) {      /* Changed(ByVal NewValue As Long) */
        VARIANT v; VariantInit(&v);
        if (SUCCEEDED(VariantChangeType(&v, &dp->rgvarg[0], 0, VT_I4)))
            snprintf(evlog + strlen(evlog), sizeof evlog - strlen(evlog), "[changed %ld]", (long)v.lVal);
    }
    return S_OK;
}
static const IDispatchVtbl snk_vtbl = { snk_qi, ext_ar, ext_rl, d_tic, d_ti, amb_ids, snk_invoke };
static struct { const IDispatchVtbl *v; } sink = { &snk_vtbl };

/* ---------------------------------------------------------------- calls by name */
static HRESULT call(IDispatch *d, const WCHAR *name, WORD flags, VARIANT *args, int n, VARIANT *res)
{
    DISPID id = 0, put = DISPID_PROPERTYPUT;
    if (name && FAILED(IDispatch_GetIDsOfNames(d, &IID_NULL, (LPOLESTR *)&name, 1, 0, &id))) return DISP_E_UNKNOWNNAME;
    DISPPARAMS dp = { args, (flags & DISPATCH_PROPERTYPUT) ? &put : 0, (UINT)n, (flags & DISPATCH_PROPERTYPUT) ? 1u : 0u };
    if (res) VariantInit(res);
    return IDispatch_Invoke(d, id, &IID_NULL, 0, flags, &dp, res, 0, 0);
}
static void get_text(IDispatch *d, const WCHAR *name, char *out, int n)
{
    VARIANT v, s; VariantInit(&s);
    out[0] = 0;
    if (FAILED(call(d, name, DISPATCH_PROPERTYGET | DISPATCH_METHOD, 0, 0, &v))) { snprintf(out, n, "(error)"); return; }
    if (v.vt == VT_BOOL) { snprintf(out, n, "%s", v.boolVal ? "True" : "False"); VariantClear(&v); return; }
    if (SUCCEEDED(VariantChangeType(&s, &v, 0, VT_BSTR))) WideCharToMultiByte(CP_UTF8, 0, s.bstrVal, -1, out, n, 0, 0);
    VariantClear(&v); VariantClear(&s);
}
static long get_long(IDispatch *d, const WCHAR *name)
{
    VARIANT v, l; VariantInit(&l);
    if (FAILED(call(d, name, DISPATCH_PROPERTYGET, 0, 0, &v))) return -1;
    long r = SUCCEEDED(VariantChangeType(&l, &v, 0, VT_I4)) ? l.lVal : -1;
    VariantClear(&v);
    return r;
}

/* a control in a site: made, its properties loaded (a stream, or new), in place in the form */
static IOleObject *make(site *s, const WCHAR *name, IStream *stm, int top)
{
    CLSID c;
    if (FAILED(CLSIDFromProgID(L"LbCtl1.UCDemo", &c))) { printf("LbCtl1.UCDemo not registered\n"); return 0; }
    IOleObject *o = 0;
    HRESULT hr = CoCreateInstance(&c, 0, CLSCTX_INPROC_SERVER, &IID_IOleObject, (void **)&o);
    if (FAILED(hr)) { printf("CoCreateInstance: %08lx\n", (unsigned long)hr); return 0; }
    s->cs = &cs_vtbl; s->ips = &ips_vtbl; s->ocs = &ocs_vtbl; s->amb = &amb_vtbl; s->ext = &ext_vtbl;
    lstrcpynW(s->name, name, 32);
    SetRect(&s->pos, 16, top, 216, top + 80);
    DWORD misc = 0;
    IOleObject_GetMiscStatus(o, DVASPECT_CONTENT, &misc);
    if (misc & OLEMISC_SETCLIENTSITEFIRST) IOleObject_SetClientSite(o, (IOleClientSite *)&s->cs);
    IPersistStreamInit *ps = 0;
    if (FAILED(IOleObject_QueryInterface(o, &IID_IPersistStreamInit, (void **)&ps))) { printf("no IPersistStreamInit\n"); return o; }
    hr = stm ? IPersistStreamInit_Load(ps, stm) : IPersistStreamInit_InitNew(ps);
    if (FAILED(hr)) printf("Load: %08lx\n", (unsigned long)hr);
    IPersistStreamInit_Release(ps);
    if (!(misc & OLEMISC_SETCLIENTSITEFIRST)) IOleObject_SetClientSite(o, (IOleClientSite *)&s->cs);
    hr = IOleObject_DoVerb(o, OLEIVERB_INPLACEACTIVATE, 0, (IOleClientSite *)&s->cs, 0, form, &s->pos);
    if (FAILED(hr)) printf("DoVerb: %08lx\n", (unsigned long)hr);
    return o;
}
static void pump(void)
{
    MSG m;
    for (int i = 0; i < 50; i++) {
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        Sleep(10);
    }
}
static void close_it(IOleObject *o)
{
    IOleInPlaceObject *ip = 0;
    if (SUCCEEDED(IOleObject_QueryInterface(o, &IID_IOleInPlaceObject, (void **)&ip))) {
        IOleInPlaceObject_InPlaceDeactivate(ip);
        IOleInPlaceObject_Release(ip);
    }
    IOleObject_Close(o, OLECLOSE_NOSAVE);
    IOleObject_SetClientSite(o, 0);
    IOleObject_Release(o);
}

int main(void)
{
    setvbuf(stdout, 0, _IONBF, 0);
    OleInitialize(0);
    WNDCLASSW wc; memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(0); wc.lpszClassName = L"LbOcxCli";
    RegisterClassW(&wc);
    form = CreateWindowExW(0, L"LbOcxCli", L"OcxCli", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 0, 0, 300, 240, 0, 0, wc.hInstance, 0);
    static site s1, s2, s3;
    IStream *stm = 0;
    CreateStreamOnHGlobal(0, TRUE, &stm);
    ULONG wr; LARGE_INTEGER z; z.QuadPart = 0;
    IStream_Write(stm, VB6_STREAM, sizeof VB6_STREAM, &wr);
    IStream_Seek(stm, z, STREAM_SEEK_SET, 0);
    IOleObject *o1 = make(&s1, L"UCDemo1", stm, 16);
    IStream_Release(stm);
    if (!o1) return 1;
    {                                           /* saved again at once: VB6's own bytes (the names' hash, the order) */
        IPersistStreamInit *ps = 0; IStream *st = 0; HGLOBAL hg = 0;
        CreateStreamOnHGlobal(0, TRUE, &st);
        if (SUCCEEDED(IOleObject_QueryInterface(o1, &IID_IPersistStreamInit, (void **)&ps))) {
            IPersistStreamInit_Save(ps, st, FALSE);
            IPersistStreamInit_Release(ps);
        }
        STATSTG sg; memset(&sg, 0, sizeof sg);
        IStream_Stat(st, &sg, STATFLAG_NONAME);
        GetHGlobalFromStream(st, &hg);
        const unsigned char *p = (const unsigned char *)GlobalLock(hg);
        unsigned len = (unsigned)sg.cbSize.QuadPart, at = 0;
        while (at < len && at < sizeof VB6_STREAM && p[at] == VB6_STREAM[at]) at++;
        if (at == len && len == sizeof VB6_STREAM) printf("stream: as VB6's\n");
        else printf("stream: differs at %u (%u bytes)\n", at, len);
        GlobalUnlock(hg);
        IStream_Release(st);
    }
    IDispatch *d = 0;
    IOleObject_QueryInterface(o1, &IID_IDispatch, (void **)&d);
    /* its events */
    IProvideClassInfo2 *pci = 0;
    DWORD cookie = 0;
    if (SUCCEEDED(IOleObject_QueryInterface(o1, &IID_IProvideClassInfo2, (void **)&pci))) {
        IProvideClassInfo2_GetGUID(pci, GUIDKIND_DEFAULT_SOURCE_DISP_IID, &evt_iid);
        IProvideClassInfo2_Release(pci);
        IConnectionPointContainer *cpc = 0; IConnectionPoint *cp = 0;
        if (SUCCEEDED(IOleObject_QueryInterface(o1, &IID_IConnectionPointContainer, (void **)&cpc)) &&
            SUCCEEDED(IConnectionPointContainer_FindConnectionPoint(cpc, &evt_iid, &cp))) {
            IConnectionPoint_Advise(cp, (IUnknown *)&sink, &cookie);
            IConnectionPoint_Release(cp);
        }
        if (cpc) IConnectionPointContainer_Release(cpc);
    } else printf("no IProvideClassInfo2\n");
    char t[256];
    get_text(d, L"Caption", t, sizeof t); printf("caption: %s\n", t);
    printf("value: %ld\n", get_long(d, L"Value"));
    printf("backcolor: %lX\n", get_long(d, L"BackColor"));
    get_text(d, L"Log", t, sizeof t); printf("log: %s\n", t);
    VARIANT a; VariantInit(&a); a.vt = VT_I4; a.lVal = 3;
    call(d, L"Increment", DISPATCH_METHOD, &a, 1, 0);
    a.lVal = 10;
    call(d, 0, DISPATCH_PROPERTYPUT, &a, 1, 0);          /* UCDemo1 = 10: its default member, Value */
    printf("value2: %ld\n", get_long(d, L"Value"));
    get_text(d, L"UserModeNow", t, sizeof t); printf("usermode: %s\n", t);
    get_text(d, L"AmbientFont", t, sizeof t); printf("font: %s\n", t);
    /* Controls.Add("LbCtl1.UCDemo", "Dyn1"): a new one (InitProperties: its Caption is the Extender's Name) */
    IOleObject *o2 = make(&s2, L"Dyn1", 0, 120);
    if (o2) {
        IDispatch *d2 = 0;
        IOleObject_QueryInterface(o2, &IID_IDispatch, (void **)&d2);
        char c2[64], l2[64];
        get_text(d2, L"Caption", c2, sizeof c2); get_text(d2, L"Log", l2, sizeof l2);
        printf("dyn: %s %s\n", c2, l2);
        IDispatch_Release(d2);
    }
    printf("events: %s\n", evlog);
    pump();
    /* what a container keeps of it: Save, then the saved stream loaded into another control */
    IPersistStreamInit *ps = 0; IStream *st2 = 0;
    CreateStreamOnHGlobal(0, TRUE, &st2);
    if (SUCCEEDED(IOleObject_QueryInterface(o1, &IID_IPersistStreamInit, (void **)&ps))) {
        printf("dirty: %s\n", IPersistStreamInit_IsDirty(ps) == S_OK ? "yes" : "no");
        HRESULT hr = IPersistStreamInit_Save(ps, st2, TRUE);
        printf("save: %s, dirty: %s\n", SUCCEEDED(hr) ? "ok" : "failed", IPersistStreamInit_IsDirty(ps) == S_OK ? "yes" : "no");
        IPersistStreamInit_Release(ps);
    }
    IStream_Seek(st2, z, STREAM_SEEK_SET, 0);
    IOleObject *o3 = make(&s3, L"UCDemo3", st2, 200);
    IStream_Release(st2);
    if (o3) {
        IDispatch *d3 = 0;
        IOleObject_QueryInterface(o3, &IID_IDispatch, (void **)&d3);
        char c3[64], l3[64];
        get_text(d3, L"Caption", c3, sizeof c3); get_text(d3, L"Log", l3, sizeof l3);
        printf("loaded: %s %ld %lX %s\n", c3, get_long(d3, L"Value"), get_long(d3, L"BackColor"), l3);
        SIZEL sz; IOleObject_GetExtent(o3, DVASPECT_CONTENT, &sz);
        printf("extent: %ld %ld\n", (long)sz.cx, (long)sz.cy);
        IDispatch_Release(d3);
        close_it(o3);
    }
    IOleInPlaceObject *ip = 0; HWND h = 0;
    if (SUCCEEDED(IOleObject_QueryInterface(o1, &IID_IOleInPlaceObject, (void **)&ip))) {
        IOleInPlaceObject_GetWindow(ip, &h);
        /* (its place and size: Wine without a display keeps none) */
        printf("window: %s\n", GetParent(h) == form ? "in the form" : "elsewhere");
        IOleInPlaceObject_Release(ip);
    }
    IDispatch_Release(d);
    if (o2) close_it(o2);
    close_it(o1);
    printf("closed\n");
    DestroyWindow(form);
    OleUninitialize();
    return 0;
}
