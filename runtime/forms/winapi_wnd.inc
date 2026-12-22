/* winapi_wnd.inc - windows of the program's own classes for the Declares of user32 on Linux (Phase 20.13 b, GitHub
 * issue #10; part of winapi_gui.inc): RegisterClass(Ex), CreateWindowEx, the window procedure (AddressOf) called
 * with the messages of Windows (WM_CREATE, WM_PAINT, WM_SIZE, the mouse and the keys, WM_CLOSE, WM_DESTROY ...),
 * DefWindowProc, a message queue of the thread (GetMessage, PeekMessage, TranslateMessage, DispatchMessage,
 * PostMessage, PostQuitMessage, SendMessage), BeginPaint / EndPaint and the GDI of the runtime on the window, the
 * timers of SetTimer through the queue, GetWindowLong / SetWindowLong (GWL_WNDPROC: subclassing),
 * EnumThreadWindows. A window is a QWidget of its own; its handle is one of the runtime's (hwnd_of).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <deque>
#include <climits>

#ifndef WM_CREATE
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_SIZE 0x0005
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_SETTEXT 0x000C
#define WM_GETTEXT 0x000D
#define WM_GETTEXTLENGTH 0x000E
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_SHOWWINDOW 0x0018
#define WM_NCCREATE 0x0081
#define WM_NCDESTROY 0x0082
#define WM_NCHITTEST 0x0084
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_SYSCHAR 0x0106
#define WM_SYSCOMMAND 0x0112
#define WM_TIMER 0x0113
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_MOUSEWHEEL 0x020A
#endif

struct WinClass { QString name; vb_i64 proc = 0; vb_i32 style = 0, brush = 0, cursor = 0, icon = 0, hinst = 0, clsextra = 0, wndextra = 0;
                  QString base; };                       /* base: a superclass of a class of Windows (GetClassInfoEx "ComboBox") */
static std::map<QString, WinClass> wclasses;             /* (the name in lower case) */
static QString super_pending;                            /* the class of Windows of the last GetClassInfoEx */
static const vb_u32 SYS_PROC_TOKEN = 0x7FFC0000u;        /* its procedure (CallWindowProc: the window's own) */
struct WinMsg { vb_i32 hwnd, msg, wp, lp, time, x, y; };
static std::deque<WinMsg> msgq;
static bool quit_posted; static vb_i32 quit_code;
static int msgloop_depth;                                /* inside GetMessage / PeekMessage: timers go to the queue */
static int rawin_depth, rawin_loops;                     /* inside a WM_INPUT of Raw Input (winapi_ext.inc) / its GetMessage calls */

static vb_i32 tick_ms() { return (vb_i32)(QDateTime::currentMSecsSinceEpoch() & 0x7FFFFFFF); }
static vb_i32 makelp(int lo, int hi) { return (vb_i32)((vb_u32)(lo & 0xFFFF) | ((vb_u32)(hi & 0xFFFF) << 16)); }

