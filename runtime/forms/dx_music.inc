/* dx_music.inc - DirectMusic of DirectX 7 for VB (Phase 20.3; part of dx.inc), and the engine the DirectMusic of
 * DirectX 8 uses too (dx8_music.inc): segments of MIDI files, of DirectMusic Producer's files (.sgt: the sequence,
 * tempo, time signature, band, wave and style tracks) and of WAV files; styles (patterns, motifs, bands); a
 * performance that plays them in music time (768 a quarter note) on its clock, with the notifications of
 * DirectMusic (each kept 2 seconds, VB6 oracle rd37), the master volume and tempo.
 *
 * The synthesizer: FluidSynth (libfluidsynth, LGPL-2.1, loaded when the music starts) with a General MIDI
 * SoundFont - LINBASIC_SOUNDFONT, else the usual places (/usr/share/sounds/sf2/FluidR3_GM.sf2 ...) - rendered into
 * the output of DirectSound (dx_sound.inc, dx_mix); on Windows the MIDI mapper (midiOut) when there is no
 * FluidSynth. Without either the music is silent, its times run on all the same.
 *
 * VB6 oracles: DEV-20/rd36 (the segment, playing, notifications), rd37 (the notifications of segments one after
 * another, the boundaries), rd38 (the members of the performance one by one). */
#include <deque>
#include <set>
#ifdef _WIN32
#include <mmsystem.h>
#endif

static const vb_i32 DM_PPQ = 768;
#include "dx_compose.inc"
static dxif *dx8_new(const char *iface, DxImpl *impl);   /* (dx8.inc) */
#define DMUS_E_LOADER_FAILEDOPEN ((DXHR)0x88781182)
#define DMUS_E_NOT_FOUND ((DXHR)0x88781161)
#define DMUS_E_NOT_INIT ((DXHR)0x88781162)
#define DMUS_SEGF_REFTIME 0x40
#define DMUS_SEGF_SECONDARY 0x80
#define DMUS_SEGF_QUEUE 0x100
#define DMUS_SEGF_GRID 0x800
#define DMUS_SEGF_BEAT 0x1000
#define DMUS_SEGF_MEASURE 0x2000
#define DMUS_SEGF_DEFAULT 0x4000

/* ---------------------------------------------------------------- the data of a segment */
struct DmEv { vb_i32 mt; vb_u8 st, d1, d2; };    /* a MIDI message (the status with its channel) at a music time */
struct DmTempoPt { vb_i32 mt; double bpm; };
/* a chord of a chord track (DMUS_IO_CHORD and its first subchord) or of composition: the tones of the chord and of the
   scale as bit patterns above their roots (0-23 semitones above C). Without a chord track: C major 7 in C major */
struct DmChord { vb_i32 mt = 0; vb_u32 chord = 0x891, scale = 0xAB5AB5; int chordRoot = 0, scaleRoot = 0; };
struct DmWave { vb_i32 mt; std::shared_ptr<QByteArray> pcm; int ch = 1, bits = 16, rate = 22050; vb_i32 vol = 0; };
struct DmSegData {
    std::vector<DmEv> ev;                        /* by time */
    std::vector<DmTempoPt> tempo;
    int tsBeats = 4, tsBeat = 4, tsGrids = 4;
    bool hasTs = false;
    vb_i32 length = 0, repeats = 0, start = 0, loopStart = 0, loopEnd = 0, resolution = 0;
    std::vector<DmWave> waves;
    std::vector<DmChord> chords;                 /* the chord track, by time */
    vb_u32 chordKey = 0; bool hasChordKey = false;   /* (its 'crdh': the scale of the key | its root << 24) */
    std::vector<DmcItem> cmds;                   /* the command track and the signposts (of a template), by measure */
    vb_i32 cmdMlen = DM_PPQ * 4;                 /* (the measure they were written with) */
    bool hasCmds = false, hasSigns = false;
    bool composed = false;                       /* (made by the composer of a style: its notes made again on new chords) */
    QStringList dls;                             /* the DLS collections its bands name (DMRF): downloaded when it plays */
    QString name;
    void sort() { std::stable_sort(ev.begin(), ev.end(), [](const DmEv &a, const DmEv &b) { return a.mt < b.mt; }); }
    double tempo_at(vb_i32 mt, vb_i32 *until = nullptr) const
    {
        double t = 120;
        if (until) *until = 0;
        for (size_t i = 0; i < tempo.size(); i++) {
            if (tempo[i].mt <= mt) t = tempo[i].bpm;
            else { if (until) *until = tempo[i].mt - mt; break; }
        }
        return t;
    }
};
struct DmSeg : DxImpl {
    std::shared_ptr<DmSegData> d;
    vb_i32 length = 0, repeats = 0, start = 0, loopStart = 0, loopEnd = 0;
    bool smf = false, tempoOn = true, tsOn = true;
    dxif *style = nullptr;                       /* (a segment of a style: DX8 GetStyle) */
    ~DmSeg() override { dx_drop(&style); }
};
/* a new object of an interface of DirectX 7 or (its name ending in 8) of DirectX 8 */
static dxif *dm_obj(const char *iface, DxImpl *impl)
{
    size_t n = strlen(iface);
    return n && iface[n - 1] == '8' ? dx8_new(iface, impl) : dx_new(iface, impl);
}
static DmSeg *dm_seg_from(std::shared_ptr<DmSegData> d)
{
    DmSeg *s = new DmSeg;
    s->d = d; s->length = d->length; s->repeats = d->repeats; s->start = d->start;
    s->loopStart = d->loopStart; s->loopEnd = d->loopEnd;
    return s;
}

/* ---------------------------------------------------------------- reading the files */
static inline vb_u32 dm_fcc(const char *s) { return (vb_u32)(vb_u8)s[0] | (vb_u32)(vb_u8)s[1] << 8 | (vb_u32)(vb_u8)s[2] << 16 | (vb_u32)(vb_u8)s[3] << 24; }
struct DmChunk { vb_u32 id, type; const vb_u8 *p; size_t n; };
/* the chunks of a block of RIFF; RIFF and LIST: their type, and p / n after it */
static std::vector<DmChunk> dm_chunks(const vb_u8 *p, size_t n)
{
    std::vector<DmChunk> out;
    size_t i = 0;
    while (i + 8 <= n) {
        vb_u32 id, sz;
        memcpy(&id, p + i, 4); memcpy(&sz, p + i + 4, 4);
        size_t len = std::min<size_t>(sz, n - i - 8);
        DmChunk c{ id, 0, p + i + 8, len };
        if ((id == dm_fcc("RIFF") || id == dm_fcc("LIST")) && len >= 4) { memcpy(&c.type, c.p, 4); c.p += 4; c.n -= 4; }
        out.push_back(c);
        i += 8 + len + (len & 1);
    }
    return out;
}
static const DmChunk *dm_find(const std::vector<DmChunk> &v, const char *id, const char *type = nullptr)
{
    for (const auto &c : v) if (c.id == dm_fcc(id) && (!type || c.type == dm_fcc(type))) return &c;
    return nullptr;
}
static QString dm_wstr(const vb_u8 *p, size_t n)
{
    QString s;
    for (size_t i = 0; i + 1 < n; i += 2) { vb_u16 c; memcpy(&c, p + i, 2); if (!c) break; s += QChar(c); }
    return s;
}
/* the name of an object (LIST UNFO, UNAM) */
static QString dm_name(const std::vector<DmChunk> &v)
{
    if (const DmChunk *u = dm_find(v, "LIST", "UNFO")) {
        auto in = dm_chunks(u->p, u->n);
        if (const DmChunk *n = dm_find(in, "UNAM")) return dm_wstr(n->p, n->n);
    }
    return QString();
}
/* a reference to another file (LIST DMRF): its file name, or its name */
static QString dm_ref_file(const DmChunk &ref)
{
    auto in = dm_chunks(ref.p, ref.n);
    if (const DmChunk *f = dm_find(in, "file")) return dm_wstr(f->p, f->n);
    if (const DmChunk *f = dm_find(in, "name")) return dm_wstr(f->p, f->n);
    return QString();
}
static QString dm_resolve(const QString &dir, const QString &file)
{
    if (file.isEmpty()) return QString();
    QString f = native(file);
    if (QFileInfo(f).isAbsolute() && QFileInfo::exists(f)) return f;
    QString base = QFileInfo(f).fileName();
    if (!dir.isEmpty()) {
        QDir d(native(dir));
        if (QFileInfo::exists(d.filePath(f))) return d.filePath(f);
        if (QFileInfo::exists(d.filePath(base))) return d.filePath(base);
        for (const QString &e : d.entryList(QDir::Files)) if (!e.compare(base, Qt::CaseInsensitive)) return d.filePath(e);
    }
    if (QFileInfo::exists(f)) return f;
    return QString();
}

/* a Standard MIDI File: its events in music time (DM_PPQ), the tempos, the time signature, the end */
static bool dm_read_smf(const QByteArray &f, DmSegData *d)
{
    const vb_u8 *p = (const vb_u8 *)f.constData();
    size_t n = (size_t)f.size();
    if (n < 14 || memcmp(p, "MThd", 4)) return false;
    auto be32 = [&](size_t i) { return (vb_u32)p[i] << 24 | (vb_u32)p[i + 1] << 16 | (vb_u32)p[i + 2] << 8 | p[i + 3]; };
    auto be16 = [&](size_t i) { return (vb_u32)p[i] << 8 | p[i + 1]; };
    vb_u32 hl = be32(4);
    int ntr = (int)be16(10), div = (int)be16(12);
    if (div & 0x8000 || div == 0) div = 96;      /* (SMPTE times: as 96 a quarter) */
    size_t i = 8 + hl;
    vb_i32 end = 0;
    for (int t = 0; t < ntr && i + 8 <= n; t++) {
        if (memcmp(p + i, "MTrk", 4)) break;
        size_t len = be32(i + 4), q = i + 8, e = std::min(n, q + len);
        i = e;
        vb_i64 tick = 0;
        vb_u8 run = 0;
        auto vl = [&](void) { vb_u32 v = 0; while (q < e) { vb_u8 b = p[q++]; v = v << 7 | (b & 0x7F); if (!(b & 0x80)) break; } return v; };
        while (q < e) {
            tick += vl();
            vb_i32 mt = (vb_i32)(tick * DM_PPQ / div);
            if (q >= e) break;
            vb_u8 s = p[q];
            if (s < 0x80) s = run; else q++;
            if (s == 0xFF) {                     /* meta */
                if (q >= e) break;
                vb_u8 type = p[q++];
                vb_u32 ml = vl();
                if (type == 0x51 && ml >= 3 && q + 3 <= e) {
                    vb_u32 us = (vb_u32)p[q] << 16 | (vb_u32)p[q + 1] << 8 | p[q + 2];
                    if (us) d->tempo.push_back({ mt, 60000000.0 / us });
                } else if (type == 0x58 && ml >= 2 && q + 2 <= e && !d->hasTs) {
                    d->tsBeats = p[q]; d->tsBeat = 1 << p[q + 1]; d->hasTs = true;
                } else if (type == 0x2F) end = std::max(end, mt);
                q += ml;
                continue;
            }
            if (s == 0xF0 || s == 0xF7) { q += vl(); continue; }   /* sysex */
            run = s;
            int k = s & 0xF0, nb = (k == 0xC0 || k == 0xD0) ? 1 : 2;
            if (q + nb > e) break;
            DmEv ev{ mt, s, p[q], nb > 1 ? p[q + 1] : (vb_u8)0 };
            q += nb;
            d->ev.push_back(ev);
            end = std::max(end, mt);
        }
    }
    std::stable_sort(d->tempo.begin(), d->tempo.end(), [](const DmTempoPt &a, const DmTempoPt &b) { return a.mt < b.mt; });
    d->sort();
    d->length = end;
    return true;
}

static QString dm_ref_file(const DmChunk &dmrf);
/* the DLS collections the instruments of a band name (lbin: LIST DMRF with the file) */
static QStringList dm_band_dls(const DmChunk &band)
{
    QStringList out;
    auto top = dm_chunks(band.p, band.n);
    const DmChunk *lbil = dm_find(top, "LIST", "lbil");
    if (!lbil) return out;
    for (const auto &lbin : dm_chunks(lbil->p, lbil->n)) {
        if (lbin.id != dm_fcc("LIST") || lbin.type != dm_fcc("lbin")) continue;
        auto in = dm_chunks(lbin.p, lbin.n);
        if (const DmChunk *r = dm_find(in, "LIST", "DMRF")) {
            QString f = dm_ref_file(*r);
            if (!f.isEmpty() && f.endsWith(".dls", Qt::CaseInsensitive) && !out.contains(f)) out << f;
        }
    }
    return out;
}
/* the instruments of a band (RIFF DMBD): program, bank, volume, pan at a time */
static void dm_read_band(const DmChunk &band, vb_i32 mt, std::vector<DmEv> *ev)
{
    auto top = dm_chunks(band.p, band.n);
    const DmChunk *lbil = dm_find(top, "LIST", "lbil");
    if (!lbil) return;
    for (const auto &lbin : dm_chunks(lbil->p, lbil->n)) {
        if (lbin.id != dm_fcc("LIST") || lbin.type != dm_fcc("lbin")) continue;
        auto in = dm_chunks(lbin.p, lbin.n);
        const DmChunk *b = dm_find(in, "bins");
        if (!b || b->n < 36) continue;
        vb_u32 patch, pch, flags;
        memcpy(&patch, b->p, 4); memcpy(&pch, b->p + 24, 4); memcpy(&flags, b->p + 28, 4);
        vb_u8 pan = b->n > 32 ? b->p[32] : 64, vol = b->n > 33 ? b->p[33] : 100;
        vb_u8 ch = (vb_u8)(pch & 15);
        if (flags & 1) {                         /* DMUS_IO_INST_PATCH (and the bank) */
            if (flags & 2) { ev->push_back({ mt, (vb_u8)(0xB0 | ch), 0, (vb_u8)((patch >> 16) & 0x7F) }); ev->push_back({ mt, (vb_u8)(0xB0 | ch), 32, (vb_u8)((patch >> 8) & 0x7F) }); }
            ev->push_back({ mt, (vb_u8)(0xC0 | ch), (vb_u8)(patch & 0x7F), 0 });
        }
        if (flags & 0x20) ev->push_back({ mt, (vb_u8)(0xB0 | ch), 10, (vb_u8)(pan & 0x7F) });
        if (flags & 0x40) ev->push_back({ mt, (vb_u8)(0xB0 | ch), 7, (vb_u8)(vol & 0x7F) });
    }
}

/* ---------------------------------------------------------------- styles */
struct DmPattern { QString name; bool motif = false; int measures = 1, beats = 4, beat = 4, grids = 4; int grooveLo = 1, grooveHi = 100;
                   vb_i32 repeats = 0, playStart = 0, loopStart = 0, loopEnd = 0; std::vector<std::pair<QUuid, int>> parts; };
struct DmStylePart { QUuid id; int beats = 4, beat = 4, grids = 4, measures = 1; std::vector<DmEv> notes;   /* (ev: note on, d2 velocity; mt: within the part) */
                    std::vector<vb_u16> mv; std::vector<vb_u8> pm; };   /* (the music value and play mode of each note: on the chord when it plays) */
struct DmStyleData {
    QString name;
    int beats = 4, beat = 4, grids = 4;
    double tempo = 120;
    std::vector<DmPattern> patterns;
    std::map<QString, std::vector<DmStylePart>> partsDummy;
    std::vector<DmStylePart> parts;
    std::vector<std::pair<QString, std::shared_ptr<DmSegData>>> bands;   /* a band: the segment of its instruments */
    std::vector<std::vector<vb_i32>> notedur;    /* (the durations of the notes of each part, as parts[i].notes) */
};
struct DmStyle : DxImpl { std::shared_ptr<DmStyleData> d; };
struct DmBand : DxImpl { std::shared_ptr<DmSegData> d; };
struct DmChordMap : DxImpl {
    vb_i32 scale = 0xAB5AB5; int root = 0; std::vector<DmChord> palette;   /* (palette: a chord a degree) */
    vb_u32 key = 0xAB5AB5;                       /* (the scale as the file has it: its root in the high byte) */
    std::shared_ptr<DmcMap> map;                 /* the chord map as dmcompos reads it (a DMPR file) */
};
struct DmCollection : DxImpl { QString file; };   /* (the DLS file: FluidSynth loads it, with libinstpatch) */
/* a composer: the random numbers of msvcrt that dmcompos draws (its constructor seeds them with the time;
   LINBASIC_DM_SEED: a seed of its own, for tests) */
