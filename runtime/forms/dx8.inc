/* dx8.inc - DirectX 8 for Visual Basic (DxVBLibA, dx8vb.dll) of our own (Phase 20; part of vbforms.cpp, after dx.inc):
 * the same on Linux and Windows, no DLL of Microsoft.
 *
 * The objects are those of dx.inc (dxobj, dxif, the hooks of com.c); dxgen.py dx8 makes dx8_gen.inc (the records
 * DX8_*, the prototypes dx8m_<Interface>_<Member>) and dx8_tab.inc (vtables, thunks, classes) from the document of
 * the type library (data/vb6/typelibs/own/DxVBLibA.json); the members are DXM8(Interface, Member) in dx8_*.inc.
 * The procedures of the modules of the library (D3DXMatrixMultiply, D3DVertexBuffer8SetData, DXCopyMemory ...) are
 * Declares of "dx8vb.dll" by ordinal (lbvc tlbdecl): vb_api_hook gives ours (dx8_api).
 *
 * Direct3D 8 draws with the rasterizer of Direct3D 7 IM (dx_im.inc, calibrated against the RGB device of VB6);
 * the VM of the oracles has no Direct3D 8 device (D3DERR_NOTAVAILABLE), so the pictures of DX8 are ours alone.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#define DXM8(i, m) static DXHR VB_STDCALL dx8m_##i##_##m
#include "dx8_gen.inc"

static dxif *dx8_new(const char *iface, DxImpl *impl);
#define D3DERR8(c) ((DXHR)(0x88760000u | (c)))
#define D3DERR8_INVALIDCALL    D3DERR8(2156)
#define D3DERR8_NOTAVAILABLE   D3DERR8(2154)
#define D3DERR8_DEVICELOST     D3DERR8(2152)
#define D3DXERR8_INVALIDDATA   D3DERR8(2905)

/* ---------------------------------------------------------------- the procedures of the modules (dx8vb.dll #n) */
struct D8Arg {
    vb_dllarg *a;
    void *ptr(vb_i32 n = 4) const      /* a ByRef record / As Any: its address (a VarPtr number ByVal too) */
    {
        if (a->kind == VBD_PTR || a->kind == VBD_UDT) return a->p;
        if (a->kind == VBD_INT) return a->i ? vb_ptr_resolve(a->i, n) : nullptr;
        return a->p;
    }
    float f() const { return a->kind == VBD_DBL || a->kind == VBD_SNG ? (float)a->d : (float)a->i; }
    vb_i32 l() const { return a->kind == VBD_DBL || a->kind == VBD_SNG ? (vb_i32)a->d : (vb_i32)a->i; }
    float *v(vb_i32 n = 16) const { return (float *)ptr(n * 4); }
};
static vb_i64 d8_fret(double x) { vb_api_dres = x; vb_api_dres_set = 1; return (vb_i64)x; }

