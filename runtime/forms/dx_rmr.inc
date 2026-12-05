/* dx_rmr.inc - the drawing of Direct3DRM (Phase 19; part of dx.inc): the scene of a viewport through its camera,
 * lit as the RGB device of DirectX 7 lights it, clipped, projected and rasterized into the memory of the device
 * (a DirectDraw surface, or the picture of a clipper's window); Viewport.Pick through the same steps.
 *
 * What the VB6 oracles (VB-TESTS/DEV-19 rd2) show and this does: the lighting of a vertex is the face's color
 * (its bytes, truncated) times the sum of the lights (each channel at most 1), plus the emissive and the specular
 * of the material, rounded to the nearest (even) byte; ambient lights add their color; directional and point lights
 * their color times N.L, the point lights divided by ca + la*d + qa*d^2; a flat face has the color of its first
 * vertex; the alpha of a color blends (src*a + dst*(255-a)) >> 8; pixel centres at the integer coordinates.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

/* ---------------------------------------------------------------- the target of the drawing */
struct RmTarget {
    int w = 0, h = 0;
    vb_u32 *buf = nullptr;                       /* a device of a clipper: 0x00RRGGBB */
    DxSurf *s = nullptr;                         /* a device of a surface */
    const vb_u8 (*pal)[4] = nullptr;
    float *z = nullptr;
    int cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0;      /* the viewport's rectangle (x1, y1 not in it) */
    inline vb_u32 get(int x, int y) const
    {
        if (buf) return buf[(size_t)y * w + x];
        if (s->pf.bpp == 32) { vb_u32 v; memcpy(&v, s->px(x, y), 4); return v & 0xFFFFFF; }
        return dx_rgb(s, dx_get(s, x, y), pal);
    }
    inline void put(int x, int y, vb_u32 rgb) const
    {
        if (buf) { buf[(size_t)y * w + x] = rgb; return; }
        if (s->pf.bpp == 32) { memcpy(s->px(x, y), &rgb, 4); return; }
        dx_put(s, x, y, dx_pixel(s, rgb));
    }
};
static bool rm_target(RmDev *d, RmTarget *t)
{
    t->w = d->w; t->h = d->h;
    if (d->surf) {
        t->s = dx_impl<DxSurf>(d->surf);
        if (!t->s || t->s->mem.empty()) return false;
        t->w = std::min(d->w, t->s->w); t->h = std::min(d->h, t->s->h);
        t->pal = dx_palette_of(t->s);
    } else {
        if (d->buf.size() != (size_t)d->w * d->h) d->buf.assign((size_t)d->w * d->h, 0);
        t->buf = d->buf.data();
    }
    if (!d->noz) {
        if (d->z.size() != (size_t)d->w * d->h) d->z.assign((size_t)d->w * d->h, 1.0f);
        t->z = d->z.data();
    }
    return true;
}
static void rm_target_vp(RmTarget *t, RmVp *v)
{
    t->cx0 = std::max(0, v->x); t->cy0 = std::max(0, v->y);
    t->cx1 = std::min(t->w, v->x + v->w); t->cy1 = std::min(t->h, v->y + v->h);
}
/* the float to the nearest byte, ties to even (the x87 of DirectX 7) */
static inline int rm_byte(float v) { if (v <= 0) return 0; if (v >= 255) return 255; return (int)std::nearbyint(v); }

/* ---------------------------------------------------------------- the projection of a viewport */
struct RmProj {
    RM4 view;                                    /* the world to the camera */
    float front, back, cx, cy, sx, sy, mx, my, hx, hy; int ortho;
};
static RmProj rm_proj(RmVp *v)
{
    RmProj p;
    RmFrame *cam = rm_frame(v->cam);
    p.view = rm_inv(rm_world(cam));
    if (v->proj == 2 || v->proj == 3) {          /* right-handed: z towards the viewer */
        RM4 flip = rm_scale(1, 1, -1);
        p.view = rm_mul(p.view, flip);
    }
    p.front = v->front; p.back = v->back; p.ortho = (v->proj == 1 || v->proj == 3);
    p.cx = v->x + v->w / 2.0f; p.cy = v->y + v->h / 2.0f;
    float big = std::max(v->w, v->h) / 2.0f;
    p.sx = v->uni ? big : v->w / 2.0f; p.sy = v->uni ? big : v->h / 2.0f;
    p.mx = (v->pl + v->pr) / 2; p.my = (v->pb + v->pt) / 2;
    p.hx = (v->pr - v->pl) / 2; p.hy = (v->pt - v->pb) / 2;
    return p;
}
/* camera space to the screen: x, y, the depth 0..1, w */
static inline void rm_project(const RmProj &p, RV c, float *sx, float *sy, float *sz, float *w)
{
    float X, Y;
    if (p.ortho) { X = c.x; Y = c.y; *sz = (c.z - p.front) / (p.back - p.front); *w = 1; }
    else {
        float z = c.z != 0 ? c.z : 1e-6f;
        X = c.x * p.front / z; Y = c.y * p.front / z;
        *sz = (z - p.front) * p.back / ((p.back - p.front) * z); *w = z;
    }
    *sx = p.cx + (X - p.mx) / p.hx * p.sx;
    *sy = p.cy - (Y - p.my) / p.hy * p.sy;
}
DXM(Direct3DRMViewport2, Transform)(dxif *self, DX_D3DRMVECTOR4D *d, DX_D3DVECTOR *s)
{
    RMV(self);
    if (!rm_frame(v->cam)) return D3DRMERR_BADOBJECT;
    RmProj p = rm_proj(v);
    RV c = rm_xf(p.view, rv_of(*s));
    float sx, sy, sz, w;
    rm_project(p, c, &sx, &sy, &sz, &w);
    d->x = sx * w; d->y = sy * w; d->z = sz * w; d->w = w;
    return DX_OK;
}
DXM(Direct3DRMViewport2, InverseTransform)(dxif *self, DX_D3DVECTOR *d, DX_D3DRMVECTOR4D *s)
{
    RMV(self);
    if (!rm_frame(v->cam)) return D3DRMERR_BADOBJECT;
    RmProj p = rm_proj(v);
    float w = s->w != 0 ? s->w : 1;
    float sx = s->x / w, sy = s->y / w, sz = s->z / w, z;
    if (p.ortho) z = sz * (p.back - p.front) + p.front;
    else z = p.front * p.back / (p.back - sz * (p.back - p.front));
    float X = (sx - p.cx) / p.sx * p.hx + p.mx, Y = -(sy - p.cy) / p.sy * p.hy + p.my;
    RV c = p.ortho ? rv(X, Y, z) : rv(X * z / p.front, Y * z / p.front, z);
    rv_out(rm_xf(rm_inv(p.view), c), d);
    return DX_OK;
}

