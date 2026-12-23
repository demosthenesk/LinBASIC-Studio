/* udocsrv.c - the user documents of an ActiveX Document DLL / EXE made by LinBASIC Studio, in Internet Explorer
 * (Phase 56, Windows only).
 *
 * An ActiveX Document project is made as a COM server (comserver.c) whose user documents are document objects of
 * OLE (DocObjects): Internet Explorer opens a .vbd by the CLSID of its root storage (registry: DocObject,
 * BrowserFlags, EditFlags, as VB6 registers them), makes the object, loads it (IPersistFile, IPersistStorage,
 * IPersistStreamInit, IPersistMoniker: IE 11 uses IPersistMoniker), gives it its client site and asks it to show
 * itself: IOleObject::DoVerb -> IOleDocumentSite::ActivateMe -> IOleDocument::CreateView -> IOleDocumentView
 * (SetInPlaceSite, UIActivate, SetRect, Show). Before it goes, IE asks IsDirty - PropertyChanged made it modified -
 * and then asks "Do you want to save changes?" itself (Yes: IPersistFile::Save, the WriteProperties into the .vbd);
 * then UIActivate(FALSE), Show(FALSE), CloseView and IOleObject::Close. The focus of Windows gives ExitFocus /
 * EnterFocus (udoc.inc).
 * Hyperlink.NavigateTo / GoBack / GoForward go to IE's hyperlink frame (urlmon's HlinkSimpleNavigateToString,
 * HlinkGoBack, HlinkGoForward with the object), Parent is IE's IWebBrowser2 (IServiceProvider of the site).
 * The objects are the wrappers of com.c (vb_com_qi_hook gives these interfaces); the document itself (its window,
 * events, PropertyBag) is forms/udoc.inc's.
 * VBRT_UDOC_LOG=<file> (or a file udoc-trace.txt next to the server): what the container asks.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception. */
#ifdef _WIN32
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <olectl.h>
#include <ocidl.h>
#include <docobj.h>
#include <urlmon.h>
#include <servprov.h>
#include <stddef.h>
#define VB_WINDOWS_VT
#include "vbrt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const vb_comsrv vb_comsrv_def;
extern VB_IMPORT vb_i32 (*vb_com_qi_hook)(vbobj o, void *identity, const void *riid, void **pv);
extern VB_IMPORT void (*vb_com_ccw_gone_hook)(vbobj o);
void vb_err_clear_pending(void);

/* forms/udoc.inc */
void vbf_udoc_com_attach(vbobj o, void *site, const vbf_udoc_cb *cb);
void vbf_udoc_com_path(vbobj o, const char *path);
vb_i32 vbf_udoc_com_load(vbobj o, const void *d, int n, int has);
vb_i32 vbf_udoc_com_load_bytes(vbobj o, const void *d, int n);
vb_i32 vbf_udoc_com_load_file(vbobj o, const char *path);
vb_i32 vbf_udoc_com_save(vbobj o, void **out, int *n);
vb_i32 vbf_udoc_com_save_file(vbobj o, const char *path);
int vbf_udoc_com_dirty(vbobj o);
void vbf_udoc_com_clean(vbobj o);
void *vbf_udoc_com_window(vbobj o, void *parent, int x, int y, int w, int h);
void vbf_udoc_com_show(vbobj o, int on);
vb_i32 vbf_udoc_com_ask(vbobj o);
void vbf_udoc_com_detach(vbobj o);
void vbf_udoc_com_sync(vbobj o);
void vbf_udoc_com_refocus(vbobj o);
void vbf_udoc_com_modeless(vbobj o, int on);
void vbf_udoc_com_loaded(vbobj o);
void vbf_udoc_com_extent(vbobj o, int *cx, int *cy);
int vbf_udoc_com_menus(vbobj o, int top, void *ctx, vbf_menu_add_fn add);
void vbf_udoc_com_menu_popup(vbobj o, int id);
void vbf_udoc_com_menu_cmd(vbobj o, int id);

static const IID UD_IID_IWebBrowserApp = { 0x0002DF05, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const IID UD_IID_IWebBrowser2 = { 0xD30C1661, 0xCDAF, 0x11D0, { 0x8A, 0x3E, 0x00, 0xC0, 0x4F, 0xC9, 0xE2, 0x6E } };

/* ---------------------------------------------------------------- the log */
#include <stdarg.h>
static void T(const char *fmt, ...)
{
    static int checked; static char file[MAX_PATH + 32];
    if (!checked) {
        checked = 1;
        const char *e = getenv("VBRT_UDOC_LOG");
        if (e && *e) snprintf(file, sizeof file, "%s", e);
        else {
            HMODULE hm = 0; char p[MAX_PATH];
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   (LPCSTR)(void *)&T, &hm) && GetModuleFileNameA(hm, p, MAX_PATH)) {
                char *sl = strrchr(p, '\\');
                if (sl) { strcpy(sl + 1, "udoc-trace.txt"); if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) snprintf(file, sizeof file, "%s", p); }
            }
        }
    }
    if (!*file) return;
    FILE *o = fopen(file, "a");
    if (!o) return;
    va_list a; va_start(a, fmt);
    fputs("udoc: ", o); vfprintf(o, fmt, a); fputc('\n', o);
    va_end(a);
    fclose(o);
}
void vb_udocsrv_log(const char *s) { T("%s", s); }   /* (comserver.c: DllCanUnloadNow) */
static const char *iid_name(REFIID r, char *buf, int n)
{
    WCHAR g[64];
    StringFromGUID2(r, g, 64);
    WideCharToMultiByte(CP_UTF8, 0, g, -1, buf, n, 0, 0);
    return buf;
}

/* ---------------------------------------------------------------- the object */
typedef struct udoc {
    const IOleObjectVtbl *oo;
    const IOleDocumentVtbl *od;
    const IOleDocumentViewVtbl *dv;
    const IOleInPlaceObjectVtbl *ipo;
    const IOleInPlaceActiveObjectVtbl *ipao;
    const IPersistStorageVtbl *pst;
    const IPersistFileVtbl *pf;
    const IPersistStreamInitVtbl *psi;
    const IPersistMonikerVtbl *pm;
    const IOleCommandTargetVtbl *ct;
    IUnknown *outer;                            /* the wrapper: the identity (not counted: it has us) */
    vbobj obj;
    const vb_comsrv_class *cls;
    IOleClientSite *site;
    IOleInPlaceSite *ips;
    IOleInPlaceFrame *frame;
    IOleInPlaceUIWindow *uiw;
    IOleAdviseHolder *oah;
    HWND hwnd, parent;
    RECT rect; int has_rect;
    SIZEL ext;
    int loaded, inplace, uiactive, shown, closing;
    char path[MAX_PATH * 3];
    HMENU hmenu; HOLEMENU holemenu;             /* the shared menu with IE's (Phase 56b) */
    struct { HMENU h; int id; } pops[64];       /* its menus with items: their numbers (udoc.inc) */
    int npops;
    WNDPROC oldproc;                            /* the document's window, subclassed for its menus' messages */
    struct udoc *next;
} udoc;
static udoc *udocs;
#define UD_OF(p, f) ((udoc *)((char *)(p) - offsetof(udoc, f)))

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
static void clsid_of(udoc *x, CLSID *c) { if (!x->cls || !guid_of(x->cls->clsid, c)) memset(c, 0, sizeof *c); }
static HRESULT err_out(void)
{
    if (!vb_errpend) return S_OK;
    vb_err_clear_pending();
    return E_FAIL;
}
static void to_utf8(LPCOLESTR w, char *out, int n) { out[0] = 0; if (w) WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, 0, 0); }

