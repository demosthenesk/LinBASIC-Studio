/* otherwnd.inc - the windows of other programs (Phase 38), part of winapi_gui.inc.
 * FindWindow, EnumWindows, GetWindow, GetForegroundWindow, WindowFromPoint and AppActivate see the top-level windows of
 * other programs too, and the procedures of user32 that take a window work on them.
 * - Linux, X11: the windows of the window manager's list (_NET_CLIENT_LIST_STACKING of EWMH), with their title
 *   (_NET_WM_NAME), class (WM_CLASS), process (_NET_WM_PID), place and state; they are changed as a pager changes them
 *   (_NET_ACTIVE_WINDOW, _NET_WM_STATE, _NET_MOVERESIZE_WINDOW, _NET_CLOSE_WINDOW). libX11 is opened with dlopen when a
 *   program first asks: nothing of X11 is needed to build or run a program, and on Wayland (Qt not on xcb) only the
 *   program's own windows are found, as before. A window of another program has a number of its own (0x70000010 ...).
 *   What cannot be done - a message with data sent to it, its child windows, DestroyWindow - answers as Windows does
 *   for a window that does not respond or refuses (README: "Windows of other programs").
 * - Windows: their real windows (user32: FindWindow, EnumWindows ...); the procedures that take a window already go to
 *   user32 for a window that is not the program's (dll.c vb_hwnd_foreign).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#ifdef _WIN32
/* (realdc.inc) */
static vb_i32 win_find_top(const QString &cls, const QString &title);
static void win_tops(std::vector<vb_i32> &hs);
static vb_i32 win_foreground(void);
static vb_i32 win_at(int x, int y);
static vb_i32 win_getwindow(vb_i32 h, int cmd);
static QString win_title(vb_i32 h);
static vb_i32 win_pid(vb_i32 h);
static void win_activate(vb_i32 h);
static bool ow_ok(void) { return true; }
static void ow_tops(std::vector<vb_i32> &hs) { win_tops(hs); }
static QString ow_title(vb_i32 h) { return win_title(h); }
static vb_i32 ow_pid(vb_i32 h) { return win_pid(h); }
static void ow_activate(vb_i32 h) { win_activate(h); }
#else
#include <dlfcn.h>
#include <unistd.h>

