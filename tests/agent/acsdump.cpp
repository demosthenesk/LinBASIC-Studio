// acsdump - LinBASIC Studio, Phase 17.2: what runtime/forms/agent_acs.inc reads of a character file
// Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
//   acsdump CHARACTER.acs|.acf [--lang LANGID] [--frames ANIM OUT.png] [--all]
// prints the character (no text of it: lengths and a hash, so the expected files hold nothing of the
// character), its animations and a checksum of every frame rendered (--all), or a sheet of one animation.
#include "../../runtime/forms/agent_acs.inc"
#include <QCryptographicHash>
#include <QGuiApplication>
#include <cstdio>

static QString h(const QString &s)
{
    return s.isEmpty() ? "-" : QString("%1:%2").arg(s.size())
        .arg(QString(QCryptographicHash::hash(s.toUtf8(), QCryptographicHash::Md5).toHex().left(8)));
}

static QString ih(const QImage &img)
{
    QImage i = img.convertToFormat(QImage::Format_ARGB32);
    QCryptographicHash c(QCryptographicHash::Md5);
    for (int y = 0; y < i.height(); y++) c.addData(QByteArrayView((const char *)i.constScanLine(y), i.width() * 4));
    return QString(c.result().toHex().left(10));
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    if (argc < 2) { fprintf(stderr, "usage: acsdump FILE [--lang ID] [--frames ANIM OUT.png] [--all]\n"); return 2; }
    lbacs::Character c;
    int e = c.load(QString::fromLocal8Bit(argv[1]));
    printf("load %d %s\n", e, e ? qPrintable(c.error) : "");
    if (e) return 1;
    quint16 lang = 0x409; bool all = false; QString anim, out;
    for (int i = 2; i < argc; i++) {
        QString a = argv[i];
        if (a == "--lang" && i + 1 < argc) lang = (quint16)QString(argv[++i]).toUInt(nullptr, 0);
        else if (a == "--frames" && i + 2 < argc) { anim = argv[++i]; out = argv[++i]; }
        else if (a == "--all") all = true;
    }
    printf("kind %s%s version %d.%d set %d.%d guid %s size %dx%d transparent %d flags %08x\n", c.acf ? "acf" : "acs", c.v15 ? " (Agent 1.5)" : "",
           c.major, c.minor, c.setMajor, c.setMinor, qPrintable(c.guid), c.width, c.height, c.transparent, c.flags);
    printf("voice %d", c.voice.on);
    if (c.voice.on)
        printf(" engine %s mode %s speed %u pitch %u lang %u gender %u age %u style %s", qPrintable(c.voice.engine),
               qPrintable(c.voice.mode), c.voice.speed, c.voice.pitch, c.voice.lang, c.voice.gender, c.voice.age,
               qPrintable(h(c.voice.style)));
    printf("\nballoon %d", c.balloon.on);
    if (c.balloon.on)
        printf(" lines %d cpl %d fg %06x bg %06x border %06x font %s height %d weight %d italic %d", c.balloon.lines,
               c.balloon.cpl, c.balloon.fg & 0xFFFFFF, c.balloon.bg & 0xFFFFFF, c.balloon.border & 0xFFFFFF,
               qPrintable(c.balloon.font), c.balloon.height, c.balloon.weight, c.balloon.italic);
    printf("\npalette %d transparent %06x tray %dx%d %s\n", (int)c.palette.size(), c.palette.value(c.transparent) & 0xFFFFFF,
           c.tray.width(), c.tray.height(), c.tray.isNull() ? "-" : qPrintable(ih(c.tray)));
    printf("languages %d:", (int)c.locs.size());
    for (const lbacs::Loc &l : c.locs) printf(" %04x", l.lang);
    const lbacs::Loc *l = c.localized(lang);
    printf("\nlocalized %04x -> %04x name %s desc %s extra %s\n", lang, l ? l->lang : 0, l ? qPrintable(h(l->name)) : "-",
           l ? qPrintable(h(l->desc)) : "-", l ? qPrintable(h(l->extra)) : "-");
    printf("states %d:", (int)c.states.size());
    for (const lbacs::State &s : c.states) printf(" %s=%d", qPrintable(s.name), (int)s.anims.size());
    printf("\nimages %d sounds %d animations %d\n", c.imageCount(), c.soundCount(), (int)c.anims.size());
    int bad = 0;
    for (const lbacs::Anim &a0 : c.anims) {
        int err = 0;
        const lbacs::Anim *a = c.animation(a0.name, &err);
        if (!a) { printf("anim %s error %d %s\n", qPrintable(a0.name), err, qPrintable(c.error)); bad++; continue; }
        int ms = 0, nov = 0, nbr = 0, nsnd = 0;
        for (const lbacs::Frame &f : a->frames) { ms += f.dur * 10; nov += f.overlays.size(); nbr += f.branches.size(); nsnd += f.sound >= 0; }
        printf("anim %s transition %d return %s frames %d ms %d overlays %d branches %d sounds %d", qPrintable(a->name),
               a->transition, a->ret.isEmpty() ? "-" : qPrintable(a->ret), (int)a->frames.size(), ms, nov, nbr, nsnd);
        if (all) {
            QCryptographicHash ch(QCryptographicHash::Md5);
            for (int i = 0; i < a->frames.size(); i++) {
                QImage f = c.render(*a, i);
                ch.addData(ih(f).toLatin1());
                for (const lbacs::Overlay &o : a->frames[i].overlays) ch.addData(ih(c.render(*a, i, o.type)).toLatin1());
            }
            printf(" render %s", ch.result().toHex().left(10).constData());
        }
        printf("\n");
    }
    for (int i = 0; i < c.soundCount(); i++) {
        QByteArray s = c.sound(i);
        if (!s.startsWith("RIFF") || s.mid(8, 4) != "WAVE") { printf("sound %d not RIFF/WAVE\n", i); bad++; }
    }
    for (int i = 0; i < c.imageCount(); i++) if (c.image(i).isNull()) { printf("image %d unreadable\n", i); bad++; }
    printf("bad %d\n", bad);
    if (!anim.isEmpty()) {
        const lbacs::Anim *a = c.animation(anim);
        if (!a) { printf("no animation %s\n", qPrintable(anim)); return 1; }
        int n = (int)a->frames.size(), cols = qMin(n, 8), rows = (n + 7) / 8;
        QImage sheet(c.width * qMax(cols, 1), c.height * qMax(rows, 1), QImage::Format_ARGB32_Premultiplied);
        sheet.fill(QColor(40, 120, 200));
        QPainter p(&sheet);
        for (int i = 0; i < n; i++) {
            int mouth = a->frames[i].overlays.isEmpty() ? -1 : a->frames[i].overlays.first().type + 1;
            if (mouth > 6) mouth = -1;
            p.drawImage((i % 8) * c.width, (i / 8) * c.height, c.render(*a, i, mouth));
        }
        p.end();
        sheet.save(out);
    }
    return bad ? 1 : 0;
}
