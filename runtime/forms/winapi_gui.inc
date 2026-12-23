/* winapi_gui.inc - the Windows procedures of windows, keys, messages, drawing and dialogs for the
 * Declares of programs (part of vbforms.cpp, with u_GetCursorPos ... before it): user32 (windows by
 * hWnd, SendMessage for the controls, GetAsyncKeyState, window styles and layered windows, regions
 * with SetWindowRgn), gdi32 (pens, brushes, memory DCs and bitmaps, lines, shapes, text, regions),
 * shell32 (Shell_NotifyIcon in the tray, SHBrowseForFolder), comdlg32 (GetOpenFileName,
 * GetSaveFileName, ChooseColor), msimg32 (TransparentBlt, AlphaBlend), oleaut32 (OleTranslateColor).
 * The windows of other programs: otherwnd.inc (X11 on Linux, user32 on Windows; Phase 38).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QSystemTrayIcon>
#include <QWindow>
#include <QDesktopServices>
#include <QBitmap>
#include <QColorDialog>
#include <QPainterPath>
#include <QCoreApplication>

extern "C" {
#ifndef _WIN32
vb_i32 vb_pidl_make(const char *path);
const char *vb_pidl_path(vb_i32 p);
const char *vb_pidl_path_mem(const void *m);
#endif
vbs vb_sfromansi(const char *s, int n);
char *vb_stoansi(vbs s, int *n);
}

/* the windows of the program's own classes (winapi_wnd.inc: RegisterClass, CreateWindowEx) */
class ApiWnd;
static ApiWnd *apiwnd(vb_i32 h);
static void wnd_destroy(ApiWnd *w);
static QString wnd_class(ApiWnd *w);
static bool wnd_invalidate(vb_i32 h, bool erase);
static bool wnd_update(vb_i32 h);
static bool wnd_getlong(vb_i32 h, int idx, vb_i64 *r);
static bool wnd_setlong(vb_i32 h, int idx, vb_i32 v, vb_i64 *r);
static bool wnd_sendmsg(vb_i32 argc, vb_dllarg *a, vb_i64 *r);
static bool wnd_postmsg(vb_i32 argc, vb_dllarg *a, vb_i64 *r);
static void postq_push(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp);
static void wnd_tops(std::vector<vb_i32> &hs);
static vb_i32 wnd_parent(ApiWnd *w);
/* the window classes of Windows and comctl32 (winapi_ctl.inc, Phase 20.17) */
static bool sys_send(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa, vb_i64 *r);
static vb_i32 sys_create(const QString &cname, bool wide, vb_i32 exstyle, const QString &title, vb_i32 style, int x, int y,
                         int cx, int cy, vb_i32 parent, vb_i32 id);
static bool sys_gettext(vb_i32 h, QString *out);
static bool sys_settext_h(vb_i32 h, const QString &v);
static bool sys_destroy(vb_i32 h);
static bool sys_is(vb_i32 h);
#ifndef _WIN32
static vb_i64 s_SHCreateItemFromParsingName(vb_i32 argc, vb_dllarg *a);   /* (shellns.inc) */
static vb_i64 s_SHCreateItemFromIDList(vb_i32 argc, vb_dllarg *a);
static vb_i64 s_SHGetKnownFolderItem(vb_i32 argc, vb_dllarg *a);
static vb_i64 s_SHGetKnownFolderIDList(vb_i32 argc, vb_dllarg *a);
static vb_i64 s_SHGetKnownFolderPath(vb_i32 argc, vb_dllarg *a);
static vb_i64 s_ILCreateFromPathW(vb_i32 argc, vb_dllarg *a);
static vb_i64 ps_GetPropertySystem(vb_i32 argc, vb_dllarg *a);   /* (propsys.inc) */
static vb_i64 ps_GetPropertyDescription(vb_i32 argc, vb_dllarg *a);
static vb_i64 ps_GetPropertyDescriptionByName(vb_i32 argc, vb_dllarg *a);
static vb_i64 ps_GetPropertyDescriptionListFromString(vb_i32 argc, vb_dllarg *a);
static vb_i64 ps_GetPropertyKeyFromName(vb_i32 argc, vb_dllarg *a);
static vb_i64 ps_GetNameFromPropertyKey(vb_i32 argc, vb_dllarg *a);
static vb_i64 ps_FormatPropertyValue(vb_i32 argc, vb_dllarg *a);
static vb_i64 s_SHGetIDListFromObject(vb_i32 argc, vb_dllarg *a);
static vb_i64 s_ExtractIconExW(vb_i32 argc, vb_dllarg *a);
#endif                   /* (winapi_ctl.inc: a window of CreateWindowEx of comctl32 / user32) */
static bool sys_classname(vb_i32 h, QString *out);
static bool sys_getlong(vb_i32 h, int idx, vb_i64 *r);
static bool sys_setlong(vb_i32 h, int idx, vb_i32 v, vb_i64 *r);
static vb_i32 sys_dlgitem(vb_i32 parent, vb_i32 id);
static QString wstr_arg(vb_dllarg *a);
static void wstr_put(vb_wchar *w, int cap, const QString &s);
#ifndef _WIN32
static vb_i64 h_HtmlHelpA(vb_i32 argc, vb_dllarg *a);   /* (help.inc) */
static vb_i64 h_HtmlHelpW(vb_i32 argc, vb_dllarg *a);
#endif

/* subclassing (winapi_ext.inc) */
static bool sub_send(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa, vb_i64 *r);
static bool sub_api(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, vb_i64 *r);
static bool sub_callorig(vb_i64 proc, vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, vb_i64 *r);
static void sub_wndproc_set(vb_i32 h, vb_i32 v);
static vb_i64 orig_token(vb_i32 h);

/* ---------------------------------------------------------------- arguments */
static QString astr(vb_dllarg *a)
{
    char *s = vb_dllarg_str(a);
    if (!s) return QString();
    vb_i32 mk = vb_mark();
    QString r = qs(vb_sfromansi(s, (int)strlen(s)));
    vb_release(mk);
    return r;
}
/* text into a buffer of the program (size n); the length written */
static vb_i64 put_astr(vb_dllarg *a, vb_i64 n, const QString &v)
{
    char *b = vb_dllarg_str(a);
    vb_i32 mk = vb_mark();
    int an = 0;
    char *t = vb_stoansi(vs(v), &an);
    if (b && n > 0) {
        int k = an < n - 1 ? an : (int)n - 1;
        memcpy(b, t, (size_t)k); b[k] = 0;
        an = k;
    }
    vb_release(mk);
    return an;
}
static vbobj obj_of_hwnd(vb_i32 h)
{
    QWidget *w = widget_of_hwnd(h);
    if (!w) return nullptr;
    if (auto *fw = dynamic_cast<FormWidget *>(w)) return fw->form;
    Ctl *c = ctl_of_widget(w);
    return c ? c->self : nullptr;
}
static QWidget *top_of_hwnd(vb_i32 h) { QWidget *w = widget_of_hwnd(h); return w ? w->window() : nullptr; }

/* ---------------------------------------------------------------- keys: GetAsyncKeyState, GetKeyState */
static bool vk_state[256], vk_hit[256];
static void key_track(QKeyEvent *ke, bool down)
{
    int vk = vk_of_qt(ke->key(), ke->text());
    if (vk <= 0 || vk > 255) return;
    if (down && !vk_state[vk]) vk_hit[vk] = true;
    vk_state[vk] = down;
}
static bool vk_is_down(int vk)
{
    Qt::MouseButtons mb = QGuiApplication::mouseButtons();
    Qt::KeyboardModifiers km = QGuiApplication::queryKeyboardModifiers();
    switch (vk) {
    case 1: return mb & Qt::LeftButton;
    case 2: return mb & Qt::RightButton;
    case 4: return mb & Qt::MiddleButton;
    case 0x10: case 0xA0: case 0xA1: return (km | held_synth) & Qt::ShiftModifier;
    case 0x11: case 0xA2: case 0xA3: return (km | held_synth) & Qt::ControlModifier;
    case 0x12: case 0xA4: case 0xA5: return (km | held_synth) & Qt::AltModifier;
    }
    return vk > 0 && vk < 256 && vk_state[vk];
}
static vb_i64 u_GetAsyncKeyState(vb_i32 argc, vb_dllarg *a)
{
    int vk = argc ? (int)A(&a[0]) & 0xFF : 0;
    bool hit = vk_hit[vk];
    vk_hit[vk] = false;
    return (vk_is_down(vk) ? -32768 : 0) | (hit ? 1 : 0);
}
static vb_i64 u_GetKeyState(vb_i32 argc, vb_dllarg *a)
{
    int vk = argc ? (int)A(&a[0]) & 0xFF : 0;
    return vk_is_down(vk) ? -127 : 0;           /* 0xFF81: down (the toggle bit is not known here) */
}
static vb_i64 u_GetKeyboardState(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *b = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 256) : nullptr;
    if (!b) return 0;
    for (int i = 0; i < 256; i++) b[i] = vk_is_down(i) ? 0x80 : 0;
    return 1;
}
static vb_i64 u_keybd_event(vb_i32 argc, vb_dllarg *a)
{
    int vk = argc ? (int)A(&a[0]) & 0xFF : 0;
    long flags = argc > 2 ? (long)A(&a[2]) : 0;
    QTimer::singleShot(0, [vk, flags]() {
        QWidget *f = QApplication::focusWidget();
        if (!f) return;
        int key = vk >= 'A' && vk <= 'Z' ? Qt::Key_A + (vk - 'A') : vk >= '0' && vk <= '9' ? Qt::Key_0 + (vk - '0') :
                  vk == 13 ? Qt::Key_Return : vk == 8 ? Qt::Key_Backspace : vk == 9 ? Qt::Key_Tab : vk == 27 ? Qt::Key_Escape :
                  vk == 32 ? Qt::Key_Space : vk == 0x10 ? Qt::Key_Shift : vk == 0x11 ? Qt::Key_Control : vk == 0x12 ? Qt::Key_Alt :
                  vk >= 0x25 && vk <= 0x28 ? Qt::Key_Left + (vk - 0x25) : vk >= 0x70 && vk <= 0x7F ? Qt::Key_F1 + (vk - 0x70) : 0;
        if (!key) return;
        Qt::KeyboardModifiers hm = held_mods();    /* (its own Shift / Ctrl / Alt is held from the event on: KeyFilter) */
        QString text = (vk >= 'A' && vk <= 'Z') ? QString(QChar((hm & Qt::ShiftModifier) ? vk : vk + 32)) : (vk >= '0' && vk <= '9') || vk == 32 ? QString(QChar(vk)) : QString();
        QKeyEvent ev(flags & 2 ? QEvent::KeyRelease : QEvent::KeyPress, key, hm, flags & 2 ? QString() : text);
        QCoreApplication::sendEvent(f, &ev);
    });
    return 0;
}

/* ---------------------------------------------------------------- windows */
static vb_i64 u_FindWindowA(vb_i32 argc, vb_dllarg *a)
{
    QString cls = argc > 0 ? astr(&a[0]) : QString(), title = argc > 1 ? astr(&a[1]) : QString();
    if (title.isEmpty() && !cls.isEmpty() && !cls.startsWith("Thunder", Qt::CaseInsensitive)) return 0;
    for (vbobj f : loaded_forms) {
        FormState *st = fstate(f);
        if (!st->w) continue;
        if (title.isEmpty() || st->w->windowTitle().compare(title, Qt::CaseInsensitive) == 0) return hwnd_of(st->w);
    }
    return 0;
}
static vb_i32 sys_find(vb_i32 after, const QString &cls, const QString &title);
static bool sys_known(vb_i32 h);                /* a window of a class of the program (winapi_ctl.inc) */
#ifdef _WIN32
static vb_i32 win_find_window(vb_i32 parent, vb_i32 after, const QString &cls, const QString &title, vb_i32 *err);
#endif
static vb_i64 u_FindWindowExA(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 ph = argc > 0 ? (vb_i32)A(&a[0]) : 0;
    QString title = argc > 3 ? astr(&a[3]) : QString();
    if (ph == 0 || ph == -3) {
        /* the desktop / HWND_MESSAGE: the windows of a class of Windows the program made without a parent (wqweto's
           cAsyncSocket finds its "STATIC" helper window by its name - else it makes one more and recurses) */
        QString cls = argc > 2 && !(a[2].kind == VBD_INT && (vb_u32)A(&a[2]) < 0x10000) ? astr(&a[2]) : QString();
        vb_i32 h = sys_find(argc > 1 ? (vb_i32)A(&a[1]) : 0, cls, title);
#ifdef _WIN32
        /* (on 32-bit Windows CreateWindowEx is Windows' own: its windows are found there) */
        if (!h) {
            vb_i32 err = 0;
            vb_i32 r = win_find_window(ph, argc > 1 ? (vb_i32)A(&a[1]) : 0, cls, title, &err);   /* (realdc.inc) */
            if (r) return r;
            if (err) vb_setlasterr(err);
            if (ph == -3) return 0;
        }
#endif
        if (h || ph == -3) return h;
        if (argc <= 3) return 0;
        /* the forms: the one after hwndChildAfter when it is one of them (thinkbase's FindWindowEx(0, thehwnd, ...) loop:
           the first form again for ever before) */
        vb_i32 after = argc > 1 ? (vb_i32)A(&a[1]) : 0;
        if (title.isEmpty() && !cls.isEmpty() && !cls.startsWith("Thunder", Qt::CaseInsensitive)) return 0;
        bool go = after == 0 || sys_known(after);
        for (vbobj f : loaded_forms) {
            FormState *st = fstate(f);
            if (!st->w) continue;
            vb_i32 fh = (vb_i32)hwnd_of(st->w);
            if (!go) { go = fh == after; continue; }
            if (title.isEmpty() || st->w->windowTitle().compare(title, Qt::CaseInsensitive) == 0) return fh;
        }
        return 0;
    }
    QWidget *parent = widget_of_hwnd(ph);
    if (!parent) return 0;
    for (QWidget *c : parent->findChildren<QWidget *>()) {
        Ctl *k = ctl_of_widget(c);
        if (!k || k->w != c) continue;
        if (title.isEmpty() || k->caption.compare(title, Qt::CaseInsensitive) == 0) return hwnd_of(c);
    }
    return 0;
}
#ifdef _WIN32
/* FindWindowExW on 32-bit Windows: CreateWindowExW of a form's program is the runtime's (a class of Windows: SysWnd),
   so its windows are looked for here first, then by user32 (VbVncServer's cAsyncSocket: the helper window) */
static vb_i64 u_FindWindowExW(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 ph = (vb_i32)A(&a[0]), after = (vb_i32)A(&a[1]);
    bool atom = a[2].kind == VBD_INT && (vb_u32)A(&a[2]) < 0x10000;
    QString cls = atom ? QString() : wstr_arg(&a[2]), title = wstr_arg(&a[3]);
    if (ph == 0 || ph == -3) { vb_i32 h = sys_find(after, cls, title); if (h) return h; }
    if (atom && A(&a[2])) return 0;
    vb_i32 err = 0;
    vb_i32 r = win_find_window(ph, after, cls, title, &err);
    if (!r && err) vb_setlasterr(err);
    return r;
}
#endif
static QString window_text(QWidget *w)
{
    if (!w) return QString();
    { QString t; if (sys_gettext(hwnd_of(w), &t)) return t; }
    if (dynamic_cast<FormWidget *>(w)) return w->windowTitle();
    if (auto *e = qobject_cast<QLineEdit *>(w)) return e->text();
    if (auto *e = qobject_cast<QPlainTextEdit *>(w)) return e->toPlainText();
    if (auto *e = qobject_cast<QTextEdit *>(w)) return e->toPlainText();
    if (auto *b = qobject_cast<QAbstractButton *>(w)) return b->text().remove('&');
    if (auto *l = qobject_cast<QLabel *>(w)) return QString(l->text()).remove(QChar(0x2060));   /* (label_shown) */
    if (auto *g = qobject_cast<QGroupBox *>(w)) return g->title();
    Ctl *c = ctl_of_widget(w);
    return c ? c->caption : w->windowTitle();
}
static vb_i64 u_GetWindowTextA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    return put_astr(&a[1], A(&a[2]), window_text(widget_of_hwnd((vb_i32)A(&a[0]))));
}
static vb_i64 u_GetWindowTextLengthA(vb_i32 argc, vb_dllarg *a)
{
    return argc ? window_text(widget_of_hwnd((vb_i32)A(&a[0]))).size() : 0;
}
static vb_i64 u_SetWindowTextA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    if (sys_settext_h((vb_i32)A(&a[0]), astr(&a[1]))) return 1;
    QWidget *w = widget_of_hwnd((vb_i32)A(&a[0]));
    {   /* a window inside a UserControl (the Edit of its own ComboBox ...): its text, never the UC's Text again */
        Ctl *k = w ? ctl_of_widget(w) : nullptr;
        if (k && k->kind == K_USER && k->w != w) {
            QString t = astr(&a[1]);
            if (auto *e = qobject_cast<QLineEdit *>(w)) e->setText(t);
            else if (auto *e = qobject_cast<QPlainTextEdit *>(w)) e->setPlainText(t);
            else if (auto *e = qobject_cast<QTextEdit *>(w)) e->setPlainText(t);
            else if (auto *b = qobject_cast<QAbstractButton *>(w)) b->setText(t);
            else if (auto *l = qobject_cast<QLabel *>(w)) l->setText(t);
            else w->setWindowTitle(t);
            return 1;
        }
    }
    vbobj o = obj_of_hwnd((vb_i32)A(&a[0]));
    if (!o) return 0;
    vb_i32 mk = vb_mark();
    vbvar v = vb_v_s(vs(astr(&a[1])));
    bool text = qobject_cast<QLineEdit *>(w) || qobject_cast<QPlainTextEdit *>(w) || qobject_cast<QTextEdit *>(w);
    vb_late_o(o, text ? "text" : "caption", VBM_LET, 1, &v);
    if (vb_errpend) vb_err_clear_pending();
    vb_release(mk);
    return 1;
}
static vb_i64 u_ShowWindow(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w) return 0;
    bool was = w->isVisible();
    int cmd = argc > 1 ? (int)A(&a[1]) : 1;
    QWidget *t = w->isWindow() ? w : w;
    switch (cmd) {
    case 0: t->hide(); break;
    case 2: case 6: case 7: case 11: if (t->isWindow()) t->showMinimized(); break;
    case 3: if (t->isWindow()) t->showMaximized(); else t->show(); break;
    case 9: if (t->isWindow()) t->showNormal(); else t->show(); break;
    default: t->show(); break;
    }
    return was;
}
static vb_i64 u_IsWindow(vb_i32 argc, vb_dllarg *a) { return argc && widget_of_hwnd((vb_i32)A(&a[0])) ? 1 : 0; }
static vb_i64 u_IsWindowVisible(vb_i32 argc, vb_dllarg *a) { QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr; return w && w->isVisible(); }
static vb_i64 u_IsWindowEnabled(vb_i32 argc, vb_dllarg *a)   /* (a form under a modal form: disabled, as VB6) */
{ QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr; return w && w->isEnabled() && !form_widget_blocked(w); }
static vb_i64 u_IsIconic(vb_i32 argc, vb_dllarg *a) { QWidget *w = argc ? top_of_hwnd((vb_i32)A(&a[0])) : nullptr; return w && w->isMinimized(); }
static vb_i64 u_IsZoomed(vb_i32 argc, vb_dllarg *a) { QWidget *w = argc ? top_of_hwnd((vb_i32)A(&a[0])) : nullptr; return w && w->isMaximized(); }
static vb_i64 u_EnableWindow(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc > 1 ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w) return 0;
    bool was = !w->isEnabled();
    w->setEnabled(A(&a[1]) != 0);
    return was;
}
static vb_i64 u_MoveWindow(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc >= 5 ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w) return 0;
    int x = (int)A(&a[1]), y = (int)A(&a[2]), cx = (int)A(&a[3]), cy = (int)A(&a[4]);
#ifndef _WIN32
    if (auto *fw = dynamic_cast<FormWidget *>(w)) {     /* a form: Left / Top / Width / Height as VB6 reads them after it */
        FormState *st = fstate(fw->form);
        if (w->isWindow() && !st->mdichild && st->wstate == 0) {
            QSize mx = max_window();
            cx = std::min(cx, mx.width()); cy = std::min(cy, mx.height());
            if (cx != (int)(st->winw / TPP) || cy != (int)(st->winh / TPP))   /* (the same pixels: Width / Height stay) */
                set_window(fw->form, cx * TPP, cy * TPP, true);
            st->left = x * TPP; st->top = y * TPP;
            move_window(st);
            return 1;
        }
    }
#endif
    if (w->isWindow()) {
        QRect fg = w->frameGeometry(), g = w->geometry();
        QSize mx = max_window();
        cx = std::min(cx, mx.width()); cy = std::min(cy, mx.height());
        w->move(x, y);
        w->resize(std::max(1, cx - (fg.width() - g.width())), std::max(1, cy - (fg.height() - g.height())));
    } else w->setGeometry(x, y, cx, sys_clamp_cy(w, cy));
    return 1;
}
static vb_i64 u_BringWindowToTop(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc ? top_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w) return 0;
    w->raise(); w->activateWindow();
    return 1;
}
static vb_i64 u_GetParent(vb_i32 argc, vb_dllarg *a)
{
    if (ApiWnd *aw = argc ? apiwnd((vb_i32)A(&a[0])) : nullptr) return wnd_parent(aw);
    QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w || w->isWindow()) return 0;
    for (QWidget *p = w->parentWidget(); p; p = p->parentWidget()) {
        if (dynamic_cast<FormWidget *>(p)) return hwnd_of(p);
        Ctl *c = ctl_of_widget(p);
        if (c && c->w == p) return hwnd_of(p);
    }
    return 0;
}
/* GetAncestor(hwnd, GA_PARENT 1 / GA_ROOT 2 / GA_ROOTOWNER 3) */
static vb_i64 u_GetAncestor(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 how = (vb_i32)A(&a[1]);
    if (how == 1) return u_GetParent(argc, a);
    QWidget *w = widget_of_hwnd((vb_i32)A(&a[0]));
    if (!w) return 0;
    QWidget *top = nullptr;
    for (QWidget *p = w; p; p = p->parentWidget()) if (dynamic_cast<FormWidget *>(p) || p->isWindow()) { top = p; if (p->isWindow()) break; }
    return top ? hwnd_of(top) : 0;
}
static vb_i64 u_SetParent(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc > 1 ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    QWidget *p = argc > 1 ? widget_of_hwnd((vb_i32)A(&a[1])) : nullptr;
    if (!w) return 0;
    vb_i64 old = u_GetParent(1, a);
    if (p) {
        QWidget *host = client_of(p);
        bool vis = w->isVisible();
        QPoint at = w->isWindow() ? QPoint(0, 0) : w->pos();
        w->setParent(host);
        w->move(at);
        if (vis) w->show();
    } else if (!A(&a[1]) && !w->isWindow() && (apiwnd((vb_i32)A(&a[0])) || sys_is((vb_i32)A(&a[0])))) {
        /* SetParent h, 0: a window of the desktop, where its place is of the screen (fafalone's ucPrinterComboEx: its
           drop-down list, a ListView, shown under the combo box with SetWindowPos) */
        bool vis = !w->isHidden();
        QPoint at = w->mapToGlobal(QPoint(0, 0));
        w->setParent(nullptr, Qt::Tool | Qt::FramelessWindowHint);
        w->move(at);
        if (vis) w->show();
    }
    return old ? old : 1;
}
static vb_i64 u_DestroyWindow(vb_i32 argc, vb_dllarg *a)
{
    if (ApiWnd *aw = argc ? apiwnd((vb_i32)A(&a[0])) : nullptr) { wnd_destroy(aw); return 1; }
    if (argc && sys_destroy((vb_i32)A(&a[0]))) return 1;
    QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w) return 0;
    if (w->isWindow()) w->close(); else w->hide();
    return 1;
}
static vb_i64 u_CloseWindow(vb_i32 argc, vb_dllarg *a) { QWidget *w = argc ? top_of_hwnd((vb_i32)A(&a[0])) : nullptr; if (w) w->showMinimized(); return w != nullptr; }
static vb_i64 u_FlashWindow(vb_i32 argc, vb_dllarg *a) { QWidget *w = argc ? top_of_hwnd((vb_i32)A(&a[0])) : nullptr; if (w) QApplication::alert(w, 1000); return 0; }
static vb_i64 u_GetWindow(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc > 1 ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w) return 0;
    int cmd = (int)A(&a[1]);
    if (cmd == 5) {                             /* GW_CHILD: the first control */
        for (QWidget *c : client_of(w)->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
            Ctl *k = ctl_of_widget(c);
            if (k && k->w == c) return hwnd_of(c);
        }
        return 0;
    }
    if (cmd == 4) {                             /* GW_OWNER: a form's owner (Show vbModal, owner / Show 0, owner) */
        if (w->isWindow()) { QWidget *ow = form_widget_owner(w); return ow ? hwnd_of(ow) : 0; }
        return u_GetParent(1, a);
    }
    return 0;
}
static bool class_name_of(vb_i32 h, QString *out);
static vb_i64 u_GetClassNameA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    QString n;
    if (!class_name_of((vb_i32)A(&a[0]), &n)) return 0;
    return put_astr(&a[1], A(&a[2]), n);
}
#ifdef _WIN32
/* (Phase 59b) GetClassNameW of a window of the program on Windows (user32's knows no such number: wqweto's
   ctxOwnerDrawCombo found no "ThunderRT6ComboBox" in its WH_CBT hook) */
