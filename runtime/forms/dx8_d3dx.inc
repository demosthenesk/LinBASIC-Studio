/* dx8_d3dx.inc - D3DX8 of DirectX 8 for VB (Phase 20.2; part of dx8.inc): textures from files, fonts and text,
 * buffers, meshes (made, from .x files with the reader of dx_rmx.inc, drawn by DrawSubset), sprites. */

struct D8X : DxImpl {};
struct D8XBuf : DxImpl {
    std::vector<vb_u8> mem;
    std::vector<DX8_D3DMATERIAL8> mats; QStringList texnames;    /* a buffer of materials (LoadMeshFromX) */
};
struct D8Mesh : DxImpl {
    dxif *dev = nullptr, *vb = nullptr, *ib = nullptr;  /* references: Direct3DDevice8, the buffers (D8Buf) */
    vb_i32 fvf = 0, options = 0, nfaces = 0, nverts = 0;
    std::vector<vb_i32> attr;                    /* the attribute of each face */
    ~D8Mesh() override { dx_drop(&dev); dx_drop(&vb); dx_drop(&ib); }
};
struct D8Font : DxImpl { dxif *dev = nullptr; QFont font; DX8_LOGFONT lf{}; ~D8Font() override { dx_drop(&dev); } };
struct D8Sprite : DxImpl { dxif *dev = nullptr; ~D8Sprite() override { dx_drop(&dev); } };

/* ---------------------------------------------------------------- textures */
static int d8_pow2(int x) { int p = 1; while (p < x && p < 4096) p <<= 1; return p; }
/* a picture into a surface of Direct3D 8 (the D3DX filters: point for D3DX_FILTER_POINT / NONE, else smooth) */
static void d8_put_image(dxif *surf8, const QImage &src, vb_i32 filter, vb_i32 colorkey, const QRect *dstr = nullptr)
{
    DxSurf *s = dx_impl<DxSurf>(d8_inner(surf8));
    if (!s) return;
    QRect dr = dstr ? *dstr : QRect(0, 0, s->w, s->h);
    QImage img = src.convertToFormat(QImage::Format_ARGB32);
    if (img.size() != dr.size())
        img = img.scaled(dr.size(), Qt::IgnoreAspectRatio, ((filter & 0xFF) == 1 || (filter & 0xFF) == 2) ? Qt::FastTransformation : Qt::SmoothTransformation);
    const vb_u8 (*pal)[4] = dx_palette_of(s);
    (void)pal;
    for (int y = 0; y < img.height(); y++) {
        const QRgb *l = (const QRgb *)img.constScanLine(y);
        for (int x = 0; x < img.width(); x++) {
            int px = dr.x() + x, py = dr.y() + y;
            if (px < 0 || py < 0 || px >= s->w || py >= s->h) continue;
            vb_u32 c = l[x];
            if (colorkey && c == (vb_u32)colorkey) c = 0;   /* the colour key: transparent black */
            vb_u32 v = dx_pixel(s, c & 0xFFFFFF);
            if (s->pf.a) {
                int sh = dx_shift(s->pf.a), n = dx_bits(s->pf.a);
                v = (v & ~s->pf.a) | ((((c >> 24) & 255) >> (8 - std::min(8, n))) << sh & s->pf.a);
            }
            dx_put(s, px, py, v);
        }
    }
}
static void d8_fill_levels(D8Tex *t, const QImage &img, vb_i32 filter, vb_i32 colorkey)
{
    for (dxif *lv : t->lv) d8_put_image(lv, img, filter, colorkey);
}
static QImage d8_load_image(const QString &file)
{
    QString p = rm_find(file);
    QImage img;
    if (!p.isEmpty()) img.load(p);
    return img;
}
static DXHR d8_tex_from_image(dxif *dev, const QImage &img, vb_i32 w, vb_i32 h, vb_i32 mips, vb_i32 usage, vb_i32 fmt, vb_i32 pool,
                              vb_i32 filter, vb_i32 colorkey, void *info, dxif **ret)
{
    *ret = nullptr;
    if (img.isNull()) return D3DXERR8_INVALIDDATA;
    if (w == -1 || w == 0) w = w == -1 ? d8_pow2(img.width()) : img.width();
    if (h == -1 || h == 0) h = h == -1 ? d8_pow2(img.height()) : img.height();
    if (!fmt || fmt == -1) fmt = img.hasAlphaChannel() || colorkey ? 21 : 22;
    dxif *t = d8_texture(dev, w, h, mips == -1 ? 0 : mips, usage, fmt, pool);
    if (!t) return D3DERR8_INVALIDCALL;
    d8_fill_levels(dx_impl<D8Tex>(t), img, filter, colorkey);
    if (info) {                                  /* D3DXIMAGE_INFO: Width, Height, Depth, MipLevels, Format */
        vb_i32 *o = (vb_i32 *)info;
        o[0] = img.width(); o[1] = img.height(); o[2] = 1; o[3] = 1; o[4] = img.hasAlphaChannel() ? 21 : 20;
    }
    *ret = t;
    return DX_OK;
}
DXM8(ID3DX8, CreateTexture)(dxif *self, dxif *dev, vb_i32 w, vb_i32 h, vb_i32 mips, vb_i32 usage, vb_i32 fmt, vb_i32 pool, dxif **r)
{
    (void)self;
    if (w <= 0) w = 256;
    if (h <= 0) h = 256;
    *r = d8_texture(dev, d8_pow2(w), d8_pow2(h), mips, usage, fmt > 0 ? fmt : 21, pool);
    return *r ? DX_OK : D3DERR8_INVALIDCALL;
}
DXM8(ID3DX8, CreateTextureFromFile)(dxif *self, dxif *dev, vb_wchar *file, dxif **r)
{ (void)self; return d8_tex_from_image(dev, d8_load_image(dx_str(file)), -1, -1, 0, 0, 0, 1, 0, 0, nullptr, r); }
DXM8(ID3DX8, CreateTextureFromFileEx)(dxif *self, dxif *dev, vb_wchar *file, vb_i32 w, vb_i32 h, vb_i32 mips, vb_i32 usage, vb_i32 fmt, vb_i32 pool,
                                      vb_i32 filter, vb_i32 mipfilter, vb_i32 ck, void *info, void *pal, dxif **r)
{
    (void)self; (void)mipfilter; (void)pal;
    return d8_tex_from_image(dev, d8_load_image(dx_str(file)), w, h, mips, usage, fmt, pool, filter, ck, info, r);
}
DXM8(ID3DX8, CreateTextureFromFileInMemory)(dxif *self, dxif *dev, void *data, vb_i32 n, dxif **r)
{
    (void)self;
    QImage img;
    if (data && n > 0) img.loadFromData((const uchar *)data, n);
    return d8_tex_from_image(dev, img, -1, -1, 0, 0, 0, 1, 0, 0, nullptr, r);
}
DXM8(ID3DX8, CreateTextureFromFileInMemoryEx)(dxif *self, dxif *dev, void *data, vb_i32 n, vb_i32 w, vb_i32 h, vb_i32 mips, vb_i32 usage, vb_i32 fmt,
                                              vb_i32 pool, vb_i32 filter, vb_i32 mipfilter, vb_i32 ck, void *info, void *pal, dxif **r)
{
    (void)self; (void)mipfilter; (void)pal;
    QImage img;
    if (data && n > 0) img.loadFromData((const uchar *)data, n);
    return d8_tex_from_image(dev, img, w, h, mips, usage, fmt, pool, filter, ck, info, r);
}
DXM8(ID3DX8, LoadSurfaceFromFile)(dxif *self, dxif *dst, void *dpal, void *drect, vb_wchar *file, void *srect, vb_i32 filter, vb_i32 ck, void *info)
{
    (void)self; (void)dpal; (void)info;
    QImage img = d8_load_image(dx_str(file));
    if (img.isNull()) return D3DXERR8_INVALIDDATA;
    if (srect) { const vb_i32 *r = (const vb_i32 *)srect; if (r[2] > r[0] && r[3] > r[1]) img = img.copy(QRect(r[0], r[1], r[2] - r[0], r[3] - r[1])); }
    QRect dr;
    const vb_i32 *r = (const vb_i32 *)drect;
    if (r && r[2] > r[0] && r[3] > r[1]) { dr = QRect(r[0], r[1], r[2] - r[0], r[3] - r[1]); d8_put_image(dst, img, filter, ck, &dr); }
    else d8_put_image(dst, img, filter, ck);
    return DX_OK;
}
DXM8(ID3DX8, LoadSurfaceFromSurface)(dxif *self, dxif *dst, void *dpal, void *drect, dxif *src, void *spal, void *srect, vb_i32 filter, vb_i32 ck)
{
    (void)self; (void)dpal; (void)spal;
    DxSurf *s = dx_impl<DxSurf>(d8_inner(src));
    if (!s) return D3DERR8_INVALIDCALL;
    QRect sr(0, 0, s->w, s->h);
    const vb_i32 *r = (const vb_i32 *)srect;
    if (r && r[2] > r[0] && r[3] > r[1]) sr = QRect(r[0], r[1], r[2] - r[0], r[3] - r[1]);
    QImage img = dx_image(s, sr);
    r = (const vb_i32 *)drect;
    if (r && r[2] > r[0] && r[3] > r[1]) { QRect dr(r[0], r[1], r[2] - r[0], r[3] - r[1]); d8_put_image(dst, img, filter, ck, &dr); }
    else d8_put_image(dst, img, filter, ck);
    return DX_OK;
}
DXM8(ID3DX8, CheckTextureRequirements)(dxif *self, dxif *dev, vb_i32 *w, vb_i32 *h, vb_i32 *mips, vb_i32 usage, vb_i32 *fmt, vb_i32 pool)
{
    (void)self; (void)dev; (void)usage; (void)pool;
    if (w) *w = d8_pow2(*w > 0 ? *w : 256);
    if (h) *h = d8_pow2(*h > 0 ? *h : 256);
    DxPF pf;
    if (fmt && !d8_pf(*fmt, &pf)) *fmt = 21;
    if (mips && *mips <= 0) { int n = 1; for (int x = std::max(w ? *w : 1, h ? *h : 1); x > 1; x >>= 1) n++; *mips = n; }
    return DX_OK;
}
DXM8(ID3DX8, FilterTexture)(dxif *self, dxif *t, void *pal, vb_i32 lv, vb_i32 f)
{
    (void)self; (void)pal; (void)f;
    D8Tex *x = dx_impl<D8Tex>(t);
    if (!x || lv < 0 || lv >= (vb_i32)x->lv.size()) return D3DERR8_INVALIDCALL;
    DxSurf *s = dx_impl<DxSurf>(d8_inner(x->lv[(size_t)lv]));
    if (!s) return D3DERR8_INVALIDCALL;
    QImage img = dx_image(s, QRect(0, 0, s->w, s->h));
    for (size_t i = (size_t)lv + 1; i < x->lv.size(); i++) d8_put_image(x->lv[i], img, 0, 0);
    return DX_OK;
}
DXM8(ID3DX8, SaveSurfaceToFile)(dxif *self, vb_wchar *file, vb_i32 fmt, dxif *src, DX8_PALETTEENTRY *pal, DX8_RECT *rc)
{
    (void)self; (void)fmt; (void)pal;
    DxSurf *s = dx_impl<DxSurf>(d8_inner(src));
    if (!s) return D3DERR8_INVALIDCALL;
    QRect r(0, 0, s->w, s->h);
    if (rc && rc->right > rc->left && rc->bottom > rc->top) r = QRect(rc->left, rc->top, rc->right - rc->left, rc->bottom - rc->top);
    return dx_image(s, r).save(native(dx_str(file)), "BMP") ? DX_OK : DXE_FAIL;
}
DXM8(ID3DX8, SaveTextureToFile)(dxif *self, vb_wchar *file, vb_i32 fmt, dxif *t, DX8_PALETTEENTRY *pal)
{
    D8Tex *x = dx_impl<D8Tex>(t);
    if (!x || x->lv.empty()) return D3DERR8_INVALIDCALL;
    return dx8m_ID3DX8_SaveSurfaceToFile(self, file, fmt, x->lv[0], pal, nullptr);
}

