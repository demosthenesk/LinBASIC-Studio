/* ocx_graph30.inc - the Graph of the VB6 CD (GRAPH32.OCX, GraphLib.Graph: Pinnacle-BPS, phase 30e): its data
 * (sets x points), labels, legends, colours, patterns, symbols, X positions, and the drawing of its twelve types.
 * Included by ocx.inc.
 *
 * As the .ocx (VB6 oracles DEV-30 r4: ranges and errors; f_graph30: the data; i_graph30: the drawing; d4: the .frm):
 *   GraphData / LabelText / LegendText / ColorData / PatternData / SymbolData / XPosData go to ThisSet / ThisPoint and,
 *   with AutoInc, move ThisPoint on (the next set after the last point; the first set after the last). Data(i),
 *   Label(i), Color(i) ... are 1-based in ThisSet; FSize(i) / FFamily(i) / FStyle(i) 0-based (four fonts: the title,
 *   the other titles, the labels, the legend). NumSets / NumPoints are a view of the values (kept when they shrink).
 *   The Ascii* strings: "~" between the values, "^" between the sets. DataReset is an action (reads 0).
 *   The .frm: X = sets, X[] = points, X[s,p] = value (ocxlib, vbprops: the IDE keeps them as they are).
 * Drawn: Pie 2D / 3D, Bar 2D / 3D, Gantt, Line, Log/Lin, Area (stacked), Scatter, Polar, High-Low-Close; the colours of
 * the .ocx (blue, green, cyan, red, magenta, yellow ...), a serif font, the titles, the axes with round steps.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

struct OcxGraph30;
class Graph30W : public QWidget {
public:
    OcxGraph30 *o = nullptr;
    explicit Graph30W(QWidget *parent) : QWidget(parent) {}
protected:
    void paintEvent(QPaintEvent *) override;
};

static QColor gph_color(int i)                  /* the 16 colours of the .ocx (i_graph30, d4) */
{
    static const QRgb c[16] = { 0x000000, 0x000080, 0x008000, 0x008080, 0x800000, 0x800080, 0x808000, 0xC0C0C0,
                                0x808080, 0x0000FF, 0x00FF00, 0x00FFFF, 0xFF0000, 0xFF00FF, 0xFFFF00, 0xFFFFFF };
    return QColor(c[((i % 16) + 16) % 16]);
}

struct OcxGraph30 : Ocx {
    QPointer<Graph30W> w;
    int sets = 1, points = 5, thisset = 1, thispoint = 1, autoinc = 1, gtype = 3, gstyle = 0, random = 1;
    int background = 15, foreground = 16, gridstyle = 0, indexstyle = 0, labelevery = 1, labels = 1, legendstyle = 0;
    int linestats = 0, palette = 0, patterned = 0, printstyle = 0, seethru = 0, thick = 1, tickevery = 1, ticks = 1;
    int yaxispos = 0, yaxisstyle = 0, yaxisticks = 1, drawmode = 2, drawstyle = 1, fontuse = 0, border = 1;
    float ymax = 0, ymin = 0;
    QString gtitle, btitle, ltitle, caption, imagefile;
    std::map<std::pair<int, int>, float> data, xpos;    /* (set, point) 1-based */
    std::map<int, QString> label, legend;              /* by point */
    std::map<int, int> color, pattern, symbol;
    std::map<int, float> extra;
    int fsize[4] = { 200, 150, 100, 100 }, ffamily[4] = { 0, 0, 0, 0 }, fstyle[4] = { 0, 0, 0, 0 };

