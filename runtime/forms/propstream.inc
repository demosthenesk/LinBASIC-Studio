/* propstream.inc - the property stream of msvbvm60 (Phase 21): PropertyBag.Contents, and what a container keeps of
 * a user control of an .ocx (IPersistStreamInit). The same bytes as VB6 (oracles DEV-21/pbag: PropertyBag.Contents,
 * DEV-21/axocx: the stream of UCDemo1 in OcxCli.exe; the writer and the hash read in msvbvm60 at 0x729bc4e9 ...):
 *   u32 0xB293 (low 16 bits; bits 16-25 and 31: flags, 0 here), u32 the size of the stream with these 8 bytes;
 *   each property: u16 its VARTYPE, u16 the length of its name, u32 the hash of its lower-case name
 *   (h = rol(h, 13) ^ c), i32 the offset of the next property (the last one: back to the first), the name in lower
 *   case (UTF-16), the value, padded to 4 bytes. Values: Integer, Long, Single, Double, Currency, Date, Boolean (2
 *   bytes), Byte, String (u32 its characters, UTF-16), Byte arrays (VT_ARRAY | VT_UI1: u16 dimensions, then for each
 *   u32 its elements and i32 its lower bound, then the bytes; other arrays are error 328), objects (VT_DISPATCH:
 *   the CLSID and what the object's IPersistStream writes - StdFont: version 1, charset u16, flags (italic 2,
 *   underline 4, strikethrough 8), weight u16, size u32 (points * 10000), name (a length byte, ANSI); StdPicture:
 *   "lt\0\0", u32 the size, the picture's file (a bitmap: VB6's own BMP); Nothing: 16 zero bytes).
 * Included by vbforms.cpp (after uctl.inc). */

static const unsigned char PS_CLSID_FONT[16] = { 0x03, 0x52, 0xe3, 0x0b, 0x91, 0x8f, 0xce, 0x11, 0x9d, 0xe3, 0x00, 0xaa, 0x00, 0x4b, 0xb8, 0x51 };
static const unsigned char PS_CLSID_PICTURE[16] = { 0x04, 0x52, 0xe3, 0x0b, 0x91, 0x8f, 0xce, 0x11, 0x9d, 0xe3, 0x00, 0xaa, 0x00, 0x4b, 0xb8, 0x51 };

static void ps_put(QByteArray &b, const void *p, int n) { b.append((const char *)p, n); }
static void ps_u32(QByteArray &b, vb_u32 v) { ps_put(b, &v, 4); }
static void ps_u16(QByteArray &b, vb_u16 v) { ps_put(b, &v, 2); }