/* ---------------------------------------------------------------- lights of the scene, in world coordinates */
struct RmLI { vb_i32 type; float r, g, b; RV pos, dir; float range, umbra, pen, ca, la, qa; };
static void rm_lights(RmFrame *f, const RM4 &w, std::vector<RmLI> *out, int depth)
{
    if (depth > 64) return;
    for (dxif *lp : f->lights) {
        RmLight *l = rm_light(lp);
        if (!l) continue;
        RmLI li{ l->type, l->r, l->g, l->b, rm_row(w, 3), rnorm(rm_row(w, 2)), l->range, l->umbra, l->penumbra, l->ca, l->la, l->qa };
        out->push_back(li);
    }
    for (dxif *k : f->kids) if (RmFrame *kf = rm_frame(k)) rm_lights(kf, rm_mul(kf->m, w), out, depth + 1);
}

/* ---------------------------------------------------------------- what one Render (or Pick) does */
struct RmVert { float x, y, z, w, r, g, b, a, sr, sg, sb, u, v, fog; RV c; };
struct RmLook { vb_u32 color; dxif *mat, *tex; bool frame; };
struct RmPickHit { dxif *vis; std::vector<dxif *> path; vb_i32 face, group; float x, y, z, u, v; RV n; vb_u32 color; };
struct RmTri { const RmTex *tex; bool gouraud, persp, ztest, zwrite, linear, spec; };
struct RmRender {
    RmDev *dev; RmVp *vp; RmTarget t; RmProj p;
    RmFrame *scene;
    std::vector<RmLI> lights;
    RV viewdir, campos;                          /* towards the viewer (at infinity along z), the camera */
    bool fog = false; vb_i32 fogmode = 0; float fogstart = 0, fogend = 1, fogdens = 1; float fr = 0, fg = 0, fb = 0;
    vb_i32 tris = 0;
    /* picking */
    bool picking = false; int px = 0, py = 0; std::vector<RmPickHit> hits; std::vector<dxif *> path;
    dxif *curvis = nullptr;
    bool late = false; std::vector<std::pair<std::vector<RmVert>, RmTri>> deferred;   /* transparent faces */
};
static inline float rm_edge(float ax, float ay, float bx, float by, float px, float py) { return (bx - ax) * (py - ay) - (by - ay) * (px - ax); }
/* the pixels of a texture: the texel of u, v (wrapped) */
static inline vb_u32 rm_texel(const RmTex *t, float u, float v, bool linear)
{
    if (!linear) {
        int x = (int)std::floor(u * t->w), y = (int)std::floor(v * t->h);
        x %= t->w; if (x < 0) x += t->w;
        y %= t->h; if (y < 0) y += t->h;
        return t->px[(size_t)y * t->w + x];
    }
    float fx = u * t->w - 0.5f, fy = v * t->h - 0.5f;
    int x0 = (int)std::floor(fx), y0 = (int)std::floor(fy);
    float ax = fx - x0, ay = fy - y0;
    auto at = [&](int x, int y) { x %= t->w; if (x < 0) x += t->w; y %= t->h; if (y < 0) y += t->h; return t->px[(size_t)y * t->w + x]; };
    vb_u32 c00 = at(x0, y0), c10 = at(x0 + 1, y0), c01 = at(x0, y0 + 1), c11 = at(x0 + 1, y0 + 1);
    vb_u32 r = 0;
    for (int s = 0; s < 32; s += 8) {
        float a = ((c00 >> s) & 255) * (1 - ax) + ((c10 >> s) & 255) * ax, b = ((c01 >> s) & 255) * (1 - ax) + ((c11 >> s) & 255) * ax;
        r |= (vb_u32)rm_byte(a * (1 - ay) + b * ay) << s;
    }
    return r;
}
/* one triangle: flat (the color of a) or Gouraud, a texture (perspective correct or not), the z-buffer, alpha */
static void rm_raster(RmRender *R, const RmVert &a0, const RmVert &b0, const RmVert &c0, const RmTri &T)
{
    const RmVert *a = &a0, *b = &b0, *c = &c0;
    float area = rm_edge(a->x, a->y, b->x, b->y, c->x, c->y);
    if (area == 0) return;
    if (area < 0) { std::swap(b, c); area = -area; }
    RmTarget &t = R->t;
    int x0 = std::max(t.cx0, (int)std::ceil(std::min({ a->x, b->x, c->x }))), x1 = std::min(t.cx1 - 1, (int)std::floor(std::max({ a->x, b->x, c->x })));
    int y0 = std::max(t.cy0, (int)std::ceil(std::min({ a->y, b->y, c->y }))), y1 = std::min(t.cy1 - 1, (int)std::floor(std::max({ a->y, b->y, c->y })));
    if (x0 > x1 || y0 > y1) return;
    R->tris++;
    /* the top-left rule (clockwise on the screen: a top edge goes right, a left edge goes up) */
    auto tl = [](const RmVert *p, const RmVert *q) { float dx = q->x - p->x, dy = q->y - p->y; return (dy == 0 && dx > 0) || dy < 0; };
    bool t0 = tl(b, c), t1 = tl(c, a), t2 = tl(a, b);
    float inv = 1.0f / area;
    float fr = a0.r, fgc = a0.g, fb = a0.b, fa = a0.a, fsr = a0.sr, fsg = a0.sg, fsb = a0.sb;   /* flat: the first vertex */
    float ia = 1 / a->w, ib = 1 / b->w, ic = 1 / c->w;
    for (int y = y0; y <= y1; y++) {
        float py = (float)y;
        for (int x = x0; x <= x1; x++) {
            float px = (float)x;
            float w0 = rm_edge(b->x, b->y, c->x, c->y, px, py), w1 = rm_edge(c->x, c->y, a->x, a->y, px, py), w2 = rm_edge(a->x, a->y, b->x, b->y, px, py);
            if (w0 < 0 || w1 < 0 || w2 < 0) continue;
            if ((w0 == 0 && !t0) || (w1 == 0 && !t1) || (w2 == 0 && !t2)) continue;
            float l0 = w0 * inv, l1 = w1 * inv, l2 = w2 * inv;
            float z = a->z * l0 + b->z * l1 + c->z * l2;
            size_t zi = (size_t)y * t.w + x;
            if (T.ztest && t.z && z > t.z[zi]) continue;
            float r, g, bl, al, sr, sg, sb;
            if (T.gouraud) {
                r = a->r * l0 + b->r * l1 + c->r * l2; g = a->g * l0 + b->g * l1 + c->g * l2; bl = a->b * l0 + b->b * l1 + c->b * l2;
                al = a->a * l0 + b->a * l1 + c->a * l2;
                sr = a->sr * l0 + b->sr * l1 + c->sr * l2; sg = a->sg * l0 + b->sg * l1 + c->sg * l2; sb = a->sb * l0 + b->sb * l1 + c->sb * l2;
            } else { r = fr; g = fgc; bl = fb; al = fa; sr = fsr; sg = fsg; sb = fsb; }
            /* Gouraud: the colors of the vertices across the face, truncated (VB6 oracle rd7) */
            if (T.gouraud) { r = std::floor(r + 1e-3f); g = std::floor(g + 1e-3f); bl = std::floor(bl + 1e-3f); }
            if (T.tex) {
                float u, v;
                if (T.persp) {
                    float q = ia * l0 + ib * l1 + ic * l2;
                    u = (a->u * ia * l0 + b->u * ib * l1 + c->u * ic * l2) / q;
                    v = (a->v * ia * l0 + b->v * ib * l1 + c->v * ic * l2) / q;
                } else { u = a->u * l0 + b->u * l1 + c->u * l2; v = a->v * l0 + b->v * l1 + c->v * l2; }
                vb_u32 tx = rm_texel(T.tex, u, v, T.linear);
                if (T.tex->dtrans && (tx & 0xFFFFFF) == (T.tex->tcolor & 0xFFFFFF)) continue;
                /* the texel times the lit color as the RGB device does it: (c * t >> 8) - 1 (VB6 oracle rd7) */
                auto mod = [](float c, vb_u32 t) { int x = ((int)rm_byte(c) * (int)t >> 8) - 1; return (float)(x < 0 ? 0 : x); };
                r = mod(r, (tx >> 16) & 255); g = mod(g, (tx >> 8) & 255); bl = mod(bl, tx & 255);
                al = al * ((tx >> 24) & 255) / 255.0f;
            }
            if (T.spec) { r += sr; g += sg; bl += sb; }
            int ir = rm_byte(r), ig = rm_byte(g), ib2 = rm_byte(bl), ia2 = rm_byte(al);
            if (R->fog) {                         /* (c * f + fog * (255 - f)) >> 8, f a byte (VB6 oracle rd9) */
                float f = T.gouraud ? a->fog * l0 + b->fog * l1 + c->fog * l2 : a0.fog;
                int f8 = (int)(f * 255.0f + 0.5f);
                ir = (ir * f8 + (int)R->fr * (255 - f8)) >> 8; ig = (ig * f8 + (int)R->fg * (255 - f8)) >> 8;
                ib2 = (ib2 * f8 + (int)R->fb * (255 - f8)) >> 8;
            }
            if (ia2 < 255) {
                vb_u32 d = t.get(x, y);
                ir = (ir * ia2 + (int)((d >> 16) & 255) * (255 - ia2)) >> 8;
                ig = (ig * ia2 + (int)((d >> 8) & 255) * (255 - ia2)) >> 8;
                ib2 = (ib2 * ia2 + (int)(d & 255) * (255 - ia2)) >> 8;
            }
            t.put(x, y, (vb_u32)(ir << 16 | ig << 8 | ib2));
            if (T.zwrite && t.z) t.z[zi] = z;
        }
    }
}
/* a point of the line inside the diamond of the pixel (|dx| + |dy| < 1/2) */
static inline bool rm_in_diamond(float x, float y, int px, int py) { return std::fabs(x - px) + std::fabs(y - py) < 0.5f; }
/* the part of the segment a-b inside the diamond of a pixel: [t0, t1] (none: t0 >= t1) */
static void rm_diamond_clip(float ax, float ay, float bx, float by, int px, int py, float *t0, float *t1)
{
    *t0 = 0; *t1 = 1;
    float dx = bx - ax, dy = by - ay, ox = ax - px, oy = ay - py;
    const float sx[4] = { 1, 1, -1, -1 }, sy[4] = { 1, -1, 1, -1 };
    for (int k = 0; k < 4; k++) {                 /* sx*(x) + sy*(y) < 0.5 */
        float num = 0.5f - (sx[k] * ox + sy[k] * oy), den = sx[k] * dx + sy[k] * dy;
        if (den == 0) { if (num <= 0) { *t0 = 1; *t1 = 0; return; } continue; }
        float t = num / den;
        if (den > 0) *t1 = std::min(*t1, t); else *t0 = std::max(*t0, t);
    }
}
/* a line of a wireframe as the RGB device draws it: the pixels whose diamond it goes out of (the last one, where it
   ends, not; VB6 oracle rd9), z-tested */
