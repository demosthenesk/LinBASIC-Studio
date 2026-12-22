/* winapi_ext.inc - more of gdi32 / user32 / comctl32 / shell32 for the Declares on Linux (Phase 20.17; part of
 * winapi_gui.inc): DIB sections whose bits are the program's memory, the pixel formats of DIBs (1, 4, 8 bits with a
 * color table, 16 bits 555 / bit fields, 24, 32), GetObject of every object and its W form, GetObjectType, icons
 * (CreateIconIndirect, GetIconInfo, DrawIconEx ...), image lists (ImageList_*), SHGetFileInfo, the W forms of the
 * procedures with strings, and the subclassing of the windows of forms and controls (SetWindowLong GWL_WNDPROC,
 * SetWindowSubclass of comctl32: the procedure of the program gets the messages of Windows).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifdef _WIN32                                   /* (Windows: the real DLLs; most of this is Linux's table) */
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include <unordered_map>
#include <QFileIconProvider>
#include <QMimeDatabase>
#include <QContextMenuEvent>
#include <QWheelEvent>

/* ---------------------------------------------------------------- the pixel formats of DIBs
 * BITMAPINFOHEADER: 0 biSize, 4 biWidth, 8 biHeight (> 0: the last row first), 12 biPlanes, 14 biBitCount,
 * 16 biCompression (0 BI_RGB, 3 BI_BITFIELDS), 20 biSizeImage, 32 biClrUsed; then the color table (RGBQUAD: B G R 0)
 * or, for BI_BITFIELDS, the three masks of red, green, blue */
struct DibFmt {
    int w = 0, h = 0, bpp = 0, stride = 0;
    bool bottomup = false;
    vb_u32 comp = 0, mask[3] = { 0, 0, 0 };
    int shift[3] = { 0, 0, 0 }, bits[3] = { 0, 0, 0 };
    std::vector<QRgb> pal;
    std::unordered_map<QRgb, int> palix;            /* the index of a color of the table (the first one) */
};
static void dibfmt_masks(DibFmt &f)
{
    for (int c = 0; c < 3; c++) {
        vb_u32 m = f.mask[c]; int s = 0, n = 0;
        if (m) { while (!(m & 1)) { m >>= 1; s++; } while (m & 1) { m >>= 1; n++; } }
        f.shift[c] = s; f.bits[c] = n;
    }
}
static bool dibfmt_parse(const unsigned char *bi, DibFmt &f)
{
    vb_i32 size, w, h, used; vb_u16 bpp; vb_u32 comp;
    memcpy(&size, bi, 4); memcpy(&w, bi + 4, 4); memcpy(&h, bi + 8, 4); memcpy(&bpp, bi + 14, 2);
    memcpy(&comp, bi + 16, 4); memcpy(&used, bi + 32, 4);
    if (w <= 0 || h == 0 || w > 32767 || std::abs(h) > 32767) return false;
    if (bpp != 1 && bpp != 4 && bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32) return false;
    if (comp != 0 && comp != 3) return false;   /* (RLE and JPEG / PNG DIBs: no) */
    if (size < 40) size = 40;
    f.w = w; f.h = std::abs(h); f.bpp = bpp; f.bottomup = h > 0; f.comp = comp;
    f.stride = ((w * bpp + 31) / 32) * 4;
    f.pal.clear(); f.palix.clear();
    if (bpp <= 8) {
        int n = used > 0 && used <= (1 << bpp) ? used : 1 << bpp;
        for (int i = 0; i < n; i++) {
            const unsigned char *q = bi + size + 4 * i;
            QRgb c = qRgb(q[2], q[1], q[0]);
            f.pal.push_back(c);
            f.palix.emplace(c & 0xFFFFFF, i);
        }
        while ((int)f.pal.size() < (1 << bpp)) f.pal.push_back(qRgb(0, 0, 0));
    } else if (comp == 3) {
        memcpy(f.mask, bi + (size == 40 ? 40 : 40), 12);
    } else if (bpp == 16) {
        f.mask[0] = 0x7C00; f.mask[1] = 0x03E0; f.mask[2] = 0x001F;
    } else {
        f.mask[0] = 0xFF0000; f.mask[1] = 0xFF00; f.mask[2] = 0xFF;
    }
    dibfmt_masks(f);
    return true;
}
static inline int pal_nearest(const DibFmt &f, QRgb c)
{
    auto it = f.palix.find(c & 0xFFFFFF);
    if (it != f.palix.end()) return it->second;
    int best = 0, bd = INT_MAX;
    for (size_t i = 0; i < f.pal.size(); i++) {
        int dr = qRed(c) - qRed(f.pal[i]), dg = qGreen(c) - qGreen(f.pal[i]), db = qBlue(c) - qBlue(f.pal[i]);
        int d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
        if (d < bd) { bd = d; best = (int)i; }
    }
    return best;
}
static inline int chan_get(vb_u32 v, const DibFmt &f, int c)
{
    if (!f.bits[c]) return 0;
    vb_u32 x = (v & f.mask[c]) >> f.shift[c];
    int n = f.bits[c];
    return n >= 8 ? (int)(x >> (n - 8)) : (int)((x * 255 + ((1u << n) - 1) / 2) / ((1u << n) - 1));
}
static inline vb_u32 chan_put(int v8, const DibFmt &f, int c)
{
    int n = f.bits[c];
    if (!n) return 0;
    vb_u32 x = n >= 8 ? ((vb_u32)v8 << (n - 8)) : (vb_u32)(v8 * ((1 << n) - 1) + 127) / 255;
    return (x << f.shift[c]) & f.mask[c];
}
static inline QRgb dib_px(const DibFmt &f, const unsigned char *row, int x)
{
    switch (f.bpp) {
    case 1: return f.pal[(row[x >> 3] >> (7 - (x & 7))) & 1];
    case 4: return f.pal[(row[x >> 1] >> ((x & 1) ? 0 : 4)) & 15];
    case 8: return f.pal[row[x]];
    case 16: { vb_u32 v = (vb_u32)row[2 * x] | ((vb_u32)row[2 * x + 1] << 8); return qRgb(chan_get(v, f, 0), chan_get(v, f, 1), chan_get(v, f, 2)); }
    case 24: return qRgb(row[3 * x + 2], row[3 * x + 1], row[3 * x]);
    default:
        if (f.comp == 3) { vb_u32 v; memcpy(&v, row + 4 * x, 4); return qRgb(chan_get(v, f, 0), chan_get(v, f, 1), chan_get(v, f, 2)); }
        return qRgb(row[4 * x + 2], row[4 * x + 1], row[4 * x]);
    }
}
static inline void dib_setpx(const DibFmt &f, unsigned char *row, int x, QRgb c)
{
    switch (f.bpp) {
    case 1: { int b = pal_nearest(f, c), s = 7 - (x & 7); row[x >> 3] = (unsigned char)((row[x >> 3] & ~(1 << s)) | (b << s)); break; }
    case 4: { int b = pal_nearest(f, c); if (x & 1) row[x >> 1] = (unsigned char)((row[x >> 1] & 0xF0) | b); else row[x >> 1] = (unsigned char)((row[x >> 1] & 0x0F) | (b << 4)); break; }
    case 8: row[x] = (unsigned char)pal_nearest(f, c); break;
    case 16: { vb_u32 v = chan_put(qRed(c), f, 0) | chan_put(qGreen(c), f, 1) | chan_put(qBlue(c), f, 2); row[2 * x] = (unsigned char)v; row[2 * x + 1] = (unsigned char)(v >> 8); break; }
    case 24: row[3 * x] = (unsigned char)qBlue(c); row[3 * x + 1] = (unsigned char)qGreen(c); row[3 * x + 2] = (unsigned char)qRed(c); break;
    default:
        if (f.comp == 3) { vb_u32 v = chan_put(qRed(c), f, 0) | chan_put(qGreen(c), f, 1) | chan_put(qBlue(c), f, 2); memcpy(row + 4 * x, &v, 4); }
        else { row[4 * x] = (unsigned char)qBlue(c); row[4 * x + 1] = (unsigned char)qGreen(c); row[4 * x + 2] = (unsigned char)qRed(c); row[4 * x + 3] = 0; }
    }
}
/* the rows [start, start + lines) of the DIB (counted as they are in memory) to / from the picture */
static void dib_rows(QImage &img, unsigned char *bits, const DibFmt &f, int start, int lines, bool to_bits)
{
    for (int r = start; r < start + lines && r < f.h; r++) {
        int y = f.bottomup ? f.h - 1 - r : r;
        if (r < 0 || y < 0 || y >= img.height()) continue;
        unsigned char *row = bits + (size_t)r * f.stride;
        QRgb *line = (QRgb *)img.scanLine(y);
        int n = std::min(f.w, img.width());
        if (to_bits) for (int x = 0; x < n; x++) dib_setpx(f, row, x, line[x]);
        else for (int x = 0; x < n; x++) line[x] = dib_px(f, row, x) | 0xFF000000u;
    }
}

/* ---------------------------------------------------------------- DIB sections (CreateDIBSection)
 * The bits are memory of the runtime the program reads and writes (its pointer: a number of VarPtr's map, so
 * CopyMemory and the SAFEARRAY over it of cDIB32 work); the bitmap's picture is made from them whenever the
 * runtime draws with the bitmap (memdc_gfx, bitmap_gfx), and what the runtime drew goes back into them (gfx_update):
 * the pixels it changed, with the alpha byte 0 as GDI leaves it - the others keep the program's bytes */
struct DibSec {
    unsigned char *bits = nullptr;
    size_t size = 0;
    DibFmt f;
    vb_i32 ptr = 0;
    std::vector<unsigned char> last;            /* the bits as the picture has them */
    QImage shadow;                              /* the picture as the bits have it */
    std::vector<unsigned char> bi;              /* the BITMAPINFOHEADER it was made with (GetObject: DIBSECTION) */
};
static std::map<Gfx *, DibSec> dibsecs;
static bool dib_syncing;
static void dib_in(Gfx *g)
{
    if (!g || dibsecs.empty() || dib_syncing) return;
    auto it = dibsecs.find(g);
    if (it == dibsecs.end()) return;
    DibSec &d = it->second;
    if (d.last.size() == d.size && !memcmp(d.last.data(), d.bits, d.size)) return;   /* the program wrote nothing */
    dib_rows(g->img, d.bits, d.f, 0, d.f.h, false);
    d.last.assign(d.bits, d.bits + d.size);
    d.shadow = g->img.copy();
}
static void dib_out(Gfx *g)
{
    if (!g || dibsecs.empty() || dib_syncing) return;
    auto it = dibsecs.find(g);
    if (it == dibsecs.end()) return;
    DibSec &d = it->second;
    const DibFmt &f = d.f;
    bool any = false;
    for (int y = 0; y < f.h && y < g->img.height(); y++) {
        const QRgb *now = (const QRgb *)g->img.constScanLine(y), *was = (const QRgb *)d.shadow.constScanLine(y);
        int r = f.bottomup ? f.h - 1 - y : y;
        unsigned char *row = d.bits + (size_t)r * f.stride;
        for (int x = 0; x < f.w && x < g->img.width(); x++)
            if ((now[x] ^ was[x]) & 0xFFFFFF) { dib_setpx(f, row, x, now[x]); any = true; }
    }
    if (!any) return;
    d.shadow = g->img.copy();
    d.last.assign(d.bits, d.bits + d.size);
}
static void dib_forget(Gfx *g)
{
    auto it = dibsecs.find(g);
    if (it == dibsecs.end()) return;
    free(it->second.bits);
    dibsecs.erase(it);
}
/* CreateDIBSection(hdc, pbmi, iUsage, ppvBits, hSection, dwOffset) */
static vb_i64 g_CreateDIBSection(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    const unsigned char *bi = (const unsigned char *)vb_dllarg_ptr(&a[1], 40);
    if (!bi) return 0;
    DibSec d;
    if (!dibfmt_parse(bi, d.f)) { vb_setlasterr(87); return 0; }   /* ERROR_INVALID_PARAMETER */
    vb_i32 bisize; memcpy(&bisize, bi, 4);
    size_t hdr = (size_t)std::max(40, bisize) + (d.f.bpp <= 8 ? 4 * d.f.pal.size() : d.f.comp == 3 ? 12 : 0);
    d.bi.assign(bi, bi + std::min<size_t>(hdr, 40));
    d.size = (size_t)d.f.stride * d.f.h;
    d.bits = (unsigned char *)calloc(1, d.size + 16);
    if (!d.bits) { vb_setlasterr(8); return 0; }
    GdiObj o; o.type = 3; o.bmp = new_bitmap(d.f.w, d.f.h);
    o.bmp->img.fill(Qt::black);
    d.ptr = vb_varptr(d.bits, (vb_i32)d.size);
    d.last.assign(d.bits, d.bits + d.size);
    d.shadow = o.bmp->img.copy();
    vb_i32 ptr = d.ptr;
    dibsecs[o.bmp] = std::move(d);
    if (vb_i32 *pp = (vb_i32 *)vb_dllarg_ptr(&a[3], 4)) *pp = ptr;
    return gdi_new(o);
}
static DibSec *dibsec_of_dc(vb_i32 dc)
{
    auto it = dcs.find(dc);
    if (it == dcs.end() || !it->second.memory) return nullptr;
    GdiObj *b = gdi_of(it->second.bitmap);
    if (!b || !b->bmp) return nullptr;
    auto d = dibsecs.find(b->bmp);
    return d == dibsecs.end() ? nullptr : &d->second;
}
/* SetDIBColorTable / GetDIBColorTable(hdc, iStart, cEntries, prgbq): the colors of the DIB section of a memory DC */
static vb_i64 g_SetDIBColorTable(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    DibSec *d = dibsec_of_dc((vb_i32)A(&a[0]));
    int st = (int)A(&a[1]), n = (int)A(&a[2]);
    const unsigned char *q = (const unsigned char *)vb_dllarg_ptr(&a[3], 4 * std::max(1, n));
    if (!d || !q || d->f.bpp > 8 || st < 0 || n <= 0) return 0;
    int k = 0;
    for (; k < n && st + k < (int)d->f.pal.size(); k++) d->f.pal[st + k] = qRgb(q[4 * k + 2], q[4 * k + 1], q[4 * k]);
    d->f.palix.clear();
    for (int i = (int)d->f.pal.size() - 1; i >= 0; i--) d->f.palix[d->f.pal[i] & 0xFFFFFF] = i;
    d->last.clear();                            /* the picture again from the bits, with the new colors */
    return k;
}
static vb_i64 g_GetDIBColorTable(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    DibSec *d = dibsec_of_dc((vb_i32)A(&a[0]));
    int st = (int)A(&a[1]), n = (int)A(&a[2]);
    unsigned char *q = (unsigned char *)vb_dllarg_ptr(&a[3], 4 * std::max(1, n));
    if (!d || !q || d->f.bpp > 8 || st < 0 || n <= 0) return 0;
    int k = 0;
    for (; k < n && st + k < (int)d->f.pal.size(); k++) {
        QRgb c = d->f.pal[st + k];
        q[4 * k] = (unsigned char)qBlue(c); q[4 * k + 1] = (unsigned char)qGreen(c); q[4 * k + 2] = (unsigned char)qRed(c); q[4 * k + 3] = 0;
    }
    return k;
}

/* ---------------------------------------------------------------- GetObject, GetObjectType */
static void put_logfont(unsigned char *p, vb_i32 n, const QFont &f, bool wide)
{
    vb_i32 size = wide ? 92 : 60;
    unsigned char lf[92]; memset(lf, 0, sizeof lf);
    vb_i32 h = f.pixelSize() > 0 ? -f.pixelSize() : -(vb_i32)std::lround(f.pointSizeF() * 96.0 / 72.0);
    vb_i32 wt = f.bold() ? 700 : 400;
    memcpy(lf, &h, 4); memcpy(lf + 16, &wt, 4);
    lf[20] = f.italic(); lf[21] = f.underline(); lf[22] = f.strikeOut(); lf[23] = 0; /* ANSI_CHARSET */
    lf[26] = 0; lf[27] = 0;
    QString face = f.family().left(31);
    if (wide) for (int i = 0; i < face.size(); i++) { vb_u16 c = face[i].unicode(); memcpy(lf + 28 + 2 * i, &c, 2); }
    else {
        vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(face), &an);
        memcpy(lf + 28, t, (size_t)std::min(an, 31)); vb_release(mk);
    }
    memcpy(p, lf, (size_t)std::min(n, size));
}
static vb_i64 getobject_any(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 3) return 0;
    vb_i32 h = (vb_i32)A(&a[0]), n = (vb_i32)A(&a[1]);
    GdiObj *o = gdi_of(h);
    if (!o && pic_handles.count(h)) o = gdi_of(bitmap_of_pic(h));
    if (!o) return 0;
    bool none = a[2].kind == VBD_INT && !a[2].i;   /* lpvObject 0: the size it needs */
    unsigned char *p = none ? nullptr : (unsigned char *)vb_dllarg_ptr(&a[2], n > 0 ? n : 4);
    switch (o->type) {
    case 1: {                                   /* LOGPEN: style, POINT width, color */
        if (none) return 16;
        if (!p || n < 16) return 0;
        vb_i32 v[4] = { o->style, o->width, 0, (vb_i32)vbcolor(o->color.rgb()) };
        memcpy(p, v, 16); return 16;
    }
    case 2: {                                   /* LOGBRUSH: style, color, hatch */
        if (none) return 12;
        if (!p || n < 12) return 0;
        vb_i32 v[3] = { o->style == 1 ? 1 : o->style == 2 ? 2 : o->style == 3 ? 3 : 0, (vb_i32)vbcolor(o->color.rgb()), o->width };
        memcpy(p, v, 12); return 12;
    }
    case 5:
        if (none) return wide ? 92 : 60;
        if (!p) return 0;
        put_logfont(p, n, o->font, wide);
        return std::min(n, wide ? 92 : 60);
    case 3: {
        if (!o->bmp) return 0;
        auto ds = dibsecs.find(o->bmp);
        bool dib = ds != dibsecs.end();
        if (none) return 24;                    /* (Windows: 24 for a DIB section too) */
        if (!p || n < 24) return 0;
        memset(p, 0, (size_t)(n >= 84 && dib ? 84 : 24));
        vb_i32 w = o->bmp->img.width(), ht = o->bmp->img.height(), wb = w * 4, bmbits = 0;
        vb_u16 planes = 1, bits = 32;
        if (dib) { const DibFmt &f = ds->second.f; w = f.w; ht = f.h; wb = f.stride; bits = (vb_u16)f.bpp; bmbits = ds->second.ptr; }
        memcpy(p + 4, &w, 4); memcpy(p + 8, &ht, 4); memcpy(p + 12, &wb, 4); memcpy(p + 16, &planes, 2);
        memcpy(p + 18, &bits, 2); memcpy(p + 20, &bmbits, 4);
        if (!dib || n < 84) return 24;
        memcpy(p + 24, ds->second.bi.data(), std::min<size_t>(40, ds->second.bi.size()));
        { vb_i32 hh = ds->second.f.h; memcpy(p + 32, &hh, 4); }   /* biHeight: positive, as Windows gives it */
        vb_i32 sz = (vb_i32)ds->second.size; memcpy(p + 44, &sz, 4);
        if (ds->second.f.comp == 3 || ds->second.f.bpp == 16 || ds->second.f.bpp == 32) memcpy(p + 64, ds->second.f.mask, 12);
        return 84;
    }
    case 4:
        return 0;
    case 6: {                                   /* an icon: no GetObject on Windows either */
        return 0;
    }
    }
    return 0;
}
static vb_i64 g_GetObjectA2(vb_i32 argc, vb_dllarg *a) { return getobject_any(argc, a, false); }
static vb_i64 g_GetObjectW(vb_i32 argc, vb_dllarg *a) { return getobject_any(argc, a, true); }
/* GetObjectType: OBJ_PEN 1, OBJ_BRUSH 2, OBJ_DC 3, OBJ_FONT 6, OBJ_BITMAP 7, OBJ_REGION 8, OBJ_MEMDC 10 */
static vb_i64 g_GetObjectType(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 h = argc ? (vb_i32)A(&a[0]) : 0;
    if (GdiObj *o = gdi_of(h)) switch (o->type) { case 1: return 1; case 2: return 2; case 3: return 7; case 4: return 8; case 5: return 6; }
    if (pic_handles.count(h)) return 7;
    auto it = dcs.find(h);
    if (it != dcs.end() && it->second.memory) return 10;
    if (h == DESKTOP || widget_of_hwnd(h)) return 3;
    vb_setlasterr(6);                           /* ERROR_INVALID_HANDLE */
    return 0;
}

/* ---------------------------------------------------------------- icons
 * An icon is a handle of the runtime (GdiObj type 6) with its picture and transparency. The Handle of a Picture
 * of an icon (LoadPicture of a .ico) is one too */
static vb_i32 icon_new(const QImage &img, bool cursor = false, QPoint hot = QPoint(), const QImage &xr = QImage())
{
    if (img.isNull()) return 0;
    GdiObj o; o.type = 6; o.icon = img.convertToFormat(QImage::Format_ARGB32); o.cursor = cursor; o.hot = hot;
    o.pattern = xr;                             /* (an icon: the colors XORed with the screen where its mask is white) */
    return gdi_new(o);
}
static const QImage *icon_image(vb_i32 h)
{
    if (GdiObj *o = gdi_of(h)) {
        if (o->type == 6) return &o->icon;
        if (o->type == 3 && o->bmp) { dib_in(o->bmp); return &o->bmp->img; }
        return nullptr;
    }
    auto it = pic_handles.find(h);
    return it != pic_handles.end() && it->second ? &it->second->img : nullptr;
}
/* the picture of a bitmap with its alpha: a DIB section of 32 bits keeps it in its bits (when any is not 0) */
static QImage bitmap_argb(vb_i32 hbm, bool *has_alpha)
{
    *has_alpha = false;
    Gfx *g = bitmap_gfx(hbm);
    if (!g) return QImage();
    QImage img = g->img.convertToFormat(QImage::Format_ARGB32);
    auto ds = dibsecs.find(g);
    if (ds != dibsecs.end() && ds->second.f.bpp == 32 && ds->second.f.comp == 0) {
        const DibFmt &f = ds->second.f;
        for (int r = 0; r < f.h && !*has_alpha; r++) {
            const unsigned char *row = ds->second.bits + (size_t)r * f.stride;
            for (int x = 0; x < f.w; x++) if (row[4 * x + 3]) { *has_alpha = true; break; }
        }
        if (*has_alpha)
            for (int r = 0; r < f.h; r++) {
                const unsigned char *row = ds->second.bits + (size_t)r * f.stride;
                QRgb *line = (QRgb *)img.scanLine(f.bottomup ? f.h - 1 - r : r);
                for (int x = 0; x < f.w && x < img.width(); x++) {
                    int al = row[4 * x + 3];
                    /* (premultiplied in the DIB, as AlphaBlend and the icons of Windows have it) */
                    int rr = row[4 * x + 2], gg = row[4 * x + 1], bb = row[4 * x];
                    if (al > 0 && al < 255) { rr = std::min(255, rr * 255 / al); gg = std::min(255, gg * 255 / al); bb = std::min(255, bb * 255 / al); }
                    line[x] = qRgba(rr, gg, bb, al);
                }
            }
    }
    return img;
}
/* a mask bitmap: its white pixels make those of img transparent */
static void apply_mask(QImage &img, vb_i32 hmask, int ox = 0, int oy = 0)
{
    Gfx *m = hmask ? bitmap_gfx(hmask) : nullptr;
    if (!m) return;
    for (int y = 0; y < img.height(); y++) {
        if (y + oy >= m->img.height()) break;
        QRgb *line = (QRgb *)img.scanLine(y);
        const QRgb *ml = (const QRgb *)m->img.constScanLine(y + oy);
        for (int x = 0; x < img.width() && x + ox < m->img.width(); x++)
            if (qGray(ml[x + ox]) >= 128) line[x] = 0;
    }
}
/* CreateIconFromResourceEx(presbits, dwResSize, fIcon, dwVer, cx, cy, flags) / CreateIconFromResource: the image of an
   icon resource (a PNG, or a DIB with its AND mask after it - what an .ico file has after its directory): Qt reads it
   as an .ico of one image (fafalone's ucShellBrowse: the icons of its buttons, PBEncodedIconTohIcon) */
