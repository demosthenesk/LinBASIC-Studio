/* dx_im.inc - Direct3D 7 Immediate Mode (Phase 20.1; part of dx.inc): Direct3D7 (DirectDraw7.GetDirect3D),
 * Direct3DDevice7 on a DirectDraw surface, vertex buffers, the fixed-function pipeline (transforms, lights,
 * materials, the texture stages, the render states) and a software rasterizer: the RGB device of DirectX 7, the
 * same pixels on Linux and Windows. The facts of the VB6 oracles (VB-TESTS/DEV-20 rd20...) are in the comments.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#define D3DERR_HR(n) ((DXHR)(0x88760000u | (n)))
#define D3DERR_INVALIDCURRENTVIEWPORT  D3DERR_HR(700)
#define D3DERR_INVALIDPRIMITIVETYPE    D3DERR_HR(701)
#define D3DERR_INVALIDVERTEXTYPE       D3DERR_HR(702)
#define D3DERR_SCENE_IN_SCENE          D3DERR_HR(1104)
#define D3DERR_SCENE_NOT_IN_SCENE      D3DERR_HR(1105)
#define D3DERR_SCENE_END_FAILED        D3DERR_HR(1106)
#define D3DERR_ZBUFFER_NOTPRESENT      D3DERR_HR(1148)
#define D3DERR_LIGHT_SET_FAILED        D3DERR_HR(750)
#define D3DERR_LIGHTNOTFOUND           D3DERR_HR(1140)
#define D3DERR_INVALIDSTATEBLOCK       D3DERR_HR(1104 + 20)
#define D3DERR_VERTEXBUFFERLOCKED      D3DERR_HR(1121)
#define DDSCAPS_TEXTURE   0x1000
#define DDSCAPS_ZBUFFER   0x20000
#define DDSCAPS_3DDEVICE  0x2000
#define DDPF_ZBUFFER      0x400

/* the render states and the texture stage states of a new device (VB6 oracle rd20: GetRenderState of 1..152) */
static void im_default_states(vb_i32 *rs, vb_i32 (*tss)[32], bool zbuf)
{
    memset(rs, 0, sizeof(vb_i32) * 256);
    const struct { int s; vb_i32 v; } d[] = {
        { 4, 1 }, { 8, 3 }, { 9, 2 }, { 14, 1 }, { 16, 1 }, { 19, 2 }, { 20, 1 }, { 22, 3 }, { 23, 4 }, { 25, 8 },
        { 37, 0x3F800000 }, { 38, 0x3F800000 }, { 42, -1 }, { 50, -1 }, { 53, 1 }, { 54, 1 }, { 55, 1 }, { 56, 8 },
        { 58, -1 }, { 59, -1 }, { 60, -1 }, { 61, -1 }, { 62, -1 }, { 63, -1 }, { 136, 1 }, { 137, 1 }, { 141, 1 },
        { 142, 1 }, { 145, 1 }, { 146, 2 }, { 149, -1 }, { 150, -1 } };
    for (auto &e : d) rs[e.s] = e.v;
    for (int i = 96; i <= 127; i++) rs[i] = -1;
    rs[7] = zbuf ? 1 : 0;                         /* D3DRENDERSTATE_ZENABLE: on with a z-buffer */
    for (int st = 0; st < 8; st++) {
        vb_i32 *t = tss[st];
        memset(t, 0, sizeof(vb_i32) * 32);
        t[1] = st == 0 ? 4 : 1;                   /* COLOROP: MODULATE, DISABLE */
        t[2] = 2; t[3] = 1;                       /* COLORARG1 TEXTURE, COLORARG2 CURRENT */
        t[4] = st == 0 ? 2 : 1;                   /* ALPHAOP: SELECTARG1, DISABLE */
        t[5] = 2; t[6] = 1;
        t[11] = 0;                                /* TEXCOORDINDEX */
        t[12] = t[13] = t[14] = 1;                /* ADDRESS, ADDRESSU, ADDRESSV: WRAP */
        t[16] = t[17] = t[18] = 1;                /* MAGFILTER POINT, MINFILTER POINT, MIPFILTER NONE */
        t[21] = 1;                                /* MAXANISOTROPY */
    }
}

/* ---------------------------------------------------------------- the objects */
struct ImD3D : DxImpl { dxif *dd = nullptr; ~ImD3D() override { dx_drop(&dd); } };
struct ImLight { DX_D3DLIGHT7 l{}; bool set = false, on = false; };
struct ImState {
    vb_i32 rs[256]; vb_i32 tss[8][32]; RM4 xf[3]; DX_D3DVIEWPORT7 vp; DX_D3DMATERIAL7 mat; std::map<int, ImLight> lights;
    dxif *tex[8];
};
struct ImDev : DxImpl {
    dxif *d3d = nullptr, *target = nullptr;      /* references */
    QString guid;
    vb_i32 rs[256]; vb_i32 tss[8][32];
    dxif *tex[8] = {};                           /* references */
    RM4 xf[3];                                   /* world, view, projection */
    DX_D3DVIEWPORT7 vp{};
    DX_D3DMATERIAL7 mat{};
    std::map<int, ImLight> lights;
    bool scene = false;
    float clip[6][4] = {};
    DX_D3DCLIPSTATUS cs{};
    std::map<int, ImState> blocks; int nextblock = 1; int recording = 0; ImState rec;
    /* a pixel shader of Direct3D 8 (dx8_shader.inc): it makes the color of a pixel in place of the texture stages */
    const void *ps = nullptr;
    void (*psfn)(const void *ps, struct ImDraw *D, const float diff[4], const float spec[3], const float tc[8][2], float out[4], bool *kill) = nullptr;
    /* a device of Direct3D 8 (a HAL: a card): the colors across a triangle interpolated exactly and rounded, as the
       card of the VM draws them (VB6 oracle DEV-20 rd32 with 3D acceleration), not stepped as the RGB device of 7 */
    bool hw = false;
    ~ImDev() override
    {
        dx_drop(&d3d); dx_drop(&target);
        for (auto &t : tex) dx_drop(&t);
    }
};
struct ImVB : DxImpl { DX_D3DVERTEXBUFFERDESC d{}; vb_i32 vsize = 0; std::vector<vb_u8> mem; bool locked = false; };
struct ImEnumDev : DxImpl {};
struct ImEnumPF : DxImpl { std::vector<DX_DDPIXELFORMAT> pf; };
static ImDev *im_dev(dxif *p) { return dx_impl<ImDev>(p); }

/* the size of a vertex of an FVF code (bytes), 0: not one */
static int im_fvf_size(vb_i32 fvf)
{
    int n = 0;
    switch (fvf & 0xE) {
    case 2: n = 12; break;                        /* XYZ */
    case 4: n = 16; break;                        /* XYZRHW */
    case 6: n = 16; break; case 8: n = 20; break; case 10: n = 24; break; case 12: n = 28; break; case 14: n = 32; break;
    default: return 0;
    }
    if (fvf & 0x10) n += 12;                      /* NORMAL */
    if (fvf & 0x20) n += 4;                       /* RESERVED1 */
    if (fvf & 0x40) n += 4;                       /* DIFFUSE */
    if (fvf & 0x80) n += 4;                       /* SPECULAR */
    int nt = (fvf >> 8) & 0xF;
    for (int i = 0; i < nt; i++) {
        int sz = (fvf >> (16 + 2 * i)) & 3;       /* D3DFVF_TEXCOORDSIZEn: 0 two floats, 1 three, 2 four, 3 one */
        n += sz == 0 ? 8 : sz == 1 ? 12 : sz == 2 ? 16 : 4;
    }
    return n;
}
/* a vertex of the program's memory */
struct ImIn { float p[4]; bool rhw; RV n; bool hasn; vb_u32 diff, spec; bool hasd, hass; float tc[8][2]; int ntc; };
static void im_read_vertex(const vb_u8 *v, vb_i32 fvf, ImIn *o)
{
    int k = 0;
    auto f = [&](void) { float x; memcpy(&x, v + k, 4); k += 4; return x; };
    o->rhw = (fvf & 0xE) == 4;
    o->p[0] = f(); o->p[1] = f(); o->p[2] = f(); o->p[3] = o->rhw ? f() : 1.0f;
    int nb = (fvf & 0xE) >= 6 ? ((fvf & 0xE) - 4) / 2 : 0;
    k += 4 * nb;
    o->hasn = (fvf & 0x10) != 0;
    if (o->hasn) { o->n.x = f(); o->n.y = f(); o->n.z = f(); } else o->n = rv(0, 0, 0);
    if (fvf & 0x20) k += 4;
    o->hasd = (fvf & 0x40) != 0; o->hass = (fvf & 0x80) != 0;
    if (o->hasd) { memcpy(&o->diff, v + k, 4); k += 4; } else o->diff = 0xFFFFFFFFu;
    if (o->hass) { memcpy(&o->spec, v + k, 4); k += 4; } else o->spec = 0;
    o->ntc = (fvf >> 8) & 0xF;
    for (int i = 0; i < o->ntc && i < 8; i++) {
        int sz = (fvf >> (16 + 2 * i)) & 3, cnt = sz == 0 ? 2 : sz == 1 ? 3 : sz == 2 ? 4 : 1;
        o->tc[i][0] = f(); o->tc[i][1] = cnt >= 2 ? f() : 0;
        for (int j = 2; j < cnt; j++) f();
    }
}

/* ---------------------------------------------------------------- textures */
struct ImTex { int w = 0, h = 0; std::vector<vb_u32> px; std::vector<vb_u8> key; bool ck = false; };
static bool im_tex_of(dxif *surf, ImTex *t)
{
    DxSurf *s = dx_impl<DxSurf>(surf);
    if (!s || s->mem.empty()) return false;
    const vb_u8 (*pal)[4] = dx_palette_of(s);
    t->w = s->w; t->h = s->h;
    t->px.resize((size_t)t->w * t->h);
    t->ck = s->cks;
    t->key.assign(t->ck ? (size_t)t->w * t->h : 0, 0);
    for (int y = 0; y < t->h; y++)
        for (int x = 0; x < t->w; x++) {
            vb_u32 v = dx_get(s, x, y);
            vb_u32 a = 0xFF000000u;
            if (s->pf.a) { int sh = dx_shift(s->pf.a), n = dx_bits(s->pf.a); vb_u32 c = (v & s->pf.a) >> sh; a = (n >= 8 ? c >> (n - 8) : c * 255 / ((1u << n) - 1)) << 24; }
            t->px[(size_t)y * t->w + x] = a | (dx_rgb(s, v, pal) & 0xFFFFFF);
            if (t->ck && v >= s->cks_lo && v <= s->cks_hi) t->key[(size_t)y * t->w + x] = 1;
        }
    return true;
}
static inline int im_wrap(int x, int n, vb_i32 mode)
{
    if (mode == 3) return x < 0 ? 0 : x >= n ? n - 1 : x;          /* CLAMP */
    if (mode == 2) { int p = ((x % (2 * n)) + 2 * n) % (2 * n); return p < n ? p : 2 * n - 1 - p; }   /* MIRROR */
    x %= n; return x < 0 ? x + n : x;
}
/* the texel index of a coordinate as the RGB device takes it: a hair below the exact value, so that a pixel that
   falls right on a texel edge takes the texel before it, but 0 stays 0 (VB6 oracle rd23: 98.5% of the pixels of
   edge-aligned quads alike, the rest at the first pixel of a span) */