/* StdFont's IPersistStream */
static QByteArray ps_font_bytes(const VFont &f)
{
    QByteArray b;
    b.append((char)1);
    ps_u16(b, (vb_u16)(f.charset || f.cs_given ? f.charset : 1));   /* (not given: DEFAULT_CHARSET, VB6's pb.bin) */
    b.append((char)((f.italic ? 2 : 0) | (f.underline ? 4 : 0) | (f.strike ? 8 : 0)));
    ps_u16(b, (vb_u16)(f.bold ? (f.weight > 400 ? f.weight : 700) : (f.weight < 700 ? f.weight : 400)));
    ps_u32(b, (vb_u32)std::lround(f.size * 10000.0));
    QByteArray name = f.name.toLocal8Bit().left(255);
    b.append((char)name.size());
    b.append(name);
    return b;
}
static bool ps_font_parse(const unsigned char *p, int n, VFont *f, int *used)
{
    if (n < 10 || p[0] != 1) return false;
    vb_u16 cs, w; vb_u32 sz;
    memcpy(&cs, p + 1, 2); memcpy(&w, p + 4, 2); memcpy(&sz, p + 6, 4);
    int nl = p[10];
    if (11 + nl > n) return false;
    f->charset = cs; f->cs_given = true; f->italic = p[3] & 2; f->underline = p[3] & 4; f->strike = p[3] & 8;
    f->weight = w; f->bold = w >= 600;
    f->size = sz / 10000.0;
    f->name = QString::fromLocal8Bit((const char *)p + 11, nl);
    if (used) *used = 11 + nl;
    return true;
}
/* a picture as VB6 keeps a bitmap: its own BMP (BITMAPFILEHEADER, BITMAPINFOHEADER without resolution, 24 bits) */
static QByteArray ps_bmp(const QImage &src)
{
    QImage img = src.convertToFormat(QImage::Format_RGB888);
    int w = img.width(), h = img.height(), stride = (w * 3 + 3) & ~3;
    QByteArray px;
    px.reserve(stride * h);
    for (int y = h - 1; y >= 0; y--) {
        const uchar *s = img.constScanLine(y);
        QByteArray row(stride, '\0');
        for (int x = 0; x < w; x++) { row[x * 3] = (char)s[x * 3 + 2]; row[x * 3 + 1] = (char)s[x * 3 + 1]; row[x * 3 + 2] = (char)s[x * 3]; }
        px.append(row);
    }
    QByteArray b("BM");
    ps_u32(b, (vb_u32)(54 + px.size())); ps_u32(b, 0); ps_u32(b, 54);
    ps_u32(b, 40); ps_u32(b, (vb_u32)w); ps_u32(b, (vb_u32)h); ps_u16(b, 1); ps_u16(b, 24); ps_u32(b, 0);
    ps_u32(b, (vb_u32)px.size()); ps_u32(b, 0); ps_u32(b, 0); ps_u32(b, 0); ps_u32(b, 0);
    b.append(px);
    return b;
}
static QByteArray ps_picture_bytes(const Pic *p)
{
    QByteArray file = p && !p->img.isNull() ? ps_bmp(p->img) : QByteArray();
    QByteArray b("lt\0\0", 4);
    ps_u32(b, (vb_u32)file.size());
    b.append(file);
    return b;
}
static vbobj ps_picture_parse(const unsigned char *p, int n)
{
    if (n < 8 || p[0] != 'l' || p[1] != 't') return new_pic(QImage(), 0);
    vb_u32 sz; memcpy(&sz, p + 4, 4);
    if ((int)sz > n - 8) sz = (vb_u32)(n - 8);
    QByteArray file((const char *)p + 8, (int)sz);
    QImage img;
    img.loadFromData(file);
    int type = file.startsWith("BM") ? 1 : (file.size() > 4 && file[0] == 0 && file[2] == 1) ? 3 : 1;
    return new_pic(img, img.isNull() ? 0 : type);
}

/* the stream */
/* an object of COM in the stream (a StdPicture a client gave the control ...): its CLSID and its IPersistStream's data,
   by OleSaveToStream (ocxsrv.c sets it; VB6 writes them so: ppcli.c, a Picture of OleLoadPicture) */
static int (*ps_com_object)(vbobj o, void **bytes, int *n);
extern "C" void vbf_ps_com_saver(int (*fn)(vbobj o, void **bytes, int *n)) { ps_com_object = fn; }