static vb_i64 u_GetClassNameW(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    QString n;
    int cap = (int)A(&a[2]);
    if (cap <= 0 || !class_name_of((vb_i32)A(&a[0]), &n)) return 0;
    vb_wchar *p = (vb_wchar *)vb_dllarg_ptr(&a[1], cap * 2);
    if (!p) return 0;
    int k = std::min((int)n.size(), cap - 1);
    for (int i = 0; i < k; i++) p[i] = (vb_wchar)n[i].unicode();
    p[k] = 0;
    return k;
}
#endif
static bool class_name_of(vb_i32 h, QString *out)
{
    QWidget *w = widget_of_hwnd(h);
    if (!w) return false;
    QString n = "ThunderRT6FormDC";
    if (sys_classname(h, &n)) { *out = n; return true; }
    if (ApiWnd *aw = apiwnd(h)) n = wnd_class(aw);
    else if (!dynamic_cast<FormWidget *>(w)) {
        Ctl *c = ctl_of_widget(w);
        n = c ? "ThunderRT6" + QString::fromStdString(c->type) : "Static";
        if (c && c->kind == K_TEXT) n = "ThunderRT6TextBox";
        if (w->property("vbuctl").isValid()) n = "ThunderRT6UserControlDC";   /* (a UserControl's own window, Phase 59b) */
        /* the parts of a combo box: its text box and its list (Phase 59: CBT's HCBT_CREATEWND, GetComboBoxInfo) */
        for (QWidget *p = w->parentWidget(); p && (!c || c->w != w); p = p->parentWidget())
            if (auto *cb = qobject_cast<QComboBox *>(p)) {
                if (cb->lineEdit() == w) n = "Edit";
                else if (cb->view() == w) n = "ComboLBox";
                break;
            }
    }
    *out = n;
    return true;
}
static vb_i64 u_WindowFromPoint(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 0;
    QPoint p = argc >= 2 ? QPoint((int)A(&a[0]), (int)A(&a[1])) : cursor_pos;
    for (QWidget *w = QApplication::widgetAt(p); w; w = w->parentWidget()) {
        if (dynamic_cast<FormWidget *>(w)) return hwnd_of(w);
        Ctl *c = ctl_of_widget(w);
        if (c && c->w == w) return hwnd_of(w);
    }
    return 0;
}
static vb_i64 u_GetFocus(vb_i32, vb_dllarg *)
{
    for (QWidget *w = QApplication::focusWidget(); w; w = w->parentWidget()) {
        if (w->property("lbsyswnd").toBool()) return hwnd_of(w);   /* (a window of CreateWindowEx: winapi_ctl.inc) */
        Ctl *c = ctl_of_widget(w);
        if (c && c->w == w) return hwnd_of(w);
        if (dynamic_cast<FormWidget *>(w)) return hwnd_of(w);
    }
    return 0;
}
static vb_i64 u_SetFocus(vb_i32 argc, vb_dllarg *a)
{
    vb_i64 old = u_GetFocus(0, nullptr);
    QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (w) { w->activateWindow(); w->setFocus(); }
    return old;
}
static vb_i32 capture_hwnd;
static vb_i64 u_SetCapture(vb_i32 argc, vb_dllarg *a) { vb_i32 old = capture_hwnd; capture_hwnd = argc ? (vb_i32)A(&a[0]) : 0; return old; }
static vb_i64 u_GetCapture(vb_i32, vb_dllarg *) { return capture_hwnd; }
static vb_i64 u_ReleaseCapture(vb_i32, vb_dllarg *) { capture_hwnd = 0; return 1; }
/* a control of CreateWindowEx (a tree, a list): its rows drawn again too - InvalidateRect of the window of the control
   reaches what the QTreeWidget inside shows (vbAccelerator's ColumnTreeView: its columns after the header changes) */
static void api_inner_update(QWidget *w, bool now)
{
    if (!w->property("lbapiwnd").toBool()) return;
    for (QAbstractScrollArea *sa : w->findChildren<QAbstractScrollArea *>(QString(), Qt::FindDirectChildrenOnly)) {
        if (now) sa->viewport()->repaint(); else sa->viewport()->update();
    }
}
static vb_i64 u_InvalidateRect(vb_i32 argc, vb_dllarg *a)
{
    if (argc && wnd_invalidate((vb_i32)A(&a[0]), argc > 2 ? A(&a[2]) != 0 : true)) return 1;
    QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (w) {
        w->update(); api_inner_update(w, false);
        if (auto *sa = qobject_cast<QAbstractScrollArea *>(w)) sa->viewport()->update();   /* (a list: its items - the
                                                   dropped list of a combo box, ComboLBox: wqweto's PrintersCombo) */
    }
    return 1;
}
static vb_i64 u_RedrawWindow(vb_i32 argc, vb_dllarg *a)   /* (hWnd, lprcUpdate, hrgnUpdate, flags) */
{
    vb_i32 h = argc ? (vb_i32)A(&a[0]) : 0, fl = argc > 3 ? (vb_i32)A(&a[3]) : 0;
    if (apiwnd(h)) {
        if (fl & 1) wnd_invalidate(h, (fl & 4) != 0);          /* RDW_INVALIDATE, RDW_ERASE */
        if (fl & 0x100) wnd_update(h);                         /* RDW_UPDATENOW */
        return 1;
    }
    return u_InvalidateRect(argc ? 1 : 0, a);
}
static vb_i64 u_UpdateWindow(vb_i32 argc, vb_dllarg *a)
{
    if (argc && wnd_update((vb_i32)A(&a[0]))) return 1;
    QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (w) { w->repaint(); api_inner_update(w, true); }
    return 1;
}
static QPointer<QWidget> locked_window;
static vb_i64 u_LockWindowUpdate(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (locked_window) { locked_window->setUpdatesEnabled(true); locked_window = nullptr; }
    if (w) { w->setUpdatesEnabled(false); locked_window = w; }
    return 1;
}
static vb_i64 u_EnumWindows(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 0;
    vb_i64 proc = A(&a[0]);
    vb_i32 lp = argc > 1 ? (vb_i32)A(&a[1]) : 0;
    if (!vb_callback_fn(proc)) return 0;
    std::vector<vb_i32> hs;
    for (vbobj f : loaded_forms) if (fstate(f)->w) hs.push_back(hwnd_of(fstate(f)->w));
    wnd_tops(hs);
    for (vb_i32 h : hs) {
        vb_i32 args[2] = { h, lp };
        if (!vb_callback(proc, 2, args) || vb_errpend) break;
    }
    return 1;
}
static vb_i64 u_EnumChildWindows(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    QWidget *w = widget_of_hwnd((vb_i32)A(&a[0]));
    vb_i64 proc = A(&a[1]);
    vb_i32 lp = argc > 2 ? (vb_i32)A(&a[2]) : 0;
    if (!w || !vb_callback_fn(proc)) return 0;
    std::vector<vb_i32> hs;
    for (QWidget *c : w->findChildren<QWidget *>()) { Ctl *k = ctl_of_widget(c); if (k && k->w == c) hs.push_back(hwnd_of(c)); }
    for (vb_i32 h : hs) {
        vb_i32 args[2] = { h, lp };
        if (!vb_callback(proc, 2, args) || vb_errpend) break;
    }
    return 1;
}

/* window styles: GetWindowLong / SetWindowLong; WS_EX_LAYERED + SetLayeredWindowAttributes */
static std::map<vb_i32, std::map<int, vb_i32>> wlongs;
static vb_i32 default_wlong(QWidget *w, int idx)
{
    bool top = w && w->isWindow();
    switch (idx) {
    case -16: return top ? (vb_i32)0x16CF0000 : (vb_i32)0x56010000;     /* GWL_STYLE */
    case -20: return top ? 0x00040100 : 0;                               /* GWL_EXSTYLE */
    case -4: return (vb_i32)orig_token(hwnd_of(w));   /* GWL_WNDPROC: a number of its own (Windows: a real procedure) */
    case -6: return 0x00400000;                                          /* GWL_HINSTANCE */
    case -8: case -12: return 0;
    }
    return 0;
}
static vb_i64 u_GetWindowLongA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    int idx = (int)A(&a[1]);
    vb_i64 r;
    if (wnd_getlong(h, idx, &r)) return r;
    if (sys_getlong(h, idx, &r)) return r;
    QWidget *w = widget_of_hwnd(h);
    if (!w) return 0;
    auto it = wlongs[h].find(idx);
    return it != wlongs[h].end() ? it->second : default_wlong(w, idx);
}
static void vbcombo_od(QComboBox *cb, vb_i32 h);   /* (odlist.inc: a VB ComboBox made owner-drawn) */
static bool vbcombo_od_msg(QComboBox *cb, vb_u32 msg, vb_i64 wp, vb_i64 lp, vb_i64 *r);
static vb_i64 u_SetWindowLongA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    vb_i32 h = (vb_i32)A(&a[0]), v = (vb_i32)A(&a[2]);
    int idx = (int)A(&a[1]);
    { vb_i64 r; if (wnd_setlong(h, idx, v, &r)) return r; }
    { vb_i64 r; if (sys_setlong(h, idx, v, &r)) return r; }
    QWidget *w = widget_of_hwnd(h);
    if (!w) return 0;
    vb_i32 old = (vb_i32)u_GetWindowLongA(2, a);
    wlongs[h][idx] = v;
    if (idx == -4) sub_wndproc_set(h, v);       /* GWL_WNDPROC: the messages to the program's procedure */
    if (idx == -16 && (v & 0x30) && !(old & 0x30))   /* CBS_OWNERDRAWFIXED / VARIABLE of a VB ComboBox (Phase 59b) */
        if (auto *cb = qobject_cast<QComboBox *>(w)) if (ctl_of_widget(cb)) vbcombo_od(cb, h);
    QWidget *t = w->window();
    if (idx == -16 && w->isWindow()) {
        bool caption = (v & 0x00C00000) != 0, was = (old & 0x00C00000) != 0;
        if (caption != was) {
            bool vis = t->isVisible();
            t->setWindowFlag(Qt::FramelessWindowHint, !caption);
            if (vis) t->show();
        }
    }
    if ((idx == -16 || idx == -20) && !w->isWindow() && w->property("vbuctl").isValid()) {
        /* a UserControl's window: its border by WS_BORDER / WS_EX_CLIENTEDGE / WS_EX_STATICEDGE (Krool's
           ComCtlsChangeBorderStyle - the sunken box of his IPAddress) */
        auto &wl = wlongs[h];
        vb_i32 st = idx == -16 ? v : (wl.count(-16) ? wl[-16] : 0);
        vb_i32 ex = idx == -20 ? v : (wl.count(-20) ? wl[-20] : 0);
        /* (a frame over the canvas, the canvas inside it as the client area of Windows; the themed edge of
           comctl32 6: one line of #ABADB3; WS_BORDER: a dark one) */
        int m = (ex & 0x200) ? 2 : ((ex & 0x20000) || (st & 0x800000)) ? 1 : 0;
        QFrame *fr = w->findChild<QFrame *>("lbucframe", Qt::FindDirectChildrenOnly);
        if (m && !fr) {
            fr = new QFrame(w);
            fr->setObjectName("lbucframe");
            fr->setAttribute(Qt::WA_TransparentForMouseEvents);
            struct Fit : QObject {
                QPointer<QFrame> f; explicit Fit(QFrame *x, QObject *p) : QObject(p), f(x) {}
                bool eventFilter(QObject *o, QEvent *e) override
                {
                    if (f && (e->type() == QEvent::Resize || e->type() == QEvent::Show || e->type() == QEvent::ChildAdded)) {
                        f->setGeometry(static_cast<QWidget *>(o)->rect());
                        f->raise();
                    }
                    return false;
                }
            };
            w->installEventFilter(new Fit(fr, w));
        }
        if (fr) {
            QPalette p = fr->palette();
            p.setColor(QPalette::WindowText, (ex & 0x200) ? QColor(0xAB, 0xAD, 0xB3) : QColor(0x64, 0x64, 0x64));
            fr->setPalette(p);
            fr->setFrameStyle(m ? QFrame::Box | QFrame::Plain : QFrame::NoFrame);
            fr->setLineWidth(1);
            fr->setGeometry(w->rect());
            fr->setVisible(m != 0);
            fr->raise();
        }
        if (QLayout *lay = w->layout()) lay->setContentsMargins(m, m, m, m);
    }
    if (idx == -20 && w->isWindow() && ((v ^ old) & 0x8)) {   /* WS_EX_TOPMOST */
        bool vis = t->isVisible();
        t->setWindowFlag(Qt::WindowStaysOnTopHint, v & 0x8);
        if (vis) t->show();
    }
    return old;
}
static vb_i64 u_SetLayeredWindowAttributes(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    QWidget *w = top_of_hwnd((vb_i32)A(&a[0]));
    if (!w) return 0;
    long key = (long)A(&a[1]);
    int alpha = (int)A(&a[2]) & 0xFF, flags = (int)A(&a[3]);
    if (flags & 2) w->setWindowOpacity(alpha / 255.0);
    if (flags & 1) {                            /* LWA_COLORKEY: the pixels of that color are holes */
        auto *fw = dynamic_cast<FormWidget *>(w);
        if (fw) {
            FormState *st = fstate(fw->form);
            QImage img = w->grab().toImage();
            if (!img.isNull()) {
                QBitmap m = QBitmap::fromImage(img.createMaskFromColor(qcolor(key & 0xFFFFFF).rgb(), Qt::MaskOutColor));
                w->setMask(m);
            }
            (void)st;
        }
    }
    return 1;
}

/* the system menu: a handle; removing its items changes nothing on Linux */
static vb_i64 u_GetSystemMenu(vb_i32 argc, vb_dllarg *a) { return argc ? (0x00A00000 | ((vb_i32)A(&a[0]) & 0xFFFF)) : 0; }
#ifdef _WIN32
static vb_i64 u_GetMenuItemID(vb_i32 argc, vb_dllarg *a) { return u_GetMenuItemIDF(argc, a); }   /* (Phase 62b) */
#else
static vb_i64 u_GetMenuItemID(vb_i32, vb_dllarg *) { return -1; }
#endif
static vb_i64 u_ShowCursor(vb_i32 argc, vb_dllarg *a)
{
    static int count = 0;
    bool show = argc && A(&a[0]);
    int before = count;
    count += show ? 1 : -1;
    if (before >= 0 && count < 0) QApplication::setOverrideCursor(Qt::BlankCursor);
    if (before < 0 && count >= 0) QApplication::restoreOverrideCursor();
    return count;
}
static vb_i64 u_SystemParametersInfoA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    int action = (int)A(&a[0]);
    if (action == 0x30) {                       /* SPI_GETWORKAREA: a RECT */
        vb_i32 *r = (vb_i32 *)vb_dllarg_ptr(&a[2], 16);
        QScreen *s = QGuiApplication::primaryScreen();
        QRect g = s ? s->availableGeometry() : QRect(0, 0, 1024, 738);
        if (r) { r[0] = g.left(); r[1] = g.top(); r[2] = g.right() + 1; r[3] = g.bottom() + 1; }
        return 1;
    }
    if (action == 0x10 || action == 0x72 || action == 0x26) {   /* SPI_GETSCREENSAVEACTIVE, ... a BOOL */
        vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[2], 4);
        if (p) *p = 0;
    }
    return 1;                                   /* SPI_SETDESKWALLPAPER and the rest: done */
}
static long sys_color(int i)
{
    if (dark_theme && i >= 0 && i < (int)(sizeof sys_dark / sizeof sys_dark[0])) {   /* the dark theme */
        unsigned rgb = sys_dark[i];
        return (long)(((rgb >> 16) & 255) | (rgb & 0xFF00) | ((rgb & 255) << 16));
    }
    QPalette p = QApplication::palette();
    auto vbc = [](const QColor &c) { return (long)(c.red() | (c.green() << 8) | (c.blue() << 16)); };
    switch (i) {
    case 1: return 0x6B5B3A;                    /* COLOR_BACKGROUND */
    case 2: return 0xD1B499; case 3: return 0xDBCDBF;   /* active / inactive caption */
    case 4: return vbc(p.color(QPalette::Window));      /* COLOR_MENU */
    case 5: return vbc(p.color(QPalette::Base));        /* COLOR_WINDOW */
    case 6: return 0x646464;
    case 7: case 8: return vbc(p.color(QPalette::Text));
    case 9: return 0;
    case 10: case 11: return 0xB4B4B4;
    case 12: return 0xABABAB;
    case 13: return vbc(p.color(QPalette::Highlight));
    case 14: return vbc(p.color(QPalette::HighlightedText));
    case 15: return vbc(p.color(QPalette::Button));     /* COLOR_BTNFACE */
    case 16: return vbc(p.color(QPalette::Mid));
    case 17: return 0x6D6D6D;
    case 18: return vbc(p.color(QPalette::ButtonText));
    case 19: return 0x544E43;
    case 20: return 0xFFFFFF;
    case 21: return vbc(p.color(QPalette::Shadow));
    case 22: return vbc(p.color(QPalette::Light));
    case 23: return 0;
    case 24: return 0xE1FFFF;                   /* COLOR_INFOBK */
    case 26: return 0xCC6600;                   /* COLOR_HOTLIGHT */
    case 27: return 0xEAD1B9; case 28: return 0xF2E4D7;
    }
    return 0;
}
static vb_i64 u_GetSysColor(vb_i32 argc, vb_dllarg *a) { return argc ? sys_color((int)A(&a[0]) & 0xFF) : 0; }
static vb_i64 o_OleTranslateColor(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0x80070057;
    vb_i32 c = (vb_i32)A(&a[0]);
    vb_i32 *out = (vb_i32 *)vb_dllarg_ptr(&a[2], 4);
    long v = (c & 0x80000000) ? sys_color(c & 0xFF) : (long)(c & 0xFFFFFF);
    if (out) *out = (vb_i32)v;
    return 0;
}

/* ---------------------------------------------------------------- SendMessage to the controls */
static QAbstractScrollArea *scroll_of(QWidget *w) { return qobject_cast<QAbstractScrollArea *>(w); }
static vb_i64 send_message(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    QWidget *w = widget_of_hwnd(h);
    if (!w) return 0;
    { vb_i64 r; if (sys_send(h, msg, wp, lpa, &r)) return r; }
    auto lp_int = [&]() -> vb_i64 { return lpa ? A(lpa) : 0; };
    auto lp_text = [&]() -> QString { return lpa ? astr(lpa) : QString(); };
    QWidget *top = w->window();
    switch (msg) {
    case 0xA1:                                  /* WM_NCLBUTTONDOWN, HTCAPTION: the user drags the window */
        if (wp == 2 && top->windowHandle()) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
            top->windowHandle()->startSystemMove();
#endif
        }
        return 0;
    case 0x112:                                 /* WM_SYSCOMMAND */
        switch (wp & 0xFFF0) {
        case 0xF010:
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
            if (top->windowHandle()) top->windowHandle()->startSystemMove();
#endif
            return 0;
        case 0xF060: top->close(); return 0;
        case 0xF020: top->showMinimized(); return 0;
        case 0xF030: top->showMaximized(); return 0;
        case 0xF120: top->showNormal(); return 0;
        }
        return 0;
    case 0x10: top->close(); return 0;          /* WM_CLOSE */
    case 0x0B: w->setUpdatesEnabled(wp != 0); if (wp) w->update(); return 0;   /* WM_SETREDRAW */
    case 0x0C: {                                /* WM_SETTEXT */
        vb_dllarg args[2] = { { VBD_INT, h, 0, 0, 0 }, lpa ? *lpa : vb_dllarg{ VBD_INT, 0, 0, 0, 0 } };
        return u_SetWindowTextA(2, args);
    }
    case 0x0D: return lpa ? put_astr(lpa, wp, window_text(w)) : 0;   /* WM_GETTEXT */
    case 0x0E: return window_text(w).size();   /* WM_GETTEXTLENGTH */
    }
    /* the ProgressBar of MSCOMCTL (its hWnd): its colours (SimplyVBUnit's runner: green, red, yellow) */
    if (auto *pb = qobject_cast<QProgressBar *>(w)) {
        if (msg == 0x409 || msg == 0x2001) {    /* PBM_SETBARCOLOR, PBM_SETBKCOLOR (CCM_SETBKCOLOR) */
            QPalette p = pb->palette();
            QPalette::ColorRole role = msg == 0x409 ? QPalette::Highlight : QPalette::Base;
            vb_i64 lp = lp_int();
            if ((vb_u32)lp == 0xFF000000u) p.setColor(role, QApplication::palette().color(role));   /* CLR_DEFAULT */
            else p.setColor(role, qcolor((long)(lp & 0xFFFFFF)));
            pb->setPalette(p);
            return 0xFF000000;                  /* (the colour before: CLR_DEFAULT) */
        }
    }
    /* text boxes */
    auto *le = qobject_cast<QLineEdit *>(w);
    auto *pe = qobject_cast<QPlainTextEdit *>(w);
    auto *te = qobject_cast<QTextEdit *>(w);
    if (le || pe || te) {
        QString text = le ? le->text() : pe ? pe->toPlainText() : te->toPlainText();
        auto cursor = [&]() { return pe ? pe->textCursor() : te->textCursor(); };
        auto line_start = [&](int line) { int p = 0; for (int i = 0; i < line; i++) { int n = text.indexOf('\n', p); if (n < 0) return -1; p = n + 1; } return p; };
        switch (msg) {
        case 0x300: if (le) le->cut(); else if (pe) pe->cut(); else te->cut(); return 0;
        case 0x301: if (le) le->copy(); else if (pe) pe->copy(); else te->copy(); return 0;
        case 0x302: {                           /* WM_PASTE: the text of the clipboard (no clipboard owner: nothing) */
            QString t = QGuiApplication::clipboard()->text();
            if (le) le->insert(t); else if (pe) pe->insertPlainText(t); else te->insertPlainText(t);
            return 0;
        }
        case 0x303: if (le) le->del(); else { QTextCursor c = cursor(); c.removeSelectedText(); } return 0;
        case 0x304: case 0xC7: if (le) le->undo(); else if (pe) pe->undo(); else te->undo(); return 1;
        case 0xC6: return le ? le->isUndoAvailable() : pe ? pe->document()->isUndoAvailable() : te->document()->isUndoAvailable();
        case 0xCD: if (pe) pe->document()->clearUndoRedoStacks(); else if (te) te->document()->clearUndoRedoStacks(); return 0;
        case 0xB1: {                            /* EM_SETSEL */
            int s = (int)wp, e = (int)lp_int();
            if (s < 0) { if (le) le->deselect(); return 0; }
            if (e < 0 || e > text.size()) e = text.size();
            if (le) le->setSelection(s, e - s);
            else { QTextCursor c = cursor(); c.setPosition(s); c.setPosition(e, QTextCursor::KeepAnchor); if (pe) pe->setTextCursor(c); else te->setTextCursor(c); }
            return 0;
        }
        case 0xB0: {                            /* EM_GETSEL */
            int s = le ? (le->hasSelectedText() ? le->selectionStart() : le->cursorPosition()) : cursor().selectionStart();
            int e = le ? s + le->selectedText().size() : cursor().selectionEnd();
            return (s & 0xFFFF) | ((vb_i64)(e & 0xFFFF) << 16);
        }
        case 0xB7: if (pe) pe->ensureCursorVisible(); else if (te) te->ensureCursorVisible(); return 0;   /* EM_SCROLLCARET */
        case 0xBA: return le ? 1 : text.count('\n') + 1;    /* EM_GETLINECOUNT */
        case 0xBB: {                            /* EM_LINEINDEX */
            int line = (int)wp;
            if (line < 0) line = text.left(le ? le->cursorPosition() : cursor().position()).count('\n');
            return line_start(line);
        }
        case 0xC1: {                            /* EM_LINELENGTH (wp: a character of the line) */
            int p = (int)wp < 0 ? 0 : (int)wp, s = text.lastIndexOf('\n', p - 1) + 1, e = text.indexOf('\n', s);
            return (e < 0 ? text.size() : e) - s;
        }
        case 0xC9: {                            /* EM_LINEFROMCHAR */
            int p = (int)wp < 0 ? (le ? le->cursorPosition() : cursor().position()) : (int)wp;
            return text.left(p).count('\n');
        }
        case 0xC4: {                            /* EM_GETLINE: lParam a buffer with its size in the first word */
            int s = line_start((int)wp);
            if (s < 0 || !lpa) return 0;
            int e = text.indexOf('\n', s);
            QString line = text.mid(s, (e < 0 ? text.size() : e) - s);
            if (line.endsWith('\r')) line.chop(1);
            char *b = vb_dllarg_str(lpa);
            int room = b ? (int)((unsigned char)b[0] | ((unsigned char)b[1] << 8)) : 0;
            if (room <= 0) room = 1024;
            vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(line), &an);
            if (an > room) an = room;
            if (b) memcpy(b, t, (size_t)an);
            vb_release(mk);
            return an;
        }
        case 0xB6: {                            /* EM_LINESCROLL */
            QAbstractScrollArea *sa = scroll_of(w);
            if (sa) sa->verticalScrollBar()->setValue(sa->verticalScrollBar()->value() + (int)lp_int());
            return 1;
        }
        case 0xCE: { QAbstractScrollArea *sa = scroll_of(w); return sa ? sa->verticalScrollBar()->value() : 0; }   /* EM_GETFIRSTVISIBLELINE */
        case 0xCF: if (le) le->setReadOnly(wp); else if (pe) pe->setReadOnly(wp); else te->setReadOnly(wp); return 1;
        case 0xC5: if (le) le->setMaxLength(wp > 0 ? (int)wp : 32767); return 0;    /* EM_LIMITTEXT */
        case 0xCC: if (le) le->setEchoMode(wp ? QLineEdit::Password : QLineEdit::Normal); return 0;
        case 0xB8: return le ? le->isModified() : pe ? pe->document()->isModified() : te->document()->isModified();
        case 0xB9: if (le) le->setModified(wp); else if (pe) pe->document()->setModified(wp); else te->document()->setModified(wp); return 0;
        case 0xC2: {                            /* EM_REPLACESEL */
            QString t = lp_text();
            if (le) le->insert(t); else { QTextCursor c = cursor(); c.insertText(t); }
            return 0;
        }
        case 0x115: case 0x114: {               /* WM_VSCROLL / WM_HSCROLL */
            QAbstractScrollArea *sa = scroll_of(w);
            if (!sa) return 0;
            QScrollBar *sb = msg == 0x115 ? sa->verticalScrollBar() : sa->horizontalScrollBar();
            switch (wp & 0xFFFF) {
            case 0: sb->triggerAction(QAbstractSlider::SliderSingleStepSub); break;
            case 1: sb->triggerAction(QAbstractSlider::SliderSingleStepAdd); break;
            case 2: sb->triggerAction(QAbstractSlider::SliderPageStepSub); break;
            case 3: sb->triggerAction(QAbstractSlider::SliderPageStepAdd); break;
            case 6: sb->setValue(sb->minimum()); break;
            case 7: sb->setValue(sb->maximum()); break;
            }
            return 0;
        }
        }
        return 0;
    }
    /* list boxes */
    if (auto *lw = qobject_cast<QListWidget *>(w)) {
        auto find = [&](bool exact) -> vb_i64 {
            QString t = lp_text();
            int start = (int)wp, n = lw->count();
            for (int k = 1; k <= n; k++) {
                int i = (start + k) % n;
                if (start < 0) i = k - 1;
                QString it = lw->item(i)->text();
                if (exact ? it.compare(t, Qt::CaseInsensitive) == 0 : it.startsWith(t, Qt::CaseInsensitive)) return i;
            }
            return -1;
        };
        switch (msg) {
        case 0x18B: return lw->count();         /* LB_GETCOUNT */
        case 0x188: return lw->currentRow();    /* LB_GETCURSEL */
        case 0x186: lw->setCurrentRow((int)wp); return wp < lw->count() ? wp : -1;   /* LB_SETCURSEL */
        case 0x18F: return find(false);         /* LB_FINDSTRING */
        case 0x1A2: return find(true);          /* LB_FINDSTRINGEXACT */
        case 0x18C: { vb_i64 i = find(false); if (i >= 0) lw->setCurrentRow((int)i); return i; }   /* LB_SELECTSTRING */
        case 0x18E: { QListWidgetItem *it = lw->itemAt(0, 0); return it ? lw->row(it) : 0; }      /* LB_GETTOPINDEX */
        case 0x197: if (wp >= 0 && wp < lw->count()) lw->scrollToItem(lw->item((int)wp), QAbstractItemView::PositionAtTop); return 0;
        case 0x189: return wp >= 0 && wp < lw->count() && lpa ? put_astr(lpa, 1 << 20, lw->item((int)wp)->text()) : -1;
        case 0x18A: return wp >= 0 && wp < lw->count() ? lw->item((int)wp)->text().size() : -1;
        case 0x187: return wp >= 0 && wp < lw->count() && lw->item((int)wp)->isSelected();   /* LB_GETSEL */
        case 0x190: return lw->selectedItems().size();                                       /* LB_GETSELCOUNT */
        case 0x185: {                           /* LB_SETSEL */
            int i = (int)lp_int();
            for (int k = 0; k < lw->count(); k++) if (i == -1 || k == i) lw->item(k)->setSelected(wp != 0);
            return 0;
        }
        case 0x1A1: return lw->count() ? lw->visualItemRect(lw->item(0)).height() : 16;      /* LB_GETITEMHEIGHT */
        case 0x194: lw->setHorizontalScrollBarPolicy(wp > lw->width() ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAsNeeded); return 0;
        case 0x115: if ((wp & 0xFFFF) == 7) lw->scrollToBottom(); else if ((wp & 0xFFFF) == 6) lw->scrollToTop(); return 0;
        }
        return 0;
    }
    /* combo boxes */
    if (auto *cb = qobject_cast<QComboBox *>(w)) {
        { vb_i64 r; if (vbcombo_od_msg(cb, msg, wp, lp_int(), &r)) return r; }   /* (an owner-drawn one: odlist.inc) */
        auto find = [&](bool exact) -> vb_i64 {
            QString t = lp_text();
            for (int i = (int)wp + 1 < 0 ? 0 : (int)wp + 1, k = 0; k < cb->count(); k++, i = (i + 1) % std::max(1, cb->count())) {
                QString it = cb->itemText(i);
                if (exact ? it.compare(t, Qt::CaseInsensitive) == 0 : it.startsWith(t, Qt::CaseInsensitive)) return i;
            }
            return -1;
        };
        switch (msg) {
        case 0x146: return cb->count();          /* CB_GETCOUNT */
        case 0x147: return cb->currentIndex();   /* CB_GETCURSEL */
        case 0x14E: cb->setCurrentIndex((int)wp); return wp < cb->count() ? wp : -1;
        case 0x14C: return find(false);          /* CB_FINDSTRING */
        case 0x158: return find(true);           /* CB_FINDSTRINGEXACT */
        case 0x14D: { vb_i64 i = find(false); if (i >= 0) cb->setCurrentIndex((int)i); return i; }
        case 0x14F: if (wp) cb->showPopup(); else cb->hidePopup(); return 1;   /* CB_SHOWDROPDOWN */
        case 0x157: return cb->view() && cb->view()->isVisible();            /* CB_GETDROPPEDSTATE */
        case 0x160: if (cb->view()) cb->view()->setMinimumWidth((int)wp); return wp;   /* CB_SETDROPPEDWIDTH */
        case 0x148: return wp >= 0 && wp < cb->count() && lpa ? put_astr(lpa, 1 << 20, cb->itemText((int)wp)) : -1;
        case 0x149: return wp >= 0 && wp < cb->count() ? cb->itemText((int)wp).size() : -1;
        case 0x141: if (cb->lineEdit()) cb->lineEdit()->setMaxLength(wp > 0 ? (int)wp : 32767); return 1;
        }
        return 0;
    }
    /* buttons */
    if (auto *b = qobject_cast<QAbstractButton *>(w)) {
        switch (msg) {
        case 0xF5: b->click(); return 0;        /* BM_CLICK */
        case 0xF0: return b->isChecked() ? 1 : 0;   /* BM_GETCHECK */
        case 0xF1: b->setChecked(wp != 0); return 0;
        }
        return 0;
    }
    /* the ListView (a QTreeWidget): column widths, grid lines, full-row select */
    if (auto *tv = qobject_cast<QTreeWidget *>(w)) {
        switch (msg) {
        case 0x101E:                            /* LVM_SETCOLUMNWIDTH */
            if (lp_int() < 0) tv->resizeColumnToContents((int)wp); else tv->setColumnWidth((int)wp, (int)lp_int());
            return 1;
        case 0x1004: return tv->topLevelItemCount();   /* LVM_GETITEMCOUNT */
        case 0x1036: case 0x1037: return 0;     /* LVM_SET/GETEXTENDEDLISTVIEWSTYLE */
        }
        return 0;
    }
    /* clicks sent to a control */
    if (msg == 0x201 || msg == 0x202) {
        QPoint at(lp_int() & 0xFFFF, (lp_int() >> 16) & 0xFFFF);
        QMouseEvent ev(msg == 0x201 ? QEvent::MouseButtonPress : QEvent::MouseButtonRelease, at, w->mapToGlobal(at),
                       Qt::LeftButton, msg == 0x201 ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(w, &ev);
    }
    return 0;
}
static vb_i64 u_SendMessageA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
#ifdef _WIN32
    /* (Phase 62b) a command / the opening of a menu of a menu of Windows on the form (the shared menu of an OLE object
       in place): to the window itself, as in VB6 */
    { vb_u32 m = (vb_u32)A(&a[1]); if ((m == 0x111 || m == 0x117) && wm_GetMenu(A(&a[0])))
        return wm_SendMessage(A(&a[0]), m, argc > 2 ? A(&a[2]) : 0, argc > 3 ? A(&a[3]) : 0, false); }