static inline int im_tix(float u, int n)
{
    double f = (double)u * n - 1.0 / 4096;
    if (f < 0 && f > -1.0 / 2048) return 0;
    return (int)std::floor(f);
}
/* the texel of u, v; *key: it is the color key of the texture (point sampling) */
static inline vb_u32 im_texel(const ImTex *t, float u, float v, vb_i32 addru, vb_i32 addrv, bool linear, bool *key)
{
    *key = false;
    if (!linear) {
        int x = im_wrap(im_tix(u, t->w), t->w, addru), y = im_wrap(im_tix(v, t->h), t->h, addrv);
        size_t i = (size_t)y * t->w + x;
        if (t->ck) *key = t->key[i] != 0;
        return t->px[i];
    }
    /* bilinear: the weights in 1/64 (floored), the four texels summed at once (VB6 oracle rd22) */
    double fx = (double)u * t->w - 0.5, fy = (double)v * t->h - 0.5;
    int x0 = (int)std::floor(fx), y0 = (int)std::floor(fy);
    int wx = (int)((fx - x0) * 64), wy = (int)((fy - y0) * 64);
    auto at = [&](int x, int y) { return t->px[(size_t)im_wrap(y, t->h, addrv) * t->w + im_wrap(x, t->w, addru)]; };
    vb_u32 c00 = at(x0, y0), c10 = at(x0 + 1, y0), c01 = at(x0, y0 + 1), c11 = at(x0 + 1, y0 + 1);
    vb_u32 r = 0;
    int k00 = (64 - wx) * (64 - wy), k10 = wx * (64 - wy), k01 = (64 - wx) * wy, k11 = wx * wy;
    for (int s = 0; s < 32; s += 8)
        r |= (vb_u32)((((c00 >> s) & 255) * k00 + ((c10 >> s) & 255) * k10 + ((c01 >> s) & 255) * k01 + ((c11 >> s) & 255) * k11) >> 12) << s;
    if (t->ck) { int x = im_wrap(im_tix(u, t->w), t->w, addru), y = im_wrap(im_tix(v, t->h), t->h, addrv); *key = t->key[(size_t)y * t->w + x] != 0; }
    return r;
}

/* ---------------------------------------------------------------- the target */
struct ImTarget {
    DxSurf *s = nullptr; DxSurf *zs = nullptr;
    int w = 0, h = 0, cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0;
    const vb_u8 (*pal)[4] = nullptr;
    float *z = nullptr;
    inline vb_u32 get(int x, int y) const
    {
        if (s->pf.bpp == 32) { vb_u32 v; memcpy(&v, s->px(x, y), 4); return v & 0xFFFFFF; }
        return dx_rgb(s, dx_get(s, x, y), pal);
    }
    inline void put(int x, int y, vb_u32 rgb) const
    {
        if (s->pf.bpp == 32) { memcpy(s->px(x, y), &rgb, 4); return; }
        dx_put(s, x, y, dx_pixel(s, rgb));
    }
};
static bool im_target(ImDev *d, ImTarget *t)
{
    t->s = dx_impl<DxSurf>(d->target);
    if (!t->s || t->s->mem.empty()) return false;
    t->w = t->s->w; t->h = t->s->h;
    t->pal = dx_palette_of(t->s);
    t->zs = t->s->zbuf ? dx_impl<DxSurf>(t->s->zbuf) : nullptr;
    if (t->zs) {
        if (t->zs->zval.size() != (size_t)t->zs->w * t->zs->h) t->zs->zval.assign((size_t)t->zs->w * t->zs->h, 1.0f);
        if (t->zs->w >= t->w && t->zs->h >= t->h) t->z = t->zs->zval.data(); else t->zs = nullptr;
    }
    t->cx0 = std::max(0, d->vp.lX); t->cy0 = std::max(0, d->vp.lY);
    t->cx1 = std::min(t->w, d->vp.lX + d->vp.lWidth); t->cy1 = std::min(t->h, d->vp.lY + d->vp.lHeight);
    return true;
}