/* ---------------------------------------------------------------- fonts and text */
/* the font of a handle of the program (a StdFont's hFont: the font of the runtime's table of GDI objects); the
   system font when unknown */
static QFont d8_font_of(vb_i32 hfont)
{
    QFont f("Arial");
    f.setPixelSize(16);
    if (hfont) {
        auto it = gdi.find(hfont);
        if (it != gdi.end() && it->second.type == 5) f = it->second.font;
    }
    return f;
}
DXM8(ID3DX8, CreateFont)(dxif *self, dxif *dev, vb_i32 hfont, dxif **r)
{
    (void)self;
    D8Font *f = new D8Font;
    f->dev = dev; dx_keep(dev);
    f->font = d8_font_of(hfont);
    f->lf.Height = -f->font.pixelSize(); f->lf.Weight = f->font.bold() ? 700 : 400;
    { QByteArray fn = f->font.family().toLatin1().left(31); memcpy(f->lf.FaceName, fn.constData(), (size_t)fn.size()); }
    *r = dx8_new("D3DXFont", f);
    return *r ? DX_OK : DXE_OUTOFMEMORY;
}
/* text into the render target of the device: DT_CENTER 1, DT_RIGHT 2, DT_VCENTER 4, DT_BOTTOM 8, DT_WORDBREAK 16,
   DT_SINGLELINE 32, DT_CALCRECT 1024; the height of the text */
static vb_i32 d8_text(D8Font *f, const QString &text, DX8_RECT *rc, vb_i32 fmt, vb_i32 color)
{
    D8Dev *d = dx_impl<D8Dev>(f->dev);
    QRect r = rc ? QRect(rc->left, rc->top, rc->right - rc->left, rc->bottom - rc->top) : QRect(0, 0, 4096, 4096);
    int fl = 0;
    fl |= (fmt & 1) ? Qt::AlignHCenter : (fmt & 2) ? Qt::AlignRight : Qt::AlignLeft;
    fl |= (fmt & 4) ? Qt::AlignVCenter : (fmt & 8) ? Qt::AlignBottom : Qt::AlignTop;
    if (fmt & 16) fl |= Qt::TextWordWrap;
    QFontMetrics fm(f->font);
    QRect br = fm.boundingRect(r, fl, text);
    if (fmt & 1024) { if (rc) { rc->right = rc->left + br.width(); rc->bottom = rc->top + br.height(); } return br.height(); }
    if (!d || !d8_bind(d)) return br.height();
    DxSurf *s = dx_impl<DxSurf>(d->im.target);
    if (!s || s->mem.empty()) return br.height();
    QRect area = br.united(r).intersected(QRect(0, 0, s->w, s->h));
    if (area.isEmpty()) return br.height();
    QImage im = dx_image(s, area);
    {
        QPainter p(&im);
        p.setFont(f->font);
        p.setPen(QColor((color >> 16) & 255, (color >> 8) & 255, color & 255, ((vb_u32)color >> 24) & 255));
        p.drawText(r.translated(-area.topLeft()), fl, text);
    }
    for (int y = 0; y < im.height(); y++) {
        const QRgb *l = (const QRgb *)im.constScanLine(y);
        for (int x = 0; x < im.width(); x++) dx_put(s, area.x() + x, area.y() + y, dx_pixel(s, l[x] & 0xFFFFFF));
    }
    return br.height();
}
DXM8(ID3DX8, DrawText)(dxif *self, dxif *font, vb_i32 color, vb_wchar *text, DX8_RECT *rc, vb_i32 fmt)
{
    (void)self;
    D8Font *f = dx_impl<D8Font>(font);
    if (!f) return D3DERR8_INVALIDCALL;
    d8_text(f, dx_str(text), rc, fmt, color);
    return DX_OK;
}
DXM8(D3DXFont, GetDevice)(dxif *self, dxif **r) { D8Font *f = dx_impl<D8Font>(self); if (!f) return D3DERR8_INVALIDCALL; *r = f->dev; dx_keep(*r); return DX_OK; }
DXM8(D3DXFont, GetLogFont)(dxif *self, DX8_LOGFONT *lf) { D8Font *f = dx_impl<D8Font>(self); if (!f) return D3DERR8_INVALIDCALL; *lf = f->lf; return DX_OK; }
DXM8(D3DXFont, Begin)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXFont, End)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXFont, OnLostDevice)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXFont, OnResetDevice)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXFont, DrawTextW)(dxif *self, vb_wchar *text, vb_i32 n, DX8_RECT *rc, vb_i32 fmt, vb_i32 color)
{
    D8Font *f = dx_impl<D8Font>(self);
    if (!f) return 0;
    QString s = dx_str(text);
    if (n >= 0) s = s.left(n);
    return d8_text(f, s, rc, fmt, color);
}
DXM8(D3DXFont, DrawTextA)(dxif *self, vb_u8 *text, vb_i32 n, DX8_RECT *rc, vb_i32 fmt, vb_i32 color)
{
    D8Font *f = dx_impl<D8Font>(self);
    if (!f) return 0;
    QString s = QString::fromLatin1((const char *)text, n >= 0 ? n : -1);
    return d8_text(f, s, rc, fmt, color);
}