/* ---------------------------------------------------------------- what the document asks of IE (udoc.inc) */
typedef HRESULT (WINAPI *hl_nav_fn)(LPCWSTR, LPCWSTR, LPCWSTR, IUnknown *, IBindCtx *, IBindStatusCallback *, DWORD, DWORD);
typedef HRESULT (WINAPI *hl_go_fn)(IUnknown *);
static FARPROC urlmon_fn(const char *name)
{
    static HMODULE h;
    if (!h) h = LoadLibraryA("urlmon.dll");
    return h ? GetProcAddress(h, name) : 0;
}
static int cb_navigate(void *site, const char *target, const char *location)
{
    udoc *x = (udoc *)site;
    hl_nav_fn nav = (hl_nav_fn)(void *)urlmon_fn("HlinkSimpleNavigateToString");
    if (!nav) return 691;
    /* (on the heap: a frame over a page has a stack probe, which tcc does not link - Phase 61) */
    WCHAR *t = (WCHAR *)calloc(2048 + 1024, sizeof(WCHAR)), *l = t ? t + 2048 : 0;
    if (!t) return 691;
    MultiByteToWideChar(CP_UTF8, 0, target, -1, t, 2048);
    MultiByteToWideChar(CP_UTF8, 0, location ? location : "", -1, l, 1024);
    HRESULT hr = nav(t, *l ? l : 0, 0, x->outer, 0, 0, 0, 0);
    free(t);
    T("NavigateTo %s: %08lx", target, (unsigned long)hr);
    return FAILED(hr) ? 691 : 0;
}
static int cb_go(void *site, int dir)
{
    udoc *x = (udoc *)site;
    hl_go_fn go = (hl_go_fn)(void *)urlmon_fn(dir < 0 ? "HlinkGoBack" : "HlinkGoForward");
    if (!go) return 691;
    HRESULT hr = go(x->outer);
    T("%s: %08lx", dir < 0 ? "GoBack" : "GoForward", (unsigned long)hr);
    return FAILED(hr) ? 691 : 0;
}
static int cb_parent(void *site, vbvar *out)
{
    udoc *x = (udoc *)site;
    if (!x->site) return 0;
    IServiceProvider *sp = 0;
    IDispatch *wb = 0;
    int ok = 0, hassp = 0;
    if (SUCCEEDED(IOleClientSite_QueryInterface(x->site, &IID_IServiceProvider, (void **)&sp)) && sp) {
        hassp = 1;
        if (SUCCEEDED(IServiceProvider_QueryService(sp, &UD_IID_IWebBrowserApp, &UD_IID_IWebBrowser2, (void **)&wb)) && wb) {
            VARIANT v; VariantInit(&v); v.vt = VT_DISPATCH; v.pdispVal = wb;
            *out = vb_com_from_variant(&v);
            VariantClear(&v);
            ok = 1;
        }
        if (!ok) {                              /* (the container's dispatch: Office Binder's Section, VB6's Parent
                                                   there - VB-TESTS/DEV-56/b bd, Phase 56b) */
            static const GUID SID_ContainerDispatch =
                { 0xb722be00, 0x4e68, 0x101b, { 0xa2, 0xbc, 0x00, 0xaa, 0x00, 0x40, 0x47, 0x70 } };
            if (SUCCEEDED(IServiceProvider_QueryService(sp, &SID_ContainerDispatch, &IID_IDispatch, (void **)&wb)) && wb) {
                VARIANT v; VariantInit(&v); v.vt = VT_DISPATCH; v.pdispVal = wb;
                *out = vb_com_from_variant(&v);
                VariantClear(&v);
                ok = 3;
            }
        }
        IServiceProvider_Release(sp);
    }
    if (!ok && x->site) {                       /* (another container: its client site itself) */
        IDispatch *d = 0;
        if (SUCCEEDED(IOleClientSite_QueryInterface(x->site, &IID_IDispatch, (void **)&d)) && d) {
            VARIANT v; VariantInit(&v); v.vt = VT_DISPATCH; v.pdispVal = d;
            *out = vb_com_from_variant(&v);
            VariantClear(&v);
            ok = 1;
        }
    }
    if (!ok && x->site) {                       /* (else the container of the site) */
        IOleContainer *c = 0;
        IDispatch *d = 0;
        if (SUCCEEDED(IOleClientSite_GetContainer(x->site, &c)) && c) {
            if (SUCCEEDED(IOleContainer_QueryInterface(c, &IID_IDispatch, (void **)&d)) && d) {
                VARIANT v; VariantInit(&v); v.vt = VT_DISPATCH; v.pdispVal = d;
                *out = vb_com_from_variant(&v);
                VariantClear(&v);
                ok = 2;
            }
            IOleContainer_Release(c);
        }
    }
    T("Parent: %d (service provider %d)", ok, hassp);
    return ok != 0;
}
/* the container is Internet Explorer (its WebBrowser a service of the site) */
static int in_ie(udoc *x)
{
    IServiceProvider *sp = 0;
    IUnknown *wb = 0;
    int r = 0;
    if (x->site && SUCCEEDED(IOleClientSite_QueryInterface(x->site, &IID_IServiceProvider, (void **)&sp)) && sp) {
        if (SUCCEEDED(IServiceProvider_QueryService(sp, &UD_IID_IWebBrowserApp, &IID_IUnknown, (void **)&wb)) && wb) {
            IUnknown_Release(wb);
            r = 1;
        }
        IServiceProvider_Release(sp);
    }
    return r;
}
static int cb_has_focus(void *site)
{
    udoc *x = (udoc *)site;
    HWND f = GetFocus();
    return x->hwnd && f && (f == x->hwnd || IsChild(x->hwnd, f));
}
static void cb_close_root(void *site)
{
    udoc *x = (udoc *)site;
    HWND r = x->hwnd ? GetAncestor(x->hwnd, GA_ROOT) : 0;
    T("Alt+F4: %p", (void *)r);
    if (r && r != x->hwnd) PostMessageW(r, WM_SYSCOMMAND, SC_CLOSE, 0);
}
static const vbf_udoc_cb CALLBACKS = { cb_navigate, cb_go, cb_parent, cb_has_focus, 0, cb_close_root };
/* an ActiveX Document EXE: IE is another process, whose windows (its "save changes?") take the focus without a change
   that Qt sees in this one; the focus of the attached input queue is watched (udoc.inc) - Phase 56b */
/* (the EXE: the focus out of the document counts only when a dialog has it - IE's "save changes?"; while IE goes to
   another page its own window has the focus a moment before it lets the document go, and VB6's EXE gives its
   ExitFocus only then: DEV-56/b le32 resf1. -1: no change) */
static int cb_has_focus_exe(void *site)
{
    udoc *x = (udoc *)site;
    HWND f = GetFocus();
    if (x->hwnd && f && (f == x->hwnd || IsChild(x->hwnd, f))) return 1;
    if (!f) {                                   /* (IE's process has it: the window of its foreground thread) */
        GUITHREADINFO gi;
        memset(&gi, 0, sizeof gi);
        gi.cbSize = sizeof gi;
        if (GetGUIThreadInfo(0, &gi)) f = gi.hwndFocus ? gi.hwndFocus : gi.hwndActive;
    }
    HWND r = f ? GetAncestor(f, GA_ROOT) : 0;
    char cls[16] = "";
    if (r) GetClassNameA(r, cls, sizeof cls);
    return strcmp(cls, "#32770") == 0 ? 0 : -1;
}
static const vbf_udoc_cb CALLBACKS_EXE = { cb_navigate, cb_go, cb_parent, cb_has_focus_exe, 1, cb_close_root };
static int in_exe(void)
{
    HMODULE hm = 0;
    return GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              (LPCSTR)(void *)&in_exe, &hm) && hm == GetModuleHandleA(0);
}

/* ---------------------------------------------------------------- the menus (Phase 56b)
 * VB6's document in IE 11 (VB-TESTS/DEV-56/b p3, shots p56b-n1..7): IE's InsertMenus gives File, Go to, Favorites (and
 * its Help after the shared groups); the document's top-level menus of NegotiatePosition 1 Left go into the group
 * Edit (after File), 2 Middle into Object (before Go to), 3 Right into Help (after Favorites): "File Left Middle Go to
 * Favorites Right Help Help". None: not there; no such menu: SetMenu is not called (IE keeps its own bar). Their
 * messages come to the document's window (OleCreateMenuDescriptor): WM_INITMENUPOPUP (the Click of a menu that
 * drops; its items made again then, as its code may have changed them), WM_COMMAND (an item's Click). */
