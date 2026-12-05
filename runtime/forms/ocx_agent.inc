/* ocx_agent.inc - the Microsoft Agent control (AgentCtl.dll, AgentObjectsCtl.Agent; Phase 17.3): the characters of
 * the user (.acs / .acf, Agent 2 and 1.5: agent_acs.inc) in windows of their own on the desktop, their request queues
 * (Show, Hide, Play, Speak, Think, MoveTo, GestureAt, Wait, Interrupt, Stop), the word balloon, the idle animations
 * and the events of AgentObjects, with the numbers and texts of its errors (VB6 oracles tests/agent/ag1, ag2, ag3).
 * Speech (17.4), the commands menu and window (17.5) and voice input (17.6) build on it. Included by ocx.inc.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "agent_acs.inc"
#include <QTemporaryDir>
#include <QPainterPath>
#include <QBitmap>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QGuiApplication>
#include <QScreen>
#include <QMenu>
#include <QTreeWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QCloseEvent>
#include <deque>
#include <memory>

/* ---------------------------------------------------------------- errors (HRESULTs of Agent, as VB6 shows them) */
enum : vb_i32 {
    AGE_INVALIDARG = (vb_i32)0x80070057, AGE_NOFILE = (vb_i32)0x80070002,
    AGE_BADID = (vb_i32)0x80042002, AGE_LOADED = (vb_i32)0x8004200B, AGE_NOANIM = (vb_i32)0x80042003,
    AGE_GETTYPE = (vb_i32)0x8004200E, AGE_BADREQ = (vb_i32)0x80042102, AGE_CMDDUP = (vb_i32)0x80042007,
    AGE_NOCMD = (vb_i32)0x80042006, AGE_LANG = (vb_i32)0x80042012,
    AGE_STOPPED = (vb_i32)0x80042108, AGE_INTERRUPTED = (vb_i32)0x8004210C, AGE_HIDDEN = (vb_i32)0x8004200A,
    AGE_AUDIO = (vb_i32)0x80042401
};
#ifdef _WIN32
extern "C" int lbsapi_sysmsg(long hr, wchar_t *buf, int n);   /* agent_sapi_win.cpp */
#endif
static QString ag_text(vb_i32 n)
{
#ifdef _WIN32
    /* the errors of the system come in the language of the system, as Agent gives them (VB6 oracle ag5) */
    if (((quint32)n >> 16) == 0x8007u) { wchar_t b[512]; if (lbsapi_sysmsg((long)n, b, 512)) return QString::fromWCharArray(b); }
#endif
    switch (n) {
    case AGE_INVALIDARG: return "The parameter is incorrect.\r\n";
    case AGE_NOFILE: return "The system cannot find the file specified.\r\n";
    case AGE_BADID: return "The character ID is not valid.\nVerify that ID has been defined and is spelled correctly.";
    case AGE_LOADED: return "The character is already loaded.\nCheck for previous Load method calls.";
    case AGE_NOANIM: return "The specified animation is not supported.\nVerify the animation name is correct.";
    case AGE_GETTYPE: return "The Get method was specified with an invalid Type parameter.\nVerify the type you specified is supported and spelled correctly.";
    case AGE_BADREQ: return "The specified Request object is not valid.";
    case AGE_CMDDUP: return "The specified command Name parameter has already been defined.";
    case AGE_NOCMD: return "The command name was not found.\nVerify that command name you specified is correct.";
    case AGE_LANG: return "The specified language for the character is not supported on this computer.";
    case AGE_STOPPED: return "The specified Request object has already been removed from the character's queue.";
    case AGE_INTERRUPTED: return "The operation was interrupted by the application.";
    case AGE_HIDDEN: return "The specified method failed because the character is hidden.";
    case AGE_AUDIO: return "The audio device cannot be accessed.\nVerify that the sound card and drivers are correctly installed.";
    }
    return QString();
}
static vbvar ag_err(vb_i32 n)
{
    vb_i32 m = vb_mark();
    vb_raise_full(n, vs(QString("Agent.Control.2")), vs(ag_text(n)));
    vb_release(m);
    return vb_v_empty();
}

#include "agent_speech.inc"
#include "agent_listen.inc"

/* ---------------------------------------------------------------- the objects of AgentObjects */
/* a VB object of the control whose members C++ answers; the object owns it (deleted with its last reference) */
struct AgObj {
    vbobj obj = nullptr;
    virtual ~AgObj() {}
    virtual vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) = 0;
    virtual vb_i32 each_count() { return 0; }
    virtual vbvar each_item(vb_i32) { return vb_v_empty(); }
};
static vbvar ag_fallback(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    AgObj *a = (AgObj *)vb_oid(o)->ext;
    *found = 1;
    if (!a) return vb_v_empty();
    bool set = kind == VBM_LET || kind == VBM_SET;
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    return a->member(lower(name), kind, set, val, set ? argc - 1 : argc, argv, found);
}
static void ag_clear(vbobj o) { delete (AgObj *)o->ext; o->ext = nullptr; }
static vb_i32 ag_each_count(vbobj o) { AgObj *a = (AgObj *)vb_oid(o)->ext; return a ? a->each_count() : 0; }
static vbvar ag_each_item(vbobj o, vb_i32 i) { AgObj *a = (AgObj *)vb_oid(o)->ext; return a ? a->each_item(i) : vb_v_empty(); }
static const vb_class *ag_class(const char *name, const char *def)
{
    static std::map<std::string, vb_class *> m;
    auto it = m.find(name);
    if (it != m.end()) return it->second;
    vb_class *c = new vb_class();
    c->name = strdup(name); c->size = (vb_i32)sizeof(vbobjh);
    c->clear = ag_clear; c->fallback = ag_fallback;
    c->defmember = def ? strdup(def) : nullptr;
    c->each_count = ag_each_count; c->each_item = ag_each_item;
    m[name] = c;
    return c;
}
/* the object of a C++ part, made with one reference of its owner */
template <class T> static T *ag_make(T *a, const char *cls, const char *def = nullptr)
{
    a->obj = vb_onew(ag_class(cls, def));
    a->obj->ext = a;
    vb_oaddref(a->obj);
    return a;
}
static bool held(vbobj o);                                  /* the program keeps a reference too (below) */

struct OcxAgent;
struct AgChar;

/* ---------------------------------------------------------------- Request */
enum { RQ_DONE = 0, RQ_FAILED = 1, RQ_PENDING = 2, RQ_INTERRUPTED = 3, RQ_RUNNING = 4 };
enum { RK_LOAD, RK_SHOW, RK_HIDE, RK_PLAY, RK_SPEAK, RK_THINK, RK_MOVE, RK_GESTURE, RK_WAIT, RK_INTERRUPT };
struct AgReq : AgObj {
    int id = 0, status = RQ_PENDING, kind = RK_PLAY;
    vb_i32 number = 0;
    AgChar *ch = nullptr;                       /* 0: the character is gone */
    QString anim, text, url;                    /* Play; Speak / Think */
    int x = 0, y = 0, speed = 1000;             /* MoveTo, GestureAt */
    bool fast = false;                          /* Show / Hide */
    int cause = 0;                              /* Hide from the menu of the character: 7 (ag6) */
    vbobj target = nullptr;                     /* Wait / Interrupt: the other request (a reference) */
    std::vector<AgReq *> waiters;               /* Wait requests (of other characters) on this one */
    bool moved = false;                         /* MoveTo of a hidden character: done when it was asked for */
    int internal = 1;                           /* the references of the control (its queue: 1) */
    bool stopping = false;                      /* Stop of the request that runs: it ends after the call */
    ~AgReq() override { if (target) { AgReq *t = (AgReq *)target->ext; if (t) t->internal--; vb_orelease(target); } }
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind; (void)val; (void)argc; (void)argv;
        if (set) { vb_raise(383); return vb_v_empty(); }
        if (n == "id") return vb_v_l(id);
        if (n == "status") return vb_v_l(status);
        if (n == "number") return vb_v_l(number);
        if (n == "description") return vstr(ag_text(number));
        *found = 0;
        return vb_v_empty();
    }
};
/* the request's object has the control's references (its queue, Stop, Wait, Interrupt: internal) and the program's */
static bool held(vbobj o) { AgReq *r = o ? (AgReq *)vb_oid(o)->ext : nullptr; return r && o->refs > r->internal; }
static void ag_keep(AgReq *r) { r->internal++; vb_oaddref(r->obj); }
static void ag_drop(AgReq *r) { vbobj o = r->obj; r->internal--; vb_orelease(o); }
static AgReq *req_of(vbvar v)
{
    if (v.vt != VT_DISPATCH || !v.u.o) return nullptr;
    vbobj o = vb_oid(v.u.o);
    return o && o->cls == ag_class("IAgentCtlRequest", nullptr) ? (AgReq *)o->ext : nullptr;
}

/* ---------------------------------------------------------------- Commands (the menu and the window: 17.5) */
struct AgCommand : AgObj {
    QString name, caption, voice, vcaption;
    bool enabled = true, visible = true;
    long confidence = -25, help = 0;
    QString conftext;
    bool gone = false;                          /* removed from its Commands */
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind; (void)argc; (void)argv;
        struct { const char *n; QString *s; } strs[] = { { "caption", &caption }, { "voice", &voice },
                                                        { "voicecaption", &vcaption }, { "confidencetext", &conftext } };
        for (auto &e : strs) if (n == e.n) { if (!set) return vstr(*e.s); *e.s = qs(vb_v2s(val)); return vb_v_empty(); }
        if (n == "enabled") { if (!set) return vbool(enabled); enabled = vb_v2l(val) != 0; return vb_v_empty(); }
        if (n == "visible") { if (!set) return vbool(visible); visible = vb_v2l(val) != 0; return vb_v_empty(); }
        if (n == "confidence") { if (!set) return vb_v_l(confidence); confidence = vb_v2l(val); return vb_v_empty(); }
        if (n == "helpcontextid") { if (!set) return vb_v_l(help); help = vb_v2l(val); return vb_v_empty(); }
        *found = 0;
        return vb_v_empty();
    }
};
struct AgCommands : AgObj {
    std::vector<AgCommand *> items;
    QString caption, voice, vcaption, fontname, defcmd;
    bool visible = true, globalvoice = true;
    long fontsize = 0, help = 0;
    ~AgCommands() override { for (AgCommand *c : items) { c->gone = true; vb_orelease(c->obj); } }
    int find(const QString &n) const
    {
        for (size_t i = 0; i < items.size(); i++) if (!items[i]->name.compare(n, Qt::CaseInsensitive)) return (int)i;
        return -1;
    }
    AgCommand *make(const QString &name, int argc, vbvar *argv, int from)
    {
        AgCommand *c = ag_make(new AgCommand, "IAgentCtlCommandEx", "caption");
        c->name = name;
        if (given(argc, argv, from)) c->caption = arg_s(argc, argv, from);
        if (given(argc, argv, from + 1)) c->voice = arg_s(argc, argv, from + 1);
        if (given(argc, argv, from + 2)) c->enabled = vb_v2l(argv[from + 2]) != 0;
        if (given(argc, argv, from + 3)) c->visible = vb_v2l(argv[from + 3]) != 0;
        return c;
    }
    vb_i32 each_count() override { return (vb_i32)items.size(); }
    vbvar each_item(vb_i32 i) override { return i >= 0 && i < (vb_i32)items.size() ? retobj(items[i]->obj) : vb_v_empty(); }
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind;
        struct { const char *n; QString *s; } strs[] = { { "caption", &caption }, { "voice", &voice },
            { "voicecaption", &vcaption }, { "fontname", &fontname }, { "defaultcommand", &defcmd } };
        for (auto &e : strs) if (n == e.n && !argc) { if (!set) return vstr(*e.s); *e.s = qs(vb_v2s(val)); return vb_v_empty(); }
        if (n == "visible") { if (!set) return vbool(visible); visible = vb_v2l(val) != 0; return vb_v_empty(); }
        if (n == "globalvoicecommandsenabled") { if (!set) return vbool(globalvoice); globalvoice = vb_v2l(val) != 0; return vb_v_empty(); }
        if (n == "fontsize") { if (!set) return vb_v_l(fontsize); fontsize = vb_v2l(val); return vb_v_empty(); }
        if (n == "helpcontextid") { if (!set) return vb_v_l(help); help = vb_v2l(val); return vb_v_empty(); }
        if (n == "count") return vb_v_l((vb_i32)items.size());
        if (n == "item" || n == "command") {
            int i = find(arg_s(argc, argv, 0));
            if (i < 0) return ag_err(AGE_NOCMD);
            return retobj(items[i]->obj);
        }
        if (n == "add" || n == "insert") {
            QString name = arg_s(argc, argv, 0);
            if (vb_errpend) return vb_v_empty();
            int pos = (int)items.size();
            if (n == "insert") {
                int r = find(arg_s(argc, argv, 1));
                if (r < 0) return ag_err(AGE_NOCMD);
                bool before = given(argc, argv, 2) ? vb_v2l(argv[2]) != 0 : true;
                pos = before ? r : r + 1;
            }
            if (name.isEmpty()) return ag_err(AGE_INVALIDARG);
            if (find(name) >= 0) return ag_err(AGE_CMDDUP);
            AgCommand *c = make(name, argc, argv, n == "insert" ? 3 : 1);
            items.insert(items.begin() + pos, c);
            return retobj(c->obj);
        }
        if (n == "remove") {
            int i = find(arg_s(argc, argv, 0));
            if (i < 0) return ag_err(AGE_NOCMD);
            items[i]->gone = true; vb_orelease(items[i]->obj);
            items.erase(items.begin() + i);
            return vb_v_empty();
        }
        if (n == "removeall") {
            for (AgCommand *c : items) { c->gone = true; vb_orelease(c->obj); }
            items.clear();
            return vb_v_empty();
        }
        *found = 0;
        return vb_v_empty();
    }
};

