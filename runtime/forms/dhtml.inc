/* dhtml.inc - the host of a DHTML Application on Linux (Phase 61): the program lbvc makes of a DHTML Application
 * project (Sub Main: LbDhtml_Run New LbDhtmlFactory, designers.dhtml_host_source). A window with the WebBrowser of
 * the runtime on Qt WebEngine (ocx_web.inc, the bridge of dhtml_js.inc in the page's own world) shows the pages
 * Make wrote (<Project>_<Page>.htm: the designer's HTML with the <object> of its class); where the page has the
 * object of one of the program's pages, the program makes the object of that class (as Internet Explorer makes the
 * DLL's object in VB6: Initialize, then Load at once - the elements after the object are not there yet, as in IE 11),
 * gives it the document and the window (dhtml.c), and the events of its elements, of the document and of the window
 * come into its procedures while the page waits (the synchronous messages of vbweb.cpp: a Function that returns
 * False cancels what the page does then). Another page, or the window closing: Unload, Terminate.
 * The program: P [page.htm] - the page (default: the first page of the project, or Project Properties, Debugging,
 * Start component). Cookies (PutProperty / GetProperty): the host's (Chromium keeps none for file pages); as Internet
 * Explorer, those with an expires date in the future are kept on the disk until then - in the program's cookie file
 * (<data>/LinBASIC/dhtml-cookies/<Project>-<hash of the program's path>.txt; Phase 61b) - the others for the run.
 * For the tests (tests/dhtml): LINBASIC_DHTML_TEST="Go1+Next1+w+Get1" clicks those elements after the page has come
 * (w: 3 seconds), as VB-TESTS/DEV-61/ie.vbs does in IE; then LINBASIC_DHTML_WAIT seconds (2), the page's address
 * into LINBASIC_DHTML_URLLOG ("url <file>"), about:blank and the end.
 * Included by vbforms.cpp (after ocx.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <QToolBar>
#include <QLineEdit>
#include <QCloseEvent>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <map>

struct DhPageDef { QString cls, clsid, file, id; };
struct DhLive { vbobj inst = nullptr, rt = nullptr; int token = 0; };
struct DhWindow;
static struct DhState {
    vbobj factory = nullptr;
    QString project;
    std::vector<DhPageDef> defs;
    std::vector<DhLive> live;
    std::vector<std::pair<QString, QString>> cookies;    /* name -> value, in the order they came */
    std::map<QString, QDateTime> expires;       /* the cookies kept on the disk: until then (UTC) */
    OcxWebBrowser *b = nullptr;
    Ctl *ctl = nullptr;
    vbobj self = nullptr;
    QPointer<QWidget> win;
    QEventLoop *loop = nullptr;
    bool closing = false;
    int depth = 0;                              /* a message of the page is being answered (the program runs) */
} dh;

static void dh_error_box(vb_i32 n, const char *d)
{
    vb_i32 m = vb_mark();
    QString title = qs(vb_app_title());
    vb_release(m);
    QMessageBox::warning(dh.win ? (QWidget *)dh.win : dialog_parent(), title,
                         QString("Run-time error '%1':\n\n%2").arg(n).arg(QString::fromUtf8(d)));
}

/* the pages that go: Unload, then their objects (Terminate) */
static void dh_leave()
{
    std::vector<DhLive> l;
    l.swap(dh.live);
    for (DhLive &p : l) {
        if (p.rt) vb_dhtml_detach(p.rt);
        if (p.rt) vb_orelease(p.rt);
        vb_ofree(&p.inst);
    }
}

static QString dh_norm(QString g) { g.remove('{').remove('}'); return g.trimmed().toUpper(); }

