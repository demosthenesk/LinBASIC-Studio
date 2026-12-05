/* dx_sound.inc - DirectSound of DirectX 7 for VB (part of dx.inc): sound buffers mixed by the runtime (volume, pan,
 * frequency, 3D distance) into one output, the positions and the notifications of DirectSound (DXCallback of the
 * program), capture.
 *
 * The output: PulseAudio / PipeWire (libpulse-simple, LGPL, loaded when the first buffer plays) on Linux, waveOut
 * on Windows. LINBASIC_DX_SOUND=none: no sound, the positions follow the clock; =file:<path>: what is played goes
 * into a WAV file (tests). The input of capture: LINBASIC_DX_SOUND_IN=file:<a WAV> (tests), silence else. */
#include <QMutex>
#include <memory>
#ifdef _WIN32
#include <mmsystem.h>
#endif

#define DSBCAPS_PRIMARYBUFFER 1
#define DSBCAPS_LOCSOFTWARE 8
#define DSBCAPS_CTRL3D 0x10
#define DSBCAPS_CTRLFREQUENCY 0x20
#define DSBCAPS_CTRLPAN 0x40
#define DSBCAPS_CTRLVOLUME 0x80
#define DSBCAPS_CTRLPOSITIONNOTIFY 0x100
#define DSBPLAY_LOOPING 1
#define DSBSTATUS_PLAYING 1
#define DSBSTATUS_LOOPING 4
#define DSBLOCK_ENTIREBUFFER 2
#define DSERR_CONTROLUNAVAIL ((DXHR)0x8878001E)
#define DSERR_INVALIDCALL ((DXHR)0x88780032)
#define DSERR_BADFORMAT ((DXHR)0x88780064)
#define DX_FILENOTFOUND ((DXHR)0x800A01B0)    /* File name or class name not found during Automation operation (432) */

static const int DX_OUT_RATE = 44100;
struct DxSBuf;
struct D8Fx;                                     /* (an effect of DirectSound 8: dx8_fx.inc) */
/* ---------------------------------------------------------------- the mixer */
struct DxMixer {
    QMutex m;
    std::vector<DxSBuf *> playing;
    QThread *th = nullptr;
    volatile bool quit = false;
    int mode = 0;                                /* 0 none (the clock), 1 PulseAudio / waveOut, 2 a file */
    FILE *wav = nullptr; vb_u32 wavbytes = 0;
    void *pa = nullptr;                          /* pa_simple * */
    void run();
};
static DxMixer dx_mixer;

struct DxNotify { vb_i32 off, ev; };
struct DxSound : DxImpl { vb_i32 hwnd = 0, level = 0; bool coop = false; };
struct DxSBuf : DxImpl {
    dxif *ds = nullptr;                          /* the DirectSound (a reference) */
    std::shared_ptr<std::vector<vb_u8>> data;    /* (shared by DuplicateSoundBuffer) */
    int ch = 1, bits = 16, rate = 22050, align = 2; vb_i32 flags = 0;
    bool primary = false;
    vb_i32 volume = 0, pan = 0, freq = 0;        /* freq 0: the rate of the format */
    double pos = 0;                              /* the play position, in frames */
    bool play = false, loop = false;
    std::vector<DxNotify> notes;
    std::vector<std::shared_ptr<D8Fx>> fx;       /* SetFX of DirectSound 8: what it plays goes through them */
    std::vector<vb_u8> fxdata;                   /* (the effects that work on the buffer's own samples, as
                                                    DirectSound's: what they made, frame for frame) */
    vb_i64 fxbase = -1, fxnext = -1;             /* (the frames done: fxbase .. fxnext, round the buffer) */
    float x = 0, y = 0, z = 0, mind = 1, maxd = 1e9f; vb_i32 mode3d = 0;   /* 3D */
    float vx = 0, vy = 0, vz = 0, cx = 0, cy = 0, cz = 1; vb_i32 cin = 360, cout = 360, cvol = 0;
    ~DxSBuf() override;
    vb_i32 size() const { return data ? (vb_i32)data->size() : 0; }
    int rate_now() const { return freq ? freq : rate; }
};
struct DxListenerState { float vx = 0, vy = 0, vz = 0, x = 0, y = 0, z = 0, fx = 0, fy = 0, fz = 1, tx = 0, ty = 1, tz = 0, dist = 1, roll = 1, dopp = 1; };
static DxListenerState dx_listener;

static void dx_notify_post(vb_i32 ev) { QMetaObject::invokeMethod(qApp, [ev]() { dx_event_set(ev); }, Qt::QueuedConnection); }
static float dx_db(vb_i32 h) { return h <= -10000 ? 0.0f : std::pow(10.0f, h / 2000.0f); }
static float dx_sample(const DxSBuf *b, const vb_u8 *d, vb_i64 frame, int c)
{
    const vb_u8 *p = d + frame * b->align + (b->ch > 1 ? c : 0) * (b->bits / 8);
    if (b->bits == 8) return (p[0] - 128) / 128.0f;
    return (vb_i16)(p[0] | p[1] << 8) / 32768.0f;
}
/* the gains of a buffer: its volume and pan, and as a 3D buffer its distance and side from the listener */
static void dx_sbuf_gains(const DxSBuf *b, float *pgl, float *pgr)
{
    float gl = dx_db(b->volume), gr = gl;
    vb_i32 pan = b->pan;
    if ((b->flags & DSBCAPS_CTRL3D) && b->mode3d != 2) {
        float dx = b->x - dx_listener.x, dy = b->y - dx_listener.y, dz = b->z - dx_listener.z;
        float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        float att = dist <= b->mind ? 1.0f : b->mind / (b->mind + dx_listener.roll * (std::min(dist, b->maxd) - b->mind));
        gl *= att; gr *= att;
        if (dist > 0) pan = (vb_i32)(dx / dist * 3000);
    }
    if (pan > 0) gl *= dx_db(-pan); else if (pan < 0) gr *= dx_db(pan);
    *pgl = gl; *pgr = gr;
}
/* the music of DirectMusic (dx_music.inc), mixed in with the buffers */
static void (*dx_music_mix)(float *out, int n) = nullptr;
/* the voices of DirectPlay Voice (dx8_play.inc), mixed in with the buffers */
static void (*dx_voice_mix)(float *out, int n) = nullptr;
/* the effects of a buffer of DirectSound 8 on its sound (dx8_fx.inc) */
static void (*dx_fx_chain)(DxSBuf *b, float *x, int n) = nullptr;
/* the effects of DirectSound 8 on the buffer's own samples (dx8_fx.inc, dx8_dmo.inc): true when the buffer has them
   (its frames from..from+n-1 put through them into fxdata, round the buffer) */
static bool (*dx_fx_native)(DxSBuf *b, vb_i64 from, int n) = nullptr;
/* the frame f of a buffer with such effects: the frames before it done (in order, 10 ms at a time, as DirectSound
   does ahead of the play cursor); a jump (SetCurrentPosition, a new Play) starts again there */