/* the UserInput of the Command event: a command chosen from the menu of the character (VB6 oracle ag6: Confidence
 * 100, Voice "", Count 1, no alternatives) */
struct AgUserInput : AgObj {
    QString name, charid, voice;
    long conf = 100;
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind; (void)val; (void)argc; (void)argv;
        if (set) { vb_raise(383); return vb_v_empty(); }
        if (n == "name") return vstr(name);
        if (n == "characterid") return vstr(charid);
        if (n == "confidence") return vb_v_l(conf);
        if (n == "count") return vb_v_i(1);
        if (n == "voice") return vstr(voice);
        if (n == "alt1name" || n == "alt1voice" || n == "alt2name" || n == "alt2voice") return vstr(QString());
        if (n == "alt1confidence" || n == "alt2confidence") return vb_v_l(0);
        *found = 0;
        return vb_v_empty();
    }
};
/* "&Say hello" -> "Say hello" (the Voice Commands window shows no mnemonics) */
static QString ag_nomnemonic(const QString &t)
{
    QString o;
    for (int i = 0; i < t.size(); i++) {
        if (t[i] == '&') { if (i + 1 < t.size() && t[i + 1] == '&') { o += '&'; i++; } continue; }
        o += t[i];
    }
    return o;
}

/* ---------------------------------------------------------------- AnimationNames (For Each) */
struct AgNames : AgObj {
    QStringList names;
    vb_i32 each_count() override { return (vb_i32)names.size(); }
    vbvar each_item(vb_i32 i) override { return i >= 0 && i < (vb_i32)names.size() ? vstr(names[i]) : vb_v_empty(); }
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind; (void)set; (void)val; (void)argc; (void)argv;
        if (n == "count") return vb_v_l((vb_i32)names.size());
        *found = 0;
        return vb_v_empty();
    }
};

/* ---------------------------------------------------------------- the windows of a character */
struct AgWin : QWidget {
    AgChar *ch;
    QImage frame;
    QPoint press, start;
    bool down = false, dragging = false;
    Qt::MouseButton btn = Qt::NoButton;
    explicit AgWin(AgChar *c);
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(rect(), Qt::transparent);
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        if (!frame.isNull()) p.drawImage(rect(), frame);
    }
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
};

/* the word balloon: a rounded box with a tail towards the character (a thought: bubbles), the text paced by words */
struct AgBalloonWin : QWidget {
    QString text;                               /* what is shown */
    bool think = false;
    QFont font;
    QColor fg = Qt::black, bg = QColor(255, 255, 225), border = Qt::black;
    bool tail_down = true;                      /* the balloon is above the character */
    int tail_x = 20;
    AgBalloonWin() : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
    }
    static const int TAIL = 14, PAD = 6, R = 8;
    QRect box() const { return tail_down ? QRect(0, 0, width() - 1, height() - 1 - TAIL) : QRect(0, TAIL, width() - 1, height() - 1 - TAIL); }
    QPainterPath shape() const
    {
        QRect b = box();
        QPainterPath path;
        path.addRoundedRect(QRectF(b).adjusted(0.5, 0.5, -0.5, -0.5), R, R);
        if (!think) {
            QPolygonF t;
            int y0 = tail_down ? b.bottom() : b.top(), y1 = tail_down ? height() - 1 : 0;
            t << QPointF(tail_x, y0) << QPointF(tail_x + 12, y0) << QPointF(tail_x + 2, y1);
            QPainterPath tp; tp.addPolygon(t); tp.closeSubpath();
            path = path.united(tp);
        } else {                                /* the bubbles of a thought */
            int y = tail_down ? b.bottom() + 3 : b.top() - 9;
            path.addEllipse(QRect(tail_x + 4, y, 7, 6));
            path.addEllipse(QRect(tail_x + 1, tail_down ? y + 7 : y - 6, 4, 4));
        }
        return path;
    }
    /* without a compositor the corners would be black: the window has the shape of the balloon */
    void reshape()
    {
        static const bool masks = QGuiApplication::platformName() != "offscreen" && QGuiApplication::platformName() != "minimal";
        if (!masks || width() < 2 || height() < 2) return;
        QBitmap bm(size());
        bm.fill(Qt::color0);
        QPainter p(&bm);
        p.setPen(QPen(Qt::color1, 2)); p.setBrush(Qt::color1);
        p.drawPath(shape());
        p.end();
        setMask(bm);
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(rect(), Qt::transparent);
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        QRect b = box();
        p.setPen(QPen(border, 1)); p.setBrush(bg);
        p.drawPath(shape());
        p.setPen(fg); p.setFont(font);
        p.drawText(b.adjusted(PAD, PAD - 2, -PAD, -PAD + 2), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, text);
    }
};

/* ---------------------------------------------------------------- the character */
struct AgBalloon;
struct AgChar : AgObj {
    OcxAgent *ag;
    QString id, file;                           /* the CharacterID; the file (canonical: loaded once per control) */
    lbacs::Character data;
    bool unloaded = false;
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);
    /* the objects of its members */
    AgBalloon *balloon = nullptr;
    AgCommands *commands = nullptr;
    /* where and how it is */
    int x = 0, y = 0, w = 0, h = 0;
    bool visible = false, moving = false;
    int movecause = 0, viscause = 0;
    bool idleon = true, soundon = true, autopopup = true, helpmode = false;
    long helpctx = 0, langid = 0x409;
    QString helpfile, name, desc, tts, sr;
    /* the balloon */
    bool bal_on = true, bal_visible = false, bal_bold = false, bal_italic = false, bal_strike = false, bal_under = false;
    int bal_lines = 2, bal_cpl = 32, bal_style = 0, bal_charset = 0;
    QString bal_font = "MS Shell Dlg";
    long bal_size = 10;
    QRgb bal_fg = 0, bal_bg = 0xFFFFE1, bal_border = 0;  /* COLORREF-like 0xRRGGBB */
    /* the queue */
    std::deque<AgReq *> queue;
    AgReq *cur = nullptr;
    int gen = 0;                                /* bumped by halt: the timers of a stopped request do nothing */
    /* the animation that plays */
    const lbacs::Anim *anim = nullptr;
    int fi = -1, mouth = -1;
    bool exiting = false;                       /* the animation follows its exit frames */
    bool exit_in_next = false;                  /* a stopped animation: its exit plays in the next request */
    int rest_ms = 0;                            /* what was left of its frame */
    std::function<void()> anim_done;
    const lbacs::Anim *last = nullptr;          /* the last animation played: its exit or return is still due */
    int last_fi = -1;
    bool idling = false;
    bool blank = false;                         /* shown fast with IdleOn False: nothing drawn yet (ag6) */
    int idle_level = 1, idle_count = 0;
    /* the widgets */
    AgWin *win = nullptr;
    AgBalloonWin *bw = nullptr;
    QTimer *ft = nullptr, *mt = nullptr, *it = nullptr, *bt = nullptr, *st = nullptr;
    QString say;                                /* the balloon text of a Speak / Think */
    int said = 0;                               /* words shown so far */
    QStringList words;
    QPoint move_from, move_to;
    QElapsedTimer move_clock;
    int move_ms = 0;
    std::function<void()> move_done;
    bool travel = false, travelled = false, move_anim_over = false;
    QString snd_alias;
    std::unique_ptr<AgSpeech> sp;               /* the voice of the Speak that runs (agent_speech.inc) */
    void speech_end();

    AgChar(OcxAgent *a) : ag(a) {}
    ~AgChar() override;
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override;

    /* posted work: after the method that asked for it (the events of Agent come from the message loop) */
    void post(std::function<void()> f)
    {
        std::weak_ptr<bool> a = alive;
        QTimer::singleShot(0, [a, f]() { auto s = a.lock(); if (s && *s) f(); });
    }
    bool fire(const char *ev, int argc = 0, vbvar *argv = nullptr);
    bool fire_id(const char *ev) { vbvar a = vstr(id); return fire(ev, 1, &a); }
    /* lifetime of the window parts */
    void ensure_win();
    void place();
    void show_frame(const QImage &img);
    void frame_now();
    /* the engine */
    void enqueue(AgReq *r);
    void pump();
    void begin_next();
    void start(AgReq *r);
    void run(AgReq *r);
    void finish(AgReq *r, int status, vb_i32 number = 0);
    void complete(AgReq *r, int status, vb_i32 number);
    void later(int ms, std::function<void()> f);
    void halt();                                /* the current request stops (Stop, Interrupt, Unload) */
    void play(const lbacs::Anim *a, std::function<void()> done);
    void tick();
    bool due_exit() const;
    void play_exit(std::function<void()> then);
    QString state_anim(const char *state);
    void sound(int i);
    /* the requests */
    void do_show(AgReq *r);
    void do_hide(AgReq *r);
    void do_speak(AgReq *r);
    void speak_now(AgReq *r);
    std::shared_ptr<std::function<void()>> speak_retry;
    void do_move(AgReq *r);
    void do_gesture(AgReq *r);
    void start_travel() { travel = true; move_clock.start(); mt->start(15); }
    void arrive_check()
    {
        if (!moving || !travelled || !move_anim_over) return;
        moving = false;
        if (move_done) { auto f = move_done; move_done = nullptr; f(); }
    }
    void balloon_show(bool think);
    void balloon_text();
    void balloon_hide();
    void idle_arm();
    void idle_stop();
    void popup_menu(QPoint at);                 /* the menu of the right button (17.5) */
    void fire_command(const QString &name, const QString &voice = QString(), long conf = 100, bool global = false);
    void user_hide(int cause);
    void stop_requests(const std::function<bool(AgReq *)> &which, int status, vb_i32 number);
    AgReq *new_req(int kind, int ids);
};

/* ---------------------------------------------------------------- Balloon */
struct AgBalloon : AgObj {
    AgChar *ch;
    explicit AgBalloon(AgChar *c) : ch(c) {}
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind; (void)argc; (void)argv;
        if (!ch || ch->unloaded) return ag_err(AGE_BADID);
        AgChar *c = ch;
        if (n == "enabled") { if (set) { vb_raise(383); return vb_v_empty(); } return vbool(c->bal_on); }
        if (n == "numberoflines") { if (!set) return vb_v_l(c->bal_lines); long v = vb_v2l(val); if (v < 1 || v > 128) return ag_err(AGE_INVALIDARG); c->bal_lines = (int)v; return vb_v_empty(); }
        if (n == "charsperline") { if (!set) return vb_v_l(c->bal_cpl); long v = vb_v2l(val); if (v < 8 || v > 255) return ag_err(AGE_INVALIDARG); c->bal_cpl = (int)v; return vb_v_empty(); }
        if (n == "fontname") {
            if (!set) return vstr(c->bal_font);
            QString f = qs(vb_v2s(val));
            if (f.isEmpty()) return ag_err(AGE_INVALIDARG);
            c->bal_font = f; c->balloon_text();
            return vb_v_empty();
        }
        if (n == "fontsize") {
            if (!set) return vb_v_l(c->bal_size);
            long v = vb_v2l(val);
            if (v <= 0) return ag_err(AGE_INVALIDARG);
            c->bal_size = v; c->balloon_text();
            return vb_v_empty();
        }
        struct { const char *n; bool *b; } bools[] = { { "fontbold", &c->bal_bold }, { "fontitalic", &c->bal_italic },
                                                      { "fontstrikethru", &c->bal_strike }, { "fontunderline", &c->bal_under } };
        for (auto &e : bools) if (n == e.n) { if (!set) return vbool(*e.b); *e.b = vb_v2l(val) != 0; c->balloon_text(); return vb_v_empty(); }
        if (n == "fontcharset") { if (!set) return vb_v_i((vb_i16)c->bal_charset); c->bal_charset = vb_v2l(val); return vb_v_empty(); }
        struct { const char *n; QRgb *v; } cols[] = { { "forecolor", &c->bal_fg }, { "backcolor", &c->bal_bg }, { "bordercolor", &c->bal_border } };
        for (auto &e : cols) if (n == e.n) {
            /* OLE_COLOR: 0x00BBGGRR */
            if (!set) { QRgb v = *e.v; return vb_v_l((vb_i32)(qRed(v) | (qGreen(v) << 8) | (qBlue(v) << 16))); }
            long v = vb_v2l(val); *e.v = qRgb(v & 255, (v >> 8) & 255, (v >> 16) & 255); c->balloon_text();
            return vb_v_empty();
        }
        if (n == "visible") {
            if (!set) return vbool(c->bal_visible);
            bool v = vb_v2l(val) != 0;
            if (!v && c->bal_visible) c->post([c]() { c->balloon_hide(); });
            else if (v && !c->bal_visible && c->visible && !c->say.isEmpty()) c->post([c]() { c->balloon_show(false); });
            return vb_v_empty();
        }
        if (n == "style") {
            if (!set) return vb_v_l((vb_i32)((c->bal_style & 0xFFFF) | ((c->bal_cpl & 0xFF) << 16) | ((c->bal_lines & 0xFF) << 24)));
            long v = vb_v2l(val);
            c->bal_style = (int)(v & 0xFFFF);
            if ((v >> 16) & 0xFF) c->bal_cpl = (int)((v >> 16) & 0xFF);
            if ((v >> 24) & 0xFF) c->bal_lines = (int)((v >> 24) & 0xFF);
            return vb_v_empty();
        }
        *found = 0;
        return vb_v_empty();
    }
};
enum { BS_ON = 1, BS_SIZETOTEXT = 2, BS_AUTOHIDE = 4, BS_AUTOPACE = 8 };

