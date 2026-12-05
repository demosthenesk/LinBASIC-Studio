/* dx8_d3d.inc - Direct3D 8 of DirectX 8 for VB (Phase 20.2; part of dx8.inc): Direct3D8, Direct3DDevice8 and the
 * resources. A device is the ImDev of Direct3D 7 IM (dx_im.inc: the same render states, texture stage states,
 * lights, materials, transforms and rasterizer); its surfaces are surfaces of DirectDraw 7 (DxSurf) inside. */

/* the formats (D3DFORMAT) as pixel formats of DirectDraw */
static bool d8_pf(vb_i32 fmt, DxPF *pf)
{
    DxPF p;
    switch (fmt) {
    case 20: p = dx_pf_of(24); break;                                            /* R8G8B8 */
    case 21: p = dx_pf_of(32); p.a = 0xFF000000u; p.flags |= DDPF_ALPHAPIXELS; break;   /* A8R8G8B8 */
    case 22: p = dx_pf_of(32); break;                                            /* X8R8G8B8 */
    case 23: p = dx_pf_of(16); break;                                            /* R5G6B5 */
    case 24: p = dx_pf_of(16); p.r = 0x7C00; p.g = 0x3E0; p.b = 0x1F; break;      /* X1R5G5B5 */
    case 25: p = dx_pf_of(16); p.r = 0x7C00; p.g = 0x3E0; p.b = 0x1F; p.a = 0x8000; p.flags |= DDPF_ALPHAPIXELS; break;
    case 26: p = dx_pf_of(16); p.r = 0xF00; p.g = 0xF0; p.b = 0xF; p.a = 0xF000; p.flags |= DDPF_ALPHAPIXELS; break;
    case 30: p = dx_pf_of(16); p.r = 0xF00; p.g = 0xF0; p.b = 0xF; break;        /* X4R4G4B4 */
    case 28: p = dx_pf_of(8); break;                                             /* A8 (as 8 bits) */
    case 41: p = dx_pf_of(8); break;                                             /* P8 */
    case 70: case 71: case 73: case 75: case 77: case 79: case 80: case 82:      /* the depth formats */
        p = dx_pf_of(fmt == 80 || fmt == 70 || fmt == 73 ? 16 : 32); p.r = p.g = p.b = 0; p.flags = 0x400; break;
    default: return false;
    }
    *pf = p;
    return true;
}
static bool d8_depth_fmt(vb_i32 f) { return f == 70 || f == 71 || f == 73 || f == 75 || f == 77 || f == 79 || f == 80 || f == 82; }
static vb_i32 d8_desktop_fmt() { return dx_desktop_bpp() == 16 ? 23 : 22; }

/* ---------------------------------------------------------------- objects */
struct D8D3D : DxImpl {};
struct D8Res : DxImpl { dxif *dev = nullptr; vb_i32 prio = 0; std::map<QString, QByteArray> priv; ~D8Res() override { dx_drop(&dev); } };
/* a surface: a DirectDraw surface inside; container: the texture it is a level of (no reference) */
struct D8Surf : D8Res {
    dxif *s = nullptr; vb_i32 fmt = 22, usage = 0, pool = 0, type = 1; dxif *container = nullptr; bool locked = false;
    ~D8Surf() override { dx_drop(&s); }
};
struct D8Tex : D8Res { std::vector<dxif *> lv; vb_i32 fmt = 21, usage = 0, pool = 1, lod = 0; ~D8Tex() override { for (auto &x : lv) dx_drop(&x); } };
struct D8Buf : D8Res { std::vector<vb_u8> mem; vb_i32 fvf = 0, fmt = 0, usage = 0, pool = 0; bool index = false; };
struct D8Dev : DxImpl {
    ImDev im;                                    /* the state and the drawing of Direct3D 7 IM */
    dxif *d3d = nullptr;                         /* the Direct3D8 (a reference) */
    vb_i32 adapter = 0, devtype = 1, focus = 0, behavior = 0;
    DX8_D3DPRESENT_PARAMETERS pp{};
    dxif *back = nullptr, *depth = nullptr;      /* the back buffer and the depth buffer of the device (Direct3DSurface8) */
    dxif *rt = nullptr, *zs = nullptr;           /* the render target and depth stencil set now (references) */
    dxif *stream[16] = {}; vb_i32 stride[16] = {};
    dxif *ib = nullptr; vb_i32 basevertex = 0;
    dxif *tex[8] = {};                           /* the textures (Direct3DBaseTexture8) set */
    vb_i32 vshader = 0, pshader = 0;
    std::map<int, D8Shader> vshaders, pshaders; int nextvs = 1, nextps = 1;   /* (dx8_shader.inc) */
    float vsc[96][4] = {}, psc[8][4] = {};       /* the constants of the shaders */
    D8PSCtx psctx{};
    ~D8Dev() override
    {
        dx_drop(&d3d); dx_drop(&back); dx_drop(&depth); dx_drop(&rt); dx_drop(&zs); dx_drop(&ib);
        for (auto &x : stream) dx_drop(&x);
        for (auto &x : tex) dx_drop(&x);
    }
};
static dxif *d8_inner(dxif *s8) { D8Surf *s = dx_impl<D8Surf>(s8); return s ? s->s : nullptr; }

/* a new surface of Direct3D 8 (and its DirectDraw surface): w x h of the format */
static dxif *d8_surface(dxif *dev, int w, int h, vb_i32 fmt, vb_i32 usage, vb_i32 pool)
{
    DxPF pf;
    if (w <= 0 || h <= 0 || !d8_pf(fmt, &pf)) return nullptr;
    dxif *in = dx_surface_new(nullptr, w, h, pf, d8_depth_fmt(fmt) ? 0x20000 : 0x800);
    if (!in) return nullptr;
    DxSurf *ds = dx_impl<DxSurf>(in);
    if (d8_depth_fmt(fmt)) ds->zval.assign((size_t)w * h, 1.0f);
    D8Surf *s = new D8Surf;
    s->s = in; s->fmt = fmt; s->usage = usage; s->pool = pool;
    s->dev = dev; dx_keep(dev);
    dxif *r = dx8_new("Direct3DSurface8", s);
    return r;
}

/* the device draws into its render target with its depth stencil: the DirectDraw surface of the target with the
   depth surface attached (dx_im.inc) */
static bool d8_bind(D8Dev *d)
{
    dxif *t = d8_inner(d->rt);
    if (!t) return false;
    DxSurf *ts = dx_impl<DxSurf>(t);
    dxif *z = d8_inner(d->zs);
    if (ts->zbuf != z) { dx_drop(&ts->zbuf); ts->zbuf = z; dx_keep(z); }
    if (d->im.target != t) { dx_drop(&d->im.target); d->im.target = t; dx_keep(t); }
    for (int i = 0; i < 8; i++) {                /* the level 0 of each texture */
        dxif *lv = nullptr;
        if (D8Tex *tx = dx_impl<D8Tex>(d->tex[i])) lv = tx->lv.empty() ? nullptr : d8_inner(tx->lv[0]);
        if (d->im.tex[i] != lv) { dx_drop(&d->im.tex[i]); d->im.tex[i] = lv; dx_keep(lv); }
    }
    return true;
}

/* the back buffer (and the depth buffer) of the parameters */
static DXHR d8_buffers(dxif *self, D8Dev *d, DX8_D3DPRESENT_PARAMETERS *pp)
{
    vb_i32 hw = pp->hDeviceWindow ? pp->hDeviceWindow : d->focus;
    int w = pp->BackBufferWidth, h = pp->BackBufferHeight;
    if (pp->Windowed && (w <= 0 || h <= 0)) {     /* windowed: the client area of the window */
        QPoint org;
        Gfx *g = hw ? dx_gfx_of_hwnd(hw, &org) : nullptr;
        if (g) { if (w <= 0) w = g->pw; if (h <= 0) h = g->ph; }
    }
    if (!pp->Windowed && (w <= 0 || h <= 0)) return D3DERR8_INVALIDCALL;
    if (w <= 0) w = 1;
    if (h <= 0) h = 1;
    vb_i32 fmt = pp->BackBufferFormat ? pp->BackBufferFormat : d8_desktop_fmt();
    DxPF pf;
    if (!d8_pf(fmt, &pf)) return D3DERR8_INVALIDCALL;
    dxif *b = d8_surface(self, w, h, fmt, 1, 0);
    if (!b) return DXE_OUTOFMEMORY;
    dx_drop(&d->back); d->back = b;
    dx_drop(&d->depth);
    if (pp->EnableAutoDepthStencil) {
        d->depth = d8_surface(self, w, h, pp->AutoDepthStencilFormat ? pp->AutoDepthStencilFormat : 80, 2, 0);
        if (!d->depth) return D3DERR8_INVALIDCALL;
    }
    dx_drop(&d->rt); d->rt = d->back; dx_keep(d->rt);
    dx_drop(&d->zs); d->zs = d->depth; dx_keep(d->zs);
    pp->BackBufferWidth = w; pp->BackBufferHeight = h; pp->BackBufferFormat = fmt;
    if (pp->BackBufferCount <= 0) pp->BackBufferCount = 1;
    d->pp = *pp;
    d->im.vp = DX_D3DVIEWPORT7{ 0, 0, w, h, 0, 1 };
    return DX_OK;
}

