/* dx8_fx.inc - the effects of DirectSound 8 (Phase 20.6; part of dx8.inc): SetFX on a buffer made with
 * DSBCAPS_CTRLFX (or on the buffer of an audiopath of DirectMusic), the nine standard effects of DirectX 8 as DSP of
 * our own on what the buffer plays (at the rate of the mixer), their objects (GetObjectinPath) and their parameters.
 * What dx8vb.dll does with them: VB6 oracles DEV-20 rd52, rd53 (the defaults, the ranges, the errors, the presets of
 * the I3DL2 reverb). The sound of an effect is ours: gargle (amplitude modulation), chorus and flanger (a modulated
 * delay), echo (two delay lines), distortion (a waveshaper between a low-pass and a peak), compressor (an envelope with
 * attack and release, a look-ahead), parametric EQ (a peaking biquad), Waves reverb and I3DL2 reverb (comb and
 * all-pass filters, the early reflections of I3DL2 a tap of their own). */

#include "dx8_dmo.inc"

#define DSBCAPS_CTRLFX 0x200
#define D8FX_BUFFERTOOSMALL ((DXHR)0x887800B4)
#define D8FX_OBJECTNOTFOUND ((DXHR)0x88781161)
#define D8FX_NOTIMPL ((DXHR)0x80004001)           /* (dx8vb: 445, rd52 DSFX_LOCHARDWARE) */
#define D8FX_NOINTERFACE ((DXHR)0x80004002)       /* (430: an IID of another effect) */
#define D8FX_FAIL ((DXHR)0x80004005)
#define D8FX_CLASSNOTREG ((DXHR)0x80040154)       /* (429: a GUID of no effect) */

enum { FXK_GARGLE, FXK_CHORUS, FXK_FLANGER, FXK_ECHO, FXK_DISTORTION, FXK_COMPRESSOR, FXK_PARAMEQ, FXK_WAVES, FXK_I3DL2, FXK_N };
/* the names dx8vb takes for the GUIDs and IIDs (the constants DSFX_STANDARD_*, IID_DirectSoundFX* are these names) */
static const struct { const char *name, *guid, *iid, *iface; } d8fx_kind[FXK_N] = {
    { "GUID_DSFX_STANDARD_GARGLE", "{DAFD8210-5711-4B91-9FE3-F75B7AE279BF}", "IID_DirectSoundFXGargle", "DirectSoundFXGargle8" },
    { "GUID_DSFX_STANDARD_CHORUS", "{EFE6629C-81F7-4281-BD91-C9D604A95AF6}", "IID_DirectSoundFXChorus", "DirectSoundFXChorus8" },
    { "GUID_DSFX_STANDARD_FLANGER", "{EFCA3D92-DFD8-4672-A603-7420894BAD98}", "IID_DirectSoundFXFlanger", "DirectSoundFXFlanger8" },
    { "GUID_DSFX_STANDARD_ECHO", "{EF3E932C-D40B-4F51-8CCF-3F98F1B29D5D}", "IID_DirectSoundFXEcho", "DirectSoundFXEcho8" },
    { "GUID_DSFX_STANDARD_DISTORTION", "{EF114C90-CD1D-484E-96E5-09CFAF912A21}", "IID_DirectSoundFXDistortion", "DirectSoundFXDistortion8" },
    { "GUID_DSFX_STANDARD_COMPRESSOR", "{EF011F79-4000-406D-87AF-BFFB3FC39D57}", "IID_DirectSoundFXCompressor", "DirectSoundFXCompressor8" },
    { "GUID_DSFX_STANDARD_PARAMEQ", "{120CED89-3BF4-4173-A132-3CB406CF3231}", "IID_DirectSoundFXParamEq", "DirectSoundFXParamEq8" },
    { "GUID_DSFX_WAVES_REVERB", "{87FC0268-9A55-4360-95AA-004A1D9DE26C}", "IID_DirectSoundFXWavesReverb", "DirectSoundFXWavesReverb8" },
    { "GUID_DSFX_STANDARD_I3DL2REVERB", "{EF985E71-D5C7-42D4-BA4D-2D073E2E96F4}", "IID_DirectSoundFXI3DL2REVERB", "DirectSoundFXI3DL2Reverb8" },
};
/* the presets of the I3DL2 reverb (DSFX_I3DL2_ENVIRONMENT_PRESET_*: 0 DEFAULT ... 29 PLATE), as dx8vb gives them
   back (rd53): Room, RoomHF, RoomRolloffFactor, DecayTime, DecayHFRatio, Reflections, ReflectionsDelay, Reverb,
   ReverbDelay, Diffusion, Density, HFReference */