class ApiWnd;
static vb_i64 dlg_send(ApiWnd *w, vb_i32 msg, vb_i32 wp, vb_i32 lp);   /* (winapi_dlg.inc) */
static bool dlg_key(ApiWnd *w, QKeyEvent *e, bool down);
class ApiWnd : public QWidget {
public:
    vb_i32 h = 0;
    QString cls;
    vb_i64 proc = 0;
    vb_i32 style = 0, exstyle = 0, cstyle = 0, brush = 0, userdata = 0, id = 0;
    std::map<int, vb_i32> extra;                         /* cbWndExtra: GetWindowLong(hwnd, 0 ...) */
    Gfx g;
    bool needpaint = true, erase = true, destroyed = false;
    bool erasefail = false;                              /* the last WM_ERASEBKGND gave 0: PAINTSTRUCT.fErase 1 */
    bool created = false;                                /* (after CreateWindowEx: WM_SIZE / WM_MOVE of changes) */
    int lastw = -1, lasth = -1, lastx = INT_MIN, lasty = INT_MIN;
    vb_i32 parent_h = 0;                                 /* the parent (WS_CHILD) or the owner: GetParent */
    QString keytext[256];                                /* the text of a key: WM_CHAR of TranslateMessage */
    /* a dialog box (winapi_dlg.inc): its procedure, EndDialog's result, the default button, the dialog units */
    bool dlg = false, modal = false, dlg_end = false, dlg_setfocus = false;
    vb_i64 dlgproc = 0;
    vb_i32 dlg_result = 0, dlg_defid = 0, dlg_focus = 0, dlg_cur = 0;   /* (dlg_cur: the control with the focus) */
    int dlg_bx = 6, dlg_by = 13;
    explicit ApiWnd(QWidget *parent) : QWidget(parent)
    {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        setAttribute(Qt::WA_OpaquePaintEvent);
        g.w = this; g.scalemode = 3;
    }
    vb_i64 send(vb_i32 msg, vb_i32 wp, vb_i32 lp);
    void post(vb_i32 msg, vb_i32 wp, vb_i32 lp)
    {
        QPoint c = QCursor::pos();
        msgq.push_back({ h, msg, wp, lp, tick_ms(), c.x(), c.y() });
    }
    vb_i32 mouse_keys(Qt::MouseButtons b, Qt::KeyboardModifiers m)
    {
        return (b & Qt::LeftButton ? 1 : 0) | (b & Qt::RightButton ? 2 : 0) | (m & Qt::ShiftModifier ? 4 : 0) |
               (m & Qt::ControlModifier ? 8 : 0) | (b & Qt::MiddleButton ? 0x10 : 0);
    }
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this); p.drawImage(0, 0, g.img);
    }
    void resizeEvent(QResizeEvent *e) override
    {
        int nw = e->size().width(), nh = e->size().height();
        gfx_resize(&g, nw, nh);
        if (!created || (nw == lastw && nh == lasth)) return;   /* (Qt's resize of a first show: no change) */
        if (cstyle & 3) { needpaint = true; erase = true; }  /* CS_HREDRAW, CS_VREDRAW */
        else if (nw > lastw || nh > lasth) needpaint = true;
        lastw = nw; lasth = nh;
        send(WM_SIZE, 0, makelp(nw, nh));
    }
    void moveEvent(QMoveEvent *e) override
    {
        if (!created || (e->pos().x() == lastx && e->pos().y() == lasty)) return;
        lastx = e->pos().x(); lasty = e->pos().y();
        send(WM_MOVE, 0, makelp(lastx, lasty));
    }
    void showEvent(QShowEvent *) override
    {
        needpaint = true;
        /* Windows: a window that ShowWindow shows has its background erased at once (WM_ERASEBKGND before ShowWindow
           returns; BeginPaint then erases no more); the children that show with it erase in their own WM_PAINT */
        if (created && isWindow() && erase && !destroyed) {
            erase = false;
            erasefail = send(WM_ERASEBKGND, h, 0) == 0;
        }
    }
    void closeEvent(QCloseEvent *e) override { e->ignore(); if (!destroyed) send(WM_CLOSE, 0, 0); }
    void focusInEvent(QFocusEvent *) override { send(WM_SETFOCUS, focus_from(), 0); }
    void focusOutEvent(QFocusEvent *) override { if (!destroyed) send(WM_KILLFOCUS, focus_to(), 0); }
    void mouse(QMouseEvent *e, int base, int kind)       /* kind 0 down, 1 up, 2 double click */
    {
        int b = e->button() == Qt::RightButton ? 3 : e->button() == Qt::MiddleButton ? 6 : 0;
        if (kind == 2 && !(cstyle & 8)) kind = 0;           /* CS_DBLCLKS */
        cursor_pos = ev_gpos(e).toPoint();
        post(base + b + kind, mouse_keys(e->buttons() | e->button(), e->modifiers()), makelp((int)ev_pos(e).x(), (int)ev_pos(e).y()));
    }
    void mousePressEvent(QMouseEvent *e) override { mouse(e, WM_LBUTTONDOWN, 0); }
    void mouseReleaseEvent(QMouseEvent *e) override
    {
        int b = e->button() == Qt::RightButton ? 3 : e->button() == Qt::MiddleButton ? 6 : 0;
        post(WM_LBUTTONDOWN + b + 1, mouse_keys(e->buttons(), e->modifiers()), makelp((int)ev_pos(e).x(), (int)ev_pos(e).y()));
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override { mouse(e, WM_LBUTTONDOWN, 2); }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        cursor_pos = ev_gpos(e).toPoint();
        post(WM_MOUSEMOVE, mouse_keys(e->buttons(), e->modifiers()), makelp((int)ev_pos(e).x(), (int)ev_pos(e).y()));
    }
    void wheelEvent(QWheelEvent *e) override
    {
        QPoint gp = e->globalPosition().toPoint();
        post(WM_MOUSEWHEEL, makelp(mouse_keys(e->buttons(), e->modifiers()), e->angleDelta().y()), makelp(gp.x(), gp.y()));
    }
    void key(QKeyEvent *e, bool down)
    {
        if (dlg && dlg_key(this, e, down)) return;      /* Enter, Esc of a dialog box */
        key_track(e, down);
        int vk = vk_of_qt(e->key(), e->text());
        if (vk <= 0 || vk > 255) return;
        bool alt = e->modifiers() & Qt::AltModifier;
        if (down) keytext[vk] = e->text();
        vb_i32 lp = 1 | ((e->nativeScanCode() & 0xFF) << 16) | (down ? 0 : (int)0xC0000000) | (e->isAutoRepeat() ? 0x40000000 : 0);
        post(alt || vk == 0x12 ? (down ? WM_SYSKEYDOWN : WM_SYSKEYUP) : (down ? WM_KEYDOWN : WM_KEYUP), vk, lp);
    }
    void keyPressEvent(QKeyEvent *e) override { key(e, true); }
    void keyReleaseEvent(QKeyEvent *e) override { key(e, false); }
};
static ApiWnd *apiwnd(vb_i32 h) { return dynamic_cast<ApiWnd *>(widget_of_hwnd(h)); }

/* the window procedure: the program's (AddressOf), with the four arguments */
vb_i64 ApiWnd::send(vb_i32 msg, vb_i32 wp, vb_i32 lp)
{
    if (destroyed && msg != WM_DESTROY && msg != WM_NCDESTROY) return 0;
    { vb_i64 r; if (sub_api(h, (vb_u32)msg, wp, lp, &r)) return r; }   /* SetWindowSubclass (winapi_ext.inc) */
    if (dlg) return dlg_send(this, msg, wp, lp);       /* a dialog box: its dialog procedure, then DefDlgProc */
    if (!proc) return 0;
    vb_i32 args[4] = { h, msg, wp, lp };
    QPointer<ApiWnd> keep(this);
    vb_i64 r = vb_callback(proc, 4, args);
    (void)keep;
    return r;
}

static QColor brush_color(vb_i32 b, bool *none)
{
    *none = false;
    if (b > 0 && b <= 31) return qcolor((long)sys_color(b - 1));    /* COLOR_WINDOW + 1 ... */
    GdiObj *o = b ? gdi_of(b) : nullptr;
    if (o && o->type == 2 && o->style != 1) return o->color;
    *none = true;
    return QColor();
}
static void wnd_erase(ApiWnd *w)
{
    bool none;
    QColor c = brush_color(w->brush, &none);
    if (!none) w->g.img.fill(c);
    w->erase = false;
}