/* ---------------------------------------------------------------- Direct3D8 */
DXM8(IDirectX8, Direct3DCreate)(dxif *self, dxif **ret)
{
    (void)self;
    ensure_app();
    *ret = dx8_new("Direct3D8", new D8D3D);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM8(Direct3D8, RegisterSoftwareDevice)(dxif *self, void *f) { (void)self; (void)f; return DX_OK; }
DXM8(Direct3D8, GetAdapterCount)(dxif *self) { (void)self; return 1; }
DXM8(Direct3D8, GetAdapterIdentifier)(dxif *self, vb_i32 adapter, vb_i32 flags, DX8_D3DADAPTER_IDENTIFIER8 *id)
{
    (void)self; (void)flags;
    if (adapter != 0) return D3DERR8_INVALIDCALL;
    memset(id, 0, sizeof *id);
    const char *drv = "linbasic-d3d8", *desc = "LinBASIC Studio software rasterizer";
    memcpy(id->Driver, drv, strlen(drv)); memcpy(id->Description, desc, strlen(desc));
    id->DriverVersionHighPart = 0x00040008; id->DriverVersionLowPart = 0x00010000;
    id->VendorId = 0x4C42; id->DeviceId = 0x0008; id->WHQLLevel = 1;
    return DX_OK;
}
static void d8_modes(std::vector<DX8_D3DDISPLAYMODE> *out)
{
    QSize ds = dx_desktop();
    static const int sz[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 1024 } };
    for (int f : { 23, 22 })
        for (auto &s : sz) out->push_back(DX8_D3DDISPLAYMODE{ s[0], s[1], 60, f });
    if (ds.width() > 0) {
        bool have = false;
        for (auto &m : *out) if (m.Width == ds.width() && m.Height == ds.height()) have = true;
        if (!have) for (int f : { 23, 22 }) out->push_back(DX8_D3DDISPLAYMODE{ ds.width(), ds.height(), 60, f });
    }
}
DXM8(Direct3D8, GetAdapterModeCount)(dxif *self, vb_i32 adapter) { (void)self; if (adapter) return 0; std::vector<DX8_D3DDISPLAYMODE> m; d8_modes(&m); return (vb_i32)m.size(); }
DXM8(Direct3D8, EnumAdapterModes)(dxif *self, vb_i32 adapter, vb_i32 mode, DX8_D3DDISPLAYMODE *dm)
{
    (void)self;
    std::vector<DX8_D3DDISPLAYMODE> m; d8_modes(&m);
    if (adapter || mode < 0 || mode >= (vb_i32)m.size()) return D3DERR8_INVALIDCALL;
    *dm = m[(size_t)mode];
    return DX_OK;
}
DXM8(Direct3D8, GetAdapterDisplayMode)(dxif *self, vb_i32 adapter, DX8_D3DDISPLAYMODE *dm)
{
    (void)self;
    if (adapter) return D3DERR8_INVALIDCALL;
    QSize s = dx_desktop();
    *dm = DX8_D3DDISPLAYMODE{ s.width(), s.height(), 60, d8_desktop_fmt() };
    return DX_OK;
}
DXM8(Direct3D8, CheckDeviceType)(dxif *self, vb_i32 adapter, vb_i32 type, vb_i32 dfmt, vb_i32 bfmt, vb_i32 windowed)
{
    (void)self; (void)windowed;
    DxPF pf;
    if (adapter || (type != 1 && type != 2 && type != 3) || !d8_pf(dfmt, &pf) || (bfmt && !d8_pf(bfmt, &pf))) return D3DERR8_NOTAVAILABLE;
    return DX_OK;
}
DXM8(Direct3D8, CheckDeviceFormat)(dxif *self, vb_i32 adapter, vb_i32 type, vb_i32 afmt, vb_i32 usage, vb_i32 rtype, vb_i32 fmt)
{
    (void)self; (void)type; (void)afmt; (void)rtype;
    DxPF pf;
    if (adapter || !d8_pf(fmt, &pf)) return D3DERR8_NOTAVAILABLE;
    if ((usage & 2) && !d8_depth_fmt(fmt)) return D3DERR8_NOTAVAILABLE;   /* D3DUSAGE_DEPTHSTENCIL */
    return DX_OK;
}
DXM8(Direct3D8, CheckDeviceMultiSampleType)(dxif *self, vb_i32 adapter, vb_i32 type, vb_i32 fmt, vb_i32 windowed, vb_i32 ms)
{
    (void)self; (void)adapter; (void)type; (void)fmt; (void)windowed;
    return ms == 0 ? DX_OK : D3DERR8_NOTAVAILABLE;
}
DXM8(Direct3D8, CheckDepthStencilMatch)(dxif *self, vb_i32 adapter, vb_i32 type, vb_i32 afmt, vb_i32 rfmt, vb_i32 dfmt)
{
    (void)self; (void)adapter; (void)type; (void)afmt; (void)rfmt;
    return d8_depth_fmt(dfmt) ? DX_OK : D3DERR8_NOTAVAILABLE;
}
static void d8_caps(vb_i32 type, DX8_D3DCAPS8 *c)
{
    memset(c, 0, sizeof *c);
    c->DeviceType = type; c->AdapterOrdinal = 0;
    c->Caps2 = 0x20000000 | 0x80000000;          /* D3DCAPS2_CANRENDERWINDOWED, D3DCAPS2_DYNAMICTEXTURES (?) */
    c->PresentationIntervals = 0x80000001;
    c->DevCaps = 0x10 | 0x40 | 0x80 | 0x100 | 0x200 | 0x400 | 0x10000;
    c->PrimitiveMiscCaps = 0x2 | 0x4 | 0x10 | 0x20 | 0x40 | 0x80;
    c->RasterCaps = 0x1 | 0x10 | 0x80 | 0x100 | 0x2000 | 0x100000;
    c->ZCmpCaps = 0xFF; c->AlphaCmpCaps = 0xFF;
    c->SrcBlendCaps = 0x1FFF; c->DestBlendCaps = 0x1FFF;
    c->ShadeCaps = 0x8 | 0x200 | 0x4000 | 0x80000;
    c->TextureCaps = 0x1 | 0x4 | 0x20 | 0x40;
    c->TextureFilterCaps = 0x100 | 0x200 | 0x10000 | 0x20000;
    c->TextureAddressCaps = 0x1 | 0x2 | 0x4 | 0x8;
    c->LineCaps = 0x1 | 0x2 | 0x4 | 0x8 | 0x10;
    c->MaxTextureWidth = 2048; c->MaxTextureHeight = 2048; c->MaxTextureRepeat = 8192; c->MaxTextureAspectRatio = 2048;
    c->MaxVertexW = 1e10f; c->GuardBandLeft = -32768; c->GuardBandTop = -32768; c->GuardBandRight = 32767; c->GuardBandBottom = 32767;
    c->StencilCaps = 0xFF; c->FVFCaps = 8; c->TextureOpCaps = 0x3FFFFFF;
    c->MaxTextureBlendStages = 8; c->MaxSimultaneousTextures = 8;
    c->VertexProcessingCaps = 0x1 | 0x8 | 0x10;  /* TEXGEN, DIRECTIONALLIGHTS, LOCALVIEWER */
    c->MaxActiveLights = 8; c->MaxUserClipPlanes = 6; c->MaxVertexBlendMatrices = 1;
    c->MaxPointSize = 1; c->MaxPrimitiveCount = 0xFFFFF; c->MaxVertexIndex = 0xFFFFF; c->MaxStreams = 16; c->MaxStreamStride = 256;
    c->VertexShaderVersion = (vb_i32)0xFFFE0101u; c->MaxVertexShaderConst = 96;   /* (vs.1.1, ps.1.1: dx8_shader.inc) */
    c->PixelShaderVersion = (vb_i32)0xFFFF0101u; c->MaxPixelShaderValue = 1;
}
DXM8(Direct3D8, GetDeviceCaps)(dxif *self, vb_i32 adapter, vb_i32 type, DX8_D3DCAPS8 *caps)
{
    (void)self;
    if (adapter || (type != 1 && type != 2 && type != 3)) return D3DERR8_INVALIDCALL;
    d8_caps(type, caps);
    return DX_OK;
}
DXM8(Direct3D8, GetAdapterMonitor)(dxif *self, vb_i32 adapter) { (void)self; return adapter ? 0 : 0x10001; }
DXM8(Direct3D8, CreateDevice)(dxif *self, vb_i32 adapter, vb_i32 type, vb_i32 hfocus, vb_i32 behavior, DX8_D3DPRESENT_PARAMETERS *pp, dxif **ret)
{
    *ret = nullptr;
    if (adapter || (type != 1 && type != 2 && type != 3) || !pp) return D3DERR8_INVALIDCALL;
    D8Dev *d = new D8Dev;
    d->d3d = self; dx_keep(self);
    d->adapter = adapter; d->devtype = type; d->focus = hfocus; d->behavior = behavior;
    memset(d->im.rs, 0, sizeof d->im.rs); memset(d->im.tss, 0, sizeof d->im.tss);
    im_default_states(d->im.rs, d->im.tss, pp->EnableAutoDepthStencil != 0);
    d->im.rs[4] = 1;                             /* (perspective correct textures: always in DX8) */
    d->im.hw = true;
    for (auto &m : d->im.xf) m = rm_id();
    d->im.guid = "D3D8";
    dxif *r = dx8_new("Direct3DDevice8", d);
    if (!r) return DXE_OUTOFMEMORY;
    DXHR hr = d8_buffers(r, d, pp);
    if (hr < 0) { dx_release(r); return hr; }
    *ret = r;
    return DX_OK;
}