/* ---------------------------------------------------------------- buffers */
static dxif *d8_xbuf(size_t n) { D8XBuf *b = new D8XBuf; b->mem.assign(n, 0); return dx8_new("D3DXBuffer", b); }
DXM8(ID3DX8, CreateBuffer)(dxif *self, vb_i32 n, dxif **r) { (void)self; if (n < 0) return D3DERR8_INVALIDCALL; *r = d8_xbuf((size_t)n); return *r ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(D3DXBuffer, GetBufferPointer)(dxif *self) { D8XBuf *b = dx_impl<D8XBuf>(self); return b && !b->mem.empty() ? vb_varptr(b->mem.data(), (vb_i32)b->mem.size()) : 0; }
DXM8(D3DXBuffer, GetBufferSize)(dxif *self) { D8XBuf *b = dx_impl<D8XBuf>(self); return b ? (vb_i32)b->mem.size() : 0; }
DXM8(ID3DX8, BufferGetData)(dxif *self, dxif *buf, vb_i32 i, vb_i32 ts, vb_i32 tc, void *data)
{
    (void)self;
    D8XBuf *b = dx_impl<D8XBuf>(buf);
    size_t off = (size_t)i * ts, n = (size_t)ts * tc;
    if (!b || !data || i < 0 || ts < 0 || tc < 0 || off + n > b->mem.size()) return D3DERR8_INVALIDCALL;
    memcpy(data, b->mem.data() + off, n);
    return DX_OK;
}
DXM8(ID3DX8, BufferSetData)(dxif *self, dxif *buf, vb_i32 i, vb_i32 ts, vb_i32 tc, void *data)
{
    (void)self;
    D8XBuf *b = dx_impl<D8XBuf>(buf);
    size_t off = (size_t)i * ts, n = (size_t)ts * tc;
    if (!b || !data || i < 0 || ts < 0 || tc < 0 || off + n > b->mem.size()) return D3DERR8_INVALIDCALL;
    memcpy(b->mem.data() + off, data, n);
    return DX_OK;
}
DXM8(ID3DX8, BufferGetMaterial)(dxif *self, dxif *buf, vb_i32 i, DX8_D3DMATERIAL8 *m)
{
    (void)self;
    D8XBuf *b = dx_impl<D8XBuf>(buf);
    if (!b || i < 0 || i >= (vb_i32)b->mats.size()) return D3DERR8_INVALIDCALL;
    *m = b->mats[(size_t)i];
    return DX_OK;
}
DXM8(ID3DX8, BufferGetTextureName)(dxif *self, dxif *buf, vb_i32 i, vb_wchar **r)
{
    (void)self;
    D8XBuf *b = dx_impl<D8XBuf>(buf);
    if (!b || i < 0 || i >= (vb_i32)b->mats.size()) return D3DERR8_INVALIDCALL;
    *r = dx_bstr(i < b->texnames.size() ? b->texnames[i] : QString());
    return DX_OK;
}

/* ---------------------------------------------------------------- meshes */
static dxif *d8_mesh(dxif *dev, vb_i32 nf, vb_i32 nv, vb_i32 options, vb_i32 fvf)
{
    int vs = im_fvf_size(fvf);
    if (!vs || nf <= 0 || nv <= 0) return nullptr;
    D8Mesh *m = new D8Mesh;
    m->dev = dev; dx_keep(dev);
    m->fvf = fvf; m->options = options; m->nfaces = nf; m->nverts = nv;
    bool i32 = (options & 1) != 0;               /* D3DXMESH_32BIT */
    m->vb = d8_buffer(dev, nv * vs, 0, fvf, 1, false);
    m->ib = d8_buffer(dev, nf * 3 * (i32 ? 4 : 2), 0, i32 ? 102 : 101, 1, true);
    m->attr.assign((size_t)nf, 0);
    return dx8_new("D3DXMesh", m);
}
DXM8(ID3DX8, CreateMeshFVF)(dxif *self, vb_i32 nf, vb_i32 nv, vb_i32 options, vb_i32 fvf, dxif *dev, dxif **r)
{ (void)self; *r = d8_mesh(dev, nf, nv, options, fvf); return *r ? DX_OK : D3DERR8_INVALIDCALL; }
/* a mesh of positions and normals (the shapes of D3DX: XYZ | NORMAL) from triangles */
struct D8Geo { std::vector<float> v; std::vector<int> i; std::vector<int> a; vb_i32 fvf = 0x12; int stride = 6; };
static dxif *d8_mesh_of(dxif *dev, const D8Geo &g, dxif **adj)
{
    int nv = (int)(g.v.size() / (size_t)g.stride), nf = (int)(g.i.size() / 3);
    dxif *r = d8_mesh(dev, nf, nv, 0, g.fvf);
    D8Mesh *m = dx_impl<D8Mesh>(r);
    if (!m) return nullptr;
    D8Buf *vb = dx_impl<D8Buf>(m->vb), *ib = dx_impl<D8Buf>(m->ib);
    memcpy(vb->mem.data(), g.v.data(), std::min(vb->mem.size(), g.v.size() * 4));
    for (size_t k = 0; k < g.i.size(); k++) { vb_u16 x = (vb_u16)g.i[k]; memcpy(ib->mem.data() + k * 2, &x, 2); }
    for (int f = 0; f < nf; f++) m->attr[(size_t)f] = f < (int)g.a.size() ? g.a[(size_t)f] : 0;
    if (adj) { *adj = d8_xbuf((size_t)nf * 12); if (D8XBuf *b = dx_impl<D8XBuf>(*adj)) memset(b->mem.data(), 0xFF, b->mem.size()); }
    return r;
}
static void d8_geo_v(D8Geo &g, float x, float y, float z, float nx, float ny, float nz)
{
    g.v.insert(g.v.end(), { x, y, z, nx, ny, nz });
}
DXM8(ID3DX8, CreateBox)(dxif *self, dxif *dev, float w, float h, float dpt, dxif **adj, dxif **r)
{
    (void)self;
    D8Geo g;
    static const float nrm[6][3] = { { -1, 0, 0 }, { 0, 1, 0 }, { 1, 0, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    float hx = w / 2, hy = h / 2, hz = dpt / 2;
    for (int f = 0; f < 6; f++) {
        float n[3] = { nrm[f][0], nrm[f][1], nrm[f][2] };
        /* two axes across the face */
        float u[3] = { n[1] != 0 ? 1.0f : 0.0f, 0, n[1] != 0 ? 0.0f : 0.0f }, v[3];
        if (n[0] != 0) { u[0] = 0; u[1] = 0; u[2] = n[0]; }
        else if (n[1] != 0) { u[0] = 1; u[1] = 0; u[2] = 0; }
        else { u[0] = -n[2]; u[1] = 0; u[2] = 0; }
        d8_cross(v, n, u);
        int base = (int)(g.v.size() / 6);
        for (int k = 0; k < 4; k++) {
            float su = (k == 0 || k == 3) ? -1.0f : 1.0f, sv = (k < 2) ? -1.0f : 1.0f;
            float px = n[0] + su * u[0] + sv * v[0], py = n[1] + su * u[1] + sv * v[1], pz = n[2] + su * u[2] + sv * v[2];
            d8_geo_v(g, px * hx, py * hy, pz * hz, n[0], n[1], n[2]);
        }
        g.i.insert(g.i.end(), { base, base + 2, base + 1, base, base + 3, base + 2 });
    }
    /* (the winding: clockwise seen from outside, as D3DX) */
    for (size_t k = 0; k < g.i.size(); k += 3) {
        float *a = &g.v[(size_t)g.i[k] * 6], *b = &g.v[(size_t)g.i[k + 1] * 6], *c = &g.v[(size_t)g.i[k + 2] * 6];
        float e1[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, e2[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] }, cr[3];
        d8_cross(cr, e1, e2);
        if (d8_dot3(cr, a + 3) > 0) std::swap(g.i[k + 1], g.i[k + 2]);
    }
    *r = d8_mesh_of(dev, g, adj);
    return *r ? DX_OK : D3DERR8_INVALIDCALL;
}
static void d8_wind_out(D8Geo &g)               /* every triangle clockwise seen along its normal */
{
    for (size_t k = 0; k + 2 < g.i.size(); k += 3) {
        float *a = &g.v[(size_t)g.i[k] * 6], *b = &g.v[(size_t)g.i[k + 1] * 6], *c = &g.v[(size_t)g.i[k + 2] * 6];
        float e1[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, e2[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] }, cr[3];
        d8_cross(cr, e1, e2);
        float nn[3] = { a[3] + b[3] + c[3], a[4] + b[4] + c[4], a[5] + b[5] + c[5] };
        if (d8_dot3(cr, nn) > 0) std::swap(g.i[k + 1], g.i[k + 2]);
    }
}
DXM8(ID3DX8, CreateSphere)(dxif *self, dxif *dev, float rad, vb_i32 slices, vb_i32 stacks, dxif **adj, dxif **r)
{
    (void)self;
    if (slices < 2 || stacks < 2) return D3DERR8_INVALIDCALL;
    D8Geo g;
    for (int i = 0; i <= stacks; i++) {
        float ph = (float)M_PI * i / stacks;
        for (int j = 0; j <= slices; j++) {
            float th = 2 * (float)M_PI * j / slices;
            float x = std::sin(ph) * std::cos(th), y = std::sin(ph) * std::sin(th), z = std::cos(ph);
            d8_geo_v(g, x * rad, y * rad, z * rad, x, y, z);
        }
    }
    for (int i = 0; i < stacks; i++)
        for (int j = 0; j < slices; j++) {
            int a = i * (slices + 1) + j, b = a + slices + 1;
            if (i > 0) g.i.insert(g.i.end(), { a, b, a + 1 });
            if (i < stacks - 1) g.i.insert(g.i.end(), { a + 1, b, b + 1 });
        }
    d8_wind_out(g);
    *r = d8_mesh_of(dev, g, adj);
    return *r ? DX_OK : D3DERR8_INVALIDCALL;
}
DXM8(ID3DX8, CreateCylinder)(dxif *self, dxif *dev, float r1, float r2, float len, vb_i32 slices, vb_i32 stacks, dxif **adj, dxif **r)
{
    (void)self;
    if (slices < 2 || stacks < 1) return D3DERR8_INVALIDCALL;
    D8Geo g;
    float dz = len / stacks, slope = (r1 - r2) / len;
    for (int i = 0; i <= stacks; i++) {
        float z = -len / 2 + i * dz, rad = r1 + (r2 - r1) * i / stacks;
        for (int j = 0; j <= slices; j++) {
            float th = 2 * (float)M_PI * j / slices, c = std::cos(th), s = std::sin(th);
            float n[3] = { c, s, slope }; d8_norm3(n, n);
            d8_geo_v(g, rad * c, rad * s, z, n[0], n[1], n[2]);
        }
    }
    for (int i = 0; i < stacks; i++)
        for (int j = 0; j < slices; j++) {
            int a = i * (slices + 1) + j, b = a + slices + 1;
            g.i.insert(g.i.end(), { a, b, a + 1, a + 1, b, b + 1 });
        }
    for (int e = 0; e < 2; e++) {                /* the two ends */
        float z = e ? len / 2 : -len / 2, rad = e ? r2 : r1, nz = e ? 1.0f : -1.0f;
        int c0 = (int)(g.v.size() / 6);
        d8_geo_v(g, 0, 0, z, 0, 0, nz);
        for (int j = 0; j <= slices; j++) { float th = 2 * (float)M_PI * j / slices; d8_geo_v(g, rad * std::cos(th), rad * std::sin(th), z, 0, 0, nz); }
        for (int j = 0; j < slices; j++) g.i.insert(g.i.end(), { c0, c0 + 1 + j, c0 + 2 + j });
    }
    d8_wind_out(g);
    *r = d8_mesh_of(dev, g, adj);
    return *r ? DX_OK : D3DERR8_INVALIDCALL;
}
DXM8(ID3DX8, CreateTorus)(dxif *self, dxif *dev, float rin, float rout, vb_i32 sides, vb_i32 rings, dxif **adj, dxif **r)
{
    (void)self;
    if (sides < 3 || rings < 3) return D3DERR8_INVALIDCALL;
    D8Geo g;
    for (int i = 0; i <= rings; i++) {
        float th = 2 * (float)M_PI * i / rings, ct = std::cos(th), st = std::sin(th);
        for (int j = 0; j <= sides; j++) {
            float ph = 2 * (float)M_PI * j / sides, cp = std::cos(ph), sp = std::sin(ph);
            d8_geo_v(g, (rout + rin * cp) * ct, (rout + rin * cp) * st, rin * sp, cp * ct, cp * st, sp);
        }
    }
    for (int i = 0; i < rings; i++)
        for (int j = 0; j < sides; j++) {
            int a = i * (sides + 1) + j, b = a + sides + 1;
            g.i.insert(g.i.end(), { a, b, a + 1, a + 1, b, b + 1 });
        }
    d8_wind_out(g);
    *r = d8_mesh_of(dev, g, adj);
    return *r ? DX_OK : D3DERR8_INVALIDCALL;
}
DXM8(ID3DX8, CreatePolygon)(dxif *self, dxif *dev, float len, vb_i32 sides, dxif **adj, dxif **r)
{
    (void)self;
    if (sides < 3) return D3DERR8_INVALIDCALL;
    D8Geo g;
    float rad = len / (2 * std::sin((float)M_PI / sides));
    d8_geo_v(g, 0, 0, 0, 0, 0, 1);
    for (int j = 0; j < sides; j++) { float th = 2 * (float)M_PI * j / sides; d8_geo_v(g, rad * std::cos(th), rad * std::sin(th), 0, 0, 0, 1); }
    for (int j = 0; j < sides; j++) g.i.insert(g.i.end(), { 0, 1 + j, 1 + (j + 1) % sides });
    d8_wind_out(g);
    *r = d8_mesh_of(dev, g, adj);
    return *r ? DX_OK : D3DERR8_INVALIDCALL;
}

/* a .x file: its meshes (with the transformations of their frames) into one mesh; the materials into a buffer
   (D3DXLoadMeshFromX). The vertices: one for each position with its normal and its texture coordinates. */
struct D8XLoad {
    std::vector<float> v; int stride = 0; vb_i32 fvf = 0x12;
    bool norms = false, tex = false;
    std::vector<int> idx, attr;
    std::vector<DX8_D3DMATERIAL8> mats; QStringList texnames;
    std::map<QString, const XObj *> named;
};
static void d8x_scan(D8XLoad &L, const std::vector<XObj> &l, bool *norms, bool *tex)
{
    for (const XObj &o : l) {
        if (!o.name.isEmpty()) L.named[o.name] = &o;
        if (!o.type.compare("MeshNormals", Qt::CaseInsensitive)) *norms = true;
        if (!o.type.compare("MeshTextureCoords", Qt::CaseInsensitive)) *tex = true;
        d8x_scan(L, o.kids, norms, tex);
    }
}
static int d8x_material(D8XLoad &L, const XObj &o)
{
    DX8_D3DMATERIAL8 m{};
    auto at = [&](size_t i) { return i < o.num.size() ? (float)o.num[i] : 0.0f; };
    m.diffuse = DX8_D3DCOLORVALUE{ at(0), at(1), at(2), at(3) };
    m.ambient = m.diffuse;
    m.power = at(4);
    m.specular = DX8_D3DCOLORVALUE{ at(5), at(6), at(7), 1 };
    m.emissive = DX8_D3DCOLORVALUE{ at(8), at(9), at(10), 1 };
    QString tex;
    for (const XObj &k : o.kids)
        if (!k.type.compare("TextureFilename", Qt::CaseInsensitive) && !k.str.isEmpty()) tex = k.str[0];
    L.mats.push_back(m);
    L.texnames << tex;
    return (int)L.mats.size() - 1;
}
static void d8x_mesh(D8XLoad &L, const XObj &o, const RM4 &xf)
{
    const std::vector<double> &n = o.num;
    size_t k = 0;
    auto nx = [&]() { return k < n.size() ? n[k++] : 0.0; };
    int nv = (int)nx();
    std::vector<RV> pos((size_t)std::max(0, nv));
    for (int i = 0; i < nv; i++) { float x = (float)nx(), y = (float)nx(), z = (float)nx(); pos[(size_t)i] = rm_xf(xf, rv(x, y, z)); }
    int nf = (int)nx();
    std::vector<std::vector<int>> faces((size_t)std::max(0, nf));
    for (int i = 0; i < nf; i++) { int c = (int)nx(); for (int j = 0; j < c; j++) faces[(size_t)i].push_back((int)nx()); }
    std::vector<RV> nrm; std::vector<std::vector<int>> fn;
    std::vector<float> tu((size_t)std::max(0, nv), 0), tv((size_t)std::max(0, nv), 0);
    std::vector<int> fmat((size_t)std::max(0, nf), 0);
    int mbase = (int)L.mats.size();
    bool hasmat = false;
    for (const XObj &c : o.kids) {
        const std::vector<double> &m = c.num;
        size_t q = 0;
        auto mx = [&]() { return q < m.size() ? m[q++] : 0.0; };
        if (!c.type.compare("MeshNormals", Qt::CaseInsensitive)) {
            int nn = (int)mx();
            for (int i = 0; i < nn; i++) { float x = (float)mx(), y = (float)mx(), z = (float)mx(); nrm.push_back(rnorm(rm_xfv(xf, rv(x, y, z)))); }
            int nfn = (int)mx();
            for (int i = 0; i < nfn; i++) { int cnt = (int)mx(); std::vector<int> f; for (int j = 0; j < cnt; j++) f.push_back((int)mx()); fn.push_back(f); }
        } else if (!c.type.compare("MeshTextureCoords", Qt::CaseInsensitive)) {
            int nt = (int)mx();
            for (int i = 0; i < nt && i < nv; i++) { tu[(size_t)i] = (float)mx(); tv[(size_t)i] = (float)mx(); }
        } else if (!c.type.compare("MeshMaterialList", Qt::CaseInsensitive)) {
            hasmat = true;
            int nm = (int)mx(), nfi = (int)mx();
            std::vector<int> fi;
            for (int i = 0; i < nfi; i++) fi.push_back((int)mx());
            int got = 0;
            for (auto &od : c.order) {
                const XObj *mo = nullptr;
                if (od.first == 'k') mo = &c.kids[(size_t)od.second];
                else { auto it = L.named.find(c.refs[od.second]); if (it != L.named.end()) mo = it->second; }
                if (mo && !mo->type.compare("Material", Qt::CaseInsensitive)) { d8x_material(L, *mo); got++; }
            }
            (void)nm;
            for (int i = 0; i < nf; i++) {
                int mi = i < (int)fi.size() ? fi[(size_t)i] : (fi.empty() ? 0 : fi.back());
                fmat[(size_t)i] = mbase + std::max(0, std::min(mi, std::max(0, got - 1)));
            }
        }
    }
    if (!hasmat) {                               /* a mesh without materials: a white one (D3DX gives one) */
        DX8_D3DMATERIAL8 m{}; m.diffuse = DX8_D3DCOLORVALUE{ 1, 1, 1, 1 }; m.ambient = m.diffuse;
        L.mats.push_back(m); L.texnames << QString();
        for (int &x : fmat) x = mbase;
    }
    /* the vertices: each corner (position, normal) once */
    std::map<std::pair<int, int>, int> made;
    for (int i = 0; i < nf; i++) {
        const std::vector<int> &f = faces[(size_t)i];
        std::vector<int> corner;
        for (size_t j = 0; j < f.size(); j++) {
            int vi = f[j] >= 0 && f[j] < nv ? f[j] : 0;
            int ni = i < (int)fn.size() && j < fn[(size_t)i].size() ? fn[(size_t)i][j] : -1;
            auto key = std::make_pair(vi, ni);
            auto it = made.find(key);
            if (it == made.end()) {
                int id = (int)(L.v.size() / (size_t)L.stride);
                RV p = pos[(size_t)vi], nn = ni >= 0 && ni < (int)nrm.size() ? nrm[(size_t)ni] : rv(0, 0, 0);
                L.v.insert(L.v.end(), { p.x, p.y, p.z });
                if (L.norms) L.v.insert(L.v.end(), { nn.x, nn.y, nn.z });
                if (L.tex) L.v.insert(L.v.end(), { tu[(size_t)vi], tv[(size_t)vi] });
                it = made.emplace(key, id).first;
            }
            corner.push_back(it->second);
        }
        for (size_t j = 1; j + 1 < corner.size(); j++) {   /* (a polygon: a fan of triangles) */
            L.idx.insert(L.idx.end(), { corner[0], corner[j], corner[j + 1] });
            L.attr.push_back(fmat[(size_t)i]);
        }
    }
}
static void d8x_frame(D8XLoad &L, const std::vector<XObj> &l, const RM4 &parent, int depth)
{
    for (const XObj &o : l) {
        if (!o.type.compare("Mesh", Qt::CaseInsensitive)) d8x_mesh(L, o, parent);
        else if (!o.type.compare("Frame", Qt::CaseInsensitive) && depth < 64) {
            RM4 m = rm_mul(x_matrix(o), parent);
            d8x_frame(L, o.kids, m, depth + 1);
        }
    }
}
/* the vertices, faces and materials gathered into a mesh and a buffer of materials */
static DXHR d8x_finish(D8XLoad &L, vb_i32 options, dxif *dev, dxif **adj, dxif **mats, vb_i32 *nmat, dxif **r)
{
    int nv = (int)(L.v.size() / (size_t)L.stride), nf = (int)(L.idx.size() / 3);
    if (nv <= 0 || nf <= 0) return D3DXERR8_INVALIDDATA;
    bool i32 = nv > 65535;
    dxif *mr = d8_mesh(dev, nf, nv, (options & ~1) | (i32 ? 1 : 0), L.fvf);
    D8Mesh *m = dx_impl<D8Mesh>(mr);
    if (!m) return D3DERR8_INVALIDCALL;
    D8Buf *vb = dx_impl<D8Buf>(m->vb), *ib = dx_impl<D8Buf>(m->ib);
    memcpy(vb->mem.data(), L.v.data(), std::min(vb->mem.size(), L.v.size() * 4));
    for (size_t k = 0; k < L.idx.size(); k++) {
        if (i32) { vb_i32 x = L.idx[k]; memcpy(ib->mem.data() + k * 4, &x, 4); }
        else { vb_u16 x = (vb_u16)L.idx[k]; memcpy(ib->mem.data() + k * 2, &x, 2); }
    }
    for (int f = 0; f < nf; f++) m->attr[(size_t)f] = L.attr[(size_t)f];
    if (adj) { *adj = d8_xbuf((size_t)nf * 12); if (D8XBuf *b = dx_impl<D8XBuf>(*adj)) memset(b->mem.data(), 0xFF, b->mem.size()); }
    if (mats) {
        *mats = d8_xbuf(L.mats.size() * sizeof(DX8_D3DXMATERIAL));
        if (D8XBuf *b = dx_impl<D8XBuf>(*mats)) { b->mats = L.mats; b->texnames = L.texnames; }
    }
    if (nmat) *nmat = (vb_i32)L.mats.size();
    *r = mr;
    return DX_OK;
}
DXM8(ID3DX8, LoadMeshFromX)(dxif *self, vb_wchar *file, vb_i32 options, dxif *dev, dxif **adj, dxif **mats, vb_i32 *nmat, dxif **r)
{
    (void)self;
    *r = nullptr;
    QString p = rm_find(dx_str(file));
    XFile xf = p.isEmpty() ? XFile() : x_read(p);
    if (!xf.ok) return D3DXERR8_INVALIDDATA;
    D8XLoad L;
    bool norms = false, tex = false;
    d8x_scan(L, xf.top, &norms, &tex);
    L.norms = norms; L.tex = tex;
    L.stride = 3 + (norms ? 3 : 0) + (tex ? 2 : 0);
    L.fvf = 0x2 | (norms ? 0x10 : 0) | (tex ? 0x100 : 0);
    d8x_frame(L, xf.top, rm_id(), 0);
    return d8x_finish(L, options, dev, adj, mats, nmat, r);
}
DXM8(ID3DX8, ComputeNormals)(dxif *self, dxif *mesh)
{
    (void)self;
    D8Mesh *m = dx_impl<D8Mesh>(mesh);
    if (!m || !(m->fvf & 0x10)) return D3DERR8_INVALIDCALL;
    D8Buf *vb = dx_impl<D8Buf>(m->vb), *ib = dx_impl<D8Buf>(m->ib);
    int vs = im_fvf_size(m->fvf), isz = ib->fmt == 102 ? 4 : 2, no = 12;   /* (the normal after the position) */
    std::vector<RV> acc((size_t)m->nverts, rv(0, 0, 0));
    auto P = [&](int i) { float *f = (float *)(vb->mem.data() + (size_t)i * vs); return rv(f[0], f[1], f[2]); };
    auto I = [&](int k) { vb_i32 v = 0; if (isz == 2) { vb_u16 s; memcpy(&s, ib->mem.data() + (size_t)k * 2, 2); v = s; } else memcpy(&v, ib->mem.data() + (size_t)k * 4, 4); return v; };
    for (int f = 0; f < m->nfaces; f++) {
        int a = I(f * 3), b = I(f * 3 + 1), c = I(f * 3 + 2);
        if (a >= m->nverts || b >= m->nverts || c >= m->nverts) continue;
        RV pa = P(a), pb = P(b), pc = P(c);
        float e1[3] = { pb.x - pa.x, pb.y - pa.y, pb.z - pa.z }, e2[3] = { pc.x - pa.x, pc.y - pa.y, pc.z - pa.z }, n[3];
        d8_cross(n, e1, e2);
        for (int x : { a, b, c }) { acc[(size_t)x].x += n[0]; acc[(size_t)x].y += n[1]; acc[(size_t)x].z += n[2]; }
    }
    for (int i = 0; i < m->nverts; i++) {
        RV n = rnorm(acc[(size_t)i]);
        float *f = (float *)(vb->mem.data() + (size_t)i * vs + no);
        f[0] = n.x; f[1] = n.y; f[2] = n.z;
    }
    return DX_OK;
}
/* the mesh's faces of an attribute, drawn with the device (its vertex format for the call) */
static DXHR d8_draw_subset(D8Mesh *m, vb_i32 at)
{
    D8Dev *d = dx_impl<D8Dev>(m->dev);
    D8Buf *vb = dx_impl<D8Buf>(m->vb), *ib = dx_impl<D8Buf>(m->ib);
    if (!d || !vb || !ib) return D3DERR8_INVALIDCALL;
    int isz = ib->fmt == 102 ? 4 : 2;
    std::vector<int> idx;
    for (int f = 0; f < m->nfaces; f++) {
        if (m->attr[(size_t)f] != at) continue;
        for (int k = 0; k < 3; k++) {
            vb_i32 v = 0;
            size_t o = (size_t)(f * 3 + k) * isz;
            if (o + isz > ib->mem.size()) continue;
            if (isz == 2) { vb_u16 s; memcpy(&s, ib->mem.data() + o, 2); v = s; } else memcpy(&v, ib->mem.data() + o, 4);
            idx.push_back(v);
        }
    }
    if (idx.empty()) return DX_OK;
    vb_i32 keep = d->vshader;
    d->vshader = m->fvf;
    DXHR hr = d8_draw(d, 4, vb->mem.data(), im_fvf_size(m->fvf), m->nverts, &idx);
    d->vshader = keep;
    return hr;
}
static DXHR d8_clone(dxif *self, vb_i32 opt, vb_i32 fvf, dxif *dev, dxif **r)
{
    D8Mesh *m = dx_impl<D8Mesh>(self);
    if (!m) return D3DERR8_INVALIDCALL;
    dxif *c = d8_mesh(dev ? dev : m->dev, m->nfaces, m->nverts, opt, fvf);
    D8Mesh *n = dx_impl<D8Mesh>(c);
    if (!n) return D3DERR8_INVALIDCALL;
    D8Buf *a = dx_impl<D8Buf>(m->vb), *b = dx_impl<D8Buf>(n->vb);
    int vs0 = im_fvf_size(m->fvf), vs1 = im_fvf_size(fvf);
    for (int i = 0; i < m->nverts; i++) {        /* the position, then the normal when both have one; the rest 0 */
        const float *s = (const float *)(a->mem.data() + (size_t)i * vs0);
        float *t = (float *)(b->mem.data() + (size_t)i * vs1);
        memcpy(t, s, 12);
        if ((fvf & 0x10) && (m->fvf & 0x10)) memcpy(t + 3, s + 3, 12);
        int tc0 = vs0 / 4 - 2, tc1 = vs1 / 4 - 2;
        if ((fvf & 0xF00) && (m->fvf & 0xF00) && tc0 >= 3 && tc1 >= 3) memcpy(t + tc1, s + tc0, 8);
    }
    D8Buf *ia = dx_impl<D8Buf>(m->ib), *ibn = dx_impl<D8Buf>(n->ib);
    if (ia->fmt == ibn->fmt) memcpy(ibn->mem.data(), ia->mem.data(), std::min(ia->mem.size(), ibn->mem.size()));
    else for (int k = 0; k < m->nfaces * 3; k++) {
        vb_i32 v = 0;
        if (ia->fmt == 102) memcpy(&v, ia->mem.data() + (size_t)k * 4, 4); else { vb_u16 s; memcpy(&s, ia->mem.data() + (size_t)k * 2, 2); v = s; }
        if (ibn->fmt == 102) memcpy(ibn->mem.data() + (size_t)k * 4, &v, 4); else { vb_u16 s = (vb_u16)v; memcpy(ibn->mem.data() + (size_t)k * 2, &s, 2); }
    }
    n->attr = m->attr;
    *r = c;
    return DX_OK;
}
DXM8(D3DXMesh, DrawSubset)(dxif *self, vb_i32 a) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? d8_draw_subset(m, a) : D3DERR8_INVALIDCALL; }
DXM8(D3DXMesh, GetNumFaces)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->nfaces : 0; }
DXM8(D3DXMesh, GetNumVertices)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->nverts : 0; }
DXM8(D3DXMesh, GetFVF)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->fvf : 0; }
DXM8(D3DXMesh, GetOptions)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->options : 0; }
DXM8(D3DXMesh, GetDevice)(dxif *self, dxif **r) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; *r = m->dev; dx_keep(*r); return DX_OK; }
DXM8(D3DXMesh, GetVertexBuffer)(dxif *self, dxif **r) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; *r = m->vb; dx_keep(*r); return DX_OK; }
DXM8(D3DXMesh, GetIndexBuffer)(dxif *self, dxif **r) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; *r = m->ib; dx_keep(*r); return DX_OK; }
DXM8(D3DXMesh, LockVertexBuffer)(dxif *self, vb_i32 f, vb_i32 *p) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; return dx8m_Direct3DVertexBuffer8_Lock(m->vb, 0, 0, p, f); }
DXM8(D3DXMesh, UnlockVertexBuffer)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXMesh, LockIndexBuffer)(dxif *self, vb_i32 f, vb_i32 *p) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; return dx8m_Direct3DVertexBuffer8_Lock(m->ib, 0, 0, p, f); }
DXM8(D3DXMesh, UnlockIndexBuffer)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXMesh, CloneMeshFVF)(dxif *self, vb_i32 opt, vb_i32 fvf, dxif *dev, dxif **r) { return d8_clone(self, opt, fvf, dev, r); }
DXM8(D3DXBaseMesh, DrawSubset)(dxif *self, vb_i32 a) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? d8_draw_subset(m, a) : D3DERR8_INVALIDCALL; }
DXM8(D3DXBaseMesh, GetNumFaces)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->nfaces : 0; }
DXM8(D3DXBaseMesh, GetNumVertices)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->nverts : 0; }
DXM8(D3DXBaseMesh, GetFVF)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->fvf : 0; }
DXM8(D3DXBaseMesh, GetOptions)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->options : 0; }
DXM8(D3DXBaseMesh, GetDevice)(dxif *self, dxif **r) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; *r = m->dev; dx_keep(*r); return DX_OK; }
DXM8(D3DXBaseMesh, GetVertexBuffer)(dxif *self, dxif **r) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; *r = m->vb; dx_keep(*r); return DX_OK; }
DXM8(D3DXBaseMesh, GetIndexBuffer)(dxif *self, dxif **r) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; *r = m->ib; dx_keep(*r); return DX_OK; }
DXM8(D3DXBaseMesh, LockVertexBuffer)(dxif *self, vb_i32 f, vb_i32 *p) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; return dx8m_Direct3DVertexBuffer8_Lock(m->vb, 0, 0, p, f); }
DXM8(D3DXBaseMesh, UnlockVertexBuffer)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXBaseMesh, LockIndexBuffer)(dxif *self, vb_i32 f, vb_i32 *p) { D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL; return dx8m_Direct3DVertexBuffer8_Lock(m->ib, 0, 0, p, f); }
DXM8(D3DXBaseMesh, UnlockIndexBuffer)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXBaseMesh, CloneMeshFVF)(dxif *self, vb_i32 opt, vb_i32 fvf, dxif *dev, dxif **r) { return d8_clone(self, opt, fvf, dev, r); }
DXM8(D3DXMesh, LockAttributeBuffer)(dxif *self, vb_i32 f, vb_i32 *p)
{
    (void)f;
    D8Mesh *m = dx_impl<D8Mesh>(self);
    if (!m) return D3DERR8_INVALIDCALL;
    *p = vb_varptr(m->attr.data(), (vb_i32)(m->attr.size() * 4));
    return DX_OK;
}
DXM8(D3DXMesh, UnlockAttributeBuffer)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXMesh, GenerateAdjacency)(dxif *self, float eps, void *adj)
{
    (void)eps;
    D8Mesh *m = dx_impl<D8Mesh>(self);
    if (!m || !adj) return D3DERR8_INVALIDCALL;
    memset(adj, 0xFF, (size_t)m->nfaces * 12);
    return DX_OK;
}
DXM8(D3DXMesh, OptimizeInplace)(dxif *self, vb_i32 f, void *a, void *b, void *fr, dxif **vr) { (void)self; (void)f; (void)a; (void)b; (void)fr; if (vr) *vr = nullptr; return DX_OK; }
DXM8(D3DXMesh, Optimize)(dxif *self, vb_i32 f, void *a, void *b, void *fr, dxif **vr, dxif **r)
{
    (void)a; (void)b; (void)fr;
    if (vr) *vr = nullptr;
    D8Mesh *m = dx_impl<D8Mesh>(self);
    return m ? d8_clone(self, f, m->fvf, m->dev, r) : D3DERR8_INVALIDCALL;
}
DXM8(D3DXMesh, GetAttributeTable)(dxif *self, void *tab, vb_i32 *n)
{
    D8Mesh *m = dx_impl<D8Mesh>(self);
    if (!m) return D3DERR8_INVALIDCALL;
    std::map<vb_i32, std::pair<int, int>> r;     /* attribute -> first face, count */
    for (int f = 0; f < m->nfaces; f++) { auto it = r.find(m->attr[(size_t)f]); if (it == r.end()) r[m->attr[(size_t)f]] = { f, 1 }; else it->second.second++; }
    if (tab) {
        vb_i32 *o = (vb_i32 *)tab;
        for (auto &e : r) { o[0] = e.first; o[1] = e.second.first; o[2] = e.second.second; o[3] = 0; o[4] = m->nverts; o += 5; }
    }
    if (n) *n = (vb_i32)r.size();
    return DX_OK;
}
DXM8(ID3DX8, ComputeBoundingSphereFromMesh)(dxif *self, dxif *mesh, DX8_D3DVECTOR *c, float *rad)
{
    (void)self;
    D8Mesh *m = dx_impl<D8Mesh>(mesh);
    if (!m) return D3DERR8_INVALIDCALL;
    D8Buf *vb = dx_impl<D8Buf>(m->vb);
    int vs = im_fvf_size(m->fvf);
    double sx = 0, sy = 0, sz = 0;
    for (int i = 0; i < m->nverts; i++) { const float *f = (const float *)(vb->mem.data() + (size_t)i * vs); sx += f[0]; sy += f[1]; sz += f[2]; }
    float cx = (float)(sx / m->nverts), cy = (float)(sy / m->nverts), cz = (float)(sz / m->nverts), r = 0;
    for (int i = 0; i < m->nverts; i++) {
        const float *f = (const float *)(vb->mem.data() + (size_t)i * vs);
        r = std::max(r, std::sqrt((f[0] - cx) * (f[0] - cx) + (f[1] - cy) * (f[1] - cy) + (f[2] - cz) * (f[2] - cz)));
    }
    *c = DX8_D3DVECTOR{ cx, cy, cz }; *rad = r;
    return DX_OK;
}
DXM8(ID3DX8, ComputeBoundingBoxFromMesh)(dxif *self, dxif *mesh, DX8_D3DVECTOR *lo, DX8_D3DVECTOR *hi)
{
    (void)self;
    D8Mesh *m = dx_impl<D8Mesh>(mesh);
    if (!m || m->nverts <= 0) return D3DERR8_INVALIDCALL;
    D8Buf *vb = dx_impl<D8Buf>(m->vb);
    int vs = im_fvf_size(m->fvf);
    float a[3] = { 1e30f, 1e30f, 1e30f }, b[3] = { -1e30f, -1e30f, -1e30f };
    for (int i = 0; i < m->nverts; i++) {
        const float *f = (const float *)(vb->mem.data() + (size_t)i * vs);
        for (int k = 0; k < 3; k++) { a[k] = std::min(a[k], f[k]); b[k] = std::max(b[k], f[k]); }
    }
    *lo = DX8_D3DVECTOR{ a[0], a[1], a[2] }; *hi = DX8_D3DVECTOR{ b[0], b[1], b[2] };
    return DX_OK;
}
DXM8(ID3DX8, GetFVFVertexSize)(dxif *self, vb_i32 fvf, vb_i32 *n) { (void)self; *n = im_fvf_size(fvf); return DX_OK; }
DXM8(ID3DX8, GetErrorString)(dxif *self, vb_i32 hr, vb_wchar **r)
{
    (void)self;
    *r = dx_bstr(QString("Error 0x%1").arg((vb_u32)hr, 8, 16, QChar('0')).toUpper());
    return DX_OK;
}
DXM8(ID3DX8, SphereBoundProbe)(dxif *self, DX8_D3DVECTOR *c, float rad, DX8_D3DVECTOR *p, DX8_D3DVECTOR *dir, vb_i16 *hit)
{
    (void)self;
    float o[3] = { p->x - c->x, p->y - c->y, p->z - c->z }, d[3] = { dir->x, dir->y, dir->z };
    float a = d8_dot3(d, d), b = 2 * d8_dot3(o, d), cc = d8_dot3(o, o) - rad * rad;
    *hit = (b * b - 4 * a * cc >= 0) ? -1 : 0;
    return DX_OK;
}

