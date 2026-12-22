/* realdc.inc - the hDC of a form, a PictureBox or a user control on Windows as a real device context (Phase 20.17;
 * part of vbforms.cpp, after report.inc's windows.h): a memory DC of Windows with a DIB section of the size of the
 * picture, which the DLLs of Windows draw into (ID2D1DCRenderTarget.BindDC Me.hDC of The trick's SaveImage,
 * GdipCreateFromHDC ...). The runtime's own GDI (winapi_gui.inc) takes the same number for the picture. The DIB and
 * the picture are kept the same as the DIB sections of Linux are (winapi_ext.inc): the DIB into the picture when it
 * changed (before the runtime draws or paints, and a look every 100 ms that repaints), what the runtime drew into the
 * DIB (gfx_update). On Linux an hDC stays the runtime's number.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifdef _WIN32
/* a window of Windows none of whose widgets is the program's (a control of a class of Windows made with CreateWindowEx
   in a form): dll.c calls the real procedure of user32 for it (vb_hwnd_foreign) */
extern "C" int (*vb_hwnd_foreign)(vb_i32 h);
extern "C" vb_i64 (*vb_native_target_hook)(vb_i64 h);
extern "C" int (*vb_postq_take)(vb_i32 argc, vb_dllarg *a, int get);   /* (Phase 59b: winapi_wnd.inc postq_take) */
extern "C" int (*vb_postq_dispatch)(vb_i32 argc, vb_dllarg *a, vb_i64 *r);
/* FindWindowEx(0 / HWND_MESSAGE) on Windows: the windows CreateWindowEx of user32 made (winapi_gui.inc) */
static vb_i32 win_find_window(vb_i32 parent, vb_i32 after, const QString &cls, const QString &title, vb_i32 *err)
{
    std::wstring wc = cls.toStdWString(), wt = title.toStdWString();
    SetLastError(0);
    HWND r = FindWindowExW((HWND)(intptr_t)parent, (HWND)(intptr_t)after, cls.isEmpty() ? nullptr : wc.c_str(),
                           title.isEmpty() ? nullptr : wt.c_str());
    if (!r) *err = (vb_i32)GetLastError();
    return (vb_i32)(intptr_t)r;
}
/* the windows of other programs (otherwnd.inc, Phase 38): user32's own */
static vb_i32 win_find_top(const QString &cls, const QString &title)
{
    std::wstring wc = cls.toStdWString(), wt = title.toStdWString();
    return (vb_i32)(intptr_t)FindWindowW(cls.isEmpty() ? nullptr : wc.c_str(), title.isEmpty() ? nullptr : wt.c_str());
}
static bool win_mine(HWND h) { DWORD p = 0; GetWindowThreadProcessId(h, &p); return p == GetCurrentProcessId(); }
static BOOL CALLBACK win_tops_cb(HWND h, LPARAM lp)
{
    if (!win_mine(h)) ((std::vector<vb_i32> *)lp)->push_back((vb_i32)(intptr_t)h);   /* (the program's: its forms) */
    return TRUE;
}
static void win_tops(std::vector<vb_i32> &hs) { EnumWindows(win_tops_cb, (LPARAM)&hs); }
static vb_i32 win_foreground(void) { HWND h = GetForegroundWindow(); return h && !win_mine(h) ? (vb_i32)(intptr_t)h : 0; }
static vb_i32 win_at(int x, int y) { POINT p = { x, y }; HWND h = WindowFromPoint(p); return h && !win_mine(h) ? (vb_i32)(intptr_t)h : 0; }
static vb_i32 win_getwindow(vb_i32 h, int cmd) { return (vb_i32)(intptr_t)GetWindow(h ? (HWND)(intptr_t)h : GetDesktopWindow(), (UINT)cmd); }
static QString win_title(vb_i32 h)
{
    wchar_t b[1024];
    int n = GetWindowTextW((HWND)(intptr_t)h, b, 1024);
    return QString::fromWCharArray(b, n > 0 ? n : 0);
}
static vb_i32 win_pid(vb_i32 h) { DWORD p = 0; GetWindowThreadProcessId((HWND)(intptr_t)h, &p); return (vb_i32)p; }
static void win_activate(vb_i32 h) { SetForegroundWindow((HWND)(intptr_t)h); }
/* CreateWindowEx of a message-only window on Windows: user32's own (winapi_wnd.inc) */
static vb_i32 win_create_window(const QString &cls, vb_i32 atom, const QString &title, vb_i32 ex, vb_i32 style, int x, int y,
                                int cx, int cy, vb_i32 parent, vb_i32 menu, vb_i32 inst, void *param, vb_i32 *err)
{
    std::wstring wc = cls.toStdWString(), wt = title.toStdWString();
    SetLastError(0);
    HWND r = CreateWindowExW((DWORD)ex, atom ? (LPCWSTR)(intptr_t)atom : wc.c_str(), wt.c_str(), (DWORD)style, x, y, cx, cy,
                             (HWND)(intptr_t)parent, (HMENU)(intptr_t)menu, (HINSTANCE)(intptr_t)inst, param);
    if (!r) *err = (vb_i32)GetLastError();
    return (vb_i32)(intptr_t)r;
}
static int hwnd_foreign(vb_i32 h) { return h && !widget_of_hwnd(h) && IsWindow((HWND)(intptr_t)h) ? 1 : 0; }
/* the native window of a form / PictureBox (hwnd_of): a procedure of ours before Qt's (Phase 20.17, w_sysctl):
   - WM_NOTIFYFORMAT NF_QUERY: NFR_ANSI - the windows of Qt are Unicode ones, the forms of VB6 ANSI, so a control of
     comctl32 sends the A notifications (TVN_SELCHANGEDA ...) as to a form of VB6;
   - what a control of Windows tells the window (WM_COMMAND, WM_NOTIFY, WM_H/VSCROLL, WM_DRAWITEM, WM_MEASUREITEM,
     WM_CTLCOLOR*) goes to the program's chain / GWL_WNDPROC of the form (the runtime's, as the messages it makes of
     Qt's events), and on to Qt when the chain passes it on */
