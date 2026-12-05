/* trackbar.inc - msctls_trackbar32 on Linux (part of winapi_ctl.inc): comctl32's trackbar written again, so that
 * the controls that make one with CreateWindowEx (Krool's VBCCR Slider: GitHub issue #5) behave as on Windows -
 *   the geometry: the channel, the thumb and the tics in pixels as TBM_GETCHANNELRECT / TBM_GETTHUMBRECT /
 *     TBM_GETTICPOS give them in Windows 7 (oracle VB-TESTS/DEV-21/vbccr2: a window of 297 x 40, the channel
 *     8,10 - 289,14, the thumb 11 x 22);
 *   the keys (WM_KEYDOWN: TB_LINEUP ... TB_BOTTOM, the position moved; WM_KEYUP: TB_ENDTRACK) and the mouse (a press
 *     on the channel: TB_PAGEUP / TB_PAGEDOWN at once and again while it is held; on the thumb: TB_THUMBTRACK at once
 *     and for each new position; the release: TB_THUMBPOSITION after a drag, then TB_ENDTRACK), sent to the parent as
 *     WM_HSCROLL / WM_VSCROLL in that order (the default procedure does it: a subclass procedure sees the position
 *     already moved when it calls it first, as Krool's MouseDown does);
 *   the tics (TBS_AUTOTICKS every TBM_SETTICFREQ, TBM_SETTIC), the selection range, the thumb length, TBS_NOTHUMB,
 *     the tooltip of the position (TBS_TOOLTIPS), the buddy windows;
 * drawn in the classic look of Windows (a program of VB6 without a manifest) with the colours of the palette.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

class TrackBar : public QWidget {
public:
    SysWnd *s;
    int lo = 0, hi = 100, pos = 0, line = 1, page = 20, freq = 1, sello = 0, selhi = 0, tlen = 21;
    std::vector<int> custom;                    /* TBM_SETTIC */
    std::vector<int> tics;                      /* the inner tics, as TBM_GETTIC / GETTICPOS see them */
    bool ticsdirty = false;                     /* (TBM_SETTICFREQ: comctl32 makes them again when it paints) */
    std::vector<vb_i32> ptics;                  /* TBM_GETPTICS */
    int drag = 0;                               /* 1: the thumb is dragged; 2: pages while the button is held */
    int grab = 0;                               /* where the thumb was taken (from its left / top) */
    int pagecode = 0;
    QPoint pagept;
    bool grabbed = false;
    QTimer rep;
    vb_i32 tooltips = 0, buddy[2] = { 0, 0 };
    int tipside = 0;

    TrackBar(SysWnd *sw, QWidget *parent) : QWidget(parent), s(sw)
    {
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);
        rep.setSingleShot(false);
        QObject::connect(&rep, &QTimer::timeout, this, [this]() { page_again(); });
        retics();
    }
    int st() const { return s ? s->style : 0; }
    bool vert() const { return st() & 2; }
    int range() const { return hi - lo; }
    /* ---------------------------------------------------------------- geometry */
    bool tlen_set = false;                      /* TBM_SETTHUMBLENGTH (TBS_FIXEDLENGTH) */
    int len() const { return tlen_set ? tlen : (st() & 0x20) ? 23 : 21; }   /* (TBS_ENABLESELRANGE: longer, also when
                                                   SetWindowLong gives it the style later - oracle DEV-21/vbccr3) */
    int thick() const { return len() + 1; }     /* the thumb across the channel (22; 24 with a selection range) */
    int thin() const { return 11; }             /* along it (11, also with the longer thumb) */
    int across() const { return vert() ? width() : height(); }
    int along() const { return vert() ? height() : width(); }
    int thumb_at() const                        /* the thumb's top (horizontal) / left (vertical): 2, after the tics
                                                   above it 10 (TBS_TOP / TBS_LEFT, TBS_BOTH), as Windows 7 */
    {
        return (st() & 0x10) ? 2 : (st() & 0xC) ? 10 : 2;
    }
    int chan_lo() const { return thin() / 2 + 3; }
    int chan_hi() const { return std::max(chan_lo() + thin(), along() - chan_lo()); }
    int travel() const { return std::max(0, chan_hi() - chan_lo() - thin()); }
    QRect lrect(int a0, int b0, int a1, int b1) const   /* along / across -> a rectangle of the window */
    {
        return vert() ? QRect(QPoint(b0, a0), QPoint(b1 - 1, a1 - 1)) : QRect(QPoint(a0, b0), QPoint(a1 - 1, b1 - 1));
    }
    QRect channel() const
    {
        int t = thumb_at(), h = (st() & 0x20) ? std::max(4, thick() - 6) : 4, c0;
        if (st() & 0x20) c0 = t + 2;            /* a selection range: a wide channel (4 - 22 with the thumb 2 - 26) */
        else if ((st() & 8) && !(st() & 0x10)) c0 = t + (thick() - h) / 2;
        else if ((st() & 4) && !(st() & 0x10)) c0 = t + thick() - 8 - h;
        else c0 = t + 8;
        return lrect(chan_lo(), c0, chan_hi(), c0 + h);
    }
    int px(int v) const                         /* the start of the thumb at a position */
    {
        return chan_lo() + (range() > 0 ? (int)((long long)(std::clamp(v, lo, hi) - lo) * travel() / range()) : 0);
    }
    QRect thumb() const
    {
        int a = px(pos), t = thumb_at();
        return lrect(a, t, a + thin(), t + thick());
    }
    int ticpx(int v) const { return px(v) + thin() / 2; }
    int value_at(int a) const                   /* the position of the thumb's start at a pixel */
    {
        if (travel() <= 0 || range() <= 0) return lo;
        double v = lo + (double)(a - chan_lo()) * range() / travel();
        return std::clamp((int)std::lround(v), lo, hi);
    }
    /* ---------------------------------------------------------------- tics */
    void retics()
    {
        tics.clear();
        if (st() & 1) {                         /* TBS_AUTOTICKS */
            for (long long v = (long long)lo + std::max(1, freq); v < hi && tics.size() < 100000; v += std::max(1, freq)) tics.push_back((int)v);
        } else {
            for (int v : custom) if (v > lo && v < hi) tics.push_back(v);
            std::sort(tics.begin(), tics.end());
        }
        ticsdirty = false;
    }
    int numtics() const
    {
        if (st() & 0x10) return 0;              /* TBS_NOTICKS */
        if (st() & 1) {
            int f = std::max(1, freq), n = range() > 0 ? range() / f : 0;
            if (range() > 0 && range() % f == 0) n--;
            return std::max(0, n) + 2;
        }
        return (int)tics.size() + 2;
    }
    /* ---------------------------------------------------------------- the messages to the parent */
    void notify(int code)
    {
        if (!s) return;
        vb_u32 wp = (vb_u32)code | ((code == 4 || code == 5) ? ((vb_u32)(pos & 0xFFFF) << 16) : 0);
        sys_to_parent(s, vert() ? 0x115 : 0x114, (vb_i64)wp, s->h);   /* WM_VSCROLL / WM_HSCROLL */
    }
    void setpos(int v) { v = std::clamp(v, lo, hi); if (v != pos) { pos = v; update(); } }
    void tip()
    {
        if (!(st() & 0x100) || !drag) return;   /* TBS_TOOLTIPS */
        QRect t = thumb();
        QPoint at = vert() ? QPoint(tipside == 1 ? t.left() - 30 : t.right() + 4, t.top())
                           : QPoint(t.left(), tipside == 2 ? t.bottom() + 4 : t.top() - 24);
        QToolTip::showText(mapToGlobal(at), QString::number(pos), this);
    }
    /* ---------------------------------------------------------------- the keys and the mouse, as comctl32 */
    bool key(bool down, int vk)
    {
        bool dil = st() & 0x400;                /* TBS_DOWNISLEFT */
        int code = -1;
        switch (vk) {
        case 0x25: code = 0; break;             /* VK_LEFT: TB_LINEUP */
        case 0x27: code = 1; break;             /* VK_RIGHT: TB_LINEDOWN */
        case 0x26: code = dil ? 1 : 0; break;   /* VK_UP */
        case 0x28: code = dil ? 0 : 1; break;   /* VK_DOWN */
        case 0x21: code = dil ? 3 : 2; break;   /* VK_PRIOR: TB_PAGEUP */
        case 0x22: code = dil ? 2 : 3; break;   /* VK_NEXT: TB_PAGEDOWN */
        case 0x24: code = 6; break;             /* VK_HOME: TB_TOP */
        case 0x23: code = 7; break;             /* VK_END: TB_BOTTOM */
        default: return false;
        }
        if (!isEnabled()) return true;
        if (!down) { notify(8); return true; }  /* TB_ENDTRACK */
        switch (code) {
        case 0: setpos(pos - line); break;
        case 1: setpos(pos + line); break;
        case 2: setpos(pos - page); break;
        case 3: setpos(pos + page); break;
        case 6: setpos(lo); break;
        case 7: setpos(hi); break;
        }
        notify(code);
        return true;
    }
    void page_step()
    {
        setpos(pagecode == 2 ? pos - page : pos + page);
        notify(pagecode);
    }
    bool page_reached() const
    {
        QRect t = thumb();
        int a = vert() ? pagept.y() : pagept.x(), t0 = vert() ? t.top() : t.left(), t1 = vert() ? t.bottom() : t.right();
        return pagecode == 2 ? a >= t0 : a <= t1;
    }
    void page_again()
    {
        if (drag != 2 || page_reached()) { rep.stop(); return; }
        rep.setInterval(100);
        page_step();
    }
    void press(QPoint p, bool real)
    {
        if (!isEnabled()) return;
        if (real) setFocus(Qt::MouseFocusReason);
        QRect t = thumb();
        if (!(st() & 0x80) && t.contains(p)) {  /* the thumb (not TBS_NOTHUMB) */
            drag = 1;
            grab = vert() ? p.y() - t.top() : p.x() - t.left();
            notify(5);                          /* TB_THUMBTRACK */
            tip();
        } else {
            drag = 2;
            pagept = p;
            int a = vert() ? p.y() : p.x(), t0 = vert() ? t.top() : t.left();
            pagecode = a < t0 ? 2 : 3;
            page_step();
            rep.start(500);
        }
        if (real && !grabbed) { grabMouse(); grabbed = true; }
    }
    void move(QPoint p)
    {
        if (drag == 2) { pagept = p; return; }
        if (drag != 1) return;
        int v = value_at((vert() ? p.y() : p.x()) - grab);
        if (v == pos) return;
        setpos(v);
        notify(5);                              /* TB_THUMBTRACK */
        tip();
    }
    void release()
    {
        if (grabbed) { releaseMouse(); grabbed = false; }
        rep.stop();
        if (!drag) return;
        int d = drag;
        drag = 0;
        QToolTip::hideText();
        if (d == 1) notify(4);                  /* TB_THUMBPOSITION */
        notify(8);                              /* TB_ENDTRACK */
    }
    void wheel(int delta)
    {
        if (!isEnabled() || delta == 0) return;
        int n = delta / 120;
        if (n == 0) n = delta > 0 ? 1 : -1;
        setpos(pos - n * line);
        notify(delta > 0 ? 0 : 1);
        notify(8);
    }
    /* a message of the mouse / keys (SendMessage, or the default procedure of a subclassed window): true if done */
    bool input(vb_u32 msg, vb_i64 wp, vb_i64 lp, bool real, vb_i64 *r)
    {
        QPoint p((int)(short)(lp & 0xFFFF), (int)(short)((lp >> 16) & 0xFFFF));
        *r = 0;
        switch (msg) {
        case 0x100: return key(true, (int)(wp & 0xFF));
        case 0x101: return key(false, (int)(wp & 0xFF));
        case 0x201: case 0x203: press(p, real); return true;   /* WM_LBUTTONDOWN, WM_LBUTTONDBLCLK */
        case 0x200: if (!drag) return false; move(p); return true;
        case 0x202: release(); return true;
        case 0x20A: wheel((int)(short)((wp >> 16) & 0xFFFF)); return true;
        }
        return false;
    }
