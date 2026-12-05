/* dx_draw.inc - DirectDraw7 of DirectX 7 for VB (part of dx.inc): surfaces in memory in their pixel format (8 bits
 * with a palette, 16, 24, 32), Blt / BltFast / BltColorFill with color keys and stretching, Lock and the arrays over
 * a surface, the GDI of a surface (DrawLine ... DrawText, GetDC), clippers and palettes.
 *
 * The screen: windowed (DDSCL_NORMAL), the primary surface is the screen, and what is drawn on it goes into the
 * windows of the program under it (the client area of the window of the clipper, as DirectDraw clips); exclusive
 * (DDSCL_FULLSCREEN), the display mode is a picture of its own over the form, the form fills the screen and the
 * picture is scaled into it (LINBASIC_DX_WINDOWED=1: the form is the size of the mode, nothing scaled: tests). */

#define DDSD_CAPS 1
#define DDSD_HEIGHT 2
#define DDSD_WIDTH 4
#define DDSD_PITCH 8
#define DDSD_BACKBUFFERCOUNT 0x20
#define DDSD_LPSURFACE 0x800
#define DDSD_PIXELFORMAT 0x1000
#define DDSD_CKDESTBLT 0x4000
#define DDSD_CKSRCBLT 0x10000
#define DDSD_REFRESHRATE 0x40000
#define DDSCAPS_BACKBUFFER 4
#define DDSCAPS_COMPLEX 8
#define DDSCAPS_FLIP 0x10
#define DDSCAPS_FRONTBUFFER 0x20
#define DDSCAPS_OFFSCREENPLAIN 0x40
#define DDSCAPS_PRIMARYSURFACE 0x200
#define DDSCAPS_SYSTEMMEMORY 0x800
#define DDSCAPS_VIDEOMEMORY 0x4000
#define DDSCAPS_VISIBLE 0x8000
#define DDSCAPS_LOCALVIDMEM 0x10000000
#define DDPF_ALPHAPIXELS 1
#define DDPF_PALETTEINDEXED8 0x20
#define DDPF_RGB 0x40
#define DDSCL_FULLSCREEN 1
#define DDSCL_NORMAL 8
#define DDSCL_EXCLUSIVE 0x10
#define DDBLT_COLORFILL 0x400
#define DDBLT_DDFX 0x800
#define DDBLT_KEYDEST 0x2000
#define DDBLT_KEYDESTOVERRIDE 0x4000
#define DDBLT_KEYSRC 0x8000
#define DDBLT_KEYSRCOVERRIDE 0x10000
#define DDBLTFX_MIRRORLEFTRIGHT 2
#define DDBLTFX_MIRRORUPDOWN 4
#define DDBLTFAST_SRCCOLORKEY 1
#define DDBLTFAST_DESTCOLORKEY 2
#define DDCKEY_DESTBLT 2
#define DDCKEY_SRCBLT 8

struct DxPF { int bpp = 32; vb_u32 r = 0xFF0000, g = 0xFF00, b = 0xFF, a = 0; vb_i32 flags = DDPF_RGB; };
static DxPF dx_pf_of(int bpp)
{
    DxPF p; p.bpp = bpp;
    switch (bpp) {
    case 8: p.r = p.g = p.b = 0; p.flags = DDPF_RGB | DDPF_PALETTEINDEXED8; break;
    case 16: p.r = 0xF800; p.g = 0x7E0; p.b = 0x1F; break;
    default: break;                                /* 24, 32: 8 bits each, red high */
    }
    return p;
}
static void dx_pf_out(const DxPF &p, DX_DDPIXELFORMAT *o)
{
    memset(o, 0, sizeof *o);
    o->lSize = (vb_i32)sizeof *o; o->lFlags = p.flags; o->lRGBBitCount = p.bpp;
    o->lRBitMask = (vb_i32)p.r; o->lGBitMask = (vb_i32)p.g; o->lBBitMask = (vb_i32)p.b; o->lRGBAlphaBitMask = (vb_i32)p.a;
}

struct DxDraw;
struct DxScreen;
struct DxSurf : DxImpl {
    dxif *dd = nullptr;                          /* the DirectDraw7 (a reference) */
    int w = 0, h = 0, pitch = 0; DxPF pf; vb_i32 caps = 0;
    bool primary = false, back = false;
    std::vector<vb_u8> mem;
    std::vector<dxif *> chain;                   /* the primary of a flipping chain: its back buffers (references) */
    dxif *front = nullptr;                       /* a back buffer: its primary (no reference) */
    bool cks = false, ckd = false; vb_u32 cks_lo = 0, cks_hi = 0, ckd_lo = 0, ckd_hi = 0;
    dxif *clipper = nullptr, *palette = nullptr; /* references */
    bool locked = false;
    vb_i32 fore = 0, fill = 0, fontback = 0xFFFFFF; int fillstyle = 1, drawwidth = 1, drawstyle = 0; bool fonttrans = true;
    VFont font; QPoint pos;
    vb_i32 dc = 0; Gfx *dcg = nullptr; QImage dccopy;
    dxif *zbuf = nullptr;                        /* the z-buffer attached (AddAttachedSurface; a reference) */
    std::vector<float> zval;                     /* a z-buffer: the depths of Direct3D (0..1) */
    ~DxSurf() override;
    vb_u8 *px(int x, int y) { return mem.data() + (size_t)y * pitch + (size_t)x * (pf.bpp / 8); }
};
struct DxClip : DxImpl { vb_i32 hwnd = 0; std::vector<DX_RECT> list; };
struct DxPal : DxImpl { vb_u8 e[256][4]; vb_i32 caps = 0; std::vector<dxif *> users; };
struct DxModes : DxImpl { std::vector<DX_DDSURFACEDESC2> modes; };
struct DxDraw : DxImpl {
    vb_i32 hwnd = 0, coop = 0; bool coopset = false;
    int mw = 0, mh = 0, mbpp = 0;                /* the display mode of DDSCL_FULLSCREEN (0: the desktop's) */
    dxif *primary = nullptr;                     /* (no reference) */
    std::vector<DxSurf *> surfs;
    DxScreen *screen = nullptr;
    QPointer<QWidget> form; QRect form_geo; Qt::WindowStates form_state;
    ~DxDraw() override;
    bool exclusive() const { return (coop & DDSCL_FULLSCREEN) != 0; }
};
static QSize dx_desktop()
{
    QScreen *s = QGuiApplication::primaryScreen();
    return s ? s->geometry().size() : QSize(1024, 768);
}
static DxPF dx_display_pf(DxDraw *d) { return dx_pf_of(d && d->exclusive() && d->mbpp ? d->mbpp : dx_desktop_bpp()); }
static QSize dx_display_size(DxDraw *d)
{
    if (d && d->exclusive() && d->mw) return QSize(d->mw, d->mh);
    return dx_desktop();
}

/* ---------------------------------------------------------------- pixels */
static vb_u32 dx_get(DxSurf *s, int x, int y)
{
    const vb_u8 *p = s->px(x, y);
    switch (s->pf.bpp) {
    case 8: return p[0];
    case 16: return (vb_u32)(p[0] | p[1] << 8);
    case 24: return (vb_u32)(p[0] | p[1] << 8 | p[2] << 16);
    default: vb_u32 v; memcpy(&v, p, 4); return v;
    }
}
static void dx_put(DxSurf *s, int x, int y, vb_u32 v)
{
    vb_u8 *p = s->px(x, y);
    switch (s->pf.bpp) {
    case 8: p[0] = (vb_u8)v; break;
    case 16: p[0] = (vb_u8)v; p[1] = (vb_u8)(v >> 8); break;
    case 24: p[0] = (vb_u8)v; p[1] = (vb_u8)(v >> 8); p[2] = (vb_u8)(v >> 16); break;
    default: memcpy(p, &v, 4);
    }
}
static int dx_shift(vb_u32 m) { int s = 0; if (!m) return 0; while (!(m & 1)) { m >>= 1; s++; } return s; }
static int dx_bits(vb_u32 m) { int n = 0; while (m) { n += m & 1; m >>= 1; } return n; }
static const vb_u8 (*dx_palette_of(DxSurf *s))[4];
/* a pixel of the surface as 0xRRGGBB */
static vb_u32 dx_rgb(DxSurf *s, vb_u32 v, const vb_u8 (*pal)[4])
{
    if (s->pf.bpp == 8) return pal ? (vb_u32)(pal[v & 255][0] << 16 | pal[v & 255][1] << 8 | pal[v & 255][2]) : (v & 255) * 0x010101u;
    if (s->pf.bpp == 32 || s->pf.bpp == 24) return v & 0xFFFFFF;
    auto ch = [&](vb_u32 m) -> vb_u32 {
        int sh = dx_shift(m), n = dx_bits(m);
        if (!n) return 0;
        vb_u32 c = (v & m) >> sh;
        return n >= 8 ? c >> (n - 8) : (c << (8 - n)) | (c >> (2 * n - 8 > 0 ? 2 * n - 8 : 0));
    };
    return ch(s->pf.r) << 16 | ch(s->pf.g) << 8 | ch(s->pf.b);
}
/* 0xRRGGBB as a pixel of the surface (GDI: the high bits of each color; 8 bits: the nearest of the palette) */
static vb_u32 dx_pixel(DxSurf *s, vb_u32 rgb)
{
    if (s->pf.bpp == 8) {
        const vb_u8 (*pal)[4] = dx_palette_of(s);
        if (!pal) return (vb_u32)((((rgb >> 16) & 255) * 30 + ((rgb >> 8) & 255) * 59 + (rgb & 255) * 11) / 100);
        int best = 0; long bd = LONG_MAX;
        for (int i = 0; i < 256; i++) {
            long dr = (long)((rgb >> 16) & 255) - pal[i][0], dg = (long)((rgb >> 8) & 255) - pal[i][1], db = (long)(rgb & 255) - pal[i][2];
            long d = dr * dr + dg * dg + db * db;
            if (d < bd) { bd = d; best = i; }
        }
        return (vb_u32)best;
    }
    if (s->pf.bpp == 32 || s->pf.bpp == 24) return rgb & 0xFFFFFF;
    auto ch = [&](vb_u32 c, vb_u32 m) -> vb_u32 { int n = dx_bits(m); return n ? ((c >> (8 - n)) << dx_shift(m)) & m : 0; };
    return ch((rgb >> 16) & 255, s->pf.r) | ch((rgb >> 8) & 255, s->pf.g) | ch(rgb & 255, s->pf.b);
}
/* the whole surface as a picture (presenting it) */
static QImage dx_image(DxSurf *s, const QRect &r)
{
    QImage im(r.width(), r.height(), QImage::Format_RGB32);
    const vb_u8 (*pal)[4] = dx_palette_of(s);
    for (int y = 0; y < r.height(); y++) {
        QRgb *o = (QRgb *)im.scanLine(y);
        for (int x = 0; x < r.width(); x++) o[x] = 0xFF000000u | dx_rgb(s, dx_get(s, r.x() + x, r.y() + y), pal);
    }
    return im;
}

