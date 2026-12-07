/* LinBASIC Studio - forms runtime: more of GDI+'s flat API (wqweto's NinePatch, AlphaBlendImage, FlexContainer,
 * TixyLand, ClipBar, PrintersCombo use them): image attributes (color matrix, color keys) for DrawImageRectRect,
 * font families / fonts / string formats with DrawString and MeasureString, private font collections, paths,
 * matrices and the world transform, texture brushes, pen dash styles, clipping, containers, the blur effect,
 * CloneBitmapAreaI. Included by winapi_ext.inc after its GDI+ part (GpObj, gp_new, gp_of, GpPaint).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later, with the runtime exception (RUNTIME-EXCEPTION). */

/* object types beyond 1 image, 2 graphics, 3 pen, 4 brush */
enum { GPT_ATTR = 5, GPT_FAMILY, GPT_FONT, GPT_FORMAT, GPT_PATH, GPT_MATRIX, GPT_EFFECT, GPT_FONTCOLL };

static vb_i64 gp_CreateImageAttributes(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 2;
    GpObj o; o.type = GPT_ATTR;
    gp_out(&a[0], gp_new(o));
    return 0;
}
/* GdipSetImageAttributesColorMatrix(attr, type, enable, colorMatrix, grayMatrix, flags): 5x5 Singles, row vectors */
static vb_i64 gp_SetImageAttributesColorMatrix(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 3 ? gp_of((vb_i32)A(&a[0]), GPT_ATTR) : nullptr;
    if (!o) return 2;
    if (!A(&a[2])) { o->hascm = false; return 0; }
    const float *m = (const float *)vb_dllarg_ptr(&a[3], 100);
    if (!m) return 2;
    memcpy(o->cm, m, 100); o->hascm = true;
    return 0;
}
/* GdipSetImageAttributesColorKeys(attr, type, enable, colorLow, colorHigh): the colors between them are transparent */
static vb_i64 gp_SetImageAttributesColorKeys(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 2 ? gp_of((vb_i32)A(&a[0]), GPT_ATTR) : nullptr;
    if (!o) return 2;
    o->haskey = A(&a[2]) != 0;
    if (o->haskey && argc > 4) { o->keylo = (vb_u32)A(&a[3]); o->keyhi = (vb_u32)A(&a[4]); }
    return 0;
}
/* an image with the attributes applied (DrawImageRectRect's attrs) */
static QImage gp_apply_attrs(const QImage &src, const GpObj *at)
{
    if (!at || (!at->hascm && !at->haskey)) return src;
    QImage img = src.convertToFormat(QImage::Format_ARGB32);
    const float *m = at->cm;
    for (int y = 0; y < img.height(); y++) {
        QRgb *line = (QRgb *)img.scanLine(y);
        for (int x = 0; x < img.width(); x++) {
            QRgb c = line[x];
            if (at->haskey) {
                int r = qRed(c), g = qGreen(c), b = qBlue(c);
                if (r >= (int)((at->keylo >> 16) & 255) && r <= (int)((at->keyhi >> 16) & 255) &&
                    g >= (int)((at->keylo >> 8) & 255) && g <= (int)((at->keyhi >> 8) & 255) &&
                    b >= (int)(at->keylo & 255) && b <= (int)(at->keyhi & 255)) { line[x] = 0; continue; }
            }
            if (at->hascm) {
                float v[4] = { qRed(c) / 255.f, qGreen(c) / 255.f, qBlue(c) / 255.f, qAlpha(c) / 255.f }, o[4];
                for (int k = 0; k < 4; k++)
                    o[k] = v[0] * m[k] + v[1] * m[5 + k] + v[2] * m[10 + k] + v[3] * m[15 + k] + m[20 + k];
                auto cl = [](float f) { int i = (int)std::lround(f * 255.f); return i < 0 ? 0 : i > 255 ? 255 : i; };
                line[x] = qRgba(cl(o[0]), cl(o[1]), cl(o[2]), cl(o[3]));
            }
        }
    }
    return img;
}

/* font families, fonts, string formats */
static vb_i64 gp_CreateFontFamilyFromName(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 2;
    GpObj o; o.type = GPT_FAMILY; o.name = wstr_arg(&a[0]);
    if (o.name.isEmpty()) return 2;
    gp_out(&a[2], gp_new(o));       /* (a family the system has not: Qt substitutes one, as Windows does for fonts) */
    return 0;
}
static vb_i64 gp_GetGenericFontFamilySansSerif(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 2;
    GpObj o; o.type = GPT_FAMILY; o.name = "Microsoft Sans Serif";
    gp_out(&a[0], gp_new(o));
    return 0;
}
/* GdipCreateFont(family, emSize, style, unit, font): style 1 bold, 2 italic, 4 underline, 8 strikeout;
   unit 0 world, 2 pixel, 3 point, 4 inch, 5 document (1/300 in), 6 millimetre */