/* the page Make wrote: after the <object> of a page of the program, the script that makes it (the bridge) */
static QString dh_filter(const QString &page)
{
    static const QRegularExpression re("<object\\b([^>]*)>\\s*</object>", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression cls("classid\\s*=\\s*[\"']?clsid:([0-9A-Fa-f-]+)", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression idre("\\bid\\s*=\\s*[\"']?([A-Za-z0-9_]+)", QRegularExpression::CaseInsensitiveOption);
    QString out;
    int pos = 0;
    auto it = re.globalMatch(page);
    while (it.hasNext()) {
        auto m = it.next();
        auto c = cls.match(m.captured(1));
        if (!c.hasMatch()) continue;
        QString g = dh_norm(c.captured(1));
        bool ours = false;
        for (const DhPageDef &d : dh.defs) if (dh_norm(d.clsid) == g) ours = true;
        if (!ours) continue;
        auto im = idre.match(m.captured(1));
        out += page.mid(pos, m.capturedEnd() - pos);
        out += QString("<script>document.currentScript.remove();__lbdh_new('%1','%2');</script>")
                   .arg(g, im.hasMatch() ? im.captured(1) : QString());
        pos = m.capturedEnd();
    }
    out += page.mid(pos);
    return out;
}

/* the program's cookie file (IE: the user's cookie store): name TAB value TAB expires (ISO, UTC) */
static QString dh_cookie_file()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (base.isEmpty()) return QString();
    vb_i32 m = vb_mark();
    QString exe = QFileInfo(qs(vb_app_path())).absoluteFilePath() + "/" + dh.project;
    vb_release(m);
    QString h = QString::fromLatin1(QCryptographicHash::hash(exe.toUtf8(), QCryptographicHash::Md5).toHex().left(8));
    return base + "/LinBASIC/dhtml-cookies/" + (dh.project.isEmpty() ? QString("DHTML") : dh.project) + "-" + h + ".txt";
}
static void dh_cookies_load()
{
    QFile f(dh_cookie_file());
    if (!f.open(QIODevice::ReadOnly)) return;
    QDateTime now = QDateTime::currentDateTimeUtc();
    for (const QByteArray &line : f.readAll().split('\n')) {
        QList<QByteArray> p = line.trimmed().split('\t');
        if (p.size() < 3) continue;
        QDateTime e = QDateTime::fromString(QString::fromUtf8(p[2]), Qt::ISODate);
        if (!e.isValid() || e < now) continue;
        dh.cookies.push_back({ QString::fromUtf8(p[0]), QString::fromUtf8(p[1]) });
        dh.expires[QString::fromUtf8(p[0])] = e;
    }
}
static void dh_cookies_save()
{
    QString fn = dh_cookie_file();
    if (fn.isEmpty()) return;
    QByteArray out;
    QDateTime now = QDateTime::currentDateTimeUtc();
    for (auto &c : dh.cookies) {
        auto it = dh.expires.find(c.first);
        if (it == dh.expires.end() || it->second < now) continue;
        out += c.first.toUtf8() + "\t" + c.second.toUtf8() + "\t" + it->second.toString(Qt::ISODate).toUtf8() + "\n";
    }
    if (out.isEmpty()) { QFile::remove(fn); return; }
    QDir().mkpath(QFileInfo(fn).absolutePath());
    QFile f(fn);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) f.write(out);
}

/* IE's cookies of the host: "name=value[; expires=...]"; an expires in the past deletes it */
static void dh_setcookie(const QString &c)
{
    QStringList parts = c.split(';');
    QString nv = parts.value(0);
    int eq = nv.indexOf('=');
    QString name = (eq < 0 ? nv : nv.left(eq)).trimmed(), val = eq < 0 ? QString() : nv.mid(eq + 1);
    if (name.isEmpty()) return;
    bool gone = false;
    QDateTime until;
    for (int i = 1; i < parts.size(); i++) {
        QString a = parts[i].trimmed();
        if (!a.startsWith("expires=", Qt::CaseInsensitive)) continue;
        QString t = a.mid(8).trimmed();
        t.remove(QRegularExpression("\\s*(GMT|UTC)$", QRegularExpression::CaseInsensitiveOption));
        t.remove(QRegularExpression("^[^,\\d]+,\\s*"));   /* (the day's name: Qt refuses "Fri" of a 19yy date) */
        QDateTime d;
        for (const char *f : { "dd-MMM-yy hh:mm:ss", "dd-MMM-yyyy hh:mm:ss", "dd MMM yyyy hh:mm:ss" }) {
            d = QLocale::c().toDateTime(t, f);
            if (d.isValid()) break;
        }
        if (d.isValid()) {
            if (d.date().year() < 1970) d = d.addYears(100);
            d = QDateTime(d.date(), d.time(), Qt::UTC);
            gone = d < QDateTime::currentDateTimeUtc();
            if (!gone) until = d;
        }
    }
    bool had = dh.expires.count(name) > 0;
    if (until.isValid()) dh.expires[name] = until; else dh.expires.erase(name);
    bool found = false;
    for (size_t i = 0; i < dh.cookies.size(); i++) {
        if (dh.cookies[i].first != name) continue;
        if (gone) dh.cookies.erase(dh.cookies.begin() + (long)i); else dh.cookies[i].second = val;
        found = true;
        break;
    }
    if (!found && !gone) dh.cookies.push_back({ name, val });
    if (had || until.isValid()) dh_cookies_save();
}
static QString dh_cookie()
{
    QStringList l;
    for (auto &c : dh.cookies) l << c.first + "=" + c.second;
    return l.join("; ");
}