/* ---------------------------------------------------------------- Direct3DDevice8 */
#define D8D(self) D8Dev *d = dx_impl<D8Dev>(self); if (!d) return D3DERR8_INVALIDCALL
DXM8(Direct3DDevice8, TestCooperativeLevel)(dxif *self) { (void)self; return DX_OK; }
DXM8(Direct3DDevice8, GetAvailableTextureMem)(dxif *self, vb_i32 pool) { (void)self; (void)pool; return 64 << 20; }
DXM8(Direct3DDevice8, ResourceManagerDiscardBytes)(dxif *self, vb_i32 n) { (void)self; (void)n; return DX_OK; }
DXM8(Direct3DDevice8, GetDirect3D)(dxif *self, dxif **r) { D8D(self); *r = d->d3d; dx_keep(*r); return DX_OK; }
DXM8(Direct3DDevice8, GetDeviceCaps)(dxif *self, DX8_D3DCAPS8 *c) { D8D(self); d8_caps(d->devtype, c); return DX_OK; }
DXM8(Direct3DDevice8, GetDisplayMode)(dxif *self, DX8_D3DDISPLAYMODE *m)
{
    D8D(self);
    if (d->pp.Windowed) return dx8m_Direct3D8_GetAdapterDisplayMode(d->d3d, 0, m);
    *m = DX8_D3DDISPLAYMODE{ d->pp.BackBufferWidth, d->pp.BackBufferHeight, 60, d->pp.BackBufferFormat };
    return DX_OK;
}
DXM8(Direct3DDevice8, GetCreationParameters)(dxif *self, DX8_D3DDEVICE_CREATION_PARAMETERS *p)
{
    D8D(self);
    *p = DX8_D3DDEVICE_CREATION_PARAMETERS{ d->adapter, d->devtype, d->focus, d->behavior };
    return DX_OK;
}
DXM8(Direct3DDevice8, SetCursorProperties)(dxif *self, vb_i32 x, vb_i32 y, dxif *s) { (void)self; (void)x; (void)y; (void)s; return DX_OK; }
DXM8(Direct3DDevice8, SetCursorPosition)(dxif *self, vb_i32 x, vb_i32 y, vb_i32 f) { (void)self; (void)x; (void)y; (void)f; return DX_OK; }
DXM8(Direct3DDevice8, ShowCursor)(dxif *self, vb_i32 b) { (void)self; (void)b; return 0; }
DXM8(Direct3DDevice8, Reset)(dxif *self, DX8_D3DPRESENT_PARAMETERS *pp) { D8D(self); return d8_buffers(self, d, pp); }
/* Present: the back buffer into the window (stretched to its client area, as a windowed device does) */
DXM8(Direct3DDevice8, Present)(dxif *self, void *src, void *dst, vb_i32 hwnd, void *dirty)
{
    (void)dirty;
    D8D(self);
    DxSurf *b = dx_impl<DxSurf>(d8_inner(d->back));
    if (!b) return D3DERR8_INVALIDCALL;
    vb_i32 hw = hwnd ? hwnd : d->pp.hDeviceWindow ? d->pp.hDeviceWindow : d->focus;
    QPoint org;
    Gfx *g = hw ? dx_gfx_of_hwnd(hw, &org) : nullptr;
    if (!g || g->img.isNull()) return DX_OK;
    QRect sr(0, 0, b->w, b->h), dr(0, 0, g->pw, g->ph);
    if (src) { const vb_i32 *r = (const vb_i32 *)src; if (r[2] > r[0] && r[3] > r[1]) sr = QRect(r[0], r[1], r[2] - r[0], r[3] - r[1]); }
    if (dst) { const vb_i32 *r = (const vb_i32 *)dst; if (r[2] > r[0] && r[3] > r[1]) dr = QRect(r[0], r[1], r[2] - r[0], r[3] - r[1]); }
    QImage im = dx_image(b, sr);
    {
        QPainter p(&g->img);
        if (dr.size() == im.size()) p.drawImage(dr.topLeft(), im);
        else p.drawImage(dr, im);
    }
    gfx_update(g);
    return DX_OK;
}
DXM8(Direct3DDevice8, GetBackBuffer)(dxif *self, vb_i32 n, vb_i32 type, dxif **r)
{
    (void)type;
    D8D(self);
    if (n < 0 || n >= std::max(1, d->pp.BackBufferCount)) return D3DERR8_INVALIDCALL;
    *r = d->back; dx_keep(*r);
    return DX_OK;
}
DXM8(Direct3DDevice8, GetRasterStatus)(dxif *self) { (void)self; return DX_OK; }
DXM8(Direct3DDevice8, SetGammaRamp)(dxif *self, vb_i32 f, DX8_D3DGAMMARAMP *r) { (void)self; (void)f; (void)r; return DX_OK; }
DXM8(Direct3DDevice8, GetGammaRamp)(dxif *self, DX8_D3DGAMMARAMP *r)
{
    (void)self;
    vb_i16 *w = (vb_i16 *)r;
    for (int c = 0; c < 3; c++) for (int i = 0; i < 256; i++) w[c * 256 + i] = (vb_i16)(i * 257);
    return DX_OK;
}
static dxif *d8_texture(dxif *dev, int w, int h, int levels, vb_i32 usage, vb_i32 fmt, vb_i32 pool)
{
    DxPF pf;
    if (w <= 0 || h <= 0 || !d8_pf(fmt, &pf)) return nullptr;
    int full = 1;
    for (int x = std::max(w, h); x > 1; x >>= 1) full++;
    if (levels <= 0 || levels > full) levels = full;
    D8Tex *t = new D8Tex;
    t->fmt = fmt; t->usage = usage; t->pool = pool;
    t->dev = dev; dx_keep(dev);
    dxif *r = dx8_new("Direct3DTexture8", t);
    if (!r) return nullptr;
    for (int i = 0; i < levels; i++) {
        dxif *s = d8_surface(dev, std::max(1, w >> i), std::max(1, h >> i), fmt, usage, pool);
        if (!s) { dx_release(r); return nullptr; }
        dx_impl<D8Surf>(s)->container = r;
        t->lv.push_back(s);
    }
    return r;
}
DXM8(Direct3DDevice8, CreateTexture)(dxif *self, vb_i32 w, vb_i32 h, vb_i32 levels, vb_i32 usage, vb_i32 fmt, vb_i32 pool, dxif **r)
{
    *r = d8_texture(self, w, h, levels, usage, fmt, pool);
    return *r ? DX_OK : D3DERR8_INVALIDCALL;
}
DXM8(Direct3DDevice8, CreateVolumeTexture)(dxif *self, vb_i32 w, vb_i32 h, vb_i32 dp, vb_i32 l, vb_i32 u, vb_i32 f, vb_i32 p, dxif **r)
{ (void)self; (void)w; (void)h; (void)dp; (void)l; (void)u; (void)f; (void)p; *r = nullptr; return dx_notimpl("Direct3DDevice8.CreateVolumeTexture"); }
DXM8(Direct3DDevice8, CreateCubeTexture)(dxif *self, vb_i32 e, vb_i32 l, vb_i32 u, vb_i32 f, vb_i32 p, dxif **r)
{ (void)self; (void)e; (void)l; (void)u; (void)f; (void)p; *r = nullptr; return dx_notimpl("Direct3DDevice8.CreateCubeTexture"); }
static dxif *d8_buffer(dxif *dev, vb_i32 len, vb_i32 usage, vb_i32 fvf_fmt, vb_i32 pool, bool index)
{
    if (len <= 0) return nullptr;
    D8Buf *b = new D8Buf;
    b->mem.assign((size_t)len, 0);
    b->usage = usage; b->pool = pool; b->index = index;
    if (index) b->fmt = fvf_fmt ? fvf_fmt : 101; else { b->fvf = fvf_fmt; b->fmt = 100; }
    b->dev = dev; dx_keep(dev);
    return dx8_new(index ? "Direct3DIndexBuffer8" : "Direct3DVertexBuffer8", b);
}
DXM8(Direct3DDevice8, CreateVertexBuffer)(dxif *self, vb_i32 len, vb_i32 usage, vb_i32 fvf, vb_i32 pool, dxif **r)
{ *r = d8_buffer(self, len, usage, fvf, pool, false); return *r ? DX_OK : D3DERR8_INVALIDCALL; }
DXM8(Direct3DDevice8, CreateIndexBuffer)(dxif *self, vb_i32 len, vb_i32 usage, vb_i32 fmt, vb_i32 pool, dxif **r)
{ *r = d8_buffer(self, len, usage, fmt, pool, true); return *r ? DX_OK : D3DERR8_INVALIDCALL; }
DXM8(Direct3DDevice8, CreateRenderTarget)(dxif *self, vb_i32 w, vb_i32 h, vb_i32 fmt, vb_i32 ms, vb_i32 lockable, dxif **r)
{ (void)ms; (void)lockable; *r = d8_surface(self, w, h, fmt, 1, 0); return *r ? DX_OK : D3DERR8_INVALIDCALL; }
DXM8(Direct3DDevice8, CreateDepthStencilSurface)(dxif *self, vb_i32 w, vb_i32 h, vb_i32 fmt, vb_i32 ms, dxif **r)
{ (void)ms; *r = d8_depth_fmt(fmt) ? d8_surface(self, w, h, fmt, 2, 0) : nullptr; return *r ? DX_OK : D3DERR8_INVALIDCALL; }
DXM8(Direct3DDevice8, CreateImageSurface)(dxif *self, vb_i32 w, vb_i32 h, vb_i32 fmt, dxif **r)
{ *r = d8_surface(self, w, h, fmt, 0, 2); return *r ? DX_OK : D3DERR8_INVALIDCALL; }
DXM8(Direct3DDevice8, CopyRects)(dxif *self, dxif *src, void *rects, vb_i32 n, dxif *dst, void *points)
{
    (void)self;
    DxSurf *s = dx_impl<DxSurf>(d8_inner(src)), *t = dx_impl<DxSurf>(d8_inner(dst));
    if (!s || !t) return D3DERR8_INVALIDCALL;
    const vb_i32 *rc = (const vb_i32 *)rects, *pt = (const vb_i32 *)points;
    int cnt = rc && n > 0 ? n : 1;
    for (int i = 0; i < cnt; i++) {
        QRect r = rc && n > 0 ? QRect(rc[i * 4], rc[i * 4 + 1], rc[i * 4 + 2] - rc[i * 4], rc[i * 4 + 3] - rc[i * 4 + 1]) : QRect(0, 0, s->w, s->h);
        QPoint p = pt ? QPoint(pt[i * 2], pt[i * 2 + 1]) : r.topLeft();
        dx_copy(t, QRect(p, r.size()), s, r, false, 0, 0, false, 0, 0, false, false, QRect(0, 0, t->w, t->h));
    }
    return DX_OK;
}
DXM8(Direct3DDevice8, UpdateTexture)(dxif *self, dxif *src, dxif *dst)
{
    (void)self;
    D8Tex *a = dx_impl<D8Tex>(src), *b = dx_impl<D8Tex>(dst);
    if (!a || !b) return D3DERR8_INVALIDCALL;
    for (size_t i = 0; i < a->lv.size() && i < b->lv.size(); i++) {
        DxSurf *s = dx_impl<DxSurf>(d8_inner(a->lv[i])), *t = dx_impl<DxSurf>(d8_inner(b->lv[i]));
        if (s && t) dx_copy(t, QRect(0, 0, t->w, t->h), s, QRect(0, 0, s->w, s->h), false, 0, 0, false, 0, 0, false, false, QRect(0, 0, t->w, t->h));
    }
    return DX_OK;
}
DXM8(Direct3DDevice8, GetFrontBuffer)(dxif *self, dxif *dst)
{
    D8D(self);
    DxSurf *s = dx_impl<DxSurf>(d8_inner(d->back)), *t = dx_impl<DxSurf>(d8_inner(dst));
    if (!s || !t) return D3DERR8_INVALIDCALL;
    dx_copy(t, QRect(0, 0, t->w, t->h), s, QRect(0, 0, s->w, s->h), false, 0, 0, false, 0, 0, false, false, QRect(0, 0, t->w, t->h));
    return DX_OK;
}
DXM8(Direct3DDevice8, SetRenderTarget)(dxif *self, dxif *rt, dxif *zs, vb_i32 flags)
{
    (void)flags;
    D8D(self);
    if (rt) { dx_drop(&d->rt); d->rt = rt; dx_keep(rt); }
    dx_drop(&d->zs); d->zs = zs; dx_keep(zs);
    DxSurf *t = dx_impl<DxSurf>(d8_inner(d->rt));
    if (t) d->im.vp = DX_D3DVIEWPORT7{ 0, 0, t->w, t->h, 0, 1 };
    return DX_OK;
}
DXM8(Direct3DDevice8, GetRenderTarget)(dxif *self, dxif **r) { D8D(self); *r = d->rt; dx_keep(*r); return DX_OK; }
DXM8(Direct3DDevice8, GetDepthStencilSurface)(dxif *self, dxif **r) { D8D(self); *r = d->zs; dx_keep(*r); return *r ? DX_OK : D3DERR8_NOTAVAILABLE; }
DXM8(Direct3DDevice8, BeginScene)(dxif *self) { D8D(self); if (d->im.scene) return D3DERR8_INVALIDCALL; d->im.scene = true; return DX_OK; }
DXM8(Direct3DDevice8, EndScene)(dxif *self) { D8D(self); if (!d->im.scene) return D3DERR8_INVALIDCALL; d->im.scene = false; return DX_OK; }
DXM8(Direct3DDevice8, Clear)(dxif *self, vb_i32 n, void *rects, vb_i32 flags, vb_i32 color, float z, vb_i32 stencil)
{
    (void)stencil;
    D8D(self);
    if (!d8_bind(d)) return D3DERR8_INVALIDCALL;
    ImTarget t;
    if (!im_target(&d->im, &t)) return DX_OK;
    if ((flags & 2) && !t.z) return D3DERR8_INVALIDCALL;
    std::vector<QRect> rs;
    const vb_i32 *rc = (const vb_i32 *)rects;
    if (rc && n > 0) for (int i = 0; i < n; i++) rs.push_back(QRect(QPoint(rc[i * 4], rc[i * 4 + 1]), QPoint(rc[i * 4 + 2] - 1, rc[i * 4 + 3] - 1)));
    else rs.push_back(QRect(0, 0, t.w, t.h));    /* (none: the whole viewport) */
    QRect vp(t.cx0, t.cy0, t.cx1 - t.cx0, t.cy1 - t.cy0);
    vb_u32 rgb = (vb_u32)color & 0xFFFFFF;
    for (QRect r : rs) {
        r = r.intersected(vp);
        for (int y = r.top(); y <= r.bottom(); y++)
            for (int x = r.left(); x <= r.right(); x++) {
                if (flags & 1) t.put(x, y, rgb);
                if ((flags & 2) && t.z) t.z[(size_t)y * t.w + x] = z;
            }
    }
    return DX_OK;
}
/* the transforms: WORLD 256 (and 256 + n of the vertex blending), VIEW 2, PROJECTION 3, TEXTURE0.. 16.. */
static RM4 *d8_xf(D8Dev *d, vb_i32 t)
{
    static RM4 junk;
    if (t == 256) return &d->im.xf[0];
    if (t == 2) return &d->im.xf[1];
    if (t == 3) return &d->im.xf[2];
    if ((t >= 16 && t <= 23) || (t > 256 && t < 512)) { junk = rm_id(); return &junk; }
    return nullptr;
}
DXM8(Direct3DDevice8, SetTransform)(dxif *self, vb_i32 type, DX8_D3DMATRIX *m)
{ D8D(self); RM4 *x = d8_xf(d, type); if (!x) return D3DERR8_INVALIDCALL; memcpy(&x->m[0][0], m, 64); return DX_OK; }
DXM8(Direct3DDevice8, GetTransform)(dxif *self, vb_i32 type, DX8_D3DMATRIX *m)
{ D8D(self); RM4 *x = d8_xf(d, type); if (!x) return D3DERR8_INVALIDCALL; memcpy(m, &x->m[0][0], 64); return DX_OK; }
DXM8(Direct3DDevice8, MultiplyTransform)(dxif *self, vb_i32 type, DX8_D3DMATRIX *m)
{
    D8D(self);
    RM4 *x = d8_xf(d, type);
    if (!x) return D3DERR8_INVALIDCALL;
    RM4 a; memcpy(&a.m[0][0], m, 64);
    *x = rm_mul(a, *x);
    return DX_OK;
}
DXM8(Direct3DDevice8, SetViewport)(dxif *self, DX8_D3DVIEWPORT8 *v)
{
    D8D(self);
    if (v->Width <= 0 || v->Height <= 0) return D3DERR8_INVALIDCALL;
    d->im.vp = DX_D3DVIEWPORT7{ v->x, v->y, v->Width, v->Height, v->MinZ, v->MaxZ };
    return DX_OK;
}
DXM8(Direct3DDevice8, GetViewport)(dxif *self, DX8_D3DVIEWPORT8 *v)
{
    D8D(self);
    *v = DX8_D3DVIEWPORT8{ d->im.vp.lX, d->im.vp.lY, d->im.vp.lWidth, d->im.vp.lHeight, d->im.vp.minz, d->im.vp.maxz };
    return DX_OK;
}
static_assert(sizeof(DX8_D3DMATERIAL8) == sizeof(DX_D3DMATERIAL7), "material");
static_assert(sizeof(DX8_D3DLIGHT8) == sizeof(DX_D3DLIGHT7), "light");
DXM8(Direct3DDevice8, SetMaterial)(dxif *self, DX8_D3DMATERIAL8 *m) { D8D(self); memcpy(&d->im.mat, m, sizeof *m); return DX_OK; }
DXM8(Direct3DDevice8, GetMaterial)(dxif *self, DX8_D3DMATERIAL8 *m) { D8D(self); memcpy(m, &d->im.mat, sizeof *m); return DX_OK; }
DXM8(Direct3DDevice8, SetLight)(dxif *self, vb_i32 i, DX8_D3DLIGHT8 *l)
{
    D8D(self);
    if (i < 0 || l->Type < 1 || l->Type > 3) return D3DERR8_INVALIDCALL;
    ImLight &x = d->im.lights[i];
    memcpy(&x.l, l, sizeof *l);
    x.set = true;
    return DX_OK;
}
DXM8(Direct3DDevice8, GetLight)(dxif *self, vb_i32 i, DX8_D3DLIGHT8 *l)
{
    D8D(self);
    auto it = d->im.lights.find(i);
    if (it == d->im.lights.end() || !it->second.set) return D3DERR8_INVALIDCALL;
    memcpy(l, &it->second.l, sizeof *l);
    return DX_OK;
}
DXM8(Direct3DDevice8, LightEnable)(dxif *self, vb_i32 i, vb_i32 on)
{
    D8D(self);
    if (i < 0) return D3DERR8_INVALIDCALL;
    ImLight &x = d->im.lights[i];
    if (!x.set) {                                /* a light never set: white, directional, down the z axis (DX8) */
        memset(&x.l, 0, sizeof x.l);
        x.l.dltType = 3; x.l.diffuse = DX_D3DCOLORVALUE{ 1, 1, 1, 0 }; x.l.direction = DX_D3DVECTOR{ 0, 0, 1 };
        x.set = true;
    }
    x.on = on != 0;
    return DX_OK;
}
DXM8(Direct3DDevice8, GetLightEnable)(dxif *self, vb_i32 i, vb_i32 *on)
{
    D8D(self);
    auto it = d->im.lights.find(i);
    if (it == d->im.lights.end() || !it->second.set) return D3DERR8_INVALIDCALL;
    *on = it->second.on ? 1 : 0;
    return DX_OK;
}
DXM8(Direct3DDevice8, SetClipPlane)(dxif *self, vb_i32 i, DX8_D3DPLANE *p)
{ D8D(self); if (i < 0 || i > 5) return D3DERR8_INVALIDCALL; memcpy(d->im.clip[i], p, 16); return DX_OK; }
DXM8(Direct3DDevice8, GetClipPlane)(dxif *self, vb_i32 i, DX8_D3DPLANE *p)
{ D8D(self); if (i < 0 || i > 5) return D3DERR8_INVALIDCALL; memcpy(p, d->im.clip[i], 16); return DX_OK; }
DXM8(Direct3DDevice8, SetRenderState)(dxif *self, vb_i32 s, vb_i32 v)
{
    D8D(self);
    if (s < 0 || s > 255) return D3DERR8_INVALIDCALL;
    d->im.rs[s] = v;
    if (d->im.recording) d->im.rec.rs[s] = v;
    return DX_OK;
}
DXM8(Direct3DDevice8, GetRenderState)(dxif *self, vb_i32 s, vb_i32 *v) { D8D(self); if (s < 0 || s > 255) return D3DERR8_INVALIDCALL; *v = d->im.rs[s]; return DX_OK; }
DXM8(Direct3DDevice8, BeginStateBlock)(dxif *self) { D8D(self); if (d->im.recording) return D3DERR8_INVALIDCALL; d->im.recording = 1; im_snap(&d->im, &d->im.rec); return DX_OK; }
DXM8(Direct3DDevice8, EndStateBlock)(dxif *self, vb_i32 *id)
{
    D8D(self);
    if (!d->im.recording) return D3DERR8_INVALIDCALL;
    d->im.recording = 0;
    *id = d->im.nextblock++;
    im_snap(&d->im, &d->im.blocks[*id]);
    return DX_OK;
}
DXM8(Direct3DDevice8, ApplyStateBlock)(dxif *self, vb_i32 id)
{ D8D(self); auto it = d->im.blocks.find(id); if (it == d->im.blocks.end()) return D3DERR8_INVALIDCALL; im_apply(&d->im, it->second); return DX_OK; }
DXM8(Direct3DDevice8, CaptureStateBlock)(dxif *self, vb_i32 id)
{ D8D(self); auto it = d->im.blocks.find(id); if (it == d->im.blocks.end()) return D3DERR8_INVALIDCALL; im_snap(&d->im, &it->second); return DX_OK; }
DXM8(Direct3DDevice8, DeleteStateBlock)(dxif *self, vb_i32 id) { D8D(self); d->im.blocks.erase(id); return DX_OK; }
DXM8(Direct3DDevice8, CreateStateBlock)(dxif *self, vb_i32 type, vb_i32 *id)
{ (void)type; D8D(self); *id = d->im.nextblock++; im_snap(&d->im, &d->im.blocks[*id]); return DX_OK; }
DXM8(Direct3DDevice8, SetClipStatus)(dxif *self, DX8_D3DCLIPSTATUS8 *c) { D8D(self); d->im.cs.lStatus = c->ClipUnion; return DX_OK; }
DXM8(Direct3DDevice8, GetClipStatus)(dxif *self, DX8_D3DCLIPSTATUS8 *c) { D8D(self); c->ClipUnion = d->im.cs.lStatus; c->ClipIntersection = 0; return DX_OK; }
DXM8(Direct3DDevice8, GetTexture)(dxif *self, vb_i32 st, dxif **r)
{ D8D(self); if (st < 0 || st > 7) return D3DERR8_INVALIDCALL; *r = d->tex[st]; dx_keep(*r); return DX_OK; }
DXM8(Direct3DDevice8, SetTexture)(dxif *self, vb_i32 st, dxif *t)
{
    D8D(self);
    if (st < 0 || st > 7) return D3DERR8_INVALIDCALL;
    dxif *own = nullptr;                         /* (a texture given as another of its interfaces: the object) */
    if (t) { dxobj *o = dx_obj(t); own = o ? &o->itf : t; }
    dx_drop(&d->tex[st]); d->tex[st] = own; dx_keep(own);
    return DX_OK;
}
DXM8(Direct3DDevice8, GetTextureStageState)(dxif *self, vb_i32 st, vb_i32 ty, vb_i32 *v)
{ D8D(self); if (st < 0 || st > 7 || ty < 0 || ty > 31) return D3DERR8_INVALIDCALL; *v = d->im.tss[st][ty]; return DX_OK; }
DXM8(Direct3DDevice8, SetTextureStageState)(dxif *self, vb_i32 st, vb_i32 ty, vb_i32 v)
{
    D8D(self);
    if (st < 0 || st > 7 || ty < 0 || ty > 31) return D3DERR8_INVALIDCALL;
    d->im.tss[st][ty] = v;
    if (d->im.recording) d->im.rec.tss[st][ty] = v;
    return DX_OK;
}
DXM8(Direct3DDevice8, ValidateDevice)(dxif *self, vb_i32 *n) { (void)self; *n = 1; return DX_OK; }
DXM8(Direct3DDevice8, GetInfo)(dxif *self, vb_i32 f, void *i, vb_i32 s) { (void)self; (void)f; (void)i; (void)s; return D3DERR8_NOTAVAILABLE; }
DXM8(Direct3DDevice8, SetPaletteEntries)(dxif *self, vb_i32 n, void *e) { (void)self; (void)n; (void)e; return DX_OK; }
DXM8(Direct3DDevice8, GetPaletteEntries)(dxif *self, vb_i32 n, void *e) { (void)self; (void)n; (void)e; return DX_OK; }
DXM8(Direct3DDevice8, SetCurrentTexturePalette)(dxif *self, vb_i32 n) { (void)self; (void)n; return DX_OK; }
DXM8(Direct3DDevice8, GetCurrentTexturePalette)(dxif *self, vb_i32 *n) { (void)self; *n = 0; return DX_OK; }

