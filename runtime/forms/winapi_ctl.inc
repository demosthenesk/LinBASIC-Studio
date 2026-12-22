/* winapi_ctl.inc - the window classes of Windows and comctl32 for CreateWindowEx on Linux (Phase 20.17; part of
 * winapi_gui.inc, after winapi_ext.inc): Button, Edit, Static, ComboBox, ListBox, msctls_progress32,
 * msctls_trackbar32 (trackbar.inc), msctls_updown32, msctls_statusbar32, SysLink, SysListView32, SysHeader32, SysTreeView32,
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
#include <QBoxLayout>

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
    std::map<int, vb_i32> partOwner;            /* its parts of SBT_OWNERDRAW: their lParam (DRAWITEMSTRUCT.itemData) */
    Gfx *odg = nullptr;                         /* the hDC of WM_DRAWITEM (its "vbapigfx") */
    int lo = 0, hi = 100, step = 10;            /* progress / trackbar / up-down */
    vb_i32 buddy = 0;
    vb_i32 ledit = 0; int lerow = -1; bool leend = false;   /* a list's label edit (LVM_EDITLABEL): its Edit, the row */
    /* a list view's groups (LVM_INSERTGROUP ...); in the group view (LVM_ENABLEGROUPVIEW) its rows go by group and
       lvord keeps the items in the order of their indices (lv_at / lv_idx) */
    struct LvGroup { vb_i32 id = 0; QString header, subset; vb_i32 state = 0; bool all = false; };
    std::vector<LvGroup> groups;
    bool lvordered = false;
    int subsetcount = 0;
    std::vector<QTreeWidgetItem *> lvord;
    explicit SysWnd(QWidget *parent) : QWidget(parent) {}
    ~SysWnd() override { syswnds.erase(h); delete odg; }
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
static void tv_image_cb_schedule(SysWnd *s);   /* (SysTreeView32: I_IMAGECALLBACK) */
/* the height a window of these keeps when the program sizes it (SetWindowPos / MoveWindow): a combo box its edit's, also
   while it is hidden (Qt gives a hidden widget its resizeEvent only when shown: GetClientRect saw the list's height -
   fafalone's ucShellBrowse placed its file list under a combo box 300 pixels high) */
