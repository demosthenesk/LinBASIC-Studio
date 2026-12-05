/* comctl2.inc - more classes of comctl32 for CreateWindowEx (issue #5: Krool's VBCCR, ComCtlsDemo): SysTabControl32,
 * ToolbarWindow32, ReBarWindow32, msctls_hotkey32, SysAnimate32 (RLE8 / uncompressed AVI clips) and SysPager - each a
 * widget of Qt behind its SysWnd (CcBase: its messages first, then the common ones of winapi_ctl.inc), which tells
 * its parent what happens as comctl32 does (WM_NOTIFY: TCN_, TBN_, RBN_, PGN_; WM_COMMAND: a button of a tool bar,
 * EN_CHANGE of a hot key, ACN_START / ACN_STOP). The structures are those of 32-bit Windows (VB6's Types).
 * Included by winapi_ctl.inc (after trackbar.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QStyleOptionTab>
#include <QStyleOptionToolButton>
#include <QStyleOptionTabWidgetFrame>

static void sys_settext(SysWnd *s, const QString &v);   /* (winapi_ctl.inc) */
class CcBase : public QWidget {
public:
    SysWnd *s;
    explicit CcBase(SysWnd *sw) : QWidget(sw), s(sw) {}
    virtual vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) = 0;   /* -2: not one of its own */
};
static vb_i32 cc_get32(const unsigned char *p) { vb_i32 v; memcpy(&v, p, 4); return v; }
static void cc_put32(unsigned char *p, vb_i32 v) { memcpy(p, &v, 4); }
static void cc_rect_out(vb_dllarg *lpa, const QRect &r)
{
    unsigned char *p = sys_lp(lpa, 16);
    if (!p) return;
    cc_put32(p, r.left()); cc_put32(p + 4, r.top()); cc_put32(p + 8, r.left() + r.width()); cc_put32(p + 12, r.top() + r.height());
}
static QPixmap cc_image(vb_i32 iml, int i, bool disabled = false)
{
    ImgList *l = iml ? iml_of(iml) : nullptr;
    if (!l || i < 0 || i >= (int)l->imgs.size()) return QPixmap();
    QPixmap pm = QPixmap::fromImage(l->imgs[(size_t)i]);
    if (disabled) {
        QImage g = l->imgs[(size_t)i].convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < g.height(); y++)
            for (int x = 0; x < g.width(); x++) {
                QRgb c = g.pixel(x, y);
                int v = (qGray(c) + 2 * 192) / 3;
                g.setPixel(x, y, qRgba(v, v, v, qAlpha(c)));
            }
        pm = QPixmap::fromImage(g);
    }
    return pm;
}
static QSize cc_iml_size(vb_i32 iml) { ImgList *l = iml ? iml_of(iml) : nullptr; return l ? QSize(l->cx, l->cy) : QSize(0, 0); }

#include "richedit.inc"                     /* RICHEDIT50W, RichEdit20W / A */