protected:
    void keyPressEvent(QKeyEvent *e) override
    {
        if (!key(true, vk_of_qt(e->key(), e->text()))) QWidget::keyPressEvent(e);
    }
    void keyReleaseEvent(QKeyEvent *e) override
    {
        if (e->isAutoRepeat() || !key(false, vk_of_qt(e->key(), e->text()))) QWidget::keyReleaseEvent(e);
    }
    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton) press(ev_pos(e).toPoint(), true); else e->ignore();
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton) press(ev_pos(e).toPoint(), true); else e->ignore();
    }
    void mouseMoveEvent(QMouseEvent *e) override { move(ev_pos(e).toPoint()); }
    void mouseReleaseEvent(QMouseEvent *e) override { if (e->button() == Qt::LeftButton) release(); }
    void wheelEvent(QWheelEvent *e) override
    {
        int d = e->angleDelta().y() ? e->angleDelta().y() : e->angleDelta().x();
        wheel(d);
    }
    void focusInEvent(QFocusEvent *) override { update(); }
    void focusOutEvent(QFocusEvent *) override { update(); }
    void paintEvent(QPaintEvent *) override
    {
        if (ticsdirty) retics();
        QPainter p(this);
        const QPalette &pal = palette();
        bool on = isEnabled();
        QColor light = pal.color(QPalette::Light), mid = pal.color(QPalette::Midlight), dark = pal.color(QPalette::Dark),
               shadow = pal.color(QPalette::Shadow), face = pal.color(QPalette::Button), text = pal.color(QPalette::WindowText);
        if (!on) text = dark;
        /* the channel: sunken, the selection range in the colour of a selection */
        QRect c = channel();
        p.setPen(dark); p.drawLine(c.topLeft(), vert() ? c.bottomLeft() : c.topRight());
        p.drawLine(c.topLeft(), vert() ? c.topRight() : c.bottomLeft());
        p.setPen(shadow); p.drawLine(c.topLeft() + QPoint(1, 1), vert() ? QPoint(c.left() + 1, c.bottom() - 1) : QPoint(c.right() - 1, c.top() + 1));
        p.setPen(light); p.drawLine(c.bottomLeft(), c.bottomRight()); p.drawLine(c.topRight(), c.bottomRight());
        QRect in = c.adjusted(2, 2, -1, -1);
        if (in.isValid()) p.fillRect(in, light);
        if ((st() & 0x20) && selhi > sello) {   /* TBS_ENABLESELRANGE */
            int a = ticpx(sello), b = ticpx(selhi);
            QRect sr = vert() ? QRect(in.left(), a, in.width(), b - a) : QRect(a, in.top(), b - a, in.height());
            p.fillRect(sr.intersected(in), on ? pal.color(QPalette::Highlight) : mid);
        }
        /* the tics */
        if (!(st() & 0x10)) {
            QRect t = thumb();
            int t0 = vert() ? t.left() : t.top(), t1 = vert() ? t.right() + 1 : t.bottom() + 1;
            bool after = !(st() & 4) || (st() & 8), before = (st() & 4) || (st() & 8);
            std::vector<int> vs;
            vs.push_back(lo);
            if (st() & 1) {
                int f = std::max(1, freq);
                for (long long v = (long long)lo + f; v < hi && vs.size() < 4096; v += f) vs.push_back((int)v);
            } else for (int v : tics) vs.push_back(v);
            vs.push_back(hi);
            p.setPen(text);
            for (size_t i = 0; i < vs.size(); i++) {
                int a = ticpx(vs[i]), len = (i == 0 || i + 1 == vs.size()) ? 4 : 3;
                if (after) { if (vert()) p.drawLine(t1 + 1, a, t1 + len, a); else p.drawLine(a, t1 + 1, a, t1 + len); }
                if (before) { if (vert()) p.drawLine(t0 - len - 1, a, t0 - 2, a); else p.drawLine(a, t0 - len - 1, a, t0 - 2); }
            }
            if ((st() & 0x20) && selhi > sello) {   /* the selection's ends: small triangles */
                for (int v : { sello, selhi }) {
                    int a = ticpx(v), e = after ? t1 + 1 : t0 - 2, d = after ? 1 : -1;
                    for (int k = 0; k < 3; k++) {
                        if (vert()) p.drawLine(e + d * k, a - k, e + d * k, a + k); else p.drawLine(a - k, e + d * k, a + k, e + d * k);
                    }
                }
            }
        }
        /* the thumb: pointed toward the tics (TBS_BOTTOM / TBS_TOP / their vertical ones), a box with both or none */
        if (!(st() & 0x80)) {
            QRect t = thumb();
            bool pressed = drag == 1;
            int l = t.left(), r = t.right(), tp = t.top(), b = t.bottom(), w = vert() ? t.height() : t.width();
            QPolygon pg;
            int k = (st() & 8) || (st() & 0x10) ? 0 : (st() & 4) ? -1 : 1, tipw = w / 2;
            if (!vert()) {
                if (k > 0) pg << QPoint(l, tp) << QPoint(r, tp) << QPoint(r, b - tipw) << QPoint(l + tipw, b) << QPoint(l, b - tipw);
                else if (k < 0) pg << QPoint(l + tipw, tp) << QPoint(r, tp + tipw) << QPoint(r, b) << QPoint(l, b) << QPoint(l, tp + tipw);
                else pg << QPoint(l, tp) << QPoint(r, tp) << QPoint(r, b) << QPoint(l, b);
            } else {
                if (k > 0) pg << QPoint(l, tp) << QPoint(r - tipw, tp) << QPoint(r, tp + tipw) << QPoint(r - tipw, b) << QPoint(l, b);
                else if (k < 0) pg << QPoint(l + tipw, tp) << QPoint(r, tp) << QPoint(r, b) << QPoint(l + tipw, b) << QPoint(l, tp + tipw);
                else pg << QPoint(l, tp) << QPoint(r, tp) << QPoint(r, b) << QPoint(l, b);
            }
            p.setPen(Qt::NoPen);
            p.setBrush(pressed || !on ? mid : face);
            p.drawPolygon(pg);
            if (!on) {                          /* (disabled: the checked look of Windows) */
                for (int y = tp + 1; y < b; y++) for (int x = l + 1 + ((y + l) & 1); x < r; x += 2) if (pg.containsPoint(QPoint(x, y), Qt::OddEvenFill)) { p.setPen(light); p.drawPoint(x, y); }
            }
            /* the edges: light to the top / left, the shadow to the bottom / right */
            for (int i = 0; i < pg.size(); i++) {
                QPoint a = pg[i], z = pg[(i + 1) % pg.size()];
                bool lit = (z.x() > a.x() && z.y() <= a.y()) || (z.y() < a.y() && z.x() <= a.x());
                p.setPen(lit ? light : shadow);
                p.drawLine(a, z);
            }
        }
        if (hasFocus()) {                       /* the dotted rectangle of the focus */
            QPen fp(text, 1, Qt::DotLine);
            p.setPen(fp); p.setBrush(Qt::NoBrush);
            p.drawRect(rect().adjusted(0, 0, -1, -1));
        }
    }
};

