/* dx8_dmo.inc - the effects of DirectSound 8 (the DMOs of dsdmo.dll) written again for LinBASIC Studio, sample for
 * sample as Windows makes them (Phase 20.10): each works on the buffer's own format (8 or 16 bits, or 32-bit float;
 * mono or stereo) in place, with the same arithmetic (single-precision values where dsdmo keeps them, the x87's
 * double precision between them, truncation to integers, the clamps). Checked against the DMOs of Windows 7 on a
 * signal of ours (tests/dx/fxdmo). Standalone C++: no Qt, so the test builds it alone.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef LB_DX8_DMO_INC
#define LB_DX8_DMO_INC
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

/* a value stored as a float (fstp dword): dsdmo's arithmetic rounds there; between, double (the x87 at 53 bits) */
static inline float dmo_f(double x) { return (float)x; }
/* _ftol2: towards zero */
static inline int dmo_trunc(double x) { return (int)x; }
#define DMO_2PI 6.283185307                     /* (dsdmo's constant) */
static inline int dmo_clamp16(int v) { return v > 0x7fff ? 0x7fff : v < -0x8000 ? -0x8000 : v; }

struct DmoFx {
    unsigned rate = 22050; int ch = 2, bits = 16;  /* the format (bits 32: float) */
    void (*setup_pending)(DmoFx *) = nullptr; int setup_index = 0;   /* (tests: parameters after the start) */
    virtual ~DmoFx() {}
    virtual void setup() = 0;                    /* the parameters or the format changed */
    virtual void reset() = 0;                    /* the state (Discontinuity, a new play) */
    virtual void process(void *buf, int frames) = 0;
    /* a sample of the buffer as the effects read it (8 bits: (b - 128) * 256), and back */
    double get(const void *b, int i) const
    {
        if (bits == 8) return (double)((((const uint8_t *)b)[i] - 0x80) * 0x100);
        if (bits == 16) return (double)((const int16_t *)b)[i];
        return (double)((const float *)b)[i];
    }
    void put(void *b, int i, double v) const     /* v: the value the effect leaves (ints: truncated, clamped) */
    {
        if (bits == 32) { ((float *)b)[i] = (float)v; return; }
        int x = dmo_clamp16(dmo_trunc(v));
        if (bits == 8) ((uint8_t *)b)[i] = (uint8_t)(((x + ((x >> 31) & 0xff)) >> 8) + 0x80);
        else ((int16_t *)b)[i] = (int16_t)x;
    }
};

/* ---------------------------------------------------------------- ParamEq (a peak of Regalia and Mitra) */
struct DmoParamEq : DmoFx {
    float center = 8000, bandwidth = 12, gain = 0;
    float a = 0, b = 0, s = 0, k = 0, c = 0;     /* (dsdmo 0x1ec, 0x1f0, 0x1fc, 0x1f4, 0x1f8) */
    float z[2][2] = {};                          /* (0x214 0x218, 0x21c 0x220) */
    void setup() override
    {
        float G = dmo_f(std::pow(10.0, (double)dmo_f(gain / 20.0)));
        if (G == 0) G = 9.999999747378752e-06f;
        float fa = dmo_f((1.0 - G) * 0.5), fb = dmo_f(((double)G + 1.0) * 0.5);
        float m = std::fabs(fa), mb = std::fabs(fb);
        if (mb > m) m = mb;
        float sc = m <= 1.0f ? 1.0f : dmo_f(std::ceil((double)m));
        a = dmo_f((double)fa / sc); b = dmo_f((double)fb / sc); s = dmo_f((double)sc * 4.0);
        float w = dmo_f((double)center * DMO_2PI / (double)rate);
        float sw = dmo_f(std::sin((double)w));
        float q = dmo_f(std::sinh(std::log(2.0) * 0.5 * (double)bandwidth / 12.0 * (double)w / (double)sw) * (double)sw);
        float sg = dmo_f(std::sqrt((double)G));
        k = dmo_f((1.0 - (double)q / sg) / ((double)q / sg + 1.0));
        c = dmo_f(-(double)dmo_f(std::cos((double)w)));
    }
    void reset() override { memset(z, 0, sizeof z); }
    double one(int n, double in)
    {
        float x = dmo_f(in * 0.25);
        float t = dmo_f((double)k * x + z[n][1]);
        float v = dmo_f((double)x - (double)k * t);
        float u = dmo_f((double)z[n][0] + (double)c * v);
        z[n][1] = u;
        z[n][0] = dmo_f((double)v - (double)u * c);
        float w1 = dmo_f((double)t * a);
        float y = dmo_f((double)x * b + w1);
        return (double)dmo_f((double)y * s);
    }
    void process(void *buf, int frames) override
    {
        for (int i = 0; i < frames; i++)
            for (int n = 0; n < ch && n < 2; n++) put(buf, i * ch + n, one(n, get(buf, i * ch + n)));
    }
};

/* ---------------------------------------------------------------- Distortion: a low-pass, the shaping of the
   bits (an exponent of the edge), a band-pass after it */
struct DmoDistortion : DmoFx {
    float gain = -18, edge = 15, center = 2400, bandwidth = 2400, lowpass = 8000;
    int shift = 0;                               /* (0x1ec) */
    float g = 0, e = 0, kn = 0, k1 = 0, k2 = 0, c = 0, a = 0, m = 0;   /* (0x208 0x204 0x20c 0x1f4 0x1f8 0x1fc 0x200 0x1f0) */
    float cfreq = 0, bw = 0;                     /* (0x210 0x214) */
    float pre[2] = {}, s1[2] = {}, s2[2] = {};   /* (0x218 0x21c, 0x220 0x228, 0x224 0x22c) */
    static const double *edge_table()
    {
        static const double t[32] = { 1.0, 1.0, 1.5, 1.0, 1.75, 1.4, 1.17, 1.0, 1.88, 1.76, 1.5, 1.36, 1.25, 1.15, 1.07, 1.0,
                                      1.94, 1.82, 1.72, 1.63, 1.55, 1.48, 1.41, 1.35, 1.29, 1.24, 1.19, 1.15, 1.11, 1.07, 1.03, 1.0 };
        return t;
    }
    float limit() const { return dmo_f((double)(rate / 3)); }
    void set(int i, float v)
    {
        switch (i) {
        case 0: g = dmo_f(std::pow(10.0, (double)dmo_f(v / 20.0))); break;
        case 1:
            e = dmo_f((double)v / 100.0 * 29.0 + 2.0);
            shift = (int)(long long)e;
            set(3, cfreq); set(4, bw);
            return;
        case 2: {
            if (v < 100) return;
            float l = limit(); if (v > l) v = l;
            double w = (double)v * DMO_2PI / (double)rate;
            k1 = dmo_f(std::sqrt((2.0 * std::cos(w) + 3.0) / 5.0));
            k2 = dmo_f(std::sqrt((double)dmo_f(1.0 - (double)k1 * k1)));
            return;
        }
        case 3: {
            if (v < 100) return;
            float l = limit(); if (v > l) v = l;
            cfreq = v;
            double R = (double)rate, wb = (double)bw * DMO_2PI / R, wc = (double)v * DMO_2PI / R;
            double nc = -std::cos(wc), t = std::tan(wb * 0.5), aa = (1.0 - t) / (t + 1.0);
            double s1v = std::sqrt(1.0 - aa * aa);
            kn = dmo_f(std::sqrt(1.0 - nc * nc) * s1v);
            kn = dmo_f((double)kn * edge_table()[(int)e]);
            c = dmo_f(nc);
            break;
        }
        case 4: {
            if (v < 100) return;
            float l = limit(); if (v > l) v = l;
            bw = v;
            double R = (double)rate, wb = (double)v * DMO_2PI / R, wc = (double)cfreq * DMO_2PI / R;
            double nc = (double)dmo_f(-std::cos(wc)), t = std::tan(wb * 0.5);
            float af = dmo_f((1.0 - t) / (t + 1.0));
            double s1v = std::sqrt(1.0 - (double)af * af);
            kn = dmo_f(std::sqrt(1.0 - nc * nc) * s1v);
            kn = dmo_f((double)kn * edge_table()[(int)e]);
            a = af;
            break;
        }
        }
        m = dmo_f((double)g * kn);
    }
    void setup() override { set(0, gain); set(1, edge); set(2, lowpass); set(3, center); set(4, bandwidth); }
    void reset() override { memset(pre, 0, sizeof pre); memset(s1, 0, sizeof s1); memset(s2, 0, sizeof s2); }
    static double shape(float v, unsigned n)
    {
        unsigned u = (unsigned)(int)v, sg = u & 0x80000000u, mm = n;
        int i3;
        if (sg) u = 0u - u;
        for (;;) {
            if (u > 0x7fffffffu) { u &= 0x7fffffffu; i3 = (int)mm + 1; break; }
            if (mm == 0) { i3 = 0; break; }
            u *= 2; mm--;
        }
        int sh = n < 16 ? (n < 8 ? (n > 3) + 2 : 4) : 5;
        u = ((unsigned)i3 << ((31 - sh) & 31)) | (u >> sh);
        if (sg != 0x80000000u) return (double)(int)(u | sg);
        return (double)(int)(~u | 0x80000000u);
    }
    double one(int n, double x)
    {
        float v1 = dmo_f(x * k2);
        pre[n] = dmo_f((double)v1 + (double)pre[n] * k1);
        double sh = shape(dmo_f((double)pre[n] * 32768.0), (unsigned)shift);
        if (ch == 2 && n == 0) sh = dmo_f(sh);   /* (stereo: the left one kept as a float first) */
        float t = dmo_f(sh * 3.0517578125e-05);
        float b0 = dmo_f((double)m * t);
        float b1 = dmo_f((double)b0 - (double)s1[n] * a);
        float f1 = dmo_f((double)b1 - (double)s2[n] * c);
        s1[n] = dmo_f((double)c * f1 + s2[n]);
        s2[n] = f1;
        return (double)f1;
    }
    void process(void *buf, int frames) override
    {
        for (int i = 0; i < frames; i++)
            for (int n = 0; n < ch && n < 2; n++) {
                double y = one(n, get(buf, i * ch + n));
                if (bits == 32) put(buf, i * ch + n, y);
                else put(buf, i * ch + n, ch == 1 ? (double)std::nearbyint(y) : y);   /* (mono: fistp, the nearest;
                                                                                    stereo: _ftol2, towards 0) */
            }
    }
};

