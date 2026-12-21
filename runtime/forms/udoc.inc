/* udoc.inc - ActiveX documents (Phase 56): the user documents (.dob) of an ActiveX Document EXE / DLL, their .vbd
 * files and the document host of the runtime.
 *
 * A user document is an object of its class compiled as a user control is (vbf_formdef.mdi == 4): its window and
 * controls are built when it is made, then the host puts the window into its view. The host is a window of its own
 * (Internet Explorer's part, for the programs of LinBASIC Studio): the document with its scroll bars, its menus
 * merged into the host's menu bar (NegotiatePosition), Back / Forward, an address line, and HTML pages through the
 * WebBrowser of Phase 34 (libvbweb.so; the simple one of QTextBrowser without it).
 *
 * As VB6 with Internet Explorer (oracle VB-TESTS/DEV-56, VB6 SP6 and IE 11 on Windows 7):
 *  - the .vbd is an OLE compound file whose root storage has the document's CLSID; Make writes it with no stream,
 *    a save adds the stream "CONTENTS": the property stream of msvbvm60 (_ExtentX / _ExtentY first, HIMETRIC of the
 *    document's ScaleWidth / ScaleHeight, then what WriteProperties wrote) - byte for byte as VB6, but for the time
 *    of the root's modification;
 *  - opening: Initialize, InitProperties (no CONTENTS) or ReadProperties, Resize, Show, EnterFocus (and GotFocus
 *    when no control of the document can have the focus);
 *  - NavigateTo returns at once: the navigation comes from the message queue. PropertyChanged made the document
 *    "modified": the host asks "This document has been modified. Do you want to save changes?" (Yes: its
 *    WriteProperties into the .vbd, No, Cancel: the document stays) between an ExitFocus and an EnterFocus; then the
 *    next document's Initialize and Init/ReadProperties, then the old one's ExitFocus / LostFocus (LostFocus first
 *    when the document itself had the focus), Hide and Terminate (when the program keeps no reference), then the
 *    new one's Resize, Show, EnterFocus;
 *  - a relative Target of NavigateTo is error 691; SetViewport moves to whole SmallChange steps without a Scroll
 *    event; MinWidth / MinHeight (default: the size of the designer) bring the scroll bars, each with its Resize;
 *  - Parent is the container (TypeName IWebBrowser2): LocationName, LocationURL (file:///...), Quit, GoBack ...
 * Included by vbforms.cpp (after propstream.inc and uctl_async.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QMainWindow>
#include <QToolBar>
#include <QStackedWidget>
#include <QScrollBar>
#include <QLineEdit>
#include <QFileDialog>
#include <QDateTime>

/* ---------------------------------------------------------------- the .vbd: an OLE compound file */
static void cfb_w16(QByteArray &b, int at, vb_u16 v) { memcpy(b.data() + at, &v, 2); }
static void cfb_w32(QByteArray &b, int at, vb_u32 v) { memcpy(b.data() + at, &v, 4); }
static vb_u32 cfb_r32(const QByteArray &b, qint64 at) { vb_u32 v = 0; if (at >= 0 && at + 4 <= b.size()) memcpy(&v, b.constData() + at, 4); return v; }
static vb_u16 cfb_r16(const QByteArray &b, qint64 at) { vb_u16 v = 0; if (at >= 0 && at + 2 <= b.size()) memcpy(&v, b.constData() + at, 2); return v; }
static const vb_u32 CFB_FREE = 0xFFFFFFFFu, CFB_END = 0xFFFFFFFEu, CFB_FAT = 0xFFFFFFFDu;

/* a directory entry (128 bytes) */
static void cfb_entry(QByteArray &b, int at, const char *name, int type, int color, vb_u32 child,
                      const unsigned char *clsid, vb_u32 start, vb_u32 size, bool mtime)
{
    int n = (int)strlen(name);
    for (int i = 0; i < n; i++) cfb_w16(b, at + 2 * i, (vb_u16)(unsigned char)name[i]);
    cfb_w16(b, at + 0x40, (vb_u16)((n + 1) * 2));
    b[at + 0x42] = (char)type; b[at + 0x43] = (char)color;
    cfb_w32(b, at + 0x44, CFB_FREE); cfb_w32(b, at + 0x48, CFB_FREE); cfb_w32(b, at + 0x4C, child);
    if (clsid) memcpy(b.data() + at + 0x50, clsid, 16);
    if (mtime) {                                /* FILETIME: 100 ns since 1601 */
        qint64 ms = QDateTime::currentMSecsSinceEpoch();
        quint64 ft = (quint64)ms * 10000ull + 116444736000000000ull;
        memcpy(b.data() + at + 0x6C, &ft, 8);
    }
    cfb_w32(b, at + 0x74, start); cfb_w32(b, at + 0x78, size);
}
static void cfb_empty_entry(QByteArray &b, int at)
{
    cfb_w32(b, at + 0x44, CFB_FREE); cfb_w32(b, at + 0x48, CFB_FREE); cfb_w32(b, at + 0x4C, CFB_FREE);
}
/* the bytes of a .vbd as VB6 writes it: the header, the FAT, the directory, and for CONTENTS under 4096 bytes the
   mini FAT and the mini stream (sectors 2, 3 ...); a larger CONTENTS in sectors of its own */
static QByteArray vbd_bytes(const unsigned char *clsid, const QByteArray *contents)
{
    const int S = 512;
    bool has = contents != nullptr;
    int len = has ? contents->size() : 0;
    bool mini = has && len < 4096;
    int nmini = mini ? (len + 63) / 64 : 0;                     /* mini sectors */
    int nmss = mini ? (nmini * 64 + S - 1) / S : 0;             /* sectors of the mini stream */
    int nbig = has && !mini ? (len + S - 1) / S : 0;            /* sectors of a large CONTENTS */
    int nminifat = mini ? (nmini * 4 + S - 1) / S : 0;
    int ndata = 1 + nminifat + nmss + nbig;                     /* directory, mini FAT, mini stream / stream */
    int nfat = 1;
    while ((nfat + ndata) > nfat * (S / 4)) nfat++;
    int total = nfat + ndata;
    QByteArray b(S * (1 + total), '\0');
    /* the header */
    static const unsigned char sig[8] = { 0xD0, 0xCF, 0x11, 0xE0, 0xA1, 0xB1, 0x1A, 0xE1 };
    memcpy(b.data(), sig, 8);
    cfb_w16(b, 0x18, 0x3E); cfb_w16(b, 0x1A, 3); cfb_w16(b, 0x1C, 0xFFFE); cfb_w16(b, 0x1E, 9); cfb_w16(b, 0x20, 6);
    cfb_w32(b, 0x2C, (vb_u32)nfat);
    int dirsec = nfat, mfsec = nfat + 1, mssec = nfat + 1 + nminifat, bigsec = nfat + 1;
    cfb_w32(b, 0x30, (vb_u32)dirsec);
    cfb_w32(b, 0x38, 0x1000);
    cfb_w32(b, 0x3C, mini ? (vb_u32)mfsec : CFB_END); cfb_w32(b, 0x40, (vb_u32)nminifat);
    cfb_w32(b, 0x44, CFB_END); cfb_w32(b, 0x48, 0);
    for (int i = 0; i < 109; i++) cfb_w32(b, 0x4C + 4 * i, i < nfat ? (vb_u32)i : CFB_FREE);
    /* the FAT */
    auto sec = [&](int s) { return S * (1 + s); };
    for (int i = 0; i < nfat * (S / 4); i++) cfb_w32(b, sec(0) + 4 * i, CFB_FREE);
    auto fat = [&](int s, vb_u32 v) { cfb_w32(b, sec(0) + 4 * s, v); };
    for (int i = 0; i < nfat; i++) fat(i, CFB_FAT);
    fat(dirsec, CFB_END);
    auto chain = [&](int first, int n) { for (int i = 0; i < n; i++) fat(first + i, i + 1 < n ? (vb_u32)(first + i + 1) : CFB_END); };
    if (mini) { chain(mfsec, nminifat); chain(mssec, nmss); }
    if (nbig) chain(bigsec, nbig);
    /* the directory: the root (its CLSID, the time), CONTENTS, then empty entries */
    int d = sec(dirsec);
    cfb_entry(b, d, "Root Entry", 5, 0, has ? 1 : CFB_FREE, clsid, mini ? (vb_u32)mssec : CFB_END,
              mini ? (vb_u32)(nmini * 64) : 0, true);
    if (has) cfb_entry(b, d + 128, "CONTENTS", 2, 1, CFB_FREE, nullptr, mini ? 0 : (vb_u32)bigsec, (vb_u32)len, false);
    for (int i = has ? 2 : 1; i < 4; i++) cfb_empty_entry(b, d + 128 * i);
    if (mini) {
        for (int i = 0; i < nminifat * (S / 4); i++) cfb_w32(b, sec(mfsec) + 4 * i, CFB_FREE);
        for (int i = 0; i < nmini; i++) cfb_w32(b, sec(mfsec) + 4 * i, i + 1 < nmini ? (vb_u32)(i + 1) : CFB_END);
        memcpy(b.data() + sec(mssec), contents->constData(), (size_t)len);
    } else if (nbig) memcpy(b.data() + sec(bigsec), contents->constData(), (size_t)len);
    return b;
}
/* a compound file: the CLSID of its root and its stream CONTENTS (has: it is there); false: not a compound file */
static bool vbd_parse(const QByteArray &f, unsigned char *clsid, QByteArray *contents, bool *has)
{
    *has = false;
    static const unsigned char sig[8] = { 0xD0, 0xCF, 0x11, 0xE0, 0xA1, 0xB1, 0x1A, 0xE1 };
    if (f.size() < 512 || memcmp(f.constData(), sig, 8) != 0) return false;
    int shift = cfb_r16(f, 0x1E), mshift = cfb_r16(f, 0x20);
    if (shift < 7 || shift > 16 || mshift < 2 || mshift > shift) return false;
    qint64 S = 1LL << shift, MS = 1LL << mshift;
    vb_u32 cutoff = cfb_r32(f, 0x38);
    std::vector<vb_u32> fatsecs;
    vb_u32 nfat = cfb_r32(f, 0x2C);
    for (int i = 0; i < 109 && (vb_u32)fatsecs.size() < nfat; i++) fatsecs.push_back(cfb_r32(f, 0x4C + 4 * i));
    for (vb_u32 x = cfb_r32(f, 0x44), guard = 0; x < CFB_FAT && (vb_u32)fatsecs.size() < nfat && guard < 4096; guard++) {   /* DIFAT */
        qint64 at = 512 + (qint64)x * S;
        for (qint64 k = 0; k < S / 4 - 1 && (vb_u32)fatsecs.size() < nfat; k++) fatsecs.push_back(cfb_r32(f, at + 4 * k));
        x = cfb_r32(f, at + S - 4);
    }
    auto next = [&](vb_u32 s) -> vb_u32 {
        qint64 per = S / 4;
        qint64 i = s / per;
        if (i >= (qint64)fatsecs.size()) return CFB_END;
        return cfb_r32(f, 512 + (qint64)fatsecs[(size_t)i] * S + 4 * (s % per));
    };
    auto read_chain = [&](vb_u32 s, qint64 size) -> QByteArray {
        QByteArray o;
        for (int guard = 0; s < CFB_FAT && guard < 1000000 && (size < 0 || o.size() < size); guard++) {
            qint64 at = 512 + (qint64)s * S;
            if (at + S > f.size()) { o.append(f.mid(at)); break; }
            o.append(f.constData() + at, (int)S);
            s = next(s);
        }
        if (size >= 0 && o.size() > size) o.truncate((int)size);
        return o;
    };
    QByteArray dir = read_chain(cfb_r32(f, 0x30), -1);
    if (dir.size() < 128) return false;
    memcpy(clsid, dir.constData() + 0x50, 16);
    vb_u32 msstart = cfb_r32(dir, 0x74);
    qint64 mssize = cfb_r32(dir, 0x78);
    for (int e = 1; e * 128 + 128 <= dir.size(); e++) {
        int at = e * 128;
        if (dir[at + 0x42] != 2) continue;
        int nl = cfb_r16(dir, at + 0x40) / 2 - 1;
        if (nl < 0 || nl > 31) continue;
        QString nm;
        for (int i = 0; i < nl; i++) nm += QChar(cfb_r16(dir, at + 2 * i));
        if (nm.compare("CONTENTS", Qt::CaseInsensitive) != 0) continue;
        vb_u32 start = cfb_r32(dir, at + 0x74), size = cfb_r32(dir, at + 0x78);
        if (size < cutoff) {                    /* in the mini stream */
            QByteArray ms = read_chain(msstart, mssize);
            QByteArray mfat = read_chain(cfb_r32(f, 0x3C), -1);
            QByteArray o;
            for (vb_u32 s = start, guard = 0; s < CFB_FAT && o.size() < (int)size && guard < 1000000; guard++) {
                qint64 a = (qint64)s * MS;
                if (a + MS > ms.size()) break;
                o.append(ms.constData() + a, (int)MS);
                s = cfb_r32(mfat, 4 * (qint64)s);
            }
            o.truncate((int)std::min<qint64>(size, o.size()));
            *contents = o;
        } else *contents = read_chain(start, size);
        *has = true;
        break;
    }
    return true;
}