static const vb_u8 *dx_fx_frame(DxSBuf *b, vb_i64 f, vb_i64 frames)
{
    if ((vb_i64)b->fxdata.size() != frames * b->align) { b->fxdata.assign((size_t)(frames * b->align), 0); b->fxbase = b->fxnext = -1; }
    bool in = false;
    if (b->fxbase >= 0) {
        if (b->fxbase <= b->fxnext) in = f >= b->fxbase && f < b->fxnext;
        else in = f >= b->fxbase || f < b->fxnext;
    }
    if (!in) {
        if (b->fxnext < 0 || f != b->fxnext) b->fxnext = f;   /* (a jump) */
        b->fxbase = f;
        int blk = std::max(1, b->rate / 100);
        vb_i64 n = blk;
        if (!b->loop && b->fxnext + n > frames) n = frames - b->fxnext;
        for (vb_i64 done = 0; done < n;) {
            vb_i64 k = std::min(n - done, frames - b->fxnext);
            dx_fx_native(b, b->fxnext, (int)k);
            done += k; b->fxnext += k;
            if (b->fxnext >= frames) b->fxnext = 0;
        }
    }
    return b->fxdata.data();
}
/* n frames of the output (stereo floats): the buffers that play, the cursors forward, the notifications */
static void dx_mix(float *out, int n)
{
    memset(out, 0, sizeof(float) * 2 * (size_t)n);
    QMutexLocker lk(&dx_mixer.m);
    for (size_t k = 0; k < dx_mixer.playing.size(); k++) {
        DxSBuf *b = dx_mixer.playing[k];
        vb_i64 frames = b->size() / b->align;
        if (!b->play || frames <= 0) continue;
        float gl, gr;
        dx_sbuf_gains(b, &gl, &gr);              /* (3D: the distance and the side of the listener) */
        double step = (double)b->rate_now() / DX_OUT_RATE;
        const vb_u8 *d = b->data->data();
        float *dst = out;
        std::vector<float> fxbuf;
        bool native = !b->fx.empty() && dx_fx_native && dx_fx_native(b, -1, 0);
        if (!b->fx.empty() && dx_fx_chain && !native) { fxbuf.assign(2 * (size_t)n, 0.0f); dst = fxbuf.data(); }
        for (int i = 0; i < n; i++) {
            vb_i64 f = (vb_i64)b->pos;
            if (f >= frames) {
                if (b->loop) { b->pos -= (double)frames; f = (vb_i64)b->pos; }
                else {
                    b->play = false; b->pos = 0;
                    for (auto &nt : b->notes) if (nt.off == -1) dx_notify_post(nt.ev);
                    break;
                }
            }
            const vb_u8 *src = native ? dx_fx_frame(b, f, frames) : d;
            float l = dx_sample(b, src, f, 0), r = b->ch > 1 ? dx_sample(b, src, f, 1) : l;
            dst[2 * i] += l * gl; dst[2 * i + 1] += r * gr;
            vb_i64 before = (vb_i64)b->pos * b->align;
            b->pos += step;
            vb_i64 after = (vb_i64)b->pos * b->align;
            for (auto &nt : b->notes)
                if (nt.off >= 0 && nt.off >= before && nt.off < after) dx_notify_post(nt.ev);
        }
        if (!fxbuf.empty()) {
            dx_fx_chain(b, fxbuf.data(), n);
            for (int i = 0; i < 2 * n; i++) out[i] += fxbuf[(size_t)i];
        }
    }
    dx_mixer.playing.erase(std::remove_if(dx_mixer.playing.begin(), dx_mixer.playing.end(), [](DxSBuf *b) { return !b->play; }),
                           dx_mixer.playing.end());
    if (dx_music_mix) dx_music_mix(out, n);
    if (dx_voice_mix) dx_voice_mix(out, n);
}

#ifndef _WIN32
struct dx_pa_spec { int format; vb_u32 rate; vb_u8 channels; };
struct dx_pa_attr { vb_u32 maxlength, tlength, prebuf, minreq, fragsize; };
static void *(*dx_pa_new)(const char *, const char *, int, const char *, const char *, const dx_pa_spec *, const void *, const dx_pa_attr *, int *);
static int (*dx_pa_write)(void *, const void *, size_t, int *);
static void (*dx_pa_free)(void *);
static int (*dx_pa_read)(void *, void *, size_t, int *);
static bool dx_pa_open_lib()
{
    void *h = dlopen("libpulse-simple.so.0", RTLD_NOW);
    if (!h) return false;
    dx_pa_new = (decltype(dx_pa_new))dlsym(h, "pa_simple_new");
    dx_pa_write = (decltype(dx_pa_write))dlsym(h, "pa_simple_write");
    dx_pa_read = (decltype(dx_pa_read))dlsym(h, "pa_simple_read");
    dx_pa_free = (decltype(dx_pa_free))dlsym(h, "pa_simple_free");
    if (!dx_pa_new || !dx_pa_write || !dx_pa_free || !dx_pa_read) { dx_pa_new = nullptr; return false; }
    return true;
}
static bool dx_pa_open()
{
    if (!dx_pa_new && !dx_pa_open_lib()) return false;
    dx_pa_spec ss = { 3, (vb_u32)DX_OUT_RATE, 2 };               /* PA_SAMPLE_S16LE */
    vb_u32 lat = DX_OUT_RATE * 4 * 40 / 1000;                    /* 40 ms */
    dx_pa_attr at = { (vb_u32)-1, lat, (vb_u32)-1, (vb_u32)-1, (vb_u32)-1 };
    int err = 0;
    QByteArray app = QCoreApplication::applicationName().toUtf8();
    dx_mixer.pa = dx_pa_new(nullptr, app.isEmpty() ? "LinBASIC" : app.constData(), 1, nullptr, "DirectSound", &ss, nullptr, &at, &err);
    return dx_mixer.pa != nullptr;
}
#endif

