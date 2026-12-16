/* ocx_frameplus.inc - Innovasys FramePlus 1.2 (FraPlus1.ocx, library FramePlusCtl; the "FrameControl" MR sent on
 * Discord, 16/12/2026, in the Innovasys Freeware Component Suite) written again on Qt, on every target: on Linux and
 * 64-bit Windows the 32-bit .ocx cannot be loaded, and on 32-bit Windows the controls of the program cannot be put
 * inside the window of the .ocx (VB-TESTS/DEV-INNOVA/lb32). Looks, defaults, errors and events as the .ocx on
 * Windows 7 (VB6 oracles VB-TESTS/DEV-INNOVA/probe and look). Included by ocx.inc.
 *
 * The members of its type library (_FramePlus and the events of __FramePlus), as its help file gives them:
 *   Caption (& for a mnemonic when UseMnemonic), Style (0 none, 1 default frame, 2 header, 3 themed header, 4 tab,
 *   5 themed tab, 6 horizontal gradient, 7 vertical gradient, 8 inner wedge; the gradients and None draw no caption
 *   or checkbox), Alignment of the caption (0 left, 1 right, 2 center), BorderStyle (0 none, 1/2 inset heavy/light,
 *   3/4 raised heavy/light, 5 single, 6 single dotted, 7 etched, 8..11 etched top/bottom/left/right; for None and the
 *   gradients), Appearance, BackStyle (0 transparent), BackColor / BackColorGradient, BackgroundPicture with
 *   BackgroundPictureAlignment (0..8 the nine places, 9 tile, 10 stretch) and MaskColor, ThemeColor, the colours of
 *   the 3D edges (HighlightColor, HighlightDkColor, ShadowColor, ShadowDkColor), ShowCheckbox / Checked /
 *   AutoChildManagement (the controls in it are disabled while it is not Checked), UseVisualStyles, RightToLeft,
 *   InvokeEvent (0 Click, 1 ContextClick, 2 DblClick, 7 Resize), Refresh, About, hWnd, hDC.
 *   Events: Click, ContextClick, DblClick, MouseDown/Move/Up (the forms runtime), Resize(NewWidth, NewHeight),
 *   Check(Checked, Cancel) before the checkbox changes, AfterCheck(Checked) after it.
 * It is a container (Set .Container = it, the controls of the .frm inside it).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

struct OcxFramePlus;
class FramePlusW : public QWidget {
public:
    OcxFramePlus *o = nullptr;
    explicit FramePlusW(QWidget *parent) : QWidget(parent) {}
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
};

struct OcxFramePlus : Ocx {
    QPointer<FramePlusW> w;
    QPointer<QShortcut> mnemo;
    int style = 1, alignment = 0, border = 0, appearance = 1, backstyle = 1, picalign = 4;
    bool showcheck = false, checked = false, autochild = true, mnemonic_on = true, visual = true, rtl = false;
    long gradient = 0xFFFFFFL, maskcolor = 0xFF00FFL, themecolor = 0xEA8847L;   /* (VB-TESTS/DEV-INNOVA/probe) */
    long highlight = 0x80000014L, highlightdk = 0x80000016L, shadow = 0x80000010L, shadowdk = 0x80000015L;
    QImage bgpic;
    bool checkdown = false, ready = false;   /* ready: no Resize while the form makes its controls (VB6) */
    ~OcxFramePlus() override { if (w) w->o = nullptr; }
    bool clicks() override { return true; }
    bool is_container() override { return true; }
    QWidget *make(QWidget *parent) override
    {
        w = new FramePlusW(parent);
        w->o = this;
        w->setFocusPolicy(Qt::NoFocus);
        return w;
    }
    void load(const char *const *p) override
    {
        style = (int)propn(p, "Style", 1);
        alignment = (int)propn(p, "Alignment", 0);
        border = (int)propn(p, "BorderStyle", 0);
        appearance = (int)propn(p, "Appearance", 1);
        backstyle = (int)propn(p, "BackStyle", 1);
        picalign = (int)propn(p, "BackgroundPictureAlignment", 4);
        showcheck = propn(p, "ShowCheckbox", 0) != 0;
        checked = propn(p, "Checked", 0) != 0;
        autochild = propn(p, "AutoChildManagement", -1) != 0;
        mnemonic_on = propn(p, "UseMnemonic", -1) != 0;
        visual = propn(p, "UseVisualStyles", -1) != 0;
        rtl = propn(p, "RightToLeft", 0) != 0;
        gradient = propc(p, "BackColorGradient", gradient);
        maskcolor = propc(p, "MaskColor", maskcolor);
        themecolor = propc(p, "ThemeColor", themecolor);
        highlight = propc(p, "HighlightColor", highlight); highlightdk = propc(p, "HighlightDkColor", highlightdk);
        shadow = propc(p, "ShadowColor", shadow); shadowdk = propc(p, "ShadowDkColor", shadowdk);
        bgpic = frx_image(p, "BackgroundPicture");
        mnemonic();
        if (w) w->update();
    }
    void loaded() override { ready = true; children_state(); }
    void shown() override { mnemonic(); children_state(); }
    void resized() override
    {
        if (!c || !w || !ready) return;
        vbvar a[2] = { vb_v_l(w->width() * 15), vb_v_l(w->height() * 15) };   /* ByVal Long, twips (DEV-INNOVA) */
        fire_ctl(c, "resize", 2, a);
    }

    /* ------------------------------------------------------------ the behaviour */
    bool caption_shown() const { return style >= 1 && style <= 5 || style == 8; }
    void mnemonic()                             /* Alt + the letter after &: the checkbox, else the first control in it */
    {
        if (!w || !c) return;
        if (mnemo) { delete mnemo.data(); mnemo = nullptr; }
        if (!mnemonic_on || !caption_shown()) return;
        QKeySequence k = QKeySequence::mnemonic(c->caption);
        if (k.isEmpty()) return;
        mnemo = new QShortcut(k, w->window());
        QPointer<FramePlusW> pw(w);
        QObject::connect(mnemo.data(), &QShortcut::activated, w, [pw]() {
            if (!pw || !pw->o || !pw->o->c || !pw->o->c->enabled || !pw->isVisible()) return;
            if (pw->o->showcheck) { pw->o->toggle(); return; }
            for (QWidget *k : pw->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly))
                if (k->isVisible() && k->isEnabled() && k->focusPolicy() != Qt::NoFocus) { k->setFocus(Qt::ShortcutFocusReason); break; }
        });
    }
    void children_state()                       /* AutoChildManagement: the Enabled of the controls in it is Checked */
    {                                           /* (VB6 reads Command1.Enabled False: DEV-INNOVA/probe) */
        if (!c || !c->form || !showcheck || !autochild) return;
        for (vbobj h : c->form->ctls) {
            Ctl *d = C(h);
            if (d->container == c->self) { d->enabled = checked; if (d->w) d->w->setEnabled(checked); }
        }
    }
    bool set_checked(bool v, bool user)
    {
        if (!c) return false;
        Ctl *x = c;
        vbobj self = x->self;
        vb_oaddref(self);
        vbvar a[2] = { vbool(v), vbool(false) };
        fire_ctl(x, "check", 2, a);
        bool stop = vb_errpend || vb_v2bool(a[1]) != 0 || !C(self) || !C(self)->form;
        if (!stop) {
            checked = vb_v2bool(a[0]) != 0;
            children_state();
            if (w) w->update();
            vbvar b = vbool(checked);
            fire_ctl(x, "aftercheck", 1, &b);
        }
        vb_orelease(self);
        (void)user;
        return !stop;
    }
    void toggle() { if (c && c->enabled && showcheck) set_checked(!checked, true); }
    QRect check_rect() const
    {
        if (!w || !showcheck || !caption_shown()) return QRect();
        QRect cr = caption_rect();
        int s = 13;
        return QRect(cr.left(), cr.center().y() - s / 2, s, s);
    }
    int header_h() const
    {
        QFontMetrics fm(qfont(c->font));
        return fm.height() + 6;
    }
    QRect caption_rect() const                  /* the place of the checkbox and the caption */
    {
        QFontMetrics fm(qfont(c->font));
        QString t = QString(c->caption).remove(QRegularExpression("&(?!&)"));
        int tw = fm.horizontalAdvance(t) + (showcheck ? 17 : 0) + 4;
        int th = fm.height();
        int W = w->width();
        int x = style == 2 ? 2 : style == 8 ? 3 : (style == 4 || style == 5) ? 6 : 8;   /* (DEV-INNOVA/look) */
        int y = 0;
        int al = rtl && alignment == 0 ? 1 : alignment;
        if (al == 1) x = W - tw - x;
        else if (al == 2) x = (W - tw) / 2;
        return QRect(x, y, tw, th);
    }

    /* ------------------------------------------------------------ drawing */
    void edge(QPainter &p, const QRect &r, int bs)
    {
        QColor hi = qcolor(highlight), hidk = qcolor(highlightdk), sh = qcolor(shadow), shdk = qcolor(shadowdk);
        QRect a = r.adjusted(0, 0, -1, -1);
        auto box = [&](const QRect &q, const QColor &tl, const QColor &br) {
            p.setPen(tl); p.drawLine(q.topLeft(), q.topRight()); p.drawLine(q.topLeft(), q.bottomLeft());
            p.setPen(br); p.drawLine(q.bottomLeft(), q.bottomRight()); p.drawLine(q.topRight(), q.bottomRight());
        };
        switch (bs) {
        case 1: box(a, sh, hi); box(a.adjusted(1, 1, -1, -1), shdk, hidk); break;      /* inset heavy */
        case 2: box(a, sh, hi); break;                                                  /* inset light */
        case 3: box(a, hidk, shdk); box(a.adjusted(1, 1, -1, -1), hi, sh); break;      /* raised heavy */
        case 4: box(a, hi, sh); break;                                                  /* raised light */
        case 5: p.setPen(sh); p.drawRect(a); break;                                     /* (gray: DEV-INNOVA/look) */
        case 6: { QPen pen(sh, 1, Qt::DotLine); p.setPen(pen); p.drawRect(a); break; }
        case 7: box(a, sh, hi); box(a.adjusted(1, 1, -1, -1), hi, sh); break;          /* etched */
        case 8: p.setPen(sh); p.drawLine(a.topLeft(), a.topRight()); p.setPen(hi); p.drawLine(a.left(), a.top() + 1, a.right(), a.top() + 1); break;
        case 9: p.setPen(sh); p.drawLine(a.left(), a.bottom() - 1, a.right(), a.bottom() - 1); p.setPen(hi); p.drawLine(a.bottomLeft(), a.bottomRight()); break;
        case 10: p.setPen(sh); p.drawLine(a.topLeft(), a.bottomLeft()); p.setPen(hi); p.drawLine(a.left() + 1, a.top(), a.left() + 1, a.bottom()); break;
        case 11: p.setPen(sh); p.drawLine(a.right() - 1, a.top(), a.right() - 1, a.bottom()); p.setPen(hi); p.drawLine(a.topRight(), a.bottomRight()); break;
        default: break;
        }
    }
    void background(QPainter &p, const QRect &r)
    {
        if (style == 6 || style == 7) {
            QLinearGradient g(r.topLeft(), style == 6 ? QPointF(r.right(), r.top()) : QPointF(r.left(), r.bottom()));
            g.setColorAt(0, qcolor(c->back)); g.setColorAt(1, qcolor(gradient));
            p.fillRect(r, g);
        } else if (backstyle == 1) p.fillRect(r, qcolor(c->back));
        if (bgpic.isNull()) return;
        QImage im = bgpic;
        if (im.format() != QImage::Format_ARGB32) im = im.convertToFormat(QImage::Format_ARGB32);
        {                                       /* MaskColor: those pixels are transparent */
            QColor m = qcolor(maskcolor);
            QRgb mk = m.rgb() & 0xFFFFFF;
            for (int y = 0; y < im.height(); y++) {
                QRgb *l = (QRgb *)im.scanLine(y);
                for (int x = 0; x < im.width(); x++) if ((l[x] & 0xFFFFFF) == mk) l[x] = 0;
            }
        }
        if (picalign == 10) { p.drawImage(r, im); return; }
        if (picalign == 9) { p.drawTiledPixmap(r, QPixmap::fromImage(im)); return; }
        int a = picalign < 0 || picalign > 8 ? 4 : picalign;
        int x = a % 3 == 0 ? r.left() : a % 3 == 1 ? r.left() + (r.width() - im.width()) / 2 : r.right() + 1 - im.width();
        int y = a / 3 == 0 ? r.top() : a / 3 == 1 ? r.top() + (r.height() - im.height()) / 2 : r.bottom() + 1 - im.height();
        p.drawImage(x, y, im);
    }
    void caption(QPainter &p, const QRect &cr, const QColor &tc, bool bold)
    {
        bool en = c->enabled && w->isEnabled();
        QFont f = qfont(c->font);
        if (bold) f.setBold(true);
        p.setFont(f);
        int x = cr.left() + 2;
        if (showcheck) {
            QStyleOptionButton ob;
            ob.initFrom(w);
            ob.rect = check_rect();
            ob.state = QStyle::State_None;
            if (en) ob.state |= QStyle::State_Enabled;
            ob.state |= checked ? QStyle::State_On : QStyle::State_Off;
            if (checkdown) ob.state |= QStyle::State_Sunken;
            w->style()->drawPrimitive(QStyle::PE_IndicatorCheckBox, &ob, &p, w);
            x = ob.rect.right() + 4;
        }
        QString t = c->caption;
        int fl = Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine | (mnemonic_on ? Qt::TextShowMnemonic : 0);
        if (!mnemonic_on) t.replace("&&", "&");
        QRect tr(x, cr.top(), cr.right() - x + 1, cr.height());
        if (!en) { p.setPen(qcolor(highlight)); p.drawText(tr.translated(1, 1), fl, t); p.setPen(qcolor(shadow)); }
        else p.setPen(tc);
        p.drawText(tr, fl, t);
    }
    static QColor mix(const QColor &a, const QColor &b, double t)
    {
        return QColor((int)(a.red() * (1 - t) + b.red() * t), (int)(a.green() * (1 - t) + b.green() * t),
                      (int)(a.blue() * (1 - t) + b.blue() * t));
    }
    void band(QPainter &p, const QRect &r, bool roundtop_only)   /* the light band of the themed styles */
    {
        QColor th = qcolor(themecolor), wh(255, 255, 255);
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        g.setColorAt(0, mix(th, wh, 0.88)); g.setColorAt(0.5, mix(th, wh, 0.75)); g.setColorAt(1, mix(th, wh, 0.62));
        p.setRenderHint(QPainter::Antialiasing, true);
        QPainterPath path;
        QRectF rf = QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5);
        if (roundtop_only) {
            path.moveTo(rf.bottomLeft()); path.lineTo(rf.left(), rf.top() + 3); path.quadTo(rf.topLeft(), QPointF(rf.left() + 3, rf.top()));
            path.lineTo(rf.right() - 3, rf.top()); path.quadTo(rf.topRight(), QPointF(rf.right(), rf.top() + 3)); path.lineTo(rf.bottomRight());
        } else path.addRoundedRect(rf, 3, 3);
        p.fillPath(path, g);
        p.setPen(mix(th, wh, 0.45)); p.drawPath(path);
        p.setRenderHint(QPainter::Antialiasing, false);
    }
    void paint(QPainter &p)
    {
        QRect r = w->rect();
        p.setFont(qfont(c->font));
        QFontMetrics fm(qfont(c->font));
        QColor fore = qcolor(c->fore), hi = qcolor(highlight), sh = qcolor(shadow);
        if (style == 6 || style == 7) {         /* from BackColorGradient (top / left) to BackColor */
            QLinearGradient g(r.topLeft(), style == 6 ? QPointF(r.right(), r.top()) : QPointF(r.left(), r.bottom()));
            g.setColorAt(0, qcolor(gradient)); g.setColorAt(1, qcolor(c->back));
            p.fillRect(r, g);
            if (!bgpic.isNull()) { int bs = backstyle; backstyle = 0; background(p, r); backstyle = bs; }
        } else background(p, r);
        int hh = fm.height() + 4;
        switch (style) {
        case 1: {                               /* the frame of a group: the caption over its top line */
            QRect cr = caption_rect();
            bool cap = !c->caption.isEmpty() || showcheck;
            int top = cap ? fm.height() / 2 : 0;
            QRect b(r.left(), r.top() + top, r.width(), r.height() - top);
            if (appearance == 0) { p.setPen(qcolor(shadowdk)); p.drawRect(b.adjusted(0, 0, -1, -1)); }
            else if (visual) {
                p.setRenderHint(QPainter::Antialiasing, true);
                p.setPen(mix(sh, QColor(255, 255, 255), 0.45)); p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(QRectF(b).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
                p.setRenderHint(QPainter::Antialiasing, false);
            } else edge(p, b, 7);
            if (cap) {
                p.fillRect(cr.adjusted(-2, 0, 2, 0), qcolor(c->back));
                caption(p, cr, fore, false);
            }
            break;
        }
        case 2: {                               /* a header: the caption, then a line to the right */
            QRect cr = caption_rect(); cr.moveTop(0);
            caption(p, cr, fore, false);
            int y = cr.center().y();
            int x0 = alignment == 0 ? cr.right() + 2 : 0, x1 = alignment == 1 ? cr.left() - 2 : r.right();
            p.setPen(sh); p.drawLine(x0, y, x1, y);
            p.setPen(hi); p.drawLine(x0, y + 1, x1, y + 1);
            break;
        }
        case 3: {                               /* a themed header: a light band of ThemeColor */
            QRect hb(r.left(), r.top(), r.width(), hh);
            band(p, hb, false);
            QRect cr = caption_rect(); cr.moveTop(hb.top() + (hh - cr.height()) / 2);
            caption(p, cr, fore, false);
            break;
        }
        case 4: case 5: {                       /* a tab with the caption over a panel */
            QRect cr = caption_rect();
            QRect tab(cr.left() - 6, r.top(), cr.width() + 12, hh + 2);
            QRect body(r.left(), tab.bottom(), r.width(), r.height() - tab.bottom());
            if (style == 5) {
                QColor th = qcolor(themecolor), wh(255, 255, 255);
                p.setRenderHint(QPainter::Antialiasing, true);
                p.setPen(mix(th, wh, 0.45)); p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(QRectF(body).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
                p.setRenderHint(QPainter::Antialiasing, false);
                band(p, tab.adjusted(0, 0, 0, 1), true);
            } else {
                edge(p, body, 3);
                p.fillRect(tab.adjusted(0, 0, 0, 1), qcolor(c->back));
                p.setPen(hi); p.drawLine(tab.left(), tab.bottom(), tab.left(), tab.top()); p.drawLine(tab.left(), tab.top(), tab.right() - 1, tab.top());
                p.setPen(qcolor(shadowdk)); p.drawLine(tab.right(), tab.top() + 1, tab.right(), tab.bottom());
                p.setPen(sh); p.drawLine(tab.right() - 1, tab.top() + 1, tab.right() - 1, tab.bottom());
            }
            cr.moveTop(tab.top() + (tab.height() - cr.height()) / 2 + 1);
            caption(p, cr, fore, false);
            break;
        }
        case 8: {                               /* inner wedge: the caption on a light patch with a slanted end */
            QRect cr = caption_rect(); cr.moveTop(1);
            int xe = cr.right() + 4;
            QPolygon wedge;
            wedge << QPoint(r.left(), r.top()) << QPoint(xe + hh / 2, r.top()) << QPoint(xe, r.top() + hh) << QPoint(r.left(), r.top() + hh);
            p.setPen(Qt::NoPen); p.setBrush(hi); p.drawPolygon(wedge);
            p.setPen(sh); p.drawLine(xe, r.top() + hh, xe + hh / 2, r.top());
            caption(p, cr, fore, false);
            break;
        }
        default:                                /* none and the gradients: only the border */
            edge(p, r, border);
            break;
        }
    }

    /* ------------------------------------------------------------ the members */
    vbvar member(const std::string &n, vb_i32 kind_, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind_;
        Ctl *x = c;
        auto num = [&](int *p, int lo, int hi) -> vbvar {
            if (!set) return vb_v_l(*p);
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (v < lo || v > hi) { vb_raise(380); return vb_v_empty(); }
            *p = (int)v;
            mnemonic();
            if (w) w->update();
            return vb_v_empty();
        };
        auto flag = [&](bool *p) -> vbvar {
            if (!set) return vbool(*p);
            bool v = vb_v2bool(val) != 0;
            if (vb_errpend) return vb_v_empty();
            *p = v;
            mnemonic();
            children_state();
            if (w) w->update();
            return vb_v_empty();
        };
        auto colour = [&](long *p) -> vbvar {
            if (!set) return vb_v_l((vb_i32)*p);
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            *p = v;
            if (w) w->update();
            return vb_v_empty();
        };
        if (n == "caption") {
            if (!set) return vstr(x->caption);
            QString s = qs(vb_v2s(val));
            if (vb_errpend) return vb_v_empty();
            x->caption = s;
            mnemonic();
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "style") return num(&style, 0, 8);
        if (n == "alignment") return num(&alignment, 0, 2);
        if (n == "borderstyle") return num(&border, 0, 11);
        if (n == "appearance") return num(&appearance, 0, 1);
        if (n == "backstyle") return num(&backstyle, 0, 1);
        if (n == "backgroundpicturealignment") return num(&picalign, 0, 10);
        if (n == "showcheckbox") return flag(&showcheck);
        if (n == "checked") {
            if (!set) return vbool(checked);
            bool v = vb_v2bool(val) != 0;
            if (vb_errpend) return vb_v_empty();
            if (v != checked) {                 /* AfterCheck, not Check (that one is the user's click) */
                checked = v; children_state(); if (w) w->update();
                vbvar b = vbool(checked);
                fire_ctl(x, "aftercheck", 1, &b);
            }
            return vb_v_empty();
        }
        if (n == "autochildmanagement") return flag(&autochild);
        if (n == "usemnemonic") return flag(&mnemonic_on);
        if (n == "usevisualstyles") return flag(&visual);
        if (n == "righttoleft") return flag(&rtl);
        if (n == "backcolorgradient") return colour(&gradient);
        if (n == "maskcolor") return colour(&maskcolor);
        if (n == "themecolor") return colour(&themecolor);
        if (n == "highlightcolor") return colour(&highlight);
        if (n == "highlightdkcolor") return colour(&highlightdk);
        if (n == "shadowcolor") return colour(&shadow);
        if (n == "shadowdkcolor") return colour(&shadowdk);
        if (n == "backgroundpicture") {
            if (!set) return retobj(new_pic(bgpic, bgpic.isNull() ? 0 : 1));
            const QImage *im = image_of_value(val);
            bgpic = im ? *im : QImage();
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "enabled" && set) {            /* the controls in it follow (AutoChildManagement) */
            *found = 0;
            if (w) QTimer::singleShot(0, w, [pw = QPointer<FramePlusW>(w)]() { if (pw && pw->o) { pw->o->children_state(); pw->update(); } });
            return vb_v_empty();
        }
        if (n == "invokeevent") {
            long e = argc > 0 ? vb_v2l(argv[0]) : 0;
            if (vb_errpend) return vb_v_empty();
            if (e == 0) fire_ctl(x, "click");
            else if (e == 1) fire_ctl(x, "contextclick");
            else if (e == 2) fire_ctl(x, "dblclick");
            else if (e == 7) resized();
            /* (another number: nothing, no error - DEV-INNOVA) */
            return vb_v_empty();
        }
        if (n == "refresh") { if (w) w->update(); return vb_v_empty(); }
        if (n == "about") return vb_v_empty();
        if (n == "hdc") return vb_v_l(0);
        *found = 0;
        return vb_v_empty();
    }
};

void FramePlusW::paintEvent(QPaintEvent *)
{
    if (!o || !o->c) return;
    QPainter p(this);
    o->paint(p);
}
void FramePlusW::mousePressEvent(QMouseEvent *e)
{
    if (o && o->c && e->button() == Qt::LeftButton && o->check_rect().adjusted(-2, -2, 2, 2).contains(ev_pos(e).toPoint())) {
        o->checkdown = true;
        update();
    }
    QWidget::mousePressEvent(e);
}
void FramePlusW::mouseReleaseEvent(QMouseEvent *e)
{
    QPointer<FramePlusW> me(this);
    if (o && o->c && e->button() == Qt::LeftButton && o->checkdown) {
        o->checkdown = false;
        update();
        if (o->check_rect().adjusted(-2, -2, 2, 2).contains(ev_pos(e).toPoint())) o->toggle();
    } else if (o && o->c && e->button() == Qt::RightButton && rect().contains(ev_pos(e).toPoint())) {
        fire_ctl(o->c, "contextclick");
    }
    if (me) QWidget::mouseReleaseEvent(e);
}

static Ocx *new_frameplus() { return new OcxFramePlus; }
