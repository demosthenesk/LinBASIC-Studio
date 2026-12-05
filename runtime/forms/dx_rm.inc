/* dx_rm.inc - Direct3D Retained Mode of DirectX 7 for VB (Phase 19; part of dx.inc): Direct3DRM3, frames, mesh
 * builders, meshes, faces, lights, materials, textures, devices, viewports, picking, animations, interpolators,
 * shadows, wraps. Our own: the scene is drawn by the rasterizer of dx_rmr.inc into the memory of a DirectDraw
 * surface or of the device of a clipper (the same pixels on Linux and Windows), the .x files are read by dx_rmx.inc.
 *
 * What VB6 does with dx7vb.dll and d3drm.dll of DirectX 7 is what these do (VB6 oracles VB-TESTS/DEV-19): the class
 * names (GetClassName "Frame", "Builder" ...), the defaults (device: flat quality, 32 shades, dither on; viewport:
 * field 0.5, front 1, back 100, uniform scaling; light: range 256, umbra 0.4, penumbra 0.5, attenuation 1 0 0),
 * Nothing as a reference frame is the scene (world coordinates), the transformations (AddRotation BEFORE: R * M,
 * AFTER: M * R, row vectors), Move/Tick (velocity * delta, rotation theta * delta), the projection of the viewport
 * (a square plane of +-field at the front plane, scaled by the larger side when uniform), the lighting (dx_rmr.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#define D3DRMERR_BADOBJECT   ((DXHR)0x8876030D)
#define D3DRMERR_BADTYPE     ((DXHR)0x8876030E)
#define D3DRMERR_FACEUSED    ((DXHR)0x88760310)
#define D3DRMERR_NOTFOUND    ((DXHR)0x88760311)
#define D3DRMERR_FILENOTFOUND ((DXHR)0x88760313)
#define D3DRMERR_BADFILE     ((DXHR)0x88760314)
#define D3DRMERR_BADDEVICE   ((DXHR)0x88760315)
#define D3DRMERR_BADVALUE    ((DXHR)0x88760316)
#define D3DRMERR_NOSUCHKEY   ((DXHR)0x88760328)
#define D3DRMERR_NOTCREATEDFROMDDS_ ((DXHR)0x88760327)

/* the interfaces of the library the program implements (Implements Direct3DRMFrameMoveCallback3 ...) */
static bool dx_callback_iid(const char *iid)
{
    for (size_t i = 0; i < sizeof dx_ifaces / sizeof dx_ifaces[0]; i++)
        if (strstr(dx_ifaces[i].name, "Callback") && dx_ifaces[i].cls->comvts && !strcasecmp(dx_ifaces[i].cls->comvts[0]->iid, iid)) return true;
    return false;
}

