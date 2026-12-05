/* winapi_ctl.inc - the window classes of Windows and comctl32 for CreateWindowEx on Linux (Phase 20.17; part of
 * winapi_gui.inc, after winapi_ext.inc): Button, Edit, Static, ComboBox, ListBox, msctls_progress32,
 * msctls_trackbar32, msctls_updown32, msctls_statusbar32, SysLink, SysListView32, SysHeader32, SysTreeView32,
 * ComboBoxEx32, SysDateTimePick32, SysMonthCal32 - a widget of Qt behind each, driven by its messages (the A and W
 * forms), which tells its parent what happens with WM_COMMAND / WM_NOTIFY / WM_HSCROLL as Windows does (to the
 * procedure of a window of the program's class, or to the subclass procedure of a form / user control).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QProgressBar>
#include <QSlider>
#include <QSpinBox>
#include <QTreeWidget>
#include <QHeaderView>
#include <QDateTimeEdit>
#include <QCalendarWidget>
#include <QStatusBar>
#include <QToolButton>

class SysWnd;
static std::map<vb_i32, SysWnd *> syswnds;
class SysWnd : public QWidget {
public:
    vb_i32 h = 0, id = 0, style = 0, exstyle = 0, lvex = 0, parent_h = 0, font = 0, userdata = 0;
    QString cls;                                /* (lower case) */
    bool wide = false;                          /* CreateWindowExW: IsWindowUnicode */
    bool nwide = false;                         /* its notifications in UTF-16 (WM_NOTIFYFORMAT of the parent, CCM_SETUNICODEFORMAT) */
    QWidget *in = nullptr;                      /* the widget of Qt */
    vb_i32 iml[3] = { 0, 0, 0 };                /* image lists: normal, small, state */
    std::map<int, vb_i32> data;                 /* the item data of a list / combo box */
    bool quiet = false;                         /* (a change the program made: no notification) */
    std::vector<int> parts;                     /* a status bar */
    QStringList partText;
    int lo = 0, hi = 100, step = 10;            /* progress / trackbar / up-down */
    vb_i32 buddy = 0;
    vb_i32 ledit = 0; int lerow = -1; bool leend = false;   /* a list's label edit (LVM_EDITLABEL): its Edit, the row */
    explicit SysWnd(QWidget *parent) : QWidget(parent) {}
    ~SysWnd() override { syswnds.erase(h); }
protected:
    void resizeEvent(QResizeEvent *) override
    {
        /* a combo box (not CBS_SIMPLE): the height of MoveWindow / SetWindowPos is that of its list too; the window
           keeps the height of its edit, as Windows does (fafalone's ucPrinterComboEx sizes itself by GetWindowRect
           after MoveWindow hCombo, 0, 0, w, the height of the UserControl) */
        if (in && (style & 3) != 1 && (cls == "combobox" || cls == "comboboxex32")) {
            int hh = std::max(22, std::min(in->sizeHint().height(), 30));
            if (height() > hh + 4) { resize(width(), hh); return; }
        }
        if (in) in->setGeometry(rect());
    }
};
static SysWnd *syswnd(vb_i32 h) { auto it = syswnds.find(h); return it == syswnds.end() ? nullptr : it->second; }
/* the height a window of these keeps when the program sizes it (SetWindowPos / MoveWindow): a combo box its edit's, also
   while it is hidden (Qt gives a hidden widget its resizeEvent only when shown: GetClientRect saw the list's height -
   fafalone's ucShellBrowse placed its file list under a combo box 300 pixels high) */
static int sys_clamp_cy(QWidget *w, int cy)
{
    auto *s = dynamic_cast<SysWnd *>(w);
    if (s && s->in && (s->style & 3) != 1 && (s->cls == "combobox" || s->cls == "comboboxex32")) {
        int hh = std::max(22, std::min(s->in->sizeHint().height(), 30));
        if (cy > hh + 4) return hh;
    }
    return cy;
}

/* ---------------------------------------------------------------- notifications to the parent */
static vb_i64 sys_to_parent(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_i64 lp)
{
    if (!s || !s->parent_h) return 0;
    vb_i32 p = s->parent_h;
    if (ApiWnd *w = apiwnd(p)) return w->send((vb_i32)msg, (vb_i32)wp, (vb_i32)lp);
    if (sub_hooked(p)) return sub_dispatch(p, msg, wp, lp, 1, nullptr, nullptr);
    return 0;
}
/* the format of the notifications, as comctl32: WM_NOTIFYFORMAT (NF_QUERY 3) to the parent - NFR_UNICODE 2 (fafalone's
   ucShellTree answers so for its tree of CreateWindowExA: its TVN_ITEMEXPANDINGW ...), NFR_ANSI 1; else as the window */
static void sys_notifyformat(SysWnd *s)
{
    vb_i64 r = sys_to_parent(s, 0x55, s->h, 3);
    s->nwide = r == 2 ? true : r == 1 ? false : s->wide;
}
static void sys_command(SysWnd *s, int code)
{
    if (s->quiet) return;
    sys_to_parent(s, 0x111, (vb_i64)(vb_u32)(((vb_u32)code << 16) | ((vb_u32)s->id & 0xFFFF)), s->h);   /* WM_COMMAND */
}
/* WM_NOTIFY: NMHDR (hwndFrom, idFrom, code) and what follows it, in a buffer of the runtime the program reads */
static vb_i64 sys_notify(SysWnd *s, vb_i32 code, unsigned char *buf, int size)
{
    if (s->quiet) return 0;
    vb_i32 hdr[3] = { s->h, s->id, code };
    memcpy(buf, hdr, 12);
    return sys_to_parent(s, 0x4E, s->id, vb_varptr(buf, size));
}
/* the text of a pointer of a structure: ANSI or UTF-16 */
static QString sys_ptext(vb_i32 p, bool wide)
{
    if (!p || p == -1) return QString();
    if (wide) { vb_dllarg t = { VBD_INT, p, 0, nullptr, nullptr }; return wstr_arg(&t); }
    const char *c = (const char *)vb_ptr_resolve(p, 1);
    return c ? ansi_q(c) : QString();
}
static void sys_ptext_out(vb_i32 p, int cap, const QString &v, bool wide)
{
    if (!p || cap <= 0) return;
    if (wide) { wstr_put((vb_wchar *)vb_ptr_resolve(p, cap * 2), cap, v); return; }
    char *b = (char *)vb_ptr_resolve(p, cap);
    if (!b) return;
    vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(v), &an);
    an = std::min(an, cap - 1); memcpy(b, t, (size_t)an); b[an] = 0; vb_release(mk);
}
/* the structure an lParam points to; 0 for a number (a message whose lParam is a value) */
static unsigned char *sys_lp(vb_dllarg *a, int size)
{
    if (!a) return nullptr;
    if (a->kind == VBD_PTR) return (unsigned char *)a->p;
    if (a->kind == VBD_INT) return (unsigned char *)vb_ptr_try(a->i, size);
    return nullptr;
}
static QString sys_lptext(vb_dllarg *lpa) { return lpa ? astr(lpa) : QString(); }   /* (SendMessageW gave ANSI) */
static QIcon sys_icon(vb_i32 iml, int i)
{
    ImgList *l = iml ? iml_of(iml) : nullptr;
    if (!l || i < 0 || i >= (int)l->imgs.size()) return QIcon();
    return QIcon(QPixmap::fromImage(l->imgs[(size_t)i]));
}

/* ---------------------------------------------------------------- the simple classes */
static vb_i64 sys_button(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    auto *ab = qobject_cast<QAbstractButton *>(s->in);
    switch (msg) {
    case 0xF0: return ab && ab->isCheckable() ? (ab->isChecked() ? 1 : 0) : 0;   /* BM_GETCHECK */
    case 0xF1: if (ab && ab->isCheckable()) { s->quiet = true; ab->setChecked(wp == 1); s->quiet = false; } return 0;   /* BM_SETCHECK */
    case 0xF5: if (ab) ab->click(); return 0;  /* BM_CLICK */
    }
    (void)lpa;
    return -2;
}
static vb_i64 sys_edit(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    auto *le = qobject_cast<QLineEdit *>(s->in);
    auto *pe = qobject_cast<QPlainTextEdit *>(s->in);
    switch (msg) {
    case 0xB0: {                                /* EM_GETSEL */
        int a = le ? le->selectionStart() : pe ? pe->textCursor().selectionStart() : 0;
        int b = le ? (a >= 0 ? a + le->selectedText().size() : le->cursorPosition()) : pe ? pe->textCursor().selectionEnd() : 0;
        if (a < 0) a = b;
        return (vb_i64)(((vb_u32)b << 16) | (vb_u32)a);
    }
    case 0xB1: {                                /* EM_SETSEL */
        int a = (int)wp, b = lpa ? (int)A(lpa) : 0;
        if (le) { if (a == -1) le->deselect(); else le->setSelection(a, (b < 0 ? le->text().size() : b) - a); }
        if (pe) { QTextCursor c = pe->textCursor(); c.setPosition(std::max(0, a)); c.setPosition(b < 0 ? pe->toPlainText().size() : b, QTextCursor::KeepAnchor); pe->setTextCursor(c); }
        return 0;
    }
    case 0xC2: if (le) le->insert(sys_lptext(lpa)); if (pe) pe->insertPlainText(sys_lptext(lpa)); return 0;   /* EM_REPLACESEL */
    case 0xCF: if (le) le->setReadOnly(wp != 0); if (pe) pe->setReadOnly(wp != 0); return 1;   /* EM_SETREADONLY */
    case 0xC5: if (le) le->setMaxLength(wp > 0 ? (int)wp : 32767); return 0;   /* EM_LIMITTEXT */
    case 0xBA: return pe ? pe->document()->blockCount() : 1;   /* EM_GETLINECOUNT */
    case 0x1501: if (le && lpa) le->setPlaceholderText(lpa->kind == VBD_INT || lpa->kind == VBD_PTR ? wstr_arg(lpa) : astr(lpa)); return 1;   /* EM_SETCUEBANNER (W) */
    }
    return -2;
}
static vb_i64 sys_combo(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    auto *cb = qobject_cast<QComboBox *>(s->in);
    if (!cb) return -2;
    switch (msg) {
    case 0x143: case 0x14A: {                   /* CB_ADDSTRING, CB_INSERTSTRING: no selection of its own (Qt selects the first) */
        int cur = cb->count() ? cb->currentIndex() : -1, i = msg == 0x143 || wp < 0 || wp > cb->count() ? cb->count() : (int)wp;
        s->quiet = true;
        cb->insertItem(i, sys_lptext(lpa));
        cb->setCurrentIndex(cur >= i ? cur + 1 : cur);
        s->quiet = false;
        return i;
    }
    case 0x144: if (wp < 0 || wp >= cb->count()) return -1; s->quiet = true; cb->removeItem((int)wp); s->quiet = false; return cb->count();   /* CB_DELETESTRING */
    case 0x14B: s->quiet = true; cb->clear(); s->quiet = false; return 0;   /* CB_RESETCONTENT */
    case 0x146: return cb->count();            /* CB_GETCOUNT */
    case 0x147: return cb->currentIndex();     /* CB_GETCURSEL */
    case 0x14E: s->quiet = true; cb->setCurrentIndex(wp < cb->count() ? (int)wp : -1); s->quiet = false; return wp < cb->count() ? wp : -1;   /* CB_SETCURSEL */
    case 0x148: { if (wp < 0 || wp >= cb->count()) return -1; QString t = cb->itemText((int)wp); if (lpa) put_astr(lpa, 0x7FFFFFFF, t); return t.size(); }   /* CB_GETLBTEXT */
    case 0x149: return wp >= 0 && wp < cb->count() ? cb->itemText((int)wp).size() : -1;   /* CB_GETLBTEXTLEN */
    case 0x14C: case 0x158: {                  /* CB_FINDSTRING, CB_FINDSTRINGEXACT */
        QString t = sys_lptext(lpa);
        for (int i = (int)wp + 1; i < cb->count(); i++)
            if (msg == 0x158 ? cb->itemText(i).compare(t, Qt::CaseInsensitive) == 0 : cb->itemText(i).startsWith(t, Qt::CaseInsensitive)) return i;
        return -1;
    }
    case 0x151: s->data[(int)wp] = lpa ? (vb_i32)A(lpa) : 0; return 0;   /* CB_SETITEMDATA */
    case 0x150: return s->data.count((int)wp) ? s->data[(int)wp] : 0;   /* CB_GETITEMDATA */
    case 0x14F: if (wp) cb->showPopup(); else cb->hidePopup(); return 1;   /* CB_SHOWDROPDOWN */
    case 0x157: return cb->view()->isVisible();   /* CB_GETDROPPEDSTATE */
    case 0x160: cb->view()->setMinimumWidth((int)wp); return wp;   /* CB_SETDROPPEDWIDTH */
    }
    return -2;
}
static vb_i64 sys_list(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    auto *lw = qobject_cast<QListWidget *>(s->in);
    if (!lw) return -2;
    switch (msg) {
    case 0x180: lw->addItem(sys_lptext(lpa)); return lw->count() - 1;   /* LB_ADDSTRING */
    case 0x181: { int i = wp < 0 ? lw->count() : (int)wp; lw->insertItem(i, sys_lptext(lpa)); return i; }   /* LB_INSERTSTRING */
    case 0x182: if (wp < 0 || wp >= lw->count()) return -1; delete lw->takeItem((int)wp); return lw->count();   /* LB_DELETESTRING */
    case 0x184: s->quiet = true; lw->clear(); s->quiet = false; return 0;   /* LB_RESETCONTENT */
    case 0x186: s->quiet = true; lw->setCurrentRow(wp < lw->count() ? (int)wp : -1); s->quiet = false; return wp < lw->count() ? wp : -1;   /* LB_SETCURSEL */
    case 0x188: return lw->currentRow();      /* LB_GETCURSEL */
    case 0x189: { if (wp < 0 || wp >= lw->count()) return -1; QString t = lw->item((int)wp)->text(); if (lpa) put_astr(lpa, 0x7FFFFFFF, t); return t.size(); }   /* LB_GETTEXT */
    case 0x18A: return wp >= 0 && wp < lw->count() ? lw->item((int)wp)->text().size() : -1;   /* LB_GETTEXTLEN */
    case 0x18B: return lw->count();           /* LB_GETCOUNT */
    case 0x187: return wp >= 0 && wp < lw->count() && lw->item((int)wp)->isSelected() ? 1 : 0;   /* LB_GETSEL */
    case 0x185: {                              /* LB_SETSEL */
        int i = lpa ? (int)A(lpa) : -1;
        s->quiet = true;
        if (i < 0) { for (int k = 0; k < lw->count(); k++) lw->item(k)->setSelected(wp != 0); }
        else if (i < lw->count()) lw->item(i)->setSelected(wp != 0);
        s->quiet = false;
        return 0;
    }
    case 0x190: return lw->selectedItems().size();   /* LB_GETSELCOUNT */
    case 0x19A: s->data[(int)wp] = lpa ? (vb_i32)A(lpa) : 0; return 0;   /* LB_SETITEMDATA */
    case 0x199: return s->data.count((int)wp) ? s->data[(int)wp] : 0;   /* LB_GETITEMDATA */
    case 0x18F: case 0x1A2: {                  /* LB_FINDSTRING, LB_FINDSTRINGEXACT */
        QString t = sys_lptext(lpa);
        for (int i = (int)wp + 1; i < lw->count(); i++)
            if (msg == 0x1A2 ? lw->item(i)->text().compare(t, Qt::CaseInsensitive) == 0 : lw->item(i)->text().startsWith(t, Qt::CaseInsensitive)) return i;
        return -1;
    }
    }
    return -2;
}
static vb_i64 sys_progress(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    auto *pb = qobject_cast<QProgressBar *>(s->in);
    if (!pb) return -2;
    vb_i64 lp = lpa ? A(lpa) : 0;
    int old = pb->value();
    switch (msg) {
    case 0x401: { vb_i64 r = ((vb_i64)s->hi << 16) | (s->lo & 0xFFFF); s->lo = (int)(lp & 0xFFFF); s->hi = (int)((lp >> 16) & 0xFFFF); pb->setRange(s->lo, s->hi); return r; }   /* PBM_SETRANGE */
    case 0x406: { vb_i64 r = ((vb_i64)s->hi << 16) | (s->lo & 0xFFFF); s->lo = (int)wp; s->hi = (int)lp; pb->setRange(s->lo, s->hi); return r; }   /* PBM_SETRANGE32 */
    case 0x402: pb->setValue(std::clamp((int)wp, s->lo, s->hi)); return old;   /* PBM_SETPOS */
    case 0x403: pb->setValue(std::clamp(old + (int)wp, s->lo, s->hi)); return old;   /* PBM_DELTAPOS */
    case 0x404: { int o = s->step; s->step = (int)wp; return o; }   /* PBM_SETSTEP */
    case 0x405: { int v = old + s->step; if (v > s->hi) v = s->lo + (v - s->hi); pb->setValue(v); return old; }   /* PBM_STEPIT */
    case 0x407: return wp ? s->lo : s->hi;    /* PBM_GETRANGE */
    case 0x408: return old;                   /* PBM_GETPOS */
    case 0x40A: if (wp) pb->setRange(0, 0); else pb->setRange(s->lo, s->hi); return 1;   /* PBM_SETMARQUEE */
    case 0x409: { QPalette p = pb->palette(); p.setColor(QPalette::Highlight, qcolor((long)(lp & 0xFFFFFF))); pb->setPalette(p); return 0; }   /* PBM_SETBARCOLOR */
    }
    return -2;
}
static vb_i64 sys_trackbar(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    auto *sl = qobject_cast<QSlider *>(s->in);
    if (!sl) return -2;
    vb_i64 lp = lpa ? A(lpa) : 0;
    s->quiet = true;
    vb_i64 r = 0;
    switch (msg) {
    case 0x400: r = sl->value(); break;        /* TBM_GETPOS */
    case 0x401: r = sl->minimum(); break;      /* TBM_GETRANGEMIN */
    case 0x402: r = sl->maximum(); break;      /* TBM_GETRANGEMAX */
    case 0x405: sl->setValue((int)lp); break;  /* TBM_SETPOS */
    case 0x406: sl->setRange((int)(lp & 0xFFFF), (int)((lp >> 16) & 0xFFFF)); break;   /* TBM_SETRANGE */
    case 0x407: sl->setMinimum((int)lp); break;   /* TBM_SETRANGEMIN */
    case 0x408: sl->setMaximum((int)lp); break;   /* TBM_SETRANGEMAX */
    case 0x414: sl->setTickInterval((int)wp); sl->setTickPosition(QSlider::TicksBelow); break;   /* TBM_SETTICFREQ */
    case 0x415: r = sl->pageStep(); sl->setPageStep((int)lp); break;   /* TBM_SETPAGESIZE */
    case 0x417: r = sl->singleStep(); sl->setSingleStep((int)lp); break;   /* TBM_SETLINESIZE */
    default: s->quiet = false; return -2;
    }
    s->quiet = false;
    return r;
}
static vb_i64 sys_updown(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    auto *sp = qobject_cast<QSpinBox *>(s->in);
    if (!sp) return -2;
    vb_i64 lp = lpa ? A(lpa) : 0;
    s->quiet = true;
    vb_i64 r = 0;
    switch (msg) {
    case 0x465: sp->setRange((int)(short)((lp >> 16) & 0xFFFF), (int)(short)(lp & 0xFFFF)); break;   /* UDM_SETRANGE: max lo, min hi */
    case 0x46F: sp->setRange((int)wp, (int)lp); break;   /* UDM_SETRANGE32 */
    case 0x467: r = sp->value(); sp->setValue((int)(short)(lp & 0xFFFF)); break;   /* UDM_SETPOS */
    case 0x471: r = sp->value(); sp->setValue((int)lp); break;   /* UDM_SETPOS32 */
    case 0x468: r = sp->value() & 0xFFFF; break;   /* UDM_GETPOS */
    case 0x472: r = sp->value(); break;        /* UDM_GETPOS32 */
    case 0x469: r = s->buddy; s->buddy = (vb_i32)wp; break;   /* UDM_SETBUDDY */
    case 0x46A: r = s->buddy; break;           /* UDM_GETBUDDY */
    default: s->quiet = false; return -2;
    }
    s->quiet = false;
    return r;
}
static void sys_statusbar_layout(SysWnd *s)
{
    auto *bar = s->in;
    if (!bar) return;
    QList<QLabel *> ls = bar->findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly);
    int x = 0, n = (int)s->parts.size();
    for (int i = 0; i < ls.size(); i++) {
        int r = i < n ? s->parts[(size_t)i] : -1;
        if (r < 0 || r > s->width()) r = s->width();
        ls[i]->setGeometry(x + 2, 1, std::max(0, r - x - 4), s->height() - 2);
        ls[i]->setVisible(i < std::max(1, n));
        x = r;
    }
}
static vb_i64 sys_statusbar(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    QWidget *bar = s->in;
    switch (msg) {
    case 0x404: {                              /* SB_SETPARTS: count, the right edges (-1: to the end) */
        int n = (int)std::clamp<vb_i64>(wp, 0, 255);
        const vb_i32 *e = lpa ? (const vb_i32 *)vb_dllarg_ptr(lpa, 4 * std::max(1, n)) : nullptr;
        s->parts.clear();
        for (int i = 0; i < n && e; i++) s->parts.push_back(e[i]);
        QList<QLabel *> ls = bar->findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly);
        for (int i = (int)ls.size(); i < n; i++) { auto *l = new QLabel(bar); l->setFrameShape(QFrame::Panel); l->setFrameShadow(QFrame::Sunken); l->show(); }
        sys_statusbar_layout(s);
        return 1;
    }
    case 0x401: case 0x40B: {                  /* SB_SETTEXTA, SB_SETTEXTW (wp: the part) */
        QString t = msg == 0x40B ? (lpa && (lpa->kind == VBD_INT || lpa->kind == VBD_PTR) ? wstr_arg(lpa) : sys_lptext(lpa)) : sys_lptext(lpa);
        int part = (int)(wp & 0xFF);
        QList<QLabel *> ls = bar->findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly);
        if (part == 255) part = 0;
        if (part < ls.size()) ls[part]->setText(t);
        return 1;
    }
    case 0x402: case 0x40D: {                  /* SB_GETTEXTA / W */
        QList<QLabel *> ls = bar->findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly);
        int part = (int)(wp & 0xFF);
        QString t = part < ls.size() ? ls[part]->text() : QString();
        if (lpa) { if (msg == 0x40D) wstr_put((vb_wchar *)vb_dllarg_ptr(lpa, (t.size() + 1) * 2), t.size() + 1, t); else put_astr(lpa, 0x7FFFFFFF, t); }
        return t.size();
    }
    case 0x406: {                              /* SB_GETPARTS */
        int n = (int)s->parts.size();
        if (vb_i32 *e = lpa ? (vb_i32 *)vb_dllarg_ptr(lpa, 4 * std::max(1, (int)wp)) : nullptr)
            for (int i = 0; i < n && i < wp; i++) e[i] = s->parts[(size_t)i];
        return n;
    }
    case 0x409: return 1;                      /* SB_SIMPLE */
    }
    return -2;
}
/* SysLink: the text's <a> as links; NM_CLICK with NMLINK (NMHDR, LITEM: mask, iLink, state, stateMask, szID[48],
   szUrl[2084] - UTF-16) */