/* ---------------------------------------------------------------- the pipeline */
struct ImV { float x, y, z, w, r, g, b, a, sr, sg, sb, sa, fog, tc[8][2]; RV c; };
struct ImDraw {
    ImDev *d; ImTarget t;
    ImTex tex[8]; bool has[8] = {};
    RM4 wv, wvp; RM4 wvinv;
    bool lighting = false;
};
static inline float im_cl(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
/* the lighting of a vertex (camera space), D3D7 fixed function */
static void im_light(ImDraw *D, const ImIn &in, RV P, RV N, ImV *o)
{
    ImDev *d = D->d;
    auto cv = [](vb_u32 c) { DX_D3DCOLORVALUE r; r.a = ((c >> 24) & 255) / 255.0f; r.r = ((c >> 16) & 255) / 255.0f; r.g = ((c >> 8) & 255) / 255.0f; r.b = (c & 255) / 255.0f; return r; };
    bool cvx = d->rs[141] != 0;
    auto src = [&](int state, const DX_D3DCOLORVALUE &m) {
        if (!cvx) return m;
        vb_i32 s = d->rs[state];
        if (s == 1 && in.hasd) return cv(in.diff);
        if (s == 2 && in.hass) return cv(in.spec);
        return m;
    };
    DX_D3DCOLORVALUE md = src(145, d->mat.diffuse), ms = src(146, d->mat.specular), ma = src(147, d->mat.ambient), me = src(148, d->mat.emissive);
    DX_D3DCOLORVALUE ga = cv((vb_u32)d->rs[139]);
    float ar = ga.r, ag = ga.g, ab = ga.b, dr = 0, dg = 0, db = 0, sr = 0, sg = 0, sb = 0;
    bool local = d->rs[142] != 0;
    for (auto &kv : d->lights) {
        const ImLight &L = kv.second;
        if (!L.on) continue;
        const DX_D3DLIGHT7 &l = L.l;
        RV ldir; float att = 1, spot = 1;
        if (l.dltType == 3) {                     /* directional */
            ldir = rnorm(rm_xfv(D->d->xf[1], rv(-l.direction.x, -l.direction.y, -l.direction.z)));
        } else {
            RV lp = rm_xf(D->d->xf[1], rv_of(l.position));
            RV v = lp - P;
            float dist = rlen(v);
            if (l.range > 0 && dist > l.range) continue;
            ldir = dist > 0 ? v * (1 / dist) : rv(0, 0, 1);
            float den = l.attenuation0 + l.attenuation1 * dist + l.attenuation2 * dist * dist;
            att = den > 0 ? 1 / den : 1;
            if (l.dltType == 2) {
                RV sd = rnorm(rm_xfv(D->d->xf[1], rv_of(l.direction)));
                float rho = rdot(sd, ldir * -1);
                float ct = std::cos(l.theta / 2), cp = std::cos(l.phi / 2);
                if (rho <= cp) spot = 0;
                else if (rho < ct) { float x = (rho - cp) / (ct - cp); spot = l.falloff == 1 ? x : std::pow(x, l.falloff); }
            }
        }
        float k = att * spot;
        ar += l.ambient.r * k; ag += l.ambient.g * k; ab += l.ambient.b * k;
        float nl = in.hasn ? rdot(N, ldir) : 0;
        if (nl > 0) {
            dr += l.diffuse.r * nl * k; dg += l.diffuse.g * nl * k; db += l.diffuse.b * nl * k;
            if (d->rs[29] && D->d->mat.power > 0) {          /* SPECULARENABLE */
                RV vdir = local ? rnorm(P * -1) : rv(0, 0, -1);
                RV h = rnorm(ldir + vdir);
                float nh = rdot(N, h);
                if (nh > 0) {
                    float sp = std::pow(nh, D->d->mat.power) * k;
                    sr += l.specular.r * sp; sg += l.specular.g * sp; sb += l.specular.b * sp;
                }
            }
        }
    }
    o->r = im_cl(ma.r * ar + md.r * dr + me.r) * 255; o->g = im_cl(ma.g * ag + md.g * dg + me.g) * 255;
    o->b = im_cl(ma.b * ab + md.b * db + me.b) * 255; o->a = im_cl(md.a) * 255;
    o->sr = im_cl(ms.r * sr) * 255; o->sg = im_cl(ms.g * sg) * 255; o->sb = im_cl(ms.b * sb) * 255; o->sa = 255;
}
static void im_vertex(ImDraw *D, const ImIn &in, ImV *o)
{
    ImDev *d = D->d;
    for (int i = 0; i < 8; i++) { o->tc[i][0] = i < in.ntc ? in.tc[i][0] : 0; o->tc[i][1] = i < in.ntc ? in.tc[i][1] : 0; }
    o->fog = 1;
    if (in.rhw) {                                  /* transformed and lit */
        o->x = in.p[0]; o->y = in.p[1]; o->z = in.p[2]; o->w = in.p[3] != 0 ? 1 / in.p[3] : 1;
        o->c = rv(0, 0, 0);
        vb_u32 c = in.diff, s = in.spec;
        o->a = (c >> 24) & 255; o->r = (c >> 16) & 255; o->g = (c >> 8) & 255; o->b = c & 255;
        o->sa = (s >> 24) & 255; o->sr = (s >> 16) & 255; o->sg = (s >> 8) & 255; o->sb = s & 255;
        if (!in.hass) o->sa = 255;
        o->fog = o->sa / 255.0f;
        return;
    }
    RV p = rv(in.p[0], in.p[1], in.p[2]);
    RV pc = rm_xf(D->wv, p);                     /* camera space */
    o->c = pc;
    /* clip space: p * world * view * projection (row vectors), w from the 4th column */
    const RM4 &m = D->wvp;
    float x = p.x * m.m[0][0] + p.y * m.m[1][0] + p.z * m.m[2][0] + m.m[3][0];
    float y = p.x * m.m[0][1] + p.y * m.m[1][1] + p.z * m.m[2][1] + m.m[3][1];
    float z = p.x * m.m[0][2] + p.y * m.m[1][2] + p.z * m.m[2][2] + m.m[3][2];
    float w = p.x * m.m[0][3] + p.y * m.m[1][3] + p.z * m.m[2][3] + m.m[3][3];
    o->x = x; o->y = y; o->z = z; o->w = w;          /* (the viewport after clipping) */
    if (D->lighting) {
        RV n = in.hasn ? rm_xfv(D->wvinv, in.n) : rv(0, 0, 0);
        if (in.hasn && d->rs[143]) n = rnorm(n);
        im_light(D, in, pc, n, o);
    } else {
        vb_u32 c = in.diff, s = in.spec;
        o->a = (c >> 24) & 255; o->r = (c >> 16) & 255; o->g = (c >> 8) & 255; o->b = c & 255;
        o->sa = 255; o->sr = (s >> 16) & 255; o->sg = (s >> 8) & 255; o->sb = s & 255;
        if (in.hass) o->sa = (s >> 24) & 255;
    }
}
/* clip space -> the screen of the viewport */
static void im_to_screen(ImDraw *D, ImV *v)
{
    const DX_D3DVIEWPORT7 &vp = D->d->vp;
    float iw = v->w != 0 ? 1 / v->w : 1;
    float nx = v->x * iw, ny = v->y * iw, nz = v->z * iw;
    v->x = vp.lX + (1 + nx) * vp.lWidth * 0.5f;
    v->y = vp.lY + (1 - ny) * vp.lHeight * 0.5f;
    v->z = vp.minz + nz * (vp.maxz - vp.minz);
}
static ImV im_lerp(const ImV &a, const ImV &b, float t)
{
    ImV r;
    const float *pa = &a.x, *pb = &b.x; float *pr = &r.x;
    for (size_t i = 0; i < offsetof(ImV, c) / sizeof(float); i++) pr[i] = pa[i] + (pb[i] - pa[i]) * t;
    r.c = a.c + (b.c - a.c) * t;
    return r;
}
/* the polygon inside 0 <= z <= w (near and far) of clip space */
static void im_clip(std::vector<ImV> &poly, int which)
{
    std::vector<ImV> out;
    size_t n = poly.size();
    auto d = [which](const ImV &v) { return which == 0 ? v.z : v.w - v.z; };
    for (size_t i = 0; i < n; i++) {
        const ImV &a = poly[i], &b = poly[(i + 1) % n];
        float da = d(a), db = d(b);
        if (da >= 0) out.push_back(a);
        if ((da >= 0) != (db >= 0)) out.push_back(im_lerp(a, b, da / (da - db)));
    }
    poly.swap(out);
}

/* the blend factor of the source or the destination (bytes) */
static void im_factor8(vb_i32 f, const int s[4], const int dst[4], int o[4], bool src)
{
    (void)src;
    switch (f) {
    case 1: o[0] = o[1] = o[2] = o[3] = 0; break;
    case 3: for (int i = 0; i < 4; i++) o[i] = s[i]; break;
    case 4: for (int i = 0; i < 4; i++) o[i] = 255 - s[i]; break;
    case 5: o[0] = o[1] = o[2] = o[3] = s[3]; break;
    case 6: o[0] = o[1] = o[2] = o[3] = 255 - s[3]; break;
    case 7: o[0] = o[1] = o[2] = o[3] = dst[3]; break;
    case 8: o[0] = o[1] = o[2] = o[3] = 255 - dst[3]; break;
    case 9: for (int i = 0; i < 4; i++) o[i] = dst[i]; break;
    case 10: for (int i = 0; i < 4; i++) o[i] = 255 - dst[i]; break;
    case 11: { int f2 = std::min(s[3], 255 - dst[3]); o[0] = o[1] = o[2] = f2; o[3] = 255; break; }
    default: o[0] = o[1] = o[2] = o[3] = 255;
    }
}
static bool im_cmp(vb_i32 fn, float a, float b)
{
    switch (fn) {
    case 1: return false; case 2: return a < b; case 3: return a == b; case 4: return a <= b;
    case 5: return a > b; case 6: return a != b; case 7: return a >= b; default: return true;
    }
}
static inline float im_lerp8(float x, float y, float a) { int al = (int)a; return (float)(((int)x * al + (int)y * (256 - al)) >> 8); }
/* the texture stages: the color and the alpha of a pixel (0..255) */
static void im_stages(ImDraw *D, float diff[4], const float spec[3], const float tc[8][2], float out[4], bool *kill)
{
    ImDev *d = D->d;
    float cur[4] = { diff[0], diff[1], diff[2], diff[3] };
    vb_u32 tf = (vb_u32)d->rs[60];
    float tfac[4] = { (float)((tf >> 16) & 255), (float)((tf >> 8) & 255), (float)(tf & 255), (float)((tf >> 24) & 255) };
    for (int st = 0; st < 8; st++) {
        vb_i32 cop = d->tss[st][1];
        if (cop == 1) break;                      /* DISABLE */
        float tx[4] = { 255, 255, 255, 255 };
        bool hastex = D->has[st];
        if (!hastex && ((d->tss[st][2] & 0xF) == 2 || (d->tss[st][3] & 0xF) == 2)) {
            if (st == 0) continue;                /* a stage without its texture: the color goes on as it is (RGB device) */
            break;
        }
        if (hastex) {
            int ci = d->tss[st][11] & 7;
            bool key;
            vb_u32 t = im_texel(&D->tex[st], tc[ci][0], tc[ci][1], d->tss[st][13], d->tss[st][14], d->tss[st][16] == 2, &key);
            if (key && d->rs[41]) { *kill = true; return; }   /* COLORKEYENABLE: the key of the texture */
            tx[0] = (float)((t >> 16) & 255); tx[1] = (float)((t >> 8) & 255); tx[2] = (float)(t & 255); tx[3] = (float)((t >> 24) & 255);
        }
        auto arg = [&](vb_i32 a, int ch) -> float {
            float v;
            switch (a & 0xF) {
            case 0: v = diff[ch]; break;          /* DIFFUSE */
            case 2: v = hastex ? tx[ch] : cur[ch]; break;   /* TEXTURE (none: as CURRENT) */
            case 3: v = tfac[ch]; break;
            case 4: v = ch < 3 ? spec[ch] : 255; break;
            default: v = cur[ch];                 /* CURRENT */
            }
            if (a & 0x10) v = 255 - v;            /* COMPLEMENT */
            if ((a & 0x20) && ch < 3) {           /* ALPHAREPLICATE */
                float al;
                switch (a & 0xF) { case 0: al = diff[3]; break; case 2: al = hastex ? tx[3] : cur[3]; break; case 3: al = tfac[3]; break; default: al = cur[3]; }
                v = (a & 0x10) ? 255 - al : al;
            }
            return v;
        };
        auto op = [&](vb_i32 o, vb_i32 a1, vb_i32 a2, int ch) -> float {
            float x = arg(a1, ch), y = arg(a2, ch);
            switch (o) {
            case 2: return x;                                          /* SELECTARG1 */
            case 3: return y;
            /* the products in bytes, >> 8 (VB6 oracle rd22: FF * F0 = EF) */
            case 4: return (float)(((int)x * (int)y) >> 8);             /* MODULATE */
            case 5: return std::min(255.0f, (float)(((int)x * (int)y) >> 7));
            case 6: return std::min(255.0f, (float)(((int)x * (int)y) >> 6));
            case 7: return std::min(255.0f, x + y);                    /* ADD */
            case 8: return std::max(0.0f, std::min(255.0f, x + y - 128));
            case 9: return std::max(0.0f, std::min(255.0f, 2 * (x + y - 128)));
            case 10: return std::max(0.0f, x - y);
            case 11: return std::min(255.0f, x + y - (float)(((int)x * (int)y) >> 8));
            /* the BLEND* ops in bytes: (x a + y (256 - a)) >> 8 (VB6 oracle rd22) */
            case 12: return im_lerp8(x, y, diff[3]);
            case 13: return im_lerp8(x, y, hastex ? tx[3] : 255);
            case 14: return im_lerp8(x, y, tfac[3]);
            case 15: { int al = hastex ? (int)tx[3] : 255; return std::min(255.0f, x + (float)(((int)y * (256 - al)) >> 8)); }
            case 16: return im_lerp8(x, y, cur[3]);
            default: return (float)(((int)x * (int)y) >> 8);
            }
        };
        float nc[4];
        for (int ch = 0; ch < 3; ch++) nc[ch] = op(cop, d->tss[st][2], d->tss[st][3], ch);
        vb_i32 aop = d->tss[st][4];
        nc[3] = aop == 1 ? cur[3] : op(aop, d->tss[st][5], d->tss[st][6], 3);
        for (int ch = 0; ch < 4; ch++) cur[ch] = nc[ch];
    }
    for (int ch = 0; ch < 4; ch++) out[ch] = cur[ch];
}
/* the spans of a triangle as the RGB device walks its edges (VB6 oracle rd20, 0 pixels apart): the x of an edge at
   the first scanline (ceil of the top y) in 16.16 (floored), stepped by the slope truncated to 1/65536; the pixels
   of a scanline from ceil(left) up to ceil(right) (not it) */
struct ImSpan { int y, xl, xr; };
static void im_spans(const ImV *a, const ImV *b, const ImV *c, std::vector<ImSpan> *out, int ylo, int yhi)
{
    const ImV *v[3] = { a, b, c };
    std::sort(v, v + 3, [](const ImV *p, const ImV *q) { return p->y < q->y || (p->y == q->y && p->x < q->x); });
    double x0 = v[0]->x, y0 = v[0]->y, x1 = v[1]->x, y1 = v[1]->y, x2 = v[2]->x, y2 = v[2]->y;
    if (!(y2 > y0)) return;
    /* (no x / y clipping of the vertices: coordinates out of all reason - w near 0, NaN - draw nothing; only the
       rows of the target are walked, the edges computed at its first row: the DX7 SDK drawprims sample) */
    for (double q : { x0, y0, x1, y1, x2, y2 }) if (!std::isfinite(q) || std::fabs(q) > 1e9) return;
    double cy0 = std::max(std::ceil(y0), (double)ylo), cy2 = std::min(std::ceil(y2), (double)yhi);
    if (!(cy2 > cy0)) return;
    int yt = (int)cy0, yb = (int)cy2, ym = (int)std::min(std::max(std::ceil(y1), cy0), cy2);
    auto walk = [](double xa, double ya, double xb, double yb2, int ys, int ye, std::vector<int64_t> &o, int base) {
        if (yb2 == ya) return;
        double s = (xb - xa) / (yb2 - ya);
        int64_t X = (int64_t)std::floor((xa + (ys - ya) * s) * 65536.0), st = (int64_t)std::trunc(s * 65536.0);
        for (int y = ys; y < ye; y++) { o[(size_t)(y - base)] = X; X += st; }
    };
    std::vector<int64_t> lo((size_t)(yb - yt), INT64_MIN), sh((size_t)(yb - yt), INT64_MIN);
    walk(x0, y0, x2, y2, yt, yb, lo, yt);
    walk(x0, y0, x1, y1, yt, ym, sh, yt);
    walk(x1, y1, x2, y2, ym, yb, sh, yt);
    auto ceil16 = [](int64_t X) { return (int)(-((-X) >> 16)); };
    for (int y = yt; y < yb; y++) {
        int64_t p = lo[(size_t)(y - yt)], q = sh[(size_t)(y - yt)];
        if (p == INT64_MIN || q == INT64_MIN) continue;
        if (p > q) std::swap(p, q);
        int xl = ceil16(p), xr = ceil16(q);
        if (xr > xl) out->push_back(ImSpan{ y, xl, xr });
    }
}
/* one triangle of screen vertices */
static void im_raster(ImDraw *D, const ImV &a0, const ImV &b0, const ImV &c0, bool flat)
{
    ImDev *d = D->d;
    ImTarget &t = D->t;
    const ImV *a = &a0, *b = &b0, *c = &c0;
    float area = rm_edge(a->x, a->y, b->x, b->y, c->x, c->y);
    if (area == 0) return;
    if (area < 0) { std::swap(b, c); area = -area; }
    std::vector<ImSpan> spans;
    im_spans(a, b, c, &spans, t.cy0, t.cy1);
    if (spans.empty()) return;
    float inv = 1.0f / area;
    float ia = 1 / a->w, ib = 1 / b->w, ic = 1 / c->w;
    bool persp = d->rs[4] != 0;
    bool zon = d->rs[7] != 0 && t.z, zwr = d->rs[14] != 0;
    vb_i32 zf = d->rs[23];
    bool ablend = d->rs[27] != 0, atest = d->rs[15] != 0, spec = d->rs[29] != 0, fogon = d->rs[28] != 0;
    float aref = (float)(d->rs[24] & 255);
    vb_u32 fogc = (vb_u32)d->rs[34];
    bool anytex = false;
    for (int i = 0; i < 8 && d->tss[i][1] != 1; i++) if (D->has[i]) anytex = true;
    /* the colors across a span as the RGB device steps them (VB6 oracle rd20: 0 pixels apart): 8.8 fixed point,
       the value of the first pixel of the span floored to 1/256, the step per pixel truncated to 1/256 */
    const int NI = 8;                             /* r g b a sr sg sb fog */
    auto iv = [&](const ImV *v, int k) -> float { switch (k) { case 0: return v->r; case 1: return v->g; case 2: return v->b; case 3: return v->a; case 4: return v->sr; case 5: return v->sg; case 6: return v->sb; default: return v->fog * 255.0f; } };
    float step[NI];
    {
        float g0 = rm_edge(b->x, b->y, c->x, c->y, 1, 0) - rm_edge(b->x, b->y, c->x, c->y, 0, 0);
        float g1 = rm_edge(c->x, c->y, a->x, a->y, 1, 0) - rm_edge(c->x, c->y, a->x, a->y, 0, 0);
        float g2 = rm_edge(a->x, a->y, b->x, b->y, 1, 0) - rm_edge(a->x, a->y, b->x, b->y, 0, 0);
        for (int k = 0; k < NI; k++) step[k] = std::trunc((iv(a, k) * g0 + iv(b, k) * g1 + iv(c, k) * g2) * inv * 256.0f) / 256.0f;
    }
    for (const ImSpan &S : spans) {
        int y = S.y;
        if (y < t.cy0 || y >= t.cy1) continue;
        double py = y;
        int xs = S.xl;                            /* the first pixel of the span: its colors */
        float base[NI];
        {
            double w0 = rm_edge(b->x, b->y, c->x, c->y, (float)xs, (float)py), w1 = rm_edge(c->x, c->y, a->x, a->y, (float)xs, (float)py);
            double l0 = w0 / area, l1 = w1 / area, l2 = 1 - l0 - l1;
            for (int k = 0; k < NI; k++) base[k] = (float)(std::floor((iv(a, k) * l0 + iv(b, k) * l1 + iv(c, k) * l2) * 256.0 + 1e-4) / 256.0);
        }
        for (int x = std::max(S.xl, t.cx0); x < std::min(S.xr, t.cx1); x++) {
            float px = (float)x;
            float w0 = rm_edge(b->x, b->y, c->x, c->y, px, (float)py), w1 = rm_edge(c->x, c->y, a->x, a->y, px, (float)py), w2 = rm_edge(a->x, a->y, b->x, b->y, px, (float)py);
            float l0 = w0 * inv, l1 = w1 * inv, l2 = w2 * inv;
            float z = a->z * l0 + b->z * l1 + c->z * l2;
            size_t zi = (size_t)y * t.w + x;
            if (zon && !im_cmp(zf, z, t.z[zi])) continue;
            float col[4], sp[3], fogv;
            if (flat) {
                col[0] = a0.r; col[1] = a0.g; col[2] = a0.b; col[3] = a0.a; sp[0] = a0.sr; sp[1] = a0.sg; sp[2] = a0.sb; fogv = a0.fog;
            } else {
                float it[NI];
                if (d->hw)
                    for (int k = 0; k < NI; k++) { it[k] = std::nearbyint(iv(a, k) * l0 + iv(b, k) * l1 + iv(c, k) * l2); if (it[k] < 0) it[k] = 0; if (it[k] > 255) it[k] = 255; }
                else
                    for (int k = 0; k < NI; k++) { it[k] = std::floor(base[k] + step[k] * (x - xs) + 1e-5f); if (it[k] < 0) it[k] = 0; if (it[k] > 255) it[k] = 255; }
                col[0] = it[0]; col[1] = it[1]; col[2] = it[2]; col[3] = it[3]; sp[0] = it[4]; sp[1] = it[5]; sp[2] = it[6]; fogv = it[7] / 255.0f;
            }
            float tc[8][2];
            if (anytex || d->psfn) {
                /* in double: the texel edges are decided a hair below the exact value (im_tix) */
                double d0 = (double)w0 / area, d1 = (double)w1 / area, d2 = 1 - d0 - d1;
                double q = persp ? ia * d0 + ib * d1 + ic * d2 : 1;
                for (int i = 0; i < 8; i++)
                    for (int j = 0; j < 2; j++)
                        tc[i][j] = (float)(persp ? (a->tc[i][j] * ia * d0 + b->tc[i][j] * ib * d1 + c->tc[i][j] * ic * d2) / q
                                                 : a->tc[i][j] * d0 + b->tc[i][j] * d1 + c->tc[i][j] * d2);
            }
            float out[4];
            bool kill = false;
            if (d->psfn) d->psfn(d->ps, D, col, sp, tc, out, &kill); else im_stages(D, col, sp, tc, out, &kill);
            if (kill) continue;
            if (spec) for (int k = 0; k < 3; k++) out[k] = std::min(255.0f, out[k] + sp[k]);
            if (atest && !im_cmp(d->rs[25], (float)rm_byte(out[3]), aref)) continue;
            int ir = rm_byte(out[0]), ig = rm_byte(out[1]), ib2 = rm_byte(out[2]), ia2 = rm_byte(out[3]);
            if (fogon) {
                int f8 = (int)(fogv * 255.0f + 0.5f);
                ir = (ir * f8 + (int)((fogc >> 16) & 255) * (255 - f8)) >> 8; ig = (ig * f8 + (int)((fogc >> 8) & 255) * (255 - f8)) >> 8;
                ib2 = (ib2 * f8 + (int)(fogc & 255) * (255 - f8)) >> 8;
            }
            if (ablend) {                         /* (s * fs + d * fd) >> 8, the factors bytes, ONE 255 (VB6 oracle rd20) */
                vb_u32 dv = t.get(x, y);
                int sv[4] = { ir, ig, ib2, ia2 }, dc[4] = { (int)((dv >> 16) & 255), (int)((dv >> 8) & 255), (int)(dv & 255), 255 };
                int fs[4], fd[4];
                im_factor8(d->rs[19], sv, dc, fs, true); im_factor8(d->rs[20], sv, dc, fd, false);
                if (d->rs[19] == 12) { for (int k = 0; k < 4; k++) { fs[k] = sv[3]; fd[k] = 255 - sv[3]; } }
                if (d->rs[19] == 13) { for (int k = 0; k < 4; k++) { fs[k] = 255 - sv[3]; fd[k] = sv[3]; } }
                ir = std::min(255, (sv[0] * fs[0] + dc[0] * fd[0]) >> 8); ig = std::min(255, (sv[1] * fs[1] + dc[1] * fd[1]) >> 8);
                ib2 = std::min(255, (sv[2] * fs[2] + dc[2] * fd[2]) >> 8);
            }
            t.put(x, y, (vb_u32)(ir << 16 | ig << 8 | ib2));
            if (zon && zwr) t.z[zi] = z;
        }
    }
}
static void im_line(ImDraw *D, const ImV &a, const ImV &b)
{
    ImTarget &t = D->t;
    ImDev *d = D->d;
    bool zon = d->rs[7] != 0 && t.z, zwr = d->rs[14] != 0;
    auto put = [&](int x, int y, float z, float u) {
        size_t zi = (size_t)y * t.w + x;
        if (zon && !im_cmp(d->rs[23], z, t.z[zi])) return;
        float col[4], sp[3];
        bool g = d->rs[9] != 1;
        for (int k = 0; k < 4; k++) col[k] = g ? (&a.r)[k] + ((&b.r)[k] - (&a.r)[k]) * u : (&a.r)[k];
        for (int k = 0; k < 4; k++) col[k] = std::floor(col[k] + 1e-3f);
        for (int k = 0; k < 3; k++) sp[k] = g ? (&a.sr)[k] + ((&b.sr)[k] - (&a.sr)[k]) * u : (&a.sr)[k];
        float tc[8][2];
        for (int i = 0; i < 8; i++) for (int j = 0; j < 2; j++) tc[i][j] = a.tc[i][j] + (b.tc[i][j] - a.tc[i][j]) * u;
        float out[4]; bool kill = false;
        if (d->psfn) d->psfn(d->ps, D, col, sp, tc, out, &kill); else im_stages(D, col, sp, tc, out, &kill);
        if (kill) return;
        t.put(x, y, (vb_u32)(rm_byte(out[0]) << 16 | rm_byte(out[1]) << 8 | rm_byte(out[2])));
        if (zon && zwr) t.z[zi] = z;
    };
    if (a.x == b.x && a.y == b.y) {
        int x = (int)std::floor(a.x + 0.5f), y = (int)std::floor(a.y + 0.5f);
        if (x >= t.cx0 && x < t.cx1 && y >= t.cy0 && y < t.cy1) put(x, y, a.z, 0);
        return;
    }
    int x0 = (int)std::floor(std::min(a.x, b.x)) - 1, x1 = (int)std::ceil(std::max(a.x, b.x)) + 1;
    int y0 = (int)std::floor(std::min(a.y, b.y)) - 1, y1 = (int)std::ceil(std::max(a.y, b.y)) + 1;
    x0 = std::max(x0, t.cx0); x1 = std::min(x1, t.cx1 - 1); y0 = std::max(y0, t.cy0); y1 = std::min(y1, t.cy1 - 1);
    bool xmaj = std::fabs(b.x - a.x) >= std::fabs(b.y - a.y);
    for (int i = xmaj ? x0 : y0; i <= (xmaj ? x1 : y1); i++) {
        float u = xmaj ? (i - a.x) / (b.x - a.x) : (i - a.y) / (b.y - a.y);
        float m = xmaj ? a.y + (b.y - a.y) * u : a.x + (b.x - a.x) * u;
        int c = (int)std::floor(m + 0.5f);
        for (int j = c - 1; j <= c + 1; j++) {
            int x = xmaj ? i : j, y = xmaj ? j : i;
            if (x < t.cx0 || x > t.cx1 - 1 || y < t.cy0 || y > t.cy1 - 1) continue;
            float s0, s1;
            rm_diamond_clip(a.x, a.y, b.x, b.y, x, y, &s0, &s1);
            if (s0 >= s1 || rm_in_diamond(b.x, b.y, x, y)) continue;
            put(x, y, a.z + (b.z - a.z) * s0, s0);
        }
    }
}
static void im_point(ImDraw *D, const ImV &a) { im_line(D, a, a); }

static bool im_draw_setup(ImDraw *D, ImDev *d)
{
    D->d = d;
    if (!im_target(d, &D->t)) return false;
    for (int i = 0; i < 8; i++) D->has[i] = d->tex[i] && im_tex_of(d->tex[i], &D->tex[i]);
    D->wv = rm_mul(d->xf[0], d->xf[1]);
    D->wvp = rm_mul(D->wv, d->xf[2]);
    RM4 inv = rm_inv(D->wv), tr;
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) tr.m[i][j] = inv.m[j][i];
    D->wvinv = tr;
    D->lighting = d->rs[137] != 0;
    return true;
}
/* a triangle of processed vertices: culling, clipping, the screen, the fill mode */
static void im_tri(ImDraw *D, ImV a, ImV b, ImV c, bool tl)
{
    ImDev *d = D->d;
    std::vector<ImV> poly = { a, b, c };
    if (!tl) {
        if (d->rs[136]) { im_clip(poly, 0); if (poly.size() < 3) return; im_clip(poly, 1); if (poly.size() < 3) return; }
        for (auto &v : poly) im_to_screen(D, &v);
    }
    /* the culling of the screen triangle: clockwise or counterclockwise */
    float ar = rm_edge(poly[0].x, poly[0].y, poly[1].x, poly[1].y, poly[2].x, poly[2].y);
    vb_i32 cull = d->rs[22];
    if (cull == 3 && ar < 0) return;              /* CCW: the counterclockwise ones (on the screen, y down) */
    if (cull == 2 && ar > 0) return;
    bool flat = d->rs[9] == 1;
    if (flat) for (auto &v : poly) { v.r = poly[0].r; v.g = poly[0].g; v.b = poly[0].b; v.a = poly[0].a; v.sr = poly[0].sr; v.sg = poly[0].sg; v.sb = poly[0].sb; }
    vb_i32 fill = d->rs[8];
    if (fill == 1) { for (auto &v : poly) im_point(D, v); return; }
    if (fill == 2) { for (size_t i = 0; i < poly.size(); i++) im_line(D, poly[i], poly[(i + 1) % poly.size()]); return; }
    for (size_t i = 1; i + 1 < poly.size(); i++) im_raster(D, poly[0], poly[i], poly[i + 1], flat);
}
static void im_seg(ImDraw *D, ImV a, ImV b, bool tl)
{
    ImDev *d = D->d;
    if (!tl) {
        if (d->rs[136]) {
            for (int k = 0; k < 2; k++) {
                auto dd = [k](const ImV &v) { return k == 0 ? v.z : v.w - v.z; };
                float da = dd(a), db = dd(b);
                if (da < 0 && db < 0) return;
                if (da < 0) a = im_lerp(a, b, da / (da - db));
                else if (db < 0) b = im_lerp(a, b, da / (da - db));
            }
        }
        im_to_screen(D, &a); im_to_screen(D, &b);
    }
    if (d->rs[9] == 1) { b.r = a.r; b.g = a.g; b.b = a.b; b.a = a.a; }
    im_line(D, a, b);
}
static DXHR im_prims_pv(ImDraw *Dp, vb_i32 pt, const std::vector<ImV> &pv, const std::vector<int> *idx, bool tl);
static DXHR im_prims(ImDev *d, vb_i32 pt, vb_i32 fvf, const vb_u8 *verts, vb_i32 nv, const std::vector<int> *idx)
{
    int vs = im_fvf_size(fvf);
    if (!vs) return D3DERR_INVALIDVERTEXTYPE;
    if (pt < 1 || pt > 6) return D3DERR_INVALIDPRIMITIVETYPE;
    ImDraw D;
    if (!im_draw_setup(&D, d)) return DX_OK;
    bool tl = (fvf & 0xE) == 4;
    std::vector<ImV> pv((size_t)std::max(0, nv));
    for (vb_i32 i = 0; i < nv; i++) { ImIn in; im_read_vertex(verts + (size_t)i * vs, fvf, &in); im_vertex(&D, in, &pv[(size_t)i]); }
    return im_prims_pv(&D, pt, pv, idx, tl);
}
/* the primitives of processed vertices: in clip space (a vertex shader of Direct3D 8: tl false) or on the screen */
static DXHR im_prims_pv(ImDraw *Dp, vb_i32 pt, const std::vector<ImV> &pv, const std::vector<int> *idx, bool tl)
{
    ImDraw &D = *Dp;
    ImDev *d = D.d;
    vb_i32 nv = (vb_i32)pv.size();
    int n = idx ? (int)idx->size() : nv;
    auto V = [&](int i) -> const ImV & { int k = idx ? (*idx)[(size_t)i] : i; if (k < 0 || k >= nv) k = 0; return pv[(size_t)k]; };
    switch (pt) {
    case 1:
        for (int i = 0; i < n; i++) { ImV a = V(i); if (!tl) { if (d->rs[136] && (a.z < 0 || a.z > a.w)) continue; im_to_screen(&D, &a); } im_point(&D, a); }
        break;
    case 2: for (int i = 0; i + 1 < n; i += 2) im_seg(&D, V(i), V(i + 1), tl); break;
    case 3: for (int i = 0; i + 1 < n; i++) im_seg(&D, V(i), V(i + 1), tl); break;
    case 4: for (int i = 0; i + 2 < n; i += 3) im_tri(&D, V(i), V(i + 1), V(i + 2), tl); break;
    case 5:
        for (int i = 0; i + 2 < n; i++) {
            if (i & 1) im_tri(&D, V(i + 1), V(i), V(i + 2), tl);   /* (the odd ones the other way round, the first vertex first for flat: the one D3D takes) */
            else im_tri(&D, V(i), V(i + 1), V(i + 2), tl);
        }
        break;
    case 6: for (int i = 1; i + 1 < n; i++) im_tri(&D, V(0), V(i), V(i + 1), tl); break;
    }
    return DX_OK;
}