/* ---------------------------------------------------------------- the screen */
static DxDraw *dx_draw_of(DxSurf *s) { return dx_impl<DxDraw>(s->dd); }
struct DxScreen : public QWidget {
    DxDraw *dd;
    QImage frame;
    DxScreen(DxDraw *d, QWidget *parent) : QWidget(parent), dd(d)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_OpaquePaintEvent);
        setFocusPolicy(Qt::NoFocus);
        if (parent) parent->installEventFilter(this);
    }
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (o == parentWidget() && e->type() == QEvent::Resize) { setGeometry(parentWidget()->rect()); raise(); }
        return false;
    }
    QRect target() const
    {
        if (frame.isNull()) return rect();
        if (getenv("LINBASIC_DX_WINDOWED")) return QRect(0, 0, frame.width(), frame.height());
        QSize s = frame.size().scaled(size(), Qt::KeepAspectRatio);
        return QRect((width() - s.width()) / 2, (height() - s.height()) / 2, s.width(), s.height());
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), Qt::black);
        if (!frame.isNull()) p.drawImage(target(), frame);
    }
};
static void dx_present_exclusive(DxSurf *prim)
{
    DxDraw *d = dx_draw_of(prim);
    if (!d || !d->screen) return;
    d->screen->frame = dx_image(prim, QRect(0, 0, prim->w, prim->h));
    d->screen->update();
}
/* the Gfx of a window (a form, a PictureBox) and the place of its client area on the screen */
static Gfx *dx_gfx_of_hwnd(vb_i32 hwnd, QPoint *org)
{
    Gfx *g = gfx_of_dc(hwnd);
    if (!g || !g->w) return nullptr;
    QWidget *cw = g->w;
    QRect cr = cw->contentsRect();
    *org = cw->mapToGlobal(cr.topLeft());
    return g;
}
/* the windowed primary: what was drawn in the rectangle r (screen coordinates) goes into the window it is for */
static void dx_present_windowed(DxSurf *prim, const QRect &r)
{
    DxDraw *d = dx_draw_of(prim);
    DxClip *c = dx_impl<DxClip>(prim->clipper);
    vb_i32 hwnd = c && c->hwnd ? c->hwnd : d ? d->hwnd : 0;
    QPoint org;
    Gfx *g = hwnd ? dx_gfx_of_hwnd(hwnd, &org) : nullptr;
    if (!g || prim->mem.empty()) return;
    QRect cl(org, QSize(g->pw, g->ph));
    QRect a = r.intersected(cl).intersected(QRect(0, 0, prim->w, prim->h));
    if (a.isEmpty()) return;
    const vb_u8 (*pal)[4] = dx_palette_of(prim);
    for (int y = a.top(); y <= a.bottom(); y++) {
        int ly = y - org.y();
        if (ly < 0 || ly >= g->img.height()) continue;
        QRgb *o = (QRgb *)g->img.scanLine(ly);
        for (int x = a.left(); x <= a.right(); x++) {
            int lx = x - org.x();
            if (lx >= 0 && lx < g->img.width()) o[lx] = 0xFF000000u | dx_rgb(prim, dx_get(prim, x, y), pal);
        }
    }
    gfx_update(g);
}
static void dx_present(DxSurf *s, const QRect &r)
{
    if (!s->primary) return;
    DxDraw *d = dx_draw_of(s);
    if (d && d->exclusive()) dx_present_exclusive(s);
    else dx_present_windowed(s, r);
}
/* the windowed primary keeps no picture of the screen: the part a blit reads is what the windows show (black
   elsewhere); its memory is only the place a blit draws in before it goes into the windows */
static void dx_screen_alloc(DxSurf *s)
{
    if (s->mem.empty()) s->mem.assign((size_t)s->pitch * s->h, 0);
}

/* ---------------------------------------------------------------- surfaces */
static int dx_pitch(int w, int bpp) { return (w * bpp / 8 + 7) & ~7; }
DxSurf::~DxSurf()
{
    if (dc) dcs.erase(dc);
    delete dcg;
    for (dxif *b : chain) dx_release(b);
    chain.clear();
    if (zbuf) dx_release(zbuf);
    zbuf = nullptr;
    if (clipper) dx_release(clipper);
    if (palette) {
        DxPal *p = dx_impl<DxPal>(palette);
        if (p) p->users.erase(std::remove(p->users.begin(), p->users.end(), (dxif *)nullptr), p->users.end());
        dx_release(palette);
    }
    DxDraw *d = dd ? dx_impl<DxDraw>(dd) : nullptr;
    if (d) {
        d->surfs.erase(std::remove(d->surfs.begin(), d->surfs.end(), this), d->surfs.end());
        if (primary && d->primary && dx_impl<DxSurf>(d->primary) == this) d->primary = nullptr;
    }
    if (!mem.empty()) vb_aextern_drop(mem.data(), (vb_i64)mem.size());
    if (dd) dx_release(dd);
}
static const vb_u8 (*dx_palette_of(DxSurf *s))[4]
{
    DxPal *p = dx_impl<DxPal>(s->palette);
    if (!p && s->front) p = dx_impl<DxPal>(dx_impl<DxSurf>(s->front)->palette);
    if (!p) {                                    /* an 8-bit surface without one: the palette of the primary */
        DxDraw *d = dx_draw_of(s);
        DxSurf *pr = d ? dx_impl<DxSurf>(d->primary) : nullptr;
        if (pr && pr != s) p = dx_impl<DxPal>(pr->palette);
    }
    return p ? p->e : nullptr;
}
static dxif *dx_surface_new(dxif *ddif, int w, int h, const DxPF &pf, vb_i32 caps)
{
    DxSurf *s = new DxSurf;
    s->w = w; s->h = h; s->pf = pf; s->caps = caps; s->pitch = dx_pitch(w, pf.bpp);
    s->mem.assign((size_t)s->pitch * h, 0);
    s->font.name = "System"; s->font.size = 9.75; s->font.bold = true; s->font.weight = 700;
    dxif *r = dx_new("DirectDrawSurface7", s);
    if (!r) return nullptr;
    s->dd = ddif; dx_keep(ddif);
    if (DxDraw *d = dx_impl<DxDraw>(ddif)) d->surfs.push_back(s);
    return r;
}
static bool dx_rect_of(DxSurf *s, const DX_RECT *in, QRect *out)
{
    if (!in || (!in->Left && !in->Top && !in->Right && !in->Bottom)) { *out = QRect(0, 0, s->w, s->h); return true; }
    if (in->Left >= in->Right || in->Top >= in->Bottom) return false;
    *out = QRect(in->Left, in->Top, in->Right - in->Left, in->Bottom - in->Top);
    return true;
}
static bool dx_inside(DxSurf *s, const QRect &r) { return r.left() >= 0 && r.top() >= 0 && r.right() < s->w && r.bottom() < s->h; }

