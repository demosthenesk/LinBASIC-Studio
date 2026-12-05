/* shellimg.inc - the shell's image objects of Windows written again for Linux (Phase 20.17+): ShellImageDataFactory
 * (CLSID 66E4E4FB-F385-4DD0-8D74-A2EFD1BC6178) and the IShellImageData it makes (shimgvw.dll of Windows): a picture
 * file, its frames (an animated GIF), their delays, drawn into a DC of the program. fafalone's ucAniGif plays a GIF
 * with them (New ShellImageDataFactory, CreateImageFromFile, Decode, IsAnimated, GetDelay, GetSize, NextFrame, Draw).
 * The factory's members go by name (late binding, vb_com_call); IShellImageData is called through its vtable (the
 * methods of oleexp have pointers and records), so it is a vtable of our own, as the DirectX objects (dx.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <QImageReader>

struct ShImg;
static void *shns_iface(vbobj o, const char *iid);   /* (shellns.inc: the Printers folder of the shell) */
static vbobj shns_object(void *p);
static bool shns_ours(vbobj o);
static const vb_class *shns_cls(int kind);
struct shimg_itf { void *const *vtbl; ShImg *self; };
struct ShImg {
    vbobjh h;
    shimg_itf itf;
    QString path;
    std::vector<QImage> frames;
    std::vector<int> delays;                    /* ms */
    int cur = 0;
    bool decoded = false;
    QSize size;
};
static const vb_class *shimg_class(void);
static std::set<const void *> shimg_live;        /* (the interface pointers of the live images) */
#define SHIMG_OK 0
#define SHIMG_FALSE 1
#define SHIMG_FAIL ((vb_i32)0x80004005)
#define SHIMG_NOTIMPL ((vb_i32)0x80004001)
static ShImg *shimg_of(void *t) { return t ? ((shimg_itf *)t)->self : nullptr; }

