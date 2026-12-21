/* d3d11.inc - Direct3D 11 on Linux (Phase 58; part of vbforms.cpp): d3d11.dll, dxgi.dll and d3dcompiler_47.dll of
 * the Declares and of wqweto's type library VBD3D11 ("DirectX 11 for VB6") go to DXVK-native (libdxvk_d3d11.so.0,
 * libdxvk_dxgi.so.0: Direct3D 11 and DXGI over Vulkan, zlib license) and to vkd3d's HLSL compiler
 * (libvkd3d-utils.so.1 with libvkd3d-shader.so.1, LGPL-2.1-or-later), loaded when a program first calls them.
 *
 * The program is a VB6 program: its pointers, SIZE_T and HWND are Longs, its records have the 32-bit layout of the
 * type library, its VarPtr numbers stand for addresses (dll.c). DXVK's objects are 64-bit COM objects. So each native
 * object the program gets is an object of the runtime (d3w) with vtables of our own, one for each interface of the
 * type library (d3d11_tab.inc, made by d3d11gen.py from vbd3d11.idl and the headers of DXVK): slot k takes the
 * arguments as dll.c passes them to a vtable (vb_com_vtthis) and calls the slot of the same member of the native
 * object - our interface pointers unwrapped, the objects it gives wrapped (one object of ours for one native object:
 * Is and the reference counts as VB6 sees them), VarPtr numbers made addresses, and the records with pointers, SIZE_T
 * or wide strings (D3D11_SUBRESOURCE_DATA, D3D11_INPUT_ELEMENT_DESC, D3D11_MAPPED_SUBRESOURCE, DXGI_ADAPTER_DESC,
 * DXGI_SWAP_CHAIN_DESC ...) converted both ways by the members written here (D3W). An address a member gives (Map's
 * pData, a blob's GetBufferPointer) becomes a number of the map, so CopyMemory ByVal pData ... works as in VB6.
 *
 * The window: the HWND the program gives (Me.hWnd, Picture1.hWnd) is LinBASIC's window. Its client area gets a native
 * child window of its own (D3dSurf: an X11 window; on Wayland a surface of the runtime's own, a subsurface of the
 * window's - d3wl_*), which the swap chain of DXVK presents into (dxvk_xcb_window / dxvk_wayland_window, DXVK's
 * native WSI); it follows the size of the client area, and the mouse goes through it to the form. Before it goes
 * away, the presents DXVK still has are made (d3_win_dying). HLSL: D3DCompileFromFile / D3DCompile with vkd3d
 * (shader model 2 to 5.1), the standard include handler as Windows has it (relative to the file that includes).
 *
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <dlfcn.h>
#include <climits>
#include <unordered_map>
#include <QtGui/qguiapplication_platform.h>

#define D3_MAXARR 128                   /* (D3D11: 128 shader resource views, 16 buffers / samplers, 8 render targets) */
#define D3_MAXIF 24
struct d3w;
/* an interface pointer the program holds: our vtable, the object, the native interface of the same IID */
struct d3if { void *const *vtbl; d3w *w; void *nat; const unsigned char *guid; };
struct d3ifdef { const char *name; const char *iid; const unsigned char *guid; void *const *vtbl; int nslots; };
/* an object: the native object (its IUnknown), the interfaces given out; a blob of HLSL (own: its bytes, copied from
   vkd3d's, whose COM is that of Windows - ms_abi) has no native object */
struct d3w { vbobjh h; void *unk; d3if *ifs[D3_MAXIF]; int nifs; QByteArray *own; };

static std::unordered_map<void *, d3w *> d3_objs;     /* native IUnknown -> its object */
static std::unordered_set<const d3if *> d3_live;      /* our interface pointers */
static const unsigned char d3_iid_unknown[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46 };

/* the native slots of IUnknown */
static vb_i32 d3n_qi(void *p, const void *iid, void **out)
{
    *out = nullptr;
    return p ? ((vb_i32 (*)(void *, const void *, void **))(*(void ***)p)[0])(p, iid, out) : (vb_i32)0x80004003;
}
static void d3n_addref(void *p) { if (p) ((vb_u32 (*)(void *))(*(void ***)p)[1])(p); }
static void d3n_release(void *p) { if (p) ((vb_u32 (*)(void *))(*(void ***)p)[2])(p); }

#define D3_S_OK            ((vb_i32)0)
#define D3_E_NOTIMPL       ((vb_i32)0x80004001)
#define D3_E_NOINTERFACE   ((vb_i32)0x80004002)
#define D3_E_POINTER       ((vb_i32)0x80004003)
#define D3_E_FAIL          ((vb_i32)0x80004005)
#define D3_E_OUTOFMEMORY   ((vb_i32)0x8007000E)
#define D3_E_INVALIDARG    ((vb_i32)0x80070057)
#define D3_DXGI_INVALID_CALL      ((vb_i32)0x887A0001)
#define D3_DXGI_UNSUPPORTED       ((vb_i32)0x887A0004)

#include "d3d11_ids.inc"

/* ---------------------------------------------------------------- the libraries */
static void *d3_lib_d3d11, *d3_lib_dxgi, *d3_lib_utils;
static bool d3_trace() { static int t = -1; if (t < 0) t = getenv("VBRT_TRACE") ? 1 : 0; return t; }
/* a library of the runtime's Direct3D: LINBASIC_D3D11 (a folder), the program's folder and its lib/ (lbvc --package
   puts them there), the AppImage of LinBASIC Studio (the IDE runs the program: $APPDIR/usr/lib), the cache
   packaging/build-d3d11.sh builds them into (LINBASIC_D3D11_CACHE, ~/.cache/linbasic-studio/d3d11: LinBASIC Studio
   from its sources), then the system's */
static void *d3_open(const char *soname)
{
    char exe[1024] = { 0 };
    ssize_t en = readlink("/proc/self/exe", exe, sizeof exe - 1);
    exe[en > 0 ? en : 0] = 0;
    if (char *sl = strrchr(exe, '/')) *sl = 0;
    QStringList tries;
    if (const char *e = getenv("LINBASIC_D3D11")) if (*e) tries << QString::fromLocal8Bit(e) + "/" + soname;
    if (exe[0]) tries << QString::fromLocal8Bit(exe) + "/" + soname << QString::fromLocal8Bit(exe) + "/lib/" + soname;
    if (const char *a = getenv("APPDIR")) if (*a) tries << QString::fromLocal8Bit(a) + "/usr/lib/" + soname;
    {
        QString cache;
        if (const char *c = getenv("LINBASIC_D3D11_CACHE")) cache = QString::fromLocal8Bit(c);
        else if (const char *x = getenv("XDG_CACHE_HOME")) { if (*x) cache = QString::fromLocal8Bit(x) + "/linbasic-studio/d3d11"; }
        if (cache.isEmpty()) cache = QDir::homePath() + "/.cache/linbasic-studio/d3d11";
        tries << cache + "/lib/" + soname;
    }
    for (const QString &t : tries) {
        if (!QFileInfo::exists(t)) continue;
        if (void *h = dlopen(t.toLocal8Bit().constData(), RTLD_NOW | RTLD_LOCAL)) {
            if (d3_trace()) fprintf(stderr, "d3d11: %s\n", t.toLocal8Bit().constData());
            return h;
        }
        if (d3_trace()) fprintf(stderr, "d3d11: %s: %s\n", t.toLocal8Bit().constData(), dlerror());
    }
    void *h = dlopen(soname, RTLD_NOW | RTLD_LOCAL);
    if (d3_trace()) fprintf(stderr, "d3d11: %s %s\n", soname, h ? "(the system's)" : dlerror());
    return h;
}
/* DXVK: the window system of its swap chains (our windows are Qt's: X11 or Wayland), no log of its own unless the
   user asks for one (DXVK_LOG_LEVEL); dxgi first (libdxvk_d3d11 needs it by its soname) */
static bool d3_load()
{
    static int tried;
    if (tried) return d3_lib_d3d11 != nullptr;
    tried = 1;
    const QString pf = QGuiApplication::platformName();
    setenv("DXVK_WSI_DRIVER", pf.startsWith("wayland") ? "Wayland" : "XCB", 0);
    setenv("DXVK_LOG_LEVEL", "none", 0);
    setenv("DXVK_LOG_PATH", "none", 0);
    d3_lib_dxgi = d3_open("libdxvk_dxgi.so.0");
    d3_lib_d3d11 = d3_lib_dxgi ? d3_open("libdxvk_d3d11.so.0") : nullptr;
    return d3_lib_d3d11 != nullptr;
}
static bool d3_load_compiler()
{
    static int tried;
    if (tried) return d3_lib_utils != nullptr;
    tried = 1;
    if (void *s = d3_open("libvkd3d-shader.so.1")) {   /* (its soname for libvkd3d-utils, and libvkd3d.so.1's) */
        (void)s;
        d3_open("libvkd3d.so.1");
        d3_lib_utils = d3_open("libvkd3d-utils.so.1");
    }
    return d3_lib_utils != nullptr;
}
static void *d3_sym(void *lib, const char *name) { return lib ? dlsym(lib, name) : nullptr; }