/* vectors, matrices, quaternions (D3DX of DirectX 8: the conventions of row vectors, v * M) */
static void d8_mmul(float *o, const float *a, const float *b)
{
    float r[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + a[i * 4 + 3] * b[12 + j];
    memcpy(o, r, sizeof r);
}
static void d8_ident(float *m) { memset(m, 0, 64); m[0] = m[5] = m[10] = m[15] = 1; }
static float d8_inverse(float *o, const float *m)
{
    double inv[16], d[16];
    for (int i = 0; i < 16; i++) d[i] = m[i];
    inv[0] = d[5] * d[10] * d[15] - d[5] * d[11] * d[14] - d[9] * d[6] * d[15] + d[9] * d[7] * d[14] + d[13] * d[6] * d[11] - d[13] * d[7] * d[10];
    inv[4] = -d[4] * d[10] * d[15] + d[4] * d[11] * d[14] + d[8] * d[6] * d[15] - d[8] * d[7] * d[14] - d[12] * d[6] * d[11] + d[12] * d[7] * d[10];
    inv[8] = d[4] * d[9] * d[15] - d[4] * d[11] * d[13] - d[8] * d[5] * d[15] + d[8] * d[7] * d[13] + d[12] * d[5] * d[11] - d[12] * d[7] * d[9];
    inv[12] = -d[4] * d[9] * d[14] + d[4] * d[10] * d[13] + d[8] * d[5] * d[14] - d[8] * d[6] * d[13] - d[12] * d[5] * d[10] + d[12] * d[6] * d[9];
    inv[1] = -d[1] * d[10] * d[15] + d[1] * d[11] * d[14] + d[9] * d[2] * d[15] - d[9] * d[3] * d[14] - d[13] * d[2] * d[11] + d[13] * d[3] * d[10];
    inv[5] = d[0] * d[10] * d[15] - d[0] * d[11] * d[14] - d[8] * d[2] * d[15] + d[8] * d[3] * d[14] + d[12] * d[2] * d[11] - d[12] * d[3] * d[10];
    inv[9] = -d[0] * d[9] * d[15] + d[0] * d[11] * d[13] + d[8] * d[1] * d[15] - d[8] * d[3] * d[13] - d[12] * d[1] * d[11] + d[12] * d[3] * d[9];
    inv[13] = d[0] * d[9] * d[14] - d[0] * d[10] * d[13] - d[8] * d[1] * d[14] + d[8] * d[2] * d[13] + d[12] * d[1] * d[10] - d[12] * d[2] * d[9];
    inv[2] = d[1] * d[6] * d[15] - d[1] * d[7] * d[14] - d[5] * d[2] * d[15] + d[5] * d[3] * d[14] + d[13] * d[2] * d[7] - d[13] * d[3] * d[6];
    inv[6] = -d[0] * d[6] * d[15] + d[0] * d[7] * d[14] + d[4] * d[2] * d[15] - d[4] * d[3] * d[14] - d[12] * d[2] * d[7] + d[12] * d[3] * d[6];
    inv[10] = d[0] * d[5] * d[15] - d[0] * d[7] * d[13] - d[4] * d[1] * d[15] + d[4] * d[3] * d[13] + d[12] * d[1] * d[7] - d[12] * d[3] * d[5];
    inv[14] = -d[0] * d[5] * d[14] + d[0] * d[6] * d[13] + d[4] * d[1] * d[14] - d[4] * d[2] * d[13] - d[12] * d[1] * d[6] + d[12] * d[2] * d[5];
    inv[3] = -d[1] * d[6] * d[11] + d[1] * d[7] * d[10] + d[5] * d[2] * d[11] - d[5] * d[3] * d[10] - d[9] * d[2] * d[7] + d[9] * d[3] * d[6];
    inv[7] = d[0] * d[6] * d[11] - d[0] * d[7] * d[10] - d[4] * d[2] * d[11] + d[4] * d[3] * d[10] + d[8] * d[2] * d[7] - d[8] * d[3] * d[6];
    inv[11] = -d[0] * d[5] * d[11] + d[0] * d[7] * d[9] + d[4] * d[1] * d[11] - d[4] * d[3] * d[9] - d[8] * d[1] * d[7] + d[8] * d[3] * d[5];
    inv[15] = d[0] * d[5] * d[10] - d[0] * d[6] * d[9] - d[4] * d[1] * d[10] + d[4] * d[2] * d[9] + d[8] * d[1] * d[6] - d[8] * d[2] * d[5];
    double det = d[0] * inv[0] + d[1] * inv[4] + d[2] * inv[8] + d[3] * inv[12];
    if (det == 0) return 0;
    for (int i = 0; i < 16; i++) o[i] = (float)(inv[i] / det);
    return (float)det;
}
static void d8_norm3(float *o, const float *v)
{
    float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l > 0) { o[0] = v[0] / l; o[1] = v[1] / l; o[2] = v[2] / l; } else { o[0] = o[1] = o[2] = 0; }
}
static void d8_cross(float *o, const float *a, const float *b)
{
    float r[3] = { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
    memcpy(o, r, 12);
}
static float d8_dot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void d8_rot_axis(float *m, const float *axis, float a)
{
    float n[3]; d8_norm3(n, axis);
    float c = std::cos(a), s = std::sin(a), t = 1 - c, x = n[0], y = n[1], z = n[2];
    d8_ident(m);
    m[0] = t * x * x + c; m[1] = t * x * y + s * z; m[2] = t * x * z - s * y;
    m[4] = t * x * y - s * z; m[5] = t * y * y + c; m[6] = t * y * z + s * x;
    m[8] = t * x * z + s * y; m[9] = t * y * z - s * x; m[10] = t * z * z + c;
}
static void d8_quat_mat(float *m, const float *q)
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    d8_ident(m);
    m[0] = 1 - 2 * (y * y + z * z); m[1] = 2 * (x * y + z * w); m[2] = 2 * (x * z - y * w);
    m[4] = 2 * (x * y - z * w); m[5] = 1 - 2 * (x * x + z * z); m[6] = 2 * (y * z + x * w);
    m[8] = 2 * (x * z + y * w); m[9] = 2 * (y * z - x * w); m[10] = 1 - 2 * (x * x + y * y);
}
static void d8_quat_mul(float *o, const float *a, const float *b)     /* D3DX: a then b (b * a of the algebra) */
{
    float r[4] = { b[3] * a[0] + b[0] * a[3] + b[1] * a[2] - b[2] * a[1], b[3] * a[1] - b[0] * a[2] + b[1] * a[3] + b[2] * a[0],
                   b[3] * a[2] + b[0] * a[1] - b[1] * a[0] + b[2] * a[3], b[3] * a[3] - b[0] * a[0] - b[1] * a[1] - b[2] * a[2] };
    memcpy(o, r, 16);
}
static void d8_ypr_quat(float *q, float yaw, float pitch, float roll)
{
    float cy = std::cos(yaw / 2), sy = std::sin(yaw / 2), cp = std::cos(pitch / 2), sp = std::sin(pitch / 2), cr = std::cos(roll / 2), sr = std::sin(roll / 2);
    q[0] = cy * sp * cr + sy * cp * sr; q[1] = sy * cp * cr - cy * sp * sr; q[2] = cy * cp * sr - sy * sp * cr; q[3] = cy * cp * cr + sy * sp * sr;
}
static void d8_mat_quat(float *q, const float *m)
{
    float tr = m[0] + m[5] + m[10];
    if (tr > 0) {
        float s = std::sqrt(tr + 1) * 2;
        q[3] = s / 4; q[0] = (m[6] - m[9]) / s; q[1] = (m[8] - m[2]) / s; q[2] = (m[1] - m[4]) / s;
    } else if (m[0] > m[5] && m[0] > m[10]) {
        float s = std::sqrt(1 + m[0] - m[5] - m[10]) * 2;
        q[3] = (m[6] - m[9]) / s; q[0] = s / 4; q[1] = (m[1] + m[4]) / s; q[2] = (m[8] + m[2]) / s;
    } else if (m[5] > m[10]) {
        float s = std::sqrt(1 + m[5] - m[0] - m[10]) * 2;
        q[3] = (m[8] - m[2]) / s; q[0] = (m[1] + m[4]) / s; q[1] = s / 4; q[2] = (m[6] + m[9]) / s;
    } else {
        float s = std::sqrt(1 + m[10] - m[0] - m[5]) * 2;
        q[3] = (m[1] - m[4]) / s; q[0] = (m[8] + m[2]) / s; q[1] = (m[6] + m[9]) / s; q[2] = s / 4;
    }
}
static void d8_slerp(float *o, const float *a, const float *b, float t)
{
    float c = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3], bb[4] = { b[0], b[1], b[2], b[3] };
    if (c < 0) { c = -c; for (float &x : bb) x = -x; }
    float k0 = 1 - t, k1 = t;
    if (c < 0.9999f) { float th = std::acos(c), s = std::sin(th); k0 = std::sin((1 - t) * th) / s; k1 = std::sin(t * th) / s; }
    for (int i = 0; i < 4; i++) o[i] = k0 * a[i] + k1 * bb[i];
}
static void d8_lookat(float *m, const float *eye, const float *at, const float *up, bool rh)
{
    float z[3] = { at[0] - eye[0], at[1] - eye[1], at[2] - eye[2] };
    if (rh) for (float &c : z) c = -c;
    d8_norm3(z, z);
    float x[3], y[3];
    d8_cross(x, up, z); d8_norm3(x, x);
    d8_cross(y, z, x);
    float r[16] = { x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, -d8_dot3(x, eye), -d8_dot3(y, eye), -d8_dot3(z, eye), 1 };
    memcpy(m, r, 64);
}
static void d8_persp(float *m, float l, float r, float b, float t, float zn, float zf, bool rh)
{
    memset(m, 0, 64);
    m[0] = 2 * zn / (r - l); m[5] = 2 * zn / (t - b);
    m[8] = (l + r) / (l - r); m[9] = (t + b) / (b - t);
    m[10] = zf / (zf - zn); m[11] = 1; m[14] = zn * zf / (zn - zf);
    if (rh) { m[8] = -m[8]; m[9] = -m[9]; m[10] = -m[10]; m[11] = -1; }
}
static void d8_ortho(float *m, float l, float r, float b, float t, float zn, float zf, bool rh)
{
    d8_ident(m);
    m[0] = 2 / (r - l); m[5] = 2 / (t - b); m[10] = 1 / (zf - zn);
    m[12] = (l + r) / (l - r); m[13] = (t + b) / (b - t); m[14] = zn / (zn - zf);
    if (rh) m[10] = -m[10];
}
static void d8_xform4(float *o, const float *v, int n, const float *m)    /* (v, 1) * M; n: the components given */
{
    float x = v[0], y = n > 1 ? v[1] : 0, z = n > 2 ? v[2] : 0, w = n > 3 ? v[3] : 1;
    float r[4];
    for (int j = 0; j < 4; j++) r[j] = x * m[j] + y * m[4 + j] + z * m[8 + j] + w * m[12 + j];
    memcpy(o, r, 16);
}