static vb_i64 u_CreateIconFromResourceEx(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 n = (vb_i32)A(&a[1]);
    const unsigned char *p = n > 8 ? (const unsigned char *)vb_dllarg_ptr(&a[0], n) : nullptr;
    if (!p) return 0;
    QImage img;
    if (!memcmp(p, "\x89PNG", 4)) img = QImage::fromData(p, n);
    else if (n >= 40) {
        vb_i32 w, h; vb_u16 bc; memcpy(&w, p + 4, 4); memcpy(&h, p + 8, 4); memcpy(&bc, p + 14, 2);
        QByteArray ico(22, 0);
        ico[2] = 1; ico[4] = 1;                 /* ICONDIR: type 1, 1 image */
        ico[6] = (char)(w >= 256 ? 0 : w); ico[7] = (char)(h / 2 >= 256 ? 0 : h / 2);
        ico[10] = 1; ico[12] = (char)bc;
        vb_u32 sz = (vb_u32)n, off = 22; memcpy(ico.data() + 14, &sz, 4); memcpy(ico.data() + 18, &off, 4);
        ico.append((const char *)p, n);
        img = QImage::fromData(ico, "ICO");
    }
    if (img.isNull()) return 0;
    int cx = argc > 4 ? (int)A(&a[4]) : 0, cy = argc > 5 ? (int)A(&a[5]) : 0;
    if (cx > 0 && cy > 0 && img.size() != QSize(cx, cy)) img = img.scaled(cx, cy, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    bool icon = argc > 2 ? A(&a[2]) != 0 : true;
    return icon_new(img.convertToFormat(QImage::Format_ARGB32), !icon);
}
/* CreateIconIndirect(ICONINFO): fIcon, xHotspot, yHotspot, hbmMask, hbmColor */
static vb_i64 u_CreateIconIndirect(vb_i32 argc, vb_dllarg *a)
{
    const unsigned char *ii = argc ? (const unsigned char *)vb_dllarg_ptr(&a[0], 20) : nullptr;
    if (!ii) return 0;
    vb_i32 ficon, hx, hy, hmask, hcolor;
    memcpy(&ficon, ii, 4); memcpy(&hx, ii + 4, 4); memcpy(&hy, ii + 8, 4); memcpy(&hmask, ii + 12, 4); memcpy(&hcolor, ii + 16, 4);
    QImage img, xr;
    if (hcolor) {
        bool al;
        img = bitmap_argb(hcolor, &al);
        Gfx *m = !al && hmask ? bitmap_gfx(hmask) : nullptr;
        if (m) {                                /* white in the mask: transparent, a color there XORs the screen */
            for (int y = 0; y < img.height() && y < m->img.height(); y++) {
                QRgb *line = (QRgb *)img.scanLine(y);
                const QRgb *ml = (const QRgb *)m->img.constScanLine(y);
                for (int x = 0; x < img.width() && x < m->img.width(); x++) {
                    if (qGray(ml[x]) < 128) continue;
                    if (line[x] & 0xFFFFFF) {
                        if (xr.isNull()) { xr = QImage(img.size(), QImage::Format_RGB32); xr.fill(Qt::black); }
                        xr.setPixel(x, y, line[x] | 0xFF000000u);
                    }
                    line[x] = 0;
                }
            }
        }
    } else {                                    /* monochrome: the AND mask over the XOR one (twice as high) */
        Gfx *m = bitmap_gfx(hmask);
        if (!m) return 0;
        int w = m->img.width(), h = m->img.height() / 2;
        img = QImage(w, h, QImage::Format_ARGB32);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                bool andb = qGray(m->img.pixel(x, y)) >= 128, xorb = qGray(m->img.pixel(x, y + h)) >= 128;
                img.setPixel(x, y, andb ? (xorb ? qRgba(0, 0, 0, 128) : 0) : (xorb ? qRgb(255, 255, 255) : qRgb(0, 0, 0)));
            }
    }
    return icon_new(img, !ficon, QPoint(hx, hy), xr);
}
/* GetIconInfo(hIcon, ICONINFO): new bitmaps of its colors and its mask (the program deletes them) */
static vb_i64 u_GetIconInfo(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    const QImage *src = icon_image((vb_i32)A(&a[0]));
    unsigned char *ii = (unsigned char *)vb_dllarg_ptr(&a[1], 20);
    if (!src || !ii) return 0;
    QImage img = src->convertToFormat(QImage::Format_ARGB32);
    GdiObj c; c.type = 3; c.bmp = new_bitmap(img.width(), img.height());
    GdiObj m; m.type = 3; m.bmp = new_bitmap(img.width(), img.height());
    for (int y = 0; y < img.height(); y++)
        for (int x = 0; x < img.width(); x++) {
            QRgb p = img.pixel(x, y);
            c.bmp->img.setPixel(x, y, qAlpha(p) < 128 ? qRgb(0, 0, 0) : (p | 0xFF000000u));
            m.bmp->img.setPixel(x, y, qAlpha(p) < 128 ? qRgb(255, 255, 255) : qRgb(0, 0, 0));
        }
    GdiObj *o = gdi_of((vb_i32)A(&a[0]));
    vb_i32 v[5] = { o && o->cursor ? 0 : 1, o ? o->hot.x() : img.width() / 2, o ? o->hot.y() : img.height() / 2, gdi_new(m), gdi_new(c) };
    memcpy(ii, v, 20);
    return 1;
}
static vb_i64 u_CopyIcon(vb_i32 argc, vb_dllarg *a)
{
    const QImage *src = argc ? icon_image((vb_i32)A(&a[0])) : nullptr;
    return src ? icon_new(*src) : 0;
}
static vb_i64 u_DestroyIcon(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 h = argc ? (vb_i32)A(&a[0]) : 0;
    GdiObj *o = gdi_of(h);
    if (o && o->type == 6) { gdi.erase(h); return 1; }
    return pic_handles.count(h) ? 1 : 0;
}
/* the picture of an icon (or a bitmap) on a DC, with its transparency, at (x, y), w x h (0: its own size) */
static bool draw_on_dc(vb_i32 dc, int x, int y, const QImage &img, int w, int h, const QImage *xr = nullptr)
{
    QPainter p; Gfx *g;
    if (!dc_painter(dc, p, &g)) return false;
    if (w <= 0) w = img.width();
    if (h <= 0) h = img.height();
    p.setRenderHint(QPainter::SmoothPixmapTransform, w != img.width() || h != img.height());
    p.drawImage(QRect(x, y, w, h), img);
    p.end();
    if (xr && !xr->isNull()) {                  /* the XOR part of an icon */
        QImage s = xr->size() == QSize(w, h) ? *xr : xr->scaled(w, h, Qt::IgnoreAspectRatio, Qt::FastTransformation);
        for (int j = 0; j < h; j++) {
            if (y + j < 0 || y + j >= g->img.height()) continue;
            QRgb *dl = (QRgb *)g->img.scanLine(y + j);
            const QRgb *sl = (const QRgb *)s.constScanLine(j);
            for (int i = 0; i < w; i++) if (x + i >= 0 && x + i < g->img.width() && (sl[i] & 0xFFFFFF)) dl[x + i] ^= sl[i] & 0xFFFFFF;
        }
    }
    gfx_update(g);
    return true;
}
static const QImage *icon_xor(vb_i32 h) { GdiObj *o = gdi_of(h); return o && o->type == 6 && !o->pattern.isNull() ? &o->pattern : nullptr; }
/* DrawIconEx(hdc, x, y, hIcon, cx, cy, istepIfAniCur, hbrFlickerFreeDraw, diFlags): DI_MASK 1, DI_IMAGE 2, DI_NORMAL 3,
   DI_DEFAULTSIZE 8 */
static vb_i64 u_DrawIconEx(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    const QImage *img = icon_image((vb_i32)A(&a[3]));
    if (!img) return 0;
    int cx = argc > 4 ? (int)A(&a[4]) : 0, cy = argc > 5 ? (int)A(&a[5]) : 0, fl = argc > 8 ? (int)A(&a[8]) : 3;
    if (fl & 8) { if (!cx) cx = 32; if (!cy) cy = 32; }
    QImage pic = *img;
    if ((fl & 3) == 1) {                        /* the mask alone: black where the icon is, white elsewhere */
        pic = QImage(img->size(), QImage::Format_ARGB32);
        for (int j = 0; j < img->height(); j++) for (int i = 0; i < img->width(); i++)
            pic.setPixel(i, j, qAlpha(img->pixel(i, j)) < 128 ? qRgb(255, 255, 255) : qRgb(0, 0, 0));
    } else if ((fl & 3) == 2) pic = img->convertToFormat(QImage::Format_RGB32);   /* the colors, without the mask */
    vb_i32 br = argc > 7 ? (vb_i32)A(&a[7]) : 0;
    if (GdiObj *b = br ? gdi_of(br) : nullptr) {   /* hbrFlickerFreeDraw: drawn on that brush first */
        QImage back(cx > 0 ? cx : pic.width(), cy > 0 ? cy : pic.height(), QImage::Format_ARGB32);
        back.fill(b->color);
        QPainter q(&back); q.drawImage(back.rect(), pic); q.end();
        pic = back;
    }
    return draw_on_dc((vb_i32)A(&a[0]), (int)A(&a[1]), (int)A(&a[2]), pic, cx, cy, (fl & 3) == 3 ? icon_xor((vb_i32)A(&a[3])) : nullptr) ? 1 : 0;
}
/* DrawStateA(hdc, hbr, lpOutputFunc, lData, wData, x, y, cx, cy, fuFlags): an icon (DST_ICON 3), a bitmap (DST_BITMAP 4)
   or a text (DST_TEXT 1, DST_PREFIXTEXT 2) drawn as it is (DSS_NORMAL), dithered (DSS_UNION 0x10), embossed (DSS_DISABLED
   0x20) or in the colour of hbr (DSS_MONO 0x80) - the disabled images of vbAccelerator's ImageList */
#ifdef _WIN32
static QImage win_icon_image(vb_i32 h);         /* (realdc.inc) */
#endif
static vb_i64 u_DrawStateA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 10) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]), hbr = (vb_i32)A(&a[1]);
    int x = (int)A(&a[5]), y = (int)A(&a[6]), cx = (int)A(&a[7]), cy = (int)A(&a[8]);
    vb_u32 fl = (vb_u32)A(&a[9]);
    int type = fl & 0xF;
    QImage pic;
    if (type == 3 || type == 4) {
        vb_i32 h = (vb_i32)A(&a[3]);
        if (const QImage *img = icon_image(h)) pic = img->convertToFormat(QImage::Format_ARGB32);
#ifdef _WIN32
        else pic = win_icon_image(h);
#endif
        if (type == 4 && !pic.isNull()) pic = pic.convertToFormat(QImage::Format_RGB32).convertToFormat(QImage::Format_ARGB32);
    } else if (type == 1 || type == 2) {
        QString t = a[3].kind == VBD_INT ? QString() : astr(&a[3]);
        int n = (int)A(&a[4]);
        if (n > 0) t = t.left(n);
        int ul = -1;
        if (type == 2) {                         /* "&x": x underlined, "&&": "&" */
            QString o;
            for (int i = 0; i < t.size(); i++) {
                if (t[i] == '&' && i + 1 < t.size()) { i++; if (t[i] != '&' && ul < 0) ul = o.size(); }
                o += t[i];
            }
            t = o;
        }
        QFont f = dc_font(dc);
        QFontMetrics fm(f);
        int w = std::max(1, fm.horizontalAdvance(t)), h = std::max(1, fm.height());
        pic = QImage(w, h, QImage::Format_ARGB32);
        pic.fill(Qt::transparent);
        QPainter p(&pic);
        p.setFont(f);
        p.setPen(Qt::black);
        p.drawText(0, fm.ascent(), t);
        if (ul >= 0 && ul < t.size()) {
            int ux = fm.horizontalAdvance(t.left(ul)), uw = fm.horizontalAdvance(t.mid(ul, 1));
            p.drawLine(ux, fm.ascent() + fm.underlinePos(), ux + uw - 1, fm.ascent() + fm.underlinePos());
        }
        p.end();
        if (fl & 0x30 || fl & 0x80) {} else {    /* a normal text: in the text colour of the DC */
            QColor tc = dc_state(dc).text;
            for (int j = 0; j < pic.height(); j++) {
                QRgb *l = (QRgb *)pic.scanLine(j);
                for (int i = 0; i < pic.width(); i++) if (qAlpha(l[i])) l[i] = qRgba(tc.red(), tc.green(), tc.blue(), qAlpha(l[i]));
            }
        }
    } else return 0;                            /* (DST_COMPLEX: the callback of the program, not drawn) */
    if (pic.isNull()) return 0;
    if (cx <= 0) cx = pic.width();
    if (cy <= 0) cy = pic.height();
    if (pic.size() != QSize(cx, cy) && type != 1 && type != 2) pic = pic.scaled(cx, cy, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    int w = pic.width(), h = pic.height();
    /* the shape: what is not transparent and (for DSS_DISABLED / DSS_MONO) not white, as Windows makes it monochrome */
    auto shape = [&](QColor c, bool skip_white) {
        QImage m(w, h, QImage::Format_ARGB32);
        m.fill(Qt::transparent);
        for (int j = 0; j < h; j++) {
            const QRgb *l = (const QRgb *)pic.constScanLine(j);
            QRgb *o = (QRgb *)m.scanLine(j);
            for (int i = 0; i < w; i++) {
                if (qAlpha(l[i]) < 128) continue;
                if (skip_white && qGray(l[i]) >= 0xC0) continue;   /* (the light colours drop out, as Windows' DSS_DISABLED of an icon) */
                o[i] = c.rgb();
            }
        }
        return m;
    };
    QImage out;
    if (fl & 0x20) {                            /* DSS_DISABLED: the highlight one pixel down-right, the shadow over it */
        out = QImage(w + 1, h + 1, QImage::Format_ARGB32);
        out.fill(Qt::transparent);
        QPainter p(&out);
        p.drawImage(1, 1, shape(qcolor(sys_color(20)), true));
        p.drawImage(0, 0, shape(qcolor(sys_color(16)), true));
        p.end();
    } else if (fl & 0x80) {                     /* DSS_MONO: the shape in the brush's colour */
        GdiObj *b = hbr ? gdi_of(hbr) : nullptr;
        out = shape(b ? b->color : QColor(Qt::black), true);
    } else out = pic;
    if (fl & 0x10)                              /* DSS_UNION: every other pixel */
        for (int j = 0; j < out.height(); j++) {
            QRgb *l = (QRgb *)out.scanLine(j);
            for (int i = 0; i < out.width(); i++) if ((i + j) & 1) l[i] = 0;
        }
    if (fl & 0x8000) x -= out.width();          /* DSS_RIGHT (a text right-aligned at x) */
    return draw_on_dc(dc, x, y, out, 0, 0) ? 1 : 0;
}
static vb_i64 u_DrawIcon(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    const QImage *img = icon_image((vb_i32)A(&a[3]));
    return img && draw_on_dc((vb_i32)A(&a[0]), (int)A(&a[1]), (int)A(&a[2]), *img, 0, 0, icon_xor((vb_i32)A(&a[3]))) ? 1 : 0;
}

/* ---------------------------------------------------------------- image lists (comctl32)
 * ILC_MASK 1, ILC_COLOR32 0x20; ILD_NORMAL 0, ILD_TRANSPARENT 1, ILD_BLEND25 2, ILD_BLEND50 4, ILD_MASK 0x10,
 * ILD_IMAGE 0x20, the overlay in bits 8-11; CLR_NONE 0xFFFFFFFF, CLR_DEFAULT 0xFF000000 */
struct ImgList {
    int cx = 16, cy = 16; vb_u32 flags = 0;
    std::vector<QImage> imgs;                   /* ARGB32: the transparent pixels are those of the mask */
    vb_u32 bk = 0xFFFFFFFFu;
    int overlay[16] = { 0 };                    /* overlay n (1-15): the index of its image + 1 */
};
static std::map<vb_i32, ImgList> imls;
static vb_i32 iml_next = 0x00500010;
static ImgList *iml_of(vb_i32 h) { auto it = imls.find(h); return it == imls.end() ? nullptr : &it->second; }
static vb_i32 iml_new(const ImgList &l) { vb_i32 h = iml_next; iml_next += 4; imls[h] = l; return h; }
static vb_i64 c_ImageList_Create(vb_i32 argc, vb_dllarg *a)
{
    ImgList l;
    l.cx = argc > 0 ? std::max(1, (int)A(&a[0])) : 16; l.cy = argc > 1 ? std::max(1, (int)A(&a[1])) : 16;
    l.flags = argc > 2 ? (vb_u32)A(&a[2]) : 0;
    return iml_new(l);
}
static vb_i64 c_ImageList_Destroy(vb_i32 argc, vb_dllarg *a) { return argc && imls.erase((vb_i32)A(&a[0])) ? 1 : 0; }
static vb_i64 c_ImageList_Duplicate(vb_i32 argc, vb_dllarg *a) { ImgList *l = argc ? iml_of((vb_i32)A(&a[0])) : nullptr; return l ? iml_new(*l) : 0; }
/* the images of a bitmap, cx wide each; transparent where the mask is white (hmask) or the color is crMask */
static std::vector<QImage> iml_split(ImgList &l, vb_i32 hbm, vb_i32 hmask, bool usekey, vb_u32 key)
{
    std::vector<QImage> out;
    bool al;
    QImage all = bitmap_argb(hbm, &al);
    if (all.isNull()) return out;
    bool masked = (l.flags & 1) != 0;
    if (masked && !al && hmask) apply_mask(all, hmask);
    if (masked && !al && usekey) {
        QRgb k = qcolor((long)(key & 0xFFFFFF)).rgb() & 0xFFFFFF;
        for (int y = 0; y < all.height(); y++) {
            QRgb *line = (QRgb *)all.scanLine(y);
            for (int x = 0; x < all.width(); x++) if ((line[x] & 0xFFFFFF) == k) line[x] = 0;
        }
    }
    int n = std::max(1, all.width() / l.cx);
    for (int i = 0; i < n; i++) {
        QImage t(l.cx, l.cy, QImage::Format_ARGB32);
        t.fill(masked ? Qt::transparent : Qt::black);
        QPainter p(&t); p.setCompositionMode(QPainter::CompositionMode_Source);
        p.drawImage(0, 0, all, i * l.cx, 0, l.cx, l.cy); p.end();
        out.push_back(t);
    }
    return out;
}
static vb_i64 iml_add(vb_i32 argc, vb_dllarg *a, bool masked)
{
    ImgList *l = argc > 1 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    if (!l) return -1;
    vb_i32 hbm = (vb_i32)A(&a[1]);
    auto v = masked ? iml_split(*l, hbm, 0, true, argc > 2 ? (vb_u32)A(&a[2]) : 0) : iml_split(*l, hbm, argc > 2 ? (vb_i32)A(&a[2]) : 0, false, 0);
    if (v.empty()) return -1;
    vb_i64 first = (vb_i64)l->imgs.size();
    for (auto &i : v) l->imgs.push_back(i);
    return first;
}
static vb_i64 c_ImageList_Add(vb_i32 argc, vb_dllarg *a) { return iml_add(argc, a, false); }
static vb_i64 c_ImageList_AddMasked(vb_i32 argc, vb_dllarg *a) { return iml_add(argc, a, true); }
static vb_i64 c_ImageList_Replace(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 2 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    int i = argc > 1 ? (int)A(&a[1]) : -1;
    if (!l || i < 0 || i >= (int)l->imgs.size()) return 0;
    auto v = iml_split(*l, (vb_i32)A(&a[2]), argc > 3 ? (vb_i32)A(&a[3]) : 0, false, 0);
    if (v.empty()) return 0;
    l->imgs[i] = v[0];
    return 1;
}
static QImage iml_fit(const ImgList &l, const QImage &src)
{
    QImage t(l.cx, l.cy, QImage::Format_ARGB32);
    t.fill(Qt::transparent);
    QPainter p(&t);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(QRect(0, 0, l.cx, l.cy), src);
    p.end();
    return t;
}
/* ImageList_ReplaceIcon(himl, i, hicon): i = -1 adds it; the index */
static vb_i64 c_ImageList_ReplaceIcon(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 2 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    const QImage *src = argc > 2 ? icon_image((vb_i32)A(&a[2])) : nullptr;
    if (!l || !src) return -1;
    int i = (int)A(&a[1]);
    QImage t = iml_fit(*l, *src);
    if (i < 0 || i >= (int)l->imgs.size()) { l->imgs.push_back(t); return (vb_i64)l->imgs.size() - 1; }
    l->imgs[i] = t;
    return i;
}
static vb_i64 c_ImageList_AddIcon(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return -1;
    vb_dllarg b[3] = { a[0], a[0], a[1] };
    b[1].kind = VBD_INT; b[1].i = -1;
    return c_ImageList_ReplaceIcon(3, b);
}
static vb_i64 c_ImageList_Remove(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc ? iml_of((vb_i32)A(&a[0])) : nullptr;
    if (!l) return 0;
    int i = argc > 1 ? (int)A(&a[1]) : -1;
    if (i < 0) { l->imgs.clear(); return 1; }
    if (i >= (int)l->imgs.size()) return 0;
    l->imgs.erase(l->imgs.begin() + i);
    return 1;
}
static vb_i64 c_ImageList_RemoveAll(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc ? iml_of((vb_i32)A(&a[0])) : nullptr;
    if (!l) return 0;
    l->imgs.clear();
    return 1;
}
static vb_i64 c_ImageList_GetImageCount(vb_i32 argc, vb_dllarg *a) { ImgList *l = argc ? iml_of((vb_i32)A(&a[0])) : nullptr; return l ? (vb_i64)l->imgs.size() : 0; }
static vb_i64 c_ImageList_SetImageCount(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 1 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    int n = argc > 1 ? (int)A(&a[1]) : -1;
    if (!l || n < 0) return 0;
    QImage blank(l->cx, l->cy, QImage::Format_ARGB32); blank.fill(Qt::transparent);
    l->imgs.resize((size_t)n, blank);
    return 1;
}
#ifdef _WIN32
static bool win_iml(vb_i32 h, int i, QImage *out, int *cx, int *cy);   /* (realdc.inc: an image list of Windows) */
#endif
static vb_i64 c_ImageList_GetIconSize(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 2 ? iml_of((vb_i32)A(&a[0])) : nullptr;
#ifdef _WIN32
    if (!l && argc > 2) {
        int cx = 0, cy = 0;
        if (!win_iml((vb_i32)A(&a[0]), 0, nullptr, &cx, &cy)) return 0;
        if (vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[1], 4)) *p = cx;
        if (vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[2], 4)) *p = cy;
        return 1;
    }
#endif
    if (!l) return 0;
    if (vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[1], 4)) *p = l->cx;
    if (vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[2], 4)) *p = l->cy;
    return 1;
}
static vb_i64 c_ImageList_SetIconSize(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 2 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    if (!l) return 0;
    l->cx = std::max(1, (int)A(&a[1])); l->cy = std::max(1, (int)A(&a[2]));
    l->imgs.clear();                            /* (Windows removes the images) */
    return 1;
}
static vb_i64 c_ImageList_SetBkColor(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 1 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    if (!l) return (vb_i32)0xFFFFFFFF;
    vb_u32 old = l->bk; l->bk = (vb_u32)A(&a[1]);
    return (vb_i32)old;
}
static vb_i64 c_ImageList_GetBkColor(vb_i32 argc, vb_dllarg *a) { ImgList *l = argc ? iml_of((vb_i32)A(&a[0])) : nullptr; return l ? (vb_i32)l->bk : (vb_i32)0xFFFFFFFF; }
static vb_i64 c_ImageList_SetOverlayImage(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 2 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    int i = argc > 1 ? (int)A(&a[1]) : -1, n = argc > 2 ? (int)A(&a[2]) : 0;
    if (!l || n < 1 || n > 15 || i < -1 || i >= (int)l->imgs.size()) return 0;
    l->overlay[n] = i + 1;
    return 1;
}
/* the image i as ImageList_DrawEx draws it */
static QImage iml_render(const ImgList &l, int i, vb_u32 bk, vb_u32 style)
{
    QImage img = l.imgs[(size_t)i];
    int ov = (int)((style >> 8) & 0xF);
    if (ov && l.overlay[ov] > 0 && l.overlay[ov] <= (int)l.imgs.size()) {
        QPainter p(&img); p.drawImage(0, 0, l.imgs[(size_t)l.overlay[ov] - 1]); p.end();
    }
    if (style & 0x10) {                         /* ILD_MASK */
        QImage m(img.size(), QImage::Format_ARGB32);
        for (int y = 0; y < img.height(); y++) for (int x = 0; x < img.width(); x++)
            m.setPixel(x, y, qAlpha(img.pixel(x, y)) < 128 ? qRgb(255, 255, 255) : qRgb(0, 0, 0));
        return m;
    }
    if (style & 6) {                            /* ILD_BLEND25 / 50: with the highlight color */
        QColor hl = qcolor((long)sys_color(13));
        int pct = (style & 4) ? 50 : 25;
        for (int y = 0; y < img.height(); y++) {
            QRgb *line = (QRgb *)img.scanLine(y);
            for (int x = 0; x < img.width(); x++) {
                QRgb c = line[x];
                if (!qAlpha(c)) continue;
                line[x] = qRgba((qRed(c) * (100 - pct) + hl.red() * pct) / 100, (qGreen(c) * (100 - pct) + hl.green() * pct) / 100,
                                (qBlue(c) * (100 - pct) + hl.blue() * pct) / 100, qAlpha(c));
            }
        }
    }
    bool transparent = (style & 1) || bk == 0xFFFFFFFFu || !(l.flags & 1);
    if (!(l.flags & 1)) img = img.convertToFormat(QImage::Format_RGB32);   /* no mask: the colors as they are */
    else if (!transparent) {
        QImage b(img.size(), QImage::Format_RGB32);
        b.fill(qcolor((long)(bk & 0xFFFFFF)));
        QPainter p(&b); p.drawImage(0, 0, img); p.end();
        img = b;
    }
    return img;
}
static vb_i64 iml_draw(vb_i32 h, int i, vb_i32 dc, int x, int y, int dx, int dy, vb_u32 bk, vb_u32 style)
{
    ImgList *l = iml_of(h);
#ifdef _WIN32
    ImgList wl;                                 /* (an image list of Windows: its icon i as an image list of one) */
    if (!l) {
        QImage ic;
        if (i < 0 || !win_iml(h, i, &ic, nullptr, nullptr)) return 0;
        wl.flags = 1; wl.cx = ic.width(); wl.cy = ic.height();
        wl.imgs.push_back(ic.convertToFormat(QImage::Format_ARGB32));
        l = &wl; i = 0;
    }
#endif
    if (!l || i < 0 || i >= (int)l->imgs.size()) return 0;
    if (bk == 0xFF000000u) bk = l->bk;          /* CLR_DEFAULT */
    QImage img = iml_render(*l, i, bk, style);
    if (dx > 0 || dy > 0) img = img.copy(0, 0, dx > 0 ? dx : img.width(), dy > 0 ? dy : img.height());
    return draw_on_dc(dc, x, y, img, 0, 0) ? 1 : 0;
}
static vb_i64 c_ImageList_Draw(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 6) return 0;
    return iml_draw((vb_i32)A(&a[0]), (int)A(&a[1]), (vb_i32)A(&a[2]), (int)A(&a[3]), (int)A(&a[4]), 0, 0, 0xFF000000u, (vb_u32)A(&a[5]));
}
static vb_i64 c_ImageList_DrawEx(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 10) return 0;
    return iml_draw((vb_i32)A(&a[0]), (int)A(&a[1]), (vb_i32)A(&a[2]), (int)A(&a[3]), (int)A(&a[4]), (int)A(&a[5]),
                    (int)A(&a[6]), (vb_u32)A(&a[7]), (vb_u32)A(&a[9]));
}
/* ImageList_DrawIndirect(IMAGELISTDRAWPARAMS): cbSize, himl, i, hdcDst, x, y, cx, cy, xBitmap, yBitmap, rgbBk, rgbFg,
   fStyle ... */