/* ---------------------------------------------------------------- Echo: two lines of 2 s (positions in 1/4096 of a
   sample), the feedback through the average of two of their samples, the pan delay crossing them */
struct DmoEcho : DmoFx {
    float wetdry = 50, feedback = 50, left = 500, right = 500; int pan = 0;
    float wet = 0, fb = 0, dry = 0;              /* (0x204, 0x1fc: half the feedback, 0x200: sqrt(1 - f^2)) */
    int dl = 0, dr = 0;                          /* (0x1ec 0x1f0: the delays * 4096) */
    float last[2] = {};                          /* (0x1f4 0x1f8) */
    std::vector<float> line[2]; int pos[2] = {}, len = 16;
    void setup() override
    {
        wet = dmo_f(wetdry / 100.0);
        float f = dmo_f(feedback / 100.0);
        fb = dmo_f(0.5 * f);
        dry = dmo_f(std::sqrt(1.0 - (double)f * f));
        dl = dmo_trunc((double)left * 4096.0 / 1000.0 * (double)rate);
        dr = dmo_trunc((double)right * 4096.0 / 1000.0 * (double)rate);
        int n = (int)(rate * 2000ull / 1000) + 16;
        if (n != len || line[0].empty()) { len = n; reset(); }
    }
    void reset() override
    {
        for (auto &l : line) l.assign((size_t)len, 0.0f);
        pos[0] = pos[1] = 0; last[0] = last[1] = 0;
    }
    int index(int p) const
    {
        while (p < 0) p += len * 0x1000;
        int i = (p + ((p >> 31) & 0xfff)) >> 12;
        while (i >= len) i -= len;
        return i;
    }
    float run(int c, float x)                    /* one line: its sample read, written, the output */
    {
        int src = pan ? 1 - c : c, d = src ? dr : dl;
        float rd = line[src][(size_t)index(pos[src] + d)];
        float t = dmo_f((double)rd * fb + last[c]);
        line[c][(size_t)index(pos[c])] = dmo_f((double)x * dry + t);
        last[c] = dmo_f((double)fb * rd);
        return dmo_f((double)x + (double)wet * ((double)rd - x));
    }
    void advance()
    {
        for (int c = 0; c < 2; c++) {
            if (pos[c] == 0) pos[c] = len << 12;
            if (pos[c] < 0) pos[c] += len * 0x1000;
            pos[c] -= 0x1000;
        }
    }
    void process(void *buf, int frames) override
    {
        for (int i = 0; i < frames; i++) {
            if (ch == 1) {
                float x = dmo_f(get(buf, i));
                float yl = run(0, x), yr = run(1, x);
                advance();
                if (bits == 32) put(buf, i, dmo_f(((double)yl + yr) * 0.5));
                else {
                    int a = dmo_clamp16(dmo_trunc(yl)), b = dmo_clamp16(dmo_trunc(yr));
                    put(buf, i, (double)((a + b) / 2));
                }
            } else {
                float xl = dmo_f(get(buf, 2 * i)), xr = dmo_f(get(buf, 2 * i + 1));
                float yl = run(0, xl), yr = run(1, xr);
                advance();
                put(buf, 2 * i, yl); put(buf, 2 * i + 1, yr);
            }
        }
    }
};

/* ---------------------------------------------------------------- Compressor: the level through the bit shaper
   (a log), an envelope of attack and release, the gain from the threshold and the ratio by a power of two of bits;
   the delay line of the predelay (dsdmo adds the predelay to a position in 1/4096: the same sample) */