    QWidget *make(QWidget *parent) override
    {
        w = new Graph30W(parent);
        w->o = this;
        w->setFocusPolicy(Qt::NoFocus);
        return w;
    }
    static QString pval(const char *const *p, const QString &name, bool *ok)
    {
        QString v;
        *ok = prop(p, name.toUtf8().constData(), &v);
        return v;
    }
    void load(const char *const *p) override
    {
        sets = std::max(1, (int)propn(p, "NumSets", 1)); points = std::max(2, (int)propn(p, "NumPoints", 5));
        random = (int)propn(p, "RandomData", 1); autoinc = (int)propn(p, "AutoInc", 1);
        gtype = (int)propn(p, "GraphType", 3); gstyle = (int)propn(p, "GraphStyle", 0);
        background = (int)propn(p, "Background", 15); foreground = (int)propn(p, "Foreground", 16);
        gridstyle = (int)propn(p, "GridStyle", 0); indexstyle = (int)propn(p, "IndexStyle", 0);
        labelevery = (int)propn(p, "LabelEvery", 1); labels = (int)propn(p, "Labels", 1);
        legendstyle = (int)propn(p, "LegendStyle", 0); linestats = (int)propn(p, "LineStats", 0);
        palette = (int)propn(p, "Palette", 0); patterned = (int)propn(p, "PatternedLines", 0);
        printstyle = (int)propn(p, "PrintStyle", 0); tickevery = (int)propn(p, "TickEvery", 1);
        ticks = (int)propn(p, "Ticks", 1); yaxispos = (int)propn(p, "YAxisPos", 0);
        yaxisstyle = (int)propn(p, "YAxisStyle", 0); yaxisticks = (int)propn(p, "YAxisTicks", 1);
        ymax = (float)propn(p, "YAxisMax", 0); ymin = (float)propn(p, "YAxisMin", 0);
        border = (int)propn(p, "BorderStyle", 1);
        prop(p, "GraphTitle", &gtitle); prop(p, "BottomTitle", &btitle); prop(p, "LeftTitle", &ltitle);
        prop(p, "GraphCaption", &caption);
        bool ok;
        /* the arrays of the .frm: X = sets, X[] = points, X[s,p] = v; X = n, X[i] = v */
        auto grid = [&](const char *nm, std::map<std::pair<int, int>, float> &m) {
            for (int s = 0; s < 64; s++) for (int q = 0; q < 1024; q++) {
                QString v = pval(p, QString("%1[%2,%3]").arg(nm).arg(s).arg(q), &ok);
                if (!ok) { if (q == 0) return; break; }
                m[{ s + 1, q + 1 }] = v.toFloat();
            }
        };
        grid("GraphData", data); grid("XPosData", xpos);
        auto list = [&](const char *nm, auto put) {
            for (int i = 0; i < 1024; i++) {
                QString v = pval(p, QString("%1[%2]").arg(nm).arg(i), &ok);
                if (!ok) break;
                put(i, v);
            }
        };
        list("LabelText", [&](int i, const QString &v) { label[i + 1] = v; });
        list("LegendText", [&](int i, const QString &v) { legend[i + 1] = v; });
        list("ColorData", [&](int i, const QString &v) { color[i + 1] = v.toInt(); });
        list("PatternData", [&](int i, const QString &v) { pattern[i + 1] = v.toInt(); });
        list("SymbolData", [&](int i, const QString &v) { symbol[i + 1] = v.toInt(); });
        list("FontSize", [&](int i, const QString &v) { if (i < 4) fsize[i] = v.toInt(); });
        list("FontFamily", [&](int i, const QString &v) { if (i < 4) ffamily[i] = v.toInt(); });
        list("FontStyle", [&](int i, const QString &v) { if (i < 4) fstyle[i] = v.toInt(); });
        if (w) w->update();
    }

    /* ------------------------------------------------------------ the data */
    float value(int s, int q) const
    {
        if (random) {                           /* RandomData: values of its own (the same each time) */
            unsigned h = (unsigned)(s * 7919 + q * 104729);
            h = h * 1103515245u + 12345u;
            return (float)((h >> 16) % 50 + 1);
        }
        auto it = data.find({ s, q });
        return it == data.end() ? 0.0f : it->second;
    }
    void advance()
    {
        if (!autoinc) return;
        if (++thispoint > points) { thispoint = 1; if (++thisset > sets) thisset = 1; }
    }
    void advance_point() { if (autoinc && ++thispoint > points) thispoint = 1; }
    QString ascii_grid(const std::map<std::pair<int, int>, float> &m) const
    {
        QStringList ss;
        for (int s = 1; s <= sets; s++) {
            QStringList ps;
            for (int q = 1; q <= points; q++) { auto it = m.find({ s, q }); ps << num_str(it == m.end() ? 0.0f : it->second); }
            ss << ps.join('~');
        }
        return ss.join('^');
    }
    template <class M> QString ascii_list(const M &m) const
    {
        if (m.empty()) return QString();
        int last = m.rbegin()->first;
        QStringList r;
        for (int i = 1; i <= last; i++) { auto it = m.find(i); r << (it == m.end() ? val_str(typename M::mapped_type()) : val_str(it->second)); }
        return r.join('~');
    }
    static QString val_str(const QString &s) { return s; }
    static QString val_str(int v) { return QString::number(v); }
    static QString num_str(float v)
    {
        vb_i32 mk = vb_mark();
        QString r = qs(vb_v2s(vb_v_f(v)));
        vb_release(mk);
        return r;
    }
    void redraw() { if (w && drawmode != 0) w->update(); }