/* ---------------------------------------------------------------- math: row vectors, p' = p * M (D3DRM) */
struct RV { float x, y, z; };
static inline RV rv(float x, float y, float z) { return RV{ x, y, z }; }
static inline RV operator+(RV a, RV b) { return rv(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline RV operator-(RV a, RV b) { return rv(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline RV operator*(RV a, float s) { return rv(a.x * s, a.y * s, a.z * s); }
static inline float rdot(RV a, RV b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline RV rcross(RV a, RV b) { return rv(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float rlen(RV a) { return std::sqrt(rdot(a, a)); }
static inline RV rnorm(RV a) { float l = rlen(a); return l > 0 ? a * (1.0f / l) : a; }
static inline RV rv_of(const DX_D3DVECTOR &v) { return rv(v.x, v.y, v.z); }
static inline void rv_out(RV a, DX_D3DVECTOR *v) { v->x = a.x; v->y = a.y; v->z = a.z; }
struct RM4 { float m[4][4]; };
static RM4 rm_id() { RM4 r; memset(&r, 0, sizeof r); r.m[0][0] = r.m[1][1] = r.m[2][2] = r.m[3][3] = 1; return r; }
static RM4 rm_mul(const RM4 &a, const RM4 &b)     /* a, then b */
{
    RM4 r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + a.m[i][3] * b.m[3][j];
    return r;
}
static RV rm_xf(const RM4 &m, RV p)
{
    float x = p.x * m.m[0][0] + p.y * m.m[1][0] + p.z * m.m[2][0] + m.m[3][0];
    float y = p.x * m.m[0][1] + p.y * m.m[1][1] + p.z * m.m[2][1] + m.m[3][1];
    float z = p.x * m.m[0][2] + p.y * m.m[1][2] + p.z * m.m[2][2] + m.m[3][2];
    float w = p.x * m.m[0][3] + p.y * m.m[1][3] + p.z * m.m[2][3] + m.m[3][3];
    if (w != 1 && w != 0) { x /= w; y /= w; z /= w; }
    return rv(x, y, z);
}
static RV rm_xfv(const RM4 &m, RV v)
{
    return rv(v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0], v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1],
              v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2]);
}
static RM4 rm_inv(const RM4 &a)
{
    const float *m = &a.m[0][0];
    float inv[16];
    inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
    float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
    RM4 r = rm_id();
    if (det == 0) return r;
    det = 1.0f / det;
    for (int i = 0; i < 16; i++) (&r.m[0][0])[i] = inv[i] * det;
    return r;
}
/* the rotation by theta about an axis (the rows: where the axes go) */
static RM4 rm_rot(RV axis, float th)
{
    RV n = rnorm(axis);
    float c = std::cos(th), s = std::sin(th), t = 1 - c;
    RM4 r = rm_id();
    RV e[3] = { rv(1, 0, 0), rv(0, 1, 0), rv(0, 0, 1) };
    for (int i = 0; i < 3; i++) {
        RV v = e[i];
        RV o = v * c + rcross(n, v) * s + n * (rdot(n, v) * t);
        r.m[i][0] = o.x; r.m[i][1] = o.y; r.m[i][2] = o.z;
    }
    return r;
}
static RM4 rm_trans(float x, float y, float z) { RM4 r = rm_id(); r.m[3][0] = x; r.m[3][1] = y; r.m[3][2] = z; return r; }
static RM4 rm_scale(float x, float y, float z) { RM4 r = rm_id(); r.m[0][0] = x; r.m[1][1] = y; r.m[2][2] = z; return r; }
static RM4 rm_combine(const RM4 &cur, const RM4 &t, vb_i32 how)
{
    if (how == 1) return rm_mul(t, cur);          /* D3DRMCOMBINE_BEFORE */
    if (how == 2) return rm_mul(cur, t);          /* AFTER */
    return t;                                     /* REPLACE */
}
static RV rm_row(const RM4 &m, int i) { return rv(m.m[i][0], m.m[i][1], m.m[i][2]); }
static void rm_setrow(RM4 &m, int i, RV v) { m.m[i][0] = v.x; m.m[i][1] = v.y; m.m[i][2] = v.z; }
/* a quaternion (s, v) as a rotation matrix */
static RM4 rm_quat(float s, RV v)
{
    float l = std::sqrt(s * s + rdot(v, v));
    if (l > 0) { s /= l; v = v * (1 / l); }
    float x = v.x, y = v.y, z = v.z, w = s;
    RM4 r = rm_id();
    r.m[0][0] = 1 - 2 * (y * y + z * z); r.m[0][1] = 2 * (x * y + z * w); r.m[0][2] = 2 * (x * z - y * w);
    r.m[1][0] = 2 * (x * y - z * w); r.m[1][1] = 1 - 2 * (x * x + z * z); r.m[1][2] = 2 * (y * z + x * w);
    r.m[2][0] = 2 * (x * z + y * w); r.m[2][1] = 2 * (y * z - x * w); r.m[2][2] = 1 - 2 * (x * x + y * y);
    return r;
}
/* colors: 0xAARRGGBB of floats 0..1 (truncated, as D3DRMCreateColorRGB) */
static vb_u32 rm_cbyte(float v) { return v <= 0 ? 0u : v >= 1 ? 255u : (vb_u32)(v * 255.0f); }
static vb_u32 rm_rgba(float r, float g, float b, float a) { return rm_cbyte(a) << 24 | rm_cbyte(r) << 16 | rm_cbyte(g) << 8 | rm_cbyte(b); }

/* ---------------------------------------------------------------- the objects */
struct RmObj : DxImpl {
    dxif *me = nullptr;                          /* the object's interface (no reference) */
    QString name; vb_i32 app = 0;
    std::vector<std::pair<vbobj, vbobj>> destroy;   /* AddDestroyCallback: the program's objects */
    virtual const char *klass() const = 0;
    ~RmObj() override;
};
static std::unordered_set<RmObj *> rm_objs;     /* GetNamedObject, EnumerateObjects */
RmObj::~RmObj()
{
    rm_objs.erase(this);
    for (auto &d : destroy) { if (d.first) vb_orelease(d.first); if (d.second) vb_orelease(d.second); }
}
template <class T> static dxif *rm_new(const char *iface, T *impl)
{
    dxif *p = dx_new(iface, impl);
    if (p) { impl->me = p; rm_objs.insert(impl); }
    return p;
}
static RmObj *rm_obj(dxif *p) { return dx_impl<RmObj>(p); }
static void rm_set(dxif **slot, dxif *v) { if (v == *slot) return; dx_keep(v); dx_drop(slot); *slot = v; }
/* an [out] object: a counted reference of one we keep */
static DXHR rm_out(dxif *p, dxif **ret) { *ret = p; dx_keep(p); return DX_OK; }
/* the program's object of a callback (a wrapper of dx_hook_iface): kept by us */
static vbobj rm_sink(dxif *fn) { if (!fn || !fn->owner) return nullptr; vb_oaddref(fn->owner); return fn->owner; }

/* the arrays of the library (FrameArray, VisualArray ...): references */
struct RmArr : DxImpl {
    std::vector<dxif *> items;
    ~RmArr() override { for (dxif *p : items) dx_release(p); }
    void add(dxif *p) { if (p) { dx_keep(p); items.push_back(p); } }
};
static dxif *rm_arr_new(const char *iface, const std::vector<dxif *> &l)
{
    RmArr *a = new RmArr;
    for (dxif *p : l) a->add(p);
    return dx_new(iface, a);
}
DXM(Direct3DRMObjectArray, GetSize)(dxif *self, vb_i32 *retV)
{
    RmArr *a = dx_impl<RmArr>(self);
    *retV = a ? (vb_i32)a->items.size() : 0;
    return DX_OK;
}
DXM(Direct3DRMObjectArray, GetElement)(dxif *self, vb_i32 index, dxif **retV)
{
    RmArr *a = dx_impl<RmArr>(self);
    *retV = nullptr;
    if (!a || index < 0 || index >= (vb_i32)a->items.size()) return D3DRMERR_BADVALUE;
    return rm_out(a->items[(size_t)index], retV);
}

/* the program's arrays: the elements of a Variant array (a vbarr) */
static vbarr *rm_varr(vbvar *v)
{
    if (!v || !(v->vt & VT_ARRAY) || !v->u.a) return nullptr;
    vbvar *x = v;
    vbarr *a = x->u.a;
    return a->data ? a : nullptr;
}
template <class T> static bool rm_aget(vbarr *a, vb_i32 i, T *out)
{
    if (!a || i < 0 || i >= a->n || a->esz < (vb_i32)sizeof(T)) return false;
    memcpy(out, (vb_u8 *)a->data + (size_t)i * a->esz, sizeof(T));
    return true;
}
template <class T> static bool rm_aput(vbarr *a, vb_i32 i, const T &v)
{
    if (!a || i < 0 || i >= a->n || a->esz < (vb_i32)sizeof(T)) return false;
    memcpy((vb_u8 *)a->data + (size_t)i * a->esz, &v, sizeof(T));
    return true;
}

/* ---------------------------------------------------------------- Direct3DRMObject (the members all have) */
DXM(Direct3DRMObject, SetName)(dxif *self, vb_wchar *name)
{
    RmObj *o = rm_obj(self);
    if (!o) return D3DRMERR_BADOBJECT;
    o->name = dx_str(name);
    return DX_OK;
}
DXM(Direct3DRMObject, GetName)(dxif *self, vb_wchar **name)
{
    RmObj *o = rm_obj(self);
    if (!o) return D3DRMERR_BADOBJECT;
    *name = dx_bstr(o->name);
    return DX_OK;
}
DXM(Direct3DRMObject, GetClassName)(dxif *self, vb_wchar **name)
{
    RmObj *o = rm_obj(self);
    if (!o) return D3DRMERR_BADOBJECT;
    *name = dx_bstr(QString::fromLatin1(o->klass()));
    return DX_OK;
}
DXM(Direct3DRMObject, SetAppData)(dxif *self, vb_i32 data)
{
    RmObj *o = rm_obj(self);
    if (!o) return D3DRMERR_BADOBJECT;
    o->app = data;
    return DX_OK;
}
DXM(Direct3DRMObject, GetAppData)(dxif *self, vb_i32 *data)
{
    RmObj *o = rm_obj(self);
    if (!o) return D3DRMERR_BADOBJECT;
    *data = o->app;
    return DX_OK;
}
DXM(Direct3DRMObject, AddDestroyCallback)(dxif *self, dxif *fn, dxif *arg)
{
    RmObj *o = rm_obj(self);
    if (!o || !fn) return D3DRMERR_BADOBJECT;
    o->destroy.push_back({ rm_sink(fn), rm_sink(arg) });
    return DX_OK;
}
DXM(Direct3DRMObject, DeleteDestroyCallback)(dxif *self, dxif *fn, dxif *args)
{
    RmObj *o = rm_obj(self);
    if (!o || !fn) return D3DRMERR_BADOBJECT;
    for (size_t i = 0; i < o->destroy.size(); i++)
        if (o->destroy[i].first == fn->owner && o->destroy[i].second == (args ? args->owner : nullptr)) {
            if (o->destroy[i].first) vb_orelease(o->destroy[i].first);
            if (o->destroy[i].second) vb_orelease(o->destroy[i].second);
            o->destroy.erase(o->destroy.begin() + (long)i);
            return DX_OK;
        }
    return D3DRMERR_NOTFOUND;
}
static DXHR rm_clone(dxif *self, dxif **retV);
DXM(Direct3DRMObject, CloneObject)(dxif *self, dxif **retV) { return rm_clone(self, retV); }

/* ---------------------------------------------------------------- textures */
static QStringList rm_search;                    /* SetSearchPath, AddSearchPath (';' separated) */
static vb_i32 rm_deftexcolors = 8, rm_deftexshades = 16;
struct RmTex : RmObj {
    int w = 0, h = 0;
    std::vector<vb_u32> px;                      /* 0xAARRGGBB */
    vb_i32 ox = 0, oy = 0, dscale = 1, dtrans = 0; float dw = 1, dh = 1; vb_u32 tcolor = 0xFF000000u;
    vb_i32 colors = rm_deftexcolors, shades = rm_deftexshades, cimp = 0, cflags = 0;
    dxif *surf = nullptr;                        /* CreateTextureFromSurface (a reference) */
    QString file;
    const char *klass() const override { return "Texture"; }
    ~RmTex() override { dx_drop(&surf); }
};
/* a file of the program: as given, in the folder of the program, in the search path */
static QString rm_find(const QString &f0, const QString &also = QString())
{
    QString f = native(f0);
    if (f.isEmpty()) return QString();
    if (QFileInfo::exists(f)) return f;
    QString b = QFileInfo(f).fileName();
    QStringList dirs;
    if (!also.isEmpty()) dirs << also;
    dirs << rm_search;
    for (const QString &d : dirs) {
        QString p = QDir(native(d)).filePath(f);
        if (QFileInfo::exists(p)) return p;
        p = QDir(native(d)).filePath(b);
        if (QFileInfo::exists(p)) return p;
    }
    /* the names of Windows are not case sensitive: the file as it is in its folder */
    QFileInfo fi(f);
    QDir dir = fi.dir();
    for (const QString &e : dir.entryList(QDir::Files))
        if (!e.compare(fi.fileName(), Qt::CaseInsensitive)) return dir.filePath(e);
    return QString();
}
static bool rm_tex_image(RmTex *t, const QImage &img0)
{
    if (img0.isNull()) return false;
    QImage img = img0.convertToFormat(QImage::Format_ARGB32);
    t->w = img.width(); t->h = img.height();
    t->px.resize((size_t)t->w * t->h);
    for (int y = 0; y < t->h; y++) memcpy(&t->px[(size_t)y * t->w], img.constScanLine(y), (size_t)t->w * 4);
    return true;
}
static void rm_tex_from_surface(RmTex *t)
{
    DxSurf *s = dx_impl<DxSurf>(t->surf);
    if (!s) return;
    const vb_u8 (*pal)[4] = dx_palette_of(s);
    t->w = s->w; t->h = s->h;
    t->px.resize((size_t)t->w * t->h);
    for (int y = 0; y < t->h; y++)
        for (int x = 0; x < t->w; x++) {
            vb_u32 v = dx_get(s, x, y);
            vb_u32 a = 0xFF000000u;
            if (s->pf.a) { int sh = dx_shift(s->pf.a), n = dx_bits(s->pf.a); vb_u32 c = (v & s->pf.a) >> sh; a = (n >= 8 ? c >> (n - 8) : c * 255 / ((1u << n) - 1)) << 24; }
            t->px[(size_t)y * t->w + x] = a | dx_rgb(s, v, pal);
        }
}
static dxif *rm_tex_load(const QString &name, DXHR *hr)
{
    QString p = rm_find(name);
    QImage img;
    if (!p.isEmpty()) img.load(p);
    if (img.isNull()) { *hr = D3DRMERR_FILENOTFOUND; return nullptr; }
    RmTex *t = new RmTex;
    rm_tex_image(t, img);
    t->file = p;
    t->name = name;
    *hr = DX_OK;
    return rm_new("Direct3DRMTexture3", t);
}
static RmTex *rm_tex(dxif *p) { return dx_impl<RmTex>(p); }
DXM(Direct3DRMTexture3, Changed)(dxif *self, vb_i32 flags, vb_i32 nRects, vbvar *rects)
{
    (void)flags; (void)nRects; (void)rects;
    RmTex *t = rm_tex(self);
    if (!t) return D3DRMERR_BADOBJECT;
    if (t->surf) rm_tex_from_surface(t);
    return DX_OK;
}
DXM(Direct3DRMTexture3, GenerateMIPMap)(dxif *self) { return rm_tex(self) ? DX_OK : D3DRMERR_BADOBJECT; }
DXM(Direct3DRMTexture3, GetCacheFlags)(dxif *self, vb_i32 *ret) { RmTex *t = rm_tex(self); *ret = t ? t->cflags : 0; return DX_OK; }
DXM(Direct3DRMTexture3, GetCacheImportance)(dxif *self, vb_i32 *ret) { RmTex *t = rm_tex(self); *ret = t ? t->cimp : 0; return DX_OK; }
DXM(Direct3DRMTexture3, SetCacheOptions)(dxif *self, vb_i32 importance, vb_i32 flags)
{ RmTex *t = rm_tex(self); if (!t) return D3DRMERR_BADOBJECT; t->cimp = importance; t->cflags = flags; return DX_OK; }
DXM(Direct3DRMTexture3, GetColors)(dxif *self, vb_i32 *c) { RmTex *t = rm_tex(self); *c = t ? t->colors : 0; return DX_OK; }
DXM(Direct3DRMTexture3, SetColors)(dxif *self, vb_i32 n) { RmTex *t = rm_tex(self); if (!t) return D3DRMERR_BADOBJECT; t->colors = n; return DX_OK; }
DXM(Direct3DRMTexture3, GetShades)(dxif *self, vb_i32 *s) { RmTex *t = rm_tex(self); *s = t ? t->shades : 0; return DX_OK; }
DXM(Direct3DRMTexture3, SetShades)(dxif *self, vb_i32 n) { RmTex *t = rm_tex(self); if (!t) return D3DRMERR_BADOBJECT; t->shades = n; return DX_OK; }
DXM(Direct3DRMTexture3, GetDecalOrigin)(dxif *self, vb_i32 *x, vb_i32 *y) { RmTex *t = rm_tex(self); *x = t ? t->ox : 0; *y = t ? t->oy : 0; return DX_OK; }
DXM(Direct3DRMTexture3, SetDecalOrigin)(dxif *self, vb_i32 x, vb_i32 y) { RmTex *t = rm_tex(self); if (!t) return D3DRMERR_BADOBJECT; t->ox = x; t->oy = y; return DX_OK; }
DXM(Direct3DRMTexture3, GetDecalScale)(dxif *self, vb_i32 *s) { RmTex *t = rm_tex(self); *s = t ? t->dscale : 0; return DX_OK; }
DXM(Direct3DRMTexture3, SetDecalScale)(dxif *self, vb_i32 s) { RmTex *t = rm_tex(self); if (!t) return D3DRMERR_BADOBJECT; t->dscale = s ? 1 : 0; return DX_OK; }
DXM(Direct3DRMTexture3, GetDecalSize)(dxif *self, float *w, float *h) { RmTex *t = rm_tex(self); *w = t ? t->dw : 0; *h = t ? t->dh : 0; return DX_OK; }
DXM(Direct3DRMTexture3, SetDecalSize)(dxif *self, float w, float h) { RmTex *t = rm_tex(self); if (!t) return D3DRMERR_BADOBJECT; t->dw = w; t->dh = h; return DX_OK; }
DXM(Direct3DRMTexture3, GetDecalTransparency)(dxif *self, vb_i32 *e) { RmTex *t = rm_tex(self); *e = t ? t->dtrans : 0; return DX_OK; }
DXM(Direct3DRMTexture3, SetDecalTransparency)(dxif *self, vb_i32 e) { RmTex *t = rm_tex(self); if (!t) return D3DRMERR_BADOBJECT; t->dtrans = e ? 1 : 0; return DX_OK; }
DXM(Direct3DRMTexture3, GetDecalTransparentColor)(dxif *self, vb_i32 *c) { RmTex *t = rm_tex(self); *c = t ? (vb_i32)t->tcolor : 0; return DX_OK; }
DXM(Direct3DRMTexture3, SetDecalTransparentColor)(dxif *self, vb_i32 c) { RmTex *t = rm_tex(self); if (!t) return D3DRMERR_BADOBJECT; t->tcolor = (vb_u32)c; return DX_OK; }
DXM(Direct3DRMTexture3, GetSurface)(dxif *self, vb_i32 flags, dxif **surface)
{
    (void)flags;
    RmTex *t = rm_tex(self);
    *surface = nullptr;
    if (!t) return D3DRMERR_BADOBJECT;
    if (!t->surf) return D3DRMERR_NOTCREATEDFROMDDS_;
    return rm_out(t->surf, surface);
}

/* ---------------------------------------------------------------- materials */
struct RmMat : RmObj {
    float power = 0, sr = 0, sg = 0, sb = 0, er = 0, eg = 0, eb = 0, ar = 0, ag = 0, ab = 0;
    const char *klass() const override { return "Material"; }
};
static RmMat *rm_mat(dxif *p) { return dx_impl<RmMat>(p); }
DXM(Direct3DRMMaterial2, SetPower)(dxif *self, float p) { RmMat *m = rm_mat(self); if (!m) return D3DRMERR_BADOBJECT; m->power = p; return DX_OK; }
DXM(Direct3DRMMaterial2, GetPower)(dxif *self, float *p) { RmMat *m = rm_mat(self); *p = m ? m->power : 0; return DX_OK; }
DXM(Direct3DRMMaterial2, SetSpecular)(dxif *self, float r, float g, float b) { RmMat *m = rm_mat(self); if (!m) return D3DRMERR_BADOBJECT; m->sr = r; m->sg = g; m->sb = b; return DX_OK; }
DXM(Direct3DRMMaterial2, GetSpecular)(dxif *self, float *r, float *g, float *b) { RmMat *m = rm_mat(self); if (!m) return D3DRMERR_BADOBJECT; *r = m->sr; *g = m->sg; *b = m->sb; return DX_OK; }
DXM(Direct3DRMMaterial2, SetEmissive)(dxif *self, float r, float g, float b) { RmMat *m = rm_mat(self); if (!m) return D3DRMERR_BADOBJECT; m->er = r; m->eg = g; m->eb = b; return DX_OK; }
DXM(Direct3DRMMaterial2, GetEmissive)(dxif *self, float *r, float *g, float *b) { RmMat *m = rm_mat(self); if (!m) return D3DRMERR_BADOBJECT; *r = m->er; *g = m->eg; *b = m->eb; return DX_OK; }
DXM(Direct3DRMMaterial2, SetAmbient)(dxif *self, float r, float g, float b) { RmMat *m = rm_mat(self); if (!m) return D3DRMERR_BADOBJECT; m->ar = r; m->ag = g; m->ab = b; return DX_OK; }
DXM(Direct3DRMMaterial2, GetAmbient)(dxif *self, float *r, float *g, float *b) { RmMat *m = rm_mat(self); if (!m) return D3DRMERR_BADOBJECT; *r = m->ar; *g = m->ag; *b = m->ab; return DX_OK; }

/* ---------------------------------------------------------------- lights */
struct RmFrame;
struct RmLight : RmObj {
    vb_i32 type = 0; float r = 1, g = 1, b = 1;
    float range = 256, umbra = 0.4f, penumbra = 0.5f, ca = 1, la = 0, qa = 0;
    dxif *enable = nullptr;                      /* SetEnableFrame (a reference) */
    const char *klass() const override { return "Light"; }
    ~RmLight() override { dx_drop(&enable); }
};
static RmLight *rm_light(dxif *p) { return dx_impl<RmLight>(p); }
static dxif *rm_light_new(vb_i32 t, float r, float g, float b)
{
    RmLight *l = new RmLight;
    l->type = t; l->r = r; l->g = g; l->b = b;
    return rm_new("Direct3DRMLight", l);
}
DXM(Direct3DRMLight, SetType)(dxif *self, vb_i32 t) { RmLight *l = rm_light(self); if (!l) return D3DRMERR_BADOBJECT; l->type = t; return DX_OK; }
DXM(Direct3DRMLight, GetType)(dxif *self, vb_i32 *t) { RmLight *l = rm_light(self); *t = l ? l->type : 0; return DX_OK; }
DXM(Direct3DRMLight, SetColor)(dxif *self, vb_i32 c)
{
    RmLight *l = rm_light(self);
    if (!l) return D3DRMERR_BADOBJECT;
    l->r = ((vb_u32)c >> 16 & 255) / 255.0f; l->g = ((vb_u32)c >> 8 & 255) / 255.0f; l->b = ((vb_u32)c & 255) / 255.0f;
    return DX_OK;
}
DXM(Direct3DRMLight, SetColorRGB)(dxif *self, float r, float g, float b) { RmLight *l = rm_light(self); if (!l) return D3DRMERR_BADOBJECT; l->r = r; l->g = g; l->b = b; return DX_OK; }
DXM(Direct3DRMLight, GetColor)(dxif *self, vb_i32 *c) { RmLight *l = rm_light(self); *c = l ? (vb_i32)rm_rgba(l->r, l->g, l->b, 1) : 0; return DX_OK; }
DXM(Direct3DRMLight, SetRange)(dxif *self, float v) { RmLight *l = rm_light(self); if (!l) return D3DRMERR_BADOBJECT; l->range = v; return DX_OK; }
DXM(Direct3DRMLight, GetRange)(dxif *self, float *v) { RmLight *l = rm_light(self); *v = l ? l->range : 0; return DX_OK; }
DXM(Direct3DRMLight, SetUmbra)(dxif *self, float v) { RmLight *l = rm_light(self); if (!l) return D3DRMERR_BADOBJECT; l->umbra = v; return DX_OK; }
DXM(Direct3DRMLight, GetUmbra)(dxif *self, float *v) { RmLight *l = rm_light(self); *v = l ? l->umbra : 0; return DX_OK; }
DXM(Direct3DRMLight, SetPenumbra)(dxif *self, float v) { RmLight *l = rm_light(self); if (!l) return D3DRMERR_BADOBJECT; l->penumbra = v; return DX_OK; }
DXM(Direct3DRMLight, GetPenumbra)(dxif *self, float *v) { RmLight *l = rm_light(self); *v = l ? l->penumbra : 0; return DX_OK; }
DXM(Direct3DRMLight, SetConstantAttenuation)(dxif *self, float v) { RmLight *l = rm_light(self); if (!l) return D3DRMERR_BADOBJECT; l->ca = v; return DX_OK; }
DXM(Direct3DRMLight, GetConstantAttenuation)(dxif *self, float *v) { RmLight *l = rm_light(self); *v = l ? l->ca : 0; return DX_OK; }
DXM(Direct3DRMLight, SetLinearAttenuation)(dxif *self, float v) { RmLight *l = rm_light(self); if (!l) return D3DRMERR_BADOBJECT; l->la = v; return DX_OK; }
DXM(Direct3DRMLight, GetLinearAttenuation)(dxif *self, float *v) { RmLight *l = rm_light(self); *v = l ? l->la : 0; return DX_OK; }
DXM(Direct3DRMLight, SetQuadraticAttenuation)(dxif *self, float v) { RmLight *l = rm_light(self); if (!l) return D3DRMERR_BADOBJECT; l->qa = v; return DX_OK; }
DXM(Direct3DRMLight, GetQuadraticAttenuation)(dxif *self, float *v) { RmLight *l = rm_light(self); *v = l ? l->qa : 0; return DX_OK; }
DXM(Direct3DRMLight, SetEnableFrame)(dxif *self, dxif *f) { RmLight *l = rm_light(self); if (!l) return D3DRMERR_BADOBJECT; rm_set(&l->enable, f); return DX_OK; }
DXM(Direct3DRMLight, GetEnableFrame)(dxif *self, dxif **f) { RmLight *l = rm_light(self); *f = nullptr; if (!l) return D3DRMERR_BADOBJECT; return l->enable ? rm_out(l->enable, f) : DX_OK; }

/* ---------------------------------------------------------------- faces and mesh builders */
struct RmMB;
struct RmFace : RmObj {
    RmMB *mb = nullptr;                          /* the builder it is in (none: rm.CreateFace) */
    std::vector<int> vi, ni;                     /* indexes of the builder's vertices and normals */
    std::vector<RV> ov, on; std::vector<float> ou, ovv;   /* alone: its own vertices */
    vb_u32 color = 0xFFFFFFFF;
    dxif *mat = nullptr, *tex = nullptr;
    vb_i32 wu = 0, wv = 0;
    const char *klass() const override { return "Face"; }
    ~RmFace() override { dx_drop(&mat); dx_drop(&tex); }
};
struct RmMB : RmObj {
    std::vector<RV> v, n;
    std::vector<float> tu, tv;
    std::vector<vb_u32> vc;                      /* the colors of the vertices (D3DRMCOLOR_FROMVERTEX) */
    std::vector<dxif *> faces;                   /* RmFace (references) */
    vb_i32 quality = 0x89, persp = 1, csrc = 0, enable = 3;
    std::vector<dxif *> subs;                    /* sub-meshes (references) */
    RmMB *parent = nullptr;
    const char *klass() const override { return "Builder"; }
    ~RmMB() override;
    int addv(RV p) { v.push_back(p); tu.push_back(0); tv.push_back(0); vc.push_back(0xFFFFFFFF); return (int)v.size() - 1; }
    int addn(RV p) { n.push_back(p); return (int)n.size() - 1; }
};
static RmFace *rm_face(dxif *p) { return dx_impl<RmFace>(p); }
static RmMB *rm_mb(dxif *p) { return dx_impl<RmMB>(p); }
RmMB::~RmMB()
{
    for (dxif *f : faces) {                      /* a face the program still has: its vertices of its own */
        RmFace *fc = rm_face(f);
        if (fc) {
            for (size_t i = 0; i < fc->vi.size(); i++) {
                int k = fc->vi[i];
                fc->ov.push_back(k >= 0 && k < (int)v.size() ? v[(size_t)k] : rv(0, 0, 0));
                int q = i < fc->ni.size() ? fc->ni[i] : -1;
                fc->on.push_back(q >= 0 && q < (int)n.size() ? n[(size_t)q] : rv(0, 0, 0));
                fc->ou.push_back(k >= 0 && k < (int)tu.size() ? tu[(size_t)k] : 0);
                fc->ovv.push_back(k >= 0 && k < (int)tv.size() ? tv[(size_t)k] : 0);
            }
            fc->vi.clear(); fc->ni.clear(); fc->mb = nullptr;
        }
        dx_release(f);
    }
    for (dxif *s : subs) { if (RmMB *m = rm_mb(s)) m->parent = nullptr; dx_release(s); }
}
static dxif *rm_mb_new() { return rm_new("Direct3DRMMeshBuilder3", new RmMB); }
static dxif *rm_face_new(RmMB *mb)
{
    RmFace *f = new RmFace;
    f->mb = mb;
    dxif *p = rm_new("Direct3DRMFace2", f);
    if (p && mb) { mb->faces.push_back(p); dx_keep(p); }
    return p;
}
/* the vertices of a face, wherever they are */
static int rm_fcount(RmFace *f) { return f->mb ? (int)f->vi.size() : (int)f->ov.size(); }
static RV rm_fv(RmFace *f, int i)
{
    if (!f->mb) return i < (int)f->ov.size() ? f->ov[(size_t)i] : rv(0, 0, 0);
    int k = f->vi[(size_t)i];
    return k >= 0 && k < (int)f->mb->v.size() ? f->mb->v[(size_t)k] : rv(0, 0, 0);
}
static RV rm_fn_raw(RmFace *f, int i)
{
    if (!f->mb) return i < (int)f->on.size() ? f->on[(size_t)i] : rv(0, 0, 0);
    int k = i < (int)f->ni.size() ? f->ni[(size_t)i] : -1;
    return k >= 0 && k < (int)f->mb->n.size() ? f->mb->n[(size_t)k] : rv(0, 0, 0);
}
static RV rm_face_normal(RmFace *f);
/* the normal of a vertex of a face: given, or the face's (the vertices of Face.AddVertex: VB6 oracle rd5) */
static RV rm_fn(RmFace *f, int i)
{
    RV n = rm_fn_raw(f, i);
    return rlen(n) > 0 ? n : rm_face_normal(f);
}
/* the normal of a face (Newell; its vertices clockwise seen from the front: towards the viewer) */
static RV rm_face_normal(RmFace *f)
{
    int n = rm_fcount(f);
    RV s = rv(0, 0, 0);
    for (int i = 0; i < n; i++) s = s + rcross(rm_fv(f, i), rm_fv(f, (i + 1) % n));
    return rnorm(s);
}
DXM(Direct3DRMFace2, AddVertex)(dxif *self, float x, float y, float z)
{
    RmFace *f = rm_face(self);
    if (!f) return D3DRMERR_BADOBJECT;
    if (f->mb) { f->vi.push_back(f->mb->addv(rv(x, y, z))); f->ni.push_back(f->mb->addn(rv(0, 0, 0))); }
    else { f->ov.push_back(rv(x, y, z)); f->on.push_back(rv(0, 0, 0)); f->ou.push_back(0); f->ovv.push_back(0); }
    return DX_OK;
}
DXM(Direct3DRMFace2, AddVertexAndNormalIndexed)(dxif *self, vb_i32 vi, vb_i32 ni)
{
    RmFace *f = rm_face(self);
    if (!f) return D3DRMERR_BADOBJECT;
    if (!f->mb || vi < 0 || vi >= (vb_i32)f->mb->v.size() || ni < 0 || ni >= (vb_i32)f->mb->n.size()) return D3DRMERR_BADVALUE;
    f->vi.push_back(vi); f->ni.push_back(ni);
    return DX_OK;
}
DXM(Direct3DRMFace2, GetColor)(dxif *self, vb_i32 *c) { RmFace *f = rm_face(self); *c = f ? (vb_i32)f->color : 0; return DX_OK; }
DXM(Direct3DRMFace2, SetColor)(dxif *self, vb_i32 c) { RmFace *f = rm_face(self); if (!f) return D3DRMERR_BADOBJECT; f->color = (vb_u32)c; return DX_OK; }
DXM(Direct3DRMFace2, SetColorRGB)(dxif *self, float r, float g, float b) { RmFace *f = rm_face(self); if (!f) return D3DRMERR_BADOBJECT; f->color = rm_rgba(r, g, b, 1); return DX_OK; }
DXM(Direct3DRMFace2, SetMaterial)(dxif *self, dxif *m) { RmFace *f = rm_face(self); if (!f) return D3DRMERR_BADOBJECT; rm_set(&f->mat, m); return DX_OK; }
DXM(Direct3DRMFace2, GetMaterial)(dxif *self, dxif **m) { RmFace *f = rm_face(self); *m = nullptr; if (!f) return D3DRMERR_BADOBJECT; return f->mat ? rm_out(f->mat, m) : DX_OK; }
DXM(Direct3DRMFace2, SetTexture)(dxif *self, dxif *t) { RmFace *f = rm_face(self); if (!f) return D3DRMERR_BADOBJECT; rm_set(&f->tex, t); return DX_OK; }
DXM(Direct3DRMFace2, GetTexture)(dxif *self, dxif **t) { RmFace *f = rm_face(self); *t = nullptr; if (!f) return D3DRMERR_BADOBJECT; return f->tex ? rm_out(f->tex, t) : DX_OK; }
DXM(Direct3DRMFace2, GetNormal)(dxif *self, DX_D3DVECTOR *v) { RmFace *f = rm_face(self); if (!f) return D3DRMERR_BADOBJECT; rv_out(rm_face_normal(f), v); return DX_OK; }
DXM(Direct3DRMFace2, GetVertexCount)(dxif *self, vb_i32 *n) { RmFace *f = rm_face(self); *n = f ? rm_fcount(f) : 0; return DX_OK; }
DXM(Direct3DRMFace2, GetVertex)(dxif *self, vb_i32 i, DX_D3DVECTOR *v, DX_D3DVECTOR *n)
{
    RmFace *f = rm_face(self);
    if (!f) return D3DRMERR_BADOBJECT;
    if (i < 0 || i >= rm_fcount(f)) return D3DRMERR_BADVALUE;
    rv_out(rm_fv(f, i), v); rv_out(rm_fn(f, i), n);
    return DX_OK;
}
DXM(Direct3DRMFace2, GetVertexIndex)(dxif *self, vb_i32 w, vb_i32 *r)
{
    RmFace *f = rm_face(self);
    if (!f) return D3DRMERR_BADOBJECT;
    if (w < 0 || w >= rm_fcount(f)) return D3DRMERR_BADVALUE;
    *r = f->mb ? f->vi[(size_t)w] : w;
    return DX_OK;
}
DXM(Direct3DRMFace2, GetTextureCoordinateIndex)(dxif *self, vb_i32 w, vb_i32 *r) { return dxm_Direct3DRMFace2_GetVertexIndex(self, w, r); }
DXM(Direct3DRMFace2, GetVertices)(dxif *self, vb_i32 cnt, vbvar *coord, vbvar *normals)
{
    RmFace *f = rm_face(self);
    if (!f) return D3DRMERR_BADOBJECT;
    vbarr *a = rm_varr(coord), *b = rm_varr(normals);
    for (int i = 0; i < cnt && i < rm_fcount(f); i++) {
        DX_D3DVECTOR v; rv_out(rm_fv(f, i), &v); rm_aput(a, i, v);
        rv_out(rm_fn(f, i), &v); rm_aput(b, i, v);
    }
    return DX_OK;
}
static float *rm_fuv(RmFace *f, int i, bool v)
{
    if (!f->mb) return i < (int)f->ou.size() ? (v ? &f->ovv[(size_t)i] : &f->ou[(size_t)i]) : nullptr;
    int k = f->vi[(size_t)i];
    if (k < 0 || k >= (int)f->mb->tu.size()) return nullptr;
    return v ? &f->mb->tv[(size_t)k] : &f->mb->tu[(size_t)k];
}
DXM(Direct3DRMFace2, SetTextureCoordinates)(dxif *self, vb_i32 i, float u, float v)
{
    RmFace *f = rm_face(self);
    if (!f) return D3DRMERR_BADOBJECT;
    if (i < 0 || i >= rm_fcount(f)) return D3DRMERR_BADVALUE;
    float *pu = rm_fuv(f, i, false), *pv = rm_fuv(f, i, true);
    if (pu) *pu = u;
    if (pv) *pv = v;
    return DX_OK;
}
DXM(Direct3DRMFace2, GetTextureCoordinates)(dxif *self, vb_i32 i, float *u, float *v)
{
    RmFace *f = rm_face(self);
    if (!f) return D3DRMERR_BADOBJECT;
    if (i < 0 || i >= rm_fcount(f)) return D3DRMERR_BADVALUE;
    float *pu = rm_fuv(f, i, false), *pv = rm_fuv(f, i, true);
    *u = pu ? *pu : 0; *v = pv ? *pv : 0;
    return DX_OK;
}
DXM(Direct3DRMFace2, SetTextureTopology)(dxif *self, vb_i32 u, vb_i32 v) { RmFace *f = rm_face(self); if (!f) return D3DRMERR_BADOBJECT; f->wu = u; f->wv = v; return DX_OK; }
DXM(Direct3DRMFace2, GetTextureTopology)(dxif *self, vb_i32 *u, vb_i32 *v) { RmFace *f = rm_face(self); if (!f) return D3DRMERR_BADOBJECT; *u = f->wu; *v = f->wv; return DX_OK; }

/* ---------------------------------------------------------------- mesh builders */
static void rm_mb_clear(RmMB *m)
{
    for (dxif *f : m->faces) { if (RmFace *fc = rm_face(f)) { fc->mb = nullptr; fc->vi.clear(); fc->ni.clear(); } dx_release(f); }
    m->faces.clear(); m->v.clear(); m->n.clear(); m->tu.clear(); m->tv.clear(); m->vc.clear();
    for (dxif *s : m->subs) { if (RmMB *x = rm_mb(s)) x->parent = nullptr; dx_release(s); }
    m->subs.clear();
}
/* the geometry of b into a (offsets of the vertices and normals), with a transformation */
static void rm_mb_append(RmMB *a, RmMB *b, const RM4 *xf)
{
    int v0 = (int)a->v.size(), n0 = (int)a->n.size();
    for (size_t i = 0; i < b->v.size(); i++) {
        a->addv(xf ? rm_xf(*xf, b->v[i]) : b->v[i]);
        a->tu.back() = b->tu[i]; a->tv.back() = b->tv[i]; a->vc.back() = b->vc[i];
    }
    for (RV nn : b->n) a->addn(xf ? rnorm(rm_xfv(*xf, nn)) : nn);
    for (dxif *fp : b->faces) {
        RmFace *f = rm_face(fp);
        if (!f) continue;
        dxif *np = rm_face_new(a);
        RmFace *g = rm_face(np);
        for (int k : f->vi) g->vi.push_back(k + v0);
        for (int k : f->ni) g->ni.push_back(k + n0);
        g->color = f->color; g->wu = f->wu; g->wv = f->wv;
        rm_set(&g->mat, f->mat); rm_set(&g->tex, f->tex);
        dx_release(np);
    }
    for (dxif *s : b->subs) if (RmMB *sm = rm_mb(s)) rm_mb_append(a, sm, xf);
}
/* a builder as a copy (CloneObject) */
static dxif *rm_mb_copy(RmMB *b)
{
    dxif *p = rm_mb_new();
    RmMB *a = rm_mb(p);
    if (!a) return p;
    rm_mb_append(a, b, nullptr);
    a->quality = b->quality; a->persp = b->persp; a->csrc = b->csrc; a->name = b->name;
    return p;
}
static void rm_mb_box(RmMB *m, RV *mn, RV *mx, bool *any)
{
    for (RV p : m->v) {
        if (!*any) { *mn = *mx = p; *any = true; continue; }
        mn->x = std::min(mn->x, p.x); mn->y = std::min(mn->y, p.y); mn->z = std::min(mn->z, p.z);
        mx->x = std::max(mx->x, p.x); mx->y = std::max(mx->y, p.y); mx->z = std::max(mx->z, p.z);
    }
    for (dxif *s : m->subs) if (RmMB *sm = rm_mb(s)) rm_mb_box(sm, mn, mx, any);
}
DXM(Direct3DRMMeshBuilder3, AddVertex)(dxif *self, float x, float y, float z, vb_i32 *index)
{ RmMB *m = rm_mb(self); if (!m) return D3DRMERR_BADOBJECT; *index = m->addv(rv(x, y, z)); return DX_OK; }
DXM(Direct3DRMMeshBuilder3, AddNormal)(dxif *self, float x, float y, float z, vb_i32 *index)
{ RmMB *m = rm_mb(self); if (!m) return D3DRMERR_BADOBJECT; *index = m->addn(rv(x, y, z)); return DX_OK; }
DXM(Direct3DRMMeshBuilder3, CreateFace)(dxif *self, dxif **retV)
{
    RmMB *m = rm_mb(self);
    *retV = nullptr;
    if (!m) return D3DRMERR_BADOBJECT;
    *retV = rm_face_new(m);
    return *retV ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3DRMMeshBuilder3, AddFace)(dxif *self, dxif *fp)
{
    RmMB *m = rm_mb(self);
    RmFace *f = rm_face(fp);
    if (!m || !f) return D3DRMERR_BADOBJECT;
    if (f->mb) return D3DRMERR_FACEUSED;
    for (size_t i = 0; i < f->ov.size(); i++) {
        int k = m->addv(f->ov[i]);
        m->tu[(size_t)k] = f->ou[i]; m->tv[(size_t)k] = f->ovv[i];
        f->vi.push_back(k); f->ni.push_back(m->addn(f->on[i]));
    }
    f->ov.clear(); f->on.clear(); f->ou.clear(); f->ovv.clear();
    f->mb = m;
    m->faces.push_back(fp); dx_keep(fp);
    return DX_OK;
}
/* the data of AddFaces / GetGeometry: for each face its count, then its vertex indexes (and normal indexes),
   a 0 at the end */
DXM(Direct3DRMMeshBuilder3, AddFaces)(dxif *self, vb_i32 vc, vbvar *va, vb_i32 nc, vbvar *na, vbvar *data, dxif **array)
{
    RmMB *m = rm_mb(self);
    *array = nullptr;
    if (!m) return D3DRMERR_BADOBJECT;
    vbarr *av = rm_varr(va), *an = rm_varr(na), *ad = rm_varr(data);
    int v0 = (int)m->v.size(), n0 = (int)m->n.size();
    for (vb_i32 i = 0; i < vc; i++) { DX_D3DVECTOR p{}; rm_aget(av, i, &p); m->addv(rv_of(p)); }
    for (vb_i32 i = 0; i < nc; i++) { DX_D3DVECTOR p{}; rm_aget(an, i, &p); m->addn(rv_of(p)); }
    std::vector<dxif *> made;
    vb_i32 k = 0, cnt = 0;
    while (rm_aget(ad, k++, &cnt) && cnt > 0) {
        dxif *fp = rm_face_new(m);
        RmFace *f = rm_face(fp);
        for (vb_i32 j = 0; j < cnt; j++) {
            vb_i32 a = 0, b = 0;
            rm_aget(ad, k++, &a);
            if (nc > 0) rm_aget(ad, k++, &b);
            if (a < 0 || a >= vc) a = 0;
            f->vi.push_back(v0 + a);
            f->ni.push_back(nc > 0 && b >= 0 && b < nc ? n0 + b : -1);
        }
        made.push_back(fp);
    }
    *array = rm_arr_new("Direct3DRMFaceArray", made);
    for (dxif *p : made) dx_release(p);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, AddFacesIndexed)(dxif *self, vb_i32 flags, vbvar *ia, vb_i32 *newFaceIndex)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    vbarr *a = rm_varr(ia);
    *newFaceIndex = (vb_i32)m->faces.size();
    vb_i32 k = 0, cnt = 0;
    while (rm_aget(a, k++, &cnt) && cnt > 0) {
        dxif *fp = rm_face_new(m);
        RmFace *f = rm_face(fp);
        for (vb_i32 j = 0; j < cnt; j++) {
            vb_i32 x = 0;
            rm_aget(a, k++, &x);
            f->vi.push_back(x);
            f->ni.push_back((flags & 1) ? -1 : (x < (vb_i32)m->n.size() ? x : -1));
        }
        dx_release(fp);
    }
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, AddMeshBuilder)(dxif *self, dxif *mb, vb_i32 flags)
{
    (void)flags;
    RmMB *a = rm_mb(self), *b = rm_mb(mb);
    if (!a || !b) return D3DRMERR_BADOBJECT;
    if (a == b) return D3DRMERR_BADVALUE;
    rm_mb_append(a, b, nullptr);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, GetFace)(dxif *self, vb_i32 id, dxif **retV)
{
    RmMB *m = rm_mb(self);
    *retV = nullptr;
    if (!m) return D3DRMERR_BADOBJECT;
    if (id < 0 || id >= (vb_i32)m->faces.size()) return D3DRMERR_BADVALUE;
    return rm_out(m->faces[(size_t)id], retV);
}
DXM(Direct3DRMMeshBuilder3, GetFaceCount)(dxif *self, vb_i32 *n) { RmMB *m = rm_mb(self); *n = m ? (vb_i32)m->faces.size() : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, GetFaces)(dxif *self, dxif **retV)
{
    RmMB *m = rm_mb(self);
    *retV = nullptr;
    if (!m) return D3DRMERR_BADOBJECT;
    *retV = rm_arr_new("Direct3DRMFaceArray", m->faces);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, DeleteFace)(dxif *self, dxif *fp)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (size_t i = 0; i < m->faces.size(); i++)
        if (dx_obj(m->faces[i]) == dx_obj(fp)) {
            if (RmFace *f = rm_face(fp)) { f->mb = nullptr; f->vi.clear(); f->ni.clear(); }
            dx_release(m->faces[i]);
            m->faces.erase(m->faces.begin() + (long)i);
            return DX_OK;
        }
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRMMeshBuilder3, GetVertexCount)(dxif *self, vb_i32 *n) { RmMB *m = rm_mb(self); *n = m ? (vb_i32)m->v.size() : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, GetNormalCount)(dxif *self, vb_i32 *n) { RmMB *m = rm_mb(self); *n = m ? (vb_i32)m->n.size() : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, GetVertex)(dxif *self, vb_i32 id, DX_D3DVECTOR *v)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    if (id < 0 || id >= (vb_i32)m->v.size()) return D3DRMERR_BADVALUE;
    rv_out(m->v[(size_t)id], v);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetVertex)(dxif *self, vb_i32 id, float x, float y, float z)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    if (id < 0 || id >= (vb_i32)m->v.size()) return D3DRMERR_BADVALUE;
    m->v[(size_t)id] = rv(x, y, z);
    return DX_OK;
}
/* a normal of the builder (one not given: that of the face it is for) */
static RV rm_mb_normal(RmMB *m, int id)
{
    RV n = m->n[(size_t)id];
    if (rlen(n) > 0) return n;
    for (dxif *fp : m->faces) if (RmFace *f = rm_face(fp)) for (int k : f->ni) if (k == id) return rm_face_normal(f);
    return n;
}
DXM(Direct3DRMMeshBuilder3, GetNormal)(dxif *self, vb_i32 id, DX_D3DVECTOR *v)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    if (id < 0 || id >= (vb_i32)m->n.size()) return D3DRMERR_BADVALUE;
    rv_out(rm_mb_normal(m, id), v);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetNormal)(dxif *self, vb_i32 id, float x, float y, float z)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    if (id < 0 || id >= (vb_i32)m->n.size()) return D3DRMERR_BADVALUE;
    m->n[(size_t)id] = rv(x, y, z);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetTextureCoordinates)(dxif *self, vb_i32 id, float u, float v)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    if (id < 0 || id >= (vb_i32)m->v.size()) return D3DRMERR_BADVALUE;
    m->tu[(size_t)id] = u; m->tv[(size_t)id] = v;
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, GetTextureCoordinates)(dxif *self, vb_i32 id, float *u, float *v)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    if (id < 0 || id >= (vb_i32)m->v.size()) return D3DRMERR_BADVALUE;
    *u = m->tu[(size_t)id]; *v = m->tv[(size_t)id];
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetVertexColor)(dxif *self, vb_i32 id, vb_i32 c)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    if (id < 0 || id >= (vb_i32)m->v.size()) return D3DRMERR_BADVALUE;
    m->vc[(size_t)id] = (vb_u32)c;
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetVertexColorRGB)(dxif *self, vb_i32 id, float r, float g, float b)
{ return dxm_Direct3DRMMeshBuilder3_SetVertexColor(self, id, (vb_i32)rm_rgba(r, g, b, 1)); }
DXM(Direct3DRMMeshBuilder3, GetVertexColor)(dxif *self, vb_i32 id, vb_i32 *c)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    if (id < 0 || id >= (vb_i32)m->v.size()) return D3DRMERR_BADVALUE;
    *c = (vb_i32)m->vc[(size_t)id];
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetColor)(dxif *self, vb_i32 c)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (dxif *f : m->faces) if (RmFace *fc = rm_face(f)) fc->color = (vb_u32)c;
    for (vb_u32 &x : m->vc) x = (vb_u32)c;
    for (dxif *s : m->subs) dxm_Direct3DRMMeshBuilder3_SetColor(s, c);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetColorRGB)(dxif *self, float r, float g, float b)
{ return dxm_Direct3DRMMeshBuilder3_SetColor(self, (vb_i32)rm_rgba(r, g, b, 1)); }
DXM(Direct3DRMMeshBuilder3, SetMaterial)(dxif *self, dxif *mat)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (dxif *f : m->faces) if (RmFace *fc = rm_face(f)) rm_set(&fc->mat, mat);
    for (dxif *s : m->subs) dxm_Direct3DRMMeshBuilder3_SetMaterial(s, mat);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetTexture)(dxif *self, dxif *tex)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (dxif *f : m->faces) if (RmFace *fc = rm_face(f)) rm_set(&fc->tex, tex);
    for (dxif *s : m->subs) dxm_Direct3DRMMeshBuilder3_SetTexture(s, tex);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetTextureTopology)(dxif *self, vb_i32 u, vb_i32 v)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (dxif *f : m->faces) if (RmFace *fc = rm_face(f)) { fc->wu = u; fc->wv = v; }
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, SetQuality)(dxif *self, vb_i32 q) { RmMB *m = rm_mb(self); if (!m) return D3DRMERR_BADOBJECT; m->quality = q; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, GetQuality)(dxif *self, vb_i32 *q) { RmMB *m = rm_mb(self); *q = m ? m->quality : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, SetPerspective)(dxif *self, vb_i32 p) { RmMB *m = rm_mb(self); if (!m) return D3DRMERR_BADOBJECT; m->persp = p ? 1 : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, GetPerspective)(dxif *self, vb_i32 *p) { RmMB *m = rm_mb(self); *p = m ? m->persp : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, SetColorSource)(dxif *self, vb_i32 s) { RmMB *m = rm_mb(self); if (!m) return D3DRMERR_BADOBJECT; m->csrc = s; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, GetColorSource)(dxif *self, vb_i32 *s) { RmMB *m = rm_mb(self); *s = m ? m->csrc : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, EnableMesh)(dxif *self, vb_i32 f) { RmMB *m = rm_mb(self); if (!m) return D3DRMERR_BADOBJECT; m->enable = f; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, GetEnable)(dxif *self, vb_i32 *f) { RmMB *m = rm_mb(self); *f = m ? m->enable : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, Optimize)(dxif *self) { return rm_mb(self) ? DX_OK : D3DRMERR_BADOBJECT; }
DXM(Direct3DRMMeshBuilder3, Empty)(dxif *self) { RmMB *m = rm_mb(self); if (!m) return D3DRMERR_BADOBJECT; rm_mb_clear(m); return DX_OK; }
DXM(Direct3DRMMeshBuilder3, ScaleMesh)(dxif *self, float sx, float sy, float sz)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (RV &p : m->v) { p.x *= sx; p.y *= sy; p.z *= sz; }
    for (dxif *s : m->subs) dxm_Direct3DRMMeshBuilder3_ScaleMesh(s, sx, sy, sz);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, Translate)(dxif *self, float tx, float ty, float tz)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (RV &p : m->v) { p.x += tx; p.y += ty; p.z += tz; }
    for (dxif *s : m->subs) dxm_Direct3DRMMeshBuilder3_Translate(s, tx, ty, tz);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, GetBox)(dxif *self, DX_D3DRMBOX *b)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    RV mn = rv(0, 0, 0), mx = rv(0, 0, 0); bool any = false;
    rm_mb_box(m, &mn, &mx, &any);
    rv_out(mn, &b->min); rv_out(mx, &b->max);
    return DX_OK;
}
static int rm_mb_datasize(RmMB *m)
{
    int n = 1;
    for (dxif *f : m->faces) if (RmFace *fc = rm_face(f)) n += 1 + 2 * (int)fc->vi.size();
    return n;
}
DXM(Direct3DRMMeshBuilder3, GetFaceDataSize)(dxif *self, vb_i32 *n) { RmMB *m = rm_mb(self); *n = m ? rm_mb_datasize(m) : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, GetGeometry)(dxif *self, vbvar *va, vbvar *na, vbvar *fd)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    vbarr *av = rm_varr(va), *an = rm_varr(na), *ad = rm_varr(fd);
    for (size_t i = 0; i < m->v.size(); i++) { DX_D3DVECTOR p; rv_out(m->v[i], &p); rm_aput(av, (vb_i32)i, p); }
    for (size_t i = 0; i < m->n.size(); i++) { DX_D3DVECTOR p; rv_out(rm_mb_normal(m, (int)i), &p); rm_aput(an, (vb_i32)i, p); }
    vb_i32 k = 0;
    for (dxif *f : m->faces) {
        RmFace *fc = rm_face(f);
        if (!fc) continue;
        rm_aput(ad, k++, (vb_i32)fc->vi.size());
        for (size_t j = 0; j < fc->vi.size(); j++) { rm_aput(ad, k++, (vb_i32)fc->vi[j]); rm_aput(ad, k++, (vb_i32)(j < fc->ni.size() ? fc->ni[j] : 0)); }
    }
    rm_aput(ad, k, (vb_i32)0);
    return DX_OK;
}
/* the normals of the vertices: the faces' normals averaged where they meet (with USECREASEANGLE only those whose
   angle is under the crease angle) */
