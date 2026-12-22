/* screencap.inc - the screen and the input of the whole desktop on Linux (Phase 59, wqweto's VbVncServer, part of
 * vbforms.cpp): what Windows gives a program that reads the screen and moves the mouse of other programs -
 *  - BitBlt / GetPixel from the desktop's DC (GetDC(0), CreateDC("DISPLAY"), CreateDC("\\.\DISPLAY1")): the screen
 *    of X11 by MIT-SHM (screen_x11.c), of Wayland by the ScreenCast portal and PipeWire (screen_wl.c: libvbportal),
 *    else what Qt can grab;
 *  - GetCursorInfo: the cursor's place and a handle of its picture (X11: XFixes), which GetIconInfo gives as Windows'
 *    bitmaps (a new handle when the shape changes, as hCursor of Windows);
 *  - mouse_event, keybd_event, SendInput: on X11 into the X server (XTEST: other programs get it too, as Windows'
 *    input queue; the keys by their keysyms - Windows' virtual keys and KEYEVENTF_UNICODE characters), on Wayland by
 *    the RemoteDesktop portal; with neither (Qt offscreen) into the program's own windows as before;
 *  - EnumDisplayDevices / EnumDisplaySettings (W and A): the screens of Qt as \\.\DISPLAY1 ..., their modes;
 *    MapVirtualKey(W): the scan code of a virtual key of the US keyboard (MAPVK_VK_TO_VSC) and back.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
extern "C" {
int lbx_open(void);
int lbx_screen_size(int *w, int *h);
int lbx_grab(int x, int y, int w, int h, unsigned char *dst);
int lbx_cursor(int *x, int *y, int *hx, int *hy, int *w, int *h, unsigned int **argb, unsigned long *serial);
int lbx_input_ok(void);
int lbx_motion(int x, int y);
int lbx_motion_rel(int dx, int dy);
int lbx_button(int b, int press);
int lbx_key(unsigned long ks, int press);
int lbx_key_exact(unsigned long ks, int press);
int lbw_open(int input);                        /* screen_wl.c: the portal of Wayland */
int lbw_grab(int x, int y, int w, int h, unsigned char *dst);
int lbw_pointer(int x, int y);
int lbw_button(int b, int press);
int lbw_axis(int steps);
int lbw_key(unsigned long ks, int press);
int lbw_size(int *w, int *h);
}
static bool sc_xcb(void)
{
    static int on = -1;
    if (on < 0) on = qApp && QGuiApplication::platformName() == "xcb" && lbx_open();
    return on > 0;
}
static bool sc_wayland(void)
{
    static int on = -1;
    /* (LBVC_PORTAL=1: the portals on another platform too - the test of tools/p59/wltest.sh, offscreen) */
    if (on < 0) on = qApp && (QGuiApplication::platformName().startsWith("wayland") || (getenv("LBVC_PORTAL") && !sc_xcb())) &&
                     !getenv("LBVC_NO_PORTAL");
    return on > 0;
}
/* the desktop's pixels at x, y, w x h (true: from the screen of X11 / Wayland) */
static bool sc_desktop(int x, int y, int w, int h, QImage &out)
{
    if (w <= 0 || h <= 0) return false;
    bool x11 = sc_xcb(), wl = !x11 && sc_wayland() && lbw_open(0);
    if (!x11 && !wl) return false;
    QImage img(w, h, QImage::Format_RGB32);
    if (!(x11 ? lbx_grab(x, y, w, h, img.bits()) : lbw_grab(x, y, w, h, img.bits()))) return false;
    for (int r = 0; r < h; r++) {               /* (0xFFRRGGBB, as Format_RGB32 wants) */
        quint32 *p = (quint32 *)img.scanLine(r);
        for (int c = 0; c < w; c++) p[c] |= 0xFF000000u;
    }
    out = img;
    return true;
}
/* ---- the input of the whole desktop */
static unsigned long vk_keysym(int vk)
{
    if (vk >= 'A' && vk <= 'Z') return (unsigned long)(vk + 32);
    if (vk >= '0' && vk <= '9') return (unsigned long)vk;
    if (vk >= 0x60 && vk <= 0x69) return 0xFFB0ul + (unsigned long)(vk - 0x60);   /* VK_NUMPAD0.. */
    if (vk >= 0x70 && vk <= 0x87) return 0xFFBEul + (unsigned long)(vk - 0x70);   /* VK_F1..F24 */
    switch (vk) {
    case 0x03: return 0xFF6B; case 0x08: return 0xFF08; case 0x09: return 0xFF09; case 0x0C: return 0xFF0B;
    case 0x0D: return 0xFF0D; case 0x10: case 0xA0: return 0xFFE1; case 0xA1: return 0xFFE2;
    case 0x11: case 0xA2: return 0xFFE3; case 0xA3: return 0xFFE4; case 0x12: case 0xA4: return 0xFFE9;
    case 0xA5: return 0xFFEA; case 0x13: return 0xFF13; case 0x14: return 0xFFE5; case 0x1B: return 0xFF1B;
    case 0x20: return 0x20; case 0x21: return 0xFF55; case 0x22: return 0xFF56; case 0x23: return 0xFF57;
    case 0x24: return 0xFF50; case 0x25: return 0xFF51; case 0x26: return 0xFF52; case 0x27: return 0xFF53;
    case 0x28: return 0xFF54; case 0x29: return 0xFF60; case 0x2A: case 0x2C: return 0xFF61; case 0x2D: return 0xFF63;
    case 0x2E: return 0xFFFF; case 0x2F: return 0xFF6A; case 0x5B: return 0xFFEB; case 0x5C: return 0xFFEC;
    case 0x5D: return 0xFF67; case 0x6A: return 0xFFAA; case 0x6B: return 0xFFAB; case 0x6C: return 0xFFAC;
    case 0x6D: return 0xFFAD; case 0x6E: return 0xFFAE; case 0x6F: return 0xFFAF; case 0x90: return 0xFF7F;
    case 0x91: return 0xFF14; case 0xBA: return ';'; case 0xBB: return '='; case 0xBC: return ',';
    case 0xBD: return '-'; case 0xBE: return '.'; case 0xBF: return '/'; case 0xC0: return '`';
    case 0xDB: return '['; case 0xDC: return '\\'; case 0xDD: return ']'; case 0xDE: return '\'';
    }
    return 0;
}
static bool sc_input(void) { return (sc_xcb() && lbx_input_ok()) || (!sc_xcb() && sc_wayland() && lbw_open(1)); }
static void sc_key(unsigned long ks, bool down, bool exact = false)
{
    if (sc_xcb()) { if (exact) lbx_key_exact(ks, down); else lbx_key(ks, down); }
    else lbw_key(ks, down);
}
/* MOUSEINPUT / mouse_event: dwFlags, dx, dy, mouseData */
static void sc_mouse(long flags, long dx, long dy, long data)
{
    bool x11 = sc_xcb();
    if (flags & 1) {                            /* MOUSEEVENTF_MOVE */
        if (flags & 0x8000) {                   /* ABSOLUTE: 0 - 65535 over the (virtual) screen */
            QRect g;
            if (QScreen *s = QGuiApplication::primaryScreen()) g = (flags & 0x4000) ? s->virtualGeometry() : s->geometry();
            int sw = g.width() > 1 ? g.width() : 1024, sh = g.height() > 1 ? g.height() : 768;
            if (x11) lbx_screen_size(&sw, &sh); else lbw_size(&sw, &sh);
            int x = (int)((dx * (sw - 1) + 32767) / 65535), y = (int)((dy * (sh - 1) + 32767) / 65535);
            if (x11) lbx_motion(x + g.left(), y + g.top()); else lbw_pointer(x, y);
            cursor_pos = QPoint(x + g.left(), y + g.top());
        } else if (x11) lbx_motion_rel((int)dx, (int)dy);
        else { cursor_pos += QPoint((int)dx, (int)dy); lbw_pointer(cursor_pos.x(), cursor_pos.y()); }
    }
    static const struct { long f; int b, down; } bt[] = { { 2, 1, 1 }, { 4, 1, 0 }, { 8, 3, 1 }, { 0x10, 3, 0 },
                                                         { 0x20, 2, 1 }, { 0x40, 2, 0 } };
    for (auto &e : bt) if (flags & e.f) { if (x11) lbx_button(e.b, e.down); else lbw_button(e.b, e.down); }
    if (flags & 0x800) {                        /* MOUSEEVENTF_WHEEL: a click of 4 / 5 for each 120 */
        int steps = (int)((short)data / 120);
        if (!x11) lbw_axis(-steps);
        else for (int i = 0; i < (steps < 0 ? -steps : steps); i++) { lbx_button(steps > 0 ? 4 : 5, 1); lbx_button(steps > 0 ? 4 : 5, 0); }
    }
}
static vb_i64 sc_mouse_event(vb_i32 argc, vb_dllarg *a)
{
    if (!sc_input()) return u_mouse_event(argc, a);
    sc_mouse(argc > 0 ? (long)A(&a[0]) : 0, argc > 1 ? (long)(vb_i32)A(&a[1]) : 0, argc > 2 ? (long)(vb_i32)A(&a[2]) : 0,
             argc > 3 ? (long)(vb_i32)A(&a[3]) : 0);
    return 0;
}
static vb_i64 sc_keybd_event(vb_i32 argc, vb_dllarg *a)
{
    if (!sc_input()) return u_keybd_event(argc, a);
    int vk = argc ? (int)A(&a[0]) & 0xFF : 0;
    long flags = argc > 2 ? (long)A(&a[2]) : 0;
    if (unsigned long ks = vk_keysym(vk)) sc_key(ks, !(flags & 2));
    return 0;
}
/* SendInput(nInputs, pInputs, cbSize): INPUT of 32-bit Windows - type, then MOUSEINPUT (dx, dy, mouseData, dwFlags,
   time, extra) or KEYBDINPUT (wVk, wScan, dwFlags, time, extra) */
