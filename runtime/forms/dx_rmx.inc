/* dx_rmx.inc - the DirectX .x files of Direct3DRM (Phase 19; part of dx.inc): text and binary (xof 0302/0303,
 * floats of 32 or 64 bits) into mesh builders, frames and animation sets (LoadFromFile), mesh builders and frames
 * into text .x files (Save). The data of an object is read as the list of its values in order (the standard
 * templates: Mesh, MeshNormals, MeshTextureCoords, MeshMaterialList, Material, TextureFilename, MeshVertexColors,
 * Frame, FrameTransformMatrix, AnimationSet, Animation, AnimationKey, AnimationOptions), its objects and references.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#include <QTextStream>

struct XObj {
    QString type, name;
    std::vector<double> num;                     /* the numbers of the data, in order */
    QStringList str;                             /* the strings */
    std::vector<XObj> kids;
    QStringList refs;                            /* { name } */
    std::vector<std::pair<char, int>> order;     /* the objects and references in the order of the file */
};
struct XFile { std::vector<XObj> top; QString dir; bool ok = false; };

/* ---------------------------------------------------------------- text */
struct XText {
    const QByteArray &b; int i = 0;
    explicit XText(const QByteArray &d) : b(d) {}
    void ws()
    {
        while (i < b.size()) {
            char c = b[i];
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',' || c == ';') { i++; continue; }
            if (c == '#' || (c == '/' && i + 1 < b.size() && b[i + 1] == '/')) { while (i < b.size() && b[i] != '\n') i++; continue; }
            break;
        }
    }
    /* the next token: { } < guid > "string" a number or a name */
    QByteArray tok(char *kind)
    {
        ws();
        if (i >= b.size()) { *kind = 0; return QByteArray(); }
        char c = b[i];
        if (c == '{' || c == '}' || c == '[' || c == ']') { i++; *kind = c; return QByteArray(1, c); }
        if (c == '<') { int j = b.indexOf('>', i); if (j < 0) j = b.size() - 1; QByteArray g = b.mid(i + 1, j - i - 1); i = j + 1; *kind = '<'; return g; }
        if (c == '"') { int j = b.indexOf('"', i + 1); if (j < 0) j = b.size(); QByteArray s = b.mid(i + 1, j - i - 1); i = j + 1; *kind = '"'; return s; }
        int j = i;
        if (c == '-' || c == '+' || c == '.' || (c >= '0' && c <= '9')) {
            while (j < b.size() && (strchr("0123456789+-.eE", b[j]))) j++;
            QByteArray s = b.mid(i, j - i); i = j; *kind = '0'; return s;
        }
        while (j < b.size() && (isalnum((unsigned char)b[j]) || b[j] == '_' || b[j] == '-' || b[j] == '.')) j++;
        if (j == i) { i++; *kind = '?'; return QByteArray(1, c); }
        QByteArray s = b.mid(i, j - i); i = j; *kind = 'a'; return s;
    }
    char peek() { ws(); return i < b.size() ? b[i] : 0; }
};
static void xt_body(XText &t, XObj *o, int depth);
static void xt_object(XText &t, const QByteArray &type, XObj *o, int depth)
{
    o->type = QString::fromLatin1(type);
    if (t.peek() != '{') { char k; o->name = QString::fromLatin1(t.tok(&k)); }
    char k;
    if (t.tok(&k) != "{") return;
    xt_body(t, o, depth);
}
static void xt_skip(XText &t)
{
    int d = 1; char k;
    while (d > 0) { QByteArray s = t.tok(&k); if (!k) return; if (k == '{') d++; else if (k == '}') d--; }
}
static void xt_body(XText &t, XObj *o, int depth)
{
    char k;
    while (true) {
        QByteArray s = t.tok(&k);
        if (!k || k == '}') return;
        if (k == '<') continue;                  /* (the GUID of the object) */
        if (k == '0') { o->num.push_back(s.toDouble()); continue; }
        if (k == '"') { o->str << QString::fromLatin1(s); continue; }
        if (k == '{') {                          /* a reference: { name } (a GUID may follow) */
            QByteArray n = t.tok(&k);
            if (k == 'a') { o->order.push_back({ 'r', (int)o->refs.size() }); o->refs << QString::fromLatin1(n); }
            while (k && k != '}') t.tok(&k);
            continue;
        }
        if (k == 'a') {
            if (s == "template") { t.tok(&k); if (t.tok(&k) == "{") xt_skip(t); continue; }
            XObj c;
            if (depth < 64) { xt_object(t, s, &c, depth + 1); o->order.push_back({ 'k', (int)o->kids.size() }); o->kids.push_back(std::move(c)); }
            else { if (t.peek() != '{') t.tok(&k); t.tok(&k); xt_skip(t); }
        }
    }
}

