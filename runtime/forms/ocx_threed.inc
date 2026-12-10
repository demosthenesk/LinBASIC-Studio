/* ocx_threed.inc - the Sheridan 3D Controls of the VB6 CD (THREED32.OCX, library Threed, phase 30b): SSCheck, SSOption,
 * SSCommand, SSRibbon, SSFrame, SSPanel. Each one is a QWidget that draws itself (the 3D look of the .ocx: bevels,
 * Font3D text); SSFrame and SSPanel are containers. Included by ocx.inc.
 *
 * As the .ocx (VB6 oracles DEV-30 r1 / r1b: the ranges and errors of every property; f_threed: the events, the groups,
 * the keyboard):
 *   SSCheck  Value Boolean (any number but 0 is True); a change fires Click(Value), -1 / 0. Space: Click at the key down.
 *   SSOption Value True clears the other SSOptions of its container (no events for them) and fires its Click(-1); False
 *            fires nothing. Space selects; the arrows move the focus to the next / previous option and select it.
 *   SSCommand Value = True fires Click and stays False; DoClick; Space: Click at the key up; Enter: Click.
 *   SSRibbon GroupNumber 1..99 groups the ribbons of a container (0: none); one going down puts the other up first
 *            (its Click 0), then its own Click(-1); GroupAllowAllUp False: the one down cannot go up. No focus.
 *   SSFrame  a container; Enabled False makes the controls in it read Enabled False (and True again). No focus.
 *   SSPanel  a container with bevels, a border and a flood (FloodType, FloodPercent, FloodShowPct). No focus.
 *   The errors of the .ocx: 30002..30007 with its own texts; MousePointer above 15 is 99; the colours must be RGB or
 *   system colours (380).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

struct Ocx3D;
class ThreedW : public QWidget {
public:
    Ocx3D *o = nullptr;
    explicit ThreedW(QWidget *parent) : QWidget(parent) {}
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    void focusInEvent(QFocusEvent *e) override { QWidget::focusInEvent(e); update(); }
    void focusOutEvent(QFocusEvent *e) override;
};

static void td_err(int n, const char *text)
{
    vb_raise_full(n, vs(QString("Threed")), vs(QString(text)));
}
static bool td_color_ok(long v)
{
    unsigned long u = (unsigned long)v & 0xFFFFFFFFUL;
    return u <= 0xFFFFFFUL || (u >= 0x80000000UL && u <= 0x80000018UL);
}

struct Ocx3D : Ocx {
    enum Kind { CHECK, OPTION, COMMAND, RIBBON, FRAME, PANEL } kind;
    QPointer<ThreedW> w;
    bool value = false, down = false, keydown = false, outline = true, rounded = true, allowallup = true;
    bool floodshow = true;
    int alignment = 0, font3d = 0, bevelwidth = 2, borderwidth = 3, bevelouter = 2, bevelinner = 0, autosize = 0;
    int floodtype = 0, floodpercent = 0, shadowcolor = 0, shadowstyle = 0, group = 1, picdnchange = 1;
    long floodcolor = 0xFF0000L;
    QImage pic, picup, picdn, picdis;
    explicit Ocx3D(Kind k) : kind(k)
    {
        if (k == PANEL) { bevelwidth = 1; alignment = 7; rounded = true; outline = false; }
    }
    ~Ocx3D() override { if (w) w->o = nullptr; }
    bool focusable() override { return kind == CHECK || kind == OPTION || kind == COMMAND; }
    bool clicks() override { return kind == FRAME || kind == PANEL; }
    bool is_container() override { return kind == FRAME || kind == PANEL; }
    /* the keys of the dialog the .ocx keeps (f_threed: no KeyDown of Down on an SSOption, of Enter on an SSCommand) */
    bool own_key(int code) override { return (kind == OPTION && code >= 37 && code <= 40) || (kind == COMMAND && code == 13); }
    QWidget *make(QWidget *parent) override
    {
        w = new ThreedW(parent);
        w->o = this;
        w->setFocusPolicy(focusable() ? Qt::StrongFocus : Qt::NoFocus);
        w->setAttribute(Qt::WA_OpaquePaintEvent, kind == COMMAND || kind == RIBBON || kind == PANEL);
        return w;
    }
    void load(const char *const *p) override
    {
        value = propn(p, "Value", 0) != 0 && kind != COMMAND;
        alignment = (int)propn(p, kind == PANEL ? "Alignment" : "Alignment", kind == PANEL ? 7 : 0);
        font3d = (int)propn(p, "Font3D", 0);
        if (kind == COMMAND) { bevelwidth = (int)propn(p, "BevelWidth", 2); autosize = (int)propn(p, "AutoSize", 0); }
        if (kind == RIBBON) { bevelwidth = (int)propn(p, "BevelWidth", 2); autosize = (int)propn(p, "Autosize", 0); }
        if (kind == PANEL) {
            bevelwidth = (int)propn(p, "BevelWidth", 1); borderwidth = (int)propn(p, "BorderWidth", 3);
            bevelouter = (int)propn(p, "BevelOuter", 2); bevelinner = (int)propn(p, "BevelInner", 0);
            floodtype = (int)propn(p, "FloodType", 0); floodpercent = (int)propn(p, "FloodPercent", 0);
            floodcolor = propc(p, "FloodColor", 0xFF0000L); floodshow = propn(p, "FloodShowPct", -1) != 0;
            autosize = (int)propn(p, "Autosize", 0);
        }
        outline = propn(p, "Outline", kind == PANEL ? 0 : -1) != 0;
        rounded = propn(p, "RoundedCorners", -1) != 0;
        shadowcolor = (int)propn(p, "ShadowColor", 0);
        shadowstyle = (int)propn(p, "ShadowStyle", 0);
        group = (int)propn(p, "GroupNumber", 1);
        allowallup = propn(p, "GroupAllowAllUp", -1) != 0;
        picdnchange = (int)propn(p, "PictureDnChange", 1);
        pic = frx_image(p, "Picture");
        picup = frx_image(p, "PictureUp"); picdn = frx_image(p, "PictureDn"); picdis = frx_image(p, "PictureDisabled");
        if (w) w->update();
    }

    /* ------------------------------------------------------------ the values */
    void fire_value(Ctl *x, bool v)
    {
        vbvar a = vb_v_i((vb_i16)(v ? -1 : 0));
        fire_ctl(x, "click", 1, &a);
    }
    std::vector<Ctl *> mates()                  /* the controls of its kind in its container (SSOption, SSRibbon) */
    {
        std::vector<Ctl *> r;
        if (!c || !c->form) return r;
        for (vbobj h : c->form->ctls) {
            Ctl *d = C(h);
            if (d == c || !d->ocx || d->container != c->container) continue;
            auto *o = dynamic_cast<Ocx3D *>(d->ocx);
            if (o && o->kind == kind && (kind != RIBBON || (group && o->group == group))) r.push_back(d);
        }
        return r;
    }
    void set_value(bool v)
    {
        Ctl *x = c;
        switch (kind) {
        case CHECK:
            if (v == value) return;
            value = v; if (w) w->update();
            fire_value(x, v);
            return;
        case OPTION:
            if (!v) { value = false; if (w) w->update(); return; }
            if (value) return;
            for (Ctl *d : mates()) { auto *o = (Ocx3D *)d->ocx; if (o->value) { o->value = false; if (o->w) o->w->update(); } }
            value = true; if (w) w->update();
            fire_value(x, true);
            return;
        case RIBBON:
            if (v == value) return;
            if (!v && group && !allowallup) return;
            if (v && group) {
                for (Ctl *d : mates()) {
                    auto *o = (Ocx3D *)d->ocx;
                    if (!o->value) continue;
                    o->value = false; if (o->w) o->w->update();
                    o->fire_value(d, false);
                }
            }
            value = v; if (w) w->update();
            fire_value(x, v);
            return;
        case COMMAND:
            if (v) fire_ctl(x, "click");
            return;
        default:
            return;
        }
    }
    void user_toggle()                          /* a click or the Space key */
    {
        if (!c || !c->enabled) return;
        switch (kind) {
        case CHECK: set_value(!value); break;
        case OPTION: set_value(true); break;
        case RIBBON: set_value(!value); break;
        case COMMAND: fire_ctl(c, "click"); break;
        default: break;
        }
    }
    void arrow(int step)                        /* an SSOption: the next / previous of its group gets the focus */
    {
        std::vector<Ctl *> g = mates();
        g.push_back(c);
        std::stable_sort(g.begin(), g.end(), [](Ctl *a, Ctl *b) { return a->tabindex < b->tabindex; });
        int i = (int)(std::find(g.begin(), g.end(), c) - g.begin()), n = (int)g.size();
        for (int k = 1; k < n; k++) {
            Ctl *d = g[(size_t)(((i + step * k) % n + n) % n)];
            if (!d->visible || !d->enabled || !d->w) continue;
            d->w->setFocus(Qt::TabFocusReason);
            vbobj h = d->self;                  /* selected after its GotFocus (f_threed) */
            vb_oaddref(h);
            post([h]() {
                Ctl *x = C(h);
                if (x && x->form && x->ocx) ((Ocx3D *)x->ocx)->set_value(true);
                vb_orelease(h);
            });
            return;
        }
    }

    /* ------------------------------------------------------------ the drawing */
    static void bevel(QPainter &p, QRect r, int width, bool raised, const QColor &light, const QColor &dark)
    {
        for (int i = 0; i < width && r.width() > 1 && r.height() > 1; i++) {
            p.setPen(raised ? light : dark);
            p.drawLine(r.topLeft(), r.topRight()); p.drawLine(r.topLeft(), r.bottomLeft());
            p.setPen(raised ? dark : light);
            p.drawLine(r.bottomLeft(), r.bottomRight()); p.drawLine(r.topRight(), r.bottomRight());
            r.adjust(1, 1, -1, -1);
        }
    }
    void text(QPainter &p, const QRect &r, int flags, const QString &s, bool enabled)
    {
        QColor fore = qcolor(c->fore), light = qcolor(0x80000014L), dark = qcolor(0x80000010L);
        if (!enabled) {
            p.setPen(light); p.drawText(r.translated(1, 1), flags, s);
            p.setPen(dark); p.drawText(r, flags, s);
            return;
        }
        int off = font3d == 2 || font3d == 4 ? 2 : 1;
        if (font3d == 1 || font3d == 2) { p.setPen(light); p.drawText(r.translated(-off, -off), flags, s); p.setPen(dark); p.drawText(r.translated(off, off), flags, s); }
        if (font3d == 3 || font3d == 4) { p.setPen(dark); p.drawText(r.translated(-off, -off), flags, s); p.setPen(light); p.drawText(r.translated(off, off), flags, s); }
        p.setPen(fore);
        p.drawText(r, flags, s);
    }
    void paint(QPainter &p)
    {
        QRect r = w->rect();
        bool en = w->isEnabled();
        QColor face = qcolor(c->back), light = qcolor(0x80000014L), dark = qcolor(0x80000010L), black = qcolor(0x80000015L);
        p.setFont(qfont(c->font));
        QFontMetrics fm(p.font());
        int tf = Qt::TextShowMnemonic;
        switch (kind) {
        case CHECK: case OPTION: {
            int box = 13, by = (r.height() - box) / 2;
            bool left = alignment == 1;             /* ssTextLeft: the text before the box */
            QRect b(left ? r.width() - box - 1 : 1, by, box, box);
            p.setRenderHint(QPainter::Antialiasing, kind == OPTION);
            if (kind == CHECK) {
                p.fillRect(b, en ? qcolor(0x80000005L) : face);
                bevel(p, b, 2, false, light, dark);
                if (value) {                    /* a cross, as the .ocx draws it (DEV-30 i_threed) */
                    p.setPen(QPen(en ? qcolor(0x80000008L) : dark, 2));
                    p.drawLine(b.left() + 4, b.top() + 4, b.right() - 3, b.bottom() - 3);
                    p.drawLine(b.left() + 4, b.bottom() - 3, b.right() - 3, b.top() + 4);
                }
            } else {
                p.setPen(dark); p.setBrush(en ? qcolor(0x80000005L) : face);
                p.drawEllipse(b.adjusted(0, 0, -1, -1));
                if (value) { p.setPen(Qt::NoPen); p.setBrush(en ? qcolor(0x80000008L) : dark); p.drawEllipse(b.center(), 2, 2); }
                p.setBrush(Qt::NoBrush);
            }
            p.setRenderHint(QPainter::Antialiasing, false);
            QRect t = left ? QRect(0, 0, r.width() - box - 6, r.height()) : QRect(box + 6, 0, r.width() - box - 6, r.height());
            text(p, t, tf | Qt::AlignVCenter | (left ? Qt::AlignRight : Qt::AlignLeft), c->caption, en);
            if (w->hasFocus()) {
                QRect fr = fm.boundingRect(t, tf | Qt::AlignVCenter | (left ? Qt::AlignRight : Qt::AlignLeft), c->caption).adjusted(-1, 0, 1, 0);
                p.setPen(QPen(fore_dots(), 1, Qt::DotLine)); p.drawRect(fr);
            }
            break;
        }
        case COMMAND: case RIBBON: {
            bool pressed = down || (kind == RIBBON && value);
            p.fillRect(r, face);
            QRect b = r;
            if (outline) {
                p.setPen(black);
                if (rounded) { p.drawLine(b.left() + 1, b.top(), b.right() - 1, b.top()); p.drawLine(b.left() + 1, b.bottom(), b.right() - 1, b.bottom());
                               p.drawLine(b.left(), b.top() + 1, b.left(), b.bottom() - 1); p.drawLine(b.right(), b.top() + 1, b.right(), b.bottom() - 1); }
                else p.drawRect(b.adjusted(0, 0, -1, -1));
                b.adjust(1, 1, -1, -1);
            }
            int bw = bevelwidth;
            if (pressed && kind == COMMAND) { p.setPen(dark); p.drawRect(b.adjusted(0, 0, -1, -1)); }
            else bevel(p, b, bw, !pressed, light, dark);
            int sh = pressed ? 1 : 0;
            QRect in = b.adjusted(bw, bw, -bw, -bw).translated(sh, sh);
            QImage im = kind == COMMAND ? pic : (!en && !picdis.isNull() ? picdis : value && !picdn.isNull() ? picdn : picup);
            if (kind == RIBBON && value && picdn.isNull() && !picup.isNull() && picdnchange == 2) im.invertPixels();
            if (!im.isNull()) {
                QRect ir(QPoint(0, 0), im.size());
                ir.moveCenter(in.center());
                p.drawImage(ir.topLeft(), im);
            }
            if (kind == COMMAND) {
                text(p, in, tf | Qt::AlignCenter, c->caption, en);
                if (w->hasFocus()) { p.setPen(QPen(fore_dots(), 1, Qt::DotLine)); p.drawRect(in.adjusted(1, 1, -2, -2)); }
            }
            break;
        }
        case FRAME: {
            QColor sc = shadowcolor ? black : dark;
            int th = fm.height(), y = th / 2;
            QRect fr(0, y, r.width() - 1, r.height() - y - 1);
            p.setPen(shadowstyle ? light : sc); p.drawRect(fr);
            p.setPen(shadowstyle ? sc : light); p.drawRect(fr.translated(1, 1).adjusted(0, 0, -1, -1));
            if (!c->caption.isEmpty()) {
                int tw = fm.horizontalAdvance(QString(c->caption).remove('&')) + 4;
                int x = alignment == 1 ? r.width() - 8 - tw : alignment == 2 ? (r.width() - tw) / 2 : 8;
                QRect tr(x, 0, tw, th);
                p.fillRect(tr, qcolor(c->form && c->container ? C(c->container)->back : c->back));
                text(p, tr, tf | Qt::AlignCenter, c->caption, en);
            }
            break;
        }
        case PANEL: {
            p.fillRect(r, face);
            QRect b = r;
            if (outline) { p.setPen(black); p.drawRect(b.adjusted(0, 0, -1, -1)); b.adjust(1, 1, -1, -1); }
            if (bevelouter) { bevel(p, b, bevelwidth, bevelouter == 2, light, dark); b.adjust(bevelwidth, bevelwidth, -bevelwidth, -bevelwidth); }
            if (bevelinner) { b.adjust(borderwidth, borderwidth, -borderwidth, -borderwidth); bevel(p, b, bevelwidth, bevelinner == 2, light, dark);
                              b.adjust(bevelwidth, bevelwidth, -bevelwidth, -bevelwidth); }
            if (floodtype) {
                QRect f = b;
                int pc = std::max(0, std::min(100, floodpercent));
                switch (floodtype) {
                case 1: f.setWidth(b.width() * pc / 100); break;
                case 2: f.setLeft(b.right() + 1 - b.width() * pc / 100); break;
                case 3: f.setHeight(b.height() * pc / 100); break;
                case 4: f.setTop(b.bottom() + 1 - b.height() * pc / 100); break;
                default: break;
                }
                p.save(); p.setClipRect(b);
                /* the widening circle: its diameter the percent of the smaller side (DEV-30 i_threed) */
                if (floodtype == 5) { p.setPen(Qt::NoPen); p.setBrush(qcolor(floodcolor)); int d = std::min(b.width(), b.height()) * pc / 100; QRect e(0, 0, d, d); e.moveCenter(b.center()); p.drawEllipse(e); }
                else p.fillRect(f, qcolor(floodcolor));
                if (floodshow) { p.setPen(qcolor(c->fore)); p.drawText(b, Qt::AlignCenter, QString::number(pc) + "%"); }
                p.restore();
            } else if (!c->caption.isEmpty()) {
                static const int al[9] = { Qt::AlignLeft | Qt::AlignTop, Qt::AlignLeft | Qt::AlignVCenter, Qt::AlignLeft | Qt::AlignBottom,
                                           Qt::AlignRight | Qt::AlignTop, Qt::AlignRight | Qt::AlignVCenter, Qt::AlignRight | Qt::AlignBottom,
                                           Qt::AlignHCenter | Qt::AlignTop, Qt::AlignHCenter | Qt::AlignVCenter, Qt::AlignHCenter | Qt::AlignBottom };
                text(p, b.adjusted(2, 1, -2, -1), tf | al[std::max(0, std::min(8, alignment))], c->caption, en);
            }
            break;
        }
        }
    }
    QColor fore_dots() const { return qcolor(c->fore); }

    /* ------------------------------------------------------------ the members */
    vbvar member(const std::string &n, vb_i32 kind_, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind_; (void)argc; (void)argv;
        Ctl *x = c;
        auto rng = [&](int *p, int lo, int hi, int err, const char *text) -> vbvar {
            if (!set) return vb_v_i((vb_i16)*p);
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (v < -32768 || v > 32767) { vb_raise(6); return vb_v_empty(); }
            if (v < lo || v > hi) { if (err) td_err(err, text); else vb_raise(380); return vb_v_empty(); }
            *p = (int)v;
            if (w) w->update();
            return vb_v_empty();
        };
        auto flag = [&](bool *p) -> vbvar {
            if (!set) return vbool(*p);
            bool v = vb_v2bool(val) != 0;
            if (vb_errpend) return vb_v_empty();
            *p = v;
            if (w) w->update();
            return vb_v_empty();
        };
        if (n == "value") {
            if (kind == FRAME || kind == PANEL) { *found = 0; return vb_v_empty(); }
            if (!set) return vbool(kind == COMMAND ? false : value);
            bool v = vb_v2bool(val) != 0;
            if (vb_errpend) return vb_v_empty();
            set_value(v);
            return vb_v_empty();
        }
        if (n == "caption" && kind != RIBBON) {
            if (!set) return vstr(x->caption);
            x->caption = qs(vb_v2s(val));
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "doclick" && kind == COMMAND) { fire_ctl(x, "click"); return vb_v_empty(); }
        if (n == "refresh") { if (w) w->update(); return vb_v_empty(); }
        if (n == "aboutbox") return vb_v_empty();
        if (n == "alignment" && kind != COMMAND && kind != RIBBON)
            return rng(&alignment, 0, kind == PANEL ? 8 : kind == FRAME ? 2 : 1, 0, nullptr);
        if (n == "font3d" && kind != RIBBON) return rng(&font3d, 0, 4, 0, nullptr);
        if (n == "bevelwidth" && kind == COMMAND) return rng(&bevelwidth, 0, 10, 30004, "Bevel width must be from 0 to 10");
        if (n == "bevelwidth" && kind == PANEL) return rng(&bevelwidth, 0, 30, 30002, "Bevel width must be from 0 to 30");
        if (n == "bevelwidth" && kind == RIBBON) return rng(&bevelwidth, 0, 2, 30007, "Bevel width must be from 0 to 2");
        if (n == "borderwidth" && kind == PANEL) return rng(&borderwidth, 0, 30, 30003, "Border width must be from 0 to 30");
        if (n == "floodpercent" && kind == PANEL) return rng(&floodpercent, 0, 100, 30006, "Flood percent must be from 0 to 100");
        if (n == "groupnumber" && kind == RIBBON) return rng(&group, 0, 99, 30005, "Group number must be from 0 to 99");
        if (kind == PANEL) {
            if (n == "bevelouter") return rng(&bevelouter, 0, 2, 0, nullptr);
            if (n == "bevelinner") return rng(&bevelinner, 0, 2, 0, nullptr);
            if (n == "floodtype") return rng(&floodtype, 0, 5, 0, nullptr);
            if (n == "floodshowpct") return flag(&floodshow);
            if (n == "floodcolor") {
                if (!set) return vb_v_l((vb_i32)floodcolor);
                long v = vb_v2l(val);
                if (vb_errpend) return vb_v_empty();
                if (!td_color_ok(v)) { vb_raise(380); return vb_v_empty(); }
                floodcolor = v; if (w) w->update();
                return vb_v_empty();
            }
            if (n == "autosize") return rng(&autosize, 0, 3, 0, nullptr);
        }
        if ((kind == COMMAND || kind == RIBBON) && n == "autosize") return rng(&autosize, 0, 2, 0, nullptr);
        if ((kind == FRAME || kind == PANEL) && n == "shadowcolor") return rng(&shadowcolor, 0, 1, 0, nullptr);
        if (kind == FRAME && n == "shadowstyle") return rng(&shadowstyle, 0, 1, 0, nullptr);
        if ((kind == COMMAND || kind == RIBBON || kind == PANEL) && n == "roundedcorners") return flag(&rounded);
        if ((kind == COMMAND || kind == RIBBON || kind == PANEL) && n == "outline") return flag(&outline);
        if (kind == RIBBON && n == "groupallowallup") return flag(&allowallup);
        if (kind == RIBBON && n == "picturednchange") return rng(&picdnchange, 0, 2, 0, nullptr);
        struct { const char *name; QImage *img; bool ok; } pics[] = {
            { "picture", &pic, kind == COMMAND }, { "pictureup", &picup, kind == RIBBON },
            { "picturedn", &picdn, kind == RIBBON }, { "picturedisabled", &picdis, kind == RIBBON } };
        for (auto &e : pics) if (e.ok && n == e.name) {
            if (!set) return retobj(new_pic(*e.img, 1));
            const QImage *im = image_of_value(val);
            *e.img = im ? *im : QImage();
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "mousepointer" && set) {       /* above 15: 99 (r1) */
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (v < 0) { vb_raise(380); return vb_v_empty(); }
            x->mousepointer = v > 15 ? 99 : (int)v;
            apply_pointer(x->w, x->mousepointer, x->mouseicon);
            return vb_v_empty();
        }
        if ((n == "forecolor" || n == "backcolor") && set) {
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (!td_color_ok(v)) { vb_raise(380); return vb_v_empty(); }
            *found = 0;                         /* the forms runtime keeps it */
            return vb_v_empty();
        }
        if (n == "enabled" && set && kind == FRAME) {   /* the controls in it read Enabled False too (f_threed) */
            bool v = vb_v2bool(val) != 0;
            if (vb_errpend) return vb_v_empty();
            for (vbobj h : x->form->ctls) {
                Ctl *d = C(h);
                if (d->container == x->self) { d->enabled = v; if (d->w) d->w->setEnabled(v); }
            }
            *found = 0;
            return vb_v_empty();
        }
        *found = 0;
        return vb_v_empty();
    }
};