#endif
    { vb_i64 r; if (wnd_sendmsg(argc, a, &r)) return r; }
    { vb_i64 r; if (sub_send((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), argc > 2 ? A(&a[2]) : 0, argc > 3 ? &a[3] : nullptr, &r)) return r; }
    return send_message((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), argc > 2 ? A(&a[2]) : 0, argc > 3 ? &a[3] : nullptr);
}
static vb_i64 u_PostMessageA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
#ifdef _WIN32
    { vb_u32 m = (vb_u32)A(&a[1]); if ((m == 0x111 || m == 0x117) && wm_GetMenu(A(&a[0])))   /* (Phase 62b, as above) */
        return wm_SendMessage(A(&a[0]), m, argc > 2 ? A(&a[2]) : 0, argc > 3 ? A(&a[3]) : 0, true); }
#endif
    { vb_i64 r; if (wnd_postmsg(argc, a, &r)) return r; }
    vb_i32 h = (vb_i32)A(&a[0]); vb_u32 msg = (vb_u32)A(&a[1]);
    vb_i64 wp = argc > 2 ? A(&a[2]) : 0, lp = argc > 3 ? A(&a[3]) : 0;
    postq_push(h, msg, wp, lp);                 /* (winapi_wnd.inc: GetMessage / PeekMessage see it) */
    return 1;
}

/* ---------------------------------------------------------------- the tray: Shell_NotifyIcon
 * NOTIFYICONDATA (VB6 layout): cbSize, hWnd, uID, uFlags, uCallbackMessage, hIcon, szTip (64 or 128).
 * A click on the icon comes back as VB6 programs expect it: a MouseMove of the form whose X, in
 * pixels, is the message (WM_LBUTTONDOWN 0x201 ... WM_RBUTTONUP 0x205, WM_LBUTTONDBLCLK 0x203). */
static std::map<std::pair<vb_i32, vb_i32>, QSystemTrayIcon *> trays;
static void tray_message(vb_i32 hwnd, vb_i32 msg)
{
    QWidget *w = widget_of_hwnd(hwnd);
    vbobj o = obj_of_hwnd(hwnd);
    if (!w || !o) return;
    if (auto *fw = dynamic_cast<FormWidget *>(w)) {
        FormState *st = fstate(fw->form);
        vbvar av[4] = { vb_v_i(0), vb_v_i(0), vb_v_f((float)un_w(&st->g, msg)), vb_v_f(0) };
        fire_form(fw->form, "mousemove", 4, av);
    } else if (Ctl *c = ctl_of_widget(w)) {
        vbvar av[4] = { vb_v_i(0), vb_v_i(0), vb_v_f((float)(msg * TPP)), vb_v_f(0) };
        fire_ctl(c, "mousemove", 4, av);
    }
    if (vb_errpend) vb_unhandled();
}
static vb_i64 s_Shell_NotifyIconA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    int op = (int)A(&a[0]);
    unsigned char *d = (unsigned char *)vb_dllarg_ptr(&a[1], 24);
    if (!d) return 0;
    vb_i32 hwnd, id, flags, cbmsg, hicon;
    memcpy(&hwnd, d + 4, 4); memcpy(&id, d + 8, 4); memcpy(&flags, d + 12, 4); memcpy(&cbmsg, d + 16, 4); memcpy(&hicon, d + 20, 4);
    auto key = std::make_pair(hwnd, id);
    auto it = trays.find(key);
    if (op == 2) {                              /* NIM_DELETE */
        if (it != trays.end()) { it->second->hide(); it->second->deleteLater(); trays.erase(it); }
        return 1;
    }
    QSystemTrayIcon *t = it != trays.end() ? it->second : nullptr;
    if (!t) {
        if (op != 0) return 0;
        t = new QSystemTrayIcon(app);
        trays[key] = t;
        QWidget *w = top_of_hwnd(hwnd);
        if (w && !w->windowIcon().isNull()) t->setIcon(w->windowIcon());
        else t->setIcon(QApplication::windowIcon().isNull() ? QApplication::style()->standardIcon(QStyle::SP_ComputerIcon)
                                                              : QApplication::windowIcon());
        QObject::connect(t, &QSystemTrayIcon::activated, [hwnd, key](QSystemTrayIcon::ActivationReason r) {
            auto f = trays.find(key);
            if (f == trays.end()) return;
            vb_i32 cb = f->second->property("vbmsg").toInt();
            if (!cb) return;
            if (cb != 0x200) {                  /* another callback message: the procedure of a subclassed window gets it */
                return;
            }
            switch (r) {
            case QSystemTrayIcon::Trigger: tray_message(hwnd, 0x201); tray_message(hwnd, 0x202); break;
            case QSystemTrayIcon::DoubleClick: tray_message(hwnd, 0x203); break;
            case QSystemTrayIcon::Context: tray_message(hwnd, 0x204); tray_message(hwnd, 0x205); break;
            case QSystemTrayIcon::MiddleClick: tray_message(hwnd, 0x207); tray_message(hwnd, 0x208); break;
            default: break;
            }
        });
    }
    if (flags & 1) t->setProperty("vbmsg", cbmsg);
    if (flags & 4) {
        char tip[129]; memcpy(tip, d + 24, 128); tip[128] = 0;
        vb_i32 mk = vb_mark();
        t->setToolTip(qs(vb_sfromansi(tip, (int)strnlen(tip, 128))));
        vb_release(mk);
    }
    t->show();
    return 1;
}

/* ---------------------------------------------------------------- comdlg32: the file and color dialogs
 * OPENFILENAME (VB6 layout): 0 lStructSize, 12 lpstrFilter, 24 nFilterIndex, 28 lpstrFile, 32 nMaxFile,
 * 36 lpstrFileTitle, 40 nMaxFileTitle, 44 lpstrInitialDir, 48 lpstrTitle, 52 Flags, 56 nFileOffset,
 * 58 nFileExtension, 60 lpstrDefExt */
static const char *ptr_str(const unsigned char *d, int off)
{
    vb_i32 p; memcpy(&p, d + off, 4);
    return p ? (const char *)vb_ptr_resolve(p, 1) : nullptr;
}
static QString ansi_q(const char *s, int n = -1)
{
    if (!s) return QString();
    vb_i32 mk = vb_mark();
    QString r = qs(vb_sfromansi(s, n < 0 ? (int)strlen(s) : n));
    vb_release(mk);
    return r;
}
static vb_i64 file_dialog(vb_i32 argc, vb_dllarg *a, bool save)
{
    unsigned char *d = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 76) : nullptr;
    if (!d) return 0;
    if (monkey_on) { monkey_log(QString("GetOpenFileName: Cancel")); return 0; }
    QStringList filters;
    if (const char *f = ptr_str(d, 12)) {       /* "Text (*.txt)\0*.txt\0\0" */
        while (*f) {
            QString name = ansi_q(f); f += strlen(f) + 1;
            if (!*f) { filters << name; break; }
            QString pat = ansi_q(f); f += strlen(f) + 1;
            filters << name + " (" + pat.replace(';', ' ') + ")";
        }
    }
    vb_i32 idx; memcpy(&idx, d + 24, 4);
    QString sel = idx > 0 && idx <= filters.size() ? filters[idx - 1] : QString();
    vb_i32 flags; memcpy(&flags, d + 52, 4);
    QString dir = ansi_q(ptr_str(d, 44)).replace('\\', '/'), title = ansi_q(ptr_str(d, 48));
    const char *fbuf = ptr_str(d, 28);
    QString start = fbuf ? ansi_q(fbuf) : QString();
    if (!dir.isEmpty()) start = dir + (start.isEmpty() ? "" : "/" + start);
    QStringList files;
    if (save) {
        QString f = QFileDialog::getSaveFileName(dialog_parent(), title, start, filters.join(";;"), &sel);
        if (!f.isEmpty()) files << f;
    } else if (flags & 0x200)
        files = QFileDialog::getOpenFileNames(dialog_parent(), title, start, filters.join(";;"), &sel);
    else {
        QString f = QFileDialog::getOpenFileName(dialog_parent(), title, start, filters.join(";;"), &sel);
        if (!f.isEmpty()) files << f;
    }
    if (files.isEmpty()) return 0;
    if (save) {
        const char *ext = ptr_str(d, 60);
        if (ext && *ext && QFileInfo(files[0]).suffix().isEmpty()) files[0] += "." + ansi_q(ext);
    }
    QString result;
    if (files.size() > 1) {                     /* several: the folder, then the names, separated by 0 */
        result = QFileInfo(files[0]).absolutePath();
        for (const QString &f : files) result += QChar(0) + QFileInfo(f).fileName();
        result += QChar(0);
    } else result = files[0];
    vb_i32 maxf; memcpy(&maxf, d + 32, 4);
    vb_i32 fp; memcpy(&fp, d + 28, 4);
    char *out = fp ? (char *)vb_ptr_resolve(fp, maxf > 0 ? maxf : 1) : nullptr;
    vb_i32 mk = vb_mark();
    int an = 0; char *t = vb_stoansi(vs(result), &an);
    if (out && maxf > 0) { int k = an < maxf - 1 ? an : maxf - 1; memcpy(out, t, (size_t)k); out[k] = 0; }
    QString name = QFileInfo(files[0]).fileName();
    vb_u16 off = (vb_u16)(files.size() > 1 ? QFileInfo(files[0]).absolutePath().size() + 1 : result.size() - name.size());
    int dot = name.lastIndexOf('.');
    vb_u16 extoff = (vb_u16)(dot >= 0 && files.size() == 1 ? off + dot + 1 : 0);
    memcpy(d + 56, &off, 2); memcpy(d + 58, &extoff, 2);
    vb_i32 tp, maxt; memcpy(&tp, d + 36, 4); memcpy(&maxt, d + 40, 4);
    char *tout = tp ? (char *)vb_ptr_resolve(tp, maxt > 0 ? maxt : 1) : nullptr;
    if (tout && maxt > 0) { char *tt = vb_stoansi(vs(name), &an); int k = an < maxt - 1 ? an : maxt - 1; memcpy(tout, tt, (size_t)k); tout[k] = 0; }
    for (int i = 0; i < filters.size(); i++) if (filters[i] == sel) { vb_i32 n = i + 1; memcpy(d + 24, &n, 4); }
    vb_release(mk);
    return 1;
}
static vb_i64 c_GetOpenFileNameA(vb_i32 argc, vb_dllarg *a) { return file_dialog(argc, a, false); }
static vb_i64 c_GetSaveFileNameA(vb_i32 argc, vb_dllarg *a) { return file_dialog(argc, a, true); }
static vb_i64 c_ChooseColorA(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *d = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 36) : nullptr;
    if (!d) return 0;
    if (monkey_on) { monkey_log("ChooseColor: Cancel"); return 0; }
    vb_i32 c; memcpy(&c, d + 12, 4);
    QColor q = QColorDialog::getColor(qcolor(c & 0xFFFFFF), dialog_parent());
    if (!q.isValid()) return 0;
    c = (vb_i32)vbcolor(q.rgb());
    memcpy(d + 12, &c, 4);
    return 1;
}
static vb_i64 c_CommDlgExtendedError(vb_i32, vb_dllarg *) { return 0; }
#ifndef _WIN32                                  /* on Windows: the real one (its PIDLs go on to SHGetPathFromIDList) */
/* SHBrowseForFolder: BROWSEINFO 0 hOwner, 4 pidlRoot, 8 pszDisplayName, 12 lpszTitle, 16 ulFlags */
static vb_i64 s_SHBrowseForFolderA(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *d = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 32) : nullptr;
    if (!d) return 0;
    if (monkey_on) { monkey_log("SHBrowseForFolder: Cancel"); return 0; }
    QString title = ansi_q(ptr_str(d, 12));
    QString dir = QFileDialog::getExistingDirectory(dialog_parent(), title.isEmpty() ? QString("Browse for Folder") : title);
    if (dir.isEmpty()) return 0;
    vb_i32 dp; memcpy(&dp, d + 8, 4);
    char *disp = dp ? (char *)vb_ptr_resolve(dp, 1) : nullptr;
    vb_i32 mk = vb_mark();
    if (disp) { int an = 0; char *t = vb_stoansi(vs(QFileInfo(dir).fileName()), &an); memcpy(disp, t, (size_t)an + 1); }
    vb_release(mk);
    return vb_pidl_make(dir.toUtf8().constData());
}
#endif

/* ---------------------------------------------------------------- gdi32: objects, memory DCs, drawing
 * Pens, brushes, bitmaps, fonts and regions are handles of the runtime. A memory DC (CreateCompatibleDC)
 * draws on the bitmap selected into it; BitBlt between it and a form or PictureBox works as on Windows. */
struct GdiObj {
    int type = 0;                               /* 1 pen, 2 brush, 3 bitmap, 4 region, 5 font, 6 icon (winapi_ext.inc) */
    QColor color; int style = 0, width = 1;
    Gfx *bmp = nullptr;                         /* a bitmap */
    QRegion rgn;
    QFont font;
    QImage pattern;                             /* a brush of CreatePatternBrush */
    QImage icon;                                /* an icon: its picture with transparency (ARGB32) */
    QPoint hot;                                 /* its hot spot (a cursor) */
    bool cursor = false;
    bool stock = false;                         /* GetStockObject / GetSysColorBrush: DeleteObject leaves it */
    std::shared_ptr<QPicture> emf;              /* an enhanced metafile (CloseEnhMetaFile): its vectors */
    QPoint emforg;                              /* where its bitmap's top left corner is in them */
};
struct DcState {
    vb_i32 pen = 0, brush = 0, bitmap = 0, font = 0;
    QColor text = Qt::black, back = Qt::white; int bkmode = 2;   /* OPAQUE */
    QPoint pos; bool memory = false;
    Gfx *own = nullptr;                         /* the 1x1 bitmap of a new memory DC */
    int mapmode = 1;                            /* SetMapMode: MM_TEXT, MM_LOMETRIC ... MM_TWIPS (y upwards) */
    bool emf = false; QPoint org;               /* CreateEnhMetaFile: a picture with the origin in its middle */
    std::vector<std::shared_ptr<QPicture>> recs;   /* its drawing as vectors: a QPicture for each call (a QPainter that
                                                      begins on a QPicture starts it again) */
};
static std::map<vb_i32, GdiObj> gdi;
static std::map<vb_i32, DcState> dcs;
static vb_i32 gdi_next = 0x00300010;
static vb_i32 gdi_new(const GdiObj &o) { vb_i32 h = gdi_next; gdi_next += 4; gdi[h] = o; return h; }
static GdiObj *gdi_of(vb_i32 h) { auto it = gdi.find(h); return it == gdi.end() ? nullptr : &it->second; }
static Gfx *new_bitmap(int w, int h)
{
    Gfx *g = new Gfx;
    g->pw = std::max(1, w); g->ph = std::max(1, h);
    g->img = QImage(g->pw, g->ph, QImage::Format_RGB32);
    g->img.fill(Qt::black);
    g->scalemode = 3; gfx_rescale(g);
    return g;
}
static void dib_in(Gfx *g);                     /* a DIB section: the picture from its bits (winapi_ext.inc) */
static void dib_forget(Gfx *g);
static Gfx *memdc_gfx(vb_i32 h)
{
    auto it = dcs.find(h);
    if (it == dcs.end() || !it->second.memory) return nullptr;
    GdiObj *b = gdi_of(it->second.bitmap);
    if (b && b->bmp) { dib_in(b->bmp); return b->bmp; }
    return it->second.own;
}
static DcState &dc_state(vb_i32 h) { return dcs[h]; }
/* where a drawing call paints: the picture of the DC, or for a metafile's DC a new QPicture of its record (vectors) */
static QPaintDevice *dc_dev(vb_i32 h, Gfx *g)
{
    auto it = dcs.find(h);
    if (it == dcs.end() || !it->second.emf) return &g->img;
    it->second.recs.push_back(std::make_shared<QPicture>());
    return it->second.recs.back().get();
}
/* the logical units of a DC in its pixels: the mapping mode (96 pixels an inch; the metric and English ones and
   MM_TWIPS with y upwards), the origin of a metafile's DC */
static QTransform dc_xf(vb_i32 h)
{
    auto it = dcs.find(h);
    QTransform t;
    if (it == dcs.end()) return t;
    const DcState &s = it->second;
    double k = 0;
    switch (s.mapmode) {
    case 2: k = 96.0 / 254; break;              /* MM_LOMETRIC 0.1 mm */
    case 3: k = 96.0 / 2540; break;             /* MM_HIMETRIC 0.01 mm */
    case 4: k = 0.96; break;                    /* MM_LOENGLISH 0.01 inch */
    case 5: k = 0.096; break;                   /* MM_HIENGLISH 0.001 inch */
    case 6: k = 96.0 / 1440; break;             /* MM_TWIPS */
    }
    t.translate(s.org.x(), s.org.y());
    if (k) t.scale(k, -k);
    return t;
}
/* a Picture's Handle (StdPicture) as a bitmap */
static vb_i32 bitmap_of_pic(vb_i32 h)
{
    auto it = pic_handles.find(h);
    if (it == pic_handles.end() || !it->second) return 0;
    for (auto &g : gdi) if (g.second.type == 3 && g.second.style == h) return g.first;
    GdiObj o; o.type = 3; o.style = h;
    o.bmp = new_bitmap(it->second->img.width(), it->second->img.height());
    o.bmp->img = it->second->img.convertToFormat(QImage::Format_RGB32);
    return gdi_new(o);
}
static vb_i64 g_CreateCompatibleDC(vb_i32, vb_dllarg *)
{
    static vb_i32 next = 0x00400010;
    vb_i32 h = next; next += 4;
    DcState &s = dcs[h];
    s.memory = true;
    s.own = new_bitmap(1, 1);
    return h;
}
static vb_i64 g_CreateDCA(vb_i32, vb_dllarg *) { return DESKTOP; }
static vb_i64 g_DeleteDC(vb_i32 argc, vb_dllarg *a)
{
    auto it = argc ? dcs.find((vb_i32)A(&a[0])) : dcs.end();
    if (it == dcs.end()) return 1;
    delete it->second.own;
    dcs.erase(it);
    return 1;
}
static vb_i64 g_SetMapMode(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    DcState &s = dc_state((vb_i32)A(&a[0]));
    int o = s.mapmode, m = (int)A(&a[1]);
    if (m >= 1 && m <= 8) s.mapmode = m >= 7 ? 1 : m;   /* (MM_ISOTROPIC / ANISOTROPIC: as MM_TEXT) */
    return o;
}
static vb_i64 g_GetMapMode(vb_i32 argc, vb_dllarg *a) { return argc ? dc_state((vb_i32)A(&a[0])).mapmode : 0; }
/* CreateEnhMetaFile(hdcRef, file, lpRect, desc): a DC that records a picture (VbQRCodegen's QR codes, drawn in
   MM_TWIPS): here a transparent picture 2048 pixels wide with the origin in its middle; CloseEnhMetaFile gives the
   part that was drawn on, as a handle OleCreatePictureIndirect (PICTYPE_ENHMETAFILE) makes a StdPicture of */
