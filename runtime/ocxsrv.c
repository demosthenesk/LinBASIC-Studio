/* ocxsrv.c - the user controls of an .ocx made by LinBASIC Studio (Phase 21.7, Windows only).
 *
 * An ActiveX control project (Type=Control) is made as a COM server (comserver.c) whose user controls are
 * controls of OLE: their containers (a form of VB6, of LinBASIC, a page of Internet Explorer ...) make them and
 * talk to them through IOleObject, IOleInPlaceObject, IOleInPlaceActiveObject, IOleControl, IPersistStreamInit,
 * IPersistPropertyBag and IViewObject2. They are given with the object's wrapper (com.c: its identity, its dual
 * interface _UCDemo, its connection point of the events, IProvideClassInfo) by vb_com_qi_hook; the state of each
 * control (its site, its window) lives here until its wrapper goes (vb_com_ccw_gone_hook).
 * The user control itself (its window of Qt in the container's window, Extender, Ambient, the PropertyBag of its
 * ReadProperties / WriteProperties) is forms/ocxhost.inc's.
 * The properties a container keeps (IPersistStreamInit): VB6's own stream (oracle DEV-21/axocx, OcxCli.exe):
 *   u32 0xB293, u32 the size of the stream, then each property: VARTYPE u16, the length of its name u16, a hash
 *   u32, the offset of the next one i32 (the last one: back to the first), the name (lower case, UTF-16), the value
 *   (a String: u32 its characters, then UTF-16), padded to 4 bytes. _ExtentX and _ExtentY (HIMETRIC) come first.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception. */
#ifdef _WIN32
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <olectl.h>
#include <ocidl.h>
#include <stddef.h>
#define VB_WINDOWS_VT
#include "vbrt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

extern const vb_comsrv vb_comsrv_def;
extern VB_IMPORT vb_i32 (*vb_com_qi_hook)(vbobj o, void *identity, const void *riid, void **pv);   /* (vbrt.dll: tcc) */
extern VB_IMPORT void (*vb_com_ccw_gone_hook)(vbobj o);
vb_i32 vb_com_error_out(void);
void vb_err_clear_pending(void);
#include <wctype.h>

/* forms/ocxhost.inc */
void vbf_ocx_attach(vbobj uc, void *site, const vbf_ocx_cb *cb);
void vbf_ocx_detach(vbobj uc);
int vbf_ocx_load(vbobj uc, vbf_ocx_reader rd, void *ctx);
void vbf_ocx_save(vbobj uc, vbf_ocx_writer wr, void *ctx);
void *vbf_ocx_show(vbobj uc, void *parent, int x, int y, int w, int h);
void vbf_ocx_move(vbobj uc, int x, int y, int w, int h);
void vbf_ocx_hide(vbobj uc);
void vbf_ocx_extent(vbobj uc, double *w, double *h);
void vbf_ocx_set_extent(vbobj uc, double w, double h);
int vbf_ocx_image(vbobj uc, int *w, int *h, const unsigned char **bits);
void vbf_ocx_ambient_changed(vbobj uc, const char *name);
void vbf_ocx_focus(vbobj uc);
void *vbf_ocx_stream_parse(const void *d, int n, vb_i32 *extx, vb_i32 *exty);
int vbf_ocx_load_parsed(vbobj uc, void *bag);
int vbf_ocx_stream_save(vbobj uc, vb_i32 extx, vb_i32 exty, void **out, int *n);
int vbf_font_desc(vbvar v, char *name, int nn, double *size, int *weight, int *italic, int *underline, int *strike, int *charset);
vbvar vbf_font_make(const char *name, double size, int weight, int italic, int underline, int strike, int charset);
int vbf_pic_bytes(vbvar v, void **out, int *n);
vbvar vbf_pic_make(const void *d, int n);
/* forms/ppghost.inc: property pages, windowless controls */
void vbf_ppg_attach(vbobj pg, void *site, const vbf_ppg_cb *cb);
void vbf_ppg_detach(vbobj pg);
void vbf_ppg_select(vbobj pg, vb_i32 n, const vbvar *objs);
int vbf_ppg_apply(vbobj pg);
int vbf_ppg_dirty(vbobj pg);
void vbf_ppg_edit(vbobj pg, const char *prop);
void vbf_ppg_info(vbobj pg, char *title, int n, int *w, int *h);
void vbf_ocx_windowless(vbobj uc, int x, int y, int w, int h);
int vbf_ocx_mouse(vbobj uc, int kind, int button, int shift, int x, int y);
int vbf_ocx_hit(vbobj uc, int x, int y);
int vbf_ocx_image_alpha(vbobj uc, int *w, int *h, const unsigned char **bits);
void vbf_ps_com_saver(int (*fn)(vbobj o, void **bytes, int *n));

/* VBRT_OCX_LOG=<file>: what the container asks of the controls (a container shows no stderr) */
#include <stdarg.h>
static void T(const char *fmt, ...)
{
    const char *f = getenv("VBRT_OCX_LOG");
    if (!f && !getenv("VBRT_TRACE")) return;
#ifdef VB_DLL_IMPORT
    FILE *o = f ? fopen(f, "a") : 0;            /* (a server of tcc: the file only; msvcrt's stderr is not mingw's) */
#else
    FILE *o = f ? fopen(f, "a") : stderr;
#endif
    if (!o) return;
    va_list a; va_start(a, fmt);
    fputs("ocx: ", o); vfprintf(o, fmt, a); fputc('\n', o);
    va_end(a);
    if (f) fclose(o); else fflush(o);
}

#define OCX_MAGIC 0xB293u
#define OCX_MISC 131473                         /* MiscStatus\1 of VB6's user controls (0x20191) */

typedef struct ocx {
    const IOleObjectVtbl *oo;
    const IOleInPlaceObjectWindowlessVtbl *ipo;   /* (IOleInPlaceObject too) */
    const IOleInPlaceActiveObjectVtbl *ipao;
    const IOleControlVtbl *oc;
    const IPersistStreamInitVtbl *psi;
    const IPersistPropertyBagVtbl *ppb;
    const IViewObjectExVtbl *vo;               /* (IViewObject, IViewObject2 too) */
    const IPersistStorageVtbl *pst;
    const IQuickActivateVtbl *qa;
    const ISpecifyPropertyPagesVtbl *spp;
    IUnknown *outer;                            /* the wrapper: the identity (not counted: it has us) */
    vbobj obj;                                  /* the user control (the wrapper's) */
    const vb_comsrv_class *cls;
    IOleClientSite *site;
    IOleInPlaceSite *ips;
    IOleInPlaceSiteWindowless *ipsw;            /* activated without a window (Windowless = True) */
    IOleInPlaceFrame *frame;                    /* the container's frame: SetActiveObject (UI activation) */
    IOleAdviseHolder *oah;
    IAdviseSink *vsink; DWORD vsink_aspects, vsink_advf;
    HWND hwnd, parent, watched;
    RECT pos;
    SIZEL ext; int has_ext;                     /* its extent (HIMETRIC): SetExtent, its stream, its own size - not the
                                                   rectangle of its place (VB6 saves 4233 x 1588 at 120 x 40: ppcli.c) */
    int active, uiactive, dirty, frozen, loaded;
    int captured;                               /* the site's capture of the mouse (windowless: a button down) */
    struct ocx *next;
} ocx;
static ocx *ocxs;
#define OCX_OF(p, f) ((ocx *)((char *)(p) - offsetof(ocx, f)))

static int guid_of(const char *s, GUID *g)
{
    WCHAR w[64];
    return s && MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 64) > 0 && SUCCEEDED(CLSIDFromString(w, g));
}
static const vb_comsrv_class *class_of(vbobj o)
{
    o = vb_oid(o);
    if (!o || !o->cls || !o->cls->name) return 0;
    for (int i = 0; i < vb_comsrv_def.n; i++)
        if (!_stricmp(o->cls->name, vb_comsrv_def.classes[i].name)) return &vb_comsrv_def.classes[i];
    return 0;
}
static void clsid_of(ocx *x, CLSID *c)
{
    if (!x->cls || !guid_of(x->cls->clsid, c)) memset(c, 0, sizeof *c);
}
/* an error of the user control's code (ReadProperties ...): the HRESULT for its container */
static HRESULT err_out(void)
{
    if (!vb_errpend) return S_OK;
    HRESULT hr = vb_com_error_out();
    return FAILED(hr) ? hr : E_FAIL;
}