/* ---------------------------------------------------------------- DirectDraw7.GetDirect3D, Direct3D7 */
DXM(DirectDraw7, GetDirect3D)(dxif *self, dxif **retV)
{
    *retV = nullptr;
    if (!dx_impl<DxDraw>(self)) return DDERR_INVALIDOBJECT;
    ImD3D *o = new ImD3D;
    o->dd = self; dx_keep(self);
    *retV = dx_new("Direct3D7", o);
    return *retV ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3D7, GetDirectDraw)(dxif *self, dxif **retV)
{
    ImD3D *o = dx_impl<ImD3D>(self);
    *retV = o ? o->dd : nullptr;
    if (*retV) dx_keep(*retV);
    return o ? DX_OK : DDERR_INVALIDOBJECT;
}
DXM(Direct3D7, GetDevicesEnum)(dxif *self, dxif **retV)
{
    (void)self;
    *retV = dx_new("Direct3DEnumDevices", new ImEnumDev);
    return DX_OK;
}
/* the devices of the VM's Windows 7 (oracle rd20): the software one, and the hardware one */
static const char *const im_devnames[2][3] = {
    { "RGB Emulation", "IID_IDirect3DRGBDevice", "Microsoft Direct3D RGB Software Emulation" },
    { "Direct3D HAL", "IID_IDirect3DHALDevice", "Microsoft Direct3D Hardware acceleration through Direct3D HAL" } };