static const int EMF_SIDE = 2048;
static std::set<vb_i32> emf_handles;
static vb_i64 g_CreateEnhMetaFile(vb_i32, vb_dllarg *)
{
    vb_i32 h = (vb_i32)g_CreateCompatibleDC(0, nullptr);
    DcState &s = dc_state(h);
    Gfx *g = s.own;
    g->pw = g->ph = EMF_SIDE;
    g->img = QImage(EMF_SIDE, EMF_SIDE, QImage::Format_ARGB32_Premultiplied);
    g->img.fill(Qt::transparent);
    gfx_rescale(g);
    s.emf = true; s.org = QPoint(EMF_SIDE / 2, EMF_SIDE / 2);
    return h;
}
static vb_i64 g_CloseEnhMetaFile(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    auto it = dcs.find(h);
    if (it == dcs.end() || !it->second.emf) return 0;
    /* what was drawn as bits (regions, edges, gradients ...): the part with something on it */
    QImage img = it->second.own->img.convertToFormat(QImage::Format_ARGB32);
    int x0 = img.width(), y0 = img.height(), x1 = -1, y1 = -1;
    for (int y = 0; y < img.height(); y++) {
        const QRgb *row = (const QRgb *)img.constScanLine(y);
        for (int x = 0; x < img.width(); x++)
            if (qAlpha(row[x])) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    }
    QRect box = x1 >= x0 ? QRect(QPoint(x0, y0), QPoint(x1, y1)) : QRect();
    /* and what was drawn as vectors (lines, shapes, polygons, text, FillRect): one picture of both */
    auto vec = std::make_shared<QPicture>();
    {
        QPainter q(vec.get());
        for (auto &r : it->second.recs) { if (!r->isNull()) { box |= r->boundingRect(); q.drawPicture(0, 0, *r); } }
        if (x1 >= x0) q.drawImage(QPoint(x0, y0), img.copy(x0, y0, x1 - x0 + 1, y1 - y0 + 1));
    }
    QImage pic = box.isEmpty() ? QImage(1, 1, QImage::Format_ARGB32_Premultiplied)
                               : QImage(box.size(), QImage::Format_ARGB32_Premultiplied);
    pic.fill(Qt::transparent);
    if (!box.isEmpty()) { QPainter q(&pic); q.translate(-box.topLeft()); q.drawPicture(0, 0, *vec); }
    pic = pic.convertToFormat(QImage::Format_ARGB32);
    delete it->second.own;
    dcs.erase(it);
    Gfx *g = new Gfx;
    g->pw = pic.width(); g->ph = pic.height(); g->img = pic;
    g->scalemode = 3; gfx_rescale(g);
    GdiObj o; o.type = 3; o.bmp = g;
    if (!box.isEmpty()) { o.emf = vec; o.emforg = box.topLeft(); }
    vb_i32 r = gdi_new(o);
    emf_handles.insert(r);
    return r;
}
static vb_i64 g_DeleteObject(vb_i32 argc, vb_dllarg *a);
static vb_i64 g_DeleteEnhMetaFile(vb_i32 argc, vb_dllarg *a)
{
    if (argc) emf_handles.erase((vb_i32)A(&a[0]));
    return g_DeleteObject(argc, a);
}
static vb_i64 g_CreateCompatibleBitmap(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    GdiObj o; o.type = 3; o.bmp = new_bitmap((int)A(&a[1]), (int)A(&a[2]));
    return gdi_new(o);
}
static vb_i64 g_CreatePen(vb_i32 argc, vb_dllarg *a)
{
    GdiObj o; o.type = 1;
    o.style = argc > 0 ? (int)A(&a[0]) : 0; o.width = argc > 1 ? std::max(1, (int)A(&a[1])) : 1;
    o.color = qcolor(argc > 2 ? (long)A(&a[2]) & 0xFFFFFF : 0);
    return gdi_new(o);
}
static vb_i64 g_CreateSolidBrush(vb_i32 argc, vb_dllarg *a)
{
    GdiObj o; o.type = 2; o.color = qcolor(argc ? (long)A(&a[0]) & 0xFFFFFF : 0);
    return gdi_new(o);
}
static vb_i64 g_CreateHatchBrush(vb_i32 argc, vb_dllarg *a)
{
    GdiObj o; o.type = 2; o.style = 2; o.width = argc ? (int)A(&a[0]) : 0;
    o.color = qcolor(argc > 1 ? (long)A(&a[1]) & 0xFFFFFF : 0);
    return gdi_new(o);
}
static Gfx *bitmap_gfx(vb_i32 h);
static vb_i64 g_CreatePatternBrush(vb_i32 argc, vb_dllarg *a)   /* a brush that tiles a bitmap */
{
    Gfx *g = argc ? bitmap_gfx((vb_i32)A(&a[0])) : nullptr;
    if (!g) return 0;
    GdiObj o; o.type = 2; o.style = 3; o.pattern = g->img.copy();
    return gdi_new(o);
}
/* P of a raster operation (rop_blt, vbforms.cpp): the brush selected into the DC; a pattern brush tiles its bitmap
   from the DC's origin, a hatch brush counts as its colour. No brush of the program: the WHITE_BRUSH of Windows (as
   dc_painter fills). A NULL_BRUSH: black */
static RopBrush rop_brush(vb_i32 hdc)
{
    RopBrush r;
    auto it = dcs.find(hdc);
    GdiObj *o = it != dcs.end() ? gdi_of(it->second.brush) : nullptr;
    if (o && o->type == 2) {
        if (o->style == 1) r.color = 0;
        else if (o->style == 3 && !o->pattern.isNull()) r.pattern = o->pattern.convertToFormat(QImage::Format_RGB32);
        else r.color = o->color.rgb() & 0xFFFFFF;
    }
    return r;
}
/* GetSysColorBrush(COLOR_x): a brush of that system colour that belongs to the system (DeleteObject leaves it) -
   SimplyVBUnit's owner-drawn list fills its items with it */
static vb_i64 u_GetSysColorBrush(vb_i32 argc, vb_dllarg *a)
{
    int i = argc ? (int)A(&a[0]) & 0xFF : 0;
    static std::map<int, vb_i32> brushes;
    if (i < 0 || i > 40) return 0;
    auto it = brushes.find(i);
    if (it != brushes.end()) return it->second;
    GdiObj o; o.type = 2; o.color = qcolor(sys_color(i) & 0xFFFFFF); o.stock = true;
    return brushes[i] = gdi_new(o);
}
static vb_i32 stock_object(int i);
static vb_i64 g_GetStockObject(vb_i32 argc, vb_dllarg *a) { return stock_object(argc ? (int)A(&a[0]) : 0); }
/* palettes (CreateHalftonePalette, CreatePalette, SelectPalette, RealizePalette): a display of true colour, as
   Windows 7's, maps no colours through them - a handle that DeleteObject takes, the DC's earlier one back, 0 mapped
   (stephen-kent's GradientButton.ctl: 453 before) */
static std::map<vb_i32, vb_i32> dc_palette;
static vb_i32 default_palette()
{
    static vb_i32 h;
    if (!h) { GdiObj o; o.type = 7; o.stock = true; h = gdi_new(o); }
    return h;
}
static vb_i64 g_CreatePalette(vb_i32, vb_dllarg *) { GdiObj o; o.type = 7; return gdi_new(o); }
static vb_i64 g_SelectPalette(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 hdc = (vb_i32)A(&a[0]), hp = (vb_i32)A(&a[1]);
    GdiObj *o = gdi_of(hp);
    if (!o || o->type != 7) return 0;
    auto it = dc_palette.find(hdc);
    vb_i32 old = it == dc_palette.end() ? default_palette() : it->second;
    dc_palette[hdc] = hp;
    return old;
}
static vb_i32 stock_object(int i)
{
    static vb_i32 stock[20];
    if (i < 0 || i >= 20) return 0;
    if (!stock[i]) {
        GdiObj o;
        switch (i) {
        case 0: o.type = 2; o.color = Qt::white; break;
        case 1: o.type = 2; o.color = QColor(192, 192, 192); break;
        case 2: o.type = 2; o.color = Qt::gray; break;
        case 3: o.type = 2; o.color = Qt::darkGray; break;
        case 4: o.type = 2; o.color = Qt::black; break;
        case 5: o.type = 2; o.style = 1; break;           /* NULL_BRUSH */
        case 6: o.type = 1; o.color = Qt::white; break;
        case 7: o.type = 1; o.color = Qt::black; break;
        case 8: o.type = 1; o.style = 5; break;           /* NULL_PEN */
        default: o.type = 5; o.font = QApplication::font(); break;
        }
        o.stock = true;
        stock[i] = gdi_new(o);
    }
    return stock[i];
}
static vb_i64 g_SelectObject(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]), h = (vb_i32)A(&a[1]);
    GdiObj *o = gdi_of(h);
    if (!o && pic_handles.count(h)) { h = bitmap_of_pic(h); o = gdi_of(h); }
    DcState &s = dc_state(dc);
    if (!o) return 0;
    vb_i32 old = 0;
    switch (o->type) {
    /* a new DC has the BLACK_PEN and the WHITE_BRUSH of Windows: SelectObject gives them back, and a program that
       selects them again draws with them (f_rop) */
    case 1: old = s.pen ? s.pen : stock_object(7); s.pen = h; break;
    case 2: old = s.brush ? s.brush : stock_object(0); s.brush = h; break;
    case 3: old = s.bitmap; s.bitmap = h; break;
    case 4: return 1;                           /* SIMPLEREGION */
    case 5: old = s.font; s.font = h; break;
    }
    return old ? old : 1;                       /* Windows gives back the old object (here: the first one is no object) */
}
static vb_i64 g_DeleteObject(vb_i32 argc, vb_dllarg *a)
{
    auto it = argc ? gdi.find((vb_i32)A(&a[0])) : gdi.end();
    if (it == gdi.end()) return 0;
    if (it->second.stock) return 1;
    if (it->second.bmp) dib_forget(it->second.bmp);
    delete it->second.bmp;
    gdi.erase(it);
    return 1;
}
static vb_i64 g_GetObjectA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    GdiObj *o = gdi_of(h);
    if (!o && pic_handles.count(h)) o = gdi_of(bitmap_of_pic(h));
    vb_i32 n = (vb_i32)A(&a[1]);
    unsigned char *p = (unsigned char *)vb_dllarg_ptr(&a[2], n > 0 ? n : 24);
    if (!o || !p || o->type != 3 || !o->bmp) return 0;
    memset(p, 0, (size_t)(n > 24 ? 24 : n));
    vb_i32 w = o->bmp->img.width(), ht = o->bmp->img.height(), wb = w * 4;
    vb_u16 planes = 1, bits = 32;
    memcpy(p + 4, &w, 4); memcpy(p + 8, &ht, 4); memcpy(p + 12, &wb, 4); memcpy(p + 16, &planes, 2); memcpy(p + 18, &bits, 2);
    return 24;
}
static vb_i64 g_SetTextColor(vb_i32 argc, vb_dllarg *a) { if (argc < 2) return 0; DcState &s = dc_state((vb_i32)A(&a[0])); long o = vbcolor(s.text.rgb()); s.text = qcolor((long)A(&a[1]) & 0xFFFFFF); return o; }
static vb_i64 g_SetBkColor(vb_i32 argc, vb_dllarg *a) { if (argc < 2) return 0; DcState &s = dc_state((vb_i32)A(&a[0])); long o = vbcolor(s.back.rgb()); s.back = qcolor((long)A(&a[1]) & 0xFFFFFF); return o; }
static vb_i64 g_SetBkMode(vb_i32 argc, vb_dllarg *a) { if (argc < 2) return 0; DcState &s = dc_state((vb_i32)A(&a[0])); int o = s.bkmode; s.bkmode = (int)A(&a[1]); return o; }
static vb_i64 g_SetStretchBltMode(vb_i32, vb_dllarg *) { return 1; }
/* a painter on the picture of a DC, with its pen and brush */
static bool dc_painter(vb_i32 dc, QPainter &p, Gfx **out)
{
    Gfx *g = gfx_of_dc(dc);
    if (!g || g->img.isNull()) return false;
    *out = g;
    p.begin(dc_dev(dc, g));
    p.setTransform(dc_xf(dc));
    DcState &s = dc_state(dc);
    GdiObj *pen = gdi_of(s.pen), *br = gdi_of(s.brush);
    if (pen && pen->style == 5) p.setPen(Qt::NoPen);
    else p.setPen(QPen(pen ? pen->color : QColor(Qt::black), pen ? pen->width : 1,
                       pen && pen->style == 1 ? Qt::DashLine : pen && pen->style == 2 ? Qt::DotLine : Qt::SolidLine));
    if (br && br->style == 1) p.setBrush(Qt::NoBrush);
    else if (br && br->style == 2) p.setBrush(QBrush(br->color, (Qt::BrushStyle)(Qt::HorPattern + std::min(5, br->width))));
    else if (br && br->style == 3) p.setBrush(QBrush(br->pattern));
    else p.setBrush(br ? QBrush(br->color) : QBrush(Qt::white));
    return true;
}
static void dc_done(QPainter &p, Gfx *g) { p.end(); gfx_update(g); }
static vb_i64 g_MoveToEx(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    DcState &s = dc_state((vb_i32)A(&a[0]));
    if (argc > 3) { vb_i32 *old = (vb_i32 *)vb_dllarg_ptr(&a[3], 8); if (old && a[3].kind == VBD_PTR) { old[0] = s.pos.x(); old[1] = s.pos.y(); } }
    s.pos = QPoint((int)A(&a[1]), (int)A(&a[2]));
    return 1;
}
static vb_i64 g_LineTo(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    QPoint to((int)A(&a[1]), (int)A(&a[2]));
    QPainter p; Gfx *g;
    if (dc_painter(dc, p, &g)) { p.drawLine(dc_state(dc).pos, to); dc_done(p, g); }
    dc_state(dc).pos = to;
    return 1;
}
static vb_i64 g_shape(vb_i32 argc, vb_dllarg *a, int kind)
{
    if (argc < 5) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    QRect r(QPoint((int)A(&a[1]), (int)A(&a[2])), QPoint((int)A(&a[3]) - 1, (int)A(&a[4]) - 1));
    QPainter p; Gfx *g;
    if (!dc_painter(dc, p, &g)) return 0;
    if (kind == 0) p.drawRect(r);
    else if (kind == 1) p.drawEllipse(r);
    else p.drawRoundedRect(r, argc > 5 ? A(&a[5]) / 2.0 : 4, argc > 6 ? A(&a[6]) / 2.0 : 4);
    dc_done(p, g);
    return 1;
}
static vb_i64 g_Rectangle(vb_i32 argc, vb_dllarg *a) { return g_shape(argc, a, 0); }
static vb_i64 g_Ellipse(vb_i32 argc, vb_dllarg *a) { return g_shape(argc, a, 1); }
static vb_i64 g_RoundRect(vb_i32 argc, vb_dllarg *a) { return g_shape(argc, a, 2); }
static QPolygon points_of(vb_dllarg *a, int n)
{
    QPolygon poly;
    vb_i32 *pt = n > 0 ? (vb_i32 *)vb_dllarg_ptr(a, n * 8) : nullptr;
    if (pt) for (int i = 0; i < n; i++) poly << QPoint(pt[2 * i], pt[2 * i + 1]);
    return poly;
}
static vb_i64 g_poly(vb_i32 argc, vb_dllarg *a, int kind)
{
    if (argc < 3) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    QPolygon poly = points_of(&a[1], (int)A(&a[2]));
    QPainter p; Gfx *g;
    if (poly.isEmpty() || !dc_painter(dc, p, &g)) return 0;
    if (kind == 0) p.drawPolygon(poly);
    else if (kind == 1) p.drawPolyline(poly);
    else {
        QPainterPath path(poly[0]);
        for (int i = 1; i + 2 < poly.size(); i += 3) path.cubicTo(poly[i], poly[i + 1], poly[i + 2]);
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    }
    dc_done(p, g);
    return 1;
}
static vb_i64 g_Polygon(vb_i32 argc, vb_dllarg *a) { return g_poly(argc, a, 0); }
static vb_i64 g_Polyline(vb_i32 argc, vb_dllarg *a) { return g_poly(argc, a, 1); }
/* PolyPolygon(hdc, points, counts, n) / PolyPolyline: several polygons, filled as one (ALTERNATE: holes stay) */
static vb_i64 g_polypoly(vb_i32 argc, vb_dllarg *a, bool line)
{
    if (argc < 4) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    int n = (int)A(&a[3]);
    vb_i32 *cnt = n > 0 ? (vb_i32 *)vb_dllarg_ptr(&a[2], n * 4) : nullptr;
    if (!cnt) return 0;
    vb_i64 total = 0;
    for (int i = 0; i < n; i++) { if (cnt[i] < 0) return 0; total += cnt[i]; }
    vb_i32 *pt = total > 0 ? (vb_i32 *)vb_dllarg_ptr(&a[1], total * 8) : nullptr;
    if (!pt) return 0;
    QPainterPath path; path.setFillRule(Qt::OddEvenFill);
    vb_i64 k = 0;
    for (int i = 0; i < n; i++) {
        QPolygon poly;
        for (int j = 0; j < cnt[i]; j++, k++) poly << QPoint(pt[2 * k], pt[2 * k + 1]);
        if (line) path.addPolygon(QPolygonF(poly)); else if (!poly.isEmpty()) { path.addPolygon(QPolygonF(poly)); path.closeSubpath(); }
    }
    QPainter p; Gfx *g;
    if (!dc_painter(dc, p, &g)) return 0;
    if (line) { p.setBrush(Qt::NoBrush); }
    p.drawPath(path);
    dc_done(p, g);
    return 1;
}
static vb_i64 g_PolyPolygon(vb_i32 argc, vb_dllarg *a) { return g_polypoly(argc, a, false); }
static vb_i64 g_PolyPolyline(vb_i32 argc, vb_dllarg *a) { return g_polypoly(argc, a, true); }
static vb_i64 g_PolyBezier(vb_i32 argc, vb_dllarg *a) { return g_poly(argc, a, 2); }
static vb_i64 g_FillRect(vb_i32 argc, vb_dllarg *a, bool frame)
{
    if (argc < 3) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    vb_i32 *r = (vb_i32 *)vb_dllarg_ptr(&a[1], 16);
    vb_i32 hb = (vb_i32)A(&a[2]);
    GdiObj *b = gdi_of(hb);
    QColor c = b ? b->color : (hb > 0 && hb <= 31 ? qcolor(sys_color(hb - 1)) : QColor(Qt::white));   /* COLOR_x + 1 */
    Gfx *g = gfx_of_dc(dc);
    if (!g || !r) return 0;
    QPainter p(dc_dev(dc, g));
    p.setTransform(dc_xf(dc));
    QRect rr(QPoint(r[0], r[1]), QPoint(r[2] - 1, r[3] - 1));
    if (frame) { p.setPen(c); p.setBrush(Qt::NoBrush); p.drawRect(rr.adjusted(0, 0, -1, -1)); }
    else if (b && b->style == 3 && !b->pattern.isNull()) p.fillRect(rr, QBrush(b->pattern));
    else p.fillRect(rr, c);
    p.end();
    gfx_update(g);
    return 1;
}
static vb_i64 u_FillRect(vb_i32 argc, vb_dllarg *a) { return g_FillRect(argc, a, false); }
/* DrawFocusRect (Phase 59b): the dotted rectangle of the focus, by XOR as Windows (twice: gone again) - the selected
   printer of wqweto's PrintersCombo */
static vb_i64 u_DrawFocusRect(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    vb_i32 *r = (vb_i32 *)vb_dllarg_ptr(&a[1], 16);
    Gfx *g = gfx_of_dc(dc);
    if (!g || !r || r[2] <= r[0] || r[3] <= r[1]) return 0;
    QPainter p(dc_dev(dc, g));
    p.setTransform(dc_xf(dc));
    p.setCompositionMode(QPainter::CompositionMode_Difference);   /* (white: the colours under it inverted) */
    QPen pen(Qt::white, 0, Qt::CustomDashLine);
    pen.setDashPattern({ 1, 1 });
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawRect(QRect(r[0], r[1], r[2] - r[0] - 1, r[3] - r[1] - 1));
    p.end();
    gfx_update(g);
    return 1;
}
static vb_i64 u_FrameRect(vb_i32 argc, vb_dllarg *a) { return g_FillRect(argc, a, true); }
static QFont dc_font(vb_i32 dc)
{
    GdiObj *f = gdi_of(dc_state(dc).font);
    if (f && f->type == 5) return f->font;
    Gfx *g = gfx_of_dc(dc);
    return g && g->font ? qfont(*g->font) : QApplication::font();
}
static vb_i64 g_TextOutA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    QString t = astr(&a[3]);
    if (argc > 4 && A(&a[4]) >= 0) t = t.left((int)A(&a[4]));
    Gfx *g = gfx_of_dc(dc);
    if (!g) return 0;
    DcState &s = dc_state(dc);
    QPainter p(dc_dev(dc, g));
    QFont f = dc_font(dc);
    p.setFont(f);
    QFontMetrics fm(f);
    QPoint at((int)A(&a[1]), (int)A(&a[2]));
    if (s.bkmode == 2) p.fillRect(QRect(at, QSize(fm.horizontalAdvance(t), fm.height())), s.back);
    p.setPen(s.text);
    p.drawText(at.x(), at.y() + fm.ascent(), t);
    p.end();
    gfx_update(g);
    return 1;
}
/* TabbedTextOut(hdc, x, y, lpString, nCount, nTabPositions, lpnTabStopPositions, nTabOrigin): the parts between the
   tabs at the tab stops (none: every 8 average characters; one: every that many pixels); MAKELONG(width, height) */
