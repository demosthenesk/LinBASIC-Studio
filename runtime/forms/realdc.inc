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
extern "C" void (*vb_native_target_hook)(vb_i64 h);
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
static void rdc_mark_native(vb_i64 v)
{
    HWND hw = (HWND)(intptr_t)v;
    if (getenv("VBRT_TRACE") && v > 0x10000 && v < 0x10000000) { fprintf(stderr, "native target arg %lld\n", (long long)v); fflush(stderr); }
    if (!v || rdc_native.count(hw)) return;
    QWidget *w = widget_of_hwnd((vb_i32)v);
    auto *fw = dynamic_cast<FormWidget *>(w);
    if (getenv("VBRT_TRACE") && w) { fprintf(stderr, "native target? %p hooked %d form %d\n", (void *)hw, (int)rdc_qtproc.count(hw), fw != nullptr); fflush(stderr); }
    if (!fw || !rdc_qtproc.count(hw)) return;
    FormState *st = fstate(fw->form);
    if (!st || !st->canvas || st->mdi) return;
    rdc_native.insert(hw);
    if (getenv("VBRT_TRACE")) { fprintf(stderr, "native paint: the form's window %p\n", (void *)hw); fflush(stderr); }
    st->canvas->native_paint = true;
    st->canvas->setUpdatesEnabled(false);
    InvalidateRect(hw, nullptr, FALSE);         /* (a Paint now, over what Qt painted) */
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
};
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
    if (!bm || !bits) return false;
    if (!r.dc) r.dc = CreateCompatibleDC(nullptr);
    HGDIOBJ prev = SelectObject(r.dc, bm);
    if (r.bm) DeleteObject(r.bm); else r.old = (HBITMAP)prev;
    r.bm = bm; r.bits = (unsigned char *)bits; r.w = w; r.h = h;
    for (int y = 0; y < h && y < g->img.height(); y++) {  /* the picture as it is now */
        const QRgb *sl = (const QRgb *)g->img.constScanLine(y);
        vb_u32 *dl = (vb_u32 *)(r.bits + (size_t)y * w * 4);
        for (int x = 0; x < std::min(w, g->img.width()); x++) dl[x] = g->transparent ? rdc_pix(g, sl[x]) : sl[x];
    }
    r.last.assign(r.bits, r.bits + (size_t)w * h * 4);
    r.shadow = g->img.copy();
    return true;
}
static void rdc_in(Gfx *g)                      /* what a DLL drew into the DIB: into the picture */
{
    if (realdcs.empty()) return;
    auto it = realdcs.find(g);
    if (it == realdcs.end()) return;
    RealDC &r = it->second;
    if (r.w != g->img.width() || r.h != g->img.height()) { rdc_alloc(g, r); return; }   /* (resized: a new DIB) */
    if (g->transparent) return;                 /* (its Paint: rdc_paint2) */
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
    vb_u32 *b = (vb_u32 *)r.bits;
    for (size_t i = 0, n = (size_t)r.w * r.h; i < n; i++) b[i] = c;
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
    std::vector<vb_u32> blk((vb_u32 *)r.bits, (vb_u32 *)r.bits + (size_t)r.w * r.h);   /* (the Paint just made on black) */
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
                    RealDC &r = e.second;
                    size_t n = (size_t)r.w * r.h * 4;
                    if (r.last.size() == n && memcmp(r.last.data(), r.bits, n)) { rdc_in(e.first); if (e.first->w) e.first->w->update(); }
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