static vb_i64 c_ImageList_DrawIndirect(vb_i32 argc, vb_dllarg *a)
{
    const vb_i32 *p = argc ? (const vb_i32 *)vb_dllarg_ptr(&a[0], 52) : nullptr;
    if (!p) return 0;
    return iml_draw(p[1], p[2], p[3], p[4], p[5], p[6], p[7], (vb_u32)p[10], (vb_u32)p[12]);
}
static vb_i64 c_ImageList_GetIcon(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 1 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    int i = argc > 1 ? (int)A(&a[1]) : -1;
    if (!l || i < 0 || i >= (int)l->imgs.size()) return 0;
    vb_u32 st = argc > 2 ? (vb_u32)A(&a[2]) : 0;
    QImage img = l->imgs[(size_t)i];
    int ov = (int)((st >> 8) & 0xF);
    if (ov && l->overlay[ov] > 0 && l->overlay[ov] <= (int)l->imgs.size()) { QPainter p(&img); p.drawImage(0, 0, l->imgs[(size_t)l->overlay[ov] - 1]); }
    return icon_new(img);
}
/* ImageList_Copy(himlDst, iDst, himlSrc, iSrc, uFlags): ILCF_MOVE 0, ILCF_SWAP 1 (one list) */
static vb_i64 c_ImageList_Copy(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 0;
    ImgList *d = iml_of((vb_i32)A(&a[0])), *s = iml_of((vb_i32)A(&a[2]));
    int id = (int)A(&a[1]), is = (int)A(&a[3]);
    if (!d || !s || id < 0 || is < 0 || id >= (int)d->imgs.size() || is >= (int)s->imgs.size()) return 0;
    if (A(&a[4]) & 1) std::swap(d->imgs[(size_t)id], s->imgs[(size_t)is]);
    else d->imgs[(size_t)id] = s->imgs[(size_t)is];
    return 1;
}
/* ImageList_GetImageInfo(himl, i, IMAGEINFO): hbmImage, hbmMask, Unused1, Unused2, rcImage - bitmaps of the whole
   list (the image at rcImage), as Windows gives its own two */
static vb_i64 c_ImageList_GetImageInfo(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 2 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    int i = argc > 1 ? (int)A(&a[1]) : -1;
    unsigned char *ii = argc > 2 ? (unsigned char *)vb_dllarg_ptr(&a[2], 32) : nullptr;
    if (!l || !ii || i < 0 || i >= (int)l->imgs.size()) return 0;
    int n = (int)l->imgs.size();
    GdiObj c; c.type = 3; c.bmp = new_bitmap(l->cx * n, l->cy);
    GdiObj m; m.type = 3; m.bmp = new_bitmap(l->cx * n, l->cy);
    for (int k = 0; k < n; k++)
        for (int y = 0; y < l->cy; y++) for (int x = 0; x < l->cx; x++) {
            QRgb p = l->imgs[(size_t)k].pixel(x, y);
            c.bmp->img.setPixel(k * l->cx + x, y, qAlpha(p) < 128 ? qRgb(0, 0, 0) : (p | 0xFF000000u));
            m.bmp->img.setPixel(k * l->cx + x, y, qAlpha(p) < 128 ? qRgb(255, 255, 255) : qRgb(0, 0, 0));
        }
    vb_i32 v[8] = { gdi_new(c), (l->flags & 1) ? gdi_new(m) : 0, 0, 0, i * l->cx, 0, (i + 1) * l->cx, l->cy };
    if (!(l->flags & 1)) delete m.bmp;
    memcpy(ii, v, 32);
    return 1;
}
#include <QStandardPaths>
/* ImageList_GetImageRect(himl, i, lpRect): where image i is in the image list's bitmap (one row of images) */
static vb_i64 c_ImageList_GetImageRect(vb_i32 argc, vb_dllarg *a)
{
    ImgList *l = argc > 2 ? iml_of((vb_i32)A(&a[0])) : nullptr;
    int i = argc > 1 ? (int)A(&a[1]) : -1;
    vb_i32 *r = argc > 2 ? (vb_i32 *)vb_dllarg_ptr(&a[2], 16) : nullptr;
    if (!l || !r || i < 0 || i >= (int)l->imgs.size()) return 0;
    r[0] = i * l->cx; r[1] = 0; r[2] = (i + 1) * l->cx; r[3] = l->cy;
    return 1;
}
/* the bits of a bitmap of the program (CreateBitmap / CreateBitmapIndirect): 1 bit a pixel (white for 1: a mask),
   24 or 32 (BGR); rows of widthbytes bytes, the top row first */
static void bitmap_bits_in(Gfx *g, int bpp, int widthbytes, const unsigned char *bits)
{
    if (!g || !bits) return;
    int w = g->img.width(), h = g->img.height();
    if (widthbytes <= 0) widthbytes = bpp == 1 ? ((w + 15) / 16) * 2 : ((w * bpp / 8 + 1) / 2) * 2;
    for (int y = 0; y < h; y++) {
        const unsigned char *row = bits + (size_t)y * widthbytes;
        QRgb *out = (QRgb *)g->img.scanLine(y);
        for (int x = 0; x < w; x++) {
            if (bpp == 1) out[x] = (row[x >> 3] & (0x80 >> (x & 7))) ? qRgb(255, 255, 255) : qRgb(0, 0, 0);
            else if (bpp == 24) out[x] = qRgb(row[x * 3 + 2], row[x * 3 + 1], row[x * 3]);
            else if (bpp == 32) out[x] = qRgb(row[x * 4 + 2], row[x * 4 + 1], row[x * 4]);
        }
    }
}
/* CreateBitmapIndirect(lpBITMAP): bmType, bmWidth, bmHeight, bmWidthBytes, bmPlanes, bmBitsPixel, bmBits (vbAccelerator's
   ImageList: the masks of its icons) */
static vb_i64 g_CreateBitmapIndirect(vb_i32 argc, vb_dllarg *a)
{
    const unsigned char *bm = argc ? (const unsigned char *)vb_dllarg_ptr(&a[0], 24) : nullptr;
    if (!bm) return 0;
    vb_i32 w, h, wb; vb_u16 bpp; vb_i32 bits;
    memcpy(&w, bm + 4, 4); memcpy(&h, bm + 8, 4); memcpy(&wb, bm + 12, 4); memcpy(&bpp, bm + 18, 2); memcpy(&bits, bm + 20, 4);
    if (w <= 0 || h <= 0) return 0;
    GdiObj o; o.type = 3; o.bmp = new_bitmap(w, h);
    if (bits) bitmap_bits_in(o.bmp, bpp, wb, (const unsigned char *)vb_ptr_try(bits, wb * h));
    return gdi_new(o);
}
/* CreateBitmap(w, h, planes, bpp, lpBits): with its bits when given */
static vb_i64 g_CreateBitmap2(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2 || A(&a[0]) <= 0 || A(&a[1]) <= 0) return 0;
    GdiObj o; o.type = 3; o.bmp = new_bitmap((int)A(&a[0]), (int)A(&a[1]));
    int bpp = argc > 3 ? (int)A(&a[3]) : 1;
    if (argc > 4 && (a[4].kind == VBD_PTR || A(&a[4]))) {
        int w = (int)A(&a[0]);
        int wb = bpp == 1 ? ((w + 15) / 16) * 2 : ((w * bpp / 8 + 1) / 2) * 2;
        bitmap_bits_in(o.bmp, bpp, wb, (const unsigned char *)vb_dllarg_ptr(&a[4], wb * (int)A(&a[1])));
    }
    return gdi_new(o);
}
/* CreateRectRgnIndirect(lpRect) */
static vb_i64 g_CreateRectRgnIndirect(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 *r = argc ? (vb_i32 *)vb_dllarg_ptr(&a[0], 16) : nullptr;
    if (!r) return 0;
    return rgn_new(QRegion(QRect(QPoint(r[0], r[1]), QPoint(r[2] - 1, r[3] - 1))));
}
/* PatBlt(hdc, x, y, w, h, rop): the DC's brush (PATCOPY, PATINVERT), DSTINVERT, BLACKNESS, WHITENESS */
static vb_i64 g_PatBlt(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 6) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    vb_u32 rop = (vb_u32)A(&a[5]);
    QPainter p; Gfx *g;
    if (!dc_painter(dc, p, &g)) return 0;
    QRect r((int)A(&a[1]), (int)A(&a[2]), (int)A(&a[3]), (int)A(&a[4]));
    r = r.normalized();
    switch (rop) {
    case 0x00000042: p.fillRect(r, Qt::black); break;                  /* BLACKNESS */
    case 0x00FF0062: p.fillRect(r, Qt::white); break;                  /* WHITENESS */
    case 0x00550009:                                                    /* DSTINVERT */
        p.setCompositionMode(QPainter::RasterOp_SourceXorDestination); p.fillRect(r, Qt::white); break;
    case 0x005A0049:                                                    /* PATINVERT */
        p.setCompositionMode(QPainter::RasterOp_SourceXorDestination); p.fillRect(r, p.brush()); break;
    case 0x00AA0029: break;                                             /* (the destination itself) */
    default: p.fillRect(r, p.brush()); break;                           /* PATCOPY */
    }
    dc_done(p, g);
    return 1;
}
/* SaveDC(hdc) / RestoreDC(hdc, n): the selected objects, colors, modes of a DC kept and given back (n: the number
   SaveDC gave, or -1 the last) */
static std::map<vb_i32, std::vector<DcState>> dc_saved;
static vb_i64 g_SaveDC(vb_i32 argc, vb_dllarg *a)
{
    if (!argc) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    DcState s = dc_state(dc);
    s.own = nullptr; s.recs.clear();            /* (the DC keeps those) */
    dc_saved[dc].push_back(s);
    return (vb_i64)dc_saved[dc].size();
}
static vb_i64 g_RestoreDC(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    int n = (int)A(&a[1]);
    auto it = dc_saved.find(dc);
    if (it == dc_saved.end() || it->second.empty()) return 0;
    std::vector<DcState> &v = it->second;
    int k = n < 0 ? (int)v.size() + n : n - 1;
    if (k < 0 || k >= (int)v.size()) return 0;
    DcState &cur = dc_state(dc);
    DcState back = v[(size_t)k];
    back.own = cur.own; back.recs = cur.recs; back.memory = cur.memory; back.emf = cur.emf;
    cur = back;
    v.resize((size_t)k);
    return 1;
}
/* ScrollDC(hdc, dx, dy, lprcScroll, lprcClip, hrgnUpdate, lprcUpdate): the pixels moved, the uncovered part in
   lprcUpdate */
static vb_i64 u_ScrollDC(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    int dx = (int)A(&a[1]), dy = (int)A(&a[2]);
    Gfx *g = gfx_of_dc(dc);
    if (!g || g->img.isNull()) return 0;
    vb_i32 *rs = argc > 3 && (a[3].kind == VBD_PTR || A(&a[3])) ? (vb_i32 *)vb_dllarg_ptr(&a[3], 16) : nullptr;
    vb_i32 *rc = argc > 4 && (a[4].kind == VBD_PTR || A(&a[4])) ? (vb_i32 *)vb_dllarg_ptr(&a[4], 16) : nullptr;
    QRect src = rs ? QRect(QPoint(rs[0], rs[1]), QPoint(rs[2] - 1, rs[3] - 1)) : g->img.rect();
    QRect clip = rc ? QRect(QPoint(rc[0], rc[1]), QPoint(rc[2] - 1, rc[3] - 1)) : g->img.rect();
    clip &= g->img.rect();
    QImage part = g->img.copy(src);
    QPainter p(&g->img);
    p.setClipRect(clip);
    p.drawImage(src.topLeft() + QPoint(dx, dy), part);
    p.end();
    QRegion upd = QRegion(src & clip).subtracted(QRegion(src.translated(dx, dy) & clip));
    if (argc > 5 && A(&a[5])) { GdiObj *r = gdi_of((vb_i32)A(&a[5])); if (r && r->type == 4) r->rgn = upd; }
    if (argc > 6 && (a[6].kind == VBD_PTR || A(&a[6]))) {
        vb_i32 *ru = (vb_i32 *)vb_dllarg_ptr(&a[6], 16);
        QRect b = upd.boundingRect();
        if (ru) { ru[0] = b.left(); ru[1] = b.top(); ru[2] = b.isEmpty() ? b.left() : b.right() + 1; ru[3] = b.isEmpty() ? b.top() : b.bottom() + 1; }
    }
    gfx_update(g);
    return 1;
}
/* FindExecutable(lpFile, lpDirectory, lpResult): the program that opens the file (Linux: xdg-open opens it with the
   desktop's own); 2 when there is no such file */
static vb_i64 s_FindExecutableA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 2;
    QString f = astr(&a[0]), d = argc > 1 ? astr(&a[1]) : QString();
    QString full = QFileInfo(f).isAbsolute() || d.isEmpty() ? f : QDir(d).filePath(f);
    if (!QFileInfo::exists(full)) return 2;     /* SE_ERR_FNF */
    QString exe = QStandardPaths::findExecutable("xdg-open");
    if (exe.isEmpty()) return 31;               /* SE_ERR_NOASSOC */
    char *out = (char *)vb_dllarg_ptr(&a[2], 260);
    if (out) { QByteArray b = exe.toLocal8Bit().left(259); memcpy(out, b.constData(), (size_t)b.size()); out[b.size()] = 0; }
    return 42;
}
/* ImageList_LoadImage(hi, lpbmp, cx, cGrow, crMask, uType, uFlags): a bitmap file (LR_LOADFROMFILE) */
static vb_i64 iml_loadimage(vb_i32 argc, vb_dllarg *a, bool wide);
static vb_i64 c_ImageList_LoadImageA(vb_i32 argc, vb_dllarg *a) { return iml_loadimage(argc, a, false); }
static vb_i64 c_ImageList_LoadImageW(vb_i32 argc, vb_dllarg *a) { return iml_loadimage(argc, a, true); }
static QString wstr_arg(vb_dllarg *a);
static vb_i64 iml_loadimage(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 7 || !(A(&a[6]) & 0x10)) return 0;
    QString f = (wide ? wstr_arg(&a[1]) : astr(&a[1])).replace('\\', '/');
    QImage img(f);
    if (img.isNull()) return 0;
    int cx = std::max(1, (int)A(&a[2]));
    vb_u32 key = (vb_u32)A(&a[4]);
    ImgList l; l.cx = cx; l.cy = img.height(); l.flags = key == 0xFFFFFFFFu ? 0 : 1;
    GdiObj o; o.type = 3; o.bmp = new_bitmap(img.width(), img.height()); o.bmp->img = img.convertToFormat(QImage::Format_RGB32);
    vb_i32 hb = gdi_new(o);
    l.imgs = iml_split(l, hb, 0, key != 0xFFFFFFFFu, key);
    delete gdi_of(hb)->bmp; gdi.erase(hb);
    return iml_new(l);
}
static vb_i64 c_iml_one(vb_i32, vb_dllarg *) { return 1; }   /* the drag images: nothing to show here */

/* ---------------------------------------------------------------- the W procedures with structures (the others:
 * dll.c's wcall, through the A ones) */
#ifdef _WIN32
extern "C" long long lbw_readable(const void *p);   /* (winui.c) */
#endif
static QString wstr_arg(vb_dllarg *a)
{
    const vb_wchar *w = nullptr;
    if (a->kind == VBD_INT) w = a->i ? (const vb_wchar *)vb_ptr_resolve(a->i, 2) : nullptr;
    else if (a->kind == VBD_PTR) w = (const vb_wchar *)a->p;
    else if (a->kind == VBD_STR) return astr(a);
    if (!w) return QString();
#ifdef _WIN32
    /* only committed memory: StrPtr(s & vbNullChar) in a field of a Type (HDITEM.pszText of fafalone's
       ucShellBrowse) points to a String freed after its statement - under the page heap of Windows a crash */
    long long room = lbw_readable(w);
    if (room < 2) return QString();
    int n = 0; while ((long long)(n + 1) * 2 <= room && w[n]) n++;
#else
    int n = 0; while (w[n]) n++;
#endif
    return QString::fromUtf16((const char16_t *)w, n);
}
static void wstr_put(vb_wchar *w, int cap, const QString &s)
{
    if (!w || cap <= 0) return;
    int n = std::min((int)s.size(), cap - 1);
    for (int i = 0; i < n; i++) w[i] = s[i].unicode();
    w[n] = 0;
}
/* LOGFONTW -> LOGFONTA (CreateFontIndirectW, the fonts of NONCLIENTMETRICS) */
static void logfont_w2a(const unsigned char *w, unsigned char *a)
{
    memset(a, 0, 60);
    memcpy(a, w, 28);
    QString face;
    for (int i = 0; i < 32; i++) { vb_u16 c; memcpy(&c, w + 28 + 2 * i, 2); if (!c) break; face += QChar(c); }
    vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(face), &an);
    memcpy(a + 28, t, (size_t)std::min(an, 31)); vb_release(mk);
}
static vb_i64 g_CreateFontIndirectW(vb_i32 argc, vb_dllarg *a)
{
    const unsigned char *lf = argc ? (const unsigned char *)vb_dllarg_ptr(&a[0], 92) : nullptr;
    if (!lf) return 0;
    unsigned char la[60]; logfont_w2a(lf, la);
    vb_dllarg b = a[0]; b.kind = VBD_PTR; b.p = la;
    return g_CreateFontIndirectA(1, &b);
}
/* SystemParametersInfo SPI_GETNONCLIENTMETRICS (0x29) / SPI_GETICONTITLELOGFONT (0x1F): the fonts of the desktop */
static bool spi_fonts(vb_i32 argc, vb_dllarg *a, bool wide)
{
    int action = argc ? (int)A(&a[0]) : 0;
    if (action != 0x29 && action != 0x1F) return false;
    unsigned char *p = argc > 2 ? (unsigned char *)vb_dllarg_ptr(&a[2], wide ? 500 : 340) : nullptr;
    if (!p) return true;
    QFont f = QApplication::font(), bold = f; bold.setBold(true);
    int lf = wide ? 92 : 60;
    if (action == 0x1F) { put_logfont(p, lf, f, wide); return true; }
    vb_i32 cb; memcpy(&cb, p, 4);
    vb_i32 m[5] = { 1, 17, 17, 22, 22 };        /* iBorderWidth, iScrollWidth, iScrollHeight, iCaptionWidth / Height */
    memcpy(p + 4, m, 20);
    int o = 24;
    put_logfont(p + o, lf, bold, wide); o += lf;
    vb_i32 sm[2] = { 17, 17 }; memcpy(p + o, sm, 8); o += 8;
    put_logfont(p + o, lf, f, wide); o += lf;
    vb_i32 mn[2] = { 19, 19 }; memcpy(p + o, mn, 8); o += 8;
    put_logfont(p + o, lf, f, wide); o += lf;     /* menu */
    put_logfont(p + o, lf, f, wide); o += lf;     /* status */
    put_logfont(p + o, lf, f, wide); o += lf;     /* message */
    if (cb >= o + 4) { vb_i32 z = 0; memcpy(p + o, &z, 4); }   /* iPaddedBorderWidth */
    return true;
}
static vb_i64 u_SystemParametersInfoA2(vb_i32 argc, vb_dllarg *a) { return spi_fonts(argc, a, false) ? 1 : u_SystemParametersInfoA(argc, a); }
static vb_i64 u_SystemParametersInfoW(vb_i32 argc, vb_dllarg *a) { return spi_fonts(argc, a, true) ? 1 : u_SystemParametersInfoA(argc, a); }
/* GetMonitorInfoW: MONITORINFOEXW (104 bytes: its szDevice) */
static vb_i64 u_GetMonitorInfoW(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *mi = argc > 1 ? (unsigned char *)vb_dllarg_ptr(&a[1], 40) : nullptr;
    if (!mi) return 0;
    vb_i32 cb; memcpy(&cb, mi, 4);
    if (!u_GetMonitorInfoA(argc, a)) return 0;
    if (cb >= 104) { static const vb_wchar dev[] = { '\\', '\\', '.', '\\', 'D', 'I', 'S', 'P', 'L', 'A', 'Y', '1', 0 }; memcpy(mi + 40, dev, sizeof dev); }
    return 1;
}
static vb_i64 u_GetMonitorInfoA2(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *mi = argc > 1 ? (unsigned char *)vb_dllarg_ptr(&a[1], 40) : nullptr;
    if (!mi) return 0;
    vb_i32 cb; memcpy(&cb, mi, 4);
    if (!u_GetMonitorInfoA(argc, a)) return 0;
    if (cb >= 72) memcpy(mi + 40, "\\\\.\\DISPLAY1", 13);
    return 1;
}
/* RegisterClassW / RegisterClassExW: the class (and menu) name of the structure in ANSI for the A one */
static vb_i64 register_class_w(vb_i32 argc, vb_dllarg *a, bool ex)
{
    unsigned char *d = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], ex ? 48 : 40) : nullptr;
    if (!d) return 0;
    unsigned char c[48]; memcpy(c, d, ex ? 48 : 40);
    int off = ex ? 40 : 36;
    vb_i32 np; memcpy(&np, c + off, 4);
    std::string name;
    if ((vb_u32)np >= 0x10000) {
        vb_dllarg t = { VBD_INT, np, 0, nullptr, nullptr };
        vb_i32 mk = vb_mark(); int an = 0; char *s = vb_stoansi(vs(wstr_arg(&t)), &an); name.assign(s, (size_t)an); vb_release(mk);
        vb_i32 v = vb_varptr(name.c_str(), (vb_i32)name.size() + 1);
        memcpy(c + off, &v, 4);
    }
    vb_dllarg b = a[0]; b.kind = VBD_PTR; b.p = c;
    return ex ? u_RegisterClassExA(1, &b) : u_RegisterClassA(1, &b);
}
static vb_i64 u_RegisterClassExW(vb_i32 argc, vb_dllarg *a) { return register_class_w(argc, a, true); }
static vb_i64 u_RegisterClassW(vb_i32 argc, vb_dllarg *a) { return register_class_w(argc, a, false); }
/* SendMessageW: the messages with a string in lParam - the string in ANSI for SendMessageA's, and back */
static vb_i64 u_SendMessageW(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return u_SendMessageA(argc, a);
    vb_u32 msg = (vb_u32)A(&a[1]);
    bool in = msg == 0x0C || msg == 0xC2 || msg == 0x143 || msg == 0x14A || msg == 0x14C || msg == 0x158 || msg == 0x14D ||
              msg == 0x180 || msg == 0x181 || msg == 0x18F || msg == 0x1A2 || msg == 0x18C;
    bool out = msg == 0x0D || msg == 0x189 || msg == 0x148;
    if ((!in && !out) || (a[3].kind == VBD_INT && (vb_u64)a[3].i < 0x10000)) return u_SendMessageA(argc, a);
    vb_dllarg b[4] = { a[0], a[1], a[2], a[3] };
    vb_i32 mk = vb_mark();
    std::vector<char> buf;
    if (in) {
        int an = 0; char *s = vb_stoansi(vs(wstr_arg(&a[3])), &an);
        buf.assign(s, s + an); buf.push_back(0);
    } else {
        int cap = msg == 0x0D ? std::max(1, (int)A(&a[2])) : 1024;
        buf.assign((size_t)cap * 2 + 2, 0);
    }
    b[3].kind = VBD_PTR; b[3].p = buf.data();
    vb_i64 r = u_SendMessageA(4, b);
    if (out) {
        QString s = qs(vb_sfromansi(buf.data(), (int)strnlen(buf.data(), buf.size())));
        int cap = msg == 0x0D ? (int)A(&a[2]) : s.size() + 1;
        vb_wchar *w = (vb_wchar *)vb_dllarg_ptr(&a[3], cap * 2);
        wstr_put(w, cap, s);
        if (r > 0) r = std::min((int)s.size(), cap - 1);
    }
    vb_release(mk);
    return r;
}

/* ---------------------------------------------------------------- SHGetFileInfo
 * SHFILEINFO: hIcon, iIcon, dwAttributes, szDisplayName[260], szTypeName[80] (W: 692 bytes, A: 352). The icons of
 * the system image list (SHGFI_SYSICONINDEX) are those of the desktop's theme (QFileIconProvider), one list of the
 * small and one of the large ones; the paths of Windows are those of the Linux disk (C:\x is /x) */
/* (20.20.1) the icons of the file types: the icon theme of the desktop. A program that Qt starts without a desktop
   platform theme (no XDG_CURRENT_DESKTOP: XFCE's, a robot's X server) has only "hicolor", which has no icons of the
   MIME types - the desktop's own theme becomes the theme (GNOME / XFCE / KDE settings, else the first complete one
   installed) */
static QString shell_ini_value(const QString &file, const QString &key)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return QString();
    while (!f.atEnd()) {
        QString l = QString::fromUtf8(f.readLine(4096)).trimmed();
        if (l.startsWith(key)) {
            QString r = l.mid(key.size()).trimmed();
            if (r.startsWith('=')) { r = r.mid(1).trimmed(); r.remove('"'); return r; }
        }
    }
    return QString();
}
static bool shell_theme_exists(const QString &name)
{
    if (name.isEmpty()) return false;
    for (const QString &d : QIcon::themeSearchPaths())
        if (QFileInfo::exists(d + "/" + name + "/index.theme")) return true;
    return false;
}
static void shell_icon_theme(void)
{
    static bool done = false;
    if (done) return;
    done = true;
    QString cur = QIcon::themeName();
    if (!cur.isEmpty() && cur != "hicolor") return;   /* (a theme of the desktop) */
    QStringList cand;
    QString h = QDir::homePath();
    /* XFCE: xsettings.xml <property name="IconThemeName" type="string" value="..."/> */
    {
        QFile f(h + "/.config/xfce4/xfconf/xfce-perchannel-xml/xsettings.xml");
        if (f.open(QIODevice::ReadOnly)) {
            QRegularExpressionMatch m = QRegularExpression("name=\"IconThemeName\"[^>]*value=\"([^\"]+)\"").match(QString::fromUtf8(f.readAll()));
            if (m.hasMatch()) cand << m.captured(1);
        }
    }
    cand << shell_ini_value(h + "/.config/gtk-3.0/settings.ini", "gtk-icon-theme-name");
    cand << shell_ini_value(h + "/.config/gtk-4.0/settings.ini", "gtk-icon-theme-name");
    cand << shell_ini_value(h + "/.config/kdeglobals", "Theme");
#ifndef _WIN32
    {   /* GNOME (and the others that keep it in dconf) */
        QProcess p;
        p.start("gsettings", { "get", "org.gnome.desktop.interface", "icon-theme" });
        if (p.waitForStarted(1000) && p.waitForFinished(2000)) {
            QString t = QString::fromUtf8(p.readAllStandardOutput()).trimmed();
            t.remove('\'');
            cand << t;
        } else { p.kill(); p.waitForFinished(300); }
    }
#endif
    cand << "Yaru" << "Adwaita" << "breeze" << "elementary-xfce" << "Humanity" << "Papirus" << "mate" << "gnome" << "oxygen";
    /* the theme itself (Qt keeps an icon it did not find in "hicolor" as missing, whatever fallback theme comes
       later; a new theme name looks again) - the one a desktop platform theme would have given */
    for (const QString &c : cand) {
        if (!shell_theme_exists(c)) continue;
        QIcon::setThemeName(c);
        if (getenv("LBSH_DEBUG")) fprintf(stderr, "shell_icon_theme: '%s' text-x-generic %d\n", qPrintable(c), (int)QIcon::hasThemeIcon("text-x-generic"));
        return;
    }
}
/* the icon of a file / folder of the disk: its MIME type's icon of the theme (QFileIconProvider gives a file of any
   type the same icon without a desktop platform theme); the icon's name is its key in the system image lists */