DXM(DirectDraw7, SetCooperativeLevel)(dxif *self, vb_i32 hdl, vb_i32 flags);
DXM(DirectDraw7, CreateSurface)(dxif *self, DX_DDSURFACEDESC2 *dd, dxif **retV)
{
    *retV = nullptr;
    DxDraw *d = dx_impl<DxDraw>(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (!d->coopset) return DDERR_NOCOOPERATIVELEVELSET;
    vb_i32 caps = dd->ddsCaps.lCaps;
    if (caps & DDSCAPS_PRIMARYSURFACE) {
        bool flip = (caps & DDSCAPS_FLIP) != 0;
        if (flip && !d->exclusive()) return DDERR_NOEXCLUSIVEMODE;
        if (d->primary) return DDERR_PRIMARYSURFACEALREADYEXISTS;
        if ((dd->lFlags & (DDSD_WIDTH | DDSD_HEIGHT)) || (dd->lFlags & DDSD_PIXELFORMAT)) return DXE_INVALIDARG;
        int nb = flip ? ((dd->lFlags & DDSD_BACKBUFFERCOUNT) ? dd->lBackBufferCount : 0) : 0;
        if (flip && nb < 1) return DXE_INVALIDARG;
        QSize sz = dx_display_size(d);
        DxPF pf = dx_display_pf(d);
        dxif *p = dx_surface_new(self, sz.width(), sz.height(), pf, caps | (flip ? DDSCAPS_FRONTBUFFER : 0) | DDSCAPS_VISIBLE |
                                 DDSCAPS_SYSTEMMEMORY);
        if (!p) return DXE_OUTOFMEMORY;
        DxSurf *ps = dx_impl<DxSurf>(p);
        ps->primary = true;
        if (!d->exclusive()) { ps->mem.clear(); ps->mem.shrink_to_fit(); }
        for (int i = 0; i < nb; i++) {
            dxif *b = dx_surface_new(self, sz.width(), sz.height(), pf, (caps & ~(DDSCAPS_PRIMARYSURFACE | DDSCAPS_FRONTBUFFER | DDSCAPS_VISIBLE)) | (i == 0 ? DDSCAPS_BACKBUFFER : 0) |
                                    DDSCAPS_SYSTEMMEMORY);
            if (!b) return DXE_OUTOFMEMORY;
            DxSurf *bs = dx_impl<DxSurf>(b);
            bs->back = true; bs->front = p;
            ps->chain.push_back(b);
        }
        d->primary = p;
        *retV = p;
        return DX_OK;
    }
    if (!(dd->lFlags & DDSD_WIDTH) || !(dd->lFlags & DDSD_HEIGHT) || dd->lWidth <= 0 || dd->lHeight <= 0) return DXE_INVALIDARG;
    DxPF pf = dx_display_pf(d);
    if ((caps & 0x20000) && (dd->lFlags & DDSD_PIXELFORMAT) && (dd->ddpfPixelFormat.lFlags & 0x400)) {   /* a z-buffer (DDPF_ZBUFFER) */
        int zb = dd->ddpfPixelFormat.lZBufferBitDepth ? dd->ddpfPixelFormat.lZBufferBitDepth : dd->ddpfPixelFormat.lRGBBitCount;
        if (zb != 16 && zb != 24 && zb != 32) return DDERR_INVALIDPIXELFORMAT;
        DxPF zp = dx_pf_of(zb); zp.flags = 0x400; zp.r = zp.g = zp.b = zp.a = 0;
        vb_i32 zc = caps;
        if (!(zc & (DDSCAPS_SYSTEMMEMORY | DDSCAPS_VIDEOMEMORY))) zc |= DDSCAPS_SYSTEMMEMORY;
        dxif *zr = dx_surface_new(self, dd->lWidth, dd->lHeight, zp, zc);
        if (!zr) return DXE_OUTOFMEMORY;
        DxSurf *zs = dx_impl<DxSurf>(zr);
        zs->zval.assign((size_t)dd->lWidth * dd->lHeight, 1.0f);
        *retV = zr;
        return DX_OK;
    }
    if (dd->lFlags & DDSD_PIXELFORMAT) {
        const DX_DDPIXELFORMAT &q = dd->ddpfPixelFormat;
        int bpp = q.lRGBBitCount;
        if (bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32) return DDERR_INVALIDPIXELFORMAT;
        pf = dx_pf_of(bpp);
        pf.flags = q.lFlags;
        if (bpp != 8) { pf.r = (vb_u32)q.lRBitMask; pf.g = (vb_u32)q.lGBitMask; pf.b = (vb_u32)q.lBBitMask; pf.a = (vb_u32)q.lRGBAlphaBitMask; }
        if (bpp != 8 && !pf.r && !pf.g && !pf.b) { DxPF z = dx_pf_of(bpp); pf.r = z.r; pf.g = z.g; pf.b = z.b; }
    }
    vb_i32 c = caps;
    if (!(c & (DDSCAPS_SYSTEMMEMORY | DDSCAPS_VIDEOMEMORY))) c |= DDSCAPS_SYSTEMMEMORY;
    if (c & DDSCAPS_VIDEOMEMORY) c |= DDSCAPS_LOCALVIDMEM;
    dxif *r = dx_surface_new(self, dd->lWidth, dd->lHeight, pf, c);
    if (!r) return DXE_OUTOFMEMORY;
    DxSurf *s = dx_impl<DxSurf>(r);
    if (dd->lFlags & DDSD_CKSRCBLT) { s->cks = true; s->cks_lo = (vb_u32)dd->ddckCKSrcBlt.low; s->cks_hi = (vb_u32)dd->ddckCKSrcBlt.high; }
    if (dd->lFlags & DDSD_CKDESTBLT) { s->ckd = true; s->ckd_lo = (vb_u32)dd->ddckCKDestBlt.low; s->ckd_hi = (vb_u32)dd->ddckCKDestBlt.high; }
    *retV = r;
    return DX_OK;
}
/* a picture file (BMP; what QImage reads) into a new surface: the size of the desc when it has one, else the
   picture's; stretched as StretchBlt does (COLORONCOLOR) */
static DXHR dx_from_image(dxif *self, const QImage &img0, DX_DDSURFACEDESC2 *dd, dxif **retV)
{
    DxDraw *d = dx_impl<DxDraw>(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (!d->coopset) return DDERR_NOCOOPERATIVELEVELSET;
    QImage img = img0.convertToFormat(QImage::Format_RGB32);
    int w = dd->lWidth > 0 ? dd->lWidth : img.width(), h = dd->lHeight > 0 ? dd->lHeight : img.height();
    vb_i32 caps = dd->ddsCaps.lCaps ? dd->ddsCaps.lCaps : DDSCAPS_OFFSCREENPLAIN;
    if (!(caps & (DDSCAPS_SYSTEMMEMORY | DDSCAPS_VIDEOMEMORY))) caps |= DDSCAPS_SYSTEMMEMORY;
    DxPF pf = dx_display_pf(d);
    if (dd->lFlags & DDSD_PIXELFORMAT) {
        int bpp = dd->ddpfPixelFormat.lRGBBitCount;
        if (bpp == 8 || bpp == 16 || bpp == 24 || bpp == 32) {
            pf = dx_pf_of(bpp); pf.flags = dd->ddpfPixelFormat.lFlags;
            if (bpp != 8 && dd->ddpfPixelFormat.lRBitMask) { pf.r = (vb_u32)dd->ddpfPixelFormat.lRBitMask; pf.g = (vb_u32)dd->ddpfPixelFormat.lGBitMask; pf.b = (vb_u32)dd->ddpfPixelFormat.lBBitMask; }
            /* a format with alpha (the 1555 / 4444 textures of the DX7 SDK IMCanvas): the picture's pixels get alpha
               0, the program sets it */
            if (bpp != 8 && (dd->ddpfPixelFormat.lFlags & DDPF_ALPHAPIXELS)) pf.a = (vb_u32)dd->ddpfPixelFormat.lRGBAlphaBitMask;
        }
    }
    dxif *r = dx_surface_new(self, w, h, pf, caps);
    if (!r) return DXE_OUTOFMEMORY;
    DxSurf *s = dx_impl<DxSurf>(r);
    for (int y = 0; y < h; y++) {
        const QRgb *sl = (const QRgb *)img.constScanLine((int)((vb_i64)(2 * y + 1) * img.height() / (2 * h)));
        for (int x = 0; x < w; x++) dx_put(s, x, y, dx_pixel(s, sl[(vb_i64)(2 * x + 1) * img.width() / (2 * w)] & 0xFFFFFF));
    }
    if (dd->lFlags & DDSD_CKSRCBLT) { s->cks = true; s->cks_lo = (vb_u32)dd->ddckCKSrcBlt.low; s->cks_hi = (vb_u32)dd->ddckCKSrcBlt.high; }
    *retV = r;
    return DX_OK;
}
static QString dx_path(const vb_wchar *f) { return native(dx_str(f)); }
DXM(DirectDraw7, CreateSurfaceFromFile)(dxif *self, vb_wchar *file, DX_DDSURFACEDESC2 *dd, dxif **retV)
{
    *retV = nullptr;
    QString p = dx_path(file);
    if (!QFileInfo(p).isFile()) return (DXHR)0x800A0035;    /* File not found (53) */
    QImage img(p);
    if (img.isNull()) return DXE_INVALIDARG;
    return dx_from_image(self, img, dd, retV);
}
DXM(DirectDraw7, CreateSurfaceFromResource)(dxif *self, vb_wchar *file, vb_wchar *resName, DX_DDSURFACEDESC2 *ddsd, dxif **retV)
{
    *retV = nullptr;
    (void)file;
    vb_i32 mk = vb_mark();
    vbobj po = vb_loadrespicture(vb_v_s(vs(dx_str(resName))), 0);   /* a bitmap of the resource file */
    Pic *pc = po ? pic_of(po) : nullptr;
    QImage img = pc ? pc->img : QImage();
    if (vb_errpend) { vb_release(mk); return DXE_INVALIDARG; }
    vb_release(mk);
    if (img.isNull()) return DXE_INVALIDARG;
    return dx_from_image(self, img, ddsd, retV);
}
DXM(DirectDraw7, DuplicateSurface)(dxif *self, dxif *ddIn, dxif **ddOut)
{
    *ddOut = nullptr;
    DxSurf *s = dx_impl<DxSurf>(ddIn);
    if (!s) return DXE_INVALIDARG;
    if (s->primary) return DXE_NOTIMPL;
    dxif *r = dx_surface_new(self, s->w, s->h, s->pf, s->caps);
    if (!r) return DXE_OUTOFMEMORY;
    DxSurf *n = dx_impl<DxSurf>(r);
    n->mem = s->mem;
    n->cks = s->cks; n->cks_lo = s->cks_lo; n->cks_hi = s->cks_hi;
    *ddOut = r;
    return DX_OK;
}

/* ---------------------------------------------------------------- cooperative level, display modes */
static void dx_leave_exclusive(DxDraw *d)
{
    delete d->screen;
    d->screen = nullptr;
    if (d->form) {
        if (!getenv("LINBASIC_DX_WINDOWED")) d->form->setWindowState(d->form_state);
        if (d->form_geo.isValid()) d->form->setGeometry(d->form_geo);
    }
    d->form = nullptr;
}
static void dx_enter_exclusive(DxDraw *d)
{
    QWidget *w = widget_of_hwnd(d->hwnd);
    w = w ? w->window() : nullptr;
    if (!w) return;
    if (d->form != w) {
        dx_leave_exclusive(d);
        d->form = w;
        d->form_geo = w->geometry();
        d->form_state = w->windowState();
    }
    if (!d->screen) {
        d->screen = new DxScreen(d, w);
        d->screen->setGeometry(w->rect());
        d->screen->show();
        d->screen->raise();
    }
    if (getenv("LINBASIC_DX_WINDOWED")) {
        QSize s = dx_display_size(d);
        QWidget *cw = w;
        cw->resize(s);
    } else w->setWindowState(w->windowState() | Qt::WindowFullScreen);
}
DXM(DirectDraw7, SetCooperativeLevel)(dxif *self, vb_i32 hdl, vb_i32 flags)
{
    DxDraw *d = dx_impl<DxDraw>(self);
    if (!d) return DDERR_INVALIDOBJECT;
    bool full = (flags & DDSCL_FULLSCREEN) != 0, excl = (flags & DDSCL_EXCLUSIVE) != 0, normal = (flags & DDSCL_NORMAL) != 0;
    if (full != excl || (normal && full) || (!normal && !full)) return DXE_INVALIDARG;
    if (full && !widget_of_hwnd(hdl)) return DXE_INVALIDARG;
    d->hwnd = hdl; d->coop = flags; d->coopset = true;
    if (full) dx_enter_exclusive(d);
    else { d->mw = d->mh = d->mbpp = 0; dx_leave_exclusive(d); }
    return DX_OK;
}
DXM(DirectDraw7, TestCooperativeLevel)(dxif *self, vb_i32 *status) { (void)self; *status = 0; return DX_OK; }
DXM(DirectDraw7, SetDisplayMode)(dxif *self, vb_i32 w, vb_i32 h, vb_i32 bpp, vb_i32 ref, vb_i32 mode)
{
    (void)ref; (void)mode;
    DxDraw *d = dx_impl<DxDraw>(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (!d->exclusive()) return DXE_NOTIMPL;     /* (dx7vb, windowed: 445) */
    if (w <= 0 || h <= 0 || (bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32)) return DDERR_INVALIDMODE;
    d->mw = w; d->mh = h; d->mbpp = bpp;
    dx_enter_exclusive(d);
    return DX_OK;
}
DXM(DirectDraw7, RestoreDisplayMode)(dxif *self)
{
    DxDraw *d = dx_impl<DxDraw>(self);
    if (d) { d->mw = d->mh = d->mbpp = 0; if (d->screen && !getenv("LINBASIC_DX_WINDOWED")) {} }
    return DX_OK;
}
static void dx_mode_desc(DX_DDSURFACEDESC2 *o, int w, int h, int bpp, int rr)
{
    o->lSize = (vb_i32)sizeof *o;
    o->lFlags = DDSD_HEIGHT | DDSD_WIDTH | DDSD_PITCH | DDSD_PIXELFORMAT | DDSD_REFRESHRATE;
    o->lWidth = w; o->lHeight = h; o->lPitch = w * bpp / 8; o->lRefreshRate = rr;
    dx_pf_out(dx_pf_of(bpp), &o->ddpfPixelFormat);
}
DXM(DirectDraw7, GetDisplayMode)(dxif *self, DX_DDSURFACEDESC2 *surface)
{
    DxDraw *d = dx_impl<DxDraw>(self);
    QSize s = dx_display_size(d);
    dx_mode_desc(surface, s.width(), s.height(), dx_display_pf(d).bpp, 60);
    return DX_OK;
}
DXM(DirectDraw7, GetDisplayModesEnum)(dxif *self, vb_i32 flags, DX_DDSURFACEDESC2 *ddsd, dxif **retval)
{
    (void)self; (void)flags;
    *retval = nullptr;
    DxModes *m = new DxModes;
    static const int sizes[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 720 }, { 1280, 1024 } };
    QSize desk = dx_desktop();
    for (int bpp : { 8, 16, 32 }) {
        bool hasdesk = false;
        for (auto &z : sizes) {
            if (z[0] > desk.width() || z[1] > desk.height()) continue;
            if (z[0] == desk.width() && z[1] == desk.height()) hasdesk = true;
            DX_DDSURFACEDESC2 o; memset(&o, 0, sizeof o); dx_mode_desc(&o, z[0], z[1], bpp, 0); m->modes.push_back(o);
        }
        if (!hasdesk) { DX_DDSURFACEDESC2 o; memset(&o, 0, sizeof o); dx_mode_desc(&o, desk.width(), desk.height(), bpp, 0); m->modes.push_back(o); }
    }
    if (ddsd) {                                  /* only the modes the desc names */
        std::vector<DX_DDSURFACEDESC2> k;
        for (auto &o : m->modes) {
            if ((ddsd->lFlags & DDSD_WIDTH) && o.lWidth != ddsd->lWidth) continue;
            if ((ddsd->lFlags & DDSD_HEIGHT) && o.lHeight != ddsd->lHeight) continue;
            if ((ddsd->lFlags & DDSD_PIXELFORMAT) && ddsd->ddpfPixelFormat.lRGBBitCount && o.ddpfPixelFormat.lRGBBitCount != ddsd->ddpfPixelFormat.lRGBBitCount) continue;
            k.push_back(o);
        }
        m->modes = k;
    }
    *retval = dx_new("DirectDrawEnumModes", m);
    return *retval ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectDrawEnumModes, GetCount)(dxif *self, vb_i32 *count) { DxModes *m = dx_impl<DxModes>(self); *count = m ? (vb_i32)m->modes.size() : 0; return DX_OK; }
DXM(DirectDrawEnumModes, GetItem)(dxif *self, vb_i32 index, DX_DDSURFACEDESC2 *info)
{
    DxModes *m = dx_impl<DxModes>(self);
    if (!m || index < 1 || index > (vb_i32)m->modes.size()) return DXE_INVALIDARG;
    DX_DDSCAPS2 keep = info->ddsCaps;
    *info = m->modes[(size_t)index - 1];
    info->ddsCaps = keep;
    return DX_OK;
}
DXM(DirectDraw7, GetMonitorFrequency)(dxif *self, vb_i32 *freq) { (void)self; *freq = 60; return DX_OK; }
DXM(DirectDraw7, GetVerticalBlankStatus)(dxif *self, vb_i32 *status) { (void)self; *status = 0; return DX_OK; }
DXM(DirectDraw7, GetScanLine)(dxif *self, vb_i32 *lines, vb_i32 *status)
{
    (void)self;
    vb_i32 t = dx_ticks() % 17;
    *lines = t * 480 / 17; *status = 0;
    return DX_OK;
}
/* the next vertical blank of a 60 Hz display: the time that is left to the next 1/60 s */
DXM(DirectDraw7, WaitForVerticalBlank)(dxif *self, vb_i32 flags, vb_i32 handle, vb_i32 *status)
{
    (void)self; (void)flags; (void)handle;
    if (!dx_clock.isValid()) dx_clock.start();
    qint64 us = dx_clock.nsecsElapsed() / 1000, period = 16667;
    qint64 wait = period - us % period;
    if (wait > 0 && wait <= period) QThread::usleep((unsigned long)wait);
    *status = 0;
    return DX_OK;
}
DXM(DirectDraw7, GetAvailableTotalMem)(dxif *self, DX_DDSCAPS2 *ddsCaps, vb_i32 *m) { (void)self; (void)ddsCaps; *m = 264241152; return DX_OK; }
DXM(DirectDraw7, GetFreeMem)(dxif *self, DX_DDSCAPS2 *ddsCaps, vb_i32 *m) { (void)self; (void)ddsCaps; *m = 256975872; return DX_OK; }
DXM(DirectDraw7, GetNumFourCCCodes)(dxif *self, vb_i32 *nCodes) { (void)self; *nCodes = 0; return DX_OK; }
DXM(DirectDraw7, RestoreAllSurfaces)(dxif *self) { (void)self; return DX_OK; }
DXM(DirectDraw7, FlipToGDISurface)(dxif *self)
{
    DxDraw *d = dx_impl<DxDraw>(self);
    return d && d->exclusive() && d->primary && !dx_impl<DxSurf>(d->primary)->chain.empty() ? DX_OK : DDERR_NOTFLIPPABLE;
}
DXM(DirectDraw7, GetGDISurface)(dxif *self, dxif **s)
{
    DxDraw *d = dx_impl<DxDraw>(self);
    *s = nullptr;
    if (!d || !d->primary) return DDERR_NOTFOUND;
    dx_keep(d->primary);
    *s = d->primary;
    return DX_OK;
}
DXM(DirectDraw7, GetCaps)(dxif *self, DX_DDCAPS *hwCaps, DX_DDCAPS *helCaps)
{
    (void)self;
    for (DX_DDCAPS *c : { hwCaps, helCaps }) {
        if (!c) continue;
        memset(c, 0, sizeof *c);
        c->lSize = (vb_i32)sizeof *c;
        c->lCaps = 0x00000040 | 0x00000400 | 0x00040000 | 0x00200000;   /* BLT, BLTCOLORFILL, COLORKEY, BLTSTRETCH */
        c->lCKeyCaps = 0x00000200;               /* DDCKEYCAPS_SRCBLT */
        c->lPalCaps = 0x4;                       /* DDPCAPS_8BIT */
        c->lVidMemTotal = 264241152; c->lVidMemFree = 256975872;
    }
    return DX_OK;
}

/* ---------------------------------------------------------------- clippers, palettes */
DXM(DirectDraw7, CreateClipper)(dxif *self, vb_i32 flags, dxif **val)
{
    (void)self; (void)flags;
    *val = dx_new("DirectDrawClipper", new DxClip);
    return *val ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectDrawClipper, SetHWnd)(dxif *self, vb_i32 hdl) { DxClip *c = dx_impl<DxClip>(self); if (c) c->hwnd = hdl; return DX_OK; }
DXM(DirectDrawClipper, GetHWnd)(dxif *self, vb_i32 *hdl) { DxClip *c = dx_impl<DxClip>(self); *hdl = c ? c->hwnd : 0; return DX_OK; }
DXM(DirectDrawClipper, IsClipListChanged)(dxif *self, vb_i32 *status) { (void)self; *status = 0; return DX_OK; }
DXM(DirectDrawClipper, GetClipListSize)(dxif *self, vb_i32 *count)
{
    DxClip *c = dx_impl<DxClip>(self);
    if (!c) return DDERR_INVALIDOBJECT;
    if (c->hwnd) { *count = 1; return DX_OK; }
    *count = (vb_i32)c->list.size();
    return DX_OK;
}
/* the rectangles of a clip list as an array of RECT (a Type of the library in a Variant) */
static vbarr *dx_rect_array(vbvar *v)
{
    if (!(v->vt & VT_ARRAY) || !v->u.a) return nullptr;
    vbarr *a = v->u.a;
    return a->nd >= 1 && a->esz >= 16 ? a : nullptr;
}
DXM(DirectDrawClipper, SetClipList)(dxif *self, vb_i32 count, vbvar *rects)
{
    DxClip *c = dx_impl<DxClip>(self);
    if (!c) return DDERR_INVALIDOBJECT;
    vbarr *a = dx_rect_array(rects);
    c->list.clear();
    for (vb_i32 i = 0; a && i < count && i < a->n; i++) { DX_RECT r; memcpy(&r, a->data + (size_t)i * a->esz, 16); c->list.push_back(r); }
    return DX_OK;
}
DXM(DirectDrawClipper, GetClipList)(dxif *self, vbvar *rects)
{
    DxClip *c = dx_impl<DxClip>(self);
    vbarr *a = dx_rect_array(rects);
    if (!c || !a) return DXE_INVALIDARG;
    std::vector<DX_RECT> l = c->list;
    if (c->hwnd) {
        QPoint org; Gfx *g = dx_gfx_of_hwnd(c->hwnd, &org);
        l.clear();
        if (g) { DX_RECT r = { org.x(), org.y(), org.x() + g->pw, org.y() + g->ph }; l.push_back(r); }
    }
    for (size_t i = 0; i < l.size() && (vb_i32)i < a->n; i++) memcpy(a->data + i * (size_t)a->esz, &l[i], 16);
    return DX_OK;
}
/* PALETTEENTRY: red, green, blue, flags (Bytes) - the elements of an array of the program */
static int dx_pe_read(vbvar *v, vb_i32 start, vb_i32 count, vb_u8 (*e)[4], bool put)
{
    if (!v || !(v->vt & VT_ARRAY) || !v->u.a || !v->u.a->data) return 0;
    vbarr *a = v->u.a;
    int n = 0;
    for (vb_i32 i = 0; i < count && i < a->n && start + i < 256; i++, n++) {
        vb_u8 *p = (vb_u8 *)a->data + (size_t)i * a->esz;
        if (put) memcpy(p, e[start + i], 4); else memcpy(e[start + i], p, 4);
    }
    return n;
}
DXM(DirectDraw7, CreatePalette)(dxif *self, vb_i32 flags, vbvar *pe, dxif **val)
{
    (void)self;
    DxPal *p = new DxPal;
    memset(p->e, 0, sizeof p->e);
    p->caps = flags;
    dx_pe_read(pe, 0, 256, p->e, false);
    *val = dx_new("DirectDrawPalette", p);
    return *val ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectDraw7, LoadPaletteFromBitmap)(dxif *self, vb_wchar *bName, dxif **retV)
{
    (void)self;
    *retV = nullptr;
    QImage img(dx_path(bName));
    if (img.isNull()) return (DXHR)0x800A0035;
    DxPal *p = new DxPal;
    memset(p->e, 0, sizeof p->e);
    p->caps = 4 | 0x40;                          /* DDPCAPS_8BIT | DDPCAPS_ALLOW256 */
    QVector<QRgb> ct = img.colorTable();
    for (int i = 0; i < ct.size() && i < 256; i++) { p->e[i][0] = (vb_u8)qRed(ct[i]); p->e[i][1] = (vb_u8)qGreen(ct[i]); p->e[i][2] = (vb_u8)qBlue(ct[i]); }
    *retV = dx_new("DirectDrawPalette", p);
    return *retV ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectDrawPalette, GetCaps)(dxif *self, vb_i32 *caps) { DxPal *p = dx_impl<DxPal>(self); *caps = p ? p->caps : 0; return DX_OK; }
DXM(DirectDrawPalette, GetEntries)(dxif *self, vb_i32 start, vb_i32 count, vbvar *val)
{
    DxPal *p = dx_impl<DxPal>(self);
    if (!p || start < 0 || count < 0 || start + count > 256) return DXE_INVALIDARG;
    dx_pe_read(val, start, count, p->e, true);
    return DX_OK;
}
static void dx_palette_changed(DxPal *p)
{
    for (dxif *u : p->users) {
        DxSurf *s = dx_impl<DxSurf>(u);
        if (s && s->primary) dx_present(s, QRect(0, 0, s->w, s->h));
    }
}
DXM(DirectDrawPalette, SetEntries)(dxif *self, vb_i32 start, vb_i32 count, vbvar *val)
{
    DxPal *p = dx_impl<DxPal>(self);
    if (!p || start < 0 || count < 0 || start + count > 256) return DXE_INVALIDARG;
    vb_u8 tmp[256][4];
    memcpy(tmp, p->e, sizeof tmp);
    dx_pe_read(val, 0, count, tmp + start, false);
    memcpy(p->e, tmp, sizeof tmp);
    dx_palette_changed(p);
    return DX_OK;
}
DXM(DirectDrawPalette, SetEntriesHalftone)(dxif *self, vb_i32 start, vb_i32 count)
{
    DxPal *p = dx_impl<DxPal>(self);
    if (!p || start < 0 || count < 0 || start + count > 256) return DXE_INVALIDARG;
    for (int i = start; i < start + count; i++) {        /* a 6x6x6 cube, then grays */
        int k = i - start;
        if (k < 216) { p->e[i][0] = (vb_u8)(k / 36 * 51); p->e[i][1] = (vb_u8)(k / 6 % 6 * 51); p->e[i][2] = (vb_u8)(k % 6 * 51); }
        else { vb_u8 g = (vb_u8)((k - 216) * 255 / 39); p->e[i][0] = p->e[i][1] = p->e[i][2] = g; }
        p->e[i][3] = 0;
    }
    dx_palette_changed(p);
    return DX_OK;
}
DXM(DirectDrawPalette, SetEntriesSystemPalette)(dxif *self, vb_i32 start, vb_i32 count)
{
    return dxm_DirectDrawPalette_SetEntriesHalftone(self, start, count);
}

/* ---------------------------------------------------------------- surface members */
static DxSurf *dx_surf(dxif *p) { return dx_impl<DxSurf>(p); }
DXM(DirectDrawSurface7, GetSurfaceDesc)(dxif *self, DX_DDSURFACEDESC2 *o)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    DX_DDSCAPS2 keep = o->ddsCaps;               /* (dx7vb leaves ddsCaps as it was: oracle DEV-18/dx3) */
    memset(o, 0, sizeof *o);
    o->lSize = (vb_i32)sizeof *o;
    o->lFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PITCH | DDSD_PIXELFORMAT;
    o->lWidth = s->w; o->lHeight = s->h; o->lPitch = s->pitch;
    if (!s->chain.empty()) { o->lFlags |= DDSD_BACKBUFFERCOUNT; o->lBackBufferCount = (vb_i32)s->chain.size(); }
    if (s->cks) { o->lFlags |= DDSD_CKSRCBLT; o->ddckCKSrcBlt.low = (vb_i32)s->cks_lo; o->ddckCKSrcBlt.high = (vb_i32)s->cks_hi; }
    if (s->ckd) { o->lFlags |= DDSD_CKDESTBLT; o->ddckCKDestBlt.low = (vb_i32)s->ckd_lo; o->ddckCKDestBlt.high = (vb_i32)s->ckd_hi; }
    dx_pf_out(s->pf, &o->ddpfPixelFormat);
    o->ddsCaps = keep;
    return DX_OK;
}
DXM(DirectDrawSurface7, GetCaps)(dxif *self, DX_DDSCAPS2 *caps)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    memset(caps, 0, sizeof *caps);
    caps->lCaps = s->caps;
    return DX_OK;
}
DXM(DirectDrawSurface7, GetPixelFormat)(dxif *self, DX_DDPIXELFORMAT *pf)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    dx_pf_out(s->pf, pf);
    return DX_OK;
}
DXM(DirectDrawSurface7, GetDirectDraw)(dxif *self, dxif **val)
{
    DxSurf *s = dx_surf(self);
    *val = nullptr;
    if (!s || !s->dd) return DDERR_INVALIDOBJECT;
    dx_keep(s->dd);
    *val = s->dd;
    return DX_OK;
}
DXM(DirectDrawSurface7, isLost)(dxif *self, vb_i32 *status) { (void)self; *status = 0; return DX_OK; }
DXM(DirectDrawSurface7, restore)(dxif *self) { (void)self; return DX_OK; }
DXM(DirectDrawSurface7, GetBltStatus)(dxif *self, vb_i32 flags, vb_i32 *status) { (void)self; (void)flags; *status = 0; return DX_OK; }
DXM(DirectDrawSurface7, GetFlipStatus)(dxif *self, vb_i32 flags, vb_i32 *status) { (void)self; (void)flags; *status = 0; return DX_OK; }
DXM(DirectDrawSurface7, ChangeUniquenessValue)(dxif *self) { (void)self; return DX_OK; }
DXM(DirectDrawSurface7, GetUniquenessValue)(dxif *self, vb_i32 *retval) { (void)self; *retval = 0; return DX_OK; }
DXM(DirectDrawSurface7, SetPriority)(dxif *self, vb_i32 priority) { (void)self; (void)priority; return DX_OK; }
DXM(DirectDrawSurface7, GetPriority)(dxif *self, vb_i32 *priority) { (void)self; *priority = 0; return DX_OK; }
DXM(DirectDrawSurface7, SetLOD)(dxif *self, vb_i32 lod) { (void)self; (void)lod; return DX_OK; }
DXM(DirectDrawSurface7, GetLOD)(dxif *self, vb_i32 *lod) { (void)self; *lod = 0; return DX_OK; }