static void dx_wav_header(FILE *f, vb_u32 bytes, int ch, int rate, int bits)
{
    vb_u32 riff = 36 + bytes, fmtlen = 16, sr = (vb_u32)rate, avg = (vb_u32)(rate * ch * bits / 8);
    vb_u16 tag = 1, c = (vb_u16)ch, al = (vb_u16)(ch * bits / 8), b = (vb_u16)bits;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmtlen, 4, 1, f);
    fwrite(&tag, 2, 1, f); fwrite(&c, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&avg, 4, 1, f); fwrite(&al, 2, 1, f);
    fwrite(&b, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
}
void DxMixer::run()
{
    const int n = DX_OUT_RATE / 100;             /* 10 ms */
    std::vector<float> f(2 * (size_t)n);
    std::vector<vb_i16> s(2 * (size_t)n);
    QElapsedTimer clk; clk.start();
    vb_i64 done = 0;
#ifdef _WIN32
    HWAVEOUT wo = nullptr;
    WAVEHDR hdr[6]; std::vector<vb_i16> wbuf[6];
    if (mode == 1) {
        WAVEFORMATEX wf; memset(&wf, 0, sizeof wf);
        wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = DX_OUT_RATE; wf.wBitsPerSample = 16;
        wf.nBlockAlign = 4; wf.nAvgBytesPerSec = DX_OUT_RATE * 4;
        if (waveOutOpen(&wo, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { wo = nullptr; mode = 0; }
        for (int i = 0; i < 6; i++) { wbuf[i].assign(2 * (size_t)n, 0); memset(&hdr[i], 0, sizeof hdr[i]); hdr[i].dwFlags = WHDR_DONE; }
    }
#endif
    while (!quit) {
        dx_mix(f.data(), n);
        for (int i = 0; i < 2 * n; i++) { float v = f[i] * 32767.0f; s[i] = (vb_i16)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
        if (mode == 1) {
#ifdef _WIN32
            int k = -1;
            while (!quit && k < 0) {
                for (int i = 0; i < 6; i++) if (hdr[i].dwFlags & WHDR_DONE) { k = i; break; }
                if (k < 0) QThread::msleep(2);
            }
            if (k < 0) break;
            if (hdr[k].dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(wo, &hdr[k], sizeof hdr[k]);
            memcpy(wbuf[k].data(), s.data(), s.size() * 2);
            hdr[k].lpData = (LPSTR)wbuf[k].data(); hdr[k].dwBufferLength = (DWORD)(s.size() * 2); hdr[k].dwFlags = 0;
            waveOutPrepareHeader(wo, &hdr[k], sizeof hdr[k]);
            waveOutWrite(wo, &hdr[k], sizeof hdr[k]);
            continue;
#else
            int err = 0;
            if (dx_pa_write(pa, s.data(), s.size() * 2, &err) >= 0) continue;
            mode = 0;                            /* (the sound server went away: the clock from here) */
            clk.restart(); done = 0;
#endif
        }
        if (mode == 2 && wav) { fwrite(s.data(), 2, s.size(), wav); wavbytes += (vb_u32)(s.size() * 2); }
        done += n;                               /* the clock: 10 ms a block */
        qint64 due = done * 1000 / DX_OUT_RATE - clk.elapsed();
        if (due > 0) QThread::msleep((unsigned long)due);
    }
#ifdef _WIN32
    if (wo) { waveOutReset(wo); for (int i = 0; i < 6; i++) if (hdr[i].dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutClose(wo); }
#endif
}
static void dx_mixer_end()
{
    if (!dx_mixer.th) return;
    dx_mixer.quit = true;
    dx_mixer.th->wait(2000);
    if (dx_mixer.wav) { fseek(dx_mixer.wav, 0, SEEK_SET); dx_wav_header(dx_mixer.wav, dx_mixer.wavbytes, 2, DX_OUT_RATE, 16); fclose(dx_mixer.wav); dx_mixer.wav = nullptr; }
#ifndef _WIN32
    if (dx_mixer.pa) { dx_pa_free(dx_mixer.pa); dx_mixer.pa = nullptr; }
#endif
}
static void dx_mixer_start()
{
    if (dx_mixer.th) return;
    QByteArray how = qgetenv("LINBASIC_DX_SOUND");
    if (how.startsWith("file:")) {
        dx_mixer.wav = fopen(how.mid(5).constData(), "wb");
        if (dx_mixer.wav) { dx_wav_header(dx_mixer.wav, 0, 2, DX_OUT_RATE, 16); dx_mixer.mode = 2; }
    } else if (how != "none") {
#ifdef _WIN32
        dx_mixer.mode = 1;
#else
        dx_mixer.mode = dx_pa_open() ? 1 : 0;
#endif
    }
    dx_mixer.th = QThread::create([]() { dx_mixer.run(); });
    dx_mixer.th->start(QThread::HighPriority);
    atexit(dx_mixer_end);
}

DxSBuf::~DxSBuf()
{
    {
        QMutexLocker lk(&dx_mixer.m);
        dx_mixer.playing.erase(std::remove(dx_mixer.playing.begin(), dx_mixer.playing.end(), this), dx_mixer.playing.end());
    }
    if (ds) dx_release(ds);
}

/* ---------------------------------------------------------------- DirectSound */
DXM(IDirectX7, GetDSEnum)(dxif *self, dxif **retval)
{
    (void)self;
    DxEnum *e = new DxEnum;                      /* (dx7vb in the VM: the primary driver, then the device) */
    e->names << "" << "";
    e->descs << "Primary Sound Driver" << "Speakers";
    e->guids << "{00000000-0000-0000-0000-000000000000}" << "{BD6DD71A-3DEB-11D1-B171-00C04FC20000}";
    *retval = dx_new("DirectSoundEnum", e);
    return *retval ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectSoundEnum, GetCount)(dxif *self, vb_i32 *count) { DxEnum *e = dx_impl<DxEnum>(self); *count = e ? (vb_i32)e->names.size() : 0; return DX_OK; }
DXM(DirectSoundEnum, GetName)(dxif *self, vb_i32 index, vb_wchar **guid) { return dx_enum_get(self, index, 0, guid); }
DXM(DirectSoundEnum, GetDescription)(dxif *self, vb_i32 index, vb_wchar **guid) { return dx_enum_get(self, index, 1, guid); }
DXM(DirectSoundEnum, GetGuid)(dxif *self, vb_i32 index, vb_wchar **guid) { return dx_enum_get(self, index, 2, guid); }
DXM(IDirectX7, DirectSoundCreate)(dxif *self, vb_wchar *guid, dxif **ret)
{
    (void)self; (void)guid;
    *ret = dx_new("DirectSound", new DxSound);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectSound, SetCooperativeLevel)(dxif *self, vb_i32 hwnd, vb_i32 level)
{
    DxSound *s = dx_impl<DxSound>(self);
    if (!s) return DDERR_INVALIDOBJECT;
    if (level < 1 || level > 4) return DXE_INVALIDARG;
    s->hwnd = hwnd; s->level = level; s->coop = true;
    return DX_OK;
}
DXM(DirectSound, GetSpeakerConfig)(dxif *self, vb_i32 *speakerConfig) { (void)self; *speakerConfig = 0x140004; return DX_OK; }
DXM(DirectSound, SetSpeakerConfig)(dxif *self, vb_i32 speakerConfig) { (void)self; (void)speakerConfig; return DX_OK; }
DXM(DirectSound, GetCaps)(dxif *self, DX_DSCAPS *c)
{
    (void)self;
    memset(c, 0, sizeof *c);
    c->lSize = (vb_i32)sizeof *c; c->lFlags = 0xF1F; c->lMinSecondarySampleRate = 100; c->lMaxSecondarySampleRate = 200000;
    c->lPrimaryBuffers = 1;
    return DX_OK;
}
static bool dx_format_ok(const DX_WAVEFORMATEX *w)
{
    return w->nFormatTag == 1 && (w->nChannels == 1 || w->nChannels == 2) && (w->nBitsPerSample == 8 || w->nBitsPerSample == 16) &&
           w->lSamplesPerSec >= 100 && w->lSamplesPerSec <= 200000;
}
static dxif *dx_sbuf_new(dxif *ds, vb_i32 flags, int ch, int bits, int rate, vb_i32 bytes)
{
    DxSBuf *b = new DxSBuf;
    b->flags = flags; b->ch = ch; b->bits = bits; b->rate = rate; b->align = ch * bits / 8;
    b->data = std::make_shared<std::vector<vb_u8>>((size_t)bytes, (vb_u8)(bits == 8 ? 128 : 0));
    dxif *r = dx_new("DirectSoundBuffer", b);
    if (!r) return nullptr;
    b->ds = ds; dx_keep(ds);
    return r;
}
DXM(DirectSound, CreateSoundBuffer)(dxif *self, DX_DSBUFFERDESC *bufferDesc, DX_WAVEFORMATEX *format, dxif **soundBuffer)
{
    *soundBuffer = nullptr;
    if (!dx_impl<DxSound>(self)) return DDERR_INVALIDOBJECT;
    if (bufferDesc->lFlags & DSBCAPS_PRIMARYBUFFER) {   /* the primary buffer: 2 channels, 22050 Hz, 8 bits (dx7vb in the VM) */
        *soundBuffer = dx_sbuf_new(self, bufferDesc->lFlags, 2, 8, 22050, 32768);
        if (!*soundBuffer) return DXE_OUTOFMEMORY;
        dx_impl<DxSBuf>(*soundBuffer)->primary = true;
        return DX_OK;
    }
    if (!dx_format_ok(format) || bufferDesc->lBufferBytes < 4 || bufferDesc->lBufferBytes > 0x0FFFFFFF) return DXE_INVALIDARG;
    *soundBuffer = dx_sbuf_new(self, bufferDesc->lFlags, format->nChannels, format->nBitsPerSample, format->lSamplesPerSec, bufferDesc->lBufferBytes);
    return *soundBuffer ? DX_OK : DXE_OUTOFMEMORY;
}
/* a WAV file (PCM, 8 / 16 bits, 1 / 2 channels): its format and its samples */
static bool dx_wav_read(const QByteArray &f, DX_WAVEFORMATEX *w, QByteArray *data)
{
    if (f.size() < 12 || memcmp(f.constData(), "RIFF", 4) || memcmp(f.constData() + 8, "WAVE", 4)) return false;
    bool fmt = false;
    for (vb_i64 p = 12; p + 8 <= f.size();) {
        vb_u32 n; memcpy(&n, f.constData() + p + 4, 4);
        const char *c = f.constData() + p + 8;
        if (!memcmp(f.constData() + p, "fmt ", 4) && n >= 16) {
            memset(w, 0, sizeof *w);
            memcpy(&w->nFormatTag, c, 2); memcpy(&w->nChannels, c + 2, 2); memcpy(&w->lSamplesPerSec, c + 4, 4);
            memcpy(&w->lAvgBytesPerSec, c + 8, 4); memcpy(&w->nBlockAlign, c + 12, 2); memcpy(&w->nBitsPerSample, c + 14, 2);
            fmt = true;
        } else if (!memcmp(f.constData() + p, "data", 4)) {
            *data = f.mid((int)p + 8, (int)std::min<vb_i64>(n, f.size() - p - 8));
            return fmt;
        }
        p += 8 + (vb_i64)n + (n & 1);
    }
    return false;
}
static DXHR dx_sbuf_from_wav(dxif *self, const QByteArray &file, DX_DSBUFFERDESC *desc, DX_WAVEFORMATEX *w, dxif **sb)
{
    QByteArray data;
    DX_WAVEFORMATEX f;
    if (!dx_wav_read(file, &f, &data)) return DSERR_BADFORMAT;
    if (!dx_format_ok(&f) || data.size() < 4) return DSERR_BADFORMAT;
    *sb = dx_sbuf_new(self, desc->lFlags, f.nChannels, f.nBitsPerSample, f.lSamplesPerSec, data.size());
    if (!*sb) return DXE_OUTOFMEMORY;
    memcpy(dx_impl<DxSBuf>(*sb)->data->data(), data.constData(), (size_t)data.size());
    desc->lBufferBytes = data.size();            /* (dx7vb fills these, lFlags as it was) */
    *w = f;
    return DX_OK;
}
DXM(DirectSound, CreateSoundBufferFromFile)(dxif *self, vb_wchar *filename, DX_DSBUFFERDESC *bufferDesc, DX_WAVEFORMATEX *format, dxif **soundBuffer)
{
    *soundBuffer = nullptr;
    if (!dx_impl<DxSound>(self)) return DDERR_INVALIDOBJECT;
    QFile f(dx_path(filename));
    if (!f.open(QIODevice::ReadOnly)) return DX_FILENOTFOUND;
    return dx_sbuf_from_wav(self, f.readAll(), bufferDesc, format, soundBuffer);
}
DXM(DirectSound, CreateSoundBufferFromResource)(dxif *self, vb_wchar *dll, vb_wchar *resourceName, DX_DSBUFFERDESC *bufferDesc, DX_WAVEFORMATEX *format, dxif **soundBuffer)
{
    (void)dll;
    *soundBuffer = nullptr;
    vb_i32 mk = vb_mark();
    vbvar v = vb_loadresdata(vb_v_s(vs(dx_str(resourceName))), vb_v_s(vs("WAVE")));
    QByteArray file;
    if (!vb_errpend && (v.vt & VT_ARRAY) && v.u.a && v.u.a->data) file = QByteArray(v.u.a->data, v.u.a->n * v.u.a->esz);
    if (vb_errpend) vb_err_clear_pending();
    vb_release(mk);
    if (file.isEmpty()) return DX_FILENOTFOUND;
    return dx_sbuf_from_wav(self, file, bufferDesc, format, soundBuffer);
}
DXM(DirectSound, DuplicateSoundBuffer)(dxif *self, dxif *original, dxif **Duplicate)
{
    *Duplicate = nullptr;
    DxSBuf *o = dx_impl<DxSBuf>(original);
    if (!o || o->primary) return DXE_INVALIDARG;
    DxSBuf *b = new DxSBuf;
    b->flags = o->flags; b->ch = o->ch; b->bits = o->bits; b->rate = o->rate; b->align = o->align;
    b->data = o->data; b->volume = o->volume; b->pan = o->pan;
    *Duplicate = dx_new("DirectSoundBuffer", b);
    if (!*Duplicate) return DXE_OUTOFMEMORY;
    b->ds = self; dx_keep(self);
    return DX_OK;
}

/* ---------------------------------------------------------------- sound buffers */
static DxSBuf *dx_sbuf(dxif *p) { return dx_impl<DxSBuf>(p); }
DXM(DirectSoundBuffer, GetCaps)(dxif *self, DX_DSBCAPS *caps)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    memset(caps, 0, sizeof *caps);
    caps->lSize = (vb_i32)sizeof *caps; caps->lFlags = b->flags | DSBCAPS_LOCSOFTWARE; caps->lBufferBytes = b->size();
    return DX_OK;
}
DXM(DirectSoundBuffer, GetFormat)(dxif *self, DX_WAVEFORMATEX *w)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    memset(w, 0, sizeof *w);
    w->nFormatTag = 1; w->nChannels = (vb_i16)b->ch; w->lSamplesPerSec = b->rate; w->nBitsPerSample = (vb_i16)b->bits;
    w->nBlockAlign = (vb_i16)b->align; w->lAvgBytesPerSec = b->rate * b->align;
    return DX_OK;
}
DXM(DirectSoundBuffer, SetFormat)(dxif *self, DX_WAVEFORMATEX *w)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (!b->primary) return DSERR_INVALIDCALL;
    if (!dx_format_ok(w)) return DXE_INVALIDARG;
    b->ch = w->nChannels; b->bits = w->nBitsPerSample; b->rate = w->lSamplesPerSec; b->align = b->ch * b->bits / 8;
    return DX_OK;
}
DXM(DirectSoundBuffer, GetVolume)(dxif *self, vb_i32 *v)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (!(b->flags & DSBCAPS_CTRLVOLUME)) return DSERR_CONTROLUNAVAIL;
    *v = b->volume;
    return DX_OK;
}
DXM(DirectSoundBuffer, SetVolume)(dxif *self, vb_i32 v)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (!(b->flags & DSBCAPS_CTRLVOLUME)) return DSERR_CONTROLUNAVAIL;
    if (v > 0 || v < -10000) return DXE_INVALIDARG;
    QMutexLocker lk(&dx_mixer.m);
    b->volume = v;
    return DX_OK;
}
DXM(DirectSoundBuffer, GetPan)(dxif *self, vb_i32 *v)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (!(b->flags & DSBCAPS_CTRLPAN)) return DSERR_CONTROLUNAVAIL;
    *v = b->pan;
    return DX_OK;
}
DXM(DirectSoundBuffer, SetPan)(dxif *self, vb_i32 v)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (!(b->flags & DSBCAPS_CTRLPAN)) return DSERR_CONTROLUNAVAIL;
    if (v > 10000 || v < -10000) return DXE_INVALIDARG;
    QMutexLocker lk(&dx_mixer.m);
    b->pan = v;
    return DX_OK;
}
DXM(DirectSoundBuffer, GetFrequency)(dxif *self, vb_i32 *v)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (!(b->flags & DSBCAPS_CTRLFREQUENCY)) return DSERR_CONTROLUNAVAIL;
    *v = b->rate_now();
    return DX_OK;
}
DXM(DirectSoundBuffer, SetFrequency)(dxif *self, vb_i32 v)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (!(b->flags & DSBCAPS_CTRLFREQUENCY)) return DSERR_CONTROLUNAVAIL;
    if (v != 0 && (v < 100 || v > 100000)) return DXE_INVALIDARG;
    QMutexLocker lk(&dx_mixer.m);
    b->freq = v;
    return DX_OK;
}
DXM(DirectSoundBuffer, GetStatus)(dxif *self, vb_i32 *st)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    QMutexLocker lk(&dx_mixer.m);
    *st = b->play ? (DSBSTATUS_PLAYING | (b->loop ? DSBSTATUS_LOOPING : 0)) : 0;
    return DX_OK;
}
DXM(DirectSoundBuffer, GetCurrentPosition)(dxif *self, DX_DSCURSORS *c)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    QMutexLocker lk(&dx_mixer.m);
    vb_i32 play = (vb_i32)((vb_i64)b->pos * b->align);
    if (b->size()) play %= b->size();
    c->lPlay = play;
    c->lWrite = play;
    if (b->play && b->size()) {                  /* the write cursor: 30 ms ahead (DirectSound's software mixing, oracle dx4) */
        vb_i32 lead = b->rate_now() * 30 / 1000 * b->align;
        c->lWrite = (play + lead) % b->size();
    }
    return DX_OK;
}
DXM(DirectSoundBuffer, SetCurrentPosition)(dxif *self, vb_i32 p)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (b->primary) return DSERR_INVALIDCALL;
    if (p < 0 || p >= b->size()) return DXE_INVALIDARG;
    QMutexLocker lk(&dx_mixer.m);
    b->pos = (double)(p / b->align);
    return DX_OK;
}
DXM(DirectSoundBuffer, Play)(dxif *self, vb_i32 flags)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (b->primary) return DX_OK;
    dx_mixer_start();
    QMutexLocker lk(&dx_mixer.m);
    b->loop = (flags & DSBPLAY_LOOPING) != 0;
    if (!b->play) { b->play = true; dx_mixer.playing.push_back(b); }
    return DX_OK;
}
DXM(DirectSoundBuffer, Stop)(dxif *self)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    QMutexLocker lk(&dx_mixer.m);
    if (b->play) {
        b->play = false;
        dx_mixer.playing.erase(std::remove(dx_mixer.playing.begin(), dx_mixer.playing.end(), b), dx_mixer.playing.end());
        for (auto &nt : b->notes) if (nt.off == -1) dx_notify_post(nt.ev);
    }
    return DX_OK;
}
DXM(DirectSoundBuffer, restore)(dxif *self) { (void)self; return DX_OK; }
/* WriteBuffer / ReadBuffer: bytes from / into the program's memory (buffer As Any), around the end of the buffer. As
   dx7vb.dll does (oracle DEV-18/dx6), the program's memory stands for the whole sound buffer: the bytes of offset
   start are at buffer + start; what goes past the end of the buffer (DirectSound's second part, from 0) dx7vb takes
   from a wrong place (WriteBuffer: bytes of its own stack) or leaves (ReadBuffer): here it stays as it was */