/* ---------------------------------------------------------------- classes */
static vb_i64 u_RegisterClassAny(vb_i32 argc, vb_dllarg *a, bool ex)
{
    unsigned char *d = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], ex ? 48 : 40) : nullptr;
    if (!d) return 0;
    int o = ex ? 4 : 0;                          /* WNDCLASSEX: cbSize first */
    WinClass c;
    vb_i32 v;
    memcpy(&c.style, d + o, 4);
    memcpy(&v, d + o + 4, 4); c.proc = v;
    memcpy(&c.clsextra, d + o + 8, 4); memcpy(&c.wndextra, d + o + 12, 4);
    memcpy(&c.hinst, d + o + 16, 4); memcpy(&c.icon, d + o + 20, 4); memcpy(&c.cursor, d + o + 24, 4);
    memcpy(&c.brush, d + o + 28, 4);
    vb_i32 np; memcpy(&np, d + o + 36, 4);
    if ((vb_u32)np < 0x10000) c.name = QString("#%1").arg(np);   /* an atom (MAKEINTATOM) */
    else c.name = ansi_q(ptr_str(d, o + 36));
    if (c.name.isEmpty() || !vb_callback_fn(c.proc)) { vb_setlasterr(87); return 0; }   /* ERROR_INVALID_PARAMETER */
    QString key = c.name.toLower();
    if (wclasses.count(key)) { vb_setlasterr(1410); return 0; }  /* ERROR_CLASS_ALREADY_EXISTS */
    c.base = super_pending;                     /* (the class of Windows GetClassInfoEx gave just before: a superclass) */
    super_pending.clear();
    wclasses[key] = c;
    static vb_i32 atom = 0xC100;
    return atom++;
}
static vb_i64 u_RegisterClassExA(vb_i32 argc, vb_dllarg *a) { return u_RegisterClassAny(argc, a, true); }
static vb_i64 u_RegisterClassA(vb_i32 argc, vb_dllarg *a) { return u_RegisterClassAny(argc, a, false); }
static vb_i64 u_UnregisterClassA(vb_i32 argc, vb_dllarg *a)
{
    QString key = argc ? astr(&a[0]).toLower() : QString();
    auto it = wclasses.find(key);
    if (it == wclasses.end()) { vb_setlasterr(1411); return 0; }   /* ERROR_CLASS_DOES_NOT_EXIST */
    for (auto &e : hwnds) if (auto *w = dynamic_cast<ApiWnd *>(e.second.data())) if (!w->destroyed && w->cls.toLower() == key) { vb_setlasterr(1412); return 0; }
    wclasses.erase(it);
    return 1;
}
static vb_i64 u_UnregisterClassW(vb_i32 argc, vb_dllarg *a)
{
    if (!argc) return 0;
    vb_i32 np = (vb_i32)A(&a[0]);
    if (a[0].kind == VBD_INT && (vb_u32)np < 0x10000) return 1;   /* (an atom: the class goes with the program) */
    QString key = (a[0].kind == VBD_INT || a[0].kind == VBD_PTR ? wstr_arg(&a[0]) : astr(&a[0])).toLower();
    auto it = wclasses.find(key);
    if (it == wclasses.end()) { vb_setlasterr(1411); return 0; }
    wclasses.erase(it);
    return 1;
}
static vb_i64 class_info(vb_i32 argc, vb_dllarg *a, const QString &key)
{
    auto it = wclasses.find(key);
    if (it == wclasses.end()) {
        /* a class of Windows (Krool's VirtualCombo superclasses "ComboBox"): its procedure is a number of the runtime
           (SYS_PROC_TOKEN | the class), which CallWindowProc gives to the window itself (send_message) */
        static const char *const sys[] = { "button", "edit", "static", "combobox", "listbox", 0 };
        int k = -1;
        for (int i = 0; sys[i]; i++) if (key == sys[i]) k = i;
        if (k < 0) { vb_setlasterr(1411); return 0; }
        unsigned char *d = argc > 2 ? (unsigned char *)vb_dllarg_ptr(&a[2], 48) : nullptr;
        if (d) {
            vb_i32 v[12] = { 48, k == 3 || k == 4 ? 0x88 : 0x8, (vb_i32)(SYS_PROC_TOKEN | k), 0, k == 3 || k == 4 ? 4 : 0, 0, 0,
                             0x7F00, k == 0 || k == 2 ? 16 : 6, 0, 0, 0 };   /* (CS_DBLCLKS | CS_PARENTDC, IDC_ARROW, COLOR_...+1) */
            vb_i32 name; memcpy(&name, d + 40, 4);
            v[10] = name;
            memcpy(d, v, sizeof v);
        }
        super_pending = sys[k];
        return 0xC000 + k;
    }
    unsigned char *d = argc > 2 ? (unsigned char *)vb_dllarg_ptr(&a[2], 48) : nullptr;
    if (d) {
        vb_i32 p = (vb_i32)it->second.proc;
        memcpy(d + 4, &it->second.style, 4); memcpy(d + 8, &p, 4); memcpy(d + 32, &it->second.brush, 4);
    }
    return 1;
}
static vb_i64 u_GetClassInfoExA(vb_i32 argc, vb_dllarg *a) { return class_info(argc, a, argc > 1 ? astr(&a[1]).toLower() : QString()); }
static vb_i64 u_GetClassInfoExW(vb_i32 argc, vb_dllarg *a)
{
    QString n;
    if (argc > 1) {
        vb_i32 np = (vb_i32)A(&a[1]);
        n = a[1].kind == VBD_INT && (vb_u32)np < 0x10000 ? QString("#%1").arg(np)
            : a[1].kind == VBD_INT || a[1].kind == VBD_PTR ? wstr_arg(&a[1]) : astr(&a[1]);
    }
    return class_info(argc, a, n.toLower());
}

/* ---------------------------------------------------------------- windows */
static void wnd_destroy(ApiWnd *w);
#ifdef _WIN32
static vb_i32 win_create_window(const QString &cls, vb_i32 atom, const QString &title, vb_i32 ex, vb_i32 style, int x, int y,
                                int cx, int cy, vb_i32 parent, vb_i32 menu, vb_i32 inst, void *param, vb_i32 *err);