static QString syslink_html(const QString &t)
{
    QString h = t.toHtmlEscaped();
    h.replace("&lt;a&gt;", "<a href=\"#\">", Qt::CaseInsensitive);
    QRegularExpression re("&lt;a\\s+href=&quot;([^&]*)&quot;&gt;", QRegularExpression::CaseInsensitiveOption);
    h.replace(re, "<a href=\"\\1\">");
    h.replace("&lt;/a&gt;", "</a>", Qt::CaseInsensitive);
    return h;
}
/* the parent's client widget for a child window (a form: its client area) */
static QWidget *sys_client(QWidget *pw) { return client_of(pw); }

/* ---------------------------------------------------------------- SysListView32 (a QTreeWidget: the items its rows,
 * the subitems its columns). LVITEM: mask, iItem, iSubItem, state, stateMask, pszText, cchTextMax, iImage, lParam,
 * iIndent; LVCOLUMN: mask, fmt, cx, pszText, cchTextMax, iSubItem, iImage, iOrder. Owner data (LVS_OWNERDATA): the
 * texts by LVN_GETDISPINFO */
static std::map<vb_i32, SysWnd *> sys_headers;  /* LVM_GETHEADER: the header's hwnd -> its list view */
static QTreeWidget *sys_tree(SysWnd *s) { return qobject_cast<QTreeWidget *>(s->in); }
static void lv_dispinfo(SysWnd *s, int row);
static void lv_cb_schedule(SysWnd *s);
static vb_i32 lv_iml(SysWnd *s)                 /* the image list of the view: normal for the icons and tiles, small else */
{
    QTreeWidget *t = sys_tree(s);
    QVariant v = t ? t->property("lvview") : QVariant();
    int view = v.isValid() ? v.toInt() : ((s->style & 3) == 0 ? 0 : (s->style & 3) == 1 ? 1 : (s->style & 3));
    vb_i32 want = (view == 0 || view == 4) ? s->iml[0] : s->iml[1];
    return want ? want : (s->iml[1] ? s->iml[1] : s->iml[0]);
}
static void lv_set_item(SysWnd *s, QTreeWidgetItem *it, const unsigned char *lv, bool wide, bool insert)
{
    vb_i32 mask, sub, state, smask, ptext, image, lparam;
    memcpy(&mask, lv, 4); memcpy(&sub, lv + 8, 4); memcpy(&state, lv + 12, 4); memcpy(&smask, lv + 16, 4);
    memcpy(&ptext, lv + 20, 4); memcpy(&image, lv + 28, 4); memcpy(&lparam, lv + 32, 4);
    QTreeWidget *t = sys_tree(s);
    if (sub < 0 || sub >= std::max(1, t->columnCount())) return;
    if (mask & 1) {                             /* LVIF_TEXT (LPSTR_TEXTCALLBACK -1: the program gives it) */
        if (ptext == -1) { it->setData(sub, Qt::UserRole + 2, true); it->setData(sub, Qt::UserRole + 3, QVariant()); lv_cb_schedule(s); }
        else { it->setText(sub, sys_ptext(ptext, wide)); it->setData(sub, Qt::UserRole + 2, QVariant()); it->setData(sub, Qt::UserRole + 3, true); }
    }
    if ((mask & 2) && sub == 0) {               /* LVIF_IMAGE (I_IMAGECALLBACK -1: the program gives it) */
        it->setData(0, Qt::UserRole + 5, image == -1 ? QVariant(true) : QVariant());
        if (image == -1) lv_cb_schedule(s);
        else {
            it->setData(0, Qt::UserRole + 1, image);
            it->setIcon(0, sys_icon(lv_iml(s), image));
        }
    }
    if (insert) lv_cb_schedule(s);              /* (its subitems: the program gives them, as comctl32's callback items) */
    if ((mask & 4) && sub == 0) it->setData(0, Qt::UserRole, lparam);   /* LVIF_PARAM */
    if ((mask & 8) && sub == 0) {               /* LVIF_STATE */
        s->quiet = true;
        if (smask & 2) it->setSelected(state & 2);
        if ((smask & 1) && (state & 1)) t->setCurrentItem(it, 0, QItemSelectionModel::NoUpdate);
        if (smask & 0xF000) it->setCheckState(0, ((state >> 12) & 0xF) == 2 ? Qt::Checked : Qt::Unchecked);
        s->quiet = false;
    }
    (void)insert;
}
static void lv_get_item(SysWnd *s, QTreeWidgetItem *it, unsigned char *lv, bool wide)
{
    vb_i32 mask, sub, ptext, cap;
    memcpy(&mask, lv, 4); memcpy(&sub, lv + 8, 4); memcpy(&ptext, lv + 20, 4); memcpy(&cap, lv + 24, 4);
    QTreeWidget *t = sys_tree(s);
    if (mask & 1) sys_ptext_out(ptext, cap, sub >= 0 && sub < t->columnCount() ? it->text(sub) : QString(), wide);
    if (mask & 2) { vb_i32 im = it->data(0, Qt::UserRole + 1).isValid() ? it->data(0, Qt::UserRole + 1).toInt() : -1; memcpy(lv + 28, &im, 4); }
    if (mask & 4) { vb_i32 lp = it->data(0, Qt::UserRole).toInt(); memcpy(lv + 32, &lp, 4); }
    if (mask & 8) {
        vb_i32 st = (it->isSelected() ? 2 : 0) | (t->currentItem() == it ? 1 : 0);
        if (t->headerItem() && (s->lvex & 4)) st |= (it->checkState(0) == Qt::Checked ? 2 : 1) << 12;
        memcpy(lv + 12, &st, 4);
    }
}
static vb_i64 lv_notify_item(SysWnd *s, vb_i32 code, int row, vb_i32 newst, vb_i32 oldst, vb_i32 changed, int sub = 0)
{
    unsigned char b[48]; memset(b, 0, sizeof b);
    QTreeWidget *t = sys_tree(s);
    vb_i32 v[6] = { row, sub, newst, oldst, changed, 0 };
    memcpy(b + 12, v, 20);
    QPoint p = t->viewport()->mapFromGlobal(QCursor::pos());
    vb_i32 pt[2] = { p.x(), p.y() }; memcpy(b + 32, pt, 8);
    QTreeWidgetItem *it = row >= 0 ? t->topLevelItem(row) : nullptr;
    vb_i32 lp = it ? it->data(0, Qt::UserRole).toInt() : 0; memcpy(b + 40, &lp, 4);
    return sys_notify(s, code, b, sizeof b);
}
/* (20.20) LV_VIEW_ICON 0, SMALLICON 2, LIST 3: the rows of the list in a grid, as comctl32 lays them out (the
   thumbnails of fafalone's ucShellBrowse side by side) - a QListView over the list on the same model and selection;
   its clicks, double clicks, right clicks and drags are the list's notices */
static QListView *lv_grid_of(QTreeWidget *t) { return t ? t->findChild<QListView *>("lbgrid", Qt::FindDirectChildrenOnly) : nullptr; }
static QListView *lv_grid_shown(QTreeWidget *t) { QListView *g = lv_grid_of(t); return g && g->isVisible() ? g : nullptr; }
struct LvGridFilter : QObject {
    QPointer<SysWnd> s; QPoint at; Qt::MouseButton b = Qt::NoButton; bool dragging = false;
    LvGridFilter(SysWnd *w, QObject *parent) : QObject(parent), s(w) {}
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (!s) return false;
        QTreeWidget *t = sys_tree(s);
        QListView *g = lv_grid_of(t);
        if (!g) return false;
        if (o == t) { if (e->type() == QEvent::Resize) g->setGeometry(t->rect()); return false; }
        if (o != g->viewport()) return false;
        if (e->type() == QEvent::MouseButtonPress) { auto *m = static_cast<QMouseEvent *>(e); at = ev_pos(m).toPoint(); b = m->button(); dragging = false; }
        else if (e->type() == QEvent::MouseButtonRelease) { b = Qt::NoButton; if (dragging) { dragging = false; return true; } }
        else if (e->type() == QEvent::MouseMove && dragging) {   /* (the drag the program started: no selection by the moves) */
            if (static_cast<QMouseEvent *>(e)->buttons() == Qt::NoButton) dragging = false;
            else return true;
        }
        else if (e->type() == QEvent::MouseMove && b != Qt::NoButton) {
            auto *m = static_cast<QMouseEvent *>(e);
            if ((ev_pos(m).toPoint() - at).manhattanLength() < QApplication::startDragDistance()) return false;
            QModelIndex i = g->indexAt(at);
            Qt::MouseButton bb = b;
            b = Qt::NoButton;
            if (!i.isValid()) return false;
            dragging = true;
            lv_notify_item(s, bb == Qt::RightButton ? -111 : -109, i.row(), 0, 0, 0);   /* LVN_BEGINRDRAG / BEGINDRAG */
            return true;
        }
        return false;
    }
};
static void lv_grid_sync(QTreeWidget *t)
{
    QListView *g = lv_grid_shown(t);
    if (!g) return;
    g->setPalette(t->palette());
    g->setFont(t->font());
    int ic = t->iconSize().width() > 0 ? t->iconSize().width() : 32, ich = t->iconSize().height() > 0 ? t->iconSize().height() : ic;
    g->setIconSize(QSize(ic, ich));
    QVariant v = t->property("lvview");
    if (v.isValid() && v.toInt() == 0) {
        QFontMetrics fm(t->font());
        g->setGridSize(QSize(std::max(ic + 20, 76), ich + 2 * fm.height() + 12));
    }
}
static void lv_grid(SysWnd *s, QTreeWidget *t, int wp)
{
    QListView *g = lv_grid_of(t);
    if (wp != 0 && wp != 2 && wp != 3) {
        if (g) { bool f = g->hasFocus(); g->hide(); if (t->focusProxy() == g) t->setFocusProxy(nullptr); if (f) t->setFocus(); }
        return;
    }
    if (!g) {
        g = new QListView(t);
        g->setObjectName("lbgrid");
        g->setModel(t->model());
        g->setSelectionModel(t->selectionModel());
        g->setEditTriggers(QAbstractItemView::NoEditTriggers);
        g->setContextMenuPolicy(Qt::CustomContextMenu);
        g->setFrameShape(QFrame::NoFrame);
        QPointer<SysWnd> sp(s);
        QObject::connect(g, &QAbstractItemView::clicked, s, [sp](const QModelIndex &i) { if (sp) lv_notify_item(sp, -2, i.row(), 0, 0, 0); });   /* NM_CLICK */
        QObject::connect(g, &QAbstractItemView::doubleClicked, s, [sp](const QModelIndex &i) { if (sp) lv_notify_item(sp, -3, i.row(), 0, 0, 0); });   /* NM_DBLCLK */
        QObject::connect(g, &QWidget::customContextMenuRequested, s, [sp, g](const QPoint &p) { if (sp) { QModelIndex i = g->indexAt(p); lv_notify_item(sp, -5, i.isValid() ? i.row() : -1, 0, 0, 0); } });   /* NM_RCLICK */
        auto *f = new LvGridFilter(s, g);
        g->viewport()->installEventFilter(f);
        t->installEventFilter(f);
    }
    g->setSelectionMode(t->selectionMode());
    if (wp == 0) {
        g->setViewMode(QListView::IconMode);
        g->setFlow(QListView::LeftToRight);
        g->setWordWrap(true);
        g->setSpacing(2);
    } else {
        g->setViewMode(QListView::ListMode);
        g->setGridSize(QSize());
        g->setFlow(wp == 3 ? QListView::TopToBottom : QListView::LeftToRight);
        g->setWordWrap(false);
        g->setSpacing(1);
    }
    g->setWrapping(true);
    g->setMovement(QListView::Static);
    g->setDragEnabled(false);
    g->setResizeMode(QListView::Adjust);
    g->setGeometry(t->rect());
    bool f = t->hasFocus();
    g->show();
    g->raise();
    lv_grid_sync(t);
    t->setFocusProxy(g);
    if (f) g->setFocus();
}
/* LV_VIEW_TILE (LVM_SETVIEW 4): each row its text and, in a second line in grey, that of its first subitem (the
   columns of the tile: fafalone's ucPrinterComboEx shows the info tip of a printer there); that text as its tooltip */
class LvTileDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    static QString sub(const QModelIndex &i) { return i.sibling(i.row(), 1).data().toString().simplified(); }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override
    {
        QString sb = sub(i);
        if (sb.isEmpty()) { QStyledItemDelegate::paint(p, o, i); return; }
        QStyleOptionViewItem opt(o);
        initStyleOption(&opt, i);
        QString main = opt.text;
        opt.text = QString();
        const QWidget *w = opt.widget;
        QStyle *st = w ? w->style() : QApplication::style();
        st->drawControl(QStyle::CE_ItemViewItem, &opt, p, w);
        QRect tr = st->subElementRect(QStyle::SE_ItemViewItemText, &opt, w);
        bool sel = opt.state & QStyle::State_Selected;
        QFontMetrics fm(opt.font);
        int lh = fm.height(), y = tr.top() + std::max(0, (tr.height() - 2 * lh) / 2);
        p->save();
        p->setFont(opt.font);
        p->setPen(opt.palette.color(QPalette::Normal, sel ? QPalette::HighlightedText : QPalette::Text));
        p->drawText(QRect(tr.left(), y, tr.width(), lh), Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(main, Qt::ElideRight, tr.width()));
        p->setPen(sel ? opt.palette.color(QPalette::Normal, QPalette::HighlightedText) : opt.palette.color(QPalette::Disabled, QPalette::Text));
        p->drawText(QRect(tr.left(), y + lh, tr.width(), lh), Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(sb, Qt::ElideRight, tr.width()));
        p->restore();
    }
    QSize sizeHint(const QStyleOptionViewItem &o, const QModelIndex &i) const override
    {
        QSize z = QStyledItemDelegate::sizeHint(o, i);
        if (!sub(i).isEmpty()) z.setHeight(std::max(z.height(), 2 * QFontMetrics(o.font).height() + 6));
        return z;
    }
    bool helpEvent(QHelpEvent *e, QAbstractItemView *v, const QStyleOptionViewItem &o, const QModelIndex &i) override
    {
        if (e && e->type() == QEvent::ToolTip) {
            QString t = i.sibling(i.row(), 1).data().toString();
            if (!t.isEmpty()) { QToolTip::showText(e->globalPos(), t, v); return true; }
        }
        return QStyledItemDelegate::helpEvent(e, v, o, i);
    }
};
static QList<int> hd_lparams(QTreeWidget *t);
static void hd_set_lparams(QTreeWidget *t, const QList<int> &l);
/* (20.20) LVM_EDITLABEL(W / A): an Edit (a window of this file: LVM_GETEDITCONTROL, the program's WM_GETTEXT,
   EM_SETSEL, subclassing - fafalone's ucShellBrowse renames a file there) over the item's label; LVN_BEGINLABELEDIT
   (TRUE: none), then Enter / leaving it LVN_ENDLABELEDIT with the text (Escape: pszText NULL) - TRUE keeps it */