/* ---------------------------------------------------------------- objects */
static vb_i32 VB_STDCALL d3_qi(d3if *self, const void *riid, void **pv);
static vb_u32 VB_STDCALL d3_addref(d3if *self);
static vb_u32 VB_STDCALL d3_release(d3if *self);
static const d3ifdef *d3_def_of(const unsigned char *guid);
static void d3_chain_forget(void *unk);
static void d3_clear(vbobj o)
{
    d3w *w = (d3w *)o;
    if (w->unk) d3_chain_forget(w->unk);
    for (int i = 0; i < w->nifs; i++) {
        d3_live.erase(w->ifs[i]);
        d3n_release(w->ifs[i]->nat);
        delete w->ifs[i];
    }
    w->nifs = 0;
    delete w->own;
    w->own = nullptr;
    if (w->unk) {
        auto it = d3_objs.find(w->unk);
        if (it != d3_objs.end() && it->second == w) d3_objs.erase(it);
        d3n_release(w->unk);
        w->unk = nullptr;
    }
}
/* TypeName: "Unknown", as VB6 says of an object without IDispatch */
static const vb_class d3_class = { "Unknown", (vb_i32)sizeof(d3w), 0, 0, d3_clear, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static bool d3_ours(vbobj o) { o = vb_oid(o); return o && o->cls == &d3_class; }

/* the interface pointer of an object for an IID: made the first time (the native object asked for it), or 0 */
static d3if *d3_if_for(d3w *w, const unsigned char *guid, void *have)
{
    if (!guid) guid = d3_iid_unknown;
    for (int i = 0; i < w->nifs; i++) if (!memcmp(w->ifs[i]->guid, guid, 16)) return w->ifs[i];
    if (w->nifs == D3_MAXIF) return nullptr;
    void *nat = nullptr;
    if (have) { nat = have; d3n_addref(have); }
    else if (w->unk) { if (d3n_qi(w->unk, guid, &nat) < 0 || !nat) return nullptr; }
    else if (!w->own || (memcmp(guid, d3_iid_unknown, 16) && memcmp(guid, d3guid_ID3D10Blob, 16))) return nullptr;
    const d3ifdef *def = d3_def_of(guid);
    d3if *f = new d3if{ def ? def->vtbl : d3_def_of(d3_iid_unknown)->vtbl, w, nat, def ? def->guid : d3_iid_unknown };
    if (!def) {                                 /* (an interface the type library has not: kept under its IID) */
        unsigned char *g = new unsigned char[16];
        memcpy(g, guid, 16);
        f->guid = g;
    }
    w->ifs[w->nifs++] = f;
    d3_live.insert(f);
    return f;
}
static void d3_ownif_on();
/* a native interface pointer a member gave (its reference is ours): the interface of our object for guid, with a
   counted reference of the caller (what a member leaves in an [out] parameter) */
static d3if *d3_wrap(void *nat, const unsigned char *guid)
{
    if (!nat) return nullptr;
    void *unk = nullptr;
    if (d3n_qi(nat, d3_iid_unknown, &unk) < 0 || !unk) { unk = nat; d3n_addref(nat); }
    d3w *w;
    auto it = d3_objs.find(unk);
    if (it != d3_objs.end()) {
        w = it->second;
        d3n_release(unk);
        vb_oaddref(&w->h);
    } else {
        vbobj o = vb_onew(&d3_class);           /* (a temporary reference of the statement) */
        if (!o) { d3n_release(unk); d3n_release(nat); return nullptr; }
        w = (d3w *)o;
        w->unk = unk;
        d3_objs[unk] = w;
        vb_oaddref(o);                          /* the reference of the caller */
        d3_ownif_on();
    }
    /* (the pointer as the member typed it is the interface: also when its QueryInterface would not give it) */
    d3if *f = d3_if_for(w, guid, nullptr);
    if (!f) f = d3_if_for(w, guid, nat);
    d3n_release(nat);
    if (!f) { vb_orelease(&w->h); return nullptr; }
    return f;
}
static d3w *d3_of(const void *p) { return p && d3_live.count((const d3if *)p) ? ((const d3if *)p)->w : nullptr; }
/* an object of the program's (a variable of ours, or one of DirectX 7 ...) as the native interface guid: 0 when it is
   Nothing or not one of ours */
static void *d3_obj_as(vbobj o, const unsigned char *guid)
{
    o = vb_oid(o);
    if (!o || !d3_ours(o)) return nullptr;
    d3if *f = d3_if_for((d3w *)o, guid, nullptr);
    return f ? f->nat : nullptr;
}
/* an interface pointer the program passed (vb_com_unk_of: ours) as the native interface guid */
static void *d3_in(d3if *p, const unsigned char *guid)
{
    d3w *w = d3_of(p);
    if (!w) return nullptr;
    if (!guid || !memcmp(p->guid, guid, 16)) return p->nat;
    d3if *f = d3_if_for(w, guid, nullptr);
    return f ? f->nat : p->nat;
}
/* a number of the program as an address: a VarPtr / StrPtr number of the map, else the address itself (a Type of
   dll.c, the variable of an [out, retval]) */
static void *d3_ptr(vb_i64 v)
{
    if (!v) return nullptr;
    if ((vb_u64)v < 0x100000000ull) { if (void *r = vb_ptr_try(v, 1)) return r; }
    return (void *)(intptr_t)v;
}
static vb_i64 d3_cnt(vb_i64 p) { const vb_u32 *q = (const vb_u32 *)d3_ptr(p); return q ? *q : 0; }
/* an [out, retval] object: the native object it gave, wrapped, into the program's pointer (vb_com_from_unk) */
static void d3_ret(vb_i64 out, void *nat, const unsigned char *guid)
{
    void **o = (void **)d3_ptr(out);
    if (o) *o = nat ? d3_wrap(nat, guid) : nullptr;
    else d3n_release(nat);
}
/* the objects of an array of the program (vbobj *: dll.c passes object variables ByRef as they are to our vtables)
   as native pointers; 0 for no array */
static void **d3_arr_in(vb_i64 v, vb_i64 n, const unsigned char *guid, void **buf)
{
    vbobj *a = (vbobj *)d3_ptr(v);
    if (!a) return nullptr;
    if (n > D3_MAXARR) n = D3_MAXARR;
    for (vb_i64 i = 0; i < n; i++) buf[i] = d3_obj_as(a[i], guid);
    return buf;
}
static void **d3_arr_outp(vb_i64 v, vb_i64 n, void **buf)
{
    (void)n;
    if (!d3_ptr(v)) return nullptr;
    memset(buf, 0, sizeof(void *) * D3_MAXARR);
    return buf;
}
/* the objects a member put into an [out] array: into the program's object variables */
static void d3_set_obj(vbobj *var, void *nat, const unsigned char *guid)
{
    d3if *f = nat ? d3_wrap(nat, guid) : nullptr;
    vb_oset(var, f ? &f->w->h : nullptr);
    if (f) vb_orelease(&f->w->h);
}
static void d3_arr_out(vb_i64 v, vb_i64 n, void **buf, const unsigned char *guid)
{
    vbobj *a = (vbobj *)d3_ptr(v);
    if (!a) return;
    if (n > D3_MAXARR) n = D3_MAXARR;
    for (vb_i64 i = 0; i < n; i++) d3_set_obj(&a[i], buf[i], guid);
}

/* IUnknown of our interfaces: the reference count of the object of the program (as DirectX 7's objects of dx.inc) */
static vb_i32 VB_STDCALL d3_qi(d3if *self, const void *riid, void **pv)
{
    if (!pv) return D3_E_POINTER;
    *pv = nullptr;
    d3w *w = d3_of(self);
    if (!w) return D3_E_NOINTERFACE;
    d3if *f = d3_if_for(w, (const unsigned char *)riid, nullptr);
    if (!f) return D3_E_NOINTERFACE;
    vb_oaddref(&w->h);
    *pv = f;
    return D3_S_OK;
}
static vb_u32 VB_STDCALL d3_addref(d3if *self)
{
    d3w *w = d3_of(self);
    if (!w) return 0;
    vb_oaddref(&w->h);
    return (vb_u32)w->h.refs;
}
static vb_u32 VB_STDCALL d3_release(d3if *self)
{
    d3w *w = d3_of(self);
    if (!w) return 0;
    vb_i32 n = w->h.refs - 1;
    vb_orelease(&w->h);
    return (vb_u32)(n < 0 ? 0 : n);
}
/* an object of the runtime's Direct3D into the [out] argument of a procedure of the runtime (D3D11CreateDevice,
   D3DCompileFromFile): its ObjPtr number, the reference the variable takes (dll.c sets it without AddRef, as VB6) */
static void d3_out_obj(vb_dllarg *a, d3if *f)
{
    vb_i32 n = f ? vb_objptr(&f->w->h, nullptr) : 0;
    if (a->kind == VBD_OREF && a->p) {          /* (a variable of the program itself) */
        vb_oset((vbobj *)a->p, f ? &f->w->h : nullptr);
        if (f) vb_orelease(&f->w->h);
        return;
    }
    void *pp = vb_dllarg_ptr(a, 4);
    if (pp) memcpy(pp, &n, 4);
    else if (f) vb_orelease(&f->w->h);
}

/* ---------------------------------------------------------------- the windows of the swap chains
 * DXVK's native window system takes for an HWND a pointer to one of these (its include/native/wsi): the X11 window or
 * the Wayland surface, its size in pixels, and whether it is minimized (no present then). They are never freed: a swap
 * chain keeps its pointer after its window is gone (dead: Present does nothing then). */
struct d3_xcb_window { void *connection; uint32_t window, width, height, minimized; };
struct d3_wl_window { void *display, *surface; uint32_t width, height, minimized; };
class D3dSurf;
struct d3_win { d3_xcb_window xw; d3_wl_window ww; bool wl; bool dead; vb_i32 hwnd; QPointer<D3dSurf> surf;
                void *wsub = nullptr, *wparent = nullptr;   /* Wayland: our subsurface, the window's surface it is of */
                int wx = INT_MIN, wy = INT_MIN; bool wre = false;   /* (its place; a new one wanted: Qt's surface went) */
                void *dxvk() { return wl ? (void *)&ww : (void *)&xw; } };
QT_BEGIN_NAMESPACE
/* (Qt 6's QPlatformNativeInterface: its first virtual members, as qpa/qplatformnativeinterface.h declares them - the
   Wayland display and surface of a window, which Qt 6.4 has no public interface for) */
class QPlatformNativeInterface : public QObject {
public:
    virtual void *nativeResourceForIntegration(const QByteArray &resource);
    virtual void *nativeResourceForContext(const QByteArray &resource, void *context);
    virtual void *nativeResourceForScreen(const QByteArray &resource, QScreen *screen);
    virtual void *nativeResourceForWindow(const QByteArray &resource, QWindow *window);
};
QT_END_NAMESPACE

/* Wayland: a surface of our own (libwayland-client's, loaded when needed) that DXVK presents into, a subsurface of
   the window's. QtWayland destroys the surface of a window when it is hidden or goes away, which a swap chain cannot
   follow (the client's next present into it is a fatal error of the protocol: "invalid object"); ours lives as long
   as a swap chain may present into it - a subsurface of the window's surface again when the window is shown again,
   none while it is hidden (DXVK sees the window minimized: no present, DXGI_STATUS_OCCLUDED) - and it takes no input
   (the mouse goes to the form under it) */
struct d3_wlif { const char *name; int version; };     /* (the first members of libwayland's struct wl_interface) */
static struct {
    bool tried, ok;
    void *(*marshal)(void *proxy, uint32_t opcode, const void *iface, uint32_t version, uint32_t flags, ...);
    uint32_t (*version)(void *proxy);
    int (*add_listener)(void *proxy, void (**impl)(void), void *data);
    void (*destroy)(void *proxy);
    void *(*create_queue)(void *display);
    void (*queue_destroy)(void *q);
    void *(*wrapper)(void *proxy);
    void (*wrapper_destroy)(void *w);
    void (*set_queue)(void *proxy, void *q);
    int (*roundtrip_queue)(void *display, void *q);
    int (*flush)(void *display);
    const d3_wlif *registry_if, *surface_if, *region_if, *subcompositor_if, *subsurface_if;
    void *subcompositor;
} d3wl;
#define D3WL_DESTROY 1u                         /* (WL_MARSHAL_FLAG_DESTROY) */
static void d3wl_global(void *, void *registry, uint32_t name, const char *iface, uint32_t version)
{
    if (!strcmp(iface, "wl_subcompositor") && !d3wl.subcompositor && version >= 1)
        d3wl.subcompositor = d3wl.marshal(registry, 0 /* bind */, d3wl.subcompositor_if, 1, 0, name,
                                          d3wl.subcompositor_if->name, 1u, nullptr);
}
static void d3wl_global_remove(void *, void *, uint32_t) {}
static bool d3wl_init(void *display)
{
    if (d3wl.tried) return d3wl.ok;
    d3wl.tried = true;
    void *h = dlopen("libwayland-client.so.0", RTLD_NOW | RTLD_GLOBAL);
    if (!h) return false;
#define D3WL_SYM(f, n) *(void **)&d3wl.f = dlsym(h, n)
    D3WL_SYM(marshal, "wl_proxy_marshal_flags"); D3WL_SYM(version, "wl_proxy_get_version");
    D3WL_SYM(add_listener, "wl_proxy_add_listener"); D3WL_SYM(destroy, "wl_proxy_destroy");
    D3WL_SYM(create_queue, "wl_display_create_queue"); D3WL_SYM(queue_destroy, "wl_event_queue_destroy");
    D3WL_SYM(wrapper, "wl_proxy_create_wrapper"); D3WL_SYM(wrapper_destroy, "wl_proxy_wrapper_destroy");
    D3WL_SYM(set_queue, "wl_proxy_set_queue"); D3WL_SYM(roundtrip_queue, "wl_display_roundtrip_queue");
    D3WL_SYM(flush, "wl_display_flush");
    D3WL_SYM(registry_if, "wl_registry_interface"); D3WL_SYM(surface_if, "wl_surface_interface");
    D3WL_SYM(region_if, "wl_region_interface"); D3WL_SYM(subcompositor_if, "wl_subcompositor_interface");
    D3WL_SYM(subsurface_if, "wl_subsurface_interface");
#undef D3WL_SYM
    if (!d3wl.marshal || !d3wl.version || !d3wl.add_listener || !d3wl.destroy || !d3wl.create_queue || !d3wl.queue_destroy ||
        !d3wl.wrapper || !d3wl.wrapper_destroy || !d3wl.set_queue || !d3wl.roundtrip_queue || !d3wl.flush ||
        !d3wl.registry_if || !d3wl.surface_if || !d3wl.region_if || !d3wl.subcompositor_if || !d3wl.subsurface_if)
        return false;
    /* wl_subcompositor (Qt has it, but does not give it): bound through a registry on a queue of our own */
    void *q = d3wl.create_queue(display), *dw = q ? d3wl.wrapper(display) : nullptr;
    if (!dw) { if (q) d3wl.queue_destroy(q); return false; }
    d3wl.set_queue(dw, q);
    void *reg = d3wl.marshal(dw, 1 /* wl_display.get_registry */, d3wl.registry_if, d3wl.version(dw), 0, nullptr);
    static void (*listener[2])(void) = { (void (*)(void))d3wl_global, (void (*)(void))d3wl_global_remove };
    if (reg) { d3wl.add_listener(reg, listener, nullptr); d3wl.roundtrip_queue(display, q); }
    if (d3wl.subcompositor) d3wl.set_queue(d3wl.subcompositor, nullptr);   /* (Qt's queue from now on) */
    if (reg) d3wl.destroy(reg);
    d3wl.wrapper_destroy(dw);
    d3wl.queue_destroy(q);
    d3wl.ok = d3wl.subcompositor != nullptr;
    return d3wl.ok;
}
/* our surface (no input) of the compositor Qt has */
static void *d3wl_surface(void *compositor)
{
    uint32_t v = d3wl.version(compositor);
    void *sf = d3wl.marshal(compositor, 0 /* create_surface */, d3wl.surface_if, v, 0, nullptr);
    void *rg = sf ? d3wl.marshal(compositor, 1 /* create_region */, d3wl.region_if, v, 0, nullptr) : nullptr;
    if (rg) {                                   /* (an empty input region: the pointer goes to the window under it) */
        d3wl.marshal(sf, 5 /* set_input_region */, nullptr, d3wl.version(sf), 0, rg);
        d3wl.marshal(rg, 0 /* destroy */, nullptr, d3wl.version(rg), D3WL_DESTROY);
    }
    return sf;
}
static void d3wl_unparent(d3_win *dw)
{
    if (dw->wsub) d3wl.marshal(dw->wsub, 0 /* destroy */, nullptr, d3wl.version(dw->wsub), D3WL_DESTROY);
    dw->wsub = nullptr; dw->wparent = nullptr; dw->wx = dw->wy = INT_MIN;
}
static void d3wl_place(d3_win *dw);

/* the native window over the client area of a form / control: what DXVK presents into; Qt does not paint it, the
   mouse goes through it to the window under it. Wayland: a widget of Qt's only (its place and size), the surface is
   ours (d3wl_place) */
class D3dSurf : public QWidget {
public:
    d3_win *win = nullptr;
    explicit D3dSurf(QWidget *parent, bool wl) : QWidget(parent)
    {
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        if (!wl) { setAttribute(Qt::WA_NativeWindow); setAttribute(Qt::WA_PaintOnScreen); }
        setAttribute(Qt::WA_NoSystemBackground);
        setAttribute(Qt::WA_OpaquePaintEvent);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        setObjectName("d3dsurface");
    }
    ~D3dSurf() override;
    QPaintEngine *paintEngine() const override { return nullptr; }
    void sync()                                 /* the size (pixels) and state DXVK reads */
    {
        if (!win) return;
        if (win->wl) d3wl_place(win);
        qreal dpr = devicePixelRatioF();
        uint32_t w = (uint32_t)qMax(1, (int)std::lround(width() * dpr)), h = (uint32_t)qMax(1, (int)std::lround(height() * dpr));
        QWidget *top = window();
        uint32_t mini = !top || top->isMinimized() || !isVisible() || (win->wl && !win->wsub) ? 1u : 0u;
        win->xw.width = win->ww.width = w; win->xw.height = win->ww.height = h;
        win->xw.minimized = win->ww.minimized = mini;
    }
protected:
    void paintEvent(QPaintEvent *) override {}
};
/* the client area of a window of the program: its child D3dSurf follows its size */
class D3dSurfFilter : public QObject {
public:
    QPointer<D3dSurf> surf;
    using QObject::QObject;
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (surf && surf->win && surf->win->wl && e->type() == QEvent::Hide && o == surf->window())
            surf->win->wre = true;              /* (QtWayland: the window's surface goes - ours is of it no more) */
        if (surf && (e->type() == QEvent::Resize || e->type() == QEvent::Show || e->type() == QEvent::Hide ||
                     e->type() == QEvent::WindowStateChange || e->type() == QEvent::Move)) {
            QWidget *c = qobject_cast<QWidget *>(surf->parent());
            if (c && o == c && e->type() == QEvent::Resize) surf->setGeometry(c->contentsRect());
            surf->sync();
        }
        return false;
    }
};
static std::map<vb_i32, d3_win *> d3_wins;
static std::map<const void *, d3_win *> d3_win_of;    /* the pointer DXVK got -> its window */
/* the program's HWND as DXVK's window, made the first time; 0 when it is not a window of the program, or the forms
   have no window system (offscreen) */
