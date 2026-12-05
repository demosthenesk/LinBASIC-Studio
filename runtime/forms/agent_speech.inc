/* agent_speech.inc - LinBASIC Studio, Phase 17.4: the voice of the Agent characters. Included by ocx_agent.inc.
 * Windows: SAPI 5 (the voices of the system, as Agent 2 on Windows 7 uses them: VB6 oracle ag5), its word
 * positions, visemes (the mouth) and the bookmarks of its XML (<bookmark mark="n"/>: the Bookmark event).
 * Linux: the espeak-ng program (run as a program, not linked: GPL), one .wav per part between bookmarks, played
 * through the MCI of the runtime; the mouth follows the loudness of the sound, the balloon its time.
 * A recorded voice (Speak's Url, a .wav) is played the same way on both. No voice there: the text only, at the
 * speed of the character. The slash tags of Agent (\Mrk=n\, \Spd=n\ ...) are left out of the speech, as Agent 2
 * does with a SAPI 5 voice; \Pau=n\ is a pause; \Map="spoken"="shown"\ speaks its first text.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QProcess>
#include <QRegularExpression>
#include <cmath>
#ifdef _WIN32
extern "C" {                                    /* agent_sapi_win.cpp (the headers of COM do not go with vbrt.h) */
int lbsapi_has_voice(const wchar_t *name);
int lbsapi_default_voice(wchar_t *buf, int n);
void *lbsapi_speak(const wchar_t *voice, int rate, const wchar_t *text, int xml);
int lbsapi_status(void *h, long *wordpos, long *wordlen, long *bookmark, int *viseme);
void lbsapi_free(void *h);
int lbsapi_voice_lang(const wchar_t *name);
int lbsapi_sysmsg(long hr, wchar_t *buf, int n);
}
#endif

enum { AGM_CLOSED = 0, AGM_WIDE1 = 1, AGM_WIDE2 = 2, AGM_WIDE3 = 3, AGM_WIDE4 = 4, AGM_MEDIUM = 5, AGM_NARROW = 6 };

