/* winapi_dlg.inc - the dialog boxes of user32 for the Declares on Linux (GitHub issue #14; part of winapi_gui.inc,
 * after winapi_ctl.inc): DialogBoxParam, DialogBoxIndirectParam, CreateDialogParam, CreateDialogIndirectParam (A and
 * W) of a DIALOG or DIALOGEX template - a dialog of the program's resource file (ResFile32, resource.c), as its .exe
 * has it on Windows, or a template in the program's memory - with the program's dialog procedure (AddressOf),
 * EndDialog, the keys of the dialog manager (Enter: the default push button, Esc: IDCANCEL, Tab: the next control),
 * DefDlgProc (WM_CLOSE: WM_COMMAND IDCANCEL), IsDialogMessage, Get/SetDlgItemText, Get/SetDlgItemInt,
 * CheckDlgButton, IsDlgButtonChecked, MapDialogRect, GetDialogBaseUnits. A dialog is an ApiWnd of the class
 * "#32770" (winapi_wnd.inc); its controls are the windows of winapi_ctl.inc (Button, Edit, Static, ListBox,
 * ComboBox ...), sized in dialog units of the template's font as Windows 7 sizes them (MS Shell Dlg 8: 6 x 13).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#ifdef _WIN32
/* (Windows: user32's own dialog boxes; the program's .res is the .exe's resources) */
static vb_i64 dlg_send(ApiWnd *, vb_i32, vb_i32, vb_i32) { return 0; }
static bool dlg_key(ApiWnd *, QKeyEvent *, bool) { return false; }
#else
#define WM_INITDIALOG 0x0110
#define DLG_WM_COMMAND 0x0111

static int dlg_muldiv(int a, int b, int c)      /* MulDiv: rounded, as Windows */
{
    long long v = (long long)a * b;
    return (int)((v >= 0 ? v + c / 2 : v - c / 2) / c);
}

struct DlgItem { vb_u32 style = 0, exstyle = 0; int x = 0, y = 0, cx = 0, cy = 0; vb_i32 id = 0; QString cls, title; };
struct DlgTpl {
    bool ex = false;
    vb_u32 style = 0, exstyle = 0;
    int x = 0, y = 0, cx = 0, cy = 0, pt = 0, weight = 400;
    bool italic = false;
    QString cls, title, face;
    std::vector<DlgItem> items;
};

/* a sz_Or_Ord of a template: 0 nothing, FFFF + an ordinal, else a string ending in 0 */
static bool dlg_sz(const unsigned char *d, int n, int &p, QString &s, vb_i32 *ord)
{
    s.clear(); if (ord) *ord = -1;
    if (p + 2 > n) return false;
    int w = d[p] | d[p + 1] << 8;
    if (w == 0) { p += 2; return true; }
    if (w == 0xFFFF) {
        if (p + 4 > n) return false;
        if (ord) *ord = d[p + 2] | d[p + 3] << 8;
        p += 4;
        return true;
    }
    while (p + 2 <= n) {
        int c = d[p] | d[p + 1] << 8;
        p += 2;
        if (!c) return true;
        s += QChar((char16_t)c);
    }
    return false;
}
static int u16(const unsigned char *d, int p) { return d[p] | d[p + 1] << 8; }
static int s16(const unsigned char *d, int p) { return (short)(d[p] | d[p + 1] << 8); }
static vb_u32 u32(const unsigned char *d, int p) { return (vb_u32)d[p] | (vb_u32)d[p + 1] << 8 | (vb_u32)d[p + 2] << 16 | (vb_u32)d[p + 3] << 24; }