namespace xw {
/* the few types of Xlib used here (its headers are not included: their macros - None, Bool, KeyPress ... - are
   names of Qt) */
typedef struct _XDisplay Display;
typedef unsigned long XID;
typedef XID Window;
typedef unsigned long Atom;
struct XErrorEvent { int type; Display *display; XID resourceid; unsigned long serial; unsigned char error_code, request_code, minor_code; };
struct XClientMessageEvent { int type; unsigned long serial; int send_event; Display *display; Window window; Atom message_type;
                             int format; union { char b[20]; short s[10]; long l[5]; } data; };
union XEvent { int type; XClientMessageEvent xclient; long pad[24]; };
typedef int (*ErrH)(Display *, XErrorEvent *);

static struct {
    bool tried = false, ok = false;
    Display *d = nullptr;
    Window root = 0;
    Display *(*OpenDisplay)(const char *);
    Window (*DefaultRootWindow)(Display *);
    int (*DefaultScreen)(Display *);
    Atom (*InternAtom)(Display *, const char *, int);
    int (*GetWindowProperty)(Display *, Window, Atom, long, long, int, Atom, Atom *, int *, unsigned long *, unsigned long *,
                             unsigned char **);
    int (*Free)(void *);
    int (*GetGeometry)(Display *, Window, Window *, int *, int *, unsigned *, unsigned *, unsigned *, unsigned *);
    int (*TranslateCoordinates)(Display *, Window, Window, int, int, int *, int *, Window *);
    int (*SendEvent)(Display *, Window, int, long, XEvent *);
    int (*Flush)(Display *);
    int (*Sync)(Display *, int);
    ErrH (*SetErrorHandler)(ErrH);
    int (*MapWindow)(Display *, Window);
    int (*WithdrawWindow)(Display *, Window, int);
    int (*IconifyWindow)(Display *, Window, int);
    int (*ChangeProperty)(Display *, Window, Atom, Atom, int, int, const unsigned char *, int);
} X;
static int err;
static int on_error(Display *, XErrorEvent *e) { err = e->error_code ? e->error_code : 1; return 0; }
/* an error of the server (a window that is gone: BadWindow) for the calls between trap and untrap, not Qt's */
struct Trap {
    ErrH old;
    Trap() { err = 0; old = X.SetErrorHandler(on_error); }
    ~Trap() { X.Sync(X.d, 0); X.SetErrorHandler(old); }
};

static bool open_x(void)
{
    if (X.tried) return X.ok;
    X.tried = true;
    if (!qApp || QGuiApplication::platformName() != QLatin1String("xcb")) return false;   /* (Wayland, offscreen) */
    void *h = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
    if (!h) h = dlopen("libX11.so", RTLD_NOW | RTLD_LOCAL);
    if (!h) return false;
    bool all = true;
#define XSYM(n) do { *(void **)&X.n = dlsym(h, "X" #n); if (!X.n) all = false; } while (0)
    XSYM(OpenDisplay); XSYM(DefaultRootWindow); XSYM(DefaultScreen); XSYM(InternAtom); XSYM(GetWindowProperty); XSYM(Free);
    XSYM(GetGeometry); XSYM(TranslateCoordinates); XSYM(SendEvent); XSYM(Flush); XSYM(Sync); XSYM(SetErrorHandler);
    XSYM(MapWindow); XSYM(WithdrawWindow); XSYM(IconifyWindow); XSYM(ChangeProperty);
#undef XSYM
    if (!all) return false;
    X.d = X.OpenDisplay(nullptr);
    if (!X.d) return false;
    X.root = X.DefaultRootWindow(X.d);
    return X.ok = true;
}
static Atom atom(const char *n)
{
    static std::map<std::string, Atom> c;
    auto it = c.find(n);
    if (it != c.end()) return it->second;
    return c[n] = X.InternAtom(X.d, n, 0);
}
/* a property: its items (format 32: longs) or bytes; false if it is not there */
static bool prop(Window w, const char *name, Atom type, std::vector<unsigned long> *longs, QByteArray *bytes, Atom *got = nullptr)
{
    Atom t = 0; int fmt = 0; unsigned long n = 0, after = 0; unsigned char *data = nullptr;
    Trap tr;
    if (X.GetWindowProperty(X.d, w, atom(name), 0, 1 << 20, 0, type, &t, &fmt, &n, &after, &data) != 0 || err || !t) {
        if (data) X.Free(data);
        return false;
    }
    if (got) *got = t;
    if (longs) { longs->clear(); if (fmt == 32) for (unsigned long i = 0; i < n; i++) longs->push_back(((unsigned long *)data)[i]); }
    if (bytes) *bytes = fmt == 8 ? QByteArray((const char *)data, (int)n) : QByteArray();
    if (data) X.Free(data);
    return true;
}
static const Atom AnyType = 0, XA_CARDINAL = 6, XA_WINDOW = 33, XA_STRING = 31, XA_WM_NAME = 39;

/* the numbers of the windows: one of its own for each window of X */
static std::map<Window, vb_i32> num;
static std::map<vb_i32, Window> win;
static vb_i32 hwnd(Window w)
{
    auto it = num.find(w);
    if (it != num.end()) return it->second;
    static vb_i32 next = 0x70000010;
    vb_i32 h = next; next += 4;
    num[w] = h; win[h] = w;
    return h;
}
static Window xwin(vb_i32 h)
{
    if (!X.ok) return 0;
    auto it = win.find(h);
    return it == win.end() ? 0 : it->second;
}
static long pid(Window w)
{
    std::vector<unsigned long> v;
    return prop(w, "_NET_WM_PID", XA_CARDINAL, &v, nullptr) && !v.empty() ? (long)v[0] : 0;
}
/* the windows of the window manager's list, the top one first; not the program's own */
static void clients(std::vector<Window> &out)
{
    out.clear();
    if (!open_x()) return;
    std::vector<unsigned long> v;
    bool stack = prop(X.root, "_NET_CLIENT_LIST_STACKING", XA_WINDOW, &v, nullptr);
    if (!stack) prop(X.root, "_NET_CLIENT_LIST", XA_WINDOW, &v, nullptr);
    long me = (long)getpid();
    for (size_t i = 0; i < v.size(); i++) {
        Window w = stack ? v[v.size() - 1 - i] : v[i];
        if (pid(w) != me) out.push_back(w);
    }
}
static bool alive(Window w)
{
    Window r; int x, y; unsigned cw, ch, b, d;
    Trap tr;
    int ok = X.GetGeometry(X.d, w, &r, &x, &y, &cw, &ch, &b, &d);
    X.Sync(X.d, 0);
    return ok && !err;
}
static QString title(Window w)
{
    QByteArray b;
    if (prop(w, "_NET_WM_NAME", atom("UTF8_STRING"), nullptr, &b)) return QString::fromUtf8(b);
    Atom t = 0;
    if (prop(w, "WM_NAME", AnyType, nullptr, &b, &t))
        return t == atom("UTF8_STRING") || t == atom("COMPOUND_TEXT") ? QString::fromUtf8(b) : QString::fromLatin1(b);
    return QString();
}
/* WM_CLASS: the instance and the class ("xterm", "XTerm") */
static void wclass(Window w, QString *inst, QString *cls)
{
    QByteArray b;
    *inst = QString(); *cls = QString();
    if (!prop(w, "WM_CLASS", XA_STRING, nullptr, &b)) return;
    QList<QByteArray> p = b.split('\0');
    if (p.size() > 0) *inst = QString::fromLatin1(p[0]);
    if (p.size() > 1) *cls = QString::fromLatin1(p[1]);
}
/* WM_STATE of ICCCM: 0 withdrawn, 1 normal, 3 iconic; -1 none */
static int wmstate(Window w)
{
    std::vector<unsigned long> v;
    return prop(w, "WM_STATE", atom("WM_STATE"), &v, nullptr) && !v.empty() ? (int)v[0] : -1;
}
static bool has_state(Window w, const char *s)
{
    std::vector<unsigned long> v;
    if (!prop(w, "_NET_WM_STATE", 4 /* XA_ATOM */, &v, nullptr)) return false;
    Atom a = atom(s);
    for (unsigned long x : v) if (x == a) return true;
    return false;
}
static bool iconic(Window w) { return wmstate(w) == 3 || has_state(w, "_NET_WM_STATE_HIDDEN"); }
static bool zoomed(Window w) { return has_state(w, "_NET_WM_STATE_MAXIMIZED_VERT") && has_state(w, "_NET_WM_STATE_MAXIMIZED_HORZ"); }
static bool visible(Window w) { int s = wmstate(w); return s < 0 ? alive(w) : s != 0; }
/* the frame of the window manager around it: left, right, top, bottom */
static void frame(Window w, int f[4])
{
    std::vector<unsigned long> v;
    f[0] = f[1] = f[2] = f[3] = 0;
    if (prop(w, "_NET_FRAME_EXTENTS", XA_CARDINAL, &v, nullptr) && v.size() >= 4)
        for (int i = 0; i < 4; i++) f[i] = (int)v[i];
}
/* GetWindowRect: the frame's place on the screen; GetClientRect: the window's own size */
static bool rect(Window w, int r[4], bool client)
{
    Window rt, ch; int x, y, ax = 0, ay = 0; unsigned cw, chh, b, d;
    Trap tr;
    if (!X.GetGeometry(X.d, w, &rt, &x, &y, &cw, &chh, &b, &d)) return false;
    X.Sync(X.d, 0);
    if (err) return false;
    if (client) { r[0] = 0; r[1] = 0; r[2] = (int)cw; r[3] = (int)chh; return true; }
    X.TranslateCoordinates(X.d, w, X.root, 0, 0, &ax, &ay, &ch);
    int f[4]; frame(w, f);
    r[0] = ax - f[0]; r[1] = ay - f[2]; r[2] = ax + (int)cw + f[1]; r[3] = ay + (int)chh + f[3];
    return true;
}
/* a message of EWMH to the window manager, as a pager sends it (source 2) */
static void wm_msg(Window w, const char *type, long l0, long l1 = 0, long l2 = 0, long l3 = 0, long l4 = 0)
{
    XEvent e;
    memset(&e, 0, sizeof e);
    e.xclient.type = 33;                        /* ClientMessage */
    e.xclient.send_event = 1;
    e.xclient.display = X.d;
    e.xclient.window = w;
    e.xclient.message_type = atom(type);
    e.xclient.format = 32;
    e.xclient.data.l[0] = l0; e.xclient.data.l[1] = l1; e.xclient.data.l[2] = l2; e.xclient.data.l[3] = l3; e.xclient.data.l[4] = l4;
    Trap tr;
    X.SendEvent(X.d, X.root, 0, (1L << 20) | (1L << 19), &e);   /* SubstructureRedirect | SubstructureNotify */
}
static void state(Window w, int how, const char *a1, const char *a2 = nullptr)   /* how: 0 remove, 1 add */
{
    wm_msg(w, "_NET_WM_STATE", how, (long)atom(a1), a2 ? (long)atom(a2) : 0, 2);
}
static void map_if_withdrawn(Window w)
{
    int s = wmstate(w);
    if (s == 0 || s == -1) { Trap tr; X.MapWindow(X.d, w); }
}
static void activate(Window w)
{
    map_if_withdrawn(w);
    wm_msg(w, "_NET_ACTIVE_WINDOW", 2, 0, 0);
    X.Flush(X.d);
}
static void iconify(Window w)
{
    map_if_withdrawn(w);
    Trap tr;
    X.IconifyWindow(X.d, w, X.DefaultScreen(X.d));
}
static void close_window(Window w) { wm_msg(w, "_NET_CLOSE_WINDOW", 0, 2); X.Flush(X.d); }
/* MoveWindow / SetWindowPos: the frame's place and outer size, as Windows takes them (NorthWest gravity: x, y are the
   frame's corner) */
static void moveresize(Window w, int x, int y, int cx, int cy, bool move, bool size)
{
    int f[4]; frame(w, f);
    long fl = 1 | (2L << 12);                   /* NorthWestGravity, from a pager */
    if (move) fl |= (1 << 8) | (1 << 9);
    if (size) fl |= (1 << 10) | (1 << 11);
    wm_msg(w, "_NET_MOVERESIZE_WINDOW", fl, x, y, std::max(1, cx - f[0] - f[1]), std::max(1, cy - f[2] - f[3]));
    X.Flush(X.d);
}
static void restack(Window w, bool top) { wm_msg(w, "_NET_RESTACK_WINDOW", 2, 0, top ? 0 : 1); X.Flush(X.d); }
static void settitle(Window w, const QString &t)
{
    QByteArray u = t.toUtf8(), l = t.toLatin1();
    Trap tr;
    X.ChangeProperty(X.d, w, atom("_NET_WM_NAME"), atom("UTF8_STRING"), 8, 0, (const unsigned char *)u.constData(), u.size());
    X.ChangeProperty(X.d, w, XA_WM_NAME, XA_STRING, 8, 0, (const unsigned char *)l.constData(), l.size());
}
static Window active(void)
{
    std::vector<unsigned long> v;
    return open_x() && prop(X.root, "_NET_ACTIVE_WINDOW", XA_WINDOW, &v, nullptr) && !v.empty() ? (Window)v[0] : 0;
}
}   /* namespace xw */