#endif
static vb_i64 create_window(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 12) return 0;
    vb_i32 exstyle = (vb_i32)A(&a[0]), style = (vb_i32)A(&a[3]);
    vb_i32 np = (vb_i32)A(&a[1]);
    QString cname = (a[1].kind == VBD_INT && (vb_u32)np < 0x10000 && np) ? QString("#%1").arg(np)
                    : wide && (a[1].kind == VBD_INT || a[1].kind == VBD_PTR) ? wstr_arg(&a[1]) : astr(&a[1]);
    QString title = wide && (a[2].kind == VBD_INT || a[2].kind == VBD_PTR) ? wstr_arg(&a[2]) : astr(&a[2]);
#ifdef _WIN32
    if ((vb_i32)A(&a[8]) == -3 && wclasses.find(cname.toLower()) == wclasses.end()) {
        /* a message-only window (HWND_MESSAGE) of a class of Windows: Windows' own, as the program's machine code and
           WSAAsyncSelect want a real window (wqweto's cAsyncSocket: its helper window, subclassed by its thunk) */
        vb_i32 err = 0;
        vb_i32 h = win_create_window(cname.startsWith('#') ? QString() : cname, cname.startsWith('#') ? np : 0, title,
                                     exstyle, style, (int)A(&a[4]), (int)A(&a[5]), (int)A(&a[6]), (int)A(&a[7]), -3,
                                     (vb_i32)A(&a[9]), (vb_i32)A(&a[10]),
                                     a[11].kind == VBD_PTR ? a[11].p : (void *)(intptr_t)(vb_i32)A(&a[11]), &err);
        if (!h) vb_setlasterr(err);
        return h;
    }
#endif
    auto it = wclasses.find(cname.toLower());
    if (it == wclasses.end()) {                 /* the classes of Windows and comctl32 (winapi_ctl.inc) */
        vb_i32 h = sys_create(cname, wide, exstyle, title, style, (int)A(&a[4]), (int)A(&a[5]), (int)A(&a[6]), (int)A(&a[7]),
                              (vb_i32)A(&a[8]), (vb_i32)A(&a[9]));
        if (!h) vb_setlasterr(1407);            /* ERROR_CANNOT_FIND_WND_CLASS */
        return h;
    }
    const WinClass &c = it->second;
    if (!c.base.isEmpty()) {
        /* a superclass of a class of Windows: that window (winapi_ctl.inc), the class's procedure its GWL_WNDPROC (the
           messages go to it first; CallWindowProc of the procedure GetClassInfoEx gave goes on to the window), and
           WM_CREATE to it with the CREATESTRUCT */
        vb_i64 proc = c.proc;
        vb_i32 h = sys_create(c.base, wide, exstyle, title, style, (int)A(&a[4]), (int)A(&a[5]), (int)A(&a[6]), (int)A(&a[7]),
                              (vb_i32)A(&a[8]), (vb_i32)A(&a[9]));
        if (!h) { vb_setlasterr(1407); return 0; }
        wlongs[h][-4] = (vb_i32)proc;
        sub_wndproc_set(h, (vb_i32)proc);
        static unsigned char cs[48];
        vb_i32 v[12] = { (vb_i32)A(&a[11]), (vb_i32)A(&a[10]), (vb_i32)A(&a[9]), (vb_i32)A(&a[8]), (vb_i32)A(&a[7]),
                         (vb_i32)A(&a[6]), (vb_i32)A(&a[5]), (vb_i32)A(&a[4]), style, (vb_i32)A(&a[2]), (vb_i32)A(&a[1]), exstyle };
        memcpy(cs, v, sizeof v);
        vb_i32 args[4] = { h, WM_CREATE, 0, (vb_i32)vb_varptr(cs, 48) };
        if (vb_callback_ok(proc)) vb_callback(proc, 4, args);
        return h;
    }
    int x = (int)A(&a[4]), y = (int)A(&a[5]), cx = (int)A(&a[6]), cy = (int)A(&a[7]);
    vb_i32 parent = (vb_i32)A(&a[8]), menu = (vb_i32)A(&a[9]), param = (vb_i32)A(&a[11]);
    ensure_app();
    QWidget *pw = parent ? widget_of_hwnd(parent) : nullptr;
    bool child = (style & 0x40000000) && pw;    /* WS_CHILD */
    ApiWnd *w = new ApiWnd(child ? client_of(pw) : nullptr);
    if (!child && pw) w->setParent(pw->window(), Qt::Window);   /* an owner: a window of its own over it */
    w->cls = c.name; w->proc = c.proc; w->style = style; w->exstyle = exstyle; w->cstyle = c.style; w->brush = c.brush;
    w->id = child ? menu : 0;
    w->parent_h = pw ? parent : 0;
    w->h = hwnd_of(w);
    w->setProperty("vbapigfx", (qulonglong)(quintptr)&w->g);
    if (!child) {
        w->setWindowTitle(title);
        if (!(style & 0x00C00000) && !(style & 0x80000000)) ;  /* (WS_CAPTION / WS_POPUP: Qt frames a window) */
        if ((style & 0x80000000) && !(style & 0x00C00000)) w->setWindowFlag(Qt::FramelessWindowHint, true);
        if (exstyle & 0x8) w->setWindowFlag(Qt::WindowStaysOnTopHint, true);
    }
    const int CW = (int)0x80000000;
    bool caption = !child && (style & 0x00C00000);
    int fw = caption ? 16 : 0, fh = caption ? 39 : 0;     /* (the frame of a window of Windows 7: the size is outside) */
    if (cx == CW || cx <= 0) { cx = 640; cy = cy == CW || cy <= 0 ? 480 : cy; }
    if (cy == CW || cy <= 0) cy = 480;
    w->resize(std::max(1, cx - fw), std::max(1, cy - fh));
    gfx_resize(&w->g, w->width(), w->height());
    if (x != CW) w->move(x, y == CW ? 0 : y);
    if (child) w->move(x == CW ? 0 : x, y == CW ? 0 : y);
    QPointer<ApiWnd> keep(w);
    if (!w->send(WM_NCCREATE, 0, param)) {       /* (DefWindowProc gives 1) */
        if (keep) wnd_destroy(w);
        return 0;
    }
    if (!keep) return 0;
    if ((vb_i32)w->send(WM_CREATE, 0, param) == -1) { if (keep) wnd_destroy(w); return 0; }
    if (!keep || w->destroyed) return 0;
    w->created = true;
    w->lastw = w->width(); w->lasth = w->height(); w->lastx = w->x(); w->lasty = w->y();
    w->send(WM_SIZE, 0, makelp(w->width(), w->height()));
    if (!keep) return 0;
    w->send(WM_MOVE, 0, makelp(w->x(), w->y()));
    if (keep && (style & 0x10000000)) { w->send(WM_SHOWWINDOW, 1, 0); w->show(); }   /* WS_VISIBLE */
    else if (keep && !w->isWindow()) w->hide();   /* (explicitly: a child is not shown with its parent, as Windows) */
    return keep ? w->h : 0;
}
static vb_i64 u_CreateWindowExA(vb_i32 argc, vb_dllarg *a) { return create_window(argc, a, false); }
static vb_i64 u_CreateWindowExW(vb_i32 argc, vb_dllarg *a) { return create_window(argc, a, true); }
static void wnd_destroy(ApiWnd *w)
{
    if (!w || w->destroyed) return;
    QPointer<ApiWnd> keep(w);
    w->send(WM_DESTROY, 0, 0);                  /* (Windows: the window first, then its children) */
    if (!keep) return;
    w->destroyed = true;
    QList<QPointer<ApiWnd>> kids;              /* (ApiWnd has no Q_OBJECT: findChildren<ApiWnd *> gave every child
                                                   widget, the Edit of a dialog too - written past its end) */
    for (QWidget *c : w->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly))
        if (auto *k = dynamic_cast<ApiWnd *>(c)) kids << k;
    for (auto &k : kids) if (k) wnd_destroy(k);
    if (!keep) return;
    w->send(WM_NCDESTROY, 0, 0);
    if (!keep) return;
    vb_i32 h = w->h;
    for (auto q = msgq.begin(); q != msgq.end();) if (q->hwnd == h) q = msgq.erase(q); else ++q;
    w->hide();
    hwnds.erase(h);
    w->deleteLater();
}
static vb_i64 u_DefWindowProcA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 h = (vb_i32)A(&a[0]), msg = (vb_i32)A(&a[1]), wp = (vb_i32)A(&a[2]), lp = (vb_i32)A(&a[3]);
    ApiWnd *w = apiwnd(h);
    switch (msg) {
    case WM_NCCREATE: return 1;
    case WM_CLOSE: if (w) wnd_destroy(w); return 0;
    case WM_PAINT:
        if (w) {
            if (w->erase) { w->erase = false; w->send(WM_ERASEBKGND, w->h, 0); }
            if ((w = apiwnd(h))) { w->needpaint = false; w->erasefail = false; w->update(); }
        }
        return 0;
    case WM_ERASEBKGND: {
        if (!w) return 0;
        bool none; brush_color(w->brush, &none);
        if (none) return 0;
        wnd_erase(w);
        return 1;
    }
    case WM_SETTEXT: if (w) { const char *s = lp ? (const char *)vb_ptr_resolve(lp, 1) : ""; w->setWindowTitle(ansi_q(s)); } return 1;
    case WM_GETTEXTLENGTH: return w ? w->windowTitle().size() : 0;
    case WM_GETTEXT: {
        char *b = lp && wp > 0 ? (char *)vb_ptr_resolve(lp, wp) : nullptr;
        if (!w || !b) return 0;
        vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(w->windowTitle()), &an);
        int k = an < wp - 1 ? an : wp - 1; memcpy(b, t, (size_t)k); b[k] = 0;
        vb_release(mk);
        return k;
    }
    case WM_NCHITTEST: return 1;                 /* HTCLIENT */
    case WM_SYSCOMMAND: if ((wp & 0xFFF0) == 0xF060 && w) w->send(WM_CLOSE, 0, 0); return 0;   /* SC_CLOSE */
    case WM_SYSKEYDOWN: if (wp == 0x73 && w) w->send(WM_CLOSE, 0, 0); return 0;                  /* Alt+F4 */
    }
    return 0;
}

