/* dx.inc - DirectX 7 for Visual Basic (DxVBLib, dx7vb.dll) of our own (Phase 18; part of vbforms.cpp): the same
 * on Linux and Windows, no DLL of Microsoft.
 *
 * The objects are objects of the runtime (vb_class) with the vtables of the type library: a call the compiler makes
 * through a vtable (a member with a record: dd.CreateSurface(ddsd)) reaches dxm_<Interface>_<Member> with the
 * arguments as VB6 passes them (vb_com_vtthis, vb_ownif); early binding through Variants (s.Play 0) reaches the same
 * member through the thunks of the vb_comvt of the class (dx_tab.inc). dxgen.py makes the tables from the document
 * of the type library (data/vb6/typelibs/own/DxVBLib.json); the members are in dx_draw.inc, dx_sound.inc,
 * dx_input.inc, dx_misc.inc (DXM(Interface, Member)), the rest answer E_NOTIMPL.
 *
 * What VB6 does with dx7vb.dll (VB6 oracles VB-TESTS/DEV-18) is what these do: TypeName "Unknown"; Blt, BltFast and
 * BltColorFill give their HRESULT as the value (no error), the other members raise it (Automation error, E_INVALIDARG
 * 5, E_NOTIMPL 445); GetSurfaceDesc leaves ddsCaps as it was ...
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <unordered_set>
#include <cmath>
#include <QElapsedTimer>
#include <QThread>
#include <QUuid>
#include <QPointer>

extern "C" void vb_err_clear_pending(void);
typedef vb_i32 DXHR;
#define DX_OK            ((DXHR)0)
#define DXE_NOTIMPL      ((DXHR)0x80004001)   /* DDERR_UNSUPPORTED: VB's 445 */
#define DXE_NOINTERFACE  ((DXHR)0x80004002)
#define DXE_FAIL         ((DXHR)0x80004005)   /* DDERR_GENERIC */
#define DXE_OUTOFMEMORY  ((DXHR)0x8007000E)
#define DXE_INVALIDARG   ((DXHR)0x80070057)   /* DDERR_INVALIDPARAMS: VB's 5 */
#define DDHR(c)          ((DXHR)(0x88760000u | (c)))
#define DDERR_INVALIDOBJECT            DDHR(130)
#define DDERR_INVALIDPIXELFORMAT       DDHR(145)
#define DDERR_INVALIDRECT              DDHR(150)
#define DDERR_INVALIDMODE              DDHR(180)
#define DDERR_NOCOOPERATIVELEVELSET    DDHR(212)
#define DDERR_NOCOLORKEY               DDHR(215)
#define DDERR_NOEXCLUSIVEMODE          DDHR(225)
#define DDERR_NOTFOUND                 DDHR(255)
#define DDERR_SURFACELOST              DDHR(450)
#define DDERR_PRIMARYSURFACEALREADYEXISTS DDHR(564)
#define DDERR_NOCLIPPERATTACHED        DDHR(568)
#define DDERR_NOTFLIPPABLE             DDHR(582)
#define DDERR_NOTLOCKED                DDHR(584)
#define DDERR_NOPALETTEATTACHED        DDHR(572)

/* an interface pointer: ours (owner: the object) or one of the program's objects given to a member (foreign: a
   DirectXEvent of Implements, a StdFont) */
struct dxif { void *const *vtbl; vbobj owner; vb_i32 refs; vb_i32 foreign; };
struct DxImpl { virtual ~DxImpl() {} };
/* more: the other interfaces of the object (the comvts of its class after the first: the Direct3DRMVisual of a
   frame, the DirectDraw4 of a DirectDraw7 ...), the same object behind them */
#define DX_MORE 3
struct dxobj { vbobjh h; dxif itf; DxImpl *impl; dxif more[DX_MORE]; };

static void dx_clear(vbobj o);
static std::unordered_set<const dxif *> dx_live;  /* our interface pointers */
static DXHR dx_notimpl(const char *what)
{
    if (getenv("VBRT_TRACE")) fprintf(stderr, "dx: %s is not implemented\n", what);
    return DXE_NOTIMPL;
}
[[maybe_unused]] static DXHR VB_STDCALL dx_badslot(void *) { return DXE_NOTIMPL; }
static DXHR VB_STDCALL dx_qi(dxif *self, const void *riid, void **pv);
static vb_u32 VB_STDCALL dx_addref(dxif *self);
static vb_u32 VB_STDCALL dx_release(dxif *self);