    /* ------------------------------------------------------------ members */
    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind;
        int na = argc - (set ? 1 : 0);
        auto bad = []() { vb_raise(380); return vb_v_empty(); };
        auto getl = [&](long *out) -> bool {
            long v = vb_v2l(val);
            if (vb_errpend) return false;
            if (v < -32768 || v > 32767) { vb_raise(6); return false; }
            *out = v;
            return true;
        };
        long v = 0;
        if (n == "graphdata" || n == "xposdata") {
            auto &m = n == "graphdata" ? data : xpos;
            if (!set) { auto it = m.find({ thisset, thispoint }); return vb_v_f(it == m.end() ? 0.0f : it->second); }
            float f = (float)vb_v2d(val);
            if (vb_errpend) return vb_v_empty();
            m[{ thisset, thispoint }] = f;
            advance();
            redraw();
            return vb_v_empty();
        }
        if (n == "labeltext" || n == "legendtext") {
            auto &m = n == "labeltext" ? label : legend;
            if (!set) { auto it = m.find(thispoint); return vstr(it == m.end() ? QString() : it->second); }
            m[thispoint] = qs(vb_v2s(val));
            advance_point();
            redraw();
            return vb_v_empty();
        }
        if (n == "colordata" || n == "patterndata" || n == "symboldata") {
            auto &m = n == "colordata" ? color : n == "patterndata" ? pattern : symbol;
            int hi = n == "colordata" ? 15 : n == "patterndata" ? 31 : 9;
            if (!set) { auto it = m.find(thispoint); return vb_v_l(it == m.end() ? 0 : it->second); }
            if (!getl(&v)) return vb_v_empty();
            if (v < 0 || v > hi) return bad();
            m[thispoint] = (int)v;
            advance_point();
            redraw();
            return vb_v_empty();
        }
        if (n == "extradata") {
            if (!set) { auto it = extra.find(thispoint); return vb_v_l(it == extra.end() ? 0 : (vb_i32)it->second); }
            if (!getl(&v)) return vb_v_empty();
            if (v < 0 || v > 15) return bad();
            extra[thispoint] = (float)v;
            advance_point();
            return vb_v_empty();
        }
        /* Data(i) ... : 1-based in ThisSet (FSize ...: 0-based) */
        if (n == "data" || n == "xpos" || n == "label" || n == "legend" || n == "color" || n == "pattern" || n == "symbol" ||
            n == "extra") {
            long i = arg_l(na, argv, 0, 0);
            bool in = i >= 1 && i <= points;
            if (n == "data" || n == "xpos") {
                auto &m = n == "data" ? data : xpos;
                if (!set) { auto it = m.find({ thisset, (int)i }); return vb_v_f(!in || it == m.end() ? 0.0f : it->second); }
                if (!in) return bad();
                m[{ thisset, (int)i }] = (float)vb_v2d(val);
                redraw();
                return vb_v_empty();
            }
            if (n == "label" || n == "legend") {
                auto &m = n == "label" ? label : legend;
                if (!set) { auto it = m.find((int)i); return vstr(!in || it == m.end() ? QString() : it->second); }
                if (!in) return bad();
                m[(int)i] = qs(vb_v2s(val));
                redraw();
                return vb_v_empty();
            }
            if (n == "extra") {
                if (!set) { auto it = extra.find((int)i); return vb_v_l(!in || it == extra.end() ? 0 : (vb_i32)it->second); }
                if (!in) return bad();
                extra[(int)i] = (float)vb_v2l(val);
                return vb_v_empty();
            }
            auto &m = n == "color" ? color : n == "pattern" ? pattern : symbol;
            if (!set) { auto it = m.find((int)i); return vb_v_l(!in || it == m.end() ? 0 : it->second); }
            if (!in) return bad();
            m[(int)i] = (int)vb_v2l(val);
            redraw();
            return vb_v_empty();
        }
        if (n == "fsize" || n == "ffamily" || n == "fstyle") {
            int *a = n == "fsize" ? fsize : n == "ffamily" ? ffamily : fstyle;
            long i = arg_l(na, argv, 0, 0);
            if (!set) return vb_v_i((vb_i16)(i >= 0 && i < 4 ? a[i] : 0));
            if (i < 0 || i > 3) return bad();
            a[i] = (int)vb_v2l(val);
            redraw();
            return vb_v_empty();
        }
        if (n == "fontsize" || n == "fontfamily" || n == "fontstyle") {
            int *a = n == "fontsize" ? fsize : n == "fontfamily" ? ffamily : fstyle;
            int lo = n == "fontsize" ? 50 : 0, hi = n == "fontsize" ? 999 : n == "fontfamily" ? 2 : 7;
            if (!set) return vb_v_i((vb_i16)a[std::min(3, fontuse)]);
            if (!getl(&v)) return vb_v_empty();
            if (v < lo || v > hi) return bad();
            if (fontuse == 4) for (int i = 0; i < 4; i++) a[i] = (int)v; else a[fontuse] = (int)v;
            redraw();
            return vb_v_empty();
        }
        if (n == "asciidata" || n == "asciixpos") {
            auto &m = n == "asciidata" ? data : xpos;
            if (!set) return vstr(ascii_grid(m));
            QString s = qs(vb_v2s(val));
            m.clear();
            QStringList ss = s.split('^');
            for (int a = 0; a < ss.size(); a++) {
                QStringList ps = ss[a].split('~');
                for (int b = 0; b < ps.size(); b++) m[{ a + 1, b + 1 }] = ps[b].trimmed().toFloat();
            }
            redraw();
            return vb_v_empty();
        }
        if (n == "asciilabel" || n == "asciilegend") {
            auto &m = n == "asciilabel" ? label : legend;
            if (!set) return vstr(ascii_list(m));
            m.clear();
            QStringList ps = qs(vb_v2s(val)).split('~');
            for (int b = 0; b < ps.size(); b++) m[b + 1] = ps[b];
            redraw();
            return vb_v_empty();
        }
        if (n == "asciicolor" || n == "asciipattern" || n == "asciisymbol") {
            auto &m = n == "asciicolor" ? color : n == "asciipattern" ? pattern : symbol;
            if (!set) return vstr(ascii_list(m));
            m.clear();
            QStringList ps = qs(vb_v2s(val)).split('~');
            for (int b = 0; b < ps.size(); b++) if (!ps[b].trimmed().isEmpty()) m[b + 1] = ps[b].trimmed().toInt();
            redraw();
            return vb_v_empty();
        }
        if (n == "asciiextra") {
            if (!set) return vstr(ascii_list(std::map<int, int>()));
            return vb_v_empty();
        }
        if (n == "asciifsize" || n == "asciiffamily" || n == "asciifstyle") {
            int *a = n == "asciifsize" ? fsize : n == "asciiffamily" ? ffamily : fstyle;
            if (!set) return vstr(QString("%1~%2~%3~%4").arg(a[0]).arg(a[1]).arg(a[2]).arg(a[3]));
            QStringList ps = qs(vb_v2s(val)).split('~');
            for (int b = 0; b < ps.size() && b < 4; b++) if (!ps[b].trimmed().isEmpty()) a[b] = ps[b].trimmed().toInt();
            redraw();
            return vb_v_empty();
        }
        if (n == "quickdata") {
            if (!set) {
                QString r;
                for (int s = 1; s <= sets; s++) {
                    QStringList ps;
                    for (int q = 1; q <= points; q++) { auto it = data.find({ s, q }); ps << num_str(it == data.end() ? 0.0f : it->second); }
                    r += ps.join('\t') + "\r\n";
                }
                return vstr(r);
            }
            QString s = qs(vb_v2s(val));
            if (!s.endsWith("\r\n")) return vb_v_empty();   /* (f_graph30: without the last CR LF it does nothing) */
            QStringList rows = s.left(s.size() - 2).split("\r\n");
            data.clear();
            int np = 0;
            for (int a = 0; a < rows.size(); a++) {
                QStringList ps = rows[a].split('\t');
                np = std::max(np, (int)ps.size());
                for (int b = 0; b < ps.size(); b++) data[{ a + 1, b + 1 }] = ps[b].trimmed().toFloat();
            }
            sets = std::max(1, (int)rows.size()); points = std::max(2, np);
            thisset = thispoint = 1;
            redraw();
            return vb_v_empty();
        }
        if (n == "numsets" || n == "numpoints") {
            bool st = n == "numsets";
            if (!set) return vb_v_i((vb_i16)(st ? sets : points));
            if (!getl(&v)) return vb_v_empty();
            if (v < (st ? 1 : 2) || v > 9999) return bad();
            if (st) { sets = (int)v; if (thisset > sets) thisset = 1; }
            else { points = (int)v; if (thispoint > points) thispoint = 1; }
            redraw();
            return vb_v_empty();
        }
        if (n == "thisset" || n == "thispoint") {
            bool st = n == "thisset";
            if (!set) return vb_v_i((vb_i16)(st ? thisset : thispoint));
            if (!getl(&v)) return vb_v_empty();
            if (v < 1 || v > (st ? sets : points)) return bad();
            (st ? thisset : thispoint) = (int)v;
            return vb_v_empty();
        }
        if (n == "dataReset" || n == "datareset") {
            if (!set) return vb_v_l(0);
            if (!getl(&v)) return vb_v_empty();
            if (v < 0 || v > 10) return bad();
            switch (v) {
            case 1: data.clear(); break;
            case 2: color.clear(); break;
            case 3: extra.clear(); break;
            case 4: label.clear(); break;
            case 5: legend.clear(); break;
            case 6: pattern.clear(); break;
            case 7: symbol.clear(); break;
            case 8: xpos.clear(); break;
            case 9: data.clear(); color.clear(); extra.clear(); label.clear(); legend.clear(); pattern.clear(); symbol.clear(); xpos.clear(); break;
            case 10: { int d[4] = { 200, 150, 100, 100 }; for (int i = 0; i < 4; i++) { fsize[i] = d[i]; ffamily[i] = fstyle[i] = 0; } break; }
            default: break;
            }
            redraw();
            return vb_v_empty();
        }
        if (n == "graphtype") {
            if (!set) return vb_v_l(gtype);
            if (!getl(&v)) return vb_v_empty();
            if (v < 0 || v > 11) return bad();
            gtype = (int)v; gstyle = 0;
            redraw();
            return vb_v_empty();
        }
        if (n == "graphstyle") {
            if (!set) return vb_v_i((vb_i16)gstyle);
            if (!getl(&v)) return vb_v_empty();
            static const int hi[12] = { 0, 7, 7, 5, 5, 5, 7, 7, 7, 7, 7, 7 };
            if (v < 0 || v > hi[std::max(0, std::min(11, gtype))]) return bad();
            gstyle = (int)v;
            redraw();
            return vb_v_empty();
        }
        struct { const char *name; int *p; int lo, hi; } ints[] = {
            { "autoinc", &autoinc, 0, 1 }, { "background", &background, 0, 15 }, { "foreground", &foreground, 0, 16 },
            { "gridstyle", &gridstyle, 0, 3 }, { "indexstyle", &indexstyle, 0, 1 }, { "labelevery", &labelevery, 1, 9999 },
            { "labels", &labels, 0, 3 }, { "legendstyle", &legendstyle, 0, 1 }, { "linestats", &linestats, 0, 15 },
            { "palette", &palette, 0, 2 }, { "patternedlines", &patterned, 0, 1 }, { "printstyle", &printstyle, 0, 3 },
            { "randomdata", &random, 0, 1 }, { "seethru", &seethru, 0, 1 }, { "thicklines", &thick, 0, 1 },
            { "tickevery", &tickevery, 1, 9999 }, { "ticks", &ticks, 0, 3 }, { "yaxispos", &yaxispos, 0, 2 },
            { "yaxisstyle", &yaxisstyle, 0, 2 }, { "yaxisticks", &yaxisticks, 1, 100 }, { "drawmode", &drawmode, 0, 6 },
            { "drawstyle", &drawstyle, 0, 1 }, { "fontuse", &fontuse, 0, 4 }, { "borderstyle", &border, 0, 1 } };
        for (auto &e : ints) if (n == e.name) {
            if (!set) return vb_v_l(*e.p);
            if (!getl(&v)) return vb_v_empty();
            if (v < e.lo || v > e.hi) return bad();
            *e.p = (int)v;
            redraw();
            return vb_v_empty();
        }
        if (n == "yaxismax" || n == "yaxismin") {
            float *p = n == "yaxismax" ? &ymax : &ymin;
            if (!set) return vb_v_f(*p);
            *p = (float)vb_v2d(val);
            redraw();
            return vb_v_empty();
        }
        struct { const char *name; QString *p; } strs[] = { { "graphtitle", &gtitle }, { "bottomtitle", &btitle },
            { "lefttitle", &ltitle }, { "graphcaption", &caption }, { "imagefile", &imagefile } };
        for (auto &e : strs) if (n == e.name) {
            if (!set) return vstr(*e.p);
            *e.p = qs(vb_v2s(val));
            redraw();
            return vb_v_empty();
        }
        if (n == "ctlversion") { if (set) { vb_raise(383); return vb_v_empty(); } return vstr(QString("1.00.0047")); }
        if (n == "picture") {
            if (set) { vb_raise(383); return vb_v_empty(); }
            QImage img(w ? w->size() : QSize(1, 1), QImage::Format_RGB32);
            img.fill(Qt::white);
            if (w) w->render(&img);
            return retobj(new_pic(img, 1));
        }
        if (n == "refresh" || n == "lockcontrol") { if (w) w->update(); return vb_v_empty(); }
        if (n == "aboutbox") return vb_v_empty();
        *found = 0;
        return vb_v_empty();
    }

    /* ------------------------------------------------------------ the drawing */
    QColor set_color(int k) const               /* k 0-based: a set (or a point of a pie) */
    {
        auto it = color.find(k + 1);
        if (it != color.end()) return gph_color(it->second);
        static const int seq[15] = { 9, 10, 11, 12, 13, 14, 1, 2, 3, 4, 5, 6, 8, 7, 0 };
        return gph_color(seq[k % 15]);
    }
    QFont font_of(int use) const
    {
        QFont f(ffamily[use] == 1 ? "Arial" : ffamily[use] == 2 ? "Courier New" : "Times New Roman");
        f.setStyleHint(ffamily[use] == 1 ? QFont::SansSerif : ffamily[use] == 2 ? QFont::TypeWriter : QFont::Serif);
        f.setPixelSize(std::max(6, (int)std::lround(11.0 * fsize[use] / 100.0)));
        f.setItalic(fstyle[use] & 1); f.setBold(fstyle[use] & 2); f.setUnderline(fstyle[use] & 4);
        return f;
    }
    static void nice(double lo, double hi, double *a, double *b, double *step)
    {
        if (hi <= lo) { *a = 0; *b = 1; *step = 0.2; return; }
        double raw = (hi - lo) / 4.0, mag = std::pow(10.0, std::floor(std::log10(raw)));
        double m = raw / mag, s = m <= 1 ? 1 : m <= 2 ? 2 : m <= 5 ? 5 : 10;
        *step = s * mag;
        *a = std::floor(lo / *step) * *step; *b = std::ceil(hi / *step) * *step;
    }
    void paint(QPainter &p)
    {
        QRect r = w->rect();
        QColor back = gph_color(background), fore = foreground == 16 ? (background >= 7 ? Qt::black : Qt::white) : gph_color(foreground);
        p.fillRect(r, back);
        if (border) { p.setPen(Qt::black); p.drawRect(r.adjusted(0, 0, -1, -1)); }
        if (gtype == 0 || drawmode == 1) {
            if (!caption.isEmpty()) { p.setPen(fore); p.setFont(font_of(1)); p.drawText(r, Qt::AlignCenter, caption); }
            return;
        }
        QRect area = r.adjusted(4, 4, -4, -4);
        p.setPen(fore);
        if (!gtitle.isEmpty()) {
            p.setFont(font_of(0));
            int th = QFontMetrics(p.font()).height();
            /* centred on the top edge: its upper half is cut, as the .ocx draws it (i_graph30) */
            p.drawText(QRect(area.left(), -th / 2, area.width(), th), Qt::AlignHCenter | Qt::AlignVCenter, gtitle);
        }
        p.setFont(font_of(1));
        if (!btitle.isEmpty()) { int th = QFontMetrics(p.font()).height(); p.drawText(QRect(area.left(), area.bottom() - th, area.width(), th), Qt::AlignCenter, btitle); area.setBottom(area.bottom() - th); }
        if (!ltitle.isEmpty()) {
            int th = QFontMetrics(p.font()).height();
            p.save(); p.translate(area.left() + th, area.center().y()); p.rotate(-90);
            p.drawText(QRect(-area.height() / 2, -th, area.height(), th), Qt::AlignCenter, ltitle); p.restore();
            area.setLeft(area.left() + th + 2);
        }
        if (!legend.empty()) {                  /* the legend: a box of the colour and the text, at the right */
            p.setFont(font_of(3));
            QFontMetrics fm(p.font());
            int lw = 0;
            for (auto &e : legend) lw = std::max(lw, fm.horizontalAdvance(e.second));
            int x = area.right() - lw - 14, y = area.top() + 6;
            for (auto &e : legend) {
                p.fillRect(QRect(x, y + (fm.height() - 7) / 2, 7, 7), set_color(e.first - 1));
                p.setPen(fore); p.drawText(QPoint(x + 11, y + fm.ascent()), e.second);
                y += fm.height() * 3;
            }
            area.setRight(x - 6);
        }
        p.setFont(font_of(2));
        if (gtype == 1 || gtype == 2) { paint_pie(p, area, fore); return; }
        paint_axes(p, area, fore);
    }
    void paint_pie(QPainter &p, QRect area, const QColor &fore)
    {
        QFontMetrics fm(p.font());
        int d = (int)std::lround(std::min(area.width(), area.height()) * 0.52);   /* (i_graph30) */
        if (d < 4) return;
        QRect pie(0, 0, d, gtype == 2 ? d * 2 / 3 : d);
        pie.moveCenter(area.center());
        double total = 0;
        for (int q = 1; q <= points; q++) total += std::fabs(value(1, q));
        if (total <= 0) { p.setPen(fore); p.drawEllipse(pie); return; }
        double a0 = 90.0;
        p.setRenderHint(QPainter::Antialiasing, true);
        if (gtype == 2) {                       /* the edge of the 3D pie */
            QRect lowp = pie.translated(0, d / 8);
            double a = a0;
            for (int q = 1; q <= points; q++) {
                double span = 360.0 * std::fabs(value(1, q)) / total;
                p.setBrush(set_color(q - 1).darker(140)); p.setPen(Qt::black);
                p.drawPie(lowp, (int)std::lround(a * 16), (int)std::lround(span * 16));
                a += span;
            }
        }
        for (int q = 1; q <= points; q++) {
            double span = 360.0 * std::fabs(value(1, q)) / total;
            p.setBrush(set_color(q - 1)); p.setPen(Qt::black);
            /* counter-clockwise from the top (i_graph30: A at the upper left, D at the right) */
            p.drawPie(pie, (int)std::lround(a0 * 16), (int)std::lround(span * 16));
            double mid = (a0 + span / 2) * M_PI / 180.0;
            QPointF c = QRectF(pie).center(), e(c.x() + pie.width() / 2.0 * std::cos(mid), c.y() - pie.height() / 2.0 * std::sin(mid));
            QPointF t(c.x() + (pie.width() / 2.0 + 8) * std::cos(mid), c.y() - (pie.height() / 2.0 + 8) * std::sin(mid));
            p.setPen(fore); p.drawLine(e, t);
            auto it = label.find(q);
            QString s = it != label.end() ? it->second : QString::number(q);
            if (labels == 1 || labels == 2) p.drawText(QRectF(t.x() - 20 + 20 * std::cos(mid), t.y() - fm.height() / 2.0 - 6 * std::sin(mid), 40, fm.height()), Qt::AlignCenter, s);
            a0 += span;
        }
        p.setBrush(Qt::NoBrush);
        p.setRenderHint(QPainter::Antialiasing, false);
    }
    void paint_axes(QPainter &p, QRect area, const QColor &fore)
    {
        QFontMetrics fm(p.font());
        bool stacked = gtype == 8, horiz = gtype == 5, polar = gtype == 10, hlc = gtype == 11, logy = gtype == 7;
        double lo = 0, hi = 0;
        for (int q = 1; q <= points; q++) {
            double acc = 0;
            for (int s = 1; s <= sets; s++) {
                double v = value(s, q);
                if (stacked) acc += v; else { lo = std::min(lo, v); hi = std::max(hi, v); }
            }
            if (stacked) hi = std::max(hi, acc);
        }
        double a, b, step;
        if (yaxisstyle == 2) { a = ymin; b = ymax > ymin ? ymax : ymin + 1; step = (b - a) / std::max(1, yaxisticks); }
        else nice(lo, hi, &a, &b, &step);
        if (logy) { a = std::max(1.0, std::pow(10.0, std::floor(std::log10(std::max(1e-9, lo > 0 ? lo : 1))))); b = std::pow(10.0, std::ceil(std::log10(std::max(hi, 10.0)))); }
        if (polar) {
            QRect c(0, 0, std::min(area.width(), area.height()) - 8, std::min(area.width(), area.height()) - 8);
            c.moveCenter(area.center());
            p.setPen(fore); p.drawLine(c.left(), c.center().y(), c.right(), c.center().y()); p.drawLine(c.center().x(), c.top(), c.center().x(), c.bottom());
            for (int s = 1; s <= sets; s++) {
                QPolygonF poly;
                for (int q = 1; q <= points; q++) {
                    double rr = (value(s, q) - std::min(0.0, a)) / (b - std::min(0.0, a)) * c.width() / 2.0, an = 2 * M_PI * (q - 1) / points;
                    poly << QPointF(c.center().x() + rr * std::cos(an), c.center().y() - rr * std::sin(an));
                }
                p.setPen(QPen(set_color(s - 1), thick ? 2 : 1)); p.drawPolygon(poly);
            }
            return;
        }
        /* the axes and the numbers of the value axis */
        int tw = 0;
        QStringList nums;
        std::vector<double> marks;
        if (logy) for (double m = a; m <= b * 1.0001; m *= 10) marks.push_back(m);
        else for (double m = a; m <= b + step * 1e-6; m += step) marks.push_back(std::fabs(m) < step * 1e-6 ? 0 : m);
        int dec = 0;
        if (!logy && step < 1) dec = (int)std::ceil(-std::log10(step) - 1e-9);
        for (double m : marks) { nums << QString::number(m, 'f', dec); tw = std::max(tw, fm.horizontalAdvance(nums.last())); }
        QRect plot = area.adjusted(horiz ? fm.horizontalAdvance("WW") + 4 : tw + 6, fm.height() / 2, -6, -(fm.height() + 4));
        if (gtype == 4) plot.adjust(0, 6, -6, 0);
        if (plot.width() < 4 || plot.height() < 4) return;
        auto ypos = [&](double v) -> double {
            if (logy) { double lv = std::log10(std::max(v, a)); return plot.bottom() - (lv - std::log10(a)) / (std::log10(b) - std::log10(a)) * plot.height(); }
            return plot.bottom() - (v - a) / (b - a) * plot.height();
        };
        auto xpos_of = [&](double v) -> double { return plot.left() + (v - a) / (b - a) * plot.width(); };
        p.setPen(fore);
        if (gtype == 4) {                       /* the back of the 3D bars */
            QPolygon back3; back3 << QPoint(plot.left(), plot.bottom()) << QPoint(plot.left() + 6, plot.bottom() - 6) << QPoint(plot.left() + 6, plot.top() - 6)
                                  << QPoint(plot.right() + 6, plot.top() - 6) << QPoint(plot.right() + 6, plot.bottom() - 6) << QPoint(plot.right(), plot.bottom());
            p.drawPolyline(back3);
            p.drawLine(plot.left() + 6, plot.bottom() - 6, plot.right() + 6, plot.bottom() - 6);
        }
        p.drawLine(plot.bottomLeft(), plot.bottomRight());
        p.drawLine(plot.bottomLeft(), plot.topLeft());
        for (int i = 0; i < (int)marks.size(); i++) {
            if (horiz) {
                int x = (int)std::lround(xpos_of(marks[(size_t)i]));
                if (ticks == 1 || ticks == 3) p.drawLine(x, plot.bottom(), x, plot.bottom() + 3);
                if (labels == 1 || labels == 3) p.drawText(QRect(x - 20, plot.bottom() + 3, 40, fm.height()), Qt::AlignHCenter | Qt::AlignTop, nums[i]);
                if (gridstyle & 2) p.drawLine(x, plot.top(), x, plot.bottom());
            } else {
                int y = (int)std::lround(ypos(marks[(size_t)i]));
                if (ticks == 1 || ticks == 3) p.drawLine(plot.left() - 3, y, plot.left(), y);
                if (labels == 1 || labels == 3) p.drawText(QRect(area.left(), y - fm.height() / 2, plot.left() - area.left() - 4, fm.height()), Qt::AlignRight | Qt::AlignVCenter, nums[i]);
                if (gridstyle & 1) p.drawLine(plot.left(), y, plot.right(), y);
            }
        }
        /* the points along the other axis */
        bool bars = gtype == 3 || gtype == 4;
        double slot = (double)(horiz ? plot.height() : plot.width()) / points;
        auto center = [&](int q) { return (horiz ? plot.top() : plot.left()) + slot * (q - 0.5); };
        if (gtype == 6 || gtype == 7 || gtype == 9 || gtype == 8 || hlc) {
            /* points spread over the axis, the first on the left edge (i_graph30) */
            slot = points > 1 ? (double)plot.width() / (points - 1) : plot.width();
        }
        auto px = [&](int q) -> double { return (gtype == 6 || gtype == 7 || gtype == 9 || gtype == 8 || hlc) ? plot.left() + slot * (q - 1) : center(q); };
        for (int q = 1; q <= points; q += std::max(1, labelevery)) {
            auto it = label.find(q);
            QString s = it != label.end() ? it->second : QString::number(q);
            if (horiz) { int y = (int)std::lround(center(q)); if (labels == 1 || labels == 2) p.drawText(QRect(area.left(), y - fm.height() / 2, plot.left() - area.left() - 4, fm.height()), Qt::AlignRight | Qt::AlignVCenter, s); }
            else {
                int x = (int)std::lround(px(q));
                if ((ticks == 1 || ticks == 2) && (q - 1) % std::max(1, tickevery) == 0) p.drawLine(x, plot.bottom(), x, plot.bottom() + 3);
                if (labels == 1 || labels == 2) p.drawText(QRect(x - 30, plot.bottom() + 3, 60, fm.height()), Qt::AlignHCenter | Qt::AlignTop, s);
            }
        }
        p.save();
        p.setClipRect(plot.adjusted(0, gtype == 4 ? -8 : 0, gtype == 4 ? 8 : 1, 1));
        if (bars || horiz) {
            double bw = slot * 0.8 / sets;
            for (int q = 1; q <= points; q++) for (int s = 1; s <= sets; s++) {
                double v = value(s, q), x0 = center(q) - slot * 0.4 + bw * (s - 1);
                QColor col = set_color(s - 1);
                if (horiz) {
                    double xa = xpos_of(std::max(a, 0.0)), xb = xpos_of(v);
                    p.fillRect(QRectF(std::min(xa, xb), x0, std::fabs(xb - xa), bw), col);
                    continue;
                }
                double ya = ypos(std::max(a, 0.0)), yb = ypos(v);
                QRectF br(x0, std::min(ya, yb), bw, std::fabs(yb - ya));
                if (gtype == 4) {               /* a 3D bar: its front, its top, its side */
                    double dp = std::min(6.0, bw * 0.6);
                    QPolygonF top; top << br.topLeft() << QPointF(br.left() + dp, br.top() - dp) << QPointF(br.right() + dp, br.top() - dp) << br.topRight();
                    QPolygonF side; side << br.topRight() << QPointF(br.right() + dp, br.top() - dp) << QPointF(br.right() + dp, br.bottom() - dp) << br.bottomRight();
                    p.setPen(Qt::black);
                    p.setBrush(col.darker(160)); p.drawPolygon(side);
                    p.setBrush(col.lighter(130)); p.drawPolygon(top);
                    p.setBrush(col); p.drawRect(br);
                    p.setBrush(Qt::NoBrush);
                } else p.fillRect(br, col);
            }
        } else if (stacked) {
            std::vector<double> base((size_t)points + 1, 0.0);
            for (int s = 1; s <= sets; s++) {
                QPolygonF poly;
                for (int q = 1; q <= points; q++) poly << QPointF(px(q), ypos(base[(size_t)q] + value(s, q)));
                for (int q = points; q >= 1; q--) poly << QPointF(px(q), ypos(base[(size_t)q]));
                for (int q = 1; q <= points; q++) base[(size_t)q] += value(s, q);
                p.setPen(Qt::NoPen); p.setBrush(set_color(s - 1)); p.drawPolygon(poly); p.setBrush(Qt::NoBrush);
            }
        } else if (hlc) {
            for (int q = 1; q <= points; q++) {
                double h = value(1, q), l = sets > 1 ? value(2, q) : h, c = sets > 2 ? value(3, q) : h;
                p.setPen(QPen(set_color(0), thick ? 2 : 1));
                p.drawLine(QPointF(px(q), ypos(h)), QPointF(px(q), ypos(l)));
                p.drawLine(QPointF(px(q), ypos(c)), QPointF(px(q) + 4, ypos(c)));
            }
        } else {
            p.setRenderHint(QPainter::Antialiasing, true);
            for (int s = 1; s <= sets; s++) {
                QColor col = set_color(s - 1);
                QPolygonF poly;
                for (int q = 1; q <= points; q++) {
                    auto xi = xpos.find({ s, q });
                    double x = gtype == 9 && xi != xpos.end() ? plot.left() + xi->second / std::max(1.0f, (float)points) * plot.width() : px(q);
                    poly << QPointF(x, ypos(value(s, q)));
                }
                if (gtype != 9) { p.setPen(QPen(col, thick ? 2 : 1)); p.drawPolyline(poly); }
                else {
                    auto it = symbol.find(s);
                    int sym = it != symbol.end() ? it->second : s;    /* set 1: a cross x, set 2: a triangle */
                    p.setPen(col);
                    for (const QPointF &pt : poly) draw_symbol(p, pt, sym);
                }
            }
        }
        p.restore();
    }
    static void draw_symbol(QPainter &p, QPointF c, int sym)
    {
        double s = 2.5;
        switch (sym % 10) {
        case 0: p.drawLine(QPointF(c.x() - s, c.y()), QPointF(c.x() + s, c.y())); p.drawLine(QPointF(c.x(), c.y() - s), QPointF(c.x(), c.y() + s)); break;
        case 1: p.drawLine(QPointF(c.x() - s, c.y() - s), QPointF(c.x() + s, c.y() + s)); p.drawLine(QPointF(c.x() - s, c.y() + s), QPointF(c.x() + s, c.y() - s)); break;
        case 2: case 3: { QPolygonF t; t << QPointF(c.x(), c.y() - s) << QPointF(c.x() + s, c.y() + s) << QPointF(c.x() - s, c.y() + s);
                          if (sym % 10 == 3) { p.setBrush(p.pen().color()); } p.drawPolygon(t); p.setBrush(Qt::NoBrush); break; }
        case 4: case 5: { QPolygonF t; t << QPointF(c.x(), c.y() + s) << QPointF(c.x() + s, c.y() - s) << QPointF(c.x() - s, c.y() - s);
                          if (sym % 10 == 5) { p.setBrush(p.pen().color()); } p.drawPolygon(t); p.setBrush(Qt::NoBrush); break; }
        case 6: case 7: if (sym % 10 == 7) p.fillRect(QRectF(c.x() - s, c.y() - s, 2 * s, 2 * s), p.pen().color()); else p.drawRect(QRectF(c.x() - s, c.y() - s, 2 * s, 2 * s)); break;
        default: { QPolygonF t; t << QPointF(c.x(), c.y() - s) << QPointF(c.x() + s, c.y()) << QPointF(c.x(), c.y() + s) << QPointF(c.x() - s, c.y());
                   if (sym % 10 == 9) { p.setBrush(p.pen().color()); } p.drawPolygon(t); p.setBrush(Qt::NoBrush); break; }
        }
    }
};

void Graph30W::paintEvent(QPaintEvent *) { if (o && o->c) { QPainter p(this); o->paint(p); } }
static Ocx *new_graph30() { return new OcxGraph30; }
