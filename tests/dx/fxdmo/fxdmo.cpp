// fxdmo.cpp - the effects of DirectSound 8 of LinBASIC Studio (runtime/forms/dx8_dmo.inc) on a signal of ours, as
// the DMOs of Windows 7 made them (Phase 20.10): each effect and format gives the FNV-1a hash of its output, compared
// with expected.txt (the hashes of what dsdmo.dll made in the VM: VB-TESTS/DEV-20/fx, dmofx.exe; no sound of
// Microsoft here). With an oracle folder (<dir>/<format>/<effect>.raw) it says where a sample differs.
//   g++ -O2 -o fxdmo fxdmo.cpp && ./fxdmo expected.txt [oracle dir]
// Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#include "../../../runtime/forms/dx8_dmo.inc"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>

static unsigned lcg = 12345;
static int rnd() { lcg = lcg * 1103515245u + 12345u; return (int)((lcg >> 16) & 0x7fff) - 16384; }
static int isin(unsigned ph)
{
    int x = (int)(ph >> 16) - 32768;
    int y = (int)(((long long)x * (32768 - (x < 0 ? -x : x))) >> 13);
    return y > 32767 ? 32767 : y < -32767 ? -32767 : -y;
}
static void make_signal(short *s, int frames, int ch, int rate)
{
    unsigned ph = 0, ph2 = 0;
    long long inc = 0;
    for (int i = 0; i < frames; i++) {
        int t = (int)((long long)i * 1000 / rate), v = 0, w;
        if (i == 0) v = 29490;
        else if (t < 250) v = 0;
        else if (t < 1250) {
            inc = (long long)(50 + (long long)(t - 250) * 7950 / 1000) * 4294967296LL / rate;
            ph += (unsigned)inc; ph2 += (unsigned)(inc / 2);
            v = isin(ph) / 2;
        }
        else if (t < 1750) v = rnd() / 2;
        else if (t < 2250) v = ((i / (rate / 200)) & 1) ? 31129 : -31129;
        for (int c = 0; c < ch; c++) {
            w = c ? v * 7 / 10 + (t >= 250 && t < 1250 ? isin(ph2) / 10 : 0) : v;
            s[i * ch + c] = (short)(w > 32767 ? 32767 : w < -32768 ? -32768 : w);
        }
    }
}

/* an effect as dsdmo makes it: created with its defaults (dx8_dmo.inc), the format set (setup, Discontinuity:
   reset), then the parameters of the test (SetAllParameters: setup without a reset, as dsdmo) */
template <class T> static DmoFx *mk(void (*f)(T *))
{
    T *q = new T();
    q->setup_pending = (void (*)(DmoFx *))(void *)f;
    return q;
}
static DmoFx *make_fx(const std::string &n)
{
    if (n == "chorus") return new DmoChorus();
    if (n == "chorus2") return mk<DmoChorus>([](DmoChorus *q) { q->wetdry = 30; q->depth = 40; q->feedback = -20; q->frequency = 3.5f; q->waveform = 0; q->delay = 12; q->phase = 1; });
    if (n == "flanger") return new DmoFlanger();
    if (n == "flanger2") return mk<DmoFlanger>([](DmoFlanger *q) { q->wetdry = 70; q->depth = 80; q->feedback = 60; q->frequency = 1.5f; q->waveform = 0; q->delay = 3; q->phase = 3; });
    if (n == "wavesreverb") return new DmoWaves();
    if (n == "wavesreverb2") return mk<DmoWaves>([](DmoWaves *q) { q->ingain = -3; q->mix = -6; q->time = 1500; q->hfratio = 0.01f; });
    if (n == "gargle") return new DmoGargle();
    if (n == "gargle2") return mk<DmoGargle>([](DmoGargle *q) { q->ratehz = 300; q->waveshape = 1; });
    if (n == "parameq") return new DmoParamEq();
    if (n == "parameq2") return mk<DmoParamEq>([](DmoParamEq *q) { q->center = 2000; q->bandwidth = 6; q->gain = -9; });
    if (n == "distortion") return new DmoDistortion();
    if (n == "distortion2") return mk<DmoDistortion>([](DmoDistortion *q) { q->gain = -6; q->edge = 30; q->center = 3000; q->bandwidth = 1500; q->lowpass = 6000; });
    if (n == "echo") return new DmoEcho();
    if (n == "echo2") return mk<DmoEcho>([](DmoEcho *q) { q->wetdry = 40; q->feedback = 70; q->left = 250; q->right = 330; q->pan = 1; });
    if (n == "compressor") return new DmoCompressor();
    if (n == "compressor2") return mk<DmoCompressor>([](DmoCompressor *q) { q->gain = 6; q->attack = 5; q->release = 300; q->threshold = -24; q->ratio = 8; q->predelay = 2; });
    if (n == "i3dl2") return new DmoI3DL2();
    if (n == "i3dl2b") return mk<DmoI3DL2>([](DmoI3DL2 *q) { q->room = -1000; q->roomhf = -100; q->rolloff = 0; q->decay = 1.49f;
        q->hfratio = 0.83f; q->reflections = -2602; q->refldelay = 0.007f; q->reverb = 200; q->revdelay = 0.011f; q->diffusion = 100;
        q->density = 100; q->hfref = 5000; q->quality = 3; });
    static const float v[6][6] = { { 6, 10, 200, -20, 3, 4 }, { 0, 5, 200, -20, 3, 4 }, { 0, 10, 300, -20, 3, 4 },
                                   { 0, 10, 200, -24, 3, 4 }, { 0, 10, 200, -20, 8, 4 }, { 0, 10, 200, -20, 3, 2 } };
    static const char *cn[6] = { "compressor3", "compressor4", "compressor5", "compressor6", "compressor7", "compressor8" };
    for (int k = 0; k < 6; k++)
        if (n == cn[k]) {
            auto *q = new DmoCompressor(); q->setup_index = k;
            q->setup_pending = [](DmoFx *f) { auto *c = (DmoCompressor *)f; const float *p = v[c->setup_index];
                c->gain = p[0]; c->attack = p[1]; c->release = p[2]; c->threshold = p[3]; c->ratio = p[4]; c->predelay = p[5]; };
            return q;
        }
    return nullptr;
}

