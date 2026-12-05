/* dx8_xfile.inc - the DirectX File API of DirectX 8 for VB (Phase 20.2; part of dx8.inc): DirectXFile,
 * DirectXFileEnum, DirectXFileData, DirectXFileReference, DirectXFileBinary over the reader of .x files of
 * dx_rmx.inc. The data of an object comes back in the binary layout of its standard template (WORD, DWORD,
 * float; the arrays by the counts before them), as the D3D framework of the SDK reads it (GetDataFromOffset). */

struct D8XFile : DxImpl {};
struct D8XShared { XFile xf; std::map<QString, const XObj *> named; };
struct D8XEnum : DxImpl { std::shared_ptr<D8XShared> f; size_t next = 0; };
struct D8XData : DxImpl { std::shared_ptr<D8XShared> f; const XObj *o = nullptr; size_t next = 0; QByteArray bin; bool made = false; };
struct D8XRef : DxImpl { std::shared_ptr<D8XShared> f; QString name; };

/* the name of the template of an object as dx8vb gives it (GetType) */
static QString d8x_tid(const QString &type)
{
    static const char *const dxfile[] = { "XSkinMeshHeader", "SkinWeights", "VertexDuplicationIndices", "FVFData", "PatchMesh",
                                          "PMInfo", "PMAttributeRange", "PMVSplitRecord", "EffectInstance", "EffectParamDWord",
                                          "EffectParamFloats", "EffectParamString", "EffectDWord", "EffectFloats", "EffectString" };
    for (const char *n : dxfile) if (!type.compare(n, Qt::CaseInsensitive)) return QString("DXFILEOBJ_") + n;
    if (!type.compare("Header", Qt::CaseInsensitive)) return "TID_DXFILEHeader";
    return "TID_D3DRM" + type;
}
static void d8x_index(D8XShared &s, const std::vector<XObj> &l)
{
    for (const XObj &o : l) { if (!o.name.isEmpty()) s.named[o.name] = &o; d8x_index(s, o.kids); }
}
/* the data of an object in the layout of its template */
static QByteArray d8x_bin(const XObj &o)
{
    QByteArray b;
    size_t k = 0;
    auto n = [&]() { return k < o.num.size() ? o.num[k++] : 0.0; };
    auto D = [&]() { vb_u32 v = (vb_u32)(vb_i64)n(); b.append((const char *)&v, 4); return v; };
    auto W = [&]() { vb_u16 v = (vb_u16)(vb_i64)n(); b.append((const char *)&v, 2); };
    auto F = [&]() { float v = (float)n(); b.append((const char *)&v, 4); };
    auto S = [&](int i) { (void)i; vb_u32 z = 0; b.append((const char *)&z, 4); };  /* a string: its pointer (none here) */
    auto Fs = [&](int c) { for (int i = 0; i < c; i++) F(); };
    QString t = o.type.toLower();
    if (t == "header") { W(); W(); D(); }
    else if (t == "vector") Fs(3);
    else if (t == "coords2d") Fs(2);
    else if (t == "matrix4x4" || t == "frametransformmatrix") Fs(16);
    else if (t == "colorrgba") Fs(4);
    else if (t == "colorrgb") Fs(3);
    else if (t == "boolean") D();
    else if (t == "material") Fs(11);
    else if (t == "texturefilename") S(0);
    else if (t == "mesh" || t == "meshnormals") {
        vb_u32 nv = D(); Fs((int)nv * 3);
        vb_u32 nf = D();
        for (vb_u32 i = 0; i < nf; i++) { vb_u32 c = D(); for (vb_u32 j = 0; j < c; j++) D(); }
    } else if (t == "meshtexturecoords") { vb_u32 c = D(); Fs((int)c * 2); }
    else if (t == "meshmateriallist") { D(); vb_u32 c = D(); for (vb_u32 i = 0; i < c; i++) D(); }
    else if (t == "meshvertexcolors") { vb_u32 c = D(); for (vb_u32 i = 0; i < c; i++) { D(); Fs(4); } }
    else if (t == "meshfacewraps") { vb_u32 c = D(); for (vb_u32 i = 0; i < c * 2; i++) D(); }
    else if (t == "animationkey") {
        D(); vb_u32 c = D();
        for (vb_u32 i = 0; i < c; i++) { D(); vb_u32 nv = D(); Fs((int)nv); }
    } else if (t == "animationoptions") { D(); D(); }
    else if (t == "xskinmeshheader") { W(); W(); W(); }
    else if (t == "skinweights") {
        S(0); vb_u32 c = D();
        for (vb_u32 i = 0; i < c; i++) D();
        Fs((int)c); Fs(16);
    } else if (t == "vertexduplicationindices") { vb_u32 c = D(); D(); for (vb_u32 i = 0; i < c; i++) D(); }
    else {                                       /* another template: whole numbers as DWORDs, the rest floats */
        while (k < o.num.size()) { double v = o.num[k]; if (v == std::floor(v) && std::fabs(v) < 4e9) D(); else F(); }
    }
    return b;
}
static dxif *d8x_data(std::shared_ptr<D8XShared> f, const XObj *o)
{
    D8XData *d = new D8XData; d->f = f; d->o = o;
    return dx8_new("DirectXFileData", d);
}