DXM(Direct3DRMMeshBuilder3, GenerateNormals)(dxif *self, float angle, vb_i32 flags)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    std::vector<RV> fnorm;
    std::vector<std::vector<std::pair<size_t, size_t>>> at(m->v.size());   /* (face, corner) of each vertex */
    for (size_t i = 0; i < m->faces.size(); i++) {
        RmFace *f = rm_face(m->faces[i]);
        fnorm.push_back(f ? rm_face_normal(f) : rv(0, 0, 1));
        if (f) for (size_t j = 0; j < f->vi.size(); j++) if (f->vi[j] >= 0 && f->vi[j] < (int)at.size()) at[(size_t)f->vi[j]].push_back({ i, j });
    }
    m->n.clear();
    bool crease = (flags & 2) != 0;
    float ca = std::cos(angle);
    for (size_t vtx = 0; vtx < at.size(); vtx++) {
        auto &l = at[vtx];
        if (!crease) {
            RV s = rv(0, 0, 0);
            for (auto &fc : l) s = s + fnorm[fc.first];
            int ni = m->addn(rnorm(s));
            for (auto &fc : l) { RmFace *f = rm_face(m->faces[fc.first]); if (f->ni.size() < f->vi.size()) f->ni.resize(f->vi.size(), -1); f->ni[fc.second] = ni; }
            continue;
        }
        for (auto &fc : l) {
            RV s = rv(0, 0, 0);
            for (auto &o : l) if (rdot(fnorm[o.first], fnorm[fc.first]) >= ca) s = s + fnorm[o.first];
            RmFace *f = rm_face(m->faces[fc.first]);
            if (f->ni.size() < f->vi.size()) f->ni.resize(f->vi.size(), -1);
            f->ni[fc.second] = m->addn(rnorm(s));
        }
    }
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, CreateSubMesh)(dxif *self, dxif **retV)
{
    RmMB *m = rm_mb(self);
    *retV = nullptr;
    if (!m) return D3DRMERR_BADOBJECT;
    dxif *p = rm_mb_new();
    if (RmMB *s = rm_mb(p)) s->parent = m;
    m->subs.push_back(p); dx_keep(p);
    *retV = p;
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, DeleteSubMesh)(dxif *self, dxif *sm)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (size_t i = 0; i < m->subs.size(); i++)
        if (dx_obj(m->subs[i]) == dx_obj(sm)) {
            if (RmMB *s = rm_mb(sm)) s->parent = nullptr;
            dx_release(m->subs[i]);
            m->subs.erase(m->subs.begin() + (long)i);
            return DX_OK;
        }
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRMMeshBuilder3, GetSubMeshCount)(dxif *self, vb_i32 *n) { RmMB *m = rm_mb(self); *n = m ? (vb_i32)m->subs.size() : 0; return DX_OK; }
DXM(Direct3DRMMeshBuilder3, GetSubMeshes)(dxif *self, vb_i32 count, vbvar *arr)
{
    RmMB *m = rm_mb(self);
    if (!m) return D3DRMERR_BADOBJECT;
    vbarr *a = rm_varr(arr);
    if (!a) return DXE_INVALIDARG;
    for (vb_i32 i = 0; i < count && i < (vb_i32)m->subs.size() && i < a->n; i++) {
        vbobj *slot = (vbobj *)((vb_u8 *)a->data + (size_t)i * a->esz);
        if (a->esz != (vb_i32)sizeof(vbobj)) break;
        vbobj o = m->subs[(size_t)i]->owner;
        vb_oaddref(o);
        if (*slot) vb_orelease(*slot);
        *slot = o;
    }
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, GetParentMesh)(dxif *self, vb_i32 flags, dxif **vis)
{
    RmMB *m = rm_mb(self);
    *vis = nullptr;
    if (!m) return D3DRMERR_BADOBJECT;
    RmMB *p = m->parent;
    if (p && (flags & 2)) while (p->parent) p = p->parent;
    return p ? rm_out(p->me, vis) : DX_OK;
}