/* the parts of a Speak text: what is spoken (SAPI XML kept for Windows), the bookmarks and pauses (for espeak-ng) */
struct AgSpoken {
    QString sapi;                               /* for SAPI 5: XML as given, \Pau\ as <silence> */
    struct Part { QString text; long mark = -1; int pause = 0; };   /* espeak-ng: text, then a bookmark / a pause */
    QVector<Part> parts;
    bool xml = false;
};
static AgSpoken ag_spoken(const QString &t)
{
    AgSpoken s;
    QString plain, cur;
    auto flush = [&](long mark, int pause) {
        AgSpoken::Part p; p.text = cur.simplified(); p.mark = mark; p.pause = pause;
        if (!p.text.isEmpty() || mark >= 0 || pause > 0) s.parts.push_back(p);
        cur.clear();
    };
    static const QRegularExpression bm(R"(^<\s*bookmark\s+mark\s*=\s*["']?(-?\d+)["']?\s*/?\s*>)", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression sil(R"(^<\s*silence\s+msec\s*=\s*["']?(\d+)["']?\s*/?\s*>)", QRegularExpression::CaseInsensitiveOption);
    for (int i = 0; i < t.size(); i++) {
        QChar c = t[i];
        if (c == '\\') {
            if (i + 1 < t.size() && t[i + 1] == '\\') { cur += '\\'; s.sapi += '\\'; i++; continue; }
            int e = i + 1;
            bool quote = false;
            while (e < t.size() && (t[e] != '\\' || quote)) { if (t[e] == '"') quote = !quote; e++; }
            QString tag = t.mid(i + 1, e - i - 1);
            if (tag.startsWith("map=", Qt::CaseInsensitive)) {
                QStringList q = tag.split('"');
                if (q.size() >= 2) { cur += q[1]; s.sapi += q[1].toHtmlEscaped(); }
            } else if (tag.startsWith("pau=", Qt::CaseInsensitive)) {
                int ms = tag.mid(4).toInt();
                s.sapi += QString("<silence msec=\"%1\"/>").arg(ms);
                flush(-1, ms);
            }
            i = e;
            continue;
        }
        if (c == '<') {                         /* the XML of SAPI 5 */
            int e = t.indexOf('>', i);
            if (e < 0) { cur += c; s.sapi += "&lt;"; continue; }
            QString tag = t.mid(i, e - i + 1);
            s.xml = true;
            s.sapi += tag;
            auto m = bm.match(tag);
            if (m.hasMatch()) flush(m.captured(1).toLong(), 0);
            else { auto n = sil.match(tag); if (n.hasMatch()) flush(-1, n.captured(1).toInt()); }
            i = e;
            continue;
        }
        cur += c;
        s.sapi += c == '&' ? QString("&amp;") : QString(c);
    }
    flush(-1, 0);
    return s;
}

/* a .wav: its PCM and format; the loudness of each 40 ms (the mouth) */
struct AgWave {
    int rate = 0, channels = 0, bits = 0, block = 0;
    quint32 avg = 0;
    QByteArray pcm;
    bool read(const QByteArray &b)
    {
        if (b.size() < 12 || !b.startsWith("RIFF") || b.mid(8, 4) != "WAVE") return false;
        int p = 12;
        bool fmt = false;
        while (p + 8 <= b.size()) {
            QByteArray id = b.mid(p, 4);
            quint32 n = qFromLittleEndian<quint32>((const uchar *)b.constData() + p + 4);
            if (n > (quint32)b.size()) n = (quint32)(b.size() - p - 8);   /* espeak-ng --stdout: sizes of 2 GB */
            const uchar *d = (const uchar *)b.constData() + p + 8;
            if (id == "fmt " && n >= 16) {
                channels = qFromLittleEndian<quint16>(d + 2); rate = (int)qFromLittleEndian<quint32>(d + 4);
                avg = qFromLittleEndian<quint32>(d + 8); block = qFromLittleEndian<quint16>(d + 12);
                bits = qFromLittleEndian<quint16>(d + 14);
                if (qFromLittleEndian<quint16>(d) != 1) bits = 0;    /* not PCM: no loudness, only its length */
                fmt = true;
            } else if (id == "data") {
                pcm = b.mid(p + 8, (int)std::min<qint64>(n, b.size() - p - 8));
            }
            p += 8 + (int)n + (n & 1);
        }
        return fmt && avg > 0;
    }
    int ms() const { return avg ? (int)((qint64)pcm.size() * 1000 / avg) : 0; }
    QVector<float> levels(int step_ms = 40) const
    {
        QVector<float> v;
        if (!bits || !rate || !block) return v;
        int per = std::max(1, rate * step_ms / 1000);
        int n = pcm.size() / block;
        const uchar *d = (const uchar *)pcm.constData();
        for (int s = 0; s < n; s += per) {
            double sum = 0; int k = 0;
            for (int i = s; i < std::min(n, s + per); i++, k++) {
                double x = bits == 16 ? qFromLittleEndian<qint16>(d + (qint64)i * block) / 32768.0
                                      : bits == 8 ? (d[(qint64)i * block] - 128) / 128.0 : 0;
                sum += x * x;
            }
            v.push_back(k ? (float)std::sqrt(sum / k) : 0.f);
        }
        return v;
    }
    QByteArray file() const
    {
        QByteArray h("RIFF");
        auto u32 = [&](quint32 x) { char c[4]; qToLittleEndian<quint32>(x, c); h.append(c, 4); };
        auto u16 = [&](quint16 x) { char c[2]; qToLittleEndian<quint16>(x, c); h.append(c, 2); };
        u32(36 + (quint32)pcm.size()); h.append("WAVEfmt ");
        u32(16); u16(1); u16((quint16)channels); u32((quint32)rate); u32(avg); u16((quint16)block); u16((quint16)bits);
        h.append("data"); u32((quint32)pcm.size());
        return h + pcm;
    }
};

/* the voice of Linux: espeak-ng (or espeak), if it is there */
static QString ag_espeak()
{
#ifdef _WIN32
    return QString();
#else
    static QString p = [] {
        QByteArray e = qgetenv("LINBASIC_AGENT_TTS");      /* "none": no voice; or the program to use */
        if (e == "none") return QString();
        if (!e.isEmpty()) return QString::fromLocal8Bit(e);
        QString x = QStandardPaths::findExecutable("espeak-ng");
        return x.isEmpty() ? QStandardPaths::findExecutable("espeak") : x;
    }();
    return p;
#endif
}
/* the language of the character -> a voice of espeak-ng */
static QString ag_espeak_lang(int lang)
{
    switch (lang & 0x3FF) {
    case 0x09: return (lang & 0xFC00) == 0x0800 ? "en-gb" : "en-us";
    case 0x07: return "de"; case 0x0C: return "fr"; case 0x0A: return "es"; case 0x10: return "it"; case 0x08: return "el";
    case 0x13: return "nl"; case 0x16: return (lang & 0xFC00) == 0x0400 ? "pt-br" : "pt"; case 0x19: return "ru";
    case 0x15: return "pl"; case 0x1D: return "sv"; case 0x14: return "nb"; case 0x06: return "da"; case 0x0B: return "fi";
    case 0x0E: return "hu"; case 0x05: return "cs"; case 0x1F: return "tr"; case 0x04: return "cmn"; case 0x11: return "ja";
    case 0x12: return "ko"; case 0x01: return "ar"; case 0x0D: return "he"; case 0x1B: return "sk"; case 0x24: return "sl";
    case 0x1A: return "hr"; case 0x18: return "ro"; case 0x2D: return "eu"; case 0x03: return "ca";
    }
    return "en-us";
}

/* one Speak: the sound and its times */
struct AgSpeech {
    /* what to say */
    AgSpoken text;
    QString wav;                                /* a recorded voice: its file */
    int wpm = 150, pitch = 50, lang = 0x409, gender = 2;
    QString voice;                              /* TTSModeID asked for */
    bool mute = false;                          /* a character without a voice: the balloon only (VB6 oracle agf) */
    /* what happens */
    std::function<void()> started;              /* the sound begins (the balloon shows then) */
    std::function<void(double)> progress;       /* how much of the text is said (0..1) */
    std::function<void(int)> mouth;             /* AGM_* or -1 */
    std::function<void(long)> bookmark;
    std::function<void(vb_i32)> done;           /* 0, or the error of the request */
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);
    QTimer *poll = nullptr;
    QElapsedTimer clock;
    /* PCM playback */
    AgWave w;
    QVector<float> lv;
    float lvmax = 0;
    QVector<QPair<int, long>> marks;            /* ms -> bookmark */
    int mark_i = 0, total = 0;
    QString alias, tmpfile;
    QProcess *proc = nullptr;
    bool playing = false, silent = false;
#ifdef _WIN32
    void *sv = nullptr;
    long last_bm = 0;
    bool sapi_started = false;
    int sapi_len = 1, idle_ticks = 0;
#endif
    ~AgSpeech() { stop(); }
    void stop()
    {
        *alive = false;
        if (poll) { poll->stop(); poll->deleteLater(); poll = nullptr; }
        if (proc) { proc->disconnect(); proc->kill(); proc->deleteLater(); proc = nullptr; }
        if (!alias.isEmpty()) { vb_mci_send(("close " + alias).toUtf8().constData(), nullptr, 0, nullptr, nullptr); alias.clear(); }
        if (!tmpfile.isEmpty()) { QFile::remove(tmpfile); tmpfile.clear(); }
#ifdef _WIN32
        if (sv) { lbsapi_free(sv); sv = nullptr; }
#endif
    }
    void end(vb_i32 e)
    {
        if (poll) poll->stop();
        if (mouth) mouth(-1);
        auto d = done;
        done = nullptr;
        if (d) d(e);
    }
    void start(const QString &tmpdir);
    void play_pcm(const QString &tmpdir);
    void tick_pcm();
    void synth(const QString &tmpdir, int part, std::shared_ptr<AgWave> acc);
#ifdef _WIN32
    bool start_sapi();
    void tick_sapi();
#endif
};