static vb_i64 d8_math(int ord, vb_i32 argc, vb_dllarg *argv)
{
    D8Arg A[16];
    for (int i = 0; i < argc && i < 16; i++) A[i].a = &argv[i];
    auto V = [&](int i) { return A[i].v(); };
    auto S = [&](int i) { return A[i].f(); };
    float t[16], u[16];
    switch (ord) {
    /* vectors of 2 */
    case 112: { float *v = V(0); return d8_fret(std::sqrt(v[0] * v[0] + v[1] * v[1])); }
    case 113: { float *v = V(0); return d8_fret(v[0] * v[0] + v[1] * v[1]); }
    case 5: { float *a = V(0), *b = V(1); return d8_fret(a[0] * b[0] + a[1] * b[1]); }
    case 6: { float *a = V(0), *b = V(1); return d8_fret(a[0] * b[1] - a[1] * b[0]); }
    /* vectors of 2, 3, 4: the same by their count */
    case 7: case 23: case 38: case 8: case 24: case 39: case 9: case 25: case 40: case 10: case 26: case 41: {
        int n = ord < 23 ? 2 : ord < 38 ? 3 : 4;
        int op = ord < 23 ? ord - 7 : ord < 38 ? ord - 23 : ord - 38;
        float *o = V(0), *a = V(1), *b = V(2);
        for (int i = 0; i < n; i++) {
            float x = a[i], y = b[i];
            t[i] = op == 0 ? x + y : op == 1 ? x - y : op == 2 ? std::min(x, y) : std::max(x, y);
        }
        memcpy(o, t, (size_t)n * 4);
        return 0;
    }
    case 11: case 27: case 42: { int n = ord == 11 ? 2 : ord == 27 ? 3 : 4; float *o = V(0), *a = V(1), s = S(2); for (int i = 0; i < n; i++) o[i] = a[i] * s; return 0; }
    case 12: case 28: case 43: { int n = ord == 12 ? 2 : ord == 28 ? 3 : 4; float *o = V(0), *a = V(1), *b = V(2), s = S(3); for (int i = 0; i < n; i++) t[i] = a[i] + s * (b[i] - a[i]); memcpy(o, t, (size_t)n * 4); return 0; }
    case 13: case 29: case 45: {
        int n = ord == 13 ? 2 : ord == 29 ? 3 : 4; float *o = V(0), *a = V(1), l = 0;
        for (int i = 0; i < n; i++) l += a[i] * a[i];
        l = std::sqrt(l);
        for (int i = 0; i < n; i++) t[i] = l > 0 ? a[i] / l : 0;
        memcpy(o, t, (size_t)n * 4);
        return 0;
    }
    case 14: case 30: case 46: {                 /* Hermite */
        int n = ord == 14 ? 2 : ord == 30 ? 3 : 4; float *o = V(0), *p1 = V(1), *t1 = V(2), *p2 = V(3), *t2 = V(4), s = S(5);
        float s2 = s * s, s3 = s2 * s, h1 = 2 * s3 - 3 * s2 + 1, h2 = -2 * s3 + 3 * s2, h3 = s3 - 2 * s2 + s, h4 = s3 - s2;
        for (int i = 0; i < n; i++) t[i] = h1 * p1[i] + h2 * p2[i] + h3 * t1[i] + h4 * t2[i];
        memcpy(o, t, (size_t)n * 4);
        return 0;
    }
    case 15: case 31: case 47: {                 /* BaryCentric */
        int n = ord == 15 ? 2 : ord == 31 ? 3 : 4; float *o = V(0), *a = V(1), *b = V(2), *c = V(3), f = S(4), g = S(5);
        for (int i = 0; i < n; i++) t[i] = a[i] + f * (b[i] - a[i]) + g * (c[i] - a[i]);
        memcpy(o, t, (size_t)n * 4);
        return 0;
    }
    case 125: case 126: case 127: {             /* CatmullRom */
        int n = ord == 125 ? 2 : ord == 126 ? 3 : 4; float *o = V(0), *p0 = V(1), *p1 = V(2), *p2 = V(3), *p3 = V(4), s = S(5);
        float s2 = s * s, s3 = s2 * s;
        for (int i = 0; i < n; i++)
            t[i] = 0.5f * (2 * p1[i] + (-p0[i] + p2[i]) * s + (2 * p0[i] - 5 * p1[i] + 4 * p2[i] - p3[i]) * s2 + (-p0[i] + 3 * p1[i] - 3 * p2[i] + p3[i]) * s3);
        memcpy(o, t, (size_t)n * 4);
        return 0;
    }
    case 16: case 32: case 48: { int n = ord == 16 ? 2 : ord == 32 ? 3 : 4; d8_xform4(t, V(1), n, V(2)); memcpy(V(0), t, 16); return 0; }
    case 17: case 33: {                          /* TransformCoord: divided by w */
        int n = ord == 17 ? 2 : 3; d8_xform4(t, V(1), n, V(2));
        float w = t[3] != 0 ? t[3] : 1;
        for (int i = 0; i < n; i++) t[i] /= w;
        memcpy(V(0), t, (size_t)n * 4);
        return 0;
    }
    case 18: case 34: {                          /* TransformNormal: w 0 */
        int n = ord == 18 ? 2 : 3; float *v = V(1), *m = V(2);
        float x = v[0], y = v[1], z = n > 2 ? v[2] : 0;
        for (int j = 0; j < n; j++) t[j] = x * m[j] + y * m[4 + j] + z * m[8 + j];
        memcpy(V(0), t, (size_t)n * 4);
        return 0;
    }
    case 19: { float *v = V(0); return d8_fret(std::sqrt(d8_dot3(v, v))); }
    case 20: { float *v = V(0); return d8_fret(d8_dot3(v, v)); }
    case 21: return d8_fret(d8_dot3(V(0), V(1)));
    case 22: d8_cross(V(0), V(1), V(2)); return 0;
    case 128: case 129: {                        /* Project / Unproject */
        float *o = V(0), *v = V(1); DX8_D3DVIEWPORT8 *vp = (DX8_D3DVIEWPORT8 *)A[2].ptr(24);
        float *P = V(3), *Vw = V(4), *W = V(5);
        d8_mmul(t, W, Vw); d8_mmul(t, t, P);
        if (ord == 128) {
            d8_xform4(u, v, 3, t);
            float w = u[3] != 0 ? u[3] : 1;
            o[0] = vp->x + (1 + u[0] / w) * vp->Width / 2; o[1] = vp->y + (1 - u[1] / w) * vp->Height / 2;
            o[2] = vp->MinZ + u[2] / w * (vp->MaxZ - vp->MinZ);
        } else {
            float inv[16]; d8_inverse(inv, t);
            float p[3] = { (v[0] - vp->x) * 2 / vp->Width - 1, 1 - (v[1] - vp->y) * 2 / vp->Height,
                           (v[2] - vp->MinZ) / (vp->MaxZ - vp->MinZ) };
            d8_xform4(u, p, 3, inv);
            float w = u[3] != 0 ? u[3] : 1;
            o[0] = u[0] / w; o[1] = u[1] / w; o[2] = u[2] / w;
        }
        return 0;
    }
    case 35: { float *v = V(0); return d8_fret(std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3])); }
    case 36: { float *v = V(0); return d8_fret(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]); }
    case 37: { float *a = V(0), *b = V(1); return d8_fret(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]); }
    case 44: {                                   /* Vec4Cross */
        float *o = V(0), *u1 = V(1), *v = V(2), *w = V(3);
        float a = v[0] * w[1] - v[1] * w[0], b = v[0] * w[2] - v[2] * w[0], c = v[0] * w[3] - v[3] * w[0];
        float d = v[1] * w[2] - v[2] * w[1], e = v[1] * w[3] - v[3] * w[1], f = v[2] * w[3] - v[3] * w[2];
        t[0] = f * u1[1] - e * u1[2] + d * u1[3]; t[1] = -(f * u1[0]) + c * u1[2] - b * u1[3];
        t[2] = e * u1[0] - c * u1[1] + a * u1[3]; t[3] = -(d * u1[0]) + b * u1[1] - a * u1[2];
        memcpy(o, t, 16);
        return 0;
    }
    /* matrices */
    case 49: d8_ident(V(0)); return 0;
    case 50: { float *m = V(0); d8_ident(t); return memcmp(m, t, 64) == 0 ? 1 : 0; }
    case 51: { float *m = V(0); return d8_fret(d8_inverse(t, m)); }
    case 52: d8_mmul(V(0), V(1), V(2)); return 0;
    case 53: { float *m = V(1); for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) t[i * 4 + j] = m[j * 4 + i]; memcpy(V(0), t, 64); return 0; }
    case 54: {
        float *det = (float *)A[1].ptr(4);
        float d = d8_inverse(t, V(2));
        if (det) *det = d;
        if (d == 0) return 0;
        memcpy(V(0), t, 64);
        return 1;
    }
    case 55: { float *m = V(0); d8_ident(m); m[0] = S(1); m[5] = S(2); m[10] = S(3); return 0; }
    case 56: { float *m = V(0); d8_ident(m); m[12] = S(1); m[13] = S(2); m[14] = S(3); return 0; }
    case 57: case 58: case 59: {
        float *m = V(0), a = S(1), c = std::cos(a), s = std::sin(a);
        d8_ident(m);
        if (ord == 57) { m[5] = c; m[6] = s; m[9] = -s; m[10] = c; }
        else if (ord == 58) { m[0] = c; m[2] = -s; m[8] = s; m[10] = c; }
        else { m[0] = c; m[1] = s; m[4] = -s; m[5] = c; }
        return 0;
    }
    case 60: d8_rot_axis(V(0), V(1), S(2)); return 0;
    case 61: d8_quat_mat(V(0), V(1)); return 0;
    case 62: { float q[4]; d8_ypr_quat(q, S(1), S(2), S(3)); d8_quat_mat(V(0), q); return 0; }
    case 63: {                                   /* Transformation: scaling about a centre with a rotation, rotation, translation */
        float *sc = V(1), *sq = V(2), *s = V(3), *rc = V(4), *rq = V(5), *tr = V(6);
        float m[16]; d8_ident(m);
        auto mul = [&](const float *x) { d8_mmul(m, m, x); };
        float a[16];
        if (sc) { d8_ident(a); a[12] = -sc[0]; a[13] = -sc[1]; a[14] = -sc[2]; mul(a); }
        if (sq) { float q[4] = { -sq[0], -sq[1], -sq[2], sq[3] }; d8_quat_mat(a, q); mul(a); }
        if (s) { d8_ident(a); a[0] = s[0]; a[5] = s[1]; a[10] = s[2]; mul(a); }
        if (sq) { d8_quat_mat(a, sq); mul(a); }
        if (sc) { d8_ident(a); a[12] = sc[0]; a[13] = sc[1]; a[14] = sc[2]; mul(a); }
        if (rc) { d8_ident(a); a[12] = -rc[0]; a[13] = -rc[1]; a[14] = -rc[2]; mul(a); }
        if (rq) { d8_quat_mat(a, rq); mul(a); }
        if (rc) { d8_ident(a); a[12] = rc[0]; a[13] = rc[1]; a[14] = rc[2]; mul(a); }
        if (tr) { d8_ident(a); a[12] = tr[0]; a[13] = tr[1]; a[14] = tr[2]; mul(a); }
        memcpy(V(0), m, 64);
        return 0;
    }
    case 64: {                                   /* AffineTransformation */
        float s = S(1), *rc = V(2), *rq = V(3), *tr = V(4), m[16], a[16];
        d8_ident(m); m[0] = m[5] = m[10] = s;
        if (rc) { d8_ident(a); a[12] = -rc[0]; a[13] = -rc[1]; a[14] = -rc[2]; d8_mmul(m, m, a); }
        if (rq) { d8_quat_mat(a, rq); d8_mmul(m, m, a); }
        if (rc) { d8_ident(a); a[12] = rc[0]; a[13] = rc[1]; a[14] = rc[2]; d8_mmul(m, m, a); }
        if (tr) { m[12] += tr[0]; m[13] += tr[1]; m[14] += tr[2]; }
        memcpy(V(0), m, 64);
        return 0;
    }
    case 65: case 66: d8_lookat(V(0), V(1), V(2), V(3), ord == 65); return 0;
    case 67: case 68: { float w = S(1), h = S(2); d8_persp(V(0), -w / 2 * 1, w / 2, -h / 2, h / 2, S(3), S(4), ord == 67);
        /* (PerspectiveLH: 2zn/w, 2zn/h) */
        return 0; }
    case 69: case 70: {
        float fy = S(1), asp = S(2), zn = S(3), zf = S(4), *m = V(0);
        /* (the aspect of D3DX 8 is the height over the width: xs = ys * aspect, VB6 oracle DEV-20/rd30) */
        float ys = 1 / std::tan(fy / 2), xs = ys * asp;
        memset(m, 0, 64);
        m[0] = xs; m[5] = ys; m[10] = zf / (zf - zn); m[11] = 1; m[14] = -zn * zf / (zf - zn);
        if (ord == 69) { m[10] = -m[10]; m[11] = -1; }
        return 0;
    }
    case 71: case 72: d8_persp(V(0), S(1), S(2), S(3), S(4), S(5), S(6), ord == 71); return 0;
    case 73: case 74: { float w = S(1), h = S(2); d8_ortho(V(0), -w / 2, w / 2, -h / 2, h / 2, S(3), S(4), ord == 73); return 0; }
    case 75: case 76: d8_ortho(V(0), S(1), S(2), S(3), S(4), S(5), S(6), ord == 75); return 0;
    case 77: {                                   /* Shadow */
        float *l = V(1), *pl = V(2), p[4];
        float n = std::sqrt(pl[0] * pl[0] + pl[1] * pl[1] + pl[2] * pl[2]);
        for (int i = 0; i < 4; i++) p[i] = n > 0 ? pl[i] / n : pl[i];
        float d = p[0] * l[0] + p[1] * l[1] + p[2] * l[2] + p[3] * l[3];
        float *m = V(0);
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++) m[i * 4 + j] = (i == j ? d : 0) - l[j] * p[i];
        return 0;
    }
    case 78: {                                   /* Reflect */
        float *pl = V(1), p[4], n = std::sqrt(pl[0] * pl[0] + pl[1] * pl[1] + pl[2] * pl[2]);
        for (int i = 0; i < 4; i++) p[i] = n > 0 ? pl[i] / n : pl[i];
        float *m = V(0);
        d8_ident(m);
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m[i * 4 + j] -= 2 * p[i] * p[j];
        for (int j = 0; j < 3; j++) m[12 + j] = -2 * p[3] * p[j];
        return 0;
    }
    /* quaternions */
    case 79: { float *q = V(0); return d8_fret(std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3])); }
    case 80: { float *q = V(0); return d8_fret(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]); }
    case 134: { float *a = V(0), *b = V(1); return d8_fret(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]); }
    case 81: { float *q = V(0); q[0] = q[1] = q[2] = 0; q[3] = 1; return 0; }
    case 82: { float *q = V(0); return q[0] == 0 && q[1] == 0 && q[2] == 0 && q[3] == 1 ? 1 : 0; }
    case 83: { float *o = V(0), *q = V(1); t[0] = -q[0]; t[1] = -q[1]; t[2] = -q[2]; t[3] = q[3]; memcpy(o, t, 16); return 0; }
    case 84: {
        float *q = V(0), *ax = V(1), *an = (float *)A[2].ptr(4);
        if (ax) { ax[0] = q[0]; ax[1] = q[1]; ax[2] = q[2]; }
        if (an) *an = 2 * std::acos(std::max(-1.0f, std::min(1.0f, q[3])));
        return 0;
    }
    case 85: d8_mat_quat(V(0), V(1)); return 0;
    case 86: { float n[3]; d8_norm3(n, V(1)); float a = S(2) / 2, s = std::sin(a); float *q = V(0); q[0] = n[0] * s; q[1] = n[1] * s; q[2] = n[2] * s; q[3] = std::cos(a); return 0; }
    case 87: d8_ypr_quat(V(0), S(1), S(2), S(3)); return 0;
    case 88: d8_quat_mul(V(0), V(1), V(2)); return 0;
    case 89: { float *q = V(1), l = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]); for (int i = 0; i < 4; i++) t[i] = l > 0 ? q[i] / l : 0; memcpy(V(0), t, 16); return 0; }
    case 90: { float *q = V(1), l = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]; t[0] = -q[0] / l; t[1] = -q[1] / l; t[2] = -q[2] / l; t[3] = q[3] / l; memcpy(V(0), t, 16); return 0; }
    case 91: {                                   /* Ln (a unit quaternion) */
        float *q = V(1), th = std::acos(std::max(-1.0f, std::min(1.0f, q[3]))), s = std::sin(th);
        for (int i = 0; i < 3; i++) t[i] = s > 1e-6f ? q[i] * th / s : q[i];
        t[3] = 0; memcpy(V(0), t, 16); return 0;
    }
    case 92: {                                   /* Exp */
        float *q = V(1), th = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]), s = std::sin(th);
        for (int i = 0; i < 3; i++) t[i] = th > 1e-6f ? q[i] * s / th : q[i];
        t[3] = std::cos(th); memcpy(V(0), t, 16); return 0;
    }
    case 93: d8_slerp(V(0), V(1), V(2), S(3)); return 0;
    case 94: {                                   /* Squad */
        float s = S(5), a[4], b[4];
        d8_slerp(a, V(1), V(4), s); d8_slerp(b, V(2), V(3), s); d8_slerp(V(0), a, b, 2 * s * (1 - s));
        return 0;
    }
    case 95: {                                   /* BaryCentric (quaternions) */
        float f = S(4), g = S(5), a[4], b[4];
        if (f + g == 0) { memcpy(V(0), V(1), 16); return 0; }
        d8_slerp(a, V(1), V(2), f + g); d8_slerp(b, V(1), V(3), f + g); d8_slerp(V(0), a, b, g / (f + g));
        return 0;
    }
    /* planes */
    case 96: { float *a = V(0), *b = V(1); return d8_fret(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]); }
    case 97: { float *p = V(0), *v = V(1); return d8_fret(p[0] * v[0] + p[1] * v[1] + p[2] * v[2] + p[3]); }
    case 98: { float *p = V(0), *v = V(1); return d8_fret(p[0] * v[0] + p[1] * v[1] + p[2] * v[2]); }
    case 99: { float *p = V(1), n = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]); for (int i = 0; i < 4; i++) t[i] = n > 0 ? p[i] / n : p[i]; memcpy(V(0), t, 16); return 0; }
    case 100: {
        float *o = V(0), *p = V(1), *a = V(2), *b = V(3), d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
        float den = p[0] * d[0] + p[1] * d[1] + p[2] * d[2];
        if (den == 0) return 0;
        float k = -(p[0] * a[0] + p[1] * a[1] + p[2] * a[2] + p[3]) / den;
        o[0] = a[0] + k * d[0]; o[1] = a[1] + k * d[1]; o[2] = a[2] + k * d[2];
        return 1;
    }
    case 101: { float *o = V(0), *pt = V(1), *n = V(2); t[0] = n[0]; t[1] = n[1]; t[2] = n[2]; t[3] = -d8_dot3(pt, n); memcpy(o, t, 16); return 0; }
    case 102: {
        float *a = V(1), *b = V(2), *c = V(3), e1[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, e2[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] }, n[3];
        d8_cross(n, e1, e2); d8_norm3(n, n);
        t[0] = n[0]; t[1] = n[1]; t[2] = n[2]; t[3] = -d8_dot3(n, a); memcpy(V(0), t, 16);
        return 0;
    }
    case 103: {                                  /* PlaneTransform: by the inverse transpose */
        float inv[16]; d8_inverse(inv, V(2));
        float *p0 = V(1), p[4];
        /* (the plane normalized first: VB6 oracle rd31) */
        float nl = std::sqrt(p0[0] * p0[0] + p0[1] * p0[1] + p0[2] * p0[2]);
        for (int i = 0; i < 4; i++) p[i] = nl > 0 ? p0[i] / nl : p0[i];
        for (int j = 0; j < 4; j++) t[j] = p[0] * inv[j * 4] + p[1] * inv[j * 4 + 1] + p[2] * inv[j * 4 + 2] + p[3] * inv[j * 4 + 3];
        memcpy(V(0), t, 16);
        return 0;
    }
    /* colours */
    case 104: { float *c = V(1); t[0] = 1 - c[0]; t[1] = 1 - c[1]; t[2] = 1 - c[2]; t[3] = c[3]; memcpy(V(0), t, 16); return 0; }
    case 105: case 106: case 108: {
        float *a = V(1), *b = V(2);
        for (int i = 0; i < 4; i++) t[i] = ord == 105 ? a[i] + b[i] : ord == 106 ? a[i] - b[i] : a[i] * b[i];
        memcpy(V(0), t, 16);
        return 0;
    }
    case 107: { float *a = V(1), s = S(2); for (int i = 0; i < 4; i++) t[i] = a[i] * s; memcpy(V(0), t, 16); return 0; }
    case 109: { float *a = V(1), *b = V(2), s = S(3); for (int i = 0; i < 4; i++) t[i] = a[i] + s * (b[i] - a[i]); memcpy(V(0), t, 16); return 0; }
    case 110: {
        float *c = V(1), s = S(2), g = c[0] * 0.2125f + c[1] * 0.7154f + c[2] * 0.0721f;
        for (int i = 0; i < 3; i++) t[i] = g + s * (c[i] - g);
        t[3] = c[3]; memcpy(V(0), t, 16); return 0;
    }
    case 111: { float *c = V(1), s = S(2); for (int i = 0; i < 3; i++) t[i] = 0.5f + s * (c[i] - 0.5f); t[3] = c[3]; memcpy(V(0), t, 16); return 0; }
    case 130: return (vb_i64)(vb_i32)(((vb_u32)(A[3].l() & 255) << 24) | ((A[0].l() & 255) << 16) | ((A[1].l() & 255) << 8) | (A[2].l() & 255));
    case 131: return (vb_i64)(vb_i32)(((vb_u32)(A[0].l() & 255) << 24) | ((A[1].l() & 255) << 16) | ((A[2].l() & 255) << 8) | (A[3].l() & 255));
    case 132: return (vb_i64)(vb_i32)(0xFF000000u | ((A[0].l() & 255) << 16) | ((A[1].l() & 255) << 8) | (A[2].l() & 255));
    case 133: {
        auto b = [](float x) { int v = (int)(x * 255.0f); return v < 0 ? 0 : v > 255 ? 255 : v; };   /* (truncated: rd31) */
        return (vb_i64)(vb_i32)(((vb_u32)b(S(3)) << 24) | (b(S(0)) << 16) | (b(S(1)) << 8) | b(S(2)));
    }
    }
    return 0;
}