static vb_i64 gp_CreateFont(vb_i32 argc, vb_dllarg *a)
{
    GpObj *f = argc > 4 ? gp_of((vb_i32)A(&a[0]), GPT_FAMILY) : nullptr;
    if (!f) return 2;
    double em = gp_f(&a[1]);
    int style = (int)A(&a[2]), unit = (int)A(&a[3]);
    if (em <= 0) return 2;
    double px = unit == 3 ? em * 96.0 / 72.0 : unit == 4 ? em * 96.0 : unit == 5 ? em * 96.0 / 300.0 :
                unit == 6 ? em * 96.0 / 25.4 : em;
    GpObj o; o.type = GPT_FONT;
    o.font = QFont(f->name); o.font.setPixelSize(std::max(1, (int)std::lround(px)));
    o.font.setBold(style & 1); o.font.setItalic(style & 2); o.font.setUnderline(style & 4); o.font.setStrikeOut(style & 8);
    gp_out(&a[4], gp_new(o));
    return 0;
}
static vb_i64 gp_CreateFontFromDC(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 2;
    Gfx *g = gfx_of_dc((vb_i32)A(&a[0]));
    if (!g) return 2;
    GpObj o; o.type = GPT_FONT; o.font = g->font ? qfont(*g->font) : QFont("MS Sans Serif");
    gp_out(&a[1], gp_new(o));
    return 0;
}
static vb_i64 gp_CreateStringFormat(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 2;
    GpObj o; o.type = GPT_FORMAT; o.sflags = (int)A(&a[0]);
    gp_out(&a[2], gp_new(o));
    return 0;
}
static vb_i64 gp_SetStringFormatAlign(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), GPT_FORMAT) : nullptr; if (!o) return 2; o->salign = (int)A(&a[1]); return 0; }
static vb_i64 gp_SetStringFormatLineAlign(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), GPT_FORMAT) : nullptr; if (!o) return 2; o->slalign = (int)A(&a[1]); return 0; }
static vb_i64 gp_SetStringFormatFlags(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), GPT_FORMAT) : nullptr; if (!o) return 2; o->sflags = (int)A(&a[1]); return 0; }
/* the text of DrawString / MeasureString: a pointer and a length (-1: up to the zero) */
static QString gp_text(vb_dllarg *s, vb_dllarg *len)
{
    QString t = wstr_arg(s);
    vb_i32 n = (vb_i32)A(len);
    if (n >= 0 && n < t.size()) t.truncate(n);
    return t;
}
static int gp_qtflags(const GpObj *fmt, bool box)
{
    int f = 0, al = fmt ? fmt->salign : 0, la = fmt ? fmt->slalign : 0;
    f |= al == 1 ? Qt::AlignHCenter : al == 2 ? Qt::AlignRight : Qt::AlignLeft;
    f |= la == 1 ? Qt::AlignVCenter : la == 2 ? Qt::AlignBottom : Qt::AlignTop;
    if (box && !(fmt && (fmt->sflags & 0x1000))) f |= Qt::TextWordWrap;    /* StringFormatFlagsNoWrap */
    return f;
}
/* GdipDrawString(g, str, length, font, layoutRect, format, brush) */
static vb_i64 gp_DrawString(vb_i32 argc, vb_dllarg *a)
{
    GpObj *gr = argc > 6 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr, *ft = argc > 6 ? gp_of((vb_i32)A(&a[3]), GPT_FONT) : nullptr;
    GpObj *fmt = argc > 6 ? gp_of((vb_i32)A(&a[5]), GPT_FORMAT) : nullptr, *br = argc > 6 ? gp_of((vb_i32)A(&a[6]), 4) : nullptr;
    const float *rc = argc > 6 ? (const float *)vb_dllarg_ptr(&a[4], 16) : nullptr;
    if (!gr || !ft || !br || !rc) return 2;
    QString t = gp_text(&a[1], &a[2]);
    GpPaint pp(gr);
    if (!pp.ok) return 2;
    pp.p.setFont(ft->font);
    pp.p.setPen(QPen(gp_qbrush(br), 1));
    bool box = rc[2] > 0 && rc[3] > 0;
    QRectF r(rc[0], rc[1], box ? rc[2] : 100000, box ? rc[3] : 100000);
    if (!box || (fmt && (fmt->sflags & 0x4000))) pp.p.setClipping(false);     /* NoClip */
    else pp.p.setClipRect(r, Qt::IntersectClip);
    pp.p.drawText(r, gp_qtflags(fmt, box), t);
    return 0;
}
/* GdipMeasureString(g, str, length, font, layoutRect, format, boundingBox, codepointsFitted, linesFilled) */
static vb_i64 gp_MeasureString(vb_i32 argc, vb_dllarg *a)
{
    GpObj *ft = argc > 6 ? gp_of((vb_i32)A(&a[3]), GPT_FONT) : nullptr, *fmt = argc > 6 ? gp_of((vb_i32)A(&a[5]), GPT_FORMAT) : nullptr;
    const float *rc = argc > 6 ? (const float *)vb_dllarg_ptr(&a[4], 16) : nullptr;
    float *bb = argc > 6 ? (float *)vb_dllarg_ptr(&a[6], 16) : nullptr;
    if (!ft || !rc || !bb) return 2;
    QString t = gp_text(&a[1], &a[2]);
    QFontMetricsF fm(ft->font);
    bool box = rc[2] > 0 && rc[3] > 0;
    QRectF r = fm.boundingRect(QRectF(rc[0], rc[1], box ? rc[2] : 100000, box ? rc[3] : 100000), gp_qtflags(fmt, box), t);
    bb[0] = (float)r.x(); bb[1] = (float)r.y(); bb[2] = (float)r.width(); bb[3] = (float)r.height();
    if (argc > 7 && !(a[7].kind == VBD_INT && !a[7].i)) gp_out(&a[7], t.size());
    if (argc > 8 && !(a[8].kind == VBD_INT && !a[8].i)) gp_out(&a[8], std::max(1, (int)std::lround(r.height() / std::max(1.0, fm.lineSpacing()))));
    return 0;
}
/* private font collections: the fonts of files, for this program only */
static vb_i64 gp_NewPrivateFontCollection(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 2;
    GpObj o; o.type = GPT_FONTCOLL;
    gp_out(&a[0], gp_new(o));
    return 0;
}
static vb_i64 gp_PrivateAddFontFile(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), GPT_FONTCOLL) : nullptr;
    if (!o) return 2;
    QString f = lin_path(wstr_arg(&a[1]));
    if (!QFileInfo::exists(f)) return 10;      /* FileNotFound */
    int id = QFontDatabase::addApplicationFont(f);
    if (id < 0) return 1;
    for (const QString &fam : QFontDatabase::applicationFontFamilies(id))
        if (!o->families.contains(fam)) o->families << fam;
    return 0;
}
/* GdipGetFontCollectionFamilyList(coll, numSought, families(), numFound) */
static vb_i64 gp_GetFontCollectionFamilyList(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 3 ? gp_of((vb_i32)A(&a[0]), GPT_FONTCOLL) : nullptr;
    if (!o) return 2;
    int n = std::min((int)A(&a[1]), (int)o->families.size());
    vb_i32 *out = n > 0 ? (vb_i32 *)vb_dllarg_ptr(&a[2], 4 * n) : nullptr;
    QStringList fams = o->families;
    for (int i = 0; out && i < n; i++) { GpObj f; f.type = GPT_FAMILY; f.name = fams[i]; out[i] = gp_new(f); }
    gp_out(&a[3], out ? n : 0);
    return 0;
}
/* GdipDeletePrivateFontCollection(&coll): the variable is set to 0 */
static vb_i64 gp_DeletePrivateFontCollection(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 *h = argc ? (vb_i32 *)vb_dllarg_ptr(&a[0], 4) : nullptr;
    if (!h) return 2;
    gpobjs.erase(*h); *h = 0;
    return 0;
}