DXM8(IDirectX8, DirectXFileCreate)(dxif *self, dxif **r) { (void)self; *r = dx8_new("DirectXFile", new D8XFile); return *r ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(DirectXFile, RegisterDefaultTemplates)(dxif *self) { (void)self; return DX_OK; }
DXM8(DirectXFile, RegisterTemplates)(dxif *self, void *data, vb_i32 n) { (void)self; (void)data; (void)n; return DX_OK; }
#define DXFILEERR(c) ((DXHR)(0x88760000u | (c)))
DXM8(DirectXFile, CreateEnumObject)(dxif *self, vb_wchar *file, dxif **r)
{
    (void)self;
    *r = nullptr;
    QString p = rm_find(dx_str(file));
    if (p.isEmpty()) return DXFILEERR(851);      /* DXFILEERR_FILENOTFOUND */
    auto f = std::make_shared<D8XShared>();
    f->xf = x_read(p);
    if (!f->xf.ok) return DXFILEERR(857);        /* DXFILEERR_BADFILETYPE */
    d8x_index(*f, f->xf.top);
    D8XEnum *e = new D8XEnum; e->f = f;
    *r = dx8_new("DirectXFileEnum", e);
    return *r ? DX_OK : DXE_OUTOFMEMORY;
}
DXM8(DirectXFileEnum, GetNextDataObject)(dxif *self, dxif **r)
{
    D8XEnum *e = dx_impl<D8XEnum>(self);
    *r = nullptr;
    if (!e) return DXE_INVALIDARG;
    while (e->next < e->f->xf.top.size()) {      /* (the top objects of the data, not the templates) */
        const XObj *o = &e->f->xf.top[e->next++];
        if (!o->type.compare("template", Qt::CaseInsensitive)) continue;
        *r = d8x_data(e->f, o);
        return *r ? DX_OK : DXE_OUTOFMEMORY;
    }
    return DX_OK;                                /* (the end: Nothing, no error - the SDK's framework loops on it) */
}
DXM8(DirectXFileEnum, GetDataObjectByName)(dxif *self, vb_wchar *name, dxif **r)
{
    D8XEnum *e = dx_impl<D8XEnum>(self);
    *r = nullptr;
    if (!e) return DXE_INVALIDARG;
    auto it = e->f->named.find(dx_str(name));
    if (it == e->f->named.end()) return DXFILEERR(855);   /* DXFILEERR_NOTFOUND */
    *r = d8x_data(e->f, it->second);
    return DX_OK;
}
DXM8(DirectXFileEnum, GetDataObjectById)(dxif *self, vb_wchar *id, dxif **r) { (void)self; (void)id; *r = nullptr; return DXFILEERR(855); }
DXM8(DirectXFileData, GetName)(dxif *self, vb_wchar **r) { D8XData *d = dx_impl<D8XData>(self); *r = dx_bstr(d && d->o ? d->o->name : QString()); return DX_OK; }
DXM8(DirectXFileData, GetId)(dxif *self, vb_wchar **r) { (void)self; *r = dx_bstr("{00000000-0000-0000-0000-000000000000}"); return DX_OK; }
DXM8(DirectXFileData, GetType)(dxif *self, vb_wchar **r) { D8XData *d = dx_impl<D8XData>(self); *r = dx_bstr(d && d->o ? d8x_tid(d->o->type) : QString()); return DX_OK; }
static QByteArray &d8x_of(D8XData *d) { if (!d->made) { d->bin = d8x_bin(*d->o); d->made = true; } return d->bin; }
DXM8(DirectXFileData, GetDataSize)(dxif *self, vb_wchar *name, vb_i32 *n)
{
    (void)name;
    D8XData *d = dx_impl<D8XData>(self);
    if (!d || !d->o) return DXE_INVALIDARG;
    *n = (vb_i32)d8x_of(d).size();
    return DX_OK;
}
DXM8(DirectXFileData, GetData)(dxif *self, vb_wchar *name, void *data)
{
    (void)name;
    D8XData *d = dx_impl<D8XData>(self);
    if (!d || !d->o || !data) return DXE_INVALIDARG;
    QByteArray &b = d8x_of(d);
    memcpy(data, b.constData(), (size_t)b.size());
    return DX_OK;
}
DXM8(DirectXFileData, GetDataFromOffset)(dxif *self, vb_wchar *name, vb_i32 off, vb_i32 n, void *data)
{
    (void)name;
    D8XData *d = dx_impl<D8XData>(self);
    if (!d || !d->o || !data || off < 0 || n < 0) return DXE_INVALIDARG;
    QByteArray &b = d8x_of(d);
    if (off + n > b.size()) return DXFILEERR(858);   /* DXFILEERR_BADARRAYSIZE */
    memcpy(data, b.constData() + off, (size_t)n);
    return DX_OK;
}
/* the next child: an object (DirectXFileData) or a reference (DirectXFileReference), in the order of the file */
DXM8(DirectXFileData, GetNextObject)(dxif *self, dxif **r)
{
    D8XData *d = dx_impl<D8XData>(self);
    *r = nullptr;
    if (!d || !d->o) return DXE_INVALIDARG;
    if (d->next >= d->o->order.size()) return DX_OK;   /* (the end: Nothing) */
    auto od = d->o->order[d->next++];
    if (od.first == 'k') *r = d8x_data(d->f, &d->o->kids[(size_t)od.second]);
    else { D8XRef *x = new D8XRef; x->f = d->f; x->name = d->o->refs[od.second]; *r = dx8_new("DirectXFileReference", x); }
    return *r ? DX_OK : DXE_OUTOFMEMORY;
}
DXM8(DirectXFileReference, GetName)(dxif *self, vb_wchar **r) { D8XRef *x = dx_impl<D8XRef>(self); *r = dx_bstr(x ? x->name : QString()); return DX_OK; }
DXM8(DirectXFileReference, GetId)(dxif *self, vb_wchar **r) { (void)self; *r = dx_bstr("{00000000-0000-0000-0000-000000000000}"); return DX_OK; }
DXM8(DirectXFileReference, Resolve)(dxif *self, dxif **r)
{
    D8XRef *x = dx_impl<D8XRef>(self);
    *r = nullptr;
    if (!x) return DXE_INVALIDARG;
    auto it = x->f->named.find(x->name);
    if (it == x->f->named.end()) return DXFILEERR(855);
    *r = d8x_data(x->f, it->second);
    return DX_OK;
}
/* (DirectXFileObject: the name and id of the object behind it) */
DXM8(DirectXFileObject, GetName)(dxif *self, vb_wchar **r)
{
    if (dx_impl<D8XRef>(self)) return dx8m_DirectXFileReference_GetName(self, r);
    return dx8m_DirectXFileData_GetName(self, r);
}
DXM8(DirectXFileObject, GetId)(dxif *self, vb_wchar **r) { (void)self; *r = dx_bstr("{00000000-0000-0000-0000-000000000000}"); return DX_OK; }

/* a skin mesh object sharing the buffers of a mesh */
static dxif *d8_skin_of(dxif *mesh)
{
    D8Mesh *m = dx_impl<D8Mesh>(mesh);
    if (!m) return nullptr;
    D8Mesh *s = new D8Mesh;
    s->dev = m->dev; dx_keep(s->dev); s->vb = m->vb; dx_keep(s->vb); s->ib = m->ib; dx_keep(s->ib);
    s->fvf = m->fvf; s->options = m->options; s->nfaces = m->nfaces; s->nverts = m->nverts; s->attr = m->attr;
    return dx8_new("D3DXSkinMesh", s);
}
/* D3DX: the mesh of a Mesh object of the file */
DXM8(ID3DX8, LoadMeshFromXof)(dxif *self, dxif *xof, vb_i32 options, dxif *dev, dxif **adj, dxif **mats, vb_i32 *nmat, dxif **r)
{
    (void)self;
    *r = nullptr;
    D8XData *d = dx_impl<D8XData>(xof);
    if (!d || !d->o || d->o->type.compare("Mesh", Qt::CaseInsensitive)) return D3DXERR8_INVALIDDATA;
    D8XLoad L;
    L.named = d->f->named;
    bool norms = false, tex = false;
    std::vector<XObj> one{ *d->o };
    std::map<QString, const XObj *> keep = L.named;
    d8x_scan(L, one, &norms, &tex);
    L.named = keep;
    L.norms = norms; L.tex = tex;
    L.stride = 3 + (norms ? 3 : 0) + (tex ? 2 : 0);
    L.fvf = 0x2 | (norms ? 0x10 : 0) | (tex ? 0x100 : 0);
    d8x_mesh(L, *d->o, rm_id());
    return d8x_finish(L, options, dev, adj, mats, nmat, r);
}
DXM8(ID3DX8, LoadSkinMeshFromXof)(dxif *self, dxif *xof, vb_i32 options, dxif *dev, dxif **adj, dxif **mats, vb_i32 *nmat, dxif **bonenames,
                                  dxif **bonexf, dxif **r)
{
    /* (no bones: the mesh as it is, under the interface of a skin mesh) */
    if (bonenames) *bonenames = d8_xbuf(0);
    if (bonexf) *bonexf = d8_xbuf(0);
    dxif *m = nullptr;
    DXHR hr = dx8m_ID3DX8_LoadMeshFromXof(self, xof, options, dev, adj, mats, nmat, &m);
    if (hr < 0) return hr;
    *r = d8_skin_of(m);
    dx_release(m);
    return *r ? DX_OK : DXE_OUTOFMEMORY;
}
/* D3DXSkinMesh without bones: the mesh's members; the skinned mesh is a copy of it */
#define D8SKIN D8Mesh *m = dx_impl<D8Mesh>(self); if (!m) return D3DERR8_INVALIDCALL
DXM8(D3DXSkinMesh, GetNumFaces)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->nfaces : 0; }
DXM8(D3DXSkinMesh, GetNumVertices)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->nverts : 0; }
DXM8(D3DXSkinMesh, GetFVF)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->fvf : 0; }
DXM8(D3DXSkinMesh, GetOptions)(dxif *self) { D8Mesh *m = dx_impl<D8Mesh>(self); return m ? m->options : 0; }
DXM8(D3DXSkinMesh, GetDevice)(dxif *self, dxif **r) { D8SKIN; *r = m->dev; dx_keep(*r); return DX_OK; }
DXM8(D3DXSkinMesh, GetVertexBuffer)(dxif *self, dxif **r) { D8SKIN; *r = m->vb; dx_keep(*r); return DX_OK; }
DXM8(D3DXSkinMesh, GetIndexBuffer)(dxif *self, dxif **r) { D8SKIN; *r = m->ib; dx_keep(*r); return DX_OK; }
DXM8(D3DXSkinMesh, LockVertexBuffer)(dxif *self, vb_i32 f, vb_i32 *p) { D8SKIN; return dx8m_Direct3DVertexBuffer8_Lock(m->vb, 0, 0, p, f); }
DXM8(D3DXSkinMesh, UnlockVertexBuffer)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXSkinMesh, LockIndexBuffer)(dxif *self, vb_i32 f, vb_i32 *p) { D8SKIN; return dx8m_Direct3DVertexBuffer8_Lock(m->ib, 0, 0, p, f); }
DXM8(D3DXSkinMesh, UnlockIndexBuffer)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXSkinMesh, LockAttributeBuffer)(dxif *self, vb_i32 f, vb_i32 *p) { return dx8m_D3DXMesh_LockAttributeBuffer(self, f, p); }
DXM8(D3DXSkinMesh, UnlockAttributeBuffer)(dxif *self) { (void)self; return DX_OK; }
DXM8(D3DXSkinMesh, GetNumBones)(dxif *self) { (void)self; return 0; }
DXM8(D3DXSkinMesh, GetOriginalMesh)(dxif *self, dxif **r) { D8SKIN; return d8_clone(self, m->options, m->fvf, m->dev, r); }
DXM8(D3DXSkinMesh, GetMaxVertexInfluences)(dxif *self, vb_i32 *n) { (void)self; *n = 0; return DX_OK; }
DXM8(D3DXSkinMesh, GetMaxFaceInfluences)(dxif *self, vb_i32 *n) { (void)self; *n = 0; return DX_OK; }
DXM8(D3DXSkinMesh, GetNumBoneInfluences)(dxif *self, vb_i32 b) { (void)self; (void)b; return 0; }
DXM8(D3DXSkinMesh, GenerateSkinnedMesh)(dxif *self, vb_i32 opt, float w, void *a, void *b, void *fr, dxif **vr, dxif **r)
{
    (void)w; (void)a; (void)b; (void)fr;
    D8SKIN;
    if (vr) *vr = nullptr;
    return d8_clone(self, opt, m->fvf, m->dev, r);
}
DXM8(D3DXSkinMesh, UpdateSkinnedMesh)(dxif *self, void *bones, DX8_D3DMATRIX *inv, dxif *out)
{
    (void)bones; (void)inv;
    D8SKIN;
    D8Mesh *o = dx_impl<D8Mesh>(out);
    if (!o) return D3DERR8_INVALIDCALL;
    D8Buf *a = dx_impl<D8Buf>(m->vb), *b = dx_impl<D8Buf>(o->vb);
    if (a && b && a != b) memcpy(b->mem.data(), a->mem.data(), std::min(a->mem.size(), b->mem.size()));
    return DX_OK;
}