static void rm_line(RmRender *R, const RmVert &a, const RmVert &b, bool ztest)
{
    RmTarget &t = R->t;
    vb_u32 col = (vb_u32)(rm_byte(a.r) << 16 | rm_byte(a.g) << 8 | rm_byte(a.b));
    if (a.x == b.x && a.y == b.y) {               /* a point */
        int x = (int)std::floor(a.x + 0.5f), y = (int)std::floor(a.y + 0.5f);
        if (x < t.cx0 || x >= t.cx1 || y < t.cy0 || y >= t.cy1) return;
        size_t zi = (size_t)y * t.w + x;
        if (ztest && t.z && a.z > t.z[zi]) return;
        t.put(x, y, col);
        if (t.z) t.z[zi] = a.z;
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
            float z = a.z + (b.z - a.z) * s0;
            size_t zi = (size_t)y * t.w + x;
            if (ztest && t.z && z > t.z[zi]) continue;
            t.put(x, y, col);
            if (t.z) t.z[zi] = z;
        }
    }
}

/* ---------------------------------------------------------------- a face: lighting, clipping, projection */
struct RmIn { RV p, n; float u, v; vb_u32 color; };
static void rm_light_vertex(RmRender *R, RV P, RV N, vb_u32 base, const RmMat *mat, bool lit, RmVert *o)
{
    float b8r = (float)((base >> 16) & 255), b8g = (float)((base >> 8) & 255), b8b = (float)(base & 255);
    o->a = (float)((base >> 24) & 255);
    o->sr = o->sg = o->sb = 0;
    if (!lit) { o->r = b8r; o->g = b8g; o->b = b8b; return; }
    float ar = 0, ag = 0, ab = 0, sr = 0, sg = 0, sb = 0, pr = 0, pg = 0, pb = 0;
    bool spec = mat && mat->power > 0 && (mat->sr > 0 || mat->sg > 0 || mat->sb > 0);
    RV V = (R->dev && (R->dev->mode & 16)) ? rnorm(R->campos - P) : R->viewdir;
    for (const RmLI &l : R->lights) {
        if (l.type == 0) { ar += l.r; ag += l.g; ab += l.b; continue; }
        RV L; float att = 1;
        if (l.type == 3) L = l.dir * -1.0f;
        else {
            RV d = l.pos - P;
            float dist = rlen(d);
            if (dist > l.range) continue;
            L = dist > 0 ? d * (1 / dist) : rv(0, 0, -1);
            if (l.type == 4) att = 1;             /* parallel point: no attenuation */
            else { float q = l.ca + l.la * dist + l.qa * dist * dist; att = q > 0 ? 1 / q : 1; }
            if (l.type == 2) {                    /* spot: the cone of umbra (full) and penumbra (none) */
                float ang = std::acos(std::max(-1.0f, std::min(1.0f, rdot(L * -1.0f, l.dir))));
                if (ang > l.pen) continue;
                if (ang > l.umbra) att *= (l.pen - ang) / std::max(1e-6f, l.pen - l.umbra);
            }
        }
        float d = rdot(N, L);
        if (d <= 0) continue;
        sr += l.r * d * att; sg += l.g * d * att; sb += l.b * d * att;
        if (spec) {
            RV H = rnorm(L + V);
            float s = std::pow(std::max(0.0f, rdot(N, H)), mat->power) * att;
            pr += l.r * mat->sr * s; pg += l.g * mat->sg * s; pb += l.b * mat->sb * s;
        }
    }
    /* the ambient light as the byte of a D3DCOLOR (its sum times 256, truncated), the others in floats; the face's
       color (its byte / 255) times them, the emissive and the specular added, to the nearest byte (VB6 oracle rd8) */
    auto amb8 = [](float a) { float x = std::floor(a * 256.0f); return (x > 255 ? 255.0f : x) / 255.0f; };
    float lr = std::min(amb8(ar) + sr, 1.0f), lg = std::min(amb8(ag) + sg, 1.0f), lb = std::min(amb8(ab) + sb, 1.0f);
    float fr = b8r / 255.0f, fg = b8g / 255.0f, fb = b8b / 255.0f;
    float er = mat ? mat->er : 0, eg = mat ? mat->eg : 0, eb = mat ? mat->eb : 0;
    float cr = fr * lr + er + pr, cg = fg * lg + eg + pg, cb = fb * lb + eb + pb;
    o->r = (float)rm_byte(cr * 255.0f); o->g = (float)rm_byte(cg * 255.0f); o->b = (float)rm_byte(cb * 255.0f);
}
static float rm_fog_of(RmRender *R, float z)
{
    float f;
    if (R->fogmode == 1) f = std::exp(-R->fogdens * z);
    else if (R->fogmode == 2) f = std::exp(-(R->fogdens * z) * (R->fogdens * z));
    else f = R->fogend > R->fogstart ? (R->fogend - z) / (R->fogend - R->fogstart) : 1;
    return std::max(0.0f, std::min(1.0f, f));
}
static RmVert rm_lerp(const RmVert &a, const RmVert &b, float t)
{
    RmVert o;
    o.c = a.c + (b.c - a.c) * t;
    o.r = a.r + (b.r - a.r) * t; o.g = a.g + (b.g - a.g) * t; o.b = a.b + (b.b - a.b) * t; o.a = a.a + (b.a - a.a) * t;
    o.sr = a.sr + (b.sr - a.sr) * t; o.sg = a.sg + (b.sg - a.sg) * t; o.sb = a.sb + (b.sb - a.sb) * t;
    o.u = a.u + (b.u - a.u) * t; o.v = a.v + (b.v - a.v) * t; o.fog = a.fog + (b.fog - a.fog) * t;
    o.x = o.y = o.z = 0; o.w = 1;
    return o;
}
/* the polygon on the side z >= front (near) or z <= back (far) of the camera */
static void rm_clip_z(std::vector<RmVert> &poly, float plane, bool front)   /* (near: a macro of windef.h) */
{
    std::vector<RmVert> out;
    size_t n = poly.size();
    for (size_t i = 0; i < n; i++) {
        const RmVert &a = poly[i], &b = poly[(i + 1) % n];
        bool ia = front ? a.c.z >= plane : a.c.z <= plane, ib = front ? b.c.z >= plane : b.c.z <= plane;
        if (ia) out.push_back(a);
        if (ia != ib) out.push_back(rm_lerp(a, b, (plane - a.c.z) / (b.c.z - a.c.z)));
    }
    poly.swap(out);
}
struct RmFaceArgs { vb_i32 quality; const RmTex *tex; bool persp, zon, shadow; const RmMat *mat; int face, group; };
static void rm_pick_tri(RmRender *R, const RmVert &a, const RmVert &b, const RmVert &c, const RmFaceArgs &F)
{
    float area = rm_edge(a.x, a.y, b.x, b.y, c.x, c.y);
    if (area == 0) return;
    float px = (float)R->px + 0.5f, py = (float)R->py + 0.5f;   /* (the middle of the pixel: VB6 oracle r_pick) */
    float w0 = rm_edge(b.x, b.y, c.x, c.y, px, py), w1 = rm_edge(c.x, c.y, a.x, a.y, px, py), w2 = rm_edge(a.x, a.y, b.x, b.y, px, py);
    if (area < 0) { w0 = -w0; w1 = -w1; w2 = -w2; area = -area; }
    if (w0 < 0 || w1 < 0 || w2 < 0) return;
    float l0 = w0 / area, l1 = w1 / area, l2 = w2 / area;
    float z = a.z * l0 + b.z * l1 + c.z * l2;
    for (RmPickHit &h : R->hits)
        if (h.vis == R->curvis && h.path == R->path) {
            if (z < h.z) { h.z = z; h.face = F.face; h.group = F.group; }
            return;
        }
    RmPickHit h;
    h.vis = R->curvis; h.path = R->path; h.face = F.face; h.group = F.group; h.x = (float)R->px; h.y = (float)R->py; h.z = z;
    h.u = a.u * l0 + b.u * l1 + c.u * l2; h.v = a.v * l0 + b.v * l1 + c.v * l2; h.n = rv(0, 0, 0); h.color = 0;
    R->hits.push_back(h);
}
static void rm_face_draw(RmRender *R, const std::vector<RmIn> &in, const RmFaceArgs &F)
{
    size_t n = in.size();
    if (n < 3) return;
    bool lit = (F.quality & 0x38) != 0;
    int fill = F.quality & 0x1C0, shade = F.quality & 7;
    std::vector<RmVert> poly(n);
    for (size_t i = 0; i < n; i++) {
        RmVert &o = poly[i];
        o.c = rm_xf(R->p.view, in[i].p);
        o.u = in[i].u; o.v = in[i].v;
        if (F.shadow) { o.r = o.g = o.b = 0; o.a = 255; o.sr = o.sg = o.sb = 0; }
        else if (R->picking) { o.r = o.g = o.b = o.a = 255; o.sr = o.sg = o.sb = 0; }
        else rm_light_vertex(R, in[i].p, in[i].n, in[i].color, F.mat, lit, &o);
        o.fog = R->fog ? rm_fog_of(R, o.c.z) : 1;
    }
    /* the back of a face is not drawn (towards the camera: its normal against the line of sight) */
    RV nc = rv(0, 0, 0);
    for (size_t i = 0; i < n; i++) nc = nc + rcross(poly[i].c, poly[(i + 1) % n].c);
    bool front = R->p.ortho ? nc.z < 0 : rdot(nc, poly[0].c) < 0;
    bool cull = fill != 0x40 || (R->dev && (R->dev->wire & 1));
    if (!front && cull && !F.shadow) return;
    RmVert first = poly[0];
    rm_clip_z(poly, R->p.front, true);
    if (poly.size() < 3) return;
    rm_clip_z(poly, R->p.back, false);
    if (poly.size() < 3) return;
    for (RmVert &o : poly) rm_project(R->p, o.c, &o.x, &o.y, &o.z, &o.w);
    if (R->picking) {
        for (size_t i = 1; i + 1 < poly.size(); i++) rm_pick_tri(R, poly[0], poly[i], poly[i + 1], F);
        return;
    }
    if (fill == 0x80) {
        RmTri T{ F.tex, shade != 0, F.persp, F.zon, F.zon, R->dev && R->dev->texq != 0 && R->dev->texq != 2, false };
        RmVert v0 = poly[0];
        if (shade == 0) { v0.r = first.r; v0.g = first.g; v0.b = first.b; v0.a = first.a; v0.sr = first.sr; v0.sg = first.sg; v0.sb = first.sb; v0.fog = first.fog; }
        poly[0] = v0;
        /* a transparent face (alpha under 255) after the others (VB6 oracle rd9: the faces behind it show through) */
        if (!R->late && (v0.a < 255 || (shade != 0 && std::any_of(poly.begin(), poly.end(), [](const RmVert &x) { return x.a < 255; })))) {
            R->deferred.push_back({ poly, T });
            return;
        }
        for (size_t i = 1; i + 1 < poly.size(); i++) rm_raster(R, poly[0], poly[i], poly[i + 1], T);
    } else if (fill == 0x40) {
        for (size_t i = 0; i < poly.size(); i++) {
            RmVert a = poly[i], b = poly[(i + 1) % poly.size()];
            if (shade == 0) { a.r = b.r = first.r; a.g = b.g = first.g; a.b = b.b = first.b; }
            rm_line(R, a, b, F.zon);
        }
    } else {
        for (RmVert &o : poly) { RmVert a = o; if (shade == 0) { a.r = first.r; a.g = first.g; a.b = first.b; } rm_line(R, a, a, F.zon); }
    }
}
/* the quality of a visual on a device: the lesser of each part */
static vb_i32 rm_quality(vb_i32 dev, vb_i32 vis)
{
    return std::min(dev & 7, vis & 7) | std::min(dev & 0x38, vis & 0x38) | std::min(dev & 0x1C0, vis & 0x1C0);
}
static void rm_draw_mb(RmRender *R, RmMB *m, const RM4 &w, const RmLook &look, bool zon, int depth)
{
    if (!(m->enable & (R->picking ? 2 : 1)) || depth > 64) return;
    vb_i32 q = rm_quality(R->dev ? R->dev->quality : 0x89, m->quality);
    RM4 nm = w;                                  /* the normals: the rotation part, normalized after */
    std::vector<RmIn> in;
    for (size_t fi = 0; fi < m->faces.size(); fi++) {
        RmFace *f = rm_face(m->faces[fi]);
        if (!f || f->vi.size() < 3) continue;
        RV fnorm = rnorm(rm_xfv(nm, rm_face_normal(f)));
        vb_u32 fc = look.frame ? look.color : f->color;
        in.clear();
        for (size_t j = 0; j < f->vi.size(); j++) {
            int k = f->vi[j];
            if (k < 0 || k >= (int)m->v.size()) continue;
            RmIn x;
            x.p = rm_xf(w, m->v[(size_t)k]);
            RV nn = rm_fn_raw(f, (int)j);
            x.n = rlen(nn) > 0 ? rnorm(rm_xfv(nm, nn)) : fnorm;
            x.u = m->tu[(size_t)k]; x.v = m->tv[(size_t)k];
            x.color = (!look.frame && m->csrc == 1) ? m->vc[(size_t)k] : fc;
            in.push_back(x);
        }
        dxif *tp = look.frame ? look.tex : f->tex;
        dxif *mp = look.frame ? look.mat : f->mat;
        RmTex *tx = rm_tex(tp);
        RmFaceArgs F{ q, tx && tx->w > 0 && tx->h > 0 ? tx : nullptr, m->persp != 0, zon, false, rm_mat(mp), (int)fi, 0 };
        rm_face_draw(R, in, F);
    }
    for (dxif *s : m->subs) if (RmMB *sm = rm_mb(s)) rm_draw_mb(R, sm, w, look, zon, depth + 1);
}
static void rm_draw_mesh(RmRender *R, RmMesh *m, const RM4 &w, const RmLook &look, bool zon)
{
    std::vector<RmIn> in;
    for (size_t gi = 0; gi < m->g.size(); gi++) {
        RmGroup &g = m->g[gi];
        vb_i32 q = rm_quality(R->dev ? R->dev->quality : 0x89, g.quality);
        dxif *tp = look.frame ? look.tex : g.tex;
        RmTex *tx = rm_tex(tp);
        for (size_t fi = 0; fi < g.f.size(); fi++) {
            in.clear();
            for (int k : g.f[fi]) {
                if (k < 0 || k >= (int)g.v.size()) continue;
                const DX_D3DRMVERTEX &v = g.v[(size_t)k];
                RmIn x;
                x.p = rm_xf(w, rv_of(v.position));
                x.n = rnorm(rm_xfv(w, rv_of(v.normal)));
                x.u = v.tu; x.v = v.tv;
                x.color = look.frame ? look.color : g.color;
                in.push_back(x);
            }
            RmFaceArgs F{ q, tx && tx->w > 0 ? tx : nullptr, (g.mapping & 4) != 0, zon, false, rm_mat(look.frame ? look.mat : g.mat), (int)fi, (int)gi };
            rm_face_draw(R, in, F);
        }
    }
}
/* a texture as a visual: a decal at the frame's origin, facing the camera */
static void rm_draw_decal(RmRender *R, RmTex *t, const RM4 &w, bool zon)
{
    if (t->w <= 0 || R->picking) return;
    RV c = rm_xf(R->p.view, rm_row(w, 3));
    if (c.z < R->p.front || c.z > R->p.back) return;
    float sx, sy, sz, ww;
    rm_project(R->p, c, &sx, &sy, &sz, &ww);
    /* scaled: the decal size in the units of the scene; not: the texture's own pixels (VB6 oracle rd9) */
    float pw = t->dscale ? t->dw * R->p.sx / R->p.hx * (R->p.ortho ? 1 : R->p.front / c.z) : (float)t->w;
    float ph = t->dscale ? t->dh * R->p.sy / R->p.hy * (R->p.ortho ? 1 : R->p.front / c.z) : (float)t->h;
    if (pw <= 0 || ph <= 0) return;
    float ox = t->ox * pw / t->w, oy = t->oy * ph / t->h;
    int x0 = (int)std::ceil(sx - ox), y0 = (int)std::ceil(sy - oy), x1 = (int)std::ceil(sx - ox + pw), y1 = (int)std::ceil(sy - oy + ph);
    RmTarget &T = R->t;
    for (int y = std::max(y0, T.cy0); y < std::min(y1, T.cy1); y++)
        for (int x = std::max(x0, T.cx0); x < std::min(x1, T.cx1); x++) {
            size_t zi = (size_t)y * T.w + x;
            if (zon && T.z && sz > T.z[zi]) continue;
            int tx = (int)((x - (sx - ox)) * t->w / pw), ty = (int)((y - (sy - oy)) * t->h / ph);
            tx = std::max(0, std::min(t->w - 1, tx)); ty = std::max(0, std::min(t->h - 1, ty));
            vb_u32 px = t->px[(size_t)ty * t->w + tx];
            if (t->dtrans && (px & 0xFFFFFF) == (t->tcolor & 0xFFFFFF)) continue;
            vb_u32 o = 0;                         /* (the texel times white: (t * 255) >> 8) */
            for (int sft = 0; sft < 24; sft += 8) o |= (vb_u32)((((px >> sft) & 255) * 255) >> 8) << sft;
            T.put(x, y, o);
            if (zon && T.z) T.z[zi] = sz;
        }
}
static void rm_draw_frame(RmRender *R, RmFrame *f, const RM4 &w, RmLook look, bool zon, int depth);
static void rm_draw_shadow(RmRender *R, RmShadow *s, const RM4 &w);
static void rm_draw_visual(RmRender *R, dxif *vis, const RM4 &w, const RmLook &look, bool zon, int depth)
{
    if (depth > 64) return;
    R->curvis = vis;
    if (RmMB *m = rm_mb(vis)) rm_draw_mb(R, m, w, look, zon, depth);
    else if (RmMesh *me = rm_mesh(vis)) rm_draw_mesh(R, me, w, look, zon);
    else if (RmFrame *vf = rm_frame(vis)) rm_draw_frame(R, vf, rm_mul(vf->m, w), look, zon, depth + 1);
    else if (RmTex *t = rm_tex(vis)) rm_draw_decal(R, t, w, zon);
    else if (RmPMesh *pm = dx_impl<RmPMesh>(vis)) { if (RmMB *m = rm_mb(pm->mb)) rm_draw_mb(R, m, w, look, zon, depth); }
    else if (RmClipped *c = dx_impl<RmClipped>(vis)) { if (c->vis) rm_draw_visual(R, c->vis, w, look, zon, depth + 1); }
    else if (RmShadow *s = dx_impl<RmShadow>(vis)) { if (!R->picking) rm_draw_shadow(R, s, w); }
}
static void rm_draw_frame(RmRender *R, RmFrame *f, const RM4 &w, RmLook look, bool zon, int depth)
{
    if (depth > 64 || !(f->trav & (R->picking ? 2 : 1))) return;
    if (f->matmode == 2) look = RmLook{ f->color, f->mat, f->tex, true };
    else if (f->matmode == 0) look.frame = false;
    if (f->zb == 1) zon = true; else if (f->zb == 2) zon = false;
    R->path.push_back(f->me);
    for (dxif *v : f->vis) rm_draw_visual(R, v, w, look, zon, depth);
    for (dxif *k : f->kids) if (RmFrame *kf = rm_frame(k)) rm_draw_frame(R, kf, rm_mul(kf->m, w), look, zon, depth + 1);
    R->path.pop_back();
}
/* a shadow: the faces of the visual flattened onto the plane from the light, black */
static void rm_draw_shadow(RmRender *R, RmShadow *s, const RM4 &w)
{
    RmMB *m = rm_mb(s->vis);
    RmLight *l = rm_light(s->light);
    if (!m || !l) return;
    RV pt = rm_xf(w, s->pt), n = rnorm(rm_xfv(w, s->nrm));
    /* where the light is: the first frame of the scene that has it */
    RV lp = rv(0, 10, 0), ld = rv(0, -1, 0);
    std::function<bool(RmFrame *, const RM4 &)> find = [&](RmFrame *f, const RM4 &fw) -> bool {
        for (dxif *x : f->lights) if (rm_light(x) == l) { lp = rm_row(fw, 3); ld = rnorm(rm_row(fw, 2)); return true; }
        for (dxif *k : f->kids) if (RmFrame *kf = rm_frame(k)) if (find(kf, rm_mul(kf->m, fw))) return true;
        return false;
    };
    if (R->scene) find(R->scene, R->scene->m);
    std::vector<RmIn> in;
    for (dxif *fp : m->faces) {
        RmFace *f = rm_face(fp);
        if (!f || f->vi.size() < 3) continue;
        in.clear();
        bool ok = true;
        for (int k : f->vi) {
            RV P = rm_xf(w, m->v[(size_t)k]), Q;
            if (l->type == 3) { float dn = rdot(n, ld); if (std::fabs(dn) < 1e-6f) { ok = false; break; } Q = P + ld * (rdot(n, pt - P) / dn); }
            else { RV d = P - lp; float dn = rdot(n, d); if (std::fabs(dn) < 1e-6f) { ok = false; break; } Q = lp + d * (rdot(n, pt - lp) / dn); }
            Q = Q + n * 0.001f;
            in.push_back(RmIn{ Q, n, 0, 0, 0xFF000000u });
        }
        if (!ok) continue;
        RmFaceArgs F{ 0x80, nullptr, false, true, true, nullptr, 0, 0 };
        rm_face_draw(R, in, F);
    }
}
static bool rm_render_setup(RmRender *R, RmVp *v)
{
    R->vp = v; R->dev = v->dev;
    RmFrame *cam = rm_frame(v->cam);
    if (!R->dev || !cam) return false;
    if (!R->picking && !rm_target(R->dev, &R->t)) return false;
    rm_target_vp(&R->t, v);
    R->p = rm_proj(v);
    RM4 cw = rm_world(cam);
    R->campos = rm_row(cw, 3);
    R->viewdir = rnorm(rm_row(cw, 2)) * -1.0f;
    return true;
}
static void rm_render(RmRender *R, RmFrame *root)
{
    R->scene = rm_scene(root);
    rm_lights(R->scene, R->scene->m, &R->lights, 0);
    if (R->scene->fog) {
        R->fog = true; R->fogmode = R->scene->fogmode; R->fogstart = R->scene->fogstart; R->fogend = R->scene->fogend; R->fogdens = R->scene->fogdens;
        R->fr = (float)((R->scene->fogcolor >> 16) & 255); R->fg = (float)((R->scene->fogcolor >> 8) & 255); R->fb = (float)(R->scene->fogcolor & 255);
    }
    RmLook look{ 0xFFFFFFFF, nullptr, nullptr, false };
    rm_draw_frame(R, root, rm_world(root), look, !R->dev->noz, 0);
    R->late = true;
    for (auto &d : R->deferred)
        for (size_t i = 1; i + 1 < d.first.size(); i++) rm_raster(R, d.first[0], d.first[i], d.first[i + 1], d.second);
}
DXM(Direct3DRMViewport2, Render)(dxif *self, dxif *root)
{
    RMV(self);
    RmFrame *f = rm_frame(root);
    if (!f) return D3DRMERR_BADOBJECT;
    RmRender R;
    if (!rm_render_setup(&R, v)) return D3DRMERR_BADOBJECT;
    dx_keep(self);
    rm_render(&R, f);
    v->dev->tris = R.tris;
    dx_release(self);
    return DX_OK;
}
DXM(Direct3DRMViewport2, Clear)(dxif *self, vb_i32 flags)
{
    RMV(self);
    RmDev *d = v->dev;
    RmFrame *cam = rm_frame(v->cam);
    if (!d || !cam) return D3DRMERR_BADOBJECT;
    RmTarget t;
    if (!rm_target(d, &t)) return D3DRMERR_BADOBJECT;
    rm_target_vp(&t, v);
    RmFrame *sc = rm_scene(cam);
    if (flags & 1) {
        RmTex *img = rm_tex(sc->bgimg);
        vb_u32 bg = sc->bg & 0xFFFFFF;
        for (int y = t.cy0; y < t.cy1; y++)
            for (int x = t.cx0; x < t.cx1; x++) {
                vb_u32 c = bg;
                if (img && img->w > 0) {
                    int tx = (x - v->x) * img->w / std::max(1, v->w), ty = (y - v->y) * img->h / std::max(1, v->h);
                    c = img->px[(size_t)std::min(ty, img->h - 1) * img->w + std::min(tx, img->w - 1)] & 0xFFFFFF;
                }
                t.put(x, y, c);
            }
    }
    if ((flags & 2) && t.z)
        for (int y = t.cy0; y < t.cy1; y++) std::fill(t.z + (size_t)y * t.w + t.cx0, t.z + (size_t)y * t.w + t.cx1, 1.0f);
    return DX_OK;
}
/* a device of a clipper: its picture into the window */
static void rm_present(RmDev *d)
{
    DxClip *c = dx_impl<DxClip>(d->clip);
    if (!c || !c->hwnd || d->buf.empty()) return;
    QPoint org;
    Gfx *g = dx_gfx_of_hwnd(c->hwnd, &org);
    if (!g) return;
    int w = std::min(d->w, g->img.width()), h = std::min(d->h, g->img.height());
    for (int y = 0; y < h; y++) {
        QRgb *o = (QRgb *)g->img.scanLine(y);
        const vb_u32 *s = d->buf.data() + (size_t)y * d->w;
        for (int x = 0; x < w; x++) o[x] = 0xFF000000u | s[x];
    }
    gfx_update(g);
}
DXM(Direct3DRMDevice3, Update)(dxif *self)
{
    RMD(self);
    dx_keep(self);
    if (d->clip) rm_present(d);
    /* (the update callbacks of AddUpdateCallback are kept, not called: their D3DRECT is a Type of the library) */
    dx_release(self);
    return DX_OK;
}
DXM(Direct3DRMDevice3, HandlePaint)(dxif *self, vb_i32 hdc) { (void)hdc; RMD(self); if (d->clip) rm_present(d); return DX_OK; }
DXM(Direct3DRM3, Tick)(dxif *self, float delta)
{
    (void)self;
    std::vector<dxif *> roots;
    for (RmFrame *f : rm_frames) if (!f->parent && f->me) { roots.push_back(f->me); dx_keep(f->me); }
    for (dxif *r : roots) if (RmFrame *f = rm_frame(r)) rm_move(f, delta);
    for (dxif *r : roots) dx_release(r);
    std::vector<dxif *> devs;
    for (RmDev *d : rm_devs) if (d->me) { devs.push_back(d->me); dx_keep(d->me); }
    for (dxif *dp : devs) {
        RmDev *d = rm_dev(dp);
        if (!d) continue;
        std::vector<dxif *> vps = d->vps;
        for (dxif *vp : vps) {
            RmVp *v = rm_vp(vp);
            if (!v || !rm_frame(v->cam)) continue;
            dxm_Direct3DRMViewport2_Clear(vp, 3);
            dxm_Direct3DRMViewport2_Render(vp, rm_scene(rm_frame(v->cam))->me);
        }
        dxm_Direct3DRMDevice3_Update(dp);
    }
    for (dxif *dp : devs) dx_release(dp);
    return DX_OK;
}