static bool ow_ok(void) { return xw::open_x(); }
static void ow_tops(std::vector<vb_i32> &hs)
{
    std::vector<xw::Window> c;
    xw::clients(c);
    for (xw::Window w : c) hs.push_back(xw::hwnd(w));
}
static QString ow_title(vb_i32 h) { xw::Window w = xw::xwin(h); return w ? xw::title(w) : QString(); }
static vb_i32 ow_pid(vb_i32 h) { xw::Window w = xw::xwin(h); return w ? (vb_i32)xw::pid(w) : 0; }
static void ow_activate(vb_i32 h) { if (xw::Window w = xw::xwin(h)) xw::activate(w); }

/* the window of another program a procedure got as its first argument (a number of one found before) */
static xw::Window xarg(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1 || !xw::X.ok) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    return widget_of_hwnd(h) ? 0 : xw::xwin(h);
}
static vb_i64 x_GetWindowTextA(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) return argc >= 3 ? put_astr(&a[1], A(&a[2]), xw::title(w)) : 0;
    return u_GetWindowTextA(argc, a);
}
static vb_i64 x_GetWindowTextLengthA(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) return xw::title(w).size();
    return u_GetWindowTextLengthA(argc, a);
}
static vb_i64 x_SetWindowTextA(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) { if (argc < 2) return 0; xw::settitle(w, astr(&a[1])); return 1; }
    return u_SetWindowTextA(argc, a);
}
static vb_i64 x_GetClassNameA(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) {
        if (argc < 3) return 0;
        QString inst, cls;
        xw::wclass(w, &inst, &cls);
        return put_astr(&a[1], A(&a[2]), cls.isEmpty() ? inst : cls);
    }
    return u_GetClassNameA(argc, a);
}
static vb_i64 x_IsWindow(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) return xw::alive(w) ? 1 : 0;
    return u_IsWindow(argc, a);
}
static vb_i64 x_IsWindowVisible(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) return xw::visible(w) ? 1 : 0;
    return u_IsWindowVisible(argc, a);
}
static vb_i64 x_IsWindowEnabled(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) return xw::alive(w) ? 1 : 0;
    return u_IsWindowEnabled(argc, a);
}
static vb_i64 x_IsIconic(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) return xw::iconic(w) ? 1 : 0;
    return u_IsIconic(argc, a);
}
static vb_i64 x_IsZoomed(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) return xw::zoomed(w) ? 1 : 0;
    return u_IsZoomed(argc, a);
}
static vb_i64 x_ShowWindow(vb_i32 argc, vb_dllarg *a)
{
    xw::Window w = xarg(argc, a);
    if (!w) return u_ShowWindow(argc, a);
    bool was = xw::visible(w);
    switch (argc > 1 ? (int)A(&a[1]) : 1) {
    case 0: { xw::Trap tr; xw::X.WithdrawWindow(xw::X.d, w, xw::X.DefaultScreen(xw::X.d)); } break;   /* SW_HIDE */
    case 2: case 6: case 7: case 11: xw::iconify(w); break;                          /* SW_(SHOW)MINIMIZE(D) ... */
    case 3: xw::map_if_withdrawn(w); xw::state(w, 1, "_NET_WM_STATE_MAXIMIZED_VERT", "_NET_WM_STATE_MAXIMIZED_HORZ");
            xw::activate(w); break;                                                  /* SW_MAXIMIZE */
    case 4: case 8: xw::map_if_withdrawn(w); break;                                  /* SW_SHOWNOACTIVATE, SW_SHOWNA */
    case 5: xw::map_if_withdrawn(w); if (!xw::iconic(w)) xw::activate(w); break;     /* SW_SHOW */
    default:                                                                         /* SW_SHOWNORMAL, SW_RESTORE */
        xw::state(w, 0, "_NET_WM_STATE_MAXIMIZED_VERT", "_NET_WM_STATE_MAXIMIZED_HORZ");
        xw::activate(w);
        break;
    }
    xw::X.Flush(xw::X.d);
    return was ? 1 : 0;
}
static vb_i64 x_MoveWindow(vb_i32 argc, vb_dllarg *a)
{
    xw::Window w = xarg(argc, a);
    if (!w) return u_MoveWindow(argc, a);
    if (argc < 5) return 0;
    xw::moveresize(w, (int)A(&a[1]), (int)A(&a[2]), (int)A(&a[3]), (int)A(&a[4]), true, true);
    return 1;
}
static vb_i64 x_SetWindowPos(vb_i32 argc, vb_dllarg *a)
{
    xw::Window w = xarg(argc, a);
    if (!w) return u_SetWindowPos(argc, a);
    if (argc < 7) return 0;
    vb_i64 after = A(&a[1]);
    int fl = (int)A(&a[6]);
    if (fl & 0x80) { xw::Trap tr; xw::X.WithdrawWindow(xw::X.d, w, xw::X.DefaultScreen(xw::X.d)); return 1; }   /* SWP_HIDEWINDOW */
    if (fl & 0x40) xw::map_if_withdrawn(w);                                          /* SWP_SHOWWINDOW */
    if (!(fl & 3)) xw::moveresize(w, (int)A(&a[2]), (int)A(&a[3]), (int)A(&a[4]), (int)A(&a[5]), !(fl & 2), !(fl & 1));
    else if (!(fl & 2) || !(fl & 1)) {
        int r[4];
        if (xw::rect(w, r, false))
            xw::moveresize(w, fl & 2 ? r[0] : (int)A(&a[2]), fl & 2 ? r[1] : (int)A(&a[3]),
                           fl & 1 ? r[2] - r[0] : (int)A(&a[4]), fl & 1 ? r[3] - r[1] : (int)A(&a[5]), !(fl & 2), !(fl & 1));
    }
    if (!(fl & 4)) {                                                                 /* SWP_NOZORDER */
        if (after == -1) xw::state(w, 1, "_NET_WM_STATE_ABOVE");                     /* HWND_TOPMOST */
        else if (after == -2) xw::state(w, 0, "_NET_WM_STATE_ABOVE");                /* HWND_NOTOPMOST */
        else if (after == 0) xw::restack(w, true);                                   /* HWND_TOP */
        else if (after == 1) xw::restack(w, false);                                  /* HWND_BOTTOM */
    }
    if (!(fl & 0x10) && (fl & 0x40)) xw::activate(w);                                /* (not SWP_NOACTIVATE) */
    xw::X.Flush(xw::X.d);
    return 1;
}
static vb_i64 x_SetForegroundWindow(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) { xw::activate(w); return 1; }
    return u_BringWindowToTop(argc, a);
}
static vb_i64 x_SetFocus(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) { vb_i64 old = u_GetFocus(0, nullptr); xw::activate(w); return old; }
    return u_SetFocus(argc, a);
}
static vb_i64 x_CloseWindow(vb_i32 argc, vb_dllarg *a)                               /* (CloseWindow minimizes) */
{
    if (xw::Window w = xarg(argc, a)) { xw::iconify(w); xw::X.Flush(xw::X.d); return 1; }
    return u_CloseWindow(argc, a);
}
static vb_i64 x_FlashWindow(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) { xw::state(w, 1, "_NET_WM_STATE_DEMANDS_ATTENTION"); xw::X.Flush(xw::X.d); return 0; }
    return u_FlashWindow(argc, a);
}
static vb_i64 x_DestroyWindow(vb_i32 argc, vb_dllarg *a)                             /* (a window of another thread) */
{
    if (xarg(argc, a)) { vb_setlasterr(5); return 0; }                               /* ERROR_ACCESS_DENIED */
    return u_DestroyWindow(argc, a);
}
static vb_i64 x_EnableWindow(vb_i32 argc, vb_dllarg *a)
{
    if (xarg(argc, a)) return 0;
    return u_EnableWindow(argc, a);
}
static vb_i64 x_SetParent(vb_i32 argc, vb_dllarg *a)
{
    if (xarg(argc, a)) { vb_setlasterr(5); return 0; }
    return u_SetParent(argc, a);
}
static vb_i64 x_GetParent(vb_i32 argc, vb_dllarg *a)
{
    if (xarg(argc, a)) return 0;                                                     /* (a top-level window) */
    return u_GetParent(argc, a);
}
static vb_i64 x_GetAncestor(vb_i32 argc, vb_dllarg *a)
{
    if (xarg(argc, a)) return argc > 1 && A(&a[1]) == 1 ? DESKTOP : A(&a[0]);        /* GA_PARENT: the desktop */
    return u_GetAncestor(argc, a);
}
static vb_i64 x_GetWindowRect(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) {
        vb_i32 *r = argc >= 2 ? (vb_i32 *)vb_dllarg_ptr(&a[1], 16) : nullptr;
        int v[4];
        if (!r || !xw::rect(w, v, false)) return 0;
        for (int i = 0; i < 4; i++) r[i] = v[i];
        return 1;
    }
    return u_GetWindowRect(argc, a);
}
static vb_i64 x_GetClientRect(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) {
        vb_i32 *r = argc >= 2 ? (vb_i32 *)vb_dllarg_ptr(&a[1], 16) : nullptr;
        int v[4];
        if (!r || !xw::rect(w, v, true)) return 0;
        for (int i = 0; i < 4; i++) r[i] = v[i];
        return 1;
    }
    return u_GetClientRect(argc, a);
}
static vb_i64 x_GetWindowThreadProcessId(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) {
        vb_i32 p = (vb_i32)xw::pid(w);
        if (argc > 1 && a[1].kind == VBD_PTR) { vb_i32 *pp = (vb_i32 *)vb_dllarg_ptr(&a[1], 4); if (pp) *pp = p; }
        return p;                                                                    /* (its main thread: the process) */
    }
    return u_GetWindowThreadProcessId(argc, a);
}
static vb_i32 foreign_style(xw::Window w)
{
    vb_i32 s = 0x00CF0000;                                                           /* WS_OVERLAPPEDWINDOW */
    if (xw::visible(w)) s |= 0x10000000;                                             /* WS_VISIBLE */
    if (xw::iconic(w)) s |= 0x20000000;                                              /* WS_MINIMIZE */
    if (xw::zoomed(w)) s |= 0x01000000;                                              /* WS_MAXIMIZE */
    return s;
}
static vb_i64 x_GetWindowLongA(vb_i32 argc, vb_dllarg *a)
{
    if (xw::Window w = xarg(argc, a)) {
        int idx = argc > 1 ? (int)A(&a[1]) : 0;
        if (idx == -16) return foreign_style(w);                                     /* GWL_STYLE */
        if (idx == -20) return xw::has_state(w, "_NET_WM_STATE_ABOVE") ? 0x00000108 : 0x00000100;   /* WS_EX_(TOPMOST|)WINDOWEDGE */
        return 0;
    }
    return u_GetWindowLongA(argc, a);
}
static vb_i64 x_SetWindowLongA(vb_i32 argc, vb_dllarg *a)
{
    if (xarg(argc, a)) { vb_setlasterr(5); return 0; }
    return u_SetWindowLongA(argc, a);
}
/* the messages that a window of another program answers here; false for the others */
static bool foreign_msg(xw::Window w, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa, bool wide, vb_i64 *r)
{
    *r = 0;
    switch (msg) {
    case 0x0000: return true;                                                        /* WM_NULL */
    case 0x000D: {                                                                   /* WM_GETTEXT */
        QString t = xw::title(w);
        if (!lpa || wp <= 0) return true;
        if (wide) {
            vb_wchar *b = (vb_wchar *)vb_dllarg_ptr(lpa, wp * 2);
            if (!b) return true;
            wstr_put(b, (int)wp, t);
            *r = std::min<vb_i64>(t.size(), wp - 1);
            return true;
        }
        if (vb_dllarg_str(lpa)) { *r = put_astr(lpa, wp, t); return true; }
        char *b = (char *)vb_dllarg_ptr(lpa, wp);
        if (!b) return true;
        QByteArray s = t.toLocal8Bit();
        int k = std::min<int>(s.size(), (int)wp - 1);
        memcpy(b, s.constData(), (size_t)k); b[k] = 0;
        *r = k;
        return true;
    }
    case 0x000E: *r = xw::title(w).size(); return true;                              /* WM_GETTEXTLENGTH */
    case 0x000C:                                                                     /* WM_SETTEXT */
        if (lpa) xw::settitle(w, wide ? wstr_arg(lpa) : astr(lpa));
        *r = 1;
        return true;
    case 0x0010: xw::close_window(w); return true;                                          /* WM_CLOSE */
    case 0x0112:                                                                     /* WM_SYSCOMMAND */
        switch ((int)(wp & 0xFFF0)) {
        case 0xF060: xw::close_window(w); break;                                            /* SC_CLOSE */
        case 0xF020: xw::iconify(w); break;                                          /* SC_MINIMIZE */
        case 0xF030: xw::state(w, 1, "_NET_WM_STATE_MAXIMIZED_VERT", "_NET_WM_STATE_MAXIMIZED_HORZ"); break;
        case 0xF120:                                                                 /* SC_RESTORE */
            xw::state(w, 0, "_NET_WM_STATE_MAXIMIZED_VERT", "_NET_WM_STATE_MAXIMIZED_HORZ"); xw::activate(w); break;
        default: return false;
        }
        xw::X.Flush(xw::X.d);
        return true;
    }
    return false;
}
static vb_i64 x_SendMessageA(vb_i32 argc, vb_dllarg *a)
{
    xw::Window w = xarg(argc, a);
    if (!w) return u_SendMessageA(argc, a);
    vb_i64 r;
    foreign_msg(w, argc > 1 ? (vb_u32)A(&a[1]) : 0, argc > 2 ? A(&a[2]) : 0, argc > 3 ? &a[3] : nullptr, false, &r);
    return r;                                                                        /* (the others: 0, no answer) */
}
static vb_i64 x_SendMessageW(vb_i32 argc, vb_dllarg *a)
{
    xw::Window w = xarg(argc, a);
    if (!w) return u_SendMessageW(argc, a);
    vb_i64 r;
    foreign_msg(w, argc > 1 ? (vb_u32)A(&a[1]) : 0, argc > 2 ? A(&a[2]) : 0, argc > 3 ? &a[3] : nullptr, true, &r);
    return r;
}
/* SendMessageTimeout(hWnd, Msg, wParam, lParam, fuFlags, uTimeout, lpdwResult): a message it does not answer here is
   one of a window that does not respond - 0, ERROR_TIMEOUT */