static std::map<HWND, WNDPROC> rdc_qtproc;
static std::set<HWND> rdc_native;               /* the forms a DLL draws into (rdc_mark_native) */
static void rdc_native_paint(HWND hw);
static LRESULT CALLBACK rdc_wndproc(HWND hw, UINT k, WPARAM wp, LPARAM lp)
{
    auto it = rdc_qtproc.find(hw);
    WNDPROC qt = it == rdc_qtproc.end() ? DefWindowProcW : it->second;
    if (k == WM_NOTIFYFORMAT && lp == NF_QUERY) return NFR_ANSI;
    vb_i32 h = (vb_i32)(intptr_t)hw;
    bool ctl = false;
    if (k == WM_COMMAND || k == WM_HSCROLL || k == WM_VSCROLL || (k >= 0x132 && k <= 0x138))
        ctl = lp && hwnd_foreign((vb_i32)lp);
    else if (k == WM_NOTIFY && lp)
        ctl = hwnd_foreign((vb_i32)(intptr_t)((NMHDR *)lp)->hwndFrom);
    else if (k == WM_DRAWITEM || k == WM_MEASUREITEM)
        ctl = wp != 0;
    if (ctl && widget_of_hwnd(h) && sub_hooked(h)) {
        bool passed = false;
        vb_i64 r = sub_dispatch(h, k, (vb_i64)wp, (vb_i64)lp, 0, nullptr, &passed);
        if (!passed) return (LRESULT)r;
    }
    if (k == WM_NCDESTROY) { rdc_qtproc.erase(hw); SetWindowLongPtrW(hw, GWLP_WNDPROC, (LONG_PTR)qt); }
    if (k == WM_PAINT && rdc_native.count(hw)) {   /* a form a DLL draws into: Qt's flush first, then the Paint event */
        LRESULT r = CallWindowProcW(qt, hw, k, wp, lp);
        rdc_native_paint(hw);
        return r;
    }
    return CallWindowProcW(qt, hw, k, wp, lp);
}
/* dll.c: a method of COM got the window of a form (CreateHwndRenderTarget's D2D1_HWND_RENDER_TARGET_PROPERTIES,
   Direct3D's focus window): Direct2D / Direct3D present into it, and Qt's painting of the client area (the Canvas,
   flushed from Qt's backing store after the program's Paint) covered what they drew - The trick's Direct2D demos
   showed only part of it, or nothing. From then on Qt paints nothing there, and the Paint event comes after Qt's
   WM_PAINT (VB6: the form's own WM_PAINT) */
/* a PictureBox with a border whose window a method of COM got (CreateSwapChainForHwnd(dev, Picture1.hWnd, ...) of
   Direct3D 11): VB6's window of it has the border outside its client area, Qt's widget draws it inside - so the DLL
   gets a native child window over the area inside the border (DXGI takes the size of its buffers from the window:
   156 x 96 for a PictureBox of 160 x 100, as VB6 - VB-TESTS/DEV-58 d11_t02p, Phase 58b), which Qt does not paint
   and the mouse goes through (to the PictureBox), as Linux's D3dSurf (d3d11.inc) */
class RdcInner : public QWidget {
public:
    explicit RdcInner(QWidget *parent) : QWidget(parent)
    {
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow); setAttribute(Qt::WA_PaintOnScreen);
        setAttribute(Qt::WA_NoSystemBackground); setAttribute(Qt::WA_OpaquePaintEvent);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        setObjectName("rdcinner");
    }
    QPaintEngine *paintEngine() const override { return nullptr; }
protected:
    void paintEvent(QPaintEvent *) override {}
};
class RdcInnerFilter : public QObject {
public:
    QPointer<RdcInner> in;
    using QObject::QObject;
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (in && e->type() == QEvent::Resize) if (auto *f = qobject_cast<QFrame *>(o)) in->setGeometry(f->contentsRect());
        return false;
    }
};
static std::map<QWidget *, QPointer<RdcInner>> rdc_inners;
static vb_i64 rdc_inner_of(QWidget *w)
{
    auto *f = dynamic_cast<Canvas *>(w);
    if (!f || dynamic_cast<FormWidget *>(w) || f->contentsRect() == f->rect()) return 0;
    auto it = rdc_inners.find(w);
    if (it != rdc_inners.end() && it->second) return (vb_i64)(intptr_t)it->second->winId();
    auto *in = new RdcInner(f);
    in->setGeometry(f->contentsRect());
    in->show();
    in->winId();
    if (QWindow *qw = in->windowHandle()) qw->setFlag(Qt::WindowTransparentForInput, true);
    auto *flt = new RdcInnerFilter(in);
    flt->in = in;
    f->installEventFilter(flt);
    rdc_inners[w] = in;
    if (getenv("VBRT_TRACE")) { fprintf(stderr, "native target: the window inside the border %p\n", (void *)in->winId()); fflush(stderr); }
    return (vb_i64)(intptr_t)in->winId();
}
static vb_i64 rdc_mark_native(vb_i64 v)
{
    HWND hw = (HWND)(intptr_t)v;
    if (getenv("VBRT_TRACE") && v > 0x10000 && v < 0x10000000) { fprintf(stderr, "native target arg %lld\n", (long long)v); fflush(stderr); }
    if (!v || rdc_native.count(hw)) return 0;
    QWidget *w = widget_of_hwnd((vb_i32)v);
    if (vb_i64 in = w ? rdc_inner_of(w) : 0) return in;
    auto *fw = dynamic_cast<FormWidget *>(w);
    if (getenv("VBRT_TRACE") && w) { fprintf(stderr, "native target? %p hooked %d form %d\n", (void *)hw, (int)rdc_qtproc.count(hw), fw != nullptr); fflush(stderr); }
    if (!fw || !rdc_qtproc.count(hw)) return 0;
    FormState *st = fstate(fw->form);
    if (!st || !st->canvas || st->mdi) return 0;
    rdc_native.insert(hw);
    if (getenv("VBRT_TRACE")) { fprintf(stderr, "native paint: the form's window %p\n", (void *)hw); fflush(stderr); }
    st->canvas->native_paint = true;
    st->canvas->setUpdatesEnabled(false);
    InvalidateRect(hw, nullptr, FALSE);         /* (a Paint now, over what Qt painted) */
    return 0;
}
static void rdc_native_paint(HWND hw)
{
    auto *fw = dynamic_cast<FormWidget *>(widget_of_hwnd((vb_i32)(intptr_t)hw));
    if (!fw) return;
    FormState *st = fstate(fw->form);
    if (!st || !st->canvas || !st->canvas->on_paint || st->g.autoredraw) return;
    static bool in = false;
    if (in) return;
    in = true; st->canvas->on_paint(); in = false;
}
static void rdc_hook_native(vb_i32 h)
{
    HWND hw = (HWND)(intptr_t)h;
    if (!h || rdc_qtproc.count(hw)) return;
    WNDPROC old = (WNDPROC)SetWindowLongPtrW(hw, GWLP_WNDPROC, (LONG_PTR)rdc_wndproc);
    if (old) rdc_qtproc[hw] = old;
}
struct RealDC {
    HDC dc = nullptr; HBITMAP bm = nullptr, old = nullptr;
    unsigned char *bits = nullptr;
    int w = 0, h = 0;
    std::vector<unsigned char> last;            /* the bits as the picture has them */
    QImage shadow;                              /* the picture as the bits have it */
    /* a big picture (more than RDC_LEAN bytes: no room for two more copies in a 32-bit program): a hash of each row
       of the bits and of the picture instead of the copies - what changed is copied a whole row at a time */
    bool lean = false;
    std::vector<uint64_t> lasth, shadowh;
};
static const size_t RDC_LEAN = (size_t)64 << 20;
static uint64_t rdc_hrow(const unsigned char *p, int w)    /* a row of w pixels */
{
    uint64_t h = 0x9E3779B97F4A7C15ull ^ (uint64_t)w;
    const vb_u32 *q = (const vb_u32 *)p;
    for (int i = 0; i < w; i++) { h ^= q[i] + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2); h *= 0xFF51AFD7ED558CCDull; }
    return h;
}
static void rdc_hashes(Gfx *g, RealDC &r)       /* (lean) both rows as they are now */
{
    r.lasth.resize(r.h); r.shadowh.resize(r.h);
    for (int y = 0; y < r.h; y++) {
        r.lasth[y] = rdc_hrow(r.bits + (size_t)y * r.w * 4, r.w);
        r.shadowh[y] = rdc_hrow(g->img.constScanLine(y), r.w);
    }
}
static std::map<Gfx *, RealDC> realdcs;
/* a transparent user control (Gfx::transparent): its Paint is drawn on black and on white, and the two give the alpha
   of each pixel (GDI leaves the alpha bytes of a DIB alone; AlphaBlend and GDI+ blend with what is there) */