/* ---------------------------------------------------------------- the queue */
static bool msg_matches(const WinMsg &m, vb_i32 h, vb_i32 lo, vb_i32 hi)
{
    if (h && m.hwnd != h) {
        if (h == -1) { if (m.hwnd) return false; }
        else return false;
    }
    if (lo || hi) return m.msg >= lo && m.msg <= hi;
    return true;
}
static void msg_out(vb_dllarg *a, const WinMsg &m)
{
    unsigned char *d = (unsigned char *)vb_dllarg_ptr(a, 28);
    if (!d) return;
    memcpy(d, &m.hwnd, 4); memcpy(d + 4, &m.msg, 4); memcpy(d + 8, &m.wp, 4); memcpy(d + 12, &m.lp, 4);
    memcpy(d + 16, &m.time, 4); memcpy(d + 20, &m.x, 4); memcpy(d + 24, &m.y, 4);
}
/* the next message for (h, lo, hi): posted ones, then WM_QUIT, then WM_PAINT of a window that needs it */
/* PostMessage to a window that is no window of a class of the program (a form, a control, a window of a class of
   Windows): the event loop dispatches it, but not while the program is in GetMessage / PeekMessage - those find it
   first (wqweto's cAsyncSocket: SyncWaitForEvent takes the messages of its socket with PeekMessage, Phase 36) */