static vb_i32 shimg_qi(void *t, const void *riid, void **pv)   /* (a reference for the pointer: vb_com_from_unk takes it) */
{
    (void)riid;
    if (!pv) return (vb_i32)0x80004003;
    *pv = t;
    if (ShImg *s = shimg_of(t)) vb_oaddref((vbobj)s);
    return SHIMG_OK;
}
static vb_u32 shimg_addref(void *t) { (void)t; return 1; }
static vb_u32 shimg_release(void *t) { (void)t; return 1; }
static void shimg_load(ShImg *s)
{
    if (s->decoded) return;
    s->decoded = true;
    QImageReader r(s->path);
    r.setAutoTransform(true);
    s->frames.clear(); s->delays.clear();
    for (int i = 0; i < 4096; i++) {
        QImage f = r.read();
        if (f.isNull()) break;
        s->frames.push_back(f.convertToFormat(QImage::Format_ARGB32));
        int d = r.nextImageDelay();
        s->delays.push_back(d > 0 ? d : 100);
        if (!r.supportsAnimation() || !r.canRead()) break;
    }
    if (!s->frames.empty()) s->size = s->frames[0].size();
}
static vb_i32 shimg_Decode(void *t, vb_i64 flags, vb_i64 cx, vb_i64 cy)   /* (SHIMGDEC_DEFAULT ...: the full picture) */
{
    (void)flags; (void)cx; (void)cy;
    ShImg *s = shimg_of(t);
    if (!s) return SHIMG_FAIL;
    shimg_load(s);
    return s->frames.empty() ? SHIMG_FAIL : SHIMG_OK;
}
/* Draw(hdc, RECT *prcDest, RECT *prcSrc): the frame into the DC, scaled from the source rectangle (none: all) */
static vb_i32 shimg_Draw(void *t, vb_i64 hdc, const vb_i32 *dst, const vb_i32 *src)
{
    ShImg *s = shimg_of(t);
    if (!s || !dst) return SHIMG_FAIL;
    shimg_load(s);
    if (s->frames.empty()) return SHIMG_FAIL;
    Gfx *g = gfx_of_dc((vb_i32)hdc);
    if (!g) return SHIMG_FAIL;
    const QImage &f = s->frames[(size_t)s->cur % s->frames.size()];
    QRect sr = src ? QRect(src[0], src[1], src[2] - src[0], src[3] - src[1]) : f.rect();
    if (sr.width() <= 0 || sr.height() <= 0) sr = f.rect();
    QRect dr(dst[0], dst[1], dst[2] - dst[0], dst[3] - dst[1]);
    {
        QPainter p(&g->img);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawImage(dr, f, sr);
    }
    gfx_update(g);
    return SHIMG_OK;
}
static vb_i32 shimg_NextFrame(void *t)
{
    ShImg *s = shimg_of(t);
    if (!s) return SHIMG_FAIL;
    shimg_load(s);
    if (s->frames.size() < 2) return SHIMG_FALSE;
    s->cur = (s->cur + 1) % (int)s->frames.size();
    return SHIMG_OK;
}
static vb_i32 shimg_NextPage(void *t) { (void)t; return SHIMG_FALSE; }
static vb_i32 shimg_PrevPage(void *t) { (void)t; return SHIMG_FALSE; }
static vb_i32 shimg_IsTransparent(void *t)
{
    ShImg *s = shimg_of(t);
    if (!s) return SHIMG_FAIL;
    shimg_load(s);
    return !s->frames.empty() && s->frames[0].hasAlphaChannel() ? SHIMG_OK : SHIMG_FALSE;
}
static vb_i32 shimg_IsAnimated(void *t)
{
    ShImg *s = shimg_of(t);
    if (!s) return SHIMG_FAIL;
    shimg_load(s);
    return s->frames.size() > 1 ? SHIMG_OK : SHIMG_FALSE;
}
static vb_i32 shimg_false(void *t) { (void)t; return SHIMG_FALSE; }
static vb_i32 shimg_true(void *t) { (void)t; return SHIMG_OK; }
static vb_i32 shimg_IsDecoded(void *t) { ShImg *s = shimg_of(t); return s && s->decoded ? SHIMG_OK : SHIMG_FALSE; }
static vb_i32 shimg_GetCurrentPage(void *t, vb_i32 *p) { (void)t; if (p) *p = 0; return SHIMG_OK; }
static vb_i32 shimg_GetPageCount(void *t, vb_i32 *p) { (void)t; if (p) *p = 1; return SHIMG_OK; }
static vb_i32 shimg_SelectPage(void *t, vb_i64 i) { (void)t; return i == 0 ? SHIMG_OK : SHIMG_FAIL; }
static vb_i32 shimg_GetSize(void *t, vb_i32 *sz)
{
    ShImg *s = shimg_of(t);
    if (!s || !sz) return SHIMG_FAIL;
    shimg_load(s);
    sz[0] = s->size.width(); sz[1] = s->size.height();
    return SHIMG_OK;
}
static vb_i32 shimg_notimpl(void *t) { (void)t; return SHIMG_NOTIMPL; }
static vb_i32 shimg_GetDelay(void *t, vb_i32 *ms)
{
    ShImg *s = shimg_of(t);
    if (!s || !ms) return SHIMG_FAIL;
    shimg_load(s);
    *ms = s->delays.empty() ? 0 : s->delays[(size_t)s->cur % s->delays.size()];
    return SHIMG_OK;
}
static vb_i32 shimg_GetResolution(void *t, vb_i32 *x, vb_i32 *y) { (void)t; if (x) *x = 96; if (y) *y = 96; return SHIMG_OK; }
/* IShellImageData (shimgdata.h): IUnknown, then Decode ... ReplaceFrame (30 methods) */
static void *const shimg_vtbl[] = {
    (void *)shimg_qi, (void *)shimg_addref, (void *)shimg_release,
    (void *)shimg_Decode, (void *)shimg_Draw, (void *)shimg_NextFrame, (void *)shimg_NextPage, (void *)shimg_PrevPage,
    (void *)shimg_IsTransparent, (void *)shimg_IsAnimated, (void *)shimg_false /* IsVector */,
    (void *)shimg_false /* IsMultipage */, (void *)shimg_false /* IsEditable */, (void *)shimg_true /* IsPrintable */,
    (void *)shimg_IsDecoded, (void *)shimg_GetCurrentPage, (void *)shimg_GetPageCount, (void *)shimg_SelectPage,
    (void *)shimg_GetSize, (void *)shimg_notimpl /* GetRawDataFormat */, (void *)shimg_notimpl /* GetPixelFormat */,
    (void *)shimg_GetDelay, (void *)shimg_notimpl /* GetProperties */, (void *)shimg_notimpl /* Rotate */,
    (void *)shimg_notimpl /* Scale */, (void *)shimg_notimpl /* DiscardEdit */, (void *)shimg_notimpl /* SetEncoderParams */,
    (void *)shimg_notimpl /* DisplayName */, (void *)shimg_GetResolution, (void *)shimg_notimpl /* GetEncoderParams */,
    (void *)shimg_notimpl /* RegisterAbort */, (void *)shimg_notimpl /* CloneFrame */, (void *)shimg_notimpl /* ReplaceFrame */,
};
static void shimg_init(vbobj o)
{
    ShImg *s = (ShImg *)o;
    new (&s->path) QString(); new (&s->frames) std::vector<QImage>(); new (&s->delays) std::vector<int>(); new (&s->size) QSize();
    s->cur = 0; s->decoded = false;
    s->itf.vtbl = shimg_vtbl; s->itf.self = s;
    o->ext = (void *)&s->itf;                   /* (vb_com_as: an object of the runtime, as it is) */
    shimg_live.insert(&s->itf);
}
static void shimg_clear(vbobj o)
{
    ShImg *s = (ShImg *)o;
    shimg_live.erase(&s->itf);
    s->path.~QString(); s->frames.~vector(); s->delays.~vector();
    o->ext = nullptr;
}
static vbvar shimg_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)name; (void)kind; (void)argc; (void)argv;
    *found = 0;
    return vb_v_empty();
}
static const vb_class *shimg_class(void)
{
    static vb_class c;
    if (!c.name) {
        memset(&c, 0, sizeof c);
        c.name = "IShellImageData"; c.size = (vb_i32)sizeof(ShImg); c.init = shimg_init; c.clear = shimg_clear;
        c.fallback = shimg_member;
    }
    return &c;
}