static DXHR dx_sbuf_io(dxif *self, vb_i32 start, vb_i32 size, void *buffer, vb_i32 flags, bool write)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    vb_i32 n = b->size();
    if (flags & DSBLOCK_ENTIREBUFFER) { start = 0; size = n; }
    if (start < 0 || start >= n || size < 0 || size > n || !buffer) return DXE_INVALIDARG;
    QMutexLocker lk(&dx_mixer.m);
    vb_u8 *d = b->data->data(), *p = (vb_u8 *)buffer + start;
    vb_i32 first = std::min(size, n - start);
    if (write) memcpy(d + start, p, (size_t)first);
    else memcpy(p, d + start, (size_t)first);
    return DX_OK;
}
DXM(DirectSoundBuffer, WriteBuffer)(dxif *self, vb_i32 start, vb_i32 size, void *buffer, vb_i32 flags)
{ return dx_sbuf_io(self, start, size, buffer, flags, true); }
DXM(DirectSoundBuffer, ReadBuffer)(dxif *self, vb_i32 start, vb_i32 size, void *buffer, vb_i32 flags)
{ return dx_sbuf_io(self, start, size, buffer, flags, false); }
/* DSBPOSITIONNOTIFY: lOffset, hEventNotify (an event of dx.CreateEvent); DSBPN_OFFSETSTOP (-1): when it stops */
static bool dx_notes_of(vbvar *psa, vb_i32 n, std::vector<DxNotify> *v)
{
    if (!psa || !(psa->vt & VT_ARRAY) || !psa->u.a || !psa->u.a->data || n < 0 || n > psa->u.a->n) return false;
    vbarr *a = psa->u.a;
    for (vb_i32 i = 0; i < n; i++) {
        DxNotify nt; memcpy(&nt.off, a->data + (size_t)i * a->esz, 4); memcpy(&nt.ev, a->data + (size_t)i * a->esz + 4, 4);
        v->push_back(nt);
    }
    return true;
}
DXM(DirectSoundBuffer, SetNotificationPositions)(dxif *self, vb_i32 nElements, vbvar *psa)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (b->play) return DSERR_INVALIDCALL;
    std::vector<DxNotify> v;
    if (!dx_notes_of(psa, nElements, &v)) return DXE_INVALIDARG;
    for (auto &nt : v) if (nt.off != -1 && (nt.off < 0 || nt.off >= b->size())) return DXE_INVALIDARG;
    QMutexLocker lk(&dx_mixer.m);
    b->notes = v;
    return DX_OK;
}
DXM(DirectSoundBuffer, SaveToFile)(dxif *self, vb_wchar *filename)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    FILE *f = fopen(QFile::encodeName(dx_path(filename)).constData(), "wb");
    if (!f) return DX_FILENOTFOUND;
    dx_wav_header(f, (vb_u32)b->size(), b->ch, b->rate, b->bits);
    fwrite(b->data->data(), 1, (size_t)b->size(), f);
    fclose(f);
    return DX_OK;
}