static vb_i64 u_TabbedTextOutA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 8) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    QString t = astr(&a[3]);
    if (A(&a[4]) >= 0) t = t.left((int)A(&a[4]));
    int n = (int)A(&a[5]), org = (int)A(&a[7]);
    vb_i32 *stops = n > 0 ? (vb_i32 *)vb_dllarg_ptr(&a[6], n * 4) : nullptr;
    Gfx *g = gfx_of_dc(dc);
    if (!g) return 0;
    DcState &s = dc_state(dc);
    QFont f = dc_font(dc);
    QFontMetrics fm(f);
    int x0 = (int)A(&a[1]), y = (int)A(&a[2]), x = x0;
    int every = n == 1 && stops ? std::max(1, (int)stops[0]) : 8 * std::max(1, fm.averageCharWidth());
    QPainter p(&g->img);
    p.setFont(f);
    p.setPen(s.text);
    QStringList parts = t.split('\t');
    for (int i = 0; i < parts.size(); i++) {
        if (i > 0) {
            int nx = -1;
            if (n > 1 && stops) for (int k = 0; k < n; k++) if (org + std::abs((int)stops[k]) > x) { nx = org + std::abs((int)stops[k]); break; }
            if (nx < 0) nx = org + ((x - org) / every + 1) * every;
            x = nx;
        }
        int w = fm.horizontalAdvance(parts[i]);
        if (s.bkmode == 2) p.fillRect(QRect(x, y, w, fm.height()), s.back);
        p.drawText(x, y + fm.ascent(), parts[i]);
        x += w;
    }
    p.end();
    gfx_update(g);
    return (vb_i64)(((vb_u32)fm.height() << 16) | (vb_u32)((x - x0) & 0xFFFF));
}
static vb_i64 dt_draw(vb_i32 argc, vb_dllarg *a, QString t);
static vb_i64 u_DrawTextA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 0;
    QString t = astr(&a[1]);
    if (A(&a[2]) >= 0) t = t.left((int)A(&a[2]));
    return dt_draw(argc, a, t);
}
/* DrawTextW: the text a pointer to UTF-16 (StrPtr), or a String (vbAccelerator's SGrid 2 on NT: DrawTextW hdc, lPtr ...) */
static vb_i64 u_DrawTextW(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 0;
    QString t;
    int n = (int)A(&a[2]);
    if ((a[1].kind == VBD_STR || a[1].kind == VBD_SREF) && a[1].s) t = QString::fromUtf16((const char16_t *)a[1].s->p, a[1].s->len);
    else if (a[1].i) {
        const vb_wchar *w = (const vb_wchar *)vb_ptr_try(a[1].i, n >= 0 ? n * 2 : 2);
        if (w && n < 0) { n = 0; while (n < 65536 && w[n]) { if (!vb_ptr_try(a[1].i + 2 * (n + 1), 2)) break; n++; } }
        if (w) t = QString::fromUtf16((const char16_t *)w, n);
    }
    if (n >= 0) t = t.left(n);
    return dt_draw(argc, a, t);
}
static vb_i64 dt_draw(vb_i32 argc, vb_dllarg *a, QString t)
{
    (void)argc;
    vb_i32 dc = (vb_i32)A(&a[0]);
    vb_i32 *r = (vb_i32 *)vb_dllarg_ptr(&a[3], 16);
    int fl = (int)A(&a[4]);
    if (!r) return 0;
    QFont f = dc_font(dc);
    QFontMetrics fm(f);
    QRect rr(QPoint(r[0], r[1]), QPoint(r[2] - 1, r[3] - 1));
    int qf = (fl & 1 ? Qt::AlignHCenter : fl & 2 ? Qt::AlignRight : Qt::AlignLeft) |
             (fl & 4 ? Qt::AlignVCenter : fl & 8 ? Qt::AlignBottom : Qt::AlignTop) | (fl & 0x10 ? Qt::TextWordWrap : 0);
    if (!(fl & 0x20)) qf &= ~Qt::AlignVCenter, qf |= (fl & 4) ? Qt::AlignTop : 0;
    if (fl & 0x20) qf |= (fl & 4) ? Qt::AlignVCenter : 0;
    QRect br = fm.boundingRect(rr, qf, t);
    if (fl & 0x400) { r[2] = r[0] + br.width(); r[3] = r[1] + br.height(); return br.height(); }   /* DT_CALCRECT */
    Gfx *g = gfx_of_dc(dc);
    if (!g) return br.height();
    DcState &s = dc_state(dc);
    QPainter p(&g->img);
    p.setFont(f);
    if (s.bkmode == 2) p.fillRect(br, s.back);
    p.setPen(s.text);
    p.drawText(rr, qf, t);
    p.end();
    gfx_update(g);
    return br.height();
}
/* StdFont.hFont: a font object of the GDI emulation, one per font (it follows the font's changes) */
static vb_i32 font_handle(const VFont &f)
{
    static std::map<const VFont *, vb_i32> handles;
    GdiObj o; o.type = 5;
    o.font = qfont(f);
    auto it = handles.find(&f);
    if (it != handles.end() && gdi.count(it->second)) { gdi[it->second] = o; return it->second; }
    return handles[&f] = gdi_new(o);
}
static vb_i64 g_CreateFontA(vb_i32 argc, vb_dllarg *a)
{
    GdiObj o; o.type = 5;
    o.font = QApplication::font();
    if (argc >= 14) {
        int h = (int)A(&a[0]);
        if (h) o.font.setPixelSize(std::abs(h));
        int wt = (int)A(&a[4]);
        o.font.setBold(wt >= 600);
        o.font.setItalic(A(&a[5]) != 0); o.font.setUnderline(A(&a[6]) != 0); o.font.setStrikeOut(A(&a[7]) != 0);
        QString face = astr(&a[13]);
        if (!face.isEmpty()) o.font.setFamily(face);
    }
    return gdi_new(o);
}
/* msimg32 */
static vb_i64 m_TransparentBlt(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 11) return 0;
    Gfx *d = gfx_of_dc((vb_i32)A(&a[0]));
    vb_i32 hs = (vb_i32)A(&a[5]);
    int ox, oy, sw = (int)A(&a[8]), sh = (int)A(&a[9]);
    QImage src = source_image(hs, (int)A(&a[6]), (int)A(&a[7]), sw, sh, &ox, &oy);
    if (!d || src.isNull() || sw <= 0 || sh <= 0) return 0;
    QImage part = src.copy(ox, oy, sw, sh).convertToFormat(QImage::Format_ARGB32);
    QRgb key = qcolor((long)A(&a[10]) & 0xFFFFFF).rgb() & 0xFFFFFF;
    for (int y = 0; y < part.height(); y++) {
        QRgb *l = (QRgb *)part.scanLine(y);
        for (int x = 0; x < part.width(); x++) if ((l[x] & 0xFFFFFF) == key) l[x] = 0;
    }
    QPainter p(&d->img);
    p.drawImage(QRect((int)A(&a[1]), (int)A(&a[2]), (int)A(&a[3]), (int)A(&a[4])), part);
    p.end();
    gfx_update(d);
    return 1;
}
static vb_i64 m_AlphaBlend(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 11) return 0;
    Gfx *d = gfx_of_dc((vb_i32)A(&a[0]));
    int ox, oy, sw = (int)A(&a[8]), sh = (int)A(&a[9]);
    QImage src = source_image((vb_i32)A(&a[5]), (int)A(&a[6]), (int)A(&a[7]), sw, sh, &ox, &oy);
    if (!d || src.isNull()) return 0;
    vb_u32 bf = (vb_u32)A(&a[10]);
    double alpha = ((bf >> 16) & 0xFF) / 255.0;
    QPainter p(&d->img);
    p.setOpacity(alpha);
    p.drawImage(QRect((int)A(&a[1]), (int)A(&a[2]), (int)A(&a[3]), (int)A(&a[4])), src.copy(ox, oy, sw, sh));
    p.end();
    gfx_update(d);
    return 1;
}

/* regions: CreateRectRgn ..., CombineRgn, SetWindowRgn (the shape of a form or a control) */
static vb_i64 rgn_new(const QRegion &r) { GdiObj o; o.type = 4; o.rgn = r; return gdi_new(o); }
static vb_i64 g_CreateRectRgn(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    return rgn_new(QRegion(QRect(QPoint((int)A(&a[0]), (int)A(&a[1])), QPoint((int)A(&a[2]) - 1, (int)A(&a[3]) - 1))));
}
static vb_i64 g_CreateEllipticRgn(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    return rgn_new(QRegion(QRect(QPoint((int)A(&a[0]), (int)A(&a[1])), QPoint((int)A(&a[2]) - 1, (int)A(&a[3]) - 1)), QRegion::Ellipse));
}
static vb_i64 g_CreateRoundRectRgn(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 6) return 0;
    QRect r(QPoint((int)A(&a[0]), (int)A(&a[1])), QPoint((int)A(&a[2]) - 1, (int)A(&a[3]) - 1));
    QPainterPath path;
    path.addRoundedRect(r, A(&a[4]) / 2.0, A(&a[5]) / 2.0);
    return rgn_new(QRegion(path.toFillPolygon().toPolygon()));
}
static vb_i64 g_CreatePolygonRgn(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    return rgn_new(QRegion(points_of(&a[0], (int)A(&a[1])), argc > 2 && A(&a[2]) == 2 ? Qt::WindingFill : Qt::OddEvenFill));
}
static vb_i64 g_CreatePolyPolygonRgn(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    int n = (int)A(&a[2]);
    vb_i32 *counts = n > 0 ? (vb_i32 *)vb_dllarg_ptr(&a[1], n * 4) : nullptr;
    if (!counts) return 0;
    int total = 0;
    for (int i = 0; i < n; i++) total += counts[i];
    QPolygon all = points_of(&a[0], total);
    QRegion r;
    int at = 0;
    for (int i = 0; i < n; i++) { r = r.united(QRegion(all.mid(at, counts[i]))); at += counts[i]; }
    return rgn_new(r);
}
static vb_i64 g_CombineRgn(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    GdiObj *d = gdi_of((vb_i32)A(&a[0])), *x = gdi_of((vb_i32)A(&a[1])), *y = gdi_of((vb_i32)A(&a[2]));
    if (!d || !x) return 0;
    QRegion r1 = x->rgn, r2 = y ? y->rgn : QRegion();
    switch ((int)A(&a[3])) {
    case 1: d->rgn = r1.intersected(r2); break;
    case 2: d->rgn = r1.united(r2); break;
    case 3: d->rgn = r1.xored(r2); break;
    case 4: d->rgn = r1.subtracted(r2); break;
    default: d->rgn = r1; break;
    }
    return d->rgn.isEmpty() ? 1 : (d->rgn.rectCount() == 1 ? 2 : 3);   /* NULLREGION, SIMPLEREGION, COMPLEXREGION */
}
static vb_i64 g_OffsetRgn(vb_i32 argc, vb_dllarg *a)
{
    GdiObj *r = argc >= 3 ? gdi_of((vb_i32)A(&a[0])) : nullptr;
    if (!r) return 0;
    r->rgn.translate((int)A(&a[1]), (int)A(&a[2]));
    return r->rgn.rectCount() > 1 ? 3 : 2;
}
static vb_i64 g_PtInRegion(vb_i32 argc, vb_dllarg *a)
{
    GdiObj *r = argc >= 3 ? gdi_of((vb_i32)A(&a[0])) : nullptr;
    return r && r->rgn.contains(QPoint((int)A(&a[1]), (int)A(&a[2])));
}
static vb_i64 u_SetWindowRgn(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc >= 2 ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w) return 0;
    GdiObj *r = gdi_of((vb_i32)A(&a[1]));
    /* inside a paint (SetWindowRgn in Form_Paint: PSC's round edge form) Qt must not change the window or its mask
       while it paints (a crash in QWidgetRepaintManager): after it, as Windows redraws after the WM_PAINT */
    bool later = painting || w->paintingActive();
    if (!r) {
        if (later) QTimer::singleShot(0, w, [w]() { w->clearMask(); }); else w->clearMask();
        return 1;
    }
    QRegion rg = r->rgn;
    bool frameless = false;
    if (w->isWindow()) {
        if (auto *fw = dynamic_cast<FormWidget *>(w)) {
            /* a region of the whole window (with its frame): here the client area is the window, without its frame
               from the first region on; every region is moved by the frame it had (the later ones were not: the
               shape moved at the next Form_Paint) */
            QVariant off = w->property("lbRgnOffset");
            if (!off.isValid() && !w->windowFlags().testFlag(Qt::FramelessWindowHint)) {
                Frame f = frame_of(fstate(fw->form));
                off = QPoint(-f.l, -f.t);
                w->setProperty("lbRgnOffset", off);
                frameless = true;
            }
            if (off.isValid()) rg.translate(off.toPoint());
        }
    }
    gdi.erase((vb_i32)A(&a[1]));               /* the window owns the region now */
    auto apply = [w, rg, frameless]() {
        if (frameless) { bool vis = w->isVisible(); w->setWindowFlag(Qt::FramelessWindowHint, true); if (vis) w->show(); }
        if (w->mask() != rg) w->setMask(rg);    /* (the same region again: no new paint, no new Form_Paint) */
    };
    if (later) QTimer::singleShot(0, w, apply); else apply();
    return 1;
}
static vb_i64 g_FillRgn(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    Gfx *g = gfx_of_dc((vb_i32)A(&a[0]));
    GdiObj *r = gdi_of((vb_i32)A(&a[1])), *b = gdi_of((vb_i32)A(&a[2]));
    if (!g || !r) return 0;
    QPainter p(&g->img);
    p.setClipRegion(r->rgn);
    p.fillRect(r->rgn.boundingRect(), b ? b->color : QColor(Qt::black));
    p.end();
    gfx_update(g);
    return 1;
}
static vb_i64 u_LoadImageA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 6) return 0;
    if (!(A(&a[5]) & 0x10)) return 0;           /* LR_LOADFROMFILE only: there are no resources of Windows here */
    QString f = astr(&a[1]).replace('\\', '/');
    QImage img(f);
    if (img.isNull()) return 0;
    GdiObj o; o.type = 3;
    o.bmp = new_bitmap(img.width(), img.height());
    o.bmp->img = img.convertToFormat(QImage::Format_RGB32);
    return gdi_new(o);
}

/* ---------------------------------------------------------------- DIBs: the pixels of a bitmap in an array
 * BITMAPINFOHEADER: 0 biSize, 4 biWidth, 8 biHeight (> 0: the last row first), 12 biPlanes, 14 biBitCount,
 * 16 biCompression, 20 biSizeImage. 32 bits: B G R x; 24 bits: B G R, each row padded to 4 bytes. */
static Gfx *bitmap_gfx(vb_i32 h)
{
    GdiObj *o = gdi_of(h);
    if (!o && pic_handles.count(h)) o = gdi_of(bitmap_of_pic(h));
    if (o && o->type == 3 && o->bmp) dib_in(o->bmp);
    return o && o->type == 3 ? o->bmp : nullptr;
}
/* the size of a BITMAPINFO with its color table (1, 4, 8 bits a pixel: biClrUsed colors, or all) */
static int dib_info_size(const unsigned char *bi)
{
    vb_u16 bpp; vb_i32 used, hs;
    memcpy(&hs, bi, 4); memcpy(&bpp, bi + 14, 2); memcpy(&used, bi + 32, 4);
    if (hs < 40 || hs > 124) hs = 40;
    return bpp <= 8 ? hs + 4 * (used > 0 && used <= (1 << bpp) ? used : (1 << bpp)) : hs;
}
static void dib_copy(QImage &img, unsigned char *bits, const unsigned char *bi, int start, int lines, bool to_bits)
{
    vb_i32 w, h, hs; vb_u16 bpp;
    memcpy(&w, bi + 4, 4); memcpy(&h, bi + 8, 4); memcpy(&bpp, bi + 14, 2); memcpy(&hs, bi, 4);
    if (hs < 40 || hs > 124) hs = 40;
    bool bottomup = h > 0;
    int H = std::abs(h), stride = ((w * bpp + 31) / 32) * 4;
    /* 1, 4, 8 bits: the colors of the color table (vbAccelerator's ImageList: the 1-bit masks of its icons) */
    unsigned char *pal = bpp <= 8 ? (unsigned char *)bi + hs : nullptr;
    int ncol = bpp <= 8 ? (dib_info_size(bi) - hs) / 4 : 0;
    if (pal && to_bits && bpp == 1) {           /* GetDIBits to 1 bit: black and white */
        const unsigned char bw[8] = { 0, 0, 0, 0, 255, 255, 255, 0 };
        memcpy(pal, bw, 8);
    }
    for (int r = start; r < start + lines && r < H; r++) {
        int y = bottomup ? H - 1 - r : r;
        if (y < 0 || y >= img.height()) continue;
        unsigned char *row = bits + (size_t)r * stride;
        QRgb *line = (QRgb *)img.scanLine(y);
        if (pal) {
            if (to_bits && bpp == 1) memset(row, 0, (size_t)stride);
            for (int x = 0; x < w && x < img.width(); x++) {
                if (to_bits) {
                    if (bpp == 1 && qGray(line[x]) >= 128) row[x >> 3] |= (unsigned char)(0x80 >> (x & 7));
                    continue;
                }
                int idx = bpp == 1 ? (row[x >> 3] >> (7 - (x & 7))) & 1 : bpp == 4 ? (row[x >> 1] >> ((x & 1) ? 0 : 4)) & 15 : row[x];
                if (idx >= ncol) idx = 0;
                line[x] = qRgb(pal[4 * idx + 2], pal[4 * idx + 1], pal[4 * idx]);
            }
            continue;
        }
        for (int x = 0; x < w && x < img.width(); x++) {
            if (bpp == 32) {
                if (to_bits) { QRgb c = line[x]; row[4 * x] = qBlue(c); row[4 * x + 1] = qGreen(c); row[4 * x + 2] = qRed(c); row[4 * x + 3] = 0; }
                else line[x] = qRgb(row[4 * x + 2], row[4 * x + 1], row[4 * x]);
            } else if (bpp == 24) {
                if (to_bits) { QRgb c = line[x]; row[3 * x] = qBlue(c); row[3 * x + 1] = qGreen(c); row[3 * x + 2] = qRed(c); }
                else line[x] = qRgb(row[3 * x + 2], row[3 * x + 1], row[3 * x]);
            }
        }
    }
}
static vb_i64 g_GetDIBits(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 7) return 0;
    Gfx *g = bitmap_gfx((vb_i32)A(&a[1]));
    unsigned char *bi = (unsigned char *)vb_dllarg_ptr(&a[5], 40);
    if (!g || !bi) return 0;
    QImage &img = g->img;
    vb_i32 w, h; vb_u16 bpp;
    memcpy(&bpp, bi + 14, 2);
    unsigned char *bits = (unsigned char *)(a[4].kind == VBD_INT && !a[4].i ? nullptr : vb_dllarg_ptr(&a[4], 1));
    if (!bits || bpp == 0) {                    /* the size of the bitmap only */
        w = img.width(); h = img.height(); bpp = 32;
        vb_u16 planes = 1; vb_i32 size = w * h * 4, zero = 0;
        memcpy(bi + 4, &w, 4); memcpy(bi + 8, &h, 4); memcpy(bi + 12, &planes, 2); memcpy(bi + 14, &bpp, 2);
        memcpy(bi + 16, &zero, 4); memcpy(bi + 20, &size, 4);
        return img.height();
    }
    if (bpp != 24 && bpp != 32 && bpp != 1) return 0;
    if (bpp == 1) bi = (unsigned char *)vb_dllarg_ptr(&a[5], dib_info_size(bi));
    if (!bi) return 0;
    int start = (int)A(&a[2]), lines = (int)A(&a[3]);
    dib_copy(img, bits, bi, start, lines, true);
    return lines;
}
static vb_i64 g_SetDIBits(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 7) return 0;
    Gfx *g = bitmap_gfx((vb_i32)A(&a[1]));
    unsigned char *bi = (unsigned char *)vb_dllarg_ptr(&a[5], 40), *bits = (unsigned char *)vb_dllarg_ptr(&a[4], 1);
    if (!g || !bi || !bits) return 0;
    bi = (unsigned char *)vb_dllarg_ptr(&a[5], dib_info_size(bi));   /* (with its color table) */
    if (!bi) return 0;
    int lines = (int)A(&a[3]);
    dib_copy(g->img, bits, bi, (int)A(&a[2]), lines, false);
    gfx_update(g);
    return lines;
}
static QImage dib_image(const unsigned char *bits, const unsigned char *bi)
{
    vb_i32 w, h;
    memcpy(&w, bi + 4, 4); memcpy(&h, bi + 8, 4);
    if (w <= 0 || h == 0 || w > 20000 || std::abs(h) > 20000) return QImage();
    QImage img(w, std::abs(h), QImage::Format_RGB32);
    dib_copy(img, (unsigned char *)bits, bi, 0, std::abs(h), false);
    return img;
}
static vb_i64 g_StretchDIBits(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 13) return 0;
    Gfx *d = gfx_of_dc((vb_i32)A(&a[0]));
    unsigned char *bits = (unsigned char *)vb_dllarg_ptr(&a[9], 1), *bi = (unsigned char *)vb_dllarg_ptr(&a[10], 40);
    if (!d || !bits || !bi) return 0;
    bi = (unsigned char *)vb_dllarg_ptr(&a[10], dib_info_size(bi));   /* (with its color table) */
    if (!bi) return 0;
    QImage src = dib_image(bits, bi);
    if (src.isNull()) return 0;
    int ws = (int)A(&a[7]), hs = (int)A(&a[8]), wd = (int)A(&a[3]), hd = (int)A(&a[4]);
    if (!ws || !hs || !wd || !hd) return 0;
    QImage part = src.copy((int)A(&a[5]), (int)A(&a[6]), std::abs(ws), std::abs(hs))
                     .mirrored((ws < 0) != (wd < 0), (hs < 0) != (hd < 0))
                     .scaled(std::abs(wd), std::abs(hd), Qt::IgnoreAspectRatio, Qt::FastTransformation);
    rop_blt(d, (int)A(&a[1]), (int)A(&a[2]), part, 0, 0, part.width(), part.height(), (vb_u32)A(&a[12]));
    return hs;
}
static vb_i64 g_SetDIBitsToDevice(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 12) return 0;
    Gfx *d = gfx_of_dc((vb_i32)A(&a[0]));
    unsigned char *bits = (unsigned char *)vb_dllarg_ptr(&a[9], 1), *bi = (unsigned char *)vb_dllarg_ptr(&a[10], 40);
    if (!d || !bits || !bi) return 0;
    bi = (unsigned char *)vb_dllarg_ptr(&a[10], dib_info_size(bi));   /* (with its color table) */
    if (!bi) return 0;
    QImage src = dib_image(bits, bi);
    if (src.isNull()) return 0;
    int w = (int)A(&a[3]), h = (int)A(&a[4]);
    rop_blt(d, (int)A(&a[1]), (int)A(&a[2]), src, (int)A(&a[5]), (int)A(&a[6]), w, h, 0xCC0020);
    return h;
}

/* ---------------------------------------------------------------- more drawing */
static vb_i64 g_CreateBrushIndirect(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 *lb = argc ? (vb_i32 *)vb_dllarg_ptr(&a[0], 12) : nullptr;
    if (!lb) return 0;
    GdiObj o; o.type = 2;
    o.style = lb[0] == 1 ? 1 : lb[0] == 2 ? 2 : 0;   /* BS_SOLID, BS_NULL, BS_HATCHED */
    o.width = lb[2];
    o.color = qcolor(lb[1] & 0xFFFFFF);
    return gdi_new(o);
}
static vb_i64 g_CreateFontIndirectA(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *lf = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 60) : nullptr;
    if (!lf) return 0;
    GdiObj o; o.type = 5;
    o.font = QApplication::font();
    vb_i32 h, wt; memcpy(&h, lf, 4); memcpy(&wt, lf + 16, 4);
    if (h) o.font.setPixelSize(std::abs(h));
    o.font.setBold(wt >= 600);
    o.font.setItalic(lf[20] != 0); o.font.setUnderline(lf[21] != 0); o.font.setStrikeOut(lf[22] != 0);
    char face[33]; memcpy(face, lf + 28, 32); face[32] = 0;
    if (face[0]) o.font.setFamily(ansi_q(face, (int)strnlen(face, 32)));
    return gdi_new(o);
}
static vb_i64 g_Pie(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 9) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    QRectF r(QPointF((double)A(&a[1]), (double)A(&a[2])), QPointF((double)A(&a[3]) - 1, (double)A(&a[4]) - 1));
    QPointF c = r.center();
    auto ang = [&](double x, double y) { return std::atan2(-(y - c.y()) * r.width() / std::max(1.0, r.height()), x - c.x()) * 180 / 3.14159265358979323846; };
    double a1 = ang((double)A(&a[5]), (double)A(&a[6])), a2 = ang((double)A(&a[7]), (double)A(&a[8]));
    double span = a2 - a1; if (span <= 0) span += 360;
    QPainter p; Gfx *g;
    if (!dc_painter(dc, p, &g)) return 0;
    p.drawPie(r, (int)(a1 * 16), (int)(span * 16));
    dc_done(p, g);
    return 1;
}
static vb_i64 u_DrawEdge(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    Gfx *g = gfx_of_dc((vb_i32)A(&a[0]));
    vb_i32 *r = (vb_i32 *)vb_dllarg_ptr(&a[1], 16);
    if (!g || !r) return 0;
    int edge = (int)A(&a[2]), fl = (int)A(&a[3]);
    QRect rr(QPoint(r[0], r[1]), QPoint(r[2] - 1, r[3] - 1));
    QPainter p(&g->img);
    QColor hi = qcolor(sys_color(20)), lt = qcolor(sys_color(22)), sh = qcolor(sys_color(16)), dk = qcolor(sys_color(21));
    auto side = [&](const QColor &tl, const QColor &br, QRect q) {
        p.setPen(tl);
        if (fl & 1) p.drawLine(q.topLeft(), q.bottomLeft());
        if (fl & 2) p.drawLine(q.topLeft(), q.topRight());
        p.setPen(br);
        if (fl & 4) p.drawLine(q.topRight(), q.bottomRight());
        if (fl & 8) p.drawLine(q.bottomLeft(), q.bottomRight());
    };
    if (edge & 0x3) side(edge & 1 ? lt : sh, edge & 1 ? dk : hi, rr);             /* the outer edge: raised / sunken */
    if (edge & 0xC) side(edge & 4 ? hi : dk, edge & 4 ? sh : lt, rr.adjusted(1, 1, -1, -1));
    if (fl & 0x800) p.fillRect(rr.adjusted(2, 2, -2, -2), qcolor(sys_color(15)));   /* BF_MIDDLE */
    p.end();
    gfx_update(g);
    return 1;
}
static vb_i64 g_FloodFill(vb_i32 argc, vb_dllarg *a, bool ext)
{
    if (argc < 4) return 0;
    vb_i32 dc = (vb_i32)A(&a[0]);
    Gfx *g = gfx_of_dc(dc);
    GdiObj *br = gdi_of(dc_state(dc).brush);
    if (!g) return 0;
    int x0 = (int)A(&a[1]), y0 = (int)A(&a[2]);
    QImage &img = g->img;
    if (x0 < 0 || y0 < 0 || x0 >= img.width() || y0 >= img.height()) return 0;
    QRgb key = qcolor((long)A(&a[3]) & 0xFFFFFF).rgb() & 0xFFFFFF, fill = (br ? br->color : QColor(Qt::white)).rgb();
    bool surface = ext && argc > 4 && A(&a[4]) == 1;   /* FLOODFILLSURFACE: the area of that color; else: up to that border */
    auto inside = [&](int x, int y) { QRgb c = img.pixel(x, y) & 0xFFFFFF; return surface ? c == key : c != key; };
    if (!inside(x0, y0) || (img.pixel(x0, y0) & 0xFFFFFF) == (fill & 0xFFFFFF)) return 1;
    std::vector<QPoint> st{ QPoint(x0, y0) };
    while (!st.empty()) {
        QPoint q = st.back(); st.pop_back();
        int x = q.x(), y = q.y();
        if (!inside(x, y) || (img.pixel(x, y) & 0xFFFFFF) == (fill & 0xFFFFFF)) continue;
        int l = x, r = x;
        while (l > 0 && inside(l - 1, y) && (img.pixel(l - 1, y) & 0xFFFFFF) != (fill & 0xFFFFFF)) l--;
        while (r < img.width() - 1 && inside(r + 1, y) && (img.pixel(r + 1, y) & 0xFFFFFF) != (fill & 0xFFFFFF)) r++;
        for (int i = l; i <= r; i++) {
            img.setPixel(i, y, fill);
            if (y > 0) st.push_back(QPoint(i, y - 1));
            if (y < img.height() - 1) st.push_back(QPoint(i, y + 1));
        }
    }
    gfx_update(g);
    return 1;
}
static vb_i64 g_FloodFill4(vb_i32 argc, vb_dllarg *a) { return g_FloodFill(argc, a, false); }
static vb_i64 g_ExtFloodFill(vb_i32 argc, vb_dllarg *a) { return g_FloodFill(argc, a, true); }
static vb_i64 gui_ret0(vb_i32, vb_dllarg *) { return 0; }
static vb_i64 gui_ret1(vb_i32, vb_dllarg *) { return 1; }
static vb_i64 gui_handle(vb_i32, vb_dllarg *) { static vb_i32 next = 0x00B00010; next += 4; return next; }
static vb_i64 u_RegisterWindowMessageA(vb_i32, vb_dllarg *) { static vb_i32 next = 0xC100; return next++; }
/* the program's windows are its main thread's: App.ThreadID (wqweto's cAsyncSocket finds its helper window by it -
   1 here made it create windows without end, Phase 36) */