static bool shell_own_icon(const QString &path)
{
    QString x = QFileInfo(path).suffix().toLower();
    return x == "ico" || x == "cur";
}
static QIcon shell_file_icon(const QString &path, bool dir, bool exists)
{
    shell_icon_theme();
    static QFileIconProvider *prov = nullptr;
    if (!prov) prov = new QFileIconProvider;
    if (dir) {
        QString h = QDir::homePath();
        static const char *const sp[][2] = { { "Desktop", "user-desktop" }, { "Documents", "folder-documents" },
            { "Downloads", "folder-download" }, { "Music", "folder-music" }, { "Pictures", "folder-pictures" },
            { "Videos", "folder-videos" }, { "Templates", "folder-templates" }, { "Public", "folder-publicshare" } };
        if (path == h) return QIcon::fromTheme("user-home", QIcon::fromTheme("folder", prov->icon(QFileIconProvider::Folder)));
        for (auto &e : sp)
            if (path == h + "/" + e[0] && QIcon::hasThemeIcon(e[1])) return QIcon::fromTheme(e[1]);
        return QIcon::fromTheme("folder", prov->icon(QFileIconProvider::Folder));
    }
    if (shell_own_icon(path) && QFileInfo::exists(path)) {   /* an icon file: its own picture, as the shell of Windows
                                                   shows it - with SHGFI_USEFILEATTRIBUTES too (vbAccelerator's
                                                   ColumnTreeView: 247.ico ... of its folder, as on Windows 7) */
        QIcon ic(path);
        if (!ic.isNull() && !ic.availableSizes().isEmpty()) return ic;
    }
    QMimeDatabase db;
    QMimeType mt = db.mimeTypeForFile(path, exists ? QMimeDatabase::MatchDefault : QMimeDatabase::MatchExtension);
    if (QIcon::hasThemeIcon(mt.iconName())) return QIcon::fromTheme(mt.iconName());
    if (QIcon::hasThemeIcon(mt.genericIconName())) return QIcon::fromTheme(mt.genericIconName());
    for (const QString &p : mt.parentMimeTypes()) {   /* (a type the theme lacks: its parent's, e.g. text/plain) */
        QMimeType pm = db.mimeTypeForName(p);
        if (QIcon::hasThemeIcon(pm.iconName())) return QIcon::fromTheme(pm.iconName());
    }
    if (QIcon::hasThemeIcon("text-x-generic") && mt.inherits("text/plain")) return QIcon::fromTheme("text-x-generic");
    if (exists && QFileInfo(path).isExecutable() && QIcon::hasThemeIcon("application-x-executable"))
        return QIcon::fromTheme("application-x-executable");
    return QIcon::fromTheme("application-octet-stream", QIcon::fromTheme("text-x-generic", prov->icon(QFileIconProvider::File)));
}
static vb_i32 sys_iml[4];                       /* 0 large (32), 1 small (16), 2 extra large (48), 3 jumbo (256) */
static std::map<QString, int> sys_icon_ix[4];
static const int sys_iml_px[4] = { 32, 16, 48, 256 };
static vb_i32 sys_imagelist(int which)
{
    if (which > 0 && !sys_iml[0]) sys_imagelist(0);
    if (!sys_iml[which]) {
        ImgList l; l.cx = l.cy = sys_iml_px[which]; l.flags = 0x21;   /* ILC_MASK | ILC_COLOR32 */
        sys_iml[which] = iml_new(l);
        if (which == 0) {                       /* index 0: the icon of a file of no known type, as Windows has it
                                                   (fafalone's ucPrinterComboEx: 0 is "not in the cache") */
            static QFileIconProvider *prov = nullptr;
            if (!prov) prov = new QFileIconProvider;
            shell_icon_theme();
            QImage t = QIcon::fromTheme("application-octet-stream", QIcon::fromTheme("text-x-generic", prov->icon(QFileIconProvider::File))).pixmap(32, 32).toImage().convertToFormat(QImage::Format_ARGB32);
            if (t.isNull()) { t = QImage(32, 32, QImage::Format_ARGB32); t.fill(Qt::transparent); }
            if (t.width() != 32) t = t.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            if (ImgList *a = iml_of(sys_iml[0])) a->imgs.push_back(t);
            sys_icon_ix[0][QStringLiteral("\x01unknown")] = 0;
        }
        /* (the same index in each list: a new list gets the icons the others have, as blanks to be made) */
        if (which > 0 && sys_iml[0]) {
            ImgList *a = iml_of(sys_iml[0]), *b = iml_of(sys_iml[which]);
            for (auto &e : sys_icon_ix[0]) sys_icon_ix[which][e.first] = e.second;
            for (size_t k = 0; a && b && k < a->imgs.size(); k++)
                b->imgs.push_back(a->imgs[k].scaled(l.cx, l.cy, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        }
    }
    return sys_iml[which];
}
/* the icon of a printer: the theme's ("printer", "document-print"), else one drawn here (a theme without it) */
static QIcon printer_icon(void)
{
    static QIcon ic;
    if (!ic.isNull()) return ic;
    shell_icon_theme();
    if (QIcon::hasThemeIcon("printer")) return ic = QIcon::fromTheme("printer");
    if (QIcon::hasThemeIcon("document-print")) return ic = QIcon::fromTheme("document-print");
    for (int s : { 16, 24, 32, 48, 64, 128, 256 }) {
        QPixmap pm(s, s);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        double u = s / 32.0;
        p.setPen(QPen(QColor(90, 90, 90), std::max(1.0, u)));
        p.setBrush(QColor(250, 250, 250));
        p.drawRect(QRectF(9 * u, 3 * u, 14 * u, 10 * u));             /* the paper going in */
        QLinearGradient g(0, 11 * u, 0, 24 * u);
        g.setColorAt(0, QColor(200, 204, 210)); g.setColorAt(1, QColor(120, 126, 136));
        p.setBrush(g);
        p.drawRoundedRect(QRectF(3 * u, 11 * u, 26 * u, 13 * u), 2.5 * u, 2.5 * u);   /* the body */
        p.setBrush(QColor(250, 250, 250));
        p.drawRect(QRectF(8 * u, 20 * u, 16 * u, 9 * u));             /* the printed page */
        p.setPen(QPen(QColor(150, 150, 150), std::max(1.0, u * 0.8)));
        for (int k = 0; k < 3; k++) p.drawLine(QPointF(10 * u, (23 + 2 * k) * u), QPointF(22 * u, (23 + 2 * k) * u));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(40, 190, 70));
        p.drawEllipse(QRectF(24 * u, 14 * u, 2.5 * u, 2.5 * u));       /* ready */
        p.end();
        ic.addPixmap(pm);
    }
    return ic;
}
static QString lin_path(QString p)
{
    p.replace('\\', '/');
    if (p.size() >= 2 && p[1] == ':' && p[0].isLetter()) p = p.mid(2);
    if (p.isEmpty()) p = "/";
    return p;
}
#ifndef _WIN32
static QString shns_display(const QString &loc);   /* (shellns.inc) */
#endif
static vb_i64 shgetfileinfo(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 5) return 0;
    vb_u32 fl = (vb_u32)A(&a[4]);
    QString win;
#ifndef _WIN32
    if (fl & 8) {                               /* SHGFI_PIDL: its number, or the list itself ByRef (pidl(0) As Any) */
        const char *pp = a[0].kind == VBD_PTR ? vb_pidl_path_mem(a[0].p) : vb_pidl_path((vb_i32)A(&a[0]));
        win = pp ? QString::fromUtf8(pp) : QString();
    }
#else
    if (fl & 8) win = QString();                /* (Windows: the real SHGetFileInfo; this table is Linux's) */
#endif
    else win = wide ? wstr_arg(&a[0]) : astr(&a[0]);
    QString path = (fl & 8) ? win : lin_path(win);
    vb_u32 fattr = (vb_u32)A(&a[1]);
    QFileInfo fi(path);
    bool usefa = (fl & 0x10) != 0;              /* SHGFI_USEFILEATTRIBUTES: the file need not exist */
    bool dir = usefa ? (fattr & 0x10) != 0 : fi.isDir();
    if (!usefa && !fi.exists() && !(fl & 8)) return 0;
    bool root = !(fl & 8) && (win.size() <= 3 && win.size() >= 2 && win[1] == ':');
    /* the Printers folder of the shell and its printers (shellns.inc, Linux: "::printers", "::printers/<name>") */
    bool prn = (fl & 8) && path.startsWith("::printers");
    if (prn) dir = false;
    /* the virtual folders of shellns.inc: "::desktop", "::computer", "::favorites" */
    bool virt = (fl & 8) && !prn && path.startsWith("::");
    if (virt) dir = false;
    int small = (fl & 1) ? 1 : 0;
    unsigned char *sfi = (unsigned char *)vb_dllarg_ptr(&a[2], wide ? 692 : 352);
    QIcon icon;
    {
        static QFileIconProvider *prov = nullptr;
        if (!prov) prov = new QFileIconProvider;
        if (prn) icon = printer_icon();
        else if (virt) { shell_icon_theme();
                         if (path.startsWith("::libraries/")) {   /* (20.20.5) the libraries, the searches */
                             QString n = path.mid(12).toLower();
                             icon = QIcon::fromTheme(n == "music" ? "folder-music" : n == "pictures" ? "folder-pictures" :
                                                     n == "videos" ? "folder-videos" : "folder-documents", prov->icon(QFileIconProvider::Folder));
                         } else if (path == "::libraries") icon = QIcon::fromTheme("folder-documents", prov->icon(QFileIconProvider::Folder));
                         else if (path.startsWith("::search/")) icon = QIcon::fromTheme("folder-saved-search", QIcon::fromTheme("system-search", prov->icon(QFileIconProvider::Folder)));
                         else
                         icon = path == "::computer" ? QIcon::fromTheme("computer", prov->icon(QFileIconProvider::Computer)) :
                              path == "::desktop" ? QIcon::fromTheme("user-desktop", prov->icon(QFileIconProvider::Desktop)) :
                              QIcon::fromTheme("user-bookmarks", QIcon::fromTheme("bookmarks", prov->icon(QFileIconProvider::Folder))); }
        else if (root) { shell_icon_theme(); icon = QIcon::fromTheme("drive-harddisk", prov->icon(QFileIconProvider::Drive)); }
        else icon = shell_file_icon(path, dir, !usefa && fi.exists());
    }
    int px = small ? 16 : ((fl & 4) ? 32 : 32);
    QImage ic = icon.pixmap(px, px).toImage().convertToFormat(QImage::Format_ARGB32);
    if (ic.isNull()) { ic = QImage(px, px, QImage::Format_ARGB32); ic.fill(Qt::transparent); }
    if (ic.width() != px) ic = ic.scaled(px, px, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    vb_i32 index = 0;
    if (fl & (0x4000 | 0x100)) {                /* SHGFI_SYSICONINDEX, SHGFI_ICON: its index in the system lists */
        QString key = icon.name().isEmpty() ? QString::number(icon.cacheKey()) : icon.name();
        if (icon.name().isEmpty() && !dir && shell_own_icon(path)) key = "file:" + path;
        if (root) key = "drive";
        if (prn) key = "printer";
        if (virt) key = "virt:" + path;
        sys_imagelist(0); sys_imagelist(1);
        for (int k = 0; k < 4; k++) {
            if (!sys_iml[k]) continue;          /* (48 / 256: once SHGetImageList asked for them) */
            ImgList *l = iml_of(sys_iml[k]);
            auto it = sys_icon_ix[k].find(key);
            if (it == sys_icon_ix[k].end()) {
                int s = sys_iml_px[k];
                QImage t = icon.pixmap(s, s).toImage().convertToFormat(QImage::Format_ARGB32);
                if (t.isNull()) { t = QImage(s, s, QImage::Format_ARGB32); t.fill(Qt::transparent); }
                if (t.width() != s) t = t.scaled(s, s, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
                l->imgs.push_back(t);
                sys_icon_ix[k][key] = (int)l->imgs.size() - 1;
            }
        }
        index = sys_icon_ix[small][key];
    }
    if (sfi) {
        if (fl & 0x100) { vb_i32 h = icon_new(ic); memcpy(sfi, &h, 4); }   /* SHGFI_ICON: an icon the program destroys */
        if (fl & (0x4000 | 0x100 | 0x1000)) memcpy(sfi + 4, &index, 4);
        if (fl & 0x800) {                       /* SHGFI_ATTRIBUTES: SFGAO_ */
            vb_u32 at = 0x40000000u | 0x1 | 0x2 | 0x10 | 0x20 | 0x40;   /* FILESYSTEM, CANCOPY / MOVE / RENAME / DELETE, HASPROPSHEET */
            if (dir) {
                at |= 0x20000000u | 0x10000000u | 0x100;   /* FOLDER, FILESYSANCESTOR, DROPTARGET */
                QDir d(path);
                if (!d.entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty()) at |= 0x80000000u;   /* HASSUBFOLDER */
            } else at |= 0x400000;              /* STREAM */
            if (!usefa && fi.isSymLink()) at |= 0x10000;
            if (!usefa && fi.isHidden()) at |= 0x80000;
            if (!usefa && !fi.isWritable()) at |= 0x40000;
            memcpy(sfi + 8, &at, 4);
        }
        QString disp, type;
        if (root) { disp = QString("Local Disk (%1:)").arg(win[0].toUpper()); type = "Local Disk"; }
        else if (prn) { disp = path == "::printers" ? QString("Printers") : path.mid(11); type = path == "::printers" ? "System Folder" : "Printer"; }
#ifndef _WIN32
        else if (virt) { disp = shns_display(path); type = path.startsWith("::libraries/") ? "Library" : path.startsWith("::search/") ? "Search Folder" : "System Folder"; }
#else
        else if (virt) { disp = path == "::computer" ? QString("Computer") : path == "::desktop" ? QString("Desktop") : QString("Favorites"); type = "System Folder"; }
#endif
        else {
            disp = fi.fileName().isEmpty() ? path : fi.fileName();
            if (dir) type = "File folder";
            else {
                QMimeDatabase db;
                QString suf = fi.suffix().toUpper();
                type = db.mimeTypeForFile(path, usefa ? QMimeDatabase::MatchExtension : QMimeDatabase::MatchDefault).comment();
                if (type.isEmpty()) type = suf.isEmpty() ? QString("File") : suf + " File";
            }
        }
        if (fl & 0x200) {                       /* SHGFI_DISPLAYNAME */
            if (wide) wstr_put((vb_wchar *)(sfi + 12), 260, disp);
            else { vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(disp), &an); an = std::min(an, 259); memcpy(sfi + 12, t, (size_t)an); sfi[12 + an] = 0; vb_release(mk); }
        }
        if (fl & 0x400) {                       /* SHGFI_TYPENAME */
            if (wide) wstr_put((vb_wchar *)(sfi + 12 + 520), 80, type);
            else { vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(type), &an); an = std::min(an, 79); memcpy(sfi + 272, t, (size_t)an); sfi[272 + an] = 0; vb_release(mk); }
        }
    }
    if (fl & 0x4000) return sys_imagelist(small);
    if (fl & 0x2000) return 0;                  /* SHGFI_EXETYPE: not a program of Windows */
    return 1;
}
static vb_i64 s_SHGetFileInfoA(vb_i32 argc, vb_dllarg *a) { return shgetfileinfo(argc, a, false); }
static vb_i64 s_SHGetFileInfoW(vb_i32 argc, vb_dllarg *a) { return shgetfileinfo(argc, a, true); }

#ifndef _WIN32
/* ---------------------------------------------------------------- IImageList (Linux): SHGetImageList,
 * ImageList_CoCreateInstance, HIMAGELIST_QueryInterface give an object of the runtime over an image list of these
 * (fafalone's ucPrinterComboEx, ucShellBrowse: pIml.GetIcon ..., ObjPtr(pIml) as the HIMAGELIST - as on Windows,
 * where the interface pointer is the handle). Its methods (IImageList / IImageList2 of oleexp) by name */
static vb_i32 imlo_h(vbobj o) { return (vb_i32)(intptr_t)vb_oid(o)->ext; }
static vbvar imlo_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static const vb_class CLS_IML = { "IImageList", (vb_i32)sizeof(vbobjh), nullptr, nullptr, nullptr, nullptr, 0, nullptr,
                                  nullptr, nullptr, nullptr, imlo_member, nullptr };
static void dx_ownif_on(void);                  /* (dx.inc) */
static vbobj imlo_new(vb_i32 h)
{
    dx_ownif_on();
    vbobj o = vb_onew(&CLS_IML);
    o->ext = (void *)(intptr_t)h;
    vb_oaddref(o);                              /* the object variable's reference */
    return o;
}
static vb_i32 imlo_objptr(vbobj o) { o = vb_oid(o); return o && o->cls == &CLS_IML ? imlo_h(o) : 0; }
static void imlo_out(vb_dllarg *a, vbobj o)     /* ppv: an object variable (As Any / As IImageList) */
{
    if (a->kind == VBD_PTR && a->p) *(vb_i64 *)a->p = vb_objmap(o);   /* (the object: map kind 5) */
}
/* SHGetImageList(iImageList, riid, ppv): SHIL_LARGE 0, SMALL 1, EXTRALARGE 2, SYSSMALL 3, JUMBO 4 */
static vb_i64 s_SHGetImageList(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return (vb_i32)0x80070057;
    static const int which[5] = { 0, 1, 2, 1, 3 };
    int k = (int)A(&a[0]);
    if (k < 0 || k > 4) return (vb_i32)0x80070057;
    imlo_out(&a[2], imlo_new(sys_imagelist(which[k])));
    return 0;
}
static vb_i64 c_ImageList_CoCreateInstance(vb_i32 argc, vb_dllarg *a)   /* (rclsid, punkOuter, riid, ppv): Initialize later */
{
    if (argc < 4) return (vb_i32)0x80070057;
    ImgList l;
    imlo_out(&a[3], imlo_new(iml_new(l)));
    return 0;
}
static vb_i64 c_HIMAGELIST_QueryInterface(vb_i32 argc, vb_dllarg *a)   /* (himl, riid, ppv) */
{
    if (argc < 3 || !iml_of((vb_i32)A(&a[0]))) return (vb_i32)0x80070057;
    imlo_out(&a[2], imlo_new((vb_i32)A(&a[0])));
    return 0;
}
/* the vtable of IImageList / IImageList2 of such an object (vb_com_vtthis, vb_ownif of dx.inc: x.Initialize ... whose
   parameters only a Declare can pass): its handle's ImageList_* procedures */
