/* dx_misc.inc - DirectX7 (the object of New DirectX7) and its helpers: TickCount, GetWindowRect, colors, events
 * (DirectXEvent of Implements), the math of vectors, matrices and quaternions, the enumerations of the drivers
 * (part of dx.inc) */

/* ---------------------------------------------------------------- events: dx.CreateEvent(Me), dx.SetEvent */
struct DxEvent { vbobj sink; bool pending = false; };
static std::map<vb_i32, DxEvent> dx_events;
static vb_i32 dx_event_next = 0x00D0E010;
/* DXCallback(eventid) of the program's object that implements DirectXEvent (the slot of its vb_comvt) */
#pragma push_macro("slots")
#undef slots
static void dx_event_call(vb_i32 id)
{
    auto it = dx_events.find(id);
    if (it == dx_events.end() || !it->second.sink) return;
    it->second.pending = false;
    vbobj o = it->second.sink;
    const vb_comvt *const *cvs = o->cls->comvts;
    for (int i = 0; cvs && cvs[i]; i++) {
        if (strcasecmp(cvs[i]->iid, "{FAFA35B0-8B72-11D2-90B2-00C04FC2C602}")) continue;
        for (vb_i32 k = 0; k < cvs[i]->nslots; k++)
            if (!strcmp(cvs[i]->slots[k].name, "dxcallback")) {
                vb_oaddref(o);
                vb_i32 mk = vb_mark();
                vbvar a = vb_v_l(id);
                cvs[i]->slots[k].fn(o, 1, &a);
                vb_release(mk);
                vb_orelease(o);
                return;
            }
    }
}
#pragma pop_macro("slots")
/* an event is set (SetEvent, a position of a sound buffer, a change of an input device): its callback runs from the
   loop of the program, as the thread of dx7vb.dll calls it while the program waits */
static void dx_event_set(vb_i32 id)
{
    auto it = dx_events.find(id);
    if (it == dx_events.end() || it->second.pending) return;
    it->second.pending = true;
    QTimer::singleShot(0, [id]() { dx_event_call(id); });
}

struct DxX7 : DxImpl {};

DXM(IDirectX7, CreateEvent)(dxif *self, dxif *event, vb_i32 *h)
{
    (void)self;
    if (!event || !event->owner) return DXE_INVALIDARG;
    vb_i32 id = dx_event_next; dx_event_next += 4;
    vb_oaddref(event->owner);
    dx_events[id].sink = event->owner;
    *h = id;
    return DX_OK;
}
DXM(IDirectX7, SetEvent)(dxif *self, vb_i32 eventid)
{
    (void)self;
    dx_event_set(eventid);                       /* (an event that is not there, or no longer: nothing, as dx7vb) */
    return DX_OK;
}
DXM(IDirectX7, DestroyEvent)(dxif *self, vb_i32 eventid)
{
    (void)self;
    auto it = dx_events.find(eventid);
    if (it == dx_events.end()) return DXE_INVALIDARG;
    vbobj o = it->second.sink;
    dx_events.erase(it);
    if (o) vb_orelease(o);
    return DX_OK;
}