static const float d8fx_i3dl2_presets[30][12] = {
    { -1000, -100, 0, 1.49f, .83f, -2602, .007f, 200, .011f, 100, 100, 5000 },
    { -1000, -100, 0, 1.49f, .83f, -2602, .007f, 200, .011f, 100, 100, 5000 },
    { -1000, -6000, 0, .17f, .1f, -1204, .001f, 207, .002f, 100, 100, 5000 },
    { -1000, -454, 0, .4f, .83f, -1646, .002f, 53, .003f, 100, 100, 5000 },
    { -1000, -1200, 0, 1.49f, .54f, -370, .007f, 1030, .011f, 100, 60, 5000 },
    { -1000, -6000, 0, .5f, .1f, -1376, .003f, -1104, .004f, 100, 100, 5000 },
    { -1000, -300, 0, 2.31f, .64f, -711, .012f, 83, .017f, 100, 100, 5000 },
    { -1000, -476, 0, 4.32f, .59f, -789, .02f, -289, .03f, 100, 100, 5000 },
    { -1000, -500, 0, 3.92f, .7f, -1230, .02f, -2, .029f, 100, 100, 5000 },
    { -1000, 0, 0, 2.91f, 1.3f, -602, .015f, -302, .022f, 100, 100, 5000 },
    { -1000, -698, 0, 7.24f, .33f, -1166, .02f, 16, .03f, 100, 100, 5000 },
    { -1000, -1000, 0, 10.05f, .23f, -602, .02f, 198, .03f, 100, 100, 5000 },
    { -1000, -4000, 0, .3f, .1f, -1831, .002f, -1630, .03f, 100, 100, 5000 },
    { -1000, -300, 0, 1.49f, .59f, -1219, .007f, 441, .011f, 100, 100, 5000 },
    { -1000, -237, 0, 2.7f, .79f, -1214, .013f, 395, .02f, 100, 100, 5000 },
    { -1000, -270, 0, 1.49f, .86f, -1204, .007f, -4, .011f, 100, 100, 5000 },
    { -1000, -3300, 0, 1.49f, .54f, -2560, .162f, -613, .088f, 79, 100, 5000 },
    { -1000, -800, 0, 1.49f, .67f, -2273, .007f, -2217, .011f, 50, 100, 5000 },
    { -1000, -2500, 0, 1.49f, .21f, -2780, .3f, -2014, .1f, 27, 100, 5000 },
    { -1000, -1000, 0, 1.49f, .83f, -10000, .061f, 500, .025f, 100, 100, 5000 },
    { -1000, -2000, 0, 1.49f, .5f, -2466, .179f, -2514, .1f, 21, 100, 5000 },
    { -1000, 0, 0, 1.65f, 1.5f, -1363, .008f, -1153, .012f, 100, 100, 5000 },
    { -1000, -1000, 0, 2.81f, .14f, 429, .014f, 648, .021f, 80, 60, 5000 },
    { -1000, -4000, 0, 1.49f, .1f, -449, .007f, 1700, .011f, 100, 100, 5000 },
    { -1000, -600, 0, 1.1f, .83f, -400, .005f, 500, .01f, 100, 100, 5000 },
    { -1000, -600, 0, 1.3f, .83f, -1000, .01f, -200, .02f, 100, 100, 5000 },
    { -1000, -600, 0, 1.5f, .83f, -1600, .02f, -1000, .04f, 100, 100, 5000 },
    { -1000, -600, 0, 1.8f, .7f, -1300, .015f, -800, .03f, 100, 100, 5000 },
    { -1000, -600, 0, 1.8f, .7f, -2000, .03f, -1400, .06f, 100, 100, 5000 },
    { -1000, -200, 0, 1.3f, .9f, 0, .002f, 0, .01f, 100, 75, 5000 },
};

/* ---------------------------------------------------------------- the DSP */
struct D8Line {                                  /* a delay line: d samples back, fractional */
    std::vector<float> b; int w = 0;
    void init(int n) { b.assign((size_t)std::max(n, 4), 0.0f); w = 0; }
    void push(float x) { b[(size_t)w] = x; if (++w >= (int)b.size()) w = 0; }
    float tap(float d) const
    {
        int n = (int)b.size();
        if (d < 0) d = 0;
        if (d > n - 2) d = (float)(n - 2);
        float p = (float)w - 1 - d;
        while (p < 0) p += (float)n;
        int i = (int)p; float fr = p - (float)i;
        int j = i + 1 >= n ? 0 : i + 1;
        return b[(size_t)i] * (1 - fr) + b[(size_t)j] * fr;
    }
};
struct D8Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] = {};
    void peak(float fc, float octaves, float gaindb, float R)
    {
        fc = std::min(fc, R * 0.45f);
        double A = std::pow(10.0, gaindb / 40.0), w0 = 2 * M_PI * fc / R, s = std::sin(w0), c = std::cos(w0);
        double alpha = s * std::sinh(std::log(2.0) / 2 * octaves * w0 / s);
        double a0 = 1 + alpha / A;
        b0 = (float)((1 + alpha * A) / a0); b1 = (float)(-2 * c / a0); b2 = (float)((1 - alpha * A) / a0);
        a1 = (float)(-2 * c / a0); a2 = (float)((1 - alpha / A) / a0);
    }
    float run(int ch, float x)
    {
        float y = b0 * x + z[ch][0];
        z[ch][0] = b1 * x - a1 * y + z[ch][1];
        z[ch][1] = b2 * x - a2 * y;
        return y;
    }
};
/* a reverb of comb and all-pass filters (the tunings of Freeverb, by Jezar at Dreampoint: public domain) */
struct D8Reverb {
    static constexpr int NC = 8, NA = 4;
    struct Comb { D8Line l; int len = 0; float g = 0, damp = 0, st = 0; };
    struct AP { D8Line l; int len = 0; };
    Comb c[2][NC]; AP a[2][NA];
    float R = 0, scale = 0;
    void init(float rate, float size)          /* size: the lengths of the filters, 1 the tunings */
    {
        static const int cl[NC] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 }, al[NA] = { 556, 441, 341, 225 };
        if (rate == R && size == scale) return;
        R = rate; scale = size;
        for (int ch = 0; ch < 2; ch++) {
            for (int k = 0; k < NC; k++) { c[ch][k].len = std::max(8, (int)((cl[k] + 23 * ch) * size * rate / 44100)); c[ch][k].l.init(c[ch][k].len + 2); c[ch][k].st = 0; }
            for (int k = 0; k < NA; k++) { a[ch][k].len = std::max(4, (int)((al[k] + 23 * ch) * rate / 44100)); a[ch][k].l.init(a[ch][k].len + 2); }
        }
    }
    void decay(float rt60, float hfratio)      /* the time to fall 60 dB (s), the high frequencies' share of it */
    {
        rt60 = std::max(rt60, 0.001f);
        float damp = std::min(0.95f, std::max(0.0f, (1 - std::min(hfratio, 1.0f)) * 0.8f));
        for (int ch = 0; ch < 2; ch++)
            for (int k = 0; k < NC; k++) {
                c[ch][k].g = (float)std::pow(10.0, -3.0 * c[ch][k].len / (rt60 * R));
                c[ch][k].damp = damp;
            }
    }
    void run(float in, float diff, float *ol, float *orr)
    {
        float o[2];
        for (int ch = 0; ch < 2; ch++) {
            float s = 0;
            for (int k = 0; k < NC; k++) {
                Comb &C = c[ch][k];
                float y = C.l.tap((float)C.len - 1);
                C.st = y * (1 - C.damp) + C.st * C.damp;
                C.l.push(in + C.st * C.g);
                s += y;
            }
            for (int k = 0; k < NA; k++) {
                AP &A = a[ch][k];
                float b = A.l.tap((float)A.len - 1);
                A.l.push(s + b * diff);
                s = b - s * diff;
            }
            o[ch] = s;
        }
        *ol = o[0]; *orr = o[1];
    }
};