static void *d3_hwnd_in(vb_i32 h)
{
    auto it = d3_wins.find(h);
    if (it != d3_wins.end() && !it->second->dead && it->second->surf) {
        it->second->surf->sync();
        return it->second->dxvk();
    }
    QWidget *w = widget_of_hwnd(h);
    if (!w) return nullptr;
    const QString pf = QGuiApplication::platformName();
    bool wl = pf.startsWith("wayland");
    if (!wl && pf != "xcb") {
        if (d3_trace()) fprintf(stderr, "d3d11: no swap chain on the platform %s\n", pf.toUtf8().constData());
        return nullptr;
    }
    QWidget *c = client_of(w);
    QPlatformNativeInterface *ni = QGuiApplication::platformNativeInterface();
    void *wdisplay = wl && ni ? ni->nativeResourceForIntegration("wl_display") : nullptr;
    void *wcomp = wl && ni ? ni->nativeResourceForIntegration("compositor") : nullptr;
    if (wl && (!wdisplay || !wcomp || !d3wl_init(wdisplay))) {
        if (d3_trace()) fprintf(stderr, "d3d11: no Wayland subsurfaces (libwayland-client, wl_subcompositor)\n");
        return nullptr;
    }
    D3dSurf *s = new D3dSurf(c, wl);
    QRect r = c->contentsRect();
    if (auto *fw = dynamic_cast<FormWidget *>(w)) {   /* (a form not shown yet - Form_Load: its client area as VB6 has
                                                         it then, GetClientRect's - the size of the swap chain's buffers) */
        FormState *st = fstate(fw->form);
        if (!st->mdi) r = QRect(0, 0, qMax(1, (int)std::floor(st->clientw / TPP + 1e-6)), qMax(1, (int)std::floor(st->clienth / TPP + 1e-6)));
    }
    s->setGeometry(r);
    s->show();
    s->raise();
    if (!wl) {
        s->winId();
        if (QWindow *qw = s->windowHandle()) qw->setFlag(Qt::WindowTransparentForInput, true);
    }
    d3_win *dw = new d3_win();
    dw->wl = wl;
    dw->hwnd = h;
    if (wl) {
        dw->ww.display = wdisplay;
        dw->ww.surface = d3wl_surface(wcomp);
        if (!dw->ww.surface) { delete s; delete dw; return nullptr; }
        d3wl.flush(wdisplay);
    } else {
        auto *x11 = qApp->nativeInterface<QNativeInterface::QX11Application>();
        dw->xw.connection = x11 ? (void *)x11->connection() : nullptr;
        dw->xw.window = (uint32_t)s->winId();
        if (!dw->xw.connection || !dw->xw.window) { delete s; delete dw; return nullptr; }
    }
    s->win = dw;
    dw->surf = s;
    s->sync();
    auto *f = new D3dSurfFilter(s);
    f->surf = s;
    c->installEventFilter(f);
    if (w->window() != c) w->window()->installEventFilter(f);
    if (it != d3_wins.end()) it->second = dw; else d3_wins[h] = dw;
    d3_win_of[dw->dxvk()] = dw;
    if (d3_trace()) fprintf(stderr, "d3d11: the window %d: %s %ux%u\n", (int)h, wl ? "Wayland" : "X11",
                            dw->xw.width | dw->ww.width, dw->xw.height | dw->ww.height);
    return dw->dxvk();
}
/* a window DXVK gives back (GetHwnd, GetDesc's OutputWindow, GetWindowAssociation): the program's HWND */
static vb_i32 d3_hwnd_out(const void *p)
{
    auto it = d3_win_of.find(p);
    return it != d3_win_of.end() ? it->second->hwnd : 0;
}
/* the swap chains (native IUnknown) and their windows: Present into a window that is gone does nothing */
static std::map<void *, d3_win *> d3_chain_win;
static void d3_chain_add(void *nat_chain, void *dxvkwin)
{
    void *unk = nullptr;
    if (d3n_qi(nat_chain, d3_iid_unknown, &unk) >= 0 && unk) {
        auto it = d3_win_of.find(dxvkwin);
        if (it != d3_win_of.end()) d3_chain_win[unk] = it->second;
        d3n_release(unk);
    }
}
static bool d3_chain_dead(d3if *self)
{
    d3w *w = d3_of(self);
    if (!w) return false;
    auto it = d3_chain_win.find(w->unk);
    if (it == d3_chain_win.end()) return false;
    if (!it->second->dead && it->second->surf) it->second->surf->sync();   /* (Wayland: the window shown again) */
    return it->second->dead;
}
static void d3_chain_forget(void *unk) { d3_chain_win.erase(unk); }
/* a window going away: the presents DXVK still has to make into it made first (X11: into a window that is gone, an
   error of the X server; IDXGIVkInteropDevice: FlushRenderingCommands, then Lock / ReleaseSubmissionQueue - its
   queue empty) */
static void d3_win_dying(d3_win *dw)
{
    static const unsigned char iid_interop[16] = { 0xA5, 0x5F, 0xEF, 0xE2, 0x21, 0xDC, 0xF7, 0x4A,
                                                   0x90, 0xC4, 0xF6, 0x7E, 0xF6, 0xA0, 0x93, 0x23 };
    for (auto &kv : d3_chain_win) {
        if (kv.second != dw) continue;
        void *sub = nullptr, *dev = nullptr;
        if (d3n_qi(kv.first, d3guid_IDXGIDeviceSubObject, &sub) < 0 || !sub) continue;
        ((vb_i32 (*)(void *, const void *, void **))(*(void ***)sub)[D3S_IDXGIDeviceSubObject_GetDevice])(sub, iid_interop, &dev);
        d3n_release(sub);
        if (!dev) continue;
        void **vt = *(void ***)dev;
        ((void (*)(void *))vt[6])(dev);         /* FlushRenderingCommands */
        ((void (*)(void *))vt[7])(dev);         /* LockSubmissionQueue */
        ((void (*)(void *))vt[8])(dev);         /* ReleaseSubmissionQueue */
        d3n_release(dev);
    }
}
D3dSurf::~D3dSurf()
{
    if (!win) return;
    win->dead = true;
    win->xw.minimized = win->ww.minimized = 1;
    d3_win_dying(win);
    if (win->wl && d3wl.ok) { d3wl_unparent(win); d3wl.flush(win->ww.display); }
}
/* Wayland: our surface a subsurface of the window's surface (made again when Qt made the window's anew), at the
   place of the client area in it */
static void d3wl_place(d3_win *dw)
{
    if (!d3wl.ok || !dw->surf) return;
    QWidget *top = dw->surf->window();
    QWindow *tw = top ? top->windowHandle() : nullptr;
    QPlatformNativeInterface *ni = QGuiApplication::platformNativeInterface();
    void *parent = tw && ni && top->isVisible() && dw->surf->isVisible() ? ni->nativeResourceForWindow("surface", tw) : nullptr;
    if (!parent || dw->wre) {                   /* (hidden: no subsurface; the window's surface went: a new one) */
        dw->wre = false;
        d3wl_unparent(dw);
        if (!parent) return;
    }
    if (parent != dw->wparent || !dw->wsub) {
        d3wl_unparent(dw);
        dw->wsub = d3wl.marshal(d3wl.subcompositor, 1 /* get_subsurface */, d3wl.subsurface_if,
                                d3wl.version(d3wl.subcompositor), 0, nullptr, dw->ww.surface, parent);
        if (!dw->wsub) return;
        d3wl.marshal(dw->wsub, 5 /* set_desync */, nullptr, d3wl.version(dw->wsub), 0);
        dw->wparent = parent;
    }
    QPoint p = dw->surf->mapTo(top, QPoint(0, 0));
    QMargins m = tw->frameMargins();            /* (the decorations Qt draws in the window's surface) */
    int x = p.x() + m.left(), y = p.y() + m.top();
    if (x != dw->wx || y != dw->wy) {
        d3wl.marshal(dw->wsub, 1 /* set_position */, nullptr, d3wl.version(dw->wsub), 0, (int32_t)x, (int32_t)y);
        dw->wx = x; dw->wy = y;
        top->update();                          /* (a commit of the window's surface applies it) */
    }
    d3wl.flush(dw->ww.display);
}

/* ---------------------------------------------------------------- the records of two layouts
 * vbX: the record as the program has it (the type library: 32-bit, VB6 layout - dll.c gives it so); nX: native */
#pragma pack(push, 4)
struct vbSUBRES { vb_u32 p, pitch, slice; };
struct vbINELEM { vb_u32 name, index, format, slot, offset, cls, step; };
struct vbSOENTRY { vb_u32 stream, name, index; vb_u8 start, count, slot, pad; };
struct vbMAPPED { vb_u32 p, rowpitch, depthpitch; };
struct vbSCDESC { vb_u32 mode[7], sample[2], usage, count, window, windowed, effect, flags; };
struct vbADESC { vb_u16 desc[128]; vb_u32 vendor, device, subsys, rev, vidmem, sysmem, shared, luidlo; vb_i32 luidhi; vb_u32 flags; };
struct vbODESC { vb_u16 name[32]; vb_i32 rect[4]; vb_u32 attached, rotation, monitor; };
struct vbMRECT { vb_i32 pitch; vb_u32 bits; };
struct vbPRESENT { vb_u32 count, dirty, scroll, offset; };
struct vbMACRO { vb_u32 name, def; };
#pragma pack(pop)
struct nSUBRES { const void *p; uint32_t pitch, slice; };
struct nINELEM { const char *name; uint32_t index, format, slot, offset, cls, step; };
struct nSOENTRY { uint32_t stream; const char *name; uint32_t index; uint8_t start, count, slot; };
struct nMAPPED { void *p; uint32_t rowpitch, depthpitch; };
struct nSCDESC { uint32_t mode[7], sample[2], usage, count; void *window; uint32_t windowed, effect, flags; };
struct nADESC { wchar_t desc[128]; uint32_t vendor, device, subsys, rev; size_t vidmem, sysmem, shared; uint32_t luidlo;
                int32_t luidhi; uint32_t flags; };