static vb_u32 rdc_pix(const Gfx *, QRgb c) { return (vb_u32)(c & 0xFFFFFF); }
static std::map<vb_i32, Gfx *> realdc_of;
static QTimer *rdc_timer;
static bool rdc_alloc(Gfx *g, RealDC &r)
{
    int w = std::max(1, g->img.width()), h = std::max(1, g->img.height());
    BITMAPINFO bi; memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = nullptr;
    HBITMAP bm = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if ((!bm || !bits) && !g->img.isNull()) {
        /* no room for the bits beside the picture (a 32-bit program): the picture keeps what can be on the screen at once
           - at most the size of the whole desktop (gfx_resize) - and the bits are of that size */
        if (bm) { DeleteObject(bm); bm = nullptr; }
        QRect vs;
        for (QScreen *s : QGuiApplication::screens()) vs |= s->geometry();
        int cw = std::min(w, std::max(1, vs.width())), ch = std::min(h, std::max(1, vs.height()));
        if (cw < w || ch < h) {
            QImage small = g->img.copy(0, 0, cw, ch);
            if (!small.isNull()) {
                g->img = small;
                g->capped = true;
                w = cw; h = ch;
                bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
                bits = nullptr;
                bm = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
            }
        }
    }
    if (!bm || !bits) { if (bm) DeleteObject(bm); return false; }
    /* the copies it keeps (the bits as the picture has them, the picture as the bits have it); a big picture (FtaGuy's
       ModernWindowChrome sized in twips on a form in pixels: 10200 x 11235 pixels, 458 MB) keeps a hash of each row
       instead (lean), so that it needs only the picture and the bits, as VB6 needs only its bitmap */
    std::vector<unsigned char> last;
    QImage shadow;
    const bool lean = (size_t)w * h * 4 > RDC_LEAN;
    if (!lean) {
        try { last.assign((unsigned char *)bits, (unsigned char *)bits + (size_t)w * h * 4); } catch (...) { last.clear(); }
        if (last.size() == (size_t)w * h * 4) shadow = g->img.copy();
        if (last.size() != (size_t)w * h * 4 || (!g->img.isNull() && shadow.size() != g->img.size())) {
            DeleteObject(bm);
            return false;
        }
    }
    if (!r.dc) r.dc = CreateCompatibleDC(nullptr);
    HGDIOBJ prev = SelectObject(r.dc, bm);
    if (r.bm) DeleteObject(r.bm); else r.old = (HBITMAP)prev;
    r.bm = bm; r.bits = (unsigned char *)bits; r.w = w; r.h = h;
    for (int y = 0; y < h && y < g->img.height(); y++) {  /* the picture as it is now */
        const QRgb *sl = (const QRgb *)g->img.constScanLine(y);
        vb_u32 *dl = (vb_u32 *)(r.bits + (size_t)y * w * 4);
        for (int x = 0; x < std::min(w, g->img.width()); x++) dl[x] = g->transparent ? rdc_pix(g, sl[x]) : sl[x];
    }
    r.lean = lean;
    if (lean) {
        std::vector<unsigned char>().swap(r.last); r.shadow = QImage();
        rdc_hashes(g, r);
        return true;
    }
    r.lasth.clear(); r.shadowh.clear();
    r.last.swap(last);
    r.last.assign(r.bits, r.bits + (size_t)w * h * 4);
    r.shadow = shadow;
    return true;
}
/* the DIB and its copies are of the picture's size (a picture whose DIB could not be made bigger keeps the old one:
   nothing is copied between them until it can) */