static std::deque<WinMsg> postq;
#ifdef _WIN32
extern "C" int vb_dll_real_depth;               /* (dll.c: inside a procedure of a DLL the program called) */
static vb_i32 postq_peeked;                     /* (when the program last took its messages itself: postq_take) */
#endif
static void postq_run()
{
    if (msgloop_depth > 0) { QTimer::singleShot(5, []() { postq_run(); }); return; }
#ifdef _WIN32
    /* (Phase 59b) not while a procedure of a DLL the program called runs (Qt's events go on inside user32's
       DispatchMessage, ole32's CoWaitForMultipleHandles ...), nor for 2 s after the program took every message itself
       (PeekMessage(.., 0, 0, 0, PM_REMOVE) between its pumps: cWebView2's events posted after one pump wait for the
       next, as in Windows' queue): VB6's messages wait in the queue, for the program's own PeekMessage / GetMessage
       (postq_take) or for its loop afterwards */
    if (vb_dll_real_depth > 0 || (postq_peeked && (vb_i32)(tick_ms() - postq_peeked) < 2000)) {
        QTimer::singleShot(5, []() { postq_run(); });   /* (a program with a message loop of its own: 2 s for it) */
        return;
    }
#endif
    if (postq.empty()) return;
    WinMsg m = postq.front();
    postq.pop_front();
    vb_dllarg l = { VBD_INT, m.lp, 0, 0, 0 };
    vb_i64 r;
    if (!sub_send(m.hwnd, (vb_u32)m.msg, m.wp, &l, &r)) send_message(m.hwnd, (vb_u32)m.msg, m.wp, &l);
}
static void postq_push(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp)
{
    QPoint c = QCursor::pos();
    postq.push_back({ h, (vb_i32)msg, (vb_i32)wp, (vb_i32)lp, tick_ms(), c.x(), c.y() });
    QTimer::singleShot(0, []() { postq_run(); });
}
static bool msg_next(WinMsg *out, vb_i32 h, vb_i32 lo, vb_i32 hi, bool remove)
{
    for (auto q = msgq.begin(); q != msgq.end(); ++q)
        if (msg_matches(*q, h, lo, hi)) { *out = *q; if (remove) msgq.erase(q); return true; }
    for (auto q = postq.begin(); q != postq.end(); ++q)
        if (msg_matches(*q, h, lo, hi)) { *out = *q; if (remove) postq.erase(q); return true; }
    if (quit_posted && (!lo && !hi)) {
        QPoint c = QCursor::pos();
        *out = { 0, WM_QUIT, quit_code, 0, tick_ms(), c.x(), c.y() };
        if (remove) quit_posted = false;
        return true;
    }
    if (!lo && !hi ? true : (WM_PAINT >= lo && WM_PAINT <= hi)) {
        for (auto &e : hwnds) {
            auto *w = dynamic_cast<ApiWnd *>(e.second.data());
            if (!w || w->destroyed || !w->needpaint || !w->isVisible()) continue;
            if (h && h != -1 && w->h != h) continue;
            QPoint c = QCursor::pos();
            *out = { w->h, WM_PAINT, 0, 0, tick_ms(), c.x(), c.y() };
            return true;                        /* (it stays until the window is painted) */
        }
    }
    return false;
}
static vb_i64 u_GetMessageA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 h = (vb_i32)A(&a[1]), lo = (vb_i32)A(&a[2]), hi = (vb_i32)A(&a[3]);
    if (h && h != -1 && !widget_of_hwnd(h)) { vb_setlasterr(1400); return -1; }   /* ERROR_INVALID_WINDOW_HANDLE */
    ensure_app();
    if (monkey_on) monkey_start();              /* the robot: a message loop of the program's own (Sub Main) */
    flush_pending();
    if (rawin_depth > 0) rawin_loops++;
    WinMsg m;
    msgloop_depth++;
    while (!msg_next(&m, h, lo, hi, true)) {
        if (vb_errpend) { msgloop_depth--; return 0; }
        QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents | QEventLoop::AllEvents, 50);
    }
    msgloop_depth--;
    msg_out(&a[0], m);
    return m.msg == WM_QUIT ? 0 : 1;
}
static vb_i64 u_PeekMessageA(vb_i32 argc, vb_dllarg *a)
{
    if (app) { msgloop_depth++; QCoreApplication::processEvents(); msgloop_depth--; }
    if (argc < 5) return 0;
    vb_i32 h = (vb_i32)A(&a[1]), lo = (vb_i32)A(&a[2]), hi = (vb_i32)A(&a[3]), fl = (vb_i32)A(&a[4]);
    WinMsg m;
    if (!msg_next(&m, h, lo, hi, (fl & 1) != 0)) return 0;   /* PM_REMOVE */
    msg_out(&a[0], m);
    return 1;
}
#ifdef _WIN32
/* (Phase 59b) user32's PeekMessage / GetMessage of the program (dll.c vb_postq_take): first the messages it posted to
   its own windows (PostMessage of the forms runtime keeps them here, Windows' queue never has them) - wqweto's
   cWebView2: PostMessage(picHost.hWnd, "cWebView2 Defer Event"), then PeekMessageW(msg, 0, 0, 0, PM_REMOVE) in its
   pump (postq_run leaves them to it while a procedure of a DLL runs). DispatchMessage of one of them
   (vb_postq_dispatch): to its window as postq_run would send it */