/* ---------------------------------------------------------------- meshes (groups of vertices and faces) */
struct RmGroup {
    std::vector<DX_D3DRMVERTEX> v;
    std::vector<std::vector<int>> f;
    int vpf = 0;                                 /* vertices per face as given (0: each face its count) */
    vb_u32 color = 0xFFFFFFFF; vb_i32 quality = 0x89, mapping = 0;
    dxif *mat = nullptr, *tex = nullptr;
};
struct RmMesh : RmObj {
    std::vector<RmGroup> g;
    const char *klass() const override { return "Mesh"; }
    ~RmMesh() override { for (RmGroup &x : g) { dx_drop(&x.mat); dx_drop(&x.tex); } }
};
static RmMesh *rm_mesh(dxif *p) { return dx_impl<RmMesh>(p); }
static RmGroup *rm_group(dxif *self, vb_i32 id) { RmMesh *m = rm_mesh(self); return m && id >= 0 && id < (vb_i32)m->g.size() ? &m->g[(size_t)id] : nullptr; }
DXM(Direct3DRMMesh, AddGroup)(dxif *self, vb_i32 vc, vb_i32 fc, vb_i32 vpf, vbvar *fdata, vb_i32 *retId)
{
    RmMesh *m = rm_mesh(self);
    if (!m) return D3DRMERR_BADOBJECT;
    if (vc <= 0 || fc <= 0) return D3DRMERR_BADVALUE;
    vbarr *a = rm_varr(fdata);
    RmGroup g;
    g.v.assign((size_t)vc, DX_D3DRMVERTEX{});
    g.vpf = vpf;
    vb_i32 k = 0;
    for (vb_i32 i = 0; i < fc; i++) {
        vb_i32 n = vpf;
        if (n <= 0 && !rm_aget(a, k++, &n)) break;
        std::vector<int> face;
        for (vb_i32 j = 0; j < n; j++) { vb_i32 x = 0; rm_aget(a, k++, &x); face.push_back(x >= 0 && x < vc ? x : 0); }
        g.f.push_back(face);
    }
    m->g.push_back(g);
    *retId = (vb_i32)m->g.size() - 1;
    return DX_OK;
}
DXM(Direct3DRMMesh, GetGroupCount)(dxif *self, vb_i32 *n) { RmMesh *m = rm_mesh(self); *n = m ? (vb_i32)m->g.size() : 0; return DX_OK; }
DXM(Direct3DRMMesh, SetVertices)(dxif *self, vb_i32 id, vb_i32 idx, vb_i32 count, vbvar *va)
{
    RmGroup *g = rm_group(self, id);
    if (!g) return D3DRMERR_BADVALUE;
    vbarr *a = rm_varr(va);
    for (vb_i32 i = 0; i < count && idx + i < (vb_i32)g->v.size(); i++) rm_aget(a, i, &g->v[(size_t)(idx + i)]);
    return DX_OK;
}
DXM(Direct3DRMMesh, GetVertices)(dxif *self, vb_i32 id, vb_i32 idx, vb_i32 count, vbvar *va)
{
    RmGroup *g = rm_group(self, id);
    if (!g) return D3DRMERR_BADVALUE;
    vbarr *a = rm_varr(va);
    for (vb_i32 i = 0; i < count && idx + i < (vb_i32)g->v.size(); i++) rm_aput(a, i, g->v[(size_t)(idx + i)]);
    return DX_OK;
}
DXM(Direct3DRMMesh, SetVertex)(dxif *self, vb_i32 id, vb_i32 idx, DX_D3DRMVERTEX *v)
{
    RmGroup *g = rm_group(self, id);
    if (!g || idx < 0 || idx >= (vb_i32)g->v.size()) return D3DRMERR_BADVALUE;
    g->v[(size_t)idx] = *v;
    return DX_OK;
}
DXM(Direct3DRMMesh, GetVertex)(dxif *self, vb_i32 id, vb_i32 idx, DX_D3DRMVERTEX *v)
{
    RmGroup *g = rm_group(self, id);
    if (!g || idx < 0 || idx >= (vb_i32)g->v.size()) return D3DRMERR_BADVALUE;
    *v = g->v[(size_t)idx];
    return DX_OK;
}
DXM(Direct3DRMMesh, GetVertexCount)(dxif *self, vb_i32 id, vb_i32 *n) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; *n = (vb_i32)g->v.size(); return DX_OK; }
static vb_i32 rm_group_datasize(RmGroup *g)
{
    vb_i32 n = 0;
    for (auto &f : g->f) n += (vb_i32)f.size() + (g->vpf <= 0 ? 1 : 0);
    return n;
}
DXM(Direct3DRMMesh, GetSizes)(dxif *self, vb_i32 id, vb_i32 *vc, vb_i32 *fc, vb_i32 *vpf, vb_i32 *ds)
{
    RmGroup *g = rm_group(self, id);
    if (!g) return D3DRMERR_BADVALUE;
    *vc = (vb_i32)g->v.size(); *fc = (vb_i32)g->f.size(); *vpf = g->vpf; *ds = rm_group_datasize(g);
    return DX_OK;
}
DXM(Direct3DRMMesh, GetGroupDataSize)(dxif *self, vb_i32 id, vb_i32 *n) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; *n = rm_group_datasize(g); return DX_OK; }
DXM(Direct3DRMMesh, GetGroupData)(dxif *self, vb_i32 id, vbvar *psa)
{
    RmGroup *g = rm_group(self, id);
    if (!g) return D3DRMERR_BADVALUE;
    vbarr *a = rm_varr(psa);
    vb_i32 k = 0;
    for (auto &f : g->f) {
        if (g->vpf <= 0) rm_aput(a, k++, (vb_i32)f.size());
        for (int x : f) rm_aput(a, k++, (vb_i32)x);
    }
    return DX_OK;
}
DXM(Direct3DRMMesh, SetGroupColor)(dxif *self, vb_i32 id, vb_i32 c) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; g->color = (vb_u32)c; return DX_OK; }
DXM(Direct3DRMMesh, SetGroupColorRGB)(dxif *self, vb_i32 id, float r, float gg, float b) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; g->color = rm_rgba(r, gg, b, 1); return DX_OK; }
DXM(Direct3DRMMesh, GetGroupColor)(dxif *self, vb_i32 id, vb_i32 *c) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; *c = (vb_i32)g->color; return DX_OK; }
DXM(Direct3DRMMesh, SetGroupMapping)(dxif *self, vb_i32 id, vb_i32 v) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; g->mapping = v; return DX_OK; }
DXM(Direct3DRMMesh, GetGroupMapping)(dxif *self, vb_i32 id, vb_i32 *v) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; *v = g->mapping; return DX_OK; }
DXM(Direct3DRMMesh, SetGroupQuality)(dxif *self, vb_i32 id, vb_i32 v) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; g->quality = v; return DX_OK; }
DXM(Direct3DRMMesh, GetGroupQuality)(dxif *self, vb_i32 id, vb_i32 *v) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; *v = g->quality; return DX_OK; }
DXM(Direct3DRMMesh, SetGroupMaterial)(dxif *self, vb_i32 id, dxif *v) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; rm_set(&g->mat, v); return DX_OK; }
DXM(Direct3DRMMesh, GetGroupMaterial)(dxif *self, vb_i32 id, dxif **v) { RmGroup *g = rm_group(self, id); *v = nullptr; if (!g) return D3DRMERR_BADVALUE; return g->mat ? rm_out(g->mat, v) : DX_OK; }
DXM(Direct3DRMMesh, SetGroupTexture)(dxif *self, vb_i32 id, dxif *v) { RmGroup *g = rm_group(self, id); if (!g) return D3DRMERR_BADVALUE; rm_set(&g->tex, v); return DX_OK; }
DXM(Direct3DRMMesh, GetGroupTexture)(dxif *self, vb_i32 id, dxif **v) { RmGroup *g = rm_group(self, id); *v = nullptr; if (!g) return D3DRMERR_BADVALUE; return g->tex ? rm_out(g->tex, v) : DX_OK; }
DXM(Direct3DRMMesh, ScaleMesh)(dxif *self, float sx, float sy, float sz)
{
    RmMesh *m = rm_mesh(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (RmGroup &g : m->g) for (auto &v : g.v) { v.position.x *= sx; v.position.y *= sy; v.position.z *= sz; }
    return DX_OK;
}
DXM(Direct3DRMMesh, Translate)(dxif *self, float tx, float ty, float tz)
{
    RmMesh *m = rm_mesh(self);
    if (!m) return D3DRMERR_BADOBJECT;
    for (RmGroup &g : m->g) for (auto &v : g.v) { v.position.x += tx; v.position.y += ty; v.position.z += tz; }
    return DX_OK;
}
DXM(Direct3DRMMesh, GetBox)(dxif *self, DX_D3DRMBOX *b)
{
    RmMesh *m = rm_mesh(self);
    if (!m) return D3DRMERR_BADOBJECT;
    bool any = false; RV mn = rv(0, 0, 0), mx = rv(0, 0, 0);
    for (RmGroup &g : m->g)
        for (auto &v : g.v) {
            RV p = rv_of(v.position);
            if (!any) { mn = mx = p; any = true; continue; }
            mn.x = std::min(mn.x, p.x); mn.y = std::min(mn.y, p.y); mn.z = std::min(mn.z, p.z);
            mx.x = std::max(mx.x, p.x); mx.y = std::max(mx.y, p.y); mx.z = std::max(mx.z, p.z);
        }
    rv_out(mn, &b->min); rv_out(mx, &b->max);
    return DX_OK;
}
/* a builder as a mesh: a group for each look (color, material, texture) of its faces */
DXM(Direct3DRMMeshBuilder3, CreateMesh)(dxif *self, dxif **retV)
{
    RmMB *b = rm_mb(self);
    *retV = nullptr;
    if (!b) return D3DRMERR_BADOBJECT;
    RmMesh *m = new RmMesh;
    for (dxif *fp : b->faces) {
        RmFace *f = rm_face(fp);
        if (!f || f->vi.size() < 3) continue;
        RmGroup *g = nullptr;
        for (RmGroup &x : m->g) if (x.color == f->color && x.mat == f->mat && x.tex == f->tex) { g = &x; break; }
        if (!g) { m->g.push_back(RmGroup()); g = &m->g.back(); g->color = f->color; rm_set(&g->mat, f->mat); rm_set(&g->tex, f->tex); g->quality = b->quality; }
        RV fnn = rm_face_normal(f);
        std::vector<int> face;
        for (size_t j = 0; j < f->vi.size(); j++) {
            DX_D3DRMVERTEX v{};
            int k = f->vi[j];
            rv_out(b->v[(size_t)k], &v.position);
            RV nn = rm_fn(f, (int)j);
            rv_out(rlen(nn) > 0 ? nn : fnn, &v.normal);
            v.tu = b->tu[(size_t)k]; v.tv = b->tv[(size_t)k]; v.color = (vb_i32)b->vc[(size_t)k];
            face.push_back((int)g->v.size());
            g->v.push_back(v);
        }
        g->f.push_back(face);
    }
    *retV = rm_new("Direct3DRMMesh", m);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, AddMesh)(dxif *self, dxif *mesh)
{
    RmMB *b = rm_mb(self);
    RmMesh *m = rm_mesh(mesh);
    if (!b || !m) return D3DRMERR_BADOBJECT;
    for (RmGroup &g : m->g) {
        int v0 = (int)b->v.size(), n0 = (int)b->n.size();
        for (auto &v : g.v) { int k = b->addv(rv_of(v.position)); b->tu[(size_t)k] = v.tu; b->tv[(size_t)k] = v.tv; b->addn(rv_of(v.normal)); }
        for (auto &face : g.f) {
            dxif *fp = rm_face_new(b);
            RmFace *f = rm_face(fp);
            for (int x : face) { f->vi.push_back(v0 + x); f->ni.push_back(n0 + x); }
            f->color = g.color; rm_set(&f->mat, g.mat); rm_set(&f->tex, g.tex);
            dx_release(fp);
        }
    }
    return DX_OK;
}

/* ---------------------------------------------------------------- frames */
struct RmMoveCb { vbobj fn, arg; vb_i32 flags; };
struct RmFrame : RmObj {
    RmFrame *parent = nullptr;                   /* (the parent has the reference) */
    std::vector<dxif *> kids, vis, lights;       /* references */
    RM4 m = rm_id();                             /* to the parent's coordinates */
    RV raxis{ 0, 0, 0 }; float rth = 0;          /* SetRotation: the axis in the parent's coordinates, per unit */
    RV vel{ 0, 0, 0 }; vb_i32 velrot = 0;
    RV axd{ 0, 0, 1 }, axu{ 0, 1, 0 };           /* SetAxes */
    vb_u32 color = 0xFFFFFFFF; dxif *mat = nullptr, *tex = nullptr; vb_i32 matmode = 0;
    vb_u32 bg = 0xFF000000; dxif *bgimg = nullptr, *bgdepth = nullptr;
    vb_i32 fog = 0, fogmode = 0, fogmethod = 1; vb_u32 fogcolor = 0; float fogstart = 1, fogend = 1000, fogdens = 1;
    vb_i32 sort = 0, zb = 0, trav = 3, inherit = 1, boxen = 0;
    DX_D3DRMBOX box{};
    DX_D3DRMMATERIALOVERRIDE ovr{}; dxif *ovrtex = nullptr;
    std::vector<RmMoveCb> cbs;
    const char *klass() const override { return "Frame"; }
    ~RmFrame() override;
};
static std::unordered_set<RmFrame *> rm_frames;  /* (Tick moves them) */
static RmFrame *rm_frame(dxif *p) { return dx_impl<RmFrame>(p); }
/* the interface of the object itself (one of its others is the same object) */
static dxif *rm_prim(dxif *p) { return p && !p->foreign && p->owner ? &((dxobj *)p->owner)->itf : p; }
static bool rm_same(dxif *a, dxif *b) { return a && b && dx_obj(a) && dx_obj(a) == dx_obj(b); }
RmFrame::~RmFrame()
{
    rm_frames.erase(this);
    for (dxif *k : kids) { if (RmFrame *f = rm_frame(k)) f->parent = nullptr; dx_release(k); }
    for (dxif *v : vis) dx_release(v);
    for (dxif *l : lights) dx_release(l);
    dx_drop(&mat); dx_drop(&tex); dx_drop(&bgimg); dx_drop(&bgdepth); dx_drop(&ovrtex);
    for (RmMoveCb &c : cbs) { if (c.fn) vb_orelease(c.fn); if (c.arg) vb_orelease(c.arg); }
}
static RM4 rm_world(RmFrame *f)
{
    RM4 w = f ? f->m : rm_id();
    for (RmFrame *p = f ? f->parent : nullptr; p; p = p->parent) w = rm_mul(w, p->m);
    return w;
}
static RM4 rm_refw(dxif *ref) { RmFrame *r = rm_frame(ref); return r ? rm_world(r) : rm_id(); }
static RmFrame *rm_scene(RmFrame *f) { while (f && f->parent) f = f->parent; return f; }
static void rm_attach(RmFrame *parent, dxif *childp)
{
    RmFrame *c = rm_frame(childp);
    if (!c || !parent || c == parent) return;
    for (RmFrame *p = parent; p; p = p->parent) if (p == c) return;   /* (no cycles) */
    dx_keep(rm_prim(childp));
    if (RmFrame *old = c->parent) {
        for (size_t i = 0; i < old->kids.size(); i++)
            if (rm_frame(old->kids[i]) == c) { dx_release(old->kids[i]); old->kids.erase(old->kids.begin() + (long)i); break; }
    }
    c->parent = parent;
    parent->kids.push_back(rm_prim(childp));
}
static dxif *rm_frame_new(dxif *parent)
{
    RmFrame *f = new RmFrame;
    dxif *p = rm_new("Direct3DRMFrame3", f);
    if (!p) return nullptr;
    rm_frames.insert(f);
    if (RmFrame *pf = rm_frame(parent)) rm_attach(pf, p);
    return p;
}
/* a vector of ref's coordinates in the parent's (frames: Nothing is the scene) */
static RV rm_to_parent_v(RmFrame *f, dxif *ref, RV v)
{
    RV w = rm_xfv(rm_refw(ref), v);
    return f->parent ? rm_xfv(rm_inv(rm_world(f->parent)), w) : w;
}
static RV rm_from_parent_v(RmFrame *f, dxif *ref, RV v)
{
    RV w = f->parent ? rm_xfv(rm_world(f->parent), v) : v;
    return rm_xfv(rm_inv(rm_refw(ref)), w);
}
static void rm_set_axes(RM4 &m, RV d, RV u)
{
    RV z = rnorm(d);
    RV y = rnorm(u - z * rdot(u, z));
    RV x = rcross(y, z);
    rm_setrow(m, 0, x); rm_setrow(m, 1, y); rm_setrow(m, 2, z);
}
#define RMF(self) RmFrame *f = rm_frame(self); if (!f) return D3DRMERR_BADOBJECT
DXM(Direct3DRMFrame3, AddVisual)(dxif *self, dxif *v)
{
    RMF(self);
    if (!v || !dx_obj(v)) return D3DRMERR_BADOBJECT;
    dxif *p = rm_prim(v);
    dx_keep(p);
    f->vis.push_back(p);
    return DX_OK;
}
DXM(Direct3DRMFrame3, DeleteVisual)(dxif *self, dxif *v)
{
    RMF(self);
    for (size_t i = 0; i < f->vis.size(); i++)
        if (rm_same(f->vis[i], v)) { dx_release(f->vis[i]); f->vis.erase(f->vis.begin() + (long)i); return DX_OK; }
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRMFrame3, GetVisuals)(dxif *self, dxif **r) { RMF(self); *r = rm_arr_new("Direct3DRMVisualArray", f->vis); return DX_OK; }
DXM(Direct3DRMFrame3, GetVisualCount)(dxif *self, vb_i32 *n) { RMF(self); *n = (vb_i32)f->vis.size(); return DX_OK; }
DXM(Direct3DRMFrame3, GetVisual)(dxif *self, vb_i32 i, dxif **r)
{
    RMF(self);
    *r = nullptr;
    if (i < 0 || i >= (vb_i32)f->vis.size()) return D3DRMERR_BADVALUE;
    if (rm_frame(f->vis[(size_t)i])) return DXE_FAIL;   /* (a frame as a visual: VB6 with dx7vb gives E_FAIL) */
    return rm_out(f->vis[(size_t)i], r);
}
DXM(Direct3DRMFrame3, AddLight)(dxif *self, dxif *l)
{
    RMF(self);
    if (!rm_light(l)) return D3DRMERR_BADOBJECT;
    dxif *p = rm_prim(l);
    dx_keep(p);
    f->lights.push_back(p);
    return DX_OK;
}
DXM(Direct3DRMFrame3, DeleteLight)(dxif *self, dxif *l)
{
    RMF(self);
    for (size_t i = 0; i < f->lights.size(); i++)
        if (rm_same(f->lights[i], l)) { dx_release(f->lights[i]); f->lights.erase(f->lights.begin() + (long)i); return DX_OK; }
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRMFrame3, GetLights)(dxif *self, dxif **r) { RMF(self); *r = rm_arr_new("Direct3DRMLightArray", f->lights); return DX_OK; }
DXM(Direct3DRMFrame3, AddChild)(dxif *self, dxif *c)
{
    RMF(self);
    if (!rm_frame(c)) return D3DRMERR_BADOBJECT;
    rm_attach(f, c);
    return DX_OK;
}
DXM(Direct3DRMFrame3, DeleteChild)(dxif *self, dxif *c)
{
    RMF(self);
    for (size_t i = 0; i < f->kids.size(); i++)
        if (rm_same(f->kids[i], c)) {
            rm_frame(f->kids[i])->parent = nullptr;
            dxif *k = f->kids[i];
            f->kids.erase(f->kids.begin() + (long)i);
            dx_release(k);
            return DX_OK;
        }
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRMFrame3, GetChildren)(dxif *self, dxif **r) { RMF(self); *r = rm_arr_new("Direct3DRMFrameArray", f->kids); return DX_OK; }
DXM(Direct3DRMFrame3, GetParent)(dxif *self, dxif **r) { RMF(self); *r = nullptr; return f->parent ? rm_out(f->parent->me, r) : DX_OK; }
DXM(Direct3DRMFrame3, GetScene)(dxif *self, dxif **r) { RMF(self); return rm_out(rm_scene(f)->me, r); }
/* transformations */
DXM(Direct3DRMFrame3, AddTranslation)(dxif *self, vb_i32 t, float x, float y, float z) { RMF(self); f->m = rm_combine(f->m, rm_trans(x, y, z), t); return DX_OK; }
DXM(Direct3DRMFrame3, AddScale)(dxif *self, vb_i32 t, float x, float y, float z) { RMF(self); f->m = rm_combine(f->m, rm_scale(x, y, z), t); return DX_OK; }
DXM(Direct3DRMFrame3, AddRotation)(dxif *self, vb_i32 t, float x, float y, float z, float th)
{
    RMF(self);
    if (x == 0 && y == 0 && z == 0) return D3DRMERR_BADVALUE;
    f->m = rm_combine(f->m, rm_rot(rv(x, y, z), th), t);
    return DX_OK;
}
static bool rm_mat16(vbvar *a, RM4 *m, bool put)
{
    vbarr *x = rm_varr(a);
    if (!x || x->n < 16 || x->esz != 4) return false;
    for (int i = 0; i < 16; i++) { if (put) rm_aput(x, i, (&m->m[0][0])[i]); else rm_aget(x, i, &(&m->m[0][0])[i]); }
    return true;
}
DXM(Direct3DRMFrame3, AddTransform)(dxif *self, vb_i32 t, vbvar *val)
{
    RMF(self);
    RM4 m;
    if (!rm_mat16(val, &m, false)) return DXE_INVALIDARG;
    f->m = rm_combine(f->m, m, t);
    return DX_OK;
}
DXM(Direct3DRMFrame3, GetTransform)(dxif *self, dxif *ref, vbvar *val)
{
    RMF(self);
    RM4 m = rm_mul(rm_world(f), rm_inv(rm_refw(ref)));
    return rm_mat16(val, &m, true) ? DX_OK : DXE_INVALIDARG;
}
DXM(Direct3DRMFrame3, SetPosition)(dxif *self, dxif *ref, float x, float y, float z)
{
    RMF(self);
    RV w = rm_xf(rm_refw(ref), rv(x, y, z));
    RV p = f->parent ? rm_xf(rm_inv(rm_world(f->parent)), w) : w;
    f->m.m[3][0] = p.x; f->m.m[3][1] = p.y; f->m.m[3][2] = p.z;
    return DX_OK;
}
DXM(Direct3DRMFrame3, GetPosition)(dxif *self, dxif *ref, DX_D3DVECTOR *pos)
{
    RMF(self);
    RV w = rm_row(rm_world(f), 3);
    rv_out(rm_xf(rm_inv(rm_refw(ref)), w), pos);
    return DX_OK;
}
DXM(Direct3DRMFrame3, SetOrientation)(dxif *self, dxif *ref, float dx, float dy, float dz, float ux, float uy, float uz)
{
    RMF(self);
    RV d = rm_to_parent_v(f, ref, rv(dx, dy, dz)), u = rm_to_parent_v(f, ref, rv(ux, uy, uz));
    if (rlen(d) == 0) return D3DRMERR_BADVALUE;
    rm_set_axes(f->m, d, u);
    return DX_OK;
}
DXM(Direct3DRMFrame3, GetOrientation)(dxif *self, dxif *ref, DX_D3DVECTOR *dir, DX_D3DVECTOR *up)
{
    RMF(self);
    RM4 w = rm_world(f), ir = rm_inv(rm_refw(ref));
    rv_out(rnorm(rm_xfv(ir, rm_row(w, 2))), dir);
    rv_out(rnorm(rm_xfv(ir, rm_row(w, 1))), up);
    return DX_OK;
}
DXM(Direct3DRMFrame3, SetQuaternion)(dxif *self, dxif *ref, DX_D3DRMQUATERNION *q)
{
    RMF(self);
    RM4 r = rm_quat(q->s, rv_of(q->v));
    RV d = rm_to_parent_v(f, ref, rm_row(r, 2)), u = rm_to_parent_v(f, ref, rm_row(r, 1));
    rm_set_axes(f->m, d, u);
    return DX_OK;
}
DXM(Direct3DRMFrame3, LookAt)(dxif *self, dxif *tgt, dxif *ref, vb_i32 constraint)
{
    RMF(self);
    RmFrame *t = rm_frame(tgt);
    if (!t) return D3DRMERR_BADOBJECT;
    RM4 ir = rm_inv(rm_refw(ref));
    RV a = rm_xf(ir, rm_row(rm_world(f), 3)), b = rm_xf(ir, rm_row(rm_world(t), 3));
    RV d = b - a;
    if (rlen(d) == 0) return DX_OK;
    /* the up of the reference's axes (VB6 oracle rd4): CONSTRAIN_Z its y; CONSTRAIN_Y its -z; CONSTRAIN_X z x dir */
    RV dn = rnorm(d);
    RV u = constraint == 1 ? rv(0, 0, -1) : constraint == 2 ? rcross(rv(0, 0, 1), dn) : rv(0, 1, 0);
    if (rlen(u - dn * rdot(u, dn)) < 1e-6f) u = constraint == 1 ? rv(0, 1, 0) : rv(0, 0, 1);
    RV dp = rm_to_parent_v(f, ref, d), up = rm_to_parent_v(f, ref, u);
    rm_set_axes(f->m, dp, up);
    return DX_OK;
}
DXM(Direct3DRMFrame3, SetRotation)(dxif *self, dxif *ref, float x, float y, float z, float th)
{
    RMF(self);
    f->raxis = rm_to_parent_v(f, ref, rv(x, y, z));
    f->rth = th;
    return DX_OK;
}
DXM(Direct3DRMFrame3, GetRotation)(dxif *self, dxif *ref, DX_D3DVECTOR *axis, float *th)
{
    RMF(self);
    rv_out(rm_from_parent_v(f, ref, f->raxis), axis);
    *th = f->rth;
    return DX_OK;
}
DXM(Direct3DRMFrame3, SetVelocity)(dxif *self, dxif *ref, float x, float y, float z, vb_i32 wr)
{
    RMF(self);
    f->vel = rm_to_parent_v(f, ref, rv(x, y, z));
    f->velrot = wr;
    return DX_OK;
}
DXM(Direct3DRMFrame3, GetVelocity)(dxif *self, dxif *ref, DX_D3DVECTOR *v, vb_i32 inc)
{
    (void)inc;
    RMF(self);
    rv_out(rm_from_parent_v(f, ref, f->vel), v);
    return DX_OK;
}
DXM(Direct3DRMFrame3, SetAxes)(dxif *self, float dx, float dy, float dz, float ux, float uy, float uz) { RMF(self); f->axd = rv(dx, dy, dz); f->axu = rv(ux, uy, uz); return DX_OK; }
DXM(Direct3DRMFrame3, GetAxes)(dxif *self, DX_D3DVECTOR *d, DX_D3DVECTOR *u) { RMF(self); rv_out(f->axd, d); rv_out(f->axu, u); return DX_OK; }
DXM(Direct3DRMFrame3, Transform)(dxif *self, DX_D3DVECTOR *d, DX_D3DVECTOR *s) { RMF(self); rv_out(rm_xf(rm_world(f), rv_of(*s)), d); return DX_OK; }
DXM(Direct3DRMFrame3, InverseTransform)(dxif *self, DX_D3DVECTOR *d, DX_D3DVECTOR *s) { RMF(self); rv_out(rm_xf(rm_inv(rm_world(f)), rv_of(*s)), d); return DX_OK; }
static DXHR rm_xf_vectors(RmFrame *f, dxif *ref, vb_i32 num, vbvar *dst, vbvar *src, bool inv)
{
    RM4 m = rm_mul(rm_world(f), rm_inv(rm_refw(ref)));
    if (inv) m = rm_inv(m);
    vbarr *a = rm_varr(dst), *b = rm_varr(src);
    for (vb_i32 i = 0; i < num; i++) {
        DX_D3DVECTOR v{};
        if (!rm_aget(b, i, &v)) break;
        rv_out(rm_xf(m, rv_of(v)), &v);
        rm_aput(a, i, v);
    }
    return DX_OK;
}
DXM(Direct3DRMFrame3, TransformVectors)(dxif *self, dxif *ref, vb_i32 n, vbvar *d, vbvar *s) { RMF(self); return rm_xf_vectors(f, ref, n, d, s, false); }
DXM(Direct3DRMFrame3, InverseTransformVectors)(dxif *self, dxif *ref, vb_i32 n, vbvar *d, vbvar *s) { RMF(self); return rm_xf_vectors(f, ref, n, d, s, true); }
/* motion: the rotation and the velocity for the time delta, then the callbacks (Move, Tick) */
static void rm_cb_move(RmFrame *f, const RmMoveCb &c, float delta);
static void rm_move(RmFrame *f, float delta)
{
    dxif *keep = f->me;
    dx_keep(keep);
    if (f->rth != 0 && rlen(f->raxis) > 0) {
        RM4 r = rm_rot(f->raxis, f->rth * delta);
        for (int i = 0; i < 3; i++) rm_setrow(f->m, i, rm_xfv(r, rm_row(f->m, i)));
    }
    if (f->vel.x != 0 || f->vel.y != 0 || f->vel.z != 0) {
        f->m.m[3][0] += f->vel.x * delta; f->m.m[3][1] += f->vel.y * delta; f->m.m[3][2] += f->vel.z * delta;
    }
    std::vector<RmMoveCb> cbs = f->cbs;
    for (const RmMoveCb &c : cbs) if (!(c.flags & 1)) rm_cb_move(f, c, delta);
    std::vector<dxif *> kids = f->kids;
    for (dxif *k : kids) dx_keep(k);
    for (dxif *k : kids) { if (RmFrame *kf = rm_frame(k)) rm_move(kf, delta); dx_release(k); }
    for (const RmMoveCb &c : cbs) if (c.flags & 1) rm_cb_move(f, c, delta);
    dx_release(keep);
}
DXM(Direct3DRMFrame3, Move)(dxif *self, float delta) { RMF(self); rm_move(f, delta); return DX_OK; }
DXM(Direct3DRMFrame3, AddMoveCallback)(dxif *self, dxif *fn, dxif *arg, vb_i32 flags)
{
    RMF(self);
    if (!fn) return D3DRMERR_BADOBJECT;
    f->cbs.push_back(RmMoveCb{ rm_sink(fn), rm_sink(arg), flags });
    return DX_OK;
}
DXM(Direct3DRMFrame3, DeleteMoveCallback)(dxif *self, dxif *fn, dxif *arg)
{
    RMF(self);
    for (size_t i = 0; i < f->cbs.size(); i++)
        if (fn && f->cbs[i].fn == fn->owner && f->cbs[i].arg == (arg ? arg->owner : nullptr)) {
            if (f->cbs[i].fn) vb_orelease(f->cbs[i].fn);
            if (f->cbs[i].arg) vb_orelease(f->cbs[i].arg);
            f->cbs.erase(f->cbs.begin() + (long)i);
            return DX_OK;
        }
    return D3DRMERR_NOTFOUND;
}
/* the look of the frame (D3DRMMATERIAL_FROMFRAME) */
DXM(Direct3DRMFrame3, SetColor)(dxif *self, vb_i32 c) { RMF(self); f->color = (vb_u32)c; return DX_OK; }
DXM(Direct3DRMFrame3, SetColorRGB)(dxif *self, float r, float g, float b) { RMF(self); f->color = rm_rgba(r, g, b, 1); return DX_OK; }
DXM(Direct3DRMFrame3, GetColor)(dxif *self, vb_i32 *c) { RMF(self); *c = (vb_i32)f->color; return DX_OK; }
DXM(Direct3DRMFrame3, SetMaterial)(dxif *self, dxif *m) { RMF(self); rm_set(&f->mat, m); return DX_OK; }
DXM(Direct3DRMFrame3, GetMaterial)(dxif *self, dxif **r) { RMF(self); *r = nullptr; return f->mat ? rm_out(f->mat, r) : DX_OK; }
DXM(Direct3DRMFrame3, SetTexture)(dxif *self, dxif *t) { RMF(self); rm_set(&f->tex, t); return DX_OK; }
DXM(Direct3DRMFrame3, GetTexture)(dxif *self, dxif **r) { RMF(self); *r = nullptr; return f->tex ? rm_out(f->tex, r) : DX_OK; }
DXM(Direct3DRMFrame3, SetMaterialMode)(dxif *self, vb_i32 v) { RMF(self); f->matmode = v; return DX_OK; }
DXM(Direct3DRMFrame3, GetMaterialMode)(dxif *self, vb_i32 *v) { RMF(self); *v = f->matmode; return DX_OK; }
DXM(Direct3DRMFrame3, SetMaterialOverride)(dxif *self, DX_D3DRMMATERIALOVERRIDE *o) { RMF(self); f->ovr = *o; f->ovr.pTex = 0; return DX_OK; }
DXM(Direct3DRMFrame3, GetMaterialOverride)(dxif *self, DX_D3DRMMATERIALOVERRIDE *o) { RMF(self); *o = f->ovr; return DX_OK; }
DXM(Direct3DRMFrame3, SetMaterialOverrideTexture)(dxif *self, dxif *t) { RMF(self); rm_set(&f->ovrtex, t); return DX_OK; }
DXM(Direct3DRMFrame3, GetMaterialOverrideTexture)(dxif *self, dxif **r) { RMF(self); *r = nullptr; return f->ovrtex ? rm_out(f->ovrtex, r) : DX_OK; }
/* the scene (of a frame without a parent) */
DXM(Direct3DRMFrame3, SetSceneBackground)(dxif *self, vb_i32 c) { RMF(self); f->bg = (vb_u32)c; return DX_OK; }
DXM(Direct3DRMFrame3, SetSceneBackgroundRGB)(dxif *self, float r, float g, float b) { RMF(self); f->bg = rm_rgba(r, g, b, 1); return DX_OK; }
DXM(Direct3DRMFrame3, GetSceneBackground)(dxif *self, vb_i32 *c) { RMF(self); *c = (vb_i32)f->bg; return DX_OK; }
DXM(Direct3DRMFrame3, SetSceneBackgroundImage)(dxif *self, dxif *t) { RMF(self); rm_set(&f->bgimg, t); return DX_OK; }
DXM(Direct3DRMFrame3, SetSceneBackgroundDepth)(dxif *self, dxif *s) { RMF(self); rm_set(&f->bgdepth, s); return DX_OK; }
DXM(Direct3DRMFrame3, GetSceneBackgroundDepth)(dxif *self, dxif **r) { RMF(self); *r = nullptr; return f->bgdepth ? rm_out(f->bgdepth, r) : DX_OK; }
DXM(Direct3DRMFrame3, SetSceneFogEnable)(dxif *self, vb_i32 e) { RMF(self); f->fog = e ? 1 : 0; return DX_OK; }
DXM(Direct3DRMFrame3, GetSceneFogEnable)(dxif *self, vb_i32 *e) { RMF(self); *e = f->fog; return DX_OK; }
DXM(Direct3DRMFrame3, SetSceneFogColor)(dxif *self, vb_i32 c) { RMF(self); f->fogcolor = (vb_u32)c; return DX_OK; }
DXM(Direct3DRMFrame3, GetSceneFogColor)(dxif *self, vb_i32 *c) { RMF(self); *c = (vb_i32)f->fogcolor; return DX_OK; }
DXM(Direct3DRMFrame3, SetSceneFogMode)(dxif *self, vb_i32 m) { RMF(self); f->fogmode = m; return DX_OK; }
DXM(Direct3DRMFrame3, GetSceneFogMode)(dxif *self, vb_i32 *m) { RMF(self); *m = f->fogmode; return DX_OK; }
DXM(Direct3DRMFrame3, SetSceneFogMethod)(dxif *self, vb_i32 m) { RMF(self); f->fogmethod = m; return DX_OK; }
DXM(Direct3DRMFrame3, GetSceneFogMethod)(dxif *self, vb_i32 *m) { RMF(self); *m = f->fogmethod; return DX_OK; }
DXM(Direct3DRMFrame3, SetSceneFogParams)(dxif *self, float s, float e, float d) { RMF(self); f->fogstart = s; f->fogend = e; f->fogdens = d; return DX_OK; }
DXM(Direct3DRMFrame3, GetSceneFogParams)(dxif *self, float *s, float *e, float *d) { RMF(self); *s = f->fogstart; *e = f->fogend; *d = f->fogdens; return DX_OK; }
DXM(Direct3DRMFrame3, SetSortMode)(dxif *self, vb_i32 v) { RMF(self); f->sort = v; return DX_OK; }
DXM(Direct3DRMFrame3, GetSortMode)(dxif *self, vb_i32 *v) { RMF(self); *v = f->sort; return DX_OK; }
DXM(Direct3DRMFrame3, SetZbufferMode)(dxif *self, vb_i32 v) { RMF(self); f->zb = v; return DX_OK; }
DXM(Direct3DRMFrame3, GetZBufferMode)(dxif *self, vb_i32 *v) { RMF(self); *v = f->zb; return DX_OK; }
DXM(Direct3DRMFrame3, SetTraversalOptions)(dxif *self, vb_i32 v) { RMF(self); f->trav = v; return DX_OK; }
DXM(Direct3DRMFrame3, GetTraversalOptions)(dxif *self, vb_i32 *v) { RMF(self); *v = f->trav; return DX_OK; }
DXM(Direct3DRMFrame3, SetInheritAxes)(dxif *self, vb_i32 v) { RMF(self); f->inherit = v ? 1 : 0; return DX_OK; }
DXM(Direct3DRMFrame3, GetInheritAxes)(dxif *self, vb_i32 *v) { RMF(self); *v = f->inherit; return DX_OK; }
DXM(Direct3DRMFrame3, SetBoxEnable)(dxif *self, vb_i32 v) { RMF(self); f->boxen = v ? 1 : 0; return DX_OK; }
DXM(Direct3DRMFrame3, GetBoxEnable)(dxif *self, vb_i32 *v) { RMF(self); *v = f->boxen; return DX_OK; }
DXM(Direct3DRMFrame3, SetBox)(dxif *self, DX_D3DRMBOX *b) { RMF(self); f->box = *b; return DX_OK; }
DXM(Direct3DRMFrame3, GetBox)(dxif *self, DX_D3DRMBOX *b) { RMF(self); *b = f->box; return f->boxen ? DX_OK : (DXHR)0x88760334; }
/* the box of all the visuals under the frame, in its coordinates */
static void rm_hbox(RmFrame *f, const RM4 &m, RV *mn, RV *mx, bool *any, int depth)
{
    if (depth > 64) return;
    auto add = [&](RV p) {
        p = rm_xf(m, p);
        if (!*any) { *mn = *mx = p; *any = true; return; }
        mn->x = std::min(mn->x, p.x); mn->y = std::min(mn->y, p.y); mn->z = std::min(mn->z, p.z);
        mx->x = std::max(mx->x, p.x); mx->y = std::max(mx->y, p.y); mx->z = std::max(mx->z, p.z);
    };
    for (dxif *v : f->vis) {
        if (RmMB *b = rm_mb(v)) { RV a, c; bool k = false; rm_mb_box(b, &a, &c, &k); if (k) for (int i = 0; i < 8; i++) add(rv(i & 1 ? c.x : a.x, i & 2 ? c.y : a.y, i & 4 ? c.z : a.z)); }
        else if (RmMesh *me = rm_mesh(v)) { for (RmGroup &g : me->g) for (auto &x : g.v) add(rv_of(x.position)); }
        else if (RmFrame *vf = rm_frame(v)) { if (vf != f) rm_hbox(vf, m, mn, mx, any, depth + 1); }
    }
    for (dxif *k : f->kids) if (RmFrame *kf = rm_frame(k)) rm_hbox(kf, rm_mul(kf->m, m), mn, mx, any, depth + 1);
}
DXM(Direct3DRMFrame3, GetHierarchyBox)(dxif *self, DX_D3DRMBOX *b)
{
    RMF(self);
    RV mn = rv(0, 0, 0), mx = rv(0, 0, 0); bool any = false;
    rm_hbox(f, rm_id(), &mn, &mx, &any, 0);
    rv_out(mn, &b->min); rv_out(mx, &b->max);
    return DX_OK;
}
/* a builder from the visuals of a frame (and its children), in the frame's coordinates */
static void rm_mb_add_frame(RmMB *a, RmFrame *f, const RM4 &m, int depth)
{
    if (depth > 64) return;
    for (dxif *v : f->vis) {
        if (RmMB *b = rm_mb(v)) { if (b != a) rm_mb_append(a, b, &m); }
        else if (RmMesh *me = rm_mesh(v)) {
            dxif *tmp = rm_mb_new();
            RmMB *t = rm_mb(tmp);
            if (t) { dxm_Direct3DRMMeshBuilder3_AddMesh(tmp, me->me); rm_mb_append(a, t, &m); }
            dx_release(tmp);
        }
    }
    for (dxif *k : f->kids) if (RmFrame *kf = rm_frame(k)) rm_mb_add_frame(a, kf, rm_mul(kf->m, m), depth + 1);
}
DXM(Direct3DRMMeshBuilder3, AddFrame)(dxif *self, dxif *frame)
{
    RmMB *a = rm_mb(self);
    RmFrame *f = rm_frame(frame);
    if (!a || !f) return D3DRMERR_BADOBJECT;
    rm_mb_add_frame(a, f, rm_id(), 0);
    return DX_OK;
}

/* ---------------------------------------------------------------- the program's callbacks (Implements) */
static const char *rm_iid(const char *iface)
{
    int i = dx_iface_index(iface);
    return i >= 0 && dx_ifaces[i].cls->comvts ? dx_ifaces[i].cls->comvts[0]->iid : "";
}
#pragma push_macro("slots")
#undef slots
/* a member of an interface the program's object implements (the slot of its vb_comvt), with Variants */
static bool rm_call(vbobj o, const char *iface, const char *member, vb_i32 argc, vbvar *argv, vbvar *ret = nullptr)
{
    if (!o) return false;
    const char *iid = rm_iid(iface);
    const vb_comvt *const *cvs = o->cls->comvts;
    for (int i = 0; cvs && cvs[i]; i++) {
        if (strcasecmp(cvs[i]->iid, iid)) continue;
        for (vb_i32 k = 0; k < cvs[i]->nslots; k++)
            if (!strcmp(cvs[i]->slots[k].name, member)) {
                vb_oaddref(o);
                vbvar r = cvs[i]->slots[k].fn(o, argc, argv);
                if (ret) *ret = r;
                vb_orelease(o);
                return true;
            }
    }
    return false;
}
#pragma pop_macro("slots")
static vbvar rm_vobj(dxif *p) { return p && p->owner ? vb_v_obj(p->owner) : vb_v_obj(nullptr); }
static void rm_cb_move(RmFrame *f, const RmMoveCb &c, float delta)
{
    vb_i32 mk = vb_mark();
    vbvar a[3] = { rm_vobj(f->me), vb_v_obj(c.arg), vb_v_f(delta) };
    rm_call(c.fn, "Direct3DRMFrameMoveCallback3", "callbackrmframemove", 3, a);
    vb_release(mk);
}

/* ---------------------------------------------------------------- devices and viewports */
struct RmVp;
struct RmDev : RmObj {
    int w = 0, h = 0;
    dxif *clip = nullptr;                        /* CreateDeviceFromClipper (a reference) */
    dxif *surf = nullptr, *dd = nullptr;         /* CreateDeviceFromSurface (references) */
    std::vector<vb_u32> buf;                     /* the picture of a device of a clipper (0x00RRGGBB) */
    std::vector<float> z; bool noz = false;
    vb_i32 quality = 0x88, mode = 0, shades = 32, dither = 1, bufs = 1, model = 2, texq = 0, wire = 3, tris = 0;
    std::vector<dxif *> vps;                     /* the viewports (references) */
    std::vector<std::pair<vbobj, vbobj>> upd;    /* AddUpdateCallback */
    const char *klass() const override { return "Device"; }
    ~RmDev() override;
};
struct RmVp : RmObj {
    RmDev *dev = nullptr;                        /* (the device has the reference) */
    dxif *cam = nullptr;                         /* a reference */
    vb_i32 x = 0, y = 0, w = 0, h = 0, proj = 0, uni = 1;
    float front = 1, back = 100, field = 0.5f;
    bool planeset = false; float pl = -0.5f, pr = 0.5f, pb = -0.5f, pt = 0.5f;
    const char *klass() const override { return "Viewport"; }
    ~RmVp() override { dx_drop(&cam); }
};
static std::vector<RmDev *> rm_devs;
RmDev::~RmDev()
{
    rm_devs.erase(std::remove(rm_devs.begin(), rm_devs.end(), this), rm_devs.end());
    for (dxif *v : vps) { if (RmVp *p = dx_impl<RmVp>(v)) p->dev = nullptr; dx_release(v); }
    for (auto &u : upd) { if (u.first) vb_orelease(u.first); if (u.second) vb_orelease(u.second); }
    dx_drop(&clip); dx_drop(&surf); dx_drop(&dd);
}
static RmDev *rm_dev(dxif *p) { return dx_impl<RmDev>(p); }
static RmVp *rm_vp(dxif *p) { return dx_impl<RmVp>(p); }
#define RMD(self) RmDev *d = rm_dev(self); if (!d) return D3DRMERR_BADOBJECT
DXM(Direct3DRMDevice3, GetWidth)(dxif *self, vb_i32 *w) { RMD(self); *w = d->w; return DX_OK; }
DXM(Direct3DRMDevice3, GetHeight)(dxif *self, vb_i32 *h) { RMD(self); *h = d->h; return DX_OK; }
DXM(Direct3DRMDevice3, GetQuality)(dxif *self, vb_i32 *q) { RMD(self); *q = d->quality; return DX_OK; }
DXM(Direct3DRMDevice3, SetQuality)(dxif *self, vb_i32 q) { RMD(self); d->quality = q; return DX_OK; }
DXM(Direct3DRMDevice3, GetRenderMode)(dxif *self, vb_i32 *m) { RMD(self); *m = d->mode; return DX_OK; }
DXM(Direct3DRMDevice3, SetRenderMode)(dxif *self, vb_i32 m) { RMD(self); d->mode = m; return DX_OK; }
DXM(Direct3DRMDevice3, GetShades)(dxif *self, vb_i32 *n) { RMD(self); *n = d->shades; return DX_OK; }
DXM(Direct3DRMDevice3, SetShades)(dxif *self, vb_i32 n) { RMD(self); d->shades = n; return DX_OK; }
DXM(Direct3DRMDevice3, GetDither)(dxif *self, vb_i32 *n) { RMD(self); *n = d->dither; return DX_OK; }
DXM(Direct3DRMDevice3, SetDither)(dxif *self, vb_i32 n) { RMD(self); d->dither = n ? 1 : 0; return DX_OK; }
DXM(Direct3DRMDevice3, GetBufferCount)(dxif *self, vb_i32 *n) { RMD(self); *n = d->bufs; return DX_OK; }
DXM(Direct3DRMDevice3, SetBufferCount)(dxif *self, vb_i32 n) { RMD(self); d->bufs = n; return DX_OK; }
DXM(Direct3DRMDevice3, GetColorModel)(dxif *self, vb_i32 *n) { RMD(self); *n = d->model; return DX_OK; }
DXM(Direct3DRMDevice3, GetTextureQuality)(dxif *self, vb_i32 *n) { RMD(self); *n = d->texq; return DX_OK; }
DXM(Direct3DRMDevice3, SetTextureQuality)(dxif *self, vb_i32 n) { RMD(self); d->texq = n; return DX_OK; }
DXM(Direct3DRMDevice3, GetWireframeOptions)(dxif *self, vb_i32 *n) { RMD(self); *n = d->wire; return DX_OK; }
DXM(Direct3DRMDevice3, GetTrianglesDrawn)(dxif *self, vb_i32 *n) { RMD(self); *n = d->tris; return DX_OK; }
DXM(Direct3DRMDevice3, GetViewports)(dxif *self, dxif **r) { RMD(self); *r = rm_arr_new("Direct3DRMViewportArray", d->vps); return DX_OK; }
DXM(Direct3DRMDevice3, HandleActivate)(dxif *self, vb_i32 w) { (void)w; RMD(self); return DX_OK; }
DXM(Direct3DRMDevice3, FindPreferredTextureFormat)(dxif *self, vb_i32 bits, vb_i32 flags, DX_DDPIXELFORMAT *pf)
{
    (void)bits;
    RMD(self);
    DxPF p = dx_pf_of(32);
    if (flags & 1) p.a = 0xFF000000u;            /* D3DRMFPTF_ALPHA */
    dx_pf_out(p, pf);
    if (p.a) pf->lFlags |= 1;                     /* DDPF_ALPHAPIXELS */
    return DX_OK;
}
DXM(Direct3DRMDevice3, AddUpdateCallback)(dxif *self, dxif *fn, dxif *arg)
{
    RMD(self);
    if (!fn) return D3DRMERR_BADOBJECT;
    d->upd.push_back({ rm_sink(fn), rm_sink(arg) });
    return DX_OK;
}
DXM(Direct3DRMDevice3, DeleteUpdateCallback)(dxif *self, dxif *fn, dxif *arg)
{
    RMD(self);
    for (size_t i = 0; i < d->upd.size(); i++)
        if (fn && d->upd[i].first == fn->owner && d->upd[i].second == (arg ? arg->owner : nullptr)) {
            if (d->upd[i].first) vb_orelease(d->upd[i].first);
            if (d->upd[i].second) vb_orelease(d->upd[i].second);
            d->upd.erase(d->upd.begin() + (long)i);
            return DX_OK;
        }
    return D3DRMERR_NOTFOUND;
}
#define RMV(self) RmVp *v = rm_vp(self); if (!v) return D3DRMERR_BADOBJECT
DXM(Direct3DRMViewport2, GetX)(dxif *self, vb_i32 *r) { RMV(self); *r = v->x; return DX_OK; }
DXM(Direct3DRMViewport2, GetY)(dxif *self, vb_i32 *r) { RMV(self); *r = v->y; return DX_OK; }
DXM(Direct3DRMViewport2, GetWidth)(dxif *self, vb_i32 *r) { RMV(self); *r = v->w; return DX_OK; }
DXM(Direct3DRMViewport2, GetHeight)(dxif *self, vb_i32 *r) { RMV(self); *r = v->h; return DX_OK; }
DXM(Direct3DRMViewport2, GetField)(dxif *self, float *r) { RMV(self); *r = v->field; return DX_OK; }
DXM(Direct3DRMViewport2, SetField)(dxif *self, float f)
{
    RMV(self);
    if (f <= 0) return D3DRMERR_BADVALUE;
    v->field = f; v->planeset = false; v->pl = v->pb = -f; v->pr = v->pt = f;
    return DX_OK;
}
DXM(Direct3DRMViewport2, GetFront)(dxif *self, float *r) { RMV(self); *r = v->front; return DX_OK; }
DXM(Direct3DRMViewport2, SetFront)(dxif *self, float f) { RMV(self); if (f <= 0 || f >= v->back) return D3DRMERR_BADVALUE; v->front = f; return DX_OK; }
DXM(Direct3DRMViewport2, GetBack)(dxif *self, float *r) { RMV(self); *r = v->back; return DX_OK; }
DXM(Direct3DRMViewport2, SetBack)(dxif *self, float b) { RMV(self); if (b <= v->front) return D3DRMERR_BADVALUE; v->back = b; return DX_OK; }
DXM(Direct3DRMViewport2, GetProjection)(dxif *self, vb_i32 *r) { RMV(self); *r = v->proj; return DX_OK; }
DXM(Direct3DRMViewport2, SetProjection)(dxif *self, vb_i32 p) { RMV(self); v->proj = p; return DX_OK; }
DXM(Direct3DRMViewport2, GetUniformScaling)(dxif *self, vb_i32 *r) { RMV(self); *r = v->uni; return DX_OK; }
DXM(Direct3DRMViewport2, SetUniformScaling)(dxif *self, vb_i32 u) { RMV(self); v->uni = u ? 1 : 0; return DX_OK; }
DXM(Direct3DRMViewport2, SetPlane)(dxif *self, float l, float r, float b, float t)
{
    RMV(self);
    if (l >= r || b >= t) return D3DRMERR_BADVALUE;
    v->pl = l; v->pr = r; v->pb = b; v->pt = t; v->planeset = true;
    v->field = ((r - l) / 2 + (t - b) / 2) / 2;
    return DX_OK;
}
DXM(Direct3DRMViewport2, GetPlane)(dxif *self, float *l, float *r, float *b, float *t) { RMV(self); *l = v->pl; *r = v->pr; *b = v->pb; *t = v->pt; return DX_OK; }
DXM(Direct3DRMViewport2, GetCamera)(dxif *self, dxif **r) { RMV(self); *r = nullptr; return v->cam ? rm_out(v->cam, r) : DX_OK; }
DXM(Direct3DRMViewport2, SetCamera)(dxif *self, dxif *f) { RMV(self); if (!rm_frame(f)) return D3DRMERR_BADOBJECT; rm_set(&v->cam, rm_prim(f)); return DX_OK; }
DXM(Direct3DRMViewport2, GetDevice)(dxif *self, dxif **r) { RMV(self); *r = nullptr; return v->dev ? rm_out(v->dev->me, r) : D3DRMERR_BADOBJECT; }
DXM(Direct3DRMViewport2, Configure)(dxif *self, vb_i32 x, vb_i32 y, vb_i32 w, vb_i32 h)
{
    RMV(self);
    if (w <= 0 || h <= 0) return D3DRMERR_BADVALUE;
    v->x = x; v->y = y; v->w = w; v->h = h;
    return DX_OK;
}
DXM(Direct3DRMViewport2, ForceUpdate)(dxif *self, vb_i32 x1, vb_i32 y1, vb_i32 x2, vb_i32 y2) { (void)x1; (void)y1; (void)x2; (void)y2; RMV(self); return DX_OK; }

/* ---------------------------------------------------------------- animations */
struct RmKey { vb_i32 type, id; float t, x, y, z, s; };
struct RmAnim : RmObj {
    dxif *frame = nullptr;                       /* a reference */
    vb_i32 opts = 2 | 4;                         /* CLOSED, LINEARPOSITION (VB6: 6; without POSITION or
                                                    SCALEANDROTATION SetTime moves nothing) */
    std::vector<RmKey> keys; vb_i32 nextid = 1;
    const char *klass() const override { return "Animation"; }
    ~RmAnim() override { dx_drop(&frame); }
};
struct RmAnimSet : RmObj {
    std::vector<dxif *> anims;
    const char *klass() const override { return "AnimationSet"; }
    ~RmAnimSet() override { for (dxif *a : anims) dx_release(a); }
};
static RmAnim *rm_anim(dxif *p) { return dx_impl<RmAnim>(p); }
static void rm_anim_key(RmAnim *a, RmKey k)
{
    k.id = a->nextid++;
    size_t i = 0;
    while (i < a->keys.size() && (a->keys[i].type < k.type || (a->keys[i].type == k.type && a->keys[i].t <= k.t))) i++;
    a->keys.insert(a->keys.begin() + (long)i, k);
}
#define RMA(self) RmAnim *a = rm_anim(self); if (!a) return D3DRMERR_BADOBJECT
DXM(Direct3DRMAnimation2, SetOptions)(dxif *self, vb_i32 f) { RMA(self); a->opts = f; return DX_OK; }
DXM(Direct3DRMAnimation2, GetOptions)(dxif *self, vb_i32 *f) { RMA(self); *f = a->opts; return DX_OK; }
DXM(Direct3DRMAnimation2, AddRotateKey)(dxif *self, float t, DX_D3DRMQUATERNION *q) { RMA(self); rm_anim_key(a, RmKey{ 1, 0, t, q->v.x, q->v.y, q->v.z, q->s }); return DX_OK; }
DXM(Direct3DRMAnimation2, AddScaleKey)(dxif *self, float t, float x, float y, float z) { RMA(self); rm_anim_key(a, RmKey{ 2, 0, t, x, y, z, 0 }); return DX_OK; }
DXM(Direct3DRMAnimation2, AddPositionKey)(dxif *self, float t, float x, float y, float z) { RMA(self); rm_anim_key(a, RmKey{ 3, 0, t, x, y, z, 0 }); return DX_OK; }
DXM(Direct3DRMAnimation2, AddKey)(dxif *self, DX_D3DRMANIMATIONKEY *k)
{
    RMA(self);
    if (k->lKeyType < 1 || k->lKeyType > 3) return D3DRMERR_BADVALUE;
    rm_anim_key(a, RmKey{ k->lKeyType, 0, k->dvTime, k->dvX, k->dvY, k->dvZ, k->dvS });
    k->lID = a->nextid - 1;
    return DX_OK;
}
DXM(Direct3DRMAnimation2, DeleteKey)(dxif *self, float t)
{
    RMA(self);
    for (size_t i = 0; i < a->keys.size(); i++) if (a->keys[i].t == t) { a->keys.erase(a->keys.begin() + (long)i); return DX_OK; }
    return D3DRMERR_NOSUCHKEY;
}
DXM(Direct3DRMAnimation2, DeleteKeyById)(dxif *self, vb_i32 id)
{
    RMA(self);
    for (size_t i = 0; i < a->keys.size(); i++) if (a->keys[i].id == id) { a->keys.erase(a->keys.begin() + (long)i); return DX_OK; }
    return D3DRMERR_NOSUCHKEY;
}
DXM(Direct3DRMAnimation2, ModifyKey)(dxif *self, DX_D3DRMANIMATIONKEY *k)
{
    RMA(self);
    for (RmKey &x : a->keys) if (x.id == k->lID) { x.x = k->dvX; x.y = k->dvY; x.z = k->dvZ; x.s = k->dvS; return DX_OK; }
    return D3DRMERR_NOSUCHKEY;
}
DXM(Direct3DRMAnimation2, GetKeysCount)(dxif *self, float t0, float t1, vb_i32 *n)
{
    RMA(self);
    *n = 0;
    for (RmKey &x : a->keys) if (x.t >= t0 && x.t <= t1) (*n)++;
    return DX_OK;
}
DXM(Direct3DRMAnimation2, GetKeys)(dxif *self, float t0, float t1, vbvar *arr)
{
    RMA(self);
    vbarr *v = rm_varr(arr);
    vb_i32 i = 0;
    for (RmKey &x : a->keys) {
        if (x.t < t0 || x.t > t1) continue;
        DX_D3DRMANIMATIONKEY k{};
        k.lSize = (vb_i32)sizeof k; k.lKeyType = x.type; k.dvTime = x.t; k.lID = x.id; k.dvX = x.x; k.dvY = x.y; k.dvZ = x.z; k.dvS = x.s;
        rm_aput(v, i++, k);
    }
    return DX_OK;
}
DXM(Direct3DRMAnimation2, SetFrame)(dxif *self, dxif *f) { RMA(self); rm_set(&a->frame, f ? rm_prim(f) : nullptr); return DX_OK; }
DXM(Direct3DRMAnimation2, GetFrame)(dxif *self, dxif **r) { RMA(self); *r = nullptr; return a->frame ? rm_out(a->frame, r) : DX_OK; }
/* the value of the keys of a type at the time t (linear, or a spline through them) */
static bool rm_anim_value(RmAnim *a, vb_i32 type, float t, float out[4])
{
    std::vector<const RmKey *> k;
    for (const RmKey &x : a->keys) if (x.type == type) k.push_back(&x);
    if (k.empty()) return false;
    float t0 = k.front()->t, t1 = k.back()->t;
    if ((a->opts & 2) && t1 > t0) { t = std::fmod(t - t0, t1 - t0); if (t < 0) t += t1 - t0; t += t0; }   /* CLOSED */
    if (t <= t0 || k.size() == 1) { out[0] = k.front()->x; out[1] = k.front()->y; out[2] = k.front()->z; out[3] = k.front()->s; return true; }
    if (t >= t1) { out[0] = k.back()->x; out[1] = k.back()->y; out[2] = k.back()->z; out[3] = k.back()->s; return true; }
    size_t i = 0;
    while (i + 1 < k.size() && k[i + 1]->t < t) i++;
    const RmKey *p = k[i], *q = k[i + 1];
    float u = q->t > p->t ? (t - p->t) / (q->t - p->t) : 0;
    if (type == 1) {                              /* rotation: slerp of the quaternions */
        float qa[4] = { p->s, p->x, p->y, p->z }, qb[4] = { q->s, q->x, q->y, q->z };
        float d = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3];
        if (d < 0) { d = -d; for (float &x : qb) x = -x; }
        float wa = 1 - u, wb = u;
        if (d < 0.9995f) { float th = std::acos(d), s = std::sin(th); wa = std::sin((1 - u) * th) / s; wb = std::sin(u * th) / s; }
        out[3] = qa[0] * wa + qb[0] * wb; out[0] = qa[1] * wa + qb[1] * wb; out[1] = qa[2] * wa + qb[2] * wb; out[2] = qa[3] * wa + qb[3] * wb;
        return true;
    }
    if (type == 3 && (a->opts & 8) && k.size() > 2) {   /* SPLINEPOSITION: Catmull-Rom */
        const RmKey *p0 = i > 0 ? k[i - 1] : p, *p3 = i + 2 < k.size() ? k[i + 2] : q;
        auto cr = [&](float a0, float a1, float a2, float a3) {
            return 0.5f * ((2 * a1) + (-a0 + a2) * u + (2 * a0 - 5 * a1 + 4 * a2 - a3) * u * u + (-a0 + 3 * a1 - 3 * a2 + a3) * u * u * u);
        };
        out[0] = cr(p0->x, p->x, q->x, p3->x); out[1] = cr(p0->y, p->y, q->y, p3->y); out[2] = cr(p0->z, p->z, q->z, p3->z); out[3] = 0;
        return true;
    }
    out[0] = p->x + (q->x - p->x) * u; out[1] = p->y + (q->y - p->y) * u; out[2] = p->z + (q->z - p->z) * u; out[3] = p->s + (q->s - p->s) * u;
    return true;
}
static void rm_anim_set_time(RmAnim *a, float t)
{
    RmFrame *f = rm_frame(a->frame);
    if (!f) return;
    float r[4], s[4], p[4];
    bool hr = (a->opts & 16) && rm_anim_value(a, 1, t, r), hs = (a->opts & 16) && rm_anim_value(a, 2, t, s);
    bool hp = (a->opts & 32) && rm_anim_value(a, 3, t, p);
    RM4 m = f->m;
    RV pos = rm_row(m, 3);
    if (hr || hs) {
        RM4 rot = hr ? rm_quat(r[3], rv(r[0], r[1], r[2])) : rm_id();
        if (!hr) for (int i = 0; i < 3; i++) rm_setrow(rot, i, rnorm(rm_row(m, i)));
        RM4 sc = hs ? rm_scale(s[0], s[1], s[2]) : rm_id();
        m = rm_mul(sc, rot);
    }
    if (hp) pos = rv(p[0], p[1], p[2]);
    m.m[3][0] = pos.x; m.m[3][1] = pos.y; m.m[3][2] = pos.z;
    f->m = m;
}
DXM(Direct3DRMAnimation2, SetTime)(dxif *self, float t) { RMA(self); rm_anim_set_time(a, t); return DX_OK; }
#define RMAS(self) RmAnimSet *s = dx_impl<RmAnimSet>(self); if (!s) return D3DRMERR_BADOBJECT
DXM(Direct3DRMAnimationSet2, AddAnimation)(dxif *self, dxif *an) { RMAS(self); if (!rm_anim(an)) return D3DRMERR_BADOBJECT; dx_keep(rm_prim(an)); s->anims.push_back(rm_prim(an)); return DX_OK; }
DXM(Direct3DRMAnimationSet2, DeleteAnimation)(dxif *self, dxif *an)
{
    RMAS(self);
    for (size_t i = 0; i < s->anims.size(); i++) if (rm_same(s->anims[i], an)) { dx_release(s->anims[i]); s->anims.erase(s->anims.begin() + (long)i); return DX_OK; }
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRMAnimationSet2, GetAnimations)(dxif *self, dxif **r) { RMAS(self); *r = rm_arr_new("Direct3DRMAnimationArray", s->anims); return DX_OK; }
DXM(Direct3DRMAnimationSet2, SetTime)(dxif *self, float t) { RMAS(self); for (dxif *a : s->anims) if (RmAnim *x = rm_anim(a)) rm_anim_set_time(x, t); return DX_OK; }
DXM(Direct3DRMAnimationArray, GetSize)(dxif *self, vb_i32 *n) { return dxm_Direct3DRMObjectArray_GetSize(self, n); }
DXM(Direct3DRMAnimationArray, GetElement)(dxif *self, vb_i32 i, dxif **r) { return dxm_Direct3DRMObjectArray_GetElement(self, i, r); }

