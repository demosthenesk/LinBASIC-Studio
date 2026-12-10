/* ocx_grid30.inc - the Grid (GRID32.OCX, MSGrid.Grid) and the Outline (MSOUTL32.OCX, MSOutl.Outline) of the VB6 CD
 * (phase 30d). QWidgets that draw themselves. Included by ocx.inc.
 *
 * As the .ocx (VB6 oracles DEV-30 r3: the ranges and errors; f_grid30: cells, Clip, AddItem, events, keyboard):
 *   Grid     RowColChange only when Row or Col is set to another value; SelChange when the selection changes (Rows /
 *            Cols always fire one). Row / Col set from code do not move the selection; the keyboard and the mouse do.
 *            Clip reads the selection (tabs, CR); Clip = fills it from its top left, the rest emptied. FillStyle 1:
 *            Text = fills the selection. ColWidth 555, RowHeight 225 twips, lines of 15 twips.
 *   Outline  an item is a child of the one above with a smaller Indent; AddItem gives Indent 1 (at an index: the
 *            indent of the item there; past the end: empty hidden items up to it, Indent 0); Expand(i) = True fires
 *            Expand, = False fires Collapse and collapses what is under it; RemoveItem takes the children too.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

struct OcxGrid30;
struct OcxOutline30;
class Grid30W : public QWidget {
public:
    OcxGrid30 *o = nullptr;
    explicit Grid30W(QWidget *parent) : QWidget(parent) {}
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void focusInEvent(QFocusEvent *e) override { QWidget::focusInEvent(e); update(); }
    void focusOutEvent(QFocusEvent *e) override { QWidget::focusOutEvent(e); update(); }
};
class Outline30W : public QWidget {
public:
    OcxOutline30 *o = nullptr;
    explicit Outline30W(QWidget *parent) : QWidget(parent) {}
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void focusInEvent(QFocusEvent *e) override { QWidget::focusInEvent(e); update(); }
    void focusOutEvent(QFocusEvent *e) override { QWidget::focusOutEvent(e); update(); }
};

static void g30_err(int n, const char *src, const char *text) { vb_raise_full(n, vs(QString(src)), vs(QString(text))); }

/* ---------------------------------------------------------------- Grid */
struct OcxGrid30 : Ocx {
    QPointer<Grid30W> w;
    int rows = 2, cols = 2, frows = 1, fcols = 1, row = 1, col = 1, ssr = 1, ssc = 1, ser = 1, sec = 1, top = 1, left = 1;
    int scrollbars = 3, fillstyle = 0, linewidth = 1, border = 1;
    bool gridlines = true, highlight = true;
    std::vector<QString> cells;                 /* rows x cols */
    std::vector<int> cw, rh, calign, falign;    /* twips; 0 left, 1 right, 2 center */
    bool focusable() override { return true; }
    bool own_key(int code) override { (void)code; return false; }
    QWidget *make(QWidget *parent) override
    {
        w = new Grid30W(parent);
        w->o = this;
        w->setFocusPolicy(Qt::StrongFocus);
        return w;
    }
    void resize_to(int r, int c)
    {
        std::vector<QString> n((size_t)r * c);
        for (int i = 0; i < std::min(r, rows); i++) for (int j = 0; j < std::min(c, cols); j++) n[(size_t)i * c + j] = cells[(size_t)i * cols + j];
        cells.swap(n);
        cw.resize((size_t)c, 555); calign.resize((size_t)c, 0); falign.resize((size_t)c, 0);
        rh.resize((size_t)r, 225);
        rows = r; cols = c;
    }
    void load(const char *const *p) override
    {
        cells.assign(4, QString()); rows = cols = 2;
        cw.assign(2, 555); rh.assign(2, 225); calign.assign(2, 0); falign.assign(2, 0);
        resize_to(std::max(1, (int)propn(p, "Rows", 2)), std::max(1, (int)propn(p, "Cols", 2)));
        frows = std::min(rows - 1, (int)propn(p, "FixedRows", 1)); fcols = std::min(cols - 1, (int)propn(p, "FixedCols", 1));
        scrollbars = (int)propn(p, "ScrollBars", 3); fillstyle = (int)propn(p, "FillStyle", 0);
        linewidth = (int)propn(p, "GridLineWidth", 1); border = (int)propn(p, "BorderStyle", 1);
        gridlines = propn(p, "GridLines", -1) != 0; highlight = propn(p, "HighLight", -1) != 0;
        row = ssr = ser = top = frows; col = ssc = sec = left = fcols;
        if (w) w->update();
    }
    QString &cell(int r, int c) { return cells[(size_t)r * cols + c]; }
    /* ------------------------------------------------------------ geometry (pixels) */
    int line_px() const { return gridlines ? linewidth : 0; }
    int colw(int j) const { return (int)std::lround(cw[(size_t)j] / TPP); }
    int rowh(int i) const { return (int)std::lround(rh[(size_t)i] / TPP); }
    int client_w() const { return w ? w->width() - (border ? 2 : 0) : 0; }
    int client_h() const { return w ? w->height() - (border ? 2 : 0) : 0; }
    int fit_rows(int from) const                /* the scrollable rows from "from" that fit under the fixed ones */
    {
        int h = client_h();
        for (int i = 0; i < frows; i++) h -= rowh(i) + line_px();
        int n = 0;
        for (int i = from; i < rows; i++) { h -= rowh(i) + line_px(); if (h < 0) break; n++; }
        return n;
    }
    int fit_cols(int from) const
    {
        int ww = client_w();
        for (int j = 0; j < fcols; j++) ww -= colw(j) + line_px();
        int n = 0;
        for (int j = from; j < cols; j++) { ww -= colw(j) + line_px(); if (ww < 0) break; n++; }
        return n;
    }
    int max_top() const { int t = frows; while (t < rows - 1 && fit_rows(t) < rows - t) t++; return t; }
    int max_left() const { int l = fcols; while (l < cols - 1 && fit_cols(l) < cols - l) l++; return l; }
    /* ------------------------------------------------------------ events */
    void set_rc(int r, int c, bool event)
    {
        if (r == row && c == col) return;
        row = r; col = c;
        if (w) w->update();
        if (event) fire_ctl(this->c, "rowcolchange");
    }
    void set_sel(int a, int b, int cc, int d, bool always = false)
    {
        bool ch = a != ssr || b != ser || cc != ssc || d != sec;
        ssr = a; ser = b; ssc = cc; sec = d;
        if (w) w->update();
        if (ch || always) fire_ctl(c, "selchange");
    }
    void scroll_to(int r, int cc)               /* the cell in view */
    {
        if (r >= frows) { if (r < top) top = r; while (top < r && fit_rows(top) <= r - top) top++; }
        if (cc >= fcols) { if (cc < left) left = cc; while (left < cc && fit_cols(left) <= cc - left) left++; }
    }
    void key_move(int dr, int dc, bool shift)
    {
        int r = std::max(frows, std::min(rows - 1, row + dr)), cc = std::max(fcols, std::min(cols - 1, col + dc));
        if (shift) {
            if (r == row && cc == col) return;
            int er = dr ? r : ser, ec = dc ? cc : sec;
            set_rc(r, cc, true);
            set_sel(std::min(ssr, er), std::max(ssr, er), std::min(ssc, ec), std::max(ssc, ec));
        } else {
            set_rc(r, cc, true);
            set_sel(r, r, cc, cc);
        }
        scroll_to(r, cc);
        if (w) w->update();
    }
    QString clip_get() const
    {
        QString s;
        for (int i = ssr; i <= ser; i++) {
            if (i > ssr) s += '\r';
            for (int j = ssc; j <= sec; j++) { if (j > ssc) s += '\t'; s += cells[(size_t)i * cols + j]; }
        }
        return s;
    }
    void clip_set(const QString &s)
    {
        QStringList lines = s.split('\r');
        for (int i = ssr; i <= ser; i++) {
            QStringList f = i - ssr < lines.size() ? lines[i - ssr].split('\t') : QStringList();
            for (int j = ssc; j <= sec; j++) cell(i, j) = j - ssc < f.size() ? QString(f[j - ssc]).remove('\n') : QString();
        }
        if (w) w->update();
    }