struct ImlItf { void *const *vtbl; vb_i32 h; };
static vb_i64 imlv_call(vb_apiext f, std::initializer_list<vb_i64> v)
{
    vb_dllarg d[8]; int k = 0;
    for (vb_i64 x : v) { memset(&d[k], 0, sizeof d[k]); d[k].kind = VBD_INT; d[k].i = x; k++; }
    return f(k, d);
}
#define IMLV_H(t) (((ImlItf *)(t))->h)
static vb_i32 imlv_qi(void *t, const void *riid, void **pv) { (void)riid; if (pv) *pv = t; return 0; }
static vb_u32 imlv_ref(void *t) { (void)t; return 1; }
static vb_i32 imlv_Add(void *t, vb_i64 bm, vb_i64 mask, vb_i32 *pi) { vb_i64 r = imlv_call(c_ImageList_Add, { IMLV_H(t), bm, mask }); if (pi) *pi = (vb_i32)r; return r < 0 ? (vb_i32)0x80004005 : 0; }
static vb_i32 imlv_ReplaceIcon(void *t, vb_i64 i, vb_i64 hi, vb_i32 *pi) { vb_i64 r = imlv_call(c_ImageList_ReplaceIcon, { IMLV_H(t), i, hi }); if (pi) *pi = (vb_i32)r; return r < 0 ? (vb_i32)0x80004005 : 0; }
static vb_i32 imlv_SetOverlayImage(void *t, vb_i64 i, vb_i64 ov) { imlv_call(c_ImageList_SetOverlayImage, { IMLV_H(t), i, ov }); return 0; }
static vb_i32 imlv_Replace(void *t, vb_i64 i, vb_i64 bm, vb_i64 mask) { return imlv_call(c_ImageList_Replace, { IMLV_H(t), i, bm, mask }) ? 0 : (vb_i32)0x80004005; }
static vb_i32 imlv_AddMasked(void *t, vb_i64 bm, vb_i64 cr, vb_i32 *pi) { vb_i64 r = imlv_call(c_ImageList_AddMasked, { IMLV_H(t), bm, cr }); if (pi) *pi = (vb_i32)r; return r < 0 ? (vb_i32)0x80004005 : 0; }
static vb_i32 imlv_Draw(void *t, const vb_i32 *p) { if (!p) return (vb_i32)0x80004003; iml_draw(IMLV_H(t), p[2], p[3], p[4], p[5], p[6], p[7], (vb_u32)p[10], (vb_u32)p[12]); return 0; }
static vb_i32 imlv_Remove(void *t, vb_i64 i) { imlv_call(c_ImageList_Remove, { IMLV_H(t), i }); return 0; }
static vb_i32 imlv_GetIcon(void *t, vb_i64 i, vb_i64 fl, vb_i32 *ph) { vb_i64 r = imlv_call(c_ImageList_GetIcon, { IMLV_H(t), i, fl }); if (ph) *ph = (vb_i32)r; return r ? 0 : (vb_i32)0x80004005; }
static vb_i32 imlv_GetImageInfo(void *t, vb_i64 i, vb_i32 *p)
{
    ImgList *l = iml_of(IMLV_H(t));
    if (!l || !p || i < 0 || i >= (vb_i64)l->imgs.size()) return (vb_i32)0x80070057;
    memset(p, 0, 32); p[4] = (vb_i32)i * l->cx; p[6] = ((vb_i32)i + 1) * l->cx; p[7] = l->cy;
    return 0;
}
static vb_i32 imlv_GetImageRect(void *t, vb_i64 i, vb_i32 *p)
{
    ImgList *l = iml_of(IMLV_H(t));
    if (!l || !p || i < 0 || i >= (vb_i64)l->imgs.size()) return (vb_i32)0x80070057;
    p[0] = (vb_i32)i * l->cx; p[1] = 0; p[2] = ((vb_i32)i + 1) * l->cx; p[3] = l->cy;
    return 0;
}
static vb_i32 imlv_GetIconSize(void *t, vb_i32 *cx, vb_i32 *cy) { ImgList *l = iml_of(IMLV_H(t)); if (!l) return (vb_i32)0x80004005; if (cx) *cx = l->cx; if (cy) *cy = l->cy; return 0; }
static vb_i32 imlv_SetIconSize(void *t, vb_i64 cx, vb_i64 cy) { imlv_call(c_ImageList_SetIconSize, { IMLV_H(t), cx, cy }); return 0; }
static vb_i32 imlv_GetImageCount(void *t, vb_i32 *n) { ImgList *l = iml_of(IMLV_H(t)); if (n) *n = l ? (vb_i32)l->imgs.size() : 0; return 0; }
static vb_i32 imlv_SetImageCount(void *t, vb_i64 n) { imlv_call(c_ImageList_SetImageCount, { IMLV_H(t), n }); return 0; }
static vb_i32 imlv_SetBkColor(void *t, vb_i64 c, vb_i32 *old) { vb_i64 r = imlv_call(c_ImageList_SetBkColor, { IMLV_H(t), c }); if (old) *old = (vb_i32)r; return 0; }
static vb_i32 imlv_GetBkColor(void *t, vb_i32 *c) { ImgList *l = iml_of(IMLV_H(t)); if (c) *c = l ? (vb_i32)l->bk : -1; return 0; }
static vb_i32 imlv_ok(void *t) { (void)t; return 0; }
static vb_i32 imlv_notimpl(void *t) { (void)t; return (vb_i32)0x80004001; }
static vb_i32 imlv_GetItemFlags(void *t, vb_i64 i, vb_u32 *f) { (void)t; (void)i; if (f) *f = 0; return 0; }
static vb_i32 imlv_GetOverlayImage(void *t, vb_i64 ov, vb_i32 *pi)
{
    ImgList *l = iml_of(IMLV_H(t));
    if (pi) *pi = l && ov > 0 && ov < 16 && l->overlay[ov] > 0 ? l->overlay[ov] - 1 : -1;
    return 0;
}
static vb_i32 imlv_Resize(void *t, vb_i64 cx, vb_i64 cy) { return imlv_SetIconSize(t, cx, cy); }
static vb_i32 imlv_GetOriginalSize(void *t, vb_i64 i, vb_i64 fl, vb_i32 *cx, vb_i32 *cy) { (void)i; (void)fl; return imlv_GetIconSize(t, cx, cy); }
static vb_i32 imlv_Initialize(void *t, vb_i64 cx, vb_i64 cy, vb_i64 fl, vb_i64 n0, vb_i64 grow)
{
    (void)n0; (void)grow;
    ImgList *l = iml_of(IMLV_H(t));
    if (!l) return (vb_i32)0x80004005;
    l->cx = std::max(1, (int)cx); l->cy = std::max(1, (int)cy); l->flags = (vb_u32)fl; l->imgs.clear();
    return 0;
}
static vb_i32 imlv_Replace2(void *t, vb_i64 i, vb_i64 bm, vb_i64 mask, void *unk, vb_i64 fl) { (void)unk; (void)fl; return imlv_Replace(t, i, bm, mask); }
static void *const imlv_vtbl[] = {
    (void *)imlv_qi, (void *)imlv_ref, (void *)imlv_ref,
    (void *)imlv_Add, (void *)imlv_ReplaceIcon, (void *)imlv_SetOverlayImage, (void *)imlv_Replace, (void *)imlv_AddMasked,
    (void *)imlv_Draw, (void *)imlv_Remove, (void *)imlv_GetIcon, (void *)imlv_GetImageInfo, (void *)imlv_notimpl /* Copy */,
    (void *)imlv_notimpl /* Merge */, (void *)imlv_notimpl /* Clone */, (void *)imlv_GetImageRect, (void *)imlv_GetIconSize,
    (void *)imlv_SetIconSize, (void *)imlv_GetImageCount, (void *)imlv_SetImageCount, (void *)imlv_SetBkColor,
    (void *)imlv_GetBkColor, (void *)imlv_ok /* BeginDrag */, (void *)imlv_ok /* EndDrag */, (void *)imlv_ok /* DragEnter */,
    (void *)imlv_ok /* DragLeave */, (void *)imlv_ok /* DragMove */, (void *)imlv_ok /* SetDragCursorImage */,
    (void *)imlv_ok /* DragShowNolock */, (void *)imlv_notimpl /* GetDragImage */, (void *)imlv_GetItemFlags,
    (void *)imlv_GetOverlayImage,
    (void *)imlv_Resize, (void *)imlv_GetOriginalSize, (void *)imlv_ok /* SetOriginalSize */, (void *)imlv_ok /* SetCallback */,
    (void *)imlv_notimpl /* GetCallback */, (void *)imlv_ok /* ForceImagePresent */, (void *)imlv_ok /* DiscardImages */,
    (void *)imlv_ok /* PreloadImages */, (void *)imlv_notimpl /* GetStatistics */, (void *)imlv_Initialize,
    (void *)imlv_Replace2, (void *)imlv_notimpl /* ReplaceFromImageList */,
};
static std::map<vb_i32, ImlItf *> imlv_itfs;
static void *imlo_iface(vbobj o)                 /* (dx.inc's vb_ownif: the interface of such an object, by its handle) */
{
    o = vb_oid(o);
    if (!o || o->cls != &CLS_IML) return nullptr;
    vb_i32 h = imlo_h(o);
    ImlItf *&p = imlv_itfs[h];
    if (!p) { p = new ImlItf; p->vtbl = imlv_vtbl; p->h = h; }
    return p;
}
static vbvar imlo_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind;
    *found = 1;
    vb_i32 h = imlo_h(o);
    ImgList *l = iml_of(h);
    std::string n = lower(name);
    auto L = [&](int i) -> vb_i64 { return i < argc ? (vb_i64)vb_v2l(argv[i]) : 0; };
    auto put = [&](int i, vb_i64 v) { if (i < argc) vb_vset(&argv[i], vb_v_l((vb_i32)v)); };
    auto call = [&](vb_apiext f, std::initializer_list<vb_i64> v) -> vb_i64 {
        vb_dllarg d[8]; int k = 0;
        for (vb_i64 x : v) { memset(&d[k], 0, sizeof d[k]); d[k].kind = VBD_INT; d[k].i = x; k++; }
        return f(k, d);
    };
    if (!l) { vb_raise(5); return vb_v_empty(); }
    if (n == "add") { put(2, call(c_ImageList_Add, { h, L(0), L(1) })); return vb_v_l(0); }
    if (n == "addmasked") { put(2, call(c_ImageList_AddMasked, { h, L(0), L(1) })); return vb_v_l(0); }
    if (n == "replaceicon") { put(2, call(c_ImageList_ReplaceIcon, { h, L(0), L(1) })); return vb_v_l(0); }
    if (n == "replace") { call(c_ImageList_Replace, { h, L(0), L(1), L(2) }); return vb_v_l(0); }
    if (n == "setoverlayimage") { call(c_ImageList_SetOverlayImage, { h, L(0), L(1) }); return vb_v_l(0); }
    if (n == "remove") { call(c_ImageList_Remove, { h, L(0) }); return vb_v_l(0); }
    if (n == "geticon") { put(2, call(c_ImageList_GetIcon, { h, L(0), L(1) })); return vb_v_l(0); }
    if (n == "geticonsize") { put(0, l->cx); put(1, l->cy); return vb_v_l(0); }
    if (n == "seticonsize") { call(c_ImageList_SetIconSize, { h, L(0), L(1) }); return vb_v_l(0); }
    if (n == "getimagecount") { put(0, (vb_i64)l->imgs.size()); return vb_v_l(0); }
    if (n == "setimagecount") { call(c_ImageList_SetImageCount, { h, L(0) }); return vb_v_l(0); }
    if (n == "setbkcolor") { put(1, call(c_ImageList_SetBkColor, { h, L(0) })); return vb_v_l(0); }
    if (n == "getbkcolor") { put(0, (vb_i32)l->bk); return vb_v_l(0); }
    if (n == "getoverlayimage") {               /* (iOverlay, piIndex) */
        int ov = (int)L(0);
        put(1, ov > 0 && ov < 16 && l->overlay[ov] > 0 ? l->overlay[ov] - 1 : -1);
        return vb_v_l(0);
    }
    if (n == "initialize") {                    /* IImageList2: (cx, cy, flags, cInitial, cGrow) */
        l->cx = std::max(1, (int)L(0)); l->cy = std::max(1, (int)L(1)); l->flags = (vb_u32)L(2); l->imgs.clear();
        return vb_v_l(0);
    }
    if (n == "resize") { call(c_ImageList_SetIconSize, { h, L(0), L(1) }); return vb_v_l(0); }
    if (n == "getitemflags") { put(1, 0); return vb_v_l(0); }
    if ((n == "draw" || n == "getimagerect" || n == "getimageinfo") && argc > 0 && argv[0].vt == VT_RECORD && argv[0].u.rec) {
        vb_i32 *p = (vb_i32 *)vb_rec_data(argv[0].u.rec);
        if (n == "draw") { iml_draw(h, p[2], p[3], p[4], p[5], p[6], p[7], (vb_u32)p[10], (vb_u32)p[12]); return vb_v_l(0); }
        return vb_v_l(0);
    }
    if (argc > 1 && argv[argc - 1].vt == VT_RECORD && argv[argc - 1].u.rec && (n == "getimagerect" || n == "getimageinfo")) {
        vb_i32 *p = (vb_i32 *)vb_rec_data(argv[argc - 1].u.rec);
        int i = (int)L(0);
        if (i < 0 || i >= (int)l->imgs.size()) return vb_v_l((vb_i32)0x80070057);
        if (n == "getimagerect") { p[0] = 0; p[1] = 0; p[2] = l->cx; p[3] = l->cy; }
        else { p[0] = 0; p[1] = 0; p[4] = i * l->cx; p[5] = 0; p[6] = (i + 1) * l->cx; p[7] = l->cy; }   /* (no bitmaps) */
        return vb_v_l(0);
    }
    *found = 0;
    return vb_v_empty();
}
#endif

/* ---------------------------------------------------------------- subclassing
 * The window of a form or a control whose procedure the program set (SetWindowLong GWL_WNDPROC with AddressOf) or
 * that has subclass procedures (SetWindowSubclass, comctl32 #410: the newest is called first, DefSubclassProc goes to
 * the one before it, then to the window procedure) gets the messages of Windows: those of the events of the widget
 * (the mouse, the keys, the wheel, WM_SIZE, WM_MOVE, the focus, WM_CLOSE, WM_CONTEXTMENU, WM_MOUSELEAVE of
 * TrackMouseEvent, WM_GETMINMAXINFO) and those that SendMessage / PostMessage send it. The original procedure (the
 * window's own: CallWindowProc of the number GetWindowLong gave, DefSubclassProc at the end) lets the event go on to
 * the form or control, or does what SendMessage does; an input message the program's procedure keeps (it does not call
 * them) does not reach the form. The windows of a class of the program (winapi_wnd.inc) have their chain too. */
struct SubEnt { vb_i64 proc = 0; vb_i64 id = 0; vb_i32 ref = 0; };
struct SubWin { std::vector<SubEnt> chain; bool filter = false, track = false; };
struct SubFrame { vb_i32 h; vb_u32 msg; vb_i64 wp, lp; int level; int src; bool passed, wndproc_done; vb_dllarg *lpa; bool inbase; };
static std::map<vb_i32, SubWin> subwins;
static std::vector<SubFrame *> subframes;
static bool sub_callorig(vb_i64 proc, vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, vb_i64 *r);
/* GWL_WNDPROC of a form / control before the program sets one: on Linux a number of its own (0x7FFDxxxx); on
   Windows a real procedure (vb_addressof_n), which CallWindowProc of machine code (ssc_Subclass's thunk) can call */
static vb_i32 orig_cb(vb_i32 argc, vb_i32 *argv)
{
    vb_i64 r = 0;
    if (getenv("VBRT_TRACE")) fprintf(stderr, "orig %08x msg %x\n", argc > 0 ? argv[0] : 0, argc > 1 ? argv[1] : 0);
    if (argc >= 4) sub_callorig(-1, argv[0], (vb_u32)argv[1], argv[2], argv[3], &r);
    return (vb_i32)r;
}
static vb_i64 orig_token(vb_i32 h)
{
#ifdef _WIN32
    (void)h;
    static vb_i32 t = vb_addressof_n(orig_cb, 4);
    return t;
#else
    return (vb_i32)(0x7FFD0000 | (h & 0xFFFF));
#endif
}
static vb_i64 wndproc_of(vb_i32 h)                   /* the GWL_WNDPROC the program set (an AddressOf), or 0 */
{
    auto it = wlongs.find(h);
    if (it == wlongs.end()) return 0;
    auto p = it->second.find(-4);
    return p != it->second.end() && vb_callback_ok(p->second) && p->second != orig_token(h) ? p->second : 0;
}
/* Paul Caton's cSuperClass (2002; SimplyVBUnit's SuperClass, the owner-drawn list of its runner): GWL_WNDPROC is the
 * machine code of x86 it writes into a Byte array of the class - WNDPROC_FILTERED (the owner's address at 31, the call
 * of the procedure before it at 62, then for each message "cmp eax, msg / je" to the code of Before (8) or After (70))
 * or WNDPROC_ALL (the owner at 43, the procedure before it at 19, After for each message). The runtime reads that code
 * and does what it does: the owner's ISuperClass_Before (lHandled, lReturn ...) / ISuperClass_After (lReturn ...) */
struct CatonThunk { bool all = false; vb_i32 owner = 0; vb_i64 prev = 0; std::vector<std::pair<vb_u32, bool>> msgs; };
static bool caton_parse(vb_i64 v, CatonThunk *t)
{
    if (!v || vb_callback_ok(v)) return false;
    const unsigned char *b = (const unsigned char *)vb_ptr_try(v, 62);
    if (!b) return false;
    static const unsigned char F[] = { 0x55, 0x8B, 0xEC, 0x83, 0xC4, 0xF8, 0xEB, 0x6A };
    static const unsigned char AL[] = { 0x55, 0x8B, 0xEC, 0x83, 0xC4, 0xFC, 0xFF, 0x75, 0x14 };
    auto rd = [](const unsigned char *p) { vb_i32 x; memcpy(&x, p, 4); return x; };
    if (!memcmp(b, AL, sizeof AL)) {
        if (t) { t->all = true; t->owner = rd(b + 43); t->prev = (vb_i32)((vb_u32)rd(b + 19) + (vb_u32)v + 23u); }
        return true;
    }
    if (memcmp(b, F, sizeof F)) return false;
    int n = 0;                                  /* the messages: 11 bytes each after the 127 of WNDPROC_FILTERED */
    const unsigned char *m;
    while ((m = (const unsigned char *)vb_ptr_try(v, 127 + 11 * (n + 1))) && m[127 + 11 * n] == 0x3D) n++;
    if (!(m = (const unsigned char *)vb_ptr_try(v, 127 + 11 * n + 1)) || m[127 + 11 * n] != 0xE8) return false;
    if (t) {
        t->all = false; t->owner = rd(m + 31); t->prev = (vb_i32)((vb_u32)rd(m + 62) + (vb_u32)v + 66u);
        for (int i = 0; i < n; i++) {
            const unsigned char *e = m + 127 + 11 * i;
            vb_i32 target = 127 + 11 * i + 11 + rd(e + 7);
            t->msgs.push_back({ (vb_u32)rd(e + 1), target == 8 });
        }
    }
    return true;
}
static bool caton_of(vb_i32 h, CatonThunk *t)
{
    auto it = wlongs.find(h);
    if (it == wlongs.end()) return false;
    auto p = it->second.find(-4);
    return p != it->second.end() && p->second != orig_token(h) && caton_parse(p->second, t);
}
static vb_i64 sub_base(SubFrame *f);
static vb_i64 caton_run(const CatonThunk &t, SubFrame *f)
{
    auto prev = [&]() -> vb_i64 {               /* the procedure before it: the window's own, or the program's */
        if (t.prev != orig_token(f->h) && vb_callback_ok(t.prev)) {
            vb_i32 args[4] = { f->h, (vb_i32)f->msg, (vb_i32)f->wp, (vb_i32)f->lp };
            return vb_callback(t.prev, 4, args);
        }
        return sub_base(f);
    };
    int how = t.all ? 2 : 0;                    /* 1 Before, 2 After */
    for (auto &e : t.msgs) if (e.first == f->msg) { how = e.second ? 1 : 2; break; }
    vbobj o = how ? (vbobj)vb_ptr_try(t.owner, (vb_i32)sizeof(vbobjh)) : nullptr;
    if (!o) return prev();
    vb_i32 mk = vb_mark();
    vb_i64 r = 0;
    if (how == 1) {
        vbvar av[6] = { vb_v_l(0), vb_v_l(0), vb_v_l(f->h), vb_v_l((vb_i32)f->msg), vb_v_l((vb_i32)f->wp), vb_v_l((vb_i32)f->lp) };
        vbvar x = vb_late_o(o, "isuperclass.before", VBM_METHOD, 6, av);
        vb_vfree(&x);
        bool handled = !vb_errpend && vb_v2l(av[0]) != 0;
        r = vb_errpend ? 0 : vb_v2l(av[1]);
        for (vbvar &v : av) vb_vfree(&v);
        if (vb_errpend) vb_unhandled();
        vb_release(mk);
        return handled ? r : prev();
    }
    r = prev();
    vbvar av[5] = { vb_v_l((vb_i32)r), vb_v_l(f->h), vb_v_l((vb_i32)f->msg), vb_v_l((vb_i32)f->wp), vb_v_l((vb_i32)f->lp) };
    vbvar x = vb_late_o(o, "isuperclass.after", VBM_METHOD, 5, av);
    vb_vfree(&x);
    if (!vb_errpend) r = vb_v2l(av[0]);
    for (vbvar &v : av) vb_vfree(&v);
    if (vb_errpend) vb_unhandled();
    vb_release(mk);
    return r;
}
static bool sub_hooked(vb_i32 h)
{
    auto it = subwins.find(h);
    return (it != subwins.end() && !it->second.chain.empty()) || wndproc_of(h) || caton_of(h, nullptr);
}
static bool sys_input(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, vb_i64 *r);   /* (winapi_ctl.inc: trackbar.inc) */
static vb_i64 sub_base(SubFrame *f)
{
    if (f->src == 0) {
        /* a trackbar of CreateWindowEx: its default procedure does it now, inside the chain, as comctl32's (Krool's
           Slider raises MouseDown after it: the position already moved); the event of Qt stops here */
        vb_i64 r;
        if (sys_input(f->h, f->msg, f->wp, f->lp, &r)) { f->passed = false; return r; }
        f->passed = true; return 0;             /* an event: it goes on to the form / control */
    }
    if (f->src == 2) {                                  /* a window of a class of the program: its own procedure */
        ApiWnd *w = apiwnd(f->h);
        if (!w || !w->proc) return 0;
        vb_i32 args[4] = { f->h, (vb_i32)f->msg, (vb_i32)f->wp, (vb_i32)f->lp };
        return vb_callback(w->proc, 4, args);
    }
    vb_dllarg l = { VBD_INT, f->lp, 0, nullptr, nullptr };
    f->inbase = true;                           /* (the events it causes - close() of WM_CLOSE - are its own) */
    vb_i64 r = send_message(f->h, f->msg, f->wp, f->lpa && f->lpa->kind != VBD_INT ? f->lpa : &l);
    f->inbase = false;
    return r;
}
static vb_i64 sub_next(SubFrame *f)
{
    auto it = subwins.find(f->h);
    if (it != subwins.end() && f->level >= 0 && f->level < (int)it->second.chain.size()) {
        SubEnt e = it->second.chain[(size_t)f->level];
        f->level--;
        vb_i32 args[6] = { f->h, (vb_i32)f->msg, (vb_i32)f->wp, (vb_i32)f->lp, (vb_i32)e.id, e.ref };
        return vb_callback(e.proc, 6, args);
    }
    f->level = -1;
    if (f->src != 2 && !f->wndproc_done) {
        CatonThunk ct;
        if (caton_of(f->h, &ct)) { f->wndproc_done = true; return caton_run(ct, f); }
    }
    vb_i64 wp = f->src == 2 ? 0 : wndproc_of(f->h);
    if (wp && !f->wndproc_done) {
        f->wndproc_done = true;
        vb_i32 args[4] = { f->h, (vb_i32)f->msg, (vb_i32)f->wp, (vb_i32)f->lp };
        return vb_callback(wp, 4, args);
    }
    return sub_base(f);
}
static vb_i64 sub_dispatch(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, int src, vb_dllarg *lpa, bool *passed)
{
    auto it = subwins.find(h);
    SubFrame f = { h, msg, wp, lp, it != subwins.end() ? (int)it->second.chain.size() - 1 : -1, src, false, false, lpa, false };
    subframes.push_back(&f);
    vb_i64 r = sub_next(&f);
    subframes.pop_back();
    if (passed) *passed = f.passed;
    return r;
}
static SubFrame *sub_frame(vb_i32 h)
{
    for (auto it = subframes.rbegin(); it != subframes.rend(); ++it) if ((*it)->h == h) return *it;
    return nullptr;
}
/* SendMessage (winapi_gui.inc) to a subclassed window: through its chain */
static bool sub_send(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa, vb_i64 *r)
{
    if (subwins.empty() && wlongs.empty()) return false;
    if (!sub_hooked(h)) return false;
    SubFrame *f = sub_frame(h);
    if (f && f->src == 1 && f->level < 0 && f->msg == msg && f->wndproc_done) return false;   /* (the original's own) */
    /* a ByVal String in lParam: its ANSI copy belongs to this call (the procedures of the chain make others) */
    std::string keep;
    vb_dllarg sl;
    if (lpa && lpa->kind == VBD_STR) {
        const char *t = vb_dllarg_str(lpa);
        keep = t ? t : "";
        sl = *lpa; sl.kind = VBD_PTR; sl.p = (void *)keep.c_str();
        lpa = &sl;
    }
    *r = sub_dispatch(h, msg, wp, lpa ? (lpa->kind == VBD_PTR ? (vb_i64)vb_varptr(lpa->p, 1) : A(lpa)) : 0, 1, lpa, nullptr);
    return true;
}
/* a message of a window of a class of the program (ApiWnd::send) with subclass procedures */
static bool sub_api(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, vb_i64 *r)
{
    auto it = subwins.find(h);
    if (it == subwins.end() || it->second.chain.empty()) return false;
    SubFrame *f = sub_frame(h);
    if (f && f->src == 2 && f->level < 0 && f->msg == msg) return false;   /* (its own procedure, from sub_base) */
    *r = sub_dispatch(h, msg, wp, lp, 2, nullptr, nullptr);
    return true;
}
static vb_i32 mk_lp(int lo, int hi) { return (vb_i32)((vb_u32)(lo & 0xFFFF) | ((vb_u32)(hi & 0xFFFF) << 16)); }
static vb_i32 mouse_wp(Qt::MouseButtons b, Qt::KeyboardModifiers m)
{
    return (b & Qt::LeftButton ? 1 : 0) | (b & Qt::RightButton ? 2 : 0) | (m & Qt::ShiftModifier ? 4 : 0) |
           (m & Qt::ControlModifier ? 8 : 0) | (b & Qt::MiddleButton ? 0x10 : 0);
}
static void sub_minmax(vb_i32 h, QWidget *w);
class SubFilter : public QObject {
public:
    explicit SubFilter(QObject *p) : QObject(p) { focus_track(); }
    bool eventFilter(QObject *o, QEvent *e) override
    {
        QWidget *w = qobject_cast<QWidget *>(o);
        if (!w) return false;
        QVariant fv = w->property("lbsubfocus");
        if (fv.isValid()) {                     /* the canvas of a UserControl: its focus is the UserControl's */
            if (e->type() != QEvent::FocusIn && e->type() != QEvent::FocusOut) return false;
            vb_i32 fh = fv.toInt();
            if (!sub_hooked(fh)) return false;
            bool in = e->type() == QEvent::FocusIn, p = true;
            sub_dispatch(fh, in ? 7 : 8, in ? focus_from() : focus_to(), 0, 0, nullptr, &p);
            return false;
        }
        QVariant hv = w->property("vbhwnd");
        if (!hv.isValid()) hv = w->property("lbsubhwnd");   /* (the control of Qt in a window of CreateWindowEx) */
        if (!hv.isValid()) return false;
        vb_i32 h = hv.toInt();
        if (!sub_hooked(h)) return false;
        auto send = [&](vb_u32 msg, vb_i64 wp, vb_i64 lp) {
            for (SubFrame *f : subframes) if (f->h == h && f->inbase && f->msg == msg) return true;   /* (the original's own) */
            bool p = true; sub_dispatch(h, msg, wp, lp, 0, nullptr, &p); return p;
        };
        switch (e->type()) {
        case QEvent::MouseMove: {
            auto *m = static_cast<QMouseEvent *>(e);
            return !send(0x200, mouse_wp(m->buttons(), m->modifiers()), mk_lp((int)ev_pos(m).x(), (int)ev_pos(m).y()));
        }
        case QEvent::MouseButtonPress: case QEvent::MouseButtonRelease: case QEvent::MouseButtonDblClick: {
            auto *m = static_cast<QMouseEvent *>(e);
            int b = m->button() == Qt::RightButton ? 3 : m->button() == Qt::MiddleButton ? 6 : 0;
            int k = e->type() == QEvent::MouseButtonPress ? 0 : e->type() == QEvent::MouseButtonRelease ? 1 : 2;
            Qt::MouseButtons bs = m->buttons(); if (k != 1) bs |= m->button();
            return !send(0x201 + b + k, mouse_wp(bs, m->modifiers()), mk_lp((int)ev_pos(m).x(), (int)ev_pos(m).y()));
        }
        case QEvent::Wheel: {
            auto *m = static_cast<QWheelEvent *>(e);
            QPoint gp = m->globalPosition().toPoint();
            bool horiz = m->angleDelta().x() != 0 && m->angleDelta().y() == 0;
            int d = horiz ? m->angleDelta().x() : m->angleDelta().y();
            return !send(horiz ? 0x20E : 0x20A, mk_lp(mouse_wp(m->buttons(), m->modifiers()), d), mk_lp(gp.x(), gp.y()));
        }
        case QEvent::KeyPress: case QEvent::KeyRelease: {
            auto *k = static_cast<QKeyEvent *>(e);
            int vk = vk_of_qt(k->key(), k->text());
            if (vk <= 0 || vk > 255) return false;
            bool down = e->type() == QEvent::KeyPress, alt = k->modifiers() & Qt::AltModifier;
            vb_i32 lp = 1 | ((k->nativeScanCode() & 0xFF) << 16) | (down ? 0 : (int)0xC0000000) | (k->isAutoRepeat() ? 0x40000000 : 0);
            bool go = send(alt ? (down ? 0x104 : 0x105) : (down ? 0x100 : 0x101), vk, lp);
            if (down && go && !k->text().isEmpty() && k->text()[0].unicode() >= 8) {
                vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(k->text().left(1)), &an);
                int ch = an ? (unsigned char)t[0] : 0; vb_release(mk);
                if (ch) go = send(alt ? 0x106 : 0x102, ch, lp);   /* WM_CHAR */
            }
            return !go;
        }
        case QEvent::Resize: {
            auto *r = static_cast<QResizeEvent *>(e);
            QWidget *t = w->window();
            send(5, w->isWindow() && t->isMaximized() ? 2 : 0, mk_lp(r->size().width(), r->size().height()));
            return false;
        }
        case QEvent::Move: if (w->isWindow()) send(3, 0, mk_lp(w->geometry().x(), w->geometry().y())); return false;
        case QEvent::WindowStateChange:
            if (w->isWindow() && w->isMinimized()) send(5, 1, 0);
            return false;
        case QEvent::WindowActivate: case QEvent::WindowDeactivate:
            if (w->isWindow()) {                /* WM_ACTIVATE (WA_ACTIVE 1, WA_INACTIVE 0), WM_ACTIVATEAPP */
                bool on = e->type() == QEvent::WindowActivate;
                send(0x1C, on ? 1 : 0, 0);
                send(6, on ? 1 : 0, 0);
            }
            return false;
        case QEvent::FocusIn: send(7, focus_from(), 0); return false;
        case QEvent::FocusOut: send(8, focus_to(), 0); return false;
        case QEvent::Show: if (w->isWindow()) sub_minmax(h, w); send(0x18, 1, 0); return false;
        case QEvent::Hide: send(0x18, 0, 0); return false;
        case QEvent::Close:
            if (!send(0x10, 0, 0)) { e->ignore(); return true; }
            return false;
        case QEvent::Leave: {
            auto it = subwins.find(h);
            if (it != subwins.end() && it->second.track) { it->second.track = false; send(0x2A3, 0, 0); }
            return false;
        }
        case QEvent::ContextMenu: {
            auto *c = static_cast<QContextMenuEvent *>(e);
            return !send(0x7B, h, mk_lp(c->globalPos().x(), c->globalPos().y()));
        }
        default: return false;
        }
    }
};
static SubFilter *sub_filter_obj;
#ifdef _WIN32
/* (Phase 36) the messages that Windows' own DLLs post to the window of a form or a control whose procedure the program
   set (WSAAsyncSelect of ws2_32, the callback message of an icon of the tray ...: WM_USER and above, not the registered
   ones): Qt's window procedure would drop them; they go through the program's chain, as on Windows */