/* ---------------------------------------------------------------- what the user control asks of its container */
static const struct { const char *name; DISPID id; } AMBIENT[] = {
    { "backcolor", DISPID_AMBIENT_BACKCOLOR }, { "displayname", DISPID_AMBIENT_DISPLAYNAME },
    { "font", DISPID_AMBIENT_FONT }, { "forecolor", DISPID_AMBIENT_FORECOLOR },
    { "localeid", DISPID_AMBIENT_LOCALEID }, { "messagereflect", DISPID_AMBIENT_MESSAGEREFLECT },
    { "scaleunits", DISPID_AMBIENT_SCALEUNITS }, { "textalign", DISPID_AMBIENT_TEXTALIGN },
    { "usermode", DISPID_AMBIENT_USERMODE }, { "uidead", DISPID_AMBIENT_UIDEAD },
    { "showgrabhandles", DISPID_AMBIENT_SHOWGRABHANDLES }, { "showhatching", DISPID_AMBIENT_SHOWHATCHING },
    { "displayasdefault", DISPID_AMBIENT_DISPLAYASDEFAULT }, { "supportsmnemonics", DISPID_AMBIENT_SUPPORTSMNEMONICS },
    { "autoclip", DISPID_AMBIENT_AUTOCLIP }, { "appearance", DISPID_AMBIENT_APPEARANCE },
    { "palette", DISPID_AMBIENT_PALETTE }, { "righttoleft", -732 }, { "toptobottom", -733 },
};
static int cb_ambient(void *site, const char *name, vbvar *out)
{
    ocx *x = (ocx *)site;
    DISPID id = 0; int known = 0;
    for (size_t i = 0; i < sizeof AMBIENT / sizeof AMBIENT[0]; i++)
        if (!strcmp(name, AMBIENT[i].name)) { id = AMBIENT[i].id; known = 1; break; }
    if (!known || !x->site) return 0;
    IDispatch *d = 0;
    if (FAILED(IOleClientSite_QueryInterface(x->site, &IID_IDispatch, (void **)&d)) || !d) return 0;
    DISPPARAMS dp = { 0, 0, 0, 0 };
    VARIANT v; VariantInit(&v);
    HRESULT hr = IDispatch_Invoke(d, id, &IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYGET, &dp, &v, 0, 0);
    IDispatch_Release(d);
    if (FAILED(hr) || v.vt == VT_EMPTY) { VariantClear(&v); return 0; }
    *out = vb_com_from_variant(&v);
    VariantClear(&v);
    return !vb_errpend;
}
static int cb_extender(void *site, vbvar *out)
{
    ocx *x = (ocx *)site;
    IOleControlSite *cs = 0;
    if (!x->site || FAILED(IOleClientSite_QueryInterface(x->site, &IID_IOleControlSite, (void **)&cs)) || !cs) return 0;
    IDispatch *d = 0;
    HRESULT hr = IOleControlSite_GetExtendedControl(cs, &d);
    IOleControlSite_Release(cs);
    if (FAILED(hr) || !d) return 0;
    VARIANT v; VariantInit(&v);
    v.vt = VT_DISPATCH; v.pdispVal = d;
    *out = vb_com_from_variant(&v);
    VariantClear(&v);
    return !vb_errpend;
}
static void cb_changed(void *site, const char *prop) { (void)prop; ((ocx *)site)->dirty = 1; }
static LONG him_of(double tw);
static void ext_keep(ocx *x, LONG cx, LONG cy);
static void cb_size_req(void *site, double w, double h)
{
    ocx *x = (ocx *)site;
    ext_keep(x, him_of(w), him_of(h));
    if (x->active && x->ips) {                  /* the container places it again (SetObjectRects) */
        RECT r = x->pos;
        r.right = r.left + (LONG)(w / 15 + 0.5); r.bottom = r.top + (LONG)(h / 15 + 0.5);
        if (SUCCEEDED(IOleInPlaceSite_OnPosRectChange(x->ips, &r))) return;
    }
    vbf_ocx_set_extent(x->obj, w, h);
}
static void *cb_container_hwnd(void *site)
{
    ocx *x = (ocx *)site;
    HWND h = x->parent;
    if (!h && x->site) {
        IOleInPlaceSite *ips = 0;
        if (SUCCEEDED(IOleClientSite_QueryInterface(x->site, &IID_IOleInPlaceSite, (void **)&ips)) && ips) {
            IOleInPlaceSite_GetWindow(ips, &h);
            IOleInPlaceSite_Release(ips);
        }
    }
    return (void *)h;
}
static const vbf_ocx_cb CALLBACKS = { cb_ambient, cb_extender, cb_changed, cb_size_req, cb_container_hwnd };

/* ---------------------------------------------------------------- the focus: the container is told (as the user
   controls of VB6 do: UI activation, IOleControlSite::OnFocus), which is how it knows its active control and
   activates its form (VB6: Form_Activate after the focus went into the control) */
static void ui_activate(ocx *x);
static void on_focus(ocx *x, int in)
{
    T("focus %d", in);
    if (in && !x->uiactive && x->ips) ui_activate(x);
    IOleControlSite *cs = 0;
    if (x->site && SUCCEEDED(IOleClientSite_QueryInterface(x->site, &IID_IOleControlSite, (void **)&cs)) && cs) {
        IOleControlSite_OnFocus(cs, in);
        IOleControlSite_Release(cs);
    }
}
static const char PROP_OCX[] = "LbOcx", PROP_PROC[] = "LbOcxProc";
static LRESULT CALLBACK ocx_wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    WNDPROC old = (WNDPROC)GetPropA(h, PROP_PROC);
    ocx *x = (ocx *)GetPropA(h, PROP_OCX);
    if (x && m == WM_SETFOCUS) on_focus(x, 1);
    else if (x && m == WM_KILLFOCUS) on_focus(x, 0);
    if (m == WM_NCDESTROY && old) {             /* (the window goes: our hold on it too) */
        SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)old);
        RemovePropA(h, PROP_PROC); RemovePropA(h, PROP_OCX);
    }
    return old ? CallWindowProcW(old, h, m, w, l) : DefWindowProcW(h, m, w, l);
}
static void watch_window(ocx *x)
{
    if (!x->hwnd || GetPropA(x->hwnd, PROP_PROC)) { if (x->hwnd) { SetPropA(x->hwnd, PROP_OCX, (HANDLE)x); x->watched = x->hwnd; } return; }
    SetPropA(x->hwnd, PROP_OCX, (HANDLE)x);
    x->watched = x->hwnd;
    SetPropA(x->hwnd, PROP_PROC, (HANDLE)GetWindowLongPtrW(x->hwnd, GWLP_WNDPROC));
    SetWindowLongPtrW(x->hwnd, GWLP_WNDPROC, (LONG_PTR)ocx_wndproc);
}

/* ---------------------------------------------------------------- in-place activation */
static void ui_activate(ocx *x)
{
    if (x->uiactive || !x->ips) return;
    x->uiactive = 1;
    IOleInPlaceSite_OnUIActivate(x->ips);
    if (x->frame) IOleInPlaceFrame_SetActiveObject(x->frame, (IOleInPlaceActiveObject *)&x->ipao, 0);
}
static void ui_deactivate(ocx *x)
{
    if (!x->uiactive) return;
    x->uiactive = 0;
    if (x->frame) IOleInPlaceFrame_SetActiveObject(x->frame, 0, 0);
    if (x->ips) IOleInPlaceSite_OnUIDeactivate(x->ips, FALSE);
}
static HRESULT activate(ocx *x, LONG verb, const RECT *rect)
{
    if (!x->site) return E_UNEXPECTED;
    if (!x->ips && (FAILED(IOleClientSite_QueryInterface(x->site, &IID_IOleInPlaceSite, (void **)&x->ips)) || !x->ips)) {
        x->ips = 0;
        return E_NOTIMPL;
    }
    if (!x->active) {
        if (IOleInPlaceSite_CanInPlaceActivate(x->ips) != S_OK) return E_FAIL;
        /* Windowless = True in a container that has windowless controls (a form of VB6, Internet Explorer): no window
           (OnInPlaceActivateEx with ACTIVATE_WINDOWLESS, as VB6's: oracle DEV-21/axocx2, ppcli.c) */
        IOleInPlaceSiteWindowless *wl = 0;
        if (x->cls && (x->cls->flags & VBC_WINDOWLESS) &&
            SUCCEEDED(IOleInPlaceSite_QueryInterface(x->ips, &IID_IOleInPlaceSiteWindowless, (void **)&wl)) && wl &&
            IOleInPlaceSiteWindowless_CanWindowlessActivate(wl) != S_OK) {
            IOleInPlaceSiteWindowless_Release(wl);
            wl = 0;
        }
        if (wl) {
            BOOL noredraw = FALSE;
            IOleInPlaceSiteWindowless_OnInPlaceActivateEx(wl, &noredraw, ACTIVATE_WINDOWLESS);
            x->ipsw = wl;
        } else IOleInPlaceSite_OnInPlaceActivate(x->ips);
        HWND parent = 0;
        IOleInPlaceSite_GetWindow(x->ips, &parent);
        IOleInPlaceFrame *fr = 0; IOleInPlaceUIWindow *doc = 0;
        RECT pos = { 0, 0, 0, 0 }, clip = { 0, 0, 0, 0 };
        OLEINPLACEFRAMEINFO fi; memset(&fi, 0, sizeof fi); fi.cb = sizeof fi;
        if (SUCCEEDED(IOleInPlaceSite_GetWindowContext(x->ips, &fr, &doc, &pos, &clip, &fi))) {
            if (x->frame) IOleInPlaceFrame_Release(x->frame);
            x->frame = fr;
            if (doc) IOleInPlaceUIWindow_Release(doc);
        }
        if (rect) pos = *rect;
        x->parent = parent; x->pos = pos;
        if (x->ipsw) {
            vbf_ocx_windowless(x->obj, pos.left, pos.top, pos.right - pos.left, pos.bottom - pos.top);
            x->active = 1; x->hwnd = 0;
            T("in place without a window %ld,%ld %ldx%ld", (long)pos.left, (long)pos.top,
              (long)(pos.right - pos.left), (long)(pos.bottom - pos.top));
            IOleInPlaceSiteWindowless_InvalidateRect(x->ipsw, &pos, TRUE);
        } else {
            HWND fg0 = GetForegroundWindow(), f0 = GetFocus();
            x->hwnd = (HWND)vbf_ocx_show(x->obj, parent, pos.left, pos.top, pos.right - pos.left, pos.bottom - pos.top);
            x->active = 1;
            /* the window of Qt was a window of its own for a moment, and took the activation and the focus: given
               back, or the container's form is never activated (VB6: no Form_Activate; oracle DEV-21/axocx) */
            HWND fg = GetForegroundWindow(), f = GetFocus();
            if (x->hwnd && (fg == x->hwnd || IsChild(x->hwnd, fg)) && fg0 && fg0 != x->hwnd) SetForegroundWindow(fg0);
            if (x->hwnd && (f == x->hwnd || IsChild(x->hwnd, f)) && f0 != f) SetFocus(f0);
            watch_window(x);
            T("in place %ld,%ld %ldx%ld in %p: window %p style %08lx parent %p; foreground %p -> %p -> %p, focus %p -> %p -> %p",
              (long)pos.left, (long)pos.top, (long)(pos.right - pos.left), (long)(pos.bottom - pos.top), (void *)parent,
              (void *)x->hwnd, (unsigned long)GetWindowLongA(x->hwnd, GWL_STYLE), (void *)GetParent(x->hwnd),
              (void *)fg0, (void *)fg, (void *)GetForegroundWindow(), (void *)f0, (void *)f, (void *)GetFocus());
        }
    }
    if (verb == OLEIVERB_UIACTIVATE && !x->uiactive) {
        ui_activate(x);
        vbf_ocx_focus(x->obj);
    }
    return err_out();
}
static void deactivate(ocx *x)
{
    T("deactivate (active %d)", x->active);
    if (!x->active) return;
    ui_deactivate(x);
    vbf_ocx_hide(x->obj);
    x->active = 0; x->hwnd = 0;
    if (x->ipsw) {
        IOleInPlaceSiteWindowless_OnInPlaceDeactivateEx(x->ipsw, TRUE);
        IOleInPlaceSiteWindowless_Release(x->ipsw); x->ipsw = 0;
    } else if (x->ips) IOleInPlaceSite_OnInPlaceDeactivate(x->ips);
    if (x->frame) { IOleInPlaceFrame_Release(x->frame); x->frame = 0; }
    vb_err_clear_pending();
}