/* ---------------------------------------------------------------- property bags: AudioOutput, SpeechInput ... */
struct AgBag : AgObj {
    struct P { vbvar v; bool ro; };
    std::map<std::string, P> props;
    ~AgBag() override { for (auto &p : props) vb_vfree(&p.second.v); }
    void def(const char *n, vbvar v, bool ro = false) { P p{ vb_v_empty(), ro }; vb_vset(&p.v, v); props[n] = p; }
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind; (void)argc; (void)argv;
        auto it = props.find(n);
        if (it == props.end()) { *found = 0; return vb_v_empty(); }
        if (!set) return vb_vtmp(it->second.v);
        if (it->second.ro) { vb_raise(383); return vb_v_empty(); }
        vb_vset(&it->second.v, val);
        return vb_v_empty();
    }
};

/* ---------------------------------------------------------------- the control */
struct AgChars;
struct OcxAgent : Ocx {
    std::vector<AgChar *> chars;                /* loaded, in the order of Load */
    AgChars *coll = nullptr;
    AgBag *audio = nullptr, *speech = nullptr, *sheet = nullptr;
    struct AgCmdWinObj *cmdwin = nullptr;
    struct AgCmdWin *cw = nullptr;              /* the Voice Commands window */
    /* voice input (17.6): the character that listens, by the key or by Listen; what it listens for */
    AgChar *listen_ch = nullptr;
    bool listen_bykey = false, key_was = false;
    std::unique_ptr<AgRecognizer> rec;
    QTimer *listen_to = nullptr, *keypoll = nullptr;
    QWidget *tip = nullptr;
    QString heard;
    QList<AgVoicePhrase> phrases;
    QStringList phrase_cmd;                     /* for each phrase: the command, or "\x01hide" ... (a global one) */
    int next_id = 100;
    AgChar *input = nullptr;                    /* the input-active character */
    AgChar *talking = nullptr;                  /* the one that speaks: Agent has one voice at a time (ag5) */
    bool raise_errors = true;
    std::unique_ptr<QTemporaryDir> tmp;
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);
    ~OcxAgent() override;
    QWidget *make(QWidget *) override { return nullptr; }   /* no window at run time (an icon in the IDE) */
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override;
    AgChar *find(const QString &id) const
    {
        for (AgChar *c : chars) if (!c->id.compare(id, Qt::CaseInsensitive)) return c;
        return nullptr;
    }
    AgChar *find_file(const QString &f) const { for (AgChar *c : chars) if (c->file == f) return c; return nullptr; }
    vbvar load(int argc, vbvar *argv);
    vbvar unload(const QString &id);
    void set_input(AgChar *c)
    {
        if (input == c) return;
        AgChar *old = input;
        input = c;
        if (old && !old->unloaded) old->fire_id("deactivateinput");
        if (c && *c->alive) c->fire_id("activateinput");
    }
    bool sound_effects()
    {
        int f = 0;
        vbvar v = audio ? audio->member("soundeffects", VBM_GET, false, vb_v_empty(), 0, nullptr, &f) : vb_v_bool(-1);
        return vb_v2l(v) != 0;
    }
};

static AgCmdWinObj *ag_cmdwin_obj(OcxAgent *a);
static bool ag_listen_start(OcxAgent *ag, AgChar *c, bool bykey);
static void ag_listen_stop(OcxAgent *ag, int cause, bool quiet = false);
static int ag_char_srstatus(AgChar *c);
static void ag_keypoll(OcxAgent *ag);
static void ag_cmdwin_free(OcxAgent *a);

/* the folders of the characters: $LINBASIC_AGENT_CHARS (a list), the folder of Agent on Windows (%WINDIR%\msagent\
 * chars), on Linux the same place under the Windows folder of the runtime (GetWindowsDirectory: ~/.local/share/
 * linbasic-studio/windows/msagent/chars, where programs that list the characters look: ComTalk), the folder of
 * the program (LinBASIC ships no characters: the user's) */
static QStringList ag_char_dirs()
{
    QStringList d;
    QString env = QString::fromLocal8Bit(qgetenv("LINBASIC_AGENT_CHARS"));
    for (const QString &p : env.split(QDir::listSeparator(), Qt::SkipEmptyParts)) d << p;
#ifdef _WIN32
    QString win = QString::fromLocal8Bit(qgetenv("WINDIR"));
    if (!win.isEmpty()) d << win + "/msagent/chars";
#else
    QString data = QString::fromLocal8Bit(qgetenv("XDG_DATA_HOME"));
    if (data.isEmpty()) data = QDir::homePath() + "/.local/share";
    d << data + "/linbasic-studio/windows/msagent/chars";
    d << data + "/linbasic-studio/msagent/chars";       /* (the folder of 17.3) */
#endif
    d << qs(vb_app_path());
    return d;
}
static QString ag_locate(const QString &f)
{
    QString n = QString(f).replace('\\', '/');
    if (QFileInfo(n).isAbsolute() || n.startsWith("./") || n.startsWith("../"))
        return QFileInfo::exists(n) ? QFileInfo(n).canonicalFilePath() : QString();
    for (const QString &dir : ag_char_dirs()) {
        QDir d(dir);
        if (!d.exists()) continue;
        if (QFileInfo::exists(d.filePath(n))) return QFileInfo(d.filePath(n)).canonicalFilePath();
        for (const QString &e : d.entryList(QDir::Files))           /* the case of the names on Linux */
            if (!e.compare(n, Qt::CaseInsensitive)) return QFileInfo(d.filePath(e)).canonicalFilePath();
    }
    return QString();
}

/* ---------------------------------------------------------------- Characters */
struct AgChars : AgObj {
    OcxAgent *ag;
    explicit AgChars(OcxAgent *a) : ag(a) {}
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind; (void)val;
        if (!ag) return ag_err(AGE_BADID);
        if (set) { vb_raise(383); return vb_v_empty(); }
        if (n == "item" || n == "character") {
            AgChar *c = ag->find(arg_s(argc, argv, 0));
            if (vb_errpend) return vb_v_empty();
            if (!c) return ag_err(AGE_BADID);
            return retobj(c->obj);
        }
        if (n == "load") return ag->load(argc, argv);
        if (n == "unload") return ag->unload(arg_s(argc, argv, 0));
        if (n == "count") { vb_raise(438); return vb_v_empty(); }
        *found = 0;
        return vb_v_empty();
    }
};

vbvar OcxAgent::load(int argc, vbvar *argv)
{
    QString id = arg_s(argc, argv, 0);
    if (vb_errpend) return vb_v_empty();
    if (id.isEmpty()) return ag_err(AGE_INVALIDARG);
    if (find(id)) return ag_err(AGE_LOADED);
    QString key = given(argc, argv, 1) ? arg_s(argc, argv, 1) : QString();
    QString f;
    if (key.isEmpty()) {                        /* the default character: Merlin, else the first one there */
        f = ag_locate("merlin.acs");
        for (const QString &dir : ag_char_dirs()) {
            if (!f.isEmpty()) break;
            QStringList l = QDir(dir).entryList(QStringList{ "*.acs", "*.ACS" }, QDir::Files, QDir::Name);
            if (!l.isEmpty()) f = QFileInfo(QDir(dir).filePath(l.first())).canonicalFilePath();
        }
    } else if (key.startsWith("http:", Qt::CaseInsensitive) || key.startsWith("https:", Qt::CaseInsensitive)) {
        f.clear();                              /* characters from the web: not supported */
    } else f = ag_locate(key);
    int idnum = next_id++;
    if (f.isEmpty()) return ag_err(AGE_NOFILE);
    if (find_file(f)) { next_id--; return ag_err(AGE_LOADED); }
    AgChar *c = new AgChar(this);
    c->id = id; c->file = f;
    int e = c->data.load(f);
    if (e) { delete c; return ag_err(e == lbacs::E_NOTFOUND || e == lbacs::E_READ ? AGE_NOFILE : AGE_NOFILE); }
    ag_make(c, "IAgentCtlCharacterEx", nullptr);
    c->w = c->data.width; c->h = c->data.height;
    c->soundon = true; c->idleon = true;
    if (c->data.voice.on && c->data.voice.lang) c->langid = c->data.voice.lang;
    /* the name in the character's language (LanguageID), not the system's: Merlin stays English on a Greek
     * system (VB6 oracle ag1 on the Win7 VM, Agent without the Greek language component) */
    const lbacs::Loc *l = c->data.localized((quint16)c->langid);
    if (l) { c->name = l->name; c->desc = l->desc; }
    c->bal_on = c->data.balloon.on;
    if (c->data.balloon.on) {
        c->bal_lines = c->data.balloon.lines; c->bal_cpl = c->data.balloon.cpl;
        QString font = c->data.balloon.font;
        c->bal_font = font.isEmpty() || !font.compare("MS Sans Serif", Qt::CaseInsensitive) ? "MS Shell Dlg" : font;
        long hgt = c->data.balloon.height;
        c->bal_size = hgt < 0 ? (long)qRound(-hgt * 72.0 / 96.0) : hgt ? hgt : 10;
        c->bal_bold = c->data.balloon.weight >= 600; c->bal_italic = c->data.balloon.italic;
        c->bal_fg = c->data.balloon.fg & 0xFFFFFF; c->bal_bg = c->data.balloon.bg & 0xFFFFFF;
        c->bal_border = c->data.balloon.border & 0xFFFFFF;
    }
    quint32 fl = c->data.flags;
    c->bal_style = (c->bal_on ? BS_ON : 0) | (fl & lbacs::F_BALLOON_SIZETOTEXT ? BS_SIZETOTEXT : 0) |
                   (fl & lbacs::F_BALLOON_NOAUTOHIDE ? 0 : BS_AUTOHIDE) | (fl & lbacs::F_BALLOON_NOAUTOPACE ? 0 : BS_AUTOPACE);
    c->balloon = ag_make(new AgBalloon(c), "IAgentCtlBalloonEx", "enabled");
    c->commands = ag_make(new AgCommands, "IAgentCtlCommandsEx", "item");
    chars.push_back(c);
    if (!keypoll) {                             /* the listening key (17.6) */
        keypoll = new QTimer();
        OcxAgent *self = this;
        QObject::connect(keypoll, &QTimer::timeout, [self]() { ag_keypoll(self); });
        keypoll->start(50);
    }
    AgReq *r = ag_make(new AgReq, "IAgentCtlRequest", nullptr);
    r->id = idnum; r->kind = RK_LOAD; r->status = RQ_DONE; r->ch = c;
    vbvar ret = retobj(r->obj);
    r->internal = 0;
    vb_orelease(r->obj);                        /* only the program's reference */
    return ret;
}

vbvar OcxAgent::unload(const QString &id)
{
    if (vb_errpend) return vb_v_empty();
    AgChar *c = find(id);
    if (!c) return ag_err(AGE_BADID);
    chars.erase(std::find(chars.begin(), chars.end(), c));
    if (listen_ch == c) ag_listen_stop(this, 0, true);
    if (input == c) input = nullptr;
    c->unloaded = true;
    c->halt();
    for (AgReq *r : c->queue) { r->ch = nullptr; ag_drop(r); }
    c->queue.clear();
    if (c->cur) { AgReq *r = c->cur; c->cur = nullptr; r->ch = nullptr; ag_drop(r); }
    if (c->win) c->win->hide();
    if (c->bw) c->bw->hide();
    *c->alive = false;
    vb_orelease(c->obj);                        /* the program may still keep it: its members give 0x80042002 */
    return vb_v_empty();
}

OcxAgent::~OcxAgent()
{
    *alive = false;
    listen_ch = nullptr;
    rec.reset();
    delete keypoll; delete listen_to; delete tip;
    std::vector<AgChar *> v = chars;
    for (AgChar *c : v) unload(c->id);
    if (coll) { coll->ag = nullptr; vb_orelease(coll->obj); }
    for (AgBag *b : { audio, speech, sheet }) if (b) vb_orelease(b->obj);
    ag_cmdwin_free(this);
}

/* ---------------------------------------------------------------- the Voice Commands window (17.5)
 * VB6 oracle ag6 (Win7 VM): a tool window "Voice Commands - <the active character>", 200 x 200 at the bottom right
 * of the work area until moved (CommandsWindow.Left/Top/Width/Height: where it is, or was); a tree: the Commands
 * of the active character (VoiceCaption, else Caption when Commands.Voice is set, else "(command undefined)"), with
 * its commands that are enabled and have a Voice and a caption (VoiceCaption, else Caption, no mnemonics: Visible
 * does not matter here), then "Global Commands" (closed): "Close Voice Commands Window", the loaded characters,
 * "Hide". Without speech input nothing is said to it (17.6); a double click does nothing. */