struct DmComposer : DxImpl {
    DmcRand R;
    DmComposer() { reseed(); }
    /* (the composer's constructor, and the tracks of a segment made, seed it with the time: VB-TESTS/DEV-20/comp2) */
    void reseed()
    {
        QByteArray e = qgetenv("LINBASIC_DM_SEED");
        R.s = e.isEmpty() ? (uint32_t)time(nullptr) : (uint32_t)e.toLongLong();
    }
};
static QUuid dm_guid(const vb_u8 *p) { vb_u32 a; vb_u16 b, c; memcpy(&a, p, 4); memcpy(&b, p + 4, 2); memcpy(&c, p + 6, 2); return QUuid(a, b, c, p[8], p[9], p[10], p[11], p[12], p[13], p[14], p[15]); }
/* a music value of a style (octave, chord position, scale position, accidental) as a MIDI note on a chord: the play
   modes of DirectMusic (DMUS_PLAYMODE_KEY_ROOT 1, CHORD_ROOT 2, SCALE_INTERVALS 4, CHORD_INTERVALS 8, NONE 16; FIXED 0,
   FIXEDTOKEY 1, FIXEDTOCHORD 2: a MIDI value from the root of the key or of the chord) */
static int dm_music_value(int mv, int pm, const DmChord &c = DmChord())
{
    auto clamp = [](int n) { return std::max(0, std::min(127, n)); };
    if (pm & 0x10) return mv & 0x7F;
    if (!(pm & 0x0C)) return clamp(mv + ((pm & 1) ? c.scaleRoot % 12 : (pm & 2) ? c.chordRoot % 12 : 0));
    int oct = (mv >> 12) & 0xF, cpos = (mv >> 8) & 0xF, spos = (mv >> 4) & 0xF, acc = mv & 0xF;
    if (acc & 8) acc -= 16;
    int root = (pm & 1) ? c.scaleRoot : c.chordRoot;
    vb_u32 scale = (c.scale & 0xFFF) ? c.scale : 0xAB5AB5;
    auto inscale = [&](int pitch) { int pc = ((pitch - c.scaleRoot) % 12 + 12) % 12; return (scale >> pc) & 1; };
    auto up = [&](int pitch, int steps) { for (int k = 0; k < steps; k++) { pitch++; for (int g = 0; g < 12 && !inscale(pitch); g++) pitch++; } return pitch; };
    int pitch;
    if (pm & 8) {                                /* the chord's tones, then steps of the scale above */
        int tones[24], nt = 0;
        for (int b = 0; b < 24; b++) if ((c.chord >> b) & 1) tones[nt++] = b;
        if (!nt) tones[nt++] = 0;
        pitch = root + tones[cpos % nt] + 12 * (cpos / nt);
        if (pm & 4) pitch = up(pitch, spos); else pitch += 2 * spos;
    } else {                                     /* the scale only: a chord position is a third, two steps of it */
        pitch = up(root, 2 * cpos + spos);
        if (!inscale(root) && !cpos && !spos) pitch = root;
    }
    return clamp(12 * oct + pitch + acc);
}
static const DmChord &dm_chord_at(const std::vector<DmChord> *cs, vb_i32 mt)
{
    static const DmChord def;
    if (!cs || cs->empty()) return def;
    const DmChord *r = &(*cs)[0];
    for (const DmChord &c : *cs) { if (c.mt <= mt) r = &c; else break; }
    return *r;
}
/* the drums of a style of the older format (IMA): an index of its drum map as a key of the General MIDI drum kit
   (the map of IMA is not documented: the kick, snare, hi-hat and cymbals as they come most often in its styles) */
static int dm_ima_drum(int i)
{
    static const vb_u8 map[64] = {
        36, 35, 36, 38, 40, 37, 39, 42, 42, 44, 46, 49, 57, 51, 53, 41, 43, 45, 47, 48, 50, 56, 54, 70,
        69, 75, 76, 77, 60, 61, 62, 54, 63, 64, 52, 55, 59, 58, 73, 74, 71, 72, 65, 66, 67, 68, 78, 79,
        80, 81, 31, 32, 33, 34, 27, 28, 29, 30, 82, 83, 84, 85, 86, 87 };
    return i >= 0 && i < 64 ? map[i] : std::max(0, std::min(127, i));
}
static bool dm_read_style(const QByteArray &f, DmStyleData *S)
{
    if (f.size() >= 12 && !memcmp(f.constData(), "RIFF", 4) && !memcmp(f.constData() + 8, "AASY", 4)) {
        /* a style of the older format of DirectMusic (IMA 2.5, 'AASY': the SDK's ClubMet). Its patterns ('patt': the
           length, the click, the beats, the name) are lists of clicks ('AACL': 'clik' its number, 'note' notes of 18
           bytes: voice, offset, variations, the MIDI value on C, velocity, music value, duration); each voice of a
           pattern is a part here on the channel of the voice (the drums, notes of music value 0 by the index of the
           drum map, on channel 10). Its bands: patch, volume and pan of the 16 voices. 192 a quarter. */
        auto all = dm_chunks((const vb_u8 *)f.constData(), (size_t)f.size());
        auto top = dm_chunks(all[0].p, all[0].n);
        if (const DmChunk *st = dm_find(top, "styl"); st && st->n >= 32) {
            S->name = dm_wstr(st->p, 32);
            if (st->n >= 40) { S->beats = std::max<int>(1, st->p[32]); S->beat = std::max<int>(1, st->p[34]); }
        }
        int drumVoice = -1;                      /* (the voice of the drums: its notes have no music value) */
        auto chan = [&](int v) { return v == drumVoice ? 9 : v == 9 && drumVoice >= 0 ? drumVoice : v; };
        struct ImaNote { int voice; vb_i32 mt, dur; vb_u32 var; vb_u8 midi, vel; vb_u16 mv; };
        std::vector<std::pair<DmPattern, std::vector<ImaNote>>> pats;
        std::map<int, int> mvVoices;
        for (const auto &c : top) {
            if (c.id == dm_fcc("RIFF") && c.type == dm_fcc("AAPT")) {
                auto in = dm_chunks(c.p, c.n);   /* (the vector kept: dm_find points into it) */
                const DmChunk *pt = dm_find(in, "patt");
                if (!pt || pt->n < 52) continue;
                DmPattern P;
                P.name = dm_wstr(pt->p + 20, 32);
                P.motif = true;
                vb_u16 click = 0, beats = 4, ppq = 192, meas = 1;
                memcpy(&click, pt->p + 12, 2); memcpy(&beats, pt->p + 14, 2); memcpy(&ppq, pt->p + 16, 2); memcpy(&meas, pt->p + 18, 2);
                if (!ppq) ppq = 192;
                if (!click) click = ppq / 4;
                P.beats = beats ? beats : 4; P.beat = 4; P.measures = meas ? meas : 1; P.grids = std::max(1, ppq / click);
                std::vector<ImaNote> notes;
                for (const auto &cl : in) {
                    if (cl.id != dm_fcc("LIST") || cl.type != dm_fcc("AACL")) continue;
                    auto ci = dm_chunks(cl.p, cl.n);
                    const DmChunk *ck = dm_find(ci, "clik"), *nt = dm_find(ci, "note");
                    if (!ck || ck->n < 2 || !nt || nt->n < 2) continue;
                    vb_u16 ki, rs; memcpy(&ki, ck->p, 2); memcpy(&rs, nt->p, 2);
                    if (rs < 14) continue;
                    for (size_t k = 2; k + rs <= nt->n; k += rs) {
                        const vb_u8 *q = nt->p + k;
                        ImaNote N;
                        vb_i16 off; memcpy(&off, q + 2, 2); memcpy(&N.var, q + 4, 4);
                        N.voice = q[1] & 15; N.midi = q[8]; N.vel = q[9]; memcpy(&N.mv, q + 10, 2);
                        vb_u16 d; memcpy(&d, q + 12, 2);
                        N.mt = (vb_i32)((ki * click + off) * (vb_i64)DM_PPQ / ppq);
                        N.dur = std::max<vb_i32>(1, (vb_i32)(d * (vb_i64)DM_PPQ / ppq));
                        if (N.mt < 0) N.mt = 0;
                        if (N.mv) mvVoices[N.voice]++; else if (!mvVoices.count(N.voice)) mvVoices[N.voice] = 0;
                        notes.push_back(N);
                    }
                }
                pats.push_back({ P, notes });
            } else if (c.id == dm_fcc("RIFF") && c.type == dm_fcc("AABN")) {
                auto in = dm_chunks(c.p, c.n);
                if (const DmChunk *bd = dm_find(in, "band"); bd && bd->n >= 32) {
                    auto b = std::make_shared<DmSegData>();
                    b->length = 1;
                    S->bands.push_back({ dm_wstr(bd->p, 32), b });
                    if (bd->n >= 88) S->bands.back().second->ev.reserve(48);
                }
            }
        }
        for (const auto &mv : mvVoices) if (mv.second == 0) { drumVoice = mv.first; break; }
        size_t bi = 0;                           /* the bands: their channels now that the drums are known */
        for (const auto &c : top) {
            if (c.id != dm_fcc("RIFF") || c.type != dm_fcc("AABN")) continue;
            auto in = dm_chunks(c.p, c.n);
            const DmChunk *bd = dm_find(in, "band");
            if (!bd || bd->n < 32) continue;
            if (bi < S->bands.size() && bd->n >= 88) {
                auto &ev = S->bands[bi].second->ev;
                for (int v = 0; v < 16; v++) {
                    int ch = chan(v);
                    if (ch != 9) ev.push_back({ 0, (vb_u8)(0xC0 | ch), (vb_u8)(bd->p[40 + v] & 0x7F), 0 });
                    ev.push_back({ 0, (vb_u8)(0xB0 | ch), 7, (vb_u8)(bd->p[56 + v] & 0x7F) });
                    ev.push_back({ 0, (vb_u8)(0xB0 | ch), 10, (vb_u8)(bd->p[72 + v] & 0x7F) });
                }
            }
            bi++;
        }
        for (auto &pn : pats) {
            DmPattern &P = pn.first;
            std::map<int, vb_u32> vars;          /* the variation of each voice: the first that its notes have */
            for (const auto &N : pn.second) vars[N.voice] |= N.var;
            for (const auto &vv : vars) {
                vb_u32 pick = vv.second & (~vv.second + 1);
                if (!pick) pick = 1;
                DmStylePart part;
                part.id = QUuid::createUuid();
                part.beats = P.beats; part.beat = P.beat; part.grids = P.grids; part.measures = P.measures;
                std::vector<vb_i32> durs;
                for (const auto &N : pn.second) {
                    if (N.voice != vv.first || !(N.var & pick)) continue;
                    bool drum = N.voice == drumVoice;
                    part.notes.push_back({ N.mt, 0x90, (vb_u8)(drum ? dm_ima_drum(N.midi) : N.midi), N.vel });
                    part.mv.push_back(drum ? (vb_u16)dm_ima_drum(N.midi) : N.mv);
                    part.pm.push_back(drum ? 0 : 14);            /* (DMUS_PLAYMODE_FIXED / NORMAL) */
                    durs.push_back(N.dur);
                }
                P.parts.push_back({ part.id, chan(vv.first) });
                S->parts.push_back(part);
                S->notedur.push_back(durs);
            }
            S->patterns.push_back(P);
        }
        return true;
    }
    if (f.size() < 12 || memcmp(f.constData(), "RIFF", 4) || memcmp(f.constData() + 8, "DMST", 4)) return false;
    auto all = dm_chunks((const vb_u8 *)f.constData(), (size_t)f.size());
    const DmChunk &R = all[0];
    auto top = dm_chunks(R.p, R.n);
    S->name = dm_name(top);
    if (const DmChunk *h = dm_find(top, "styh")) {
        if (h->n >= 4) { S->beats = h->p[0]; S->beat = h->p[1]; vb_u16 g; memcpy(&g, h->p + 2, 2); S->grids = g ? g : 4; }
        if (h->n >= 16) memcpy(&S->tempo, h->p + 8, 8);
        else if (h->n >= 12) memcpy(&S->tempo, h->p + 4, 8);
        if (!(S->tempo > 0 && S->tempo < 1000)) S->tempo = 120;
    }
    for (const auto &c : top) {
        if (c.id == dm_fcc("LIST") && c.type == dm_fcc("part")) {
            auto in = dm_chunks(c.p, c.n);
            DmStylePart P;
            std::vector<vb_i32> durs;
            if (const DmChunk *h = dm_find(in, "prth"); h && h->n >= 150) {
                P.beats = h->p[0]; P.beat = h->p[1]; vb_u16 g; memcpy(&g, h->p + 2, 2); P.grids = g ? g : 4;
                P.id = dm_guid(h->p + 132);
                vb_u16 m; memcpy(&m, h->p + 148, 2); P.measures = m ? m : 1;
            }
            if (const DmChunk *nt = dm_find(in, "note"); nt && nt->n >= 4) {
                vb_u32 isz; memcpy(&isz, nt->p, 4);
                if (isz >= 22)
                    for (size_t k = 4; k + isz <= nt->n; k += isz) {
                        const vb_u8 *q = nt->p + k;
                        vb_i32 grid, dur; vb_u32 var; vb_i16 off; vb_u16 mv;
                        memcpy(&grid, q, 4); memcpy(&var, q + 4, 4); memcpy(&dur, q + 8, 4); memcpy(&off, q + 12, 2); memcpy(&mv, q + 14, 2);
                        vb_u8 vel = q[16], pm = q[21];
                        if (!(var & 1)) continue;   /* (the first variation) */
                        int beatlen = DM_PPQ * 4 / std::max(1, P.beat);
                        vb_i32 mt = (grid / P.grids) * beatlen + (grid % P.grids) * beatlen / P.grids + off;
                        P.notes.push_back({ mt, 0x90, (vb_u8)dm_music_value(mv, pm), vel });
                        P.mv.push_back(mv); P.pm.push_back(pm);
                        durs.push_back(std::max<vb_i32>(1, dur));
                    }
            }
            S->parts.push_back(P);
            S->notedur.push_back(durs);
        } else if (c.id == dm_fcc("LIST") && c.type == dm_fcc("pttn")) {
            auto in = dm_chunks(c.p, c.n);
            DmPattern P;
            P.name = dm_name(in);
            if (const DmChunk *h = dm_find(in, "ptnh"); h && h->n >= 10) {
                P.beats = h->p[0]; P.beat = h->p[1]; vb_u16 g; memcpy(&g, h->p + 2, 2); P.grids = g ? g : 4;
                P.grooveLo = h->p[4]; P.grooveHi = h->p[5];
                vb_u16 m; memcpy(&m, h->p + 8, 2); P.measures = m ? m : 1;
            }
            if (const DmChunk *m = dm_find(in, "mtfs"); m && m->n >= 16) {
                P.motif = true;
                memcpy(&P.repeats, m->p, 4); memcpy(&P.playStart, m->p + 4, 4); memcpy(&P.loopStart, m->p + 8, 4); memcpy(&P.loopEnd, m->p + 12, 4);
            }
            for (const auto &pr : in) {
                if (pr.id != dm_fcc("LIST") || pr.type != dm_fcc("pref")) continue;
                auto pi = dm_chunks(pr.p, pr.n);
                if (const DmChunk *r = dm_find(pi, "prfc"); r && r->n >= 28) {
                    vb_u32 pch; memcpy(&pch, r->p + 24, 4);
                    P.parts.push_back({ dm_guid(r->p), (int)pch });
                }
            }
            S->patterns.push_back(P);
        } else if (c.id == dm_fcc("RIFF") && c.type == dm_fcc("DMBD")) {
            auto in = dm_chunks(c.p, c.n);
            auto b = std::make_shared<DmSegData>();
            dm_read_band(c, 0, &b->ev);
            b->length = 1;
            S->bands.push_back({ dm_name(in), b });
        }
    }
    return true;
}
/* the events of a pattern of a style, measures long, from mt0 */
static void dm_pattern_events(const DmStyleData &S, const DmPattern &P, vb_i32 mt0, int measures, std::vector<DmEv> *ev,
                              const std::vector<DmChord> *chords = nullptr, vb_i32 until = 0x7fffffff)
{
    int beatlen = DM_PPQ * 4 / std::max(1, P.beat);
    vb_i32 plen = P.measures * P.beats * beatlen;
    for (int rep = 0; rep * P.measures < measures; rep++) {
        vb_i32 base = mt0 + rep * plen;
        for (const auto &pr : P.parts) {
            for (size_t i = 0; i < S.parts.size(); i++) {
                const DmStylePart &part = S.parts[i];
                if (part.id != pr.first) continue;
                vb_u8 ch = (vb_u8)(pr.second & 15);
                for (size_t k = 0; k < part.notes.size(); k++) {
                    const DmEv &n = part.notes[k];
                    if (n.mt >= plen) continue;
                    vb_i32 at = base + n.mt;
                    if (at >= until) continue;
                    vb_u8 key = k < part.mv.size() ? (vb_u8)dm_music_value(part.mv[k], part.pm[k], dm_chord_at(chords, at)) : n.d1;
                    ev->push_back({ at, (vb_u8)(0x90 | ch), key, n.d2 });
                    ev->push_back({ at + S.notedur[i][k], (vb_u8)(0x80 | ch), key, 0 });
                }
            }
        }
    }
}