static TrackBar *trackbar_of(SysWnd *s) { return s ? dynamic_cast<TrackBar *>(s->in) : nullptr; }

static vb_i64 sys_trackbar(SysWnd *s, vb_u32 msg, vb_i64 wp, vb_dllarg *lpa)
{
    TrackBar *t = trackbar_of(s);
    if (!t) return -2;
    vb_i64 lp = lpa ? A(lpa) : 0, r = 0;
    auto rect_out = [&](const QRect &q) {
        if (vb_i32 *o = lpa ? (vb_i32 *)vb_dllarg_ptr(lpa, 16) : nullptr) { o[0] = q.left(); o[1] = q.top(); o[2] = q.right() + 1; o[3] = q.bottom() + 1; }
    };
    auto relayout = [&]() { t->update(); };
    switch (msg) {
    case 0x400: return t->pos;                  /* TBM_GETPOS */
    case 0x401: return t->lo;                   /* TBM_GETRANGEMIN */
    case 0x402: return t->hi;                   /* TBM_GETRANGEMAX */
    case 0x403:                                 /* TBM_GETTIC */
        return wp >= 0 && wp < (vb_i64)t->tics.size() ? t->tics[(size_t)wp] : -1;
    case 0x404:                                 /* TBM_SETTIC */
        if ((int)lp < t->lo || (int)lp > t->hi) return 0;
        t->custom.push_back((int)lp);
        if (!(t->st() & 1)) t->retics();
        t->update();
        return 1;
    case 0x405: t->setpos((int)lp); return 0;  /* TBM_SETPOS */
    case 0x406:                                 /* TBM_SETRANGE: LOWORD the minimum, HIWORD the maximum */
        t->lo = (int)(short)(lp & 0xFFFF); t->hi = (int)(short)((lp >> 16) & 0xFFFF);
        if (t->hi < t->lo) t->hi = t->lo;
        t->page = std::max(1, (t->hi - t->lo) / 5);
        t->pos = std::clamp(t->pos, t->lo, t->hi); t->retics(); relayout();
        return 0;
    case 0x407: t->lo = (int)lp; if (t->hi < t->lo) t->hi = t->lo; t->pos = std::clamp(t->pos, t->lo, t->hi); t->retics(); relayout(); return 0;
    case 0x408: t->hi = (int)lp; if (t->lo > t->hi) t->lo = t->hi; t->pos = std::clamp(t->pos, t->lo, t->hi); t->retics(); relayout(); return 0;
    case 0x409: t->custom.clear(); if (!(t->st() & 1)) t->retics(); t->update(); return 0;   /* TBM_CLEARTICS */
    case 0x40A:                                 /* TBM_SETSEL */
        t->sello = (int)(short)(lp & 0xFFFF); t->selhi = (int)(short)((lp >> 16) & 0xFFFF); t->update(); return 0;
    case 0x40B: t->sello = (int)lp; t->update(); return 0;   /* TBM_SETSELSTART */
    case 0x40C: t->selhi = (int)lp; t->update(); return 0;   /* TBM_SETSELEND */
    case 0x40E:                                 /* TBM_GETPTICS */
        if (t->tics.empty()) return 0;
        t->ptics.assign(t->tics.begin(), t->tics.end());
        return vb_varptr(t->ptics.data(), (vb_i32)(t->ptics.size() * 4));
    case 0x40F:                                 /* TBM_GETTICPOS: the pixel of an inner tic */
        return wp >= 0 && wp < (vb_i64)t->tics.size() ? t->ticpx(t->tics[(size_t)wp]) : -1;
    case 0x410: return t->numtics();            /* TBM_GETNUMTICS */
    case 0x411: return t->sello;                /* TBM_GETSELSTART */
    case 0x412: return t->selhi;                /* TBM_GETSELEND */
    case 0x413: t->sello = t->selhi = 0; t->update(); return 0;   /* TBM_CLEARSEL */
    case 0x414: t->freq = std::max(1, (int)wp); t->ticsdirty = true; t->update(); return 0;   /* TBM_SETTICFREQ */
    case 0x415: r = t->page; t->page = (int)lp; return r;   /* TBM_SETPAGESIZE */
    case 0x416: return t->page;                 /* TBM_GETPAGESIZE */
    case 0x417: r = t->line; t->line = (int)lp; return r;   /* TBM_SETLINESIZE */
    case 0x418: return t->line;                 /* TBM_GETLINESIZE */
    case 0x419: rect_out(t->thumb()); return 0; /* TBM_GETTHUMBRECT */
    case 0x41A: {                               /* TBM_GETCHANNELRECT: of a vertical one as if it were horizontal, as comctl32 */
        QRect c = t->channel();
        rect_out(t->vert() ? QRect(c.top(), c.left(), c.height(), c.width()) : c);
        return 0;
    }
    case 0x41B: if (t->st() & 0x40) { t->tlen = std::max(1, (int)wp); t->tlen_set = true; relayout(); } return 0;   /* TBM_SETTHUMBLENGTH (TBS_FIXEDLENGTH) */
    case 0x41C: return t->len();                /* TBM_GETTHUMBLENGTH */
    case 0x41D: t->tooltips = (vb_i32)wp; return 0;   /* TBM_SETTOOLTIPS */
    case 0x41E: return t->tooltips;             /* TBM_GETTOOLTIPS */
    case 0x41F: r = t->tipside; t->tipside = (int)wp; return r;   /* TBM_SETTIPSIDE */
    case 0x420: { int k = wp ? 0 : 1; r = t->buddy[k]; t->buddy[k] = (vb_i32)lp; return r; }   /* TBM_SETBUDDY */
    case 0x421: return t->buddy[wp ? 0 : 1];    /* TBM_GETBUDDY */
    case 0x100: case 0x101: case 0x200: case 0x201: case 0x202: case 0x203: case 0x20A:
        if (t->input(msg, wp, lp, false, &r)) return r;
        return -2;
    }
    return -2;
}

/* the default procedure of a subclassed trackbar for an event of the mouse / keys (winapi_ext.inc sub_base): done
   here, inside the chain, as comctl32 does it - the procedure that called it sees the position already moved */
static bool sys_input(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, vb_i64 *r)
{
    TrackBar *t = trackbar_of(syswnd(h));
    return t && t->input(msg, wp, lp, true, r);
}