    /* ------------------------------------------------------------ members */
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind;
        int na = argc - (set ? 1 : 0);
        auto rowerr = []() { g30_err(30009, "Grid", "Invalid Row Value"); };
        auto colerr = []() { g30_err(30010, "Grid", "Invalid Column Value"); };
        auto num = [&](long *out) -> bool {
            long v = vb_v2l(val);
            if (vb_errpend) return false;
            if (v < -32768 || v > 32767) { vb_raise(6); return false; }
            *out = v;
            return true;
        };
        long v = 0;
        if (n == "text") {
            if (!set) return vstr(cell(row, col));
            QString s = qs(vb_v2s(val));
            if (vb_errpend) return vb_v_empty();
            if (fillstyle == 1) { for (int i = ssr; i <= ser; i++) for (int j = ssc; j <= sec; j++) cell(i, j) = s; }
            else cell(row, col) = s;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "clip") {
            if (!set) return vstr(clip_get());
            QString s = qs(vb_v2s(val));
            if (vb_errpend) return vb_v_empty();
            clip_set(s);
            return vb_v_empty();
        }
        if (n == "rows" || n == "cols") {
            bool r = n == "rows";
            if (!set) return vb_v_i((vb_i16)(r ? rows : cols));
            if (!num(&v)) return vb_v_empty();
            if (v < 1 || (r ? v > 32766 : v > 9999)) { if (r) rowerr(); else colerr(); return vb_v_empty(); }
            if (r) { resize_to((int)v, cols); if (frows > rows - 1) frows = rows - 1; }
            else { resize_to(rows, (int)v); if (fcols > cols - 1) fcols = cols - 1; }
            if (row > rows - 1) row = rows - 1;
            if (col > cols - 1) col = cols - 1;
            if (top > rows - 1) top = std::max(frows, rows - 1);
            if (left > cols - 1) left = std::max(fcols, cols - 1);
            set_sel(std::min(ssr, rows - 1), std::min(ser, rows - 1), std::min(ssc, cols - 1), std::min(sec, cols - 1), true);
            return vb_v_empty();
        }
        if (n == "fixedrows" || n == "fixedcols") {
            bool r = n == "fixedrows";
            if (!set) return vb_v_i((vb_i16)(r ? frows : fcols));
            if (!num(&v)) return vb_v_empty();
            if (v < 0) { if (r) rowerr(); else colerr(); return vb_v_empty(); }
            if (v > (r ? rows : cols) - 1) { g30_err(r ? 30016 : 30017, "Grid", r ? "Invalid FixedRows value" : "Invalid FixedCols value"); return vb_v_empty(); }
            (r ? frows : fcols) = (int)v;
            if (r) { if (row < frows) row = frows; if (top < frows) top = frows; set_sel(std::max(ssr, frows), std::max(ser, frows), ssc, sec); }
            else { if (col < fcols) col = fcols; if (left < fcols) left = fcols; set_sel(ssr, ser, std::max(ssc, fcols), std::max(sec, fcols)); }
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "row" || n == "col") {
            bool r = n == "row";
            if (!set) return vb_v_i((vb_i16)(r ? row : col));
            if (!num(&v)) return vb_v_empty();
            if (v < 0 || v > (r ? rows : cols) - 1) { if (r) rowerr(); else colerr(); return vb_v_empty(); }
            if (r) set_rc((int)v, col, true); else set_rc(row, (int)v, true);
            return vb_v_empty();
        }
        struct { const char *name; int *p; bool isrow; } sel[] = { { "selstartrow", &ssr, true }, { "selendrow", &ser, true },
                                                                    { "selstartcol", &ssc, false }, { "selendcol", &sec, false } };
        for (auto &e : sel) if (n == e.name) {
            if (!set) return vb_v_i((vb_i16)*e.p);
            if (!num(&v)) return vb_v_empty();
            if (v < 0 || v > (e.isrow ? rows : cols) - 1) { if (e.isrow) rowerr(); else colerr(); return vb_v_empty(); }
            int a = ssr, b = ser, c2 = ssc, d = sec;
            if (e.p == &ssr) a = (int)v; else if (e.p == &ser) b = (int)v; else if (e.p == &ssc) c2 = (int)v; else d = (int)v;
            set_sel(a, b, c2, d);
            return vb_v_empty();
        }
        if (n == "toprow" || n == "leftcol") {
            bool r = n == "toprow";
            if (!set) return vb_v_i((vb_i16)(r ? top : left));
            if (!num(&v)) return vb_v_empty();
            int lo = r ? frows : fcols, hi = r ? max_top() : max_left();
            if (v < lo || v > hi) { if (r) rowerr(); else colerr(); return vb_v_empty(); }
            (r ? top : left) = (int)v;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "cellselected") {
            if (set) { vb_raise(383); return vb_v_empty(); }
            return vbool(row >= ssr && row <= ser && col >= ssc && col <= sec);
        }
        if (n == "colwidth" || n == "rowheight") {
            bool c2 = n == "colwidth";
            int i = (int)arg_l(na, argv, 0, 0);
            if (i < 0 || i > (c2 ? cols : rows) - 1) { if (c2) colerr(); else rowerr(); return vb_v_empty(); }
            if (!set) return vb_v_l(c2 ? cw[(size_t)i] : rh[(size_t)i]);
            long x = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (x < 0) { vb_raise(380); return vb_v_empty(); }
            (c2 ? cw[(size_t)i] : rh[(size_t)i]) = (int)x;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "colpos" || n == "rowpos") {
            bool c2 = n == "colpos";
            int i = (int)arg_l(na, argv, 0, 0);
            if (i < 0 || i > (c2 ? cols : rows) - 1) { if (c2) colerr(); else rowerr(); return vb_v_empty(); }
            if (set) { vb_raise(383); return vb_v_empty(); }
            long pos = 0;
            for (int k = 0; k < i; k++) pos += (c2 ? cw[(size_t)k] : rh[(size_t)k]) + (gridlines ? 15 * linewidth : 0);
            return vb_v_l(pos);
        }
        if (n == "colalignment" || n == "fixedalignment") {
            bool fx = n == "fixedalignment";
            int i = (int)arg_l(na, argv, 0, 0);
            if (i < 0 || i > cols - 1) { g30_err(30004, "Grid", "Invalid Column number for alignment"); return vb_v_empty(); }
            std::vector<int> &al = fx ? falign : calign;
            if (!set) return vb_v_i((vb_i16)al[(size_t)i]);
            long x = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (x < 0 || x > 2) { g30_err(30005, "Grid", "Invalid Alignment value"); return vb_v_empty(); }
            al[(size_t)i] = (int)x;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "rowisvisible" || n == "colisvisible") {
            bool c2 = n == "colisvisible";
            int i = (int)arg_l(na, argv, 0, 0);
            if (i < 0 || i > (c2 ? cols : rows) - 1) { if (c2) colerr(); else rowerr(); return vb_v_empty(); }
            if (set) { vb_raise(383); return vb_v_empty(); }
            int fixed = c2 ? fcols : frows, first = c2 ? left : top;
            if (i < fixed) return vbool(true);
            if (c2) {                           /* the .ocx measures the columns against the height of the grid
                                                   (f_grid30: column 3 of 4 "not visible" in 3600 x 1815 twips) */
                int x = 0;
                for (int j = 0; j < fcols; j++) x += colw(j) + line_px();
                for (int j = first; j <= i; j++) x += colw(j) + line_px();
                return vbool(i >= first && x <= client_h());
            }
            return vbool(i >= first && i - first < fit_rows(first));
        }
        if (n == "additem") {
            QString item = arg_s(na, argv, 0);
            int at = given(na, argv, 1) ? (int)arg_l(na, argv, 1, rows) : rows;
            if (vb_errpend) return vb_v_empty();
            if (at < 0 || at > rows) { g30_err(30002, "Grid", "Grid does not contain that row"); return vb_v_empty(); }
            std::vector<QString> nrow((size_t)cols);
            QStringList f = item.split('\t');
            for (int j = 0; j < cols && j < f.size(); j++) nrow[(size_t)j] = f[j];
            cells.insert(cells.begin() + (long)at * cols, nrow.begin(), nrow.end());
            rh.insert(rh.begin() + at, 225);
            rows++;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "removeitem") {
            int at = (int)arg_l(na, argv, 0, 0);
            if (vb_errpend) return vb_v_empty();
            if (at < 0 || at > rows - 1) { g30_err(30002, "Grid", "Grid does not contain that row"); return vb_v_empty(); }
            if (at < frows) { g30_err(30000, "Grid", "Can not do a RemoveItem on a fixed row"); return vb_v_empty(); }
            if (rows - 1 <= frows) { g30_err(30000, "Grid", "Can not do a RemoveItem on a fixed row"); return vb_v_empty(); }
            cells.erase(cells.begin() + (long)at * cols, cells.begin() + (long)(at + 1) * cols);
            rh.erase(rh.begin() + at);
            rows--;
            if (row > rows - 1) row = rows - 1;
            if (top > rows - 1) top = std::max(frows, rows - 1);
            if (at <= ser) {
                int a = at < ssr ? ssr - 1 : ssr, b = std::max(a, ser - 1);
                set_sel(std::max(frows, std::min(a, rows - 1)), std::min(b, rows - 1), ssc, sec, true);
            }
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "refresh") { if (w) w->update(); return vb_v_empty(); }
        if (n == "aboutbox") return vb_v_empty();
        if (n == "picture") {
            if (set) { vb_raise(383); return vb_v_empty(); }
            QImage img(w ? w->size() : QSize(1, 1), QImage::Format_RGB32);
            img.fill(Qt::white);
            if (w) w->render(&img);
            return retobj(new_pic(img, 1));
        }
        struct { const char *name; int *p; int lo, hi; } ints[] = { { "scrollbars", &scrollbars, 0, 3 },
            { "fillstyle", &fillstyle, 0, 1 }, { "borderstyle", &border, 0, 1 }, { "gridlinewidth", &linewidth, 1, 10 } };
        for (auto &e : ints) if (n == e.name) {
            if (!set) return vb_v_l(*e.p);
            if (!num(&v)) return vb_v_empty();
            if (v < e.lo || v > e.hi) { vb_raise(380); return vb_v_empty(); }
            *e.p = (int)v;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "gridlines" || n == "highlight") {
            bool *p = n == "gridlines" ? &gridlines : &highlight;
            if (!set) return vbool(*p);
            *p = vb_v2bool(val) != 0;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "mousepointer" && set) {
            long x = vb_v2l(val);
            if (x < 0 || (x > 15 && x != 99)) { vb_raise(380); return vb_v_empty(); }
        }
        *found = 0;
        return vb_v_empty();
    }

    void paint(QPainter &p)
    {
        QRect r = w->rect();
        QColor back = qcolor(c->back), fore = qcolor(c->fore), face = qcolor(0x8000000FL), line = qcolor(0x80000010L);
        p.fillRect(r, qcolor(0x8000000CL));
        p.setFont(qfont(c->font));
        int ox = border ? 1 : 0, oy = border ? 1 : 0, lp = line_px();
        std::vector<int> visr, visc;
        for (int i = 0; i < frows; i++) visr.push_back(i);
        for (int i = top; i < rows; i++) visr.push_back(i);
        for (int j = 0; j < fcols; j++) visc.push_back(j);
        for (int j = left; j < cols; j++) visc.push_back(j);
        int y = oy;
        for (int i : visr) {
            if (y > r.height()) break;
            int x = ox, h = rowh(i);
            for (int j : visc) {
                if (x > r.width()) break;
                int ww = colw(j);
                QRect cr(x, y, ww, h);
                bool fixed = i < frows || j < fcols;
                bool selc = !fixed && highlight && i >= ssr && i <= ser && j >= ssc && j <= sec && !(i == row && j == col && ssr == ser && ssc == sec);
                p.fillRect(cr, fixed ? face : selc ? qcolor(0x8000000DL) : back);
                int al = fixed ? falign[(size_t)j] : calign[(size_t)j];
                p.setPen(selc ? qcolor(0x8000000EL) : fore);
                p.drawText(cr.adjusted(2, 0, -2, 0), Qt::AlignVCenter | (al == 1 ? Qt::AlignRight : al == 2 ? Qt::AlignHCenter : Qt::AlignLeft), cells[(size_t)i * cols + j]);
                if (i == row && j == col && w->hasFocus()) { p.setPen(QPen(fore, 1, Qt::DotLine)); p.drawRect(cr.adjusted(0, 0, -1, -1)); }
                x += ww;
                if (lp) { p.fillRect(QRect(x, y, lp, h + lp), line); x += lp; }
            }
            y += h;
            if (lp) { p.fillRect(QRect(ox, y, x - ox, lp), line); y += lp; }
        }
        if (border) { p.setPen(qcolor(0x80000006L)); p.drawRect(r.adjusted(0, 0, -1, -1)); }
    }
    bool hit(QPoint pt, int *hr, int *hc)
    {
        int ox = border ? 1 : 0, oy = border ? 1 : 0, lp = line_px();
        std::vector<int> visr, visc;
        for (int i = 0; i < frows; i++) visr.push_back(i);
        for (int i = top; i < rows; i++) visr.push_back(i);
        for (int j = 0; j < fcols; j++) visc.push_back(j);
        for (int j = left; j < cols; j++) visc.push_back(j);
        int y = oy, rr = -1, cc = -1;
        for (int i : visr) { int h = rowh(i) + lp; if (pt.y() >= y && pt.y() < y + h) { rr = i; break; } y += h; }
        int x = ox;
        for (int j : visc) { int ww = colw(j) + lp; if (pt.x() >= x && pt.x() < x + ww) { cc = j; break; } x += ww; }
        *hr = rr; *hc = cc;
        return rr >= 0 && cc >= 0;
    }
};