static bool rdc_ok(Gfx *g, const RealDC &r)
{
    if (!r.bits || r.w != g->img.width() || r.h != g->img.height()) return false;
    if (r.lean) return r.lasth.size() == (size_t)r.h && r.shadowh.size() == (size_t)r.h;
    return r.shadow.width() == r.w && r.shadow.height() == r.h && r.last.size() == (size_t)r.w * r.h * 4;
}
static bool rdc_changed(const RealDC &r)        /* did a DLL draw into the bits since they were last read? */
{
    if (!r.bits) return false;
    if (r.lean) {
        if (r.lasth.size() != (size_t)r.h) return false;
        for (int y = 0; y < r.h; y++) if (rdc_hrow(r.bits + (size_t)y * r.w * 4, r.w) != r.lasth[y]) return true;
        return false;
    }
    size_t n = (size_t)r.w * r.h * 4;
    return r.last.size() == n && memcmp(r.last.data(), r.bits, n);
}
static void rdc_in(Gfx *g)                      /* what a DLL drew into the DIB: into the picture */
{
    if (realdcs.empty()) return;
    auto it = realdcs.find(g);
    if (it == realdcs.end()) return;
    RealDC &r = it->second;
    if (r.w != g->img.width() || r.h != g->img.height()) { rdc_alloc(g, r); return; }   /* (resized: a new DIB) */
    if (g->transparent || !rdc_ok(g, r)) return;   /* (its Paint: rdc_paint2) */
    if (r.lean) {
        for (int y = 0; y < r.h; y++) {
            const unsigned char *b = r.bits + (size_t)y * r.w * 4;
            uint64_t hv = rdc_hrow(b, r.w);
            if (hv == r.lasth[y]) continue;
            QRgb *dl = (QRgb *)g->img.scanLine(y);
            const vb_u32 *sl = (const vb_u32 *)b;
            for (int x = 0; x < r.w; x++) dl[x] = 0xFF000000u | (sl[x] & 0xFFFFFF);
            r.lasth[y] = hv; r.shadowh[y] = rdc_hrow((const unsigned char *)dl, r.w);
        }
        return;
    }
    size_t n = (size_t)r.w * r.h * 4;
    if (r.last.size() == n && !memcmp(r.last.data(), r.bits, n)) return;
    for (int y = 0; y < r.h; y++) {
        QRgb *dl = (QRgb *)g->img.scanLine(y);
        const vb_u32 *sl = (const vb_u32 *)(r.bits + (size_t)y * r.w * 4);
        for (int x = 0; x < r.w; x++) dl[x] = 0xFF000000u | (sl[x] & 0xFFFFFF);
    }
    r.last.assign(r.bits, r.bits + n);
    r.shadow = g->img.copy();
}
static void rdc_out(Gfx *g)                     /* what the runtime drew: into the DIB */
{
    if (realdcs.empty()) return;
    auto it = realdcs.find(g);
    if (it == realdcs.end()) return;
    RealDC &r = it->second;
    if (r.w != g->img.width() || r.h != g->img.height()) { rdc_alloc(g, r); return; }
    if (!rdc_ok(g, r)) return;
    if (r.lean) {
        for (int y = 0; y < r.h; y++) {
            const QRgb *now = (const QRgb *)g->img.constScanLine(y);
            uint64_t hv = rdc_hrow((const unsigned char *)now, r.w);
            if (hv == r.shadowh[y]) continue;
            vb_u32 *dl = (vb_u32 *)(r.bits + (size_t)y * r.w * 4);
            for (int x = 0; x < r.w; x++) dl[x] = rdc_pix(g, now[x]);
            r.shadowh[y] = hv; r.lasth[y] = rdc_hrow((const unsigned char *)dl, r.w);
        }
        return;
    }
    bool any = false;
    for (int y = 0; y < r.h; y++) {
        const QRgb *now = (const QRgb *)g->img.constScanLine(y), *was = (const QRgb *)r.shadow.constScanLine(y);
        vb_u32 *dl = (vb_u32 *)(r.bits + (size_t)y * r.w * 4);
        for (int x = 0; x < r.w; x++) if (now[x] != was[x]) { dl[x] = rdc_pix(g, now[x]); any = true; }
    }
    if (!any) return;
    r.shadow = g->img.copy();
    r.last.assign(r.bits, r.bits + (size_t)r.w * r.h * 4);
}
static bool rdc_fill(Gfx *g, vb_u32 c)         /* the DIB of a transparent user control as one color */
{
    auto it = realdcs.find(g);
    if (it == realdcs.end()) return false;
    RealDC &r = it->second;
    if (r.w != g->img.width() || r.h != g->img.height()) rdc_alloc(g, r);
    if (!rdc_ok(g, r)) return false;
    vb_u32 *b = (vb_u32 *)r.bits;
    for (size_t i = 0, n = (size_t)r.w * r.h; i < n; i++) b[i] = c;
    if (r.lean) { rdc_hashes(g, r); return true; }
    r.last.assign(r.bits, r.bits + (size_t)r.w * r.h * 4);
    r.shadow = g->img.copy();
    return true;
}
static void rdc_clear(Gfx *g) { rdc_fill(g, 0); }
/* the Paint of a transparent user control whose hDC is a real one: on black, then on white; a pixel that is the same
   on both is opaque, one that is white on white and black on black is not drawn, and between them the alpha */
static void rdc_paint2(Gfx *g, const std::function<void()> &paint, const std::function<void()> &reset)
{
    auto it = realdcs.find(g);
    if (it == realdcs.end()) return;
    RealDC &r = it->second;
    if (!rdc_ok(g, r)) return;
    std::vector<vb_u32> blk;                    /* (the Paint just made on black) */
    try { blk.assign((vb_u32 *)r.bits, (vb_u32 *)r.bits + (size_t)r.w * r.h); } catch (...) { return; }
    reset();
    rdc_fill(g, 0x00FFFFFFu);
    paint();
    it = realdcs.find(g);
    if (it == realdcs.end()) return;
    RealDC &q = it->second;
    if ((size_t)q.w * q.h != blk.size() || q.w != g->img.width() || q.h != g->img.height()) return;
    const vb_u32 *wht = (const vb_u32 *)q.bits;
    for (int y = 0; y < q.h; y++) {
        QRgb *dl = (QRgb *)g->img.scanLine(y);
        for (int x = 0; x < q.w; x++) {
            size_t i = (size_t)y * q.w + x;
            vb_u32 b = blk[i], w = wht[i];
            int a = 0;
            for (int s = 0; s < 24; s += 8) a = std::max(a, 255 - (int)(((w >> s) & 255) - ((b >> s) & 255)));
            a = std::min(255, std::max(0, a));
            int rr = std::min(a, (int)((b >> 16) & 255)), gg = std::min(a, (int)((b >> 8) & 255)), bb = std::min(a, (int)(b & 255));
            dl[x] = qRgba(rr, gg, bb, a);       /* (premultiplied: the color on black) */
        }
    }
    if (q.lean) { rdc_hashes(g, q); return; }
    q.last.assign(q.bits, q.bits + (size_t)q.w * q.h * 4);
    q.shadow = g->img.copy();
}
static bool rdc_has(Gfx *g) { return realdcs.count(g) != 0; }
static vb_i32 rdc_hdc(Gfx *g)                   /* the hDC of a picture: a real DC, made the first time */
{
    if (!g || g->img.isNull()) return 0;
    auto it = realdcs.find(g);
    if (it == realdcs.end()) {
        RealDC r;
        if (!rdc_alloc(g, r)) return 0;
        it = realdcs.emplace(g, std::move(r)).first;
        realdc_of[(vb_i32)(intptr_t)it->second.dc] = g;
        if (!rdc_timer) {
            rdc_timer = new QTimer(app);
            QObject::connect(rdc_timer, &QTimer::timeout, []() {
                for (auto &e : realdcs) {
                    if (rdc_changed(e.second)) { rdc_in(e.first); if (e.first->w) e.first->w->update(); }
                }
            });
            rdc_timer->start(100);
        }
    } else rdc_in(g);
    return (vb_i32)(intptr_t)it->second.dc;
}
static Gfx *rdc_gfx(vb_i32 h)
{
    if (realdc_of.empty()) return nullptr;
    auto it = realdc_of.find(h);
    if (it == realdc_of.end()) return nullptr;
    rdc_in(it->second);
    return it->second;
}
static void rdc_forget(Gfx *g)                  /* (a form / control that goes away) */
{
    auto it = realdcs.find(g);
    if (it == realdcs.end()) return;
    realdc_of.erase((vb_i32)(intptr_t)it->second.dc);
    SelectObject(it->second.dc, it->second.old);
    DeleteObject(it->second.bm);
    DeleteDC(it->second.dc);
    realdcs.erase(it);
}