static vb_i64 sendtimeout(vb_i32 argc, vb_dllarg *a, bool wide)
{
    xw::Window w = xarg(argc, a);
    if (!w) return wide ? u_SendMessageW(argc, a) : u_SendMessageA(argc, a);
    vb_i64 r;
    if (!foreign_msg(w, argc > 1 ? (vb_u32)A(&a[1]) : 0, argc > 2 ? A(&a[2]) : 0, argc > 3 ? &a[3] : nullptr, wide, &r)) {
        vb_setlasterr(1460);
        return 0;
    }
    if (argc > 6 && a[6].kind == VBD_PTR) { vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[6], 4); if (p) *p = (vb_i32)r; }
    return 1;
}
static vb_i64 x_SendMessageTimeoutA(vb_i32 argc, vb_dllarg *a) { return sendtimeout(argc, a, false); }
static vb_i64 x_SendMessageTimeoutW(vb_i32 argc, vb_dllarg *a) { return sendtimeout(argc, a, true); }
static vb_i64 x_PostMessageA(vb_i32 argc, vb_dllarg *a)
{
    xw::Window w = xarg(argc, a);
    if (!w) return u_PostMessageA(argc, a);
    vb_i64 r;
    foreign_msg(w, argc > 1 ? (vb_u32)A(&a[1]) : 0, argc > 2 ? A(&a[2]) : 0, nullptr, false, &r);
    return 1;                                                                        /* (put in its queue) */
}
static vb_i64 x_EnumChildWindows(vb_i32 argc, vb_dllarg *a)
{
    if (xarg(argc, a)) return 0;                                                     /* (its child windows are its own) */
    return u_EnumChildWindows(argc, a);
}
static vb_i64 x_FindWindowExA(vb_i32 argc, vb_dllarg *a)
{
    if (xarg(argc, a)) return 0;
    vb_i64 r = u_FindWindowExA(argc, a);
    vb_i32 ph = argc > 0 ? (vb_i32)A(&a[0]) : 0;
    if (r || !(ph == 0 || ph == DESKTOP) || !ow_ok()) return r;
    /* the top-level windows of other programs after hwndChildAfter */
    bool atom = argc > 2 && a[2].kind == VBD_INT && (vb_u32)A(&a[2]) < 0x10000;
    if (atom && A(&a[2])) return 0;
    QString cls = argc > 2 && !atom ? astr(&a[2]) : QString(), title = argc > 3 ? astr(&a[3]) : QString();
    vb_i32 after = argc > 1 ? (vb_i32)A(&a[1]) : 0;
    std::vector<vb_i32> hs;
    ow_tops(hs);
    bool go = after == 0 || !xw::xwin(after);
    for (vb_i32 h : hs) {
        if (!go) { go = h == after; continue; }
        xw::Window w = xw::xwin(h);
        QString inst, wc;
        if (!cls.isEmpty()) { xw::wclass(w, &inst, &wc); if (cls.compare(wc, Qt::CaseInsensitive) && cls.compare(inst, Qt::CaseInsensitive)) continue; }
        if (!title.isEmpty() && title.compare(xw::title(w), Qt::CaseInsensitive)) continue;
        return h;
    }
    return 0;
}
static vb_i64 x_WindowFromPoint(vb_i32 argc, vb_dllarg *a)
{
    vb_i64 r = u_WindowFromPoint(argc, a);
    if (r || argc < 1 || !ow_ok()) return r;
    QPoint p = argc >= 2 ? QPoint((int)A(&a[0]), (int)A(&a[1])) : cursor_pos;
    std::vector<vb_i32> hs;
    ow_tops(hs);
    for (vb_i32 h : hs) {
        xw::Window w = xw::xwin(h);
        int v[4];
        if (xw::iconic(w) || !xw::rect(w, v, false)) continue;
        if (p.x() >= v[0] && p.x() < v[2] && p.y() >= v[1] && p.y() < v[3]) return h;
    }
    return 0;
}
#endif