void Grid30W::paintEvent(QPaintEvent *) { if (o && o->c) { QPainter p(this); o->paint(p); } }
void Grid30W::mousePressEvent(QMouseEvent *e)
{
    int r, c;
    if (o && e->button() == Qt::LeftButton && o->hit(ev_pos(e).toPoint(), &r, &c) && r >= o->frows && c >= o->fcols) {
        if (e->modifiers() & Qt::ShiftModifier) {
            int a = o->ssr, cc = o->ssc;
            o->set_rc(r, c, true);
            o->set_sel(std::min(a, r), std::max(a, r), std::min(cc, c), std::max(cc, c));
        } else {
            o->set_rc(r, c, true);
            o->set_sel(r, r, c, c);
        }
    }
    QWidget::mousePressEvent(e);
}
void Grid30W::keyPressEvent(QKeyEvent *e)
{
    if (!o) { QWidget::keyPressEvent(e); return; }
    bool sh = e->modifiers() & Qt::ShiftModifier;
    switch (e->key()) {
    case Qt::Key_Left: o->key_move(0, -1, sh); return;
    case Qt::Key_Right: o->key_move(0, 1, sh); return;
    case Qt::Key_Up: o->key_move(-1, 0, sh); return;
    case Qt::Key_Down: o->key_move(1, 0, sh); return;
    case Qt::Key_Home: o->key_move(0, -o->cols, sh); return;
    case Qt::Key_End: o->key_move(0, o->cols, sh); return;
    case Qt::Key_PageUp: o->key_move(-std::max(1, o->fit_rows(o->top)), 0, sh); return;
    case Qt::Key_PageDown: o->key_move(std::max(1, o->fit_rows(o->top)), 0, sh); return;
    default: break;
    }
    QWidget::keyPressEvent(e);
}

