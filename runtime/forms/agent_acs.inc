// agent_acs.inc - LinBASIC Studio, Phase 17.2: the character files of Microsoft Agent: Agent 2 (.acs, .acf + .aca)
// and Agent 1.5 (the .acs that is an OLE storage of char.acf + anim*.aaf, or .acf + .aaf files)
// Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the runtime exception (RUNTIME-EXCEPTION).
//
// Written from the public description of the Agent 2 format by Remy Lebeau ("MSAgent Character Data Specification"
// 1.3) and checked against real characters (Genie, Merlin, Peedy; an .acf + .aca the Agent Character Editor 2.1
// built of Genie; Merlin of Agent 1.5); Agent 1.5 worked out from its files. No Microsoft code or data is used or
// shipped: the user supplies the characters. Needs QtCore + QtGui only, so tests/agent/acsdump.cpp builds it alone.
//
// Where the files differ from the specification: the .acf has the GUID right after the animations and then the
// fields of an .acs (no flags before the GUID); the overlays of an .aca frame share one replace flag and base image.
// Agent 1.5: signature 0xABCDABC1, one name/description/extra (no languages), no animation set version, a voice
// without its extra data, no tray icon; .aaf = .aca without the transition, the exit frame and the region flags.
//
//   lbacs::Character c;  int e = c.load(path);   // 0, or one of the lbacs::E_* codes
//   const lbacs::Anim *a = c.animation("Greet"); // an .aca of an .acf is read now
//   QImage f = c.render(*a, frame, mouth);        // ARGB32 with the transparent colour transparent
//
// Layout notes the specification leaves open, settled with the real files:
//   - bits of the compressed stream are read LSB first; a copy length is 2 (+1 after a 20-bit offset)
//     + (2^n - 1) + n more bits, where n is a run of 1 bits ended by a 0;
//   - images are 8 bpp, bottom-up rows of (width + 3) & ~3 bytes;
//   - the colour table is RGBQUAD (blue, green, red, 0); the balloon colours are COLORREF (red, green, blue, 0);
//   - the voice bit of the flags is 0x20, the balloon bits 0x100 (off) / 0x200 (on);
//   - frame sound 0xFFFF = no sound; the frame images are drawn last to first (the first is on top).
#include <QByteArray>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QPair>
#include <QtEndian>