#define DXM(i, m) static DXHR VB_STDCALL dxm_##i##_##m
#include "dx_gen.inc"

/* ---------------------------------------------------------------- objects */
static dxobj *dx_obj(dxif *p) { return p && !p->foreign ? (dxobj *)p->owner : nullptr; }
template <class T> static T *dx_impl(dxif *p)
{
    dxobj *o = dx_obj(p);
    return o ? dynamic_cast<T *>(o->impl) : nullptr;
}
static dxif *dx_if(vbobj o) { o = vb_oid(o); return o ? &((dxobj *)o)->itf : nullptr; }
static bool dx_ours(vbobj o) { o = vb_oid(o); return o && o->cls->clear == dx_clear; }
static int dx_iface_index(const char *name);
/* a new object of the interface name, its impl; a counted reference (what a member leaves in an [out] parameter) */
static dxif *dx_new(const char *iface, DxImpl *impl);
static void dx_keep(dxif *p) { if (p) dx_addref(p); }
static void dx_drop(dxif **p) { if (*p) { dxif *q = *p; *p = nullptr; dx_release(q); } }
/* what a member left in an [out] object parameter: the object, a temporary reference of the statement */
static vbobj dx_take(dxif *p)
{
    if (!p) return nullptr;
    vbobj o = p->owner;
    vb_oaddref(o);
    dx_release(p);
    return vb_otmp(o);
}
/* an object argument of a thunk: ours, or a wrapper of the program's object (released by dx_unarg) */
static dxif *dx_foreign(vbobj o)
{
    dxif *w = new dxif{ nullptr, o, 1, 1 };
    static void *const fvt[] = { (void *)dx_qi, (void *)dx_addref, (void *)dx_release };
    w->vtbl = fvt;
    vb_oaddref(o);
    return w;
}
/* an object of a private class (a class of a Standard EXE: no form, not exposed) that Implements an interface of the
   type library: VB6 refuses to pass it out of the program (error 98, VB6 oracle DEV-20 rd46) */
static bool dx_private_sink(vbobj o, const char *iid)
{
    if (!iid || (strcasecmp(iid, "{F9DCCD1D-E6B9-45ED-B3E2-C32414C71FA4}") &&     /* DirectPlay8Event */
                 strcasecmp(iid, "{F794A01F-2A0D-46A8-9CEF-D5678A413BEF}") &&     /* DirectPlay8LobbyEvent */
                 strcasecmp(iid, "{26AE5141-8010-46EA-861C-F9FC0F8B61D9}")))      /* DirectPlayVoiceEvent8 */
        return false;                   /* (the sinks of DirectX 7 and of the other parts: no oracle of a class) */
    return o->cls->comvts && !o->cls->form && !o->cls->progid;
}
static dxif *dx_arg(vbvar v, const char *iid)
{
    if (v.vt != VT_DISPATCH || !v.u.o) return nullptr;
    vbobj o = vb_oid(v.u.o);
    if (dx_ours(o)) return dx_if(o);
    if (dx_private_sink(o, iid)) { vb_raise(98); return nullptr; }
    return dx_foreign(o);
}
static void dx_unarg(dxif *p) { if (p && p->foreign) dx_release(p); }