/* ---------------------------------------------------------------- 3D: the buffer and the listener */
struct Dx3DBuf : DxImpl { dxif *buf = nullptr; ~Dx3DBuf() override { if (buf) dx_release(buf); } };
struct Dx3DLis : DxImpl { dxif *buf = nullptr; ~Dx3DLis() override { if (buf) dx_release(buf); } };
DXM(DirectSoundBuffer, GetDirectSound3DBuffer)(dxif *self, dxif **lpdsb)
{
    DxSBuf *b = dx_sbuf(self);
    *lpdsb = nullptr;
    if (!b) return DDERR_INVALIDOBJECT;
    if (!(b->flags & DSBCAPS_CTRL3D) || b->primary) return DXE_NOINTERFACE;
    Dx3DBuf *t = new Dx3DBuf;
    t->buf = self; dx_keep(self);
    *lpdsb = dx_new("DirectSound3DBuffer", t);
    return *lpdsb ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectSoundBuffer, GetDirectSound3DListener)(dxif *self, dxif **lpdsl)
{
    DxSBuf *b = dx_sbuf(self);
    *lpdsl = nullptr;
    if (!b) return DDERR_INVALIDOBJECT;
    if (!b->primary || !(b->flags & DSBCAPS_CTRL3D)) return DXE_NOINTERFACE;
    Dx3DLis *t = new Dx3DLis;
    t->buf = self; dx_keep(self);
    *lpdsl = dx_new("DirectSound3DListener", t);
    return *lpdsl ? DX_OK : DXE_OUTOFMEMORY;
}
static DxSBuf *dx_3d(dxif *self) { Dx3DBuf *t = dx_impl<Dx3DBuf>(self); return t ? dx_sbuf(t->buf) : nullptr; }
DXM(DirectSound3DBuffer, SetPosition)(dxif *self, float x, float y, float z, vb_i32 applyFlag)
{ (void)applyFlag; DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; QMutexLocker lk(&dx_mixer.m); b->x = x; b->y = y; b->z = z; return DX_OK; }
DXM(DirectSound3DBuffer, GetPosition)(dxif *self, DX_D3DVECTOR *position)
{ DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; position->x = b->x; position->y = b->y; position->z = b->z; return DX_OK; }
DXM(DirectSound3DBuffer, SetMinDistance)(dxif *self, float minDistance, vb_i32 applyFlag) { (void)applyFlag; DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; b->mind = minDistance; return DX_OK; }
DXM(DirectSound3DBuffer, GetMinDistance)(dxif *self, float *minDistance) { DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; *minDistance = b->mind; return DX_OK; }
DXM(DirectSound3DBuffer, SetMaxDistance)(dxif *self, float maxDistance, vb_i32 applyFlag) { (void)applyFlag; DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; b->maxd = maxDistance; return DX_OK; }
DXM(DirectSound3DBuffer, GetMaxDistance)(dxif *self, float *maxDistance) { DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; *maxDistance = b->maxd; return DX_OK; }
DXM(DirectSound3DBuffer, SetMode)(dxif *self, vb_i32 mode, vb_i32 applyFlag) { (void)applyFlag; DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; b->mode3d = mode; return DX_OK; }
DXM(DirectSound3DBuffer, GetMode)(dxif *self, vb_i32 *mode) { DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; *mode = b->mode3d; return DX_OK; }
DXM(DirectSound3DBuffer, GetDirectSoundBuffer)(dxif *self, dxif **retval)
{ Dx3DBuf *t = dx_impl<Dx3DBuf>(self); *retval = nullptr; if (!t) return DDERR_INVALIDOBJECT; dx_keep(t->buf); *retval = t->buf; return DX_OK; }
DXM(DirectSound3DBuffer, SetVelocity)(dxif *self, float x, float y, float z, vb_i32 applyFlag)
{ (void)applyFlag; DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; b->vx = x; b->vy = y; b->vz = z; return DX_OK; }
DXM(DirectSound3DBuffer, GetVelocity)(dxif *self, DX_D3DVECTOR *velocity)
{ DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; velocity->x = b->vx; velocity->y = b->vy; velocity->z = b->vz; return DX_OK; }
DXM(DirectSound3DBuffer, SetConeOrientation)(dxif *self, float x, float y, float z, vb_i32 applyFlag)
{ (void)applyFlag; DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; b->cx = x; b->cy = y; b->cz = z; return DX_OK; }
DXM(DirectSound3DBuffer, GetConeOrientation)(dxif *self, DX_D3DVECTOR *orientation)
{ DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; orientation->x = b->cx; orientation->y = b->cy; orientation->z = b->cz; return DX_OK; }
DXM(DirectSound3DBuffer, SetConeAngles)(dxif *self, vb_i32 inCone, vb_i32 outCone, vb_i32 applyFlag)
{
    (void)applyFlag; DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT;
    if (inCone < 0 || inCone > 360 || outCone < 0 || outCone > 360 || inCone > outCone) return DXE_INVALIDARG;
    b->cin = inCone; b->cout = outCone; return DX_OK;
}
DXM(DirectSound3DBuffer, GetConeAngles)(dxif *self, vb_i32 *inCone, vb_i32 *outCone)
{ DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; *inCone = b->cin; *outCone = b->cout; return DX_OK; }
DXM(DirectSound3DBuffer, SetConeOutsideVolume)(dxif *self, vb_i32 coneOutsideVolume, vb_i32 applyFlag)
{ (void)applyFlag; DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; if (coneOutsideVolume > 0 || coneOutsideVolume < -10000) return DXE_INVALIDARG; b->cvol = coneOutsideVolume; return DX_OK; }
DXM(DirectSound3DBuffer, GetConeOutsideVolume)(dxif *self, vb_i32 *coneOutsideVolume)
{ DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT; *coneOutsideVolume = b->cvol; return DX_OK; }
DXM(DirectSound3DBuffer, GetAllParameters)(dxif *self, DX_DS3DBUFFER *p)
{
    DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT;
    p->lSize = (vb_i32)sizeof *p; p->vPostion.x = b->x; p->vPostion.y = b->y; p->vPostion.z = b->z;
    p->vVelocity.x = b->vx; p->vVelocity.y = b->vy; p->vVelocity.z = b->vz; p->lInsideConeAngle = b->cin; p->lOutsideConeAngle = b->cout;
    p->vConeOrientation.x = b->cx; p->vConeOrientation.y = b->cy; p->vConeOrientation.z = b->cz; p->lConeOutsideVolume = b->cvol;
    p->minDistance = b->mind; p->maxDistance = b->maxd; p->lMode = b->mode3d;
    return DX_OK;
}
DXM(DirectSound3DBuffer, SetAllParameters)(dxif *self, DX_DS3DBUFFER *p, vb_i32 applyFlag)
{
    (void)applyFlag; DxSBuf *b = dx_3d(self); if (!b) return DDERR_INVALIDOBJECT;
    QMutexLocker lk(&dx_mixer.m);
    b->x = p->vPostion.x; b->y = p->vPostion.y; b->z = p->vPostion.z; b->vx = p->vVelocity.x; b->vy = p->vVelocity.y; b->vz = p->vVelocity.z;
    b->cin = p->lInsideConeAngle; b->cout = p->lOutsideConeAngle; b->cx = p->vConeOrientation.x; b->cy = p->vConeOrientation.y;
    b->cz = p->vConeOrientation.z; b->cvol = p->lConeOutsideVolume; b->mind = p->minDistance; b->maxd = p->maxDistance; b->mode3d = p->lMode;
    return DX_OK;
}
DXM(DirectSound3DBuffer, GetDirectSound3DListener)(dxif *self, dxif **retval)
{
    Dx3DBuf *t = dx_impl<Dx3DBuf>(self); *retval = nullptr; if (!t) return DDERR_INVALIDOBJECT;
    Dx3DLis *l = new Dx3DLis; l->buf = t->buf; dx_keep(t->buf);
    *retval = dx_new("DirectSound3DListener", l);
    return *retval ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectSound3DListener, SetVelocity)(dxif *self, float x, float y, float z, vb_i32 applyFlag) { (void)self; (void)applyFlag; dx_listener.vx = x; dx_listener.vy = y; dx_listener.vz = z; return DX_OK; }