/* ---------------------------------------------------------------- the GDI of Windows and the runtime's together
   (vbAccelerator's ImageList compiled from its source, MR on Discord 15/12/2026). On Windows the runtime draws with its
   own GDI objects (winapi_gui.inc: CreateCompatibleBitmap, SetDIBits ...), while user32's icons and comctl32's image
   lists are Windows' own: GetIconInfo gives bitmaps of Windows, CreateIconIndirect and ImageList_Add want them.
   - a procedure of the runtime's gdi32 whose handles are all Windows' own (a bitmap of GetIconInfo, a DC of
     CreateDC "DISPLAY" of Windows): Windows' own procedure (win_gdi_fwd);
   - CreateIconIndirect, ImageList_Add, ImageList_AddMasked, ImageList_Replace with bitmaps of the runtime: a bitmap of
     Windows made of each for the call (win_bmp_call). */
static bool win_rt_handle(vb_i32 h)
{
    return h && (gdi.count(h) || dcs.count(h) || realdc_of.count(h) || h == DESKTOP || pic_handles.count(h));
}
static bool win_gdi_real(vb_i32 h)
{
    return h && !win_rt_handle(h) && GetObjectType((HGDIOBJ)(intptr_t)(vb_u32)h) != 0;
}
/* the arguments of a Declare as the values a procedure of Windows takes (0: one it cannot take) */
static bool win_args(vb_i32 argc, vb_dllarg *a, intptr_t *v)
{
    static HDC screen;
    for (int i = 0; i < argc && i < 16; i++) {
        switch (a[i].kind) {
        case VBD_INT: v[i] = (intptr_t)a[i].i;
            if ((vb_i32)a[i].i == DESKTOP) { if (!screen) screen = GetDC(nullptr); v[i] = (intptr_t)screen; }
            break;
        case VBD_PTR: case VBD_UDT: v[i] = (intptr_t)a[i].p; break;
        case VBD_STR: v[i] = (intptr_t)vb_dllarg_str(&a[i]); break;   /* ByVal String: its ANSI text (DrawTextA of the custom
                                                                          draw of vbAccelerator's ColumnTreeView) */
        default: return false;
        }
    }
    return true;
}
static vb_i64 win_call(FARPROC f, vb_i32 argc, const intptr_t *v)
{
    typedef intptr_t I;
    switch (argc) {
    case 0: return (vb_i64)((I (WINAPI *)())f)();
    case 1: return (vb_i64)((I (WINAPI *)(I))f)(v[0]);
    case 2: return (vb_i64)((I (WINAPI *)(I, I))f)(v[0], v[1]);
    case 3: return (vb_i64)((I (WINAPI *)(I, I, I))f)(v[0], v[1], v[2]);
    case 4: return (vb_i64)((I (WINAPI *)(I, I, I, I))f)(v[0], v[1], v[2], v[3]);
    case 5: return (vb_i64)((I (WINAPI *)(I, I, I, I, I))f)(v[0], v[1], v[2], v[3], v[4]);
    case 6: return (vb_i64)((I (WINAPI *)(I, I, I, I, I, I))f)(v[0], v[1], v[2], v[3], v[4], v[5]);
    case 7: return (vb_i64)((I (WINAPI *)(I, I, I, I, I, I, I))f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6]);
    case 8: return (vb_i64)((I (WINAPI *)(I, I, I, I, I, I, I, I))f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
    case 9: return (vb_i64)((I (WINAPI *)(I, I, I, I, I, I, I, I, I))f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8]);
    case 10: return (vb_i64)((I (WINAPI *)(I, I, I, I, I, I, I, I, I, I))f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9]);
    case 11: return (vb_i64)((I (WINAPI *)(I, I, I, I, I, I, I, I, I, I, I))f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10]);
    case 12: return (vb_i64)((I (WINAPI *)(I, I, I, I, I, I, I, I, I, I, I, I))f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10], v[11]);
    case 13: return (vb_i64)((I (WINAPI *)(I, I, I, I, I, I, I, I, I, I, I, I, I))f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10], v[11], v[12]);
    }
    return 0;
}
static FARPROC win_proc(const char *lib, const char *name)
{
    HMODULE m = GetModuleHandleA(lib);
    if (!m) m = LoadLibraryA(lib);
    return m ? GetProcAddress(m, name) : nullptr;
}
/* a procedure of the runtime's gdi32 / user32 (winapi_gui.inc), or Windows' own when its handles are Windows' */
struct WinFwd { const char *lib, *name; vb_apiext f; };
static WinFwd win_fwd_tab[160];
static int win_fwd_n;
/* (16/12/2026) a pen, brush or font of the runtime used on a DC of Windows (the custom draw of a real tree view:
   vbAccelerator's ColumnTreeView fills its rows with CreateSolidBrush, SGrid 2 draws with its fonts): the same object
   of Windows, made once for those properties */
