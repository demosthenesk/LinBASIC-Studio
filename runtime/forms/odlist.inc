/* odlist.inc - the owner-drawn ListBox (LBS_OWNERDRAWFIXED / VARIABLE, LBS_NODATA) and ComboBox (CBS_OWNERDRAWFIXED /
 * VARIABLE) of CreateWindowEx (issue #5: Krool's VListBox and VirtualCombo). Their items are drawn by the parent:
 * WM_DRAWITEM with a DRAWITEMSTRUCT (32-bit: CtlType, CtlID, itemID, itemAction, itemState, hwndItem, hDC, rcItem,
 * itemData) whose hDC is the list's own picture (a Gfx: "vbapigfx"), which the list then shows. LB_SETCOUNT gives a
 * list its number of items (LBS_NODATA: no strings). A combo box's list (the ComboLBox: GetComboBoxInfo's hwndList)
 * is a window of its own that takes the LB_ messages too; its face (the selected item, ODS_COMBOBOXEDIT) is drawn by
 * the parent the same way.
 * Included by winapi_ctl.inc (after comctl2.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QAbstractScrollArea>
#include <QScrollBar>
#include <QStyleOptionComboBox>
#include <functional>
#include <set>

static Gfx *od_gfx(QWidget *w, QWidget *show)
{
    Gfx *g = new Gfx();
    g->w = show; g->scalemode = 3;
    w->setProperty("vbapigfx", (qulonglong)(quintptr)g);
    return g;
}
/* WM_DRAWITEM to the parent of s: the item i in r of the picture of the window dc (its hwnd: the hDC) */
static void od_drawitem(SysWnd *s, int type, int i, vb_i32 state, vb_i32 dc, const QRect &r, vb_i32 data)
{
    static unsigned char dis[48];
    memset(dis, 0, sizeof dis);
    vb_i32 v[11] = { type, s->id, i, 1, state, s->h, dc, r.left(), r.top(), r.left() + r.width(), r.top() + r.height() };   /* ODA_DRAWENTIRE */
    memcpy(dis, v, sizeof v);
    memcpy(dis + 44, &data, 4);
    sys_to_parent(s, 0x2B, s->id, vb_varptr(dis, 48));
}
/* WM_MEASUREITEM: the height of item i (-1: the face of a combo box), h if the parent says nothing */
static int od_measure(SysWnd *s, int type, int i, int h)
{
    static unsigned char mis[24];
    memset(mis, 0, sizeof mis);
    vb_i32 v[6] = { type, s->id, i, 0, h, 0 };
    memcpy(mis, v, sizeof v);
    sys_to_parent(s, 0x2C, s->id, vb_varptr(mis, 24));
    vb_i32 nh; memcpy(&nh, mis + 16, 4);
    return nh > 0 && nh < 256 ? nh : h;
}