struct DmoCompressor : DmoFx {
    float gain = 0, attack = 10, release = 200, threshold = -20, ratio = 3, predelay = 4;
    float gi = 0, gf = 0, at = 0, re = 0, thr = 0, rk = 0;   /* (0x1fc 0x200 0x1ec 0x1f0 0x1f4 0x1f8) */
    int pd = 0;                                  /* (0x20c) */
    float env = 0, peak = 0, gmin = 0;           /* (0x214 0x204 0x208) */
    std::vector<float> line[2]; int pos = 0, len = 0;
    void setup() override
    {
        double R = (double)rate, ip;
        float G = dmo_f(std::pow(10.0, gain / 20.0));   /* (the exponent not stored: unrounded) */
        gf = dmo_f(std::modf((double)G, &ip)); gi = dmo_f(ip);
        at = dmo_f(std::pow(10.0, (double)dmo_f(-1.0 / ((double)attack * R / 1000.0))));
        re = dmo_f(std::pow(10.0, (double)dmo_f(-1.0 / ((double)release * R / 1000.0))));
        double p31 = std::pow(2.0, 31.0), p26 = std::pow(2.0, 26.0);
        float t = dmo_f(std::pow(10.0, (double)dmo_f(threshold / 20.0)));
        float v1 = dmo_f(std::log((double)t * p31) * p26 / std::log(2.0) + p26), v2 = dmo_f(p31 - 1.0);
        thr = dmo_f((double)(v1 < v2 ? v1 : v2) * 4.656612873077393e-10);
        rk = dmo_f(1.0 - 1.0 / (double)ratio);
        pd = dmo_trunc((double)dmo_f((double)predelay * R / 1000.0) + 2.0);
        int n = (int)(rate * 200ull / 1000);
        if (n != len || line[0].empty()) { len = n; reset(); }
    }
    void reset() override
    {
        for (auto &l : line) l.assign((size_t)(len > 0 ? len : 1), 0.0f);
        pos = 0; env = peak = gmin = 0;
    }
    int index(int p) const
    {
        while (p < 0) p += len * 0x1000;
        int i = (p + ((p >> 31) & 0xfff)) >> 12;
        while (i >= len) i -= len;
        return i;
    }
    static double shape(float v, unsigned n) { return DmoDistortion::shape(v, n); }
    float gain_of(float lvl)                     /* lvl: |x| (or the mean of the two) as a float */
    {
        float lv = dmo_f(std::fabs(shape(dmo_f((double)lvl * 32768.0), 31)));
        float e = dmo_f((double)lv * 4.656612873077393e-10);
        if (!(e <= peak)) peak = e;
        float k = at;
        if (env > e) k = dmo_f(-(double)at);
        if (k <= 0) k = re;
        env = dmo_f(((double)env - e) * k + e);
        float c = env <= thr ? thr : env;
        float g = dmo_f((double)dmo_f((double)thr - c) * rk + 0.9999998807907104);
        if (!(gmin <= g)) gmin = g;
        int n = dmo_trunc((double)dmo_f((double)g * 2147483648.0));
        unsigned sg = (unsigned)n & 0x80000000u, u = (unsigned)n;
        if (n < 0) u = 0u - u;
        int ex = (int)u >> 26;
        u <<= 5;
        if (ex != 0) { u |= 0x80000000u; ex--; }
        u >>= (31 - ex) & 31;
        if (sg) u = ~u;
        return dmo_f((double)u * 4.656612873077393e-10);
    }
    float out(int c, float g)
    {
        float y0 = dmo_f((double)g * line[c][(size_t)index(pos + len - 1 + pd)]);
        float t = dmo_f((double)gi * y0);
        return dmo_f((double)y0 * gf + t);
    }
    void advance()
    {
        if (pos == 0) pos = len << 12;
        if (pos < 0) pos += len * 0x1000;
        pos -= 0x1000;
    }
    void process(void *buf, int frames) override
    {
        for (int i = 0; i < frames; i++) {
            if (ch == 1) {
                float x = dmo_f(get(buf, i));
                line[0][(size_t)index(pos)] = x;
                float g = gain_of(dmo_f(std::fabs((double)x)));
                float y = out(0, g);
                advance();
                put(buf, i, y);
            } else {
                float xl = dmo_f(get(buf, 2 * i)), xr = dmo_f(get(buf, 2 * i + 1));
                int w = index(pos);
                line[0][(size_t)w] = xl; line[1][(size_t)w] = xr;
                float m = dmo_f(((double)dmo_f(std::fabs((double)xr)) + dmo_f(std::fabs((double)xl))) * 0.5);
                float g = gain_of(m);
                float yl = out(0, g), yr = out(1, g);
                advance();
                put(buf, 2 * i, yl); put(buf, 2 * i + 1, yr);
            }
        }
    }
};

/* ---------------------------------------------------------------- Gargle: the samples times a triangle or a square
   of integers (the period in samples, the phase counted per frame) */
struct DmoGargle : DmoFx {
    float ratehz = 20, waveshape = 0;
    unsigned period = 1, phase = 0; int square = 0;  /* (0x1f4 0x1f8 0x1ec) */
    void setup() override
    {
        int r = (int)(long long)ratehz;          /* (fistp with the chop of the control word) */
        if (r == 0) r = 1;
        if (r > 1000) r = 1000;
        period = rate / (unsigned)r;
        square = (int)(long long)waveshape;
    }
    void reset() override { phase = 0; }
    void process(void *buf, int frames) override
    {
        for (int i = 0; i < frames; i++) {
            /* (a square wave of float buffers: of the phase before the step - Windows' float square is one frame
               behind its 16-bit one, its triangle not; o22s32/gargle, gargle2 of fxdmo) */
            unsigned prev = phase;
            if (++phase > period) phase = 0;
            unsigned ph = bits == 32 && square ? prev : phase;
            unsigned m = ph;
            if (!square) { if (period >> 1 < m) m = period - m; }
            else m = (period >> 1 < ph) ? 0 : period >> 1;
            for (int c = 0; c < ch; c++) {
                int k = i * ch + c;
                if (bits == 16) {
                    int v = (int)((unsigned)(int)((int16_t *)buf)[k] * m * 2u) / (int)period;
                    ((int16_t *)buf)[k] = (int16_t)dmo_clamp16(v);
                } else if (bits == 8) {
                    int v = (int)((unsigned)(((uint8_t *)buf)[k] - 0x80) * m * 2u) / (int)period;
                    ((uint8_t *)buf)[k] = v >= 0x80 ? 0xff : (uint8_t)((v < -0x80 ? -0x80 : v) + 0x80);
                } else
                    ((float *)buf)[k] = dmo_f((double)m * 2.0 / (double)period * ((float *)buf)[k]);
            }
        }
    }
};

/* ---------------------------------------------------------------- Chorus: one delay line (of the mono mix), the
   feedback into it, two taps moved by an LFO (a triangle of two accumulators, or a sine and cosine oscillator), each
   read between two samples; the phase picks the tap's LFO and sign (dsdmo's tables) */
struct DmoChorus : DmoFx {
    float wetdry = 50, depth = 10, feedback = 25, frequency = 1.1f, delay = 16; int waveform = 1, phase = 3;
    float wet = 0, dep = 0, fb = 0, inc = 0, k = 0, basef = 0;   /* (0x1f0 0x1ec 0x1fc 0x1f8 0x1f4 0x208) */
    int wave = -1, ph = 3;
    float l1 = 0, l2 = 0;                        /* (0x220 0x224) */
    int base = 0, tl = 0, tl2 = 0, tr = 0, tr2 = 0;   /* (0x228 0x22c 0x230 0x234 0x238) */
    std::vector<float> line; int pos = 0, len = 3;
    static constexpr double dly_max = 20;
    void setup() override
    {
        double R = (double)rate;
        wet = dmo_f(wetdry / 100.0);
        dep = dmo_f(depth / 100.0);
        if (waveform != wave) { wave = waveform; l1 = 0; l2 = wave == 0 ? 0.5f : 1.0f; }   /* (SetParam: a new LFO) */
        ph = phase;
        fb = dmo_f(feedback / 100.0);
        double t = R * (double)delay / 1000.0;
        k = dmo_f((double)dep * t * 0.5 * 4096.0);
        basef = dmo_f((t + 2.0) * 4096.0);
        inc = wave == 0 ? dmo_f((double)frequency / R + (double)frequency / R)
                        : dmo_f(2.0 * std::sin((double)frequency * 3.1415926535 / R));
        int n = (int)(rate * 3840ull / 1000) + 3;
        if (n != len || line.empty()) { len = n; reset(); }
    }
    void reset() override
    {
        l1 = 0; l2 = wave == 0 ? 0.5f : 1.0f;
        line.assign((size_t)len, 0.0f);
        base = tl = tl2 = tr = tr2 = (int)(long long)basef;
        pos = 0;
    }
    int index(int p) const
    {
        while (p < 0) p += len << 12;
        int i = (p + ((p >> 31) & 0xfff)) >> 12;
        while (i >= len) i -= len;
        return i;
    }
    float tap(int a, int b) const
    {
        float v1 = line[(size_t)index(pos + a)], v2 = line[(size_t)index(pos + b)];
        float fr = dmo_f((double)(a & 0xfff) * 0.000244140625);
        return dmo_f((double)v1 + ((double)v2 - v1) * fr);
    }
    void frame(float xl, float xr, float *yl, float *yr)
    {
        static const int tabL[5] = { 1, 1, 1, 1, -1 }, tabR[5] = { -1, -1, 1, 1, 1 }, sel[5] = { 0, 1, 0, 1, 0 };
        float d = dmo_f((double)line[(size_t)index(pos + base)] * fb);
        line[(size_t)index(pos)] = dmo_f((double)d + ((double)xl + xr) * 0.5);
        float lf[2];
        if (wave == 0) {
            l1 = dmo_f((double)l1 + inc); if (l1 > 1.0f) l1 = dmo_f((double)l1 - 2.0);
            l2 = dmo_f((double)l2 + inc); if (l2 > 1.0f) l2 = dmo_f((double)l2 - 2.0);
            float a = dmo_f(std::fabs((double)l1)), b = dmo_f(std::fabs((double)l2));
            lf[0] = dmo_f((double)a * 2.0 - 1.0); lf[1] = dmo_f((double)b * 2.0 - 1.0);
        } else {
            l1 = dmo_f((double)l2 * inc + l1);
            l2 = dmo_f((double)l2 - (double)inc * l1);
            lf[0] = l1; lf[1] = l2;
        }
        float il = tap(tl, tl2);
        *yl = dmo_f((double)xl + ((double)il - xl) * wet);
        int p = ph < 0 ? 0 : ph > 4 ? 4 : ph;
        tl = (int)(long long)((double)lf[0] * k) * tabL[p] + base; tl2 = tl + 0x1000;
        float ir = tap(tr, tr2);
        *yr = dmo_f((double)xr + ((double)ir - xr) * wet);
        tr = (int)(long long)((double)lf[sel[p]] * k) * tabR[p] + base; tr2 = tr + 0x1000;
        if (pos == 0) pos = len << 12;
        if (pos < 0) pos += len << 12;
        pos -= 0x1000;
    }
    void process(void *buf, int frames) override
    {
        for (int i = 0; i < frames; i++) {
            float yl, yr;
            if (ch == 1) {
                float x = dmo_f(get(buf, i));
                frame(x, x, &yl, &yr);
                if (bits == 32) put(buf, i, dmo_f(((double)yl + yr) * 0.5));
                else put(buf, i, (double)((dmo_clamp16(dmo_trunc(yl)) + dmo_clamp16(dmo_trunc(yr))) / 2));
            } else {
                frame(dmo_f(get(buf, 2 * i)), dmo_f(get(buf, 2 * i + 1)), &yl, &yr);
                put(buf, 2 * i, yl); put(buf, 2 * i + 1, yr);
            }
        }
    }
};