struct AgCmdWin : QWidget {
    OcxAgent *ag;
    QTreeWidget *tree;
    QTimer timer;
    QString sig;
    AgChar *for_char = nullptr;
    QRect geo;                                  /* where it is / was (the frame) */
    bool placed = false;
    explicit AgCmdWin(OcxAgent *a)
        : QWidget(nullptr, Qt::Tool | Qt::WindowStaysOnTopHint | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowCloseButtonHint), ag(a)
    {
        setWindowTitle("Voice Commands");
        QVBoxLayout *l = new QVBoxLayout(this);
        l->setContentsMargins(4, 4, 4, 4);
        tree = new QTreeWidget(this);
        tree->setHeaderHidden(true);
        tree->setRootIsDecorated(false);
        tree->setIndentation(16);
        l->addWidget(tree);
        QObject::connect(&timer, &QTimer::timeout, [this]() { refresh(); });
        QScreen *sc = QGuiApplication::primaryScreen();
        QRect av = sc ? sc->availableGeometry() : QRect(0, 0, 1024, 768);
        geo = QRect(av.x() + av.width() - 200, av.y() + av.height() - 200, 200, 200);
    }
    QRect where() const { return isVisible() ? frameGeometry() : geo; }
    void open(bool on)
    {
        if (!on) { if (isVisible()) { geo = frameGeometry(); hide(); } timer.stop(); return; }
        if (isVisible()) return;
        refresh();
        if (!placed) { resize(geo.size()); move(geo.topLeft()); placed = true; }
        else { move(geo.topLeft()); }
        show();
        QRect f = frameGeometry();               /* the frame of the window manager is part of the 200 x 200 */
        if (f.size() != geo.size() && f.width() > width()) resize(geo.width() - (f.width() - width()), geo.height() - (f.height() - height()));
        timer.start(300);
    }
    void closeEvent(QCloseEvent *e) override { geo = frameGeometry(); timer.stop(); QWidget::closeEvent(e); }
    void moveEvent(QMoveEvent *e) override { if (isVisible()) geo = frameGeometry(); QWidget::moveEvent(e); }
    void resizeEvent(QResizeEvent *e) override { if (isVisible()) geo = frameGeometry(); QWidget::resizeEvent(e); }
    void refresh()
    {
        AgChar *c = ag->input && !ag->input->unloaded ? ag->input : nullptr;
        QStringList rows;
        QString title = c ? "Voice Commands - " + c->name : QString("Voice Commands");
        QString head;
        QStringList cmds;
        if (c && c->commands) {
            AgCommands *k = c->commands;
            QString cap = !k->vcaption.isEmpty() ? k->vcaption : k->caption;
            head = k->voice.isEmpty() || cap.isEmpty() ? QString("(command undefined)") : ag_nomnemonic(cap);
            for (AgCommand *m : k->items) {
                QString t = !m->vcaption.isEmpty() ? m->vcaption : m->caption;
                if (m->enabled && !m->voice.isEmpty() && !t.isEmpty()) cmds << ag_nomnemonic(t);
            }
        }
        QStringList glob{ "Close Voice Commands Window" };
        for (AgChar *o : ag->chars) glob << o->name;
        glob << "Hide";
        QString now = title + "\n" + head + "\n" + cmds.join('\t') + "\n" + glob.join('\t');
        if (now == sig) return;
        sig = now;
        setWindowTitle(title);
        bool other = c != for_char && for_char;  /* another character: its Commands selected (the first time: none) */
        for_char = c;
        tree->clear();
        QTreeWidgetItem *root = nullptr;
        if (c) {
            root = new QTreeWidgetItem(tree, QStringList{ head });
            for (const QString &t : cmds) new QTreeWidgetItem(root, QStringList{ t });
            root->setExpanded(true);
        }
        QTreeWidgetItem *g = new QTreeWidgetItem(tree, QStringList{ QString("Global Commands") });
        for (const QString &t : glob) new QTreeWidgetItem(g, QStringList{ t });
        if (other && root) tree->setCurrentItem(root);
        else tree->setCurrentItem(nullptr);
    }
};
/* CommandsWindow: Visible; where it is (read only) */
struct AgCmdWinObj : AgObj {
    OcxAgent *ag;
    explicit AgCmdWinObj(OcxAgent *a) : ag(a) {}
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind; (void)argc; (void)argv;
        if (!ag) { *found = 0; return vb_v_empty(); }
        if (!ag->cw) ag->cw = new AgCmdWin(ag);
        if (n == "visible") { if (!set) return vbool(ag->cw->isVisible()); ag->cw->open(vb_v2l(val) != 0); return vb_v_empty(); }
        QRect r = ag->cw->where();
        int v = n == "left" ? r.x() : n == "top" ? r.y() : n == "width" ? r.width() : n == "height" ? r.height() : INT_MIN;
        if (v == INT_MIN) { *found = 0; return vb_v_empty(); }
        if (set) { vb_raise(383); return vb_v_empty(); }
        return vb_v_i((vb_i16)v);
    }
};
static AgCmdWinObj *ag_cmdwin_obj(OcxAgent *a) { return ag_make(new AgCmdWinObj(a), "IAgentCtlCommandsWindow", "visible"); }
static void ag_cmdwin_free(OcxAgent *a)
{
    if (a->cmdwin) { a->cmdwin->ag = nullptr; vb_orelease(a->cmdwin->obj); a->cmdwin = nullptr; }
    delete a->cw;
    a->cw = nullptr;
}
static void ag_cmdwin_open(OcxAgent *a, bool on)
{
    if (!a->cw) a->cw = new AgCmdWin(a);
    a->cw->open(on);
}
static bool ag_cmdwin_open(OcxAgent *a) { return a->cw && a->cw->isVisible(); }

/* ---------------------------------------------------------------- voice input (17.6), VB6 oracle ag7 (Win7 VM):
 * Listen True: True, then ListenStart; the phrases of the input character's enabled commands with a Voice and the
 * global ones (the names of the characters, "hide", "open/close voice commands window"); a phrase heard: Command;
 * ListenComplete 2 about 9.5 s after ListenStart (whatever was heard), 1 at Listen False, 4 when the key is let go,
 * 6 when the character hides. Another character is the input one: SRStatus 2, Listen False. The tip under the
 * character: "-- Merlin is listening --", "for "<Commands.Caption>"", "commands."; then Heard "<phrase>"; when it
 * stops with something heard, "-- Merlin is not listening --" for a while. */
static int ag_char_srstatus(AgChar *c)
{
    if (c->ag->input && c->ag->input != c) return 2;    /* another character has the input (ag7) */
    return ag_sr_status();
}
static void ag_tip_show(OcxAgent *ag, AgChar *c, bool listening)
{
    if (!ag->tip) {
        QLabel *l = new QLabel(nullptr, Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus);
        l->setAttribute(Qt::WA_ShowWithoutActivating);
        l->setStyleSheet("QLabel { background: #ffffe1; color: black; border: 1px solid black; padding: 1px 3px; }");
        QFont f("MS Shell Dlg");
        f.setPointSize(8);
        l->setFont(f);
        ag->tip = l;
    }
    int f = 0;
    vbvar tipon = ag->speech ? ag->speech->member("listeningtip", VBM_GET, false, vb_v_empty(), 0, nullptr, &f) : vb_v_bool(-1);
    if (!vb_v2l(tipon) || !c || !c->visible) { ag->tip->hide(); return; }
    QString head = QString("-- %1 is %2listening --").arg(c->name, listening ? "" : "not ");
    QString body;
    if (!ag->heard.isEmpty()) body = QString("Heard \"%1\"").arg(ag->heard);
    else if (c->commands && !c->commands->caption.isEmpty()) body = QString("for \"%1\"\ncommands.").arg(ag_nomnemonic(c->commands->caption));
    QLabel *l = (QLabel *)ag->tip;
    l->setText(body.isEmpty() ? head : head + "\n" + body);
    l->adjustSize();
    l->move(c->x + c->w / 2 - l->width() / 2, c->y + c->h + 9);
    l->show();
}
static void ag_listen_heard(OcxAgent *ag, const QString &text, int conf)
{
    AgChar *c = ag->listen_ch;
    if (!c) return;
    QString said;
    int i = ag_voice_match(ag->phrases, text, &said);
    if (i < 0) return;                          /* not one of the phrases: nothing (ag7: "banana split") */
    QString what = ag->phrase_cmd.value(ag->phrases[i].what);
    ag->heard = said;
    ag_tip_show(ag, c, true);
    std::shared_ptr<bool> a = c->alive;
    bool global = what.startsWith(QChar(1));
    c->post([c, what, said, conf, global]() {
        c->fire_command(global ? QString() : what, said, conf, global);
        if (!*c->alive || !global) return;
        QString g = what.mid(1);
        if (g == "hide") c->user_hide(1);       /* UserHid */
        else if (g == "cw open") ag_cmdwin_open(c->ag, true);
        else if (g == "cw close") ag_cmdwin_open(c->ag, false);
        else if (g.startsWith("char ")) { AgChar *o = c->ag->find(g.mid(5)); if (o && o->visible && o != c->ag->input) c->ag->set_input(o); }
    });
}
static bool ag_listen_start(OcxAgent *ag, AgChar *c, bool bykey)
{
    ag->phrases.clear();
    ag->phrase_cmd.clear();
    auto add = [&](const QString &voice, const QString &what) {
        int k = (int)ag->phrase_cmd.size();
        ag->phrase_cmd << what;
        for (const QStringList &w : ag_voice_expand(voice)) { AgVoicePhrase p; p.words = w; p.what = k; ag->phrases << p; }
    };
    if (c->commands)
        for (AgCommand *m : c->commands->items) if (m->enabled && !m->voice.isEmpty()) add(m->voice, m->name);
    for (AgChar *o : ag->chars) add(o->name, QString(QChar(1)) + "char " + o->id);
    add("hide", QString(QChar(1)) + "hide");
    add("open voice commands window", QString(QChar(1)) + "cw open");
    add("close voice commands window", QString(QChar(1)) + "cw close");
    std::unique_ptr<AgRecognizer> r(ag_sr_new());
    r->heard = [ag](const QString &t, int conf) { ag_listen_heard(ag, t, conf); };
    if (!r->start(ag->phrases)) return false;
    ag->rec = std::move(r);
    ag->listen_ch = c;
    ag->listen_bykey = bykey;
    ag->heard.clear();
    if (!ag->listen_to) {
        ag->listen_to = new QTimer();
        ag->listen_to->setSingleShot(true);
        QObject::connect(ag->listen_to, &QTimer::timeout, [ag]() { if (ag->listen_ch && !ag->listen_bykey) ag_listen_stop(ag, 2); });
    }
    if (!bykey) ag->listen_to->start(9500);    /* ProgramTimedOut */
    c->post([ag, c]() {
        if (ag->listen_ch != c) return;
        ag_tip_show(ag, c, true);
        c->fire_id("listenstart");
    });
    return true;
}
static void ag_listen_stop(OcxAgent *ag, int cause, bool quiet)
{
    AgChar *c = ag->listen_ch;
    if (!c) return;
    ag->listen_ch = nullptr;
    ag->rec.reset();
    if (ag->listen_to) ag->listen_to->stop();
    if (ag->tip) {
        if (!ag->heard.isEmpty() && c->visible && !quiet) {
            ag_tip_show(ag, c, false);
            QPointer<QWidget> t = ag->tip;
            QTimer::singleShot(4000, [ag, t]() { if (t && !ag->listen_ch) t->hide(); });
        } else ag->tip->hide();
    }
    if (quiet) return;
    if (cause == 1) {                           /* Listen False: after the call (ag7) */
        QString id = c->id;
        c->post([c, id]() { vbvar v[2] = { vstr(id), vb_v_i(1) }; c->fire("listencomplete", 2, v); });
        return;
    }
    vbvar v[2] = { vstr(c->id), vb_v_i((vb_i16)cause) };
    c->fire("listencomplete", 2, v);
}
/* the listening key: held down, the input character listens; let go: ListenComplete 4 */
static void ag_keypoll(OcxAgent *ag)
{
    bool down = ag_listen_key();
    if (down == ag->key_was) return;
    ag->key_was = down;
    if (down) {
        AgChar *c = ag->input;
        if (c && !ag->listen_ch && ag_char_srstatus(c) == 0) ag_listen_start(ag, c, true);
    } else if (ag->listen_ch && ag->listen_bykey) ag_listen_stop(ag, 4);
}