/* the factory, IShellImageDataFactory (a vtable too: oleexp): CreateIShellImageData(ppshimg),
   CreateImageFromFile(pszPath (StrPtr), ppshimg), CreateImageFromStream(pStream, ppshimg),
   GetDataFormatFromPath(pszPath, pDataFormat) */
struct ShFac { vbobjh h; shimg_itf itf; };
static const vb_class *shfac_class(void);
static vb_i32 shimg_give(QString path, void **pp)  /* a new IShellImageData; its reference goes to the caller */
{
    if (!pp) return (vb_i32)0x80004003;
    vbobj img = vb_onew(shimg_class());
    if (!img) return (vb_i32)0x8007000E;
    ((ShImg *)img)->path = path;
    vb_oaddref(img);                            /* (vb_com_from_unk: the reference of the pointer) */
    *pp = (void *)&((ShImg *)img)->itf;
    return SHIMG_OK;
}
static vb_i32 shfac_CreateIShellImageData(void *t, void **pp) { (void)t; return shimg_give(QString(), pp); }
static QString shimg_path_arg(vb_i64 p)         /* a StrPtr of the program, or a real pointer */
{
    const vb_wchar *w = p ? (const vb_wchar *)vb_ptr_try(p, 2) : nullptr;
    if (!w && p) w = (const vb_wchar *)(intptr_t)p;
    QString path;
    if (w) { int k = 0; while (w[k]) k++; path = QString::fromUtf16((const char16_t *)w, k); }
    path.replace('\\', '/');
    if (path.size() >= 2 && path[1] == ':') path = path.mid(2);
    return path;
}
static vb_i32 shfac_CreateImageFromFile(void *t, vb_i64 psz, void **pp)
{
    (void)t;
    QString path = shimg_path_arg(psz);
    if (pp) *pp = nullptr;
    if (path.isEmpty() || !QFileInfo::exists(path)) return (vb_i32)0x80070002;   /* (ERROR_FILE_NOT_FOUND) */
    return shimg_give(path, pp);
}
static vb_i32 shfac_CreateImageFromStream(void *t, void *stm, void **pp) { (void)t; (void)stm; if (pp) *pp = nullptr; return SHIMG_NOTIMPL; }
static vb_i32 shfac_GetDataFormatFromPath(void *t, vb_i64 psz, void *fmt) { (void)t; (void)psz; (void)fmt; return SHIMG_NOTIMPL; }
static void *const shfac_vtbl[] = {
    (void *)shimg_qi, (void *)shimg_addref, (void *)shimg_release,
    (void *)shfac_CreateIShellImageData, (void *)shfac_CreateImageFromFile, (void *)shfac_CreateImageFromStream,
    (void *)shfac_GetDataFormatFromPath,
};
static void shfac_init(vbobj o)
{
    ShFac *f = (ShFac *)o;
    f->itf.vtbl = shfac_vtbl; f->itf.self = nullptr;
    o->ext = (void *)&f->itf;
}
/* the members the compiler calls by name (no pointers nor records: vb_com_call): CreateImageFromFile(StrPtr(s), img),
   CreateIShellImageData(img); the image goes into the last argument (written back by the caller) */