/* ---------------------------------------------------------------- DirectMusic Producer's segments (.sgt) */
static QString dm_dir_of_loader(dxif *loader);
static bool dm_read_wave_bytes(const QByteArray &b, DmWave *w)
{
    DX_WAVEFORMATEX fm; QByteArray data;
    if (!dx_wav_read(b, &fm, &data) || fm.nFormatTag != 1) return false;
    w->pcm = std::make_shared<QByteArray>(data);
    w->ch = fm.nChannels; w->bits = fm.nBitsPerSample; w->rate = fm.lSamplesPerSec;
    return true;
}
static bool dm_read_wave_file(const QString &path, DmWave *w)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    DX_WAVEFORMATEX fm; QByteArray data;
    if (!dx_wav_read(f.readAll(), &fm, &data) || fm.nFormatTag != 1) return false;
    w->pcm = std::make_shared<QByteArray>(data);
    w->ch = fm.nChannels; w->bits = fm.nBitsPerSample; w->rate = fm.lSamplesPerSec;
    return true;
}
/* a measure of the command track or of the signpost track into the segment's list (as dmcompos reads a template back,
   04fa546d: a signpost on a measure of its own takes the groove level before it, 62 at the start) */
static void dm_cmd_put(DmSegData *d, const DmcItem &it, bool cmd)
{
    size_t i = 0;
    for (; i < d->cmds.size() && d->cmds[i].meas < it.meas; i++) {}
    if (i < d->cmds.size() && d->cmds[i].meas == it.meas) {
        DmcItem &q = d->cmds[i];
        if (cmd) { q.cmd = it.cmd; q.groove = it.groove; q.b4 = it.b4; q.b5 = it.b5; } else q.sp = it.sp;
        return;
    }
    DmcItem n = it;
    if (!cmd) {
        n.groove = 62;
        for (size_t k = i; k-- > 0;) if (d->cmds[k].groove) { n.groove = d->cmds[k].groove; break; }
    }
    d->cmds.insert(d->cmds.begin() + (long)i, n);
}
/* the command of the command track at a time of the segment: the entry in force (the first before it) - its command
   in its own measure, 0 after -, its groove level (0: the level before it, 62 at the start; dmstyle's GetParam) */
static bool dm_cmd_at(const DmSegData &d, vb_i32 t, vb_i32 *until, vb_u8 *cmd, vb_u8 *groove)
{
    *until = 0;
    if (!d.hasCmds) return false;
    const DmcItem *cur = nullptr;
    int g = 62;
    for (const DmcItem &it : d.cmds) {
        if (!it.cmd && !it.groove) continue;
        vb_i32 mt = (vb_i32)it.meas * d.cmdMlen;
        if (mt <= t || !cur) { cur = &it; if (it.groove) g = it.groove; }
        else { *until = mt - t; break; }
    }
    if (!cur) return false;
    *cmd = t < ((vb_i32)cur->meas + 1) * d.cmdMlen ? cur->cmd : 0;   /* (an embellishment: its measure only, r_dcomp) */
    *groove = (vb_u8)g;
    return true;
}
static bool dm_read_sgt(const QByteArray &f, const QString &dir, DmSegData *d, QString *styleFile)
{
    if (f.size() < 12 || memcmp(f.constData(), "RIFF", 4) || memcmp(f.constData() + 8, "DMSG", 4)) return false;
    auto all = dm_chunks((const vb_u8 *)f.constData(), (size_t)f.size());
    auto top = dm_chunks(all[0].p, all[0].n);
    d->name = dm_name(top);
    if (const DmChunk *h = dm_find(top, "segh"); h && h->n >= 24) {
        memcpy(&d->repeats, h->p, 4); memcpy(&d->length, h->p + 4, 4); memcpy(&d->start, h->p + 8, 4);
        memcpy(&d->loopStart, h->p + 12, 4); memcpy(&d->loopEnd, h->p + 16, 4); memcpy(&d->resolution, h->p + 20, 4);
    }
    const DmChunk *trkl = dm_find(top, "LIST", "trkl");
    if (!trkl) return true;
    for (const auto &tk : dm_chunks(trkl->p, trkl->n)) {
        if (tk.id != dm_fcc("RIFF") || tk.type != dm_fcc("DMTK")) continue;
        auto in = dm_chunks(tk.p, tk.n);
        for (const auto &c : in) {
            if (c.id == dm_fcc("seqt")) {        /* the sequence track: events (notes with their durations), curves */
                for (const auto &s : dm_chunks(c.p, c.n)) {
                    if (s.id == dm_fcc("evtl") && s.n >= 4) {
                        vb_u32 isz; memcpy(&isz, s.p, 4);
                        if (isz < 17) continue;
                        for (size_t k = 4; k + isz <= s.n; k += isz) {
                            const vb_u8 *q = s.p + k;
                            vb_i32 mt, dur; vb_u32 pch; vb_i16 off;
                            memcpy(&mt, q, 4); memcpy(&dur, q + 4, 4); memcpy(&pch, q + 8, 4); memcpy(&off, q + 12, 2);
                            vb_u8 st = q[14], b1 = q[15], b2 = q[16], ch = (vb_u8)(pch & 15);
                            vb_i32 at = mt + off;
                            if ((st & 0xF0) == 0x90) {
                                d->ev.push_back({ at, (vb_u8)(0x90 | ch), b1, b2 });
                                d->ev.push_back({ at + std::max<vb_i32>(1, dur), (vb_u8)(0x80 | ch), b1, 0 });
                            } else d->ev.push_back({ at, (vb_u8)((st & 0xF0) | ch), b1, b2 });
                        }
                    } else if (s.id == dm_fcc("curl") && s.n >= 4) {
                        vb_u32 isz; memcpy(&isz, s.p, 4);
                        if (isz < 28) continue;
                        for (size_t k = 4; k + isz <= s.n; k += isz) {
                            const vb_u8 *q = s.p + k;
                            vb_i32 mt, dur; vb_u32 pch; vb_i16 off, sv, ev;
                            memcpy(&mt, q, 4); memcpy(&dur, q + 4, 4); memcpy(&pch, q + 12, 4); memcpy(&off, q + 16, 2);
                            memcpy(&sv, q + 18, 2); memcpy(&ev, q + 20, 2);
                            vb_u8 type = q[24], cc = q[26], ch = (vb_u8)(pch & 15);
                            vb_i32 at = mt + off;
                            int steps = dur > 0 ? std::min<int>(16, dur / 48 + 1) : 0;
                            for (int j = 0; j <= steps; j++) {      /* the curve in steps */
                                vb_i32 v = steps ? sv + (ev - sv) * j / steps : ev;
                                vb_i32 t = at + (steps ? dur * j / steps : 0);
                                if (type == 3) { int b = std::max(0, std::min(16383, (int)v)); d->ev.push_back({ t, (vb_u8)(0xE0 | ch), (vb_u8)(b & 0x7F), (vb_u8)(b >> 7) }); }
                                else if (type == 4) d->ev.push_back({ t, (vb_u8)(0xB0 | ch), cc, (vb_u8)std::max(0, std::min(127, (int)v)) });
                                else if (type == 5) d->ev.push_back({ t, (vb_u8)(0xD0 | ch), (vb_u8)std::max(0, std::min(127, (int)v)), 0 });
                            }
                        }
                    }
                }
            } else if (c.id == dm_fcc("tetr") && c.n >= 4) {   /* the tempo track */
                vb_u32 isz; memcpy(&isz, c.p, 4);
                for (size_t k = 4; isz >= 12 && k + isz <= c.n; k += isz) {
                    vb_i32 mt; double bpm;
                    memcpy(&mt, c.p + k, 4); memcpy(&bpm, c.p + k + (isz >= 16 ? 8 : 4), 8);
                    if (bpm > 0 && bpm < 1000) d->tempo.push_back({ mt, bpm });
                }
            } else if (c.id == dm_fcc("LIST") && c.type == dm_fcc("cord")) {   /* the chord track */
                auto ci = dm_chunks(c.p, c.n);
                vb_u32 scale = 0xAB5AB5; int sroot = 0;
                if (const DmChunk *h = dm_find(ci, "crdh"); h && h->n >= 4) {
                    vb_u32 v; memcpy(&v, h->p, 4);
                    if (v & 0xFFFFFF) scale = v & 0xFFFFFF;
                    sroot = (int)((v >> 24) % 24);
                    d->chordKey = v; d->hasChordKey = true;
                }
                for (const auto &b : ci) {
                    if (b.id != dm_fcc("crdb") || b.n < 8) continue;
                    vb_u32 csz; memcpy(&csz, b.p, 4);
                    if (csz < 40 || 4 + (size_t)csz + 8 > b.n) continue;
                    DmChord C;
                    memcpy(&C.mt, b.p + 4 + 32, 4);
                    C.scale = scale; C.scaleRoot = sroot;
                    vb_u32 nsub, ssz; memcpy(&nsub, b.p + 4 + csz, 4); memcpy(&ssz, b.p + 8 + csz, 4);
                    if (nsub && ssz >= 18 && 12 + (size_t)csz + ssz <= b.n) {
                        const vb_u8 *q = b.p + 12 + csz;
                        vb_u32 sp; memcpy(&C.chord, q, 4); memcpy(&sp, q + 4, 4);
                        if (sp & 0xFFF) C.scale = sp & 0xFFFFFF;
                        C.chordRoot = q[16] % 24; C.scaleRoot = q[17] % 24;
                    }
                    if (!(C.chord & 0xFFFFFF)) C.chord = 0x891;
                    d->chords.push_back(C);
                }
                std::stable_sort(d->chords.begin(), d->chords.end(), [](const DmChord &a, const DmChord &b) { return a.mt < b.mt; });
            } else if (c.id == dm_fcc("cmnd") && c.n >= 4) {   /* the command track (DMUS_IO_COMMAND) */
                vb_u32 isz; memcpy(&isz, c.p, 4);
                for (size_t k = 4; isz >= 12 && k + isz <= c.n; k += isz) {
                    DmcItem it; vb_u16 m; memcpy(&m, c.p + k + 4, 2);
                    it.meas = (int16_t)m; it.cmd = c.p[k + 7]; it.groove = c.p[k + 8]; it.b4 = c.p[k + 9]; it.b5 = c.p[k + 10];
                    dm_cmd_put(d, it, true);
                }
                d->hasCmds = true;
            } else if (c.id == dm_fcc("sgnp") && c.n >= 4) {   /* the signpost track (DMUS_IO_SIGNPOST) */
                vb_u32 isz; memcpy(&isz, c.p, 4);
                for (size_t k = 4; isz >= 10 && k + isz <= c.n; k += isz) {
                    DmcItem it; vb_u16 m; memcpy(&it.sp, c.p + k + 4, 4); memcpy(&m, c.p + k + 8, 2);
                    it.meas = (int16_t)m;
                    dm_cmd_put(d, it, false);
                }
                d->hasSigns = true;
            } else if (c.id == dm_fcc("tims") && c.n >= 4) {   /* the time signature track */
                vb_u32 isz; memcpy(&isz, c.p, 4);
                if (isz >= 8 && c.n >= 4 + isz) { d->tsBeats = c.p[8]; d->tsBeat = c.p[9]; vb_u16 g; memcpy(&g, c.p + 10, 2); d->tsGrids = g ? g : 4; d->hasTs = true; }
            } else if (c.id == dm_fcc("RIFF") && c.type == dm_fcc("DMBT")) {   /* the band track */
                auto bt = dm_chunks(c.p, c.n);
                const DmChunk *lbdl = dm_find(bt, "LIST", "lbdl");
                if (!lbdl) continue;
                for (const auto &lb : dm_chunks(lbdl->p, lbdl->n)) {
                    if (lb.id != dm_fcc("LIST") || lb.type != dm_fcc("lbnd")) continue;
                    auto bi = dm_chunks(lb.p, lb.n);
                    vb_i32 at = 0;
                    if (const DmChunk *h = dm_find(bi, "bdih"); h && h->n >= 4) memcpy(&at, h->p, 4);
                    if (const DmChunk *h = dm_find(bi, "bd2h"); h && h->n >= 8) memcpy(&at, h->p + 4, 4);
                    if (const DmChunk *b = dm_find(bi, "RIFF", "DMBD")) {
                        dm_read_band(*b, std::max<vb_i32>(0, at), &d->ev);
                        for (const QString &f : dm_band_dls(*b)) {   /* (the collections of its instruments) */
                            QString path = dm_resolve(dir, f);
                            if (!path.isEmpty() && !d->dls.contains(path)) d->dls.push_back(path);
                        }
                    }
                }
            } else if (c.id == dm_fcc("LIST") && c.type == dm_fcc("wavt")) {   /* the wave track (DirectX 8) */
                for (const auto &wp : dm_chunks(c.p, c.n)) {
                    if (wp.id != dm_fcc("LIST") || wp.type != dm_fcc("wavp")) continue;
                    vb_i32 pvol = 0;
                    auto pi = dm_chunks(wp.p, wp.n);
                    if (const DmChunk *h = dm_find(pi, "waph"); h && h->n >= 4) memcpy(&pvol, h->p, 4);
                    const DmChunk *wavi = dm_find(pi, "LIST", "wavi");
                    if (!wavi) continue;
                    for (const auto &wv : dm_chunks(wavi->p, wavi->n)) {
                        if (wv.id != dm_fcc("LIST") || wv.type != dm_fcc("wave")) continue;
                        auto wi = dm_chunks(wv.p, wv.n);
                        DmWave W;
                        if (const DmChunk *h = dm_find(wi, "waih"); h && h->n >= 16) {
                            vb_i64 rt; memcpy(&W.vol, h->p, 4); memcpy(&rt, h->p + 12, 8);
                            W.mt = (vb_i32)rt;
                            W.vol += pvol;
                        }
                        if (const DmChunk *r = dm_find(wi, "LIST", "DMRF")) {
                            QString path = dm_resolve(dir, dm_ref_file(*r));
                            if (!path.isEmpty() && dm_read_wave_file(path, &W)) d->waves.push_back(W);
                        }
                    }
                }
            } else if (c.id == dm_fcc("LIST") && c.type == dm_fcc("sttr")) {   /* the style track: its style */
                for (const auto &sf : dm_chunks(c.p, c.n)) {
                    if (sf.id != dm_fcc("LIST") || sf.type != dm_fcc("strf")) continue;
                    auto in2 = dm_chunks(sf.p, sf.n);
                    if (const DmChunk *r = dm_find(in2, "LIST", "DMRF")) {
                        QString path = dm_resolve(dir, dm_ref_file(*r));
                        if (!path.isEmpty() && styleFile->isEmpty()) *styleFile = path;
                    }
                }
            }
        }
    }
    std::stable_sort(d->tempo.begin(), d->tempo.end(), [](const DmTempoPt &a, const DmTempoPt &b) { return a.mt < b.mt; });
    d->sort();
    return true;
}
/* a segment of a file: MIDI, DirectMusic (.sgt), WAV (DirectX 8); the style a segment of styles names */
static bool dm_load_segment_bytes(const QByteArray &b, const QString &dir, DmSegData *d, QString *styleFile)
{
    if (b.startsWith("MThd")) return dm_read_smf(b, d);
    if (b.size() >= 20 && b.startsWith("RIFF") && !memcmp(b.constData() + 8, "RMID", 4)) {   /* a MIDI file in RIFF */
        int i = b.indexOf("MThd");
        return i > 0 && dm_read_smf(b.mid(i), d);
    }
    if (b.size() >= 12 && b.startsWith("RIFF") && !memcmp(b.constData() + 8, "DMSG", 4))
        return dm_read_sgt(b, dir, d, styleFile);
    if (b.size() >= 12 && b.startsWith("RIFF") && !memcmp(b.constData() + 8, "WAVE", 4)) {
        DmWave W;
        if (!dm_read_wave_bytes(b, &W)) return false;
        W.mt = 0;
        d->length = 1;                           /* (dx8vb: a segment of a wave is 1 long, the wave plays on: rd39) */
        d->waves.push_back(W);
        return true;
    }
    return false;
}
static bool dm_load_segment(const QString &path, DmSegData *d, QString *styleFile)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    return dm_load_segment_bytes(f.readAll(), QFileInfo(path).absolutePath(), d, styleFile);
}
/* the data of a resource of the program of one of the types (LoadSegmentFromResource ...: "DMSTYLE" ...) */
static QByteArray dm_res(vb_wchar *name, std::initializer_list<const char *> types)
{
    QByteArray out;
    for (const char *t : types) {
        vb_i32 mk = vb_mark();
        vbvar v = vb_loadresdata(vb_v_s(vs(dx_str(name))), vb_v_s(vs(t)));
        if (!vb_errpend && (v.vt & VT_ARRAY) && v.u.a && v.u.a->data) out = QByteArray(v.u.a->data, v.u.a->n * v.u.a->esz);
        if (vb_errpend) vb_err_clear_pending();
        vb_release(mk);
        if (!out.isEmpty()) break;
    }
    if (out.isEmpty() && getenv("VBRT_TRACE")) fprintf(stderr, "dmusic: no resource %s\n", dx_str(name).toUtf8().constData());
    return out;
}

