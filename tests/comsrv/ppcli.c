/* ppcli.c - property pages and windowless controls of an .ocx (Phase 21, open items): what a designer and a container
 * that supports windowless controls do with the controls of LbCtl2 (oracle DEV-21/axocx2, made by VB6):
 *   - UCPage: ISpecifyPropertyPages::GetPages (its own page PPCap and the StandardFont page), the page PPCap made by
 *     its CLSID: IPropertyPage SetPageSite, SetObjects (the control), GetPageInfo, Activate (its TextBox shows the
 *     control's Caption: SelectionChanged), a change in the TextBox (Changed = True: the site's OnStatusChange),
 *     IsPageDirty, Apply (ApplyChanges: the control's new Caption), Deactivate; also a Font set and the control saved
 *     (its stream: the Font is an object of VT_UNKNOWN there);
 *   - UCWl (Windowless = True): in a site with IOleInPlaceSiteWindowless, its activation (OnInPlaceActivateEx with
 *     ACTIVATE_WINDOWLESS), no window of its own (IOleInPlaceObject::GetWindow, UserControl.hWnd), its painting by
 *     IViewObject::Draw, a click by IOleInPlaceObjectWindowless::OnWindowMessage (its Clicked event); then in a
 *     site without it (a window of its own).
 * The lines it writes are those it wrote in the VM with VB6's LbCtl2.ocx (expected/ppcli.txt).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later. */
#define COBJMACROS
#include <windows.h>
#include <ole2.h>
#include <olectl.h>
#include <ocidl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* UCPage1 of VB6's OcxCli3.exe (DEV-21/axocx2/cli): Caption "paged", Font Arial 12 bold italic underlined, charset 161
   (an object of VT_UNKNOWN: the CLSID of StdFont, then its bytes) */
static const unsigned char VB6_PAGE[164] = {
    0x93, 0xb2, 0x00, 0x00, 0xa4, 0x00, 0x00, 0x00, 0x03, 0x00, 0x08, 0x00, 0x0b, 0xf2, 0x57, 0x47,
    0x20, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x65, 0x00, 0x78, 0x00, 0x74, 0x00, 0x65, 0x00, 0x6e, 0x00,
    0x74, 0x00, 0x78, 0x00, 0x89, 0x10, 0x00, 0x00, 0x03, 0x00, 0x08, 0x00, 0x0a, 0xf2, 0x57, 0x47,
    0x20, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x65, 0x00, 0x78, 0x00, 0x74, 0x00, 0x65, 0x00, 0x6e, 0x00,
    0x74, 0x00, 0x79, 0x00, 0x34, 0x06, 0x00, 0x00, 0x08, 0x00, 0x07, 0x00, 0xad, 0x1a, 0x15, 0xa3,
    0x28, 0x00, 0x00, 0x00, 0x63, 0x00, 0x61, 0x00, 0x70, 0x00, 0x74, 0x00, 0x69, 0x00, 0x6f, 0x00,
    0x6e, 0x00, 0x05, 0x00, 0x00, 0x00, 0x70, 0x00, 0x61, 0x00, 0x67, 0x00, 0x65, 0x00, 0x64, 0x00,
    0x0d, 0x00, 0x04, 0x00, 0x75, 0xf3, 0x0d, 0xbc, 0x98, 0xff, 0xff, 0xff, 0x66, 0x00, 0x6f, 0x00,
    0x6e, 0x00, 0x74, 0x00, 0x03, 0x52, 0xe3, 0x0b, 0x91, 0x8f, 0xce, 0x11, 0x9d, 0xe3, 0x00, 0xaa,
    0x00, 0x4b, 0xb8, 0x51, 0x01, 0xa1, 0x00, 0x06, 0xbc, 0x02, 0xc0, 0xd4, 0x01, 0x00, 0x05, 0x41,
    0x72, 0x69, 0x61, 0x6c,
};

/* a picture of 4 x 2 pixels (a BMP) for the Picture property of UCPage */
static const unsigned char BMP4X2[78] = { 0x42, 0x4d, 0x4e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff };
/* UCPage's stream with that Picture (and the ambient Font of InitProperties), as VB6's LbCtl2.ocx saves it (ppcli in the
   VM: pp-pic.bin): the Picture as StdPicture's CLSID, "lt", the size and VB6's BMP */
static const unsigned char VB6_PIC[252] = {
    0x93, 0xb2, 0x00, 0x00, 0xfc, 0x00, 0x00, 0x00, 0x03, 0x00, 0x08, 0x00, 0x0b, 0xf2, 0x57, 0x47,
    0x20, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x65, 0x00, 0x78, 0x00, 0x74, 0x00, 0x65, 0x00, 0x6e, 0x00,
    0x74, 0x00, 0x78, 0x00, 0x89, 0x10, 0x00, 0x00, 0x03, 0x00, 0x08, 0x00, 0x0a, 0xf2, 0x57, 0x47,
    0x20, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x65, 0x00, 0x78, 0x00, 0x74, 0x00, 0x65, 0x00, 0x6e, 0x00,
    0x74, 0x00, 0x79, 0x00, 0x34, 0x06, 0x00, 0x00, 0x0d, 0x00, 0x04, 0x00, 0x75, 0xf3, 0x0d, 0xbc,
    0x34, 0x00, 0x00, 0x00, 0x66, 0x00, 0x6f, 0x00, 0x6e, 0x00, 0x74, 0x00, 0x03, 0x52, 0xe3, 0x0b,
    0x91, 0x8f, 0xce, 0x11, 0x9d, 0xe3, 0x00, 0xaa, 0x00, 0x4b, 0xb8, 0x51, 0x01, 0xa1, 0x00, 0x00,
    0x90, 0x01, 0x44, 0x42, 0x01, 0x00, 0x05, 0x41, 0x72, 0x69, 0x61, 0x6c, 0x0d, 0x00, 0x07, 0x00,
    0xb6, 0x7a, 0x22, 0xd2, 0x8c, 0xff, 0xff, 0xff, 0x70, 0x00, 0x69, 0x00, 0x63, 0x00, 0x74, 0x00,
    0x75, 0x00, 0x72, 0x00, 0x65, 0x00, 0x04, 0x52, 0xe3, 0x0b, 0x91, 0x8f, 0xce, 0x11, 0x9d, 0xe3,
    0x00, 0xaa, 0x00, 0x4b, 0xb8, 0x51, 0x6c, 0x74, 0x00, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x42, 0x4d,
    0x4e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00,
    0x04, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff,
    0x00, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff
};
static const unsigned VB6_PIC_N = sizeof VB6_PIC;

static HWND form;
static char evlog[256];
static DWORD act_flags = 0xffff;
static int invalidates, page_status;