/* drawing: the vertices of the streams - in the FVF of SetVertexShader, or as the declaration of a vertex shader
   (CreateVertexShader) has them; its function, if any, makes each vertex (dx8_shader.inc) */
static vb_i32 d8_nverts(vb_i32 pt, vb_i32 prims)
{
    switch (pt) {
    case 1: return prims; case 2: return prims * 2; case 3: return prims + 1;
    case 4: return prims * 3; case 5: case 6: return prims + 2;
    }
    return 0;
}
static const D8Shader *d8_vshader(D8Dev *d)
{
    if (!(d->vshader & 1)) return nullptr;
    auto it = d->vshaders.find(d->vshader >> 1);
    return it != d->vshaders.end() ? &it->second : nullptr;
}
static vb_i32 d8_fvf(D8Dev *d)
{
    if (d->vshader & 1) { const D8Shader *s = d8_vshader(d); return s ? s->decl.fvf : 0; }
    return d->vshader;
}
/* the registers of vertex i: stream 0 at data (stride), the others from their buffers (vertex first + i) */
static void d8_inputs(D8Dev *d, const D8Decl &D, const vb_u8 *data, vb_i32 stride, vb_i32 first, vb_i32 i, float v[16][4])
{
    for (int r = 0; r < 16; r++) { v[r][0] = v[r][1] = v[r][2] = 0; v[r][3] = 1; }
    for (const D8DeclReg &R : D.regs) {
        if (R.reg < 0 || R.reg > 15) continue;
        const vb_u8 *p = nullptr;
        int sz = d8_decl_size(R.type);
        if (R.stream == 0 && data) p = data + (size_t)i * stride + R.offset;
        else if (D8Buf *b = dx_impl<D8Buf>(d->stream[R.stream & 15])) {
            size_t at = (size_t)(first + i) * (size_t)d->stride[R.stream & 15] + (size_t)R.offset;
            if (at + (size_t)sz <= b->mem.size()) p = b->mem.data() + at;
        }
        if (p) d8_decl_read(p, R.type, v[R.reg]);
    }
}
static DXHR d8_draw(D8Dev *d, vb_i32 pt, const vb_u8 *data, vb_i32 stride, vb_i32 nv, const std::vector<int> *idx, vb_i32 first = 0)
{
    if (pt < 1 || pt > 6) return D3DERR8_INVALIDCALL;
    const D8Shader *vs = d8_vshader(d);
    vb_i32 fvf = d8_fvf(d);
    int vsz = im_fvf_size(fvf);
    if (!vs && !vsz) return D3DERR8_INVALIDCALL;
    if (vs && !vs->func && !vsz) return D3DERR8_INVALIDCALL;
    if (!d8_bind(d)) return D3DERR8_INVALIDCALL;
    if (nv <= 0) return DX_OK;
    /* the pixel shader set: it colors the pixels of this drawing */
    struct PsGuard { ImDev *im; ~PsGuard() { im->psfn = nullptr; im->ps = nullptr; } } guard{ &d->im };
    if (d->pshader) {
        auto it = d->pshaders.find(d->pshader);
        if (it != d->pshaders.end()) { d->psctx.S = &it->second; d->psctx.c = d->psc; d->im.ps = &d->psctx; d->im.psfn = d8_run_ps; }
    }
    if (vs && vs->func) {                        /* a vertex shader: clip space vertices to the rasterizer */
        ImDraw D;
        if (!im_draw_setup(&D, &d->im)) return DX_OK;
        float c[96][4];
        memcpy(c, d->vsc, sizeof c);
        for (const auto &k : vs->decl.consts) if (k.first >= 0 && k.first < 96) for (int j = 0; j < 4; j++) c[k.first][j] = k.second[(size_t)j];
        for (const auto &k : vs->defs) if (k.first >= 0 && k.first < 96) for (int j = 0; j < 4; j++) c[k.first][j] = k.second[(size_t)j];
        std::vector<ImV> pv((size_t)nv);
        D8VS m;
        m.c = c;
        auto c255 = [](float x) { return (x < 0 ? 0 : x > 1 ? 1 : x) * 255.0f; };
        for (vb_i32 i = 0; i < nv; i++) {
            d8_inputs(d, vs->decl, data, stride, first, i, m.v);
            m.a0 = 0;
            d8_run_vs(vs, &m);
            ImV &o = pv[(size_t)i];
            memset(&o, 0, sizeof o);
            o.x = m.pos[0]; o.y = m.pos[1]; o.z = m.pos[2]; o.w = m.pos[3];
            o.r = c255(m.d[0][0]); o.g = c255(m.d[0][1]); o.b = c255(m.d[0][2]); o.a = c255(m.d[0][3]);
            o.sr = c255(m.d[1][0]); o.sg = c255(m.d[1][1]); o.sb = c255(m.d[1][2]); o.sa = c255(m.d[1][3]);
            o.fog = m.fog < 0 ? 0 : m.fog > 1 ? 1 : m.fog;
            for (int k = 0; k < 8; k++) { o.tc[k][0] = m.t[k][0]; o.tc[k][1] = m.t[k][1]; }
            o.c = rv(0, 0, 0);
        }
        return im_prims_pv(&D, pt, pv, idx, false);
    }
    if (vs) {                                    /* a declaration only: its registers packed as its FVF */
        std::vector<vb_u8> tmp((size_t)nv * vsz);
        float v[16][4];
        int ntex = (fvf >> 8) & 0xF;
        for (vb_i32 i = 0; i < nv; i++) {
            d8_inputs(d, vs->decl, data, stride, first, i, v);
            vb_u8 *o = &tmp[(size_t)i * vsz];
            auto put = [&](const void *x, size_t n) { memcpy(o, x, n); o += n; };
            auto col = [](const float *c) { auto b = [](float x) { return (vb_u32)(x < 0 ? 0 : x > 1 ? 255 : (int)(x * 255 + 0.5f)); };
                                            return b(c[3]) << 24 | b(c[0]) << 16 | b(c[1]) << 8 | b(c[2]); };
            put(v[0], 12);
            if (fvf & 0x10) put(v[3], 12);
            if (fvf & 0x40) { vb_u32 c = col(v[5]); put(&c, 4); }
            if (fvf & 0x80) { vb_u32 c = col(v[6]); put(&c, 4); }
            for (int k = 0; k < ntex; k++) put(v[7 + k], 8);
        }
        return im_prims(&d->im, pt, fvf, tmp.data(), nv, idx);
    }
    if (stride == vsz || stride <= 0) return im_prims(&d->im, pt, fvf, data, nv, idx);
    std::vector<vb_u8> tmp((size_t)nv * vsz);
    for (vb_i32 i = 0; i < nv; i++) memcpy(&tmp[(size_t)i * vsz], data + (size_t)i * stride, (size_t)std::min(vsz, stride));
    return im_prims(&d->im, pt, fvf, tmp.data(), nv, idx);
}
DXM8(Direct3DDevice8, DrawPrimitive)(dxif *self, vb_i32 pt, vb_i32 start, vb_i32 prims)
{
    D8D(self);
    D8Buf *b = dx_impl<D8Buf>(d->stream[0]);
    vb_i32 st = d->stride[0];
    if (!b || st <= 0) return D3DERR8_INVALIDCALL;
    vb_i32 nv = d8_nverts(pt, prims);
    if (start < 0 || (size_t)(start + nv) * st > b->mem.size()) return D3DERR8_INVALIDCALL;
    return d8_draw(d, pt, b->mem.data() + (size_t)start * st, st, nv, nullptr, start);
}
DXM8(Direct3DDevice8, DrawIndexedPrimitive)(dxif *self, vb_i32 pt, vb_i32 minIndex, vb_i32 numVerts, vb_i32 startIndex, vb_i32 prims)
{
    (void)minIndex;
    D8D(self);
    D8Buf *b = dx_impl<D8Buf>(d->stream[0]), *ib = dx_impl<D8Buf>(d->ib);
    vb_i32 st = d->stride[0];
    if (!b || !ib || st <= 0) return D3DERR8_INVALIDCALL;
    vb_i32 ni = d8_nverts(pt, prims), isz = ib->fmt == 102 ? 4 : 2;
    if (startIndex < 0 || (size_t)(startIndex + ni) * isz > ib->mem.size()) return D3DERR8_INVALIDCALL;
    std::vector<int> idx((size_t)ni);
    for (vb_i32 i = 0; i < ni; i++) {
        const vb_u8 *p = ib->mem.data() + (size_t)(startIndex + i) * isz;
        vb_i32 v = 0;
        if (isz == 2) { vb_u16 s; memcpy(&s, p, 2); v = s; } else memcpy(&v, p, 4);
        idx[(size_t)i] = v;
    }
    vb_i32 base = d->basevertex;
    vb_i32 nv = (vb_i32)(b->mem.size() / (size_t)st) - base;
    (void)numVerts;
    if (base < 0 || nv <= 0) return D3DERR8_INVALIDCALL;
    return d8_draw(d, pt, b->mem.data() + (size_t)base * st, st, nv, &idx, base);
}
DXM8(Direct3DDevice8, DrawPrimitiveUP)(dxif *self, vb_i32 pt, vb_i32 prims, void *data, vb_i32 stride)
{
    D8D(self);
    if (!data) return D3DERR8_INVALIDCALL;
    return d8_draw(d, pt, (const vb_u8 *)data, stride, d8_nverts(pt, prims), nullptr);
}
DXM8(Direct3DDevice8, DrawIndexedPrimitiveUP)(dxif *self, vb_i32 pt, vb_i32 minIndex, vb_i32 numVerts, vb_i32 prims, void *idata, vb_i32 ifmt, void *vdata, vb_i32 stride)
{
    (void)minIndex;
    D8D(self);
    if (!idata || !vdata) return D3DERR8_INVALIDCALL;
    vb_i32 ni = d8_nverts(pt, prims);
    std::vector<int> idx((size_t)ni);
    for (vb_i32 i = 0; i < ni; i++) {
        if (ifmt == 102) { vb_i32 v; memcpy(&v, (const vb_u8 *)idata + (size_t)i * 4, 4); idx[(size_t)i] = v; }
        else { vb_u16 v; memcpy(&v, (const vb_u8 *)idata + (size_t)i * 2, 2); idx[(size_t)i] = v; }
    }
    return d8_draw(d, pt, (const vb_u8 *)vdata, stride, minIndex + numVerts, &idx);
}
DXM8(Direct3DDevice8, ProcessVertices)(dxif *self, vb_i32 a, vb_i32 b, vb_i32 c, dxif *dst, vb_i32 f)
{ (void)self; (void)a; (void)b; (void)c; (void)dst; (void)f; return dx_notimpl("Direct3DDevice8.ProcessVertices"); }
/* vertex shaders: the declaration (D3DVSD_*), the function (the tokens of D3DXAssembleShader) if any */
DXM8(Direct3DDevice8, CreateVertexShader)(dxif *self, vb_i32 *decl, void *func, vb_i32 *handle, vb_i32 usage)
{
    (void)usage;
    D8D(self);
    D8Shader S;
    d8_decl_parse(decl, &S.decl);
    if (func) {
        if (!d8_shader_of((const vb_i32 *)func, false, &S)) return D3DERR8_INVALIDCALL;
        S.func = true;
    }
    vb_i32 h = d->nextvs++;
    d->vshaders[h] = S;
    *handle = (h << 1) | 1;
    return DX_OK;
}
DXM8(Direct3DDevice8, SetVertexShader)(dxif *self, vb_i32 h) { D8D(self); d->vshader = h; return DX_OK; }
DXM8(Direct3DDevice8, GetVertexShader)(dxif *self, vb_i32 *h) { D8D(self); *h = d->vshader; return DX_OK; }
DXM8(Direct3DDevice8, DeleteVertexShader)(dxif *self, vb_i32 h)
{
    D8D(self);
    if (!(h & 1) || !d->vshaders.erase(h >> 1)) return D3DERR8_INVALIDCALL;
    if (d->vshader == h) d->vshader = 0;
    return DX_OK;
}
DXM8(Direct3DDevice8, SetVertexShaderConstant)(dxif *self, vb_i32 r, void *p, vb_i32 n)
{
    D8D(self);
    if (!p || r < 0 || n < 0 || r + n > 96) return D3DERR8_INVALIDCALL;
    memcpy(d->vsc[r], p, (size_t)n * 16);
    return DX_OK;
}
DXM8(Direct3DDevice8, GetVertexShaderConstant)(dxif *self, vb_i32 r, void *p, vb_i32 n)
{
    D8D(self);
    if (!p || r < 0 || n < 0 || r + n > 96) return D3DERR8_INVALIDCALL;
    memcpy(p, d->vsc[r], (size_t)n * 16);
    return DX_OK;
}
DXM8(Direct3DDevice8, SetStreamSource)(dxif *self, vb_i32 n, dxif *vb, vb_i32 stride)
{
    D8D(self);
    if (n < 0 || n > 15) return D3DERR8_INVALIDCALL;
    dx_drop(&d->stream[n]); d->stream[n] = vb; dx_keep(vb);
    d->stride[n] = stride;
    return DX_OK;
}
DXM8(Direct3DDevice8, GetStreamSource)(dxif *self, vb_i32 n, dxif **vb, vb_i32 *stride)
{
    D8D(self);
    if (n < 0 || n > 15) return D3DERR8_INVALIDCALL;
    *vb = d->stream[n]; dx_keep(*vb); *stride = d->stride[n];
    return DX_OK;
}
DXM8(Direct3DDevice8, SetIndices)(dxif *self, dxif *ib, vb_i32 base) { D8D(self); dx_drop(&d->ib); d->ib = ib; dx_keep(ib); d->basevertex = base; return DX_OK; }
DXM8(Direct3DDevice8, GetIndices)(dxif *self, dxif **ib, vb_i32 *base) { D8D(self); *ib = d->ib; dx_keep(*ib); *base = d->basevertex; return DX_OK; }
/* pixel shaders (ps.1.0 - 1.3): the tokens, run for each pixel (dx8_shader.inc) */
DXM8(Direct3DDevice8, CreatePixelShader)(dxif *self, vb_i32 *f, vb_i32 *h)
{
    D8D(self);
    *h = 0;
    D8Shader S;
    if (!d8_shader_of(f, true, &S)) return D3DERR8_INVALIDCALL;
    vb_i32 k = d->nextps++;
    d->pshaders[k] = S;
    *h = k;
    return DX_OK;
}
DXM8(Direct3DDevice8, SetPixelShader)(dxif *self, vb_i32 h) { D8D(self); d->pshader = h; return DX_OK; }
DXM8(Direct3DDevice8, GetPixelShader)(dxif *self, vb_i32 *h) { D8D(self); *h = d->pshader; return DX_OK; }
DXM8(Direct3DDevice8, DeletePixelShader)(dxif *self, vb_i32 h)
{
    D8D(self);
    if (!d->pshaders.erase(h)) return D3DERR8_INVALIDCALL;
    if (d->pshader == h) d->pshader = 0;
    return DX_OK;
}
DXM8(Direct3DDevice8, SetPixelShaderConstant)(dxif *self, vb_i32 r, void *p, vb_i32 n)
{
    D8D(self);
    if (!p || r < 0 || n < 0 || r + n > 8) return D3DERR8_INVALIDCALL;
    memcpy(d->psc[r], p, (size_t)n * 16);
    return DX_OK;
}
DXM8(Direct3DDevice8, GetPixelShaderConstant)(dxif *self, vb_i32 r, void *p, vb_i32 n)
{
    D8D(self);
    if (!p || r < 0 || n < 0 || r + n > 8) return D3DERR8_INVALIDCALL;
    memcpy(p, d->psc[r], (size_t)n * 16);
    return DX_OK;
}