#include "dx8_shader.inc"
#include "dx8_d3d.inc"
#include "dx8_d3dx.inc"
#include "dx8_xfile.inc"
#include "dx8_sound.inc"
#include "dx8_music.inc"
#include "dx_serial.inc"                         /* (the serial and modem service providers of DirectPlay, Phase 55) */
#include "dx8_play.inc"
#include "dx8_lobby.inc"
#include "dx_play4.inc"                           /* (DirectPlay 4 of DirectX 7, Phase 35) */
#include "dx8_fx.inc"

/* the D3DAUX procedures: the data of buffers (a ByRef object: the number of its ObjPtr), DXCopyMemory */
static vbobj d8_byref_obj(vb_dllarg *a)
{
    if (a->kind == VBD_PTR && a->p) { vb_i64 n = *(vb_i64 *)a->p; return n ? (vbobj)vb_ptr_resolve(n, (vb_i32)sizeof(vbobjh)) : nullptr; }
    if (a->kind == VBD_OREF && a->p) return *(vbobj *)a->p;
    if (a->kind == VBD_INT && a->i) {            /* an interface pointer of ours, or the number of an ObjPtr */
        dxif *p = (dxif *)(intptr_t)a->i;
        if (dx_live.count(p)) return p->owner;
        return (vbobj)vb_ptr_resolve(a->i, (vb_i32)sizeof(vbobjh));
    }
    return nullptr;
}
static vb_i64 d8_aux(int ord, vb_i32 argc, vb_dllarg *argv)
{
    if (ord == 139) {                            /* DXCopyMemory dest, src, size */
        if (argc < 3) return DXE_INVALIDARG;
        vb_i32 n = D8Arg{ &argv[2] }.l();
        void *d = D8Arg{ &argv[0] }.ptr(n), *s = D8Arg{ &argv[1] }.ptr(n);
        if (!d || !s || n < 0) return DXE_INVALIDARG;
        memmove(d, s, (size_t)n);
        return 0;
    }
    if (argc < 5) return DXE_INVALIDARG;
    vbobj o = d8_byref_obj(&argv[0]);
    dxif *p = o && dx_ours(o) ? dx_if(o) : nullptr;
    D8Buf *b = nullptr;
    if (ord >= 135) {                            /* the buffers of a D3DXMesh */
        D8Mesh *m = dx_impl<D8Mesh>(p);
        if (m) b = dx_impl<D8Buf>(ord == 135 || ord == 136 ? m->vb : m->ib);
    } else b = dx_impl<D8Buf>(p);
    vb_i32 off = D8Arg{ &argv[1] }.l(), n = D8Arg{ &argv[2] }.l();
    void *data = D8Arg{ &argv[4] }.ptr(n);
    if (!b || !data || off < 0 || n < 0 || (size_t)off + (size_t)n > b->mem.size()) return D3DERR8_INVALIDCALL;
    bool set = ord == 114 || ord == 116 || ord == 135 || ord == 137;
    if (set) memcpy(b->mem.data() + off, data, (size_t)n); else memcpy(data, b->mem.data() + off, (size_t)n);
    return 0;
}