DXM(DirectDrawSurface7, SetColorKey)(dxif *self, vb_i32 flags, DX_DDCOLORKEY *val)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (flags & DDCKEY_SRCBLT) { s->cks = true; s->cks_lo = (vb_u32)val->low; s->cks_hi = (vb_u32)val->high; }
    else if (flags & DDCKEY_DESTBLT) { s->ckd = true; s->ckd_lo = (vb_u32)val->low; s->ckd_hi = (vb_u32)val->high; }
    else return DXE_INVALIDARG;
    return DX_OK;
}
DXM(DirectDrawSurface7, GetColorKey)(dxif *self, vb_i32 flags, DX_DDCOLORKEY *val)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if ((flags & DDCKEY_SRCBLT) && s->cks) { val->low = (vb_i32)s->cks_lo; val->high = (vb_i32)s->cks_hi; return DX_OK; }
    if ((flags & DDCKEY_DESTBLT) && s->ckd) { val->low = (vb_i32)s->ckd_lo; val->high = (vb_i32)s->ckd_hi; return DX_OK; }
    return DDERR_NOCOLORKEY;
}
DXM(DirectDrawSurface7, SetClipper)(dxif *self, dxif *val)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (val && !dx_impl<DxClip>(val)) return DXE_INVALIDARG;
    dx_keep(val);
    dx_drop(&s->clipper);
    s->clipper = val;
    return DX_OK;
}
DXM(DirectDrawSurface7, GetClipper)(dxif *self, dxif **val)
{
    DxSurf *s = dx_surf(self);
    *val = nullptr;
    if (!s) return DDERR_INVALIDOBJECT;
    if (!s->clipper) return DDERR_NOCLIPPERATTACHED;
    dx_keep(s->clipper);
    *val = s->clipper;
    return DX_OK;
}
DXM(DirectDrawSurface7, SetPalette)(dxif *self, dxif *ddp)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (s->pf.bpp != 8) return DDERR_INVALIDPIXELFORMAT;
    DxPal *np = dx_impl<DxPal>(ddp);
    if (ddp && !np) return DXE_INVALIDARG;
    if (DxPal *op = dx_impl<DxPal>(s->palette)) op->users.erase(std::remove(op->users.begin(), op->users.end(), self), op->users.end());
    dx_keep(ddp);
    dx_drop(&s->palette);
    s->palette = ddp;
    if (np) np->users.push_back(self);
    if (s->primary) dx_present(s, QRect(0, 0, s->w, s->h));
    return DX_OK;
}
DXM(DirectDrawSurface7, GetPalette)(dxif *self, dxif **val)
{
    DxSurf *s = dx_surf(self);
    *val = nullptr;
    if (!s) return DDERR_INVALIDOBJECT;
    if (!s->palette) return DXE_FAIL;            /* (dx7vb: E_FAIL, "Unspecified error") */
    dx_keep(s->palette);
    *val = s->palette;
    return DX_OK;
}
DXM(DirectDrawSurface7, GetAttachedSurface)(dxif *self, DX_DDSCAPS2 *caps, dxif **ddS)
{
    DxSurf *s = dx_surf(self);
    *ddS = nullptr;
    if (!s) return DDERR_INVALIDOBJECT;
    if ((caps->lCaps & 0x20000) && s->zbuf) { dx_keep(s->zbuf); *ddS = s->zbuf; return DX_OK; }   /* DDSCAPS_ZBUFFER */
    if ((caps->lCaps & DDSCAPS_BACKBUFFER) && !s->chain.empty()) { dx_keep(s->chain[0]); *ddS = s->chain[0]; return DX_OK; }
    if ((caps->lCaps & DDSCAPS_FLIP) && s->back && s->front) {   /* a back buffer: the next of the chain */
        DxSurf *f = dx_surf(s->front);
        for (size_t i = 0; f && i < f->chain.size(); i++)
            if (f->chain[i] == self) { dxif *n = i + 1 < f->chain.size() ? f->chain[i + 1] : s->front; dx_keep(n); *ddS = n; return DX_OK; }
    }
    return DDERR_NOTFOUND;
}
/* a z-buffer to a surface (Direct3D draws with it) */
DXM(DirectDrawSurface7, AddAttachedSurface)(dxif *self, dxif *ddS)
{
    DxSurf *s = dx_surf(self), *z = dx_surf(ddS);
    if (!s || !z) return DXE_INVALIDARG;
    if (!(z->caps & 0x20000)) return (DXHR)DDHR(10);                      /* DDERR_CANNOTATTACHSURFACE */
    if (s->zbuf) return (DXHR)DDHR(410);                                  /* DDERR_SURFACEALREADYATTACHED */
    dx_keep(ddS);
    s->zbuf = ddS;
    return DX_OK;
}
DXM(DirectDrawSurface7, DeleteAttachedSurface)(dxif *self, dxif *ddS)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (!s->zbuf || (ddS && ddS != s->zbuf)) return (DXHR)DDHR(420);    /* DDERR_SURFACENOTATTACHED */
    dx_drop(&s->zbuf);
    return DX_OK;
}
DXM(DirectDrawSurface7, Flip)(dxif *self, dxif *ddS, vb_i32 flags)
{
    (void)flags;
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (!s->primary || s->chain.empty()) return DDERR_NOTFLIPPABLE;
    if (s->locked) return (DXHR)DDHR(438);       /* DDERR_SURFACEBUSY */
    /* what is shown becomes the back buffer's picture, and the back buffer keeps it (DirectDraw without a flipping
       display: a blit to the front, as dx7vb in the VM does - oracle DEV-18 d_full1) */
    dxif *b = s->chain[0];
    if (ddS) {
        b = nullptr;
        for (dxif *c : s->chain) if (c == ddS) b = c;
        if (!b) return DXE_INVALIDARG;
    }
    s->mem = dx_surf(b)->mem;
    dx_present(s, QRect(0, 0, s->w, s->h));
    return DX_OK;
}