/* ---------------------------------------------------------------- IUnknown of each interface: the wrapper's */
#define UNK(I, f) \
    static HRESULT STDMETHODCALLTYPE f##_qi(I *This, REFIID r, void **pv) { return IUnknown_QueryInterface(OCX_OF(This, f)->outer, r, pv); } \
    static ULONG STDMETHODCALLTYPE f##_addref(I *This) { return IUnknown_AddRef(OCX_OF(This, f)->outer); } \
    static ULONG STDMETHODCALLTYPE f##_release(I *This) { return IUnknown_Release(OCX_OF(This, f)->outer); }
UNK(IOleObject, oo)
UNK(IOleInPlaceObject, ipo)
UNK(IOleInPlaceActiveObject, ipao)
UNK(IOleControl, oc)
UNK(IPersistStreamInit, psi)
UNK(IPersistPropertyBag, ppb)
UNK(IViewObjectEx, vo)
UNK(IPersistStorage, pst)
UNK(IQuickActivate, qa)
UNK(ISpecifyPropertyPages, spp)
static HRESULT STDMETHODCALLTYPE vo_SetAdvise(IViewObjectEx *This, DWORD aspects, DWORD advf, IAdviseSink *s);

/* ---------------------------------------------------------------- IOleObject */
static HRESULT STDMETHODCALLTYPE oo_SetClientSite(IOleObject *This, IOleClientSite *s)
{
    T("SetClientSite %p", (void *)s);
    ocx *x = OCX_OF(This, oo);
    if (s) IOleClientSite_AddRef(s);
    if (x->ips && !s) { IOleInPlaceSite_Release(x->ips); x->ips = 0; }
    if (x->site) IOleClientSite_Release(x->site);
    x->site = s;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_GetClientSite(IOleObject *This, IOleClientSite **s)
{
    ocx *x = OCX_OF(This, oo);
    if (!s) return E_POINTER;
    *s = x->site;
    if (x->site) IOleClientSite_AddRef(x->site);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_SetHostNames(IOleObject *This, LPCOLESTR a, LPCOLESTR b) { (void)This; (void)a; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_Close(IOleObject *This, DWORD save) { (void)save; T("Close"); deactivate(OCX_OF(This, oo)); T("Close done"); return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_SetMoniker(IOleObject *This, DWORD w, IMoniker *m) { (void)This; (void)w; (void)m; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_GetMoniker(IOleObject *This, DWORD a, DWORD w, IMoniker **m)
{ (void)This; (void)a; (void)w; if (m) *m = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_InitFromData(IOleObject *This, IDataObject *d, BOOL c, DWORD r)
{ (void)This; (void)d; (void)c; (void)r; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_GetClipboardData(IOleObject *This, DWORD r, IDataObject **d)
{ (void)This; (void)r; if (d) *d = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_DoVerb(IOleObject *This, LONG verb, LPMSG msg, IOleClientSite *as, LONG li, HWND parent, LPCRECT rect)
{
    T("DoVerb %ld", (long)verb);
    (void)msg; (void)li; (void)parent;
    ocx *x = OCX_OF(This, oo);
    if (as && !x->site) oo_SetClientSite(This, as);
    switch (verb) {
    case OLEIVERB_PRIMARY: case OLEIVERB_SHOW: case OLEIVERB_INPLACEACTIVATE: case OLEIVERB_UIACTIVATE:
        return activate(x, verb, rect);
    case OLEIVERB_HIDE:
        vbf_ocx_hide(x->obj);
        return S_OK;
    case OLEIVERB_DISCARDUNDOSTATE:
        return S_OK;
    case OLEIVERB_OPEN:
        return E_NOTIMPL;
    }
    return OLEOBJ_S_INVALIDVERB;
}
static HRESULT STDMETHODCALLTYPE oo_EnumVerbs(IOleObject *This, IEnumOLEVERB **e)
{
    CLSID c; clsid_of(OCX_OF(This, oo), &c);
    return OleRegEnumVerbs(&c, e);
}
static HRESULT STDMETHODCALLTYPE oo_Update(IOleObject *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_IsUpToDate(IOleObject *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_GetUserClassID(IOleObject *This, CLSID *c)
{
    if (!c) return E_POINTER;
    clsid_of(OCX_OF(This, oo), c);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_GetUserType(IOleObject *This, DWORD form, LPOLESTR *s)
{
    CLSID c; clsid_of(OCX_OF(This, oo), &c);
    return OleRegGetUserType(&c, form, s);
}
/* the size: HIMETRIC for OLE, twips for the user control */
static double twips_of(LONG him) { return (double)(LONG)((double)him * 1440.0 / 2540.0 + 0.5); }
static LONG him_of(double tw) { return (LONG)(tw * 2540.0 / 1440.0 + 0.5); }
static void ext_keep(ocx *x, LONG cx, LONG cy) { x->ext.cx = cx; x->ext.cy = cy; x->has_ext = 1; }
static void ext_of_control(ocx *x)
{
    double w = 0, h = 0;
    vbf_ocx_extent(x->obj, &w, &h);
    ext_keep(x, him_of(w), him_of(h));
}
static HRESULT STDMETHODCALLTYPE oo_SetExtent(IOleObject *This, DWORD aspect, SIZEL *s)
{
    T("SetExtent %ld %ld", s ? (long)s->cx : 0L, s ? (long)s->cy : 0L);
    ocx *x = OCX_OF(This, oo);
    if (aspect != DVASPECT_CONTENT) return E_FAIL;
    if (!s) return E_POINTER;
    vbf_ocx_set_extent(x->obj, twips_of(s->cx), twips_of(s->cy));
    ext_keep(x, s->cx, s->cy);
    return err_out();
}
static HRESULT STDMETHODCALLTYPE oo_GetExtent(IOleObject *This, DWORD aspect, SIZEL *s)
{
    ocx *x = OCX_OF(This, oo);
    if (!s) return E_POINTER;
    (void)aspect;
    if (x->has_ext) { *s = x->ext; return S_OK; }
    double w = 0, h = 0;
    vbf_ocx_extent(x->obj, &w, &h);
    s->cx = him_of(w); s->cy = him_of(h);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_Advise(IOleObject *This, IAdviseSink *s, DWORD *c)
{
    ocx *x = OCX_OF(This, oo);
    if (!x->oah && FAILED(CreateOleAdviseHolder(&x->oah))) return E_OUTOFMEMORY;
    return IOleAdviseHolder_Advise(x->oah, s, c);
}
static HRESULT STDMETHODCALLTYPE oo_Unadvise(IOleObject *This, DWORD c)
{
    ocx *x = OCX_OF(This, oo);
    return x->oah ? IOleAdviseHolder_Unadvise(x->oah, c) : OLE_E_NOCONNECTION;
}
static HRESULT STDMETHODCALLTYPE oo_EnumAdvise(IOleObject *This, IEnumSTATDATA **e)
{
    ocx *x = OCX_OF(This, oo);
    if (e) *e = 0;
    return x->oah ? IOleAdviseHolder_EnumAdvise(x->oah, e) : E_FAIL;
}
static HRESULT STDMETHODCALLTYPE oo_GetMiscStatus(IOleObject *This, DWORD aspect, DWORD *st)
{
    (void)This; (void)aspect;
    if (!st) return E_POINTER;
    *st = OCX_MISC;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_SetColorScheme(IOleObject *This, LOGPALETTE *p) { (void)This; (void)p; return E_NOTIMPL; }
static const IOleObjectVtbl oo_vtbl = {
    oo_qi, oo_addref, oo_release, oo_SetClientSite, oo_GetClientSite, oo_SetHostNames, oo_Close, oo_SetMoniker,
    oo_GetMoniker, oo_InitFromData, oo_GetClipboardData, oo_DoVerb, oo_EnumVerbs, oo_Update, oo_IsUpToDate,
    oo_GetUserClassID, oo_GetUserType, oo_SetExtent, oo_GetExtent, oo_Advise, oo_Unadvise, oo_EnumAdvise,
    oo_GetMiscStatus, oo_SetColorScheme };

/* ---------------------------------------------------------------- IOleInPlaceObject, IOleInPlaceActiveObject */
static HRESULT STDMETHODCALLTYPE ipo_GetWindow(IOleInPlaceObject *This, HWND *h)
{
    ocx *x = OCX_OF(This, ipo);
    if (!h) return E_POINTER;
    *h = x->hwnd;
    return x->hwnd ? S_OK : E_FAIL;
}
static HRESULT STDMETHODCALLTYPE ipo_ContextSensitiveHelp(IOleInPlaceObject *This, BOOL b) { (void)This; (void)b; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ipo_InPlaceDeactivate(IOleInPlaceObject *This) { T("InPlaceDeactivate"); deactivate(OCX_OF(This, ipo)); T("InPlaceDeactivate done"); return S_OK; }
static HRESULT STDMETHODCALLTYPE ipo_UIDeactivate(IOleInPlaceObject *This)
{
    T("UIDeactivate");
    ui_deactivate(OCX_OF(This, ipo));
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ipo_SetObjectRects(IOleInPlaceObject *This, LPCRECT pos, LPCRECT clip)
{
    T("SetObjectRects %ld,%ld,%ld,%ld", pos ? (long)pos->left : 0L, pos ? (long)pos->top : 0L, pos ? (long)pos->right : 0L, pos ? (long)pos->bottom : 0L);
    (void)clip;
    ocx *x = OCX_OF(This, ipo);
    if (!pos) return E_POINTER;
    x->pos = *pos;
    if (x->active && x->ipsw) vbf_ocx_windowless(x->obj, pos->left, pos->top, pos->right - pos->left, pos->bottom - pos->top);
    else if (x->active) vbf_ocx_move(x->obj, pos->left, pos->top, pos->right - pos->left, pos->bottom - pos->top);
    return err_out();
}
static HRESULT STDMETHODCALLTYPE ipo_ReactivateAndUndo(IOleInPlaceObject *This) { (void)This; return E_NOTIMPL; }
/* IOleInPlaceObjectWindowless: the container's mouse for a control without a window (VB6 gives it to every user
   control: oracle DEV-21/axocx2, ppcli.c) */
static HRESULT STDMETHODCALLTYPE ipo_OnWindowMessage(IOleInPlaceObjectWindowless *This, UINT m, WPARAM w, LPARAM l, LRESULT *res)
{
    ocx *x = OCX_OF(This, ipo);
    if (res) *res = 0;
    int kind = -1, button = 0;
    switch (m) {
    case WM_MOUSEMOVE: kind = 0; break;
    case WM_LBUTTONDOWN: kind = 1; button = 1; break;
    case WM_RBUTTONDOWN: kind = 1; button = 2; break;
    case WM_MBUTTONDOWN: kind = 1; button = 4; break;
    case WM_LBUTTONUP: kind = 2; button = 1; break;
    case WM_RBUTTONUP: kind = 2; button = 2; break;
    case WM_MBUTTONUP: kind = 2; button = 4; break;
    case WM_LBUTTONDBLCLK: case WM_RBUTTONDBLCLK: case WM_MBUTTONDBLCLK: kind = 3; break;
    }
    if (kind < 0 || !x->active) return S_FALSE;
    if (kind == 0) button = ((w & MK_LBUTTON) ? 1 : 0) | ((w & MK_RBUTTON) ? 2 : 0) | ((w & MK_MBUTTON) ? 4 : 0);
    int shift = ((w & MK_SHIFT) ? 1 : 0) | ((w & MK_CONTROL) ? 2 : 0) | (GetKeyState(VK_MENU) < 0 ? 4 : 0);
    int px = (short)LOWORD(l) - x->pos.left, py = (short)HIWORD(l) - x->pos.top;
    /* as VB6's (ppcli.c): S_OK for the mouse, UI active on a button down; the focus and the capture of the container
       on a down of a button really held (GetKeyState: not a message made up by the container), the capture given back
       on its up; its Click only after a down that took the capture */
    if (kind == 1) ui_activate(x);
    int vk = button == 1 ? VK_LBUTTON : button == 2 ? VK_RBUTTON : VK_MBUTTON;
    if (kind == 1 && x->ipsw && GetKeyState(vk) < 0 && vbf_ocx_hit(x->obj, px, py)) {
        if (IOleInPlaceSiteWindowless_GetFocus(x->ipsw) != S_OK) IOleInPlaceSiteWindowless_SetFocus(x->ipsw, TRUE);
        if (!x->captured && IOleInPlaceSiteWindowless_SetCapture(x->ipsw, TRUE) == S_OK) x->captured = 1;
    }
    vbf_ocx_mouse(x->obj, kind == 2 && !x->captured ? 4 : kind, button, shift, px, py);
    if (kind == 2 && x->captured && x->ipsw) { x->captured = 0; IOleInPlaceSiteWindowless_SetCapture(x->ipsw, FALSE); }
    vb_err_clear_pending();
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ipo_GetDropTarget(IOleInPlaceObjectWindowless *This, IDropTarget **t)
{ (void)This; if (t) *t = 0; return E_NOTIMPL; }
static const IOleInPlaceObjectWindowlessVtbl ipo_vtbl = {
    (HRESULT (STDMETHODCALLTYPE *)(IOleInPlaceObjectWindowless *, REFIID, void **))ipo_qi,
    (ULONG (STDMETHODCALLTYPE *)(IOleInPlaceObjectWindowless *))ipo_addref,
    (ULONG (STDMETHODCALLTYPE *)(IOleInPlaceObjectWindowless *))ipo_release,
    (HRESULT (STDMETHODCALLTYPE *)(IOleInPlaceObjectWindowless *, HWND *))ipo_GetWindow,
    (HRESULT (STDMETHODCALLTYPE *)(IOleInPlaceObjectWindowless *, BOOL))ipo_ContextSensitiveHelp,
    (HRESULT (STDMETHODCALLTYPE *)(IOleInPlaceObjectWindowless *))ipo_InPlaceDeactivate,
    (HRESULT (STDMETHODCALLTYPE *)(IOleInPlaceObjectWindowless *))ipo_UIDeactivate,
    (HRESULT (STDMETHODCALLTYPE *)(IOleInPlaceObjectWindowless *, LPCRECT, LPCRECT))ipo_SetObjectRects,
    (HRESULT (STDMETHODCALLTYPE *)(IOleInPlaceObjectWindowless *))ipo_ReactivateAndUndo,
    ipo_OnWindowMessage, ipo_GetDropTarget };

static HRESULT STDMETHODCALLTYPE ipao_GetWindow(IOleInPlaceActiveObject *This, HWND *h)
{
    ocx *x = OCX_OF(This, ipao);
    if (!h) return E_POINTER;
    *h = x->hwnd;
    return x->hwnd ? S_OK : E_FAIL;
}
static HRESULT STDMETHODCALLTYPE ipao_ContextSensitiveHelp(IOleInPlaceActiveObject *This, BOOL b) { (void)This; (void)b; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ipao_TranslateAccelerator(IOleInPlaceActiveObject *This, LPMSG m) { (void)This; (void)m; return S_FALSE; }
static HRESULT STDMETHODCALLTYPE ipao_OnFrameWindowActivate(IOleInPlaceActiveObject *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipao_OnDocWindowActivate(IOleInPlaceActiveObject *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipao_ResizeBorder(IOleInPlaceActiveObject *This, LPCRECT r, IOleInPlaceUIWindow *w, BOOL f)
{ (void)This; (void)r; (void)w; (void)f; return S_OK; }
static HRESULT STDMETHODCALLTYPE ipao_EnableModeless(IOleInPlaceActiveObject *This, BOOL b) { (void)This; (void)b; return S_OK; }
static const IOleInPlaceActiveObjectVtbl ipao_vtbl = {
    ipao_qi, ipao_addref, ipao_release, ipao_GetWindow, ipao_ContextSensitiveHelp, ipao_TranslateAccelerator,
    ipao_OnFrameWindowActivate, ipao_OnDocWindowActivate, ipao_ResizeBorder, ipao_EnableModeless };

/* ---------------------------------------------------------------- IOleControl */
static HRESULT STDMETHODCALLTYPE oc_GetControlInfo(IOleControl *This, CONTROLINFO *ci)
{
    (void)This;
    if (!ci) return E_POINTER;
    ci->hAccel = 0; ci->cAccel = 0; ci->dwFlags = 0;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oc_OnMnemonic(IOleControl *This, MSG *m) { (void)This; (void)m; return S_OK; }
static HRESULT STDMETHODCALLTYPE oc_OnAmbientPropertyChange(IOleControl *This, DISPID id)
{
    T("OnAmbientPropertyChange %ld", (long)id);
    ocx *x = OCX_OF(This, oc);
    const char *name = "";
    for (size_t i = 0; i < sizeof AMBIENT / sizeof AMBIENT[0]; i++) if (AMBIENT[i].id == id) { name = AMBIENT[i].name; break; }
    if (x->loaded) vbf_ocx_ambient_changed(x->obj, name);
    vb_err_clear_pending();
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oc_FreezeEvents(IOleControl *This, BOOL f)
{
    T("FreezeEvents %d", (int)f);
    ocx *x = OCX_OF(This, oc);
    x->frozen += f ? 1 : -1;
    if (x->frozen < 0) x->frozen = 0;
    return S_OK;
}
static const IOleControlVtbl oc_vtbl = { oc_qi, oc_addref, oc_release, oc_GetControlInfo, oc_OnMnemonic,
                                         oc_OnAmbientPropertyChange, oc_FreezeEvents };

/* ---------------------------------------------------------------- the properties a container keeps
 * VB6's stream (IPersistStreamInit, IPersistStorage: forms/propstream.inc writes and reads it, as msvbvm60), or the
 * container's property bag (IPersistPropertyBag: the .frm of VB6's IDE, a page): its Font and Picture properties
 * are the StdFont and StdPicture of COM there. */
typedef struct prop { char *name; WCHAR *wname; VARIANT v; } prop;
typedef struct props { prop *p; int n, cap; } props;
static void props_add(props *ps, const char *name, VARIANT *v)
{
    if (ps->n == ps->cap) {
        int cap = ps->cap ? ps->cap * 2 : 16;
        prop *np = (prop *)realloc(ps->p, (size_t)cap * sizeof *np);
        if (!np) { VariantClear(v); return; }
        ps->p = np; ps->cap = cap;
    }
    prop *q = &ps->p[ps->n++];
    q->name = _strdup(name);
    int wn = MultiByteToWideChar(CP_UTF8, 0, name, -1, 0, 0);
    q->wname = (WCHAR *)calloc((size_t)(wn > 0 ? wn : 1), sizeof(WCHAR));
    if (q->wname && wn > 0) MultiByteToWideChar(CP_UTF8, 0, name, -1, q->wname, wn);
    q->v = *v;
}
static void props_free(props *ps)
{
    for (int i = 0; i < ps->n; i++) { free(ps->p[i].name); free(ps->p[i].wname); VariantClear(&ps->p[i].v); }
    free(ps->p);
    ps->p = 0; ps->n = ps->cap = 0;
}
/* a Font / Picture of the program as a StdFont / StdPicture of COM */
static int com_object_of(vbvar v, VARIANT *out)
{
    char name[256]; double size; int weight, italic, underline, strike, charset;
    if (vbf_font_desc(v, name, sizeof name, &size, &weight, &italic, &underline, &strike, &charset)) {
        WCHAR wn[256];
        MultiByteToWideChar(CP_UTF8, 0, name, -1, wn, 256);
        FONTDESC fd; memset(&fd, 0, sizeof fd);
        fd.cbSizeofstruct = sizeof fd; fd.lpstrName = wn; fd.cySize.int64 = (LONGLONG)(size * 10000.0 + 0.5);
        fd.sWeight = (SHORT)weight; fd.sCharset = (SHORT)charset; fd.fItalic = italic; fd.fUnderline = underline;
        fd.fStrikethrough = strike;
        IDispatch *f = 0;
        if (FAILED(OleCreateFontIndirect(&fd, &IID_IFontDisp, (void **)&f))) return 0;
        VariantInit(out); out->vt = VT_DISPATCH; out->pdispVal = f;
        return 1;
    }
    void *b = 0; int n = 0;
    if (vbf_pic_bytes(v, &b, &n)) {             /* (StdPicture's IPersistStream: the CLSID, "lt", the size, a BMP) */
        static const GUID clsid_pic = { 0x0BE35204, 0x8F91, 0x11CE, { 0x9D, 0xE3, 0x00, 0xAA, 0x00, 0x4B, 0xB8, 0x51 } };
        IStream *s = 0; IDispatch *p = 0; LARGE_INTEGER z; z.QuadPart = 0; ULONG w;
        CreateStreamOnHGlobal(0, TRUE, &s);
        int ok = 0;
        if (s) {
            IStream_Write(s, &clsid_pic, 16, &w); IStream_Write(s, b, (ULONG)n, &w);
            IStream_Seek(s, z, STREAM_SEEK_SET, 0);
            ok = SUCCEEDED(OleLoadFromStream(s, &IID_IDispatch, (void **)&p)) && p;
            IStream_Release(s);
        }
        free(b);
        if (!ok) return 0;
        VariantInit(out); out->vt = VT_DISPATCH; out->pdispVal = p;
        return 1;
    }
    return 0;
}
/* a StdFont / StdPicture of COM as a Font / Picture of the program (anything else: as COM gave it) */
static vbvar program_value_of(VARIANT *v)
{
    if (v->vt == VT_DISPATCH && v->pdispVal) {
        IFont *f = 0;
        if (SUCCEEDED(IDispatch_QueryInterface(v->pdispVal, &IID_IFont, (void **)&f)) && f) {
            BSTR name = 0; CY size; BOOL i = 0, u = 0, s = 0; SHORT w = 400, cs = 0;
            size.int64 = 82500;
            IFont_get_Name(f, &name); IFont_get_Size(f, &size); IFont_get_Italic(f, &i); IFont_get_Underline(f, &u);
            IFont_get_Strikethrough(f, &s); IFont_get_Weight(f, &w); IFont_get_Charset(f, &cs);
            char n8[256] = "";
            if (name) WideCharToMultiByte(CP_UTF8, 0, name, -1, n8, sizeof n8, 0, 0);
            SysFreeString(name);
            IFont_Release(f);
            return vbf_font_make(n8, size.int64 / 10000.0, w, i, u, s, cs);
        }
        IPicture *pic = 0;
        if (SUCCEEDED(IDispatch_QueryInterface(v->pdispVal, &IID_IPicture, (void **)&pic)) && pic) {
            IPersistStream *ps = 0; IStream *s = 0; HGLOBAL hg = 0; vbvar r = vb_v_empty();
            if (SUCCEEDED(IPicture_QueryInterface(pic, &IID_IPersistStream, (void **)&ps)) && ps &&
                SUCCEEDED(CreateStreamOnHGlobal(0, TRUE, &s)) && SUCCEEDED(OleSaveToStream(ps, s)) &&
                SUCCEEDED(GetHGlobalFromStream(s, &hg))) {
                STATSTG st; memset(&st, 0, sizeof st); IStream_Stat(s, &st, STATFLAG_NONAME);
                const unsigned char *b = (const unsigned char *)GlobalLock(hg);
                if (b && st.cbSize.QuadPart > 16) r = vbf_pic_make(b + 16, (int)st.cbSize.QuadPart - 16);
                GlobalUnlock(hg);
            }
            if (s) IStream_Release(s);
            if (ps) IPersistStream_Release(ps);
            IPicture_Release(pic);
            if (r.vt != VT_EMPTY) return r;
        }
    }
    return vb_com_from_variant(v);
}
static void save_writer(void *ctx, const char *name, vbvar v)
{
    VARIANT var;
    if (!com_object_of(v, &var) && !vb_com_to_variant(v, &var)) { vb_err_clear_pending(); return; }
    props_add((props *)ctx, name, &var);
}

static HRESULT load_props(ocx *x, vbf_ocx_reader rd, void *ctx)
{
    vbf_ocx_load(x->obj, rd, ctx);
    x->loaded = 1; x->dirty = 0;
    if (!x->has_ext) ext_of_control(x);
    return err_out();
}
/* VB6's stream of the control: read from a stream (its own header first) and loaded */
static HRESULT load_stream(ocx *x, IStream *s)
{
    DWORD hdr[2]; ULONG got = 0;
    if (FAILED(IStream_Read(s, hdr, 8, &got)) || got != 8 || (hdr[0] & 0xFFFF) != 0xB293 || hdr[1] < 8 || hdr[1] > (64u << 20))
        return E_FAIL;
    unsigned char *b = (unsigned char *)malloc(hdr[1]);
    if (!b) return E_OUTOFMEMORY;
    memcpy(b, hdr, 8);
    if (hdr[1] > 8 && (FAILED(IStream_Read(s, b + 8, hdr[1] - 8, &got)) || got != hdr[1] - 8)) { free(b); return E_FAIL; }
    vb_i32 ex = -1, ey = -1;
    void *bag = vbf_ocx_stream_parse(b, (int)hdr[1], &ex, &ey);
    free(b);
    if (!bag) return E_FAIL;
    if (ex >= 0 && ey >= 0) { vbf_ocx_set_extent(x->obj, twips_of(ex), twips_of(ey)); ext_keep(x, ex, ey); }
    vbf_ocx_load_parsed(x->obj, bag);          /* (the bag is the control's PropertyBag now) */
    x->loaded = 1; x->dirty = 0;
    if (!x->has_ext) ext_of_control(x);
    return err_out();
}
static HRESULT save_stream(ocx *x, IStream *s)
{
    SIZEL e;
    oo_GetExtent((IOleObject *)&x->oo, DVASPECT_CONTENT, &e);
    void *b = 0; int n = 0;
    vbf_ocx_stream_save(x->obj, e.cx, e.cy, &b, &n);
    HRESULT hr = err_out();
    if (SUCCEEDED(hr) && s) { ULONG wr = 0; hr = b ? IStream_Write(s, b, (ULONG)n, &wr) : E_OUTOFMEMORY; }
    free(b);
    return FAILED(hr) ? hr : (HRESULT)n;        /* (>= 0: its size) */
}

static HRESULT STDMETHODCALLTYPE psi_GetClassID(IPersistStreamInit *This, CLSID *c)
{
    if (!c) return E_POINTER;
    clsid_of(OCX_OF(This, psi), c);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE psi_IsDirty(IPersistStreamInit *This) { return OCX_OF(This, psi)->dirty ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE psi_Load(IPersistStreamInit *This, IStream *s)
{
    T("IPersistStreamInit::Load");
    if (!s) return E_POINTER;
    return load_stream(OCX_OF(This, psi), s);
}
static HRESULT STDMETHODCALLTYPE psi_Save(IPersistStreamInit *This, IStream *s, BOOL clear)
{
    T("IPersistStreamInit::Save");
    ocx *x = OCX_OF(This, psi);
    if (!s) return E_POINTER;
    HRESULT hr = save_stream(x, s);
    if (SUCCEEDED(hr) && clear) x->dirty = 0;
    return FAILED(hr) ? hr : S_OK;
}
static HRESULT STDMETHODCALLTYPE psi_GetSizeMax(IPersistStreamInit *This, ULARGE_INTEGER *sz)
{
    if (!sz) return E_POINTER;
    HRESULT hr = save_stream(OCX_OF(This, psi), 0);
    vb_err_clear_pending();
    sz->QuadPart = FAILED(hr) ? 0 : (ULONGLONG)hr;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE psi_InitNew(IPersistStreamInit *This) { T("IPersistStreamInit::InitNew"); return load_props(OCX_OF(This, psi), 0, 0); }
static const IPersistStreamInitVtbl psi_vtbl = { psi_qi, psi_addref, psi_release, psi_GetClassID, psi_IsDirty, psi_Load,
                                                 psi_Save, psi_GetSizeMax, psi_InitNew };

/* ---------------------------------------------------------------- IPersistStorage (Office, Access ...): VB6's stream in
   the stream "Contents" of the container's storage */
static HRESULT STDMETHODCALLTYPE pst_GetClassID(IPersistStorage *This, CLSID *c)
{
    if (!c) return E_POINTER;
    clsid_of(OCX_OF(This, pst), c);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE pst_IsDirty(IPersistStorage *This) { return OCX_OF(This, pst)->dirty ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE pst_InitNew(IPersistStorage *This, IStorage *stg) { (void)stg; T("IPersistStorage::InitNew"); return load_props(OCX_OF(This, pst), 0, 0); }
static HRESULT STDMETHODCALLTYPE pst_Load(IPersistStorage *This, IStorage *stg)
{
    T("IPersistStorage::Load");
    IStream *s = 0;
    if (!stg) return E_POINTER;
    HRESULT hr = IStorage_OpenStream(stg, L"Contents", 0, STGM_READ | STGM_SHARE_EXCLUSIVE, 0, &s);
    if (FAILED(hr)) return load_props(OCX_OF(This, pst), 0, 0);   /* (an empty storage: as new) */
    hr = load_stream(OCX_OF(This, pst), s);
    IStream_Release(s);
    return hr;
}
static HRESULT STDMETHODCALLTYPE pst_Save(IPersistStorage *This, IStorage *stg, BOOL same)
{
    (void)same;
    T("IPersistStorage::Save");
    IStream *s = 0;
    if (!stg) return E_POINTER;
    HRESULT hr = IStorage_CreateStream(stg, L"Contents", STGM_CREATE | STGM_WRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &s);
    if (FAILED(hr)) return hr;
    hr = save_stream(OCX_OF(This, pst), s);
    IStream_Release(s);
    return FAILED(hr) ? hr : S_OK;
}
static HRESULT STDMETHODCALLTYPE pst_SaveCompleted(IPersistStorage *This, IStorage *stg) { (void)stg; OCX_OF(This, pst)->dirty = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE pst_HandsOffStorage(IPersistStorage *This) { (void)This; return S_OK; }
static const IPersistStorageVtbl pst_vtbl = { pst_qi, pst_addref, pst_release, pst_GetClassID, pst_IsDirty, pst_InitNew,
                                              pst_Load, pst_Save, pst_SaveCompleted, pst_HandsOffStorage };

/* ---------------------------------------------------------------- IQuickActivate: the container's site, its event sink,
   its advise sink and the control's status in one call */
static HRESULT STDMETHODCALLTYPE qa_QuickActivate(IQuickActivate *This, QACONTAINER *c, QACONTROL *r)
{
    ocx *x = OCX_OF(This, qa);
    T("QuickActivate");
    if (!c || !r) return E_POINTER;
    oo_SetClientSite((IOleObject *)&x->oo, c->pClientSite);
    r->cbSize = sizeof *r;
    r->dwMiscStatus = OCX_MISC;
    r->dwViewStatus = 0;
    r->dwEventCookie = 0;
    r->dwPropNotifyCookie = 0;
    r->dwPointerActivationPolicy = 0;
    GUID evt;
    if (c->pUnkEventSink && x->cls && x->cls->evt_iid && guid_of(x->cls->evt_iid, &evt)) {
        IConnectionPointContainer *cpc = 0; IConnectionPoint *cp = 0;
        if (SUCCEEDED(IUnknown_QueryInterface(x->outer, &IID_IConnectionPointContainer, (void **)&cpc)) && cpc &&
            SUCCEEDED(IConnectionPointContainer_FindConnectionPoint(cpc, &evt, &cp)) && cp) {
            IConnectionPoint_Advise(cp, c->pUnkEventSink, &r->dwEventCookie);
            IConnectionPoint_Release(cp);
        }
        if (cpc) IConnectionPointContainer_Release(cpc);
    }
    if (c->pAdviseSink) vo_SetAdvise((IViewObjectEx *)&x->vo, DVASPECT_CONTENT, 0, (IAdviseSink *)c->pAdviseSink);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE qa_SetContentExtent(IQuickActivate *This, LPSIZEL s)
{
    ocx *x = OCX_OF(This, qa);
    if (!s) return E_POINTER;
    vbf_ocx_set_extent(x->obj, twips_of(s->cx), twips_of(s->cy));
    ext_keep(x, s->cx, s->cy);
    return err_out();
}
static HRESULT STDMETHODCALLTYPE qa_GetContentExtent(IQuickActivate *This, LPSIZEL s)
{
    return oo_GetExtent((IOleObject *)&OCX_OF(This, qa)->oo, DVASPECT_CONTENT, s);
}
static const IQuickActivateVtbl qa_vtbl = { qa_qi, qa_addref, qa_release, qa_QuickActivate, qa_SetContentExtent,
                                            qa_GetContentExtent };

/* ---------------------------------------------------------------- IPersistPropertyBag (the .frm of VB6's IDE, a page) */
typedef struct bagctx { IPropertyBag *pb; IErrorLog *log; } bagctx;
static int bag_reader(void *ctx, const char *name, vbvar *out)
{
    bagctx *c = (bagctx *)ctx;
    WCHAR w[256];
    if (MultiByteToWideChar(CP_UTF8, 0, name, -1, w, 256) <= 0) return 0;
    VARIANT v; VariantInit(&v);
    if (FAILED(IPropertyBag_Read(c->pb, w, &v, c->log)) || v.vt == VT_EMPTY) { VariantClear(&v); return 0; }
    *out = program_value_of(&v);
    VariantClear(&v);
    return !vb_errpend;
}
static HRESULT STDMETHODCALLTYPE ppb_GetClassID(IPersistPropertyBag *This, CLSID *c)
{
    if (!c) return E_POINTER;
    clsid_of(OCX_OF(This, ppb), c);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ppb_InitNew(IPersistPropertyBag *This) { return load_props(OCX_OF(This, ppb), 0, 0); }
static HRESULT STDMETHODCALLTYPE ppb_Load(IPersistPropertyBag *This, IPropertyBag *pb, IErrorLog *log)
{
    T("IPersistPropertyBag::Load");
    ocx *x = OCX_OF(This, ppb);
    if (!pb) return E_POINTER;
    VARIANT ex, ey; VariantInit(&ex); VariantInit(&ey);
    ex.vt = VT_I4; ey.vt = VT_I4;
    if (SUCCEEDED(IPropertyBag_Read(pb, L"_ExtentX", &ex, log)) && SUCCEEDED(IPropertyBag_Read(pb, L"_ExtentY", &ey, log)) &&
        SUCCEEDED(VariantChangeType(&ex, &ex, 0, VT_I4)) && SUCCEEDED(VariantChangeType(&ey, &ey, 0, VT_I4))) {
        vbf_ocx_set_extent(x->obj, twips_of(ex.lVal), twips_of(ey.lVal));
        ext_keep(x, ex.lVal, ey.lVal);
    }
    VariantClear(&ex); VariantClear(&ey);
    bagctx c = { pb, log };
    return load_props(x, bag_reader, &c);
}
static HRESULT STDMETHODCALLTYPE ppb_Save(IPersistPropertyBag *This, IPropertyBag *pb, BOOL clear, BOOL all)
{
    T("IPersistPropertyBag::Save");
    (void)all;
    ocx *x = OCX_OF(This, ppb);
    if (!pb) return E_POINTER;
    props ps = { 0, 0, 0 };
    vbf_ocx_save(x->obj, save_writer, &ps);
    HRESULT hr = err_out();
    if (FAILED(hr)) { props_free(&ps); return hr; }
    SIZEL e;
    oo_GetExtent((IOleObject *)&x->oo, DVASPECT_CONTENT, &e);
    VARIANT v; VariantInit(&v);
    v.vt = VT_I4; v.lVal = e.cx; IPropertyBag_Write(pb, L"_ExtentX", &v);
    v.lVal = e.cy; IPropertyBag_Write(pb, L"_ExtentY", &v);
    for (int i = 0; i < ps.n && SUCCEEDED(hr); i++) hr = IPropertyBag_Write(pb, ps.p[i].wname, &ps.p[i].v);
    props_free(&ps);
    if (SUCCEEDED(hr) && clear) x->dirty = 0;
    return hr;
}
static const IPersistPropertyBagVtbl ppb_vtbl = { ppb_qi, ppb_addref, ppb_release, ppb_GetClassID, ppb_InitNew, ppb_Load,
                                                  ppb_Save };

/* ---------------------------------------------------------------- IViewObject2: its picture (printing, design time) */
static HRESULT STDMETHODCALLTYPE vo_Draw(IViewObjectEx *This, DWORD aspect, LONG li, void *pa, DVTARGETDEVICE *td,
                                         HDC tdc, HDC hdc, LPCRECTL b, LPCRECTL wb, BOOL (STDMETHODCALLTYPE *cont)(ULONG_PTR), ULONG_PTR arg)
{
    (void)aspect; (void)li; (void)pa; (void)td; (void)tdc; (void)wb; (void)cont; (void)arg;
    ocx *x = OCX_OF(This, vo);
    T("Draw %ld,%ld,%ld,%ld%s", b ? (long)b->left : 0L, b ? (long)b->top : 0L, b ? (long)b->right : 0L,
      b ? (long)b->bottom : 0L, x->ipsw ? " (without a window)" : "");
    /* without a window, in place: no bounds (a form of VB6 passes none) is its own place in the container's DC */
    RECTL own;
    if (!b && x->ipsw && x->active) { own.left = x->pos.left; own.top = x->pos.top; own.right = x->pos.right; own.bottom = x->pos.bottom; b = &own; }
    if (!b || !hdc) return E_INVALIDARG;
    int w = 0, h = 0; const unsigned char *bits = 0;
    if (x->ipsw && vbf_ocx_image_alpha(x->obj, &w, &h, &bits) && bits && w > 0 && h > 0) {
        /* without a window: over what the container drew there (BackStyle = 0: the form shows through) */
        BITMAPINFO bi; memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        void *dib = 0;
        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP bm = CreateDIBSection(hdc, &bi, DIB_RGB_COLORS, &dib, 0, 0);
        if (mem && bm && dib) {
            memcpy(dib, bits, (size_t)w * (size_t)h * 4);
            HGDIOBJ old = SelectObject(mem, bm);
            BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
            /* (gdi32's GdiAlphaBlend, found at run time: the import files of tcc do not have it) */
            static BOOL (WINAPI *ab)(HDC, int, int, int, int, HDC, int, int, int, int, BLENDFUNCTION);
            if (!ab) { FARPROC f = GetProcAddress(GetModuleHandleA("gdi32.dll"), "GdiAlphaBlend"); memcpy(&ab, &f, sizeof f); }
            if (ab) ab(hdc, b->left, b->top, b->right - b->left, b->bottom - b->top, mem, 0, 0, w, h, bf);
            SelectObject(mem, old);
        }
        if (bm) DeleteObject(bm);
        if (mem) DeleteDC(mem);
    } else if (vbf_ocx_image(x->obj, &w, &h, &bits) && bits && w > 0 && h > 0) {
        BITMAPINFO bi; memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        StretchDIBits(hdc, b->left, b->top, b->right - b->left, b->bottom - b->top, 0, 0, w, h, bits, &bi, DIB_RGB_COLORS, SRCCOPY);
    }
    vb_err_clear_pending();
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE vo_GetColorSet(IViewObjectEx *This, DWORD a, LONG li, void *pa, DVTARGETDEVICE *td, HDC h, LOGPALETTE **p)
{ (void)This; (void)a; (void)li; (void)pa; (void)td; (void)h; if (p) *p = 0; return S_FALSE; }
static HRESULT STDMETHODCALLTYPE vo_Freeze(IViewObjectEx *This, DWORD a, LONG li, void *pa, DWORD *f)
{ (void)This; (void)a; (void)li; (void)pa; (void)f; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE vo_Unfreeze(IViewObjectEx *This, DWORD f) { (void)This; (void)f; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE vo_SetAdvise(IViewObjectEx *This, DWORD aspects, DWORD advf, IAdviseSink *s)
{
    ocx *x = OCX_OF(This, vo);
    if (s) IAdviseSink_AddRef(s);
    if (x->vsink) IAdviseSink_Release(x->vsink);
    x->vsink = s; x->vsink_aspects = aspects; x->vsink_advf = advf;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE vo_GetAdvise(IViewObjectEx *This, DWORD *aspects, DWORD *advf, IAdviseSink **s)
{
    ocx *x = OCX_OF(This, vo);
    if (aspects) *aspects = x->vsink_aspects;
    if (advf) *advf = x->vsink_advf;
    if (s) { *s = x->vsink; if (x->vsink) IAdviseSink_AddRef(x->vsink); }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE vo_GetExtent(IViewObjectEx *This, DWORD aspect, LONG li, DVTARGETDEVICE *td, LPSIZEL s)
{
    (void)li; (void)td;
    ocx *x = OCX_OF(This, vo);
    return oo_GetExtent((IOleObject *)&x->oo, aspect, s);
}
/* IViewObjectEx: where a windowless control is hit (a form of VB6 asks before it gives it the mouse) */
static HRESULT STDMETHODCALLTYPE vo_GetRect(IViewObjectEx *This, DWORD aspect, LPRECTL r) { (void)This; (void)aspect; (void)r; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE vo_GetViewStatus(IViewObjectEx *This, DWORD *st)
{
    (void)This;
    if (!st) return E_POINTER;
    *st = VIEWSTATUS_SOLIDBKGND;               /* (not VIEWSTATUS_OPAQUE: a transparent control lets the form show) */
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE vo_QueryHitPoint(IViewObjectEx *This, DWORD aspect, LPCRECT b, POINT p, LONG close, DWORD *hit)
{
    (void)aspect; (void)close;
    ocx *x = OCX_OF(This, vo);
    if (!hit || !b) return E_POINTER;
    *hit = vbf_ocx_hit(x->obj, p.x - b->left, p.y - b->top) ? HITRESULT_HIT : HITRESULT_OUTSIDE;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE vo_QueryHitRect(IViewObjectEx *This, DWORD aspect, LPCRECT b, LPCRECT loc, LONG close, DWORD *hit)
{
    (void)This; (void)aspect; (void)close;
    RECT i;
    if (!hit || !b || !loc) return E_POINTER;
    *hit = IntersectRect(&i, b, loc) ? HITRESULT_HIT : HITRESULT_OUTSIDE;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE vo_GetNaturalExtent(IViewObjectEx *This, DWORD aspect, LONG li, DVTARGETDEVICE *td, HDC dc,
                                                     DVEXTENTINFO *info, LPSIZEL s)
{ (void)This; (void)aspect; (void)li; (void)td; (void)dc; (void)info; (void)s; return E_NOTIMPL; }
static const IViewObjectExVtbl vo_vtbl = { vo_qi, vo_addref, vo_release, vo_Draw, vo_GetColorSet, vo_Freeze, vo_Unfreeze,
                                           vo_SetAdvise, vo_GetAdvise, vo_GetExtent, vo_GetRect, vo_GetViewStatus,
                                           vo_QueryHitPoint, vo_QueryHitRect, vo_GetNaturalExtent };

/* ---------------------------------------------------------------- ISpecifyPropertyPages: the pages of its PropertyPages
   (its own, of this .ocx, and the standard ones of OLE: StandardFont, StandardColor, StandardPicture) */
static int pages_of(const vb_comsrv_class *c, CLSID *out, int max)
{
    int n = 0;
    const char *p = c ? c->pages : 0;
    while (p && *p && n < max) {
        char g[64]; int k = 0;
        while (*p && *p != ';' && k < 63) g[k++] = *p++;
        g[k] = 0;
        if (*p == ';') p++;
        if (guid_of(g, &out[n])) n++;
    }
    return n;
}
static HRESULT STDMETHODCALLTYPE spp_GetPages(ISpecifyPropertyPages *This, CAUUID *pages)
{
    ocx *x = OCX_OF(This, spp);
    if (!pages) return E_POINTER;
    CLSID g[32];
    int n = pages_of(x->cls, g, 32);
    pages->cElems = 0; pages->pElems = 0;
    if (!n) return S_OK;
    pages->pElems = (GUID *)CoTaskMemAlloc(sizeof(GUID) * (size_t)n);
    if (!pages->pElems) return E_OUTOFMEMORY;
    memcpy(pages->pElems, g, sizeof(GUID) * (size_t)n);
    pages->cElems = (ULONG)n;
    return S_OK;
}
static const ISpecifyPropertyPagesVtbl spp_vtbl = { spp_qi, spp_addref, spp_release, spp_GetPages };

/* ---------------------------------------------------------------- a property page (.pag): IPropertyPage2 for the
   designer (oracle DEV-21/axocx2: VB6's PPCap as ppcli.c sees it) */
typedef struct ppg {
    const IPropertyPage2Vtbl *pp;
    IUnknown *outer;
    vbobj obj;
    IPropertyPageSite *site;
    IDispatch *first;                           /* the first of the selected controls (EditProperty: its names) */
    HWND parent, hwnd;
    RECT pos;
    int active;
    struct ppg *next;
} ppg;
static ppg *ppgs;
#define PPG_OF(p) ((ppg *)((char *)(p) - offsetof(ppg, pp)))
static HRESULT STDMETHODCALLTYPE pp_qi(IPropertyPage2 *This, REFIID r, void **pv) { return IUnknown_QueryInterface(PPG_OF(This)->outer, r, pv); }
static ULONG STDMETHODCALLTYPE pp_addref(IPropertyPage2 *This) { return IUnknown_AddRef(PPG_OF(This)->outer); }
static ULONG STDMETHODCALLTYPE pp_release(IPropertyPage2 *This) { return IUnknown_Release(PPG_OF(This)->outer); }
static void ppg_status(void *site, vb_i32 flags)
{
    ppg *p = (ppg *)site;
    if (p->site) IPropertyPageSite_OnStatusChange(p->site, (DWORD)flags);
}
static const vbf_ppg_cb PPG_CALLBACKS = { ppg_status };
static HRESULT STDMETHODCALLTYPE pp_SetPageSite(IPropertyPage2 *This, IPropertyPageSite *s)
{
    T("page SetPageSite %p", (void *)s);
    ppg *p = PPG_OF(This);
    if (s) IPropertyPageSite_AddRef(s);
    if (p->site) IPropertyPageSite_Release(p->site);
    p->site = s;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE pp_Activate(IPropertyPage2 *This, HWND parent, LPCRECT r, BOOL modal)
{
    T("page Activate");
    (void)modal;
    ppg *p = PPG_OF(This);
    if (!r) return E_POINTER;
    p->parent = parent; p->pos = *r;
    HWND fg0 = GetForegroundWindow();
    p->hwnd = (HWND)vbf_ocx_show(p->obj, parent, r->left, r->top, r->right - r->left, r->bottom - r->top);
    if (p->hwnd && GetForegroundWindow() == p->hwnd && fg0) SetForegroundWindow(fg0);
    p->active = 1;
    return err_out();
}
static HRESULT STDMETHODCALLTYPE pp_Deactivate(IPropertyPage2 *This)
{
    T("page Deactivate");
    ppg *p = PPG_OF(This);
    if (p->active) vbf_ocx_hide(p->obj);
    p->active = 0; p->hwnd = 0;
    vb_err_clear_pending();
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE pp_GetPageInfo(IPropertyPage2 *This, PROPPAGEINFO *pi)
{
    ppg *p = PPG_OF(This);
    if (!pi) return E_POINTER;
    char t[512]; int w = 0, h = 0;
    vbf_ppg_info(p->obj, t, sizeof t, &w, &h);
    int n = MultiByteToWideChar(CP_UTF8, 0, t, -1, 0, 0);
    pi->cb = sizeof *pi;
    pi->pszTitle = (LPOLESTR)CoTaskMemAlloc(sizeof(WCHAR) * (size_t)(n > 0 ? n : 1));
    if (pi->pszTitle) { pi->pszTitle[0] = 0; if (n > 0) MultiByteToWideChar(CP_UTF8, 0, t, -1, pi->pszTitle, n); }
    pi->size.cx = w; pi->size.cy = h;
    pi->pszDocString = 0; pi->pszHelpFile = 0; pi->dwHelpContext = 0;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE pp_SetObjects(IPropertyPage2 *This, ULONG n, IUnknown **objs)
{
    T("page SetObjects %lu", (unsigned long)n);
    ppg *p = PPG_OF(This);
    if (n && !objs) return E_POINTER;
    if (p->first) { IDispatch_Release(p->first); p->first = 0; }
    vbvar *v = n ? (vbvar *)calloc(n, sizeof *v) : 0;
    if (n && !v) return E_OUTOFMEMORY;
    vb_i32 m = vb_mark();
    ULONG k = 0;
    for (ULONG i = 0; i < n; i++) {
        IDispatch *d = 0;
        if (!objs[i] || FAILED(IUnknown_QueryInterface(objs[i], &IID_IDispatch, (void **)&d)) || !d) continue;
        if (!p->first) { p->first = d; IDispatch_AddRef(d); }
        VARIANT var; VariantInit(&var); var.vt = VT_DISPATCH; var.pdispVal = d;
        v[k++] = vb_com_from_variant(&var);
        VariantClear(&var);
    }
    vbf_ppg_select(p->obj, (vb_i32)k, v);
    vb_release(m);
    free(v);
    return err_out();
}
static HRESULT STDMETHODCALLTYPE pp_Show(IPropertyPage2 *This, UINT cmd)
{
    ppg *p = PPG_OF(This);
    if (p->hwnd) ShowWindow(p->hwnd, cmd == SW_HIDE ? SW_HIDE : SW_SHOWNA);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE pp_Move(IPropertyPage2 *This, LPCRECT r)
{
    ppg *p = PPG_OF(This);
    if (!r) return E_POINTER;
    p->pos = *r;
    if (p->active) vbf_ocx_move(p->obj, r->left, r->top, r->right - r->left, r->bottom - r->top);
    return err_out();
}
static HRESULT STDMETHODCALLTYPE pp_IsPageDirty(IPropertyPage2 *This) { return vbf_ppg_dirty(PPG_OF(This)->obj) ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE pp_Apply(IPropertyPage2 *This)
{
    T("page Apply");
    vbf_ppg_apply(PPG_OF(This)->obj);
    return err_out();
}
static HRESULT STDMETHODCALLTYPE pp_Help(IPropertyPage2 *This, LPCOLESTR dir) { (void)This; (void)dir; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE pp_TranslateAccelerator(IPropertyPage2 *This, MSG *m) { (void)This; (void)m; return S_FALSE; }
static HRESULT STDMETHODCALLTYPE pp_EditProperty(IPropertyPage2 *This, DISPID id)
{
    /* EditProperty with the name of the property of the selected control the designer asked for: its DISPID made a
       name by the control's type information (VB6: S_OK, the page's EditProperty gets "Caption"; ppcli.c) */
    ppg *p = PPG_OF(This);
    T("page EditProperty %ld", (long)id);
    ITypeInfo *ti = 0;
    BSTR name = 0; UINT got = 0;
    if (!p->first || FAILED(IDispatch_GetTypeInfo(p->first, 0, LOCALE_USER_DEFAULT, &ti)) || !ti) return E_NOTIMPL;
    HRESULT hr = ITypeInfo_GetNames(ti, id, &name, 1, &got);
    ITypeInfo_Release(ti);
    if (FAILED(hr) || !got || !name) return E_INVALIDARG;
    char n8[256] = "";
    WideCharToMultiByte(CP_UTF8, 0, name, -1, n8, sizeof n8, 0, 0);
    SysFreeString(name);
    vbf_ppg_edit(p->obj, n8);
    return err_out();
}
static const IPropertyPage2Vtbl pp_vtbl = { pp_qi, pp_addref, pp_release, pp_SetPageSite, pp_Activate, pp_Deactivate,
                                            pp_GetPageInfo, pp_SetObjects, pp_Show, pp_Move, pp_IsPageDirty, pp_Apply,
                                            pp_Help, pp_TranslateAccelerator, pp_EditProperty };
static ppg *ppg_find(vbobj o)
{
    for (ppg *p = ppgs; p; p = p->next) if (p->obj == o) return p;
    return 0;
}

/* ---------------------------------------------------------------- the hooks of com.c */
static ocx *ocx_find(vbobj o)
{
    for (ocx *x = ocxs; x; x = x->next) if (x->obj == o) return x;
    return 0;
}
static vb_i32 ocx_qi(vbobj o, void *identity, const void *riid, void **pv)
{
    REFIID r = (REFIID)riid;
    const vb_comsrv_class *c = class_of(o);
    if (c && (c->flags & VBC_PAGE)) {           /* a property page */
        if (!IsEqualGUID(r, &IID_IPropertyPage) && !IsEqualGUID(r, &IID_IPropertyPage2)) return E_NOINTERFACE;
        ppg *p = ppg_find(o);
        if (!p) {
            p = (ppg *)calloc(1, sizeof *p);
            if (!p) return E_OUTOFMEMORY;
            p->pp = &pp_vtbl; p->outer = (IUnknown *)identity; p->obj = o;
            p->next = ppgs; ppgs = p;
            vbf_ppg_attach(o, p, &PPG_CALLBACKS);
            vb_err_clear_pending();
        }
        *pv = &p->pp;
        IUnknown_AddRef(p->outer);
        return S_OK;
    }
    if (!c || !(c->flags & VBC_CONTROL)) return E_NOINTERFACE;
    size_t at;
    if (IsEqualGUID(r, &IID_IOleObject)) at = offsetof(ocx, oo);
    else if (IsEqualGUID(r, &IID_IOleWindow) || IsEqualGUID(r, &IID_IOleInPlaceObject) ||
             IsEqualGUID(r, &IID_IOleInPlaceObjectWindowless)) at = offsetof(ocx, ipo);
    else if (IsEqualGUID(r, &IID_ISpecifyPropertyPages) && c->pages && *c->pages) at = offsetof(ocx, spp);
    else if (IsEqualGUID(r, &IID_IOleInPlaceActiveObject)) at = offsetof(ocx, ipao);
    else if (IsEqualGUID(r, &IID_IOleControl)) at = offsetof(ocx, oc);
    else if (IsEqualGUID(r, &IID_IPersist) || IsEqualGUID(r, &IID_IPersistStreamInit)) at = offsetof(ocx, psi);
    else if (IsEqualGUID(r, &IID_IPersistPropertyBag)) at = offsetof(ocx, ppb);
    else if (IsEqualGUID(r, &IID_IViewObject) || IsEqualGUID(r, &IID_IViewObject2) || IsEqualGUID(r, &IID_IViewObjectEx))
        at = offsetof(ocx, vo);
    else if (IsEqualGUID(r, &IID_IPersistStorage)) at = offsetof(ocx, pst);
    else if (IsEqualGUID(r, &IID_IQuickActivate)) at = offsetof(ocx, qa);
    else {
        if (getenv("VBRT_OCX_LOG")) {
            WCHAR g[64]; char a[64];
            StringFromGUID2(r, g, 64);
            WideCharToMultiByte(CP_UTF8, 0, g, -1, a, sizeof a, 0, 0);
            T("QueryInterface %s: no", a);
        }
        return E_NOINTERFACE;
    }
    ocx *x = ocx_find(o);
    if (!x) {
        x = (ocx *)calloc(1, sizeof *x);
        if (!x) return E_OUTOFMEMORY;
        x->oo = &oo_vtbl; x->ipo = &ipo_vtbl; x->ipao = &ipao_vtbl; x->oc = &oc_vtbl; x->psi = &psi_vtbl;
        x->ppb = &ppb_vtbl; x->vo = &vo_vtbl; x->pst = &pst_vtbl; x->qa = &qa_vtbl; x->spp = &spp_vtbl;
        x->outer = (IUnknown *)identity; x->obj = o; x->cls = c;
        x->next = ocxs; ocxs = x;
        vbf_ocx_attach(o, x, &CALLBACKS);
        vb_err_clear_pending();
    }
    *pv = (char *)x + at;
    IUnknown_AddRef(x->outer);
    return S_OK;
}
static void ocx_gone(vbobj o)
{
    ppg *p = ppg_find(o);
    if (p) {
        for (ppg **pp = &ppgs; *pp; pp = &(*pp)->next) if (*pp == p) { *pp = p->next; break; }
        vbf_ppg_detach(o);
        vb_err_clear_pending();
        if (p->site) IPropertyPageSite_Release(p->site);
        if (p->first) IDispatch_Release(p->first);
        free(p);
        return;
    }
    ocx *x = ocx_find(o);
    if (!x) return;
    T("gone (active %d)", x->active);
    for (ocx **pp = &ocxs; *pp; pp = &(*pp)->next) if (*pp == x) { *pp = x->next; break; }
    deactivate(x);
    vbf_ocx_detach(o);
    vb_err_clear_pending();
    if (x->ips) IOleInPlaceSite_Release(x->ips);
    if (x->frame) IOleInPlaceFrame_Release(x->frame);
    if (x->site) IOleClientSite_Release(x->site);
    if (x->oah) IOleAdviseHolder_Release(x->oah);
    if (x->vsink) IAdviseSink_Release(x->vsink);
    if (x->watched && IsWindow(x->watched) && GetPropA(x->watched, PROP_OCX) == (HANDLE)x) RemovePropA(x->watched, PROP_OCX);
    free(x);
    T("gone done");
}
/* an object of COM a control keeps (a StdPicture of its client): its CLSID and data for VB6's stream */
static int com_saver(vbobj o, void **bytes, int *n)
{
    *bytes = 0; *n = 0;
    VARIANT v;
    if (!vb_com_to_variant(vb_v_obj(o), &v)) { vb_err_clear_pending(); return 0; }
    IPersistStream *ps = 0; IStream *s = 0; HGLOBAL hg = 0;
    int ok = 0;
    if ((v.vt == VT_DISPATCH || v.vt == VT_UNKNOWN) && v.punkVal &&
        SUCCEEDED(IUnknown_QueryInterface(v.punkVal, &IID_IPersistStream, (void **)&ps)) && ps &&
        SUCCEEDED(CreateStreamOnHGlobal(0, TRUE, &s)) && SUCCEEDED(OleSaveToStream(ps, s)) &&
        SUCCEEDED(GetHGlobalFromStream(s, &hg))) {
        STATSTG st; memset(&st, 0, sizeof st); IStream_Stat(s, &st, STATFLAG_NONAME);
        const unsigned char *b = (const unsigned char *)GlobalLock(hg);
        if (b && st.cbSize.QuadPart > 0 && (*bytes = malloc((size_t)st.cbSize.QuadPart)) != 0) {
            memcpy(*bytes, b, (size_t)st.cbSize.QuadPart); *n = (int)st.cbSize.QuadPart; ok = 1;
        }
        GlobalUnlock(hg);
    }
    if (s) IStream_Release(s);
    if (ps) IPersistStream_Release(ps);
    VariantClear(&v);
    return ok;
}
void vb_ocxsrv_start(void)
{
    vbf_ps_com_saver(com_saver);
    vb_com_qi_hook = ocx_qi;
    vb_com_ccw_gone_hook = ocx_gone;
}
#endif