static bool dlg_parse(const unsigned char *d, int n, DlgTpl &t)
{
    if (!d || n < 18) return false;
    int p, cdit;
    t.ex = n >= 26 && u16(d, 0) == 1 && u16(d, 2) == 0xFFFF;
    if (t.ex) {                                 /* DLGTEMPLATEEX */
        t.exstyle = u32(d, 8); t.style = u32(d, 12); cdit = u16(d, 16);
        t.x = s16(d, 18); t.y = s16(d, 20); t.cx = s16(d, 22); t.cy = s16(d, 24); p = 26;
    } else {                                    /* DLGTEMPLATE */
        t.style = u32(d, 0); t.exstyle = u32(d, 4); cdit = u16(d, 8);
        t.x = s16(d, 10); t.y = s16(d, 12); t.cx = s16(d, 14); t.cy = s16(d, 16); p = 18;
    }
    QString menu; vb_i32 ord;
    if (!dlg_sz(d, n, p, menu, &ord) || !dlg_sz(d, n, p, t.cls, &ord) || !dlg_sz(d, n, p, t.title, nullptr)) return false;
    if (t.style & 0x40) {                       /* DS_SETFONT (DS_SHELLFONT) */
        if (p + 2 > n) return false;
        t.pt = u16(d, p); p += 2;
        if (t.ex) {
            if (p + 4 > n) return false;
            t.weight = u16(d, p); t.italic = d[p + 2] != 0; p += 4;
        }
        if (!dlg_sz(d, n, p, t.face, nullptr)) return false;
    }
    for (int i = 0; i < cdit; i++) {
        p = (p + 3) & ~3;
        DlgItem it;
        if (t.ex) {
            if (p + 24 > n) return false;
            it.exstyle = u32(d, p + 4); it.style = u32(d, p + 8);
            it.x = s16(d, p + 12); it.y = s16(d, p + 14); it.cx = s16(d, p + 16); it.cy = s16(d, p + 18);
            it.id = (vb_i32)u32(d, p + 20); p += 24;
        } else {
            if (p + 18 > n) return false;
            it.style = u32(d, p); it.exstyle = u32(d, p + 4);
            it.x = s16(d, p + 8); it.y = s16(d, p + 10); it.cx = s16(d, p + 12); it.cy = s16(d, p + 14);
            it.id = (short)u16(d, p + 16); p += 18;
        }
        vb_i32 cord, tord;
        if (!dlg_sz(d, n, p, it.cls, &cord) || !dlg_sz(d, n, p, it.title, &tord)) return false;
        static const char *const ords[] = { "button", "edit", "static", "listbox", "scrollbar", "combobox" };
        if (cord >= 0x80 && cord <= 0x85) it.cls = ords[cord - 0x80];
        if (p + 2 > n) return false;
        p += 2 + u16(d, p);                     /* the creation data */
        t.items.push_back(it);
    }
    return true;
}

/* the dialog base units of the template's font (GetTextExtentPoint of the 52 letters, as the dialog manager): MS Shell
   Dlg / MS Sans Serif 8 of Windows 7 6 x 13; no font: the system font 8 x 16 */
static void dlg_units(const DlgTpl &t, int *bx, int *by, QFont *f)
{
    if (!(t.style & 0x40)) { *bx = 8; *by = 16; return; }
    QString fc = t.face.toLower();
    QFont q(fc.startsWith("ms shell dlg") || fc == "ms sans serif" ? QString("Microsoft Sans Serif") : t.face);
    q.setPointSize(t.pt > 0 ? t.pt : 8);
    if (t.weight >= 600) q.setBold(true);
    q.setItalic(t.italic);
    *f = q;
    if (t.pt == 8 && (fc.startsWith("ms shell dlg") || fc == "ms sans serif" || fc == "microsoft sans serif" || fc == "tahoma")) {
        *bx = 6; *by = 13; return;
    }
    QFontMetrics m(q);
    *bx = (m.horizontalAdvance("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz") / 26 + 1) / 2;
    *by = m.height();
    if (*bx < 1) *bx = 6;
    if (*by < 1) *by = 13;
}

static vb_i32 dlg_item(vb_i32 hdlg, vb_i32 id)
{
    vb_i32 h = sys_dlgitem(hdlg, id);
    if (h) return h;
    for (auto &e : hwnds) {                     /* (a window of a class of the program in the dialog) */
        auto *w = dynamic_cast<ApiWnd *>(e.second.data());
        if (w && !w->destroyed && w->parent_h == hdlg && w->id == id && (w->style & 0x40000000)) return w->h;
    }
    return 0;
}
static bool dlg_is_push(SysWnd *s) { return s && s->cls == "button" && ((s->style & 0xF) == 0 || (s->style & 0xF) == 1); }