/* ---------------------------------------------------------------- the classes of the documents */
struct UDocCls { std::string progid, name; unsigned char clsid[16]; const vb_class *cls; };
static std::vector<UDocCls> &udoc_classes() { static std::vector<UDocCls> v; return v; }
extern "C" void vbf_udoc_register(const char *progid, const char *clsid, const vb_class *cls)
{
    UDocCls c;
    c.progid = progid ? progid : "";
    size_t dot = c.progid.rfind('.');
    c.name = dot == std::string::npos ? c.progid : c.progid.substr(dot + 1);
    memset(c.clsid, 0, 16);
    if (clsid) ps_guid_bytes(clsid, c.clsid);
    c.cls = cls;
    udoc_classes().push_back(c);
}
static const UDocCls *udoc_class_of(const unsigned char *clsid)
{
    for (const UDocCls &c : udoc_classes()) if (!memcmp(c.clsid, clsid, 16)) return &c;
    return nullptr;
}
static const UDocCls *udoc_class_of_obj(vbobj o)
{
    o = vb_oid(o);
    for (const UDocCls &c : udoc_classes()) if (o && o->cls == c.cls) return &c;
    return nullptr;
}

/* ---------------------------------------------------------------- the life of the project (Phase 56b)
 * VB6's ActiveX Document DLL in Internet Explorer: when no document of it is left (a page of HTML shown), IE frees the
 * DLL; the next document loads it again - its module variables start again, Sub Main runs again, and the objects the
 * modules held go (their Class_Terminate) at the unload (VB-TESTS/DEV-56/b t5: DocB Terminate, CLife Terminate, then
 * Main, DocA Initialize). The EXE ends with its last document, with the same lines (p5). Here: the module state is
 * reset (the compiler's lbvc_udoc_reset) at that moment - the host when it shows a page, the COM server when its
 * container asks DllCanUnloadNow with no object of it left - and Sub Main runs before the next document. */
static void (*udoc_reset_fn)(void);
static void (*udoc_main_fn)(void);
static bool udoc_unloaded;
extern "C" void vbf_udoc_lifetime(void (*reset)(void), void (*main)(void)) { udoc_reset_fn = reset; udoc_main_fn = main; }
extern "C" int vbf_udoc_unload(void)
{
    if (!udoc_reset_fn || udoc_unloaded) return 0;
    udoc_unloaded = true;
    vb_i32 m = vb_mark();
    udoc_reset_fn();
    vb_release(m);
    if (vb_errpend) vb_unhandled();
    return 1;
}
/* before a new document: Sub Main again after an unload */
static void udoc_reload(void)
{
    if (!udoc_unloaded) return;
    udoc_unloaded = false;
    if (!udoc_main_fn) return;
    vb_i32 m = vb_mark();
    udoc_main_fn();
    vb_release(m);
    if (vb_errpend) vb_unhandled();
}

/* ---------------------------------------------------------------- the state of a document in the host */
struct DocHost;
struct DocView;
struct UDocState {
    DocHost *host = nullptr;                    /* the host of the runtime, or */
    void *site = nullptr;                       /* a container of COM (Internet Explorer: udocsrv.c) */
    const vbf_udoc_cb *cb = nullptr;
    DocView *view = nullptr;                    /* where it is shown */
    QString path;                               /* its .vbd */
    QUrl url;
    bool dirty = false;                         /* PropertyChanged since the last save */
    double minw = 4800, minh = 3600;            /* MinWidth, MinHeight (twips) */
    int scrollbars = 3, hsmall = 225, vsmall = 225;
    bool continuous = true;
    int vl = 0, vt = 0;                         /* the viewport's place (pixels) */
    int vw = 0, vh = 0, aw = 0, ah = 0;         /* the viewport and the document (pixels) */
    bool sized = false;                         /* a Resize was given */
    bool selffocus = false;                     /* the document itself has the focus (no control can) */
    bool modal = false;                         /* its container has a dialog (EnableModeless FALSE, Phase 56b) */
    bool frozen = false;                        /* after such a dialog: the focus as it was, until a click into it */
    bool infocus = false;                       /* between its EnterFocus and its ExitFocus */
    bool shown = false;                         /* between its Show and its Hide (a container of COM) */
};
static std::map<vbobj, UDocState *> udoc_states;   /* the documents alive */
static UDocState *udoc_state(vbobj o) { auto it = udoc_states.find(vb_oid(o)); return it == udoc_states.end() ? nullptr : it->second; }

static void udoc_go(DocHost *h, const QUrl &u, int how);   /* how: 0 a new entry of the history, -1 back, +1 forward */
static void udoc_quit(DocHost *h);

/* the view of the document: its window inside, with the scroll bars of the document (17 pixels, as Windows') */
struct DocView : QWidget {
    vbobj cur = nullptr;                        /* the document in it (weak) */
    const vbf_udoc_cb *cb = nullptr;            /* (a container of COM: its window, the parent of this one) */
    void *site = nullptr;
    QWidget *port;
    QScrollBar *hs, *vs;
    QWidget *corner;
    explicit DocView(QWidget *parent = nullptr) : QWidget(parent)
    {
        port = new QWidget(this);
        hs = new QScrollBar(Qt::Horizontal, this);
        vs = new QScrollBar(Qt::Vertical, this);
        corner = new QWidget(this);
        corner->setAutoFillBackground(true);
        hs->hide(); vs->hide(); corner->hide();
    }
    void resizeEvent(QResizeEvent *) override;
    /* (Alt+F4 with the focus in the document: Qt would close this window, a child of the container's; VB6's goes
       to the container's own window - Office Binder, Internet Explorer close. VB-TESTS/DEV-56/b lbd r3, Phase 56b) */
    void closeEvent(QCloseEvent *e) override
    {
        if (cb && cb->close_root) { e->ignore(); cb->close_root(site); return; }
        QWidget::closeEvent(e);
    }
};

/* the object of a document goes (vbf_form_clear): its state with it (udoc_states: the documents alive) */
static void udoc_forget(vbobj o)
{
    auto it = udoc_states.find(o);
    if (it == udoc_states.end()) return;
    UDocState *u = it->second;
    udoc_states.erase(it);
    if (u->cb && u->view) { u->view->cur = nullptr; u->view->hide(); u->view->deleteLater(); }   /* (COM: its own view) */
    delete u;
}

