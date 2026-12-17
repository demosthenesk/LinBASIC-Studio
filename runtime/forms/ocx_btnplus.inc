/* ocx_btnplus.inc - Innovasys ButtonPlus 1.2 (BtnPlus1.ocx, library ButtonPlusCtl; MR on Discord 15/12/2026) written
 * again on Qt: the control of Linux and of 64-bit Windows, where the 32-bit .ocx cannot be loaded. A 32-bit program of
 * Windows has the .ocx itself, as VB6 (cgen.is_ax; LBVC_NATIVE_OCX=1 takes this one there too). Included by ocx.inc.
 *
 * The members of its type library (_ButtonPlus, _DropDownItems, _DropDownItem, the events of __ButtonPlus):
 *   Caption, Picture (UseMaskColor, MaskColor), CaptionAlignment / PictureAlignment (0..8: top/middle/bottom x
 *   left/center/right; the caption takes the room the picture leaves), Alignment (the lines of the caption: left,
 *   right, center), WordWrap, Style (0 standard, 2 drop down, 3 drop down to the right, 4 split), BorderStyle (0 none,
 *   1 standard, 2 flat, 3 heavy, 4 light, 5 themed: ThemeColor), Appearance, BackStyle, FocusStyle (0 none, 1 the
 *   control, 2 the caption, 3 the picture), HotEffects, HotImageEffects, UseVisualStyles, Value (True: Click),
 *   Pressed (stays down), the colours (BackColor, ForeColor, HighlightColor, HighlightDkColor, ShadowColor,
 *   ShadowDkColor), DropDownItems (Add Key, Caption, Enabled, Visible, Checked, Default, Tag, Before, After; Item,
 *   Count, Remove, Clear, Exists, ItemIndex, Move, Clone), ShowDropdown, Refresh, About.
 *   Default and Cancel of its Extender (Enter / Esc). Events: Click, ContextClick, MouseEnter, MouseExit,
 *   Dropdown(CancelDefault), DropdownItemClick(Item); MouseDown/Move/Up and the keys come from the forms runtime.
 *   The look follows the demonstration of the .ocx on Windows 7 (VB-TESTS/DEV-BTN, BtnPlusDemo.exe): classic
 *   3D buttons when UseVisualStyles is False, the push button of the style when True, a light glass for Themed; the
 *   menu of a drop down button under it (to its right: Style 3), Checked items with a tick, the Default one bold.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

struct OcxButtonPlus;
class BtnPlusW : public QWidget {
public:
    OcxButtonPlus *o = nullptr;
    explicit BtnPlusW(QWidget *parent) : QWidget(parent) { setMouseTracking(true); }
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent *e) override;
#else
    void enterEvent(QEvent *e) override;
#endif
    void leaveEvent(QEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    void focusInEvent(QFocusEvent *e) override { QWidget::focusInEvent(e); update(); }
    void focusOutEvent(QFocusEvent *e) override;
};

struct DDItem : OcxItem {
    QString caption;
    bool enabled = true, visible = true, checked = false, deflt = false;
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override;
};

struct OcxButtonPlus : Ocx {
    QPointer<BtnPlusW> w;
    QPointer<QShortcut> mnemo;
    OcxList items;
    int style = 0, border = 1, appearance = 1, backstyle = 1, focusstyle = 1, alignment = 2, capalign = 4, picalign = 3;
    bool wordwrap = true, hot = false, hotimage = false, visual = true, usemask = false, pressed = false;
    long highlight = 0x80000014L, highlightdk = 0x80000016L, shadow = 0x80000010L, shadowdk = 0x80000015L;
    long themecolor = 0xFFDFA6L, maskcolor = 0xC0C0C0L;
    QImage pic;
    bool down = false, inside = true, keydown = false, over = false, menuopen = false, splitdown = false;
    ~OcxButtonPlus() override { if (w) w->o = nullptr; }
    bool focusable() override { return true; }
    bool default_cancel() override { return true; }
    void press() override { click(); }
    QWidget *make(QWidget *parent) override
    {
        w = new BtnPlusW(parent);
        w->o = this;
        w->setFocusPolicy(Qt::StrongFocus);
        return w;
    }
    void load(const char *const *p) override
    {
        style = (int)propn(p, "Style", 0);
        border = (int)propn(p, "BorderStyle", 1);
        appearance = (int)propn(p, "Appearance", 1);
        backstyle = (int)propn(p, "BackStyle", 1);
        focusstyle = (int)propn(p, "FocusStyle", 1);
        alignment = (int)propn(p, "Alignment", 2);
        capalign = (int)propn(p, "CaptionAlignment", 4);
        picalign = (int)propn(p, "PictureAlignment", 3);
        wordwrap = propn(p, "WordWrap", -1) != 0;
        hot = propn(p, "HotEffects", 0) != 0;
        hotimage = propn(p, "HotImageEffects", 0) != 0;
        visual = propn(p, "UseVisualStyles", -1) != 0;
        usemask = propn(p, "UseMaskColor", 0) != 0;
        pressed = propn(p, "Pressed", 0) != 0;
        highlight = propc(p, "HighlightColor", highlight); highlightdk = propc(p, "HighlightDkColor", highlightdk);
        shadow = propc(p, "ShadowColor", shadow); shadowdk = propc(p, "ShadowDkColor", shadowdk);
        themecolor = propc(p, "ThemeColor", themecolor); maskcolor = propc(p, "MaskColor", maskcolor);
        pic = frx_image(p, "Picture");
        QString cap;                            /* no Caption in the .frm: its name, as the control gives itself
                                                   (VB6 oracle: a ButtonPlus of MR, Discord 2026-12-17) */
        if (!prop(p, "Caption", &cap) && c->caption.isEmpty()) c->caption = c->name;
        mnemonic();
        if (w) { w->setAttribute(Qt::WA_OpaquePaintEvent, backstyle == 1 && border != 5); w->update(); }
    }
    void shown() override { mnemonic(); }

    /* ------------------------------------------------------------ the behaviour */
    bool is_default() const
    {
        auto it = c->misc.find("default");
        return it != c->misc.end() ? it->second != 0 : (c->def && propn(c->def->props, "Default", 0) != 0);
    }
    void mnemonic()                             /* Alt + the letter after & clicks it */
    {
        if (!w) return;
        if (mnemo) { delete mnemo.data(); mnemo = nullptr; }
        QKeySequence k = QKeySequence::mnemonic(c->caption);
        if (k.isEmpty()) return;
        mnemo = new QShortcut(k, w->window());
        QPointer<BtnPlusW> pw(w);
        QObject::connect(mnemo.data(), &QShortcut::activated, w, [pw]() {
            if (!pw || !pw->o || !pw->o->c || !pw->o->c->enabled || !pw->isVisible()) return;
            pw->setFocus(Qt::ShortcutFocusReason);
            OcxButtonPlus *b = pw->o;
            if (b->style == 2 || b->style == 3) b->dropdown(); else b->click();
        });
    }
    void click() { if (c && c->enabled) fire_ctl(c, "click"); }
    bool arrow_at(QPoint p) const { return style == 4 && w && p.x() >= w->width() - 16; }
    void dropdown()                             /* the Dropdown event, then the menu of its items */
    {
        if (!c || !c->enabled || !w) return;
        Ctl *x = c;
        vbobj self = x->self;
        vb_oaddref(self);
        vbvar cancel = vb_v_bool(0);
        fire_ctl(x, "dropdown", 1, &cancel);
        bool stop = vb_errpend || vb_v2bool(cancel) != 0 || !C(self) || !C(self)->form || !w;
        vb_orelease(self);
        if (stop) return;
        std::vector<DDItem *> shown;
        for (OcxItem *it : items.items) if (((DDItem *)it)->visible) shown.push_back((DDItem *)it);
        if (shown.empty()) return;
        QMenu m(w);
        std::map<QAction *, DDItem *> of;
        for (DDItem *d : shown) {
            QString t = d->caption;
            QAction *a = t == "-" ? m.addSeparator() : m.addAction(t);
            a->setEnabled(d->enabled);
            if (d->checked) { a->setCheckable(true); a->setChecked(true); }
            if (d->deflt) { QFont f = a->font(); f.setBold(true); a->setFont(f); }
            of[a] = d;
        }
        menuopen = true; w->update();
        QPoint at = style == 3 ? w->mapToGlobal(QPoint(w->width(), 0)) : w->mapToGlobal(QPoint(0, w->height()));
        QPointer<BtnPlusW> pw(w);
        QAction *chosen = m.exec(at);
        if (!pw) return;
        menuopen = false; down = false; splitdown = false; w->update();
        auto f = of.find(chosen);
        if (chosen && f != of.end() && f->second->list == &items) {
            vbvar a = vb_v_obj(f->second->obj);
            fire_ctl(c, "dropdownitemclick", 1, &a);
        }
    }

    /* ------------------------------------------------------------ the drawing */
    static QColor mix(const QColor &a, const QColor &b, double t)
    {
        return QColor((int)(a.red() + (b.red() - a.red()) * t), (int)(a.green() + (b.green() - a.green()) * t), (int)(a.blue() + (b.blue() - a.blue()) * t));
    }
    static void edge(QPainter &p, QRect r, const QColor &tl, const QColor &br)
    {
        p.setPen(tl); p.drawLine(r.topLeft(), r.topRight() - QPoint(1, 0)); p.drawLine(r.topLeft(), r.bottomLeft() - QPoint(0, 1));
        p.setPen(br); p.drawLine(r.bottomLeft(), r.bottomRight()); p.drawLine(r.topRight(), r.bottomRight());
    }
    static QRect place(QSize s, const QRect &in, int al)     /* AlignmentEx: 0..8 = row * 3 + column */
    {
        al = std::max(0, std::min(8, al));
        int col = al % 3, row = al / 3;
        int x = col == 0 ? in.left() : col == 2 ? in.right() + 1 - s.width() : in.left() + (in.width() - s.width()) / 2;
        int y = row == 0 ? in.top() : row == 2 ? in.bottom() + 1 - s.height() : in.top() + (in.height() - s.height()) / 2;
        return QRect(QPoint(x, y), s);
    }
    QImage picture_shown(bool en, bool hov) const
    {
        QImage im = pic.convertToFormat(QImage::Format_ARGB32);
        if (usemask) {
            QRgb mk = qcolor(maskcolor).rgb() & 0xFFFFFF;
            for (int y = 0; y < im.height(); y++) { QRgb *l = (QRgb *)im.scanLine(y); for (int x = 0; x < im.width(); x++) if ((l[x] & 0xFFFFFF) == mk) l[x] = 0; }
        }
        if (!en || (hotimage && !hov)) {           /* disabled: grey; HotImageEffects: grey until the mouse is on it */
            for (int y = 0; y < im.height(); y++) {
                QRgb *l = (QRgb *)im.scanLine(y);
                for (int x = 0; x < im.width(); x++) {
                    int g = qGray(l[x]);
                    if (!en) g = 128 + g / 2;
                    l[x] = qRgba(g, g, g, qAlpha(l[x]));
                }
            }
        }
        return im;
    }
    void paint(QPainter &p)
    {
        QRect r = w->rect();
        bool en = w->isEnabled() && c->enabled;
        bool hov = over && en;
        bool sunk = (down && inside && !splitdown) || keydown || (menuopen && !splitdown) || pressed;
        bool focus = w->hasFocus();
        bool dflt = is_default() || (focus && style == 0);
        QColor face = qcolor(c->back), hi = qcolor(highlight), hidk = qcolor(highlightdk), sh = qcolor(shadow), shdk = qcolor(shadowdk);
        p.setFont(qfont(c->font));
        QRect in = r;
        bool native = visual && (border == 1 || border == 3) && appearance != 0;
        if (native) {
            QStyleOptionButton ob;
            ob.initFrom(w);
            ob.rect = r;
            ob.state = QStyle::State_None;
            if (en) ob.state |= QStyle::State_Enabled;
            ob.state |= sunk ? QStyle::State_Sunken : QStyle::State_Raised;
            if (pressed) ob.state |= QStyle::State_On;
            if (hov) ob.state |= QStyle::State_MouseOver;
            if (focus) ob.state |= QStyle::State_HasFocus;
            if (dflt) ob.features |= QStyleOptionButton::DefaultButton;
            if (backstyle == 1) p.fillRect(r, face);
            w->style()->drawControl(QStyle::CE_PushButtonBevel, &ob, &p, w);
            in = w->style()->subElementRect(QStyle::SE_PushButtonContents, &ob, w);
        } else {
            if (backstyle == 1 && border != 5) p.fillRect(r, pressed && !down ? mix(face, hi, 0.5) : face);
            int b = border;
            if (hot && hov && !sunk && (b == 0 || b == 2)) b = 4;   /* HotEffects: a flat button rises under the mouse */
            if (appearance == 0 && (b == 1 || b == 3)) b = 2;
            switch (b) {
            case 0: break;
            case 2:                             /* flat */
                p.setPen(sunk ? shdk : sh); p.drawRect(r.adjusted(0, 0, -1, -1)); in.adjust(1, 1, -1, -1);
                break;
            case 4:                             /* light: one line of bevel */
                edge(p, r, sunk ? sh : hi, sunk ? hi : sh); in.adjust(1, 1, -1, -1);
                break;
            case 5: {                           /* themed: a light glass of ThemeColor */
                QColor base = qcolor(themecolor);
                if (!en) base = mix(face, base, 0.25);
                else if (sunk) base = base.darker(115);
                else if (hov && hot) base = mix(base, Qt::white, 0.25);
                p.setRenderHint(QPainter::Antialiasing, true);
                QRectF rf = QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5);
                QLinearGradient g(rf.topLeft(), rf.bottomLeft());
                g.setColorAt(0, mix(base, Qt::white, 0.45)); g.setColorAt(0.45, mix(base, Qt::white, 0.2));
                g.setColorAt(0.5, base); g.setColorAt(1, mix(base, Qt::white, 0.35));
                p.setPen(QPen(mix(base, QColor(40, 90, 200), en ? 0.35 : 0.15), 1));
                p.setBrush(g);
                p.drawRoundedRect(rf, 3, 3);
                p.setBrush(Qt::NoBrush);
                p.setRenderHint(QPainter::Antialiasing, false);
                in.adjust(2, 2, -2, -2);
                break;
            }
            default: {                          /* standard / heavy: the 3D button of Windows */
                if (sunk && !pressed) {
                    p.setPen(shdk); p.drawRect(r.adjusted(0, 0, -1, -1));
                    p.setPen(sh); p.drawRect(r.adjusted(1, 1, -2, -2));
                } else {
                    QRect e = r;
                    if (dflt || b == 3) { p.setPen(shdk); p.drawRect(e.adjusted(0, 0, -1, -1)); e.adjust(1, 1, -1, -1); }
                    if (pressed) { edge(p, e, shdk, hi); edge(p, e.adjusted(1, 1, -1, -1), sh, hidk); }
                    else { edge(p, e, hi, shdk); edge(p, e.adjusted(1, 1, -1, -1), hidk, sh); }
                }
                in.adjust(3, 3, -3, -3);
                break;
            }
            }
        }
        if (sunk && !native) in.translate(1, 1);
        QRect inner = in;
        /* the drop down arrow */
        if (style >= 2 && style <= 4) {
            QRect ar(in.right() - 9, in.top(), 9, in.height());
            if (style == 4) {
                int sx = r.width() - 16;
                p.setPen(sh); p.drawLine(sx, in.top() + 1, sx, in.bottom() - 1); p.setPen(hi); p.drawLine(sx + 1, in.top() + 1, sx + 1, in.bottom() - 1);
                ar = QRect(sx + 2, in.top(), r.width() - sx - 5, in.height());
                if (splitdown) ar.translate(1, 1);
            }
            QColor ac = en ? qcolor(c->fore) : sh;
            p.setPen(Qt::NoPen); p.setBrush(ac);
            QPoint m = ar.center();
            QPolygon tri;
            if (style == 3) tri << QPoint(m.x() - 1, m.y() - 4) << QPoint(m.x() + 3, m.y()) << QPoint(m.x() - 1, m.y() + 4);
            else tri << QPoint(m.x() - 3, m.y() - 1) << QPoint(m.x() + 3, m.y() - 1) << QPoint(m.x(), m.y() + 2);
            p.drawPolygon(tri);
            p.setBrush(Qt::NoBrush);
            in.setRight(style == 4 ? r.width() - 19 : ar.left() - 2);
        }
        /* the picture and the caption */
        QRect body = in.adjusted(2, 1, -2, -1);
        QRect pr, cr = body;
        if (!pic.isNull()) {
            QImage im = picture_shown(en, hov);
            pr = place(im.size(), body, picalign);
            p.drawImage(pr.topLeft(), im);
            int col = picalign % 3, row = picalign / 3;
            if (col == 0) cr.setLeft(pr.right() + 4);
            else if (col == 2) cr.setRight(pr.left() - 4);
            else if (row == 0) cr.setTop(pr.bottom() + 2);
            else if (row == 2) cr.setBottom(pr.top() - 2);
        }
        QRect tr;
        if (!c->caption.isEmpty() && cr.width() > 0) {
            int la = alignment == 0 ? Qt::AlignLeft : alignment == 1 ? Qt::AlignRight : Qt::AlignHCenter;
            int fl = Qt::TextShowMnemonic | (wordwrap ? Qt::TextWordWrap : Qt::TextSingleLine);
            QFontMetrics fm(p.font());
            QRect br = fm.boundingRect(QRect(0, 0, cr.width(), 100000), fl | la, c->caption);
            tr = place(QSize(std::min(br.width(), cr.width()), std::min(br.height(), std::max(cr.height(), fm.height()))), cr, capalign);
            QColor tc = qcolor(c->fore);
            if (border == 5 && !native && qGray(tc.rgb()) > 128 && qGray(qcolor(themecolor).rgb()) > 128) tc = QColor(0, 0, 0);   /* (a light glass, a dark theme) */
            if (!en) { p.setPen(hi); p.drawText(tr.translated(1, 1), fl | la, c->caption); p.setPen(sh); }
            else p.setPen(tc);
            p.drawText(tr, fl | la, c->caption);
        }
        /* the focus */
        if (focus && focusstyle && !native) {
            QRect fr = focusstyle == 2 && !tr.isNull() ? tr.adjusted(-2, -1, 2, 1) : focusstyle == 3 && !pr.isNull() ? pr.adjusted(-2, -2, 2, 2) : in.adjusted(0, 0, -1, -1);
            if (focusstyle == 1) fr = (border == 5 ? r.adjusted(3, 3, -4, -4) : inner.adjusted(-1, -1, 0, 0));
            QPen pen(qcolor(c->fore), 1, Qt::DotLine);
            p.setPen(pen); p.drawRect(fr);
        }
    }

    /* ------------------------------------------------------------ the members */
    vbvar member(const std::string &n, vb_i32 kind_, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind_; (void)argc; (void)argv;
        Ctl *x = c;
        auto num = [&](int *p, int lo, int hi) -> vbvar {
            if (!set) return vb_v_l(*p);
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (v < lo || v > hi) { vb_raise(380); return vb_v_empty(); }
            *p = (int)v;
            if (w) { w->setAttribute(Qt::WA_OpaquePaintEvent, backstyle == 1 && border != 5); w->update(); }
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
            x->caption = qs(vb_v2s(val));
            mnemonic();
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "value") {
            if (!set) return vbool(false);
            bool v = vb_v2bool(val) != 0;
            if (vb_errpend) return vb_v_empty();
            if (v) click();
            return vb_v_empty();
        }
        if (n == "pressed") return flag(&pressed);
        if (n == "style") {
            if (!set) return vb_v_l(style);
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (v < 0 || v > 4 || v == 1) { vb_raise(380); return vb_v_empty(); }
            style = (int)v; if (w) w->update();
            return vb_v_empty();
        }
        if (n == "borderstyle") return num(&border, 0, 5);
        if (n == "appearance") return num(&appearance, 0, 1);
        if (n == "backstyle") return num(&backstyle, 0, 1);
        if (n == "focusstyle") return num(&focusstyle, 0, 3);
        if (n == "alignment") return num(&alignment, 0, 2);
        if (n == "captionalignment") return num(&capalign, 0, 8);
        if (n == "picturealignment") return num(&picalign, 0, 8);
        if (n == "wordwrap") return flag(&wordwrap);
        if (n == "hoteffects") return flag(&hot);
        if (n == "hotimageeffects") return flag(&hotimage);
        if (n == "usevisualstyles") return flag(&visual);
        if (n == "usemaskcolor") return flag(&usemask);
        if (n == "maskcolor") return colour(&maskcolor);
        if (n == "themecolor") return colour(&themecolor);
        if (n == "highlightcolor") return colour(&highlight);
        if (n == "highlightdkcolor") return colour(&highlightdk);
        if (n == "shadowcolor") return colour(&shadow);
        if (n == "shadowdkcolor") return colour(&shadowdk);
        if (n == "picture") {
            if (!set) return retobj(new_pic(pic, pic.isNull() ? 0 : 1));
            const QImage *im = image_of_value(val);
            pic = im ? *im : QImage();
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "dropdownitems") { if (set) { vb_raise(383); return vb_v_empty(); } return list_ret(items, argc, argv); }
        if (n == "showdropdown") { if (style >= 2) dropdown(); return vb_v_empty(); }
        if (n == "refresh") { if (w) w->update(); return vb_v_empty(); }
        if (n == "about" || n == "oledrag") return vb_v_empty();
        if (n == "hdc") return vb_v_l(0);
        *found = 0;
        return vb_v_empty();
    }
};