class OdList : public QAbstractScrollArea {
public:
    SysWnd *s;                                  /* the list box, or the combo box whose list it is */
    bool combo;
    int count = 0, itemh = 16, cur = -1, caret = -1, anchor = -1, top = 0, hext = 0, hot = -1;
    std::vector<QString> texts;
    std::vector<vb_i32> idata;
    std::set<int> sel;
    Gfx *g = nullptr;
    bool redraw = true, queued = false;
    vb_i32 font = 0;
    std::function<void(int)> picked;            /* a combo box's: an item clicked */
    std::function<void()> closed;               /* a combo box's: the list went away */
    OdList(SysWnd *sw, QWidget *parent, bool cmb) : QAbstractScrollArea(parent), s(sw), combo(cmb)
    {
        g = od_gfx(this, viewport());
        int st = s->style;
        if (combo) setFrameStyle(QFrame::Box | QFrame::Plain);
        else if ((s->exstyle & 0x200) || (st & 0x800000)) setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);   /* WS_EX_CLIENTEDGE, WS_BORDER */
        else setFrameStyle(QFrame::NoFrame);
        setVerticalScrollBarPolicy(!combo && (st & 0x1000) ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAsNeeded);   /* LBS_DISABLENOSCROLL */
        setHorizontalScrollBarPolicy((st & 0x100000) || combo ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff);   /* WS_HSCROLL */
        setFocusPolicy(combo ? Qt::NoFocus : Qt::StrongFocus);
        viewport()->setMouseTracking(combo);
        itemh = std::max(13, fontMetrics().height() + 1);
    }
    ~OdList() override { delete g; }
    bool multi() const { return !combo && (s->style & 8); }       /* LBS_MULTIPLESEL */
    bool ext() const { return !combo && (s->style & 0x800); }     /* LBS_EXTENDEDSEL */
    bool nosel() const { return !combo && (s->style & 0x4000); }  /* LBS_NOSEL */
    bool single() const { return !multi() && !ext(); }
    int rows() const { return std::max(1, viewport()->height() / std::max(1, itemh)); }
    bool is_sel(int i) const { return combo ? i == (hot >= 0 ? hot : cur) : single() ? i == cur : sel.count(i) > 0; }
    void update_scroll()
    {
        QScrollBar *v = verticalScrollBar();
        v->blockSignals(true);
        v->setRange(0, std::max(0, count - rows()));
        v->setPageStep(rows());
        v->setSingleStep(1);
        top = std::max(0, std::min(top, v->maximum()));
        v->setValue(top);
        v->blockSignals(false);
        QScrollBar *hb = horizontalScrollBar();
        hb->setRange(0, std::max(0, hext - viewport()->width()));
        hb->setPageStep(std::max(1, viewport()->width()));
    }
    void queue()
    {
        if (queued) return;
        queued = true;
        QTimer::singleShot(0, this, [this]() { render(); });
    }
    void render()
    {
        queued = false;
        if (!redraw) return;
        int W = std::max(1, viewport()->width()), H = std::max(1, viewport()->height());
        if (g->pw != W || g->ph != H) gfx_resize(g, W, H);
        { QPainter p(&g->img); p.fillRect(0, 0, W, H, palette().color(QPalette::Base)); }
        int x = -horizontalScrollBar()->value(), w = std::max(W, hext);
        vb_i32 dc = hwnd_of(this);
        for (int i = top, y = 0; i < count && y < H; i++, y += itemh) {
            vb_i32 st = (is_sel(i) && !nosel() ? 1 : 0) | (hasFocus() && i == caret ? 0x10 : 0) | (isEnabled() ? 0 : 4);
            od_drawitem(s, combo ? 3 : 2, i, st, dc, QRect(x, y, w, itemh), i < (int)idata.size() ? idata[(size_t)i] : 0);
        }
        if (!count && hasFocus() && !combo) {   /* (an empty list with the focus: the focus rectangle of item -1) */
            od_drawitem(s, 2, -1, 0x10, dc, QRect(x, 0, w, itemh), 0);
        }
        viewport()->update();
    }
    void ensure_visible(int i)
    {
        if (i < 0) return;
        if (i < top) top = i;
        else if (i >= top + rows()) top = i - rows() + 1;
        update_scroll();
        queue();
    }
    void notify(int code) { if (!combo && (s->style & 1)) sys_command(s, code); }   /* LBS_NOTIFY */
    void set_count(int n)
    {
        count = std::max(0, n);
        if (!(s->style & 0x2000) || combo) texts.resize((size_t)count);
        idata.resize((size_t)count, 0);
        for (auto it = sel.begin(); it != sel.end();) if (*it >= count) it = sel.erase(it); else ++it;
        if (cur >= count) cur = -1;
        if (caret >= count) caret = count ? count - 1 : -1;
        update_scroll();
        queue();
    }
    void select_single(int i, bool user)
    {
        int old = cur;
        cur = caret = i;
        if (i >= 0) anchor = i;
        ensure_visible(i);
        queue();
        if (user && old != cur) notify(1);    /* LBN_SELCHANGE */
    }
    int row_at(QPoint p) const { return top + p.y() / std::max(1, itemh); }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa)
    {
        vb_i64 lp = lpa ? A(lpa) : 0;
        switch (m) {
        case 0x1A7: set_count((int)wp); return 0;            /* LB_SETCOUNT */
        case 0x18B: return count;                             /* LB_GETCOUNT */
        case 0x180: case 0x181: {                             /* LB_ADDSTRING, LB_INSERTSTRING */
            if ((s->style & 0x2000) && !combo) return -1;     /* (LBS_NODATA: no strings) */
            int i = m == 0x180 || wp < 0 || wp > count ? count : (int)wp;
            texts.insert(texts.begin() + i, sys_lptext(lpa));
            idata.insert(idata.begin() + i, 0);
            count++;
            if (cur >= i) cur++;
            update_scroll(); queue();
            return i;
        }
        case 0x182:                                           /* LB_DELETESTRING */
            if (wp < 0 || wp >= count) return -1;
            if (wp < (vb_i64)texts.size()) texts.erase(texts.begin() + wp);
            if (wp < (vb_i64)idata.size()) idata.erase(idata.begin() + wp);
            count--;
            if (cur == wp) cur = -1; else if (cur > wp) cur--;
            update_scroll(); queue();
            return count;
        case 0x184:                                           /* LB_RESETCONTENT */
            texts.clear(); idata.clear(); sel.clear();
            count = 0; cur = caret = anchor = -1; top = 0;
            update_scroll(); queue();
            return 0;
        case 0x189: {                                         /* LB_GETTEXT */
            if (wp < 0 || wp >= count || wp >= (vb_i64)texts.size()) return -1;
            QString t = texts[(size_t)wp];
            if (lpa) put_astr(lpa, 0x7FFFFFFF, t);
            return t.size();
        }
        case 0x18A: return wp >= 0 && wp < count ? (wp < (vb_i64)texts.size() ? texts[(size_t)wp].size() : 4) : -1;   /* LB_GETTEXTLEN */
        case 0x19A: if (wp < 0 || wp >= count) return -1; idata[(size_t)wp] = (vb_i32)lp; return 0;   /* LB_SETITEMDATA */
        case 0x199: return wp >= 0 && wp < count ? idata[(size_t)wp] : -1;   /* LB_GETITEMDATA */
        case 0x18F: case 0x1A2: {                             /* LB_FINDSTRING, LB_FINDSTRINGEXACT */
            QString t = sys_lptext(lpa);
            for (int i = (int)wp + 1; i < (int)texts.size(); i++)
                if (m == 0x1A2 ? texts[(size_t)i].compare(t, Qt::CaseInsensitive) == 0 : texts[(size_t)i].startsWith(t, Qt::CaseInsensitive)) return i;
            return -1;
        }
        case 0x186:                                           /* LB_SETCURSEL */
            if (!single()) return -1;
            if (wp < 0 || wp >= count) { cur = -1; queue(); return wp == -1 ? 0 : -1; }
            select_single((int)wp, false);
            return wp;
        case 0x188: return single() ? cur : caret;           /* LB_GETCURSEL */
        case 0x187: return wp >= 0 && wp < count ? (is_sel((int)wp) ? 1 : 0) : -1;   /* LB_GETSEL */
        case 0x185: {                                         /* LB_SETSEL */
            if (single()) return -1;
            int i = (int)lp;
            if (i < 0) { if (wp) for (int k = 0; k < count; k++) sel.insert(k); else sel.clear(); }
            else if (i < count) { if (wp) sel.insert(i); else sel.erase(i); }
            else return -1;
            queue();
            return 0;
        }
        case 0x190: return single() ? -1 : (vb_i64)sel.size();   /* LB_GETSELCOUNT */
        case 0x191: {                                         /* LB_GETSELITEMS */
            if (single()) return -1;
            int n = 0;
            vb_i32 *p = (vb_i32 *)sys_lp(lpa, (int)std::max<vb_i64>(wp, 0) * 4);
            for (int i : sel) { if (n >= wp) break; if (p) p[n] = i; n++; }
            return n;
        }
        case 0x183: {                                         /* LB_SELITEMRANGEEX: first, last (first > last: off) */
            if (single()) return -1;
            int a = (int)wp, b = (int)lp;
            bool on = a <= b;
            for (int i = std::min(a, b); i <= std::max(a, b) && i < count; i++) if (i >= 0) { if (on) sel.insert(i); else sel.erase(i); }
            queue();
            return 0;
        }
        case 0x19B: {                                         /* LB_SELITEMRANGE: on, MAKELPARAM(first, last) */
            if (single()) return -1;
            int a = (int)(lp & 0xFFFF), b = (int)((lp >> 16) & 0xFFFF);
            for (int i = std::min(a, b); i <= std::max(a, b) && i < count; i++) { if (wp) sel.insert(i); else sel.erase(i); }
            queue();
            return 0;
        }
        case 0x19E: caret = wp >= 0 && wp < count ? (int)wp : caret; ensure_visible(caret); return 0;   /* LB_SETCARETINDEX */
        case 0x19F: return caret < 0 ? 0 : caret;           /* LB_GETCARETINDEX */
        case 0x19C: anchor = (int)wp; return 0;               /* LB_SETANCHORINDEX */
        case 0x19D: return anchor < 0 ? 0 : anchor;         /* LB_GETANCHORINDEX */
        case 0x197: top = std::max(0, (int)wp); update_scroll(); queue(); return 0;   /* LB_SETTOPINDEX */
        case 0x18E: return top;                               /* LB_GETTOPINDEX */
        case 0x1A0: {                                         /* LB_SETITEMHEIGHT */
            int h = (int)(lp & 0xFFFF);
            if (h <= 0 || h > 255) return -1;
            itemh = h; update_scroll(); queue();
            return 0;
        }
        case 0x1A1: return itemh;                             /* LB_GETITEMHEIGHT */
        case 0x198: {                                         /* LB_GETITEMRECT */
            if (wp < 0 || (wp >= count && wp != 0)) return -1;
            cc_rect_out(lpa, QRect(-horizontalScrollBar()->value(), ((int)wp - top) * itemh, std::max(viewport()->width(), hext), itemh));
            return 1;
        }
        case 0x1A9: {                                         /* LB_ITEMFROMPOINT: MAKELPARAM(x, y) */
            int y = (int)(short)((lp >> 16) & 0xFFFF), x = (int)(short)(lp & 0xFFFF);
            int i = row_at(QPoint(x, y));
            bool out = i >= count || y < 0 || x < 0 || x >= viewport()->width() || y >= viewport()->height();
            i = std::max(0, std::min(i, count - 1));
            return (vb_i64)(((vb_u32)(out ? 1 : 0) << 16) | (vb_u32)(i & 0xFFFF));
        }
        case 0x1B2: return rows();                            /* LB_GETLISTBOXINFO */
        case 0x194: hext = (int)wp; update_scroll(); queue(); return 0;   /* LB_SETHORIZONTALEXTENT */
        case 0x193: return hext;                              /* LB_GETHORIZONTALEXTENT */
        case 0x195: return 0;                                 /* LB_SETCOLUMNWIDTH */
        case 0x0B: redraw = wp != 0; if (redraw) queue(); return 0;   /* WM_SETREDRAW */
        case 0x115: case 0x114: {                             /* WM_VSCROLL, WM_HSCROLL */
            QScrollBar *b = m == 0x115 ? verticalScrollBar() : horizontalScrollBar();
            int code = (int)(wp & 0xFFFF), v = b->value();
            switch (code) {
            case 0: v -= b->singleStep(); break; case 1: v += b->singleStep(); break;
            case 2: v -= b->pageStep(); break; case 3: v += b->pageStep(); break;
            case 4: case 5: v = (int)((wp >> 16) & 0xFFFF); break;
            case 6: v = b->minimum(); break; case 7: v = b->maximum(); break;
            }
            b->setValue(v);
            return 0;
        }
        case 0x30: {                                          /* WM_SETFONT */
            font = (vb_i32)wp;
            if (GdiObj *f = gdi_of((vb_i32)wp)) if (f->type == 5) setFont(f->font);
            if (lp) queue();
            return combo ? 0 : -2;
        }
        case 0x31: return font;                               /* WM_GETFONT */
        }
        return -2;
    }