struct nODESC { wchar_t name[32]; int32_t rect[4]; uint32_t attached, rotation; void *monitor; };
struct nMRECT { int32_t pitch; void *bits; };
struct nPRESENT { uint32_t count; void *dirty, *scroll, *offset; };
struct nMACRO { const char *name, *def; };
static_assert(sizeof(vbSUBRES) == 12 && sizeof(vbINELEM) == 28 && sizeof(vbSOENTRY) == 16 && sizeof(vbSCDESC) == 60 &&
              sizeof(vbADESC) == 296 && sizeof(vbODESC) == 92 && sizeof(vbMRECT) == 8 && sizeof(vbPRESENT) == 16,
              "the 32-bit records of the type library");
static_assert(sizeof(nSUBRES) == 16 && sizeof(nINELEM) == 32 && sizeof(nSOENTRY) == 24 && sizeof(nSCDESC) == 72 &&
              offsetof(nADESC, flags) == 560 && sizeof(nODESC) == 160 && sizeof(nMRECT) == 16 && sizeof(nPRESENT) == 32,
              "the 64-bit records of DXVK-native (d3d11.h, dxgi.h)");
static vb_u32 d3_u32(size_t v) { return v > 0xFFFFFFFFu ? 0xFFFFFFFFu : (vb_u32)v; }   /* (a SIZE_T for 32 bits) */
static void d3_wcs16(vb_u16 *d, const wchar_t *s, int n)   /* WCHAR of DXVK-native (4 bytes) -> UTF-16 of VB6 */
{
    QString q = QString::fromWCharArray(s, (int)wcsnlen(s, (size_t)n));
    int k = 0;
    for (; k < q.size() && k < n - 1; k++) d[k] = q.at(k).unicode();
    for (; k < n; k++) d[k] = 0;
}
/* the copies of memory of the program a call is given (d3_data), freed when it returns */
struct D3Own { std::vector<void *> v; ~D3Own() { for (void *p : v) free(p); } };
/* data of the program (pSysMem): as VB6 has it - the VarPtr of an element of an array of Types with a fixed array in
   them as a copy of the array in VB6's layout (dll.c: vb_varptr_elem_udt, vb_ptr_layout) */
static const void *d3_data(vb_i64 v, D3Own &own)
{
    if (!v) return nullptr;
    if ((vb_u64)v < 0x100000000ull) {
        void *o = nullptr, *r = vb_ptr_layout(v, 1, &o);
        if (o) own.v.push_back(o);
        if (r) return r;
    }
    return (const void *)(intptr_t)v;
}
/* D3D11_SUBRESOURCE_DATA[n] of the program (0: none) as native */
static const nSUBRES *d3_subres(vb_i64 v, vb_i64 n, std::vector<nSUBRES> &buf, D3Own &own)
{
    const vbSUBRES *s = (const vbSUBRES *)d3_ptr(v);
    if (!s || n <= 0) return nullptr;
    buf.resize((size_t)n);
    for (vb_i64 i = 0; i < n; i++) buf[i] = nSUBRES{ d3_data(s[i].p, own), s[i].pitch, s[i].slice };
    return buf.data();
}
static vb_i64 d3_mips(vb_u32 mips, vb_u32 w, vb_u32 h, vb_u32 d)   /* MipLevels 0: the whole chain */
{
    if (mips) return mips;
    vb_u32 m = qMax(w, qMax(h, d)), k = 1;
    while (m > 1) { m >>= 1; k++; }
    return k;
}

/* ---------------------------------------------------------------- multisampling
 * D3D11 lets a program ask 2 samples where a device has them (all GPUs of Windows; WARP); Vulkan devices need not:
 * lavapipe (llvmpipe) has 1 and 4. A count the device has not becomes the next one it has (2 -> 4), for the swap chain
 * and the textures alike, so the program's render targets and depth buffers still match; what the program reads back
 * (GetDesc, CheckMultisampleQualityLevels) is what it asked, as on Windows. Only the edges of the resolved picture
 * differ from a 2-sample device's. */
static std::map<void *, std::pair<uint32_t, uint32_t>> d3_ms;   /* native IUnknown -> (samples asked, samples made) */
static uint32_t d3_ms_levels(void *dev, uint32_t fmt, uint32_t n)
{
    uint32_t q = 0;
    if (dev) ((vb_i32 (*)(void *, uint32_t, uint32_t, uint32_t *))(*(void ***)dev)[D3S_ID3D11Device_CheckMultisampleQualityLevels])(dev, fmt, n, &q);
    return q;
}
static uint32_t d3_ms_count(void *dev, uint32_t fmt, uint32_t want)
{
    if (want <= 1 || want > 32 || !dev || d3_ms_levels(dev, fmt, want)) return want;
    for (uint32_t c = want + 1; c <= 32; c++) if (d3_ms_levels(dev, fmt, c)) return c;
    return want;
}
static void d3_ms_note(void *nat, uint32_t asked, uint32_t made)
{
    if (!nat || asked == made) return;
    void *unk = nullptr;
    if (d3n_qi(nat, d3_iid_unknown, &unk) >= 0 && unk) { d3_ms[unk] = { asked, made }; d3n_release(unk); }
}
static uint32_t d3_ms_asked(void *nat, uint32_t now)   /* the count to report for a native count */
{
    void *unk = nullptr;
    if (!nat || d3n_qi(nat, d3_iid_unknown, &unk) < 0 || !unk) return now;
    d3n_release(unk);
    auto it = d3_ms.find(unk);
    return it != d3_ms.end() && it->second.second == now ? it->second.first : now;
}
static void *d3_dev_of(d3if *dev)                /* the ID3D11Device of a device given to DXGI (pDevice) */
{
    d3w *w = d3_of(dev);
    d3if *f = w ? d3_if_for(w, d3guid_ID3D11Device, nullptr) : nullptr;
    return f ? f->nat : nullptr;
}

#define D3W(i, m) static vb_i32 VB_STDCALL d3w_##i##_##m
/* the native slot k of the interface self holds: a function of the native types */
#define D3N(ret, k, ...) ((ret (*)(void *, ##__VA_ARGS__))(*(void ***)self->nat)[k])

D3W(ID3D11Device, CreateBuffer)(d3if *self, vb_i64 desc, vb_i64 init, vb_i64 out)
{
    std::vector<nSUBRES> sb;
    D3Own own;
    void *r = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_ID3D11Device_CreateBuffer, const void *, const void *, void **)(self->nat, d3_ptr(desc),
                    d3_subres(init, 1, sb, own), &r);
    d3_ret(out, r, d3guid_ID3D11Buffer);
    return hr;
}
/* the textures: MipLevels x ArraySize (2D, 1D) or MipLevels (3D) subresources of initial data */
D3W(ID3D11Device, CreateTexture1D)(d3if *self, vb_i64 desc, vb_i64 init, vb_i64 out)
{
    const vb_u32 *d = (const vb_u32 *)d3_ptr(desc);   /* Width, MipLevels, ArraySize ... */
    std::vector<nSUBRES> sb;
    D3Own own;
    void *r = nullptr;
    vb_i64 n = d ? d3_mips(d[1], d[0], 1, 1) * qMax<vb_u32>(1, d[2]) : 0;
    vb_i32 hr = D3N(vb_i32, D3S_ID3D11Device_CreateTexture1D, const void *, const void *, void **)(self->nat, d, d3_subres(init, n, sb, own), &r);
    d3_ret(out, r, d3guid_ID3D11Texture1D);
    return hr;
}
D3W(ID3D11Device, CreateTexture2D)(d3if *self, vb_i64 desc, vb_i64 init, vb_i64 out)
{
    const vb_u32 *d = (const vb_u32 *)d3_ptr(desc);   /* Width, Height, MipLevels, ArraySize ... */
    std::vector<nSUBRES> sb;
    D3Own own;
    void *r = nullptr;
    vb_i64 n = d ? d3_mips(d[2], d[0], d[1], 1) * qMax<vb_u32>(1, d[3]) : 0;
    vb_u32 dd[11];                              /* (SampleDesc.Count, d[5]: one the device has) */
    uint32_t asked = d ? d[5] : 0, made = d ? d3_ms_count(self->nat, d[4], asked) : 0;
    if (d) { memcpy(dd, d, sizeof dd); dd[5] = made; }
    vb_i32 hr = D3N(vb_i32, D3S_ID3D11Device_CreateTexture2D, const void *, const void *, void **)(self->nat, d ? dd : nullptr,
                    d3_subres(init, n, sb, own), &r);
    if (r) d3_ms_note(r, asked, made);
    d3_ret(out, r, d3guid_ID3D11Texture2D);
    return hr;
}
D3W(ID3D11Device, CreateTexture3D)(d3if *self, vb_i64 desc, vb_i64 init, vb_i64 out)
{
    const vb_u32 *d = (const vb_u32 *)d3_ptr(desc);   /* Width, Height, Depth, MipLevels ... */
    std::vector<nSUBRES> sb;
    D3Own own;
    void *r = nullptr;
    vb_i64 n = d ? d3_mips(d[3], d[0], d[1], d[2]) : 0;
    vb_i32 hr = D3N(vb_i32, D3S_ID3D11Device_CreateTexture3D, const void *, const void *, void **)(self->nat, d, d3_subres(init, n, sb, own), &r);
    d3_ret(out, r, d3guid_ID3D11Texture3D);
    return hr;
}
D3W(ID3D11Device, CreateInputLayout)(d3if *self, vb_i64 descs, vb_i32 n, vb_i64 code, vb_i32 len, vb_i64 out)
{
    const vbINELEM *s = (const vbINELEM *)d3_ptr(descs);
    std::vector<nINELEM> e;
    for (vb_i32 i = 0; s && i < n && i < 64; i++)
        e.push_back(nINELEM{ (const char *)d3_ptr(s[i].name), s[i].index, s[i].format, s[i].slot, s[i].offset, s[i].cls, s[i].step });
    void *r = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_ID3D11Device_CreateInputLayout, const void *, uint32_t, const void *, size_t, void **)(self->nat,
                    s ? e.data() : nullptr, (uint32_t)n, d3_ptr(code), (size_t)(vb_u32)len, &r);
    d3_ret(out, r, d3guid_ID3D11InputLayout);
    return hr;
}
D3W(ID3D11Device, CreateGeometryShaderWithStreamOutput)(d3if *self, vb_i64 code, vb_i32 len, vb_i64 decl, vb_i32 n,
                                                       vb_i64 strides, vb_i32 nstrides, vb_i32 stream, d3if *link, vb_i64 out)
{
    const vbSOENTRY *s = (const vbSOENTRY *)d3_ptr(decl);
    std::vector<nSOENTRY> e;
    for (vb_i32 i = 0; s && i < n && i < 64; i++)
        e.push_back(nSOENTRY{ s[i].stream, (const char *)d3_ptr(s[i].name), s[i].index, s[i].start, s[i].count, s[i].slot });
    void *r = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_ID3D11Device_CreateGeometryShaderWithStreamOutput, const void *, size_t, const void *, uint32_t,
                    const void *, uint32_t, uint32_t, void *, void **)(self->nat, d3_ptr(code), (size_t)(vb_u32)len,
                    s ? e.data() : nullptr, (uint32_t)n, d3_ptr(strides), (uint32_t)nstrides, (uint32_t)stream,
                    d3_in(link, d3guid_ID3D11ClassLinkage), &r);
    d3_ret(out, r, d3guid_ID3D11GeometryShader);
    return hr;
}
D3W(ID3D11Device1, OpenSharedResourceByName)(d3if *self, vb_i64 name, vb_i32 access, vb_i64 riid, vb_i64 out)
{
    const vb_u16 *s = (const vb_u16 *)d3_ptr(name);
    std::wstring w;
    for (int i = 0; s && s[i]; i++) w += (wchar_t)s[i];
    void *r = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_ID3D11Device1_OpenSharedResourceByName, const wchar_t *, uint32_t, const void *, void **)(self->nat,
                    s ? w.c_str() : nullptr, (uint32_t)access, d3_ptr(riid), &r);
    d3_ret(out, r, (const unsigned char *)d3_ptr(riid));
    return hr;
}
/* Map: pData becomes a number of the map (CopyMemory ByVal m.pData ... of the program), as big as the subresource */
D3W(ID3D11DeviceContext, Map)(d3if *self, d3if *res, vb_i32 sub, vb_i32 type, vb_i32 flags, vb_i64 mapped)
{
    vbMAPPED *m = (vbMAPPED *)d3_ptr(mapped);
    nMAPPED n{};
    void *nr = d3_in(res, d3guid_ID3D11Resource);
    vb_i32 hr = D3N(vb_i32, D3S_ID3D11DeviceContext_Map, void *, uint32_t, uint32_t, uint32_t, void *)(self->nat, nr,
                    (uint32_t)sub, (uint32_t)type, (uint32_t)flags, m ? &n : nullptr);
    if (m) {
        vb_i64 size = qMax(n.rowpitch, n.depthpitch);
        if (hr >= 0 && nr) {                    /* (a volume: its slices) */
            uint32_t dim = 0;
            ((void (*)(void *, uint32_t *))(*(void ***)nr)[7])(nr, &dim);   /* ID3D11Resource::GetType */
            void *t3 = nullptr;
            if (dim == 4 && d3n_qi(nr, d3guid_ID3D11Texture3D, &t3) >= 0 && t3) {
                vb_u32 d[9] = { 0 };
                ((void (*)(void *, void *))(*(void ***)t3)[10])(t3, d);   /* GetDesc: Width, Height, Depth, MipLevels */
                vb_u32 mips = d[3] ? d[3] : 1, depth = qMax<vb_u32>(1, d[2] >> ((vb_u32)sub % mips));
                size = (vb_i64)n.depthpitch * depth;
                d3n_release(t3);
            }
        }
        m->p = hr >= 0 && n.p ? (vb_u32)vb_varptr(n.p, (vb_i32)qMin<vb_i64>(qMax<vb_i64>(size, 1), 0x7FFF0000)) : 0;
        m->rowpitch = n.rowpitch;
        m->depthpitch = n.depthpitch;
    }
    return hr;
}
/* ID3D11InfoQueue (the SDK layers' messages): DXVK's device gives no such interface (E_NOINTERFACE, as Windows without
   the SDK layers), so no program reaches these; their records (D3D11_MESSAGE, D3D11_INFO_QUEUE_FILTER) are not
   converted */