/* ---------------------------------------------------------------- sprites */
DXM8(ID3DX8, CreateSprite)(dxif *self, dxif *dev, dxif **r)
{
    (void)self;
    D8Sprite *s = new D8Sprite;
    s->dev = dev; dx_keep(dev);
    *r = dx8_new("D3DXSprite", s);
    return *r ? DX_OK : DXE_OUTOFMEMORY;
}
DXM8(D3DXSprite, GetDevice)(dxif *self, dxif **r) { D8Sprite *s = dx_impl<D8Sprite>(self); if (!s) return D3DERR8_INVALIDCALL; *r = s->dev; dx_keep(*r); return DX_OK; }
DXM8(D3DXSprite, Begin)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXSprite, End)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXSprite, OnLostDevice)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXSprite, OnResetDevice)(dxif *self) { (void)self; return DX_OK; }
/* Draw: the texture (a part of it), scaled, rotated about a centre, moved; modulated by the colour; with its alpha */
static DXHR d8_sprite(D8Sprite *s, dxif *tex, const DX8_RECT *src, float sx, float sy, float cx, float cy, float rot, float tx, float ty, vb_i32 color)
{
    D8Dev *d = dx_impl<D8Dev>(s->dev);
    D8Tex *t = dx_impl<D8Tex>(tex);
    if (!d || !t || t->lv.empty()) return D3DERR8_INVALIDCALL;
    DxSurf *ts = dx_impl<DxSurf>(d8_inner(t->lv[0]));
    if (!ts) return D3DERR8_INVALIDCALL;
    QRect sr(0, 0, ts->w, ts->h);
    if (src && src->right > src->left && src->bottom > src->top) sr = QRect(src->left, src->top, src->right - src->left, src->bottom - src->top);
    float w = (float)sr.width(), h = (float)sr.height();
    float u0 = (float)sr.left() / ts->w, v0 = (float)sr.top() / ts->h, u1 = (float)(sr.left() + sr.width()) / ts->w, v1 = (float)(sr.top() + sr.height()) / ts->h;
    struct TLV { float x, y, z, rhw; vb_u32 c, s; float u, v; } q[4];
    float cs = std::cos(rot), sn = std::sin(rot);
    float px[4] = { 0, w, 0, w }, py[4] = { 0, 0, h, h }, uu[4] = { u0, u1, u0, u1 }, vv[4] = { v0, v0, v1, v1 };
    for (int i = 0; i < 4; i++) {
        float x = px[i] * sx - cx, y = py[i] * sy - cy;
        q[i] = TLV{ x * cs - y * sn + cx + tx - 0.5f, x * sn + y * cs + cy + ty - 0.5f, 0, 1, (vb_u32)color, 0, uu[i], vv[i] };
    }
    /* the states of a sprite for the call: alpha blending, the texture modulated, no z, no lighting */
    vb_i32 keep_rs[256]; memcpy(keep_rs, d->im.rs, sizeof keep_rs);
    vb_i32 keep_tss[8][32]; memcpy(keep_tss, d->im.tss, sizeof keep_tss);
    dxif *keep_tex = d->tex[0]; d->tex[0] = tex; dx_keep(tex);
    vb_i32 keep_vs = d->vshader;
    d->im.rs[27] = 1; d->im.rs[19] = 5; d->im.rs[20] = 6; d->im.rs[7] = 0; d->im.rs[137] = 0; d->im.rs[22] = 1;
    d->im.tss[0][1] = 4; d->im.tss[0][2] = 2; d->im.tss[0][3] = 0; d->im.tss[0][4] = 4; d->im.tss[0][5] = 2; d->im.tss[0][6] = 0;
    d->vshader = 0x104 | 0x40 | 0x80;            /* XYZRHW | DIFFUSE | SPECULAR | TEX1 */
    DXHR hr = d8_draw(d, 5, (const vb_u8 *)q, sizeof(TLV), 4, nullptr);
    d->vshader = keep_vs;
    memcpy(d->im.rs, keep_rs, sizeof keep_rs); memcpy(d->im.tss, keep_tss, sizeof keep_tss);
    dx_drop(&d->tex[0]); d->tex[0] = keep_tex;
    return hr;
}
DXM8(D3DXSprite, Draw)(dxif *self, dxif *tex, void *src, DX8_D3DVECTOR2 *sc, DX8_D3DVECTOR2 *rc, float rot, DX8_D3DVECTOR2 *tr, vb_i32 color)
{
    D8Sprite *s = dx_impl<D8Sprite>(self);
    if (!s) return D3DERR8_INVALIDCALL;
    return d8_sprite(s, tex, (const DX8_RECT *)src, sc ? sc->x : 1, sc ? sc->y : 1, rc ? rc->x : 0, rc ? rc->y : 0, rot, tr ? tr->x : 0, tr ? tr->y : 0, color);
}
DXM8(D3DXSprite, DrawTransform)(dxif *self, dxif *tex, void *src, DX8_D3DMATRIX *m, vb_i32 color)
{
    D8Sprite *s = dx_impl<D8Sprite>(self);
    if (!s || !m) return D3DERR8_INVALIDCALL;
    /* (scale, rotation and translation of the matrix: m11 m12 / m21 m22 / m41 m42) */
    float sx = std::sqrt(m->m11 * m->m11 + m->m12 * m->m12), sy = std::sqrt(m->m21 * m->m21 + m->m22 * m->m22);
    float rot = std::atan2(m->m12, m->m11);
    return d8_sprite(s, tex, (const DX8_RECT *)src, sx, sy, 0, 0, rot, m->m41, m->m42, color);
}