static vb_i32 sys_create(const QString &cname, bool wide, vb_i32 exstyle, const QString &title, vb_i32 style, int x, int y,
                         int cx, int cy, vb_i32 parent, vb_i32 id);
static vb_i64 lv_label_notify(SysWnd *s, vb_i32 code_a, vb_i32 code_w, int row, const QString *text)
{
    unsigned char b[12 + 72]; memset(b, 0, sizeof b);
    QTreeWidget *t = sys_tree(s);
    QTreeWidgetItem *it = row >= 0 ? t->topLevelItem(row) : nullptr;
    vb_i32 v[3] = { 1, row, 0 };                /* LVIF_TEXT, iItem, iSubItem */
    memcpy(b + 12, v, 12);
    std::vector<vb_wchar> w; QByteArray an;
    vb_i32 pt = 0, cap = 0;
    QString tx = text ? *text : it ? it->text(0) : QString();
    if (text || code_a == -105) {
        if (s->nwide) { w.resize((size_t)tx.size() + 1); wstr_put(w.data(), (int)w.size(), tx); pt = vb_varptr(w.data(), (vb_i32)(w.size() * 2)); cap = (vb_i32)w.size(); }
        else { an = tx.toLocal8Bit(); an.append('\0'); pt = vb_varptr(an.data(), (vb_i32)an.size()); cap = (vb_i32)an.size(); }
    }
    memcpy(b + 32, &pt, 4); memcpy(b + 36, &cap, 4);
    vb_i32 im = it && it->data(0, Qt::UserRole + 1).isValid() ? it->data(0, Qt::UserRole + 1).toInt() : -1; memcpy(b + 40, &im, 4);
    vb_i32 lp = it ? it->data(0, Qt::UserRole).toInt() : 0; memcpy(b + 44, &lp, 4);
    return sys_notify(s, s->nwide ? code_w : code_a, b, sizeof b);
}
static void lv_label_end(SysWnd *s, bool ok)
{
    if (!s || !s->ledit || s->leend) return;
    s->leend = true;
    auto f = syswnds.find(s->ledit);
    SysWnd *e = f != syswnds.end() ? f->second : nullptr;
    QLineEdit *le = e ? qobject_cast<QLineEdit *>(e->in) : nullptr;
    QString tx = le ? le->text() : QString();
    int row = s->lerow;
    QPointer<SysWnd> sp(s);
    vb_i64 keep = lv_label_notify(s, -106, -176, row, ok ? &tx : nullptr);   /* LVN_ENDLABELEDIT(A / W) */
    if (!sp) return;
    QTreeWidget *t = sys_tree(s);
    if (ok && keep && row >= 0 && row < t->topLevelItemCount()) t->topLevelItem(row)->setText(0, tx);
    if (e) { e->hide(); e->deleteLater(); }
    s->ledit = 0; s->lerow = -1; s->leend = false;
    QListView *g = lv_grid_shown(t);
    if (g) g->setFocus(); else t->setFocus();
}
struct LvLabelKeys : QObject {
    QPointer<SysWnd> s;
    LvLabelKeys(SysWnd *w, QObject *parent) : QObject(parent), s(w) {}
    bool eventFilter(QObject *, QEvent *e) override
    {
        if (!s) return false;
        if (e->type() == QEvent::KeyPress) {
            int k = static_cast<QKeyEvent *>(e)->key();
            if (k == Qt::Key_Return || k == Qt::Key_Enter) { QPointer<SysWnd> sp(s); QTimer::singleShot(0, [sp] { lv_label_end(sp, true); }); return true; }
            if (k == Qt::Key_Escape) { QPointer<SysWnd> sp(s); QTimer::singleShot(0, [sp] { lv_label_end(sp, false); }); return true; }
        } else if (e->type() == QEvent::FocusOut) {
            auto r = static_cast<QFocusEvent *>(e)->reason();
            if (r != Qt::PopupFocusReason && r != Qt::ActiveWindowFocusReason) { QPointer<SysWnd> sp(s); QTimer::singleShot(0, [sp] { lv_label_end(sp, true); }); }
        }
        return false;
    }
};
static vb_i64 lv_label_begin(SysWnd *s, int row)
{
    QTreeWidget *t = sys_tree(s);
    if (s->ledit) lv_label_end(s, false);
    if (row < 0 || row >= t->topLevelItemCount()) return 0;
    QTreeWidgetItem *it = t->topLevelItem(row);
    QListView *g = lv_grid_shown(t);
    QRect r;
    if (g) {
        QModelIndex i = t->model()->index(row, 0);
        g->scrollTo(i);
        r = g->visualRect(i);
        int ic = g->iconSize().height();
        if (g->viewMode() == QListView::IconMode) r.setTop(r.top() + ic + 2); else r.setLeft(r.left() + g->iconSize().width() + 4);
        r.translate(g->viewport()->mapTo(s, QPoint(0, 0)));
    } else {
        t->scrollToItem(it);
        r = t->visualItemRect(it);
        int ic = t->iconSize().width() > 0 ? t->iconSize().width() : 16;
        r.setLeft(r.left() + ic + 4);
        r.setWidth(std::max(80, t->columnWidth(0) - ic - 4));
        r.translate(t->viewport()->mapTo(s, QPoint(0, 0)));
    }
    r.setHeight(std::max(r.height(), t->fontMetrics().height() + 6));
    vb_i32 h = sys_create("edit", s->wide, 0, it->text(0), 0x50800080, r.x(), r.y(), r.width(), r.height(), s->h, 0);   /* WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL */
    auto f = syswnds.find(h);
    if (!h || f == syswnds.end()) return 0;
    SysWnd *e = f->second;
    e->setGeometry(r);
    e->raise();
    s->ledit = h; s->lerow = row;
    QLineEdit *le = qobject_cast<QLineEdit *>(e->in);
    if (le) { le->setFont(t->font()); le->selectAll(); }
    QPointer<SysWnd> sp(s);
    if (lv_label_notify(s, -105, -175, row, nullptr)) {   /* LVN_BEGINLABELEDIT(A / W): TRUE - no edit */
        if (sp && sp->ledit == h) { e->hide(); e->deleteLater(); sp->ledit = 0; sp->lerow = -1; }
        return 0;
    }
    if (!sp || sp->ledit != h) return 0;
    e->show();
    if (le) { le->installEventFilter(new LvLabelKeys(s, le)); le->setFocus(Qt::OtherFocusReason); }
    return h;
}
static vb_i64 sys_listview(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    QTreeWidget *t = sys_tree(s);
    if (!t) return -2;
    unsigned char *lp = sys_lp(lpa, 40);
    vb_i64 lv = lpa ? A(lpa) : 0;
    bool wide = false;
    switch (msg) {
    case 0x1061: wide = true; [[fallthrough]];
    case 0x101B: {                              /* LVM_INSERTCOLUMNA / W */
        if (!lp) return -1;
        vb_i32 mask, fmt, cx, ptext; memcpy(&mask, lp, 4); memcpy(&fmt, lp + 4, 4); memcpy(&cx, lp + 8, 4); memcpy(&ptext, lp + 12, 4);
        int n = t->columnCount(), at = std::clamp((int)wp, 0, n);
        if (t->headerItem() && n == 1 && t->headerItem()->text(0).isEmpty() && !t->property("lvcols").toBool()) n = 0, at = 0;
        QStringList heads;
        for (int i = 0; i < n; i++) heads << t->headerItem()->text(i);
        heads.insert(at, (mask & 4) ? sys_ptext(ptext, wide) : QString());
        std::vector<int> widths;
        for (int i = 0; i < n; i++) widths.push_back(t->columnWidth(i));
        t->setColumnCount((int)heads.size());
        t->setHeaderLabels(heads);
        widths.insert(widths.begin() + at, (mask & 2) ? cx : 100);
        QList<int> hl = hd_lparams(t); hl = hl.mid(0, n); hl.insert(at, 0);
        for (int i = 0; i < (int)widths.size(); i++) t->setColumnWidth(i, widths[(size_t)i]);
        hd_set_lparams(t, hl);
        lv_cb_schedule(s);
        if (getenv("LBLV_DEBUG")) fprintf(stderr, "LVM_INSERTCOLUMN %d at %d cx %d (%s) cols %d\n", (int)wp, at, (mask & 2) ? cx : -1, qPrintable(heads.value(at)), t->columnCount());
        if (mask & 1) t->headerItem()->setTextAlignment(at, (fmt & 3) == 1 ? Qt::AlignRight : (fmt & 3) == 2 ? Qt::AlignHCenter : Qt::AlignLeft);
        t->setProperty("lvcols", true);
        return at;
    }
    case 0x101C: {                              /* LVM_DELETECOLUMN */
        if (wp < 0 || wp >= t->columnCount()) return 0;
        QList<int> hl = hd_lparams(t); hl.removeAt((int)wp);
        /* (QTreeWidget's model removes no column: the cells right of it one to the left - every role - and one column less) */
        int n = t->columnCount();
        static const int roles[] = { 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 };
        auto shift = [&](QTreeWidgetItem *it) {
            for (int c = (int)wp; c < n - 1; c++) {
                for (int r : roles) it->setData(c, r, it->data(c + 1, r));
                for (int r = Qt::UserRole; r < Qt::UserRole + 32; r++) it->setData(c, r, it->data(c + 1, r));
            }
        };
        QList<int> widths;
        for (int c = 0; c < n; c++) if (c != (int)wp) widths << t->columnWidth(c);
        shift(t->headerItem());
        for (int i = 0; i < t->topLevelItemCount(); i++) shift(t->topLevelItem(i));
        t->setColumnCount(n - 1);
        for (int c = 0; c < widths.size(); c++) t->setColumnWidth(c, widths[c]);
        hd_set_lparams(t, hl);
        return 1;
    }
    case 0x101E: if (wp < 0 || wp >= t->columnCount()) return 0; if ((int)lv >= 0) t->setColumnWidth((int)wp, (int)lv); else t->resizeColumnToContents((int)wp); return 1;   /* LVM_SETCOLUMNWIDTH */
    case 0x101D: return wp >= 0 && wp < t->columnCount() ? t->columnWidth((int)wp) : 0;   /* LVM_GETCOLUMNWIDTH */
    case 0x104D: wide = true; [[fallthrough]];
    case 0x1007: {                              /* LVM_INSERTITEMA / W */
        if (!lp) return -1;
        vb_i32 row; memcpy(&row, lp + 4, 4);
        int n = t->topLevelItemCount();
        row = std::clamp(row, 0, n);
        auto *it = new QTreeWidgetItem();
        if (s->lvex & 4) it->setCheckState(0, Qt::Unchecked);
        s->quiet = true;
        t->insertTopLevelItem(row, it);
        lv_set_item(s, it, lp, wide, true);
        s->quiet = false;
        lv_notify_item(s, -102, row, 0, 0, 0);   /* LVN_INSERTITEM */
        return row;
    }
    case 0x104C: wide = true; [[fallthrough]];
    case 0x1006: {                              /* LVM_SETITEMA / W */
        if (!lp) return 0;
        vb_i32 row; memcpy(&row, lp + 4, 4);
        QTreeWidgetItem *it = t->topLevelItem(row);
        if (!it) return 0;
        lv_set_item(s, it, lp, wide, false);
        return 1;
    }
    case 0x1074: wide = true; [[fallthrough]];
    case 0x102E: {                              /* LVM_SETITEMTEXTA / W (wp: the item; LVITEM: iSubItem, pszText) */
        QTreeWidgetItem *it = t->topLevelItem((int)wp);
        if (!it || !lp) return 0;
        vb_i32 mask = 1; unsigned char c[40]; memcpy(c, lp, 40); memcpy(c, &mask, 4);
        lv_set_item(s, it, c, wide, false);
        return 1;
    }
    case 0x104B: wide = true; [[fallthrough]];
    case 0x1005: {                              /* LVM_GETITEMA / W */
        if (!lp) return 0;
        vb_i32 row; memcpy(&row, lp + 4, 4);
        QTreeWidgetItem *it = t->topLevelItem(row);
        if (!it) return 0;
        lv_get_item(s, it, lp, wide);
        return 1;
    }
    case 0x1073: wide = true; [[fallthrough]];
    case 0x102D: {                              /* LVM_GETITEMTEXTA / W: the length */
        QTreeWidgetItem *it = t->topLevelItem((int)wp);
        if (!it || !lp) return 0;
        vb_i32 sub, ptext, cap; memcpy(&sub, lp + 8, 4); memcpy(&ptext, lp + 20, 4); memcpy(&cap, lp + 24, 4);
        QString v = sub >= 0 && sub < t->columnCount() ? it->text(sub) : QString();
        sys_ptext_out(ptext, cap, v, wide);
        return std::min((int)v.size(), std::max(0, cap - 1));
    }
    case 0x1008: {                              /* LVM_DELETEITEM: LVN_ITEMCHANGING, LVN_DELETEITEM as Windows */
        if (wp < 0 || wp >= t->topLevelItemCount()) return 0;
        lv_notify_item(s, -100, (int)wp, 0, 0, 8);
        lv_notify_item(s, -103, (int)wp, 0, 0, 0);
        s->quiet = true; delete t->takeTopLevelItem((int)wp); s->quiet = false;
        return 1;
    }
    case 0x1009: {                              /* LVM_DELETEALLITEMS: LVN_DELETEALLITEMS; FALSE: LVN_DELETEITEM of each */
        if (!lv_notify_item(s, -104, -1, 0, 0, 0)) for (int i = 0; i < t->topLevelItemCount(); i++) lv_notify_item(s, -103, i, 0, 0, 0);
        s->quiet = true; t->clear(); s->quiet = false;
        return 1;
    }
    case 0x1004: return t->topLevelItemCount();  /* LVM_GETITEMCOUNT */
    case 0x1032: return t->selectedItems().size();   /* LVM_GETSELECTEDCOUNT */
    case 0x100C: {                              /* LVM_GETNEXTITEM (wp: after; LVNI_FOCUSED 1, LVNI_SELECTED 2) */
        int fl = (int)(lv & 0xFFFF);
        for (int i = (int)wp + 1; i < t->topLevelItemCount(); i++) {
            QTreeWidgetItem *it = t->topLevelItem(i);
            if (fl == 0) return i;
            if ((fl & 2) && it->isSelected()) return i;
            if ((fl & 1) && t->currentItem() == it) return i;
        }
        return -1;
    }
    case 0x102B: {                              /* LVM_SETITEMSTATE (wp: the item, -1 all; LVITEM: state, stateMask) */
        if (!lp) return 0;
        unsigned char c[40]; memcpy(c, lp, 40);
        vb_i32 mask = 8, st, sm; memcpy(c, &mask, 4); memcpy(&st, lp + 12, 4); memcpy(&sm, lp + 16, 4);
        for (int i = 0; i < t->topLevelItemCount(); i++) {
            if (wp >= 0 && i != wp) continue;
            QTreeWidgetItem *it = t->topLevelItem(i);
            vb_i32 old = (it->isSelected() ? 2 : 0) | (t->currentItem() == it ? 1 : 0), nw = (old & ~(sm & 3)) | (st & sm & 3);
            if (nw != old || (sm & 0xF000)) {   /* LVN_ITEMCHANGING (TRUE: not), the change, LVN_ITEMCHANGED */
                if (lv_notify_item(s, -100, i, nw, old, 8)) continue;
                lv_set_item(s, it, c, false, false);
                it->setData(0, Qt::UserRole + 7, it->isSelected());
                lv_notify_item(s, -101, i, nw, old, 8);
            }
        }
        return 1;
    }
    case 0x102C: {                              /* LVM_GETITEMSTATE (wp item, lp mask) */
        QTreeWidgetItem *it = t->topLevelItem((int)wp);
        if (!it) return 0;
        vb_i32 st = (it->isSelected() ? 2 : 0) | (t->currentItem() == it ? 1 : 0);
        if (s->lvex & 4) st |= (it->checkState(0) == Qt::Checked ? 2 : 1) << 12;
        return st & (vb_i32)lv;
    }
    case 0x1036: {                              /* LVM_SETEXTENDEDLISTVIEWSTYLE (wp mask, lp style) */
        vb_i32 old = s->lvex, m = wp ? (vb_i32)wp : -1;
        s->lvex = (old & ~m) | ((vb_i32)lv & m);
        t->setSelectionBehavior(QAbstractItemView::SelectRows);
        t->setStyleSheet((s->lvex & 1) ? "QTreeView::item { border-right: 1px solid #d0d0d0; border-bottom: 1px solid #d0d0d0; }" : "");
        if (s->lvex & 4) for (int i = 0; i < t->topLevelItemCount(); i++) if (!t->topLevelItem(i)->data(0, Qt::CheckStateRole).isValid()) t->topLevelItem(i)->setCheckState(0, Qt::Unchecked);
        return old;
    }
    case 0x1037: return s->lvex;             /* LVM_GETEXTENDEDLISTVIEWSTYLE */
    case 0x1003: {                              /* LVM_SETIMAGELIST (LVSIL_NORMAL 0, SMALL 1, STATE 2) */
        if (wp < 0 || wp > 2) return 0;
        vb_i32 old = s->iml[wp]; s->iml[wp] = (vb_i32)lv;
        if (ImgList *l = iml_of(lv_iml(s))) t->setIconSize(QSize(l->cx, l->cy));
        for (int i = 0; i < t->topLevelItemCount(); i++) {
            QTreeWidgetItem *it = t->topLevelItem(i);
            if (it->data(0, Qt::UserRole + 1).isValid()) it->setIcon(0, sys_icon(lv_iml(s), it->data(0, Qt::UserRole + 1).toInt()));
        }
        lv_grid_sync(t);
        return old;
    }
    case 0x1002: return wp >= 0 && wp <= 2 ? s->iml[wp] : 0;   /* LVM_GETIMAGELIST */
    case 0x1076: case 0x1017: return lv_label_begin(s, (int)wp);   /* LVM_EDITLABEL(W / A) */
    case 0x1018: return s->ledit;               /* LVM_GETEDITCONTROL */
    case 0x10B0: lv_label_end(s, false); return 1;   /* LVM_CANCELEDITLABEL */
    case 0x101F: {                              /* LVM_GETHEADER */
        vb_i32 hh = hwnd_of(t->header());
        sys_headers[hh] = s;
        return hh;
    }
    case 0x1013: { QTreeWidgetItem *it = t->topLevelItem((int)wp); if (it) t->scrollToItem(it); if (it) if (QListView *g = lv_grid_shown(t)) g->scrollTo(t->model()->index((int)wp, 0)); return it ? 1 : 0; }   /* LVM_ENSUREVISIBLE */
    case 0x1028: { int rh = t->topLevelItemCount() ? std::max(1, t->visualItemRect(t->topLevelItem(0)).height()) : 18; return std::max(1, t->viewport()->height() / rh); }   /* LVM_GETCOUNTPERPAGE */
    case 0x1027: { QTreeWidgetItem *it = t->itemAt(0, 0); return it ? t->indexOfTopLevelItem(it) : 0; }   /* LVM_GETTOPINDEX */
    case 0x100E: {                              /* LVM_GETITEMRECT (wp: the item; RECT.left: LVIR_BOUNDS 0, ICON 1,
                                                   LABEL 2, SELECTBOUNDS 3): in the client area of the list */
        QTreeWidgetItem *it = t->topLevelItem((int)wp);
        if (!it || !lp) return 0;
        vb_i32 code; memcpy(&code, lp, 4);
        if (dynamic_cast<LvTileDelegate *>(t->itemDelegateForColumn(0))) t->doItemsLayout();   /* (the subitems just set) */
        if (QListView *g = lv_grid_shown(t)) {   /* (the grid: its cell; the icon above the label in LV_VIEW_ICON) */
            QRect r = g->visualRect(t->model()->index((int)wp, 0));
            r.translate(g->viewport()->mapTo(s, QPoint(0, 0)));
            int ic = g->iconSize().height() > 0 ? g->iconSize().height() : 16;
            bool icon = g->viewMode() == QListView::IconMode;
            if (code == 1) { if (icon) r.setHeight(std::min(r.height(), ic + 4)); else r.setWidth(std::min(r.width(), g->iconSize().width() + 4)); }
            else if (code == 2) { if (icon) r.setTop(std::min(r.bottom(), r.top() + ic + 4)); else r.setLeft(std::min(r.right(), r.left() + g->iconSize().width() + 4)); }
            vb_i32 v[4] = { r.left(), r.top(), r.right() + 1, r.bottom() + 1 };
            memcpy(lp, v, 16);
            return 1;
        }
        QRect r = t->visualItemRect(it);
        if (r.height() <= 0) {                  /* (not laid out yet: a hidden list) */
            int rh = std::max(18, t->fontMetrics().height() + 4), i = (int)wp;
            r = QRect(0, i * rh, std::max(1, t->viewport()->width()), rh);
        }
        r.translate(t->viewport()->mapTo(s, QPoint(0, 0)));
        int ic = t->iconSize().isValid() && t->iconSize().width() > 0 ? t->iconSize().width() : 16;
        if (code == 1) r.setWidth(std::min(r.width(), ic + 4));
        else if (code == 2) r.setLeft(std::min(r.right(), r.left() + ic + 4));
        vb_i32 v[4] = { r.left(), r.top(), r.right() + 1, r.bottom() + 1 };
        memcpy(lp, v, 16);
        return 1;
    }
    case 0x102F: {                              /* LVM_SETITEMCOUNT: the rows of a list of owner data */
        int n = (int)std::clamp<vb_i64>(wp, 0, 200000);
        s->quiet = true;
        while (t->topLevelItemCount() > n) delete t->takeTopLevelItem(t->topLevelItemCount() - 1);
        while (t->topLevelItemCount() < n) { auto *it = new QTreeWidgetItem(); it->setData(0, Qt::UserRole + 3, true); t->addTopLevelItem(it); }
        s->quiet = false;
        if (s->style & 0x1000) for (int i = 0; i < n; i++) lv_dispinfo(s, i);
        return 1;
    }
    case 0x1015: case 0x102A:                   /* LVM_REDRAWITEMS, LVM_UPDATE: owner data again; the cells of the program */
        if (s->style & 0x1000) for (int i = 0; i < t->topLevelItemCount(); i++) lv_dispinfo(s, i);
        else lv_cb_schedule(s);
        t->viewport()->update();
        return 1;
    case 0x108E: {                              /* LVM_SETVIEW (LV_VIEW_ICON 0, DETAILS 1, SMALLICON 2, LIST 3, TILE 4):
                                                   rows still; a view other than the details without its header and
                                                   the first column as wide as the list (fafalone's ucPrinterComboEx: tiles) */
        if (wp < 0 || wp > 4) return -1;
        t->setProperty("lvview", (int)wp);
        bool det = wp == 1;
        t->setHeaderHidden(!det);
        t->setHorizontalScrollBarPolicy(det ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff);
        if (!det) for (int i = 1; i < t->columnCount(); i++) t->setColumnHidden(i, true);
        else for (int i = 1; i < t->columnCount(); i++) t->setColumnHidden(i, false);
        if (!det) {                             /* (the width of the Name column kept for the details again) */
            if (t->header()->sectionResizeMode(0) != QHeaderView::Stretch) t->setProperty("lvcol0", t->columnWidth(0));
            t->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        } else if (t->header()->sectionResizeMode(0) == QHeaderView::Stretch) {
            t->header()->setSectionResizeMode(0, QHeaderView::Interactive);
            if (t->property("lvcol0").isValid()) t->setColumnWidth(0, t->property("lvcol0").toInt());
        }
        if (ImgList *l = iml_of(lv_iml(s))) t->setIconSize(QSize(l->cx, l->cy));   /* (the image list of the new view) */
        for (int i = 0; i < t->topLevelItemCount(); i++) {
            QTreeWidgetItem *it = t->topLevelItem(i);
            if (it->data(0, Qt::UserRole + 1).isValid()) it->setIcon(0, sys_icon(lv_iml(s), it->data(0, Qt::UserRole + 1).toInt()));
        }
        QAbstractItemDelegate *was = t->itemDelegateForColumn(0);
        if (wp == 4) { if (!dynamic_cast<LvTileDelegate *>(was)) t->setItemDelegateForColumn(0, new LvTileDelegate(t)); }
        else if (dynamic_cast<LvTileDelegate *>(was)) { t->setItemDelegateForColumn(0, nullptr); was->deleteLater(); }
        t->doItemsLayout();
        lv_grid(s, t, (int)wp);
        return 1;
    }
    case 0x108F: { QVariant v = t->property("lvview"); return v.isValid() ? v.toInt() : 1; }   /* LVM_GETVIEW (LV_VIEW_DETAILS) */
    case 0x1001: {                              /* LVM_SETBKCOLOR: the text keeps a color it can be read on (the
                                                   theme's text on a background the program chose: white on white in
                                                   a dark theme), until LVM_SETTEXTCOLOR */
        QPalette p = t->palette();
        QColor bg = qcolor((long)(lv & 0xFFFFFF));
        p.setColor(QPalette::Base, bg);
        if (!t->property("lvtext").toBool()) {
            bool light = bg.lightness() >= 128;
            p.setColor(QPalette::Text, light ? QColor(0, 0, 0) : QColor(255, 255, 255));
            p.setColor(QPalette::Disabled, QPalette::Text, light ? QColor(110, 110, 110) : QColor(170, 170, 170));
        }
        t->setPalette(p);
        lv_grid_sync(t);
        return 1;
    }
    case 0x1024: { QPalette p = t->palette(); p.setColor(QPalette::Text, qcolor((long)(lv & 0xFFFFFF))); t->setPalette(p); t->setProperty("lvtext", true); lv_grid_sync(t); return 1; }   /* LVM_SETTEXTCOLOR */
    case 0x1030: case 0x1051: {                 /* LVM_SORTITEMS (lParam1, lParam2) / LVM_SORTITEMSEX (indices): the program's compare */
        vb_i64 proc = lv;
        if (!vb_callback_fn(proc)) return 0;
        std::vector<QTreeWidgetItem *> items;
        while (t->topLevelItemCount()) items.push_back(t->takeTopLevelItem(0));
        std::vector<int> idx(items.size());
        for (size_t i = 0; i < idx.size(); i++) idx[i] = (int)i;
        std::stable_sort(idx.begin(), idx.end(), [&](int a, int b) {
            vb_i32 args[3] = { msg == 0x1051 ? a : items[(size_t)a]->data(0, Qt::UserRole).toInt(), msg == 0x1051 ? b : items[(size_t)b]->data(0, Qt::UserRole).toInt(), (vb_i32)wp };
            return vb_callback(proc, 3, args) < 0;
        });
        for (int i : idx) t->addTopLevelItem(items[(size_t)i]);
        return 1;
    }
    case 0x1012: case 0x1039: {                 /* LVM_HITTEST / LVM_SUBITEMHITTEST: LVHITTESTINFO (pt, flags, iItem, iSubItem) */
        if (!lp) return -1;
        vb_i32 x, y; memcpy(&x, lp, 4); memcpy(&y, lp + 4, 4);
        if (QListView *g = lv_grid_shown(t)) {
            QModelIndex i = g->indexAt(g->viewport()->mapFrom(s, QPoint(x, y)));
            vb_i32 row = i.isValid() ? i.row() : -1, col = i.isValid() ? 0 : -1, fl = i.isValid() ? 0x6 : 1;
            memcpy(lp + 8, &fl, 4); memcpy(lp + 12, &row, 4); if (msg == 0x1039) memcpy(lp + 16, &col, 4);
            return row;
        }
        QTreeWidgetItem *it = t->itemAt(x, y - (t->header()->isVisible() ? t->header()->height() : 0));
        vb_i32 row = it ? t->indexOfTopLevelItem(it) : -1, col = it ? t->columnAt(x) : -1, fl = it ? 0x6 : 1;   /* LVHT_ONITEM / NOWHERE */
        memcpy(lp + 8, &fl, 4); memcpy(lp + 12, &row, 4); if (msg == 0x1039) memcpy(lp + 16, &col, 4);
        return row;
    }
    case 0x105F: case 0x1019: {                 /* LVM_GETCOLUMNW / A */
        if (!lp || wp < 0 || wp >= t->columnCount()) return 0;
        vb_i32 mask, ptext, cap; memcpy(&mask, lp, 4); memcpy(&ptext, lp + 12, 4); memcpy(&cap, lp + 16, 4);
        if (mask & 2) { vb_i32 cx = t->columnWidth((int)wp); memcpy(lp + 8, &cx, 4); }
        if (mask & 4) sys_ptext_out(ptext, cap, t->headerItem()->text((int)wp), msg == 0x105F);
        return 1;
    }
    case 0x1060: case 0x101A: {                 /* LVM_SETCOLUMNW / A */
        if (!lp || wp < 0 || wp >= t->columnCount()) return 0;
        vb_i32 mask, cx, ptext; memcpy(&mask, lp, 4); memcpy(&cx, lp + 8, 4); memcpy(&ptext, lp + 12, 4);
        if (mask & 2) t->setColumnWidth((int)wp, cx);
        if (mask & 4) t->headerItem()->setText((int)wp, sys_ptext(ptext, msg == 0x1060));
        return 1;
    }
    }
    return -2;
}
/* the texts of a row of owner data: LVN_GETDISPINFOA (-150) / W (-177), NMLVDISPINFO (NMHDR, LVITEM) - and of the cells
   a normal list gets from the program (comctl32: a text LPSTR_TEXTCALLBACK, an image I_IMAGECALLBACK, a subitem never
   set - its callback header): fafalone's ucShellBrowse gives the size, type, dates and the icons so (lv_cb_fill, after
   the items change, LVM_REDRAWITEMS / LVM_UPDATE) */