struct D8Fx {
    int kind = 0; float brate = 22050;            /* the rate of the buffer (the defaults that depend on it) */
    DX8_DSFXGARGLE ga{}; DX8_DSFXCHORUS ch{}; DX8_DSFXFLANGER fl{}; DX8_DSFXECHO ec{}; DX8_DSFXDISTORTION di{};
    DX8_DSFXCOMPRESSOR co{}; DX8_DSFXPARAMEQ pe{}; DX8_DSFXWAVESREVERB wr{}; DX8_DSFXI3DL2REVERB i3{};
    vb_i32 preset = -1, quality = 2;             /* (-1: parameters of the program, GetPreset fails) */
    bool qset = false;                           /* (SetQuality called: before it dsdmo runs with its own, 0) */
    /* the state of the sound */
    float R = 0; bool dirty = true;
    std::shared_ptr<DmoFx> dmo; bool pdirty = true;   /* (the DMO of dsdmo written again: dx8_dmo.inc) */
    double phase = 0; float env = 0, lp[2] = {};
    D8Line line[2], pre[2];
    D8Biquad bq;
    D8Reverb rv;
};
static void d8fx_defaults(D8Fx *f)
{
    float top = std::min(8000.0f, f->brate / 3);
    f->ga = { 20, 0 };
    f->ch = { 50, 10, 25, 1.1f, 1, 16, 3 };
    f->fl = { 50, 100, -50, .25f, 1, 2, 2 };
    f->ec = { 50, 50, 500, 500, 0 };
    f->di = { -18, 15, 2400, 2400, top };
    f->co = { 0, 10, 200, -20, 3, 4 };
    f->pe = { top, 12, 0 };
    f->wr = { 0, 0, 1000, .001f };
    const float *p = d8fx_i3dl2_presets[0];
    f->i3 = { (vb_i32)p[0], (vb_i32)p[1], p[2], p[3], p[4], (vb_i32)p[5], p[6], (vb_i32)p[7], p[8], p[9], p[10], p[11] };
}
static void d8fx_prepare(D8Fx *f, float R)
{
    if (!f->dirty && f->R == R) return;
    bool fresh = f->R != R;
    f->R = R; f->dirty = false;
    auto ms = [&](float m) { return (int)(m * R / 1000) + 8; };
    switch (f->kind) {
    case FXK_CHORUS: case FXK_FLANGER: if (fresh) for (auto &l : f->line) l.init(ms(45)); break;
    case FXK_ECHO: if (fresh) for (auto &l : f->line) l.init(ms(2001)); break;
    case FXK_DISTORTION: {                       /* (the bandwidth in Hz as octaves around the center) */
        float c = f->di.fPostEQCenterFrequency, w = f->di.fPostEQBandwidth;
        float oct = std::max(0.1f, std::log2((c + w / 2) / std::max(1.0f, c - w / 2)));
        f->bq.peak(c, std::min(oct, 4.0f), 6, R);
        break;
    }
    case FXK_COMPRESSOR: if (fresh) for (auto &l : f->pre) l.init(ms(5)); break;
    case FXK_PARAMEQ: f->bq.peak(f->pe.fCenter, f->pe.fBandwidth / 12, f->pe.fGain, R); break;
    case FXK_WAVES: f->rv.init(R, 1); f->rv.decay(f->wr.fReverbTime / 1000, f->wr.fHighFreqRTRatio); break;
    case FXK_I3DL2:
        if (fresh) for (auto &l : f->pre) l.init(ms(410));
        f->rv.init(R, 0.6f + f->i3.fDensity / 250); f->rv.decay(f->i3.fDecayTime, f->i3.fDecayHFRatio);
        break;
    }
}
static float d8fx_lfo(double ph, bool sine)
{
    ph -= std::floor(ph);
    return sine ? (float)std::sin(2 * M_PI * ph) : (float)(1 - 4 * std::fabs(ph - 0.5));   /* (a triangle from -1 to 1) */
}
/* n stereo frames in place */
static void d8fx_run(D8Fx *f, float *x, int n, float R)
{
    d8fx_prepare(f, R);
    switch (f->kind) {
    case FXK_GARGLE: {
        double inc = f->ga.lRateHz / (double)R;
        for (int i = 0; i < n; i++) {
            double p = f->phase;
            float m = f->ga.lWaveShape ? (p < 0.5 ? 1.0f : 0.0f) : (float)(p < 0.5 ? 2 * p : 2 - 2 * p);
            x[2 * i] *= m; x[2 * i + 1] *= m;
            f->phase += inc; if (f->phase >= 1) f->phase -= 1;
        }
        break;
    }
    case FXK_CHORUS: case FXK_FLANGER: {
        DX8_DSFXCHORUS p;                        /* (the flanger: the same fields) */
        static_assert(sizeof(DX8_DSFXCHORUS) == sizeof(DX8_DSFXFLANGER), "chorus, flanger");
        if (f->kind == FXK_CHORUS) p = f->ch; else memcpy(&p, &f->fl, sizeof p);
        float w = p.fWetDryMix / 100, depth = p.fDepth / 100, fb = p.fFeedback / 100, base = p.fDelay * R / 1000;
        double inc = p.fFrequency / (double)R, off = (p.lPhase - 2) / 4.0;   /* (the right channel: -180 ... 180 degrees) */
        for (int i = 0; i < n; i++) {
            for (int c = 0; c < 2; c++) {
                float d = 1 + base * (1 + 0.999f * depth * d8fx_lfo(f->phase + (c ? off : 0), p.lWaveform != 0));
                float in = x[2 * i + c], del = f->line[c].tap(d - 1);
                f->line[c].push(in + fb * del);
                x[2 * i + c] = in * (1 - w) + del * w;
            }
            f->phase += inc; if (f->phase >= 1) f->phase -= 1;
        }
        break;
    }
    case FXK_ECHO: {
        float w = f->ec.fWetDryMix / 100, fb = f->ec.fFeedback / 100;
        float d[2] = { f->ec.fLeftDelay * R / 1000, f->ec.fRightDelay * R / 1000 };
        for (int i = 0; i < n; i++) {
            float in[2] = { x[2 * i], x[2 * i + 1] }, del[2];
            for (int c = 0; c < 2; c++) del[c] = f->line[c].tap(d[c] - 1);
            for (int c = 0; c < 2; c++) {
                int s = f->ec.lPanDelay ? 1 - c : c;     /* (the pan delay: each echo to the other side) */
                f->line[c].push(in[s] + fb * del[s]);
                x[2 * i + c] = in[c] * (1 - w) + del[c] * w;
            }
        }
        break;
    }
    case FXK_DISTORTION: {
        float g = (float)std::pow(10.0, f->di.fGain / 20), k = 1 + f->di.fEdge * 0.5f;
        float a = (float)std::exp(-2 * M_PI * f->di.fPreLowpassCutoff / R), norm = (float)std::tanh(k);
        for (int i = 0; i < n; i++)
            for (int c = 0; c < 2; c++) {
                f->lp[c] = (1 - a) * x[2 * i + c] + a * f->lp[c];
                float s = (float)std::tanh(k * f->lp[c]) / norm;
                x[2 * i + c] = g * f->bq.run(c, s);
            }
        break;
    }
    case FXK_COMPRESSOR: {
        float at = (float)std::exp(-1.0 / std::max(1.0, f->co.fAttack * R / 1000.0)), re = (float)std::exp(-1.0 / std::max(1.0, f->co.fRelease * R / 1000.0));
        float pd = f->co.fPredelay * R / 1000;
        for (int i = 0; i < n; i++) {
            float lvl = std::max(std::fabs(x[2 * i]), std::fabs(x[2 * i + 1]));
            f->env = lvl > f->env ? at * f->env + (1 - at) * lvl : re * f->env + (1 - re) * lvl;
            float db = 20 * std::log10(f->env + 1e-9f), over = db - f->co.fThreshold;
            float gr = over > 0 ? over * (1 / f->co.fRatio - 1) : 0;
            float g = (float)std::pow(10.0, (gr + f->co.fGain) / 20);
            for (int c = 0; c < 2; c++) {
                float d = f->pre[c].tap(pd - 1);
                f->pre[c].push(x[2 * i + c]);
                x[2 * i + c] = (pd >= 1 ? d : x[2 * i + c]) * g;
            }
        }
        break;
    }
    case FXK_PARAMEQ:
        for (int i = 0; i < n; i++) for (int c = 0; c < 2; c++) x[2 * i + c] = f->bq.run(c, x[2 * i + c]);
        break;
    case FXK_WAVES: {
        float gin = (float)std::pow(10.0, f->wr.fInGain / 20), gmix = (float)std::pow(10.0, f->wr.fReverbMix / 20);
        for (int i = 0; i < n; i++) {
            float l = x[2 * i] * gin, r = x[2 * i + 1] * gin, wl, wr;
            f->rv.run((l + r) * 0.03f, 0.5f, &wl, &wr);
            x[2 * i] = l + gmix * wl; x[2 * i + 1] = r + gmix * wr;
        }
        break;
    }
    case FXK_I3DL2: {
        auto mb = [](float m) { return (float)std::pow(10.0, m / 2000.0); };   /* (millibels) */
        const DX8_DSFXI3DL2REVERB &p = f->i3;
        float room = mb((float)p.lRoom), refl = mb((float)p.lReflections), late = mb((float)p.lReverb), hf = mb((float)p.lRoomHF);
        float rd = p.fReflectionsDelay * R, vd = (p.fReflectionsDelay + p.fReverbDelay) * R;
        float a = (float)std::exp(-2 * M_PI * p.fHFReference / R), diff = 0.2f + 0.5f * p.fDiffusion / 100;
        for (int i = 0; i < n; i++) {
            float in = (x[2 * i] + x[2 * i + 1]) * 0.5f;
            float er = f->pre[0].tap(rd - 1), lt = f->pre[0].tap(vd - 1);
            f->pre[0].push(in);
            float wl, wr;
            f->rv.run(lt * 0.03f, diff, &wl, &wr);
            for (int c = 0; c < 2; c++) {
                float wet = room * (refl * er + late * (c ? wr : wl));
                f->lp[c] = (1 - a) * wet + a * f->lp[c];          /* RoomHF: the high frequencies of the room */
                x[2 * i + c] += f->lp[c] + hf * (wet - f->lp[c]);
            }
        }
        break;
    }
    }
}
/* the effects of a buffer on what it plays (dx_mix: n stereo frames, under the lock of the mixer) */
static void d8fx_chain(DxSBuf *b, float *x, int n)
{
    for (auto &f : b->fx) if (f) d8fx_run(f.get(), x, n, (float)DX_OUT_RATE);
}
/* the effects of the buffer of a path of DirectMusic (dm_music_mix): n 0 asks whether it has any */
static bool d8fx_path(void *path, float *x, int n)
{
    DmPath *p = (DmPath *)path;
    if (!p) {
        for (DmPerf *P : dm_perfs) {
            auto it = dm_defpaths.find(P);
            if (it != dm_defpaths.end()) { p = dm_path(it->second); break; }
        }
    }
    DxSBuf *b = p && p->buf ? dx_impl<DxSBuf>(p->buf) : nullptr;
    if (!b || b->fx.empty()) return false;
    if (n > 0) d8fx_chain(b, x, n);
    return true;
}

