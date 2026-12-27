/* com.c - COM objects in a LinBASIC program (Phase 15.2): conversion at the boundary (the user's decision of
 * 28/11/2026). The runtime keeps its own Variants, Strings, arrays and objects; a call into COM turns them into
 * VARIANT / BSTR / SAFEARRAY and back.
 *
 *   - an object of COM inside the program is a vbobj of the class "com" (an RCW): its IDispatch, the class fallback
 *     does GetIDsOfNames (at every call, as VB6) / Invoke, the default member (DISPID_VALUE), For Each through _NewEnum,
 *     TypeName from its type information;
 *   - an object of the program given to COM (an argument, a sink of events) is wrapped in an IDispatch (a CCW) whose
 *     GetIDsOfNames / Invoke go to the members of its class (late binding of the runtime); the same object gives the
 *     same wrapper, and a wrapper that comes back is the object again;
 *   - HRESULT / EXCEPINFO / IErrorInfo -> Err; an error of our code under the wrapper -> DISP_E_EXCEPTION.
 *
 * Windows only: ole32 / oleaut32 are loaded with LoadLibrary (no change to how programs and the DLLs of the runtime
 * are linked). On Linux: comhost.c (the host in Wine, 15.6); the ActiveX controls and the OLE container there are
 * the boxes of the forms runtime.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#ifdef _WIN32
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <oaidl.h>
#include <ocidl.h>
#include <objbase.h>
#define VB_WINDOWS_VT                           /* VT_* of vbrt.h: those of wtypes.h (the same values) */
#endif
#if defined(__i386__)
#define COM_FNCLEX() __asm__ volatile("fnclex")
#else
#define COM_FNCLEX() ((void)0)
#endif
#include "vbrt.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <wchar.h>
#include <stddef.h>
#include <stdint.h>

void vb_err_pending_parts(vb_i32 *num, vbs *src, vbs *desc);   /* core.c */
void *vb_err_stash(void);
void vb_err_unstash(void *p);
void vb_err_clear_pending(void);

#include "comerr.inc"                           /* VB6's errors of COM (vb6_hrnum; the rest for Windows below) */

/* the number of Err for an HRESULT, as VB6 makes it (comerr.inc: msvbvm60's table, oracle DEV-COM438 c_hrerr) */
vb_i32 vb_com_err_of_hr(vb_i32 hr) { return (vb_i32)vb6_hrnum((vb_u32)hr); }

/* Err of a late-bound call as comerr.inc decided it (kind VE_*; Windows: com.c raise_disp, Linux: the host's ERR,
   comhost.c): src / hfile empty when has_* is 0, desc the server's (VE_SERVER), sys the system's text (VE_AUTO_SYS);
   ctx 0: VB6's default */
void vb_com_raise_disp(int kind, vb_i32 num, vbs src, vbs desc, vbs sys, vbs hfile, int has_hfile, vb_i32 ctx)
{
    if (kind == VE_NONE || vb_errpend) return;
    vb_i32 m = vb_mark();
    vbs d;
    if (kind == VE_SERVER) d = desc;
    else if (kind == VE_VBTEXT) d = vb_sfromutf8(vb_errtext_pub((int)num));
    else if (kind == VE_METHOD) d = vb_sfromutf8("Method '~' of object '~' failed");
    else {                                      /* "Automation error" (+ a line feed and the system's text) */
        vb_i32 n = kind == VE_AUTO_SYS ? sys.len : 0;
        d = vb_stmp(16 + (n ? 1 + n : 0));
        static const char ae[] = "Automation error";
        for (int i = 0; i < 16; i++) d.p[i] = (vb_wchar)ae[i];
        if (n) { d.p[16] = '\n'; memcpy(d.p + 17, sys.p, 2 * (size_t)n); }
    }
    vb_raise_full_keep(num, src, d);
    if (!ctx) ctx = kind == VE_SERVER ? (num < 0 ? 1000440 : 1000000 + num) : kind == VE_VBTEXT ? vb_err_help_default(num)
                  : 1000440;
    vb_err_pending_help(hfile, has_hfile, ctx);
    vb_release(m);
}

#ifndef _WIN32
/* the system's text of an HRESULT (English; Windows: the language of the user interface), with the blank of
   MAX_WIDTH_MASK; 0 when there is none here. Phase 65 part 2: the errors of RPC that Remote Automation and DCOM give */
const char *vb_hr_systext(vb_u32 hr)
{
    static const struct { vb_u32 hr; const char *t; } sys[] = {
        { 0x80004005, "Unspecified error " }, { 0x8000FFFF, "Catastrophic failure " }, { 0x80004003, "Invalid pointer " },
        { 0x80070006, "The handle is invalid. " }, { 0x80004004, "Operation aborted " },
        { 0x80070005, "Access is denied. " }, { 0x8007000E, "Not enough storage is available to complete this operation. " },
        { 0x80070015, "The device is not ready. " }, { 0x800700AA, "The requested resource is in use. " },
        { 0x8007000C, "The access code is invalid. " },
        { 0x80040207, "The owner SID on a per-user subscription doesn't exist " },
        { 0x800706D9, "There are no more endpoints available from the endpoint mapper. " },
        { 0x800706A7, "The RPC protocol sequence is not supported. " },
        { 0x800706BE, "The remote procedure call failed. " },
        { 0x800706BF, "The remote procedure call failed and did not execute. " },
        { 0x800706B5, "The interface is unknown. " },
        { 0x800706D1, "The procedure number is out of range. " },
        { 0x800706F7, "The stub received bad data. " },
        { 0x800706C0, "A remote procedure call (RPC) protocol error occurred. " },
        { 0x80070721, "A security package specific error occurred. " },
        { 0x8007052E, "Logon failure: unknown user name or bad password. " },
    };
    for (size_t i = 0; i < sizeof sys / sizeof sys[0]; i++) if (sys[i].hr == hr) return sys[i].t;
    return 0;
}
#endif
/* the error of a failed HRESULT with no IErrorInfo (the objects of the runtime: DirectX 7 for VB): its number, and for
   an HRESULT VB has no number for "Automation error", a line feed and the system's text (Windows) */
void vb_com_raise_hr(vb_i32 hr)
{
    if (hr >= 0 || vb_errpend) return;
    vb_i32 num = vb_com_err_of_hr(hr);
    if (num != hr) { vb_raise(num); return; }
    vb_i32 m = vb_mark();
    static const vb_wchar ae[] = { 'A','u','t','o','m','a','t','i','o','n',' ','e','r','r','o','r' };
#ifdef _WIN32
    WCHAR buf[512]; DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS |
                                             FORMAT_MESSAGE_MAX_WIDTH_MASK, 0, (DWORD)hr, 0, buf, 512, 0);
#else
    vb_wchar buf[96]; vb_i32 n = 0;
    { const char *t = vb_hr_systext((vb_u32)hr); for (const char *p = t; p && *p && n < 95; p++) buf[n++] = (vb_wchar)*p; }
#endif
    vbs d = vb_stmp((vb_i32)(16 + (n ? 1 + n : 0)));
    memcpy(d.p, ae, sizeof ae);
    if (n) { d.p[16] = '\n'; memcpy(d.p + 17, buf, 2 * (size_t)n); }
    vb_raise_full(num, vb_stmp(0), d);
    vb_release(m);
}

#ifndef _WIN32

/* CreateObject, New Lib.Class, GetObject, WithEvents, early binding: the host in Wine (comhost.c, 15.6) */
/* the vtables of Implements Lib.IFace name these; no COM calls them here */
vb_i32 VB_STDCALL vb_comvt_qi(void *t, const void *riid, void **pv) { (void)t; (void)riid; *pv = 0; return (vb_i32)0x80004002; }
vb_u32 VB_STDCALL vb_comvt_addref(void *t) { (void)t; return 1; }
vb_u32 VB_STDCALL vb_comvt_release(void *t) { (void)t; return 1; }
vb_i32 VB_STDCALL vb_comvt_tic(void *t, vb_u32 *n) { (void)t; *n = 0; return 0; }
vb_i32 VB_STDCALL vb_comvt_ti(void *t, vb_u32 i, vb_u32 lcid, void **ti) { (void)t; (void)i; (void)lcid; *ti = 0; return (vb_i32)0x80004001; }
vb_i32 VB_STDCALL vb_comvt_ids(void *t, const void *riid, vb_wchar **names, vb_u32 n, vb_u32 lcid, vb_i32 *ids)
{ (void)t; (void)riid; (void)names; (void)n; (void)lcid; (void)ids; return (vb_i32)0x80004001; }
vb_i32 VB_STDCALL vb_comvt_invoke(void *t, vb_i32 id, const void *riid, vb_u32 lcid, vb_u16 flags, void *dp, void *res,
                                  void *ei, vb_u32 *argerr)
{ (void)t; (void)id; (void)riid; (void)lcid; (void)flags; (void)dp; (void)res; (void)ei; (void)argerr; return (vb_i32)0x80004001; }
vb_i32 vb_comvt_call(void *t, vb_i32 slot, void **args) { (void)t; (void)slot; (void)args; return (vb_i32)0x80004001; }
/* (Phase 66) the data member of an object of COM through its DataSource interface (msdatsrc): none here - the objects
   of the programs of Linux are their own (the ADO of the runtime calls their GetDataMember) */
vbobj vb_com_datamember(vbobj dso, const char *member, const char *iid, int *done)
{ (void)dso; (void)member; (void)iid; *done = 0; return 0; }
/* a vtable call as a Declare (void *, records ...): the objects are in Wine, in another process, so no vtable is
   reachable from here: error 430 (Class does not support Automation or does not support expected interface) */
int (*vb_ownif_nslots)(void *iface);
int (*vb_ownif_rawobj)(void *iface);
static vb_i64 vtbl_notimpl(void) { return (vb_i32)0x80004001; }
vb_i64 vb_com_vtthis(vbobj o, const char *iid, vb_declare *d)
{
    d->state = 0; d->fn = 0;
    d->cconv &= ~VB_DECL_RAWOBJ;
    o = vb_oid(o);
    if (!o) { vb_raise(91); return 0; }
    {   /* IUnknown of a type library (ISHF_Ex): AddRef / Release of an object of the program, its own count */
        extern void *vb_iunk_slot(const char *iid, int slot);
        extern int vb_ownobj(vbobj o);
        void *f = vb_ownobj(o) ? vb_iunk_slot(iid, atoi(d->entry)) : 0;
        if (f) { d->fn = f; d->state = 2; return (vb_i64)(intptr_t)o; }
    }
    {   /* the IMalloc of SHGetMalloc (winapi.inc) */
        extern void *vb_imalloc_slot(vbobj o, int slot);
        void *f = vb_imalloc_slot(o, atoi(d->entry));
        if (f) { d->fn = f; d->state = 2; return (vb_i64)(intptr_t)o; }
    }
    if (vb_ownif && vb_ownif->ours && !vb_ownif->ours(o)) {   /* an object of the program that Implements it */
        const vb_comvt *cv = vb_comvt_find(o, iid);
        if (cv) { d->fn = (void *)cv; d->state = 4; return (vb_i64)(intptr_t)o; }
    }
    void *p = vb_ownif ? vb_ownif->iface(o, iid) : 0;   /* an object of the runtime with vtables (DirectX 7) */
    if (p) {
        int n = vb_ownif_nslots ? vb_ownif_nslots(p) : -1;
        /* (20.20) a slot past the end of its vtable (IShellFolder2.MapColumnToSCID of a folder that had only
           IShellFolder's: the next vtable's function, memory overwritten): E_NOTIMPL */
        if (n >= 0 && atoi(d->entry) >= n) d->fn = (void *)vtbl_notimpl;
        else d->fn = (*(void ***)p)[atoi(d->entry)];
        d->state = 2;
        if (vb_ownif_rawobj && vb_ownif_rawobj(p)) d->cconv |= VB_DECL_RAWOBJ;   /* (Direct3D 11: arrays of objects) */
        else d->cconv &= ~VB_DECL_RAWOBJ;
        return (vb_i64)(intptr_t)p;
    }
    {   /* a Collection through a type library's _Collection (wqweto's IVBCollection: dll.c vb_coll_slot) */
        extern void *vb_coll_slot(vbobj o, const char *iid, int slot);
        void *f = vb_coll_slot(o, iid, atoi(d->entry));
        if (f) { d->fn = f; d->state = 3; return (vb_i64)(intptr_t)o; }
    }
    vb_raise(430);
    return 0;
}
vbobj vb_memstm_from(void *p);              /* (dll.c: a memory stream of SHCreateMemStream) */
vbobj vb_com_from_unk(void *unk)            /* (only the objects of the runtime have vtables here) */
{
    vbobj ms = vb_memstm_from(unk);
    if (ms) return vb_otmp(ms);
    vbobj r = unk && vb_ownif ? vb_ownif->object(unk) : 0;
    return r ? vb_otmp(r) : 0;
}
void vb_com_hrchk(vb_i32 hr) { if (hr < 0 && !vb_errpend) vb_com_raise_hr(hr); }
/* BSTRs of our own: the length in bytes before the characters (UTF-16), a 0 after them, as OLE has them */
void *vb_com_bstr_make(const vbs *s)
{
    vb_i32 n = s ? s->len : 0;
    unsigned char *b = (unsigned char *)malloc(4 + 2 * (size_t)n + 2);
    if (!b) return 0;
    vb_u32 bytes = 2 * (vb_u32)n; memcpy(b, &bytes, 4);
    if (n) memcpy(b + 4, s->p, 2 * (size_t)n);
    b[4 + 2 * n] = b[5 + 2 * n] = 0;
    return b + 4;
}
vbs vb_com_bstr_take(void *b)
{
    if (!b) return vb_stmp(0);
    vb_u32 bytes; memcpy(&bytes, (char *)b - 4, 4);
    vbs r = vb_stmp((vb_i32)(bytes / 2));
    if (bytes) memcpy(r.p, b, bytes & ~1u);
    free((char *)b - 4);
    return r;
}
void vb_com_bstr_free(void *b) { if (b) free((char *)b - 4); }
/* an object of the runtime with vtables as an interface pointer: a reference (AddRef), vb_com_unref gives it back */
void *vb_com_unk_of(vbobj o, const char *iid)
{
    o = vb_oid(o);
    void *p = o && vb_ownif ? vb_ownif->iface(o, iid) : 0;
    if (p) ((vb_u32 (VB_STDCALL *)(void *))(*(void ***)p)[1])(p);
    return p;
}
void vb_com_unref(void *p) { if (p) ((vb_u32 (VB_STDCALL *)(void *))(*(void ***)p)[2])(p); }

/* ActiveX controls of the forms: none here (the box of the forms runtime) */
void vb_ax_extender(vbobj ctl) { (void)ctl; }
void *vb_ax_create(const char *clsid, const char *const *props, void *parent, int w, int h)
{ (void)clsid; (void)props; (void)parent; (void)w; (void)h; return 0; }
vbobj vb_ax_object(void *ax) { (void)ax; return 0; }
int vb_ax_invisible(void *ax) { (void)ax; return 0; }
int vb_ax_classinfo(void *ax) { (void)ax; return 0; }
int vb_ax_save(void *ax, void (*fn)(void *ctx, const char *name, const char *value), void *ctx)
{ (void)ax; (void)fn; (void)ctx; return -1; }
int vb_ax_draw(void *ax, void *hdc, int w, int h) { (void)ax; (void)hdc; (void)w; (void)h; return 0; }
int vb_ax_pages(void *ax, void *owner, const char *caption) { (void)ax; (void)owner; (void)caption; return 0; }
void vb_ax_design_ambient(const char *spec) { (void)spec; }
/* the OLE container control: no OLE here (the box of the forms runtime) */
void *vb_ole_new(void *hwnd, void (*cb)(void *ctx, int what, int code), void *ctx) { (void)hwnd; (void)cb; (void)ctx; return 0; }
void vb_ole_free(void *p) { (void)p; }
int vb_ole_create_embed(void *p, const char *doc, const char *cls, vb_i32 *hr) { (void)p; (void)doc; (void)cls; (void)hr; return 31023; }
int vb_ole_create_link(void *p, const char *doc, const char *item, vb_i32 *hr) { (void)p; (void)doc; (void)item; (void)hr; return 31023; }
int vb_ole_load(void *p, const unsigned char *data, long n) { (void)p; (void)data; (void)n; return 31023; }
int vb_ole_save(void *p, unsigned char **data, long *n) { (void)p; *data = 0; *n = 0; return 31004; }
int vb_ole_type(void *p) { (void)p; return 3; }
const char *vb_ole_class(void *p) { (void)p; return ""; }
int vb_ole_verbs(void *p) { (void)p; return -1; }
const char *vb_ole_verb(void *p, int i, int *flags) { (void)p; (void)i; (void)flags; return 0; }
int vb_ole_running(void *p) { (void)p; return 0; }
int vb_ole_doverb(void *p, int verb, void *hwnd, int w, int h) { (void)p; (void)verb; (void)hwnd; (void)w; (void)h; return 31004; }
int vb_ole_close(void *p) { (void)p; return 31004; }
void vb_ole_delete(void *p) { (void)p; }
int vb_ole_update(void *p) { (void)p; return 31004; }
vbobj vb_ole_object(void *p) { (void)p; return 0; }
int vb_ole_extent(void *p, int icon, double *w, double *h) { (void)p; (void)icon; (void)w; (void)h; return 0; }
int vb_ole_render(void *p, int icon, int w, int h, int x, int y, int cw, int ch, unsigned back, unsigned *pix)
{ (void)p; (void)icon; (void)w; (void)h; (void)x; (void)y; (void)cw; (void)ch; (void)back; (void)pix; return 0; }
void vb_ole_place(void *p, void *hwnd, int x, int y, int w, int h, int clipw, int cliph) { (void)p; (void)hwnd; (void)x; (void)y; (void)w; (void)h; (void)clipw; (void)cliph; }
int vb_ole_deactivate(void *p) { (void)p; return 0; }
int vb_ole_inplace(void *p) { (void)p; return 0; }
void vb_ole_options(void *p, const char *hostname, int negotiate) { (void)p; (void)hostname; (void)negotiate; }
void vb_ole_menus(void *p, int n, const int *level, const int *flags, const int *group, const char *const *text)
{ (void)p; (void)n; (void)level; (void)flags; (void)group; (void)text; }
int vb_ole_copy(void *p) { (void)p; return 31004; }
int vb_ole_paste(void *p, int typeallowed) { (void)p; (void)typeallowed; return 31007; }
int vb_ole_pasteok(void *p, int typeallowed) { (void)p; (void)typeallowed; return 0; }
int vb_ole_insertdlg(void *p, void *hwnd, int typeallowed, int *icon) { (void)p; (void)hwnd; (void)typeallowed; (void)icon; return 31023; }
int vb_ole_pastedlg(void *p, void *hwnd, int typeallowed, int *icon) { (void)p; (void)hwnd; (void)typeallowed; (void)icon; return 31007; }
void vb_ole_raise(int err, vb_i32 hr)
{
    (void)hr;
    const char *t = err == 31004 ? "No object" : err == 31023 ? "Invalid or unknown Class" : 0;
    if (!t) { vb_raise(err); return; }
    vb_i32 m = vb_mark();
    vb_raise_full(err, vb_stmp(0), vb_sfromutf8(t));
    vb_release(m);
}
int vb_ax_clsid_of(const char *progid, char *out, int n) { (void)progid; (void)out; (void)n; return 0; }
int vb_ax_lickey(const char *clsid, char *out, int n) { (void)clsid; if (out && n > 0) *out = 0; return 0; }
int vb_ax_extent(void *ax, double *w, double *h) { (void)ax; (void)w; (void)h; return 0; }
void vb_ax_move(void *ax, int w, int h) { (void)ax; (void)w; (void)h; }
int vb_ax_events(void *ax, void (*fn)(void *ctx, const char *name, vb_i32 argc, vbvar *argv), void *ctx)
{ (void)ax; (void)fn; (void)ctx; return 0; }
int vb_ax_evnames(void *ax, const char *lname, char *out, int cap) { (void)ax; (void)lname; (void)out; (void)cap; return 0; }
void vb_ax_destroy(void *ax) { (void)ax; }
int vb_ax_focus_events(void *ax, void (*fn)(void *ctx, int what), void *ctx) { (void)ax; (void)fn; (void)ctx; return 0; }
int vb_ax_focusable(void *ax) { (void)ax; return 0; }
void vb_ax_focus(void *ax) { (void)ax; }
void vb_ax_trace_windows(void *ax) { (void)ax; }
int vb_ax_release_focus(void *top) { (void)top; return 0; }
int vb_ax_has_focus(void *ax) { (void)ax; return 0; }
void vb_ax_sendkey(int vk, int ch, int mods) { (void)vk; (void)ch; (void)mods; }
int vb_com_same(vbobj a, vbobj b) { (void)a; (void)b; return 0; }
void vb_com_set_early(int on) { (void)on; }
vbobj vb_com_ccw_self(void) { return 0; }

#else

/* ---------------------------------------------------------------- ole32 / oleaut32, loaded when first needed */
static struct {
    int state;                                  /* 0 not tried, 1 ready, -1 not there */
    HRESULT (WINAPI *CoInitializeEx)(LPVOID, DWORD);
    HRESULT (WINAPI *CoCreateInstance)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
    HRESULT (WINAPI *CLSIDFromProgID)(LPCOLESTR, LPCLSID);
    HRESULT (WINAPI *CLSIDFromString)(LPCOLESTR, LPCLSID);
    HRESULT (WINAPI *CoCreateInstanceEx)(REFCLSID, IUnknown *, DWORD, COSERVERINFO *, DWORD, MULTI_QI *);
    BSTR (WINAPI *SysAllocStringLen)(const OLECHAR *, UINT);
    BSTR (WINAPI *SysAllocStringByteLen)(LPCSTR, UINT);
    void (WINAPI *SysFreeString)(BSTR);
    UINT (WINAPI *SysStringLen)(BSTR);
    UINT (WINAPI *SysStringByteLen)(BSTR);
    void (WINAPI *VariantInit)(VARIANTARG *);
    HRESULT (WINAPI *VariantClear)(VARIANTARG *);
    HRESULT (WINAPI *VariantCopyInd)(VARIANT *, const VARIANTARG *);
    HRESULT (WINAPI *VariantChangeType)(VARIANTARG *, const VARIANTARG *, USHORT, VARTYPE);
    SAFEARRAY *(WINAPI *SafeArrayCreate)(VARTYPE, UINT, SAFEARRAYBOUND *);
    HRESULT (WINAPI *SafeArrayDestroy)(SAFEARRAY *);
    UINT (WINAPI *SafeArrayGetDim)(SAFEARRAY *);
    HRESULT (WINAPI *SafeArrayGetLBound)(SAFEARRAY *, UINT, LONG *);
    HRESULT (WINAPI *SafeArrayGetUBound)(SAFEARRAY *, UINT, LONG *);
    HRESULT (WINAPI *SafeArrayGetVartype)(SAFEARRAY *, VARTYPE *);
    HRESULT (WINAPI *SafeArrayAccessData)(SAFEARRAY *, void **);
    HRESULT (WINAPI *SafeArrayUnaccessData)(SAFEARRAY *);
    HRESULT (WINAPI *GetErrorInfo)(ULONG, IErrorInfo **);
    HRESULT (WINAPI *SetErrorInfo)(ULONG, IErrorInfo *);
    HRESULT (WINAPI *CoGetClassObject)(REFCLSID, DWORD, COSERVERINFO *, REFIID, LPVOID *);
    HRESULT (WINAPI *CreateStreamOnHGlobal)(HGLOBAL, BOOL, LPSTREAM *);
    HRESULT (WINAPI *OleLoadPicture)(LPSTREAM, LONG, BOOL, REFIID, LPVOID *);
    HRESULT (WINAPI *OleDraw)(LPUNKNOWN, DWORD, HDC, LPCRECT);
} ole;

#include "probe_win.inc"                        /* the classes of the folders of components (probe.c) */

static int ole_load(void)
{
    if (ole.state) return ole.state > 0;
    ole.state = -1;
    HMODULE o32 = LoadLibraryA("ole32.dll"), oa = LoadLibraryA("oleaut32.dll");
    if (!o32 || !oa) return 0;
#define GETP(m, f) do { FARPROC fp_ = GetProcAddress(m, #f); if (!fp_) return 0; memcpy(&ole.f, &fp_, sizeof fp_); } while (0)
    GETP(o32, CoInitializeEx); GETP(o32, CoCreateInstance); GETP(o32, CLSIDFromProgID); GETP(o32, CLSIDFromString);
    GETP(o32, CoCreateInstanceEx); GETP(o32, CoGetClassObject); GETP(o32, CreateStreamOnHGlobal); GETP(o32, OleDraw);
    GETP(oa, SysAllocStringLen); GETP(oa, SysAllocStringByteLen); GETP(oa, SysFreeString); GETP(oa, SysStringLen);
    GETP(oa, SysStringByteLen); GETP(oa, VariantInit); GETP(oa, VariantClear); GETP(oa, VariantCopyInd);
    GETP(oa, VariantChangeType); GETP(oa, SafeArrayCreate); GETP(oa, SafeArrayDestroy); GETP(oa, SafeArrayGetDim);
    GETP(oa, SafeArrayGetLBound); GETP(oa, SafeArrayGetUBound); GETP(oa, SafeArrayGetVartype);
    GETP(oa, SafeArrayAccessData); GETP(oa, SafeArrayUnaccessData); GETP(oa, GetErrorInfo); GETP(oa, SetErrorInfo);
    GETP(oa, OleLoadPicture);
#undef GETP
    pr_hook();                                  /* CLSIDFromProgID, CoCreateInstance ...: the folders too */
    ole.CoInitializeEx(0, COINIT_APARTMENTTHREADED);   /* the thread of the program is an STA (VB6) */
    ole.state = 1;
    return 1;
}
void vb_com_startup(void) { ole_load(); }     /* (vb_init: COM from the start, as VB6) */

static const GUID g_IID_IUnknown = { 0x00000000, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IDispatch = { 0x00020400, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IEnumVARIANT = { 0x00020404, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IProvideClassInfo = { 0xB196B283, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };
static const GUID g_IID_NULL = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };
static const GUID IID_IErrorInfo_lb = { 0x1CF2B120, 0x547D, 0x101B, { 0x8E, 0x65, 0x08, 0x00, 0x2B, 0x2B, 0xD1, 0x19 } };
/* the CCW: a private interface that says "this IDispatch is a wrapper of the program" */
static const GUID g_IID_LbCcw = { 0x5c3a1e77, 0x2f0d, 0x4b6e, { 0x9a, 0x51, 0x0e, 0x7d, 0x15, 0xa2, 0x64, 0x3c } };

static BSTR bstr_of(vbs s)
{
    if (s.flags & VBS_ODD) return ole.SysAllocStringByteLen((LPCSTR)s.p, (UINT)(2 * s.len + 1));
    return ole.SysAllocStringLen((const OLECHAR *)(s.len ? s.p : (vb_wchar *)L""), (UINT)s.len);
}
static vbs vbs_of(BSTR b)
{
    if (!b) return vb_stmp(0);
    UINT bytes = ole.SysStringByteLen(b);
    vbs r = vb_stmp((vb_i32)(bytes / 2));
    if (bytes / 2) memcpy(r.p, b, bytes & ~1u);
    if (bytes & 1) { r.p[bytes / 2] = ((unsigned char *)b)[bytes - 1]; r.flags |= VBS_ODD; }
    return r;
}

/* ---------------------------------------------------------------- the RCW: a COM object in the program */
typedef struct comobj {
    vbobjh h;
    IDispatch *disp;                            /* 0: an IUnknown only (no late binding) */
    IUnknown *unk;
    ITypeInfo *ti; int ti_tried;                /* its type information: which parameters are ByRef */
    struct { const char *iid; IUnknown *p; } *ifs; int nifs;   /* early binding: its interfaces (QueryInterface) */
    struct { DISPID id; WORD flags; int argc; unsigned mask, vmask; VARTYPE pt[32]; } *refs; int nrefs;
    VARIANT *each; ULONG neach;                 /* For Each: what _NewEnum gave */
    struct evsink *sink;                        /* WithEvents: the sink connected to its events */
    IUnknown *given;                            /* the pointer it was made from, when not its IUnknown (a reference) */
    ITypeInfo *dti; int dti_tried;              /* an object of MSHTML: its class's default interface (Phase 61) */
} comobj;
static void ev_disconnect(comobj *c);

/* Is of two references of COM: the same object when their IUnknown is the same (VB6: pDisp of an event of the
   WebBrowser Is WebBrowser1.Object, oracle DEV-34 w34) */
int vb_com_same(vbobj a, vbobj b);

static vbvar com_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vb_i32 com_each_count(vbobj o);
static vbvar com_each_item(vbobj o, vb_i32 i);
static void com_clear(vbobj o);

static const vb_class com_class0 = { "Object", sizeof(comobj), 0, 0, com_clear, 0, 0, 0, com_each_count,
                                      com_each_item, 0, com_member };

vb_bool vb_is_com(vbobj o) { o = vb_oid(o); return o && o->cls->fallback == com_member ? -1 : 0; }
int vb_com_same(vbobj a, vbobj b)
{
    a = vb_oid(a); b = vb_oid(b);
    if (!a || !b || a->cls->fallback != com_member || b->cls->fallback != com_member) return 0;
    IUnknown *x = ((comobj *)a)->unk, *y = ((comobj *)b)->unk;   /* (its IUnknown: QueryInterface when it was made) */
    return x && x == y;
}

/* one class for each TypeName (the name of the class is what TypeName shows) */
static const vb_class *com_class_named(const char *name)
{
    static struct { char *name; vb_class *cls; } *tab; static int n;
    if (!name || !*name) return &com_class0;
    for (int i = 0; i < n; i++) if (!strcmp(tab[i].name, name)) return tab[i].cls;
    void *nt = realloc(tab, sizeof *tab * (size_t)(n + 1));
    vb_class *c = (vb_class *)malloc(sizeof *c);
    char *nm = strdup(name);
    if (!nt || !c || !nm) { free(c); free(nm); if (nt) tab = nt; return &com_class0; }
    tab = nt;
    *c = com_class0; c->name = nm;
    tab[n].name = nm; tab[n].cls = c; n++;
    return c;
}

static char *utf8_of_bstr(BSTR b)
{
    if (!b) return strdup("");
    int n = WideCharToMultiByte(CP_UTF8, 0, b, (int)ole.SysStringLen(b), 0, 0, 0, 0);
    char *s = (char *)malloc((size_t)n + 1);
    if (!s) return 0;
    WideCharToMultiByte(CP_UTF8, 0, b, (int)ole.SysStringLen(b), s, n, 0, 0);
    s[n] = 0;
    return s;
}

/* TypeName: the class (IProvideClassInfo), else the interface without its leading "_" (_Recordset: Recordset) */
static char *com_type_name(IUnknown *unk, IDispatch *disp)
{
    ITypeInfo *ti = 0;
    IProvideClassInfo *pci = 0;
    if (SUCCEEDED(IUnknown_QueryInterface(unk, &g_IID_IProvideClassInfo, (void **)&pci)) && pci) {
        if (FAILED(IProvideClassInfo_GetClassInfo(pci, &ti))) ti = 0;
        IProvideClassInfo_Release(pci);
    }
    if (!ti && disp && FAILED(IDispatch_GetTypeInfo(disp, 0, LOCALE_USER_DEFAULT, &ti))) ti = 0;
    if (!ti) return 0;
    BSTR name = 0;
    char *r = 0;
    if (SUCCEEDED(ITypeInfo_GetDocumentation(ti, MEMBERID_NIL, &name, 0, 0, 0)) && name) {
        r = utf8_of_bstr(name);
        ole.SysFreeString(name);
        if (r && r[0] == '_' && r[1]) memmove(r, r + 1, strlen(r));
    }
    ITypeInfo_Release(ti);
    return r;
}

static void *ccw_object(IUnknown *u);           /* the object of the program behind a wrapper, or 0 */
static IDispatch *ccw_of(vbobj o);
static int stdole_ti_kind(vbobj o);
static IDispatch *ccw_default(vbobj o);
int vb_com_own_default;                         /* (below: the COM server) */
static const vb_comvt sei_cv, cpc_cv, cp_cv, pci_cv;
static void *ccw_enum(vbobj o);
void (*vb_com_ccw_count_hook)(int delta);
/* an .ocx (ocxsrv.c, Phase 21.7): the OLE interfaces of a user control (IOleObject ...), given with the wrapper as
   the object's identity; and the end of the wrapper (the control's OLE state goes with it) */
vb_i32 (*vb_com_qi_hook)(vbobj o, void *identity, const void *riid, void **pv);
void (*vb_com_ccw_gone_hook)(vbobj o);
extern void *(*vb_com_classinfo_hook)(const vb_class *cls);
static int evt_iid(vbobj o, IID *iid);
static const IID iid_cpc_lb = { 0xB196B284, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };
static const IID iid_cp_lb = { 0xB196B286, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };
static const IID iid_null_lb = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };
#ifndef CONNECT_E_NOCONNECTION
#define CONNECT_E_NOCONNECTION ((HRESULT)0x80040200L)
#define CONNECT_E_CANNOTCONNECT ((HRESULT)0x80040202L)
#endif

/* an interface pointer of COM as an object of the program (a temporary reference); takes no reference of u */
static vbobj rcw_of(IUnknown *u)
{
    if (!u) return 0;
    vbobj mine = (vbobj)ccw_object(u);
    { extern void vb_mts_trace(const char *fmt, ...); vb_mts_trace("rcw_of %p: %s", (void *)u, mine ? mine->cls->name : "COM"); }
    if (mine) return vb_otmp((vb_oaddref(mine), mine));
    IDispatch *d = 0;
    if (FAILED(IUnknown_QueryInterface(u, &g_IID_IDispatch, (void **)&d))) d = 0;
    IUnknown *unk = 0;
    if (FAILED(IUnknown_QueryInterface(u, &g_IID_IUnknown, (void **)&unk)) || !unk) { unk = u; IUnknown_AddRef(u); }
    char *tn = com_type_name(unk, d);
    /* (no class information and no IDispatch: TypeName "Unknown", as VB6 - Direct3D 11's objects, VB-TESTS/DEV-58) */
    vbobj o = vb_onew(com_class_named(tn ? tn : d ? 0 : "Unknown"));
    free(tn);
    if (!o) { if (d) IDispatch_Release(d); IUnknown_Release(unk); return 0; }
    ((comobj *)o)->disp = d;
    ((comobj *)o)->unk = unk;
    if (u != unk) { IUnknown_AddRef(u); ((comobj *)o)->given = u; }
    return o;
}

static void each_free(comobj *c)
{
    for (ULONG i = 0; i < c->neach; i++) ole.VariantClear(&c->each[i]);
    free(c->each); c->each = 0; c->neach = 0;
}

static void com_clear(vbobj o)
{
    comobj *c = (comobj *)o;
    ev_disconnect(c);
    each_free(c);
    free(c->refs); c->refs = 0; c->nrefs = 0;
    for (int i = 0; i < c->nifs; i++) if (c->ifs[i].p) IUnknown_Release(c->ifs[i].p);
    free(c->ifs); c->ifs = 0; c->nifs = 0;
    if (c->ti) { ITypeInfo_Release(c->ti); c->ti = 0; }
    if (c->dti) { ITypeInfo_Release(c->dti); c->dti = 0; }
    if (c->disp) { IDispatch_Release(c->disp); c->disp = 0; }
    if (c->unk) { IUnknown_Release(c->unk); c->unk = 0; }
    if (c->given) { IUnknown_Release(c->given); c->given = 0; }
}

/* ---------------------------------------------------------------- errors */
static vb_i32 vb_number_of_hr(HRESULT hr) { return vb_com_err_of_hr((vb_i32)hr); }

/* "Method 'GoForward' of object 'IWebBrowser2' failed": VB6's text of an Invoke that failed without an error of the
   server, with the names of the type information for an early-bound call (a control of a form), '~' for late
   binding (oracle DEV-34 w34: InternetExplorer.Application As Object; f_web: WebBrowser1.GoForward; DEV-12 evlog) */
static const WCHAR *method_txt;
static int com_early;                           /* the next call is of an ActiveX control of a form (vbforms) */
void vb_com_set_early(int on) { com_early = on; }

/* a call failed with an HRESULT alone: VB6 asks the object whether it gives error information (ISupportErrorInfo)
   before it looks for some - a call COM+ answers by making a deactivated object of Just-In-Time activation again
   (oracle VB-TESTS/DEV-40: its Class_Initialize before the client's error) */
static void ask_errorinfo(IUnknown *u, const IID *iid)
{
    static const IID iid_sei = { 0xDF0B3D60, 0x548F, 0x101B, { 0x8E, 0x65, 0x08, 0x00, 0x2B, 0x2B, 0xD1, 0x19 } };
    ISupportErrorInfo *sei = 0;
    if (!u || FAILED(IUnknown_QueryInterface(u, &iid_sei, (void **)&sei)) || !sei) return;
    ISupportErrorInfo_InterfaceSupportsErrorInfo(sei, iid);
    ISupportErrorInfo_Release(sei);
}

static void raise_com(HRESULT hr, EXCEPINFO *ei);
#define RAISE_COM_AT(h, e) ((getenv("VBRT_TRACE") ? fprintf(stderr, "com: raise at com.c:%d\n", __LINE__) : 0), raise_com(h, e))
static void raise_com(HRESULT hr, EXCEPINFO *ei)
{
    if (getenv("VBRT_TRACE")) fprintf(stderr, "com: error %08lx%s\n", (unsigned long)hr, ei ? " (EXCEPINFO)" : "");
    vb_i32 m = vb_mark();
    vbs src = vb_stmp(0), desc = vb_stmp(0);
    vb_i32 num;
    int has = 0;
    HRESULT eff = hr;                           /* (DISP_E_EXCEPTION: the scode of the EXCEPINFO) */
    if (ei) {
        if (ei->pfnDeferredFillIn) ei->pfnDeferredFillIn(ei);
        HRESULT sc = ei->scode ? ei->scode : (ei->wCode ? (HRESULT)(0x800A0000u | ei->wCode) : hr);
        eff = sc;
        /* the error of the server, as it is: VB6 gives its HRESULT (oracle f_xmlhttp in Win7: getOption(-1) of
           ServerXMLHTTP, E_INVALIDARG in the EXCEPINFO: -2147024809, not 5); a number of VB's own (FACILITY_CONTROL,
           Excel's 1004, the 53 of the FileSystemObject ...) is its low word */
        num = ((vb_u32)sc & 0xFFFF0000u) == 0x800A0000u ? (vb_i32)(sc & 0xFFFF) : (vb_i32)sc;
        if (ei->bstrSource) { src = vbs_of(ei->bstrSource); has = 1; }
        if (ei->bstrDescription) { desc = vbs_of(ei->bstrDescription); has = 1; }
        if (ei->bstrSource) ole.SysFreeString(ei->bstrSource);
        if (ei->bstrDescription) ole.SysFreeString(ei->bstrDescription);
        if (ei->bstrHelpFile) ole.SysFreeString(ei->bstrHelpFile);
    } else {
        num = vb_number_of_hr(hr);
        IErrorInfo *e = 0;
        if (ole.GetErrorInfo(0, &e) == S_OK && e) {
            BSTR b = 0;
            if (SUCCEEDED(IErrorInfo_GetDescription(e, &b)) && b) { desc = vbs_of(b); ole.SysFreeString(b); has = 1; }
            b = 0;
            if (SUCCEEDED(IErrorInfo_GetSource(e, &b)) && b) { src = vbs_of(b); ole.SysFreeString(b); has = 1; }
            IErrorInfo_Release(e);
            /* (Phase 67) an HRESULT of Windows with the server's error information keeps its number, as with an
               EXCEPINFO: mqoa.dll's E_INVALIDARG / E_NOINTERFACE are -2147024809 / -2147467262 in VB6 (oracle
               VB-TESTS/DEV-67 m_msg), not 5 / 430; VB's own numbers (FACILITY_CONTROL) are their low word */
            if (has && desc.len) num = ((vb_u32)hr & 0xFFFF0000u) == 0x800A0000u ? (vb_i32)(hr & 0xFFFF) : (vb_i32)hr;
        }
    }
    if (!has && num == (vb_i32)eff && method_txt) {   /* an Invoke: "Method '..' of object '..' failed" */
        size_t n = wcslen(method_txt);
        vbs d = vb_stmp((vb_i32)n);
        memcpy(d.p, method_txt, 2 * n);
        desc = d; has = 1;
    }
    if (!has && num == (vb_i32)eff) {            /* an HRESULT VB has no number for: "Automation error" + the system's */
        /* VB6 (oracle DEV-15/c_errtxt): "Automation error", a line feed alone, then the system's text in the language
           of the user interface (langid 0) on one line (MAX_WIDTH_MASK: its line break at the end becomes a blank) */
        WCHAR buf[512]; DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS |
                                                 FORMAT_MESSAGE_MAX_WIDTH_MASK, 0, (DWORD)eff, 0, buf, 512, 0);
        static const WCHAR ae[] = L"Automation error";
        vbs d = vb_stmp((vb_i32)(16 + (n ? 1 + n : 0)));
        memcpy(d.p, ae, 32);
        if (n) { d.p[16] = '\n'; memcpy(d.p + 17, buf, 2 * n); }
        desc = d; has = 1;
    }
    /* an error info of the server without a text: Err.Description stays empty, as in VB6 (oracle DEV-33 r_xslt:
       transformNodeToObject of msxml3 into a DOMDocument, E_FAIL with "") */
    if (has) vb_raise_full_keep(num, src, desc);
    else vb_raise(num);
    vb_release(m);
}

/* (Phase 67) DoEvents of a program without forms: the messages of the thread's windows, as VB6's DoEvents - the hidden
   window of mqoa.dll's MSMQEvent (Arrived / ArrivedError) and of other COM objects of the apartment; the forms runtime
   pumps them in its own loop first */
void vb_com_pump(void)
{
    MSG m;
    for (int n = 0; n < 256 && PeekMessageW(&m, 0, 0, 0, PM_REMOVE); n++) {
        if (m.message == WM_QUIT) { PostQuitMessage((int)m.wParam); break; }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}

/* the error of a late-bound call (IDispatch::GetIDsOfNames / Invoke) as VB6 makes it: comerr.inc (vb6_disp_err),
   oracle VB-TESTS/DEV-COM438 c_hrerr; the BSTRs of the EXCEPINFO freed here */
#define VB6_SYSFREE(b) ole.SysFreeString(b)
#include "comerr.inc"
static int com_cbn;                             /* the call is one of CallByName (core.c vb_callbyname) */
void vb_com_set_cbn(int on) { com_cbn = on; }
static void raise_disp(HRESULT hr, EXCEPINFO *ei, IDispatch *d, DISPID id, int cbn)
{
    if (getenv("VBRT_TRACE")) fprintf(stderr, "com: dispatch error %08lx%s\n", (unsigned long)hr, ei ? " (EXCEPINFO)" : "");
    vb6err e;
    vb6_disp_err(hr, hr == DISP_E_EXCEPTION ? ei : 0, d, id, cbn, &e);
    vb_i32 m = vb_mark();
    WCHAR buf[512]; DWORD n = e.kind == VE_AUTO_SYS ? FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK, 0, (DWORD)e.num, 0, buf, 512, 0) : 0;
    vbs sys = vb_stmp((vb_i32)n);
    if (n) memcpy(sys.p, buf, 2 * n);
    vb_com_raise_disp(e.kind, (vb_i32)e.num, e.src ? vbs_of(e.src) : vb_stmp(0),
                      e.desc ? vbs_of(e.desc) : vb_stmp(0), sys, e.hfile ? vbs_of(e.hfile) : vb_stmp(0),
                      e.hfile != 0, (vb_i32)e.ctx);
    vb_release(m);
    if (hr == DISP_E_EXCEPTION && ei) {
        if (ei->bstrSource) ole.SysFreeString(ei->bstrSource);
        if (ei->bstrDescription) ole.SysFreeString(ei->bstrDescription);
        if (ei->bstrHelpFile) ole.SysFreeString(ei->bstrHelpFile);
        ei->bstrSource = ei->bstrDescription = ei->bstrHelpFile = 0;
    }
}

/* ---------------------------------------------------------------- vbvar <-> VARIANT */
static int to_variant(vbvar v, VARIANT *out);
static vbvar from_variant(VARIANT *in);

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

/* an array of the program as a SAFEARRAY (a copy) */
static SAFEARRAY *sa_of(vbarr *a, vb_i32 elemvt)
{
    VARTYPE et = (VARTYPE)(elemvt == VT_DISPATCH ? VT_DISPATCH : elemvt);
    if (!vt_esz(et) && et != VT_BSTR && et != VT_VARIANT && et != VT_DISPATCH) { vb_raise(458); return 0; }
    SAFEARRAYBOUND b[8];
    int nd = a ? a->nd : 0;
    for (int k = 0; k < nd; k++) { b[k].lLbound = a->lb[k]; b[k].cElements = (ULONG)(a->ub[k] - a->lb[k] + 1); }
    if (!nd) { b[0].lLbound = 0; b[0].cElements = 0; nd = 1; }
    SAFEARRAY *sa = ole.SafeArrayCreate(et, (UINT)nd, b);
    if (!sa) { vb_raise(7); return 0; }
    if (!a || !a->nd || !a->n) return sa;
    char *data = 0;
    if (FAILED(ole.SafeArrayAccessData(sa, (void **)&data))) { ole.SafeArrayDestroy(sa); vb_raise(7); return 0; }
    for (vb_i32 i = 0; i < a->n; i++) {
        void *e = vb_aelem_lin(a, i);
        if (et == VT_VARIANT) to_variant(*(vbvar *)e, (VARIANT *)data + i);
        else if (et == VT_BSTR) ((BSTR *)data)[i] = bstr_of(*(vbs *)e);
        else if (et == VT_DISPATCH) {
            vbobj o = *(vbobj *)e;
            IDispatch *d = 0;
            if (o) {
                VARIANT t; ole.VariantInit(&t);
                to_variant(vb_v_obj(o), &t);
                d = t.vt == VT_DISPATCH ? t.pdispVal : 0;
            }
            ((IDispatch **)data)[i] = d;
        } else memcpy(data + (size_t)i * vt_esz(et), e, (size_t)vt_esz(et));
    }
    ole.SafeArrayUnaccessData(sa);
    return sa;
}

/* a SAFEARRAY as a Variant of the program holding a copy (a temporary) */
static vbvar arr_of(SAFEARRAY *sa, VARTYPE et)
{
    if (!sa) {                                  /* an array without dimensions (VB6: String() whose UBound is error 9) */
        vbvar r = vb_v_empty();
        if (et == VT_UNKNOWN) et = VT_DISPATCH;
        if (et == VT_VARIANT || et == VT_BSTR || et == VT_DISPATCH || vt_esz(et)) { r.vt = (vb_u16)(VT_ARRAY | et); r.u.a = vb_atmp(); }
        return r;
    }
    UINT nd = ole.SafeArrayGetDim(sa);
    if (nd < 1 || nd > 8) { vb_raise(458); return vb_v_empty(); }
    if (et == VT_UNKNOWN) et = VT_DISPATCH;
    vb_i32 kind = et == VT_VARIANT ? VBA_VAR : et == VT_BSTR ? VBA_STR : et == VT_DISPATCH ? VBA_OBJ : VBA_PLAIN;
    vb_i32 esz = et == VT_VARIANT ? (vb_i32)sizeof(vbvar) : et == VT_BSTR ? (vb_i32)sizeof(vbs) :
                 et == VT_DISPATCH ? (vb_i32)sizeof(vbobj) : vt_esz(et);
    if (!esz) { vb_raise(458); return vb_v_empty(); }
    LONG lb[8], ub[8];
    int none = 0;
    for (UINT k = 0; k < nd; k++) {
        ole.SafeArrayGetLBound(sa, k + 1, &lb[k]); ole.SafeArrayGetUBound(sa, k + 1, &ub[k]);
        if (ub[k] < lb[k]) none = 1;
    }
    vbarr a; memset(&a, 0, sizeof a);
    if (none) {                                 /* no elements (XMLHTTP responseBody of a HEAD): LBound 0, UBound -1, as VB6
                                                   (oracle f_xmlhttp "body Byte() 8209 0 from 0") */
        vb_aempty(&a, esz, kind);
        a.lb[0] = lb[0]; a.ub[0] = lb[0] - 1;
        vbvar r = vb_v_arr(&a, et == VT_DISPATCH ? VT_DISPATCH : et);
        vb_afree(&a);
        return r;
    }
    switch (nd) {                               /* (vb_adim takes the bounds as arguments) */
    case 1: vb_adim(&a, esz, kind, 0, 1, lb[0], ub[0]); break;
    case 2: vb_adim(&a, esz, kind, 0, 2, lb[0], ub[0], lb[1], ub[1]); break;
    case 3: vb_adim(&a, esz, kind, 0, 3, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2]); break;
    case 4: vb_adim(&a, esz, kind, 0, 4, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2], lb[3], ub[3]); break;
    default: vb_raise(458); return vb_v_empty();
    }
    if (vb_errpend) return vb_v_empty();
    char *data = 0;
    if (a.n && SUCCEEDED(ole.SafeArrayAccessData(sa, (void **)&data))) {
        vb_i32 m = vb_mark();
        for (vb_i32 i = 0; i < a.n; i++) {
            void *e = vb_aelem_lin(&a, i);
            if (et == VT_VARIANT) vb_vset((vbvar *)e, from_variant((VARIANT *)data + i));
            else if (et == VT_BSTR) vb_sset((vbs *)e, vbs_of(((BSTR *)data)[i]));
            else if (et == VT_DISPATCH) vb_oset((vbobj *)e, rcw_of(((IUnknown **)data)[i]));
            else memcpy(e, data + (size_t)i * esz, (size_t)esz);
        }
        vb_release(m);
        ole.SafeArrayUnaccessData(sa);
    }
    vbvar r = vb_v_arr(&a, et == VT_DISPATCH ? VT_DISPATCH : et);
    vb_afree(&a);
    return r;
}

/* a value of the program as a VARIANT the caller owns (VariantClear) */
static int to_variant(vbvar v, VARIANT *out)
{
    ole.VariantInit(out);
    if (v.vt & VT_ARRAY) {
        if (!v.u.a || !v.u.a->nd) {             /* (Dim a() As Long never ReDim'd: no SAFEARRAY, as VB6 passes it) */
            out->vt = (VARTYPE)(VT_ARRAY | (v.vt & ~VT_ARRAY)); out->parray = 0;
            return 1;
        }
        SAFEARRAY *sa = sa_of(v.u.a, v.vt & ~VT_ARRAY);
        if (!sa) return 0;
        out->vt = (VARTYPE)(VT_ARRAY | (v.vt & ~VT_ARRAY)); out->parray = sa;
        return 1;
    }
    switch (v.vt) {
    case VT_EMPTY: case VT_NULL: out->vt = v.vt; return 1;
    case VT_I2: out->vt = VT_I2; out->iVal = v.u.i; return 1;
    case VT_I4: out->vt = VT_I4; out->lVal = v.u.l; return 1;
    case VT_R4: out->vt = VT_R4; out->fltVal = v.u.f; return 1;
    case VT_R8: out->vt = VT_R8; out->dblVal = v.u.d; return 1;
    case VT_CY: out->vt = VT_CY; out->cyVal.int64 = v.u.cy; return 1;
    case VT_I8: out->vt = VT_I8; out->llVal = v.u.ll; return 1;
    case VT_DATE: out->vt = VT_DATE; out->date = v.u.d; return 1;
    case VT_BOOL: out->vt = VT_BOOL; out->boolVal = v.u.i ? VARIANT_TRUE : VARIANT_FALSE; return 1;
    case VT_UI1: out->vt = VT_UI1; out->bVal = v.u.b; return 1;
    case VT_ERROR: out->vt = VT_ERROR; out->scode = v.u.l; return 1;
    case VT_BSTR: out->vt = VT_BSTR; out->bstrVal = bstr_of(v.u.s); return 1;
    case VT_DECIMAL:
        out->decVal.scale = (BYTE)(v.pad & 0xFF); out->decVal.sign = (v.pad & 0x8000) ? DECIMAL_NEG : 0;
        out->decVal.Hi32 = v.u.dec.hi; out->decVal.Lo64 = ((ULONGLONG)v.u.dec.mid << 32) | v.u.dec.lo;
        out->vt = VT_DECIMAL;                   /* (after the fields: vt shares its bytes with wReserved) */
        return 1;
    case VT_DISPATCH: {
        vbobj o = vb_oid(v.u.o);
        out->vt = VT_DISPATCH; out->pdispVal = 0;
        if (!o) return 1;
        if (vb_is_com(o)) {
            comobj *c = (comobj *)o;
            if (c->disp) { out->pdispVal = c->disp; IDispatch_AddRef(c->disp); }
            else { out->vt = VT_UNKNOWN; out->punkVal = c->unk; IUnknown_AddRef(c->unk); }
            return 1;
        }
        out->pdispVal = ccw_default(o);         /* an object of the program: its wrapper */
        return out->pdispVal != 0;
    }
    }
    if (vb_vt_raw(v.vt)) { out->vt = v.vt; memcpy(&out->llVal, &v.u.ll, 8); return 1; }   /* (from_variant: as it came) */
    vb_raise(458);                              /* Variable uses an Automation type not supported (a Type) */
    return 0;
}

/* a VARIANT as a value of the program (a temporary); VT_BYREF followed */
static vbvar from_variant(VARIANT *in)
{
    if (in->vt == (VT_BYREF | VT_VARIANT))      /* (IE: PostData of BeforeNavigate2 is a Variant of a Variant: */
        return in->pvarVal ? from_variant(in->pvarVal) : vb_v_empty();   /* VariantCopyInd refuses it) */
    VARIANT tmp; ole.VariantInit(&tmp);
    if (in->vt & VT_BYREF) {
        HRESULT chr = ole.VariantCopyInd(&tmp, in);
        if (FAILED(chr)) {
            if (getenv("VBRT_TRACE"))
                fprintf(stderr, "com: VariantCopyInd of a VARIANT of type %#x (%04x %04x %04x) %p: %#lx (458)\n",
                        (unsigned)in->vt, (unsigned)in->wReserved1, (unsigned)in->wReserved2, (unsigned)in->wReserved3,
                        in->byref, (unsigned long)chr);
            vb_raise(458); return vb_v_empty();
        }
        vbvar r = from_variant(&tmp);
        ole.VariantClear(&tmp);
        return r;
    }
    if (in->vt & VT_ARRAY) return arr_of(in->parray, (VARTYPE)(in->vt & VT_TYPEMASK));
    switch (in->vt) {
    case VT_EMPTY: return vb_v_empty();
    case VT_NULL: return vb_v_null();
    case VT_I2: return vb_v_i(in->iVal);
    case VT_I4: return vb_v_l(in->lVal);
    case VT_INT: return vb_v_l(in->intVal);
    case VT_R4: return vb_v_f(in->fltVal);
    case VT_R8: return vb_v_d(in->dblVal);
    case VT_CY: return vb_v_c(in->cyVal.int64);
    case VT_DATE: return vb_v_date(in->date);
    case VT_BOOL: return vb_v_bool(in->boolVal ? -1 : 0);
    case VT_UI1: return vb_v_byte(in->bVal);
    case VT_I1: return vb_v_i(in->cVal);
    case VT_UI2: return vb_v_l(in->uiVal);
    case VT_UI4: case VT_UINT: return in->ulVal <= 0x7FFFFFFFu ? vb_v_l((vb_i32)in->ulVal) : vb_v_d((double)in->ulVal);
    case VT_I8: return vb_v_ll(in->llVal);   /* (a LongLong: Phase 20.14) */
    case VT_UI8: { vbvar r = vb_v_empty(); r.vt = VT_UI8; r.u.ll = (vb_i64)in->ullVal; return r; }   /* (kept: a use is
                                                 458, as VB6 - MSMQ's BytesInQueue, Phase 67) */
    case VT_ERROR: { vbvar r = vb_v_empty(); r.vt = VT_ERROR; r.u.l = in->scode; return r; }
    case VT_BSTR: return vb_v_s(vbs_of(in->bstrVal));
    case VT_DECIMAL: {
        vbvar r = vb_v_empty();
        r.vt = VT_DECIMAL; r.pad = (vb_u16)(in->decVal.scale | ((in->decVal.sign & DECIMAL_NEG) ? 0x8000 : 0));
        r.u.dec.hi = in->decVal.Hi32; r.u.dec.lo = (vb_u32)in->decVal.Lo64; r.u.dec.mid = (vb_u32)(in->decVal.Lo64 >> 32);
        return r;
    }
    case VT_DISPATCH: return vb_v_obj(rcw_of((IUnknown *)in->pdispVal));
    case VT_UNKNOWN: return vb_v_obj(rcw_of(in->punkVal));
    case VT_VOID: case VT_HRESULT: case VT_VARIANT:   /* the result of a Sub some servers write: ServerXMLHTTP's
                                                         setOption gives VT_VARIANT (Win7, f_xmlhttp); VB6 no error */
        return vb_v_empty();
    }
    if (vb_vt_raw(in->vt)) {                    /* VT_LPWSTR of a PROPVARIANT ...: kept as it is (VB6), for a DLL */
        vbvar r = vb_v_empty(); r.vt = in->vt; memcpy(&r.u.ll, &in->llVal, 8);
        return r;
    }
    if (getenv("VBRT_TRACE")) fprintf(stderr, "com: a VARIANT of type %d (458)\n", (int)in->vt);
    vb_raise(458);
    return vb_v_empty();
}
/* (ocxsrv.c: the properties and the Ambient of an ActiveX control of an .ocx, Phase 21.7) */
vbvar vb_com_from_variant(void *var) { ole_load(); return from_variant((VARIANT *)var); }
int vb_com_to_variant(vbvar v, void *var) { ole_load(); return to_variant(v, (VARIANT *)var); }
/* (Phase 59b) the Variants of an array of the program as VARIANTs of 16 bytes (VB6's memory of the array), for a
   procedure of Windows given the VarPtr of one of them inside a record (dll.c vb_ptr_layout_rw: wqweto's cWebView2,
   IDispatch::Invoke with DISPPARAMS.rgvarg = VarPtr(aRev(0)) - the 24-byte Variants of the runtime were read as
   VARIANTs, JavaScript got null arguments); back into the array afterwards what the procedure changed */
typedef struct { VARIANT *v, *was; vbvar *dst; int n; } varr_copy;
void *vb_com_varr_in(vbvar *src, int n, void **base)
{
    varr_copy *c = (varr_copy *)calloc(1, sizeof *c);
    if (!c || !ole_load()) { free(c); return 0; }
    c->v = (VARIANT *)calloc((size_t)n, sizeof(VARIANT));
    c->was = (VARIANT *)calloc((size_t)n, sizeof(VARIANT));
    if (!c->v || !c->was) { free(c->v); free(c->was); free(c); return 0; }
    c->dst = src; c->n = n;
    for (int i = 0; i < n; i++) {
        ole.VariantInit(&c->v[i]);
        if (!to_variant(src[i], &c->v[i])) ole.VariantInit(&c->v[i]);
        c->was[i] = c->v[i];
    }
    *base = c->v;
    return c;
}
void vb_com_varr_out(void *h)
{
    varr_copy *c = (varr_copy *)h;
    if (!c) return;
    for (int i = 0; i < c->n; i++) {
        if (memcmp(&c->v[i], &c->was[i], sizeof(VARIANT))) vb_vset(&c->dst[i], from_variant(&c->v[i]));
        ole.VariantClear(&c->v[i]);
    }
    free(c->v); free(c->was); free(c);
}

/* ---------------------------------------------------------------- late binding through IDispatch */
/* the DISPID of a name: IDispatch::GetIDsOfNames at every call, as VB6 does (no cache: an object may answer a name
   otherwise from one call to the next - IDispatchEx / expando objects of JScript and of the DOM of Internet Explorer -
   and it sees every name; oracle DEV-COM438b c_case) */
/* Phase 61: an object of Internet Explorer's MSHTML (its class in the Microsoft HTML Object Library): the DISPIDs of
   its class's default interface, as VB6's early binding calls it (the elements of a DHTML page: Button1.click is
   the method, Div1.style the native style, document.all MSHTML's collection) - IE 9 and later answer
   GetIDsOfNames with the names of their JavaScript side (click: a function object, style and all: JScript's) */
static ITypeInfo *mshtml_dti(comobj *c)
{
    if (c->dti_tried) return c->dti;
    c->dti_tried = 1;
    static const GUID lib = { 0x3050F1C5, 0x98B5, 0x11CF, { 0xBB, 0x82, 0x00, 0xAA, 0x00, 0xBD, 0xCE, 0x0B } };
    IProvideClassInfo *pci = 0;
    ITypeInfo *ct = 0;
    if (FAILED(IUnknown_QueryInterface(c->unk, &g_IID_IProvideClassInfo, (void **)&pci)) || !pci) return 0;
    if (FAILED(IProvideClassInfo_GetClassInfo(pci, &ct))) ct = 0;
    IProvideClassInfo_Release(pci);
    if (!ct) return 0;
    ITypeLib *tl = 0; UINT ix = 0; TLIBATTR *la = 0; int ms = 0;
    if (SUCCEEDED(ITypeInfo_GetContainingTypeLib(ct, &tl, &ix)) && tl) {
        if (SUCCEEDED(ITypeLib_GetLibAttr(tl, &la)) && la) { ms = IsEqualGUID(&la->guid, &lib); ITypeLib_ReleaseTLibAttr(tl, la); }
        ITypeLib_Release(tl);
    }
    TYPEATTR *ta = 0;
    if (ms && SUCCEEDED(ITypeInfo_GetTypeAttr(ct, &ta)) && ta) {
        for (UINT i = 0; i < ta->cImplTypes && !c->dti; i++) {
            INT fl = 0; HREFTYPE h;
            if (FAILED(ITypeInfo_GetImplTypeFlags(ct, i, &fl)) || !(fl & IMPLTYPEFLAG_FDEFAULT) || (fl & IMPLTYPEFLAG_FSOURCE)) continue;
            if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(ct, i, &h))) ITypeInfo_GetRefTypeInfo(ct, h, &c->dti);
        }
        ITypeInfo_ReleaseTypeAttr(ct, ta);
    }
    ITypeInfo_Release(ct);
    if (c->dti && SUCCEEDED(ITypeInfo_GetTypeAttr(c->dti, &ta)) && ta) {
        /* the object through that interface (its IID: DispHTMLDivElement ...), as VB6's early binding has it: IE 9 and
           later give this one the native objects (style: DispHTMLStyle), the object's own IDispatch JScript's */
        IDispatch *d = 0;
        if (SUCCEEDED(IUnknown_QueryInterface(c->unk, &ta->guid, (void **)&d)) && d) {
            if (c->disp) IDispatch_Release(c->disp);
            c->disp = d;
        }
        ITypeInfo_ReleaseTypeAttr(c->dti, ta);
    }
    return c->dti;
}

static DISPID com_dispid(comobj *c, const char *name, HRESULT *hr)
{
    *hr = S_OK;
    if (!*name) return DISPID_VALUE;
    WCHAR w[256];
    int n = MultiByteToWideChar(CP_UTF8, 0, name, -1, w, 256);
    if (n <= 0) { *hr = DISP_E_UNKNOWNNAME; return DISPID_UNKNOWN; }
    LPOLESTR names[1] = { w };
    DISPID id = DISPID_UNKNOWN;
    ITypeInfo *dti = mshtml_dti(c);
    if (dti && SUCCEEDED(ITypeInfo_GetIDsOfNames(dti, names, 1, &id)) && id != DISPID_UNKNOWN) return id;
    *hr = IDispatch_GetIDsOfNames(c->disp, &g_IID_NULL, names, 1, LOCALE_USER_DEFAULT, &id);
    if (FAILED(*hr)) return DISPID_UNKNOWN;
    return id;
}

/* the parameters of a member that are ByRef (bit i: the i-th argument), from the type information of the object;
   (unsigned)-1: not known (no type information, or not that member) */
static unsigned byref_mask(comobj *c, DISPID id, WORD flags, vb_i32 argc, unsigned *vmask, VARTYPE *pt)
{
    *vmask = 0;
    memset(pt, 0, sizeof(VARTYPE) * 32);
    for (int i = 0; i < c->nrefs; i++)
        if (c->refs[i].id == id && c->refs[i].flags == flags && c->refs[i].argc == argc) { *vmask = c->refs[i].vmask; memcpy(pt, c->refs[i].pt, sizeof(VARTYPE) * 32); return c->refs[i].mask; }
    if (!c->ti_tried) {
        c->ti_tried = 1;
        if (FAILED(IDispatch_GetTypeInfo(c->disp, 0, LOCALE_USER_DEFAULT, &c->ti))) c->ti = 0;
    }
    unsigned mask = (unsigned)-1;
    TYPEATTR *ta = 0;
    if (c->ti && SUCCEEDED(ITypeInfo_GetTypeAttr(c->ti, &ta)) && ta) {
        INVOKEKIND want = (flags & DISPATCH_PROPERTYPUTREF) ? INVOKE_PROPERTYPUTREF : (flags & DISPATCH_PROPERTYPUT)
                          ? INVOKE_PROPERTYPUT : 0;
        for (UINT k = 0; k < ta->cFuncs && mask == (unsigned)-1; k++) {
            FUNCDESC *fd = 0;
            if (FAILED(ITypeInfo_GetFuncDesc(c->ti, k, &fd)) || !fd) continue;
            int match = fd->memid == id && (want ? fd->invkind == want
                                                 : (fd->invkind == INVOKE_FUNC || fd->invkind == INVOKE_PROPERTYGET));
            if (match) {
                mask = 0;
                for (SHORT p = 0, n = 0; p < fd->cParams && n < argc && n < 32; p++) {
                    ELEMDESC *e = &fd->lprgelemdescParam[p];
                    if (e->paramdesc.wParamFlags & (PARAMFLAG_FLCID | PARAMFLAG_FRETVAL)) continue;
                    VARTYPE vt = e->tdesc.vt;
                    int ref = (e->paramdesc.wParamFlags & PARAMFLAG_FOUT) || (vt == VT_PTR && e->tdesc.lptdesc &&
                              e->tdesc.lptdesc->vt != VT_USERDEFINED) || (vt == VT_PTR && e->tdesc.lptdesc &&
                              e->tdesc.lptdesc->vt == VT_PTR);
                    if (ref) mask |= 1u << n;
                    if (vt == VT_PTR && e->tdesc.lptdesc) pt[n] = e->tdesc.lptdesc->vt;   /* (its type: Phase 62b) */
                    if (vt == VT_PTR && e->tdesc.lptdesc && e->tdesc.lptdesc->vt == VT_VARIANT) *vmask |= 1u << n;
                    n++;
                }
            }
            ITypeInfo_ReleaseFuncDesc(c->ti, fd);
        }
        ITypeInfo_ReleaseTypeAttr(c->ti, ta);
    }
    void *nt = realloc(c->refs, sizeof *c->refs * (size_t)(c->nrefs + 1));
    if (nt) { c->refs = nt; c->refs[c->nrefs].id = id; c->refs[c->nrefs].flags = flags; c->refs[c->nrefs].argc = argc;
              c->refs[c->nrefs].mask = mask; c->refs[c->nrefs].vmask = *vmask; memcpy(c->refs[c->nrefs].pt, pt, sizeof(VARTYPE) * 32); c->nrefs++; }
    return mask;
}

/* the variables the arguments came from get what the server wrote in them (ByRef). An argument goes ByRef as VB6
   passes it: the type information says which parameters are ByRef; without it, every value goes by reference with
   its own type (VT_BYREF | VT_BSTR ...), as VB6 passes a variable */
/* the names of a member and of its interface from the type information (for the text of an error) */
static void com_names(comobj *c, DISPID id, WCHAR *m, WCHAR *o, int cap)
{
    if (!c->ti_tried) {
        c->ti_tried = 1;
        if (FAILED(IDispatch_GetTypeInfo(c->disp, 0, LOCALE_USER_DEFAULT, &c->ti))) c->ti = 0;
    }
    if (!c->ti) return;
    BSTR b = 0;
    if (SUCCEEDED(ITypeInfo_GetDocumentation(c->ti, id, &b, 0, 0, 0)) && b) {
        wcsncpy(m, b, (size_t)cap - 1); m[cap - 1] = 0; ole.SysFreeString(b);
    }
    b = 0;
    if (SUCCEEDED(ITypeInfo_GetDocumentation(c->ti, MEMBERID_NIL, &b, 0, 0, 0)) && b) {
        wcsncpy(o, b, (size_t)cap - 1); o[cap - 1] = 0; ole.SysFreeString(b);
    }
}

/* ---------------------------------------------------------------- (Phase 62c) the Err object a component made with
 * VB6 shares with its host. In VB6 a program and the .ocx / .dll it loads use one Err object (msvbvm60's, per
 * thread): the control's own On Error code leaves Err.Number 9 after vbaListView6's ListItems.Exists("K9"), and the
 * program reads 9 (oracle DEV-62b/x62e "items ... 9"). Here the program's Err is the runtime's, so around a call of a
 * method of an object whose code is in such a module (its vtable is in a module that imports MSVBVM60.DLL, loaded in
 * this process) the two are kept in step: before the call msvbvm60's Err is cleared when the program's is 0 (Err.Clear
 * of the program clears the shared one in VB6); after it, what the call left in msvbvm60's Err (rtcErrObj, the Err of
 * that runtime: Number, Source, Description) goes into the program's Err - only when the call changed it. */
static int vb6_module(const void *code)
{
    static struct { HMODULE m; int vb6; } seen[16];
    static int nseen;
    HMODULE m = 0;
    if (!code || !GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                     (LPCSTR)code, &m) || !m)
        return 0;
    for (int i = 0; i < nseen; i++) if (seen[i].m == m) return seen[i].vb6;
    int vb6 = 0;
    const unsigned char *b = (const unsigned char *)m;
    const IMAGE_DOS_HEADER *dh = (const IMAGE_DOS_HEADER *)b;
    if (dh->e_magic == IMAGE_DOS_SIGNATURE) {
        const IMAGE_NT_HEADERS *nh = (const IMAGE_NT_HEADERS *)(b + dh->e_lfanew);
        const IMAGE_DATA_DIRECTORY *dd = &nh->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        if (nh->Signature == IMAGE_NT_SIGNATURE && dd->VirtualAddress && dd->Size) {
            const IMAGE_IMPORT_DESCRIPTOR *id = (const IMAGE_IMPORT_DESCRIPTOR *)(b + dd->VirtualAddress);
            for (; id->Name && !vb6; id++) vb6 = !lstrcmpiA((const char *)(b + id->Name), "MSVBVM60.DLL");
        }
    }
    if (nseen < 16) { seen[nseen].m = m; seen[nseen].vb6 = vb6; nseen++; }
    return vb6;
}
static IDispatch *vb6_errobj(DISPID *num)
{
    HMODULE vm = GetModuleHandleA("msvbvm60.dll");
    if (!vm) return 0;
    static IUnknown *(WINAPI *errobj)(void);
    if (!errobj) { FARPROC f = GetProcAddress(vm, "rtcErrObj"); memcpy(&errobj, &f, sizeof f); }
    IUnknown *u = errobj ? errobj() : 0;       /* (no reference of its own: VB6's code takes one with __vbaObjSet) */
    IDispatch *d = 0;
    if (!u || FAILED(IUnknown_QueryInterface(u, &g_IID_IDispatch, (void **)&d)) || !d) return 0;
    LPOLESTR nm = L"Number";
    if (FAILED(IDispatch_GetIDsOfNames(d, &g_IID_NULL, &nm, 1, LOCALE_USER_DEFAULT, num))) { IDispatch_Release(d); return 0; }
    return d;
}
static int vb6_err_get(IDispatch *e, DISPID id, VARIANT *out)
{
    DISPPARAMS dp = { 0, 0, 0, 0 };
    ole.VariantInit(out);
    return SUCCEEDED(IDispatch_Invoke(e, id, &g_IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYGET, &dp, out, 0, 0));
}
static vb_i32 vb6_err_number(IDispatch *e, DISPID num)
{
    VARIANT v;
    if (!vb6_err_get(e, num, &v)) return 0;
    vb_i32 n = v.vt == VT_I4 ? v.lVal : v.vt == VT_I2 ? v.iVal : 0;
    ole.VariantClear(&v);
    return n;
}
static vbs vb6_err_text(IDispatch *e, const wchar_t *name)
{
    LPOLESTR nm = (LPOLESTR)name;
    DISPID id;
    VARIANT v;
    vbs s = vb_stmp(0);
    if (SUCCEEDED(IDispatch_GetIDsOfNames(e, &g_IID_NULL, &nm, 1, LOCALE_USER_DEFAULT, &id)) && vb6_err_get(e, id, &v)) {
        if (v.vt == VT_BSTR) s = vbs_of(v.bstrVal);
        ole.VariantClear(&v);
    }
    return s;
}
typedef struct { IDispatch *e; DISPID num; vb_i32 before; } vb6sync;
static void vb6_err_enter(const void *iface, vb6sync *x)
{
    x->e = 0;
    if (!iface || !GetModuleHandleA("msvbvm60.dll") || !vb6_module(*(void *const *)iface)) return;
    if (!(x->e = vb6_errobj(&x->num))) return;
    x->before = vb6_err_number(x->e, x->num);
    if (x->before && !vb_err_number()) {        /* the program's Err.Clear: the shared one too */
        LPOLESTR nm = L"Clear";
        DISPID cl;
        DISPPARAMS dp = { 0, 0, 0, 0 };
        if (SUCCEEDED(IDispatch_GetIDsOfNames(x->e, &g_IID_NULL, &nm, 1, LOCALE_USER_DEFAULT, &cl)))
            IDispatch_Invoke(x->e, cl, &g_IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD, &dp, 0, 0, 0);
        x->before = 0;
    }
}
static void vb6_err_leave(vb6sync *x)
{
    if (!x->e) return;
    vb_i32 n = vb6_err_number(x->e, x->num);
    if (n != x->before && !vb_errpend) {
        if (getenv("VBRT_TRACE")) fprintf(stderr, "com: msvbvm60's Err.Number %d -> %d (the program's Err)\n", (int)x->before, (int)n);
        vb_err_set_number(n);
        if (n) {
            vb_err_set_source(vb6_err_text(x->e, L"Source"));
            vb_err_set_description(vb6_err_text(x->e, L"Description"));
        }
    }
    IDispatch_Release(x->e);
    x->e = 0;
}

static vbvar com_invoke(comobj *c, DISPID id, WORD flags, vb_i32 argc, vbvar *argv, int byref)
{
    int early = com_early;                      /* (a call made by an event inside this one is not) */
    com_early = 0;
    int cbn = com_cbn;                          /* (CallByName) */
    com_cbn = 0;
    unsigned vmask = 0;
    VARTYPE pt[32];
    memset(pt, 0, sizeof pt);
    /* (Phase 65 part 2) a late-bound call of the program's code with variables among its arguments (cgen: vb_late_or,
       bit i of refs - argument i is a variable, of vars - a Variant variable): VB6's rule, whatever the type
       information says - a variable by reference with its own type (VT_BYREF | VT_VARIANT for a Variant, an Empty
       one too), anything else by value; a variable gets back what the server left in it (oracle DEV-65B: RaCli65b
       against VB6's server through Remote Automation and DCOM) */
    extern vb_u32 vb_late_refmask, vb_late_varmask;
    vb_u32 lrefs = 0, lvars = 0;
    if (argc > 0 && vb_late_refmask) { lrefs = vb_late_refmask; lvars = vb_late_varmask; vb_late_refmask = vb_late_varmask = 0; }
    int vb6rule = byref && lrefs && !early;
    unsigned mask = byref && !vb6rule ? byref_mask(c, id, flags, argc, &vmask, pt) : 0;
    VARIANT *vals = (VARIANT *)calloc((size_t)(argc ? argc : 1), sizeof(VARIANT));
    VARIANT *args = (VARIANT *)calloc((size_t)(argc ? argc : 1), sizeof(VARIANT));
    VARIANT *before = (VARIANT *)calloc((size_t)(argc ? argc : 1), sizeof(VARIANT));
    if (!vals || !args || !before) { free(vals); free(args); free(before); vb_raise(7); return vb_v_empty(); }
    vb_i32 ok = 1;
    for (vb_i32 i = 0; i < argc && ok; i++) {   /* rgvarg: the last argument first */
        VARIANT *a = &args[argc - 1 - i], *v = &vals[i];
        ok = to_variant(argv[i], v);
        if (!ok) break;
        if (vb6rule) {
            int isval = (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) && i == argc - 1;
            int isref = !isval && i < 32 && ((lrefs >> i) & 1), isvar = isref && ((lvars >> i) & 1);
            before[i] = *v;
            ole.VariantInit(a);
            if (isvar) { a->vt = VT_BYREF | VT_VARIANT; a->pvarVal = v; }
            else if (isref) {
                a->vt = (VARTYPE)(VT_BYREF | v->vt);
                if (v->vt == VT_DECIMAL) a->pdecVal = &v->decVal; else a->byref = &v->lVal;
            }
            else *a = *v;
            continue;
        }
        int pass_ref = byref && !(flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF) && i == argc - 1) &&
                       v->vt != VT_EMPTY && v->vt != VT_NULL && v->vt != VT_ERROR &&
                       (mask == (unsigned)-1 || (i < 32 && (mask >> i) & 1));
        if (pass_ref && i < 32 && pt[i] && pt[i] != v->vt && !(v->vt & VT_ARRAY) &&
            (pt[i] == VT_I2 || pt[i] == VT_I4 || pt[i] == VT_R4 || pt[i] == VT_R8 || pt[i] == VT_CY || pt[i] == VT_DATE ||
             pt[i] == VT_BSTR || pt[i] == VT_BOOL || pt[i] == VT_UI1)) {
            /* (Phase 62b) a ByRef parameter of another type (Width As Single of vbaListView6's Columns.Add given 1500):
               a temporary of its type, as VB6's early binding makes one - DispInvoke takes no other (80020005) */
            VARIANT cv; ole.VariantInit(&cv);
            if (SUCCEEDED(ole.VariantChangeType(&cv, v, 0, pt[i]))) { ole.VariantClear(v); *v = cv; }
        }
        before[i] = *v;                         /* (its bits: what the server changes is copied back) */
        int var_ref = byref && i < 32 && ((vmask >> i) & 1) && v->vt != VT_ERROR &&
                      !(flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF) && i == argc - 1);
        if (var_ref) {                          /* a VARIANT* parameter: the Variant itself, an Empty one too (VB6:
                                                   ExecWB's pvaOut, oracle DEV-34 w34) */
            ole.VariantInit(a);
            a->vt = VT_BYREF | VT_VARIANT;
            a->pvarVal = v;
        }
        else if (pass_ref) {
            ole.VariantInit(a);
            a->vt = (VARTYPE)(VT_BYREF | v->vt);
            if (v->vt == VT_DECIMAL) a->pdecVal = &v->decVal;
            else a->byref = &v->lVal;           /* (every value of the union starts there; an array: &parray) */
        }
        else *a = *v;                           /* (a copy of the bits: vals keeps the ownership) */
    }
    if (!ok) {
        for (vb_i32 i = 0; i < argc; i++) ole.VariantClear(&vals[i]);
        free(vals); free(args); free(before);
        return vb_v_empty();
    }
    DISPID put = DISPID_PROPERTYPUT;
    DISPPARAMS dp = { args, 0, (UINT)argc, 0 };
    if (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) { dp.rgdispidNamedArgs = &put; dp.cNamedArgs = 1; }
    VARIANT res; ole.VariantInit(&res);
    EXCEPINFO ei; memset(&ei, 0, sizeof ei);
    UINT argerr = 0;
    IDispatch_AddRef(c->disp);
    extern void vb_mts_trace(const char *fmt, ...);
    vb_mts_trace("com_invoke %p id %ld flags %d argc %d", (void *)c->disp, (long)id, (int)flags, (int)argc);
    vb6sync v6;                                 /* (Phase 62c: the Err of a component made with VB6) */
    vb6_err_enter(c->disp, &v6);
    HRESULT hr = IDispatch_Invoke(c->disp, id, &g_IID_NULL, LOCALE_USER_DEFAULT, flags, &dp,
                                  (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) ? 0 : &res, &ei, &argerr);
    if (hr == DISP_E_MEMBERNOTFOUND && (flags & DISPATCH_PROPERTYPUTREF)) {   /* Set of a property that has only Let */
        memset(&ei, 0, sizeof ei);
        hr = IDispatch_Invoke(c->disp, id, &g_IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYPUT, &dp, 0, &ei, &argerr);
    }
    COM_FNCLEX();                               /* (as after DispCallFunc: vb_com_call) */
    if (SUCCEEDED(hr)) vb6_err_leave(&v6); else if (v6.e) { IDispatch_Release(v6.e); v6.e = 0; }
    vb_mts_trace("com_invoke %p id %ld -> %08lx res %d", (void *)c->disp, (long)id, (unsigned long)hr, (int)res.vt);
    IDispatch_Release(c->disp);
    if (getenv("VBRT_TRACE")) {
        fprintf(stderr, "com: invoke id %ld flags %d argc %d [", (long)id, (int)flags, (int)argc);
        for (vb_i32 i = 0; i < argc; i++) fprintf(stderr, "%s%x", i ? " " : "", (unsigned)args[argc - 1 - i].vt);
        fprintf(stderr, "] -> %08lx res %x\n", (unsigned long)hr, (unsigned)res.vt);
    }
    vbvar r = vb_v_empty();
    if (FAILED(hr) && !early) raise_disp(hr, &ei, c->disp, id, cbn);   /* late binding: as VB6 (comerr.inc) */
    else if (FAILED(hr)) {                      /* an ActiveX control of a form, early bound in VB6: "Method 'GoForward'
                                                   of object 'IWebBrowser2' failed" without a text of the server */
        if (hr != DISP_E_EXCEPTION) ask_errorinfo(c->unk, &g_IID_IDispatch);
        WCHAR m[96] = L"~", o[96] = L"~", t[256];
        if (early) com_names(c, id, m, o, 96);
        _snwprintf(t, 256, L"Method '%ls' of object '%ls' failed", m, o);
        t[255] = 0;
        method_txt = t;
        RAISE_COM_AT(hr, hr == DISP_E_EXCEPTION ? &ei : 0);
        method_txt = 0;
    }
    else {
        r = from_variant(&res);
        if (res.vt == VT_I8) {                  /* (Phase 67 part 2) MSMQ's byte counts: VB6 cannot hold a VT_I8 - its
                                                   error 458 on their use (oracle DEV-67 m_late); others: LongLong */
            WCHAR mn[96] = L"", on[96] = L"";
            com_names(c, id, mn, on, 96);
            if (!_wcsnicmp(mn, L"BytesIn", 7) && !_wcsnicmp(on, L"IMSMQ", 5)) r.vt = VT_UI8;
        }
        /* ByRef: a value the server changed goes back into the argument (the caller copies it into the variable
           it came from); an argument left as it was is not touched (it may be a temporary of the caller) */
        if (vb6rule)                            /* (a variable: what the server left in it - a BSTR may be rewritten
                                                   in place, so not by its bits) */
            for (vb_i32 i = 0; i < argc && !vb_errpend; i++) {
                if (args[argc - 1 - i].vt & VT_BYREF) vb_vset(&argv[i], from_variant(&vals[i]));
            }
        else if (byref)
            for (vb_i32 i = 0; i < argc && !vb_errpend; i++)
                if ((args[argc - 1 - i].vt & VT_BYREF) && memcmp(&before[i], &vals[i], sizeof(VARIANT)))
                    vb_vset(&argv[i], from_variant(&vals[i]));
    }
    ole.VariantClear(&res);
    for (vb_i32 i = 0; i < argc; i++) ole.VariantClear(&vals[i]);
    free(vals); free(args); free(before);
    return r;
}

/* Phase 61: the result of a member of an MSHTML object whose type library gives it an interface (style: IHTMLStyle,
   all: IHTMLElementCollection ...): that interface of the object, as VB6's early binding takes it - IE 9 and later
   give JScript's object by IDispatch, its native object by QueryInterface (TypeName DispHTMLStyle, oracle DEV-61 t2);
   a member that gives an IDispatch (childNodes, children) keeps JScript's, as VB6's (JScriptTypeInfo) */
static vbvar mshtml_typed(comobj *c, DISPID id, vbvar r)
{
    if (!c->dti || r.vt != VT_DISPATCH || !r.u.o) return r;
    vbobj ro = vb_oid(r.u.o);
    if (!ro || ro->cls->fallback != com_member || !((comobj *)ro)->unk) return r;
    TYPEATTR *ta = 0;
    GUID want; int have = 0;
    if (FAILED(ITypeInfo_GetTypeAttr(c->dti, &ta)) || !ta) return r;
    for (UINT k = 0; k < ta->cFuncs && !have; k++) {
        FUNCDESC *fd = 0;
        if (FAILED(ITypeInfo_GetFuncDesc(c->dti, k, &fd)) || !fd) continue;
        if (fd->memid == id && (fd->invkind == INVOKE_FUNC || fd->invkind == INVOKE_PROPERTYGET)) {
            TYPEDESC *td = &fd->elemdescFunc.tdesc;
            if (td->vt == VT_PTR && td->lptdesc) td = td->lptdesc;
            ITypeInfo *rt = 0; TYPEATTR *ra = 0;
            if (td->vt == VT_USERDEFINED && SUCCEEDED(ITypeInfo_GetRefTypeInfo(c->dti, td->hreftype, &rt)) && rt) {
                if (SUCCEEDED(ITypeInfo_GetTypeAttr(rt, &ra)) && ra) {
                    if ((ra->typekind == TKIND_INTERFACE || ra->typekind == TKIND_DISPATCH) &&
                        !IsEqualGUID(&ra->guid, &g_IID_IDispatch) && !IsEqualGUID(&ra->guid, &g_IID_IUnknown)) {
                        want = ra->guid; have = 1;
                    }
                    ITypeInfo_ReleaseTypeAttr(rt, ra);
                }
                ITypeInfo_Release(rt);
            }
        }
        ITypeInfo_ReleaseFuncDesc(c->dti, fd);
    }
    ITypeInfo_ReleaseTypeAttr(c->dti, ta);
    if (!have) return r;
    IUnknown *p = 0;
    if (FAILED(IUnknown_QueryInterface(((comobj *)ro)->unk, &want, (void **)&p)) || !p) return r;
    vbobj n = rcw_of(p);
    IUnknown_Release(p);
    return n ? vb_v_obj(n) : r;
}

/* (Phase 62b) the number of parameters of a property get / method of the object's type information (without the
   retval and lcid ones), or -1 */
static int com_nparams(comobj *c, DISPID id)
{
    if (!c->ti_tried) {
        c->ti_tried = 1;
        if (FAILED(IDispatch_GetTypeInfo(c->disp, 0, LOCALE_USER_DEFAULT, &c->ti))) c->ti = 0;
    }
    int r = -1;
    TYPEATTR *ta = 0;
    if (!c->ti || FAILED(ITypeInfo_GetTypeAttr(c->ti, &ta)) || !ta) return -1;
    for (UINT k = 0; k < ta->cFuncs; k++) {
        FUNCDESC *fd = 0;
        if (FAILED(ITypeInfo_GetFuncDesc(c->ti, k, &fd)) || !fd) continue;
        if (fd->memid == id && (fd->invkind == INVOKE_FUNC || fd->invkind == INVOKE_PROPERTYGET)) {
            int n = 0;
            for (SHORT p = 0; p < fd->cParams; p++)
                if (!(fd->lprgelemdescParam[p].paramdesc.wParamFlags & (PARAMFLAG_FLCID | PARAMFLAG_FRETVAL))) n++;
            r = fd->cParamsOpt == -1 ? 99 : n;
        }
        ITypeInfo_ReleaseFuncDesc(c->ti, fd);
    }
    ITypeInfo_ReleaseTypeAttr(c->ti, ta);
    return r;
}
static vbvar com_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    comobj *c = (comobj *)o;
    *found = 1;
    if (!c->disp) { vb_raise(438); return vb_v_empty(); }
    HRESULT hr;
    DISPID id = com_dispid(c, name, &hr);
    if (FAILED(hr)) { int cbn = com_cbn; com_cbn = 0; raise_disp(hr, 0, c->disp, DISPID_UNKNOWN, cbn); return vb_v_empty(); }
    WORD flags = kind == VBM_LET ? DISPATCH_PROPERTYPUT : kind == VBM_SET ? DISPATCH_PROPERTYPUTREF
               : (WORD)(DISPATCH_METHOD | DISPATCH_PROPERTYGET);
    if (getenv("VBRT_TRACE")) fprintf(stderr, "com: member %s id %ld\n", name, (long)id);
    if (argc > 0 && !_stricmp(name, "send") && vb_typeof_iid(o, "{ED8C108D-4349-11D2-91A4-00C04F7969E8}")) {
        extern vbvar vb_xmlhttp_send_arg(vbvar v);   /* a DOMDocument of ours as the body (xmlhttp.c) */
        vbvar b = vb_xmlhttp_send_arg(argv[0]);
        if (vb_errpend) return vb_v_empty();
        if (b.vt != argv[0].vt) return com_invoke(c, id, flags, 1, &b, 0);
    }
    if (c->dti && (kind == VBM_GET || kind == VBM_METHOD))   /* (MSHTML: the native object, Phase 61) */
        return mshtml_typed(c, id, com_invoke(c, id, flags, argc, argv, 1));
    if (argc > 0 && (kind == VBM_GET || kind == VBM_METHOD) && com_nparams(c, id) == 0) {
        /* (Phase 62b) lvw.Columns(1) / ListItems("K3") of vbaListView6: a property of no parameters, the arguments
           for the default member of what it gives - as VB6 binds it from the type library */
        vbvar r = com_invoke(c, id, flags, 0, 0, 1);
        if (vb_errpend) return r;
        if (r.vt != VT_DISPATCH) { vb_raise(451); return vb_v_empty(); }   /* (VB6: RaCli65b Total(1), oracle DEV-65B) */
        if (!r.u.o) return r;
        return vb_late_o(r.u.o, "", kind, argc, argv);   /* (r: a temporary of the statement) */
    }
    return com_invoke(c, id, flags, argc, argv, 1);
}

/* named arguments (x.SaveAs FileName:="a.xls"): GetIDsOfNames of the member and of the names, the named ones first
   in rgvarg (as rgdispidNamedArgs), then the others from the last; by value. An unknown member: 438, an unknown
   name: 448 Named argument not found (VB6) */
vbvar vb_com_named(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn, const char *const *names)
{
    comobj *c = (comobj *)vb_oid(o);
    if (!c || !c->disp) { vb_raise(438); return vb_v_empty(); }
    if (kind == VBM_LET || kind == VBM_SET || nn > argc || nn < 1) { vb_raise(446); return vb_v_empty(); }
    LPOLESTR *w = (LPOLESTR *)calloc((size_t)nn + 1, sizeof *w);
    DISPID *ids = (DISPID *)calloc((size_t)nn + 1, sizeof *ids);
    VARIANT *vals = (VARIANT *)calloc((size_t)(argc ? argc : 1), sizeof(VARIANT));
    VARIANT *rg = (VARIANT *)calloc((size_t)(argc ? argc : 1), sizeof(VARIANT));
    vbvar r = vb_v_empty();
    if (!w || !ids || !vals || !rg) { vb_raise(7); goto out; }
    for (vb_i32 i = 0; i <= nn; i++) {
        const char *s = i ? names[i - 1] : name;
        int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, 0, 0);
        w[i] = (LPOLESTR)calloc((size_t)(n > 0 ? n : 1), sizeof(WCHAR));
        if (w[i]) MultiByteToWideChar(CP_UTF8, 0, s, -1, w[i], n);
    }
    HRESULT hr = IDispatch_GetIDsOfNames(c->disp, &g_IID_NULL, w, (UINT)nn + 1, LOCALE_USER_DEFAULT, ids);
    if (FAILED(hr)) {
        if (ids[0] == DISPID_UNKNOWN) raise_disp(hr, 0, c->disp, DISPID_UNKNOWN, 0);
        else vb_raise(448);                     /* Named argument not found */
        goto out;
    }
    for (vb_i32 i = 0; i < argc; i++) if (!to_variant(argv[i], &vals[i])) goto out;
    vb_i32 npos = argc - nn;
    for (vb_i32 k = 0; k < nn; k++) rg[k] = vals[npos + k];
    for (vb_i32 j = 0; j < npos; j++) rg[nn + j] = vals[npos - 1 - j];
    DISPPARAMS dp = { rg, ids + 1, (UINT)argc, (UINT)nn };
    VARIANT res; ole.VariantInit(&res);
    EXCEPINFO ei; memset(&ei, 0, sizeof ei);
    UINT argerr = 0;
    hr = IDispatch_Invoke(c->disp, ids[0], &g_IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD | DISPATCH_PROPERTYGET, &dp, &res, &ei, &argerr);
    if (FAILED(hr)) raise_disp(hr, &ei, c->disp, ids[0], 0);
    else r = from_variant(&res);
    ole.VariantClear(&res);
out:
    if (vals) for (vb_i32 i = 0; i < argc; i++) ole.VariantClear(&vals[i]);
    if (w) for (vb_i32 i = 0; i <= nn; i++) free(w[i]);
    free(w); free(ids); free(vals); free(rg);
    return r;
}

/* For Each: the items of _NewEnum, taken when the loop starts */
static vb_i32 com_each_count(vbobj o)
{
    comobj *c = (comobj *)o;
    each_free(c);
    if (!c->disp) { vb_raise(438); return 0; }
    DISPPARAMS dp = { 0, 0, 0, 0 };
    VARIANT res; ole.VariantInit(&res);
    EXCEPINFO ei; memset(&ei, 0, sizeof ei);
    HRESULT hr = IDispatch_Invoke(c->disp, DISPID_NEWENUM, &g_IID_NULL, LOCALE_USER_DEFAULT,
                                  DISPATCH_METHOD | DISPATCH_PROPERTYGET, &dp, &res, &ei, 0);
    if (FAILED(hr)) { raise_disp(hr, &ei, c->disp, DISPID_NEWENUM, 0); return 0; }
    IUnknown *u = res.vt == VT_UNKNOWN || res.vt == VT_DISPATCH ? res.punkVal : 0;
    IEnumVARIANT *en = 0;
    if (!u || FAILED(IUnknown_QueryInterface(u, &g_IID_IEnumVARIANT, (void **)&en)) || !en) {
        ole.VariantClear(&res); vb_raise(451); return 0;
    }
    ULONG cap = 0;
    for (;;) {
        VARIANT v; ole.VariantInit(&v);
        ULONG got = 0;
        if (IEnumVARIANT_Next(en, 1, &v, &got) != S_OK || got != 1) break;
        if (c->neach == cap) {
            cap = cap ? 2 * cap : 16;
            VARIANT *nv = (VARIANT *)realloc(c->each, sizeof(VARIANT) * cap);
            if (!nv) { ole.VariantClear(&v); break; }
            c->each = nv;
        }
        c->each[c->neach++] = v;
    }
    IEnumVARIANT_Release(en);
    ole.VariantClear(&res);
    return (vb_i32)c->neach;
}

static vbvar com_each_item(vbobj o, vb_i32 i)
{
    comobj *c = (comobj *)o;
    if (i < 0 || (ULONG)i >= c->neach) { vb_raise(9); return vb_v_empty(); }
    return from_variant(&c->each[i]);
}

/* did the procedure change a ByRef argument? (then, and only then, its value goes back: VB6) */
static int val_changed(vbvar a, vbvar b)
{
    if (a.vt != b.vt) return 1;
    if (a.vt == VT_BSTR) return a.u.s.len != b.u.s.len || (a.u.s.len && memcmp(a.u.s.p, b.u.s.p, 2 * (size_t)a.u.s.len));
    if (a.vt == VT_DISPATCH) return vb_oid(a.u.o) != vb_oid(b.u.o);
    if (a.vt & VT_ARRAY) return 1;
    if (a.vt == VT_DECIMAL) return a.pad != b.pad || memcmp(&a.u.dec, &b.u.dec, sizeof a.u.dec);
    if (a.vt == VT_RECORD) return 1;
    switch (a.vt) {
    case VT_I2: case VT_BOOL: return a.u.i != b.u.i;
    case VT_UI1: return a.u.b != b.u.b;
    case VT_I4: case VT_ERROR: return a.u.l != b.u.l;
    case VT_R4: return memcmp(&a.u.f, &b.u.f, sizeof a.u.f) != 0;
    case VT_R8: case VT_DATE: return memcmp(&a.u.d, &b.u.d, sizeof a.u.d) != 0;
    case VT_CY: return a.u.cy != b.u.cy;
    }
    return 0;
}

/* ---------------------------------------------------------------- the CCW: an object of the program for COM */
typedef struct tearoff {                        /* Implements Lib.IFace: the object as that interface */
    void *const *vtbl;
    struct ccw *owner;
    const vb_comvt *cv;
    struct tearoff *next;
} tearoff;
typedef struct ccw {
    const IDispatchVtbl *vtbl;
    LONG refs;
    vbobj obj;
    struct { char *name; } *names; int nnames;   /* DISPID n = names[n - 1] */
    struct ccw *next;
    tearoff *tears;
    IDispatch **sinks; int nsinks;              /* a COM server's: the clients connected to its events (cookie i + 1) */
    int pinned;                                 /* ObjPtr gave it out: it lives as long as the object (vb_objptr_own) */
    int pinit;                                  /* (Phase 67 part 2) Class_InitProperties not yet: below */
} ccw;
static ccw *ccws;                               /* one wrapper for each object */
#ifndef _WIN64
static const vb_comvt *app_iface(void);         /* (Phase 62c: App as VB6's _App) */
#endif
char *vb_com_stack_enter(unsigned long *tid);   /* (below: the stack of the client's thread) */
void vb_com_stack_leave(char *old, unsigned long tid);

static void StringFromGUID2_lb(REFIID g, WCHAR *out)
{
    swprintf(out, 64, L"{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", (unsigned long)g->Data1, g->Data2, g->Data3,
             g->Data4[0], g->Data4[1], g->Data4[2], g->Data4[3], g->Data4[4], g->Data4[5], g->Data4[6], g->Data4[7]);
}
static const vb_comvt dsrc_cv;                  /* (Phase 66: msdatsrc's DataSource of a data source class, below) */
static const vb_comvt coll6_cv;                 /* (vtable phase: a Collection as VBA's _Collection, below) */
static int is_coll6(vbobj o, REFIID riid)
{
    static const IID iid = { 0xA4C46780, 0x499F, 0x101B, { 0xBB, 0x78, 0x00, 0xAA, 0x00, 0x38, 0x3C, 0xBB } };
    return o && vb_typeof(o, &vb_cls_collection) && (!riid || IsEqualGUID(riid, &iid));
}
static const vb_comvt pstm_cv;                  /* (Phase 67 part 2: IPersistStream, below) */
static int pstm_wanted(vbobj o, REFIID riid);
static void pinit_fire(struct ccw *w);
static void dsrc_forget(vbobj o);
static int has_datamember(vbobj o)
{
    const vb_class *cl = o ? o->cls : 0;
    for (vb_i32 i = 0; cl && i < cl->nmembers; i++) if (!strcmp(cl->members[i].name, "lb_getdatamember")) return 1;
    return 0;
}
static HRESULT STDMETHODCALLTYPE ccw_qi(IDispatch *This, REFIID riid, void **pv)
{
    ccw *w = (ccw *)This;                       /* an interface of a type library the class Implements */
    const vb_comvt *const *cvs = w->obj->cls->comvts;
    /* a COM server's object: its IDispatch is that of its dual _Class (the DISPIDs of the type library) */
    int own = vb_com_own_default && cvs && cvs[0] && cvs[0]->dual && IsEqualGUID(riid, &g_IID_IDispatch);
    if (!own && (IsEqualGUID(riid, &g_IID_IUnknown) || IsEqualGUID(riid, &g_IID_IDispatch) || IsEqualGUID(riid, &g_IID_LbCcw))) {
        *pv = This; IDispatch_AddRef(This); return S_OK;
    }
    /* a Font / Picture of the program as stdole's Font / Picture (dispinterfaces: IFontDisp, IPictureDisp): a form of
       VB6 takes UCPage1.Font into a StdFont so (oracle DEV-21/axocx2 OcxCli3); its DISPIDs: STD_DISPIDS */
    static const IID iid_fontdisp = { 0xBEF6E003, 0xA874, 0x101A, { 0x8B, 0xBA, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } };
    static const IID iid_picdisp = { 0x7BF80981, 0xBF32, 0x101A, { 0x8B, 0xBB, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } };
    if (w->obj->cls->name && ((!strcmp(w->obj->cls->name, "Font") && IsEqualGUID(riid, &iid_fontdisp)) ||
                              (!strcmp(w->obj->cls->name, "Picture") && IsEqualGUID(riid, &iid_picdisp)))) {
        *pv = This; IDispatch_AddRef(This); return S_OK;
    }
    if (getenv("VBRT_TRACE") || getenv("LINBASIC_MTS_TRACE")) {
        WCHAR g[64]; char a[64];
        StringFromGUID2_lb(riid, g);
        WideCharToMultiByte(CP_UTF8, 0, g, -1, a, sizeof a, 0, 0);
        if (getenv("VBRT_TRACE")) fprintf(stderr, "com: QueryInterface %s of a %s\n", a, w->obj->cls->name);
        extern void vb_mts_trace(const char *fmt, ...);
        vb_mts_trace("ccw_qi %s of a %s", a, w->obj->cls->name);
    }
    static const IID iid_sei = { 0xDF0B3D60, 0x548F, 0x101B, { 0x8E, 0x65, 0x08, 0x00, 0x2B, 0x2B, 0xD1, 0x19 } };
    const vb_comvt *found = 0;
    if (vb_com_own_default && IsEqualGUID(riid, &iid_sei)) found = &sei_cv;   /* (a server's: ISupportErrorInfo) */
    if (own) found = cvs[0];
    if (!found && vb_com_own_default && (IsEqualGUID(riid, &iid_cpc_lb) || IsEqualGUID(riid, &iid_cp_lb))) {
        IID ei;                                 /* (a server's class with events: its connection point) */
        if (evt_iid(w->obj, &ei)) found = IsEqualGUID(riid, &iid_cpc_lb) ? &cpc_cv : &cp_cv;
    }
    static const IID iid_pci = { 0xB196B283, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };
    static const IID iid_pci2 = { 0xA6BC3AC0, 0xDBAA, 0x11CE, { 0x9D, 0xE3, 0x00, 0xAA, 0x00, 0x4B, 0xB8, 0x51 } };
    if (!found && vb_com_own_default && vb_com_classinfo_hook && (IsEqualGUID(riid, &iid_pci) || IsEqualGUID(riid, &iid_pci2)) &&
        !stdole_ti_kind(w->obj))
        found = &pci_cv;                        /* (a server's: IProvideClassInfo2; not of a Font / Picture) */
#ifndef _WIN64
    /* (Phase 62c) App as VB6's _App, for a component made with VB6 that takes it typed (app_iface below) */
    static const IID iid_app6 = { 0x33AD4F79, 0x6699, 0x11CF, { 0xB7, 0x0C, 0x00, 0xAA, 0x00, 0x60, 0xD3, 0x93 } };
    if (!found && IsEqualGUID(riid, &iid_app6) && w->obj == vb_oid(vb_app_obj())) found = app_iface();
#endif
    static const IID iid_dsrc = { 0x7C0FFAB3, 0xCD84, 0x11D0, { 0x94, 0x9A, 0x00, 0xA0, 0xC9, 0x11, 0x10, 0xED } };
    if (!found && IsEqualGUID(riid, &iid_dsrc) && has_datamember(w->obj)) found = &dsrc_cv;   /* (Phase 66) */
    if (!found && is_coll6(w->obj, riid)) found = &coll6_cv;   /* (vtable phase: a Collection as _Collection) */
    if (!found && pstm_wanted(w->obj, riid)) found = &pstm_cv;     /* (Phase 67 part 2: MSMQ's Body) */
    static const IID iid_enumv = { 0x00020404, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
    if (IsEqualGUID(riid, &iid_enumv)) {        /* For Each of a client over a Collection of ours */
        *pv = ccw_enum(w->obj);
        return *pv ? S_OK : E_NOINTERFACE;
    }
    for (int i = 0; !found && cvs && cvs[i]; i++) {
        WCHAR iw[64]; IID iid;
        if (MultiByteToWideChar(CP_UTF8, 0, cvs[i]->iid, -1, iw, 64) <= 0 || !ole_load() ||
            FAILED(ole.CLSIDFromString(iw, &iid)) || !IsEqualGUID(riid, &iid))
            continue;
        found = cvs[i];
    }
    if (found) {
        tearoff *t;
        for (t = w->tears; t; t = t->next) if (t->cv == found) break;
        if (!t) {
            t = (tearoff *)calloc(1, sizeof *t);
            if (!t) { *pv = 0; return E_OUTOFMEMORY; }
            t->vtbl = found->vtbl; t->owner = w; t->cv = found;
            t->next = w->tears; w->tears = t;
        }
        IDispatch_AddRef(This);
        *pv = t;
        return S_OK;
    }
    if (vb_com_qi_hook && vb_com_qi_hook(w->obj, This, riid, pv) == S_OK) return S_OK;   /* (an .ocx: ocxsrv.c) */
    *pv = 0; return E_NOINTERFACE;
}
/* a CCW holds the object while COM holds the CCW (refs > 0). One that ObjPtr gave out (pinned) stays when its count
   comes to 0 - the pointer a program keeps (a weak reference, a handler given to a DLL later) must stay valid as long
   as the object - and takes the object again with its next AddRef; it goes with the object (ccw_obj_gone) */
static ULONG STDMETHODCALLTYPE ccw_addref(IDispatch *This)
{
    ccw *w = (ccw *)This;
    LONG n = InterlockedIncrement(&w->refs);
    if (n == 1 && w->pinned) {
        vb_oaddref(w->obj);
        if (vb_com_ccw_count_hook) vb_com_ccw_count_hook(1);
    }
    return (ULONG)n;
}
static ULONG STDMETHODCALLTYPE ccw_release(IDispatch *This)
{
    ccw *w = (ccw *)This;
    LONG n = InterlockedDecrement(&w->refs);
    if (n) return (ULONG)n;
    if (w->pinned) {                            /* (ObjPtr's: kept; the object may go now, and the CCW with it) */
        vbobj o = w->obj;
        if (vb_com_ccw_count_hook) vb_com_ccw_count_hook(-1);
        vb_orelease(o);
        return 0;
    }
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);   /* (Class_Terminate may run) */
    for (ccw **pp = &ccws; *pp; pp = &(*pp)->next) if (*pp == w) { *pp = w->next; break; }
    for (int i = 0; i < w->nnames; i++) free(w->names[i].name);
    free(w->names);
    for (int i = 0; i < w->nsinks; i++) if (w->sinks[i]) IDispatch_Release(w->sinks[i]);
    free(w->sinks);
    while (w->tears) { tearoff *t = w->tears; w->tears = t->next; free(t); }
    vbobj o = w->obj;
    free(w);
    dsrc_forget(o);                             /* (the data members it gave: Phase 66) */
    if (vb_com_ccw_gone_hook) vb_com_ccw_gone_hook(o);   /* (an .ocx: the OLE state of the control goes) */
    vb_orelease(o);                             /* may run Class_Terminate */
    if (vb_com_ccw_count_hook) vb_com_ccw_count_hook(-1);
    vb_com_stack_leave(slim, stid);
    return 0;
}
/* the type information of an object of a COM server (comserver.c): its _Class in the server's type library */
void *(*vb_com_typeinfo_hook)(const char *iid);
static const char *ccw_own_iid(vbobj o)
{
    const vb_comvt *const *cvs = o->cls->comvts;
    return vb_com_typeinfo_hook && vb_com_own_default && cvs && cvs[0] && cvs[0]->dual ? cvs[0]->iid : 0;
}
/* a Font / Picture of the program: stdole's ITypeInfo of Font / Picture (TypeName of a client: "Font", oracle
   DEV-21/axocx2 OcxCli3) */
static int stdole_ti_kind(vbobj o)
{
    const char *n = o && o->cls ? o->cls->name : 0;
    return n && !strcmp(n, "Font") ? 1 : n && !strcmp(n, "Picture") ? 2 : 0;
}
static ITypeInfo *stdole_ti(vbobj o)
{
    static ITypeInfo *ti[2];
    const char *n = o && o->cls ? o->cls->name : 0;
    int k = n && !strcmp(n, "Font") ? 0 : n && !strcmp(n, "Picture") ? 1 : -1;
    if (k < 0) return 0;
    if (!ti[k]) {
        static const GUID lib = { 0x00020430, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
        static const IID ifs[2] = { { 0xBEF6E003, 0xA874, 0x101A, { 0x8B, 0xBA, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } },
                                    { 0x7BF80981, 0xBF32, 0x101A, { 0x8B, 0xBB, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } } };
        HMODULE m = LoadLibraryA("oleaut32.dll");
        HRESULT (WINAPI *lrt)(REFGUID, WORD, WORD, LCID, ITypeLib **) = 0;
        FARPROC f = m ? GetProcAddress(m, "LoadRegTypeLib") : 0;
        memcpy(&lrt, &f, sizeof f);
        ITypeLib *tl = 0;
        if (lrt && SUCCEEDED(lrt(&lib, 2, 0, 0, &tl)) && tl) {
            ITypeLib_GetTypeInfoOfGuid(tl, &ifs[k], &ti[k]);
            ITypeLib_Release(tl);
        }
    }
    if (ti[k]) ITypeInfo_AddRef(ti[k]);
    return ti[k];
}
#define LB_CTI_ALLOC(p, n) ole.SysAllocStringLen(p, n)
/* (Phase 59b) ITypeInfo2::GetFuncIndexOfMemId of the type information of an object of the program (ccwti.inc): the
   member of its class with the name of that DISPID (ccw_ids) and that kind - a Sub / Function INVOKE_FUNC, Property
   Get / Let / Set INVOKE_PROPERTYGET / PUT / PUTREF; its index the member's place in the class. WebView2's host objects
   call a member as a method only when it answers for INVOKE_FUNC */
static const char *std_dispid_name(const vb_class *cls, DISPID id);
static int ccw_fidx(IDispatch *d, MEMBERID m, INVOKEKIND k, UINT *index)
{
    ccw *w = (ccw *)d;
    vbobj o = w->obj;
    const vb_class *cls = o ? o->cls : 0;
    if (!cls) return 0;
    int base = std_dispid_name(cls, 2) ? 0x10000 : 0;
    if (m < base + 1 || m > base + w->nnames) return 0;
    const char *nm = w->names[m - base - 1].name;
    vb_i32 want = k == INVOKE_FUNC ? VBM_METHOD : k == INVOKE_PROPERTYGET ? VBM_GET : k == INVOKE_PROPERTYPUT ? VBM_LET
                : k == INVOKE_PROPERTYPUTREF ? VBM_SET : 0;
    int r = 0;
    for (vb_i32 i = 0; i < cls->nmembers && !r; i++)
        if ((cls->members[i].kind & want) && !strcmp(cls->members[i].name, nm)) { *index = (UINT)i; r = 1; }
    if (getenv("VBRT_TRACE")) { fprintf(stderr, "com: ccw GetFuncIndexOfMemId %s %d: %s\n", nm, (int)k, r ? "yes" : "no"); fflush(stderr); }
    return r;
}
#define LB_CTI_FIDX ccw_fidx
#include "ccwti.inc"
/* the type information: a COM server's class its _Class, a Font / Picture stdole's; any other object of the program
   one that gives its class's name (ccwti.inc: as VB6's objects - TypeName of VBScript, oracle DEV-COM438b insp) */
static HRESULT STDMETHODCALLTYPE ccw_tic(IDispatch *This, UINT *n)
{
    (void)This;
    *n = 1;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ccw_ti(IDispatch *This, UINT i, LCID l, ITypeInfo **t)
{
    (void)l;
    *t = 0;
    if (i != 0) return DISP_E_BADINDEX;
    if ((*t = stdole_ti(((ccw *)This)->obj)) != 0) return S_OK;
    const char *iid = ccw_own_iid(((ccw *)This)->obj);
    if (iid) { *t = (ITypeInfo *)vb_com_typeinfo_hook(iid); return *t ? S_OK : DISP_E_BADINDEX; }
    vbobj o = ((ccw *)This)->obj;
    if (o->main) o = o->main;
    *t = lb_cti_new(o->cls && o->cls->name ? o->cls->name : "Object", This);
    return *t ? S_OK : E_OUTOFMEMORY;
}
/* the DISPIDs of stdole's Font and Picture: a Font / Picture of the program given to COM is called with them (a form of
   VB6: UCPage1.Font.Charset, early bound, without GetIDsOfNames; oracle DEV-21/axocx2 OcxCli3) */
static const struct { const char *cls, *name; DISPID id; } STD_DISPIDS[] = {
    { "Font", "name", 0 }, { "Font", "size", 2 }, { "Font", "bold", 3 }, { "Font", "italic", 4 },
    { "Font", "underline", 5 }, { "Font", "strikethrough", 6 }, { "Font", "weight", 7 }, { "Font", "charset", 8 },
    { "Picture", "handle", 0 }, { "Picture", "hpal", 2 }, { "Picture", "type", 3 }, { "Picture", "width", 4 },
    { "Picture", "height", 5 },
};
static int std_dispid(const vb_class *cls, const char *name, DISPID *id)
{
    for (size_t i = 0; i < sizeof STD_DISPIDS / sizeof STD_DISPIDS[0]; i++)
        if (cls && cls->name && !strcmp(cls->name, STD_DISPIDS[i].cls) && !strcmp(name, STD_DISPIDS[i].name)) {
            *id = STD_DISPIDS[i].id; return 1;
        }
    return 0;
}
static const char *std_dispid_name(const vb_class *cls, DISPID id)
{
    for (size_t i = 0; i < sizeof STD_DISPIDS / sizeof STD_DISPIDS[0]; i++)
        if (cls && cls->name && !strcmp(cls->name, STD_DISPIDS[i].cls) && STD_DISPIDS[i].id == id) return STD_DISPIDS[i].name;
    return 0;
}
#define CCW_DYN 0x10000                         /* (the DISPIDs given by name: above those of stdole) */
static HRESULT STDMETHODCALLTYPE ccw_ids(IDispatch *This, REFIID riid, LPOLESTR *names, UINT n, LCID lcid, DISPID *ids)
{
    (void)riid; (void)lcid;
    ccw *w = (ccw *)This;
    HRESULT hr = S_OK;
    for (UINT k = 0; k < n; k++) {
        char nm[256];
        int len = WideCharToMultiByte(CP_UTF8, 0, names[k], -1, nm, sizeof nm, 0, 0);
        if (len <= 0) { ids[k] = DISPID_UNKNOWN; hr = DISP_E_UNKNOWNNAME; continue; }
        for (char *p = nm; *p; p++) *p = (char)tolower((unsigned char)*p);
        const vb_class *cls = w->obj->cls;
        if (k) {                                /* a named argument (Phase 65 part 2): a parameter of the member, a
                                                   DISPID of its own the call gives back by name (vb_late_on) */
            char m0[256];
            int ok = WideCharToMultiByte(CP_UTF8, 0, names[0], -1, m0, sizeof m0, 0, 0) > 0, known = 0, listed = 0;
            for (char *p = m0; ok && *p; p++) *p = (char)tolower((unsigned char)*p);
            for (vb_i32 i = 0; ok && i < cls->nmembers; i++) {
                const vb_member *mb = &cls->members[i];
                if (strcmp(mb->name, m0) || !mb->pnames) continue;
                listed = 1;
                size_t l = strlen(nm);
                for (const char *q = mb->pnames; *q; ) {
                    const char *e = strchr(q, ','); size_t ql = e ? (size_t)(e - q) : strlen(q);
                    if (ql == l && !strncmp(q, nm, l)) known = 1;
                    q += ql + (e ? 1 : 0);
                }
            }
            if (listed && !known) { ids[k] = DISPID_UNKNOWN; hr = DISP_E_UNKNOWNNAME; continue; }
        } else {
        int found = 0;
        DISPID sid;
        if (std_dispid(cls, nm, &sid)) { ids[k] = sid; continue; }
        for (vb_i32 i = 0; i < cls->nmembers; i++) if (!strcmp(cls->members[i].name, nm)) { found = 1; break; }
        if (!found && !cls->fallback) { ids[k] = DISPID_UNKNOWN; hr = DISP_E_UNKNOWNNAME; continue; }
        }
        int i;
        for (i = 0; i < w->nnames; i++) if (!strcmp(w->names[i].name, nm)) break;
        if (i == w->nnames) {
            void *nt = realloc(w->names, sizeof *w->names * (size_t)(w->nnames + 1));
            if (!nt) return E_OUTOFMEMORY;
            w->names = nt; w->names[w->nnames++].name = strdup(nm);
        }
        ids[k] = (DISPID)(i + 1 + (std_dispid_name(cls, 2) ? CCW_DYN : 0));
    }
    return hr;
}
/* IDispatch::Invoke: the ByRef arguments (VT_BYREF) our code changed get their new values */
static void dispatch_byref_back(DISPPARAMS *dp, vb_i32 argc, vbvar *orig, vbvar *argv)
{
    for (vb_i32 i = 0; i < argc; i++) {
        VARIANT *a = &dp->rgvarg[argc - 1 - i];
        if (!(a->vt & VT_BYREF) || (orig && !val_changed(orig[i], argv[i]))) continue;
        VARIANT nv;
        if (!to_variant(argv[i], &nv)) break;
        if (a->vt == (VT_BYREF | VT_VARIANT)) { ole.VariantClear(a->pvarVal); *a->pvarVal = nv; }
        else {
            VARIANT cv; ole.VariantInit(&cv);
            if (SUCCEEDED(ole.VariantChangeType(&cv, &nv, 0, (VARTYPE)(a->vt & ~VT_BYREF)))) {
                switch (a->vt & ~VT_BYREF) {
                case VT_I2: *a->piVal = cv.iVal; break;
                case VT_I4: *a->plVal = cv.lVal; break;
                case VT_R4: *a->pfltVal = cv.fltVal; break;
                case VT_R8: *a->pdblVal = cv.dblVal; break;
                case VT_BOOL: *a->pboolVal = cv.boolVal; break;
                case VT_UI1: *a->pbVal = cv.bVal; break;
                case VT_CY: *a->pcyVal = cv.cyVal; break;
                case VT_DATE: *a->pdate = cv.date; break;
                case VT_BSTR: ole.SysFreeString(*a->pbstrVal); *a->pbstrVal = cv.bstrVal; cv.vt = VT_EMPTY; break;
                }
            }
            ole.VariantClear(&cv);
            ole.VariantClear(&nv);
        }
    }
}
/* the stack of the thread that calls the program (Phase 57): a client may call from any of its threads - IIS's ASP runs
   each request on a thread of its pool, with a stack of 256 KB -, and Out of stack space (28) compares a procedure's
   frame with the limit of that thread's stack, not with the one of the thread of vb_init (the error on every other
   request). vb_com_stack_enter at the entries of a client's calls, vb_com_stack_leave with what it gave on the way out.
   In a DLL they also let one call at a time into the program (the runtime is not thread-safe: ASP may run two requests
   at once on two threads); a call of the same thread inside another goes on (a recursive lock) */
static DWORD stk_tid;
static CRITICAL_SECTION stk_cs;
static volatile LONG stk_cs_state;              /* 0 none, 1 being made, 2 ready */
static void stk_lock(int on)
{
    if (!vb_app_in_dll) return;
    if (stk_cs_state != 2) {
        if (InterlockedCompareExchange(&stk_cs_state, 1, 0) == 0) { InitializeCriticalSection(&stk_cs); InterlockedExchange(&stk_cs_state, 2); }
        else while (stk_cs_state != 2) Sleep(0);
    }
    if (on) EnterCriticalSection(&stk_cs); else LeaveCriticalSection(&stk_cs);
}
char *vb_com_stack_enter(unsigned long *tid)
{
    stk_lock(1);
    char *old = vb_stack_lim;
    *tid = stk_tid;
    DWORD id = GetCurrentThreadId();
    if (id != stk_tid) {
        MEMORY_BASIC_INFORMATION mi;
        char here;
        if (VirtualQuery(&here, &mi, sizeof mi) && mi.AllocationBase) {
            uintptr_t base = (uintptr_t)mi.AllocationBase, top = (uintptr_t)&here;
            size_t size = top > base ? top - base : 0;
            size_t room = (size / 4 > 256 * 1024 ? 256 * 1024 : size / 4) + 64 * 1024;
            if (size > room) { vb_stack_lim = (char *)(base + room); stk_tid = id; }
        }
    }
    return old;
}
void vb_com_stack_leave(char *old, unsigned long tid) { vb_stack_lim = old; stk_tid = (DWORD)tid; stk_lock(0); }
/* the object a COM client is calling now (IDispatch::Invoke of its CCW): the forms runtime gives the Extender of an
   ActiveX control its Left / Top / Width / Height in twips to the control itself (vb_com_ccw_self) */
static vbobj ccw_self_now;
vbobj vb_com_ccw_self(void) { return ccw_self_now; }
static HRESULT STDMETHODCALLTYPE ccw_invoke(IDispatch *This, DISPID id, REFIID riid, LCID lcid, WORD flags,
                                            DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *argerr)
{
    (void)riid; (void)lcid; (void)argerr;
    ccw *w = (ccw *)This;
    if (w->pinit) pinit_fire(w);                /* (Phase 67 part 2: Class_InitProperties on the first call) */
    const char *name;
    int base = std_dispid_name(w->obj->cls, 2) ? CCW_DYN : 0;   /* a Font / Picture: stdole's DISPIDs first */
    const char *sn = base ? std_dispid_name(w->obj->cls, id) : 0;
    if (sn) name = sn;
    else if (id == DISPID_VALUE) name = "";
    else if (id >= base + 1 && id <= base + w->nnames) name = w->names[id - base - 1].name;
    else return DISP_E_MEMBERNOTFOUND;
    vb_i32 argc = dp ? (vb_i32)dp->cArgs : 0;
    vb_i32 kind = (flags & DISPATCH_PROPERTYPUTREF) ? VBM_SET : (flags & DISPATCH_PROPERTYPUT) ? VBM_LET
                : (flags & DISPATCH_PROPERTYGET) ? VBM_GET : VBM_METHOD;
    if (getenv("VBRT_TRACE")) {
        fprintf(stderr, "com: ccw invoke %s.%s id %ld flags %u args %d named %d:", w->obj->cls && w->obj->cls->name ?
                w->obj->cls->name : "?", name, (long)id, (unsigned)flags, (int)argc, dp ? (int)dp->cNamedArgs : 0);
        for (vb_i32 i = 0; i < argc; i++) fprintf(stderr, " %x", (unsigned)dp->rgvarg[i].vt);
        for (UINT i = 0; dp && i < dp->cNamedArgs; i++) fprintf(stderr, " n%ld", (long)dp->rgdispidNamedArgs[i]);
        fprintf(stderr, "\n"); fflush(stderr);
    }
    void *stash = vb_err_stash();               /* an error of the caller waits while our code runs */
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    vb_i32 m = vb_mark();
    vbvar *argv = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    if (!argv) { vb_com_stack_leave(slim, stid); vb_err_unstash(stash); return E_OUTOFMEMORY; }
    vbvar *orig = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    /* (Phase 65 part 2) the arguments in the program's order: the positional ones from the last of rgvarg, then the
       named ones (the first cNamedArgs of rgvarg) by their names - map[i]: the rgvarg of argv[i] */
    int put = (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0;
    vb_i32 named = dp && !put ? (vb_i32)dp->cNamedArgs : 0;
    if (named > argc) named = argc;
    vb_i32 *map = (vb_i32 *)calloc((size_t)(argc ? argc : 1), sizeof(vb_i32));
    const char **pn = (const char **)calloc((size_t)(named ? named : 1), sizeof(char *));
    vb_i32 n = 0, nn = 0;
    for (vb_i32 k = argc - 1; k >= named && map; k--) map[n++] = k;
    for (vb_i32 k = named - 1; k >= 0 && map && pn; k--) {
        DISPID nd = dp->rgdispidNamedArgs[k];
        map[n++] = k;
        pn[nn++] = nd >= base + 1 && nd <= base + w->nnames ? w->names[nd - base - 1].name : "";
    }
    for (vb_i32 i = 0; i < argc && !vb_errpend && map; i++) {
        vb_vset(&argv[i], from_variant(&dp->rgvarg[map[i]]));
        if (orig) vb_vset(&orig[i], argv[i]);
    }
    /* the number of arguments, as VB6's IDispatch checks it for a member of a class of the program: too few
       DISP_E_PARAMNOTOPTIONAL (the client's 449), arguments to a property without parameters DISP_E_NOTACOLLECTION
       (451), too many DISP_E_BADPARAMCOUNT (450) - errors of the call (oracle DEV-65B: VB6's client, out-ra2) */
    HRESULT hr = S_OK;
    const vb_class *cl = w->obj->cls;
    vb_i32 want = kind == VBM_GET || kind == VBM_METHOD ? (VBM_GET | VBM_METHOD) : kind;
    for (vb_i32 i = 0; cl && *name && i < cl->nmembers; i++) {
        const vb_member *mb = &cl->members[i];
        if (!(mb->kind & want) || strcmp(mb->name, name) || !mb->pname) continue;
        vb_i32 need = mb->nparams - mb->nopt;
        if (argc < need && !nn) hr = DISP_E_PARAMNOTOPTIONAL;
        else if (argc > 0 && mb->nparams == 0 && (mb->kind & VBM_GET)) hr = DISP_E_NOTACOLLECTION;
        else if (argc > mb->nparams && mb->nopt == 0) hr = DISP_E_BADPARAMCOUNT;
        break;
    }
    vbvar r = vb_v_empty();
    vbobj was = ccw_self_now;
    ccw_self_now = w->obj;
    if (!nn && map && argc > 0) {               /* (Phase 65 part 3) the client's variables (VT_BYREF): VB6's rules */
        vb_u32 lr = 0, lv = 0;
        for (vb_i32 i = 0; i < argc && i < 32; i++) {
            VARTYPE t = dp->rgvarg[map[i]].vt;
            if (t & VT_BYREF) { lr |= 1u << i; if ((t & ~VT_BYREF) == VT_VARIANT) lv |= 1u << i; }
        }
        vb_lateref_set(argv, lr, lv, 0);
    }
    vb_lateref_failed = 0;
    if (!vb_errpend && !hr && map) r = nn ? vb_late_on(w->obj, name, kind, argc, argv, nn, pn) : vb_late_o(w->obj, name, kind, argc, argv);
    vb_lateref_set(0, 0, 0, 0);
    if (vb_errpend && vb_lateref_failed) {      /* (an argument refused: DispInvoke's HRESULT, as VB6's server) */
        hr = vb_lateref_failed == 6 ? DISP_E_OVERFLOW : DISP_E_TYPEMISMATCH;
        vb_err_clear_pending();
    }
    vb_lateref_failed = 0;
    ccw_self_now = was;
    if (!vb_errpend && !hr && map) {
        if (named) {                            /* ByRef: the new values into rgvarg by the map */
            VARIANT *tmp = (VARIANT *)calloc((size_t)argc, sizeof(VARIANT));
            if (tmp) {
                DISPPARAMS d2 = { tmp, 0, (UINT)argc, 0 };
                for (vb_i32 i = 0; i < argc; i++) tmp[argc - 1 - i] = dp->rgvarg[map[i]];
                dispatch_byref_back(&d2, argc, orig, argv);
                free(tmp);
            }
        } else dispatch_byref_back(dp, argc, orig, argv);
        if (res && !vb_errpend) { if (!to_variant(r, res)) ole.VariantInit(res); }
    }
    if (vb_errpend) {                           /* our error: DISP_E_EXCEPTION with its number, texts and help */
        extern void vb_err_pending_helpinfo(vbs *hfile, vb_i32 *ctx);
        vb_i32 num, ctx = 0; vbs src = { 0, 0, 0 }, desc = { 0, 0, 0 }, hf = { 0, 0, 0 };
        vb_err_pending_parts(&num, &src, &desc);
        vb_err_pending_helpinfo(&hf, &ctx);
        vb_err_leave_pending();                 /* (Phase 65 part 3: it stays in the server's Err, as VB6's) */
        if (ei) {
            memset(ei, 0, sizeof *ei);
            ei->scode = num > 0 && num < 65536 ? (SCODE)(0x800A0000u | (vb_u32)num) : (SCODE)num;
            ei->bstrSource = bstr_of(src);
            ei->bstrDescription = bstr_of(desc);
            if (hf.len) ei->bstrHelpFile = bstr_of(hf);
            ei->dwHelpContext = (DWORD)ctx;
        }
        hr = DISP_E_EXCEPTION;
    }
    free(map); free(pn);
    for (vb_i32 i = 0; i < argc; i++) { vb_vfree(&argv[i]); if (orig) vb_vfree(&orig[i]); }
    free(argv); free(orig);
    vb_release(m);
    vb_com_stack_leave(slim, stid);
    vb_err_unstash(stash);
    return hr;
}
static const IDispatchVtbl ccw_vtbl = { ccw_qi, ccw_addref, ccw_release, ccw_tic, ccw_ti, ccw_ids, ccw_invoke };

static IDispatch *ccw_of(vbobj o)
{
    for (ccw *w = ccws; w; w = w->next) if (w->obj == o) { ccw_addref((IDispatch *)w); return (IDispatch *)w; }
    ccw *w = (ccw *)calloc(1, sizeof *w);
    if (!w) { vb_raise(7); return 0; }
    w->vtbl = &ccw_vtbl; w->refs = 1; w->obj = o; vb_oaddref(o);
    w->next = ccws; ccws = w;
    if (vb_com_ccw_count_hook) vb_com_ccw_count_hook(1);   /* (an ActiveX EXE counts the objects of its clients) */
    return (IDispatch *)w;
}

static void *ccw_object(IUnknown *u)
{
    for (ccw *w = ccws; w; w = w->next) {
        if ((IUnknown *)w == u) return w->obj;
        for (tearoff *t = w->tears; t; t = t->next) if ((IUnknown *)t == u) return w->obj;
    }
    return 0;
}
void *vb_com_ccw_object(void *u) { return u ? ccw_object((IUnknown *)u) : 0; }   /* (dll.c: CopyMemory into an object) */
/* our interface that no one holds (an ObjPtr's, pinned, count 0) copied into an object variable: no reference came
   with it (CopyMemory o, lPtr, 4 - VB6's variable is then the pointer, without AddRef): its object, 0 otherwise */
void *vb_com_ccw_dormant(void *u)
{
    if (!u) return 0;
    for (ccw *w = ccws; w; w = w->next) {
        int hit = (IUnknown *)w == (IUnknown *)u;
        for (tearoff *t = w->tears; !hit && t; t = t->next) hit = (IUnknown *)t == (IUnknown *)u;
        if (hit) return w->pinned && w->refs == 0 ? w->obj : 0;
    }
    return 0;
}
/* the object is gone (object.c): its pinned CCW, which no one holds now, goes with it */
static void ccw_obj_gone(vbobj o)
{
    for (ccw **pp = &ccws; *pp; pp = &(*pp)->next) {
        ccw *w = *pp;
        if (w->obj != o || !w->pinned || w->refs) continue;
        *pp = w->next;
        for (int i = 0; i < w->nnames; i++) free(w->names[i].name);
        free(w->names);
        for (int i = 0; i < w->nsinks; i++) if (w->sinks[i]) IDispatch_Release(w->sinks[i]);
        free(w->sinks);
        while (w->tears) { tearoff *t = w->tears; w->tears = t->next; free(t); }
        free(w);
        return;
    }
}
/* ObjPtr(x) of x As Lib.IFace that an object of the program Implements (Windows): that interface of the object, a
   pointer a DLL can call, as VB6's ObjPtr is (czWebview, FtaGuy's WebView2Plus: ObjPtr(oOptions), ObjPtr(oHandler)
   to CreateCoreWebView2EnvironmentWithOptions - the number of the runtime was a crash in WebView2Loader). No
   reference is taken; the pointer stays valid as long as the object */
vb_i32 vb_objptr_own(vbobj o, const char *iid)
{
    o = vb_oid(o);
    if (!o || vb_is_com(o) || !ole_load()) return 0;
    IDispatch *d = ccw_of(o);
    if (!d) return 0;
    ccw *w = (ccw *)d;
    if (!w->pinned) { w->pinned = 1; vb_ogone_hook = ccw_obj_gone; }
    void *p = d;
    WCHAR iw[64]; IID g; void *q = 0;
    if (iid && *iid && MultiByteToWideChar(CP_UTF8, 0, iid, -1, iw, 64) > 0 && SUCCEEDED(ole.CLSIDFromString(iw, &g)) &&
        SUCCEEDED(ccw_qi(d, &g, &q)) && q) {
        p = q;
        ccw_release(d);                         /* (the reference of QueryInterface) */
    }
    ccw_release(d);                             /* (ccw_of's: the object keeps its own references) */
    return vb_varptr(p, (vb_i32)sizeof(void *));
}

/* ---------------------------------------------------------------- the COM server (Phase 21, comserver.c)
 * In a server the classes' own dual interfaces (_Class) come first in their vtables (cgen own_vtable); an object
 * given to a client is that interface, which a client compiled against the type library calls by its vtable. */
static IDispatch *ccw_default(vbobj o)
{
    IDispatch *d = ccw_of(o);
    const vb_comvt *const *cvs = o->cls->comvts;
    if (d && vb_com_own_default && is_coll6(o, 0)) {   /* (a server's Collection: its _Collection, as VB6's) */
        static const IID ic = { 0xA4C46780, 0x499F, 0x101B, { 0xBB, 0x78, 0x00, 0xAA, 0x00, 0x38, 0x3C, 0xBB } };
        void *p = 0;
        if (SUCCEEDED(ccw_qi(d, &ic, &p)) && p) { IDispatch_Release(d); return (IDispatch *)p; }
        return d;
    }
    if (!d || !vb_com_own_default || !cvs || !cvs[0] || !cvs[0]->dual) return d;
    WCHAR iw[64]; IID iid; void *p = 0;
    if (MultiByteToWideChar(CP_UTF8, 0, cvs[0]->iid, -1, iw, 64) > 0 && SUCCEEDED(ole.CLSIDFromString(iw, &iid)) &&
        SUCCEEDED(ccw_qi(d, &iid, &p)) && p) {
        IDispatch_Release(d);
        return (IDispatch *)p;
    }
    return d;
}
/* the object of a new instance as the interface a client asks for (IClassFactory::CreateInstance) */
vb_i32 vb_com_server_qi(vbobj o, const void *riid, void **pv)
{
    *pv = 0;
    IDispatch *d = ccw_of(o);
    if (!d) return E_OUTOFMEMORY;
    HRESULT hr = ccw_qi(d, (REFIID)riid, pv);
    ccw_release(d);
    return hr;
}
/* IEnumVARIANT of an object of the program that For Each goes over (a Collection, a class with NewEnum): what the
   NewEnum of a server's class gives a client (Set NewEnum = m_c.[_NewEnum]: VBScript's and VB6's For Each). The items
   are taken when the enumerator is made (as the runtime's own For Each does) */
typedef struct ccwenum {
    const IEnumVARIANTVtbl *vtbl;
    LONG refs;
    vbvar v;                                    /* the object (or its enumerator) */
    vb_i32 i, n;
} ccwenum;
static HRESULT STDMETHODCALLTYPE ce_qi(IEnumVARIANT *This, REFIID riid, void **pv)
{
    static const IID iid_enum = { 0x00020404, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
    if (IsEqualGUID(riid, &g_IID_IUnknown) || IsEqualGUID(riid, &iid_enum)) {
        *pv = This; InterlockedIncrement(&((ccwenum *)This)->refs); return S_OK;
    }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE ce_addref(IEnumVARIANT *This) { return (ULONG)InterlockedIncrement(&((ccwenum *)This)->refs); }
static ULONG STDMETHODCALLTYPE ce_release(IEnumVARIANT *This)
{
    ccwenum *e = (ccwenum *)This;
    LONG n = InterlockedDecrement(&e->refs);
    if (!n) { vb_vfree(&e->v); free(e); }
    return (ULONG)n;
}
static HRESULT STDMETHODCALLTYPE ce_next(IEnumVARIANT *This, ULONG celt, VARIANT *out, ULONG *fetched)
{
    ccwenum *e = (ccwenum *)This;
    ULONG k = 0;
    void *stash = vb_err_stash();
    vb_i32 m = vb_mark();
    for (; k < celt && e->i < e->n; k++, e->i++) {
        vbvar it = vb_each_item(e->v, e->i);
        if (vb_errpend || !to_variant(it, &out[k])) { vb_err_clear_pending(); ole.VariantInit(&out[k]); }
    }
    vb_release(m);
    vb_err_unstash(stash);
    if (fetched) *fetched = k;
    return k == celt ? S_OK : S_FALSE;
}
static HRESULT STDMETHODCALLTYPE ce_skip(IEnumVARIANT *This, ULONG celt)
{
    ccwenum *e = (ccwenum *)This;
    e->i += (vb_i32)celt;
    if (e->i > e->n) { e->i = e->n; return S_FALSE; }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ce_reset(IEnumVARIANT *This) { ((ccwenum *)This)->i = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE ce_clone(IEnumVARIANT *This, IEnumVARIANT **out);
static const IEnumVARIANTVtbl ce_vtbl = { ce_qi, ce_addref, ce_release, ce_next, ce_skip, ce_reset, ce_clone };
static ccwenum *ce_make(vbvar v)
{
    ccwenum *e = (ccwenum *)calloc(1, sizeof *e);
    if (!e) return 0;
    e->vtbl = &ce_vtbl; e->refs = 1;
    vb_vset(&e->v, v);
    void *stash = vb_err_stash();
    vb_i32 m = vb_mark();
    e->n = vb_each_count(e->v);
    vb_release(m);
    int bad = vb_errpend != 0;
    vb_err_clear_pending();
    vb_err_unstash(stash);
    if (bad || e->n < 0) { vb_vfree(&e->v); free(e); return 0; }
    return e;
}
static HRESULT STDMETHODCALLTYPE ce_clone(IEnumVARIANT *This, IEnumVARIANT **out)
{
    ccwenum *e = ce_make(((ccwenum *)This)->v);
    if (!e) { *out = 0; return E_OUTOFMEMORY; }
    e->i = ((ccwenum *)This)->i;
    *out = (IEnumVARIANT *)e;
    return S_OK;
}
static void *ccw_enum(vbobj o)
{
    if (!o->cls->each_count && !o->cls->enummember) return 0;
    void *stash = vb_err_stash();
    vb_i32 m = vb_mark();
    vbvar v = vb_v_empty();
    vb_vset(&v, vb_v_obj(o));
    vb_each_begin(&v);                          /* (a class with NewEnum: its enumerator) */
    int bad = vb_errpend != 0;
    vb_err_clear_pending();
    vb_err_unstash(stash);
    ccwenum *e = bad ? 0 : ce_make(v);
    vb_vfree(&v);
    vb_release(m);
    return e;
}

/* ISupportErrorInfo of the objects of a server: the error of a call (error_out: SetErrorInfo) is for the client, so
   that it shows the number, source and description of Err.Raise (VB6: "Failure number 2", not "Automation error") */
static vb_i32 VB_STDCALL sei_supports(void *t, const void *riid) { (void)t; (void)riid; return S_OK; }
static void *const sei_vtbl[] = { (void *)vb_comvt_qi, (void *)vb_comvt_addref, (void *)vb_comvt_release,
                                  (void *)sei_supports };
static const vb_comvt sei_cv = { "{DF0B3D60-548F-101B-8E65-08002B2BD119}", 0, 0, 0, sei_vtbl };

/* the events of a server's object (RaiseEvent): IConnectionPointContainer with the one connection point of its
   __Class (comserver.c gives its IID); the clients' sinks get IDispatch::Invoke with the DISPID of the event */
const char *(*vb_com_evt_iid_hook)(const vb_class *cls);
static int evt_iid(vbobj o, IID *iid)
{
    const char *s = vb_com_evt_iid_hook && vb_com_own_default ? vb_com_evt_iid_hook(o->cls) : 0;
    WCHAR w[64];
    return s && MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 64) > 0 && SUCCEEDED(ole.CLSIDFromString(w, iid));
}
static vb_i32 VB_STDCALL cpc_enum(void *t, void **e) { (void)t; *e = 0; return E_NOTIMPL; }
int (*vb_com_evt_old_hook)(const vb_class *cls, const void *iid);   /* (an earlier IID of __Class: Binary Compatibility) */
static vb_i32 VB_STDCALL cpc_find(void *t, const IID *riid, void **cp)
{
    tearoff *to = (tearoff *)t;
    IID iid;
    *cp = 0;
    if (!evt_iid(to->owner->obj, &iid) || (!IsEqualGUID(riid, &iid) &&
        !(vb_com_evt_old_hook && vb_com_evt_old_hook(to->owner->obj->cls, riid)))) return CONNECT_E_NOCONNECTION;
    return ccw_qi((IDispatch *)to->owner, &iid_cp_lb, cp);
}
static vb_i32 VB_STDCALL cp_iface(void *t, IID *iid)
{ return evt_iid(((tearoff *)t)->owner->obj, iid) ? S_OK : E_UNEXPECTED; }
static vb_i32 VB_STDCALL cp_container(void *t, void **c)
{ return ccw_qi((IDispatch *)((tearoff *)t)->owner, &iid_cpc_lb, c); }
static vb_i32 VB_STDCALL cp_advise(void *t, IUnknown *sink, DWORD *cookie)
{
    ccw *w = ((tearoff *)t)->owner;
    IID iid;
    IDispatch *d = 0;
    *cookie = 0;
    if (!sink) return E_POINTER;
    if (!evt_iid(w->obj, &iid) || FAILED(IUnknown_QueryInterface(sink, &iid, (void **)&d)) || !d)
        if (FAILED(IUnknown_QueryInterface(sink, &g_IID_IDispatch, (void **)&d)) || !d) return CONNECT_E_CANNOTCONNECT;
    int i;
    for (i = 0; i < w->nsinks && w->sinks[i]; i++) ;
    if (i == w->nsinks) {
        IDispatch **ns = (IDispatch **)realloc(w->sinks, sizeof *ns * (size_t)(w->nsinks + 1));
        if (!ns) { IDispatch_Release(d); return E_OUTOFMEMORY; }
        w->sinks = ns; w->nsinks++;
    }
    w->sinks[i] = d;
    *cookie = (DWORD)(i + 1);
    return S_OK;
}
static vb_i32 VB_STDCALL cp_unadvise(void *t, DWORD cookie)
{
    ccw *w = ((tearoff *)t)->owner;
    if (!cookie || (int)cookie > w->nsinks || !w->sinks[cookie - 1]) return CONNECT_E_NOCONNECTION;
    IDispatch *d = w->sinks[cookie - 1];
    w->sinks[cookie - 1] = 0;
    IDispatch_Release(d);
    return S_OK;
}
static vb_i32 VB_STDCALL cp_enum(void *t, void **e) { (void)t; *e = 0; return E_NOTIMPL; }
static void *const cpc_vtbl[] = { (void *)vb_comvt_qi, (void *)vb_comvt_addref, (void *)vb_comvt_release,
                                  (void *)cpc_enum, (void *)cpc_find };
static void *const cp_vtbl[] = { (void *)vb_comvt_qi, (void *)vb_comvt_addref, (void *)vb_comvt_release,
                                 (void *)cp_iface, (void *)cp_container, (void *)cp_advise, (void *)cp_unadvise,
                                 (void *)cp_enum };
static const vb_comvt cpc_cv = { "{B196B284-BAB4-101A-B69C-00AA00341D07}", 0, 0, 0, cpc_vtbl };
static const vb_comvt cp_cv = { "{B196B286-BAB4-101A-B69C-00AA00341D07}", 0, 0, 0, cp_vtbl };

/* IProvideClassInfo2 of a server's object: its coclass (comserver.c) and the IID of its events (hosts that connect
   to the default source interface by themselves: WScript.CreateObject with a prefix, scripting hosts) */
void *(*vb_com_classinfo_hook)(const vb_class *cls);
static vb_i32 VB_STDCALL pci_classinfo(void *t, void **ti)
{
    *ti = vb_com_classinfo_hook ? vb_com_classinfo_hook(((tearoff *)t)->owner->obj->cls) : 0;
    return *ti ? S_OK : E_NOTIMPL;
}
static vb_i32 VB_STDCALL pci_guid(void *t, DWORD kind, GUID *g)
{
    if (kind != 1 /* GUIDKIND_DEFAULT_SOURCE_DISP_IID */) return E_INVALIDARG;
    return evt_iid(((tearoff *)t)->owner->obj, g) ? S_OK : E_NOTIMPL;
}
static void *const pci_vtbl[] = { (void *)vb_comvt_qi, (void *)vb_comvt_addref, (void *)vb_comvt_release,
                                  (void *)pci_classinfo, (void *)pci_guid };
static const vb_comvt pci_cv = { "{A6BC3AC0-DBAA-11CE-9DE3-00AA004BB851}", 0, 0, 0, pci_vtbl };

#ifndef _WIN64
/* (Phase 62c) App as VB6's _App ({33AD4F79-6699-11CF-B70C-00AA0060D393}, VB6.OLB): a component made with VB6 takes it
 * typed (SimplyVBUnit.Component.ocx: Friend Sub Init(ByVal Info As App) after UIRunner1.Init(App) - error 13 when App
 * gave only IDispatch) and calls its members through the vtable at VB6's offsets (Path 80, EXEName 88, ...; the
 * slots VB6 keeps for itself in between answer E_NOTIMPL). Each member asks the program's App object by name; its
 * IDispatch is the App object's own (the CCW's names). */
static HRESULT app_err(void)
{
    vb_i32 e = vb_err_number_pending();
    vb_err_clear_pending();
    return (HRESULT)(0x800A0000u | (vb_u32)(e & 0xFFFF));
}
static HRESULT app_get(void *t, const char *nm, VARTYPE vt, void *out)
{
    if (!out) return E_POINTER;
    void *stash = vb_err_stash();
    vb_i32 m = vb_mark();
    vbvar r = vb_late_o(((tearoff *)t)->owner->obj, nm, VBM_GET, 0, 0);
    HRESULT hr = S_OK;
    VARIANT v, c;
    ole.VariantInit(&v); ole.VariantInit(&c);
    if (vb_errpend) hr = app_err();
    else if (!to_variant(r, &v) || FAILED(hr = ole.VariantChangeType(&c, &v, 0, vt))) { if (hr == S_OK) hr = DISP_E_TYPEMISMATCH; }
    else switch (vt) {
        case VT_BSTR: *(BSTR *)out = c.bstrVal; c.vt = VT_EMPTY; break;
        case VT_BOOL: *(VARIANT_BOOL *)out = c.boolVal; break;
        case VT_I2: *(SHORT *)out = c.iVal; break;
        default: *(LONG *)out = c.lVal; break;
    }
    ole.VariantClear(&v); ole.VariantClear(&c);
    vb_vfree(&r);
    vb_release(m);
    vb_err_unstash(stash);
    return hr;
}
static HRESULT app_let(void *t, const char *nm, vbvar val)
{
    void *stash = vb_err_stash();
    vb_i32 m = vb_mark();
    vb_late_o(((tearoff *)t)->owner->obj, nm, VBM_LET, 1, &val);
    HRESULT hr = vb_errpend ? app_err() : S_OK;
    vb_vfree(&val);
    vb_release(m);
    vb_err_unstash(stash);
    return hr;
}
#define APP_GET(f, nm, vt, ct) static vb_i32 VB_STDCALL f(void *t, ct *r) { return app_get(t, nm, vt, r); }
APP_GET(app_path, "path", VT_BSTR, BSTR)
APP_GET(app_exename, "exename", VT_BSTR, BSTR)
APP_GET(app_title, "title", VT_BSTR, BSTR)
APP_GET(app_previnstance, "previnstance", VT_BOOL, VARIANT_BOOL)
APP_GET(app_startmode, "startmode", VT_I2, SHORT)
APP_GET(app_taskvisible, "taskvisible", VT_BOOL, VARIANT_BOOL)
APP_GET(app_osbt, "oleserverbusytimeout", VT_I4, LONG)
APP_GET(app_osbmtitle, "oleserverbusymsgtitle", VT_BSTR, BSTR)
APP_GET(app_osbmtext, "oleserverbusymsgtext", VT_BSTR, BSTR)
APP_GET(app_osbre, "oleserverbusyraiseerror", VT_BOOL, VARIANT_BOOL)
APP_GET(app_orpt, "olerequestpendingtimeout", VT_I4, LONG)
APP_GET(app_orpmtitle, "olerequestpendingmsgtitle", VT_BSTR, BSTR)
APP_GET(app_orpmtext, "olerequestpendingmsgtext", VT_BSTR, BSTR)
APP_GET(app_major, "major", VT_I2, SHORT)
APP_GET(app_minor, "minor", VT_I2, SHORT)
APP_GET(app_revision, "revision", VT_I2, SHORT)
APP_GET(app_comments, "comments", VT_BSTR, BSTR)
APP_GET(app_company, "companyname", VT_BSTR, BSTR)
APP_GET(app_filedesc, "filedescription", VT_BSTR, BSTR)
APP_GET(app_copyright, "legalcopyright", VT_BSTR, BSTR)
APP_GET(app_trademarks, "legaltrademarks", VT_BSTR, BSTR)
APP_GET(app_product, "productname", VT_BSTR, BSTR)
APP_GET(app_hinstance, "hinstance", VT_I4, LONG)
APP_GET(app_nonmodal, "nonmodalallowed", VT_BOOL, VARIANT_BOOL)
APP_GET(app_logpath, "logpath", VT_BSTR, BSTR)
APP_GET(app_logmode, "logmode", VT_I4, LONG)
APP_GET(app_unattended, "unattendedapp", VT_BOOL, VARIANT_BOOL)
APP_GET(app_threadid, "threadid", VT_I4, LONG)
APP_GET(app_helpfile, "helpfile", VT_BSTR, BSTR)
APP_GET(app_retained, "retainedproject", VT_BOOL, VARIANT_BOOL)
#undef APP_GET
static vb_i32 VB_STDCALL app_let_title(void *t, BSTR s) { return app_let(t, "title", vb_v_s(vbs_of(s))); }
static vb_i32 VB_STDCALL app_let_helpfile(void *t, BSTR s) { return app_let(t, "helpfile", vb_v_s(vbs_of(s))); }
static vb_i32 VB_STDCALL app_let_taskvisible(void *t, VARIANT_BOOL b) { return app_let(t, "taskvisible", vb_v_bool(b ? -1 : 0)); }
static vb_i32 VB_STDCALL app_let_osbt(void *t, LONG n) { return app_let(t, "oleserverbusytimeout", vb_v_l(n)); }
static vb_i32 VB_STDCALL app_let_osbmtitle(void *t, BSTR s) { return app_let(t, "oleserverbusymsgtitle", vb_v_s(vbs_of(s))); }
static vb_i32 VB_STDCALL app_let_osbmtext(void *t, BSTR s) { return app_let(t, "oleserverbusymsgtext", vb_v_s(vbs_of(s))); }
static vb_i32 VB_STDCALL app_let_osbre(void *t, VARIANT_BOOL b) { return app_let(t, "oleserverbusyraiseerror", vb_v_bool(b ? -1 : 0)); }
static vb_i32 VB_STDCALL app_let_orpt(void *t, LONG n) { return app_let(t, "olerequestpendingtimeout", vb_v_l(n)); }
static vb_i32 VB_STDCALL app_let_orpmtitle(void *t, BSTR s) { return app_let(t, "olerequestpendingmsgtitle", vb_v_s(vbs_of(s))); }
static vb_i32 VB_STDCALL app_let_orpmtext(void *t, BSTR s) { return app_let(t, "olerequestpendingmsgtext", vb_v_s(vbs_of(s))); }
static vb_i32 VB_STDCALL app_startlogging(void *t, BSTR target, LONG modes)
{
    void *stash = vb_err_stash();
    vb_i32 m = vb_mark();
    vbvar a[2] = { vb_v_s(vbs_of(target)), vb_v_l(modes) };
    vb_late_o(((tearoff *)t)->owner->obj, "startlogging", VBM_METHOD, 2, a);
    HRESULT hr = vb_errpend ? app_err() : S_OK;
    vb_vfree(&a[0]);
    vb_release(m);
    vb_err_unstash(stash);
    return hr;
}
static vb_i32 VB_STDCALL app_logevent(void *t, BSTR buf, VARIANT evtype)
{
    void *stash = vb_err_stash();
    vb_i32 m = vb_mark();
    vbvar a[2] = { vb_v_s(vbs_of(buf)), from_variant(&evtype) };
    vb_late_o(((tearoff *)t)->owner->obj, "logevent", VBM_METHOD, 2, a);
    HRESULT hr = vb_errpend ? app_err() : S_OK;
    vb_vfree(&a[0]); vb_vfree(&a[1]);
    vb_release(m);
    vb_err_unstash(stash);
    return hr;
}
static vb_i32 VB_STDCALL app_tic(void *t, UINT *n)
{ IDispatch *d = (IDispatch *)((tearoff *)t)->owner; return d->lpVtbl->GetTypeInfoCount(d, n); }
static vb_i32 VB_STDCALL app_ti(void *t, UINT i, LCID lcid, ITypeInfo **ti)
{ IDispatch *d = (IDispatch *)((tearoff *)t)->owner; return d->lpVtbl->GetTypeInfo(d, i, lcid, ti); }
static vb_i32 VB_STDCALL app_ids(void *t, REFIID riid, LPOLESTR *names, UINT n, LCID lcid, DISPID *ids)
{ IDispatch *d = (IDispatch *)((tearoff *)t)->owner; return d->lpVtbl->GetIDsOfNames(d, riid, names, n, lcid, ids); }
static vb_i32 VB_STDCALL app_invoke(void *t, DISPID id, REFIID riid, LCID lcid, WORD fl, DISPPARAMS *dp, VARIANT *res,
                                    EXCEPINFO *ei, UINT *ae)
{ IDispatch *d = (IDispatch *)((tearoff *)t)->owner; return d->lpVtbl->Invoke(d, id, riid, lcid, fl, dp, res, ei, ae); }
static void *app_vtbl[81];
static vb_comvt app_cv = { "{33AD4F79-6699-11CF-B70C-00AA0060D393}", 0, 0, 0, 0 };
static const vb_comvt *app_iface(void)
{
    if (!app_cv.vtbl) {
        static const struct { int off; void *fn; } at[] = {
            { 80, (void *)app_path }, { 88, (void *)app_exename }, { 96, (void *)app_title }, { 100, (void *)app_let_title },
            { 104, (void *)app_previnstance }, { 112, (void *)app_startmode }, { 120, (void *)app_taskvisible },
            { 124, (void *)app_let_taskvisible }, { 128, (void *)app_osbt }, { 132, (void *)app_let_osbt },
            { 136, (void *)app_osbmtitle }, { 140, (void *)app_let_osbmtitle }, { 144, (void *)app_osbmtext },
            { 148, (void *)app_let_osbmtext }, { 152, (void *)app_osbre }, { 156, (void *)app_let_osbre },
            { 160, (void *)app_orpt }, { 164, (void *)app_let_orpt }, { 168, (void *)app_orpmtitle },
            { 172, (void *)app_let_orpmtitle }, { 176, (void *)app_orpmtext }, { 180, (void *)app_let_orpmtext },
            { 184, (void *)app_major }, { 192, (void *)app_minor }, { 200, (void *)app_revision }, { 208, (void *)app_comments },
            { 216, (void *)app_company }, { 224, (void *)app_filedesc }, { 232, (void *)app_copyright },
            { 240, (void *)app_trademarks }, { 248, (void *)app_product }, { 256, (void *)app_hinstance },
            { 264, (void *)app_nonmodal }, { 272, (void *)app_logpath }, { 280, (void *)app_logmode },
            { 288, (void *)app_unattended }, { 296, (void *)app_threadid }, { 304, (void *)app_helpfile },
            { 308, (void *)app_let_helpfile }, { 312, (void *)app_startlogging }, { 316, (void *)app_logevent },
            { 320, (void *)app_retained } };
        app_vtbl[0] = (void *)vb_comvt_qi; app_vtbl[1] = (void *)vb_comvt_addref; app_vtbl[2] = (void *)vb_comvt_release;
        app_vtbl[3] = (void *)app_tic; app_vtbl[4] = (void *)app_ti; app_vtbl[5] = (void *)app_ids; app_vtbl[6] = (void *)app_invoke;
        for (int i = 7; i < 81; i++) app_vtbl[i] = (void *)vb_comvt_pad;
        for (size_t k = 0; k < sizeof at / sizeof at[0]; k++) app_vtbl[at[k].off / 4] = at[k].fn;
        app_cv.vtbl = (void *const *)app_vtbl;
    }
    return &app_cv;
}
#endif

vbvar vb_com_notimpl(vbobj o, vb_i32 argc, vbvar *argv) { (void)o; (void)argc; (void)argv; vb_raise(445); return vb_v_empty(); }
vb_i32 VB_STDCALL vb_comvt_pad(void *t) { (void)t; return E_NOTIMPL; }

/* RaiseEvent of a server's class (cgen): to every connected client, the arguments as VARIANTs, the ByRef ones
   (bit i of byref) as VT_BYREF of their own type, whose new values come back (Cancel = True) */
void vb_com_srv_fire(vbobj src, vb_i32 dispid, vb_i32 argc, vbvar *argv, vb_u32 byref)
{
    ccw *w;
    src = vb_oid(src);
    for (w = ccws; w; w = w->next) if (w->obj == src) break;
    if (!w || !w->nsinks || argc > 32) return;
    VARIANT vals[32], args[32];
    for (int s = 0; s < w->nsinks && !vb_errpend; s++) {
        IDispatch *d = w->sinks[s];
        if (!d) continue;
        int ok = 1;
        for (vb_i32 i = 0; i < argc; i++) {
            ole.VariantInit(&vals[i]); ole.VariantInit(&args[argc - 1 - i]);
            if (ok && !to_variant(argv[i], &vals[i])) ok = 0;
            VARIANT *a = &args[argc - 1 - i];
            if (byref & (1u << i)) {
                if (vals[i].vt == VT_VARIANT || vals[i].vt & VT_ARRAY) { a->vt = VT_BYREF | VT_VARIANT; a->pvarVal = &vals[i]; }
                else { a->vt = (VARTYPE)(VT_BYREF | vals[i].vt); a->byref = &vals[i].lVal; }
            } else *a = vals[i];
        }
        if (ok) {
            IDispatch_AddRef(d);
            DISPPARAMS dp = { argc ? args : 0, 0, (UINT)argc, 0 };
            EXCEPINFO ei; memset(&ei, 0, sizeof ei);
            UINT ae = 0;
            HRESULT hr = IDispatch_Invoke(d, dispid, &iid_null_lb, 0, DISPATCH_METHOD, &dp, 0, &ei, &ae);
            if (hr == DISP_E_EXCEPTION) { ole.SysFreeString(ei.bstrSource); ole.SysFreeString(ei.bstrDescription);
                                          ole.SysFreeString(ei.bstrHelpFile); }
            IDispatch_Release(d);
            for (vb_i32 i = 0; i < argc; i++)
                if ((byref & (1u << i)) && SUCCEEDED(hr)) vb_vset(&argv[i], from_variant(&vals[i]));
        }
        for (vb_i32 i = 0; i < argc; i++) ole.VariantClear(&vals[i]);
    }
}

/* ---------------------------------------------------------------- the vtables of Implements Lib.IFace */
vb_i32 VB_STDCALL vb_comvt_qi(void *t, const void *riid, void **pv)
{ return ccw_qi((IDispatch *)((tearoff *)t)->owner, (REFIID)riid, pv); }
vb_u32 VB_STDCALL vb_comvt_addref(void *t) { return ccw_addref((IDispatch *)((tearoff *)t)->owner); }
vb_u32 VB_STDCALL vb_comvt_release(void *t) { return ccw_release((IDispatch *)((tearoff *)t)->owner); }
vb_i32 VB_STDCALL vb_comvt_tic(void *t, vb_u32 *n)
{ *n = vb_com_typeinfo_hook && vb_com_own_default ? 1 : 0; (void)t; return S_OK; }
vb_i32 VB_STDCALL vb_comvt_ti(void *t, vb_u32 i, vb_u32 lcid, void **ti)
{
    (void)lcid;
    *ti = vb_com_typeinfo_hook && vb_com_own_default && i == 0 ? vb_com_typeinfo_hook(((tearoff *)t)->cv->iid) : 0;
    return *ti ? S_OK : E_NOTIMPL;
}

static const vb_comslot *slot_named(const vb_comvt *cv, const char *nm)
{
    for (vb_i32 i = 0; i < cv->nslots; i++) if (!strcmp(cv->slots[i].name, nm)) return &cv->slots[i];
    return 0;
}

/* (Phase 65 part 2) the member of the class of the program behind a slot: its parameters (names, Optional ones) */
static const vb_member *slot_member(vbobj o, const char *name, vb_i32 kind)
{
    const vb_class *cl = o ? o->cls : 0;
    vb_i32 want = kind & (VBM_LET | VBM_SET) ? (kind & (VBM_LET | VBM_SET)) : (VBM_GET | VBM_METHOD);
    for (vb_i32 i = 0; cl && i < cl->nmembers; i++)
        if ((cl->members[i].kind & want) && !strcmp(cl->members[i].name, name) && cl->members[i].pname) return &cl->members[i];
    return 0;
}
static int param_index(const char *pnames, const char *nm, char *out, size_t outn)   /* the n-th name (out: by index) */
{
    int idx = 0;
    size_t l = nm ? strlen(nm) : 0;
    for (const char *q = pnames ? pnames : ""; *q; idx++) {
        const char *e = strchr(q, ','); size_t ql = e ? (size_t)(e - q) : strlen(q);
        if (nm && ql == l && !strncmp(q, nm, l)) return idx;
        if (out && (size_t)idx == outn) { size_t c = ql < 255 ? ql : 255; memcpy(out, q, c); out[c] = 0; return idx; }
        q += ql + (e ? 1 : 0);
    }
    return -1;
}
vb_i32 VB_STDCALL vb_comvt_ids(void *t, const void *riid, vb_wchar **names, vb_u32 n, vb_u32 lcid, vb_i32 *ids)
{
    (void)riid; (void)lcid;
    const vb_comvt *cv = ((tearoff *)t)->cv;
    HRESULT hr = S_OK;
    const vb_member *mb = 0;
    for (vb_u32 k = 0; k < n; k++) {
        char nm[256];
        ids[k] = DISPID_UNKNOWN;
        if (WideCharToMultiByte(CP_UTF8, 0, (LPCWSTR)names[k], -1, nm, sizeof nm, 0, 0) <= 0) { hr = DISP_E_UNKNOWNNAME; continue; }
        for (char *p = nm; *p; p++) *p = (char)tolower((unsigned char)*p);
        if (k) {                                /* a named argument: the position of the parameter (as DispGetIDsOfNames) */
            int i = mb ? param_index(mb->pnames, nm, 0, 0) : -1;
            if (i >= 0) ids[k] = i; else hr = DISP_E_UNKNOWNNAME;
            continue;
        }
        const vb_comslot *sl = slot_named(cv, nm);
        if (sl) { ids[k] = sl->memid; mb = slot_member(((tearoff *)t)->owner->obj, nm, sl->kind); }
        else hr = DISP_E_UNKNOWNNAME;
    }
    return hr;
}

/* our pending error as the HRESULT and IErrorInfo of a vtable call (VB6: 0x800A0000 | number) */
static HRESULT error_out(void)
{
    vb_i32 num; vbs src = { 0, 0, 0 }, desc = { 0, 0, 0 };
    vb_err_pending_parts(&num, &src, &desc);
    vb_err_clear_pending();
    static HRESULT (WINAPI *CreateErrorInfo_)(ICreateErrorInfo **);
    if (!CreateErrorInfo_) {
        FARPROC f = GetProcAddress(GetModuleHandleA("oleaut32.dll"), "CreateErrorInfo");
        memcpy(&CreateErrorInfo_, &f, sizeof f);
    }
    HRESULT hr = num > 0 && num < 65536 ? (HRESULT)(0x800A0000u | (vb_u32)num) : (HRESULT)num;
    ICreateErrorInfo *ce = 0;
    if (CreateErrorInfo_ && SUCCEEDED(CreateErrorInfo_(&ce)) && ce) {
        BSTR bs = bstr_of(src), bd = bstr_of(desc);
        ICreateErrorInfo_SetSource(ce, bs); ICreateErrorInfo_SetDescription(ce, bd);
        IErrorInfo *ei = 0;
        if (SUCCEEDED(ICreateErrorInfo_QueryInterface(ce, &IID_IErrorInfo_lb, (void **)&ei)) && ei) {
            ole.SetErrorInfo(0, ei); IErrorInfo_Release(ei);
        }
        ole.SysFreeString(bs); ole.SysFreeString(bd);
        ICreateErrorInfo_Release(ce);
    }
    return hr;
}

vb_i32 vb_com_error_out(void) { return error_out(); }   /* (comserver.c: an error of Class_Initialize) */

static VARTYPE kind_vt(char k)
{
    switch (k | 0x20) {
    case 'i': return VT_I2; case 'l': return VT_I4; case 'f': return VT_R4; case 'd': return VT_R8;
    case 'c': return VT_CY; case 't': return VT_DATE; case 's': return VT_BSTR; case 'o': return VT_DISPATCH;
    case 'b': return VT_BOOL; case 'v': return VT_VARIANT; case 'y': return VT_UI1;
    }
    return VT_EMPTY;
}

/* a native argument (p: where its value is) as a value of the program */
static vbvar nat_in(char k, void *p)
{
    switch (k | 0x20) {
    case 'i': return vb_v_i(*(short *)p);
    case 'l': return vb_v_l(*(int *)p);
    case 'f': return vb_v_f(*(float *)p);
    case 'd': return vb_v_d(*(double *)p);
    case 'c': return vb_v_c(*(long long *)p);
    case 't': return vb_v_date(*(double *)p);
    case 's': return vb_v_s(vbs_of(*(BSTR *)p));
    case 'o': return vb_v_obj(rcw_of(*(IUnknown **)p));
    case 'b': return vb_v_bool(*(short *)p ? -1 : 0);
    case 'v': return from_variant((VARIANT *)p);
    case 'y': return vb_v_byte(*(unsigned char *)p);
    case 'a': { SAFEARRAY *sa = *(SAFEARRAY **)p; VARTYPE et = VT_VARIANT; if (sa) ole.SafeArrayGetVartype(sa, &et);
                return arr_of(sa, et); }
    }
    return vb_v_empty();
}

/* a value of the program into a native out argument (q: its storage; fresh: nothing to free there before) */
static void nat_out(char k, void *q, vbvar v, int fresh)
{
    if ((k | 0x20) == 'r') return;              /* a record (DPNMSG_RECEIVE): the runtime's callbacks pass it as a Variant */
    if ((k | 0x20) == 'v') {
        VARIANT nv;
        if (!to_variant(v, &nv)) return;
        if (!fresh) ole.VariantClear((VARIANT *)q);
        *(VARIANT *)q = nv;
        return;
    }
    if ((k | 0x20) == 'a') {
        VARIANT nv;
        if (!(v.vt & VT_ARRAY) || !to_variant(v, &nv)) { if (!(v.vt & VT_ARRAY)) vb_raise(13); return; }
        if (!fresh && *(SAFEARRAY **)q) ole.SafeArrayDestroy(*(SAFEARRAY **)q);
        *(SAFEARRAY **)q = nv.parray;
        return;
    }
    VARIANT nv, cv;
    if (!to_variant(v, &nv)) return;
    ole.VariantInit(&cv);
    VARTYPE vt = kind_vt(k);
    HRESULT hr = (vt == VT_DISPATCH && (nv.vt == VT_DISPATCH || nv.vt == VT_UNKNOWN || nv.vt == VT_EMPTY))
                 ? (cv = nv, nv.vt = VT_EMPTY, S_OK) : ole.VariantChangeType(&cv, &nv, 0, vt);
    ole.VariantClear(&nv);
    if (FAILED(hr)) { vb_raise(13); return; }
    switch (k | 0x20) {
    case 'i': *(short *)q = cv.iVal; break;
    case 'l': *(int *)q = cv.lVal; break;
    case 'f': *(float *)q = cv.fltVal; break;
    case 'd': *(double *)q = cv.dblVal; break;
    case 'c': *(long long *)q = cv.cyVal.int64; break;
    case 't': *(double *)q = cv.date; break;
    case 'b': *(short *)q = cv.boolVal; break;
    case 'y': *(unsigned char *)q = cv.bVal; break;
    case 's': if (!fresh && *(BSTR *)q) ole.SysFreeString(*(BSTR *)q); *(BSTR *)q = cv.bstrVal; cv.vt = VT_EMPTY; break;
    case 'o': if (!fresh && *(IUnknown **)q) IUnknown_Release(*(IUnknown **)q);
              *(IUnknown **)q = cv.vt == VT_EMPTY ? 0 : cv.punkVal; cv.vt = VT_EMPTY; break;
    }
    ole.VariantClear(&cv);
}
/* (vtable phase) an object a member of a server gives, typed with a class of the server (Public G As IShape, Function
   F() As IShape): the interface of that class, as VB6 gives it - the client calls its vtable (an object of the
   program: its tearoff, not its own _Class; oracle VB-TESTS/DEV-VT VtB B05.G). q: the fresh [out, retval] */
static void nat_out_iface(void *q, vbvar v, const char *iid)
{
    VARIANT nv;
    *(IUnknown **)q = 0;
    if (!to_variant(v, &nv)) return;
    IUnknown *u = (nv.vt == VT_DISPATCH || nv.vt == VT_UNKNOWN) ? nv.punkVal : 0;
    WCHAR iw[64]; IID g; void *p = 0;
    if (u && MultiByteToWideChar(CP_UTF8, 0, iid, -1, iw, 64) > 0 && ole_load() &&
        SUCCEEDED(ole.CLSIDFromString(iw, &g)) && SUCCEEDED(IUnknown_QueryInterface(u, &g, &p)) && p) {
        *(IUnknown **)q = (IUnknown *)p;
        ole.VariantClear(&nv);
        return;
    }
    if (u) *(IUnknown **)q = u;                 /* (not that interface: the object as it is, as before) */
    else ole.VariantClear(&nv);
}

/* ---------------------------------------------------------------- records of a COM server (Phase 21)
 * A Public Type of the server's type library in COM's memory: the fields in order, each aligned to min(its size, 4)
 * as VB6 lays them out (comsrv/tlbwrite write the same offsets), a String a BSTR, an object an IDispatch, a Variant a
 * VARIANT, a dynamic array a SAFEARRAY *, a Type inside a Type in place. */
static size_t crec_size(const vb_udt *u, size_t *align);
static size_t crec_kind(vb_i32 kind, const vb_udt *u, size_t *align)
{
    size_t sz;
    switch (kind) {
    case VBK_I2: case VBK_BOOL: sz = 2; break;
    case VBK_I4: case VBK_R4: sz = 4; break;
    case VBK_R8: case VBK_CY: case VBK_DATE: case VBK_I8: sz = 8; break;
    case VBK_U8: sz = 1; break;
    case VBK_STR: case VBK_OBJ: sz = sizeof(void *); break;
    case VBK_VAR: sz = sizeof(VARIANT); break;
    case VBK_UDT: return u ? crec_size(u, align) : (*align = 4, 0);
    default: sz = 4; break;
    }
    *align = sz < 4 ? sz : 4;
    return sz;
}
static size_t crec_field(const vb_ufield *f, const char *src, size_t *align, vb_i32 *count)
{
    *count = 1;
    if (f->arr == 2) { *align = 4; return sizeof(void *); }
    size_t one = crec_kind(f->kind, f->udt, align);
    if (f->arr == 1) { const vbarr *a = (const vbarr *)(src + f->offset); *count = a->nd ? a->n : 0; }
    return one * (size_t)*count;
}
static size_t crec_size(const vb_udt *u, size_t *align)
{
    size_t off = 0, al = 1;
    for (int i = 0; i < u->nfields; i++) {
        size_t a; vb_i32 n;
        /* (the count of a fixed array: from a copy of the Type, made by its init) */
        void *tmp = calloc(1, (size_t)u->size + 16);
        if (tmp && u->init) u->init(tmp);
        size_t sz = crec_field(&u->fields[i], tmp ? (const char *)tmp : "", &a, &n);
        if (tmp) { if (u->free) u->free(tmp); free(tmp); }
        if (a > al) al = a;
        off = (off + a - 1) / a * a + sz;
    }
    if (align) *align = al;
    return (off + al - 1) / al * al;
}
static void crec_put_value(vb_i32 kind, const vb_udt *u, const char *src, char *d, int fresh);
static void crec_put(const vb_udt *u, const char *src, char *dst, int fresh)
{
    size_t off = 0;
    for (int i = 0; i < u->nfields; i++) {
        const vb_ufield *f = &u->fields[i];
        size_t a; vb_i32 cnt;
        size_t sz = crec_field(f, src, &a, &cnt);
        off = (off + a - 1) / a * a;
        if (f->arr == 2) {
            SAFEARRAY **pp = (SAFEARRAY **)(dst + off);
            if (!fresh && *pp) ole.SafeArrayDestroy(*pp);
            vb_i32 vt = f->kind == VBK_STR ? VT_BSTR : f->kind == VBK_VAR ? VT_VARIANT : f->kind == VBK_OBJ ? VT_DISPATCH :
                        f->kind == VBK_I2 ? VT_I2 : f->kind == VBK_BOOL ? VT_BOOL : f->kind == VBK_R4 ? VT_R4 :
                        f->kind == VBK_R8 ? VT_R8 : f->kind == VBK_CY ? VT_CY : f->kind == VBK_DATE ? VT_DATE :
                        f->kind == VBK_U8 ? VT_UI1 : VT_I4;
            const vbarr *ar = (const vbarr *)(src + f->offset);
            *pp = ar->nd ? sa_of((vbarr *)ar, vt) : 0;
        } else if (f->arr == 1 && cnt) {
            const vbarr *ar = (const vbarr *)(src + f->offset);
            size_t one = sz / (size_t)cnt;
            for (vb_i32 k = 0; k < cnt; k++)
                crec_put_value(f->kind, f->udt, ar->data + (size_t)k * (size_t)ar->esz, dst + off + (size_t)k * one, fresh);
        } else if (f->arr == 0) crec_put_value(f->kind, f->udt, src + f->offset, dst + off, fresh);
        off += sz;
    }
}
static void crec_put_value(vb_i32 kind, const vb_udt *u, const char *src, char *d, int fresh)
{
    switch (kind) {
    case VBK_I2: case VBK_BOOL: memcpy(d, src, 2); break;
    case VBK_I4: case VBK_R4: memcpy(d, src, 4); break;
    case VBK_R8: case VBK_CY: case VBK_DATE: case VBK_I8: memcpy(d, src, 8); break;
    case VBK_U8: *d = *src; break;
    case VBK_STR: {
        BSTR *b = (BSTR *)d;
        if (!fresh && *b) ole.SysFreeString(*b);
        *b = ((const vbs *)src)->p ? bstr_of(*(const vbs *)src) : 0;
        break;
    }
    case VBK_OBJ: {
        IDispatch **p = (IDispatch **)d;
        if (!fresh && *p) IDispatch_Release(*p);
        *p = 0;
        VARIANT t;
        if (*(vbobj const *)src && to_variant(vb_v_obj(*(vbobj const *)src), &t)) *p = t.vt == VT_DISPATCH ? t.pdispVal : 0;
        break;
    }
    case VBK_VAR: {
        VARIANT *v = (VARIANT *)d;
        if (!fresh) ole.VariantClear(v);
        if (!to_variant(*(const vbvar *)src, v)) ole.VariantInit(v);
        break;
    }
    case VBK_UDT: if (u) crec_put(u, src, d, fresh); break;
    }
}
static void crec_get_value(vb_i32 kind, const vb_udt *u, char *dst, const char *s);
static void crec_get(const vb_udt *u, char *dst, const char *src)
{
    size_t off = 0;
    for (int i = 0; i < u->nfields; i++) {
        const vb_ufield *f = &u->fields[i];
        size_t a; vb_i32 cnt;
        size_t sz = crec_field(f, dst, &a, &cnt);
        off = (off + a - 1) / a * a;
        if (f->arr == 2) {
            SAFEARRAY *sa = *(SAFEARRAY *const *)(src + off);
            vbarr *ar = (vbarr *)(dst + f->offset);
            if (sa) {
                VARTYPE et = VT_VARIANT;
                ole.SafeArrayGetVartype(sa, &et);
                vbvar t = arr_of(sa, et);
                if (t.vt & VT_ARRAY) { vb_afree(ar); vb_acopy(ar, t.u.a); }
            }
        } else if (f->arr == 1 && cnt) {
            vbarr *ar = (vbarr *)(dst + f->offset);
            size_t one = sz / (size_t)cnt;
            for (vb_i32 k = 0; k < cnt; k++)
                crec_get_value(f->kind, f->udt, ar->data + (size_t)k * (size_t)ar->esz, src + off + (size_t)k * one);
        } else if (f->arr == 0) crec_get_value(f->kind, f->udt, dst + f->offset, src + off);
        off += sz;
    }
}
static void crec_get_value(vb_i32 kind, const vb_udt *u, char *dst, const char *s)
{
    switch (kind) {
    case VBK_I2: case VBK_BOOL: memcpy(dst, s, 2); break;
    case VBK_I4: case VBK_R4: memcpy(dst, s, 4); break;
    case VBK_R8: case VBK_CY: case VBK_DATE: case VBK_I8: memcpy(dst, s, 8); break;
    case VBK_U8: *dst = *s; break;
    case VBK_STR: vb_sset((vbs *)dst, vbs_of(*(BSTR const *)s)); break;
    case VBK_OBJ: vb_oset((vbobj *)dst, rcw_of(*(IUnknown *const *)s)); break;
    case VBK_VAR: vb_vset((vbvar *)dst, from_variant((VARIANT *)s)); break;
    case VBK_UDT: if (u) crec_get(u, dst, s); break;
    }
}
/* a record argument of a vtable function: from the client's memory, and back (fresh: memory with nothing to free) */
static void rec_from_client(const vb_udt *u, void *mem, const void *p)
{ if (vb_com_own_default) crec_get(u, (char *)mem, (const char *)p); else vb_udt_from_native(u, mem, p); }
static void rec_to_client(const vb_udt *u, const void *mem, void *p, int fresh)
{ if (vb_com_own_default) crec_put(u, (const char *)mem, (char *)p, fresh); else vb_udt_to_native(u, mem, p); }

/* a function of the vtable: args[i] the address of the i-th argument as it was passed (for one passed by reference:
   the address of the pointer); the slot's procedure runs with them as Variants, the ByRef ones go back */
vb_i32 vb_comvt_call(void *t, vb_i32 slot, void **args)
{
    tearoff *to = (tearoff *)t;
    const vb_comslot *sl = &to->cv->slots[slot];
    if (to->owner->pinit) pinit_fire(to->owner);
    vbobj o = to->owner->obj;
    if (getenv("VBRT_TRACE")) fprintf(stderr, "com: %s.%s (vtable %s)\n", o->cls->name, sl->name, to->cv->iid ? to->cv->iid : "?");
    { extern void vb_mts_trace(const char *fmt, ...); vb_mts_trace("vtable call %s.%s", o->cls->name, sl->name); }
    vb_i32 argc = (vb_i32)strlen(sl->kinds), nk = argc;
    /* a ParamArray (P, the last: a SAFEARRAY ** of Variants, COM server): its elements, the procedure's arguments */
    SAFEARRAY *pa = 0; LONG palb = 0, paub = -1; VARIANT *pav = 0;
    if (nk && sl->kinds[nk - 1] == 'P') {
        nk--; argc--;
        SAFEARRAY **pp = *(SAFEARRAY ***)args[nk];
        pa = pp ? *pp : 0;
        if (pa && ole.SafeArrayGetDim(pa) == 1 && SUCCEEDED(ole.SafeArrayGetLBound(pa, 1, &palb)) &&
            SUCCEEDED(ole.SafeArrayGetUBound(pa, 1, &paub)) && paub >= palb &&
            SUCCEEDED(ole.SafeArrayAccessData(pa, (void **)&pav)))
            argc += (vb_i32)(paub - palb + 1);
        else pa = 0;
    }
    void *stash = vb_err_stash();
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    vb_i32 m = vb_mark();
    vbvar *argv = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    vbvar *orig = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    if (!argv || !orig) { free(argv); free(orig); if (pa) ole.SafeArrayUnaccessData(pa); vb_com_stack_leave(slim, stid); vb_err_unstash(stash); return E_OUTOFMEMORY; }
    for (vb_i32 i = nk; i < argc && !vb_errpend; i++) vb_vset(&argv[i], from_variant(&pav[i - nk]));
    if (pa) ole.SafeArrayUnaccessData(pa);
    for (vb_i32 i = 0; i < nk && !vb_errpend; i++) {
        char k = sl->kinds[i];
        void *p = (k >= 'A' && k <= 'Z') ? *(void **)args[i] : args[i];
        const vb_udt *ru = (k | 0x20) == 'r' && sl->udts ? (const vb_udt *)sl->udts[i] : 0;
        if (ru) {                               /* a record: a copy of the caller's, in the layout of the program */
            void *mem = calloc(1, (size_t)ru->size + 16);
            if (mem) {
                if (ru->init) ru->init(mem);
                rec_from_client(ru, mem, (k >= 'A' && k <= 'Z') ? p : args[i]);
                vb_vset(&argv[i], vb_v_rec(mem, ru));
                if (ru->free) ru->free(mem);
                free(mem);
            }
            vb_vset(&orig[i], argv[i]);
            continue;
        }
        vb_vset(&argv[i], p ? nat_in(k, p) : vb_v_empty());
        vb_vset(&orig[i], argv[i]);
    }
    vbvar r = vb_v_empty();
    vb_oaddref(o);
    if (!vb_errpend) r = sl->fn(o, argc, argv);
    HRESULT hr = S_OK;
    vb_i32 ri = (vb_i32)strlen(sl->kinds);      /* the native position of the [out, retval] */
    if (!vb_errpend) {
        for (vb_i32 i = 0; i < nk && !vb_errpend; i++) {
            char k = sl->kinds[i];
            const vb_udt *ru = k == 'R' && sl->udts ? (const vb_udt *)sl->udts[i] : 0;
            if (ru && *(void **)args[i]) {      /* a record ByRef: what the procedure left in it, back */
                void *mem = calloc(1, (size_t)ru->size + 16);
                if (mem) {
                    if (ru->init) ru->init(mem);
                    vb_v2rec(argv[i], ru, mem);
                    if (!vb_errpend) rec_to_client(ru, mem, *(void **)args[i], 0);
                    if (ru->free) ru->free(mem);
                    free(mem);
                }
                continue;
            }
            if (k >= 'A' && k <= 'Z' && *(void **)args[i] && val_changed(orig[i], argv[i]))
                nat_out(k, *(void **)args[i], argv[i], 0);
        }
        const vb_udt *rru = (sl->ret | 0x20) == 'r' && sl->udts ? (const vb_udt *)sl->udts[ri] : 0;
        if (rru && !vb_errpend && *(void **)args[ri]) {   /* a record the Function gives (DWRITE_MATRIX) */
            void *mem = calloc(1, (size_t)rru->size + 16);
            if (mem) {
                if (rru->init) rru->init(mem);
                vb_v2rec(r, rru, mem);
                if (!vb_errpend) rec_to_client(rru, mem, *(void **)args[ri], 1);
                if (rru->free) rru->free(mem);
                free(mem);
            }
        } else if ((sl->ret | 0x20) == 'o' && sl->oiid && !vb_errpend && *(void **)args[ri])
            nat_out_iface(*(void **)args[ri], r, sl->oiid);
        else if (sl->ret && !vb_errpend && *(void **)args[ri]) nat_out(sl->ret, *(void **)args[ri], r, 1);
    }
    if (vb_errpend) hr = error_out();
    /* (r: a temporary of the thunk, freed by vb_release as in ccw_invoke) */
    for (vb_i32 i = 0; i < argc; i++) { vb_vfree(&argv[i]); vb_vfree(&orig[i]); }
    free(argv); free(orig);
    vb_release(m);
    vb_orelease(o);
    vb_com_stack_leave(slim, stid);
    vb_err_unstash(stash);
    return hr;
}

/* the IDispatch half of a dual interface: by the DISPIDs of the type library, to the same procedures */
vb_i32 VB_STDCALL vb_comvt_invoke(void *t, vb_i32 id, const void *riid, vb_u32 lcid, vb_u16 flags, void *dpv, void *resv,
                                  void *eiv, vb_u32 *argerr)
{
    (void)riid; (void)lcid; (void)argerr;
    tearoff *to = (tearoff *)t;
    DISPPARAMS *dp = (DISPPARAMS *)dpv;
    VARIANT *res = (VARIANT *)resv;
    EXCEPINFO *ei = (EXCEPINFO *)eiv;
    { extern void vb_mts_trace(const char *fmt, ...); vb_mts_trace("invoke %s id %ld", to->owner->obj->cls->name, (long)id); }
    const vb_comslot *sl = 0;
    if (getenv("VBRT_TRACE")) fprintf(stderr, "com: Invoke %ld of %s\n", (long)id, to->owner->obj->cls->name);
    for (vb_i32 i = 0; i < to->cv->nslots; i++) {
        const vb_comslot *x = &to->cv->slots[i];
        if (x->memid != id) continue;
        int put = (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0;
        if (put == ((x->kind & (VBM_LET | VBM_SET)) != 0)) { sl = x; break; }
    }
    if (!sl) return DISP_E_MEMBERNOTFOUND;
    if (to->owner->pinit) pinit_fire(to->owner);
    vbobj o = to->owner->obj;
    vb_i32 argc = dp ? (vb_i32)dp->cArgs : 0;
    int put = (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0;
    const vb_member *mb = slot_member(o, sl->name, sl->kind);
    vb_i32 named = dp && !put ? (vb_i32)dp->cNamedArgs : 0;
    if (named > argc) named = argc;
    if (named && (!mb || !mb->pnames)) return DISP_E_NONAMEDARGS;
    if (named) {                                /* (Phase 65 part 2) named arguments: by the names of the parameters */
        char pn[32][256]; const char *pp[32]; vbvar av[64];
        if (argc > 64 || named > 32) return DISP_E_BADPARAMCOUNT;
        for (vb_i32 k = 0; k < named; k++) {
            if (param_index(mb->pnames, 0, pn[k], (size_t)dp->rgdispidNamedArgs[k]) < 0) return DISP_E_PARAMNOTFOUND;
            pp[k] = pn[k];
        }
        void *stash = vb_err_stash();
        unsigned long stid; char *slim = vb_com_stack_enter(&stid);
        vb_i32 m = vb_mark(), n = 0;
        const char *names[32]; vb_i32 nn = 0;
        for (vb_i32 k = argc - 1; k >= named; k--) av[n++] = from_variant(&dp->rgvarg[k]);
        for (vb_i32 k = named - 1; k >= 0; k--) { av[n++] = from_variant(&dp->rgvarg[k]); names[nn++] = pp[k]; }
        vb_oaddref(o);
        vbvar r = vb_errpend ? vb_v_empty() : vb_late_on(o, sl->name, (flags & DISPATCH_PROPERTYGET) && !(flags & DISPATCH_METHOD)
                                                      ? VBM_GET : VBM_METHOD, n, av, nn, names);
        HRESULT hr = S_OK;
        if (!vb_errpend && res) { if (!to_variant(r, res)) ole.VariantInit(res); }
        if (vb_errpend) {
            extern void vb_err_pending_helpinfo(vbs *hfile, vb_i32 *ctx);
            vb_i32 num, ctx = 0; vbs src = { 0, 0, 0 }, desc = { 0, 0, 0 }, hf = { 0, 0, 0 };
            vb_err_pending_parts(&num, &src, &desc);
            vb_err_pending_helpinfo(&hf, &ctx);
            vb_err_leave_pending();             /* (Phase 65 part 3: it stays in the server's Err, as VB6's) */
            if (ei) {
                memset(ei, 0, sizeof *ei);
                ei->scode = num > 0 && num < 65536 ? (SCODE)(0x800A0000u | (vb_u32)num) : (SCODE)num;
                ei->bstrSource = bstr_of(src); ei->bstrDescription = bstr_of(desc);
                if (hf.len) ei->bstrHelpFile = bstr_of(hf);
                ei->dwHelpContext = (DWORD)ctx;
            }
            hr = DISP_E_EXCEPTION;
        }
        vb_release(m);
        vb_orelease(o);
        vb_com_stack_leave(slim, stid);
        vb_err_unstash(stash);
        return hr;
    }
    /* the number of arguments, as VB6's IDispatch checks it: too few DISP_E_PARAMNOTOPTIONAL (the client's 449),
       arguments to a property without parameters DISP_E_NOTACOLLECTION (451), too many DISP_E_BADPARAMCOUNT (450)
       (oracle DEV-65B: VB6's client against VB6's server, out-ra2 / out-dc2) */
    if (mb) {
        vb_i32 given = argc, need = mb->nparams - mb->nopt;
        if (given < need) return DISP_E_PARAMNOTOPTIONAL;
        if (given > 0 && mb->nparams == 0 && (mb->kind & VBM_GET) && !put) return DISP_E_NOTACOLLECTION;
        if (given > mb->nparams && mb->nopt == 0) return DISP_E_BADPARAMCOUNT;
    }
    /* a parameter ByRef of a type (Long *): what DispInvoke takes, a VT_BYREF of that type, or Type mismatch (VB6:
       a Variant of VBScript given to ByRef n As Long, oracle DEV-21 vbs.txt "byref: 13") */
    for (vb_i32 i = 0; i < argc && sl->kinds[i]; i++) {
        char k = sl->kinds[i];
        if (k < 'A' || k > 'Z' || k == 'V' || k == 'A' || k == 'R' || k == 'P') continue;
        VARTYPE want = (VARTYPE)(VT_BYREF | kind_vt(k)), got = dp->rgvarg[argc - 1 - i].vt;
        if (k == 'O' && (got == (VT_BYREF | VT_UNKNOWN) || got == (VT_BYREF | VT_DISPATCH))) continue;
        if (got != want && got != VT_ERROR) { if (argerr) *argerr = (vb_u32)(argc - 1 - i); return DISP_E_TYPEMISMATCH; }
    }
    void *stash = vb_err_stash();
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    vb_i32 m = vb_mark();
    vbvar *argv = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    vbvar *orig = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    if (!argv || !orig) { free(argv); free(orig); vb_com_stack_leave(slim, stid); vb_err_unstash(stash); return E_OUTOFMEMORY; }
    for (vb_i32 i = 0; i < argc && !vb_errpend; i++) {
        vb_vset(&argv[i], from_variant(&dp->rgvarg[argc - 1 - i]));
        vb_vset(&orig[i], argv[i]);
    }
    vbvar r = vb_v_empty();
    vb_oaddref(o);
    if (argc > 0) {                             /* (Phase 65 part 3) the client's variables (VT_BYREF): VB6's rules */
        vb_u32 lr = 0, lv = 0;
        for (vb_i32 i = 0; i < argc && i < 32; i++) {
            VARTYPE t = dp->rgvarg[argc - 1 - i].vt;
            if (t & VT_BYREF) { lr |= 1u << i; if ((t & ~VT_BYREF) == VT_VARIANT) lv |= 1u << i; }
        }
        vb_lateref_set(argv, lr, lv, 0);
    }
    vb_lateref_failed = 0;
    if (!vb_errpend) r = sl->fn(o, argc, argv);
    vb_lateref_set(0, 0, 0, 0);
    HRESULT hr = S_OK;
    if (vb_errpend && vb_lateref_failed) {      /* (an argument refused: DispInvoke's HRESULT, as VB6's server) */
        hr = vb_lateref_failed == 6 ? DISP_E_OVERFLOW : DISP_E_TYPEMISMATCH;
        vb_err_clear_pending();
    }
    vb_lateref_failed = 0;
    if (!vb_errpend) dispatch_byref_back(dp, argc, orig, argv);
    for (vb_i32 i = 0; i < argc; i++) vb_vfree(&orig[i]);
    free(orig);
    if (!vb_errpend && res) { if (!to_variant(r, res)) ole.VariantInit(res); }
    if (vb_errpend) {
        extern void vb_err_pending_helpinfo(vbs *hfile, vb_i32 *ctx);
        vb_i32 num, ctx = 0; vbs src = { 0, 0, 0 }, desc = { 0, 0, 0 }, hf = { 0, 0, 0 };
        vb_err_pending_parts(&num, &src, &desc);
        vb_err_pending_helpinfo(&hf, &ctx);     /* (the help file and context: VB6's EXCEPINFO, oracle DEV-65B Fail1) */
        vb_err_leave_pending();                 /* (Phase 65 part 3: it stays in the server's Err, as VB6's) */
        if (ei) {
            memset(ei, 0, sizeof *ei);
            ei->scode = num > 0 && num < 65536 ? (SCODE)(0x800A0000u | (vb_u32)num) : (SCODE)num;
            ei->bstrSource = bstr_of(src); ei->bstrDescription = bstr_of(desc);
            if (hf.len) ei->bstrHelpFile = bstr_of(hf);
            ei->dwHelpContext = (DWORD)ctx;
        }
        hr = DISP_E_EXCEPTION;
    }
    /* (r: a temporary of the thunk, freed by vb_release) */
    for (vb_i32 i = 0; i < argc; i++) vb_vfree(&argv[i]);
    free(argv);
    vb_release(m);
    vb_orelease(o);
    vb_com_stack_leave(slim, stid);
    vb_err_unstash(stash);
    return hr;
}

/* ---------------------------------------------------------------- events: a sink on the connection point
 * The handlers are the named tables of the WithEvents variables (src->sinks): the sink gives the name of the event
 * (from the DISPID: the table the compiler made from the type library, else the type information of the source) to
 * vb_fire_named, the arguments as Variants and the ByRef ones back. */
typedef struct evsink {
    const IDispatchVtbl *vtbl;
    LONG refs;
    comobj *owner;                              /* (no reference: the object disconnects before it goes) */
    IID iid;
    const vb_comev *desc;
    ITypeInfo *ti;                              /* the source interface, when the compiler gave no names */
    IConnectionPoint *cp;
    DWORD cookie;
    void (*cb)(void *ctx, const char *name, vb_i32 argc, vbvar *argv);   /* an ActiveX control of a form: to the forms runtime */
    void *ctx;
} evsink;

static const GUID g_IID_IConnectionPointContainer = { 0xB196B284, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };

static HRESULT STDMETHODCALLTYPE ev_qi(IDispatch *This, REFIID riid, void **pv)
{
    evsink *k = (evsink *)This;
    if (IsEqualGUID(riid, &g_IID_IUnknown) || IsEqualGUID(riid, &g_IID_IDispatch) || IsEqualGUID(riid, &k->iid)) {
        *pv = This; IDispatch_AddRef(This); return S_OK;
    }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE ev_addref(IDispatch *This) { return (ULONG)InterlockedIncrement(&((evsink *)This)->refs); }
static ULONG STDMETHODCALLTYPE ev_release(IDispatch *This)
{
    evsink *k = (evsink *)This;
    LONG n = InterlockedDecrement(&k->refs);
    if (n) return (ULONG)n;
    if (k->ti) ITypeInfo_Release(k->ti);
    free(k);
    return 0;
}
static HRESULT STDMETHODCALLTYPE ev_tic(IDispatch *This, UINT *n) { (void)This; *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE ev_ti(IDispatch *This, UINT i, LCID l, ITypeInfo **t)
{ (void)This; (void)i; (void)l; *t = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ev_ids(IDispatch *This, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *ids)
{ (void)This; (void)r; (void)n; (void)l; for (UINT i = 0; i < c; i++) ids[i] = DISPID_UNKNOWN; return DISP_E_UNKNOWNNAME; }

static HRESULT STDMETHODCALLTYPE ev_invoke(IDispatch *This, DISPID id, REFIID riid, LCID lcid, WORD flags,
                                           DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *argerr)
{
    (void)riid; (void)lcid; (void)flags; (void)ei; (void)argerr;
    evsink *k = (evsink *)This;
    if (!k->owner) return S_OK;
    char name[128]; name[0] = 0;
    if (k->desc) {
        for (vb_i32 i = 0; i < k->desc->n; i++)
            if (k->desc->ids[i] == id) { strncpy(name, k->desc->names[i], sizeof name - 1); name[sizeof name - 1] = 0; break; }
    } else if (k->ti) {
        BSTR b = 0; UINT got = 0;
        if (SUCCEEDED(ITypeInfo_GetNames(k->ti, id, &b, 1, &got)) && got && b) {
            WideCharToMultiByte(CP_UTF8, 0, b, -1, name, sizeof name, 0, 0);
            for (char *p = name; *p; p++) *p = (char)tolower((unsigned char)*p);
            ole.SysFreeString(b);
        }
    }
    if (!name[0]) return S_OK;                  /* an event no handler can have */
    vbobj src = (vbobj)k->owner;
    vb_oaddref(src);
    vb_i32 argc = dp ? (vb_i32)dp->cArgs : 0;
    vb_i32 m = vb_mark();
    vbvar *argv = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
    if (argv) {
        vbvar *orig = (vbvar *)calloc((size_t)(argc ? argc : 1), sizeof(vbvar));
        for (vb_i32 i = 0; i < argc && !vb_errpend; i++) {
            vbvar v = from_variant(&dp->rgvarg[argc - 1 - i]);
            if (vb_errpend) { vb_err_clear_pending(); v = vb_v_empty(); }   /* a type VB cannot have (PostData of
                                                   BeforeNavigate2 of IE, 458): Empty, and the event still comes */
            vb_vset(&argv[i], v);
            if (orig) vb_vset(&orig[i], argv[i]);
        }
        if (!vb_errpend) { if (k->cb) k->cb(k->ctx, name, argc, argv); else vb_fire_named(src, name, argc, argv); }
        for (vb_i32 i = 0; i < argc && !vb_errpend; i++) {   /* ByRef (Cancel As Boolean ...): back to the source */
            VARIANT *a = &dp->rgvarg[argc - 1 - i];
            if (!(a->vt & VT_BYREF) || (orig && !val_changed(orig[i], argv[i]))) continue;
            VARIANT nv;
            if (!to_variant(argv[i], &nv)) break;
            if (a->vt == (VT_BYREF | VT_VARIANT)) { ole.VariantClear(a->pvarVal); *a->pvarVal = nv; continue; }
            VARIANT cv; ole.VariantInit(&cv);
            if (SUCCEEDED(ole.VariantChangeType(&cv, &nv, 0, (VARTYPE)(a->vt & ~VT_BYREF)))) {
                switch (a->vt & ~VT_BYREF) {
                case VT_I2: *a->piVal = cv.iVal; break;
                case VT_I4: *a->plVal = cv.lVal; break;
                case VT_R4: *a->pfltVal = cv.fltVal; break;
                case VT_R8: *a->pdblVal = cv.dblVal; break;
                case VT_BOOL: *a->pboolVal = cv.boolVal; break;
                case VT_UI1: *a->pbVal = cv.bVal; break;
                case VT_CY: *a->pcyVal = cv.cyVal; break;
                case VT_DATE: *a->pdate = cv.date; break;
                case VT_BSTR: ole.SysFreeString(*a->pbstrVal); *a->pbstrVal = cv.bstrVal; cv.vt = VT_EMPTY; break;
                }
            }
            ole.VariantClear(&cv);
            ole.VariantClear(&nv);
        }
        for (vb_i32 i = 0; i < argc; i++) { vb_vfree(&argv[i]); if (orig) vb_vfree(&orig[i]); }
        free(argv); free(orig);
    }
    if (res) ole.VariantInit(res);
    vb_release(m);
    vb_orelease(src);
    return S_OK;                                /* (an error of a handler stays pending: VB6 reports it) */
}
static const IDispatchVtbl ev_vtbl = { ev_qi, ev_addref, ev_release, ev_tic, ev_ti, ev_ids, ev_invoke };

static void ev_disconnect(comobj *c)
{
    evsink *k = c->sink;
    if (!k) return;
    c->sink = 0;
    k->owner = 0;
    if (k->cp) { IConnectionPoint_Unadvise(k->cp, k->cookie); IConnectionPoint_Release(k->cp); k->cp = 0; }
    IDispatch_Release((IDispatch *)k);
}

/* the default source interface: from what the compiler knew (the end of a table of handlers), else IProvideClassInfo */
static int ev_source(comobj *c, IID *iid, const vb_comev **desc, ITypeInfo **ti)
{
    *desc = 0; *ti = 0;
    for (vb_sink *s = c->h.sinks; s; s = s->next) {
        const vb_member *m = (const vb_member *)s->handlers;
        while (m && m->name) m++;
        if (m && m->kind == VBM_COMEV && m->fn) {
            const vb_comev *d = (const vb_comev *)(void *)m->fn;
            WCHAR w[64];
            if (MultiByteToWideChar(CP_UTF8, 0, d->iid, -1, w, 64) > 0 && SUCCEEDED(ole.CLSIDFromString(w, iid))) {
                *desc = d; return 1;
            }
        }
    }
    IProvideClassInfo *pci = 0;
    ITypeInfo *cti = 0;
    if (FAILED(IUnknown_QueryInterface(c->unk, &g_IID_IProvideClassInfo, (void **)&pci)) || !pci) return 0;
    HRESULT hr = IProvideClassInfo_GetClassInfo(pci, &cti);
    IProvideClassInfo_Release(pci);
    if (FAILED(hr) || !cti) return 0;
    TYPEATTR *ta = 0;
    int ok = 0;
    if (SUCCEEDED(ITypeInfo_GetTypeAttr(cti, &ta)) && ta) {
        for (UINT i = 0; i < ta->cImplTypes && !ok; i++) {
            INT fl = 0; HREFTYPE h;
            if (FAILED(ITypeInfo_GetImplTypeFlags(cti, i, &fl)) || !(fl & IMPLTYPEFLAG_FSOURCE) || !(fl & IMPLTYPEFLAG_FDEFAULT))
                continue;
            ITypeInfo *st = 0;
            if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(cti, i, &h)) && SUCCEEDED(ITypeInfo_GetRefTypeInfo(cti, h, &st)) && st) {
                TYPEATTR *sa = 0;
                if (SUCCEEDED(ITypeInfo_GetTypeAttr(st, &sa)) && sa) { *iid = sa->guid; ITypeInfo_ReleaseTypeAttr(st, sa); ok = 1; *ti = st; }
                else ITypeInfo_Release(st);
            }
        }
        ITypeInfo_ReleaseTypeAttr(cti, ta);
    }
    ITypeInfo_Release(cti);
    return ok;
}

void vb_com_wev(vbobj o)
{
    o = vb_oid(o);
    if (!vb_is_com(o) || !ole_load()) return;
    comobj *c = (comobj *)o;
    if (!o->sinks) { ev_disconnect(c); return; }
    if (c->sink) return;
    IID iid; const vb_comev *desc; ITypeInfo *ti;
    if (!ev_source(c, &iid, &desc, &ti)) {      /* no events to connect to (VB6 says so when it compiles) */
        if (getenv("VBRT_TRACE")) fprintf(stderr, "com: %s: no source interface\n", o->cls->name);
        return;
    }
    IConnectionPointContainer *cpc = 0;
    IConnectionPoint *cp = 0;
    if (FAILED(IUnknown_QueryInterface(c->unk, &g_IID_IConnectionPointContainer, (void **)&cpc)) || !cpc) {
        if (ti) ITypeInfo_Release(ti);
        return;
    }
    HRESULT hr = IConnectionPointContainer_FindConnectionPoint(cpc, &iid, &cp);
    IConnectionPointContainer_Release(cpc);
    if (FAILED(hr) || !cp) {
        if (getenv("VBRT_TRACE")) fprintf(stderr, "com: %s: no connection point (%08lx)\n", o->cls->name, (unsigned long)hr);
        if (ti) ITypeInfo_Release(ti);
        return;
    }
    evsink *k = (evsink *)calloc(1, sizeof *k);
    if (!k) { IConnectionPoint_Release(cp); if (ti) ITypeInfo_Release(ti); vb_raise(7); return; }
    k->vtbl = &ev_vtbl; k->refs = 1; k->owner = c; k->iid = iid; k->desc = desc; k->ti = ti;
    if (FAILED(IConnectionPoint_Advise(cp, (IUnknown *)k, &k->cookie))) {
        IConnectionPoint_Release(cp); IDispatch_Release((IDispatch *)k); return;
    }
    k->cp = cp;
    c->sink = k;
    if (getenv("VBRT_TRACE")) fprintf(stderr, "com: events of %s connected (%s)\n", o->cls->name, desc ? "type library" : "class info");
}

/* ---------------------------------------------------------------- early binding
 * x.Member of a variable As Lib.IFace: QueryInterface for IFace (kept per object), then the function of its vtable
 * with the types of the type library (DispCallFunc: stdcall on win32, the x64 convention on win64); HRESULT and
 * IErrorInfo -> Err; ByRef values back into the arguments (the caller copies them into its variables) */
static IUnknown *com_iface_of(comobj *c, const char *iid)
{
    for (int i = 0; i < c->nifs; i++) if (c->ifs[i].iid == iid) return c->ifs[i].p;
    WCHAR w[64]; IID g; IUnknown *p = 0;
    if (MultiByteToWideChar(CP_UTF8, 0, iid, -1, w, 64) <= 0 || FAILED(ole.CLSIDFromString(w, &g)) ||
        FAILED(IUnknown_QueryInterface(c->unk, &g, (void **)&p)))
        p = 0;
    /* no such interface, but the object was made from another pointer than its IUnknown: that pointer, as VB6 passes
       what the variable holds (The trick's CustomRenderer: vbaObjSetAddref cSimpSink, ObjPtr(cSink) - a sink whose
       QueryInterface does not give ID2D1SimplifiedGeometrySink on some systems; error 13 before) */
    if (!p && c->given) { p = c->given; IUnknown_AddRef(p); }
    void *nt = realloc(c->ifs, sizeof *c->ifs * (size_t)(c->nifs + 1));
    if (nt) { c->ifs = nt; c->ifs[c->nifs].iid = iid; c->ifs[c->nifs].p = p; c->nifs++; }
    return p;
}

/* ObjPtr of an object of COM: its interface (the variable's, else IDispatch / IUnknown), kept by the object, as a
   number for the Declares (VB6: ObjPtr(pps) is the IPropertyStore pointer) */
vb_i32 vb_objptr_com(vbobj o, const char *iid)
{
    comobj *c = (comobj *)o;
    IUnknown *p = iid ? com_iface_of(c, iid) : 0;
    /* (no IDispatch: the pointer a DLL gave, as VB6 keeps it in the variable - SHGetDesktopFolder's IShellFolder, whose
       vtable wqweto's PrintersCombo calls with DispCallFunc(ObjPtr(...)); its IUnknown was another one: a crash) */
    if (!p) p = c->disp ? (IUnknown *)c->disp : c->given ? c->given : c->unk;
    return p ? vb_varptr(p, (vb_i32)sizeof(void *)) : 0;
}

/* an object (a value of the program) as the interface iid wants (0: IDispatch), a reference the caller releases */
static IUnknown *obj_as(vbvar v, const char *iid)
{
    VARIANT t;
    if (v.vt != VT_DISPATCH || !v.u.o || !to_variant(v, &t)) return 0;
    IUnknown *u = t.punkVal;
    if (!iid) return u;
    WCHAR w[64]; IID g; IUnknown *p = 0;
    if (MultiByteToWideChar(CP_UTF8, 0, iid, -1, w, 64) > 0 && SUCCEEDED(ole.CLSIDFromString(w, &g)))
        IUnknown_QueryInterface(u, &g, (void **)&p);
    IUnknown_Release(u);
    if (!p && vb_is_com(v.u.o)) {               /* the pointer it was made from (com_iface_of: vbaObjSetAddref) */
        comobj *c = (comobj *)vb_oid(v.u.o);
        if (c->given) { p = c->given; IUnknown_AddRef(p); }
    }
    if (!p) vb_raise(13);                       /* not that interface: Type mismatch */
    return p;
}

/* (Phase 66) the DataSource interface of msdatsrc.tlb on an object of a data source class of the program
   (DataSourceBehavior = vbDataSource): what a consumer of Windows asks it - Microsoft's MSDAOSP with Data Source=Proj.Class
   of an ActiveX DLL of LinBASIC Studio, a control of VB6: getDataMember gives what Class_GetDataMember gives, as the
   interface riid (an OLE DB Simple Provider of the program: its OLEDBSimpleProvider) */
/* VB6 asks the class once for each data member: what it gave, again (oracle d_osp2 with an ActiveX DLL of LinBASIC) */
typedef struct dsrc_kept { vbobj obj, got; char *member; struct dsrc_kept *next; } dsrc_kept;
static dsrc_kept *dsrc_list;
static void dsrc_forget(vbobj o)
{
    for (dsrc_kept **pp = &dsrc_list; *pp; ) {
        dsrc_kept *k = *pp;
        if (k->obj != o) { pp = &k->next; continue; }
        *pp = k->next;
        vb_orelease(k->got); free(k->member); free(k);
    }
}
static HRESULT STDMETHODCALLTYPE dsrc_getdatamember(void *t, BSTR dm, REFIID riid, IUnknown **pp)
{
    if (!pp) return E_POINTER;
    *pp = 0;
    vbobj o = ((tearoff *)t)->owner->obj;
    void *stash = vb_err_stash();
    vb_i32 m = vb_mark();
    vbvar a[2] = { vb_v_s(vbs_of(dm)), vb_v_obj(0) };
    char *key = strdup(vb_stoutf8(a[0].u.s));
    dsrc_kept *kept = 0;
    for (dsrc_kept *k = dsrc_list; k; k = k->next) if (k->obj == o && !strcmp(k->member, key)) { kept = k; break; }
    if (kept) a[1] = vb_v_obj(kept->got);
    else vb_late_o(o, "lb_getdatamember", VBM_METHOD, 2, a);
    HRESULT hr = S_OK;
    if (vb_errpend) hr = error_out();
    else if (a[1].vt == VT_DISPATCH && a[1].u.o) {
        if (!kept) {
            dsrc_kept *k = (dsrc_kept *)calloc(1, sizeof *k);
            if (k) { k->obj = o; k->got = vb_oid(a[1].u.o); vb_oaddref(k->got); k->member = key; key = 0; k->next = dsrc_list; dsrc_list = k; }
        }
        IUnknown *u = obj_as(a[1], 0);
        if (vb_errpend) { vb_err_clear_pending(); u = 0; }
        if (u) { hr = IUnknown_QueryInterface(u, riid, (void **)pp); IUnknown_Release(u); }
        else hr = E_NOINTERFACE;
    }
    free(key);
    vb_release(m);
    vb_err_unstash(stash);
    return hr;
}
static HRESULT STDMETHODCALLTYPE dsrc_getname(void *t, LONG i, BSTR *pb) { (void)t; (void)i; if (pb) *pb = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE dsrc_getcount(void *t, LONG *pn) { (void)t; if (!pn) return E_POINTER; *pn = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE dsrc_listener(void *t, IUnknown *l) { (void)t; (void)l; return S_OK; }
static void *const dsrc_vtbl[] = { (void *)vb_comvt_qi, (void *)vb_comvt_addref, (void *)vb_comvt_release,
    (void *)dsrc_getdatamember, (void *)dsrc_getname, (void *)dsrc_getcount, (void *)dsrc_listener, (void *)dsrc_listener };
static const vb_comvt dsrc_cv = { "{7C0FFAB3-CD84-11D0-949A-00A0C91110ED}", 0, 0, 0, dsrc_vtbl };

/* (vtable phase) a Collection of a server given to its client as VBA's _Collection ({A4C46780-499F-101B-BB78-
   00AA00383CBB}, dual: Item 7, Add 8, Count 9, Remove 10, _NewEnum 11; DISPIDs 0, 1, 2, 3, -4), as VB6 gives its
   Collections: a client compiled against a type library that types it _Collection (Public C As New Collection of a
   class: oracle VB-TESTS/DEV-VT VtB B05) calls these places of its vtable. Errors as the server's (error_out) */
static int coll6_missing(const VARIANT *v)
{
    return !v || (v->vt == VT_ERROR && (vb_u32)v->scode == 0x80020004u);
}
/* the Collection's own member, its arguments from the client's VARIANTs (trailing missing ones left out) */
static HRESULT coll6_call(void *t, const char *name, vb_i32 kind, VARIANT **in, int nin, VARIANT *res, LONG *count)
{
    vbobj o = ((tearoff *)t)->owner->obj;
    while (nin > 1 && coll6_missing(in[nin - 1])) nin--;
    void *stash = vb_err_stash();
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    vb_i32 m = vb_mark();
    vbvar a[4];
    for (int i = 0; i < nin && !vb_errpend; i++) a[i] = in[i] ? from_variant(in[i]) : vb_v_empty();
    vbvar r = vb_v_empty();
    vb_oaddref(o);
    if (!vb_errpend) r = vb_late_o(o, name, kind, nin, a);
    HRESULT hr = S_OK;
    if (!vb_errpend && res && !to_variant(r, res)) ole.VariantInit(res);
    if (!vb_errpend && count) *count = (LONG)vb_v2l(r);
    if (vb_errpend) hr = error_out();
    vb_release(m);
    vb_orelease(o);
    vb_com_stack_leave(slim, stid);
    vb_err_unstash(stash);
    return hr;
}
static HRESULT STDMETHODCALLTYPE coll6_item(void *t, VARIANT *ix, VARIANT *ret)
{
    if (!ret) return E_POINTER;
    ole.VariantInit(ret);
    VARIANT *in[1] = { ix };
    return coll6_call(t, "item", VBM_METHOD | VBM_GET, in, 1, ret, 0);
}
static HRESULT STDMETHODCALLTYPE coll6_add(void *t, VARIANT *item, VARIANT *key, VARIANT *before, VARIANT *after)
{
    VARIANT *in[4] = { item, key, before, after };
    return coll6_call(t, "add", VBM_METHOD, in, 4, 0, 0);
}
static HRESULT STDMETHODCALLTYPE coll6_count(void *t, LONG *n)
{
    if (!n) return E_POINTER;
    *n = 0;
    return coll6_call(t, "count", VBM_GET, 0, 0, 0, n);
}
static HRESULT STDMETHODCALLTYPE coll6_remove(void *t, VARIANT *ix)
{
    VARIANT *in[1] = { ix };
    return coll6_call(t, "remove", VBM_METHOD, in, 1, 0, 0);
}
static HRESULT STDMETHODCALLTYPE coll6_newenum(void *t, IUnknown **pp)
{
    if (!pp) return E_POINTER;
    *pp = (IUnknown *)ccw_enum(((tearoff *)t)->owner->obj);
    return *pp ? S_OK : E_FAIL;
}
/* its IDispatch: the DISPIDs of _Collection; the type information that of the object (ccw_tic / ccw_ti) */
static HRESULT STDMETHODCALLTYPE coll6_tic(void *t, UINT *n) { return ccw_tic((IDispatch *)((tearoff *)t)->owner, n); }
static HRESULT STDMETHODCALLTYPE coll6_ti(void *t, UINT i, LCID l, ITypeInfo **ti)
{
    return ccw_ti((IDispatch *)((tearoff *)t)->owner, i, l, ti);
}
static HRESULT STDMETHODCALLTYPE coll6_ids(void *t, REFIID riid, LPOLESTR *names, UINT n, LCID lcid, DISPID *ids)
{
    (void)t; (void)riid; (void)lcid;
    static const struct { const WCHAR *n; DISPID id; } tab[] = { { L"item", 0 }, { L"add", 1 }, { L"count", 2 },
                                                              { L"remove", 3 }, { L"_newenum", -4 } };
    HRESULT hr = S_OK;
    for (UINT i = 0; i < n; i++) {
        ids[i] = DISPID_UNKNOWN;
        if (i) { hr = DISP_E_UNKNOWNNAME; continue; }          /* (no named arguments) */
        for (size_t k = 0; k < sizeof tab / sizeof tab[0]; k++) if (names[i] && !_wcsicmp(names[i], tab[k].n)) ids[i] = tab[k].id;
        if (ids[i] == DISPID_UNKNOWN) hr = DISP_E_UNKNOWNNAME;
    }
    return hr;
}
static HRESULT STDMETHODCALLTYPE coll6_invoke(void *t, DISPID id, REFIID riid, LCID lcid, WORD flags, DISPPARAMS *dp,
                                              VARIANT *res, EXCEPINFO *ei, UINT *argerr)
{
    (void)riid; (void)lcid; (void)ei; (void)argerr;
    UINT n = dp ? dp->cArgs : 0;
    if (dp && dp->cNamedArgs) return DISP_E_NONAMEDARGS;
    VARIANT *in[4] = { 0, 0, 0, 0 };
    for (UINT i = 0; i < n && i < 4; i++) in[i] = &dp->rgvarg[n - 1 - i];   /* (rgvarg: the last argument first) */
    VARIANT tmp; ole.VariantInit(&tmp);
    switch (id) {
    case 0: {                                   /* Item (the default member) */
        if (n != 1) return DISP_E_BADPARAMCOUNT;
        HRESULT hr = coll6_item(t, in[0], res ? res : &tmp);
        if (!res) ole.VariantClear(&tmp);
        return hr;
    }
    case 1: if (n < 1 || n > 4) return DISP_E_BADPARAMCOUNT;
            return coll6_call(t, "add", VBM_METHOD, in, (int)n, 0, 0);
    case 2: {
        if (n) return DISP_E_BADPARAMCOUNT;
        LONG c = 0;
        HRESULT hr = coll6_count(t, &c);
        if (SUCCEEDED(hr) && res) { ole.VariantInit(res); res->vt = VT_I4; res->lVal = c; }
        return hr;
    }
    case 3: if (n != 1) return DISP_E_BADPARAMCOUNT;
            return coll6_remove(t, in[0]);
    case -4: {
        IUnknown *u = 0;
        HRESULT hr = coll6_newenum(t, &u);
        if (SUCCEEDED(hr) && res) { ole.VariantInit(res); res->vt = VT_UNKNOWN; res->punkVal = u; }
        else if (u) IUnknown_Release(u);
        return hr;
    }
    }
    (void)flags;
    return DISP_E_MEMBERNOTFOUND;
}
static void *const coll6_vtbl[] = { (void *)vb_comvt_qi, (void *)vb_comvt_addref, (void *)vb_comvt_release,
    (void *)coll6_tic, (void *)coll6_ti, (void *)coll6_ids, (void *)coll6_invoke,
    (void *)coll6_item, (void *)coll6_add, (void *)coll6_count, (void *)coll6_remove, (void *)coll6_newenum };
static const vb_comvt coll6_cv = { "{A4C46780-499F-101B-BB78-00AA00383CBB}", 1, 0, 0, coll6_vtbl };

/* (Phase 67 part 2) IPersistStream / IPersistStreamInit / IPersist of an object of a Persistable class of the program
   (GetClassID: its class's CLSID; Save: the stream of its Class_WriteProperties - the forms runtime's PropertyBag
   stream, the same bytes as VB6's -; Load: Class_ReadProperties from it) and of the runtime's ADO Recordset (its
   CLSID; Save: the ADTG of Recordset.Save, as ADO's own Recordset writes it): what MSMQ's Body asks
   (OleSaveToStream; on receiving, OleLoadFromStream makes the object with CoCreateInstance - the class factory of a
   COM server of the program - and loads it). VB6 fires Class_InitProperties of such an object only on its first call
   or InitNew, not when it is loaded (oracle DEV-67 m_obj: "read;" only): the class factory leaves it (pinit) */
static const IID iid_persist_lb = { 0x0000010C, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const IID iid_pstm_lb = { 0x00000109, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const IID iid_pstmi_lb = { 0x7FD52380, 0x4E07, 0x101B, { 0xAE, 0x2D, 0x08, 0x00, 0x2B, 0x2E, 0xC7, 0x13 } };
static const unsigned char clsid_rs_lb[16] = { 0x35, 0x05, 0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xAA, 0, 0x6D, 0x2E, 0xA4 };
static const unsigned char clsid_adtg_lb[16] = { 0xB6, 0x92, 0xF2, 0x3F, 0x04, 0xB2, 0xCF, 0x11, 0x8D, 0x23, 0x00, 0xAA, 0x00, 0x5F, 0xFE, 0x58 };
static int pstm_is_rs(vbobj o)
{
    if (!o || o->cls->persist || vb_is_com(o)) return 0;
    vb_i32 m = vb_mark();                       /* (the runtime's Recordset - libvbdb's: TypeName Recordset) */
    int r = !strcmp(vb_stoutf8(vb_otypename(o)), "Recordset");
    vb_release(m);
    return r;
}
static int pstm_wanted(vbobj o, REFIID riid)
{
    if (!IsEqualGUID(riid, &iid_pstm_lb) && !IsEqualGUID(riid, &iid_pstmi_lb) && !IsEqualGUID(riid, &iid_persist_lb)) return 0;
    return (o && o->cls->persist) || pstm_is_rs(o);
}
/* the hooks of the forms runtime (propstream.inc); a program of the runtime's DLLs that did not load vbforms.dll
   (tcc's link of the IDE of Windows): loaded now, its start sets them */
static int ps_hooks_ready(void)
{
    if (!vb_ps_save_hook && !GetModuleHandleA("vbforms.dll")) LoadLibraryA("vbforms.dll");
    return vb_ps_save_hook && vb_ps_into_hook;
}
static void pinit_fire(ccw *w)
{
    w->pinit = 0;
    void *stash = vb_err_stash();
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    vb_persist_init(w->obj);
    vb_com_stack_leave(slim, stid);
    vb_err_unstash(stash);
}
void vb_com_persist_pending(vbobj o)            /* (comserver.c: a new object of a Persistable class) */
{
    for (ccw *w = ccws; w; w = w->next) if (w->obj == o) { w->pinit = 1; return; }
}
static HRESULT STDMETHODCALLTYPE pstm_classid(void *t, CLSID *c)
{
    if (!c) return E_POINTER;
    vbobj o = ((tearoff *)t)->owner->obj;
    memcpy(c, o->cls->persist ? o->cls->persist->clsid : clsid_rs_lb, 16);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE pstm_dirty(void *t) { (void)t; return S_OK; }
/* the bytes of the object's stream (without the CLSID) */
static int pstm_bytes(vbobj o, unsigned char **out, int *n)
{
    *out = 0; *n = 0;
    if (o->cls->persist) {
        int (*save)(vbobj, unsigned char **, int *) = ps_hooks_ready() ? vb_ps_save_hook : 0;
        unsigned char *b = 0; int k = 0;
        if (!save || save(o, &b, &k) || vb_errpend || k < 16) { free(b); return -1; }
        memmove(b, b + 16, (size_t)(k - 16));
        *out = b; *n = k - 16;
        return 0;
    }
    /* the Recordset: Save into a file (ADTG), its bytes after ADTG's CLSID */
    char dir[MAX_PATH], path[MAX_PATH];
    if (!GetTempPathA(sizeof dir, dir) || !GetTempFileNameA(dir, "lbr", 0, path)) return -1;
    DeleteFileA(path);
    vb_i32 m = vb_mark();
    vbvar a[2] = { vb_v_s(vb_sfromutf8(path)), vb_v_l(0) };
    vb_late_o(o, "save", VBM_METHOD, 2, a);
    vb_release(m);
    if (vb_errpend) { DeleteFileA(path); return -1; }
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *b = (unsigned char *)malloc((size_t)len + 16);
    memcpy(b, clsid_adtg_lb, 16);
    int ok = b && fread(b + 16, 1, (size_t)len, f) == (size_t)len;
    fclose(f);
    DeleteFileA(path);
    if (!ok) { free(b); return -1; }
    *out = b; *n = (int)len + 16;
    return 0;
}
static HRESULT STDMETHODCALLTYPE pstm_save(void *t, IStream *st, BOOL clear)
{
    (void)clear;
    if (!st) return E_POINTER;
    ccw *w = ((tearoff *)t)->owner;
    if (w->pinit) pinit_fire(w);
    void *stash = vb_err_stash();
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    unsigned char *b = 0; int n = 0;
    HRESULT hr = pstm_bytes(w->obj, &b, &n) ? (vb_errpend ? error_out() : E_FAIL) : S_OK;
    if (vb_errpend) vb_err_clear_pending();
    vb_com_stack_leave(slim, stid);
    vb_err_unstash(stash);
    if (SUCCEEDED(hr) && n) { ULONG wr = 0; hr = IStream_Write(st, b, (ULONG)n, &wr); if (SUCCEEDED(hr) && wr != (ULONG)n) hr = STG_E_WRITEFAULT; }
    free(b);
    return hr;
}
static HRESULT STDMETHODCALLTYPE pstm_load(void *t, IStream *st)
{
    if (!st) return E_POINTER;
    ccw *w = ((tearoff *)t)->owner;
    vbobj o = w->obj;
    if (!o->cls->persist) return E_NOTIMPL;    /* (a Recordset: ADO's own is the one MSMQ makes) */
    w->pinit = 0;
    unsigned char *b = 0; size_t n = 0, cap = 0;
    for (;;) {
        if (n + 4096 > cap) { cap = cap * 2 + 8192; unsigned char *nb = (unsigned char *)realloc(b, cap); if (!nb) { free(b); return E_OUTOFMEMORY; } b = nb; }
        ULONG got = 0;
        HRESULT hr = IStream_Read(st, b + n, 4096, &got);
        if (FAILED(hr)) { free(b); return hr; }
        n += got;
        if (got == 0 || hr == S_FALSE) break;
    }
    int (*into)(vbobj, const unsigned char *, int) = ps_hooks_ready() ? vb_ps_into_hook : 0;
    if (!into) { free(b); return E_FAIL; }
    void *stash = vb_err_stash();
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    into(o, b, (int)n);
    HRESULT hr = vb_errpend ? error_out() : S_OK;
    if (vb_errpend) vb_err_clear_pending();
    vb_com_stack_leave(slim, stid);
    vb_err_unstash(stash);
    free(b);
    return hr;
}
static HRESULT STDMETHODCALLTYPE pstm_sizemax(void *t, ULARGE_INTEGER *p) { (void)t; if (p) p->QuadPart = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE pstm_initnew(void *t)
{
    ccw *w = ((tearoff *)t)->owner;
    if (w->pinit) pinit_fire(w);
    return S_OK;
}
static void *const pstm_vtbl[] = { (void *)vb_comvt_qi, (void *)vb_comvt_addref, (void *)vb_comvt_release,
    (void *)pstm_classid, (void *)pstm_dirty, (void *)pstm_load, (void *)pstm_save, (void *)pstm_sizemax, (void *)pstm_initnew };
static const vb_comvt pstm_cv = { "{00000109-0000-0000-C000-000000000046}", 0, 0, 0, pstm_vtbl };

/* x.Member of x As Lib.IFace whose parameters only a Declare can pass (void *, a record, LPSTR ...): VB6 calls the
   slot of the vtable as a Declare, the interface pointer first (issue #2: IClassFactory.CreateInstance of Win32API.tlb) */
/* (64-bit Windows, Phase 58b: Direct3D 11 of the forms runtime - d3d11.inc - as on Linux: the slots of its vtables,
   its arrays of objects, its calls through Variants, TypeOf) */
int (*vb_ownif_nslots)(void *iface);
int (*vb_ownif_rawobj)(void *iface);
vbvar (*vb_vtcall_hook)(vbobj o, const vb_comcall *d, vb_i32 kind, vb_i32 argc, vbvar *argv, int *done);
int (*vb_typeof_hook)(vbobj o, const char *iid);
static vb_i64 vtbl_notimpl_w(void) { return (vb_i32)0x80004001; }
vb_i64 vb_com_vtthis(vbobj o, const char *iid, vb_declare *d)
{
    d->state = 0; d->fn = 0;
    d->cconv &= ~VB_DECL_RAWOBJ;
    o = vb_oid(o);
    if (!o) { vb_raise(91); return 0; }
    if (!vb_is_com(o)) {
        {   /* IUnknown of a type library (ISHF_Ex): AddRef / Release of an object of the program, its own count */
            extern void *vb_iunk_slot(const char *iid, int slot);
            extern int vb_ownobj(vbobj o);
            void *f = vb_ownobj(o) ? vb_iunk_slot(iid, atoi(d->entry)) : 0;
            if (f) { d->fn = f; d->state = 2; return (vb_i64)(intptr_t)o; }
        }
        if (vb_ownif && vb_ownif->ours && !vb_ownif->ours(o)) {   /* an object of the program that Implements it */
            const vb_comvt *cv = vb_comvt_find(o, iid);
            if (cv) { d->fn = (void *)cv; d->state = 4; return (vb_i64)(intptr_t)o; }
        }
        void *q = vb_ownif ? vb_ownif->iface(o, iid) : 0;   /* an object of the runtime with vtables (DirectX 7) */
        if (q) {
            int ns = vb_ownif_nslots ? vb_ownif_nslots(q) : -1;
            if (ns >= 0 && atoi(d->entry) >= ns) d->fn = (void *)vtbl_notimpl_w;   /* (a slot past its vtable) */
            else d->fn = (*(void ***)q)[atoi(d->entry)];
            d->state = 2;
            if (vb_ownif_rawobj && vb_ownif_rawobj(q)) d->cconv |= VB_DECL_RAWOBJ;   /* (Direct3D 11: arrays of objects) */
            return (vb_i64)(intptr_t)q;
        }
        {   /* a Collection through a type library's _Collection (wqweto's IVBCollection: dll.c vb_coll_slot) */
            extern void *vb_coll_slot(vbobj o, const char *iid, int slot);
            void *f = vb_coll_slot(o, iid, atoi(d->entry));
            if (f) { d->fn = f; d->state = 3; return (vb_i64)(intptr_t)o; }
        }
        vb_raise(430); return 0;                /* an object of the program has no vtable of that interface */
    }
    IUnknown *p = com_iface_of((comobj *)o, iid);
    if (!p) { vb_raise(13); return 0; }
    d->fn = (*(void ***)p)[atoi(d->entry)];
    d->state = 2;
    return (vb_i64)(intptr_t)p;
}

vbobj vb_com_from_unk(void *unk)            /* takes the reference of unk; a statement temporary */
{
    if (!unk) return 0;
    vbobj own = vb_ownif ? vb_ownif->object(unk) : 0;   /* one of the runtime's (DirectX 7) */
    if (own) return vb_otmp(own);
    vbobj r = rcw_of((IUnknown *)unk);
    IUnknown_Release((IUnknown *)unk);
    return r;
}

void vb_com_hrchk(vb_i32 hr) { if (hr < 0 && !vb_errpend) RAISE_COM_AT((HRESULT)hr, 0); }
void *vb_com_bstr_make(const vbs *s) { return (ole_load() && s) ? (void *)bstr_of(*s) : 0; }
vbs vb_com_bstr_take(void *b) { vbs r = vbs_of((BSTR)b); if (b) ole.SysFreeString((BSTR)b); return r; }
void vb_com_bstr_free(void *b) { if (b) ole.SysFreeString((BSTR)b); }
void *vb_com_unk_of(vbobj o, const char *iid)   /* (the Variant only lends the object: not released) */
{
    o = vb_oid(o);
    void *p = o && !vb_is_com(o) && vb_ownif ? vb_ownif->iface(o, iid) : 0;   /* the runtime's (DirectX 7) */
    if (p) { IUnknown_AddRef((IUnknown *)p); return p; }
#ifndef _WIN64
    {   /* (Phase 62c) a lightweight object the program made (a vtable of its AddressOf procedures in a block of its
           own, dll.c lwobj): the block is the interface, as VB6 passes it */
        extern vb_i32 vb_lw_addr(vbobj o);
        vb_i32 lw = o ? vb_lw_addr(o) : 0;
        if (lw) { p = (void *)(uintptr_t)(vb_u32)lw; IUnknown_AddRef((IUnknown *)p); return p; }
    }
#endif
    return o ? (void *)obj_as(vb_v_obj(o), iid) : 0;
}
void vb_com_unref(void *p) { if (p) IUnknown_Release((IUnknown *)p); }

/* (Phase 66) the data member of an object of COM - a data source class of an ActiveX DLL of VB6 (DataSourceBehavior =
   vbDataSource) - through its DataSource interface of msdatsrc.tlb: getDataMember(member, iid); the object (counted),
   or 0: *done 1 the class gave none, 2 not such an object (E_NOINTERFACE ...), 3 an error of the class (pending);
   *done 0: an object without that interface */
vbobj vb_com_datamember(vbobj dso, const char *member, const char *iid, int *done)
{
    static const char *const DSRC = "{7C0FFAB3-CD84-11D0-949A-00A0C91110ED}";
    *done = 0;
    dso = vb_oid(dso);
    if (!dso || !vb_is_com(dso)) return 0;
    IUnknown *p = com_iface_of((comobj *)dso, DSRC);
    if (!p) return 0;
    *done = 1;
    WCHAR w[64]; IID g;
    if (MultiByteToWideChar(CP_UTF8, 0, iid, -1, w, 64) <= 0 || FAILED(ole.CLSIDFromString(w, &g))) return 0;
    typedef HRESULT (STDMETHODCALLTYPE *gdm_t)(IUnknown *, BSTR, REFIID, IUnknown **);
    gdm_t f = (gdm_t)(*(void ***)p)[3];
    vb_i32 m = vb_mark();
    BSTR b = bstr_of(vb_sfromutf8(member ? member : ""));
    IUnknown *u = 0;
    HRESULT hr = f(p, b, &g, &u);
    ole.SysFreeString(b);
    vb_release(m);
    if (FAILED(hr)) {                           /* an error of the class (VB: 0x800A.... with its error info - Err.Raise
                                                 * in Class_GetDataMember): pending, *done 3; another (E_NOINTERFACE, or
                                                 * Windows 7 64-bit's VB6 runtime: 713 without error info, a member
                                                 * that is no provider) *done 2, none raised */
        if (u) IUnknown_Release(u);
        IErrorInfo *e = 0;
        int info = ((vb_u32)hr & 0xFFFF0000u) == 0x800A0000u && ole.GetErrorInfo(0, &e) == S_OK && e;
        if (info) { ole.SetErrorInfo(0, e); IErrorInfo_Release(e); RAISE_COM_AT(hr, 0); *done = 3; }
        else { if (e) IErrorInfo_Release(e); ole.SetErrorInfo(0, 0); *done = 2; }
        return 0;
    }
    if (!u) return 0;
    vbobj r = vb_com_from_unk(u);
    if (r) vb_oaddref(r);
    return r;
}

vbvar vb_com_call(vbobj o, const vb_comcall *d, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return vb_v_empty(); }
    if (!vb_is_com(o)) {                        /* an object of the program: the procedure that implements it */
        const vb_comvt *const *cvs = o->cls->comvts;
        for (int i = 0; cvs && cvs[i]; i++)
            if (!strcmp(cvs[i]->iid, d->iid))
                for (vb_i32 k = 0; k < cvs[i]->nslots; k++)
                    if (!strcmp(cvs[i]->slots[k].name, d->name) &&
                        (cvs[i]->slots[k].kind & (kind == VBM_GET ? VBM_GET | VBM_METHOD : kind)))
                        return cvs[i]->slots[k].fn(o, argc, argv);
        /* a UserControl / form through its OLE interfaces (IOleObject.GetClientSite of vbAccelerator's controls):
           not given to an OLE container of Windows here - Nothing, 0 (dll.c vb_ole_ctl_iid) */
        extern int vb_ole_ctl_iid(vbobj o, const char *iid);
        extern vbvar vb_iunk_call(vbobj o, const char *iid, const char *name, int *done);
        { int done; vbvar r = vb_iunk_call(o, d->iid, d->name, &done); if (done) return r; }
        if (vb_vtcall_hook) {                   /* an object of the runtime with that vtable (Direct3D 11, 64-bit) */
            int done = 0;
            vbvar r = vb_vtcall_hook(o, d, kind, argc, argv, &done);
            if (done) return r;
        }
        if (vb_ole_ctl_iid(o, d->iid)) return (d->ret | 0x20) == 'o' ? vb_v_obj(0) : vb_v_empty();
        return vb_late_o(o, d->name, kind, argc, argv);
    }
    static HRESULT (WINAPI *DispCallFunc_)(void *, ULONG_PTR, CALLCONV, VARTYPE, UINT, VARTYPE *, VARIANTARG **, VARIANT *);
    if (!DispCallFunc_) {
        FARPROC f = GetProcAddress(GetModuleHandleA("oleaut32.dll"), "DispCallFunc");
        memcpy(&DispCallFunc_, &f, sizeof f);
    }
    comobj *c = (comobj *)o;
    IUnknown *pif = DispCallFunc_ ? com_iface_of(c, d->iid) : 0;
    if (!pif) return vb_late_o(o, d->name, kind, argc, argv);   /* not that interface: through IDispatch */
    vb_i32 n = (vb_i32)strlen(d->kinds);
    /* the Optional parameters at the end a call leaves out, without a [defaultvalue] (VB6 classes of an ActiveX DLL:
       RC6's cCairoContext.Rectangle x, y, w, h - its DrawInsideBounds As Boolean): missing, below the type's zero */
    vbvar padv[16];
    vbvar *argv0 = argv; vb_i32 argc0 = argc;   /* (ByRef values go back into the caller's, not into the copies) */
    /* [vararg] (P, the last: a ParamArray of VB6 - IReportDriver.Render of tests/com/c_impl): the arguments from there on go
       in a SAFEARRAY of Variants, by reference, as VB6 passes them */
    vbvar packed = vb_v_empty();
    if (n > 0 && d->kinds[n - 1] == 'P' && n <= 16) {
        vb_i32 fixed = n - 1, extra = argc > fixed ? argc - fixed : 0;
        packed = vb_array(extra, argv + fixed);
        for (vb_i32 i = 0; i < fixed; i++) padv[i] = i < argc ? argv[i] : vb_v_missing();
        padv[fixed] = packed;
        argv = padv; argc = n; argc0 = argc0 < fixed ? argc0 : fixed;
    }
    if (argc < n && n <= 16) {
        for (vb_i32 i = 0; i < n; i++) padv[i] = i < argc ? argv[i] : vb_v_missing();
        argv = padv; argc = n;
    }
    if (argc != n) { vb_raise(450); return vb_v_empty(); }
    vb_i32 total = n + (d->ret ? 1 : 0);
    VARIANT *store = (VARIANT *)calloc((size_t)(total ? total : 1), sizeof(VARIANT));   /* the values */
    VARIANT *pass = (VARIANT *)calloc((size_t)(total ? total : 1), sizeof(VARIANT));    /* what is passed */
    VARIANTARG **pp = (VARIANTARG **)calloc((size_t)(total ? total : 1), sizeof(VARIANTARG *));
    VARTYPE *vts = (VARTYPE *)calloc((size_t)(total ? total : 1), sizeof(VARTYPE));
    if (!store || !pass || !pp || !vts) { free(store); free(pass); free(pp); free(vts); vb_raise(7); return vb_v_empty(); }
    int ok = 1;
    for (vb_i32 i = 0; i < n && ok && !vb_errpend; i++) {
        char k = d->kinds[i] == 'P' ? 'A' : d->kinds[i];
        VARTYPE vt = kind_vt(k);
        ole.VariantInit(&store[i]);
        if ((k | 0x20) == 'o') {
            store[i].vt = VT_UNKNOWN;
            store[i].punkVal = (argv[i].vt == VT_DISPATCH && argv[i].u.o) ? obj_as(argv[i], d->iids ? d->iids[i] : 0) : 0;
            vt = VT_UNKNOWN;
        } else if ((k | 0x20) == 'a') {
            VARIANT t;
            if (!(argv[i].vt & VT_ARRAY) || !to_variant(argv[i], &t)) { if (!vb_errpend) vb_raise(13); ok = 0; break; }
            store[i] = t;
            vt = t.vt;
        } else if ((k | 0x20) == 'v') {
            ok = to_variant(argv[i], &store[i]);
        } else if (vb_ismissing(argv[i])) {
            /* an Optional parameter of a type, left out and without a [defaultvalue]: VB6 passes 0 / "" / False */
            store[i].vt = vt;
            if (vt == VT_BSTR) store[i].bstrVal = ole.SysAllocStringLen(L"", 0);
        } else {
            VARIANT t;
            if (!to_variant(argv[i], &t)) { ok = 0; break; }
            if (FAILED(ole.VariantChangeType(&store[i], &t, 0, vt))) { ole.VariantClear(&t); vb_raise(13); ok = 0; break; }
            ole.VariantClear(&t);
        }
        ole.VariantInit(&pass[i]);
        if (k >= 'A' && k <= 'Z') {             /* ByRef: a pointer to the value */
            if ((k | 0x20) == 'v') { pass[i].vt = VT_BYREF | VT_VARIANT; pass[i].pvarVal = &store[i]; }
            else if ((k | 0x20) == 'a') { pass[i].vt = (VARTYPE)(VT_BYREF | store[i].vt); pass[i].pparray = &store[i].parray; }
            else { pass[i].vt = (VARTYPE)(VT_BYREF | vt); pass[i].byref = &store[i].lVal; }
            vts[i] = pass[i].vt;
            pp[i] = &pass[i];
        } else {
            vts[i] = (VARTYPE)((k | 0x20) == 'v' ? VT_VARIANT : store[i].vt);
            pp[i] = (k | 0x20) == 'v' ? &store[i] : &store[i];
            if ((k | 0x20) == 'v') { pass[i].vt = VT_VARIANT; }
        }
    }
    vbvar r = vb_v_empty();
    if (ok && !vb_errpend) {
        if (d->ret) {                           /* [out, retval]: a pointer to where the value comes */
            VARTYPE rv = (d->ret | 0x20) == 'o' ? VT_UNKNOWN : (d->ret | 0x20) == 'v' ? VT_VARIANT : kind_vt(d->ret);
            ole.VariantInit(&store[n]);
            store[n].vt = rv;
            ole.VariantInit(&pass[n]);
            if (rv == VT_VARIANT) { pass[n].vt = VT_BYREF | VT_VARIANT; pass[n].pvarVal = &store[n]; store[n].vt = VT_EMPTY; }
            else if ((d->ret | 0x20) == 'a') {  /* an array (Property Get ... As String()): a SAFEARRAY ** - its type below */
                store[n].vt = VT_EMPTY; store[n].parray = 0;
                pass[n].vt = VT_BYREF | VT_ARRAY | VT_VARIANT; pass[n].pparray = &store[n].parray;
            }
            else { pass[n].vt = (VARTYPE)(VT_BYREF | rv); pass[n].byref = &store[n].lVal; }
            vts[n] = pass[n].vt;
            pp[n] = &pass[n];
        }
        VARIANT res; ole.VariantInit(&res);
        vb6sync v6;                             /* (Phase 62c: the Err of a component made with VB6) */
        vb6_err_enter(pif, &v6);
        HRESULT hr = DispCallFunc_(pif, (ULONG_PTR)d->slot * sizeof(void *), CC_STDCALL, VT_I4, (UINT)total, vts, pp, &res);
        COM_FNCLEX();                           /* the FPU's exception flags the method left: cleared, as VB6 does */
        if (SUCCEEDED(hr)) hr = (HRESULT)res.lVal;
        if (SUCCEEDED(hr)) vb6_err_leave(&v6); else if (v6.e) { IDispatch_Release(v6.e); v6.e = 0; }
        if (FAILED(hr)) {
            IID ii;                             /* (VB6: ISupportErrorInfo first, for the interface of the call) */
            WCHAR iw[64];
            if (MultiByteToWideChar(CP_UTF8, 0, d->iid, -1, iw, 64) > 0 && SUCCEEDED(ole.CLSIDFromString(iw, &ii)))
                ask_errorinfo(c->unk, &ii);
            if (getenv("VBRT_TRACE")) fprintf(stderr, "com: vtable %s slot %d argc %d failed\n", d->name, (int)d->slot, (int)argc);
            RAISE_COM_AT(hr, 0);
        }
        else {
            /* (the value of a Property Let / Set is an expression - the right side of the assignment, given without a
               reference of its own: a [in, out] value parameter changes nothing of the caller's, as in VB6) */
            vb_i32 back = (kind & (VBM_LET | VBM_SET)) && argc0 > 0 ? argc0 - 1 : argc0;
            for (vb_i32 i = 0; i < n && !vb_errpend; i++)
                if (d->kinds[i] >= 'A' && d->kinds[i] <= 'Z' && i < back) vb_vset(&argv0[i], from_variant(&store[i]));
            if (d->ret && !vb_errpend && (d->ret | 0x20) == 'a' && store[n].parray) {
                VARTYPE et = VT_VARIANT;
                ole.SafeArrayGetVartype(store[n].parray, &et);
                store[n].vt = (VARTYPE)(VT_ARRAY | et);
            }
            if (d->ret && !vb_errpend) {
                if ((d->ret | 0x20) == 'o') {
                    IUnknown *u = store[n].punkVal;
                    r = vb_v_obj(u ? rcw_of(u) : 0);
                } else {
                    r = from_variant(&store[n]);
                    /* (Phase 67 part 2: MSMQ's byte counts, as above) */
                    if (store[n].vt == VT_I8 && d->name && !_strnicmp(d->name, "BytesIn", 7)) r.vt = VT_UI8;
                }
            }
        }
    }
    for (vb_i32 i = 0; i < total; i++) ole.VariantClear(&store[i]);
    free(store); free(pass); free(pp); free(vts);
    return r;
}

/* TypeOf x Is Lib.IFace (a coclass: its default interface): VB6 asks the object (QueryInterface); an object of the
   program: the interfaces of type libraries its class Implements */
static int comvts_have(vbobj o, const char *iid)
{
    const vb_comvt *const *cvs = o->cls->comvts;
    for (int i = 0; cvs && cvs[i]; i++) if (!_stricmp(cvs[i]->iid, iid)) return 1;
    return 0;
}
vb_bool vb_typeof_iid(vbobj o, const char *iid)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return 0; }         /* (VB6: TypeOf Nothing Is ... is error 91) */
    { extern int vb_xml_iid(vbobj o, const char *iid); if (vb_xml_iid(o, iid)) return -1; }   /* (xmlsax.c) */
    { extern int vb_tli_iid(vbobj o, const char *iid); if (vb_tli_iid(o, iid)) return -1; }   /* (tli.c) */
    { extern int vb_mts_iid(vbobj o, const char *iid); if (vb_mts_iid(o, iid)) return -1; }   /* (mts.c) */
    { extern int vb_coll_iid(vbobj o, const char *iid); if (vb_coll_iid(o, iid)) return -1; }   /* (dll.c: _Collection) */
    if (vb_typeof_hook) { int r = vb_typeof_hook(o, iid); if (r >= 0) return r ? -1 : 0; }   /* (Direct3D 11, 64-bit) */
    if (!vb_is_com(o)) return comvts_have(o, iid) ? -1 : 0;
    if (!ole_load()) return 0;
    comobj *c = (comobj *)o;
    WCHAR w[64]; IID g; IUnknown *p = 0;
    if (MultiByteToWideChar(CP_UTF8, 0, iid, -1, w, 64) <= 0 || FAILED(ole.CLSIDFromString(w, &g))) return 0;
    if (FAILED(IUnknown_QueryInterface(c->unk, &g, (void **)&p)) || !p) return 0;
    IUnknown_Release(p);
    return -1;
}

/* ---------------------------------------------------------------- New Lib.Class, GetObject */
static void com_init_new(vbobj o)
{
    comobj *c = (comobj *)o;
    if (!ole_load()) { vb_raise(429); return; }
    WCHAR w[64]; CLSID clsid;
    if (MultiByteToWideChar(CP_UTF8, 0, o->cls->progid, -1, w, 64) <= 0 || FAILED(ole.CLSIDFromString(w, &clsid))) {
        vb_raise(429); return;
    }
    IUnknown *u = 0;
    HRESULT hr = ole.CoCreateInstance(&clsid, 0, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, &g_IID_IUnknown, (void **)&u);
    if (FAILED(hr) || !u) {
        if (hr == (HRESULT)0x80040154 || hr == (HRESULT)0x8007007E || hr == (HRESULT)0x80080005) vb_raise(429);
        else RAISE_COM_AT(hr, 0);
        return;
    }
    if (FAILED(IUnknown_QueryInterface(u, &g_IID_IDispatch, (void **)&c->disp))) c->disp = 0;
    c->unk = u;
    char *tn = com_type_name(u, c->disp);       /* TypeName: what the object says it is (VB6), not the name the */
    if (tn) { o->cls = com_class_named(tn); free(tn); }   /* type library of the compile had */
}

/* the class of New Lib.Class (one for each CLSID): its init makes the object; its name is the class's (TypeName) */
const vb_class *vb_com_class(const char *clsid, const char *name)
{
    static struct { char *clsid; vb_class *cls; } *tab; static int n;
    for (int i = 0; i < n; i++) if (!strcmp(tab[i].clsid, clsid)) return tab[i].cls;
    void *nt = realloc(tab, sizeof *tab * (size_t)(n + 1));
    vb_class *c = (vb_class *)malloc(sizeof *c);
    char *id = strdup(clsid), *nm = strdup(name && *name ? name : "Object");
    if (!nt || !c || !id || !nm) { free(c); free(id); free(nm); if (nt) tab = nt; vb_raise(7); return &com_class0; }
    tab = nt;
    *c = com_class0; c->name = nm; c->progid = id; c->init = com_init_new;
    tab[n].clsid = id; tab[n].cls = c; n++;
    return c;
}

vbobj vb_com_new(const char *clsid, const char *name) { return vb_onew(vb_com_class(clsid, name)); }

static const GUID g_IID_IPersistFile = { 0x0000010B, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };

/* GetObject(path, class): a file through its moniker, a running object (the ROT), a new object of the class */
vbobj vb_getobject(vbs path, vb_bool has_path, vbs cls, vb_bool has_cls)
{
    if (!has_cls && !(has_path && path.len)) { vb_raise(424); return 0; }
    if (has_cls && has_path && !path.len) return vb_createobject(cls, vb_v_missing());   /* GetObject("", c): new */
    if (!ole_load()) { vb_raise(429); return 0; }
    static HRESULT (WINAPI *GetActiveObject_)(REFCLSID, void *, IUnknown **);
    static HRESULT (WINAPI *CoGetObject_)(LPCWSTR, BIND_OPTS *, REFIID, void **);
    if (!GetActiveObject_) {
        FARPROC a = GetProcAddress(GetModuleHandleA("oleaut32.dll"), "GetActiveObject");
        FARPROC b = GetProcAddress(GetModuleHandleA("ole32.dll"), "CoGetObject");
        memcpy(&GetActiveObject_, &a, sizeof a); memcpy(&CoGetObject_, &b, sizeof b);
    }
    vb_i32 m = vb_mark();
    IUnknown *u = 0;
    HRESULT hr = E_FAIL;
    if (has_cls) {
        char *p = vb_stoutf8(cls);
        WCHAR w[512]; CLSID clsid;
        if (MultiByteToWideChar(CP_UTF8, 0, p, -1, w, 512) <= 0 ||
            FAILED(w[0] == '{' ? ole.CLSIDFromString(w, &clsid) : ole.CLSIDFromProgID(w, &clsid))) {
            vb_release(m); vb_raise(429); return 0;
        }
        if (has_path && path.len) {             /* GetObject(file, class): a new object that loads the file */
            hr = ole.CoCreateInstance(&clsid, 0, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, &g_IID_IUnknown, (void **)&u);
            if (SUCCEEDED(hr)) {
                IPersistFile *pf = 0;
                hr = IUnknown_QueryInterface(u, &g_IID_IPersistFile, (void **)&pf);
                if (SUCCEEDED(hr)) {
                    WCHAR *fw = (WCHAR *)calloc((size_t)path.len + 1, sizeof(WCHAR));
                    if (fw) { memcpy(fw, path.p, 2 * (size_t)path.len); hr = IPersistFile_Load(pf, fw, 0); free(fw); }
                    IPersistFile_Release(pf);
                }
                if (FAILED(hr)) { IUnknown_Release(u); u = 0; }
            }
            if (FAILED(hr)) { vb_release(m); vb_raise(432); return 0; }
        } else {                                /* GetObject(, class): the one running */
            hr = GetActiveObject_ ? GetActiveObject_(&clsid, 0, &u) : E_FAIL;
            if (FAILED(hr) || !u) { vb_release(m); vb_raise(429); return 0; }
        }
    } else {                                    /* GetObject(file / moniker) */
        WCHAR *fw = (WCHAR *)calloc((size_t)path.len + 1, sizeof(WCHAR));
        if (fw) { memcpy(fw, path.p, 2 * (size_t)path.len); hr = CoGetObject_ ? CoGetObject_(fw, 0, &g_IID_IUnknown, (void **)&u) : E_FAIL; free(fw); }
        if (FAILED(hr) || !u) { vb_release(m); vb_raise(432); return 0; }   /* File name or class name not found ... */
    }
    vb_release(m);
    vbobj o = rcw_of(u);
    IUnknown_Release(u);
    return o;
}

/* ---------------------------------------------------------------- CreateObject */
vbobj vb_com_create(const char *progid, vbvar server, int *found)
{
    *found = 0;
    if (!ole_load()) return 0;
    WCHAR w[512];
    if (MultiByteToWideChar(CP_UTF8, 0, progid, -1, w, 512) <= 0) return 0;
    CLSID clsid;
    HRESULT hr = w[0] == '{' ? ole.CLSIDFromString(w, &clsid) : ole.CLSIDFromProgID(w, &clsid);
    if (FAILED(hr)) return 0;                   /* not registered: error 429 (the caller) */
    *found = 1;
    IUnknown *u = 0;
    vb_i32 m = vb_mark();
    vbs srv = server.vt == VT_BSTR ? server.u.s : vb_stmp(0);
    if (srv.len) {                              /* CreateObject(class, servername): DCOM */
        WCHAR host[256]; vb_i32 n = srv.len < 255 ? srv.len : 255;
        memcpy(host, srv.p, 2 * (size_t)n); host[n] = 0;
        COSERVERINFO si; memset(&si, 0, sizeof si); si.pwszName = host;
        MULTI_QI mq = { &g_IID_IUnknown, 0, 0 };
        hr = ole.CoCreateInstanceEx(&clsid, 0, CLSCTX_REMOTE_SERVER, &si, 1, &mq);
        if (SUCCEEDED(hr)) { hr = mq.hr; u = mq.pItf; }
    } else
        hr = ole.CoCreateInstance(&clsid, 0, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, &g_IID_IUnknown, (void **)&u);
    vb_release(m);
    if (FAILED(hr) || !u) {
        if (hr == (HRESULT)0x80040154 || hr == (HRESULT)0x800401F3 || hr == (HRESULT)0x80080005 || hr == (HRESULT)0x8007007E)
            vb_raise(429);                      /* class not registered, its DLL missing: ActiveX component can't create */
        else RAISE_COM_AT(hr, 0);
        return 0;
    }
    vbobj o = rcw_of(u);
    IUnknown_Release(u);
    return o;
}

/* ---------------------------------------------------------------- ActiveX controls of the forms (15.4)
 * A control of a type library the forms runtime does not have (MSACAL.Calendar ...): made from the CLSID the compiler
 * found (_LbClsid), its design-time properties loaded from the .frm (IPersistPropertyBag: the properties, a
 * BeginProperty block an object of its CLSID loaded the same way, a picture an IPicture) or from the .frx
 * (OleObjectBlob: IPersistStreamInit), then put in a window of AtlAxWin (atl.dll of Windows, loaded when first
 * needed) under the widget of the form. Its members go to its RCW, its events (the default source interface of its
 * class) to the callback of the forms runtime (the event procedures of the form). Decision 28/11/2026: AtlAxWin. */
static const GUID g_IID_IPropertyBag = { 0x55272A00, 0x42CB, 0x11CE, { 0x81, 0x35, 0x00, 0xAA, 0x00, 0x4B, 0xB8, 0x51 } };
static const GUID g_IID_IPersistPropertyBag = { 0x37D84F60, 0x42CB, 0x11CE, { 0x81, 0x35, 0x00, 0xAA, 0x00, 0x4B, 0xB8, 0x51 } };
static const GUID g_IID_IPersistStreamInit = { 0x7FD52380, 0x4E07, 0x101B, { 0xAE, 0x2D, 0x08, 0x00, 0x2B, 0x2E, 0xC7, 0x13 } };
static const GUID g_IID_IPersistStream = { 0x00000109, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IPersistStorage_ax = { 0x0000010A, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static FARPROC ole32_proc(const char *name);
static const GUID g_IID_IOleObject = { 0x00000112, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IOleClientSite = { 0x00000118, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IClassFactory2 = { 0xB196B28F, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };
static const GUID g_IID_IPicture = { 0x7BF80980, 0xBF32, 0x101A, { 0x8B, 0xBB, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } };

static struct {
    int state;
    BOOL (WINAPI *AtlAxWinInit)(void);
    HRESULT (WINAPI *AtlAxAttachControl)(IUnknown *, HWND, IUnknown **);
    HRESULT (WINAPI *AtlAxGetHost)(HWND, IUnknown **);
} atl;

static int atl_load(void)
{
    if (atl.state) return atl.state > 0;
    atl.state = -1;
    HMODULE m = LoadLibraryA("atl.dll");
    if (!m) return 0;
    FARPROC a = GetProcAddress(m, "AtlAxWinInit"), b = GetProcAddress(m, "AtlAxAttachControl"),
            c = GetProcAddress(m, "AtlAxGetHost");
    if (!a || !b || !c) return 0;
    memcpy(&atl.AtlAxWinInit, &a, sizeof a);
    memcpy(&atl.AtlAxAttachControl, &b, sizeof b);
    memcpy(&atl.AtlAxGetHost, &c, sizeof c);
    if (!atl.AtlAxWinInit()) return 0;
    atl.state = 1;
    return 1;
}

static int hexval(int ch) { return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : -1; }
/* "x" / "b" values of the compiler: bytes in hex */
static unsigned char *unhex(const char *s, size_t *n)
{
    size_t len = strlen(s) / 2;
    unsigned char *b = (unsigned char *)malloc(len ? len : 1);
    if (!b) return 0;
    for (size_t i = 0; i < len; i++) b[i] = (unsigned char)(hexval(s[2 * i]) * 16 + hexval(s[2 * i + 1]));
    *n = len;
    return b;
}
static IStream *stream_of(const unsigned char *b, size_t n)
{
    IStream *st = 0;
    if (FAILED(ole.CreateStreamOnHGlobal(0, TRUE, &st)) || !st) return 0;
    ULONG w = 0;
    LARGE_INTEGER z; z.QuadPart = 0;
    if (n) IStream_Write(st, b, (ULONG)n, &w);
    IStream_Seek(st, z, STREAM_SEEK_SET, 0);
    return st;
}
/* a binary value of the .frx: its length (4 bytes), then the data */
static const unsigned char *frx_body(const unsigned char *b, size_t *n)
{
    if (*n >= 4) {
        DWORD l = (DWORD)b[0] | ((DWORD)b[1] << 8) | ((DWORD)b[2] << 16) | ((DWORD)b[3] << 24);
        if (l <= *n - 4) { *n = l; return b + 4; }
    }
    return b;
}

/* the property bag of the design-time properties: "name", "s/n/r/x/b/c value" ... (cgen.frm_props); names of a
 * BeginProperty block have its name and a dot in front */
typedef struct axbag {
    const IPropertyBagVtbl *vtbl;
    LONG refs;
    const char *const *props;
    char prefix[160];
} axbag;
static HRESULT ax_load(IUnknown *u, const char *const *props, const char *prefix);

static HRESULT STDMETHODCALLTYPE bag_qi(IPropertyBag *This, REFIID riid, void **pv)
{
    if (IsEqualGUID(riid, &g_IID_IUnknown) || IsEqualGUID(riid, &g_IID_IPropertyBag)) { *pv = This; IPropertyBag_AddRef(This); return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE bag_addref(IPropertyBag *This) { return (ULONG)InterlockedIncrement(&((axbag *)This)->refs); }
static ULONG STDMETHODCALLTYPE bag_release(IPropertyBag *This)
{
    LONG n = InterlockedDecrement(&((axbag *)This)->refs);
    if (!n) free(This);
    return (ULONG)n;
}
static HRESULT STDMETHODCALLTYPE bag_write(IPropertyBag *This, LPCOLESTR name, VARIANT *v) { (void)This; (void)name; (void)v; return S_OK; }
static HRESULT STDMETHODCALLTYPE bag_read(IPropertyBag *This, LPCOLESTR wname, VARIANT *v, IErrorLog *log)
{
    (void)log;
    axbag *k = (axbag *)This;
    if (!v || !wname) return E_POINTER;
    char name[128], full[300];
    if (WideCharToMultiByte(CP_UTF8, 0, wname, -1, name, sizeof name, 0, 0) <= 0) return E_INVALIDARG;
    snprintf(full, sizeof full, "%s%s", k->prefix, name);
    const char *val = 0;
    for (const char *const *p = k->props; p && p[0] && p[1]; p += 2)
        if (!_stricmp(p[0], full)) { val = p[1]; break; }
    if (getenv("VBRT_TRACE")) fprintf(stderr, "ax: bag read %s (vt %d): %s\n", full, v->vt, val ? val : "(none)");
    if (!val || !*val) return E_INVALIDARG;     /* not saved: the control keeps its default */
    VARTYPE want = v->vt;
    VARIANT t; ole.VariantInit(&t);
    const char *body = val + 1;
    switch (val[0]) {
    case 'c': {                                 /* BeginProperty Name {CLSID}: an object (StdFont ...) */
        char pre[300];
        snprintf(pre, sizeof pre, "%s.", full);
        if ((want == VT_UNKNOWN || want == VT_DISPATCH) && v->punkVal)   /* the control gives its own object: */
            return ax_load(v->punkVal, k->props, pre);                   /* its properties into it (MSACAL) */
        WCHAR w[64]; CLSID cl; IUnknown *u = 0;
        if (MultiByteToWideChar(CP_UTF8, 0, body, -1, w, 64) <= 0 || FAILED(ole.CLSIDFromString(w, &cl)) ||
            FAILED(ole.CoCreateInstance(&cl, 0, CLSCTX_INPROC_SERVER, &g_IID_IUnknown, (void **)&u)) || !u)
            return E_INVALIDARG;
        ax_load(u, k->props, pre);
        IDispatch *d = 0;
        if (want != VT_UNKNOWN && SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IDispatch, (void **)&d)) && d) {
            IUnknown_Release(u); v->vt = VT_DISPATCH; v->pdispVal = d;
        } else { v->vt = VT_UNKNOWN; v->punkVal = u; }
        return S_OK;
    }
    case 'x': {                                 /* a picture: its file */
        size_t n; unsigned char *b = unhex(body, &n);
        IStream *st = b ? stream_of(b, n) : 0;
        free(b);
        IUnknown *pic = 0;
        HRESULT hr = st ? ole.OleLoadPicture(st, (LONG)n, TRUE, &g_IID_IPicture, (void **)&pic) : E_FAIL;
        if (st) IStream_Release(st);
        if (FAILED(hr) || !pic) return E_INVALIDARG;
        IDispatch *d = 0;
        if (want != VT_UNKNOWN && SUCCEEDED(IUnknown_QueryInterface(pic, &g_IID_IDispatch, (void **)&d)) && d) {
            IUnknown_Release(pic); v->vt = VT_DISPATCH; v->pdispVal = d;
        } else { v->vt = VT_UNKNOWN; v->punkVal = pic; }
        return S_OK;
    }
    case 'b': {                                 /* bytes of the .frx */
        size_t n; unsigned char *b = unhex(body, &n);
        if (!b) return E_OUTOFMEMORY;
        const unsigned char *d = frx_body(b, &n);
        SAFEARRAYBOUND sb = { (ULONG)n, 0 };
        SAFEARRAY *sa = ole.SafeArrayCreate(VT_UI1, 1, &sb);
        void *pd = 0;
        if (sa && SUCCEEDED(ole.SafeArrayAccessData(sa, &pd))) { memcpy(pd, d, n); ole.SafeArrayUnaccessData(sa); }
        free(b);
        if (!sa) return E_OUTOFMEMORY;
        t.vt = VT_ARRAY | VT_UI1; t.parray = sa;
        break;
    }
    case 'n': {
        char *end; double d = strtod(body, &end);
        if (d == (double)(LONG)d && !strpbrk(body, ".eE")) { t.vt = VT_I4; t.lVal = (LONG)d; }
        else { t.vt = VT_R8; t.dblVal = d; }
        break;
    }
    default: {                                  /* "s" text, "r" as written, "l" items */
        int n = MultiByteToWideChar(CP_UTF8, 0, body, -1, 0, 0);
        WCHAR *w = (WCHAR *)malloc(sizeof(WCHAR) * (size_t)(n > 0 ? n : 1));
        if (!w) return E_OUTOFMEMORY;
        MultiByteToWideChar(CP_UTF8, 0, body, -1, w, n);
        for (WCHAR *q = w; val[0] == 'l' && *q; q++) if (*q == 037) *q = '\n';
        t.vt = VT_BSTR; t.bstrVal = ole.SysAllocStringLen(w, (UINT)(n > 0 ? n - 1 : 0));
        free(w);
        break;
    }
    }
    if (want != VT_EMPTY && want != t.vt && want != VT_VARIANT) {
        VARIANT c; ole.VariantInit(&c);
        HRESULT hr = ole.VariantChangeType(&c, &t, 0, want);
        ole.VariantClear(&t);
        if (FAILED(hr)) return hr;
        *v = c;
    } else *v = t;
    return S_OK;
}
static const IPropertyBagVtbl bag_vtbl = { bag_qi, bag_addref, bag_release, bag_read, bag_write };

/* the properties of the Extender (VB6 keeps them itself): a control with nothing else saved is a new one (InitNew) */
static int extender_prop(const char *n)
{
    static const char *const ext[] = { "Left", "Top", "Width", "Height", "TabIndex", "TabStop", "Tag", "Visible",
        "ToolTipText", "HelpContextID", "WhatsThisHelpID", "DragMode", "DragIcon", "CausesValidation", "Index",
        "Align", "Negotiate", "DataField", "DataSource", "DataMember", 0 };
    if (!strncmp(n, "_Lb", 3)) return 1;
    for (int i = 0; ext[i]; i++) if (!_stricmp(n, ext[i])) return 1;
    return 0;
}

/* the saved state into a new object: OleObjectBlob (a stream), else the properties, else none (InitNew) */
static HRESULT ax_load(IUnknown *u, const char *const *props, const char *prefix)
{
    char key[300];
    int own = 0;
    for (const char *const *p = props; p && p[0] && p[1] && !own; p += 2)
        if (!*prefix ? !extender_prop(p[0]) : !_strnicmp(p[0], prefix, strlen(prefix))) own = 1;
    snprintf(key, sizeof key, "%sOleObjectBlob", prefix);
    const char *blob = 0;
    for (const char *const *p = props; p && p[0] && p[1]; p += 2)
        if (!_stricmp(p[0], key) && p[1][0] == 'b') { blob = p[1] + 1; break; }
    HRESULT hr = E_NOINTERFACE;
    if (blob) {
        size_t n; unsigned char *b = unhex(blob, &n);
        const unsigned char *d = b ? frx_body(b, &n) : 0;
        IStream *st = d ? stream_of(d, n) : 0;
        free(b);
        IPersistStreamInit *psi = 0; IPersistStream *ps = 0;
        if (d && n >= 8 && !memcmp(d, "\xD0\xCF\x11\xE0\xA1\xB1\x1A\xE1", 8)) {   /* a docfile: IPersistStorage
                                                   (Phase 62, the MSForms.Frame of FM20) */
            IPersistStorage *pst = 0;
            if (SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IPersistStorage_ax, (void **)&pst)) && pst) {
                HRESULT (WINAPI *cil)(HGLOBAL, BOOL, ILockBytes **) = 0;
                HRESULT (WINAPI *sos)(ILockBytes *, IStorage *, DWORD, SNB, DWORD, IStorage **) = 0;
                FARPROC fa = ole32_proc("CreateILockBytesOnHGlobal"), fb = ole32_proc("StgOpenStorageOnILockBytes");
                memcpy(&cil, &fa, sizeof fa); memcpy(&sos, &fb, sizeof fb);
                HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, n);
                ILockBytes *lb = 0; IStorage *stg = 0;
                if (g && cil && sos) {
                    memcpy(GlobalLock(g), d, n); GlobalUnlock(g);
                    if (SUCCEEDED(cil(g, TRUE, &lb))) {
                        if (SUCCEEDED(sos(lb, 0, STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &stg))) {
                            hr = IPersistStorage_Load(pst, stg);
                            IStorage_Release(stg);
                        }
                        ILockBytes_Release(lb);
                    } else GlobalFree(g);
                }
                IPersistStorage_Release(pst);
            }
        } else if (st && SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IPersistStreamInit, (void **)&psi)) && psi) {
            hr = IPersistStreamInit_Load(psi, st); IPersistStreamInit_Release(psi);
        } else if (st && SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IPersistStream, (void **)&ps)) && ps) {
            hr = IPersistStream_Load(ps, st); IPersistStream_Release(ps);
        }
        if (st) IStream_Release(st);
        if (SUCCEEDED(hr)) return hr;
    }
    IPersistPropertyBag *ppb = 0;
    if (own && SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IPersistPropertyBag, (void **)&ppb)) && ppb) {
        axbag *k = (axbag *)calloc(1, sizeof *k);
        if (k) {
            k->vtbl = &bag_vtbl; k->refs = 1; k->props = props;
            snprintf(k->prefix, sizeof k->prefix, "%s", prefix);
            hr = IPersistPropertyBag_Load(ppb, (IPropertyBag *)k, 0);
            if (FAILED(hr)) hr = IPersistPropertyBag_InitNew(ppb);
            IPropertyBag_Release((IPropertyBag *)k);
        }
        IPersistPropertyBag_Release(ppb);
        if (SUCCEEDED(hr)) return hr;
    }
    IPersistStreamInit *psi = 0;                 /* a new one: InitNew, of the property bag first as VB6 (VB6 oracle
                                                    f_ocxadd: a ScriptControl so has no Language yet) */
    if (SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IPersistPropertyBag, (void **)&ppb)) && ppb) {
        hr = IPersistPropertyBag_InitNew(ppb); IPersistPropertyBag_Release(ppb);
    } else if (SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IPersistStreamInit, (void **)&psi)) && psi) {
        hr = IPersistStreamInit_InitNew(psi); IPersistStreamInit_Release(psi);
    }
    return hr;
}

/* Controls.Add "MSCAL.Calendar": the CLSID of a ProgID, "{...}" */
int vb_ax_clsid_of(const char *progid, char *out, int n)
{
    WCHAR w[256]; CLSID cl; WCHAR g[64];
    if (!progid || !ole_load() || MultiByteToWideChar(CP_UTF8, 0, progid, -1, w, 256) <= 0 ||
        FAILED(ole.CLSIDFromProgID(w, &cl))) return 0;
    StringFromGUID2_lb(&cl, g);
    return WideCharToMultiByte(CP_UTF8, 0, g, -1, out, n, 0, 0) > 0;
}


typedef struct vb_axc {
    SIZEL ext; int has_ext;                     /* its own size (HIMETRIC), before it is put in its window */
    IUnknown *unk;
    IUnknown *cont;                             /* the container of AtlAxWin */
    HWND hwnd;
    vbobj rcw;
    evsink *ev;
    void (*fcb)(void *ctx, int what);           /* the focus: 1 it came into the control, 2 Tab, 3 Shift+Tab */
    void *fctx;
    int focused;
    int xsite;                                  /* its window gives its Extender (ax_xsite) */
} vb_axc;

/* a licensed control (IClassFactory2): first the runtime licence key the program carries (VB6 puts it into the .exe at
   Make; lbvc asks the control for it when Make runs on Windows with the control's design licence: _LbLicKey of the
   properties; Controls.Add: Licenses.Add's key), then the key of this machine (its design licence), as VB6's IDE */
static HRESULT ax_new(const CLSID *cl, IUnknown **u, const char *given)
{
    HRESULT hr = ole.CoCreateInstance(cl, 0, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, &g_IID_IUnknown, (void **)u);
    if (hr != CLASS_E_NOTLICENSED) return hr;
    IClassFactory2 *cf = 0;
    if (FAILED(ole.CoGetClassObject(cl, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, 0, &g_IID_IClassFactory2, (void **)&cf)) || !cf) return hr;
    if (given && *given) {
        int n = MultiByteToWideChar(CP_UTF8, 0, given, -1, 0, 0);
        BSTR k = n > 0 ? ole.SysAllocStringLen(0, (UINT)(n - 1)) : 0;
        if (k) {
            MultiByteToWideChar(CP_UTF8, 0, given, -1, k, n);
            HRESULT h1 = IClassFactory2_CreateInstanceLic(cf, 0, 0, &g_IID_IUnknown, k, (void **)u);
            ole.SysFreeString(k);
            if (SUCCEEDED(h1) && *u) { IClassFactory2_Release(cf); return h1; }
        }
    }
    LICINFO li; li.cbLicInfo = sizeof li;
    BSTR key = 0;
    HRESULT h2 = IClassFactory2_GetLicInfo(cf, &li);
    if (SUCCEEDED(h2) && li.fRuntimeKeyAvail) h2 = IClassFactory2_RequestLicKey(cf, 0, &key);
    if (SUCCEEDED(h2) && key) { hr = IClassFactory2_CreateInstanceLic(cf, 0, 0, &g_IID_IUnknown, key, (void **)u); ole.SysFreeString(key); }
    IClassFactory2_Release(cf);
    return hr;
}

/* the runtime licence key of a licensed control, as VB6's Make asks for it (lbaxhost lickey: lbvc puts it into the
   program): 1 and the key (UTF-8) in out; 0: not licensed, or no design licence on this machine */
int vb_ax_lickey(const char *clsid, char *out, int n)
{
    if (!out || n < 1) return 0;
    *out = 0;
    WCHAR wc[64]; CLSID cl;
    if (!clsid || !ole_load() || MultiByteToWideChar(CP_UTF8, 0, clsid, -1, wc, 64) <= 0 ||
        FAILED(ole.CLSIDFromString(wc, &cl)))
        return 0;
    IClassFactory2 *cf = 0;
    if (FAILED(ole.CoGetClassObject(&cl, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, 0, &g_IID_IClassFactory2, (void **)&cf)) || !cf)
        return 0;
    LICINFO li; li.cbLicInfo = sizeof li;
    BSTR key = 0;
    int ok = 0;
    if (SUCCEEDED(IClassFactory2_GetLicInfo(cf, &li)) && li.fRuntimeKeyAvail &&
        SUCCEEDED(IClassFactory2_RequestLicKey(cf, 0, &key)) && key) {
        int len = (int)ole.SysStringLen(key);
        int m = len ? WideCharToMultiByte(CP_UTF8, 0, key, len, out, n - 1, 0, 0) : 0;
        if (m > 0) { out[m] = 0; ok = 1; }
        ole.SysFreeString(key);
    }
    IClassFactory2_Release(cf);
    return ok;
}

/* the site of a control while it loads (OLEMISC_SETCLIENTSITEFIRST): the container's Extender (the control of the form:
   Name, Left, Top ...) and its ambient properties (UserMode, DisplayName), as a form of VB6 gives them to the control's
   ReadProperties / InitProperties (a user control of VB6 or of LinBASIC: PropBag.ReadProperty("Caption",
   Extender.Name)); AtlAxWin's own site has no Extender (and Wine's AtlAxWin has none before a control is in it) */
/* IOleControlSite::TransformCoords: HIMETRIC <-> the units the Extender of a control takes from the control itself,
   twips (vb_com_ccw_self: the forms runtime gives a COM client the Extender's Left / Top / Width / Height in twips).
   msvbvm60 sets UserControl.Height of a control of VB6 as Extender.Height in twips when its container is not a VB6
   form (VB6 oracle VB-TESTS/DEV-INNOVA/sz: InnovaDemo1's dmoHTMLLabel with AutoSize on a form in pixels is 77 pixels;
   it was 1155). XFORMCOORDS_POSITION 1, SIZE 2, HIMETRICTOCONTAINER 4, CONTAINERTOHIMETRIC 8 */
static HRESULT ax_xform(vbobj ext, POINTL *him, POINTF *cont, DWORD f)
{
    (void)ext;
    if (!him || !cont) return E_POINTER;
    const double s = 1440.0 / 2540.0;
    if (f & 4) { cont->x = (float)(him->x * s); cont->y = (float)(him->y * s); }
    else {
        him->x = (LONG)(cont->x / s + (cont->x >= 0 ? 0.5 : -0.5));
        him->y = (LONG)(cont->y / s + (cont->y >= 0 ? 0.5 : -0.5));
    }
    return S_OK;
}
static vbobj ax_ext_next;                       /* vb_ax_extender: the control of the form of the next vb_ax_create */
/* the designer (lbaxhost, LBAX_AMBIENT "name<TAB>BackColor<TAB>ForeColor" of the form): the ambient properties of
   VB6's designer - UserMode False, DisplayName the control's name (ButtonPlus shows it as its caption), the form's
   colours (MR's keyboards: their keys were drawn on white, Discord 2026-12-17) */
static int ax_design;
static char ax_dname[256];
static long ax_dback = (long)0x8000000F, ax_dfore = (long)0x80000012;
void vb_ax_design_ambient(const char *spec)
{
    ax_design = 1;
    ax_dname[0] = 0;
    if (!spec) return;
    const char *t = strchr(spec, '\t');
    size_t n = t ? (size_t)(t - spec) : strlen(spec);
    if (n >= sizeof ax_dname) n = sizeof ax_dname - 1;
    memcpy(ax_dname, spec, n); ax_dname[n] = 0;
    if (t) { ax_dback = strtol(t + 1, 0, 10); t = strchr(t + 1, '\t'); if (t) ax_dfore = strtol(t + 1, 0, 10); }
}
void vb_ax_extender(vbobj ctl) { ax_ext_next = ctl; }
static const GUID g_IID_IOleControlSite = { 0xB196B289, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };
typedef struct axsite {
    const IOleClientSiteVtbl *cs;
    const IOleControlSiteVtbl *ocs;
    const IDispatchVtbl *amb;
    LONG refs;
    vbobj ext;
} axsite;
#define AXS(p, f) ((axsite *)((char *)(p) - offsetof(axsite, f)))
static HRESULT axs_qi(axsite *s, REFIID r, void **pv)
{
    if (IsEqualGUID(r, &g_IID_IUnknown) || IsEqualGUID(r, &g_IID_IOleClientSite)) *pv = &s->cs;
    else if (IsEqualGUID(r, &g_IID_IOleControlSite)) *pv = &s->ocs;
    else if (IsEqualGUID(r, &g_IID_IDispatch)) *pv = &s->amb;
    else { *pv = 0; return E_NOINTERFACE; }
    InterlockedIncrement(&s->refs);
    return S_OK;
}
static ULONG axs_release(axsite *s)
{
    LONG n = InterlockedDecrement(&s->refs);
    if (!n) free(s);
    return (ULONG)n;
}
#define AXS_UNK(I, f) \
    static HRESULT STDMETHODCALLTYPE axs_##f##_qi(I *This, REFIID r, void **pv) { return axs_qi(AXS(This, f), r, pv); } \
    static ULONG STDMETHODCALLTYPE axs_##f##_ar(I *This) { return (ULONG)InterlockedIncrement(&AXS(This, f)->refs); } \
    static ULONG STDMETHODCALLTYPE axs_##f##_rl(I *This) { return axs_release(AXS(This, f)); }
AXS_UNK(IOleClientSite, cs)
AXS_UNK(IOleControlSite, ocs)
AXS_UNK(IDispatch, amb)
static HRESULT STDMETHODCALLTYPE axs_SaveObject(IOleClientSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE axs_GetMoniker(IOleClientSite *This, DWORD a, DWORD w, IMoniker **m) { (void)This; (void)a; (void)w; if (m) *m = 0; return E_NOTIMPL; }
/* (Phase 62b) the container of a control: an IOleContainer whose IDispatch is the form the control is on (Extender.Parent)
   - VB6's UserControl.Parent (vbAccelerator's DropDownClient: UserControl.Parent.hwnd in its ReadProperties; without
   it error 80004002 in the control and the next controls of the form could not be made) */
typedef struct { const IOleContainerVtbl *vt; LONG refs; vbobj form; } axcont;
static const GUID g_IID_IParseDisplayName = { 0x0000011A, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IOleContainer = { 0x0000011B, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static HRESULT STDMETHODCALLTYPE axc_qi(IOleContainer *This, REFIID r, void **pv)
{
    axcont *c = (axcont *)This;
    if (IsEqualGUID(r, &g_IID_IUnknown) || IsEqualGUID(r, &g_IID_IParseDisplayName) || IsEqualGUID(r, &g_IID_IOleContainer)) {
        *pv = This; InterlockedIncrement(&c->refs); return S_OK;
    }
    if (IsEqualGUID(r, &g_IID_IDispatch) && c->form) { *pv = ccw_of(c->form); return *pv ? S_OK : E_NOINTERFACE; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE axc_ar(IOleContainer *This) { return (ULONG)InterlockedIncrement(&((axcont *)This)->refs); }
static ULONG STDMETHODCALLTYPE axc_rl(IOleContainer *This)
{
    axcont *c = (axcont *)This;
    LONG n = InterlockedDecrement(&c->refs);
    if (!n) { if (c->form) vb_orelease(c->form); free(c); }
    return (ULONG)n;
}
static HRESULT STDMETHODCALLTYPE axc_parse(IOleContainer *This, IBindCtx *b, LPOLESTR n, ULONG *e, IMoniker **m)
{ (void)This; (void)b; (void)n; (void)e; if (m) *m = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE axc_enum(IOleContainer *This, DWORD f, IEnumUnknown **e) { (void)This; (void)f; if (e) *e = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE axc_lock(IOleContainer *This, BOOL l) { (void)This; (void)l; return S_OK; }
static const IOleContainerVtbl axc_vtbl = { axc_qi, axc_ar, axc_rl, axc_parse, axc_enum, axc_lock };
static HRESULT ax_container_of(vbobj ext, IOleContainer **out)
{
    *out = 0;
    if (!ext) return E_NOINTERFACE;
    vb_i32 mk = vb_mark();
    void *stash = vb_err_stash();
    vbvar f = vb_late_o(ext, "parent", VBM_GET, 0, 0);
    vbobj fo = !vb_errpend && f.vt == VT_DISPATCH ? f.u.o : 0;
    if (vb_errpend) vb_err_clear_pending();
    vb_err_unstash(stash);
    axcont *c = fo ? (axcont *)calloc(1, sizeof *c) : 0;
    if (c) { c->vt = &axc_vtbl; c->refs = 1; c->form = fo; vb_oaddref(fo); }
    vb_release(mk);
    if (!c) return E_NOINTERFACE;
    *out = (IOleContainer *)c;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE axs_GetContainer(IOleClientSite *This, IOleContainer **c)
{
    if (!c) return E_POINTER;
    return ax_container_of(AXS(This, cs)->ext, c);
}
static HRESULT STDMETHODCALLTYPE axs_ShowObject(IOleClientSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE axs_OnShowWindow(IOleClientSite *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE axs_RequestNewObjectLayout(IOleClientSite *This) { (void)This; return E_NOTIMPL; }
static const IOleClientSiteVtbl axs_cs_vtbl = { axs_cs_qi, axs_cs_ar, axs_cs_rl, axs_SaveObject, axs_GetMoniker,
                                                axs_GetContainer, axs_ShowObject, axs_OnShowWindow, axs_RequestNewObjectLayout };
static HRESULT STDMETHODCALLTYPE axs_OnControlInfoChanged(IOleControlSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE axs_LockInPlaceActive(IOleControlSite *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE axs_GetExtendedControl(IOleControlSite *This, IDispatch **d)
{
    axsite *s = AXS(This, ocs);
    if (!d) return E_POINTER;
    *d = s->ext ? ccw_of(s->ext) : 0;
    return *d ? S_OK : E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE axs_TransformCoords(IOleControlSite *This, POINTL *a, POINTF *b, DWORD f) { return ax_xform(AXS(This, ocs)->ext, a, b, f); }
static HRESULT STDMETHODCALLTYPE axs_TranslateAccelerator(IOleControlSite *This, MSG *m, DWORD k) { (void)This; (void)m; (void)k; return S_FALSE; }
static HRESULT STDMETHODCALLTYPE axs_OnFocus(IOleControlSite *This, BOOL f) { (void)This; (void)f; return S_OK; }
static HRESULT STDMETHODCALLTYPE axs_ShowPropertyFrame(IOleControlSite *This) { (void)This; return E_NOTIMPL; }
static const IOleControlSiteVtbl axs_ocs_vtbl = { axs_ocs_qi, axs_ocs_ar, axs_ocs_rl, axs_OnControlInfoChanged,
                                                  axs_LockInPlaceActive, axs_GetExtendedControl, axs_TransformCoords,
                                                  axs_TranslateAccelerator, axs_OnFocus, axs_ShowPropertyFrame };
static HRESULT STDMETHODCALLTYPE axs_tic(IDispatch *This, UINT *n) { (void)This; if (n) *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE axs_ti(IDispatch *This, UINT i, LCID l, ITypeInfo **t) { (void)This; (void)i; (void)l; if (t) *t = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE axs_ids(IDispatch *This, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *id)
{ (void)This; (void)r; (void)n; (void)l; for (UINT i = 0; i < c; i++) id[i] = DISPID_UNKNOWN; return DISP_E_UNKNOWNNAME; }
/* an ambient property of a control: the property of its form (Extender.Parent) - BackColor, ForeColor (a Long, OLE_COLOR)
   or Font (stdole's IFontDisp) - not of the PictureBox or Frame it is in, as VB6's container gives them (VB6 oracle
   VB-TESTS/DEV-AMB: a user control of VB6 in a PictureBox gets the form's &H8000000F; without them msvbvm60 takes
   &H80000005 and a control that takes Ambient.BackColor is white - MR's keyboards, Discord 2026-12-17) */
/* one property of a Font of the program as a VARIANT of the given type */
static int ax_fprop(vbobj fo, const char *n, VARTYPE t, VARIANT *out)
{
    VARIANT v; ole.VariantInit(&v); ole.VariantInit(out);
    vbvar x = vb_late_o(fo, n, VBM_GET, 0, 0);
    if (vb_errpend || !to_variant(x, &v)) return 0;
    int ok = SUCCEEDED(ole.VariantChangeType(out, &v, 0, t));
    ole.VariantClear(&v);
    return ok;
}
static int ax_ole_font(vbobj fo, VARIANT *res)
{
    typedef struct { UINT cb; LPOLESTR name; CY size; SHORT weight; SHORT charset; BOOL italic, underline, strike; } fdesc;
    typedef HRESULT (WINAPI *ocfi_fn)(fdesc *, REFIID, void **);
    static ocfi_fn ocfi;
    static const IID iid_fontdisp = { 0xBEF6E003, 0xA874, 0x101A, { 0x8B, 0xBA, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } };
    if (!ocfi) { HMODULE m = LoadLibraryA("oleaut32.dll"); FARPROC fp = m ? GetProcAddress(m, "OleCreateFontIndirect") : 0;
                 memcpy(&ocfi, &fp, sizeof fp); }
    if (!ocfi) return 0;
    VARIANT nm, sz, wt, cs, it, ul, st;
    if (!ax_fprop(fo, "Name", VT_BSTR, &nm)) return 0;
    fdesc d; memset(&d, 0, sizeof d);
    d.cb = sizeof d; d.name = nm.bstrVal;
    d.size.int64 = ax_fprop(fo, "Size", VT_CY, &sz) ? sz.cyVal.int64 : 82500;
    d.weight = ax_fprop(fo, "Weight", VT_I2, &wt) ? wt.iVal : 400;
    d.charset = ax_fprop(fo, "Charset", VT_I2, &cs) ? cs.iVal : 0;
    d.italic = ax_fprop(fo, "Italic", VT_BOOL, &it) && it.boolVal;
    d.underline = ax_fprop(fo, "Underline", VT_BOOL, &ul) && ul.boolVal;
    d.strike = ax_fprop(fo, "Strikethrough", VT_BOOL, &st) && st.boolVal;
    IDispatch *fd = 0;
    HRESULT hr = ocfi(&d, &iid_fontdisp, (void **)&fd);
    ole.VariantClear(&nm);
    if (FAILED(hr) || !fd) return 0;
    res->vt = VT_DISPATCH; res->pdispVal = fd;
    return 1;
}
/* the designer's (lbaxhost): VB6's default font of a form, MS Sans Serif 8.25 */
static int ax_default_font(VARIANT *res)
{
    typedef struct { UINT cb; LPOLESTR name; CY size; SHORT weight; SHORT charset; BOOL italic, underline, strike; } fdesc;
    typedef HRESULT (WINAPI *ocfi_fn)(fdesc *, REFIID, void **);
    static const IID iid_fontdisp = { 0xBEF6E003, 0xA874, 0x101A, { 0x8B, 0xBA, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } };
    HMODULE m = LoadLibraryA("oleaut32.dll");
    FARPROC fp = m ? GetProcAddress(m, "OleCreateFontIndirect") : 0;
    ocfi_fn ocfi; memcpy(&ocfi, &fp, sizeof fp);
    if (!ocfi) return 0;
    fdesc d; memset(&d, 0, sizeof d);
    d.cb = sizeof d; d.name = (LPOLESTR)L"MS Sans Serif"; d.size.int64 = 82500; d.weight = 400;
    IDispatch *fd = 0;
    if (FAILED(ocfi(&d, &iid_fontdisp, (void **)&fd)) || !fd) return 0;
    res->vt = VT_DISPATCH; res->pdispVal = fd;
    return 1;
}
static int ax_via_prop(vbobj ext, const char *via, const char *pn, VARIANT *res)
{
    vb_i32 m = vb_mark();
    void *stash = vb_err_stash();
    int ok = 0;
    ole.VariantInit(res);
    vbvar f = vb_late_o(ext, via, VBM_GET, 0, 0);
    if (!vb_errpend && f.vt == VT_DISPATCH && f.u.o) {
        vbvar v = vb_late_o(f.u.o, pn, VBM_GET, 0, 0);
        ok = !vb_errpend && to_variant(v, res);
        if (ok && strcmp(pn, "Font") && res->vt != VT_I4) {
            VARIANT t; ole.VariantInit(&t);
            ok = SUCCEEDED(ole.VariantChangeType(&t, res, 0, VT_I4));
            ole.VariantClear(res);
            if (ok) *res = t;
        }
        if (ok && !strcmp(pn, "Font")) {          /* a font of OLE (OleCreateFontIndirect) like the form's: a control
                                                     copies it (UserControl.Font = Ambient.Font: IFont::Clone) */
            ole.VariantClear(res); ok = 0;
            if (v.vt == VT_DISPATCH && v.u.o) ok = ax_ole_font(v.u.o, res);
        }
    }
    vb_err_clear_pending();
    vb_err_unstash(stash);
    vb_release(m);
    return ok;
}
static int ax_form_prop(vbobj ext, const char *pn, VARIANT *res) { return ax_via_prop(ext, "Parent", pn, res); }

/* The background of the window of AtlAxWin a control is in: the BackColor of its container (Extender.Container, else
   the form), as VB6 shows it around a user control of BackStyle 0 (transparent: its window has a region), where ATL
   paints nothing (the screen behind the program: a project of MR, Discord 2026-12-17; DEV-AMB CtlTr) */
static const GUID g_IID_IViewObject_ax = { 0x0000010D, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const WCHAR ax_wp_prop[] = L"LbAxWp", ax_ext_prop[] = L"LbAxExt", ax_unk_prop[] = L"LbAxUnk";
static COLORREF ax_back_rgb(HWND hw)
{
    vbobj ext = (vbobj)GetPropW(hw, ax_ext_prop);
    VARIANT v;
    unsigned long c = 0x8000000FUL;
    if (ext && (ax_via_prop(ext, "Container", "BackColor", &v) || ax_form_prop(ext, "BackColor", &v))) c = (unsigned long)v.lVal;
    return (c & 0x80000000UL) ? GetSysColor((int)(c & 0xFF)) : (COLORREF)(c & 0xFFFFFF);
}
static LRESULT CALLBACK ax_win_proc(HWND hw, UINT msg, WPARAM wp, LPARAM lp)
{
    WNDPROC old = (WNDPROC)GetPropW(hw, ax_wp_prop);
    if (!old) return DefWindowProcW(hw, msg, wp, lp);
    if (msg == WM_ERASEBKGND && wp) {
        RECT r;
        GetClientRect(hw, &r);
        HBRUSH b = CreateSolidBrush(ax_back_rgb(hw));
        FillRect((HDC)wp, &r, b);
        DeleteObject(b);
        return 1;
    }
    /* a windowless control (no window of its own in AtlAxWin's: the MSForms controls of FM20.DLL): its picture over the
       BackColor of its container. ATL fills behind it with the ambient BackColor as an RGB, and the form's system
       colour (&H8000000F) is black there: a transparent MSForms Label was a black box (Phase 62, DEV-62/x_fm20b) */
    if (msg == WM_PAINT && GetPropW(hw, ax_unk_prop) && !GetWindow(hw, GW_CHILD)) {
        IUnknown *u = (IUnknown *)GetPropW(hw, ax_unk_prop);
        IViewObject *vo = 0;
        if (SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IViewObject_ax, (void **)&vo)) && vo) {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hw, &ps);
            RECT r; GetClientRect(hw, &r);
            HDC md = CreateCompatibleDC(dc);
            HBITMAP bm = CreateCompatibleBitmap(dc, r.right > 0 ? r.right : 1, r.bottom > 0 ? r.bottom : 1);
            HGDIOBJ ob = SelectObject(md, bm);
            HBRUSH b = CreateSolidBrush(ax_back_rgb(hw));
            FillRect(md, &r, b);
            DeleteObject(b);
            RECTL rl = { r.left, r.top, r.right, r.bottom };
            IViewObject_Draw(vo, DVASPECT_CONTENT, -1, 0, 0, 0, md, &rl, &rl, 0, 0);
            BitBlt(dc, 0, 0, r.right, r.bottom, md, 0, 0, SRCCOPY);
            SelectObject(md, ob); DeleteObject(bm); DeleteDC(md);
            EndPaint(hw, &ps);
            IViewObject_Release(vo);
            return 0;
        }
    }
    if (msg == WM_NCDESTROY) {
        SetWindowLongPtrW(hw, GWLP_WNDPROC, (LONG_PTR)old);
        RemovePropW(hw, ax_wp_prop); RemovePropW(hw, ax_ext_prop); RemovePropW(hw, ax_unk_prop);
    }
    return CallWindowProcW(old, hw, msg, wp, lp);
}
static void ax_win_back(HWND hw, vbobj ext)
{
    if (!ext || GetPropW(hw, ax_wp_prop)) return;
    SetPropW(hw, ax_ext_prop, (HANDLE)ext);
    LONG_PTR old = SetWindowLongPtrW(hw, GWLP_WNDPROC, (LONG_PTR)ax_win_proc);
    if (old) SetPropW(hw, ax_wp_prop, (HANDLE)old); else RemovePropW(hw, ax_ext_prop);
}
/* the same ambient properties for AtlAxWin's site, which the control has once it is put in its window (ATL's own:
   BackColor 0, the system's font - Ambient.BackColor of VB6's oracle DEV-AMB is still the form's): put through the
   IDispatch of its host (IAxWinAmbientDispatch, DISPIDs -701/-704/-703/-709) before the control is put in it
   (IAxWinHostWindow and IAxWinAmbientDispatch of atl.dll: {B6EA2050/2051-048A-11D1-82B9-00C04FB9942E}) */
static void ax_amb_put(IDispatch *d, DISPID id, VARIANT *v)
{
    DISPID pn = DISPID_PROPERTYPUT;
    DISPPARAMS dp = { v, &pn, 1, 1 };
    HRESULT h = IDispatch_Invoke(d, id, &g_IID_NULL, LOCALE_USER_DEFAULT,
                                 v->vt == VT_DISPATCH ? DISPATCH_PROPERTYPUTREF : DISPATCH_PROPERTYPUT, &dp, 0, 0, 0);
    if (FAILED(h) && v->vt == VT_DISPATCH)
        h = IDispatch_Invoke(d, id, &g_IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYPUT, &dp, 0, 0, 0);
    if (getenv("VBRT_TRACE")) fprintf(stderr, "ax: ambient %ld put: %08lx\n", (long)id, (unsigned long)h);
}
/* The control is put in its window by the host AtlAxWin made for it (IAxWinHostWindow::AttachControl), whose ambient
   properties ax_host_ambient has set: AtlAxAttachControl would make a new host, ambient BackColor 0 and the font of the
   dialogs, and setting them then gives the control AmbientChanged events VB6 does not give */
static HRESULT ax_attach(IUnknown *u, HWND hw, IUnknown **cont)
{
    static const GUID iid_awhw = { 0xB6EA2050, 0x048A, 0x11D1, { 0x82, 0xB9, 0x00, 0xC0, 0x4F, 0xB9, 0x94, 0x2E } };
    IUnknown *host = 0; IUnknown *hwh = 0;
    *cont = 0;
    if (SUCCEEDED(atl.AtlAxGetHost(hw, &host)) && host) {
        if (SUCCEEDED(IUnknown_QueryInterface(host, &iid_awhw, (void **)&hwh)) && hwh) {
            typedef HRESULT (STDMETHODCALLTYPE *attach_fn)(IUnknown *, IUnknown *, HWND);
            HRESULT h = ((attach_fn)(*(void ***)hwh)[5])(hwh, u, hw);         /* (QueryInterface, AddRef, Release,
                                                                                    CreateControl, CreateControlEx) */
            IUnknown_Release(hwh);
            if (getenv("VBRT_TRACE")) fprintf(stderr, "ax: put in its window by AtlAxWin's host (%08lx)\n", (unsigned long)h);
            if (SUCCEEDED(h)) { *cont = host; return h; }
        }
        IUnknown_Release(host);
    }
    return atl.AtlAxAttachControl(u, hw, cont);
}
static void ax_host_ambient(HWND hw, vbobj ext)
{
    IUnknown *host = 0; IDispatch *ad = 0;
    if ((!ext && !ax_design) || FAILED(atl.AtlAxGetHost(hw, &host)) || !host) return;
    if (SUCCEEDED(IUnknown_QueryInterface(host, &g_IID_IDispatch, (void **)&ad)) && ad) {
        VARIANT v;
        if (!ext) {                             /* the designer's */
            v.vt = VT_I4; v.lVal = ax_dback; ax_amb_put(ad, -701, &v);
            v.vt = VT_I4; v.lVal = ax_dfore; ax_amb_put(ad, -704, &v);
            v.vt = VT_BOOL; v.boolVal = VARIANT_FALSE; ax_amb_put(ad, -709, &v);
            if (ax_default_font(&v)) { ax_amb_put(ad, -703, &v); ole.VariantClear(&v); }
        } else {
            /* (LBVC_AX_WINDOWED=1: a control that can be windowless - the MSForms controls of FM20.DLL - gets a window of
               its own; by default it is windowless, as in VB6) */
            if (getenv("LBVC_AX_WINDOWED")) {
                LPOLESTR nm = L"AllowWindowlessActivation"; DISPID id;
                if (SUCCEEDED(IDispatch_GetIDsOfNames(ad, &g_IID_NULL, &nm, 1, LOCALE_USER_DEFAULT, &id))) {
                    v.vt = VT_BOOL; v.boolVal = VARIANT_FALSE; ax_amb_put(ad, id, &v);
                }
            }
            if (ax_form_prop(ext, "BackColor", &v)) ax_amb_put(ad, -701, &v);
            if (ax_form_prop(ext, "ForeColor", &v)) ax_amb_put(ad, -704, &v);
            if (ax_form_prop(ext, "Font", &v)) { ax_amb_put(ad, -703, &v); ole.VariantClear(&v); }
        }
        IDispatch_Release(ad);
    }
    IUnknown_Release(host);
}
static HRESULT STDMETHODCALLTYPE axs_invoke(IDispatch *This, DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *dp,
                                            VARIANT *res, EXCEPINFO *ei, UINT *ae)
{
    (void)r; (void)l; (void)f; (void)dp; (void)ei; (void)ae;
    axsite *s = AXS(This, amb);
    if (!res) return DISP_E_MEMBERNOTFOUND;
    ole.VariantInit(res);
    if (id == -709) { res->vt = VT_BOOL; res->boolVal = ax_design ? VARIANT_FALSE : VARIANT_TRUE; return S_OK; }   /* UserMode */
    if (!s->ext && ax_design) {                 /* (the designer's: no control of a form) */
        if (id == -701 || id == -704) { res->vt = VT_I4; res->lVal = id == -701 ? ax_dback : ax_dfore; return S_OK; }
        if (id == -703) return ax_default_font(res) ? S_OK : DISP_E_MEMBERNOTFOUND;
        if (id == -702) {
            WCHAR w[256];
            if (!ax_dname[0] || MultiByteToWideChar(CP_UTF8, 0, ax_dname, -1, w, 256) <= 0) return DISP_E_MEMBERNOTFOUND;
            res->vt = VT_BSTR; res->bstrVal = ole.SysAllocStringLen(w, (UINT)wcslen(w));
            return S_OK;
        }
    }
    /* BackColor, ForeColor and Font of the form (not of the PictureBox or Frame the control is in), as VB6's container
       gives them (VB6 oracle VB-TESTS/DEV-AMB: a user control of VB6 in a PictureBox gets the form's &H8000000F;
       without them msvbvm60 takes &H80000005 - its keys drawn on white, MR's keyboards, Discord 2026-12-17) */
    if ((id == -701 || id == -704 || id == -703) && s->ext)
        return ax_form_prop(s->ext, id == -701 ? "BackColor" : id == -704 ? "ForeColor" : "Font", res) ? S_OK : DISP_E_MEMBERNOTFOUND;
    if (id == -711 || id == -712 || id == -713) { res->vt = VT_BOOL; res->boolVal = VARIANT_FALSE; return S_OK; }
                                                /* ShowGrabHandles, ShowHatching, DisplayAsDefault: not at run time */
    if (id == -702 && s->ext) {                                                         /* DisplayName: its Name */
        vb_i32 m = vb_mark();
        void *stash = vb_err_stash();
        vbvar n = vb_late_o(s->ext, "Name", VBM_GET, 0, 0);
        int ok = !vb_errpend && to_variant(n, res);
        vb_err_clear_pending();
        vb_err_unstash(stash);
        vb_release(m);
        return ok ? S_OK : DISP_E_MEMBERNOTFOUND;
    }
    return DISP_E_MEMBERNOTFOUND;
}
static const IDispatchVtbl axs_amb_vtbl = { axs_amb_qi, axs_amb_ar, axs_amb_rl, axs_tic, axs_ti, axs_ids, axs_invoke };

/* The Extender after the control is put in its window. Then its site is AtlAxWin's (a new one: AtlAxAttachControl
   makes its own host), whose IOleControlSite::GetExtendedControl gives the control itself (ATL: m_spOleObject) or
   nothing (Wine). A user control of VB6 that asks its Extender for its size in its Resize (Krool's VBFlexGrid 1.8:
   With UserControl.Extender ... .Height) then calls its own Height, which is Extender.Height again, until the stack
   is gone and the program ends without a message (MR, Discord 2026-12-09). GetExtendedControl of AtlAxWin's site
   gives the control of the form instead, as VB6's container does: its entry of the vtable of atl.dll (one for all
   its sites) is ours, and a site in the window of one of our controls (ax_xsite: IOleWindow::GetWindow) answers
   with its control of the form, the others as ATL. */
typedef HRESULT (STDMETHODCALLTYPE *ax_gec_fn)(IOleControlSite *, IDispatch **);
typedef HRESULT (STDMETHODCALLTYPE *ax_tc_fn)(IOleControlSite *, POINTL *, POINTF *, DWORD);
typedef HRESULT (STDMETHODCALLTYPE *ax_ta_fn)(IOleControlSite *, MSG *, DWORD);
static struct { void **vt; ax_gec_fn orig; ax_tc_fn tc; ax_ta_fn ta; } ax_gecs[4]; static int nax_gecs;
typedef HRESULT (STDMETHODCALLTYPE *ax_gc_fn)(IOleClientSite *, IOleContainer **);
static struct { void **vt; ax_gc_fn orig; } ax_gcs[4]; static int nax_gcs;   /* (Phase 62b: GetContainer) */
static vb_axc *ax_of_hwnd(HWND h);
static int ax_tab_done;                         /* the site moved the focus for this Tab (ax_getmsg: not again) */
static struct { HWND hw; vbobj ext; } *ax_xs; static int nax_xs, cap_ax_xs;
static const GUID g_IID_IOleWindow = { 0x00000114, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static HRESULT STDMETHODCALLTYPE ax_gec_hook(IOleControlSite *This, IDispatch **d)
{
    HWND hw = 0;
    IOleWindow *ow = 0;
    if (nax_xs && SUCCEEDED(IOleControlSite_QueryInterface(This, &g_IID_IOleWindow, (void **)&ow)) && ow) {
        if (FAILED(IOleWindow_GetWindow(ow, &hw))) hw = 0;
        IOleWindow_Release(ow);
    }
    for (int i = 0; hw && i < nax_xs; i++)
        if (ax_xs[i].hw == hw) {
            if (!d) return E_POINTER;
            *d = ccw_of(ax_xs[i].ext);
            return *d ? S_OK : E_NOTIMPL;
        }
    void **vt = *(void ***)This;
    for (int i = 0; i < nax_gecs; i++) if (ax_gecs[i].vt == vt) return ax_gecs[i].orig(This, d);
    if (d) *d = 0;
    return E_NOTIMPL;
}
/* TransformCoords of AtlAxWin's site: in the units of the container of the control of the form (ax_xform) */
static HRESULT STDMETHODCALLTYPE ax_tc_hook(IOleControlSite *This, POINTL *a, POINTF *b, DWORD f)
{
    HWND hw = 0;
    IOleWindow *ow = 0;
    if (nax_xs && SUCCEEDED(IOleControlSite_QueryInterface(This, &g_IID_IOleWindow, (void **)&ow)) && ow) {
        if (FAILED(IOleWindow_GetWindow(ow, &hw))) hw = 0;
        IOleWindow_Release(ow);
    }
    for (int i = 0; hw && i < nax_xs; i++) if (ax_xs[i].hw == hw) return ax_xform(ax_xs[i].ext, a, b, f);
    void **vt = *(void ***)This;
    for (int i = 0; i < nax_gecs; i++) if (ax_gecs[i].vt == vt && ax_gecs[i].tc) return ax_gecs[i].tc(This, a, b, f);
    return E_NOTIMPL;
}
/* TranslateAccelerator of AtlAxWin's site: Tab / Shift+Tab a control gives its container (the MSForms TextBox of FM20
   does, after its KeyDown) moves the focus in the tab order of the form, as VB6's site does (Phase 62, VB-TESTS/DEV-62/
   x_fm20); ATL's own answers S_FALSE and the focus stayed */
static HRESULT STDMETHODCALLTYPE ax_ta_hook(IOleControlSite *This, MSG *m, DWORD mods)
{
    HWND hw = 0;
    IOleWindow *ow = 0;
    if (m && m->message == WM_KEYDOWN && m->wParam == VK_TAB && !(mods & 6) &&
        SUCCEEDED(IOleControlSite_QueryInterface(This, &g_IID_IOleWindow, (void **)&ow)) && ow) {
        if (FAILED(IOleWindow_GetWindow(ow, &hw))) hw = 0;
        IOleWindow_Release(ow);
        vb_axc *a = hw ? ax_of_hwnd(hw) : 0;
        if (a && a->fcb) { a->fcb(a->fctx, (mods & 1) ? 3 : 2); ax_tab_done = 1; return S_OK; }
    }
    void **vt = *(void ***)This;
    for (int i = 0; i < nax_gecs; i++) if (ax_gecs[i].vt == vt && ax_gecs[i].ta) return ax_gecs[i].ta(This, m, mods);
    return S_FALSE;
}
/* GetContainer of AtlAxWin's site: for a site in the window of one of our controls, the container whose IDispatch is
   its form (UserControl.Parent, as VB6's site), the others as ATL (Phase 62b) */
static HRESULT STDMETHODCALLTYPE ax_gc_hook(IOleClientSite *This, IOleContainer **c)
{
    HWND hw = 0;
    IOleWindow *ow = 0;
    if (nax_xs && SUCCEEDED(IOleClientSite_QueryInterface(This, &g_IID_IOleWindow, (void **)&ow)) && ow) {
        if (FAILED(IOleWindow_GetWindow(ow, &hw))) hw = 0;
        IOleWindow_Release(ow);
    }
    for (int i = 0; hw && i < nax_xs; i++)
        if (ax_xs[i].hw == hw) { if (!c) return E_POINTER; return ax_container_of(ax_xs[i].ext, c); }
    void **vt = *(void ***)This;
    for (int i = 0; i < nax_gcs; i++) if (ax_gcs[i].vt == vt) return ax_gcs[i].orig(This, c);
    if (c) *c = 0;
    return E_NOINTERFACE;
}
static void ax_gc_patch(IUnknown *host)
{
    IOleClientSite *cs = 0;
    if (FAILED(IUnknown_QueryInterface(host, &g_IID_IOleClientSite, (void **)&cs)) || !cs) return;
    void **vt = *(void ***)cs;
    IOleClientSite_Release(cs);
    ax_gc_fn hook = ax_gc_hook;
    void *hp; memcpy(&hp, &hook, sizeof hp);
    DWORD old;
    if (vt[5] == hp || nax_gcs >= 4 || !VirtualProtect(&vt[5], sizeof(void *), PAGE_EXECUTE_READWRITE, &old)) return;
    ax_gcs[nax_gcs].vt = vt;                    /* (QueryInterface, AddRef, Release, SaveObject, GetMoniker, GetContainer) */
    memcpy(&ax_gcs[nax_gcs].orig, &vt[5], sizeof(void *));
    vt[5] = hp;
    VirtualProtect(&vt[5], sizeof(void *), old, &old);
    nax_gcs++;
}
/* (1: the window hw of a control gives ext as its Extender) */
static int ax_xsite(HWND hw, vbobj ext)
{
    IUnknown *host = 0; IOleControlSite *s = 0;
    if (!ext || FAILED(atl.AtlAxGetHost(hw, &host)) || !host) return 0;
    ax_gc_patch(host);
    if (FAILED(IUnknown_QueryInterface(host, &g_IID_IOleControlSite, (void **)&s))) s = 0;
    IUnknown_Release(host);
    if (!s) return 0;
    void **vt = *(void ***)s;
    IOleControlSite_Release(s);
    ax_gec_fn hook = ax_gec_hook;
    void *hp; memcpy(&hp, &hook, sizeof hp);
    if (vt[5] != hp) {                          /* (QueryInterface, AddRef, Release, OnControlInfoChanged,
                                                    LockInPlaceActive, GetExtendedControl) */
        DWORD old;
        if (nax_gecs >= 4 || !VirtualProtect(&vt[5], sizeof(void *), PAGE_EXECUTE_READWRITE, &old)) return 0;
        ax_gecs[nax_gecs].vt = vt;
        memcpy(&ax_gecs[nax_gecs].orig, &vt[5], sizeof(void *));
        vt[5] = hp;
        VirtualProtect(&vt[5], sizeof(void *), old, &old);
        ax_tc_fn tch = ax_tc_hook;               /* (TransformCoords, the next entry) */
        void *tp; memcpy(&tp, &tch, sizeof tp);
        if (VirtualProtect(&vt[6], sizeof(void *), PAGE_EXECUTE_READWRITE, &old)) {
            memcpy(&ax_gecs[nax_gecs].tc, &vt[6], sizeof(void *));
            vt[6] = tp;
            VirtualProtect(&vt[6], sizeof(void *), old, &old);
        }
        ax_ta_fn tah = ax_ta_hook;               /* (TranslateAccelerator, the next one) */
        void *tap; memcpy(&tap, &tah, sizeof tap);
        if (VirtualProtect(&vt[7], sizeof(void *), PAGE_EXECUTE_READWRITE, &old)) {
            memcpy(&ax_gecs[nax_gecs].ta, &vt[7], sizeof(void *));
            vt[7] = tap;
            VirtualProtect(&vt[7], sizeof(void *), old, &old);
        }
        nax_gecs++;
    }
    if (nax_xs == cap_ax_xs) {
        int nc = cap_ax_xs ? cap_ax_xs * 2 : 8;
        void *p = realloc(ax_xs, (size_t)nc * sizeof *ax_xs);
        if (!p) return 0;
        ax_xs = p; cap_ax_xs = nc;
    }
    ax_xs[nax_xs].hw = hw; ax_xs[nax_xs].ext = ext; nax_xs++;
    return 1;
}
static void ax_xsite_free(HWND hw)
{
    for (int i = 0; hw && i < nax_xs; i++) if (ax_xs[i].hw == hw) { ax_xs[i] = ax_xs[--nax_xs]; break; }
}

static BOOL CALLBACK ax_trace_child(HWND c, LPARAM lp);
void *vb_ax_create(const char *clsid, const char *const *props, void *parent, int w, int h)
{
    int trace = getenv("VBRT_TRACE") != 0;
    vbobj axext = ax_ext_next;                  /* (taken first: it is for this control only, made or not) */
    ax_ext_next = 0;
    if (!clsid || !*clsid || !parent || !ole_load() || !atl_load()) {
        if (trace) fprintf(stderr, "ax: %s: no COM or no atl.dll\n", clsid ? clsid : "?");
        return 0;
    }
    WCHAR wc[64]; CLSID cl;
    if (MultiByteToWideChar(CP_UTF8, 0, clsid, -1, wc, 64) <= 0 || FAILED(ole.CLSIDFromString(wc, &cl))) {
        if (trace) fprintf(stderr, "ax: %s: not a CLSID\n", clsid);
        return 0;
    }
    IUnknown *u = 0;
    const char *lic = 0;
    for (const char *const *p = props; p && p[0] && p[1]; p += 2)
        if (!_stricmp(p[0], "_LbLicKey")) { lic = p[1][0] ? p[1] + 1 : p[1]; break; }
    HRESULT hr = ax_new(&cl, &u, lic);
    if (FAILED(hr) || !u) {
        if (trace) fprintf(stderr, "ax: %s: cannot make it (%08lx)\n", clsid, (unsigned long)hr);
        return 0;
    }
    HWND hw = CreateWindowExW(0, L"AtlAxWin", 0, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0,
                              w > 0 ? w : 1, h > 0 ? h : 1, (HWND)parent, 0, GetModuleHandleW(0), 0);
    if (!hw) { if (trace) fprintf(stderr, "ax: %s: no window (%lu)\n", clsid, (unsigned long)GetLastError()); IUnknown_Release(u); return 0; }
    /* OLEMISC_SETCLIENTSITEFIRST: the site of its container before it loads, as VB6 does (VB6 oracle f_ocxadd: a
       ScriptControl of Controls.Add has no Language yet) */
    SIZEL ext = { 0, 0 }; int has_ext = 0, oursite = 0;
    IOleObject *oo = 0;
    DWORD misc = 0;
    if (SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IOleObject, (void **)&oo)) && oo) {
        IUnknown *host = 0; IOleClientSite *site = 0;
        if (FAILED(IOleObject_GetMiscStatus(oo, DVASPECT_CONTENT, &misc))) misc = 0;
        if ((misc & OLEMISC_SETCLIENTSITEFIRST) && !(misc & OLEMISC_INVISIBLEATRUNTIME) && (axext || ax_design)) {
            /* (the Extender for its ReadProperties: our site while it loads; AtlAxWin's when it is put in its window) */
            axsite *as = (axsite *)calloc(1, sizeof *as);
            if (as) {
                as->cs = &axs_cs_vtbl; as->ocs = &axs_ocs_vtbl; as->amb = &axs_amb_vtbl; as->refs = 1; as->ext = axext;
                IOleObject_SetClientSite(oo, (IOleClientSite *)&as->cs);
                axs_release(as);
                oursite = 1;
            }
        } else if ((misc & (OLEMISC_SETCLIENTSITEFIRST | OLEMISC_INVISIBLEATRUNTIME)) &&
            SUCCEEDED(atl.AtlAxGetHost(hw, &host)) && host) {
            if (SUCCEEDED(IUnknown_QueryInterface(host, &g_IID_IOleClientSite, (void **)&site)) && site) {
                IOleObject_SetClientSite(oo, site);
                IOleClientSite_Release(site);
            }
            IUnknown_Release(host);
        }
    }
    hr = ax_load(u, props, "");
    if (trace) fprintf(stderr, "ax: %s: loaded (%08lx)\n", clsid, (unsigned long)hr);
    if (oo) {
        has_ext = SUCCEEDED(IOleObject_GetExtent(oo, DVASPECT_CONTENT, &ext));
        /* our site of its loading goes: AtlAxWin's host puts its own (Phase 62: a control that keeps the first site -
           the MSForms controls of FM20.DLL - asked that one for IOleInPlaceSite and was never activated: invisible,
           VB-TESTS/DEV-62/x_fm20b; its Extender after this: ax_xsite) */
        if (oursite) IOleObject_SetClientSite(oo, 0);
        IOleObject_Release(oo);
    }
    IUnknown *cont = 0;
    /* one invisible at run time (ScriptControl, a timer) is not activated in a window, as VB6 (its site only): ATL's
       activation would change it (a new ScriptControl would get Language "VBScript"; VB6 oracle f_ocxadd: "") */
    if (!(misc & OLEMISC_INVISIBLEATRUNTIME)) ax_host_ambient(hw, axext);
    int xsite = !(misc & OLEMISC_INVISIBLEATRUNTIME) && ax_xsite(hw, axext);   /* (its Resize while it is put in
                                                                                  its window asks for it) */
    hr = (misc & OLEMISC_INVISIBLEATRUNTIME) ? S_OK : ax_attach(u, hw, &cont);
    if (FAILED(hr)) {
        if (trace) fprintf(stderr, "ax: %s: AtlAxAttachControl %08lx\n", clsid, (unsigned long)hr);
        DestroyWindow(hw); if (xsite) ax_xsite_free(hw); IUnknown_Release(u); return 0;
    }
    vb_axc *a = (vb_axc *)calloc(1, sizeof *a);
    if (!a) { DestroyWindow(hw); if (xsite) ax_xsite_free(hw); if (cont) IUnknown_Release(cont); IUnknown_Release(u); return 0; }
    a->unk = u; a->cont = cont; a->hwnd = hw; a->ext = ext; a->has_ext = has_ext; a->xsite = xsite;
    if (trace) {                                /* (Phase 62: how it was activated - windowless or its own window) */
        static const GUID iid_ipow = { 0x1C2056CC, 0x5EF4, 0x101B, { 0x8B, 0xC8, 0x00, 0xAA, 0x00, 0x3E, 0x3B, 0x29 } };
        static const GUID iid_ipo = { 0x00000113, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
        IUnknown *wl = 0; IOleInPlaceObject *ip = 0; HWND own = 0; RECT rc; GetClientRect(hw, &rc);
        int haswl = SUCCEEDED(IUnknown_QueryInterface(u, &iid_ipow, (void **)&wl)) && wl;
        if (wl) IUnknown_Release(wl);
        if (SUCCEEDED(IUnknown_QueryInterface(u, &iid_ipo, (void **)&ip)) && ip) {
            if (FAILED(IOleInPlaceObject_GetWindow(ip, &own))) own = 0;
            IOleInPlaceObject_Release(ip);
        }
        fprintf(stderr, "ax: %s: host %p %ldx%ld, windowless iface %d, own window %p, misc %08lx, visible %d\n", clsid,
                (void *)hw, (long)rc.right, (long)rc.bottom, haswl, (void *)own, (unsigned long)misc, IsWindowVisible(hw));
        if (getenv("LBVC_AX_DOVERB")) {         /* (diagnosis: the in-place activation asked again, its HRESULT) */
            IOleObject *o2 = 0; IUnknown *h2 = 0; IOleClientSite *s2 = 0;
            if (SUCCEEDED(IUnknown_QueryInterface(u, &g_IID_IOleObject, (void **)&o2)) && o2) {
                if (SUCCEEDED(atl.AtlAxGetHost(hw, &h2)) && h2) {
                    IOleClientSite *cur = 0;
                    HRESULT hs = IOleObject_GetClientSite(o2, &cur);
                    if (SUCCEEDED(IUnknown_QueryInterface(h2, &g_IID_IOleClientSite, (void **)&s2)) && s2) {
                        HRESULT hv = IOleObject_DoVerb(o2, OLEIVERB_INPLACEACTIVATE, 0, s2, 0, hw, &rc);
                        fprintf(stderr, "ax:   site now %p (%08lx), host site %p, DoVerb(INPLACEACTIVATE) %08lx\n",
                                (void *)cur, (unsigned long)hs, (void *)s2, (unsigned long)hv);
                        IOleClientSite_Release(s2);
                    }
                    if (cur) IOleClientSite_Release(cur);
                    IUnknown_Release(h2);
                }
                IOleObject_Release(o2);
            }
            EnumChildWindows(hw, ax_trace_child, 0);
        }
    }
    if (!(misc & OLEMISC_INVISIBLEATRUNTIME)) {
        ax_win_back(hw, axext);
        if (GetPropW(hw, ax_wp_prop)) SetPropW(hw, ax_unk_prop, (HANDLE)u);   /* (its picture when windowless) */
    }
    a->rcw = rcw_of(u);
    if (a->rcw) vb_oaddref(a->rcw);
    return a;
}

vbobj vb_ax_object(void *ax) { return ax ? ((vb_axc *)ax)->rcw : 0; }

/* the size the control wants (IOleObject::GetExtent before it was put in its window), in twips */
int vb_ax_extent(void *ax, double *w, double *h)
{
    vb_axc *a = (vb_axc *)ax;
    if (!a || !a->has_ext) return 0;
    *w = a->ext.cx * 1440.0 / 2540.0; *h = a->ext.cy * 1440.0 / 2540.0;
    return 1;
}

/* its class information (IProvideClassInfo): what the VBControlExtender of Controls.Add needs to reach the members
   of the control itself (VB6 oracle f_ocxadd: the ScriptControl has none, 438; the Calendar has it) */
int vb_ax_classinfo(void *ax)
{
    vb_axc *a = (vb_axc *)ax;
    IUnknown *p = 0;
    if (!a || !a->unk || FAILED(IUnknown_QueryInterface(a->unk, &g_IID_IProvideClassInfo, (void **)&p)) || !p) return 0;
    IUnknown_Release(p);
    return 1;
}

/* a control that is not seen when the program runs (ScriptControl, a Timer of an .ocx): OLEMISC_INVISIBLEATRUNTIME */
int vb_ax_invisible(void *ax)
{
    vb_axc *a = (vb_axc *)ax;
    IOleObject *oo = 0;
    DWORD misc = 0;
    if (!a || !a->unk || FAILED(IUnknown_QueryInterface(a->unk, &g_IID_IOleObject, (void **)&oo)) || !oo) return 0;
    if (FAILED(IOleObject_GetMiscStatus(oo, DVASPECT_CONTENT, &misc))) misc = 0;
    IOleObject_Release(oo);
    return (misc & OLEMISC_INVISIBLEATRUNTIME) != 0;
}

static BOOL CALLBACK ax_trace_child(HWND c, LPARAM lp)
{
    WCHAR cls[64]; RECT r; GetClassNameW(c, cls, 64); GetWindowRect(c, &r);
    fprintf(stderr, "ax:   child %p of %p [%ls] %ld,%ld %ldx%ld vis %d\n", (void *)c, (void *)GetParent(c), cls,
            (long)r.left, (long)r.top, (long)(r.right - r.left), (long)(r.bottom - r.top), IsWindowVisible(c));
    (void)lp;
    return TRUE;
}
static BOOL CALLBACK ax_trace_top(HWND c, LPARAM lp)
{
    WCHAR cls[64]; RECT r; GetClassNameW(c, cls, 64); GetWindowRect(c, &r);
    fprintf(stderr, "ax:   top %p [%ls] %ld,%ld %ldx%ld vis %d active %d\n", (void *)c, cls, (long)r.left, (long)r.top,
            (long)(r.right - r.left), (long)(r.bottom - r.top), IsWindowVisible(c), GetActiveWindow() == c);
    (void)lp;
    return TRUE;
}
void vb_ax_trace_windows(void *ax)
{
    vb_axc *a = (vb_axc *)ax;
    if (!a || !getenv("VBRT_TRACE")) return;
    fprintf(stderr, "ax: windows of %p (focus %p, fg %p):\n", (void *)a->hwnd, (void *)GetFocus(), (void *)GetForegroundWindow());
    EnumChildWindows(a->hwnd, ax_trace_child, 0);
    EnumThreadWindows(GetCurrentThreadId(), ax_trace_top, 0);
}
void vb_ax_move(void *ax, int w, int h)
{
    vb_axc *a = (vb_axc *)ax;
    if (a && a->hwnd) MoveWindow(a->hwnd, 0, 0, w > 0 ? w : 1, h > 0 ? h : 1, TRUE);
    if (a && getenv("VBRT_TRACE")) fprintf(stderr, "ax: move %p to %dx%d\n", (void *)a->hwnd, w, h);
}

int vb_ax_events(void *ax, void (*fn)(void *ctx, const char *name, vb_i32 argc, vbvar *argv), void *ctx)
{
    vb_axc *a = (vb_axc *)ax;
    if (!a || !a->rcw || a->ev) return 0;
    comobj *c = (comobj *)a->rcw;
    IID iid; const vb_comev *desc; ITypeInfo *ti;
    if (!ev_source(c, &iid, &desc, &ti)) return 0;
    IConnectionPointContainer *cpc = 0;
    IConnectionPoint *cp = 0;
    if (FAILED(IUnknown_QueryInterface(c->unk, &g_IID_IConnectionPointContainer, (void **)&cpc)) || !cpc) {
        if (ti) ITypeInfo_Release(ti);
        return 0;
    }
    HRESULT hr = IConnectionPointContainer_FindConnectionPoint(cpc, &iid, &cp);
    IConnectionPointContainer_Release(cpc);
    if (FAILED(hr) || !cp) { if (ti) ITypeInfo_Release(ti); return 0; }
    evsink *k = (evsink *)calloc(1, sizeof *k);
    if (!k) { IConnectionPoint_Release(cp); if (ti) ITypeInfo_Release(ti); return 0; }
    k->vtbl = &ev_vtbl; k->refs = 1; k->owner = c; k->iid = iid; k->desc = desc; k->ti = ti;
    k->cb = fn; k->ctx = ctx;
    if (FAILED(IConnectionPoint_Advise(cp, (IUnknown *)k, &k->cookie))) {
        IConnectionPoint_Release(cp); IDispatch_Release((IDispatch *)k); return 0;
    }
    k->cp = cp;
    a->ev = k;
    if (getenv("VBRT_TRACE")) fprintf(stderr, "ax: events of %s connected\n", a->rcw->cls->name);
    return 1;
}

/* the name of an event of an ActiveX control and of its parameters as its type library writes them, for the
   ObjectEvent of a VBControlExtender (EventInfo; VB6 oracle DEV-26X/objev): "Name\0p1\0p2\0\0" in out */
int vb_ax_evnames(void *ax, const char *lname, char *out, int cap)
{
    vb_axc *a = (vb_axc *)ax;
    if (!a || !a->ev || !a->ev->ti || !lname || cap < 4) return 0;
    ITypeInfo *ti = a->ev->ti;
    TYPEATTR *ta = 0;
    int ok = 0;
    if (FAILED(ITypeInfo_GetTypeAttr(ti, &ta)) || !ta) return 0;
    for (UINT f = 0; f < ta->cFuncs && !ok; f++) {
        FUNCDESC *fd = 0;
        if (FAILED(ITypeInfo_GetFuncDesc(ti, f, &fd)) || !fd) continue;
        BSTR nm[64]; UINT got = 0;
        if (SUCCEEDED(ITypeInfo_GetNames(ti, fd->memid, nm, 64, &got)) && got) {
            char n0[128];
            WideCharToMultiByte(CP_UTF8, 0, nm[0], -1, n0, sizeof n0, 0, 0);
            n0[sizeof n0 - 1] = 0;
            char lo[128];
            for (int i = 0; i < 128; i++) { lo[i] = (char)tolower((unsigned char)n0[i]); if (!n0[i]) break; }
            if (!strcmp(lo, lname)) {
                int pos = 0;
                for (UINT i = 0; i < got; i++) {
                    int room = cap - pos - 2;
                    int w = room > 0 ? WideCharToMultiByte(CP_UTF8, 0, nm[i], -1, out + pos, room, 0, 0) : 0;
                    if (w <= 0) break;
                    pos += w;                   /* (w counts its 0) */
                }
                out[pos] = 0;
                ok = 1;
            }
            for (UINT i = 0; i < got; i++) ole.SysFreeString(nm[i]);
        }
        ITypeInfo_ReleaseFuncDesc(ti, fd);
    }
    ITypeInfo_ReleaseTypeAttr(ti, ta);
    return ok;
}

/* ---------------------------------------------------------------- the focus of the ActiveX controls (15.4)
 * A control has its own window (in AtlAxWin under the widget of the form): Qt does not see the focus go into it
 * or the keys typed there. Two hooks of the thread: WM_SETFOCUS sent to a window of a control (a click, Tab,
 * SetFocus) tells the forms runtime (GotFocus / LostFocus, ActiveControl: VB6 oracle DEV-15/f_ocxfocus), and Tab /
 * Shift+Tab pressed in a control that does not take it itself (IOleInPlaceActiveObject::TranslateAccelerator, as
 * VB6's container asks) move the focus in the tab order of the form. */
static vb_axc **axs; static int naxs;
static HHOOK hk_call, hk_msg;
static const GUID g_IID_IOleInPlaceActiveObject = { 0x00000117, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IOleInPlaceObject = { 0x00000113, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };

static vb_axc *ax_of_hwnd(HWND h)
{
    for (int depth = 0; h && depth < 64; h = GetParent(h), depth++)
        for (int i = 0; i < naxs; i++) if (axs[i]->hwnd == h) return axs[i];
    return 0;
}
static LRESULT CALLBACK ax_callwnd(int code, WPARAM wp, LPARAM lp)
{
    if (code == HC_ACTION && naxs) {
        CWPSTRUCT *c = (CWPSTRUCT *)lp;
        if (c->message == WM_SETFOCUS) {
            vb_axc *a = ax_of_hwnd(c->hwnd);
            if (a && !a->focused) { a->focused = 1; if (a->fcb) a->fcb(a->fctx, 1); }
        } else if (c->message == WM_KILLFOCUS) {
            vb_axc *a = ax_of_hwnd(c->hwnd);
            if (a && ax_of_hwnd((HWND)c->wParam) != a) a->focused = 0;
        }
    }
    return CallNextHookEx(hk_call, code, wp, lp);
}
/* (Phase 62b) the objects of OLE containers that are UI active in place (IOleInPlaceFrame::SetActiveObject): a key in
   the window of one of them goes to its IOleInPlaceActiveObject::TranslateAccelerator first, as VB6's container does -
   an in-process server (the Calendar control in an OLE container: its arrows, VB6 oracle DEV-62b/axkeys "cal") */
static IOleInPlaceActiveObject *ole_aos[16]; static int nole_aos;
static void ax_hooks_on(void);
static void ax_ole_active(IOleInPlaceActiveObject *ao, int on)
{
    int i;
    for (i = 0; i < nole_aos && ole_aos[i] != ao; i++) ;
    if (on && i == nole_aos && nole_aos < 16) { IOleInPlaceActiveObject_AddRef(ao); ole_aos[nole_aos++] = ao; ax_hooks_on(); }
    if (!on && i < nole_aos) { IOleInPlaceActiveObject_Release(ao); ole_aos[i] = ole_aos[--nole_aos]; }
}
static int ax_ole_translate(MSG *m)
{
    for (int i = 0; i < nole_aos; i++) {
        HWND w = 0;
        if (FAILED(IOleInPlaceActiveObject_GetWindow(ole_aos[i], &w)) || !w) continue;
        if (m->hwnd == w || IsChild(w, m->hwnd)) return IOleInPlaceActiveObject_TranslateAccelerator(ole_aos[i], m) == S_OK;
    }
    return 0;
}
/* (Phase 62b) Alt+key: the mnemonic of an ActiveX control of the form (IOleControl::GetControlInfo, OnMnemonic), as
   VB6 (oracle DEV-62b/axkeys "mnem": a Forms 2.0 CommandButton's Accelerator clicks it, then it has the focus; a Label's
   gives the focus to the control after it in the Tab order) */
static int ax_mnemonic(MSG *m)
{
    static const GUID iid_ioc = { 0xB196B288, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };
    if (m->message != WM_SYSKEYDOWN || m->wParam == VK_MENU || !m->hwnd) return 0;
    HWND root = GetAncestor(m->hwnd, GA_ROOT);
    int ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0, shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    for (int i = 0; i < naxs; i++) {
        vb_axc *a = axs[i];
        if (!a->unk || !a->hwnd || GetAncestor(a->hwnd, GA_ROOT) != root || !IsWindowVisible(a->hwnd) || !IsWindowEnabled(a->hwnd)) continue;
        IOleControl *oc = 0;
        if (FAILED(IUnknown_QueryInterface(a->unk, &iid_ioc, (void **)&oc)) || !oc) continue;
        CONTROLINFO ci; memset(&ci, 0, sizeof ci); ci.cb = sizeof ci;
        int hit = 0;
        if (SUCCEEDED(IOleControl_GetControlInfo(oc, &ci)) && ci.hAccel && ci.cAccel) {
            ACCEL ac[32];
            int n = CopyAcceleratorTableW(ci.hAccel, ac, ci.cAccel < 32 ? ci.cAccel : 32);
            for (int k = 0; k < n && !hit; k++) {
                if (!(ac[k].fVirt & FALT)) continue;
                int key = (ac[k].fVirt & FVIRTKEY) ? ac[k].key : (int)(WORD)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)ac[k].key);
                hit = key == (int)m->wParam && ((ac[k].fVirt & FCONTROL) != 0) == ctrl && (!(ac[k].fVirt & FVIRTKEY) ||
                      ((ac[k].fVirt & FSHIFT) != 0) == shift);
            }
        }
        if (hit) {
            IOleObject *oo = 0; DWORD misc = 0;
            if (SUCCEEDED(IUnknown_QueryInterface(a->unk, &g_IID_IOleObject, (void **)&oo)) && oo) {
                if (FAILED(IOleObject_GetMiscStatus(oo, DVASPECT_CONTENT, &misc))) misc = 0;
                IOleObject_Release(oo);
            }
            if (misc & OLEMISC_ACTSLIKELABEL) { if (a->fcb) a->fcb(a->fctx, 5); }   /* the next control */
            else {
                IOleControl_OnMnemonic(oc, m);
                if (a->fcb && !(misc & (OLEMISC_NOUIACTIVATE | OLEMISC_INVISIBLEATRUNTIME))) a->fcb(a->fctx, 4);
            }
        }
        IOleControl_Release(oc);
        if (hit) return 1;
    }
    return 0;
}
static LRESULT CALLBACK ax_getmsg(int code, WPARAM wp, LPARAM lp)
{
    if (code == HC_ACTION && wp == PM_REMOVE && nole_aos) {
        MSG *m = (MSG *)lp;
        if (m->message >= WM_KEYFIRST && m->message <= WM_KEYLAST && ax_ole_translate(m)) m->message = WM_NULL;
    }
    if (code == HC_ACTION && wp == PM_REMOVE && naxs) {
        MSG *m = (MSG *)lp;
        if (m->message >= WM_KEYFIRST && m->message <= WM_KEYLAST) {
            vb_axc *a = ax_of_hwnd(m->hwnd);
            if (a && a->fcb) {
                /* as VB6's container: the control that has the focus translates the key first (MSCAL moves its date
                   there, and then the key is not a KeyDown of its window); Tab it does not take moves the focus */
                int own = 0;
                ax_tab_done = 0;
                IOleInPlaceActiveObject *ao = 0;
                if (a->unk && SUCCEEDED(IUnknown_QueryInterface(a->unk, &g_IID_IOleInPlaceActiveObject, (void **)&ao)) && ao) {
                    own = IOleInPlaceActiveObject_TranslateAccelerator(ao, m) == S_OK;
                    IOleInPlaceActiveObject_Release(ao);
                }
                int tab = m->wParam == (m->message == WM_CHAR ? '\t' : VK_TAB) && !(GetKeyState(VK_CONTROL) & 0x8000) &&
                          !(GetKeyState(VK_MENU) & 0x8000) && m->message != WM_SYSKEYDOWN && m->message != WM_SYSKEYUP;
                int enter = !own && m->message == WM_KEYDOWN && m->wParam == VK_RETURN && !(GetKeyState(VK_CONTROL) & 0x8000) &&
                            !(GetKeyState(VK_MENU) & 0x8000);
                if (enter) {                    /* Enter on a control that acts like a button (OLEMISC_ACTSLIKEBUTTON: the
                                                   MSForms CommandButton) clicks it, as VB6's container (DEV-62/x_fm20) */
                    static const GUID iid_ioc = { 0xB196B288, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };
                    IOleObject *oo = 0; DWORD misc = 0;
                    if (a->unk && SUCCEEDED(IUnknown_QueryInterface(a->unk, &g_IID_IOleObject, (void **)&oo)) && oo) {
                        if (FAILED(IOleObject_GetMiscStatus(oo, DVASPECT_CONTENT, &misc))) misc = 0;
                        IOleObject_Release(oo);
                    }
                    IOleControl *oc = 0;
                    if ((misc & OLEMISC_ACTSLIKEBUTTON) && SUCCEEDED(IUnknown_QueryInterface(a->unk, &iid_ioc, (void **)&oc)) && oc) {
                        IOleControl_OnMnemonic(oc, m);
                        IOleControl_Release(oc);
                        own = 1;
                    }
                }
                if (own || ax_tab_done) { m->message = WM_NULL; ax_tab_done = 0; }
                else if (tab) {
                    if (m->message == WM_KEYDOWN) a->fcb(a->fctx, (GetKeyState(VK_SHIFT) & 0x8000) ? 3 : 2);
                    m->message = WM_NULL;       /* (the form's: not the control's window) */
                }
            }
            if (m->message == WM_SYSKEYDOWN && ax_mnemonic(m)) m->message = WM_NULL;
            else if ((m->message == WM_SYSKEYDOWN || m->message == WM_SYSKEYUP) && m->wParam != VK_MENU && a) {
                /* (Phase 62b) Alt+key in a control that does not take it: the form's own mnemonics (a VB CommandButton's
                   &Go, VB6 oracle DEV-62b/axkeys "mnem" from a Forms 2.0 TextBox) - the message to the form's window,
                   where Qt has its shortcuts */
                HWND root = GetAncestor(m->hwnd, GA_ROOT);
                if (root) m->hwnd = root;
            }
        }
    }
    return CallNextHookEx(hk_msg, code, wp, lp);
}
static void ax_hooks_on(void)
{
    if (!hk_call) hk_call = SetWindowsHookExW(WH_CALLWNDPROC, ax_callwnd, 0, GetCurrentThreadId());
    if (!hk_msg) hk_msg = SetWindowsHookExW(WH_GETMESSAGE, ax_getmsg, 0, GetCurrentThreadId());
}

int vb_ax_focus_events(void *ax, void (*fn)(void *ctx, int what), void *ctx)
{
    vb_axc *a = (vb_axc *)ax;
    if (!a) return 0;
    a->fcb = fn; a->fctx = ctx;
    void *nt = realloc(axs, sizeof *axs * (size_t)(naxs + 1));
    if (!nt) return 0;
    axs = nt; axs[naxs++] = a;
    if (!hk_call) hk_call = SetWindowsHookExW(WH_CALLWNDPROC, ax_callwnd, 0, GetCurrentThreadId());
    if (!hk_msg) hk_msg = SetWindowsHookExW(WH_GETMESSAGE, ax_getmsg, 0, GetCurrentThreadId());
    return 1;
}
/* can it have the focus: seen at run time, not a label (OLEMISC_ACTSLIKELABEL) */
int vb_ax_focusable(void *ax)
{
    vb_axc *a = (vb_axc *)ax;
    IOleObject *oo = 0; DWORD misc = 0;
    if (!a || !a->unk || FAILED(IUnknown_QueryInterface(a->unk, &g_IID_IOleObject, (void **)&oo)) || !oo) return a != 0;
    if (FAILED(IOleObject_GetMiscStatus(oo, DVASPECT_CONTENT, &misc))) misc = 0;
    IOleObject_Release(oo);
    return !(misc & (OLEMISC_INVISIBLEATRUNTIME | OLEMISC_ACTSLIKELABEL | OLEMISC_NOUIACTIVATE));
}
/* the focus into the control (its own window), unless it is there */
void vb_ax_focus(void *ax)
{
    vb_axc *a = (vb_axc *)ax;
    if (!a || !a->hwnd) return;
    if (ax_of_hwnd(GetFocus()) == a) return;
    HWND w = 0;
    IOleInPlaceObject *ip = 0;
    if (a->unk && SUCCEEDED(IUnknown_QueryInterface(a->unk, &g_IID_IOleInPlaceObject, (void **)&ip)) && ip) {
        if (FAILED(IOleInPlaceObject_GetWindow(ip, &w))) w = 0;
        IOleInPlaceObject_Release(ip);
    }
    a->focused = 1;                             /* (no GotFocus of its own: the forms runtime moved it) */
    IOleObject *oo = 0; IUnknown *host = 0; IOleClientSite *site = 0;   /* UI-active, as VB6 makes it */
    if (a->unk && SUCCEEDED(IUnknown_QueryInterface(a->unk, &g_IID_IOleObject, (void **)&oo)) && oo) {
        if (SUCCEEDED(atl.AtlAxGetHost(a->hwnd, &host)) && host) {
            if (SUCCEEDED(IUnknown_QueryInterface(host, &g_IID_IOleClientSite, (void **)&site)) && site) {
                RECT r; GetClientRect(a->hwnd, &r);
                IOleObject_DoVerb(oo, OLEIVERB_UIACTIVATE, 0, site, 0, a->hwnd, &r);
                IOleClientSite_Release(site);
            }
            IUnknown_Release(host);
        }
        IOleObject_Release(oo);
    }
    if (ax_of_hwnd(GetFocus()) != a) SetFocus(w ? w : a->hwnd);
    if (getenv("VBRT_TRACE")) fprintf(stderr, "ax: focus into %p (own %p): now %p, %s\n", (void *)a->hwnd, (void *)w,
                                      (void *)GetFocus(), ax_of_hwnd(GetFocus()) == a ? "in" : "NOT in");
}
/* the focus out of the control it is in, to the window of the form (a control of Qt gets it next); 1: it was in one */
int vb_ax_release_focus(void *top)
{
    vb_axc *a = ax_of_hwnd(GetFocus());
    if (!a) return 0;
    a->focused = 0;
    SetFocus((HWND)top);
    return 1;
}

/* SendKeys while a control has the focus: the keys of Windows (SendInput, as VB6's SendKeys), so that the control
   gets them as from the keyboard (its TranslateAccelerator first: the hook above); mods 1 Shift, 2 Ctrl, 4 Alt */
int vb_ax_has_focus(void *ax) { return ax && naxs && ax_of_hwnd(GetFocus()) == (vb_axc *)ax; }
void vb_ax_sendkey(int vk, int ch, int mods)
{
    INPUT in[8]; int n = 0;
    if (!vk && ch) { SHORT k = VkKeyScanW((WCHAR)ch); if (k != -1) { vk = k & 0xFF; if (k & 0x100) mods |= 1; if (k & 0x200) mods |= 2; if (k & 0x400) mods |= 4; } }
    if (!vk) return;
    static const WORD mk[3] = { VK_SHIFT, VK_CONTROL, VK_MENU };
    memset(in, 0, sizeof in);
    for (int i = 0; i < 3; i++) if (mods & (1 << i)) { in[n].type = INPUT_KEYBOARD; in[n].ki.wVk = mk[i]; n++; }
    in[n].type = INPUT_KEYBOARD; in[n].ki.wVk = (WORD)vk; n++;
    in[n].type = INPUT_KEYBOARD; in[n].ki.wVk = (WORD)vk; in[n].ki.dwFlags = KEYEVENTF_KEYUP; n++;
    for (int i = 2; i >= 0; i--) if (mods & (1 << i)) { in[n].type = INPUT_KEYBOARD; in[n].ki.wVk = mk[i]; in[n].ki.dwFlags = KEYEVENTF_KEYUP; n++; }
    SendInput((UINT)n, in, sizeof(INPUT));
}

void vb_ax_destroy(void *ax)
{
    vb_axc *a = (vb_axc *)ax;
    if (!a) return;
    for (int i = 0; i < naxs; i++) if (axs[i] == a) { axs[i] = axs[--naxs]; break; }
    if (a->ev) {
        evsink *k = a->ev;
        a->ev = 0; k->owner = 0; k->cb = 0;
        if (k->cp) { IConnectionPoint_Unadvise(k->cp, k->cookie); IConnectionPoint_Release(k->cp); k->cp = 0; }
        IDispatch_Release((IDispatch *)k);
    }
    IOleObject *oo = 0;
    if (a->unk && SUCCEEDED(IUnknown_QueryInterface(a->unk, &g_IID_IOleObject, (void **)&oo)) && oo) {
        IOleObject_Close(oo, OLECLOSE_NOSAVE); IOleObject_Release(oo);
    }
    if (a->xsite) ax_xsite_free(a->hwnd);
    if (a->hwnd && IsWindow(a->hwnd)) DestroyWindow(a->hwnd);
    if (a->cont) IUnknown_Release(a->cont);
    if (a->rcw) vb_orelease(a->rcw);
    if (a->unk) IUnknown_Release(a->unk);
    free(a);
}

/* ---------------------------------------------------------------- the designer of the IDE on Windows (lbaxhost.exe)
 * What a control saves (IPersistPropertyBag::Save into a bag that writes "name", "typed value" as the compiler gives
 * them: the properties VB6 writes into the .frm, an object (StdFont) as "c{CLSID}" with its own properties after
 * it, "Name.Prop"), and its picture (OleDraw into a bitmap). */
typedef struct axwbag {
    const IPropertyBagVtbl *vtbl;
    LONG refs;
    void (*fn)(void *ctx, const char *name, const char *value);
    void *ctx;
    char prefix[160];
} axwbag;
static HRESULT STDMETHODCALLTYPE wbag_read(IPropertyBag *This, LPCOLESTR n, VARIANT *v, IErrorLog *l)
{ (void)This; (void)n; (void)v; (void)l; return E_INVALIDARG; }
static void wbag_emit(axwbag *k, const char *name, const char *tag, const char *body)
{
    size_t n = strlen(body) + 2;
    char *s = (char *)malloc(n);
    if (!s) return;
    snprintf(s, n, "%s%s", tag, body);
    k->fn(k->ctx, name, s);
    free(s);
}
static HRESULT ax_save_into(IUnknown *u, void (*fn)(void *, const char *, const char *), void *ctx, const char *prefix);
static HRESULT STDMETHODCALLTYPE wbag_write(IPropertyBag *This, LPCOLESTR wname, VARIANT *v)
{
    axwbag *k = (axwbag *)This;
    char name[128], full[300], num[64];
    if (!v || !wname || WideCharToMultiByte(CP_UTF8, 0, wname, -1, name, sizeof name, 0, 0) <= 0) return E_INVALIDARG;
    snprintf(full, sizeof full, "%s%s", k->prefix, name);
    VARTYPE t = (VARTYPE)(v->vt & ~VT_BYREF);
    if (t == VT_UNKNOWN || t == VT_DISPATCH) {  /* an object: its CLSID, then what it saves */
        IUnknown *u = (v->vt & VT_BYREF) ? *v->ppunkVal : v->punkVal;
        IPersist *pp = 0; CLSID cl; WCHAR g[64]; char gs[64];
        static const GUID iid_IPersist = { 0x0000010C, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
        if (!u || FAILED(IUnknown_QueryInterface(u, &iid_IPersist, (void **)&pp)) || !pp) return S_OK;
        HRESULT hr = IPersist_GetClassID(pp, &cl);
        IPersist_Release(pp);
        if (FAILED(hr)) return S_OK;
        StringFromGUID2_lb(&cl, g);
        WideCharToMultiByte(CP_UTF8, 0, g, -1, gs, sizeof gs, 0, 0);
        wbag_emit(k, full, "c", gs);
        char pre[300];
        snprintf(pre, sizeof pre, "%s.", full);
        ax_save_into(u, k->fn, k->ctx, pre);
        return S_OK;
    }
    if (t == VT_BSTR) {
        BSTR b = (v->vt & VT_BYREF) ? *v->pbstrVal : v->bstrVal;
        char *s = utf8_of_bstr(b);
        if (s) { wbag_emit(k, full, "s", s); free(s); }
        return S_OK;
    }
    if (t == (VT_ARRAY | VT_UI1)) {             /* bytes: the .frx (hex) */
        SAFEARRAY *sa = (v->vt & VT_BYREF) ? *v->pparray : v->parray;
        LONG lo = 0, hi = -1; void *d = 0;
        if (!sa || FAILED(ole.SafeArrayGetLBound(sa, 1, &lo)) || FAILED(ole.SafeArrayGetUBound(sa, 1, &hi))) return S_OK;
        size_t n = (size_t)(hi - lo + 1);
        char *s = (char *)malloc(2 * n + 9);
        if (!s) return E_OUTOFMEMORY;
        snprintf(s, 9, "%02x%02x%02x%02x", (unsigned)(n & 0xFF), (unsigned)((n >> 8) & 0xFF), (unsigned)((n >> 16) & 0xFF),
                 (unsigned)((n >> 24) & 0xFF));
        if (SUCCEEDED(ole.SafeArrayAccessData(sa, &d))) {
            for (size_t i = 0; i < n; i++) snprintf(s + 8 + 2 * i, 3, "%02x", ((unsigned char *)d)[i]);
            ole.SafeArrayUnaccessData(sa);
        } else s[8] = 0;
        wbag_emit(k, full, "b", s);
        free(s);
        return S_OK;
    }
    VARIANT c; ole.VariantInit(&c);
    if (t == VT_BOOL || t == VT_I1 || t == VT_I2 || t == VT_I4 || t == VT_UI1 || t == VT_UI2 || t == VT_UI4 || t == VT_INT ||
        t == VT_UINT || t == VT_ERROR) {
        if (SUCCEEDED(ole.VariantChangeType(&c, v, 0, VT_I4))) { snprintf(num, sizeof num, "%ld", (long)c.lVal); wbag_emit(k, full, "n", num); }
    } else if (SUCCEEDED(ole.VariantChangeType(&c, v, 0, VT_R8))) {
        snprintf(num, sizeof num, "%.15g", c.dblVal);
        wbag_emit(k, full, "n", num);
    }
    ole.VariantClear(&c);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE wbag_qi(IPropertyBag *This, REFIID riid, void **pv)
{
    if (IsEqualGUID(riid, &g_IID_IUnknown) || IsEqualGUID(riid, &g_IID_IPropertyBag)) { *pv = This; IPropertyBag_AddRef(This); return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE wbag_addref(IPropertyBag *This) { return (ULONG)InterlockedIncrement(&((axwbag *)This)->refs); }
static ULONG STDMETHODCALLTYPE wbag_release(IPropertyBag *This)
{
    LONG n = InterlockedDecrement(&((axwbag *)This)->refs);
    if (!n) free(This);
    return (ULONG)n;
}
static const IPropertyBagVtbl wbag_vtbl = { wbag_qi, wbag_addref, wbag_release, wbag_read, wbag_write };

static HRESULT ax_save_into(IUnknown *u, void (*fn)(void *, const char *, const char *), void *ctx, const char *prefix)
{
    IPersistPropertyBag *ppb = 0;
    if (FAILED(IUnknown_QueryInterface(u, &g_IID_IPersistPropertyBag, (void **)&ppb)) || !ppb) return E_NOINTERFACE;
    axwbag *k = (axwbag *)calloc(1, sizeof *k);
    HRESULT hr = E_OUTOFMEMORY;
    if (k) {
        k->vtbl = &wbag_vtbl; k->refs = 1; k->fn = fn; k->ctx = ctx;
        snprintf(k->prefix, sizeof k->prefix, "%s", prefix);
        hr = IPersistPropertyBag_Save(ppb, (IPropertyBag *)k, TRUE, TRUE);
        IPropertyBag_Release((IPropertyBag *)k);
    }
    IPersistPropertyBag_Release(ppb);
    return hr;
}

/* ole32 procedures loaded by name (the programs are not linked with ole32) */
static FARPROC ole32_proc(const char *name)
{
    HMODULE m = GetModuleHandleA("ole32.dll");
    if (!m) m = LoadLibraryA("ole32.dll");
    return m ? GetProcAddress(m, name) : 0;
}
/* "b<hex>" of n bytes with their length (4 bytes) first: an OleObjectBlob of the .frx */
static void ax_put_blob(void (*fn)(void *, const char *, const char *), void *ctx, const unsigned char *d, size_t n)
{
    static const char hx[] = "0123456789abcdef";
    char *hex = (char *)malloc(2 * (n + 4) + 2);
    if (!hex) return;
    unsigned char len4[4] = { (unsigned char)n, (unsigned char)(n >> 8), (unsigned char)(n >> 16), (unsigned char)(n >> 24) };
    char *q = hex;
    *q++ = 'b';
    for (int i = 0; i < 4; i++) { *q++ = hx[len4[i] >> 4]; *q++ = hx[len4[i] & 15]; }
    for (size_t i = 0; i < n; i++) { *q++ = hx[d[i] >> 4]; *q++ = hx[d[i] & 15]; }
    *q = 0;
    fn(ctx, "OleObjectBlob", hex);
    free(hex);
}
/* a control that saves itself in a storage only (IPersistStorage: the MSForms.Frame of FM20, a container): its docfile */
static HRESULT ax_save_storage(IUnknown *u, void (*fn)(void *, const char *, const char *), void *ctx)
{
    IPersistStorage *ps = 0;
    if (FAILED(IUnknown_QueryInterface(u, &g_IID_IPersistStorage_ax, (void **)&ps)) || !ps) return E_NOINTERFACE;
    HRESULT (WINAPI *cil)(HGLOBAL, BOOL, ILockBytes **) = 0;
    HRESULT (WINAPI *sdc)(ILockBytes *, DWORD, DWORD, IStorage **) = 0;
    HRESULT (WINAPI *ghl)(ILockBytes *, HGLOBAL *) = 0;
    FARPROC a = ole32_proc("CreateILockBytesOnHGlobal"), b = ole32_proc("StgCreateDocfileOnILockBytes"),
            c = ole32_proc("GetHGlobalFromILockBytes");
    memcpy(&cil, &a, sizeof a); memcpy(&sdc, &b, sizeof b); memcpy(&ghl, &c, sizeof c);
    ILockBytes *lb = 0; IStorage *stg = 0;
    HRESULT hr = cil && sdc && ghl ? cil(0, TRUE, &lb) : E_FAIL;
    if (SUCCEEDED(hr)) hr = sdc(lb, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &stg);
    if (SUCCEEDED(hr)) hr = IPersistStorage_Save(ps, stg, FALSE);
    if (SUCCEEDED(hr)) { IPersistStorage_SaveCompleted(ps, 0); hr = IStorage_Commit(stg, STGC_DEFAULT); }
    if (SUCCEEDED(hr)) {
        STATSTG ss; HGLOBAL g = 0;
        if (SUCCEEDED(ILockBytes_Stat(lb, &ss, STATFLAG_NONAME)) && SUCCEEDED(ghl(lb, &g)) && g) {
            const unsigned char *d = (const unsigned char *)GlobalLock(g);
            if (d) { ax_put_blob(fn, ctx, d, (size_t)ss.cbSize.QuadPart); GlobalUnlock(g); }
        } else hr = E_FAIL;
    }
    if (stg) IStorage_Release(stg);
    if (lb) ILockBytes_Release(lb);
    IPersistStorage_Release(ps);
    return hr;
}
/* what the control saves now (the .frm of the designer), name and typed value; a control without a property bag (only
   IPersistStreamInit / IPersistStream): its stream as VB6 keeps it in the .frx, "OleObjectBlob" "b<hex>" (the length
   in 4 bytes, then the stream: frx_body) - Phase 62; -1 when it saves neither way */
typedef struct { void (*fn)(void *, const char *, const char *); void *ctx; int n; } ax_save_count;
static void ax_save_counted(void *c, const char *name, const char *value)
{ ax_save_count *k = (ax_save_count *)c; k->n++; k->fn(k->ctx, name, value); }
int vb_ax_save(void *ax, void (*fn)(void *ctx, const char *name, const char *value), void *ctx)
{
    vb_axc *a = (vb_axc *)ax;
    if (!a || !a->unk) return -1;
    ax_save_count k = { fn, ctx, 0 };
    /* (a property bag that saves nothing - MSForms.Frame of FM20 - and a stream: the stream, as VB6 writes it) */
    if (SUCCEEDED(ax_save_into(a->unk, ax_save_counted, &k, "")) && k.n) return 0;
    IPersistStreamInit *psi = 0; IPersistStream *ps = 0; IStream *st = 0;
    HRESULT hr = E_NOINTERFACE;
    if (FAILED(ole.CreateStreamOnHGlobal(0, TRUE, &st)) || !st) return -1;
    if (SUCCEEDED(IUnknown_QueryInterface(a->unk, &g_IID_IPersistStreamInit, (void **)&psi)) && psi) {
        hr = IPersistStreamInit_Save(psi, st, TRUE); IPersistStreamInit_Release(psi);
    } else if (SUCCEEDED(IUnknown_QueryInterface(a->unk, &g_IID_IPersistStream, (void **)&ps)) && ps) {
        hr = IPersistStream_Save(ps, st, TRUE); IPersistStream_Release(ps);
    }
    if (SUCCEEDED(hr)) {
        HGLOBAL g = 0; STATSTG ss;
        HRESULT (WINAPI *ghfs)(LPSTREAM, HGLOBAL *) = 0;
        FARPROC fp = ole32_proc("GetHGlobalFromStream");
        memcpy(&ghfs, &fp, sizeof fp);
        if (ghfs && SUCCEEDED(IStream_Stat(st, &ss, STATFLAG_NONAME)) && SUCCEEDED(ghfs(st, &g)) && g) {
            const unsigned char *d = (const unsigned char *)GlobalLock(g);
            if (d) { ax_put_blob(fn, ctx, d, (size_t)ss.cbSize.QuadPart); GlobalUnlock(g); }
        } else hr = E_FAIL;
    }
    IStream_Release(st);
    if (FAILED(hr)) hr = ax_save_storage(a->unk, fn, ctx);
    return SUCCEEDED(hr) ? 0 : -1;
}

/* the property pages of the control (ISpecifyPropertyPages), in the frame of Windows (OleCreatePropertyFrame), as VB6's
   designer shows them for a control of another .ocx - Phase 62; 1 when it has pages */
int vb_ax_pages(void *ax, void *owner, const char *caption)
{
    static const GUID iid_spp = { 0xB196B28B, 0xBAB4, 0x101A, { 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07 } };
    vb_axc *a = (vb_axc *)ax;
    if (!a || !a->unk) return 0;
    ISpecifyPropertyPages *sp = 0;
    if (FAILED(IUnknown_QueryInterface(a->unk, &iid_spp, (void **)&sp)) || !sp) return 0;
    CAUUID pages = { 0, 0 };
    HRESULT hr = ISpecifyPropertyPages_GetPages(sp, &pages);
    ISpecifyPropertyPages_Release(sp);
    void (WINAPI *ctmf)(LPVOID) = 0;
    FARPROC fq = ole32_proc("CoTaskMemFree");
    memcpy(&ctmf, &fq, sizeof fq);
    if (FAILED(hr) || !pages.cElems) { if (pages.pElems && ctmf) ctmf(pages.pElems); return 0; }
    HMODULE m = LoadLibraryA("oleaut32.dll");
    typedef HRESULT (WINAPI *opf_fn)(HWND, UINT, UINT, LPCOLESTR, ULONG, LPUNKNOWN *, ULONG, LPCLSID, LCID, DWORD, LPVOID);
    opf_fn opf = 0;
    FARPROC fp = m ? GetProcAddress(m, "OleCreatePropertyFrame") : 0;
    memcpy(&opf, &fp, sizeof fp);
    WCHAR cap[256];
    MultiByteToWideChar(CP_UTF8, 0, caption ? caption : "", -1, cap, 256);
    if (opf) opf((HWND)owner, 0, 0, cap, 1, &a->unk, pages.cElems, pages.pElems, GetUserDefaultLCID(), 0, 0);
    if (ctmf) ctmf(pages.pElems);
    return opf != 0;
}

/* its picture into a device context (OleDraw), w x h pixels. A user control of VB6 draws the windows of its
   constituent controls (its CommandButtons) as black boxes there; they draw themselves (WM_PRINT) over them, the
   lowest first, as the designer of VB6 shows them (MR's keyboards, Discord 2026-12-17; VB6 oracle VB-TESTS/DEV-KBD) */
int vb_ax_draw(void *ax, void *hdc, int w, int h)
{
    vb_axc *a = (vb_axc *)ax;
    RECT r = { 0, 0, w, h };
    if (!a || !a->unk) return 0;
    if (!ole.OleDraw) return 0;
    if (FAILED(ole.OleDraw(a->unk, DVASPECT_CONTENT, (HDC)hdc, &r))) return 0;
    HWND ctl = a->hwnd ? GetWindow(a->hwnd, GW_CHILD) : 0;         /* (the control's own window, in AtlAxWin's) */
    for (HWND c = ctl ? GetWindow(GetWindow(ctl, GW_CHILD), GW_HWNDLAST) : 0; c; c = GetWindow(c, GW_HWNDPREV)) {
        if (!(GetWindowLongW(c, GWL_STYLE) & WS_VISIBLE)) continue;
        RECT rc;
        GetWindowRect(c, &rc);
        MapWindowPoints(HWND_DESKTOP, ctl, (POINT *)&rc, 2);
        POINT old;
        OffsetViewportOrgEx((HDC)hdc, rc.left, rc.top, &old);
        SendMessageW(c, WM_PRINT, (WPARAM)hdc, PRF_CLIENT | PRF_NONCLIENT | PRF_ERASEBKGND | PRF_CHILDREN);
        SetViewportOrgEx((HDC)hdc, old.x, old.y, 0);
    }
    return 1;
}
/* ---------------------------------------------------------------- the OLE container control (VB.OLE, 15.5)
 * Decision 28/11/2026: the basic scope. An object embedded or linked (OleCreateFromFile / OleCreate by its class /
 * OleCreateLinkToFile, OleLoad from the .frx or ReadFromFile), kept in a storage of its own (a docfile on an
 * ILockBytes in memory), its picture drawn on the form (OleDraw into a bitmap the forms runtime paints), its verbs
 * (DoVerb: the server edits it in its own window), SaveToFile / ReadFromFile (VB6's layout: a header of 32 bytes,
 * then the docfile), the events of its sink to the forms runtime (Updated). No in-place activation, no menus of
 * the server. */
static const GUID g_IID_IAdviseSink = { 0x0000010F, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IPersistStorage = { 0x0000010A, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IOleLink = { 0x0000011D, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IViewObject = { 0x0000010D, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_CLSID_NULL = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };

static struct {
    int state;
    HRESULT (WINAPI *OleCreate)(REFCLSID, REFIID, DWORD, LPFORMATETC, LPOLECLIENTSITE, LPSTORAGE, LPVOID *);
    HRESULT (WINAPI *OleCreateFromFile)(REFCLSID, LPCOLESTR, REFIID, DWORD, LPFORMATETC, LPOLECLIENTSITE, LPSTORAGE, LPVOID *);
    HRESULT (WINAPI *OleCreateLinkToFile)(LPCOLESTR, REFIID, DWORD, LPFORMATETC, LPOLECLIENTSITE, LPSTORAGE, LPVOID *);
    HRESULT (WINAPI *OleLoad)(LPSTORAGE, REFIID, LPOLECLIENTSITE, LPVOID *);
    HRESULT (WINAPI *OleSave)(LPPERSISTSTORAGE, LPSTORAGE, BOOL);
    HRESULT (WINAPI *OleSetContainedObject)(LPUNKNOWN, BOOL);
    BOOL (WINAPI *OleIsRunning)(LPOLEOBJECT);
    HRESULT (WINAPI *ProgIDFromCLSID)(REFCLSID, LPOLESTR *);
    void (WINAPI *CoTaskMemFree)(LPVOID);
    HRESULT (WINAPI *CreateILockBytesOnHGlobal)(HGLOBAL, BOOL, LPLOCKBYTES *);
    HRESULT (WINAPI *GetHGlobalFromILockBytes)(LPLOCKBYTES, HGLOBAL *);
    HRESULT (WINAPI *StgCreateDocfileOnILockBytes)(ILockBytes *, DWORD, DWORD, IStorage **);
    HRESULT (WINAPI *StgOpenStorageOnILockBytes)(ILockBytes *, IStorage *, DWORD, SNB, DWORD, IStorage **);
    /* Phase 62 */
    HRESULT (WINAPI *OleRun)(LPUNKNOWN);
    HRESULT (WINAPI *OleSetClipboard)(LPDATAOBJECT);
    HRESULT (WINAPI *OleGetClipboard)(LPDATAOBJECT *);
    HRESULT (WINAPI *OleQueryCreateFromData)(LPDATAOBJECT);
    HRESULT (WINAPI *OleQueryLinkFromData)(LPDATAOBJECT);
    HRESULT (WINAPI *OleCreateFromData)(LPDATAOBJECT, REFIID, DWORD, LPFORMATETC, LPOLECLIENTSITE, LPSTORAGE, LPVOID *);
    HRESULT (WINAPI *OleCreateLinkFromData)(LPDATAOBJECT, REFIID, DWORD, LPFORMATETC, LPOLECLIENTSITE, LPSTORAGE, LPVOID *);
    HRESULT (WINAPI *OleSetMenuDescriptor)(HOLEMENU, HWND, HWND, LPOLEINPLACEFRAME, LPOLEINPLACEACTIVEOBJECT);
    HRESULT (WINAPI *OleCreateDefaultHandler)(REFCLSID, LPUNKNOWN, REFIID, LPVOID *);
    /* Phase 62b */
    HRESULT (WINAPI *OleIsCurrentClipboard)(LPDATAOBJECT);
    HRESULT (WINAPI *OleFlushClipboard)(void);
    void (WINAPI *ReleaseStgMedium)(LPSTGMEDIUM);
} ol;

static int ol_load(void)
{
    if (ol.state) return ol.state > 0;
    ol.state = -1;
    if (!ole_load()) return 0;
    HMODULE m = LoadLibraryA("ole32.dll");
    if (!m) return 0;
#define GETO(f) do { FARPROC fp_ = GetProcAddress(m, #f); if (!fp_) return 0; memcpy(&ol.f, &fp_, sizeof fp_); } while (0)
    GETO(OleCreate); GETO(OleCreateFromFile); GETO(OleCreateLinkToFile); GETO(OleLoad); GETO(OleSave);
    GETO(OleSetContainedObject); GETO(OleIsRunning); GETO(ProgIDFromCLSID); GETO(CoTaskMemFree);
    GETO(CreateILockBytesOnHGlobal); GETO(GetHGlobalFromILockBytes); GETO(StgCreateDocfileOnILockBytes);
    GETO(StgOpenStorageOnILockBytes);
    GETO(OleRun); GETO(OleSetClipboard); GETO(OleGetClipboard); GETO(OleQueryCreateFromData); GETO(OleQueryLinkFromData);
    GETO(OleCreateFromData); GETO(OleCreateLinkFromData); GETO(OleSetMenuDescriptor); GETO(OleCreateDefaultHandler);
    GETO(OleIsCurrentClipboard); GETO(OleFlushClipboard); GETO(ReleaseStgMedium);
#undef GETO
    ol.state = 1;
    return 1;
}

typedef struct vb_ole {
    const IOleClientSiteVtbl *site;             /* IOleClientSite (first: the object) */
    const IAdviseSinkVtbl *sink;                /* IAdviseSink */
    LONG refs;
    IOleObject *obj;
    IStorage *stg;
    ILockBytes *lb;
    DWORD conn;
    int type;                                   /* OLEType: 0 linked, 1 embedded, 3 none */
    char *cls;
    struct { char *name; LONG verb; UINT flags; } *verbs; int nverbs;
    HWND hwnd;
    void (*cb)(void *ctx, int what, int code);  /* what 0: Updated(code); 1: draw it again; 2: in place (code 1) or
                                                   not (0) */
    void *ctx;
    /* Phase 62: in-place activation (the object's window inside the control, the server's menus in the form's) */
    const IOleInPlaceSiteVtbl *ips;             /* IOleInPlaceSite of the control */
    const IOleInPlaceFrameVtbl *frm;            /* IOleInPlaceFrame of the form */
    HWND ctlwnd, frame;                         /* the control's window, the form's (top-level) */
    int cx, cy, cw, ch;                         /* the control's place in the site's window, pixels */
    int clipw, cliph;                           /* the site window's client size */
    IOleInPlaceObject *ipo;                     /* while in place */
    IOleInPlaceActiveObject *ao;                /* while UI active (SetActiveObject) */
    int uiactive;
    HMENU oldmenu; int menuset;                 /* the form's menu before the server's shared one */
    int nonego;                                 /* NegotiateMenus False: the form keeps its own menus, the server's
                                                   are not shown (VB6 oracle DEV-62b/olemenu nonego, nonego0) */
    /* Phase 62b: the form's menus merged into the shared menu (VB6's NegotiatePosition; oracle DEV-62b/olemenu) */
    struct { int level, flags, group; WCHAR *text; } *ment; int nment;
    HMENU tpop[64]; int tent[64]; int ntpop;    /* the top menus put into the shared menu (0: a command item) */
    HMENU pops[256]; int pent[256]; int npops;  /* every popup of ours, its entry (WM_INITMENUPOPUP) */
    HMENU shared;                               /* the server's shared menu on the form now */
    int subclassed;
    IDataObject *xfer;                          /* (Phase 62b) what Copy put on the clipboard (ole_xfer) */
    int quiet;                                  /* inside our own calls: the object's notifications are not events */
    DWORD dconn;                                /* IDataObject::DAdvise */
    WCHAR app[128];                             /* HostName (SetHostNames' container app) */
} vb_ole;
#define OLE_OF_SINK(p) ((vb_ole *)((char *)(p) - offsetof(vb_ole, sink)))
#define OLE_OF_IPS(p) ((vb_ole *)((char *)(p) - offsetof(vb_ole, ips)))
#define OLE_OF_FRM(p) ((vb_ole *)((char *)(p) - offsetof(vb_ole, frm)))
static const GUID g_IID_IOleInPlaceUIWindow = { 0x00000115, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IOleInPlaceFrame = { 0x00000116, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IOleInPlaceSite = { 0x00000119, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IOleInPlaceObject2 = { 0x00000113, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID g_IID_IDataObject = { 0x0000010E, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };

static HRESULT STDMETHODCALLTYPE site_qi(IOleClientSite *This, REFIID riid, void **pv)
{
    vb_ole *o = (vb_ole *)This;
    if (IsEqualGUID(riid, &g_IID_IUnknown) || IsEqualGUID(riid, &g_IID_IOleClientSite)) *pv = &o->site;
    else if (IsEqualGUID(riid, &g_IID_IAdviseSink)) *pv = &o->sink;
    else if ((IsEqualGUID(riid, &g_IID_IOleInPlaceSite) || IsEqualGUID(riid, &g_IID_IOleWindow)) && o->ctlwnd) *pv = &o->ips;
    else { *pv = 0; return E_NOINTERFACE; }
    InterlockedIncrement(&o->refs);
    return S_OK;
}
static ULONG STDMETHODCALLTYPE site_addref(IOleClientSite *This) { return (ULONG)InterlockedIncrement(&((vb_ole *)This)->refs); }
static ULONG STDMETHODCALLTYPE site_release(IOleClientSite *This)
{
    vb_ole *o = (vb_ole *)This;
    LONG n = InterlockedDecrement(&o->refs);
    if (!n) free(o);
    return (ULONG)n;
}
static HRESULT ole_save_storage(vb_ole *o);
static HRESULT STDMETHODCALLTYPE site_saveobject(IOleClientSite *This) { return ole_save_storage((vb_ole *)This); }
static HRESULT STDMETHODCALLTYPE site_getmoniker(IOleClientSite *This, DWORD a, DWORD w, IMoniker **m)
{ (void)This; (void)a; (void)w; *m = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE site_getcontainer(IOleClientSite *This, IOleContainer **c) { (void)This; *c = 0; return E_NOINTERFACE; }
static HRESULT STDMETHODCALLTYPE site_showobject(IOleClientSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE site_onshowwindow(IOleClientSite *This, BOOL show)
{
    vb_ole *o = (vb_ole *)This;
    if (o->cb) o->cb(o->ctx, 3, show ? 1 : 0);  /* VB6 hatches the object while the server shows it in its own window */
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE site_layout(IOleClientSite *This) { (void)This; return E_NOTIMPL; }
static const IOleClientSiteVtbl site_vtbl = { site_qi, site_addref, site_release, site_saveobject, site_getmoniker,
                                              site_getcontainer, site_showobject, site_onshowwindow, site_layout };

static HRESULT STDMETHODCALLTYPE sink_qi(IAdviseSink *This, REFIID riid, void **pv)
{ return site_qi((IOleClientSite *)OLE_OF_SINK(This), riid, pv); }
static ULONG STDMETHODCALLTYPE sink_addref(IAdviseSink *This) { return site_addref((IOleClientSite *)OLE_OF_SINK(This)); }
static ULONG STDMETHODCALLTYPE sink_release(IAdviseSink *This) { return site_release((IOleClientSite *)OLE_OF_SINK(This)); }
/* (Phase 62, VB6 oracle DEV-62/ole62: what the object says while the program's own call runs - CreateEmbed, Close,
   Delete, Update, Action - is no Updated event; what it says by itself after - the server running, the user saving
   or closing its window - is one) */
static void STDMETHODCALLTYPE sink_ondatachange(IAdviseSink *This, FORMATETC *f, STGMEDIUM *m)
{
    vb_ole *o = OLE_OF_SINK(This);
    (void)f; (void)m;
    if (o->cb && !o->quiet) o->cb(o->ctx, 0, 0);   /* vbOLEChanged */
}
static void STDMETHODCALLTYPE sink_onviewchange(IAdviseSink *This, DWORD a, LONG i)
{
    vb_ole *o = OLE_OF_SINK(This);
    (void)a; (void)i;
    if (o->cb) { o->cb(o->ctx, 1, 0); if (!o->quiet) o->cb(o->ctx, 0, 0); }   /* vbOLEChanged */
}
static void STDMETHODCALLTYPE sink_onrename(IAdviseSink *This, IMoniker *m)
{ vb_ole *o = OLE_OF_SINK(This); (void)m; if (o->cb && !o->quiet) o->cb(o->ctx, 0, 3); }   /* vbOLERenamed */
static void STDMETHODCALLTYPE sink_onsave(IAdviseSink *This)
{ vb_ole *o = OLE_OF_SINK(This); if (o->cb && !o->quiet) o->cb(o->ctx, 0, 1); }   /* vbOLESaved */
static void STDMETHODCALLTYPE sink_onclose(IAdviseSink *This)
{ vb_ole *o = OLE_OF_SINK(This); if (o->cb) { o->cb(o->ctx, 1, 0); if (!o->quiet) o->cb(o->ctx, 0, 2); } }   /* vbOLEClosed */
static const IAdviseSinkVtbl sink_vtbl = { sink_qi, sink_addref, sink_release, sink_ondatachange, sink_onviewchange,
                                           sink_onrename, sink_onsave, sink_onclose };

/* ---- Phase 62: in-place activation. The control's window is the site's (IOleInPlaceSite: the object's window goes
   inside it, at 0,0 and the control's size); the form's top-level window is the frame (IOleInPlaceFrame): the server's
   shared menu is put on it (SetMenu + OleSetMenuDescriptor, which sends the server's commands to the server), as
   VB6 shows Word's menus in a form that has none (VB6 oracle DEV-62/ole62 "show"); no room for the server's toolbars
   (INPLACE_E_NOTOOLSPACE: VB6 gives none, its shot). A form with menus of its own keeps them (NegotiateMenus: see
   ole.inc). Win7's WordPad and Paint have no in-place activation: they open in their own window, in VB6 too. */
static HRESULT STDMETHODCALLTYPE ips_qi(IOleInPlaceSite *This, REFIID riid, void **pv)
{ return site_qi((IOleClientSite *)OLE_OF_IPS(This), riid, pv); }
static ULONG STDMETHODCALLTYPE ips_addref(IOleInPlaceSite *This) { return site_addref((IOleClientSite *)OLE_OF_IPS(This)); }
static ULONG STDMETHODCALLTYPE ips_release(IOleInPlaceSite *This) { return site_release((IOleClientSite *)OLE_OF_IPS(This)); }
static HRESULT STDMETHODCALLTYPE ips_getwindow(IOleInPlaceSite *This, HWND *h)
{ vb_ole *o = OLE_OF_IPS(This); *h = o->ctlwnd; return o->ctlwnd ? S_OK : E_FAIL; }
static HRESULT STDMETHODCALLTYPE ips_csh(IOleInPlaceSite *This, BOOL b) { (void)This; (void)b; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE ips_caninplace(IOleInPlaceSite *This)
{ vb_ole *o = OLE_OF_IPS(This); return o->ctlwnd && o->frame ? S_OK : S_FALSE; }
static HRESULT STDMETHODCALLTYPE ips_oninplace(IOleInPlaceSite *This)
{
    vb_ole *o = OLE_OF_IPS(This);
    if (!o->ipo && o->obj) IOleObject_QueryInterface(o->obj, &g_IID_IOleInPlaceObject2, (void **)&o->ipo);
    if (o->cb) o->cb(o->ctx, 2, 1);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ips_onuiactivate(IOleInPlaceSite *This) { OLE_OF_IPS(This)->uiactive = 1; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_getcontext(IOleInPlaceSite *This, IOleInPlaceFrame **f, IOleInPlaceUIWindow **d,
                                                LPRECT pos, LPRECT clip, LPOLEINPLACEFRAMEINFO fi)
{
    vb_ole *o = OLE_OF_IPS(This);
    *f = (IOleInPlaceFrame *)&o->frm;
    site_addref((IOleClientSite *)o);
    *d = 0;                                     /* (no document window: the form is the frame) */
    RECT r = { o->cx, o->cy, o->cx + o->cw, o->cy + o->ch }, c = { 0, 0, o->clipw, o->cliph };
    if (o->ctlwnd && (!o->clipw || !o->cliph)) GetClientRect(o->ctlwnd, &c);
    *pos = r; *clip = c;                        /* (the clip: the whole window, where Word draws its ruler and hatching) */
    if (fi) { fi->fMDIApp = FALSE; fi->hwndFrame = o->frame; fi->haccel = 0; fi->cAccelEntries = 0; }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ips_scroll(IOleInPlaceSite *This, SIZE s) { (void)This; (void)s; return E_NOTIMPL; }
/* ---- Phase 62b: the form's menus in the shared menu (VB6 oracle DEV-62b/olemenu with Word 2000: the top menus of
   NegotiatePosition 1 Left go into the container's File group, 2 Middle into its Container group - after the server's
   Edit -, 3 Right into its Window group - before the server's Help -, 0 None and hidden ones are left out; a command
   of the form's menus while merged is its Click; the opening of one of its menus is the Click of that menu, after the
   messages already queued; NegotiateMenus False: no menus of the server). Our popups are kept here; the form's frame
   window is subclassed while the shared menu is on it (WM_COMMAND, WM_INITMENUPOPUP of ours). */
#define OLE_MENU_BASE 0x6200
static void ole_menus_destroy(vb_ole *o)
{
    for (int k = 0; k < o->ntpop; k++) if (o->tpop[k] && IsMenu(o->tpop[k])) DestroyMenu(o->tpop[k]);   /* (and its submenus) */
    o->ntpop = 0; o->npops = 0;
}
static void ole_menus_free(vb_ole *o)
{
    ole_menus_destroy(o);
    for (int i = 0; i < o->nment; i++) free(o->ment[i].text);
    free(o->ment); o->ment = 0; o->nment = 0;
}
static UINT ole_mstate(vb_ole *o, int i)
{
    UINT f = 0;
    if (o->ment[i].flags & 1) f |= MF_CHECKED;
    if (o->ment[i].flags & 2) f |= MF_GRAYED | MF_DISABLED;   /* (VB6's merged menu: state 3) */
    return f;
}
/* the items of entry i (a popup of ours) appended to pop */
static void ole_mfill(vb_ole *o, HMENU pop, int i)
{
    int lv = o->ment[i].level;
    for (int j = i + 1; j < o->nment && o->ment[j].level > lv; j++) {
        if (o->ment[j].level != lv + 1 || (o->ment[j].flags & 16)) continue;   /* (deeper: in its own popup; hidden) */
        if (o->ment[j].flags & 4) { AppendMenuW(pop, MF_SEPARATOR, 0, 0); continue; }
        if (o->ment[j].flags & 8) {
            HMENU sub = CreatePopupMenu();
            if (!sub) continue;
            if (o->npops < 256) { o->pops[o->npops] = sub; o->pent[o->npops++] = j; }
            ole_mfill(o, sub, j);
            AppendMenuW(pop, MF_POPUP | MF_STRING | ole_mstate(o, j), (UINT_PTR)sub, o->ment[j].text);
        } else AppendMenuW(pop, MF_STRING | ole_mstate(o, j), OLE_MENU_BASE + j, o->ment[j].text);
    }
}
static int ole_mpos(HMENU m, HMENU pop, UINT id)   /* the position of our top item in the shared menu */
{
    int n = GetMenuItemCount(m);
    for (int i = 0; i < n; i++) {
        HMENU s = GetSubMenu(m, i);
        if (pop ? s == pop : (!s && GetMenuItemID(m, i) == id)) return i;
    }
    return -1;
}
static LRESULT CALLBACK ole_frame_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    static UINT popmsg;
    if (!popmsg) popmsg = RegisterWindowMessageW(L"LbOleMenuPopup");
    WNDPROC old = (WNDPROC)GetPropW(h, L"LbOleMenuOld");
    vb_ole *o = (vb_ole *)GetPropW(h, L"LbOleMenu");
    if (o && o->cb) {
        if (msg == WM_COMMAND && HIWORD(wp) == 0 && LOWORD(wp) >= OLE_MENU_BASE && LOWORD(wp) < OLE_MENU_BASE + o->nment) {
            o->cb(o->ctx, 5, LOWORD(wp) - OLE_MENU_BASE);
            return 0;
        }
        if (msg == WM_INITMENUPOPUP) {
            for (int k = 0; k < o->npops; k++)
                if (o->pops[k] == (HMENU)wp) { PostMessageW(h, popmsg, (WPARAM)o->pent[k], 0); break; }
        }
        if (msg == popmsg && msg) { o->cb(o->ctx, 6, (int)wp); return 0; }
    }
    return old ? CallWindowProcW(old, h, msg, wp, lp) : DefWindowProcW(h, msg, wp, lp);
}
static void ole_subclass(vb_ole *o)
{
    if (!o->frame || o->subclassed) return;
    if (!GetPropW(o->frame, L"LbOleMenuOld")) {
        LONG_PTR old = GetWindowLongPtrW(o->frame, GWLP_WNDPROC);
        SetPropW(o->frame, L"LbOleMenuOld", (HANDLE)old);
        SetWindowLongPtrW(o->frame, GWLP_WNDPROC, (LONG_PTR)ole_frame_proc);
    }
    SetPropW(o->frame, L"LbOleMenu", (HANDLE)o);
    o->subclassed = 1;
}
static void ole_unsubclass(vb_ole *o)
{
    if (!o->subclassed) return;
    o->subclassed = 0;
    if (!o->frame || !IsWindow(o->frame)) return;
    if (GetPropW(o->frame, L"LbOleMenu") == (HANDLE)o) RemovePropW(o->frame, L"LbOleMenu");
    /* (back to the window's own procedure when ours is still the first; else ours stays, passing everything on) */
    if (GetWindowLongPtrW(o->frame, GWLP_WNDPROC) == (LONG_PTR)ole_frame_proc) {
        LONG_PTR old = (LONG_PTR)GetPropW(o->frame, L"LbOleMenuOld");
        if (old) SetWindowLongPtrW(o->frame, GWLP_WNDPROC, old);
        RemovePropW(o->frame, L"LbOleMenuOld");
    }
}
static void ole_menu_off(vb_ole *o)
{
    if (!o->menuset) return;
    o->menuset = 0;
    if (o->frame && IsWindow(o->frame)) {
        SetMenu(o->frame, o->oldmenu);
        ol.OleSetMenuDescriptor(0, o->frame, 0, 0, 0);
        DrawMenuBar(o->frame);
    }
    ole_unsubclass(o);
    o->oldmenu = 0; o->shared = 0;
    if (o->cb) o->cb(o->ctx, 4, 0);             /* the form's own menu bar again */
}
static HRESULT STDMETHODCALLTYPE ips_onuideactivate(IOleInPlaceSite *This, BOOL undoable)
{
    vb_ole *o = OLE_OF_IPS(This);
    (void)undoable;
    o->uiactive = 0;
    ole_menu_off(o);
    if (o->ao) { ax_ole_active(o->ao, 0); IOleInPlaceActiveObject_Release(o->ao); o->ao = 0; }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ips_oninplacedeactivate(IOleInPlaceSite *This)
{
    vb_ole *o = OLE_OF_IPS(This);
    if (o->ipo) { IOleInPlaceObject_Release(o->ipo); o->ipo = 0; }
    if (o->cb) { o->cb(o->ctx, 2, 0); o->cb(o->ctx, 1, 0); }   /* its picture again */
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ips_discardundo(IOleInPlaceSite *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_deactivateandundo(IOleInPlaceSite *This)
{ vb_ole *o = OLE_OF_IPS(This); if (o->ipo) IOleInPlaceObject_UIDeactivate(o->ipo); return S_OK; }
static HRESULT STDMETHODCALLTYPE ips_onposrectchange(IOleInPlaceSite *This, LPCRECT r)
{
    vb_ole *o = OLE_OF_IPS(This);
    RECT clip = { 0, 0, o->clipw, o->cliph };
    if (o->ipo && r) IOleInPlaceObject_SetObjectRects(o->ipo, r, &clip);
    return S_OK;
}
static const IOleInPlaceSiteVtbl ips_vtbl = { ips_qi, ips_addref, ips_release, ips_getwindow, ips_csh, ips_caninplace,
    ips_oninplace, ips_onuiactivate, ips_getcontext, ips_scroll, ips_onuideactivate, ips_oninplacedeactivate,
    ips_discardundo, ips_deactivateandundo, ips_onposrectchange };

static HRESULT STDMETHODCALLTYPE frm_qi(IOleInPlaceFrame *This, REFIID riid, void **pv)
{
    vb_ole *o = OLE_OF_FRM(This);
    if (IsEqualGUID(riid, &g_IID_IUnknown) || IsEqualGUID(riid, &g_IID_IOleWindow) ||
        IsEqualGUID(riid, &g_IID_IOleInPlaceUIWindow) || IsEqualGUID(riid, &g_IID_IOleInPlaceFrame)) {
        *pv = &o->frm;
        site_addref((IOleClientSite *)o);
        return S_OK;
    }
    *pv = 0;
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE frm_addref(IOleInPlaceFrame *This) { return site_addref((IOleClientSite *)OLE_OF_FRM(This)); }
static ULONG STDMETHODCALLTYPE frm_release(IOleInPlaceFrame *This) { return site_release((IOleClientSite *)OLE_OF_FRM(This)); }
static HRESULT STDMETHODCALLTYPE frm_getwindow(IOleInPlaceFrame *This, HWND *h)
{ vb_ole *o = OLE_OF_FRM(This); *h = o->frame; return o->frame ? S_OK : E_FAIL; }
static HRESULT STDMETHODCALLTYPE frm_csh(IOleInPlaceFrame *This, BOOL b) { (void)This; (void)b; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE frm_getborder(IOleInPlaceFrame *This, LPRECT r)
{ (void)This; (void)r; return INPLACE_E_NOTOOLSPACE; }   /* (no toolbars of the server: VB6's form shows none) */
static HRESULT STDMETHODCALLTYPE frm_requestborder(IOleInPlaceFrame *This, LPCBORDERWIDTHS b)
{
    (void)This;
    if (!b || (!b->left && !b->top && !b->right && !b->bottom)) return S_OK;
    return INPLACE_E_NOTOOLSPACE;
}
static HRESULT STDMETHODCALLTYPE frm_setborder(IOleInPlaceFrame *This, LPCBORDERWIDTHS b)
{ return frm_requestborder(This, b); }
static HRESULT STDMETHODCALLTYPE frm_setactive(IOleInPlaceFrame *This, IOleInPlaceActiveObject *a, LPCOLESTR name)
{
    vb_ole *o = OLE_OF_FRM(This);
    (void)name;
    if (a) IOleInPlaceActiveObject_AddRef(a);
    if (o->ao) { ax_ole_active(o->ao, 0); IOleInPlaceActiveObject_Release(o->ao); }
    o->ao = a;
    if (a) ax_ole_active(a, 1);                 /* (its keys: ax_getmsg) */
    return S_OK;
}
/* the container's groups: File (width 0) the top menus of NegotiatePosition 1, Container (2) those of 2, Window (4)
   those of 3, in the order of the form; the server puts its Edit, Object and Help groups between them */
static HRESULT STDMETHODCALLTYPE frm_insertmenus(IOleInPlaceFrame *This, HMENU m, LPOLEMENUGROUPWIDTHS w)
{
    vb_ole *o = OLE_OF_FRM(This);
    w->width[0] = w->width[2] = w->width[4] = 0;
    if (o->nonego || !m) return S_OK;
    ole_menus_destroy(o);
    for (int g = 1; g <= 3; g++)
        for (int i = 0; i < o->nment; i++) {
            if (o->ment[i].level || o->ment[i].group != g || (o->ment[i].flags & (16 | 4)) || o->ntpop >= 64) continue;
            HMENU pop = 0;
            if (o->ment[i].flags & 8) {
                pop = CreatePopupMenu();
                if (!pop) continue;
                if (o->npops < 256) { o->pops[o->npops] = pop; o->pent[o->npops++] = i; }
                ole_mfill(o, pop, i);
                AppendMenuW(m, MF_POPUP | MF_STRING | ole_mstate(o, i), (UINT_PTR)pop, o->ment[i].text);
            } else AppendMenuW(m, MF_STRING | ole_mstate(o, i), OLE_MENU_BASE + i, o->ment[i].text);
            o->tpop[o->ntpop] = pop; o->tent[o->ntpop++] = i;
            w->width[(g - 1) * 2]++;
        }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE frm_setmenu(IOleInPlaceFrame *This, HMENU m, HOLEMENU om, HWND act)
{
    vb_ole *o = OLE_OF_FRM(This);
    if (!o->frame) return E_FAIL;
    if (!m) { ole_menu_off(o); return S_OK; }
    if (o->nonego) return S_OK;                 /* NegotiateMenus False: the form keeps its own menus */
    if (!o->menuset) {
        o->oldmenu = GetMenu(o->frame); o->menuset = 1;
        if (o->cb) o->cb(o->ctx, 4, 1);         /* (the form's own menu bar goes while the shared one is there) */
        ole_subclass(o);                        /* (before OLE's dispatcher, which goes in by OleSetMenuDescriptor) */
    }
    o->shared = m;
    SetMenu(o->frame, m);
    ol.OleSetMenuDescriptor(om, o->frame, act, 0, 0);
    DrawMenuBar(o->frame);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE frm_removemenus(IOleInPlaceFrame *This, HMENU m)
{
    vb_ole *o = OLE_OF_FRM(This);
    for (int k = 0; m && k < o->ntpop; k++) {   /* (RemoveMenu: our popups are not destroyed with the shared menu) */
        int pos = ole_mpos(m, o->tpop[k], OLE_MENU_BASE + o->tent[k]);
        if (pos >= 0) RemoveMenu(m, (UINT)pos, MF_BYPOSITION);
    }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE frm_statustext(IOleInPlaceFrame *This, LPCOLESTR t) { (void)This; (void)t; return S_OK; }
static HRESULT STDMETHODCALLTYPE frm_modeless(IOleInPlaceFrame *This, BOOL b) { (void)This; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE frm_translate(IOleInPlaceFrame *This, LPMSG m, WORD id) { (void)This; (void)m; (void)id; return S_FALSE; }
static const IOleInPlaceFrameVtbl frm_vtbl = { frm_qi, frm_addref, frm_release, frm_getwindow, frm_csh, frm_getborder,
    frm_requestborder, frm_setborder, frm_setactive, frm_insertmenus, frm_setmenu, frm_removemenus, frm_statustext,
    frm_modeless, frm_translate };

void *vb_ole_new(void *hwnd, void (*cb)(void *ctx, int what, int code), void *ctx)
{
    if (!ol_load()) return 0;
    vb_ole *o = (vb_ole *)calloc(1, sizeof *o);
    if (!o) return 0;
    o->site = &site_vtbl; o->sink = &sink_vtbl; o->refs = 1; o->type = 3;
    o->ips = &ips_vtbl; o->frm = &frm_vtbl;
    o->hwnd = (HWND)hwnd; o->cb = cb; o->ctx = ctx;
    return o;
}

static void ole_verbs_free(vb_ole *o)
{
    for (int i = 0; i < o->nverbs; i++) free(o->verbs[i].name);
    free(o->verbs); o->verbs = 0; o->nverbs = 0;
}

static void ole_deactivate(vb_ole *o)
{
    if (o->ipo) {
        IOleInPlaceObject *ip = o->ipo;
        IOleInPlaceObject_AddRef(ip);
        IOleInPlaceObject_UIDeactivate(ip);
        IOleInPlaceObject_InPlaceDeactivate(ip);
        IOleInPlaceObject_Release(ip);
    }
    ole_menu_off(o);
    if (o->ao) { ax_ole_active(o->ao, 0); IOleInPlaceActiveObject_Release(o->ao); o->ao = 0; }
    if (o->ipo) { IOleInPlaceObject_Release(o->ipo); o->ipo = 0; }
    o->uiactive = 0;
}

/* the clipboard holds this object's data (Copy): 1 (VB6's PasteOK is False then, oracle DEV-62b/oledlg pasteok2) */
static int ole_on_clipboard(vb_ole *o)
{
    return o->xfer && ol.OleIsCurrentClipboard(o->xfer) == S_OK;
}
static void ole_release(vb_ole *o)
{
    o->quiet++;
    if (o->obj) ole_deactivate(o);
    if (ole_on_clipboard(o)) ol.OleFlushClipboard();   /* (the data stays on the clipboard: Paste after Delete) */
    if (o->xfer) { IDataObject_Release(o->xfer); o->xfer = 0; }
    if (o->obj) {
        if (o->conn) IOleObject_Unadvise(o->obj, o->conn);
        if (o->dconn) {
            IDataObject *d = 0;
            if (SUCCEEDED(IOleObject_QueryInterface(o->obj, &g_IID_IDataObject, (void **)&d)) && d) {
                IDataObject_DUnadvise(d, o->dconn);
                IDataObject_Release(d);
            }
        }
        IOleObject_Close(o->obj, OLECLOSE_NOSAVE);
        IOleObject_SetClientSite(o->obj, 0);
        IOleObject_Release(o->obj);
    }
    o->obj = 0; o->conn = 0; o->dconn = 0;
    if (o->stg) IStorage_Release(o->stg);
    if (o->lb) ILockBytes_Release(o->lb);
    o->stg = 0; o->lb = 0;
    free(o->cls); o->cls = 0;
    ole_verbs_free(o);
    o->type = 3;
    o->quiet--;
}

void vb_ole_free(void *p)
{
    vb_ole *o = (vb_ole *)p;
    if (!o) return;
    ole_release(o);
    o->cb = 0;
    ole_menu_off(o);
    ole_menus_free(o);
    site_release((IOleClientSite *)o);
}

static HRESULT ole_new_storage(vb_ole *o)
{
    HRESULT hr = ol.CreateILockBytesOnHGlobal(0, TRUE, &o->lb);
    if (SUCCEEDED(hr)) hr = ol.StgCreateDocfileOnILockBytes(o->lb, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &o->stg);
    return hr;
}

/* the object is there: its class, its verbs, our sink */
static void ole_attach(vb_ole *o)
{
    ol.OleSetContainedObject((IUnknown *)o->obj, TRUE);
    /* (VB6 gives empty names unless HostName is set - WordPad's title "WordPad Document in ", Word's "Document in
       Unnamed", Clip Gallery's "Microsoft Clip Gallery 5.0 - ()": VB6 oracle DEV-62/ole62 shots) */
    IOleObject_SetHostNames(o->obj, o->app, L"");
    IOleObject_Advise(o->obj, (IAdviseSink *)&o->sink, &o->conn);
    {
        IDataObject *d = 0;
        if (SUCCEEDED(IOleObject_QueryInterface(o->obj, &g_IID_IDataObject, (void **)&d)) && d) {
            FORMATETC fe = { CF_METAFILEPICT, 0, DVASPECT_CONTENT, -1, TYMED_MFPICT };   /* (its picture changes) */
            if (FAILED(IDataObject_DAdvise(d, &fe, ADVF_NODATA, (IAdviseSink *)&o->sink, &o->dconn))) o->dconn = 0;
            IDataObject_Release(d);
        }
    }
    IViewObject *vo = 0;
    if (SUCCEEDED(IOleObject_QueryInterface(o->obj, &g_IID_IViewObject, (void **)&vo)) && vo) {
        IViewObject_SetAdvise(vo, DVASPECT_CONTENT, 0, (IAdviseSink *)&o->sink);
        IViewObject_Release(vo);
    }
    IUnknown *lk = 0;
    o->type = SUCCEEDED(IOleObject_QueryInterface(o->obj, &g_IID_IOleLink, (void **)&lk)) && lk ? 0 : 1;
    if (lk) IUnknown_Release(lk);
    CLSID cl; LPOLESTR pid = 0;
    free(o->cls); o->cls = 0;
    if (SUCCEEDED(IOleObject_GetUserClassID(o->obj, &cl)) && SUCCEEDED(ol.ProgIDFromCLSID(&cl, &pid)) && pid) {
        int n = WideCharToMultiByte(CP_UTF8, 0, pid, -1, 0, 0, 0, 0);
        o->cls = (char *)malloc((size_t)n);
        if (o->cls) WideCharToMultiByte(CP_UTF8, 0, pid, -1, o->cls, n, 0, 0);
        ol.CoTaskMemFree(pid);
    }
    ole_verbs_free(o);                          /* ObjectVerbs: the default one, then those of the menu */
    IEnumOLEVERB *ev = 0;
    if (SUCCEEDED(IOleObject_EnumVerbs(o->obj, &ev)) && ev) {
        OLEVERB v; ULONG got = 0;
        while (IEnumOLEVERB_Next(ev, 1, &v, &got) == S_OK && got) {
            if (v.lVerb >= 0 && v.lpszVerbName) {
                int n = WideCharToMultiByte(CP_UTF8, 0, v.lpszVerbName, -1, 0, 0, 0, 0);
                char *s = (char *)malloc((size_t)n);
                if (s) WideCharToMultiByte(CP_UTF8, 0, v.lpszVerbName, -1, s, n, 0, 0);
                void *nv = realloc(o->verbs, sizeof *o->verbs * (size_t)(o->nverbs + 2));
                if (s && nv) {
                    o->verbs = nv;
                    if (!o->nverbs) {           /* (0) the default verb, its name again */
                        o->verbs[0].name = strdup(s); o->verbs[0].verb = 0; o->verbs[0].flags = v.fuFlags; o->nverbs = 1;
                    }
                    o->verbs[o->nverbs].name = s; o->verbs[o->nverbs].verb = v.lVerb; o->verbs[o->nverbs].flags = v.fuFlags;
                    o->nverbs++;
                } else free(s);
            }
            if (v.lpszVerbName) ol.CoTaskMemFree(v.lpszVerbName);
        }
        IEnumOLEVERB_Release(ev);
    }
}

/* VB6's errors of the OLE control: 31023 an unknown class, 31032 a system error (its HRESULT) */
static int ole_error(HRESULT hr, int unknown_class)
{
    if (unknown_class) return 31023;
    return 31032;
}

static int ole_create_embed_(void *p, const char *doc, const char *cls, vb_i32 *hr_out)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !ol_load()) return 31023;
    ole_release(o);
    HRESULT hr = ole_new_storage(o);
    WCHAR w[1024];
    if (SUCCEEDED(hr) && doc && *doc) {
        MultiByteToWideChar(CP_UTF8, 0, doc, -1, w, 1024);
        if (GetFileAttributesW(w) == INVALID_FILE_ATTRIBUTES) { ole_release(o); return 31039; }   /* VB6 oracle f_olep */
        hr = ol.OleCreateFromFile(&g_CLSID_NULL, w, &g_IID_IOleObject, OLERENDER_DRAW, 0,
                                  (IOleClientSite *)o, o->stg, (void **)&o->obj);
    } else if (SUCCEEDED(hr)) {
        CLSID cl;
        MultiByteToWideChar(CP_UTF8, 0, cls ? cls : "", -1, w, 1024);
        if (FAILED(ole.CLSIDFromProgID(w, &cl)) && FAILED(ole.CLSIDFromString(w, &cl))) { ole_release(o); return 31023; }
        hr = ol.OleCreate(&cl, &g_IID_IOleObject, OLERENDER_DRAW, 0, (IOleClientSite *)o, o->stg, (void **)&o->obj);
        if (FAILED(hr)) { ole_release(o); return 31023; }
    }
    if (hr_out) *hr_out = (vb_i32)hr;
    if (FAILED(hr) || !o->obj) { ole_release(o); return ole_error(hr, 0); }
    ole_attach(o);
    return 0;
}

static int ole_create_link_(void *p, const char *doc, const char *item, vb_i32 *hr_out)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !ol_load()) return 31023;
    ole_release(o);
    HRESULT hr = ole_new_storage(o);
    WCHAR w[1024];
    char full[1100];
    snprintf(full, sizeof full, "%s%s%s", doc ? doc : "", item && *item ? "!" : "", item ? item : "");
    MultiByteToWideChar(CP_UTF8, 0, doc ? doc : "", -1, w, 1024);
    if (GetFileAttributesW(w) == INVALID_FILE_ATTRIBUTES) { ole_release(o); return 31039; }
    MultiByteToWideChar(CP_UTF8, 0, full, -1, w, 1024);
    if (SUCCEEDED(hr))
        hr = ol.OleCreateLinkToFile(w, &g_IID_IOleObject, OLERENDER_DRAW, 0, (IOleClientSite *)o, o->stg, (void **)&o->obj);
    if (hr_out) *hr_out = (vb_i32)hr;
    if (FAILED(hr) || !o->obj) { ole_release(o); return 31024; }   /* VB6 oracle f_ole2: 31024, "System Error ..." */
    ole_attach(o);
    return 0;
}

/* the object from a docfile (the .frx: OleObjectBlob, ReadFromFile) */
static int ole_load_(void *p, const unsigned char *data, long n)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !ol_load()) return 31023;
    ole_release(o);
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, n > 0 ? (SIZE_T)n : 1);
    if (!g) return 7;
    void *d = GlobalLock(g);
    memcpy(d, data, (size_t)n);
    GlobalUnlock(g);
    HRESULT hr = ol.CreateILockBytesOnHGlobal(g, TRUE, &o->lb);
    if (FAILED(hr)) { GlobalFree(g); return 31037; }
    hr = ol.StgOpenStorageOnILockBytes(o->lb, 0, STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &o->stg);
    if (SUCCEEDED(hr)) hr = ol.OleLoad(o->stg, &g_IID_IOleObject, (IOleClientSite *)o, (void **)&o->obj);
    if (FAILED(hr) || !o->obj) { ole_release(o); return 31037; }   /* Error loading from file */
    ole_attach(o);
    return 0;
}

static HRESULT ole_save_storage(vb_ole *o)
{
    if (!o->obj || !o->stg) return E_FAIL;
    IPersistStorage *ps = 0;
    HRESULT hr = IOleObject_QueryInterface(o->obj, &g_IID_IPersistStorage, (void **)&ps);
    if (FAILED(hr) || !ps) return hr;
    hr = ol.OleSave(ps, o->stg, TRUE);
    IPersistStorage_SaveCompleted(ps, 0);
    IPersistStorage_Release(ps);
    if (SUCCEEDED(hr)) hr = IStorage_Commit(o->stg, STGC_DEFAULT);
    return hr;
}

/* its docfile now (SaveToFile, the .frx of the designer): malloc'd bytes */
int vb_ole_save(void *p, unsigned char **data, long *n)
{
    vb_ole *o = (vb_ole *)p;
    *data = 0; *n = 0;
    if (!o || !o->obj) return 31004;            /* No object */
    if (FAILED(ole_save_storage(o))) return 31032;
    STATSTG st;
    HGLOBAL g = 0;
    if (FAILED(ILockBytes_Stat(o->lb, &st, STATFLAG_NONAME)) || FAILED(ol.GetHGlobalFromILockBytes(o->lb, &g))) return 31032;
    size_t len = (size_t)st.cbSize.QuadPart;
    unsigned char *b = (unsigned char *)malloc(len ? len : 1);
    if (!b) return 7;
    void *d = GlobalLock(g);
    memcpy(b, d, len);
    GlobalUnlock(g);
    *data = b; *n = (long)len;
    return 0;
}

int vb_ole_create_embed(void *p, const char *doc, const char *cls, vb_i32 *hr)
{ vb_ole *o = (vb_ole *)p; if (o) o->quiet++; int r = ole_create_embed_(p, doc, cls, hr); if (o) o->quiet--; return r; }
int vb_ole_create_link(void *p, const char *doc, const char *item, vb_i32 *hr)
{ vb_ole *o = (vb_ole *)p; if (o) o->quiet++; int r = ole_create_link_(p, doc, item, hr); if (o) o->quiet--; return r; }
int vb_ole_load(void *p, const unsigned char *data, long n)
{ vb_ole *o = (vb_ole *)p; if (o) o->quiet++; int r = ole_load_(p, data, n); if (o) o->quiet--; return r; }
int vb_ole_type(void *p) { vb_ole *o = (vb_ole *)p; return o ? o->type : 3; }
const char *vb_ole_class(void *p) { vb_ole *o = (vb_ole *)p; return o && o->cls ? o->cls : ""; }
int vb_ole_verbs(void *p) { vb_ole *o = (vb_ole *)p; return o && o->obj ? o->nverbs : -1; }
const char *vb_ole_verb(void *p, int i, int *flags)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || i < 0 || i >= o->nverbs) return 0;
    if (flags) *flags = (int)o->verbs[i].flags;
    return o->verbs[i].name;
}
int vb_ole_running(void *p) { vb_ole *o = (vb_ole *)p; return o && o->obj && ol.OleIsRunning(o->obj); }

/* DoVerb: 0 the default one, negative the OLEIVERB_ ones, else ObjectVerbs(i) */
/* DoVerb: 0 the default one, negative the OLEIVERB_ ones, else ObjectVerbs(i); hwnd: the control's window (the site
   of in-place activation: Word in the form, VB6 oracle DEV-62/ole62), w x h its size */
int vb_ole_doverb(void *p, int verb, void *hwnd, int w, int h)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !o->obj) return 31004;
    if (hwnd) {
        o->ctlwnd = (HWND)hwnd;
        o->frame = GetAncestor(o->ctlwnd, GA_ROOT);
        o->hwnd = o->ctlwnd;
    }
    (void)w; (void)h;                           /* (the place: vb_ole_place) */
    LONG v = verb > 0 && verb < o->nverbs ? o->verbs[verb].verb : verb;
    RECT r = { o->cx, o->cy, o->cx + o->cw, o->cy + o->ch };
    o->quiet++;
    HRESULT hr = IOleObject_DoVerb(o->obj, v, 0, (IOleClientSite *)o, 0, o->hwnd, &r);
    o->quiet--;
    return FAILED(hr) ? 31032 : 0;
}

/* the control's place: the window of the site (the form's, or the native window the control is in: the object's
   window goes there, as VB6 puts it in the form), the control's rectangle in it and the window's size, pixels; while
   the object is in place its window follows */
void vb_ole_place(void *p, void *hwnd, int x, int y, int w, int h, int clipw, int cliph)
{
    vb_ole *o = (vb_ole *)p;
    if (!o) return;
    if (hwnd) { o->ctlwnd = (HWND)hwnd; o->frame = GetAncestor(o->ctlwnd, GA_ROOT); o->hwnd = o->ctlwnd; }
    o->cx = x; o->cy = y; o->cw = w; o->ch = h; o->clipw = clipw; o->cliph = cliph;
    if (o->ipo) {
        RECT r = { x, y, x + w, y + h }, c = { 0, 0, clipw, cliph };
        IOleInPlaceObject_SetObjectRects(o->ipo, &r, &c);
    }
}
/* the object leaves the form (the focus went to another control of the form, as VB6): UI and in-place deactivated */
int vb_ole_deactivate(void *p)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !o->ipo) return 0;
    o->quiet++;
    ole_deactivate(o);
    o->quiet--;
    return 1;
}
int vb_ole_inplace(void *p) { vb_ole *o = (vb_ole *)p; return o && o->ipo ? 1 + o->uiactive : 0; }
/* the form's menus (see vbrt.h); while they are merged their popups follow at once (VB6: the menus of the form in the
   shared menu are the form's own - a Checked set while merged shows there, oracle DEV-62b/olemenu "active3") */
void vb_ole_menus(void *p, int n, const int *level, const int *flags, const int *group, const char *const *text)
{
    vb_ole *o = (vb_ole *)p;
    if (!o) return;
    int same = n == o->nment;
    for (int i = 0; i < o->nment; i++) free(o->ment[i].text);
    void *nm = n > 0 ? realloc(o->ment, sizeof *o->ment * (size_t)n) : 0;
    if (n > 0 && !nm) { free(o->ment); o->ment = 0; o->nment = 0; return; }
    if (n <= 0) { free(o->ment); nm = 0; }
    o->ment = nm; o->nment = n > 0 ? n : 0;
    for (int i = 0; i < o->nment; i++) {
        o->ment[i].level = level[i]; o->ment[i].flags = flags[i]; o->ment[i].group = group[i];
        int k = MultiByteToWideChar(CP_UTF8, 0, text[i] ? text[i] : "", -1, 0, 0);
        o->ment[i].text = (WCHAR *)calloc((size_t)(k > 0 ? k : 1), sizeof(WCHAR));
        if (o->ment[i].text && k > 0) MultiByteToWideChar(CP_UTF8, 0, text[i] ? text[i] : "", -1, o->ment[i].text, k);
    }
    if (!o->menuset || !o->shared || !same) return;
    /* merged now: the items of our popups again, the top items' text and state */
    int top = 0;
    for (int k = 0; k < o->npops; k++) if (!o->ment[o->pent[k]].level) o->pops[top] = o->pops[k], o->pent[top++] = o->pent[k];
    o->npops = top;
    for (int k = 0; k < o->ntpop; k++) {
        int i = o->tent[k];
        HMENU pop = o->tpop[k];
        int pos = ole_mpos(o->shared, pop, OLE_MENU_BASE + i);
        if (pop) {
            while (GetMenuItemCount(pop) > 0) DeleteMenu(pop, 0, MF_BYPOSITION);   /* (its submenus too) */
            ole_mfill(o, pop, i);
            if (pos >= 0) ModifyMenuW(o->shared, (UINT)pos, MF_BYPOSITION | MF_POPUP | MF_STRING | ole_mstate(o, i), (UINT_PTR)pop, o->ment[i].text);
        } else if (pos >= 0) ModifyMenuW(o->shared, (UINT)pos, MF_BYPOSITION | MF_STRING | ole_mstate(o, i), OLE_MENU_BASE + i, o->ment[i].text);
    }
    if (o->frame && IsWindow(o->frame)) DrawMenuBar(o->frame);
}
void vb_ole_options(void *p, const char *hostname, int negotiate)
{
    vb_ole *o = (vb_ole *)p;
    if (!o) return;
    o->nonego = !negotiate;
    if (hostname) {
        MultiByteToWideChar(CP_UTF8, 0, hostname, -1, o->app, 128);
        o->app[127] = 0;
        if (o->obj && o->app[0]) IOleObject_SetHostNames(o->obj, o->app, L"");
    }
}

/* Copy (Action 4): the object's data to the clipboard - the object must be running (VB6 oracle: 31028 "Object not
   running" otherwise); Paste (Action 5): an object from the clipboard (31007 "Can't paste"), embedded unless
   OLETypeAllowed is 0 (linked); PasteOK: what Paste would do now */
/* (Phase 62b) what Copy puts on the clipboard: a copy of the object's storage of now ("Embed Source"), its "Object
   Descriptor" and its picture, as a container does - VB6 oracle DEV-62b/oledlg pasteok2 / pasteword: the copy can be
   pasted after the object is closed and deleted (the clipboard is flushed when the object goes) */
typedef struct {
    const IDataObjectVtbl *vt; LONG refs;
    IStorage *stg; ILockBytes *lb;
    HGLOBAL desc;                               /* OBJECTDESCRIPTOR */
    HGLOBAL mfp;                                /* METAFILEPICT (its picture), or 0 */
} ole_xfer;
static UINT cf_embsrc, cf_objdesc;
static HGLOBAL ole_dup_global(HGLOBAL g)
{
    SIZE_T n = g ? GlobalSize(g) : 0;
    HGLOBAL r = n ? GlobalAlloc(GMEM_MOVEABLE, n) : 0;
    if (r) { void *a = GlobalLock(g), *b = GlobalLock(r); memcpy(b, a, n); GlobalUnlock(r); GlobalUnlock(g); }
    return r;
}
static HGLOBAL ole_dup_mfp(HGLOBAL g)
{
    METAFILEPICT *m = g ? (METAFILEPICT *)GlobalLock(g) : 0;
    if (!m) return 0;
    HGLOBAL r = GlobalAlloc(GMEM_MOVEABLE, sizeof(METAFILEPICT));
    METAFILEPICT *n = r ? (METAFILEPICT *)GlobalLock(r) : 0;
    if (n) { *n = *m; n->hMF = CopyMetaFileW(m->hMF, 0); GlobalUnlock(r); }
    GlobalUnlock(g);
    return r;
}
static int xf_fmt(const FORMATETC *f)
{
    if (!f) return -1;
    if (f->cfFormat == cf_embsrc && (f->tymed & TYMED_ISTORAGE)) return 0;
    if (f->cfFormat == cf_objdesc && (f->tymed & TYMED_HGLOBAL)) return 1;
    if (f->cfFormat == CF_METAFILEPICT && (f->tymed & TYMED_MFPICT)) return 2;
    return -1;
}
static HRESULT STDMETHODCALLTYPE xf_qi(IDataObject *This, REFIID riid, void **pv)
{
    if (IsEqualGUID(riid, &g_IID_IUnknown) || IsEqualGUID(riid, &g_IID_IDataObject)) { *pv = This; IDataObject_AddRef(This); return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE xf_addref(IDataObject *This) { return (ULONG)InterlockedIncrement(&((ole_xfer *)This)->refs); }
static ULONG STDMETHODCALLTYPE xf_release(IDataObject *This)
{
    ole_xfer *x = (ole_xfer *)This;
    LONG n = InterlockedDecrement(&x->refs);
    if (!n) {
        if (x->stg) IStorage_Release(x->stg);
        if (x->lb) ILockBytes_Release(x->lb);
        if (x->desc) GlobalFree(x->desc);
        if (x->mfp) { METAFILEPICT *m = (METAFILEPICT *)GlobalLock(x->mfp); if (m) { DeleteMetaFile(m->hMF); GlobalUnlock(x->mfp); } GlobalFree(x->mfp); }
        free(x);
    }
    return (ULONG)n;
}
static HRESULT STDMETHODCALLTYPE xf_getdata(IDataObject *This, FORMATETC *f, STGMEDIUM *m)
{
    ole_xfer *x = (ole_xfer *)This;
    int k = xf_fmt(f);
    memset(m, 0, sizeof *m);
    if (k == 0) {
        ILockBytes *lb = 0; IStorage *st = 0;
        HRESULT hr = ol.CreateILockBytesOnHGlobal(0, TRUE, &lb);
        if (SUCCEEDED(hr)) hr = ol.StgCreateDocfileOnILockBytes(lb, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &st);
        if (lb) ILockBytes_Release(lb);     /* (the storage keeps it) */
        if (SUCCEEDED(hr)) hr = IStorage_CopyTo(x->stg, 0, 0, 0, st);
        if (FAILED(hr)) { if (st) IStorage_Release(st); return hr; }
        m->tymed = TYMED_ISTORAGE; m->pstg = st;
        return S_OK;
    }
    if (k == 1 && x->desc) { m->tymed = TYMED_HGLOBAL; m->hGlobal = ole_dup_global(x->desc); return m->hGlobal ? S_OK : E_OUTOFMEMORY; }
    if (k == 2 && x->mfp) { m->tymed = TYMED_MFPICT; m->hMetaFilePict = ole_dup_mfp(x->mfp); return m->hMetaFilePict ? S_OK : E_OUTOFMEMORY; }
    return DV_E_FORMATETC;
}
static HRESULT STDMETHODCALLTYPE xf_getdatahere(IDataObject *This, FORMATETC *f, STGMEDIUM *m)
{
    ole_xfer *x = (ole_xfer *)This;
    if (xf_fmt(f) == 0 && m && m->tymed == TYMED_ISTORAGE && m->pstg) return IStorage_CopyTo(x->stg, 0, 0, 0, m->pstg);
    return DV_E_FORMATETC;
}
static HRESULT STDMETHODCALLTYPE xf_querygetdata(IDataObject *This, FORMATETC *f)
{
    ole_xfer *x = (ole_xfer *)This;
    int k = xf_fmt(f);
    return k == 0 || (k == 1 && x->desc) || (k == 2 && x->mfp) ? S_OK : DV_E_FORMATETC;
}
static HRESULT STDMETHODCALLTYPE xf_canon(IDataObject *This, FORMATETC *a, FORMATETC *b)
{ (void)This; (void)a; if (b) b->ptd = 0; return DATA_S_SAMEFORMATETC; }
static HRESULT STDMETHODCALLTYPE xf_setdata(IDataObject *This, FORMATETC *f, STGMEDIUM *m, BOOL r)
{ (void)This; (void)f; (void)m; (void)r; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE xf_enum(IDataObject *This, DWORD dir, IEnumFORMATETC **e)
{
    ole_xfer *x = (ole_xfer *)This;
    static HRESULT (WINAPI *mk)(UINT, const FORMATETC *, IEnumFORMATETC **);
    *e = 0;
    if (dir != DATADIR_GET) return E_NOTIMPL;
    if (!mk) { FARPROC f = GetProcAddress(LoadLibraryA("shell32.dll"), "SHCreateStdEnumFmtEtc"); memcpy(&mk, &f, sizeof f); }
    if (!mk) return E_NOTIMPL;
    FORMATETC fe[3]; UINT n = 0;
    FORMATETC a = { (CLIPFORMAT)cf_embsrc, 0, DVASPECT_CONTENT, -1, TYMED_ISTORAGE }; fe[n++] = a;
    if (x->desc) { FORMATETC b = { (CLIPFORMAT)cf_objdesc, 0, DVASPECT_CONTENT, -1, TYMED_HGLOBAL }; fe[n++] = b; }
    if (x->mfp) { FORMATETC c = { CF_METAFILEPICT, 0, DVASPECT_CONTENT, -1, TYMED_MFPICT }; fe[n++] = c; }
    return mk(n, fe, e);
}
static HRESULT STDMETHODCALLTYPE xf_dadvise(IDataObject *This, FORMATETC *f, DWORD a, IAdviseSink *s, DWORD *c)
{ (void)This; (void)f; (void)a; (void)s; if (c) *c = 0; return OLE_E_ADVISENOTSUPPORTED; }
static HRESULT STDMETHODCALLTYPE xf_dunadvise(IDataObject *This, DWORD c) { (void)This; (void)c; return OLE_E_ADVISENOTSUPPORTED; }
static HRESULT STDMETHODCALLTYPE xf_enumadvise(IDataObject *This, IEnumSTATDATA **e) { (void)This; *e = 0; return OLE_E_ADVISENOTSUPPORTED; }
static const IDataObjectVtbl xf_vtbl = { xf_qi, xf_addref, xf_release, xf_getdata, xf_getdatahere, xf_querygetdata,
    xf_canon, xf_setdata, xf_enum, xf_dadvise, xf_dunadvise, xf_enumadvise };
static IDataObject *ole_xfer_new(vb_ole *o)
{
    if (!cf_embsrc) { cf_embsrc = RegisterClipboardFormatW(L"Embed Source"); cf_objdesc = RegisterClipboardFormatW(L"Object Descriptor"); }
    if (FAILED(ole_save_storage(o))) return 0;
    ole_xfer *x = (ole_xfer *)calloc(1, sizeof *x);
    if (!x) return 0;
    x->vt = &xf_vtbl; x->refs = 1;
    HRESULT hr = ol.CreateILockBytesOnHGlobal(0, TRUE, &x->lb);
    if (SUCCEEDED(hr)) hr = ol.StgCreateDocfileOnILockBytes(x->lb, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &x->stg);
    if (SUCCEEDED(hr)) hr = IStorage_CopyTo(o->stg, 0, 0, 0, x->stg);
    if (FAILED(hr)) { xf_release((IDataObject *)x); return 0; }
    /* the Object Descriptor: its class, its user type ("Microsoft Word Document"), its size, its misc status */
    CLSID cl; memset(&cl, 0, sizeof cl);
    IOleObject_GetUserClassID(o->obj, &cl);
    LPOLESTR ut = 0; IOleObject_GetUserType(o->obj, USERCLASSTYPE_FULL, &ut);
    SIZEL ext = { 0, 0 }; IOleObject_GetExtent(o->obj, DVASPECT_CONTENT, &ext);
    DWORD misc = 0; IOleObject_GetMiscStatus(o->obj, DVASPECT_CONTENT, &misc);
    size_t ul = ut ? wcslen(ut) + 1 : 1;
    x->desc = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(OBJECTDESCRIPTOR) + 2 * ul * sizeof(WCHAR));
    OBJECTDESCRIPTOR *od = x->desc ? (OBJECTDESCRIPTOR *)GlobalLock(x->desc) : 0;
    if (od) {
        od->cbSize = (ULONG)GlobalSize(x->desc); od->clsid = cl; od->dwDrawAspect = DVASPECT_CONTENT; od->sizel = ext;
        od->dwStatus = misc; od->dwFullUserTypeName = sizeof(OBJECTDESCRIPTOR);
        od->dwSrcOfCopy = (DWORD)(sizeof(OBJECTDESCRIPTOR) + ul * sizeof(WCHAR));
        WCHAR *w = (WCHAR *)((char *)od + sizeof(OBJECTDESCRIPTOR));
        if (ut) { memcpy(w, ut, ul * sizeof(WCHAR)); memcpy(w + ul, ut, ul * sizeof(WCHAR)); }   /* (its source: the same name) */
        GlobalUnlock(x->desc);
    }
    if (ut) ol.CoTaskMemFree(ut);
    /* its picture, from the object's data (its cache when it is not running) */
    IDataObject *d = 0;
    if (SUCCEEDED(IOleObject_QueryInterface(o->obj, &g_IID_IDataObject, (void **)&d)) && d) {
        FORMATETC fe = { CF_METAFILEPICT, 0, DVASPECT_CONTENT, -1, TYMED_MFPICT };
        STGMEDIUM sm; memset(&sm, 0, sizeof sm);
        if (SUCCEEDED(IDataObject_GetData(d, &fe, &sm)) && sm.tymed == TYMED_MFPICT) {
            x->mfp = ole_dup_mfp(sm.hMetaFilePict);
            ol.ReleaseStgMedium(&sm);
        }
        IDataObject_Release(d);
    }
    return (IDataObject *)x;
}
int vb_ole_copy(void *p)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !o->obj) return 31004;
    if (!ol.OleIsRunning(o->obj)) return 31028;
    o->quiet++;
    IDataObject *d = ole_xfer_new(o);
    o->quiet--;
    if (!d) return 31032;
    HRESULT hr = ol.OleSetClipboard(d);
    if (o->xfer) IDataObject_Release(o->xfer);
    o->xfer = SUCCEEDED(hr) ? d : 0;            /* (kept: PasteOK is False for it while the object is here) */
    if (FAILED(hr)) IDataObject_Release(d);
    return FAILED(hr) ? 31032 : 0;
}
/* PasteOK (VB6 oracle DEV-62b/oledlg): an object on the clipboard - a picture or a text alone (a static object) is not,
   nor the control's own object that it copied while it is still in the control */
static int ole_can_paste(IDataObject *d, int typeallowed)
{
    HRESULT hr = typeallowed == 0 ? ol.OleQueryLinkFromData(d) : ol.OleQueryCreateFromData(d);
    if (typeallowed == 2 && hr != S_OK) hr = ol.OleQueryLinkFromData(d);
    return hr == S_OK;
}
int vb_ole_pasteok(void *p, int typeallowed)
{
    vb_ole *o = (vb_ole *)p;
    if (!ol_load()) return 0;
    if (o && ole_on_clipboard(o)) return 0;
    IDataObject *d = 0;
    if (FAILED(ol.OleGetClipboard(&d)) || !d) return 0;
    int r = ole_can_paste(d, typeallowed);
    IDataObject_Release(d);
    return r;
}
int vb_ole_paste(void *p, int typeallowed)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !ol_load()) return 31007;
    IDataObject *d = 0;
    if (FAILED(ol.OleGetClipboard(&d)) || !d) return 31007;
    HRESULT q = typeallowed == 0 ? E_FAIL : ol.OleQueryCreateFromData(d);
    /* (a picture or a text alone - a static object - is not pasted: 31007, VB6 oracle DEV-62b/oledlg pastebmp2) */
    int link = typeallowed == 0 || (typeallowed == 2 && q != S_OK);
    if (link ? ol.OleQueryLinkFromData(d) != S_OK : q != S_OK) { IDataObject_Release(d); return 31007; }
    ole_release(o);
    o->quiet++;
    HRESULT hr = ole_new_storage(o);
    if (SUCCEEDED(hr))
        hr = (link ? ol.OleCreateLinkFromData : ol.OleCreateFromData)(d, &g_IID_IOleObject, OLERENDER_DRAW, 0,
                                                                   (IOleClientSite *)o, o->stg, (void **)&o->obj);
    IDataObject_Release(d);
    if (FAILED(hr) || !o->obj) { o->quiet--; ole_release(o); return 31007; }
    ole_attach(o);
    o->quiet--;
    return 0;
}

/* The Insert Object and Paste Special dialogs of Windows (oledlg.dll), as VB6's InsertObjDlg / PasteSpecialDlg and the
   designer of the IDE: OLETypeAllowed 0 linked only, 1 embedded only, 2 either; *icon: "Display As Icon" (DisplayType
   1) in and out. 0: an object is there; -1: Cancel (no error, the object before stays); else VB6's error */
typedef struct {
    DWORD cbStruct, dwFlags; HWND hWndOwner; LPCWSTR lpszCaption; void *lpfnHook; LPARAM lCustData; HINSTANCE hInstance;
    LPCWSTR lpszTemplate; HRSRC hResource; CLSID clsid; LPWSTR lpszFile; UINT cchFile; UINT cClsidExclude;
    LPCLSID lpClsidExclude; IID iid; DWORD oleRender; LPFORMATETC lpFormatEtc; LPOLECLIENTSITE lpIOleClientSite;
    LPSTORAGE lpIStorage; LPVOID *ppvObj; SCODE sc; HGLOBAL hMetaPict;
} ole_ui_insert;
#define OLE_IOF_SHOWHELP 1
#define OLE_IOF_SELECTCREATENEW 2
#define OLE_IOF_SELECTCREATEFROMFILE 4
#define OLE_IOF_CHECKLINK 8
#define OLE_IOF_CHECKDISPLAYASICON 0x10
#define OLE_IOF_CREATENEWOBJECT 0x20
#define OLE_IOF_CREATEFILEOBJECT 0x40
#define OLE_IOF_CREATELINKOBJECT 0x80
#define OLE_IOF_DISABLELINK 0x100
#define OLE_IOF_VERIFYSERVERSEXIST 0x200
#define OLE_IOF_DISABLEDISPLAYASICON 0x400
typedef struct { FORMATETC fmtetc; LPWSTR lpstrFormatName, lpstrResultText; DWORD dwFlags, dwScratchSpace; } ole_ui_pasteentry;   /* (OLEUIPASTEENTRYW: FORMATETC first - 62b) */
typedef struct {
    DWORD cbStruct, dwFlags; HWND hWndOwner; LPCWSTR lpszCaption; void *lpfnHook; LPARAM lCustData; HINSTANCE hInstance;
    LPCWSTR lpszTemplate; HRSRC hResource; LPDATAOBJECT lpSrcDataObj; ole_ui_pasteentry *arrPasteEntries; int cPasteEntries;
    UINT *arrLinkTypes; int cLinkTypes; UINT cClsidExclude; LPCLSID lpClsidExclude; int nSelectedIndex; BOOL fLink;
    HGLOBAL hMetaPict; SIZEL sizel;
} ole_ui_paste;
#define OLE_PSF_SELECTPASTE 2
#define OLE_PSF_SELECTPASTELINK 4
#define OLE_PSF_CHECKDISPLAYASICON 8
#define OLE_PSF_DISABLEDISPLAYASICON 0x40
#define OLE_UI_OK 1
static UINT (WINAPI *p_OleUIInsertObjectW)(ole_ui_insert *);
static UINT (WINAPI *p_OleUIPasteSpecialW)(ole_ui_paste *);
static int oledlg_load(void)
{
    static int st;
    if (st) return st > 0;
    st = -1;
    HMODULE m = LoadLibraryA("oledlg.dll");
    if (!m) return 0;
    FARPROC a = GetProcAddress(m, "OleUIInsertObjectW"), b = GetProcAddress(m, "OleUIPasteSpecialW");
    if (!a || !b) return 0;
    memcpy(&p_OleUIInsertObjectW, &a, sizeof a); memcpy(&p_OleUIPasteSpecialW, &b, sizeof b);
    st = 1;
    return 1;
}
/* where VB6 opens the Insert Object and Paste Special dialogs (oracle DEV-62b/oledlg, the dialog's rectangle while it
   is up, the form at two places): centred across the work area of the monitor and at a third of its height (the room
   above it half of that below), wherever the form is - VB6 gives them a hidden owner of no size; ours keeps the form as
   the owner (the form disabled while the dialog is up) and moves the dialog there when it opens */
static UINT_PTR CALLBACK ole_dlg_hook(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)wp; (void)lp;
    if (msg == WM_INITDIALOG) {
        RECT r; MONITORINFO mi; mi.cbSize = sizeof mi;
        HMONITOR mon = MonitorFromWindow(GetWindow(h, GW_OWNER) ? GetWindow(h, GW_OWNER) : h, MONITOR_DEFAULTTONEAREST);
        if (GetWindowRect(h, &r) && mon && GetMonitorInfoW(mon, &mi)) {
            int w = r.right - r.left, ht = r.bottom - r.top;
            int x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - w) / 2;
            int y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - ht) / 3;
            SetWindowPos(h, 0, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
    return 0;
}
/* the object an OLE dialog made into o (its storage o->stg), as DisplayType asks (the icon aspect) */
static void ole_after_dialog(vb_ole *o, int icon, HGLOBAL mp)
{
    if (icon && mp) {                           /* Display As Icon: the cache of the icon aspect (OleSetIconToCache's job) */
        IOleCache *ca = 0;
        static const GUID iid_cache = { 0x0000011E, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
        if (SUCCEEDED(IOleObject_QueryInterface(o->obj, &iid_cache, (void **)&ca)) && ca) {
            FORMATETC fe = { CF_METAFILEPICT, 0, DVASPECT_ICON, -1, TYMED_MFPICT };
            DWORD conn = 0;
            if (SUCCEEDED(IOleCache_Cache(ca, &fe, ADVF_PRIMEFIRST, &conn))) {
                STGMEDIUM sm; sm.tymed = TYMED_MFPICT; sm.hMetaFilePict = mp; sm.pUnkForRelease = 0;
                IOleCache_SetData(ca, &fe, &sm, FALSE);
            }
            IOleCache_Release(ca);
        }
    }
    ole_attach(o);
}
int vb_ole_insertdlg(void *p, void *hwnd, int typeallowed, int *icon)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !ol_load() || !oledlg_load()) return 31023;
    ILockBytes *lb = 0; IStorage *stg = 0; IOleObject *obj = 0;
    HRESULT hr = ol.CreateILockBytesOnHGlobal(0, TRUE, &lb);
    if (SUCCEEDED(hr)) hr = ol.StgCreateDocfileOnILockBytes(lb, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &stg);
    if (FAILED(hr)) { if (lb) ILockBytes_Release(lb); return 31032; }
    WCHAR file[MAX_PATH] = L"";
    ole_ui_insert io; memset(&io, 0, sizeof io);
    io.cbStruct = sizeof io;
    io.dwFlags = OLE_IOF_SELECTCREATENEW | OLE_IOF_CREATENEWOBJECT | OLE_IOF_CREATEFILEOBJECT | OLE_IOF_VERIFYSERVERSEXIST |
                 (typeallowed == 1 ? OLE_IOF_DISABLELINK : OLE_IOF_CREATELINKOBJECT) |
                 (typeallowed == 0 ? OLE_IOF_CHECKLINK : 0) | (icon && *icon ? OLE_IOF_CHECKDISPLAYASICON : 0);
    if (hwnd) { o->ctlwnd = (HWND)hwnd; o->frame = GetAncestor(o->ctlwnd, GA_ROOT); o->hwnd = o->ctlwnd; }
    io.hWndOwner = o->frame ? o->frame : (HWND)hwnd;   /* (hwnd: the control's window; the dialog's owner: its form) */
    io.lpszFile = file; io.cchFile = MAX_PATH;
    io.lpfnHook = (void *)ole_dlg_hook;
    io.iid = g_IID_IOleObject; io.oleRender = OLERENDER_DRAW;
    io.lpIOleClientSite = (IOleClientSite *)o; io.lpIStorage = stg; io.ppvObj = (void **)&obj;
    o->quiet++;
    UINT r = p_OleUIInsertObjectW(&io);
    o->quiet--;
    if (r != OLE_UI_OK || !obj) {
        if (obj) { IOleObject_Close(obj, OLECLOSE_NOSAVE); IOleObject_Release(obj); }
        IStorage_Release(stg); ILockBytes_Release(lb);
        if (io.hMetaPict) GlobalFree(io.hMetaPict);
        return r == OLE_UI_OK || r == 2 /* OLEUI_CANCEL */ ? -1 : 31032;
    }
    ole_release(o);                             /* the object before goes only now */
    o->quiet++;
    o->obj = obj; o->stg = stg; o->lb = lb;
    int ic = (io.dwFlags & OLE_IOF_CHECKDISPLAYASICON) != 0;
    ole_after_dialog(o, ic, io.hMetaPict);
    if (icon) *icon = ic;
    if (io.dwFlags & OLE_IOF_SELECTCREATENEW)   /* a new object: shown for editing (the server's window or in place) */
        { RECT rc = { o->cx, o->cy, o->cx + o->cw, o->cy + o->ch }; IOleObject_DoVerb(o->obj, OLEIVERB_SHOW, 0, (IOleClientSite *)o, 0, o->hwnd, &rc); }
    o->quiet--;
    return 0;
}
int vb_ole_pastedlg(void *p, void *hwnd, int typeallowed, int *icon)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !ol_load() || !oledlg_load()) return 31007;
    IDataObject *d = 0;
    if (FAILED(ol.OleGetClipboard(&d)) || !d) return 31035;
    /* (VB6 oracle DEV-62b/oledlg: no object on the clipboard - nothing, a text, a picture -: 31035 "Incorrect Clipboard
       format", no dialog) */
    if (!ole_can_paste(d, typeallowed)) { IDataObject_Release(d); return 31035; }
    /* (Phase 62b, VB6 oracle DEV-62b/oledlg pasteword: "Embed Source" listed by the object's own name - "%s" from its
       Object Descriptor -, Paste Link only for what has a Link Source) */
    static WCHAR obj_name[] = L"%s", obj_res[] = L"%s";
    static WCHAR link_name[] = L"%s", link_res[] = L"%s";
    ole_ui_pasteentry pe[2]; memset(pe, 0, sizeof pe);
    UINT cf_eo = RegisterClipboardFormatW(L"Embed Source"), cf_lsd = RegisterClipboardFormatW(L"Link Source Descriptor");
    UINT cf_ls = RegisterClipboardFormatW(L"Link Source");
    int n = 0;
    if (typeallowed != 0) {
        pe[n].fmtetc.cfFormat = (CLIPFORMAT)cf_eo; pe[n].fmtetc.dwAspect = DVASPECT_CONTENT; pe[n].fmtetc.lindex = -1;
        pe[n].fmtetc.tymed = TYMED_ISTORAGE; pe[n].lpstrFormatName = obj_name; pe[n].lpstrResultText = obj_res;
        pe[n].dwFlags = 0x200 /* OLEUIPASTE_PASTE */ | 0x800 /* OLEUIPASTE_ENABLEICON */; n++;   /* (62b: 2 | 0x400 were
                                                   LINKTYPE2 | LINKANYTYPE - nothing to paste was listed) */
    }
    if (typeallowed != 1) {
        pe[n].fmtetc.cfFormat = (CLIPFORMAT)cf_lsd; pe[n].fmtetc.dwAspect = DVASPECT_CONTENT; pe[n].fmtetc.lindex = -1;
        pe[n].fmtetc.tymed = TYMED_HGLOBAL; pe[n].lpstrFormatName = link_name; pe[n].lpstrResultText = link_res;
        pe[n].dwFlags = 1 /* OLEUIPASTE_LINKTYPE1 */ | 0x800 /* OLEUIPASTE_ENABLEICON */; n++;
    }
    UINT lt[1] = { cf_ls };
    ole_ui_paste ps; memset(&ps, 0, sizeof ps);
    if (hwnd) { o->ctlwnd = (HWND)hwnd; o->frame = GetAncestor(o->ctlwnd, GA_ROOT); o->hwnd = o->ctlwnd; }
    ps.cbStruct = sizeof ps; ps.hWndOwner = o->frame ? o->frame : (HWND)hwnd; ps.lpSrcDataObj = d;
    ps.dwFlags = OLE_PSF_SELECTPASTE | (icon && *icon ? OLE_PSF_CHECKDISPLAYASICON : 0);
    ps.arrPasteEntries = pe; ps.cPasteEntries = n; ps.arrLinkTypes = lt; ps.cLinkTypes = 1;
    ps.lpfnHook = (void *)ole_dlg_hook;
    UINT r = p_OleUIPasteSpecialW(&ps);
    if (r != OLE_UI_OK) { IDataObject_Release(d); if (ps.hMetaPict) GlobalFree(ps.hMetaPict); return r == 2 ? -1 : 31007; }
    ole_release(o);
    o->quiet++;
    HRESULT hr = ole_new_storage(o);
    int ic = (ps.dwFlags & OLE_PSF_CHECKDISPLAYASICON) != 0;
    if (SUCCEEDED(hr))
        hr = (ps.fLink ? ol.OleCreateLinkFromData : ol.OleCreateFromData)(d, &g_IID_IOleObject, OLERENDER_DRAW, 0,
                                                                       (IOleClientSite *)o, o->stg, (void **)&o->obj);
    IDataObject_Release(d);
    if (FAILED(hr) || !o->obj) { o->quiet--; ole_release(o); if (ps.hMetaPict) GlobalFree(ps.hMetaPict); return 31007; }
    ole_after_dialog(o, ic, ps.hMetaPict);
    if (icon) *icon = ic;
    o->quiet--;
    return 0;
}
int vb_ole_close(void *p)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !o->obj) return 31004;
    o->quiet++;
    ole_deactivate(o);
    IOleObject_Close(o->obj, OLECLOSE_SAVEIFDIRTY);
    o->quiet--;
    return 0;
}
void vb_ole_delete(void *p) { vb_ole *o = (vb_ole *)p; if (o) ole_release(o); }
int vb_ole_update(void *p)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !o->obj) return 31004;
    o->quiet++;
    HRESULT hr = IOleObject_Update(o->obj);
    o->quiet--;
    return FAILED(hr) ? 31032 : 0;
}
vbobj vb_ole_object(void *p)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !o->obj) return 0;
    /* (VB6 oracle DEV-62/ole62: Object runs the server - AppIsRunning is True after, also when the object has no
       IDispatch, as Paint's; Word's then gives its Document) */
    if (!ol.OleIsRunning(o->obj)) { o->quiet++; ol.OleRun((IUnknown *)o->obj); o->quiet--; }
    IDispatch *d = 0;
    if (FAILED(IOleObject_QueryInterface(o->obj, &g_IID_IDispatch, (void **)&d)) || !d) {
        d = 0;                                  /* a link: the object of its source (VB6: a linked .doc gives Document) */
        IOleLink *lk = 0;
        if (SUCCEEDED(IOleObject_QueryInterface(o->obj, &g_IID_IOleLink, (void **)&lk)) && lk) {
            IUnknown *src = 0;
            if (SUCCEEDED(IOleLink_GetBoundSource(lk, &src)) && src) {
                if (FAILED(IUnknown_QueryInterface(src, &g_IID_IDispatch, (void **)&d))) d = 0;
                IUnknown_Release(src);
            }
            IOleLink_Release(lk);
        }
        if (!d) return 0;
    }
    vbobj r = rcw_of((IUnknown *)d);
    IDispatch_Release(d);
    return r;
}
/* its size (HIMETRIC -> twips) */
int vb_ole_extent(void *p, int icon, double *w, double *h)
{
    vb_ole *o = (vb_ole *)p;
    SIZEL sz;
    if (!o || !o->obj || FAILED(IOleObject_GetExtent(o->obj, icon ? DVASPECT_ICON : DVASPECT_CONTENT, &sz))) return 0;
    *w = sz.cx * 1440.0 / 2540.0; *h = sz.cy * 1440.0 / 2540.0;
    return 1;
}
/* gdi32, loaded when first needed (the console programs are not linked with it) */
static struct {
    int state;
    HDC (WINAPI *CreateCompatibleDC)(HDC);
    HBITMAP (WINAPI *CreateDIBSection)(HDC, const BITMAPINFO *, UINT, void **, HANDLE, DWORD);
    HGDIOBJ (WINAPI *SelectObject)(HDC, HGDIOBJ);
    HBRUSH (WINAPI *CreateSolidBrush)(COLORREF);
    BOOL (WINAPI *DeleteObject)(HGDIOBJ);
    BOOL (WINAPI *GdiFlush)(void);
    BOOL (WINAPI *DeleteDC)(HDC);
} gd;
static int gdi_load(void)
{
    if (gd.state) return gd.state > 0;
    gd.state = -1;
    HMODULE m = LoadLibraryA("gdi32.dll");
    if (!m) return 0;
#define GETG(f) do { FARPROC fp_ = GetProcAddress(m, #f); if (!fp_) return 0; memcpy(&gd.f, &fp_, sizeof fp_); } while (0)
    GETG(CreateCompatibleDC); GETG(CreateDIBSection); GETG(SelectObject); GETG(CreateSolidBrush); GETG(DeleteObject);
    GETG(GdiFlush); GETG(DeleteDC);
#undef GETG
    gd.state = 1;
    return 1;
}

/* its picture into pix (w x h, 0xAARRGGBB rows from the top), over back (0xRRGGBB): the area x y cw ch of it */
int vb_ole_render(void *p, int icon, int w, int h, int x, int y, int cw, int ch, unsigned back, unsigned *pix)
{
    vb_ole *o = (vb_ole *)p;
    if (!o || !o->obj || w < 1 || h < 1 || !ole.OleDraw || !gdi_load()) return 0;
    BITMAPINFO bi; memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    void *bits = 0;
    HDC dc = gd.CreateCompatibleDC(0);
    HBITMAP bm = gd.CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    if (!bm) { gd.DeleteDC(dc); return 0; }
    HGDIOBJ old = gd.SelectObject(dc, bm);
    RECT all = { 0, 0, w, h };
    HBRUSH br = gd.CreateSolidBrush(RGB((back >> 16) & 255, (back >> 8) & 255, back & 255));
    FillRect(dc, &all, br);
    gd.DeleteObject(br);
    RECT r = { x, y, x + cw, y + ch };
    HRESULT hr = ole.OleDraw((IUnknown *)o->obj, icon ? DVASPECT_ICON : DVASPECT_CONTENT, dc, &r);
    gd.GdiFlush();
    for (int i = 0; i < w * h; i++) pix[i] = ((unsigned *)bits)[i] | 0xFF000000u;
    gd.SelectObject(dc, old); gd.DeleteObject(bm); gd.DeleteDC(dc);
    return SUCCEEDED(hr);
}

/* the errors of the OLE control, with VB6's texts */
void vb_ole_raise(int err, vb_i32 hr)
{
    WCHAR w[700];
    const WCHAR *t = err == 31004 ? L"No object" : err == 31023 ? L"Invalid or unknown Class" :
                     err == 31008 ? L"Unable to get data" : err == 31039 ? L"Unable to access source document" :
                     err == 31037 ? L"Error loading from file" : err == 31028 ? L"Object not running" :
                     err == 31007 ? L"Can't paste" : err == 31035 ? L"Incorrect Clipboard format" : 0;
    if ((err == 31032 || err == 31024) && hr) {   /* VB6: "System Error &H800401EA (-2147221014).   <the system's> " */
        WCHAR sys[512];                         /* in the language of the user's Windows, as VB6 shows it */
        DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 0, (DWORD)hr,
                                 GetUserDefaultLangID(), sys, 512, 0);   /* LANG_USER_DEFAULT (VB6 oracle f_ole2) */
        if (!n) n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 0, (DWORD)hr, 0, sys, 512, 0);
        while (n && (sys[n - 1] == '\r' || sys[n - 1] == '\n')) n--;
        sys[n] = 0;
        _snwprintf(w, 700, L"System Error &H%08lX (%ld).   %ls ", (unsigned long)hr, (long)hr, sys);
        w[699] = 0;
        t = w;
    }
    if (!t || !ole_load()) { vb_raise(err); return; }
    BSTR b = ole.SysAllocStringLen(t, (UINT)wcslen(t));
    vb_i32 m = vb_mark();
    vb_raise_full(err, vb_stmp(0), vbs_of(b));
    vb_release(m);
    ole.SysFreeString(b);
}

/* the pixels of a StdPicture of an object of COM (picbits.h): Set UserControl.Picture = RC6's Srf.Picture */
#include "picbits.h"
int vb_com_picbits(vbobj o, vb_i32 *w, vb_i32 *h, vb_u32 **px)
{
    o = vb_oid(o);
    *px = 0; *w = *h = 0;
    if (!o || !vb_is_com(o)) return 0;
    void *u = vb_com_unk_of(o, "{7BF80980-BF32-101A-8BBB-00AA00300CAB}");
    if (!u) { vb_err_clear_pending(); return 0; }
    int pw = 0, ph = 0;
    unsigned *b = picbits_render((IUnknown *)u, &pw, &ph);
    vb_com_unref(u);
    if (!b) return 0;
    *w = pw; *h = ph; *px = (vb_u32 *)b;
    return 1;
}

#endif

/* a Declare ... As IFoo / As Object: the interface pointer the procedure gives (SHCreateMemStream of oleexp), the
   object with its reference (cgen call_dll) */
vbobj vb_com_from_ret(vb_i64 p)
{
    vbobj r = vb_com_from_unk((void *)(intptr_t)p);
#ifndef _WIN32
    /* (a procedure of the runtime gave the ObjPtr number of one of its objects - CreateDXGIFactory1 of Direct3D 11,
       Phase 58: the procedure cannot tell a Declare's Long from this pointer - that object, with its reference) */
    if (!r && p > 0 && p < 0x80000000LL) {
        extern vbobj vb_objptr_obj(vb_i32 v);
        vbobj o = vb_objptr_obj((vb_i32)p);
        if (o) return vb_otmp(o);
    }
#endif
    return r;
}