D3W(ID3D11InfoQueue, GetMessage)(d3if *, vb_i64, vb_i64, vb_i64) { return D3_E_NOTIMPL; }
D3W(ID3D11InfoQueue, AddStorageFilterEntries)(d3if *, vb_i64) { return D3_E_NOTIMPL; }
D3W(ID3D11InfoQueue, GetStorageFilter)(d3if *, vb_i64, vb_i64) { return D3_E_NOTIMPL; }
D3W(ID3D11InfoQueue, PushStorageFilter)(d3if *, vb_i64) { return D3_E_NOTIMPL; }
D3W(ID3D11InfoQueue, AddRetrievalFilterEntries)(d3if *, vb_i64) { return D3_E_NOTIMPL; }
D3W(ID3D11InfoQueue, GetRetrievalFilter)(d3if *, vb_i64, vb_i64) { return D3_E_NOTIMPL; }
D3W(ID3D11InfoQueue, PushRetrievalFilter)(d3if *, vb_i64) { return D3_E_NOTIMPL; }

/* a blob: its bytes as a number of the map (ours: the bytes of vkd3d's blob) */
D3W(ID3DBlob, GetBufferPointer)(d3if *self)
{
    d3w *w = d3_of(self);
    if (w && w->own) return w->own->isEmpty() ? 0 : vb_varptr(w->own->data(), (vb_i32)w->own->size());
    void *p = self->nat ? D3N(void *, D3S_ID3DBlob_GetBufferPointer)(self->nat) : nullptr;
    size_t n = p ? D3N(size_t, D3S_ID3DBlob_GetBufferSize)(self->nat) : 0;
    return p ? vb_varptr(p, (vb_i32)qMin<size_t>(qMax<size_t>(n, 1), 0x7FFF0000)) : 0;
}
D3W(ID3DBlob, GetBufferSize)(d3if *self)
{
    d3w *w = d3_of(self);
    if (w && w->own) return (vb_i32)w->own->size();
    return self->nat ? (vb_i32)d3_u32(D3N(size_t, D3S_ID3DBlob_GetBufferSize)(self->nat)) : 0;
}

/* DXGI: the windows of the program, the records with an HWND, SIZE_T, wide strings */
D3W(IDXGIFactory, MakeWindowAssociation)(d3if *self, vb_i32 hwnd, vb_i32 flags)
{
    void *w = hwnd ? d3_hwnd_in(hwnd) : nullptr;
    if (hwnd && !w) return D3_DXGI_INVALID_CALL;
    return D3N(vb_i32, D3S_IDXGIFactory_MakeWindowAssociation, void *, uint32_t)(self->nat, w, (uint32_t)flags);
}
D3W(IDXGIFactory, GetWindowAssociation)(d3if *self, vb_i64 out)
{
    void *w = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_IDXGIFactory_GetWindowAssociation, void **)(self->nat, &w);
    if (vb_i32 *o = (vb_i32 *)d3_ptr(out)) *o = d3_hwnd_out(w);
    return hr;
}
D3W(IDXGIFactory, CreateSwapChain)(d3if *self, d3if *dev, vb_i64 desc, vb_i64 out)
{
    const vbSCDESC *s = (const vbSCDESC *)d3_ptr(desc);
    nSCDESC n{};
    void *win = nullptr;
    if (s) {
        memcpy(n.mode, s->mode, sizeof n.mode); memcpy(n.sample, s->sample, sizeof n.sample);
        n.usage = s->usage; n.count = s->count; n.windowed = s->windowed; n.effect = s->effect; n.flags = s->flags;
        win = n.window = s->window ? d3_hwnd_in((vb_i32)s->window) : nullptr;
        if (s->window && !win) { d3_ret(out, nullptr, nullptr); return D3_DXGI_INVALID_CALL; }
        n.sample[0] = d3_ms_count(d3_dev_of(dev), n.mode[4], s->sample[0]);
    }
    void *r = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_IDXGIFactory_CreateSwapChain, void *, void *, void **)(self->nat, d3_in(dev, d3_iid_unknown),
                    s ? &n : nullptr, &r);
    if (r && win) d3_chain_add(r, win);
    if (r && s) d3_ms_note(r, s->sample[0], n.sample[0]);
    d3_ret(out, r, d3guid_IDXGISwapChain);
    return hr;
}
D3W(IDXGIFactory2, CreateSwapChainForHwnd)(d3if *self, d3if *dev, vb_i32 hwnd, vb_i64 desc, vb_i64 fsdesc, d3if *output,
                                           vb_i64 out)
{
    void *win = d3_hwnd_in(hwnd);
    if (!win) { d3_ret(out, nullptr, nullptr); return D3_DXGI_INVALID_CALL; }
    void *r = nullptr;
    const vb_u32 *d = (const vb_u32 *)d3_ptr(desc);   /* DXGI_SWAP_CHAIN_DESC1: Width, Height, Format, Stereo, SampleDesc */
    vb_u32 dd[12];
    uint32_t asked = d ? d[4] : 0, made = d ? d3_ms_count(d3_dev_of(dev), d[2], asked) : 0;
    if (d) { memcpy(dd, d, sizeof dd); dd[4] = made; }
    vb_i32 hr = D3N(vb_i32, D3S_IDXGIFactory2_CreateSwapChainForHwnd, void *, void *, const void *, const void *, void *,
                    void **)(self->nat, d3_in(dev, d3_iid_unknown), win, d ? dd : nullptr, d3_ptr(fsdesc),
                    d3_in(output, d3guid_IDXGIOutput), &r);
    if (r) { d3_chain_add(r, win); d3_ms_note(r, asked, made); }
    d3_ret(out, r, d3guid_IDXGISwapChain1);
    return hr;
}
D3W(IDXGIFactory2, RegisterStereoStatusWindow)(d3if *self, vb_i32 hwnd, vb_i32 msg, vb_i64 cookie)
{
    return D3N(vb_i32, D3S_IDXGIFactory2_RegisterStereoStatusWindow, void *, uint32_t, void *)(self->nat, d3_hwnd_in(hwnd),
               (uint32_t)msg, d3_ptr(cookie));
}
D3W(IDXGIFactory2, RegisterOcclusionStatusWindow)(d3if *self, vb_i32 hwnd, vb_i32 msg, vb_i64 cookie)
{
    return D3N(vb_i32, D3S_IDXGIFactory2_RegisterOcclusionStatusWindow, void *, uint32_t, void *)(self->nat, d3_hwnd_in(hwnd),
               (uint32_t)msg, d3_ptr(cookie));
}
/* Present into a window that is gone: nothing (DXGI_STATUS_OCCLUDED, as a minimized window) */
D3W(IDXGISwapChain, Present)(d3if *self, vb_i32 sync, vb_i32 flags)
{
    if (d3_chain_dead(self)) return (vb_i32)0x087A0001;
    return D3N(vb_i32, D3S_IDXGISwapChain_Present, uint32_t, uint32_t)(self->nat, (uint32_t)sync, (uint32_t)flags);
}
D3W(IDXGISwapChain1, Present1)(d3if *self, vb_i32 sync, vb_i32 flags, vb_i64 params)
{
    if (d3_chain_dead(self)) return (vb_i32)0x087A0001;
    const vbPRESENT *s = (const vbPRESENT *)d3_ptr(params);
    nPRESENT n{};
    if (s) { n.count = s->count; n.dirty = d3_ptr(s->dirty); n.scroll = d3_ptr(s->scroll); n.offset = d3_ptr(s->offset); }
    return D3N(vb_i32, D3S_IDXGISwapChain1_Present1, uint32_t, uint32_t, const void *)(self->nat, (uint32_t)sync,
               (uint32_t)flags, s ? &n : nullptr);
}
D3W(IDXGISwapChain, GetDesc)(d3if *self, vb_i64 desc)
{
    vbSCDESC *s = (vbSCDESC *)d3_ptr(desc);
    nSCDESC n{};
    vb_i32 hr = D3N(vb_i32, D3S_IDXGISwapChain_GetDesc, void *)(self->nat, s ? &n : nullptr);
    if (s && hr >= 0) {
        memcpy(s->mode, n.mode, sizeof n.mode); memcpy(s->sample, n.sample, sizeof n.sample);
        s->sample[0] = d3_ms_asked(self->nat, n.sample[0]);
        s->usage = n.usage; s->count = n.count; s->window = (vb_u32)d3_hwnd_out(n.window); s->windowed = n.windowed;
        s->effect = n.effect; s->flags = n.flags;
    }
    return hr;
}
D3W(IDXGISwapChain1, GetHwnd)(d3if *self, vb_i64 out)
{
    void *w = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_IDXGISwapChain1_GetHwnd, void **)(self->nat, &w);
    if (vb_i32 *o = (vb_i32 *)d3_ptr(out)) *o = hr >= 0 ? d3_hwnd_out(w) : 0;
    return hr;
}
D3W(IDXGISwapChain1, GetDesc1)(d3if *self, vb_i64 desc)
{
    vb_u32 *d = (vb_u32 *)d3_ptr(desc);
    vb_i32 hr = D3N(vb_i32, D3S_IDXGISwapChain1_GetDesc1, void *)(self->nat, d);
    if (d && hr >= 0) d[4] = d3_ms_asked(self->nat, d[4]);
    return hr;
}
/* the buffers of a swap chain made with other samples than asked: they say what was asked too */
D3W(IDXGISwapChain, GetBuffer)(d3if *self, vb_i32 index, vb_i64 riid, vb_i64 out)
{
    void *r = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_IDXGISwapChain_GetBuffer, uint32_t, const void *, void **)(self->nat, (uint32_t)index,
                    d3_ptr(riid), &r);
    if (r) {
        void *unk = nullptr;
        if (d3n_qi(self->nat, d3_iid_unknown, &unk) >= 0 && unk) {
            auto it = d3_ms.find(unk);
            if (it != d3_ms.end()) d3_ms_note(r, it->second.first, it->second.second);
            d3n_release(unk);
        }
    }
    d3_ret(out, r, (const unsigned char *)d3_ptr(riid));
    return hr;
}
D3W(ID3D11Texture2D, GetDesc)(d3if *self, vb_i64 desc)
{
    vb_u32 *d = (vb_u32 *)d3_ptr(desc);         /* (SampleDesc.Count: d[5]) */
    D3N(void, D3S_ID3D11Texture2D_GetDesc, void *)(self->nat, d);
    if (d) d[5] = d3_ms_asked(self->nat, d[5]);
    return 0;
}
D3W(ID3D11Device, CheckMultisampleQualityLevels)(d3if *self, vb_i32 fmt, vb_i32 count, vb_i64 out)
{
    vb_u32 *q = (vb_u32 *)d3_ptr(out);
    uint32_t made = d3_ms_count(self->nat, (uint32_t)fmt, (uint32_t)count);
    vb_i32 hr = D3N(vb_i32, D3S_ID3D11Device_CheckMultisampleQualityLevels, uint32_t, uint32_t, void *)(self->nat,
                    (uint32_t)fmt, made, q);
    return hr;
}
static void d3_adesc(vbADESC *s, const nADESC &n, bool one)
{
    d3_wcs16(s->desc, n.desc, 128);
    s->vendor = n.vendor; s->device = n.device; s->subsys = n.subsys; s->rev = n.rev;
    s->vidmem = d3_u32(n.vidmem); s->sysmem = d3_u32(n.sysmem); s->shared = d3_u32(n.shared);
    s->luidlo = n.luidlo; s->luidhi = n.luidhi;
    if (one) s->flags = n.flags;
}
D3W(IDXGIAdapter, GetDesc)(d3if *self, vb_i64 desc)
{
    vbADESC *s = (vbADESC *)d3_ptr(desc);
    nADESC n{};
    vb_i32 hr = D3N(vb_i32, D3S_IDXGIAdapter_GetDesc, void *)(self->nat, s ? &n : nullptr);
    if (s && hr >= 0) d3_adesc(s, n, false);
    return hr;
}
D3W(IDXGIAdapter1, GetDesc1)(d3if *self, vb_i64 desc)
{
    vbADESC *s = (vbADESC *)d3_ptr(desc);
    nADESC n{};
    vb_i32 hr = D3N(vb_i32, D3S_IDXGIAdapter1_GetDesc1, void *)(self->nat, s ? &n : nullptr);
    if (s && hr >= 0) d3_adesc(s, n, true);
    return hr;
}
D3W(IDXGIOutput, GetDesc)(d3if *self, vb_i64 desc)
{
    vbODESC *s = (vbODESC *)d3_ptr(desc);
    nODESC n{};
    vb_i32 hr = D3N(vb_i32, D3S_IDXGIOutput_GetDesc, void *)(self->nat, s ? &n : nullptr);
    if (s && hr >= 0) {
        d3_wcs16(s->name, n.name, 32);
        memcpy(s->rect, n.rect, sizeof s->rect);
        s->attached = n.attached; s->rotation = n.rotation; s->monitor = (vb_u32)(uintptr_t)n.monitor;
    }
    return hr;
}
/* a DXGI_MAPPED_RECT: pBits as a number of the map, Pitch x the rows of the surface */
static void d3_mrect(vbMRECT *s, const nMRECT &n, vb_i32 hr, vb_u32 rows)
{
    s->pitch = n.pitch;
    s->bits = hr >= 0 && n.bits ? (vb_u32)vb_varptr(n.bits, (vb_i32)qMin<vb_i64>(qMax<vb_i64>((vb_i64)qAbs(n.pitch) * rows, 1), 0x7FFF0000)) : 0;
}
D3W(IDXGISurface, Map)(d3if *self, vb_i64 rect, vb_i32 flags)
{
    vbMRECT *s = (vbMRECT *)d3_ptr(rect);
    nMRECT n{};
    vb_i32 hr = D3N(vb_i32, D3S_IDXGISurface_Map, void *, uint32_t)(self->nat, s ? &n : nullptr, (uint32_t)flags);
    if (s) {
        vb_u32 d[4] = { 0 };                    /* DXGI_SURFACE_DESC: Width, Height, Format, SampleDesc */
        D3N(vb_i32, D3S_IDXGISurface_GetDesc, void *)(self->nat, d);
        d3_mrect(s, n, hr, d[1]);
    }
    return hr;
}
D3W(IDXGIOutputDuplication, MapDesktopSurface)(d3if *self, vb_i64 rect)
{
    vbMRECT *s = (vbMRECT *)d3_ptr(rect);
    nMRECT n{};
    vb_i32 hr = D3N(vb_i32, D3S_IDXGIOutputDuplication_MapDesktopSurface, void *)(self->nat, s ? &n : nullptr);
    if (s) {
        vb_u32 d[9] = { 0 };                    /* DXGI_OUTDUPL_DESC: ModeDesc (Width, Height ...) */
        D3N(void, D3S_IDXGIOutputDuplication_GetDesc, void *)(self->nat, d);
        d3_mrect(s, n, hr, d[1]);
    }
    return hr;
}
D3W(IDXGIResource, GetSharedHandle)(d3if *self, vb_i64 out)
{
    void *h = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_IDXGIResource_GetSharedHandle, void **)(self->nat, &h);
    if (vb_u32 *o = (vb_u32 *)d3_ptr(out)) *o = (vb_u32)(uintptr_t)h;
    return hr;
}
D3W(IDXGIDevice, CreateSurface)(d3if *self, vb_i64 desc, vb_i32 n, vb_i32 usage, vb_i64 shared, vb_i64 out)
{
    const vb_u32 *sh = (const vb_u32 *)d3_ptr(shared);
    void *h = sh ? (void *)(uintptr_t)*sh : nullptr;
    void *r = nullptr;
    vb_i32 hr = D3N(vb_i32, D3S_IDXGIDevice_CreateSurface, const void *, uint32_t, uint32_t, const void *, void **)(self->nat,
                    d3_ptr(desc), (uint32_t)n, (uint32_t)usage, sh ? (const void *)&h : nullptr, &r);
    d3_ret(out, r, d3guid_IDXGISurface);
    return hr;
}