/* ---------------------------------------------------------------- binary */
struct XBin {
    const QByteArray &b; int i = 16; int fsz = 4;
    explicit XBin(const QByteArray &d, int f) : b(d), fsz(f) {}
    bool more() const { return i + 2 <= b.size(); }
    vb_u16 w() { vb_u16 v = 0; if (i + 2 <= b.size()) memcpy(&v, b.constData() + i, 2); i += 2; return v; }
    vb_u32 d() { vb_u32 v = 0; if (i + 4 <= b.size()) memcpy(&v, b.constData() + i, 4); i += 4; return v; }
    /* a token and what it carries: a name, a string, numbers */
    vb_u16 tok(QByteArray *name, std::vector<double> *nums)
    {
        vb_u16 t = w();
        switch (t) {
        case 1: { vb_u32 n = d(); if (name) *name = b.mid(i, (int)n); i += (int)n; break; }
        case 2: { vb_u32 n = d(); if (name) *name = b.mid(i, (int)n); i += (int)n; w(); break; }   /* (its ; or ,) */
        case 3: { vb_u32 v = d(); if (nums) nums->push_back((double)(vb_i32)v); break; }
        case 5: i += 16; break;
        case 6: { vb_u32 n = d(); for (vb_u32 k = 0; k < n && i + 4 <= b.size(); k++) { vb_u32 v = d(); if (nums) nums->push_back((double)v); } break; }
        case 7: {
            vb_u32 n = d();
            for (vb_u32 k = 0; k < n && i + fsz <= b.size(); k++) {
                double v;
                if (fsz == 8) { memcpy(&v, b.constData() + i, 8); }
                else { float f; memcpy(&f, b.constData() + i, 4); v = f; }
                i += fsz;
                if (nums) nums->push_back(v);
            }
            break;
        }
        default: break;
        }
        return t;
    }
};
static void xb_skip(XBin &x)
{
    int dpt = 1;
    while (dpt > 0 && x.more()) { vb_u16 t = x.tok(nullptr, nullptr); if (t == 0x0a) dpt++; else if (t == 0x0b) dpt--; }
}
static void xb_body(XBin &x, XObj *o, int depth)
{
    while (x.more()) {
        QByteArray s;
        int at = x.i;
        vb_u16 t = x.tok(&s, &o->num);
        if (t == 0x0b) return;
        if (t == 2) { o->str << QString::fromLatin1(s); continue; }
        if (t == 0x0a) {                          /* a reference */
            QByteArray n;
            vb_u16 u = x.tok(&n, nullptr);
            if (u == 1) { o->order.push_back({ 'r', (int)o->refs.size() }); o->refs << QString::fromLatin1(n); }
            while (x.more() && u != 0x0b) u = x.tok(nullptr, nullptr);
            continue;
        }
        if (t == 0x1f) { x.tok(nullptr, nullptr); while (x.more() && x.tok(nullptr, nullptr) != 0x0a) {} xb_skip(x); continue; }
        if (t == 1) {                             /* an object: its type, a name, a GUID, { */
            XObj c;
            c.type = QString::fromLatin1(s);
            while (x.more()) {
                QByteArray n;
                vb_u16 u = x.tok(&n, nullptr);
                if (u == 1) c.name = QString::fromLatin1(n);
                else if (u == 0x0a) break;
                else if (u == 5) continue;
                else { x.i = at; x.tok(nullptr, nullptr); break; }
            }
            if (depth < 64) xb_body(x, &c, depth + 1); else xb_skip(x);
            o->order.push_back({ 'k', (int)o->kids.size() });
            o->kids.push_back(std::move(c));
        }
    }
}
static XFile x_read(const QString &path)
{
    XFile f;
    QFile q(path);
    if (!q.open(QIODevice::ReadOnly)) return f;
    QByteArray b = q.readAll();
    f.dir = QFileInfo(path).absolutePath();
    if (b.size() < 16 || !b.startsWith("xof ")) return f;
    QByteArray fmt = b.mid(8, 4), fs = b.mid(12, 4);
    XObj root;
    if (fmt == "txt ") { XText t(b); t.i = 16; xt_body(t, &root, 0); }
    else if (fmt == "bin ") { XBin x(b, fs == "0064" ? 8 : 4); xb_body(x, &root, 0); }
    else return f;                               /* (tzip, bzip: compressed, not read) */
    f.top = std::move(root.kids);
    f.ok = true;
    return f;
}