/* ---------------------------------------------------------------- blits */
static bool dx_key_hit(vb_u32 v, vb_u32 lo, vb_u32 hi) { return v >= lo && v <= (hi < lo ? lo : hi); }
/* src (rectangle sr) onto dst (rectangle dr): stretched (the nearest pixel), color keys, mirroring; the formats are
   the same; the destination is clipped to cl (screen coordinates for the windowed primary) */
static void dx_copy(DxSurf *d, QRect dr, DxSurf *s, QRect sr, bool usecks, vb_u32 klo, vb_u32 khi, bool useckd, vb_u32 dlo,
                    vb_u32 dhi, bool mirx, bool miry, const QRect &cl)
{
    std::vector<vb_u8> tmp;
    const vb_u8 *base = s->mem.data();
    if (s == d) { tmp = s->mem; base = tmp.data(); }
    int bpp = s->pf.bpp / 8;
    vb_u32 mask = s->pf.bpp >= 32 ? 0xFFFFFFFFu : (1u << s->pf.bpp) - 1;
    QRect a = dr.intersected(cl);
    for (int y = a.top(); y <= a.bottom(); y++) {
        int dy = y - dr.top();                   /* (the centers of the pixels: DirectDraw's stretching, oracle dx1) */
        int sy = sr.top() + (int)((vb_i64)(2 * dy + 1) * sr.height() / (2 * dr.height()));
        if (miry) sy = sr.bottom() - (sy - sr.top());
        const vb_u8 *sl = base + (size_t)sy * s->pitch;
        for (int x = a.left(); x <= a.right(); x++) {
            int dx = x - dr.left();
            int sx = sr.left() + (int)((vb_i64)(2 * dx + 1) * sr.width() / (2 * dr.width()));
            if (mirx) sx = sr.right() - (sx - sr.left());
            vb_u32 v = 0;
            memcpy(&v, sl + (size_t)sx * bpp, (size_t)bpp);
            v &= mask;
            if (usecks && dx_key_hit(v, klo, khi)) continue;
            if (useckd && !dx_key_hit(dx_get(d, x, y) & mask, dlo, dhi)) continue;
            dx_put(d, x, y, v);
        }
    }
}
/* where a blit may draw: the surface; the windowed primary: the client area of the window of its clipper */
static QRect dx_clip_rect(DxSurf *d)
{
    QRect all(0, 0, d->w, d->h);
    if (!d->primary || dx_draw_of(d)->exclusive()) return all;
    DxClip *c = dx_impl<DxClip>(d->clipper);
    if (!c) return all;
    if (c->hwnd) {
        QPoint org; Gfx *g = dx_gfx_of_hwnd(c->hwnd, &org);
        return g ? QRect(org, QSize(g->pw, g->ph)).intersected(all) : QRect();
    }
    return all;
}
static DXHR dx_blt(DxSurf *d, const DX_RECT *dst, DxSurf *s, const DX_RECT *src, vb_i32 flags, DX_DDBLTFX *fx)
{
    QRect dr, sr;
    if (!dx_rect_of(d, dst, &dr)) return DDERR_INVALIDRECT;
    bool clipped = d->primary && d->clipper && !dx_draw_of(d)->exclusive();
    if (!clipped && !dx_inside(d, dr)) return DDERR_INVALIDRECT;
    if (d->primary && !dx_draw_of(d)->exclusive()) dx_screen_alloc(d);
    QRect cl = dx_clip_rect(d);
    if (flags & DDBLT_COLORFILL) {
        if (!fx) return DXE_INVALIDARG;
        vb_u32 v = (vb_u32)fx->lFill;
        QRect a = dr.intersected(cl);
        for (int y = a.top(); y <= a.bottom(); y++) for (int x = a.left(); x <= a.right(); x++) dx_put(d, x, y, v);
        dx_present(d, a);
        return DX_OK;
    }
    if (!s) return DXE_INVALIDARG;
    if (!dx_rect_of(s, src, &sr) || !dx_inside(s, sr)) return DDERR_INVALIDRECT;
    if (s->pf.bpp != d->pf.bpp) return DXE_NOTIMPL;
    if (s->primary && !dx_draw_of(s)->exclusive()) dx_screen_alloc(s);
    bool ks = (flags & (DDBLT_KEYSRC | DDBLT_KEYSRCOVERRIDE)) != 0, kd = (flags & (DDBLT_KEYDEST | DDBLT_KEYDESTOVERRIDE)) != 0;
    vb_u32 klo = s->cks_lo, khi = s->cks_hi, dlo = d->ckd_lo, dhi = d->ckd_hi;
    if (flags & DDBLT_KEYSRCOVERRIDE) { if (!fx) return DXE_INVALIDARG; klo = (vb_u32)fx->ddckSrcColorKey_low; khi = (vb_u32)fx->ddckSrcColorKey_high; }
    else if (ks && !s->cks) ks = false;
    if (flags & DDBLT_KEYDESTOVERRIDE) { if (!fx) return DXE_INVALIDARG; dlo = (vb_u32)fx->ddckDestColorKey_low; dhi = (vb_u32)fx->ddckDestColorKey_high; }
    else if (kd && !d->ckd) kd = false;
    bool mx = fx && (flags & DDBLT_DDFX) && (fx->lDDFX & DDBLTFX_MIRRORLEFTRIGHT), my = fx && (flags & DDBLT_DDFX) && (fx->lDDFX & DDBLTFX_MIRRORUPDOWN);
    dx_copy(d, dr, s, sr, ks, klo, khi, kd, dlo, dhi, mx, my, cl);
    dx_present(d, dr.intersected(cl));
    return DX_OK;
}
/* Blt, BltFast and BltColorFill give their HRESULT as their value (dx7vb, oracle DEV-18/dx2) */
DXM(DirectDrawSurface7, Blt)(dxif *self, DX_RECT *destRect, dxif *ddS, DX_RECT *srcRect, vb_i32 flags, vb_i32 *status)
{
    DxSurf *d = dx_surf(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (!ddS) return DXE_INVALIDARG;
    DxSurf *s = dx_surf(ddS);
    if (!s) return DXE_INVALIDARG;
    if (flags & DDBLT_COLORFILL) { *status = DXE_INVALIDARG; return DX_OK; }
    *status = dx_blt(d, destRect, s, srcRect, flags, nullptr);
    return DX_OK;
}
DXM(DirectDrawSurface7, BltFx)(dxif *self, DX_RECT *destRect, dxif *ddS, DX_RECT *srcRect, vb_i32 flags, DX_DDBLTFX *BltFx, vb_i32 *status)
{
    DxSurf *d = dx_surf(self);
    if (!d) return DDERR_INVALIDOBJECT;
    DxSurf *s = dx_surf(ddS);
    if (!s && !(flags & DDBLT_COLORFILL)) return DXE_INVALIDARG;
    *status = dx_blt(d, destRect, s, srcRect, flags, BltFx);
    return DX_OK;
}
DXM(DirectDrawSurface7, BltColorFill)(dxif *self, DX_RECT *destRect, vb_i32 fillvalue, vb_i32 *status)
{
    DxSurf *d = dx_surf(self);
    if (!d) return DDERR_INVALIDOBJECT;
    DX_DDBLTFX fx; memset(&fx, 0, sizeof fx);
    fx.lFill = fillvalue;
    *status = dx_blt(d, destRect, nullptr, nullptr, DDBLT_COLORFILL, &fx);
    return DX_OK;
}
DXM(DirectDrawSurface7, BltFast)(dxif *self, vb_i32 dx, vb_i32 dy, dxif *ddS, DX_RECT *srcRect, vb_i32 trans, vb_i32 *status)
{
    DxSurf *d = dx_surf(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (!ddS) return DXE_INVALIDARG;
    DxSurf *s = dx_surf(ddS);
    if (!s) return DXE_INVALIDARG;
    QRect sr;
    if (!dx_rect_of(s, srcRect, &sr) || !dx_inside(s, sr)) { *status = DDERR_INVALIDRECT; return DX_OK; }
    QRect dr(dx, dy, sr.width(), sr.height());
    if (!dx_inside(d, dr)) { *status = DDERR_INVALIDRECT; return DX_OK; }
    if (d->primary && d->clipper && !dx_draw_of(d)->exclusive()) { *status = DDHR(574); return DX_OK; }   /* DDERR_BLTFASTCANTCLIP */
    if (s->pf.bpp != d->pf.bpp) { *status = DXE_NOTIMPL; return DX_OK; }
    if (d->primary && !dx_draw_of(d)->exclusive()) dx_screen_alloc(d);
    if (s->primary && !dx_draw_of(s)->exclusive()) dx_screen_alloc(s);
    bool ks = (trans & DDBLTFAST_SRCCOLORKEY) && s->cks, kd = (trans & DDBLTFAST_DESTCOLORKEY) && d->ckd;
    dx_copy(d, dr, s, sr, ks, s->cks_lo, s->cks_hi, kd, d->ckd_lo, d->ckd_hi, false, false, QRect(0, 0, d->w, d->h));
    dx_present(d, dr);
    *status = DX_OK;
    return DX_OK;
}
/* the surface into a device context of GDI (a PictureBox's hDC) */
DXM(DirectDrawSurface7, BltToDC)(dxif *self, vb_i32 hdc, DX_RECT *srcRect, DX_RECT *destRect)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    QRect sr;
    if (!dx_rect_of(s, srcRect, &sr) || !dx_inside(s, sr)) return DDERR_INVALIDRECT;
    Gfx *g = gfx_of_dc(hdc);
    if (!g) return DXE_INVALIDARG;
    QRect dr(destRect->Left, destRect->Top, destRect->Right - destRect->Left, destRect->Bottom - destRect->Top);
    if (dr.width() <= 0 || dr.height() <= 0) return DDERR_INVALIDRECT;
    if (s->primary && s->mem.empty()) return DX_OK;
    const vb_u8 (*pal)[4] = dx_palette_of(s);
    for (int y = 0; y < dr.height(); y++) {
        int ty = dr.top() + y;
        if (ty < 0 || ty >= g->img.height()) continue;
        int sy = sr.top() + (int)((vb_i64)(2 * y + 1) * sr.height() / (2 * dr.height()));
        QRgb *o = (QRgb *)g->img.scanLine(ty);
        for (int x = 0; x < dr.width(); x++) {
            int tx = dr.left() + x;
            if (tx < 0 || tx >= g->img.width()) continue;
            int sx = sr.left() + (int)((vb_i64)(2 * x + 1) * sr.width() / (2 * dr.width()));
            o[tx] = 0xFF000000u | dx_rgb(s, dx_get(s, sx, sy), pal);
        }
    }
    gfx_update(g);
    return DX_OK;
}

/* ---------------------------------------------------------------- Lock */
DXM(DirectDrawSurface7, Lock)(dxif *self, DX_RECT *r, DX_DDSURFACEDESC2 *desc, vb_i32 flags, vb_i32 hnd)
{
    (void)flags; (void)hnd;
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (s->locked) return DXE_FAIL;
    QRect lr;
    if (!dx_rect_of(s, r, &lr) || !dx_inside(s, lr)) return DDERR_INVALIDRECT;
    if (s->primary && !dx_draw_of(s)->exclusive()) dx_screen_alloc(s);
    s->locked = true;
    DX_DDSCAPS2 keep; memset(&keep, 0, sizeof keep);
    dxm_DirectDrawSurface7_GetSurfaceDesc(self, desc);
    desc->ddsCaps = keep;
    desc->lFlags |= DDSD_LPSURFACE;
    desc->lFlags &= ~DDSD_LPSURFACE;             /* (dx7vb: flags 100F) */
    desc->lpSurface = vb_varptr(s->px(lr.left(), lr.top()), (vb_i32)(s->mem.size() - (size_t)(s->px(lr.left(), lr.top()) - s->mem.data())));
    return DX_OK;
}
DXM(DirectDrawSurface7, Unlock)(dxif *self, DX_RECT *r)
{
    (void)r;
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (!s->locked) return DDERR_NOTLOCKED;
    s->locked = false;
    if (!s->mem.empty()) vb_aextern_drop(s->mem.data(), (vb_i64)s->mem.size());
    if (s->primary) dx_present(s, QRect(0, 0, s->w, s->h));
    return DX_OK;
}
DXM(DirectDrawSurface7, GetLockedPixel)(dxif *self, vb_i32 x, vb_i32 y, vb_i32 *col)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    *col = x >= 0 && y >= 0 && x < s->w && y < s->h && !s->mem.empty() ? (vb_i32)dx_get(s, x, y) : 0;
    return DX_OK;
}
DXM(DirectDrawSurface7, SetLockedPixel)(dxif *self, vb_i32 x, vb_i32 y, vb_i32 col)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (x >= 0 && y >= 0 && x < s->w && y < s->h && !s->mem.empty()) dx_put(s, x, y, (vb_u32)col);
    return DX_OK;
}
/* the array a() As Byte of GetLockedArray a: (0 To pitch - 1, 0 To height - 1) over the memory of the surface */
DXM(DirectDrawSurface7, GetLockedArray)(dxif *self, vbvar *array)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (!s->locked || s->mem.empty()) return DDERR_NOTLOCKED;
    vbarr *t = (vbarr *)calloc(1, sizeof(vbarr));   /* (the argument owns its array: vb_vset) */
    if (!t) return DXE_OUTOFMEMORY;
    vb_i32 lb[2] = { 0, 0 }, ub[2] = { s->pitch - 1, s->h - 1 };
    vb_aextern(t, s->mem.data(), 1, VBA_PLAIN, 2, lb, ub);
    vb_vfree(array);
    array->vt = (vb_u16)(VT_ARRAY | VT_UI1);
    array->u.a = t;
    return DX_OK;
}