DXM(DirectSound3DListener, GetVelocity)(dxif *self, DX_D3DVECTOR *velocity) { (void)self; velocity->x = dx_listener.vx; velocity->y = dx_listener.vy; velocity->z = dx_listener.vz; return DX_OK; }
DXM(DirectSound3DListener, GetAllParameters)(dxif *self, DX_DS3DLISTENER *p)
{
    (void)self;
    p->lSize = (vb_i32)sizeof *p; p->vPosition.x = dx_listener.x; p->vPosition.y = dx_listener.y; p->vPosition.z = dx_listener.z;
    p->vVelocity.x = dx_listener.vx; p->vVelocity.y = dx_listener.vy; p->vVelocity.z = dx_listener.vz;
    p->vOrientFront.x = dx_listener.fx; p->vOrientFront.y = dx_listener.fy; p->vOrientFront.z = dx_listener.fz;
    p->vOrientTop.x = dx_listener.tx; p->vOrientTop.y = dx_listener.ty; p->vOrientTop.z = dx_listener.tz;
    p->distanceFactor = dx_listener.dist; p->rolloffFactor = dx_listener.roll; p->dopplerFactor = dx_listener.dopp;
    return DX_OK;
}
DXM(DirectSound3DListener, SetAllParameters)(dxif *self, DX_DS3DLISTENER *p, vb_i32 applyFlag)
{
    (void)self; (void)applyFlag;
    QMutexLocker lk(&dx_mixer.m);
    dx_listener.x = p->vPosition.x; dx_listener.y = p->vPosition.y; dx_listener.z = p->vPosition.z;
    dx_listener.vx = p->vVelocity.x; dx_listener.vy = p->vVelocity.y; dx_listener.vz = p->vVelocity.z;
    dx_listener.fx = p->vOrientFront.x; dx_listener.fy = p->vOrientFront.y; dx_listener.fz = p->vOrientFront.z;
    dx_listener.tx = p->vOrientTop.x; dx_listener.ty = p->vOrientTop.y; dx_listener.tz = p->vOrientTop.z;
    dx_listener.dist = p->distanceFactor; dx_listener.roll = p->rolloffFactor; dx_listener.dopp = p->dopplerFactor;
    return DX_OK;
}
DXM(DirectSound3DListener, GetDirectSoundBuffer)(dxif *self, dxif **retval)
{ Dx3DLis *t = dx_impl<Dx3DLis>(self); *retval = nullptr; if (!t) return DDERR_INVALIDOBJECT; dx_keep(t->buf); *retval = t->buf; return DX_OK; }
DXM(DirectSound3DListener, SetPosition)(dxif *self, float x, float y, float z, vb_i32 applyFlag)
{ (void)self; (void)applyFlag; QMutexLocker lk(&dx_mixer.m); dx_listener.x = x; dx_listener.y = y; dx_listener.z = z; return DX_OK; }
DXM(DirectSound3DListener, GetPosition)(dxif *self, DX_D3DVECTOR *position)
{ (void)self; position->x = dx_listener.x; position->y = dx_listener.y; position->z = dx_listener.z; return DX_OK; }
DXM(DirectSound3DListener, SetOrientation)(dxif *self, float xFront, float yFront, float zFront, float xTop, float yTop, float zTop, vb_i32 applyFlag)
{
    (void)self; (void)applyFlag;
    dx_listener.fx = xFront; dx_listener.fy = yFront; dx_listener.fz = zFront; dx_listener.tx = xTop; dx_listener.ty = yTop; dx_listener.tz = zTop;
    return DX_OK;
}
DXM(DirectSound3DListener, GetOrientation)(dxif *self, DX_D3DVECTOR *orientFront, DX_D3DVECTOR *orientTop)
{
    (void)self;
    orientFront->x = dx_listener.fx; orientFront->y = dx_listener.fy; orientFront->z = dx_listener.fz;
    orientTop->x = dx_listener.tx; orientTop->y = dx_listener.ty; orientTop->z = dx_listener.tz;
    return DX_OK;
}
DXM(DirectSound3DListener, SetRolloffFactor)(dxif *self, float rolloffFactor, vb_i32 applyFlag) { (void)self; (void)applyFlag; dx_listener.roll = rolloffFactor; return DX_OK; }
DXM(DirectSound3DListener, GetRolloffFactor)(dxif *self, float *rolloffFactor) { (void)self; *rolloffFactor = dx_listener.roll; return DX_OK; }
DXM(DirectSound3DListener, SetDistanceFactor)(dxif *self, float distanceFactor, vb_i32 applyFlag) { (void)self; (void)applyFlag; dx_listener.dist = distanceFactor; return DX_OK; }
DXM(DirectSound3DListener, GetDistanceFactor)(dxif *self, float *distanceFactor) { (void)self; *distanceFactor = dx_listener.dist; return DX_OK; }
DXM(DirectSound3DListener, SetDopplerFactor)(dxif *self, float dopplerFactor, vb_i32 applyFlag) { (void)self; (void)applyFlag; dx_listener.dopp = dopplerFactor; return DX_OK; }
DXM(DirectSound3DListener, GetDopplerFactor)(dxif *self, float *dopplerFactor) { (void)self; *dopplerFactor = dx_listener.dopp; return DX_OK; }
DXM(DirectSound3DListener, CommitDeferredSettings)(dxif *self) { (void)self; return DX_OK; }