namespace lbacs {

enum {
    E_OK = 0,
    E_NOTFOUND = 1,      // no such file (the .acs, .acf or an .aca)
    E_READ = 2,          // cannot read it
    E_FORMAT = 3,        // not a character file of Agent 2 (an Agent 1.5 .acs is an OLE storage: also this)
    E_CORRUPT = 4,       // the structures or the compressed data are damaged
    E_NOANIM = 5         // no such animation
};

enum : quint32 {
    F_VOICE = 0x20, F_BALLOON_OFF = 0x100, F_BALLOON_ON = 0x200,
    F_BALLOON_SIZETOTEXT = 0x10000, F_BALLOON_NOAUTOHIDE = 0x20000, F_BALLOON_NOAUTOPACE = 0x40000,
    F_STANDARD_SET = 0x100000
};

enum { T_RETURN = 0, T_EXIT = 1, T_NONE = 2 };                 // Anim::transition
enum { M_CLOSED = 0, M_WIDE1, M_WIDE2, M_WIDE3, M_WIDE4, M_MEDIUM, M_NARROW };   // mouth overlays

// ---------------------------------------------------------------- reading
struct Reader {
    const uchar *b; qint64 n, p; bool bad = false;
    Reader(const QByteArray &a, qint64 at = 0) : b((const uchar *)a.constData()), n(a.size()), p(at) { if (at < 0 || at > n) bad = true; }
    Reader(const uchar *d, qint64 len, qint64 at = 0) : b(d), n(len), p(at) { if (at < 0 || at > n) bad = true; }
    bool need(qint64 k) { if (bad || k < 0 || p + k > n) { bad = true; return false; } return true; }
    quint8 u8() { if (!need(1)) return 0; return b[p++]; }
    quint16 u16() { if (!need(2)) return 0; quint16 v = qFromLittleEndian<quint16>(b + p); p += 2; return v; }
    qint16 s16() { return (qint16)u16(); }
    quint32 u32() { if (!need(4)) return 0; quint32 v = qFromLittleEndian<quint32>(b + p); p += 4; return v; }
    qint32 s32() { return (qint32)u32(); }
    void skip(qint64 k) { if (need(k)) p += k; }
    QByteArray raw(qint64 k) { if (!need(k)) return QByteArray(); QByteArray a((const char *)b + p, (int)k); p += k; return a; }
    QString str(bool nul) {             // ULONG count, WCHARs (+ a NUL not counted in .acs)
        quint32 c = u32();
        if (c == 0 || bad) return QString();
        if (c > 0x100000 || !need((qint64)c * 2)) { bad = true; return QString(); }
        QString s(c, QChar());
        for (quint32 i = 0; i < c; i++) s[i] = QChar(qFromLittleEndian<quint16>(b + p + 2 * i));
        p += (qint64)c * 2;
        if (nul) skip(2);
        return s;
    }
    QString guid() {
        if (!need(16)) return QString();
        quint32 d1 = qFromLittleEndian<quint32>(b + p);
        quint16 d2 = qFromLittleEndian<quint16>(b + p + 4), d3 = qFromLittleEndian<quint16>(b + p + 6);
        QString s = QString::asprintf("{%08X-%04X-%04X-%02X%02X-", d1, d2, d3, b[p + 8], b[p + 9]);
        for (int i = 10; i < 16; i++) s += QString::asprintf("%02X", b[p + i]);
        p += 16;
        return s + "}";
    }
};

// the compression of Agent: 0x00, an LSB-first bit stream (literals and back references), 0xFF x 6.
// Gives false when the stream is damaged or does not make exactly `want` bytes (want < 0: any size).
static bool decompress(const uchar *src, qint64 n, QByteArray &out, qint64 want)
{
    out.clear();
    if (n < 7 || src[0] != 0) return false;
    if (want >= 0) out.reserve((int)want);
    qint64 pos = 8, nbits = n * 8;
    auto bit = [&]() -> int { if (pos >= nbits) { pos = nbits + 1; return 0; } int v = (src[pos >> 3] >> (pos & 7)) & 1; pos++; return v; };
    auto bits = [&](int k) -> quint32 { quint32 v = 0; for (int i = 0; i < k; i++) v |= (quint32)bit() << i; return v; };
    static const int W[4] = {6, 9, 12, 20}, ADD[4] = {1, 65, 577, 4673};
    for (;;) {
        if (pos > nbits) return false;
        if (!bit()) { out.append((char)bits(8)); }
        else {
            int k = 0;
            while (k < 3 && bit()) k++;
            quint32 off = bits(W[k]);
            if (pos > nbits) return false;
            if (k == 3 && off == 0xFFFFF) break;                 // the end
            off += ADD[k];
            qint64 cnt = 2 + (k == 3 ? 1 : 0);
            int r = 0;
            while (bit()) { if (++r > 11) return false; }
            cnt += ((1 << r) - 1) + bits(r);
            if (pos > nbits || off > (quint32)out.size()) return false;
            if (want >= 0 && out.size() + cnt > want) return false;
            qint64 from = out.size() - off;
            for (qint64 i = 0; i < cnt; i++) out.append(out.at((int)(from + i)));
        }
        if (want >= 0 && out.size() > want) return false;
    }
    return want < 0 || out.size() == want;
}

// ---------------------------------------------------------------- the character
struct Loc { quint16 lang = 0; QString name, desc, extra; };
struct Voice {
    bool on = false; QString engine, mode; quint32 speed = 0; quint16 pitch = 0;
    bool more = false; quint16 lang = 0, gender = 0, age = 0; QString dialect, style;
};
struct Balloon {
    bool on = false; int lines = 0, cpl = 0; QRgb fg = 0, bg = 0, border = 0;
    QString font; qint32 height = 0, weight = 400; bool italic = false;
};
struct FrameImage { quint32 img = 0; qint16 x = 0, y = 0; };
struct Branch { quint16 frame = 0, prob = 0; };
struct Overlay { quint8 type = 0; bool replace = false; quint32 img = 0; qint16 x = 0, y = 0; quint16 w = 0, h = 0; };
struct Frame {
    QVector<FrameImage> images; int sound = -1; int dur = 0; int exit = -1;
    QVector<Branch> branches; QVector<Overlay> overlays;
};
struct Anim {
    QString name, ret; int transition = T_NONE; QVector<Frame> frames;
    bool loaded = false;                // .acs: the frames are read at load; .acf: when the .aca is read
    QString aca; quint32 checksum = 0;  // .acf
    qint64 off = 0, size = 0;           // .acs
};
struct State { QString name; QStringList anims; };

struct ImageRef {                       // where the pixels are, decoded on first use
    const QByteArray *src = nullptr;    // the file (.acs) or the .aca block that holds it
    qint64 off = 0, len = 0; int w = 0, h = 0; bool compressed = false; bool dib = false;
};

class Character {
public:
    QString path, error;
    bool acf = false;
    bool v15 = false;                   // a character of Agent 1.5 (an OLE storage .acs, or .acf + .aaf)
    quint16 major = 0, minor = 0, setMajor = 0, setMinor = 0;
    QString guid; int width = 0, height = 0, transparent = 0; quint32 flags = 0;
    Voice voice; Balloon balloon; QVector<QRgb> palette; QImage tray;
    QVector<Loc> locs; QVector<State> states; QVector<Anim> anims;

