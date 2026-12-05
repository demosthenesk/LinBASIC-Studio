/* dx8_music.inc - DirectMusic of DirectX 8 for VB (Phase 20.3; part of dx8.inc): the objects of DirectMusic of
 * DirectX 7 (dx_music.inc) under the interfaces of DirectX 8 - most members are theirs (dx8_wrap.inc) - and what
 * DirectX 8 adds: InitAudio, PlaySegmentEx / StopEx, the audio paths (their buffer of DirectSound: volume and 3D),
 * segments of WAV files (the loader), the notifications with their segment state. */

static bool dm_new8(const char *iface, DxImpl *impl, dxif **out) { *out = dx8_new(iface, impl); return *out != nullptr; }

/* ---------------------------------------------------------------- the audio paths */
struct DmPath : DxImpl {
    dxif *perf = nullptr;                        /* the DirectMusicPerformance8 (a reference) */
    vb_i32 type = 0;
    bool active = true;
    vb_i32 vol = 0;                              /* SetVolume, 1/100 dB */
    dxif *ds = nullptr, *buf = nullptr, *b3d = nullptr;   /* its buffer of DirectSound (DirectSoundSecondaryBuffer8) and 3D */
    ~DmPath() override { dx_drop(&b3d); dx_drop(&buf); dx_drop(&ds); dx_drop(&perf); }
};
static std::map<const DmPerf *, dxif *> dm_defpaths;   /* (references) */
static DmPath *dm_path(dxif *p) { return dx_impl<DmPath>(p); }
/* the volume and the 3D of a path (nullptr: the default path of the performance that plays) on a pair of gains */
static void dm_path_gains(void *path, float *gl, float *gr)
{
    DmPath *p = (DmPath *)path;
    if (!p) {
        for (DmPerf *P : dm_perfs) {             /* (the default path of the first performance of DirectX 8) */
            auto it = dm_defpaths.find(P);
            if (it != dm_defpaths.end()) { p = dm_path(it->second); break; }
        }
        if (!p) return;
    }
    float g = p->active ? dx_db(p->vol) : 0;
    *gl *= g; *gr *= g;
    if (DxSBuf *b = p->buf ? dx_impl<DxSBuf>(p->buf) : nullptr) {
        float l, r;
        dx_sbuf_gains(b, &l, &r);
        *gl *= l; *gr *= r;
    }
}
/* a path of a type: its buffer is a buffer of DirectSound of its own (3D for DMUS_APATH_DYNAMIC_3D), not played */
static dxif *dm_path_new(dxif *perf, vb_i32 type)
{
    DmPath *p = new DmPath;
    p->perf = perf; dx_keep(perf);
    p->type = type;
    p->ds = dx_new("DirectSound", new DxSound);
    if (p->ds) {
        vb_i32 flags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY | (type == 6 ? DSBCAPS_CTRL3D : DSBCAPS_CTRLPAN);
        p->buf = dx_sbuf_new(p->ds, flags, type == 8 || type == 1 ? 2 : 1, 16, 22050, 4);
        if (p->buf) d8_rewrap(&p->buf, "DirectSoundSecondaryBuffer8");
        if (p->buf && type == 6 && dxm_DirectSoundBuffer_GetDirectSound3DBuffer(p->buf, &p->b3d) >= 0) d8_rewrap(&p->b3d, "DirectSound3DBuffer8");
    }
    return dx8_new("DirectMusicAudioPath8", p);
}
DXM8(DirectMusicAudioPath8, GetObjectinPath)(dxif *self, vb_i32 pch, vb_i32 stage, vb_i32 buffer, vb_wchar *guidObject, vb_i32 index, vb_wchar *iid, dxif **ret)
{
    (void)pch; (void)buffer; (void)guidObject; (void)index;
    *ret = nullptr;
    DmPath *p = dm_path(self);
    if (!p) return DDERR_INVALIDOBJECT;
    QString i = dx_str(iid).toLower();
    if (stage == 0x3000 || i.contains("performance")) { *ret = p->perf; dx_keep(*ret); return *ret ? DX_OK : DMUS_E_NOT_FOUND; }
    if (stage == 0x6000 || stage == 0x7000 || stage == 0x8000) {   /* DMUS_PATH_BUFFER, MIXIN_BUFFER, PRIMARY_BUFFER */
        if (stage == 0x8000 && !i.contains("listener")) {          /* the primary buffer */
            dxif *prim = nullptr;
            DX_DSBUFFERDESC d{}; DX_WAVEFORMATEX f{};
            d.lFlags = DSBCAPS_PRIMARYBUFFER;
            if (dxm_DirectSound_CreateSoundBuffer(p->ds, &d, &f, &prim) < 0) return DMUS_E_NOT_FOUND;
            d8_rewrap(&prim, "DirectSoundPrimaryBuffer8");
            *ret = prim;
            return DX_OK;
        }
        if (i.contains("listener")) {           /* the listener of the primary buffer */
            dxif *prim = nullptr, *lis = nullptr;
            DX_DSBUFFERDESC d{}; DX_WAVEFORMATEX f{};
            d.lFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
            if (dxm_DirectSound_CreateSoundBuffer(p->ds, &d, &f, &prim) < 0) return DMUS_E_NOT_FOUND;
            DXHR hr = dxm_DirectSoundBuffer_GetDirectSound3DListener(prim, &lis);
            dx_release(prim);
            if (hr < 0) return DMUS_E_NOT_FOUND;
            d8_rewrap(&lis, "DirectSound3DListener8");
            *ret = lis;
            return DX_OK;
        }
        if (i.contains("3dbuffer")) { if (!p->b3d) return DMUS_E_NOT_FOUND; *ret = p->b3d; dx_keep(*ret); return DX_OK; }
        if (!p->buf) return DMUS_E_NOT_FOUND;
        *ret = p->buf; dx_keep(*ret);
        return DX_OK;
    }
    return DMUS_E_NOT_FOUND;
}
DXM8(DirectMusicAudioPath8, Activate)(dxif *self, vb_i16 on) { DmPath *p = dm_path(self); if (!p) return DDERR_INVALIDOBJECT; p->active = on != 0; return DX_OK; }
DXM8(DirectMusicAudioPath8, SetVolume)(dxif *self, vb_i32 vol, vb_i32 dur)
{
    (void)dur;
    DmPath *p = dm_path(self);
    if (!p) return DDERR_INVALIDOBJECT;
    if (vol > 0 || vol < -9600) return DXE_INVALIDARG;
    p->vol = vol;
    return DX_OK;
}