static vbvar dh_web(int h, const char *name, vb_i32 argc = 0, vbvar *argv = nullptr)
{
    return web_run(dh.b, dh.b->docgen, h, "g", name, argc, argv, nullptr);
}

/* a message of the page (dhtml_js.inc): the object of a page, an event, the cookies */
static QString dh_sync(const QString &m)
{
    QJsonObject j = QJsonDocument::fromJson(m.toUtf8()).object();
    QString k = j.value("k").toString();
    struct Depth { Depth() { dh.depth++; } ~Depth() { dh.depth--; } } depth;
    vb_i32 mk = vb_mark();
    QString ans;
    if (k == "cookie") ans = dh_cookie();
    else if (k == "setcookie") dh_setcookie(j.value("v").toString());
    else if (k == "new" && dh.factory && !vb_dhtml_dead()) {
        QString g = dh_norm(j.value("c").toString());
        const DhPageDef *def = nullptr;
        for (const DhPageDef &d : dh.defs) if (dh_norm(d.clsid) == g) def = &d;
        if (def) {
            vbvar a = vstr(def->cls);
            vbvar r = vb_late_o(dh.factory, "create", VBM_METHOD, 1, &a);
            vbobj inst = r.vt == VT_DISPATCH ? r.u.o : nullptr;
            if (vb_errpend) { vb_err_clear_pending(); inst = nullptr; }
            vbobj rt = inst ? vb_dhtml_page(inst) : nullptr;
            if (rt) {
                DhLive p;
                p.inst = inst; vb_oaddref(inst);
                p.rt = rt; vb_oaddref(rt);
                p.token = vb_dhtml_token(rt);
                dh.live.push_back(p);
                vbvar doc = dh_web(-2, "document");
                if (vb_errpend) vb_err_clear_pending();
                vbvar win = dh_web(-1, "parentwindow");
                if (vb_errpend) vb_err_clear_pending();
                vb_dhtml_attach(rt, doc.vt == VT_DISPATCH ? doc.u.o : nullptr, win.vt == VT_DISPATCH ? win.u.o : nullptr);
                vbvar ba[2] = { vb_v_l(p.token), vstr(QString::fromUtf8(vb_dhtml_handlers(rt))) };
                vbvar br = dh_web(-2, "__lbw_bind", 2, ba);
                if (vb_errpend) vb_err_clear_pending();
                vb_vfree(&br);
                vbvar lr = vb_dhtml_fire(rt, "", "load");
                vb_vfree(&lr);
            }
        }
    } else if (k == "ev" && !vb_dhtml_dead()) {
        int tok = j.value("p").toInt();
        for (DhLive &p : dh.live) {
            if (p.token != tok || !p.rt) continue;
            vbobj rt = p.rt;
            vb_oaddref(rt);
            vbvar r = vb_dhtml_fire(rt, j.value("t").toString().toUtf8().constData(), j.value("e").toString().toUtf8().constData());
            if (r.vt == VT_BOOL) ans = r.u.i ? "1" : "0";
            vb_orelease(rt);
            break;
        }
    }
    if (vb_errpend) vb_err_clear_pending();
    vb_release(mk);
    return ans;
}