#define UD_MENU_FIRST 0x5600
#define UD_MENU_LAST 0x7FF0
typedef struct mbuild { udoc *x; HMENU stack[16]; int n[4]; LONG *w; } mbuild;
static void mb_add(void *ctx, int level, int kind, const char *text, int id, int enabled, int checked, int group)
{
    mbuild *b = (mbuild *)ctx;
    if (kind == 2 || level < 0 || level > 14) return;
    WCHAR w[512];
    MultiByteToWideChar(CP_UTF8, 0, text ? text : "", -1, w, 512);
    UINT f = (kind == 3 ? MF_SEPARATOR : MF_STRING) | (enabled ? 0 : MF_GRAYED) | (checked ? MF_CHECKED : 0);
    UINT_PTR item = (UINT_PTR)id;
    HMENU pop = 0;
    if (kind == 1) {
        pop = CreatePopupMenu();
        f |= MF_POPUP; item = (UINT_PTR)pop;
        udoc *x = b->x;
        if (x->npops < 64) { x->pops[x->npops].h = pop; x->pops[x->npops].id = id; x->npops++; }
        b->stack[level + 1] = pop;
    }
    if (level == 0 && group >= 1 && group <= 3) {   /* into the shared menu, at its group's place */
        LONG *cw = b->w;                            /* (the container's widths: File 0, Container 2, Window 4) */
        UINT at = (UINT)(cw[0] + b->n[1] + (group >= 2 ? cw[2] + b->n[2] : 0) + (group >= 3 ? cw[4] + b->n[3] : 0));
        InsertMenuW(b->stack[0], at, f | MF_BYPOSITION, item, kind == 3 ? 0 : w);
        b->n[group]++;
    } else if (b->stack[level]) AppendMenuW(b->stack[level], f, item, kind == 3 ? 0 : w);
}
static udoc *ud_of_hwnd(HWND h)
{
    for (udoc *x = udocs; x; x = x->next) if (x->hwnd == h && x->oldproc) return x;
    return 0;
}
static LRESULT CALLBACK menu_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    udoc *x = ud_of_hwnd(h);
    WNDPROC old = x ? x->oldproc : 0;
    if (x && m == WM_INITMENUPOPUP && !HIWORD(lp)) {
        HMENU pop = (HMENU)wp;
        for (int i = x->npops - 1; i >= 0; i--) {
            if (x->pops[i].h != pop) continue;
            int id = x->pops[i].id;
            T("menu %d drops", id);
            vbf_udoc_com_menu_popup(x->obj, id);    /* its Click */
            vb_err_clear_pending();
            while (GetMenuItemCount(pop) > 0) DeleteMenu(pop, 0, MF_BYPOSITION);
            int k = 0;                              /* (the menus inside it went with its items) */
            for (int j = 0; j < x->npops; j++) if (IsMenu(x->pops[j].h)) x->pops[k++] = x->pops[j];
            x->npops = k;
            mbuild b; memset(&b, 0, sizeof b);
            b.x = x; b.stack[1] = pop;
            vbf_udoc_com_menus(x->obj, id, &b, mb_add);
            return 0;
        }
    }
    if (x && m == WM_COMMAND && !HIWORD(wp) && !lp && LOWORD(wp) >= UD_MENU_FIRST && LOWORD(wp) <= UD_MENU_LAST) {
        T("menu item %d", (int)LOWORD(wp));
        vbf_udoc_com_menu_cmd(x->obj, (int)LOWORD(wp));
        vb_err_clear_pending();
        return 0;
    }
    return old ? CallWindowProcW(old, h, m, wp, lp) : DefWindowProcW(h, m, wp, lp);
}
static void menus_in(udoc *x)
{
    if (!x->frame || x->hmenu || !x->hwnd) return;
    HMENU hm = CreateMenu();
    OLEMENUGROUPWIDTHS w; memset(&w, 0, sizeof w);
    HRESULT hr = IOleInPlaceFrame_InsertMenus(x->frame, hm, &w);
    if (FAILED(hr)) { T("InsertMenus: %08lx", (unsigned long)hr); DestroyMenu(hm); return; }
    mbuild b; memset(&b, 0, sizeof b);
    b.x = x; b.stack[0] = hm; b.w = w.width;
    x->npops = 0;
    int n = vbf_udoc_com_menus(x->obj, 0, &b, mb_add);
    vb_err_clear_pending();
    T("menus: IE %ld %ld %ld, the document's %d %d %d", (long)w.width[0], (long)w.width[2], (long)w.width[4], b.n[1], b.n[2], b.n[3]);
    if (!n) { IOleInPlaceFrame_RemoveMenus(x->frame, hm); DestroyMenu(hm); x->npops = 0; return; }
    w.width[1] = b.n[1]; w.width[3] = b.n[2]; w.width[5] = b.n[3];
    x->holemenu = OleCreateMenuDescriptor(hm, &w);
    x->hmenu = hm;
    if (!x->oldproc) x->oldproc = (WNDPROC)SetWindowLongPtrW(x->hwnd, GWLP_WNDPROC, (LONG_PTR)menu_proc);
    hr = IOleInPlaceFrame_SetMenu(x->frame, hm, x->holemenu, x->hwnd);
    T("SetMenu: %08lx", (unsigned long)hr);
}
static void menus_out(udoc *x)
{
    if (!x->hmenu) return;
    if (x->frame) {
        IOleInPlaceFrame_SetMenu(x->frame, 0, 0, 0);
        IOleInPlaceFrame_RemoveMenus(x->frame, x->hmenu);
    }
    if (x->holemenu) OleDestroyMenuDescriptor(x->holemenu);
    DestroyMenu(x->hmenu);                      /* (the document's menus with it) */
    x->hmenu = 0; x->holemenu = 0; x->npops = 0;
    if (x->oldproc && x->hwnd && IsWindow(x->hwnd) && (WNDPROC)GetWindowLongPtrW(x->hwnd, GWLP_WNDPROC) == menu_proc)
        SetWindowLongPtrW(x->hwnd, GWLP_WNDPROC, (LONG_PTR)x->oldproc);
    x->oldproc = 0;
}