#include <QAbstractNativeEventFilter>
struct SubNativeFilter : QAbstractNativeEventFilter {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *result) override
#else
    bool nativeEventFilter(const QByteArray &type, void *message, long *result) override
#endif
    {
        (void)type;
        struct Msg { void *hwnd; unsigned message; uintptr_t wParam; intptr_t lParam; };   /* (MSG of windows.h) */
        const Msg *m = (const Msg *)message;
        if (!m || m->message < 0x400 || m->message >= 0xC000 || !m->hwnd) return false;    /* WM_USER ... */
        vb_i32 h = (vb_i32)(intptr_t)m->hwnd;
        if (!sub_hooked(h) || !widget_of_hwnd(h)) return false;
        vb_i64 r = sub_dispatch(h, m->message, (vb_i64)m->wParam, (vb_i64)m->lParam, 1, nullptr, nullptr);
        if (vb_errpend) vb_unhandled();
        if (result) *result = (decltype(+*result))r;
        return true;
    }
};
static SubNativeFilter *sub_native_obj;
#endif
static void sub_watch(vb_i32 h)
{
    QWidget *w = widget_of_hwnd(h);
    if (!w || apiwnd(h)) return;                /* (a window of a class of the program: ApiWnd::send) */
    SubWin &s = subwins[h];
    if (s.filter) return;
    if (!sub_filter_obj) sub_filter_obj = new SubFilter(app);
#ifdef _WIN32
    if (!sub_native_obj) { sub_native_obj = new SubNativeFilter; app->installNativeEventFilter(sub_native_obj); }
#endif
    w->installEventFilter(sub_filter_obj);
    w->setMouseTracking(true);
    /* (20.20) a window of CreateWindowEx (an Edit ...): its control of Qt gets the keys and the mouse - its messages
       go to the window's procedures too (fafalone's ucShellBrowse: Enter in the search box starts the search) */
    if (w->property("lbsyswnd").toBool() && w->focusProxy()) {
        QWidget *in = w->focusProxy();
        in->setProperty("lbsubhwnd", h);
        in->installEventFilter(sub_filter_obj);
        in->setMouseTracking(true);
    }
    /* a UserControl: the focus is on its canvas (no constituent controls) - WM_SETFOCUS / WM_KILLFOCUS of its hWnd
       come from there, as on Windows its window gets them (Krool's VBCCR controls give the focus on to their window of
       CreateWindowEx then: its keys) */
    QVariant uv = w->property("vbuctl");
    if (uv.isValid()) {
        FormState *us = fstate((vbobj)(quintptr)uv.toULongLong());
        if (us && us->canvas && us->canvas != w) { us->canvas->setProperty("lbsubfocus", h); us->canvas->installEventFilter(sub_filter_obj); }
    }
    s.filter = true;
    if (w->isWindow() && w->isVisible()) sub_minmax(h, w);
}
/* WM_GETMINMAXINFO: MINMAXINFO (ptReserved, ptMaxSize, ptMaxPosition, ptMinTrackSize, ptMaxTrackSize) - the sizes
   of the whole window the program allows */
static void sub_minmax(vb_i32 h, QWidget *w)
{
    static vb_i32 mmi[10];
    QScreen *sc = QGuiApplication::primaryScreen();
    QRect av = sc ? sc->availableGeometry() : QRect(0, 0, 1024, 768);
    vb_i32 d[10] = { 0, 0, av.width(), av.height(), av.left(), av.top(), 112, 27, av.width() + 16, av.height() + 16 };
    memcpy(mmi, d, sizeof d);
    vb_i32 p = vb_varptr(mmi, (vb_i32)sizeof mmi);
    sub_dispatch(h, 0x24, 0, p, 0, nullptr, nullptr);
    int fw = w->frameGeometry().width() - w->width(), fh = w->frameGeometry().height() - w->height();
    if (mmi[6] != d[6] || mmi[7] != d[7]) w->setMinimumSize(std::max(0, mmi[6] - fw), std::max(0, mmi[7] - fh));
    if (mmi[8] != d[8] || mmi[9] != d[9]) w->setMaximumSize(std::max(1, mmi[8] - fw), std::max(1, mmi[9] - fh));
}
/* SetWindowLong(GWL_WNDPROC) of a form / control: winapi_gui.inc stores it; the messages come from here on */
static void sub_wndproc_set(vb_i32 h, vb_i32 v)
{
    if ((vb_callback_ok(v) || caton_parse(v, nullptr)) && v != orig_token(h)) sub_watch(h);
}
/* SetWindowSubclass(hWnd, pfnSubclass, uIdSubclass, dwRefData) */
static vb_i64 c_SetWindowSubclass(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    vb_i64 proc = A(&a[1]);
    if (!widget_of_hwnd(h) || !vb_callback_fn(proc)) return 0;
    SubWin &s = subwins[h];
    for (auto &e : s.chain) if (e.proc == proc && e.id == A(&a[2])) { e.ref = (vb_i32)A(&a[3]); return 1; }
    SubEnt e; e.proc = proc; e.id = A(&a[2]); e.ref = (vb_i32)A(&a[3]);
    s.chain.push_back(e);
    sub_watch(h);
    return 1;
}
static vb_i64 c_RemoveWindowSubclass(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    auto it = subwins.find((vb_i32)A(&a[0]));
    if (it == subwins.end()) return 0;
    auto &c = it->second.chain;
    for (size_t i = 0; i < c.size(); i++)
        if (c[i].proc == A(&a[1]) && c[i].id == A(&a[2])) {
            c.erase(c.begin() + (long)i);
            for (SubFrame *f : subframes) if (f->h == it->first && f->level >= (int)i) f->level--;   /* (a chain in a call) */
            return 1;
        }
    return 0;
}
static vb_i64 c_GetWindowSubclass(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    auto it = subwins.find((vb_i32)A(&a[0]));
    if (it == subwins.end()) return 0;
    for (auto &e : it->second.chain)
        if (e.proc == A(&a[1]) && e.id == A(&a[2])) {
            if (argc > 3) if (vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[3], 4)) *p = e.ref;
            return 1;
        }
    return 0;
}
/* DefSubclassProc(hWnd, uMsg, wParam, lParam): the procedure before this one */
static vb_i64 c_DefSubclassProc(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    SubFrame *f = sub_frame(h);
    if (!f) {                                   /* (outside a message: what SendMessage does) */
        vb_dllarg l = a[3];
        return send_message(h, (vb_u32)A(&a[1]), A(&a[2]), &l);
    }
    f->msg = (vb_u32)A(&a[1]); f->wp = A(&a[2]); f->lp = A(&a[3]);
    return sub_next(f);
}
/* CallWindowProc of the original procedure of a form / control (the number GetWindowLong gave before) */
static bool sub_callorig(vb_i64 proc, vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, vb_i64 *r)
{
    if (proc != -1 && ((vb_callback_ok(proc) && proc != orig_token(h)) || !widget_of_hwnd(h) || apiwnd(h))) return false;
    if (proc == -1 && (!widget_of_hwnd(h) || apiwnd(h))) return false;
    SubFrame *f = sub_frame(h);
    if (!f) { vb_dllarg l = { VBD_INT, lp, 0, nullptr, nullptr }; *r = send_message(h, msg, wp, &l); return true; }
    f->msg = msg; f->wp = wp; f->lp = lp;
    f->wndproc_done = true; f->level = -1;
    *r = sub_base(f);
    return true;
}
/* TrackMouseEvent(TRACKMOUSEEVENT: cbSize, dwFlags, hwndTrack, dwHoverTime): TME_LEAVE 2 - one WM_MOUSELEAVE */
static vb_i64 u_TrackMouseEvent(vb_i32 argc, vb_dllarg *a)
{
    const vb_i32 *t = argc ? (const vb_i32 *)vb_dllarg_ptr(&a[0], 16) : nullptr;
    if (!t) return 0;
    if (t[1] & 2) { subwins[t[2]].track = !(t[1] & (int)0x80000000); sub_watch(t[2]); }
    return 1;
}

/* ---------------------------------------------------------------- GDI+ (gdiplus): a subset of the flat API
 * Images and bitmaps (from a file, an HBITMAP, an HICON, memory; size, pixels, LockBits, HBITMAP / HICON of them,
 * saving with the encoders' CLSIDs), Graphics on a DC or an image (Clear, DrawImage in its forms, lines, rectangles,
 * ellipses, polygons, the quality settings), pens and solid brushes. The objects are handles of the runtime; a
 * Graphics of a DC draws on the DC's picture at once. Status: Ok 0, InvalidParameter 2, OutOfMemory 3,
 * GenericError 1, FileNotFound 10, UnknownImageFormat 13, NotImplemented 6 */
struct GpState { QTransform tr; QRectF clip; bool hasclip; };   /* a container of a Graphics (gdipx.inc) */
struct GpObj {
    int type = 0;                               /* 1 image, 2 graphics, 3 pen, 4 brush; 5.. gdipx.inc */
    QImage img;                                 /* an image: ARGB32 (premultiplied for drawing) */
    vb_i32 pixfmt = 0x26200A;                   /* PixelFormat32bppARGB */
    vb_i32 dc = 0, image = 0;                   /* a graphics: on a DC, or on an image */
    bool smooth = false, hq = false;            /* SmoothingMode, InterpolationMode */
    QColor color; float width = 1;              /* a pen / a brush */
    QTransform tr;
    std::vector<unsigned char> lockbuf;         /* LockBits: the program's copy */
    QRect lockrect; vb_i32 lockfmt = 0, lockmode = 0;
    /* gdipx.inc: image attributes, fonts, string formats, paths, textures, dashes, clipping, containers, effects */
    float cm[25] = {}; bool hascm = false, haskey = false; vb_u32 keylo = 0, keyhi = 0;
    QString name; QFont font; QStringList families; int sflags = 0, salign = 0, slalign = 0;
    QPainterPath path; bool newfig = true;
    QImage tex; QTransform btr; int dash = 0;
    QRectF clip; bool hasclip = false; std::vector<GpState> states;
    vb_u32 effect = 0; float radius = 0;
};
static std::map<vb_i32, GpObj> gpobjs;
static vb_i32 gp_next = 0x00600010;
static vb_i32 gp_new(const GpObj &o) { vb_i32 h = gp_next; gp_next += 4; gpobjs[h] = o; return h; }
static GpObj *gp_of(vb_i32 h, int type) { auto it = gpobjs.find(h); return it != gpobjs.end() && (!type || it->second.type == type) ? &it->second : nullptr; }
static void gp_out(vb_dllarg *a, vb_i32 v) { if (vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(a, 4)) *p = v; }
static QColor gp_argb(vb_u32 c) { return QColor((c >> 16) & 255, (c >> 8) & 255, c & 255, (c >> 24) & 255); }
static vb_i64 gp_Startup(vb_i32 argc, vb_dllarg *a)
{
    if (argc > 0) gp_out(&a[0], 0x00600001);   /* the token */
    if (argc > 2 && !(a[2].kind == VBD_INT && !a[2].i)) if (vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[2], 8)) { p[0] = 0; p[1] = 0; }
    return 0;
}
static vb_i64 gp_ok(vb_i32, vb_dllarg *) { return 0; }
static vb_i64 gp_img_ret(vb_dllarg *out, const QImage &img, vb_i32 fmt = 0x26200A)
{
    if (img.isNull()) return 1;
    GpObj o; o.type = 1; o.img = img.convertToFormat(QImage::Format_ARGB32); o.pixfmt = fmt;
    gp_out(out, gp_new(o));
    return 0;
}
static vb_i64 gp_LoadImageFromFile(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 2;
    QString f = lin_path(wstr_arg(&a[0]));
    if (!QFileInfo::exists(f)) return 3;        /* (GDI+ of Windows 7: OutOfMemory for a file that is not there) */
    QImage img(f);
    if (img.isNull()) return 13;
    return gp_img_ret(&a[1], img, img.hasAlphaChannel() ? 0x26200A : 0x22009);
}
/* GdipLoadImageFromStream(stream, image): a memory stream of the runtime (CreateStreamOnHGlobal / SHCreateMemStream) -
   the pictures of NinePatch, AlphaBlendImage, ucShellBrowse from arrays of bytes */
static vb_i64 gp_LoadImageFromStream(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 2;
    const unsigned char *p = nullptr; vb_i64 n = 0;
    if (!vb_memstm_bytes(&a[0], &p, &n)) return 2;
    QImage img;
    if (!p || n <= 0 || n > 0x7FFFFFFF || !img.loadFromData(p, (int)n)) return 13;   /* UnknownImageFormat */
    return gp_img_ret(&a[1], img, img.hasAlphaChannel() ? 0x26200A : 0x22009);
}
static vb_i64 gp_CreateBitmapFromHBITMAP(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 2;
    Gfx *g = bitmap_gfx((vb_i32)A(&a[0]));
    if (!g) return 2;
    return gp_img_ret(&a[2], g->img.convertToFormat(QImage::Format_RGB32), 0x22009);
}
static vb_i64 gp_CreateBitmapFromHICON(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 2;
    const QImage *img = icon_image((vb_i32)A(&a[0]));
    return img ? gp_img_ret(&a[1], *img) : 2;
}
/* GdipCreateBitmapFromScan0(width, height, stride, format, scan0, bitmap) */
static vb_i64 gp_CreateBitmapFromScan0(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 6) return 2;
    int w = (int)A(&a[0]), h = (int)A(&a[1]), stride = (int)A(&a[2]);
    vb_i32 fmt = (vb_i32)A(&a[3]);
    if (w <= 0 || h <= 0 || w > 32767 || h > 32767) return 2;
    QImage img(w, h, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    const unsigned char *src = (a[4].kind == VBD_INT && !a[4].i) ? nullptr : (const unsigned char *)vb_dllarg_ptr(&a[4], std::abs(stride) * h);
    if (src && stride) {
        int bpp = ((fmt >> 8) & 0xFF) / 8;
        for (int y = 0; y < h; y++) {
            const unsigned char *row = src + (size_t)y * stride;
            QRgb *line = (QRgb *)img.scanLine(y);
            for (int x = 0; x < w; x++) {
                if (bpp == 4) {
                    int al = (fmt == 0x22009) ? 255 : row[4 * x + 3];
                    int r = row[4 * x + 2], g2 = row[4 * x + 1], b = row[4 * x];
                    if (fmt == 0xE200B && al > 0 && al < 255) { r = std::min(255, r * 255 / al); g2 = std::min(255, g2 * 255 / al); b = std::min(255, b * 255 / al); }
                    line[x] = qRgba(r, g2, b, al);
                } else if (bpp == 3) line[x] = qRgb(row[3 * x + 2], row[3 * x + 1], row[3 * x]);
            }
        }
    }
    return gp_img_ret(&a[5], img, fmt);
}
static vb_i64 gp_CreateBitmapFromFile(vb_i32 argc, vb_dllarg *a) { return gp_LoadImageFromFile(argc, a); }
static vb_i64 gp_CloneImage(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!o) return 2;
    GpObj c = *o; c.lockbuf.clear();
    gp_out(&a[1], gp_new(c));
    return 0;
}
static vb_i64 gp_DisposeImage(vb_i32 argc, vb_dllarg *a) { return argc && gpobjs.erase((vb_i32)A(&a[0])) ? 0 : 2; }
static vb_i64 gp_GetImageWidth(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr; if (!o) return 2; gp_out(&a[1], o->img.width()); return 0; }
static vb_i64 gp_GetImageHeight(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr; if (!o) return 2; gp_out(&a[1], o->img.height()); return 0; }
static vb_i64 gp_GetImageDimension(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 2 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!o) return 2;
    float w = (float)o->img.width(), h = (float)o->img.height();
    if (float *p = (float *)vb_dllarg_ptr(&a[1], 4)) *p = w;
    if (float *p = (float *)vb_dllarg_ptr(&a[2], 4)) *p = h;
    return 0;
}
static vb_i64 gp_GetImagePixelFormat(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr; if (!o) return 2; gp_out(&a[1], o->pixfmt); return 0; }
static vb_i64 gp_GetImageType(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr; if (!o) return 2; gp_out(&a[1], 1); return 0; }   /* ImageTypeBitmap */
static vb_i64 gp_BitmapGetPixel(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 3 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!o) return 2;
    int x = (int)A(&a[1]), y = (int)A(&a[2]);
    if (x < 0 || y < 0 || x >= o->img.width() || y >= o->img.height()) return 2;
    gp_out(&a[3], (vb_i32)o->img.pixel(x, y));
    return 0;
}
static vb_i64 gp_BitmapSetPixel(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 3 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!o) return 2;
    int x = (int)A(&a[1]), y = (int)A(&a[2]);
    if (x < 0 || y < 0 || x >= o->img.width() || y >= o->img.height()) return 2;
    o->img.setPixel(x, y, (QRgb)(vb_u32)A(&a[3]));
    return 0;
}
/* GdipBitmapLockBits(bitmap, rect, flags, format, BitmapData: Width, Height, Stride, PixelFormat, Scan0, Reserved):
   a copy in that format the program reads / writes; UnlockBits writes it back (ImageLockModeWrite 2) */
static vb_i64 gp_BitmapLockBits(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 4 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    vb_i32 *bd = argc > 4 ? (vb_i32 *)vb_dllarg_ptr(&a[4], 24) : nullptr;
    if (!o || !bd) return 2;
    QRect r = o->img.rect();
    if (!(a[1].kind == VBD_INT && !a[1].i)) if (const vb_i32 *rc = (const vb_i32 *)vb_dllarg_ptr(&a[1], 16)) r = QRect(rc[0], rc[1], rc[2], rc[3]);
    r = r.intersected(o->img.rect());
    vb_i32 fmt = (vb_i32)A(&a[3]);
    int bpp = ((fmt >> 8) & 0xFF) / 8;
    if (bpp != 3 && bpp != 4) return 6;
    int stride = ((r.width() * bpp) + 3) & ~3;
    o->lockbuf.assign((size_t)stride * r.height() + 16, 0);
    for (int y = 0; y < r.height(); y++) {
        unsigned char *row = o->lockbuf.data() + (size_t)y * stride;
        const QRgb *line = (const QRgb *)o->img.constScanLine(r.top() + y);
        for (int x = 0; x < r.width(); x++) {
            QRgb c = line[r.left() + x];
            if (bpp == 4) {
                int al = fmt == 0x22009 ? 255 : qAlpha(c), rr = qRed(c), gg = qGreen(c), bb = qBlue(c);
                if (fmt == 0xE200B) { rr = rr * al / 255; gg = gg * al / 255; bb = bb * al / 255; }
                row[4 * x] = (unsigned char)bb; row[4 * x + 1] = (unsigned char)gg; row[4 * x + 2] = (unsigned char)rr; row[4 * x + 3] = (unsigned char)al;
            } else { row[3 * x] = (unsigned char)qBlue(c); row[3 * x + 1] = (unsigned char)qGreen(c); row[3 * x + 2] = (unsigned char)qRed(c); }
        }
    }
    o->lockrect = r; o->lockfmt = fmt; o->lockmode = (vb_i32)A(&a[2]);
    bd[0] = r.width(); bd[1] = r.height(); bd[2] = stride; bd[3] = fmt;
    bd[4] = vb_varptr(o->lockbuf.data(), (vb_i32)o->lockbuf.size()); bd[5] = 0;
    return 0;
}
static vb_i64 gp_BitmapUnlockBits(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 0 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!o || o->lockbuf.empty()) return 2;
    if (o->lockmode & 2) {
        QRect r = o->lockrect; int bpp = ((o->lockfmt >> 8) & 0xFF) / 8, stride = ((r.width() * bpp) + 3) & ~3;
        for (int y = 0; y < r.height(); y++) {
            const unsigned char *row = o->lockbuf.data() + (size_t)y * stride;
            QRgb *line = (QRgb *)o->img.scanLine(r.top() + y);
            for (int x = 0; x < r.width(); x++) {
                if (bpp == 4) {
                    int al = o->lockfmt == 0x22009 ? 255 : row[4 * x + 3], rr = row[4 * x + 2], gg = row[4 * x + 1], bb = row[4 * x];
                    if (o->lockfmt == 0xE200B && al > 0 && al < 255) { rr = std::min(255, rr * 255 / al); gg = std::min(255, gg * 255 / al); bb = std::min(255, bb * 255 / al); }
                    line[r.left() + x] = qRgba(rr, gg, bb, al);
                } else line[r.left() + x] = qRgb(row[3 * x + 2], row[3 * x + 1], row[3 * x]);
            }
        }
    }
    o->lockbuf.clear();
    return 0;
}
/* GdipCreateHBITMAPFromBitmap(bitmap, hbmReturn, background): a bitmap of GDI, the image over the background */
static vb_i64 gp_CreateHBITMAPFromBitmap(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 2 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!o) return 2;
    GdiObj b; b.type = 3; b.bmp = new_bitmap(o->img.width(), o->img.height());
    b.bmp->img.fill(gp_argb((vb_u32)A(&a[2]) | 0xFF000000u));
    QPainter p(&b.bmp->img); p.drawImage(0, 0, o->img); p.end();
    gp_out(&a[1], gdi_new(b));
    return 0;
}
static vb_i64 gp_CreateHICONFromBitmap(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!o) return 2;
    gp_out(&a[1], icon_new(o->img));
    return 0;
}
/* the encoders: ImageCodecInfo (76 bytes) - Clsid, FormatID, CodecName, DllName, FormatDescription,
   FilenameExtension, MimeType, Flags, Version, SigCount, SigSize, SigPattern, SigMask - then their strings */