/* ---------------------------------------------------------------- Flanger: per channel a delay line with the
   feedback and a short dry line (the dry sample two frames back), the tap moved by the LFO of the chorus */
struct DmoFlanger : DmoFx {
    float wetdry = 50, depth = 100, feedback = -50, frequency = 0.25f, delay = 2; int waveform = 1, phase = 2;
    float wet = 0, dep = 0, fb = 0, inc = 0, k = 0;   /* (0x1f0 0x204 0x1f4 0x1ec 0x1f8) */
    int wave = -1, ph = 2, base[2] = {};         /* (0x214 0x208, 0x1fc 0x200) */
    float l1 = 0, l2 = 0;                        /* (0x238 0x23c) */
    int ta[2] = {}, tb[2] = {}, tf[2] = {};      /* (L: 0x224 0x220 0x228, R: 0x230 0x22c 0x234) */
    struct Line { std::vector<float> b; int pos = 0, len = 3; };
    Line wl[2], dl[2];                           /* (the wet lines 0x240 0x24c, the dry ones 0x258 0x264) */
    void setup() override
    {
        double R = (double)rate;
        wet = dmo_f(wetdry / 100.0);
        if (waveform != wave) { wave = waveform; l1 = 0; l2 = wave == 0 ? 0.5f : 1.0f; }
        inc = wave == 0 ? dmo_f((double)frequency / R + (double)frequency / R)
                        : dmo_f(2.0 * std::sin((double)frequency * 3.1415926535 / R));
        dep = dmo_f(depth / 100.0);
        ph = phase;
        fb = dmo_f(feedback / 100.0);
        double t = R * (double)delay / 1000.0;
        k = dmo_f((double)dep * t * 0.5 * 4096.0);
        base[0] = base[1] = dmo_trunc((t + 2.0) * 4096.0);
        int n = (int)(rate * 768ull / 1000) + 3;
        if (n != wl[0].len || wl[0].b.empty()) {
            for (int c = 0; c < 2; c++) { wl[c].len = n; wl[c].pos = 0; dl[c].len = 3; dl[c].pos = 0; }
            reset();
        }
    }
    void reset() override
    {
        for (int c = 0; c < 2; c++) {
            wl[c].b.assign((size_t)wl[c].len, 0.0f); dl[c].b.assign((size_t)dl[c].len, 0.0f);
            ta[c] = tb[c] = tf[c] = base[c];
        }
        l1 = 0; l2 = wave == 0 ? 0.5f : 1.0f;
    }
    static int index(const Line &l, int p)
    {
        while (p < 0) p += l.len << 12;
        int i = (p + ((p >> 31) & 0xfff)) >> 12;
        while (i >= l.len) i -= l.len;
        return i;
    }
    static void advance(Line &l)
    {
        if (l.pos == 0) l.pos = l.len << 12;
        if (l.pos < 0) l.pos += l.len << 12;
        l.pos -= 0x1000;
    }
    void frame(float xl, float xr, float *yl, float *yr)
    {
        static const int tabL[5] = { 1, 1, 1, 1, -1 }, tabR[5] = { -1, -1, 1, 1, 1 }, sel[5] = { 0, 1, 0, 1, 0 };
        float x[2] = { xl, xr }, y[2];
        for (int c = 0; c < 2; c++) {
            dl[c].b[(size_t)index(dl[c], dl[c].pos)] = x[c];
            Line &w = wl[c];
            w.b[(size_t)index(w, w.pos)] = dmo_f((double)x[c] + (double)w.b[(size_t)index(w, w.pos + base[c])] * fb);
        }
        float lf[2];
        if (wave == 0) {
            l1 = dmo_f((double)l1 + inc); if (l1 > 1.0f) l1 = dmo_f((double)l1 - 2.0);
            l2 = dmo_f((double)l2 + inc); if (l2 > 1.0f) l2 = dmo_f((double)l2 - 2.0);
            float a = dmo_f(std::fabs((double)l1)), b = dmo_f(std::fabs((double)l2));
            lf[0] = dmo_f((double)a * 2.0 - 1.0); lf[1] = dmo_f((double)b * 2.0 - 1.0);
        } else {
            l1 = dmo_f((double)l2 * inc + l1);
            l2 = dmo_f((double)l2 - (double)inc * l1);
            lf[0] = l1; lf[1] = l2;
        }
        for (int c = 0; c < 2; c++) {
            Line &w = wl[c];
            float v1 = w.b[(size_t)index(w, w.pos + ta[c])], v2 = w.b[(size_t)index(w, w.pos + tb[c])];
            float fr = dmo_f((double)(tf[c] & 0xfff) * 0.000244140625);
            float iv = dmo_f((double)v1 + ((double)v2 - v1) * fr);
            float d = dl[c].b[(size_t)index(dl[c], dl[c].pos + 0x2000)];
            y[c] = dmo_f((double)d + ((double)iv - d) * wet);
        }
        int p = ph < 0 ? 0 : ph > 4 ? 4 : ph;
        int t0 = (int)(long long)((double)lf[0] * k) * tabL[p] + base[0];
        ta[0] = tf[0] = t0; tb[0] = t0 + 0x1000;
        int t1 = (int)(long long)((double)lf[sel[p]] * k) * tabR[p] + base[1];
        ta[1] = tf[1] = t1; tb[1] = t1 + 0x1000;
        for (int c = 0; c < 2; c++) { advance(wl[c]); advance(dl[c]); }
        *yl = y[0]; *yr = y[1];
    }
    void process(void *buf, int frames) override
    {
        for (int i = 0; i < frames; i++) {
            float yl, yr;
            if (ch == 1) {
                float x = dmo_f(get(buf, i));
                frame(x, x, &yl, &yr);
                if (bits == 32) put(buf, i, dmo_f(((double)yl + yr) * 0.5));
                else put(buf, i, (double)((dmo_clamp16(dmo_trunc(yl)) + dmo_clamp16(dmo_trunc(yr))) / 2));
            } else {
                frame(dmo_f(get(buf, 2 * i)), dmo_f(get(buf, 2 * i + 1)), &yl, &yr);
                put(buf, 2 * i, yl); put(buf, 2 * i + 1, yr);
            }
        }
    }
};

