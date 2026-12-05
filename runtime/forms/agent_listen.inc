/* agent_listen.inc - LinBASIC Studio, Phase 17.6: voice input for the Agent characters. Included by ocx_agent.inc.
 * The Voice of a command is a grammar of Agent: words, [optional words], (one | another), "..." (any words). The
 * phrases it allows are given to a recognizer; what it heard is matched back to the command (VB6 oracle ag7: the
 * Voice of UserInput is the phrase as the grammar writes it, "please open file", "red color", "Merlin").
 * Recognizers:
 *   Windows: SAPI 5, the in-process recognizer of the system (as Agent 2 on Windows 7: "Microsoft Speech
 *            Recognizer 8.0 for Windows (English - US)") with the default audio input (agent_sapi_win.cpp).
 *   Linux:   CMU PocketSphinx (BSD), loaded when first needed (libpocketsphinx.so.3, its en-us model), the sound
 *            from parec / pw-record / arecord (16 kHz mono). A phrase of the grammar is taken only when the free
 *            dictation of the same sound agrees with it (a word in common, or a much better score): PocketSphinx
 *            forced to a grammar always finds something.
 *   $LINBASIC_AGENT_SR: "none", or a program: it gets the phrases on its input (a line each, then an empty line)
 *            and writes what it heard, a line each ("text" or "text<TAB>confidence").
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <dlfcn.h>
#endif

#ifdef _WIN32
extern "C" {                                    /* agent_sapi_win.cpp */
int lbsapi_sr_name(wchar_t *buf, int n);
void *lbsapi_sr_start(const wchar_t *phrases);
int lbsapi_sr_poll(void *h, wchar_t *buf, int n, int *conf);
void lbsapi_sr_stop(void *h);
int lbsapi_key_down(int vk);
}
#endif

/* ---------------------------------------------------------------- the grammar of Voice */
struct AgVoicePhrase {
    QStringList words;                          /* as written; "*": any words (the "..." of Agent) */
    int what = -1;                              /* what it belongs to (the caller's index) */
};
/* every phrase of a grammar (at most 500) */
static QList<QStringList> ag_voice_expand(const QString &v)
{
    QStringList tok;
    QString cur;
    auto flush = [&]() { if (!cur.isEmpty()) { tok << cur; cur.clear(); } };
    for (int i = 0; i < v.size(); i++) {
        QChar c = v[i];
        if (c == '[' || c == ']' || c == '(' || c == ')' || c == '|') { flush(); tok << QString(c); }
        else if (c == '.' && v.mid(i, 3) == "...") { flush(); tok << "*"; i += 2; }
        else if (c.isSpace() || c == ',' || c == '!' || c == '?' || c == ';' || c == ':' || c == '"') flush();
        else cur += c;
    }
    flush();
    int p = 0;
    std::function<QList<QStringList>(void)> alt, seq;
    auto cross = [](const QList<QStringList> &a, const QList<QStringList> &b) {
        QList<QStringList> o;
        for (const QStringList &x : a) for (const QStringList &y : b) { if (o.size() >= 500) return o; o << (x + y); }
        return o;
    };
    seq = [&]() {
        QList<QStringList> r{ QStringList() };
        while (p < tok.size() && tok[p] != "|" && tok[p] != ")" && tok[p] != "]") {
            QString t = tok[p++];
            if (t == "(" || t == "[") {
                QList<QStringList> in = alt();
                if (p < tok.size() && (tok[p] == ")" || tok[p] == "]")) p++;
                if (t == "[") in.prepend(QStringList());
                r = cross(r, in);
            } else r = cross(r, QList<QStringList>{ QStringList{ t } });
        }
        return r;
    };
    alt = [&]() {
        QList<QStringList> r = seq();
        while (p < tok.size() && tok[p] == "|") { p++; r += seq(); }
        return r;
    };
    QList<QStringList> all;
    while (p < tok.size()) { all += alt(); if (p < tok.size()) p++; }   /* a stray ")" or "]" */
    QList<QStringList> out;
    for (const QStringList &w : all) if (!w.isEmpty() && !out.contains(w)) out << w;
    return out;
}
static QStringList ag_voice_words(const QString &t)
{
    QString s = t.toLower();
    for (QChar &c : s) if (!c.isLetterOrNumber() && c != '\'') c = ' ';
    return s.split(' ', Qt::SkipEmptyParts);
}
/* what was heard -> the phrase (-1: none); *said: the phrase as the grammar writes it ("*": the words heard) */
static int ag_voice_match(const QList<AgVoicePhrase> &ph, const QString &heard, QString *said)
{
    QStringList h = ag_voice_words(heard);
    if (h.isEmpty()) return -1;
    std::function<bool(const QStringList &, int, int, QStringList &)> fit = [&](const QStringList &w, int i, int j, QStringList &out) {
        if (i == w.size()) return j == h.size();
        if (w[i] == "*") {
            for (int k = j + 1; k <= h.size(); k++) {
                QStringList o = out;
                o << h.mid(j, k - j).join(' ');
                if (fit(w, i + 1, k, o)) { out = o; return true; }
            }
            return false;
        }
        QStringList ww = ag_voice_words(w[i]);
        if (j + ww.size() > h.size() || h.mid(j, ww.size()) != ww) return false;
        out << w[i];
        return fit(w, i + 1, j + ww.size(), out);
    };
    for (int i = 0; i < ph.size(); i++) {
        QStringList out;
        if (fit(ph[i].words, 0, 0, out)) { if (said) *said = out.join(' '); return i; }
    }
    return -1;
}