struct DhWin : QWidget {
    using QWidget::QWidget;
    void closeEvent(QCloseEvent *e) override
    {
        if (!dh.closing) { dh.closing = true; dh_leave(); }
        e->accept();
        if (dh.loop) dh.loop->quit();
    }
};

static vbvar dh_self_member(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *found) { *found = 0; return vb_v_empty(); }
static const vb_class *dh_self_class()
{
    static vb_class c{};
    if (!c.name) { c.name = "DHTMLHost"; c.size = (vb_i32)sizeof(vbobjh); c.fallback = dh_self_member; }
    return &c;
}

/* the test robot of tests/dhtml (LINBASIC_DHTML_TEST) */
static void dh_robot(QStringList steps, int first)
{
    auto runstep = std::make_shared<std::function<void(int)>>();
    *runstep = [steps, runstep](int i) {
        if (!dh.b || dh.closing) return;
        if (dh.b->busy || dh.b->rs != 4) { QTimer::singleShot(100, qApp, [runstep, i]() { (*runstep)(i); }); return; }
        if (i >= steps.size()) {
            int wait = qEnvironmentVariableIsSet("LINBASIC_DHTML_WAIT") ? qEnvironmentVariableIntValue("LINBASIC_DHTML_WAIT") : 2;
            QTimer::singleShot(wait * 1000, qApp, []() {
                if (!dh.b || dh.closing) return;
                QString f = qEnvironmentVariable("LINBASIC_DHTML_URLLOG");
                if (!f.isEmpty()) {
                    QString u = dh.b->cur.url.toString();
                    QFile o(f);
                    if (o.open(QIODevice::WriteOnly | QIODevice::Truncate))
                        o.write(("url " + u.mid(u.lastIndexOf('/') + 1) + "\r\n").toUtf8());
                }
                dh.b->navigate("about:blank", 256, 0);
                QTimer::singleShot(1500, qApp, []() { if (dh.win) dh.win->close(); });
            });
            return;
        }
        QString s = steps[i];
        if (s == "w") { QTimer::singleShot(3000, qApp, [runstep, i]() { (*runstep)(i + 1); }); return; }
        bool ok = false;
        dh.b->eng->js(QString("(function(){var e=document.getElementById(%1);if(e)e.click();})()")
                          .arg(QString::fromUtf8(QJsonDocument(QJsonArray{ s }).toJson(QJsonDocument::Compact)).mid(1).chopped(1)), 0, &ok);
        QTimer::singleShot(700, qApp, [runstep, i]() { (*runstep)(i + 1); });
    };
    QTimer::singleShot(first, qApp, [runstep]() { (*runstep)(0); });
}