#include "d3d11_tab.inc"

static const d3ifdef *d3_def_of(const unsigned char *guid)
{
    for (const d3ifdef &d : d3ifs) if (guid && !memcmp(d.guid, guid, 16)) return &d;
    return nullptr;
}
static const d3ifdef *d3_def_of_iid(const char *iid)
{
    if (!iid || !*iid) return nullptr;
    for (const d3ifdef &d : d3ifs) if (!strcasecmp(d.iid, iid)) return &d;
    return nullptr;
}

/* ---------------------------------------------------------------- the hooks of com.c and dll.c */
/* vb_ownif->iface: the interface pointer of one of our objects for an IID of the type library (0: none) */
static void *d3_hook_iface(vbobj o, const char *iid)
{
    o = vb_oid(o);
    if (!o || !d3_ours(o)) return nullptr;
    d3w *w = (d3w *)o;
    const d3ifdef *d = d3_def_of_iid(iid);
    if (!iid || !*iid || !strcasecmp(iid, "{00020400-0000-0000-C000-000000000046}"))   /* (As Object: IUnknown) */
        d = d3_def_of(d3_iid_unknown);
    if (!d) return nullptr;
    return d3_if_for(w, d->guid, nullptr);
}
static vbobj d3_hook_object(void *p) { d3w *w = d3_of(p); return w ? &w->h : nullptr; }
/* the number of slots of our vtable behind an interface pointer (vb_ownif_nslots: a slot past it is E_NOTIMPL) */
static int d3_nslots(void *p)
{
    if (!d3_of(p)) return -1;
    for (const d3ifdef &d : d3ifs) if (d.vtbl == ((d3if *)p)->vtbl) return d.nslots;
    return 3;
}
/* TypeOf x Is IFoo / Set x = y (x As IFoo): the native object has that interface (QueryInterface), as VB6 asks it */
static int d3_typeof(vbobj o, const char *iid)
{
    o = vb_oid(o);
    if (!o || !d3_ours(o)) return -1;           /* (not ours: com.c decides) */
    const d3ifdef *d = d3_def_of_iid(iid);
    if (!d) return !strcasecmp(iid, "{00000000-0000-0000-C000-000000000046}") ? 1 : 0;
    return d3_if_for((d3w *)o, d->guid, nullptr) ? 1 : 0;
}
/* an early-bound call of a member with Automation types only (vb_com_call: x.Present 1, 0, Set f = a.GetAdapter())
   on one of our objects: the same slot of our vtable, through dll.c as a vtable call (its Singles, objects ...) */
static vbvar d3_vtcall(vbobj o, const vb_comcall *d, vb_i32 kind, vb_i32 argc, vbvar *argv, int *done)
{
    *done = 0;
    o = vb_oid(o);
    if (!o || !d3_ours(o) || !d || !d->kinds) return vb_v_empty();
    const d3ifdef *def = d3_def_of_iid(d->iid);
    if (!def || d->slot < 3 || d->slot >= def->nslots) return vb_v_empty();
    d3if *self = d3_if_for((d3w *)o, def->guid, nullptr);
    if (!self) { *done = 1; vb_raise(13); return vb_v_empty(); }
    vb_i32 n = (vb_i32)strlen(d->kinds);
    if (argc != n || n > 14) return vb_v_empty();
    *done = 1;
    (void)kind;
    vb_dllarg a[16];
    vbobj ov[16] = { 0 };
    union { vb_i32 l; float f; } slot[16];
    void *rp = nullptr; vb_i32 rl = 0; float rf = 0;
    memset(a, 0, sizeof a);
    a[0].kind = VBD_INT; a[0].i = (vb_i64)(intptr_t)self;
    for (vb_i32 i = 0; i < n && !vb_errpend; i++) {
        char k = d->kinds[i], t = (char)(k | 0x20);
        bool byref = k >= 'A' && k <= 'Z';
        vb_dllarg &x = a[i + 1];
        if (t == 'o') {
            vbobj v = argv[i].vt == VT_DISPATCH ? argv[i].u.o : nullptr;
            if (byref) { if (v) vb_oaddref(v); ov[i] = v; x.kind = VBD_OREF; x.p = &ov[i]; }
            else { x.kind = VBD_OBJ; x.p = (void *)v; x.s = (vbs *)(d->iids ? d->iids[i] : nullptr); }
        } else if (t == 'f' && !byref) { x.kind = VBD_SNG; x.d = vb_v2d(argv[i]); }
        else if (t == 'd' && !byref) { x.kind = VBD_DBL; x.d = vb_v2d(argv[i]); }
        else { x.kind = VBD_INT; x.i = vb_v2l(argv[i]); }
        if (byref && t != 'o') {                /* (a ByRef number: its value in a slot of ours, back after) */
            if (t == 'f') slot[i].f = (float)vb_v2d(argv[i]); else slot[i].l = (vb_i32)x.i;
            x.kind = VBD_PTR; x.p = &slot[i];
        }
    }
    if (vb_errpend) return vb_v_empty();
    char rk = d->ret ? (char)(d->ret | 0x20) : 0;
    int na = n + 1;
    if (rk) { a[na].kind = VBD_PTR; a[na].p = rk == 'o' ? (void *)&rp : rk == 'f' ? (void *)&rf : (void *)&rl; na++; }
    char entry[16];
    snprintf(entry, sizeof entry, "%d", (int)d->slot);
    vb_declare dc = { "*vtbl", entry, def->vtbl[d->slot], 2, VB_DECL_RAWOBJ };
    vb_i32 hr = (vb_i32)vb_dllcall(&dc, na, a);
    for (vb_i32 i = 0; i < n; i++) {            /* ByRef values back into the arguments */
        char k = d->kinds[i], t = (char)(k | 0x20);
        if (!(k >= 'A' && k <= 'Z')) continue;
        if (t == 'o') { vb_vset(&argv[i], vb_v_obj(ov[i])); if (ov[i]) vb_orelease(ov[i]); }
        else if (t == 'f') vb_vset(&argv[i], vb_v_f(slot[i].f));
        else if (t == 'i') vb_vset(&argv[i], vb_v_i((vb_i16)slot[i].l));
        else if (t == 'b') vb_vset(&argv[i], vb_v_bool(slot[i].l ? -1 : 0));
        else if (t == 'y') vb_vset(&argv[i], vb_v_byte((vb_u8)slot[i].l));
        else vb_vset(&argv[i], vb_v_l(slot[i].l));
    }
    if (hr < 0) {
        if (rk == 'o' && rp) d3_release((d3if *)rp);
        vb_com_raise_hr(hr);
        return vb_v_empty();
    }
    if (rk == 'o') return vb_v_obj(rp ? vb_com_from_unk(rp) : nullptr);
    if (rk == 'f') return vb_v_f(rf);
    if (rk == 'i') return vb_v_i((vb_i16)rl);
    if (rk == 'b') return vb_v_bool(rl ? -1 : 0);
    if (rk == 'y') return vb_v_byte((vb_u8)rl);
    if (rk) return vb_v_l(rl);
    return vb_v_empty();
}
static void d3_ownif_on() { dx_ownif_on(); }

/* ---------------------------------------------------------------- the procedures of d3d11, dxgi, d3dcompiler_47
 * (Declares and the modules of the type library: the arguments as dll.c gives them to a procedure of the runtime) */
static void d3_nofile(const char *lib)          /* the library is not there: error 53, as VB6 for a DLL not found */
{
    char msg[160];
    snprintf(msg, sizeof msg, "File not found: %s", lib);
    vb_i32 m = vb_mark();
    vb_raise_full(53, vb_stmp(0), vb_sfromutf8(msg));
    vb_release(m);
}
static vb_i64 d3a_int(vb_dllarg *a) { return a->kind == VBD_DBL || a->kind == VBD_SNG ? (vb_i64)a->d : a->i; }
static void *d3a_ptr(vb_dllarg *a)              /* an address argument (ByRef, VarPtr number, a Type) */
{
    if (a->kind == VBD_PTR || a->kind == VBD_UDT) return a->p;
    if (a->kind == VBD_STR) return vb_dllarg_str(a);
    return d3_ptr(d3a_int(a));
}
/* an object argument as the native interface guid: our interface pointer (ByVal pAdapter As IDXGIAdapter), or the
   ObjPtr number of one of our objects (ByVal pAdapter As Long, ObjPtr(adapter)) */