/* paths */
static vb_i64 gp_CreatePath(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 2;
    GpObj o; o.type = GPT_PATH; o.path.setFillRule(A(&a[0]) ? Qt::WindingFill : Qt::OddEvenFill);
    gp_out(&a[1], gp_new(o));
    return 0;
}
/* GdipAddPathArc(path, x, y, w, h, start, sweep): degrees clockwise (y down), joined to the figure by a line */
static vb_i64 gp_AddPathArc(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 6 ? gp_of((vb_i32)A(&a[0]), GPT_PATH) : nullptr;
    if (!o) return 2;
    QRectF r(gp_f(&a[1]), gp_f(&a[2]), gp_f(&a[3]), gp_f(&a[4]));
    double st = gp_f(&a[5]), sw = gp_f(&a[6]);
    if (o->newfig) { o->path.arcMoveTo(r, -st); o->newfig = false; }
    o->path.arcTo(r, -st, -sw);
    return 0;
}
static vb_i64 gp_ClosePathFigure(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc ? gp_of((vb_i32)A(&a[0]), GPT_PATH) : nullptr;
    if (!o) return 2;
    o->path.closeSubpath(); o->newfig = true;
    return 0;
}
static vb_i64 gp_path_paint(vb_i32 argc, vb_dllarg *a, bool fill)
{
    GpObj *gr = argc > 2 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr, *pb = argc > 2 ? gp_of((vb_i32)A(&a[1]), fill ? 4 : 3) : nullptr;
    GpObj *pa = argc > 2 ? gp_of((vb_i32)A(&a[2]), GPT_PATH) : nullptr;
    if (!gr || !pb || !pa) return 2;
    GpPaint pp(gr);
    if (!pp.ok) return 2;
    if (fill) pp.p.fillPath(pa->path, gp_qbrush(pb));
    else pp.p.strokePath(pa->path, gp_qpen(pb));
    return 0;
}
static vb_i64 gp_DrawPath(vb_i32 argc, vb_dllarg *a) { return gp_path_paint(argc, a, false); }
static vb_i64 gp_FillPath(vb_i32 argc, vb_dllarg *a) { return gp_path_paint(argc, a, true); }

