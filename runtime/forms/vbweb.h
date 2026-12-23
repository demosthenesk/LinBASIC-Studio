/* vbweb.h - the WebBrowser engine of LinBASIC Studio on Linux (Phase 34): the forms runtime (ocx_web.inc) and
 * libvbweb.so (vbweb.cpp, Qt WebEngine) see each other only through these two interfaces. The forms runtime opens
 * libvbweb.so with dlopen when a WebBrowser is made; without it the WebBrowser stays the simple one of QTextBrowser.
 * ABI 2 (Phase 61): the synchronous messages of a page (the host of DHTML Applications, dhtml.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#pragma once
#include <QWidget>
#include <QUrl>
#include <QByteArray>
#include <QString>

#define LBWEB_ABI 2

struct LbWebEngine;
/* the control that uses an engine (OcxWebBrowser) */
struct LbWebHost {
    virtual ~LbWebHost() {}
    /* a navigation of the main frame the page starts itself (a link, a GET form, script): true lets the engine
       go on (the control does not take it), false: the control navigates itself (its events) */
    virtual bool web_navigate(const QUrl &u, int type) = 0;
    virtual void web_loaded(bool ok) = 0;       /* the page given to show_page / load_url is there */
    virtual LbWebEngine *web_new_window() = 0;  /* a new window (target=_blank, window.open): 0 cancels it */
    virtual void web_message(const QString &m) = 0;   /* a message of the bridge (a POST form) */
    /* Phase 61: a synchronous message of the page (__lbsync(m) of the bridge, set_sync): the page waits for the
       answer; meanwhile the calls of the bridge (run) go through the page's own request */
    virtual QString web_sync(const QString &m) { (void)m; return QString(); }
};
struct LbWebEngine {
    virtual ~LbWebEngine() {}
    virtual QWidget *widget() = 0;
    virtual void set_host(LbWebHost *h) = 0;
    virtual void set_bridge(const QString &js) = 0;   /* a script of every document (its own world) */
    virtual void show_page(const QByteArray &html, const QUrl &base) = 0;
    virtual void load_url(const QUrl &u) = 0;
    virtual QString title() = 0;
    /* synchronous JavaScript (world 0: the page's, 1: the bridge's): the result as a string; ok false when
       the page did not answer */
    virtual QString js(const QString &code, int world, bool *ok) = 0;
    virtual void stop() = 0;
    virtual void set_zoom(double f) = 0;
    virtual bool print(bool prompt) = 0;
    virtual bool save(const QString &path) = 0;
    /* Phase 61 (ABI 2): the bridge in the page's own world (instead of set_bridge), with __lbsync(m): a message
       the host answers at once (LbWebHost::web_sync) - a request of the page to a server of this process on
       127.0.0.1, which keeps the page waiting while the program runs */
    virtual void set_sync(const QString &bridge) = 0;
    /* a call of the bridge: call = the JSON array [op, handle, name, args, value] of __lbw.run; while the page
       waits in __lbsync the call goes back to it as the answer of its request (no runJavaScript: the page is
       busy), else as js() in the world of the bridge. The result: __lbw.run's JSON */
    virtual QString run(const QString &call, bool *ok) = 0;
};
extern "C" {
typedef LbWebEngine *(*lbweb_create_fn)(QWidget *parent, int abi);
}