static void lv_cell(SysWnd *s, QTreeWidgetItem *it, int row, int col, vb_i32 mask)
{
    static vb_wchar wbuf[1024]; static char abuf[1024];
    unsigned char b[72]; memset(b, 0, sizeof b);
    vb_i32 ptr = s->nwide ? vb_varptr(wbuf, sizeof wbuf) : vb_varptr(abuf, sizeof abuf);
    if (s->nwide) wbuf[0] = 0; else abuf[0] = 0;
    vb_i32 lparam = it->data(0, Qt::UserRole).toInt();
    vb_i32 v[9] = { mask, row, col, 0, 0, (mask & 1) ? ptr : 0, (mask & 1) ? 1024 : 0, -1, lparam };   /* (lParam: as comctl32 gives it) */
    memcpy(b + 12, v, sizeof v);
    sys_notify(s, s->nwide ? -177 : -150, b, sizeof b);
    if (mask & 1) {
        vb_i32 rp; memcpy(&rp, b + 12 + 20, 4);   /* (the program may point pszText elsewhere) */
        it->setText(col, rp == -1 ? QString() : sys_ptext(rp ? rp : ptr, s->nwide));
    }
    if ((mask & 2) && col == 0) {
        vb_i32 im; memcpy(&im, b + 12 + 28, 4);
        if (im >= 0) { it->setData(0, Qt::UserRole + 1, im); it->setIcon(0, sys_icon(lv_iml(s), im)); }
    }
}
static void lv_dispinfo(SysWnd *s, int row)
{
    QTreeWidget *t = sys_tree(s);
    QTreeWidgetItem *it = t->topLevelItem(row);
    if (!it) return;
    for (int col = 0; col < std::max(1, t->columnCount()); col++) lv_cell(s, it, row, col, 1 | (col == 0 ? 2 : 0));
}
static void lv_cb_fill(SysWnd *s)
{
    QTreeWidget *t = sys_tree(s);
    if (!t || (s->style & 0x1000)) return;
    s->setProperty("lvcbpend", false);
    QPointer<SysWnd> sp(s);
    int cols = std::max(1, t->columnCount());
    for (int row = 0; sp && row < t->topLevelItemCount(); row++) {
        QTreeWidgetItem *it = t->topLevelItem(row);
        for (int col = 0; sp && it && col < cols; col++) {
            vb_i32 mask = 0;
            if (it->data(col, Qt::UserRole + 2).toBool() || (col > 0 && !it->data(col, Qt::UserRole + 3).toBool())) mask |= 1;
            if (col == 0 && it->data(0, Qt::UserRole + 5).toBool()) mask |= 2;
            if (mask) lv_cell(s, it, row, col, mask);
            if (sp) it = sys_tree(s)->topLevelItem(row);
        }
    }
}
static void lv_cb_schedule(SysWnd *s)
{
    if (!s || (s->style & 0x1000) || s->property("lvcbpend").toBool()) return;
    s->setProperty("lvcbpend", true);
    QPointer<SysWnd> sp(s);
    QTimer::singleShot(0, s, [sp]() { if (sp) lv_cb_fill(sp); });
}
/* SysHeader32 of a list view: HDITEM (mask, cxy, pszText, hbm, cchTextMax, fmt, lParam, iImage, iOrder) */
/* the lParam of each item of a list view's header (HDI_LPARAM: fafalone's ucShellBrowse keeps the index of the column's
   property there), in the order of the columns */
static QList<int> hd_lparams(QTreeWidget *t) { QList<int> l; for (const QVariant &v : t->property("hdlp").toList()) l << v.toInt(); while (l.size() < t->columnCount()) l << 0; return l; }
static void hd_set_lparams(QTreeWidget *t, const QList<int> &l) { QVariantList v; for (int x : l) v << x; t->setProperty("hdlp", v); }
static vb_i64 sys_header(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    QTreeWidget *t = sys_tree(s);
    if (!t) return -2;
    unsigned char *lp = sys_lp(lpa, 36);
    switch (msg) {
    case 0x1200: return t->columnCount();       /* HDM_GETITEMCOUNT */
    case 0x1203: case 0x120B: {                 /* HDM_GETITEMA / W */
        if (!lp || wp < 0 || wp >= t->columnCount()) return 0;
        vb_i32 mask, ptext, cap; memcpy(&mask, lp, 4); memcpy(&ptext, lp + 8, 4); memcpy(&cap, lp + 16, 4);
        if (mask & 1) { vb_i32 cx = t->columnWidth((int)wp); memcpy(lp + 4, &cx, 4); }
        if (mask & 2) sys_ptext_out(ptext, cap, t->headerItem()->text((int)wp), msg == 0x120B);
        if (mask & 4) {
            vb_i32 fmt = 0x4000;                /* HDF_STRING */
            if (t->header()->isSortIndicatorShown() && t->header()->sortIndicatorSection() == wp)
                fmt |= t->header()->sortIndicatorOrder() == Qt::AscendingOrder ? 0x400 : 0x200;
            memcpy(lp + 20, &fmt, 4);
        }
        if (mask & 8) { vb_i32 v = hd_lparams(t).value((int)wp); memcpy(lp + 24, &v, 4); }   /* HDI_LPARAM */
        return 1;
    }
    case 0x1204: case 0x120C: {                 /* HDM_SETITEMA / W: the sort arrows (HDF_SORTUP 0x400, HDF_SORTDOWN 0x200) */
        if (!lp || wp < 0 || wp >= t->columnCount()) return 0;
        vb_i32 mask, cx, ptext, fmt; memcpy(&mask, lp, 4); memcpy(&cx, lp + 4, 4); memcpy(&ptext, lp + 8, 4); memcpy(&fmt, lp + 20, 4);
        if (mask & 1) t->setColumnWidth((int)wp, cx);
        if (mask & 2) t->headerItem()->setText((int)wp, sys_ptext(ptext, msg == 0x120C));
        if (mask & 4) {
            if (fmt & 0x600) { t->header()->setSortIndicatorShown(true); t->header()->setSortIndicator((int)wp, (fmt & 0x400) ? Qt::AscendingOrder : Qt::DescendingOrder); }
            else if (t->header()->sortIndicatorSection() == wp) t->header()->setSortIndicatorShown(false);
        }
        if (mask & 8) { vb_i32 v; memcpy(&v, lp + 24, 4); QList<int> l = hd_lparams(t); l[(int)wp] = v; hd_set_lparams(t, l); }
        if (getenv("LBLV_DEBUG")) {
            fprintf(stderr, "HDM_SETITEM %d mask %x cx %d hdrhidden %d vis %d:", (int)wp, mask, cx, t->isHeaderHidden(), t->isVisible());
            for (int i = 0; i < t->columnCount(); i++) fprintf(stderr, " [%s w%d h%d s%d]", qPrintable(t->headerItem()->text(i)), t->columnWidth(i), t->isColumnHidden(i), t->header()->sectionSize(i));
            fprintf(stderr, " hdr %dx%d at %d,%d\n", t->header()->width(), t->header()->height(), t->header()->x(), t->header()->y());
        }
        return 1;
    }
    }
    return -2;
}