static void *d3a_obj(vb_dllarg *a, const unsigned char *guid)
{
    vb_i64 v = d3a_int(a);
    if (!v) return nullptr;
    if (d3_of((void *)(intptr_t)v)) return d3_in((d3if *)(intptr_t)v, guid);
    if ((vb_u64)v < 0x100000000ull) {
        void *p = vb_ptr_try(v, 1);
        if (p && d3_ours((vbobj)p)) return d3_obj_as((vbobj)p, guid);
    }
    return nullptr;
}
/* the adapter of a software rasterizer for D3D_DRIVER_TYPE_WARP / REFERENCE / SOFTWARE: Mesa's lavapipe (llvmpipe),
   when Vulkan has it; 0 else (DXVK's first adapter) */
static void *d3_warp_adapter()
{
    typedef vb_i32 (*CF)(const void *, void **);
    CF cf = (CF)d3_sym(d3_lib_dxgi, "CreateDXGIFactory1");
    void *f = nullptr;
    if (!cf || cf(d3guid_IDXGIFactory1, &f) < 0 || !f) return nullptr;
    void *found = nullptr;
    for (uint32_t i = 0; !found && i < 16; i++) {
        void *ad = nullptr;
        if (((vb_i32 (*)(void *, uint32_t, void **))(*(void ***)f)[D3S_IDXGIFactory_EnumAdapters])(f, i, &ad) < 0 || !ad) break;
        nADESC d{};
        ((vb_i32 (*)(void *, void *))(*(void ***)ad)[D3S_IDXGIAdapter_GetDesc])(ad, &d);
        QString name = QString::fromWCharArray(d.desc, (int)wcsnlen(d.desc, 128));
        if (d.vendor == 0x10005 && (name.contains("llvmpipe") || name.contains("lavapipe"))) found = ad;
        else d3n_release(ad);
    }
    d3n_release(f);
    return found;
}
typedef vb_i32 (*D3CreateDev)(void *, uint32_t, void *, uint32_t, const void *, uint32_t, uint32_t, void **, uint32_t *, void **);
/* D3D11CreateDevice(pAdapter, DriverType, Software, Flags, pFeatureLevels, FeatureLevels, SDKVersion, ppDevice,
   pFeatureLevel, ppImmediateContext); D3D11CreateDeviceAndSwapChain(... SDKVersion, pSwapChainDesc, ppSwapChain,
   ppDevice, pFeatureLevel, ppImmediateContext) */
static vb_i64 d3_create(vb_i32 argc, vb_dllarg *a, bool sc)
{
    if (argc < (sc ? 12 : 10)) return D3_E_INVALIDARG;
    if (!d3_load()) { d3_nofile("d3d11"); return 0; }
    void *adapter = d3a_obj(&a[0], d3guid_IDXGIAdapter), *warp = nullptr;
    uint32_t type = (uint32_t)d3a_int(&a[1]);
    if (!adapter && (type == 5 || type == 2 || type == 4)) {   /* WARP, REFERENCE, SOFTWARE: the software rasterizer */
        if ((warp = d3_warp_adapter())) { adapter = warp; type = 0; }
        else type = 1;
    }
    int o = sc ? 2 : 0;                         /* (ppDevice ... after the swap chain's two) */
    void *dev = nullptr, *ctx = nullptr, *chain = nullptr;
    uint32_t fl = 0;
    bool want_dev = d3a_ptr(&a[7 + o]) != nullptr, want_ctx = d3a_ptr(&a[9 + o]) != nullptr;
    vb_i32 hr;
    void *win = nullptr;
    D3CreateDev f = (D3CreateDev)d3_sym(d3_lib_d3d11, "D3D11CreateDevice");
    const vbSCDESC *s = sc ? (const vbSCDESC *)d3a_ptr(&a[7]) : nullptr;
    bool want_chain = sc && d3a_ptr(&a[8]);
    /* (AndSwapChain: the device, then the swap chain of its factory - as Windows makes it - with the samples the device
       has, multisampling above) */
    hr = f ? f(adapter, type, nullptr, (uint32_t)d3a_int(&a[3]), d3a_ptr(&a[4]), (uint32_t)d3a_int(&a[5]),
               (uint32_t)d3a_int(&a[6]), (want_dev || want_chain) ? &dev : nullptr, &fl, want_ctx ? &ctx : nullptr) : D3_E_FAIL;
    if (hr >= 0 && want_chain && dev) {
        nSCDESC n{};
        if (s) {
            memcpy(n.mode, s->mode, sizeof n.mode); memcpy(n.sample, s->sample, sizeof n.sample);
            n.usage = s->usage; n.count = s->count; n.windowed = s->windowed; n.effect = s->effect; n.flags = s->flags;
            win = n.window = s->window ? d3_hwnd_in((vb_i32)s->window) : nullptr;
            n.sample[0] = d3_ms_count(dev, n.mode[4], s->sample[0]);
        }
        void *xd = nullptr, *ad = nullptr, *fac = nullptr;
        if (s && s->window && !win) hr = D3_DXGI_INVALID_CALL;
        else if (!s) hr = D3_E_INVALIDARG;
        else if (d3n_qi(dev, d3guid_IDXGIDevice, &xd) < 0 || !xd ||
                 ((vb_i32 (*)(void *, void **))(*(void ***)xd)[D3S_IDXGIDevice_GetAdapter])(xd, &ad) < 0 || !ad ||
                 ((vb_i32 (*)(void *, const void *, void **))(*(void ***)ad)[D3S_IDXGIObject_GetParent])(ad, d3guid_IDXGIFactory, &fac) < 0 || !fac)
            hr = D3_E_FAIL;
        else hr = ((vb_i32 (*)(void *, void *, void *, void **))(*(void ***)fac)[D3S_IDXGIFactory_CreateSwapChain])(fac, dev, &n, &chain);
        d3n_release(fac); d3n_release(ad); d3n_release(xd);
        if (chain) d3_ms_note(chain, s->sample[0], n.sample[0]);
        if (hr < 0) {                           /* (none of them, as Windows when the swap chain fails) */
            d3n_release(dev); d3n_release(ctx); dev = ctx = nullptr;
        }
    }
    if (dev && !want_dev) { d3n_release(dev); dev = nullptr; }
    d3n_release(warp);
    if (d3_trace()) fprintf(stderr, "d3d11: D3D11CreateDevice%s type %u: %08x level %x\n", sc ? "AndSwapChain" : "", type,
                            (unsigned)hr, fl);
    if (chain && win) d3_chain_add(chain, win);
    if (sc) d3_out_obj(&a[8], d3_wrap(chain, d3guid_IDXGISwapChain));
    d3_out_obj(&a[7 + o], d3_wrap(dev, d3guid_ID3D11Device));
    if (vb_u32 *p = (vb_u32 *)d3a_ptr(&a[8 + o])) *p = fl;
    d3_out_obj(&a[9 + o], d3_wrap(ctx, d3guid_ID3D11DeviceContext));
    return hr;
}
static vb_i64 d3_D3D11CreateDevice(vb_i32 argc, vb_dllarg *a) { return d3_create(argc, a, false); }
static vb_i64 d3_D3D11CreateDeviceAndSwapChain(vb_i32 argc, vb_dllarg *a) { return d3_create(argc, a, true); }
/* CreateDXGIFactory(riid, ppFactory), CreateDXGIFactory1 (riid, ppFactory), CreateDXGIFactory2(Flags, riid, ppFactory) */
static vb_i64 d3_factory(vb_i32 argc, vb_dllarg *a, const char *name, int first)
{
    if (argc < first + 2) return D3_E_INVALIDARG;
    if (!d3_load()) { d3_nofile("dxgi"); return 0; }
    const unsigned char *riid = (const unsigned char *)d3a_ptr(&a[first]);
    void *f = nullptr;
    vb_i32 hr;
    if (first) hr = ((vb_i32 (*)(uint32_t, const void *, void **))d3_sym(d3_lib_dxgi, name))((uint32_t)d3a_int(&a[0]), riid, &f);
    else hr = ((vb_i32 (*)(const void *, void **))d3_sym(d3_lib_dxgi, name))(riid, &f);
    d3_out_obj(&a[first + 1], d3_wrap(f, riid));
    return hr;
}
static vb_i64 d3_CreateDXGIFactory(vb_i32 argc, vb_dllarg *a) { return d3_factory(argc, a, "CreateDXGIFactory", 0); }
static vb_i64 d3_CreateDXGIFactory1(vb_i32 argc, vb_dllarg *a) { return d3_factory(argc, a, "CreateDXGIFactory1", 0); }
static vb_i64 d3_CreateDXGIFactory2(vb_i32 argc, vb_dllarg *a) { return d3_factory(argc, a, "CreateDXGIFactory2", 1); }
static vb_i64 d3_DXGIGetDebugInterface1(vb_i32 argc, vb_dllarg *a)   /* (no debug layer of DXGI: E_NOINTERFACE) */
{
    if (argc >= 3) d3_out_obj(&a[2], nullptr);
    return D3_E_NOINTERFACE;
}

/* ---------------------------------------------------------------- HLSL (vkd3d-utils: the functions of d3dcompiler_47)
 * The include handler of D3DCompileFromFile and of D3D_COMPILE_STANDARD_FILE_INCLUDE (1): a file relative to the
 * folder of the file that includes it, then of the main file, then the current folder - as Windows' standard one;
 * backslashes of the program's paths are slashes here. pInclude 0: no #include (an error of the compiler). */
#define D3MS __attribute__((ms_abi))                 /* (vkd3d's COM and functions: the convention of Windows) */
struct d3inc;
static D3MS vb_i32 d3inc_open(d3inc *self, uint32_t type, const char *name, const void *parent, const void **data, uint32_t *bytes);
static D3MS vb_i32 d3inc_close(d3inc *self, const void *data);
static void *const d3inc_vtbl[] = { (void *)d3inc_open, (void *)d3inc_close };
struct d3inc { void *const *vtbl = d3inc_vtbl; QString main; std::map<const void *, QString> dirs; std::vector<QByteArray *> keep; };
static QString d3_unix(QString p) { p.replace('\\', '/'); return p; }
static D3MS vb_i32 d3inc_open(d3inc *self, uint32_t type, const char *name, const void *parent, const void **data, uint32_t *bytes)
{
    (void)type;
    QString n = d3_unix(QString::fromLocal8Bit(name));
    QStringList dirs;
    auto it = self->dirs.find(parent);
    if (it != self->dirs.end()) dirs << it->second;
    if (!self->main.isEmpty()) dirs << QFileInfo(self->main).absolutePath();
    dirs << QDir::currentPath();
    for (const QString &d : dirs) {
        QString f = QFileInfo(n).isAbsolute() ? n : d + "/" + n;
        QByteArray fb = f.toUtf8();
        char path[4096];
        snprintf(path, sizeof path, "%s", fb.constData());
        vbos_ci_path(path);                     /* (the case of the names as on the disk, as Windows finds them) */
        QFile file(QString::fromUtf8(path));
        if (!file.open(QIODevice::ReadOnly)) continue;
        QByteArray *b = new QByteArray(file.readAll());
        self->keep.push_back(b);
        self->dirs[b->constData()] = QFileInfo(file).absolutePath();
        *data = b->constData();
        *bytes = (uint32_t)b->size();
        return D3_S_OK;
    }
    *data = nullptr; *bytes = 0;
    return (vb_i32)0x80070002;                  /* HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) */
}
static D3MS vb_i32 d3inc_close(d3inc *, const void *) { return D3_S_OK; }
/* a blob of vkd3d: one of ours with its bytes (vkd3d's released) */
static d3if *d3_blob(void *b)
{
    if (!b) return nullptr;
    const char *p = ((const char *(D3MS *)(void *))(*(void ***)b)[3])(b);
    size_t n = ((size_t (D3MS *)(void *))(*(void ***)b)[4])(b);
    QByteArray *bytes = new QByteArray(p, p ? (int)qMin<size_t>(n, 0x7FFF0000) : 0);
    ((vb_u32 (D3MS *)(void *))(*(void ***)b)[2])(b);
    vbobj o = vb_onew(&d3_class);
    if (!o) { delete bytes; return nullptr; }
    d3w *w = (d3w *)o;
    w->own = bytes;
    vb_oaddref(o);                              /* the reference of the caller */
    d3_ownif_on();
    return d3_if_for(w, d3guid_ID3D10Blob, nullptr);
}
/* D3D_SHADER_MACRO[] of the program (32-bit: two VarPtr / StrPtr numbers of ANSI strings, ended by two 0) */
static const nMACRO *d3_macros(void *p, std::vector<nMACRO> &buf)
{
    const vbMACRO *s = (const vbMACRO *)p;
    if (!s) return nullptr;
    for (int i = 0; i < 256; i++) {
        buf.push_back(nMACRO{ (const char *)d3_ptr(s[i].name), (const char *)d3_ptr(s[i].def) });
        if (!s[i].name) break;
    }
    if (buf.empty() || buf.back().name) buf.push_back(nMACRO{ nullptr, nullptr });
    return buf.data();
}
typedef vb_i32 (D3MS *D3Compile2)(const void *, size_t, const char *, const void *, void *, const char *, const char *, uint32_t,
                             uint32_t, uint32_t, const void *, size_t, void **, void **);
