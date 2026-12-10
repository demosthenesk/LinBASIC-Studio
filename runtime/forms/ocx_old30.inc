/* ocx_old30.inc - more old controls of the VB6 CD (phase 30c): the Gauge (GAUGE32.OCX), the SpinButton (SPIN32.OCX),
 * the key state MhState (KEYSTA32.OCX) and the animated button AniPushButton (ANIBTN32.OCX). QWidgets that draw
 * themselves. Included by ocx.inc.
 *
 * As the .ocx (VB6 oracles DEV-30 r2: the ranges and errors; f_gauge30: the events, the keyboard):
 *   Gauge     Min < Max (380 "Invalid Property Value"); Value out of Min..Max is put at the end AND raises 380; a Max
 *             under Value moves Value; Change when Value changes. It takes the focus; the arrows move the focus.
 *   SpinButton no focus; SpinUp / SpinDown while a button is held (every Delay ms); Delay and the thicknesses >= 0
 *             (30000 "Negative value invalid for this property").
 *   MhState   shows a lock key (Caps, Num, Insert, Scroll); Value = True / False is kept (here the keyboard of the
 *             system is not changed) and fires Change; it takes the focus.
 *   AniPushButton Value / Frame 1..the frames (380); SpecialOp = 1 clicks it (later, and it takes the focus); Space:
 *             Click at the key up. The frames of its Picture (its own stream) are not drawn yet: the caption is.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

struct OcxOld;
class OldW : public QWidget {
public:
    OcxOld *o = nullptr;
    QTimer repeat;
    explicit OldW(QWidget *parent) : QWidget(parent) {}
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    void focusInEvent(QFocusEvent *e) override { QWidget::focusInEvent(e); update(); }
    void focusOutEvent(QFocusEvent *e) override { QWidget::focusOutEvent(e); update(); }
};

struct OcxOld : Ocx {
    enum Kind { GAUGE, SPIN, KEYSTATE, ANIBUTTON } kind;
    QPointer<OldW> w;
    /* Gauge */
    int innertop = 5, innerleft = 5, innerright = 5, innerbottom = 5, gmin = 0, gmax = 100, gvalue = 0, style = 0, needle = 1;
    bool autosize = false;
    QImage pic;
    /* SpinButton */
    int td = 0, border = 1, shadow = 0, orient = 0, delay = 250, held = 0;   /* held: 1 up, -1 down */
    long light = 0x80000014L, shade = 0x80000010L, bordercolor = 0x80000006L, shadowback = 0x80000005L, shadowfore = 0x80000012L;
    /* MhState */
    long interval = 1000;
    bool kvalue = false;
    /* AniPushButton */
    int avalue = 1, frames = 1, cycle = 0, textx = 50, texty = 50, textpos = 0, picx = 50, picy = 50, drawmode = 0, speed = 0;
    int clickfilter = 0, aborder = 0;
    bool clearfirst = false, hidefocus = false, down = false, keydown = false;

    explicit OcxOld(Kind k) : kind(k) {}
    ~OcxOld() override { if (w) w->o = nullptr; }
    bool focusable() override { return kind != SPIN; }
    bool own_key(int code) override { return kind == GAUGE && code >= 37 && code <= 40; }   /* (f_gauge30) */
    QWidget *make(QWidget *parent) override
    {
        w = new OldW(parent);
        w->o = this;
        w->setFocusPolicy(focusable() ? Qt::StrongFocus : Qt::NoFocus);
        w->repeat.setSingleShot(false);
        QPointer<OldW> ww = w;
        QObject::connect(&w->repeat, &QTimer::timeout, [ww]() { if (ww && ww->o) ww->o->spin_fire(); });
        return w;
    }
    void load(const char *const *p) override
    {
        if (kind == GAUGE) {
            innertop = (int)propn(p, "InnerTop", 5); innerleft = (int)propn(p, "InnerLeft", 5);
            innerright = (int)propn(p, "InnerRight", 5); innerbottom = (int)propn(p, "InnerBottom", 5);
            gmin = (int)propn(p, "Min", 0); gmax = (int)propn(p, "Max", 100); gvalue = (int)propn(p, "Value", 0);
            style = (int)propn(p, "Style", 0); needle = (int)propn(p, "NeedleWidth", 1);
            autosize = propn(p, "Autosize", 0) != 0;
            pic = frx_image(p, "Picture");
        } else if (kind == SPIN) {
            td = (int)propn(p, "TdThickness", 0); border = (int)propn(p, "BorderThickness", 1);
            shadow = (int)propn(p, "ShadowThickness", 0); orient = (int)propn(p, "SpinOrientation", 0);
            delay = (int)propn(p, "Delay", 250);
            light = propc(p, "LightColor", 0x80000014L); shade = propc(p, "ShadeColor", 0x80000010L);
            bordercolor = propc(p, "BorderColor", 0x80000006L);
            shadowback = propc(p, "ShadowBackColor", 0x80000005L); shadowfore = propc(p, "ShadowForeColor", 0x80000012L);
        } else if (kind == KEYSTATE) {
            style = (int)propn(p, "Style", 0); interval = (long)propn(p, "TimerInterval", 1000);
            autosize = propn(p, "Autosize", 0) != 0;
            kvalue = propn(p, "Value", 0) != 0;
        } else {
            cycle = (int)propn(p, "Cycle", 0); avalue = std::max(1, (int)propn(p, "Value", 1));
            textx = (int)propn(p, "TextXpos", 50); texty = (int)propn(p, "TextYpos", 50); textpos = (int)propn(p, "TextPosition", 0);
            picx = (int)propn(p, "PictureXpos", 50); picy = (int)propn(p, "PictureYpos", 50);
            drawmode = (int)propn(p, "PictDrawMode", 0); speed = (int)propn(p, "Speed", 0);
            clickfilter = (int)propn(p, "ClickFilter", 0); aborder = (int)propn(p, "BorderStyle", 0);
            clearfirst = propn(p, "ClearFirst", 0) != 0; hidefocus = propn(p, "HideFocusBox", 0) != 0;
            frames = 1;
            if (avalue > frames) avalue = 1;
        }
        if (w) w->update();
    }

    /* ------------------------------------------------------------ actions */
    void gauge_set(int v)
    {
        if (v == gvalue) return;
        gvalue = v;
        if (w) w->update();
        fire_ctl(c, "change");
    }
    void spin_fire()
    {
        if (!held || !c || !c->enabled) return;
        fire_ctl(c, held > 0 ? "spinup" : "spindown");
        if (w) w->repeat.setInterval(std::max(1, delay));
    }
    void ani_click()
    {
        if (!c || !c->enabled) return;
        if (frames > 1) avalue = avalue % frames + 1;
        if (w) w->update();
        fire_ctl(c, "click");
    }

    /* ------------------------------------------------------------ drawing */
    static void bevel(QPainter &p, QRect r, int width, bool raised, const QColor &l, const QColor &d)
    {
        for (int i = 0; i < width && r.width() > 1 && r.height() > 1; i++) {
            p.setPen(raised ? l : d); p.drawLine(r.topLeft(), r.topRight()); p.drawLine(r.topLeft(), r.bottomLeft());
            p.setPen(raised ? d : l); p.drawLine(r.bottomLeft(), r.bottomRight()); p.drawLine(r.topRight(), r.bottomRight());
            r.adjust(1, 1, -1, -1);
        }
    }
    void paint(QPainter &p)
    {
        QRect r = w->rect();
        bool en = w->isEnabled();
        QColor face = qcolor(c->back), fore = qcolor(c->fore), l = qcolor(0x80000014L), d = qcolor(0x80000010L);
        switch (kind) {
        case GAUGE: {
            p.fillRect(r, face);
            if (!pic.isNull()) p.drawImage(0, 0, pic);
            QRect in = r.adjusted(innerleft, innertop, -innerright, -innerbottom);
            double f = gmax > gmin ? double(gvalue - gmin) / double(gmax - gmin) : 0.0;
            if (style == 0) p.fillRect(QRect(in.left(), in.top(), (int)std::lround(in.width() * f), in.height()), fore);
            else if (style == 1) { int h = (int)std::lround(in.height() * f); p.fillRect(QRect(in.left(), in.bottom() + 1 - h, in.width(), h), fore); }
            else {
                QPointF o(in.center().x() + 0.5, style == 2 ? in.bottom() : in.center().y() + 0.5);
                double rad = style == 2 ? std::min(in.width() / 2.0, (double)in.height()) : std::min(in.width(), in.height()) / 2.0;
                double a = style == 2 ? M_PI * (1.0 - f) : M_PI * 1.5 - 2.0 * M_PI * f;
                p.setRenderHint(QPainter::Antialiasing, true);
                p.setPen(QPen(fore, std::max(1, needle)));
                p.drawLine(o, QPointF(o.x() + rad * std::cos(a), o.y() - rad * std::sin(a)));
            }
            break;
        }
        case SPIN: {
            p.fillRect(r, face);
            p.setPen(qcolor(bordercolor));
            for (int i = 0; i < border; i++) p.drawRect(r.adjusted(i, i, -1 - i, -1 - i));
            QRect in = r.adjusted(border, border, -border, -border);
            QRect a = orient ? QRect(in.left(), in.top(), in.width() / 2, in.height()) : QRect(in.left(), in.top(), in.width(), in.height() / 2);
            QRect b = orient ? QRect(a.right() + 1, in.top(), in.right() - a.right(), in.height()) : QRect(in.left(), a.bottom() + 1, in.width(), in.bottom() - a.bottom());
            /* vertical: up on top, down below; horizontal: down (left), up (right) */
            QRect up = orient ? b : a, dn = orient ? a : b;
            for (int k = 0; k < 2; k++) {
                QRect q = k ? dn : up;
                bool pressed = held == (k ? -1 : 1);
                bevel(p, q, std::max(1, td), !pressed, qcolor(light), qcolor(shade));
                QPolygonF tri;
                QPointF cc = QRectF(q).center();
                double s = std::max(2.0, std::min(q.width(), q.height()) / 4.0);
                if (!orient) tri << QPointF(cc.x() - s, cc.y() + (k ? -s / 2 : s / 2)) << QPointF(cc.x() + s, cc.y() + (k ? -s / 2 : s / 2)) << QPointF(cc.x(), cc.y() + (k ? s / 2 : -s / 2));
                else tri << QPointF(cc.x() + (k ? s / 2 : -s / 2), cc.y() - s) << QPointF(cc.x() + (k ? s / 2 : -s / 2), cc.y() + s) << QPointF(cc.x() + (k ? -s / 2 : s / 2), cc.y());
                p.setPen(Qt::NoPen); p.setBrush(en ? fore : d); p.drawPolygon(tri.translated(pressed ? 1 : 0, pressed ? 1 : 0)); p.setBrush(Qt::NoBrush);
            }
            break;
        }
        case KEYSTATE: {
            static const char *const names[4] = { "Caps", "Num", "Ins", "Scrl" };
            p.fillRect(r, face);
            bevel(p, r, 1, !kvalue, l, d);
            p.setFont(qfont(c->font));
            p.setPen(en ? (kvalue ? fore : d) : d);
            p.drawText(r, Qt::AlignCenter, names[std::max(0, std::min(3, style))]);
            if (w->hasFocus()) { p.setPen(QPen(fore, 1, Qt::DotLine)); p.drawRect(r.adjusted(3, 3, -4, -4)); }
            break;
        }
        case ANIBUTTON: {
            p.fillRect(r, face);
            if (aborder) { p.setPen(qcolor(0x80000006L)); p.drawRect(r.adjusted(0, 0, -1, -1)); }
            p.setFont(qfont(c->font));
            p.setPen(en ? fore : d);
            QRect t = r.translated(down ? 1 : 0, down ? 1 : 0);
            p.drawText(t, Qt::AlignCenter | Qt::TextShowMnemonic, c->caption);
            if (w->hasFocus() && !hidefocus) {
                QRect fr = p.fontMetrics().boundingRect(t, Qt::AlignCenter | Qt::TextShowMnemonic, c->caption).adjusted(-2, -1, 2, 1);
                p.setPen(QPen(fore, 1, Qt::DotLine)); p.drawRect(fr);
            }
            break;
        }
        }
    }

    /* ------------------------------------------------------------ members */
    vbvar member(const std::string &n, vb_i32 kind_, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind_; (void)argc; (void)argv;
        Ctl *x = c;
        long v = 0;
        if (set && n != "caption" && n != "picture" && n != "mouseicon" && n != "font" && n.compare(0, 4, "font") != 0 &&
            n != "ccbfilesave" && n != "ccbfileload") {
            v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
        }
        auto ok16 = [&]() { if (v < -32768 || v > 32767) { vb_raise(6); return false; } return true; };
        auto upd = [&]() { if (w) w->update(); return vb_v_empty(); };
        if (n == "refresh") return upd();
        if (n == "aboutbox") return vb_v_empty();
        if (kind == GAUGE) {
            auto gerr = []() { vb_raise_full(380, vs(QString("Gauge")), vs(QString("Invalid Property Value"))); };
            struct { const char *name; int *p; int lo; } inner[] = { { "innertop", &innertop, 0 }, { "innerleft", &innerleft, 0 },
                { "innerright", &innerright, 0 }, { "innerbottom", &innerbottom, 0 }, { "needlewidth", &needle, 1 } };
            for (auto &e : inner) if (n == e.name) {
                if (!set) return vb_v_i((vb_i16)*e.p);
                if (!ok16()) return vb_v_empty();
                if (v < e.lo) { gerr(); return vb_v_empty(); }
                *e.p = (int)v;
                return upd();
            }
            if (n == "min" || n == "max") {
                int *p = n == "min" ? &gmin : &gmax;
                if (!set) return vb_v_i((vb_i16)*p);
                if (!ok16()) return vb_v_empty();
                if (v < 0 || (n == "min" ? v >= gmax : v <= gmin)) { gerr(); return vb_v_empty(); }
                *p = (int)v;
                if (gvalue < gmin) gauge_set(gmin);
                else if (gvalue > gmax) gauge_set(gmax);
                return upd();
            }
            if (n == "value") {
                if (!set) return vb_v_i((vb_i16)gvalue);
                if (!ok16()) return vb_v_empty();
                if (v < gmin || v > gmax) {     /* put at the end without Change, and the error (f_gauge30) */
                    gvalue = v < gmin ? gmin : gmax;
                    upd();
                    gerr();
                    return vb_v_empty();
                }
                gauge_set((int)v);
                return vb_v_empty();
            }
            if (n == "style") { if (!set) return vb_v_l(style); if (v < 0 || v > 3) { gerr(); return vb_v_empty(); } style = (int)v; return upd(); }
            if (n == "autosize") { if (!set) return vbool(autosize); autosize = v != 0; return upd(); }
            if (n == "picture") {
                if (!set) return retobj(new_pic(pic, 1));
                const QImage *im = image_of_value(val);
                pic = im ? *im : QImage();
                return upd();
            }
        }
        if (kind == SPIN) {
            auto serr = []() { vb_raise_full(30000, vs(QString("Spin")), vs(QString("Negative value invalid for this property"))); };
            struct { const char *name; int *p; } ints[] = { { "tdthickness", &td }, { "borderthickness", &border },
                                                            { "shadowthickness", &shadow }, { "delay", &delay } };
            for (auto &e : ints) if (n == e.name) {
                if (!set) return vb_v_i((vb_i16)*e.p);
                if (!ok16()) return vb_v_empty();
                if (v < 0) { serr(); return vb_v_empty(); }
                *e.p = (int)v;
                return upd();
            }
            struct { const char *name; long *p; } cols[] = { { "lightcolor", &light }, { "shadecolor", &shade },
                { "bordercolor", &bordercolor }, { "shadowbackcolor", &shadowback }, { "shadowforecolor", &shadowfore } };
            for (auto &e : cols) if (n == e.name) { if (!set) return vb_v_l((vb_i32)*e.p); *e.p = v; return upd(); }
            if (n == "spinorientation") { if (!set) return vb_v_l(orient); if (v < 0 || v > 1) { vb_raise(380); return vb_v_empty(); } orient = (int)v; return upd(); }
        }
        if (kind == KEYSTATE) {
            if (n == "style") { if (!set) return vb_v_l(style); if (v < 0 || v > 3) { vb_raise(380); return vb_v_empty(); } style = (int)v; return upd(); }
            if (n == "autosize") { if (!set) return vbool(autosize); autosize = v != 0; return upd(); }
            if (n == "timerinterval") { if (!set) return vb_v_l((vb_i32)interval); if (v < 0) { vb_raise(380); return vb_v_empty(); } interval = v; return vb_v_empty(); }
            if (n == "value") {
                if (!set) return vbool(kvalue);
                if ((v != 0) == kvalue) return vb_v_empty();
                kvalue = v != 0;
                upd();
                fire_ctl(x, "change");
                return vb_v_empty();
            }
        }
        if (kind == ANIBUTTON) {
            if (n == "caption") { if (!set) return vstr(x->caption); x->caption = qs(vb_v2s(val)); return upd(); }
            if (n == "value" || n == "frame") {
                if (!set) return vb_v_i((vb_i16)avalue);
                if (!ok16()) return vb_v_empty();
                if (v < 1 || v > frames) { vb_raise(380); return vb_v_empty(); }
                avalue = (int)v;
                return upd();
            }
            if (n == "buttonversion") {
                if (set) { vb_raise(383); return vb_v_empty(); }
                return vb_v_i(1024);
            }
            if (n == "specialop" || n == "ccbfilesave" || n == "ccbfileload") {
                if (!set) { vb_raise(394); return vb_v_empty(); }
                if (n == "specialop" && v == 1) {   /* a click, later; it takes the focus (f_gauge30) */
                    vbobj h = x->self;
                    vb_oaddref(h);
                    post([h]() {
                        Ctl *y = C(h);
                        if (y && y->form && y->ocx) { ((OcxOld *)y->ocx)->ani_click(); if (y->w && y->form) y->w->setFocus(Qt::OtherFocusReason); }
                        vb_orelease(h);
                    });
                }
                return vb_v_empty();
            }
            struct { const char *name; int *p; int lo, hi; } ints[] = { { "cycle", &cycle, 0, 2 }, { "textxpos", &textx, 0, 100 },
                { "textypos", &texty, 0, 100 }, { "textposition", &textpos, 0, 4 }, { "picturexpos", &picx, 0, 100 },
                { "pictureypos", &picy, 0, 100 }, { "pictdrawmode", &drawmode, 0, 2 }, { "speed", &speed, 0, 32767 },
                { "clickfilter", &clickfilter, 0, 3 }, { "borderstyle", &aborder, 0, 1 } };
            for (auto &e : ints) if (n == e.name) {
                if (!set) return vb_v_i((vb_i16)*e.p);
                if (!ok16()) return vb_v_empty();
                if (v < e.lo || v > e.hi) { vb_raise(380); return vb_v_empty(); }
                *e.p = (int)v;
                return upd();
            }
            if (n == "clearfirst") { if (!set) return vbool(clearfirst); clearfirst = v != 0; return vb_v_empty(); }
            if (n == "hidefocusbox") { if (!set) return vbool(hidefocus); hidefocus = v != 0; return upd(); }
            if (n == "picture") {
                if (!set) return retobj(new_pic(QImage(), 1));
                return vb_v_empty();
            }
            if (n == "fontsize" && set) {
                double fs = vb_v2d(val);
                if (fs < 1 || fs >= 10000) { vb_raise(380); return vb_v_empty(); }
            }
        }
        if (n == "mousepointer" && set) {
            if (v < 0 || (v > 15 && v != 99)) { vb_raise(380); return vb_v_empty(); }
            *found = 0;
            return vb_v_empty();
        }
        if ((n == "forecolor" || n == "backcolor") && set) {
            unsigned long u = (unsigned long)v & 0xFFFFFFFFUL;
            if (!(u <= 0xFFFFFFUL || (u >= 0x80000000UL && u <= 0x80000018UL))) { vb_raise(380); return vb_v_empty(); }
        }
        *found = 0;
        return vb_v_empty();
    }
};