/* ---------------------------------------------------------------- interpolators: the values set at each index,
   Interpolate puts those of an index (between two: linear, nearest or spline) into the objects */
struct RmTrack { float idx; std::vector<float> v; dxif *ref; };
struct RmInterp : RmObj {
    const char *kind;                            /* "Frame", "Light" ... */
    float index = 0;
    std::map<std::string, std::vector<RmTrack>> tracks;
    std::vector<dxif *> attached;
    const char *klass() const override { return "Interpolator"; }
    explicit RmInterp(const char *k) : kind(k) {}
    ~RmInterp() override
    {
        for (auto &t : tracks) for (RmTrack &k : t.second) if (k.ref) dx_release(k.ref);
        for (dxif *a : attached) dx_release(a);
    }
};
static RmInterp *rm_interp(dxif *p) { return dx_impl<RmInterp>(p); }
static DXHR rm_ikey(dxif *self, const char *what, std::initializer_list<float> vals, dxif *ref = nullptr)
{
    RmInterp *ip = rm_interp(self);
    if (!ip) return D3DRMERR_BADOBJECT;
    std::vector<RmTrack> &t = ip->tracks[what];
    RmTrack k{ ip->index, std::vector<float>(vals), ref };
    if (ref) dx_keep(ref);
    size_t i = 0;
    while (i < t.size() && t[i].idx < k.idx) i++;
    if (i < t.size() && t[i].idx == k.idx) { if (t[i].ref) dx_release(t[i].ref); t[i] = k; }
    else t.insert(t.begin() + (long)i, k);
    return DX_OK;
}
static bool rm_ivalue(const std::vector<RmTrack> &t, float x, vb_i32 opts, std::vector<float> *out, dxif **ref)
{
    if (t.empty()) return false;
    float a = t.front().idx, b = t.back().idx;
    if ((opts & 2) && b > a) { x = std::fmod(x - a, b - a); if (x < 0) x += b - a; x += a; }   /* CLOSED */
    size_t i = 0;
    while (i + 1 < t.size() && t[i + 1].idx <= x) i++;
    *ref = t[i].ref;
    if (x <= a || i + 1 >= t.size() || (opts & 256)) { *out = t[x <= a ? 0 : i].v; return true; }
    const RmTrack &p = t[i], &q = t[i + 1];
    float u = (x - p.idx) / (q.idx - p.idx);
    out->resize(p.v.size());
    for (size_t k = 0; k < p.v.size() && k < q.v.size(); k++) (*out)[k] = p.v[k] + (q.v[k] - p.v[k]) * u;
    return true;
}
static void rm_iapply(RmInterp *ip, float x, dxif *obj, vb_i32 opts)
{
    for (auto &tr : ip->tracks) {
        std::vector<float> v; dxif *ref = nullptr;
        if (!rm_ivalue(tr.second, x, opts, &v, &ref)) continue;
        const std::string &n = tr.first;
        v.resize(8, 0);
        if (!strcmp(ip->kind, "Frame")) {
            if (n == "pos") dxm_Direct3DRMFrame3_SetPosition(obj, ref, v[0], v[1], v[2]);
            else if (n == "orient") dxm_Direct3DRMFrame3_SetOrientation(obj, ref, v[0], v[1], v[2], v[3], v[4], v[5]);
            else if (n == "rot") dxm_Direct3DRMFrame3_SetRotation(obj, ref, v[0], v[1], v[2], v[3]);
            else if (n == "vel") dxm_Direct3DRMFrame3_SetVelocity(obj, ref, v[0], v[1], v[2], (vb_i32)v[3]);
            else if (n == "quat") { DX_D3DRMQUATERNION q; q.s = v[0]; q.v.x = v[1]; q.v.y = v[2]; q.v.z = v[3]; dxm_Direct3DRMFrame3_SetQuaternion(obj, ref, &q); }
            else if (n == "color") dxm_Direct3DRMFrame3_SetColorRGB(obj, v[0], v[1], v[2]);
            else if (n == "bg") dxm_Direct3DRMFrame3_SetSceneBackgroundRGB(obj, v[0], v[1], v[2]);
            else if (n == "fogcolor") { if (RmFrame *f = rm_frame(obj)) f->fogcolor = rm_rgba(v[0], v[1], v[2], 1); }
            else if (n == "fogparams") dxm_Direct3DRMFrame3_SetSceneFogParams(obj, v[0], v[1], v[2]);
        } else if (!strcmp(ip->kind, "Light")) {
            if (n == "color") dxm_Direct3DRMLight_SetColorRGB(obj, v[0], v[1], v[2]);
            else if (n == "range") dxm_Direct3DRMLight_SetRange(obj, v[0]);
            else if (n == "umbra") dxm_Direct3DRMLight_SetUmbra(obj, v[0]);
            else if (n == "penumbra") dxm_Direct3DRMLight_SetPenumbra(obj, v[0]);
            else if (n == "ca") dxm_Direct3DRMLight_SetConstantAttenuation(obj, v[0]);
            else if (n == "la") dxm_Direct3DRMLight_SetLinearAttenuation(obj, v[0]);
            else if (n == "qa") dxm_Direct3DRMLight_SetQuadraticAttenuation(obj, v[0]);
        } else if (!strcmp(ip->kind, "Material")) {
            if (n == "power") dxm_Direct3DRMMaterial2_SetPower(obj, v[0]);
            else if (n == "spec") dxm_Direct3DRMMaterial2_SetSpecular(obj, v[0], v[1], v[2]);
            else if (n == "em") dxm_Direct3DRMMaterial2_SetEmissive(obj, v[0], v[1], v[2]);
        } else if (!strcmp(ip->kind, "Viewport")) {
            if (n == "front") dxm_Direct3DRMViewport2_SetFront(obj, v[0]);
            else if (n == "back") dxm_Direct3DRMViewport2_SetBack(obj, v[0]);
            else if (n == "field") dxm_Direct3DRMViewport2_SetField(obj, v[0]);
            else if (n == "plane") dxm_Direct3DRMViewport2_SetPlane(obj, v[0], v[1], v[2], v[3]);
        } else if (!strcmp(ip->kind, "Texture")) {
            if (n == "origin") dxm_Direct3DRMTexture3_SetDecalOrigin(obj, (vb_i32)v[0], (vb_i32)v[1]);
            else if (n == "size") dxm_Direct3DRMTexture3_SetDecalSize(obj, v[0], v[1]);
            else if (n == "tcolor") dxm_Direct3DRMTexture3_SetDecalTransparentColor(obj, (vb_i32)(vb_u32)v[0]);
        } else if (!strcmp(ip->kind, "Mesh")) {
            if (n == "translate") dxm_Direct3DRMMesh_Translate(obj, v[0], v[1], v[2]);
            else if (n.rfind("gcolor", 0) == 0) dxm_Direct3DRMMesh_SetGroupColorRGB(obj, atoi(n.c_str() + 6), v[0], v[1], v[2]);
        }
    }
}
DXM(Direct3DRMInterpolator, SetIndex)(dxif *self, float v) { RmInterp *ip = rm_interp(self); if (!ip) return D3DRMERR_BADOBJECT; ip->index = v; return DX_OK; }
DXM(Direct3DRMInterpolator, GetIndex)(dxif *self, float *v) { RmInterp *ip = rm_interp(self); if (!ip) return D3DRMERR_BADOBJECT; *v = ip->index; return DX_OK; }
DXM(Direct3DRMInterpolator, AttachObject)(dxif *self, dxif *o)
{
    RmInterp *ip = rm_interp(self);
    if (!ip || !rm_obj(o)) return D3DRMERR_BADOBJECT;
    dx_keep(rm_prim(o)); ip->attached.push_back(rm_prim(o));
    return DX_OK;
}
DXM(Direct3DRMInterpolator, DetachObject)(dxif *self, dxif *o)
{
    RmInterp *ip = rm_interp(self);
    if (!ip) return D3DRMERR_BADOBJECT;
    for (size_t i = 0; i < ip->attached.size(); i++)
        if (rm_same(ip->attached[i], o)) { dx_release(ip->attached[i]); ip->attached.erase(ip->attached.begin() + (long)i); return DX_OK; }
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRMInterpolator, GetAttachedObjects)(dxif *self, dxif **r)
{
    RmInterp *ip = rm_interp(self);
    *r = nullptr;
    if (!ip) return D3DRMERR_BADOBJECT;
    *r = rm_arr_new("Direct3DRMObjectArray", ip->attached);
    return DX_OK;
}
DXM(Direct3DRMInterpolator, Interpolate)(dxif *self, float val, dxif *obj, vb_i32 opts)
{
    RmInterp *ip = rm_interp(self);
    if (!ip) return D3DRMERR_BADOBJECT;
    if (obj) rm_iapply(ip, val, rm_prim(obj), opts);
    else { std::vector<dxif *> a = ip->attached; for (dxif *o : a) rm_iapply(ip, val, o, opts); }
    return DX_OK;
}
DXM(Direct3DRMFrameInterpolator, SetPosition)(dxif *self, dxif *ref, float x, float y, float z) { return rm_ikey(self, "pos", { x, y, z }, ref); }
DXM(Direct3DRMFrameInterpolator, SetOrientation)(dxif *self, dxif *ref, float dx, float dy, float dz, float ux, float uy, float uz) { return rm_ikey(self, "orient", { dx, dy, dz, ux, uy, uz }, ref); }
DXM(Direct3DRMFrameInterpolator, SetRotation)(dxif *self, dxif *ref, float x, float y, float z, float th) { return rm_ikey(self, "rot", { x, y, z, th }, ref); }
DXM(Direct3DRMFrameInterpolator, SetVelocity)(dxif *self, dxif *ref, float x, float y, float z, vb_i32 wr) { return rm_ikey(self, "vel", { x, y, z, (float)wr }, ref); }
DXM(Direct3DRMFrameInterpolator, SetQuaternion)(dxif *self, dxif *ref, DX_D3DRMQUATERNION *q) { return rm_ikey(self, "quat", { q->s, q->v.x, q->v.y, q->v.z }, ref); }
DXM(Direct3DRMFrameInterpolator, SetColorRGB)(dxif *self, float r, float g, float b) { return rm_ikey(self, "color", { r, g, b }); }
DXM(Direct3DRMFrameInterpolator, SetColor)(dxif *self, vb_i32 c) { return rm_ikey(self, "color", { ((vb_u32)c >> 16 & 255) / 255.0f, ((vb_u32)c >> 8 & 255) / 255.0f, ((vb_u32)c & 255) / 255.0f }); }
DXM(Direct3DRMFrameInterpolator, SetSceneBackgroundRGB)(dxif *self, float r, float g, float b) { return rm_ikey(self, "bg", { r, g, b }); }
DXM(Direct3DRMFrameInterpolator, SetSceneBackground)(dxif *self, vb_i32 c) { return rm_ikey(self, "bg", { ((vb_u32)c >> 16 & 255) / 255.0f, ((vb_u32)c >> 8 & 255) / 255.0f, ((vb_u32)c & 255) / 255.0f }); }
DXM(Direct3DRMFrameInterpolator, SetSceneFogColor)(dxif *self, vb_i32 c) { return rm_ikey(self, "fogcolor", { ((vb_u32)c >> 16 & 255) / 255.0f, ((vb_u32)c >> 8 & 255) / 255.0f, ((vb_u32)c & 255) / 255.0f }); }
DXM(Direct3DRMFrameInterpolator, SetSceneFogParams)(dxif *self, float s, float e, float d) { return rm_ikey(self, "fogparams", { s, e, d }); }
DXM(Direct3DRMLightInterpolator, SetColorRGB)(dxif *self, float r, float g, float b) { return rm_ikey(self, "color", { r, g, b }); }
DXM(Direct3DRMLightInterpolator, SetColor)(dxif *self, vb_i32 c) { return rm_ikey(self, "color", { ((vb_u32)c >> 16 & 255) / 255.0f, ((vb_u32)c >> 8 & 255) / 255.0f, ((vb_u32)c & 255) / 255.0f }); }
DXM(Direct3DRMLightInterpolator, SetRange)(dxif *self, float v) { return rm_ikey(self, "range", { v }); }
DXM(Direct3DRMLightInterpolator, SetUmbra)(dxif *self, float v) { return rm_ikey(self, "umbra", { v }); }
DXM(Direct3DRMLightInterpolator, SetPenumbra)(dxif *self, float v) { return rm_ikey(self, "penumbra", { v }); }
DXM(Direct3DRMLightInterpolator, SetConstantAttenuation)(dxif *self, float v) { return rm_ikey(self, "ca", { v }); }
DXM(Direct3DRMLightInterpolator, SetLinearAttenuation)(dxif *self, float v) { return rm_ikey(self, "la", { v }); }
DXM(Direct3DRMLightInterpolator, SetQuadraticAttenuation)(dxif *self, float v) { return rm_ikey(self, "qa", { v }); }
DXM(Direct3DRMMaterialInterpolator, SetPower)(dxif *self, float v) { return rm_ikey(self, "power", { v }); }
DXM(Direct3DRMMaterialInterpolator, SetSpecular)(dxif *self, float r, float g, float b) { return rm_ikey(self, "spec", { r, g, b }); }
DXM(Direct3DRMMaterialInterpolator, SetEmissive)(dxif *self, float r, float g, float b) { return rm_ikey(self, "em", { r, g, b }); }
DXM(Direct3DRMViewportInterpolator, SetFront)(dxif *self, float v) { return rm_ikey(self, "front", { v }); }
DXM(Direct3DRMViewportInterpolator, SetBack)(dxif *self, float v) { return rm_ikey(self, "back", { v }); }
DXM(Direct3DRMViewportInterpolator, SetField)(dxif *self, float v) { return rm_ikey(self, "field", { v }); }
DXM(Direct3DRMViewportInterpolator, SetPlane)(dxif *self, float l, float r, float b, float t) { return rm_ikey(self, "plane", { l, r, b, t }); }
DXM(Direct3DRMTextureInterpolator, SetDecalOrigin)(dxif *self, vb_i32 x, vb_i32 y) { return rm_ikey(self, "origin", { (float)x, (float)y }); }
DXM(Direct3DRMTextureInterpolator, SetDecalSize)(dxif *self, float w, float h) { return rm_ikey(self, "size", { w, h }); }
DXM(Direct3DRMTextureInterpolator, SetDecalTransparentColor)(dxif *self, vb_i32 c) { return rm_ikey(self, "tcolor", { (float)(vb_u32)c }); }
DXM(Direct3DRMMeshInterpolator, Translate)(dxif *self, float x, float y, float z) { return rm_ikey(self, "translate", { x, y, z }); }
DXM(Direct3DRMMeshInterpolator, SetGroupColorRGB)(dxif *self, vb_i32 id, float r, float g, float b) { return rm_ikey(self, ("gcolor" + std::to_string(id)).c_str(), { r, g, b }); }
DXM(Direct3DRMMeshInterpolator, SetGroupColor)(dxif *self, vb_i32 id, vb_i32 c) { return rm_ikey(self, ("gcolor" + std::to_string(id)).c_str(), { ((vb_u32)c >> 16 & 255) / 255.0f, ((vb_u32)c >> 8 & 255) / 255.0f, ((vb_u32)c & 255) / 255.0f }); }

