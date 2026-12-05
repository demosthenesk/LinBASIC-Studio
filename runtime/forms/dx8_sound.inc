/* dx8_sound.inc - DirectSound 8 and DirectInput 8 of DirectX 8 for VB (Phase 20.2; part of dx8.inc): the objects of
 * DirectSound and DirectInput of DirectX 7 (dx_sound.inc, dx_input.inc) under the interfaces of DirectX 8; most
 * members are those of DirectX 7 (dx8_wrap.inc, made by dx8wrap.py), the others are here. */

/* an object a member of DirectX 7 made: the same object under an interface of DirectX 8 (its impl moves to a new
   object of the class of that interface); one that is already of DirectX 8 stays */
static bool d8_is8(const dxobj *o);   /* (after dx8_tab.inc) */
static void d8_rewrap(dxif **p, const char *iface8)
{
    if (!p || !*p) return;
    dxobj *o = dx_obj(*p);
    if (!o || d8_is8(o)) return;
    DxImpl *impl = o->impl;
    o->impl = nullptr;
    dx_release(*p);
    *p = dx8_new(iface8, impl);
}

DXM8(IDirectX8, DirectSoundCreate)(dxif *self, vb_wchar *guid, dxif **ret)
{
    (void)self; (void)guid;
    *ret = dx8_new("DirectSound8", new DxSound);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM8(IDirectX8, DirectSoundCaptureCreate)(dxif *self, vb_wchar *guid, dxif **ret)
{
    DXHR hr = dxm_IDirectX7_DirectSoundCaptureCreate(self, guid, ret);
    if (hr >= 0) d8_rewrap(ret, "DirectSoundCapture8");
    return hr;
}
DXM8(IDirectX8, GetDSEnum)(dxif *self, dxif **r) { DXHR hr = dxm_IDirectX7_GetDSEnum(self, r); if (hr >= 0) d8_rewrap(r, "DirectSoundEnum8"); return hr; }
DXM8(IDirectX8, GetDSCaptureEnum)(dxif *self, dxif **r) { DXHR hr = dxm_IDirectX7_GetDSCaptureEnum(self, r); if (hr >= 0) d8_rewrap(r, "DirectSoundEnum8"); return hr; }
DXM8(IDirectX8, DirectInputCreate)(dxif *self, dxif **r) { DXHR hr = dxm_IDirectX7_DirectInputCreate(self, r); if (hr >= 0) d8_rewrap(r, "DirectInput8"); return hr; }
DXM8(IDirectX8, CreateEvent)(dxif *self, dxif *ev, vb_i32 *h) { return dxm_IDirectX7_CreateEvent(self, ev, h); }
DXM8(IDirectX8, SetEvent)(dxif *self, vb_i32 id) { return dxm_IDirectX7_SetEvent(self, id); }
DXM8(IDirectX8, DestroyEvent)(dxif *self, vb_i32 id) { return dxm_IDirectX7_DestroyEvent(self, id); }
DXM8(IDirectX8, CreateNewGuid)(dxif *self, vb_wchar **g) { return dxm_IDirectX7_CreateNewGuid(self, g); }

/* DirectSound8: the format inside the description (DSBUFFERDESC.fxFormat); a buffer of the files back into it */
static void d8_desc7(const DX8_DSBUFFERDESC *d, DX_DSBUFFERDESC *o, DX_WAVEFORMATEX *f)
{
    o->lSize = d->lSize; o->lFlags = d->lFlags; o->lBufferBytes = d->lBufferBytes; o->lReserved = d->lReserved; o->lpwfxFormat = 0;
    static_assert(sizeof(DX8_WAVEFORMATEX) == sizeof(DX_WAVEFORMATEX), "WAVEFORMATEX");
    memcpy(f, &d->fxFormat, sizeof *f);
}
static DXHR d8_sbuf_out(DXHR hr, dxif **r, DX8_DSBUFFERDESC *d, const DX_DSBUFFERDESC *o, const DX_WAVEFORMATEX *f)
{
    if (hr < 0) return hr;
    if (d) { d->lFlags = o->lFlags; d->lBufferBytes = o->lBufferBytes; memcpy(&d->fxFormat, f, sizeof *f); }
    DxSBuf *b = dx_impl<DxSBuf>(*r);
    d8_rewrap(r, b && b->primary ? "DirectSoundPrimaryBuffer8" : "DirectSoundSecondaryBuffer8");
    return hr;
}
DXM8(DirectSound8, CreateSoundBuffer)(dxif *self, DX8_DSBUFFERDESC *d, dxif **r)
{
    /* DSBCAPS_CTRLFX: 150 ms at least (DSBSIZE_FX_MIN; DSERR_BUFFERTOOSMALL, rd52) */
    if (d && (d->lFlags & 0x200) && (vb_i64)d->lBufferBytes * 1000 < (vb_i64)d->fxFormat.lAvgBytesPerSec * 150) return (DXHR)0x887800B4;
    DX_DSBUFFERDESC o; DX_WAVEFORMATEX f;
    d8_desc7(d, &o, &f);
    return d8_sbuf_out(dxm_DirectSound_CreateSoundBuffer(self, &o, &f, r), r, d, &o, &f);
}
DXM8(DirectSound8, CreatePrimarySoundBuffer)(dxif *self, DX8_DSBUFFERDESC *d, dxif **r)
{
    DX_DSBUFFERDESC o; DX_WAVEFORMATEX f;
    d8_desc7(d, &o, &f);
    o.lFlags |= DSBCAPS_PRIMARYBUFFER;
    return d8_sbuf_out(dxm_DirectSound_CreateSoundBuffer(self, &o, &f, r), r, d, &o, &f);
}
DXM8(DirectSound8, CreateSoundBufferFromFile)(dxif *self, vb_wchar *file, DX8_DSBUFFERDESC *d, dxif **r)
{
    DX_DSBUFFERDESC o; DX_WAVEFORMATEX f;
    d8_desc7(d, &o, &f);
    return d8_sbuf_out(dxm_DirectSound_CreateSoundBufferFromFile(self, file, &o, &f, r), r, d, &o, &f);
}
DXM8(DirectSound8, CreateSoundBufferFromResource)(dxif *self, vb_wchar *dll, vb_wchar *res, DX8_DSBUFFERDESC *d, dxif **r)
{
    DX_DSBUFFERDESC o; DX_WAVEFORMATEX f;
    d8_desc7(d, &o, &f);
    return d8_sbuf_out(dxm_DirectSound_CreateSoundBufferFromResource(self, dll, res, &o, &f, r), r, d, &o, &f);
}
DXM8(DirectSound8, SetCooperativeLevel)(dxif *self, vb_i32 hwnd, vb_i32 level)
{
    if (!hwnd) return DXE_INVALIDARG;            /* (dx8vb: error 5, rd33) */
    return dxm_DirectSound_SetCooperativeLevel(self, hwnd, level);
}
/* DirectSoundCapture8: the format inside the description (DirectX 7: pFormat, then fxFormat) */
DXM8(DirectSoundCapture8, CreateCaptureBuffer)(dxif *self, DX8_DSCBUFFERDESC *d, dxif **r)
{
    DX_DSCBUFFERDESC o;
    memset(&o, 0, sizeof o);
    o.lSize = d->lSize; o.lFlags = d->lFlags; o.lBufferBytes = d->lBufferBytes; o.lReserved = d->lReserved;
    memcpy(&o.fxFormat, &d->fxFormat, sizeof o.fxFormat);
    DXHR hr = dxm_DirectSoundCapture_CreateCaptureBuffer(self, &o, r);
    if (hr >= 0) d8_rewrap(r, "DirectSoundCaptureBuffer8");
    return hr;
}
/* (the effects of DirectSound 8, SetFX: dx8_fx.inc) */
DXM8(DirectSoundSecondaryBuffer8, Restore)(dxif *self) { (void)self; return DX_OK; }
DXM8(DirectSoundPrimaryBuffer8, Restore)(dxif *self) { (void)self; return DX_OK; }
/* DirectInput8: the devices of a kind (GetDIEnumDevices of DirectX 7) */
DXM8(DirectInput8, GetDIDevices)(dxif *self, vb_i32 type, vb_i32 flags, dxif **r)
{
    /* (DI8DEVCLASS_ALL 0, DEVICE 1, POINTER 2, KEYBOARD 3, GAMECTRL 4 -> DIDEVTYPE_* of DirectX 7) */
    static const vb_i32 t7[] = { 0, 1, 2, 3, 4 };
    vb_i32 t = type >= 0 && type <= 4 ? t7[type] : type;
    DXHR hr = dxm_DirectInput_GetDIEnumDevices(self, t, flags, r);
    if (hr >= 0) d8_rewrap(r, "DirectInputEnumDevices8");
    return hr;
}
/* the kinds of devices of DirectInput 8 (DI8DEVTYPE_*, the subtype above) for those of DirectX 7 */
static vb_i32 d8_devtype(vb_i32 t7)
{
    switch (t7 & 0xFF) {
    case 2: return 0x112;                        /* DI8DEVTYPE_MOUSE, DI8DEVTYPEMOUSE_UNKNOWN */
    case 3: return 0x413;                        /* DI8DEVTYPE_KEYBOARD, DI8DEVTYPEKEYBOARD_PCENH */
    case 4: return (t7 & 0x10000) | 0x214;       /* DI8DEVTYPE_JOYSTICK, DI8DEVTYPEJOYSTICK_STANDARD */
    }
    return t7;
}
DXM8(DirectInputDeviceInstance8, GetDevType)(dxif *self, vb_i32 *ret)
{
    DxDevInst *i = dx_impl<DxDevInst>(self);
    *ret = i ? d8_devtype(i->type) : 0;
    return DX_OK;
}

/* ---------------------------------------------------------------- action maps of DirectInput 8
 * DIACTIONFORMAT.ActionArray: the block dll.c makes of the dynamic array (count, lower bound, the DIACTIONs in the
 * VB6 layout). The semantics of a device (DIKEYBOARD_*: the key in the low byte; DIMOUSE_*: the offset in DIMOUSESTATE,
 * 0x300 an axis, 0x400 a button) go to that device; those of a genre (DIAXIS_*, DIBUTTON_*) to the axes and buttons of
 * a joystick, in order */
/* DIACTION in the VB6 layout (the generated records have only those of parameters) */
struct D8Action { vb_i32 lAppData, lSemantic, lFlags, ActionName; DX8_DXGUID guidInstance; vb_i32 lObjId, lHow; };
static_assert(sizeof(D8Action) == 40, "DIACTION");
static D8Action *d8_actions(DX8_DIACTIONFORMAT *f, vb_i32 *n)
{
    *n = 0;
    if (!f || !f->ActionArray) return nullptr;
    vb_i32 *blk = (vb_i32 *)vb_ptr_resolve(f->ActionArray, 8);
    if (!blk || blk[0] <= 0) return nullptr;
    vb_i32 cnt = blk[0];
    if (f->lActionCount > 0 && f->lActionCount < cnt) cnt = f->lActionCount;
    blk = (vb_i32 *)vb_ptr_resolve(f->ActionArray, 8 + cnt * (vb_i32)sizeof(D8Action));
    if (!blk) return nullptr;
    *n = cnt;
    return (D8Action *)(blk + 2);
}
static void d8_guid(const char *s, DX8_DXGUID *g)
{
    QUuid u(QString::fromLatin1(s));
    g->data1 = (vb_i32)u.data1; g->data2 = (vb_i16)u.data2; g->data3 = (vb_i16)u.data3;
    memcpy(g->data4, u.data4, 8);
}
/* the object of the device for an action: its offset in the data of the device (-1: none), its object id */
static vb_i32 d8_action_obj(const DxDev *d, vb_i32 sem, int *axes, int *buttons, vb_i32 *objid)
{
    vb_u32 s = (vb_u32)sem;
    if (d->kind == 1 && (s & 0xFF000000u) == 0x81000000u) {
        vb_i32 dik = (vb_i32)(s & 0xFF);
        *objid = (dik << 8) | 0x04;              /* DIDFT_PSHBUTTON, the instance: the key (rd33) */
        return dik;
    }
    if (d->kind == 2 && (s & 0xFF000000u) == 0x82000000u) {
        vb_i32 ofs = (vb_i32)(s & 0xFF), what = (vb_i32)(s & 0xF00);
        if (what == 0x400) { *objid = ((ofs - 12 + 3) << 8) | 0x04; return ofs; }   /* a button: after the 3 axes (rd33) */
        if (ofs <= 8) { *objid = ((ofs / 4) << 8) | 0x01; return ofs; }         /* an axis: DIDFT_RELAXIS */
        return -1;
    }
    if (d->kind == 3 && (s & 0x80000000u) == 0 && (s >> 24) != 0) {           /* a genre: a joystick */
        bool axis = (s & 0x8000) != 0 || (s & 0x0F00) == 0x0200;
        if (axis && *axes < 8) { *objid = (*axes << 8) | 0x02; return 4 * (*axes)++; }   /* DIDFT_ABSAXIS */
        if (!axis && *buttons < 32) { *objid = (*buttons << 8) | 0x0C; return 48 + (*buttons)++; }
    }
    return -1;
}
static const char *d8_dev_guid(const DxDev *d)
{
    return d->kind == 1 ? DX_GUID_KEYBOARD : d->kind == 2 ? DX_GUID_MOUSE : "{5A3A0000-0000-0000-0000-504944564944}";
}
DXM8(DirectInputDevice8, BuildActionMap)(dxif *self, DX8_DIACTIONFORMAT *f, vb_wchar *user, vb_i32 flags)
{
    (void)user; (void)flags;
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    vb_i32 n;
    D8Action *a = d8_actions(f, &n);
    if (!a) return DXE_INVALIDARG;
    int axes = 0, buttons = 0;
    for (vb_i32 i = 0; i < n; i++) {
        vb_i32 obj = 0, ofs = d8_action_obj(d, a[i].lSemantic, &axes, &buttons, &obj);
        if (ofs < 0) { if (a[i].lHow != 1 && a[i].lHow != 2) a[i].lHow = 0; continue; }   /* DIAH_UNMAPPED */
        d8_guid(d8_dev_guid(d), &a[i].guidInstance);
        a[i].lObjId = obj;
        a[i].lHow = 0x20;                        /* DIAH_DEFAULT */
    }
    return DX_OK;
}
DXM8(DirectInputDevice8, SetActionMap)(dxif *self, DX8_DIACTIONFORMAT *f, vb_wchar *user, vb_i32 flags)
{
    (void)user; (void)flags;
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (d->acquired) return DIERR_ACQUIRED;
    vb_i32 n;
    D8Action *a = d8_actions(f, &n);
    if (!a) return DXE_INVALIDARG;
    d->amap.clear();
    int axes = 0, buttons = 0;
    for (vb_i32 i = 0; i < n; i++) {
        vb_i32 obj = 0, ofs = d8_action_obj(d, a[i].lSemantic, &axes, &buttons, &obj);
        if (ofs >= 0 && a[i].lHow != 0) d->amap.push_back({ ofs, a[i].lAppData });
    }
    if (!d->format) d->format = d->kind == 1 ? 1 : d->kind == 2 ? 2 : 3;   /* (an action map sets the data format) */
    if (f->lBufferSize > 0) d->bufsize = f->lBufferSize;
    return DX_OK;
}
/* the devices that have actions of the format: the keyboard, the mouse (semantics of theirs), joysticks (a genre) */
DXM8(DirectInput8, GetDevicesBySemantics)(dxif *self, vb_wchar *user, DX8_DIACTIONFORMAT *f, vb_i32 flags, dxif **r)
{
    (void)user; (void)flags;
    vb_i32 n;
    D8Action *a = d8_actions(f, &n);
    bool kb = false, mouse = false, genre = false;
    for (vb_i32 i = 0; a && i < n; i++) {
        vb_u32 s = (vb_u32)a[i].lSemantic;
        if ((s & 0xFF000000u) == 0x81000000u) kb = true;
        else if ((s & 0xFF000000u) == 0x82000000u) mouse = true;
        else if (!(s & 0x80000000u) && (s >> 24)) genre = true;
    }
    DXHR hr = dxm_DirectInput_GetDIEnumDevices(self, 0, 0, r);
    if (hr < 0) return hr;
    if (DxDevList *l = dx_impl<DxDevList>(*r))
        l->items.erase(std::remove_if(l->items.begin(), l->items.end(), [&](const DxDevInst &it) {
            int k = it.type & 0xFF;
            return !((k == 3 && kb) || (k == 2 && mouse) || (k == 4 && genre)); }), l->items.end());
    if (DxDevList *l = dx_impl<DxDevList>(*r))   /* (the keyboard first: rd33) */
        std::stable_partition(l->items.begin(), l->items.end(), [](const DxDevInst &it) { return (it.type & 0xFF) == 3; });
    d8_rewrap(r, "DirectInputEnumDevices8");
    return hr;
}
/* the dialog of DirectInput to configure the devices: none here (the maps stay as they are) */
DXM8(DirectInput8, ConfigureDevices)(dxif *self, vb_i32 ev, DX8_DICONFIGUREDEVICESPARAMS *p, vb_i32 flags)
{
    (void)self; (void)ev; (void)p; (void)flags;
    return DX_OK;
}
DXM8(DirectInputDevice8, GetDeviceStateMouse2)(dxif *self, DX8_DIMOUSESTATE2 *s)
{
    DX_DIMOUSESTATE m;
    DXHR hr = dxm_DirectInputDevice_GetDeviceStateMouse(self, &m);
    if (hr < 0) return hr;
    memset(s, 0, sizeof *s);
    memcpy(s, &m, std::min(sizeof m, sizeof *s));
    return DX_OK;
}

#include "dx8_wrap.inc"