/* ---------------------------------------------------------------- into the objects of Direct3DRM */
struct XLoad {
    XFile *xf; dxif *texcb = nullptr; dxif *texarg = nullptr;
    std::map<QString, dxif *> mats, texs;        /* materials and textures by name (references) */
    std::map<QString, const XObj *> named;       /* the objects of the file by name (references of the data) */
    ~XLoad()                                    /* (a texture whose file is not there: none, kept as nullptr) */
    {
        for (auto &m : mats) if (m.second) dx_release(m.second);
        for (auto &t : texs) if (t.second) dx_release(t.second);
    }
};
static void x_index(XLoad &L, const std::vector<XObj> &l)
{
    for (const XObj &o : l) { if (!o.name.isEmpty()) L.named[o.name] = &o; x_index(L, o.kids); }
}
static dxif *x_texture(XLoad &L, const QString &file)
{
    auto it = L.texs.find(file);
    if (it != L.texs.end()) return it->second;
    dxif *t = nullptr;
    if (L.texcb && L.texcb->owner) {             /* the program's LoadTextureCallback */
        vb_i32 mk = vb_mark();
        vbvar a[2] = { vb_v_s(vb_sfromutf8(file.toUtf8().constData())), L.texarg && L.texarg->owner ? vb_v_obj(L.texarg->owner) : vb_v_obj(nullptr) };
        vbvar r = vb_v_empty();
        rm_call(L.texcb->owner, "Direct3DRMLoadTextureCallback3", "callbackrmloadtexture", 2, a, &r);
        if (r.vt == VT_DISPATCH && r.u.o) { dxif *p = dx_if(vb_oid(r.u.o)); if (rm_tex(p)) { t = p; dx_keep(t); } }
        vb_release(mk);
    }
    if (!t) {
        QString p = rm_find(file, L.xf->dir);
        QImage img;
        if (!p.isEmpty()) img.load(p);
        if (!img.isNull()) { RmTex *x = new RmTex; rm_tex_image(x, img); x->file = p; x->name = file; t = rm_new("Direct3DRMTexture3", x); }
    }
    L.texs[file] = t;
    return t;
}
/* a Material object: its color, a material (power, specular, emissive), a texture */
struct XMat { vb_u32 color = 0xFFFFFFFF; dxif *mat = nullptr, *tex = nullptr; };
static XMat x_material(XLoad &L, const XObj &o)
{
    XMat m;
    const std::vector<double> &n = o.num;
    auto at = [&](size_t i) { return i < n.size() ? (float)n[i] : 0.0f; };
    m.color = rm_rgba(at(0), at(1), at(2), at(3));
    if (!o.name.isEmpty() && L.mats.count(o.name)) m.mat = L.mats[o.name];
    else {
        RmMat *x = new RmMat;
        x->power = at(4); x->sr = at(5); x->sg = at(6); x->sb = at(7); x->er = at(8); x->eg = at(9); x->eb = at(10);
        /* (VB6 with d3drm: a material of a file has no name) */
        m.mat = rm_new("Direct3DRMMaterial2", x);
        L.mats[o.name.isEmpty() ? QString("#%1").arg(L.mats.size()) : o.name] = m.mat;
    }
    for (const XObj &k : o.kids)
        if (!k.type.compare("TextureFilename", Qt::CaseInsensitive) && !k.str.isEmpty()) m.tex = x_texture(L, k.str[0]);
    return m;
}
/* a Mesh object into a builder (with a transformation) */
static void x_mesh(XLoad &L, const XObj &o, RmMB *b, const RM4 *xf)
{
    const std::vector<double> &n = o.num;
    size_t k = 0;
    auto nx = [&]() { return k < n.size() ? n[k++] : 0.0; };
    int nv = (int)nx();
    int v0 = (int)b->v.size(), n0 = (int)b->n.size();
    for (int i = 0; i < nv; i++) { float x = (float)nx(), y = (float)nx(), z = (float)nx(); RV p = rv(x, y, z); b->addv(xf ? rm_xf(*xf, p) : p); }
    int nf = (int)nx();
    std::vector<dxif *> faces;
    for (int i = 0; i < nf; i++) {
        int c = (int)nx();
        dxif *fp = rm_face_new(b);
        RmFace *f = rm_face(fp);
        for (int j = 0; j < c; j++) { int x = (int)nx(); f->vi.push_back(v0 + (x >= 0 && x < nv ? x : 0)); f->ni.push_back(-1); }
        faces.push_back(fp);
        dx_release(fp);
    }
    for (const XObj &c : o.kids) {
        const std::vector<double> &m = c.num;
        size_t q = 0;
        auto mx = [&]() { return q < m.size() ? m[q++] : 0.0; };
        if (!c.type.compare("MeshNormals", Qt::CaseInsensitive)) {
            int nn = (int)mx();
            for (int i = 0; i < nn; i++) { float x = (float)mx(), y = (float)mx(), z = (float)mx(); RV p = rv(x, y, z); b->addn(xf ? rnorm(rm_xfv(*xf, p)) : p); }
            int nfn = (int)mx();
            for (int i = 0; i < nfn && i < (int)faces.size(); i++) {
                int cnt = (int)mx();
                RmFace *f = rm_face(faces[(size_t)i]);
                for (int j = 0; j < cnt; j++) { int x = (int)mx(); if (f && j < (int)f->ni.size()) f->ni[(size_t)j] = n0 + (x >= 0 && x < nn ? x : 0); }
            }
        } else if (!c.type.compare("MeshTextureCoords", Qt::CaseInsensitive)) {
            int nt = (int)mx();
            for (int i = 0; i < nt && v0 + i < (int)b->v.size(); i++) { b->tu[(size_t)(v0 + i)] = (float)mx(); b->tv[(size_t)(v0 + i)] = (float)mx(); }
        } else if (!c.type.compare("MeshVertexColors", Qt::CaseInsensitive)) {
            int nc = (int)mx();
            for (int i = 0; i < nc; i++) {
                int idx = (int)mx(); float r = (float)mx(), g = (float)mx(), bb = (float)mx(), a = (float)mx();
                if (idx >= 0 && v0 + idx < (int)b->v.size()) b->vc[(size_t)(v0 + idx)] = rm_rgba(r, g, bb, a);
            }
            b->csrc = 1;
        } else if (!c.type.compare("MeshFaceWraps", Qt::CaseInsensitive)) {
            int nw = (int)mx();
            for (int i = 0; i < nw && i < (int)faces.size(); i++) { RmFace *f = rm_face(faces[(size_t)i]); vb_i32 u = (vb_i32)mx(), v = (vb_i32)mx(); if (f) { f->wu = u; f->wv = v; } }
        } else if (!c.type.compare("MeshMaterialList", Qt::CaseInsensitive)) {
            int nm = (int)mx(), nfi = (int)mx();
            std::vector<int> fi;
            for (int i = 0; i < nfi; i++) fi.push_back((int)mx());
            std::vector<XMat> mats;
            for (auto &od : c.order) {           /* (the materials in the order of the file: objects, references) */
                if (od.first == 'k') { const XObj &mo = c.kids[(size_t)od.second]; if (!mo.type.compare("Material", Qt::CaseInsensitive)) mats.push_back(x_material(L, mo)); }
                else { auto it = L.named.find(c.refs[od.second]); if (it != L.named.end()) mats.push_back(x_material(L, *it->second)); }
            }
            (void)nm;
            for (int i = 0; i < (int)faces.size(); i++) {
                int mi = i < (int)fi.size() ? fi[(size_t)i] : (fi.empty() ? 0 : fi.back());
                if (mi < 0 || mi >= (int)mats.size()) continue;
                RmFace *f = rm_face(faces[(size_t)i]);
                if (!f) continue;
                f->color = mats[(size_t)mi].color;
                rm_set(&f->mat, mats[(size_t)mi].mat);
                rm_set(&f->tex, mats[(size_t)mi].tex);
            }
        }
    }
    if (!o.name.isEmpty() && b->name.isEmpty()) b->name = o.name;
}
static RM4 x_matrix(const XObj &o)
{
    for (const XObj &c : o.kids)
        if (!c.type.compare("FrameTransformMatrix", Qt::CaseInsensitive) && c.num.size() >= 16) {
            RM4 m;
            for (int i = 0; i < 16; i++) (&m.m[0][0])[i] = (float)c.num[(size_t)i];
            return m;
        }
    return rm_id();
}
/* a Frame of the file into a frame (its name, transformation, meshes as builders, frames) */
static void x_frame(XLoad &L, const XObj &o, RmFrame *f, int depth)
{
    f->name = o.name;
    f->m = x_matrix(o);
    for (const XObj &c : o.kids) {
        if (!c.type.compare("Mesh", Qt::CaseInsensitive)) {
            dxif *mp = rm_mb_new();
            if (RmMB *b = rm_mb(mp)) x_mesh(L, c, b, nullptr);
            dxm_Direct3DRMFrame3_AddVisual(f->me, mp);
            dx_release(mp);
        } else if (!c.type.compare("Frame", Qt::CaseInsensitive) && depth < 64) {
            dxif *kp = rm_frame_new(f->me);
            if (RmFrame *k = rm_frame(kp)) x_frame(L, c, k, depth + 1);
            dx_release(kp);
        }
    }
    for (const QString &r : o.refs) {
        auto it = L.named.find(r);
        if (it == L.named.end() || it->second->type.compare("Mesh", Qt::CaseInsensitive)) continue;
        dxif *mp = rm_mb_new();
        if (RmMB *b = rm_mb(mp)) x_mesh(L, *it->second, b, nullptr);
        dxm_Direct3DRMFrame3_AddVisual(f->me, mp);
        dx_release(mp);
    }
}
static RmFrame *x_find_frame(RmFrame *f, const QString &name, int depth)
{
    if (!f || depth > 64) return nullptr;
    if (!f->name.compare(name, Qt::CaseInsensitive)) return f;
    for (dxif *k : f->kids) if (RmFrame *r = x_find_frame(rm_frame(k), name, depth + 1)) return r;
    return nullptr;
}
/* an AnimationSet of the file into animations of the frames of parent */
static void x_animset(XLoad &L, const XObj &o, RmAnimSet *s, RmFrame *parent)
{
    (void)L;
    for (const XObj &a : o.kids) {
        if (a.type.compare("Animation", Qt::CaseInsensitive)) continue;
        RmAnim *an = new RmAnim;
        dxif *ap = rm_new("Direct3DRMAnimation2", an);
        an->name = a.name;
        an->opts = 32;
        bool closed = true, linear = false;
        QString fname = a.refs.isEmpty() ? QString() : a.refs[0];
        for (const XObj &k : a.kids) {
            if (!k.type.compare("Frame", Qt::CaseInsensitive) && fname.isEmpty()) fname = k.name;
            /* openclosed 0: closed, 1: open; positionquality 0: spline, 1: linear */
            if (!k.type.compare("AnimationOptions", Qt::CaseInsensitive) && k.num.size() >= 2) { closed = k.num[0] == 0; linear = k.num[1] != 0; }
            if (k.type.compare("AnimationKey", Qt::CaseInsensitive)) continue;
            const std::vector<double> &n = k.num;
            size_t q = 0;
            auto nx = [&]() { return q < n.size() ? n[q++] : 0.0; };
            int type = (int)nx(), nk = (int)nx();
            for (int i = 0; i < nk; i++) {
                float t = (float)nx(); int nv = (int)nx();
                std::vector<float> v;
                for (int j = 0; j < nv; j++) v.push_back((float)nx());
                v.resize(16, 0);
                if (type == 0) { rm_anim_key(an, RmKey{ 1, 0, t, v[1], v[2], v[3], v[0] }); an->opts |= 16; }
                else if (type == 1) { rm_anim_key(an, RmKey{ 2, 0, t, v[0], v[1], v[2], 0 }); an->opts |= 16; }
                else if (type == 2) rm_anim_key(an, RmKey{ 3, 0, t, v[0], v[1], v[2], 0 });
                else if (type == 4) rm_anim_key(an, RmKey{ 3, 0, t, v[12], v[13], v[14], 0 });
            }
        }
        an->opts |= (closed ? 2 : 1) | (linear ? 4 : 8);
        if (RmFrame *f = x_find_frame(parent, fname, 0)) rm_set(&an->frame, f->me);
        s->anims.push_back(ap);
    }
}
/* which object of the file a load is for: by name, by position, the first (of a type) */
static const XObj *x_pick(const XFile &xf, vbvar *id, vb_i32 flags, const char *type)
{
    int pos = 0;
    QString name;
    if (id && (flags & 16)) name = qs(vb_v2s(*id));
    int want = (id && (flags & 32)) ? (int)vb_v2l(*id) : -1;
    for (const XObj &o : xf.top) {
        if (type && o.type.compare(QString::fromLatin1(type), Qt::CaseInsensitive)) continue;
        if (!name.isEmpty() && o.name.compare(name, Qt::CaseInsensitive)) continue;
        if (want >= 0 && pos++ != want) continue;
        return &o;
    }
    return nullptr;
}
static QString x_path(vb_wchar *f) { QString p = rm_find(dx_str(f)); return p; }
DXM(Direct3DRMMeshBuilder3, LoadFromFile)(dxif *self, vb_wchar *file, vbvar *id, vb_i32 flags, dxif *texcb, dxif *arg)
{
    RmMB *b = rm_mb(self);
    if (!b) return D3DRMERR_BADOBJECT;
    QString p = x_path(file);
    if (p.isEmpty()) return D3DRMERR_FILENOTFOUND;
    XFile xf = x_read(p);
    if (!xf.ok) return D3DRMERR_BADFILE;
    XLoad L{ &xf, texcb, arg };
    x_index(L, xf.top);
    /* the first Mesh of the file (or the one of its name or position); not one in a Frame (VB6 oracle rd6) */
    const XObj *m = x_pick(xf, id, flags, "Mesh");
    if (!m) return D3DRMERR_NOTFOUND;
    x_mesh(L, *m, b, nullptr);
    return DX_OK;
}
DXM(Direct3DRMFrame3, LoadFromFile)(dxif *self, vb_wchar *file, vbvar *id, vb_i32 flags, dxif *texcb, dxif *arg)
{
    RMF(self);
    QString p = x_path(file);
    if (p.isEmpty()) return D3DRMERR_FILENOTFOUND;
    XFile xf = x_read(p);
    if (!xf.ok) return D3DRMERR_BADFILE;
    XLoad L{ &xf, texcb, arg };
    x_index(L, xf.top);
    /* the first Frame of the file (or the one of its name or position), as a child (VB6 oracle rd6) */
    const XObj *o = x_pick(xf, id, flags, "Frame");
    if (!o) return D3DRMERR_NOTFOUND;
    (void)f;
    dxif *kp = rm_frame_new(self);
    if (RmFrame *k = rm_frame(kp)) x_frame(L, *o, k, 0);
    dx_release(kp);
    return DX_OK;
}
DXM(Direct3DRMAnimationSet2, LoadFromFile)(dxif *self, vb_wchar *file, vbvar *id, vb_i32 flags, dxif *texcb, dxif *arg, dxif *parent)
{
    RMAS(self);
    QString p = x_path(file);
    if (p.isEmpty()) return D3DRMERR_FILENOTFOUND;
    XFile xf = x_read(p);
    if (!xf.ok) return D3DRMERR_BADFILE;
    XLoad L{ &xf, texcb, arg };
    x_index(L, xf.top);
    const XObj *a = x_pick(xf, id, flags, "AnimationSet");
    if (!a) return D3DRMERR_NOTFOUND;
    x_animset(L, *a, s, rm_frame(parent));
    return DX_OK;
}
DXM(Direct3DRMProgressiveMesh, LoadFromFile)(dxif *self, vb_wchar *file, vbvar *id, vb_i32 flags, dxif *texcb, dxif *arg)
{
    RMP(self);
    dxif *mp = rm_mb_new();
    DXHR hr = dxm_Direct3DRMMeshBuilder3_LoadFromFile(mp, file, id, flags, texcb, arg);
    if (hr < 0) { dx_release(mp); return hr; }
    dx_drop(&pm->mb);
    pm->mb = mp;
    return DX_OK;
}
/* rm.LoadFromFile: each object of the file of the types asked for, to the program's LoadCallback */
static const char *x_guid_type(const QString &g)
{
    QString s = g.toUpper();
    if (s.contains("MESHBUILDER") || s.contains("MESH")) return "Mesh";
    if (s.contains("FRAME")) return "Frame";
    if (s.contains("ANIMATIONSET")) return "AnimationSet";
    if (s.contains("MATERIAL")) return "Material";
    if (s.contains("PROGRESSIVEMESH")) return "Mesh";
    return nullptr;
}
DXM(Direct3DRM3, LoadFromFile)(dxif *self, vb_wchar *file, vbvar *id, vbvar *guids, vb_i32 count, vb_i32 opts, dxif *loadcb, dxif *loadarg,
                               dxif *texcb, dxif *texarg, dxif *parent)
{
    (void)self; (void)id;
    QString p = x_path(file);
    if (p.isEmpty()) return D3DRMERR_FILENOTFOUND;
    XFile xf = x_read(p);
    if (!xf.ok) return D3DRMERR_BADFILE;
    XLoad L{ &xf, texcb, texarg };
    x_index(L, xf.top);
    QStringList want;
    vbarr *ga = rm_varr(guids);
    for (vb_i32 i = 0; ga && i < count && i < ga->n; i++) {
        if (ga->esz != (vb_i32)sizeof(vbs)) break;
        vbs s; memcpy(&s, (vb_u8 *)ga->data + (size_t)i * ga->esz, sizeof s);
        want << qs(s);
    }
    for (const XObj &o : xf.top) {
        QString gname;
        for (const QString &g : want) if (const char *t = x_guid_type(g)) if (!o.type.compare(t, Qt::CaseInsensitive)) { gname = g; break; }
        if (want.isEmpty() && (!o.type.compare("Frame", Qt::CaseInsensitive) || !o.type.compare("Mesh", Qt::CaseInsensitive))) gname = "IID_IDirect3DRMMeshBuilder3";
        if (gname.isEmpty()) continue;
        dxif *obj = nullptr;
        if (!o.type.compare("Mesh", Qt::CaseInsensitive)) { obj = rm_mb_new(); if (RmMB *b = rm_mb(obj)) x_mesh(L, o, b, nullptr); }
        else if (!o.type.compare("Frame", Qt::CaseInsensitive)) { obj = rm_frame_new(parent); if (RmFrame *f = rm_frame(obj)) x_frame(L, o, f, 0); }
        else if (!o.type.compare("AnimationSet", Qt::CaseInsensitive)) {
            RmAnimSet *s = new RmAnimSet; obj = rm_new("Direct3DRMAnimationSet2", s);
            x_animset(L, o, s, rm_frame(parent));
        } else if (!o.type.compare("Material", Qt::CaseInsensitive)) { XMat m = x_material(L, o); obj = m.mat; dx_keep(obj); }
        if (!obj) continue;
        if (loadcb && loadcb->owner) {
            vb_i32 mk = vb_mark();
            vbvar a[3] = { rm_vobj(obj), vb_v_s(vb_sfromutf8(gname.toUtf8().constData())), loadarg && loadarg->owner ? vb_v_obj(loadarg->owner) : vb_v_obj(nullptr) };
            rm_call(loadcb->owner, "Direct3DRMLoadCallback", "callbackrmload", 3, a);
            vb_release(mk);
        }
        dx_release(obj);
        if (opts & 128) break;                   /* D3DRMLOAD_FIRST */
    }
    return DX_OK;
}