static vb_i64 u_GetWindowThreadProcessId(vb_i32 argc, vb_dllarg *a)
{
    if (argc > 1) { vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[1], 4); if (p && a[1].kind == VBD_PTR) *p = (vb_i32)QCoreApplication::applicationPid(); }
    return vb_app_threadid();
}
static vb_i64 u_MapVirtualKeyA(vb_i32 argc, vb_dllarg *a) { return argc ? A(&a[0]) & 0xFF : 0; }
static vb_i64 u_GetMonitorInfoA(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 *mi = argc > 1 ? (vb_i32 *)vb_dllarg_ptr(&a[1], 40) : nullptr;
    QScreen *s = QGuiApplication::primaryScreen();
    if (!mi || !s) return 0;
    QRect g = s->geometry(), av = s->availableGeometry();
    mi[1] = g.left(); mi[2] = g.top(); mi[3] = g.right() + 1; mi[4] = g.bottom() + 1;
    mi[5] = av.left(); mi[6] = av.top(); mi[7] = av.right() + 1; mi[8] = av.bottom() + 1;
    mi[9] = 1;                                  /* MONITORINFOF_PRIMARY */
    return 1;
}
static vb_i64 u_MonitorFromWindow(vb_i32, vb_dllarg *) { return 0x00C00001; }
static vb_i64 u_EnumDisplaySettingsA(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *dm = argc > 2 ? (unsigned char *)vb_dllarg_ptr(&a[2], 124) : nullptr;
    QScreen *s = QGuiApplication::primaryScreen();
    vb_i32 mode = argc > 1 ? (vb_i32)A(&a[1]) : 0;
    if (!dm || !s || (mode >= 1 && mode != -1 && mode != -2)) return 0;   /* the current mode only */
    vb_i32 bpp = s->depth(), w = s->geometry().width(), h = s->geometry().height(), hz = (vb_i32)s->refreshRate();
    memcpy(dm + 104, &bpp, 4); memcpy(dm + 108, &w, 4); memcpy(dm + 112, &h, 4); memcpy(dm + 120, &hz, 4);
    return 1;
}
static vb_i64 u_GetClassLongA(vb_i32 argc, vb_dllarg *a)
{
    int idx = argc > 1 ? (int)A(&a[1]) : 0;
    return idx == -26 ? 0x0008 : 0;            /* GCL_STYLE: CS_DBLCLKS */
}
static vb_i64 u_MessageBoxIndirectA(vb_i32 argc, vb_dllarg *a)
{
    unsigned char *p = argc ? (unsigned char *)vb_dllarg_ptr(&a[0], 40) : nullptr;
    if (!p) return 0;
    vb_i32 flags; memcpy(&flags, p + 20, 4);
    vb_i32 mk = vb_mark();
    vb_i32 r = vb_msgbox_hook ? vb_msgbox_hook(vs(ansi_q(ptr_str(p, 12))), flags & 0xFFFF, vs(ansi_q(ptr_str(p, 16)))) : 1;
    vb_release(mk);
    return r;
}

/* the size of text in the font of a device context */
static vb_i64 g_GetTextExtentPoint32A(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    QString t = astr(&a[1]);
    if (A(&a[2]) >= 0) t = t.left((int)A(&a[2]));
    vb_i32 *sz = (vb_i32 *)vb_dllarg_ptr(&a[3], 8);
    if (!sz) return 0;
    QFontMetrics fm(dc_font((vb_i32)A(&a[0])));
    sz[0] = fm.horizontalAdvance(t); sz[1] = fm.height();
    return 1;
}
/* (Phase 59b) the same of a UTF-16 text (StrPtr): GetTextExtentPoint32W - on Windows too, for a DC of the program
   (wqweto's PrintersCombo measures its printers' names on GetDC(0) with its fonts: the width of its list) */
static vb_i64 g_GetTextExtentPoint32W(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    QString t = wstr_arg(&a[1]);
    if (A(&a[2]) >= 0) t = t.left((int)A(&a[2]));
    vb_i32 *sz = (vb_i32 *)vb_dllarg_ptr(&a[3], 8);
    if (!sz) return 0;
    QFontMetrics fm(dc_font((vb_i32)A(&a[0])));
    sz[0] = fm.horizontalAdvance(t); sz[1] = fm.height();
    return 1;
}
static vb_i64 g_GetTextMetricsA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    unsigned char *tm = (unsigned char *)vb_dllarg_ptr(&a[1], 53);
    if (!tm) return 0;
    QFont f = dc_font((vb_i32)A(&a[0]));
    QFontMetrics fm(f);
    vb_i32 v[8] = { fm.height(), fm.ascent(), fm.descent(), fm.leading() > 0 ? 0 : 0, fm.leading(),
                    fm.averageCharWidth(), fm.maxWidth(), f.bold() ? 700 : 400 };
    memset(tm, 0, 53);
    memcpy(tm, v, sizeof v);
    tm[44] = ' '; tm[45] = 255; tm[46] = '?'; tm[47] = ' ';   /* first, last, default, break character */
    tm[48] = f.italic(); tm[49] = f.underline(); tm[50] = f.strikeOut(); tm[51] = 0x26;   /* pitch and family */
    return 1;
}

static vb_i64 g_GetTextMetricsW(vb_i32 argc, vb_dllarg *a)   /* TEXTMETRICW: its characters as WCHARs */
{
    if (argc < 2) return 0;
    unsigned char *tm = (unsigned char *)vb_dllarg_ptr(&a[1], 57);
    if (!tm) return 0;
    QFont f = dc_font((vb_i32)A(&a[0]));
    QFontMetrics fm(f);
    vb_i32 v[8] = { fm.height(), fm.ascent(), fm.descent(), 0, fm.leading(), fm.averageCharWidth(), fm.maxWidth(), f.bold() ? 700 : 400 };
    memset(tm, 0, 57);
    memcpy(tm, v, sizeof v);
    vb_u16 ch[4] = { ' ', 0xFFFD, '?', ' ' };
    memcpy(tm + 44, ch, 8);
    tm[52] = f.italic(); tm[53] = f.underline(); tm[54] = f.strikeOut(); tm[55] = 0x26; tm[56] = 1;
    return 1;
}
/* EnumFontFamiliesExW(hDC, LOGFONTW, proc, lParam, 0): the families of the fonts of the system, each to the program's
   procedure (ENUMLOGFONTEXW, NEWTEXTMETRICEXW, TRUETYPE_FONTTYPE, lParam) until it gives 0 (Krool's FontCombo) */
static vb_i64 g_EnumFontFamiliesExW(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i64 proc = A(&a[2]);
    if (!vb_callback_fn(proc)) return 0;
    const unsigned char *lf = (const unsigned char *)vb_dllarg_ptr(&a[1], 92);
    QString want = lf ? QString::fromUtf16((const char16_t *)(lf + 28), 32) : QString();
    want.truncate(want.indexOf(QChar(0)) < 0 ? 32 : want.indexOf(QChar(0)));
    static unsigned char elf[348], ntm[100];
    vb_i32 r = 1;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    struct { QStringList families() const { return QFontDatabase::families(); }
             bool isPrivateFamily(const QString &f) const { return QFontDatabase::isPrivateFamily(f); }
             bool isFixedPitch(const QString &f) const { return QFontDatabase::isFixedPitch(f); } } fdb;
#else
    QFontDatabase fdb;                          /* (Qt 5 of the Windows builds: not static there) */
#endif
    QStringList fams = fdb.families();
    for (const QString &fam : fams) {
        if (!want.isEmpty() && fam.compare(want, Qt::CaseInsensitive)) continue;
        if (fdb.isPrivateFamily(fam)) continue;
        memset(elf, 0, sizeof elf); memset(ntm, 0, sizeof ntm);
        /* (the metrics of a 10-point face, not of each font: loading every font of the system took minutes) */
        struct { int height() const { return 16; } int ascent() const { return 13; } int descent() const { return 3; }
                 int leading() const { return 0; } int averageCharWidth() const { return 7; } int maxWidth() const { return 20; } } fm;
        vb_i32 h = -fm.height(); memcpy(elf, &h, 4);
        vb_i32 wt = 400; memcpy(elf + 16, &wt, 4);
        elf[23] = 1;                                          /* lfCharSet: DEFAULT_CHARSET */
        elf[27] = fdb.isFixedPitch(fam) ? 0x31 : 0x22;   /* FIXED_PITCH | FF_MODERN, VARIABLE_PITCH | FF_SWISS */
        wstr_put((vb_wchar *)(elf + 28), 32, fam);
        wstr_put((vb_wchar *)(elf + 92), 64, fam);            /* elfFullName */
        wstr_put((vb_wchar *)(elf + 220), 32, "Regular");    /* elfStyle */
        wstr_put((vb_wchar *)(elf + 284), 32, "Western");    /* elfScript */
        vb_i32 tv[8] = { fm.height(), fm.ascent(), fm.descent(), 0, fm.leading(), fm.averageCharWidth(), fm.maxWidth(), 400 };
        memcpy(ntm, tv, sizeof tv);
        vb_i32 args[4] = { vb_varptr(elf, sizeof elf), vb_varptr(ntm, sizeof ntm), 4, (vb_i32)A(&a[3]) };   /* TRUETYPE_FONTTYPE */
        r = vb_callback(proc, 4, args);
        if (vb_errpend || !r) break;
    }
    return r;
}
static vb_i64 g_FrameRgn(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 0;
    Gfx *g = gfx_of_dc((vb_i32)A(&a[0]));
    GdiObj *r = gdi_of((vb_i32)A(&a[1])), *b = gdi_of((vb_i32)A(&a[2]));
    if (!g || !r) return 0;
    int w = std::max(1, (int)A(&a[3])), h = std::max(1, (int)A(&a[4]));
    QRegion inner = r->rgn.intersected(r->rgn.translated(w, 0)).intersected(r->rgn.translated(-w, 0))
                           .intersected(r->rgn.translated(0, h)).intersected(r->rgn.translated(0, -h));
    QRegion edge = r->rgn.subtracted(inner);
    QPainter p(&g->img);
    p.setClipRegion(edge);
    p.fillRect(edge.boundingRect(), b ? b->color : QColor(Qt::black));
    p.end();
    gfx_update(g);
    return 1;
}
static vb_i64 g_InvertRgn(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    Gfx *g = gfx_of_dc((vb_i32)A(&a[0]));
    GdiObj *r = gdi_of((vb_i32)A(&a[1]));
    if (!g || !r) return 0;
    QPainter p(&g->img);
    p.setClipRegion(r->rgn);
    p.setCompositionMode(QPainter::RasterOp_SourceXorDestination);
    p.fillRect(r->rgn.boundingRect(), Qt::white);
    p.end();
    gfx_update(g);
    return 1;
}
static vb_i64 g_GetRgnBox(vb_i32 argc, vb_dllarg *a)
{
    GdiObj *r = argc >= 2 ? gdi_of((vb_i32)A(&a[0])) : nullptr;
    vb_i32 *rc = argc >= 2 ? (vb_i32 *)vb_dllarg_ptr(&a[1], 16) : nullptr;
    if (!r || !rc) return 0;
    QRect b = r->rgn.boundingRect();
    rc[0] = b.left(); rc[1] = b.top(); rc[2] = b.right() + 1; rc[3] = b.bottom() + 1;
    return r->rgn.isEmpty() ? 1 : r->rgn.rectCount() == 1 ? 2 : 3;
}

struct ApiName { const char *n; vb_apiext f; };
/* ---------------------------------------------------------------- more of the Planet Source Code programs */
/* msimg32 GradientFill: TRIVERTEX { x, y As Long; Red, Green, Blue, Alpha As Integer (8.8) }; rectangles
 * (GRADIENT_FILL_RECT_H 0, _V 1) and triangles (2) */
static vb_i64 m_GradientFill(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 6) return 0;
    int nv = (int)A(&a[2]), nm = (int)A(&a[4]), mode = (int)A(&a[5]);
    if (nv <= 0 || nm <= 0 || nv > 100000 || nm > 100000) return 0;
    unsigned char *v = (unsigned char *)vb_dllarg_ptr(&a[1], nv * 16);
    vb_i32 *m = (vb_i32 *)vb_dllarg_ptr(&a[3], nm * (mode == 2 ? 12 : 8));
    QPainter p; Gfx *g;
    if (!v || !m || !dc_painter((vb_i32)A(&a[0]), p, &g)) return 0;
    auto vx = [&](int i, int *x, int *y, QColor *c) {
        vb_i32 xy[2]; vb_u16 rgba[4];
        memcpy(xy, v + i * 16, 8); memcpy(rgba, v + i * 16 + 8, 8);
        *x = xy[0]; *y = xy[1];
        *c = QColor(rgba[0] >> 8, rgba[1] >> 8, rgba[2] >> 8);
    };
    p.setPen(Qt::NoPen);
    for (int k = 0; k < nm; k++) {
        if (mode == 2) {                        /* a triangle: each pixel weighs the colors of the corners */
            int x[3], y[3]; QColor c[3];
            bool ok = true;
            for (int j = 0; j < 3; j++) { int i = m[k * 3 + j]; if (i < 0 || i >= nv) { ok = false; break; } vx(i, &x[j], &y[j], &c[j]); }
            if (!ok) continue;
            double den = (double)(y[1] - y[2]) * (x[0] - x[2]) + (double)(x[2] - x[1]) * (y[0] - y[2]);
            if (den == 0) continue;
            int x0 = std::max(0, std::min({ x[0], x[1], x[2] })), x1 = std::min(g->img.width() - 1, std::max({ x[0], x[1], x[2] }));
            int y0 = std::max(0, std::min({ y[0], y[1], y[2] })), y1 = std::min(g->img.height() - 1, std::max({ y[0], y[1], y[2] }));
            p.end();
            for (int yy = y0; yy <= y1; yy++)
                for (int xx = x0; xx <= x1; xx++) {
                    double w0 = ((y[1] - y[2]) * (xx - x[2]) + (x[2] - x[1]) * (yy - y[2])) / den;
                    double w1 = ((y[2] - y[0]) * (xx - x[2]) + (x[0] - x[2]) * (yy - y[2])) / den;
                    double w2 = 1 - w0 - w1;
                    if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                    g->img.setPixel(xx, yy, qRgb((int)(w0 * c[0].red() + w1 * c[1].red() + w2 * c[2].red()),
                                                 (int)(w0 * c[0].green() + w1 * c[1].green() + w2 * c[2].green()),
                                                 (int)(w0 * c[0].blue() + w1 * c[1].blue() + w2 * c[2].blue())));
                }
            p.begin(&g->img);
            continue;
        }
        int i0 = m[k * 2], i1 = m[k * 2 + 1];
        if (i0 < 0 || i0 >= nv || i1 < 0 || i1 >= nv) continue;
        int xa, ya, xb, yb; QColor ca, cb;
        vx(i0, &xa, &ya, &ca); vx(i1, &xb, &yb, &cb);
        QLinearGradient gr(mode == 0 ? QPointF(xa, 0) : QPointF(0, ya), mode == 0 ? QPointF(xb, 0) : QPointF(0, yb));
        gr.setColorAt(0, ca); gr.setColorAt(1, cb);
        p.fillRect(QRect(QPoint(std::min(xa, xb), std::min(ya, yb)), QPoint(std::max(xa, xb) - 1, std::max(ya, yb) - 1)), gr);
    }
    dc_done(p, g);
    return 1;
}
/* GetBitmapBits / SetBitmapBits: the pixels of a bitmap as 32-bit B G R x */
static vb_i64 g_BitmapBits(vb_i32 argc, vb_dllarg *a, bool put)
{
    if (argc < 3) return 0;
    GdiObj *o = gdi_of((vb_i32)A(&a[0]));
    Gfx *b = o && o->type == 3 ? o->bmp : memdc_gfx((vb_i32)A(&a[0]));
    vb_i64 n = A(&a[1]);
    if (!b || n <= 0) return 0;
    QImage &img = b->img;
    if (img.format() != QImage::Format_RGB32) img = img.convertToFormat(QImage::Format_RGB32);
    vb_i64 total = (vb_i64)img.width() * img.height() * 4;
    if (n > total) n = total;
    unsigned char *buf = (unsigned char *)vb_dllarg_ptr(&a[2], (vb_i32)n);
    if (!buf) return 0;
    vb_i64 row = (vb_i64)img.width() * 4;
    for (vb_i64 off = 0; off < n; off += row) {
        vb_i64 k = std::min(row, n - off);
        unsigned char *line = img.scanLine((int)(off / row));
        if (put) memcpy(line, buf + off, (size_t)k); else memcpy(buf + off, line, (size_t)k);
    }
    if (put) gfx_update(b);
    return n;
}
static vb_i64 g_GetBitmapBits(vb_i32 argc, vb_dllarg *a) { return g_BitmapBits(argc, a, false); }
static vb_i64 g_SetBitmapBits(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    vb_dllarg b[3] = { a[0], a[1], a[2] };
    return g_BitmapBits(3, b, true);
}
/* PlgBlt: a rectangle of the source onto a parallelogram (three corners: upper left, upper right, lower left) */
static vb_i64 g_PlgBlt(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 7) return 0;
    vb_i32 *pt = (vb_i32 *)vb_dllarg_ptr(&a[1], 24);
    int sw = (int)A(&a[5]), sh = (int)A(&a[6]), ox, oy;
    if (!pt || sw <= 0 || sh <= 0) return 0;
    QImage src = source_image((vb_i32)A(&a[2]), (int)A(&a[3]), (int)A(&a[4]), sw, sh, &ox, &oy);
    if (src.isNull()) return 0;
    QPainter p; Gfx *g;
    if (!dc_painter((vb_i32)A(&a[0]), p, &g)) return 0;
    QTransform t(double(pt[2] - pt[0]) / sw, double(pt[3] - pt[1]) / sw,
                 double(pt[4] - pt[0]) / sh, double(pt[5] - pt[1]) / sh, pt[0], pt[1]);
    p.setTransform(t);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(QPoint(0, 0), src, QRect(ox, oy, sw, sh));
    dc_done(p, g);
    return 1;
}
/* ExtCreateRegion: RGNDATA = RGNDATAHEADER (32 bytes: dwSize, iType, nCount, nRgnSize, rcBound) + nCount RECTs */
static vb_i64 g_ExtCreateRegion(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    vb_i64 size = A(&a[1]);
    vb_i32 *h = (vb_i32 *)vb_dllarg_ptr(&a[2], 32);
    if (!h || h[2] < 0) return 0;
    vb_i32 *r = (vb_i32 *)vb_dllarg_ptr(&a[2], 32 + h[2] * 16);
    if (!r || (size && size < 32 + (vb_i64)h[2] * 16)) return 0;
    r += 8;
    QRegion rgn;
    for (int i = 0; i < h[2]; i++, r += 4) rgn += QRect(QPoint(r[0], r[1]), QPoint(r[2] - 1, r[3] - 1));
    return rgn_new(rgn);
}
/* GetWindowPlacement / SetWindowPlacement: WINDOWPLACEMENT (44 bytes) */
static vb_i64 u_GetWindowPlacement(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    QWidget *w = widget_of_hwnd((vb_i32)A(&a[0]));
    vb_i32 *wp = (vb_i32 *)vb_dllarg_ptr(&a[1], 44);
    if (!w || !wp) return 0;
    QWidget *t = w->window();
    QRect g = t->normalGeometry().isValid() ? t->normalGeometry() : t->frameGeometry();
    wp[0] = 44; wp[1] = 0;
    wp[2] = !t->isVisible() ? 0 : t->isMinimized() ? 2 : t->isMaximized() ? 3 : 1;   /* SW_HIDE, SHOWMINIMIZED ... */
    wp[3] = wp[4] = -1; wp[5] = wp[6] = -1;
    wp[7] = g.left(); wp[8] = g.top(); wp[9] = g.right() + 1; wp[10] = g.bottom() + 1;
    return 1;
}
static vb_i64 u_SetWindowPlacement(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    QWidget *w = widget_of_hwnd((vb_i32)A(&a[0]));
    vb_i32 *wp = (vb_i32 *)vb_dllarg_ptr(&a[1], 44);
    if (!w || !wp) return 0;
    QWidget *t = w->window();
    t->setGeometry(QRect(QPoint(wp[7], wp[8]), QPoint(wp[9] - 1, wp[10] - 1)));
    if (wp[2] == 2 || wp[2] == 6 || wp[2] == 7) t->showMinimized();
    else if (wp[2] == 3) t->showMaximized();
    else if (wp[2] == 0) t->hide();
    else t->showNormal();
    return 1;
}
/* SetPropA / GetPropA / RemovePropA: values kept by window and name (or atom) */
static std::map<std::pair<vb_i32, QString>, vb_i64> wprops;
static QString prop_key(vb_dllarg *a) { return a->kind == VBD_STR ? astr(a).toLower() : QString("#%1").arg(A(a)); }
static vb_i64 u_SetPropA(vb_i32 argc, vb_dllarg *a) { if (argc < 3) return 0; wprops[{ (vb_i32)A(&a[0]), prop_key(&a[1]) }] = A(&a[2]); return 1; }
static vb_i64 u_GetPropA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    auto it = wprops.find({ (vb_i32)A(&a[0]), prop_key(&a[1]) });
    return it == wprops.end() ? 0 : it->second;
}
static vb_i64 u_RemovePropA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    auto it = wprops.find({ (vb_i32)A(&a[0]), prop_key(&a[1]) });
    if (it == wprops.end()) return 0;
    vb_i64 v = it->second; wprops.erase(it); return v;
}
/* SetPropW / GetPropW / RemovePropW (Windows: of the program's windows - Krool's ComCtlsSetSubclass marks its trackbar
   with GetPropW / SetPropW "ComCtlsSubclassInit"; user32's went to a window of Windows of the same number, and the
   second run found the mark there and did not subclass) */
static QString prop_key_w(vb_dllarg *a)
{
    if (a->kind == VBD_INT && (vb_u64)a->i < 0x10000) return QString("#%1").arg(a->i);
    return (a->kind == VBD_INT || a->kind == VBD_PTR) ? wstr_arg(a).toLower() : prop_key(a);
}
static vb_i64 u_SetPropW(vb_i32 argc, vb_dllarg *a) { if (argc < 3) return 0; wprops[{ (vb_i32)A(&a[0]), prop_key_w(&a[1]) }] = A(&a[2]); return 1; }
static vb_i64 u_GetPropW(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    auto it = wprops.find({ (vb_i32)A(&a[0]), prop_key_w(&a[1]) });
    return it == wprops.end() ? 0 : it->second;
}
static vb_i64 u_RemovePropW(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    auto it = wprops.find({ (vb_i32)A(&a[0]), prop_key_w(&a[1]) });
    if (it == wprops.end()) return 0;
    vb_i64 v = it->second; wprops.erase(it); return v;
}
/* DrawFrameControl: the face and the 3-D edges of a button (the frame types are drawn alike) */
static vb_i64 u_DrawFrameControl(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 *r = (vb_i32 *)vb_dllarg_ptr(&a[1], 16);
    QPainter p; Gfx *g;
    if (!r || !dc_painter((vb_i32)A(&a[0]), p, &g)) return 0;
    QRect rr(QPoint(r[0], r[1]), QPoint(r[2] - 1, r[3] - 1));
    bool pushed = (A(&a[3]) & 0x0200) != 0;      /* DFCS_PUSHED */
    p.fillRect(rr, qcolor(sys_color(15)));
    p.setPen(qcolor(sys_color(pushed ? 16 : 20)));
    p.drawLine(rr.topLeft(), rr.topRight()); p.drawLine(rr.topLeft(), rr.bottomLeft());
    p.setPen(qcolor(sys_color(pushed ? 20 : 16)));
    p.drawLine(rr.bottomLeft(), rr.bottomRight()); p.drawLine(rr.topRight(), rr.bottomRight());
    dc_done(p, g);
    return 1;
}
static vb_i64 g_GetTextColor(vb_i32 argc, vb_dllarg *a) { if (argc < 1) return 0; return vbcolor(dc_state((vb_i32)A(&a[0])).text.rgb()); }
static vb_i64 g_GetBkColor(vb_i32 argc, vb_dllarg *a) { if (argc < 1) return 0; return vbcolor(dc_state((vb_i32)A(&a[0])).back.rgb()); }
static vb_i64 g_GetColorAdjustment(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i16 *ca = (vb_i16 *)vb_dllarg_ptr(&a[1], 24);
    if (!ca) return 0;
    memset(ca, 0, 24);
    ca[0] = 24; ca[3] = ca[4] = ca[5] = 10000; ca[7] = 10000;     /* caSize, gammas, reference white */
    return 1;
}
static vb_i64 one_true(vb_i32, vb_dllarg *) { return 1; }
static vb_i64 zero_false(vb_i32, vb_dllarg *) { return 0; }
static vb_i64 mpr_no_network(vb_i32, vb_dllarg *) { return 1222; }   /* ERROR_NO_NETWORK */
static vb_i64 mpr_no_more(vb_i32, vb_dllarg *) { return 259; }       /* ERROR_NO_MORE_ITEMS */
/* winmm timeSetEvent / timeKillEvent: the callback (AddressOf) on the program's thread, by a QTimer */
static std::map<vb_i32, QTimer *> mm_timers;
static vb_i64 w_timeSetEvent(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 0;
    static vb_i32 next_id = 1;
    int delay = (int)A(&a[0]);
    vb_i64 fn = A(&a[2]), user = A(&a[3]), flags = A(&a[4]);
    if (!vb_callback_fn(fn)) return 0;
    vb_i32 id = next_id++;
    auto *t = new QTimer;
    t->setSingleShot(!(flags & 1));             /* TIME_PERIODIC */
    t->setTimerType(Qt::PreciseTimer);
    QObject::connect(t, &QTimer::timeout, [id, fn, user, t]() {
        vb_i32 args[5] = { id, 0, (vb_i32)user, 0, 0 };
        vb_callback(fn, 5, args);
        if (t->isSingleShot()) { mm_timers.erase(id); t->deleteLater(); }
    });
    mm_timers[id] = t;
    t->start(std::max(1, delay));
    return id;
}
static vb_i64 w_timeKillEvent(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 97;                     /* MMSYSERR_INVALPARAM */
    auto it = mm_timers.find((vb_i32)A(&a[0]));
    if (it == mm_timers.end()) return 97;
    it->second->stop(); it->second->deleteLater(); mm_timers.erase(it);
    return 0;
}