/* ---------------------------------------------------------------- recognizers */
struct AgRecognizer {
    std::function<void(const QString &, int)> heard;    /* the words, the confidence (0..100) */
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);
    virtual ~AgRecognizer() { *alive = false; }
    virtual bool start(const QList<AgVoicePhrase> &ph) = 0;
};
static QStringList ag_sr_lines(const QList<AgVoicePhrase> &ph)
{
    QStringList l;
    for (const AgVoicePhrase &p : ph) {
        QStringList w;
        for (const QString &x : p.words) w << (x == "*" ? QString("...") : x);
        if (!l.contains(w.join(' '))) l << w.join(' ');
    }
    return l;
}

/* $LINBASIC_AGENT_SR = a program */
struct AgSrProgram : AgRecognizer {
    QProcess *proc = nullptr;
    QByteArray buf;
    QString prog;
    explicit AgSrProgram(const QString &p) : prog(p) {}
    ~AgSrProgram() override { if (proc) { proc->disconnect(); proc->kill(); proc->waitForFinished(500); delete proc; } }
    bool start(const QList<AgVoicePhrase> &ph) override
    {
        proc = new QProcess();
        std::weak_ptr<bool> a = alive;
        QObject::connect(proc, &QProcess::readyReadStandardOutput, [this, a]() {
            if (a.expired()) return;
            buf += proc->readAllStandardOutput();
            int e;
            while ((e = buf.indexOf('\n')) >= 0) {
                QString line = QString::fromUtf8(buf.left(e)).trimmed();
                buf.remove(0, e + 1);
                if (line.isEmpty()) continue;
                QStringList f = line.split('\t');
                int conf = f.size() > 1 ? f[1].toInt() : 100;
                std::shared_ptr<bool> s = a.lock();
                if (heard) heard(f[0], conf);
                if (!s || !*s) return;
            }
        });
        QStringList c = QProcess::splitCommand(prog);
        if (c.isEmpty()) return false;
        proc->start(c.takeFirst(), c);
        if (!proc->waitForStarted(3000)) return false;
        proc->write((ag_sr_lines(ph).join('\n') + "\n\n").toUtf8());
        return true;
    }
};