vbvar DDItem::member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind;
    auto flag = [&](bool *p) -> vbvar {
        if (!set) return vbool(*p);
        *p = vb_v2bool(val) != 0;
        return vb_v_empty();
    };
    if (n == "caption") { if (!set) return vstr(caption); caption = qs(vb_v2s(val)); return vb_v_empty(); }
    if (n == "enabled") return flag(&enabled);
    if (n == "visible") return flag(&visible);
    if (n == "checked") return flag(&checked);
    if (n == "default") {
        if (!set) return vbool(deflt);
        deflt = vb_v2bool(val) != 0;
        if (deflt && list) for (OcxItem *o : list->items) if (o != this) ((DDItem *)o)->deflt = false;   /* one Default item */
        return vb_v_empty();
    }
    if (n == "parent") { if (!list) { ocx_error(35605); return vb_v_empty(); } return retobj(list->object()); }
    if (n == "object") { if (!list || !list->owner) return vb_v_empty(); return retobj(list->owner->c->self); }
    if (n == "remove") { if (list) { int i = list->index_of(this); if (i >= 0) list->remove(i); } return vb_v_empty(); }
    if (n == "move") {
        if (!list) return vb_v_empty();
        OcxList *l = list;
        int i = l->index_of(this);
        int to = -1;
        if (given(argc, argv, 0)) { int b = l->find(argv[0]); if (b < 0) return vb_v_empty(); to = b; }
        else if (given(argc, argv, 1)) { int a = l->find(argv[1]); if (a < 0) return vb_v_empty(); to = a + 1; }
        else return vb_v_empty();
        l->items.erase(l->items.begin() + i);
        if (to > i) to--;
        l->items.insert(l->items.begin() + std::max(0, std::min(to, (int)l->items.size())), this);
        return vb_v_empty();
    }
    if (n == "clone") { vb_raise(438); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}