static unsigned long long fnv(const unsigned char *p, size_t n)
{
    unsigned long long h = 1469598103934665603ULL;
    for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ULL; }
    return h;
}

int main(int argc, char **argv)
{
    std::map<std::string, std::string> want;
    if (argc > 1) {
        FILE *f = fopen(argv[1], "r");
        char a[64], b[64];
        if (f) { while (fscanf(f, "%63s %63s", a, b) == 2) want[a] = b; fclose(f); }
    }
    const char *oracle = argc > 2 ? argv[2] : nullptr;
    struct { const char *dir; int rate, ch, bits; } fm[] = { { "o22s16", 22050, 2, 16 }, { "o44m16", 44100, 1, 16 }, { "o22s32", 22050, 2, 32 } };
    const char *names[] = { "wavesreverb", "wavesreverb2", "chorus", "chorus2", "flanger", "flanger2", "gargle", "gargle2", "parameq", "parameq2", "distortion", "distortion2", "echo", "echo2", "compressor", "compressor2", "compressor3", "compressor4", "compressor5", "compressor6", "compressor7", "compressor8", "i3dl2", "i3dl2b" };
    int bad = 0, n = 0;
    for (auto &F : fm) {
        int frames = F.rate * 3, bpf = F.ch * F.bits / 8;
        std::vector<short> src((size_t)frames * F.ch);
        lcg = 12345;
        make_signal(src.data(), frames, F.ch, F.rate);
        for (const char *nm : names) {
            std::unique_ptr<DmoFx> fx(make_fx(nm));
            if (!fx) continue;
            fx->rate = (unsigned)F.rate; fx->ch = F.ch; fx->bits = F.bits;
            if (auto *r = dynamic_cast<DmoI3DL2 *>(fx.get())) {
                if (F.bits == 32) continue;        /* (no float buffers for the I3DL2 of the mixer) */
                /* dsdmo does not set its quality before SetQuality: a new object has what the memory had. In the VM
                   the run of 44 kHz mono had 3 there (its output is that of 3 from the start), that of 22 kHz 0 */
                if (F.ch == 1) r->quality = 3;
            }
            fx->setup(); fx->reset();          /* (the defaults, the format) */
            if (fx->setup_pending) { fx->setup_pending(fx.get()); fx->setup(); }
            std::vector<unsigned char> buf((size_t)frames * bpf);
            if (F.bits == 32) { float *fl = (float *)buf.data(); for (int i = 0; i < frames * F.ch; i++) fl[i] = src[(size_t)i] / 32768.0f; }
            else memcpy(buf.data(), src.data(), buf.size());
            int blk = F.rate / 100;
            for (int i = 0; i < frames; i += blk) fx->process(buf.data() + (size_t)i * bpf, frames - i < blk ? frames - i : blk);
            char h[32]; snprintf(h, sizeof h, "%016llx", fnv(buf.data(), buf.size()));
            std::string key = std::string(F.dir) + "/" + nm;
            bool ok = want.count(key) && want[key] == h;
            n++; if (!ok) bad++;
            printf("%s %s %s", ok ? "OK  " : "FAIL", key.c_str(), h);
            if (!ok && oracle) {                 /* where it differs from what Windows made */
                std::string p = std::string(oracle) + "/" + F.dir + "/" + nm + ".raw";
                FILE *f = fopen(p.c_str(), "rb");
                std::vector<unsigned char> o(buf.size());
                if (f) { size_t r = fread(o.data(), 1, o.size(), f); fclose(f); (void)r;
                    int cnt = 0, first = -1; double maxd = 0;
                    int ns = frames * F.ch;
                    for (int i = 0; i < ns; i++) {
                        double a = F.bits == 32 ? ((float *)buf.data())[i] : ((short *)buf.data())[i];
                        double b = F.bits == 32 ? ((float *)o.data())[i] : ((short *)o.data())[i];
                        if (a != b) { cnt++; if (first < 0) first = i; if (std::fabs(a - b) > maxd) maxd = std::fabs(a - b); }
                    }
                    printf("  (%d of %d samples differ, first %d, at most %g", cnt, ns, first, maxd);
                    if (first >= 0) {
                        double a = F.bits == 32 ? ((float *)buf.data())[first] : ((short *)buf.data())[first];
                        double b = F.bits == 32 ? ((float *)o.data())[first] : ((short *)o.data())[first];
                        printf(": ours %.9g, Windows %.9g", a, b);
                    }
                    printf(")");
                }
            }
            printf("\n");
        }
    }
    printf("fxdmo: %d/%d\n", n - bad, n);
    return bad ? 1 : 0;
}