static int vbcombo_rows(QComboBox *cb, int cy);   /* (odlist.inc) */
static int sys_clamp_cy(QWidget *w, int cy)
{
    if (auto *cb = qobject_cast<QComboBox *>(w)) if (ctl_of_widget(cb)) return vbcombo_rows(cb, cy);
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
#include "trackbar.inc"                       /* msctls_trackbar32 (issue #5: Krool's VBCCR Slider) */
#include "comctl2.inc"                       /* SysTabControl32, ToolbarWindow32, ReBarWindow32, msctls_hotkey32,
                                                SysAnimate32, SysPager (issue #5: ComCtlsDemo) */
#include "odlist.inc"                        /* owner-drawn ListBox / ComboBox (LBS_NODATA: VListBox, VirtualCombo) */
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
/* a part of SBT_OWNERDRAW: WM_DRAWITEM to the parent, which draws into the hDC of the status bar (a Gfx of its own:
   Krool's StatusBar draws its panels so - their pictures, texts, the disabled look) */
static void sb_owner_draw(SysWnd *s, int part)
{
    auto *bar = s->in;
    QList<QLabel *> ls = bar ? bar->findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly) : QList<QLabel *>();
    if (part < 0 || part >= ls.size() || !s->partOwner.count(part)) return;
    QLabel *l = ls[part];
    if (!s->odg) {
        s->odg = new Gfx();
        s->odg->w = s; s->odg->scalemode = 3;
        s->setProperty("vbapigfx", (qulonglong)(quintptr)s->odg);
    }
    int W = std::max(1, s->width()), H = std::max(1, s->height());
    if (s->odg->pw != W || s->odg->ph != H) gfx_resize(s->odg, W, H);
    QRect r = l->geometry().adjusted(1, 1, -1, -1);
    { QPainter p(&s->odg->img); p.fillRect(r, s->palette().color(QPalette::Window)); }
    static unsigned char dis[48];
    memset(dis, 0, sizeof dis);
    vb_i32 v[11] = { 0, s->id, part, 1, 0, s->h, s->h, r.left(), r.top(), r.right() + 1, r.bottom() + 1 };   /* ODA_DRAWENTIRE */
    memcpy(dis, v, sizeof v);
    vb_i32 data = s->partOwner[part];
    memcpy(dis + 44, &data, 4);
    sys_to_parent(s, 0x2B, s->id, vb_varptr(dis, 48));         /* WM_DRAWITEM */
    l->setText(QString());
    l->setPixmap(QPixmap::fromImage(s->odg->img.copy(r)));
    l->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    l->setContentsMargins(0, 0, 0, 0);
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
    for (auto &po : s->partOwner) sb_owner_draw(s, po.first);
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
        if (part < ls.size()) {
            if (wp & 0x100) ls[part]->setFrameShape(QFrame::NoFrame);   /* SBT_NOBORDERS */
            else { ls[part]->setFrameShape(QFrame::Panel); ls[part]->setFrameShadow((wp & 0x200) ? QFrame::Raised : QFrame::Sunken); }   /* SBT_POPOUT */
        }
        if (wp & 0x1000) {                      /* SBT_OWNERDRAW: lParam is the data of WM_DRAWITEM */
            s->partOwner[part] = lpa ? (vb_i32)A(lpa) : 0;
            QPointer<SysWnd> sp(s);
            QTimer::singleShot(0, s, [sp, part]() { if (sp) sb_owner_draw(sp, part); });   /* (as Windows: when it paints) */
            return 1;
        }
        s->partOwner.erase(part);
        if (part < ls.size()) { ls[part]->setPixmap(QPixmap()); ls[part]->setText(t); }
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
/* the item of an index of the list, the index of an item: its row - or, in the group view, its place in lvord */
static QTreeWidgetItem *lv_at(SysWnd *s, QTreeWidget *t, int i)
{
    if (!s->lvordered) return t->topLevelItem(i);
    return i >= 0 && i < (int)s->lvord.size() ? s->lvord[(size_t)i] : nullptr;
}
static int lv_idx(SysWnd *s, QTreeWidget *t, QTreeWidgetItem *it)
{
    if (!it) return -1;
    if (!s->lvordered) return t->indexOfTopLevelItem(it);
    auto f = std::find(s->lvord.begin(), s->lvord.end(), it);
    return f == s->lvord.end() ? -1 : (int)(f - s->lvord.begin());
}
static void lv_groups_apply(SysWnd *s);
static void lv_groups_schedule(SysWnd *s);
static void lv_dispinfo(SysWnd *s, int row);
static void lv_cell(SysWnd *s, QTreeWidgetItem *it, int row, int col, vb_i32 mask);
static void lv_virtual_schedule(SysWnd *s);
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
    if ((mask & 2) && sub > 0) {                /* a subitem's picture (LVS_EX_SUBITEMIMAGES: Krool sets it later) */
        it->setData(sub, Qt::UserRole + 5, image == -1 ? QVariant(true) : QVariant());
        if (image == -1) lv_cb_schedule(s);
        else if (image >= 0) { it->setData(sub, Qt::UserRole + 1, image); it->setIcon(sub, sys_icon(lv_iml(s), image)); }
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
    if ((mask & 0x200) && sub == 0) {           /* LVIF_COLUMNS: the subitems of its tile (cColumns, puColumns) */
        vb_i32 nc, pc; memcpy(&nc, lv + 44, 4); memcpy(&pc, lv + 48, 4);
        QVariantList cols;
        const vb_i32 *cv = nc > 0 && nc < 64 ? (const vb_i32 *)vb_ptr_try(pc, nc * 4) : nullptr;
        if (cv) for (int k = 0; k < nc; k++) cols << (int)cv[k];
        it->setData(0, Qt::UserRole + 13, cols);
        if (t->property("lvview").toInt() == 4) t->doItemsLayout();
    }
    if ((mask & 0x100) && sub == 0) {           /* LVIF_GROUPID: iGroupId (LVITEM of 6.0: after iIndent) */
        vb_i32 gid; memcpy(&gid, lv + 40, 4);
        if (it->data(0, Qt::UserRole + 10).toInt() != gid || !it->data(0, Qt::UserRole + 10).isValid()) {
            it->setData(0, Qt::UserRole + 10, gid);
            lv_groups_schedule(s);
        }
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
    if (mask & 0x200) {                         /* LVIF_COLUMNS: as many as puColumns holds (cColumns), how many */
        QVariantList cols = it->data(0, Qt::UserRole + 13).toList();
        vb_i32 nc, pc; memcpy(&nc, lv + 44, 4); memcpy(&pc, lv + 48, 4);
        vb_i32 *cv = nc > 0 && nc < 64 ? (vb_i32 *)vb_ptr_try(pc, nc * 4) : nullptr;
        /* (as comctl32: no more than cColumns - vbalListView asks with 0, gets none, so its ShowInTile keeps only the
           last column set: the one line of its tiles under Windows 7) */
        int k = 0;
        for (; cv && k < nc && k < cols.size(); k++) cv[k] = cols[k].toInt();
        memcpy(lv + 44, &k, 4);
    }
    if (mask & 0x100) {                         /* LVIF_GROUPID (I_GROUPIDNONE -2) */
        vb_i32 gid = it->data(0, Qt::UserRole + 10).isValid() ? it->data(0, Qt::UserRole + 10).toInt() : -2;
        memcpy(lv + 40, &gid, 4);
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
    QTreeWidgetItem *it = row >= 0 ? lv_at(s, t, row) : nullptr;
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
static void lv_grid_delegate(QListView *g, SysWnd *s);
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
        lv_grid_delegate(g, s);                 /* (NM_CUSTOMDRAW in the icon views) */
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
/* LVS_EX_GRIDLINES: each cell as it is, then its right and bottom line. The group view: over the first row of a group
   its header (its name in blue, a line after it), under the last one shown of a subset its link ("Click here to
   display all items" - a click shows them all), as comctl32 6.10 draws them (roles: UserRole + 11 the header, + 12
   the link) */
static const int LV_GROUP_HEAD = 26, LV_GROUP_LINK = 20;
class LvGridDelegate : public QStyledItemDelegate {
public:
    QPointer<SysWnd> sw;
    LvGridDelegate(QObject *parent, SysWnd *s) : QStyledItemDelegate(parent), sw(s) {}
    /* NM_CUSTOMDRAW (NMLVCUSTOMDRAW of 32 bits: NMHDR, dwDrawStage, hdc, rc, dwItemSpec, uItemState, lItemlParam,
       clrText 48, clrTextBk 52, iSubItem 56 ... 104 bytes): CDDS_PREPAINT once (CDRF_NOTIFYITEMDRAW 0x20), then
       CDDS_ITEMPREPAINT for each row shown (CDRF_NOTIFYSUBITEMDRAW 0x20: CDDS_SUBITEM for each cell too); the text's
       colour and the font the program selects into the hdc (CDRF_NEWFONT 2) - Krool's ForeColor / Bold of the items
       and subitems. Its hdc is the list's hwnd (dc_state: the font of SelectObject) */
    mutable int prepaint = -1;
    mutable int lastrow = -1;
    mutable vb_i32 rowres = 0, rowclr = -1, rowfont = 0, rowbk = -1;
    mutable QColor cdbk;                        /* clrTextBk of the last custom_draw (invalid: none) */
    bool bands = true;                          /* (false: a helper of the tiles / the icon grid - no group bands) */
    vb_i32 cd(vb_i32 stage, int idx, int sub, QTreeWidgetItem *it, const QRect &r, bool sel, vb_i32 *clr, vb_i32 *font,
              vb_i32 *bk = nullptr) const
    {
        static unsigned char b[104];
        memset(b, 0, sizeof b);
        vb_i32 v[12] = { stage, sw->h, r.left(), r.top(), r.left() + r.width(), r.top() + r.height(), idx, sel ? 1 : 0,
                         it ? it->data(0, Qt::UserRole).toInt() : 0, (vb_i32)0xFF000000, (vb_i32)0xFF000000, sub };
        if (stage & 0x20000) {                  /* CDDS_SUBITEM: the colours of the item's stage, as comctl32 carries them */
            if (clr) v[9] = *clr;
            if (bk) v[10] = *bk;
        }
        memcpy(b + 12, v, sizeof v);
        DcState &d = dc_state(sw->h);
        d.font = 0;
        vb_i32 res = (vb_i32)sys_notify(sw, -12, b, sizeof b);
        if (clr) memcpy(clr, b + 48, 4);
        if (bk) memcpy(bk, b + 52, 4);          /* clrTextBk (vbalListView's BackColor of an item) */
        if (font) *font = dc_state(sw->h).font;
        return res;
    }
    void custom_draw(QStyleOptionViewItem &c, const QModelIndex &i) const
    {
        cdbk = QColor();
        if (!sw || sw->cls != "syslistview32" || sw->quiet) return;
        auto *t = sys_tree(sw);
        if (!t || !t->isVisible()) return;
        QPointer<SysWnd> keep(sw);
        if (prepaint < 0) prepaint = (int)cd(1, -1, 0, nullptr, t->viewport()->rect(), false, nullptr, nullptr);   /* CDDS_PREPAINT */
        if (!keep || !(prepaint & 0x20)) return;
        QTreeWidgetItem *it = i.parent().isValid() ? nullptr : t->topLevelItem(i.row());   /* (the rows: top-level items) */
        if (!it) return;
        int idx = lv_idx(sw, t, it);
        bool sel = it->isSelected();
        if (i.column() == 0 || lastrow != idx) {   /* CDDS_ITEMPREPAINT: once a row (with its first cell) */
            lastrow = idx;
            rowres = cd(0x10001, idx, 0, it, c.rect, sel, &rowclr, &rowfont, &rowbk);
            if (!keep) return;
        }
        vb_i32 clr = rowclr, font = (rowres & 2) ? rowfont : 0, bk = rowbk;
        if (rowres & 0x20) {                    /* CDDS_ITEMPREPAINT | CDDS_SUBITEM */
            vb_i32 sf = 0;
            vb_i32 r = cd(0x30001, idx, i.column(), it, c.rect, sel, &clr, &sf, &bk);
            if (!keep) return;
            /* the font: the subitem's (CDRF_NEWFONT), else the one the item's stage selected into the hdc (vbalListView
               selects an item's font and asks for the subitems: Windows draws it in that font) */
            font = (r & 2) && sf ? sf : rowfont;
        }
        if (!sel && clr != (vb_i32)0xFF000000 && clr != -1) {
            QColor q((clr & 0xFF), (clr >> 8) & 0xFF, (clr >> 16) & 0xFF);
            c.palette.setColor(QPalette::Text, q);
        }
        if (!sel && bk != (vb_i32)0xFF000000 && bk != -1) cdbk = QColor((bk & 0xFF), (bk >> 8) & 0xFF, (bk >> 16) & 0xFF);
        if (font) if (GdiObj *f = gdi_of(font)) if (f->type == 5) c.font = f->font;
    }
    static QString head(const QModelIndex &i) { return i.sibling(i.row(), 0).data(Qt::UserRole + 11).toString(); }
    static QString link(const QModelIndex &i) { return i.sibling(i.row(), 0).data(Qt::UserRole + 12).toString(); }
    QSize sizeHint(const QStyleOptionViewItem &o, const QModelIndex &i) const override
    {
        QSize z = QStyledItemDelegate::sizeHint(o, i);
        if (!bands) return z;
        z.setHeight(std::max(z.height(), 17));
        if (!head(i).isEmpty()) z.rheight() += LV_GROUP_HEAD;
        if (!link(i).isEmpty()) z.rheight() += LV_GROUP_LINK;
        return z;
    }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override
    {
        QStyleOptionViewItem c(o);
        QString h = bands ? head(i) : QString(), l = bands ? link(i) : QString();
        QColor base = o.palette.color(QPalette::Base);
        /* (the bands across the whole row, painted with the first column: the cells after it paint below them) */
        int right = o.widget ? std::max(o.rect.right(), o.widget->width() + 2000) : o.rect.right();
        if (!h.isEmpty()) {
            QRect band(o.rect.left(), o.rect.top(), right - o.rect.left(), LV_GROUP_HEAD);
            if (i.column() == 0) {
                p->save();
                p->fillRect(band, base);
                int y = band.top() + band.height() / 2 + 2;
                QFont f = o.font; f.setPointSizeF(f.pointSizeF() > 0 ? f.pointSizeF() * 1.1 : 9);
                p->setFont(f);
                p->setPen(QColor(0x1E, 0x39, 0x87));
                QFontMetrics fm(f);
                p->drawText(QPoint(band.left() + 10, y + fm.ascent() / 2 - 1), h);
                int x = band.left() + 10 + fm.horizontalAdvance(h) + 8;
                p->setPen(QColor(0xE2, 0xE2, 0xE2));
                p->drawLine(x, y, band.right(), y);
                p->restore();
            }
            c.rect.setTop(o.rect.top() + LV_GROUP_HEAD);
        }
        if (!l.isEmpty()) {
            QRect band(o.rect.left(), o.rect.bottom() - LV_GROUP_LINK + 1, right - o.rect.left(), LV_GROUP_LINK);
            if (i.column() == 0) {
                p->fillRect(band, base);
                p->save();
                p->setPen(QColor(0x00, 0x66, 0xCC));
                QFont f = o.font; f.setUnderline(true); p->setFont(f);
                p->drawText(band.adjusted(14, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, l);
                p->restore();
            }
            c.rect.setBottom(o.rect.bottom() - LV_GROUP_LINK);
        }
        custom_draw(c, i);
        if (cdbk.isValid()) p->fillRect(c.rect, cdbk);   /* (QStyledItemDelegate takes the background of the model) */
        QStyledItemDelegate::paint(p, c, i);
        if (bands && sw && (sw->lvex & 1)) {
            p->save();
            p->setPen(QColor(0xD0, 0xD0, 0xD0));
            p->drawLine(c.rect.topRight(), c.rect.bottomRight());
            p->drawLine(c.rect.bottomLeft(), c.rect.bottomRight());
            p->restore();
        }
    }
    bool editorEvent(QEvent *e, QAbstractItemModel *m, const QStyleOptionViewItem &o, const QModelIndex &i) override
    {
        if (sw && e->type() == QEvent::MouseButtonRelease && !link(i).isEmpty()) {
            QPoint pt = ev_pos(static_cast<QMouseEvent *>(e)).toPoint();
            if (pt.y() > o.rect.bottom() - LV_GROUP_LINK) {   /* the link: the whole group */
                vb_i32 gid = i.sibling(i.row(), 0).data(Qt::UserRole + 10).toInt();
                for (auto &g : sw->groups) if (g.id == gid) g.all = true;
                lv_groups_schedule(sw);
                return true;
            }
        }
        return QStyledItemDelegate::editorEvent(e, m, o, i);
    }
};
static void lv_grid_delegate(QListView *g, SysWnd *s) { auto *d = new LvGridDelegate(g, s); d->bands = false; g->setItemDelegate(d); }
/* LV_VIEW_TILE (LVM_SETVIEW 4): each row its text and, in a second line in grey, that of its first subitem (the
   columns of the tile: fafalone's ucPrinterComboEx shows the info tip of a printer there); that text as its tooltip */
class LvTileDelegate : public QStyledItemDelegate {
public:
    LvGridDelegate *cdh = nullptr;              /* NM_CUSTOMDRAW of the tiles (vbalListView: an item's colours, font) */
    explicit LvTileDelegate(QObject *parent, SysWnd *s = nullptr) : QStyledItemDelegate(parent)
    {
        if (s) { cdh = new LvGridDelegate(this, s); cdh->bands = false; }
    }
    /* the lines under the text: the subitems of LVM_SETTILEINFO (UserRole + 13), else the first one; at most the
       cLines of LVM_SETTILEVIEWINFO (the list's "lvtilelines") */
    static QStringList subs(const QModelIndex &i)
    {
        QStringList r;
        QVariant cv = i.sibling(i.row(), 0).data(Qt::UserRole + 13);
        QList<int> cols;
        if (cv.isValid()) for (const QVariant &c : cv.toList()) cols << c.toInt(); else cols << 1;
        int max = 99;
        if (const QAbstractItemModel *m = i.model()) if (auto *t = qobject_cast<QTreeWidget *>(m->parent())) {
            QVariant ln = t->property("lvtilelines");
            if (ln.isValid()) max = ln.toInt();
        }
        for (int c : cols) {
            if (r.size() >= max) break;
            QString x = i.sibling(i.row(), c).data().toString().simplified();
            if (!x.isEmpty()) r << x;
        }
        return r;
    }
    static QString sub(const QModelIndex &i) { QStringList l = subs(i); return l.isEmpty() ? QString() : l[0]; }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override
    {
        QStringList sl = subs(i);
        if (sl.isEmpty()) { QStyledItemDelegate::paint(p, o, i); return; }
        QStyleOptionViewItem opt(o);
        initStyleOption(&opt, i);
        if (cdh) { cdh->custom_draw(opt, i); if (cdh->cdbk.isValid()) opt.backgroundBrush = cdh->cdbk; }
        QString main = opt.text;
        opt.text = QString();
        const QWidget *w = opt.widget;
        QStyle *st = w ? w->style() : QApplication::style();
        st->drawControl(QStyle::CE_ItemViewItem, &opt, p, w);
        QRect tr = st->subElementRect(QStyle::SE_ItemViewItemText, &opt, w);
        /* (selected in a list without the focus: the style may draw no highlight - the text in its normal colours then,
           not white on white: Krool's ListView3, its first tile) */
        bool sel = (opt.state & QStyle::State_Selected) && (!w || w->hasFocus() || (opt.state & QStyle::State_Active && w->isActiveWindow() && w->hasFocus()));
        QFontMetrics fm(opt.font);
        int n = 1 + (int)sl.size();
        int lh = fm.height(), y = tr.top() + std::max(0, (tr.height() - n * lh) / 2);
        p->save();
        p->setFont(opt.font);
        p->setPen(opt.palette.color(QPalette::Normal, sel ? QPalette::HighlightedText : QPalette::Text));
        p->drawText(QRect(tr.left(), y, tr.width(), lh), Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(main, Qt::ElideRight, tr.width()));
        p->setPen(sel ? opt.palette.color(QPalette::Normal, QPalette::HighlightedText) : QColor(0x6D, 0x6D, 0x6D));   /* (comctl32: grey) */
        for (int k = 0; k < sl.size(); k++)
            p->drawText(QRect(tr.left(), y + (k + 1) * lh, tr.width(), lh), Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(sl[k], Qt::ElideRight, tr.width()));
        p->restore();
    }
    QSize sizeHint(const QStyleOptionViewItem &o, const QModelIndex &i) const override
    {
        QSize z = QStyledItemDelegate::sizeHint(o, i);
        int n = (int)subs(i).size();
        if (n) z.setHeight(std::max(z.height(), (1 + n) * QFontMetrics(o.font).height() + 6));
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
/* (16/12/2026) NM_CUSTOMDRAW of a tree view: NMTVCUSTOMDRAW (NMCUSTOMDRAW: NMHDR, dwDrawStage 12, hdc 16, rc 20,
   dwItemSpec 36 - the HTREEITEM, uItemState 40, lItemlParam 44; clrText 48, clrTextBk 52, iLevel 56). CDDS_PREPAINT
   once (CDRF_NOTIFYITEMDRAW 0x20), CDDS_ITEMPREPAINT each row (the colours and the font: CDRF_NEWFONT 2;
   CDRF_SKIPDEFAULT 4), CDDS_ITEMPOSTPAINT when it asked (CDRF_NOTIFYPOSTPAINT 0x10): the program draws into the hdc,
   the tree's own picture (odg, its viewport's coordinates as TVM_GETITEMRECT) over the row as it was drawn -
   vbAccelerator's ColumnTreeView draws its columns so */
static vb_i32 tv_handle(QTreeWidgetItem *it);
class TvCdDelegate : public QStyledItemDelegate {
public:
    QPointer<SysWnd> sw;
    mutable int prepaint = -1;
    TvCdDelegate(QObject *parent, SysWnd *s) : QStyledItemDelegate(parent), sw(s) {}
    static QTreeWidgetItem *item_of(QTreeWidget *t, const QModelIndex &i)   /* (itemFromIndex: protected in Qt 5) */
    {
        if (!i.isValid()) return nullptr;
        if (!i.parent().isValid()) return t->topLevelItem(i.row());
        QTreeWidgetItem *p = item_of(t, i.parent());
        return p ? p->child(i.row()) : nullptr;
    }
    vb_i32 cd(vb_i32 stage, QTreeWidgetItem *it, const QRect &r, vb_i32 state, vb_i32 *clr, vb_i32 *bk, vb_i32 *font) const
    {
        static unsigned char b[60];
        memset(b, 0, sizeof b);
        int lev = 0;
        for (QTreeWidgetItem *q = it ? it->parent() : nullptr; q; q = q->parent()) lev++;
        vb_i32 v[12] = { stage, sw->h, r.left(), r.top(), r.right() + 1, r.bottom() + 1, it ? tv_handle(it) : 0, state,
                         it ? it->data(0, Qt::UserRole).toInt() : 0, clr ? *clr : 0, bk ? *bk : 0, lev };
        memcpy(b + 12, v, sizeof v);
        DcState &d = dc_state(sw->h);
        d.font = 0;
        vb_i32 res = (vb_i32)sys_notify(sw, -12, b, sizeof b);
        if (clr) memcpy(clr, b + 48, 4);
        if (bk) memcpy(bk, b + 52, 4);
        if (font) *font = dc_state(sw->h).font;
        return res;
    }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override
    {
        QTreeWidget *t = sw ? sys_tree(sw) : nullptr;
        QTreeWidgetItem *it = t && i.column() == 0 ? item_of(t, i) : nullptr;
        if (!it || sw->quiet || !t->isVisible()) { QStyledItemDelegate::paint(p, o, i); return; }
        QPointer<SysWnd> keep(sw);
        if (prepaint < 0) prepaint = (int)cd(1, nullptr, t->viewport()->rect(), 0, nullptr, nullptr, nullptr);   /* CDDS_PREPAINT */
        if (!keep) return;
        if (!(prepaint & 0x20)) { QStyledItemDelegate::paint(p, o, i); return; }
        QStyleOptionViewItem c(o);
        initStyleOption(&c, i);
        bool sel = o.state & QStyle::State_Selected, focus = t->currentItem() == it && t->hasFocus();
        vb_i32 state = (sel ? 1 : 0) | (focus ? 0x10 : 0) | ((o.state & QStyle::State_MouseOver) ? 0x40 : 0);
        QColor tx0 = c.palette.color(sel ? QPalette::HighlightedText : QPalette::Text), bk0 = sel ? c.palette.color(QPalette::Highlight) : c.palette.color(QPalette::Base);
        vb_i32 clr = (vb_i32)vbcolor(tx0.rgb()), bk = (vb_i32)vbcolor(bk0.rgb()), font = 0;
        QRect row(0, o.rect.top(), t->viewport()->width(), o.rect.height());
        vb_i32 res = cd(0x10001, it, row, state, &clr, &bk, &font);   /* CDDS_ITEMPREPAINT */
        if (!keep) return;
        QColor tx = qcolor(clr & 0xFFFFFF), bg = qcolor(bk & 0xFFFFFF);
        if (tx != tx0) { c.palette.setColor(QPalette::Text, tx); c.palette.setColor(QPalette::HighlightedText, tx); }
        if (bg != bk0 && bk != -1) { if (sel) c.palette.setColor(QPalette::Highlight, bg); else c.backgroundBrush = bg; }
        if ((res & 2) && font) if (GdiObj *f = gdi_of(font)) if (f->type == 5) c.font = f->font;
        bool post = res & 0x10;
        if (!post) {
            if (!(res & 4)) { const QWidget *w = c.widget; (w ? w->style() : QApplication::style())->drawControl(QStyle::CE_ItemViewItem, &c, p, w); }
            return;
        }
        /* the row as drawn, in the tree's picture; the program's drawing over it; the picture into the row */
        int W = std::max(1, t->viewport()->width()), H = std::max(1, t->viewport()->height());
        if (!sw->odg) {
            sw->odg = new Gfx();
            sw->odg->w = sw; sw->odg->scalemode = 3;
            sw->setProperty("vbapigfx", (qulonglong)(quintptr)sw->odg);
        }
        if (sw->odg->pw != W || sw->odg->ph != H) gfx_resize(sw->odg, W, H);
        {
            QPainter q(&sw->odg->img);
            q.fillRect(row, c.palette.color(QPalette::Base));
            if (!(res & 4)) {
                const QWidget *w = c.widget;
                (w ? w->style() : QApplication::style())->drawControl(QStyle::CE_ItemViewItem, &c, &q, w);
            }
        }
        cd(0x10002, it, row, state, &clr, &bk, nullptr);   /* CDDS_ITEMPOSTPAINT */
        if (!keep) return;
        /* (from the cell on: what is left of it - the lines and buttons of the tree - is the view's) */
        QRect into(o.rect.left(), row.top(), row.right() - o.rect.left() + 1, row.height());
        p->drawImage(into, sw->odg->img, into);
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
    QTreeWidgetItem *it = row >= 0 ? lv_at(s, t, row) : nullptr;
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
    if (ok && keep && row >= 0 && row < t->topLevelItemCount()) lv_at(s, t, row)->setText(0, tx);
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
    QTreeWidgetItem *it = lv_at(s, t, row);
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
    /* an LVITEM of comctl32 6 with LVIF_COLUMNS 0x200 (cColumns, puColumns after iGroupId: vbalListView's tiles): 52 bytes */
    if (lp && (msg == 0x1006 || msg == 0x1005 || msg == 0x104C || msg == 0x104B || msg == 0x1007 || msg == 0x104D)) {
        vb_i32 m; memcpy(&m, lp, 4);
        if (m & 0x200) { unsigned char *l2 = sys_lp(lpa, 52); if (l2) lp = l2; }
    }
    vb_i64 lv = lpa ? A(lpa) : 0;
    bool wide = false;
    /* an LVCOLUMN of 8 fields (32 bytes: Krool's ListView) reads as one of 24 at least */
    if (!lp && (msg == 0x1061 || msg == 0x101B || msg == 0x105F || msg == 0x1019 || msg == 0x1060 || msg == 0x101A)) lp = sys_lp(lpa, 24);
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
        if (t->property("lvview").isValid() && t->property("lvview").toInt() != 1)   /* (a view other than the details: the
                                                                                         columns stay hidden, as LVM_SETVIEW has them) */
            for (int i = 1; i < t->columnCount(); i++) t->setColumnHidden(i, true);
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
        for (int i = 0; i < t->topLevelItemCount(); i++) shift(lv_at(s, t, i));
        if (n - 1 <= 0) {                       /* the last column: none again (HDM_GETITEMCOUNT 0) */
            t->setColumnCount(1); t->setHeaderLabels(QStringList() << QString()); t->setProperty("lvcols", false);
            hd_set_lparams(t, QList<int>());
            return 1;
        }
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
        if (s->lvordered) {                     /* (the group view: its index in lvord, its row by its group soon) */
            s->lvord.insert(s->lvord.begin() + row, it);
            t->addTopLevelItem(it);
            lv_groups_schedule(s);
        } else t->insertTopLevelItem(row, it);
        lv_set_item(s, it, lp, wide, true);
        s->quiet = false;
        lv_notify_item(s, -102, row, 0, 0, 0);   /* LVN_INSERTITEM */
        return row;
    }
    case 0x104C: wide = true; [[fallthrough]];
    case 0x1006: {                              /* LVM_SETITEMA / W */
        if (!lp) return 0;
        vb_i32 row; memcpy(&row, lp + 4, 4);
        QTreeWidgetItem *it = lv_at(s, t, row);
        if (!it) return 0;
        lv_set_item(s, it, lp, wide, false);
        return 1;
    }
    case 0x1074: wide = true; [[fallthrough]];
    case 0x102E: {                              /* LVM_SETITEMTEXTA / W (wp: the item; LVITEM: iSubItem, pszText) */
        QTreeWidgetItem *it = lv_at(s, t, (int)wp);
        if (!it || !lp) return 0;
        vb_i32 mask = 1; unsigned char c[40]; memcpy(c, lp, 40); memcpy(c, &mask, 4);
        lv_set_item(s, it, c, wide, false);
        return 1;
    }
    case 0x1053: wide = true; [[fallthrough]];
    case 0x100D: {                              /* LVM_FINDITEMA / W (iStart, LVFINDINFO: flags, psz, lParam, pt, vkDirection):
                                                   LVFI_PARAM 1, LVFI_STRING 2, LVFI_PARTIAL 8, LVFI_WRAP 0x20 - the index, -1
                                                   (vbalListView finds its items by their lParam) */
        unsigned char *fi = sys_lp(lpa, 12);
        if (!fi) return -1;
        vb_i32 fl, psz, lpar; memcpy(&fl, fi, 4); memcpy(&psz, fi + 4, 4); memcpy(&lpar, fi + 8, 4);
        int n = t->topLevelItemCount(), start = (int)wp < -1 ? -1 : (int)wp;
        QString want = (fl & 0x0A) ? sys_ptext(psz, wide) : QString();
        for (int k = 1; k <= n; k++) {
            int i = start + k;
            if (i >= n) { if (!(fl & 0x20)) break; i -= n; }
            QTreeWidgetItem *it = lv_at(s, t, i);
            if (!it) continue;
            if (fl & 1) { if (it->data(0, Qt::UserRole).toInt() == lpar) return i; continue; }
            if (fl & 0x0A) {
                QString x = it->text(0);
                if ((fl & 8) ? x.startsWith(want, Qt::CaseInsensitive) : !x.compare(want, Qt::CaseInsensitive)) return i;
            }
        }
        return -1;
    }
    case 0x104B: wide = true; [[fallthrough]];
    case 0x1005: {                              /* LVM_GETITEMA / W */
        if (!lp) return 0;
        vb_i32 row; memcpy(&row, lp + 4, 4);
        QTreeWidgetItem *it = lv_at(s, t, row);
        if (!it) return 0;
        lv_get_item(s, it, lp, wide);
        return 1;
    }
    case 0x1073: wide = true; [[fallthrough]];
    case 0x102D: {                              /* LVM_GETITEMTEXTA / W: the length */
        QTreeWidgetItem *it = lv_at(s, t, (int)wp);
        if (!it || !lp) return 0;
        vb_i32 sub, ptext, cap; memcpy(&sub, lp + 8, 4); memcpy(&ptext, lp + 20, 4); memcpy(&cap, lp + 24, 4);
        /* a text of the program (LPSTR_TEXTCALLBACK, a subitem never set): comctl32 asks for it (LVN_GETDISPINFO) - the
           texts Krool's sort compares, before lv_cb_fill came */
        if (sub >= 0 && sub < t->columnCount() && !(s->style & 0x1000) &&
            (it->data(sub, Qt::UserRole + 2).toBool() || (sub > 0 && !it->data(sub, Qt::UserRole + 3).toBool()))) {
            QPointer<SysWnd> sp(s);
            lv_cell(s, it, (int)wp, sub, 1);
            if (!sp) return 0;
        }
        QString v = sub >= 0 && sub < t->columnCount() ? it->text(sub) : QString();
        sys_ptext_out(ptext, cap, v, wide);
        return std::min((int)v.size(), std::max(0, cap - 1));
    }
    case 0x1008: {                              /* LVM_DELETEITEM: LVN_ITEMCHANGING, LVN_DELETEITEM as Windows */
        if (wp < 0 || wp >= t->topLevelItemCount()) return 0;
        lv_notify_item(s, -100, (int)wp, 0, 0, 8);
        lv_notify_item(s, -103, (int)wp, 0, 0, 0);
        s->quiet = true;
        if (s->lvordered) {
            QTreeWidgetItem *it = lv_at(s, t, (int)wp);
            if (it) { s->lvord.erase(s->lvord.begin() + wp); delete t->takeTopLevelItem(t->indexOfTopLevelItem(it)); }
            lv_groups_schedule(s);
        } else delete t->takeTopLevelItem((int)wp);
        s->quiet = false;
        return 1;
    }
    case 0x1009: {                              /* LVM_DELETEALLITEMS: LVN_DELETEALLITEMS; FALSE: LVN_DELETEITEM of each */
        if (!lv_notify_item(s, -104, -1, 0, 0, 0)) for (int i = 0; i < t->topLevelItemCount(); i++) lv_notify_item(s, -103, i, 0, 0, 0);
        s->quiet = true; t->clear(); s->lvord.clear(); s->quiet = false;
        return 1;
    }
    case 0x1004:                                /* LVM_GETITEMCOUNT */
        if (getenv("LBLV_DEBUG") && t->topLevelItemCount()) {
            QTreeWidgetItem *i0 = lv_at(s, t, 0);
            QPalette pl = t->palette();
            fprintf(stderr, "lvdump %d style %s sel0 %d cur0 %d focus %d active %d hl %06x hlt %06x text0 [%s] fg0 %06x bg0 valid %d deleg %s\n",
                    (int)s->h, qPrintable(t->style()->objectName()), i0->isSelected(), t->currentItem() == i0, t->hasFocus(),
                    t->isActiveWindow(), pl.color(QPalette::Highlight).rgb() & 0xFFFFFF, pl.color(QPalette::HighlightedText).rgb() & 0xFFFFFF,
                    qPrintable(i0->text(0)), i0->foreground(0).color().rgb() & 0xFFFFFF, i0->background(0).style() != Qt::NoBrush,
                    t->itemDelegate()->metaObject()->className());
        }
        return t->topLevelItemCount();
    case 0x1032: return t->selectedItems().size();   /* LVM_GETSELECTEDCOUNT */
    case 0x100C: {                              /* LVM_GETNEXTITEM (wp: after; LVNI_FOCUSED 1, LVNI_SELECTED 2) */
        int fl = (int)(lv & 0xFFFF);
        if ((fl & 0x10) && s->lvordered) {      /* LVNI_VISIBLEORDER in the group view: the rows as shown */
            QTreeWidgetItem *from = wp >= 0 ? lv_at(s, t, (int)wp) : nullptr;
            for (int r = from ? t->indexOfTopLevelItem(from) + 1 : 0; r < t->topLevelItemCount(); r++) {
                QTreeWidgetItem *it = t->topLevelItem(r);
                if (it->isHidden()) continue;
                if ((fl & 2) && !it->isSelected()) continue;
                if ((fl & 1) && t->currentItem() != it) continue;
                return lv_idx(s, t, it);
            }
            return -1;
        }
        fl &= ~0x10;
        for (int i = (int)wp + 1; i < t->topLevelItemCount(); i++) {
            QTreeWidgetItem *it = lv_at(s, t, i);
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
            QTreeWidgetItem *it = lv_at(s, t, i);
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
        QTreeWidgetItem *it = lv_at(s, t, (int)wp);
        if (!it) return 0;
        vb_i32 st = (it->isSelected() ? 2 : 0) | (t->currentItem() == it ? 1 : 0);
        if (s->lvex & 4) st |= (it->checkState(0) == Qt::Checked ? 2 : 1) << 12;
        return st & (vb_i32)lv;
    }
    case 0x1036: {                              /* LVM_SETEXTENDEDLISTVIEWSTYLE (wp mask, lp style) */
        vb_i32 old = s->lvex, m = wp ? (vb_i32)wp : -1;
        s->lvex = (old & ~m) | ((vb_i32)lv & m);
        t->setSelectionBehavior(QAbstractItemView::SelectRows);
        t->viewport()->update();                /* (LVS_EX_GRIDLINES: LvGridDelegate draws the lines; a style sheet's items
                                                   drew the selection on their own: white text on a pale row) */
        if (s->lvex & 4) for (int i = 0; i < t->topLevelItemCount(); i++) if (!lv_at(s, t, i)->data(0, Qt::CheckStateRole).isValid()) lv_at(s, t, i)->setCheckState(0, Qt::Unchecked);
        return old;
    }
    case 0x1037: return s->lvex;             /* LVM_GETEXTENDEDLISTVIEWSTYLE */
    case 0x1003: {                              /* LVM_SETIMAGELIST (LVSIL_NORMAL 0, SMALL 1, STATE 2) */
        if (wp < 0 || wp > 2) return 0;
        vb_i32 old = s->iml[wp]; s->iml[wp] = (vb_i32)lv;
        if (ImgList *l = iml_of(lv_iml(s))) t->setIconSize(QSize(l->cx, l->cy));
        for (int i = 0; i < t->topLevelItemCount(); i++) {
            QTreeWidgetItem *it = lv_at(s, t, i);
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
    case 0x1013: { QTreeWidgetItem *it = lv_at(s, t, (int)wp); if (it) t->scrollToItem(it); if (it) if (QListView *g = lv_grid_shown(t)) g->scrollTo(t->model()->index((int)wp, 0)); return it ? 1 : 0; }   /* LVM_ENSUREVISIBLE */
    case 0x1028: { int rh = t->topLevelItemCount() ? std::max(1, t->visualItemRect(lv_at(s, t, 0)).height()) : 18; return std::max(1, t->viewport()->height() / rh); }   /* LVM_GETCOUNTPERPAGE */
    case 0x1027: { QTreeWidgetItem *it = t->itemAt(0, 0); return it ? lv_idx(s, t, it) : 0; }   /* LVM_GETTOPINDEX */
    case 0x100E: {                              /* LVM_GETITEMRECT (wp: the item; RECT.left: LVIR_BOUNDS 0, ICON 1,
                                                   LABEL 2, SELECTBOUNDS 3): in the client area of the list */
        QTreeWidgetItem *it = lv_at(s, t, (int)wp);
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
        if (it->data(0, Qt::UserRole + 11).isValid()) r.setTop(r.top() + LV_GROUP_HEAD);   /* (the group's header / link) */
        if (it->data(0, Qt::UserRole + 12).isValid()) r.setBottom(r.bottom() - LV_GROUP_LINK);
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
        if (s->style & 0x1000) lv_virtual_schedule(s);   /* (the rows in sight: lv_virtual_fill) */
        return 1;
    }
    case 0x1015: case 0x102A:                   /* LVM_REDRAWITEMS, LVM_UPDATE: owner data again; the cells of the program */
        if (s->style & 0x1000) {
            int a = msg == 0x1015 ? (int)wp : 0, b = msg == 0x1015 ? (int)lv : t->topLevelItemCount() - 1;
            if (msg == 0x102A) a = b = (int)wp;
            for (int i = std::max(0, a); i <= b && i < t->topLevelItemCount(); i++) lv_at(s, t, i)->setData(0, Qt::UserRole + 9, QVariant());
            lv_virtual_schedule(s);
        }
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
            QTreeWidgetItem *it = lv_at(s, t, i);
            if (it->data(0, Qt::UserRole + 1).isValid()) it->setIcon(0, sys_icon(lv_iml(s), it->data(0, Qt::UserRole + 1).toInt()));
        }
        QAbstractItemDelegate *was = t->itemDelegateForColumn(0);
        if (wp == 4) { if (!dynamic_cast<LvTileDelegate *>(was)) t->setItemDelegateForColumn(0, new LvTileDelegate(t, s)); }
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
        /* (the items stay in their places while the program compares: LVM_SORTITEMSEX gives indices, which Krool's
           compare reads with LVM_GETITEMTEXT; then they go in the new order) */
        int n = t->topLevelItemCount();
        std::vector<int> idx((size_t)n);
        std::vector<vb_i32> lps((size_t)n);
        for (int i = 0; i < n; i++) { idx[(size_t)i] = i; lps[(size_t)i] = lv_at(s, t, i)->data(0, Qt::UserRole).toInt(); }
        QPointer<SysWnd> sp(s);
        std::stable_sort(idx.begin(), idx.end(), [&](int a, int b) {
            if (!sp) return false;
            vb_i32 args[3] = { msg == 0x1051 ? a : lps[(size_t)a], msg == 0x1051 ? b : lps[(size_t)b], (vb_i32)wp };
            vb_i32 c = (vb_i32)vb_callback(proc, 3, args);   /* (a Long: -1 as 32 bits) */
            static int dbg = getenv("LBLV_DEBUG") ? 8 : 0;
            if (dbg > 0) { dbg--; fprintf(stderr, "lvsort %d %d -> %d [%s][%s] ordered %d\n", a, b, c, qPrintable(lv_at(s, t, a)->text(0)), qPrintable(lv_at(s, t, b)->text(0)), s->lvordered); }
            return c < 0;
        });
        if (!sp || t->topLevelItemCount() != n) return 0;
        if (s->lvordered) {                     /* (the group view: the indices in the new order, the rows by group) */
            std::vector<QTreeWidgetItem *> o;
            for (int i : idx) o.push_back(s->lvord[(size_t)i]);
            s->lvord = o;
            lv_groups_apply(s);
            return 1;
        }
        QTreeWidgetItem *cur = t->currentItem();
        QList<QTreeWidgetItem *> sel = t->selectedItems();
        std::vector<QTreeWidgetItem *> items;
        s->quiet = true;
        while (t->topLevelItemCount()) items.push_back(t->takeTopLevelItem(0));
        for (int i : idx) t->addTopLevelItem(items[(size_t)i]);
        for (QTreeWidgetItem *it : sel) it->setSelected(true);
        if (cur) t->setCurrentItem(cur, 0, QItemSelectionModel::NoUpdate);
        s->quiet = false;
        return 1;
    }
    /* the tiles: LVTILEINFO (cbSize, iItem, cColumns, puColumns, piColFmt) - the subitems under an item's text;
       LVTILEVIEWINFO (cbSize, dwMask, dwFlags, sizeTile, cLines, rcLabelMargin) - LVTVIM_COLUMNS 2: cLines */
    case 0x10A4: {                              /* LVM_SETTILEINFO */
        unsigned char *ti = sys_lp(lpa, 16);
        if (!ti) return 0;
        vb_i32 item, nc, pc; memcpy(&item, ti + 4, 4); memcpy(&nc, ti + 8, 4); memcpy(&pc, ti + 12, 4);
        QTreeWidgetItem *it = lv_at(s, t, item);
        if (!it) return 0;
        QVariantList cols;
        const vb_i32 *cv = nc > 0 && nc < 64 ? (const vb_i32 *)vb_ptr_try(pc, nc * 4) : nullptr;
        if (cv) for (int k = 0; k < nc; k++) cols << (int)cv[k];
        it->setData(0, Qt::UserRole + 13, cols);
        if (dynamic_cast<LvTileDelegate *>(t->itemDelegateForColumn(0))) t->doItemsLayout();
        return 1;
    }
    case 0x10A5: {                              /* LVM_GETTILEINFO */
        unsigned char *ti = sys_lp(lpa, 16);
        if (!ti) return 0;
        vb_i32 item; memcpy(&item, ti + 4, 4);
        QTreeWidgetItem *it = lv_at(s, t, item);
        QVariantList cols = it ? it->data(0, Qt::UserRole + 13).toList() : QVariantList();
        vb_i32 nc, pc; memcpy(&nc, ti + 8, 4); memcpy(&pc, ti + 12, 4);
        vb_i32 *cv = nc > 0 && nc < 64 ? (vb_i32 *)vb_ptr_try(pc, nc * 4) : nullptr;
        int k = 0;
        for (; cv && k < nc && k < cols.size(); k++) cv[k] = cols[k].toInt();
        memcpy(ti + 8, &k, 4);
        return 1;
    }
    case 0x10A2: {                              /* LVM_SETTILEVIEWINFO */
        unsigned char *tv = sys_lp(lpa, 24);
        if (!tv) return 0;
        vb_i32 m, ln; memcpy(&m, tv + 4, 4); memcpy(&ln, tv + 20, 4);
        if (m & 2) { t->setProperty("lvtilelines", (int)std::max(0, ln)); if (dynamic_cast<LvTileDelegate *>(t->itemDelegateForColumn(0))) t->doItemsLayout(); }
        return 1;
    }
    case 0x10A3: {                              /* LVM_GETTILEVIEWINFO */
        unsigned char *tv = sys_lp(lpa, 24);
        if (!tv) return 0;
        vb_i32 m; memcpy(&m, tv + 4, 4);
        if (m & 2) { vb_i32 ln = t->property("lvtilelines").isValid() ? t->property("lvtilelines").toInt() : 1; memcpy(tv + 20, &ln, 4); }
        return 1;
    }
    /* the groups: LVGROUP (cbSize, mask, pszHeader, cchHeader, pszFooter, cchFooter, iGroupId, stateMask, state, uAlign
       ... pszSubsetTitle at 88 of the one of 6.10, 96 bytes); LVGF_HEADER 1, LVGF_STATE 4, LVGF_GROUPID 0x10,
       LVGF_SUBSET 0x8000; LVGS_SUBSETED 0x40 */
    case 0x1091: case 0x1093: {                 /* LVM_INSERTGROUP (wp: the place), LVM_SETGROUPINFO (wp: the id) */
        unsigned char *g = sys_lp(lpa, 40);
        if (!g || (s->style & 0x1000)) return -1;
        vb_i32 cb, mask, ph, id, sm, st; memcpy(&cb, g, 4); memcpy(&mask, g + 4, 4); memcpy(&ph, g + 8, 4);
        memcpy(&id, g + 24, 4); memcpy(&sm, g + 28, 4); memcpy(&st, g + 32, 4);
        SysWnd::LvGroup *gr = nullptr;
        if (msg == 0x1093) { for (auto &x : s->groups) if (x.id == (vb_i32)wp) gr = &x; if (!gr) return -1; }
        else {
            if (!(mask & 0x10)) return -1;
            for (auto &x : s->groups) if (x.id == id) return -1;
            SysWnd::LvGroup ng; ng.id = id;
            int at = wp < 0 || wp > (vb_i64)s->groups.size() ? (int)s->groups.size() : (int)wp;
            s->groups.insert(s->groups.begin() + at, ng);
            gr = &s->groups[(size_t)at];
        }
        if (mask & 1) gr->header = sys_ptext(ph, true);
        if (mask & 4) gr->state = (gr->state & ~sm) | (st & sm);
        if ((mask & 0x8000) && cb >= 96) { if (unsigned char *g2 = sys_lp(lpa, 96)) { vb_i32 pt; memcpy(&pt, g2 + 88, 4); gr->subset = sys_ptext(pt, true); } }
        if ((mask & 0x10) && msg == 0x1093) gr->id = id;
        lv_groups_schedule(s);
        if (msg == 0x1093) return gr->id;
        for (size_t i = 0; i < s->groups.size(); i++) if (s->groups[i].id == id) return (vb_i64)i;
        return -1;
    }
    case 0x1095: case 0x1099: {                 /* LVM_GETGROUPINFO (wp: the id), LVM_GETGROUPINFOBYINDEX (wp: the place) */
        unsigned char *g = sys_lp(lpa, 40);
        SysWnd::LvGroup *gr = nullptr;
        if (msg == 0x1099) { if (wp >= 0 && wp < (vb_i64)s->groups.size()) gr = &s->groups[(size_t)wp]; }
        else for (auto &x : s->groups) if (x.id == (vb_i32)wp) gr = &x;
        if (!gr || !g) return msg == 0x1099 ? 0 : -1;
        vb_i32 mask, ph, ch; memcpy(&mask, g + 4, 4); memcpy(&ph, g + 8, 4); memcpy(&ch, g + 12, 4);
        if (mask & 1) sys_ptext_out(ph, ch, gr->header, true);
        if (mask & 0x10) memcpy(g + 24, &gr->id, 4);
        if (mask & 4) { vb_i32 sm; memcpy(&sm, g + 28, 4); vb_i32 st = gr->state & sm; memcpy(g + 32, &st, 4); }
        return msg == 0x1099 ? 1 : gr->id;
    }
    case 0x105C: { for (auto &x : s->groups) if (x.id == (vb_i32)wp) return x.state & (vb_i32)lv; return 0; }   /* LVM_GETGROUPSTATE */
    case 0x1096: {                              /* LVM_REMOVEGROUP: its items in no group */
        for (size_t i = 0; i < s->groups.size(); i++) if (s->groups[i].id == (vb_i32)wp) {
            s->groups.erase(s->groups.begin() + (long)i);
            for (int k = 0; k < t->topLevelItemCount(); k++) if (t->topLevelItem(k)->data(0, Qt::UserRole + 10).toInt() == (vb_i32)wp) t->topLevelItem(k)->setData(0, Qt::UserRole + 10, QVariant());
            lv_groups_schedule(s);
            return (vb_i64)i;
        }
        return -1;
    }
    case 0x10A0: s->groups.clear(); lv_groups_schedule(s); return 0;   /* LVM_REMOVEALLGROUPS */
    case 0x1098: return (vb_i64)s->groups.size();   /* LVM_GETGROUPCOUNT */
    case 0x10A1: { for (auto &x : s->groups) if (x.id == (vb_i32)wp) return 1; return 0; }   /* LVM_HASGROUP */
    case 0x10AF: return s->lvordered ? 1 : 0;   /* LVM_ISGROUPVIEWENABLED */
    case 0x10BE: s->subsetcount = std::max(0, (int)lv); lv_groups_schedule(s); return 1;   /* LVM_SETGROUPSUBSETCOUNT */
    case 0x109B: case 0x109E: return 0;         /* LVM_SETGROUPMETRICS, LVM_SORTGROUPS */
    case 0x109D: {                              /* LVM_ENABLEGROUPVIEW: 1 changed, 0 as it was, -1 not (owner data) */
        if (s->style & 0x1000) return -1;
        bool on = wp != 0;
        if (on == s->lvordered) return 0;
        if (on) {
            s->lvord.clear();
            for (int k = 0; k < t->topLevelItemCount(); k++) s->lvord.push_back(t->topLevelItem(k));
            s->lvordered = true;
            lv_groups_apply(s);
        } else {                                /* the rows in the order of the indices again, no group lines */
            std::vector<QTreeWidgetItem *> o = s->lvord;
            s->lvordered = false;
            s->lvord.clear();
            lv_groups_apply(s);
            QList<QTreeWidgetItem *> sel = t->selectedItems();
            QTreeWidgetItem *cur = t->currentItem();
            s->quiet = true;
            while (t->topLevelItemCount()) t->takeTopLevelItem(0);
            for (QTreeWidgetItem *it : o) t->addTopLevelItem(it);
            for (QTreeWidgetItem *it : sel) it->setSelected(true);
            if (cur) t->setCurrentItem(cur, 0, QItemSelectionModel::NoUpdate);
            s->quiet = false;
        }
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
        vb_i32 row = it ? lv_idx(s, t, it) : -1, col = it ? t->columnAt(x) : -1, fl = it ? 0x6 : 1;   /* LVHT_ONITEM / NOWHERE */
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
    vb_i32 v[9] = { mask, row, col, 0, (mask & 8) ? 0xF000 : 0, (mask & 1) ? ptr : 0, (mask & 1) ? 1024 : 0, -1, lparam };   /* (lParam: as comctl32 gives it) */
    memcpy(b + 12, v, sizeof v);
    sys_notify(s, s->nwide ? -177 : -150, b, sizeof b);
    if ((mask & 8) && col == 0) {               /* LVIF_STATE: the check box (its state image: 1 off, 2 on) */
        vb_i32 st; memcpy(&st, b + 12 + 12, 4);
        s->quiet = true;
        it->setCheckState(0, ((st >> 12) & 0xF) == 2 ? Qt::Checked : Qt::Unchecked);
        s->quiet = false;
    }
    if (mask & 1) {
        vb_i32 rp; memcpy(&rp, b + 12 + 20, 4);   /* (the program may point pszText elsewhere) */
        it->setText(col, rp == -1 ? QString() : sys_ptext(rp ? rp : ptr, s->nwide));
        if (getenv("LBLV_DEBUG")) fprintf(stderr, "lv_cell %d row %d col %d lparam %d -> [%s]\n", (int)s->h, row, col, (int)lparam, qPrintable(it->text(col)));
    }
    if (mask & 2) {                             /* (a subitem's: LVS_EX_SUBITEMIMAGES) */
        vb_i32 im; memcpy(&im, b + 12 + 28, 4);
        if (im >= 0) { it->setData(col, Qt::UserRole + 1, im); it->setIcon(col, sys_icon(lv_iml(s), im)); }
    }
}
static void lv_dispinfo(SysWnd *s, int row)
{
    QTreeWidget *t = sys_tree(s);
    QTreeWidgetItem *it = lv_at(s, t, row);
    if (!it) return;
    QPointer<SysWnd> sp(s);
    for (int col = 0; sp && col < std::max(1, t->columnCount()); col++)
        lv_cell(s, it, row, col, 1 | (col == 0 ? 2 | ((s->lvex & 4) ? 8 : 0) : (s->lvex & 2) ? 2 : 0));   /* (LVS_EX_CHECKBOXES: its state) */
    if (sp) it->setData(0, Qt::UserRole + 9, true);
}
/* owner data: the rows in sight only, as comctl32 asks for them (100000 rows of Krool's demo: not each at once) */
static void lv_virtual_fill(SysWnd *s)
{
    QTreeWidget *t = sys_tree(s);
    if (!t) return;
    s->setProperty("lvvfpend", false);
    int n = t->topLevelItemCount();
    if (!n) return;
    QModelIndex a = t->indexAt(QPoint(2, 2)), b = t->indexAt(QPoint(2, t->viewport()->height() - 2));
    int first = a.isValid() ? a.row() : 0;
    int last = b.isValid() ? b.row() : std::min(n - 1, first + std::max(1, t->viewport()->height() / 14) + 1);
    first = std::max(0, first - 2); last = std::min(n - 1, last + 2);
    QPointer<SysWnd> sp(s);
    for (int r = first; sp && r <= last; r++) {
        QTreeWidgetItem *it = sys_tree(s) ? lv_at(s, sys_tree(s), r) : nullptr;
        if (it && !it->data(0, Qt::UserRole + 9).toBool()) lv_dispinfo(s, r);
    }
    if (sp && getenv("LBLV_DEBUG") && lv_at(s, sys_tree(s), 0)) {
        QTreeWidgetItem *i0 = lv_at(s, sys_tree(s), 0);
        fprintf(stderr, "lvfill %d rows %d-%d row0 [%s][%s] filled %d check %d\n", (int)s->h, first, last, qPrintable(i0->text(0)),
                qPrintable(i0->text(1)), i0->data(0, Qt::UserRole + 9).toBool(), (int)i0->checkState(0));
    }
}
static void lv_virtual_schedule(SysWnd *s)
{
    QTreeWidget *t = sys_tree(s);
    if (!t || !(s->style & 0x1000)) return;
    if (!s->property("lvvfconn").toBool()) {    /* (scrolling and sizing show other rows) */
        s->setProperty("lvvfconn", true);
        QPointer<SysWnd> sp(s);
        QObject::connect(t->verticalScrollBar(), &QScrollBar::valueChanged, s, [sp](int) { if (sp) lv_virtual_schedule(sp); });
        struct Rs : QObject {
            QPointer<SysWnd> s; explicit Rs(SysWnd *w) : QObject(w), s(w) {}
            bool eventFilter(QObject *, QEvent *e) override { if (e->type() == QEvent::Resize && s) lv_virtual_schedule(s); return false; }
        };
        t->viewport()->installEventFilter(new Rs(s));
    }
    if (s->property("lvvfpend").toBool()) return;
    s->setProperty("lvvfpend", true);
    QPointer<SysWnd> sp(s);
    QTimer::singleShot(0, s, [sp]() { if (sp) lv_virtual_fill(sp); });
}
/* the group view: the rows by group (in the order of the groups, each by its indices), the header over the first row
   of each, a subset (LVGS_SUBSETED, LVM_SETGROUPSUBSETCOUNT) its first rows and the link under them; the items of no
   group are not shown (comctl32) */
static void lv_groups_apply(SysWnd *s)
{
    QTreeWidget *t = s ? sys_tree(s) : nullptr;
    if (!t) return;
    s->setProperty("lvgrpend", false);
    int n = t->topLevelItemCount();
    s->quiet = true;
    for (int r = 0; r < n; r++) {
        QTreeWidgetItem *it = t->topLevelItem(r);
        if (it->data(0, Qt::UserRole + 11).isValid()) it->setData(0, Qt::UserRole + 11, QVariant());
        if (it->data(0, Qt::UserRole + 12).isValid()) it->setData(0, Qt::UserRole + 12, QVariant());
        if (it->isHidden()) it->setHidden(false);
    }
    s->quiet = false;
    if (!s->lvordered || (int)s->lvord.size() != n) { t->setUniformRowHeights(true); t->doItemsLayout(); return; }
    if (!dynamic_cast<LvGridDelegate *>(t->itemDelegate())) {
        QAbstractItemDelegate *was = t->itemDelegate();
        t->setItemDelegate(new LvGridDelegate(t, s));
        if (was && was->parent() == t) was->deleteLater();
    }
    t->setUniformRowHeights(false);
    std::map<vb_i32, int> pos;
    for (size_t g = 0; g < s->groups.size(); g++) pos[s->groups[g].id] = (int)g;
    auto gpos = [&](QTreeWidgetItem *it) {
        QVariant v = it->data(0, Qt::UserRole + 10);
        auto f = v.isValid() ? pos.find(v.toInt()) : pos.end();
        return f == pos.end() ? INT_MAX : f->second;
    };
    std::vector<int> order((size_t)n);
    for (int i = 0; i < n; i++) order[(size_t)i] = i;
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return gpos(s->lvord[(size_t)a]) < gpos(s->lvord[(size_t)b]); });
    bool same = true;
    for (int r = 0; r < n && same; r++) if (t->topLevelItem(r) != s->lvord[(size_t)order[(size_t)r]]) same = false;
    s->quiet = true;
    if (!same) {
        QList<QTreeWidgetItem *> sel = t->selectedItems();
        QTreeWidgetItem *cur = t->currentItem();
        while (t->topLevelItemCount()) t->takeTopLevelItem(0);
        for (int i : order) t->addTopLevelItem(s->lvord[(size_t)i]);
        for (QTreeWidgetItem *it : sel) it->setSelected(true);
        if (cur) t->setCurrentItem(cur, 0, QItemSelectionModel::NoUpdate);
    }
    int r = 0;
    while (r < n) {
        QTreeWidgetItem *first = t->topLevelItem(r);
        int gp = gpos(first), e = r;
        while (e < n && gpos(t->topLevelItem(e)) == gp) e++;
        if (gp == INT_MAX) { for (int k = r; k < e; k++) t->topLevelItem(k)->setHidden(true); r = e; continue; }
        const SysWnd::LvGroup &g = s->groups[(size_t)gp];
        first->setData(0, Qt::UserRole + 11, g.header.isEmpty() ? QString(" ") : g.header);
        if ((g.state & 0x40) && s->subsetcount > 0 && !g.all && e - r > s->subsetcount) {
            for (int k = r + s->subsetcount; k < e; k++) t->topLevelItem(k)->setHidden(true);
            t->topLevelItem(r + s->subsetcount - 1)->setData(0, Qt::UserRole + 12, g.subset.isEmpty() ? QString("Show all") : g.subset);
        }
        r = e;
    }
    s->quiet = false;
    t->doItemsLayout();
    t->viewport()->update();
}
static void lv_groups_schedule(SysWnd *s)
{
    if (!s || !sys_tree(s) || s->property("lvgrpend").toBool()) return;
    s->setProperty("lvgrpend", true);
    QPointer<SysWnd> sp(s);
    QTimer::singleShot(0, s, [sp]() { if (sp) lv_groups_apply(sp); });
}
static void lv_cb_fill(SysWnd *s)
{
    QTreeWidget *t = sys_tree(s);
    if (!t || (s->style & 0x1000)) return;
    s->setProperty("lvcbpend", false);
    QPointer<SysWnd> sp(s);
    int cols = std::max(1, t->columnCount());
    for (int row = 0; sp && row < t->topLevelItemCount(); row++) {
        QTreeWidgetItem *it = lv_at(s, t, row);
        for (int col = 0; sp && it && col < cols; col++) {
            vb_i32 mask = 0;
            if (it->data(col, Qt::UserRole + 2).toBool() || (col > 0 && !it->data(col, Qt::UserRole + 3).toBool())) mask |= 1;
            if (it->data(col, Qt::UserRole + 5).toBool()) mask |= 2;   /* (I_IMAGECALLBACK: of a subitem too) */
            if (mask) lv_cell(s, it, row, col, mask);
            if (sp) it = lv_at(s, sys_tree(s), row);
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
/* (16/12/2026) a SysHeader32 of its own (vbAccelerator's cHeaderControl: the ColumnTreeView, SGrid 2): a QTreeWidget
   that shows only its header. HDITEM (mask 0, cxy 4, pszText 8, hbm 12, cchTextMax 16, fmt 20, lParam 24, iImage 28,
   iOrder 32): HDI_WIDTH 1, TEXT 2, FORMAT 4, LPARAM 8, BITMAP 0x10, IMAGE 0x20, ORDER 0x80; HDF_LEFT 0, RIGHT 1,
   CENTER 2, IMAGE 0x800, STRING 0x4000, OWNERDRAW 0x8000. Its notices (NMHEADER: NMHDR, iItem, iButton, pitem):
   HDN_ITEMCHANGING -300 / W -320, ITEMCHANGED -301 / -321, ITEMCLICK -302 / -322, ITEMDBLCLICK -303 / -323,
   DIVIDERDBLCLICK -305 / -325, BEGINTRACK -306 / -326, ENDTRACK -307 / -327, TRACK -308 / -328, ENDDRAG -311 */
static int hd_count(QTreeWidget *t) { return t->property("hdn").toInt(); }
static QList<int> hd_list(QTreeWidget *t, const char *name) { QList<int> l; for (const QVariant &v : t->property(name).toList()) l << v.toInt(); return l; }
static void hd_set_list(QTreeWidget *t, const char *name, const QList<int> &l) { QVariantList v; for (int x : l) v << x; t->setProperty(name, v); }
static bool hd_user(SysWnd *s) { return s->property("hdpress").toBool(); }
static vb_i64 hd_notify(SysWnd *s, vb_i32 code_a, vb_i32 code_w, int item, int width)
{
    static unsigned char b[24], hdi[48];
    memset(b, 0, sizeof b); memset(hdi, 0, sizeof hdi);
    vb_i32 it = item, pi = 0;
    if (width >= 0) { vb_i32 m = 1; memcpy(hdi, &m, 4); memcpy(hdi + 4, &width, 4); pi = vb_varptr(hdi, sizeof hdi); }
    memcpy(b + 12, &it, 4); memcpy(b + 20, &pi, 4);
    return sys_notify(s, s->nwide ? code_w : code_a, b, sizeof b);
}
static void hd_setitem(SysWnd *s, QTreeWidget *t, int c, vb_i32 mask, int cx, const QString &text, vb_i32 fmt, vb_i32 lparam,
                       vb_i32 img, vb_i32 ord, bool all)
{
    (void)lparam;
    if (c < 0 || c >= t->columnCount()) return;
    QTreeWidgetItem *h = t->headerItem();
    if (mask & 1) t->setColumnWidth(c, std::max(0, cx));
    if (mask & 2) h->setText(c, text);
    QList<int> fl = hd_list(t, "hdfmt"), il = hd_list(t, "hdimg");
    while (fl.size() < t->columnCount()) fl << 0x4000;
    while (il.size() < t->columnCount()) il << -1;
    if (mask & 4) {
        fl[c] = fmt;
        h->setTextAlignment(c, ((fmt & 3) == 1 ? Qt::AlignRight : (fmt & 3) == 2 ? Qt::AlignHCenter : Qt::AlignLeft) | Qt::AlignVCenter);
        if (fmt & 0x600) { t->header()->setSortIndicatorShown(true); t->header()->setSortIndicator(c, (fmt & 0x400) ? Qt::AscendingOrder : Qt::DescendingOrder); }
        else if (t->header()->sortIndicatorSection() == c) t->header()->setSortIndicatorShown(false);
    }
    if (mask & 0x20) il[c] = img;
    if (mask & 0x24) h->setIcon(c, ((fl[c] & 0x800) || ((mask & 0x20) && !(mask & 4))) && il[c] >= 0 ? sys_icon(s->iml[0], il[c]) : QIcon());
    hd_set_list(t, "hdfmt", fl); hd_set_list(t, "hdimg", il);
    if ((mask & 0x80) && !all) {
        int from = t->header()->visualIndex(c);
        if (ord >= 0 && ord < hd_count(t) && from != ord) t->header()->moveSection(from, ord);
    }
}
/* HDM_INSERTITEM: the columns after it one place on */
static int hd_insert(SysWnd *s, QTreeWidget *t, int at, const unsigned char *hi, bool wide)
{
    int n = hd_count(t);
    at = std::max(0, std::min(at, n));
    vb_i32 mask, cx, ptext, fmt, lparam, img, ord;
    memcpy(&mask, hi, 4); memcpy(&cx, hi + 4, 4); memcpy(&ptext, hi + 8, 4); memcpy(&fmt, hi + 20, 4);
    memcpy(&lparam, hi + 24, 4); memcpy(&img, hi + 28, 4); memcpy(&ord, hi + 32, 4);
    s->quiet = true;
    QTreeWidgetItem *h = t->headerItem();
    if (n + 1 > t->columnCount()) t->setColumnCount(n + 1);
    QList<int> fl = hd_list(t, "hdfmt"), il = hd_list(t, "hdimg"), lp = hd_lparams(t);
    while (fl.size() > n) fl.removeLast();
    while (il.size() > n) il.removeLast();
    while (lp.size() > n) lp.removeLast();
    while (fl.size() < n) fl << 0x4000;
    while (il.size() < n) il << -1;
    while (lp.size() < n) lp << 0;
    for (int c = n; c > at; c--) {
        h->setText(c, h->text(c - 1)); h->setIcon(c, h->icon(c - 1));
        h->setTextAlignment(c, h->textAlignment(c - 1));
        t->setColumnWidth(c, t->columnWidth(c - 1));
    }
    fl.insert(at, 0x4000); il.insert(at, -1); lp.insert(at, (mask & 8) ? lparam : 0);
    hd_set_list(t, "hdfmt", fl); hd_set_list(t, "hdimg", il); hd_set_lparams(t, lp);
    h->setText(at, QString()); h->setIcon(at, QIcon());
    t->setProperty("hdn", n + 1);
    t->setColumnWidth(at, (mask & 1) ? std::max(0, (int)cx) : 100);
    hd_setitem(s, t, at, (mask & ~1) | 4, cx, (mask & 2) ? sys_ptext(ptext, wide) : QString(), (mask & 4) ? fmt : 0x4000, lparam, img, ord, false);
    s->quiet = false;
    return at;
}
static vb_i64 hd_msg(SysWnd *s, QTreeWidget *t, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa, unsigned char *lp)
{
    QHeaderView *hv = t->header();
    int n = hd_count(t);
    switch (msg) {
    case 0x1201: case 0x120A: {                 /* HDM_INSERTITEMA / W: its index, -1 */
        if (!lp) return -1;
        return hd_insert(s, t, (int)wp, lp, msg == 0x120A);
    }
    case 0x1202: {                              /* HDM_DELETEITEM */
        if (wp < 0 || wp >= n) return 0;
        s->quiet = true;
        QTreeWidgetItem *h = t->headerItem();
        for (int c = (int)wp; c < n - 1; c++) {
            h->setText(c, h->text(c + 1)); h->setIcon(c, h->icon(c + 1)); h->setTextAlignment(c, h->textAlignment(c + 1));
            t->setColumnWidth(c, t->columnWidth(c + 1));
        }
        QList<int> fl = hd_list(t, "hdfmt"), il = hd_list(t, "hdimg"), l = hd_lparams(t);
        if ((int)wp < fl.size()) fl.removeAt((int)wp);
        if ((int)wp < il.size()) il.removeAt((int)wp);
        if ((int)wp < l.size()) l.removeAt((int)wp);
        hd_set_list(t, "hdfmt", fl); hd_set_list(t, "hdimg", il); hd_set_lparams(t, l);
        t->setProperty("hdn", n - 1);
        if (n - 1 >= 1) t->setColumnCount(n - 1);
        else { h->setText(0, QString()); h->setIcon(0, QIcon()); t->setColumnWidth(0, 0); }
        s->quiet = false;
        return 1;
    }
    case 0x1205: {                              /* HDM_LAYOUT: HDLAYOUT (prc, pwpos) - its place at the top of the rect */
        if (!lp) return 0;
        vb_i32 prc, pwp; memcpy(&prc, lp, 4); memcpy(&pwp, lp + 4, 4);
        vb_i32 *rc = (vb_i32 *)vb_ptr_try(prc, 16), *wpos = (vb_i32 *)vb_ptr_try(pwp, 28);
        if (!rc || !wpos) return 0;
        int h = (s->style & 8) ? 0 : std::max(hv->sizeHint().height(), QFontMetrics(t->font()).height() + 6);   /* HDS_HIDDEN */
        wpos[0] = s->h; wpos[1] = 0; wpos[2] = rc[0]; wpos[3] = rc[1]; wpos[4] = rc[2] - rc[0]; wpos[5] = h; wpos[6] = 0x14;
        rc[1] += h;
        return 1;
    }
    case 0x1206: {                              /* HDM_HITTEST: HDHITTESTINFO (pt, flags, iItem) */
        if (!lp) return -1;
        vb_i32 x, y; memcpy(&x, lp, 4); memcpy(&y, lp + 4, 4);
        vb_i32 fl = 1, item = -1;               /* HHT_NOWHERE */
        if (y < 0) fl = 8; else if (y >= hv->height()) fl = 0x200; else if (x < 0) fl = 0x800;   /* ABOVE / BELOW / TOLEFT */
        else {
            int li = hv->logicalIndexAt(x);
            if (li < 0 || li >= n) fl = 0x400;    /* HHT_TORIGHT */
            else {
                int right = hv->sectionViewportPosition(li) + hv->sectionSize(li);
                item = li;
                fl = (right - x <= 4) ? 4 : 2;   /* HHT_ONDIVIDER / ONHEADER */
            }
        }
        memcpy(lp + 8, &fl, 4); memcpy(lp + 12, &item, 4);
        return item;
    }
    case 0x1207: {                              /* HDM_GETITEMRECT */
        if (!lp || wp < 0 || wp >= n) return 0;
        vb_i32 r[4] = { hv->sectionViewportPosition((int)wp), 0, 0, hv->height() };
        r[2] = r[0] + hv->sectionSize((int)wp);
        memcpy(lp, r, 16);
        return 1;
    }
    case 0x1208: { vb_i32 o = s->iml[0]; s->iml[0] = lpa ? (vb_i32)A(lpa) : 0; return o; }   /* HDM_SETIMAGELIST */
    case 0x1209: return s->iml[0];              /* HDM_GETIMAGELIST */
    case 0x120F: return wp >= 0 && wp < n ? hv->logicalIndex((int)wp) : -1;   /* HDM_ORDERTOINDEX */
    case 0x1211: {                              /* HDM_GETORDERARRAY (wp: how many, lp: their indices in order) */
        vb_i32 *o = lpa ? (vb_i32 *)vb_ptr_try(A(lpa), (vb_i32)std::max<vb_i64>(1, wp) * 4) : nullptr;
        if (!o || wp < n) return 0;
        for (int i = 0; i < n; i++) o[i] = hv->logicalIndex(i);
        return 1;
    }
    case 0x1212: {                              /* HDM_SETORDERARRAY */
        const vb_i32 *o = lpa ? (const vb_i32 *)vb_ptr_try(A(lpa), (vb_i32)std::max<vb_i64>(1, wp) * 4) : nullptr;
        if (!o || wp != n) return 0;
        s->quiet = true;
        for (int i = 0; i < n; i++) if (o[i] >= 0 && o[i] < n) hv->moveSection(hv->visualIndex(o[i]), i);
        s->quiet = false;
        return 1;
    }
    case 0x1210: return 0;                      /* HDM_CREATEDRAGIMAGE: none */
    case 0x1213: return -1;                     /* HDM_SETHOTDIVIDER */
    case 0x1214: case 0x1215: return 3;         /* HDM_SET / GETBITMAPMARGIN */
    case 0x1216: case 0x1217: case 0x1218: return 0;   /* filters: HDM_SETFILTERCHANGETIMEOUT, EDITFILTER, CLEARFILTER */
    }
    return -2;
}
static QWidget *hd_make(SysWnd *s, vb_i32 style)
{
    auto *t = new QTreeWidget(s);
    QPointer<SysWnd> sp(s);
    t->setColumnCount(1);
    t->headerItem()->setText(0, QString());
    t->setProperty("hdn", 0);
    t->setRootIsDecorated(false);
    t->setFrameShape(QFrame::NoFrame);
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    t->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    t->setFocusPolicy(Qt::NoFocus);
    QHeaderView *hv = t->header();
    hv->setStretchLastSection(false);
    hv->setMinimumSectionSize(0);
    t->setColumnWidth(0, 0);
    hv->setSectionsClickable(style & 2);        /* HDS_BUTTONS */
    hv->setSectionsMovable(style & 0x40);       /* HDS_DRAGDROP */
    hv->setHighlightSections(false);
    t->setHeaderHidden(style & 8);              /* HDS_HIDDEN */
    QObject::connect(hv, &QHeaderView::sectionClicked, s, [sp](int c) { if (sp && c < hd_count(sys_tree(sp))) hd_notify(sp, -302, -322, c, -1); });
    QObject::connect(hv, &QHeaderView::sectionDoubleClicked, s, [sp](int c) { if (sp && c < hd_count(sys_tree(sp))) hd_notify(sp, -303, -323, c, -1); });
    QObject::connect(hv, &QHeaderView::sectionHandleDoubleClicked, s, [sp](int c) { if (sp && c < hd_count(sys_tree(sp))) hd_notify(sp, -305, -325, c, -1); });
    QObject::connect(hv, &QHeaderView::sectionMoved, s, [sp](int c, int, int) { if (sp && !sp->quiet) hd_notify(sp, -311, -311, c, -1); });   /* HDN_ENDDRAG */
    QObject::connect(hv, &QHeaderView::sectionResized, s, [sp](int c, int, int nw) {
        if (!sp || sp->quiet || c >= hd_count(sys_tree(sp))) return;
        if (hd_user(sp)) {                      /* the user drags a divider: BEGINTRACK once, TRACK each time */
            if (!sp->property("hdtrack").toBool()) { sp->setProperty("hdtrack", true); hd_notify(sp, -306, -326, c, nw); }
            hd_notify(sp, -308, -328, c, nw);
        }
        hd_notify(sp, -300, -320, c, nw);
        hd_notify(sp, -301, -321, c, nw);
    });
    struct Press : QObject {
        QPointer<SysWnd> s; explicit Press(SysWnd *w) : QObject(w), s(w) {}
        bool eventFilter(QObject *, QEvent *e) override
        {
            if (!s) return false;
            if (e->type() == QEvent::MouseButtonPress) s->setProperty("hdpress", true);
            else if (e->type() == QEvent::MouseButtonRelease) {
                s->setProperty("hdpress", false);
                if (s->property("hdtrack").toBool()) {
                    s->setProperty("hdtrack", false);
                    QTreeWidget *t = sys_tree(s);
                    int c = t ? t->header()->logicalIndexAt(ev_pos(static_cast<QMouseEvent *>(e)).toPoint()) : -1;
                    hd_notify(s, -307, -327, c, c >= 0 ? t->header()->sectionSize(c) : -1);   /* HDN_ENDTRACK */
                }
            }
            return false;
        }
    };
    hv->viewport()->installEventFilter(new Press(s));
    return t;
}
static vb_i64 sys_header(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    QTreeWidget *t = sys_tree(s);
    if (!t) return -2;
    unsigned char *lp = sys_lp(lpa, 36);
    switch (msg) {
    case 0x1200:                                /* HDM_GETITEMCOUNT: 0 before LVM_INSERTCOLUMN (the one column of the
                                                   QTreeWidget is not one of the program's: vbalListView's fColumnCount) */
        if (s->cls == "sysheader32") return hd_count(t);
        return t->property("lvcols").toBool() || !(t->headerItem() && t->columnCount() == 1 && t->headerItem()->text(0).isEmpty())
            ? t->columnCount() : 0;
    case 0x1203: case 0x120B: {                 /* HDM_GETITEMA / W */
        if (!lp || wp < 0 || wp >= t->columnCount()) return 0;
        vb_i32 mask, ptext, cap; memcpy(&mask, lp, 4); memcpy(&ptext, lp + 8, 4); memcpy(&cap, lp + 16, 4);
        if (mask & 1) { vb_i32 cx = t->columnWidth((int)wp); memcpy(lp + 4, &cx, 4); }
        if (mask & 2) sys_ptext_out(ptext, cap, t->headerItem()->text((int)wp), msg == 0x120B);
        if (mask & 4) {
            vb_i32 fmt = 0x4000;                /* HDF_STRING */
            if (s->cls == "sysheader32") fmt = hd_list(t, "hdfmt").value((int)wp, 0x4000);
            else if (t->header()->isSortIndicatorShown() && t->header()->sortIndicatorSection() == wp)
                fmt |= t->header()->sortIndicatorOrder() == Qt::AscendingOrder ? 0x400 : 0x200;
            memcpy(lp + 20, &fmt, 4);
        }
        if (mask & 8) { vb_i32 v = hd_lparams(t).value((int)wp); memcpy(lp + 24, &v, 4); }   /* HDI_LPARAM */
        if (mask & 0x20) { vb_i32 v = hd_list(t, "hdimg").value((int)wp, -1); memcpy(lp + 28, &v, 4); }   /* HDI_IMAGE */
        if (mask & 0x80) { vb_i32 v = t->header()->visualIndex((int)wp); memcpy(lp + 32, &v, 4); }   /* HDI_ORDER */
        return 1;
    }
    case 0x1204: case 0x120C: {                 /* HDM_SETITEMA / W: the sort arrows (HDF_SORTUP 0x400, HDF_SORTDOWN 0x200) */
        if (!lp || wp < 0 || wp >= t->columnCount()) return 0;
        vb_i32 mask, cx, ptext, fmt; memcpy(&mask, lp, 4); memcpy(&cx, lp + 4, 4); memcpy(&ptext, lp + 8, 4); memcpy(&fmt, lp + 20, 4);
        if (mask & 1) t->setColumnWidth((int)wp, cx);
        if (mask & 2) t->headerItem()->setText((int)wp, sys_ptext(ptext, msg == 0x120C));
        if (s->cls == "sysheader32") {
            vb_i32 img; memcpy(&img, lp + 28, 4);
            vb_i32 ord; memcpy(&ord, lp + 32, 4);
            s->quiet = !hd_user(s);              /* (the program's change: no notices) */
            hd_setitem(s, t, (int)wp, mask, cx, (mask & 2) ? sys_ptext(ptext, msg == 0x120C) : QString(), fmt, 0, img, ord, false);
            s->quiet = false;
            if (mask & 8) { vb_i32 v; memcpy(&v, lp + 24, 4); QList<int> l = hd_lparams(t); l[(int)wp] = v; hd_set_lparams(t, l); }
            return 1;
        }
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
    if (s->cls == "sysheader32") return hd_msg(s, t, msg, wp, lpa, lp);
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
    if (mask & 2) {
        it->setData(0, Qt::UserRole + 1, image);
        if (image == -1) { it->setData(0, Qt::UserRole + 8, true); tv_image_cb_schedule(s); }   /* I_IMAGECALLBACK */
        else { it->setData(0, Qt::UserRole + 8, QVariant()); it->setIcon(0, sys_icon(s->iml[0], image)); }
    }
    if (mask & 0x20) it->setData(0, Qt::UserRole + 6, simage);
    if (sys_tree(s) && sys_tree(s)->property("checks").toBool() && !it->data(0, Qt::CheckStateRole).isValid()) it->setCheckState(0, Qt::Unchecked);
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
/* the images of I_IMAGECALLBACK: TVN_GETDISPINFOA (-403) / W (-452), NMTVDISPINFO (NMHDR, TVITEM: TVIF_IMAGE |
   TVIF_SELECTEDIMAGE) - after the items change, and when the selection does (Krool's TreeView) */
static void tv_image_cb_fill(SysWnd *s)
{
    QTreeWidget *t = sys_tree(s);
    if (!t) return;
    QTreeWidgetItemIterator i(t);
    while (*i) {
        QTreeWidgetItem *it = *i;
        ++i;
        if (!it->data(0, Qt::UserRole + 8).toBool()) continue;
        static unsigned char b[52];
        memset(b, 0, sizeof b);
        vb_i32 v[10] = { 0x22, tv_handle(it), (it->isExpanded() ? 0x20 : 0) | (it->isSelected() ? 2 : 0), 0xFF, 0, 0, 0, 0, 0,
                         it->data(0, Qt::UserRole).toInt() };
        memcpy(b + 12, v, 40);
        sys_notify(s, s->nwide ? -452 : -403, b, sizeof b);
        vb_i32 img, simg; memcpy(&img, b + 12 + 24, 4); memcpy(&simg, b + 12 + 28, 4);
        int use = it->isSelected() && simg >= 0 ? simg : img;
        it->setIcon(0, sys_icon(s->iml[0], use));
    }
}
static void tv_image_cb_schedule(SysWnd *s)
{
    if (s->property("tvcb").toBool()) return;
    s->setProperty("tvcb", true);
    QPointer<SysWnd> sp(s);
    QTimer::singleShot(0, s, [sp]() { if (!sp) return; sp->setProperty("tvcb", false); tv_image_cb_fill(sp); });
}
static vb_i64 sys_treeview(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    QTreeWidget *t = sys_tree(s);
    if (!t) return -2;
    unsigned char *lp = sys_lp(lpa, 48);
    if (!lp) lp = sys_lp(lpa, 40);              /* a TVITEM (40 bytes: Krool's TreeView), not a TVINSERTSTRUCT */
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
        if (to && it->childCount()) {          /* as comctl32: as many of its children as fit in view, the item itself kept
                                                  in view (an item under a closed one: not) - vbAccelerator's ColumnTreeView
                                                  ends at its last artist */
            bool shown = true;
            for (QTreeWidgetItem *q = it->parent(); q; q = q->parent()) if (!q->isExpanded()) shown = false;
            if (shown) {
                t->scrollToItem(it->child(it->childCount() - 1), QAbstractItemView::EnsureVisible);
                t->scrollToItem(it, QAbstractItemView::EnsureVisible);
            }
        }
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
            tv_image_cb_schedule(s);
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
        if (wp) {                               /* (fItemRect TRUE: the text's rect, after the icon) */
            if (!it->icon(0).isNull()) r.setLeft(r.left() + t->iconSize().width() + 3);
            QFontMetrics fm(it->font(0));
            r.setRight(std::min(r.right(), r.left() + fm.horizontalAdvance(it->text(0)) + 5));
        }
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
    case 0x1107: t->setIndentation(std::max(19, (int)wp)); return 1;   /* TVM_SETINDENT (below the least of comctl32: that one;
                                                              Krool's TreeView sends 0) */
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
/* the callback fields of a format (X, XX ...): DTN_FORMATW (-743) / A (-756) to the parent, NMDATETIMEFORMAT (NMHDR,
   pszFormat, st, pszDisplay, szDisplay[64]); its text as a literal of the format (Krool's DTPicker: CallbackField) */
static QString dt_callback(SysWnd *s, const QString &run, const QDateTime &d)
{
    static vb_wchar wf[64]; static char af[64]; static unsigned char b[164];
    memset(b, 0, sizeof b);
    vb_i32 pf;
    if (s->nwide) { wstr_put(wf, 64, run); pf = vb_varptr(wf, sizeof wf); }
    else { QByteArray a = run.toLatin1().left(63); memset(af, 0, sizeof af); memcpy(af, a.constData(), (size_t)a.size()); pf = vb_varptr(af, sizeof af); }
    memcpy(b + 12, &pf, 4);
    st_put(b + 16, d);
    vb_i32 pd = vb_varptr(b + 36, 128);
    memcpy(b + 32, &pd, 4);
    sys_notify(s, s->nwide ? -743 : -756, b, sizeof b);
    vb_i32 rp; memcpy(&rp, b + 32, 4);
    if (rp && rp != pd) return sys_ptext(rp, s->nwide);
    return s->nwide ? QString::fromUtf16((const char16_t *)(b + 36)) : QString::fromLatin1((const char *)(b + 36));
}
static void dt_apply(SysWnd *s)
{
    auto *de = qobject_cast<QDateTimeEdit *>(s->in);
    if (!de) return;
    QString f = s->property("dtfmt").toString(), out;
    bool q = false, cb = false;
    for (int i = 0; i < f.size();) {
        QChar c = f[i];
        if (c == '\'') { q = !q; out += c; i++; continue; }
        if (!q && c == 'X') {
            int j = i;
            while (j < f.size() && f[j] == 'X') j++;
            QString t = dt_callback(s, f.mid(i, j - i), de->dateTime());
            out += "'" + t.replace("'", "''") + "'";
            i = j; cb = true;
            continue;
        }
        out += c; i++;
    }
    s->setProperty("dtcb", cb);
    s->quiet = true; de->setDisplayFormat(dt_format(out)); s->quiet = false;
}
static vb_i64 sys_datetime(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    unsigned char *lp = sys_lp(lpa, 16);
    if (auto *de = qobject_cast<QDateTimeEdit *>(s->in)) {
        switch (msg) {
        case 0x1001: if (lp) st_put(lp, de->dateTime()); return 0;   /* DTM_GETSYSTEMTIME: GDT_VALID */
        case 0x1002: if (lp && wp == 0) { s->quiet = true; de->setDateTime(st_get(lp)); s->quiet = false; if (s->property("dtcb").toBool()) dt_apply(s); } return 1;   /* DTM_SETSYSTEMTIME */
        case 0x1005: s->setProperty("dtfmt", sys_lptext(lpa)); dt_apply(s); return 1;   /* DTM_SETFORMATA */
        case 0x1032: s->setProperty("dtfmt", lpa && (lpa->kind == VBD_INT || lpa->kind == VBD_PTR) ? wstr_arg(lpa) : sys_lptext(lpa)); dt_apply(s); return 1;   /* DTM_SETFORMATW */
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
    static int trace = getenv("VBRT_TRACE_SYSMSG") ? 1 : 0;
    if (trace) fprintf(stderr, "sysmsg %d %s 0x%x %lld\n", (int)s->h, s->cls.toUtf8().constData(), (unsigned)msg, (long long)wp);
    if (auto *cc = dynamic_cast<CcBase *>(s->in)) { vb_i64 r = cc->msg(msg, wp, lpa); if (r != -2) return r; }   /* comctl2.inc */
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
    if (c == "sysheader32") return sys_header(s, msg, wp, lpa);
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
        if (od_send(w, msg, wp, lpa, r)) return true;   /* (the list of an owner-drawn combo box) */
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
        "comboboxex32", "sysdatetimepick32", "sysmonthcal32", "systabcontrol32", "toolbarwindow32",
        "rebarwindow32", "msctls_hotkey32", "sysanimate32", "syspager", "richedit50w", "richedit20w", "richedit20a", "richedit",
        "sysheader32", 0 };
    bool ok = false;
    for (int i = 0; known[i]; i++) if (c == known[i]) ok = true;
    if (!ok) return 0;
    ensure_app();
    QWidget *pw = parent ? widget_of_hwnd(parent) : nullptr;
    bool child = (style & 0x40000000) && pw;
    auto *s = new SysWnd(child ? sys_client(pw) : nullptr);
    s->cls = c; s->wide = wide; s->style = style; s->exstyle = exstyle; s->id = child ? id : 0; s->parent_h = pw ? parent : 0;
    s->setProperty("lbapiwnd", true);           /* (its mouse: no VB events of the form / UserControl - vbforms.cpp) */
    s->setWindowTitle(title);
    QWidget *in = nullptr;
    QPointer<SysWnd> sp(s);
    in = od_make(c, s);                         /* (odlist.inc: owner-drawn list / combo boxes) */
    if (in) {
    } else if (c == "button") {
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
            e->setFrame((style & 0x800000) || (exstyle & 0x200));   /* (a border only with WS_BORDER / WS_EX_CLIENTEDGE:
                                                                       the four fields of Krool's IPAddress have none) */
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
        in = new TrackBar(s, s);                 /* (trackbar.inc: the messages to the parent are its own) */
    } else if (c == "msctls_updown32_qspinbox") {   /* (before 21: a QSpinBox; comctl2.inc's UpDownCtl now) */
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
        t->setRootIsDecorated(c == "systreeview32" && ((style & 0x2) || ((style & 1) && (style & 4))));   /* TVS_HASLINES; HASBUTTONS + LINESATROOT */
        {                                       /* the selection without the focus: grey, its text the normal one (as
                                                   comctl32's; white on a pale blue before - the first row of Krool's lists) */
            QPalette pl = t->palette();
            pl.setColor(QPalette::Inactive, QPalette::Highlight, QColor(0xD9, 0xD9, 0xD9));
            pl.setColor(QPalette::Inactive, QPalette::HighlightedText, pl.color(QPalette::Active, QPalette::Text));
            t->setPalette(pl);
            /* and so while another control has the focus (comctl32: grey with LVS_SHOWSELALWAYS / TVS_SHOWSELALWAYS,
               else no selection to be seen); blue with white text again with the focus */
            struct SelLook : QObject {
                QPointer<SysWnd> s; explicit SelLook(SysWnd *w) : QObject(w), s(w) {}
                static void apply(SysWnd *s, QTreeWidget *t, bool focus)
                {
                    QPalette p = t->palette(), app = QApplication::palette();
                    bool always = s->cls == "syslistview32" ? (s->style & 8) : (s->style & 0x20);
                    QColor hl = focus ? app.color(QPalette::Active, QPalette::Highlight) : always ? QColor(0xD9, 0xD9, 0xD9) : p.color(QPalette::Active, QPalette::Base);
                    QColor ht = focus ? app.color(QPalette::Active, QPalette::HighlightedText) : p.color(QPalette::Active, QPalette::Text);
                    for (QPalette::ColorGroup g : { QPalette::Active, QPalette::Inactive }) { p.setColor(g, QPalette::Highlight, hl); p.setColor(g, QPalette::HighlightedText, ht); }
                    t->setPalette(p);
                }
                bool eventFilter(QObject *o, QEvent *e) override
                {
                    auto *t = qobject_cast<QTreeWidget *>(o);
                    if (s && t && (e->type() == QEvent::FocusIn || e->type() == QEvent::FocusOut)) apply(s, t, e->type() == QEvent::FocusIn);
                    return false;
                }
            };
            SelLook::apply(s, t, false);
            t->installEventFilter(new SelLook(s));
        }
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
                    else lv_notify_item(s, bb == Qt::RightButton ? -111 : -109, lv_idx(s, t, it), 0, 0, 0);
                    return true;
                }
                return false;
            }
        };
        t->viewport()->installEventFilter(new DragStart(s, c == "systreeview32"));
        if (c == "syslistview32") {
            t->setRootIsDecorated(false);
            {   /* (its cells: the grid lines, the group view, NM_CUSTOMDRAW) */
                QAbstractItemDelegate *was = t->itemDelegate();
                t->setItemDelegate(new LvGridDelegate(t, s));
                if (was && was->parent() == t) was->deleteLater();
            }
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
                    QTreeWidgetItem *it = lv_at(sp, tt, i);
                    bool sel = it->isSelected(), was = it->data(0, Qt::UserRole + 7).toBool();
                    if (sel != was) { it->setData(0, Qt::UserRole + 7, sel); lv_notify_item(sp, -101, i, sel ? 3 : 0, was ? 3 : 0, 8); }   /* LVN_ITEMCHANGED */
                }
            });
            QObject::connect(t, &QTreeWidget::itemClicked, s, [sp](QTreeWidgetItem *it, int col) { if (sp) lv_notify_item(sp, -2, lv_idx(sp, sys_tree(sp), it), 0, 0, 0, col); });   /* NM_CLICK */
            QObject::connect(t, &QTreeWidget::itemDoubleClicked, s, [sp](QTreeWidgetItem *it, int col) { if (sp) lv_notify_item(sp, -3, lv_idx(sp, sys_tree(sp), it), 0, 0, 0, col); });   /* NM_DBLCLK */
            QObject::connect(t->header(), &QHeaderView::sectionClicked, s, [sp](int col) { if (sp) lv_notify_item(sp, -108, -1, 0, 0, 0, col); });   /* LVN_COLUMNCLICK */
            /* LVN_GETEMPTYMARKUP (Vista): the text of an empty list, NMLVEMPTYMARKUP (NMHDR, dwFlags EMF_CENTERED 1,
               szMarkup[2084]) - Krool's ListView2.GetEmptyMarkup */
            auto *mk = new QLabel(t->viewport());
            mk->setWordWrap(true);
            mk->setAttribute(Qt::WA_TransparentForMouseEvents);
            mk->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
            mk->hide();
            QPointer<QLabel> mkp(mk);
            auto empty_markup = [sp, mkp]() {
                if (!sp || !mkp) return;
                QTreeWidget *tt = sys_tree(sp);
                if (!tt || tt->topLevelItemCount()) { mkp->hide(); return; }
                static unsigned char b[12 + 4 + 2084 * 2];
                memset(b, 0, sizeof b);
                sys_notify(sp, -187, b, sizeof b);
                QString txt = QString::fromUtf16((const char16_t *)(b + 16));
                vb_i32 fl; memcpy(&fl, b + 12, 4);
                if (txt.isEmpty()) { mkp->hide(); return; }
                mkp->setText(txt);
                QPalette pl = mkp->palette(); pl.setColor(QPalette::WindowText, tt->palette().color(QPalette::Disabled, QPalette::Text)); mkp->setPalette(pl);
                mkp->setAlignment(Qt::AlignTop | ((fl & 1) ? Qt::AlignHCenter : Qt::AlignLeft));
                mkp->setGeometry(tt->viewport()->rect().adjusted(4, 6, -4, -4));
                mkp->show();
            };
            QObject::connect(t->model(), &QAbstractItemModel::rowsInserted, s, empty_markup);
            QObject::connect(t->model(), &QAbstractItemModel::rowsRemoved, s, empty_markup);
            QObject::connect(t->model(), &QAbstractItemModel::modelReset, s, empty_markup);
            QTimer::singleShot(0, s, empty_markup);
            t->setContextMenuPolicy(Qt::CustomContextMenu);
            QObject::connect(t, &QWidget::customContextMenuRequested, s, [sp](const QPoint &p) { if (sp) { QTreeWidgetItem *it = sys_tree(sp)->itemAt(p); lv_notify_item(sp, -5, it ? lv_idx(sp, sys_tree(sp), it) : -1, 0, 0, 0); } });   /* NM_RCLICK */
        } else {
            t->setHeaderHidden(true);
            t->setColumnCount(1);
            {   /* NM_CUSTOMDRAW (TvCdDelegate) */
                QAbstractItemDelegate *was = t->itemDelegate();
                t->setItemDelegate(new TvCdDelegate(t, s));
                if (was && was->parent() == t) was->deleteLater();
            }
            QObject::connect(t, &QTreeWidget::currentItemChanged, s, [sp](QTreeWidgetItem *cur, QTreeWidgetItem *prev) {
                if (sp) tv_image_cb_schedule(sp);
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
    } else if (c == "sysheader32") {
        in = hd_make(s, style);
    } else if (c == "sysdatetimepick32") {
        auto *de = new QDateTimeEdit(QDateTime::currentDateTime(), s);
        de->setCalendarPopup(!(style & 1));    /* DTS_UPDOWN: no calendar */
        de->setDisplayFormat((style & 9) == 9 ? "hh:mm:ss" : (style & 4) ? "dddd, MMMM d, yyyy" : "d/M/yyyy");
        QObject::connect(de, &QDateTimeEdit::dateTimeChanged, s, [sp](const QDateTime &d) {
            if (!sp || sp->quiet) return;
            if (sp->property("dtcb").toBool()) { QPointer<SysWnd> s2(sp); QTimer::singleShot(0, sp, [s2]() { if (s2) dt_apply(s2); }); }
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
        mc->setVerticalHeaderFormat((style & 4) ? QCalendarWidget::ISOWeekNumbers : QCalendarWidget::NoVerticalHeader);   /* MCS_WEEKNUMBERS */
        if (!(style & 0x10))                    /* "Today: <date>" under the month, as comctl32 (not MCS_NOTODAY) */
            if (auto *bl = qobject_cast<QBoxLayout *>(mc->layout())) {
                auto *tl = new QLabel(QString("Today: %1").arg(QLocale().toString(QDate::currentDate(), QLocale::ShortFormat)), mc);
                tl->setObjectName("lbtoday");
                tl->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                tl->setContentsMargins(8, 1, 2, 1);
                QFont f = tl->font(); f.setBold(true); tl->setFont(f);
                bl->addWidget(tl);
            }
        in = mc;
    }
    if (!in) {                                  /* comctl2.inc */
        in = cc_make(c, s);
        if (in && (c == "systabcontrol32" || c == "msctls_hotkey32") && !(style & 0x8000 && c == "systabcontrol32")) in->setFocusPolicy(c == "msctls_hotkey32" ? Qt::StrongFocus : Qt::ClickFocus);
    }
    if (!sp) return 0;
    s->in = in;
    s->h = hwnd_of(s);
    if (getenv("VBRT_TRACE_SYSMSG")) fprintf(stderr, "syscreate %d %s in=%p\n", (int)s->h, c.toUtf8().constData(), (void *)in);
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
        "ComboBoxEx32", "SysDateTimePick32", "SysMonthCal32", "SysTabControl32", "ToolbarWindow32",
        "ReBarWindow32", "msctls_hotkey32", "SysAnimate32", "SysPager", "RICHEDIT50W", "RichEdit20W", "RichEdit20A", "RichEdit",
        "SysHeader32", 0 };
    *out = s->cls;
    for (int i = 0; names[i]; i++) if (s->cls == QString(names[i]).toLower()) *out = names[i];
    return true;
}
static bool sys_known(vb_i32 h) { return syswnds.count(h) != 0; }
static vb_i32 sys_find(vb_i32 after, const QString &cls, const QString &title)   /* FindWindowEx(0 / HWND_MESSAGE) */
{
    auto it = after ? syswnds.upper_bound(after) : syswnds.begin();
    for (; it != syswnds.end(); ++it) {
        SysWnd *s = it->second;
        if (!s || s->parent_h) continue;
        if (!cls.isEmpty() && s->cls != cls.toLower()) continue;
        if (!title.isEmpty() && s->windowTitle().compare(title, Qt::CaseInsensitive) != 0) continue;
        return it->first;
    }
    return 0;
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
/* SetWindowLong GWL_STYLE of a window of these classes: what its new style changes (Krool's TreeView sets its lines,
   buttons and check boxes so, after CreateWindowEx) */
static void tv_image_cb_schedule(SysWnd *s);
static void sys_restyle(SysWnd *s, vb_i32 old)
{
    QTreeWidget *t = sys_tree(s);
    if (s->cls == "systreeview32" && t) {
        t->setRootIsDecorated((s->style & 2) || ((s->style & 1) && (s->style & 4)));   /* TVS_HASLINES, TVS_HASBUTTONS + LINESATROOT */
        bool cb = s->style & 0x100;                               /* TVS_CHECKBOXES */
        t->setProperty("checks", cb);
        if (cb != ((old & 0x100) != 0)) {
            QTreeWidgetItemIterator i(t);
            while (*i) { if (cb) { if (!(*i)->data(0, Qt::CheckStateRole).isValid()) (*i)->setCheckState(0, Qt::Unchecked); } else (*i)->setData(0, Qt::CheckStateRole, QVariant()); ++i; }
        }
    } else if (s->cls == "syslistview32" && t && ((old ^ s->style) & 0x4003)) {
        int v = s->style & 3;
        if (!t->property("lvview").isValid() || ((old ^ s->style) & 3)) t->setHeaderHidden(v != 1 || (s->style & 0x4000));
        else t->setHeaderHidden(t->property("lvview").toInt() != 1 || (s->style & 0x4000));
    }
    if (s->in) s->in->update();
}
static bool sys_setlong(vb_i32 h, int idx, vb_i32 v, vb_i64 *r)
{
    SysWnd *s = syswnd(h);
    if (!s) return false;
    switch (idx) {
    case -16: *r = s->style; s->style = v; s->setEnabled(!(v & 0x08000000)); s->setVisible(v & 0x10000000); sys_restyle(s, (vb_i32)*r); return true;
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
#ifdef _WIN32
/* Windows: GetDlgItem / GetDlgCtrlID / SendDlgItemMessageA of a window of these classes that the runtime made (64-bit:
   dll.c vb_syswnd_create) are the runtime's; of any other window user32's own (w_sysctl in Win7 64-bit: GetDlgItem of
   user32 did not know the runtime's buttons - "dlgitem False", also with 1.3.0) */
extern "C" void *vbos_dlopen(const char *lib);
extern "C" void *vbos_dlsym(void *h, const char *name);
static void *user32_proc(const char *name)
{
    static void *u = nullptr;
    if (!u) u = vbos_dlopen("user32.dll");
    return u ? vbos_dlsym(u, name) : nullptr;
}
static vb_i64 uw_GetDlgItem(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    if (vb_i32 h = sys_dlgitem((vb_i32)A(&a[0]), (vb_i32)A(&a[1]))) return h;
    typedef void *(__stdcall *F)(void *, int);
    F f = (F)user32_proc("GetDlgItem");
    return f ? (vb_i32)(intptr_t)f((void *)(intptr_t)A(&a[0]), (int)A(&a[1])) : 0;
}
static vb_i64 uw_GetDlgCtrlID(vb_i32 argc, vb_dllarg *a)
{
    if (!argc) return 0;
    if (syswnd((vb_i32)A(&a[0]))) return u_GetDlgCtrlID(argc, a);
    typedef int (__stdcall *F)(void *);
    F f = (F)user32_proc("GetDlgCtrlID");
    return f ? f((void *)(intptr_t)A(&a[0])) : 0;
}
static vb_i64 uw_SendDlgItemMessageA(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 0;
    if (sys_dlgitem((vb_i32)A(&a[0]), (vb_i32)A(&a[1]))) return u_SendDlgItemMessageA(argc, a);
    typedef intptr_t (__stdcall *F)(void *, int, unsigned, uintptr_t, intptr_t);
    F f = (F)user32_proc("SendDlgItemMessageA");
    return f ? (vb_i64)f((void *)(intptr_t)A(&a[0]), (int)A(&a[1]), (unsigned)A(&a[2]), (uintptr_t)A(&a[3]), (intptr_t)A(&a[4])) : 0;
}
#endif
static vb_i64 u_InitCommonControls(vb_i32, vb_dllarg *) { return 1; }
/* GetComboBoxInfo(hwndCombo, COMBOBOXINFO): cbSize, rcItem, rcButton, stateButton, hwndCombo, hwndItem, hwndList (52) */
static vb_i64 u_GetComboBoxInfo(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    QWidget *w = widget_of_hwnd(h);
    SysWnd *s = syswnd(h);
    {
        vb_i32 v[13];
        unsigned char *p = (unsigned char *)vb_dllarg_ptr(&a[1], 52);
        if (p && od_combo_info(s, v)) { memcpy(p, v, 52); return 1; }
    }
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
        "comboboxex32", "sysdatetimepick32", "sysmonthcal32", "systabcontrol32", "toolbarwindow32",
        "rebarwindow32", "msctls_hotkey32", "sysanimate32", "syspager", "richedit50w", "richedit20w", "richedit20a", "richedit",
        "sysheader32", 0 };
    bool ok = false;
    for (int i = 0; known[i]; i++) if (c == known[i]) ok = true;
    if (!ok) return 0;
    *done = 1;
    ensure_app();
    return create_window(argc, a, wide != 0);
}
#endif