DXM(Direct3DEnumDevices, GetCount)(dxif *self, vb_i32 *count) { (void)self; *count = 2; return DX_OK; }
static DXHR im_enum_str(vb_i32 i, int k, vb_wchar **out)
{
    *out = nullptr;
    if (i < 1 || i > 2) return DXE_INVALIDARG;
    *out = dx_bstr(QString::fromLatin1(im_devnames[i - 1][k]));
    return DX_OK;
}
DXM(Direct3DEnumDevices, GetName)(dxif *self, vb_i32 index, vb_wchar **r) { (void)self; return im_enum_str(index, 0, r); }
DXM(Direct3DEnumDevices, GetGuid)(dxif *self, vb_i32 index, vb_wchar **r) { (void)self; return im_enum_str(index, 1, r); }
DXM(Direct3DEnumDevices, GetDescription)(dxif *self, vb_i32 index, vb_wchar **r) { (void)self; return im_enum_str(index, 2, r); }
static void im_caps(DX_D3DDEVICEDESC7 *c, bool hal)
{
    memset(c, 0, sizeof *c);
    c->lDevCaps = 0x551;                          /* (oracle rd20, the RGB device) */
    (void)hal;
    for (DX_D3DPRIMCAPS *p : { &c->dpcLineCaps, &c->dpcTriCaps }) {
        p->lSize = 56;
        p->lMiscCaps = 0x72; p->lRasterCaps = 0x3001B3; p->lZCmpCaps = 0xFF; p->lSrcBlendCaps = 0x1FFF; p->lDestBlendCaps = 0x1FFF;
        p->lAlphaCmpCaps = 0xFF; p->lShadeCaps = 0x1C2108; p->lTextureCaps = 0x47; p->lTextureFilterCaps = 0x3033F;
        p->lTextureAddressCaps = 0xF;
    }
    c->lDeviceRenderBitDepth = 0xD00; c->lDeviceZBufferBitDepth = 0x400;
    c->lMinTextureWidth = c->lMinTextureHeight = 1; c->lMaxTextureWidth = c->lMaxTextureHeight = 1024;
    c->lMaxTextureRepeat = 32768; c->lMaxTextureAspectRatio = 1024;
    c->dvGuardBandLeft = c->dvGuardBandTop = -2048; c->dvGuardBandRight = c->dvGuardBandBottom = 2047;
    c->lStencilCaps = 0xFF; c->lFVFCaps = 8; c->lTextureOpCaps = 0x3FFFF;
    c->nMaxTextureBlendStages = 8; c->nMaxSimultaneousTextures = 8; c->lMaxActiveLights = -1;
    c->dvMaxVertexW = 1e10f; c->nMaxUserClipPlanes = 6; c->nMaxVertexBlendMatrices = 4; c->lVertexProcessingCaps = 0x3B;
}
DXM(Direct3DEnumDevices, GetDesc)(dxif *self, vb_i32 index, DX_D3DDEVICEDESC7 *d)
{
    (void)self;
    if (index < 1 || index > 2) return DXE_INVALIDARG;
    im_caps(d, index == 2);
    return DX_OK;
}
DXM(Direct3D7, GetEnumZBufferFormats)(dxif *self, vb_wchar *guid, dxif **retV)
{
    (void)self; (void)guid;
    ImEnumPF *e = new ImEnumPF;
    for (int bits : { 16, 32 }) {                 /* (the RGB device: 16 bits, 24 and 8 of stencil; oracle rd21) */
        DX_DDPIXELFORMAT p{};
        p.lSize = 32; p.lFlags = DDPF_ZBUFFER | (bits == 32 ? 0x4000 : 0); p.lRGBBitCount = bits; p.lZBufferBitDepth = bits;
        p.lZBitMask = bits == 32 ? (vb_i32)0xFFFFFF00u : 0xFFFF;
        if (bits == 32) p.lStencilBitDepth = 8;
        e->pf.push_back(p);
    }
    *retV = dx_new("Direct3DEnumPixelFormats", e);
    return DX_OK;
}
DXM(Direct3DEnumPixelFormats, GetCount)(dxif *self, vb_i32 *count) { ImEnumPF *e = dx_impl<ImEnumPF>(self); *count = e ? (vb_i32)e->pf.size() : 0; return DX_OK; }
DXM(Direct3DEnumPixelFormats, GetItem)(dxif *self, vb_i32 index, DX_DDPIXELFORMAT *pf)
{
    ImEnumPF *e = dx_impl<ImEnumPF>(self);
    if (!e || index < 1 || index > (vb_i32)e->pf.size()) return DXE_INVALIDARG;
    *pf = e->pf[(size_t)index - 1];
    return DX_OK;
}
DXM(Direct3D7, EvictManagedTextures)(dxif *self) { (void)self; return DX_OK; }
DXM(Direct3D7, CreateDevice)(dxif *self, vb_wchar *guid, dxif *surf, dxif **ret)
{
    *ret = nullptr;
    ImD3D *o = dx_impl<ImD3D>(self);
    DxSurf *s = dx_impl<DxSurf>(surf);
    if (!o || !s) return DXE_INVALIDARG;
    QString g = dx_str(guid);
    bool known = false;
    for (auto &n : im_devnames) if (!g.compare(QLatin1String(n[1]), Qt::CaseInsensitive)) known = true;
    if (!g.compare("IID_IDirect3DTnLHalDevice", Qt::CaseInsensitive) || !g.compare("IID_IDirect3DRefDevice", Qt::CaseInsensitive) ||
        !g.compare("IID_IDirect3DMMXDevice", Qt::CaseInsensitive)) known = true;
    if (!known) return DXE_INVALIDARG;
    ImDev *d = new ImDev;
    d->d3d = self; dx_keep(self);
    d->target = surf; dx_keep(surf);
    d->guid = g;
    im_default_states(d->rs, d->tss, s->zbuf != nullptr);
    for (auto &m : d->xf) m = rm_id();
    d->vp.lX = 0; d->vp.lY = 0; d->vp.lWidth = s->w; d->vp.lHeight = s->h; d->vp.minz = 0; d->vp.maxz = 1;
    *ret = dx_new("Direct3DDevice7", d);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(Direct3D7, CreateVertexBuffer)(dxif *self, DX_D3DVERTEXBUFFERDESC *desc, vb_i32 flags, dxif **f)
{
    (void)self; (void)flags;
    *f = nullptr;
    int vs = im_fvf_size(desc->lFVF);
    if (!vs || desc->lNumVertices <= 0) return DXE_INVALIDARG;
    ImVB *v = new ImVB;
    v->d = *desc; v->d.lSize = 16; v->vsize = vs;
    v->mem.assign((size_t)vs * desc->lNumVertices, 0);
    *f = dx_new("Direct3DVertexBuffer7", v);
    return DX_OK;
}

/* ---------------------------------------------------------------- Direct3DDevice7 */
#define IMD(self) ImDev *d = im_dev(self); if (!d) return DDERR_INVALIDOBJECT
DXM(Direct3DDevice7, GetDirect3D)(dxif *self, dxif **r) { IMD(self); *r = d->d3d; dx_keep(d->d3d); return DX_OK; }
DXM(Direct3DDevice7, GetDeviceGuid)(dxif *self, vb_wchar **r)
{
    IMD(self);
    QString g = d->guid;
    for (auto &n : im_devnames) if (!g.compare(QLatin1String(n[1]), Qt::CaseInsensitive)) g = QLatin1String(n[1]);
    *r = dx_bstr(g);
    return DX_OK;
}
DXM(Direct3DDevice7, GetCaps)(dxif *self, DX_D3DDEVICEDESC7 *c) { IMD(self); im_caps(c, false); return DX_OK; }
DXM(Direct3DDevice7, BeginScene)(dxif *self) { IMD(self); if (d->scene) return D3DERR_SCENE_IN_SCENE; d->scene = true; return DX_OK; }
static void im_present(ImDev *d)
{
    DxSurf *s = dx_impl<DxSurf>(d->target);
    if (s && s->primary) dx_present_windowed(s, QRect(0, 0, s->w, s->h));
}
DXM(Direct3DDevice7, EndScene)(dxif *self) { IMD(self); if (!d->scene) return D3DERR_SCENE_NOT_IN_SCENE; d->scene = false; im_present(d); return DX_OK; }
DXM(Direct3DDevice7, Clear)(dxif *self, vb_i32 count, vbvar *recs, vb_i32 flags, vb_i32 color, float z, vb_i32 stencil)
{
    (void)stencil;
    IMD(self);
    ImTarget t;
    if (!im_target(d, &t)) return DX_OK;
    if ((flags & 2) && !t.z) return D3DERR_ZBUFFER_NOTPRESENT;
    std::vector<DX_D3DRECT> rs;
    vbarr *a = rm_varr(recs);
    for (vb_i32 i = 0; i < count; i++) { DX_D3DRECT r{}; if (rm_aget(a, i, &r)) rs.push_back(r); }
    /* dx7vb always hands over the array, so a count of 0 clears nothing (VB6 oracle rd21); the rectangles are clipped
       to the viewport */
    int vx0 = d->vp.lX, vy0 = d->vp.lY, vx1 = d->vp.lX + d->vp.lWidth, vy1 = d->vp.lY + d->vp.lHeight;
    for (auto &r : rs) { r.x1 = std::max(r.x1, vx0); r.y1 = std::max(r.y1, vy0); r.x2 = std::min(r.x2, vx1); r.y2 = std::min(r.y2, vy1); }
    vb_u32 rgb = (vb_u32)color & 0xFFFFFF;
    for (auto &r : rs) {
        int x0 = std::max({ 0, r.x1, t.cx0 }), y0 = std::max({ 0, r.y1, t.cy0 }), x1 = std::min({ t.w, r.x2, t.cx1 }), y1 = std::min({ t.h, r.y2, t.cy1 });
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) {
                if (flags & 1) t.put(x, y, rgb);
                if ((flags & 2) && t.z) t.z[(size_t)y * t.w + x] = z;
            }
    }
    return DX_OK;
}
DXM(Direct3DDevice7, SetRenderState)(dxif *self, vb_i32 state, vb_i32 v)
{
    IMD(self);
    if (state < 0 || state > 255) return DXE_INVALIDARG;
    d->rs[state] = v;
    if (d->recording) d->rec.rs[state] = v;
    return DX_OK;
}
DXM(Direct3DDevice7, GetRenderState)(dxif *self, vb_i32 state, vb_i32 *v) { IMD(self); if (state < 0 || state > 255) return DXE_INVALIDARG; *v = d->rs[state]; return DX_OK; }
DXM(Direct3DDevice7, SetRenderStateSingle)(dxif *self, vb_i32 state, float val) { vb_i32 v; memcpy(&v, &val, 4); return dxm_Direct3DDevice7_SetRenderState(self, state, v); }
DXM(Direct3DDevice7, GetRenderStateSingle)(dxif *self, vb_i32 state, float *val) { vb_i32 v = 0; DXHR hr = dxm_Direct3DDevice7_GetRenderState(self, state, &v); memcpy(val, &v, 4); return hr; }
DXM(Direct3DDevice7, SetTextureStageState)(dxif *self, vb_i32 st, vb_i32 state, vb_i32 v)
{
    IMD(self);
    if (st < 0 || st > 7 || state < 0 || state > 31) return DXE_INVALIDARG;
    d->tss[st][state] = v;
    if (state == 12) d->tss[st][13] = d->tss[st][14] = v;    /* ADDRESS: U and V */
    return DX_OK;
}
DXM(Direct3DDevice7, GetTextureStageState)(dxif *self, vb_i32 st, vb_i32 state, vb_i32 *v)
{
    IMD(self);
    if (st < 0 || st > 7 || state < 0 || state > 31) return DXE_INVALIDARG;
    *v = d->tss[st][state];
    return DX_OK;
}
DXM(Direct3DDevice7, SetTextureStageStateSingle)(dxif *self, vb_i32 st, vb_i32 state, float value) { vb_i32 v; memcpy(&v, &value, 4); return dxm_Direct3DDevice7_SetTextureStageState(self, st, state, v); }
DXM(Direct3DDevice7, GetTextureStageStateSingle)(dxif *self, vb_i32 st, vb_i32 state, float *val) { vb_i32 v = 0; DXHR hr = dxm_Direct3DDevice7_GetTextureStageState(self, st, state, &v); memcpy(val, &v, 4); return hr; }
DXM(Direct3DDevice7, SetTexture)(dxif *self, vb_i32 st, dxif *tex)
{
    IMD(self);
    if (st < 0 || st > 7) return DXE_INVALIDARG;
    if (tex && !dx_impl<DxSurf>(tex)) return DXE_INVALIDARG;
    if (tex) dx_keep(tex);
    dx_drop(&d->tex[st]);
    d->tex[st] = tex;
    return DX_OK;
}
DXM(Direct3DDevice7, GetTexture)(dxif *self, vb_i32 st, dxif **r)
{
    IMD(self);
    if (st < 0 || st > 7) return DXE_INVALIDARG;
    *r = d->tex[st];
    if (*r) dx_keep(*r);
    return DX_OK;
}
static void im_mat_in(const DX_D3DMATRIX *m, RM4 *r) { memcpy(&r->m[0][0], m, 64); }
static void im_mat_out(const RM4 &r, DX_D3DMATRIX *m) { memcpy(m, &r.m[0][0], 64); }
DXM(Direct3DDevice7, SetTransform)(dxif *self, vb_i32 type, DX_D3DMATRIX *m)
{
    IMD(self);
    if (type < 1 || type > 3) return DXE_INVALIDARG;
    im_mat_in(m, &d->xf[type - 1]);
    return DX_OK;
}
DXM(Direct3DDevice7, GetTransform)(dxif *self, vb_i32 type, DX_D3DMATRIX *m)
{
    IMD(self);
    if (type < 1 || type > 3) return DXE_INVALIDARG;
    im_mat_out(d->xf[type - 1], m);
    return DX_OK;
}
DXM(Direct3DDevice7, MultiplyTransform)(dxif *self, vb_i32 type, DX_D3DMATRIX *m)
{
    IMD(self);
    if (type < 1 || type > 3) return DXE_INVALIDARG;
    RM4 x; im_mat_in(m, &x);
    d->xf[type - 1] = rm_mul(x, d->xf[type - 1]);
    return DX_OK;
}
DXM(Direct3DDevice7, SetViewport)(dxif *self, DX_D3DVIEWPORT7 *vp)
{
    IMD(self);
    DxSurf *s = dx_impl<DxSurf>(d->target);
    if (vp->lWidth <= 0 || vp->lHeight <= 0 || vp->lX < 0 || vp->lY < 0 || (s && (vp->lX + vp->lWidth > s->w || vp->lY + vp->lHeight > s->h)))
        return DXE_INVALIDARG;
    d->vp = *vp;
    return DX_OK;
}
DXM(Direct3DDevice7, GetViewport)(dxif *self, DX_D3DVIEWPORT7 *vp) { IMD(self); *vp = d->vp; return DX_OK; }
DXM(Direct3DDevice7, SetMaterial)(dxif *self, DX_D3DMATERIAL7 *m) { IMD(self); d->mat = *m; return DX_OK; }
DXM(Direct3DDevice7, GetMaterial)(dxif *self, DX_D3DMATERIAL7 *m) { IMD(self); *m = d->mat; return DX_OK; }
DXM(Direct3DDevice7, SetLight)(dxif *self, vb_i32 i, DX_D3DLIGHT7 *l)
{
    IMD(self);
    if (i < 0 || l->dltType < 1 || l->dltType > 3) return DXE_INVALIDARG;
    ImLight &L = d->lights[i];
    L.l = *l; L.set = true;
    return DX_OK;
}
DXM(Direct3DDevice7, GetLight)(dxif *self, vb_i32 i, DX_D3DLIGHT7 *l)
{
    IMD(self);
    auto it = d->lights.find(i);
    if (it == d->lights.end()) return DXE_INVALIDARG;
    *l = it->second.l;
    return DX_OK;
}
DXM(Direct3DDevice7, LightEnable)(dxif *self, vb_i32 i, vb_i16 on)
{
    IMD(self);
    if (i < 0) return DXE_INVALIDARG;
    ImLight &L = d->lights[i];
    if (!L.set) {                                 /* a light not set: a white directional one down z */
        L.l = DX_D3DLIGHT7{}; L.l.dltType = 3; L.l.diffuse = DX_D3DCOLORVALUE{ 1, 1, 1, 0 }; L.l.direction.z = 1; L.set = true;
    }
    L.on = on != 0;
    return DX_OK;
}
DXM(Direct3DDevice7, GetLightEnable)(dxif *self, vb_i32 i, vb_i16 *b)
{
    IMD(self);
    auto it = d->lights.find(i);
    if (it == d->lights.end()) return DXE_INVALIDARG;
    *b = it->second.on ? -1 : 0;
    return DX_OK;
}
DXM(Direct3DDevice7, SetRenderTarget)(dxif *self, dxif *surface)
{
    IMD(self);
    if (!dx_impl<DxSurf>(surface)) return DXE_INVALIDARG;
    dx_keep(surface);
    dx_drop(&d->target);
    d->target = surface;
    return DX_OK;
}
DXM(Direct3DDevice7, GetRenderTarget)(dxif *self, dxif **r) { IMD(self); *r = d->target; if (*r) dx_keep(*r); return DX_OK; }
DXM(Direct3DDevice7, DrawPrimitive)(dxif *self, vb_i32 pt, vb_i32 fvf, void *verts, vb_i32 n, vb_i32 flags)
{
    (void)flags;
    IMD(self);
    if (!verts || n <= 0) return DXE_INVALIDARG;
    return im_prims(d, pt, fvf, (const vb_u8 *)verts, n, nullptr);
}
static bool im_indices(vbvar *a, vb_i32 count, std::vector<int> *out)
{
    vbarr *x = rm_varr(a);
    if (!x) return false;
    for (vb_i32 i = 0; i < count && i < x->n; i++) {
        vb_i32 v = 0;
        if (x->esz == 2) { vb_i16 s; memcpy(&s, x->data + (size_t)i * 2, 2); v = (vb_u16)s; }
        else memcpy(&v, x->data + (size_t)i * x->esz, 4);
        out->push_back(v);
    }
    return true;
}
DXM(Direct3DDevice7, DrawIndexedPrimitive)(dxif *self, vb_i32 pt, vb_i32 fvf, void *verts, vb_i32 nv, vbvar *indices, vb_i32 ni, vb_i32 flags)
{
    (void)flags;
    IMD(self);
    std::vector<int> idx;
    if (!verts || nv <= 0 || !im_indices(indices, ni, &idx)) return DXE_INVALIDARG;
    return im_prims(d, pt, fvf, (const vb_u8 *)verts, nv, &idx);
}
DXM(Direct3DDevice7, DrawPrimitiveVB)(dxif *self, vb_i32 pt, dxif *vb, vb_i32 start, vb_i32 n, vb_i32 flags)
{
    (void)flags;
    IMD(self);
    ImVB *v = dx_impl<ImVB>(vb);
    if (!v || start < 0 || n <= 0 || start + n > v->d.lNumVertices) return DXE_INVALIDARG;
    if (v->locked) return D3DERR_VERTEXBUFFERLOCKED;
    return im_prims(d, pt, v->d.lFVF, v->mem.data() + (size_t)start * v->vsize, n, nullptr);
}
DXM(Direct3DDevice7, DrawIndexedPrimitiveVB)(dxif *self, vb_i32 pt, dxif *vb, vb_i32 start, vb_i32 n, vbvar *indices, vb_i32 ni, vb_i32 flags)
{
    (void)flags;
    IMD(self);
    ImVB *v = dx_impl<ImVB>(vb);
    std::vector<int> idx;
    if (!v || start < 0 || n <= 0 || start + n > v->d.lNumVertices || !im_indices(indices, ni, &idx)) return DXE_INVALIDARG;
    if (v->locked) return D3DERR_VERTEXBUFFERLOCKED;
    return im_prims(d, pt, v->d.lFVF, v->mem.data() + (size_t)start * v->vsize, n, &idx);
}
DXM(Direct3DDevice7, ComputeSphereVisibility)(dxif *self, DX_D3DVECTOR *center, float *radius, vb_i32 *ret)
{
    IMD(self);
    ImDraw D; D.d = d;
    D.wv = rm_mul(d->xf[0], d->xf[1]); D.wvp = rm_mul(D.wv, d->xf[2]);
    RV c = rv_of(*center);
    const RM4 &m = D.wvp;
    float r = *radius;
    vb_i32 st = 0;
    /* the six frustum planes taken from the combined matrix (w+x, w-x, w-y, w+y, z, w-z) and normalized, so that the
       distance of the center is in world units; partly out (D3DSTATUS_CLIPUNION*) when it is below the radius, all
       out (D3DSTATUS_CLIPINTERSECTION*, << 12) when below minus the radius: left, right, top, bottom, front, back
       (VB6 oracle rd21) */
    static const int col[6] = { 0, 0, 1, 1, 2, 2 };
    static const float sgn[6] = { 1, -1, -1, 1, 1, -1 };
    for (int p = 0; p < 6; p++) {
        double pl[4];
        for (int i = 0; i < 4; i++)
            pl[i] = (p == 4 ? 0.0 : (double)m.m[i][3]) + sgn[p] * m.m[i][col[p]];
        double n = std::sqrt(pl[0] * pl[0] + pl[1] * pl[1] + pl[2] * pl[2]);
        if (n <= 0) continue;
        double dist = (pl[0] * c.x + pl[1] * c.y + pl[2] * c.z + pl[3]) / n;
        if (dist < r) st |= 1 << p;
        if (dist < -r) st |= 0x1000 << p;
    }
    *ret = st;
    return DX_OK;
}
DXM(Direct3DDevice7, GetClipStatus)(dxif *self, DX_D3DCLIPSTATUS *c) { IMD(self); *c = d->cs; return DX_OK; }
DXM(Direct3DDevice7, SetClipStatus)(dxif *self, DX_D3DCLIPSTATUS *c) { IMD(self); d->cs = *c; return DX_OK; }
DXM(Direct3DDevice7, SetClipPlane)(dxif *self, vb_i32 i, float a, float b, float c, float D)
{
    IMD(self);
    if (i < 0 || i > 5) return DXE_INVALIDARG;
    d->clip[i][0] = a; d->clip[i][1] = b; d->clip[i][2] = c; d->clip[i][3] = D;
    return DX_OK;
}
DXM(Direct3DDevice7, GetClipPlane)(dxif *self, vb_i32 i, float *a, float *b, float *c, float *D)
{
    IMD(self);
    if (i < 0 || i > 5) return DXE_INVALIDARG;
    *a = d->clip[i][0]; *b = d->clip[i][1]; *c = d->clip[i][2]; *D = d->clip[i][3];
    return DX_OK;
}
DXM(Direct3DDevice7, Load)(dxif *self, dxif *dst, vb_i32 xd, vb_i32 yd, dxif *src, DX_RECT *rc, vb_i32 flags)
{
    (void)flags;
    IMD(self);
    (void)d;
    DxSurf *a = dx_impl<DxSurf>(dst), *b = dx_impl<DxSurf>(src);
    if (!a || !b) return DXE_INVALIDARG;
    QRect r;
    if (!dx_rect_of(b, rc, &r)) return DXE_INVALIDARG;
    const vb_u8 (*pal)[4] = dx_palette_of(b);
    for (int y = 0; y < r.height(); y++)
        for (int x = 0; x < r.width(); x++) {
            int sx = r.left() + x, sy = r.top() + y, dxp = xd + x, dyp = yd + y;
            if (sx < 0 || sy < 0 || sx >= b->w || sy >= b->h || dxp < 0 || dyp < 0 || dxp >= a->w || dyp >= a->h) continue;
            dx_put(a, dxp, dyp, dx_pixel(a, dx_rgb(b, dx_get(b, sx, sy), pal)));
        }
    return DX_OK;
}
DXM(Direct3DDevice7, PreLoad)(dxif *self, dxif *texture) { (void)texture; IMD(self); (void)d; return DX_OK; }
DXM(Direct3DDevice7, ValidateDevice)(dxif *self, vb_i32 *passes) { IMD(self); (void)d; *passes = 1; return DX_OK; }
DXM(Direct3DDevice7, GetInfo)(dxif *self, vb_i32 id, void *info, vb_i32 size) { (void)id; (void)info; (void)size; IMD(self); (void)d; return (DXHR)0x00000001; }
DXM(Direct3DDevice7, GetTextureFormatsEnum)(dxif *self, dxif **retval)
{
    IMD(self);
    (void)d;
    ImEnumPF *e = new ImEnumPF;
    struct { int bpp; vb_u32 r, g, b, a; } f[] = { { 16, 0x7C00, 0x3E0, 0x1F, 0 }, { 16, 0xF800, 0x7E0, 0x1F, 0 }, { 32, 0xFF0000, 0xFF00, 0xFF, 0 },
                                               { 32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000u }, { 16, 0x7C00, 0x3E0, 0x1F, 0x8000 }, { 16, 0xF00, 0xF0, 0xF, 0xF000 } };
    for (auto &x : f) {
        DX_DDPIXELFORMAT p{};
        p.lSize = 32; p.lFlags = DDPF_RGB | (x.a ? DDPF_ALPHAPIXELS : 0); p.lRGBBitCount = x.bpp;
        p.lRBitMask = (vb_i32)x.r; p.lGBitMask = (vb_i32)x.g; p.lBBitMask = (vb_i32)x.b; p.lRGBAlphaBitMask = (vb_i32)x.a;
        e->pf.push_back(p);
    }
    *retval = dx_new("Direct3DEnumPixelFormats", e);
    return DX_OK;
}
/* state blocks: a copy of the states (Begin/End record the ones set between them) */
static void im_snap(ImDev *d, ImState *s)
{
    memcpy(s->rs, d->rs, sizeof d->rs); memcpy(s->tss, d->tss, sizeof d->tss);
    for (int i = 0; i < 3; i++) s->xf[i] = d->xf[i];
    s->vp = d->vp; s->mat = d->mat; s->lights = d->lights;
    for (int i = 0; i < 8; i++) s->tex[i] = nullptr;
}
static void im_apply(ImDev *d, const ImState &s)
{
    memcpy(d->rs, s.rs, sizeof d->rs); memcpy(d->tss, s.tss, sizeof d->tss);
    for (int i = 0; i < 3; i++) d->xf[i] = s.xf[i];
    d->vp = s.vp; d->mat = s.mat; d->lights = s.lights;
}
DXM(Direct3DDevice7, BeginStateBlock)(dxif *self) { IMD(self); d->recording = 1; im_snap(d, &d->rec); return DX_OK; }
DXM(Direct3DDevice7, EndStateBlock)(dxif *self, vb_i32 *h)
{
    IMD(self);
    if (!d->recording) return DXE_INVALIDARG;
    d->recording = 0;
    ImState s; im_snap(d, &s);
    *h = d->nextblock++;
    d->blocks[*h] = s;
    return DX_OK;
}
DXM(Direct3DDevice7, CreateStateBlock)(dxif *self, vb_i32 type, vb_i32 *h)
{
    (void)type;
    IMD(self);
    ImState s; im_snap(d, &s);
    *h = d->nextblock++;
    d->blocks[*h] = s;
    return DX_OK;
}
DXM(Direct3DDevice7, ApplyStateBlock)(dxif *self, vb_i32 h)
{
    IMD(self);
    auto it = d->blocks.find(h);
    if (it == d->blocks.end()) return DXE_INVALIDARG;
    im_apply(d, it->second);
    return DX_OK;
}
DXM(Direct3DDevice7, CaptureStateBlock)(dxif *self, vb_i32 h)
{
    IMD(self);
    auto it = d->blocks.find(h);
    if (it == d->blocks.end()) return DXE_INVALIDARG;
    im_snap(d, &it->second);
    return DX_OK;
}
DXM(Direct3DDevice7, DeleteStateBlock)(dxif *self, vb_i32 h) { IMD(self); return d->blocks.erase(h) ? DX_OK : DXE_INVALIDARG; }