vbvar OcxAgent::member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind;
    if (!coll) {
        coll = ag_make(new AgChars(this), "IAgentCtlCharacters", "character");
        audio = ag_make(new AgBag, "IAgentCtlAudioObjectEx", "enabled");
        audio->def("enabled", vb_v_bool(-1), true); audio->def("soundeffects", vb_v_bool(-1), true); audio->def("status", vb_v_i(0), true);
        speech = ag_make(new AgBag, "IAgentCtlSpeechInput", "enabled");
        speech->def("enabled", vb_v_bool(-1), true); speech->def("language", vstr(""), true);
        /* as VB6 gave them on Windows 7 (ag7): Installed False, Language and Engine "" though it listens */
        speech->def("hotkey", vstr("Scroll Lock"), true); speech->def("installed", vb_v_bool(0), true);
        speech->def("engine", vstr(""), true); speech->def("listeningtip", vb_v_bool(-1), true);
        sheet = ag_make(new AgBag, "IAgentCtlPropertySheet", "visible");
        sheet->def("visible", vb_v_bool(0)); sheet->def("left", vb_v_i(0), true); sheet->def("top", vb_v_i(0), true);
        sheet->def("height", vb_v_i(0), true); sheet->def("width", vb_v_i(0), true); sheet->def("page", vstr("Output"));
        cmdwin = ag_cmdwin_obj(this);
    }
    if (n == "characters") {
        if (set) { vb_raise(383); return vb_v_empty(); }
        if (argc) { int f = 1; return coll->member("item", VBM_GET, false, vb_v_empty(), argc, argv, &f); }
        return retobj(coll->obj);
    }
    if (n == "audiooutput") return retobj(audio->obj);
    if (n == "speechinput") return retobj(speech->obj);
    if (n == "propertysheet") return retobj(sheet->obj);
    if (n == "commandswindow") return retobj(cmdwin->obj);
    if (n == "connected") { if (!set) return vbool(true); return vb_v_empty(); }
    if (n == "suspended") { if (set) { vb_raise(383); return vb_v_empty(); } return vbool(false); }
    if (n == "raiserequesterrors") { if (!set) return vbool(raise_errors); raise_errors = vb_v2l(val) != 0; return vb_v_empty(); }
    if (n == "showdefaultcharacterproperties") return vb_v_empty();   /* the Agent property sheet: none here */
    *found = 0;
    return vb_v_empty();
}
static Ocx *new_agent() { return new OcxAgent; }

/* ---------------------------------------------------------------- the character: windows */
AgWin::AgWin(AgChar *c)
    : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus), ch(c)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setWindowTitle(c->name);
}
static int ag_shift() { Qt::KeyboardModifiers m = QGuiApplication::keyboardModifiers(); return (m & Qt::ShiftModifier ? 1 : 0) | (m & Qt::ControlModifier ? 2 : 0) | (m & Qt::AltModifier ? 4 : 0); }
static int ag_button(Qt::MouseButton b) { return b == Qt::LeftButton ? 1 : b == Qt::RightButton ? 2 : b == Qt::MiddleButton ? 4 : 0; }
static QPoint gpos(QMouseEvent *e) { return ev_gpos(e).toPoint(); }
void AgWin::mousePressEvent(QMouseEvent *e)
{
    down = true; dragging = false; btn = e->button();
    press = gpos(e); start = pos();
}
void AgWin::mouseMoveEvent(QMouseEvent *e)
{
    if (!down || btn != Qt::LeftButton) return;
    QPoint d = gpos(e) - press;
    if (!dragging && d.manhattanLength() >= QApplication::startDragDistance()) {
        dragging = true;
        AgChar *c = ch;
        std::shared_ptr<bool> a = c->alive;
        vbvar v[5] = { vstr(c->id), vb_v_i(1), vb_v_i((vb_i16)ag_shift()), vb_v_i((vb_i16)press.x()), vb_v_i((vb_i16)press.y()) };
        c->fire("dragstart", 5, v);
        if (!*a) return;
    }
    if (dragging) { ch->x = start.x() + d.x(); ch->y = start.y() + d.y(); move(ch->x, ch->y); ch->place(); }
}
void AgWin::mouseReleaseEvent(QMouseEvent *e)
{
    if (!down) return;
    down = false;
    AgChar *c = ch;
    std::shared_ptr<bool> a = c->alive;
    QPoint g = gpos(e);
    vbvar v[5] = { vstr(c->id), vb_v_i((vb_i16)ag_button(e->button())), vb_v_i((vb_i16)ag_shift()), vb_v_i((vb_i16)g.x()), vb_v_i((vb_i16)g.y()) };
    if (dragging) {
        dragging = false;
        c->fire("dragcomplete", 5, v);
        if (!*a) return;
        c->movecause = 1;                       /* UserMoved */
        vbvar m[4] = { vstr(c->id), vb_v_i((vb_i16)c->x), vb_v_i((vb_i16)c->y), vb_v_i(1) };
        c->fire("move", 4, m);
        return;
    }
    /* the left button makes it the input character first: DeactivateInput, ActivateInput, then Click (ag6) */
    if (e->button() == Qt::LeftButton && c->ag->input != c) { c->ag->set_input(c); if (!*a) return; }
    c->fire("click", 5, v);
    if (!*a) return;
    /* the right button: Click, then the menu of the character unless AutoPopupMenu is False (ag6) */
    if (e->button() == Qt::RightButton && c->autopopup && c->visible) c->popup_menu(g);
}
void AgWin::mouseDoubleClickEvent(QMouseEvent *e)
{
    AgChar *c = ch;
    QPoint g = gpos(e);
    vbvar v[5] = { vstr(c->id), vb_v_i((vb_i16)ag_button(e->button())), vb_v_i((vb_i16)ag_shift()), vb_v_i((vb_i16)g.x()), vb_v_i((vb_i16)g.y()) };
    c->fire("dblclick", 5, v);
}

AgChar::~AgChar()
{
    *alive = false;
    for (QTimer *t : { ft, mt, it, bt, st }) if (t) { t->stop(); t->deleteLater(); }
    if (win) win->deleteLater();
    if (bw) bw->deleteLater();
    if (!snd_alias.isEmpty()) vb_mci_send(("close " + snd_alias).toUtf8().constData(), nullptr, 0, nullptr, nullptr);
    if (balloon) { balloon->ch = nullptr; vb_orelease(balloon->obj); }
    if (commands) vb_orelease(commands->obj);
}

bool AgChar::fire(const char *ev, int argc, vbvar *argv)
{
    if (!ag || !ag->c || unloaded) return false;
    std::shared_ptr<bool> a = alive, b = ag->alive;
    vb_oaddref(obj);
    fire_ctl(ag->c, ev, argc, argv);
    bool ok = *a && *b;
    vb_orelease(obj);
    return ok;
}

void AgChar::ensure_win()
{
    if (win) return;
    win = new AgWin(this);
    bw = new AgBalloonWin;
    QTimer **ts[] = { &ft, &mt, &it, &bt, &st };
    for (QTimer **t : ts) { *t = new QTimer(); (*t)->setSingleShot(true); }
    QObject::connect(ft, &QTimer::timeout, [this]() { tick(); });
    QObject::connect(mt, &QTimer::timeout, [this]() {
        double k = move_ms > 0 ? std::min(1.0, move_clock.elapsed() / (double)move_ms) : 1.0;
        QPoint p = move_from + (move_to - move_from) * k;
        x = p.x(); y = p.y(); place();
        if (k < 1.0) mt->start(15);
        else { travelled = true; arrive_check(); }
    });
    QObject::connect(it, &QTimer::timeout, [this]() {     /* idle: IdleStart, then the animations of the idle states */
        if (cur || !queue.empty() || !visible || !idleon) return;
        if (!idling) {
            idling = true; idle_count = 0; idle_level = 1;
            if (!fire_id("idlestart")) return;
        }
        QString a = state_anim(idle_count < 6 ? "IDLINGLEVEL1" : idle_count < 14 ? "IDLINGLEVEL2" : "IDLINGLEVEL3");
        idle_count++;
        const lbacs::Anim *an = a.isEmpty() ? nullptr : data.animation(a);
        if (!an) return;
        auto go = [this, an]() { play(an, [this]() { if (idling) it->start(1500 + (int)QRandomGenerator::global()->bounded(3000)); }); };
        if (due_exit()) play_exit(go); else go();
    });
    QObject::connect(bt, &QTimer::timeout, [this]() {     /* the words of the balloon, one by one */
        if (said < words.size()) { said++; balloon_text(); }
        if (said < words.size()) bt->start(std::max(80, 60000 / std::max(60, (int)(data.voice.speed ? data.voice.speed : 150)) - 40));
    });
    QObject::connect(st, &QTimer::timeout, [this]() {     /* the mouth while speaking */
        if (!cur || cur->kind != RK_SPEAK || !anim || fi < 0) return;
        const lbacs::Frame &f = anim->frames[fi];
        if (!f.overlays.isEmpty()) mouth = f.overlays[(int)QRandomGenerator::global()->bounded(f.overlays.size())].type;
        frame_now();
        st->start(90 + (int)QRandomGenerator::global()->bounded(60));
    });
}

/* the window where the character is, the balloon above it (below when there is no room) */
void AgChar::place()
{
    if (!win) return;
    if (win->pos() != QPoint(x, y)) win->move(x, y);
    if (win->size() != QSize(w, h)) win->resize(std::max(1, w), std::max(1, h));
    if (bw && bw->isVisible()) {
        QSize s = bw->size();
        QScreen *sc = QGuiApplication::screenAt(QPoint(x + w / 2, y + h / 2));
        QRect avail = sc ? sc->availableGeometry() : QRect(0, 0, 4096, 4096);
        int bx = std::max(avail.left(), std::min(x + w / 2 - s.width() / 2, avail.right() - s.width()));
        bool above = y - s.height() >= avail.top();
        int by = above ? y - s.height() : y + h;
        bw->tail_down = above;
        bw->tail_x = std::max(10, std::min(s.width() - 24, x + w / 2 - bx - 6));
        bw->move(bx, by);
        bw->reshape();
        bw->update();
    }
}
void AgChar::show_frame(const QImage &img)
{
    if (!win) return;
    win->frame = img;
    if (blank && !img.isNull() && visible) {   /* the first picture of a character shown fast with IdleOn False */
        blank = false;
        win->show();
        if (QGuiApplication::platformName() != "offscreen") win->raise();
    }
    static const bool masks = QGuiApplication::platformName() != "offscreen" && QGuiApplication::platformName() != "minimal";
    if (masks && !img.isNull()) {               /* clicks go through where the character is not (as in Agent) */
        QImage a = img.scaled(std::max(1, w), std::max(1, h)).convertToFormat(QImage::Format_ARGB32);
        QBitmap m = QBitmap::fromImage(a.createAlphaMask());
        if (!m.isNull()) win->setMask(m);
    }
    win->update();
}
void AgChar::frame_now()
{
    if (!anim || fi < 0 || fi >= anim->frames.size()) return;
    if (anim->frames[fi].images.isEmpty()) return;   /* an empty frame (the end of an exit): the last picture stays */
    show_frame(data.render(*anim, fi, mouth));
}

/* ---------------------------------------------------------------- the character: animations */
QString AgChar::state_anim(const char *state)
{
    for (const lbacs::State &s : data.states)
        if (!s.name.compare(state, Qt::CaseInsensitive) && !s.anims.isEmpty())
            return s.anims[(int)QRandomGenerator::global()->bounded(s.anims.size())];
    return QString();
}
void AgChar::sound(int i)
{
    if (i < 0 || !soundon || !ag->sound_effects()) return;
    QByteArray wav = data.sound(i);
    if (wav.isEmpty()) return;
    if (!ag->tmp) ag->tmp.reset(new QTemporaryDir());
    if (!ag->tmp->isValid()) return;
    QString p = ag->tmp->filePath(QString("%1-%2.wav").arg((quintptr)this).arg(i));
    if (!QFileInfo::exists(p)) { QFile f(p); if (!f.open(QIODevice::WriteOnly)) return; f.write(wav); }
    if (snd_alias.isEmpty()) snd_alias = QString("lbagent%1").arg((quintptr)this);
    else vb_mci_send(("close " + snd_alias).toUtf8().constData(), nullptr, 0, nullptr, nullptr);
    QString cmd = QString("open \"%1\" type waveaudio alias %2").arg(QDir::toNativeSeparators(p), snd_alias);
    if (!vb_mci_send(cmd.toUtf8().constData(), nullptr, 0, nullptr, nullptr))
        vb_mci_send(("play " + snd_alias).toUtf8().constData(), nullptr, 0, nullptr, nullptr);
}
void AgChar::play(const lbacs::Anim *a, std::function<void()> done)
{
    ensure_win();
    ft->stop();
    anim = a; fi = 0; mouth = -1; exiting = false;
    anim_done = done;
    last = a; last_fi = 0;
    if (!a || a->frames.isEmpty()) { anim = nullptr; auto f = anim_done; anim_done = nullptr; if (f) f(); return; }
    frame_now();
    sound(a->frames[0].sound);
    ft->start(std::max(10, a->frames[0].dur * 10));
}
void AgChar::tick()
{
    if (!anim) return;
    const lbacs::Frame &f = anim->frames[fi];
    int next = fi + 1;
    bool branched = false;
    if (exiting) next = f.exit;                  /* the exit path */
    else if (!f.branches.isEmpty()) {                 /* the branching of the frame: by its probabilities */
        int r = (int)QRandomGenerator::global()->bounded(100), acc = 0;
        for (const lbacs::Branch &b : f.branches) { acc += b.prob; if (r < acc) { next = b.frame; branched = true; break; } }
    }
    if (branched && moving && !travel) start_travel();   /* the window goes when the moving part begins (ag4) */
    if (next < 0 || next >= anim->frames.size()) {   /* the end */
        auto d = anim_done;
        anim_done = nullptr;
        anim = nullptr;
        exiting = false;
        if (d) d();
        return;
    }
    fi = next;
    if (!exiting && !anim->frames[fi].images.isEmpty()) last_fi = fi;   /* (not the empty frame that ends it) */
    frame_now();
    sound(anim->frames[fi].sound);
    ft->start(std::max(10, anim->frames[fi].dur * 10));
}
/* the exit branches (Transition 1) or the return animation (Transition 0) of the last animation, before another */
bool AgChar::due_exit() const
{
    if (!last || !visible) return false;
    /* a stopped animation leaves by its exit frames whatever its transition (ag2, ag4: Read, Transition 2) */
    if (last->transition == lbacs::T_EXIT || exit_in_next)
        return last_fi >= 0 && last_fi < last->frames.size() && last->frames[last_fi].exit >= 0;
    if (last->transition == lbacs::T_RETURN) return !last->ret.isEmpty();
    return false;
}
void AgChar::play_exit(std::function<void()> then)
{
    const lbacs::Anim *a = last;
    last = nullptr;
    if (!a) { then(); return; }
    bool by_exit = last_fi >= 0 && last_fi < a->frames.size() && a->frames[last_fi].exit >= 0 &&
                   (a->transition == lbacs::T_EXIT || exit_in_next);
    if (!by_exit && a->transition == lbacs::T_RETURN) {
        const lbacs::Anim *r = data.animation(a->ret);
        if (!r || r == a) { then(); return; }
        play(r, [this, then]() { last = nullptr; then(); });
        last = nullptr;
        return;
    }
    /* the exit path: from the frame shown, by the exit frames, to the end (tick follows them while exiting) */
    ensure_win();
    ft->stop();
    int f = last_fi >= 0 && last_fi < a->frames.size() ? a->frames[last_fi].exit : -1;
    if (f < 0 || f >= a->frames.size()) { then(); return; }
    anim = a; fi = f; mouth = -1; exiting = true;
    anim_done = then;
    frame_now();
    sound(a->frames[fi].sound);
    ft->start(std::max(10, a->frames[fi].dur * 10));
}