protected:
    void scrollContentsBy(int, int) override { top = verticalScrollBar()->value(); queue(); }
    void resizeEvent(QResizeEvent *e) override { QAbstractScrollArea::resizeEvent(e); update_scroll(); queue(); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(viewport());
        int W = viewport()->width(), H = viewport()->height();
        if (!g->img.isNull()) p.drawImage(QPoint(0, 0), g->img, QRect(0, 0, W, H));
    }
    void focusInEvent(QFocusEvent *e) override { QAbstractScrollArea::focusInEvent(e); queue(); }
    void focusOutEvent(QFocusEvent *e) override { QAbstractScrollArea::focusOutEvent(e); queue(); }
    void changeEvent(QEvent *e) override { QAbstractScrollArea::changeEvent(e); if (e->type() == QEvent::EnabledChange) queue(); }
    void hideEvent(QHideEvent *e) override { QAbstractScrollArea::hideEvent(e); if (combo && isWindow() && closed) closed(); }
    void mousePressEvent(QMouseEvent *e) override
    {
        QPoint pt = ev_pos(e).toPoint();
        if (combo) return;                      /* (a click outside the popup closes it: Qt) */
        setFocus(Qt::MouseFocusReason);
        int i = row_at(pt);
        if (i < 0 || i >= count || nosel()) { queue(); return; }
        if (single()) { select_single(i, true); return; }
        if (multi()) { if (sel.count(i)) sel.erase(i); else sel.insert(i); caret = i; queue(); notify(1); return; }
        if (e->modifiers() & Qt::ShiftModifier) {
            if (!(e->modifiers() & Qt::ControlModifier)) sel.clear();
            int a = anchor < 0 ? i : anchor;
            for (int k = std::min(a, i); k <= std::max(a, i); k++) sel.insert(k);
        } else if (e->modifiers() & Qt::ControlModifier) { if (sel.count(i)) sel.erase(i); else sel.insert(i); anchor = i; }
        else { sel.clear(); sel.insert(i); anchor = i; }
        caret = i;
        queue();
        notify(1);
    }
    void mouseReleaseEvent(QMouseEvent *e) override
    {
        if (!combo) return;
        QPoint pt = ev_pos(e).toPoint();
        int i = row_at(pt);
        if (viewport()->rect().contains(pt) && i >= 0 && i < count && picked) picked(i);
    }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (!combo) return;
        int i = row_at(ev_pos(e).toPoint());
        if (i >= 0 && i < count && i != hot) { hot = i; queue(); }
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override
    {
        if (combo) return;
        int i = row_at(ev_pos(e).toPoint());
        if (i >= 0 && i < count) notify(2);   /* LBN_DBLCLK */
    }
    void keyPressEvent(QKeyEvent *e) override
    {
        int k = e->key(), from = combo ? (hot >= 0 ? hot : cur) : caret, to = from;
        switch (k) {
        case Qt::Key_Up: to = from - 1; break;
        case Qt::Key_Down: to = from + 1; break;
        case Qt::Key_PageUp: to = from - rows() + 1; break;
        case Qt::Key_PageDown: to = from + rows() - 1; break;
        case Qt::Key_Home: to = 0; break;
        case Qt::Key_End: to = count - 1; break;
        case Qt::Key_Return: case Qt::Key_Enter: if (combo && picked) picked(from); return;
        case Qt::Key_Escape: if (combo) hide(); return;
        case Qt::Key_Space: if (multi() && caret >= 0) { if (sel.count(caret)) sel.erase(caret); else sel.insert(caret); queue(); notify(1); } return;
        default: QAbstractScrollArea::keyPressEvent(e); return;
        }
        if (!count) return;
        to = std::max(0, std::min(to, count - 1));
        if (combo) { hot = to; ensure_visible(to); return; }
        if (single() && !nosel()) { select_single(to, true); return; }
        caret = to;
        if (ext() && !(e->modifiers() & Qt::ControlModifier)) {
            sel.clear();
            int a = (e->modifiers() & Qt::ShiftModifier) && anchor >= 0 ? anchor : to;
            if (!(e->modifiers() & Qt::ShiftModifier)) anchor = to;
            for (int i = std::min(a, to); i <= std::max(a, to); i++) sel.insert(i);
            notify(1);
        }
        ensure_visible(to);
    }
};