/* the mouth for a loudness (0..1 of the loudest) */
static int ag_mouth_of(float k)
{
    if (k < 0.08f) return AGM_CLOSED;
    if (k < 0.22f) return AGM_NARROW;
    if (k < 0.38f) return AGM_MEDIUM;
    if (k < 0.55f) return AGM_WIDE1;
    if (k < 0.70f) return AGM_WIDE2;
    if (k < 0.85f) return AGM_WIDE3;
    return AGM_WIDE4;
}

void AgSpeech::start(const QString &tmpdir)
{
    std::weak_ptr<bool> a = alive;
    poll = new QTimer();
    if (!wav.isEmpty()) {                       /* a recorded voice */
        QFile f(wav);
        if (!f.open(QIODevice::ReadOnly) || !w.read(f.readAll())) { QTimer::singleShot(0, [this, a]() { if (auto s = a.lock()) if (*s) end(AGE_NOFILE); }); return; }
        play_pcm(tmpdir);
        return;
    }
#ifdef _WIN32
    if (!mute && start_sapi()) return;
#endif
    if (!mute && !ag_espeak().isEmpty()) { synth(tmpdir, 0, std::make_shared<AgWave>()); return; }
    /* no voice: the text at the speed of the character, the mouth moves */
    silent = true;
    int nwords = 0;
    for (const AgSpoken::Part &p : text.parts) nwords += p.text.split(' ', Qt::SkipEmptyParts).size();
    total = std::max(600, nwords * 60000 / std::max(60, wpm) + 300);
    int t = 0;
    for (const AgSpoken::Part &p : text.parts) {
        t += total * std::max(1, (int)p.text.size()) / std::max(1, (int)text.sapi.size());
        if (p.mark >= 0) marks.push_back({ t, p.mark });
        t += p.pause;
    }
    total += [&] { int s = 0; for (const AgSpoken::Part &p : text.parts) s += p.pause; return s; }();
    QTimer::singleShot(0, [this, a]() {
        auto s = a.lock(); if (!s || !*s) return;
        if (started) started();
        clock.start(); playing = true;
        QObject::connect(poll, &QTimer::timeout, [this]() { tick_pcm(); });
        poll->start(40);
    });
}
/* espeak-ng: the parts one after the other into one sound (the bookmarks between them) */
void AgSpeech::synth(const QString &tmpdir, int part, std::shared_ptr<AgWave> acc)
{
    std::weak_ptr<bool> a = alive;
    while (part < text.parts.size() && text.parts[part].text.isEmpty()) {   /* a bookmark / a pause without text */
        const AgSpoken::Part &p = text.parts[part];
        if (acc->rate) {
            if (p.mark >= 0) marks.push_back({ acc->ms(), p.mark });
            if (p.pause > 0) acc->pcm.append(QByteArray((int)((qint64)p.pause * acc->avg / 1000) / std::max(1, acc->block) * std::max(1, acc->block), 0));
        } else if (p.mark >= 0) marks.push_back({ 0, p.mark });
        part++;
    }
    if (part >= text.parts.size()) {
        if (!acc->rate) { silent = true; w = *acc; }
        else w = *acc;
        play_pcm(tmpdir);
        return;
    }
    QString out = QDir(tmpdir).filePath(QString("speech-%1-%2.wav").arg((quintptr)this).arg(part));
    QStringList args = { "-w", out, "-v", ag_espeak_lang(lang) + (gender == 1 ? "+f3" : ""),
                         "-s", QString::number(std::max(80, std::min(450, wpm))),
                         "-p", QString::number(std::max(0, std::min(99, pitch / 2 + 25))), "--", text.parts[part].text };
    proc = new QProcess();
    QObject::connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), [this, a, tmpdir, part, acc, out](int, QProcess::ExitStatus) {
        auto s = a.lock(); if (!s || !*s) return;
        proc->deleteLater(); proc = nullptr;
        QFile f(out);
        AgWave pw;
        if (f.open(QIODevice::ReadOnly) && pw.read(f.readAll())) {
            if (!acc->rate) { acc->rate = pw.rate; acc->channels = pw.channels; acc->bits = pw.bits; acc->block = pw.block; acc->avg = pw.avg; }
            if (pw.rate == acc->rate && pw.block == acc->block) acc->pcm.append(pw.pcm);
        }
        f.close(); QFile::remove(out);
        const AgSpoken::Part &p = text.parts[part];
        if (p.mark >= 0) marks.push_back({ acc->ms(), p.mark });
        if (p.pause > 0 && acc->avg) acc->pcm.append(QByteArray((int)((qint64)p.pause * acc->avg / 1000) / std::max(1, acc->block) * std::max(1, acc->block), 0));
        synth(tmpdir, part + 1, acc);
    });
    QObject::connect(proc, &QProcess::errorOccurred, [this, a, tmpdir, part, acc](QProcess::ProcessError e) {
        auto s = a.lock(); if (!s || !*s) return;
        if (e != QProcess::FailedToStart) return;
        proc->deleteLater(); proc = nullptr;
        synth(tmpdir, part + 1, acc);
    });
    proc->start(ag_espeak(), args);
}
void AgSpeech::play_pcm(const QString &tmpdir)
{
    std::weak_ptr<bool> a = alive;
    if (!silent && w.rate) {
        lv = w.levels();
        for (float x : lv) lvmax = std::max(lvmax, x);
        total = std::max(1, w.ms());
        tmpfile = QDir(tmpdir).filePath(QString("speak-%1.wav").arg((quintptr)this));
        QFile f(tmpfile);
        if (f.open(QIODevice::WriteOnly)) { f.write(w.file()); f.close(); }
        alias = QString("lbspeak%1").arg((quintptr)this);
        QString cmd = QString("open \"%1\" type waveaudio alias %2").arg(QDir::toNativeSeparators(tmpfile), alias);
        if (vb_mci_send(cmd.toUtf8().constData(), nullptr, 0, nullptr, nullptr)) alias.clear();
        else vb_mci_send(("play " + alias).toUtf8().constData(), nullptr, 0, nullptr, nullptr);
    } else if (!total) total = 600;
    QTimer::singleShot(0, [this, a]() {
        auto s = a.lock(); if (!s || !*s) return;
        if (started) started();
        clock.start(); playing = true;
        QObject::connect(poll, &QTimer::timeout, [this]() { tick_pcm(); });
        poll->start(40);
    });
}
void AgSpeech::tick_pcm()
{
    std::shared_ptr<bool> a = alive;
    int t = (int)clock.elapsed();
    while (mark_i < marks.size() && marks[mark_i].first <= t) {
        long id = marks[mark_i++].second;
        if (bookmark) bookmark(id);
        if (!*a) return;
    }
    if (progress) progress(std::min(1.0, t / (double)std::max(1, total)));
    if (!*a) return;
    if (mouth) {
        if (!lv.isEmpty() && lvmax > 0) { int i = t / 40; mouth(i < lv.size() ? ag_mouth_of(lv[i] / lvmax) : AGM_CLOSED); }
        else mouth(t < total ? (int)QRandomGenerator::global()->bounded(7) : AGM_CLOSED);
    }
    if (!*a) return;
    if (t >= total) end(0);
}