/* ---------------------------------------------------------------- DirectMusicPerformance8 */
DXM8(IDirectX8, DirectMusicLoaderCreate)(dxif *self, dxif **ret) { (void)self; *ret = dx8_new("DirectMusicLoader8", new DmLoader); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(IDirectX8, DirectMusicComposerCreate)(dxif *self, dxif **ret) { (void)self; *ret = dx8_new("DirectMusicComposer8", new DmComposer); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(IDirectX8, DirectMusicPerformanceCreate)(dxif *self, dxif **ret) { (void)self; *ret = dx8_new("DirectMusicPerformance8", new DmPerf); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(DirectMusicPerformance8, InitAudio)(dxif *self, vb_i32 hwnd, vb_i32 flags, DX8_DMUS_AUDIOPARAMS *ap, dxif **ds, vb_i32 pathType, vb_i32 pch)
{
    (void)hwnd; (void)flags; (void)pch;
    DMPERF(self);
    if (P->init) return (DXHR)0x88781151;     /* DMUS_E_ALREADY_INITED (rd39) */
    dm_perf_init(P, true);
    if (ap) { ap->lValidData = 0xF; ap->lFeatures = 0x3F; ap->lVoices = 64; ap->lSampleRate = DX_OUT_RATE; }
    /* the DirectSound of the performance in ds when the program passes Nothing (rd39: not Nothing after it); a
       reference that the variable of the program takes (dll.c: what a method of a vtable leaves in an object ByRef) */
    if (ds && !*ds) *ds = dx8_new("DirectSound8", new DxSound);
    if (pathType) {
        dxif *path = dm_path_new(self, pathType);
        QMutexLocker lk(&dx_mixer.m);
        auto it = dm_defpaths.find(P);
        if (it != dm_defpaths.end()) dx_drop(&it->second);
        dm_defpaths[P] = path;
        dm_path_gain = dm_path_gains;
    }
    return DX_OK;
}
static void dm_defpath_drop(DmPerf *P)
{
    QMutexLocker lk(&dx_mixer.m);
    auto it = dm_defpaths.find(P);
    if (it == dm_defpaths.end()) return;
    dxif *p = it->second;
    dm_defpaths.erase(it);
    lk.unlock();
    dx_drop(&p);
}
DXM8(DirectMusicPerformance8, CloseDown)(dxif *self) { DMPERF(self); dm_closedown(P); dm_defpath_drop(P); return DX_OK; }
/* PlaySegmentEx: a segment (as PlaySegment) on an audio path (Nothing: the default one), from a state that stops */
DXM8(DirectMusicPerformance8, PlaySegmentEx)(dxif *self, dxif *src, vb_i32 flags, vb_i32 start, dxif *from, dxif *path, dxif **state)
{
    *state = nullptr;
    DMPERF(self);
    if (from) dm_stop(P, nullptr, from);
    void *pp = nullptr;
    if (path) pp = dm_path(path);
    std::shared_ptr<DmPlay> p;
    DXHR hr = dm_play(P, src, flags, start, pp, &p);
    if (hr < 0) return hr;
    *state = dm_state_new(p, true);
    return DX_OK;
}
/* StopEx: a segment, a segment state, an audio path (what plays on it), or everything */
DXM8(DirectMusicPerformance8, StopEx)(dxif *self, dxif *obj, vb_i32 t, vb_i32 flags)
{
    (void)t; (void)flags;
    DMPERF(self);
    if (DmPath *pa = obj ? dm_path(obj) : nullptr) {
        QMutexLocker lk(&dx_mixer.m);
        double now = dm_now_ms();
        dm_run(P, now);
        auto plays = P->plays;
        for (auto &p : plays) if (!p->done && p->path == pa) dm_finish(P, p, true, (vb_i32)P->mt_at(now));
        P->plays.erase(std::remove_if(P->plays.begin(), P->plays.end(), [](const std::shared_ptr<DmPlay> &p) { return p->done; }), P->plays.end());
        return DX_OK;
    }
    if (obj && dx_impl<DmState>(obj)) dm_stop(P, nullptr, obj);
    else if (obj && dm_segp(obj)) dm_stop(P, obj, nullptr);
    else dm_stop(P, nullptr, nullptr);
    return DX_OK;
}
DXM8(DirectMusicPerformance8, CreateAudioPath)(dxif *self, dxif *config, vb_i16 active, dxif **ret)
{
    (void)config;
    DMPERF(self); (void)P;
    *ret = dm_path_new(self, 8);
    if (DmPath *p = *ret ? dm_path(*ret) : nullptr) p->active = active != 0;
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM8(DirectMusicPerformance8, CreateStandardAudioPath)(dxif *self, vb_i32 type, vb_i32 pch, vb_i16 active, dxif **ret)
{
    (void)pch;
    DMPERF(self); (void)P;
    if (type != 1 && (type < 6 || type > 8)) return DXE_INVALIDARG;
    *ret = dm_path_new(self, type);
    if (DmPath *p = *ret ? dm_path(*ret) : nullptr) p->active = active != 0;
    dm_path_gain = dm_path_gains;
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM8(DirectMusicPerformance8, SetDefaultAudioPath)(dxif *self, dxif *path)
{
    DMPERF(self);
    if (path && !dm_path(path)) return DXE_INVALIDARG;
    dm_defpath_drop(P);
    if (path) { dx_keep(path); QMutexLocker lk(&dx_mixer.m); dm_defpaths[P] = path; dm_path_gain = dm_path_gains; }
    return DX_OK;
}
DXM8(DirectMusicPerformance8, GetDefaultAudioPath)(dxif *self, dxif **ret)
{
    DMPERF(self);
    QMutexLocker lk(&dx_mixer.m);
    auto it = dm_defpaths.find(P);
    *ret = it != dm_defpaths.end() ? it->second : nullptr;
    if (*ret) dx_keep(*ret);
    return *ret ? DX_OK : DMUS_E_NOT_FOUND;
}
DXM8(DirectMusicPerformance8, GetSegmentState)(dxif *self, vb_i32 mt, dxif **ret) { DMPERF(self); return dm_get_state(P, mt, true, ret); }
DXM8(DirectMusicPerformance8, GetNotificationPMSG)(dxif *self, DX8_DMUS_NOTIFICATION_PMSG *m, vb_i16 *ok)
{
    DMPERF(self);
    DmNotif n;
    *ok = 0;
    if (!dm_next_note(P, &n)) return DX_OK;
    m->lFlags = 0; m->ctTime = n.ct; m->mtTime = n.mt; m->lNotificationType = n.type; m->lNotificationOption = n.opt;
    m->lField1 = n.f1; m->lField2 = n.f2; m->User = 0;
    *ok = -1;
    return DX_OK;
}
DXM8(DirectMusicPerformance8, SendCurvePMSG)(dxif *self, vb_i32 t, vb_i32 flags, vb_i32 ch, DX8_DMUS_CURVE_PMSG *m)
{
    DX_DMUS_CURVE_PMSG c;
    static_assert(sizeof(DX_DMUS_CURVE_PMSG) <= sizeof(DX8_DMUS_CURVE_PMSG), "DMUS_CURVE_PMSG");
    memcpy(&c, m, sizeof c);
    return dxm_DirectMusicPerformance_SendCurvePMSG(self, t, flags, ch, &c);
}

/* ---------------------------------------------------------------- DirectMusicSegment8 */
DXM8(DirectMusicSegment8, Download)(dxif *self, dxif *path) { DMSEG(self); (void)s; return path && (dm_perf(path) || dm_path(path)) ? DX_OK : DXE_INVALIDARG; }
DXM8(DirectMusicSegment8, Unload)(dxif *self, dxif *path) { DMSEG(self); (void)s; return path && (dm_perf(path) || dm_path(path)) ? DX_OK : DXE_INVALIDARG; }
DXM8(DirectMusicSegment8, GetAudioPathConfig)(dxif *self, dxif **ret) { DMSEG(self); (void)s; *ret = nullptr; return DMUS_E_NOT_FOUND; }
DXM8(DirectMusicSegment8, GetStyle)(dxif *self, vb_i32 track, dxif **ret) { (void)track; DMSEG(self); *ret = s->style; dx_keep(*ret); return *ret ? DX_OK : DMUS_E_NOT_FOUND; }
DXM8(DirectMusicSegment8, GetChordMap)(dxif *self, vb_i32 track, vb_i32 mt, vb_i32 *until, dxif **ret) { (void)track; (void)mt; DMSEG(self); (void)s; *until = 0; *ret = nullptr; return DMUS_E_NOT_FOUND; }
DXM8(DirectMusicSegment8, GetName)(dxif *self, vb_wchar **ret) { DMSEG(self); *ret = dx_bstr(s->d->name); return DX_OK; }
DXM8(DirectMusicSegment8, Clone)(dxif *self, vb_i32 a, vb_i32 b, dxif **ret) { return dm_clone(self, a, b, "DirectMusicSegment8", ret); }

/* ---------------------------------------------------------------- the loader, styles, bands of DirectX 8 */
DXM8(DirectMusicLoader8, LoadSegment)(dxif *self, vb_wchar *f, dxif **ret) { return dm_segment_of_file(self, f, "DirectMusicSegment8", ret, dm_new8); }
DXM8(DirectMusicLoader8, LoadStyle)(dxif *self, vb_wchar *f, dxif **ret) { return dm_style_of_file(self, f, "DirectMusicStyle8", ret, dm_new8); }
DXM8(DirectMusicLoader8, LoadBand)(dxif *self, vb_wchar *f, dxif **ret) { return dm_band_of_file(self, f, "DirectMusicBand8", ret, dm_new8); }
DXM8(DirectMusicLoader8, LoadCollection)(dxif *self, vb_wchar *f, dxif **ret) { return dm_coll_of_file(self, f, "DirectMusicCollection8", ret, dm_new8); }
DXM8(DirectMusicLoader8, LoadChordMap)(dxif *self, vb_wchar *f, dxif **ret) { return dm_chordmap_of_file(self, f, "DirectMusicChordMap8", ret, dm_new8); }
DXM8(DirectMusicStyle8, GetBand)(dxif *self, vb_wchar *name, dxif **ret) { DMSTY(self); return dm_style_band(Y, name, "DirectMusicBand8", ret); }
DXM8(DirectMusicStyle8, GetDefaultBand)(dxif *self, dxif **ret) { DMSTY(self); return dm_style_band(Y, nullptr, "DirectMusicBand8", ret); }
DXM8(DirectMusicStyle8, GetMotif)(dxif *self, vb_wchar *name, dxif **ret) { DMSTY(self); return dm_motif(Y, name, "DirectMusicSegment8", ret); }
DXM8(DirectMusicBand8, CreateSegment)(dxif *self, dxif **ret) { return dm_band_segment(self, "DirectMusicSegment8", ret); }
DXM8(DirectMusicBand8, Download)(dxif *self, dxif *path) { (void)self; return path && (dm_perf(path) || dm_path(path)) ? DX_OK : DXE_INVALIDARG; }
DXM8(DirectMusicBand8, Unload)(dxif *self, dxif *path) { (void)self; return path && (dm_perf(path) || dm_path(path)) ? DX_OK : DXE_INVALIDARG; }
DXM8(DirectMusicLoader8, LoadSegmentFromResource)(dxif *self, vb_wchar *m, vb_wchar *r, dxif **ret) { (void)m; return dm_segment_of_res(self, r, "DirectMusicSegment8", ret, dm_new8); }
DXM8(DirectMusicLoader8, LoadStyleFromResource)(dxif *self, vb_wchar *m, vb_wchar *r, dxif **ret) { (void)self; (void)m; return dm_style_of_res(r, "DirectMusicStyle8", ret, dm_new8); }
DXM8(DirectMusicLoader8, LoadBandFromResource)(dxif *self, vb_wchar *m, vb_wchar *r, dxif **ret) { (void)self; (void)m; return dm_band_of_res(r, "DirectMusicBand8", ret, dm_new8); }
DXM8(DirectMusicLoader8, LoadCollectionFromResource)(dxif *self, vb_wchar *m, vb_wchar *r, dxif **ret) { (void)self; (void)m; return dm_coll_of_res(r, "DirectMusicCollection8", ret, dm_new8); }
DXM8(DirectMusicLoader8, LoadChordMapFromResource)(dxif *self, vb_wchar *m, vb_wchar *r, dxif **ret) { (void)self; (void)m; return dm_chordmap_of_res(r, "DirectMusicChordMap8", ret, dm_new8); }