struct PsWriter {
    QByteArray b;
    int first = -1, last = -1;
    bool ctl = false;                           /* a control's stream (IPersistStreamInit): its objects are VT_UNKNOWN */
    PsWriter() { ps_u32(b, 0xB293); ps_u32(b, 0); }
    /* 0, or the error of VB6 (328: an array, 330: an object without persistence) */
    int add(const std::string &key, const vbvar &v)
    {
        QString name = QString::fromUtf8(key.c_str()).toLower();
        QByteArray val;
        vb_u16 vt = (vb_u16)v.vt;
        switch (v.vt) {
        case VT_EMPTY: case VT_NULL: break;
        case VT_I2: ps_put(val, &v.u.i, 2); break;
        case VT_BOOL: { vb_i16 t = v.u.i ? -1 : 0; ps_put(val, &t, 2); break; }
        case VT_I4: case VT_ERROR: ps_put(val, &v.u.l, 4); break;
        case VT_R4: ps_put(val, &v.u.f, 4); break;
        case VT_R8: case VT_DATE: ps_put(val, &v.u.d, 8); break;
        case VT_CY: ps_put(val, &v.u.cy, 8); break;
        case VT_UI1: val.append((char)v.u.b); break;
        case VT_BSTR: ps_u32(val, (vb_u32)v.u.s.len); ps_put(val, v.u.s.p, v.u.s.len * 2); break;
        case VT_DISPATCH: {
            vbobj o = vb_oid(v.u.o);
            if (ctl) vt = 13;                   /* (VB6's OcxCli3.exe, oracle DEV-21/axocx2) */
            const unsigned char zero[16] = { 0 };
            if (!o) { ps_put(val, zero, 16); break; }
            if (VFont *f = font_in(o)) { ps_put(val, PS_CLSID_FONT, 16); val.append(ps_font_bytes(*f)); break; }
            if (Pic *p = pic_of(o)) { ps_put(val, PS_CLSID_PICTURE, 16); val.append(ps_picture_bytes(p)); break; }
            void *cd = nullptr; int cn = 0;
            if (vb_is_com(o) && ps_com_object && ps_com_object(o, &cd, &cn) && cd && cn >= 16) {
                ps_put(val, cd, cn); free(cd); break;
            }
            free(cd);
            return 330;
        }
        default:
            if (v.vt == (VT_ARRAY | VT_UI1)) {
                vbarr a = { 0 };
                vb_v2arr(v, &a, VT_UI1);
                ps_u16(val, (vb_u16)(a.nd ? a.nd : 1));
                for (int d = 0; d < (a.nd ? a.nd : 1); d++) {
                    vb_i32 cnt = a.nd ? a.ub[d] - a.lb[d] + 1 : 0;
                    ps_u32(val, (vb_u32)(cnt < 0 ? 0 : cnt)); ps_u32(val, (vb_u32)(a.nd ? a.lb[d] : 0));
                }
                ps_put(val, a.data, a.n);
                vb_afree(&a);
                break;
            }
            if (v.vt & VT_ARRAY) return 328;
            return 330;
        }
        int at = b.size();
        vb_u32 h = 0;
        for (QChar c : name) h = ((h << 13) | (h >> 19)) ^ c.unicode();
        ps_u16(b, vt); ps_u16(b, (vb_u16)name.size()); ps_u32(b, h); ps_u32(b, 0);
        ps_put(b, name.utf16(), name.size() * 2);
        b.append(val);
        while (b.size() & 3) b.append('\0');
        if (first < 0) first = at;
        else { vb_i32 off = at - last; memcpy(b.data() + last + 8, &off, 4); }
        last = at;
        return 0;
    }
    QByteArray finish()
    {
        if (last >= 0) { vb_i32 back = first - last; memcpy(b.data() + last + 8, &back, 4); }
        vb_u32 size = (vb_u32)b.size();
        memcpy(b.data() + 4, &size, 4);
        return b;
    }
};