/* ---------------------------------------------------------------- shadows, clipped visuals, progressive meshes, wraps */
struct RmShadow : RmObj {
    dxif *vis = nullptr, *light = nullptr; RV pt{ 0, 0, 0 }, nrm{ 0, 1, 0 }; vb_i32 opts = 0;
    const char *klass() const override { return "Shadow"; }
    ~RmShadow() override { dx_drop(&vis); dx_drop(&light); }
};
DXM(Direct3DRMShadow2, SetOptions)(dxif *self, vb_i32 f) { RmShadow *s = dx_impl<RmShadow>(self); if (!s) return D3DRMERR_BADOBJECT; s->opts = f; return DX_OK; }
struct RmClipPlane { vb_i32 id; dxif *ref; RV pt, nrm; };
struct RmClipped : RmObj {
    dxif *vis = nullptr; std::vector<RmClipPlane> planes; vb_i32 next = 1;
    const char *klass() const override { return "ClippedVisual"; }
    ~RmClipped() override { dx_drop(&vis); for (auto &p : planes) if (p.ref) dx_release(p.ref); }
};
#define RMC(self) RmClipped *c = dx_impl<RmClipped>(self); if (!c) return D3DRMERR_BADOBJECT
DXM(Direct3DRMClippedVisual, AddPlane)(dxif *self, dxif *ref, DX_D3DVECTOR *pt, DX_D3DVECTOR *n, vb_i32 *id)
{
    RMC(self);
    RmClipPlane p{ c->next++, ref ? rm_prim(ref) : nullptr, rv_of(*pt), rv_of(*n) };
    if (p.ref) dx_keep(p.ref);
    c->planes.push_back(p);
    *id = p.id;
    return DX_OK;
}
DXM(Direct3DRMClippedVisual, DeletePlane)(dxif *self, vb_i32 id)
{
    RMC(self);
    for (size_t i = 0; i < c->planes.size(); i++) if (c->planes[i].id == id) { if (c->planes[i].ref) dx_release(c->planes[i].ref); c->planes.erase(c->planes.begin() + (long)i); return DX_OK; }
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRMClippedVisual, GetPlaneIdsCount)(dxif *self, vb_i32 *n) { RMC(self); *n = (vb_i32)c->planes.size(); return DX_OK; }
DXM(Direct3DRMClippedVisual, GetPlaneIds)(dxif *self, vb_i32 count, vbvar *arr)
{
    RMC(self);
    vbarr *a = rm_varr(arr);
    for (vb_i32 i = 0; i < count && i < (vb_i32)c->planes.size(); i++) rm_aput(a, i, c->planes[(size_t)i].id);
    return DX_OK;
}
DXM(Direct3DRMClippedVisual, GetPlane)(dxif *self, vb_i32 id, dxif *ref, DX_D3DVECTOR *pt, DX_D3DVECTOR *n)
{
    (void)ref;
    RMC(self);
    for (auto &p : c->planes) if (p.id == id) { rv_out(p.pt, pt); rv_out(p.nrm, n); return DX_OK; }
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRMClippedVisual, SetPlane)(dxif *self, vb_i32 id, dxif *ref, DX_D3DVECTOR *pt, DX_D3DVECTOR *n)
{
    RMC(self);
    for (auto &p : c->planes)
        if (p.id == id) {
            if (p.ref) dx_release(p.ref);
            p.ref = ref ? rm_prim(ref) : nullptr;
            if (p.ref) dx_keep(p.ref);
            p.pt = rv_of(*pt); p.nrm = rv_of(*n);
            return DX_OK;
        }
    return D3DRMERR_NOTFOUND;
}
/* a progressive mesh: its builder at full detail (the .x of a ProgressiveMesh is read as its Mesh) */
struct RmPMesh : RmObj {
    dxif *mb = nullptr; float detail = 1, mindetail = 0; vb_i32 quality = 0x89;
    const char *klass() const override { return "ProgressiveMesh"; }
    ~RmPMesh() override { dx_drop(&mb); }
};
#define RMP(self) RmPMesh *pm = dx_impl<RmPMesh>(self); if (!pm) return D3DRMERR_BADOBJECT
static vb_i32 rm_pm_faces(RmPMesh *pm) { RmMB *b = rm_mb(pm->mb); return b ? (vb_i32)b->faces.size() : 0; }
static vb_i32 rm_pm_verts(RmPMesh *pm) { RmMB *b = rm_mb(pm->mb); return b ? (vb_i32)b->v.size() : 0; }
DXM(Direct3DRMProgressiveMesh, GetLoadStatus)(dxif *self, DX_D3DRMPMESHLOADSTATUS *s)
{
    RMP(self);
    memset(s, 0, sizeof *s);
    s->lSize = (vb_i32)sizeof *s;
    s->lVerticesLoaded = rm_pm_verts(pm); s->lFacesLoaded = rm_pm_faces(pm);
    s->lFlags = pm->mb ? (1 | 4 | 8 | 16) : 0;
    return DX_OK;
}
DXM(Direct3DRMProgressiveMesh, SetMinRenderDetail)(dxif *self, float v) { RMP(self); pm->mindetail = v; return DX_OK; }
DXM(Direct3DRMProgressiveMesh, Abort)(dxif *self) { RMP(self); return DX_OK; }
DXM(Direct3DRMProgressiveMesh, GetFaceDetail)(dxif *self, vb_i32 *n) { RMP(self); *n = rm_pm_faces(pm); return DX_OK; }
DXM(Direct3DRMProgressiveMesh, GetVertexDetail)(dxif *self, vb_i32 *n) { RMP(self); *n = rm_pm_verts(pm); return DX_OK; }
DXM(Direct3DRMProgressiveMesh, SetFaceDetail)(dxif *self, vb_i32 n) { (void)n; RMP(self); return DX_OK; }
DXM(Direct3DRMProgressiveMesh, SetVertexDetail)(dxif *self, vb_i32 n) { (void)n; RMP(self); return DX_OK; }
DXM(Direct3DRMProgressiveMesh, GetFaceDetailRange)(dxif *self, vb_i32 *a, vb_i32 *b) { RMP(self); *a = *b = rm_pm_faces(pm); return DX_OK; }
DXM(Direct3DRMProgressiveMesh, GetVertexDetailRange)(dxif *self, vb_i32 *a, vb_i32 *b) { RMP(self); *a = *b = rm_pm_verts(pm); return DX_OK; }
DXM(Direct3DRMProgressiveMesh, GetDetail)(dxif *self, float *d) { RMP(self); *d = pm->detail; return DX_OK; }
DXM(Direct3DRMProgressiveMesh, SetDetail)(dxif *self, float d) { RMP(self); pm->detail = d; return DX_OK; }
DXM(Direct3DRMProgressiveMesh, RegisterEvents)(dxif *self, vb_i32 h, vb_i32 f, vb_i32 r) { (void)h; (void)f; (void)r; RMP(self); return DX_OK; }
DXM(Direct3DRMProgressiveMesh, SetQuality)(dxif *self, vb_i32 q) { RMP(self); pm->quality = q; if (RmMB *b = rm_mb(pm->mb)) b->quality = q; return DX_OK; }
DXM(Direct3DRMProgressiveMesh, GetQuality)(dxif *self, vb_i32 *q) { RMP(self); *q = pm->quality; return DX_OK; }
DXM(Direct3DRMProgressiveMesh, GetBox)(dxif *self, DX_D3DRMBOX *b) { RMP(self); return pm->mb ? dxm_Direct3DRMMeshBuilder3_GetBox(pm->mb, b) : D3DRMERR_NOTFOUND; }
DXM(Direct3DRMProgressiveMesh, CreateMesh)(dxif *self, dxif **r) { RMP(self); *r = nullptr; return pm->mb ? dxm_Direct3DRMMeshBuilder3_CreateMesh(pm->mb, r) : D3DRMERR_NOTFOUND; }
DXM(Direct3DRMProgressiveMesh, Duplicate)(dxif *self, dxif **r)
{
    RMP(self);
    RmPMesh *n = new RmPMesh;
    n->mb = pm->mb ? rm_mb_copy(rm_mb(pm->mb)) : nullptr;
    n->detail = pm->detail; n->quality = pm->quality;
    *r = rm_new("Direct3DRMProgressiveMesh", n);
    return DX_OK;
}
struct RmWrap : RmObj {
    vb_i32 type = 0; dxif *frame = nullptr; RV o{ 0, 0, 0 }, d{ 0, 0, 1 }, u{ 0, 1, 0 }; float ou = 0, ov = 0, su = 1, sv = 1;
    const char *klass() const override { return "Wrap"; }
    ~RmWrap() override { dx_drop(&frame); }
};
/* the texture coordinates of the vertices of a builder from a wrap (D3DRM: flat, cylinder, sphere, chrome) */
static void rm_wrap_apply(RmWrap *w, RmMB *b, const RM4 &tomesh)
{
    RV z = rnorm(w->d), y = rnorm(w->u - z * rdot(w->u, z)), x = rcross(y, z);
    for (size_t i = 0; i < b->v.size(); i++) {
        RV p = rm_xf(tomesh, b->v[i]) - w->o;     /* (tomesh: the builder's coordinates to the wrap's frame) */
        float px = rdot(p, x), py = rdot(p, y), pz = rdot(p, z), u = 0, v = 0;
        switch (w->type) {
        case 1: {                                 /* cylinder */
            u = std::atan2(px, pz) / (2 * (float)M_PI); if (u < 0) u += 1;
            v = py;
            break;
        }
        case 2: case 3: {                         /* sphere, chrome */
            float r = std::sqrt(px * px + py * py + pz * pz);
            u = std::atan2(px, pz) / (2 * (float)M_PI); if (u < 0) u += 1;
            v = r > 0 ? std::acos(std::max(-1.0f, std::min(1.0f, py / r))) / (float)M_PI : 0;
            break;
        }
        default: u = px; v = py; break;           /* flat */
        }
        b->tu[i] = u * w->su - w->ou;
        b->tv[i] = (w->type == 0 || w->type == 1 ? -v : v) * w->sv - w->ov;
    }
}
DXM(Direct3DRMWrap, Apply)(dxif *self, dxif *vis)
{
    RmWrap *w = dx_impl<RmWrap>(self);
    RmMB *b = rm_mb(vis);
    if (!w) return D3DRMERR_BADOBJECT;
    if (!b) return D3DRMERR_BADTYPE;
    rm_wrap_apply(w, b, rm_id());
    return DX_OK;
}
DXM(Direct3DRMWrap, ApplyRelative)(dxif *self, dxif *f, dxif *vis)
{
    RmWrap *w = dx_impl<RmWrap>(self);
    RmMB *b = rm_mb(vis);
    if (!w) return D3DRMERR_BADOBJECT;
    if (!b) return D3DRMERR_BADTYPE;
    RM4 m = rm_mul(rm_refw(f), rm_inv(rm_refw(w->frame)));   /* the visual's frame to the wrap's frame */
    rm_wrap_apply(w, b, m);
    return DX_OK;
}