/* ---------------------------------------------------------------- both systems */
static vb_i64 x_FindWindowA(vb_i32 argc, vb_dllarg *a)
{
    vb_i64 r = u_FindWindowA(argc, a);
    if (r) return r;
    bool atom = argc > 0 && a[0].kind == VBD_INT && (vb_u32)A(&a[0]) < 0x10000;
    if (atom && A(&a[0])) return 0;
    QString cls = argc > 0 && !atom ? astr(&a[0]) : QString(), title = argc > 1 ? astr(&a[1]) : QString();
#ifdef _WIN32
    return win_find_top(cls, title);
#else
    if (!ow_ok()) return 0;
    std::vector<xw::Window> c;
    xw::clients(c);
    for (xw::Window w : c) {
        if (!cls.isEmpty()) {
            QString inst, wc;
            xw::wclass(w, &inst, &wc);
            if (cls.compare(wc, Qt::CaseInsensitive) && cls.compare(inst, Qt::CaseInsensitive)) continue;
        }
        if (!title.isEmpty() && title.compare(xw::title(w), Qt::CaseInsensitive)) continue;
        return xw::hwnd(w);
    }
    return 0;
#endif
}
/* the top-level windows: the program's, then the other programs' */
static void all_tops(std::vector<vb_i32> &hs)
{
    for (vbobj f : loaded_forms) if (fstate(f)->w) hs.push_back(hwnd_of(fstate(f)->w));
    wnd_tops(hs);
    if (ow_ok()) ow_tops(hs);
}
static vb_i64 x_EnumWindows(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 0;
    vb_i64 proc = A(&a[0]);
    vb_i32 lp = argc > 1 ? (vb_i32)A(&a[1]) : 0;
    if (!vb_callback_fn(proc)) return 0;
    std::vector<vb_i32> hs;
    all_tops(hs);
    for (vb_i32 h : hs) {
        vb_i32 args[2] = { h, lp };
        if (!vb_callback(proc, 2, args) || vb_errpend) break;
    }
    return 1;
}
/* GetWindow: GW_HWNDFIRST 0, GW_HWNDLAST 1, GW_HWNDNEXT 2, GW_HWNDPREV 3 of a top-level window, GW_CHILD 5 of the desktop
   (the loop of GetWindow(GetDesktopWindow(), GW_CHILD) ... GW_HWNDNEXT over all windows) */