/* ---------------------------------------------------------------- WavesReverb (Waves' TrueVerb of dsdmo): four
   delay lines interleaved in one ring of 16384 words, two rotation all-passes, a one-pole low-pass on each line; the
   16-bit formats in fixed point (coefficients * 32768), the float format in floats */
struct DmoWaves : DmoFx {
    float ingain = 0, mix = 0, time = 1000, hfratio = 0.001f;
    int n[7] = {};                               /* (state 0x1c..0x30: the lengths) */
    float fdry = 0, fwet = 0, gold = 0.618034005f, g1 = 0, g2 = 0, ca[4] = {}, cb[4] = {}, sq = 0;
    int idry = 0, iwet = 0, igold = 0, ig1 = 0, ig2 = 0, ia[4] = {}, ib[4] = {};
    std::vector<int32_t> ring, ap1, ap2; std::vector<float> fring, fap1, fap2;
    int pos = 0, apos = 0;
    static int conv(float v)
    {
        double t = (double)dmo_f((double)v * 32768.0) + 0.5;
        if (t > 32767.0) t = 32767.0;
        if (t < -32768.0) t = -32768.0;
        return dmo_trunc((double)dmo_f(t));
    }
    void lengths()
    {
        float R = (float)rate;
        int n1 = dmo_trunc((double)R * 0.045 + 0.5);
        int n2 = dmo_trunc((double)n1 * 1.1892070770263672 + 0.5);
        int n3 = dmo_trunc((double)n2 * 1.1892070770263672 + 0.5);
        int n4 = dmo_trunc((double)n3 * 1.1892070770263672 + 0.5);
        int n5 = dmo_trunc((double)(n1 + n3) * 0.11546666920185089 + 0.5);
        int n6 = dmo_trunc((double)(n4 + n2) * 0.11546666920185089 + 0.5);
        n[0] = (n1 - n5) * 4; n[1] = (n3 - n5) * 4; n[2] = (n2 - n6) * 4; n[3] = (n4 - n6) * 4; n[4] = n5 * 2; n[5] = n6 * 2;
    }
    void setup() override
    {
        lengths();
        float hf = hfratio, tm = time, ig = ingain, mx = mix;
        if (hf > 0.999f) hf = 0.999f; else if (!(0 < hf)) hf = 0.001f;
        float t0 = dmo_f(1.0 / (double)hf - 1.0);
        if (tm < 0.001f) tm = 0.001f;
        if (ig > 0) ig = 0;
        if (mx > 0) mx = 0;
        float R = (float)rate;
        float K = dmo_f(-3000.0 / ((double)R * tm));
        int n5 = n[4] >> 1, n6 = n[5] >> 1;
        g1 = dmo_f(std::pow(10.0, (double)n5 * K)); g2 = dmo_f(std::pow(10.0, (double)n6 * K));
        int L[4] = { n[0] >> 2, n[1] >> 2, n[2] >> 2, n[3] >> 2 }, nb[4] = { n5, n5, n6, n6 };
        float S = 0;
        for (int j = 0; j < 4; j++) {
            float a = dmo_f(std::pow(10.0, (double)L[j] * K));
            float x = dmo_f((double)a * (j < 2 ? g1 : g2));
            double xx = x;
            float p = dmo_f((((xx + 1) * xx + 1) * xx + 1) * xx + 1);
            S = dmo_f((double)p * p + (double)S);
            float q = dmo_f(std::pow(10.0, (double)(L[j] + nb[j]) * K * t0));
            float h = dmo_f((1.0 - q) * 0.5);
            ca[j] = dmo_f((double)h * a); cb[j] = dmo_f((double)a * (1.0 - h));
        }
        sq = dmo_f(std::sqrt((double)S));
        float gin = dmo_f(std::pow(10.0, (double)ig * 0.05000000074505806));
        float gm = dmo_f(std::pow(10.0, (double)mx * 0.10000000149011612));
        float w = dmo_f(std::sqrt((double)dmo_f(1.0 - gm)));
        fdry = dmo_f((double)w * gin);
        float sg = dmo_f(std::sqrt((double)gm));
        float t = dmo_f(4.0 / (double)sq * gin);
        fwet = dmo_f((double)sg * t);
        idry = conv(fdry); iwet = conv(fwet); igold = conv(gold); ig1 = conv(g1); ig2 = conv(g2);
        for (int j = 0; j < 4; j++) { ib[j] = conv(cb[j]); ia[j] = conv(ca[j]); }
        if (ring.empty()) reset();
    }
    void reset() override
    {
        ring.assign(0x4000 + 8, 0); ap1.assign(0x800 + 2, 0); ap2.assign(0x800 + 2, 0);
        fring.assign(0x4000 + 8, 0.0f); fap1.assign(0x800 + 2, 0.0f); fap2.assign(0x800 + 2, 0.0f);
        pos = apos = 0;
    }
    void allpass(std::vector<int32_t> &ap, int len, int g, int32_t *a, int32_t *b)
    {
        int u = (apos + len) & 0x7ff, w = apos & 0x7ff;
        int i3 = (ap[(size_t)u + 1] * g - *a * igold) >> 15;
        int i2 = (*b * igold + ap[(size_t)u] * g) >> 15;
        ap[(size_t)w] = ((i3 * igold) >> 15) + *a;
        ap[(size_t)w + 1] = *b - ((i2 * igold) >> 15);
        *a = i2; *b = i3;
    }
    void process(void *buf, int frames) override
    {
        if (bits == 32) { process_float((float *)buf, frames); return; }
        for (int i = 0; i < frames; i++) {
            int ix[4], pv[4];
            for (int j = 0; j < 4; j++) {
                ix[j] = ((n[j] + pos) & 0x3fff) + 2 + j;
                pv[j] = ((n[j] + pos + 4) & 0x3fff) + 2 + j;   /* (the slot of the sample before) */
            }
            int32_t *r = ring.data();
            int sl, sr;
            if (ch == 1) { sl = sr = (int)get(buf, i); } else { sl = (int)get(buf, 2 * i); sr = (int)get(buf, 2 * i + 1); }
            int wl, wr;
            if (ch == 1) { wl = wr = (iwet * (sl >> 1)) >> 15; }
            else { wl = (iwet * sl) >> 15; wr = (iwet * sr) >> 15; }
            allpass(ap1, n[4], ig1, &r[ix[0]], &r[ix[1]]);
            allpass(ap2, n[5], ig2, &r[ix[2]], &r[ix[3]]);
            int u0 = r[ix[0]], u1 = r[ix[1]], u2 = r[ix[2]], u3 = r[ix[3]];
            int p0 = r[pv[0]], p1 = r[pv[1]], p2 = r[pv[2]], p3 = r[pv[3]];
            int32_t *o = r + pos + 2;
            o[0] = ((ia[0] * p0 + ib[0] * u0) >> 15) + wl;
            o[1] = ((ib[1] * u1 + ia[1] * p1) >> 15) + wr;
            o[2] = ((ib[2] * u2 + ia[2] * p2) >> 15) - wr;
            o[3] = ((ia[3] * p3 + ib[3] * u3) >> 15) + wl;
            pos = (pos - 4) & 0x3fff;
            apos = (apos - 2) & 0x7ff;
            if (ch == 1) {
                int v = ((idry * (sl >> 1)) >> 15) * 2 + u2 + u0 + u3 + u1;
                put(buf, i, (double)dmo_clamp16(v));
            } else {
                put(buf, 2 * i, (double)dmo_clamp16(((idry * sl) >> 15) + u2 + u0));
                put(buf, 2 * i + 1, (double)dmo_clamp16(((idry * sr) >> 15) + u3 + u1));
            }
        }
    }
    void fallpass(std::vector<float> &ap, int len, float g, float *a, float *b)
    {
        int u = (apos + len) & 0x7ff, w = apos & 0x7ff;
        float f9 = dmo_f((double)g * ap[(size_t)u] + (double)gold * *b);
        float f10 = dmo_f((double)g * ap[(size_t)u + 1] - (double)gold * *a);
        ap[(size_t)w] = dmo_f((double)f10 * gold + *a);
        ap[(size_t)w + 1] = dmo_f((double)*b - (double)gold * f9);
        *a = f9; *b = f10;
    }
    void process_float(float *buf, int frames)   /* (the mono one: as the stereo with the sample on both sides) */
    {
        for (int i = 0; i < frames; i++) {
            int ix[4], pv[4];
            for (int j = 0; j < 4; j++) { ix[j] = ((n[j] + pos) & 0x3fff) + 2 + j; pv[j] = ((n[j] + pos + 4) & 0x3fff) + 2 + j; }
            float *r = fring.data();
            float xl = dmo_f((double)buf[ch == 1 ? i : 2 * i] + 1.0000000031710769e-30);
            float xr = dmo_f((double)buf[ch == 1 ? i : 2 * i + 1] + 1.0000000031710769e-30);
            float dl = dmo_f((double)fdry * xl), dr = dmo_f((double)fdry * xr);
            float wl = dmo_f((double)xl * fwet), wr = dmo_f((double)xr * fwet);
            fallpass(fap1, n[4], g1, &r[ix[0]], &r[ix[1]]);
            fallpass(fap2, n[5], g2, &r[ix[2]], &r[ix[3]]);
            float u0 = r[ix[0]], u1 = r[ix[1]], u2 = r[ix[2]], u3 = r[ix[3]];
            float p0 = r[pv[0]], p1 = r[pv[1]], p2 = r[pv[2]], p3 = r[pv[3]];
            float yl = dmo_f((double)u2 + u0 + dl), yr = dmo_f((double)u3 + u1 + dr);
            float *o = r + pos + 2;
            o[0] = dmo_f((double)cb[0] * u0 + wl + (double)ca[0] * p0);
            o[1] = dmo_f((double)cb[1] * u1 + wr + (double)ca[1] * p1);
            o[2] = dmo_f((double)cb[2] * u2 - wr + (double)ca[2] * p2);
            o[3] = dmo_f((double)u3 * cb[3] + wl + (double)ca[3] * p3);
            pos = (pos - 4) & 0x3fff;
            apos = (apos - 2) & 0x7ff;
            if (ch == 1) buf[i] = dmo_f(((double)yl + yr) * 0.5);
            else { buf[2 * i] = yl; buf[2 * i + 1] = yr; }
        }
    }
};