/* ---------------------------------------------------------------- Outline */
struct OcxOutline30 : Ocx {
    struct Item { QString text; int indent = 1; bool expanded = false, pad = false; long data = 0; int pictype = 0; };
    QPointer<Outline30W> w;
    std::vector<Item> items;
    int index = -1, topi = 0, style = 3, border = 1;
    QString sep = "\\";
    QImage pics[5];                             /* plus, minus, leaf, open, closed */
    bool focusable() override { return true; }
    QWidget *make(QWidget *parent) override
    {
        w = new Outline30W(parent);
        w->o = this;
        w->setFocusPolicy(Qt::StrongFocus);
        return w;
    }
    void load(const char *const *p) override
    {
        QString v;
        if (prop(p, "PathSeparator", &v)) sep = v;
        style = (int)propn(p, "Style", 3); border = (int)propn(p, "BorderStyle", 1);
        static const char *const pn[5] = { "PicturePlus", "PictureMinus", "PictureLeaf", "PictureOpen", "PictureClosed" };
        for (int i = 0; i < 5; i++) pics[i] = frx_image(p, pn[i]);
        if (w) w->update();
    }
    int count() const { return (int)items.size(); }
    bool has_sub(int i) const { return i + 1 < count() && items[(size_t)i + 1].indent > items[(size_t)i].indent; }
    int parent_of(int i) const { for (int k = i - 1; k >= 0; k--) if (items[(size_t)k].indent < items[(size_t)i].indent) return k; return -1; }
    int sub_end(int i) const { int k = i + 1; while (k < count() && items[(size_t)k].indent > items[(size_t)i].indent) k++; return k; }
    bool shown(int i) const
    {
        if (items[(size_t)i].pad) return false;
        for (int k = parent_of(i); k >= 0; k = parent_of(k)) if (!items[(size_t)k].expanded) return false;
        return true;
    }
    std::vector<int> visible() const { std::vector<int> v; for (int i = 0; i < count(); i++) if (shown(i)) v.push_back(i); return v; }
    int row_h() const { return w ? QFontMetrics(qfont(c->font)).height() + 1 : 16; }
    bool in_view(int i) const
    {
        if (!shown(i)) return false;
        std::vector<int> v = visible();
        int pos = (int)(std::find(v.begin(), v.end(), i) - v.begin());
        int rowsfit = w ? std::max(1, (w->height() - (border ? 2 : 0)) / row_h()) : 1;
        return pos >= topi && pos < topi + rowsfit;
    }
    QString full_path(int i) const
    {
        QStringList parts;
        for (int k = i; k >= 0; k = parent_of(k)) parts.prepend(items[(size_t)k].text);
        return parts.join(sep);
    }
    void set_index(int i, bool click)
    {
        index = i;
        if (w) w->update();
        if (click) fire_ctl(c, "click");
    }
    void expand(int i, bool on)
    {
        vbvar a = vb_v_i((vb_i16)i);
        if (on) {
            items[(size_t)i].expanded = true;
            if (w) w->update();
            fire_ctl(c, "expand", 1, &a);
        } else {
            fire_ctl(c, "collapse", 1, &a);
            int e = sub_end(i);
            for (int k = i + 1; k < e; k++) items[(size_t)k].expanded = false;
            if (index > i && index < e && !shown(index)) index = i;
            if (w) w->update();
        }
    }
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind;
        int na = argc - (set ? 1 : 0);
        auto idx = [&](int *out) -> bool {
            long i = arg_l(na, argv, 0, -1);
            if (vb_errpend) return false;
            if (i < 0 || i >= count()) { vb_raise(380); return false; }
            *out = (int)i;
            return true;
        };
        int i;
        if (n == "additem") {
            QString t = arg_s(na, argv, 0);
            if (given(na, argv, 1)) {
                long at = arg_l(na, argv, 1, 0);
                if (vb_errpend) return vb_v_empty();
                if (at < 0) { vb_raise(380); return vb_v_empty(); }
                if (at < count()) {
                    Item it; it.text = t; it.indent = items[(size_t)at].indent;
                    items.insert(items.begin() + at, it);
                    if (index >= at) index++;
                } else {
                    while (count() < at) { Item b; b.indent = 0; b.pad = true; items.push_back(b); }
                    Item it; it.text = t; it.indent = 0; it.pad = true;
                    items.push_back(it);
                }
            } else {
                Item it; it.text = t; it.indent = 1;
                items.push_back(it);
            }
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "removeitem") {
            if (!idx(&i)) return vb_v_empty();
            int e = sub_end(i);
            items.erase(items.begin() + i, items.begin() + e);
            if (index >= e) index -= e - i; else if (index >= i) index = i < count() ? i : count() - 1;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "clear") { items.clear(); index = -1; topi = 0; if (w) w->update(); return vb_v_empty(); }
        if (n == "list" || n == "indent" || n == "expand" || n == "itemdata" || n == "picturetype" || n == "fullpath" ||
            n == "hassubitems" || n == "isitemvisible") {
            if (!idx(&i)) return vb_v_empty();
            Item &it = items[(size_t)i];
            if (n == "list") { if (!set) return vstr(it.text); it.text = qs(vb_v2s(val)); if (w) w->update(); return vb_v_empty(); }
            if (n == "fullpath") { if (set) { vb_raise(383); return vb_v_empty(); } return vstr(full_path(i)); }
            if (n == "hassubitems") { if (set) { vb_raise(383); return vb_v_empty(); } return vbool(has_sub(i)); }
            if (n == "isitemvisible") { if (set) { vb_raise(383); return vb_v_empty(); } return vbool(in_view(i)); }
            if (n == "itemdata") { if (!set) return vb_v_l(it.data); it.data = vb_v2l(val); return vb_v_empty(); }
            if (n == "picturetype") {
                if (!set) return vb_v_i((vb_i16)it.pictype);
                long x = vb_v2l(val);
                if (x < 0 || x > 2) { vb_raise(380); return vb_v_empty(); }
                it.pictype = (int)x;
                return vb_v_empty();
            }
            if (n == "expand") {
                if (!set) return vbool(it.expanded && has_sub(i));
                expand(i, vb_v2bool(val) != 0);
                return vb_v_empty();
            }
            /* indent */
            if (!set) return vb_v_i((vb_i16)it.indent);
            long x = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            int lim = i > 0 ? items[(size_t)i - 1].indent + 1 : 32767;
            if (x < 0 || x > lim) { g30_err(32001, "Outline", "Bad Outline Indentation."); return vb_v_empty(); }
            it.indent = (int)x;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "listindex") {
            if (!set) return vb_v_i((vb_i16)index);
            long x = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (x < -1 || x >= count()) { vb_raise(380); return vb_v_empty(); }
            set_index((int)x, false);
            return vb_v_empty();
        }
        if (n == "listcount") { if (set) { vb_raise(383); return vb_v_empty(); } return vb_v_i((vb_i16)count()); }
        if (n == "text") {
            if (set) { vb_raise(383); return vb_v_empty(); }
            return vstr(index >= 0 && index < count() ? items[(size_t)index].text : QString());
        }
        if (n == "topindex") {
            if (!set) return vb_v_i((vb_i16)topi);
            long x = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (x < 0 || x >= (long)visible().size()) { vb_raise(380); return vb_v_empty(); }
            topi = (int)x;
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "pathseparator") { if (!set) return vstr(sep); sep = qs(vb_v2s(val)); return vb_v_empty(); }
        if (n == "style" || n == "borderstyle") {
            int *p = n == "style" ? &style : &border;
            if (!set) return vb_v_l(*p);
            long x = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (x < 0 || x > (n == "style" ? 5 : 1)) { vb_raise(380); return vb_v_empty(); }
            *p = (int)x;
            if (w) w->update();
            return vb_v_empty();
        }
        static const char *const pn[5] = { "pictureplus", "pictureminus", "pictureleaf", "pictureopen", "pictureclosed" };
        for (int k = 0; k < 5; k++) if (n == pn[k]) {
            if (!set) return retobj(new_pic(pics[k], 1));
            const QImage *im = image_of_value(val);
            pics[k] = im ? *im : QImage();
            if (w) w->update();
            return vb_v_empty();
        }
        if (n == "refresh") { if (w) w->update(); return vb_v_empty(); }
        if (n == "aboutbox") return vb_v_empty();
        if (n == "fontname" && set) {
            QString f = qs(vb_v2s(val));
            if (!font_families().contains(f, Qt::CaseInsensitive)) { vb_raise(380); return vb_v_empty(); }
        }
        *found = 0;
        return vb_v_empty();
    }
    void key(QKeyEvent *e)
    {
        std::vector<int> v = visible();
        if (v.empty()) return;
        int pos = (int)(std::find(v.begin(), v.end(), index) - v.begin());
        int k = e->key();
        if (k == Qt::Key_Down || k == Qt::Key_Up || k == Qt::Key_Home || k == Qt::Key_End || k == Qt::Key_PageDown || k == Qt::Key_PageUp) {
            int page = std::max(1, (w->height() - (border ? 2 : 0)) / row_h());
            int np = k == Qt::Key_Down ? (pos >= (int)v.size() ? 0 : pos + 1) : k == Qt::Key_Up ? pos - 1 :
                     k == Qt::Key_Home ? 0 : k == Qt::Key_End ? (int)v.size() - 1 : k == Qt::Key_PageDown ? pos + page : pos - page;
            np = std::max(0, std::min((int)v.size() - 1, np));
            if (pos < (int)v.size() && np == pos && k != Qt::Key_End && k != Qt::Key_Home) return;
            if (np < topi) topi = np;
            while (np >= topi + page) topi++;
            set_index(v[(size_t)np], true);
            return;
        }
        if (index < 0 || index >= count()) return;
        if ((k == Qt::Key_Plus || k == Qt::Key_Right) && has_sub(index) && !items[(size_t)index].expanded) expand(index, true);
        else if ((k == Qt::Key_Minus || k == Qt::Key_Left) && has_sub(index) && items[(size_t)index].expanded) expand(index, false);
        else if (k == Qt::Key_Return || k == Qt::Key_Enter) { if (has_sub(index)) expand(index, !items[(size_t)index].expanded); }
    }
    void paint(QPainter &p)
    {
        QRect r = w->rect();
        p.fillRect(r, qcolor(c->back));
        p.setFont(qfont(c->font));
        std::vector<int> v = visible();
        int h = row_h(), y = border ? 1 : 0;
        for (size_t k = (size_t)topi; k < v.size() && y < r.height(); k++, y += h) {
            int i = v[k];
            const Item &it = items[(size_t)i];
            int x = 2 + it.indent * 12;
            bool sub = has_sub(i);
            if (style >= 2 && sub) {                /* the plus / minus box */
                QRect b(x, y + (h - 9) / 2, 9, 9);
                p.setPen(qcolor(0x80000010L)); p.drawRect(b);
                p.setPen(qcolor(c->fore)); p.drawLine(b.left() + 2, b.center().y(), b.right() - 2, b.center().y());
                if (!it.expanded) p.drawLine(b.center().x(), b.top() + 2, b.center().x(), b.bottom() - 2);
            }
            if (style >= 2) x += 12;
            if (style == 1 || style == 3 || style == 5) {
                const QImage &pic = sub ? pics[it.expanded ? 3 : 4] : pics[2];
                if (!pic.isNull()) p.drawImage(x, y + (h - pic.height()) / 2, pic);
                else { p.setPen(qcolor(0x80000010L)); p.drawRect(QRect(x, y + 2, 10, h - 5)); }
                x += 14;
            }
            QRect tr(x, y, p.fontMetrics().horizontalAdvance(it.text) + 4, h);
            if (i == index) { p.fillRect(tr, qcolor(0x8000000DL)); p.setPen(qcolor(0x8000000EL)); } else p.setPen(qcolor(c->fore));
            p.drawText(tr.adjusted(2, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, it.text);
            if (i == index && w->hasFocus()) { p.setPen(QPen(qcolor(c->fore), 1, Qt::DotLine)); p.drawRect(tr.adjusted(0, 0, -1, -1)); }
        }
        if (border) { p.setPen(qcolor(0x80000006L)); p.drawRect(r.adjusted(0, 0, -1, -1)); }
    }
    int at(QPoint pt)
    {
        std::vector<int> v = visible();
        int k = topi + (pt.y() - (border ? 1 : 0)) / row_h();
        return k >= 0 && k < (int)v.size() ? v[(size_t)k] : -1;
    }
};

void Outline30W::paintEvent(QPaintEvent *) { if (o && o->c) { QPainter p(this); o->paint(p); } }
void Outline30W::mousePressEvent(QMouseEvent *e)
{
    if (o && e->button() == Qt::LeftButton) { int i = o->at(ev_pos(e).toPoint()); if (i >= 0) o->set_index(i, true); }
    QWidget::mousePressEvent(e);
}
void Outline30W::mouseDoubleClickEvent(QMouseEvent *e)
{
    if (o && e->button() == Qt::LeftButton) {
        int i = o->at(ev_pos(e).toPoint());
        if (i >= 0 && o->has_sub(i)) o->expand(i, !o->items[(size_t)i].expanded);
    }
    QWidget::mouseDoubleClickEvent(e);
}
void Outline30W::keyPressEvent(QKeyEvent *e)
{
    if (o) { int k = e->key(); if (k == Qt::Key_Tab || k == Qt::Key_Backtab) { QWidget::keyPressEvent(e); return; } o->key(e); return; }
    QWidget::keyPressEvent(e);
}

static Ocx *new_grid30() { return new OcxGrid30; }
static Ocx *new_outline30() { return new OcxOutline30; }