static WinMsg postq_given[8];
static int postq_ngiven;
static int postq_take(vb_i32 argc, vb_dllarg *a, int get)
{
    if (argc < 4) return 0;
    vb_i32 h = (vb_i32)A(&a[1]), lo = (vb_i32)A(&a[2]), hi = (vb_i32)A(&a[3]);
    bool remove = get || (argc > 4 && (A(&a[4]) & 1));
    if (remove && !h && !lo && !hi) postq_peeked = tick_ms() ? tick_ms() : 1;   /* (a loop that takes every message) */
    for (auto q = postq.begin(); q != postq.end(); ++q)
        if (msg_matches(*q, h, lo, hi)) {
            WinMsg m = *q;
            if (remove) postq.erase(q);
            msg_out(&a[0], m);
            postq_given[postq_ngiven++ & 7] = m;
            return 1;
        }
    return 0;
}
static int postq_dispatch(vb_i32 argc, vb_dllarg *a, vb_i64 *r)
{
    unsigned char *d = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 28) : nullptr;
    if (!d || !postq_ngiven) return 0;
    vb_i32 h, msg, wp, lp; memcpy(&h, d, 4); memcpy(&msg, d + 4, 4); memcpy(&wp, d + 8, 4); memcpy(&lp, d + 12, 4);
    int n = postq_ngiven < 8 ? postq_ngiven : 8, k;
    for (k = 0; k < n; k++)
        if (postq_given[k].hwnd == h && postq_given[k].msg == msg && postq_given[k].wp == wp && postq_given[k].lp == lp) break;
    if (k == n) return 0;
    postq_given[k].msg = -1;                    /* (once) */
    vb_dllarg l = { VBD_INT, lp, 0, 0, 0 };
    if (!sub_send(h, (vb_u32)msg, wp, &l, r)) *r = h ? send_message(h, (vb_u32)msg, wp, &l) : 0;
    return 1;
}
#endif
static vb_i64 u_TranslateMessage(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *d = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 28) : nullptr;
    if (!d) return 0;
    vb_i32 h, msg, wp, lp; memcpy(&h, d, 4); memcpy(&msg, d + 4, 4); memcpy(&wp, d + 8, 4); memcpy(&lp, d + 12, 4);
    if (msg != WM_KEYDOWN && msg != WM_SYSKEYDOWN) return 0;
    ApiWnd *w = apiwnd(h);
    if (!w || wp <= 0 || wp > 255 || w->keytext[wp].isEmpty()) return 1;
    vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(w->keytext[wp]), &an);
    QPoint c = QCursor::pos();
    for (int i = an - 1; i >= 0; i--)             /* (in front: the next GetMessage gets it) */
        msgq.push_front({ h, msg == WM_SYSKEYDOWN ? WM_SYSCHAR : WM_CHAR, (vb_i32)(unsigned char)t[i], lp, tick_ms(), c.x(), c.y() });
    vb_release(mk);
    return 1;
}
static vb_i64 u_DispatchMessageA(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *d = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 28) : nullptr;
    if (!d) return 0;
    vb_i32 h, msg, wp, lp; memcpy(&h, d, 4); memcpy(&msg, d + 4, 4); memcpy(&wp, d + 8, 4); memcpy(&lp, d + 12, 4);
    if (msg == WM_TIMER && lp && vb_callback_ok(lp)) {   /* a TimerProc */
        vb_i32 args[4] = { h, WM_TIMER, wp, tick_ms() };
        return vb_callback(lp, 4, args);
    }
    ApiWnd *w = apiwnd(h);
    if (!w) {                                   /* (a message of postq: a form, a control, a window of Windows) */
        vb_dllarg l = { VBD_INT, lp, 0, 0, 0 };
        vb_i64 r;
        if (h && sub_send(h, (vb_u32)msg, wp, &l, &r)) return r;
        return h ? send_message(h, (vb_u32)msg, wp, &l) : 0;
    }
    if (msg == WM_PAINT && !w->needpaint) return 0;
    return w->send(msg, wp, lp);
}
static vb_i64 u_PostQuitMessage(vb_i32 argc, vb_dllarg *a) { quit_posted = true; quit_code = argc ? (vb_i32)A(&a[0]) : 0; return 0; }
static vb_i64 u_PostThreadMessageA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    QPoint c = QCursor::pos();
    msgq.push_back({ 0, (vb_i32)A(&a[1]), (vb_i32)A(&a[2]), (vb_i32)A(&a[3]), tick_ms(), c.x(), c.y() });
    return 1;
}
/* SendMessage / PostMessage to a window of a class of the program (the others: winapi_gui.inc's) */
static bool wnd_sendmsg(vb_i32 argc, vb_dllarg *a, vb_i64 *r)
{
    ApiWnd *w = argc >= 4 ? apiwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w) return false;
    *r = w->send((vb_i32)A(&a[1]), (vb_i32)A(&a[2]), (vb_i32)A(&a[3]));
    return true;
}
static bool wnd_postmsg(vb_i32 argc, vb_dllarg *a, vb_i64 *r)
{
    if (argc < 4) return false;
    vb_i32 h = (vb_i32)A(&a[0]);
    ApiWnd *w = apiwnd(h);
    if (!w && h) return false;
    QPoint c = QCursor::pos();
    msgq.push_back({ h, (vb_i32)A(&a[1]), (vb_i32)A(&a[2]), (vb_i32)A(&a[3]), tick_ms(), c.x(), c.y() });
    *r = 1;
    return true;
}

/* ---------------------------------------------------------------- painting */
static vb_i64 u_BeginPaint(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 h0 = argc ? (vb_i32)A(&a[0]) : 0;
    ApiWnd *w = apiwnd(h0);
    if (!w) return 0;
    unsigned char *ps = argc > 1 ? (unsigned char *)vb_dllarg_ptr(&a[1], 64) : nullptr;
    if (w->erase) {                             /* WM_ERASEBKGND (DefWindowProc: the class's brush) */
        w->erase = false;
        w->erasefail = w->send(WM_ERASEBKGND, w->h, 0) == 0;
        if (!(w = apiwnd(h0))) return 0;
    }
    bool erased = !w->erasefail;
    w->erasefail = false;
    w->needpaint = false;
    if (ps) {
        vb_i32 v[6] = { w->h, erased ? 0 : 1, 0, 0, w->width(), w->height() };   /* hdc, fErase, rcPaint */
        memcpy(ps, v, sizeof v);
    }
    return w->h;
}
static vb_i64 u_EndPaint(vb_i32 argc, vb_dllarg *a)
{
    ApiWnd *w = argc ? apiwnd((vb_i32)A(&a[0])) : nullptr;
    if (w) w->update();
    return 1;
}
static void wnd_inval(ApiWnd *w, bool erase)
{
    w->needpaint = true;
    if (erase) w->erase = true;
    if (w->style & 0x02000000) return;          /* WS_CLIPCHILDREN: the children keep theirs */
    for (QWidget *c : w->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly))
        if (auto *k = dynamic_cast<ApiWnd *>(c)) if (!k->destroyed && !k->isHidden()) wnd_inval(k, erase);
}
static bool wnd_invalidate(vb_i32 h, bool erase)
{
    ApiWnd *w = apiwnd(h);
    if (!w) return false;
    wnd_inval(w, erase);
    return true;
}
/* UpdateWindow: WM_PAINT of the window at once, then of its children that wait for one (Windows' order) */
static void wnd_upd(ApiWnd *w)
{
    QPointer<ApiWnd> keep(w);
    if (w->needpaint && w->isVisible() && !w->destroyed) w->send(WM_PAINT, 0, 0);
    if (!keep) return;
    QList<QPointer<ApiWnd>> kids;
    for (QWidget *c : w->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly))
        if (auto *k = dynamic_cast<ApiWnd *>(c)) kids << k;
    for (auto &k : kids) if (k && !k->destroyed) wnd_upd(k);
}
static bool wnd_update(vb_i32 h)
{
    ApiWnd *w = apiwnd(h);
    if (!w) return false;
    wnd_upd(w);
    return true;
}