struct GpCodec { const char *clsid_last, *name, *desc, *ext, *mime, *qfmt; };
static const GpCodec gp_codecs[] = {
    { "00", "Built-in BMP Codec", "BMP", "*.BMP;*.DIB;*.RLE", "image/bmp", "BMP" },
    { "01", "Built-in JPEG Codec", "JPEG", "*.JPG;*.JPEG;*.JPE;*.JFIF", "image/jpeg", "JPG" },
    { "02", "Built-in GIF Codec", "GIF", "*.GIF", "image/gif", "GIF" },
    { "05", "Built-in TIFF Codec", "TIFF", "*.TIF;*.TIFF", "image/tiff", "TIFF" },
    { "06", "Built-in PNG Codec", "PNG", "*.PNG", "image/png", "PNG" },
};
static void gp_guid(unsigned char *d, const char *last)   /* {557CF4xx-1A04-11D3-9A73-0000F81EF32E} */
{
    vb_u32 d1 = 0x557CF400u | (vb_u32)strtoul(last, nullptr, 16); vb_u16 d2 = 0x1A04, d3 = 0x11D3;
    static const unsigned char d4[8] = { 0x9A, 0x73, 0x00, 0x00, 0xF8, 0x1E, 0xF3, 0x2E };
    memcpy(d, &d1, 4); memcpy(d + 4, &d2, 2); memcpy(d + 6, &d3, 2); memcpy(d + 8, d4, 8);
}
static int gp_codec_strings(const GpCodec &c) { return 2 * (int)(strlen(c.name) + strlen("") + strlen(c.desc) + strlen(c.ext) + strlen(c.mime) + 5); }
static vb_i64 gp_GetImageEncodersSize(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 2;
    int n = (int)(sizeof gp_codecs / sizeof *gp_codecs), size = 76 * n;
    for (auto &c : gp_codecs) size += gp_codec_strings(c);
    gp_out(&a[0], n); gp_out(&a[1], size);
    return 0;
}
static vb_i64 gp_GetImageEncoders(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 2;
    int n = (int)(sizeof gp_codecs / sizeof *gp_codecs), size = (int)A(&a[1]);
    unsigned char *buf = (unsigned char *)vb_dllarg_ptr(&a[2], size);
    if (!buf || (int)A(&a[0]) < n) return 2;
    vb_i32 base = vb_varptr(buf, size);
    int str = 76 * n;
    auto put = [&](const char *s) -> vb_i32 {
        vb_i32 at = base + str;
        for (const char *p = s; ; p++) { vb_u16 c = (unsigned char)*p; if (str + 2 > size) return 0; memcpy(buf + str, &c, 2); str += 2; if (!*p) break; }
        return at;
    };
    for (int i = 0; i < n; i++) {
        unsigned char *ci = buf + 76 * i;
        memset(ci, 0, 76);
        gp_guid(ci, gp_codecs[i].clsid_last);
        gp_guid(ci + 16, gp_codecs[i].clsid_last); ci[16] = (unsigned char)(0xAB + i);   /* (a FormatID of its own) */
        vb_i32 v[5] = { put(gp_codecs[i].name), put(""), put(gp_codecs[i].desc), put(gp_codecs[i].ext), put(gp_codecs[i].mime) };
        memcpy(ci + 32, v, 20);
        vb_i32 fl = 0x10007, ver = 1;              /* Encoder | Decoder | SupportBitmap | Builtin */
        memcpy(ci + 52, &fl, 4); memcpy(ci + 56, &ver, 4);
    }
    return 0;
}
static vb_i64 gp_SaveImageToFile(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 2 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    const unsigned char *cl = argc > 2 ? (const unsigned char *)vb_dllarg_ptr(&a[2], 16) : nullptr;
    if (!o || !cl) return 2;
    const char *fmt = nullptr;
    for (auto &c : gp_codecs) { unsigned char g[16]; gp_guid(g, c.clsid_last); if (!memcmp(g, cl, 16)) fmt = c.qfmt; }
    if (!fmt) return 13;
    QString f = lin_path(wstr_arg(&a[1]));
    QImage img = o->img;
    if (!strcmp(fmt, "JPG") || !strcmp(fmt, "BMP")) img = img.convertToFormat(QImage::Format_RGB32);
    return img.save(f, fmt) ? 0 : 1;
}
/* GdipSaveImageToStream(image, stream, clsidEncoder, params): the picture in the encoder's format into the stream */
static vb_i64 gp_SaveImageToStream(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 2 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    const unsigned char *cl = argc > 2 ? (const unsigned char *)vb_dllarg_ptr(&a[2], 16) : nullptr;
    if (!o || !cl) return 2;
    const char *fmt = nullptr;
    for (auto &c : gp_codecs) { unsigned char g[16]; gp_guid(g, c.clsid_last); if (!memcmp(g, cl, 16)) fmt = c.qfmt; }
    if (!fmt) return 13;
    QImage img = o->img;
    if (!strcmp(fmt, "JPG") || !strcmp(fmt, "BMP")) img = img.convertToFormat(QImage::Format_RGB32);
    QByteArray ba; QBuffer buf(&ba); buf.open(QIODevice::WriteOnly);
    if (!img.save(&buf, fmt)) return 1;
    return vb_memstm_put(&a[1], ba.constData(), ba.size()) ? 0 : 2;
}
/* Graphics */
static vb_i64 gp_CreateFromHDC(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2 || !gfx_of_dc((vb_i32)A(&a[0]))) return 2;
    GpObj o; o.type = 2; o.dc = (vb_i32)A(&a[0]);
    gp_out(&a[1], gp_new(o));
    return 0;
}
static vb_i64 gp_CreateFromHWND(vb_i32 argc, vb_dllarg *a) { return gp_CreateFromHDC(argc, a); }
static vb_i64 gp_GetImageGraphicsContext(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2 || !gp_of((vb_i32)A(&a[0]), 1)) return 2;
    GpObj o; o.type = 2; o.image = (vb_i32)A(&a[0]);
    gp_out(&a[1], gp_new(o));
    return 0;
}
static vb_i64 gp_DeleteGraphics(vb_i32 argc, vb_dllarg *a) { return argc && gpobjs.erase((vb_i32)A(&a[0])) ? 0 : 2; }
/* a painter on what a Graphics draws on; done() puts it on the DC's picture */
struct GpPaint {
    QPainter p; Gfx *g = nullptr; bool ok = false;
    explicit GpPaint(GpObj *gr)
    {
        if (!gr) return;
        QImage *target = nullptr;
        if (gr->image) { GpObj *im = gp_of(gr->image, 1); if (im) target = &im->img; }
        else if ((g = gfx_of_dc(gr->dc))) target = &g->img;
        if (!target || target->isNull()) return;
        ok = p.begin(target);
        p.setRenderHint(QPainter::Antialiasing, gr->smooth);
        p.setRenderHint(QPainter::SmoothPixmapTransform, gr->hq);
        if (gr->hasclip) p.setClipRect(gr->clip);   /* (GdipSetClipRectI: in the device's pixels) */
        p.setTransform(gr->tr);
    }
    ~GpPaint() { if (ok) { p.end(); if (g) gfx_update(g); } }
};
static vb_i64 gp_GraphicsClear(vb_i32 argc, vb_dllarg *a)
{
    GpObj *gr = argc > 1 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr;
    GpPaint pp(gr);
    if (!pp.ok) return 2;
    pp.p.setCompositionMode(QPainter::CompositionMode_Source);
    pp.p.fillRect(QRect(-100000, -100000, 200000, 200000), gp_argb((vb_u32)A(&a[1])));
    return 0;
}
static vb_i64 gp_SetSmoothingMode(vb_i32 argc, vb_dllarg *a) { GpObj *g = argc > 1 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr; if (!g) return 2; int m = (int)A(&a[1]); g->smooth = m == 2 || m == 4 || m == 5; return 0; }
static vb_i64 gp_SetInterpolationMode(vb_i32 argc, vb_dllarg *a) { GpObj *g = argc > 1 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr; if (!g) return 2; int m = (int)A(&a[1]); g->hq = m != 5 && m != 1; return 0; }
static vb_i64 gp_set_any(vb_i32 argc, vb_dllarg *a) { return argc > 0 && gp_of((vb_i32)A(&a[0]), 0) ? 0 : 2; }
static float gp_f(vb_dllarg *a) { return a->kind == VBD_DBL ? (float)a->d : (float)a->i; }
/* the brush of a brush object (a color, or a texture: GdipCreateTexture2I) and the pen of a pen (its dash style) */
static QBrush gp_qbrush(const GpObj *o)
{
    if (!o->tex.isNull()) { QBrush b(o->tex); b.setTransform(o->btr); return b; }
    return QBrush(o->color);
}
static QPen gp_qpen(const GpObj *o)
{
    QPen p(gp_qbrush(o), o->width);
    static const Qt::PenStyle st[] = { Qt::SolidLine, Qt::DashLine, Qt::DotLine, Qt::DashDotLine, Qt::DashDotDotLine };
    p.setStyle(o->dash >= 0 && o->dash < 5 ? st[o->dash] : Qt::SolidLine);
    return p;
}
#include "gdipx.inc"
/* GdipDrawImage(g, img, x, y) / I; GdipDrawImageRect(g, img, x, y, w, h) / I;
   GdipDrawImageRectRect(g, img, dx, dy, dw, dh, sx, sy, sw, sh, unit, attrs, callback, data) / I */
static vb_i64 gp_draw_img(vb_i32 argc, vb_dllarg *a, int kind)
{
    GpObj *gr = argc > 1 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr, *im = argc > 1 ? gp_of((vb_i32)A(&a[1]), 1) : nullptr;
    if (!gr || !im) return 2;
    QImage src = im->img;
    if (kind == 2 && argc > 11) src = gp_apply_attrs(src, gp_of((vb_i32)A(&a[11]), GPT_ATTR));   /* image attributes */
    GpPaint pp(gr);
    if (!pp.ok) return 2;
    if (kind == 0 && argc >= 4) pp.p.drawImage(QPointF(gp_f(&a[2]), gp_f(&a[3])), src);
    else if (kind == 1 && argc >= 6) pp.p.drawImage(QRectF(gp_f(&a[2]), gp_f(&a[3]), gp_f(&a[4]), gp_f(&a[5])), src);
    else if (kind == 2 && argc >= 10)
        pp.p.drawImage(QRectF(gp_f(&a[2]), gp_f(&a[3]), gp_f(&a[4]), gp_f(&a[5])), src, QRectF(gp_f(&a[6]), gp_f(&a[7]), gp_f(&a[8]), gp_f(&a[9])));
    else return 2;
    return 0;
}
static vb_i64 gp_DrawImage(vb_i32 argc, vb_dllarg *a) { return gp_draw_img(argc, a, 0); }
static vb_i64 gp_DrawImageRect(vb_i32 argc, vb_dllarg *a) { return gp_draw_img(argc, a, 1); }
static vb_i64 gp_DrawImageRectRect(vb_i32 argc, vb_dllarg *a) { return gp_draw_img(argc, a, 2); }
/* pens and brushes */
static vb_i64 gp_CreatePen1(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 2;
    GpObj o; o.type = 3; o.color = gp_argb((vb_u32)A(&a[0])); o.width = gp_f(&a[1]);
    gp_out(&a[3], gp_new(o));
    return 0;
}
static vb_i64 gp_CreateSolidFill(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 2;
    GpObj o; o.type = 4; o.color = gp_argb((vb_u32)A(&a[0]));
    gp_out(&a[1], gp_new(o));
    return 0;
}
static vb_i64 gp_DeleteObj(vb_i32 argc, vb_dllarg *a) { return argc && gpobjs.erase((vb_i32)A(&a[0])) ? 0 : 2; }
static vb_i64 gp_SetPenColor(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 3) : nullptr; if (!o) return 2; o->color = gp_argb((vb_u32)A(&a[1])); return 0; }
static vb_i64 gp_SetPenWidth(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 3) : nullptr; if (!o) return 2; o->width = gp_f(&a[1]); return 0; }
static vb_i64 gp_SetSolidFillColor(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 4) : nullptr; if (!o) return 2; o->color = gp_argb((vb_u32)A(&a[1])); return 0; }
/* shapes: kind 0 line (x1 y1 x2 y2), 1 rectangle, 2 ellipse (x y w h) - drawn with a pen, filled with a brush */
static vb_i64 gp_shape(vb_i32 argc, vb_dllarg *a, int kind, bool fill)
{
    GpObj *gr = argc > 5 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr, *pb = argc > 5 ? gp_of((vb_i32)A(&a[1]), fill ? 4 : 3) : nullptr;
    if (!gr || !pb) return 2;
    GpPaint pp(gr);
    if (!pp.ok) return 2;
    if (fill) { pp.p.setPen(Qt::NoPen); pp.p.setBrush(gp_qbrush(pb)); }
    else { pp.p.setPen(gp_qpen(pb)); pp.p.setBrush(Qt::NoBrush); }
    float x = gp_f(&a[2]), y = gp_f(&a[3]), c = gp_f(&a[4]), d = gp_f(&a[5]);
    if (kind == 0) pp.p.drawLine(QPointF(x, y), QPointF(c, d));
    else if (kind == 1) pp.p.drawRect(QRectF(x, y, c, d));
    else pp.p.drawEllipse(QRectF(x, y, c, d));
    return 0;
}
static vb_i64 gp_DrawLine(vb_i32 argc, vb_dllarg *a) { return gp_shape(argc, a, 0, false); }
static vb_i64 gp_DrawRectangle(vb_i32 argc, vb_dllarg *a) { return gp_shape(argc, a, 1, false); }
static vb_i64 gp_FillRectangle(vb_i32 argc, vb_dllarg *a) { return gp_shape(argc, a, 1, true); }
static vb_i64 gp_DrawEllipse(vb_i32 argc, vb_dllarg *a) { return gp_shape(argc, a, 2, false); }
static vb_i64 gp_FillEllipse(vb_i32 argc, vb_dllarg *a) { return gp_shape(argc, a, 2, true); }
/* GdipDrawPolygon(g, pen, points, count) / GdipFillPolygon(g, brush, points, count, fillmode); the I forms: Long points */
static vb_i64 gp_poly(vb_i32 argc, vb_dllarg *a, bool fill, bool ints)
{
    GpObj *gr = argc > 3 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr, *pb = argc > 3 ? gp_of((vb_i32)A(&a[1]), fill ? 4 : 3) : nullptr;
    int n = argc > 3 ? (int)A(&a[3]) : 0;
    const unsigned char *pts = n > 0 ? (const unsigned char *)vb_dllarg_ptr(&a[2], 8 * n) : nullptr;
    if (!gr || !pb || !pts) return 2;
    QPolygonF poly;
    for (int i = 0; i < n; i++) {
        if (ints) { vb_i32 x, y; memcpy(&x, pts + 8 * i, 4); memcpy(&y, pts + 8 * i + 4, 4); poly << QPointF(x, y); }
        else { float x, y; memcpy(&x, pts + 8 * i, 4); memcpy(&y, pts + 8 * i + 4, 4); poly << QPointF(x, y); }
    }
    GpPaint pp(gr);
    if (!pp.ok) return 2;
    if (fill) { pp.p.setPen(Qt::NoPen); pp.p.setBrush(gp_qbrush(pb)); pp.p.drawPolygon(poly, argc > 4 && A(&a[4]) ? Qt::WindingFill : Qt::OddEvenFill); }
    else { pp.p.setPen(gp_qpen(pb)); pp.p.setBrush(Qt::NoBrush); pp.p.drawPolygon(poly); }
    return 0;
}
static vb_i64 gp_DrawPolygon(vb_i32 argc, vb_dllarg *a) { return gp_poly(argc, a, false, false); }
static vb_i64 gp_DrawPolygonI(vb_i32 argc, vb_dllarg *a) { return gp_poly(argc, a, false, true); }
static vb_i64 gp_FillPolygon(vb_i32 argc, vb_dllarg *a) { return gp_poly(argc, a, true, false); }
static vb_i64 gp_FillPolygonI(vb_i32 argc, vb_dllarg *a) { return gp_poly(argc, a, true, true); }
/* transforms of a Graphics */
static vb_i64 gp_TranslateWorldTransform(vb_i32 argc, vb_dllarg *a) { GpObj *g = argc > 2 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr; if (!g) return 2; QTransform t; t.translate(gp_f(&a[1]), gp_f(&a[2])); g->tr = (argc > 3 && A(&a[3]) == 1) ? g->tr * t : t * g->tr; return 0; }
static vb_i64 gp_ScaleWorldTransform(vb_i32 argc, vb_dllarg *a) { GpObj *g = argc > 2 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr; if (!g) return 2; QTransform t; t.scale(gp_f(&a[1]), gp_f(&a[2])); g->tr = (argc > 3 && A(&a[3]) == 1) ? g->tr * t : t * g->tr; return 0; }
static vb_i64 gp_RotateWorldTransform(vb_i32 argc, vb_dllarg *a) { GpObj *g = argc > 1 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr; if (!g) return 2; QTransform t; t.rotate(gp_f(&a[1])); g->tr = (argc > 2 && A(&a[2]) == 1) ? g->tr * t : t * g->tr; return 0; }
static vb_i64 gp_ResetWorldTransform(vb_i32 argc, vb_dllarg *a) { GpObj *g = argc ? gp_of((vb_i32)A(&a[0]), 2) : nullptr; if (!g) return 2; g->tr = QTransform(); return 0; }
static vb_i64 gp_ImageRotateFlip(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!o) return 2;
    int t = (int)A(&a[1]);
    QTransform r; r.rotate(90 * (t & 3));
    o->img = o->img.transformed(r);
    if (t & 4) o->img = o->img.mirrored(true, false);
    return 0;
}
static vb_i64 gp_GetImageThumbnail(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 3 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!o) return 2;
    int w = (int)A(&a[1]), h = (int)A(&a[2]);
    if (w <= 0) w = 120;
    if (h <= 0) h = 120;
    return gp_img_ret(&a[3], o->img.scaled(w, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
}

/* WH_CBT (5), Phase 59: HCBT_CREATEWND (nCode 3, wParam the new window, lParam a CBT_CREATEWND) of the windows of a
   form that is loaded - the form, then its controls with a window in the order of the .frm, a ComboBox followed by its
   list ("ComboLBox") and its text box ("Edit"), as VB6's (oracle DEV-59 vt59: ThunderRT6FormDC, ThunderRT6CommandButton,
   ThunderRT6ComboBox, ComboLBox, Edit); wqweto's PrintersCombo finds the list of its combo so. The other codes: never
   called. Windows: the hook of wqweto's InitHookingThunk(WH_CBT) (dll.c mstx: "lbrt" CbtHook / CbtUnhook) - the windows
   of Qt are not VB6's; SetWindowsHookEx of a Declare is user32's there. */
struct CbtHook { vb_i32 h; vb_i64 proc; };
static std::vector<CbtHook> cbt_hooks;
static vb_i32 *cbt_buf;                          /* CBT_CREATEWND (lpcs, hwndInsertAfter) + CREATESTRUCT (48 bytes) */
static vb_i32 cbt_num;
static void cbt_call(QWidget *w, QWidget *parent)
{
    if (!w || cbt_hooks.empty()) return;
    if (!cbt_buf) {
        cbt_buf = (vb_i32 *)calloc(16, sizeof(vb_i32));
        cbt_num = cbt_buf ? vb_varptr(cbt_buf, 16 * (vb_i32)sizeof(vb_i32)) : 0;
    }
    if (!cbt_num) return;
    vb_i32 h = hwnd_of(w);
    memset(cbt_buf, 0, 16 * sizeof(vb_i32));
    cbt_buf[0] = cbt_num + 8;                    /* lpcs: the CREATESTRUCT after it */
    vb_i32 *cs = cbt_buf + 2;
    cs[3] = parent ? hwnd_of(parent) : 0;        /* hwndParent, cy, cx, y, x */
    cs[4] = w->height(); cs[5] = w->width(); cs[6] = w->y(); cs[7] = w->x();
    cs[8] = w->isWindow() ? 0x06CF0000 : 0x56000000;   /* (WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | ... / WS_CHILD | WS_VISIBLE ...) */
    std::vector<CbtHook> hs = cbt_hooks;
    for (auto &k : hs) {
        vb_i32 args[3] = { 3, h, cbt_num };
        vb_callback(k.proc, 3, args);
        if (vb_errpend) break;
    }
}
static void cbt_form_created(FormState *st)
{
    if (cbt_hooks.empty() || !st->w) return;
    cbt_call(st->w, nullptr);
    for (vbobj co : st->ctls) {
        Ctl *c = C(co);
        if (!c || !c->w) continue;
        switch (c->kind) {                       /* (no window in VB6) */
        case K_LABEL: case K_TIMER: case K_MENU: case K_IMAGE: case K_SHAPE: case K_LINE: case K_DIALOG: continue;
        default: break;
        }
        cbt_call(c->w, st->w);
        if (c->kind == K_COMBO) {
            QComboBox *cb = qobject_cast<QComboBox *>(c->w);
            if (!cb) cb = c->w->findChild<QComboBox *>();
            if (cb) { cbt_call(cb->view(), nullptr); if (cb->lineEdit()) cbt_call(cb->lineEdit(), c->w); }
        }
        if (vb_errpend) return;
    }
}
#ifndef _WIN32
/* ---------------------------------------------------------------- SetWindowsHookEx (Linux, Phase 20.18)
 * WH_MOUSE (7) and WH_MOUSE_LL (14) of this program: its procedure (AddressOf) gets the mouse messages of the windows
 * of the program before them - nCode HC_ACTION, wParam the message, lParam a MOUSEHOOKSTRUCT (pt, hwnd,
 * wHitTestCode, dwExtraInfo) / MSLLHOOKSTRUCT (pt, mouseData, flags, time, dwExtraInfo); not 0: the message is
 * swallowed (fafalone's ucPrinterComboEx closes its drop-down list on a click outside it). The other kinds: a handle,
 * never called. */
struct MouseHook { vb_i32 h; int type; vb_i64 proc; };
static std::vector<MouseHook> mouse_hooks;
static vb_i32 *mouse_hook_buf;                  /* (20 bytes the procedure reads by its number) */
static vb_i32 mouse_hook_num;
class MouseHookSpy : public QObject {
public:
    using QObject::QObject;
    QEvent *last = nullptr;                     /* (an event propagated to the parent: once) */
    bool busy = false;
    bool eventFilter(QObject *o, QEvent *e) override
    {
        int t = e->type();
        if (busy || mouse_hooks.empty() || !o->isWidgetType()) return false;
        if (t != QEvent::MouseButtonPress && t != QEvent::MouseButtonRelease && t != QEvent::MouseButtonDblClick &&
            t != QEvent::MouseMove && t != QEvent::Wheel) return false;
        if (e == last) return false;
        last = e;
        QWidget *w = static_cast<QWidget *>(o);
        vb_i32 msg = 0x200, data = 0;
        QPoint g;
        if (t == QEvent::Wheel) {
            auto *we = static_cast<QWheelEvent *>(e);
            msg = 0x20A; data = (vb_i32)(we->angleDelta().y() << 16); g = we->globalPosition().toPoint();
        } else {
            auto *me = static_cast<QMouseEvent *>(e);
            int b = me->button() == Qt::RightButton ? 1 : me->button() == Qt::MiddleButton ? 2 : 0;
            if (t == QEvent::MouseButtonPress) msg = 0x201 + 3 * b;
            else if (t == QEvent::MouseButtonRelease) msg = 0x202 + 3 * b;
            else if (t == QEvent::MouseButtonDblClick) msg = 0x203 + 3 * b;
            g = me->globalPosition().toPoint();
        }
        if (!mouse_hook_buf) {
            mouse_hook_buf = (vb_i32 *)calloc(8, sizeof(vb_i32));
            mouse_hook_num = mouse_hook_buf ? vb_varptr(mouse_hook_buf, 8 * (vb_i32)sizeof(vb_i32)) : 0;
        }
        if (!mouse_hook_num) return false;
        std::vector<MouseHook> hs = mouse_hooks;
        busy = true;
        bool eat = false;
        for (auto &h : hs) {
            memset(mouse_hook_buf, 0, 8 * sizeof(vb_i32));
            mouse_hook_buf[0] = g.x(); mouse_hook_buf[1] = g.y();
            if (h.type == 7) { mouse_hook_buf[2] = hwnd_known(w); mouse_hook_buf[3] = 1; }   /* HTCLIENT */
            else { mouse_hook_buf[2] = data; mouse_hook_buf[4] = (vb_i32)QDateTime::currentMSecsSinceEpoch(); }
            vb_i32 args[3] = { 0, msg, mouse_hook_num };
            if (vb_callback(h.proc, 3, args) != 0) { eat = true; break; }
        }
        busy = false;
        return eat;
    }
};
static vb_i64 u_SetWindowsHookEx(vb_i32 argc, vb_dllarg *a)
{
    static vb_i32 next = 0x00610010;
    vb_i32 h = next; next += 4;
    int type = argc > 0 ? (int)A(&a[0]) : 0;
    vb_i64 proc = argc > 1 ? A(&a[1]) : 0;
    if ((type == 7 || type == 14) && vb_callback_fn(proc)) {
        static MouseHookSpy *spy = nullptr;
        if (!spy && qApp) { spy = new MouseHookSpy(qApp); qApp->installEventFilter(spy); }
        mouse_hooks.push_back({ h, type, proc });
    }
    if (type == 5 && vb_callback_fn(proc)) cbt_hooks.push_back({ h, proc });
    return h;
}
static vb_i64 u_UnhookWindowsHookEx(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 h = argc > 0 ? (vb_i32)A(&a[0]) : 0;
    for (size_t i = 0; i < mouse_hooks.size(); i++) if (mouse_hooks[i].h == h) { mouse_hooks.erase(mouse_hooks.begin() + (long)i); break; }
    for (size_t i = 0; i < cbt_hooks.size(); i++) if (cbt_hooks[i].h == h) { cbt_hooks.erase(cbt_hooks.begin() + (long)i); break; }
    return 1;
}
static vb_i64 u_CallNextHookEx(vb_i32 argc, vb_dllarg *a) { (void)argc; (void)a; return 0; }
#else
static vb_i64 lb_CbtHook(vb_i32 argc, vb_dllarg *a)     /* (idHook, lpfn, hMod, dwThreadId): WH_CBT only */
{
    static vb_i32 next = 0x00610010;
    int type = argc > 0 ? (int)A(&a[0]) : 0;
    vb_i64 proc = argc > 1 ? A(&a[1]) : 0;
    if (type != 5 || !vb_callback_fn(proc)) return 0;
    vb_i32 h = next; next += 4;
    cbt_hooks.push_back({ h, proc });
    return h;
}
static vb_i64 lb_CbtUnhook(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 h = argc > 0 ? (vb_i32)A(&a[0]) : 0;
    for (size_t i = 0; i < cbt_hooks.size(); i++) if (cbt_hooks[i].h == h) { cbt_hooks.erase(cbt_hooks.begin() + (long)i); return 1; }
    return 0;
}
static vb_i64 lb_CbtNext(vb_i32 argc, vb_dllarg *a) { (void)argc; (void)a; return 0; }
#endif

#ifndef _WIN32
/* ---------------------------------------------------------------- Raw Input (wqweto's UsbBarcodeScanner)
 * RegisterRawInputDevices of the keyboard (usage page 1, usage 6): every key the program's windows get also comes as
 * WM_INPUT to the window of the registration (its window procedure, or the queue of GetMessage when the program is
 * inside one), and GetRawInputData gives its RAWINPUT (the layout of 32-bit Windows: RAWINPUTHEADER 16 bytes, RAWKEYBOARD
 * 16). One keyboard device: GetRawInputDeviceList / GetRawInputDeviceInfo (its name of Windows, the vendor and product
 * of the first keyboard of /proc/bus/input/devices). Keys the program reads in a GetMessage loop of its WM_INPUT (the
 * scanner's barcode) are its own: the controls do not get them, as the WM_KEYDOWN it eats on Windows. */
#define WM_INPUT_ 0x00FF
struct RawReg { int page, usage; vb_i32 flags, hwnd; };
struct RawRec { vb_i32 h; vb_u16 make, flags, vk; vb_i32 msg; QString text; };
static std::vector<RawReg> rawregs;
static std::deque<RawRec> rawrecs;
static const vb_i32 RAW_KBD = 0x00650011;      /* hDevice of the keyboard */
static QString raw_kbd_name()
{
    static QString name;
    if (!name.isEmpty()) return name;
    QString vid = "0000", pid = "0000";
    QFile f("/proc/bus/input/devices");
    if (f.open(QIODevice::ReadOnly)) {
        QString cur_v, cur_p;
        for (const QString &l : QString::fromLatin1(f.readAll()).split('\n')) {
            if (l.startsWith("I:")) {
                QRegularExpressionMatch m = QRegularExpression("Vendor=([0-9a-fA-F]{4}) Product=([0-9a-fA-F]{4})").match(l);
                cur_v = m.hasMatch() ? m.captured(1) : QString(); cur_p = m.hasMatch() ? m.captured(2) : QString();
            } else if (l.startsWith("H:") && l.contains("kbd") && !cur_v.isEmpty() && cur_v != "0000") {
                vid = cur_v.toUpper(); pid = cur_p.toUpper();
                break;
            }
        }
    }
    name = QString("\\\\?\\HID#VID_%1&PID_%2&MI_00#7&2d595ca7&0&0000#{884b96c3-56ef-11d1-bc8c-00a0c91405dd}").arg(vid, pid);
    return name;
}
static const RawReg *raw_kbd_reg()
{
    for (auto &r : rawregs) if (r.page == 1 && r.usage == 6) return &r;
    return nullptr;
}
class RawInputSpy : public QObject {
public:
    using QObject::QObject;
    ulong last_t = 0; int last_k = 0; QEvent::Type last_ty = QEvent::None; bool last_rep = false;
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (e->type() != QEvent::KeyPress && e->type() != QEvent::KeyRelease) return false;
        if (!o->isWidgetType()) return false;
        auto *k = static_cast<QKeyEvent *>(e);
        /* (once a key: its parents, and the copies the runtime sends on to Qt's widgets, have its time) */
        if (k->timestamp() == last_t && k->key() == last_k && e->type() == last_ty && k->isAutoRepeat() == last_rep) return eat;
        last_t = k->timestamp(); last_k = k->key(); last_ty = e->type(); last_rep = k->isAutoRepeat(); eat = false;
        const RawReg *r = raw_kbd_reg();
        if (!r || !r->hwnd) return false;
        bool down = e->type() == QEvent::KeyPress;
        int vk = vk_of_qt(k->key(), k->text());
        if (!vk) return false;
        bool alt = (k->modifiers() & Qt::AltModifier) != 0;
        static vb_i32 next = 0x00660010;
        RawRec rec;
        rec.h = next; next += 4; if (next > 0x00670000) next = 0x00660010;
        int sc = (int)k->nativeScanCode();
        rec.make = (vb_u16)(sc > 8 ? (sc - 8) & 0x7F : 0);
        rec.flags = (vb_u16)((down ? 0 : 1) | (vk >= 33 && vk <= 46 ? 2 : 0));   /* RI_KEY_BREAK, RI_KEY_E0 */
        rec.vk = (vb_u16)vk;
        rec.msg = alt ? (down ? 0x104 : 0x105) : (down ? 0x100 : 0x101);
        rec.text = k->text();
        rawrecs.push_back(rec);
        if (rawrecs.size() > 256) rawrecs.pop_front();
        QWidget *top = static_cast<QWidget *>(o)->window();
        bool fg = top && top->isActiveWindow();
        if (!fg && !(r->flags & 0x100)) return false;   /* (RIDEV_INPUTSINK: also in the background) */
        vb_i32 hwnd = r->hwnd, wp = fg ? 0 : 1;         /* RIM_INPUT / RIM_INPUTSINK */
        if (msgloop_depth > 0) {                        /* the program reads its messages: the queue */
            QPoint c = QCursor::pos();
            msgq.push_back({ hwnd, WM_INPUT_, wp, rec.h, tick_ms(), c.x(), c.y() });
            eat = rawin_depth > 0;
            return eat;
        }
        int loops = rawin_loops;
        rawin_depth++;
        vb_dllarg l = { VBD_INT, rec.h, 0, 0, 0 };
        vb_i64 rr;
        bool sent = sub_send(hwnd, WM_INPUT_, wp, &l, &rr);
        if (getenv("VBRT_TRACE")) fprintf(stderr, "rawinput vk %d %s -> %x subclassed %d\n", vk, down ? "down" : "up", (unsigned)hwnd, sent);
        if (!sent) { ApiWnd *w = apiwnd(hwnd); if (w) w->send(WM_INPUT_, wp, rec.h); }
        rawin_depth--;
        if (vb_errpend) vb_unhandled();
        eat = rawin_loops != loops;                     /* (its scan of the barcode took the key) */
        return eat;
    }
    bool eat = false;
};
/* WM_ACTIVATEAPP to the hidden windows of the registrations (Windows sends it to every top-level window of the program;
   the visible ones get it from their activation) */
