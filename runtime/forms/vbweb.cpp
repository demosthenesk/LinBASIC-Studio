/* vbweb.cpp - libvbweb.so: the WebBrowser control of LinBASIC Studio on Qt WebEngine (Linux, Phase 34): HTML, CSS,
 * JavaScript of today's browsers. The forms runtime (ocx_web.inc) keeps the events of Internet Explorer and the
 * MSHTML Document; this library shows the pages, runs their scripts and answers the bridge (vbweb.h).
 * In a package: libexec/QtWebEngineProcess, resources/, translations/qtwebengine_locales/ (web_env).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbweb.h"
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineScript>
#include <QWebEngineScriptCollection>
#include <QWebEngineSettings>
#include <QEventLoop>
#include <QTimer>
#include <QPointer>
#include <QFileInfo>
#include <QDir>
#include <QCoreApplication>
#include <QtGlobal>
#include <QPrinter>
#include <QPrintDialog>
#include <QWebEngineDownloadRequest>
#include <QTcpServer>
#include <QTcpSocket>
#include <QRandomGenerator>
#include <QJsonDocument>
#include <QJsonValue>
#include <QJsonArray>
#include <dlfcn.h>
#include <memory>
#include <vector>
#include <cstdio>

/* Qt WebEngine of a package (lbvc --package: qt.conf, libexec/QtWebEngineProcess, resources/, translations/
 * qtwebengine_locales/, lib/ next to the program) or of the Qt of the AppImage of LinBASIC Studio (the same layout
 * under its prefix): the process, its data and its libraries for the processes of Chromium too */
static bool web_layout(const QString &p)
{
    if (!QFileInfo(p + "/libexec/QtWebEngineProcess").isExecutable()) return false;
    if (qEnvironmentVariableIsEmpty("QTWEBENGINEPROCESS_PATH"))
        qputenv("QTWEBENGINEPROCESS_PATH", QFile::encodeName(p + "/libexec/QtWebEngineProcess"));
    if (QDir(p + "/resources").exists() && qEnvironmentVariableIsEmpty("QTWEBENGINE_RESOURCES_PATH"))
        qputenv("QTWEBENGINE_RESOURCES_PATH", QFile::encodeName(p + "/resources"));
    if (QDir(p + "/translations/qtwebengine_locales").exists() && qEnvironmentVariableIsEmpty("QTWEBENGINE_LOCALES_PATH"))
        qputenv("QTWEBENGINE_LOCALES_PATH", QFile::encodeName(p + "/translations/qtwebengine_locales"));
    if (QDir(p + "/lib").exists()) {
        QByteArray l = qgetenv("LD_LIBRARY_PATH");
        qputenv("LD_LIBRARY_PATH", QFile::encodeName(p + "/lib") + (l.isEmpty() ? QByteArray() : ":" + l));
    }
    return true;
}
static void web_env()
{
    static bool done = false;
    if (done) return;
    done = true;
    QStringList c;
    c << QCoreApplication::applicationDirPath();
    Dl_info di;                                 /* the Qt whose libQt6Core the program uses: its prefix */
    if (dladdr((void *)&qVersion, &di) && di.dli_fname)
        c << QFileInfo(QString::fromLocal8Bit(di.dli_fname)).absolutePath() + "/..";
    for (const QString &p : c) if (web_layout(QDir::cleanPath(p))) break;
    /* an AppImage: the sandbox of Chromium needs a setuid helper or user namespaces it does not have there */
    if (!qEnvironmentVariableIsEmpty("APPIMAGE") && qEnvironmentVariableIsEmpty("QTWEBENGINE_DISABLE_SANDBOX"))
        qputenv("QTWEBENGINE_DISABLE_SANDBOX", "1");
}