/* ---------------------------------------------------------------- Direct3DVertexBuffer7 */
#define IMVB(self) ImVB *v = dx_impl<ImVB>(self); if (!v) return DDERR_INVALIDOBJECT
DXM(Direct3DVertexBuffer7, GetVertexBufferDesc)(dxif *self, DX_D3DVERTEXBUFFERDESC *desc) { IMVB(self); *desc = v->d; return DX_OK; }
DXM(Direct3DVertexBuffer7, Lock)(dxif *self, vb_i32 flags) { (void)flags; IMVB(self); v->locked = true; return DX_OK; }
DXM(Direct3DVertexBuffer7, Unlock)(dxif *self) { IMVB(self); v->locked = false; return DX_OK; }
DXM(Direct3DVertexBuffer7, SetVertexSize)(dxif *self, vb_i32 n) { IMVB(self); if (n <= 0) return DXE_INVALIDARG; (void)n; return DX_OK; }
DXM(Direct3DVertexBuffer7, Optimize)(dxif *self, dxif *dev) { (void)dev; IMVB(self); (void)v; return DX_OK; }
DXM(Direct3DVertexBuffer7, SetVertices)(dxif *self, vb_i32 start, vb_i32 count, void *verts)
{
    IMVB(self);
    if (!verts || start < 0 || count < 0 || start + count > v->d.lNumVertices) return DXE_INVALIDARG;
    memcpy(v->mem.data() + (size_t)start * v->vsize, verts, (size_t)count * v->vsize);
    return DX_OK;
}
DXM(Direct3DVertexBuffer7, GetVertices)(dxif *self, vb_i32 start, vb_i32 count, void *verts)
{
    IMVB(self);
    if (!verts || start < 0 || count < 0 || start + count > v->d.lNumVertices) return DXE_INVALIDARG;
    memcpy(verts, v->mem.data() + (size_t)start * v->vsize, (size_t)count * v->vsize);
    return DX_OK;
}
/* ProcessVertices: transformed and lit vertices (D3DFVF_TLVERTEX of the destination) of the source's */
DXM(Direct3DVertexBuffer7, ProcessVertices)(dxif *self, vb_i32 op, vb_i32 di, vb_i32 count, dxif *srcb, vb_i32 si, dxif *devp, vb_i32 flags)
{
    (void)op; (void)flags;
    IMVB(self);
    ImVB *s = dx_impl<ImVB>(srcb);
    ImDev *d = im_dev(devp);
    if (!s || !d || di < 0 || si < 0 || count < 0 || di + count > v->d.lNumVertices || si + count > s->d.lNumVertices) return DXE_INVALIDARG;
    if ((v->d.lFVF & 0xE) != 4) return D3DERR_INVALIDVERTEXTYPE;
    ImDraw D; D.d = d;
    D.wv = rm_mul(d->xf[0], d->xf[1]); D.wvp = rm_mul(D.wv, d->xf[2]);
    RM4 inv = rm_inv(D.wv), tr;
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) tr.m[i][j] = inv.m[j][i];
    D.wvinv = tr; D.lighting = d->rs[137] != 0 && (op & 4);
    for (vb_i32 i = 0; i < count; i++) {
        ImIn in; im_read_vertex(s->mem.data() + (size_t)(si + i) * s->vsize, s->d.lFVF, &in);
        ImV o; im_vertex(&D, in, &o);
        float rhw = o.w != 0 ? 1 / o.w : 1;
        if (!in.rhw) im_to_screen(&D, &o);
        vb_u8 *p = v->mem.data() + (size_t)(di + i) * v->vsize;
        float f[4] = { o.x, o.y, o.z, in.rhw ? in.p[3] : rhw };
        memcpy(p, f, 16);
        int k = 16;
        if (v->d.lFVF & 0x40) { vb_u32 c = (vb_u32)rm_byte(o.a) << 24 | (vb_u32)rm_byte(o.r) << 16 | (vb_u32)rm_byte(o.g) << 8 | (vb_u32)rm_byte(o.b); memcpy(p + k, &c, 4); k += 4; }
        if (v->d.lFVF & 0x80) { vb_u32 c = (vb_u32)rm_byte(o.sa) << 24 | (vb_u32)rm_byte(o.sr) << 16 | (vb_u32)rm_byte(o.sg) << 8 | (vb_u32)rm_byte(o.sb); memcpy(p + k, &c, 4); k += 4; }
        int nt = (v->d.lFVF >> 8) & 0xF;
        for (int t = 0; t < nt; t++) { memcpy(p + k, o.tc[t], 8); k += 8; }
    }
    return DX_OK;
}