/* ---------------------------------------------------------------- I3DL2Reverb: a one-pole low-pass on each input
   (RoomHF), early reflections from a line of 407/400 ms (five taps per side, an all-pass at quality 1 and 3), the late
   part from two chains of all-passes with a damping low-pass each (four per side; six at quality 1 and 3) through
   lines of 10 ms; a quality without bit 1 runs at half the rate (a sample of each two frames, the frame between them
   the mean). Every value a float (dsdmo stores each step), the x87's double precision inside a step. The lines take
   their lengths from the quality at the reset (Discontinuity, the format), the coefficients from the quality at the
   setup, as dsdmo (Windows sets the quality after the format: its lines keep the lengths of quality 0). */
struct DmoI3DL2 : DmoFx {
    float room = -1000, roomhf = -100, rolloff = 0, decay = 1.49f, hfratio = 0.83f, reflections = -2602,
          refldelay = 0.007f, reverb = 200, revdelay = 0.011f, diffusion = 100, density = 100, hfref = 5000;
    int quality = 0;                             /* (dsdmo's own at the start; DirectSound's default 2 is not set) */
    /* the coefficients (dsdmo 0x1f8..0x368) */
    float f204 = 0, f208 = 0, f210 = 0, f218 = 0, dif = 0, dens = 0, lp = 0, grefl = 0, grevl = 0, grevr = 0,
          k707 = 0.707f, g1[6] = {}, d1[6] = {}, g2[6] = {}, d2[6] = {}, gc = 0, dc = 0, nl = 0, nr = 0;
    int tap[14] = {}, dt1[6] = {}, dt2[6] = {}, d10 = 0;
    /* the state */
    struct Line { std::vector<float> b; int pos = 0, len = 0; };
    Line ln[18];                                 /* (the order of dsdmo: 0x3d8 .. 0x4bc; 16 17: the lines of 10 ms) */
    float lps[2] = {}, fbl = 0, fbr = 0, ds[14] = {}, prev[2] = {};
    int pending = 0, lq = 0;                     /* (lq: the quality of the lines) */
    unsigned rq() const { return rate / ((~((unsigned)quality >> 1) & 1u) + 1u); }
    static unsigned rq_of(unsigned rate, int q) { return rate / ((~((unsigned)q >> 1) & 1u) + 1u); }