#include "dx8_tab.inc"
static bool d8_is8(const dxobj *o)
{
    for (const auto &x : dx8_ifaces) if (o->itf.vtbl == x.vtbl) return true;
    return false;
}

/* the procedures of "dx8vb.dll" by ordinal (#n) */
template <int N> static vb_i64 d8_api_n(vb_i32 argc, vb_dllarg *argv)
{
    if ((N >= 114 && N <= 117) || (N >= 135 && N <= 139)) return d8_aux(N, argc, argv);
    if (N >= 120 && N <= 124) return d8_bufapi(N, argc, argv);
    return d8_math(N, argc, argv);
}
template <int... I> struct D8Seq {};
template <int N, int... I> struct D8Gen : D8Gen<N - 1, N - 1, I...> {};
template <int... I> struct D8Gen<0, I...> { typedef D8Seq<I...> type; };
template <int... I> static vb_apiext d8_api_at(int n, D8Seq<I...>)
{
    static const vb_apiext t[] = { d8_api_n<I>... };
    return n >= 0 && n < (int)sizeof...(I) ? t[n] : nullptr;
}
static vb_apiext dx8_api(const char *lib, const char *name)
{
    if (strcmp(lib, "dx8vb") || !name || name[0] != '#') return nullptr;
    int n = atoi(name + 1);
    if (n < 5 || n > 139) return nullptr;
    return d8_api_at(n, D8Gen<140>::type());
}