/* the interface pointer of the object for an iid (the comvts of its class: the first, or one of more); null: none */
static dxif *dx_iface_of(vbobj o, const char *iid)
{
    const vb_comvt *const *cvs = o->cls->comvts;
    for (int i = 0; cvs && cvs[i] && i <= DX_MORE; i++)
        if (!strcasecmp(iid, cvs[i]->iid)) return i ? &((dxobj *)o)->more[i - 1] : &((dxobj *)o)->itf;
    return nullptr;
}
static DXHR VB_STDCALL dx_qi(dxif *self, const void *riid, void **pv)
{
    static const unsigned char unk[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46 };
    *pv = nullptr;
    if (!memcmp(riid, unk, 16)) { *pv = self; dx_addref(self); return DX_OK; }
    if (!self->foreign) {                         /* the interfaces of the class */
        const unsigned char *g = (const unsigned char *)riid;
        char s[40];
        snprintf(s, sizeof s, "{%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X}", g[3], g[2], g[1],
                 g[0], g[5], g[4], g[7], g[6], g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
        if (dxif *p = dx_iface_of(self->owner, s)) { *pv = p; dx_addref(p); return DX_OK; }
    }
    return DXE_NOINTERFACE;
}
static vb_u32 VB_STDCALL dx_addref(dxif *self)
{
    if (self->foreign) return (vb_u32)++self->refs;
    vb_oaddref(self->owner);
    return (vb_u32)self->owner->refs;
}
static vb_u32 VB_STDCALL dx_release(dxif *self)
{
    if (self->foreign) {
        vb_i32 n = --self->refs;
        if (n <= 0) { vb_orelease(self->owner); delete self; return 0; }
        return (vb_u32)n;
    }
    vb_i32 n = self->owner->refs - 1;
    vb_orelease(self->owner);
    return (vb_u32)(n < 0 ? 0 : n);
}
static void dx_clear(vbobj o)
{
    dxobj *d = (dxobj *)o;
    dx_live.erase(&d->itf);
    for (int k = 0; k < DX_MORE; k++) dx_live.erase(&d->more[k]);
    DxImpl *i = d->impl;
    d->impl = nullptr;
    delete i;
}

/* the hooks of com.c: the interface pointer of one of ours, the object of one */
static bool dx_callback_iid(const char *iid);
#ifndef _WIN32
static void *shimg_iface(vbobj o, const char *iid);              /* (shellimg.inc: the shell's image objects, Linux) */
static vbobj shimg_object(void *p);
static bool shimg_ours_any(vbobj o);
#endif
#if !defined(_WIN32) || defined(_WIN64)
static void *d3_hook_iface(vbobj o, const char *iid);             /* (d3d11.inc: Direct3D 11 on Linux, Phase 58; 64-bit */
static vbobj d3_hook_object(void *p);                             /*  Windows, Phase 58b) */
static bool d3_ours(vbobj o);
#endif
static void *dx_hook_iface(vbobj o, const char *iid)
{
    o = vb_oid(o);
    if (!o) return nullptr;
#ifndef _WIN32
    if (void *q = shimg_iface(o, iid)) return q;
#endif
#if !defined(_WIN32) || defined(_WIN64)
    if (d3_ours(o)) return d3_hook_iface(o, iid);
#endif
    if (dx_ours(o)) {
        if (!iid || !*iid || !strcasecmp(iid, "{00000000-0000-0000-C000-000000000046}") ||
            !strcasecmp(iid, "{00020400-0000-0000-C000-000000000046}"))   /* (As Object: IDispatch) */
            return &((dxobj *)o)->itf;
        return dx_iface_of(o, iid);
    }
    /* an object of the program as the interface of a callback (DirectXEvent, IFont): a wrapper (vb_com_unk_of
       counts it, vb_com_unref lets it go) */
    if (iid && (!strcasecmp(iid, "{FAFA35B0-8B72-11D2-90B2-00C04FC2C602}") ||   /* DirectXEvent */
                !strcasecmp(iid, "{BEF6E002-A874-101A-8BBA-00AA00300CAB}") ||   /* IFont (a StdFont) */
                !strcasecmp(iid, "{00020400-0000-0000-C000-000000000046}") ||   /* As Object (an argument of a callback) */
                !strcasecmp(iid, "{F9DCCD1D-E6B9-45ED-B3E2-C32414C71FA4}") ||   /* DirectPlay8Event */
                !strcasecmp(iid, "{F794A01F-2A0D-46A8-9CEF-D5678A413BEF}") ||   /* DirectPlay8LobbyEvent */
                !strcasecmp(iid, "{26AE5141-8010-46EA-861C-F9FC0F8B61D9}") ||   /* DirectPlayVoiceEvent8 */
                !strcasecmp(iid, "{00000122-0000-0000-C000-000000000046}") ||   /* IDropTarget (RegisterDragDrop, 20.20.7) */
                !strcasecmp(iid, "{00000121-0000-0000-C000-000000000046}") ||   /* IDropSource */
                dx_callback_iid(iid))) {                                      /* the callbacks of Direct3DRM */
        if (dx_private_sink(o, iid)) {
            vb_raise(98);
            return nullptr;
        }
        dxif *w = dx_foreign(o);
        w->refs = 0;
        return w;
    }
    return nullptr;
}
static vbobj dx_hook_object(void *p)
{
#ifndef _WIN32
    if (vbobj s = shimg_object(p)) return s;
#endif
#if !defined(_WIN32) || defined(_WIN64)
    if (vbobj s = d3_hook_object(p)) return s;
#endif
    if (!p || !dx_live.count((const dxif *)p)) return nullptr;
    vbobj o = ((dxif *)p)->owner;
    return o;                                   /* (the reference the member counted for its caller) */
}
#ifndef _WIN32
static int dx_hook_ours(vbobj o) { return dx_ours(o) || shimg_ours_any(o) || d3_ours(o); }
#elif defined(_WIN64)
static int dx_hook_ours(vbobj o) { return dx_ours(o) || d3_ours(o); }
#else
static int dx_hook_ours(vbobj o) { return dx_ours(o); }
#endif
static const vb_ownif_ops dx_ownif_ops = { dx_hook_iface, dx_hook_object, dx_hook_ours };
static void dx_ownif_on(void) { vb_ownif = &dx_ownif_ops; }   /* (the image lists of winapi_ext.inc: their vtables) */

/* ---------------------------------------------------------------- common helpers */
static QString dx_str(const vb_wchar *b)
{
    if (!b) return QString();
    int n = 0;
    while (b[n]) n++;
    return QString::fromUtf16((const char16_t *)b, n);
}
static vb_wchar *dx_bstr(const QString &s)
{
    vb_i32 mk = vb_mark();
    vbs v = vs(s);
    void *b = vb_com_bstr_make(&v);
    vb_release(mk);
    return (vb_wchar *)b;
}
static QElapsedTimer dx_clock;
static vb_i32 dx_ticks()
{
#ifdef _WIN32
    return (vb_i32)GetTickCount();
#else
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (vb_i32)((vb_i64)ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
#endif
}

#include "dx_misc.inc"
#include "dx_draw.inc"
#include "dx_sound.inc"
#include "dx_input.inc"
#include "dx_music.inc"
#include "dx_tab.inc"
#include "dx_rm.inc"
#include "dx_rmr.inc"
#include "dx_rmx.inc"
#include "dx_im.inc"
#include "dx8.inc"

static int dx_iface_index(const char *name)
{
    for (size_t i = 0; i < sizeof dx_ifaces / sizeof dx_ifaces[0]; i++) if (!strcmp(dx_ifaces[i].name, name)) return (int)i;
    return -1;
}
static dxif *dx_new(const char *iface, DxImpl *impl)
{
    int i = dx_iface_index(iface);
    if (i < 0) { delete impl; return nullptr; }
    vbobj o = vb_onew(dx_ifaces[i].cls);       /* (a temporary reference of the statement) */
    if (!o) { delete impl; return nullptr; }
    dxobj *d = (dxobj *)o;
    d->itf.vtbl = dx_ifaces[i].vtbl;
    d->itf.owner = o;
    d->impl = impl;
    dx_live.insert(&d->itf);
    const vb_comvt *const *cvs = dx_ifaces[i].cls->comvts;
    for (int k = 0; k < DX_MORE && cvs && cvs[0] && cvs[k + 1]; k++) {
        d->more[k] = dxif{ cvs[k + 1]->vtbl, o, 0, 0 };
        dx_live.insert(&d->more[k]);
    }
    vb_oaddref(o);                              /* the reference of the caller */
    return &d->itf;
}

/* DxVBLib.DirectX7: New DirectX7 (cgen.OWN_COCLASSES) */
static void dx7_init(vbobj o)
{
    ensure_app();
    dxobj *d = (dxobj *)o;
    d->itf.vtbl = dxvt_IDirectX7;
    d->itf.owner = o;
    d->impl = new DxX7;
    dx_live.insert(&d->itf);
}
extern "C" const vb_class *vb_dx_class(void)
{
    static vb_class c;
    if (!c.name) {
        c = dxcls_IDirectX7;
        c.init = dx7_init;
        vb_ownif = &dx_ownif_ops;
    }
    return &c;
}