static void raw_activateapp(bool on)
{
    for (auto &r : rawregs) {
        QWidget *w = widget_of_hwnd(r.hwnd);
        if (!w || w->isVisible()) continue;
        vb_dllarg l = { VBD_INT, 0, 0, 0, 0 };
        vb_i64 rr;
        sub_send(r.hwnd, 0x1C, on ? 1 : 0, &l, &rr);
        if (vb_errpend) vb_unhandled();
    }
}
static vb_i64 u_RegisterRawInputDevices(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    int n = (int)A(&a[1]), cb = (int)A(&a[2]);
    if (n <= 0 || cb < 12) { vb_setlasterr(87); return 0; }
    unsigned char *p = (unsigned char *)vb_dllarg_ptr(&a[0], (vb_i64)n * cb);
    if (!p) { vb_setlasterr(87); return 0; }
    for (int i = 0; i < n; i++) {
        vb_u16 page, usage; vb_i32 flags, hwnd;
        memcpy(&page, p + i * cb, 2); memcpy(&usage, p + i * cb + 2, 2); memcpy(&flags, p + i * cb + 4, 4); memcpy(&hwnd, p + i * cb + 8, 4);
        for (size_t k = 0; k < rawregs.size(); k++)
            if (rawregs[k].page == page && rawregs[k].usage == usage) { rawregs.erase(rawregs.begin() + (long)k); break; }
        if (!(flags & 1)) rawregs.push_back({ page, usage, flags, hwnd });   /* (RIDEV_REMOVE) */
        if (getenv("VBRT_TRACE")) fprintf(stderr, "rawinput register %d/%d flags %x hwnd %x\n", page, usage, (unsigned)flags, (unsigned)hwnd);
    }
    static RawInputSpy *spy = nullptr;
    if (!spy && qApp) {
        spy = new RawInputSpy(qApp);
        qApp->installEventFilter(spy);
        QObject::connect(qApp, &QGuiApplication::applicationStateChanged, [](Qt::ApplicationState s) {
            static int last = -1;
            int on = s == Qt::ApplicationActive;
            if (on != last) { last = on; raw_activateapp(on); }
        });
        if (QGuiApplication::applicationState() == Qt::ApplicationActive) QTimer::singleShot(0, []() { raw_activateapp(true); });
    }
    return 1;
}
static vb_i64 u_GetRegisteredRawInputDevices(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return -1;
    vb_i32 *num = (vb_i32 *)vb_dllarg_ptr(&a[1], 4);
    if (!num) return -1;
    unsigned char *p = A(&a[0]) ? (unsigned char *)vb_dllarg_ptr(&a[0], (vb_i64)rawregs.size() * 12) : nullptr;
    if (!p || *num < (vb_i32)rawregs.size()) { *num = (vb_i32)rawregs.size(); if (p) vb_setlasterr(122); return p ? -1 : 0; }
    for (size_t i = 0; i < rawregs.size(); i++) {
        vb_u16 page = (vb_u16)rawregs[i].page, usage = (vb_u16)rawregs[i].usage;
        memcpy(p + i * 12, &page, 2); memcpy(p + i * 12 + 2, &usage, 2);
        memcpy(p + i * 12 + 4, &rawregs[i].flags, 4); memcpy(p + i * 12 + 8, &rawregs[i].hwnd, 4);
    }
    return (vb_i64)rawregs.size();
}
/* GetRawInputData(hRawInput, uiCommand, pData, pcbSize, cbSizeHeader) */
static vb_i64 u_GetRawInputData(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return -1;
    vb_i32 h = (vb_i32)A(&a[0]), cmd = (vb_i32)A(&a[1]);
    vb_i32 *pcb = (vb_i32 *)vb_dllarg_ptr(&a[3], 4);
    if (!pcb || A(&a[4]) != 16) { vb_setlasterr(87); return -1; }
    const RawRec *rec = nullptr;
    for (auto it = rawrecs.rbegin(); it != rawrecs.rend(); ++it) if (it->h == h) { rec = &*it; break; }
    if (!rec) { vb_setlasterr(6); return -1; }   /* ERROR_INVALID_HANDLE */
    vb_i32 need = cmd == 0x10000005 ? 16 : 32;  /* RID_HEADER / RID_INPUT */
    bool none = a[2].kind == VBD_INT ? A(&a[2]) == 0 : !vb_dllarg_ptr(&a[2], 1);
    if (none) { *pcb = need; return 0; }
    if (*pcb < need) { vb_setlasterr(122); return -1; }
    unsigned char *d = (unsigned char *)vb_dllarg_ptr(&a[2], need);
    if (!d) { vb_setlasterr(998); return -1; }
    vb_i32 hd[4] = { 1, 32, RAW_KBD, 0 };      /* RIM_TYPEKEYBOARD */
    memcpy(d, hd, 16);
    if (need == 32) {
        vb_u16 k[4] = { rec->make, rec->flags, 0, rec->vk };
        vb_i32 m[2] = { rec->msg, 0 };
        memcpy(d + 16, k, 8); memcpy(d + 24, m, 8);
    }
    return need;
}
/* GetRawInputDeviceList(pRawInputDeviceList, puiNumDevices, cbSize) */
static vb_i64 u_GetRawInputDeviceList(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return -1;
    vb_i32 *num = (vb_i32 *)vb_dllarg_ptr(&a[1], 4);
    if (!num || A(&a[2]) != 8) { vb_setlasterr(87); return -1; }
    bool none = a[0].kind == VBD_INT ? A(&a[0]) == 0 : !vb_dllarg_ptr(&a[0], 1);
    if (none) { *num = 1; return 0; }
    if (*num < 1) { *num = 1; vb_setlasterr(122); return -1; }
    vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[0], 8);
    if (!p) return -1;
    p[0] = RAW_KBD; p[1] = 1;
    return 1;
}
/* GetRawInputDeviceInfo(hDevice, uiCommand, pData, pcbSize): RIDI_DEVICENAME (characters) / RIDI_DEVICEINFO */
static vb_i64 raw_devinfo(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 4) return -1;
    vb_i32 h = (vb_i32)A(&a[0]), cmd = (vb_i32)A(&a[1]);
    vb_i32 *pcb = (vb_i32 *)vb_dllarg_ptr(&a[3], 4);
    if (h != RAW_KBD) { vb_setlasterr(6); return -1; }
    if (!pcb) { vb_setlasterr(87); return -1; }
    bool none = a[2].kind == VBD_INT ? A(&a[2]) == 0 : !vb_dllarg_ptr(&a[2], 1);
    if (cmd == 0x20000007) {                    /* RIDI_DEVICENAME */
        QString nm = raw_kbd_name();
        vb_i32 need = (vb_i32)nm.size() + 1;
        if (none) { *pcb = need; return 0; }
        if (*pcb < need) { *pcb = need; vb_setlasterr(122); return -1; }
        if (wide) {
            vb_wchar *w = (vb_wchar *)vb_dllarg_ptr(&a[2], need * 2);
            if (!w) return -1;
            for (int i = 0; i < nm.size(); i++) w[i] = nm[i].unicode();
            w[nm.size()] = 0;
        } else {
            char *c = (char *)vb_dllarg_ptr(&a[2], need);
            if (!c) return -1;
            QByteArray b = nm.toLatin1();
            memcpy(c, b.constData(), (size_t)b.size() + 1);
        }
        return need - 1;
    }
    if (cmd == 0x2000000b) {                    /* RIDI_DEVICEINFO: RID_DEVICE_INFO of a keyboard (32 bytes) */
        if (none) { *pcb = 32; return 0; }
        if (*pcb < 32) { *pcb = 32; vb_setlasterr(122); return -1; }
        vb_i32 *d = (vb_i32 *)vb_dllarg_ptr(&a[2], 32);
        if (!d) return -1;
        vb_i32 v[8] = { 32, 1, 4, 0, 1, 12, 3, 101 };   /* (type 4 (enhanced 101/102), 12 function keys, 3 LEDs, 101 keys) */
        memcpy(d, v, 32);
        return 32;
    }
    vb_setlasterr(87);
    return -1;
}
static vb_i64 u_GetRawInputDeviceInfoW(vb_i32 argc, vb_dllarg *a) { return raw_devinfo(argc, a, true); }
static vb_i64 u_GetRawInputDeviceInfoA(vb_i32 argc, vb_dllarg *a) { return raw_devinfo(argc, a, false); }
/* ToUnicode(wVirtKey, wScanCode, lpKeyState, pwszBuff, cchBuff, wFlags): the text of the key - Qt's of its last
   press (the keyboard layout of the desktop), else the US keyboard's */
static vb_i64 u_ToUnicode(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 0;
    int vk = (int)A(&a[0]) & 0xFF, cch = (int)A(&a[4]);
    const unsigned char *ks = (const unsigned char *)vb_dllarg_ptr(&a[2], 256);
    bool shift = ks && (ks[0x10] & 0x80), caps = ks && (ks[0x14] & 1), ctrl = ks && (ks[0x11] & 0x80);
    QString t;
    for (auto it = rawrecs.rbegin(); it != rawrecs.rend(); ++it)
        if (it->vk == vk && !(it->flags & 1)) { t = it->text; break; }
    if (t.isEmpty()) {
        if (vk >= 'A' && vk <= 'Z') t = QChar((shift != caps) ? vk : vk + 32);
        else if (vk >= '0' && vk <= '9') t = QChar(shift ? ")!@#$%^&*("[vk - '0'] : vk);
        else if (vk >= 0x60 && vk <= 0x69) t = QChar('0' + vk - 0x60);
        else if (vk == 32 || vk == 13 || vk == 8 || vk == 9 || vk == 27) t = QChar(vk);
        else if (ctrl && vk >= 'A' && vk <= 'Z') t = QChar(vk & 31);
    }
    if (t.isEmpty() || cch <= 0) return 0;
    vb_wchar *w = (vb_wchar *)vb_dllarg_ptr(&a[3], (vb_i64)cch * 2);
    if (!w) return 0;
    int n = std::min((int)t.size(), cch);
    for (int i = 0; i < n; i++) w[i] = t[i].unicode();
    if (n < cch) w[n] = 0;
    return n;
}
/* setupapi: no device information sets here (UsbBarcodeScanner then names the devices by their names of Raw Input) */
static vb_i64 sa_SetupDiGetClassDevs(vb_i32, vb_dllarg *) { vb_setlasterr(13); return -1; }   /* INVALID_HANDLE_VALUE */
static vb_i64 sa_zero(vb_i32, vb_dllarg *) { vb_setlasterr(259); return 0; }                 /* ERROR_NO_MORE_ITEMS */
static vb_i64 sa_one(vb_i32, vb_dllarg *) { return 1; }
#endif

/* ---------------------------------------------------------------- the scroll bars of a window
 * (16/12/2026) SetScrollInfo, GetScrollInfo, Set/GetScrollPos, Set/GetScrollRange, ShowScrollBar, EnableScrollBar and
 * comctl32's FlatSB_* on a window of the program - a UserControl (vbAccelerator's cScrollBars: SGrid 2, the
 * ColumnTreeView) or a window of RegisterClass: a QScrollBar at the right (SB_VERT 1) / bottom (SB_HORZ 0) edge of
 * the window; GetClientRect leaves them out. SCROLLINFO: cbSize, fMask (SIF_RANGE 1, PAGE 2, POS 4,
 * DISABLENOSCROLL 8, TRACKPOS 0x10), nMin, nMax, nPage, nPos, nTrackPos. The user's moves are WM_HSCROLL 0x114 /
 * WM_VSCROLL 0x115 to the window (SB_LINEUP 0, LINEDOWN 1, PAGEUP 2, PAGEDOWN 3, THUMBPOSITION 4, THUMBTRACK 5, TOP 6,
 * BOTTOM 7, ENDSCROLL 8): the bar moves when the program sets its position, as Windows' */
struct WScroll {
    QPointer<QWidget> w;
    QPointer<QScrollBar> sb[2];
    int min[2] = { 0, 0 }, max[2] = { 100, 100 }, page[2] = { 0, 0 }, pos[2] = { 0, 0 }, track[2] = { 0, 0 };
    bool shown[2] = { false, false }, enabled[2] = { true, true }, quiet = false;
};
static std::map<vb_i32, WScroll> wscrolls;
static const int WS_SB = 17;                    /* SM_CXVSCROLL / SM_CYHSCROLL */
static void ws_send(vb_i32 h, vb_u32 msg, vb_i64 wp)
{
    if (ApiWnd *w = apiwnd(h)) { w->send((vb_i32)msg, (vb_i32)wp, 0); return; }
    if (sub_hooked(h)) sub_dispatch(h, msg, wp, 0, 1, nullptr, nullptr);
}
static void ws_layout(vb_i32 h)
{
    auto f = wscrolls.find(h);
    if (f == wscrolls.end() || !f->second.w) return;
    WScroll &s = f->second;
    QWidget *w = s.w;
    int W = w->width(), H = w->height();
    bool v = s.shown[1] && s.sb[1], hz = s.shown[0] && s.sb[0];
    if (s.sb[1]) { s.sb[1]->setVisible(v); if (v) { s.sb[1]->setGeometry(W - WS_SB, 0, WS_SB, H - (hz ? WS_SB : 0)); s.sb[1]->raise(); } }
    if (s.sb[0]) { s.sb[0]->setVisible(hz); if (hz) { s.sb[0]->setGeometry(0, H - WS_SB, W - (v ? WS_SB : 0), WS_SB); s.sb[0]->raise(); } }
}
struct WsFilter : QObject {
    vb_i32 h;
    WsFilter(QObject *p, vb_i32 hw) : QObject(p), h(hw) {}
    bool eventFilter(QObject *, QEvent *e) override
    {
        if (e->type() == QEvent::Resize || e->type() == QEvent::Show) ws_layout(h);
        return false;
    }
};
static void ws_apply(vb_i32 h, int bar)
{
    WScroll &s = wscrolls[h];
    QScrollBar *b = s.sb[bar];
    if (!b) return;
    s.quiet = true;
    int top = s.page[bar] > 0 ? s.max[bar] - s.page[bar] + 1 : s.max[bar];
    b->setRange(s.min[bar], std::max(s.min[bar], top));
    b->setPageStep(s.page[bar] > 0 ? s.page[bar] : 1);
    b->setSingleStep(1);
    b->setValue(s.pos[bar]);
    b->setEnabled(s.enabled[bar]);
    s.quiet = false;
}
static WScroll *ws_get(vb_i32 h, int bar, bool make)
{
    auto f = wscrolls.find(h);
    if (f != wscrolls.end() && f->second.w) {
        if (!make || f->second.sb[bar]) return &f->second;
    } else if (!make) return nullptr;
    QWidget *w = widget_of_hwnd(h);
    if (!w || qobject_cast<QAbstractScrollArea *>(w)) return nullptr;   /* (a list, an edit: its own bars) */
    WScroll &s = wscrolls[h];
    if (!s.w) { s.w = w; w->installEventFilter(new WsFilter(w, h)); }
    if (!s.sb[bar]) {
        auto *b = new QScrollBar(bar ? Qt::Vertical : Qt::Horizontal, w);
        b->hide();
        b->setCursor(Qt::ArrowCursor);
        s.sb[bar] = b;
        vb_u32 msg = bar ? 0x115 : 0x114;
        QObject::connect(b, &QAbstractSlider::actionTriggered, b, [h, bar, msg](int a) {
            auto f2 = wscrolls.find(h);
            if (f2 == wscrolls.end() || f2->second.quiet || !f2->second.sb[bar]) return;
            QScrollBar *sb = f2->second.sb[bar];
            int code = a == QAbstractSlider::SliderSingleStepAdd ? 1 : a == QAbstractSlider::SliderSingleStepSub ? 0 :
                       a == QAbstractSlider::SliderPageStepAdd ? 3 : a == QAbstractSlider::SliderPageStepSub ? 2 :
                       a == QAbstractSlider::SliderToMinimum ? 6 : a == QAbstractSlider::SliderToMaximum ? 7 : -1;
            if (code < 0) return;               /* (SliderMove: sliderMoved) */
            sb->setSliderPosition(f2->second.pos[bar]);   /* (it moves when the program sets it) */
            ws_send(h, msg, code);
            ws_send(h, msg, 8);                 /* SB_ENDSCROLL */
        });
        QObject::connect(b, &QAbstractSlider::sliderMoved, b, [h, bar, msg](int v) {
            auto f2 = wscrolls.find(h);
            if (f2 == wscrolls.end() || f2->second.quiet) return;
            f2->second.track[bar] = v;
            ws_send(h, msg, 5 | ((vb_i64)(v & 0xFFFF) << 16));   /* SB_THUMBTRACK */
        });
        QObject::connect(b, &QAbstractSlider::sliderReleased, b, [h, bar, msg]() {
            auto f2 = wscrolls.find(h);
            if (f2 == wscrolls.end() || f2->second.quiet || !f2->second.sb[bar]) return;
            int v = f2->second.sb[bar]->sliderPosition();
            f2->second.track[bar] = v;
            ws_send(h, msg, 4 | ((vb_i64)(v & 0xFFFF) << 16));   /* SB_THUMBPOSITION */
            ws_send(h, msg, 8);
            auto f3 = wscrolls.find(h);
            if (f3 != wscrolls.end()) ws_apply(h, bar);
        });
    }
    ws_apply(h, bar);
    return &s;
}
static bool ws_needed(const WScroll &s, int bar)
{
    return s.page[bar] > 0 ? s.max[bar] - s.min[bar] + 1 > s.page[bar] : s.max[bar] > s.min[bar];
}
static void ws_show(vb_i32 h, int bar, bool on)
{
    WScroll *s = ws_get(h, bar, on);
    if (!s || s->shown[bar] == on) return;
    s->shown[bar] = on;
    ws_layout(h);
}
/* GetClientRect: the window less its scroll bars (vbforms.cpp) */
static void ws_client_adjust(vb_i32 h, vb_i32 *r)
{
    auto f = wscrolls.find(h);
    if (f == wscrolls.end() || !f->second.w) return;
    if (f->second.shown[1]) r[2] = std::max(0, r[2] - WS_SB);
    if (f->second.shown[0]) r[3] = std::max(0, r[3] - WS_SB);
}
static int ws_bar(vb_i64 v) { return v == 1 ? 1 : 0; }   /* SB_HORZ 0, SB_VERT 1 (SB_CTL 2: not here) */
static vb_i64 u_SetScrollInfo(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3 || A(&a[1]) > 1) return 0;
    vb_i32 h = (vb_i32)A(&a[0]); int bar = ws_bar(A(&a[1]));
    const vb_i32 *si = (const vb_i32 *)vb_dllarg_ptr(&a[2], 28);
    if (!si) return 0;
    WScroll *s = ws_get(h, bar, true);
    if (!s) return 0;
    vb_i32 m = si[1];
    if (m & 1) { s->min[bar] = si[2]; s->max[bar] = si[3]; }
    if (m & 2) s->page[bar] = std::max(0, si[4]);
    if (m & 4) s->pos[bar] = si[5];
    int top = s->page[bar] > 0 ? s->max[bar] - s->page[bar] + 1 : s->max[bar];
    s->pos[bar] = std::max(s->min[bar], std::min(s->pos[bar], std::max(s->min[bar], top)));
    if (m & 3) {                                /* the range: the bar shown when it is needed (DISABLENOSCROLL: kept, disabled) */
        bool need = ws_needed(*s, bar);
        s->enabled[bar] = need;
        ws_show(h, bar, need || (m & 8));
    }
    ws_apply(h, bar);
    bool redraw = argc < 4 || A(&a[3]);
    if (redraw && s->sb[bar]) s->sb[bar]->update();
    return s->pos[bar];
}
static vb_i64 u_GetScrollInfo(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3 || A(&a[1]) > 1) return 0;
    vb_i32 h = (vb_i32)A(&a[0]); int bar = ws_bar(A(&a[1]));
    vb_i32 *si = (vb_i32 *)vb_dllarg_ptr(&a[2], 28);
    WScroll *s = ws_get(h, bar, false);
    if (!si || !s) return 0;
    vb_i32 m = si[1];
    if (m & 1) { si[2] = s->min[bar]; si[3] = s->max[bar]; }
    if (m & 2) si[4] = s->page[bar];
    if (m & 4) si[5] = s->pos[bar];
    if (m & 0x10) si[6] = s->sb[bar] && s->sb[bar]->isSliderDown() ? s->sb[bar]->sliderPosition() : s->track[bar] ? s->track[bar] : s->pos[bar];
    return 1;
}
static vb_i64 u_SetScrollPos(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3 || A(&a[1]) > 1) return 0;
    vb_i32 h = (vb_i32)A(&a[0]); int bar = ws_bar(A(&a[1]));
    WScroll *s = ws_get(h, bar, true);
    if (!s) return 0;
    int old = s->pos[bar];
    int top = s->page[bar] > 0 ? s->max[bar] - s->page[bar] + 1 : s->max[bar];
    s->pos[bar] = std::max(s->min[bar], std::min((int)A(&a[2]), std::max(s->min[bar], top)));
    ws_apply(h, bar);
    return old;
}
static vb_i64 u_GetScrollPos(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    WScroll *s = ws_get((vb_i32)A(&a[0]), ws_bar(A(&a[1])), false);
    return s ? s->pos[ws_bar(A(&a[1]))] : 0;
}
static vb_i64 u_SetScrollRange(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4 || A(&a[1]) > 1) return 0;
    vb_i32 h = (vb_i32)A(&a[0]); int bar = ws_bar(A(&a[1]));
    WScroll *s = ws_get(h, bar, true);
    if (!s) return 0;
    s->min[bar] = (int)A(&a[2]); s->max[bar] = (int)A(&a[3]);
    s->pos[bar] = std::max(s->min[bar], std::min(s->pos[bar], s->max[bar]));
    bool need = ws_needed(*s, bar);
    s->enabled[bar] = need;
    ws_show(h, bar, need);
    ws_apply(h, bar);
    return 1;
}
static vb_i64 u_GetScrollRange(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    WScroll *s = ws_get((vb_i32)A(&a[0]), ws_bar(A(&a[1])), false);
    vb_i32 *lo = (vb_i32 *)vb_dllarg_ptr(&a[2], 4), *hi = (vb_i32 *)vb_dllarg_ptr(&a[3], 4);
    int bar = ws_bar(A(&a[1]));
    if (lo) *lo = s ? s->min[bar] : 0;
    if (hi) *hi = s ? s->max[bar] : 0;
    return 1;
}
static vb_i64 u_ShowScrollBar(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    vb_i32 h = (vb_i32)A(&a[0]), which = (vb_i32)A(&a[1]);
    bool on = A(&a[2]) != 0;
    if (which == 0 || which == 3) ws_show(h, 0, on);
    if (which == 1 || which == 3) ws_show(h, 1, on);
    return 1;
}
static vb_i64 u_EnableScrollBar(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    vb_i32 h = (vb_i32)A(&a[0]), which = (vb_i32)A(&a[1]), arrows = (vb_i32)A(&a[2]);
    for (int bar = 0; bar < 2; bar++) {
        if (!(which == bar || which == 3)) continue;
        WScroll *s = ws_get(h, bar, false);
        if (!s) continue;
        s->enabled[bar] = arrows != 3;          /* ESB_DISABLE_BOTH 3 */
        ws_apply(h, bar);
    }
    return 1;
}
static vb_i64 c_InitializeFlatSB(vb_i32, vb_dllarg *) { return 1; }
static vb_i64 c_FlatSB_GetScrollProp(vb_i32 argc, vb_dllarg *a)
{
    if (argc >= 3) if (vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[2], 4)) *p = A(&a[1]) == 0x400 ? 2 : 0;   /* WSB_PROP_VSTYLE: FSB_REGULAR_MODE */
    return 1;
}