/* the default handling of the messages of a dialog (DefDlgProc) */
static vb_i64 dlg_default(ApiWnd *w, vb_i32 msg, vb_i32 wp, vb_i32 lp)
{
    (void)lp;
    switch (msg) {
    case WM_CLOSE: {                            /* as the Cancel button: WM_COMMAND IDCANCEL, BN_CLICKED */
        vb_i32 c = dlg_item(w->h, 2);
        w->send(DLG_WM_COMMAND, 2, c);
        return 0;
    }
    case WM_PAINT:
        w->needpaint = false; w->erase = false; w->erasefail = false; w->update();
        return 0;
    case WM_ERASEBKGND:
        w->g.img.fill(w->palette().color(QPalette::Window)); w->update();
        return 1;
    case 0x400: {                               /* DM_GETDEFID: DC_HASDEFID */
        vb_i32 id = w->dlg_defid;
        if (!id) for (auto &e : syswnds) if (e.second->parent_h == w->h && e.second->cls == "button" && (e.second->style & 0xF) == 1) { id = e.second->id; break; }
        return id ? (vb_i64)(vb_u32)(((vb_u32)0x534B << 16) | (vb_u32)(id & 0xFFFF)) : 0;
    }
    case 0x401: w->dlg_defid = wp; return 1;    /* DM_SETDEFID */
    case WM_SETFOCUS:                           /* the control that had the focus */
        if (SysWnd *s = syswnd(w->dlg_focus)) (s->in ? s->in : (QWidget *)s)->setFocus();
        return 0;
    case WM_SYSCOMMAND: if ((wp & 0xFFF0) == 0xF060) w->send(WM_CLOSE, 0, 0); return 0;   /* SC_CLOSE */
    case WM_NCCREATE: return 1;
    }
    return 0;
}
/* a message of a dialog: its procedure first, then DefDlgProc when it gives FALSE */
static vb_i64 dlg_send(ApiWnd *w, vb_i32 msg, vb_i32 wp, vb_i32 lp)
{
    if (w->dlgproc && vb_callback_ok(w->dlgproc)) {
        vb_i32 args[4] = { w->h, msg, wp, lp };
        QPointer<ApiWnd> keep(w);
        vb_i64 r = vb_callback(w->dlgproc, 4, args);
        if (!keep || msg == WM_INITDIALOG || (vb_i32)r) return r;
        if (w->destroyed && msg != WM_DESTROY) return r;
    }
    return dlg_default(w, msg, wp, lp);
}
/* Enter and Esc of the dialog manager: WM_COMMAND of the focused push button or the default one (IDOK), IDCANCEL */
static bool dlg_key(ApiWnd *w, QKeyEvent *e, bool down)
{
    if (!w->dlg || !down) return false;
    int k = e->key();
    if (k != Qt::Key_Return && k != Qt::Key_Enter && k != Qt::Key_Escape) return false;
    vb_i32 id;
    if (k == Qt::Key_Escape) id = 2;
    else {
        id = 0;
        QWidget *f = QApplication::focusWidget();
        for (auto &x : syswnds)
            if (x.second->parent_h == w->h && dlg_is_push(x.second) && f && (f == x.second || f == x.second->in)) id = x.second->id;
        if (!id) { vb_i64 d = dlg_default(w, 0x400, 0, 0); id = (d >> 16) == 0x534B ? (vb_i32)(d & 0xFFFF) : 1; }
    }
    w->send(DLG_WM_COMMAND, id & 0xFFFF, dlg_item(w->h, id));
    return true;
}

/* the control of a dialog that has the focus, as Windows tells it: EN_KILLFOCUS of the Edit that had it, EN_SETFOCUS
   of the Edit that gets it (at once, as SetFocus of Windows: Qt gives the focus of a window only when it is active) */
static void dlg_focus_to(ApiWnd *w, vb_i32 h)
{
    if (w->dlg_cur == h) return;
    vb_i32 old = w->dlg_cur;
    w->dlg_cur = h;
    if (SysWnd *o = syswnd(old)) if (o->cls == "edit") sys_command(o, 0x200);
    if (SysWnd *n = syswnd(h)) if (n->cls == "edit" && apiwnd(w->h)) sys_command(n, 0x100);
}
class DlgFocus : public QObject {
public:
    vb_i32 h;                                   /* (by its handle: nothing once the window is going) */
    DlgFocus(QObject *in, vb_i32 hh) : QObject(in), h(hh) {}
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (e->type() != QEvent::FocusIn && e->type() != QEvent::FocusOut) return false;
        SysWnd *s = syswnd(h);
        if (!s || (s->in ? s->in : (QWidget *)s) != o) return false;
        ApiWnd *w = apiwnd(s->parent_h);
        if (!w || !w->dlg || w->destroyed) return false;
        auto r = static_cast<QFocusEvent *>(e)->reason();
        if (e->type() == QEvent::FocusIn) dlg_focus_to(w, h);
        else if (r != Qt::ActiveWindowFocusReason && r != Qt::PopupFocusReason && w->dlg_cur == h) dlg_focus_to(w, 0);
        return false;
    }
};

/* the first focus of a dialog (WM_INITDIALOG gave TRUE): its control, an Edit with all its text selected, as Windows */
static void dlg_first_focus(ApiWnd *w, vb_i32 h)
{
    SysWnd *s = syswnd(h);
    if (!s) return;
    (s->in ? s->in : (QWidget *)s)->setFocus();
    if (auto *le = qobject_cast<QLineEdit *>(s->in)) le->selectAll();
    dlg_focus_to(w, h);
}