/* ---------------------------------------------------------------- the GDI of a surface */
static QImage::Format dx_qformat(DxSurf *s)
{
    switch (s->pf.bpp) {
    case 16: return s->pf.g == 0x3E0 ? QImage::Format_RGB555 : QImage::Format_RGB16;
    case 24: return QImage::Format_BGR888;
    case 32: return QImage::Format_RGB32;
    default: return QImage::Format_Invalid;
    }
}
/* a painter on the surface (its own memory when Qt has its format, else a copy put back after) */
template <class F> static void dx_paint(DxSurf *s, F &&f)
{
    if (s->primary && !dx_draw_of(s)->exclusive()) dx_screen_alloc(s);
    if (s->mem.empty()) return;
    QImage::Format qf = dx_qformat(s);
    bool std16 = s->pf.bpp != 16 || s->pf.g == 0x7E0 || s->pf.g == 0x3E0;
    if (qf != QImage::Format_Invalid && std16) {
        QImage im(s->mem.data(), s->w, s->h, s->pitch, qf);
        { QPainter p(&im); f(p); }
        if (s->pf.bpp == 32)                     /* (GDI leaves the 4th byte 0) */
            for (int y = 0; y < s->h; y++) { vb_u8 *l = s->mem.data() + (size_t)y * s->pitch; for (int x = 0; x < s->w; x++) l[x * 4 + 3] = 0; }
    } else {
        QImage im = dx_image(s, QRect(0, 0, s->w, s->h));
        { QPainter p(&im); f(p); }
        for (int y = 0; y < s->h; y++) {
            const QRgb *l = (const QRgb *)im.constScanLine(y);
            for (int x = 0; x < s->w; x++) dx_put(s, x, y, dx_pixel(s, l[x] & 0xFFFFFF));
        }
    }
    if (s->primary) dx_present(s, QRect(0, 0, s->w, s->h));
}
static QColor dx_qc(vb_i32 c) { return QColor(c & 255, (c >> 8) & 255, (c >> 16) & 255); }
static QPen dx_pen(DxSurf *s)
{
    if (s->drawstyle == 5) return QPen(Qt::NoPen);
    QPen p(dx_qc(s->fore));
    p.setWidth(s->drawwidth > 1 ? s->drawwidth : 0);
    p.setCapStyle(Qt::RoundCap); p.setJoinStyle(Qt::RoundJoin);
    if (s->drawwidth <= 1) {
        switch (s->drawstyle) {
        case 1: p.setDashPattern({ 18, 6 }); break;           /* PS_DASH, as GDI draws it */
        case 2: p.setDashPattern({ 3, 3 }); break;            /* PS_DOT */
        case 3: p.setDashPattern({ 9, 6, 3, 6 }); break;      /* PS_DASHDOT */
        case 4: p.setDashPattern({ 9, 3, 3, 3, 3, 3 }); break;
        default: break;
        }
        p.setCapStyle(Qt::FlatCap);
    }
    return p;
}
static QBrush dx_brush(DxSurf *s)
{
    if (s->fillstyle == 1) return Qt::NoBrush;
    if (s->fillstyle == 0) return QBrush(dx_qc(s->fill));
    static const Qt::BrushStyle hs[] = { Qt::HorPattern, Qt::VerPattern, Qt::FDiagPattern, Qt::BDiagPattern, Qt::CrossPattern, Qt::DiagCrossPattern };
    return QBrush(dx_qc(s->fill), hs[std::min(5, std::max(0, s->fillstyle - 2))]);
}
/* a line of GDI: Bresenham's, the last point not drawn (width 1, solid) */
static void dx_gdi_line(QPainter &p, DxSurf *s, int x1, int y1, int x2, int y2)
{
    if (s->drawwidth <= 1 && s->drawstyle == 0) {
        p.setPen(dx_qc(s->fore));
        int dx = std::abs(x2 - x1), dy = std::abs(y2 - y1), sx = x1 < x2 ? 1 : -1, sy = y1 < y2 ? 1 : -1, err = dx - dy;
        int x = x1, y = y1;
        while (x != x2 || y != y2) {
            p.drawPoint(x, y);
            int e2 = 2 * err;
            if (e2 > -dy) { err -= dy; x += sx; }
            if (e2 < dx) { err += dx; y += sy; }
        }
        return;
    }
    p.setPen(dx_pen(s));
    p.drawLine(x1, y1, x2, y2);
}
DXM(DirectDrawSurface7, DrawLine)(dxif *self, vb_i32 x1, vb_i32 y1, vb_i32 x2, vb_i32 y2)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    dx_paint(s, [&](QPainter &p) { dx_gdi_line(p, s, x1, y1, x2, y2); });
    s->pos = QPoint(x2, y2);
    return DX_OK;
}
static DXHR dx_shape(dxif *self, int kind, int x1, int y1, int x2, int y2, int rw, int rh)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (x2 < x1) std::swap(x1, x2);
    if (y2 < y1) std::swap(y1, y2);
    dx_paint(s, [&](QPainter &p) {
        p.setPen(dx_pen(s));
        p.setBrush(dx_brush(s));
        int pw = s->drawwidth > 1 ? s->drawwidth : 1;
        QRect r(x1, y1, x2 - x1 - 1, y2 - y1 - 1);
        if (pw > 1) r = QRect(x1 + pw / 2, y1 + pw / 2, x2 - x1 - pw, y2 - y1 - pw);
        if (kind == 0) p.drawRect(r);
        else if (kind == 1) p.drawEllipse(r);
        else p.drawRoundedRect(r, rw / 2.0, rh / 2.0);
    });
    return DX_OK;
}
DXM(DirectDrawSurface7, DrawBox)(dxif *self, vb_i32 x1, vb_i32 y1, vb_i32 x2, vb_i32 y2) { return dx_shape(self, 0, x1, y1, x2, y2, 0, 0); }
DXM(DirectDrawSurface7, DrawEllipse)(dxif *self, vb_i32 x1, vb_i32 y1, vb_i32 x2, vb_i32 y2) { return dx_shape(self, 1, x1, y1, x2, y2, 0, 0); }
DXM(DirectDrawSurface7, DrawCircle)(dxif *self, vb_i32 x1, vb_i32 y1, vb_i32 r) { return dx_shape(self, 1, x1 - r, y1 - r, x1 + r, y1 + r, 0, 0); }
DXM(DirectDrawSurface7, DrawRoundedBox)(dxif *self, vb_i32 x1, vb_i32 y1, vb_i32 x2, vb_i32 y2, vb_i32 rw, vb_i32 rh)
{ return dx_shape(self, 2, x1, y1, x2, y2, rw, rh); }
DXM(DirectDrawSurface7, DrawText)(dxif *self, vb_i32 x, vb_i32 y, vb_wchar *text, vb_i16 b)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    QString t = dx_str(text);
    QPoint at = b ? s->pos : QPoint(x, y);
    QFont f = qfont(s->font);
    QFontMetrics fm(f);
    int w = fm.horizontalAdvance(t);
    dx_paint(s, [&](QPainter &p) {
        p.setFont(f);
        if (!s->fonttrans) p.fillRect(QRect(at, QSize(w, fm.height())), dx_qc(s->fontback));
        p.setPen(dx_qc(s->fore));
        p.drawText(at.x(), at.y() + fm.ascent(), t);
    });
    s->pos = QPoint(at.x() + w, at.y());
    return DX_OK;
}
DXM(DirectDrawSurface7, SetForeColor)(dxif *self, vb_i32 color) { DxSurf *s = dx_surf(self); if (s) s->fore = color; return DX_OK; }
DXM(DirectDrawSurface7, GetForeColor)(dxif *self, vb_i32 *color) { DxSurf *s = dx_surf(self); *color = s ? s->fore : 0; return DX_OK; }
DXM(DirectDrawSurface7, SetFillColor)(dxif *self, vb_i32 color) { DxSurf *s = dx_surf(self); if (s) s->fill = color; return DX_OK; }
DXM(DirectDrawSurface7, GetFillColor)(dxif *self, vb_i32 *color) { DxSurf *s = dx_surf(self); *color = s ? s->fill : 0; return DX_OK; }
DXM(DirectDrawSurface7, SetFillStyle)(dxif *self, vb_i32 v) { DxSurf *s = dx_surf(self); if (s) s->fillstyle = v; return DX_OK; }
DXM(DirectDrawSurface7, GetFillStyle)(dxif *self, vb_i32 *v) { DxSurf *s = dx_surf(self); *v = s ? s->fillstyle : 0; return DX_OK; }
DXM(DirectDrawSurface7, setDrawWidth)(dxif *self, vb_i32 v) { DxSurf *s = dx_surf(self); if (s) s->drawwidth = v; return DX_OK; }
DXM(DirectDrawSurface7, getDrawWidth)(dxif *self, vb_i32 *v) { DxSurf *s = dx_surf(self); *v = s ? s->drawwidth : 0; return DX_OK; }
DXM(DirectDrawSurface7, setDrawStyle)(dxif *self, vb_i32 v) { DxSurf *s = dx_surf(self); if (s) s->drawstyle = v; return DX_OK; }
DXM(DirectDrawSurface7, getDrawStyle)(dxif *self, vb_i32 *v) { DxSurf *s = dx_surf(self); *v = s ? s->drawstyle : 0; return DX_OK; }
DXM(DirectDrawSurface7, SetFontTransparency)(dxif *self, vb_i16 b) { DxSurf *s = dx_surf(self); if (s) s->fonttrans = b != 0; return DX_OK; }
DXM(DirectDrawSurface7, GetFontTransparency)(dxif *self, vb_i16 *b) { DxSurf *s = dx_surf(self); *b = s && s->fonttrans ? -1 : 0; return DX_OK; }
DXM(DirectDrawSurface7, SetFontBackColor)(dxif *self, vb_i32 color) { DxSurf *s = dx_surf(self); if (s) s->fontback = color; return DX_OK; }
DXM(DirectDrawSurface7, GetFontBackColor)(dxif *self, vb_i32 *color) { DxSurf *s = dx_surf(self); *color = s ? s->fontback : 0; return DX_OK; }
/* SetFont: a StdFont (IFont) of the program */
DXM(DirectDrawSurface7, SetFont)(dxif *self, dxif *font)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (!font || !font->owner) return DXE_INVALIDARG;
    vbobj o = vb_oid(font->owner);
    if (o->cls != &CLS_FONT || !o->ext) return DXE_INVALIDARG;
    FontRef *r = (FontRef *)o->ext;
    VFont *f = r->owner ? font_of(r->owner) : &r->own;
    if (f) s->font = *f;
    return DX_OK;
}
DXM(DirectDrawSurface7, GetDC)(dxif *self, vb_i32 *hdc)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (s->dc) return DXE_FAIL;
    if (s->primary && !dx_draw_of(s)->exclusive()) dx_screen_alloc(s);
    vb_i32 h = (vb_i32)g_CreateCompatibleDC(0, nullptr);
    DcState &st = dc_state(h);
    delete st.own;
    s->dcg = new Gfx;
    s->dcg->pw = s->w; s->dcg->ph = s->h; s->dcg->scalemode = 3;
    if (s->pf.bpp == 32) s->dcg->img = QImage(s->mem.data(), s->w, s->h, s->pitch, QImage::Format_RGB32);
    else s->dcg->img = dx_image(s, QRect(0, 0, s->w, s->h));
    gfx_rescale(s->dcg);
    st.own = s->dcg;
    s->dc = h;
    *hdc = h;
    return DX_OK;
}
DXM(DirectDrawSurface7, ReleaseDC)(dxif *self, vb_i32 hdc)
{
    DxSurf *s = dx_surf(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (!s->dc || hdc != s->dc) return DXE_INVALIDARG;
    if (s->pf.bpp == 32) {
        for (int y = 0; y < s->h; y++) { vb_u8 *l = s->mem.data() + (size_t)y * s->pitch; for (int x = 0; x < s->w; x++) l[x * 4 + 3] = 0; }
    } else {
        for (int y = 0; y < s->h; y++) {
            const QRgb *l = (const QRgb *)s->dcg->img.constScanLine(y);
            for (int x = 0; x < s->w; x++) dx_put(s, x, y, dx_pixel(s, l[x] & 0xFFFFFF));
        }
    }
    auto it = dcs.find(s->dc);
    if (it != dcs.end()) { it->second.own = nullptr; dcs.erase(it); }
    delete s->dcg; s->dcg = nullptr;
    s->dc = 0;
    if (s->primary) dx_present(s, QRect(0, 0, s->w, s->h));
    return DX_OK;
}

/* ---------------------------------------------------------------- DirectDraw7 itself */
DxDraw::~DxDraw()
{
    dx_leave_exclusive(this);
}
DXM(IDirectX7, DirectDrawCreate)(dxif *self, vb_wchar *guid, dxif **ret)
{
    (void)self;
    QString g = dx_str(guid);
    if (!g.isEmpty() && g.compare("DDCREATE_EMULATIONONLY", Qt::CaseInsensitive) && g.compare("DDCREATE_HARDWAREONLY", Qt::CaseInsensitive))
        return DXE_INVALIDARG;
    *ret = dx_new("DirectDraw7", new DxDraw);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