/* ---------------------------------------------------------------- the character: the queue */
/* the IDs a request takes: Agent numbers the steps of some requests too (VB6 oracles ag1, ag2) */
AgReq *AgChar::new_req(int kind, int ids)
{
    AgReq *r = ag_make(new AgReq, "IAgentCtlRequest", nullptr);
    ag->next_id += ids;
    r->id = ag->next_id - 1; r->kind = kind; r->ch = this; r->status = RQ_PENDING;
    return r;
}
void AgChar::later(int ms, std::function<void()> f)
{
    std::weak_ptr<bool> a = alive;
    int g = gen;
    QTimer::singleShot(ms, [this, a, g, f]() { auto s = a.lock(); if (s && *s && g == gen) f(); });
}
void AgChar::enqueue(AgReq *r)
{
    queue.push_back(r);
    if (it) it->stop();
    post([this]() { pump(); });
}
void AgChar::pump()
{
    if (unloaded || cur) return;
    if (queue.empty()) { idle_arm(); return; }
    begin_next();
}
static bool animates(int k) { return k == RK_PLAY || k == RK_SPEAK || k == RK_THINK || k == RK_MOVE || k == RK_GESTURE || k == RK_HIDE; }
void AgChar::begin_next()
{
    if (cur || queue.empty() || unloaded) return;
    if (idling) {                               /* a request ends the idle animations */
        idling = false;
        if (it) it->stop();
        if (ft) ft->stop();
        anim = nullptr; anim_done = nullptr;
        if (!fire_id("idlecomplete")) return;
        if (cur || queue.empty()) return;
    }
    if (!exit_in_next && animates(queue.front()->kind) && !(queue.front()->kind == RK_MOVE && queue.front()->moved) && due_exit()) {
        play_exit([this]() { begin_next(); });
        return;
    }
    AgReq *r = queue.front();
    queue.pop_front();
    start(r);
}
void AgChar::start(AgReq *r)
{
    cur = r;
    r->status = RQ_RUNNING;
    if (held(r->obj)) {
        vbvar a = vb_v_obj(r->obj);
        if (!fire("requeststart", 1, &a)) return;
        if (cur != r) return;                   /* stopped in the event */
    }
    if (exit_in_next) {                         /* the end of an animation that was stopped: inside this request */
        if (visible && animates(r->kind) && (due_exit() || rest_ms > 0)) {
            int ms = rest_ms;
            rest_ms = 0;
            later(ms, [this, r]() {
                if (cur != r) return;
                if (due_exit()) play_exit([this, r]() { exit_in_next = false; if (cur == r) run(r); });
                else { exit_in_next = false; run(r); }
            });
            return;
        }
        exit_in_next = false;
    }
    run(r);
}
void AgChar::run(AgReq *r)
{
    switch (r->kind) {
    case RK_SHOW: do_show(r); break;
    case RK_HIDE: do_hide(r); break;
    case RK_PLAY: {
        if (!visible) { finish(r, RQ_FAILED, AGE_HIDDEN); break; }
        const lbacs::Anim *a = data.animation(r->anim);
        if (!a) { finish(r, RQ_FAILED, AGE_NOANIM); break; }
        play(a, [this, r]() { finish(r, RQ_DONE); });
        break;
    }
    case RK_SPEAK: case RK_THINK: do_speak(r); break;
    case RK_MOVE: do_move(r); break;
    case RK_GESTURE: do_gesture(r); break;
    case RK_WAIT: {
        AgReq *t = (AgReq *)r->target->ext;
        if (!t || (t->status != RQ_PENDING && t->status != RQ_RUNNING)) finish(r, RQ_DONE);
        else t->waiters.push_back(r);
        break;
    }
    case RK_INTERRUPT: {
        AgReq *t = (AgReq *)r->target->ext;
        AgChar *tc = t ? t->ch : nullptr;
        finish(r, RQ_DONE);
        if (tc && (t->status == RQ_PENDING || t->status == RQ_RUNNING)) {
            ag_keep(t);
            tc->post([tc, t]() {
                if (t->status == RQ_PENDING) {
                    auto q = std::find(tc->queue.begin(), tc->queue.end(), t);
                    if (q != tc->queue.end()) { tc->queue.erase(q); tc->complete(t, RQ_INTERRUPTED, AGE_INTERRUPTED); }
                } else if (t->status == RQ_RUNNING && tc->cur == t) {
                    tc->halt();
                    tc->finish(t, RQ_INTERRUPTED, AGE_INTERRUPTED);
                }
                ag_drop(t);
                tc->pump();
            });
        }
        break;
    }
    default: finish(r, RQ_DONE);
    }
}
/* a request is done (or stopped / interrupted): its status, RequestComplete, the Wait requests on it */
void AgChar::complete(AgReq *r, int status, vb_i32 number)
{
    r->status = status; r->number = number;
    std::shared_ptr<bool> a = alive;
    if (held(r->obj)) {
        vbvar v = vb_v_obj(r->obj);
        fire("requestcomplete", 1, &v);
    }
    std::vector<AgReq *> w;
    w.swap(r->waiters);
    for (AgReq *x : w) if (x->ch && x->ch->cur == x) x->ch->finish(x, RQ_DONE);
    ag_drop(r);                                 /* the queue's reference */
}
void AgChar::finish(AgReq *r, int status, vb_i32 number)
{
    if (cur == r) cur = nullptr;
    std::shared_ptr<bool> a = alive;
    complete(r, status, number);
    if (*a && !cur) post([this]() { pump(); });
}
void AgChar::halt()
{
    gen++;
    exit_in_next = true;
    rest_ms = ft && ft->isActive() ? std::max(0, ft->remainingTime()) : 0;   /* the frame that shows ends first */
    for (QTimer *t : { ft, mt, st }) if (t) t->stop();
    if (bt) bt->stop();
    speech_end();
    moving = false; exiting = false; travel = travelled = false;
    anim = nullptr; anim_done = nullptr; move_done = nullptr;
    mouth = -1;
}
/* Stop / StopAll: the requests leave the queue at once (they do not start), their status and RequestComplete come
 * after the call (VB6 oracles ag2, ag3): a pending one Failed (0x80042108), the one that runs Interrupted (ag4) */
void AgChar::stop_requests(const std::function<bool(AgReq *)> &which, int status, vb_i32 number)
{
    (void)status; (void)number;
    std::vector<AgReq *> pend;
    for (AgReq *r : queue) if (which(r)) pend.push_back(r);
    for (AgReq *r : pend) queue.erase(std::find(queue.begin(), queue.end(), r));
    AgReq *run = cur && which(cur) && !cur->stopping ? cur : nullptr;
    if (run) { run->stopping = true; halt(); }
    if (pend.empty() && !run) return;
    post([this, pend, run]() {
        std::shared_ptr<bool> a = alive;
        for (AgReq *r : pend) { if (!*a) return; complete(r, RQ_FAILED, AGE_STOPPED); }
        if (*a && run && cur == run) finish(run, RQ_INTERRUPTED, AGE_INTERRUPTED);
        if (*a) pump();
    });
}

/* ---------------------------------------------------------------- the character: the requests */
void AgChar::do_show(AgReq *r)
{
    if (visible) { finish(r, RQ_DONE); return; }
    ensure_win();
    visible = true; viscause = 4;               /* ProgramShowed */
    place();
    const lbacs::Anim *rest = data.animation("RestPose");
    const lbacs::Anim *sa = r->fast ? nullptr : data.animation(state_anim("SHOWING"));
    /* Show fast with IdleOn False draws nothing until an animation plays: the character is not seen, clicks go
     * through (VB6 oracle ag6); with IdleOn its rest pose */
    blank = !sa && !idleon;
    if (blank) { win->frame = QImage(); }
    else {
        if (!sa && rest) { anim = rest; fi = 0; mouth = -1; frame_now(); anim = nullptr; }
        else if (sa) { anim = sa; fi = 0; mouth = -1; frame_now(); anim = nullptr; }
        win->show();
        if (QGuiApplication::platformName() != "offscreen") win->raise();
    }
    vbvar v[2] = { vstr(id), vb_v_i(4) };
    if (!fire("show", 2, v)) return;
    ag->set_input(this);
    if (!*alive || cur != r) return;
    if (sa) play(sa, [this, r]() { finish(r, RQ_DONE); });
    else finish(r, RQ_DONE);
}
/* the menu of the right button (VB6 oracle ag6, Win7): "Open/Close Voice Commands Window", "Hide", then, when
 * Commands.Visible, a separator and the commands that are Visible and have a Caption (Enabled False: grey;
 * DefaultCommand: bold). A command chosen: the Command event (UserInput) */
void AgChar::popup_menu(QPoint at)
{
    QMenu *m = new QMenu();
    m->setAttribute(Qt::WA_DeleteOnClose);
    std::weak_ptr<bool> a = alive;
    bool open = ag_cmdwin_open(ag);
    QAction *v = m->addAction(open ? "Close &Voice Commands Window" : "Open &Voice Commands Window");
    QObject::connect(v, &QAction::triggered, [this, a, open]() { auto s = a.lock(); if (s && *s) ag_cmdwin_open(ag, !open); });
    QAction *h = m->addAction("&Hide");
    QObject::connect(h, &QAction::triggered, [this, a]() { auto s = a.lock(); if (s && *s) user_hide(7); });
    if (commands && commands->visible) {
        bool sep = false;
        for (AgCommand *c : commands->items) {
            if (!c->visible || c->caption.isEmpty()) continue;
            if (!sep) { m->addSeparator(); sep = true; }
            QAction *x = m->addAction(c->caption);
            x->setEnabled(c->enabled);
            if (!commands->defcmd.isEmpty() && !c->name.compare(commands->defcmd, Qt::CaseInsensitive)) {
                QFont f = x->font(); f.setBold(true); x->setFont(f);
            }
            QString nm = c->name;
            QObject::connect(x, &QAction::triggered, [this, a, nm]() { auto s = a.lock(); if (s && *s) post([this, nm]() { fire_command(nm); }); });
        }
    }
    m->popup(at);
}
/* Hide chosen from the menu: the hiding animation, then Hide with cause 7; not a request of the program (no
 * RequestStart / RequestComplete, no ID) */
void AgChar::user_hide(int cause)
{
    if (!visible) return;
    vb_i32 m = vb_mark();
    AgReq *r = ag_make(new AgReq, "IAgentCtlRequest", nullptr);
    vb_release(m);                              /* only the queue's reference: the program has none */
    r->kind = RK_HIDE; r->ch = this; r->status = RQ_PENDING; r->cause = cause;
    enqueue(r);
}
/* Command: from the menu (Voice "", Confidence 100) or heard (the phrase, its confidence); a global command of
 * Agent heard (the name of a character, "hide"): no Name and no CharacterID (VB6 oracle ag7) */