/* the dialog of a template: its window, its controls, WM_INITDIALOG; the window (not shown yet), 0 if it could not be made */
static vb_i32 dlg_create(const unsigned char *tpl, int n, vb_i32 owner, vb_i64 proc, vb_i32 param, bool wide, bool modal)
{
    DlgTpl t;
    if (!dlg_parse(tpl, n, t)) { vb_setlasterr(1813); return 0; }
    ensure_app();
    QWidget *pw = owner ? widget_of_hwnd(owner) : nullptr;
    bool child = (t.style & 0x40000000) && pw;  /* WS_CHILD: a dialog inside its parent (a property page) */
    ApiWnd *w = new ApiWnd(child ? client_of(pw) : nullptr);
    if (!child && pw) w->setParent(pw->window(), Qt::Window);
    w->cls = "#32770"; w->dlg = true; w->dlgproc = proc; w->modal = modal;
    w->style = t.style; w->exstyle = t.exstyle; w->cstyle = 8; w->parent_h = pw ? owner : 0;
    w->h = hwnd_of(w);
    w->setProperty("vbapigfx", (qulonglong)(quintptr)&w->g);
    QFont font; int bx, by;
    dlg_units(t, &bx, &by, &font);
    w->dlg_bx = bx; w->dlg_by = by;
    int cw = dlg_muldiv(t.cx, bx, 4), ch = dlg_muldiv(t.cy, by, 8), px = dlg_muldiv(t.x, bx, 4), py = dlg_muldiv(t.y, by, 8);
    if (!child) {
        w->setWindowTitle(t.title);
        Qt::WindowFlags fl = Qt::Dialog | Qt::CustomizeWindowHint;
        if (t.style & 0x00C00000) fl |= Qt::WindowTitleHint;    /* WS_CAPTION */
        else fl |= Qt::FramelessWindowHint;
        if (t.style & 0x00080000) fl |= Qt::WindowCloseButtonHint;   /* WS_SYSMENU */
        if (t.style & 0x00020000) fl |= Qt::WindowMinimizeButtonHint;
        if (t.style & 0x00010000) fl |= Qt::WindowMaximizeButtonHint;
        if (t.exstyle & 0x8) fl |= Qt::WindowStaysOnTopHint;
        w->setWindowFlags(fl);
    }
    if (t.style & 0x00040000) w->resize(cw, ch); else w->setFixedSize(cw, ch);   /* WS_THICKFRAME: sizable */
    gfx_resize(&w->g, cw, ch);
    w->g.img.fill(w->palette().color(QPalette::Window));   /* COLOR_BTNFACE: the window colour of the controls' style */
    if (!child) w->setFont(font);
    if (child) w->move(px, py);
    else {
        QWidget *ow = pw ? pw->window() : nullptr;
        QRect sc = (ow && ow->screen() ? ow->screen() : QGuiApplication::primaryScreen())->availableGeometry();
        if (t.style & 0x1800) {                 /* DS_CENTER, DS_CENTERMOUSE */
            QRect r = ow ? ow->frameGeometry() : sc;
            w->move(r.x() + (r.width() - cw) / 2, r.y() + (r.height() - ch) / 2);
        } else if (ow) w->move(ow->mapToGlobal(QPoint(0, 0)) + QPoint(px, py));
        else w->move(sc.x() + px, sc.y() + py);
    }
    w->created = true;
    w->lastw = cw; w->lasth = ch; w->lastx = w->x(); w->lasty = w->y();
    QPointer<ApiWnd> keep(w);
    vb_i32 focus = 0;
    for (const DlgItem &it : t.items) {
        int x = dlg_muldiv(it.x, bx, 4), y = dlg_muldiv(it.y, by, 8), cx = dlg_muldiv(it.cx, bx, 4), cy = dlg_muldiv(it.cy, by, 8);
        vb_i32 h = sys_create(it.cls, wide, (vb_i32)it.exstyle, it.title, (vb_i32)(it.style | 0x40000000), x, y, cx, cy, w->h, it.id);
        if (!keep) return 0;
        SysWnd *s = syswnd(h);
        if (!s) continue;                       /* (a class this runtime has no window of: left out) */
        if (t.style & 0x40) { s->setFont(font); if (s->in) s->in->setFont(font); }
        { QWidget *fw = s->in ? s->in : (QWidget *)s; fw->installEventFilter(new DlgFocus(fw, s->h)); }
        if (s->cls == "button" && (s->style & 0xF) == 1 && !w->dlg_defid) w->dlg_defid = s->id;
        if (!focus && (it.style & 0x10000) && (it.style & 0x10000000) && !(it.style & 0x08000000)) focus = h;   /* WS_TABSTOP, visible, enabled */
    }
    w->dlg_focus = focus;
    vb_i64 r = w->send(WM_INITDIALOG, focus, param);
    if (!keep || w->destroyed) return 0;
    w->dlg_setfocus = (vb_i32)r != 0;
    if (!modal && (t.style & 0x10000000) && !w->dlg_end) {   /* WS_VISIBLE: a modeless dialog shows at once */
        w->show();
        if (w->dlg_setfocus) dlg_first_focus(w, focus);
    }
    return w->h;
}