/* ---------------------------------------------------------------- the synthesizer */
struct DmSynth {
    void *lib = nullptr, *settings = nullptr, *synth = nullptr;
    bool tried = false, ok = false;
    void *(*new_settings)() = nullptr;
    int (*setnum)(void *, const char *, double) = nullptr;
    int (*setint)(void *, const char *, int) = nullptr;
    void *(*new_synth)(void *) = nullptr;
    int (*sfload)(void *, const char *, int) = nullptr;
    int (*noteon)(void *, int, int, int) = nullptr;
    int (*noteoff)(void *, int, int) = nullptr;
    int (*cc)(void *, int, int, int) = nullptr;
    int (*prog)(void *, int, int) = nullptr;
    int (*bend)(void *, int, int) = nullptr;
    int (*press)(void *, int, int) = nullptr;
    int (*write_float)(void *, int, void *, int, int, void *, int, int) = nullptr;
    int (*reset)(void *) = nullptr;
    int (*bank)(void *, int, int) = nullptr;
    void *(*set_log)(int, void *, void *) = nullptr;
#ifdef _WIN32
    HMIDIOUT mo = nullptr;
#endif
};
static DmSynth dm_synth;
static QString dm_soundfont()
{
    QByteArray e = qgetenv("LINBASIC_SOUNDFONT");
    if (!e.isEmpty() && QFileInfo::exists(QString::fromLocal8Bit(e))) return QString::fromLocal8Bit(e);
    static const char *const sf[] = { "/usr/share/sounds/sf2/FluidR3_GM.sf2", "/usr/share/sounds/sf2/default-GM.sf2",
                                      "/usr/share/soundfonts/default.sf2", "/usr/share/soundfonts/FluidR3_GM.sf2",
                                      "/usr/share/sounds/sf2/TimGM6mb.sf2", "/usr/share/soundfonts/freepats-general-midi.sf2" };
    for (const char *p : sf) if (QFileInfo::exists(p)) return p;
    QString app = QCoreApplication::applicationDirPath();   /* (beside the program: a SoundFont of the user's) */
    for (const QString &n : QDir(app).entryList(QStringList() << "*.sf2", QDir::Files)) return QDir(app).filePath(n);
    return QString();
}
static void dm_synth_open()
{
    DmSynth &S = dm_synth;
    if (S.tried) return;
    S.tried = true;
    if (qgetenv("LINBASIC_DX_SOUND") == "none") return;   /* (no sound: the times only) */
    QString sf = dm_soundfont();
#ifdef _WIN32
    HMODULE h = LoadLibraryA("libfluidsynth-3.dll");
    if (!h) h = LoadLibraryA("libfluidsynth-2.dll");
    if (!h || sf.isEmpty()) {                   /* the MIDI mapper */
        if (midiOutOpen(&S.mo, MIDI_MAPPER, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) S.ok = true;
        return;
    }
    auto sym = [&](const char *n) { return (void *)GetProcAddress(h, n); };
#else
    if (sf.isEmpty()) return;
    void *h = dlopen("libfluidsynth.so.3", RTLD_NOW);
    if (!h) h = dlopen("libfluidsynth.so.2", RTLD_NOW);
    if (!h) h = dlopen("libfluidsynth.so", RTLD_NOW);
    if (!h) return;
    auto sym = [&](const char *n) { return dlsym(h, n); };
#endif
    S.lib = (void *)h;
    S.new_settings = (decltype(S.new_settings))sym("new_fluid_settings");
    S.setnum = (decltype(S.setnum))sym("fluid_settings_setnum");
    S.setint = (decltype(S.setint))sym("fluid_settings_setint");
    S.new_synth = (decltype(S.new_synth))sym("new_fluid_synth");
    S.sfload = (decltype(S.sfload))sym("fluid_synth_sfload");
    S.noteon = (decltype(S.noteon))sym("fluid_synth_noteon");
    S.noteoff = (decltype(S.noteoff))sym("fluid_synth_noteoff");
    S.cc = (decltype(S.cc))sym("fluid_synth_cc");
    S.prog = (decltype(S.prog))sym("fluid_synth_program_change");
    S.bend = (decltype(S.bend))sym("fluid_synth_pitch_bend");
    S.press = (decltype(S.press))sym("fluid_synth_channel_pressure");
    S.write_float = (decltype(S.write_float))sym("fluid_synth_write_float");
    S.reset = (decltype(S.reset))sym("fluid_synth_system_reset");
    S.bank = (decltype(S.bank))sym("fluid_synth_bank_select");
    S.set_log = (decltype(S.set_log))sym("fluid_set_log_function");
    if (!S.new_settings || !S.setnum || !S.new_synth || !S.sfload || !S.noteon || !S.noteoff || !S.cc || !S.prog || !S.write_float) return;
    if (S.set_log) for (int lv = 0; lv < 5; lv++) S.set_log(lv, nullptr, nullptr);   /* (quiet) */
    S.settings = S.new_settings();
    if (!S.settings) return;
    S.setnum(S.settings, "synth.sample-rate", DX_OUT_RATE);
    S.setnum(S.settings, "synth.gain", 0.6);
    if (S.setint) S.setint(S.settings, "synth.cpu-cores", 1);
    S.synth = S.new_synth(S.settings);
    if (!S.synth) return;
    QByteArray p = sf.toLocal8Bit();
    if (S.sfload(S.synth, p.constData(), 1) < 0) return;
    S.ok = true;
}
/* a DLS collection into the synthesizer (FluidSynth reads DLS with libinstpatch): its instruments over the SoundFont's,
   for the programs and banks of the bands (once a file; not on Windows' MIDI mapper) */
static std::set<QString> dm_dls_loaded;
static void dm_dls_load(const QString &path)
{
    if (path.isEmpty() || dm_dls_loaded.count(path)) return;
    dm_synth_open();
    DmSynth &S = dm_synth;
    if (!S.ok || !S.synth || !S.sfload) return;
    dm_dls_loaded.insert(path);
    QByteArray p = QFile::encodeName(path);
    QMutexLocker lk(&dx_mixer.m);
    if (S.sfload(S.synth, p.constData(), 1) < 0 && getenv("VBRT_TRACE")) fprintf(stderr, "dmusic: DLS not loaded: %s\n", p.constData());
}
static void dm_midi(vb_u8 st, vb_u8 d1, vb_u8 d2)
{
    DmSynth &S = dm_synth;
    if (!S.ok) return;
#ifdef _WIN32
    if (S.mo) { midiOutShortMsg(S.mo, (DWORD)(st | d1 << 8 | d2 << 16)); return; }
#endif
    int ch = st & 15;
    switch (st & 0xF0) {
    case 0x80: S.noteoff(S.synth, ch, d1); break;
    case 0x90: if (d2) S.noteon(S.synth, ch, d1, d2); else S.noteoff(S.synth, ch, d1); break;
    case 0xB0: S.cc(S.synth, ch, d1, d2); break;
    case 0xC0: S.prog(S.synth, ch, d1); break;
    case 0xD0: if (S.press) S.press(S.synth, ch, d1); break;
    case 0xE0: if (S.bend) S.bend(S.synth, ch, d1 | d2 << 7); break;
    }
}
static void dm_all_off()
{
    for (int c = 0; c < 16; c++) { dm_midi((vb_u8)(0xB0 | c), 123, 0); dm_midi((vb_u8)(0xB0 | c), 120, 0); }
}

/* ---------------------------------------------------------------- the performance */
static QElapsedTimer dm_clk;
static double dm_now_ms() { if (!dm_clk.isValid()) dm_clk.start(); return dm_clk.nsecsElapsed() / 1e6 + 1000.0; }
struct DmVoice { std::shared_ptr<QByteArray> pcm; int ch, bits, rate; double pos = 0; float gain = 1; const void *play = nullptr; void *path = nullptr; const void *seg = nullptr; };
/* the volume and the 3D of an audio path of DirectX 8 (dx8_music.inc; nullptr: the default one) */
static void (*dm_path_gain)(void *path, float *gl, float *gr) = nullptr;
struct DmPlay {
    std::shared_ptr<DmSegData> d;
    vb_i32 length, repeats, startPoint, loopStart, loopEnd;
    vb_i32 startMt;                              /* the music time of the performance it starts at */
    vb_i32 curStart = 0, curFrom = 0, curEnd = 0, pos = 0;   /* this pass: from curFrom of the segment at curStart */
    int loops = 0;
    bool primary = true, started = false, almost = false, done = false, control = false;
    bool tempoOn = true;
    dxif *seg = nullptr;                         /* (a reference) */
    void *path = nullptr;                        /* the audio path of DirectX 8 (dx8_music.inc) */
    std::set<std::pair<int, int>> on;            /* the notes on: channel, key */
    size_t wi = 0;                               /* the next wave */
    ~DmPlay() { dx_drop(&seg); }
};
struct DmNotif { vb_i32 type, opt, mt, ct, f1, f2; double at; std::shared_ptr<DmPlay> play; };
struct DmPerf : DxImpl {
    bool init = false;
    bool volSet = false, tempoSet = false, grooveSet = false, autoDl = false;
    vb_i32 vol = 0, prep = 1000, bump = 50; float mtempo = 1; vb_i16 groove = 0;
    double anchorMs = 0; double mtAnchor = 0; double bpm = 120;   /* the music time: mtAnchor at anchorMs, bpm since */
    std::vector<std::shared_ptr<DmPlay>> plays;
    std::set<int> notify;
    vb_i32 hEvent = 0;
    std::deque<DmNotif> notes;
    bool music = false;
    int transpose[16] = {};
    std::vector<DmEv> pending;                   /* the messages sent (Send*PMSG) and their note offs, by time */
    std::vector<DmVoice> voices;                 /* the waves that play */
    bool dx8 = false;
    ~DmPerf() override;
    double rate() const { return bpm * mtempo * DM_PPQ / 60000.0; }   /* music time a millisecond */
    double mt_at(double ms) const { return mtAnchor + (ms - anchorMs) * rate(); }
    double ms_at(double mt) const { return anchorMs + (mt - mtAnchor) / rate(); }
    void reanchor(double ms) { mtAnchor = mt_at(ms); anchorMs = ms; }
};
static std::vector<DmPerf *> dm_perfs;            /* (under dx_mixer.m) */
static void dm_music_mix(float *out, int n);
DmPerf::~DmPerf()
{
    QMutexLocker lk(&dx_mixer.m);
    dm_perfs.erase(std::remove(dm_perfs.begin(), dm_perfs.end(), this), dm_perfs.end());
}
static DmPerf *dm_perf(dxif *p) { return dx_impl<DmPerf>(p); }
struct DmState : DxImpl { std::shared_ptr<DmPlay> p; };
static dxif *dm_state_new(const std::shared_ptr<DmPlay> &p, bool dx8);
static void dm_note(DmPerf *P, int type, int opt, vb_i32 mt, const std::shared_ptr<DmPlay> &play = nullptr)
{
    if (!P->notify.count(type)) return;
    double now = dm_now_ms();
    P->notes.push_back({ type, opt, mt, (vb_i32)P->ms_at(mt), 0, 0, now, play });
    if (P->hEvent) dx_notify_post(P->hEvent);
}
static void dm_release(DmPlay *p)
{
    for (const auto &k : p->on) dm_midi((vb_u8)(0x80 | k.first), (vb_u8)k.second, 0);
    p->on.clear();
}
/* the end of a play: SEGEND (or SEGABORT), MUSICSTOPPED when nothing plays */
static void dm_finish(DmPerf *P, const std::shared_ptr<DmPlay> &p, bool abort, vb_i32 mt)
{
    if (p->done) return;
    p->done = true;
    dm_release(p.get());
    if (abort)                                   /* (stopped: its waves too; at its end they play on) */
        P->voices.erase(std::remove_if(P->voices.begin(), P->voices.end(), [&](const DmVoice &v) { return v.play == p.get(); }), P->voices.end());
    for (auto &v : P->voices) if (v.play == p.get()) v.play = nullptr;
    if (p->started) dm_note(P, 5, abort ? 4 : 1, mt, p);
    bool any = false;
    for (auto &q : P->plays) if (q != p && !q->done && q->started) any = true;   /* (one queued: the music stops between, rd37) */
    if (!any && P->music) { P->music = false; dm_note(P, 4, 1, mt); }
}
/* the events of a play from its position up to the segment time 'to' */
static void dm_dispatch(DmPerf *P, DmPlay *p, vb_i32 to, vb_i32 perfMt)
{
    const DmSegData &d = *p->d;
    auto lo = std::lower_bound(d.ev.begin(), d.ev.end(), p->pos, [](const DmEv &e, vb_i32 t) { return e.mt < t; });
    for (auto it = lo; it != d.ev.end() && it->mt < to; ++it) {
        if (it->mt >= p->curEnd) break;
        vb_u8 st = it->st, d1 = it->d1;
        int ch = st & 15, k = st & 0xF0;
        if ((k == 0x90 || k == 0x80) && ch != 9) d1 = (vb_u8)std::max(0, std::min(127, d1 + P->transpose[ch]));
        if (k == 0x90 && it->d2) p->on.insert({ ch, d1 });
        if (k == 0x80 || (k == 0x90 && !it->d2)) p->on.erase({ ch, d1 });
        dm_midi(st, d1, it->d2);
    }
    /* the waves (DirectX 8) */
    for (size_t w = 0; w < d.waves.size(); w++) {
        const DmWave &W = d.waves[w];
        if (W.mt >= p->pos && W.mt < to && W.mt < p->curEnd) {
            DmVoice v; v.pcm = W.pcm; v.ch = W.ch; v.bits = W.bits; v.rate = W.rate; v.gain = dx_db(W.vol); v.play = p; v.path = p->path;
            v.seg = dx_impl<DmSeg>(p->seg);
            P->voices.push_back(v);
        }
    }
    (void)perfMt;
    p->pos = to;
}
/* the tempo of a primary segment at a time of it: the performance from there */
static void dm_tempo_from(DmPerf *P, DmPlay *p, vb_i32 segMt, double ms)
{
    if (!p->primary || !p->tempoOn || p->d->tempo.empty()) return;
    double t = p->d->tempo_at(segMt);
    if (t != P->bpm) { P->reanchor(ms); P->bpm = t; }
}
/* the performance up to now: plays that start, events, loops, ends; the messages sent */
static void dm_run(DmPerf *P, double now)
{
    if (!P->init) return;
    for (int guard = 0; guard < 64; guard++) {
        bool again = false;
        auto plays = P->plays;
        for (auto &sp : plays) {
            DmPlay *p = sp.get();
            if (p->done) continue;
            double mtNow = P->mt_at(now);
            if (!p->started) {
                if (mtNow < p->startMt) continue;
                p->started = true;
                if (p->primary)                  /* a new primary segment: the one before it ends */
                    for (auto &q : P->plays) if (q != sp && q->primary && !q->done && q->started) dm_finish(P, q, true, p->startMt);
                if (!P->music) { P->music = true; dm_note(P, 4, 0, p->startMt); }
                dm_note(P, 5, 0, p->startMt, sp);
                p->curStart = p->startMt; p->curFrom = p->startPoint; p->pos = p->startPoint;
                bool loop = p->loopEnd > p->loopStart && p->loopEnd > 0;
                p->curEnd = p->repeats > 0 && loop ? std::min(p->loopEnd, p->length) : p->length;
                if (p->curEnd <= p->curFrom) p->curEnd = p->length;
                dm_tempo_from(P, p, p->startPoint, P->ms_at(p->startMt));
            }
            for (int k = 0; k < 1000 && !p->done; k++) {
                vb_i32 local = p->curFrom + (vb_i32)(P->mt_at(now) - p->curStart);
                /* a tempo change of the segment within: up to it, the new tempo, then on */
                if (p->primary && p->tempoOn)
                    for (const auto &tp : p->d->tempo)
                        if (tp.mt > p->pos && tp.mt <= std::min(local, p->curEnd) && tp.bpm != P->bpm) {
                            double ms = P->ms_at(p->curStart + (tp.mt - p->curFrom));
                            dm_dispatch(P, p, tp.mt, 0);
                            P->reanchor(ms); P->bpm = tp.bpm;
                            again = true;
                            break;
                        }
                if (again) break;
                bool last = p->loops >= p->repeats;
                vb_i32 almost = std::max(p->curFrom, p->curEnd - (vb_i32)(P->prep * P->rate()));   /* (the prepare time before the end: rd37) */
                if (last && !p->almost && local >= almost) { p->almost = true; dm_note(P, 5, 2, p->curStart + (almost - p->curFrom), sp); }
                if (local < p->curEnd) { dm_dispatch(P, p, local + 1, 0); break; }
                dm_dispatch(P, p, p->curEnd, 0);
                vb_i32 endMt = p->curStart + (p->curEnd - p->curFrom);
                if (!last) {                     /* a repeat: from the loop start (or the start) again */
                    p->loops++;
                    dm_release(p);
                    dm_note(P, 5, 3, endMt, sp);
                    bool loop = p->loopEnd > p->loopStart && p->loopEnd > 0;
                    p->curStart = endMt;
                    p->curFrom = loop ? p->loopStart : 0;
                    p->pos = p->curFrom;
                    p->curEnd = p->loops < p->repeats && loop ? std::min(p->loopEnd, p->length) : p->length;
                    if (p->curEnd <= p->curFrom) p->curEnd = p->length;
                    if (p->curEnd <= p->curFrom) { dm_finish(P, sp, false, endMt); break; }
                    continue;
                }
                dm_finish(P, sp, false, endMt);
            }
            if (again) break;
        }
        if (!again) break;
    }
    P->plays.erase(std::remove_if(P->plays.begin(), P->plays.end(), [](const std::shared_ptr<DmPlay> &p) { return p->done; }), P->plays.end());
    /* the messages sent, at their times */
    double mtNow = P->mt_at(now);
    std::stable_sort(P->pending.begin(), P->pending.end(), [](const DmEv &a, const DmEv &b) { return a.mt < b.mt; });
    size_t k = 0;
    for (; k < P->pending.size() && P->pending[k].mt <= mtNow; k++) dm_midi(P->pending[k].st, P->pending[k].d1, P->pending[k].d2);
    P->pending.erase(P->pending.begin(), P->pending.begin() + (long)k);
}
/* the mixer (dx_mix, under its lock): the performances run, the synthesizer and the waves into the output */
/* the effects of the buffer of a path (SetFX of DirectSound 8, dx8_fx.inc): n 0 asks whether it has any */
static bool (*dm_path_fx)(void *path, float *x, int n) = nullptr;
static void dm_music_mix(float *out, int n)
{
    if (dm_perfs.empty()) return;
    std::vector<std::pair<void *, std::vector<float>>> side;   /* (the paths with effects: their sound apart) */
    auto dest = [&](void *path) -> float * {
        if (!dm_path_fx || !dm_path_fx(path, nullptr, 0)) return out;
        for (auto &s : side) if (s.first == path) return s.second.data();
        side.emplace_back(path, std::vector<float>(2 * (size_t)n, 0.0f));
        return side.back().second.data();
    };
    double now = dm_now_ms();
    float gain = 1;
    bool any = false;
    for (DmPerf *P : dm_perfs) {
        dm_run(P, now);
        if (P->init) { any = true; gain = P->volSet ? dx_db(P->vol) : 1; }
        for (auto &v : P->voices) {              /* the waves */
            int align = std::max(1, v.ch * v.bits / 8);
            vb_i64 frames = v.pcm->size() / align;
            double step = (double)v.rate / DX_OUT_RATE;
            float gl = v.gain * (P->volSet ? dx_db(P->vol) : 1), gr = gl;
            if (dm_path_gain) dm_path_gain(v.path, &gl, &gr);
            const vb_u8 *d = (const vb_u8 *)v.pcm->constData();
            float *o = dest(v.path);
            for (int i = 0; i < n && (vb_i64)v.pos < frames; i++) {
                vb_i64 f = (vb_i64)v.pos;
                auto smp = [&](int c) -> float {
                    const vb_u8 *q = d + f * align + (v.ch > 1 ? c : 0) * (v.bits / 8);
                    return v.bits == 8 ? (q[0] - 128) / 128.0f : (vb_i16)(q[0] | q[1] << 8) / 32768.0f;
                };
                o[2 * i] += smp(0) * gl; o[2 * i + 1] += smp(1) * gr;
                v.pos += step;
            }
        }
        P->voices.erase(std::remove_if(P->voices.begin(), P->voices.end(), [](const DmVoice &v) {
            return (vb_i64)v.pos >= v.pcm->size() / std::max(1, v.ch * v.bits / 8); }), P->voices.end());
    }
    DmSynth &S = dm_synth;
    if (any && S.ok && S.synth) {
        std::vector<float> l((size_t)n), r((size_t)n);
        S.write_float(S.synth, n, l.data(), 0, 1, r.data(), 0, 1);
        float gl = gain, gr = gain;
        if (dm_path_gain) dm_path_gain(nullptr, &gl, &gr);   /* (one synthesizer: the default path) */
        float *o = dest(nullptr);
        for (int i = 0; i < n; i++) { o[2 * i] += l[(size_t)i] * gl; o[2 * i + 1] += r[(size_t)i] * gr; }
    }
    for (auto &s : side) {
        dm_path_fx(s.first, s.second.data(), n);
        for (int i = 0; i < 2 * n; i++) out[i] += s.second[(size_t)i];
    }
}

/* ---------------------------------------------------------------- DirectMusicLoader */
struct DmLoader : DxImpl { QString dir; };
static QString dm_dir_of_loader(dxif *loader) { DmLoader *l = dx_impl<DmLoader>(loader); return l ? l->dir : QString(); }
DXM(IDirectX7, DirectMusicLoaderCreate)(dxif *self, dxif **ret) { (void)self; *ret = dx_new("DirectMusicLoader", new DmLoader); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(IDirectX7, DirectMusicComposerCreate)(dxif *self, dxif **ret) { (void)self; *ret = dx_new("DirectMusicComposer", new DmComposer); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM(IDirectX7, DirectMusicPerformanceCreate)(dxif *self, dxif **ret)
{
    (void)self;
    DmPerf *P = new DmPerf;
    *ret = dx_new("DirectMusicPerformance", P);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicLoader, SetSearchDirectory)(dxif *self, vb_wchar *dir)
{
    DmLoader *l = dx_impl<DmLoader>(self);
    if (!l) return DDERR_INVALIDOBJECT;
    l->dir = dx_str(dir);
    return DX_OK;
}
/* the file of a name: as it is, or in the search directory */
static QString dm_path(dxif *loader, vb_wchar *file) { return dm_resolve(dm_dir_of_loader(loader), dx_str(file)); }
static DXHR dm_load_style_file(const QString &path, std::shared_ptr<DmStyleData> *out);
/* a segment of a file (the interface of the version), its style if it is one of styles */
static DXHR dm_segment_of(dxif *loader, vb_wchar *file, const QByteArray *res, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    *ret = nullptr;
    auto d = std::make_shared<DmSegData>();
    QString styleFile;
    if (res) {
        if (res->isEmpty() || !dm_load_segment_bytes(*res, dm_dir_of_loader(loader), d.get(), &styleFile)) return DMUS_E_LOADER_FAILEDOPEN;
    } else {
        QString p = dm_path(loader, file);
        if (p.isEmpty()) return DMUS_E_LOADER_FAILEDOPEN;
        if (!dm_load_segment(p, d.get(), &styleFile)) return DMUS_E_LOADER_FAILEDOPEN;
    }
    std::shared_ptr<DmStyleData> st;
    if (!styleFile.isEmpty() && dm_load_style_file(styleFile, &st) == DX_OK && st) {   /* a segment of a style: its patterns */
        bool notes = false;
        for (const auto &e : d->ev) if ((e.st & 0xF0) == 0x90) { notes = true; break; }
        if (!notes) {
            const DmPattern *pat = nullptr;
            for (const auto &pt : st->patterns) if (!pt.motif) { pat = &pt; break; }
            if (!pat && !st->patterns.empty()) pat = &st->patterns[0];   /* (IMA: patterns only) */
            if (pat) {
                int beatlen = DM_PPQ * 4 / std::max(1, st->beat), mlen = st->beats * beatlen;
                int measures = std::max(1, (d->length + mlen - 1) / mlen);
                if (!st->bands.empty()) for (const auto &e : st->bands[0].second->ev) d->ev.push_back(e);
                dm_pattern_events(*st, *pat, 0, measures, &d->ev, &d->chords);
                d->sort();
            }
        }
        if (d->tempo.empty()) d->tempo.push_back({ 0, st->tempo });
    }
    if (d->name.isEmpty()) d->name = dx_str(file);   /* (GetName: the file as it was given, rd39) */
    DmSeg *s = dm_seg_from(d);
    if (!newobj(iface, s, ret)) return DXE_OUTOFMEMORY;
    return DX_OK;
}
static DXHR dm_segment_of_file(dxif *loader, vb_wchar *file, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{ return dm_segment_of(loader, file, nullptr, iface, ret, newobj); }
static DXHR dm_segment_of_res(dxif *loader, vb_wchar *name, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    QByteArray b = dm_res(name, { "DMSEG", "DMSEGMENT", "SEGMENT", "MIDI", "MID", "RMID", "WAVE" });
    return dm_segment_of(loader, name, &b, iface, ret, newobj);
}
static bool dm_new7(const char *iface, DxImpl *impl, dxif **out) { *out = dm_obj(iface, impl); return *out != nullptr; }
DXM(DirectMusicLoader, LoadSegment)(dxif *self, vb_wchar *filename, dxif **ret) { return dm_segment_of_file(self, filename, "DirectMusicSegment", ret, dm_new7); }
DXM(DirectMusicLoader, LoadSegmentFromResource)(dxif *self, vb_wchar *module, vb_wchar *res, dxif **ret) { (void)module; return dm_segment_of_res(self, res, "DirectMusicSegment", ret, dm_new7); }
static std::map<QString, std::weak_ptr<DmStyleData>> dm_styles;   /* (a style loaded once: the loader's cache) */
static DXHR dm_style_of_bytes(const QByteArray &b, std::shared_ptr<DmStyleData> *out)
{
    auto s = std::make_shared<DmStyleData>();
    if (!dm_read_style(b, s.get())) return DMUS_E_LOADER_FAILEDOPEN;
    *out = s;
    return DX_OK;
}
static DXHR dm_load_style_file(const QString &path, std::shared_ptr<DmStyleData> *out)
{
    auto it = dm_styles.find(path);
    if (it != dm_styles.end()) if (auto s = it->second.lock()) { *out = s; return DX_OK; }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return DMUS_E_LOADER_FAILEDOPEN;
    auto s = std::make_shared<DmStyleData>();
    if (!dm_read_style(f.readAll(), s.get())) return DMUS_E_LOADER_FAILEDOPEN;
    dm_styles[path] = s;
    *out = s;
    return DX_OK;
}
static DXHR dm_style_of_file(dxif *loader, vb_wchar *file, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    *ret = nullptr;
    QString p = dm_path(loader, file);
    if (p.isEmpty()) return DMUS_E_LOADER_FAILEDOPEN;
    std::shared_ptr<DmStyleData> s;
    DXHR hr = dm_load_style_file(p, &s);
    if (hr < 0) return hr;
    DmStyle *o = new DmStyle; o->d = s;
    return newobj(iface, o, ret) ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicLoader, LoadStyle)(dxif *self, vb_wchar *filename, dxif **ret) { return dm_style_of_file(self, filename, "DirectMusicStyle", ret, dm_new7); }
static DXHR dm_style_of_res(vb_wchar *name, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    *ret = nullptr;
    std::shared_ptr<DmStyleData> s;
    QByteArray b = dm_res(name, { "DMSTYLE", "STYLE" });
    DXHR hr = dm_style_of_bytes(b, &s);
    if (hr < 0 && getenv("VBRT_TRACE")) fprintf(stderr, "dmusic: resource %s: %d bytes, not a style\n", dx_str(name).toUtf8().constData(), (int)b.size());
    if (hr < 0) return hr;
    DmStyle *o = new DmStyle; o->d = s;
    return newobj(iface, o, ret) ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicLoader, LoadStyleFromResource)(dxif *self, vb_wchar *m, vb_wchar *r, dxif **ret) { (void)self; (void)m; return dm_style_of_res(r, "DirectMusicStyle", ret, dm_new7); }
static DXHR dm_band_of_file(dxif *loader, vb_wchar *file, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    *ret = nullptr;
    QString p = dm_path(loader, file);
    QFile f(p);
    if (p.isEmpty() || !f.open(QIODevice::ReadOnly)) return DMUS_E_LOADER_FAILEDOPEN;
    QByteArray b = f.readAll();
    if (b.size() < 12 || memcmp(b.constData() + 8, "DMBD", 4)) return DMUS_E_LOADER_FAILEDOPEN;
    auto all = dm_chunks((const vb_u8 *)b.constData(), (size_t)b.size());
    DmBand *o = new DmBand; o->d = std::make_shared<DmSegData>();
    dm_read_band(all[0], 0, &o->d->ev);
    o->d->length = 1;
    return newobj(iface, o, ret) ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicLoader, LoadBand)(dxif *self, vb_wchar *filename, dxif **ret) { return dm_band_of_file(self, filename, "DirectMusicBand", ret, dm_new7); }
static DXHR dm_band_of_res(vb_wchar *name, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    *ret = nullptr;
    QByteArray b = dm_res(name, { "DMBAND", "BAND" });
    if (b.size() < 12 || memcmp(b.constData() + 8, "DMBD", 4)) return DMUS_E_LOADER_FAILEDOPEN;
    auto all = dm_chunks((const vb_u8 *)b.constData(), (size_t)b.size());
    DmBand *o = new DmBand; o->d = std::make_shared<DmSegData>();
    dm_read_band(all[0], 0, &o->d->ev);
    o->d->length = 1;
    return newobj(iface, o, ret) ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicLoader, LoadBandFromResource)(dxif *self, vb_wchar *m, vb_wchar *r, dxif **ret) { (void)self; (void)m; return dm_band_of_res(r, "DirectMusicBand", ret, dm_new7); }
static DXHR dm_coll_of_file(dxif *loader, vb_wchar *file, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    *ret = nullptr;
    QString p = dm_path(loader, file);
    if (p.isEmpty()) return DMUS_E_LOADER_FAILEDOPEN;
    DmCollection *c = new DmCollection; c->file = p;
    return newobj(iface, c, ret) ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicLoader, LoadCollection)(dxif *self, vb_wchar *filename, dxif **ret) { return dm_coll_of_file(self, filename, "DirectMusicCollection", ret, dm_new7); }
static DXHR dm_coll_of_res(vb_wchar *name, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    *ret = nullptr;
    QByteArray b = dm_res(name, { "DMCOLL", "DLS", "COLLECTION" });
    if (b.isEmpty()) return DMUS_E_LOADER_FAILEDOPEN;
    DmCollection *c = new DmCollection;
    QString tmp = QDir::temp().filePath(QString("linbasic-%1-%2.dls").arg(QCoreApplication::applicationPid()).arg(qHash(b)));
    QFile o(tmp);                                /* (a file for the synthesizer) */
    if (o.open(QIODevice::WriteOnly)) { o.write(b); o.close(); c->file = tmp; } else c->file = dx_str(name);
    return newobj(iface, c, ret) ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicLoader, LoadCollectionFromResource)(dxif *self, vb_wchar *m, vb_wchar *r, dxif **ret) { (void)self; (void)m; return dm_coll_of_res(r, "DirectMusicCollection", ret, dm_new7); }
/* a chord map: its scale and the chords of its palette (DMPR: 'pers' DMUS_IO_PERSONALITY, 'chdt' the subchords,
   'chpl' a chord a degree: 'sbcn' the indices of its subchords); IMA's 'REPs': the scale (the chords of its palette
   are not read: the composer makes them of the scale) */
static void dm_read_chordmap(const QByteArray &f, DmChordMap *M)
{
    const vb_u8 *b = (const vb_u8 *)f.constData();
    size_t n = (size_t)f.size();
    if (n >= 12 && !memcmp(b, "RIFF", 4) && !memcmp(b + 8, "DMPR", 4)) {
        auto all = dm_chunks(b, n);
        auto top = dm_chunks(all[0].p, all[0].n);
        const DmChunk *h = dm_find(top, "perh");
        if (!h) h = dm_find(top, "pers");
        if (h && h->n >= 4) {
            vb_u32 v; memcpy(&v, h->p + (h->n >= 44 ? 40 : 0), 4);   /* (DMUS_IO_CHORDMAP: the name, the scale) */
            M->key = v;
            if (v & 0xFFF) { M->scale = (vb_i32)(v & 0xFFFFFF); M->root = (int)((v >> 24) % 24); }
        }
        auto m = std::make_shared<DmcMap>();
        if (dmc_load_map(b, n, *m)) M->map = m;
        struct Sub { vb_u32 chord, scale; int croot, sroot; };
        std::vector<Sub> subs;
        if (const DmChunk *t = dm_find(top, "chdt"); t && t->n >= 2) {
            vb_u16 sz; memcpy(&sz, t->p, 2);
            for (size_t k = 2; sz >= 18 && k + sz <= t->n; k += sz) {
                Sub S; memcpy(&S.chord, t->p + k, 4); memcpy(&S.scale, t->p + k + 4, 4);
                S.croot = t->p[k + 12] % 24; S.sroot = t->p[k + 13] % 24;
                subs.push_back(S);
            }
        }
        if (const DmChunk *pl = dm_find(top, "LIST", "chpl")) {
            for (const auto &cr : dm_chunks(pl->p, pl->n)) {
                if (cr.id != dm_fcc("LIST") || cr.type != dm_fcc("chrd")) continue;
                auto in = dm_chunks(cr.p, cr.n);
                const DmChunk *sb = dm_find(in, "sbcn");
                if (!sb || sb->n < 2) continue;
                vb_u16 i0; memcpy(&i0, sb->p, 2);
                if (i0 >= subs.size()) continue;
                DmChord C;
                C.chord = subs[i0].chord & 0xFFFFFF; C.scale = (subs[i0].scale & 0xFFF) ? subs[i0].scale & 0xFFFFFF : (vb_u32)M->scale;
                C.chordRoot = subs[i0].croot; C.scaleRoot = subs[i0].sroot;
                if (!(C.chord & 0xFFFFFF)) C.chord = 0x91;
                M->palette.push_back(C);
            }
        }
        return;
    }
    int i = f.indexOf("REPs");                   /* (IMA 2.5: the scale after the GUID) */
    if (i >= 0 && i + 32 <= f.size()) {
        vb_u32 v; memcpy(&v, b + i + 28, 4);
        if ((v & 0xFFF) && !(v >> 24)) M->scale = (vb_i32)v;
    }
}
static DXHR dm_chordmap_of_file(dxif *loader, vb_wchar *file, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    *ret = nullptr;
    QString p = dm_path(loader, file);
    if (p.isEmpty()) return DMUS_E_LOADER_FAILEDOPEN;
    DmChordMap *M = new DmChordMap;
    QFile fl(p);
    if (fl.open(QIODevice::ReadOnly)) dm_read_chordmap(fl.readAll(), M);
    return newobj(iface, M, ret) ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicLoader, LoadChordMap)(dxif *self, vb_wchar *filename, dxif **ret) { return dm_chordmap_of_file(self, filename, "DirectMusicChordMap", ret, dm_new7); }
static DXHR dm_chordmap_of_res(vb_wchar *name, const char *iface, dxif **ret, bool (*newobj)(const char *, DxImpl *, dxif **))
{
    *ret = nullptr;
    QByteArray b = dm_res(name, { "DMCHORD", "CHORDMAP" });
    if (b.isEmpty()) return DMUS_E_LOADER_FAILEDOPEN;
    DmChordMap *M = new DmChordMap;
    dm_read_chordmap(b, M);
    return newobj(iface, M, ret) ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicLoader, LoadChordMapFromResource)(dxif *self, vb_wchar *m, vb_wchar *r, dxif **ret) { (void)self; (void)m; return dm_chordmap_of_res(r, "DirectMusicChordMap", ret, dm_new7); }

/* ---------------------------------------------------------------- DirectMusicSegment */
static DmSeg *dm_segp(dxif *p) { return dx_impl<DmSeg>(p); }
#define DMSEG(self) DmSeg *s = dm_segp(self); if (!s) return DDERR_INVALIDOBJECT
static DXHR dm_clone(dxif *self, vb_i32 a, vb_i32 b, const char *iface, dxif **ret)
{
    *ret = nullptr;
    DMSEG(self);
    if (b <= 0 || b > s->length) b = s->length;
    if (a < 0) a = 0;
    auto d = std::make_shared<DmSegData>(*s->d);
    d->ev.clear();
    for (const DmEv &e : s->d->ev) if (e.mt >= a && e.mt < b) d->ev.push_back({ e.mt - a, e.st, e.d1, e.d2 });
    for (auto &t : d->tempo) t.mt = std::max<vb_i32>(0, t.mt - a);
    d->waves.clear();
    for (const DmWave &w : s->d->waves) if (w.mt >= a && w.mt < b) { DmWave x = w; x.mt -= a; d->waves.push_back(x); }
    d->length = std::max<vb_i32>(0, b - a);
    DmSeg *c = dm_seg_from(d);
    c->repeats = s->repeats;
    *ret = dm_obj(iface, c);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicSegment, Clone)(dxif *self, vb_i32 a, vb_i32 b, dxif **ret) { return dm_clone(self, a, b, "DirectMusicSegment", ret); }
DXM(DirectMusicSegment, SetStartPoint)(dxif *self, vb_i32 mt) { DMSEG(self); if (mt < 0 || mt >= std::max<vb_i32>(1, s->length)) return DXE_INVALIDARG; s->start = mt; return DX_OK; }
DXM(DirectMusicSegment, GetStartPoint)(dxif *self, vb_i32 *mt) { DMSEG(self); *mt = s->start; return DX_OK; }
DXM(DirectMusicSegment, SetLoopPoints)(dxif *self, vb_i32 a, vb_i32 b) { DMSEG(self); if (a < 0 || (b && b < a)) return DXE_INVALIDARG; s->loopStart = a; s->loopEnd = b; return DX_OK; }
DXM(DirectMusicSegment, GetLoopPointStart)(dxif *self, vb_i32 *mt) { DMSEG(self); *mt = s->loopStart; return DX_OK; }
DXM(DirectMusicSegment, GetLoopPointEnd)(dxif *self, vb_i32 *mt) { DMSEG(self); *mt = s->loopEnd; return DX_OK; }
DXM(DirectMusicSegment, GetLength)(dxif *self, vb_i32 *mt) { DMSEG(self); *mt = s->length; return DX_OK; }
DXM(DirectMusicSegment, SetLength)(dxif *self, vb_i32 mt) { DMSEG(self); if (mt <= 0) return DXE_INVALIDARG; s->length = mt; return DX_OK; }
DXM(DirectMusicSegment, GetRepeats)(dxif *self, vb_i32 *r) { DMSEG(self); *r = s->repeats; return DX_OK; }
DXM(DirectMusicSegment, SetRepeats)(dxif *self, vb_i32 r) { DMSEG(self); s->repeats = r; return DX_OK; }
DXM(DirectMusicSegment, Download)(dxif *self, dxif *perf) { DMSEG(self); (void)s; return dm_perf(perf) ? DX_OK : DXE_INVALIDARG; }
DXM(DirectMusicSegment, Unload)(dxif *self, dxif *perf) { DMSEG(self); (void)s; return dm_perf(perf) ? DX_OK : DXE_INVALIDARG; }
DXM(DirectMusicSegment, SetAutoDownloadEnable)(dxif *self, vb_i16 b) { DMSEG(self); (void)s; (void)b; return DX_OK; }
DXM(DirectMusicSegment, SetTempoEnable)(dxif *self, vb_i16 b) { DMSEG(self); s->tempoOn = b != 0; return DX_OK; }
DXM(DirectMusicSegment, SetTimeSigEnable)(dxif *self, vb_i16 b) { DMSEG(self); s->tsOn = b != 0; return DX_OK; }
DXM(DirectMusicSegment, SetStandardMidiFile)(dxif *self) { DMSEG(self); s->smf = true; return DX_OK; }
DXM(DirectMusicSegment, ConnectToCollection)(dxif *self, dxif *c)
{
    DMSEG(self);
    DmCollection *k = dx_impl<DmCollection>(c);
    if (!k) return DXE_INVALIDARG;
    if (!s->d->dls.contains(k->file)) s->d->dls.push_back(k->file);   /* (its instruments when it plays) */
    dm_dls_load(k->file);
    return DX_OK;
}

/* ---------------------------------------------------------------- DirectMusicPerformance */
#define DMPERF(self) DmPerf *P = dm_perf(self); if (!P) return DDERR_INVALIDOBJECT
static void dm_perf_init(DmPerf *P, bool dx8)
{
    QMutexLocker lk(&dx_mixer.m);
    if (P->init) return;
    P->init = true; P->dx8 = dx8;
    P->anchorMs = dm_now_ms(); P->mtAnchor = 0; P->bpm = 120;
    if (std::find(dm_perfs.begin(), dm_perfs.end(), P) == dm_perfs.end()) dm_perfs.push_back(P);
    dm_synth_open();
    if (!dx_music_mix) dx_music_mix = dm_music_mix;
    lk.unlock();
    dx_mixer_start();
}
DXM(DirectMusicPerformance, Init)(dxif *self, dxif *ds, vb_i32 hwnd) { (void)ds; (void)hwnd; DMPERF(self); dm_perf_init(P, false); return DX_OK; }
static void dm_closedown(DmPerf *P)
{
    QMutexLocker lk(&dx_mixer.m);
    double now = dm_now_ms();
    vb_i32 mt = (vb_i32)P->mt_at(now);
    for (auto &p : P->plays) if (!p->done) { dm_release(p.get()); p->done = true; }
    (void)mt;
    P->plays.clear(); P->voices.clear(); P->pending.clear();
    P->init = false; P->volSet = P->tempoSet = P->grooveSet = false; P->music = false;
    dm_perfs.erase(std::remove(dm_perfs.begin(), dm_perfs.end(), P), dm_perfs.end());
    if (dm_perfs.empty()) dm_all_off();
}
DXM(DirectMusicPerformance, CloseDown)(dxif *self) { DMPERF(self); dm_closedown(P); return DX_OK; }
/* the music time a segment starts at: now (prepared), at the start given, or at the boundary of the flags */
static vb_i32 dm_start_time(DmPerf *P, vb_i32 flags, vb_i32 start, vb_i32 resolution)
{
    double now = dm_now_ms();
    vb_i32 mt = (vb_i32)std::ceil(P->mt_at(now));
    if (start) {
        vb_i32 t = (flags & DMUS_SEGF_REFTIME) ? (vb_i32)P->mt_at(start) : start;
        if (t > mt) mt = t;
    }
    if (flags & DMUS_SEGF_DEFAULT) flags |= resolution & (DMUS_SEGF_GRID | DMUS_SEGF_BEAT | DMUS_SEGF_MEASURE);
    std::shared_ptr<DmPlay> pri;
    for (auto &p : P->plays) if (p->primary && !p->done) pri = p;
    if ((flags & DMUS_SEGF_QUEUE) && pri) return std::max(mt, pri->startMt + (pri->length - pri->startPoint) * (pri->repeats + 1));
    if (flags & (DMUS_SEGF_MEASURE | DMUS_SEGF_BEAT | DMUS_SEGF_GRID)) {
        int beats = pri ? pri->d->tsBeats : 4, beat = pri ? pri->d->tsBeat : 4, grids = pri ? pri->d->tsGrids : 4;
        vb_i32 beatlen = DM_PPQ * 4 / std::max(1, beat);
        vb_i32 unit = (flags & DMUS_SEGF_MEASURE) ? beatlen * beats : (flags & DMUS_SEGF_BEAT) ? beatlen : std::max<vb_i32>(1, beatlen / std::max(1, grids));
        vb_i32 origin = pri ? pri->startMt : 0;
        vb_i32 k = (mt - origin + unit - 1) / unit;
        mt = origin + k * unit;
    }
    return mt;
}
static DXHR dm_play(DmPerf *P, dxif *seg, vb_i32 flags, vb_i32 start, void *path, std::shared_ptr<DmPlay> *out)
{
    DmSeg *s = dm_segp(seg);
    if (!s) return DXE_INVALIDARG;
    if (!P->init) return DMUS_E_NOT_INIT;
    for (const QString &f : s->d->dls) dm_dls_load(f);   /* (auto download: the collections of its bands) */
    auto p = std::make_shared<DmPlay>();
    p->d = s->d; p->length = std::max<vb_i32>(1, s->length); p->repeats = s->repeats; p->startPoint = s->start;
    p->loopStart = s->loopStart; p->loopEnd = s->loopEnd; p->tempoOn = s->tempoOn;
    p->primary = !(flags & DMUS_SEGF_SECONDARY);
    p->seg = seg; dx_keep(seg);
    p->path = path;
    QMutexLocker lk(&dx_mixer.m);
    p->startMt = dm_start_time(P, flags, start, s->d->resolution);
    P->plays.push_back(p);
    dm_run(P, dm_now_ms());
    *out = p;
    return DX_OK;
}
DXM(DirectMusicPerformance, PlaySegment)(dxif *self, dxif *segment, vb_i32 flags, vb_i32 start, dxif **state)
{
    *state = nullptr;
    DMPERF(self);
    std::shared_ptr<DmPlay> p;
    DXHR hr = dm_play(P, segment, flags, start, nullptr, &p);
    if (hr < 0) return hr;
    *state = dm_state_new(p, false);
    return DX_OK;
}
/* the plays of a segment / a state (both Nothing: all) */
static bool dm_match(const std::shared_ptr<DmPlay> &p, dxif *seg, dxif *state)
{
    if (state) { DmState *s = dx_impl<DmState>(state); return s && s->p == p; }
    if (seg) return dm_segp(p->seg) == dm_segp(seg);
    return true;
}
static void dm_stop(DmPerf *P, dxif *seg, dxif *state)
{
    QMutexLocker lk(&dx_mixer.m);
    double now = dm_now_ms();
    dm_run(P, now);
    vb_i32 mt = (vb_i32)P->mt_at(now);
    auto plays = P->plays;
    for (auto &p : plays) if (!p->done && dm_match(p, seg, state)) dm_finish(P, p, true, mt);
    if (!state) {                                /* (the waves of the segment that play on after its end) */
        const void *sg = seg ? (const void *)dx_impl<DmSeg>(seg) : nullptr;
        P->voices.erase(std::remove_if(P->voices.begin(), P->voices.end(), [&](const DmVoice &v) { return !sg || v.seg == sg; }), P->voices.end());
    }
    P->plays.erase(std::remove_if(P->plays.begin(), P->plays.end(), [](const std::shared_ptr<DmPlay> &p) { return p->done; }), P->plays.end());
    if (!seg && !state) { P->pending.clear(); dm_all_off(); }
}
DXM(DirectMusicPerformance, Stop)(dxif *self, dxif *seg, dxif *state, vb_i32 mt, vb_i32 flags) { (void)mt; (void)flags; DMPERF(self); dm_stop(P, seg, state); return DX_OK; }
static dxif *dm_state_new(const std::shared_ptr<DmPlay> &p, bool dx8)
{
    DmState *s = new DmState; s->p = p;
    return dx8 ? dx8_new("DirectMusicSegmentState8", s) : dx_new("DirectMusicSegmentState", s);
}
static DXHR dm_get_state(DmPerf *P, vb_i32 mt, bool dx8, dxif **ret)
{
    *ret = nullptr;
    QMutexLocker lk(&dx_mixer.m);
    dm_run(P, dm_now_ms());
    for (auto &p : P->plays)
        if (p->primary && !p->done && p->startMt <= mt) { lk.unlock(); *ret = dm_state_new(p, dx8); return DX_OK; }
    return DMUS_E_NOT_FOUND;
}
DXM(DirectMusicPerformance, GetSegmentState)(dxif *self, vb_i32 mt, dxif **ret) { DMPERF(self); return dm_get_state(P, mt, false, ret); }
DXM(DirectMusicPerformance, Invalidate)(dxif *self, vb_i32 mt, vb_i32 flags) { (void)mt; (void)flags; DMPERF(self); (void)P; return DX_OK; }
static bool dm_is_playing(DmPerf *P, dxif *seg, dxif *state)
{
    QMutexLocker lk(&dx_mixer.m);
    dm_run(P, dm_now_ms());
    for (auto &p : P->plays) if (!p->done && dm_match(p, seg, state)) return true;
    return false;
}
DXM(DirectMusicPerformance, IsPlaying)(dxif *self, dxif *seg, dxif *state, vb_i16 *b) { DMPERF(self); *b = dm_is_playing(P, seg, state) ? -1 : 0; return DX_OK; }
DXM(DirectMusicPerformance, AddNotificationType)(dxif *self, vb_i32 t) { DMPERF(self); QMutexLocker lk(&dx_mixer.m); P->notify.insert(t); return DX_OK; }
DXM(DirectMusicPerformance, RemoveNotificationType)(dxif *self, vb_i32 t) { DMPERF(self); QMutexLocker lk(&dx_mixer.m); P->notify.erase(t); return DX_OK; }
DXM(DirectMusicPerformance, SetNotificationHandle)(dxif *self, vb_i32 h) { DMPERF(self); P->hEvent = h; return DX_OK; }
/* the next notification: those older than about 2 seconds are gone (DirectMusic's default 2 s; the VM kept those
   2.1 s old and not those 2.6 s old: VB6 oracle rd37) */
static bool dm_next_note(DmPerf *P, DmNotif *n)
{
    QMutexLocker lk(&dx_mixer.m);
    double now = dm_now_ms();
    dm_run(P, now);
    while (!P->notes.empty() && now - P->notes.front().at > 2300) P->notes.pop_front();
    if (P->notes.empty()) return false;
    *n = P->notes.front();
    P->notes.pop_front();
    return true;
}
DXM(DirectMusicPerformance, GetNotificationPMSG)(dxif *self, DX_DMUS_NOTIFICATION_PMSG *m, vb_i16 *ok)
{
    DMPERF(self);
    DmNotif n;
    *ok = 0;
    if (!dm_next_note(P, &n)) return DX_OK;
    m->lFlags = 0; m->ctTime = n.ct; m->mtTime = n.mt; m->lNotificationType = n.type; m->lNotificationOption = n.opt;
    m->lField1 = n.f1; m->lField2 = n.f2;
    *ok = -1;
    return DX_OK;
}
DXM(DirectMusicPerformance, MusicToClockTime)(dxif *self, vb_i32 mt, vb_i32 *ct) { DMPERF(self); *ct = (vb_i32)std::floor(P->ms_at(mt)); return DX_OK; }
DXM(DirectMusicPerformance, ClockToMusicTime)(dxif *self, vb_i32 ct, vb_i32 *mt) { DMPERF(self); *mt = (vb_i32)std::floor(P->mt_at(ct)); return DX_OK; }
DXM(DirectMusicPerformance, GetMusicTime)(dxif *self, vb_i32 *ret)
{
    DMPERF(self);
    QMutexLocker lk(&dx_mixer.m);
    if (P->init) dm_run(P, dm_now_ms());
    *ret = P->init ? (vb_i32)P->mt_at(dm_now_ms()) : 0;
    return DX_OK;
}
DXM(DirectMusicPerformance, GetClockTime)(dxif *self, vb_i32 *ret) { DMPERF(self); (void)P; *ret = (vb_i32)dm_now_ms(); return DX_OK; }
DXM(DirectMusicPerformance, GetPrepareTime)(dxif *self, vb_i32 *ms) { DMPERF(self); *ms = P->prep; return DX_OK; }
DXM(DirectMusicPerformance, GetBumperLength)(dxif *self, vb_i32 *ms) { DMPERF(self); *ms = P->bump; return DX_OK; }
DXM(DirectMusicPerformance, GetLatencyTime)(dxif *self, vb_i32 *ct) { DMPERF(self); (void)P; *ct = (vb_i32)dm_now_ms() + 50; return DX_OK; }
DXM(DirectMusicPerformance, GetQueueTime)(dxif *self, vb_i32 *ct) { DMPERF(self); (void)P; *ct = (vb_i32)dm_now_ms() + 100; return DX_OK; }
DXM(DirectMusicPerformance, GetResolvedTime)(dxif *self, vb_i32 ct, vb_i32 flags, vb_i32 *ret)
{
    DMPERF(self);
    QMutexLocker lk(&dx_mixer.m);
    vb_i32 mt = dm_start_time(P, flags & ~DMUS_SEGF_REFTIME, (vb_i32)P->mt_at(ct), 0);
    *ret = (vb_i32)std::llround(P->ms_at(mt));
    return DX_OK;
}
DXM(DirectMusicPerformance, SetPrepareTime)(dxif *self, vb_i32 ms) { DMPERF(self); P->prep = ms; return DX_OK; }
DXM(DirectMusicPerformance, SetBumperLength)(dxif *self, vb_i32 ms) { DMPERF(self); P->bump = ms; return DX_OK; }
DXM(DirectMusicPerformance, AdjustTime)(dxif *self, vb_i32 t) { (void)t; DMPERF(self); (void)P; return DX_OK; }
DXM(DirectMusicPerformance, SetMasterAutoDownload)(dxif *self, vb_i16 b) { DMPERF(self); P->autoDl = b != 0; return DX_OK; }
DXM(DirectMusicPerformance, GetMasterAutoDownload)(dxif *self, vb_i16 *b) { DMPERF(self); *b = P->autoDl ? -1 : 0; return DX_OK; }
/* the master tempo, volume, groove: error 5 until set (rd38: GetGlobalParam of a parameter not set) */
DXM(DirectMusicPerformance, SetMasterTempo)(dxif *self, float t)
{
    DMPERF(self);
    QMutexLocker lk(&dx_mixer.m);
    if (t > 0 && t <= 100) { P->reanchor(dm_now_ms()); P->mtempo = t; }
    P->tempoSet = true;
    return DX_OK;
}
DXM(DirectMusicPerformance, GetMasterTempo)(dxif *self, float *t) { DMPERF(self); if (!P->tempoSet) return DXE_INVALIDARG; *t = P->mtempo; return DX_OK; }
DXM(DirectMusicPerformance, SetMasterVolume)(dxif *self, vb_i32 v) { DMPERF(self); P->vol = v; P->volSet = true; return DX_OK; }
DXM(DirectMusicPerformance, GetMasterVolume)(dxif *self, vb_i32 *v) { DMPERF(self); if (!P->volSet) return DXE_INVALIDARG; *v = P->vol; return DX_OK; }
DXM(DirectMusicPerformance, SetMasterGrooveLevel)(dxif *self, vb_i16 g) { DMPERF(self); P->groove = g; P->grooveSet = true; return DX_OK; }
DXM(DirectMusicPerformance, GetMasterGrooveLevel)(dxif *self, vb_i16 *g) { DMPERF(self); if (!P->grooveSet) return DXE_INVALIDARG; *g = P->groove; return DX_OK; }
DXM(DirectMusicPerformance, Reset)(dxif *self, vb_i32 flags)
{
    (void)flags;
    DMPERF(self);
    QMutexLocker lk(&dx_mixer.m);
    for (auto &t : P->transpose) t = 0;
    if (dm_synth.ok && dm_synth.reset && dm_synth.synth) dm_synth.reset(dm_synth.synth);
    return DX_OK;
}
static std::shared_ptr<DmPlay> dm_primary(DmPerf *P)
{
    for (auto &p : P->plays) if (p->primary && !p->done) return p;
    return nullptr;
}
DXM(DirectMusicPerformance, GetStyle)(dxif *self, vb_i32 mt, vb_i32 *until, dxif **ret) { (void)mt; DMPERF(self); (void)P; *until = 0; *ret = nullptr; return DMUS_E_NOT_FOUND; }
DXM(DirectMusicPerformance, GetChordMap)(dxif *self, vb_i32 mt, vb_i32 *until, dxif **ret) { (void)mt; DMPERF(self); (void)P; *until = 0; *ret = nullptr; return DMUS_E_NOT_FOUND; }
/* the command and the groove level: of the command track of the primary segment playing (a template, a composed
   segment), DMUS_E_NOT_FOUND without one */
static DXHR dm_perf_cmd(DmPerf *P, vb_i32 mt, vb_i32 *until, vb_u8 *c, vb_u8 *g)
{
    QMutexLocker lk(&dx_mixer.m);
    auto p = dm_primary(P);
    *until = 0;
    if (!p) return DMUS_E_NOT_FOUND;
    vb_i32 local = std::max<vb_i32>(0, p->curFrom + (mt - p->curStart));
    return dm_cmd_at(*p->d, local, until, c, g) ? DX_OK : DMUS_E_NOT_FOUND;
}
DXM(DirectMusicPerformance, GetCommand)(dxif *self, vb_i32 mt, vb_i32 *until, vb_u8 *c) { DMPERF(self); vb_u8 g = 0; *c = 0; return dm_perf_cmd(P, mt, until, c, &g); }
DXM(DirectMusicPerformance, GetGrooveLevel)(dxif *self, vb_i32 mt, vb_i32 *until, vb_u8 *g) { DMPERF(self); vb_u8 c = 0; *g = 0; return dm_perf_cmd(P, mt, until, &c, g); }
/* the tempo at a time: of the primary segment playing (none: DMUS_E_NOT_FOUND, rd38) */
DXM(DirectMusicPerformance, GetTempo)(dxif *self, vb_i32 mt, vb_i32 *until, double *t)
{
    DMPERF(self);
    QMutexLocker lk(&dx_mixer.m);
    auto p = dm_primary(P);
    *until = 0;
    if (!p) return DMUS_E_NOT_FOUND;
    vb_i32 local = p->curFrom + (mt - p->curStart);
    *t = p->d->tempo_at(local, until);
    return DX_OK;
}
DXM(DirectMusicPerformance, GetTimeSig)(dxif *self, vb_i32 mt, vb_i32 *until, DX_DMUS_TIMESIGNATURE *ts)
{
    (void)mt;
    DMPERF(self);
    QMutexLocker lk(&dx_mixer.m);
    auto p = dm_primary(P);
    *until = 0;
    ts->mtTime = 0; ts->beatsPerMeasure = (vb_u8)(p ? p->d->tsBeats : 4); ts->beat = (vb_u8)(p ? p->d->tsBeat : 4);
    ts->gridsPerBeat = (vb_i16)(p ? p->d->tsGrids : 4);
    return DX_OK;
}
/* the messages sent: at their time (0: now; REFTIME 1: the clock; else music time) */
static vb_i32 dm_msg_time(DmPerf *P, vb_i32 t, vb_i32 flags)
{
    double now = P->mt_at(dm_now_ms());
    if (!t) return (vb_i32)now;
    return (flags & 1) ? (vb_i32)P->mt_at(t) : t;
}
static void dm_send(DmPerf *P, vb_i32 mt, vb_u8 st, vb_u8 d1, vb_u8 d2)
{
    QMutexLocker lk(&dx_mixer.m);
    P->pending.push_back({ mt, st, d1, d2 });
}
DXM(DirectMusicPerformance, SendNotePMSG)(dxif *self, vb_i32 t, vb_i32 flags, vb_i32 ch, DX_DMUS_NOTE_PMSG *m)
{
    DMPERF(self);
    vb_i32 at = dm_msg_time(P, t, flags);
    vb_u8 c = (vb_u8)(ch & 15), key = (vb_u8)std::max(0, std::min(127, (int)m->midiValue + m->transpose));
    if (!m->midiValue && m->musicValue) key = (vb_u8)dm_music_value((vb_u16)m->musicValue, m->playModeFlags);
    dm_send(P, at, (vb_u8)(0x90 | c), key, (vb_u8)(m->velocity ? m->velocity : 100));
    dm_send(P, at + std::max<vb_i32>(1, m->mtDuration), (vb_u8)(0x80 | c), key, 0);
    return DX_OK;
}
DXM(DirectMusicPerformance, SendCurvePMSG)(dxif *self, vb_i32 t, vb_i32 flags, vb_i32 ch, DX_DMUS_CURVE_PMSG *m)
{
    DMPERF(self);
    vb_i32 at = dm_msg_time(P, t, flags);
    vb_u8 c = (vb_u8)(ch & 15);
    int steps = m->mtDuration > 0 ? std::min<int>(16, m->mtDuration / 48 + 1) : 0;
    for (int j = 0; j <= steps; j++) {
        int v = steps ? m->startValue + (m->endValue - m->startValue) * j / steps : m->endValue;
        vb_i32 when = at + (steps ? m->mtDuration * j / steps : 0);
        if (m->type == 3) { int b = std::max(0, std::min(16383, v)); dm_send(P, when, (vb_u8)(0xE0 | c), (vb_u8)(b & 0x7F), (vb_u8)(b >> 7)); }
        else if (m->type == 4) dm_send(P, when, (vb_u8)(0xB0 | c), m->ccData, (vb_u8)std::max(0, std::min(127, v)));
        else if (m->type == 5) dm_send(P, when, (vb_u8)(0xD0 | c), (vb_u8)std::max(0, std::min(127, v)), 0);
    }
    return DX_OK;
}
DXM(DirectMusicPerformance, SendMIDIPMSG)(dxif *self, vb_i32 t, vb_i32 flags, vb_i32 ch, vb_u8 st, vb_u8 b1, vb_u8 b2)
{
    DMPERF(self);
    dm_send(P, dm_msg_time(P, t, flags), (vb_u8)((st & 0xF0) | (ch & 15)), b1, b2);
    return DX_OK;
}
DXM(DirectMusicPerformance, SendPatchPMSG)(dxif *self, vb_i32 t, vb_i32 flags, vb_i32 ch, vb_u8 inst, vb_u8 msb, vb_u8 lsb)
{
    DMPERF(self);
    vb_i32 at = dm_msg_time(P, t, flags);
    vb_u8 c = (vb_u8)(ch & 15);
    dm_send(P, at, (vb_u8)(0xB0 | c), 0, msb); dm_send(P, at, (vb_u8)(0xB0 | c), 32, lsb);
    dm_send(P, at, (vb_u8)(0xC0 | c), inst, 0);
    return DX_OK;
}
DXM(DirectMusicPerformance, SendTempoPMSG)(dxif *self, vb_i32 t, vb_i32 flags, double tempo)
{
    (void)t; (void)flags;
    DMPERF(self);
    QMutexLocker lk(&dx_mixer.m);
    if (tempo > 0 && tempo < 1000) { P->reanchor(dm_now_ms()); P->bpm = tempo; }
    return DX_OK;
}
DXM(DirectMusicPerformance, SendTransposePMSG)(dxif *self, vb_i32 t, vb_i32 flags, vb_i32 ch, vb_i16 tr)
{
    (void)t; (void)flags;
    DMPERF(self);
    QMutexLocker lk(&dx_mixer.m);
    if (ch < 0) for (auto &x : P->transpose) x = tr; else P->transpose[ch & 15] = tr;
    return DX_OK;
}
DXM(DirectMusicPerformance, SendTimeSigPMSG)(dxif *self, vb_i32 t, vb_i32 flags, DX_DMUS_TIMESIGNATURE *ts) { (void)t; (void)flags; (void)ts; DMPERF(self); (void)P; return DX_OK; }
/* the ports: the synthesizer of the runtime, the MIDI mapper, a wave table (three, as the VM: rd38) */
static const char *const dm_ports[3] = { "Software Synthesizer (LinBASIC)", "MIDI Mapper", "General MIDI Wave Table Synth" };
DXM(DirectMusicPerformance, GetPortName)(dxif *self, vb_i32 i, vb_wchar **name) { DMPERF(self); (void)P; if (i < 1 || i > 3) return DXE_INVALIDARG; *name = dx_bstr(dm_ports[i - 1]); return DX_OK; }
DXM(DirectMusicPerformance, GetPortCount)(dxif *self, vb_i32 *c) { DMPERF(self); (void)P; *c = 3; return DX_OK; }
DXM(DirectMusicPerformance, GetPortCaps)(dxif *self, vb_i32 i, DX_DMUS_PORTCAPS *c)
{
    DMPERF(self); (void)P;
    if (i < 1 || i > 3) return DXE_INVALIDARG;
    memset(c, 0, sizeof *c);
    c->dwSize = (vb_i32)sizeof *c;
    c->lFlags = i == 1 ? (0x1 | 0x4 | 0x80 | 0x100) : 0x2;   /* DLS, SOFTWARESYNTH, DIRECTSOUND, SHAREABLE / EXTERNAL */
    c->lClass = 1; c->lType = i == 1 ? 1 : 0;
    c->lMaxChannelGroups = i == 1 ? 1000 : 1; c->lMaxVoices = i == 1 ? 1000 : 32; c->lMaxAudioChannels = 2;
    QString d = dm_ports[i - 1];
    for (int k = 0; k < d.size() && k < 127; k++) c->wszDescription[k] = (vb_i16)d[k].unicode();
    return DX_OK;
}
DXM(DirectMusicPerformance, SetPort)(dxif *self, vb_i32 i, vb_i32 groups) { (void)groups; DMPERF(self); (void)P; if (i != -1 && (i < 1 || i > 3)) return DXE_INVALIDARG; return DX_OK; }

/* ---------------------------------------------------------------- DirectMusicSegmentState */
static DmState *dm_st(dxif *p) { return dx_impl<DmState>(p); }
#define DMST(self) DmState *S = dm_st(self); if (!S || !S->p) return DDERR_INVALIDOBJECT
DXM(DirectMusicSegmentState, GetRepeats)(dxif *self, vb_i32 *r) { DMST(self); *r = S->p->repeats; return DX_OK; }
DXM(DirectMusicSegmentState, GetSeek)(dxif *self, vb_i32 *seek)
{
    DMST(self);
    QMutexLocker lk(&dx_mixer.m);
    *seek = S->p->started ? S->p->pos : S->p->startPoint;
    return DX_OK;
}
DXM(DirectMusicSegmentState, GetStartPoint)(dxif *self, vb_i32 *mt) { DMST(self); *mt = S->p->startPoint; return DX_OK; }
DXM(DirectMusicSegmentState, GetStartTime)(dxif *self, vb_i32 *mt) { DMST(self); *mt = S->p->startMt; return DX_OK; }
DXM(DirectMusicSegmentState, GetSegment)(dxif *self, dxif **seg) { DMST(self); *seg = S->p->seg; dx_keep(*seg); return DX_OK; }

/* ---------------------------------------------------------------- DirectMusicStyle, Band, ChordMap, Collection */
static DmStyle *dm_style(dxif *p) { return dx_impl<DmStyle>(p); }
#define DMSTY(self) DmStyle *Y = dm_style(self); if (!Y || !Y->d) return DDERR_INVALIDOBJECT
DXM(DirectMusicStyle, GetBandName)(dxif *self, vb_i32 i, vb_wchar **name)
{
    DMSTY(self);
    if (i < 0 || i >= (vb_i32)Y->d->bands.size()) return DXE_INVALIDARG;   /* (from 0: the SDK's DMDrums) */
    *name = dx_bstr(Y->d->bands[(size_t)i].first);
    return DX_OK;
}
DXM(DirectMusicStyle, GetBandCount)(dxif *self, vb_i32 *n) { DMSTY(self); *n = (vb_i32)Y->d->bands.size(); return DX_OK; }
static DXHR dm_band_obj(std::shared_ptr<DmSegData> d, const char *iface, dxif **ret) { DmBand *b = new DmBand; b->d = d; *ret = dm_obj(iface, b); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
static DXHR dm_style_band(DmStyle *Y, vb_wchar *name, const char *iface, dxif **ret)
{
    *ret = nullptr;
    QString n = name ? dx_str(name) : QString();
    for (auto &b : Y->d->bands) if (n.isNull() || !b.first.compare(n, Qt::CaseInsensitive)) return dm_band_obj(b.second, iface, ret);
    return DMUS_E_NOT_FOUND;
}
DXM(DirectMusicStyle, GetBand)(dxif *self, vb_wchar *name, dxif **ret) { DMSTY(self); return dm_style_band(Y, name, "DirectMusicBand", ret); }
DXM(DirectMusicStyle, GetDefaultBand)(dxif *self, dxif **ret) { DMSTY(self); return dm_style_band(Y, nullptr, "DirectMusicBand", ret); }
static std::vector<const DmPattern *> dm_motifs(DmStyleData *S)
{
    std::vector<const DmPattern *> v;
    for (const auto &p : S->patterns) if (p.motif) v.push_back(&p);
    return v;
}
DXM(DirectMusicStyle, GetMotifName)(dxif *self, vb_i32 i, vb_wchar **name)
{
    DMSTY(self);
    auto m = dm_motifs(Y->d.get());
    if (i < 0 || i >= (vb_i32)m.size()) return DXE_INVALIDARG;           /* (from 0, as EnumMotif) */
    *name = dx_bstr(m[(size_t)i]->name);
    return DX_OK;
}
DXM(DirectMusicStyle, GetMotifCount)(dxif *self, vb_i32 *n) { DMSTY(self); *n = (vb_i32)dm_motifs(Y->d.get()).size(); return DX_OK; }
/* a motif: a segment of its pattern (secondary, with the style's tempo) */
static DXHR dm_motif(DmStyle *Y, vb_wchar *name, const char *iface, dxif **ret)
{
    *ret = nullptr;
    QString n = dx_str(name);
    for (const DmPattern *p : dm_motifs(Y->d.get())) {
        if (p->name.compare(n, Qt::CaseInsensitive)) continue;
        auto d = std::make_shared<DmSegData>();
        dm_pattern_events(*Y->d, *p, 0, p->measures, &d->ev);
        d->sort();
        int beatlen = DM_PPQ * 4 / std::max(1, p->beat);
        d->length = p->measures * p->beats * beatlen;
        d->repeats = p->repeats; d->start = p->playStart; d->loopStart = p->loopStart; d->loopEnd = p->loopEnd;
        d->tsBeats = p->beats; d->tsBeat = p->beat; d->tsGrids = p->grids;
        DmSeg *s = dm_seg_from(d);
        *ret = dm_obj(iface, s);
        return *ret ? DX_OK : DXE_OUTOFMEMORY;
    }
    return DMUS_E_NOT_FOUND;
}
DXM(DirectMusicStyle, GetMotif)(dxif *self, vb_wchar *name, dxif **ret) { DMSTY(self); return dm_motif(Y, name, "DirectMusicSegment", ret); }
DXM(DirectMusicStyle, GetTimeSignature)(dxif *self, DX_DMUS_TIMESIGNATURE *ts)
{
    DMSTY(self);
    ts->mtTime = 0; ts->beatsPerMeasure = (vb_u8)Y->d->beats; ts->beat = (vb_u8)Y->d->beat; ts->gridsPerBeat = (vb_i16)Y->d->grids;
    return DX_OK;
}
DXM(DirectMusicStyle, GetTempo)(dxif *self, double *t) { DMSTY(self); *t = Y->d->tempo; return DX_OK; }
static DXHR dm_band_segment(dxif *self, const char *iface, dxif **ret)
{
    *ret = nullptr;
    DmBand *b = dx_impl<DmBand>(self);
    if (!b) return DDERR_INVALIDOBJECT;
    auto d = std::make_shared<DmSegData>(*b->d);
    d->length = 1;
    *ret = dm_obj(iface, dm_seg_from(d));
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectMusicBand, CreateSegment)(dxif *self, dxif **ret) { return dm_band_segment(self, "DirectMusicSegment", ret); }
DXM(DirectMusicBand, Download)(dxif *self, dxif *perf) { (void)self; return dm_perf(perf) ? DX_OK : DXE_INVALIDARG; }
DXM(DirectMusicBand, Unload)(dxif *self, dxif *perf) { (void)self; return dm_perf(perf) ? DX_OK : DXE_INVALIDARG; }
DXM(DirectMusicChordMap, GetScale)(dxif *self, vb_i32 *scale) { DmChordMap *c = dx_impl<DmChordMap>(self); if (!c) return DDERR_INVALIDOBJECT; *scale = c->map ? (vb_i32)c->key : c->scale; return DX_OK; }

/* ---------------------------------------------------------------- DirectMusicComposer
 * Composition of our own: a progression of the chord map (its palette, a chord a degree, or chords made of its
 * scale: I vi ii V, a cadence V I at the end, an introduction on I) - activity 0 a chord every two measures, 1 every
 * measure, 2 every half measure, 3 every beat -, a chord track of it, and the style's first pattern on those chords
 * with its default band. */
static DmChord dm_degree_chord(const DmChordMap *M, int deg)
{
    if (M && !M->palette.empty()) {
        DmChord c = M->palette[(size_t)deg % M->palette.size()];
        return c;
    }
    DmChord c;
    c.scale = M ? (vb_u32)M->scale & 0xFFFFFF : 0xAB5AB5u;
    if (!(c.scale & 0xFFF)) c.scale = 0xAB5AB5;
    c.scaleRoot = M ? M->root : 0;
    int tones[12], nt = 0;
    for (int b = 0; b < 12; b++) if ((c.scale >> b) & 1) tones[nt++] = b;
    auto at = [&](int k) { return tones[k % nt] + 12 * (k / nt); };
    int r = at(deg);
    c.chordRoot = c.scaleRoot + r;
    c.chord = 0;
    for (int k = 0; k < 4; k++) c.chord |= 1u << (at(deg + 2 * k) - r);   /* (a seventh chord of the scale) */
    return c;
}
static std::vector<DmChord> dm_progression(const DmChordMap *M, int measures, int mlen, int beats, int activity, bool intro, bool end)
{
    static const int degs[4] = { 0, 5, 1, 4 };
    int step = activity <= 0 ? 2 * mlen : activity == 1 ? mlen : activity == 2 ? std::max(1, mlen / 2) : std::max(1, mlen / std::max(1, beats));
    std::vector<DmChord> out;
    int total = measures * mlen, k = 0;
    for (vb_i32 t = 0; t < total; t += step, k++) {
        int deg = degs[k % 4];
        if (intro && t < mlen) deg = 0;
        if (end && t >= total - mlen) deg = 0;
        else if (end && t >= total - 2 * mlen) deg = 4;
        DmChord c = dm_degree_chord(M, deg);
        c.mt = t;
        out.push_back(c);
    }
    return out;
}
static DXHR dm_compose(DmStyle *Y, int measures, const char *iface, dxif **ret, const DmChordMap *M = nullptr, int activity = 1,
                       bool intro = false, bool end = false)
{
    *ret = nullptr;
    auto d = std::make_shared<DmSegData>();
    int mlen = Y ? Y->d->beats * DM_PPQ * 4 / std::max(1, Y->d->beat) : DM_PPQ * 4;
    measures = std::max(1, measures);
    d->chords = dm_progression(M, measures, mlen, Y ? Y->d->beats : 4, activity, intro, end);
    if (Y) {
        if (!Y->d->bands.empty()) for (const auto &e : Y->d->bands[0].second->ev) d->ev.push_back(e);
        const DmPattern *pat = nullptr;
        for (const auto &p : Y->d->patterns) if (!p.motif) { pat = &p; break; }
        if (!pat && !Y->d->patterns.empty()) pat = &Y->d->patterns[0];   /* (IMA: patterns only) */
        if (pat) dm_pattern_events(*Y->d, *pat, 0, measures, &d->ev, &d->chords);
        d->tempo.push_back({ 0, Y->d->tempo });
        d->tsBeats = Y->d->beats; d->tsBeat = Y->d->beat; d->tsGrids = Y->d->grids;
    }
    d->sort();
    d->length = measures * mlen;
    DmSeg *s = dm_seg_from(d);
    *ret = dm_obj(iface, s);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
#define DM_E_POINTER ((DXHR)0x80004003)
/* the style on the measures of a segment: its band, a pattern a measure of its groove level (the command track: the
   first pattern of the style whose groove range holds it) */
static void dm_style_play(const DmStyleData &S, DmSegData *d, int measures, int mlen)
{
    if (!S.bands.empty()) for (const auto &e : S.bands[0].second->ev) d->ev.push_back(e);
    auto pick = [&](int g) -> const DmPattern * {
        const DmPattern *first = nullptr;
        for (const auto &p : S.patterns) {
            if (p.motif) continue;
            if (!first) first = &p;
            if (g >= p.grooveLo && g <= p.grooveHi) return &p;
        }
        if (!first && !S.patterns.empty()) first = &S.patterns[0];   /* (IMA: patterns only) */
        return first;
    };
    std::vector<const DmPattern *> pm((size_t)std::max(0, measures));
    for (int m = 0; m < measures; m++) {
        vb_i32 u; vb_u8 c = 0, g = 62;
        if (!dm_cmd_at(*d, m * d->cmdMlen, &u, &c, &g)) g = 62;
        pm[(size_t)m] = pick(g);
    }
    for (int m = 0; m < measures;) {
        int e = m + 1;
        while (e < measures && pm[(size_t)e] == pm[(size_t)m]) e++;
        if (pm[(size_t)m]) dm_pattern_events(S, *pm[(size_t)m], m * mlen, e - m, &d->ev, &d->chords, e * mlen);
        m = e;
    }
}
/* a chord of the composer as a chord of the chord track (its first subchord) */
static DmChord dm_chord_of(const DmcMap &M, const DmcChord &c, vb_i32 mt)
{
    DmChord C;
    C.mt = mt;
    if (!c.subs.empty() && (size_t)c.subs[0] < M.subs.size()) {
        const DmcSub &u = M.subs[(size_t)c.subs[0]];
        C.chord = u.chord & 0xFFFFFF; C.scale = (u.scale & 0xFFF) ? u.scale & 0xFFFFFF : M.scale & 0xFFFFFF;
        C.chordRoot = u.croot % 24; C.scaleRoot = u.sroot % 24;
    }
    if (!(C.chord & 0xFFFFFF)) C.chord = 0x891;
    return C;
}
/* AutoTransition: E_POINTER for VB, as dmcompos of Windows 7 under dx8vb answers (VB6 oracle DEV-20/c_comp) */
DXM(DirectMusicComposer, AutoTransition)(dxif *self, dxif *perf, dxif *to, vb_i32 cmd, vb_i32 flags, dxif *cm, dxif **trans)
{
    (void)self; (void)perf; (void)to; (void)cmd; (void)flags; (void)cm;
    *trans = nullptr;
    return DM_E_POINTER;
}
/* a segment of a template (04fa8236 with 3, 04fa7c8c, 04fa3823): the template's tracks, the chords of the chord map on
   its signposts (dx_compose.inc), the style, its band and tempo; as long as the template */
DXM(DirectMusicComposer, ComposeSegmentFromTemplate)(dxif *self, dxif *style, dxif *tmpl, vb_i16 activity, dxif *cm, dxif **ret)
{
    *ret = nullptr;
    DmComposer *C = dx_impl<DmComposer>(self);
    DmSeg *t = dm_segp(tmpl);
    if (!C || !t) return DM_E_POINTER;
    DmStyle *Y = dm_style(style);
    if (!Y && t->style) { Y = dm_style(t->style); style = t->style; }
    DmChordMap *M = dx_impl<DmChordMap>(cm);
    if (!Y || !Y->d || !M) return DXE_INVALIDARG;
    int beats = Y->d->beats ? Y->d->beats : 4, beat = Y->d->beat ? Y->d->beat : 4;
    int mlen = beats * DM_PPQ * 4 / beat;
    if (!M->map) {                               /* (a chord map that is not a DMPR file: a progression of our own) */
        DmSeg *tt = t;
        return dm_compose(Y, tt->length ? (tt->length + mlen - 1) / mlen : 1, "DirectMusicSegment", ret, M, activity);
    }
    auto d = std::make_shared<DmSegData>();
    {
        QMutexLocker lk(&dx_mixer.m);
        d->cmds = t->d->cmds; d->cmdMlen = t->d->cmdMlen; d->hasCmds = t->d->hasCmds; d->hasSigns = t->d->hasSigns;
    }
    d->length = t->length;
    d->repeats = 0;
    for (const DmcPlaced &c : dmc_compose(C->R, *M->map, d->cmds, activity, beats, mlen, d->length))
        d->chords.push_back(dm_chord_of(*M->map, c.chord, c.meas * mlen + c.beat * (DM_PPQ * 4 / beat)));
    d->chordKey = M->key; d->hasChordKey = !d->chords.empty(); d->composed = true;   /* (no chords: no chord track) */
    d->tempo.push_back({ 0, Y->d->tempo });
    d->tsBeats = beats; d->tsBeat = beat; d->tsGrids = Y->d->grids;
    dm_style_play(*Y->d, d.get(), std::max(1, (d->length + mlen - 1) / mlen), mlen);
    d->sort();
    C->reseed();
    DmSeg *s = dm_seg_from(d);
    s->style = style; dx_keep(style);
    *ret = dm_obj("DirectMusicSegment", s);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
/* ComposeSegmentFromShape: dmcompos makes the segment but answers E_POINTER (04fa3c40 on the shape's path): VB has
   Nothing and error &H80004003 (DEV-20/c_comp) */
DXM(DirectMusicComposer, ComposeSegmentFromShape)(dxif *self, dxif *style, vb_i16 measures, vb_i16 shape, vb_i16 activity, vb_i16 intro, vb_i16 end, dxif *cm, dxif **ret)
{
    (void)style; (void)measures; (void)shape; (void)activity; (void)intro; (void)end; (void)cm;
    *ret = nullptr;
    if (DmComposer *C = dx_impl<DmComposer>(self)) C->reseed();   /* (the segment it made: its tracks) */
    return DM_E_POINTER;
}
/* ComposeTransition: from a segment, or to none, E_POINTER for VB (DEV-20/c_comp); from none to a segment: a measure
   of the chord map */
DXM(DirectMusicComposer, ComposeTransition)(dxif *self, dxif *from, dxif *to, vb_i32 mt, vb_i32 cmd, vb_i32 flags, dxif *cm, dxif **ret)
{
    (void)self; (void)mt; (void)cmd; (void)flags;
    *ret = nullptr;
    if (from || !to) return DM_E_POINTER;
    return dm_compose(nullptr, 1, "DirectMusicSegment", ret, dx_impl<DmChordMap>(cm));
}
/* a template (04fa73a1 -> 04fa6e60, dx_compose.inc): its commands and signposts, measures of 4/4 */
DXM(DirectMusicComposer, ComposeTemplateFromShape)(dxif *self, vb_i16 measures, vb_i16 shape, vb_i16 intro, vb_i16 end, vb_i16 endlen, dxif **ret)
{
    *ret = nullptr;
    DmComposer *C = dx_impl<DmComposer>(self);
    if (!C) return DDERR_INVALIDOBJECT;
    DmcTemplate T;
    if (!dmc_template(C->R, T, (vb_u16)measures, shape, intro != 0, end != 0, 1, 1, 1, (vb_u16)endlen)) return DXE_INVALIDARG;
    auto d = std::make_shared<DmSegData>();
    for (int p = T.head; p >= 0; p = T.pool[(size_t)p].next) d->cmds.push_back(T.pool[(size_t)p]);
    d->hasCmds = d->hasSigns = true;
    d->length = (vb_i32)T.measures * DM_PPQ * 4;
    DmSeg *s = dm_seg_from(d);
    *ret = dm_obj("DirectMusicSegment", s);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
/* ChangeChordMap (04fa5080): each chord of the chord track becomes the chord of the new map's palette on the same
   step of the key (its root above the key's root, 0-23), the key moved to the new map's (trackScale: the chords
   too); the chord track's key the new map's */
DXM(DirectMusicComposer, ChangeChordMap)(dxif *self, dxif *seg, vb_i16 scale, dxif *cm)
{
    (void)self;
    DmSeg *s = dm_segp(seg);
    DmChordMap *M = dx_impl<DmChordMap>(cm);
    if (!s || !M) return DM_E_POINTER;
    if (!M->map) {                               /* (not a DMPR file: the scale only) */
        QMutexLocker lk(&dx_mixer.m);
        for (auto &c : s->d->chords) { c.scale = (vb_u32)M->scale & 0xFFFFFF; c.scaleRoot = M->root; }
        return DX_OK;
    }
    QMutexLocker lk(&dx_mixer.m);
    if (!s->d->hasChordKey && s->d->chords.empty()) return DMUS_E_NOT_FOUND;
    DmcKeyChange k = dmc_key_change(*M->map, M->key, s->d->hasChordKey ? s->d->chordKey : 0xAB5AB5);
    DXHR hr = DX_OK;
    for (auto &c : s->d->chords) {
        int v = dmc_palette_step(k, c.chordRoot, scale != 0);
        if ((size_t)v >= M->map->palette.size()) { hr = DM_E_POINTER; continue; }
        c = dm_chord_of(*M->map, M->map->palette[(size_t)v], c.mt);
    }
    s->d->chordKey = ((vb_u32)k.nroot << 24) | k.nscale; s->d->hasChordKey = true;
    if (DmStyle *Y = s->style ? dm_style(s->style) : nullptr; Y && Y->d && s->d->composed) {   /* (its notes on the new chords) */
        int mlen = std::max(1, s->d->tsBeats) * DM_PPQ * 4 / std::max(1, s->d->tsBeat);
        s->d->ev.clear();
        dm_style_play(*Y->d, s->d.get(), std::max(1, (s->d->length + mlen - 1) / mlen), mlen);
        s->d->sort();
    }
    return hr;
}