/* ---------------------------------------------------------------- simple ones */
DXM(IDirectX7, TickCount)(dxif *self, vb_i32 *retV) { (void)self; *retV = dx_ticks(); return DX_OK; }
static int dx_desktop_bpp() { return 32; }
DXM(IDirectX7, SystemBpp)(dxif *self, vb_i32 *retV) { (void)self; *retV = dx_desktop_bpp(); return DX_OK; }
/* the rectangle of a window on the screen: a form with its frame, a control with its border */
static QRect dx_window_rect(vb_i32 hwnd)
{
    QWidget *w = widget_of_hwnd(hwnd);
    if (!w) return QRect();
    if (w->isWindow()) return w->frameGeometry();
    return QRect(w->mapToGlobal(QPoint(0, 0)), w->size());
}
DXM(IDirectX7, GetWindowRect)(dxif *self, vb_i32 hwnd, DX_RECT *r)
{
    (void)self;
    QRect q = dx_window_rect(hwnd);
    if (q.isNull()) return DXE_INVALIDARG;
    r->Left = q.left(); r->Top = q.top(); r->Right = q.left() + q.width(); r->Bottom = q.top() + q.height();
    return DX_OK;
}
/* the colors of Direct3D: A, R, G, B in the bytes of a Long, from 0..1 */
static vb_i32 dx_cbyte(float v) { return v <= 0 ? 0 : v >= 1 ? 255 : (vb_i32)(v * 255.0f); }
DXM(IDirectX7, CreateColorRGB)(dxif *self, float r, float g, float b, vb_i32 *color)
{ (void)self; *color = (vb_i32)(0xFF000000u | (vb_u32)(dx_cbyte(r) << 16 | dx_cbyte(g) << 8 | dx_cbyte(b))); return DX_OK; }
DXM(IDirectX7, CreateColorRGBA)(dxif *self, float r, float g, float b, float a, vb_i32 *color)
{ (void)self; *color = (vb_i32)((vb_u32)dx_cbyte(a) << 24 | (vb_u32)(dx_cbyte(r) << 16 | dx_cbyte(g) << 8 | dx_cbyte(b))); return DX_OK; }
DXM(IDirectX7, ColorGetAlpha)(dxif *self, vb_i32 c, float *ret) { (void)self; *ret = ((vb_u32)c >> 24 & 255) / 255.0f; return DX_OK; }
DXM(IDirectX7, ColorGetRed)(dxif *self, vb_i32 c, float *ret) { (void)self; *ret = ((vb_u32)c >> 16 & 255) / 255.0f; return DX_OK; }
DXM(IDirectX7, ColorGetGreen)(dxif *self, vb_i32 c, float *ret) { (void)self; *ret = ((vb_u32)c >> 8 & 255) / 255.0f; return DX_OK; }
DXM(IDirectX7, ColorGetBlue)(dxif *self, vb_i32 c, float *ret) { (void)self; *ret = ((vb_u32)c & 255) / 255.0f; return DX_OK; }
DXM(IDirectX7, CreateNewGuid)(dxif *self, vb_wchar **retGuid)
{
    (void)self;
    *retGuid = dx_bstr(QUuid::createUuid().toString().toUpper());
    return DX_OK;
}

/* ---------------------------------------------------------------- the drivers: one display, one sound device */
struct DxEnum : DxImpl { QStringList names, descs, guids; };
static DXHR dx_enum_get(dxif *self, vb_i32 index, int what, vb_wchar **ret)
{
    DxEnum *e = dx_impl<DxEnum>(self);
    if (!e || index < 1 || index > e->names.size()) return DXE_INVALIDARG;   /* (1-based, as dx7vb) */
    const QStringList &l = what == 0 ? e->names : what == 1 ? e->descs : e->guids;
    *ret = dx_bstr(l[index - 1]);
    return DX_OK;
}
DXM(DirectDrawEnum, GetCount)(dxif *self, vb_i32 *count) { DxEnum *e = dx_impl<DxEnum>(self); *count = e ? (vb_i32)e->names.size() : 0; return DX_OK; }
DXM(DirectDrawEnum, GetName)(dxif *self, vb_i32 index, vb_wchar **ret) { return dx_enum_get(self, index, 0, ret); }
DXM(DirectDrawEnum, GetDescription)(dxif *self, vb_i32 index, vb_wchar **ret) { return dx_enum_get(self, index, 1, ret); }
DXM(DirectDrawEnum, GetGuid)(dxif *self, vb_i32 index, vb_wchar **guid) { return dx_enum_get(self, index, 2, guid); }
DXM(DirectDrawEnum, GetMonitorHandle)(dxif *self, vb_i32 index, vb_i32 *ret)
{
    DxEnum *e = dx_impl<DxEnum>(self);
    if (!e || index < 1 || index > e->names.size()) return DXE_INVALIDARG;
    *ret = 0;
    return DX_OK;
}
DXM(IDirectX7, GetDDEnum)(dxif *self, dxif **ret)
{
    (void)self;
    DxEnum *e = new DxEnum;
    e->names << "display"; e->descs << "Primary Display Driver"; e->guids << "";
    *ret = dx_new("DirectDrawEnum", e);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}