/* ---------------------------------------------------------------- in place */
static void inplace_activate(udoc *x)
{
    if (x->inplace || !x->ips) return;
    if (IOleInPlaceSite_CanInPlaceActivate(x->ips) != S_OK) { T("CanInPlaceActivate: no"); return; }
    IOleInPlaceSite_OnInPlaceActivate(x->ips);
    HWND parent = 0;
    IOleInPlaceSite_GetWindow(x->ips, &parent);
    IOleInPlaceFrame *fr = 0; IOleInPlaceUIWindow *uw = 0;
    RECT pos = { 0, 0, 0, 0 }, clip = { 0, 0, 0, 0 };
    OLEINPLACEFRAMEINFO fi; memset(&fi, 0, sizeof fi); fi.cb = sizeof fi;
    if (SUCCEEDED(IOleInPlaceSite_GetWindowContext(x->ips, &fr, &uw, &pos, &clip, &fi))) {
        if (x->frame) IOleInPlaceFrame_Release(x->frame);
        if (x->uiw) IOleInPlaceUIWindow_Release(x->uiw);
        x->frame = fr; x->uiw = uw;
    }
    if (!x->has_rect) { x->rect = pos; x->has_rect = 1; }
    x->parent = parent;
    x->hwnd = (HWND)vbf_udoc_com_window(x->obj, parent, x->rect.left, x->rect.top, x->rect.right - x->rect.left,
                                        x->rect.bottom - x->rect.top);
    x->inplace = 1;
    T("in place %ld,%ld %ldx%ld in %p: %p", (long)x->rect.left, (long)x->rect.top, (long)(x->rect.right - x->rect.left),
      (long)(x->rect.bottom - x->rect.top), (void *)parent, (void *)x->hwnd);
}
static void ui_activate(udoc *x)
{
    inplace_activate(x);
    if (x->uiactive || !x->inplace) return;
    x->uiactive = 1;
    IOleInPlaceSite_OnUIActivate(x->ips);
    if (x->frame) IOleInPlaceFrame_SetActiveObject(x->frame, (IOleInPlaceActiveObject *)&x->ipao, L"");
    if (x->uiw) IOleInPlaceUIWindow_SetActiveObject(x->uiw, (IOleInPlaceActiveObject *)&x->ipao, L"");
    if (x->frame) IOleInPlaceFrame_SetBorderSpace(x->frame, 0);
    menus_in(x);                                /* (its menus into IE's bar, Phase 56b) */
}
static void ui_deactivate(udoc *x)
{
    if (!x->uiactive) return;
    x->uiactive = 0;
    menus_out(x);
    if (x->frame) IOleInPlaceFrame_SetActiveObject(x->frame, 0, 0);
    if (x->uiw) IOleInPlaceUIWindow_SetActiveObject(x->uiw, 0, 0);
    if (x->ips) IOleInPlaceSite_OnUIDeactivate(x->ips, FALSE);
}
static void show(udoc *x, int on)
{
    if (on) {
        inplace_activate(x);
        if (!x->shown && x->inplace) {
            x->shown = 1;
            if (x->hwnd) SetFocus(x->hwnd);     /* (the document takes the focus of Windows, as VB6's in IE) */
            vbf_udoc_com_show(x->obj, 1);
        }
    } else if (x->shown) { x->shown = 0; vbf_udoc_com_show(x->obj, 0); }
    vb_err_clear_pending();
}
static void inplace_deactivate(udoc *x)
{
    show(x, 0);
    ui_deactivate(x);
    if (!x->inplace) return;
    x->inplace = 0;
    if (x->ips) IOleInPlaceSite_OnInPlaceDeactivate(x->ips);
    if (x->frame) { IOleInPlaceFrame_Release(x->frame); x->frame = 0; }
    if (x->uiw) { IOleInPlaceUIWindow_Release(x->uiw); x->uiw = 0; }
}
/* "Do you want to save changes?": 0 go on, 1 Cancel */
static int prompt_save(udoc *x)
{
    if (!vbf_udoc_com_dirty(x->obj)) return 0;
    vb_i32 r = vbf_udoc_com_ask(x->obj);
    T("save? %ld", (long)r);
    if (r == 2) return 1;
    if (r == 6) { vb_i32 e = vbf_udoc_com_save_file(x->obj, x->path); T("saved %s: %ld", x->path, (long)e); }
    else vbf_udoc_com_clean(x->obj);
    vb_err_clear_pending();
    return 0;
}

/* ---------------------------------------------------------------- IUnknown of each interface: the wrapper's */
#define UNK(I, f) \
    static HRESULT STDMETHODCALLTYPE f##_qi(I *This, REFIID r, void **pv) { return IUnknown_QueryInterface(UD_OF(This, f)->outer, r, pv); } \
    static ULONG STDMETHODCALLTYPE f##_addref(I *This) { return IUnknown_AddRef(UD_OF(This, f)->outer); } \
    static ULONG STDMETHODCALLTYPE f##_release(I *This) { return IUnknown_Release(UD_OF(This, f)->outer); }
UNK(IOleObject, oo)
UNK(IOleDocument, od)
UNK(IOleDocumentView, dv)
UNK(IOleInPlaceObject, ipo)
UNK(IOleInPlaceActiveObject, ipao)
UNK(IPersistStorage, pst)
UNK(IPersistFile, pf)
UNK(IPersistStreamInit, psi)
UNK(IPersistMoniker, pm)
UNK(IOleCommandTarget, ct)