#ifdef _WIN32
struct AgSrSapi : AgRecognizer {
    void *h = nullptr;
    QTimer poll;
    ~AgSrSapi() override { poll.stop(); if (h) lbsapi_sr_stop(h); }
    bool start(const QList<AgVoicePhrase> &ph) override
    {
        std::wstring w = ag_sr_lines(ph).join('\n').toStdWString();
        h = lbsapi_sr_start(w.c_str());
        if (!h) return false;
        std::weak_ptr<bool> a = alive;
        QObject::connect(&poll, &QTimer::timeout, [this, a]() {
            wchar_t b[512];
            int conf = 0;
            while (!a.expired() && h && lbsapi_sr_poll(h, b, 512, &conf)) {
                std::shared_ptr<bool> s = a.lock();
                if (heard) heard(QString::fromWCharArray(b), conf);
                if (!s || !*s) return;
            }
        });
        poll.start(50);
        return true;
    }
};
static QString ag_sr_sapi_name()
{
    static QString n = [] { wchar_t b[256]; return lbsapi_sr_name(b, 256) ? QString::fromWCharArray(b) : QString(); }();
    return n;
}
#else
/* CMU PocketSphinx, loaded when first needed (the 5prealpha API of libpocketsphinx.so.3) */
struct AgSphinx {
    void *ps = nullptr;
    bool tried = false;
    QString model;
    void *(*ps_args)(void) = nullptr;
    void *(*cmd_ln_init)(void *, const void *, int, ...) = nullptr;
    void *(*ps_init)(void *) = nullptr;
    int (*ps_set_jsgf_string)(void *, const char *, const char *) = nullptr;
    int (*ps_set_search)(void *, const char *) = nullptr;
    int (*ps_start_utt)(void *) = nullptr;
    int (*ps_end_utt)(void *) = nullptr;
    int (*ps_process_raw)(void *, const short *, size_t, int, int) = nullptr;
    const char *(*ps_get_hyp)(void *, int *) = nullptr;
    unsigned char (*ps_get_in_speech)(void *) = nullptr;
    const char *(*ps_lookup_word)(void *, const char *) = nullptr;
    static QString find_model()
    {
        QStringList d;
        QString env = QString::fromLocal8Bit(qgetenv("LINBASIC_AGENT_SR_MODEL"));
        if (!env.isEmpty()) d << env;
        d << "/usr/share/pocketsphinx/model/en-us" << "/usr/local/share/pocketsphinx/model/en-us";
        for (const QString &m : d)
            if (QFileInfo::exists(m + "/en-us/mdef") && QFileInfo::exists(m + "/cmudict-en-us.dict") && QFileInfo::exists(m + "/en-us.lm.bin"))
                return m;
        return QString();
    }
    bool libs()                                 /* the library and the model are there (nothing loaded yet) */
    {
        static int ok = -1;
        if (ok < 0) {
            void *b = dlopen("libsphinxbase.so.3", RTLD_LAZY | RTLD_GLOBAL);
            void *p = b ? dlopen("libpocketsphinx.so.3", RTLD_LAZY | RTLD_GLOBAL) : nullptr;
            model = find_model();
            ok = b && p && !model.isEmpty();
            if (ok) {
                *(void **)&ps_args = dlsym(p, "ps_args");
                *(void **)&cmd_ln_init = dlsym(b, "cmd_ln_init");
                *(void **)&ps_init = dlsym(p, "ps_init");
                *(void **)&ps_set_jsgf_string = dlsym(p, "ps_set_jsgf_string");
                *(void **)&ps_set_search = dlsym(p, "ps_set_search");
                *(void **)&ps_start_utt = dlsym(p, "ps_start_utt");
                *(void **)&ps_end_utt = dlsym(p, "ps_end_utt");
                *(void **)&ps_process_raw = dlsym(p, "ps_process_raw");
                *(void **)&ps_get_hyp = dlsym(p, "ps_get_hyp");
                *(void **)&ps_get_in_speech = dlsym(p, "ps_get_in_speech");
                *(void **)&ps_lookup_word = dlsym(p, "ps_lookup_word");
                ok = ps_args && cmd_ln_init && ps_init && ps_set_jsgf_string && ps_set_search && ps_start_utt &&
                     ps_end_utt && ps_process_raw && ps_get_hyp && ps_get_in_speech && ps_lookup_word;
            }
        }
        return ok == 1;
    }
    void *decoder()                             /* about a second the first time (VB6's first Listen: 1.1 s) */
    {
        if (ps || tried || !libs()) return ps;
        tried = true;
        QByteArray hmm = (model + "/en-us").toLocal8Bit(), dict = (model + "/cmudict-en-us.dict").toLocal8Bit(),
                   lm = (model + "/en-us.lm.bin").toLocal8Bit();
        void *cfg = cmd_ln_init(nullptr, ps_args(), 1, "-hmm", hmm.constData(), "-dict", dict.constData(),
                                "-lm", lm.constData(), "-logfn", "/dev/null", (const char *)nullptr);
        if (cfg) ps = ps_init(cfg);
        return ps;
    }
};
static AgSphinx &ag_sphinx() { static AgSphinx s; return s; }
/* the program that gives the sound of the microphone: 16 kHz, 16 bit, mono, raw */
static QStringList ag_sr_capture()
{
    QString env = QString::fromLocal8Bit(qgetenv("LINBASIC_AGENT_SR_AUDIO"));
    if (!env.isEmpty()) return QProcess::splitCommand(env);
    if (!QStandardPaths::findExecutable("parec").isEmpty())
        return { "parec", "--raw", "--format=s16le", "--rate=16000", "--channels=1", "--latency-msec=50" };
    if (!QStandardPaths::findExecutable("pw-record").isEmpty())
        return { "pw-record", "--rate", "16000", "--channels", "1", "--format", "s16", "-" };
    if (!QStandardPaths::findExecutable("arecord").isEmpty())
        return { "arecord", "-q", "-f", "S16_LE", "-r", "16000", "-c", "1", "-t", "raw" };
    return {};
}
struct AgSrSphinx : AgRecognizer {
    QProcess *proc = nullptr;
    QByteArray pending;
    std::vector<short> utt;                     /* the sound of the phrase (for the dictation that checks it) */
    std::vector<short> pre;                     /* the last 0.3 s before it */
    bool speech = false;
    ~AgSrSphinx() override
    {
        if (proc) { proc->disconnect(); proc->kill(); proc->waitForFinished(500); delete proc; }
        AgSphinx &s = ag_sphinx();
        if (s.ps) s.ps_end_utt(s.ps);
    }
    static QString jsgf(const QList<AgVoicePhrase> &ph)
    {
        AgSphinx &s = ag_sphinx();
        QStringList alts;
        for (const AgVoicePhrase &p : ph) {
            QStringList w;
            bool ok = true;
            for (const QString &x : p.words) {
                if (x == "*") continue;
                for (const QString &y : ag_voice_words(x)) {
                    if (!s.ps_lookup_word(s.ps, y.toUtf8().constData())) { ok = false; break; }
                    w << y;
                }
                if (!ok) break;
            }
            if (ok && !w.isEmpty() && !alts.contains("(" + w.join(' ') + ")")) alts << "(" + w.join(' ') + ")";
        }
        if (alts.isEmpty()) return QString();
        return "#JSGF V1.0;\ngrammar agent;\npublic <cmd> = " + alts.join(" | ") + ";\n";
    }
    bool start(const QList<AgVoicePhrase> &ph) override
    {
        AgSphinx &s = ag_sphinx();
        if (!s.decoder()) return false;
        QString g = jsgf(ph);
        if (g.isEmpty() || s.ps_set_jsgf_string(s.ps, "agent", g.toUtf8().constData()) < 0) return false;
        s.ps_set_search(s.ps, "agent");
        QStringList cmd = ag_sr_capture();
        if (cmd.isEmpty()) return false;
        proc = new QProcess();
        std::weak_ptr<bool> a = alive;
        QObject::connect(proc, &QProcess::readyReadStandardOutput, [this, a]() { if (!a.expired()) feed(); });
        proc->start(cmd.takeFirst(), cmd);
        if (!proc->waitForStarted(3000)) return false;
        s.ps_start_utt(s.ps);
        return true;
    }
    void feed()
    {
        AgSphinx &s = ag_sphinx();
        pending += proc->readAllStandardOutput();
        int n = pending.size() / 2;
        if (!n) return;
        std::vector<short> v(n);
        memcpy(v.data(), pending.constData(), (size_t)n * 2);
        pending.remove(0, n * 2);
        s.ps_process_raw(s.ps, v.data(), v.size(), 0, 0);
        bool now = s.ps_get_in_speech(s.ps) != 0;
        if (now || speech) utt.insert(utt.end(), v.begin(), v.end());
        else { pre.insert(pre.end(), v.begin(), v.end()); if (pre.size() > 4800) pre.erase(pre.begin(), pre.end() - 4800); }
        if (now && !speech) { utt.insert(utt.begin(), pre.begin(), pre.end()); pre.clear(); }
        if (speech && !now) {                   /* the end of a phrase */
            s.ps_end_utt(s.ps);
            int sg = 0;
            const char *h = s.ps_get_hyp(s.ps, &sg);
            QString hg = h ? QString::fromUtf8(h) : QString();
            QString hl;
            int sl = 0;
            if (!hg.isEmpty() && s.ps_set_search(s.ps, "_default") >= 0) {     /* the free dictation of it */
                s.ps_start_utt(s.ps);
                s.ps_process_raw(s.ps, utt.data(), utt.size(), 0, 1);
                s.ps_end_utt(s.ps);
                const char *l = s.ps_get_hyp(s.ps, &sl);
                hl = l ? QString::fromUtf8(l) : QString();
                s.ps_set_search(s.ps, "agent");
            }
            utt.clear();
            speech = false;
            s.ps_start_utt(s.ps);
            if (!hg.isEmpty()) {
                QStringList a = ag_voice_words(hg), b = ag_voice_words(hl);
                int common = 0;
                for (const QString &w : a) if (b.contains(w)) common++;
                int margin = sg - sl;
                if (common > 0 || margin >= 800) {
                    int conf = common * 2 >= a.size() && margin >= 1000 ? 100 : 50;
                    std::weak_ptr<bool> al = alive;
                    if (heard) heard(hg, conf);
                    if (al.expired()) return;
                }
            }
            return;
        }
        speech = now;
    }
};
#endif