/* DropDownItems.Add(Key, Caption, Enabled, Visible, Checked, Default, Tag, Before, After) */
static OcxItem *dditem_add(OcxButtonPlus *b, vb_i32 argc, vbvar *argv)
{
    OcxList &l = b->items;
    int pos = -1;
    if (given(argc, argv, 7)) { int i = l.find(argv[7]); if (i < 0) return nullptr; pos = i; }
    else if (given(argc, argv, 8)) { int i = l.find(argv[8]); if (i < 0) return nullptr; pos = i + 1; }
    QString key = given(argc, argv, 0) ? arg_s(argc, argv, 0) : QString();
    auto *it = new DDItem;
    it->caption = arg_s(argc, argv, 1);
    if (given(argc, argv, 2)) it->enabled = vb_v2bool(argv[2]) != 0;
    if (given(argc, argv, 3)) it->visible = vb_v2bool(argv[3]) != 0;
    if (given(argc, argv, 4)) it->checked = vb_v2bool(argv[4]) != 0;
    if (given(argc, argv, 5)) it->deflt = vb_v2bool(argv[5]) != 0;
    if (vb_errpend) { delete it; return nullptr; }
    if (!l.insert(it, pos, key)) return nullptr;
    if (given(argc, argv, 6)) vb_vset(&it->tag, argv[6]);
    if (it->deflt) for (OcxItem *o : l.items) if (o != it) ((DDItem *)o)->deflt = false;
    return it;
}