static int dx8_iface_index(const char *name)
{
    for (size_t i = 0; i < sizeof dx8_ifaces / sizeof dx8_ifaces[0]; i++) if (!strcmp(dx8_ifaces[i].name, name)) return (int)i;
    return -1;
}
static dxif *dx8_new(const char *iface, DxImpl *impl)
{
    int i = dx8_iface_index(iface);
    if (i < 0) { delete impl; return nullptr; }
    vbobj o = vb_onew(dx8_ifaces[i].cls);
    if (!o) { delete impl; return nullptr; }
    dxobj *d = (dxobj *)o;
    d->itf.vtbl = dx8_ifaces[i].vtbl;
    d->itf.owner = o;
    d->impl = impl;
    dx_live.insert(&d->itf);
    const vb_comvt *const *cvs = dx8_ifaces[i].cls->comvts;   /* the other interfaces of the object (dxgen MORE8) */
    for (int k = 0; k < DX_MORE && cvs && cvs[0] && cvs[k + 1]; k++) {
        d->more[k] = dxif{ cvs[k + 1]->vtbl, o, 0, 0 };
        dx_live.insert(&d->more[k]);
    }
    vb_oaddref(o);
    return &d->itf;
}

/* DxVBLibA.DirectX8 and DxVBLibA.D3DX8: New DirectX8, New D3DX8 (cgen.OWN_COCLASSES) */
struct D8X8 : DxImpl {};
static void dx8_init(vbobj o)
{
    ensure_app();
    dxobj *d = (dxobj *)o;
    d->itf.vtbl = dx8vt_IDirectX8;
    d->itf.owner = o;
    d->impl = new D8X8;
    dx_live.insert(&d->itf);
}
extern "C" const vb_class *vb_dx8_class(void)
{
    static vb_class c;
    if (!c.name) {
        c = dx8cls_IDirectX8;
        c.init = dx8_init;
        vb_ownif = &dx_ownif_ops;
    }
    return &c;
}
static void d3dx8_init(vbobj o)
{
    ensure_app();
    dxobj *d = (dxobj *)o;
    d->itf.vtbl = dx8vt_ID3DX8;
    d->itf.owner = o;
    d->impl = new D8X;
    dx_live.insert(&d->itf);
}
extern "C" const vb_class *vb_d3dx8_class(void)
{
    static vb_class c;
    if (!c.name) {
        c = dx8cls_ID3DX8;
        c.init = d3dx8_init;
        vb_ownif = &dx_ownif_ops;
    }
    return &c;
}