/* the recognizer of the system: its name (SRModeID), whether it can listen (SRStatus: 0 yes, 1 no sound input,
 * 4 none) and a new one for a listening */
static QString ag_sr_program()
{
    QString p = QString::fromLocal8Bit(qgetenv("LINBASIC_AGENT_SR"));
    return p.compare("none", Qt::CaseInsensitive) ? p : QString();
}
static bool ag_sr_none() { return !QString::fromLocal8Bit(qgetenv("LINBASIC_AGENT_SR")).compare("none", Qt::CaseInsensitive); }
static QString ag_sr_name()
{
    if (ag_sr_none()) return QString();
    QString p = ag_sr_program();
    if (!p.isEmpty()) return QFileInfo(QProcess::splitCommand(p).value(0)).completeBaseName();
#ifdef _WIN32
    return ag_sr_sapi_name();
#else
    return ag_sphinx().libs() ? QString("CMU PocketSphinx (English - US)") : QString();
#endif
}
static int ag_sr_status()
{
    if (ag_sr_none()) return 4;
    if (!ag_sr_program().isEmpty()) return 0;
#ifdef _WIN32
    return ag_sr_sapi_name().isEmpty() ? 4 : 0;
#else
    if (!ag_sphinx().libs()) return 4;
    return ag_sr_capture().isEmpty() ? 1 : 0;
#endif
}
static AgRecognizer *ag_sr_new()
{
    QString p = ag_sr_program();
    if (!p.isEmpty()) return new AgSrProgram(p);
#ifdef _WIN32
    return new AgSrSapi;
#else
    return new AgSrSphinx;
#endif
}