static bool win_obj_bridgeable(vb_i32 h)
{
    if (!gdi.count(h) || dcs.count(h) || realdc_of.count(h)) return false;
    GdiObj *o = gdi_of(h);
    return o && (o->type == 1 || o->type == 5 || (o->type == 2 && o->style != 3));
}
static HGDIOBJ win_real_obj(vb_i32 h)
{
    static std::map<QString, HGDIOBJ> made;
    GdiObj *o = gdi_of(h);
    if (!o) return nullptr;
    QRgb c = o->color.rgb();
    COLORREF cr = RGB(qRed(c), qGreen(c), qBlue(c));
    QString key = QString("%1/%2/%3/%4/%5").arg(o->type).arg(o->style).arg(o->width).arg((qulonglong)cr)
                  .arg(o->type == 5 ? o->font.toString() : QString());
    auto f = made.find(key);
    if (f != made.end()) return f->second;
    HGDIOBJ r = nullptr;
    if (o->type == 2) {
        if (o->style == 1) r = GetStockObject(NULL_BRUSH);
        else if (o->style == 2) r = CreateHatchBrush(o->width, cr);
        else r = CreateSolidBrush(cr);
    } else if (o->type == 1) {
        r = o->style == 5 ? GetStockObject(NULL_PEN) : CreatePen(o->style, o->width, cr);
    } else if (o->type == 5) {
        LOGFONTW lf; memset(&lf, 0, sizeof lf);
        const QFont &q = o->font;
        lf.lfHeight = q.pixelSize() > 0 ? -q.pixelSize() : -(LONG)std::lround(q.pointSizeF() * 96.0 / 72.0);
        lf.lfWeight = q.weight() >= QFont::Bold ? FW_BOLD : q.weight() > QFont::Normal ? FW_SEMIBOLD : FW_NORMAL;
        lf.lfItalic = q.italic(); lf.lfUnderline = q.underline(); lf.lfStrikeOut = q.strikeOut();
        lf.lfCharSet = DEFAULT_CHARSET;
        QString fam = q.family().left(31);
        for (int i = 0; i < fam.size(); i++) lf.lfFaceName[i] = (WCHAR)fam[i].unicode();
        r = CreateFontIndirectW(&lf);
    }
    if (r) made[key] = r;
    return r;
}
static vb_i64 win_realobj(vb_i32 h) { return win_obj_bridgeable(h) ? (vb_i64)(intptr_t)win_real_obj(h) : 0; }
static struct WinRealObjInit { WinRealObjInit() { vb_realobj_hook = win_realobj; } } win_realobj_init;
template <int N> static vb_i64 win_fwd_slot(vb_i32 argc, vb_dllarg *a)
{
    const WinFwd &e = win_fwd_tab[N];
    bool real = false, mixed = false;
    for (int i = 0; i < argc; i++) {
        if (a[i].kind != VBD_INT || !a[i].i) continue;
        vb_i32 h = (vb_i32)a[i].i;
        if (h != DESKTOP && win_rt_handle(h)) {
            if (win_obj_bridgeable(h)) { mixed = true; continue; }   /* (a pen / brush / font: Windows' own of it) */
            return e.f(argc, a);                /* (a handle of the runtime: its own) */
        }
        if (win_gdi_real(h)) real = true;
    }
    intptr_t v[16];
    if (real && argc <= 13 && win_args(argc, a, v)) {
        if (mixed)
            for (int i = 0; i < argc; i++)
                if (a[i].kind == VBD_INT && a[i].i && (vb_i32)a[i].i != DESKTOP && win_obj_bridgeable((vb_i32)a[i].i)) {
                    HGDIOBJ r = win_real_obj((vb_i32)a[i].i);
                    if (!r) return e.f(argc, a);
                    v[i] = (intptr_t)r;
                }
        FARPROC f = win_proc(e.lib, e.name);
        if (f) {
            vb_i64 r = win_call(f, argc, v);
            static int tr = -1;
            if (tr < 0) { const char *t = getenv("VBRT_TRACE"); tr = t && atoi(t) >= 3; }
            if (tr) { fprintf(stderr, "realgdi %s(%d) = %lld mixed %d err %lu a0 %x a1 %x a2 %x\n", e.name, (int)argc, (long long)r, (int)mixed,
                              (unsigned long)GetLastError(), (unsigned)v[0], argc > 1 ? (unsigned)v[1] : 0, argc > 2 ? (unsigned)v[2] : 0); fflush(stderr); }
            return r;
        }
    }
    {
        static int tr = -1;
        if (tr < 0) { const char *t = getenv("VBRT_TRACE"); tr = t && atoi(t) >= 3; }
        if (tr) { fprintf(stderr, "rtgdi %s(%d) real %d mixed %d a0 %x\n", e.name, (int)argc, (int)real, (int)mixed, argc ? (unsigned)a[0].i : 0); fflush(stderr); }
    }
    return e.f(argc, a);
}
template <int N> struct WinFwdSlots {
    static void fill(vb_apiext *t) { t[N - 1] = win_fwd_slot<N - 1>; WinFwdSlots<N - 1>::fill(t); }
};
template <> struct WinFwdSlots<0> { static void fill(vb_apiext *) {} };
static vb_apiext win_gdi_fwd(const char *lib, const char *name, vb_apiext f)
{
    static vb_apiext fwd_slots[160];
    static bool made;
    if (!made) { WinFwdSlots<160>::fill(fwd_slots); made = true; }
    for (int i = 0; i < win_fwd_n; i++)
        if (win_fwd_tab[i].f == f && !strcmp(win_fwd_tab[i].name, name)) return fwd_slots[i];
    if (win_fwd_n >= 160) return f;
    win_fwd_tab[win_fwd_n] = { lib, name, f };
    return fwd_slots[win_fwd_n++];
}
/* a bitmap of Windows of a bitmap of the runtime (its picture; a mask: one bit a pixel) */
static HBITMAP win_bitmap_of(vb_i32 h, bool mono)
{
    GdiObj *o = gdi_of(h);
    if (!o || o->type != 3 || !o->bmp) return nullptr;
    dib_in(o->bmp);
    const QImage img = o->bmp->img.convertToFormat(QImage::Format_RGB32);
    int w = img.width(), ht = img.height();
    if (mono) {
        int wb = ((w + 15) / 16) * 2;
        std::vector<unsigned char> bits((size_t)wb * ht, 0);
        for (int y = 0; y < ht; y++) {
            const QRgb *l = (const QRgb *)img.constScanLine(y);
            for (int x = 0; x < w; x++) if (qGray(l[x]) >= 128) bits[(size_t)y * wb + (x >> 3)] |= (unsigned char)(0x80 >> (x & 7));
        }
        return CreateBitmap(w, ht, 1, 1, bits.data());
    }
    BITMAPINFO bi; memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -ht;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    void *p = nullptr;
    HBITMAP b = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &p, nullptr, 0);
    if (b && p) for (int y = 0; y < ht; y++) memcpy((char *)p + (size_t)y * w * 4, img.constScanLine(y), (size_t)w * 4);
    return b;
}
/* CreateIconIndirect / ImageList_Add / _AddMasked / _Replace with bitmaps of the runtime: Windows' own with bitmaps of
   Windows made of them for the call */