struct Engine;
struct Page : QWebEnginePage {
    Engine *eng;
    Page(QWebEngineProfile *pr, QObject *parent, Engine *e) : QWebEnginePage(pr, parent), eng(e) {}
    bool acceptNavigationRequest(const QUrl &u, NavigationType t, bool main) override;
    QWebEnginePage *createWindow(WebWindowType) override;
    void javaScriptConsoleMessage(JavaScriptConsoleMessageLevel, const QString &m, int, const QString &) override;
};

struct Engine : LbWebEngine {
    QPointer<QWebEngineView> view;
    Page *page = nullptr;
    LbWebHost *host = nullptr;
    bool own = false;                           /* a load of the control itself is going on */
    bool dead = false;                          /* its render process could not start or ended: no more JavaScript */
    QString bridge;
    QTimer watch;                               /* a page that never loads (no render process): the control goes on */
    /* Phase 61: the synchronous messages of the page (set_sync): a server on 127.0.0.1; a frame for each message
       the page waits in (nested: a call of the program makes the page raise an event again) */
    struct Frame { QPointer<QTcpSocket> sock; bool have = false; QString result; QEventLoop *loop = nullptr; };
    QTcpServer *srv = nullptr;
    QString token;
    std::vector<Frame *> frames;
    std::vector<QPointer<QTcpSocket>> used;
    int bridge_world = 1;                       /* set_sync: the page's own world (0) */