/* ---------------------------------------------------------------- copies (CloneObject) */
static dxif *rm_frame_copy(RmFrame *f, int depth)
{
    dxif *p = rm_frame_new(nullptr);
    RmFrame *n = rm_frame(p);
    if (!n) return p;
    n->m = f->m; n->raxis = f->raxis; n->rth = f->rth; n->vel = f->vel; n->color = f->color; n->matmode = f->matmode;
    n->bg = f->bg; n->name = f->name; n->sort = f->sort; n->zb = f->zb; n->trav = f->trav;
    rm_set(&n->mat, f->mat); rm_set(&n->tex, f->tex);
    for (dxif *v : f->vis) { dx_keep(v); n->vis.push_back(v); }
    for (dxif *l : f->lights) { dx_keep(l); n->lights.push_back(l); }
    if (depth < 64)
        for (dxif *k : f->kids) if (RmFrame *kf = rm_frame(k)) { dxif *c = rm_frame_copy(kf, depth + 1); rm_attach(n, c); dx_release(c); }
    return p;
}
static DXHR rm_clone(dxif *self, dxif **r)
{
    *r = nullptr;
    RmObj *o = rm_obj(self);
    if (!o) return D3DRMERR_BADOBJECT;
    if (RmMB *b = dynamic_cast<RmMB *>(o)) *r = rm_mb_copy(b);
    else if (RmFrame *f = dynamic_cast<RmFrame *>(o)) *r = rm_frame_copy(f, 0);
    else if (RmMat *m = dynamic_cast<RmMat *>(o)) {
        RmMat *n = new RmMat;
        n->power = m->power; n->sr = m->sr; n->sg = m->sg; n->sb = m->sb; n->er = m->er; n->eg = m->eg; n->eb = m->eb;
        n->ar = m->ar; n->ag = m->ag; n->ab = m->ab; n->name = m->name;
        *r = rm_new("Direct3DRMMaterial2", n);
    } else if (RmLight *l = dynamic_cast<RmLight *>(o)) {
        *r = rm_light_new(l->type, l->r, l->g, l->b);
        if (RmLight *n = rm_light(*r)) { n->range = l->range; n->umbra = l->umbra; n->penumbra = l->penumbra; n->ca = l->ca; n->la = l->la; n->qa = l->qa; n->name = l->name; }
    } else if (RmTex *t = dynamic_cast<RmTex *>(o)) {
        RmTex *n = new RmTex;
        n->w = t->w; n->h = t->h; n->px = t->px; n->ox = t->ox; n->oy = t->oy; n->dw = t->dw; n->dh = t->dh; n->dscale = t->dscale;
        n->dtrans = t->dtrans; n->tcolor = t->tcolor; n->file = t->file; n->name = t->name;
        *r = rm_new("Direct3DRMTexture3", n);
    } else if (RmMesh *m = dynamic_cast<RmMesh *>(o)) {
        RmMesh *n = new RmMesh;
        n->g = m->g;
        for (RmGroup &g : n->g) { dx_keep(g.mat); dx_keep(g.tex); }
        *r = rm_new("Direct3DRMMesh", n);
    } else return DXE_NOTIMPL;
    return *r ? DX_OK : DXE_OUTOFMEMORY;
}