void OldW::paintEvent(QPaintEvent *)
{
    if (!o || !o->c) return;
    QPainter p(this);
    o->paint(p);
}
void OldW::mousePressEvent(QMouseEvent *e)
{
    if (o && e->button() == Qt::LeftButton) {
        if (o->kind == OcxOld::SPIN) {
            QPoint pt = ev_pos(e).toPoint();
            bool first = o->orient ? pt.x() < width() / 2 : pt.y() < height() / 2;
            o->held = o->orient ? (first ? -1 : 1) : (first ? 1 : -1);
            update();
            o->spin_fire();
            repeat.start(std::max(1, o->delay));
        } else if (o->kind == OcxOld::ANIBUTTON) { o->down = true; update(); }
    }
    QWidget::mousePressEvent(e);
}
void OldW::mouseReleaseEvent(QMouseEvent *e)
{
    QPointer<OldW> me(this);
    if (o && e->button() == Qt::LeftButton) {
        if (o->kind == OcxOld::SPIN) { repeat.stop(); o->held = 0; update(); }
        else if (o->kind == OcxOld::ANIBUTTON) {
            o->down = false;
            update();
            if (rect().contains(ev_pos(e).toPoint())) o->ani_click();
        }
    }
    if (me) QWidget::mouseReleaseEvent(e);
}
void OldW::keyPressEvent(QKeyEvent *e)
{
    if (o && o->kind == OcxOld::GAUGE && e->key() >= Qt::Key_Left && e->key() <= Qt::Key_Down) {
        focusNextPrevChild(e->key() == Qt::Key_Right || e->key() == Qt::Key_Down);   /* (f_gauge30) */
        return;
    }
    if (o && o->kind == OcxOld::ANIBUTTON && e->key() == Qt::Key_Space && !e->isAutoRepeat()) { o->keydown = o->down = true; update(); return; }
    QWidget::keyPressEvent(e);
}
void OldW::keyReleaseEvent(QKeyEvent *e)
{
    if (o && o->kind == OcxOld::ANIBUTTON && e->key() == Qt::Key_Space && !e->isAutoRepeat() && o->keydown) {
        o->keydown = o->down = false;
        update();
        o->ani_click();
        return;
    }
    QWidget::keyReleaseEvent(e);
}

static Ocx *new_gauge() { return new OcxOld(OcxOld::GAUGE); }
static Ocx *new_spinbutton() { return new OcxOld(OcxOld::SPIN); }
static Ocx *new_mhstate() { return new OcxOld(OcxOld::KEYSTATE); }
static Ocx *new_anibutton() { return new OcxOld(OcxOld::ANIBUTTON); }