/* ---------------------------------------------------------------- render to a surface */
struct D8RTS : DxImpl {
    dxif *dev = nullptr, *zs = nullptr, *keep_rt = nullptr, *keep_zs = nullptr;
    vb_i32 w = 0, h = 0, fmt = 22, depth = 0, zfmt = 80; DX_D3DVIEWPORT7 keep_vp{};
    ~D8RTS() override { dx_drop(&dev); dx_drop(&zs); dx_drop(&keep_rt); dx_drop(&keep_zs); }
};
DXM8(ID3DX8, CreateRenderToSurface)(dxif *self, dxif *dev, vb_i32 w, vb_i32 h, vb_i32 fmt, vb_i32 depth, vb_i32 zfmt, dxif **r)
{
    (void)self;
    if (!dx_impl<D8Dev>(dev) || w <= 0 || h <= 0) return D3DERR8_INVALIDCALL;
    D8RTS *t = new D8RTS;
    t->dev = dev; dx_keep(dev);
    t->w = w; t->h = h; t->fmt = fmt; t->depth = depth; t->zfmt = zfmt;
    if (depth) t->zs = d8_surface(dev, w, h, zfmt ? zfmt : 80, 2, 0);
    *r = dx8_new("D3DXRenderToSurface", t);
    return *r ? DX_OK : DXE_OUTOFMEMORY;
}
DXM8(D3DXRenderToSurface, GetDevice)(dxif *self, dxif **r) { D8RTS *t = dx_impl<D8RTS>(self); if (!t) return D3DERR8_INVALIDCALL; *r = t->dev; dx_keep(*r); return DX_OK; }
DXM8(D3DXRenderToSurface, GetDesc)(dxif *self, DX8_D3DXRTS_DESC *o)
{
    D8RTS *t = dx_impl<D8RTS>(self);
    if (!t) return D3DERR8_INVALIDCALL;
    vb_i32 *p = (vb_i32 *)o;                     /* Width, Height, Format, DepthStencil, DepthStencilFormat */
    p[0] = t->w; p[1] = t->h; p[2] = t->fmt; p[3] = t->depth; p[4] = t->zfmt;
    return DX_OK;
}
DXM8(D3DXRenderToSurface, BeginScene)(dxif *self, dxif *surf, DX8_D3DVIEWPORT8 *vp)
{
    D8RTS *t = dx_impl<D8RTS>(self);
    D8Dev *d = t ? dx_impl<D8Dev>(t->dev) : nullptr;
    if (!d || !surf) return D3DERR8_INVALIDCALL;
    dx_drop(&t->keep_rt); t->keep_rt = d->rt; dx_keep(t->keep_rt);
    dx_drop(&t->keep_zs); t->keep_zs = d->zs; dx_keep(t->keep_zs);
    t->keep_vp = d->im.vp;
    dx8m_Direct3DDevice8_SetRenderTarget(t->dev, surf, t->zs, 0);
    if (vp) dx8m_Direct3DDevice8_SetViewport(t->dev, vp);
    d->im.scene = true;
    return DX_OK;
}
DXM8(D3DXRenderToSurface, EndScene)(dxif *self)
{
    D8RTS *t = dx_impl<D8RTS>(self);
    D8Dev *d = t ? dx_impl<D8Dev>(t->dev) : nullptr;
    if (!d) return D3DERR8_INVALIDCALL;
    d->im.scene = false;
    if (t->keep_rt) dx8m_Direct3DDevice8_SetRenderTarget(t->dev, t->keep_rt, t->keep_zs, 0);
    d->im.vp = t->keep_vp;
    dx_drop(&t->keep_rt); dx_drop(&t->keep_zs);
    return DX_OK;
}
DXM8(D3DXRenderToSurface, OnLostDevice)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXRenderToSurface, OnResetDevice)(dxif *self) { (void)self; return DX_OK; }