static vb_i64 x_GetWindow(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    int cmd = (int)A(&a[1]);
#ifdef _WIN32
    if (h == DESKTOP) return win_getwindow(0, cmd);
    QWidget *w = widget_of_hwnd(h);
    if (w && w->isWindow() && cmd >= 0 && cmd <= 3) return win_getwindow(h, cmd);   /* (a form: a real window of Windows) */
    return u_GetWindow(argc, a);
#else
    QWidget *qw = widget_of_hwnd(h);
    bool top = h == DESKTOP ? false : qw ? (qw->isWindow() || apiwnd(h)) : xw::xwin(h) != 0;
    if (h == DESKTOP ? cmd != 5 : !(top && cmd >= 0 && cmd <= 3)) {
        if (!qw && xw::xwin(h)) {
            if (cmd == 4) {                                                          /* GW_OWNER: WM_TRANSIENT_FOR */
                std::vector<unsigned long> v;
                return xw::prop(xw::xwin(h), "WM_TRANSIENT_FOR", xw::XA_WINDOW, &v, nullptr) && !v.empty() && v[0] ? xw::hwnd(v[0]) : 0;
            }
            return 0;
        }
        return u_GetWindow(argc, a);
    }
    std::vector<vb_i32> hs;
    all_tops(hs);
    if (hs.empty()) return 0;
    if (h == DESKTOP || cmd == 0) return hs.front();
    if (cmd == 1) return hs.back();
    for (size_t i = 0; i < hs.size(); i++)
        if (hs[i] == h) return cmd == 2 ? (i + 1 < hs.size() ? hs[i + 1] : 0) : (i > 0 ? hs[i - 1] : 0);
    return 0;
#endif
}
static vb_i64 x_GetForegroundWindow(vb_i32 argc, vb_dllarg *a)
{
#ifdef _WIN32
    if (vb_i32 h = win_foreground()) return h;
#else
    if (xw::Window w = xw::active())
        if (xw::pid(w) != (long)getpid() && xw::pid(w) != 0) return xw::hwnd(w);
#endif
    return u_GetActiveWindow(argc, a);
}
#ifdef _WIN32
static vb_i64 x_WindowFromPoint(vb_i32 argc, vb_dllarg *a)
{
    vb_i64 r = u_WindowFromPoint(argc, a);
    if (r || argc < 1) return r;
    QPoint p = argc >= 2 ? QPoint((int)A(&a[0]), (int)A(&a[1])) : cursor_pos;
    return win_at(p.x(), p.y());
}
#endif
/* AppActivate title / task ID: a window of the program, then of the others - the title, then a title that begins with
   it; a number: the window of that process (Shell's task ID). None: error 5, as VB6 (only where the windows of other
   programs can be seen: not on Wayland) */