static void dlg_dispatch(const WinMsg &m)
{
    if (m.msg == WM_TIMER && m.lp && vb_callback_ok(m.lp)) {
        vb_i32 args[4] = { m.hwnd, WM_TIMER, m.wp, tick_ms() };
        vb_callback(m.lp, 4, args);
        return;
    }
    ApiWnd *w = apiwnd(m.hwnd);
    if (!w) {
        vb_dllarg l = { VBD_INT, m.lp, 0, 0, 0 };
        vb_i64 r;
        if (m.hwnd && !sub_send(m.hwnd, (vb_u32)m.msg, m.wp, &l, &r)) send_message(m.hwnd, (vb_u32)m.msg, m.wp, &l);
        return;
    }
    if (m.msg == WM_PAINT && !w->needpaint) return;
    w->send(m.msg, m.wp, m.lp);
}

/* the modal loop of DialogBox: the messages of the thread until EndDialog; the owner is disabled meanwhile */
static vb_i64 dlg_modal(vb_i32 h, vb_i32 owner)
{
    ApiWnd *w = apiwnd(h);
    if (!w) return -1;
    QPointer<ApiWnd> keep(w);
    QWidget *ow = owner ? widget_of_hwnd(owner) : nullptr;
    QPointer<QWidget> okeep(ow ? ow->window() : nullptr);
    if (!w->dlg_end) {
        if (okeep && okeep != w) okeep->setEnabled(false);
        w->show(); w->raise(); w->activateWindow();
        if (w->dlg_setfocus) dlg_first_focus(w, w->dlg_focus);
        msgloop_depth++;
        while (keep && !w->destroyed && !w->dlg_end && !vb_errpend && !quit_posted) {
            WinMsg m;
            if (msg_next(&m, 0, 0, 0, true)) dlg_dispatch(m);
            else QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents | QEventLoop::AllEvents, 50);
        }
        msgloop_depth--;
        if (okeep && okeep != w) okeep->setEnabled(true);
    }
    vb_i64 r = keep && w->dlg_end ? w->dlg_result : keep ? 0 : -1;
    if (keep && !w->destroyed) {
        dlg_focus_to(w, 0);                     /* (EN_KILLFOCUS: the dialog goes) */
        if (keep) if (QWidget *f = QApplication::focusWidget()) if (w->isAncestorOf(f)) f->clearFocus();
        if (keep) w->hide();
        if (keep) wnd_destroy(w);
    }
    if (okeep) okeep->activateWindow();
    return r;
}