static vb_i64 d3_compile(const QByteArray &src, const char *srcname, const QString &mainpath, void *defs, vb_i64 inc,
                         const char *entry, const char *target, uint32_t f1, uint32_t f2, vb_dllarg *code, vb_dllarg *errs)
{
    if (!d3_load_compiler()) { d3_nofile("d3dcompiler_47"); return 0; }
    D3Compile2 f = (D3Compile2)d3_sym(d3_lib_utils, "D3DCompile2");
    std::vector<nMACRO> mb;
    d3inc ih;
    ih.main = mainpath;
    void *blob = nullptr, *err = nullptr;
    vb_i32 hr = f ? f(src.constData(), (size_t)src.size(), srcname, d3_macros(defs, mb), inc ? (void *)&ih : nullptr, entry,
                      target, f1, f2, 0, nullptr, 0, code && d3a_ptr(code) ? &blob : nullptr,
                      errs && d3a_ptr(errs) ? &err : nullptr) : D3_E_FAIL;
    for (QByteArray *b : ih.keep) delete b;
    if (d3_trace()) fprintf(stderr, "d3d11: D3DCompile %s %s %s: %08x\n", srcname ? srcname : "", entry ? entry : "",
                            target ? target : "", (unsigned)hr);
    if (code) d3_out_obj(code, d3_blob(blob));
    if (errs) d3_out_obj(errs, d3_blob(err));
    return hr;
}
static const char *d3a_astr(vb_dllarg *a) { return (const char *)d3a_ptr(a); }   /* an LPCSTR argument */
/* D3DCompileFromFile(pFileName (LPCWSTR), pDefines, pInclude, pEntrypoint, pTarget, Flags1, Flags2, ppCode, ppErrorMsgs) */
static vb_i64 d3_D3DCompileFromFile(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 9) return D3_E_INVALIDARG;
    QString name = d3_unix(a[0].kind == VBD_STR ? astr(&a[0]) : wstr_arg(&a[0]));
    QByteArray nb = name.toUtf8();
    char path[4096];
    snprintf(path, sizeof path, "%s", nb.constData());
    vbos_ci_path(path);
    QFile file(QString::fromUtf8(path));
    if (!file.open(QIODevice::ReadOnly)) {
        d3_out_obj(&a[7], nullptr);
        d3_out_obj(&a[8], nullptr);
        return (vb_i32)0x80070002;              /* HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND), as d3dcompiler_47 */
    }
    QByteArray src = file.readAll();
    QString full = QFileInfo(file).absoluteFilePath();
    QByteArray srcname = (a[0].kind == VBD_STR ? astr(&a[0]) : wstr_arg(&a[0])).toLocal8Bit();   /* (the name as given) */
    return d3_compile(src, srcname.constData(), full, d3a_ptr(&a[1]), d3a_int(&a[2]), d3a_astr(&a[3]), d3a_astr(&a[4]),
                      (uint32_t)d3a_int(&a[5]), (uint32_t)d3a_int(&a[6]), &a[7], &a[8]);
}
/* D3DCompile(pSrcData, SrcDataSize, pSourceName, pDefines, pInclude, pEntrypoint, pTarget, Flags1, Flags2, ppCode,
   ppErrorMsgs); D3DCompile2 has SecondaryDataFlags, pSecondaryData, SecondaryDataSize before ppCode */
static vb_i64 d3_D3DCompile(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 11) return D3_E_INVALIDARG;
    const char *src = (const char *)d3a_ptr(&a[0]);
    vb_i64 n = d3a_int(&a[1]);
    QByteArray s = src && n > 0 ? QByteArray(src, (int)n) : QByteArray();
    const char *sn = d3a_astr(&a[2]);
    bool two = argc >= 14;
    return d3_compile(s, sn, sn ? d3_unix(QString::fromLocal8Bit(sn)) : QString(), d3a_ptr(&a[3]), d3a_int(&a[4]),
                      d3a_astr(&a[5]), d3a_astr(&a[6]), (uint32_t)d3a_int(&a[7]), (uint32_t)d3a_int(&a[8]),
                      &a[two ? 12 : 9], &a[two ? 13 : 10]);
}
/* the functions of a blob in, a blob out: D3DCreateBlob(Size, ppBlob), D3DDisassemble(pSrcData, SrcDataSize, Flags,
   szComments, ppDisassembly), D3DGetBlobPart(pSrcData, SrcDataSize, Part, Flags, ppPart), D3DStripShader(pShaderBytecode,
   BytecodeLength, uStripFlags, ppStrippedBlob), D3DGet[Input|Output|InputAndOutput]SignatureBlob(pSrcData, SrcDataSize,
   ppSignatureBlob), D3DGetDebugInfo(pSrcData, SrcDataSize, ppDebugInfo), D3DPreprocess(pSrcData, SrcDataSize,
   pSourceName, pDefines, pInclude, ppCodeText, ppErrorMsgs), D3DReflect(pSrcData, SrcDataSize, pInterface, ppReflector) */
static vb_i64 d3_blobfn(vb_i32 argc, vb_dllarg *a, const char *name)
{
    if (!d3_load_compiler()) { d3_nofile("d3dcompiler_47"); return 0; }
    void *f = d3_sym(d3_lib_utils, name);
    if (!f) return D3_E_NOTIMPL;
    void *b1 = nullptr, *b2 = nullptr;
    vb_i32 hr = D3_E_INVALIDARG;
    int out1 = -1, out2 = -1;
    if (!strcmp(name, "D3DReflect")) {         /* (its object is no interface of the type library: see README) */
        if (argc >= 4) d3_out_obj(&a[3], nullptr);
        return D3_E_NOTIMPL;
    }
    if (!strcmp(name, "D3DCreateBlob") && argc >= 2) {   /* (one of ours, of Size zero bytes) */
        vbobj o = vb_onew(&d3_class);
        if (!o) return D3_E_OUTOFMEMORY;
        ((d3w *)o)->own = new QByteArray((int)qMin<vb_i64>(qMax<vb_i64>(d3a_int(&a[0]), 0), 0x7FFF0000), '\0');
        vb_oaddref(o);
        d3_ownif_on();
        d3_out_obj(&a[1], d3_if_for((d3w *)o, d3guid_ID3D10Blob, nullptr));
        return D3_S_OK;
    } else if (!strcmp(name, "D3DDisassemble") && argc >= 5) {
        hr = ((vb_i32 (D3MS *)(const void *, size_t, uint32_t, const char *, void **))f)(d3a_ptr(&a[0]), (size_t)(vb_u32)d3a_int(&a[1]),
              (uint32_t)d3a_int(&a[2]), d3a_astr(&a[3]), &b1); out1 = 4;
    } else if (!strcmp(name, "D3DGetBlobPart") && argc >= 5) {
        hr = ((vb_i32 (D3MS *)(const void *, size_t, uint32_t, uint32_t, void **))f)(d3a_ptr(&a[0]), (size_t)(vb_u32)d3a_int(&a[1]),
              (uint32_t)d3a_int(&a[2]), (uint32_t)d3a_int(&a[3]), &b1); out1 = 4;
    } else if (!strcmp(name, "D3DStripShader") && argc >= 4) {
        hr = ((vb_i32 (D3MS *)(const void *, size_t, uint32_t, void **))f)(d3a_ptr(&a[0]), (size_t)(vb_u32)d3a_int(&a[1]),
              (uint32_t)d3a_int(&a[2]), &b1); out1 = 3;
    } else if (!strcmp(name, "D3DPreprocess") && argc >= 7) {
        d3inc ih;
        const char *sn = d3a_astr(&a[2]);
        ih.main = sn ? d3_unix(QString::fromLocal8Bit(sn)) : QString();
        std::vector<nMACRO> mb;
        hr = ((vb_i32 (D3MS *)(const void *, size_t, const char *, const void *, void *, void **, void **))f)(d3a_ptr(&a[0]),
              (size_t)(vb_u32)d3a_int(&a[1]), sn, d3_macros(d3a_ptr(&a[3]), mb), d3a_int(&a[4]) ? (void *)&ih : nullptr, &b1, &b2);
        for (QByteArray *b : ih.keep) delete b;
        out1 = 5; out2 = 6;
    } else if (argc >= 3) {                     /* the signature blobs, D3DGetDebugInfo */
        hr = ((vb_i32 (D3MS *)(const void *, size_t, void **))f)(d3a_ptr(&a[0]), (size_t)(vb_u32)d3a_int(&a[1]), &b1); out1 = 2;
    }
    if (out1 >= 0) d3_out_obj(&a[out1], d3_blob(b1));
    if (out2 >= 0) d3_out_obj(&a[out2], d3_blob(b2));
    return hr;
}
#define D3BLOBFN(n) static vb_i64 d3_##n(vb_i32 argc, vb_dllarg *a) { return d3_blobfn(argc, a, #n); }
D3BLOBFN(D3DCreateBlob) D3BLOBFN(D3DDisassemble) D3BLOBFN(D3DGetBlobPart) D3BLOBFN(D3DStripShader) D3BLOBFN(D3DPreprocess)
D3BLOBFN(D3DReflect) D3BLOBFN(D3DGetInputSignatureBlob) D3BLOBFN(D3DGetOutputSignatureBlob)
D3BLOBFN(D3DGetInputAndOutputSignatureBlob) D3BLOBFN(D3DGetDebugInfo)

/* the procedures of the runtime for the libraries d3d11, dxgi, d3dcompiler_NN (api_hook of vbforms.cpp) */
static vb_apiext d3d_api(const char *lib, const char *name)
{
    static const struct { const char *lib, *name; vb_apiext f; } t[] = {
        { "d3d11", "D3D11CreateDevice", d3_D3D11CreateDevice },
        { "d3d11", "D3D11CreateDeviceAndSwapChain", d3_D3D11CreateDeviceAndSwapChain },
        { "dxgi", "CreateDXGIFactory", d3_CreateDXGIFactory }, { "dxgi", "CreateDXGIFactory1", d3_CreateDXGIFactory1 },
        { "dxgi", "CreateDXGIFactory2", d3_CreateDXGIFactory2 }, { "dxgi", "DXGIGetDebugInterface1", d3_DXGIGetDebugInterface1 },
        { "d3dcompiler", "D3DCompile", d3_D3DCompile }, { "d3dcompiler", "D3DCompile2", d3_D3DCompile },
        { "d3dcompiler", "D3DCompileFromFile", d3_D3DCompileFromFile }, { "d3dcompiler", "D3DCreateBlob", d3_D3DCreateBlob },
        { "d3dcompiler", "D3DDisassemble", d3_D3DDisassemble }, { "d3dcompiler", "D3DGetBlobPart", d3_D3DGetBlobPart },
        { "d3dcompiler", "D3DStripShader", d3_D3DStripShader }, { "d3dcompiler", "D3DPreprocess", d3_D3DPreprocess },
        { "d3dcompiler", "D3DReflect", d3_D3DReflect }, { "d3dcompiler", "D3DGetInputSignatureBlob", d3_D3DGetInputSignatureBlob },
        { "d3dcompiler", "D3DGetOutputSignatureBlob", d3_D3DGetOutputSignatureBlob },
        { "d3dcompiler", "D3DGetInputAndOutputSignatureBlob", d3_D3DGetInputAndOutputSignatureBlob },
        { "d3dcompiler", "D3DGetDebugInfo", d3_D3DGetDebugInfo },
    };
    if (!lib || !name) return nullptr;
    const char *l = lib;
    if (!strncmp(lib, "d3dcompiler_", 12)) l = "d3dcompiler";     /* (d3dcompiler_47, _46, _43 ...) */
    for (auto &e : t) if (!strcmp(e.lib, l) && !strcmp(e.name, name)) return e.f;
    return nullptr;
}

/* the hooks of vbforms.cpp's Init: ours first, then the shell's objects (shellns.inc, shellops.inc) */
static int shx_nslots(void *p);
static int d3_nslots_chain(void *p) { int n = d3_nslots(p); return n >= 0 ? n : shx_nslots(p); }
static vbvar d3_vtcall_chain(vbobj o, const vb_comcall *d, vb_i32 kind, vb_i32 argc, vbvar *argv, int *done)
{
    vbvar r = d3_vtcall(o, d, kind, argc, argv, done);
    return *done ? r : shns_vtcall(o, d, kind, argc, argv, done);
}
/* dll.c: object variables ByRef to a slot of our vtables as they are (vbobj *: the arrays of objects of the members) */
static int d3_rawobj(void *p) { return d3_of(p) != nullptr; }
#endif /* !_WIN32 */