/* ---------------------------------------------------------------- capture */
struct DxCapture : DxImpl {};
struct DxCBuf : DxImpl {
    std::vector<vb_u8> data; DX_WAVEFORMATEX fmt; bool run = false, loop = false; vb_i64 pos = 0;
    QElapsedTimer clk; QByteArray src; vb_i64 srcpos = 0; std::vector<DxNotify> notes;
    bool live = false;                           /* the microphone (PulseAudio / waveIn): a thread records */
    QThread *th = nullptr; volatile bool quit = false; QMutex m;
    ~DxCBuf() override { stop_live(); }
    void advance();
    void put(const vb_u8 *p, vb_i64 n);
    bool start_live();
    void stop_live() { if (th) { quit = true; th->wait(2000); delete th; th = nullptr; } }
};
/* bytes recorded into the buffer, around its end; the notifications of the offsets they pass */
void DxCBuf::put(const vb_u8 *p, vb_i64 n)
{
    QMutexLocker lk(&m);
    for (vb_i64 i = 0; i < n && run; i++) {
        vb_i64 q = pos % (vb_i64)data.size();
        data[(size_t)q] = p[i];
        for (auto &nt : notes) if (nt.off == q) dx_notify_post(nt.ev);
        pos++;
        if (!loop && pos >= (vb_i64)data.size()) {
            run = false; pos = 0;
            for (auto &nt : notes) if (nt.off == -1) dx_notify_post(nt.ev);
        }
    }
}
bool DxCBuf::start_live()
{
    QByteArray how = qgetenv("LINBASIC_DX_SOUND");
    if (how == "none" || how.startsWith("file:")) return false;
    quit = false;
#ifdef _WIN32
    th = QThread::create([this]() {
        WAVEFORMATEX wf; memset(&wf, 0, sizeof wf);
        wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = (WORD)fmt.nChannels; wf.nSamplesPerSec = (DWORD)fmt.lSamplesPerSec;
        wf.wBitsPerSample = (WORD)fmt.nBitsPerSample; wf.nBlockAlign = (WORD)fmt.nBlockAlign; wf.nAvgBytesPerSec = (DWORD)fmt.lAvgBytesPerSec;
        HWAVEIN wi;
        if (waveInOpen(&wi, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return;
        int blk = std::max(fmt.nBlockAlign * 1, (int)(fmt.lAvgBytesPerSec / 50)); blk -= blk % std::max<int>(1, fmt.nBlockAlign);
        WAVEHDR h[4]; std::vector<char> b[4];
        for (int i = 0; i < 4; i++) {
            b[i].assign((size_t)blk, 0); memset(&h[i], 0, sizeof h[i]); h[i].lpData = b[i].data(); h[i].dwBufferLength = (DWORD)blk;
            waveInPrepareHeader(wi, &h[i], sizeof h[i]); waveInAddBuffer(wi, &h[i], sizeof h[i]);
        }
        waveInStart(wi);
        while (!quit) {
            bool any = false;
            for (int i = 0; i < 4; i++)
                if (h[i].dwFlags & WHDR_DONE) {
                    put((const vb_u8 *)h[i].lpData, h[i].dwBytesRecorded);
                    h[i].dwFlags &= ~WHDR_DONE; waveInAddBuffer(wi, &h[i], sizeof h[i]); any = true;
                }
            if (!any) QThread::msleep(5);
        }
        waveInReset(wi);
        for (int i = 0; i < 4; i++) waveInUnprepareHeader(wi, &h[i], sizeof h[i]);
        waveInClose(wi);
    });
#else
    if (!dx_pa_new && !dx_pa_open_lib()) return false;
    dx_pa_spec ss = { fmt.nBitsPerSample == 8 ? 0 : 3, (vb_u32)fmt.lSamplesPerSec, (vb_u8)fmt.nChannels };   /* U8 / S16LE */
    int err = 0;
    void *pa = dx_pa_new(nullptr, "LinBASIC", 2, nullptr, "DirectSoundCapture", &ss, nullptr, nullptr, &err);
    if (!pa) return false;
    th = QThread::create([this, pa]() {
        int blk = std::max<int>(fmt.nBlockAlign, fmt.lAvgBytesPerSec / 50);
        blk -= blk % std::max<int>(1, fmt.nBlockAlign);
        std::vector<vb_u8> b((size_t)blk);
        int e = 0;
        while (!quit && dx_pa_read(pa, b.data(), b.size(), &e) >= 0) put(b.data(), (vb_i64)b.size());
        dx_pa_free(pa);
    });
#endif
    th->start();
    return true;
}
/* what was recorded since the last look: from the file of LINBASIC_DX_SOUND_IN, silence else */
void DxCBuf::advance()
{
    if (!run || data.empty() || live) return;
    int al = fmt.nBlockAlign ? fmt.nBlockAlign : 1;
    vb_i64 want = clk.elapsed() * fmt.lAvgBytesPerSec / 1000;
    want -= want % al;
    for (; pos < want; pos++) {
        vb_i64 p = pos % (vb_i64)data.size();
        vb_u8 v = fmt.nBitsPerSample == 8 ? 128 : 0;
        if (srcpos < src.size()) v = (vb_u8)src[(int)srcpos++];
        data[(size_t)p] = v;
        for (auto &nt : notes) if (nt.off == p) dx_event_set(nt.ev);
        if (!loop && pos + 1 >= (vb_i64)data.size()) { run = false; pos = 0; return; }
    }
}
DXM(IDirectX7, DirectSoundCaptureCreate)(dxif *self, vb_wchar *guid, dxif **ret)
{
    (void)self; (void)guid;
    *ret = dx_new("DirectSoundCapture", new DxCapture);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(IDirectX7, GetDSCaptureEnum)(dxif *self, dxif **retval)
{
    (void)self;
    DxEnum *e = new DxEnum;
    e->names << "" << ""; e->descs << "Primary Sound Capture Driver" << "Microphone";
    e->guids << "{00000000-0000-0000-0000-000000000000}" << "{BD6DD71B-3DEB-11D1-B171-00C04FC20000}";
    *retval = dx_new("DirectSoundEnum", e);
    return *retval ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectSoundCapture, GetCaps)(dxif *self, DX_DSCCAPS *caps) { (void)self; memset(caps, 0, sizeof *caps); caps->lSize = (vb_i32)sizeof *caps; caps->lFormats = 0xFFF; caps->lChannels = 2; return DX_OK; }
DXM(DirectSoundCapture, CreateCaptureBuffer)(dxif *self, DX_DSCBUFFERDESC *bufferDesc, dxif **ret)
{
    (void)self;
    *ret = nullptr;
    if (!dx_format_ok(&bufferDesc->fxFormat) || bufferDesc->lBufferBytes < 4) return DXE_INVALIDARG;
    DxCBuf *b = new DxCBuf;
    b->fmt = bufferDesc->fxFormat;
    if (!b->fmt.nBlockAlign) b->fmt.nBlockAlign = (vb_i16)(b->fmt.nChannels * b->fmt.nBitsPerSample / 8);
    if (!b->fmt.lAvgBytesPerSec) b->fmt.lAvgBytesPerSec = b->fmt.lSamplesPerSec * b->fmt.nBlockAlign;
    b->data.assign((size_t)bufferDesc->lBufferBytes, (vb_u8)(b->fmt.nBitsPerSample == 8 ? 128 : 0));
    QByteArray in = qgetenv("LINBASIC_DX_SOUND_IN");
    if (in.startsWith("file:")) {
        QFile f(QString::fromLocal8Bit(in.mid(5)));
        DX_WAVEFORMATEX w;
        if (f.open(QIODevice::ReadOnly)) dx_wav_read(f.readAll(), &w, &b->src);
    }
    *ret = dx_new("DirectSoundCaptureBuffer", b);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
static DxCBuf *dx_cbuf(dxif *p) { DxCBuf *b = dx_impl<DxCBuf>(p); if (b) b->advance(); return b; }
DXM(DirectSoundCaptureBuffer, start)(dxif *self, vb_i32 flags)
{
    DxCBuf *b = dx_cbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    b->loop = (flags & 1) != 0;
    if (!b->run) {
        b->run = true; b->clk.start(); b->pos = 0;
        if (b->src.isEmpty() && !b->live) b->live = b->start_live();
    }
    return DX_OK;
}
DXM(DirectSoundCaptureBuffer, Stop)(dxif *self)
{
    DxCBuf *b = dx_cbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    b->stop_live(); b->live = false;
    b->run = false;
    return DX_OK;
}
DXM(DirectSoundCaptureBuffer, GetStatus)(dxif *self, vb_i32 *status) { DxCBuf *b = dx_cbuf(self); if (!b) return DDERR_INVALIDOBJECT; *status = b->run ? (1 | (b->loop ? 2 : 0)) : 0; return DX_OK; }
DXM(DirectSoundCaptureBuffer, GetCurrentPosition)(dxif *self, DX_DSCURSORS *cursors)
{
    DxCBuf *b = dx_cbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    QMutexLocker lk(&b->m);
    vb_i32 p = b->data.empty() ? 0 : (vb_i32)(b->pos % (vb_i64)b->data.size());
    cursors->lPlay = p; cursors->lWrite = p;
    return DX_OK;
}
DXM(DirectSoundCaptureBuffer, GetFormat)(dxif *self, DX_WAVEFORMATEX *waveformat) { DxCBuf *b = dx_cbuf(self); if (!b) return DDERR_INVALIDOBJECT; *waveformat = b->fmt; return DX_OK; }
DXM(DirectSoundCaptureBuffer, GetCaps)(dxif *self, DX_DSCBCAPS *caps)
{ DxCBuf *b = dx_cbuf(self); if (!b) return DDERR_INVALIDOBJECT; memset(caps, 0, sizeof *caps); caps->lSize = (vb_i32)sizeof *caps; caps->lBufferBytes = (vb_i32)b->data.size(); return DX_OK; }
DXM(DirectSoundCaptureBuffer, ReadBuffer)(dxif *self, vb_i32 start, vb_i32 size, void *buffer, vb_i32 flags)
{
    DxCBuf *b = dx_cbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    vb_i32 n = (vb_i32)b->data.size();
    if (flags & DSBLOCK_ENTIREBUFFER) { start = 0; size = n; }
    if (start < 0 || start >= n || size < 0 || size > n || !buffer) return DXE_INVALIDARG;
    vb_i32 first = std::min(size, n - start);
    memcpy(buffer, b->data.data() + start, (size_t)first);
    memcpy((vb_u8 *)buffer + first, b->data.data(), (size_t)(size - first));
    return DX_OK;
}
DXM(DirectSoundCaptureBuffer, SetNotificationPositions)(dxif *self, vb_i32 nElements, vbvar *psa)
{
    DxCBuf *b = dx_cbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    if (b->run) return DSERR_INVALIDCALL;
    std::vector<DxNotify> v;
    if (!dx_notes_of(psa, nElements, &v)) return DXE_INVALIDARG;
    b->notes = v;
    return DX_OK;
}