    /* a decay gain and the coefficient of its low-pass for a line of ms milliseconds (dsdmo 095d8e80) */
    void decay_of(float ms, float *gain, float *coef) const
    {
        float w = dmo_f(6.283185307 / (double)rq() * (double)hfref);
        float R = dmo_f((double)f208 / 10.0);
        if ((double)R < 0.1) R = 0.1f;
        else if (1.0f < R) w = 3.1415927410125732f;
        float a = dmo_f((double)ms * -60.0 / (double)f204);
        float b = dmo_f((double)a / 20.0);
        float G = dmo_f(std::pow(10.0, (double)b));
        float c;
        if (!(R > 0)) c = 1.0f;
        else {
            float e = dmo_f(2.0 - 2.0 / (double)R);
            float P = dmo_f(std::pow((double)G, (double)e));
            double num = (double)P - 1.0;
            float cw = dmo_f(std::cos((double)w));
            double A = num / (1.0 - (double)cw);
            double B = -2.0 * A - 2.0;
            if (A == 0) c = 0.0f;
            else {
                double S = std::sqrt(B * B - A * 4.0 * A);
                double x = (S - B) / (A + A);
                c = std::fabs(x) <= 1.0 ? dmo_f(x) : dmo_f((-B - S) / (A + A));
            }
        }
        *gain = G; *coef = c;
    }
    float ms_of(int n, float r) const { return dmo_f((double)n / (double)r * 1000.0); }
    /* a product of the chains' energy (dsdmo 095e4660) */
    static float term(float d, float g, float p)
    {
        float q = dmo_f((double)d * d), G2 = dmo_f((double)g * g);
        float P = p < 0 ? dmo_f((1.0 - (double)q) * (1.0 - (double)q)) : p;
        float Y = dmo_f((double)G2 / (1.0 - (double)q * G2) * P);
        return dmo_f((double)q + Y);
    }
    void setup() override
    {
        unsigned R = rq();
        /* the parameters as dsdmo keeps them */
        f204 = dmo_f((double)decay * 1000.0);
        f208 = dmo_f((double)hfratio * 10.0);
        f210 = dmo_f((double)refldelay * 1000.0);
        f218 = dmo_f((double)revdelay * 1000.0);
        if (5.0 > (double)revdelay * 1000.0) f218 = 5.0f;
        dif = dmo_f((double)diffusion / 100.0 * 0.6180340051651001);
        dens = dmo_f(((double)density / 100.0 + 0.10000000149011612) * 0.9090999960899353);
        if (1.0f < dens) dens = 1.0f;
        /* the low-pass of the input (RoomHF) */
        {
            double g = std::pow(10.0, (double)roomhf / 100.0 / 10.0);
            if (g == 1.0) lp = 0;
            else {
                double c = std::cos((double)hfref * 6.283185307 / (double)R), g2 = g + g;
                double x = ((c * g2 - 2.0) + std::sqrt(c * (g * 4.0 * g * c) + ((8.0 * g - g * 4.0 * g) - 8.0 * g * c))) / (g2 - 2.0);
                lp = x > 1.0 ? 1.0f : x < 0.0 ? 0.0f : dmo_f(x);
            }
        }
        /* the taps of the reflections */
        {
            float r = (float)R;
            static const double K[10] = { 0.0, 0.10779999941587448, 0.17679999768733978, 0.2727000117301941, 0.3953000009059906,
                                          0.5386000275611877, 0.6898999810218811, 0.8306000232696533, 0.9399999976158142, 0.9800000190734863 };
            static const int at[10] = { 0, 5, 1, 6, 2, 7, 3, 8, 4, 9 };   /* (0x27c 0x290 0x280 0x294 ..) */
            for (int k = 0; k < 10; k++) tap[at[k]] = dmo_trunc(((double)f218 * K[k] + (double)f210) * (double)r / 1000.0);
            tap[10] = dmo_trunc((double)r * ((double)f210 + (double)f218) / 1000.0);
            tap[11] = dmo_trunc((((double)f210 + (double)f218) + 7.0) * (double)r / 1000.0);
            tap[12] = dmo_trunc(3.25 * (double)r / 1000.0);
            tap[13] = dmo_trunc((double)r * 3.5299999713897705 / 1000.0);
        }
        /* the gain of the reflections */
        {
            double g = std::pow(10.0, ((double)reflections + (double)room) / 100.0 / 20.0);
            if (g > 1.0) g = 1.0;
            if (ch == 1) g *= 1.41;
            grefl = dmo_f(g * 0.761);
        }
        /* the lengths of the late lines (Density) */
        {
            float A[6], B[6];
            const double c = 0.9300000071525574;
            A[0] = dmo_f((double)dens * 67.0);
            A[1] = dmo_f((double)A[0] * c);
            A[2] = dmo_f((double)A[1] * c * c);
            A[3] = dmo_f((double)A[2] * c * c * c);
            A[4] = dmo_f((double)A[3] * c * c * c * c);
            A[5] = dmo_f((double)A[4] * c * c * c * c * c);
            B[0] = dmo_f((double)dens * 75.0);
            B[1] = dmo_f((double)B[0] * c);
            B[2] = dmo_f((double)B[1] * c * c);
            B[3] = dmo_f((double)B[2] * c * c * c);
            B[4] = dmo_f((double)B[3] * c * c * c * c);
            B[5] = dmo_f((double)B[4] * c * c * c * c * c);
            for (int i = 0; i < 6; i++) {
                dt1[i] = dmo_trunc((double)R * A[5 - i] / 1000.0);
                dt2[i] = dmo_trunc((double)R * B[5 - i] / 1000.0);
            }
            d10 = (int)(R * 10 / 1000);
        }
        /* the late part */
        {
            float r = (float)R;
            float PA = 1.0f, PB = 1.0f, S20 = 0, S28 = 0;
            float q0 = dmo_f((double)dif * dif);
            float e = dmo_f((1.0 - (double)q0) * (1.0 - (double)q0));
            static const double c1[4] = { -0.15000000596046448, -0.20000000298023224, 0.3499999940395355, -0.3799999952316284 };
            int n = (quality & 1) ? 4 : 2;
            for (int i = 0; i < n; i++) {
                decay_of(ms_of(dt1[i], r), &g1[i], &d1[i]);
                decay_of(ms_of(dt2[i], r), &g2[i], &d2[i]);
                PA = dmo_f((double)term(dif, g1[i], -1) * PA);
                PB = dmo_f((double)term(dif, g2[i], e) * PB);
                double k = c1[i] * c1[i];
                S20 = dmo_f((double)PA * k + S20);
                S28 = dmo_f(k * PB + S28);
            }
            decay_of(ms_of(d10, r), &gc, &dc);
            {
                double g2c = (double)gc * gc;
                PA = dmo_f((double)PA * g2c);
                PB = dmo_f(g2c * PB);
            }
            decay_of(ms_of(dt1[4], r), &g1[4], &d1[4]);
            decay_of(ms_of(dt2[4], r), &g2[4], &d2[4]);
            PA = dmo_f((double)term(dif, g1[4], -1) * PA);
            PB = dmo_f((double)term(dif, g2[4], -1) * PB);
            S20 = dmo_f((double)PB * 0.14439999637603762 + S20);
            S28 = dmo_f(0.14439999637603762 * PA + S28);
            decay_of(ms_of(dt1[5], r), &g1[5], &d1[5]);
            decay_of(ms_of(dt2[5], r), &g2[5], &d2[5]);
            PA = dmo_f((double)term(dif, g1[5], -1) * PA);
            PB = dmo_f((double)term(dif, g2[5], -1) * PB);
            S20 = dmo_f((double)PA * 0.14439999637603762 + S20);
            S28 = dmo_f(0.14439999637603762 * PB + S28);
            float M = dmo_f(((double)PA + PB) * 0.5);
            double N = 1.0 - (double)M;
            nl = dmo_f(std::sqrt(N / S20));
            nr = dmo_f(std::sqrt(N / S28));
        }
        /* the gain of the late part */
        {
            double g = std::pow(10.0, ((double)reverb + (double)room) / 100.0 / 20.0);
            if (g > 1.0) g = 1.0;
            if (ch == 1) {
                double gm = g * 1.41;
                double p = std::pow(10.0, (double)dif * 3.5 / 0.6180340051651001 / 20.0);
                grevl = dmo_f((double)nl * gm * p);
                grevr = dmo_f(p * (gm * nr));
            } else {
                grevl = dmo_f((double)nl * g * 1.0);
                grevr = dmo_f(1.0 * (g * nr));
            }
        }
        if (ln[16].b.empty()) reset();
    }
    void reset() override
    {
        static const int k[18] = { 67, 62, 53, 43, 32, 22, 75, 69, 60, 48, 36, 25, 3, 3, 407, 400, 10, 10 };
        static const int c[18] = { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 0, 1, 1, 0, 0 };
        int R = (int)rq();
        lq = quality;
        for (int i = 0; i < 18; i++) {
            ln[i].len = R * k[i] / 1000 + c[i];
            ln[i].b.assign((size_t)(ln[i].len > 0 ? ln[i].len : 1), 0.0f);
            ln[i].pos = 0;
        }
        lps[0] = lps[1] = fbl = fbr = 0;
        memset(ds, 0, sizeof ds);
        prev[0] = prev[1] = 0;
        pending = 0;
    }
    static int wrap(int a, int len) { while (a < 0) a += len; while (a >= len) a -= len; return a; }
    float rd(const Line &l, int off) const { return l.b[(size_t)wrap(l.pos + off, l.len)]; }
    void wr(Line &l, float v) { l.b[(size_t)wrap(l.pos, l.len)] = v; }
    /* an all-pass with its damping low-pass (state s) */
    float ap(Line &l, int off, float D, float &s, float g, float x)
    {
        float v = rd(l, off);
        v = dmo_f(((double)s - v) * D + v);
        s = v;
        float y = dmo_f((double)v * g + (double)x * dif);
        wr(l, dmo_f((double)x - (double)y * dif));
        return y;
    }
    void advance()
    {
        bool x = quality & 1;
        for (int i = 0; i < 18; i++) {
            if (!x && (i == 2 || i == 3 || i == 8 || i == 9 || i == 12 || i == 13)) continue;
            if (ln[i].pos == 0) ln[i].pos = ln[i].len;
            ln[i].pos--;
        }
    }
    /* one sample of the reverb: the inputs, the outputs (floats as dsdmo leaves them) */
    void step(float inl, float inr, float &ol, float &orr)
    {
        bool x = quality & 1;
        Line *L = ln;
        float a = dmo_f(((double)lps[0] - inl) * lp + inl); lps[0] = a; wr(L[14], a);
        float b = dmo_f(((double)lps[1] - inr) * lp + inr); lps[1] = b; wr(L[15], b);
        /* the reflections of the left */
        float e = dmo_f((double)rd(L[14], tap[0]) * 0.6800000071525574);
        e = dmo_f((double)e - (double)rd(L[14], tap[1]) * 0.5);
        e = dmo_f((double)e - (double)rd(L[14], tap[2]) * 0.6200000047683716);
        e = dmo_f((double)e - (double)rd(L[14], tap[3]) * 0.5);
        e = dmo_f((double)e - (double)rd(L[14], tap[4]) * 0.6200000047683716);
        float el;
        if (x) {
            float t = dmo_f((double)rd(L[12], tap[12]) + (double)e * 0.6180340051651001);
            wr(L[12], dmo_f((double)e - (double)t * 0.6180340051651001));
            el = dmo_f((double)t * grefl);
        } else el = dmo_f((double)e * grefl);
        /* the late part */
        fbl = dmo_f((double)rd(L[14], tap[11]) + fbl);
        fbr = dmo_f((double)rd(L[15], tap[10]) + fbr);
        float m = dmo_f((double)(-fbl) * k707);
        float bl = dmo_f((double)fbr * k707 + m);
        float br = dmo_f((double)m - (double)fbr * k707);
        float y = ap(L[5], dt1[0], d1[0], ds[0], g1[0], bl);
        float acc = dmo_f(-0.15000000596046448 * y);
        y = ap(L[4], dt1[1], d1[1], ds[1], g1[1], y);
        acc = dmo_f((double)acc - (double)y * 0.20000000298023224);
        if (x) {
            y = ap(L[3], dt1[2], d1[2], ds[2], g1[2], y);
            acc = dmo_f(0.3499999940395355 * y + acc);
            y = ap(L[2], dt1[3], d1[3], ds[3], g1[3], y);
            acc = dmo_f((double)acc - (double)y * 0.3799999952316284);
        }
        wr(L[16], y);
        float w = dmo_f((double)rd(L[16], -1) * gc);
        w = dmo_f(((double)ds[12] - w) * dc + w); ds[12] = w;
        y = ap(L[1], dt1[4], d1[4], ds[4], g1[4], w);
        float acc2 = dmo_f((double)y * 0.3799999952316284);
        y = ap(L[0], dt1[5], d1[5], ds[5], g1[5], y);
        acc = dmo_f((double)acc - (double)y * 0.3799999952316284);
        fbl = y;
        /* the reflections of the right */
        e = dmo_f((double)rd(L[15], tap[5]) * 0.7070000171661377);
        e = dmo_f((double)e - (double)rd(L[15], tap[6]) * 0.6000000238418579);
        e = dmo_f((double)e - (double)rd(L[15], tap[7]) * 0.5);
        e = dmo_f((double)e - (double)rd(L[15], tap[8]) * 0.6000000238418579);
        e = dmo_f((double)e - (double)rd(L[15], tap[9]) * 0.5);
        float er;
        if (x) {
            float t = dmo_f((double)rd(L[13], tap[13]) + (double)e * 0.6180340051651001);
            wr(L[13], dmo_f((double)e - 0.6180340051651001 * t));
            er = dmo_f((double)t * grefl);
        } else er = dmo_f((double)e * grefl);
        float z = ap(L[11], dt2[0], d2[0], ds[6], g2[0], br);
        acc2 = dmo_f((double)acc2 - (double)z * 0.15000000596046448);
        z = ap(L[10], dt2[1], d2[1], ds[7], g2[1], z);
        acc2 = dmo_f((double)acc2 - (double)z * 0.20000000298023224);
        if (x) {
            z = ap(L[9], dt2[2], d2[2], ds[8], g2[2], z);
            acc2 = dmo_f(0.3499999940395355 * z + acc2);
            z = ap(L[8], dt2[3], d2[3], ds[9], g2[3], z);
            acc2 = dmo_f((double)acc2 - (double)z * 0.3799999952316284);
        }
        wr(L[17], z);
        w = dmo_f((double)rd(L[17], -1) * gc);
        w = dmo_f(((double)ds[13] - w) * dc + w); ds[13] = w;
        z = ap(L[7], dt2[4], d2[4], ds[10], g2[4], w);
        acc = dmo_f((double)z * 0.3799999952316284 + acc);
        z = ap(L[6], dt2[5], d2[5], ds[11], g2[5], z);
        fbr = z;
        ol = dmo_f((double)dmo_f((double)acc * grevl) + el);
        float t = dmo_f((double)acc2 - 0.3799999952316284 * z);
        orr = dmo_f((double)dmo_f((double)t * grevr) + er);
        advance();
    }
    double in(const void *buf, int i) const { return get(buf, i); }
    void out(void *buf, int i, float v) const     /* (fistp: to the nearest) */
    {
        int x = dmo_clamp16((int)std::nearbyint((double)v));
        if (bits == 8) ((uint8_t *)buf)[i] = (uint8_t)(((x + ((x >> 31) & 0xff)) >> 8) + 0x80);
        else ((int16_t *)buf)[i] = (int16_t)x;
    }
    void out2(void *buf, int i, float l, float r) const
    {
        if (ch == 1) out(buf, i, l);
        else { out(buf, 2 * i, l); out(buf, 2 * i + 1, r); }
    }
    void process(void *buf, int frames) override
    {
        if (bits == 32) return;
        bool mono = ch == 1;
        int i = 0;
        if (quality & 2) {
            for (; i < frames; i++) {
                float l, r;
                float sl = (float)in(buf, mono ? i : 2 * i), sr = mono ? sl : (float)in(buf, 2 * i + 1);
                step(sl, sr, l, r);
                if (mono) out(buf, i, dmo_f(0.5 * (double)dmo_f((double)l + r)));
                else out2(buf, i, l, r);
            }
            return;
        }
        float pl = prev[0], pr = prev[1];
        int end = frames;
        if (pending && frames > 0) {             /* (the frame after the last of the call before) */
            if (mono) {
                float v = dmo_f(0.5 * (double)dmo_f((double)pl + pr));
                if (bits == 8) ((uint8_t *)buf)[0] = (uint8_t)(dmo_clamp16((int)std::nearbyint((double)v)) + 0x80);
                else out(buf, 0, v);             /* (8 bits: dsdmo writes the low byte of the 16-bit value) */
            } else out2(buf, 0, pl, pr);
            i = 1; pending = 0;
        }
        if (bits == 8 && !mono && ((end - i) & 1)) { end--; pending = 1; }   /* (dsdmo leaves that frame as it is) */
        while (i < end) {
            float l, r;
            float sl = (float)in(buf, mono ? i : 2 * i), sr = mono ? sl : (float)in(buf, 2 * i + 1);
            step(sl, sr, l, r);
            if (mono) {
                float s1 = dmo_f((double)pr + r), s2 = dmo_f((double)pl + l);
                out(buf, i, dmo_f((double)dmo_f((double)s2 + s1) * 0.25));
            } else {
                float s1 = dmo_f((double)pr + r), s2 = dmo_f((double)l + pl);
                out(buf, 2 * i, dmo_f((double)s2 * 0.5));
                out(buf, 2 * i + 1, dmo_f(0.5 * (double)s1));
            }
            pl = l; pr = r;
            if (end - i == 1) { pending = 1; break; }
            if (mono) out(buf, i + 1, dmo_f(0.5 * (double)dmo_f((double)l + r)));
            else out2(buf, i + 1, l, r);
            i += 2;
        }
        prev[0] = pl; prev[1] = pr;
    }
};

#endif