static bool appactivate_other(const QString &t)
{
    if (!ow_ok()) return true;
    std::vector<vb_i32> hs;
    ow_tops(hs);
    bool num = false;
    vb_i32 id = t.trimmed().toInt(&num);
    if (num && id > 0)
        for (vb_i32 h : hs) if (ow_pid(h) == id) { ow_activate(h); return true; }
    for (int pass = 0; pass < 2; pass++)
        for (vb_i32 h : hs) {
            QString wt = ow_title(h);
            if (pass == 0 ? !wt.compare(t, Qt::CaseInsensitive) : (!t.isEmpty() && wt.startsWith(t, Qt::CaseInsensitive))) {
                ow_activate(h);
                return true;
            }
        }
    return false;
}

static const ApiName gui_other_windows[] = {
    { "FindWindowA", x_FindWindowA }, { "EnumWindows", x_EnumWindows }, { "GetWindow", x_GetWindow },
    { "GetForegroundWindow", x_GetForegroundWindow }, { "WindowFromPoint", x_WindowFromPoint },
#ifndef _WIN32
    { "FindWindowExA", x_FindWindowExA },
    { "GetWindowTextA", x_GetWindowTextA }, { "GetWindowTextLengthA", x_GetWindowTextLengthA }, { "SetWindowTextA", x_SetWindowTextA },
    { "GetClassNameA", x_GetClassNameA }, { "IsWindow", x_IsWindow }, { "IsWindowVisible", x_IsWindowVisible },
    { "IsWindowEnabled", x_IsWindowEnabled }, { "IsIconic", x_IsIconic }, { "IsZoomed", x_IsZoomed },
    { "ShowWindow", x_ShowWindow }, { "MoveWindow", x_MoveWindow }, { "SetWindowPos", x_SetWindowPos },
    { "SetForegroundWindow", x_SetForegroundWindow }, { "BringWindowToTop", x_SetForegroundWindow },
    { "SetActiveWindow", x_SetForegroundWindow }, { "SetFocus", x_SetFocus }, { "CloseWindow", x_CloseWindow },
    { "FlashWindow", x_FlashWindow }, { "FlashWindowEx", x_FlashWindow }, { "DestroyWindow", x_DestroyWindow },
    { "EnableWindow", x_EnableWindow }, { "SetParent", x_SetParent }, { "GetParent", x_GetParent },
    { "GetAncestor", x_GetAncestor }, { "GetWindowRect", x_GetWindowRect }, { "GetClientRect", x_GetClientRect },
    { "GetWindowThreadProcessId", x_GetWindowThreadProcessId }, { "GetWindowLongA", x_GetWindowLongA },
    { "SetWindowLongA", x_SetWindowLongA },
    { "SendMessageA", x_SendMessageA }, { "SendMessageLongA", x_SendMessageA }, { "SendMessageStringA", x_SendMessageA },
    { "SendMessageLong", x_SendMessageA }, { "SendMessageString", x_SendMessageA }, { "SendMessageW", x_SendMessageW },
    { "SendMessageTimeoutA", x_SendMessageTimeoutA }, { "SendMessageTimeoutW", x_SendMessageTimeoutW },
    { "PostMessageA", x_PostMessageA }, { "EnumChildWindows", x_EnumChildWindows },
#endif
};