/* the container: Internet Explorer's part (Parent of the documents) */
struct DocHost : QMainWindow {
    DocView *view = nullptr;
    QStackedWidget *stack = nullptr;
    QLineEdit *addr = nullptr;
    QAction *aback = nullptr, *afwd = nullptr;
    QMenu *mfile = nullptr, *mgo = nullptr, *mhelp = nullptr;
    QList<QAction *> merged;                    /* the document's menus in the menu bar */
    QWidget *webw = nullptr;
    LbWebEngine *web = nullptr;
    QTextBrowser *simple = nullptr;
    std::vector<QUrl> hist;
    int pos = -1;
    vbobj cur = nullptr;                        /* the document shown (a reference) */
    QUrl cururl;
    QString title;                              /* LocationName of a page */
    bool busy = false, closing = false;
    vbobj parent_obj = nullptr;                 /* Parent (the same object for every document) */
    DocHost();
    void closeEvent(QCloseEvent *e) override;
    void update_ui();
};

static void udoc_layout(vbobj o, bool event);

void DocView::resizeEvent(QResizeEvent *)
{
    if (cur) udoc_layout(cur, true);
}

/* the size of the document's window: ScaleWidth / ScaleHeight, then its Resize (as uctl_size) */
static void udoc_area(vbobj o, int pw, int ph)
{
    FormState *us = fstate(o);
    double cw = pw * TPP, ch = ph * TPP;
    us->clientw = cw; us->clienth = ch;
    if (us->w) us->w->resize(pw, ph);
    if (us->g.pw != pw || us->g.ph != ph) gfx_resize(&us->g, pw, ph);
    if (us->g.scalemode == 1) { us->g.sw = cw; us->g.sh = ch; }
    else if (us->g.scalemode != 0) gfx_rescale(&us->g);
    align_layout(us);
}

/* the scroll bars and the viewport: a bar when the document's minimum is larger than the room, the horizontal
   one first (VB6: MinWidth brings the horizontal bar, then MinHeight the vertical one - a Resize each) */
static void udoc_layout(vbobj o, bool event)
{
    UDocState *u = udoc_state(o);
    if (!u || !u->view) return;
    DocView *v = u->view;
    FormState *us = fstate(o);
    const int SB = 17;
    int W = v->width(), H = v->height();
    int mw = (int)(u->minw / TPP), mh = (int)(u->minh / TPP);
    bool hbar = false, vbar = false;
    for (int pass = 0; pass < 3; pass++) {
        int rw = W - (vbar ? SB : 0), rh = H - (hbar ? SB : 0);
        bool h2 = (u->scrollbars & 1) && mw > rw, v2 = (u->scrollbars & 2) && mh > rh;
        if (h2 == hbar && v2 == vbar) break;
        hbar = h2; vbar = v2;
    }
    int vw = std::max(0, W - (vbar ? SB : 0)), vh = std::max(0, H - (hbar ? SB : 0));
    int aw = std::max(vw, (u->scrollbars & 1) ? mw : 0), ah = std::max(vh, (u->scrollbars & 2) ? mh : 0);
    v->port->setGeometry(0, 0, vw, vh);
    v->hs->setVisible(hbar); v->vs->setVisible(vbar); v->corner->setVisible(hbar && vbar);
    if (hbar) v->hs->setGeometry(0, vh, vw, SB);
    if (vbar) v->vs->setGeometry(vw, 0, SB, vh);
    if (hbar && vbar) v->corner->setGeometry(vw, vh, SB, SB);
    v->hs->blockSignals(true); v->vs->blockSignals(true);
    v->hs->setRange(0, std::max(0, aw - vw)); v->hs->setPageStep(std::max(1, vw)); v->hs->setSingleStep(std::max(1, (int)(u->hsmall / TPP)));
    v->vs->setRange(0, std::max(0, ah - vh)); v->vs->setPageStep(std::max(1, vh)); v->vs->setSingleStep(std::max(1, (int)(u->vsmall / TPP)));
    u->vl = std::min(u->vl, std::max(0, aw - vw)); u->vt = std::min(u->vt, std::max(0, ah - vh));
    v->hs->setValue(u->vl); v->vs->setValue(u->vt);
    v->hs->blockSignals(false); v->vs->blockSignals(false);
    bool changed = !u->sized || aw != u->aw || ah != u->ah || vw != u->vw || vh != u->vh;
    u->vw = vw; u->vh = vh; u->aw = aw; u->ah = ah;
    if (us->w) {
        if (us->w->parentWidget() != v->port) us->w->setParent(v->port);
        us->w->move(-u->vl, -u->vt);
    }
    if (changed || us->clientw != aw * TPP || us->clienth != ah * TPP) udoc_area(o, aw, ah);
    if (event && changed) { u->sized = true; fire_form(o, "resize"); }
}

/* the user scrolls: the Scroll event (SetViewport gives none) */
static void udoc_scrolled(DocView *v)
{
    vbobj o = v->cur;
    UDocState *u = o ? udoc_state(o) : nullptr;
    if (!u) return;
    int l = v->hs->value(), t = v->vs->value();
    if (l == u->vl && t == u->vt) return;
    u->vl = l; u->vt = t;
    FormState *us = fstate(o);
    if (us->w) us->w->move(-l, -t);
    fire_form(o, "scroll");
}

/* ---------------------------------------------------------------- Parent: the container (IWebBrowser2) */
static DocHost *udoc_host_of(vbobj o);
static vbvar udhost_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    DocHost *h = udoc_host_of(o);
    std::string n = lower(name);
    bool set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!h) { vb_raise(91); return vb_v_empty(); }
    if (n == "locationurl") return vstr(h->cururl.toString(QUrl::FullyEncoded).replace("%20", " "));
    if (n == "locationname") {
        if (h->cururl.isLocalFile() && h->cur) return vstr(QFileInfo(h->cururl.toLocalFile()).fileName());
        return vstr(h->title.isEmpty() ? h->cururl.toString() : h->title);
    }
    if (n == "quit") { DocHost *hh = h; post([hh]() { udoc_quit(hh); }); return vb_v_empty(); }
    if (n == "navigate" || n == "navigate2") {
        if (argc < 1) { vb_raise(449); return vb_v_empty(); }
        vb_i32 m = vb_mark();
        QString t = qs(vb_v2s(argv[0])).trimmed();
        vb_release(m);
        QUrl u = t.contains("://") ? QUrl(t) : QUrl::fromLocalFile(native(t));
        DocHost *hh = h;
        post([hh, u]() { udoc_go(hh, u, 0); });
        return vb_v_empty();
    }
    if (n == "goback" || n == "goforward") {
        int d = n == "goback" ? -1 : 1;
        if (h->pos + d < 0 || h->pos + d >= (int)h->hist.size()) { vb_raise((vb_i32)0x80004005u); return vb_v_empty(); }
        DocHost *hh = h;
        post([hh, d]() { if (hh->pos + d >= 0 && hh->pos + d < (int)hh->hist.size()) udoc_go(hh, hh->hist[hh->pos + d], d); });
        return vb_v_empty();
    }
    if (n == "gohome" || n == "gosearch" || n == "refresh" || n == "refresh2" || n == "stop") return vb_v_empty();
    if (n == "busy") return vb_v_bool(h->busy ? -1 : 0);
    if (n == "readystate") return vb_v_l(h->busy ? 1 : 4);
    if (n == "document") return vb_vtmp(vb_v_obj(h->cur));
    if (n == "application" || n == "parent") return vb_vtmp(vb_v_obj(o));
    if (n == "container") return vb_vtmp(vb_v_obj(nullptr));
    if (n == "toplevelcontainer" || n == "visible" || n == "toolbar" || n == "statusbar" || n == "menubar" || n == "addressbar") {
        if (set) {
            bool on = vb_v2bool(argv[argc - 1]) != 0;
            if (n == "visible") h->setVisible(on);
            return vb_v_empty();
        }
        return vb_v_bool(n == "visible" ? (h->isVisible() ? -1 : 0) : -1);
    }
    if (n == "name") return vstr(QString("LinBASIC Studio Document Host"));
    if (n == "type") return vstr(QString(h->cur ? "ActiveX Document" : "HTML Document"));
    if (n == "fullname") return vstr(QCoreApplication::applicationFilePath());
    if (n == "path") return vstr(QCoreApplication::applicationDirPath() + "/");
    if (n == "statustext") return set ? vb_v_empty() : vstr(QString());
    if (n == "fullscreen" || n == "theatermode" || n == "offline" || n == "silent" || n == "registerasbrowser" ||
        n == "registerasdroptarget" || n == "resizable")
        return set ? vb_v_empty() : vb_v_bool(n == "resizable" || n == "registerasdroptarget" ? -1 : 0);
    if (n == "left" || n == "top" || n == "width" || n == "height") {
        QRect g = h->geometry();
        if (set) {
            int v = vb_v2i(argv[argc - 1]);
            if (n == "left") h->move(v, h->y()); else if (n == "top") h->move(h->x(), v);
            else if (n == "width") h->resize(v, h->height()); else h->resize(h->width(), v);
            return vb_v_empty();
        }
        return vb_v_l(n == "left" ? g.x() : n == "top" ? g.y() : n == "width" ? g.width() : g.height());
    }
    if (n == "hwnd") return vb_v_l(hwnd_of(h));
    *found = 0;
    return vb_v_empty();
}
static const vb_class CLS_UDHOST = { "IWebBrowser2", (vb_i32)sizeof(vbobjh), nullptr, nullptr, nullptr, nullptr, 0, nullptr,
                                     nullptr, nullptr, nullptr, udhost_member, nullptr };
static DocHost *udoc_host_of(vbobj o) { o = vb_oid(o); return o ? (DocHost *)o->ext : nullptr; }