#ifdef _WIN32
/* the name of the voice SAPI 5 speaks with: TTSModeID (VB6 oracle ag5: "Microsoft Anna - English (United States)") */
static QString ag_sapi_default()
{
    static QString n = [] { wchar_t b[256]; return lbsapi_default_voice(b, 256) ? QString::fromWCharArray(b) : QString(); }();
    return n;
}
static bool ag_sapi_has(const QString &name) { std::wstring w = name.toStdWString(); return !name.isEmpty() && lbsapi_has_voice(w.c_str()); }
/* a voice for a character of that language: the same primary language (VB6 oracle ag5: an English character keeps
 * Anna when "Microsoft Lili - Chinese (China)" is set) */
static bool ag_sapi_fits(const QString &name, int lang)
{
    if (!ag_sapi_has(name)) return false;
    std::wstring w = name.toStdWString();
    int l = lbsapi_voice_lang(w.c_str());
    return !l || !lang || (l & 0x3ff) == (lang & 0x3ff);
}
/* the SAPI 5 viseme -> the mouth of Agent */
static int ag_viseme_mouth(int v)
{
    static const int m[22] = { AGM_CLOSED, AGM_WIDE3, AGM_WIDE4, AGM_MEDIUM, AGM_WIDE2, AGM_MEDIUM, AGM_WIDE1, AGM_NARROW,
                               AGM_MEDIUM, AGM_WIDE2, AGM_MEDIUM, AGM_WIDE3, AGM_WIDE1, AGM_NARROW, AGM_NARROW,
                               AGM_NARROW, AGM_NARROW, AGM_NARROW, AGM_NARROW, AGM_WIDE1, AGM_NARROW, AGM_CLOSED };
    return v >= 0 && v < 22 ? m[v] : AGM_CLOSED;
}
bool AgSpeech::start_sapi()
{
    /* the speed of the character (words a minute) as a rate of SAPI 5 (0: about 170) */
    long rate = (long)std::lround(10.0 * std::log((double)std::max(60, wpm) / 170.0) / std::log(3.0));
    std::wstring s = text.sapi.toStdWString(), v = voice.toStdWString();
    sapi_len = std::max(1, (int)s.size());
    sv = lbsapi_speak(v.c_str(), (int)rate, s.c_str(), text.xml ? 1 : 0);
    if (!sv) return false;
    QObject::connect(poll, &QTimer::timeout, [this]() { tick_sapi(); });
    poll->start(30);
    return true;
}
void AgSpeech::tick_sapi()
{
    std::shared_ptr<bool> a = alive;
    long wp = 0, wl = 0, bmk = 0;
    int vis = 0;
    int run = sv ? lbsapi_status(sv, &wp, &wl, &bmk, &vis) : 2;
    if (!sapi_started && run == 1) {
        sapi_started = true;
        if (started) started();
        if (!*a) return;
    }
    if (bmk) {
        if (bookmark) bookmark(bmk);
        if (!*a) return;
    }
    if (sapi_started && progress) progress(std::min(1.0, (wp + wl) / (double)sapi_len));
    if (!*a) return;
    if (sapi_started && mouth) mouth(ag_viseme_mouth(vis));
    if (!*a) return;
    /* done: after it spoke (or when it never starts: an empty text) */
    if (run == 2 && (sapi_started || ++idle_ticks > 20)) { if (!sapi_started && started) started(); if (*a) end(0); }
}
#endif

/* the voice a character speaks with (TTSModeID) */
static QString ag_voice_name(int lang, int gender)
{
#ifdef _WIN32
    (void)lang; (void)gender;
    return ag_sapi_default();
#else
    if (ag_espeak().isEmpty()) return QString();
    return QString("eSpeak NG %1%2").arg(ag_espeak_lang(lang), gender == 1 ? " (female)" : "");
#endif
}