/* the properties of a stream into a bag (its written properties, in their order); false: not such a stream */
static bool ps_read(PropBag *bag, const unsigned char *d, int n)
{
    if (n < 8) return false;
    vb_u32 magic, size;
    memcpy(&magic, d, 4); memcpy(&size, d + 4, 4);
    if ((magic & 0xFFFF) != 0xB293) return false;
    int len = (int)std::min<vb_u32>(size, (vb_u32)n);
    int at = 8;
    while (at + 12 <= len) {
        vb_u16 vt, nl; vb_i32 off;
        memcpy(&vt, d + at, 2); memcpy(&nl, d + at + 2, 2); memcpy(&off, d + at + 8, 4);
        nl &= 0x3FF;
        int p = at + 12, end = off > 0 ? std::min(at + off, len) : len;
        if (p + nl * 2 > len) break;
        QString name = QString::fromUtf16((const char16_t *)(d + p), nl);
        p += nl * 2;
        vbvar v = vb_v_empty();
        vb_i32 m = vb_mark();
        auto fits = [&](int k) { return p + k <= end; };
        switch (vt) {
        case VT_EMPTY: break;
        case VT_NULL: v = vb_v_null(); break;
        case VT_I2: if (fits(2)) { vb_i16 t; memcpy(&t, d + p, 2); v = vb_v_i(t); } break;
        case VT_BOOL: if (fits(2)) { vb_i16 t; memcpy(&t, d + p, 2); v = vb_v_bool(t ? -1 : 0); } break;
        case VT_I4: if (fits(4)) { vb_i32 t; memcpy(&t, d + p, 4); v = vb_v_l(t); } break;
        case VT_ERROR: if (fits(4)) { v.vt = VT_ERROR; memcpy(&v.u.l, d + p, 4); } break;
        case VT_R4: if (fits(4)) { float t; memcpy(&t, d + p, 4); v = vb_v_f(t); } break;
        case VT_R8: if (fits(8)) { double t; memcpy(&t, d + p, 8); v = vb_v_d(t); } break;
        case VT_DATE: if (fits(8)) { double t; memcpy(&t, d + p, 8); v = vb_v_date(t); } break;
        case VT_CY: if (fits(8)) { vb_i64 t; memcpy(&t, d + p, 8); v = vb_v_c(t); } break;
        case VT_UI1: if (fits(1)) v = vb_v_byte(d[p]); break;
        case VT_BSTR: if (fits(4)) {
            vb_u32 c; memcpy(&c, d + p, 4);
            if (fits(4 + (int)c * 2)) v = vstr(QString::fromUtf16((const char16_t *)(d + p + 4), (int)c));
            break;
        }
        case VT_DISPATCH: case 13: if (fits(16)) {   /* (13: VT_UNKNOWN) */
            static const unsigned char zero[16] = { 0 };
            if (!memcmp(d + p, zero, 16)) { v.vt = VT_DISPATCH; v.u.o = nullptr; break; }
            if (!memcmp(d + p, PS_CLSID_FONT, 16)) {
                VFont f;
                if (ps_font_parse(d + p + 16, end - p - 16, &f, nullptr)) {
                    vbobj fo = vb_onew(&CLS_FONT);
                    ((FontRef *)fo->ext)->own = f;
                    v = vb_v_obj(fo);
                }
                break;
            }
            if (!memcmp(d + p, PS_CLSID_PICTURE, 16)) { v = vb_v_obj(ps_picture_parse(d + p + 16, end - p - 16)); break; }
            break;                              /* (an object of another class: not read) */
        }
        default:
            if (vt == (VT_ARRAY | VT_UI1) && fits(2)) {
                vb_u16 nd; memcpy(&nd, d + p, 2);
                int q = p + 2;
                if (nd >= 1 && nd <= 8 && q + nd * 8 <= end) {
                    vb_i32 lb[8], ub[8]; vb_i64 total = 1;
                    for (int k = 0; k < nd; k++) {
                        vb_u32 cnt; vb_i32 l; memcpy(&cnt, d + q, 4); memcpy(&l, d + q + 4, 4); q += 8;
                        lb[k] = l; ub[k] = l + (vb_i32)cnt - 1; total *= cnt;
                    }
                    vbarr r = { 0 };
                    if (total > 0 && q + total <= end) {
                        if (nd == 1) vb_aredim(&r, 1, VBA_PLAIN, 0, 1, lb[0], ub[0]);
                        else if (nd == 2) vb_aredim(&r, 1, VBA_PLAIN, 0, 2, lb[0], ub[0], lb[1], ub[1]);
                        else vb_aredim(&r, 1, VBA_PLAIN, 0, 1, 0, (vb_i32)total - 1);
                        memcpy(r.data, d + q, (size_t)total);
                    } else { r.nd = 1; r.esz = 1; r.kind = VBA_PLAIN; r.lb[0] = 0; r.ub[0] = -1; r.mul[0] = 1; }
                    v = vb_v_arr(&r, VT_UI1);
                    vb_afree(&r);
                }
            }
            break;
        }
        std::string key = lower(name.toUtf8().constData());
        if (!bag->written.count(key)) bag->order.push_back(key);
        vbvar &slot = bag->written[key];
        vb_vfree(&slot);
        slot = vb_v_empty();
        vb_vset(&slot, v);
        bag->names[key] = name.toUtf8().constData();
        vb_release(m);
        if (off <= 0) break;                    /* the last one points back to the first */
        at += off;
    }
    return true;
}

/* the stream of a bag's written properties (extents: the _ExtentX / _ExtentY of a control first, HIMETRIC) */
static QByteArray ps_write(PropBag *bag, const vb_i32 *extx, const vb_i32 *exty, int *err)
{
    PsWriter w;
    w.ctl = extx != nullptr;
    if (extx) w.add("_extentx", vb_v_l(*extx));
    if (exty) w.add("_extenty", vb_v_l(*exty));
    for (const std::string &k : bag->order) {
        auto it = bag->written.find(k);
        if (it == bag->written.end()) continue;
        auto nm = bag->names.find(k);
        int e = w.add(nm != bag->names.end() ? nm->second : k, it->second);
        if (e && err && !*err) *err = e;
    }
    return w.finish();
}