/* ---------------------------------------------------------------- D3DXAssembleShader (dx8_shader.inc) */
static DXHR d8_asm_to(const QString &src, vb_wchar **errlog, dxif **consts, dxif **ret)
{
    *ret = nullptr;
    std::vector<vb_u32> tok, cs;
    QString err;
    bool checked = false;
    if (!d8_assemble(src, &tok, &err, &cs, &checked)) {
        if (errlog) { if (*errlog) vb_com_bstr_free(*errlog); *errlog = dx_bstr(err); }
        if (checked && consts && src.trimmed().startsWith("vs", Qt::CaseInsensitive)) {
            dx_drop(consts);                     /* (dx8vb: an empty Constants when a vertex shader fails its check, rd34) */
            *consts = d8_xbuf(0);
        }
        return D3DXERR8_INVALIDDATA;             /* (dx8vb: 88760B59, rd34) */
    }
    *ret = d8_xbuf(tok.size() * 4);
    if (!*ret) return DXE_OUTOFMEMORY;
    memcpy(dx_impl<D8XBuf>(*ret)->mem.data(), tok.data(), tok.size() * 4);
    if (consts && src.trimmed().startsWith("vs", Qt::CaseInsensitive)) {   /* the def of a vertex shader: D3DVSD_CONST
                                                   for its declaration (none: an empty buffer, rd34) */
        dx_drop(consts);
        *consts = d8_xbuf(cs.size() * 4);
        if (*consts) memcpy(dx_impl<D8XBuf>(*consts)->mem.data(), cs.data(), cs.size() * 4);
    }
    return DX_OK;
}
DXM8(ID3DX8, AssembleShader)(dxif *self, vb_wchar *src, vb_i32 flags, dxif **consts, vb_wchar **errlog, dxif **ret)
{
    (void)self; (void)flags;
    return d8_asm_to(dx_str(src), errlog, consts, ret);
}
DXM8(ID3DX8, AssembleShaderFromFile)(dxif *self, vb_wchar *file, vb_i32 flags, vb_wchar **errlog, dxif **consts, dxif **ret)
{
    (void)self; (void)flags;
    *ret = nullptr;
    QFile f(dx_path(file));
    if (!f.open(QIODevice::ReadOnly)) return D3DXERR8_INVALIDDATA;
    return d8_asm_to(QString::fromLatin1(f.readAll()), errlog, consts, ret);
}