/* ---------------------------------------------------------------- vectors, matrices, quaternions (D3DRM's helpers) */
static float dx_dot(const DX_D3DVECTOR *a, const DX_D3DVECTOR *b) { return a->x * b->x + a->y * b->y + a->z * b->z; }
static DX_D3DVECTOR dx_cross(const DX_D3DVECTOR *a, const DX_D3DVECTOR *b)
{ DX_D3DVECTOR r; r.x = a->y * b->z - a->z * b->y; r.y = a->z * b->x - a->x * b->z; r.z = a->x * b->y - a->y * b->x; return r; }
static void dx_normalize(DX_D3DVECTOR *v)
{
    float m = std::sqrt(dx_dot(v, v));
    if (m > 0) { v->x /= m; v->y /= m; v->z /= m; }
}
DXM(IDirectX7, VectorAdd)(dxif *self, DX_D3DVECTOR *v, DX_D3DVECTOR *a, DX_D3DVECTOR *b)
{ (void)self; DX_D3DVECTOR r = { a->x + b->x, a->y + b->y, a->z + b->z }; *v = r; return DX_OK; }
DXM(IDirectX7, VectorSubtract)(dxif *self, DX_D3DVECTOR *v, DX_D3DVECTOR *a, DX_D3DVECTOR *b)
{ (void)self; DX_D3DVECTOR r = { a->x - b->x, a->y - b->y, a->z - b->z }; *v = r; return DX_OK; }
DXM(IDirectX7, VectorCrossProduct)(dxif *self, DX_D3DVECTOR *v, DX_D3DVECTOR *a, DX_D3DVECTOR *b)
{ (void)self; *v = dx_cross(a, b); return DX_OK; }
DXM(IDirectX7, VectorDotProduct)(dxif *self, DX_D3DVECTOR *a, DX_D3DVECTOR *b, float *ret) { (void)self; *ret = dx_dot(a, b); return DX_OK; }
DXM(IDirectX7, VectorModulus)(dxif *self, DX_D3DVECTOR *a, float *ret) { (void)self; *ret = std::sqrt(dx_dot(a, a)); return DX_OK; }
DXM(IDirectX7, VectorNormalize)(dxif *self, DX_D3DVECTOR *v) { (void)self; dx_normalize(v); return DX_OK; }
DXM(IDirectX7, VectorCopy)(dxif *self, DX_D3DVECTOR *d, DX_D3DVECTOR *s) { (void)self; *d = *s; return DX_OK; }
DXM(IDirectX7, VectorScale)(dxif *self, DX_D3DVECTOR *d, DX_D3DVECTOR *a, float f)
{ (void)self; DX_D3DVECTOR r = { a->x * f, a->y * f, a->z * f }; *d = r; return DX_OK; }
DXM(IDirectX7, VectorRandom)(dxif *self, DX_D3DVECTOR *v)
{
    (void)self;
    do {
        v->x = (float)(rand() / (double)RAND_MAX * 2 - 1); v->y = (float)(rand() / (double)RAND_MAX * 2 - 1);
        v->z = (float)(rand() / (double)RAND_MAX * 2 - 1);
    } while (dx_dot(v, v) < 1e-6f);
    dx_normalize(v);
    return DX_OK;
}
/* D3DRMVectorReflect: the ray reflected about the normal (d = 2 (n.r) n - r) */
DXM(IDirectX7, VectorReflect)(dxif *self, DX_D3DVECTOR *d, DX_D3DVECTOR *ray, DX_D3DVECTOR *n)
{
    (void)self;
    float k = 2 * dx_dot(ray, n);
    DX_D3DVECTOR r = { k * n->x - ray->x, k * n->y - ray->y, k * n->z - ray->z };
    *d = r;
    return DX_OK;
}
/* D3DRMVectorRotate: v about the axis by theta (radians) */
DXM(IDirectX7, VectorRotate)(dxif *self, DX_D3DVECTOR *d, DX_D3DVECTOR *v, DX_D3DVECTOR *axis, float theta)
{
    (void)self;
    DX_D3DVECTOR a = *axis; dx_normalize(&a);
    float c = std::cos(theta), s = std::sin(theta), k = dx_dot(&a, v) * (1 - c);
    DX_D3DVECTOR x = dx_cross(&a, v);
    DX_D3DVECTOR r = { v->x * c + x.x * s + a.x * k, v->y * c + x.y * s + a.y * k, v->z * c + x.z * s + a.z * k };
    *d = r;
    return DX_OK;
}
static void dx_identity(DX_D3DMATRIX *m)
{
    memset(m, 0, sizeof *m);
    m->rc11 = m->rc22 = m->rc33 = m->rc44 = 1;
}
DXM(IDirectX7, IdentityMatrix)(dxif *self, DX_D3DMATRIX *m) { (void)self; dx_identity(m); return DX_OK; }
DXM(IDirectX7, ZeroMatrix)(dxif *self, DX_D3DMATRIX *m) { (void)self; memset(m, 0, sizeof *m); return DX_OK; }
DXM(IDirectX7, CopyMatrix)(dxif *self, DX_D3DMATRIX *d, DX_D3DMATRIX *s) { (void)self; *d = *s; return DX_OK; }
/* dx7vb's rotations are the transposes of D3DUtil's (VB6 oracle rd22) */
DXM(IDirectX7, RotateXMatrix)(dxif *self, DX_D3DMATRIX *m, float a)
{ (void)self; dx_identity(m); m->rc22 = std::cos(a); m->rc23 = -std::sin(a); m->rc32 = std::sin(a); m->rc33 = std::cos(a); return DX_OK; }
DXM(IDirectX7, RotateYMatrix)(dxif *self, DX_D3DMATRIX *m, float a)
{ (void)self; dx_identity(m); m->rc11 = std::cos(a); m->rc13 = std::sin(a); m->rc31 = -std::sin(a); m->rc33 = std::cos(a); return DX_OK; }
DXM(IDirectX7, RotateZMatrix)(dxif *self, DX_D3DMATRIX *m, float a)
{ (void)self; dx_identity(m); m->rc11 = std::cos(a); m->rc12 = -std::sin(a); m->rc21 = std::sin(a); m->rc22 = std::cos(a); return DX_OK; }
static void dx_matmul(DX_D3DMATRIX *d, const DX_D3DMATRIX *a, const DX_D3DMATRIX *b)
{
    const float *A = &a->rc11, *B = &b->rc11;
    float r[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r[i * 4 + j] = A[i * 4] * B[j] + A[i * 4 + 1] * B[4 + j] + A[i * 4 + 2] * B[8 + j] + A[i * 4 + 3] * B[12 + j];
    memcpy(&d->rc11, r, sizeof r);
}
DXM(IDirectX7, MatrixMultiply)(dxif *self, DX_D3DMATRIX *d, DX_D3DMATRIX *a, DX_D3DMATRIX *b) { (void)self; dx_matmul(d, a, b); return DX_OK; }
/* D3DUtil_SetProjectionMatrix of the SDK (aspect 1) */
DXM(IDirectX7, ProjectionMatrix)(dxif *self, DX_D3DMATRIX *m, float n, float f, float fov)
{
    (void)self;
    if (std::fabs(f - n) < 0.01f || std::fabs(std::sin(fov / 2)) < 0.01f) return DXE_INVALIDARG;
    float c = std::cos(fov / 2), s = std::sin(fov / 2), q = s / (1.0f - n / f);
    memset(m, 0, sizeof *m);
    m->rc11 = c; m->rc22 = c; m->rc33 = q; m->rc34 = s; m->rc43 = -q * n;
    return DX_OK;
}
/* D3DUtil_SetViewMatrix of the SDK, then the roll about the line of sight */
DXM(IDirectX7, ViewMatrix)(dxif *self, DX_D3DMATRIX *m, DX_D3DVECTOR *from, DX_D3DVECTOR *at, DX_D3DVECTOR *up, float roll)
{
    (void)self;
    DX_D3DVECTOR v = { at->x - from->x, at->y - from->y, at->z - from->z };
    float len = std::sqrt(dx_dot(&v, &v));
    if (len < 1e-6f) return DXE_INVALIDARG;
    v.x /= len; v.y /= len; v.z /= len;
    float d = dx_dot(up, &v);
    DX_D3DVECTOR u = { up->x - d * v.x, up->y - d * v.y, up->z - d * v.z };
    len = std::sqrt(dx_dot(&u, &u));
    if (len < 1e-6f) {
        DX_D3DVECTOR y = { 0, 1, 0 };
        d = v.y; u.x = y.x - d * v.x; u.y = y.y - d * v.y; u.z = y.z - d * v.z;
        len = std::sqrt(dx_dot(&u, &u));
        if (len < 1e-6f) { DX_D3DVECTOR z = { 0, 0, 1 }; d = v.z; u.x = z.x - d * v.x; u.y = z.y - d * v.y; u.z = z.z - d * v.z; len = std::sqrt(dx_dot(&u, &u)); }
        if (len < 1e-6f) return DXE_INVALIDARG;
    }
    u.x /= len; u.y /= len; u.z /= len;
    DX_D3DVECTOR r = dx_cross(&u, &v);
    dx_identity(m);
    m->rc11 = r.x; m->rc12 = u.x; m->rc13 = v.x;
    m->rc21 = r.y; m->rc22 = u.y; m->rc23 = v.y;
    m->rc31 = r.z; m->rc32 = u.z; m->rc33 = v.z;
    m->rc41 = -dx_dot(from, &r); m->rc42 = -dx_dot(from, &u); m->rc43 = -dx_dot(from, &v);
    if (roll != 0) {
        DX_D3DMATRIX z; dx_identity(&z);
        z.rc11 = std::cos(-roll); z.rc12 = std::sin(-roll); z.rc21 = -std::sin(-roll); z.rc22 = std::cos(-roll);
        dx_matmul(m, m, &z);
    }
    return DX_OK;
}
DXM(IDirectX7, QuaternionRotation)(dxif *self, DX_D3DRMQUATERNION *q, DX_D3DVECTOR *axis, float theta)
{
    (void)self;
    DX_D3DVECTOR a = *axis; dx_normalize(&a);
    float s = std::sin(theta / 2);
    q->s = std::cos(theta / 2); q->v.x = a.x * s; q->v.y = a.y * s; q->v.z = a.z * s;
    return DX_OK;
}
DXM(IDirectX7, QuaternionMultiply)(dxif *self, DX_D3DRMQUATERNION *q, DX_D3DRMQUATERNION *a, DX_D3DRMQUATERNION *b)
{
    (void)self;
    DX_D3DRMQUATERNION r;
    DX_D3DVECTOR c = dx_cross(&a->v, &b->v);
    r.s = a->s * b->s - dx_dot(&a->v, &b->v);
    r.v.x = a->s * b->v.x + b->s * a->v.x + c.x;
    r.v.y = a->s * b->v.y + b->s * a->v.y + c.y;
    r.v.z = a->s * b->v.z + b->s * a->v.z + c.z;
    *q = r;
    return DX_OK;
}
DXM(IDirectX7, QuaternionSlerp)(dxif *self, DX_D3DRMQUATERNION *q, DX_D3DRMQUATERNION *a, DX_D3DRMQUATERNION *b, float t)
{
    (void)self;
    float d = a->s * b->s + dx_dot(&a->v, &b->v), sb = 1;
    if (d < 0) { d = -d; sb = -1; }
    float ka = 1 - t, kb = t;
    if (d < 0.9999f) {
        float th = std::acos(d), s = std::sin(th);
        ka = std::sin((1 - t) * th) / s; kb = std::sin(t * th) / s;
    }
    kb *= sb;
    DX_D3DRMQUATERNION r;
    r.s = ka * a->s + kb * b->s;
    r.v.x = ka * a->v.x + kb * b->v.x; r.v.y = ka * a->v.y + kb * b->v.y; r.v.z = ka * a->v.z + kb * b->v.z;
    *q = r;
    return DX_OK;
}
DXM(IDirectX7, MatrixFromQuaternion)(dxif *self, DX_D3DMATRIX *m, DX_D3DRMQUATERNION *q)
{
    (void)self;
    float w = q->s, x = q->v.x, y = q->v.y, z = q->v.z;
    dx_identity(m);
    m->rc11 = 1 - 2 * (y * y + z * z); m->rc12 = 2 * (x * y + w * z); m->rc13 = 2 * (x * z - w * y);
    m->rc21 = 2 * (x * y - w * z); m->rc22 = 1 - 2 * (x * x + z * z); m->rc23 = 2 * (y * z + w * x);
    m->rc31 = 2 * (x * z + w * y); m->rc32 = 2 * (y * z - w * x); m->rc33 = 1 - 2 * (x * x + y * y);
    return DX_OK;
}
DXM(IDirectX7, CreateD3DVertex)(dxif *self, float x, float y, float z, float nx, float ny, float nz, float tu, float tv, DX_D3DVERTEX *v)
{ (void)self; v->x = x; v->y = y; v->z = z; v->nx = nx; v->ny = ny; v->nz = nz; v->tu = tu; v->tv = tv; return DX_OK; }
DXM(IDirectX7, CreateD3DLVertex)(dxif *self, float x, float y, float z, vb_i32 color, vb_i32 specular, float tu, float tv, DX_D3DLVERTEX *v)
{ (void)self; v->x = x; v->y = y; v->z = z; v->reserved = 0; v->color = color; v->specular = specular; v->tu = tu; v->tv = tv; return DX_OK; }
DXM(IDirectX7, CreateD3DTLVertex)(dxif *self, float sx, float sy, float sz, float rhw, vb_i32 color, vb_i32 specular, float tu, float tv, DX_D3DTLVERTEX *v)
{ (void)self; v->sx = sx; v->sy = sy; v->sz = sz; v->rhw = rhw; v->color = color; v->specular = specular; v->tu = tu; v->tv = tv; return DX_OK; }