/* ---------------------------------------------------------------- SysTreeView32 (a QTreeWidget). HTREEITEM: a number
 * of the runtime for each item. TVITEM: mask, hItem, state, stateMask, pszText, cchTextMax, iImage, iSelectedImage,
 * cChildren, lParam; TVINSERTSTRUCT: hParent, hInsertAfter, the item */
static std::map<vb_i32, QTreeWidgetItem *> tv_items;
static vb_i32 tv_next = 0x00700010;
static QTreeWidgetItem *tv_item(vb_i32 h) { auto it = tv_items.find(h); return it == tv_items.end() ? nullptr : it->second; }
static vb_i32 tv_handle(QTreeWidgetItem *it) { return it ? it->data(0, Qt::UserRole + 4).toInt() : 0; }
static void tv_forget(QTreeWidgetItem *it)
{
    if (!it) return;
    for (int i = 0; i < it->childCount(); i++) tv_forget(it->child(i));
    tv_items.erase(tv_handle(it));
}
static void tv_set(SysWnd *s, QTreeWidgetItem *it, const unsigned char *tv, bool wide)
{
    vb_i32 mask, state, smask, ptext, image, simage, children, lparam;
    memcpy(&mask, tv, 4); memcpy(&state, tv + 8, 4); memcpy(&smask, tv + 12, 4); memcpy(&ptext, tv + 16, 4);
    memcpy(&image, tv + 24, 4); memcpy(&simage, tv + 28, 4); memcpy(&children, tv + 32, 4); memcpy(&lparam, tv + 36, 4);
    if (mask & 1) { if (ptext == -1) it->setData(0, Qt::UserRole + 5, true); else it->setText(0, sys_ptext(ptext, wide)); }
    if (mask & 2) { it->setData(0, Qt::UserRole + 1, image); it->setIcon(0, sys_icon(s->iml[0], image)); }
    if (mask & 0x20) it->setData(0, Qt::UserRole + 6, simage);
    if (mask & 4) it->setData(0, Qt::UserRole, lparam);
    if (mask & 0x40) it->setChildIndicatorPolicy(children ? QTreeWidgetItem::ShowIndicator : QTreeWidgetItem::DontShowIndicatorWhenChildless);
    if (mask & 8) {
        s->quiet = true;
        if (smask & 0x10) { QFont f = it->font(0); f.setBold(state & 0x10); it->setFont(0, f); }
        if (smask & 0x20) it->setExpanded(state & 0x20);
        if ((smask & 2) && (state & 2)) sys_tree(s)->setCurrentItem(it);
        if (smask & 0xF000) it->setCheckState(0, ((state >> 12) & 0xF) == 2 ? Qt::Checked : Qt::Unchecked);
        s->quiet = false;
    }
}
static void tv_get(SysWnd *s, QTreeWidgetItem *it, unsigned char *tv, bool wide)
{
    vb_i32 mask, ptext, cap; memcpy(&mask, tv, 4); memcpy(&ptext, tv + 16, 4); memcpy(&cap, tv + 20, 4);
    if (mask & 1) sys_ptext_out(ptext, cap, it->text(0), wide);
    if (mask & 2) { vb_i32 v = it->data(0, Qt::UserRole + 1).toInt(); memcpy(tv + 24, &v, 4); }
    if (mask & 0x20) { vb_i32 v = it->data(0, Qt::UserRole + 6).toInt(); memcpy(tv + 28, &v, 4); }
    if (mask & 4) { vb_i32 v = it->data(0, Qt::UserRole).toInt(); memcpy(tv + 36, &v, 4); }
    if (mask & 0x40) { vb_i32 v = it->childCount() ? 1 : it->childIndicatorPolicy() == QTreeWidgetItem::ShowIndicator ? 1 : 0; memcpy(tv + 32, &v, 4); }
    if (mask & 8) {
        vb_i32 st = (sys_tree(s)->currentItem() == it ? 2 : 0) | (it->isExpanded() ? 0x20 : 0) | (it->font(0).bold() ? 0x10 : 0);
        memcpy(tv + 8, &st, 4);
    }
}
static void tv_fill(unsigned char *dst, QTreeWidgetItem *it)   /* a TVITEM of a notification */
{
    memset(dst, 0, 40);
    if (!it) return;
    vb_i32 v[10] = { 0x6F, tv_handle(it), (it->isExpanded() ? 0x20 : 0) | (it->isSelected() ? 2 : 0), 0xFF, 0, 0,
                     it->data(0, Qt::UserRole + 1).toInt(), it->data(0, Qt::UserRole + 6).toInt(), it->childCount() ? 1 : 0,
                     it->data(0, Qt::UserRole).toInt() };
    memcpy(dst, v, 40);
}
static vb_i64 tv_notify(SysWnd *s, int code_a, int code_w, vb_i32 action, QTreeWidgetItem *olditem, QTreeWidgetItem *newitem)
{
    unsigned char b[104]; memset(b, 0, sizeof b);
    memcpy(b + 12, &action, 4);
    tv_fill(b + 16, olditem); tv_fill(b + 56, newitem);
    return sys_notify(s, s->nwide ? code_w : code_a, b, sizeof b);
}
static vb_i64 sys_treeview(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    QTreeWidget *t = sys_tree(s);
    if (!t) return -2;
    unsigned char *lp = sys_lp(lpa, 48);
    vb_i64 lv = lpa ? A(lpa) : 0;
    bool wide = false;
    switch (msg) {
    case 0x1132: wide = true; [[fallthrough]];
    case 0x1100: {                              /* TVM_INSERTITEMA / W */
        if (!lp) return 0;
        vb_i32 hp, after; memcpy(&hp, lp, 4); memcpy(&after, lp + 4, 4);
        QTreeWidgetItem *parent = (hp == 0 || hp == (vb_i32)0xFFFF0000) ? nullptr : tv_item(hp);
        if (hp && hp != (vb_i32)0xFFFF0000 && !parent) return 0;
        auto *it = new QTreeWidgetItem();
        vb_i32 h = tv_next; tv_next += 4;
        it->setData(0, Qt::UserRole + 4, h);
        tv_items[h] = it;
        int cnt = parent ? parent->childCount() : t->topLevelItemCount(), at = cnt;
        if (after == (vb_i32)0xFFFF0001) at = 0;                     /* TVI_FIRST */
        else if (after && after != (vb_i32)0xFFFF0002 && after != (vb_i32)0xFFFF0003) {
            QTreeWidgetItem *a = tv_item(after);
            int k = a ? (parent ? parent->indexOfChild(a) : t->indexOfTopLevelItem(a)) : -1;
            if (k >= 0) at = k + 1;
        }
        s->quiet = true;
        if (parent) parent->insertChild(at, it); else t->insertTopLevelItem(at, it);
        tv_set(s, it, lp + 8, wide);
        if (after == (vb_i32)0xFFFF0003) { if (parent) parent->sortChildren(0, Qt::AscendingOrder); else t->sortItems(0, Qt::AscendingOrder); }   /* TVI_SORT */
        s->quiet = false;
        return h;
    }
    case 0x1101: {                              /* TVM_DELETEITEM (TVI_ROOT / 0: all) */
        s->quiet = true;
        if (!lv || lv == (vb_i32)0xFFFF0000) { for (int i = 0; i < t->topLevelItemCount(); i++) tv_forget(t->topLevelItem(i)); t->clear(); }
        else if (QTreeWidgetItem *it = tv_item((vb_i32)lv)) { tv_forget(it); delete it; }
        s->quiet = false;
        return 1;
    }
    case 0x1102: {                              /* TVM_EXPAND (TVE_COLLAPSE 1, TVE_EXPAND 2, TVE_TOGGLE 3) */
        QTreeWidgetItem *it = tv_item((vb_i32)lv);
        if (!it) return 0;
        int how = (int)(wp & 3);
        bool to = how == 2 ? true : how == 1 ? false : !it->isExpanded();
        if (to == it->isExpanded() || (!it->childCount() && it->childIndicatorPolicy() != QTreeWidgetItem::ShowIndicator)) return to == it->isExpanded();
        if (tv_notify(s, -405, -454, to ? 2 : 1, nullptr, it)) return 0;   /* TVN_ITEMEXPANDING (TRUE: not) */
        s->quiet = true;
        it->setExpanded(to);
        s->quiet = false;
        tv_notify(s, -406, -455, to ? 2 : 1, nullptr, it);   /* TVN_ITEMEXPANDED */
        return 1;
    }
    case 0x1105: { int n = 0; QTreeWidgetItemIterator i(t); while (*i) { n++; ++i; } return n; }   /* TVM_GETCOUNT */
    case 0x1109: {                              /* TVM_SETIMAGELIST (TVSIL_NORMAL 0, TVSIL_STATE 2) */
        int k = wp == 2 ? 2 : 0;
        vb_i32 old = s->iml[k]; s->iml[k] = (vb_i32)lv;
        if (k == 0) {
            if (ImgList *l = iml_of((vb_i32)lv)) t->setIconSize(QSize(l->cx, l->cy));
            QTreeWidgetItemIterator i(t);
            while (*i) { if ((*i)->data(0, Qt::UserRole + 1).isValid()) (*i)->setIcon(0, sys_icon(s->iml[0], (*i)->data(0, Qt::UserRole + 1).toInt())); ++i; }
        }
        return old;
    }
    case 0x1108: return wp == 2 ? s->iml[2] : s->iml[0];   /* TVM_GETIMAGELIST */
    case 0x110A: {                              /* TVM_GETNEXTITEM */
        QTreeWidgetItem *it = tv_item((vb_i32)lv), *r = nullptr;
        switch ((int)wp) {
        case 0: r = t->topLevelItem(0); break;                         /* TVGN_ROOT */
        case 1: if (it) { QTreeWidgetItem *p = it->parent(); int k = p ? p->indexOfChild(it) : t->indexOfTopLevelItem(it); r = p ? p->child(k + 1) : t->topLevelItem(k + 1); } break;
        case 2: if (it) { QTreeWidgetItem *p = it->parent(); int k = p ? p->indexOfChild(it) : t->indexOfTopLevelItem(it); r = k > 0 ? (p ? p->child(k - 1) : t->topLevelItem(k - 1)) : nullptr; } break;
        case 3: r = it ? it->parent() : nullptr; break;                /* TVGN_PARENT */
        case 4: r = it ? it->child(0) : (lv == 0 || lv == (vb_i32)0xFFFF0000 ? t->topLevelItem(0) : nullptr); break;   /* TVGN_CHILD */
        case 5: r = t->itemAt(1, 1); break;                            /* TVGN_FIRSTVISIBLE */
        case 6: r = it ? t->itemBelow(it) : nullptr; break;            /* TVGN_NEXTVISIBLE */
        case 7: r = it ? t->itemAbove(it) : nullptr; break;            /* TVGN_PREVIOUSVISIBLE */
        case 8: r = nullptr; break;                                    /* TVGN_DROPHILITE */
        case 9: r = t->currentItem(); break;                           /* TVGN_CARET */
        }
        return tv_handle(r);
    }
    case 0x110B: {                              /* TVM_SELECTITEM (TVGN_CARET 9) */
        QTreeWidgetItem *it = tv_item((vb_i32)lv), *old = t->currentItem();
        if ((wp & 0xFF) == 9 && it != old) {   /* TVN_SELCHANGING (TRUE: not), TVN_SELCHANGED; TVC_UNKNOWN */
            if (tv_notify(s, -401, -450, 0, old, it)) return 0;
            s->quiet = true; t->setCurrentItem(it); s->quiet = false;
            if (it) t->scrollToItem(it);
            tv_notify(s, -402, -451, 0, old, it);
        }
        return 1;
    }
    case 0x113E: wide = true; [[fallthrough]];
    case 0x110C: {                              /* TVM_GETITEMA / W */
        if (!lp) return 0;
        vb_i32 h; memcpy(&h, lp + 4, 4);
        QTreeWidgetItem *it = tv_item(h);
        if (!it) return 0;
        tv_get(s, it, lp, wide);
        return 1;
    }
    case 0x113F: wide = true; [[fallthrough]];
    case 0x110D: {                              /* TVM_SETITEMA / W */
        if (!lp) return 0;
        vb_i32 h; memcpy(&h, lp + 4, 4);
        QTreeWidgetItem *it = tv_item(h);
        if (!it) return 0;
        tv_set(s, it, lp, wide);
        return 1;
    }
    case 0x1127: {                              /* TVM_GETITEMSTATE */
        QTreeWidgetItem *it = tv_item((vb_i32)wp);
        if (!it) return 0;
        vb_i32 st = (t->currentItem() == it ? 2 : 0) | (it->isExpanded() ? 0x20 : 0) | (it->font(0).bold() ? 0x10 : 0);
        return st & (vb_i32)lv;
    }
    case 0x1104: {                              /* TVM_GETITEMRECT (lp: RECT, the item's handle first) */
        if (!lp) return 0;
        vb_i32 h; memcpy(&h, lp, 4);
        QTreeWidgetItem *it = tv_item(h);
        if (!it) return 0;
        QRect r = t->visualItemRect(it);
        if (r.isNull()) return 0;
        vb_i32 v[4] = { r.left(), r.top(), r.right() + 1, r.bottom() + 1 };
        memcpy(lp, v, 16);
        return 1;
    }
    case 0x1111: {                              /* TVM_HITTEST: TVHITTESTINFO (pt, flags, hItem) */
        if (!lp) return 0;
        vb_i32 x, y; memcpy(&x, lp, 4); memcpy(&y, lp + 4, 4);
        QTreeWidgetItem *it = t->itemAt(x, y);
        vb_i32 fl = it ? 0x46 : 1, h = tv_handle(it);
        memcpy(lp + 8, &fl, 4); memcpy(lp + 12, &h, 4);
        return h;
    }
    case 0x1114: {                              /* TVM_ENSUREVISIBLE (again once Qt has laid out what was expanded since) */
        QTreeWidgetItem *it = tv_item((vb_i32)lv);
        if (!it) return 0;
        t->scrollToItem(it);
        QPointer<QTreeWidget> tp(t); vb_i32 hi = (vb_i32)lv;
        QTimer::singleShot(0, t, [tp, hi]() { if (tp) if (QTreeWidgetItem *i = tv_item(hi)) tp->scrollToItem(i); });
        return 1;
    }
    case 0x1113: { QTreeWidgetItem *it = tv_item((vb_i32)lv); if (it) it->sortChildren(0, Qt::AscendingOrder); else t->sortItems(0, Qt::AscendingOrder); return 1; }   /* TVM_SORTCHILDREN */
    case 0x111D: { QPalette p = t->palette(); p.setColor(QPalette::Base, qcolor((long)(lv & 0xFFFFFF))); t->setPalette(p); return -1; }   /* TVM_SETBKCOLOR */
    case 0x112C: return 1;                      /* TVM_SETEXTENDEDSTYLE */
    case 0x1106: return t->indentation();       /* TVM_GETINDENT */
    case 0x1107: t->setIndentation((int)wp); return 1;   /* TVM_SETINDENT */
    }
    return -2;
}

/* ---------------------------------------------------------------- ComboBoxEx32: COMBOBOXEXITEM (mask, iItem, pszText,
 * cchTextMax, iImage, iSelectedImage, iOverlay, iIndent, lParam) */
static vb_i64 sys_comboex(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    auto *cb = qobject_cast<QComboBox *>(s->in);
    if (!cb) return -2;
    unsigned char *lp = sys_lp(lpa, 36);
    vb_i64 lv = lpa ? A(lpa) : 0;
    switch (msg) {
    case 0x401: case 0x40B: case 0x405: case 0x40C: {   /* CBEM_INSERTITEMA / W, CBEM_SETITEMA / W */
        if (!lp) return -1;
        bool wide = msg == 0x40B || msg == 0x40C, ins = msg == 0x401 || msg == 0x40B;
        vb_i32 mask, item, ptext, image, indent, lparam;
        memcpy(&mask, lp, 4); memcpy(&item, lp + 4, 4); memcpy(&ptext, lp + 8, 4); memcpy(&image, lp + 16, 4);
        memcpy(&indent, lp + 28, 4); memcpy(&lparam, lp + 32, 4);
        int n = cb->count();
        if (ins) { if (item < 0 || item > n) item = n; s->quiet = true; cb->insertItem(item, QString()); s->quiet = false; }
        else if (item < 0 || item >= n) return 0;
        QString pre = (mask & 0x10) ? QString(indent * 2, ' ') : QString();
        if (mask & 1) cb->setItemText(item, pre + sys_ptext(ptext, wide));
        if (mask & 2) { cb->setItemData(item, image, Qt::UserRole + 1); cb->setItemIcon(item, sys_icon(s->iml[0], image)); }
        if (mask & 0x20) s->data[item] = lparam;
        return ins ? item : 1;
    }
    case 0x404: case 0x40D: {                   /* CBEM_GETITEMA / W */
        if (!lp) return 0;
        vb_i32 mask, item, ptext, cap; memcpy(&mask, lp, 4); memcpy(&item, lp + 4, 4); memcpy(&ptext, lp + 8, 4); memcpy(&cap, lp + 12, 4);
        if (item == -1) item = cb->currentIndex();
        if (item < 0 || item >= cb->count()) return 0;
        if (mask & 1) sys_ptext_out(ptext, cap, cb->itemText(item).trimmed(), msg == 0x40D);
        if (mask & 2) { vb_i32 v = cb->itemData(item, Qt::UserRole + 1).toInt(); memcpy(lp + 16, &v, 4); }
        if (mask & 0x20) { vb_i32 v = s->data.count(item) ? s->data[item] : 0; memcpy(lp + 32, &v, 4); }
        return 1;
    }
    case 0x402: {                               /* CBEM_SETIMAGELIST */
        vb_i32 old = s->iml[0]; s->iml[0] = (vb_i32)lv;
        if (ImgList *l = iml_of((vb_i32)lv)) cb->setIconSize(QSize(l->cx, l->cy));
        for (int i = 0; i < cb->count(); i++) if (cb->itemData(i, Qt::UserRole + 1).isValid()) cb->setItemIcon(i, sys_icon(s->iml[0], cb->itemData(i, Qt::UserRole + 1).toInt()));
        return old;
    }
    case 0x403: return s->iml[0];               /* CBEM_GETIMAGELIST */
    /* CBEM_GETCOMBOCONTROL / CBEM_GETEDITCONTROL: windows of their own, as comctl32's children (fafalone's
       ucShellBrowse subclasses the combo and its edit: the same handle twice was "Window handle is already
       subclassed"); no edit for CBS_DROPDOWNLIST */
    case 0x406: return hwnd_of(cb);
    case 0x407: return cb->lineEdit() ? hwnd_of(cb->lineEdit()) : 0;
    case 0x408: case 0x40E: return 0;           /* CBEM_SETEXSTYLE, CBEM_SETEXTENDEDSTYLE */
    }
    return sys_combo(s, msg, wp, lpa);
}