/* the listening key (Scroll Lock) held down, wherever the focus is */
#ifndef _WIN32
struct AgX11Keys {
    void *dpy = nullptr;
    int code = 0;
    int (*query)(void *, char *) = nullptr;
    bool ok = false;
    AgX11Keys()
    {
        if (QGuiApplication::platformName() != "xcb") return;
        void *x = dlopen("libX11.so.6", RTLD_LAZY);
        if (!x) return;
        void *(*open)(const char *) = nullptr;
        unsigned char (*k2c)(void *, unsigned long) = nullptr;
        *(void **)&open = dlsym(x, "XOpenDisplay");
        *(void **)&k2c = dlsym(x, "XKeysymToKeycode");
        *(void **)&query = dlsym(x, "XQueryKeymap");
        if (!open || !k2c || !query) return;
        QByteArray d = qgetenv("DISPLAY");
        dpy = open(d.isEmpty() ? nullptr : d.constData());
        if (!dpy) return;
        code = k2c(dpy, 0xff14);                /* XK_Scroll_Lock */
        ok = code > 0;
    }
};
#endif
static bool ag_listen_key()
{
#ifdef _WIN32
    return lbsapi_key_down(0x91) != 0;          /* VK_SCROLL */
#else
    static AgX11Keys k;
    if (!k.ok) return false;
    char keys[32];
    k.query(k.dpy, keys);
    return (keys[k.code / 8] >> (k.code % 8)) & 1;
#endif
}
