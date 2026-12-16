/* ocx_sbplus.inc - Innovasys ScrollbarPlus 2.1 (ScBrPls1.ocx, library ScrollbarPlusCtl; Innovasys Freeware Component
 * Suite, MR on Discord 16/12/2026) written again on Qt: the control of Linux and of 64-bit Windows, where the 32-bit
 * .ocx cannot be loaded. A 32-bit program of Windows has the .ocx itself, as VB6 (cgen WIN32_REAL_OCX;
 * LBVC_NATIVE_OCX=1 takes this one there too). Included by ocx.inc.
 *
 * The members of its type library (_ScrollbarPlus, the events of __ScrollbarPlus):
 *   Orientation (0 horizontal, 1 vertical), Min, Max, Value, SmallChange, LargeChange, Appearance (0 traditional,
 *   1 flat, 2 3D track), UseVisualStyles, AutoSize, Redraw, SilentErrors (a bad Value is clipped instead of error
 *   380), Enabled, MousePointer, MouseIcon; Increment(Increment, Custom) (0 SmallChange, 1 LargeChange, 2 / 3 the
 *   same backwards, 4 Custom), SetValue(Value), HitTest(X, Y) and GetMouseHitTest (0 none, 1 the arrow up / left,
 *   2 down / right, 3 the thumb, 4 the track), Refresh, About, hWnd, hDC.
 *   Events: Change(Value), Scroll(Value) while the thumb is dragged, MouseDown/Move/Up (the forms runtime), Resize,
 *   MouseEnter, MouseExit.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#include <qdrawutil.h>
struct OcxScrollbarPlus;
class SbPlusW : public QScrollBar {
public:
    OcxScrollbarPlus *o = nullptr;
    explicit SbPlusW(QWidget *parent) : QScrollBar(parent) { setMouseTracking(true); }
protected:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent *e) override;
#else
    void enterEvent(QEvent *e) override;
#endif
    void leaveEvent(QEvent *e) override;
    void paintEvent(QPaintEvent *e) override;
};

struct OcxScrollbarPlus : Ocx {
    QPointer<SbPlusW> w;
    int orientation = 0, appearance = 0, vmin = 0, vmax = 100, value = 0, small = 1, large = 1;   /* (DEV-INNOVA/probe) */
    bool visual = true, autosize = true, redraw = true, silent = false, quiet = false, dragging = false;
    ~OcxScrollbarPlus() override { if (w) w->o = nullptr; }
    bool focusable() override { return true; }
    QWidget *make(QWidget *parent) override
    {
        w = new SbPlusW(parent);
        w->o = this;
        w->setFocusPolicy(Qt::StrongFocus);
        QPointer<SbPlusW> pw(w);
        QObject::connect(w, &QScrollBar::valueChanged, w, [pw](int v) {
            if (!pw || !pw->o || pw->o->quiet) return;
            OcxScrollbarPlus *s = pw->o;
            s->value = v;
            if (s->dragging) s->fire("scroll"); else s->fire("change");
        });
        QObject::connect(w, &QScrollBar::sliderPressed, w, [pw]() { if (pw && pw->o) pw->o->dragging = true; });
        QObject::connect(w, &QScrollBar::sliderReleased, w, [pw]() {
            if (!pw || !pw->o) return;
            pw->o->dragging = false;
            pw->o->fire("change");
        });
        apply();
        return w;
    }
    void load(const char *const *p) override
    {
        orientation = (int)propn(p, "Orientation", 0);
        appearance = (int)propn(p, "Appearance", 0);
        vmin = (int)propn(p, "Min", 0);
        vmax = (int)propn(p, "Max", 100);
        value = (int)propn(p, "Value", vmin);
        small = (int)propn(p, "SmallChange", 1);
        large = (int)propn(p, "LargeChange", 1);
        visual = propn(p, "UseVisualStyles", -1) != 0;
        autosize = propn(p, "AutoSize", -1) != 0;
        silent = propn(p, "SilentErrors", 0) != 0;
        apply();
    }
    bool ready = false;
    void loaded() override { ready = true; }
    void resized() override { if (c && ready) fire_ctl(c, "resize"); }
    void fire(const char *ev) { if (!c) return; vbvar a = vb_v_l(value); fire_ctl(c, ev, 1, &a); }
    void apply()
    {
        if (!w) return;
        quiet = true;
        w->setOrientation(orientation == 1 ? Qt::Vertical : Qt::Horizontal);
        w->setInvertedAppearance(vmin > vmax);
        w->setRange(std::min(vmin, vmax), std::max(vmin, vmax));
        w->setSingleStep(small); w->setPageStep(large);
        w->setValue(value);                     /* (the bar shows it clipped; Value stays: DEV-INNOVA) */
        quiet = false;
        if (autosize) {                         /* the thickness of a scroll bar of the system */
            int t = w->style()->pixelMetric(QStyle::PM_ScrollBarExtent);
            if (orientation == 1) w->resize(t, w->height()); else w->resize(w->width(), t);
        }
        w->update();
    }
    bool set_value(long v, bool event = true)   /* out of the range: 380, or clipped with SilentErrors (DEV-INNOVA) */
    {
        long lo = std::min(vmin, vmax), hi = std::max(vmin, vmax);
        if (v < lo || v > hi) {
            if (!silent) { vb_raise(380); return false; }
            v = v < lo ? lo : hi;
        }
        if (v == value) return true;
        value = (int)v;
        if (w) { quiet = true; w->setValue(value); quiet = false; }
        if (event) fire("change");
        return true;
    }
    int hittest(QPoint pt) const
    {
        if (!w || !w->rect().contains(pt)) return 0;
        QStyleOptionSlider op;
        op.initFrom(w);
        op.orientation = w->orientation(); op.minimum = w->minimum(); op.maximum = w->maximum();
        op.sliderPosition = w->sliderPosition(); op.sliderValue = w->value();
        op.singleStep = w->singleStep(); op.pageStep = w->pageStep(); op.upsideDown = w->invertedAppearance();
        QStyle::SubControl sc = w->style()->hitTestComplexControl(QStyle::CC_ScrollBar, &op, pt, w);
        switch (sc) {
        case QStyle::SC_ScrollBarSubLine: return 1;
        case QStyle::SC_ScrollBarAddLine: return 2;
        case QStyle::SC_ScrollBarSlider: return 3;
        case QStyle::SC_ScrollBarSubPage: case QStyle::SC_ScrollBarAddPage: case QStyle::SC_ScrollBarGroove: return 4;
        default: return 0;
        }
    }

    vbvar member(const std::string &n, vb_i32 kind_, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind_;
        auto num = [&](int *p, long lo, long hi) -> vbvar {
            if (!set) return vb_v_l(*p);
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (v < lo || v > hi) { vb_raise(380); return vb_v_empty(); }
            *p = (int)v;
            if (p == &vmin && vmin > vmax) vmin = vmax;   /* Min above Max: Min = Max; Value stays (DEV-INNOVA) */
            if (p == &vmax && vmax < vmin) vmax = vmin;
            apply();
            return vb_v_empty();
        };
        auto flag = [&](bool *p) -> vbvar {
            if (!set) return vbool(*p);
            bool v = vb_v2bool(val) != 0;
            if (vb_errpend) return vb_v_empty();
            *p = v;
            apply();
            return vb_v_empty();
        };
        if (n == "value") {
            if (!set) return vb_v_l(value);
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            set_value(v);
            return vb_v_empty();
        }
        if (n == "setvalue") {
            long v = argc > 0 ? vb_v2l(argv[0]) : 0;
            if (vb_errpend) return vb_v_empty();
            set_value(v, false);                /* (no Change: DEV-INNOVA) */
            return vb_v_empty();
        }
        if (n == "increment") {
            long k = argc > 0 ? vb_v2l(argv[0]) : 0, cu = argc > 1 ? vb_v2l(argv[1]) : 0;
            if (vb_errpend) return vb_v_empty();
            long d = k == 0 ? small : k == 1 ? large : k == 2 ? -small : k == 3 ? -large : cu;
            if (vmin > vmax) d = -d;
            set_value(value + d);
            return vb_v_empty();
        }
        if (n == "min") return num(&vmin, -2147483647L, 2147483647L);
        if (n == "max") return num(&vmax, -2147483647L, 2147483647L);
        if (n == "smallchange") return num(&small, 0, 2147483647L);
        if (n == "largechange") return num(&large, 0, 2147483647L);
        if (n == "orientation") return num(&orientation, 0, 1);
        if (n == "appearance") return num(&appearance, 0, 2);
        if (n == "usevisualstyles") return flag(&visual);
        if (n == "autosize") return flag(&autosize);
        if (n == "silenterrors") return flag(&silent);
        if (n == "redraw") { if (!set) return vbool(redraw); redraw = vb_v2bool(val) != 0; if (w) w->setUpdatesEnabled(redraw); return vb_v_empty(); }
        if (n == "hittest") {
            if (argc < 2) { vb_raise(450); return vb_v_empty(); }
            double xx = vb_v2d(argv[0]), yy = vb_v2d(argv[1]);
            if (vb_errpend) return vb_v_empty();
            return vb_v_l(hittest(QPoint((int)std::floor(xx / 15), (int)std::floor(yy / 15))));
        }
        if (n == "getmousehittest") return vb_v_l(w ? hittest(w->mapFromGlobal(QCursor::pos())) : 0);
        if (n == "refresh") { if (w) w->update(); return vb_v_empty(); }
        if (n == "about") return vb_v_empty();
        if (n == "hdc") return vb_v_l(0);
        *found = 0;
        return vb_v_empty();
    }
};

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void SbPlusW::enterEvent(QEnterEvent *e)
#else
void SbPlusW::enterEvent(QEvent *e)
#endif
{
    if (o && o->c) fire_ctl(o->c, "mouseenter");
    QScrollBar::enterEvent(e);
}
void SbPlusW::leaveEvent(QEvent *e)
{
    if (o && o->c) fire_ctl(o->c, "mouseexit");
    QScrollBar::leaveEvent(e);
}
void SbPlusW::paintEvent(QPaintEvent *e)
{
    if (!o || o->appearance == 0) { QScrollBar::paintEvent(e); return; }
    /* flat (1) and the 3D track (2): the track and the thumb drawn by hand */
    QPainter p(this);
    QStyleOptionSlider op;
    initStyleOption(&op);
    op.subControls = QStyle::SC_All;
    QRect sub = style()->subControlRect(QStyle::CC_ScrollBar, &op, QStyle::SC_ScrollBarSubLine, this);
    QRect add = style()->subControlRect(QStyle::CC_ScrollBar, &op, QStyle::SC_ScrollBarAddLine, this);
    QRect sl = style()->subControlRect(QStyle::CC_ScrollBar, &op, QStyle::SC_ScrollBarSlider, this);
    QColor face = qcolor(0x8000000FL), sh = qcolor(0x80000010L), hi = qcolor(0x80000014L), dk = qcolor(0x80000015L),
           tx = isEnabled() ? qcolor(0x80000012L) : sh;
    /* the track: the dither of the face and the highlight, as the .ocx draws it (DEV-INNOVA/look) */
    p.fillRect(rect(), face);
    p.fillRect(rect(), QBrush(hi, Qt::Dense4Pattern));
    auto arrow = [&](const QRect &r, bool first) {
        p.fillRect(r, face);
        if (o->appearance == 2) { qDrawShadePanel(&p, r, palette(), false, 1, nullptr); p.setPen(hi); p.drawLine(r.topLeft(), r.topRight()); p.drawLine(r.topLeft(), r.bottomLeft()); p.setPen(sh); p.drawLine(r.bottomLeft(), r.bottomRight()); p.drawLine(r.topRight(), r.bottomRight()); }
        else { p.setBrush(Qt::NoBrush); p.setPen(sh); p.drawRect(r.adjusted(0, 0, -1, -1)); }
        QPolygon t;
        QPoint m = r.center();
        int s = std::max(2, std::min(r.width(), r.height()) / 4);
        if (orientation() == Qt::Horizontal) {
            if (first) t << QPoint(m.x() - s / 2, m.y()) << QPoint(m.x() + s / 2, m.y() - s) << QPoint(m.x() + s / 2, m.y() + s);
            else t << QPoint(m.x() + s / 2, m.y()) << QPoint(m.x() - s / 2, m.y() - s) << QPoint(m.x() - s / 2, m.y() + s);
        } else {
            if (first) t << QPoint(m.x(), m.y() - s / 2) << QPoint(m.x() - s, m.y() + s / 2) << QPoint(m.x() + s, m.y() + s / 2);
            else t << QPoint(m.x(), m.y() + s / 2) << QPoint(m.x() - s, m.y() - s / 2) << QPoint(m.x() + s, m.y() - s / 2);
        }
        p.setPen(Qt::NoPen); p.setBrush(tx); p.drawPolygon(t);
    };
    arrow(sub, true); arrow(add, false);
    if (isEnabled() && maximum() > minimum()) {
        p.fillRect(sl, face);
        if (o->appearance == 2) {
            p.setPen(hi); p.drawLine(sl.topLeft(), sl.topRight()); p.drawLine(sl.topLeft(), sl.bottomLeft());
            p.setPen(dk); p.drawLine(sl.bottomLeft(), sl.bottomRight()); p.drawLine(sl.topRight(), sl.bottomRight());
            p.setPen(sh); p.drawLine(sl.left() + 1, sl.bottom() - 1, sl.right() - 1, sl.bottom() - 1); p.drawLine(sl.right() - 1, sl.top() + 1, sl.right() - 1, sl.bottom() - 1);
        } else { p.setBrush(Qt::NoBrush); p.setPen(sh); p.drawRect(sl.adjusted(0, 0, -1, -1)); }
    }
}

static Ocx *new_scrollbarplus() { return new OcxScrollbarPlus; }