/* ---------------------------------------------------------------- SysDateTimePick32, SysMonthCal32: SYSTEMTIME */
static void st_put(unsigned char *p, const QDateTime &d)
{
    vb_u16 v[8] = { (vb_u16)d.date().year(), (vb_u16)d.date().month(), (vb_u16)(d.date().dayOfWeek() % 7), (vb_u16)d.date().day(),
                    (vb_u16)d.time().hour(), (vb_u16)d.time().minute(), (vb_u16)d.time().second(), (vb_u16)d.time().msec() };
    memcpy(p, v, 16);
}
static QDateTime st_get(const unsigned char *p)
{
    vb_u16 v[8]; memcpy(v, p, 16);
    return QDateTime(QDate(v[0], v[1], v[3]), QTime(v[4], v[5], v[6], v[7]));
}
static QString dt_format(QString f)            /* the format of Windows (tt: AM/PM) as Qt's */
{
    f.replace("tt", "AP"); f.replace(QRegularExpression("(?<![A])t(?![P])"), "A");
    return f;
}
static vb_i64 sys_datetime(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    unsigned char *lp = sys_lp(lpa, 16);
    if (auto *de = qobject_cast<QDateTimeEdit *>(s->in)) {
        switch (msg) {
        case 0x1001: if (lp) st_put(lp, de->dateTime()); return 0;   /* DTM_GETSYSTEMTIME: GDT_VALID */
        case 0x1002: if (lp && wp == 0) { s->quiet = true; de->setDateTime(st_get(lp)); s->quiet = false; } return 1;   /* DTM_SETSYSTEMTIME */
        case 0x1005: de->setDisplayFormat(dt_format(sys_lptext(lpa))); return 1;   /* DTM_SETFORMATA */
        case 0x1032: de->setDisplayFormat(dt_format(lpa && (lpa->kind == VBD_INT || lpa->kind == VBD_PTR) ? wstr_arg(lpa) : sys_lptext(lpa))); return 1;   /* DTM_SETFORMATW */
        case 0x1004: {                          /* DTM_SETRANGE (GDTR_MIN 1, GDTR_MAX 2; two SYSTEMTIMEs) */
            unsigned char *r = sys_lp(lpa, 32);
            if (!r) return 0;
            if (wp & 1) de->setMinimumDateTime(st_get(r));
            if (wp & 2) de->setMaximumDateTime(st_get(r + 16));
            return 1;
        }
        }
    }
    if (auto *mc = qobject_cast<QCalendarWidget *>(s->in)) {
        switch (msg) {
        case 0x1001: if (lp) st_put(lp, QDateTime(mc->selectedDate(), QTime(0, 0))); return 1;   /* MCM_GETCURSEL */
        case 0x1002: if (lp) { s->quiet = true; mc->setSelectedDate(st_get(lp).date()); s->quiet = false; } return 1;   /* MCM_SETCURSEL */
        case 0x100A: if (lp) st_put(lp, QDateTime(QDate::currentDate(), QTime(0, 0))); return 1;   /* MCM_GETTODAY */
        }
    }
    return -2;
}

/* ---------------------------------------------------------------- the text of a window of these classes */
static bool sys_text(SysWnd *s, QString *out)
{
    if (auto *le = qobject_cast<QLineEdit *>(s->in)) { *out = le->text(); return true; }
    if (auto *pe = qobject_cast<QPlainTextEdit *>(s->in)) { *out = pe->toPlainText(); return true; }
    if (auto *ab = qobject_cast<QAbstractButton *>(s->in)) { *out = ab->text(); return true; }
    if (auto *gb = qobject_cast<QGroupBox *>(s->in)) { *out = gb->title(); return true; }
    if (auto *lb = qobject_cast<QLabel *>(s->in)) { *out = s->windowTitle(); (void)lb; return true; }
    if (auto *cb = qobject_cast<QComboBox *>(s->in)) { *out = cb->currentText().trimmed(); return true; }
    *out = s->windowTitle();
    return true;
}
static void sys_settext(SysWnd *s, const QString &v)
{
    s->setWindowTitle(v);
    if (auto *le = qobject_cast<QLineEdit *>(s->in)) { s->quiet = true; le->setText(v); s->quiet = false; sys_command(s, 0x400); sys_command(s, 0x300); }
    else if (auto *pe = qobject_cast<QPlainTextEdit *>(s->in)) { s->quiet = true; pe->setPlainText(QString(v).replace("\r\n", "\n")); s->quiet = false; }
    else if (auto *ab = qobject_cast<QAbstractButton *>(s->in)) ab->setText(QString(v).replace('&', "&"));
    else if (auto *gb = qobject_cast<QGroupBox *>(s->in)) gb->setTitle(v);
    else if (auto *lb = qobject_cast<QLabel *>(s->in)) lb->setText(s->cls == "syslink" ? syslink_html(v) : v);
    else if (auto *cb = qobject_cast<QComboBox *>(s->in)) { if (cb->isEditable()) cb->setEditText(v); }
}

/* ---------------------------------------------------------------- the messages of a window of these classes;
 * -2: not one of its own (send_message's general ones then) */
static vb_i64 sys_msg(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    switch (msg) {
    case 0x0C: sys_settext(s, sys_lptext(lpa)); return 1;   /* WM_SETTEXT */
    case 0x0D: { QString t; sys_text(s, &t); return lpa ? put_astr(lpa, wp, t) : 0; }   /* WM_GETTEXT */
    case 0x0E: { QString t; sys_text(s, &t); return t.size(); }   /* WM_GETTEXTLENGTH */
    case 0x30: {                                /* WM_SETFONT */
        s->font = (vb_i32)wp;
        if (GdiObj *f = gdi_of((vb_i32)wp)) if (f->type == 5) { s->setFont(f->font); if (s->in) s->in->setFont(f->font); }
        return 0;
    }
    case 0x31: return s->font;                  /* WM_GETFONT */
    case 0x55:                                  /* WM_NOTIFYFORMAT: NFR_UNICODE / NFR_ANSI (NF_REQUERY 4: the parent asked again) */
        if (lpa && A(lpa) == 4) sys_notifyformat(s);
        return s->nwide ? 2 : 1;
    case 0x2005: { bool o = s->nwide; s->nwide = wp != 0; return o; }   /* CCM_SETUNICODEFORMAT (TVM_ / LVM_SETUNICODEFORMAT) */
    case 0x2006: return s->nwide;               /* CCM_GETUNICODEFORMAT */
    }
    const QString &c = s->cls;
    if (c == "button") return sys_button(s, msg, wp, lpa);
    if (c == "edit") return sys_edit(s, msg, wp, lpa);
    if (c == "combobox") return sys_combo(s, msg, wp, lpa);
    if (c == "listbox") return sys_list(s, msg, wp, lpa);
    if (c == "msctls_progress32") return sys_progress(s, msg, wp, lpa);
    if (c == "msctls_trackbar32") return sys_trackbar(s, msg, wp, lpa);
    if (c == "msctls_updown32") return sys_updown(s, msg, wp, lpa);
    if (c == "msctls_statusbar32") return sys_statusbar(s, msg, wp, lpa);
    if (c == "syslistview32") return sys_listview(s, msg, wp, lpa);
    if (c == "systreeview32") return sys_treeview(s, msg, wp, lpa);
    if (c == "comboboxex32") return sys_comboex(s, msg, wp, lpa);
    if (c == "sysdatetimepick32" || c == "sysmonthcal32") return sys_datetime(s, msg, wp, lpa);
    return -2;
}
/* send_message (winapi_gui.inc) of a window of these classes, or of the header of a list view */
static bool td_send(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa, vb_i64 *r);
static bool sys_send(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa, vb_i64 *r)
{
    if (td_send(h, msg, wp, lpa, r)) return true;
    if (syswnds.empty()) return false;
    auto hh = sys_headers.find(h);
    if (hh != sys_headers.end()) { vb_i64 v = sys_header(hh->second, msg, wp, lpa); if (v != -2) { *r = v; return true; } return false; }
    SysWnd *s = syswnd(h);
    if (!s) {                                   /* the combo box / edit inside a ComboBoxEx32 (CBEM_GETCOMBOCONTROL ...) */
        QWidget *w = widget_of_hwnd(h);
        if (!w) return false;
        auto *le = qobject_cast<QLineEdit *>(w);
        SysWnd *own = nullptr;
        for (QWidget *p = w->parentWidget(); p && !own; p = p->parentWidget()) own = dynamic_cast<SysWnd *>(p);
        if (!own || !syswnds.count(own->h) || own->cls != "comboboxex32") return false;
        if (le) {
            switch (msg) {
            case 0xCF: le->setReadOnly(wp != 0); *r = 1; return true;   /* EM_SETREADONLY */
            case 0xC5: le->setMaxLength(wp > 0 && wp < 32767 ? (int)wp : 32767); *r = 0; return true;   /* EM_LIMITTEXT */
            case 0xB1: {                        /* EM_SETSEL */
                vb_i64 lp = lpa ? A(lpa) : 0;
                if (wp == -1) le->deselect(); else le->setSelection((int)wp, (int)((lp < 0 ? le->text().size() : lp) - wp));
                *r = 1; return true;
            }
            }
            return false;
        }
        s = own;                                /* the combo box: the messages of CB_ ... go to the ComboBoxEx */
        if (msg < 0x140 || msg > 0x16F) return false;
    }
    vb_i64 v = sys_msg(s, msg, wp, lpa);
    if (v == -2) return false;
    *r = v;
    return true;
}