    int load(const QString &file);
    const Loc *localized(quint16 lang) const;     // the language, else its primary language, else English, else the first
    int animationIndex(const QString &name) const { return index.value(name.toUpper(), -1); }
    const Anim *animation(const QString &name, int *err = nullptr);    // reads the .aca of an .acf now
    QImage image(quint32 i);                       // ARGB32, the transparent colour transparent
    QImage render(const Anim &a, int frame, int mouth = -1);
    QByteArray sound(int i) const { return i >= 0 && i < sounds.size() ? sounds[i] : QByteArray(); }
    int imageCount() const { return imgs.size(); }
    int soundCount() const { return sounds.size(); }

private:
    QByteArray file;                    // the .acs, or the character data of the .acf
    QList<QByteArray> blocks;           // the .aca blocks that hold images (QList: stable addresses of the items? no: by index)
    QVector<ImageRef> imgs; QHash<quint32, QImage> cache;
    QVector<QByteArray> sounds; QHash<QString, int> index;
    QVector<QByteArray *> owned;
    int fail(int e, const QString &m) { error = m; return e; }
    bool readLocs(Reader &r, bool nul);
    bool readStates(Reader &r, bool nul);
    bool readPalette(Reader &r);
    bool readFrames(Reader &r, Anim &a, quint32 imgBase, quint32 sndBase, bool aca, const QByteArray *src, bool v15 = false);
    int loadAcs();
    int loadAcf();
    int loadAca(Anim &a);
    int loadOle();
    QHash<QString, QByteArray> streams;  // Agent 1.5 .acs: the streams of its OLE storage (lower-case names)