static vbvar shfac_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)kind;
    *found = 1;
    std::string n = lower(name);
    if ((n == "createimagefromfile" && argc >= 2) || (n == "createishellimagedata" && argc >= 1)) {
        QString path;
        if (n == "createimagefromfile") {
            path = shimg_path_arg(vb_v2l(argv[0]));
            if (path.isEmpty() || !QFileInfo::exists(path)) {
                vb_vset(&argv[argc - 1], vb_v_obj(0));
                return vb_v_l((vb_i32)0x80070002);
            }
        }
        vbobj img = vb_onew(shimg_class());     /* (a temporary reference: the argument keeps it) */
        if (!img) return vb_v_l((vb_i32)0x8007000E);
        ((ShImg *)img)->path = path;
        vb_vset(&argv[argc - 1], vb_v_obj(img));
        return vb_v_l(SHIMG_OK);
    }
    if (n == "getdataformatfrompath" || n == "createimagefromstream") return vb_v_l(SHIMG_NOTIMPL);
    *found = 0;
    return vb_v_empty();
}
static const vb_class *shfac_class(void)
{
    static vb_class c;
    if (!c.name) {
        memset(&c, 0, sizeof c);
        c.name = "ShellImageDataFactory"; c.size = (vb_i32)sizeof(ShFac); c.init = shfac_init; c.fallback = shfac_member;
    }
    return &c;
}
static const vb_class *shx_com_class(const char *clsid);   /* (shellsrch.inc: FileOperation, ShellLibrary ...) */
/* comhost.c vb_com_class (New Lib.Class): the classes of the shell this runtime has */
static const vb_class *shell_com_class(const char *clsid)
{
    if (const vb_class *c = shx_com_class(clsid)) { vb_ownif = &dx_ownif_ops; return c; }
    if (clsid && !strcasecmp(clsid, "{66E4E4FB-F385-4DD0-8D74-A2EFD1BC6178}")) {
        vb_ownif = &dx_ownif_ops;                /* (vb_com_vtthis: the vtables of these objects, dx.inc) */
        return shfac_class();
    }
    if (clsid && !strcasecmp(clsid, "{4DF0C730-DF9D-4AE3-9153-AA6B82E9795A}")) {   /* KnownFolderManager (shellns.inc) */
        vb_ownif = &dx_ownif_ops;
        return shns_cls(1);
    }
    /* InternetSecurityManager (urlmon): MapUrlToZone leaves its zone 0, URLZONE_LOCAL_MACHINE - every member of the
       object of DragDropHelper does nothing and gives S_OK (fafalone's ucShellBrowse: GetFileEffectiveZone) */
    if (clsid && !strcasecmp(clsid, "{7B8A2D94-0AC9-11D1-896C-00C04FB6BFC4}")) { vb_ownif = &dx_ownif_ops; return shns_cls(8); }
    if (clsid && !strcasecmp(clsid, "{4657278A-411B-11D2-839A-00C04FD918D0}")) {   /* DragDropHelper (shellns.inc) */
        vb_ownif = &dx_ownif_ops;
        return shns_cls(8);
    }
    return nullptr;
}
/* dx.inc's hooks of com.c: the vtable of one of these objects, the object of such a pointer */
static bool shimg_ours_any(vbobj o)
{
    o = vb_oid(o);
    return o && (o->cls == shimg_class() || o->cls == shfac_class() || shns_ours(o));
}
static void *shimg_iface(vbobj o, const char *iid)
{
    o = vb_oid(o);
    if (!o) return nullptr;
    if (void *q = shns_iface(o, iid)) return q;
    if (void *q = imlo_iface(o)) return q;      /* (IImageList: winapi_ext.inc) */
    if (o->cls == shimg_class()) return (void *)&((ShImg *)o)->itf;
    if (o->cls == shfac_class()) return (void *)&((ShFac *)o)->itf;
    return nullptr;
}
static vbobj shimg_object(void *p)
{
    if (vbobj s = shns_object(p)) return s;
    if (!p || !shimg_live.count(p)) return nullptr;
    return (vbobj)((shimg_itf *)p)->self;       /* (the reference shimg_give counted) */
}
#endif