/* ================================================================ ListBox: LBS_OWNERDRAWFIXED / VARIABLE, LBS_NODATA */
class OdListBox : public CcBase {
public:
    OdList *l;
    explicit OdListBox(SysWnd *sw) : CcBase(sw)
    {
        l = new OdList(sw, this, false);
        setFocusProxy(l);
        l->itemh = od_measure(sw, 2, 0, l->itemh);
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override { return l->msg(m, wp, lpa); }
protected:
    void resizeEvent(QResizeEvent *) override { l->setGeometry(rect()); }
};

/* ================================================================ ComboBox: CBS_OWNERDRAWFIXED / VARIABLE */
class OdCombo : public CcBase {
public:
    OdList *list;
    QLineEdit *edit = nullptr;
    Gfx *fg;                                    /* the face's picture (the hDC of its WM_DRAWITEM) */
    int fieldh = 16, minvis = 30, dropw = 0;
    bool extui = false, queued = false;
    explicit OdCombo(SysWnd *sw) : CcBase(sw)
    {
        int cs = sw->style & 3;                 /* CBS_SIMPLE 1, CBS_DROPDOWN 2, CBS_DROPDOWNLIST 3 */
        list = new OdList(sw, this, true);
        if (cs != 1) list->setWindowFlags(Qt::Popup);
        else list->setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
        list->hide();
        if (cs == 1 || cs == 2) {
            edit = new QLineEdit(this);
            edit->setFrame(cs == 1);
            QPointer<SysWnd> sp(sw);
            QObject::connect(edit, &QLineEdit::textEdited, this, [sp]() { if (sp) { sys_command(sp, 6); sys_command(sp, 5); } });   /* CBN_EDITUPDATE, CBN_EDITCHANGE */
        }
        fg = od_gfx(this, this);
        setFocusPolicy(Qt::StrongFocus);
        if (edit) setFocusProxy(edit);
        list->picked = [this](int i) { pick(i); };
        list->closed = [this]() { if (s) sys_command(s, 8); queue(); };   /* CBN_CLOSEUP */
        fieldh = od_measure(sw, 3, -1, std::max(13, fontMetrics().height() + 2));
        list->itemh = od_measure(sw, 3, 0, list->itemh);
        if (cs == 1) list->show();
    }
    ~OdCombo() override { delete fg; }
    int cstyle() const { return s->style & 3; }
    QSize sizeHint() const override { return QSize(120, fieldh + 6); }
    QStyleOptionComboBox opt() const
    {
        QStyleOptionComboBox o;
        o.initFrom(this);
        o.rect = cstyle() == 1 ? QRect(0, 0, width(), fieldh + 6) : rect();
        o.editable = edit != nullptr;
        o.frame = true;
        o.subControls = cstyle() == 1 ? QStyle::SC_ComboBoxEditField | QStyle::SC_ComboBoxFrame : QStyle::SC_All;
        if (list->isVisible() && cstyle() != 1) o.state |= QStyle::State_On;
        if (hasFocus() || (edit && edit->hasFocus())) o.state |= QStyle::State_HasFocus;
        return o;
    }
    QRect field() const
    {
        QStyleOptionComboBox o = opt();
        return style()->subControlRect(QStyle::CC_ComboBox, &o, QStyle::SC_ComboBoxEditField, this);
    }
    void layout_parts()
    {
        if (edit) edit->setGeometry(cstyle() == 1 ? QRect(0, 0, width(), fieldh + 6) : field());
        if (cstyle() == 1) list->setGeometry(0, fieldh + 6, width(), std::max(0, height() - fieldh - 6));
    }
    void queue()
    {
        if (queued) return;
        queued = true;
        QTimer::singleShot(0, this, [this]() { render(); });
    }
    void render()                               /* the face: the selected item, drawn by the parent */
    {
        queued = false;
        if (edit) { update(); return; }
        int W = std::max(1, width()), H = std::max(1, height());
        if (fg->pw != W || fg->ph != H) gfx_resize(fg, W, H);
        QRect r = field();
        bool f = hasFocus() && !list->isVisible();
        { QPainter p(&fg->img); p.fillRect(r, palette().color(f ? QPalette::Highlight : QPalette::Base)); }
        od_drawitem(s, 3, list->cur, 0x1000 | (f ? 0x11 : 0) | (isEnabled() ? 0 : 4), hwnd_of(this), r,
                    list->cur >= 0 && list->cur < (int)list->idata.size() ? list->idata[(size_t)list->cur] : 0);   /* ODS_COMBOBOXEDIT */
        update();
    }
    void dropdown(bool on)
    {
        if (cstyle() == 1) return;
        if (!on) { list->hide(); return; }
        if (list->isVisible()) return;
        sys_command(s, 7);                      /* CBN_DROPDOWN */
        int n = std::max(1, std::min(list->count, minvis));
        int w = std::max(width(), dropw);
        int h = n * list->itemh + 2 + (list->hext > w ? list->horizontalScrollBar()->sizeHint().height() : 0);
        QPoint at = mapToGlobal(QPoint(0, height()));
        list->hot = list->cur;
        list->setGeometry(at.x(), at.y(), w, h);
        list->show();
        list->raise();
        list->top = 0;
        list->ensure_visible(list->cur);
        list->update_scroll();
        list->queue();
        queue();
    }
    void pick(int i)
    {
        int old = list->cur;
        list->cur = i;
        list->hot = -1;
        list->hide();
        if (edit && i >= 0 && i < (int)list->texts.size()) edit->setText(list->texts[(size_t)i]);
        queue();
        sys_command(s, 9);                      /* CBN_SELENDOK */
        if (old != i) sys_command(s, 1);        /* CBN_SELCHANGE */
    }
    void step(int d)
    {
        if (!list->count) return;
        int i = std::max(0, std::min(list->cur + d, list->count - 1));
        if (list->cur < 0) i = d > 0 ? 0 : list->count - 1;
        if (i == list->cur) return;
        list->cur = i;
        if (edit && i < (int)list->texts.size()) edit->setText(list->texts[(size_t)i]);
        queue();
        sys_command(s, 1);
    }
    QString text() const
    {
        if (edit) return edit->text();
        int i = list->cur;
        return i >= 0 && i < (int)list->texts.size() ? list->texts[(size_t)i] : QString();
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override
    {
        vb_i64 lp = lpa ? A(lpa) : 0;
        static const vb_u32 cb2lb[][2] = { { 0x143, 0x180 }, { 0x14A, 0x181 }, { 0x144, 0x182 }, { 0x148, 0x189 },
            { 0x149, 0x18A }, { 0x151, 0x19A }, { 0x150, 0x199 }, { 0x14C, 0x18F }, { 0x158, 0x1A2 } };
        for (auto &e : cb2lb) if (e[0] == m) return list->msg(e[1], wp, lpa);
        switch (m) {
        case 0x14B: list->msg(0x184, 0, nullptr); queue(); if (edit) edit->clear(); return 0;   /* CB_RESETCONTENT */
        case 0x146: return list->count;                       /* CB_GETCOUNT */
        case 0x147: return list->cur;                         /* CB_GETCURSEL */
        case 0x14E:                                           /* CB_SETCURSEL */
            if (wp < 0 || wp >= list->count) { list->cur = -1; queue(); if (edit) edit->clear(); return -1; }
            list->cur = (int)wp; queue();
            if (edit && wp < (vb_i64)list->texts.size()) edit->setText(list->texts[(size_t)wp]);
            return wp;
        case 0x153: {                                         /* CB_SETITEMHEIGHT: -1 the face */
            int h = (int)(lp & 0xFFFF);
            if (h <= 0 || h > 255) return -1;
            if (wp == -1) { fieldh = h; updateGeometry(); if (cstyle() != 1) s->resize(s->width(), fieldh + 6); layout_parts(); queue(); }
            else list->itemh = h;
            return 0;
        }
        case 0x154: return wp == -1 ? fieldh : list->itemh;   /* CB_GETITEMHEIGHT */
        case 0x14F: dropdown(wp != 0); return 1;             /* CB_SHOWDROPDOWN */
        case 0x157: return cstyle() != 1 && list->isVisible() ? 1 : 0;   /* CB_GETDROPPEDSTATE */
        case 0x15B: return list->top;                         /* CB_GETTOPINDEX */
        case 0x15C: return list->msg(0x197, wp, lpa);         /* CB_SETTOPINDEX */
        case 0x160: dropw = (int)wp; return std::max(width(), dropw);   /* CB_SETDROPPEDWIDTH */
        case 0x15F: return std::max(width(), dropw);          /* CB_GETDROPPEDWIDTH */
        case 0x15E: return list->msg(0x194, wp, lpa);         /* CB_SETHORIZONTALEXTENT */
        case 0x15D: return list->hext;                        /* CB_GETHORIZONTALEXTENT */
        case 0x141: if (edit) edit->setMaxLength(wp > 0 && wp < 32767 ? (int)wp : 32767); return 1;   /* CB_LIMITTEXT */
        case 0x140: {                                         /* CB_GETEDITSEL */
            int a = edit ? (edit->hasSelectedText() ? edit->selectionStart() : edit->cursorPosition()) : 0;
            int b = edit ? a + (int)edit->selectedText().size() : 0;
            if (vb_i32 *p = wp ? (vb_i32 *)vb_ptr_try((vb_i32)wp, 4) : nullptr) *p = a;
            if (vb_i32 *p = lp ? (vb_i32 *)vb_ptr_try((vb_i32)lp, 4) : nullptr) *p = b;
            return (vb_i64)(((vb_u32)b << 16) | (vb_u32)a);
        }
        case 0x142: {                                         /* CB_SETEDITSEL: MAKELPARAM(start, end) */
            if (!edit) return -1;
            int a = (int)(short)(lp & 0xFFFF), b = (int)(short)((lp >> 16) & 0xFFFF);
            if (a < 0) edit->deselect(); else edit->setSelection(a, (b < 0 ? edit->text().size() : b) - a);
            return 1;
        }
        case 0x1701: minvis = std::max(1, (int)wp); return 1;   /* CB_SETMINVISIBLE */
        case 0x1702: return minvis;                           /* CB_GETMINVISIBLE */
        case 0x155: extui = wp != 0; return 0;                /* CB_SETEXTENDEDUI */
        case 0x156: return extui;                             /* CB_GETEXTENDEDUI */
        case 0x152: {                                         /* CB_GETDROPPEDCONTROLRECT (screen) */
            QPoint at = mapToGlobal(QPoint(0, 0));
            int n = std::max(1, std::min(list->count, minvis));
            cc_rect_out(lpa, QRect(at.x(), at.y(), std::max(width(), dropw), height() + n * list->itemh + 2));
            return 1;
        }
        case 0x164: { vb_i32 v[13]; info(v); if (unsigned char *p = sys_lp(lpa, 52)) memcpy(p, v, 52); return 1; }   /* CB_GETCOMBOBOXINFO */
        case 0x0C:                                            /* WM_SETTEXT */
            if (edit) { edit->setText(sys_lptext(lpa)); return 1; }
            return -1;
        case 0x0D: { QString t = text(); return lpa ? put_astr(lpa, wp, t) : 0; }   /* WM_GETTEXT */
        case 0x0E: return text().size();                      /* WM_GETTEXTLENGTH */
        case 0x30: {                                          /* WM_SETFONT */
            s->font = (vb_i32)wp;
            list->msg(0x30, wp, lpa);
            if (GdiObj *f = gdi_of((vb_i32)wp)) if (f->type == 5) { setFont(f->font); if (edit) edit->setFont(f->font); }
            queue();
            return 0;
        }
        case 0x0B: list->redraw = wp != 0; if (wp) { list->queue(); queue(); } return 0;   /* WM_SETREDRAW */
        }
        return -2;
    }
    void info(vb_i32 v[13])                      /* COMBOBOXINFO (GetComboBoxInfo, CB_GETCOMBOBOXINFO) */
    {
        QRect f = field();
        QStyleOptionComboBox o = opt();
        QRect b = style()->subControlRect(QStyle::CC_ComboBox, &o, QStyle::SC_ComboBoxArrow, this);
        vb_i32 t[13] = { 52, f.left(), f.top(), f.left() + f.width(), f.top() + f.height(), b.left(), b.top(),
                         b.left() + b.width(), b.top() + b.height(), list->isVisible() ? 8 : 0, s->h,
                         edit ? hwnd_of(edit) : 0, hwnd_of(list) };
        memcpy(v, t, sizeof t);
    }
protected:
    void resizeEvent(QResizeEvent *) override { layout_parts(); queue(); }
    void showEvent(QShowEvent *) override { layout_parts(); queue(); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        QStyleOptionComboBox o = opt();
        style()->drawComplexControl(QStyle::CC_ComboBox, &o, &p, this);
        if (!edit && !fg->img.isNull()) { QRect r = field(); p.drawImage(r.topLeft(), fg->img, r); }
    }
    void focusInEvent(QFocusEvent *) override { sys_command(s, 3); queue(); }    /* CBN_SETFOCUS */
    void focusOutEvent(QFocusEvent *) override { sys_command(s, 4); queue(); }   /* CBN_KILLFOCUS */
    void changeEvent(QEvent *e) override { QWidget::changeEvent(e); if (e->type() == QEvent::EnabledChange) queue(); }
    void mousePressEvent(QMouseEvent *e) override
    {
        if (cstyle() == 1) return;
        setFocus(Qt::MouseFocusReason);
        if (edit && edit->geometry().contains(ev_pos(e).toPoint())) return;
        dropdown(!list->isVisible());
    }
    void wheelEvent(QWheelEvent *e) override { if (hasFocus()) step(e->angleDelta().y() > 0 ? -1 : 1); }
    void keyPressEvent(QKeyEvent *e) override
    {
        bool alt = e->modifiers() & Qt::AltModifier;
        switch (e->key()) {
        case Qt::Key_F4: dropdown(true); return;
        case Qt::Key_Down: if (alt || extui) dropdown(true); else step(1); return;
        case Qt::Key_Up: if (alt) dropdown(true); else step(-1); return;
        case Qt::Key_PageDown: step(minvis - 1); return;
        case Qt::Key_PageUp: step(-(minvis - 1)); return;
        case Qt::Key_Home: if (!edit) step(-list->count); return;
        case Qt::Key_End: if (!edit) step(list->count); return;
        }
        QWidget::keyPressEvent(e);
    }
};

/* the widget of an owner-drawn list / combo box of sys_create, or nullptr */
static QWidget *od_make(const QString &c, SysWnd *s)
{
    if (c == "listbox" && (s->style & 0x2030)) return new OdListBox(s);    /* LBS_OWNERDRAWFIXED / VARIABLE, LBS_NODATA */
    if (c == "combobox" && (s->style & 0x30)) return new OdCombo(s);       /* CBS_OWNERDRAWFIXED / VARIABLE */
    return nullptr;
}
/* the LB_ messages of a combo box's own list (the ComboLBox), which is no SysWnd */
static bool od_send(QWidget *w, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa, vb_i64 *r)
{
    auto *l = dynamic_cast<OdList *>(w);
    if (!l) return false;
    vb_i64 v = l->msg(msg, wp, lpa);
    if (v == -2) return false;
    if (l->combo && (msg == 0x1A7 || msg == 0x184))                       /* (the face shows the new state) */
        if (auto *oc = dynamic_cast<OdCombo *>(l->s->in)) oc->queue();
    *r = v;
    return true;
}
static bool od_combo_info(SysWnd *s, vb_i32 v[13])
{
    auto *oc = s ? dynamic_cast<OdCombo *>(s->in) : nullptr;
    if (!oc) return false;
    oc->info(v);
    return true;
}

/* ================================================================ a ComboBox of VB made owner-drawn
 * (Phase 59b) SetWindowLong(GWL_STYLE, ... Or CBS_OWNERDRAWFIXED Or CBS_HASSTRINGS) of a VB ComboBox in a WH_CBT hook
 * while it is created (HCBT_CREATEWND: wqweto's ctxOwnerDrawCombo of PrintersCombo): as Windows, its face and the
 * items of its list are drawn by its parent from then on - WM_DRAWITEM (ODT_COMBOBOX; the face with ODS_COMBOBOXEDIT
 * and the index of the selected item) into a picture whose hDC the parent draws on (a Gfx, "vbapigfx"), then shown.
 * WM_MEASUREITEM (-1: the face, 0: the items) goes to the parent at once, as Windows sends it from WM_CREATE: a
 * subclass the program puts on the parent later does not see it (VB6 the same); CB_SETITEMHEIGHT / CB_GETITEMHEIGHT
 * give the heights afterwards. The QComboBox stays (its items, its list, its events): only the drawing changes. */
#include <QStyledItemDelegate>
#include <QAbstractItemView>
struct VbOd;
static VbOd *vbod_of(QComboBox *cb) { return cb ? (VbOd *)(quintptr)cb->property("vbod").toULongLong() : nullptr; }
/* the parent of a VB control for its messages, as GetParent (winapi_gui.inc u_GetParent): the form or the control
   (a UserControl) it is in */
static vb_i32 vbod_parent(QWidget *w)
{
    for (QWidget *p = w ? w->parentWidget() : nullptr; p; p = p->parentWidget()) {
        if (dynamic_cast<FormWidget *>(p)) return hwnd_of(p);
        Ctl *c = ctl_of_widget(p);
        if (c && c->w == p) return hwnd_of(p);
        if (p->property("vbuctl").isValid()) return hwnd_of(p);   /* (a UserControl not placed yet: its own window) */
    }
    return 0;
}
struct VbOd : QObject {
    QPointer<QComboBox> cb;
    vb_i32 h;
    int itemh, fieldh;
    QWidget *facew;                             /* (hidden: the hDC of the face) */
    Gfx *fg, *lg = nullptr;                     /* the face's picture, the list's */
    bool busy = false;
    VbOd(QComboBox *c, vb_i32 hw) : QObject(c), cb(c), h(hw)
    {
        int fh = QFontMetrics(c->font()).height();
        itemh = fieldh = std::max(13, fh);
        facew = new QWidget(c);
        facew->hide();
        fg = od_gfx(facew, facew);              /* (shown by paint_face: a drawing's update of the combo box would paint
                                                   it again - without end) */
    }
    ~VbOd() override { delete fg; delete lg; }
    vb_i32 data(int i) const
    {
        Ctl *k = ctl_of_widget(cb);
        return k && i >= 0 && i < (int)k->itemdata.size() ? (vb_i32)k->itemdata[(size_t)i] : 0;
    }
    vb_i64 to_parent(vb_u32 msg, vb_i64 wp, vb_i64 lp)
    {
        vb_i32 p = vbod_parent(cb);
        if (!p) return 0;
        if (ApiWnd *w = apiwnd(p)) return w->send((vb_i32)msg, (vb_i32)wp, (vb_i32)lp);
        if (sub_hooked(p)) return sub_dispatch(p, msg, wp, lp, 1, nullptr, nullptr);
        return 0;
    }
    void measure()                              /* WM_MEASUREITEM: the face (-1), the items (0) */
    {
        for (int i = -1; i <= 0; i++) {
            static unsigned char mis[24];
            vb_i32 v[6] = { 3, 0, i, 0, i < 0 ? fieldh : itemh, 0 };
            memcpy(mis, v, sizeof v);
            to_parent(0x2C, 0, vb_varptr(mis, 24));
            vb_i32 nh; memcpy(&nh, mis + 16, 4);
            if (nh > 0 && nh < 256) (i < 0 ? fieldh : itemh) = nh;
        }
    }
    /* WM_DRAWITEM of item i (-1: none) in r of the picture whose hDC is dc */
    void draw(int i, vb_i32 state, vb_i32 dc, const QRect &r)
    {
        if (busy) return;
        busy = true;
        static unsigned char dis[48];
        memset(dis, 0, sizeof dis);
        vb_i32 v[12] = { 3, 0, i, 1, state, h, dc, r.left(), r.top(), r.left() + r.width(), r.top() + r.height(), data(i) };
        memcpy(dis, v, sizeof v);                /* (ODT_COMBOBOX, ODA_DRAWENTIRE) */
        to_parent(0x2B, 0, vb_varptr(dis, 48));
        busy = false;
    }
    QStyleOptionComboBox opt() const
    {
        QStyleOptionComboBox o;
        o.initFrom(cb);
        o.editable = false;
        o.frame = true;
        o.subControls = QStyle::SC_All;
        if (cb->view() && cb->view()->isVisible()) o.state |= QStyle::State_On;
        return o;
    }
    void paint_face()
    {
        QPainter p(cb);
        QStyleOptionComboBox o = opt();
        cb->style()->drawComplexControl(QStyle::CC_ComboBox, &o, &p, cb);
        QRect r = cb->style()->subControlRect(QStyle::CC_ComboBox, &o, QStyle::SC_ComboBoxEditField, cb);
        if (r.isEmpty()) return;
        int W = std::max(1, cb->width()), H = std::max(1, cb->height());
        if (fg->pw != W || fg->ph != H) gfx_resize(fg, W, H);
        bool f = cb->hasFocus() && !(cb->view() && cb->view()->isVisible());
        { QPainter q(&fg->img); q.fillRect(r, cb->palette().color(QPalette::Base)); }
        draw(cb->currentIndex(), 0x1000 | (f ? 0x11 : 0) | (cb->isEnabled() ? 0 : 4), hwnd_of(facew), r);   /* ODS_COMBOBOXEDIT */
        p.drawImage(r.topLeft(), fg->img, r);
    }
    void command(int code)                      /* WM_COMMAND (CBN_*) to the parent, as Windows' combo box sends it */
    {
        to_parent(0x111, (vb_i64)(vb_u32)((vb_u32)code << 16), h);
    }
    void fit_list()                             /* the dropped list as high as its rows (Qt measured them before they
                                                   became higher: two of three printers of PrintersCombo showed) */
    {
        QAbstractItemView *v = cb ? cb->view() : nullptr;
        QWidget *box = v ? v->window() : nullptr;
        if (!box || box == cb->window() || !box->isVisible()) return;
        int n = std::max(1, std::min(cb->count(), cb->maxVisibleItems()));
        int want = n * itemh + (box->height() - v->viewport()->height());
        if (box->height() >= want) return;
        QRect g = box->geometry();
        g.setHeight(want);
        QScreen *sc = QGuiApplication::screenAt(g.topLeft());
        if (sc && g.bottom() > sc->availableGeometry().bottom()) g.moveBottom(sc->availableGeometry().bottom());
        box->setGeometry(g);
    }
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (o == cb && e->type() == QEvent::Paint) { paint_face(); return true; }
        if (cb && cb->view() && o == cb->view()->window() && o != cb->window()) {
            if (e->type() == QEvent::Show) {
                command(7);                     /* CBN_DROPDOWN */
                QPointer<VbOd> me(this);
                QTimer::singleShot(0, this, [me]() { if (me) me->fit_list(); });
            } else if (e->type() == QEvent::Hide) {
                command(8);                     /* CBN_CLOSEUP */
                if (cb) cb->update();
            }
        }
        return false;
    }
    void set_field(int hgt)                     /* CB_SETITEMHEIGHT -1: the face, the combo box as high as it and its edge */
    {
        fieldh = hgt;
        QStyleOptionComboBox o = opt();
        QRect all = cb->rect(), f = cb->style()->subControlRect(QStyle::CC_ComboBox, &o, QStyle::SC_ComboBoxEditField, cb);
        int edge = std::max(4, all.height() - f.height());
        cb->setFixedHeight(fieldh + edge);
        cb->update();
    }
};
class VbOdDelegate : public QStyledItemDelegate {
public:
    VbOd *od;
    VbOdDelegate(VbOd *d, QObject *parent) : QStyledItemDelegate(parent), od(d) {}
    QSize sizeHint(const QStyleOptionViewItem &o, const QModelIndex &) const override { return QSize(o.rect.width(), od->itemh); }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &ix) const override
    {
        QComboBox *cb = od->cb;
        QWidget *vp = cb && cb->view() ? cb->view()->viewport() : nullptr;
        if (!vp || od->busy) { QStyledItemDelegate::paint(p, o, ix); return; }
        if (!od->lg) od->lg = od_gfx(vp, od->facew);   /* (the same: no update of the list from its drawing) */
        int W = std::max(1, vp->width()), H = std::max(1, vp->height());
        if (od->lg->pw != W || od->lg->ph != H) gfx_resize(od->lg, W, H);
        QRect r = o.rect;
        { QPainter q(&od->lg->img); q.fillRect(r, o.palette.color(QPalette::Base)); }
        vb_i32 st = ((o.state & QStyle::State_Selected) ? 0x11 : 0) | (cb->isEnabled() ? 0 : 4);   /* ODS_SELECTED, ODS_FOCUS */
        od->draw(ix.row(), st, hwnd_of(vp), r);
        p->drawImage(r.topLeft(), od->lg->img, r);
    }
};
/* SetWindowLong of the style of a VB ComboBox with CBS_OWNERDRAWFIXED / VARIABLE (winapi_gui.inc) */
static void vbcombo_od(QComboBox *cb, vb_i32 h)
{
    if (!cb || vbod_of(cb)) return;
    auto *d = new VbOd(cb, h);
    cb->setProperty("vbod", (qulonglong)(quintptr)d);
    cb->installEventFilter(d);
    cb->setItemDelegate(new VbOdDelegate(d, cb));
    if (cb->view() && cb->view()->window() != cb->window()) cb->view()->window()->installEventFilter(d);   /* (its popup) */
    QObject::connect(cb, QOverload<int>::of(&QComboBox::activated), d, [d](int) {   /* the user's choice */
        d->command(1); d->command(9);           /* CBN_SELCHANGE, CBN_SELENDOK */
    });
    d->measure();
    cb->update();
}
/* the height a VB ComboBox keeps when the program sizes it (SetWindowPos, MoveWindow: sys_clamp_cy): its face's, as
   in VB6; the rest is the height of its dropped list, as Windows takes it (ctxOwnerDrawCombo's DropdownRows) */