static vb_i64 win_bmp_call(const char *lib, const char *name, vb_i32 argc, vb_dllarg *a, std::initializer_list<int> bmps,
                           int monoarg)
{
    intptr_t v[16];
    if (argc > 13 || !win_args(argc, a, v)) return 0;
    std::vector<HBITMAP> made;
    for (int i : bmps)
        if (i < argc && a[i].kind == VBD_INT && gdi_of((vb_i32)a[i].i)) {
            HBITMAP b = win_bitmap_of((vb_i32)a[i].i, i == monoarg);
            if (b) { made.push_back(b); v[i] = (intptr_t)b; }
        }
    FARPROC f = win_proc(lib, name);
    vb_i64 r = f ? win_call(f, argc, v) : 0;
    for (HBITMAP b : made) DeleteObject(b);
    return r;
}
static vb_i64 w_ImageList_Add(vb_i32 argc, vb_dllarg *a) { return win_bmp_call("comctl32", "ImageList_Add", argc, a, { 1, 2 }, 2); }
static vb_i64 w_ImageList_AddMasked(vb_i32 argc, vb_dllarg *a) { return win_bmp_call("comctl32", "ImageList_AddMasked", argc, a, { 1 }, -1); }
static vb_i64 w_ImageList_Replace(vb_i32 argc, vb_dllarg *a) { return win_bmp_call("comctl32", "ImageList_Replace", argc, a, { 2, 3 }, 3); }
static vb_i64 w_CreateIconIndirect(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *ii = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 20) : nullptr;
    if (!ii) return 0;
    ICONINFO x; vb_i32 ic, hx, hy, hm, hc;
    memcpy(&ic, ii, 4); memcpy(&hx, ii + 4, 4); memcpy(&hy, ii + 8, 4); memcpy(&hm, ii + 12, 4); memcpy(&hc, ii + 16, 4);
    x.fIcon = ic; x.xHotspot = (DWORD)hx; x.yHotspot = (DWORD)hy;
    HBITMAP tm = gdi_of(hm) ? win_bitmap_of(hm, true) : nullptr, tc = gdi_of(hc) ? win_bitmap_of(hc, false) : nullptr;
    x.hbmMask = tm ? tm : (HBITMAP)(intptr_t)(vb_u32)hm;
    x.hbmColor = tc ? tc : (HBITMAP)(intptr_t)(vb_u32)hc;
    HICON r = CreateIconIndirect(&x);
    if (tm) DeleteObject(tm);
    if (tc) DeleteObject(tc);
    return (vb_i64)(vb_i32)(intptr_t)r;
}
/* the picture of an icon of Windows (ImageList_GetIcon of comctl32: OleCreatePictureIndirect of an icon) */
static QImage win_icon_image(vb_i32 h)
{
    HICON hi = (HICON)(intptr_t)(vb_u32)h;
    ICONINFO ii;
    if (!h || !GetIconInfo(hi, &ii)) return QImage();
    BITMAP bm; memset(&bm, 0, sizeof bm);
    GetObject(ii.hbmColor ? ii.hbmColor : ii.hbmMask, sizeof bm, &bm);
    int w = bm.bmWidth, ht = ii.hbmColor ? bm.bmHeight : bm.bmHeight / 2;
    if (ii.hbmColor) DeleteObject(ii.hbmColor);
    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    if (w <= 0 || ht <= 0) return QImage();
    auto draw = [&](COLORREF bg) {
        BITMAPINFO bi; memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -ht;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        void *p = nullptr;
        HDC dc = CreateCompatibleDC(nullptr);
        HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &p, nullptr, 0);
        HGDIOBJ old = SelectObject(dc, b);
        RECT r = { 0, 0, w, ht };
        HBRUSH br = CreateSolidBrush(bg); FillRect(dc, &r, br); DeleteObject(br);
        DrawIconEx(dc, 0, 0, hi, w, ht, 0, nullptr, DI_NORMAL);
        GdiFlush();
        QImage img(w, ht, QImage::Format_RGB32);
        for (int y = 0; y < ht; y++) memcpy(img.scanLine(y), (char *)p + (size_t)y * w * 4, (size_t)w * 4);
        SelectObject(dc, old); DeleteObject(b); DeleteDC(dc);
        return img;
    };
    /* on black and on white: what stays the same is the icon, what changes is transparent (alpha from the two) */
    QImage k = draw(RGB(0, 0, 0)), wh = draw(RGB(255, 255, 255));
    QImage out(w, ht, QImage::Format_ARGB32);
    for (int y = 0; y < ht; y++) {
        const QRgb *a = (const QRgb *)k.constScanLine(y), *b = (const QRgb *)wh.constScanLine(y);
        QRgb *o = (QRgb *)out.scanLine(y);
        for (int x = 0; x < w; x++) {
            int al = 255 - std::min(255, std::max({ qRed(b[x]) - qRed(a[x]), qGreen(b[x]) - qGreen(a[x]), qBlue(b[x]) - qBlue(a[x]) }));
            if (al <= 0) { o[x] = 0; continue; }
            o[x] = qRgba(std::min(255, qRed(a[x]) * 255 / al), std::min(255, qGreen(a[x]) * 255 / al), std::min(255, qBlue(a[x]) * 255 / al), al);
        }
    }
    return out;
}
/* (Phase 59b) an image list of Windows itself (the system's of SHGetFileInfo(SHGFI_SYSICONINDEX): wqweto's
   PrintersCombo) for a DC of the program: its size, the icon of an image (comctl32's ImageList_GetIcon) */
static bool win_iml(vb_i32 h, int i, QImage *out, int *cx, int *cy)
{
    HMODULE m = GetModuleHandleA("comctl32.dll");
    if (!m || !h) return false;
    typedef BOOL (WINAPI *gs_t)(void *, int *, int *);
    typedef HICON (WINAPI *gi_t)(void *, int, UINT);
    if (cx && cy) {
        auto gs = (gs_t)(void *)GetProcAddress(m, "ImageList_GetIconSize");
        if (!gs || !gs((void *)(intptr_t)(vb_u32)h, cx, cy)) return false;
    }
    if (!out) return true;
    auto gi = (gi_t)(void *)GetProcAddress(m, "ImageList_GetIcon");
    HICON hi = gi ? gi((void *)(intptr_t)(vb_u32)h, i, 1) : nullptr;   /* ILD_TRANSPARENT */
    if (!hi) return false;
    *out = win_icon_image((vb_i32)(intptr_t)hi);
    DestroyIcon(hi);
    return !out->isNull();
}
#ifdef _WIN64
/* (Phase 59, wqweto's VbVncServer) SendInput(nInputs, pInputs, cbSize) with VB6's INPUTs of 28 bytes (type; MOUSEINPUT dx,
   dy, mouseData, dwFlags, time, dwExtraInfo / KEYBDINPUT wVk, wScan, dwFlags, time, dwExtraInfo / HARDWAREINPUT): the
   INPUTs of 64-bit Windows (40 bytes) */