void AgChar::fire_command(const QString &name, const QString &voice, long conf, bool global)
{
    vb_i32 m = vb_mark();
    AgUserInput *u = ag_make(new AgUserInput, "IAgentCtlUserInput", "name");
    vb_release(m);                              /* one reference: ours, for the event */
    u->name = name; u->charid = global ? QString() : id; u->voice = voice; u->conf = conf;
    vbvar v = vb_v_obj(u->obj);
    fire("command", 1, &v);
    vb_orelease(u->obj);
}
void AgChar::do_hide(AgReq *r)
{
    if (!visible) { finish(r, RQ_DONE); return; }
    /* the balloon goes with the character, but BalloonHide comes when its time is over (ag4, ag5) */
    if (bw) bw->hide();
    auto end = [this, r]() {
        int cause = r->cause ? r->cause : 3;   /* ProgramHid; 7: the Hide of the character's menu (ag6) */
        visible = false; viscause = cause; blank = false;
        last = nullptr;
        if (win) win->hide();
        vbvar v[2] = { vstr(id), vb_v_i((vb_i16)cause) };
        if (!fire("hide", 2, v)) return;
        if (ag->listen_ch == this) { ag_listen_stop(ag, 6); if (!*alive) return; }   /* ag7: before DeactivateInput */
        if (ag->input == this) {               /* the input goes to another character that is seen (ag6) */
            ag->input = nullptr;
            if (!fire_id("deactivateinput")) return;
            for (AgChar *o : ag->chars)
                if (o != this && o->visible && !o->unloaded && !ag->input) { ag->set_input(o); if (!*alive) return; }
        }
        finish(r, RQ_DONE);
    };
    const lbacs::Anim *ha = r->fast ? nullptr : data.animation(state_anim("HIDING"));
    if (ha) play(ha, end); else end();
}
/* the text of a Speak: the tags of Agent (\Map="spoken"="shown"\ shows its second text; \Mrk=n\, \Pau=n\ ...
 * are left out of the balloon) */
static QString ag_balloon_text(const QString &t)
{
    QString out;
    for (int i = 0; i < t.size(); i++) {
        if (t[i] == '\\') {
            if (i + 1 < t.size() && t[i + 1] == '\\') { out += '\\'; i++; continue; }
            int e = i + 1;
            bool quote = false;
            while (e < t.size() && (t[e] != '\\' || quote)) { if (t[e] == '"') quote = !quote; e++; }
            QString tag = t.mid(i + 1, e - i - 1);
            if (tag.startsWith("map=", Qt::CaseInsensitive)) {        /* \Map="spoken"="balloon"\ */
                QStringList q = tag.split('"');
                if (q.size() >= 4) out += q[3];
            }
            i = e;
            continue;
        }
        out += t[i];
    }
    return out.simplified();
}
void AgChar::speech_end()
{
    speak_retry.reset();
    if (sp) { sp->stop(); sp.reset(); }
    if (ag && ag->talking == this) ag->talking = nullptr;
}
void AgChar::do_speak(AgReq *r)
{
    ensure_win();
    if (!visible) {                             /* hidden: it fails a moment later (the voice is asked first: ag5) */
        later(50, [this, r]() { if (cur == r) finish(r, RQ_FAILED, AGE_HIDDEN); });
        return;
    }
    bool think = r->kind == RK_THINK;
    say = ag_balloon_text(r->text);
    words = say.split(' ', Qt::SkipEmptyParts);
    said = (bal_style & BS_AUTOPACE) && !think ? 0 : (int)words.size();
    auto the_end = [this, r](vb_i32 e) {
        if (cur != r) return;
        st->stop();
        mouth = -1;
        if (anim) { frame_now(); anim = nullptr; }
        if (said < words.size()) { said = (int)words.size(); balloon_text(); }
        speech_end();
        finish(r, e ? RQ_FAILED : RQ_DONE, e);
        if (bal_style & BS_AUTOHIDE)
            later(1500, [this]() { if (!cur || (cur->kind != RK_SPEAK && cur->kind != RK_THINK)) balloon_hide(); });
    };
    if (think) {                                /* a thought: the balloon only, for the time of reading it */
        if (bal_on) { balloon_show(true); if (!*alive || cur != r) return; }
        later(std::max(1000, (int)say.size() * 50), [the_end]() { the_end(0); });
        return;
    }
    /* Agent has one voice: a character waits for the other to finish, 2.4 s at most (ag5: then 0x80042401) */
    if (ag->talking && ag->talking != this) {
        auto waited = std::make_shared<int>(0);
        auto retry = std::make_shared<std::function<void()>>();
        std::weak_ptr<std::function<void()>> wr = retry;
        *retry = [this, r, waited, wr, the_end]() {
            if (cur != r) return;
            if (!ag->talking || ag->talking == this) { speak_now(r); return; }
            *waited += 100;
            if (*waited >= 2400) { the_end(AGE_AUDIO); return; }
            if (auto f = wr.lock()) later(100, *f);
        };
        speak_retry = retry;
        later(100, *retry);
        return;
    }
    speak_now(r);
}
void AgChar::speak_now(AgReq *r)
{
    speak_retry.reset();
    ag->talking = this;
    auto the_end = [this, r](vb_i32 e) {
        if (cur != r) return;
        st->stop();
        mouth = -1;
        if (anim) { frame_now(); anim = nullptr; }
        if (said < words.size()) { said = (int)words.size(); balloon_text(); }
        speech_end();
        finish(r, e ? RQ_FAILED : RQ_DONE, e);
        if (bal_style & BS_AUTOHIDE)
            later(1500, [this]() { if (!cur || (cur->kind != RK_SPEAK && cur->kind != RK_THINK)) balloon_hide(); });
    };
    sp.reset(new AgSpeech);
    sp->text = ag_spoken(r->text);
    if (!r->url.isEmpty()) {
        QString f = QString(r->url).replace('\\', '/');
        sp->wav = QFileInfo(f).isAbsolute() ? f : QDir(qs(vb_app_path())).filePath(f);
    }
    sp->wpm = data.voice.on && data.voice.speed ? (int)data.voice.speed : 170;
    sp->pitch = data.voice.on ? (int)data.voice.pitch : 50;
    sp->lang = (int)langid;
    sp->gender = data.voice.on ? data.voice.gender : 2;
    sp->voice = tts;
    sp->mute = !data.voice.on && tts.isEmpty();
    const lbacs::Anim *spa = data.animation(state_anim("SPEAKING"));
    if (!spa) spa = data.animation("RestPose");
    sp->started = [this, r, spa]() {           /* the sound begins: the balloon, the speaking animation */
        if (cur != r) return;
        if (bal_on) { balloon_show(false); if (!*alive || cur != r) return; }
        if (spa && !spa->frames.isEmpty()) { ft->stop(); anim = spa; fi = 0; mouth = -1; frame_now(); last = nullptr; }
    };
    sp->progress = [this](double k) {
        int n = (int)std::lround(k * words.size());
        if (n > said && (bal_style & BS_AUTOPACE)) { said = std::min((int)words.size(), n); balloon_text(); }
    };
    sp->mouth = [this](int m) {
        if (!anim || fi < 0 || fi >= anim->frames.size()) return;
        const lbacs::Frame &f = anim->frames[fi];
        int best = -1;
        if (m >= 0 && m != AGM_CLOSED) {        /* that mouth, else the nearest the character has */
            static const int near[7][7] = { { 0 }, { 1, 2, 5, 3, 4, 6, 0 }, { 2, 1, 3, 5, 4, 6, 0 }, { 3, 2, 4, 1, 5, 6, 0 },
                                            { 4, 3, 2, 1, 5, 6, 0 }, { 5, 1, 6, 2, 3, 4, 0 }, { 6, 5, 1, 2, 3, 4, 0 } };
            for (int c : near[m]) { for (const lbacs::Overlay &o : f.overlays) if (o.type == c) { best = c; break; } if (best >= 0) break; }
        }
        if (best != mouth) { mouth = best; frame_now(); }
    };
    sp->bookmark = [this](long id) { vbvar v = vb_v_l((vb_i32)id); fire("bookmark", 1, &v); };
    sp->done = the_end;
    if (!ag->tmp) ag->tmp.reset(new QTemporaryDir());
    sp->start(ag->tmp->path());
}
void AgChar::do_move(AgReq *r)
{
    std::shared_ptr<bool> a = alive;
    if (!visible) {                             /* hidden: where MoveTo put it (at once), Move, then it fails (ag4) */
        if (!r->moved) { x = r->x; y = r->y; place(); }
        movecause = 2;
        vbvar v[4] = { vstr(id), vb_v_i((vb_i16)r->x), vb_v_i((vb_i16)r->y), vb_v_i(2) };
        if (!fire("move", 4, v) || cur != r) return;
        finish(r, RQ_FAILED, AGE_HIDDEN);
        return;
    }
    auto arrived = [this, r]() -> bool {
        x = r->x; y = r->y; place();
        movecause = 2;                          /* ProgramMoved */
        vbvar v[4] = { vstr(id), vb_v_i((vb_i16)x), vb_v_i((vb_i16)y), vb_v_i(2) };
        return fire("move", 4, v) && cur == r;
    };
    if (r->speed <= 0 || (r->x == x && r->y == y)) {   /* at once: Move, the balloon goes, done (ag2) */
        if (!arrived()) return;
        balloon_hide();
        if (*a && cur == r) finish(r, RQ_DONE);
        return;
    }
    /* the moving animation of its direction while the window goes there (the balloon goes with it); Move when it
     * is there, then the exit of the animation, then the request is done (ag4) */
    int dx = r->x - x, dy = r->y - y;
    const char *state = std::abs(dx) >= std::abs(dy) ? (dx < 0 ? "MOVINGLEFT" : "MOVINGRIGHT") : (dy < 0 ? "MOVINGUP" : "MOVINGDOWN");
    const lbacs::Anim *ma = data.animation(state_anim(state));
    moving = true; travel = travelled = move_anim_over = false;
    move_from = QPoint(x, y); move_to = QPoint(r->x, r->y);
    move_ms = r->speed;
    move_done = [this, r, arrived]() {
        if (!arrived()) return;
        if (due_exit()) play_exit([this, r]() { if (cur == r) finish(r, RQ_DONE); });
        else finish(r, RQ_DONE);
    };
    bool branches = false;
    if (ma) for (const lbacs::Frame &f : ma->frames) if (!f.branches.isEmpty()) branches = true;
    if (ma) play(ma, [this]() { move_anim_over = true; arrive_check(); });
    else move_anim_over = true;
    if (!branches && moving) start_travel();
}
void AgChar::do_gesture(AgReq *r)
{
    if (!visible) { finish(r, RQ_FAILED, AGE_HIDDEN); return; }
    int dx = r->x - (x + w / 2), dy = r->y - (y + h / 2);
    const char *state = std::abs(dx) >= std::abs(dy) ? (dx > 0 ? "GESTURINGRIGHT" : "GESTURINGLEFT") : (dy > 0 ? "GESTURINGDOWN" : "GESTURINGUP");
    const lbacs::Anim *ga = data.animation(state_anim(state));
    if (!ga) { finish(r, RQ_DONE); return; }
    play(ga, [this, r]() { finish(r, RQ_DONE); });
}
void AgChar::balloon_show(bool think)
{
    if (!bal_on || !visible) return;
    ensure_win();
    bw->think = think;
    bool was = bal_visible;
    bal_visible = true;
    balloon_text();
    bw->show();
    place();
    if (!was) fire_id("balloonshow");
}
void AgChar::balloon_text()
{
    if (!bw) return;
    QFont f = bal_font.compare("MS Shell Dlg", Qt::CaseInsensitive) && bal_font.compare("MS Sans Serif", Qt::CaseInsensitive)
              ? QFont(bal_font) : QApplication::font();
    f.setPointSize(std::max(1, (int)bal_size));
    f.setBold(bal_bold); f.setItalic(bal_italic); f.setStrikeOut(bal_strike); f.setUnderline(bal_under);
    QFontMetrics fm(f);
    int tw = fm.averageCharWidth() * std::max(8, bal_cpl);
    QString t = QStringList(words.mid(0, said)).join(' ');
    /* the lines that fit: the last ones (the balloon scrolls as Agent's does) */
    QRect br = fm.boundingRect(QRect(0, 0, tw, 100000), Qt::TextWordWrap, t);
    int maxh = fm.lineSpacing() * std::max(1, bal_lines);
    int from = 0;
    while (br.height() > maxh && from < said) {
        from++;
        t = QStringList(words.mid(from, said - from)).join(' ');
        br = fm.boundingRect(QRect(0, 0, tw, 100000), Qt::TextWordWrap, t);
    }
    int lines = (bal_style & BS_SIZETOTEXT) ? std::max(1, std::min(bal_lines, (br.height() + fm.lineSpacing() - 1) / std::max(1, fm.lineSpacing()))) : bal_lines;
    bw->text = t;
    bw->font = f;
    bw->fg = QColor(qRed(bal_fg), qGreen(bal_fg), qBlue(bal_fg));
    bw->bg = QColor(qRed(bal_bg), qGreen(bal_bg), qBlue(bal_bg));
    bw->border = QColor(qRed(bal_border), qGreen(bal_border), qBlue(bal_border));
    bw->resize(tw + 2 * AgBalloonWin::PAD + 2, fm.lineSpacing() * lines + 2 * AgBalloonWin::PAD + AgBalloonWin::TAIL + 2);
    place();
    bw->update();
}
void AgChar::balloon_hide()
{
    if (!bal_visible) return;
    bal_visible = false;
    if (bw) bw->hide();
    fire_id("balloonhide");
}
void AgChar::idle_arm()
{
    if (!it || !idleon || !visible || cur || !queue.empty() || it->isActive()) return;
    it->start(idling ? 2000 : 5000);
}