/* ---------------------------------------------------------------- picking */
struct RmPicks : DxImpl {
    std::vector<RmPickHit> hits;
    ~RmPicks() override { for (RmPickHit &h : hits) { dx_release(h.vis); for (dxif *p : h.path) dx_release(p); } }
};
static dxif *rm_picks_new(const char *iface, std::vector<RmPickHit> hits)
{
    std::sort(hits.begin(), hits.end(), [](const RmPickHit &a, const RmPickHit &b) { return a.z < b.z; });
    RmPicks *p = new RmPicks;
    for (RmPickHit &h : hits) { dx_keep(h.vis); for (dxif *x : h.path) dx_keep(x); }
    p->hits = std::move(hits);
    return dx_new(iface, p);
}
DXM(Direct3DRMViewport2, Pick)(dxif *self, vb_i32 x, vb_i32 y, dxif **ret)
{
    RMV(self);
    *ret = nullptr;
    RmRender R;
    R.picking = true; R.px = x; R.py = y;
    if (!rm_render_setup(&R, v)) return D3DRMERR_BADOBJECT;
    if (x < v->x || y < v->y || x >= v->x + v->w || y >= v->y + v->h) return D3DRMERR_BADVALUE;
    rm_render(&R, rm_scene(rm_frame(v->cam)));
    *ret = rm_picks_new("Direct3DRMPickArray", R.hits);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
static RmPickHit *rm_hit(dxif *self, vb_i32 i)
{
    RmPicks *p = dx_impl<RmPicks>(self);
    return p && i >= 0 && i < (vb_i32)p->hits.size() ? &p->hits[(size_t)i] : nullptr;
}
DXM(Direct3DRMPickArray, GetSize)(dxif *self, vb_i32 *n) { RmPicks *p = dx_impl<RmPicks>(self); *n = p ? (vb_i32)p->hits.size() : 0; return DX_OK; }
DXM(Direct3DRMPickArray, GetPickVisual)(dxif *self, vb_i32 i, DX_D3DRMPICKDESC *d, dxif **vis)
{
    RmPickHit *h = rm_hit(self, i);
    *vis = nullptr;
    if (!h) return D3DRMERR_BADVALUE;
    d->lFaceIdx = h->face; d->lGroupIdx = h->group; d->vPosition.x = h->x; d->vPosition.y = h->y; d->vPosition.z = h->z;
    return rm_out(h->vis, vis);
}
DXM(Direct3DRMPickArray, GetPickFrame)(dxif *self, vb_i32 i, DX_D3DRMPICKDESC *d, dxif **fa)
{
    RmPickHit *h = rm_hit(self, i);
    *fa = nullptr;
    if (!h) return D3DRMERR_BADVALUE;
    d->lFaceIdx = h->face; d->lGroupIdx = h->group; d->vPosition.x = h->x; d->vPosition.y = h->y; d->vPosition.z = h->z;
    *fa = rm_arr_new("Direct3DRMFrameArray", h->path);
    return DX_OK;
}
DXM(Direct3DRMPick2Array, GetSize)(dxif *self, vb_i32 *n) { return dxm_Direct3DRMPickArray_GetSize(self, n); }
static void rm_desc2(RmPickHit *h, DX_D3DRMPICKDESC2 *d)
{
    d->lFaceIdx = h->face; d->lGroupIdx = h->group; d->vPostion.x = h->x; d->vPostion.y = h->y; d->vPostion.z = h->z;
    d->tu = h->u; d->tv = h->v; rv_out(h->n, &d->vNormal); d->color = (vb_i32)h->color;
}
DXM(Direct3DRMPick2Array, GetPickVisual)(dxif *self, vb_i32 i, DX_D3DRMPICKDESC2 *d, dxif **vis)
{
    RmPickHit *h = rm_hit(self, i);
    *vis = nullptr;
    if (!h) return D3DRMERR_BADVALUE;
    rm_desc2(h, d);
    return rm_out(h->vis, vis);
}
DXM(Direct3DRMPick2Array, GetPickFrame)(dxif *self, vb_i32 i, DX_D3DRMPICKDESC2 *d, dxif **fa)
{
    RmPickHit *h = rm_hit(self, i);
    *fa = nullptr;
    if (!h) return D3DRMERR_BADVALUE;
    rm_desc2(h, d);
    *fa = rm_arr_new("Direct3DRMFrameArray", h->path);
    return DX_OK;
}
/* RayPick: the faces under the frame a ray of ref's coordinates goes through, nearest first */
static void rm_raypick(RmFrame *f, const RM4 &w, RV o, RV dir, std::vector<dxif *> &path, std::vector<RmPickHit> *hits, int depth)
{
    if (depth > 64 || !(f->trav & 2)) return;
    path.push_back(f->me);
    auto tri = [&](dxif *vis, RV a, RV b, RV c, int face, int group, vb_u32 color) {
        RV e1 = b - a, e2 = c - a, pv = rcross(dir, e2);
        float det = rdot(e1, pv);
        if (std::fabs(det) < 1e-9f) return;
        float id = 1 / det;
        RV tv = o - a;
        float u = rdot(tv, pv) * id;
        if (u < 0 || u > 1) return;
        RV qv = rcross(tv, e1);
        float v = rdot(dir, qv) * id;
        if (v < 0 || u + v > 1) return;
        float t = rdot(e2, qv) * id;
        if (t < 0) return;
        for (RmPickHit &h : *hits) if (h.vis == vis && h.path == path) { if (t < h.z) { h.z = t; h.face = face; } return; }
        RV p = o + dir * t;
        RmPickHit h;
        h.vis = vis; h.path = path; h.face = face; h.group = group; h.x = p.x; h.y = p.y; h.z = t; h.u = u; h.v = v;
        h.n = rnorm(rcross(e1, e2)); h.color = color;
        hits->push_back(h);
    };
    for (dxif *vis : f->vis) {
        if (RmMB *m = rm_mb(vis)) {
            for (size_t fi = 0; fi < m->faces.size(); fi++) {
                RmFace *fc = rm_face(m->faces[fi]);
                if (!fc || fc->vi.size() < 3) continue;
                RV a = rm_xf(w, m->v[(size_t)fc->vi[0]]);
                for (size_t j = 1; j + 1 < fc->vi.size(); j++) tri(vis, a, rm_xf(w, m->v[(size_t)fc->vi[j]]), rm_xf(w, m->v[(size_t)fc->vi[j + 1]]), (int)fi, 0, fc->color);
            }
        } else if (RmMesh *me = rm_mesh(vis)) {
            for (size_t gi = 0; gi < me->g.size(); gi++)
                for (size_t fi = 0; fi < me->g[gi].f.size(); fi++) {
                    auto &face = me->g[gi].f[fi];
                    if (face.size() < 3) continue;
                    auto P = [&](int k) { return rm_xf(w, rv_of(me->g[gi].v[(size_t)k].position)); };
                    for (size_t j = 1; j + 1 < face.size(); j++) tri(vis, P(face[0]), P(face[j]), P(face[j + 1]), (int)fi, (int)gi, me->g[gi].color);
                }
        }
    }
    for (dxif *k : f->kids) if (RmFrame *kf = rm_frame(k)) rm_raypick(kf, rm_mul(kf->m, w), o, dir, path, hits, depth + 1);
    path.pop_back();
}
DXM(Direct3DRMFrame3, RayPick)(dxif *self, dxif *ref, DX_D3DRMRAY *ray, vb_i32 flags, dxif **ret)
{
    (void)flags;
    RMF(self);
    RM4 rw = rm_refw(ref);
    RV o = rm_xf(rw, rv_of(ray->pos)), dir = rnorm(rm_xfv(rw, rv_of(ray->dir)));
    std::vector<RmPickHit> hits;
    std::vector<dxif *> path;
    rm_raypick(f, rm_world(f), o, dir, path, &hits, 0);
    *ret = rm_picks_new("Direct3DRMPick2Array", hits);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