static vb_i64 w64_SendInput(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 n = argc > 0 ? (vb_i32)A(&a[0]) : 0, cb = argc > 2 ? (vb_i32)A(&a[2]) : 28;
    if (n <= 0 || n > 4096 || cb < 24) { SetLastError(ERROR_INVALID_PARAMETER); return 0; }
    void *h = nullptr;
    const unsigned char *p = nullptr;
    if (a[1].kind == VBD_INT) p = (const unsigned char *)vb_ptr_layout_rw(a[1].i, &h);
    if (!p) p = (const unsigned char *)vb_dllarg_ptr(&a[1], n * cb);
    if (!p) { SetLastError(ERROR_INVALID_PARAMETER); return 0; }
    std::vector<INPUT> in((size_t)n);
    for (vb_i32 i = 0; i < n; i++) {
        const unsigned char *e = p + (size_t)i * (size_t)cb;
        INPUT &x = in[(size_t)i];
        memset(&x, 0, sizeof x);
        vb_i32 type, l[6]; memcpy(&type, e, 4); memcpy(l, e + 4, 20);
        x.type = (DWORD)type;
        if (type == INPUT_MOUSE) {
            x.mi.dx = l[0]; x.mi.dy = l[1]; x.mi.mouseData = (DWORD)l[2]; x.mi.dwFlags = (DWORD)l[3]; x.mi.time = (DWORD)l[4];
            vb_i32 ex = 0; if (cb >= 28) memcpy(&ex, e + 24, 4); x.mi.dwExtraInfo = (ULONG_PTR)(vb_u32)ex;
        } else if (type == INPUT_KEYBOARD) {
            vb_u16 vk, sc; memcpy(&vk, e + 4, 2); memcpy(&sc, e + 6, 2);
            x.ki.wVk = vk; x.ki.wScan = sc; x.ki.dwFlags = (DWORD)l[1]; x.ki.time = (DWORD)l[2]; x.ki.dwExtraInfo = (ULONG_PTR)(vb_u32)l[3];
        } else {
            x.hi.uMsg = (DWORD)l[0]; memcpy(&x.hi.wParamL, e + 8, 2); memcpy(&x.hi.wParamH, e + 10, 2);
        }
    }
    if (h) vb_ptr_layout_done(h);
    return (vb_i64)SendInput((UINT)n, in.data(), (int)sizeof(INPUT));
}
/* CreateDIBSection(hdc, pbmi, usage, ppvBits, hSection, offset) of a DC of Windows (CreateDC of the display): Windows'
   own, its bits a number of the program (the address of 64-bit Windows does not fit in VB6's Long) */
static vb_i64 w64_CreateDIBSection(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 hdc = argc > 0 && a[0].kind == VBD_INT ? (vb_i32)a[0].i : 0;
    if (argc < 6 || !hdc || hdc == DESKTOP || !win_gdi_real(hdc)) return g_CreateDIBSection(argc, a);
    const BITMAPINFO *bi = (const BITMAPINFO *)vb_dllarg_ptr(&a[1], (vb_i32)sizeof(BITMAPINFOHEADER));
    vb_i32 *out = (vb_i32 *)vb_dllarg_ptr(&a[3], 4);
    if (!bi) return 0;
    void *bits = nullptr;
    HBITMAP b = CreateDIBSection((HDC)(intptr_t)hdc, bi, (UINT)A(&a[2]), &bits, (HANDLE)(intptr_t)(vb_i32)A(&a[4]),
                                 (DWORD)A(&a[5]));
    if (out) *out = 0;
    if (b && bits && out) {
        LONG w = bi->bmiHeader.biWidth, ht = bi->bmiHeader.biHeight < 0 ? -bi->bmiHeader.biHeight : bi->bmiHeader.biHeight;
        size_t stride = (((size_t)w * (size_t)bi->bmiHeader.biBitCount) + 31) / 32 * 4;
        *out = vb_varptr(bits, (vb_i32)(stride * (size_t)ht));
    }
    return (vb_i64)(vb_i32)(intptr_t)b;
}
#endif
/* (Phase 59b) ImageList_Draw / ImageList_DrawEx: into a DC of the program the runtime draws (an image list of Windows
   too: win_iml - the system's of SHGetFileInfo, wqweto's PrintersCombo on its owner-drawn combo box); into a DC of
   Windows comctl32's own */
static vb_i64 w_ImageList_Draw(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 6) return 0;
    if (gfx_of_dc_((vb_i32)A(&a[2]))) return c_ImageList_Draw(argc, a);
    typedef BOOL (WINAPI *f_t)(void *, int, HDC, int, int, UINT);
    HMODULE m = GetModuleHandleA("comctl32.dll");
    auto f = m ? (f_t)(void *)GetProcAddress(m, "ImageList_Draw") : nullptr;
    return f ? f((void *)(intptr_t)A(&a[0]), (int)A(&a[1]), (HDC)(intptr_t)A(&a[2]), (int)A(&a[3]), (int)A(&a[4]),
                 (UINT)A(&a[5])) : 0;
}
static vb_i64 w_ImageList_DrawEx(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 10) return 0;
    if (gfx_of_dc_((vb_i32)A(&a[2]))) return c_ImageList_DrawEx(argc, a);
    typedef BOOL (WINAPI *f_t)(void *, int, HDC, int, int, int, int, COLORREF, COLORREF, UINT);
    HMODULE m = GetModuleHandleA("comctl32.dll");
    auto f = m ? (f_t)(void *)GetProcAddress(m, "ImageList_DrawEx") : nullptr;
    return f ? f((void *)(intptr_t)A(&a[0]), (int)A(&a[1]), (HDC)(intptr_t)A(&a[2]), (int)A(&a[3]), (int)A(&a[4]),
                 (int)A(&a[5]), (int)A(&a[6]), (COLORREF)A(&a[7]), (COLORREF)A(&a[8]), (UINT)A(&a[9])) : 0;
}
static vb_apiext win_bridge(const char *lib, const char *name)
{
    if (!strcmp(lib, "user32") && !strcmp(name, "CreateIconIndirect")) return w_CreateIconIndirect;
    if (!strcmp(lib, "comctl32")) {
        if (!strcmp(name, "ImageList_Add")) return w_ImageList_Add;
        if (!strcmp(name, "ImageList_AddMasked")) return w_ImageList_AddMasked;
        if (!strcmp(name, "ImageList_Replace")) return w_ImageList_Replace;
        if (!strcmp(name, "ImageList_Draw")) return w_ImageList_Draw;
        if (!strcmp(name, "ImageList_DrawEx")) return w_ImageList_DrawEx;
    }
    return nullptr;
}
#else
static void rdc_in(Gfx *) {}
static void rdc_out(Gfx *) {}
static void rdc_clear(Gfx *) {}
static void rdc_paint2(Gfx *, const std::function<void()> &, const std::function<void()> &) {}
static bool rdc_has(Gfx *) { return false; }
[[maybe_unused]] static vb_i32 rdc_hdc(Gfx *) { return 0; }
static Gfx *rdc_gfx(vb_i32) { return nullptr; }
static void rdc_forget(Gfx *) {}
#endif