/* ---------------------------------------------------------------- other procedures for these windows */
static vb_i64 u_EnumThreadWindows(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i64 proc = A(&a[1]);
    vb_i32 lp = argc > 2 ? (vb_i32)A(&a[2]) : 0;
    if (!vb_callback_fn(proc)) return 0;
    std::vector<vb_i32> hs;
    for (vbobj f : loaded_forms) if (fstate(f)->w) hs.push_back(hwnd_of(fstate(f)->w));
    for (auto &e : hwnds) if (auto *w = dynamic_cast<ApiWnd *>(e.second.data())) if (!w->destroyed && w->isWindow()) hs.push_back(w->h);
    for (vb_i32 h : hs) {
        vb_i32 args[2] = { h, lp };
        if (!vb_callback(proc, 2, args) || vb_errpend) break;
    }
    return 1;
}
static bool wnd_getlong(vb_i32 h, int idx, vb_i64 *r)
{
    ApiWnd *w = apiwnd(h);
    if (!w) return false;
    switch (idx) {
    case -4: *r = (vb_i32)w->proc; return true;                 /* GWL_WNDPROC */
    case -16: *r = w->style; return true;
    case -20: *r = w->exstyle; return true;
    case -21: *r = w->userdata; return true;                    /* GWL_USERDATA */
    case -12: *r = w->id; return true;                          /* GWL_ID */
    case -6: { auto it = wclasses.find(w->cls.toLower()); *r = it == wclasses.end() ? 0 : it->second.hinst; return true; }
    }
    if (idx >= 0) { auto it = w->extra.find(idx); *r = it == w->extra.end() ? 0 : it->second; return true; }
    *r = 0;
    return true;
}
static bool wnd_setlong(vb_i32 h, int idx, vb_i32 v, vb_i64 *r)
{
    ApiWnd *w = apiwnd(h);
    if (!w) return false;
    wnd_getlong(h, idx, r);
    switch (idx) {
    case -4: w->proc = v; break;
    case -16: w->style = v; break;
    case -20: w->exstyle = v; break;
    case -21: w->userdata = v; break;
    case -12: w->id = v; break;
    default: if (idx >= 0) w->extra[idx] = v;
    }
    return true;
}
/* SetTimer: in a loop of GetMessage / PeekMessage the timer posts WM_TIMER (DispatchMessage calls the TimerProc
   or the window's procedure); elsewhere (the forms' own loop) the procedure is called at once */
static bool timer_fire(vb_i32 hwnd, vb_i32 id, vb_i64 proc)
{
    ApiWnd *w = apiwnd(hwnd);
    if (msgloop_depth <= 0 && proc) return false;
    for (auto &q : msgq) if (q.msg == WM_TIMER && q.hwnd == hwnd && q.wp == id) return true;   /* (one at a time) */
    if (msgloop_depth <= 0 && w) { w->send(WM_TIMER, id, 0); return true; }
    QPoint c = QCursor::pos();
    msgq.push_back({ hwnd, WM_TIMER, id, (vb_i32)proc, tick_ms(), c.x(), c.y() });
    return true;
}
static QString wnd_class(ApiWnd *w) { return w->cls; }
static void wnd_tops(std::vector<vb_i32> &hs)
{
    for (auto &e : hwnds) if (auto *w = dynamic_cast<ApiWnd *>(e.second.data())) if (!w->destroyed && w->isWindow()) hs.push_back(w->h);
}
static bool timer_window(vb_i32 hwnd) { return apiwnd(hwnd) != nullptr; }
static void timer_unqueue(vb_i32 hwnd, vb_i32 id)    /* KillTimer: its WM_TIMER that waits in the queue too */
{
    for (auto q = msgq.begin(); q != msgq.end();) if (q->msg == WM_TIMER && q->wp == id && (!hwnd || q->hwnd == hwnd)) q = msgq.erase(q); else ++q;
}
/* CallWindowProc(lpPrevWndFunc, hWnd, Msg, wParam, lParam): the procedure before SetWindowLong(GWL_WNDPROC) */
static vb_i64 u_CallWindowProcA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 0;
    vb_i64 proc = A(&a[0]);
    vb_i32 args[4] = { (vb_i32)A(&a[1]), (vb_i32)A(&a[2]), (vb_i32)A(&a[3]), (vb_i32)A(&a[4]) };
    { vb_i64 r; if (sub_callorig(proc, args[0], (vb_u32)args[1], A(&a[3]), A(&a[4]), &r)) return r; }   /* a form / control */
    if (vb_callback_ok(proc)) return vb_callback(proc, 4, args);   /* (AddressOf; a thunk: CallInterface's too) */
    if (apiwnd(args[0])) {                      /* (a procedure of no program: DefWindowProc's) */
        vb_dllarg d[4];
        for (int i = 0; i < 4; i++) { d[i] = a[i + 1]; d[i].kind = VBD_INT; d[i].i = args[i]; }
        return u_DefWindowProcA(4, d);
    }
    return 0;
}
static vb_i32 wnd_parent(ApiWnd *w) { return w->parent_h && widget_of_hwnd(w->parent_h) ? w->parent_h : 0; }