/* ================================================================ SysTabControl32 */
class TabCtl : public CcBase {
public:
    struct Item { QString text; int img = -1; vb_i32 lparam = 0, state = 0; };
    std::vector<Item> items;
    std::vector<QRect> rects;
    int cur = -1, focus = -1, fixw = 0, fixh = 0, minw = -1, rows = 1, hot = -1;
    vb_i32 iml = 0, tips = 0, ex = 0;
    explicit TabCtl(SysWnd *sw) : CcBase(sw) { setMouseTracking(true); setAttribute(Qt::WA_Hover); }
    int st() const { return s->style; }
    int rowh() const
    {
        QSize is = cc_iml_size(iml);
        int h = std::max(fontMetrics().height(), is.height()) + 6;
        return fixh > 0 ? fixh : h;
    }
    int tabsh() const { return items.empty() ? 0 : rows * rowh() + 2; }
    void layout()
    {
        rects.assign(items.size(), QRect());
        int h = rowh(), x = 2, row = 0, W = std::max(width(), 10);
        QSize is = cc_iml_size(iml);
        std::vector<int> rowof(items.size());
        for (size_t i = 0; i < items.size(); i++) {
            int w = fixw > 0 && (st() & 0x400) ? fixw
                  : fontMetrics().horizontalAdvance(QString(items[i].text).remove('&')) + 12 + (items[i].img >= 0 && iml ? is.width() + 4 : 0);
            if (minw >= 0) w = std::max(w, minw); else w = std::max(w, 42);
            if ((st() & 0x200) && x + w > W - 2 && x > 2) { row++; x = 2; }   /* TCS_MULTILINE */
            rects[i] = QRect(x, 0, w, h);
            rowof[i] = row;
            x += w;
        }
        rows = row + 1;
        bool bottom = st() & 2;
        for (size_t i = 0; i < items.size(); i++) {
            int r = rows - 1 - rowof[i];                /* (the row of the selected tab is next to the body: simplified) */
            int y = bottom ? height() - (r + 1) * h - 2 : r * h + 2;
            rects[i].moveTop(y);
        }
        update();
    }
    QRect body() const
    {
        int th = tabsh();
        if (st() & 2) return QRect(0, 0, width(), height() - th);
        return QRect(0, th, width(), height() - th);
    }
    int hit(QPoint p) const { for (size_t i = 0; i < rects.size(); i++) if (rects[i].contains(p)) return (int)i; return -1; }
    void select(int i, bool notify)
    {
        if (i == cur) return;
        if (notify) {
            unsigned char b[12];
            if (sys_notify(s, -552, b, 12)) return;     /* TCN_SELCHANGING: TRUE keeps the selection */
        }
        cur = i; focus = i;
        update();
        if (notify) { unsigned char b[12]; sys_notify(s, -551, b, 12); }   /* TCN_SELCHANGE */
    }
    void item_in(Item &it, const unsigned char *p, bool wide)
    {
        vb_i32 mask = cc_get32(p);
        if (mask & 1) it.text = sys_ptext(cc_get32(p + 12), wide);
        if (mask & 2) it.img = cc_get32(p + 20);
        if (mask & 8) it.lparam = cc_get32(p + 24);
        if (mask & 0x10) { vb_i32 sm = cc_get32(p + 8); it.state = (it.state & ~sm) | (cc_get32(p + 4) & sm); }
    }
    void item_out(const Item &it, unsigned char *p, bool wide)
    {
        vb_i32 mask = cc_get32(p);
        if (mask & 1) sys_ptext_out(cc_get32(p + 12), cc_get32(p + 16), it.text, wide);
        if (mask & 2) cc_put32(p + 20, it.img);
        if (mask & 8) cc_put32(p + 24, it.lparam);
        if (mask & 0x10) cc_put32(p + 4, it.state & cc_get32(p + 8));
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override
    {
        int n = (int)items.size();
        vb_i64 lp = lpa ? A(lpa) : 0;
        switch (m) {
        case 0x1302: return iml;                                    /* TCM_GETIMAGELIST */
        case 0x1303: { vb_i32 o = iml; iml = (vb_i32)lp; layout(); return o; }   /* TCM_SETIMAGELIST */
        case 0x1304: return n;                                      /* TCM_GETITEMCOUNT */
        case 0x1305: case 0x133C: {                                 /* TCM_GETITEMA / W */
            unsigned char *p = sys_lp(lpa, 28);
            if (!p || wp < 0 || wp >= n) return 0;
            item_out(items[(size_t)wp], p, m == 0x133C);
            return 1;
        }
        case 0x1306: case 0x133D: {                                 /* TCM_SETITEMA / W */
            unsigned char *p = sys_lp(lpa, 28);
            if (!p || wp < 0 || wp >= n) return 0;
            item_in(items[(size_t)wp], p, m == 0x133D);
            layout();
            return 1;
        }
        case 0x1307: case 0x133E: {                                 /* TCM_INSERTITEMA / W */
            unsigned char *p = sys_lp(lpa, 28);
            if (!p) return -1;
            Item it;
            item_in(it, p, m == 0x133E);
            int at = (int)std::max<vb_i64>(0, std::min<vb_i64>(wp, n));
            items.insert(items.begin() + at, it);
            if (cur >= at && n > 0) cur++;
            if (cur < 0) cur = 0;                                   /* (the first tab is selected) */
            layout();
            return at;
        }
        case 0x1308:                                                /* TCM_DELETEITEM */
            if (wp < 0 || wp >= n) return 0;
            items.erase(items.begin() + wp);
            if (cur == wp) cur = -1; else if (cur > wp) cur--;
            layout();
            return 1;
        case 0x1309: items.clear(); cur = -1; layout(); return 1;  /* TCM_DELETEALLITEMS */
        case 0x130A:                                                /* TCM_GETITEMRECT */
            if (wp < 0 || wp >= n) return 0;
            cc_rect_out(lpa, rects[(size_t)wp]);
            return 1;
        case 0x130B: return cur;                                    /* TCM_GETCURSEL */
        case 0x130C: { int o = cur; if (wp >= -1 && wp < n) { cur = (int)wp; focus = cur; update(); } return o; }   /* TCM_SETCURSEL */
        case 0x130D: {                                              /* TCM_HITTEST */
            unsigned char *p = sys_lp(lpa, 12);
            if (!p) return -1;
            int i = hit(QPoint(cc_get32(p), cc_get32(p + 4)));
            cc_put32(p + 8, i < 0 ? 1 : 6);                         /* TCHT_NOWHERE / TCHT_ONITEM */
            return i;
        }
        case 0x130E: return 1;                                      /* TCM_SETITEMEXTRA */
        case 0x1328: {                                              /* TCM_ADJUSTRECT */
            unsigned char *p = sys_lp(lpa, 16);
            if (!p) return 0;
            int l = cc_get32(p), t = cc_get32(p + 4), r = cc_get32(p + 8), b = cc_get32(p + 12), th = tabsh();
            bool bottom = st() & 2;
            if (wp) { l -= 2; r += 2; if (bottom) { t -= 2; b += th + 2; } else { t -= th + 2; b += 2; } }
            else { l += 2; r -= 2; if (bottom) { t += 2; b -= th + 2; } else { t += th + 2; b -= 2; } }
            cc_put32(p, l); cc_put32(p + 4, t); cc_put32(p + 8, r); cc_put32(p + 12, b);
            return 0;
        }
        case 0x1329: { vb_i64 o = ((vb_i64)rowh() << 16) | (fixw & 0xFFFF); fixw = (int)(lp & 0xFFFF); fixh = (int)((lp >> 16) & 0xFFFF); layout(); return o; }   /* TCM_SETITEMSIZE */
        case 0x132A: return 0;                                      /* TCM_REMOVEIMAGE */
        case 0x132B: return 0;                                      /* TCM_SETPADDING */
        case 0x132C: return rows;                                   /* TCM_GETROWCOUNT */
        case 0x132D: return tips;                                   /* TCM_GETTOOLTIPS */
        case 0x132E: tips = (vb_i32)wp; return 0;                   /* TCM_SETTOOLTIPS */
        case 0x132F: return focus;                                  /* TCM_GETCURFOCUS */
        case 0x1330: if (wp >= -1 && wp < n) focus = (int)wp; return 0;   /* TCM_SETCURFOCUS */
        case 0x1331: { int o = minw; minw = (int)lp; layout(); return o < 0 ? 42 : o; }   /* TCM_SETMINTABWIDTH */
        case 0x1332: for (auto &it : items) it.state &= ~1; update(); return 0;   /* TCM_DESELECTALL */
        case 0x1333:                                                /* TCM_HIGHLIGHTITEM */
            if (wp < 0 || wp >= n) return 0;
            if (lp & 0xFFFF) items[(size_t)wp].state |= 2; else items[(size_t)wp].state &= ~2;
            update();
            return 1;
        case 0x1334: { vb_i32 o = ex; vb_i32 mk = wp ? (vb_i32)wp : -1; ex = (ex & ~mk) | ((vb_i32)lp & mk); update(); return o; }   /* TCM_SETEXTENDEDSTYLE */
        case 0x1335: return ex;                                     /* TCM_GETEXTENDEDSTYLE */
        }
        return -2;
    }
protected:
    void resizeEvent(QResizeEvent *) override { layout(); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        QStyleOptionTabWidgetFrame fo;
        fo.initFrom(this);
        fo.rect = body();
        fo.shape = (st() & 2) ? QTabBar::RoundedSouth : QTabBar::RoundedNorth;
        style()->drawPrimitive(QStyle::PE_FrameTabWidget, &fo, &p, this);
        QSize is = cc_iml_size(iml);
        for (size_t i = 0; i < items.size(); i++) {
            QStyleOptionTab o;
            o.initFrom(this);
            o.rect = rects[i];
            if ((int)i == cur) o.rect.adjust(-2, (st() & 2) ? 0 : -2, 2, (st() & 2) ? 2 : 0);
            o.shape = fo.shape;
            o.text = items[i].text;
            o.state &= ~QStyle::State_Selected;
            if ((int)i == cur) o.state |= QStyle::State_Selected;
            if ((int)i == hot && (st() & 0x40)) o.state |= QStyle::State_MouseOver; else o.state &= ~QStyle::State_MouseOver;
            o.position = items.size() == 1 ? QStyleOptionTab::OnlyOneTab : i == 0 ? QStyleOptionTab::Beginning
                       : i + 1 == items.size() ? QStyleOptionTab::End : QStyleOptionTab::Middle;
            if (items[i].img >= 0 && iml) { o.icon = QIcon(cc_image(iml, items[i].img)); o.iconSize = is; }
            style()->drawControl(QStyle::CE_TabBarTabShape, &o, &p, this);
            QRect r = o.rect.adjusted(6, 0, -4, 0);
            if (!o.icon.isNull()) {
                p.drawPixmap(r.left(), r.top() + (r.height() - is.height()) / 2, cc_image(iml, items[i].img));
                r.setLeft(r.left() + is.width() + 4);
            }
            p.setPen(palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
            if (items[i].state & 2) p.setPen(palette().color(QPalette::Highlight));
            style()->drawItemText(&p, r, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextShowMnemonic, palette(), isEnabled(), items[i].text);
        }
    }
    void mousePressEvent(QMouseEvent *e) override
    {
        int i = hit(ev_pos(e).toPoint());
        if (e->button() == Qt::LeftButton && i >= 0) select(i, true);
        unsigned char b[12];
        if (e->button() == Qt::RightButton) sys_notify(s, -5, b, 12);   /* NM_RCLICK */
        else sys_notify(s, -2, b, 12);                                   /* NM_CLICK */
    }
    void mouseMoveEvent(QMouseEvent *e) override { int i = hit(ev_pos(e).toPoint()); if (i != hot) { hot = i; update(); } }
    void leaveEvent(QEvent *) override { if (hot != -1) { hot = -1; update(); } }
    void keyPressEvent(QKeyEvent *e) override
    {
        int n = (int)items.size();
        if (!n) return;
        if (e->key() == Qt::Key_Right || e->key() == Qt::Key_Down) select(std::min(cur + 1, n - 1), true);
        else if (e->key() == Qt::Key_Left || e->key() == Qt::Key_Up) select(std::max(cur - 1, 0), true);
        else if (e->key() == Qt::Key_Home) select(0, true);
        else if (e->key() == Qt::Key_End) select(n - 1, true);
    }
};

/* ================================================================ ToolbarWindow32 */
class ToolBarCtl : public CcBase {
public:
    struct Btn { vb_i32 img = -2, id = 0, data = 0, istr = -1, lparam = 0; unsigned char state = 4, bstyle = 0; QString text; int cx = 0; QRect r; };
    std::vector<Btn> btns;
    QStringList pool;                           /* TB_ADDSTRING */
    vb_i32 iml = 0, hotiml = 0, disiml = 0, presiml = 0, tips = 0, ex = 0;
    int bw = 0, bh = 0, bmw = 16, bmh = 16, minw = 0, maxw = 0, maxrows = 1, rows = 1, hot = -1, pressed = -1, padx = 7, pady = 6;
    bool down_arrow = false, anchor = false;
    explicit ToolBarCtl(SysWnd *sw) : CcBase(sw) { setMouseTracking(true); setAttribute(Qt::WA_Hover); }
    int st() const { return s->style; }
    bool list() const { return st() & 0x1000; }
    QSize bitmap() const { QSize z = cc_iml_size(iml); return z.isEmpty() ? QSize(bmw, bmh) : z; }
    QString text_of(const Btn &b) const
    {
        if (!b.text.isNull()) return b.text;
        if (b.istr >= 0 && b.istr < pool.size()) return pool[b.istr];
        return QString();
    }
    bool shows_text(const Btn &b) const
    {
        if (text_of(b).isEmpty() || maxrows == 0) return false;
        if (list() && (ex & 8)) return (b.bstyle & 0x40) != 0;   /* TBSTYLE_EX_MIXEDBUTTONS: BTNS_SHOWTEXT */
        return true;
    }
    int arrow_w(const Btn &b) const { return (b.bstyle & 0x80) ? 12 : ((b.bstyle & 8) && (ex & 1)) ? 14 : 0; }
    QSize natural(const Btn &b) const
    {
        QSize bm = bitmap();
        bool img = b.img >= 0 || b.img == -2 ? (iml != 0 && b.img >= 0) : false;
        QString t = shows_text(b) ? QString(text_of(b)).remove('&') : QString();
        int tw = t.isEmpty() ? 0 : fontMetrics().horizontalAdvance(t);
        int th = fontMetrics().height();
        int w, h;
        if (list()) { w = (img || !iml ? bm.width() : 0) + (tw ? tw + 4 + (img ? 4 : 0) : 0) + padx; h = std::max(bm.height(), tw ? th : 0) + pady; }
        else { w = std::max(bm.width(), tw) + padx; h = bm.height() + (tw ? th + 2 : 0) + pady; }
        return QSize(w + arrow_w(b), h);
    }
    void layout()
    {
        int x = 0, y = 0, rowh = 0;
        int h = bh;
        for (auto &b : btns) if (!(b.state & 8) && !(b.bstyle & 1)) h = std::max(h, natural(b).height());
        if (h <= 0) h = 22;
        rows = 1;
        for (size_t i = 0; i < btns.size(); i++) {
            Btn &b = btns[i];
            if (b.state & 8) { b.r = QRect(); continue; }   /* TBSTATE_HIDDEN */
            int w;
            if (b.bstyle & 1) w = b.img > 0 ? b.img : 8;   /* BTNS_SEP: its width in iBitmap */
            else if (b.cx > 0) w = b.cx;
            else if ((b.bstyle & 0x10) || list()) w = natural(b).width();   /* BTNS_AUTOSIZE */
            else w = std::max(bw > 0 ? bw : 0, natural(b).width());
            if (!(b.bstyle & 1)) { if (minw > 0) w = std::max(w, minw); if (maxw > 0) w = std::min(w, maxw + arrow_w(b)); }
            if ((st() & 0x200) && x > 0 && x + w > width()) { x = 0; y += h; rows++; }   /* TBSTYLE_WRAPABLE */
            b.r = QRect(x, y, w, h);
            x += w;
            if (b.state & 0x20) { x = 0; y += h; rows++; }   /* TBSTATE_WRAP */
            rowh = h;
        }
        (void)rowh;
        update();
    }
    int index_of(vb_i32 id) const { for (size_t i = 0; i < btns.size(); i++) if (btns[i].id == id) return (int)i; return -1; }
    int hit(QPoint p) const { for (size_t i = 0; i < btns.size(); i++) if (btns[i].r.contains(p)) return (int)i; return -1; }
    void btn_in(Btn &b, const unsigned char *p, bool wide)
    {
        b.img = cc_get32(p); b.id = cc_get32(p + 4); b.state = p[8]; b.bstyle = p[9]; b.data = cc_get32(p + 12);
        vb_i32 is = cc_get32(p + 16);
        if (is >= 0 && is < 0x10000) { b.istr = is; b.text = QString(); }
        else if (is == -1) { b.istr = -1; b.text = QString(); }
        else b.text = sys_ptext(is, wide);
    }
    void btn_out(const Btn &b, unsigned char *p)
    {
        cc_put32(p, b.img); cc_put32(p + 4, b.id); p[8] = b.state; p[9] = b.bstyle; p[10] = p[11] = 0;
        cc_put32(p + 12, b.data); cc_put32(p + 16, b.istr);
    }
    void notify_dropdown(int i)
    {
        static unsigned char b[12 + 4 + 20 + 4 + 4 + 16];
        memset(b, 0, sizeof b);
        cc_put32(b + 12, btns[(size_t)i].id);
        btn_out(btns[(size_t)i], b + 16);
        QRect r = btns[(size_t)i].r;
        cc_put32(b + 44, r.left()); cc_put32(b + 48, r.top()); cc_put32(b + 52, r.right() + 1); cc_put32(b + 56, r.bottom() + 1);
        sys_notify(s, -710, b, sizeof b);                         /* TBN_DROPDOWN */
    }
    void set_hot(int i)
    {
        if (i == hot) return;
        static unsigned char b[24];
        memset(b, 0, sizeof b);
        cc_put32(b + 12, hot >= 0 && hot < (int)btns.size() ? btns[(size_t)hot].id : 0);
        cc_put32(b + 16, i >= 0 ? btns[(size_t)i].id : 0);
        cc_put32(b + 20, i < 0 ? 0x20 : 0x1);                    /* HICF_LEAVING / HICF_MOUSE */
        int old = hot;
        hot = i;
        if (sys_notify(s, -713, b, sizeof b)) hot = old;          /* TBN_HOTITEMCHANGE: nonzero keeps it */
        update();
    }
    void click(int i)
    {
        Btn &b = btns[(size_t)i];
        if (b.bstyle & 2) {                                       /* BTNS_CHECK */
            if (b.bstyle & 4) {                                   /* BTNS_GROUP: one of its group */
                size_t a = (size_t)i, z = (size_t)i;
                while (a > 0 && (btns[a - 1].bstyle & 6) == 6) a--;
                while (z + 1 < btns.size() && (btns[z + 1].bstyle & 6) == 6) z++;
                for (size_t k = a; k <= z; k++) btns[k].state &= ~1;
                b.state |= 1;
            } else b.state ^= 1;
        }
        update();
        vb_i32 id = b.id;
        sys_to_parent(s, 0x111, (vb_i64)(vb_u32)(id & 0xFFFF), s->h);   /* WM_COMMAND, BN_CLICKED */
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override
    {
        int n = (int)btns.size();
        vb_i64 lp = lpa ? A(lpa) : 0;
        auto at_id = [&](vb_i64 id) { return index_of((vb_i32)id); };
        auto state_bit = [&](vb_i64 id, unsigned char bit, bool on) {
            int i = at_id(id); if (i < 0) return (vb_i64)0;
            if (on) btns[(size_t)i].state |= bit; else btns[(size_t)i].state &= ~bit;
            layout(); return (vb_i64)1;
        };
        auto is_bit = [&](vb_i64 id, unsigned char bit) { int i = at_id(id); return i < 0 ? (vb_i64)-1 : (vb_i64)((btns[(size_t)i].state & bit) != 0); };
        switch (m) {
        case 0x401: return state_bit(wp, 4, (lp & 0xFFFF) != 0);  /* TB_ENABLEBUTTON */
        case 0x402: return state_bit(wp, 1, (lp & 0xFFFF) != 0);  /* TB_CHECKBUTTON */
        case 0x403: return state_bit(wp, 2, (lp & 0xFFFF) != 0);  /* TB_PRESSBUTTON */
        case 0x404: return state_bit(wp, 8, (lp & 0xFFFF) != 0);  /* TB_HIDEBUTTON */
        case 0x405: return state_bit(wp, 0x10, (lp & 0xFFFF) != 0);   /* TB_INDETERMINATE */
        case 0x406: return state_bit(wp, 0x80, (lp & 0xFFFF) != 0);   /* TB_MARKBUTTON */
        case 0x409: return is_bit(wp, 4);                         /* TB_ISBUTTONENABLED */
        case 0x40A: return is_bit(wp, 1);                         /* TB_ISBUTTONCHECKED */
        case 0x40B: return is_bit(wp, 2);                         /* TB_ISBUTTONPRESSED */
        case 0x40C: return is_bit(wp, 8);                         /* TB_ISBUTTONHIDDEN */
        case 0x40D: return is_bit(wp, 0x10);                      /* TB_ISBUTTONINDETERMINATE */
        case 0x40E: return is_bit(wp, 0x80);                      /* TB_ISBUTTONHIGHLIGHTED */
        case 0x411: { int i = at_id(wp); if (i < 0) return 0; btns[(size_t)i].state = (unsigned char)lp; layout(); return 1; }   /* TB_SETSTATE */
        case 0x412: { int i = at_id(wp); return i < 0 ? -1 : btns[(size_t)i].state; }   /* TB_GETSTATE */
        case 0x414: case 0x444: case 0x415: case 0x443: {         /* TB_ADDBUTTONSA / W, TB_INSERTBUTTONA / W */
            bool ins = m == 0x415 || m == 0x443, wide = m == 0x444 || m == 0x443;
            int cnt = ins ? 1 : (int)wp;
            unsigned char *p = sys_lp(lpa, 20 * std::max(cnt, 1));
            if (!p || cnt < 0) return 0;
            int at = ins ? (int)std::max<vb_i64>(0, std::min<vb_i64>(wp, n)) : n;
            for (int k = 0; k < cnt; k++) { Btn b; btn_in(b, p + 20 * k, wide); btns.insert(btns.begin() + at + k, b); }
            layout();
            return 1;
        }
        case 0x416:                                               /* TB_DELETEBUTTON */
            if (wp < 0 || wp >= n) return 0;
            btns.erase(btns.begin() + wp); if (hot >= n - 1) hot = -1;
            layout();
            return 1;
        case 0x417: {                                             /* TB_GETBUTTON */
            unsigned char *p = sys_lp(lpa, 20);
            if (!p || wp < 0 || wp >= n) return 0;
            btn_out(btns[(size_t)wp], p);
            return 1;
        }
        case 0x418: return n;                                     /* TB_BUTTONCOUNT */
        case 0x419: return at_id(wp);                             /* TB_COMMANDTOINDEX */
        case 0x41B: return 0;                                     /* TB_CUSTOMIZE */
        case 0x41C: case 0x44C: return 1;                         /* TB_SAVERESTOREA / W */
        case 0x41D: case 0x433: {                                 /* TB_GETITEMRECT (index), TB_GETRECT (id) */
            int i = m == 0x433 ? at_id(wp) : (int)wp;
            if (i < 0 || i >= n || btns[(size_t)i].r.isNull()) return 0;
            cc_rect_out(lpa, btns[(size_t)i].r);
            return 1;
        }
        case 0x41E: return 0;                                     /* TB_BUTTONSTRUCTSIZE */
        case 0x41F: bw = (int)(lp & 0xFFFF); bh = (int)((lp >> 16) & 0xFFFF); layout(); return 1;   /* TB_SETBUTTONSIZE */
        case 0x420: bmw = (int)(lp & 0xFFFF); bmh = (int)((lp >> 16) & 0xFFFF); layout(); return 1;   /* TB_SETBITMAPSIZE */
        case 0x421: layout(); return 0;                           /* TB_AUTOSIZE */
        case 0x423: return tips;                                  /* TB_GETTOOLTIPS */
        case 0x424: tips = (vb_i32)wp; return 0;                  /* TB_SETTOOLTIPS */
        case 0x425: s->parent_h = (vb_i32)wp; return 0;           /* TB_SETPARENT */
        case 0x427: if (wp > 0) maxrows = (int)wp; layout(); return 0;   /* TB_SETROWS */
        case 0x428: return rows;                                  /* TB_GETROWS */
        case 0x42D: case 0x44B: {                                 /* TB_GETBUTTONTEXTA / W */
            int i = at_id(wp);
            if (i < 0) return -1;
            QString t = text_of(btns[(size_t)i]);
            if (lp) { if (m == 0x44B) wstr_put((vb_wchar *)vb_ptr_resolve(lp, (t.size() + 1) * 2), t.size() + 1, t); else sys_ptext_out((vb_i32)lp, t.size() + 1, t, false); }
            return t.size();
        }
        case 0x430: { vb_i32 o = iml; iml = (vb_i32)lp; layout(); return o; }   /* TB_SETIMAGELIST */
        case 0x431: return iml;
        case 0x434: { vb_i32 o = hotiml; hotiml = (vb_i32)lp; return o; }   /* TB_SETHOTIMAGELIST */
        case 0x435: return hotiml;
        case 0x436: { vb_i32 o = disiml; disiml = (vb_i32)lp; return o; }   /* TB_SETDISABLEDIMAGELIST */
        case 0x437: return disiml;
        case 0x468: { vb_i32 o = presiml; presiml = (vb_i32)lp; return o; }   /* TB_SETPRESSEDIMAGELIST */
        case 0x469: return presiml;
        case 0x438: s->style = (s->style & ~0xFFFF) | (vb_i32)(lp & 0xFFFF); layout(); return 0;   /* TB_SETSTYLE */
        case 0x439: return s->style & 0xFFFF;                     /* TB_GETSTYLE */
        case 0x43A: { int h = bh, w = bw; for (auto &b : btns) if (!b.r.isNull() && !(b.bstyle & 1)) { h = std::max(h, b.r.height()); w = std::max(w, b.r.width()); } return (vb_i64)(((vb_u32)h << 16) | (vb_u32)(w & 0xFFFF)); }   /* TB_GETBUTTONSIZE */
        case 0x43B: minw = (int)(lp & 0xFFFF); maxw = (int)((lp >> 16) & 0xFFFF); layout(); return 1;   /* TB_SETBUTTONWIDTH */
        case 0x43C: maxrows = (int)wp; layout(); return 1;        /* TB_SETMAXTEXTROWS */
        case 0x43F: case 0x441: case 0x440: case 0x442: {         /* TB_GETBUTTONINFOW / A, TB_SETBUTTONINFOW / A */
            unsigned char *p = sys_lp(lpa, 32);
            if (!p) return -1;
            vb_i32 mask = cc_get32(p + 4);
            int i = (mask & 0x80000000) ? (int)wp : at_id(wp);
            if (i < 0 || i >= n) return -1;
            Btn &b = btns[(size_t)i];
            bool wide = m == 0x43F || m == 0x440;
            if (m == 0x43F || m == 0x441) {
                if (mask & 0x20) cc_put32(p + 8, b.id);
                if (mask & 1) cc_put32(p + 12, b.img);
                if (mask & 4) p[16] = b.state;
                if (mask & 8) p[17] = b.bstyle;
                if (mask & 0x40) { vb_u16 cx = (vb_u16)b.r.width(); memcpy(p + 18, &cx, 2); }
                if (mask & 0x10) cc_put32(p + 20, b.lparam);
                if (mask & 2) sys_ptext_out(cc_get32(p + 24), cc_get32(p + 28), text_of(b), wide);
            } else {
                if (mask & 0x20) b.id = cc_get32(p + 8);
                if (mask & 1) b.img = cc_get32(p + 12);
                if (mask & 4) b.state = p[16];
                if (mask & 8) b.bstyle = p[17];
                if (mask & 0x40) { vb_u16 cx; memcpy(&cx, p + 18, 2); b.cx = cx; }
                if (mask & 0x10) b.lparam = cc_get32(p + 20);
                if (mask & 2) { vb_i32 tp = cc_get32(p + 24); b.text = tp ? sys_ptext(tp, wide) : QString(""); }
                layout();
            }
            return i;
        }
        case 0x445: {                                             /* TB_HITTEST */
            unsigned char *p = sys_lp(lpa, 8);
            if (!p) return -1;
            int i = hit(QPoint(cc_get32(p), cc_get32(p + 4)));
            if (i >= 0 && (btns[(size_t)i].bstyle & 1)) return -1 - i;
            return i < 0 ? -1 - n : i;
        }
        case 0x446: return 0;                                     /* TB_SETDRAWTEXTFLAGS */
        case 0x447: return hot;                                   /* TB_GETHOTITEM */
        case 0x448: { int o = hot; hot = wp >= 0 && wp < n ? (int)wp : -1; update(); return o; }   /* TB_SETHOTITEM */
        case 0x449: { bool o = anchor; anchor = wp != 0; return o; }   /* TB_SETANCHORHIGHLIGHT */
        case 0x44A: return anchor;
        case 0x44D: case 0x41A: {                                 /* TB_ADDSTRINGW / A */
            if (wp) return -1;                                    /* (a string resource: none here) */
            vb_i32 p = (vb_i32)lp;
            int first = pool.size();
            if (!p) return -1;
            /* the strings, each ended by a 0, the list by two */
            if (m == 0x44D) {
                for (int k = 0; k < 1024; k++) {
                    const vb_wchar *w = (const vb_wchar *)vb_ptr_try(p, 2);
                    if (!w || !*w) break;
                    QString t = sys_ptext(p, true);
                    pool << t;
                    p += (t.size() + 1) * 2;
                }
            } else {
                for (int k = 0; k < 1024; k++) {
                    const char *c = (const char *)vb_ptr_try(p, 1);
                    if (!c || !*c) break;
                    QString t = sys_ptext(p, false);
                    pool << t;
                    p += (int)strlen(c) + 1;
                }
            }
            return first;
        }
        case 0x44E: case 0x45A: {                                 /* TB_MAPACCELERATORA / W */
            QChar ch((ushort)wp);
            for (size_t i = 0; i < btns.size(); i++) {
                QString t = text_of(btns[i]);
                int a = t.indexOf('&');
                if (a >= 0 && a + 1 < t.size() && t[a + 1].toLower() == ch.toLower()) {
                    if (lpa) { unsigned char *p = sys_lp(lpa, 4); if (p) cc_put32(p, btns[i].id); }
                    return 1;
                }
            }
            return 0;
        }
        case 0x44F: { unsigned char *p = sys_lp(lpa, 8); if (p) { cc_put32(p, -1); cc_put32(p + 4, 0); } return 0; }   /* TB_GETINSERTMARK */
        case 0x450: case 0x458: return 0;                         /* TB_SETINSERTMARK, TB_SETINSERTMARKCOLOR */
        case 0x451: return 0;                                     /* TB_INSERTMARKHITTEST */
        case 0x452: {                                             /* TB_MOVEBUTTON */
            int a = (int)wp, b = (int)lp;
            if (a < 0 || a >= n || b < 0 || b >= n) return 0;
            Btn t = btns[(size_t)a]; btns.erase(btns.begin() + a); btns.insert(btns.begin() + b, t);
            layout();
            return 1;
        }
        case 0x454: { vb_i32 o = ex; ex = (vb_i32)lp; layout(); return o; }   /* TB_SETEXTENDEDSTYLE */
        case 0x455: return ex;                                    /* TB_GETEXTENDEDSTYLE */
        case 0x456: return (vb_i64)(((vb_u32)pady << 16) | (vb_u32)padx);   /* TB_GETPADDING */
        case 0x457: { vb_i64 o = ((vb_u32)pady << 16) | (vb_u32)padx; padx = (int)(lp & 0xFFFF); pady = (int)((lp >> 16) & 0xFFFF); layout(); return o; }   /* TB_SETPADDING */
        }
        return -2;
    }
protected:
    void resizeEvent(QResizeEvent *) override { layout(); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        QSize bm = bitmap();
        for (size_t i = 0; i < btns.size(); i++) {
            const Btn &b = btns[i];
            if (b.r.isNull()) continue;
            if (b.bstyle & 1) {                                   /* a separator */
                if (st() & 0x800) { int x = b.r.center().x(); p.setPen(palette().color(QPalette::Mid)); p.drawLine(x, b.r.top() + 2, x, b.r.bottom() - 2); p.setPen(palette().color(QPalette::Light)); p.drawLine(x + 1, b.r.top() + 2, x + 1, b.r.bottom() - 2); }
                continue;
            }
            bool en = (b.state & 4) && isEnabled();
            bool down = (b.state & 2) || ((int)i == pressed && !down_arrow) || (b.state & 1);
            QStyleOptionToolButton o;
            o.initFrom(this);
            o.rect = b.r;
            o.state &= ~(QStyle::State_MouseOver | QStyle::State_Sunken | QStyle::State_On | QStyle::State_Raised);
            if (!en) o.state &= ~QStyle::State_Enabled;
            if (en && ((int)i == hot || !(st() & 0x800))) o.state |= QStyle::State_Raised;
            if (en && (int)i == hot) o.state |= QStyle::State_MouseOver | QStyle::State_AutoRaise;
            if (down) o.state |= QStyle::State_Sunken;
            if (b.state & 1) o.state |= QStyle::State_On;
            if (down || (int)i == hot || !(st() & 0x800)) style()->drawPrimitive(QStyle::PE_PanelButtonTool, &o, &p, this);
            int aw = arrow_w(b);
            QRect r = b.r.adjusted(0, 0, -aw, 0);
            if (down) r.translate(1, 1);
            vb_i32 use = !en && disiml ? disiml : (int)i == hot && hotiml ? hotiml : iml;
            QPixmap pm = b.img >= 0 && use ? cc_image(use, b.img, !en && !disiml) : QPixmap();
            QString t = shows_text(b) ? text_of(b) : QString();
            p.setPen(palette().color(en ? QPalette::Active : QPalette::Disabled, QPalette::ButtonText));
            if (list()) {
                int x = r.left() + padx / 2;
                if (!pm.isNull()) { p.drawPixmap(x, r.top() + (r.height() - bm.height()) / 2, pm); x += bm.width() + 4; }
                if (!t.isEmpty()) style()->drawItemText(&p, QRect(x, r.top(), r.right() - x, r.height()), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextShowMnemonic, palette(), en, t);
            } else {
                int y = r.top() + pady / 2;
                if (!pm.isNull()) p.drawPixmap(r.left() + (r.width() - bm.width()) / 2, y, pm);
                if (!t.isEmpty()) style()->drawItemText(&p, QRect(r.left(), y + bm.height() + 1, r.width(), fontMetrics().height()), Qt::AlignHCenter | Qt::AlignTop | Qt::TextShowMnemonic, palette(), en, t);
            }
            if (aw) {                                             /* the arrow of a drop-down */
                QStyleOption a;
                a.initFrom(this);
                a.rect = QRect(b.r.right() - aw + 1, b.r.top(), aw, b.r.height());
                if (!en) a.state &= ~QStyle::State_Enabled;
                if ((b.bstyle & 8) && (ex & 1) && !(b.bstyle & 0x80) && ((int)i == hot || down)) { p.setPen(palette().color(QPalette::Mid)); p.drawLine(a.rect.left(), b.r.top() + 3, a.rect.left(), b.r.bottom() - 3); }
                style()->drawPrimitive(QStyle::PE_IndicatorArrowDown, &a, &p, this);
            }
        }
    }
    void mousePressEvent(QMouseEvent *e) override
    {
        int i = hit(ev_pos(e).toPoint());
        if (i < 0 || (btns[(size_t)i].bstyle & 1) || !(btns[(size_t)i].state & 4)) return;
        if (e->button() == Qt::RightButton) { unsigned char b[12 + 4 + 4 + 8 + 4]; memset(b, 0, sizeof b); sys_notify(s, -5, b, sizeof b); return; }
        if (e->button() != Qt::LeftButton) return;
        const Btn &b = btns[(size_t)i];
        int aw = arrow_w(b);
        down_arrow = aw && ev_pos(e).x() > b.r.right() - aw;
        pressed = i;
        update();
        if ((b.bstyle & 0x80) || ((b.bstyle & 8) && (down_arrow || !(ex & 1)))) {   /* the drop-down part: TBN_DROPDOWN at once */
            btns[(size_t)i].state |= 2; update();
            notify_dropdown(i);
            if (i < (int)btns.size()) btns[(size_t)i].state &= ~2;
            pressed = -1; update();
        }
    }
    void mouseReleaseEvent(QMouseEvent *e) override
    {
        int i = pressed;
        pressed = -1;
        update();
        if (i < 0 || i >= (int)btns.size() || e->button() != Qt::LeftButton) return;
        if (btns[(size_t)i].r.contains(ev_pos(e).toPoint())) click(i);
    }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        int i = hit(ev_pos(e).toPoint());
        if (i >= 0 && ((btns[(size_t)i].bstyle & 1) || !(btns[(size_t)i].state & 4))) i = -1;
        if (st() & 0x800 || true) set_hot(i);
    }
    void leaveEvent(QEvent *) override { set_hot(-1); }
};

/* ================================================================ ReBarWindow32 */
class ReBarCtl : public CcBase {
public:
    struct Band { vb_i32 style = 0, fore = 0, back = 0, img = -1, child = 0, cxmin = 0, cymin = 0, cx = 0, bmp = 0, id = 0,
                  cychild = 0, cymax = 0, cyint = 0, cxideal = 0, lparam = 0, cxheader = 0; QString text; bool colors = false;
                  QRect r, rc; };
    std::vector<Band> bands;
    vb_i32 iml = 0, bk = -1, tx = -1, tips = 0;
    int height_ = 0, rows = 0;
    explicit ReBarCtl(SysWnd *sw) : CcBase(sw) {}
    int st() const { return s->style; }
    int header_w(const Band &b) const
    {
        if (b.cxheader > 0) return b.cxheader;
        int w = 0;
        bool grip = !(b.style & 0x100) && (!(b.style & 2) || (b.style & 0x80));   /* RBBS_NOGRIPPER, RBBS_FIXEDSIZE */
        if (grip) w += 10;
        if (b.img >= 0 && iml) w += cc_iml_size(iml).width() + 3;
        if (!b.text.isEmpty() && !(b.style & 0x400)) w += fontMetrics().horizontalAdvance(QString(b.text).remove('&')) + 4;
        return w + (w ? 2 : 4);
    }
    int band_h(const Band &b) const
    {
        int h = std::max(b.cymin, (b.style & 0x40) && b.cychild > 0 ? b.cychild : 0);
        if (b.text.size() || (b.img >= 0 && iml)) h = std::max(h, std::max(fontMetrics().height(), cc_iml_size(iml).height()));
        return h + 4;
    }
    void layout()
    {
        int W = width(), y = 0;
        rows = 0;
        size_t i = 0;
        while (i < bands.size()) {
            size_t a = i, z = i;
            while (a < bands.size() && (bands[a].style & 8)) a++;  /* RBBS_HIDDEN */
            if (a >= bands.size()) break;
            z = a + 1;
            while (z < bands.size() && !((bands[z].style & 1) && !(bands[z].style & 8))) z++;   /* to the next RBBS_BREAK */
            int rh = 0, x = 0;
            std::vector<size_t> vis;
            for (size_t k = a; k < z; k++) if (!(bands[k].style & 8)) { vis.push_back(k); rh = std::max(rh, band_h(bands[k])); }
            if (!(st() & 0x200)) for (auto &bb : bands) if (!(bb.style & 8)) rh = std::max(rh, band_h(bb));   /* without RBS_VARHEIGHT: one height */
            for (size_t q = 0; q < vis.size(); q++) {
                Band &b = bands[vis[q]];
                int w = q + 1 == vis.size() ? W - x : std::max(b.cx, header_w(b) + b.cxmin);
                b.r = QRect(x, y, w, rh);
                int hw = header_w(b);
                int ch = (b.style & 0x40) && b.cychild > 0 ? std::min(b.cychild, rh - 4) : b.cymin;
                if (ch <= 0) ch = rh - 4;
                b.rc = QRect(x + hw, y + (rh - ch) / 2, std::max(0, w - hw - 4), ch);
                if (b.style & 4) b.rc.adjust(4, 0, -4, 0);        /* RBBS_CHILDEDGE */
                x += w + ((st() & 0x400) ? 2 : 0);
            }
            y += rh + ((st() & 0x400) ? 2 : 0);
            rows++;
            i = z;
        }
        for (auto &b : bands) {                                   /* the windows of the bands, on the bar */
            if (!b.child) continue;
            QWidget *cw = widget_of_hwnd(b.child);
            if (!cw) continue;
            if (cw->parentWidget() != this) { cw->setParent(this); }
            if (b.style & 8) { cw->hide(); continue; }
            cw->setGeometry(b.rc);
            cw->show();
            cw->raise();
        }
        int nh = std::max(y - ((st() & 0x400) && rows ? 2 : 0), 0);
        if (nh != height_) {
            height_ = nh;
            unsigned char b[12];
            sys_notify(s, -831, b, 12);                           /* RBN_HEIGHTCHANGE */
        }
        update();
    }
    void band_in(Band &b, const unsigned char *p, int size, bool wide)
    {
        vb_i32 mask = cc_get32(p + 4);
        if (mask & 1) b.style = cc_get32(p + 8);
        if (mask & 2) { b.fore = cc_get32(p + 12); b.back = cc_get32(p + 16); b.colors = true; }
        if (mask & 4) { vb_i32 tp = cc_get32(p + 20); b.text = tp ? sys_ptext(tp, wide) : QString(); }
        if (mask & 8) b.img = cc_get32(p + 28);
        if (mask & 0x10) b.child = cc_get32(p + 32);
        if (mask & 0x20) { b.cxmin = cc_get32(p + 36); b.cymin = cc_get32(p + 40); if (size >= 64) { b.cychild = cc_get32(p + 56); b.cymax = cc_get32(p + 60); } if (size >= 68) b.cyint = cc_get32(p + 64); }
        if (mask & 0x40) b.cx = cc_get32(p + 44);
        if (mask & 0x80) b.bmp = cc_get32(p + 48);
        if (mask & 0x100) b.id = cc_get32(p + 52);
        if ((mask & 0x200) && size >= 72) b.cxideal = cc_get32(p + 68);
        if ((mask & 0x400) && size >= 76) b.lparam = cc_get32(p + 72);
        if ((mask & 0x800) && size >= 80) b.cxheader = cc_get32(p + 76);
    }
    void band_out(const Band &b, unsigned char *p, int size, bool wide)
    {
        vb_i32 mask = cc_get32(p + 4);
        if (mask & 1) cc_put32(p + 8, b.style);
        if (mask & 2) { cc_put32(p + 12, b.colors ? b.fore : 0); cc_put32(p + 16, b.colors ? b.back : 0); }
        if (mask & 4) sys_ptext_out(cc_get32(p + 20), cc_get32(p + 24), b.text, wide);
        if (mask & 8) cc_put32(p + 28, b.img);
        if (mask & 0x10) cc_put32(p + 32, b.child);
        if (mask & 0x20) { cc_put32(p + 36, b.cxmin); cc_put32(p + 40, b.cymin); if (size >= 64) { cc_put32(p + 56, b.cychild); cc_put32(p + 60, b.cymax); } if (size >= 68) cc_put32(p + 64, b.cyint); }
        if (mask & 0x40) cc_put32(p + 44, b.r.isNull() ? b.cx : b.r.width());
        if (mask & 0x80) cc_put32(p + 48, b.bmp);
        if (mask & 0x100) cc_put32(p + 52, b.id);
        if ((mask & 0x200) && size >= 72) cc_put32(p + 68, b.cxideal);
        if ((mask & 0x400) && size >= 76) cc_put32(p + 72, b.lparam);
        if ((mask & 0x800) && size >= 80) cc_put32(p + 76, header_w(b));
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override
    {
        int n = (int)bands.size();
        vb_i64 lp = lpa ? A(lpa) : 0;
        switch (m) {
        case 0x401: case 0x40A: {                                 /* RB_INSERTBANDA / W */
            unsigned char *p = sys_lp(lpa, 4);
            int size = p ? cc_get32(p) : 0;
            if (!p || size < 52 || !(p = sys_lp(lpa, size))) return 0;
            Band b;
            band_in(b, p, size, m == 0x40A);
            int at = wp < 0 || wp > n ? n : (int)wp;
            bands.insert(bands.begin() + at, b);
            layout();
            return 1;
        }
        case 0x402:                                               /* RB_DELETEBAND */
            if (wp < 0 || wp >= n) return 0;
            { unsigned char b[12 + 8]; memset(b, 0, sizeof b); cc_put32(b + 12, (vb_i32)wp); cc_put32(b + 16, bands[(size_t)wp].id); sys_notify(s, -835, b, sizeof b); }   /* RBN_DELETINGBAND */
            if (QWidget *cw = bands[(size_t)wp].child ? widget_of_hwnd(bands[(size_t)wp].child) : nullptr) cw->hide();
            bands.erase(bands.begin() + wp);
            layout();
            { unsigned char b[12 + 8]; memset(b, 0, sizeof b); cc_put32(b + 12, (vb_i32)wp); sys_notify(s, -836, b, sizeof b); }   /* RBN_DELETEDBAND */
            return 1;
        case 0x403: { unsigned char *p = sys_lp(lpa, 12); if (p && (cc_get32(p + 4) & 1)) cc_put32(p + 8, iml); return 1; }   /* RB_GETBARINFO */
        case 0x404: { unsigned char *p = sys_lp(lpa, 12); if (p && (cc_get32(p + 4) & 1)) { iml = cc_get32(p + 8); layout(); } return 1; }   /* RB_SETBARINFO */
        case 0x406: case 0x40B: {                                 /* RB_SETBANDINFOA / W */
            unsigned char *p = sys_lp(lpa, 4);
            int size = p ? cc_get32(p) : 0;
            if (!p || size < 52 || wp < 0 || wp >= n || !(p = sys_lp(lpa, size))) return 0;
            band_in(bands[(size_t)wp], p, size, m == 0x40B);
            layout();
            return 1;
        }
        case 0x405: case 0x41C: case 0x41D: {                     /* RB_GETBANDINFO (old), W, A */
            unsigned char *p = sys_lp(lpa, 4);
            int size = p ? cc_get32(p) : 0;
            if (!p || size < 52 || wp < 0 || wp >= n || !(p = sys_lp(lpa, size))) return 0;
            band_out(bands[(size_t)wp], p, size, m == 0x41C);
            return 1;
        }
        case 0x407: s->parent_h = (vb_i32)wp; return 0;           /* RB_SETPARENT */
        case 0x408: {                                             /* RB_HITTEST */
            unsigned char *p = sys_lp(lpa, 16);
            if (!p) return -1;
            QPoint pt(cc_get32(p), cc_get32(p + 4));
            for (int i = 0; i < n; i++)
                if (bands[(size_t)i].r.contains(pt)) {
                    int flags = pt.x() < bands[(size_t)i].r.left() + 10 && !(bands[(size_t)i].style & 0x100) ? 4 : bands[(size_t)i].rc.contains(pt) ? 3 : 2;   /* RBHT_GRABBER / CLIENT / CAPTION */
                    cc_put32(p + 8, flags); cc_put32(p + 12, i);
                    return i;
                }
            cc_put32(p + 8, 1); cc_put32(p + 12, -1);
            return -1;
        }
        case 0x409: if (wp < 0 || wp >= n) return 0; cc_rect_out(lpa, bands[(size_t)wp].r); return 1;   /* RB_GETRECT */
        case 0x40C: return n;                                     /* RB_GETBANDCOUNT */
        case 0x40D: return rows;                                  /* RB_GETROWCOUNT */
        case 0x40E: return wp >= 0 && wp < n ? bands[(size_t)wp].r.height() : 0;   /* RB_GETROWHEIGHT */
        case 0x410: for (int i = 0; i < n; i++) if (bands[(size_t)i].id == (vb_i32)wp) return i; return -1;   /* RB_IDTOINDEX */
        case 0x411: return tips;                                  /* RB_GETTOOLTIPS */
        case 0x412: tips = (vb_i32)wp; return 0;                  /* RB_SETTOOLTIPS */
        case 0x413: { vb_i32 o = bk; bk = (vb_i32)lp; update(); return o; }   /* RB_SETBKCOLOR */
        case 0x414: return bk;
        case 0x415: { vb_i32 o = tx; tx = (vb_i32)lp; update(); return o; }   /* RB_SETTEXTCOLOR */
        case 0x416: return tx;
        case 0x417: layout(); return 1;                           /* RB_SIZETORECT */
        case 0x418: case 0x419: case 0x41A: return 0;             /* RB_BEGINDRAG, RB_ENDDRAG, RB_DRAGMOVE */
        case 0x41B: return height_;                               /* RB_GETBARHEIGHT */
        case 0x41E: if (wp >= 0 && wp < n) { bands[(size_t)wp].cx = header_w(bands[(size_t)wp]) + bands[(size_t)wp].cxmin; layout(); } return 0;   /* RB_MINIMIZEBAND */
        case 0x41F: if (wp >= 0 && wp < n) { bands[(size_t)wp].cx = std::max(bands[(size_t)wp].cxideal, width()); layout(); } return 0;   /* RB_MAXIMIZEBAND */
        case 0x422: {                                             /* RB_GETBANDBORDERS */
            unsigned char *p = sys_lp(lpa, 16);
            if (p && wp >= 0 && wp < n) { cc_put32(p, header_w(bands[(size_t)wp])); cc_put32(p + 4, 2); cc_put32(p + 8, 4); cc_put32(p + 12, 2); }
            return 0;
        }
        case 0x423: if (wp < 0 || wp >= n) return 0; if (lp) bands[(size_t)wp].style &= ~8; else bands[(size_t)wp].style |= 8; layout(); return 1;   /* RB_SHOWBAND */
        case 0x425: case 0x426: return 0;                         /* RB_SETPALETTE, RB_GETPALETTE */
        case 0x427: {                                             /* RB_MOVEBAND */
            int a = (int)wp, b = (int)lp;
            if (a < 0 || a >= n || b < 0 || b >= n) return 0;
            Band t = bands[(size_t)a]; bands.erase(bands.begin() + a); bands.insert(bands.begin() + b, t);
            layout();
            return 1;
        }
        case 0x42B: return 0;                                     /* RB_PUSHCHEVRON */
        }
        return -2;
    }
protected:
    void resizeEvent(QResizeEvent *) override { layout(); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        if (bk != -1 && bk != (vb_i32)0xFFFFFFFF) p.fillRect(rect(), QColor(bk & 0xFF, (bk >> 8) & 0xFF, (bk >> 16) & 0xFF));
        else p.fillRect(rect(), palette().color(QPalette::Window));
        QSize is = cc_iml_size(iml);
        for (const auto &b : bands) {
            if (b.style & 8) continue;
            if (b.colors && b.back) p.fillRect(b.r, QColor(b.back & 0xFF, (b.back >> 8) & 0xFF, (b.back >> 16) & 0xFF));
            int x = b.r.left() + 2;
            if (!(b.style & 0x100) && (!(b.style & 2) || (b.style & 0x80))) {   /* the gripper: two grooves */
                for (int k = 0; k < 2; k++) {
                    p.setPen(palette().color(QPalette::Light)); p.drawLine(x + 3 * k, b.r.top() + 3, x + 3 * k, b.r.bottom() - 3);
                    p.setPen(palette().color(QPalette::Mid)); p.drawLine(x + 3 * k + 1, b.r.top() + 3, x + 3 * k + 1, b.r.bottom() - 3);
                }
                x += 10;
            }
            if (b.img >= 0 && iml) { p.drawPixmap(x, b.r.top() + (b.r.height() - is.height()) / 2, cc_image(iml, b.img)); x += is.width() + 3; }
            if (!b.text.isEmpty() && !(b.style & 0x400)) {
                p.setPen(tx != -1 && tx != (vb_i32)0xFFFFFFFF ? QColor(tx & 0xFF, (tx >> 8) & 0xFF, (tx >> 16) & 0xFF) : palette().color(QPalette::WindowText));
                style()->drawItemText(&p, QRect(x, b.r.top(), b.rc.left() - x, b.r.height()), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextShowMnemonic, palette(), true, b.text);
            }
            if (st() & 0x400) {                                   /* RBS_BANDBORDERS */
                p.setPen(palette().color(QPalette::Mid)); p.drawLine(b.r.right() + 1, b.r.top(), b.r.right() + 1, b.r.bottom());
                p.setPen(palette().color(QPalette::Light)); p.drawLine(b.r.right() + 2, b.r.top(), b.r.right() + 2, b.r.bottom());
                p.setPen(palette().color(QPalette::Mid)); p.drawLine(b.r.left(), b.r.bottom() + 1, b.r.right(), b.r.bottom() + 1);
                p.setPen(palette().color(QPalette::Light)); p.drawLine(b.r.left(), b.r.bottom() + 2, b.r.right(), b.r.bottom() + 2);
            }
        }
    }
};

/* ================================================================ msctls_hotkey32 */
class HotKeyCtl : public CcBase {
public:
    int vk = 0, mods = 0;                       /* HOTKEYF_SHIFT 1, CONTROL 2, ALT 4, EXT 8 */
    int invalid = 0, defmods = 0;
    explicit HotKeyCtl(SysWnd *sw) : CcBase(sw) { setFocusPolicy(Qt::StrongFocus); }
    static QString key_name(int v)
    {
        if (v >= 'A' && v <= 'Z') return QString(QChar(v));
        if (v >= '0' && v <= '9') return QString(QChar(v));
        if (v >= 0x70 && v <= 0x87) return QString("F%1").arg(v - 0x6F);
        if (v >= 0x60 && v <= 0x69) return QString("Num %1").arg(v - 0x60);
        static const struct { int v; const char *n; } t[] = { { 8, "Backspace" }, { 9, "Tab" }, { 13, "Enter" }, { 27, "Esc" },
            { 32, "Space" }, { 33, "Page Up" }, { 34, "Page Down" }, { 35, "End" }, { 36, "Home" }, { 37, "Left" }, { 38, "Up" },
            { 39, "Right" }, { 40, "Down" }, { 45, "Insert" }, { 46, "Delete" }, { 0x6A, "Num *" }, { 0x6B, "Num +" },
            { 0x6D, "Num -" }, { 0x6E, "Num Del" }, { 0x6F, "Num /" }, { 0xBA, ";" }, { 0xBB, "=" }, { 0xBC, "," }, { 0xBD, "-" },
            { 0xBE, "." }, { 0xBF, "/" }, { 0xC0, "`" }, { 0xDB, "[" }, { 0xDC, "\\" }, { 0xDD, "]" }, { 0xDE, "'" } };
        for (auto &e : t) if (e.v == v) return e.n;
        return QString();
    }
    QString text() const
    {
        if (!vk && !mods) return "None";
        QStringList l;
        if (mods & 2) l << "Ctrl";
        if (mods & 1) l << "Shift";
        if (mods & 4) l << "Alt";
        if (vk) l << key_name(vk);
        return l.join(" + ");
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override
    {
        switch (m) {
        case 0x401: vk = (int)(wp & 0xFF); mods = (int)((wp >> 8) & 0xFF); update(); return 0;   /* HKM_SETHOTKEY */
        case 0x402: return (vk & 0xFF) | ((mods & 0xFF) << 8);   /* HKM_GETHOTKEY */
        case 0x403: invalid = (int)wp; defmods = (int)(lpa ? A(lpa) : 0); return 0;   /* HKM_SETRULES */
        case 0x0D: {                                              /* WM_GETTEXT */
            QString t = text();
            return lpa ? put_astr(lpa, wp, t) : 0;
        }
        case 0x0E: return text().size();                         /* WM_GETTEXTLENGTH */
        }
        return -2;
    }
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        QStyleOptionFrame o;
        o.initFrom(this);
        o.lineWidth = 2; o.midLineWidth = 0; o.state |= QStyle::State_Sunken;
        p.fillRect(rect().adjusted(1, 1, -1, -1), palette().color(isEnabled() ? QPalette::Base : QPalette::Window));
        style()->drawPrimitive(QStyle::PE_PanelLineEdit, &o, &p, this);
        p.setPen(palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::Text));
        p.drawText(rect().adjusted(3, 0, -3, 0), Qt::AlignVCenter | Qt::AlignLeft, text());
    }
    void keyPressEvent(QKeyEvent *e) override
    {
        int k = e->key();
        Qt::KeyboardModifiers md = e->modifiers();
        int m2 = ((md & Qt::ShiftModifier) ? 1 : 0) | ((md & Qt::ControlModifier) ? 2 : 0) | ((md & Qt::AltModifier) ? 4 : 0);
        int v = 0;
        if (k >= Qt::Key_A && k <= Qt::Key_Z) v = 'A' + (k - Qt::Key_A);
        else if (k >= Qt::Key_0 && k <= Qt::Key_9) v = '0' + (k - Qt::Key_0);
        else if (k >= Qt::Key_F1 && k <= Qt::Key_F24) v = 0x70 + (k - Qt::Key_F1);
        else if (k == Qt::Key_Backspace && !m2) { vk = 0; mods = 0; update(); sys_command(s, 0x300); return; }
        else if (k == Qt::Key_Tab) { QWidget::keyPressEvent(e); return; }
        else {
            static const struct { int q, v; } t[] = { { Qt::Key_Space, 32 }, { Qt::Key_PageUp, 33 }, { Qt::Key_PageDown, 34 },
                { Qt::Key_End, 35 }, { Qt::Key_Home, 36 }, { Qt::Key_Left, 37 }, { Qt::Key_Up, 38 }, { Qt::Key_Right, 39 },
                { Qt::Key_Down, 40 }, { Qt::Key_Insert, 45 }, { Qt::Key_Delete, 46 }, { Qt::Key_Return, 13 }, { Qt::Key_Escape, 27 } };
            for (auto &x : t) if (x.q == k) v = x.v;
        }
        if (k == Qt::Key_Shift || k == Qt::Key_Control || k == Qt::Key_Alt) { vk = 0; mods = m2; update(); sys_command(s, 0x300); return; }
        if (!v) return;
        vk = v; mods = m2;
        update();
        sys_command(s, 0x300);                                    /* EN_CHANGE */
    }
    void focusInEvent(QFocusEvent *) override { update(); }
};

/* ================================================================ SysAnimate32: AVI clips of RLE8 / RGB frames */
class AnimateCtl : public CcBase {
public:
    std::vector<QImage> frames;
    int cur = 0, from = 0, to = -1, repeat = 0, usec = 100000;
    bool playing = false;
    QTimer timer;
    explicit AnimateCtl(SysWnd *sw) : CcBase(sw)
    {
        QObject::connect(&timer, &QTimer::timeout, this, [this]() { step(); });
    }
    int st() const { return s->style; }
    static bool load(const QByteArray &d, std::vector<QImage> &out, int *usec)
    {
        out.clear();
        if (d.size() < 12 || memcmp(d.constData(), "RIFF", 4) || memcmp(d.constData() + 8, "AVI ", 4)) return false;
        const unsigned char *b = (const unsigned char *)d.constData();
        int n = d.size();
        int bw = 0, bh = 0, bits = 0, comp = -1, pos;
        std::vector<QRgb> pal;
        if ((pos = d.indexOf("avih")) >= 0 && pos + 12 <= n) *usec = std::max(10000, cc_get32(b + pos + 8));
        if ((pos = d.indexOf("strf")) < 0 || pos + 48 > n) return false;
        int hs = cc_get32(b + pos + 8);
        bw = cc_get32(b + pos + 12); bh = cc_get32(b + pos + 16);
        bits = b[pos + 22] | (b[pos + 23] << 8); comp = cc_get32(b + pos + 24);
        int clr = cc_get32(b + pos + 40);
        if (bits <= 8) {
            int nc = clr ? clr : (1 << bits);
            for (int k = 0; k < nc && pos + 8 + hs + 4 * k + 4 <= n; k++) { const unsigned char *q = b + pos + 8 + hs + 4 * k; pal.push_back(qRgb(q[2], q[1], q[0])); }
        }
        bool up = bh > 0;
        bh = std::abs(bh);
        if (bw <= 0 || bh <= 0 || bw > 4096 || bh > 4096) return false;
        int movi = d.indexOf("movi");
        if (movi < 0) return false;
        QImage prev(bw, bh, QImage::Format_RGB32);
        prev.fill(pal.empty() ? qRgb(0, 0, 0) : pal[0]);
        for (int at = movi + 4; at + 8 <= n;) {
            const char *id = d.constData() + at;
            int sz = cc_get32(b + at + 4);
            if (sz < 0 || at + 8 + sz > n) break;
            if (!memcmp(id, "LIST", 4)) { at += 12; continue; }
            if ((id[2] == 'd' && (id[3] == 'b' || id[3] == 'c'))) {
                const unsigned char *f = b + at + 8;
                QImage img = prev.copy();
                auto put = [&](int x, int y, int c) {
                    if (x < 0 || x >= bw || y < 0 || y >= bh) return;
                    QRgb col = c < (int)pal.size() ? pal[(size_t)c] : qRgb(c, c, c);
                    img.setPixel(x, up ? bh - 1 - y : y, col);
                };
                if (comp == 1 && bits == 8) {                     /* BI_RLE8 */
                    int x = 0, y = 0, k = 0;
                    while (k + 1 < sz) {
                        int c = f[k], v = f[k + 1];
                        k += 2;
                        if (c) { for (int j = 0; j < c; j++) put(x++, y, v); continue; }
                        if (v == 0) { x = 0; y++; }
                        else if (v == 1) break;
                        else if (v == 2) { if (k + 1 < sz) { x += f[k]; y += f[k + 1]; } k += 2; }
                        else { for (int j = 0; j < v && k + j < sz; j++) put(x++, y, f[k + j]); k += v + (v & 1); }
                    }
                } else if (comp == 0 && bits == 8) {
                    int stride = (bw + 3) & ~3;
                    for (int y = 0; y < bh && (y + 1) * stride <= sz; y++) for (int x = 0; x < bw; x++) put(x, y, f[y * stride + x]);
                } else if (comp == 0 && (bits == 24 || bits == 32)) {
                    int bpp = bits / 8, stride = (bw * bpp + 3) & ~3;
                    for (int y = 0; y < bh && (y + 1) * stride <= sz; y++)
                        for (int x = 0; x < bw; x++) { const unsigned char *q = f + y * stride + x * bpp; img.setPixel(x, up ? bh - 1 - y : y, qRgb(q[2], q[1], q[0])); }
                } else return false;
                out.push_back(img);
                prev = img;
            }
            at += 8 + sz + (sz & 1);
        }
        return !out.empty();
    }
    void step()
    {
        if (frames.empty()) return;
        int last = to < 0 || to >= (int)frames.size() ? (int)frames.size() - 1 : to;
        if (cur < last) { cur++; update(); return; }
        if (repeat == -1 || --repeat > 0) { cur = from; update(); return; }
        stop();
    }
    void stop()
    {
        if (!playing) return;
        playing = false; timer.stop();
        sys_command(s, 2);                                        /* ACN_STOP */
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override
    {
        switch (m) {
        case 0x464: case 0x467: {                                 /* ACM_OPENA / W */
            stop();
            frames.clear(); cur = 0;
            vb_i64 lp = lpa ? A(lpa) : 0;
            if (!lp) { update(); return 1; }
            QByteArray d;
            if (lp > 0 && lp < 0x10000 && lpa->kind != VBD_STR) {   /* a resource of the program: type "AVI" */
                vb_i32 mk = vb_mark();
                vbvar r = vb_loadresdata(vb_v_l((vb_i32)lp), vstr("AVI"));
                if (vb_errpend) vb_err_clear_pending();
                else if ((r.vt & VT_ARRAY) && r.u.a && r.u.a->data) d = QByteArray(r.u.a->data, r.u.a->n);
                vb_release(mk);
            } else {
                QString f = m == 0x467 && lpa->kind != VBD_STR ? wstr_arg(lpa) : astr(lpa);
                QFile fl(native(f));
                if (fl.open(QIODevice::ReadOnly)) d = fl.readAll();
            }
            if (!load(d, frames, &usec)) { frames.clear(); update(); return 0; }
            if (st() & 1) {                                       /* ACS_CENTER: the window keeps its size */
            } else resize(frames[0].size());
            update();
            if (st() & 4) { repeat = -1; from = 0; to = -1; playing = true; timer.start(usec / 1000); sys_command(s, 1); }   /* ACS_AUTOPLAY */
            return 1;
        }
        case 0x465: {                                             /* ACM_PLAY (repeat, MAKELONG(from, to)) */
            if (frames.empty()) return 0;
            vb_i64 lp = lpa ? A(lpa) : 0;
            repeat = (int)wp; from = (int)(lp & 0xFFFF); to = (int)(short)((lp >> 16) & 0xFFFF);
            if (from >= (int)frames.size()) from = 0;
            cur = from; update();
            if (!playing) { playing = true; sys_command(s, 1); }  /* ACN_START */
            timer.start(usec / 1000);
            return 1;
        }
        case 0x466: stop(); return 1;                             /* ACM_STOP */
        case 0x468: return playing;                               /* ACM_ISPLAYING */
        }
        return -2;
    }
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        if (!(st() & 2)) p.fillRect(rect(), palette().color(QPalette::Window));   /* not ACS_TRANSPARENT */
        if (frames.empty()) return;
        const QImage &f = frames[(size_t)std::min(cur, (int)frames.size() - 1)];
        QPoint at = (st() & 1) ? QPoint((width() - f.width()) / 2, (height() - f.height()) / 2) : QPoint(0, 0);
        if (st() & 2) {                                           /* ACS_TRANSPARENT: the colour of the first pixel shows through */
            QImage t = f.convertToFormat(QImage::Format_ARGB32);
            QRgb key = f.pixel(0, 0);
            for (int y = 0; y < t.height(); y++) for (int x = 0; x < t.width(); x++) if ((t.pixel(x, y) & 0xFFFFFF) == (key & 0xFFFFFF)) t.setPixel(x, y, 0);
            p.drawImage(at, t);
        } else p.drawImage(at, f);
    }
};

/* ================================================================ SysPager */
class PagerCtl : public CcBase {
public:
    vb_i32 child = 0, bk = -1;
    int pos = 0, border = 0, bsize = 12, csize = 0;
    explicit PagerCtl(SysWnd *sw) : CcBase(sw) {}
    bool horz() const { return s->style & 1; }
    int extent() const { return horz() ? width() : height(); }
    void recalc()
    {
        static unsigned char b[24];
        memset(b, 0, sizeof b);
        cc_put32(b + 12, horz() ? 1 : 2);                         /* PGF_CALCWIDTH / PGF_CALCHEIGHT */
        QWidget *cw = child ? widget_of_hwnd(child) : nullptr;
        cc_put32(b + 16, cw ? cw->width() : 0); cc_put32(b + 20, cw ? cw->height() : 0);
        sys_notify(s, -902, b, sizeof b);                         /* PGN_CALCSIZE */
        csize = horz() ? cc_get32(b + 16) : cc_get32(b + 20);
        place();
    }
    /* comctl32: a button only where the child goes on (PGF_INVISIBLE at the start / the end): at the start the child
       from 0 with the end button; at the end the start button and the child up to the edge */
    int maxpos() const { return std::max(0, csize - extent() + bsize); }
    bool first_shown() const { return csize > extent() && pos > 0; }
    bool last_shown() const { return csize > extent() && pos < maxpos(); }
    bool placing = false, queued = false;
    int fixes = 0;
    QPointer<QWidget> watched;
    QToolButton *btn[2] = { nullptr, nullptr };   /* the start and end buttons, over the child */
    void arrows()
    {
        for (int i = 0; i < 2; i++) {
            if (!btn[i]) {
                btn[i] = new QToolButton(this);
                btn[i]->setAutoRaise(true);
                btn[i]->setAutoRepeat(true);
                btn[i]->setFocusPolicy(Qt::NoFocus);
                QObject::connect(btn[i], &QToolButton::clicked, this, [this, i]() { scroll_by((i ? 1 : -1) * std::max(10, extent() / 4)); });
            }
            btn[i]->setArrowType(horz() ? (i ? Qt::RightArrow : Qt::LeftArrow) : (i ? Qt::DownArrow : Qt::UpArrow));
            QRect r = i == 0 ? (horz() ? QRect(0, 0, bsize, height()) : QRect(0, 0, width(), bsize))
                             : (horz() ? QRect(width() - bsize, 0, bsize, height()) : QRect(0, height() - bsize, width(), bsize));
            btn[i]->setGeometry(r);
            btn[i]->setVisible(i ? last_shown() : first_shown());
            btn[i]->raise();
        }
    }
    void place()
    {
        QWidget *cw = child ? widget_of_hwnd(child) : nullptr;
        if (!cw) return;
        pos = std::max(0, std::min(pos, maxpos()));
        placing = true;
        if (cw->parentWidget() != this) cw->setParent(this);
        int off = first_shown() ? bsize : 0;
        if (horz()) cw->setGeometry(off - pos, 0, std::max(csize, 1), height());
        else cw->setGeometry(0, off - pos, width(), std::max(csize, 1));
        cw->show();
        placing = false;
        arrows();
        update();
        if (watched != cw) {                    /* the child is the pager's to place: when the program (its Extender:
                                                   Top, Height) moves it away, back into the pager */
            watched = cw;
            struct Keep : QObject {
                QPointer<PagerCtl> p; explicit Keep(PagerCtl *pg) : QObject(pg), p(pg) {}
                bool eventFilter(QObject *o, QEvent *e) override
                {
                    if (!p || o != p->watched || p->placing || (e->type() != QEvent::Move && e->type() != QEvent::Resize)) return false;
                    if (!p->queued && p->fixes < 64) {   /* (64 at most: no tug of war with a child that sizes itself) */
                        p->queued = true; p->fixes++;
                        QPointer<PagerCtl> pp(p);
                        QTimer::singleShot(0, p, [pp]() { if (pp) { pp->queued = false; pp->place(); } });
                    }
                    return false;
                }
            };
            cw->installEventFilter(new Keep(this));
        }
        if (getenv("VBRT_TRACE_SYSMSG")) {
            fprintf(stderr, "pager place child=%d csize=%d extent=%d pos=%d pager=%dx%d vis=%d\n", child, csize, extent(), pos,
                    width(), height(), isVisible());
            for (QWidget *q = cw; q; q = q->parentWidget())
                fprintf(stderr, "  %s %d,%d %dx%d vis=%d\n", q->metaObject()->className(), q->x(), q->y(), q->width(), q->height(), q->isVisible());
            std::function<void(QWidget *, int)> dump = [&](QWidget *w, int d) {   /* (children(): the stacking order) */
                for (QObject *o : w->children()) if (auto *q = qobject_cast<QWidget *>(o)) {
                    fprintf(stderr, "  %*schild %s %d,%d %dx%d vis=%d fill=%d\n", d * 2, "", q->metaObject()->className(), q->x(), q->y(),
                            q->width(), q->height(), q->isVisible(), q->autoFillBackground());
                    if (d < 3) dump(q, d + 1);
                }
            };
            dump(cw, 0);
        }
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override
    {
        vb_i64 lp = lpa ? A(lpa) : 0;
        switch (m) {
        case 0x1401:                                              /* PGM_SETCHILD */
            if (child != (vb_i32)lp) { child = (vb_i32)lp; fixes = 0; if (!child) watched = nullptr; }
            recalc();
            return 0;
        case 0x1402: recalc(); return 0;                          /* PGM_RECALCSIZE */
        case 0x1403: return 0;                                    /* PGM_FORWARDMOUSE */
        case 0x1404: { vb_i32 o = bk; bk = (vb_i32)lp; update(); return o; }   /* PGM_SETBKCOLOR */
        case 0x1405: return bk;
        case 0x1406: { int o = border; border = (int)lp; place(); return o; }   /* PGM_SETBORDER */
        case 0x1407: return border;
        case 0x1408: pos = (int)lp; place(); return 0;           /* PGM_SETPOS */
        case 0x1409: return pos;                                  /* PGM_GETPOS */
        case 0x140A: { int o = bsize; bsize = std::max(12, (int)lp); place(); return o; }   /* PGM_SETBUTTONSIZE */
        case 0x140B: return bsize;
        case 0x140C: {                                            /* PGM_GETBUTTONSTATE: PGF_INVISIBLE 0, NORMAL 1, GRAYED 2 */
            bool first = lp == 1;                                 /* PGB_TOPORLEFT */
            return first ? (first_shown() ? 1 : 0) : (last_shown() ? 1 : 0);
        }
        }
        return -2;
    }
    void scroll_by(int d)
    {
        int np = std::max(0, std::min(pos + d, maxpos()));
        if (np == pos) return;
        static unsigned char b[12 + 2 + 2 + 4 + 16 + 4 + 4 + 4];
        memset(b, 0, sizeof b);
        b[12] = 0; b[13] = 0;
        cc_put32(b + 16, d < 0 ? (horz() ? 4 : 1) : (horz() ? 8 : 2));   /* PGF_SCROLLLEFT 4 / RIGHT 8 / UP 1 / DOWN 2 */
        cc_put32(b + 36, pos); cc_put32(b + 40, pos);
        cc_put32(b + 44, std::abs(d));
        sys_notify(s, -901, b, sizeof b);                         /* PGN_SCROLL */
        int dd = cc_get32(b + 44);
        pos = std::max(0, std::min(pos + (d < 0 ? -dd : dd), maxpos()));
        place();
    }
protected:
    void resizeEvent(QResizeEvent *) override { recalc(); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), bk != -1 ? QColor(bk & 0xFF, (bk >> 8) & 0xFF, (bk >> 16) & 0xFF) : palette().color(QPalette::Window));
    }
    void wheelEvent(QWheelEvent *e) override { scroll_by(e->angleDelta().y() > 0 ? -20 : 20); }
};

/* ================================================================ msctls_updown32: two arrows (UDS_HORZ: side by side) */
class UpDownCtl : public CcBase {
public:
    int lo = 100, hi = 0, pos = 0, base = 10, pressed = 0, hot = 0;   /* (Windows: 100 to 0 until UDM_SETRANGE) */
    QTimer rep;
    explicit UpDownCtl(SysWnd *sw) : CcBase(sw)
    {
        setMouseTracking(true);
        QObject::connect(&rep, &QTimer::timeout, this, [this]() { rep.setInterval(50); if (pressed) step(pressed); });
    }
    bool horz() const { return s->style & 0x40; }
    int part(QPoint p) const { return horz() ? (p.x() < width() / 2 ? -1 : 1) : (p.y() < height() / 2 ? 1 : -1); }   /* 1: up / right */
    void set_buddy_text()
    {
        if (!(s->style & 2) || !s->buddy) return;                 /* UDS_SETBUDDYINT */
        QString t = base == 16 ? QString("0x%1").arg(pos, 4, 16, QChar('0')).toUpper().replace("0X", "0x") : QString::number(pos);
        if (base != 16 && !(s->style & 0x80) && std::abs(pos) >= 1000) t = QLocale().toString(pos);   /* (thousands, not UDS_NOTHOUSANDS) */
        if (SysWnd *b = syswnd(s->buddy)) sys_settext(b, t);
        else if (QWidget *w = widget_of_hwnd(s->buddy)) { if (auto *le = qobject_cast<QLineEdit *>(w)) le->setText(t); }
    }
    /* UDS_ALIGNRIGHT / UDS_ALIGNLEFT: the arrows next to the buddy, as wide as a scroll bar and as high as it, the buddy
       narrower by that (Krool's SpinBox: an Edit and the arrows, both of the UserControl's size first) */
    void align_buddy()
    {
        if (!(s->style & 0xC) || !s->buddy) return;
        QWidget *b = widget_of_hwnd(s->buddy);
        if (!b || b->parentWidget() != s->parentWidget()) return;
        int w = 17;
        QRect r = b->geometry();
        if (s->style & 4) { r.setWidth(std::max(0, r.width() - w + 2)); b->setGeometry(r); s->setGeometry(r.left() + r.width() - 2, r.top(), w, r.height()); }
        else { s->setGeometry(r.left(), r.top(), w, r.height()); r.setLeft(r.left() + w - 2); b->setGeometry(r); }
        s->raise();
    }
    void step(int dir)
    {
        if (!isEnabled()) return;
        static unsigned char b[20];
        memset(b, 0, sizeof b);
        cc_put32(b + 12, pos); cc_put32(b + 16, lo > hi ? -dir : dir);   /* (a reversed range: up makes the number smaller) */
        if (sys_notify(s, -722, b, sizeof b)) return;             /* UDN_DELTAPOS: nonzero stops it */
        int d = cc_get32(b + 16);
        int mn = std::min(lo, hi), mx = std::max(lo, hi), np = pos + d;
        if (np < mn) np = (s->style & 1) ? mx : mn;               /* UDS_WRAP */
        if (np > mx) np = (s->style & 1) ? mn : mx;
        if (np == pos && !(s->style & 1)) return;
        pos = np;
        set_buddy_text();
        sys_to_parent(s, horz() ? 0x114 : 0x115, (vb_i64)(vb_u32)(4 | ((vb_u32)(pos & 0xFFFF) << 16)), s->h);   /* WM_H/VSCROLL, SB_THUMBPOSITION */
        sys_to_parent(s, horz() ? 0x114 : 0x115, 8, s->h);       /* SB_ENDSCROLL */
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override
    {
        vb_i64 lp = lpa ? A(lpa) : 0;
        switch (m) {
        case 0x465: hi = (int)(short)(lp & 0xFFFF); lo = (int)(short)((lp >> 16) & 0xFFFF); pos = std::max(std::min(lo, hi), std::min(pos, std::max(lo, hi))); update(); return 0;   /* UDM_SETRANGE (upper, lower) */
        case 0x466: return (vb_i64)(vb_u32)(((vb_u32)(lo & 0xFFFF) << 16) | (vb_u32)(hi & 0xFFFF));   /* UDM_GETRANGE */
        case 0x467: { int o = pos; pos = (int)(short)(lp & 0xFFFF); set_buddy_text(); update(); return o; }   /* UDM_SETPOS */
        case 0x468: return pos & 0xFFFF;                          /* UDM_GETPOS */
        case 0x469: { vb_i32 o = s->buddy; s->buddy = (vb_i32)wp; align_buddy(); set_buddy_text(); return o; }   /* UDM_SETBUDDY */
        case 0x46A: return s->buddy;
        case 0x46B: return 1;                                     /* UDM_SETACCEL */
        case 0x46C: return 0;                                     /* UDM_GETACCEL */
        case 0x46D: { int o = base; base = wp == 16 ? 16 : 10; set_buddy_text(); return o; }   /* UDM_SETBASE */
        case 0x46E: return base;
        case 0x46F: lo = (int)wp; hi = (int)lp; return 0;         /* UDM_SETRANGE32 (lower, upper) */
        case 0x470: {                                             /* UDM_GETRANGE32 (&lower, &upper) */
            if (wp) if (vb_i32 *p = (vb_i32 *)vb_ptr_try(wp, 4)) *p = lo;
            if (unsigned char *p = sys_lp(lpa, 4)) cc_put32(p, hi);
            return 0;
        }
        case 0x471: { int o = pos; pos = (int)lp; set_buddy_text(); update(); return o; }   /* UDM_SETPOS32 */
        case 0x472: { if (unsigned char *p = sys_lp(lpa, 4)) cc_put32(p, 0); return pos; }   /* UDM_GETPOS32 */
        }
        return -2;
    }
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        QRect a = horz() ? QRect(0, 0, width() / 2, height()) : QRect(0, 0, width(), height() / 2);
        QRect z = horz() ? QRect(width() / 2, 0, width() - width() / 2, height()) : QRect(0, height() / 2, width(), height() - height() / 2);
        for (int k = 0; k < 2; k++) {
            QStyleOptionButton o;
            o.initFrom(this);
            o.rect = k == 0 ? a : z;
            int dir = k == 0 ? (horz() ? -1 : 1) : (horz() ? 1 : -1);
            o.state &= ~(QStyle::State_Sunken | QStyle::State_MouseOver);
            o.state |= pressed == dir ? QStyle::State_Sunken : QStyle::State_Raised;
            if (hot == dir) o.state |= QStyle::State_MouseOver;
            style()->drawPrimitive(QStyle::PE_PanelButtonBevel, &o, &p, this);
            QStyleOption ar;
            ar.initFrom(this);
            ar.rect = o.rect.adjusted(2, 2, -2, -2);
            if (pressed == dir) ar.rect.translate(1, 1);
            QStyle::PrimitiveElement pe = horz() ? (dir < 0 ? QStyle::PE_IndicatorArrowLeft : QStyle::PE_IndicatorArrowRight)
                                                 : (dir > 0 ? QStyle::PE_IndicatorArrowUp : QStyle::PE_IndicatorArrowDown);
            style()->drawPrimitive(pe, &ar, &p, this);
        }
    }
    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() != Qt::LeftButton) return;
        pressed = part(ev_pos(e).toPoint());
        update();
        step(pressed);
        rep.start(400);
    }
    void mouseReleaseEvent(QMouseEvent *) override { pressed = 0; rep.stop(); update(); }
    void mouseMoveEvent(QMouseEvent *e) override { int h = part(ev_pos(e).toPoint()); if (h != hot) { hot = h; update(); } }
    void leaveEvent(QEvent *) override { hot = 0; update(); }
};

/* the widget of a window of these classes (sys_create), 0 for another class */
static QWidget *cc_make(const QString &c, SysWnd *s)
{
    if (c == "systabcontrol32") return new TabCtl(s);
    if (c == "toolbarwindow32") return new ToolBarCtl(s);
    if (c == "rebarwindow32") return new ReBarCtl(s);
    if (c == "msctls_hotkey32") return new HotKeyCtl(s);
    if (c == "sysanimate32") return new AnimateCtl(s);
    if (c == "syspager") return new PagerCtl(s);
    if (c == "msctls_updown32") return new UpDownCtl(s);
    if (c == "richedit50w" || c == "richedit20w" || c == "richedit20a" || c == "richedit") return new RichEditCtl(s);
    return nullptr;
}