/* ---------------------------------------------------------------- CreateWindowEx of these classes */
static vb_i32 sys_create(const QString &cname, bool wide, vb_i32 exstyle, const QString &title, vb_i32 style, int x, int y,
                         int cx, int cy, vb_i32 parent, vb_i32 id)
{
    QString c = cname.toLower();
    static const char *const known[] = { "button", "edit", "static", "combobox", "listbox", "msctls_progress32",
        "msctls_trackbar32", "msctls_updown32", "msctls_statusbar32", "syslink", "syslistview32", "systreeview32",
        "comboboxex32", "sysdatetimepick32", "sysmonthcal32", 0 };
    bool ok = false;
    for (int i = 0; known[i]; i++) if (c == known[i]) ok = true;
    if (!ok) return 0;
    ensure_app();
    QWidget *pw = parent ? widget_of_hwnd(parent) : nullptr;
    bool child = (style & 0x40000000) && pw;
    auto *s = new SysWnd(child ? sys_client(pw) : nullptr);
    s->cls = c; s->wide = wide; s->style = style; s->exstyle = exstyle; s->id = child ? id : 0; s->parent_h = pw ? parent : 0;
    s->setWindowTitle(title);
    QWidget *in = nullptr;
    QPointer<SysWnd> sp(s);
    if (c == "button") {
        int bs = style & 0xF;
        if (bs == 7) in = new QGroupBox(title, s);
        else if (bs == 2 || bs == 3 || bs == 5 || bs == 6) { auto *b = new QCheckBox(title, s); b->setTristate(bs == 5 || bs == 6); in = b; }
        else if (bs == 4 || bs == 9) { auto *b = new QRadioButton(title, s); b->setAutoExclusive(bs == 9); in = b; }
        else { auto *b = new QPushButton(title, s); b->setDefault(bs == 1); in = b; }
        if (auto *ab = qobject_cast<QAbstractButton *>(in))
            QObject::connect(ab, &QAbstractButton::clicked, s, [sp]() { if (sp) sys_command(sp, 0); });   /* BN_CLICKED */
    } else if (c == "edit") {
        if (style & 4) {                        /* ES_MULTILINE */
            auto *e = new QPlainTextEdit(s); e->setPlainText(title); e->setReadOnly(style & 0x800);
            QObject::connect(e, &QPlainTextEdit::textChanged, s, [sp]() { if (sp) { sys_command(sp, 0x400); sys_command(sp, 0x300); } });   /* EN_UPDATE, EN_CHANGE */
            in = e;
        } else {
            auto *e = new QLineEdit(title, s); e->setReadOnly(style & 0x800);
            if (style & 0x20) e->setEchoMode(QLineEdit::Password);
            if (style & 0x2000) e->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]*"), e));
            if (style & 2) e->setAlignment(Qt::AlignRight); else if (style & 1) e->setAlignment(Qt::AlignHCenter);
            QObject::connect(e, &QLineEdit::textChanged, s, [sp]() { if (sp) { sys_command(sp, 0x400); sys_command(sp, 0x300); } });
            in = e;
        }
    } else if (c == "static" || c == "syslink") {
        auto *l = new QLabel(s);
        if (c == "syslink") {
            l->setText(syslink_html(title));
            l->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
            QObject::connect(l, &QLabel::linkActivated, s, [sp](const QString &href) {
                if (!sp) return;
                static unsigned char b[12 + 16 + 96 + 4168];
                memset(b, 0, sizeof b);
                vb_i32 v[4] = { 3, 0, 0, 0 };   /* LIF_ITEMINDEX | LIF_STATE */
                memcpy(b + 12, v, 16);
                wstr_put((vb_wchar *)(b + 28 + 96), 2084, href == "#" ? QString() : href);
                sys_notify(sp, -2, b, sizeof b);   /* NM_CLICK */
            });
        } else {
            l->setText(title);
            int ss = style & 0x1F;
            l->setAlignment(ss == 1 ? Qt::AlignHCenter | Qt::AlignTop : ss == 2 ? Qt::AlignRight | Qt::AlignTop : Qt::AlignLeft | Qt::AlignTop);
            if (style & 0x1000) l->setFrameStyle(QFrame::Panel | QFrame::Sunken);   /* SS_SUNKEN */
            l->setWordWrap(ss == 0);
        }
        in = l;
    } else if (c == "combobox" || c == "comboboxex32") {
        auto *cb = new QComboBox(s);
        cb->setEditable((style & 3) == 2 || (style & 3) == 1);   /* CBS_DROPDOWN, CBS_SIMPLE */
        QObject::connect(cb, QOverload<int>::of(&QComboBox::currentIndexChanged), s, [sp](int) { if (sp) sys_command(sp, 1); });   /* CBN_SELCHANGE */
        if (cb->isEditable()) QObject::connect(cb, &QComboBox::editTextChanged, s, [sp](const QString &) { if (sp) sys_command(sp, 5); });   /* CBN_EDITCHANGE */
        in = cb;
        if (cy > 30) cy = std::max(22, std::min(cy, 26));   /* (the height of Windows includes the list) */
    } else if (c == "listbox") {
        auto *lw = new QListWidget(s);
        if (style & 0x800) lw->setSelectionMode(QAbstractItemView::ExtendedSelection);   /* LBS_EXTENDEDSEL */
        else if (style & 8) lw->setSelectionMode(QAbstractItemView::MultiSelection);     /* LBS_MULTIPLESEL */
        if (style & 2) lw->setSortingEnabled(true);   /* LBS_SORT */
        QObject::connect(lw, &QListWidget::itemSelectionChanged, s, [sp]() { if (sp) sys_command(sp, 1); });   /* LBN_SELCHANGE */
        QObject::connect(lw, &QListWidget::itemDoubleClicked, s, [sp](QListWidgetItem *) { if (sp) sys_command(sp, 2); });   /* LBN_DBLCLK */
        in = lw;
    } else if (c == "msctls_progress32") {
        auto *pb = new QProgressBar(s); pb->setRange(0, 100); pb->setValue(0); pb->setTextVisible(false);
        if (style & 4) pb->setOrientation(Qt::Vertical);   /* PBS_VERTICAL */
        if (style & 8) pb->setRange(0, 0);                 /* PBS_MARQUEE */
        in = pb;
    } else if (c == "msctls_trackbar32") {
        auto *sl = new QSlider((style & 2) ? Qt::Vertical : Qt::Horizontal, s); sl->setRange(0, 100);
        QObject::connect(sl, &QSlider::valueChanged, s, [sp](int v) {
            if (!sp || sp->quiet) return;
            sys_to_parent(sp, (sp->style & 2) ? 0x115 : 0x114, (vb_i64)(vb_u32)(5 | ((vb_u32)v << 16)), sp->h);   /* WM_H/VSCROLL, TB_THUMBTRACK */
            sys_to_parent(sp, (sp->style & 2) ? 0x115 : 0x114, 8, sp->h);   /* TB_ENDTRACK */
        });
        in = sl;
    } else if (c == "msctls_updown32") {
        auto *sp2 = new QSpinBox(s); sp2->setRange(0, 100); sp2->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        QObject::connect(sp2, QOverload<int>::of(&QSpinBox::valueChanged), s, [sp](int v) {
            if (!sp || sp->quiet) return;
            if (sp->buddy) { QWidget *b = widget_of_hwnd(sp->buddy); if (auto *bs = syswnd(sp->buddy)) sys_settext(bs, QString::number(v)); (void)b; }
            sys_to_parent(sp, 0x115, (vb_i64)(vb_u32)(4 | ((vb_u32)v << 16)), sp->h);   /* WM_VSCROLL, SB_THUMBPOSITION */
        });
        in = sp2;
    } else if (c == "msctls_statusbar32") {
        auto *bar = new QWidget(s);
        auto *l = new QLabel(title, bar); l->setFrameShape(QFrame::Panel); l->setFrameShadow(QFrame::Sunken);
        in = bar;
        if (child) {                            /* at the bottom of its parent, its whole width, as Windows puts it */
            QWidget *cl = sys_client(pw);
            cy = 22; x = 0; cx = cl->width(); y = cl->height() - cy;
            struct Dock : QObject {
                QPointer<SysWnd> s; explicit Dock(SysWnd *w) : QObject(w), s(w) {}
                bool eventFilter(QObject *o, QEvent *e) override
                {
                    if (e->type() == QEvent::Resize && s) { auto *w = static_cast<QWidget *>(o); s->setGeometry(0, w->height() - 22, w->width(), 22); sys_statusbar_layout(s); }
                    return false;
                }
            };
            cl->installEventFilter(new Dock(s));
        }
    } else if (c == "syslistview32" || c == "systreeview32") {
        auto *t = new QTreeWidget(s);
        t->setRootIsDecorated(c == "systreeview32" && (style & 0x2));   /* TVS_HASLINES / LINESATROOT */
        t->setUniformRowHeights(true);
        t->setAllColumnsShowFocus(true);
        /* (20.20.7) LVN_BEGINDRAG / LVN_BEGINRDRAG, TVN_BEGINDRAG / TVN_BEGINRDRAG: an item the mouse drags away (the
           program starts DoDragDrop / SHDoDragDrop there: fafalone's ucShellBrowse, ucShellTree) */
        struct DragStart : QObject {
            QPointer<SysWnd> s; QPoint at; Qt::MouseButton b = Qt::NoButton; bool tree, dragging = false;
            DragStart(SysWnd *w, bool tr) : QObject(w), s(w), tree(tr) {}
            bool eventFilter(QObject *, QEvent *e) override
            {
                if (!s) return false;
                if (e->type() == QEvent::MouseButtonPress) { auto *m = static_cast<QMouseEvent *>(e); at = ev_pos(m).toPoint(); b = m->button(); dragging = false; }
                else if (e->type() == QEvent::MouseButtonRelease) { b = Qt::NoButton; if (dragging) { dragging = false; return true; } }
                else if (e->type() == QEvent::MouseMove && dragging) {   /* (the drag the program started: no selection by the moves) */
                    if (static_cast<QMouseEvent *>(e)->buttons() == Qt::NoButton) dragging = false;
                    else return true;
                }
                else if (e->type() == QEvent::MouseMove && b != Qt::NoButton) {
                    auto *m = static_cast<QMouseEvent *>(e);
                    if ((ev_pos(m).toPoint() - at).manhattanLength() < QApplication::startDragDistance()) return false;
                    QTreeWidget *t = sys_tree(s);
                    QTreeWidgetItem *it = t->itemAt(at);
                    Qt::MouseButton bb = b;
                    b = Qt::NoButton;
                    if (!it) return false;
                    dragging = true;
                    if (tree) tv_notify(s, bb == Qt::RightButton ? -408 : -407, bb == Qt::RightButton ? -457 : -456, 0, nullptr, it);
                    else lv_notify_item(s, bb == Qt::RightButton ? -111 : -109, t->indexOfTopLevelItem(it), 0, 0, 0);
                    return true;
                }
                return false;
            }
        };
        t->viewport()->installEventFilter(new DragStart(s, c == "systreeview32"));
        if (c == "syslistview32") {
            t->setRootIsDecorated(false);
            t->setHeaderHidden((style & 3) != 1 || (style & 0x4000));   /* LVS_REPORT, LVS_NOCOLUMNHEADER */
            t->setSelectionMode((style & 4) ? QAbstractItemView::SingleSelection : QAbstractItemView::ExtendedSelection);   /* LVS_SINGLESEL */
            t->setColumnCount(1);
            t->headerItem()->setText(0, QString());
            t->header()->setStretchLastSection(false);   /* (comctl32's columns keep their widths: a stretched one was
                                                            kept that wide when others came - ucShellBrowse's Name) */
            QObject::connect(t, &QTreeWidget::itemSelectionChanged, s, [sp]() {
                if (!sp || sp->quiet) return;
                QTreeWidget *tt = sys_tree(sp);
                for (int i = 0; i < tt->topLevelItemCount(); i++) {
                    QTreeWidgetItem *it = tt->topLevelItem(i);
                    bool sel = it->isSelected(), was = it->data(0, Qt::UserRole + 7).toBool();
                    if (sel != was) { it->setData(0, Qt::UserRole + 7, sel); lv_notify_item(sp, -101, i, sel ? 3 : 0, was ? 3 : 0, 8); }   /* LVN_ITEMCHANGED */
                }
            });
            QObject::connect(t, &QTreeWidget::itemClicked, s, [sp](QTreeWidgetItem *it, int col) { if (sp) lv_notify_item(sp, -2, sys_tree(sp)->indexOfTopLevelItem(it), 0, 0, 0, col); });   /* NM_CLICK */
            QObject::connect(t, &QTreeWidget::itemDoubleClicked, s, [sp](QTreeWidgetItem *it, int col) { if (sp) lv_notify_item(sp, -3, sys_tree(sp)->indexOfTopLevelItem(it), 0, 0, 0, col); });   /* NM_DBLCLK */
            QObject::connect(t->header(), &QHeaderView::sectionClicked, s, [sp](int col) { if (sp) lv_notify_item(sp, -108, -1, 0, 0, 0, col); });   /* LVN_COLUMNCLICK */
            t->setContextMenuPolicy(Qt::CustomContextMenu);
            QObject::connect(t, &QWidget::customContextMenuRequested, s, [sp](const QPoint &p) { if (sp) { QTreeWidgetItem *it = sys_tree(sp)->itemAt(p); lv_notify_item(sp, -5, it ? sys_tree(sp)->indexOfTopLevelItem(it) : -1, 0, 0, 0); } });   /* NM_RCLICK */
        } else {
            t->setHeaderHidden(true);
            t->setColumnCount(1);
            QObject::connect(t, &QTreeWidget::currentItemChanged, s, [sp](QTreeWidgetItem *cur, QTreeWidgetItem *prev) {
                if (sp && !sp->quiet) { tv_notify(sp, -401, -450, 1, prev, cur); tv_notify(sp, -402, -451, 1, prev, cur); }   /* TVN_SELCHANGING / ED, TVC_BYMOUSE */
            });
            QObject::connect(t, &QTreeWidget::itemExpanded, s, [sp](QTreeWidgetItem *it) {
                if (!sp || sp->quiet) return;
                if (tv_notify(sp, -405, -454, 2, nullptr, it)) { sp->quiet = true; it->setExpanded(false); sp->quiet = false; return; }   /* TVN_ITEMEXPANDING: TRUE stops it */
                tv_notify(sp, -406, -455, 2, nullptr, it);   /* TVN_ITEMEXPANDED */
            });
            QObject::connect(t, &QTreeWidget::itemCollapsed, s, [sp](QTreeWidgetItem *it) {
                if (!sp || sp->quiet) return;
                tv_notify(sp, -405, -454, 1, nullptr, it); tv_notify(sp, -406, -455, 1, nullptr, it);
            });
            QObject::connect(t, &QTreeWidget::itemClicked, s, [sp](QTreeWidgetItem *, int) { if (sp) { unsigned char b[12]; sys_notify(sp, -2, b, 12); } });
            QObject::connect(t, &QTreeWidget::itemDoubleClicked, s, [sp](QTreeWidgetItem *, int) { if (sp) { unsigned char b[12]; sys_notify(sp, -3, b, 12); } });
            if (style & 0x100) for (int i = 0; i < 1; i++) t->setProperty("checks", true);   /* TVS_CHECKBOXES */
        }
        in = t;
    } else if (c == "sysdatetimepick32") {
        auto *de = new QDateTimeEdit(QDateTime::currentDateTime(), s);
        de->setCalendarPopup(!(style & 1));    /* DTS_UPDOWN: no calendar */
        de->setDisplayFormat((style & 9) == 9 ? "hh:mm:ss" : (style & 4) ? "dddd, MMMM d, yyyy" : "d/M/yyyy");
        QObject::connect(de, &QDateTimeEdit::dateTimeChanged, s, [sp](const QDateTime &d) {
            if (!sp || sp->quiet) return;
            unsigned char b[32]; memset(b, 0, sizeof b); st_put(b + 16, d);
            sys_notify(sp, -759, b, sizeof b);   /* DTN_DATETIMECHANGE */
        });
        in = de;
    } else if (c == "sysmonthcal32") {
        auto *mc = new QCalendarWidget(s);
        QObject::connect(mc, &QCalendarWidget::selectionChanged, s, [sp]() {
            if (!sp || sp->quiet) return;
            auto *m = qobject_cast<QCalendarWidget *>(sp->in);
            unsigned char b[44]; memset(b, 0, sizeof b);
            st_put(b + 12, QDateTime(m->selectedDate(), QTime(0, 0))); st_put(b + 28, QDateTime(m->selectedDate(), QTime(0, 0)));
            sys_notify(sp, -749, b, sizeof b); sys_notify(sp, -746, b, sizeof b);   /* MCN_SELCHANGE, MCN_SELECT */
        });
        in = mc;
    }
    if (!sp) return 0;
    s->in = in;
    s->h = hwnd_of(s);
    syswnds[s->h] = s;
    sys_notifyformat(s);
    const int CW = (int)0x80000000;
    if (cx == CW || cx <= 0) cx = 100;
    if (cy == CW || cy <= 0) cy = 24;
    s->setGeometry(x == CW ? 0 : x, y == CW ? 0 : y, cx, cy);
    if (in) { in->setGeometry(s->rect()); in->show(); if (in->focusPolicy() != Qt::NoFocus) { s->setFocusProxy(in); s->setProperty("lbsyswnd", true); } }   /* (SetFocus of its window: the control) */
    if (!(style & 0x08000000)) ; else s->setEnabled(false);   /* WS_DISABLED */
    if (style & 0x10000000) s->show();          /* WS_VISIBLE */
    else s->hide();                             /* (explicitly: not shown with its parent when that is shown) */
    if (c == "msctls_statusbar32") sys_statusbar_layout(s);
    if (c == "edit" && !(style & 4) && !title.isEmpty()) { sys_command(s, 0x400); sys_command(s, 0x300); }   /* (as Windows: its text set) */
    return s->h;
}

/* ---------------------------------------------------------------- what the general functions of winapi_gui.inc ask */
static bool sys_gettext(vb_i32 h, QString *out) { SysWnd *s = syswnd(h); return s && sys_text(s, out); }
static bool sys_settext_h(vb_i32 h, const QString &v) { SysWnd *s = syswnd(h); if (!s) return false; sys_settext(s, v); return true; }
static bool sys_is(vb_i32 h) { return syswnd(h) != nullptr; }
static bool sys_destroy(vb_i32 h)
{
    SysWnd *s = syswnd(h);
    if (!s) return false;
    if (QTreeWidget *t = sys_tree(s)) {
        for (int i = 0; i < t->topLevelItemCount(); i++) tv_forget(t->topLevelItem(i));
        for (auto it = sys_headers.begin(); it != sys_headers.end();) it = it->second == s ? sys_headers.erase(it) : std::next(it);
    }
    syswnds.erase(h);
    hwnds.erase(h);                             /* (IsWindow: no more, at once) */
    s->hide();
    s->deleteLater();
    return true;
}
static bool sys_classname(vb_i32 h, QString *out)
{
    SysWnd *s = syswnd(h);
    if (!s) return false;
    static const char *const names[] = { "Button", "Edit", "Static", "ComboBox", "ListBox", "msctls_progress32",
        "msctls_trackbar32", "msctls_updown32", "msctls_statusbar32", "SysLink", "SysListView32", "SysTreeView32",
        "ComboBoxEx32", "SysDateTimePick32", "SysMonthCal32", 0 };
    *out = s->cls;
    for (int i = 0; names[i]; i++) if (s->cls == QString(names[i]).toLower()) *out = names[i];
    return true;
}
static bool sys_getlong(vb_i32 h, int idx, vb_i64 *r)
{
    SysWnd *s = syswnd(h);
    if (!s) return false;
    switch (idx) {
    case -16: *r = s->style; return true;       /* GWL_STYLE */
    case -20: *r = s->exstyle; return true;    /* GWL_EXSTYLE */
    case -12: *r = s->id; return true;          /* GWL_ID */
    case -21: *r = s->userdata; return true;    /* GWL_USERDATA */
    case -8: *r = s->parent_h; return true;     /* GWL_HWNDPARENT */
    }
    return false;
}
static bool sys_setlong(vb_i32 h, int idx, vb_i32 v, vb_i64 *r)
{
    SysWnd *s = syswnd(h);
    if (!s) return false;
    switch (idx) {
    case -16: *r = s->style; s->style = v; s->setEnabled(!(v & 0x08000000)); s->setVisible(v & 0x10000000); return true;
    case -12: *r = s->id; s->id = v; return true;
    case -21: *r = s->userdata; s->userdata = v; return true;
    }
    return false;
}
static vb_i32 sys_dlgitem(vb_i32 parent, vb_i32 id)   /* GetDlgItem of a window of these classes */
{
    for (auto &e : syswnds) if (e.second->parent_h == parent && e.second->id == id) return e.first;
    return 0;
}
static vb_i64 u_GetDlgItem(vb_i32 argc, vb_dllarg *a) { return argc > 1 ? sys_dlgitem((vb_i32)A(&a[0]), (vb_i32)A(&a[1])) : 0; }
static vb_i64 u_GetDlgCtrlID(vb_i32 argc, vb_dllarg *a) { vb_i64 r = 0; if (argc) sys_getlong((vb_i32)A(&a[0]), -12, &r); return r; }
static vb_i64 u_SendDlgItemMessageA(vb_i32 argc, vb_dllarg *a)   /* (hDlg, nIDDlgItem, Msg, wParam, lParam) */
{
    if (argc < 5) return 0;
    vb_i32 h = sys_dlgitem((vb_i32)A(&a[0]), (vb_i32)A(&a[1]));
    if (!h) return 0;
    vb_dllarg b[4] = { { VBD_INT, h, 0, nullptr, nullptr }, a[2], a[3], a[4] };
    return u_SendMessageA(4, b);
}
static vb_i64 u_InitCommonControls(vb_i32, vb_dllarg *) { return 1; }
/* GetComboBoxInfo(hwndCombo, COMBOBOXINFO): cbSize, rcItem, rcButton, stateButton, hwndCombo, hwndItem, hwndList (52) */
static vb_i64 u_GetComboBoxInfo(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    QWidget *w = widget_of_hwnd(h);
    SysWnd *s = syswnd(h);
    QComboBox *cb = s ? qobject_cast<QComboBox *>(s->in) : qobject_cast<QComboBox *>(w);
    if (!cb && w) cb = w->findChild<QComboBox *>();
    unsigned char *p = (unsigned char *)vb_dllarg_ptr(&a[1], 52);
    if (!cb || !p) return 0;
    int bw = std::min(cb->height(), 18), W = cb->width(), H = cb->height();
    vb_i32 v[13] = { 52, 3, 3, W - bw - 1, H - 3, W - bw, 1, W - 1, H - 1, 0, h,
                     cb->lineEdit() ? hwnd_of(cb->lineEdit()) : 0, hwnd_of(cb->view()) };
    memcpy(p, v, 52);
    return 1;
}

/* ---------------------------------------------------------------- TaskDialogIndirect / TaskDialog of comctl32 6 (a
 * QDialog): TASKDIALOGCONFIG (32-bit, packed): cbSize, hwndParent, hInstance, dwFlags, dwCommonButtons,
 * pszWindowTitle, hMainIcon, pszMainInstruction, pszContent, cButtons, pButtons, nDefaultButton, cRadioButtons,
 * pRadioButtons, nDefaultRadioButton, pszVerificationText, pszExpandedInformation, pszExpandedControlText,
 * pszCollapsedControlText, hFooterIcon, pszFooter, pfCallback, lpCallbackData, cxWidth (96 bytes); the callback
 * (hwnd, TDN_*, wParam, lParam, lpCallbackData) and the TDM_* messages to the dialog's hwnd */