    explicit Engine(QWidget *parent)
    {
        view = new QWebEngineView(parent);
        page = new Page(QWebEngineProfile::defaultProfile(), view, this);
        view->setPage(page);
        page->settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessFileUrls, true);
        page->settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, true);
        page->settings()->setAttribute(QWebEngineSettings::JavascriptCanOpenWindows, true);
        QObject::connect(page, &QWebEnginePage::loadFinished, [this](bool ok) {
            watch.stop();
            if (!own) return;
            own = false;
            if (host) host->web_loaded(ok);
        });
        /* Chromium's render process: it ends (a crash, a limit of memory: ulimit -v is too small for its address
         * space), or it never starts; the events of the control come all the same, its DOM gives errors */
        QObject::connect(page, &QWebEnginePage::renderProcessTerminated, [this](QWebEnginePage::RenderProcessTerminationStatus st, int) {
            if (st == QWebEnginePage::NormalTerminationStatus) return;
            lost();
        });
        watch.setSingleShot(true);
        QObject::connect(&watch, &QTimer::timeout, [this]() { if (own) lost(); });
    }
    void lost()
    {
        watch.stop();
        dead = true;
        if (!own) return;
        own = false;
        if (host) host->web_loaded(false);
    }
    ~Engine() override { if (view) { page->disconnect(); view->deleteLater(); } }
    QWidget *widget() override { return view; }
    void set_host(LbWebHost *h) override { host = h; }
    void set_bridge(const QString &js) override
    {
        bridge = js;
        QWebEngineScript s;
        s.setName("lbweb-bridge");
        s.setSourceCode(js);
        s.setInjectionPoint(QWebEngineScript::DocumentCreation);
        s.setWorldId(QWebEngineScript::ApplicationWorld);
        s.setRunsOnSubFrames(false);
        page->scripts().insert(s);
    }
    void show_page(const QByteArray &html, const QUrl &base) override
    {
        own = true;
        if (dead) { QTimer::singleShot(0, view, [this]() { lost(); }); return; }
        watch.start(30000);
        if (html.size() < 1500000) page->setContent(html, "text/html;charset=UTF-8", base);
        else page->load(base);                  /* (setContent: a data: URL of at most 2 MB) */
    }
    void load_url(const QUrl &u) override
    {
        own = true;
        if (dead) { QTimer::singleShot(0, view, [this]() { lost(); }); return; }
        watch.start(60000);
        page->load(u);
    }
    QString title() override { return page->title(); }
    QString js(const QString &code, int world, bool *ok) override
    {
        if (dead) { if (ok) *ok = false; return QString(); }
        struct St { QString r; bool done = false; QEventLoop *loop = nullptr; };
        auto st = std::make_shared<St>();
        page->runJavaScript(code, world ? QWebEngineScript::ApplicationWorld : QWebEngineScript::MainWorld,
                            [st](const QVariant &v) {
                                st->r = v.toString();
                                st->done = true;
                                if (st->loop) st->loop->quit();
                            });
        if (!st->done) {
            QEventLoop loop;
            st->loop = &loop;
            QTimer t;
            t.setSingleShot(true);
            QObject::connect(&t, &QTimer::timeout, &loop, &QEventLoop::quit);
            t.start(15000);
            auto c = QObject::connect(page, &QWebEnginePage::renderProcessTerminated, &loop, &QEventLoop::quit);
            loop.exec(QEventLoop::ExcludeUserInputEvents);
            QObject::disconnect(c);
            st->loop = nullptr;
            if (!st->done) dead = true;         /* no answer in 15 seconds: the render process is gone */
        }
        if (ok) *ok = st->done;
        return st->r;
    }
    void stop() override { page->triggerAction(QWebEnginePage::Stop); }
    void set_zoom(double f) override { page->setZoomFactor(f); }
    bool print(bool prompt) override
    {
        QPrinter pr;
        if (prompt) {
            QPrintDialog dlg(&pr, view);
            if (dlg.exec() != QDialog::Accepted) return false;
        }
        bool done = false, okp = false;
        QEventLoop loop;
        auto c = QObject::connect(view, &QWebEngineView::printFinished, [&](bool s) { okp = s; done = true; loop.quit(); });
        view->print(&pr);
        if (!done) loop.exec(QEventLoop::ExcludeUserInputEvents);
        QObject::disconnect(c);
        return okp;
    }
    bool save(const QString &path) override
    {
        page->save(path, QWebEngineDownloadRequest::CompleteHtmlSaveFormat);
        return true;
    }

    /* ------------------------------------------------ Phase 61: the page's synchronous messages */
    void set_sync(const QString &js) override
    {
        bridge_world = 0;
        if (!srv) {
            srv = new QTcpServer(view);
            srv->listen(QHostAddress::LocalHost, 0);
            token = QString::number(QRandomGenerator::global()->generate64(), 16);
            QObject::connect(srv, &QTcpServer::newConnection, view, [this]() {
                while (srv->hasPendingConnections()) accept(srv->nextPendingConnection());
            });
        }
        QString url = QString("http://127.0.0.1:%1/%2").arg(srv->serverPort()).arg(token);
        QWebEngineScript s;
        s.setName("lbweb-bridge");
        s.setSourceCode("window.__lbsyncurl=" + QString::fromUtf8(QJsonDocument(QJsonArray{ url }).toJson(QJsonDocument::Compact))
                        + "[0];\n" + js);
        s.setInjectionPoint(QWebEngineScript::DocumentCreation);
        s.setWorldId(QWebEngineScript::MainWorld);
        s.setRunsOnSubFrames(false);
        page->scripts().insert(s);
    }
    static void reply(QTcpSocket *s, const QString &txt, bool options = false)
    {
        if (!s) return;
        QByteArray b = txt.toUtf8();
        QByteArray h = "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n"
                       "Cache-Control: no-store\r\nConnection: close\r\n";
        if (options) h += "Access-Control-Allow-Methods: POST\r\nAccess-Control-Allow-Headers: *\r\n"
                          "Access-Control-Allow-Private-Network: true\r\n";
        h += "Content-Length: " + QByteArray::number(b.size()) + "\r\n\r\n";
        s->write(h + b);
        s->flush();
        s->disconnectFromHost();
    }
    void accept(QTcpSocket *s)
    {
        auto buf = std::make_shared<QByteArray>();
        if (frames.empty()) {                   /* (the sockets of the messages before: none of them is busy now) */
            for (auto &o : used) if (o) o->deleteLater();
            used.clear();
        }
        used.push_back(s);
        QObject::connect(s, &QTcpSocket::readyRead, s, [this, s, buf]() {
            buf->append(s->readAll());
            int he = buf->indexOf("\r\n\r\n");
            if (he < 0) return;
            QByteArray head = buf->left(he);
            int cl = 0;
            for (const QByteArray &l : head.split('\n'))
                if (l.trimmed().toLower().startsWith("content-length:")) cl = l.mid(l.indexOf(':') + 1).trimmed().toInt();
            if (buf->size() < he + 4 + cl) return;
            QObject::disconnect(s, &QTcpSocket::readyRead, nullptr, nullptr);
            QByteArray first = head.left(head.indexOf("\r\n"));
            if (first.startsWith("OPTIONS")) { reply(s, QString(), true); return; }
            if (!first.contains("/" + token.toLatin1())) { reply(s, QString()); return; }
            QString b = QString::fromUtf8(buf->mid(he + 4, cl));
            if (b.startsWith("r:")) {           /* the answer of a call (run) the program waits for */
                if (frames.empty()) { reply(s, "a:"); return; }
                Frame *f = frames.back();
                f->sock = s; f->result = b.mid(2); f->have = true;
                if (f->loop) f->loop->quit();
                return;
            }
            if (!b.startsWith("m:")) { reply(s, "a:"); return; }
            Frame f;
            f.sock = s;
            frames.push_back(&f);
            QString ans = host ? host->web_sync(b.mid(2)) : QString();
            frames.pop_back();
            reply(f.sock, "a:" + ans);
        });
    }
    QString run(const QString &call, bool *ok) override
    {
        if (!frames.empty() && !dead) {         /* the page waits in __lbsync: the call is the answer of its request */
            Frame *f = frames.back();
            f->have = false;
            reply(f->sock, "c:" + call);
            f->sock = nullptr;
            QEventLoop loop;
            f->loop = &loop;
            QTimer t;
            t.setSingleShot(true);
            QObject::connect(&t, &QTimer::timeout, &loop, &QEventLoop::quit);
            t.start(15000);
            auto c = QObject::connect(page, &QWebEnginePage::renderProcessTerminated, &loop, &QEventLoop::quit);
            if (!f->have) loop.exec(QEventLoop::ExcludeUserInputEvents);
            QObject::disconnect(c);
            f->loop = nullptr;
            if (ok) *ok = f->have;
            if (!f->have) dead = true;
            return f->result;
        }
        QString code = "(function(c){return window.__lbw?window.__lbw.run(c[0],c[1],c[2],c[3],c[4]):"
                       "'{\"t\":\"x\",\"m\":\"bridge\"}';})(" + call + ")";
        return js(code, bridge_world, ok);
    }
};