/* matrices and the world transform */
static vb_i64 gp_CreateMatrix(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 2;
    GpObj o; o.type = GPT_MATRIX;
    gp_out(&a[0], gp_new(o));
    return 0;
}
static vb_i64 gp_CloneMatrix(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), GPT_MATRIX) : nullptr;
    if (!o) return 2;
    GpObj c; c.type = GPT_MATRIX; c.tr = o->tr;
    gp_out(&a[1], gp_new(c));
    return 0;
}
/* order 0 prepend (the new one first), 1 append */
static vb_i64 gp_TranslateMatrix(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 2 ? gp_of((vb_i32)A(&a[0]), GPT_MATRIX) : nullptr;
    if (!o) return 2;
    QTransform t; t.translate(gp_f(&a[1]), gp_f(&a[2]));
    o->tr = (argc > 3 && A(&a[3]) == 1) ? o->tr * t : t * o->tr;
    return 0;
}
static vb_i64 gp_SetWorldTransform(vb_i32 argc, vb_dllarg *a)
{
    GpObj *g = argc > 1 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr, *m = argc > 1 ? gp_of((vb_i32)A(&a[1]), GPT_MATRIX) : nullptr;
    if (!g || !m) return 2;
    g->tr = m->tr;
    return 0;
}

/* texture brushes; pen dash styles */
/* GdipCreateTexture2I(image, wrapMode, x, y, w, h, texture) */
static vb_i64 gp_CreateTexture2I(vb_i32 argc, vb_dllarg *a)
{
    GpObj *im = argc > 6 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr;
    if (!im) return 2;
    QRect r((int)A(&a[2]), (int)A(&a[3]), (int)A(&a[4]), (int)A(&a[5]));
    GpObj o; o.type = 4; o.tex = im->img.copy(r.intersected(im->img.rect()));
    if (o.tex.isNull()) return 2;
    gp_out(&a[6], gp_new(o));
    return 0;
}
static vb_i64 gp_ScaleTextureTransform(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 2 ? gp_of((vb_i32)A(&a[0]), 4) : nullptr;
    if (!o) return 2;
    QTransform t; t.scale(gp_f(&a[1]), gp_f(&a[2]));
    o->btr = (argc > 3 && A(&a[3]) == 1) ? o->btr * t : t * o->btr;
    return 0;
}
static vb_i64 gp_SetPenDashStyle(vb_i32 argc, vb_dllarg *a) { GpObj *o = argc > 1 ? gp_of((vb_i32)A(&a[0]), 3) : nullptr; if (!o) return 2; o->dash = (int)A(&a[1]); return 0; }