void vbf_dhtml_run(vbobj factory)
{
    ensure_app();
    vb_dhtml_be.error_box = dh_error_box;
    dh.factory = factory;
    vb_oaddref(factory);
    vb_i32 mk = vb_mark();
    vbvar pr = vb_late_o(factory, "pages", VBM_METHOD, 0, nullptr);
    QString pages = vb_errpend ? QString() : qs(vb_v2s(pr));
    if (vb_errpend) vb_err_clear_pending();
    vbvar pn = vb_late_o(factory, "project", VBM_METHOD, 0, nullptr);
    dh.project = vb_errpend ? QString() : qs(vb_v2s(pn));
    if (vb_errpend) vb_err_clear_pending();
    vb_release(mk);
    for (const QString &l : pages.split('\n', Qt::SkipEmptyParts)) {
        QStringList f = l.split('|');
        if (f.size() >= 4) dh.defs.push_back({ f[0], f[1], f[2], f[3] });
    }
    dh_cookies_load();
    auto *w = new DhWin();
    dh.win = w;
    w->setAttribute(Qt::WA_DeleteOnClose);
    w->resize(900, 650);
    auto *lay = new QVBoxLayout(w);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    auto *tb = new QToolBar(w);
    auto *addr = new QLineEdit(w);
    QAction *aback = tb->addAction(w->style()->standardIcon(QStyle::SP_ArrowBack), "Back");
    QAction *afwd = tb->addAction(w->style()->standardIcon(QStyle::SP_ArrowForward), "Forward");
    QAction *aref = tb->addAction(w->style()->standardIcon(QStyle::SP_BrowserReload), "Refresh");
    tb->addWidget(addr);
    lay->addWidget(tb);
    dh.self = vb_onew(dh_self_class());
    vb_oaddref(dh.self);
    dh.ctl = new Ctl();
    dh.ctl->self = dh.self;                     /* (no form: the control's events go nowhere) */
    dh.b = new OcxWebBrowser;
    dh.b->c = dh.ctl;
    dh.b->dhtml = true;
    dh.b->sync_fn = dh_sync;
    dh.b->page_filter = dh_filter;
    dh.b->leaving = dh_leave;
    dh.b->defer = []() { return dh.depth > 0; };
    QWidget *v = dh.b->make(w);
    if (v) lay->addWidget(v, 1);
    if (!dh.b->eng) {
        QMessageBox::warning(w, qs(vb_app_title()), "This DHTML Application needs Qt WebEngine (libvbweb.so).");
    }
    QObject::connect(aback, &QAction::triggered, w, []() { if (dh.b && !dh.b->back.empty()) dh.b->navigate(dh.b->back.back().given, 320, 1); });
    QObject::connect(afwd, &QAction::triggered, w, []() { if (dh.b && !dh.b->fwd.empty()) dh.b->navigate(dh.b->fwd.back().given, 320, 2); });
    QObject::connect(aref, &QAction::triggered, w, []() { if (dh.b) dh.b->refresh(); });
    QObject::connect(addr, &QLineEdit::returnPressed, w, [addr]() { if (dh.b) dh.b->navigate(addr->text(), 0, 0); });
    auto *poll = new QTimer(w);                 /* the title and the address of the page shown */
    QObject::connect(poll, &QTimer::timeout, w, [w, addr]() {
        if (!dh.b) return;
        QString u = dh.b->cur.url.isLocalFile() ? QDir::toNativeSeparators(dh.b->cur.url.toLocalFile()) : dh.b->cur.url.toString();
        if (!addr->hasFocus() && addr->text() != u) addr->setText(u);
        QString t = dh.b->eng ? dh.b->eng->title() : QString();
        if (t.isEmpty() || t.startsWith("data:") || t.startsWith("file:")) t = dh.b->name;
        QString wt = t.isEmpty() ? dh.project : t + " - " + dh.project;
        if (w->windowTitle() != wt) w->setWindowTitle(wt);
    });
    poll->start(200);
    extern int vb_main_args(char ***argv);
    char **av = nullptr;                        /* the page to show first: the program's first argument (F5 of the IDE) */
    QString start = vb_main_args(&av) > 1 && av ? QString::fromLocal8Bit(av[1]) : QString();
    if (start.isEmpty() && !dh.defs.empty()) {
        vb_i32 m2 = vb_mark();
        start = QDir(qs(vb_app_path())).filePath(dh.defs[0].file);
        vb_release(m2);
    }
    w->show();
    if (!start.isEmpty()) dh.b->navigate(QFileInfo(start).isRelative() && QFileInfo::exists(start) ? QFileInfo(start).absoluteFilePath() : start, 256, 0);
    QString test = qEnvironmentVariable("LINBASIC_DHTML_TEST");
    if (qEnvironmentVariableIsSet("LINBASIC_DHTML_TEST"))
        dh_robot(test.split('+', Qt::SkipEmptyParts), 1000);
    QEventLoop loop;
    dh.loop = &loop;
    loop.exec();
    dh.loop = nullptr;
    if (!dh.closing) { dh.closing = true; dh_leave(); }
    delete dh.b;
    dh.b = nullptr;
    delete dh.ctl;
    dh.ctl = nullptr;
    vb_ofree(&dh.self);
    vb_ofree(&dh.factory);
}
#else
void vbf_dhtml_run(vbobj factory)
{
    (void)factory;
    vb_raise_full(5, vs(QString()), vs(QString("A DHTML Application runs in Internet Explorer on Windows: make it as its "
                                               "ActiveX DLL (lbvc --target win32 / win64) and open its page")));
}
#endif