    QImage trayIcon(Reader &r);
public:
    ~Character() { for (QByteArray *b : owned) delete b; }
};

inline bool Character::readLocs(Reader &r, bool nul)
{
    quint16 n = r.u16();
    for (quint16 i = 0; i < n && !r.bad; i++) {
        Loc l; l.lang = r.u16(); l.name = r.str(nul); l.desc = r.str(nul); l.extra = r.str(nul);
        locs.append(l);
    }
    return !r.bad;
}

inline bool Character::readStates(Reader &r, bool nul)
{
    quint16 n = r.u16();
    for (quint16 i = 0; i < n && !r.bad; i++) {
        State s; s.name = r.str(nul);
        quint16 k = r.u16();
        for (quint16 j = 0; j < k && !r.bad; j++) s.anims << r.str(nul);
        states.append(s);
    }
    return !r.bad;
}

inline bool Character::readPalette(Reader &r)
{
    quint32 n = r.u32();
    if (n > 256) { r.bad = true; return false; }
    for (quint32 i = 0; i < n && !r.bad; i++) {
        quint8 bl = r.u8(), g = r.u8(), rd = r.u8(); r.u8();
        palette.append(qRgb(rd, g, bl));
    }
    while (palette.size() < 256) palette.append(qRgb(0, 0, 0));
    return !r.bad;
}

// the frames of an animation; imgBase/sndBase: where the images/sounds of an .aca start in imgs/sounds
inline bool Character::readFrames(Reader &r, Anim &a, quint32 imgBase, quint32 sndBase, bool aca, const QByteArray *src, bool v15)
{
    quint16 nf = r.u16();
    for (quint16 f = 0; f < nf && !r.bad; f++) {
        Frame fr;
        if (aca) {
            FrameImage fi; quint16 im = r.u16(); fi.img = imgBase + im;
            quint16 sn = r.u16(); fr.sound = sn == 0xFFFF ? -1 : (int)(sndBase + sn);
            fr.dur = r.u16(); r.u32(); fr.exit = v15 ? -1 : r.s16();      // Agent 1.5: no exit branches
            fr.images.append(fi);
        } else {
            quint16 ni = r.u16();
            for (quint16 i = 0; i < ni && !r.bad; i++) {
                FrameImage fi; fi.img = imgBase + r.u32(); fi.x = r.s16(); fi.y = r.s16();
                fr.images.append(fi);
            }
            quint16 sn = r.u16(); fr.sound = sn == 0xFFFF ? -1 : (int)(sndBase + sn);
            fr.dur = r.u16(); fr.exit = r.s16();
        }
        quint8 nb = r.u8();
        for (quint8 i = 0; i < nb && !r.bad; i++) { Branch b; b.frame = r.u16(); b.prob = r.u16(); fr.branches.append(b); }
        quint8 no = r.u8();
        // .aca: the overlays of a frame share one "replace the top image" flag and its base image (the frame
        // without its top image: DATABLOCK image, DATABLOCK region), read once before them (the specification has
        // them in every overlay; the files of the Agent Character Editor 2.1 do not)
        bool acaReplace = false; quint32 baseImg = 0;
        if (aca && no && !v15) {
            acaReplace = r.u8() != 0;
            if (acaReplace) {
                ImageRef ir; ir.src = src; quint32 k = r.u32(); ir.off = r.p; ir.len = k; ir.dib = true; r.skip(k);
                k = r.u32(); r.skip(k);
                baseImg = imgs.size(); imgs.append(ir);
            }
        }
        for (quint8 i = 0; i < no && !r.bad; i++) {
            Overlay o;
            if (aca) {
                // then each: BYTE type, ULONG size, BYTE ?, BYTE region flag, x, y, w, h, the 8-bit image, [region]
                o.replace = acaReplace;
                if (acaReplace && fr.images.size() == 1) fr.images.append(fr.images[0]), fr.images[1].img = baseImg;
                o.type = r.u8();
                quint32 sz = r.u32(); r.u8(); quint8 rf = v15 ? 0 : r.u8();       // 1.5: no region
                o.x = r.s16(); o.y = r.s16(); o.w = r.u16(); o.h = r.u16();
                ImageRef ir; ir.src = src; ir.off = r.p; ir.len = sz; ir.w = o.w; ir.h = o.h; ir.dib = false;
                r.skip(sz);
                if (rf) { quint32 k = r.u32(); r.skip(k); }
                o.img = imgs.size(); imgs.append(ir);
            } else {
                o.type = r.u8(); o.replace = r.u8() != 0; o.img = imgBase + r.u16(); r.u8();
                quint8 rf = r.u8();
                o.x = r.s16(); o.y = r.s16(); o.w = r.u16(); o.h = r.u16();
                if (rf) { quint32 k = r.u32(); r.skip(k); }
            }
            fr.overlays.append(o);
        }
        a.frames.append(fr);
    }
    return !r.bad;
}

inline QImage Character::trayIcon(Reader &r)
{
    // TRAYICON: ULONG size, the monochrome ICONIMAGE (the AND mask), ULONG size, the colour ICONIMAGE (XOR)
    auto dib = [](const QByteArray &d, int &w, int &h, int &bpp, QVector<QRgb> &pal, const uchar *&bits) -> bool {
        Reader q(d);
        quint32 hs = q.u32(); w = q.s32(); h = q.s32(); q.u16(); bpp = q.u16(); q.u32(); q.u32(); q.u32(); q.u32();
        quint32 used = q.u32(); q.u32();
        if (q.bad || hs < 40 || w <= 0 || w > 256 || h == 0 || (bpp != 1 && bpp != 4 && bpp != 8 && bpp != 24 && bpp != 32)) return false;
        q.p = hs;
        int np = bpp <= 8 ? (used ? (int)used : 1 << bpp) : 0;
        for (int i = 0; i < np; i++) { quint8 bl = q.u8(), g = q.u8(), rd = q.u8(); q.u8(); pal.append(qRgb(rd, g, bl)); }
        if (q.bad) return false;
        bits = (const uchar *)d.constData() + q.p;
        h = qAbs(h);
        qint64 need = (qint64)((w * bpp + 31) / 32 * 4) * h;
        return q.p + need <= d.size() || q.p + need / 2 <= d.size();
    };
    quint32 ms = r.u32(); QByteArray mono = r.raw(ms);
    quint32 cs = r.u32(); QByteArray col = r.raw(cs);
    if (r.bad) return QImage();
    int w, h, bpp, mw, mh, mbpp; QVector<QRgb> pal, mpal; const uchar *bits = nullptr, *mbits = nullptr;
    if (!dib(col, w, h, bpp, pal, bits) || !dib(mono, mw, mh, mbpp, mpal, mbits)) return QImage();
    if (mh >= 2 * h) mh = h;
    int stride = (w * bpp + 31) / 32 * 4, mstride = (mw * mbpp + 31) / 32 * 4;
    qint64 cend = (qint64)stride * h, mend = (qint64)mstride * mh;
    if (bits + cend > (const uchar *)col.constData() + col.size()) h = (int)(((const uchar *)col.constData() + col.size() - bits) / stride);
    if (mbits + mend > (const uchar *)mono.constData() + mono.size()) mh = (int)(((const uchar *)mono.constData() + mono.size() - mbits) / mstride);
    QImage img(w, h, QImage::Format_ARGB32);
    for (int y = 0; y < h; y++) {
        const uchar *row = bits + (qint64)(h - 1 - y) * stride;
        for (int x = 0; x < w; x++) {
            QRgb c;
            switch (bpp) {
            case 1: c = pal.value((row[x >> 3] >> (7 - (x & 7))) & 1); break;
            case 4: c = pal.value((row[x >> 1] >> ((x & 1) ? 0 : 4)) & 15); break;
            case 8: c = pal.value(row[x]); break;
            case 24: c = qRgb(row[3 * x + 2], row[3 * x + 1], row[3 * x]); break;
            default: c = qRgb(row[4 * x + 2], row[4 * x + 1], row[4 * x]); break;
            }
            bool clear = false;
            if (y < mh && x < mw && mbpp == 1) {
                const uchar *mrow = mbits + (qint64)(mh - 1 - y) * mstride;
                clear = (mrow[x >> 3] >> (7 - (x & 7))) & 1;
            }
            img.setPixel(x, y, clear ? 0u : (c | 0xFF000000u));
        }
    }
    return img;
}

inline int Character::loadAcs()
{
    Reader r(file);
    r.u32();
    qint64 cio = r.u32(), cis = r.u32(), ano = r.u32(), ans = r.u32(), imo = r.u32(), ims = r.u32(), auo = r.u32(), aus = r.u32();
    (void)cis; (void)ans; (void)ims; (void)aus;
    if (r.bad) return fail(E_CORRUPT, "header");
    Reader c(file, cio);
    minor = c.u16(); major = c.u16();
    qint64 lio = c.u32(); c.u32();
    guid = c.guid(); width = c.u16(); height = c.u16(); transparent = c.u8(); flags = c.u32();
    setMajor = c.u16(); setMinor = c.u16();
    if (flags & F_VOICE) {
        voice.on = true; voice.engine = c.guid(); voice.mode = c.guid(); voice.speed = c.u32(); voice.pitch = c.u16();
        if (c.u8()) { voice.more = true; voice.lang = c.u16(); voice.dialect = c.str(true); voice.gender = c.u16(); voice.age = c.u16(); voice.style = c.str(true); }
    }
    if (flags & F_BALLOON_ON) {
        balloon.on = true; balloon.lines = c.u8(); balloon.cpl = c.u8();
        auto cref = [&]() { quint8 rd = c.u8(), g = c.u8(), bl = c.u8(); c.u8(); return qRgb(rd, g, bl); };
        balloon.fg = cref(); balloon.bg = cref(); balloon.border = cref();
        balloon.font = c.str(true); balloon.height = c.s32(); balloon.weight = c.s32(); balloon.italic = c.u8() != 0; c.u8();
    }
    readPalette(c);
    if (c.u8()) tray = trayIcon(c);
    readStates(c, true);
    if (c.bad || width <= 0 || height <= 0) return fail(E_CORRUPT, "character info");
    Reader l(file, lio);
    if (!readLocs(l, true)) return fail(E_CORRUPT, "localized info");
    // the images: ACSLOCATOR + checksum each; an image: BYTE ?, USHORT w, USHORT h, BYTE compressed, DATABLOCK, region
    Reader im(file, imo);
    quint32 ni = im.u32();
    if (im.bad || (qint64)ni * 12 > file.size()) return fail(E_CORRUPT, "image list");
    imgs.reserve(ni);
    for (quint32 i = 0; i < ni && !im.bad; i++) {
        qint64 off = im.u32(); im.u32(); im.u32();
        Reader q(file, off);
        q.u8(); ImageRef ir; ir.src = &file; ir.w = q.u16(); ir.h = q.u16(); ir.compressed = q.u8() != 0;
        ir.len = q.u32(); ir.off = q.p;
        if (q.bad || !q.need(ir.len)) return fail(E_CORRUPT, QString("image %1").arg(i));
        imgs.append(ir);
    }
    // the sounds: ACSLOCATOR + checksum each; a RIFF WAVE
    Reader au(file, auo);
    quint32 ns = au.u32();
    if (au.bad || (qint64)ns * 12 > file.size()) return fail(E_CORRUPT, "sound list");
    for (quint32 i = 0; i < ns && !au.bad; i++) {
        qint64 off = au.u32(), sz = au.u32(); au.u32();
        if (off < 0 || sz < 0 || off + sz > file.size()) return fail(E_CORRUPT, QString("sound %1").arg(i));
        sounds.append(file.mid((int)off, (int)sz));
    }
    // the animations: STRING name, ACSLOCATOR; at it: STRING NAME, BYTE transition, STRING RETURN, the frames
    Reader an(file, ano);
    quint32 na = an.u32();
    if (an.bad || na > 100000) return fail(E_CORRUPT, "animation list");
    for (quint32 i = 0; i < na && !an.bad; i++) {
        Anim a; a.name = an.str(true); a.off = an.u32(); a.size = an.u32();
        Reader f(file, a.off);
        f.str(true); a.transition = f.u8(); a.ret = f.str(true);
        if (!readFrames(f, a, 0, 0, false, &file)) return fail(E_CORRUPT, "animation " + a.name);
        a.loaded = true;
        index.insert(a.name.toUpper(), anims.size());
        anims.append(a);
    }
    return an.bad ? fail(E_CORRUPT, "animation list") : E_OK;
}

inline int Character::loadAcf()
{
    Reader h(file);
    h.u32(); quint32 usz = h.u32(), csz = h.u32();
    if (h.bad) return fail(E_CORRUPT, "header");
    QByteArray data;
    if (csz) {
        if (!h.need(csz) || !decompress((const uchar *)file.constData() + h.p, csz, data, usz)) return fail(E_CORRUPT, "compressed data");
    } else {
        data = file.mid((int)h.p, (int)usz);
        if (data.size() != (int)usz) return fail(E_CORRUPT, "data");
    }
    file = data;
    Reader c(file);
    minor = c.u16(); major = c.u16();
    quint16 na = c.u16();
    for (quint16 i = 0; i < na && !c.bad; i++) {
        Anim a; a.name = c.str(false); a.aca = c.str(false); a.ret = c.str(false); a.checksum = c.u32();
        index.insert(a.name.toUpper(), anims.size());
        anims.append(a);
    }
    // (the specification puts the flags before the GUID; in the files of the Agent Character Editor 2.1 the GUID
    // follows the animations, and after the localized info come the same fields as in an .acs, strings without NUL)
    guid = c.guid();
    if (v15) {                          // Agent 1.5: one name, description and extra data; no animation set version
        Loc l; l.lang = 0x0009; l.name = c.str(false); l.desc = c.str(false); l.extra = c.str(false); locs.append(l);
    } else readLocs(c, false);
    width = c.u16(); height = c.u16(); transparent = c.u8(); flags = c.u32();
    if (!v15) { setMajor = c.u16(); setMinor = c.u16(); }
    if (flags & F_VOICE) {
        voice.on = true; voice.engine = c.guid(); voice.mode = c.guid(); voice.speed = c.u32(); voice.pitch = c.u16();
        if (!v15 && c.u8()) { voice.more = true; voice.lang = c.u16(); voice.dialect = c.str(false); voice.gender = c.u16(); voice.age = c.u16(); voice.style = c.str(false); }
    }
    if (flags & F_BALLOON_ON) {
        balloon.on = true; balloon.lines = c.u8(); balloon.cpl = c.u8();
        auto cref = [&]() { quint8 rd = c.u8(), g = c.u8(), bl = c.u8(); c.u8(); return qRgb(rd, g, bl); };
        balloon.fg = cref(); balloon.bg = cref(); balloon.border = cref();
        balloon.font = c.str(false); balloon.height = c.s32(); balloon.weight = c.s32(); balloon.italic = c.u8() != 0; c.u8();
    }
    readPalette(c);
    if (!v15 && c.u8()) tray = trayIcon(c);
    readStates(c, false);
    if (c.bad || width <= 0 || height <= 0) return fail(E_CORRUPT, "character info");
    return E_OK;
}

// an .aca next to the .acf: USHORT minor, USHORT major, ULONG checksum, BYTE compressed [, ULONG usize, ULONG csize],
// then the sounds (USHORT list of DATABLOCK), the images (USHORT list), BYTE transition, the frames
inline int Character::loadAca(Anim &a)
{
    QByteArray raw;
    if (!streams.isEmpty()) {                           // a stream of the Agent 1.5 .acs (anim1.aaf ...)
        auto it = streams.constFind(a.aca.toLower());
        if (it == streams.constEnd()) return fail(E_CORRUPT, a.aca);
        raw = *it;
    } else {
        QString fn = QFileInfo(path).dir().filePath(a.aca);
        QFile f(fn);
        if (!f.exists()) {                              // the case of the names on Linux
            QDir d = QFileInfo(path).dir();
            for (const QString &e : d.entryList(QDir::Files))
                if (e.compare(a.aca, Qt::CaseInsensitive) == 0) { f.setFileName(d.filePath(e)); break; }
        }
        if (!f.exists()) return fail(E_NOTFOUND, a.aca);
        if (!f.open(QIODevice::ReadOnly)) return fail(E_READ, a.aca);
        raw = f.readAll();
    }
    Reader h(raw);
    h.u16(); h.u16(); quint32 ck = h.u32(); quint8 comp = h.u8();
    (void)ck;
    QByteArray *blk = new QByteArray;
    owned.append(blk);
    if (comp) {
        quint32 usz = h.u32(), csz = h.u32();
        if (h.bad || !h.need(csz) || !decompress((const uchar *)raw.constData() + h.p, csz, *blk, usz))
            return fail(E_CORRUPT, a.aca);
    } else *blk = raw.mid((int)h.p);
    Reader r(*blk);
    quint32 sndBase = sounds.size();
    quint16 ns = r.u16();
    for (quint16 i = 0; i < ns && !r.bad; i++) { quint32 k = r.u32(); sounds.append(r.raw(k)); }
    quint32 imgBase = imgs.size();
    quint16 ni = r.u16();
    for (quint16 i = 0; i < ni && !r.bad; i++) {
        ImageRef ir; ir.src = blk; quint32 k = r.u32(); r.u8(); ir.off = r.p; ir.len = k; ir.dib = true; r.skip(k);
        quint32 rg = r.u32(); r.skip(rg);
        imgs.append(ir);
    }
    // Agent 1.5 (.aaf): no transition type (the return animation, when it has one) and no exit branches
    a.transition = v15 ? (a.ret.isEmpty() ? (int)T_NONE : (int)T_RETURN) : (int)r.u8();
    a.frames.clear();
    if (!readFrames(r, a, imgBase, sndBase, true, blk, v15)) return fail(E_CORRUPT, a.aca);
    a.loaded = true;
    return E_OK;
}

inline int Character::load(const QString &fn)
{
    path = fn;
    QFile f(fn);
    if (!f.exists()) return fail(E_NOTFOUND, fn);
    if (!f.open(QIODevice::ReadOnly)) return fail(E_READ, fn);
    file = f.readAll();
    if (file.size() < 16) return fail(E_FORMAT, fn);
    quint32 sig = qFromLittleEndian<quint32>((const uchar *)file.constData());
    if (sig == 0xABCDABC3u) return loadAcs();
    if (sig == 0xABCDABC4u) { acf = true; return loadAcf(); }
    if (sig == 0xABCDABC1u) { acf = true; v15 = true; return loadAcf(); }     // Agent 1.5 .acf (+ .aaf files)
    if (sig == 0xE011CFD0u) return loadOle();                                   // Agent 1.5 .acs
    return fail(E_FORMAT, fn);
}

// Agent 1.5 .acs: an OLE compound file (structured storage) with the streams char.acf and anim1.aaf ... (the web
// files of Agent 1.5 in one file); only reading, by the directory entries (the names are unique in it)
inline int Character::loadOle()
{
    const uchar *b = (const uchar *)file.constData();
    const qint64 n = file.size();
    if (n < 512 || qFromLittleEndian<quint32>(b + 4) != 0xE11AB1A1u) return fail(E_FORMAT, path);
    int shift = qFromLittleEndian<quint16>(b + 0x1E), mshift = qFromLittleEndian<quint16>(b + 0x20);
    if ((shift != 9 && shift != 12) || mshift != 6) return fail(E_FORMAT, path);
    const qint64 ssz = 1 << shift;
    quint32 nfat = qFromLittleEndian<quint32>(b + 0x2C), dir0 = qFromLittleEndian<quint32>(b + 0x30);
    quint32 cutoff = qFromLittleEndian<quint32>(b + 0x38), mfat0 = qFromLittleEndian<quint32>(b + 0x3C);
    quint32 difat0 = qFromLittleEndian<quint32>(b + 0x44), ndifat = qFromLittleEndian<quint32>(b + 0x48);
    const qint64 nsec = n / ssz;
    if (nfat > (quint32)nsec || ndifat > (quint32)nsec) return fail(E_CORRUPT, "storage");
    auto sector = [&](quint32 s) -> const uchar * { return ((qint64)s + 2) * ssz <= n ? b + ((qint64)s + 1) * ssz : nullptr; };
    QVector<quint32> difat;
    for (int i = 0; i < 109; i++) difat.append(qFromLittleEndian<quint32>(b + 0x4C + 4 * i));
    for (quint32 s = difat0, k = 0; k < ndifat && s < 0xFFFFFFFAu; k++) {
        const uchar *p = sector(s);
        if (!p) return fail(E_CORRUPT, "storage");
        for (qint64 i = 0; i < ssz / 4 - 1; i++) difat.append(qFromLittleEndian<quint32>(p + 4 * i));
        s = qFromLittleEndian<quint32>(p + ssz - 4);
    }
    QVector<quint32> fat;
    for (quint32 i = 0; i < nfat && (int)i < difat.size(); i++) {
        const uchar *p = sector(difat[i]);
        if (!p) return fail(E_CORRUPT, "storage");
        for (qint64 j = 0; j < ssz / 4; j++) fat.append(qFromLittleEndian<quint32>(p + 4 * j));
    }
    auto chain = [&](quint32 s, QByteArray &out) -> bool {     // the sectors of a stream (with a guard on loops)
        out.clear();
        for (int k = 0; s < 0xFFFFFFFAu; k++) {
            const uchar *p = sector(s);
            if (!p || k > fat.size() || (int)s >= fat.size()) return false;
            out.append((const char *)p, (int)ssz);
            s = fat[s];
        }
        return true;
    };
    QByteArray dir, mfat, ministream;
    if (!chain(dir0, dir) || dir.size() < 128) return fail(E_CORRUPT, "storage directory");
    if (mfat0 < 0xFFFFFFFAu && !chain(mfat0, mfat)) return fail(E_CORRUPT, "storage");
    const uchar *root = (const uchar *)dir.constData();
    if (qFromLittleEndian<quint32>(root + 0x74) < 0xFFFFFFFAu &&
        !chain(qFromLittleEndian<quint32>(root + 0x74), ministream)) return fail(E_CORRUPT, "storage");
    for (int e = 1; (e + 1) * 128 <= dir.size(); e++) {
        const uchar *d = root + e * 128;
        if (d[0x42] != 2) continue;                       // streams only
        int nl = qFromLittleEndian<quint16>(d + 0x40);
        if (nl < 2 || nl > 64) continue;
        QString name;
        for (int i = 0; i < nl / 2 - 1; i++) name += QChar(qFromLittleEndian<quint16>(d + 2 * i));
        quint32 st = qFromLittleEndian<quint32>(d + 0x74), size = qFromLittleEndian<quint32>(d + 0x78);
        QByteArray data;
        if (size < cutoff) {                              // in the mini stream (64-byte sectors, the mini FAT)
            int count = 0;
            for (quint32 s = st; s < 0xFFFFFFFAu && data.size() < (int)size; s = (4 * (qint64)s + 4 <= mfat.size()) ?
                     qFromLittleEndian<quint32>((const uchar *)mfat.constData() + 4 * s) : 0xFFFFFFFFu) {
                if (++count > mfat.size() / 4 + 1 || ((qint64)s + 1) * 64 > ministream.size()) return fail(E_CORRUPT, name);
                data.append(ministream.constData() + (qint64)s * 64, 64);
            }
        } else if (!chain(st, data)) return fail(E_CORRUPT, name);
        if (data.size() < (int)size) return fail(E_CORRUPT, name);
        data.truncate((int)size);
        streams.insert(name.toLower(), data);
    }
    auto it = streams.constFind("char.acf");
    if (it == streams.constEnd() || it->size() < 12 || qFromLittleEndian<quint32>((const uchar *)it->constData()) != 0xABCDABC1u)
        return fail(E_FORMAT, path);
    file = *it;
    v15 = true;
    return loadAcf();
}

inline const Loc *Character::localized(quint16 lang) const
{
    if (locs.isEmpty()) return nullptr;
    for (const Loc &l : locs) if (l.lang == lang) return &l;
    for (const Loc &l : locs) if ((l.lang & 0x3FF) == (lang & 0x3FF)) return &l;
    for (const Loc &l : locs) if ((l.lang & 0x3FF) == 0x09) return &l;
    return &locs.first();
}

inline const Anim *Character::animation(const QString &name, int *err)
{
    int i = animationIndex(name);
    if (i < 0) { if (err) *err = E_NOANIM; return nullptr; }
    Anim &a = anims[i];
    if (!a.loaded) {
        int e = loadAca(a);
        if (e) { if (err) *err = e; return nullptr; }
    }
    if (err) *err = E_OK;
    return &a;
}

inline QImage Character::image(quint32 i)
{
    if (i >= (quint32)imgs.size()) return QImage();
    auto it = cache.constFind(i);
    if (it != cache.constEnd()) return *it;
    const ImageRef &ir = imgs[i];
    const uchar *d = (const uchar *)ir.src->constData() + ir.off;
    int w = ir.w, h = ir.h;
    QByteArray px;
    const uchar *bits = d; qint64 avail = ir.len;
    if (ir.dib) {                       // an .aca image: a BITMAPINFOHEADER then the bits, or the bits alone
        if (ir.len >= 40 && qFromLittleEndian<quint32>(d) == 40) {
            w = qFromLittleEndian<qint32>(d + 4); h = qAbs(qFromLittleEndian<qint32>(d + 8));
            quint32 used = qFromLittleEndian<quint32>(d + 32);
            qint64 skip = 40 + (qint64)(used ? used : 0) * 4;
            bits = d + skip; avail = ir.len - skip;
        } else if (!w || !h) { w = width; h = height; }
    }
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096) return QImage();
    qint64 stride = (w + 3) & ~3, want = stride * h;
    if (ir.compressed) {
        if (!decompress(bits, avail, px, want)) return QImage();
        bits = (const uchar *)px.constData(); avail = px.size();
    }
    if (avail < want) return QImage();
    QImage img(w, h, QImage::Format_ARGB32);
    for (int y = 0; y < h; y++) {
        const uchar *row = bits + (qint64)(h - 1 - y) * stride;
        QRgb *out = (QRgb *)img.scanLine(y);
        for (int x = 0; x < w; x++) out[x] = row[x] == transparent ? 0u : (palette[row[x]] | 0xFF000000u);
    }
    if (cache.size() > 512) cache.clear();
    cache.insert(i, img);
    return img;
}

// one frame: the images last to first; a mouth overlay replaces the top image or goes over it
inline QImage Character::render(const Anim &a, int frame, int mouth)
{
    QImage out(width, height, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    if (frame < 0 || frame >= a.frames.size()) return out;
    const Frame &fr = a.frames[frame];
    const Overlay *ov = nullptr;
    if (mouth >= 0)
        for (const Overlay &o : fr.overlays) if (o.type == mouth) { ov = &o; break; }
    QPainter p(&out);
    for (int i = fr.images.size() - 1; i >= 0; i--) {
        if (i == 0 && ov && ov->replace) continue;
        p.drawImage(fr.images[i].x, fr.images[i].y, image(fr.images[i].img));
    }
    if (ov) p.drawImage(ov->x, ov->y, image(ov->img));
    p.end();
    return out;
}

} // namespace lbacs