/* clipping, containers */
/* GdipSetClipRectI(g, x, y, w, h, combineMode): 0 replace, 1 intersect (others: replace) */
static vb_i64 gp_SetClipRectI(vb_i32 argc, vb_dllarg *a)
{
    GpObj *g = argc > 4 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr;
    if (!g) return 2;
    QRectF r = g->tr.mapRect(QRectF(A(&a[1]), A(&a[2]), A(&a[3]), A(&a[4])));
    if (argc > 5 && A(&a[5]) == 1 && g->hasclip) g->clip = g->clip.intersected(r);
    else g->clip = r;
    g->hasclip = true;
    return 0;
}
static vb_i64 gp_BeginContainer2(vb_i32 argc, vb_dllarg *a)
{
    GpObj *g = argc > 1 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr;
    if (!g) return 2;
    g->states.push_back({ g->tr, g->clip, g->hasclip });
    gp_out(&a[1], (vb_i32)g->states.size());
    return 0;
}
static vb_i64 gp_EndContainer(vb_i32 argc, vb_dllarg *a)
{
    GpObj *g = argc > 1 ? gp_of((vb_i32)A(&a[0]), 2) : nullptr;
    vb_i32 st = argc > 1 ? (vb_i32)A(&a[1]) : 0;
    if (!g || st < 1 || st > (vb_i32)g->states.size()) return 2;
    const GpState &s = g->states[st - 1];
    g->tr = s.tr; g->clip = s.clip; g->hasclip = s.hasclip;
    g->states.resize(st - 1);
    return 0;
}

/* effects: the blur of GDI+ 1.1 ({633C80A4-1843-482B-9EF2-BE2834C5FDD4}: radius, expandEdge); others do nothing */
static vb_i64 gp_CreateEffect(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 2;
    GpObj o; o.type = GPT_EFFECT; o.effect = (vb_u32)A(&a[0]);
    gp_out(&a[4], gp_new(o));
    return 0;
}
static vb_i64 gp_SetEffectParameters(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 2 ? gp_of((vb_i32)A(&a[0]), GPT_EFFECT) : nullptr;
    if (!o) return 2;
    const float *p = (const float *)vb_dllarg_ptr(&a[1], 4);
    if (p) o->radius = p[0];
    return 0;
}
static vb_i64 gp_BitmapApplyEffect(vb_i32 argc, vb_dllarg *a)
{
    GpObj *im = argc > 1 ? gp_of((vb_i32)A(&a[0]), 1) : nullptr, *ef = argc > 1 ? gp_of((vb_i32)A(&a[1]), GPT_EFFECT) : nullptr;
    if (!im || !ef) return 2;
    if (ef->effect != 0x633C80A4u || ef->radius <= 0) return 0;
    int r = std::max(1, (int)std::lround(ef->radius));
    QImage src = im->img.convertToFormat(QImage::Format_ARGB32_Premultiplied), dst = src;
    int w = src.width(), h = src.height();
    for (int pass = 0; pass < 2; pass++) {      /* a box blur, horizontal then vertical */
        const QImage &in = pass ? dst : src;
        QImage out(w, h, QImage::Format_ARGB32_Premultiplied);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int s[4] = { 0, 0, 0, 0 }, n = 0;
                for (int k = -r; k <= r; k++) {
                    int xx = pass ? x : x + k, yy = pass ? y + k : y;
                    if (xx < 0 || yy < 0 || xx >= w || yy >= h) continue;
                    QRgb c = ((const QRgb *)in.constScanLine(yy))[xx];
                    s[0] += qRed(c); s[1] += qGreen(c); s[2] += qBlue(c); s[3] += qAlpha(c); n++;
                }
                ((QRgb *)out.scanLine(y))[x] = qRgba(s[0] / n, s[1] / n, s[2] / n, s[3] / n);
            }
        dst = out;
    }
    im->img = dst.convertToFormat(QImage::Format_ARGB32);
    return 0;
}
/* GdipCloneBitmapAreaI(x, y, w, h, format, src, dst) */
static vb_i64 gp_CloneBitmapAreaI(vb_i32 argc, vb_dllarg *a)
{
    GpObj *o = argc > 6 ? gp_of((vb_i32)A(&a[5]), 1) : nullptr;
    if (!o) return 2;
    QRect r((int)A(&a[0]), (int)A(&a[1]), (int)A(&a[2]), (int)A(&a[3]));
    if (!o->img.rect().contains(r)) return 2;
    vb_i32 fmt = (vb_i32)A(&a[4]);
    return gp_img_ret(&a[6], o->img.copy(r), fmt ? fmt : o->pixfmt);
}
/* streams (IStream of ole32): not in the runtime - NotImplemented */
static vb_i64 gp_not_impl(vb_i32, vb_dllarg *) { return 6; }