/* ---------------------------------------------------------------- the objects of the effects */
struct D8FxObj : DxImpl { std::shared_ptr<D8Fx> fx; };
static D8Fx *d8fx_of(dxif *self, int kind)
{
    D8FxObj *o = dx_impl<D8FxObj>(self);
    return o && o->fx && o->fx->kind == kind ? o->fx.get() : nullptr;
}
static int d8fx_kind_of(const QString &g, bool braces)
{
    for (int k = 0; k < FXK_N; k++) {
        if (!g.compare(QLatin1String(d8fx_kind[k].name), Qt::CaseInsensitive)) return k;
        if (braces && !g.compare(QLatin1String(d8fx_kind[k].guid), Qt::CaseInsensitive)) return k;
    }
    return -1;
}
/* SetAllParameters: the fields in order, each checked; the first out of its range stops it there (the fields before
   it are set: the DMOs set them one by one, rd53 a gargle of rate 1 and shape 2) */
#define FXF(field, lo, hi) do { if (!(p->field >= (lo) && p->field <= (hi))) { f->dirty = f->pdirty = true; return DXE_INVALIDARG; } dst.field = p->field; } while (0)

DXM8(DirectSoundSecondaryBuffer8, SetFX)(dxif *self, vb_i32 n, vbvar *bufs, vbvar *res)
{
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    bool path = !(b->flags & DSBCAPS_CTRLFX) && b->size() <= 4;   /* (the buffer of an audiopath: dm_path_new) */
    if (!(b->flags & DSBCAPS_CTRLFX) && !path) return DSERR_CONTROLUNAVAIL;
    if (b->play) return DSERR_INVALIDCALL;
    if (n < 0) return DXE_INVALIDARG;
    if (n == 0) { QMutexLocker lk(&dx_mixer.m); b->fx.clear(); return DX_OK; }
    vbarr *da = bufs && (bufs->vt & VT_ARRAY) ? bufs->u.a : nullptr, *ra = res && (res->vt & VT_ARRAY) ? res->u.a : nullptr;
    if (!da || !da->data || da->n < n || !ra || !ra->data || ra->n < n || ra->esz != 4) return D8FX_FAIL;
    const vb_udt *u = vb_rec_find("DxVBLibA.DSEFFECTDESC");
    vb_i32 oflags = 0, oguid = 4;
    for (vb_i32 i = 0; u && u->fnames && i < u->nfields; i++) {
        if (!qstricmp(u->fnames[i], "lFlags")) oflags = u->fields[i].offset;
        if (!qstricmp(u->fnames[i], "guidDSFXClass")) oguid = u->fields[i].offset;
    }
    std::vector<std::shared_ptr<D8Fx>> chain;
    for (vb_i32 i = 0; i < n; i++) {
        const char *e = da->data + (size_t)i * da->esz;
        vb_i32 fl; memcpy(&fl, e + oflags, 4);
        const vbs *g = (const vbs *)(e + oguid);
        int k = d8fx_kind_of(g && g->p ? QString::fromUtf16((const char16_t *)g->p, g->len) : QString(), true);
        if (k < 0) return D8FX_CLASSNOTREG;
        if (fl & 1) return D8FX_NOTIMPL;         /* DSFX_LOCHARDWARE: no effects in hardware */
        auto f = std::make_shared<D8Fx>();
        f->kind = k; f->brate = (float)b->rate;
        d8fx_defaults(f.get());
        chain.push_back(f);
    }
    {
        QMutexLocker lk(&dx_mixer.m);
        b->fx = chain;
        b->fxdata.clear(); b->fxbase = b->fxnext = -1;
    }
    for (vb_i32 i = 0; i < n; i++) ((vb_i32 *)ra->data)[i] = 2;   /* DSFXR_LOCSOFTWARE */
    return DX_OK;
}
DXM8(DirectSoundSecondaryBuffer8, AcquireResources)(dxif *self, vb_i32 flags, vbvar *res)
{
    (void)flags;
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    vbarr *ra = res && (res->vt & VT_ARRAY) ? res->u.a : nullptr;
    if (b->fx.empty()) return DX_OK;
    if (!ra || !ra->data || ra->n < (vb_i32)b->fx.size() || ra->esz != 4) return D8FX_FAIL;
    for (size_t i = 0; i < b->fx.size(); i++) ((vb_i32 *)ra->data)[i] = 2;
    return DX_OK;
}
DXM8(DirectSoundSecondaryBuffer8, GetObjectinPath)(dxif *self, vb_wchar *guid, vb_i32 index, vb_wchar *iid, dxif **ret)
{
    *ret = nullptr;
    DxSBuf *b = dx_sbuf(self);
    if (!b) return DDERR_INVALIDOBJECT;
    int k = d8fx_kind_of(dx_str(guid), false);   /* (dx8vb: the names only, not "{...}" nor GUID_ALL, rd52) */
    if (k < 0) return DXE_INVALIDARG;
    std::shared_ptr<D8Fx> f;
    vb_i32 seen = 0;
    for (auto &e : b->fx) if (e->kind == k && seen++ == index) { f = e; break; }
    if (!f || index < 0) return D8FX_OBJECTNOTFOUND;
    if (dx_str(iid).compare(QLatin1String(d8fx_kind[k].iid), Qt::CaseInsensitive)) return D8FX_NOINTERFACE;
    D8FxObj *o = new D8FxObj;
    o->fx = f;
    *ret = dx8_new(d8fx_kind[k].iface, o);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
/* GetAllParameters, SetAllParameters of each effect */
#define D8FX_GET(K, member)                                                                             \
    D8Fx *f = d8fx_of(self, K);                                                                         \
    if (!f) return DDERR_INVALIDOBJECT;                                                                 \
    QMutexLocker lk(&dx_mixer.m);                                                                       \
    *r = f->member;                                                                                     \
    return DX_OK;
#define D8FX_SET(K, member)                                                                             \
    D8Fx *f = d8fx_of(self, K);                                                                         \
    if (!f || !p) return DDERR_INVALIDOBJECT;                                                           \
    QMutexLocker lk(&dx_mixer.m);                                                                       \
    auto &dst = f->member;
DXM8(DirectSoundFXGargle8, GetAllParameters)(dxif *self, DX8_DSFXGARGLE *r) { D8FX_GET(FXK_GARGLE, ga) }
DXM8(DirectSoundFXGargle8, SetAllParameters)(dxif *self, DX8_DSFXGARGLE *p)
{
    D8FX_SET(FXK_GARGLE, ga)
    FXF(lRateHz, 1, 1000);
    FXF(lWaveShape, 0, 1);
    f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXChorus8, GetAllParameters)(dxif *self, DX8_DSFXCHORUS *r) { D8FX_GET(FXK_CHORUS, ch) }
DXM8(DirectSoundFXChorus8, SetAllParameters)(dxif *self, DX8_DSFXCHORUS *p)
{
    D8FX_SET(FXK_CHORUS, ch)
    FXF(fWetDryMix, 0, 100);
    FXF(fDepth, 0, 100);
    FXF(fFeedback, -99, 99);
    FXF(fFrequency, 0, 10);
    FXF(lWaveform, 0, 1);
    FXF(fDelay, 0, 20);
    FXF(lPhase, 0, 4);
    f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXFlanger8, GetAllParameters)(dxif *self, DX8_DSFXFLANGER *r) { D8FX_GET(FXK_FLANGER, fl) }
DXM8(DirectSoundFXFlanger8, SetAllParameters)(dxif *self, DX8_DSFXFLANGER *p)
{
    D8FX_SET(FXK_FLANGER, fl)
    FXF(fWetDryMix, 0, 100);
    FXF(fDepth, 0, 100);
    FXF(fFeedback, -99, 99);
    FXF(fFrequency, 0, 10);
    FXF(lWaveform, 0, 1);
    FXF(fDelay, 0, 4);
    FXF(lPhase, 0, 4);
    f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXEcho8, GetAllParameters)(dxif *self, DX8_DSFXECHO *r) { D8FX_GET(FXK_ECHO, ec) }
DXM8(DirectSoundFXEcho8, SetAllParameters)(dxif *self, DX8_DSFXECHO *p)
{
    D8FX_SET(FXK_ECHO, ec)
    FXF(fWetDryMix, 0, 100);
    FXF(fFeedback, 0, 100);
    FXF(fLeftDelay, 1, 2000);
    FXF(fRightDelay, 1, 2000);
    FXF(lPanDelay, 0, 1);
    f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXDistortion8, GetAllParameters)(dxif *self, DX8_DSFXDISTORTION *r) { D8FX_GET(FXK_DISTORTION, di) }
DXM8(DirectSoundFXDistortion8, SetAllParameters)(dxif *self, DX8_DSFXDISTORTION *p)
{
    D8FX_SET(FXK_DISTORTION, di)
    FXF(fGain, -60, 0);
    FXF(fEdge, 0, 100);
    FXF(fPostEQCenterFrequency, 100, 8000);
    FXF(fPostEQBandwidth, 100, 8000);
    FXF(fPreLowpassCutoff, 100, 8000);
    f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXCompressor8, GetAllParameters)(dxif *self, DX8_DSFXCOMPRESSOR *r) { D8FX_GET(FXK_COMPRESSOR, co) }
DXM8(DirectSoundFXCompressor8, SetAllParameters)(dxif *self, DX8_DSFXCOMPRESSOR *p)
{
    D8FX_SET(FXK_COMPRESSOR, co)
    FXF(fGain, -60, 60);
    FXF(fAttack, 0.01f, 500);
    FXF(fRelease, 50, 3000);
    FXF(fThreshold, -60, 0);
    FXF(fRatio, 1, 100);
    FXF(fPredelay, 0, 4);
    f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXParamEq8, GetAllParameters)(dxif *self, DX8_DSFXPARAMEQ *r) { D8FX_GET(FXK_PARAMEQ, pe) }
DXM8(DirectSoundFXParamEq8, SetAllParameters)(dxif *self, DX8_DSFXPARAMEQ *p)
{
    D8FX_SET(FXK_PARAMEQ, pe)
    FXF(fCenter, 80, 16000);
    FXF(fBandwidth, 1, 36);
    FXF(fGain, -15, 15);
    f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXWavesReverb8, GetAllParameters)(dxif *self, DX8_DSFXWAVESREVERB *r) { D8FX_GET(FXK_WAVES, wr) }
DXM8(DirectSoundFXWavesReverb8, SetAllParameters)(dxif *self, DX8_DSFXWAVESREVERB *p)
{
    D8FX_SET(FXK_WAVES, wr)
    FXF(fInGain, -96, 0);
    FXF(fReverbMix, -96, 0);
    FXF(fReverbTime, 0.001f, 3000);
    FXF(fHighFreqRTRatio, 0.001f, 0.999f);
    f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXI3DL2Reverb8, GetAllParameters)(dxif *self, DX8_DSFXI3DL2REVERB *r) { D8FX_GET(FXK_I3DL2, i3) }
DXM8(DirectSoundFXI3DL2Reverb8, SetAllParameters)(dxif *self, DX8_DSFXI3DL2REVERB *p)
{
    D8FX_SET(FXK_I3DL2, i3)
    f->preset = -1;
    FXF(lRoom, -10000, 0);
    FXF(lRoomHF, -10000, 0);
    FXF(fRoomRolloffFactor, 0, 10);
    FXF(fDecayTime, 0.1f, 20);
    FXF(fDecayHFRatio, 0.1f, 2);
    FXF(lReflections, -10000, 1000);
    FXF(fReflectionsDelay, 0, 0.3f);
    FXF(lReverb, -10000, 2000);
    FXF(fReverbDelay, 0, 0.1f);
    FXF(fDiffusion, 0, 100);
    FXF(fDensity, 0, 100);
    FXF(fHFReference, 20, 20000);
    f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXI3DL2Reverb8, SetPreset)(dxif *self, vb_i32 n)
{
    D8Fx *f = d8fx_of(self, FXK_I3DL2);
    if (!f) return DDERR_INVALIDOBJECT;
    if (n < 0 || n > 29) return DXE_INVALIDARG;
    QMutexLocker lk(&dx_mixer.m);
    const float *p = d8fx_i3dl2_presets[n];
    f->i3 = { (vb_i32)p[0], (vb_i32)p[1], p[2], p[3], p[4], (vb_i32)p[5], p[6], (vb_i32)p[7], p[8], p[9], p[10], p[11] };
    f->preset = n; f->dirty = f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXI3DL2Reverb8, GetPreset)(dxif *self, vb_i32 *r)
{
    D8Fx *f = d8fx_of(self, FXK_I3DL2);
    if (!f) return DDERR_INVALIDOBJECT;
    if (f->preset < 0) return DXE_INVALIDARG;    /* (parameters of the program, or none set yet: rd53) */
    *r = f->preset;
    return DX_OK;
}
DXM8(DirectSoundFXI3DL2Reverb8, SetQuality)(dxif *self, vb_i32 q)
{
    D8Fx *f = d8fx_of(self, FXK_I3DL2);
    if (!f) return DDERR_INVALIDOBJECT;
    if (q < 0 || q > 3) return DXE_INVALIDARG;
    QMutexLocker lk(&dx_mixer.m);
    f->quality = q; f->qset = true; f->pdirty = true;
    return DX_OK;
}
DXM8(DirectSoundFXI3DL2Reverb8, GetQuality)(dxif *self, vb_i32 *r)
{
    D8Fx *f = d8fx_of(self, FXK_I3DL2);
    if (!f) return DDERR_INVALIDOBJECT;
    *r = f->quality;
    return DX_OK;
}
#undef D8FX_GET
#undef D8FX_SET
#undef FXF

/* the effects as dsdmo.dll: on the buffer's own samples (8/16-bit), the parameters of the program copied to the DMO
   (setup; a new DMO: reset, its Discontinuity). The I3DL2 reverb is made (its lines) with the quality dsdmo has before
   a SetQuality (the member is not set: 0, as a new block of memory), as SetFX makes it before the program can call
   SetQuality; a SetQuality after it changes the coefficients only, as in Windows */
static DmoFx *d8fx_dmo_of(D8Fx *f, const DxSBuf *b)
{
    if (b->bits != 8 && b->bits != 16) return nullptr;
    bool fresh = false;
    if (!f->dmo) {
        DmoFx *d = nullptr;
        switch (f->kind) {
        case FXK_GARGLE: d = new DmoGargle(); break;
        case FXK_CHORUS: d = new DmoChorus(); break;
        case FXK_FLANGER: d = new DmoFlanger(); break;
        case FXK_ECHO: d = new DmoEcho(); break;
        case FXK_DISTORTION: d = new DmoDistortion(); break;
        case FXK_COMPRESSOR: d = new DmoCompressor(); break;
        case FXK_PARAMEQ: d = new DmoParamEq(); break;
        case FXK_WAVES: d = new DmoWaves(); break;
        case FXK_I3DL2: d = new DmoI3DL2(); break;
        }
        if (!d) return nullptr;
        d->rate = (unsigned)b->rate; d->ch = b->ch > 1 ? 2 : 1; d->bits = b->bits;
        d->setup(); d->reset();                   /* (its defaults, the format, a Discontinuity) */
        f->dmo.reset(d); fresh = true;
    }
    if (f->pdirty || fresh) {
        f->pdirty = false;
        DmoFx *d = f->dmo.get();
        switch (f->kind) {
        case FXK_GARGLE: { auto *q = (DmoGargle *)d; q->ratehz = (float)f->ga.lRateHz; q->waveshape = (float)f->ga.lWaveShape; break; }
        case FXK_CHORUS: { auto *q = (DmoChorus *)d; q->wetdry = f->ch.fWetDryMix; q->depth = f->ch.fDepth; q->feedback = f->ch.fFeedback;
            q->frequency = f->ch.fFrequency; q->waveform = f->ch.lWaveform; q->delay = f->ch.fDelay; q->phase = f->ch.lPhase; break; }
        case FXK_FLANGER: { auto *q = (DmoFlanger *)d; q->wetdry = f->fl.fWetDryMix; q->depth = f->fl.fDepth; q->feedback = f->fl.fFeedback;
            q->frequency = f->fl.fFrequency; q->waveform = f->fl.lWaveform; q->delay = f->fl.fDelay; q->phase = f->fl.lPhase; break; }
        case FXK_ECHO: { auto *q = (DmoEcho *)d; q->wetdry = f->ec.fWetDryMix; q->feedback = f->ec.fFeedback; q->left = f->ec.fLeftDelay;
            q->right = f->ec.fRightDelay; q->pan = f->ec.lPanDelay; break; }
        case FXK_DISTORTION: { auto *q = (DmoDistortion *)d; q->gain = f->di.fGain; q->edge = f->di.fEdge; q->center = f->di.fPostEQCenterFrequency;
            q->bandwidth = f->di.fPostEQBandwidth; q->lowpass = f->di.fPreLowpassCutoff; break; }
        case FXK_COMPRESSOR: { auto *q = (DmoCompressor *)d; q->gain = f->co.fGain; q->attack = f->co.fAttack; q->release = f->co.fRelease;
            q->threshold = f->co.fThreshold; q->ratio = f->co.fRatio; q->predelay = f->co.fPredelay; break; }
        case FXK_PARAMEQ: { auto *q = (DmoParamEq *)d; q->center = f->pe.fCenter; q->bandwidth = f->pe.fBandwidth; q->gain = f->pe.fGain; break; }
        case FXK_WAVES: { auto *q = (DmoWaves *)d; q->ingain = f->wr.fInGain; q->mix = f->wr.fReverbMix; q->time = f->wr.fReverbTime;
            q->hfratio = f->wr.fHighFreqRTRatio; break; }
        case FXK_I3DL2: { auto *q = (DmoI3DL2 *)d; const DX8_DSFXI3DL2REVERB &p = f->i3;
            q->room = (float)p.lRoom; q->roomhf = (float)p.lRoomHF; q->rolloff = p.fRoomRolloffFactor; q->decay = p.fDecayTime;
            q->hfratio = p.fDecayHFRatio; q->reflections = (float)p.lReflections; q->refldelay = p.fReflectionsDelay;
            q->reverb = (float)p.lReverb; q->revdelay = p.fReverbDelay; q->diffusion = p.fDiffusion; q->density = p.fDensity;
            q->hfref = p.fHFReference; q->quality = f->qset ? f->quality : 0; break; }
        }
        d->setup();
    }
    return f->dmo.get();
}
/* n frames of the buffer from the frame "from" through its effects into fxdata (n 0: does the buffer have them) */
static bool d8fx_native(DxSBuf *b, vb_i64 from, int n)
{
    for (auto &f : b->fx) if (f && b->bits != 8 && b->bits != 16) return false;
    if (n <= 0) return true;
    size_t off = (size_t)from * (size_t)b->align, len = (size_t)n * (size_t)b->align;
    memcpy(b->fxdata.data() + off, b->data->data() + off, len);
    for (auto &f : b->fx)
        if (DmoFx *d = f ? d8fx_dmo_of(f.get(), b) : nullptr) d->process(b->fxdata.data() + off, n);
    return true;
}
/* the hooks of the mixer (dx_sound.inc) and of the music (dx_music.inc) */
static struct D8FxHooks { D8FxHooks() { dx_fx_chain = d8fx_chain; dm_path_fx = d8fx_path; dx_fx_native = d8fx_native; } } d8fx_hooks;