/* ---------------------------------------------------------------- the character: its members (IAgentCtlCharacterEx) */
static vbvar ag_req_ret(AgReq *r) { return retobj(r->obj); }
vbvar AgChar::member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind;
    if (unloaded) return ag_err(AGE_BADID);
    auto ro = [&]() { vb_raise(450); return vb_v_empty(); };    /* a read-only property, late bound (VB6: 450) */
    /* ---- requests */
    if (n == "show" || n == "hide") {
        if (set) return ro();
        bool fast = given(argc, argv, 0) && vb_v2l(argv[0]) != 0;
        AgReq *r = new_req(n == "show" ? RK_SHOW : RK_HIDE, fast ? 1 : 3);
        r->fast = fast;
        enqueue(r);
        return ag_req_ret(r);
    }
    if (n == "play") {
        QString a = arg_s(argc, argv, 0);
        if (vb_errpend) return vb_v_empty();
        int e = 0;
        if (a.isEmpty() || !data.animation(a, &e)) return ag_err(e && e != lbacs::E_NOANIM ? AGE_NOFILE : AGE_NOANIM);
        AgReq *r = new_req(RK_PLAY, 1);
        r->anim = a;
        enqueue(r);
        return ag_req_ret(r);
    }
    if (n == "get") {                           /* the data of an .acf from the web: all here already */
        QString t = arg_s(argc, argv, 0);
        if (vb_errpend) return vb_v_empty();
        if (t.compare("Animation", Qt::CaseInsensitive) && t.compare("State", Qt::CaseInsensitive) &&
            t.compare("WaveFile", Qt::CaseInsensitive)) return ag_err(AGE_GETTYPE);
        if (!t.compare("Animation", Qt::CaseInsensitive)) {
            for (const QString &a : arg_s(argc, argv, 1).split(',', Qt::SkipEmptyParts))
                if (!data.animation(a.trimmed())) return ag_err(AGE_NOANIM);
        }
        AgReq *r = ag_make(new AgReq, "IAgentCtlRequest", nullptr);
        r->id = ag->next_id++; r->kind = RK_LOAD; r->status = RQ_DONE; r->ch = this;
        vbvar ret = retobj(r->obj);
        r->internal = 0;
        vb_orelease(r->obj);
        return ret;
    }
    if (n == "speak" || n == "think") {
        QString t = given(argc, argv, 0) ? arg_s(argc, argv, 0) : QString();
        QString url = n == "speak" && given(argc, argv, 1) ? arg_s(argc, argv, 1) : QString();
        if (vb_errpend) return vb_v_empty();
        if (t.isEmpty() && url.isEmpty()) return ag_err(AGE_INVALIDARG);
        AgReq *r = new_req(n == "speak" ? RK_SPEAK : RK_THINK, n == "speak" ? 3 : 1);
        r->text = t; r->url = url;
        enqueue(r);
        return ag_req_ret(r);
    }
    if (n == "moveto" || n == "gestureat") {
        long px = arg_l(argc, argv, 0), py = arg_l(argc, argv, 1);
        long sp = n == "moveto" && given(argc, argv, 2) ? arg_l(argc, argv, 2) : 1000;
        if (vb_errpend) return vb_v_empty();
        bool mv = n == "moveto";
        AgReq *r = new_req(mv ? RK_MOVE : RK_GESTURE, mv && sp > 0 ? 4 : 1);
        r->x = (int)px; r->y = (int)py; r->speed = (int)sp;
        bool show_due = cur && cur->kind == RK_SHOW;
        for (AgReq *q : queue) if (q->kind == RK_SHOW) show_due = true;
        if (mv && !visible && !show_due) {      /* a hidden character moves at once, unless a Show waits (ag1, ag3, ag4) */
            r->moved = true;
            x = r->x; y = r->y; place();
        }
        enqueue(r);
        return ag_req_ret(r);
    }
    if (n == "wait" || n == "interrupt") {
        AgReq *t = argc ? req_of(argv[0]) : nullptr;
        if (vb_errpend) return vb_v_empty();
        if (!t) return ag_err(AGE_INVALIDARG);
        AgReq *r = new_req(n == "wait" ? RK_WAIT : RK_INTERRUPT, 1);
        r->target = t->obj; ag_keep(t);
        enqueue(r);
        return ag_req_ret(r);
    }
    if (n == "stop") {
        if (given(argc, argv, 0)) {
            AgReq *t = req_of(argv[0]);
            if (!t) return ag_err(AGE_BADREQ);
            if (t->ch) t->ch->stop_requests([t](AgReq *r) { return r == t; }, RQ_FAILED, AGE_STOPPED);
            return vb_v_empty();
        }
        if (argc && argv[0].vt == VT_DISPATCH) return ag_err(AGE_BADREQ);   /* Stop Nothing */
        stop_requests([](AgReq *) { return true; }, RQ_FAILED, AGE_STOPPED);
        return vb_v_empty();
    }
    if (n == "stopall") {
        QStringList t = given(argc, argv, 0) ? arg_s(argc, argv, 0).split(',', Qt::SkipEmptyParts) : QStringList();
        if (vb_errpend) return vb_v_empty();
        bool all = t.isEmpty(), mv = false, pl = false, sp = false;
        for (QString s : t) {
            s = s.trimmed();
            if (!s.compare("Move", Qt::CaseInsensitive)) mv = true;
            else if (!s.compare("Play", Qt::CaseInsensitive)) pl = true;
            else if (!s.compare("Speak", Qt::CaseInsensitive)) sp = true;
            else if (s.compare("Get", Qt::CaseInsensitive) && s.compare("NonQueuedGet", Qt::CaseInsensitive)) return ag_err(AGE_INVALIDARG);
        }
        stop_requests([=](AgReq *r) {
            return all || (mv && r->kind == RK_MOVE) || (sp && (r->kind == RK_SPEAK || r->kind == RK_THINK)) ||
                   (pl && (r->kind == RK_PLAY || r->kind == RK_GESTURE || r->kind == RK_SHOW || r->kind == RK_HIDE));
        }, RQ_FAILED, AGE_STOPPED);
        return vb_v_empty();
    }
    if (n == "activate") {
        long s = given(argc, argv, 0) ? vb_v2l(argv[0]) : 1;
        if (vb_errpend) return vb_v_empty();
        if (s < 0 || s > 2) return ag_err(AGE_INVALIDARG);
        if (!visible) return vbool(false);
        if (s == 2) post([this]() { ag->set_input(this); });
        return vbool(true);
    }
    if (n == "listen") {                        /* voice input (17.6): True if it can listen (VB6 oracle ag7) */
        bool on = given(argc, argv, 0) ? vb_v2l(argv[0]) != 0 : true;
        if (vb_errpend) return vb_v_empty();
        if (!on) { if (ag->listen_ch == this && !ag->listen_bykey) ag_listen_stop(ag, 1); return vbool(true); }
        if (ag->listen_ch == this) return vbool(true);
        if (!visible || ag_char_srstatus(this) != 0) return vbool(false);   /* hidden: False (ag3) */
        return vbool(ag_listen_start(ag, this, false));
    }
    if (n == "showpopupmenu") return vbool(false);   /* the commands menu: 17.5 */
    /* ---- objects */
    if (n == "balloon") { if (set) return ro(); return retobj(balloon->obj); }
    if (n == "commands") {
        if (set) return ro();
        if (argc) { int f = 1; return commands->member("item", VBM_GET, false, vb_v_empty(), argc, argv, &f); }
        return retobj(commands->obj);
    }
    if (n == "animationnames") {
        if (set) return ro();
        AgNames *a = ag_make(new AgNames, "IAgentCtlAnimationNames", nullptr);
        for (const lbacs::Anim &an : data.anims) a->names << an.name;
        vbvar r = retobj(a->obj);
        vb_orelease(a->obj);
        return r;
    }
    /* ---- properties */
    if (n == "name" || n == "description") {
        QString *p = n == "name" ? &name : &desc;
        if (!set) return vstr(*p);
        QString v = qs(vb_v2s(val));
        if (n == "name" && v.isEmpty()) return ag_err(AGE_INVALIDARG);
        *p = v;
        if (win && n == "name") win->setWindowTitle(v);
        return vb_v_empty();
    }
    if (n == "visible") { if (set) return ro(); return vbool(visible); }
    if (n == "left" || n == "top") {
        int *p = n == "left" ? &x : &y;
        if (!set) return vb_v_i((vb_i16)*p);
        long v = vb_v2l(val);
        if (vb_errpend) return vb_v_empty();
        *p = (int)v; place();
        movecause = 2;
        int mx = x, my = y;
        post([this, mx, my]() { vbvar a[4] = { vstr(id), vb_v_i((vb_i16)mx), vb_v_i((vb_i16)my), vb_v_i(2) }; fire("move", 4, a); });
        return vb_v_empty();
    }
    if (n == "width" || n == "height") {
        int *p = n == "width" ? &w : &h;
        if (!set) return vb_v_i((vb_i16)*p);
        long v = vb_v2l(val);
        if (vb_errpend) return vb_v_empty();
        if (v < 0) return ag_err(AGE_INVALIDARG);
        *p = (int)v; place();
        if (anim) frame_now(); else if (win && !win->frame.isNull()) show_frame(win->frame);
        int sw = w, sh = h;
        post([this, sw, sh]() { vbvar a[3] = { vstr(id), vb_v_i((vb_i16)sw), vb_v_i((vb_i16)sh) }; fire("size", 3, a); });
        return vb_v_empty();
    }
    if (n == "originalwidth") { if (set) return ro(); return vb_v_i((vb_i16)data.width); }
    if (n == "originalheight") { if (set) return ro(); return vb_v_i((vb_i16)data.height); }
    if (n == "speed") { if (set) return ro(); return vb_v_l(data.voice.on ? (vb_i32)data.voice.speed : 170); }
    if (n == "pitch") { if (set) return ro(); return vb_v_l(data.voice.on ? (vb_i32)data.voice.pitch : 0); }
    if (n == "version") { if (set) return ro(); return vstr(data.v15 ? "1.50" : "2.00"); }
    if (n == "guid") { if (set) return ro(); return vstr(data.guid); }
    if (n == "extradata") {
        if (set) return ro();
        const lbacs::Loc *l = data.localized((quint16)langid);
        return vstr(l ? l->extra : QString());
    }
    if (n == "idleon") { if (!set) return vbool(idleon); idleon = vb_v2l(val) != 0; if (!idleon && it) it->stop(); else idle_arm(); return vb_v_empty(); }
    if (n == "soundeffectson") { if (!set) return vbool(soundon); soundon = vb_v2l(val) != 0; return vb_v_empty(); }
    if (n == "autopopupmenu") { if (!set) return vbool(autopopup); autopopup = vb_v2l(val) != 0; return vb_v_empty(); }
    if (n == "helpmodeon") { if (!set) return vbool(helpmode); helpmode = vb_v2l(val) != 0; return vb_v_empty(); }
    if (n == "helpcontextid") { if (!set) return vb_v_l(helpctx); helpctx = vb_v2l(val); return vb_v_empty(); }
    if (n == "helpfile") { if (!set) return vstr(helpfile); helpfile = qs(vb_v2s(val)); return vb_v_empty(); }
    if (n == "movecause") { if (set) return ro(); return vb_v_i((vb_i16)movecause); }
    if (n == "visibilitycause") { if (set) return ro(); return vb_v_i((vb_i16)viscause); }
    if (n == "hasotherclients") { if (set) return ro(); return vbool(false); }
    if (n == "active") { if (set) return ro(); return vb_v_i((vb_i16)(ag->input == this ? 2 : 1)); }
    if (n == "languageid") {
        if (!set) return vb_v_l(langid);
        long v = vb_v2l(val);
        if (vb_errpend) return vb_v_empty();
        bool ok = (v & 0x3FF) == 0x09;
        for (const lbacs::Loc &l : data.locs) if ((l.lang & 0x3FF) == (v & 0x3FF)) ok = true;
        if (!ok || v > 0xFFFF || v <= 0) return ag_err(AGE_LANG);
        langid = v;
        const lbacs::Loc *l = data.localized((quint16)v);
        if (l) { name = l->name; desc = l->desc; }
        return vb_v_empty();
    }
    if (n == "ttsmodeid") {                     /* the voice: a name of the system's voices, else it stays (ag5) */
        /* a character made without a voice has none (VB6 oracle agf: Genie.acf gives "") */
        QString dflt = data.voice.on ? ag_voice_name((int)langid, data.voice.gender) : QString();
        if (!set) return vstr(tts.isEmpty() ? dflt : tts);
        QString v = qs(vb_v2s(val));
#ifdef _WIN32
        if (ag_sapi_fits(v, (int)langid)) tts = v;
#else
        if (v.startsWith("eSpeak NG ", Qt::CaseInsensitive) && !ag_espeak().isEmpty()) tts = v;
#endif
        return vb_v_empty();
    }
    /* the recognizer (17.6): its name; setting it: only that name (as TTSModeID) */
    if (n == "srmodeid") { if (!set) return vstr(sr.isEmpty() ? ag_sr_name() : sr); QString v = qs(vb_v2s(val)); if (!v.compare(ag_sr_name(), Qt::CaseInsensitive)) sr = v; return vb_v_empty(); }
    if (n == "srstatus") { if (set) return ro(); return vb_v_l(ag_char_srstatus(this)); }
    *found = 0;
    return vb_v_empty();
}