/* ---------------------------------------------------------------- IOleObject */
static HRESULT STDMETHODCALLTYPE oo_SetClientSite(IOleObject *This, IOleClientSite *s)
{
    udoc *x = UD_OF(This, oo);
    T("SetClientSite %p", (void *)s);
    if (s) IOleClientSite_AddRef(s);
    if (x->site) IOleClientSite_Release(x->site);
    x->site = s;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_GetClientSite(IOleObject *This, IOleClientSite **s)
{
    udoc *x = UD_OF(This, oo);
    if (!s) return E_POINTER;
    *s = x->site;
    if (x->site) IOleClientSite_AddRef(x->site);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_SetHostNames(IOleObject *This, LPCOLESTR a, LPCOLESTR b) { (void)This; (void)a; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_Close(IOleObject *This, DWORD save)
{
    udoc *x = UD_OF(This, oo);
    T("Close %lu", (unsigned long)save);
    if (save == OLECLOSE_PROMPTSAVE && prompt_save(x)) return OLE_E_PROMPTSAVECANCELLED;
    if (save == OLECLOSE_SAVEIFDIRTY && vbf_udoc_com_dirty(x->obj)) vbf_udoc_com_save_file(x->obj, x->path);
    if (x->shown) { x->shown = 0; vbf_udoc_com_show(x->obj, -1); vb_err_clear_pending(); }   /* (Office Binder) */
    inplace_deactivate(x);
    if (x->ips) { IOleInPlaceSite_Release(x->ips); x->ips = 0; }
    vb_err_clear_pending();
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_SetMoniker(IOleObject *This, DWORD w, IMoniker *m) { (void)This; (void)w; (void)m; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_GetMoniker(IOleObject *This, DWORD a, DWORD w, IMoniker **m) { (void)This; (void)a; (void)w; if (m) *m = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_InitFromData(IOleObject *This, IDataObject *d, BOOL c, DWORD r) { (void)This; (void)d; (void)c; (void)r; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_GetClipboardData(IOleObject *This, DWORD r, IDataObject **d) { (void)This; (void)r; if (d) *d = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_DoVerb(IOleObject *This, LONG verb, LPMSG msg, IOleClientSite *as, LONG li, HWND parent, LPCRECT rect)
{
    (void)msg; (void)li; (void)parent;
    udoc *x = UD_OF(This, oo);
    T("DoVerb %ld", (long)verb);
    if (verb == OLEIVERB_HIDE) { show(x, 0); return S_OK; }
    if (verb != OLEIVERB_SHOW && verb != OLEIVERB_OPEN && verb != OLEIVERB_PRIMARY && verb != OLEIVERB_INPLACEACTIVATE &&
        verb != OLEIVERB_UIACTIVATE) return OLEOBJ_S_INVALIDVERB;
    IOleClientSite *s = as ? as : x->site;
    if (!s) return E_UNEXPECTED;
    IOleDocumentSite *ds = 0;
    if (SUCCEEDED(IOleClientSite_QueryInterface(s, &IID_IOleDocumentSite, (void **)&ds)) && ds) {
        HRESULT hr = IOleDocumentSite_ActivateMe(ds, 0);   /* the container makes the view (CreateView) */
        IOleDocumentSite_Release(ds);
        T("ActivateMe: %08lx", (unsigned long)hr);
        return hr;
    }
    /* a container of OLE that has no document site: in place, as a control */
    if (!x->ips && (FAILED(IOleClientSite_QueryInterface(s, &IID_IOleInPlaceSite, (void **)&x->ips)) || !x->ips)) { x->ips = 0; return E_NOTIMPL; }
    if (rect) { x->rect = *rect; x->has_rect = 1; }
    ui_activate(x);
    show(x, 1);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_EnumVerbs(IOleObject *This, IEnumOLEVERB **e) { (void)This; if (e) *e = 0; return OLE_S_USEREG; }
static HRESULT STDMETHODCALLTYPE oo_Update(IOleObject *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_IsUpToDate(IOleObject *This) { (void)This; T("IsUpToDate"); return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_GetUserClassID(IOleObject *This, CLSID *c) { if (!c) return E_POINTER; clsid_of(UD_OF(This, oo), c); return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_GetUserType(IOleObject *This, DWORD form, LPOLESTR *s) { (void)This; (void)form; if (s) *s = 0; return OLE_S_USEREG; }
static HRESULT STDMETHODCALLTYPE oo_SetExtent(IOleObject *This, DWORD aspect, SIZEL *s)
{
    (void)aspect;
    if (!s) return E_POINTER;
    T("SetExtent %ldx%ld", (long)s->cx, (long)s->cy);
    UD_OF(This, oo)->ext = *s;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_GetExtent(IOleObject *This, DWORD aspect, SIZEL *s)
{
    udoc *x = UD_OF(This, oo);
    if (!s) return E_POINTER;
    if (!x->ext.cx && !x->ext.cy) {             /* (none set: the document's own, as its _ExtentX / _ExtentY) */
        int cx = 0, cy = 0;
        vbf_udoc_com_extent(x->obj, &cx, &cy);
        s->cx = cx; s->cy = cy;
    } else *s = x->ext;
    T("GetExtent %lu: %ldx%ld", (unsigned long)aspect, (long)s->cx, (long)s->cy);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_Advise(IOleObject *This, IAdviseSink *s, DWORD *c)
{
    udoc *x = UD_OF(This, oo);
    T("Advise %p", (void *)s);
    if (!x->oah && FAILED(CreateOleAdviseHolder(&x->oah))) return E_OUTOFMEMORY;
    return IOleAdviseHolder_Advise(x->oah, s, c);
}
static HRESULT STDMETHODCALLTYPE oo_Unadvise(IOleObject *This, DWORD c)
{
    udoc *x = UD_OF(This, oo);
    return x->oah ? IOleAdviseHolder_Unadvise(x->oah, c) : OLE_E_NOCONNECTION;
}
static HRESULT STDMETHODCALLTYPE oo_EnumAdvise(IOleObject *This, IEnumSTATDATA **e)
{
    udoc *x = UD_OF(This, oo);
    if (e) *e = 0;
    return x->oah ? IOleAdviseHolder_EnumAdvise(x->oah, e) : E_FAIL;
}
static HRESULT STDMETHODCALLTYPE oo_GetMiscStatus(IOleObject *This, DWORD aspect, DWORD *st)
{
    (void)This; (void)aspect;
    if (!st) return E_POINTER;
    *st = 131473;                               /* (the registry's MiscStatus\1, as VB6 registers it) */
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_SetColorScheme(IOleObject *This, LOGPALETTE *p) { (void)This; (void)p; return E_NOTIMPL; }
static const IOleObjectVtbl oo_vtbl = {
    oo_qi, oo_addref, oo_release, oo_SetClientSite, oo_GetClientSite, oo_SetHostNames, oo_Close, oo_SetMoniker,
    oo_GetMoniker, oo_InitFromData, oo_GetClipboardData, oo_DoVerb, oo_EnumVerbs, oo_Update, oo_IsUpToDate,
    oo_GetUserClassID, oo_GetUserType, oo_SetExtent, oo_GetExtent, oo_Advise, oo_Unadvise, oo_EnumAdvise,
    oo_GetMiscStatus, oo_SetColorScheme };

/* ---------------------------------------------------------------- IOleDocument */
static HRESULT STDMETHODCALLTYPE od_CreateView(IOleDocument *This, IOleInPlaceSite *ips, IStream *stm, DWORD r, IOleDocumentView **v)
{
    (void)stm; (void)r;
    udoc *x = UD_OF(This, od);
    T("CreateView %p", (void *)ips);
    if (!v) return E_POINTER;
    if (ips) {
        IOleInPlaceSite_AddRef(ips);
        if (x->ips) IOleInPlaceSite_Release(x->ips);
        x->ips = ips;
    }
    *v = (IOleDocumentView *)&x->dv;
    IUnknown_AddRef(x->outer);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE od_GetDocMiscStatus(IOleDocument *This, DWORD *st) { (void)This; if (!st) return E_POINTER; *st = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE od_EnumViews(IOleDocument *This, IEnumOleDocumentViews **e, IOleDocumentView **v)
{
    udoc *x = UD_OF(This, od);
    if (e) *e = 0;
    if (!v) return E_POINTER;
    *v = (IOleDocumentView *)&x->dv;
    IUnknown_AddRef(x->outer);
    return S_OK;
}
static const IOleDocumentVtbl od_vtbl = { od_qi, od_addref, od_release, od_CreateView, od_GetDocMiscStatus, od_EnumViews };

/* ---------------------------------------------------------------- IOleDocumentView */
static HRESULT STDMETHODCALLTYPE dv_SetInPlaceSite(IOleDocumentView *This, IOleInPlaceSite *ips)
{
    udoc *x = UD_OF(This, dv);
    T("SetInPlaceSite %p", (void *)ips);
    if (!ips) { inplace_deactivate(x); if (x->ips) { IOleInPlaceSite_Release(x->ips); x->ips = 0; } return S_OK; }
    IOleInPlaceSite_AddRef(ips);
    if (x->ips) IOleInPlaceSite_Release(x->ips);
    x->ips = ips;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE dv_GetInPlaceSite(IOleDocumentView *This, IOleInPlaceSite **ips)
{
    udoc *x = UD_OF(This, dv);
    if (!ips) return E_POINTER;
    *ips = x->ips;
    if (x->ips) IOleInPlaceSite_AddRef(x->ips);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE dv_GetDocument(IOleDocumentView *This, IUnknown **u)
{
    udoc *x = UD_OF(This, dv);
    if (!u) return E_POINTER;
    *u = x->outer;
    IUnknown_AddRef(x->outer);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE dv_SetRect(IOleDocumentView *This, LPRECT r)
{
    udoc *x = UD_OF(This, dv);
    if (!r) return E_POINTER;
    T("SetRect %ld,%ld %ldx%ld", (long)r->left, (long)r->top, (long)(r->right - r->left), (long)(r->bottom - r->top));
    x->rect = *r; x->has_rect = 1;
    if (x->inplace) vbf_udoc_com_window(x->obj, x->parent, r->left, r->top, r->right - r->left, r->bottom - r->top);
    vb_err_clear_pending();
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE dv_GetRect(IOleDocumentView *This, LPRECT r)
{
    udoc *x = UD_OF(This, dv);
    if (!r) return E_POINTER;
    *r = x->rect;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE dv_SetRectComplex(IOleDocumentView *This, LPRECT v, LPRECT h, LPRECT vs, LPRECT sb)
{
    (void)h; (void)vs; (void)sb;
    return v ? dv_SetRect(This, v) : E_POINTER;
}
static HRESULT STDMETHODCALLTYPE dv_Show(IOleDocumentView *This, BOOL on)
{
    udoc *x = UD_OF(This, dv);
    T("Show %d", (int)on);
    show(x, on);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE dv_UIActivate(IOleDocumentView *This, BOOL on)
{
    udoc *x = UD_OF(This, dv);
    T("UIActivate %d", (int)on);
    /* (Office Binder makes the view active without IOleDocumentView::Show: the view shows itself - Phase 56b) */
    if (on) { ui_activate(x); show(x, 1); } else ui_deactivate(x);
    vb_err_clear_pending();
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE dv_Open(IOleDocumentView *This) { (void)This; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE dv_CloseView(IOleDocumentView *This, DWORD r)
{
    (void)r;
    udoc *x = UD_OF(This, dv);
    T("CloseView");
    /* (Office Binder closes the view still shown: VB6's document leaves the frame (its menus out, the container sizes
       it again: Resize) and stays shown until IOleObject::Close - LostFocus, ExitFocus, Hide; VB-TESTS/DEV-56/b bd,
       Phase 56b) */
    if (x->shown && x->site) { ui_deactivate(x); return S_OK; }
    inplace_deactivate(x);
    if (x->ips) { IOleInPlaceSite_Release(x->ips); x->ips = 0; }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE dv_SaveViewState(IOleDocumentView *This, LPSTREAM s) { (void)This; (void)s; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE dv_ApplyViewState(IOleDocumentView *This, LPSTREAM s) { (void)This; (void)s; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE dv_Clone(IOleDocumentView *This, IOleInPlaceSite *s, IOleDocumentView **v) { (void)This; (void)s; if (v) *v = 0; return E_NOTIMPL; }
static const IOleDocumentViewVtbl dv_vtbl = {
    dv_qi, dv_addref, dv_release, dv_SetInPlaceSite, dv_GetInPlaceSite, dv_GetDocument, dv_SetRect, dv_GetRect,
    dv_SetRectComplex, dv_Show, dv_UIActivate, dv_Open, dv_CloseView, dv_SaveViewState, dv_ApplyViewState, dv_Clone };

/* ---------------------------------------------------------------- IOleInPlaceObject, IOleInPlaceActiveObject */
static HRESULT STDMETHODCALLTYPE ipo_GetWindow(IOleInPlaceObject *This, HWND *h)
{
    udoc *x = UD_OF(This, ipo);
    if (!h) return E_POINTER;
    *h = x->hwnd;
    return x->hwnd ? S_OK : E_FAIL;
}
static HRESULT STDMETHODCALLTYPE ipo_ContextSensitiveHelp(IOleInPlaceObject *This, BOOL b) { (void)This; (void)b; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ipo_InPlaceDeactivate(IOleInPlaceObject *This) { T("InPlaceDeactivate"); inplace_deactivate(UD_OF(This, ipo)); return S_OK; }
static HRESULT STDMETHODCALLTYPE ipo_UIDeactivate(IOleInPlaceObject *This) { T("UIDeactivate"); ui_deactivate(UD_OF(This, ipo)); return S_OK; }
static HRESULT STDMETHODCALLTYPE ipo_SetObjectRects(IOleInPlaceObject *This, LPCRECT pos, LPCRECT clip)
{
    (void)clip;
    udoc *x = UD_OF(This, ipo);
    if (!pos) return E_POINTER;
    RECT r = *pos;
    return dv_SetRect((IOleDocumentView *)&x->dv, &r);
}
static HRESULT STDMETHODCALLTYPE ipo_ReactivateAndUndo(IOleInPlaceObject *This) { (void)This; return E_NOTIMPL; }
static const IOleInPlaceObjectVtbl ipo_vtbl = { ipo_qi, ipo_addref, ipo_release, ipo_GetWindow, ipo_ContextSensitiveHelp,
                                                ipo_InPlaceDeactivate, ipo_UIDeactivate, ipo_SetObjectRects, ipo_ReactivateAndUndo };
static HRESULT STDMETHODCALLTYPE ipao_GetWindow(IOleInPlaceActiveObject *This, HWND *h)
{
    udoc *x = UD_OF(This, ipao);
    if (!h) return E_POINTER;
    *h = x->hwnd;
    return x->hwnd ? S_OK : E_FAIL;
}
static HRESULT STDMETHODCALLTYPE ipao_ContextSensitiveHelp(IOleInPlaceActiveObject *This, BOOL b) { (void)This; (void)b; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ipao_TranslateAccelerator(IOleInPlaceActiveObject *This, LPMSG m) { (void)This; (void)m; return S_FALSE; }
static HRESULT STDMETHODCALLTYPE ipao_OnFrameWindowActivate(IOleInPlaceActiveObject *This, BOOL b) { (void)This; T("OnFrameWindowActivate %d", (int)b); return S_OK; }
static HRESULT STDMETHODCALLTYPE ipao_OnDocWindowActivate(IOleInPlaceActiveObject *This, BOOL b) { (void)This; T("OnDocWindowActivate %d", (int)b); return S_OK; }
static HRESULT STDMETHODCALLTYPE ipao_ResizeBorder(IOleInPlaceActiveObject *This, LPCRECT r, IOleInPlaceUIWindow *w, BOOL f)
{ (void)This; (void)r; (void)w; (void)f; return S_OK; }
static int in_ie(udoc *x);
static HRESULT STDMETHODCALLTYPE ipao_EnableModeless(IOleInPlaceActiveObject *This, BOOL b)
{
    udoc *x = UD_OF(This, ipao);
    T("EnableModeless %d", (int)b);
    if (!in_ie(x)) vbf_udoc_com_modeless(x->obj, b);   /* (Office Binder's dialogs: no focus event, as VB6's) */
    return S_OK;
}
static const IOleInPlaceActiveObjectVtbl ipao_vtbl = {
    ipao_qi, ipao_addref, ipao_release, ipao_GetWindow, ipao_ContextSensitiveHelp, ipao_TranslateAccelerator,
    ipao_OnFrameWindowActivate, ipao_OnDocWindowActivate, ipao_ResizeBorder, ipao_EnableModeless };

/* ---------------------------------------------------------------- loading and saving */
static HRESULT load_init(udoc *x)
{
    if (x->loaded) return E_UNEXPECTED;
    x->loaded = 1;
    vbf_udoc_com_load(x->obj, 0, 0, 0);         /* InitProperties */
    return err_out();
}
static HRESULT STDMETHODCALLTYPE pst_GetClassID(IPersistStorage *This, CLSID *c) { if (!c) return E_POINTER; clsid_of(UD_OF(This, pst), c); return S_OK; }
static HRESULT STDMETHODCALLTYPE pst_IsDirty(IPersistStorage *This) { int d = vbf_udoc_com_dirty(UD_OF(This, pst)->obj); T("IPersistStorage::IsDirty %d", d); return d ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE pst_InitNew(IPersistStorage *This, IStorage *stg) { (void)stg; T("IPersistStorage::InitNew"); return load_init(UD_OF(This, pst)); }
static HRESULT STDMETHODCALLTYPE pst_Load(IPersistStorage *This, IStorage *stg)
{
    udoc *x = UD_OF(This, pst);
    T("IPersistStorage::Load");
    if (!stg) return E_POINTER;
    if (x->loaded) return E_UNEXPECTED;
    x->loaded = 1;
    STATSTG st; memset(&st, 0, sizeof st);
    if (SUCCEEDED(IStorage_Stat(stg, &st, STATFLAG_DEFAULT)) && st.pwcsName) {   /* the file of the storage */
        to_utf8(st.pwcsName, x->path, sizeof x->path);
        CoTaskMemFree(st.pwcsName);
        vbf_udoc_com_path(x->obj, x->path);
    }
    IStream *s = 0;
    if (FAILED(IStorage_OpenStream(stg, L"CONTENTS", 0, STGM_READ | STGM_SHARE_EXCLUSIVE, 0, &s)) || !s) {
        vbf_udoc_com_load(x->obj, 0, 0, 0);
        return err_out();
    }
    STATSTG ss; memset(&ss, 0, sizeof ss);
    IStream_Stat(s, &ss, STATFLAG_NONAME);
    ULONG n = (ULONG)ss.cbSize.QuadPart, got = 0;
    void *d = malloc(n ? n : 1);
    if (d) IStream_Read(s, d, n, &got);
    IStream_Release(s);
    vbf_udoc_com_load(x->obj, d, (int)got, 1);
    free(d);
    if (!vb_errpend) vbf_udoc_com_loaded(x->obj);   /* (its Resize at the design size, as VB6's in Office Binder) */
    return err_out();
}
static HRESULT STDMETHODCALLTYPE pst_Save(IPersistStorage *This, IStorage *stg, BOOL same)
{
    (void)same;
    udoc *x = UD_OF(This, pst);
    vbf_udoc_com_sync(x->obj);                  /* (the focus came back from IE's dialog: EnterFocus first) */
    T("IPersistStorage::Save");
    if (!stg) return E_POINTER;
    void *d = 0; int n = 0;
    if (vbf_udoc_com_save(x->obj, &d, &n)) { free(d); vb_err_clear_pending(); return E_FAIL; }
    IStream *s = 0;
    HRESULT hr = IStorage_CreateStream(stg, L"CONTENTS", STGM_CREATE | STGM_WRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &s);
    if (SUCCEEDED(hr) && s) { ULONG w = 0; hr = IStream_Write(s, d, (ULONG)n, &w); IStream_Release(s); }
    CLSID c; clsid_of(x, &c);
    IStorage_SetClass(stg, &c);
    free(d);
    return hr;
}
static HRESULT STDMETHODCALLTYPE pst_SaveCompleted(IPersistStorage *This, IStorage *stg)
{
    udoc *x = UD_OF(This, pst);
    T("IPersistStorage::SaveCompleted %p", (void *)stg);
    /* (its advise sinks told: Office Binder keeps the section modified until OnSave - "save changes?" at its close
       otherwise, which VB6's does not ask; VB-TESTS/DEV-56/b bd, Phase 56b) */
    if (x->oah) IOleAdviseHolder_SendOnSave(x->oah);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE pst_HandsOffStorage(IPersistStorage *This) { (void)This; T("IPersistStorage::HandsOffStorage"); return S_OK; }
static const IPersistStorageVtbl pst_vtbl = { pst_qi, pst_addref, pst_release, pst_GetClassID, pst_IsDirty, pst_InitNew,
                                              pst_Load, pst_Save, pst_SaveCompleted, pst_HandsOffStorage };

static HRESULT STDMETHODCALLTYPE pf_GetClassID(IPersistFile *This, CLSID *c) { if (!c) return E_POINTER; clsid_of(UD_OF(This, pf), c); return S_OK; }
static HRESULT STDMETHODCALLTYPE pf_IsDirty(IPersistFile *This) { return vbf_udoc_com_dirty(UD_OF(This, pf)->obj) ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE pf_Load(IPersistFile *This, LPCOLESTR name, DWORD mode)
{
    (void)mode;
    udoc *x = UD_OF(This, pf);
    to_utf8(name, x->path, sizeof x->path);
    T("IPersistFile::Load %s", x->path);
    if (x->loaded) return E_UNEXPECTED;
    x->loaded = 1;
    if (vbf_udoc_com_load_file(x->obj, x->path) && !vb_errpend) return STG_E_FILENOTFOUND;
    return err_out();
}
static HRESULT STDMETHODCALLTYPE pf_Save(IPersistFile *This, LPCOLESTR name, BOOL remember)
{
    udoc *x = UD_OF(This, pf);
    vbf_udoc_com_sync(x->obj);                  /* (the focus came back from IE's dialog: EnterFocus first) */
    vbf_udoc_com_refocus(x->obj);
    char p[sizeof x->path];
    to_utf8(name, p, sizeof p);
    T("IPersistFile::Save %s", p);
    vb_i32 e = vbf_udoc_com_save_file(x->obj, *p ? p : x->path);
    if (!e && *p && remember) snprintf(x->path, sizeof x->path, "%s", p);
    vb_err_clear_pending();
    return e ? STG_E_CANTSAVE : S_OK;
}
static HRESULT STDMETHODCALLTYPE pf_SaveCompleted(IPersistFile *This, LPCOLESTR name) { (void)This; (void)name; return S_OK; }
static HRESULT STDMETHODCALLTYPE pf_GetCurFile(IPersistFile *This, LPOLESTR *name)
{
    udoc *x = UD_OF(This, pf);
    if (!name) return E_POINTER;
    int n = MultiByteToWideChar(CP_UTF8, 0, x->path, -1, 0, 0);
    *name = (LPOLESTR)CoTaskMemAlloc(sizeof(WCHAR) * (size_t)(n > 0 ? n : 1));
    if (!*name) return E_OUTOFMEMORY;
    (*name)[0] = 0;
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, x->path, -1, *name, n);
    return *x->path ? S_OK : S_FALSE;
}
static const IPersistFileVtbl pf_vtbl = { pf_qi, pf_addref, pf_release, pf_GetClassID, pf_IsDirty, pf_Load, pf_Save,
                                          pf_SaveCompleted, pf_GetCurFile };

static HRESULT STDMETHODCALLTYPE psi_GetClassID(IPersistStreamInit *This, CLSID *c) { if (!c) return E_POINTER; clsid_of(UD_OF(This, psi), c); return S_OK; }
static HRESULT STDMETHODCALLTYPE psi_IsDirty(IPersistStreamInit *This) { return vbf_udoc_com_dirty(UD_OF(This, psi)->obj) ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE psi_Load(IPersistStreamInit *This, IStream *s)
{
    udoc *x = UD_OF(This, psi);
    T("IPersistStreamInit::Load");
    if (!s) return E_POINTER;
    if (x->loaded) return E_UNEXPECTED;
    x->loaded = 1;
    char *d = 0; ULONG n = 0;
    for (;;) {
        char buf[2048]; ULONG got = 0;          /* (under a page: no stack probe, which tcc does not link) */
        if (FAILED(IStream_Read(s, buf, sizeof buf, &got)) || !got) break;
        char *nd = (char *)realloc(d, n + got);
        if (!nd) break;
        d = nd; memcpy(d + n, buf, got); n += got;
    }
    vbf_udoc_com_load_bytes(x->obj, d, (int)n);
    free(d);
    return err_out();
}
static HRESULT STDMETHODCALLTYPE psi_Save(IPersistStreamInit *This, IStream *s, BOOL clear)
{
    (void)clear;
    udoc *x = UD_OF(This, psi);
    vbf_udoc_com_sync(x->obj);                  /* (the focus came back from IE's dialog: EnterFocus first) */
    if (!s) return E_POINTER;
    void *d = 0; int n = 0;
    if (vbf_udoc_com_save(x->obj, &d, &n)) { free(d); vb_err_clear_pending(); return E_FAIL; }
    ULONG w = 0;
    HRESULT hr = IStream_Write(s, d, (ULONG)n, &w);
    free(d);
    return hr;
}
static HRESULT STDMETHODCALLTYPE psi_GetSizeMax(IPersistStreamInit *This, ULARGE_INTEGER *sz) { (void)This; if (sz) sz->QuadPart = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE psi_InitNew(IPersistStreamInit *This) { T("IPersistStreamInit::InitNew"); return load_init(UD_OF(This, psi)); }
static const IPersistStreamInitVtbl psi_vtbl = { psi_qi, psi_addref, psi_release, psi_GetClassID, psi_IsDirty, psi_Load,
                                                 psi_Save, psi_GetSizeMax, psi_InitNew };

/* IPersistMoniker: a file: URL (the .vbd IE navigates to) */
static int path_of_url(LPCOLESTR u, char *out, int n)
{
    char a[MAX_PATH * 3];
    to_utf8(u, a, sizeof a);
    const char *p = a;
    if (!_strnicmp(p, "file:///", 8)) p += 8;
    else if (!_strnicmp(p, "file://", 7)) p += 5;   /* file://server/share: \\server\share */
    else if (strstr(p, "://")) return 0;
    int k = 0;
    for (; *p && k < n - 1; p++) {
        if (*p == '%' && p[1] && p[2]) { char h[3] = { p[1], p[2], 0 }; out[k++] = (char)strtol(h, 0, 16); p += 2; }
        else out[k++] = *p == '/' ? '\\' : *p;
    }
    out[k] = 0;
    return 1;
}
static HRESULT STDMETHODCALLTYPE pm_GetClassID(IPersistMoniker *This, CLSID *c) { if (!c) return E_POINTER; clsid_of(UD_OF(This, pm), c); return S_OK; }
static HRESULT STDMETHODCALLTYPE pm_IsDirty(IPersistMoniker *This) { return vbf_udoc_com_dirty(UD_OF(This, pm)->obj) ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE pm_Load(IPersistMoniker *This, BOOL full, IMoniker *mk, LPBC bc, DWORD mode)
{
    (void)full; (void)mode;
    udoc *x = UD_OF(This, pm);
    if (!mk) return E_POINTER;
    LPOLESTR name = 0;
    IBindCtx *own = 0;
    if (!bc && SUCCEEDED(CreateBindCtx(0, &own))) bc = own;
    HRESULT hr = IMoniker_GetDisplayName(mk, bc, 0, &name);
    if (own) IBindCtx_Release(own);
    if (FAILED(hr) || !name) return hr;
    char path[sizeof x->path];
    int ok = path_of_url(name, path, sizeof path);
    T("IPersistMoniker::Load %s", path);
    CoTaskMemFree(name);
    if (!ok) return E_NOTIMPL;
    if (x->loaded) return E_UNEXPECTED;
    x->loaded = 1;
    snprintf(x->path, sizeof x->path, "%s", path);
    if (vbf_udoc_com_load_file(x->obj, x->path) && !vb_errpend) return STG_E_FILENOTFOUND;
    return err_out();
}
static HRESULT STDMETHODCALLTYPE pm_Save(IPersistMoniker *This, IMoniker *mk, LPBC bc, BOOL remember) { (void)This; (void)mk; (void)bc; (void)remember; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE pm_SaveCompleted(IPersistMoniker *This, IMoniker *mk, LPBC bc) { (void)This; (void)mk; (void)bc; return S_OK; }
static HRESULT STDMETHODCALLTYPE pm_GetCurMoniker(IPersistMoniker *This, IMoniker **mk) { (void)This; if (mk) *mk = 0; return E_NOTIMPL; }
static const IPersistMonikerVtbl pm_vtbl = { pm_qi, pm_addref, pm_release, pm_GetClassID, pm_IsDirty, pm_Load, pm_Save,
                                             pm_SaveCompleted, pm_GetCurMoniker };

/* ---------------------------------------------------------------- IOleCommandTarget */
static HRESULT STDMETHODCALLTYPE ct_QueryStatus(IOleCommandTarget *This, const GUID *grp, ULONG n, OLECMD *cmds, OLECMDTEXT *t)
{
    (void)This; (void)t;
    {
        char g[64] = "";
        if (grp) iid_name(grp, g, sizeof g);
        T("QueryStatus %s %lu: %lu", g, (unsigned long)n, n ? (unsigned long)cmds[0].cmdID : 0UL);
    }
    if (grp) return OLECMDERR_E_UNKNOWNGROUP;
    for (ULONG i = 0; i < n; i++) cmds[i].cmdf = cmds[i].cmdID == OLECMDID_ONUNLOAD ? OLECMDF_SUPPORTED | OLECMDF_ENABLED : 0;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ct_Exec(IOleCommandTarget *This, const GUID *grp, DWORD id, DWORD opt, VARIANT *in, VARIANT *out)
{
    (void)opt; (void)in;
    udoc *x = UD_OF(This, ct);
    {
        char g[64] = "";
        if (grp) iid_name(grp, g, sizeof g);
        T("Exec %s %lu", g, (unsigned long)id);
    }
    if (grp) return OLECMDERR_E_UNKNOWNGROUP;
    if (id == OLECMDID_ONUNLOAD) {              /* (Internet Explorer has asked "save changes?" itself: IsDirty, then
                                                   IPersistFile::Save for Yes - DEV-56 w32 udoc-trace.txt) */
        if (out) { VariantClear(out); out->vt = VT_BOOL; out->boolVal = VARIANT_TRUE; }
        return S_OK;
    }
    return OLECMDERR_E_NOTSUPPORTED;
}
static const IOleCommandTargetVtbl ct_vtbl = { ct_qi, ct_addref, ct_release, ct_QueryStatus, ct_Exec };

/* ---------------------------------------------------------------- the hooks of com.c */
static vb_i32 (*prev_qi)(vbobj o, void *identity, const void *riid, void **pv);
static void (*prev_gone)(vbobj o);
static udoc *ud_find(vbobj o)
{
    for (udoc *x = udocs; x; x = x->next) if (x->obj == o) return x;
    return 0;
}
static vb_i32 ud_qi(vbobj o, void *identity, const void *riid, void **pv)
{
    REFIID r = (REFIID)riid;
    const vb_comsrv_class *c = class_of(o);
    if (!c || !(c->flags & VBC_DOCUMENT)) return prev_qi ? prev_qi(o, identity, riid, pv) : E_NOINTERFACE;
    size_t at;
    if (IsEqualGUID(r, &IID_IOleObject)) at = offsetof(udoc, oo);
    else if (IsEqualGUID(r, &IID_IOleDocument)) at = offsetof(udoc, od);
    else if (IsEqualGUID(r, &IID_IOleDocumentView)) at = offsetof(udoc, dv);
    else if (IsEqualGUID(r, &IID_IOleWindow) || IsEqualGUID(r, &IID_IOleInPlaceObject)) at = offsetof(udoc, ipo);
    else if (IsEqualGUID(r, &IID_IOleInPlaceActiveObject)) at = offsetof(udoc, ipao);
    else if (IsEqualGUID(r, &IID_IPersist) || IsEqualGUID(r, &IID_IPersistStorage)) at = offsetof(udoc, pst);
    else if (IsEqualGUID(r, &IID_IPersistFile)) at = offsetof(udoc, pf);
    else if (IsEqualGUID(r, &IID_IPersistStreamInit) || IsEqualGUID(r, &IID_IPersistStream)) at = offsetof(udoc, psi);
    else if (IsEqualGUID(r, &IID_IPersistMoniker)) at = offsetof(udoc, pm);
    else if (IsEqualGUID(r, &IID_IOleCommandTarget)) at = offsetof(udoc, ct);
    else {
        char g[64];
        T("QueryInterface %s: no", iid_name(r, g, sizeof g));
        return E_NOINTERFACE;
    }
    udoc *x = ud_find(o);
    if (!x) {
        x = (udoc *)calloc(1, sizeof *x);
        if (!x) return E_OUTOFMEMORY;
        x->oo = &oo_vtbl; x->od = &od_vtbl; x->dv = &dv_vtbl; x->ipo = &ipo_vtbl; x->ipao = &ipao_vtbl;
        x->pst = &pst_vtbl; x->pf = &pf_vtbl; x->psi = &psi_vtbl; x->pm = &pm_vtbl; x->ct = &ct_vtbl;
        x->outer = (IUnknown *)identity; x->obj = o; x->cls = c;
        x->next = udocs; udocs = x;
        vbf_udoc_com_attach(o, x, in_exe() ? &CALLBACKS_EXE : &CALLBACKS);
        vb_err_clear_pending();
        T("object %s", c->name);
    }
    *pv = (char *)x + at;
    IUnknown_AddRef(x->outer);
    return S_OK;
}
static void ud_gone(vbobj o)
{
    udoc *x = ud_find(o);
    if (!x) { if (prev_gone) prev_gone(o); return; }
    T("gone");
    for (udoc **pp = &udocs; *pp; pp = &(*pp)->next) if (*pp == x) { *pp = x->next; break; }
    inplace_deactivate(x);
    vbf_udoc_com_detach(o);
    vb_err_clear_pending();
    if (x->ips) IOleInPlaceSite_Release(x->ips);
    if (x->frame) IOleInPlaceFrame_Release(x->frame);
    if (x->uiw) IOleInPlaceUIWindow_Release(x->uiw);
    if (x->site) IOleClientSite_Release(x->site);
    if (x->oah) IOleAdviseHolder_Release(x->oah);
    free(x);
}
void vb_udocsrv_start(void)
{
    prev_qi = vb_com_qi_hook; prev_gone = vb_com_ccw_gone_hook;
    vb_com_qi_hook = ud_qi;
    vb_com_ccw_gone_hook = ud_gone;
}
#endif