void ThreedW::paintEvent(QPaintEvent *)
{
    if (!o || !o->c) return;
    QPainter p(this);
    o->paint(p);
}
void ThreedW::mousePressEvent(QMouseEvent *e)
{
    if (o && e->button() == Qt::LeftButton && (o->kind == Ocx3D::COMMAND || o->kind == Ocx3D::RIBBON)) { o->down = o->kind == Ocx3D::COMMAND; update(); }
    QWidget::mousePressEvent(e);
}
void ThreedW::mouseMoveEvent(QMouseEvent *e)
{
    if (o && o->kind == Ocx3D::COMMAND && (e->buttons() & Qt::LeftButton)) {
        bool in = rect().contains(ev_pos(e).toPoint());
        if (in != o->down) { o->down = in; update(); }
    }
    QWidget::mouseMoveEvent(e);
}
void ThreedW::mouseReleaseEvent(QMouseEvent *e)
{
    QPointer<ThreedW> me(this);
    bool in = rect().contains(ev_pos(e).toPoint());
    if (o && e->button() == Qt::LeftButton) {
        o->down = false;
        update();
        if (in && o->kind != Ocx3D::FRAME && o->kind != Ocx3D::PANEL) o->user_toggle();
    }
    if (me) QWidget::mouseReleaseEvent(e);
}
void ThreedW::keyPressEvent(QKeyEvent *e)
{
    if (!o || e->isAutoRepeat()) { if (o && e->key() == Qt::Key_Space) return; QWidget::keyPressEvent(e); return; }
    if (e->key() == Qt::Key_Space && !(e->modifiers() & (Qt::ControlModifier | Qt::AltModifier))) {
        if (o->kind == Ocx3D::COMMAND) { o->down = o->keydown = true; update(); }
        else o->user_toggle();              /* SSCheck / SSOption: at the key down (f_threed) */
        return;
    }
    if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) && o->kind == Ocx3D::COMMAND) { o->user_toggle(); return; }
    if (o->kind == Ocx3D::OPTION && (e->key() == Qt::Key_Down || e->key() == Qt::Key_Right)) { o->arrow(1); return; }
    if (o->kind == Ocx3D::OPTION && (e->key() == Qt::Key_Up || e->key() == Qt::Key_Left)) { o->arrow(-1); return; }
    QWidget::keyPressEvent(e);
}
void ThreedW::keyReleaseEvent(QKeyEvent *e)
{
    if (o && e->key() == Qt::Key_Space && !e->isAutoRepeat() && o->kind == Ocx3D::COMMAND && o->keydown) {
        o->down = o->keydown = false;
        update();
        o->user_toggle();                       /* at the key up (f_threed) */
        return;
    }
    QWidget::keyReleaseEvent(e);
}
void ThreedW::focusOutEvent(QFocusEvent *e)
{
    if (o && o->keydown) { o->down = o->keydown = false; }
    QWidget::focusOutEvent(e);
    update();
}

static Ocx *new_sscheck() { return new Ocx3D(Ocx3D::CHECK); }
static Ocx *new_ssoption() { return new Ocx3D(Ocx3D::OPTION); }
static Ocx *new_sscommand() { return new Ocx3D(Ocx3D::COMMAND); }
static Ocx *new_ssribbon() { return new Ocx3D(Ocx3D::RIBBON); }
static Ocx *new_ssframe() { return new Ocx3D(Ocx3D::FRAME); }
static Ocx *new_sspanel() { return new Ocx3D(Ocx3D::PANEL); }