/* the template of DialogBoxParam / CreateDialogParam: a dialog of the program's resources (RT_DIALOG 5) */
static const unsigned char *dlg_template(vb_dllarg *hinst, vb_dllarg *name, bool wide, int *n)
{
    (void)hinst;
    vb_i32 id = 0, err = 1814;
    QString nm;
    if (name->kind == VBD_INT && (vb_u64)name->i < 0x10000) id = (vb_i32)name->i;
    else nm = wide ? wstr_arg(name) : astr(name);
    QByteArray u = nm.toUpper().toUtf8();
    vb_i32 i = vb_res_lookup(5, nullptr, id, nm.isEmpty() ? nullptr : u.constData(), &err);
    const vb_res *r = vb_res_at(i);
    if (!r) { vb_setlasterr(err); return nullptr; }
    *n = r->size;
    return r->data;
}
static vb_i64 dlg_boxparam(vb_i32 argc, vb_dllarg *a, bool wide)   /* (hInstance, lpTemplateName, hWndParent, lpDialogFunc, dwInitParam) */
{
    if (argc < 4) return -1;
    int n = 0;
    const unsigned char *t = dlg_template(&a[0], &a[1], wide, &n);
    if (!t) return -1;
    vb_i32 owner = (vb_i32)A(&a[2]);
    vb_i32 h = dlg_create(t, n, owner, A(&a[3]), argc > 4 ? (vb_i32)A(&a[4]) : 0, wide, true);
    return h ? dlg_modal(h, owner) : -1;
}
static vb_i64 u_DialogBoxParamA(vb_i32 argc, vb_dllarg *a) { return dlg_boxparam(argc, a, false); }
static vb_i64 u_DialogBoxParamW(vb_i32 argc, vb_dllarg *a) { return dlg_boxparam(argc, a, true); }
static const unsigned char *dlg_mem(vb_dllarg *a, int *n)   /* a template in the program's memory */
{
    *n = 65536;
    if (a->kind == VBD_PTR) return (const unsigned char *)a->p;
    vb_i64 p = A(a);
    return p ? (const unsigned char *)vb_ptr_resolve(p, 18) : nullptr;
}
static vb_i64 dlg_boxindirect(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 4) return -1;
    int n;
    const unsigned char *t = dlg_mem(&a[1], &n);
    if (!t) { vb_setlasterr(87); return -1; }
    vb_i32 owner = (vb_i32)A(&a[2]);
    vb_i32 h = dlg_create(t, n, owner, A(&a[3]), argc > 4 ? (vb_i32)A(&a[4]) : 0, wide, true);
    return h ? dlg_modal(h, owner) : -1;
}
static vb_i64 u_DialogBoxIndirectParamA(vb_i32 argc, vb_dllarg *a) { return dlg_boxindirect(argc, a, false); }
static vb_i64 u_DialogBoxIndirectParamW(vb_i32 argc, vb_dllarg *a) { return dlg_boxindirect(argc, a, true); }
static vb_i64 dlg_createparam(vb_i32 argc, vb_dllarg *a, bool wide, bool indirect)
{
    if (argc < 4) return 0;
    int n = 0;
    const unsigned char *t = indirect ? dlg_mem(&a[1], &n) : dlg_template(&a[0], &a[1], wide, &n);
    if (!t) return 0;
    return dlg_create(t, n, (vb_i32)A(&a[2]), A(&a[3]), argc > 4 ? (vb_i32)A(&a[4]) : 0, wide, false);
}
static vb_i64 u_CreateDialogParamA(vb_i32 argc, vb_dllarg *a) { return dlg_createparam(argc, a, false, false); }
static vb_i64 u_CreateDialogParamW(vb_i32 argc, vb_dllarg *a) { return dlg_createparam(argc, a, true, false); }
static vb_i64 u_CreateDialogIndirectParamA(vb_i32 argc, vb_dllarg *a) { return dlg_createparam(argc, a, false, true); }
static vb_i64 u_CreateDialogIndirectParamW(vb_i32 argc, vb_dllarg *a) { return dlg_createparam(argc, a, true, true); }
static vb_i64 u_EndDialog(vb_i32 argc, vb_dllarg *a)
{
    ApiWnd *w = argc ? apiwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w || !w->dlg) { vb_setlasterr(1400); return 0; }
    w->dlg_result = argc > 1 ? (vb_i32)A(&a[1]) : 0;
    w->dlg_end = true;
    if (!w->modal) w->hide();
    return 1;
}
static vb_i64 dlg_settext(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 3) return 0;
    vb_i32 h = dlg_item((vb_i32)A(&a[0]), (vb_i32)A(&a[1]));
    if (!h) { vb_setlasterr(1421); return 0; }  /* ERROR_CONTROL_ID_NOT_FOUND */
    QString v = wide ? wstr_arg(&a[2]) : astr(&a[2]);
    if (sys_settext_h(h, v)) return 1;
    if (QWidget *x = widget_of_hwnd(h)) x->setWindowTitle(v);
    return 1;
}
static vb_i64 u_SetDlgItemTextA(vb_i32 argc, vb_dllarg *a) { return dlg_settext(argc, a, false); }
static vb_i64 u_SetDlgItemTextW(vb_i32 argc, vb_dllarg *a) { return dlg_settext(argc, a, true); }
static QString dlg_text(vb_i32 h)
{
    QString t;
    if (!sys_gettext(h, &t)) t = window_text(widget_of_hwnd(h));
    return t;
}
static vb_i64 u_GetDlgItemTextA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 h = dlg_item((vb_i32)A(&a[0]), (vb_i32)A(&a[1]));
    if (!h) { vb_setlasterr(1421); put_astr(&a[2], A(&a[3]), QString()); return 0; }
    return put_astr(&a[2], A(&a[3]), dlg_text(h));
}
static vb_i64 u_GetDlgItemTextW(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 h = dlg_item((vb_i32)A(&a[0]), (vb_i32)A(&a[1]));
    int cap = (int)A(&a[3]);
    QString t = h ? dlg_text(h) : QString();
    if (!h) vb_setlasterr(1421);
    vb_wchar *b = cap > 0 ? (vb_wchar *)vb_dllarg_ptr(&a[2], cap * 2) : nullptr;
    if (!b) return 0;
    int k = std::min((int)t.size(), cap - 1);
    for (int i = 0; i < k; i++) b[i] = (vb_wchar)t[i].unicode();
    b[k] = 0;
    return k;
}
static vb_i64 u_GetDlgItemInt(vb_i32 argc, vb_dllarg *a)   /* (hDlg, nIDDlgItem, lpTranslated, bSigned) */
{
    if (argc < 4) return 0;
    vb_i32 h = dlg_item((vb_i32)A(&a[0]), (vb_i32)A(&a[1]));
    bool sg = A(&a[3]) != 0, ok = false;
    long long v = 0;
    if (h) {
        QString t = dlg_text(h);
        int i = 0, nd = 0;
        bool neg = false;
        while (i < t.size() && t[i] == ' ') i++;
        if (sg && i < t.size() && t[i] == '-') { neg = true; i++; }
        while (i < t.size() && t[i].isDigit() && v < 0x100000000LL) { v = v * 10 + t[i].digitValue(); i++; nd++; }
        while (i < t.size() && t[i] == ' ') i++;
        ok = nd > 0 && i == t.size() && (sg ? v <= (neg ? 0x80000000LL : 0x7FFFFFFFLL) : v <= 0xFFFFFFFFLL);
        if (neg) v = -v;
        if (!ok) v = 0;
    } else vb_setlasterr(1421);
    if (a[2].kind == VBD_PTR || (a[2].kind == VBD_INT && a[2].i)) {
        vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[2], 4);
        if (p) *p = ok ? 1 : 0;
    }
    return (vb_i64)(vb_i32)(vb_u32)v;
}
static vb_i64 u_SetDlgItemInt(vb_i32 argc, vb_dllarg *a)   /* (hDlg, nIDDlgItem, uValue, bSigned) */
{
    if (argc < 4) return 0;
    vb_i32 h = dlg_item((vb_i32)A(&a[0]), (vb_i32)A(&a[1]));
    if (!h) { vb_setlasterr(1421); return 0; }
    vb_i32 v = (vb_i32)A(&a[2]);
    QString t = A(&a[3]) ? QString::number(v) : QString::number((vb_u32)v);
    if (!sys_settext_h(h, t)) if (QWidget *x = widget_of_hwnd(h)) x->setWindowTitle(t);
    return 1;
}
static vb_i64 dlg_button_msg(vb_i32 argc, vb_dllarg *a, vb_u32 msg, vb_i64 wp)
{
    vb_i32 h = argc > 1 ? dlg_item((vb_i32)A(&a[0]), (vb_i32)A(&a[1])) : 0;
    if (!h) { vb_setlasterr(1421); return 0; }
    vb_dllarg z = { VBD_INT, 0, 0, nullptr, nullptr };
    vb_i64 r = 0;
    sys_send(h, msg, wp, &z, &r);
    return r;
}
static vb_i64 u_CheckDlgButton(vb_i32 argc, vb_dllarg *a) { dlg_button_msg(argc, a, 0xF1, argc > 2 ? A(&a[2]) : 0); return argc > 1 && dlg_item((vb_i32)A(&a[0]), (vb_i32)A(&a[1])) ? 1 : 0; }   /* BM_SETCHECK */
static vb_i64 u_IsDlgButtonChecked(vb_i32 argc, vb_dllarg *a) { return dlg_button_msg(argc, a, 0xF0, 0); }   /* BM_GETCHECK */
static vb_i64 u_CheckRadioButton(vb_i32 argc, vb_dllarg *a)   /* (hDlg, nIDFirst, nIDLast, nIDCheck) */
{
    if (argc < 4) return 0;
    vb_i32 d = (vb_i32)A(&a[0]), lo = (vb_i32)A(&a[1]), hi = (vb_i32)A(&a[2]), on = (vb_i32)A(&a[3]);
    for (vb_i32 id = lo; id <= hi; id++) {
        vb_dllarg b[3] = { { VBD_INT, d, 0, nullptr, nullptr }, { VBD_INT, id, 0, nullptr, nullptr }, { VBD_INT, id == on, 0, nullptr, nullptr } };
        dlg_button_msg(3, b, 0xF1, id == on);
    }
    return 1;
}
static vb_i64 u_MapDialogRect(vb_i32 argc, vb_dllarg *a)
{
    ApiWnd *w = argc ? apiwnd((vb_i32)A(&a[0])) : nullptr;
    vb_i32 *r = argc > 1 ? (vb_i32 *)vb_dllarg_ptr(&a[1], 16) : nullptr;
    if (!w || !w->dlg || !r) { vb_setlasterr(1400); return 0; }
    r[0] = dlg_muldiv(r[0], w->dlg_bx, 4); r[2] = dlg_muldiv(r[2], w->dlg_bx, 4);
    r[1] = dlg_muldiv(r[1], w->dlg_by, 8); r[3] = dlg_muldiv(r[3], w->dlg_by, 8);
    return 1;
}
static vb_i64 u_GetDialogBaseUnits(vb_i32, vb_dllarg *) { return (16 << 16) | 8; }   /* (the system font) */
static vb_i64 u_DefDlgProcA(vb_i32 argc, vb_dllarg *a)
{
    ApiWnd *w = argc > 3 ? apiwnd((vb_i32)A(&a[0])) : nullptr;
    if (!w || !w->dlg) return 0;
    return dlg_default(w, (vb_i32)A(&a[1]), (vb_i32)A(&a[2]), (vb_i32)A(&a[3]));
}
/* IsDialogMessage(hDlg, lpMsg) of a modeless dialog's loop: a message of the dialog or of a control in it is the
   dialog manager's (Enter, Esc to the dialog; the others to their windows) - TRUE; another window's - FALSE */