static vb_i64 sc_SendInput(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 n = argc > 0 ? (vb_i32)A(&a[0]) : 0, cb = argc > 2 ? (vb_i32)A(&a[2]) : 28;
    if (n <= 0 || cb < 24 || n > 1000) return 0;
    void *h = nullptr;
    unsigned char *p = nullptr;
    if (a[1].kind == VBD_INT) p = (unsigned char *)vb_ptr_layout_rw(a[1].i, &h);
    if (!p) p = (unsigned char *)vb_dllarg_ptr(&a[1], n * cb);
    if (!p) return 0;
    bool real = sc_input();
    for (vb_i32 i = 0; i < n; i++) {
        const unsigned char *e = p + (size_t)i * (size_t)cb;
        vb_i32 type; memcpy(&type, e, 4);
        if (type == 0) {                        /* INPUT_MOUSE */
            vb_i32 dx, dy, data, fl; memcpy(&dx, e + 4, 4); memcpy(&dy, e + 8, 4); memcpy(&data, e + 12, 4); memcpy(&fl, e + 16, 4);
            if (real) sc_mouse(fl, dx, dy, data);
            else { vb_dllarg m[4]; memset(m, 0, sizeof m); for (int k = 0; k < 4; k++) m[k].kind = VBD_INT;
                   m[0].i = fl; m[1].i = dx; m[2].i = dy; m[3].i = data; u_mouse_event(4, m); }
        } else if (type == 1) {                 /* INPUT_KEYBOARD */
            vb_u16 vk, scan; vb_i32 fl; memcpy(&vk, e + 4, 2); memcpy(&scan, e + 6, 2); memcpy(&fl, e + 8, 4);
            unsigned long ks = (fl & 4) ? (scan < 0x100 ? scan : 0x01000000ul | scan) : vk_keysym(vk & 0xFF);   /* KEYEVENTF_UNICODE */
            if (real) { if (ks) sc_key(ks, !(fl & 2), (fl & 4) != 0); }
            else if (!(fl & 4)) { vb_dllarg k[3]; memset(k, 0, sizeof k); for (int j = 0; j < 3; j++) k[j].kind = VBD_INT;
                                  k[0].i = vk; k[2].i = fl; u_keybd_event(3, k); }
        }
    }
    if (h) vb_ptr_layout_done(h);
    return n;
}
/* ---- the cursor */
static vb_i32 sc_cursor_h;                      /* the handle of the cursor's picture now (a GDI icon) */
static unsigned long sc_cursor_serial = (unsigned long)-1;
static vb_i64 sc_GetCursorInfo(vb_i32 argc, vb_dllarg *a)
{
    void *h = nullptr;
    unsigned char *ci = nullptr;
    if (argc && a[0].kind == VBD_INT) ci = (unsigned char *)vb_ptr_layout_rw(a[0].i, &h);
    if (!ci && argc) ci = (unsigned char *)vb_dllarg_ptr(&a[0], 20);
    if (!ci) return 0;
    int x = cursor_pos.x(), y = cursor_pos.y(), hx = 0, hy = 0, w = 0, hh = 0;
    unsigned int *argb = nullptr; unsigned long serial = 0;
    if (sc_xcb() && lbx_cursor(&x, &y, &hx, &hy, &w, &hh, &argb, &serial)) {
        if (argb && w > 0 && hh > 0 && serial != sc_cursor_serial) {
            QImage img(w, hh, QImage::Format_ARGB32);
            for (int r = 0; r < hh; r++) memcpy(img.scanLine(r), argb + (size_t)r * w, (size_t)w * 4);
            sc_cursor_h = icon_new(img, true, QPoint(hx, hy));
            sc_cursor_serial = serial;
        }
        free(argb);
    } else if (!sc_cursor_h) {                  /* (no X11: an arrow of its own) */
        QImage img(12, 19, QImage::Format_ARGB32);
        img.fill(0);
        for (int r = 0; r < 17; r++) for (int c = 0; c <= r && c < 12; c++)
            img.setPixel(c, r, (c == 0 || c == r || r == 16) ? 0xFF000000u : 0xFFFFFFFFu);
        sc_cursor_h = icon_new(img, true, QPoint(0, 0));
    }
    vb_i32 v[5] = { 20, 1, sc_cursor_h, x, y };  /* cbSize, CURSOR_SHOWING, hCursor, ptScreenPos */
    memcpy(ci + 4, v + 1, 16);
    if (h) vb_ptr_layout_done(h);
    return 1;
}
/* ---- the screens */
static void put_wname(unsigned char *d, int nchars, const QString &s, bool wide)
{
    for (int i = 0; i < nchars; i++) {
        vb_u16 c = i < s.size() ? s.at(i).unicode() : 0;
        if (wide) memcpy(d + 2 * i, &c, 2); else d[i] = (unsigned char)(c < 256 ? c : '?');
    }
}
static vb_i64 sc_enum_devices(vb_i32 argc, vb_dllarg *a, bool wide)
{
    vb_i32 idx = argc > 1 ? (vb_i32)A(&a[1]) : 0;
    QList<QScreen *> sl = QGuiApplication::screens();
    if (idx < 0 || idx >= (int)sl.size() || argc < 3) return 0;
    void *h = nullptr;
    unsigned char *dd = a[2].kind == VBD_INT ? (unsigned char *)vb_ptr_layout_rw(a[2].i, &h) : nullptr;
    if (!dd) dd = (unsigned char *)vb_dllarg_ptr(&a[2], wide ? 840 : 424);
    if (!dd) return 0;
    QScreen *s = sl[idx];
    int k = wide ? 2 : 1;
    put_wname(dd + 4, 32, QString("\\\\.\\DISPLAY%1").arg(idx + 1), wide);
    QString desc = s->model().isEmpty() ? s->name() : s->model();
    put_wname(dd + 4 + 32 * k, 128, desc.isEmpty() ? QString("LinBASIC Display") : desc, wide);
    vb_i32 flags = 1 | (s == QGuiApplication::primaryScreen() ? 4 : 0);   /* ATTACHED_TO_DESKTOP, PRIMARY_DEVICE */
    memcpy(dd + 4 + 160 * k, &flags, 4);
    put_wname(dd + 8 + 160 * k, 128, QString("LINBASIC\\DISPLAY%1").arg(idx + 1), wide);
    put_wname(dd + 8 + 288 * k, 128, QString(), wide);
    if (h) vb_ptr_layout_done(h);
    return 1;
}
static vb_i64 sc_EnumDisplayDevicesW(vb_i32 argc, vb_dllarg *a) { return sc_enum_devices(argc, a, true); }
static vb_i64 sc_EnumDisplayDevicesA(vb_i32 argc, vb_dllarg *a) { return sc_enum_devices(argc, a, false); }
static vb_i64 sc_EnumDisplaySettingsW(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 mode = argc > 1 ? (vb_i32)A(&a[1]) : 0;
    if (argc < 3 || (mode >= 1 && mode != -1 && mode != -2)) return 0;   /* the current mode (and mode 0) only */
    QList<QScreen *> sl = QGuiApplication::screens();
    QScreen *s = QGuiApplication::primaryScreen();
    QString name = a[0].kind == VBD_INT && a[0].i ? QString::fromUtf16((const char16_t *)vb_dllarg_ptr(&a[0], 2)) : QString();
    if (name.startsWith("\\\\.\\DISPLAY", Qt::CaseInsensitive)) {
        int i = name.mid(11).toInt() - 1;
        if (i < 0 || i >= (int)sl.size()) return 0;
        s = sl[i];
    }
    if (!s) return 0;
    void *h = nullptr;
    unsigned char *dm = a[2].kind == VBD_INT ? (unsigned char *)vb_ptr_layout_rw(a[2].i, &h) : nullptr;
    if (!dm) dm = (unsigned char *)vb_dllarg_ptr(&a[2], 188);
    if (!dm) return 0;
    QRect g = s->geometry();
    vb_i32 x = g.left(), y = g.top(), bpp = s->depth() > 24 ? 32 : s->depth(), w = g.width(), hh = g.height(),
           hz = (vb_i32)s->refreshRate(), fields = 0x00180000 | 0x40000 | 0x400000 | 0x20;   /* PELSWIDTH/HEIGHT, BITSPERPEL,
                                                                                    DISPLAYFREQUENCY, POSITION */
    int sw = 0, shh = 0;
    if (sc_xcb() && s == QGuiApplication::primaryScreen() && lbx_screen_size(&sw, &shh) && sl.size() == 1) { w = sw; hh = shh; }
    memcpy(dm + 72, &fields, 4); memcpy(dm + 76, &x, 4); memcpy(dm + 80, &y, 4);
    memcpy(dm + 168, &bpp, 4); memcpy(dm + 172, &w, 4); memcpy(dm + 176, &hh, 4); memcpy(dm + 184, &hz, 4);
    if (h) vb_ptr_layout_done(h);
    return 1;
}
/* MapVirtualKey(code, MAPVK_VK_TO_VSC 0 / MAPVK_VSC_TO_VK 1 / MAPVK_VK_TO_CHAR 2): the US keyboard of Windows */
static const unsigned char vk_scan[256] = {
    0,0,0,0x46,0,0,0,0, 0x0E,0x0F,0,0,0x4C,0x1C,0,0, 0x2A,0x1D,0x38,0x45,0x3A,0,0,0, 0,0,0,0x01,0,0,0,0,
    0x39,0x49,0x51,0x4F,0x47,0x4B,0x48,0x4D, 0x50,0,0,0,0x54,0x52,0x53,0, 0x0B,0x02,0x03,0x04,0x05,0x06,0x07,0x08,
    0x09,0x0A,0,0,0,0,0,0, 0,0x1E,0x30,0x2E,0x20,0x12,0x21,0x22, 0x23,0x17,0x24,0x25,0x26,0x32,0x31,0x18,
    0x19,0x10,0x13,0x1F,0x14,0x16,0x2F,0x11, 0x2D,0x15,0x2C,0x5B,0x5C,0x5D,0,0x5F, 0x52,0x4F,0x50,0x51,0x4B,0x4C,0x4D,0x47,
    0x48,0x49,0x37,0x4E,0,0x4A,0x53,0x35, 0x3B,0x3C,0x3D,0x3E,0x3F,0x40,0x41,0x42, 0x43,0x44,0x57,0x58,0x64,0x65,0x66,0x67,
    0x68,0x69,0x6A,0x6B,0x6C,0x6D,0x6E,0x76, 0,0,0,0,0,0,0,0, 0x45,0x46,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
    0x2A,0x36,0x1D,0x1D,0x38,0x38,0,0, 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0, 0,0,0x27,0x0D,0x33,0x0C,0x34,0x35,
    0x29,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0, 0,0,0,0x1A,0x2B,0x1B,0x28,0,
    0,0,0x56,0,0,0,0,0, 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0 };