/* ---------------------------------------------------------------- the document's Hyperlink */
static QUrl udoc_target(const QString &t0, const QString &loc, bool *ok)
{
    QString t = t0.trimmed();
    *ok = true;
    QUrl u;
    if (t.contains("://") || t.startsWith("mailto:", Qt::CaseInsensitive) || t.startsWith("about:", Qt::CaseInsensitive)) u = QUrl(t);
#ifdef _WIN32
    else if ((t.size() > 2 && t[1] == ':' && (t[2] == '\\' || t[2] == '/')) || t.startsWith("\\\\")) u = QUrl::fromLocalFile(t);
#else
    else if (t.startsWith('/') || (t.size() > 2 && t[1] == ':' && (t[2] == '\\' || t[2] == '/'))) u = QUrl::fromLocalFile(native(t));
#endif
    else { *ok = false; return u; }             /* a relative target: Internet Explorer has no base for it (691) */
    if (!loc.isEmpty()) u.setFragment(loc.startsWith('#') ? loc.mid(1) : loc);
    return u;
}
static vbvar udhlink_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind;
    std::string n = lower(name);
    *found = 1;
    vbobj doc = (vbobj)vb_oid(o)->ext;
    UDocState *u = udoc_state(doc);
    DocHost *h = u ? u->host : nullptr;
    if (n == "goback" || n == "goforward") {
        int d = n == "goback" ? -1 : 1;
        if (u && u->cb) { int e = u->cb->go(u->site, d); if (e) vb_raise(e); return vb_v_empty(); }   /* (Internet Explorer) */
        if (!h || h->pos + d < 0 || h->pos + d >= (int)h->hist.size()) { vb_raise(691); return vb_v_empty(); }
        post([h, d]() { if (h->pos + d >= 0 && h->pos + d < (int)h->hist.size()) udoc_go(h, h->hist[h->pos + d], d); });
        return vb_v_empty();
    }
    if (n == "navigateto") {
        if (argc < 1) { vb_raise(449); return vb_v_empty(); }
        vb_i32 m = vb_mark();
        QString t = qs(vb_v2s(argv[0]));
        QString loc = argc > 1 && !vb_ismissing(argv[1]) ? qs(vb_v2s(argv[1])) : QString();
        vb_release(m);
        if (vb_errpend) return vb_v_empty();
        if (t.trimmed().isEmpty()) { vb_raise(5); return vb_v_empty(); }
        bool ok;
        QUrl url = udoc_target(t, loc, &ok);
        if (ok && u && u->cb) {                 /* Internet Explorer: its hyperlink frame */
            int e = u->cb->navigate(u->site, t.trimmed().toUtf8().constData(), loc.toUtf8().constData());
            if (e) vb_raise(e);
            return vb_v_empty();
        }
        if (!ok || !h) { vb_raise(691); return vb_v_empty(); }
        post([h, url]() { udoc_go(h, url, 0); });
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class CLS_UDHLINK = { "Hyperlink", (vb_i32)sizeof(vbobjh), nullptr, nullptr, nullptr, nullptr, 0, nullptr,
                                      nullptr, nullptr, nullptr, udhlink_member, nullptr };

/* ---------------------------------------------------------------- the document's own members */
static vbvar udoc_self_member(vbobj o, FormState *st, const std::string &n, bool set, vbvar val, vb_i32 argc, vbvar *argv,
                              int *found)
{
    UDocState *u = udoc_state(o);
    *found = 1;
    if (n == "hyperlink") {
        vbobj h = vb_onew(&CLS_UDHLINK);
        h->ext = vb_oid(o);                     /* weak: the document outlives it */
        return vb_vtmp(vb_v_obj(h));
    }
    if (n == "parent") {
        if (u && u->cb) {                       /* Internet Explorer: its IWebBrowser2 */
            vbvar r = vb_v_empty();
            if (!u->cb->parent(u->site, &r)) { vb_raise(398); return vb_v_empty(); }
            return vb_vtmp(r);
        }
        if (!u || !u->host) { vb_raise(398); return vb_v_empty(); }   /* Client Site not available */
        return vb_vtmp(vb_v_obj(u->host->parent_obj));
    }
    if (n == "propertychanged") { if (u) u->dirty = true; return vb_v_empty(); }
    if (n == "asyncread") { async_read(o, argc, argv); return vb_v_empty(); }
    if (n == "cancelasyncread") { async_cancel(o, argc, argv); return vb_v_empty(); }
    if (n == "viewportleft" || n == "viewporttop" || n == "viewportwidth" || n == "viewportheight") {
        if (set) { vb_raise(383); return vb_v_empty(); }   /* read-only */
        int v = !u ? 0 : n == "viewportleft" ? u->vl : n == "viewporttop" ? u->vt : n == "viewportwidth" ? u->vw : u->vh;
        if (!u && (n == "viewportwidth" || n == "viewportheight")) return vb_v_f((float)(n == "viewportwidth" ? st->clientw : st->clienth));
        return vb_v_f((float)(v * TPP));
    }
    if (n == "minwidth" || n == "minheight") {
        double dflt = n == "minwidth" ? propn(st->def->props, "ClientWidth", 4800) : propn(st->def->props, "ClientHeight", 3600);
        if (!set) return vb_v_f((float)(u ? (n == "minwidth" ? u->minw : u->minh) : dflt));
        double v = vb_v2d(val);
        if (vb_errpend) return vb_v_empty();
        if (v < 0) { vb_raise(380); return vb_v_empty(); }
        if (u) { (n == "minwidth" ? u->minw : u->minh) = v; if (u->view && u->view->cur == vb_oid(o)) udoc_layout(o, true); }
        return vb_v_empty();
    }
    if (n == "scrollbars") {
        if (!set) return vb_v_i((vb_i16)(u ? u->scrollbars : propn(st->def->props, "ScrollBars", 3)));
        int v = vb_v2i(val);
        if (v < 0 || v > 3) { vb_raise(380); return vb_v_empty(); }
        if (u) { u->scrollbars = v; if (u->view && u->view->cur == vb_oid(o)) udoc_layout(o, true); }
        return vb_v_empty();
    }
    if (n == "hscrollsmallchange" || n == "vscrollsmallchange") {
        bool hz = n[0] == 'h';
        if (!set) return vb_v_f((float)(u ? (hz ? u->hsmall : u->vsmall) : propn(st->def->props, hz ? "HScrollSmallChange" : "VScrollSmallChange", 225)));
        double v = vb_v2d(val);
        if (v <= 0) { vb_raise(380); return vb_v_empty(); }
        if (u) { (hz ? u->hsmall : u->vsmall) = (int)v; if (u->view && u->view->cur == vb_oid(o)) udoc_layout(o, false); }
        return vb_v_empty();
    }
    if (n == "continuousscroll") {
        if (set) { if (u) u->continuous = vb_v2bool(val) != 0; return vb_v_empty(); }
        return vb_v_bool(!u || u->continuous ? -1 : 0);
    }
    if (n == "setviewport") {                   /* whole SmallChange steps; no Scroll event (VB6, DEV-56 p1) */
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        double l = vb_v2d(argv[0]), t = vb_v2d(argv[1]);
        if (vb_errpend) return vb_v_empty();
        if (u && u->view && u->view->cur == vb_oid(o)) {
            int hs = std::max(1, u->hsmall), vs = std::max(1, u->vsmall);
            int lt = (int)(std::floor(std::max(0.0, l) / hs) * hs), tt = (int)(std::floor(std::max(0.0, t) / vs) * vs);
            u->vl = std::min((int)(lt / TPP), std::max(0, u->aw - u->vw));
            u->vt = std::min((int)(tt / TPP), std::max(0, u->ah - u->vh));
            udoc_layout(o, false);
        }
        return vb_v_empty();
    }
    if (n == "width" || n == "height") {
        if (set) { vb_raise(382); return vb_v_empty(); }
        return vb_v_f((float)(n == "width" ? st->clientw : st->clienth));
    }
    if (n == "name") return vstr(QString::fromUtf8(st->def->name));
    if (n == "canpropertychange") return vb_v_bool(-1);
    if (n == "setfocus") {
        if (st->w) st->w->setFocus();
        return vb_v_empty();
    }
    static const std::set<std::string> no = { "show", "hide", "caption", "left", "top", "move", "windowstate", "visible",
                                              "icon", "zorder", "activeform", "arrange", "mdichild", "controlbox",
                                              "minbutton", "maxbutton", "showintaskbar", "moveable", "keypreview",
                                              "extender", "ambient", "containerhwnd", "parentcontrols",
                                              "validatecontrols", "activecontrol" };
    if (no.count(n)) { vb_raise(438); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the life of a document in the host */
static void udoc_menus_in(DocHost *h, vbobj o)
{
    FormState *st = fstate(o);
    if (!st->menubar) return;
    /* NegotiatePosition: 1 Left (after File), 2 Middle (after those, before Go), 3 Right (after Go, before Help); 0
       None: not in the container - as VB6's document in IE 11: "File Left Middle Go to Favorites Right Help Help"
       (VB-TESTS/DEV-56/b p3, Phase 56b; the host has no Favorites, and one Help) */
    QAction *go = h->mgo->menuAction();
    QList<QAction *> left, mid, right;
    for (vbobj co : st->ctls) {
        Ctl *c = C(co);
        if (!c || c->kind != K_MENU || !c->def || c->def->parent >= 0 || !c->act) continue;
        int np = (int)propn(c->def->props, "NegotiatePosition", 0);
        (np == 1 ? left : np == 2 ? mid : np == 3 ? right : left).append(c->act);
        if (np == 0) left.removeLast();
    }
    QMenuBar *mb = h->menuBar();
    auto ins = [&](QList<QAction *> &l, QAction *before) {
        for (QAction *a : l) { mb->insertAction(before, a); h->merged.append(a); }
    };
    ins(left, go);                              /* File | Left | Middle | Go | Right | Help */
    ins(mid, go);
    ins(right, h->mhelp->menuAction());
}
static void udoc_menus_out(DocHost *h)
{
    for (QAction *a : h->merged) h->menuBar()->removeAction(a);
    h->merged.clear();
}

/* the focus comes into the document: EnterFocus, and GotFocus when no control of it can take the focus */
static void udoc_activate(vbobj o)
{
    UDocState *u = udoc_state(o);
    FormState *st = fstate(o);
    if (u) u->infocus = true;
    fire_form(o, "enterfocus");
    Ctl *first = uctl_first(st);
    if (u) u->selffocus = first == nullptr;
    if (first && first->w) { st->focus = first->self; first->w->setFocus(); }
    else { if (st->w) { st->w->setFocusPolicy(Qt::StrongFocus); st->w->setFocus(); } fire_form(o, "gotfocus"); }
}
/* (closing: the container closes the object still shown - Office Binder; VB6's LostFocus comes before its ExitFocus
   then, VB-TESTS/DEV-56/b bd. No second ExitFocus when the focus has left the document already - Phase 56b) */
static void udoc_deactivate(vbobj o, bool closing = false)
{
    UDocState *u = udoc_state(o);
    bool was = !u || u->infocus;
    if (u) u->infocus = false;
    if (u && (u->selffocus || closing)) { fire_form(o, "lostfocus"); if (was) fire_form(o, "exitfocus"); }
    else { if (was) fire_form(o, "exitfocus"); fire_form(o, "lostfocus"); }
}

/* the .vbd of a document: its WriteProperties into CONTENTS */
static bool udoc_save(vbobj o)
{
    UDocState *u = udoc_state(o);
    const UDocCls *dc = udoc_class_of_obj(o);
    if (!u || !dc || u->path.isEmpty()) return false;
    FormState *st = fstate(o);
    vbobj bag = vb_onew(&CLS_BAG);
    PropBag *b = new PropBag;
    b->font = st->font;
    bag->ext = b;
    vb_oaddref(bag);
    vbvar a[1] = { vb_v_obj(bag) };
    vb_i32 m = vb_mark();
    fire_form(o, "writeproperties", 1, a);
    vb_release(m);
    if (vb_errpend) { vb_orelease(bag); return false; }
    vb_i32 ex = (vb_i32)std::lround(st->clientw * 2540.0 / 1440.0), ey = (vb_i32)std::lround(st->clienth * 2540.0 / 1440.0);
    int err = 0;
    QByteArray s = ps_write(b, &ex, &ey, &err);
    vb_orelease(bag);
    if (err) { vb_raise(err); return false; }
    QFile f(u->path);
    if (!f.open(QIODevice::WriteOnly)) { vb_raise(75); return false; }
    f.write(vbd_bytes(dc->clsid, &s));
    f.close();
    u->dirty = false;
    return true;
}

/* "Do you want to save changes?" (the dialog of msvbvm60): 6 Yes, 7 No, 2 Cancel */
static int udoc_ask_save(vbobj o)
{
    UDocState *u = udoc_state(o);
    bool com = u && u->cb;                      /* (a container of COM: the focus itself says it) */
    if (!com) { if (u) u->infocus = false; fire_form(o, "exitfocus"); }
    int r;
    /* the tests: the answers without the dialog, one after the other (VBRT_UDOC_SAVE=yes, no, cancel: "cancel,no") */
    static int asked = 0;
    const char *e = getenv("VBRT_UDOC_SAVE");
    if (e && *e) {
        QStringList l = QString::fromUtf8(e).split(',', Qt::SkipEmptyParts);
        QString a = l.isEmpty() ? QString("y") : l[std::min(asked, (int)l.size() - 1)].trimmed().toLower();
        asked++;
        r = a.startsWith('y') ? 6 : a.startsWith('n') ? 7 : 2;
    }
    else {
        vb_i32 m = vb_mark();
        QString title = u ? QDir::toNativeSeparators(u->path) : QString();
        r = msgbox_hook(vs(QString::fromUtf8("This document has been modified. Do you want to save changes?\r\n\r\n"
                                 "Yes:Saves your changes\r\nNo:Discards your changes\r\nCancel:Keeps this document open")),
                        3, vs(title));
        vb_release(m);
    }
    if (!com) { if (u) u->infocus = true; fire_form(o, "enterfocus"); }
    return r;
}

/* the document shown goes: its focus, Hide, out of the view, and the host's reference (Terminate when it was the
   last one) */
static void udoc_leave(DocHost *h)
{
    vbobj o = h->cur;
    if (!o) return;
    udoc_deactivate(o);
    fire_form(o, "hide");
    udoc_menus_out(h);
    FormState *st = fstate(o);
    if (st->w) { st->w->hide(); st->w->setParent(nullptr); }
    async_cancel_all(o);
    auto it = udoc_states.find(o);
    if (it != udoc_states.end()) { it->second->host = nullptr; it->second->view = nullptr; }
    h->view->cur = nullptr;
    h->cur = nullptr;
    vb_orelease(o);
}

/* the window and the history after a navigation */
void DocHost::update_ui()
{
    if (aback) aback->setEnabled(pos > 0);
    if (afwd) afwd->setEnabled(pos >= 0 && pos + 1 < (int)hist.size());
    if (addr) addr->setText(cururl.isLocalFile() ? QDir::toNativeSeparators(cururl.toLocalFile()) : cururl.toString());
    QString nm = cur && cururl.isLocalFile() ? QFileInfo(cururl.toLocalFile()).fileName() : (title.isEmpty() ? cururl.toString() : title);
    setWindowTitle(nm + " - " + qs(vb_app_title()));
}

/* a .vbd: its document made, read, then shown in place of the one before */
static bool udoc_open_vbd(DocHost *h, const QUrl &url)
{
    QString path = url.toLocalFile();
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        vb_i32 m = vb_mark();
        msgbox_hook(vs(QString("The file %1 could not be opened.").arg(QDir::toNativeSeparators(path))), 16, vb_app_title());
        vb_release(m);
        return false;
    }
    QByteArray data = f.readAll();
    f.close();
    unsigned char clsid[16];
    QByteArray contents;
    bool has = false;
    const UDocCls *dc = vbd_parse(data, clsid, &contents, &has) ? udoc_class_of(clsid) : nullptr;
    if (!dc) {
        vb_i32 m = vb_mark();
        msgbox_hook(vs(QString("%1 is not a document of this program.").arg(QDir::toNativeSeparators(path))), 16, vb_app_title());
        vb_release(m);
        return false;
    }
    udoc_reload();                              /* (after an unload: Sub Main first) */
    vb_i32 m = vb_mark();
    vbobj o = vb_onew(dc->cls);                 /* UserDocument_Initialize */
    if (!o || vb_errpend) { vb_release(m); if (vb_errpend) vb_unhandled(); return false; }
    vb_oaddref(o);
    o = vb_oid(o);
    uctl_load(o);
    FormState *st = fstate(o);
    build_menus(st);
    if (st->menubar) { st->w->layout()->setMenuBar(nullptr); st->menubar->hide(); }
    UDocState *u = new UDocState;
    u->path = path; u->url = url;
    u->minw = propn(st->def->props, "ClientWidth", 4800); u->minh = propn(st->def->props, "ClientHeight", 3600);
    u->scrollbars = (int)propn(st->def->props, "ScrollBars", 3);
    u->hsmall = (int)propn(st->def->props, "HScrollSmallChange", 225);
    u->vsmall = (int)propn(st->def->props, "VScrollSmallChange", 225);
    u->continuous = propn(st->def->props, "ContinuousScroll", -1) != 0;
    udoc_states[o] = u;
    if (has) {                                  /* ReadProperties with the bag of CONTENTS */
        vbobj bag = vb_onew(&CLS_BAG);
        PropBag *b = new PropBag;
        b->font = st->font;
        bag->ext = b;
        ps_read(b, (const unsigned char *)contents.constData(), contents.size());
        b->started = true;
        vbvar a[1] = { vb_v_obj(bag) };
        fire_form(o, "readproperties", 1, a);
    } else fire_form(o, "initproperties");
    vb_release(m);
    if (vb_errpend) vb_unhandled();
    udoc_leave(h);                              /* the one before goes now */
    u->host = h;
    u->view = h->view;
    h->view->cur = o;
    h->cur = o;
    h->cururl = url;
    h->title.clear();
    h->stack->setCurrentWidget(h->view);
    st->w->setParent(h->view->port);
    st->w->move(0, 0);
    st->w->show();
    udoc_menus_in(h, o);
    udoc_layout(o, true);                       /* Resize */
    fire_form(o, "show");
    udoc_activate(o);
    return true;
}

/* a page: the WebBrowser's view */
struct UDocWebHost : LbWebHost {
    DocHost *h;
    explicit UDocWebHost(DocHost *x) : h(x) {}
    bool web_navigate(const QUrl &u, int type) override
    {
        (void)type;
        if (u.path().endsWith(".vbd", Qt::CaseInsensitive)) { DocHost *hh = h; post([hh, u]() { udoc_go(hh, u, 0); }); return false; }
        return true;
    }
    void web_loaded(bool ok) override { (void)ok; if (h->web) { h->title = h->web->title(); h->update_ui(); } }
    LbWebEngine *web_new_window() override { return nullptr; }
    void web_message(const QString &) override {}
};
static void udoc_simple_refresh(DocHost *h, const QUrl &page, const QString &html)
{
    /* <meta http-equiv="refresh" content="n;url=x">: the simple view has no engine for it */
    static const QRegularExpression re("<meta[^>]*http-equiv\\s*=\\s*[\"']?refresh[\"']?[^>]*content\\s*=\\s*[\"']\\s*(\\d+)\\s*;\\s*url\\s*=\\s*([^\"'>]+)[\"']",
                                       QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch mt = re.match(html);
    if (!mt.hasMatch()) return;
    int sec = mt.captured(1).toInt();
    QUrl to = page.resolved(QUrl(mt.captured(2).trimmed()));
    QUrl was = page;
    QTimer::singleShot(sec * 1000, h, [h, to, was]() { if (!h->cur && h->cururl == was) udoc_go(h, to, 0); });
}
static bool udoc_open_page(DocHost *h, const QUrl &url)
{
    udoc_leave(h);
    if (udoc_states.empty()) vbf_udoc_unload();  /* no document left: VB6's server unloaded (Phase 56b) */
    h->cururl = url;
    h->title.clear();
    if (!h->webw) {
        lbweb_create_fn fn = web_factory();
        if (fn) {
            h->web = fn(nullptr, LBWEB_ABI);
            if (h->web) { h->web->set_host(new UDocWebHost(h)); h->webw = h->web->widget(); }
        }
        if (!h->webw) { h->simple = new QTextBrowser; h->simple->setOpenLinks(false); h->webw = h->simple;
            QObject::connect(h->simple, &QTextBrowser::anchorClicked, h, [h](const QUrl &l) { udoc_go(h, h->cururl.resolved(l), 0); }); }
        h->stack->addWidget(h->webw);
    }
    h->stack->setCurrentWidget(h->webw);
    if (h->web) h->web->load_url(url);
    else {
        QString html;
        if (url.isLocalFile()) {
            QFile f(url.toLocalFile());
            if (f.open(QIODevice::ReadOnly)) html = QString::fromUtf8(f.readAll());
        }
        h->simple->setHtml(html);
        static const QRegularExpression tre("<title>([^<]*)</title>", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch tm = tre.match(html);
        if (tm.hasMatch()) h->title = tm.captured(1).trimmed();
        udoc_simple_refresh(h, url, html);
    }
    return true;
}

static void udoc_go(DocHost *h, const QUrl &u, int how)
{
    if (!h || h->closing || h->busy) return;
    h->busy = true;
    if (h->cur) {
        UDocState *cu = udoc_state(h->cur);
        if (cu && cu->dirty) {
            int r = udoc_ask_save(h->cur);
            if (r == 2) { h->busy = false; return; }   /* Cancel: the document stays */
            if (r == 6 && !udoc_save(h->cur)) { if (vb_errpend) vb_unhandled(); }
            else if (r == 7) cu->dirty = false;
        }
    }
    bool ok = u.isLocalFile() && u.path().endsWith(".vbd", Qt::CaseInsensitive) ? udoc_open_vbd(h, u)
            : u.scheme() == "mailto" ? (QDesktopServices::openUrl(u), false) : udoc_open_page(h, u);
    if (ok) {
        if (how == 0) { if (h->pos + 1 < (int)h->hist.size()) h->hist.resize(h->pos + 1); h->hist.push_back(u); h->pos = (int)h->hist.size() - 1; }
        else h->pos += how;
        h->update_ui();
    }
    h->busy = false;
}

/* Parent.Quit, the window closed: the document goes (asked to save first), then the host */
static void udoc_quit(DocHost *h)
{
    if (!h || h->closing) return;
    if (h->cur) {
        UDocState *cu = udoc_state(h->cur);
        if (cu && cu->dirty) {
            int r = udoc_ask_save(h->cur);
            if (r == 2) return;
            if (r == 6) udoc_save(h->cur);
        }
    }
    h->closing = true;
    udoc_leave(h);
    if (udoc_states.empty()) vbf_udoc_unload();  /* (VB6: IE's end unloads the server - the Terminate of the objects
                                                   its modules held, VB-TESTS/DEV-56/b t5; Phase 56b) */
    h->hide();
    if (app) app->exit(0);
}
void DocHost::closeEvent(QCloseEvent *e)
{
    if (closing) { e->accept(); return; }
    e->ignore();
    udoc_quit(this);
}

DocHost::DocHost() : QMainWindow(nullptr)
{
    setAttribute(Qt::WA_DeleteOnClose, false);
    menuBar()->setNativeMenuBar(false);
    mfile = menuBar()->addMenu("&File");
    QAction *aopen = mfile->addAction("&Open...");
    mfile->addSeparator();
    QAction *aclose = mfile->addAction("&Close");
    mgo = menuBar()->addMenu("&Go");
    aback = mgo->addAction("&Back");
    afwd = mgo->addAction("&Forward");
    mhelp = menuBar()->addMenu("&Help");
    QAction *aabout = mhelp->addAction("&About");
    QToolBar *tb = addToolBar("Navigation");
    tb->setMovable(false);
    tb->addAction(aback); tb->addAction(afwd);
    addr = new QLineEdit;
    tb->addWidget(addr);
    stack = new QStackedWidget;
    view = new DocView;
    stack->addWidget(view);
    setCentralWidget(stack);
    QObject::connect(view->hs, &QScrollBar::valueChanged, this, [this]() { udoc_scrolled(view); });
    QObject::connect(view->vs, &QScrollBar::valueChanged, this, [this]() { udoc_scrolled(view); });
    QObject::connect(aback, &QAction::triggered, this, [this]() { if (pos > 0) udoc_go(this, hist[pos - 1], -1); });
    QObject::connect(afwd, &QAction::triggered, this, [this]() { if (pos + 1 < (int)hist.size()) udoc_go(this, hist[pos + 1], 1); });
    QObject::connect(aclose, &QAction::triggered, this, [this]() { udoc_quit(this); });
    QObject::connect(aopen, &QAction::triggered, this, [this]() {
        QString p = QFileDialog::getOpenFileName(this, "Open", QString(), "ActiveX Documents (*.vbd);;HTML (*.htm *.html);;All files (*)");
        if (!p.isEmpty()) udoc_go(this, QUrl::fromLocalFile(p), 0);
    });
    QObject::connect(aabout, &QAction::triggered, this, [this]() {
        vb_i32 m = vb_mark();
        msgbox_hook(vs(QString("The document host of LinBASIC Studio: the ActiveX documents of the program, as Internet Explorer shows them.")), 64, vb_app_title());
        vb_release(m);
    });
    QObject::connect(addr, &QLineEdit::returnPressed, this, [this]() {
        bool ok;
        QUrl u = udoc_target(addr->text(), QString(), &ok);
        if (!ok) u = QUrl::fromLocalFile(QFileInfo(addr->text()).absoluteFilePath());
        udoc_go(this, u, 0);
    });
    parent_obj = vb_onew(&CLS_UDHOST);
    parent_obj->ext = this;
    vb_oaddref(parent_obj);
    update_ui();
}

/* ---------------------------------------------------------------- a container of COM (Phase 56: Internet Explorer)
 * udocsrv.c gives the document to its container with IOleObject, IOleDocument, IOleDocumentView, IPersistFile ...;
 * the document itself (its window, its events, its PropertyBag) is here. Its window: a view with its scroll bars,
 * a native child of the container's window (as an .ocx's user control: ocxhost.inc). */
static UDocState *udoc_new_state(vbobj o)
{
    FormState *st = fstate(o);
    UDocState *u = new UDocState;
    u->minw = propn(st->def->props, "ClientWidth", 4800); u->minh = propn(st->def->props, "ClientHeight", 3600);
    u->scrollbars = (int)propn(st->def->props, "ScrollBars", 3);
    u->hsmall = (int)propn(st->def->props, "HScrollSmallChange", 225);
    u->vsmall = (int)propn(st->def->props, "VScrollSmallChange", 225);
    u->continuous = propn(st->def->props, "ContinuousScroll", -1) != 0;
    udoc_states[o] = u;
    return u;
}
static void udoc_com_focus_sync(vbobj d)
{
    UDocState *x = udoc_state(d);
    if (!x || !x->cb || !x->view || !x->view->isVisible()) return;
    /* (a dialog of the container: no focus event - VB6's in Office Binder, around its Save As and "save changes?";
       after it the container keeps the focus, and VB6's document has no event until a click into it, not when
       another program's window comes and goes - VB-TESTS/DEV-56/b bd r2; Phase 56b) */
    if (x->modal) return;
    if (x->frozen) {
        if (!QGuiApplication::mouseButtons() || QGuiApplication::focusWindow() != x->view->windowHandle()) return;
        x->frozen = false;
    }
    int hf = x->cb->has_focus ? x->cb->has_focus(x->site) : -2;
    if (hf == -1) return;                       /* (the container's own window: no change - udocsrv.c, an EXE) */
    bool inside = hf != -2 ? hf != 0
                           : QGuiApplication::focusWindow() && QGuiApplication::focusWindow() == x->view->windowHandle();
    if (inside == x->infocus) return;
    vb_i32 m = vb_mark();
    x->infocus = inside;
    fire_form(d, inside ? "enterfocus" : "exitfocus");
    vb_release(m);
    vb_err_clear_pending();
}
extern "C" void vbf_udoc_com_attach(vbobj o, void *site, const vbf_udoc_cb *cb)
{
    o = vb_oid(o);
    if (!o || udoc_state(o)) return;
    udoc_reload();                              /* (the server's Sub Main ran again before this object: component.c) */
    ensure_app();
    uctl_load(o);
    FormState *st = fstate(o);
    build_menus(st);
    if (st->menubar) { st->w->layout()->setMenuBar(nullptr); st->menubar->hide(); }
    UDocState *u = udoc_new_state(o);
    u->site = site; u->cb = cb;
    /* the focus of Windows: ExitFocus when it leaves the document (a dialog of the container, its address bar ...),
       EnterFocus when it comes back (VB6 in Internet Explorer: DEV-56 p1, around IE's "save changes?"); a moment
       after Qt's change, by the focus of Windows itself (the changes while IE activates its windows are no event) */
    static bool tracking = false;
    if (!tracking) {
        tracking = true;
        QObject::connect(qApp, &QGuiApplication::focusWindowChanged, qApp, [](QWindow *) {
            QTimer::singleShot(30, qApp, []() {
                std::vector<vbobj> docs;
                for (auto &kv : udoc_states) if (kv.second->cb && kv.second->view) docs.push_back(kv.first);
                for (vbobj d : docs) udoc_com_focus_sync(d);
            });
        });
    }
    /* (Phase 56b) an ActiveX Document EXE: IE's windows are another process's, whose focus changes Qt does not see
       here - the focus of Windows (the input queue IE's window shares with the document's) watched every 50 ms */
    static QTimer *poll = nullptr;
    if (cb && cb->poll && !poll) {
        poll = new QTimer(qApp);
        poll->setInterval(50);
        QObject::connect(poll, &QTimer::timeout, qApp, []() {
            /* (two documents alive: IE goes from one to the other - its focus moves before it lets the old one go,
               whose ExitFocus comes then; VB6's EXE gives none before it: DEV-56/b le32 res2) */
            if (udoc_states.size() > 1) return;
            std::vector<vbobj> docs;
            for (auto &kv : udoc_states) if (kv.second->cb && kv.second->cb->poll && kv.second->view) docs.push_back(kv.first);
            for (vbobj d : docs) udoc_com_focus_sync(d);
        });
        poll->start();
    }
}
/* udocsrv.c, before what it asks of the document (IPersistFile::Save ...): the focus as Windows has it now */
extern "C" void vbf_udoc_com_sync(vbobj o) { udoc_com_focus_sync(vb_oid(o)); }
/* IPersistFile::Save after Internet Explorer's "save changes?": the document has the focus again first (VB6: its
   EnterFocus before WriteProperties, DEV-56 p1) */
extern "C" void vbf_udoc_com_refocus(vbobj o)
{
    o = vb_oid(o);
    UDocState *x = udoc_state(o);
    if (!x || !x->view || !x->view->isVisible() || x->infocus) return;
    vb_i32 m = vb_mark();
    x->infocus = true;
    fire_form(o, "enterfocus");
    vb_release(m);
    vb_err_clear_pending();
}
extern "C" void vbf_udoc_com_path(vbobj o, const char *path)
{
    UDocState *u = udoc_state(o);
    if (u && path) { u->path = QString::fromUtf8(path); u->url = QUrl::fromLocalFile(u->path); }
}
/* InitProperties (has 0) or ReadProperties with the bag of CONTENTS; 0, or the error of its code */
extern "C" vb_i32 vbf_udoc_com_load(vbobj o, const void *d, int n, int has)
{
    o = vb_oid(o);
    FormState *st = fstate(o);
    vb_i32 m = vb_mark();
    if (has) {
        vbobj bag = vb_onew(&CLS_BAG);
        PropBag *b = new PropBag;
        b->font = st->font;
        bag->ext = b;
        if (n > 0) ps_read(b, (const unsigned char *)d, n);
        b->started = true;
        vbvar a[1] = { vb_v_obj(bag) };
        fire_form(o, "readproperties", 1, a);
    } else fire_form(o, "initproperties");
    vb_release(m);
    return vb_errpend ? 1 : 0;
}
/* a .vbd (or its bytes): its CONTENTS read (IPersistFile::Load, IPersistStreamInit::Load); 0, or an error */
extern "C" vb_i32 vbf_udoc_com_load_bytes(vbobj o, const void *d, int n)
{
    QByteArray f((const char *)d, n);
    unsigned char clsid[16];
    QByteArray contents;
    bool has = false;
    if (!vbd_parse(f, clsid, &contents, &has)) return vbf_udoc_com_load(o, d, n, n > 0);   /* the bytes of CONTENTS */
    return vbf_udoc_com_load(o, contents.constData(), contents.size(), has);
}
extern "C" vb_i32 vbf_udoc_com_load_file(vbobj o, const char *path)
{
    QFile f(QString::fromUtf8(path));
    if (!f.open(QIODevice::ReadOnly)) return 53;
    QByteArray d = f.readAll();
    f.close();
    vbf_udoc_com_path(o, path);
    return vbf_udoc_com_load_bytes(o, d.constData(), d.size());
}
/* WriteProperties: the stream of CONTENTS (malloc'ed); 0, or an error */
extern "C" vb_i32 vbf_udoc_com_save(vbobj o, void **out, int *n)
{
    o = vb_oid(o);
    *out = nullptr; *n = 0;
    FormState *st = fstate(o);
    vbobj bag = vb_onew(&CLS_BAG);
    PropBag *b = new PropBag;
    b->font = st->font;
    bag->ext = b;
    vb_oaddref(bag);
    vbvar a[1] = { vb_v_obj(bag) };
    vb_i32 m = vb_mark();
    fire_form(o, "writeproperties", 1, a);
    vb_release(m);
    if (vb_errpend) { vb_orelease(bag); return 1; }
    vb_i32 ex = (vb_i32)std::lround(st->clientw * 2540.0 / 1440.0), ey = (vb_i32)std::lround(st->clienth * 2540.0 / 1440.0);
    int err = 0;
    QByteArray s = ps_write(b, &ex, &ey, &err);
    vb_orelease(bag);
    if (err) return err;
    *out = malloc((size_t)std::max(1, (int)s.size()));
    if (!*out) return 7;
    memcpy(*out, s.constData(), (size_t)s.size());
    *n = s.size();
    UDocState *u = udoc_state(o);
    if (u) u->dirty = false;
    return 0;
}
/* the .vbd file itself: CONTENTS into it (Save of IPersistFile, the answer Yes) */
extern "C" vb_i32 vbf_udoc_com_save_file(vbobj o, const char *path)
{
    o = vb_oid(o);
    UDocState *u = udoc_state(o);
    const UDocCls *dc = udoc_class_of_obj(o);
    QString p = path && *path ? QString::fromUtf8(path) : (u ? u->path : QString());
    if (!dc || p.isEmpty()) return 75;
    void *d = nullptr; int n = 0;
    vb_i32 e = vbf_udoc_com_save(o, &d, &n);
    if (e) { free(d); return e; }
    QByteArray c((const char *)d, n);
    free(d);
    QFile f(p);
    if (!f.open(QIODevice::WriteOnly)) return 75;
    f.write(vbd_bytes(dc->clsid, &c));
    return 0;
}
extern "C" int vbf_udoc_com_dirty(vbobj o) { UDocState *u = udoc_state(o); return u && u->dirty; }
extern "C" void vbf_udoc_com_clean(vbobj o) { UDocState *u = udoc_state(o); if (u) u->dirty = false; }
/* the window: made a child of the container's window, moved; its Resize when its size changes */
extern "C" void *vbf_udoc_com_window(vbobj o, void *parent, int x, int y, int w, int h)
{
    o = vb_oid(o);
    UDocState *u = udoc_state(o);
    FormState *st = fstate(o);
    if (!u || !st->w) return nullptr;
    if (!u->view) {
        DocView *v = new DocView;
        u->view = v;
        v->cur = o;
        v->cb = u->cb; v->site = u->site;
        QObject::connect(v->hs, &QScrollBar::valueChanged, v, [v]() { udoc_scrolled(v); });
        QObject::connect(v->vs, &QScrollBar::valueChanged, v, [v]() { udoc_scrolled(v); });
        st->w->setParent(v->port);
        st->w->move(0, 0);
        st->w->show();
#ifdef _WIN32
        v->setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        v->setAttribute(Qt::WA_ShowWithoutActivating);
        v->setWindowTitle(QString::fromUtf8(st->def && st->def->name ? st->def->name : "UserDocument"));
        QVariant ph = QVariant::fromValue((WId)(quintptr)parent);
        v->setAttribute(Qt::WA_NativeWindow);
        v->winId();
        if (QWindow *qw = v->windowHandle()) {
            qw->setProperty("_q_embedded_native_parent_handle", ph);
            static std::map<quintptr, QPointer<QWindow>> foreign;
            QPointer<QWindow> &fw = foreign[(quintptr)parent];
            if (!fw) fw = QWindow::fromWinId((WId)(quintptr)parent);
            qw->setParent(fw);
        }
#else
        (void)parent;
#endif
    }
    DocView *v = u->view;
    v->setGeometry(x, y, std::max(0, w), std::max(0, h));
    /* (its Resize when it is shown, once with the size the container settled on - VB6 in Office Binder: one Resize
       before Show though the binder sizes the view twice, VB-TESTS/DEV-56/b bd; in IE one SetRect, the same) */
    udoc_layout(o, v->isVisible());
    return (void *)(quintptr)v->winId();
}
/* IPersistStorage::Load (Office Binder: a section from its file): VB6's document has a Resize at its design size
   then, before the container sizes it (VB-TESTS/DEV-56/b bd r3; not from IE's IPersistFile / IPersistMoniker) */
extern "C" void vbf_udoc_com_loaded(vbobj o)
{
    o = vb_oid(o);
    if (!udoc_state(o)) return;
    vb_i32 m = vb_mark();
    fire_form(o, "resize");
    vb_release(m);
    vb_err_clear_pending();
}
/* IOleObject::GetExtent: the document's size in HIMETRIC (its _ExtentX / _ExtentY) */
extern "C" void vbf_udoc_com_extent(vbobj o, int *cx, int *cy)
{
    FormState *st = fstate(vb_oid(o));
    *cx = st ? (int)std::lround(st->clientw * 2540.0 / 1440.0) : 0;
    *cy = st ? (int)std::lround(st->clienth * 2540.0 / 1440.0) : 0;
}
/* the container's IOleInPlaceActiveObject::EnableModeless (udocsrv.c; not Internet Explorer's) */
extern "C" void vbf_udoc_com_modeless(vbobj o, int on)
{
    UDocState *u = udoc_state(vb_oid(o));
    if (!u) return;
    if (u->modal && on) u->frozen = true;
    u->modal = !on;
}
/* Show (1): the view shown, Show, EnterFocus; Hide (0): ExitFocus / LostFocus, Hide; (-1) hidden as the container
   closes the object (IOleObject::Close) */
extern "C" void vbf_udoc_com_show(vbobj o, int on)
{
    o = vb_oid(o);
    UDocState *u = udoc_state(o);
    if (!u || !u->view) return;
    vb_i32 m = vb_mark();
    if (on > 0) {
        if (!u->view->isVisible()) {
            udoc_layout(o, true);               /* (the Resize held back until now) */
            u->view->show();
            u->shown = true;
            fire_form(o, "show");
            udoc_activate(o);
        }
    } else if (u->shown || u->view->isVisible()) {   /* (the container may have hidden its window first) */
        u->shown = false;
        udoc_deactivate(o, on < 0);
        fire_form(o, "hide");
        u->view->hide();
    }
    vb_release(m);
}
extern "C" vb_i32 vbf_udoc_com_ask(vbobj o) { return udoc_ask_save(vb_oid(o)); }

/* Phase 56b: the document's menus in its container's menu bar (Internet Explorer: IOleInPlaceFrame::InsertMenus /
 * SetMenu, udocsrv.c builds the menus of Windows). VB6 in IE 11 (VB-TESTS/DEV-56/b p3, shots p56b-n*): IE's File,
 * then the menus of NegotiatePosition 1 Left and 2 Middle, IE's Go to and Favorites, the menus of 3 Right, then IE's
 * Help (the OLE groups Edit, Object, Help); 0 None: not there; a document without such menus leaves IE's bar as it
 * is. A top-level menu's Click when it drops (WM_INITMENUPOPUP), an item's Click when it is chosen (WM_COMMAND).
 * Each menu item has a number (its QAction's "udocmenu"), the same while the document lives. */
static int udoc_menu_id(QAction *a)
{
    static int next = 0x5600;
    QVariant v = a->property("udocmenu");
    if (v.isValid()) return v.toInt();
    int id = next++;
    if (next > 0x7FF0) next = 0x5600;
    a->setProperty("udocmenu", id);
    return id;
}
static QAction *udoc_menu_act(vbobj o, int id)
{
    FormState *st = fstate(o);
    for (vbobj co : st->ctls) {
        Ctl *c = C(co);
        if (c && c->kind == K_MENU && c->act && c->act->property("udocmenu").toInt() == id) return c->act;
    }
    return nullptr;
}
static void udoc_menu_walk(QMenu *m, int level, void *ctx, vbf_menu_add_fn add)
{
    for (QAction *a : m->actions()) {
        if (!a->isVisible()) continue;
        if (a->isSeparator()) { add(ctx, level, 3, "", 0, 1, 0, 0); continue; }
        QString t = a->text();
        if (!a->shortcut().isEmpty()) t += "\t" + a->shortcut().toString(QKeySequence::NativeText);
        QByteArray u = t.toUtf8();
        if (a->menu()) {
            add(ctx, level, 1, u.constData(), udoc_menu_id(a), a->isEnabled(), 0, 0);
            udoc_menu_walk(a->menu(), level + 1, ctx, add);
            add(ctx, level, 2, "", 0, 1, 0, 0);
        } else add(ctx, level, 0, u.constData(), udoc_menu_id(a), a->isEnabled(), a->isChecked(), 0);
    }
}
/* top 0: the top-level menus that go into the container, with their group (1 Left, 2 Middle, 3 Right); top = the
   number of a menu: its items only. The number of top-level menus given (top 0). */
extern "C" int vbf_udoc_com_menus(vbobj o, int top, void *ctx, vbf_menu_add_fn add)
{
    o = vb_oid(o);
    FormState *st = o ? fstate(o) : nullptr;
    if (!st) return 0;
    if (top) {
        QAction *a = udoc_menu_act(o, top);
        if (a && a->menu()) udoc_menu_walk(a->menu(), 1, ctx, add);
        return 0;
    }
    int n = 0;
    for (int g = 1; g <= 3; g++)
        for (vbobj co : st->ctls) {
            Ctl *c = C(co);
            if (!c || c->kind != K_MENU || !c->def || c->def->parent >= 0 || !c->act || !c->visible) continue;
            if ((int)propn(c->def->props, "NegotiatePosition", 0) != g) continue;
            QByteArray u = c->act->text().toUtf8();
            if (c->menu) {
                add(ctx, 0, 1, u.constData(), udoc_menu_id(c->act), c->enabled, 0, g);
                udoc_menu_walk(c->menu, 1, ctx, add);
                add(ctx, 0, 2, "", 0, 1, 0, g);
            } else add(ctx, 0, 0, u.constData(), udoc_menu_id(c->act), c->enabled, c->checked, g);
            n++;
        }
    return n;
}
/* a menu of it drops: its Click (VB6: the Click of a menu with items when it opens) */
extern "C" void vbf_udoc_com_menu_popup(vbobj o, int id)
{
    o = vb_oid(o);
    QAction *a = o ? udoc_menu_act(o, id) : nullptr;
    QVariant v = a ? a->property("vbmenu") : QVariant();
    if (!v.isValid()) return;
    vb_i32 m = vb_mark();
    fire_ctl(C((vbobj)(quintptr)v.toULongLong()), "click");
    vb_release(m);
    if (vb_errpend) vb_unhandled();
}
/* an item chosen: its Click */
extern "C" void vbf_udoc_com_menu_cmd(vbobj o, int id)
{
    o = vb_oid(o);
    QAction *a = o ? udoc_menu_act(o, id) : nullptr;
    if (!a || !a->isEnabled()) return;
    vb_i32 m = vb_mark();
    a->trigger();
    vb_release(m);
    if (vb_errpend) vb_unhandled();
}
/* its container lets it go */
extern "C" void vbf_udoc_com_detach(vbobj o)
{
    o = vb_oid(o);
    UDocState *u = udoc_state(o);
    if (!u) return;
    async_cancel_all(o);
    FormState *st = fstate(o);
    if (st->w) { st->w->hide(); st->w->setParent(nullptr); }
    if (u->view) { u->view->cur = nullptr; u->view->hide(); u->view->deleteLater(); u->view = nullptr; }
    u->site = nullptr; u->cb = nullptr;
    udoc_states.erase(o);
    delete u;
}

/* ---------------------------------------------------------------- the program of an ActiveX Document project */
/* the .vbd of a document as Make writes it (no CONTENTS) */
extern "C" int vbf_udoc_write_vbd(const char *path, const char *clsid)
{
    unsigned char c[16];
    if (!ps_guid_bytes(clsid, c)) return 0;
    QFile f(QString::fromUtf8(path));
    if (!f.open(QIODevice::WriteOnly)) return 0;
    f.write(vbd_bytes(c, nullptr));
    return 1;
}

#ifdef _WIN32
extern "C" int vbos_command_line(char *out, int cap);  /* (os.c: Command$ of Windows) */
#endif
/* the host's window with the document of the command line (a .vbd or a page), else the first document of the
   project next to the program (its .vbd made when it is not there) */
extern "C" void vbf_udoc_main(int argc, char **argv)
{
    ensure_app();
    if (udoc_classes().empty()) return;
    QString target;
    QStringList args;                       /* argc < 1: the command line of the process (an ActiveX EXE started alone) */
    if (argc > 0) for (int i = 0; i < argc; i++) args << QString::fromLocal8Bit(argv[i] ? argv[i] : "");
#ifdef _WIN32
    else {                                  /* (the QApplication of the runtime has an argv of its own): Command$ */
        static char line[32768];
        args << QString();
        if (vbos_command_line(line, (int)sizeof line)) {
            QString cur, all = QString::fromUtf8(line);
            bool q = false, any = false;
            for (QChar ch : all) {
                if (ch == '"') { q = !q; any = true; }
                else if (!q && (ch == ' ' || ch == '\t')) { if (any || !cur.isEmpty()) args << cur; cur.clear(); any = false; }
                else cur += ch;
            }
            if (any || !cur.isEmpty()) args << cur;
        }
    }
#else
    else args = QCoreApplication::arguments();
#endif
    for (int i = 1; i < args.size(); i++) {
        const QString &a = args[i];
        if (a.isEmpty() || a.startsWith('-') || (a.startsWith('/') && a.indexOf('/', 1) < 0 && a.size() < 16 &&
                                                 !QFileInfo::exists(a))) continue;   /* -Embedding, /regserver ... */
        target = a;
        break;
    }
    if (target.isEmpty()) {                 /* the IDE's Run: Project Properties > Debugging > Start component */
        const char *st = getenv("VBRT_UDOC_START");
        if (st && *st) {
            QString s = QString::fromUtf8(st);
            bool cls = false;
            for (const UDocCls &c : udoc_classes())
                if (QString::fromStdString(c.name).compare(s, Qt::CaseInsensitive) == 0) {
                    target = QCoreApplication::applicationDirPath() + "/" + QString::fromStdString(c.name) + ".vbd";
                    cls = true;
                }
            if (!cls) target = s;
        }
    }
    if (argc < 0 && target.isEmpty()) return;   /* an ActiveX Document EXE started alone without a document: ends */
    QUrl url;
    for (const UDocCls &c : udoc_classes()) {   /* the .vbd Make writes, when they are not next to the program */
        QString p = QCoreApplication::applicationDirPath() + "/" + QString::fromStdString(c.name) + ".vbd";
        if (!QFileInfo::exists(p)) {
            QFile f(p);
            if (f.open(QIODevice::WriteOnly)) f.write(vbd_bytes(c.clsid, nullptr));
        }
    }
    if (target.isEmpty())
        url = QUrl::fromLocalFile(QCoreApplication::applicationDirPath() + "/" + QString::fromStdString(udoc_classes()[0].name) + ".vbd");
    else if (target.contains("://")) url = QUrl(target);
    else url = QUrl::fromLocalFile(QFileInfo(target).absoluteFilePath());
    DocHost *h = new DocHost;
    h->resize(800, 600);
    h->show();
    if (h->layout()) h->layout()->activate();   /* the view has its size before the first Resize */
    udoc_go(h, url, 0);
    if (vb_errpend) return;
    if (const char *shot = getenv("VBRT_SCREENSHOT")) {
        const char *d = getenv("VBRT_SCREENSHOT_DELAY");
        QString path = QString::fromUtf8(shot);
        QTimer::singleShot(d ? atoi(d) : 1500, app, [h, path]() { h->grab().save(path); fflush(stdout); std::_Exit(0); });
    }
    vb_doevents_hook = doevents_hook;
    running = true;
    if (!h->closing) app->exec();
    running = false;
}