bool Page::acceptNavigationRequest(const QUrl &u, NavigationType t, bool main)
{
    if (!main) return true;                     /* frames: the engine's */
    if (t == NavigationTypeTyped || t == NavigationTypeRedirect || u.scheme() == "data") return true;   /* the control's own */
    if (!eng->host) return true;
    return eng->host->web_navigate(u, (int)t);
}
QWebEnginePage *Page::createWindow(WebWindowType)
{
    if (!eng->host) return nullptr;
    LbWebEngine *e = eng->host->web_new_window();
    return e ? static_cast<Engine *>(e)->page : nullptr;
}
void Page::javaScriptConsoleMessage(JavaScriptConsoleMessageLevel, const QString &m, int line, const QString &src)
{
    if (qEnvironmentVariableIsSet("LINBASIC_WEB_CONSOLE"))   /* (the page's console: its errors, for the tests) */
        fprintf(stderr, "web console: %s (%s:%d)\n", m.toUtf8().constData(), src.toUtf8().constData(), line);
    if (m.startsWith(QChar(1)) && m.mid(1, 4) == "lbw:" && eng->host) eng->host->web_message(m.mid(5));
}

extern "C" __attribute__((visibility("default"))) LbWebEngine *lbweb_create(QWidget *parent, int abi)
{
    if (abi != LBWEB_ABI) return nullptr;
    web_env();
    return new Engine(parent);
}