static vb_i64 u_IsDialogMessageA(vb_i32 argc, vb_dllarg *a)
{
    ApiWnd *w = argc > 1 ? apiwnd((vb_i32)A(&a[0])) : nullptr;
    unsigned char *d = argc > 1 ? (unsigned char *)vb_dllarg_ptr(&a[1], 28) : nullptr;
    if (!w || !w->dlg || !d) return 0;
    WinMsg m = {};
    memcpy(&m.hwnd, d, 4); memcpy(&m.msg, d + 4, 4); memcpy(&m.wp, d + 8, 4); memcpy(&m.lp, d + 12, 4);
    QWidget *t = widget_of_hwnd(m.hwnd);
    if (!t || (t != w && !w->isAncestorOf(t))) return 0;
    if (m.msg == WM_KEYDOWN && (m.wp == 0x0D || m.wp == 0x1B)) {
        vb_i32 id = m.wp == 0x1B ? 2 : 0;
        if (!id) { vb_i64 dd = dlg_default(w, 0x400, 0, 0); id = (dd >> 16) == 0x534B ? (vb_i32)(dd & 0xFFFF) : 1; }
        w->send(DLG_WM_COMMAND, id, dlg_item(w->h, id));
        return 1;
    }
    dlg_dispatch(m);
    return 1;
}