static int vbcombo_rows(QComboBox *cb, int cy)
{
    int hh = cb->height() > 0 ? cb->height() : cb->sizeHint().height();
    if (cy <= hh + 4) return cy;
    VbOd *d = vbod_of(cb);
    int ih = d ? d->itemh : std::max(1, cb->view() ? cb->view()->sizeHintForRow(0) : 0);
    if (ih <= 0) ih = QFontMetrics(cb->font()).height() + 2;
    cb->setMaxVisibleItems(std::max(1, (cy - hh) / ih));
    return hh;
}
/* CB_SETITEMHEIGHT, CB_GETITEMHEIGHT of such a combo box (send_message) */
static bool vbcombo_od_msg(QComboBox *cb, vb_u32 msg, vb_i64 wp, vb_i64 lp, vb_i64 *r)
{
    VbOd *d = vbod_of(cb);
    if (!d) return false;
    if (msg == 0x153) {
        int hgt = (int)(lp & 0xFFFF);
        if (hgt <= 0 || hgt > 255) { *r = -1; return true; }
        if (wp == -1) d->set_field(hgt);
        else {                                  /* (the list lays its rows out again: the popup's height from them) */
            d->itemh = hgt;
            if (auto *dg = qobject_cast<QAbstractItemDelegate *>(cb->itemDelegate()))
                for (int i = 0; i < cb->count(); i++) emit dg->sizeHintChanged(cb->model()->index(i, cb->modelColumn()));
            if (cb->view()) cb->view()->doItemsLayout();
        }
        *r = 0;
        return true;
    }
    if (msg == 0x154) { *r = wp == -1 ? d->fieldh : d->itemh; return true; }
    return false;
}