/* ---------------------------------------------------------------- Direct3DRM3 */
struct RmRM : DxImpl { vb_i32 opts = 1; };
DXM(IDirectX7, Direct3DRMCreate)(dxif *self, dxif **ret)
{
    (void)self;
    *ret = dx_new("Direct3DRM3", new RmRM);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(IDirectX7, DirectDraw4Create)(dxif *self, vb_wchar *guid, dxif **ret) { return dxm_IDirectX7_DirectDrawCreate(self, guid, ret); }
/* the device a guid names: "" and Ramp: the mono color model of the VM's oracle (Windows 7 gives the Ramp device
   for ""), the rest RGB; all of them draw as the RGB device */
static vb_i32 rm_model_of(const QString &g)
{
    if (g.isEmpty() || !g.compare("IID_IDirect3DRampDevice", Qt::CaseInsensitive)) return 1;
    return 2;
}
static void rm_dev_init(RmDev *d)
{
    if (!d->surf) d->buf.assign((size_t)d->w * d->h, 0);
    if (!d->noz) d->z.assign((size_t)d->w * d->h, 1.0f);
    rm_devs.push_back(d);
}
DXM(Direct3DRM3, CreateDeviceFromClipper)(dxif *self, dxif *clip, vb_wchar *guid, vb_i32 w, vb_i32 h, dxif **ret)
{
    (void)self;
    *ret = nullptr;
    DxClip *c = dx_impl<DxClip>(clip);
    if (!c) return D3DRMERR_BADOBJECT;
    if (!c->hwnd) return D3DRMERR_BADVALUE;
    if (w <= 0 || h <= 0) {
        QPoint org; Gfx *g = dx_gfx_of_hwnd(c->hwnd, &org);
        if (!g) return D3DRMERR_BADVALUE;
        w = g->pw; h = g->ph;
    }
    RmDev *d = new RmDev;
    d->w = w; d->h = h; d->model = rm_model_of(dx_str(guid));
    d->clip = clip; dx_keep(clip);
    rm_dev_init(d);
    *ret = rm_new("Direct3DRMDevice3", d);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3DRM3, CreateDeviceFromSurface)(dxif *self, vb_wchar *g, dxif *dd, dxif *dds, vb_i32 flags, dxif **ret)
{
    (void)self;
    *ret = nullptr;
    DxSurf *s = dx_impl<DxSurf>(dds);
    if (!s || !dx_impl<DxDraw>(dd)) return D3DRMERR_BADOBJECT;
    QString gs = dx_str(g);
    if (!gs.compare("IID_IDirect3DRampDevice", Qt::CaseInsensitive) && s->pf.bpp > 8) return DXE_INVALIDARG;   /* (VM: 5) */
    RmDev *d = new RmDev;
    d->w = s->w; d->h = s->h; d->model = rm_model_of(gs); d->noz = (flags & 1) != 0;
    d->surf = rm_prim(dds); dx_keep(d->surf);
    d->dd = rm_prim(dd); dx_keep(d->dd);
    rm_dev_init(d);
    *ret = rm_new("Direct3DRMDevice3", d);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3DRM3, CreateViewport)(dxif *self, dxif *dev, dxif *fr, vb_i32 x, vb_i32 y, vb_i32 w, vb_i32 h, dxif **ret)
{
    (void)self;
    *ret = nullptr;
    RmDev *d = rm_dev(dev);
    if (!d || !rm_frame(fr)) return D3DRMERR_BADOBJECT;
    if (w <= 0 || h <= 0 || x < 0 || y < 0 || x + w > d->w || y + h > d->h) return D3DRMERR_BADVALUE;
    RmVp *v = new RmVp;
    v->dev = d; v->x = x; v->y = y; v->w = w; v->h = h;
    v->cam = rm_prim(fr); dx_keep(v->cam);
    dxif *p = rm_new("Direct3DRMViewport2", v);
    if (!p) return DXE_OUTOFMEMORY;
    d->vps.push_back(p); dx_keep(p);
    *ret = p;
    return DX_OK;
}
DXM(Direct3DRM3, CreateFrame)(dxif *self, dxif *parent, dxif **ret) { (void)self; *ret = rm_frame_new(parent); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(Direct3DRM3, CreateLightRGB)(dxif *self, vb_i32 t, float r, float g, float b, dxif **ret) { (void)self; *ret = rm_light_new(t, r, g, b); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(Direct3DRM3, CreateLight)(dxif *self, vb_i32 t, vb_i32 c, dxif **ret)
{
    (void)self;
    *ret = rm_light_new(t, ((vb_u32)c >> 16 & 255) / 255.0f, ((vb_u32)c >> 8 & 255) / 255.0f, ((vb_u32)c & 255) / 255.0f);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3DRM3, CreateMeshBuilder)(dxif *self, dxif **ret) { (void)self; *ret = rm_mb_new(); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(Direct3DRM3, CreateMesh)(dxif *self, dxif **ret) { (void)self; *ret = rm_new("Direct3DRMMesh", new RmMesh); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(Direct3DRM3, CreateFace)(dxif *self, dxif **ret) { (void)self; *ret = rm_face_new(nullptr); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(Direct3DRM3, CreateMaterial)(dxif *self, float power, dxif **ret)
{
    (void)self;
    RmMat *m = new RmMat;
    m->power = power; m->sr = m->sg = m->sb = 1;
    *ret = rm_new("Direct3DRMMaterial2", m);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3DRM3, CreateAnimation)(dxif *self, dxif **ret) { (void)self; *ret = rm_new("Direct3DRMAnimation2", new RmAnim); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(Direct3DRM3, CreateAnimationSet)(dxif *self, dxif **ret) { (void)self; *ret = rm_new("Direct3DRMAnimationSet2", new RmAnimSet); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(Direct3DRM3, CreateProgressiveMesh)(dxif *self, dxif **ret) { (void)self; *ret = rm_new("Direct3DRMProgressiveMesh", new RmPMesh); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(Direct3DRM3, CreateClippedVisual)(dxif *self, dxif *vis, dxif **ret)
{
    (void)self;
    if (!rm_obj(vis)) return D3DRMERR_BADOBJECT;
    RmClipped *c = new RmClipped;
    c->vis = rm_prim(vis); dx_keep(c->vis);
    *ret = rm_new("Direct3DRMClippedVisual", c);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3DRM3, CreateShadow)(dxif *self, dxif *vis, dxif *light, float px, float py, float pz, float nx, float ny, float nz, dxif **ret)
{
    (void)self;
    if (!rm_obj(vis) || !rm_light(light)) return D3DRMERR_BADOBJECT;
    RmShadow *s = new RmShadow;
    s->vis = rm_prim(vis); dx_keep(s->vis);
    s->light = rm_prim(light); dx_keep(s->light);
    s->pt = rv(px, py, pz); s->nrm = rnorm(rv(nx, ny, nz));
    *ret = rm_new("Direct3DRMShadow2", s);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3DRM3, CreateWrap)(dxif *self, vb_i32 t, dxif *f, float ox, float oy, float oz, float dx, float dy, float dz, float ux, float uy, float uz,
                             float ou, float ov, float su, float sv, dxif **ret)
{
    (void)self;
    RmWrap *w = new RmWrap;
    w->type = t; w->frame = f ? rm_prim(f) : nullptr; dx_keep(w->frame);
    w->o = rv(ox, oy, oz); w->d = rv(dx, dy, dz); w->u = rv(ux, uy, uz); w->ou = ou; w->ov = ov; w->su = su; w->sv = sv;
    *ret = rm_new("Direct3DRMWrap", w);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
static dxif *rm_interp_new(const char *iface, const char *kind) { return rm_new(iface, new RmInterp(kind)); }
DXM(Direct3DRM3, CreateInterpolatorFrame)(dxif *self, dxif **r) { (void)self; *r = rm_interp_new("Direct3DRMFrameInterpolator", "Frame"); return DX_OK; }
DXM(Direct3DRM3, CreateInterpolatorLight)(dxif *self, dxif **r) { (void)self; *r = rm_interp_new("Direct3DRMLightInterpolator", "Light"); return DX_OK; }
DXM(Direct3DRM3, CreateInterpolatorMaterial)(dxif *self, dxif **r) { (void)self; *r = rm_interp_new("Direct3DRMMaterialInterpolator", "Material"); return DX_OK; }
DXM(Direct3DRM3, CreateInterpolatorViewport)(dxif *self, dxif **r) { (void)self; *r = rm_interp_new("Direct3DRMViewportInterpolator", "Viewport"); return DX_OK; }
DXM(Direct3DRM3, CreateInterpolatorTexture)(dxif *self, dxif **r) { (void)self; *r = rm_interp_new("Direct3DRMTextureInterpolator", "Texture"); return DX_OK; }
DXM(Direct3DRM3, CreateInterpolatorMesh)(dxif *self, dxif **r) { (void)self; *r = rm_interp_new("Direct3DRMMeshInterpolator", "Mesh"); return DX_OK; }
DXM(Direct3DRM3, LoadTexture)(dxif *self, vb_wchar *name, dxif **ret)
{
    (void)self;
    DXHR hr;
    *ret = rm_tex_load(dx_str(name), &hr);
    return DX_OK;                                /* (VB6 with dx7vb: a file that is not there gives no error) */
}
DXM(Direct3DRM3, CreateTextureFromSurface)(dxif *self, dxif *dds, dxif **ret)
{
    (void)self;
    *ret = nullptr;
    if (!dx_impl<DxSurf>(dds)) return D3DRMERR_BADOBJECT;
    RmTex *t = new RmTex;
    t->surf = rm_prim(dds); dx_keep(t->surf);
    rm_tex_from_surface(t);
    *ret = rm_new("Direct3DRMTexture3", t);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3DRM3, SetDefaultTextureColors)(dxif *self, vb_i32 n) { (void)self; rm_deftexcolors = n; return DX_OK; }
DXM(Direct3DRM3, SetDefaultTextureShades)(dxif *self, vb_i32 n) { (void)self; rm_deftexshades = n; return DX_OK; }
DXM(Direct3DRM3, GetSearchPath)(dxif *self, vb_wchar **r) { (void)self; *r = dx_bstr(rm_search.join(';')); return DX_OK; }
DXM(Direct3DRM3, SetSearchPath)(dxif *self, vb_wchar *p) { (void)self; rm_search = dx_str(p).split(';', Qt::SkipEmptyParts); return DX_OK; }
DXM(Direct3DRM3, AddSearchPath)(dxif *self, vb_wchar *p) { (void)self; rm_search << dx_str(p).split(';', Qt::SkipEmptyParts); return DX_OK; }
DXM(Direct3DRM3, GetOptions)(dxif *self, vb_i32 *o) { RmRM *r = dx_impl<RmRM>(self); *o = r ? r->opts : 1; return DX_OK; }
DXM(Direct3DRM3, SetOptions)(dxif *self, vb_i32 o) { RmRM *r = dx_impl<RmRM>(self); if (r) r->opts = o; return DX_OK; }
DXM(Direct3DRM3, GetDevices)(dxif *self, dxif **r)
{
    (void)self;
    std::vector<dxif *> l;
    for (RmDev *d : rm_devs) l.push_back(d->me);
    *r = rm_arr_new("Direct3DRMDeviceArray", l);
    return DX_OK;
}
DXM(Direct3DRM3, GetNamedObject)(dxif *self, vb_wchar *name, dxif **r)
{
    (void)self;
    *r = nullptr;
    QString n = dx_str(name);
    for (RmObj *o : rm_objs) if (o->me && !o->name.isEmpty() && o->name == n) return rm_out(o->me, r);
    return D3DRMERR_NOTFOUND;
}
DXM(Direct3DRM3, EnumerateObjects)(dxif *self, dxif *fn, dxif *arg)
{
    (void)self;
    if (!fn) return D3DRMERR_BADOBJECT;
    std::vector<dxif *> l;
    for (RmObj *o : rm_objs) if (o->me) { l.push_back(o->me); dx_keep(o->me); }
    for (dxif *p : l) {
        vb_i32 mk = vb_mark();
        vbvar a[2] = { rm_vobj(p), arg && arg->owner ? vb_v_obj(arg->owner) : vb_v_obj(nullptr) };
        rm_call(fn->owner, "Direct3DRMEnumerateObjectsCallback", "callbackrmenumerateobjects", 2, a);
        vb_release(mk);
        dx_release(p);
    }
    return DX_OK;
}