static const ApiName gui_dlg[] = {
    { "DialogBoxParamA", u_DialogBoxParamA }, { "DialogBoxParam", u_DialogBoxParamA }, { "DialogBoxParamW", u_DialogBoxParamW },
    { "DialogBoxIndirectParamA", u_DialogBoxIndirectParamA }, { "DialogBoxIndirectParam", u_DialogBoxIndirectParamA },
    { "DialogBoxIndirectParamW", u_DialogBoxIndirectParamW },
    { "CreateDialogParamA", u_CreateDialogParamA }, { "CreateDialogParam", u_CreateDialogParamA }, { "CreateDialogParamW", u_CreateDialogParamW },
    { "CreateDialogIndirectParamA", u_CreateDialogIndirectParamA }, { "CreateDialogIndirectParam", u_CreateDialogIndirectParamA },
    { "CreateDialogIndirectParamW", u_CreateDialogIndirectParamW },
    { "EndDialog", u_EndDialog }, { "DefDlgProcA", u_DefDlgProcA }, { "DefDlgProc", u_DefDlgProcA }, { "DefDlgProcW", u_DefDlgProcA },
    { "IsDialogMessageA", u_IsDialogMessageA }, { "IsDialogMessage", u_IsDialogMessageA }, { "IsDialogMessageW", u_IsDialogMessageA },
    { "SetDlgItemTextA", u_SetDlgItemTextA }, { "SetDlgItemText", u_SetDlgItemTextA }, { "SetDlgItemTextW", u_SetDlgItemTextW },
    { "GetDlgItemTextA", u_GetDlgItemTextA }, { "GetDlgItemText", u_GetDlgItemTextA }, { "GetDlgItemTextW", u_GetDlgItemTextW },
    { "GetDlgItemInt", u_GetDlgItemInt }, { "SetDlgItemInt", u_SetDlgItemInt },
    { "CheckDlgButton", u_CheckDlgButton }, { "IsDlgButtonChecked", u_IsDlgButtonChecked }, { "CheckRadioButton", u_CheckRadioButton },
    { "MapDialogRect", u_MapDialogRect }, { "GetDialogBaseUnits", u_GetDialogBaseUnits },
};
#endif