void BtnPlusW::paintEvent(QPaintEvent *)
{
    if (!o || !o->c) return;
    QPainter p(this);
    o->paint(p);
}
void BtnPlusW::mousePressEvent(QMouseEvent *e)
{
    QPointer<BtnPlusW> me(this);
    if (o && o->c && o->c->enabled && e->button() == Qt::LeftButton) {
        QPoint at = ev_pos(e).toPoint();
        if (o->style == 2 || o->style == 3 || o->arrow_at(at)) {
            o->splitdown = o->style == 4;
            o->down = o->style != 4; o->inside = true;
            update();
            QWidget::mousePressEvent(e);        /* (MouseDown of the forms runtime first) */
            if (me && o) { OcxButtonPlus *b = o; QTimer::singleShot(0, this, [b, me]() { if (me && me->o == b) b->dropdown(); }); }
            return;
        }
        o->down = true; o->inside = true; update();
    }
    QWidget::mousePressEvent(e);
}
void BtnPlusW::mouseMoveEvent(QMouseEvent *e)
{
    if (o && o->down && !o->menuopen && (e->buttons() & Qt::LeftButton)) {
        bool in = rect().contains(ev_pos(e).toPoint());
        if (in != o->inside) { o->inside = in; update(); }
    }
    QWidget::mouseMoveEvent(e);
}
void BtnPlusW::mouseReleaseEvent(QMouseEvent *e)
{
    QPointer<BtnPlusW> me(this);
    bool in = rect().contains(ev_pos(e).toPoint());
    if (o && e->button() == Qt::LeftButton) {
        bool was = o->down && o->style != 2 && o->style != 3 && !o->splitdown;
        o->down = false;
        update();
        QWidget::mouseReleaseEvent(e);
        if (me && o && was && in) o->click();
        return;
    }
    if (o && e->button() == Qt::RightButton && in && o->c && o->c->enabled) {
        QWidget::mouseReleaseEvent(e);
        if (me && o && o->c) fire_ctl(o->c, "contextclick");
        return;
    }
    QWidget::mouseReleaseEvent(e);
}
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void BtnPlusW::enterEvent(QEnterEvent *e)
#else
void BtnPlusW::enterEvent(QEvent *e)
#endif
{
    QWidget::enterEvent(e);
    if (!o || !o->c) return;
    o->over = true; update();
    if (o->c->enabled) fire_ctl(o->c, "mouseenter");
}
void BtnPlusW::leaveEvent(QEvent *e)
{
    QWidget::leaveEvent(e);
    if (!o || !o->c) return;
    o->over = false; update();
    if (o->c->enabled) fire_ctl(o->c, "mouseexit");
}
void BtnPlusW::keyPressEvent(QKeyEvent *e)
{
    if (!o || e->isAutoRepeat()) { if (o && e->key() == Qt::Key_Space) return; QWidget::keyPressEvent(e); return; }
    if (e->key() == Qt::Key_Space && !(e->modifiers() & (Qt::ControlModifier | Qt::AltModifier))) {
        o->keydown = true; update();
        return;
    }
    if (o->style >= 2 && (e->key() == Qt::Key_F4 || ((e->modifiers() & Qt::AltModifier) && e->key() == Qt::Key_Down))) { o->dropdown(); return; }
    QWidget::keyPressEvent(e);
}
void BtnPlusW::keyReleaseEvent(QKeyEvent *e)
{
    if (o && e->key() == Qt::Key_Space && !e->isAutoRepeat() && o->keydown) {
        o->keydown = false;
        update();
        if (o->style == 2 || o->style == 3) o->dropdown(); else o->click();   /* at the key up, as a button of Windows */
        return;
    }
    QWidget::keyReleaseEvent(e);
}
void BtnPlusW::focusOutEvent(QFocusEvent *e)
{
    if (o) o->keydown = false;
    QWidget::focusOutEvent(e);
    update();
}