static vb_i64 sc_MapVirtualKey(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 code = argc > 0 ? (vb_i32)A(&a[0]) : 0, type = argc > 1 ? (vb_i32)A(&a[1]) : 0;
    if (type == 0) return code >= 0 && code < 256 ? vk_scan[code] : 0;
    if (type == 1 || type == 3) {
        for (int v = 1; v < 256; v++) if (vk_scan[v] && vk_scan[v] == (code & 0xFF)) return v;
        return 0;
    }
    if (type == 2) {
        if ((code >= 'A' && code <= 'Z') || (code >= '0' && code <= '9') || code == ' ') return code;
        unsigned long ks = vk_keysym(code);
        return ks < 0x80 ? (vb_i64)ks : 0;
    }
    return 0;
}
/* ---- the encoder of WIC of Linux (dll.c winapi.inc): Qt's JPEG / PNG */
#include <QBuffer>
static int sc_img_encode(const unsigned char *px, int w, int h, int stride, int jpeg, int q, unsigned char **out, vb_i64 *n)
{
    if (w <= 0 || h <= 0) return 0;
    QImage img(w, h, QImage::Format_RGB32);
    for (int r = 0; r < h; r++) {
        quint32 *d = (quint32 *)img.scanLine(r);
        memcpy(d, px + (size_t)r * stride, (size_t)w * 4);
        for (int c = 0; c < w; c++) d[c] |= 0xFF000000u;
    }
    QByteArray ba;
    QBuffer buf(&ba);
    buf.open(QIODevice::WriteOnly);
    if (!img.save(&buf, jpeg ? "JPG" : "PNG", jpeg ? q : -1) || ba.isEmpty()) return 0;
    *out = (unsigned char *)malloc((size_t)ba.size());
    if (!*out) return 0;
    memcpy(*out, ba.constData(), (size_t)ba.size());
    *n = ba.size();
    return 1;
}
__attribute__((constructor)) static void sc_init(void) { vb_img_encode_hook = sc_img_encode; }
static vb_apiext sc_api(const char *lib, const char *name)
{
    static const struct { const char *l, *n; vb_apiext f; } t[] = {
        { "user32", "mouse_event", sc_mouse_event }, { "user32", "keybd_event", sc_keybd_event },
        { "user32", "SendInput", sc_SendInput }, { "user32", "GetCursorInfo", sc_GetCursorInfo },
        { "user32", "EnumDisplayDevicesW", sc_EnumDisplayDevicesW }, { "user32", "EnumDisplayDevicesA", sc_EnumDisplayDevicesA },
        { "user32", "EnumDisplayDevices", sc_EnumDisplayDevicesA }, { "user32", "EnumDisplaySettingsW", sc_EnumDisplaySettingsW },
        { "user32", "MapVirtualKeyA", sc_MapVirtualKey }, { "user32", "MapVirtualKeyW", sc_MapVirtualKey },
        { "user32", "MapVirtualKey", sc_MapVirtualKey } };
    for (auto &e : t) if (!strcmp(e.l, lib) && !strcmp(e.n, name)) return e.f;
    return nullptr;
}
#endif