/* ---------------------------------------------------------------- the site of a control */
typedef struct site {
    const IOleClientSiteVtbl *cs;
    const IOleInPlaceSiteWindowlessVtbl *ips;
    const IOleControlSiteVtbl *ocs;
    const IDispatchVtbl *amb;
    const IDispatchVtbl *ext;
    WCHAR name[32];
    RECT pos;
    int wl;                                     /* the site supports windowless controls */
} site;
#define SITE(p, f) ((site *)((char *)(p) - offsetof(site, f)))
static HRESULT site_qi(site *s, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IOleClientSite)) *pv = &s->cs;
    else if (IsEqualGUID(r, &IID_IOleWindow) || IsEqualGUID(r, &IID_IOleInPlaceSite)) *pv = &s->ips;
    else if (s->wl && (IsEqualGUID(r, &IID_IOleInPlaceSiteEx) || IsEqualGUID(r, &IID_IOleInPlaceSiteWindowless))) *pv = &s->ips;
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
UNK(IOleInPlaceSiteWindowless, ips)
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

/* ---------------------------------------------------------------- the frame (UI activation: SetActiveObject) */
typedef IOleInPlaceFrame F;
static int active_set;
static HRESULT STDMETHODCALLTYPE fr_qi(F *This, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IOleWindow) || IsEqualGUID(r, &IID_IOleInPlaceUIWindow) ||
        IsEqualGUID(r, &IID_IOleInPlaceFrame)) { *pv = This; return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE fr_ar(F *This) { (void)This; return 2; }
static ULONG STDMETHODCALLTYPE fr_rl(F *This) { (void)This; return 1; }
static HRESULT STDMETHODCALLTYPE fr_GetWindow(F *This, HWND *h) { (void)This; *h = form; return S_OK; }
static HRESULT STDMETHODCALLTYPE fr_CSH(F *This, BOOL b) { (void)This; (void)b; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE fr_GetBorder(F *This, LPRECT r) { (void)This; (void)r; return INPLACE_E_NOTOOLSPACE; }
static HRESULT STDMETHODCALLTYPE fr_RBS(F *This, LPCBORDERWIDTHS b) { (void)This; (void)b; return INPLACE_E_NOTOOLSPACE; }
static HRESULT STDMETHODCALLTYPE fr_SBS(F *This, LPCBORDERWIDTHS b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE fr_SetActiveObject(F *This, IOleInPlaceActiveObject *a, LPCOLESTR n) { (void)This; (void)n; if (a) active_set++; return S_OK; }
static HRESULT STDMETHODCALLTYPE fr_InsertMenus(F *This, HMENU m, LPOLEMENUGROUPWIDTHS w) { (void)This; (void)m; (void)w; return S_OK; }
static HRESULT STDMETHODCALLTYPE fr_SetMenu(F *This, HMENU m, HOLEMENU h, HWND w) { (void)This; (void)m; (void)h; (void)w; return S_OK; }
static HRESULT STDMETHODCALLTYPE fr_RemoveMenus(F *This, HMENU m) { (void)This; (void)m; return S_OK; }
static HRESULT STDMETHODCALLTYPE fr_SetStatusText(F *This, LPCOLESTR t) { (void)This; (void)t; return S_OK; }
static HRESULT STDMETHODCALLTYPE fr_EnableModeless(F *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE fr_TA(F *This, LPMSG m, WORD id) { (void)This; (void)m; (void)id; return S_FALSE; }
static const IOleInPlaceFrameVtbl fr_vtbl = { fr_qi, fr_ar, fr_rl, fr_GetWindow, fr_CSH, fr_GetBorder, fr_RBS, fr_SBS,
                                              fr_SetActiveObject, fr_InsertMenus, fr_SetMenu, fr_RemoveMenus,
                                              fr_SetStatusText, fr_EnableModeless, fr_TA };
static struct { const IOleInPlaceFrameVtbl *v; } frame = { &fr_vtbl };

typedef IOleInPlaceSiteWindowless W;
static HRESULT STDMETHODCALLTYPE ips_GetWindow(W *This, HWND *h) { (void)This; *h = form; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_CSH(W *This, BOOL b) { (void)This; (void)b; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ips_Can(W *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnIPA(W *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnUIA(W *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_GetWindowContext(W *This, IOleInPlaceFrame **f, IOleInPlaceUIWindow **d,
                                                      LPRECT pos, LPRECT clip, LPOLEINPLACEFRAMEINFO fi)
{
    site *s = SITE(This, ips);
    *f = (IOleInPlaceFrame *)&frame; *d = 0; *pos = s->pos; *clip = s->pos;
    if (fi) { fi->fMDIApp = FALSE; fi->hwndFrame = form; fi->haccel = 0; fi->cAccelEntries = 0; }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ips_Scroll(W *This, SIZE e) { (void)This; (void)e; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnUID(W *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnIPD(W *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_Discard(W *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_DAU(W *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnPosRectChange(W *This, LPCRECT r) { SITE(This, ips)->pos = *r; return S_OK; }
/* IOleInPlaceSiteEx */
static HRESULT STDMETHODCALLTYPE ips_OnIPAEx(W *This, BOOL *noredraw, DWORD fl) { (void)This; if (noredraw) *noredraw = FALSE; act_flags = fl; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnIPDEx(W *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_RequestUIActivate(W *This) { (void)This; return S_OK; }
/* IOleInPlaceSiteWindowless */
static HRESULT STDMETHODCALLTYPE ips_CanWl(W *This) { (void)This; return S_OK; }
static int captured, capture_calls;
static HRESULT STDMETHODCALLTYPE ips_GetCapture(W *This) { (void)This; return captured ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE ips_SetCapture(W *This, BOOL b)
{                                               /* (the form's capture, as a container's: VB6 asks Windows whose it is) */
    (void)This; captured = b; capture_calls++;
    if (b) SetCapture(form); else if (GetCapture() == form) ReleaseCapture();
    return S_OK;
}
static int focused, focus_calls;
static HRESULT STDMETHODCALLTYPE ips_GetFocus(W *This) { (void)This; return focused ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE ips_SetFocus(W *This, BOOL b) { (void)This; focused = b; focus_calls++; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_GetDC(W *This, LPCRECT r, DWORD fl, HDC *dc) { (void)This; (void)r; (void)fl; *dc = GetDC(form); return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_ReleaseDC(W *This, HDC dc) { (void)This; ReleaseDC(form, dc); return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_InvalidateRect(W *This, LPCRECT r, BOOL e) { (void)This; (void)r; (void)e; invalidates++; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_InvalidateRgn(W *This, HRGN g, BOOL e) { (void)This; (void)g; (void)e; invalidates++; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_ScrollRect(W *This, INT dx, INT dy, LPCRECT a, LPCRECT b) { (void)This; (void)dx; (void)dy; (void)a; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_AdjustRect(W *This, LPRECT r) { (void)This; (void)r; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_OnDefWindowMessage(W *This, UINT m, WPARAM w, LPARAM l, LRESULT *res) { (void)This; (void)m; (void)w; (void)l; *res = 0; return S_FALSE; }
static const IOleInPlaceSiteWindowlessVtbl ips_vtbl = {
    ips_qi, ips_ar, ips_rl, ips_GetWindow, ips_CSH, ips_Can, ips_OnIPA, ips_OnUIA, ips_GetWindowContext, ips_Scroll,
    ips_OnUID, ips_OnIPD, ips_Discard, ips_DAU, ips_OnPosRectChange, ips_OnIPAEx, ips_OnIPDEx, ips_RequestUIActivate,
    ips_CanWl, ips_GetCapture, ips_SetCapture, ips_GetFocus, ips_SetFocus, ips_GetDC, ips_ReleaseDC, ips_InvalidateRect,
    ips_InvalidateRgn, ips_ScrollRect, ips_AdjustRect, ips_OnDefWindowMessage };

static HRESULT STDMETHODCALLTYPE ocs_OnControlInfoChanged(IOleControlSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ocs_Lock(IOleControlSite *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE ocs_GetExtendedControl(IOleControlSite *This, IDispatch **d)
{
    *d = (IDispatch *)&SITE(This, ocs)->ext;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ocs_Transform(IOleControlSite *This, POINTL *a, POINTF *b, DWORD f) { (void)This; (void)a; (void)b; (void)f; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ocs_TA(IOleControlSite *This, MSG *m, DWORD k) { (void)This; (void)m; (void)k; return S_FALSE; }
static HRESULT STDMETHODCALLTYPE ocs_OnFocus(IOleControlSite *This, BOOL f) { (void)This; (void)f; return S_OK; }
static HRESULT STDMETHODCALLTYPE ocs_Show(IOleControlSite *This) { (void)This; return E_NOTIMPL; }
static const IOleControlSiteVtbl ocs_vtbl = { ocs_qi, ocs_ar, ocs_rl, ocs_OnControlInfoChanged, ocs_Lock, ocs_GetExtendedControl,
                                              ocs_Transform, ocs_TA, ocs_OnFocus, ocs_Show };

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
        fd.cbSizeofstruct = sizeof fd; fd.lpstrName = (LPOLESTR)L"Arial"; fd.cySize.int64 = 82500; fd.sWeight = 400;
        fd.sCharset = 161;      /* (Arial Greek: a font of every Windows and of Wine, kept as it is asked; MS Sans Serif
                                   of a Greek Windows is realized Greek, Wine's as Arial; charset 0 is DEFAULT_CHARSET
                                   in a stream of ours) */
        IDispatch *font = 0;
        if (FAILED(OleCreateFontIndirect(&fd, &IID_IFontDisp, (void **)&font))) return E_FAIL;
        res->vt = VT_DISPATCH; res->pdispVal = font;
        return S_OK;
    }
    return DISP_E_MEMBERNOTFOUND;
}
static const IDispatchVtbl amb_vtbl = { amb_qi, amb_ar, amb_rl, d_tic, d_ti, amb_ids, amb_invoke };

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

/* ---------------------------------------------------------------- the events (UCWl1_Clicked) */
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
    char arg[128] = "";
    if (dp && dp->cArgs == 1 && dp->rgvarg[0].vt == VT_BSTR && dp->rgvarg[0].bstrVal)
        WideCharToMultiByte(CP_UTF8, 0, dp->rgvarg[0].bstrVal, -1, arg, sizeof arg, 0, 0);
    snprintf(evlog + strlen(evlog), sizeof evlog - strlen(evlog), *arg ? "[event %ld %s]" : "[event %ld]", (long)id, arg);
    return S_OK;
}
static const IDispatchVtbl snk_vtbl = { snk_qi, ext_ar, ext_rl, d_tic, d_ti, amb_ids, snk_invoke };
static struct { const IDispatchVtbl *v; } sink = { &snk_vtbl };

/* ---------------------------------------------------------------- the site of a property page */
static HRESULT STDMETHODCALLTYPE pps_qi(IPropertyPageSite *This, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IPropertyPageSite)) { *pv = This; return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE pps_ar(IPropertyPageSite *This) { (void)This; return 2; }
static ULONG STDMETHODCALLTYPE pps_rl(IPropertyPageSite *This) { (void)This; return 1; }
static HRESULT STDMETHODCALLTYPE pps_OnStatusChange(IPropertyPageSite *This, DWORD f) { (void)This; page_status |= (int)f; return S_OK; }
static HRESULT STDMETHODCALLTYPE pps_GetLocaleID(IPropertyPageSite *This, LCID *l) { (void)This; *l = 0x409; return S_OK; }
static HRESULT STDMETHODCALLTYPE pps_GetPageContainer(IPropertyPageSite *This, IUnknown **u) { (void)This; *u = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE pps_TA(IPropertyPageSite *This, MSG *m) { (void)This; (void)m; return S_FALSE; }
static const IPropertyPageSiteVtbl pps_vtbl = { pps_qi, pps_ar, pps_rl, pps_OnStatusChange, pps_GetLocaleID,
                                                pps_GetPageContainer, pps_TA };
static struct { const IPropertyPageSiteVtbl *v; } psite = { &pps_vtbl };

/* ---------------------------------------------------------------- helpers */
static HRESULT call(IDispatch *d, const WCHAR *name, WORD flags, VARIANT *args, int n, VARIANT *res)
{
    DISPID id = 0, put = DISPID_PROPERTYPUT;
    if (name && FAILED(IDispatch_GetIDsOfNames(d, &IID_NULL, (LPOLESTR *)&name, 1, 0, &id))) return DISP_E_UNKNOWNNAME;
    DISPPARAMS dp = { args, (flags & DISPATCH_PROPERTYPUT) ? &put : 0, (UINT)n, (flags & DISPATCH_PROPERTYPUT) ? 1u : 0u };
    if (res) VariantInit(res);
    EXCEPINFO ei; memset(&ei, 0, sizeof ei);
    HRESULT hr = IDispatch_Invoke(d, id, &IID_NULL, 0, flags, &dp, res, &ei, 0);
    if (FAILED(hr) && getenv("PPCLI_TRACE"))
        printf("(%ls: %08lx %08lx %ls)\n", name ? name : L"", (unsigned long)hr, (unsigned long)ei.scode,
               ei.bstrDescription ? ei.bstrDescription : L"");
    return hr;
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
    if (FAILED(call(d, name, DISPATCH_PROPERTYGET | DISPATCH_METHOD, 0, 0, &v))) return -1;
    long r = SUCCEEDED(VariantChangeType(&l, &v, 0, VT_I4)) ? l.lVal : -1;
    VariantClear(&v);
    return r;
}
static void pump(int n)
{
    MSG m;
    for (int i = 0; i < n; i++) {
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        Sleep(10);
    }
}
/* the name a CLSID has in the registry (a page of ours: LbCtl2.PPCap) or "StandardFont" for the one of OLE */
static void clsid_name(REFCLSID c, char *out, int n)
{
    static const CLSID font_page = { 0x7EBDAAE0, 0x8120, 0x11CF, { 0x89, 0x9F, 0x00, 0xAA, 0x00, 0x68, 0x8B, 0x10 } };
    if (IsEqualGUID(c, &font_page)) { snprintf(out, n, "StandardFont"); return; }
    WCHAR g[40], key[64];
    StringFromGUID2(c, g, 40);
    wsprintfW(key, L"CLSID\\%s", g);
    WCHAR v[128]; LONG sz = sizeof v;
    if (RegQueryValueW(HKEY_CLASSES_ROOT, key, v, &sz) == ERROR_SUCCESS) WideCharToMultiByte(CP_UTF8, 0, v, -1, out, n, 0, 0);
    else WideCharToMultiByte(CP_UTF8, 0, g, -1, out, n, 0, 0);
}

static IOleObject *make(site *s, const WCHAR *progid, const WCHAR *name, int wl, int top)
{
    CLSID c;
    if (FAILED(CLSIDFromProgID(progid, &c))) { printf("%ls not registered\n", progid); return 0; }
    IOleObject *o = 0;
    HRESULT hr = CoCreateInstance(&c, 0, CLSCTX_INPROC_SERVER, &IID_IOleObject, (void **)&o);
    if (FAILED(hr)) { printf("CoCreateInstance: %08lx\n", (unsigned long)hr); return 0; }
    s->cs = &cs_vtbl; s->ips = &ips_vtbl; s->ocs = &ocs_vtbl; s->amb = &amb_vtbl; s->ext = &ext_vtbl; s->wl = wl;
    lstrcpynW(s->name, name, 32);
    SetRect(&s->pos, 16, top, 136, top + 40);
    IOleObject_SetClientSite(o, (IOleClientSite *)&s->cs);
    IPersistStreamInit *ps = 0;
    if (SUCCEEDED(IOleObject_QueryInterface(o, &IID_IPersistStreamInit, (void **)&ps))) {
        IPersistStreamInit_InitNew(ps);
        IPersistStreamInit_Release(ps);
    }
    hr = IOleObject_DoVerb(o, OLEIVERB_INPLACEACTIVATE, 0, (IOleClientSite *)&s->cs, 0, form, &s->pos);
    if (FAILED(hr)) printf("DoVerb: %08lx\n", (unsigned long)hr);
    return o;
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
static void pages(void)
{
    static site s;
    IOleObject *o = make(&s, L"LbCtl2.UCPage", L"UCPage1", 0, 16);
    if (!o) return;
    IDispatch *d = 0;
    IOleObject_QueryInterface(o, &IID_IDispatch, (void **)&d);
    char t[256];
    get_text(d, L"Caption", t, sizeof t); printf("caption: %s\n", t);
    get_text(d, L"FontDesc", t, sizeof t); printf("font: %s\n", t);
    {                                           /* a Font set, then the control saved: its entries (vt, name) */
        FONTDESC fd; memset(&fd, 0, sizeof fd);
        fd.cbSizeofstruct = sizeof fd; fd.lpstrName = (LPOLESTR)L"Arial"; fd.cySize.int64 = 120000; fd.sWeight = 700;
        fd.sCharset = 161; fd.fItalic = TRUE;
        IDispatch *font = 0;
        OleCreateFontIndirect(&fd, &IID_IFontDisp, (void **)&font);
        VARIANT a; VariantInit(&a); a.vt = VT_DISPATCH; a.pdispVal = font;
        DISPID id = 0, put = DISPID_PROPERTYPUT; const WCHAR *nm = L"Font";
        IDispatch_GetIDsOfNames(d, &IID_NULL, (LPOLESTR *)&nm, 1, 0, &id);
        DISPPARAMS dp = { &a, &put, 1, 1 };
        EXCEPINFO ei; memset(&ei, 0, sizeof ei);
        HRESULT hr = IDispatch_Invoke(d, id, &IID_NULL, 0, DISPATCH_PROPERTYPUTREF, &dp, 0, &ei, 0);
        if (FAILED(hr) && getenv("PPCLI_TRACE"))
            printf("(Font: %08lx %08lx %ls)\n", (unsigned long)hr, (unsigned long)ei.scode, ei.bstrDescription ? ei.bstrDescription : L"");
        printf("set font: %s\n", SUCCEEDED(hr) ? "ok" : "failed");
        get_text(d, L"FontDesc", t, sizeof t); printf("font: %s\n", t);
        IDispatch_Release(font);
        IPersistStreamInit *ps = 0; IStream *st = 0; HGLOBAL hg = 0;
        CreateStreamOnHGlobal(0, TRUE, &st);
        if (SUCCEEDED(IOleObject_QueryInterface(o, &IID_IPersistStreamInit, (void **)&ps))) {
            IPersistStreamInit_Save(ps, st, TRUE);
            IPersistStreamInit_Release(ps);
        }
        STATSTG sg; memset(&sg, 0, sizeof sg);
        IStream_Stat(st, &sg, STATFLAG_NONAME);
        GetHGlobalFromStream(st, &hg);
        const unsigned char *b = (const unsigned char *)GlobalLock(hg);
        unsigned len = (unsigned)sg.cbSize.QuadPart, at = 8, guard = 0;
        printf("saved: %u bytes:", len);
        while (at + 12 <= len && guard++ < 20) {
            unsigned short vt = *(const unsigned short *)(b + at), nl = *(const unsigned short *)(b + at + 2) & 0x3ff;
            int off = *(const int *)(b + at + 8);
            char nm8[64] = "";
            WideCharToMultiByte(CP_UTF8, 0, (const WCHAR *)(b + at + 12), nl, nm8, sizeof nm8 - 1, 0, 0);
            printf(" %s:%u", nm8, vt);
            if (off <= 0) break;
            at += (unsigned)off;
        }
        printf("\n");
        FILE *fo = fopen("pp-stream.bin", "wb");
        if (fo) { fwrite(b, 1, len, fo); fclose(fo); }
        GlobalUnlock(hg);
        IStream_Release(st);
    }
    ISpecifyPropertyPages *sp = 0;
    if (FAILED(IOleObject_QueryInterface(o, &IID_ISpecifyPropertyPages, (void **)&sp))) { printf("no ISpecifyPropertyPages\n"); goto done; }
    CAUUID cp; memset(&cp, 0, sizeof cp);
    ISpecifyPropertyPages_GetPages(sp, &cp);
    printf("pages: %lu", (unsigned long)cp.cElems);
    for (ULONG i = 0; i < cp.cElems; i++) { clsid_name(&cp.pElems[i], t, sizeof t); printf(" %s", t); }
    printf("\n");
    ISpecifyPropertyPages_Release(sp);
    for (ULONG i = 0; i < cp.cElems; i++) {
        clsid_name(&cp.pElems[i], t, sizeof t);
        if (!strcmp(t, "StandardFont")) continue;
        IPropertyPage *pg = 0;
        HRESULT hr = CoCreateInstance(&cp.pElems[i], 0, CLSCTX_INPROC_SERVER, &IID_IPropertyPage, (void **)&pg);
        if (FAILED(hr)) { printf("page %s: %08lx\n", t, (unsigned long)hr); continue; }
        IDispatch *pd0 = 0;
        printf("page %s: dispatch %s\n", t, SUCCEEDED(IPropertyPage_QueryInterface(pg, &IID_IDispatch, (void **)&pd0)) ? "yes" : "no");
        if (pd0) IDispatch_Release(pd0);
        IPropertyPage_SetPageSite(pg, (IPropertyPageSite *)&psite);
        PROPPAGEINFO pi; memset(&pi, 0, sizeof pi); pi.cb = sizeof pi;
        IPropertyPage_GetPageInfo(pg, &pi);
        printf("info: %ls %ldx%ld\n", pi.pszTitle ? pi.pszTitle : L"", (long)pi.size.cx, (long)pi.size.cy);
        CoTaskMemFree(pi.pszTitle); CoTaskMemFree(pi.pszDocString); CoTaskMemFree(pi.pszHelpFile);
        IUnknown *u = 0;
        IOleObject_QueryInterface(o, &IID_IUnknown, (void **)&u);
        hr = IPropertyPage_SetObjects(pg, 1, &u);
        printf("setobjects: %s\n", SUCCEEDED(hr) ? "ok" : "failed");
        RECT r = { 0, 120, 200, 220 };
        hr = IPropertyPage_Activate(pg, form, &r, FALSE);
        printf("activate: %s\n", SUCCEEDED(hr) ? "ok" : "failed");
        IPropertyPage_Show(pg, SW_SHOW);
        pump(20);
        /* its TextBox, by the page's own interface (CapText: txtCap.Text) */
        IDispatch *pd = 0;
        IPropertyPage_QueryInterface(pg, &IID_IDispatch, (void **)&pd);
        char et[128] = "(error)";
        if (pd) get_text(pd, L"CapText", et, sizeof et);
        printf("textbox: %s\n", et);
        printf("dirty: %s\n", IPropertyPage_IsPageDirty(pg) == S_OK ? "yes" : "no");
        if (pd) {
            VARIANT a; VariantInit(&a); a.vt = VT_BSTR; a.bstrVal = SysAllocString(L"from the page");
            call(pd, L"CapText", DISPATCH_PROPERTYPUT, &a, 1, 0);
            VariantClear(&a);
            IDispatch_Release(pd);
        }
        pump(10);
        printf("status: %d, dirty: %s\n", page_status, IPropertyPage_IsPageDirty(pg) == S_OK ? "yes" : "no");
        hr = IPropertyPage_Apply(pg);
        printf("apply: %s, dirty: %s\n", SUCCEEDED(hr) ? "ok" : "failed", IPropertyPage_IsPageDirty(pg) == S_OK ? "yes" : "no");
        get_text(d, L"Caption", t, sizeof t); printf("caption: %s\n", t);
        {                                       /* IPropertyPage2::EditProperty: the DISPID of the control's Caption */
            IPropertyPage2 *p2 = 0;
            DISPID cid = 0; const WCHAR *cn = L"Caption";
            IDispatch_GetIDsOfNames(d, &IID_NULL, (LPOLESTR *)&cn, 1, 0, &cid);
            if (SUCCEEDED(IPropertyPage_QueryInterface(pg, &IID_IPropertyPage2, (void **)&p2)) && p2) {
                HRESULT he = IPropertyPage2_EditProperty(p2, cid);
                IDispatch *pd2 = 0; char le[128] = "(none)";
                if (SUCCEEDED(IPropertyPage_QueryInterface(pg, &IID_IDispatch, (void **)&pd2)) && pd2) {
                    get_text(pd2, L"LastEdit", le, sizeof le);
                    IDispatch_Release(pd2);
                }
                printf("editproperty: %s, %s\n", he == S_OK ? "S_OK" : he == E_NOTIMPL ? "E_NOTIMPL" : FAILED(he) ? "failed" : "S_FALSE", le);
                IPropertyPage2_Release(p2);
            } else printf("editproperty: no IPropertyPage2\n");
        }
        hr = IPropertyPage_Deactivate(pg);
        printf("deactivate: %s\n", SUCCEEDED(hr) ? "ok" : "failed");
        IPropertyPage_SetObjects(pg, 0, 0);
        IPropertyPage_SetPageSite(pg, 0);
        IPropertyPage_Release(pg);
        u->lpVtbl->Release(u);
    }
    CoTaskMemFree(cp.pElems);
done:
    IDispatch_Release(d);
    close_it(o);
}

/* VB6's stream of UCPage1 loaded into a control (its Font: ReadProperty of an object), then saved again */
static void vb6_stream(void)
{
    static site s;
    CLSID c;
    if (FAILED(CLSIDFromProgID(L"LbCtl2.UCPage", &c))) return;
    IOleObject *o = 0;
    if (FAILED(CoCreateInstance(&c, 0, CLSCTX_INPROC_SERVER, &IID_IOleObject, (void **)&o))) return;
    s.cs = &cs_vtbl; s.ips = &ips_vtbl; s.ocs = &ocs_vtbl; s.amb = &amb_vtbl; s.ext = &ext_vtbl; s.wl = 0;
    lstrcpynW(s.name, L"UCPage1", 32);
    SetRect(&s.pos, 16, 16, 176, 76);
    IOleObject_SetClientSite(o, (IOleClientSite *)&s.cs);
    IPersistStreamInit *ps = 0;
    IOleObject_QueryInterface(o, &IID_IPersistStreamInit, (void **)&ps);
    IStream *st = 0; ULONG wr; LARGE_INTEGER z; z.QuadPart = 0;
    CreateStreamOnHGlobal(0, TRUE, &st);
    IStream_Write(st, VB6_PAGE, sizeof VB6_PAGE, &wr);
    IStream_Seek(st, z, STREAM_SEEK_SET, 0);
    HRESULT hr = ps ? IPersistStreamInit_Load(ps, st) : E_NOINTERFACE;
    IStream_Release(st);
    IDispatch *d = 0;
    IOleObject_QueryInterface(o, &IID_IDispatch, (void **)&d);
    char t1[128], t2[128];
    get_text(d, L"Caption", t1, sizeof t1); get_text(d, L"FontDesc", t2, sizeof t2);
    printf("vb6 stream: %s, %s, %s\n", SUCCEEDED(hr) ? "loaded" : "not loaded", t1, t2);
    IStream *st2 = 0; HGLOBAL hg = 0;
    CreateStreamOnHGlobal(0, TRUE, &st2);
    if (ps) IPersistStreamInit_Save(ps, st2, TRUE);
    STATSTG sg; memset(&sg, 0, sizeof sg);
    IStream_Stat(st2, &sg, STATFLAG_NONAME);
    GetHGlobalFromStream(st2, &hg);
    const unsigned char *b = (const unsigned char *)GlobalLock(hg);
    unsigned len = (unsigned)sg.cbSize.QuadPart, at = 0;
    while (at < len && at < sizeof VB6_PAGE && b[at] == VB6_PAGE[at]) at++;
    if (at == len && len == sizeof VB6_PAGE) printf("saved again: as VB6's\n");
    else printf("saved again: differs at %u (%u bytes)\n", at, len);
    GlobalUnlock(hg);
    IStream_Release(st2);
    if (ps) IPersistStreamInit_Release(ps);
    if (d) IDispatch_Release(d);
    close_it(o);
}

/* the saved stream of a control: its entries (name:vt) and its bytes */
static unsigned char *save_of(IOleObject *o, unsigned *len)
{
    IPersistStreamInit *ps = 0; IStream *st = 0; HGLOBAL hg = 0;
    *len = 0;
    if (FAILED(IOleObject_QueryInterface(o, &IID_IPersistStreamInit, (void **)&ps))) return 0;
    CreateStreamOnHGlobal(0, TRUE, &st);
    IPersistStreamInit_Save(ps, st, TRUE);
    IPersistStreamInit_Release(ps);
    STATSTG sg; memset(&sg, 0, sizeof sg);
    IStream_Stat(st, &sg, STATFLAG_NONAME);
    GetHGlobalFromStream(st, &hg);
    *len = (unsigned)sg.cbSize.QuadPart;
    unsigned char *b = (unsigned char *)malloc(*len ? *len : 1);
    const unsigned char *p = (const unsigned char *)GlobalLock(hg);
    if (b && p) memcpy(b, p, *len);
    GlobalUnlock(hg);
    IStream_Release(st);
    return b;
}
static void entries(const unsigned char *b, unsigned len)
{
    unsigned at = 8, guard = 0;
    while (at + 12 <= len && guard++ < 20) {
        unsigned short vt = *(const unsigned short *)(b + at), nl = *(const unsigned short *)(b + at + 2) & 0x3ff;
        int off = *(const int *)(b + at + 8);
        char nm8[64] = "";
        WideCharToMultiByte(CP_UTF8, 0, (const WCHAR *)(b + at + 12), nl, nm8, sizeof nm8 - 1, 0, 0);
        printf(" %s:%u", nm8, vt);
        if (off <= 0) break;
        at += (unsigned)off;
    }
}
/* a Picture property: set (a picture of OLE), saved (VB6's bytes), loaded again from VB6's stream */
static void pictures(void)
{
    static site s1, s2;
    IOleObject *o = make(&s1, L"LbCtl2.UCPage", L"UCPage1", 0, 16);
    if (!o) return;
    IDispatch *d = 0;
    IOleObject_QueryInterface(o, &IID_IDispatch, (void **)&d);
    IStream *st = 0; ULONG wr; LARGE_INTEGER z; z.QuadPart = 0;
    CreateStreamOnHGlobal(0, TRUE, &st);
    IStream_Write(st, BMP4X2, sizeof BMP4X2, &wr);
    IStream_Seek(st, z, STREAM_SEEK_SET, 0);
    IDispatch *pic = 0;
    HRESULT hr = OleLoadPicture(st, sizeof BMP4X2, FALSE, &IID_IPictureDisp, (void **)&pic);
    IStream_Release(st);
    char t[128];
    get_text(d, L"PicDesc", t, sizeof t); printf("picture: %s\n", t);
    if (SUCCEEDED(hr) && pic) {
        VARIANT a; VariantInit(&a); a.vt = VT_DISPATCH; a.pdispVal = pic;
        DISPID id = 0, put = DISPID_PROPERTYPUT; const WCHAR *nm = L"Picture";
        IDispatch_GetIDsOfNames(d, &IID_NULL, (LPOLESTR *)&nm, 1, 0, &id);
        DISPPARAMS dp = { &a, &put, 1, 1 };
        hr = IDispatch_Invoke(d, id, &IID_NULL, 0, DISPATCH_PROPERTYPUTREF, &dp, 0, 0, 0);
        IDispatch_Release(pic);
    }
    printf("set picture: %s\n", SUCCEEDED(hr) ? "ok" : "failed");
    get_text(d, L"PicDesc", t, sizeof t); printf("picture: %s\n", t);
    unsigned len = 0;
    unsigned char *b = save_of(o, &len);
    printf("saved: %u bytes:", len);
    if (b) entries(b, len);
    printf("\n");
    if (b) {
        FILE *fo = fopen("pp-pic.bin", "wb");
        if (fo) { fwrite(b, 1, len, fo); fclose(fo); }
        if (!VB6_PIC_N) printf("pic stream: (no stream of VB6 yet)\n");
        else {
            unsigned at = 0;
            while (at < len && at < VB6_PIC_N && b[at] == VB6_PIC[at]) at++;
            if (at == len && len == VB6_PIC_N) printf("pic stream: as VB6's\n");
            else printf("pic stream: differs at %u (%u bytes)\n", at, len);
        }
        free(b);
    }
    IDispatch_Release(d);
    close_it(o);
    if (!VB6_PIC_N || getenv("PPCLI_NOPIC2")) return;
    /* VB6's stream loaded into another control, saved again */
    CLSID c;
    if (FAILED(CLSIDFromProgID(L"LbCtl2.UCPage", &c))) return;
    o = 0;
    if (FAILED(CoCreateInstance(&c, 0, CLSCTX_INPROC_SERVER, &IID_IOleObject, (void **)&o))) return;
    s2.cs = &cs_vtbl; s2.ips = &ips_vtbl; s2.ocs = &ocs_vtbl; s2.amb = &amb_vtbl; s2.ext = &ext_vtbl; s2.wl = 0;
    lstrcpynW(s2.name, L"UCPage2", 32);
    SetRect(&s2.pos, 16, 16, 176, 76);
    IOleObject_SetClientSite(o, (IOleClientSite *)&s2.cs);
    IPersistStreamInit *ps = 0;
    IOleObject_QueryInterface(o, &IID_IPersistStreamInit, (void **)&ps);
    CreateStreamOnHGlobal(0, TRUE, &st);
    IStream_Write(st, VB6_PIC, VB6_PIC_N, &wr);
    IStream_Seek(st, z, STREAM_SEEK_SET, 0);
    hr = ps ? IPersistStreamInit_Load(ps, st) : E_NOINTERFACE;
    IStream_Release(st);
    if (ps) IPersistStreamInit_Release(ps);
    IOleObject_QueryInterface(o, &IID_IDispatch, (void **)&d);
    if (getenv("PPCLI_X1")) strcpy(t, "-"); else get_text(d, L"PicDesc", t, sizeof t);
    printf("vb6 pic stream: %s, %s\n", SUCCEEDED(hr) ? "loaded" : "not loaded", t);
    b = getenv("PPCLI_X2") ? 0 : save_of(o, &len);
    unsigned at = 0;
    while (b && at < len && at < VB6_PIC_N && b[at] == VB6_PIC[at]) at++;
    if (b && at == len && len == VB6_PIC_N) printf("saved again: as VB6's\n");
    else printf("saved again: differs at %u (%u bytes)\n", at, len);
    free(b);
    IDispatch_Release(d);
    close_it(o);
}

/* the sink on the control's events: its connection point other than IPropertyNotifySink
   (VB6's control has no IProvideClassInfo2: its connection points) */
static void advise_events(IOleObject *o)
{
    IConnectionPointContainer *cpc = 0; IEnumConnectionPoints *en = 0; IConnectionPoint *cp = 0;
    IProvideClassInfo2 *pci = 0;
    if (FAILED(IOleObject_QueryInterface(o, &IID_IConnectionPointContainer, (void **)&cpc)) || !cpc) return;
    if (SUCCEEDED(IOleObject_QueryInterface(o, &IID_IProvideClassInfo2, (void **)&pci)) && pci) {
        HRESULT hg = IProvideClassInfo2_GetGUID(pci, GUIDKIND_DEFAULT_SOURCE_DISP_IID, &evt_iid);
        IProvideClassInfo2_Release(pci);
        if (SUCCEEDED(hg) && SUCCEEDED(IConnectionPointContainer_FindConnectionPoint(cpc, &evt_iid, &cp)) && cp) {
            DWORD cookie = 0;
            IConnectionPoint_Advise(cp, (IUnknown *)&sink, &cookie);
            IConnectionPoint_Release(cp);
            IConnectionPointContainer_Release(cpc);
            return;
        }
    }
    if (SUCCEEDED(IConnectionPointContainer_EnumConnectionPoints(cpc, &en)) && en) {
        ULONG n = 0;
        while (IEnumConnectionPoints_Next(en, 1, &cp, &n) == S_OK && n == 1) {
            IID iid;
            if (SUCCEEDED(IConnectionPoint_GetConnectionInterface(cp, &iid)) && !IsEqualGUID(&iid, &IID_IPropertyNotifySink)) {
                DWORD cookie = 0;
                evt_iid = iid;
                IConnectionPoint_Advise(cp, (IUnknown *)&sink, &cookie);
                IConnectionPoint_Release(cp);
                break;
            }
            IConnectionPoint_Release(cp);
        }
        IEnumConnectionPoints_Release(en);
    }
    IConnectionPointContainer_Release(cpc);
}

static void windowless(int wl)
{
    static site s1, s2;
    site *s = wl ? &s1 : &s2;
    act_flags = 0xffff; invalidates = 0; evlog[0] = 0; active_set = 0; captured = 0; capture_calls = 0;
    IOleObject *o = make(s, L"LbCtl2.UCWl", L"UCWl1", wl, 80);
    if (!o) return;
    IDispatch *d = 0;
    IOleObject_QueryInterface(o, &IID_IDispatch, (void **)&d);
    advise_events(o);
    printf("%s site:\n", wl ? "windowless" : "windowed");
    if (wl) printf("activate ex: %s\n", act_flags == 0xffff ? "not called" : (act_flags & ACTIVATE_WINDOWLESS) ? "windowless" : "with a window");
    IOleInPlaceObjectWindowless *ipw = 0;
    printf("IOleInPlaceObjectWindowless: %s\n",
           SUCCEEDED(IOleObject_QueryInterface(o, &IID_IOleInPlaceObjectWindowless, (void **)&ipw)) ? "yes" : "no");
    IOleInPlaceObject *ip = 0; HWND h = 0; HRESULT hr = E_FAIL;
    if (SUCCEEDED(IOleObject_QueryInterface(o, &IID_IOleInPlaceObject, (void **)&ip))) {
        hr = IOleInPlaceObject_GetWindow(ip, &h);
        IOleInPlaceObject_Release(ip);
    }
    printf("getwindow: %s\n", SUCCEEDED(hr) && h ? (GetParent(h) == form ? "a window in the form" : "a window elsewhere") : "no window");
    printf("hwnd: %s\n", get_long(d, L"HwndNow") ? "not 0" : "0");
    pump(20);
    IViewObject *vo = 0;
    if (SUCCEEDED(IOleObject_QueryInterface(o, &IID_IViewObject, (void **)&vo))) {
        long p0 = get_long(d, L"Paints");
        HDC dc = GetDC(form);
        RECTL rl = { s->pos.left, s->pos.top, s->pos.right, s->pos.bottom };
        hr = IViewObject_Draw(vo, DVASPECT_CONTENT, -1, 0, 0, 0, dc, &rl, 0, 0, 0);
        ReleaseDC(form, dc);
        long p1 = get_long(d, L"Paints");
        if (getenv("PPCLI_TRACE")) printf("(paints %ld -> %ld)\n", p0, p1);
        printf("draw: %s, paint: %s\n", SUCCEEDED(hr) ? "ok" : "failed", p1 > p0 ? "yes" : "no");
        if (getenv("PPCLI_TRACE")) printf("(release vo)\n");
        IViewObject_Release(vo);
    }
    if (getenv("PPCLI_TRACE")) printf("(ipw %p)\n", (void *)ipw);
    {                                           /* where it is hit (IViewObjectEx): beside its Caption, on a transparent one */
        IViewObjectEx *vx = 0;
        if (wl && SUCCEEDED(IOleObject_QueryInterface(o, &IID_IViewObjectEx, (void **)&vx)) && vx) {
            DWORD hit = 99; POINT pt = { s->pos.left + 100, s->pos.top + 30 };
            HRESULT hh = IViewObjectEx_QueryHitPoint(vx, DVASPECT_CONTENT, &s->pos, pt, 0, &hit);
            printf("hit beside the caption: %s\n", FAILED(hh) ? "failed" : hit == HITRESULT_HIT ? "hit" : "outside");
            IViewObjectEx_Release(vx);
        } else if (wl) printf("hit beside the caption: no IViewObjectEx\n");
    }
    if (ipw) {
        LRESULT res = 0;
        LPARAM at = MAKELPARAM(s->pos.left + 5, s->pos.top + 5);
        POINT sp = { s->pos.left + 5, s->pos.top + 5 };      /* the mouse there too (a hit test by its place) */
        ClientToScreen(form, &sp);
        SetCursorPos(sp.x, sp.y);
        if (getenv("PPCLI_TRACE")) printf("(down)\n");
        HRESULT h1 = IOleInPlaceObjectWindowless_OnWindowMessage(ipw, WM_LBUTTONDOWN, MK_LBUTTON, at, &res);
        if (getenv("PPCLI_TRACE")) printf("(up)\n");
        HRESULT h2 = IOleInPlaceObjectWindowless_OnWindowMessage(ipw, WM_LBUTTONUP, 0, at, &res);
        pump(10);
        printf("click: %s %s, events: %s, uiactive: %s, capture: %d\n", h1 == S_OK ? "S_OK" : h1 == S_FALSE ? "S_FALSE" : "failed",
               h2 == S_OK ? "S_OK" : h2 == S_FALSE ? "S_FALSE" : "failed", evlog, active_set ? "yes" : "no", capture_calls);
        IOleInPlaceObjectWindowless_Release(ipw);
    }
    IDispatch_Release(d);
    close_it(o);
}

/* where an address is: its module and the offset in it */
static void where(const char *what, void *a)
{
    HMODULE m = 0; char n[MAX_PATH] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)a, &m) && m)
        GetModuleFileNameA(m, n, sizeof n);
    const char *b = strrchr(n, '\\');
    printf("%s %p: %s+0x%lx\n", what, a, b ? b + 1 : n, (unsigned long)((char *)a - (char *)m));
}
/* a crash not handled: where, and the frames of its stack (no debugger to wait for: the test ends) */
static LONG WINAPI unhandled(EXCEPTION_POINTERS *e)
{
    printf("crash %08lx\n", (unsigned long)e->ExceptionRecord->ExceptionCode);
    where("at", e->ExceptionRecord->ExceptionAddress);
#if defined(__i386__) || defined(_M_IX86)
    void **bp = (void **)e->ContextRecord->Ebp;
    for (int i = 0; i < 24 && bp && !IsBadReadPtr(bp, 8); i++, bp = (void **)bp[0]) where("from", bp[1]);
#endif
    ExitProcess(3);
}
static LONG CALLBACK crash(EXCEPTION_POINTERS *e)
{
    if (e->ExceptionRecord->ExceptionCode < 0xC0000000u || e->ExceptionRecord->ExceptionCode == 0xE06D7363u)
        return EXCEPTION_CONTINUE_SEARCH;       /* (debug strings, C++ exceptions: not a crash) */
    printf("exception %08lx at %p\n", (unsigned long)e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
    ExitProcess(3);
}

/* the form gives the mouse to the windowless control under it, as a container does (fwd: that control, fwd_at: where) */
static IOleInPlaceObjectWindowless *fwd;
static RECT fwd_at;
static LRESULT CALLBACK form_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (fwd && m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) {
        POINT p = { (short)LOWORD(l), (short)HIWORD(l) };
        if (PtInRect(&fwd_at, p) || GetCapture() == h) {
            LRESULT res = 0;
            HRESULT hr = IOleInPlaceObjectWindowless_OnWindowMessage(fwd, m, w, l, &res);
            if (hr == S_OK) return res;
        }
    }
    return DefWindowProcW(h, m, w, l);
}

/* UCWo: an opaque windowless control; IViewObjectEx's hit, then a real click of the mouse on it (the form gives it) */
static void opaque(void)
{
    static site s;
    evlog[0] = 0; active_set = 0; captured = 0; capture_calls = 0; focused = 0; focus_calls = 0;
    IOleObject *o = make(&s, L"LbCtl2.UCWo", L"UCWo1", 1, 160);
    if (!o) return;
    advise_events(o);
    printf("opaque:\n");
    IViewObjectEx *vx = 0;
    if (SUCCEEDED(IOleObject_QueryInterface(o, &IID_IViewObjectEx, (void **)&vx)) && vx) {
        DWORD hit = 99; POINT pt = { s.pos.left + 20, s.pos.top + 10 };
        HRESULT hh = IViewObjectEx_QueryHitPoint(vx, DVASPECT_CONTENT, &s.pos, pt, 0, &hit);
        printf("hit: %s\n", FAILED(hh) ? "failed" : hit == HITRESULT_HIT ? "hit" : "outside");
        IViewObjectEx_Release(vx);
    } else printf("hit: no IViewObjectEx\n");
    IOleInPlaceObjectWindowless *ipw = 0;
    if (SUCCEEDED(IOleObject_QueryInterface(o, &IID_IOleInPlaceObjectWindowless, (void **)&ipw)) && ipw) {
        fwd = ipw; fwd_at = s.pos;
        int tr = getenv("PPCLI_TRACE") != 0;
        if (tr) printf("(top)\n");
        SetWindowPos(form, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        pump(20);
        POINT sp = { s.pos.left + 20, s.pos.top + 10 };
        ClientToScreen(form, &sp);
        if (tr) printf("(cursor)\n");
        SetCursorPos(sp.x, sp.y);
        pump(10);
        evlog[0] = 0;
        if (tr) printf("(down)\n");
        mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
        pump(10);
        if (tr) printf("(up)\n");
        mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
        pump(30);
        if (tr) printf("(clicked)\n");
        printf("click: %s\n", evlog);
        printf("capture: %d calls, %s; focus: %d calls, %s\n", capture_calls, GetCapture() == form ? "held" : "free",
               focus_calls, focused ? "on" : "off");
        fwd = 0;
        IOleInPlaceObjectWindowless_Release(ipw);
    }
    close_it(o);
}

int main(void)
{
    if (getenv("PPCLI_TRACE")) AddVectoredExceptionHandler(1, crash);
    SetUnhandledExceptionFilter(unhandled);
    setvbuf(stdout, 0, _IONBF, 0);
    OleInitialize(0);
    WNDCLASSW wc; memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = form_proc; wc.hInstance = GetModuleHandleW(0); wc.lpszClassName = L"LbPpCli";
    RegisterClassW(&wc);
    form = CreateWindowExW(0, L"LbPpCli", L"PpCli", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 0, 0, 320, 280, 0, 0, wc.hInstance, 0);
    pages();
    if (!getenv("PPCLI_SKIP")) vb6_stream();
    if (!getenv("PPCLI_SKIP")) pictures();
    ShowWindow(form, SW_SHOWNOACTIVATE);
    UpdateWindow(form);
    windowless(1);
    windowless(0);
    opaque();
    printf("closed\n");
    DestroyWindow(form);
    OleUninitialize();
    return 0;
}