static Ocx *new_buttonplus()
{
    auto *b = new OcxButtonPlus;
    b->items.owner = b;
    b->items.clsname = "DropDownItems"; b->items.itemcls = "DropDownItem"; b->items.itemdef = nullptr;
    b->items.add = [b](vb_i32 argc, vbvar *argv) { return dditem_add(b, argc, argv); };
    b->items.extra = [b](const std::string &n, vb_i32 argc, vbvar *argv, int *found) -> vbvar {
        OcxList &l = b->items;
        *found = 1;
        if (n == "exists") { if (argc < 1) { vb_raise(450); return vb_v_empty(); } return vbool(l.find(argv[0], false) >= 0); }
        if (n == "itemindex") { if (argc < 1) { vb_raise(450); return vb_v_empty(); } int i = l.find(argv[0]); return vb_v_l(i < 0 ? 0 : i + 1); }
        if (n == "move") {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            int i = l.find(argv[0]);
            if (i < 0) return vb_v_empty();
            vbvar a[2] = { argc > 1 ? argv[1] : vb_v_empty(), argc > 2 ? argv[2] : vb_v_empty() };
            int f = 0;
            return l.items[i]->member("move", VBM_METHOD, false, vb_v_empty(), 2, a, &f);
        }
        if (n == "clone") { vb_raise(438); return vb_v_empty(); }
        *found = 0;
        return vb_v_empty();
    };
    return b;
}