/* ---------------------------------------------------------------- Save: a text .x file */
static void x_write_mb(QTextStream &o, RmMB *b, const QString &ind, int &matn)
{
    o << ind << "Mesh " << (b->name.isEmpty() ? QString() : b->name + " ") << "{\n";
    o << ind << " " << b->v.size() << ";\n";
    for (size_t i = 0; i < b->v.size(); i++)
        o << ind << " " << b->v[i].x << ";" << b->v[i].y << ";" << b->v[i].z << ";" << (i + 1 < b->v.size() ? "," : ";") << "\n";
    std::vector<RmFace *> fs;
    for (dxif *f : b->faces) if (RmFace *x = rm_face(f)) if (x->vi.size() >= 3) fs.push_back(x);
    o << ind << " " << fs.size() << ";\n";
    for (size_t i = 0; i < fs.size(); i++) {
        o << ind << " " << fs[i]->vi.size() << ";";
        for (size_t j = 0; j < fs[i]->vi.size(); j++) o << fs[i]->vi[j] << (j + 1 < fs[i]->vi.size() ? "," : "");
        o << ";" << (i + 1 < fs.size() ? "," : ";") << "\n";
    }
    if (!b->n.empty()) {
        o << ind << " MeshNormals {\n" << ind << "  " << b->n.size() << ";\n";
        for (size_t i = 0; i < b->n.size(); i++)
            o << ind << "  " << b->n[i].x << ";" << b->n[i].y << ";" << b->n[i].z << ";" << (i + 1 < b->n.size() ? "," : ";") << "\n";
        o << ind << "  " << fs.size() << ";\n";
        for (size_t i = 0; i < fs.size(); i++) {
            o << ind << "  " << fs[i]->vi.size() << ";";
            for (size_t j = 0; j < fs[i]->vi.size(); j++) o << std::max(0, j < fs[i]->ni.size() ? fs[i]->ni[j] : 0) << (j + 1 < fs[i]->vi.size() ? "," : "");
            o << ";" << (i + 1 < fs.size() ? "," : ";") << "\n";
        }
        o << ind << " }\n";
    }
    o << ind << " MeshTextureCoords {\n" << ind << "  " << b->v.size() << ";\n";
    for (size_t i = 0; i < b->v.size(); i++) o << ind << "  " << b->tu[i] << ";" << b->tv[i] << ";" << (i + 1 < b->v.size() ? "," : ";") << "\n";
    o << ind << " }\n";
    /* the looks of the faces as materials */
    std::vector<std::tuple<vb_u32, dxif *, dxif *>> looks;
    std::vector<int> fi;
    for (RmFace *f : fs) {
        size_t k = 0;
        while (k < looks.size() && !(std::get<0>(looks[k]) == f->color && std::get<1>(looks[k]) == f->mat && std::get<2>(looks[k]) == f->tex)) k++;
        if (k == looks.size()) looks.emplace_back(f->color, f->mat, f->tex);
        fi.push_back((int)k);
    }
    o << ind << " MeshMaterialList {\n" << ind << "  " << looks.size() << ";\n" << ind << "  " << fi.size() << ";\n";
    for (size_t i = 0; i < fi.size(); i++) o << ind << "  " << fi[i] << (i + 1 < fi.size() ? "," : ";") << "\n";
    for (auto &l : looks) {
        vb_u32 c = std::get<0>(l);
        RmMat *m = rm_mat(std::get<1>(l));
        RmTex *t = rm_tex(std::get<2>(l));
        o << ind << "  Material mat" << matn++ << " {\n";
        o << ind << "   " << ((c >> 16) & 255) / 255.0 << ";" << ((c >> 8) & 255) / 255.0 << ";" << (c & 255) / 255.0 << ";" << ((c >> 24) & 255) / 255.0 << ";;\n";
        o << ind << "   " << (m ? m->power : 0) << ";\n";
        o << ind << "   " << (m ? m->sr : 0) << ";" << (m ? m->sg : 0) << ";" << (m ? m->sb : 0) << ";;\n";
        o << ind << "   " << (m ? m->er : 0) << ";" << (m ? m->eg : 0) << ";" << (m ? m->eb : 0) << ";;\n";
        if (t && !t->file.isEmpty()) o << ind << "   TextureFilename { \"" << QFileInfo(t->file).fileName() << "\"; }\n";
        o << ind << "  }\n";
    }
    o << ind << " }\n";
    o << ind << "}\n";
}
static void x_write_frame(QTextStream &o, RmFrame *f, const QString &ind, int &matn, int depth)
{
    if (depth > 64) return;
    o << ind << "Frame " << (f->name.isEmpty() ? QString() : f->name + " ") << "{\n";
    o << ind << " FrameTransformMatrix {\n" << ind << "  ";
    for (int i = 0; i < 16; i++) o << (&f->m.m[0][0])[i] << (i < 15 ? "," : ";;");
    o << "\n" << ind << " }\n";
    for (dxif *v : f->vis) if (RmMB *b = rm_mb(v)) x_write_mb(o, b, ind + " ", matn);
    for (dxif *k : f->kids) if (RmFrame *kf = rm_frame(k)) x_write_frame(o, kf, ind + " ", matn, depth + 1);
    o << ind << "}\n";
}
static DXHR x_save(vb_wchar *name, RmMB *b, RmFrame *f)
{
    QFile q(native(dx_str(name)));
    if (!q.open(QIODevice::WriteOnly | QIODevice::Truncate)) return D3DRMERR_BADFILE;
    QTextStream o(&q);
    o.setRealNumberPrecision(6);
    o << "xof 0302txt 0032\n\nHeader {\n 1;\n 0;\n 1;\n}\n\n";
    int matn = 0;
    if (b) x_write_mb(o, b, "", matn);
    if (f) x_write_frame(o, f, "", matn, 0);
    return DX_OK;
}
DXM(Direct3DRMMeshBuilder3, Save)(dxif *self, vb_wchar *name, vb_i32 fmt, vb_i32 flags)
{ (void)fmt; (void)flags; RmMB *b = rm_mb(self); if (!b) return D3DRMERR_BADOBJECT; return x_save(name, b, nullptr); }
DXM(Direct3DRMFrame3, Save)(dxif *self, vb_wchar *name, vb_i32 fmt, vb_i32 flags)
{ (void)fmt; (void)flags; RMF(self); return x_save(name, nullptr, f); }