#include <QDialog>
#include <QCommandLinkButton>
#include <QElapsedTimer>
#include <QTimer>
#include <QBoxLayout>
#include <QStyle>
static QString td_text(vb_i32 p) { return (vb_u32)p < 0x10000 ? QString() : sys_ptext(p, true); }   /* (a resource id: none) */
class TaskDlg;
static std::map<vb_i32, TaskDlg *> taskdlgs;
class TaskDlg : public QDialog {
public:
    vb_i32 h = 0, cb = 0, ref = 0, flags = 0, result = 2, radio = 0;
    bool cancel = false, expanded = false;
    QWidget *body = nullptr;
    QLabel *icon = nullptr, *main = nullptr, *content = nullptr, *more = nullptr, *footer = nullptr, *footicon = nullptr;
    QPushButton *expando = nullptr;
    QString moreText, lessText;
    QProgressBar *bar = nullptr;
    QCheckBox *verify = nullptr;
    std::map<int, QAbstractButton *> buttons;
    std::map<int, QRadioButton *> radios;
    QTimer *timer = nullptr;
    QElapsedTimer since;
    std::u16string href;
    explicit TaskDlg(QWidget *parent) : QDialog(parent) { setLayout(new QVBoxLayout); layout()->setContentsMargins(0, 0, 0, 0); }
    ~TaskDlg() override { taskdlgs.erase(h); }
    vb_i64 notify(int code, vb_i64 wp = 0, vb_i64 lp = 0)
    {
        if (!cb) return 0;
        vb_i32 a[5] = { h, code, (vb_i32)wp, (vb_i32)lp, ref };
        return vb_callback(cb, 5, a);
    }
    void click(int id)                          /* TDN_BUTTON_CLICKED: S_OK closes, S_FALSE keeps it open */
    {
        QPointer<TaskDlg> keep(this);
        if (notify(2, id) != 0 || !keep) return;
        result = id;
        done(0);
    }
    QIcon std_icon(vb_i32 v, bool hicon)
    {
        if (hicon) { const QImage *im = icon_image(v); return im ? QIcon(QPixmap::fromImage(*im)) : QIcon(); }
        switch (v & 0xFFFF) {
        case 0xFFFF: return style()->standardIcon(QStyle::SP_MessageBoxWarning);
        case 0xFFFE: return style()->standardIcon(QStyle::SP_MessageBoxCritical);
        case 0xFFFD: return style()->standardIcon(QStyle::SP_MessageBoxInformation);
        case 0xFFFC: return style()->standardIcon(QStyle::SP_VistaShield);
        }
        return QIcon();
    }
    QLabel *text_label(const QString &t)
    {
        auto *l = new QLabel(t);
        l->setWordWrap(true);
        l->setTextFormat((flags & 1) ? Qt::RichText : Qt::PlainText);
        if (flags & 1) {                         /* TDF_ENABLE_HYPERLINKS: TDN_HYPERLINK_CLICKED, the href (UTF-16) */
            l->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
            QObject::connect(l, &QLabel::linkActivated, this, [this](const QString &u) {
                href = u.toStdU16String();
                href.push_back(0);
                notify(3, 0, vb_varptr(href.data(), (vb_i32)(href.size() * 2)));
            });
        }
        return l;
    }
    void set_element(int e, const QString &t)   /* TDE_CONTENT 0, EXPANDED_INFORMATION 1, FOOTER 2, MAIN_INSTRUCTION 3 */
    {
        QLabel *l = e == 0 ? content : e == 1 ? more : e == 2 ? footer : main;
        if (!l) return;
        l->setText(t);
        l->setVisible(!t.isEmpty() && (e != 1 || expanded));
    }
    void build(const unsigned char *c)
    {
        auto I = [&](int off) { vb_i32 v; memcpy(&v, c + off, 4); return v; };
        if (body) { body->hide(); body->deleteLater(); }
        buttons.clear(); radios.clear();
        bar = nullptr; verify = nullptr; more = nullptr; expando = nullptr; footer = nullptr;
        if (timer) { timer->stop(); timer->deleteLater(); timer = nullptr; }
        flags = I(12); cb = I(84); ref = I(88);
        vb_i32 common = I(16);
        QString title = td_text(I(20));
        setWindowTitle(title.isEmpty() ? QCoreApplication::applicationName() : title);
        body = new QWidget(this);
        layout()->addWidget(body);
        auto *v = new QVBoxLayout(body);
        v->setContentsMargins(0, 0, 0, 0); v->setSpacing(0);
        auto *top = new QWidget; top->setAutoFillBackground(true);
        { QPalette p = top->palette(); p.setColor(QPalette::Window, palette().color(QPalette::Base)); top->setPalette(p); }
        auto *th = new QHBoxLayout(top); th->setContentsMargins(12, 12, 12, 12); th->setSpacing(10);
        QIcon mi = std_icon(I(24), flags & 2);
        if (!mi.isNull()) { icon = new QLabel; icon->setPixmap(mi.pixmap(32, 32)); icon->setAlignment(Qt::AlignTop); th->addWidget(icon, 0, Qt::AlignTop); }
        auto *tv = new QVBoxLayout; tv->setSpacing(8);
        th->addLayout(tv, 1);
        main = text_label(td_text(I(28)));
        {                                       /* the main instruction: larger, blue (lighter on a dark theme) */
            QFont f = main->font();
            if (f.pointSizeF() > 0) f.setPointSizeF(f.pointSizeF() * 1.25); else f.setPixelSize(std::max(12, f.pixelSize() * 5 / 4));
            main->setFont(f);
            QPalette p = main->palette();
            p.setColor(QPalette::WindowText, palette().color(QPalette::Base).lightness() < 128 ? QColor(120, 170, 255) : QColor(0, 51, 153));
            main->setPalette(p);
        }
        main->setVisible(!main->text().isEmpty());
        tv->addWidget(main);
        content = text_label(td_text(I(32)));
        content->setVisible(!content->text().isEmpty());
        tv->addWidget(content);
        QString exp = td_text(I(64));
        expanded = (flags & 0x80) != 0;          /* TDF_EXPANDED_BY_DEFAULT */
        if (!exp.isEmpty() && !(flags & 0x40)) { more = text_label(exp); more->setVisible(expanded); tv->addWidget(more); }
        if (flags & 0x600) {                     /* TDF_SHOW_PROGRESS_BAR, TDF_SHOW_MARQUEE_PROGRESS_BAR */
            bar = new QProgressBar; bar->setTextVisible(false); bar->setRange(0, 100); bar->setValue(0);
            if (flags & 0x400) bar->setRange(0, 0);
            tv->addWidget(bar);
        }
        int nr = I(48); vb_i32 pr = I(52), defr = I(56);
        const unsigned char *rb = nr > 0 && pr ? (const unsigned char *)vb_ptr_try(pr, nr * 8) : nullptr;
        for (int i = 0; rb && i < nr; i++) {
            vb_i32 id, t; memcpy(&id, rb + i * 8, 4); memcpy(&t, rb + i * 8 + 4, 4);
            auto *r = new QRadioButton(td_text(t));
            radios[id] = r;
            tv->addWidget(r);
            QObject::connect(r, &QRadioButton::toggled, this, [this, id](bool on) { if (on) { radio = id; notify(6, id); } });   /* TDN_RADIO_BUTTON_CLICKED */
        }
        if (!radios.empty() && !(flags & 0x4000)) {   /* the default radio button, or the first (not TDF_NO_DEFAULT_RADIO_BUTTON) */
            QRadioButton *d = radios.count(defr) ? radios[defr] : radios.begin()->second;
            QSignalBlocker sb(d); d->setChecked(true);
            for (auto &e : radios) if (e.second == d) radio = e.first;
        }
        int nb = I(36); vb_i32 pb = I(40), defb = I(44);
        const unsigned char *bb = nb > 0 && pb ? (const unsigned char *)vb_ptr_try(pb, nb * 8) : nullptr;
        bool links = (flags & 0x30) != 0;        /* TDF_USE_COMMAND_LINKS (_NO_ICON) */
        std::vector<std::pair<int, QAbstractButton *>> row;
        for (int i = 0; bb && i < nb; i++) {
            vb_i32 id, t; memcpy(&id, bb + i * 8, 4); memcpy(&t, bb + i * 8 + 4, 4);
            QString s = td_text(t);
            QAbstractButton *b;
            if (links) {                         /* the first line its text, the rest its note */
                int nl = s.indexOf('\n');
                auto *cl = new QCommandLinkButton(nl < 0 ? s : s.left(nl), nl < 0 ? QString() : s.mid(nl + 1));
                if (flags & 0x20) cl->setIcon(QIcon());
                tv->addWidget(cl);
                b = cl;
            } else { b = new QPushButton(s); row.push_back({ id, b }); }
            buttons[id] = b;
        }
        static const struct { vb_i32 bit, id; const char *text; } cbs[] = {
            { 1, 1, "OK" }, { 2, 6, "&Yes" }, { 4, 7, "&No" }, { 0x10, 4, "&Retry" }, { 8, 2, "Cancel" }, { 0x20, 8, "&Close" } };
        for (auto &k : cbs) if (common & k.bit) { auto *b = new QPushButton(k.text); buttons[k.id] = b; row.push_back({ k.id, b }); }
        if (buttons.empty()) { auto *b = new QPushButton("OK"); buttons[1] = b; row.push_back({ 1, b }); }
        cancel = (flags & 8) || buttons.count(2);   /* Esc / the close box: TDF_ALLOW_DIALOG_CANCELLATION or a Cancel button */
        for (auto &e : buttons) { int id = e.first; QObject::connect(e.second, &QAbstractButton::clicked, this, [this, id]() { click(id); }); }
        v->addWidget(top, 1);
        auto *bottom = new QWidget;
        auto *bv = new QVBoxLayout(bottom); bv->setContentsMargins(12, 8, 12, 8);
        auto *bh = new QHBoxLayout; bv->addLayout(bh);
        if (!exp.isEmpty()) {                   /* the expando button */
            moreText = td_text(I(68)); lessText = td_text(I(72));
            if (moreText.isEmpty()) moreText = "Hide details";
            if (lessText.isEmpty()) lessText = "See details";
            expando = new QPushButton(expanded ? moreText : lessText);
            expando->setFlat(true);
            bh->addWidget(expando);
            QObject::connect(expando, &QPushButton::clicked, this, [this]() {
                expanded = !expanded;
                expando->setText(expanded ? moreText : lessText);
                if (more) more->setVisible(expanded && !more->text().isEmpty());
                notify(10, expanded);          /* TDN_EXPANDO_BUTTON_CLICKED */
                adjustSize();
            });
        }
        QString vt = td_text(I(60));
        if (!vt.isEmpty()) {                    /* the verification check box */
            verify = new QCheckBox(vt);
            verify->setChecked(flags & 0x100);
            bh->addWidget(verify);
            QObject::connect(verify, &QCheckBox::toggled, this, [this](bool on) { notify(8, on); });   /* TDN_VERIFICATION_CLICKED */
        }
        bh->addStretch(1);
        for (auto &e : row) { bh->addWidget(e.second); if (auto *p = qobject_cast<QPushButton *>(e.second)) p->setAutoDefault(false); }
        if (buttons.count(defb)) { if (auto *p = qobject_cast<QPushButton *>(buttons[defb])) p->setDefault(true); buttons[defb]->setFocus(); }
        else if (!row.empty()) { if (auto *p = qobject_cast<QPushButton *>(row.front().second)) p->setDefault(true); }
        QString ft = td_text(I(80));
        if (!ft.isEmpty() || ((flags & 0x40) && !exp.isEmpty())) {   /* the footer (and TDF_EXPAND_FOOTER_AREA's text) */
            auto *fh = new QHBoxLayout;
            QIcon fi = std_icon(I(76), flags & 4);
            if (!fi.isNull()) { footicon = new QLabel; footicon->setPixmap(fi.pixmap(16, 16)); fh->addWidget(footicon, 0, Qt::AlignTop); }
            footer = text_label(ft);
            footer->setVisible(!ft.isEmpty());
            fh->addWidget(footer, 1);
            bv->addLayout(fh);
            if ((flags & 0x40) && !exp.isEmpty()) { more = text_label(exp); more->setVisible(expanded); bv->addWidget(more); }
        }
        v->addWidget(bottom);
        int cx = I(92);                         /* cxWidth: dialog units (about 1.75 pixels) */
        setMinimumWidth(cx > 0 ? cx * 7 / 4 : 360);
        if (flags & 0x800) {                    /* TDF_CALLBACK_TIMER: TDN_TIMER about every 200 ms; S_FALSE resets */
            timer = new QTimer(this);
            since.start();
            QObject::connect(timer, &QTimer::timeout, this, [this]() { if (notify(4, since.elapsed()) == 1) since.restart(); });
            timer->start(200);
        }
        adjustSize();
    }
    void reject() override { if (cancel) click(2); }   /* (Esc, the close box, WM_CLOSE) */
};
static vb_i64 td_msg(TaskDlg *d, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    vb_i64 lp = lpa ? A(lpa) : 0;
    auto lptext = [&]() { return lpa && lpa->kind == VBD_STR ? astr(lpa) : td_text((vb_i32)lp); };
    switch (msg) {
    case 0x465: {                               /* TDM_NAVIGATE_PAGE: a new TASKDIALOGCONFIG; TDN_NAVIGATED */
        const unsigned char *c = sys_lp(lpa, 96);
        if (!c) return 0;
        d->build(c);
        d->notify(1);
        return 1;
    }
    case 0x466: d->click((int)wp); return 1;    /* TDM_CLICK_BUTTON */
    case 0x467: case 0x46B: if (d->bar) d->bar->setRange(0, wp ? 0 : 100); return 1;   /* TDM_SET_MARQUEE_PROGRESS_BAR, _PROGRESS_BAR_MARQUEE */
    case 0x468: return 1;                       /* TDM_SET_PROGRESS_BAR_STATE */
    case 0x469: {                               /* TDM_SET_PROGRESS_BAR_RANGE: MAKELPARAM(min, max); the old range */
        if (!d->bar) return 0;
        vb_i64 old = ((vb_i64)d->bar->maximum() << 16) | (d->bar->minimum() & 0xFFFF);
        d->bar->setRange((int)(lp & 0xFFFF), (int)((lp >> 16) & 0xFFFF));
        return old;
    }
    case 0x46A: { if (!d->bar) return 0; int old = std::max(0, d->bar->value()); d->bar->setValue((int)wp); return old; }   /* TDM_SET_PROGRESS_BAR_POS */
    case 0x46C: case 0x472: d->set_element((int)wp, lptext()); d->adjustSize(); return 1;   /* TDM_SET / UPDATE_ELEMENT_TEXT */
    case 0x46E: if (d->radios.count((int)wp)) d->radios[(int)wp]->setChecked(true); return 1;   /* TDM_CLICK_RADIO_BUTTON */
    case 0x46F: if (d->buttons.count((int)wp)) d->buttons[(int)wp]->setEnabled(lp != 0); return 1;   /* TDM_ENABLE_BUTTON */
    case 0x470: if (d->radios.count((int)wp)) d->radios[(int)wp]->setEnabled(lp != 0); return 1;   /* TDM_ENABLE_RADIO_BUTTON */
    case 0x471: if (d->verify) { d->verify->setChecked(wp != 0); if (lp) d->verify->setFocus(); } return 1;   /* TDM_CLICK_VERIFICATION */
    case 0x473: return 1;                       /* TDM_SET_BUTTON_ELEVATION_REQUIRED_STATE */
    case 0x474: {                               /* TDM_UPDATE_ICON (TDIE_ICON_MAIN 0, TDIE_ICON_FOOTER 1) */
        QLabel *l = wp ? d->footicon : d->icon;
        QIcon i = d->std_icon((vb_i32)lp, wp ? (d->flags & 4) : (d->flags & 2));
        if (l && !i.isNull()) l->setPixmap(i.pixmap(wp ? 16 : 32, wp ? 16 : 32));
        return 1;
    }
    case 0x10: d->reject(); return 0;           /* WM_CLOSE */
    }
    return -2;
}
static vb_i64 task_dialog(const unsigned char *c, vb_dllarg *pbutton, vb_dllarg *pradio, vb_dllarg *pverify)
{
    vb_i32 parent; memcpy(&parent, c + 4, 4);
    ensure_app();
    QWidget *pw = parent ? widget_of_hwnd(parent) : nullptr;
    QPointer<TaskDlg> d = new TaskDlg(pw ? pw->window() : nullptr);
    d->setAttribute(Qt::WA_DeleteOnClose, false);
    d->h = hwnd_of(d.data());
    taskdlgs[d->h] = d;
    d->build(c);
    d->notify(7);                               /* TDN_DIALOG_CONSTRUCTED */
    QTimer::singleShot(0, d, [d]() { if (d) d->notify(0); });   /* TDN_CREATED, once it is up */
    d->exec();
    if (!d) return 0;
    vb_i32 res = d->result, rad = d->radio, ver = d->verify && d->verify->isChecked() ? 1 : 0;
    d->notify(5);                               /* TDN_DESTROYED */
    if (d) { hwnds.erase(d->h); delete d; }
    if (pbutton) if (vb_i32 *p = (vb_i32 *)sys_lp(pbutton, 4)) *p = res;
    if (pradio) if (vb_i32 *p = (vb_i32 *)sys_lp(pradio, 4)) *p = rad;
    if (pverify) if (vb_i32 *p = (vb_i32 *)sys_lp(pverify, 4)) *p = ver;
    return 0;                                   /* S_OK */
}
static vb_i64 c_TaskDialogIndirect(vb_i32 argc, vb_dllarg *a)   /* (pTaskConfig, pnButton, pnRadioButton, pfVerificationFlagChecked) */
{
    const unsigned char *c = argc ? sys_lp(&a[0], 96) : nullptr;
    if (!c) return (vb_i32)0x80070057;          /* E_INVALIDARG */
    return task_dialog(c, argc > 1 ? &a[1] : nullptr, argc > 2 ? &a[2] : nullptr, argc > 3 ? &a[3] : nullptr);
}
/* TaskDialog(hwndOwner, hInstance, pszWindowTitle, pszMainInstruction, pszContent, dwCommonButtons, pszIcon, pnButton) */
static vb_i64 c_TaskDialog(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 8) return (vb_i32)0x80070057;
    static std::vector<std::u16string> keep;    /* (a ByVal String: its UTF-16 copy and a pointer to it) */
    keep.clear();
    keep.reserve(4);                            /* (no moving of the strings: their pointers stay) */
    auto wp = [&](vb_dllarg *x) -> vb_i32 {
        if (x->kind != VBD_STR) return (vb_i32)A(x);
        keep.push_back(astr(x).toStdU16String());
        keep.back().push_back(0);
        return vb_varptr(keep.back().data(), (vb_i32)(keep.back().size() * 2));
    };
    unsigned char c[96]; memset(c, 0, sizeof c);
    vb_i32 v[] = { 96, (vb_i32)A(&a[0]), (vb_i32)A(&a[1]), 0, (vb_i32)A(&a[5]), 0, (vb_i32)A(&a[6]), 0, 0 };
    memcpy(c, v, sizeof v);
    vb_i32 t = wp(&a[2]), m = wp(&a[3]), ct = wp(&a[4]);
    memcpy(c + 20, &t, 4); memcpy(c + 28, &m, 4); memcpy(c + 32, &ct, 4);
    return task_dialog(c, &a[7], nullptr, nullptr);
}
static bool td_send(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa, vb_i64 *r)   /* the TDM_* messages of a task dialog */
{
    if (taskdlgs.empty()) return false;
    auto it = taskdlgs.find(h);
    if (it == taskdlgs.end()) return false;
    vb_i64 v = td_msg(it->second, msg, wp, lpa);
    if (v == -2) return false;
    *r = v;
    return true;
}
static vb_i64 u_RegisterDeviceNotification(vb_i32, vb_dllarg *) { return 0x00DE0001; }   /* (no WM_DEVICECHANGE on Linux: a handle) */
static vb_i64 u_IsWindowUnicode(vb_i32 argc, vb_dllarg *a)   /* the forms of VB6 are ANSI windows; CreateWindowExW's W */
{
    if (!argc) return 0;
    SysWnd *s = syswnd((vb_i32)A(&a[0]));
    return s && s->wide ? 1 : 0;
}

#if defined(_WIN64)
/* dll.c vb_syswnd_create: CreateWindowEx of these classes on 64-bit Windows, a window of the runtime (the program's
   Types in the layout of 32-bit Windows, as its messages take them); 0 and *done = 0 for any other class */
extern "C" vb_i64 (*vb_syswnd_create)(vb_i32 argc, vb_dllarg *a, int wide, int *done);
static vb_i64 syswnd_create_hook(vb_i32 argc, vb_dllarg *a, int wide, int *done)
{
    *done = 0;
    if (argc < 12) return 0;
    vb_i32 np = (vb_i32)A(&a[1]);
    if (a[1].kind == VBD_INT && (vb_u32)np < 0x10000) return 0;   /* (an atom) */
    QString c = (wide && (a[1].kind == VBD_INT || a[1].kind == VBD_PTR) ? wstr_arg(&a[1]) : astr(&a[1])).toLower();
    static const char *const known[] = { "button", "edit", "static", "combobox", "listbox", "msctls_progress32",
        "msctls_trackbar32", "msctls_updown32", "msctls_statusbar32", "syslink", "syslistview32", "systreeview32",
        "comboboxex32", "sysdatetimepick32", "sysmonthcal32", 0 };
    bool ok = false;
    for (int i = 0; known[i]; i++) if (c == known[i]) ok = true;
    if (!ok) return 0;
    *done = 1;
    ensure_app();
    return create_window(argc, a, wide != 0);
}
#endif