#include "winapi_wnd.inc"
#include "winapi_ext.inc"
#include "winapi_ctl.inc"
#include "apimenu.inc"
#include "otherwnd.inc"
#include "winapi_dlg.inc"

static const ApiName gui_user32[] = {
    /* (16/12/2026: the scroll bars of a window - winapi_ext.inc) */
    { "SetScrollInfo", u_SetScrollInfo }, { "GetScrollInfo", u_GetScrollInfo }, { "SetScrollPos", u_SetScrollPos },
    { "GetScrollPos", u_GetScrollPos }, { "SetScrollRange", u_SetScrollRange }, { "GetScrollRange", u_GetScrollRange },
    { "ShowScrollBar", u_ShowScrollBar }, { "EnableScrollBar", u_EnableScrollBar },
    { "GetWindowPlacement", u_GetWindowPlacement }, { "SetWindowPlacement", u_SetWindowPlacement },
    { "SetPropA", u_SetPropA }, { "GetPropA", u_GetPropA }, { "RemovePropA", u_RemovePropA },
    { "DrawFrameControl", u_DrawFrameControl }, { "DrawAnimatedRects", one_true }, { "GetInputState", zero_false },
    { "GetWindowRgn", zero_false },             /* ERROR: the window has no region of its own */
    { "CreateCaret", one_true }, { "ShowCaret", one_true }, { "HideCaret", one_true }, { "DestroyCaret", one_true },
    { "SetCaretPos", one_true }, { "ChangeDisplaySettingsA", zero_false }, { "ChangeDisplaySettings", zero_false },
    { "GetAsyncKeyState", u_GetAsyncKeyState }, { "GetKeyState", u_GetKeyState }, { "GetKeyboardState", u_GetKeyboardState },
    { "keybd_event", u_keybd_event },
    { "FindWindowA", u_FindWindowA }, { "FindWindowExA", u_FindWindowExA },
    { "GetWindowTextA", u_GetWindowTextA }, { "GetWindowTextLengthA", u_GetWindowTextLengthA }, { "SetWindowTextA", u_SetWindowTextA },
    { "ShowWindow", u_ShowWindow }, { "IsWindow", u_IsWindow }, { "IsWindowVisible", u_IsWindowVisible },
    { "IsWindowEnabled", u_IsWindowEnabled }, { "IsIconic", u_IsIconic }, { "IsZoomed", u_IsZoomed },
    { "EnableWindow", u_EnableWindow }, { "MoveWindow", u_MoveWindow }, { "BringWindowToTop", u_BringWindowToTop },
    { "SetForegroundWindow", u_BringWindowToTop }, { "SetActiveWindow", u_BringWindowToTop },
    { "GetParent", u_GetParent }, { "GetAncestor", u_GetAncestor }, { "SetParent", u_SetParent }, { "DestroyWindow", u_DestroyWindow },
    { "CloseWindow", u_CloseWindow }, { "FlashWindow", u_FlashWindow }, { "FlashWindowEx", u_FlashWindow },
    { "GetWindow", u_GetWindow }, { "GetClassNameA", u_GetClassNameA },
    { "WindowFromPoint", u_WindowFromPoint }, { "ChildWindowFromPoint", u_WindowFromPoint },
    { "GetFocus", u_GetFocus }, { "SetFocus", u_SetFocus }, { "SetCapture", u_SetCapture }, { "GetCapture", u_GetCapture },
    { "ReleaseCapture", u_ReleaseCapture }, { "InvalidateRect", u_InvalidateRect }, { "UpdateWindow", u_UpdateWindow },
    { "RedrawWindow", u_RedrawWindow }, { "LockWindowUpdate", u_LockWindowUpdate },
    { "EnumWindows", u_EnumWindows }, { "EnumChildWindows", u_EnumChildWindows },
    { "GetWindowLongA", u_GetWindowLongA }, { "SetWindowLongA", u_SetWindowLongA },
    { "SetLayeredWindowAttributes", u_SetLayeredWindowAttributes },
    { "GetSystemMenu", u_GetSystemMenu }, { "GetMenuItemID", u_GetMenuItemID },
    { "ShowCursor", u_ShowCursor }, { "SystemParametersInfoA", u_SystemParametersInfoA }, { "GetSysColor", u_GetSysColor }, { "GetSysColorBrush", u_GetSysColorBrush },
    { "SendMessageA", u_SendMessageA }, { "SendMessageLongA", u_SendMessageA }, { "SendMessageStringA", u_SendMessageA },
    { "SendMessageLong", u_SendMessageA }, { "SendMessageString", u_SendMessageA },
    { "PostMessageA", u_PostMessageA }, { "SendMessageTimeoutA", u_SendMessageA },
    { "FillRect", u_FillRect }, { "FrameRect", u_FrameRect }, { "DrawTextA", u_DrawTextA }, { "DrawTextExA", u_DrawTextA }, { "DrawTextW", u_DrawTextW }, { "DrawTextExW", u_DrawTextW },
    { "TabbedTextOutA", u_TabbedTextOutA }, { "TabbedTextOut", u_TabbedTextOutA },
    { "SetWindowRgn", u_SetWindowRgn }, { "LoadImageA", u_LoadImageA }, { "LoadBitmapA", u_LoadImageA },
    { "DrawEdge", u_DrawEdge }, { "RegisterWindowMessageA", u_RegisterWindowMessageA },
    { "GetWindowThreadProcessId", u_GetWindowThreadProcessId }, { "MapVirtualKeyA", u_MapVirtualKeyA },
    { "PeekMessageA", u_PeekMessageA }, { "GetMonitorInfoA", u_GetMonitorInfoA }, { "MonitorFromWindow", u_MonitorFromWindow },
    { "MonitorFromPoint", u_MonitorFromWindow }, { "EnumDisplaySettingsA", u_EnumDisplaySettingsA },
    { "GetClassLongA", u_GetClassLongA }, { "SetClassLongA", gui_ret0 }, { "SetWindowWord", gui_ret0 },
    { "GetWindowWord", gui_ret0 }, { "MessageBoxIndirectA", u_MessageBoxIndirectA },
    { "CreatePopupMenu", gui_handle }, { "CreateMenu", gui_handle }, { "DestroyMenu", gui_ret1 }, { "IsMenu", gui_ret1 },
    { "SetMenuItemBitmaps", gui_ret1 }, { "InsertMenuItemA", gui_ret1 }, { "GetMenuItemInfoA", gui_ret0 },
    { "SetMenuItemInfoA", gui_ret1 }, { "GetMenuItemRect", gui_ret0 }, { "RemoveMenu", gui_ret1 }, { "DeleteMenu", gui_ret1 },
    { "AppendMenuA", gui_ret1 }, { "InsertMenuA", gui_ret1 }, { "ModifyMenuA", gui_ret1 }, { "DrawMenuBar", gui_ret1 },
    { "CheckMenuItem", gui_ret0 }, { "EnableMenuItem", gui_ret0 }, { "SetMenuDefaultItem", gui_ret1 },
    { "LoadCursorFromFileA", gui_handle }, { "LoadCursorA", gui_handle }, { "LoadIconA", gui_handle },
    { "GetCursor", gui_handle }, { "SetCursor", gui_ret0 }, { "SetSystemCursor", gui_ret1 }, { "DestroyCursor", gui_ret1 },
    { "DestroyIcon", gui_ret1 }, { "DrawIconEx", gui_ret1 }, { "DrawIcon", gui_ret1 }, { "SetKeyboardState", gui_ret1 },
    { "GetQueueStatus", gui_ret0 }, { "PaintDesktop", gui_ret1 }, { "BlockInput", gui_ret1 }, { "SetDoubleClickTime", gui_ret1 },
    { "GetClipCursor", gui_ret1 }, { "DrawFocusRect", u_DrawFocusRect }, { "InvertRect", gui_ret1 }, { "DrawStateA", u_DrawStateA }, { "DrawState", u_DrawStateA },
    { "CreateWindowExA", u_CreateWindowExA }, { "CreateWindowEx", u_CreateWindowExA }, { "CreateWindowExW", u_CreateWindowExW },
    { "AnimateWindow", u_ShowWindow }, { "UpdateLayeredWindow", gui_ret1 },
    { "RegisterClassExA", u_RegisterClassExA }, { "RegisterClassA", u_RegisterClassA },
    { "RegisterClassEx", u_RegisterClassExA }, { "RegisterClass", u_RegisterClassA },
    { "UnregisterClassA", u_UnregisterClassA }, { "UnregisterClass", u_UnregisterClassA },
    { "GetClassInfoExA", u_GetClassInfoExA }, { "DefWindowProcA", u_DefWindowProcA }, { "DefWindowProc", u_DefWindowProcA },
    { "CallWindowProcA", u_CallWindowProcA }, { "CallWindowProc", u_CallWindowProcA },
    { "GetMessageA", u_GetMessageA }, { "GetMessage", u_GetMessageA }, { "PeekMessage", u_PeekMessageA },
    { "TranslateMessage", u_TranslateMessage }, { "DispatchMessageA", u_DispatchMessageA },
    { "DispatchMessage", u_DispatchMessageA }, { "PostQuitMessage", u_PostQuitMessage },
    { "PostThreadMessageA", u_PostThreadMessageA }, { "BeginPaint", u_BeginPaint }, { "EndPaint", u_EndPaint },
    { "EnumThreadWindows", u_EnumThreadWindows }, { "GetCurrentThreadId", gui_ret1 },
};
/* SetViewportOrgEx ... (hDC, [x, y,] lpPoint): the old origin 0, 0 (a DC of the runtime has none); 1 */
static vb_i64 g_org_ex(vb_i32 argc, vb_dllarg *a)
{
    if (argc >= 2 && (a[argc - 1].kind == VBD_PTR || (a[argc - 1].kind == VBD_INT && a[argc - 1].i))) {
        vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[argc - 1], 8);
        if (p) { p[0] = 0; p[1] = 0; }
    }
    return 1;
}
static vb_i64 g_simplergn(vb_i32, vb_dllarg *) { return 2; }   /* SIMPLEREGION */
static const ApiName gui_gdi32[] = {
    { "GetBitmapBits", g_GetBitmapBits }, { "SetBitmapBits", g_SetBitmapBits }, { "PlgBlt", g_PlgBlt },
    { "ExtCreateRegion", g_ExtCreateRegion }, { "GetTextColor", g_GetTextColor }, { "GetBkColor", g_GetBkColor },
    { "GetColorAdjustment", g_GetColorAdjustment }, { "SetColorAdjustment", one_true }, { "SetTextJustification", one_true },
    { "CreateCompatibleDC", g_CreateCompatibleDC },
    { "CreateHalftonePalette", g_CreatePalette }, { "CreatePalette", g_CreatePalette }, { "SelectPalette", g_SelectPalette },
    { "RealizePalette", zero_false },
    { "CreateEnhMetaFileA", g_CreateEnhMetaFile }, { "CreateEnhMetaFileW", g_CreateEnhMetaFile },
    { "CreateEnhMetaFile", g_CreateEnhMetaFile }, { "CloseEnhMetaFile", g_CloseEnhMetaFile },
    { "DeleteEnhMetaFile", g_DeleteEnhMetaFile }, { "CreateDCA", g_CreateDCA }, { "DeleteDC", g_DeleteDC },
    { "CreateCompatibleBitmap", g_CreateCompatibleBitmap }, { "CreateBitmap", g_CreateBitmap2 }, { "CreatePen", g_CreatePen },
    /* (vbAccelerator's controls, MR on Discord 15/12/2026) */
    { "CreateBitmapIndirect", g_CreateBitmapIndirect }, { "CreateRectRgnIndirect", g_CreateRectRgnIndirect },
    { "PatBlt", g_PatBlt }, { "SaveDC", g_SaveDC }, { "RestoreDC", g_RestoreDC },
    { "CreateSolidBrush", g_CreateSolidBrush }, { "CreateHatchBrush", g_CreateHatchBrush }, { "GetStockObject", g_GetStockObject },
    { "CreatePatternBrush", g_CreatePatternBrush }, { "Escape", zero_false },
    { "SelectObject", g_SelectObject }, { "DeleteObject", g_DeleteObject }, { "GetObjectA", g_GetObjectA },
    { "SetTextColor", g_SetTextColor }, { "SetBkColor", g_SetBkColor }, { "SetBkMode", g_SetBkMode },
    { "SetStretchBltMode", g_SetStretchBltMode }, { "MoveToEx", g_MoveToEx }, { "LineTo", g_LineTo },
    { "Rectangle", g_Rectangle }, { "Ellipse", g_Ellipse }, { "RoundRect", g_RoundRect },
    { "Polygon", g_Polygon }, { "PolyPolygon", g_PolyPolygon }, { "PolyPolyline", g_PolyPolyline }, { "Polyline", g_Polyline }, { "PolyBezier", g_PolyBezier }, { "TextOutA", g_TextOutA },
    { "CreateFontA", g_CreateFontA },
    { "CreateRectRgn", g_CreateRectRgn }, { "CreateEllipticRgn", g_CreateEllipticRgn },
    { "CreateRoundRectRgn", g_CreateRoundRectRgn }, { "CreatePolygonRgn", g_CreatePolygonRgn },
    { "CreatePolyPolygonRgn", g_CreatePolyPolygonRgn }, { "CombineRgn", g_CombineRgn }, { "OffsetRgn", g_OffsetRgn },
    { "PtInRegion", g_PtInRegion }, { "FillRgn", g_FillRgn },
    { "FrameRgn", g_FrameRgn }, { "InvertRgn", g_InvertRgn }, { "PaintRgn", g_FillRgn }, { "GetRgnBox", g_GetRgnBox },
    { "GetTextExtentPoint32A", g_GetTextExtentPoint32A }, { "GetTextExtentPointA", g_GetTextExtentPoint32A },
    { "GetTextExtentPoint32W", g_GetTextExtentPoint32W }, { "GetTextExtentPointW", g_GetTextExtentPoint32W },
    { "GetTextMetricsA", g_GetTextMetricsA }, { "GetTextMetricsW", g_GetTextMetricsW }, { "EnumFontFamiliesExW", g_EnumFontFamiliesExW },
    { "GetDIBits", g_GetDIBits }, { "SetDIBits", g_SetDIBits }, { "StretchDIBits", g_StretchDIBits },
    { "SetDIBitsToDevice", g_SetDIBitsToDevice }, { "CreateBrushIndirect", g_CreateBrushIndirect },
    { "CreateFontIndirectA", g_CreateFontIndirectA }, { "CreateFontIndirect", g_CreateFontIndirectA }, { "Pie", g_Pie },
    { "FloodFill", g_FloodFill4 }, { "ExtFloodFill", g_ExtFloodFill },
    { "SetGraphicsMode", gui_ret1 }, { "SetMapMode", g_SetMapMode }, { "GetMapMode", g_GetMapMode }, { "GetPolyFillMode", gui_ret1 }, { "SetPolyFillMode", gui_ret1 },
    { "GdiTransparentBlt", m_TransparentBlt }, { "SetROP2", gui_ret1 }, { "GetDeviceGammaRamp", gui_ret0 },
    { "SetDeviceGammaRamp", gui_ret0 }, { "AddFontResourceA", gui_ret1 }, { "RemoveFontResourceA", gui_ret1 },
    { "BeginPath", gui_ret1 }, { "EndPath", gui_ret1 }, { "SelectClipRgn", gui_ret1 }, { "GdiFlush", gui_ret1 },
    /* (VBCCR's drawing of a parent's background: the origins and clips of a DC kept as they are) */
    { "SetViewportOrgEx", g_org_ex }, { "SetWindowOrgEx", g_org_ex }, { "OffsetWindowOrgEx", g_org_ex },
    { "OffsetViewportOrgEx", g_org_ex }, { "GetViewportOrgEx", g_org_ex }, { "GetWindowOrgEx", g_org_ex },
    { "ExcludeClipRect", g_simplergn }, { "IntersectClipRect", g_simplergn }, { "ExtSelectClipRgn", g_simplergn },
    { "GetClipRgn", gui_ret0 }, { "GetLayout", gui_ret0 }, { "SetLayout", gui_ret0 }, { "GetTextAlign", gui_ret0 },
    { "SetTextAlign", gui_ret0 },
};
#ifdef _WIN32
static QImage win_icon_image(vb_i32 h);         /* (realdc.inc) */
#endif
/* OleCreatePictureIndirect(PICTDESC, riid, fOwn, IPic): a StdPicture of a bitmap (or an icon) handle */
static vb_i64 o_OleCreatePictureIndirect(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return (vb_i32)0x80070057;     /* E_INVALIDARG */
    unsigned char *pd = (unsigned char *)vb_dllarg_ptr(&a[0], 12);
    if (!pd) return (vb_i32)0x80070057;
    vb_i32 type, h;
    memcpy(&type, pd + 4, 4); memcpy(&h, pd + 8, 4);
    QImage img;
    Gfx *g = bitmap_gfx(h);
    if (g) img = g->img.copy();
    else if (GdiObj *io = gdi_of(h); io && io->type == 6) img = io->icon;   /* an icon of the runtime (ImageList_GetIcon:
                                                                            vbAccelerator's ImageList ItemPicture) */
#ifdef _WIN32
    else if (type == 3 && !pic_handles.count(h)) img = win_icon_image(h);   /* an icon of Windows (realdc.inc) */
#endif
    else { auto it = pic_handles.find(h); if (it != pic_handles.end() && it->second) img = it->second->img; }
    vbobj pic = new_pic(img, type == 3 ? 3 : type == 4 && emf_handles.count(h) ? 4 : 1);   /* (an EMF of CloseEnhMetaFile) */
    if (type == 1 && g && gdi_of(h)) {          /* PICTYPE_BITMAP: the picture is that bitmap (Handle = h, its bits:
                                                   VB6 oracle DEV-48/dib1), fPictureOwnsHandle: it goes with it */
        Pic *pp = pic_of(pic); pp->gdi = h; pp->own = argc > 2 && A(&a[2]) != 0;
    }
    if (type == 4 && emf_handles.count(h)) {
        GdiObj *eo = gdi_of(h);
        if (eo && eo->emf) { Pic *pp = pic_of(pic); pp->vec = eo->emf; pp->vorg = eo->emforg; }   /* (its vectors) */
    }
    vb_oaddref(pic);                            /* the object variable's reference */
    if (a[3].kind == VBD_PTR && a[3].p) *(vb_i64 *)a[3].p = vb_objmap(pic);   /* (the object: map kind 5) */
    return 0;                                   /* S_OK */
}
static const ApiName gui_other[] = {
    { "InitializeFlatSB", c_InitializeFlatSB }, { "UninitializeFlatSB", c_InitializeFlatSB },
    { "FlatSB_SetScrollInfo", u_SetScrollInfo }, { "FlatSB_GetScrollInfo", u_GetScrollInfo },
    { "FlatSB_SetScrollPos", u_SetScrollPos }, { "FlatSB_GetScrollPos", u_GetScrollPos },
    { "FlatSB_SetScrollRange", u_SetScrollRange }, { "FlatSB_GetScrollRange", u_GetScrollRange },
    { "FlatSB_ShowScrollBar", u_ShowScrollBar }, { "FlatSB_EnableScrollBar", u_EnableScrollBar },
    { "FlatSB_SetScrollProp", c_InitializeFlatSB }, { "FlatSB_GetScrollProp", c_FlatSB_GetScrollProp },
    { "OleCreatePictureIndirect", o_OleCreatePictureIndirect },
    { "Shell_NotifyIconA", s_Shell_NotifyIconA }, { "Shell_NotifyIcon", s_Shell_NotifyIconA },
#ifndef _WIN32
    { "SHBrowseForFolderA", s_SHBrowseForFolderA }, { "SHBrowseForFolder", s_SHBrowseForFolderA },
#endif
    { "GetOpenFileNameA", c_GetOpenFileNameA }, { "GetSaveFileNameA", c_GetSaveFileNameA },
    { "ChooseColorA", c_ChooseColorA }, { "CommDlgExtendedError", c_CommDlgExtendedError },
    { "TransparentBlt", m_TransparentBlt }, { "AlphaBlend", m_AlphaBlend }, { "OleTranslateColor", o_OleTranslateColor },
    { "GradientFill", m_GradientFill }, { "timeSetEvent", w_timeSetEvent }, { "timeKillEvent", w_timeKillEvent },
};
#ifndef _WIN32
static const ApiName gui_ext[] = {          /* winapi_ext.inc (Phase 20.17): before the tables above */
    /* Raw Input of the keyboard, ToUnicode, setupapi's device lists (UsbBarcodeScanner) */
    { "RegisterRawInputDevices", u_RegisterRawInputDevices }, { "GetRegisteredRawInputDevices", u_GetRegisteredRawInputDevices },
    { "GetRawInputData", u_GetRawInputData }, { "GetRawInputDeviceList", u_GetRawInputDeviceList },
    { "GetRawInputDeviceInfoW", u_GetRawInputDeviceInfoW }, { "GetRawInputDeviceInfoA", u_GetRawInputDeviceInfoA },
    { "GetRawInputDeviceInfo", u_GetRawInputDeviceInfoA }, { "ToUnicode", u_ToUnicode }, { "ToUnicodeEx", u_ToUnicode },
    { "SetupDiGetClassDevsA", sa_SetupDiGetClassDevs }, { "SetupDiGetClassDevsW", sa_SetupDiGetClassDevs },
    { "SetupDiGetClassDevs", sa_SetupDiGetClassDevs }, { "SetupDiDestroyDeviceInfoList", sa_one },
    { "SetupDiEnumDeviceInfo", sa_zero }, { "SetupDiGetDeviceRegistryPropertyA", sa_zero },
    { "SetupDiGetDeviceRegistryPropertyW", sa_zero }, { "SetupDiGetDevicePropertyW", sa_zero },
    /* the menus of user32 (apimenu.inc, 20.20.2) */
    { "CreatePopupMenu", u_CreatePopupMenu }, { "CreateMenu", u_CreateMenu }, { "DestroyMenu", u_DestroyMenu },
    { "IsMenu", u_IsMenu }, { "AppendMenuA", u_AppendMenuA }, { "AppendMenu", u_AppendMenuA }, { "AppendMenuW", u_AppendMenuW },
    { "InsertMenuA", u_InsertMenuA }, { "InsertMenu", u_InsertMenuA }, { "InsertMenuW", u_InsertMenuW },
    { "ModifyMenuA", u_ModifyMenuA }, { "ModifyMenu", u_ModifyMenuA }, { "ModifyMenuW", u_ModifyMenuW },
    { "InsertMenuItemA", u_InsertMenuItemA }, { "InsertMenuItem", u_InsertMenuItemA }, { "InsertMenuItemW", u_InsertMenuItemW },
    { "SetMenuItemInfoA", u_SetMenuItemInfoA }, { "SetMenuItemInfo", u_SetMenuItemInfoA }, { "SetMenuItemInfoW", u_SetMenuItemInfoW },
    { "GetMenuItemInfoA", u_GetMenuItemInfoA }, { "GetMenuItemInfo", u_GetMenuItemInfoA }, { "GetMenuItemInfoW", u_GetMenuItemInfoW },
    { "RemoveMenu", u_RemoveMenu }, { "DeleteMenu", u_DeleteMenu }, { "CheckMenuItem", u_CheckMenuItem },
    { "CheckMenuRadioItem", u_CheckMenuRadioItem }, { "EnableMenuItem", u_EnableMenuItem },
    { "SetMenuDefaultItem", u_SetMenuDefaultItem }, { "GetMenuDefaultItem", u_GetMenuDefaultItem },
    { "GetMenuItemCount", u_GetMenuItemCount2 }, { "GetMenuItemID", u_GetMenuItemID2 }, { "GetSubMenu", u_GetSubMenu2 },
    { "GetMenuState", u_GetMenuState }, { "GetMenuStringA", u_GetMenuStringA }, { "GetMenuString", u_GetMenuStringA },
    { "GetMenuStringW", u_GetMenuStringW }, { "TrackPopupMenu", u_TrackPopupMenu2 }, { "TrackPopupMenuEx", u_TrackPopupMenuEx },
    { "CreateDIBSection", g_CreateDIBSection }, { "SetDIBColorTable", g_SetDIBColorTable },
    { "GetDIBColorTable", g_GetDIBColorTable }, { "GetObjectA", g_GetObjectA2 }, { "GetObject", g_GetObjectA2 },
    { "GetObjectW", g_GetObjectW }, { "GetObjectType", g_GetObjectType }, { "CreateFontIndirectW", g_CreateFontIndirectW },
    { "CreateIconIndirect", u_CreateIconIndirect }, { "GetIconInfo", u_GetIconInfo }, { "CopyIcon", u_CopyIcon },
    { "CreateIconFromResourceEx", u_CreateIconFromResourceEx }, { "CreateIconFromResource", u_CreateIconFromResourceEx },
    { "DestroyIcon", u_DestroyIcon }, { "DestroyCursor", u_DestroyIcon }, { "DrawIconEx", u_DrawIconEx }, { "DrawIcon", u_DrawIcon },
    { "SystemParametersInfoA", u_SystemParametersInfoA2 }, { "SystemParametersInfo", u_SystemParametersInfoA2 },
    { "SystemParametersInfoW", u_SystemParametersInfoW }, { "GetMonitorInfoA", u_GetMonitorInfoA2 },
    { "GetMonitorInfo", u_GetMonitorInfoA2 }, { "GetMonitorInfoW", u_GetMonitorInfoW },
    { "RegisterClassExW", u_RegisterClassExW }, { "RegisterClassW", u_RegisterClassW }, { "SendMessageW", u_SendMessageW },
    { "GetClassInfoExW", u_GetClassInfoExW }, { "UnregisterClassW", u_UnregisterClassW }, { "SetClassLongW", gui_ret0 }, { "SetClassLongPtrW", gui_ret0 },
    { "SendMessageTimeoutW", u_SendMessageW }, { "TrackMouseEvent", u_TrackMouseEvent }, { "_TrackMouseEvent", u_TrackMouseEvent },
    /* (vbAccelerator's controls, MR on Discord 15/12/2026) */
    { "ScrollDC", u_ScrollDC }, { "FindExecutableA", s_FindExecutableA },
    { "FindExecutable", s_FindExecutableA }, { "ImageList_GetImageRect", c_ImageList_GetImageRect },
    { "ImageList_Create", c_ImageList_Create }, { "ImageList_Destroy", c_ImageList_Destroy },
    { "ImageList_Duplicate", c_ImageList_Duplicate }, { "ImageList_Add", c_ImageList_Add },
    { "ImageList_AddMasked", c_ImageList_AddMasked }, { "ImageList_Replace", c_ImageList_Replace },
    { "ImageList_ReplaceIcon", c_ImageList_ReplaceIcon }, { "ImageList_AddIcon", c_ImageList_AddIcon },
    { "ImageList_Remove", c_ImageList_Remove }, { "ImageList_RemoveAll", c_ImageList_RemoveAll },
    { "ImageList_GetImageCount", c_ImageList_GetImageCount }, { "ImageList_SetImageCount", c_ImageList_SetImageCount },
    { "ImageList_GetIconSize", c_ImageList_GetIconSize }, { "ImageList_SetIconSize", c_ImageList_SetIconSize },
    { "ImageList_SetBkColor", c_ImageList_SetBkColor }, { "ImageList_GetBkColor", c_ImageList_GetBkColor },
    { "ImageList_SetOverlayImage", c_ImageList_SetOverlayImage }, { "ImageList_Draw", c_ImageList_Draw },
    { "ImageList_DrawEx", c_ImageList_DrawEx }, { "ImageList_DrawIndirect", c_ImageList_DrawIndirect },
    { "ImageList_GetIcon", c_ImageList_GetIcon }, { "ImageList_ExtractIcon", c_ImageList_GetIcon },
    { "ImageList_Copy", c_ImageList_Copy }, { "ImageList_GetImageInfo", c_ImageList_GetImageInfo },
    { "ImageList_LoadImageA", c_ImageList_LoadImageA }, { "ImageList_LoadImage", c_ImageList_LoadImageA },
    { "ImageList_LoadImageW", c_ImageList_LoadImageW }, { "ImageList_BeginDrag", c_iml_one },
    { "ImageList_EndDrag", c_iml_one }, { "ImageList_DragEnter", c_iml_one }, { "ImageList_DragLeave", c_iml_one },
    { "ImageList_DragMove", c_iml_one }, { "ImageList_DragShowNolock", c_iml_one },
    { "SetWindowSubclass", c_SetWindowSubclass }, { "#410", c_SetWindowSubclass },
    { "GetWindowSubclass", c_GetWindowSubclass }, { "#411", c_GetWindowSubclass },
    { "RemoveWindowSubclass", c_RemoveWindowSubclass }, { "#412", c_RemoveWindowSubclass },
    { "DefSubclassProc", c_DefSubclassProc }, { "#413", c_DefSubclassProc },
    { "GetComboBoxInfo", u_GetComboBoxInfo },
    { "GetDlgItem", u_GetDlgItem }, { "GetDlgCtrlID", u_GetDlgCtrlID }, { "SendDlgItemMessageA", u_SendDlgItemMessageA },
    { "SendDlgItemMessage", u_SendDlgItemMessageA }, { "InitCommonControls", u_InitCommonControls },
    { "InitCommonControlsEx", u_InitCommonControls }, { "TaskDialogIndirect", c_TaskDialogIndirect }, { "IsWindowUnicode", u_IsWindowUnicode }, { "RegisterDeviceNotificationW", u_RegisterDeviceNotification }, { "RegisterDeviceNotificationA", u_RegisterDeviceNotification }, { "RegisterDeviceNotification", u_RegisterDeviceNotification }, { "UnregisterDeviceNotification", u_InitCommonControls }, { "TaskDialog", c_TaskDialog },
    { "SHGetFileInfoA", s_SHGetFileInfoA }, { "SHGetFileInfo", s_SHGetFileInfoA }, { "SHGetFileInfoW", s_SHGetFileInfoW },
    { "SHCreateItemFromParsingName", s_SHCreateItemFromParsingName }, { "SHCreateItemFromIDList", s_SHCreateItemFromIDList },
    { "SHGetKnownFolderItem", s_SHGetKnownFolderItem }, { "SHGetKnownFolderIDList", s_SHGetKnownFolderIDList },
    { "SHGetKnownFolderPath", s_SHGetKnownFolderPath }, { "ILCreateFromPathW", s_ILCreateFromPathW }, { "ILCreateFromPath", s_ILCreateFromPathW },
    { "PSGetPropertySystem", ps_GetPropertySystem }, { "PSGetPropertyDescription", ps_GetPropertyDescription },
    { "PSGetPropertyDescriptionByName", ps_GetPropertyDescriptionByName },
    { "PSGetPropertyDescriptionListFromString", ps_GetPropertyDescriptionListFromString },
    { "PSGetPropertyKeyFromName", ps_GetPropertyKeyFromName }, { "PSGetNameFromPropertyKey", ps_GetNameFromPropertyKey },
    { "PSFormatPropertyValue", ps_FormatPropertyValue },
    { "SHGetIDListFromObject", s_SHGetIDListFromObject }, { "ExtractIconExW", s_ExtractIconExW }, { "ExtractIconExA", s_ExtractIconExW },
    { "InsertMenuItemW", gui_ret1 },
    { "SetWindowsHookExW", u_SetWindowsHookEx }, { "SetWindowsHookExA", u_SetWindowsHookEx }, { "SetWindowsHookEx", u_SetWindowsHookEx },
    { "UnhookWindowsHookEx", u_UnhookWindowsHookEx }, { "CallNextHookEx", u_CallNextHookEx },
    { "SHGetImageList", s_SHGetImageList }, { "#727", s_SHGetImageList },
    { "ImageList_CoCreateInstance", c_ImageList_CoCreateInstance }, { "HIMAGELIST_QueryInterface", c_HIMAGELIST_QueryInterface },
    { "GdiplusStartup", gp_Startup }, { "GdiplusShutdown", gp_ok }, { "GdipLoadImageFromFile", gp_LoadImageFromFile },
    { "GdipLoadImageFromFileICM", gp_LoadImageFromFile }, { "GdipCreateBitmapFromFile", gp_CreateBitmapFromFile },
    { "GdipCreateBitmapFromFileICM", gp_CreateBitmapFromFile }, { "GdipCreateBitmapFromHBITMAP", gp_CreateBitmapFromHBITMAP },
    { "GdipCreateBitmapFromHICON", gp_CreateBitmapFromHICON }, { "GdipCreateBitmapFromScan0", gp_CreateBitmapFromScan0 },
    { "GdipCloneImage", gp_CloneImage }, { "GdipDisposeImage", gp_DisposeImage }, { "GdipGetImageWidth", gp_GetImageWidth },
    { "GdipGetImageHeight", gp_GetImageHeight }, { "GdipGetImageDimension", gp_GetImageDimension },
    { "GdipGetImagePixelFormat", gp_GetImagePixelFormat }, { "GdipGetImageType", gp_GetImageType },
    { "GdipBitmapGetPixel", gp_BitmapGetPixel }, { "GdipBitmapSetPixel", gp_BitmapSetPixel },
    { "GdipBitmapLockBits", gp_BitmapLockBits }, { "GdipBitmapUnlockBits", gp_BitmapUnlockBits },
    { "GdipCreateHBITMAPFromBitmap", gp_CreateHBITMAPFromBitmap }, { "GdipCreateHICONFromBitmap", gp_CreateHICONFromBitmap },
    { "GdipGetImageEncodersSize", gp_GetImageEncodersSize }, { "GdipGetImageEncoders", gp_GetImageEncoders },
    { "GdipGetImageDecodersSize", gp_GetImageEncodersSize }, { "GdipGetImageDecoders", gp_GetImageEncoders },
    { "GdipSaveImageToFile", gp_SaveImageToFile }, { "GdipCreateFromHDC", gp_CreateFromHDC },
    { "GdipCreateFromHWND", gp_CreateFromHWND }, { "GdipGetImageGraphicsContext", gp_GetImageGraphicsContext },
    { "GdipDeleteGraphics", gp_DeleteGraphics }, { "GdipGraphicsClear", gp_GraphicsClear },
    { "GdipSetSmoothingMode", gp_SetSmoothingMode }, { "GdipSetInterpolationMode", gp_SetInterpolationMode },
    { "GdipSetPixelOffsetMode", gp_set_any }, { "GdipSetCompositingQuality", gp_set_any }, { "GdipSetCompositingMode", gp_set_any },
    { "GdipSetTextRenderingHint", gp_set_any }, { "GdipSetPageUnit", gp_set_any },
    { "GdipDrawImage", gp_DrawImage }, { "GdipDrawImageI", gp_DrawImage }, { "GdipDrawImageRect", gp_DrawImageRect },
    { "GdipDrawImageRectI", gp_DrawImageRect }, { "GdipDrawImageRectRect", gp_DrawImageRectRect },
    { "GdipDrawImageRectRectI", gp_DrawImageRectRect }, { "GdipCreatePen1", gp_CreatePen1 }, { "GdipDeletePen", gp_DeleteObj },
    { "GdipSetPenColor", gp_SetPenColor }, { "GdipSetPenWidth", gp_SetPenWidth }, { "GdipCreateSolidFill", gp_CreateSolidFill },
    { "GdipDeleteBrush", gp_DeleteObj }, { "GdipSetSolidFillColor", gp_SetSolidFillColor },
    { "GdipDrawLine", gp_DrawLine }, { "GdipDrawLineI", gp_DrawLine }, { "GdipDrawRectangle", gp_DrawRectangle },
    { "GdipDrawRectangleI", gp_DrawRectangle }, { "GdipFillRectangle", gp_FillRectangle }, { "GdipFillRectangleI", gp_FillRectangle },
    { "GdipDrawEllipse", gp_DrawEllipse }, { "GdipDrawEllipseI", gp_DrawEllipse }, { "GdipFillEllipse", gp_FillEllipse },
    { "GdipFillEllipseI", gp_FillEllipse }, { "GdipDrawPolygon", gp_DrawPolygon }, { "GdipDrawPolygonI", gp_DrawPolygonI },
    { "GdipFillPolygon", gp_FillPolygon }, { "GdipFillPolygonI", gp_FillPolygonI },
    { "GdipTranslateWorldTransform", gp_TranslateWorldTransform }, { "GdipScaleWorldTransform", gp_ScaleWorldTransform },
    { "GdipRotateWorldTransform", gp_RotateWorldTransform }, { "GdipResetWorldTransform", gp_ResetWorldTransform },
    { "GdipImageRotateFlip", gp_ImageRotateFlip }, { "GdipGetImageThumbnail", gp_GetImageThumbnail },
    /* gdipx.inc (wqweto's controls) */
    { "GdipCreateImageAttributes", gp_CreateImageAttributes }, { "GdipDisposeImageAttributes", gp_DeleteObj },
    { "GdipSetImageAttributesColorMatrix", gp_SetImageAttributesColorMatrix },
    { "GdipSetImageAttributesColorKeys", gp_SetImageAttributesColorKeys },
    { "GdipCreateFontFamilyFromName", gp_CreateFontFamilyFromName }, { "GdipDeleteFontFamily", gp_DeleteObj },
    { "GdipGetGenericFontFamilySansSerif", gp_GetGenericFontFamilySansSerif }, { "GdipCreateFont", gp_CreateFont },
    { "GdipCreateFontFromDC", gp_CreateFontFromDC }, { "GdipDeleteFont", gp_DeleteObj },
    { "GdipCreateStringFormat", gp_CreateStringFormat }, { "GdipDeleteStringFormat", gp_DeleteObj },
    { "GdipSetStringFormatAlign", gp_SetStringFormatAlign }, { "GdipSetStringFormatLineAlign", gp_SetStringFormatLineAlign },
    { "GdipSetStringFormatFlags", gp_SetStringFormatFlags }, { "GdipDrawString", gp_DrawString },
    { "GdipMeasureString", gp_MeasureString }, { "GdipNewPrivateFontCollection", gp_NewPrivateFontCollection },
    { "GdipPrivateAddFontFile", gp_PrivateAddFontFile }, { "GdipGetFontCollectionFamilyList", gp_GetFontCollectionFamilyList },
    { "GdipDeletePrivateFontCollection", gp_DeletePrivateFontCollection },
    { "GdipCreatePath", gp_CreatePath }, { "GdipDeletePath", gp_DeleteObj }, { "GdipAddPathArc", gp_AddPathArc },
    { "GdipClosePathFigure", gp_ClosePathFigure }, { "GdipDrawPath", gp_DrawPath }, { "GdipFillPath", gp_FillPath },
    { "GdipCreateMatrix", gp_CreateMatrix }, { "GdipDeleteMatrix", gp_DeleteObj }, { "GdipCloneMatrix", gp_CloneMatrix },
    { "GdipTranslateMatrix", gp_TranslateMatrix }, { "GdipSetWorldTransform", gp_SetWorldTransform },
    { "GdipCreateTexture2I", gp_CreateTexture2I }, { "GdipScaleTextureTransform", gp_ScaleTextureTransform },
    { "GdipSetPenDashStyle", gp_SetPenDashStyle }, { "GdipSetClipRectI", gp_SetClipRectI },
    { "GdipBeginContainer2", gp_BeginContainer2 }, { "GdipEndContainer", gp_EndContainer },
    { "GdipCreateEffect", gp_CreateEffect }, { "GdipSetEffectParameters", gp_SetEffectParameters },
    { "GdipBitmapApplyEffect", gp_BitmapApplyEffect }, { "GdipDeleteEffect", gp_DeleteObj },
    { "GdipCloneBitmapAreaI", gp_CloneBitmapAreaI }, { "GdipLoadImageFromStream", gp_LoadImageFromStream },
    { "GdipSaveImageToStream", gp_SaveImageToStream },
};
#endif
#ifdef _WIN32
static vb_apiext win_gdi_fwd(const char *lib, const char *name, vb_apiext f);   /* (realdc.inc) */
#ifdef _WIN64
static vb_i64 w64_SendInput(vb_i32 argc, vb_dllarg *a);           /* (realdc.inc, Phase 59) */
static vb_i64 w64_CreateDIBSection(vb_i32 argc, vb_dllarg *a);
#endif
static QImage win_icon_image(vb_i32 h);
static vb_apiext win_bridge(const char *lib, const char *name);
#endif
static vb_apiext gui_api(const char *lib, const char *name)
{
#ifdef _WIN32
    /* on Windows the real procedures where no window or device context of the program is involved */
    static const char *const real[] = { "GetAsyncKeyState", "GetKeyState", "GetKeyboardState", "SetKeyboardState",
        "keybd_event", "GetSysColor", "SystemParametersInfoA", "ShowCursor", "OleTranslateColor", "GetMonitorInfoA",
        "MonitorFromPoint", "EnumDisplaySettingsA", "RegisterWindowMessageA", "MapVirtualKeyA", "AddFontResourceA",
        "RemoveFontResourceA", "SetSystemCursor", "LoadCursorFromFileA", "LoadCursorA", "LoadIconA", "GetCursor",
        "SetCursor", "DestroyCursor", "DestroyIcon", "BlockInput", "SetDoubleClickTime", "GetClipCursor",
        "GetQueueStatus", "GetDeviceGammaRamp", "SetDeviceGammaRamp", "PaintDesktop", "timeSetEvent", "timeKillEvent",
        "GetInputState", "ChangeDisplaySettingsA", "ChangeDisplaySettings", "CreateCaret", "ShowCaret", "HideCaret",
        "DestroyCaret", "SetCaretPos", "GdiFlush",
        /* the window classes and the message loop: Windows' own (winapi_wnd.inc is the one of Linux) */
        "RegisterClassExA", "RegisterClassA", "RegisterClassEx", "RegisterClass", "UnregisterClassA", "UnregisterClass",
        "GetClassInfoExA", "CreateWindowExA", "CreateWindowEx", "DefWindowProcA", "DefWindowProc", "CallWindowProcA",
        "CallWindowProc", "GetMessageA", "GetMessage", "TranslateMessage",
        "DispatchMessageA", "DispatchMessage", "PostQuitMessage", "PostThreadMessageA", "BeginPaint", "EndPaint",
        "EnumThreadWindows", "GetCurrentThreadId", 0 };
    for (int i = 0; real[i]; i++) if (!strcmp(real[i], name)) return nullptr;
    /* the W ones of the program's windows (their numbers are the runtime's; dll.c gives a window of Windows itself to
       user32): GetWindowLongW / SetWindowLongW of ssc_Subclass (bUnicode) went to a window of Windows of the same
       number - "SetWindowLong failed, error #5" */
    static const char *const wsame_w[] = { "GetWindowLongW", "SetWindowLongW", "GetClassLongW", "PostMessageW", 0 };
    char anw[64];
    for (int i = 0; wsame_w[i]; i++)
        if (!strcmp(wsame_w[i], name)) { snprintf(anw, sizeof anw, "%.*sA", (int)strlen(name) - 1, name); name = anw; break; }
    if (vb_apiext f = win_bridge(lib, name)) { ensure_app(); return f; }   /* (bitmaps of the runtime to Windows') */
#ifdef _WIN64
    /* (Phase 59, wqweto's VbVncServer: 64-bit Windows) VB6's 28-byte INPUTs to the 40-byte ones of 64-bit user32; the
       bits of a DIB section of a DC of Windows as a number of the program (realdc.inc) */
    if (!strcmp(lib, "user32") && !strcmp(name, "SendInput")) return w64_SendInput;
    if (!strcmp(lib, "gdi32") && !strcmp(name, "CreateDIBSection")) { ensure_app(); return w64_CreateDIBSection; }
#endif
    if (!strcmp(lib, "user32") && !strcmp(name, "FindWindowExW")) { ensure_app(); return u_FindWindowExW; }
    if (!strcmp(lib, "user32") && !strcmp(name, "SendMessageW")) { ensure_app(); return u_SendMessageW; }
    if (!strcmp(lib, "user32") && !strcmp(name, "GetClassNameW")) { ensure_app(); return u_GetClassNameW; }
    if (!strcmp(lib, "user32") && !strcmp(name, "IsWindowUnicode")) { ensure_app(); return u_IsWindowUnicode; }
    if (!strcmp(lib, "user32") && !strcmp(name, "GetDlgItem")) { ensure_app(); return uw_GetDlgItem; }
    if (!strcmp(lib, "user32") && !strcmp(name, "SetPropW")) { ensure_app(); return u_SetPropW; }
    if (!strcmp(lib, "user32") && !strcmp(name, "GetPropW")) { ensure_app(); return u_GetPropW; }
    if (!strcmp(lib, "user32") && !strcmp(name, "RemovePropW")) { ensure_app(); return u_RemovePropW; }
    if (!strcmp(lib, "user32") && !strcmp(name, "GetDlgCtrlID")) { ensure_app(); return uw_GetDlgCtrlID; }
    if (!strcmp(lib, "user32") && (!strcmp(name, "SendDlgItemMessageA") || !strcmp(name, "SendDlgItemMessage"))) { ensure_app(); return uw_SendDlgItemMessageA; }
#else
    /* the W ones that take no string (fafalone's ucSimplePlayer: GetWindowLongW): the A ones here */
    static const char *const wsame[] = { "GetWindowLongW", "SetWindowLongW", "GetClassLongW", "CallWindowProcW",
        "DefWindowProcW", "GetMessageW", "PeekMessageW", "DispatchMessageW", "PostMessageW", "PostThreadMessageW", 0 };
    char an[64];
    for (int i = 0; wsame[i]; i++)
        if (!strcmp(wsame[i], name)) { snprintf(an, sizeof an, "%.*sA", (int)strlen(name) - 1, name); name = an; break; }
#endif
    /* the windows of other programs too (otherwnd.inc, Phase 38) */
    if (!strcmp(lib, "user32"))
        for (auto &e : gui_other_windows) if (!strcmp(e.n, name)) { ensure_app(); return e.f; }
#ifndef _WIN32
    if (!strcmp(lib, "user32"))                 /* the dialog boxes (winapi_dlg.inc) */
        for (auto &e : gui_dlg) if (!strcmp(e.n, name)) { ensure_app(); return e.f; }
    for (size_t i = 0; i < sizeof gui_ext / sizeof *gui_ext; i++)
        if (!strcmp(gui_ext[i].n, name)) { ensure_app(); return gui_ext[i].f; }
    if (!strcmp(lib, "hhctrl.ocx") && (!strcmp(name, "HtmlHelpA") || !strcmp(name, "HtmlHelp") || !strcmp(name, "HtmlHelpW"))) {
        ensure_app();
        return name[8] == 'W' ? h_HtmlHelpW : h_HtmlHelpA;
    }
    if (!strcmp(lib, "mpr")) {                  /* the network of Windows: none (ERROR_NO_NETWORK, ERROR_NO_MORE_ITEMS) */
        static const char *const nonet[] = { "WNetOpenEnumA", "WNetOpenEnumW", "WNetOpenEnum", "WNetGetConnectionA",
            "WNetGetConnectionW", "WNetGetConnection", "WNetGetUniversalNameA", "WNetGetUniversalName",
            "WNetAddConnection2A", "WNetAddConnection2", "WNetCancelConnection2A", "WNetCancelConnection2",
            "WNetGetResourceInformationA", "WNetGetResourceParentA", 0 };
        for (int i = 0; nonet[i]; i++) if (!strcmp(nonet[i], name)) return mpr_no_network;
        if (!strcmp(name, "WNetEnumResourceA") || !strcmp(name, "WNetEnumResourceW") || !strcmp(name, "WNetEnumResource"))
            return mpr_no_more;
        if (!strcmp(name, "WNetCloseEnum")) return zero_false;
    }
#else
    /* SetWindowSubclass & co. of a form / control: the runtime's (the messages it makes of Qt's events, as GWL_WNDPROC);
       of a window of Windows itself dll.c calls comctl32's (vb_hwnd_foreign) */
    static const ApiName subcls[] = { { "SetWindowSubclass", c_SetWindowSubclass }, { "#410", c_SetWindowSubclass },
        { "GetWindowSubclass", c_GetWindowSubclass }, { "#411", c_GetWindowSubclass },
        { "RemoveWindowSubclass", c_RemoveWindowSubclass }, { "#412", c_RemoveWindowSubclass },
        { "DefSubclassProc", c_DefSubclassProc }, { "#413", c_DefSubclassProc } };
    if (!strcmp(lib, "comctl32"))
        for (auto &e : subcls) if (!strcmp(e.n, name)) { ensure_app(); return e.f; }
    if (!strcmp(lib, "lbrt")) {                 /* (dll.c: wqweto's InitHookingThunk(WH_CBT) - winapi_ext.inc) */
        if (!strcmp(name, "CbtHook")) { ensure_app(); return lb_CbtHook; }
        if (!strcmp(name, "CbtUnhook")) return lb_CbtUnhook;
        if (!strcmp(name, "CbtNext")) return lb_CbtNext;
    }
#endif
    const ApiName *t = nullptr; size_t n = 0;
    if (!strcmp(lib, "user32")) { t = gui_user32; n = sizeof gui_user32 / sizeof *gui_user32; }
    else if (!strcmp(lib, "gdi32")) { t = gui_gdi32; n = sizeof gui_gdi32 / sizeof *gui_gdi32; }
    else { t = gui_other; n = sizeof gui_other / sizeof *gui_other; }
    for (size_t i = 0; i < n; i++)
        if (!strcmp(t[i].n, name)) {
            ensure_app();                       /* (ShowCursor in Sub Main: Qt first) */
#ifdef _WIN32
            /* gdi32 and the drawing of user32: Windows' own for handles of Windows (a bitmap of GetIconInfo) */
            static const char *const draw_u[] = { "FillRect", "FrameRect", "DrawTextA", "DrawTextExA", "DrawTextW", "DrawTextExW", "DrawEdge",
                "DrawFrameControl", "InvertRect", "TabbedTextOutA", "DrawFocusRect", "DrawStateA", 0 };
            bool fwd = !strcmp(lib, "gdi32");
            for (int k = 0; !fwd && draw_u[k]; k++) fwd = !strcmp(draw_u[k], name);
            if (fwd) return win_gdi_fwd(!strcmp(lib, "gdi32") ? "gdi32" : "user32", t[i].n, t[i].f);
#endif
            return t[i].f;
        }
    return nullptr;
}