/* ---------------------------------------------------------------- the resources */
static DXHR d8_getdev(dxif *self, dxif **r) { D8Res *x = dx_impl<D8Res>(self); if (!x) return D3DERR8_INVALIDCALL; *r = x->dev; dx_keep(*r); return DX_OK; }
DXM8(Direct3DTexture8, GetDevice)(dxif *self, dxif **r) { return d8_getdev(self, r); }
DXM8(Direct3DTexture8, SetPriority)(dxif *self, vb_i32 p) { D8Res *x = dx_impl<D8Res>(self); if (!x) return 0; vb_i32 o = x->prio; x->prio = p; return o; }
DXM8(Direct3DTexture8, GetPriority)(dxif *self) { D8Res *x = dx_impl<D8Res>(self); return x ? x->prio : 0; }
DXM8(Direct3DTexture8, PreLoad)(dxif *self) { (void)self; return DX_OK; }
DXM8(Direct3DVertexBuffer8, GetDevice)(dxif *self, dxif **r) { return d8_getdev(self, r); }
DXM8(Direct3DVertexBuffer8, SetPriority)(dxif *self, vb_i32 p) { D8Res *x = dx_impl<D8Res>(self); if (!x) return 0; vb_i32 o = x->prio; x->prio = p; return o; }
DXM8(Direct3DVertexBuffer8, GetPriority)(dxif *self) { D8Res *x = dx_impl<D8Res>(self); return x ? x->prio : 0; }
DXM8(Direct3DVertexBuffer8, PreLoad)(dxif *self) { (void)self; return DX_OK; }
DXM8(Direct3DIndexBuffer8, GetDevice)(dxif *self, dxif **r) { return d8_getdev(self, r); }
DXM8(Direct3DIndexBuffer8, SetPriority)(dxif *self, vb_i32 p) { D8Res *x = dx_impl<D8Res>(self); if (!x) return 0; vb_i32 o = x->prio; x->prio = p; return o; }
DXM8(Direct3DIndexBuffer8, GetPriority)(dxif *self) { D8Res *x = dx_impl<D8Res>(self); return x ? x->prio : 0; }
DXM8(Direct3DIndexBuffer8, PreLoad)(dxif *self) { (void)self; return DX_OK; }
DXM8(Direct3DBaseTexture8, GetDevice)(dxif *self, dxif **r) { return d8_getdev(self, r); }
DXM8(Direct3DBaseTexture8, SetPriority)(dxif *self, vb_i32 p) { D8Res *x = dx_impl<D8Res>(self); if (!x) return 0; vb_i32 o = x->prio; x->prio = p; return o; }
DXM8(Direct3DBaseTexture8, GetPriority)(dxif *self) { D8Res *x = dx_impl<D8Res>(self); return x ? x->prio : 0; }
DXM8(Direct3DBaseTexture8, PreLoad)(dxif *self) { (void)self; return DX_OK; }
DXM8(Direct3DResource8, GetDevice)(dxif *self, dxif **r) { return d8_getdev(self, r); }
DXM8(Direct3DResource8, SetPriority)(dxif *self, vb_i32 p) { D8Res *x = dx_impl<D8Res>(self); if (!x) return 0; vb_i32 o = x->prio; x->prio = p; return o; }
DXM8(Direct3DResource8, GetPriority)(dxif *self) { D8Res *x = dx_impl<D8Res>(self); return x ? x->prio : 0; }
DXM8(Direct3DResource8, PreLoad)(dxif *self) { (void)self; return DX_OK; }
DXM8(Direct3DSurface8, GetDevice)(dxif *self, dxif **r) { return d8_getdev(self, r); }
DXM8(Direct3DTexture8, GetType)(dxif *self) { (void)self; return 3; }
DXM8(Direct3DBaseTexture8, GetType)(dxif *self) { (void)self; return 3; }
DXM8(Direct3DVertexBuffer8, GetType)(dxif *self) { (void)self; return 6; }
DXM8(Direct3DIndexBuffer8, GetType)(dxif *self) { (void)self; return 7; }
DXM8(Direct3DResource8, GetType)(dxif *self) { D8Buf *b = dx_impl<D8Buf>(self); return b ? (b->index ? 7 : 6) : dx_impl<D8Tex>(self) ? 3 : 1; }
DXM8(Direct3DTexture8, SetLOD)(dxif *self, vb_i32 l) { D8Tex *t = dx_impl<D8Tex>(self); if (!t) return 0; vb_i32 o = t->lod; t->lod = l; return o; }
DXM8(Direct3DTexture8, GetLOD)(dxif *self) { D8Tex *t = dx_impl<D8Tex>(self); return t ? t->lod : 0; }
DXM8(Direct3DTexture8, GetLevelCount)(dxif *self) { D8Tex *t = dx_impl<D8Tex>(self); return t ? (vb_i32)t->lv.size() : 0; }
DXM8(Direct3DBaseTexture8, SetLOD)(dxif *self, vb_i32 l) { return dx8m_Direct3DTexture8_SetLOD(self, l); }
DXM8(Direct3DBaseTexture8, GetLOD)(dxif *self) { return dx8m_Direct3DTexture8_GetLOD(self); }
DXM8(Direct3DBaseTexture8, GetLevelCount)(dxif *self) { return dx8m_Direct3DTexture8_GetLevelCount(self); }
static void d8_desc(D8Surf *s, DX8_D3DSURFACE_DESC *o)
{
    DxSurf *x = dx_impl<DxSurf>(s->s);
    memset(o, 0, sizeof *o);
    o->Format = s->fmt; o->Type = 1; o->Usage = s->usage; o->Pool = s->pool;
    if (x) { o->Width = x->w; o->Height = x->h; o->Size = x->pitch * x->h; }
}
DXM8(Direct3DSurface8, GetDesc)(dxif *self, DX8_D3DSURFACE_DESC *o) { D8Surf *s = dx_impl<D8Surf>(self); if (!s) return D3DERR8_INVALIDCALL; d8_desc(s, o); return DX_OK; }
DXM8(Direct3DSurface8, GetContainer)(dxif *self, DX8_DXGUID *riid, dxif **r)
{
    (void)riid;
    D8Surf *s = dx_impl<D8Surf>(self);
    if (!s) return D3DERR8_INVALIDCALL;
    *r = s->container ? s->container : s->dev; dx_keep(*r);
    return DX_OK;
}
/* LockRect: the pitch and the address of the pixels (a number of VarPtr: DXCopyMemory, CopyMemory take it) */
static DXHR d8_lock(D8Surf *s, DX8_D3DLOCKED_RECT *lr, const vb_i32 *rc)
{
    DxSurf *x = dx_impl<DxSurf>(s->s);
    if (!x || x->mem.empty()) return D3DERR8_INVALIDCALL;
    int bpp = x->pf.bpp / 8, ox = 0, oy = 0;
    if (rc && rc[2] > rc[0] && rc[3] > rc[1]) { ox = rc[0]; oy = rc[1]; }
    lr->Pitch = x->pitch;
    vb_u8 *p = x->mem.data() + (size_t)oy * x->pitch + (size_t)ox * bpp;
    lr->pBits = vb_varptr(p, (vb_i32)(x->mem.size() - (size_t)(p - x->mem.data())));
    s->locked = true;
    return DX_OK;
}
DXM8(Direct3DSurface8, LockRect)(dxif *self, DX8_D3DLOCKED_RECT *lr, void *rc, vb_i32 f)
{ (void)f; D8Surf *s = dx_impl<D8Surf>(self); if (!s) return D3DERR8_INVALIDCALL; return d8_lock(s, lr, (const vb_i32 *)rc); }
DXM8(Direct3DSurface8, UnlockRect)(dxif *self) { D8Surf *s = dx_impl<D8Surf>(self); if (s) s->locked = false; return DX_OK; }
DXM8(Direct3DTexture8, GetLevelDesc)(dxif *self, vb_i32 l, DX8_D3DSURFACE_DESC *o)
{
    D8Tex *t = dx_impl<D8Tex>(self);
    if (!t || l < 0 || l >= (vb_i32)t->lv.size()) return D3DERR8_INVALIDCALL;
    d8_desc(dx_impl<D8Surf>(t->lv[(size_t)l]), o);
    return DX_OK;
}
DXM8(Direct3DTexture8, GetSurfaceLevel)(dxif *self, vb_i32 l, dxif **r)
{
    D8Tex *t = dx_impl<D8Tex>(self);
    if (!t || l < 0 || l >= (vb_i32)t->lv.size()) return D3DERR8_INVALIDCALL;
    *r = t->lv[(size_t)l]; dx_keep(*r);
    return DX_OK;
}
DXM8(Direct3DTexture8, LockRect)(dxif *self, vb_i32 l, DX8_D3DLOCKED_RECT *lr, void *rc, vb_i32 f)
{
    (void)f;
    D8Tex *t = dx_impl<D8Tex>(self);
    if (!t || l < 0 || l >= (vb_i32)t->lv.size()) return D3DERR8_INVALIDCALL;
    return d8_lock(dx_impl<D8Surf>(t->lv[(size_t)l]), lr, (const vb_i32 *)rc);
}
DXM8(Direct3DTexture8, UnlockRect)(dxif *self, vb_i32 l) { (void)self; (void)l; return DX_OK; }
DXM8(Direct3DTexture8, AddDirtyRect)(dxif *self, void *r) { (void)self; (void)r; return DX_OK; }
DXM8(Direct3DVertexBuffer8, Lock)(dxif *self, vb_i32 off, vb_i32 n, vb_i32 *p, vb_i32 f)
{
    (void)f; (void)n;
    D8Buf *b = dx_impl<D8Buf>(self);
    if (!b || off < 0 || (size_t)off > b->mem.size()) return D3DERR8_INVALIDCALL;
    *p = vb_varptr(b->mem.data() + off, (vb_i32)(b->mem.size() - (size_t)off));
    return DX_OK;
}
DXM8(Direct3DVertexBuffer8, Unlock)(dxif *self) { (void)self; return DX_OK; }
DXM8(Direct3DVertexBuffer8, GetDesc)(dxif *self, DX8_D3DVERTEXBUFFER_DESC *o)
{
    D8Buf *b = dx_impl<D8Buf>(self);
    if (!b) return D3DERR8_INVALIDCALL;
    *o = DX8_D3DVERTEXBUFFER_DESC{ 100, 6, b->usage, b->pool, (vb_i32)b->mem.size(), b->fvf };
    return DX_OK;
}
DXM8(Direct3DIndexBuffer8, Lock)(dxif *self, vb_i32 off, vb_i32 n, vb_i32 *p, vb_i32 f) { return dx8m_Direct3DVertexBuffer8_Lock(self, off, n, p, f); }
DXM8(Direct3DIndexBuffer8, Unlock)(dxif *self) { (void)self; return DX_OK; }
DXM8(Direct3DIndexBuffer8, GetDesc)(dxif *self, DX8_D3DINDEXBUFFER_DESC *o)
{
    D8Buf *b = dx_impl<D8Buf>(self);
    if (!b) return D3DERR8_INVALIDCALL;
    *o = DX8_D3DINDEXBUFFER_DESC{ b->fmt, 7, b->usage, b->pool, (vb_i32)b->mem.size() };
    return DX_OK;
}
