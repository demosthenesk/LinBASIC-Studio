/* vbforms.cpp - forms and the intrinsic controls of VB6 on Qt6 (libvbforms).
 *
 * A form object is an object of the class the compiler makes from the .frm; its
 * built-in members (Caption, Show, the controls by name ...) come from here through
 * vb_class.fallback. Controls are objects of the classes below. Events go to the
 * handlers of the form ("command1_click", "form_load" ...) through vbf_formdef.events.
 *
 * Sizes are in twips like VB6: 15 twips = 1 pixel (96 DPI). Colors are VB6 colors:
 * &HBBGGRR, or &H800000nn for a system color.
 *
 * What the order of events follows (VB6 oracle, tests/forms):
 *   f_basic  Load/Activate/QueryUnload/Unload/Terminate, control arrays, Forms
 *   f_ui     graphics methods and scales, colors, fonts, focus, keyboard, SendKeys, menus
 *
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
extern "C" {
#include "../vbrt.h"
}
#include <QApplication>
#include <QSocketNotifier>
#include <QWidget>
#include <QWindow>
#include <QFrame>
#include <QPushButton>
#include <QLabel>
#include <QPicture>
#include <memory>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTextCursor>
#include <QTextEdit>
#include <QTextList>
#include <QTextBlock>
#include <QTextDocumentFragment>
#include <QTextLayout>
#include <QAbstractTextDocumentLayout>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QtEndian>
#include <QCheckBox>
#include <QRadioButton>
#include <QListWidget>
#include <QComboBox>
#include <QGroupBox>
#include <QScrollBar>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QStorageInfo>
#include <QMouseEvent>
#include <QGridLayout>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QClipboard>
#include <QMimeData>
#include <QScreen>
#include <QFontDatabase>
#include <QDateTime>
#include <QPdfWriter>
#include <QPageSize>
#include <QStyle>
#include <QStyleFactory>
#include <QPalette>
#include <QSettings>
#include <QProcess>
#include <QStyleHints>
#include <QGuiApplication>
#include <QMenuBar>
#include <QMenu>
#include <QShortcut>
#include <QAction>
#include <QVBoxLayout>
#include <QTimer>
#include <QEventLoop>
#include <QCloseEvent>
#include <QResizeEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QImage>
#include <QBuffer>
#include <QElapsedTimer>
#include <QPointer>
#include <QFontMetrics>
#include <QProgressBar>
#include <QSlider>
#include <QToolButton>
#include <QTabBar>
#include <QHBoxLayout>
#include <QToolTip>
#include <QStyledItemDelegate>
#include <QHelpEvent>
#include <QWheelEvent>
#include <QStyleOptionSlider>
#include <QStylePainter>
#include <QStyleOptionButton>
#include <QStyleOptionFocusRect>
#include <QHelpEvent>
#include <QTreeWidget>
#include <QHeaderView>
#include <QListWidget>
#include <QStackedWidget>
#include <QTableWidget>
#include <QDateTimeEdit>
#include <QCalendarWidget>
#include <QFileDialog>
#include <QColorDialog>
#include <QFontDialog>

/* Qt 6 on Linux; Qt 5.15 for Windows programs (Qt 6 needs Windows 10, Qt 5.15 runs on Windows 7) */
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
static inline QPointF ev_pos(const QMouseEvent *e) { return e->localPos(); }
static inline QPointF ev_scenepos(const QMouseEvent *e) { return e->windowPos(); }
static inline QPointF ev_gpos(const QMouseEvent *e) { return e->screenPos(); }
static inline QPointF map_from_global(const QWidget *w, QPointF p) { return QPointF(w->mapFromGlobal(p.toPoint())); }
static inline QStringList font_families() { static QStringList f = QFontDatabase().families(); return f; }   /* (once) */
#else
static inline QPointF ev_pos(const QMouseEvent *e) { return e->position(); }
static inline QPointF ev_scenepos(const QMouseEvent *e) { return e->scenePosition(); }
static inline QPointF ev_gpos(const QMouseEvent *e) { return e->globalPosition(); }
static inline QPointF map_from_global(const QWidget *w, QPointF p) { return w->mapFromGlobal(p); }
/* the fonts of the system, read once: Screen.Fonts(i) in a loop over Screen.FontCount asked Qt each time
 * (robot 6.8: a setup program looked for each of its fonts that way) */
static inline QStringList font_families() { static QStringList f = QFontDatabase::families(); return f; }
#endif
#include <string>
#include <set>
#include <vector>
#include <map>
#include <deque>
#include <functional>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdlib>

extern "C" vb_i32 vb_errpend;
extern "C" int vb_lcid;
static const int TPP = 15;                      /* twips per pixel */

/* ---------------------------------------------------------------- strings */
static QString qs(vbs s) { return s.p ? QString::fromUtf16(reinterpret_cast<const char16_t *>(s.p), s.len) : QString(); }
static vbs vs(const QString &q)
{
    vbs r = vb_stmp((vb_i32)q.size());
    if (q.size()) memcpy(r.p, q.utf16(), sizeof(vb_wchar) * (size_t)q.size());
    return r;
}
static vbvar vstr(const QString &q) { return vb_v_s(vs(q)); }
static std::string lower(const char *s) { std::string r(s ? s : ""); for (auto &c : r) c = (char)tolower((unsigned char)c); return r; }
static QString arg_s(int argc, vbvar *argv, int i) { return i < argc ? qs(vb_v2s(argv[i])) : QString(); }
static bool given(int argc, vbvar *argv, int i) { return i < argc && !vb_ismissing(argv[i]) && argv[i].vt != VT_EMPTY; }
static long arg_l(int argc, vbvar *argv, int i, long dflt = 0) { return given(argc, argv, i) ? vb_v2l(argv[i]) : dflt; }
static double arg_d(int argc, vbvar *argv, int i, double dflt = 0) { return given(argc, argv, i) ? vb_v2d(argv[i]) : dflt; }

/* ---------------------------------------------------------------- the application */
static QApplication *app;
static void install_filters();
static bool dark_theme;                         /* the system has a dark theme (ensure_app) */

/* are the program's windows dark? LBVC_THEME=light|dark|system first, then the project's [LinBASIC] Theme (Light when
 * the .vbp says nothing: the colors of Windows, as VB6 shows them on a dark desktop too); System: the system's theme -
 * Windows: AppsUseLightTheme; Linux: GTK_THEME, MATE / Cinnamon, GNOME's color-scheme / gtk-theme, KDE, and what Qt
 * knows (6.5 and later) */
static bool system_dark()
{
    QByteArray env = qgetenv("LBVC_THEME").toLower();
    if (env == "dark") return true;
    if (env == "light") return false;
    if (env != "system") {
        int t = vb_project_theme_get();
        if (t != 2) return t == 1;
    }
#ifdef _WIN32
    QSettings w("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                QSettings::NativeFormat);
    return w.value("AppsUseLightTheme", 1).toInt() == 0;
#else
    /* as the IDE asks (mainwindow.py system_dark): GTK_THEME, the desktop's own setting (MATE:
     * org.mate.interface gtk-theme "Yaru-blue-dark"), GNOME's color-scheme / gtk-theme, KDE; Qt's
     * colorScheme where these say nothing (MATE with Qt's gtk2 platform theme does not tell Qt) */
    auto qt_scheme = []() -> int {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        Qt::ColorScheme cs = QGuiApplication::styleHints()->colorScheme();
        if (cs == Qt::ColorScheme::Dark) return 1;
        if (cs == Qt::ColorScheme::Light) return 0;
#endif
        return -1;
    };
    QByteArray gtk = qgetenv("GTK_THEME").toLower();
    if (!gtk.isEmpty()) return gtk.contains("dark");
    QByteArray desk = qgetenv("XDG_CURRENT_DESKTOP").toLower();
    if (desk.contains("kde")) {
        int q = qt_scheme();
        if (q >= 0) return q == 1;
        QSettings k(QDir::homePath() + "/.config/kdeglobals", QSettings::IniFormat);
        return k.value("General/ColorScheme").toString().contains("dark", Qt::CaseInsensitive);
    }
    auto gs = [](const char *schema, const char *key) -> QByteArray {
        QProcess p;
        p.start("gsettings", QStringList() << "get" << schema << key);
        if (!p.waitForStarted(1000)) return QByteArray();
        if (!p.waitForFinished(1500)) { p.kill(); p.waitForFinished(500); return QByteArray(); }
        return p.exitCode() == 0 ? p.readAllStandardOutput().trimmed().toLower() : QByteArray();
    };
    QByteArray own = desk.contains("mate") ? gs("org.mate.interface", "gtk-theme")
                   : desk.contains("cinnamon") ? gs("org.cinnamon.desktop.interface", "gtk-theme") : QByteArray();
    if (!own.isEmpty()) return own.contains("dark");
    QByteArray cs = gs("org.gnome.desktop.interface", "color-scheme");
    if (cs.contains("prefer-dark")) return true;
    if (cs.contains("prefer-light")) return false;
    QByteArray t = gs("org.gnome.desktop.interface", "gtk-theme");
    if (!t.isEmpty()) return t.contains("dark");
    return qt_scheme() == 1;
#endif
}
static int hwnd_of(QWidget *w, bool native = false);
#ifdef _WIN32
static void rdc_hook_native(vb_i32 h);         /* realdc.inc: our procedure before Qt's */
#endif
#ifndef _WIN32
/* COM on Linux (comhost.c, 15.6): the host in Wine may send the events of its objects while the program waits in
   its event loop; the pipe is watched (and the host started before the application: when it is made) */
static int comhost_pending = -1;
static void comhost_watch(int fd)
{
    if (!app) { comhost_pending = fd; return; }
    auto *n = new QSocketNotifier(fd, QSocketNotifier::Read, app);
    QObject::connect(n, &QSocketNotifier::activated, [] { vb_comhost_poll(); });
}
#endif
static int vbweb_waiting = 0;                   /* (ocx_web.inc: a synchronous call of a page: no Timer event meanwhile) */
static void ensure_app()
{
    if (app) return;
#ifndef _WIN32
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);   /* (Qt WebEngine: libvbweb.so, Phase 34) */
#endif
    static int argc = 1;
    static char name[] = "vbapp";
    static char *argv[] = { name, nullptr };
    app = new QApplication(argc, argv);
    QApplication::setQuitOnLastWindowClosed(false);
#ifndef _WIN32
    if (comhost_pending >= 0) { comhost_watch(comhost_pending); comhost_pending = -1; }
#endif
    {                                           /* the icon of a form without one: a small window */
        QIcon ic;
        for (int sz : { 16, 32 }) {
            QPixmap pm(sz, sz);
            pm.fill(Qt::transparent);
            QPainter p(&pm);
            int m = sz / 8, t = sz / 4;
            QRect r(m, m + 1, sz - 2 * m - 1, sz - 2 * m - 2);
            p.fillRect(r, QColor(255, 255, 255));
            p.fillRect(QRect(r.left(), r.top(), r.width(), t), QColor(0, 84, 166));
            p.setPen(QColor(64, 64, 64));
            p.drawRect(r);
            p.end();
            ic.addPixmap(pm);
        }
        QApplication::setWindowIcon(ic);
    }
    /* the colors of the program: light (the colors of Windows, as VB6 shows them) unless the project's [LinBASIC]
     * Theme says Dark (a dark set of the same system colors) or System (as the theme of the system is). The Fusion
     * style draws with the palette, so that a control does not mix a dark style with light colors.
     * LBVC_THEME=light|dark|system chooses it by hand. */
    dark_theme = system_dark();
#ifndef _WIN32
    if (QStyle *st = QStyleFactory::create("Fusion")) QApplication::setStyle(st);
#else
    if (dark_theme) if (QStyle *st = QStyleFactory::create("Fusion")) QApplication::setStyle(st);
#endif
    {
        auto c = [](unsigned rgb) { return QColor((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255); };
        const bool d = dark_theme;
        QPalette pal;
        for (QPalette::ColorGroup g : { QPalette::Active, QPalette::Inactive, QPalette::Disabled }) {
            bool dis = g == QPalette::Disabled;
            unsigned text = d ? (dis ? 0x8A8A8A : 0xEEEEEE) : (dis ? 0x6D6D6D : 0x000000);
            pal.setColor(g, QPalette::Window, c(d ? 0x2D2D2D : 0xF0F0F0));
            pal.setColor(g, QPalette::WindowText, c(text));
            pal.setColor(g, QPalette::Base, c(d ? (dis ? 0x2D2D2D : 0x1E1E1E) : (dis ? 0xF0F0F0 : 0xFFFFFF)));
            pal.setColor(g, QPalette::AlternateBase, c(d ? 0x262626 : 0xF7F7F7));
            pal.setColor(g, QPalette::ToolTipBase, c(d ? 0x383838 : 0xFFFFE1));
            pal.setColor(g, QPalette::ToolTipText, c(d ? 0xEEEEEE : 0x000000));
            pal.setColor(g, QPalette::PlaceholderText, c(d ? 0x8A8A8A : 0x6D6D6D));
            pal.setColor(g, QPalette::Text, c(text));
            pal.setColor(g, QPalette::Button, c(d ? 0x3A3A3A : 0xF0F0F0));
            pal.setColor(g, QPalette::ButtonText, c(text));
            pal.setColor(g, QPalette::BrightText, c(0xFFFFFF));
            pal.setColor(g, QPalette::Light, c(d ? 0x505050 : 0xFFFFFF));
            pal.setColor(g, QPalette::Midlight, c(d ? 0x454545 : 0xE3E3E3));
            pal.setColor(g, QPalette::Mid, c(d ? 0x3A3A3A : 0xA0A0A0));
            pal.setColor(g, QPalette::Dark, c(d ? 0x1E1E1E : 0xA0A0A0));
            pal.setColor(g, QPalette::Shadow, c(d ? 0x0F0F0F : 0x696969));
            pal.setColor(g, QPalette::Highlight, c(d ? (dis ? 0x404040 : 0x3584E4) : (dis ? 0xBFCDDB : 0x3399FF)));
            pal.setColor(g, QPalette::HighlightedText, c(0xFFFFFF));
            pal.setColor(g, QPalette::Link, c(d ? 0x78AEED : 0x0066CC));
            pal.setColor(g, QPalette::LinkVisited, c(d ? 0xC061CB : 0x800080));
        }
        QApplication::setPalette(pal);
    }
    QFont f = QApplication::font();
    f.setPixelSize(11);                         /* MS Sans Serif 8.25 */
    QApplication::setFont(f);
    install_filters();
}

/* things VB6 does from the message loop (GotFocus/LostFocus ...): run in order on idle,
 * or earlier by DoEvents and SendKeys */
static std::deque<std::function<void()>> pending;
static bool flushing, flush_scheduled;
static void flush_pending()
{
    flush_scheduled = false;
    if (flushing) return;
    flushing = true;
    while (!pending.empty() && !vb_errpend) { auto f = pending.front(); pending.pop_front(); f(); }
    flushing = false;
}
static void post(std::function<void()> f)
{
    pending.push_back(std::move(f));
    if (!flush_scheduled) { flush_scheduled = true; QTimer::singleShot(0, flush_pending); }
}

/* ---------------------------------------------------------------- colors */
/* the system colors (&H800000nn&, COLOR_nn) with a dark theme of the system: the same roles, dark */
static const unsigned sys_dark[] = {
    0x3C3C3C, 0x000000, 0x303030, 0x2A2A2A, 0x2D2D2D, 0x1E1E1E, 0x5A5A5A, 0xEEEEEE, 0xEEEEEE, 0xFFFFFF,
    0x3A3A3A, 0x3A3A3A, 0x1A1A1A, 0x3584E4, 0xFFFFFF, 0x2D2D2D, 0x1E1E1E, 0x8A8A8A, 0xEEEEEE, 0xAAAAAA,
    0x505050, 0x0F0F0F, 0x454545, 0xEEEEEE, 0x383838, 0x000000, 0x78AEED, 0x303030, 0x2A2A2A, 0x3584E4, 0x2D2D2D };
static long norm_color(double d) { return (long)(vb_i32)(vb_u32)(long long)d; }
static QColor qcolor_in(long c, bool dark);
static QColor qcolor(long c) { return qcolor_in(c, dark_theme); }
/* the text color of a control: with a dark theme of the system, a system color (ButtonText ...) on a light
 * BackColor of the program's own (&H00FFFFFF&) is the one of the light theme: the label of the Data Form
 * Wizard's record bar was white on white (DEV-9 df3) */
static QColor fore_on(long fore, long back)
{
    if (dark_theme && (fore & 0x80000000L) && !(back & 0x80000000L) && qcolor(back).lightness() >= 128)
        return qcolor_in(fore, false);
    return qcolor(fore);
}
static QColor qcolor_in(long c, bool dark)
{
    if (c & 0x80000000L) {                      /* system colors of Windows 7 (dark: sys_dark) */
        static const unsigned sys[] = {
            0xC8C8C8, 0x000000, 0x99B4D1, 0xBFCDDB, 0xF0F0F0, 0xFFFFFF, 0x646464, 0x000000, 0x000000, 0x000000,
            0xB4B4B4, 0xF4F7FC, 0xABABAB, 0x3399FF, 0xFFFFFF, 0xF0F0F0, 0xA0A0A0, 0x6D6D6D, 0x000000, 0x434E54,
            0xFFFFFF, 0x696969, 0xE3E3E3, 0x000000, 0xFFFFE1, 0x000000, 0x0066CC, 0xB9D1EA, 0xD7E4F2, 0xF0F0F0, 0x000000 };
        unsigned i = (unsigned)(c & 0xFF);
        const unsigned *t = dark ? sys_dark : sys;
        unsigned rgb = i < sizeof sys / sizeof sys[0] ? t[i] : 0;
        return QColor((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
    }
    return QColor(c & 255, (c >> 8) & 255, (c >> 16) & 255);
}
static long vbcolor(QRgb p) { return (long)(qRed(p) | (qGreen(p) << 8) | (qBlue(p) << 16)); }

/* ---------------------------------------------------------------- fonts */
struct VFont {
    QString name = "MS Sans Serif";
    double size = 8.25;
    bool bold = false, italic = false, underline = false, strike = false;
    int weight = 400, charset = 0;
    bool cs_given = false;                      /* Charset given (Charset = 0 too: VB6 writes it as it is; a font left
                                                   as it was is DEFAULT_CHARSET in a stream: propstream.inc, f_cs21) */
};
/* Windows makes fonts in whole pixels: 10 points -> 13 px -> 9.75 points */
static double real_size(double pt) { double px = std::floor(pt * 4.0 / 3.0 + 0.5); if (px < 1) px = 1; return px * 0.75; }
static vb_i32 font_handle(const VFont &f);   /* winapi_gui.inc */
/* Marlett, the symbol font of Windows' own window parts, which VB6 programs use for the arrows of their buttons
   (Caption "u" in Marlett: a drop-down arrow, vbAccelerator's DDFrm demo): its letters as the shapes of Unicode, in the
   font of the application (Linux has no Marlett; Qt on Windows does not draw a letter of its symbol cmap) */
static bool marlett(const VFont &f) { return f.name.compare("Marlett", Qt::CaseInsensitive) == 0; }
static QString marlett_text(const QString &s)
{
    QString o;
    for (QChar ch : s) {
        switch (ch.unicode()) {
        case '0': o += QChar(0x2581); break;    /* minimize */
        case '1': o += QChar(0x25A1); break;    /* maximize */
        case '2': o += QChar(0x2750); break;    /* restore */
        case 'r': o += QChar(0x2715); break;    /* close */
        case 's': o += QChar('?'); break;       /* help */
        case '3': o += QChar(0x25C0); break;    /* the arrows of a scroll bar: left, right, up, down */
        case '4': o += QChar(0x25B6); break;
        case '5': o += QChar(0x25B2); break;
        case '6': o += QChar(0x25BC); break;
        case 't': o += QChar(0x25B4); break;    /* the small arrows: up, down (a drop-down) */
        case 'u': o += QChar(0x25BE); break;
        case 'a': o += QChar(0x2713); break;    /* the check of a menu */
        case 'n': o += QChar(0x25CF); break;    /* the bullet of a menu */
        default: o += ch;
        }
    }
    return o;
}
/* the face Qt draws a font of the program with. Windows: MS Sans Serif (a bitmap font) and MS Shell Dlg are drawn with
   Microsoft Sans Serif, as the GDI of Windows 7 gives them to VB6 (the same widths and heights in every size: VB6 oracle
   VB-TESTS/DEV-RTF/fw); Qt took MS Sans Serif 8.25 one size too big (its 10-point face: "RichTextBox1" 1245 twips
   instead of 1005, so a RichTextBox wrapped its text earlier than VB6's). The program still sees the name it gave. */
static QString win_face(const QString &n)
{
#ifdef _WIN32
    if (!n.compare("MS Sans Serif", Qt::CaseInsensitive) || !n.compare("MS Shell Dlg", Qt::CaseInsensitive))
        return QStringLiteral("Microsoft Sans Serif");
#endif
    return n;
}
static QFont qfont(const VFont &f, double scale = 1.0)
{
    QFont q(marlett(f) ? QApplication::font().family() : win_face(f.name));
    q.setPixelSize((int)std::lround(f.size * 4.0 / 3.0 * scale));
    q.setBold(f.bold); q.setItalic(f.italic); q.setUnderline(f.underline); q.setStrikeOut(f.strike);
    return q;
}
static void font_from_props(VFont *f, const char *const *props);

/* ---------------------------------------------------------------- graphics (forms, PictureBox) */
struct Gfx {
    QImage img;
    QWidget *w = nullptr;
    int pw = 0, ph = 0;                         /* the client area in pixels */
    long back = 0x8000000F, fore = 0x80000012, fillcolor = 0;
    int drawwidth = 1, drawstyle = 0, drawmode = 13, fillstyle = 1, scalemode = 1;
    int palettemode = 0;                        /* the colors are true colors: the palette changes nothing */
    double sl = 0, st = 0, sw = 0, sh = 0;      /* ScaleLeft, ScaleTop, ScaleWidth, ScaleHeight */
    double cx = 0, cy = 0;                      /* CurrentX, CurrentY */
    bool autoredraw = false, fonttransparent = true, clipcontrols = true;
    bool grow_failed = false;                   /* the picture could not grow to the size (no memory for it): VB6's 480 */
    bool capped = false;                        /* the picture is limited to the desktop's size (no memory for all of it) */
    VFont *font = nullptr;
    QImage pic;                                 /* the Picture: the background that Cls restores */
    vb_i32 picdib = 0;                          /* the Picture is a bitmap of the program (OleCreatePictureIndirect of
                                                   a DIB section): pic follows its bits at Cls, Refresh, a paint */
    double tpp = 15;                            /* twips per pixel of img (the Printer: 1440 / its dpi) */
    double tww = 0, twh = 0;                    /* the Printer: its page in whole twips (VB6 keeps it so: ScaleWidth
                                                   in pixels 11906 / 2.4 for an A4 at 600 dpi, printer.inc) */
    void *uhost = nullptr;                      /* a UserControl's: the Ctl of its Extender (vbContainerPosition) */
    bool transparent = false;                   /* a UserControl with BackStyle = 0: img has alpha, what is not drawn
                                                   shows the container (wqweto's ctxNineButton paints into its hDC) */
};
static const Gfx *uctl_container_gfx(void *host);   /* (the Gfx of the container of a UserControl: uctl.inc) */

static double units_per_twip(int mode, bool vert, double tpp = TPP)
{
    switch (mode) {
    case 2: return 1.0 / 20; case 3: return 1.0 / tpp; case 4: return vert ? 1.0 / 240 : 1.0 / 120;
    /* millimeters / centimeters: VB6's own 56.692857 twips per mm, not 1440 / 25.4 = 56.692913 (VB6 oracle DEV-22/twips:
       ScaleX(1, vbMillimeters, vbTwips) = 56.69286, 3945 twips = 69.58549 mm, 1000 twips = 17.63891 mm) */
    case 5: return 1.0 / 1440; case 6: return 1.0 / 56.6928571; case 7: return 1.0 / 566.928571;
    default: return 1.0;
    }
}
static void gfx_rescale(Gfx *g)
{
    if (g->scalemode == 0) return;
    g->sl = g->st = 0;
    g->sw = (g->tww ? g->tww : g->pw * g->tpp) * units_per_twip(g->scalemode, false, g->tpp);
    g->sh = (g->twh ? g->twh : g->ph * g->tpp) * units_per_twip(g->scalemode, true, g->tpp);
}
static void gfx_resize(Gfx *g, int pw, int ph)
{
    if (pw < 0) pw = 0;
    if (ph < 0) ph = 0;
    int ow = g->img.width(), oh = g->img.height();
    g->pw = pw; g->ph = ph;
    if (pw > ow || ph > oh || g->img.isNull()) {
        const QImage::Format fmt = g->transparent ? QImage::Format_ARGB32_Premultiplied : QImage::Format_RGB32;
        /* VBRT_GFX_MAXMB (tests): a picture bigger than that many MB can't be made, as in a 32-bit program */
        static const long long maxmb = qEnvironmentVariableIsSet("VBRT_GFX_MAXMB") ? qgetenv("VBRT_GFX_MAXMB").toLongLong() : -1;
        auto make = [&](int w, int h) {
            if (maxmb >= 0 && (long long)w * h * 4 > maxmb * 1024 * 1024) return QImage();
            return QImage(w, h, fmt);
        };
        QImage n;
        if (!g->capped) n = make(std::max(pw, ow), std::max(ph, oh));
        if (n.isNull()) {
            /* too big for the memory of a 32-bit program (VB6 keeps an AutoRedraw picture as a bitmap of GDI, outside the
               program's 2 GB: FtaGuy's ModernWindowChrome sized in twips on a form in pixels, 10200 x 11235 pixels, works
               there): the picture covers what can be on the screen at once - at most the size of the whole desktop - and
               the rest of the control shows its BackColor (drawing there is clipped) */
            QRect vs;
            for (QScreen *s : QGuiApplication::screens()) vs |= s->geometry();
            int cw = std::max(ow, std::min(std::max(pw, ow), std::max(1, vs.width())));
            int ch = std::max(oh, std::min(std::max(ph, oh), std::max(1, vs.height())));
            if (cw <= ow && ch <= oh && !g->img.isNull()) {   /* (as big as that already) */
                g->capped = true; g->grow_failed = false; gfx_rescale(g); return;
            }
            if (cw < std::max(pw, ow) || ch < std::max(ph, oh)) { n = make(cw, ch); g->capped = !n.isNull(); }
        }
        g->grow_failed = n.isNull();
        if (n.isNull()) {                       /* not even that: the picture it has stays, AutoRedraw's hDC then gives
                                                   480 "Can't create AutoRedraw image" (VB6) */
            gfx_rescale(g);
            return;
        }
        if (g->transparent) n.fill(Qt::transparent); else n.fill(qcolor(g->back));
        if (!g->pic.isNull()) { QPainter p(&n); p.drawImage(0, 0, g->pic); }
        if (!g->img.isNull()) { QPainter p(&n); p.drawImage(0, 0, g->img); }
        g->img = n;
    }
    gfx_rescale(g);
}
static double px_x(Gfx *g, double x) { return g->sw ? (x - g->sl) * g->pw / g->sw : 0; }
static double px_y(Gfx *g, double y) { return g->sh ? (y - g->st) * g->ph / g->sh : 0; }
static double un_w(Gfx *g, double px) { return g->pw ? px * g->sw / g->pw : 0; }
static double un_h(Gfx *g, double px) { return g->ph ? px * g->sh / g->ph : 0; }
static int ipx(double v) { return (int)std::floor(v + 0.5); }
static bool painting;                            /* in a Paint event: drawing does not ask for another one */
static void dib_out(Gfx *g);                    /* a DIB section: what was drawn into its bits (winapi_ext.inc) */
static bool gfx_picsync(Gfx *g);                /* pic again from the bitmap it is (picdib): true when it changed */
/* the real hDC of a picture on Windows (realdc.inc) */
static void rdc_in(Gfx *g); static void rdc_out(Gfx *g); static vb_i32 rdc_hdc(Gfx *g); static Gfx *rdc_gfx(vb_i32 h);
static void rdc_forget(Gfx *g);
static void rdc_clear(Gfx *g);
static void rdc_paint2(Gfx *g, const std::function<void()> &paint, const std::function<void()> &reset);
static bool rdc_has(Gfx *g);
static void gfx_update(Gfx *g) { dib_out(g); rdc_out(g); if (g->w && !painting) g->w->update(); }
static void gfx_clear(Gfx *g)
{
    gfx_picsync(g);                             /* (Cls: a DIB section's bits as they are now - VB6 oracle DEV-48/dib1) */
    if (g->transparent) g->img.fill(Qt::transparent); else g->img.fill(qcolor(g->back));
    if (!g->pic.isNull()) { QPainter p(&g->img); p.drawImage(0, 0, g->pic); }
    gfx_update(g);
}
static void gfx_cls(Gfx *g) { gfx_clear(g); g->cx = g->cy = 0; }

static void put_px(Gfx *g, int x, int y, const QColor &c)
{
    if (x >= 0 && y >= 0 && x < g->img.width() && y < g->img.height()) g->img.setPixelColor(x, y, c);
}
/* a line like GDI LineTo: the last point is not drawn */
static void gfx_line(Gfx *g, int x0, int y0, int x1, int y1, const QColor &c)
{
    if (g->drawwidth > 1) {
        QPainter p(&g->img);
        p.setPen(QPen(c, g->drawwidth, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(x0, y0, x1, y1);
        return;
    }
    int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
    while (x0 != x1 || y0 != y1) {
        put_px(g, x0, y0, c);
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static long color_arg(Gfx *g, int argc, vbvar *argv, int i) { return given(argc, argv, i) ? vb_v2l(argv[i]) : g->fore; }

static vbvar gfx_method(Gfx *g, const std::string &n, int argc, vbvar *argv)
{
    if (n == "$pset") {                         /* step, x, y, color */
        double x = vb_v2d(argv[1]), y = vb_v2d(argv[2]);
        if (vb_v2bool(argv[0])) { x += g->cx; y += g->cy; }
        QColor c = qcolor(color_arg(g, argc, argv, 3));
        if (g->drawwidth > 1) {
            QPainter p(&g->img); p.setPen(Qt::NoPen); p.setBrush(c);
            p.drawEllipse(QPointF(px_x(g, x), px_y(g, y)), g->drawwidth / 2.0, g->drawwidth / 2.0);
        } else put_px(g, ipx(px_x(g, x)), ipx(px_y(g, y)), c);
        g->cx = x; g->cy = y;
    } else if (n == "$line") {                  /* has p1, step1, x1, y1, step2, x2, y2, color, box */
        double x1 = g->cx, y1 = g->cy;
        if (vb_v2bool(argv[0])) {
            x1 = vb_v2d(argv[2]); y1 = vb_v2d(argv[3]);
            if (vb_v2bool(argv[1])) { x1 += g->cx; y1 += g->cy; }
        }
        double x2 = vb_v2d(argv[5]), y2 = vb_v2d(argv[6]);
        if (vb_v2bool(argv[4])) { x2 += x1; y2 += y1; }
        QColor c = qcolor(color_arg(g, argc, argv, 7));
        int box = (int)arg_l(argc, argv, 8);
        int a = ipx(px_x(g, x1)), b = ipx(px_y(g, y1)), cc = ipx(px_x(g, x2)), d = ipx(px_y(g, y2));
        if (box == 2) {
            QPainter p(&g->img);
            p.fillRect(QRect(QPoint(std::min(a, cc), std::min(b, d)), QPoint(std::max(a, cc), std::max(b, d))), c);
        } else if (box == 1) {
            QRect r(QPoint(std::min(a, cc), std::min(b, d)), QPoint(std::max(a, cc), std::max(b, d)));
            QPainter p(&g->img);
            if (g->fillstyle == 0) p.fillRect(r, qcolor(g->fillcolor));
            p.setPen(QPen(c, g->drawwidth));
            p.drawRect(r.adjusted(0, 0, -1 + (g->drawwidth > 1 ? 0 : 1) - 1, -1 + (g->drawwidth > 1 ? 0 : 1) - 1));
        } else gfx_line(g, a, b, cc, d, c);
        g->cx = x2; g->cy = y2;
    } else if (n == "$circle") {                /* step, x, y, r, color, start, end, aspect */
        double x = vb_v2d(argv[1]), y = vb_v2d(argv[2]), r = vb_v2d(argv[3]);
        if (vb_v2bool(argv[0])) { x += g->cx; y += g->cy; }
        QColor c = qcolor(color_arg(g, argc, argv, 4));
        double aspect = arg_d(argc, argv, 7, 1.0);
        double rx = std::fabs(px_x(g, g->sl + r) - px_x(g, g->sl)), ry = rx;
        if (aspect > 1) { ry = rx; rx = ry / aspect; } else ry = rx * aspect;
        QPainter p(&g->img);
        p.setPen(QPen(c, g->drawwidth));
        if (g->fillstyle == 0) p.setBrush(qcolor(g->fillcolor));
        QRectF rect(px_x(g, x) - rx, px_y(g, y) - ry, 2 * rx, 2 * ry);
        if (given(argc, argv, 5) || given(argc, argv, 6)) {
            double s = std::fabs(arg_d(argc, argv, 5, 0)), e = std::fabs(arg_d(argc, argv, 6, 2 * M_PI));
            double span = e - s; if (span < 0) span += 2 * M_PI;
            p.drawArc(rect, (int)std::lround(s * 180 / M_PI * 16), (int)std::lround(span * 180 / M_PI * 16));
        } else p.drawEllipse(rect);
        g->cx = x; g->cy = y;
    } else if (n == "$scale") {
        if (argc < 4) { g->scalemode = 1; gfx_rescale(g); }
        else {
            double x1 = vb_v2d(argv[0]), y1 = vb_v2d(argv[1]), x2 = vb_v2d(argv[2]), y2 = vb_v2d(argv[3]);
            g->scalemode = 0; g->sl = x1; g->st = y1; g->sw = x2 - x1; g->sh = y2 - y1;
        }
        return vb_v_empty();
    } else if (n == "$print") {                 /* text, newline */
        QString text = arg_s(argc, argv, 0);
        bool nl = vb_v2bool(argv[1]) != 0;
        QFont f = g->font ? qfont(*g->font, TPP / g->tpp) : QApplication::font();
        QFontMetrics fm(f);
        QPainter p(&g->img);
        p.setFont(f); p.setPen(qcolor(g->fore));
        double zone = fm.averageCharWidth() * 14.0;
        QStringList lines = text.split('\n');
        for (int li = 0; li < lines.size(); li++) {
            QStringList parts = lines[li].split('\t');
            for (int k = 0; k < parts.size(); k++) {
                if (k) {                        /* a comma: the next print zone */
                    double x = px_x(g, g->cx);
                    double nx = (std::floor(x / zone) + 1) * zone;
                    g->cx = g->sl + un_w(g, nx);
                }
                /* Tab(n) / Spc(n) (io.c: \x01n; \x02n;): columns of the average character width */
                static const QRegularExpression tabspc("([\\x01\\x02])(\\d+);");
                QString part = parts[k];
                int at = 0;
                while (true) {
                    QRegularExpressionMatch m = tabspc.match(part, at);
                    QString piece = part.mid(at, m.hasMatch() ? m.capturedStart() - at : -1);
                    if (!piece.isEmpty()) {
                        double x = px_x(g, g->cx), y = px_y(g, g->cy);
                        if (!g->fonttransparent) p.fillRect(QRectF(x, y, fm.horizontalAdvance(piece), fm.height()), qcolor(g->back));
                        p.drawText(QPointF(x, y + fm.ascent()), piece);
                        g->cx += un_w(g, fm.horizontalAdvance(piece));
                    }
                    if (!m.hasMatch()) break;
                    double col = m.captured(2).toDouble(), aw = fm.averageCharWidth();
                    if (m.captured(1) == QString(QChar(2))) g->cx += un_w(g, col * aw);
                    else {
                        double target = (col - 1) * aw;
                        if (px_x(g, g->cx) > target + 0.5) { g->cy += un_h(g, fm.height()); }
                        g->cx = g->sl + un_w(g, target);
                    }
                    at = m.capturedEnd();
                }
            }
            if (li < lines.size() - 1 || nl) {
                if (li == lines.size() - 1 && !nl) break;
                g->cx = g->sl;
                g->cy += un_h(g, fm.height());
            }
        }
    } else return vb_v_empty();
    gfx_update(g);
    return vb_v_empty();
}

/* members shared by forms and PictureBoxes; *found = 0 when n is not one */
static const QImage *image_of_value(vbvar v);
static vbobj new_pic(const QImage &img, int type);
struct Pic;
static Pic *pic_of_value(vbvar v);
static bool pic_vec(const Pic *p);
static void pic_draw_vec(QPainter &p, const Pic *pc, const QRectF &src, const QRectF &dst);
static vbvar gfx_member(Gfx *g, const std::string &n, bool set, vbvar val, int argc, vbvar *argv, int *found)
{
    *found = 1;
    if (n == "paintpicture") {                  /* Picture, X1, Y1, [Width1, Height1, X2, Y2, Width2, Height2, Opcode] */
        const QImage *src = argc > 0 ? image_of_value(argv[0]) : nullptr;
        if (!src) { vb_raise(argc > 0 ? 481 : 449); return vb_v_empty(); }
        if (src->isNull()) return vb_v_empty();
        auto pw = [&](double w) { return g->sw ? w * g->pw / g->sw : 0; };
        auto ph = [&](double h) { return g->sh ? h * g->ph / g->sh : 0; };
        double x1 = px_x(g, arg_d(argc, argv, 1)), y1 = px_y(g, arg_d(argc, argv, 2));
        double w1 = given(argc, argv, 3) ? pw(arg_d(argc, argv, 3)) : src->width();
        double h1 = given(argc, argv, 4) ? ph(arg_d(argc, argv, 4)) : src->height();
        double x2 = given(argc, argv, 5) ? pw(arg_d(argc, argv, 5)) : 0, y2 = given(argc, argv, 6) ? ph(arg_d(argc, argv, 6)) : 0;
        double w2 = given(argc, argv, 7) ? pw(arg_d(argc, argv, 7)) : src->width() - x2;
        double h2 = given(argc, argv, 8) ? ph(arg_d(argc, argv, 8)) : src->height() - y2;
        long op = arg_l(argc, argv, 9, 0xCC0020);
        QImage part = src->copy(QRectF(std::min(x2, x2 + w2), std::min(y2, y2 + h2), std::abs(w2), std::abs(h2)).toRect());
        if ((w1 < 0) != (w2 < 0) || (h1 < 0) != (h2 < 0))      /* a negative width or height: a mirror */
            part = part.mirrored((w1 < 0) != (w2 < 0), (h1 < 0) != (h2 < 0));
        QRectF dst(std::min(x1, x1 + w1), std::min(y1, y1 + h1), std::abs(w1), std::abs(h1));
        QPainter p(&g->img);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        if (Pic *pv = op == 0xCC0020 ? pic_of_value(argv[0]) : nullptr; pic_vec(pv)) {
            /* an enhanced metafile: played at the size asked (vbSrcCopy), as VB6's PlayEnhMetaFile */
            pic_draw_vec(p, pv, QRectF(x2, y2, w2, h2), QRectF(x1, y1, w1, h1));
            p.end();
            gfx_update(g);
            return vb_v_empty();
        }
        switch (op) {
        case 0x8800C6: p.setCompositionMode(QPainter::RasterOp_SourceAndDestination); break;   /* vbSrcAnd */
        case 0xEE0086: p.setCompositionMode(QPainter::RasterOp_SourceOrDestination); break;    /* vbSrcPaint */
        case 0x660046: p.setCompositionMode(QPainter::RasterOp_SourceXorDestination); break;   /* vbSrcInvert */
        case 0x330008: p.setCompositionMode(QPainter::RasterOp_NotSource); break;              /* vbNotSrcCopy */
        default: break;
        }
        p.drawImage(dst, part);
        p.end();
        gfx_update(g);
        return vb_v_empty();
    }
    if (n[0] == '$') return gfx_method(g, n, argc, argv);
    if (n == "cls") { gfx_cls(g); return vb_v_empty(); }
    if (n == "point") {
        int x = ipx(px_x(g, arg_d(argc, argv, 0))), y = ipx(px_y(g, arg_d(argc, argv, 1)));
        if (x < 0 || y < 0 || x >= g->pw || y >= g->ph) return vb_v_l(-1);
        if (x >= g->img.width() || y >= g->img.height()) return vb_v_l((vb_i32)vbcolor(qcolor(g->back).rgb()));   /* (past a
                                                   picture limited to the desktop's size: gfx_resize) */
        return vb_v_l((vb_i32)vbcolor(g->img.pixel(x, y)));
    }
    if (n == "textwidth" || n == "textheight") {
        QFontMetrics fm(g->font ? qfont(*g->font, TPP / g->tpp) : QApplication::font());
        QStringList lines = arg_s(argc, argv, 0).split(QStringLiteral("\r\n"));
        if (n == "textheight") return vb_v_f((float)un_h(g, fm.height() * lines.size()));
        int w = 0; for (auto &l : lines) w = std::max(w, (int)fm.horizontalAdvance(l));
        return vb_v_f((float)un_w(g, w));
    }
    if (n == "currentx") { if (set) { g->cx = vb_v2d(val); return vb_v_empty(); } return vb_v_f((float)g->cx); }
    if (n == "currenty") { if (set) { g->cy = vb_v2d(val); return vb_v_empty(); } return vb_v_f((float)g->cy); }
    if (n == "scalemode") {
        if (!set) return vb_v_i((vb_i16)g->scalemode);
        int m = vb_v2i(val);
        if (m < 0 || m > 7) { vb_raise(380); return vb_v_empty(); }
        g->scalemode = m; gfx_rescale(g);
        return vb_v_empty();
    }
    if (n == "scaleleft" || n == "scaletop" || n == "scalewidth" || n == "scaleheight") {
        double *p = n == "scaleleft" ? &g->sl : n == "scaletop" ? &g->st : n == "scalewidth" ? &g->sw : &g->sh;
        if (!set) return vb_v_f((float)*p);
        double v = vb_v2d(val);
        if ((n == "scalewidth" || n == "scaleheight") && v == 0) { vb_raise(380); return vb_v_empty(); }
        *p = v; g->scalemode = 0;
        return vb_v_empty();
    }
    if (n == "scalex" || n == "scaley") {      /* value, from mode, to mode */
        bool vert = n == "scaley";
        double v = arg_d(argc, argv, 0);
        int from = (int)arg_l(argc, argv, 1, 8), to = (int)arg_l(argc, argv, 2, g->scalemode);
        /* vbContainerPosition 9 / vbContainerSize 10 (a UserControl): the units of its container (ScaleMode of the
           form / PictureBox the Extender is on), through whole HIMETRIC as OLE's TransformCoords - ScaleX(31,
           vbPixels, vbContainerPosition) is 464.8819 on a form in twips, not 465 (VBCCR's GetTickPosition) */
        const Gfx *cg = (from == 9 || from == 10 || to == 9 || to == 10) ? uctl_container_gfx(g->uhost) : nullptr;
        auto twips_in = [&](const Gfx *q, int m, double x) {
            return m == 0 ? (vert ? x * q->ph * q->tpp / q->sh : x * q->pw * q->tpp / q->sw) : m == 8 ? x * 1440 / 2540 : x / units_per_twip(m, vert, q->tpp);
        };
        auto twips_out = [&](const Gfx *q, int m, double t) {
            return m == 0 ? (vert ? t * q->sh / (q->ph * q->tpp) : t * q->sw / (q->pw * q->tpp)) : m == 8 ? t * 2540 / 1440 : t * units_per_twip(m, vert, q->tpp);
        };
        auto twips = [&](int m, double x) {
            if (m == 9 || m == 10) return cg ? twips_in(cg, cg->scalemode, x) : x;
            return twips_in(g, m, x);
        };
        double t = twips(from, v);
        if (from == 9 || from == 10 || to == 9 || to == 10) t = std::round(t * 2540 / 1440) * 1440 / 2540;   /* (whole HIMETRIC) */
        double r = (to == 9 || to == 10) ? (cg ? twips_out(cg, cg->scalemode, t) : t) : twips_out(g, to, t);
        return vb_v_f((float)r);
    }
    if (n == "drawwidth") { if (set) { int v = vb_v2i(val); if (v < 1) { vb_raise(380); return vb_v_empty(); } g->drawwidth = v; return vb_v_empty(); } return vb_v_i((vb_i16)g->drawwidth); }
    if (n == "drawstyle") { if (set) { g->drawstyle = vb_v2i(val); return vb_v_empty(); } return vb_v_i((vb_i16)g->drawstyle); }
    if (n == "drawmode") { if (set) { g->drawmode = vb_v2i(val); return vb_v_empty(); } return vb_v_i((vb_i16)g->drawmode); }
    if (n == "fillstyle") { if (set) { g->fillstyle = vb_v2i(val); return vb_v_empty(); } return vb_v_i((vb_i16)g->fillstyle); }
    if (n == "fillcolor") { if (set) { g->fillcolor = vb_v2l(val); return vb_v_empty(); } return vb_v_l((vb_i32)g->fillcolor); }
    if (n == "autoredraw") { if (set) { g->autoredraw = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(g->autoredraw ? -1 : 0); }
    if (n == "palettemode") { if (set) { int v = vb_v2i(val); if (v < 0 || v > 2) { vb_raise(380); return vb_v_empty(); } g->palettemode = v; return vb_v_empty(); } return vb_v_i((vb_i16)g->palettemode); }
    if (n == "palette") return vb_v_empty();
    if (n == "image") {                         /* the picture AutoRedraw keeps, as a Picture */
        if (set) { vb_raise(383); return vb_v_empty(); }
        QImage img = g->img.copy(0, 0, std::max(1, g->pw), std::max(1, g->ph));
        return vb_vtmp(vb_v_obj(new_pic(img, 1)));
    }
    if (n == "clipcontrols") { if (set) { g->clipcontrols = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(g->clipcontrols ? -1 : 0); }
    if (n == "hdc") return vb_v_empty();       /* (answered by the caller) */
    if (n == "fonttransparent") { if (set) { g->fonttransparent = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(g->fonttransparent ? -1 : 0); }
    *found = 0;
    return vb_v_empty();
}

static void gfx_from_props(Gfx *g, const char *const *props, double twips_w, double twips_h);

/* the drawing surface: the client area of a form, a PictureBox */
class Canvas : public QFrame {
public:
    Gfx *g;
    std::function<void(int, int)> on_resize;
    std::function<void()> on_paint;             /* the Paint event (AutoRedraw = False) */
    bool transparent = false;                   /* a user control with BackStyle = 0: the form shows through */
    bool native_paint = false;                  /* Windows: a DLL draws into the form's window (Direct2D's HWND render
                                                   target, Direct3D): Qt paints nothing there (realdc.inc) */
    Canvas(Gfx *gfx, QWidget *parent) : QFrame(parent), g(gfx) { g->w = this; setAttribute(Qt::WA_OpaquePaintEvent); }
    void set_transparent()
    {
        transparent = true; setAttribute(Qt::WA_OpaquePaintEvent, false); setAutoFillBackground(false);
        g->transparent = true;
        if (!g->img.isNull()) { g->img = g->img.convertToFormat(QImage::Format_ARGB32_Premultiplied); g->img.fill(Qt::transparent); }
    }
protected:
    void paintEvent(QPaintEvent *) override
    {
        rdc_in(g);                              /* (what a DLL drew into its real hDC on Windows) */
        if (native_paint) return;               /* (the Paint event after Qt's WM_PAINT: rdc_wndproc) */
        if (!g->autoredraw && gfx_picsync(g) && !g->pic.isNull() && !transparent) {
            QPainter q(&g->img); q.drawImage(0, 0, g->pic);   /* (a DIB section the program wrote into: DEV-48/dib1) */
        }
        if (on_paint && !g->autoredraw && !painting) {
            /* transparent: what the Paint event draws now is all there is (the container shows elsewhere) */
            auto reset = [this]() {
                if (g->img.isNull()) return;
                g->img.fill(Qt::transparent);
                if (!g->pic.isNull()) { QPainter q(&g->img); q.drawImage(0, 0, g->pic); }
            };
            auto paint = [this]() { painting = true; on_paint(); painting = false; };
            if (transparent) { reset(); rdc_clear(g); }
            bool real = transparent && rdc_has(g);
            paint();
            if (transparent && !real && rdc_has(g)) { reset(); rdc_clear(g); paint(); real = true; }   /* (its hDC was made now) */
            if (real) rdc_paint2(g, paint, reset);      /* Windows: the alpha of what was drawn into the real hDC */
        }
        QPainter p(this);
        QRect cr = contentsRect();
        if (!transparent) p.fillRect(cr, qcolor(g->back));
        p.drawImage(cr.topLeft(), g->img, QRect(0, 0, cr.width(), cr.height()));
        if (frameShape() == QFrame::Panel && frameShadow() == QFrame::Sunken && lineWidth() == 2) {
            /* the sunken edge of Windows (EDGE_SUNKEN): outside shadow / highlight, inside dark shadow / light
               (VB6 oracle DEV-18/dx1: a PictureBox) */
            int w = width(), h = height();
            auto edge = [&](int i, long tl, long br) {
                p.setPen(qcolor(tl)); p.drawLine(i, i, w - 2 - i, i); p.drawLine(i, i, i, h - 2 - i);
                p.setPen(qcolor(br)); p.drawLine(i, h - 1 - i, w - 1 - i, h - 1 - i); p.drawLine(w - 1 - i, i, w - 1 - i, h - 1 - i);
            };
            edge(0, 0x80000010, 0x80000014);
            edge(1, 0x80000015, 0x80000016);
        } else drawFrame(&p);
    }
    void resizeEvent(QResizeEvent *e) override
    {
        QFrame::resizeEvent(e);
        QRect cr = contentsRect();
        gfx_resize(g, cr.width(), cr.height());
        if (on_resize) on_resize(cr.width(), cr.height());
    }
};

/* ---------------------------------------------------------------- state */
enum Kind { K_COMMAND, K_LABEL, K_TEXT, K_CHECK, K_OPTION, K_LIST, K_COMBO, K_TIMER, K_FRAME, K_PICTURE, K_MENU,
            K_IMAGE, K_SHAPE, K_LINE, K_HSCROLL, K_VSCROLL, K_DRIVE, K_DIR, K_FILE, K_DIALOG, K_OCX, K_USER, K_OTHER,
            K_DATA, K_OLE };

struct FormState;
struct Ocx;                                     /* the ActiveX controls (ocx.inc) */
struct DataCtl;                                 /* the Data control (data.inc) */
struct OcxType;
struct Ctl;
static const OcxType *ocx_type(const std::string &t);
static Ocx *ocx_new(Ctl *c);
static QWidget *ocx_make(Ctl *c, QWidget *parent);
static void ocx_load(Ctl *c, const char *const *p);
static vbvar ocx_member(Ctl *c, const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found);
static bool ocx_clicks(Ocx *x);
static bool ocx_inside(Ocx *x, QWidget *w, QPoint lp);
static bool ocx_eat_mouse(Ocx *x, QMouseEvent *me);
static bool ocx_is_container(Ocx *x);           /* Set .Container = it (SSFrame, SSPanel) */
static bool ocx_own_key(Ocx *x, int code);      /* a key the control keeps: no KeyDown / KeyUp (SSOption arrows) */
static bool ocx_defcancel(Ocx *x);              /* an .ocx button with Default / Cancel (ButtonPlus) */
static bool ocx_unseen(Ocx *x);                 /* an .ocx control invisible at run time (ScriptControl) */
static void ocx_press(Ocx *x);                  /* Enter / Esc clicks it */
static void ocx_resized(Ctl *c);
static void ocx_shown(FormState *st);
static void ocx_loaded(FormState *st);
static void ocx_delete(Ocx *x);
static const char *ocx_default(const std::string &type);
/* the OLE container control (ole.inc) */
struct OleState;
static QWidget *ole_make(Ctl *c, QWidget *parent);
static void ole_free(Ctl *c);
static void ole_dblclick(Ctl *c);
static void ole_resized(Ctl *c);
static void ole_focus_moved(QWidget *now);
static vbvar ole_member(Ctl *c, const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found);
/* the CommonDialog control (MSComDlg.CommonDialog, comdlg32.ocx) */
struct CDlg {
    QString filename, filetitle, filter, title, initdir, defaultext, fontname = "MS Sans Serif";
    int filterindex = 0, copies = 1, frompage = 0, topage = 0, min = 0, max = 0, orientation = 1;
    long flags = 0, color = 0;
    bool cancelerror = false, bold = false, italic = false, underline = false, strike = false;
    double fontsize = 8.25;
    QString helpfile, helpkey;                  /* ShowHelp (help.inc) */
    vb_i32 helpcommand = 0, helpcontext = 0;
    bool printerdefault = true;                 /* ShowPrinter (printer.inc) */
    vb_i32 hdc = 0;
};
struct Ctl {
    Kind kind;
    bool wl = false;                            /* a Windowless Control (MSWLess.WLText ...: wless.inc) */
    std::string type;                           /* CommandButton ... */
    QString name;
    int index = -1;                             /* in a control array */
    FormState *form = nullptr;
    vbobj self = nullptr;
    vbobj container = nullptr;                  /* Frame / PictureBox, or none (the form) */
    QPointer<QWidget> w;
    QTimer *timer = nullptr;
    double left = 0, top = 0, width = 0, height = 0;
    double rs_w = -1, rs_h = -1;                /* a PictureBox: the size of its last Resize (none when it is made) */
    bool visible = true, enabled = true, checked = false;
    int tabindex = 0;
    QString tag, caption, shortcut, tooltip;
    std::map<std::string, vb_i32> misc;         /* HelpContextID, OLEDragMode ...: kept, nothing more */
    vbobj btnpic[3] = { nullptr, nullptr, nullptr };   /* Picture, DownPicture, DisabledPicture of a button */
    int value = 0;                              /* CheckBox */
    int interval = 0;
    std::vector<long> itemdata;
    int newindex = -1;
    long back = 0x8000000F, fore = 0x80000012;
    VFont font;
    Gfx *g = nullptr;                           /* PictureBox */
    QAction *act = nullptr;                     /* Menu */
    QMenu *menu = nullptr;
    vbobj picture = nullptr;                    /* Image, PictureBox: a Picture object */
    bool stretch = false, autosize = false, look_done = false, wordwrap = false;
    int alignment = 0;                          /* Label: 0 left, 1 right, 2 center */
    int align = 0;                              /* Align: 1 top, 2 bottom, 3 left, 4 right (PictureBox ...) */
    bool align_keyed = false; double align_key = 0;   /* the place in the .frm: the order of the aligned controls */
    int shape = 0, backstyle = 0, borderstyle = 1, borderwidth = 1, fillstyle = 1;   /* Shape, Line */
    long bordercolor = 0x80000008, fillcolor = 0;
    double x1 = 0, y1 = 0, x2 = 0, y2 = 0;      /* Line */
    int smin = 0, smax = 32767, sval = 0, small = 1, large = 1;   /* scroll bars */
    QString path, pattern = "*.*";              /* DirListBox, FileListBox, DriveListBox (drive) */
    bool f_archive = true, f_hidden = false, f_normal = true, f_readonly = true, f_system = false;
    bool dbl = false;                           /* a double click: no Click on its MouseUp */
    bool causesval = true, added = false;       /* CausesValidation; made by Controls.Add */
    int dragmode = 0, mousepointer = 0;
    vbobj mouseicon = nullptr;                  /* MousePointer 99: the cursor */
    const vbf_ctldef *def = nullptr;
    CDlg *dlg = nullptr;                        /* CommonDialog */
    Ocx *ocx = nullptr;                         /* a control of an .ocx */
    void *ax = nullptr;                         /* an ActiveX control of COM (Windows: vb_ax_create, 15.4) */
    OleState *ole_st = nullptr;                 /* the OLE container control (ole.inc, 15.5) */
    bool axunseen = false;                      /* invisible at run time: no Left Top Visible ... (VB6: 438) */
    bool axhidden = false;                      /* Controls.Add of one without class information: only .Object */
    bool iefresh = false;                       /* Internet Explorer's WebBrowser of a form before it navigates (Windows) */
    bool isie = false;                          /* Internet Explorer's WebBrowser: VB6 never gives it GotFocus or
                                                   ActiveControl (VB6 oracle DEV-26X/focus, f_objev) */
    vbobj uc = nullptr;                         /* a user control (.ctl): its object */
    vbobj bag = nullptr;                        /* Load of an element: the PropertyBag of its ReadProperties */
    bool uc_shown = false;                      /* its Show came (Hide when it goes) */
    bool uc_sized = false;                      /* its first Resize came */
    bool uc_early = false;                      /* its Initialize used the UserControl: Resize before ReadProperties */
    bool uc_loading = false, uc_ready = false;  /* in its ReadProperties / InitProperties; after them */
    DataCtl *data = nullptr;                    /* a Data control */
    QString datafield, datasource;              /* a bound control: DataField, DataSource (a Data control's name) */
    QString wlgroup;                            /* the Group of a WLOption */
    QString datamember;                         /* DataMember: of a data source class (Set DataSource = obj) */
    bool datachanged = false;
    vbobj dsobj = nullptr;                      /* Set DataSource = an object (a Recordset, a class): counted */
    vbobj dsrs = nullptr;                       /* the ADO Recordset it listens to (counted) */
    vbobj dfmt = nullptr;                       /* DataFormat: a StdDataFormat (counted) */
    bool dfmt_on = false;                       /* from the .frm or Set in code: the ADO binding uses it */
};

struct CtlArray { QString name; std::map<int, vbobj> elems; FormState *form = nullptr; };

/* a user control's Initialize running (uctl_make), and whether its code used the UserControl (vbf_form_member): VB6
   makes its window then, and its Resize comes before ReadProperties */
static int uctl_init_depth = 0;
static bool uctl_init_touched = false;
struct FormState {
    vbobj form = nullptr;
    bool ctls_loading = false;
    bool notitle = false;                       /* made with no caption, control box nor Min / Max: no title bar
                                                   (Windows decides it when it makes the window: a caption given later
                                                   adds none - DDFrm's SetWindowText) */                  /* its controls are being made (before Form_Load): the events their
                                                   UserControls raise go nowhere, as VB6's (DEV-UCEVL) */
    const vbf_formdef *def = nullptr;
    QPointer<QWidget> w;
    QPointer<Canvas> canvas;
    QMenuBar *menubar = nullptr;
    bool loaded = false, visible = false, unloading = false, shown_once = false;
    bool activate_pending = false;       /* Show: its Activate is posted (activate_now) */
    bool sizing = false;                        /* the runtime sizes the window: its canvas has the size it set */
    bool in_unload = false;                     /* QueryUnload / Unload are running: Unload Me there does nothing */
    std::vector<vbobj> ctls;                    /* every control object (load order) */
    std::map<std::string, vbobj> byname;        /* lower name -> control, or control array object */
    QString caption, tag;
    double left = 0, top = 0, clientw = 4800, clienth = 3600;
    bool enabled = true, keypreview = false;
    int blocked = 0;                            /* disabled by a modal form shown over it (Show vbModal): Enabled False */
    QPointer<QWidget> ownerw;                   /* its owner (Show vbModal / Show 0, owner): GetWindow GW_OWNER */
    bool whatsthis = false, whatsthisbtn = false;   /* WhatsThisHelp, WhatsThisButton (help.inc) */
    vb_i32 helpctx = 0;                         /* HelpContextID: F1 (help.inc) */
    vbobj focus = nullptr;                      /* ActiveControl (weak: one of ctls) */
    vbobj picture = nullptr;
    bool dbl = false;
    Gfx g;
    VFont font;
    /* the window */
    int bstyle = 2, startpos = 3, wstate = 0;
    bool controlbox = true, minbtn = true, maxbtn = true, taskbar = true, moveable = true;
    double norm_cw = 0, norm_ch = 0;            /* the client size before Minimize/Maximize */
    double winw = 0, winh = 0;                  /* Width, Height as VB6 reports them (twips) */
    /* MDI */
    bool mdi = false, mdichild = false, autoshow = true;
    QPointer<QMdiArea> area;                    /* MDIForm */
    QPointer<QMdiSubWindow> sub;                /* MDI child */
    vbobj active_child = nullptr;               /* MDIForm: ActiveForm (weak) */
    vbobj icon = nullptr;
    int mousepointer = 0;
    vbobj mouseicon = nullptr;
    /* a user control: the control of the form that has it (its Extender) */
    Ctl *host = nullptr;
    std::map<std::string, vbvar> extra;         /* UserControl properties kept as they are set (MaskPicture ...) */
    /* a user control of an .ocx made by LinBASIC (ocxhost.inc, Phase 21.7): its container is a program of COM */
    void *ocx = nullptr;                        /* its site (ocxsrv.c) */
    const vbf_ocx_cb *ocx_cb = nullptr;
    bool ocx_loading = false, ocx_sized = false, ocx_ready = false, ocx_shown = false;
    bool ocx_windowless = false;                /* activated without a window (IOleInPlaceSiteWindowless) */
    bool ocx_down = false;                      /* windowless: a button went down on it (its Click at the button up) */
    /* a property page of an .ocx (ppghost.inc, vbf_formdef.mdi == 3): its site (ocxsrv.c), Changed, SelectedControls */
    void *ppg = nullptr;
    const vbf_ppg_cb *ppg_cb = nullptr;
    bool ppg_changed = false;
    std::vector<vbvar> ppg_sel;
};

static std::vector<vbobj> loaded_forms;          /* the Forms collection (holds a reference each) */
static vbobj active_form;
static bool running;

static void unload_form(vbobj o, int mode);
static void form_show(vbobj o, int modal, vbobj owner = nullptr);
static void modal_native_enable(QWidget *w, bool on);   /* (end of the file: EnableWindow of Windows) */
static void native_frame_move(QWidget *w, int x, int y);   /* (end of the file: SetWindowPos of Windows) */
static bool native_frame_pos(QWidget *w, int *x, int *y);   /* (GetWindowRect of a window that is neither minimized
                                                               nor maximized) */
static void activate_now(vbobj o);
static void monkey_start();
/* user controls (uctl.inc) */
static const vb_class *uctl_class(const char *cls);
static void uctl_load(vbobj o);
static QWidget *uctl_make(Ctl *c, QWidget *parent);
static void uctl_after(Ctl *c);
static vbvar uctl_member(Ctl *c, const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found);
static vbvar uctl_self_member(vbobj o, const std::string &n, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found);
static vbvar udoc_self_member(vbobj o, FormState *st, const std::string &n, bool set, vbvar val, vb_i32 argc, vbvar *argv,
                              int *found);   /* udoc.inc: a user document (Phase 56) */
struct FormState;
static vbvar ppg_self_member(vbobj o, FormState *st, const std::string &n, bool set, vbvar val, vb_i32 argc, vbvar *argv,
                             int *found);   /* ppghost.inc */
static void uctl_geometry(Ctl *c);
static void uctl_visible(Ctl *c);
static void uctl_shown(FormState *st);
static void uctl_release(Ctl *c);
static vbobj uctl_copy_bag(Ctl *src);
static bool uctl_can_focus(Ctl *c);
static QWidget *uctl_focus_widget(Ctl *c);
static Ctl *uctl_inner_focus(Ctl *c);
static bool uctl_access_key(FormState *st, int ascii);
static vbobj new_ctl_object(FormState *st, const vbf_ctldef *d, Kind k, const std::string &type);
/* the Data control (data.inc) */
static void data_load(Ctl *c, const char *const *p);
static QWidget *data_make(Ctl *c, QWidget *parent);
static vbvar data_member(Ctl *c, const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found);
static vbvar bound_member(Ctl *c, const std::string &n, bool set, vbvar val, int *found);
static void data_after_load(FormState *st);
static void adodc_after_load(FormState *st);    /* data.inc: the ADO Data controls open before Form_Load */
static void bound_release(Ctl *c);              /* data.inc: a bound control stops listening */
static void dfmt_from_props(Ctl *c, const char *const *p);   /* data.inc: the DataFormat of the .frm */
static bool ocx_data_aware(Ocx *x);             /* ocx.inc: DataSource ... are the control's own */
static bool ocx_focusable(Ocx *x);              /* ocx.inc: an .ocx control that takes the focus (MaskEdBox) */
static void data_unload(Ctl *c);

static const vbf_formdef *formdef(vbobj o) { return o ? (const vbf_formdef *)o->cls->form : nullptr; }
static FormState *fstate(vbobj o)
{
    o = vb_oid(o);
    if (!o->ext) { FormState *st = new FormState; st->form = o; st->def = formdef(o); o->ext = st; }
    return (FormState *)o->ext;
}

/* ---------------------------------------------------------------- events */
static bool spy_watch = false, spy_events = false;   /* the Spy / Test Container of the IDE (spy.inc, Phase 45) */
static void spy_event(vbobj form, const std::string &name, int argc, vbvar *argv);
static void spy_propchange(Ctl *c, vbvar name);
static void spy_start();
static bool fire(vbobj form, const std::string &name, int argc, vbvar *argv)
{
    const vbf_formdef *d = formdef(form);
    if (!d || vb_errpend) return false;
    if (spy_events) spy_event(form, name, argc, argv);
    for (int i = 0; i < d->nevents; i++)
        if (name == d->events[i].name) {
            vb_oaddref(form);
            d->events[i].fn(form, argc, argv);
            if (vb_errpend) vb_unhandled();     /* an error in an event procedure ends the program */
            vb_orelease(form);
            return true;
        }
    return false;
}

/* WithEvents mText As TextBox, WithEvents f As Form: the handler table is event name -> procedure */
static bool fire_sinks(vbobj self, const char *event, int argc, vbvar *argv)
{
    bool r = false;
    vbobj *ls; const vb_fn **ts;
    vb_i32 ns = vb_sinks_begin(self, &ls, &ts);
    for (vb_i32 k = 0; k < ns && !vb_errpend; k++)
        for (const vb_member *mm = (const vb_member *)ts[k]; mm->name; mm++)
            if (!strcmp(mm->name, event)) {
                mm->fn(ls[k], argc, argv);
                if (vb_errpend) vb_unhandled();
                r = true;
                break;
            }
    vb_sinks_end(ls, ts, ns);
    return r;
}
/* ---------------------------------------------------------------- ObjectEvent of a VBControlExtender
 * WithEvents x As VBControlExtender (a control of Controls.Add): the events of the control that the extender has not
 * itself (GotFocus, LostFocus, Validate, DragDrop, DragOver) come to x_ObjectEvent(Info As EventInfo) - Info.Name as
 * the control's library names it, Info.EventParameters (Item by 0-based number or by name, Count, For Each), and
 * EventParameter.Name / .Value; a Value set goes back to the control (Cancel of BeforeNavigate2). VB6 oracle
 * VB-TESTS/DEV-26X/objev (MR, Discord 2026-12-08). */
#include "ocx_evnames.inc"
struct EvData {
    QString name;
    std::vector<QString> pnames;
    vbvar *argv = nullptr;                      /* the control's arguments while the event runs */
    std::vector<vbvar> vals;                    /* after it: a copy (an Info kept by the program) */
    bool live = true;
    ~EvData() { for (auto &v : vals) vb_vfree(&v); }
    int count() const { return (int)(live ? pnames.size() : vals.size()); }
    vbvar *slot(int i) { return live ? &argv[i] : &vals[(size_t)i]; }
};
struct EvRef { std::shared_ptr<EvData> d; int i; };
static void evref_clear(vbobj o) { delete (EvRef *)o->ext; o->ext = nullptr; }
static EvRef *ER(vbobj o) { return (EvRef *)vb_oid(o)->ext; }
static vbvar evinfo_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vbvar evparams_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vbvar evparam_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vb_i32 evparams_count(vbobj o) { EvRef *r = ER(o); return r ? r->d->count() : 0; }
static vbvar evparams_item(vbobj o, vb_i32 i);
static const vb_class CLS_EVINFO = { "EventInfo", (vb_i32)sizeof(vbobjh), nullptr, nullptr, evref_clear, nullptr, 0, "name",
                                     nullptr, nullptr, nullptr, evinfo_member, nullptr, nullptr };
static const vb_class CLS_EVPARAMS = { "EventParameters", (vb_i32)sizeof(vbobjh), nullptr, nullptr, evref_clear, nullptr, 0,
                                       "item", evparams_count, evparams_item, nullptr, evparams_member, nullptr, nullptr };
static const vb_class CLS_EVPARAM = { "EventParameter", (vb_i32)sizeof(vbobjh), nullptr, nullptr, evref_clear, nullptr, 0,
                                      "value", nullptr, nullptr, nullptr, evparam_member, nullptr, nullptr };
static vbobj ev_obj(const vb_class *cls, const std::shared_ptr<EvData> &d, int i)
{
    vbobj o = vb_onew(cls);
    o->ext = new EvRef{ d, i };
    return o;
}
static vbvar evparams_item(vbobj o, vb_i32 i)
{
    EvRef *r = ER(o);
    if (!r || i < 0 || i >= r->d->count()) return vb_v_empty();
    return vb_vtmp(vb_v_obj(ev_obj(&CLS_EVPARAM, r->d, (int)i)));
}
static vbvar evinfo_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)argc; (void)argv;
    EvRef *r = ER(o);
    std::string n = lower(name);
    *found = 1;
    if (!r) { vb_raise(91); return vb_v_empty(); }
    bool set = kind == VBM_LET || kind == VBM_SET;
    if (n == "name" || n.empty()) { if (set) { vb_raise(383); return vb_v_empty(); } return vstr(r->d->name); }
    if (n == "eventparameters") { if (set) { vb_raise(383); return vb_v_empty(); } return vb_vtmp(vb_v_obj(ev_obj(&CLS_EVPARAMS, r->d, 0))); }
    *found = 0;
    return vb_v_empty();
}
static vbvar evparams_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind;
    EvRef *r = ER(o);
    std::string n = lower(name);
    *found = 1;
    if (!r) { vb_raise(91); return vb_v_empty(); }
    EvData *d = r->d.get();
    if (n == "count") return vb_v_l(d->count());
    if (n == "item" || n.empty()) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbvar k = argv[0];
        int i = -1;
        if ((k.vt & 0xFFF) == VT_BSTR) {        /* by its name (VB6: "URL") */
            QString s = qs(vb_v2s(k));
            for (int j = 0; j < d->count() && j < (int)d->pnames.size(); j++)
                if (!d->pnames[(size_t)j].compare(s, Qt::CaseInsensitive)) { i = j; break; }
        } else i = (int)vb_v2l(k);              /* 0-based: Item(0) is the first one */
        if (vb_errpend) return vb_v_empty();
        if (i < 0 || i >= d->count()) {         /* DISP_E_BADINDEX, as VB6's -2147352565 */
            vb_raise_full((vb_i32)0x8002000B, vs(QString()), vs(QString("Invalid index.")));
            return vb_v_empty();
        }
        return vb_vtmp(vb_v_obj(ev_obj(&CLS_EVPARAM, r->d, i)));
    }
    *found = 0;
    return vb_v_empty();
}
static vbvar evparam_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    EvRef *r = ER(o);
    std::string n = lower(name);
    *found = 1;
    if (!r) { vb_raise(91); return vb_v_empty(); }
    EvData *d = r->d.get();
    bool set = kind == VBM_LET || kind == VBM_SET;
    if (n == "name") {
        if (set) { vb_raise(383); return vb_v_empty(); }
        return vstr(r->i < (int)d->pnames.size() ? d->pnames[(size_t)r->i] : QString());
    }
    if (n == "value" || n.empty()) {
        if (r->i >= d->count()) return vb_v_empty();
        vbvar *s = d->slot(r->i);
        if (set) { if (argc) vb_vset(s, argv[argc - 1]); return vb_v_empty(); }   /* back to the control (ByRef) */
        return vb_vtmp(*s);
    }
    *found = 0;
    return vb_v_empty();
}
/* the event's name and its parameters as the control's library names them: an ActiveX control of COM from its type
   information (com.c), a control of LinBASIC Studio from ocx_evnames.inc, else the name the runtime fires */
static std::shared_ptr<EvData> ev_data(Ctl *c, const char *event, int argc, vbvar *argv)
{
    auto d = std::make_shared<EvData>();
    d->name = QString::fromUtf8(event);
    d->argv = argv;
    QStringList ps;
    char buf[2048];
    bool got = false;
    if (c->ax && vb_ax_evnames(c->ax, event, buf, (int)sizeof buf)) {   /* "Name\0p1\0p2\0\0" */
        const char *p = buf;
        d->name = QString::fromUtf8(p);
        for (p += strlen(p) + 1; *p; p += strlen(p) + 1) ps << QString::fromUtf8(p);
        got = true;
    }
    if (!got) {
        std::string t = lower(c->type.c_str());
        for (const OcxEvName *e = OCX_EVNAMES; e->type; e++)
            if (t == e->type && !strcmp(event, e->lname)) {
                d->name = QString::fromUtf8(e->name);
                if (*e->params) ps = QString::fromUtf8(e->params).split(',');
                break;
            }
    }
    for (int i = 0; i < argc; i++) d->pnames.push_back(i < ps.size() ? ps[i] : QString());
    return d;
}
static bool ext_own_event(const char *e)        /* the events of the VBControlExtender itself */
{
    return !strcmp(e, "gotfocus") || !strcmp(e, "lostfocus") || !strcmp(e, "validate") || !strcmp(e, "dragdrop") ||
           !strcmp(e, "dragover");
}
static bool fire_objectevent(Ctl *c, const char *event, int argc, vbvar *argv)
{
    vbobj self = c->self;
    if (!self || !vb_oid(self)->sinks || ext_own_event(event)) return false;
    bool r = false;
    std::shared_ptr<EvData> d;
    vbobj *ls; const vb_fn **ts;
    vb_i32 ns = vb_sinks_begin(self, &ls, &ts);
    for (vb_i32 k = 0; k < ns && !vb_errpend; k++) {
        const vb_member *oe = nullptr;
        bool own = false;                       /* the listener has a handler of that name: not an ObjectEvent */
        for (const vb_member *mm = (const vb_member *)ts[k]; mm->name; mm++) {
            if (!strcmp(mm->name, event)) own = true;
            else if (!strcmp(mm->name, "objectevent")) oe = mm;
        }
        if (!oe || own) continue;
        if (!d) d = ev_data(c, event, argc, argv);
        vbvar a = vb_v_empty();
        vb_vset(&a, vb_v_obj(ev_obj(&CLS_EVINFO, d, 0)));
        oe->fn(ls[k], 1, &a);
        vb_vfree(&a);
        if (vb_errpend) vb_unhandled();
        r = true;
    }
    vb_sinks_end(ls, ts, ns);
    if (d) {                                    /* an Info the program keeps: the values as they are now */
        for (int i = 0; i < argc; i++) { vbvar v = vb_v_empty(); vb_vset(&v, argv[i]); d->vals.push_back(v); }
        d->live = false;
        d->argv = nullptr;
    }
    return r;
}

static bool data_filling;
static void dde_changed(Ctl *c);
static bool fire_ctl(Ctl *c, const char *event, int argc = 0, vbvar *argv = nullptr)
{
    if (!c->form) return false;
    if (c->kind == K_USER && c->form->ctls_loading) return false;   /* (a UserControl's RaiseEvent before Form_Load) */
    if (!strcmp(event, "change")) dde_changed(c);   /* an item of a DDE source: its Automatic links (dde.inc) */
    /* a bound control the program or the user changed (not the Data control filling it) */
    if (!data_filling && !c->datafield.isEmpty() && (!strcmp(event, "change") || (c->kind == K_CHECK && !strcmp(event, "click"))))
        c->datachanged = true;
    /* a control a BindingCollection binds: its Text / Value changed (PropertyChanged; VB6 oracle f_dfmt) */
    if (vb_dbhooks.prop_changed && (!strcmp(event, "change") || (c->kind == K_CHECK && !strcmp(event, "click"))) &&
        (c->kind == K_TEXT || c->kind == K_COMBO || c->kind == K_CHECK))
        vb_dbhooks.prop_changed(c->self, c->kind == K_CHECK ? "value" : "text");
    std::string n = lower(c->name.toUtf8().constData()) + "_" + event;
    std::vector<vbvar> a;
    if (c->index >= 0) a.push_back(vb_v_i((vb_i16)c->index));
    for (int i = 0; i < argc; i++) a.push_back(argv[i]);
    vb_i32 m = vb_mark();
    vbobj self = c->self;
    vb_oaddref(self);
    bool r = fire(c->form->form, n, (int)a.size(), a.data());
    for (int i = 0; i < argc; i++) argv[i] = a[i + (c->index >= 0 ? 1 : 0)];
    if (fire_sinks(self, event, argc, argv)) r = true;
    if (fire_objectevent(c, event, argc, argv)) r = true;   /* WithEvents x As VBControlExtender */
    vb_orelease(self);
    vb_release(m);
    return r;
}

static std::string ev_prefix(vbobj form) { const vbf_formdef *d = formdef(form); return d && d->mdi == 2 ? "usercontrol_" : d && d->mdi == 3 ? "propertypage_" : d && d->mdi == 4 ? "userdocument_" : d && d->mdi ? "mdiform_" : "form_"; }
static bool fire_form(vbobj form, const char *event, int argc = 0, vbvar *argv = nullptr)
{
    vb_i32 m = vb_mark();
    bool r = fire(form, ev_prefix(form) + event, argc, argv);
    vbobj self = vb_oid(form);
    if (self && self->sinks) {
        vb_oaddref(self);
        if (fire_sinks(self, event, argc, argv)) r = true;
        vb_orelease(self);
    }
    vb_release(m);
    return r;
}

/* ---------------------------------------------------------------- the form window */
/* the menu bar of a form: 20 pixels high, as in Windows 7, whatever the style (the frame of VB6 counts it so:
 * Height - ScaleHeight 870 of a sizable form, f_win); the height of the style differs from one style to another
 * (the vista style of Windows: a pixel or two more, t21 geo), and the client area would not have the size set */
static const int MENU_PX = 20;
class FormMenuBar : public QMenuBar {
public:
    explicit FormMenuBar(QWidget *p) : QMenuBar(p) { setNativeMenuBar(false); }
    QSize sizeHint() const override { return QSize(QMenuBar::sizeHint().width(), MENU_PX); }
    QSize minimumSizeHint() const override { return QSize(QMenuBar::minimumSizeHint().width(), MENU_PX); }
    int heightForWidth(int) const override { return MENU_PX; }
};
static void form_activated_ax(vbobj form);
class FormWidget : public QWidget {
public:
    vbobj form;
    explicit FormWidget(vbobj f) : QWidget(nullptr), form(f) {}
protected:
    void resizeEvent(QResizeEvent *e) override;
    void changeEvent(QEvent *e) override
    {
        QWidget::changeEvent(e);
        if (e->type() == QEvent::ActivationChange && isActiveWindow()) form_activated_ax(form);
    }
    void closeEvent(QCloseEvent *e) override
    {
        FormState *st = fstate(form);
        if (st->unloading) { e->accept(); return; }
        e->ignore();
        unload_form(form, 0);                   /* vbFormControlMenu */
    }
};

static int border_px(Ctl *c);
static void line_geometry(Ctl *c);
static void align_layout(FormState *st);
void FormWidget::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    FormState *st = fstate(form);
    if (st->mdi) align_layout(st);
}
static bool aligning;
static void align_layout(FormState *st);
static double propn(const char *const *props, const char *name, double dflt);
static void image_show(Ctl *c);
static void ctl_geometry(Ctl *c)
{
    if (c->kind == K_LINE) { line_geometry(c); return; }
    if (c->align && c->form && !aligning) { align_layout(c->form); return; }
    /* a drop-down ComboBox and the DriveListBox: the height comes from the font, not from the .frm */
    if ((c->kind == K_COMBO && (!c->def || propn(c->def->props, "Style", 0) != 1)) || c->kind == K_DRIVE)
        c->height = c->font.size <= 10 ? 315 : std::ceil(QFontMetrics(qfont(c->font)).height() * 1.4) * TPP;
    /* to the nearest pixel, as VB6 (MulDiv): a UserControl's Extender.Move of ScaleX(px, vbPixels, vbContainerSize)
       gives 4454.93 twips for 297 pixels; a PictureBox 4000 twips wide is 267 pixels, 263 inside (VB6 oracle DEV-22/twips) */
    if (c->w) c->w->setGeometry((int)std::lround(c->left / TPP), (int)std::lround(c->top / TPP), (int)std::lround(c->width / TPP), (int)std::lround(c->height / TPP));
    if (c->g) gfx_resize(c->g, (int)std::lround(c->width / TPP) - 2 * border_px(c), (int)std::lround(c->height / TPP) - 2 * border_px(c));
    if (c->kind == K_IMAGE && c->stretch) image_show(c);   /* (an enhanced metafile drawn at the new size) */
    if (c->kind == K_USER) uctl_geometry(c);    /* its Resize */
    if (c->ocx) ocx_resized(c);                 /* a CoolBar: its bands */
    if (c->kind == K_OLE) ole_resized(c);       /* an object in place: its window follows */
    /* a PictureBox: its Resize when its size changes, at once (VB6 oracle DEV-22/picrs: not when it is made, not for
       Left / Top or ScaleMode, also hidden; SimplyVBUnit's runner places its panels' controls in picLeftPanel_Resize) */
    if (c->kind == K_PICTURE && c->form) {
        if (c->rs_w < 0) { c->rs_w = c->width; c->rs_h = c->height; }
        else if (c->width != c->rs_w || c->height != c->rs_h) {
            c->rs_w = c->width; c->rs_h = c->height;
            fire_ctl(c, "resize");
        }
    }
}

/* ---------------------------------------------------------------- design-time properties */
static bool prop(const char *const *props, const char *name, QString *out)
{
    for (int i = 0; props && props[i]; i += 2)
        if (!strcasecmp(props[i], name)) { if (out) *out = QString::fromUtf8(props[i + 1] + 1); return true; }
    return false;
}
static double propn(const char *const *props, const char *name, double dflt)
{
    QString v;
    if (!prop(props, name, &v)) return dflt;
    bool ok; double d = v.toDouble(&ok);
    return ok ? d : dflt;
}
static long propc(const char *const *props, const char *name, long dflt)
{
    QString v;
    if (!prop(props, name, &v)) return dflt;
    bool ok; double d = v.toDouble(&ok);
    return ok ? norm_color(d) : dflt;
}
static void font_from_props(VFont *f, const char *const *props)
{
    QString v;
    if (prop(props, "Font.Name", &v)) f->name = v;
    f->size = real_size(propn(props, "Font.Size", f->size));
    if (prop(props, "Font.Charset", &v)) { f->charset = v.toInt(); f->cs_given = true; }
    f->weight = (int)propn(props, "Font.Weight", f->weight);
    f->bold = f->weight >= 600;
    f->italic = propn(props, "Font.Italic", f->italic ? -1 : 0) != 0;
    f->underline = propn(props, "Font.Underline", f->underline ? -1 : 0) != 0;
    f->strike = propn(props, "Font.Strikethrough", f->strike ? -1 : 0) != 0;
}
static void gfx_from_props(Gfx *g, const char *const *p, double twips_w, double twips_h)
{
    g->pw = (int)(twips_w / TPP); g->ph = (int)(twips_h / TPP);
    g->scalemode = (int)propn(p, "ScaleMode", 1);
    gfx_rescale(g);
    if (g->scalemode == 0) {
        g->sl = propn(p, "ScaleLeft", 0); g->st = propn(p, "ScaleTop", 0);
        g->sw = propn(p, "ScaleWidth", g->pw * TPP); g->sh = propn(p, "ScaleHeight", g->ph * TPP);
    }
    g->autoredraw = propn(p, "AutoRedraw", 0) != 0;
    g->drawwidth = (int)propn(p, "DrawWidth", 1);
    g->drawstyle = (int)propn(p, "DrawStyle", 0);
    g->drawmode = (int)propn(p, "DrawMode", 13);
    g->fillstyle = (int)propn(p, "FillStyle", 1);
    g->fillcolor = propc(p, "FillColor", 0);
    g->fonttransparent = propn(p, "FontTransparent", -1) != 0;
    g->cx = g->cy = 0;
    g->img = QImage();
    gfx_resize(g, g->pw, g->ph);
}

static Kind kind_of(const std::string &cls, std::string *type)
{
    std::string t = cls.substr(cls.find('.') == std::string::npos ? 0 : cls.find('.') + 1);
    *type = t;
    static const std::map<std::string, Kind> m = {
        { "CommandButton", K_COMMAND }, { "Label", K_LABEL }, { "TextBox", K_TEXT }, { "CheckBox", K_CHECK },
        { "OptionButton", K_OPTION }, { "ListBox", K_LIST }, { "ComboBox", K_COMBO }, { "Timer", K_TIMER },
        { "Frame", K_FRAME }, { "PictureBox", K_PICTURE }, { "Menu", K_MENU },
        { "Image", K_IMAGE }, { "Shape", K_SHAPE }, { "Line", K_LINE }, { "HScrollBar", K_HSCROLL }, { "VScrollBar", K_VSCROLL },
        { "DriveListBox", K_DRIVE }, { "DirListBox", K_DIR }, { "FileListBox", K_FILE },
        { "CommonDialog", K_DIALOG }, { "Data", K_DATA }, { "OLE", K_OLE } };
    /* the Windowless Controls (MSWLESS.OCX, Phase 29): the intrinsic controls with the members of the .ocx (wless.inc) */
    if (cls.size() > 8 && lower(cls.substr(0, 8).c_str()) == "mswless.") {
        static const std::map<std::string, Kind> wl = {
            { "wltext", K_TEXT }, { "wlframe", K_FRAME }, { "wlcommand", K_COMMAND }, { "wlcheck", K_CHECK },
            { "wloption", K_OPTION }, { "wlcombo", K_COMBO }, { "wllist", K_LIST }, { "wlhscroll", K_HSCROLL },
            { "wlvscroll", K_VSCROLL } };
        auto w = wl.find(lower(t.c_str()));
        if (w != wl.end()) {
            static const char *const names[] = { "WLText", "WLFrame", "WLCommand", "WLCheck", "WLOption", "WLCombo",
                                                 "WLList", "WLHScroll", "WLVScroll" };
            for (const char *nm : names) if (lower(nm) == w->first) *type = nm;
            return w->second;
        }
    }
    auto it = m.find(t);
    /* (Phase 62: the intrinsic names only for VB's own controls - MSForms.TextBox, MSForms.CheckBox ... of FM20.DLL are
       controls of COM, VB-TESTS/DEV-62/x_fm20; CommonDialog keeps its library MSComDlg) */
    size_t dot = cls.find('.');
    if (it != m.end() && it->second != K_DIALOG && dot != std::string::npos && lower(cls.substr(0, dot).c_str()) != "vb")
        it = m.end();
    if (it == m.end()) return uctl_class(cls.c_str()) ? K_USER : ocx_type(t) ? K_OCX : K_OTHER;
    return it->second;
}

/* ---------------------------------------------------------------- controls: widgets */
static Ctl *C(vbobj o) { return (Ctl *)vb_oid(o)->ext; }
static QListWidget *LW(Ctl *c) { return qobject_cast<QListWidget *>(c->w.data()); }

/* ListBox Columns: 0 one column scrolled up and down; n > 0 snaking columns (n of them in the width of the list),
 * scrolled sideways (robot: BrionWordSearch sets List1.Columns = 2 ... 6) */
static void list_columns(QListWidget *lw, int n)
{
    if (!lw) return;
    if (n <= 0) {
        lw->setWrapping(false);
        lw->setFlow(QListView::TopToBottom);
        lw->setGridSize(QSize());
        lw->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        lw->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        return;
    }
    lw->setFlow(QListView::TopToBottom);
    lw->setWrapping(true);
    lw->setResizeMode(QListView::Adjust);
    lw->setUniformItemSizes(true);
    lw->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    lw->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    int w = lw->viewport()->width();
    if (w < n) w = lw->width() - 2 * lw->frameWidth();
    lw->setGridSize(QSize(qMax(1, w / n), lw->fontMetrics().height() + 2));
}
static QComboBox *CB(Ctl *c) { return qobject_cast<QComboBox *>(c->w.data()); }

static void set_text(Ctl *c, const QString &t, bool fire_change)
{
    if (c->kind == K_TEXT) {
        if (auto *le = qobject_cast<QLineEdit *>(c->w.data())) {
            if (le->text() == t) return;
            QSignalBlocker b(le);
            le->setText(t);
            le->setCursorPosition(0);               /* VB6: SelStart = 0 after Text = ... */
        } else if (auto *pe = qobject_cast<QPlainTextEdit *>(c->w.data())) {
            QString q = QString(t).replace(QStringLiteral("\r\n"), QStringLiteral("\n")).replace('\r', '\n');
            if (pe->toPlainText() == q) return;
            QSignalBlocker b(pe);
            pe->setPlainText(q);
        }
        if (fire_change) fire_ctl(c, "change");
    } else if (c->kind == K_COMBO) {
        auto *cb = qobject_cast<QComboBox *>(c->w.data());
        if (!cb || cb->currentText() == t) return;
        if (!cb->isEditable()) {                /* a Dropdown List: the text must be one of its items */
            int i = cb->findText(t, Qt::MatchFixedString);
            if (i < 0) { if (!t.isEmpty()) vb_raise(383); return; }
            QSignalBlocker b(cb);
            cb->setCurrentIndex(i);
            return;
        }
        QSignalBlocker b(cb);
        QSignalBlocker b2(cb->lineEdit());
        int i = cb->findText(t, Qt::MatchFixedString | Qt::MatchCaseSensitive);
        if (i >= 0) cb->setCurrentIndex(i);    /* the text of an item: that item is the ListIndex, as in VB6 */
        else cb->setCurrentIndex(-1);
        cb->setEditText(t);
        if (fire_change) fire_ctl(c, "change");
    }
}

static QString get_text(Ctl *c)
{
    if (auto *le = qobject_cast<QLineEdit *>(c->w.data())) return le->text();
    if (auto *pe = qobject_cast<QPlainTextEdit *>(c->w.data())) return pe->toPlainText().replace('\n', QStringLiteral("\r\n"));
    if (auto *cb = qobject_cast<QComboBox *>(c->w.data())) return cb->currentText();
    if (auto *lw = qobject_cast<QListWidget *>(c->w.data())) return lw->currentRow() >= 0 ? lw->currentItem()->text() : QString();
    return QString();
}

static void ctl_geometry(Ctl *c);
/* a Label wraps its text at its width; AutoSize without WordWrap makes it one line, as wide as the text */
/* the text a Label shows: with UseMnemonic (the default) & marks the access key, && is an & */
/* a Label breaks its lines between words only, as VB6's (DrawText DT_WORDBREAK): Qt would break after "/", "-" ...
   too ("http://vbaccelerator.com" of vbAccelerator's ImageList tester: VB6 clips the word, Qt showed "http://"), so a
   WORD JOINER (U+2060, no width) follows such a letter that another letter follows */
static const QChar WJ(0x2060);
static QString no_inner_breaks(const QString &t)
{
    static const QString after = QStringLiteral("/-\\?!%}])>.,;:|+=");
    QString o;
    o.reserve(t.size() + 8);
    for (int i = 0; i < t.size(); i++) {
        o += t[i];
        if (i + 1 < t.size() && after.contains(t[i]) && !t[i + 1].isSpace()) o += WJ;
    }
    return o;
}
static QString label_shown(Ctl *c)
{
    if (c->def && propn(c->def->props, "UseMnemonic", -1) == 0) return no_inner_breaks(c->caption);
    QString t;
    const QString &s = c->caption;
    for (int i = 0; i < s.size(); i++) {
        if (s[i] == '&') { if (i + 1 < s.size() && s[i + 1] == '&') { t += '&'; i++; } continue; }
        t += s[i];
    }
    if (marlett(c->font)) return marlett_text(t);
    return no_inner_breaks(t);
}
/* the caption a button shows (Marlett's letters as shapes) */
static QString btn_text(Ctl *c) { return marlett(c->font) ? marlett_text(c->caption) : c->caption; }
static void label_style(Ctl *c, QLabel *l)
{
    if (!l) return;
    l->setAlignment((c->alignment == 1 ? Qt::AlignRight : c->alignment == 2 ? Qt::AlignHCenter : Qt::AlignLeft) | Qt::AlignTop);
    l->setWordWrap(!(c->autosize && !c->wordwrap));
}
/* Label.AutoSize: the size of the caption (WordWrap: the width stays, the height follows the text) */
static void label_fit(Ctl *c)
{
    if (c->kind != K_LABEL || !c->autosize || !c->w) return;
    QFontMetrics fm(qfont(c->font));
    bool wrap = c->wordwrap;
    int b = c->def && propn(c->def->props, "BorderStyle", 0) ? 2 : 0;
    QString t = label_shown(c);
    int wpx, hpx;
    if (!wrap) {
        QStringList lines = t.split('\n');
        wpx = 0;
        for (const QString &ln : lines) wpx = std::max(wpx, fm.horizontalAdvance(QString(ln).remove('\r')));
        hpx = fm.height() * (int)lines.size();
    } else {
        wpx = std::max(1, (int)(c->width / TPP) - b);
        hpx = fm.boundingRect(QRect(0, 0, wpx, 100000), Qt::TextWordWrap, t).height();
    }
    c->width = (wpx + b) * TPP;
    c->height = std::max(hpx + b, fm.height() + b) * TPP;
    ctl_geometry(c);
}

static void apply_look(Ctl *c)
{
    if (!c->w) return;
    if (c->kind == K_SHAPE || c->kind == K_LINE) { c->w->update(); return; }
    if (c->kind == K_USER) return;              /* a user control: its look is its own (ReadProperties) */
    QWidget *w = c->w;
    /* the font again only when it changed: each setFont on a shown widget looks the font up (robot: FontSelector
     * sets ForeColor on 2400 labels, each in a font of its own - a minute) */
    QFont nf = qfont(c->font);
    bool newfont = !c->look_done || !(w->font() == nf) || w->font().pointSizeF() != nf.pointSizeF();
    if (newfont) w->setFont(nf);
    if (newfont && (c->kind == K_COMMAND || c->kind == K_CHECK || c->kind == K_OPTION))
        if (auto *ab = qobject_cast<QAbstractButton *>(w)) { QString t = btn_text(c); if (ab->text() != t) ab->setText(t); }
    QPalette pal = w->palette();
    QColor b = qcolor(c->back), f = fore_on(c->fore, c->back);
    switch (c->kind) {
    case K_TEXT: case K_LIST: case K_COMBO:
        pal.setColor(QPalette::Base, b); pal.setColor(QPalette::Text, f);
        /* a ListBox with Enabled False: its items in the gray text of the system whatever ForeColor says, on its
           BackColor (VB6 on Windows 7: axisdj's FixtureList, ForeColor &HC0C0C0 on &H404040) */
        if (c->kind == K_LIST) pal.setColor(QPalette::Disabled, QPalette::Text, QApplication::palette().color(QPalette::Disabled, QPalette::Text));
        break;
    case K_COMMAND:
        /* VB6 paints BackColor only on a graphical button (Style = 1); a standard one keeps the
         * button face of the system (Blanker: BackColor black on a black form) */
        if (c->def && propn(c->def->props, "Style", 0) == 1) pal.setColor(QPalette::Button, b);
        else pal = QApplication::palette();
        break;
    case K_PICTURE:
        break;
    default:
        pal.setColor(QPalette::Window, b); pal.setColor(QPalette::WindowText, f);
        w->setAutoFillBackground(!(c->kind == K_LABEL && c->backstyle == 0));   /* BackStyle 0: transparent */
        break;
    }
    if (!(pal == w->palette())) w->setPalette(pal);
    if (c->look_done && newfont) label_fit(c);  /* a new font; at load the size of the .frm stands */
    c->look_done = true;
}


static Qt::CursorShape pointer_shape(int v)
{
    static const Qt::CursorShape shapes[] = { Qt::ArrowCursor, Qt::ArrowCursor, Qt::CrossCursor, Qt::IBeamCursor, Qt::ArrowCursor,
        Qt::SizeAllCursor, Qt::SizeBDiagCursor, Qt::SizeVerCursor, Qt::SizeFDiagCursor, Qt::SizeHorCursor, Qt::UpArrowCursor,
        Qt::WaitCursor, Qt::ForbiddenCursor, Qt::BusyCursor, Qt::WhatsThisCursor, Qt::SizeAllCursor };
    return v > 0 && v < 16 ? shapes[v] : Qt::ArrowCursor;
}

/* ---------------------------------------------------------------- Picture objects (LoadPicture, .Picture) */
struct Pic {
    QImage img; int type = 0;                   /* type: 0 none, 1 bitmap, 3 icon, 4 enhanced metafile */
    vb_i32 gdi = 0; bool own = false;           /* OleCreatePictureIndirect of a bitmap of the program: that bitmap
                                                   (Handle, its bits: a DIB section), owned with fPictureOwnsHandle */
    std::shared_ptr<QPicture> vec;              /* an EMF of CloseEnhMetaFile: its drawing as vectors (img: at 96 dpi) */
    QPointF vorg;                               /* where img's top left corner is in vec */
};
static bool pic_vec(const Pic *p) { return p && p->vec; }
/* a vector picture into dst, the whole of it (Image Stretch, PaintPicture): the lines stay lines at any size */
static void pic_draw_vec(QPainter &p, const Pic *pc, const QRectF &src, const QRectF &dst)
{
    if (!pc->vec || src.width() == 0 || src.height() == 0) return;
    p.save();
    p.setClipRect(dst.normalized(), Qt::IntersectClip);
    p.translate(dst.topLeft());
    p.scale(dst.width() / src.width(), dst.height() / src.height());
    p.translate(-src.topLeft() - pc->vorg);
    p.drawPicture(0, 0, *pc->vec);
    p.restore();
}
static std::map<vb_i32, Pic *> pic_handles;    /* the Handle of a Picture: for SelectObject, GetObject (winapi_gui.inc) */
static vb_i32 pic_handle(Pic *p) { vb_i32 h = (vb_i32)(((quintptr)p >> 4) & 0x7FFFFFFF); pic_handles[h] = p; return h; }
static Pic *pic_of(vbobj o);
static Pic *pic_of_value(vbvar v)
{
    if (v.vt != VT_DISPATCH || !v.u.o) return nullptr;
    return pic_of(v.u.o);
}
static void pic_sync(Pic *p);                   /* (after winapi_gui.inc) */
static const QImage *image_of_value(vbvar v)
{
    if (v.vt != VT_DISPATCH || !v.u.o) return nullptr;
    Pic *p = pic_of(v.u.o);
    if (p) pic_sync(p);                         /* (PaintPicture of a DIB section's picture: its bits now) */
    return p ? &p->img : nullptr;
}
static vbvar pic_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static void pic_gdi_drop(Pic *p);               /* (an owned bitmap goes with its picture: winapi_gui.inc) */
static bool pic_gdi(Pic *p);                    /* the picture is still over its bitmap */
static void pic_sync(Pic *p);                   /* img from the bitmap's bits */
static void pic_clear(vbobj o)
{
    Pic *p = (Pic *)o->ext;
    pic_gdi_drop(p);
    for (auto it = pic_handles.begin(); it != pic_handles.end(); ) it = it->second == p ? pic_handles.erase(it) : std::next(it);
    delete p; o->ext = nullptr;
}
static void pic_init(vbobj o) { if (!o->ext) o->ext = new Pic; }
static const vb_class CLS_PIC = { "Picture", (vb_i32)sizeof(vbobjh), pic_init, nullptr, pic_clear, nullptr, 0, "handle",
                                  nullptr, nullptr, nullptr, pic_member, nullptr };
extern "C" const vb_class *vbf_cls_stdpicture(void) { return &CLS_PIC; }
static long himetric(int px) { return std::lround(px * 2540.0 / 96.0); }   /* sizes of pictures: HiMetric */
static vbvar pic_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    Pic *p = (Pic *)vb_oid(o)->ext;
    std::string n = lower(name);
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (n == "width") return vb_v_l((vb_i32)(p->type ? himetric(p->img.width()) : 0));
    if (n == "height") return vb_v_l((vb_i32)(p->type ? himetric(p->img.height()) : 0));
    if (n == "type") return vb_v_i((vb_i16)p->type);
    if (n == "handle") return vb_v_l(!p->type ? 0 : pic_gdi(p) ? p->gdi : pic_handle(p));   /* (VB6: the hBmp) */
    if (n == "hpal") return vb_v_l(0);
    *found = 0;
    return vb_v_empty();
}
static vbobj new_pic(const QImage &img, int type)
{
    vbobj o = vb_onew(&CLS_PIC);
    Pic *p = (Pic *)o->ext; p->img = img; p->type = img.isNull() ? 0 : type;
    return o;
}
static Pic *pic_of(vbobj o) { o = vb_oid(o); return o && o->cls == &CLS_PIC ? (Pic *)o->ext : nullptr; }
/* a StdPicture of an object of COM (RC6's cCairoSurface.Picture - axisdj's vbButton: UserControl.Picture = Srf.Picture)
   as a Picture of the runtime: its pixels at 96 dpi (com.c / comhost.c in Wine); nullptr when it is none */
static vbobj pic_from_com(vbobj o)
{
    o = vb_oid(o);
    vb_i32 w = 0, h = 0; vb_u32 *px = nullptr;
    if (!o || !vb_is_com(o) || !vb_com_picbits(o, &w, &h, &px)) return nullptr;
    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    bool opaque = true;
    for (int y = 0; y < h; y++) {
        memcpy(img.scanLine(y), px + (size_t)y * w, (size_t)w * 4);
        for (int x = 0; x < w && opaque; x++) if ((px[(size_t)y * w + x] >> 24) != 255) opaque = false;
    }
    free(px);
    return new_pic(img.convertToFormat(opaque ? QImage::Format_RGB32 : QImage::Format_ARGB32), opaque ? 1 : 3);
}
extern "C" void vbos_ci_path(char *p);
static QString native(const QString &path)
{
#ifdef _WIN32
    return path;
#else
    QString r = path; r.replace('\\', '/');
    QByteArray b = r.toUtf8();
    vbos_ci_path(b.data());                     /* names without case, as on Windows (LoadPicture "Mask.BMP") */
    return QString::fromUtf8(b);
#endif
}
static vbobj loadpicture_hook(vbs path, vb_i32 has)
{
    ensure_app();
    if (!has || path.len == 0) return new_pic(QImage(), 0);
    QString f = native(qs(path));
    if (!QFileInfo::exists(f)) { vb_raise(53); return nullptr; }
    QImage img(f);
    if (img.isNull()) img.load(f, "BMP");                      /* .dib, .rle: bitmaps by another name */
    if (img.isNull()) { vb_raise(481); return nullptr; }       /* Invalid picture */
    QString suf = QFileInfo(f).suffix().toLower();
    return new_pic(img.convertToFormat(img.hasAlphaChannel() ? QImage::Format_ARGB32 : QImage::Format_RGB32), suf == "ico" || suf == "cur" ? 3 : 1);
}
static vbobj picture_data_hook(const char *data, vb_i32 n, vb_i32 type)
{
    ensure_app();
    QImage img = QImage::fromData(QByteArray(data, n), type == 3 ? "ICO" : "BMP");
    if (img.isNull()) return nullptr;
    return new_pic(img.convertToFormat(type == 3 ? QImage::Format_ARGB32 : QImage::Format_RGB32), type);
}
static vbobj picture_get(vbobj *slot);
/* MousePointer: a shape, or 99 = vbCustom: the picture of MouseIcon */
static void apply_pointer(QWidget *w, int mp, vbobj icon)
{
    if (!w) return;
    Pic *p = pic_of(icon);
    if (mp == 99 && p && p->type) w->setCursor(QCursor(QPixmap::fromImage(p->img)));
    else if (mp && mp != 99) w->setCursor(pointer_shape(mp));
    else w->unsetCursor();
}
static vbvar mouseicon_member(vbobj *slot, QWidget *w, int mp, bool set, vbvar val)
{
    if (!set) return vb_vtmp(vb_v_obj(picture_get(slot)));
    vbobj np = val.vt == VT_DISPATCH ? vb_oid(val.u.o) : nullptr;
    if (np) vb_oaddref(np);
    if (*slot) vb_orelease(*slot);
    *slot = np;
    apply_pointer(w, mp, np);
    return vb_v_empty();
}
static void savepicture_hook(vbobj pic, vbs path)
{
    Pic *p = pic_of(pic);
    if (!p || !p->type) { vb_raise(481); return; }
    if (!p->img.save(native(qs(path)), "BMP")) vb_raise(75);
}
static QImage frx_image(const char *const *props, const char *name)
{
    QString v;
    if (!prop(props, name, &v) || v.isEmpty()) return QImage();
    QImage img = QImage::fromData(QByteArray::fromHex(v.toLatin1()));
    /* an icon (or a GIF) keeps its transparent part, as in VB6 */
    return img.convertToFormat(img.hasAlphaChannel() ? QImage::Format_ARGB32 : QImage::Format_RGB32);
}
/* the Picture of a control: 3 (vbPicTypeIcon) for an icon */
static int frx_pictype(const char *const *props, const char *name)
{
    QString v;
    if (!prop(props, name, &v) || v.size() < 8) return 1;
    QString h = v.left(8).toLower();
    return h == "00000100" || h == "00000200" ? 3 : 1;
}

/* ---------------------------------------------------------------- Shape, Line */
/* a CheckBox or OptionButton with Style = 1 - Graphical: a button that stays down while it is on, its Picture and
   Caption in it, as VB6 draws it (vbAccelerator's DDFrm demo: the drop-down arrow beside a TextBox); the whole of it
   takes the click */
template <class B> class VbGraphical : public B {
public:
    using B::B;
    bool graphical = false;
protected:
    bool hitButton(const QPoint &pos) const override { return graphical ? this->rect().contains(pos) : B::hitButton(pos); }
    void paintEvent(QPaintEvent *e) override
    {
        if (!graphical) { B::paintEvent(e); return; }
        QStylePainter p(this);
        QStyleOptionButton o;
        o.initFrom(this);
        o.rect = this->rect();
        o.text = this->text();
        o.icon = this->icon();
        o.iconSize = this->iconSize();
        o.features = QStyleOptionButton::None;
        if (this->isDown() || this->isChecked()) o.state |= QStyle::State_Sunken | QStyle::State_On;
        else o.state |= QStyle::State_Raised;
        p.drawControl(QStyle::CE_PushButton, o);
    }
};
typedef VbGraphical<QCheckBox> VbCheck;
typedef VbGraphical<QRadioButton> VbOption;
/* a graphical CommandButton (Style 1) as VB6 draws it: the picture centred, the caption under it, the two
 * together centred up and down, a half pixel downwards (VB6 oracle DEV-13/btn1, GitHub issue #3) */
static Ctl *ctl_of_widget(QObject *w);
static bool focus_to(FormState *st, Ctl *c, bool events, bool user);
static bool can_focus(Ctl *c);
class VbButton : public QPushButton {
public:
    using QPushButton::QPushButton;
    QPixmap pic;
protected:
    /* its access key (&Go): Click, then the focus, as VB6 (oracle VB-TESTS/DEV-62b/axkeys "mnem": Command1_Click, then
       Command1_GotFocus) - Qt only clicks it, later (animateClick) (Phase 62b) */
    bool event(QEvent *e) override
    {
        if (e->type() == QEvent::Shortcut && !static_cast<QShortcutEvent *>(e)->isAmbiguous() && isEnabled()) {
            QPointer<VbButton> self(this);
            click();
            Ctl *c = self ? ctl_of_widget(self) : nullptr;
            if (c && c->form && c->form->loaded && can_focus(c)) focus_to(c->form, c, true, true);
            return true;
        }
        return QPushButton::event(e);
    }
    void paintEvent(QPaintEvent *e) override
    {
        if (pic.isNull()) { QPushButton::paintEvent(e); return; }
        QStylePainter p(this);
        QStyleOptionButton o;
        initStyleOption(&o);
        o.text.clear();
        o.icon = QIcon();
        p.drawControl(QStyle::CE_PushButtonBevel, o);
        QString t = text();
        int th = t.isEmpty() ? 0 : fontMetrics().height(), pw = pic.width(), ph = pic.height();
        int d = isDown() ? 1 : 0;
        int y = (height() - ph - th + 1) / 2 + d;
        p.drawPixmap((width() - pw) / 2 + d, y, pic);
        if (th) {
            p.setPen(palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::ButtonText));
            p.drawText(QRect(d, y + ph, width(), th), Qt::AlignHCenter | Qt::AlignTop | Qt::TextShowMnemonic, t);
        }
        if (hasFocus()) {
            QStyleOptionFocusRect f;
            f.initFrom(this);
            f.rect = rect().adjusted(4, 4, -4, -4);
            p.drawPrimitive(QStyle::PE_FrameFocusRect, f);
        }
    }
};

class ShapeWidget : public QWidget {
public:
    vbobj self;
    ShapeWidget(vbobj o, QWidget *parent) : QWidget(parent), self(o) { setAttribute(Qt::WA_TransparentForMouseEvents); }
protected:
    void paintEvent(QPaintEvent *) override
    {
        Ctl *c = C(self);
        if (!c) return;
        QPainter p(this);
        int bw = c->borderstyle ? c->borderwidth : 0;
        QRectF r = QRectF(rect()).adjusted(bw / 2.0, bw / 2.0, -bw / 2.0 - (bw ? 0 : 0), -bw / 2.0);
        if (c->shape == 1 || c->shape == 3 || c->shape == 5) {      /* square, circle, rounded square */
            double side = std::min(r.width(), r.height());
            r = QRectF(r.center().x() - side / 2, r.center().y() - side / 2, side, side);
        }
        static const Qt::PenStyle pens[] = { Qt::NoPen, Qt::SolidLine, Qt::DashLine, Qt::DotLine, Qt::DashDotLine, Qt::DashDotDotLine, Qt::SolidLine };
        QPen pen(qcolor(c->bordercolor), std::max(1, c->borderwidth), pens[std::min(6, std::max(0, c->borderstyle))]);
        auto draw = [&](const QBrush &b, const QPen &pn) {
            p.setBrush(b); p.setPen(pn);
            switch (c->shape) {
            case 2: case 3: p.drawEllipse(r); break;
            case 4: case 5: { double rr = std::min(r.width(), r.height()) / 6; p.drawRoundedRect(r, rr, rr); break; }
            default: p.drawRect(r); break;
            }
        };
        if (c->backstyle) draw(QBrush(qcolor(c->back)), Qt::NoPen);
        static const Qt::BrushStyle fills[] = { Qt::SolidPattern, Qt::NoBrush, Qt::HorPattern, Qt::VerPattern, Qt::BDiagPattern, Qt::FDiagPattern, Qt::CrossPattern, Qt::DiagCrossPattern };
        QBrush fill(qcolor(c->fillcolor), fills[std::min(7, std::max(0, c->fillstyle))]);
        draw(fill, c->borderstyle ? pen : QPen(Qt::NoPen));
    }
};

static Gfx *container_gfx(Ctl *c)
{
    if (c->container && C(c->container) && C(c->container)->g) return C(c->container)->g;
    return &c->form->g;
}
class LineWidget : public QWidget {
public:
    vbobj self;
    QPointF a, b;                               /* the ends inside the widget */
    LineWidget(vbobj o, QWidget *parent) : QWidget(parent), self(o) { setAttribute(Qt::WA_TransparentForMouseEvents); }
protected:
    void paintEvent(QPaintEvent *) override
    {
        Ctl *c = C(self);
        if (!c || !c->borderstyle) return;
        QPainter p(this);
        static const Qt::PenStyle pens[] = { Qt::NoPen, Qt::SolidLine, Qt::DashLine, Qt::DotLine, Qt::DashDotLine, Qt::DashDotDotLine, Qt::SolidLine };
        p.setPen(QPen(qcolor(c->bordercolor), std::max(1, c->borderwidth), pens[std::min(6, std::max(0, c->borderstyle))]));
        p.drawLine(a, b);
    }
};
static void line_geometry(Ctl *c)
{
    auto *lw = dynamic_cast<LineWidget *>(c->w.data());
    if (!lw) return;
    Gfx *g = container_gfx(c);
    double ax = px_x(g, c->x1), ay = px_y(g, c->y1), bx = px_x(g, c->x2), by = px_y(g, c->y2);
    int m = std::max(1, c->borderwidth);
    int l = (int)std::floor(std::min(ax, bx)) - m, t = (int)std::floor(std::min(ay, by)) - m;
    int r = (int)std::ceil(std::max(ax, bx)) + m, btm = (int)std::ceil(std::max(ay, by)) + m;
    lw->setGeometry(l, t, r - l + 1, btm - t + 1);
    lw->a = QPointF(ax - l, ay - t); lw->b = QPointF(bx - l, by - t);
    lw->update();
}

/* ---------------------------------------------------------------- scroll bars */
static QScrollBar *SB(Ctl *c) { return qobject_cast<QScrollBar *>(c->w.data()); }
static int sdir(Ctl *c) { return c->smax >= c->smin ? 1 : -1; }
static void scroll_sync(Ctl *c)
{
    QScrollBar *sb = SB(c);
    if (!sb) return;
    QSignalBlocker b(sb);
    sb->setRange(0, std::abs(c->smax - c->smin));
    sb->setSingleStep(c->small); sb->setPageStep(c->large);
    sb->setValue(std::abs(c->sval - c->smin));
}
static void scroll_set(Ctl *c, int v)
{
    if (v < std::min(c->smin, c->smax) || v > std::max(c->smin, c->smax)) { vb_raise(380); return; }
    if (v == c->sval) return;
    c->sval = v;
    scroll_sync(c);
    fire_ctl(c, "change");
}

/* ---------------------------------------------------------------- DriveListBox, DirListBox, FileListBox */
static QString shown_path(const QString &p) { return QDir::toNativeSeparators(p); }
static QStringList sorted_ci(QStringList l) { std::sort(l.begin(), l.end(), [](const QString &a, const QString &b) { int r = a.compare(b, Qt::CaseInsensitive); return r ? r < 0 : a < b; }); return l; }
static QStringList dir_subs(Ctl *c)
{
    QDir d(c->path);
    QStringList subs = d.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    return sorted_ci(subs);
}
static QStringList dir_parents(Ctl *c)             /* the root first, the current folder last */
{
    QStringList out;
    QDir d(c->path);
    out.prepend(d.absolutePath());
    while (d.cdUp()) out.prepend(d.absolutePath());
    return out;
}
static void dir_fill(Ctl *c)
{
    auto *lw = qobject_cast<QListWidget *>(c->w.data());
    if (!lw) return;
    QSignalBlocker b(lw);
    lw->clear();
    QStringList par = dir_parents(c);
    int depth = 0;
    for (const QString &p : par) {
        QString nm = QDir(p).dirName();
        if (nm.isEmpty()) nm = shown_path(p);
        lw->addItem(QString(depth * 2, ' ') + nm);
        depth++;
    }
    for (const QString &s : dir_subs(c)) lw->addItem(QString(depth * 2, ' ') + s);
    lw->setCurrentRow(par.size() - 1);
}
static void dir_setpath(Ctl *c, const QString &path)
{
    QString p = native(path);
    QFileInfo fi(QDir(c->path).absoluteFilePath(p));
    if (!fi.exists() || !fi.isDir()) { vb_raise(76); return; }   /* Path not found */
    QString np = QDir::cleanPath(fi.absoluteFilePath());
    if (np == c->path) return;
    c->path = np;
    dir_fill(c);
    fire_ctl(c, "change");
}
static QStringList file_names(Ctl *c)
{
    QDir d(c->path);
    QDir::Filters f = QDir::Files | QDir::NoDotAndDotDot;
    if (c->f_hidden) f |= QDir::Hidden;
    if (c->f_system) f |= QDir::System;
    QStringList pats = c->pattern.split(';', Qt::SkipEmptyParts);
    for (auto &x : pats) x = x.trimmed();
    d.setNameFilters(pats.isEmpty() ? QStringList("*") : pats);
    QStringList out;
    for (const QFileInfo &fi : d.entryInfoList(f)) {
        if (!c->f_readonly && !fi.isWritable()) continue;
        out << fi.fileName();
    }
    return sorted_ci(out);
}
static void file_fill(Ctl *c)
{
    auto *lw = qobject_cast<QListWidget *>(c->w.data());
    if (!lw) return;
    QSignalBlocker b(lw);
    lw->clear();
    lw->addItems(file_names(c));
    c->itemdata.assign(lw->count(), 0);
}
static QString drive_of(const QString &root)
{
    QString r = root;
    if (r.size() >= 2 && r[1] == ':') return r.left(2).toLower();   /* Windows: c: */
    return r;
}
static void drive_fill(Ctl *c)
{
    auto *cb = qobject_cast<QComboBox *>(c->w.data());
    if (!cb) return;
    QSignalBlocker b(cb);
    cb->clear();
    QStringList roots;
    for (const QStorageInfo &si : QStorageInfo::mountedVolumes())
        if (si.isValid() && si.isReady()) {
            QString rp = si.rootPath();
            if (rp == "/" || rp.startsWith("/media/") || rp.startsWith("/mnt/") || rp.startsWith("/run/media/") || (rp.size() >= 2 && rp[1] == ':'))
                if (!roots.contains(rp)) roots << rp;
        }
    if (roots.isEmpty()) roots << QDir::rootPath();
    std::sort(roots.begin(), roots.end());
    for (const QString &r : roots) cb->addItem(drive_of(r));
    c->itemdata.assign(cb->count(), 0);
    c->path = drive_of(QDir::rootPath());
    int i = cb->findText(c->path);
    cb->setCurrentIndex(i < 0 ? 0 : i);
}

static const char *const PROP_KEY = "vbctl";
/* ---------------------------------------------------------------- ActiveX controls of COM (15.4)
 * A control of an .ocx the runtime does not have: on Windows the control itself (com.c: AtlAxWin of atl.dll) in a
 * window of its own under a native widget at its place; its members (but those of the Extender) go to it, its events
 * to the event procedures of the form. Elsewhere, or when it cannot be made: the box. */
class AxWidget : public QWidget {
public:
    Ctl *ctl;
    bool unseen = false;                        /* invisible at run time (ScriptControl ...) */
    AxWidget(Ctl *c, QWidget *parent) : QWidget(parent), ctl(c) {
        setAttribute(Qt::WA_NativeWindow);
        setAttribute(Qt::WA_DontCreateNativeAncestors);
    }
    void setVisible(bool v) override { QWidget::setVisible(v && !unseen); }
protected:
    void resizeEvent(QResizeEvent *e) override {
        QWidget::resizeEvent(e);
        if (ctl && ctl->ax) { qreal r = devicePixelRatioF(); vb_ax_move(ctl->ax, (int)std::lround(width() * r), (int)std::lround(height() * r)); }
    }
};
static void ax_event(void *ctx, const char *name, vb_i32 argc, vbvar *argv) { fire_ctl((Ctl *)ctx, name, argc, argv); }
static bool focus_to(FormState *st, Ctl *c, bool events, bool user);
static void tab_move(FormState *st, bool back);
static bool can_focus(Ctl *c);
/* the focus went into the window of an ActiveX control (a click, Tab of the control), or Tab was pressed in it: later,
   from the event loop (the hooks of com.c run inside the messages of Windows) */
static void ax_focus_event(void *ctx, int what)
{
    vbobj self = ((Ctl *)ctx)->self;
    vb_oaddref(self);
    post([self, what]() {
        Ctl *c = C(self);
        if (c && c->form && c->form->loaded) {
            if (what == 1) { if (c->form->focus != self && !c->isie) focus_to(c->form, c, true, true); }
            else if (what == 4) { if (c->form->focus != self && can_focus(c)) focus_to(c->form, c, true, true); }   /* (its mnemonic) */
            else if (what == 5) {               /* (the mnemonic of a control that acts like a label: the next one) */
                std::vector<Ctl *> v;
                for (vbobj o : c->form->ctls) { Ctl *k = C(o); if (can_focus(k) && propn(k->def->props, "TabStop", -1) != 0) v.push_back(k); }
                std::stable_sort(v.begin(), v.end(), [](Ctl *x, Ctl *y) { return x->tabindex < y->tabindex; });
                Ctl *to = nullptr;
                for (Ctl *k : v) if (k->tabindex > c->tabindex) { to = k; break; }
                if (!to && !v.empty()) to = v[0];
                if (to) focus_to(c->form, to, true, true);
            }
            else if (c->form->focus == self) tab_move(c->form, what == 3);
        }
        vb_orelease(self);
    });
}
static void ax_attach(Ctl *c)
{
    QString clsid;
    auto *w = dynamic_cast<AxWidget *>(c->w.data());
    if (!w || !c->def || !prop(c->def->props, "_LbClsid", &clsid)) return;
    qreal r = w->devicePixelRatioF();
    vb_ax_extender(c->self);                    /* (its Extender while it loads: ReadProperties) */
    c->ax = vb_ax_create(clsid.toUtf8().constData(), c->def->props, (void *)w->winId(),
                         (int)std::lround(w->width() * r), (int)std::lround(w->height() * r));
    if (!c->ax) return;
    c->isie = clsid.contains("8856F961-340A-11D0-A96B-00C04FD705A2", Qt::CaseInsensitive)
              || clsid.contains("EAB22AC3-30C1-11CF-A7EB-0000C05BAE0B", Qt::CaseInsensitive);
    vb_ax_events(c->ax, ax_event, c);
    vb_ax_focus_events(c->ax, ax_focus_event, c);
    if (vb_ax_invisible(c->ax)) { w->unseen = c->axunseen = true; w->hide(); }
}
static bool ax_extender(const std::string &n)   /* what the Extender of VB6 answers for an ActiveX control */
{
    static const std::set<std::string> ext = { "visible", "left", "top", "width", "height", "move", "container",
        "tabindex", "tabstop", "tooltiptext", "setfocus", "zorder", "helpcontextid", "whatsthishelpid", "dragmode",
        "dragicon", "drag", "causesvalidation", "showwhatsthis", "datafield", "datasource", "datamember", "datachanged" };
    return ext.count(n) != 0;
}

static double wl_num(Ctl *c, const char *name, double dflt);      /* wless.inc */
static void wl_option_clicked(Ctl *c);
static void wl_after(Ctl *c);
static vbvar wl_member(Ctl *c, const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found);
static void make_widget(Ctl *c, QWidget *parent)
{
    QWidget *w = nullptr;
    vbobj self = c->self;
    switch (c->kind) {
    case K_COMMAND: {
        auto *b = new VbButton(c->caption, parent);
        b->setAutoDefault(false);
        QObject::connect(b, &QPushButton::clicked, [self]() { fire_ctl(C(self), "click"); });
        w = b; break;
    }
    case K_LABEL: {
        auto *l = new QLabel(label_shown(c), parent);
        l->setTextFormat(Qt::PlainText);
        w = l;
        label_style(c, l);
        break;
    }
    case K_TEXT: {
        if ((c->wl ? wl_num(c, "MultiLine", 0) : propn(c->def->props, "MultiLine", 0)) != 0) {    /* MultiLine: lines, CR LF between them */
            auto *pe = new QPlainTextEdit(parent);
            int sb = (int)(c->wl ? wl_num(c, "ScrollBars", 0) : propn(c->def->props, "ScrollBars", 0));
            pe->setHorizontalScrollBarPolicy(sb == 1 || sb == 3 ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAlwaysOff);
            pe->setVerticalScrollBarPolicy(sb == 2 || sb == 3 ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAlwaysOff);
            pe->setLineWrapMode(sb == 1 || sb == 3 ? QPlainTextEdit::NoWrap : QPlainTextEdit::WidgetWidth);
            pe->setTabChangesFocus(true);
            pe->setReadOnly(propn(c->def->props, "Locked", 0) != 0);
            QObject::connect(pe, &QPlainTextEdit::textChanged, [self]() { fire_ctl(C(self), "change"); });
            w = pe; break;
        }
        auto *le = new QLineEdit(parent);
        QString pc;
        if (prop(c->def->props, "PasswordChar", &pc) && !pc.isEmpty()) le->setEchoMode(QLineEdit::Password);
        int al = (int)propn(c->def->props, "Alignment", 0);
        if (al) le->setAlignment((al == 1 ? Qt::AlignRight : Qt::AlignHCenter) | Qt::AlignVCenter);
        QObject::connect(le, &QLineEdit::textChanged, [self](const QString &) { fire_ctl(C(self), "change"); });
        w = le; break;
    }
    case K_CHECK: {
        auto *cb = new VbCheck(c->caption, parent);
        cb->graphical = c->def && propn(c->def->props, "Style", 0) == 1;
        QObject::connect(cb, &QCheckBox::clicked, [self](bool on) { Ctl *x = C(self); x->value = on ? 1 : 0; fire_ctl(x, "click"); });
        w = cb; break;
    }
    case K_OPTION: {
        auto *rb = new VbOption(c->caption, parent);
        rb->graphical = c->def && propn(c->def->props, "Style", 0) == 1;
        if (c->wl) {                            /* a WLOption: grouped by its Group (wless.inc) */
            rb->setAutoExclusive(false);
            QObject::connect(rb, &QRadioButton::clicked, [self](bool) { wl_option_clicked(C(self)); });
            w = rb; break;
        }
        QObject::connect(rb, &QRadioButton::clicked, [self](bool) { fire_ctl(C(self), "click"); });
        w = rb; break;
    }
    case K_LIST: {
        auto *lw = new QListWidget(parent);
        int ms = c->def ? (int)propn(c->def->props, "MultiSelect", 0) : 0;   /* 1 Simple, 2 Extended */
        if (ms) lw->setSelectionMode(ms == 1 ? QAbstractItemView::MultiSelection : QAbstractItemView::ExtendedSelection);
        QObject::connect(lw, &QListWidget::itemClicked, [self](QListWidgetItem *) { fire_ctl(C(self), "click"); });
        int cols = c->def ? (int)propn(c->def->props, "Columns", 0) : 0;
        if (cols > 0) {                          /* after the list has its size and font */
            QPointer<QListWidget> pl(lw);
            QTimer::singleShot(0, lw, [pl, cols]() { if (pl) list_columns(pl, cols); });
        }
        w = lw; break;
    }
    case K_COMBO: {
        auto *cb = new QComboBox(parent);
        bool list_only = c->def && propn(c->def->props, "Style", 0) == 2;   /* 2 - Dropdown List: no text box */
        cb->setEditable(!list_only);
        cb->setInsertPolicy(QComboBox::NoInsert);
        QObject::connect(cb, QOverload<int>::of(&QComboBox::activated), [self](int) {
            Ctl *x = C(self); auto *b = x ? CB(x) : nullptr;
            if (b && b->lineEdit()) b->lineEdit()->selectAll();   /* Windows: the text of a chosen item is selected (axisdj) */
            fire_ctl(C(self), "click");
        });
        if (cb->lineEdit() && c->wl)            /* a WLCombo: Change from the user's typing (a chosen item: Click only, w1) */
            QObject::connect(cb->lineEdit(), &QLineEdit::textEdited, [self](const QString &) { fire_ctl(C(self), "change"); });
        else if (cb->lineEdit())
            QObject::connect(cb->lineEdit(), &QLineEdit::textChanged, [self](const QString &) { fire_ctl(C(self), "change"); });
        w = cb; break;
    }
    case K_FRAME:                               /* BorderStyle 0: no border, no caption (the panes of a wizard) */
        if (c->def && propn(c->def->props, "BorderStyle", c->wl ? 0 : 1) == 0) { auto *f = new QFrame(parent); f->setFrameShape(QFrame::NoFrame); w = f; }
        else w = new QGroupBox(c->caption, parent);
        break;
    case K_PICTURE: {
        c->g = new Gfx;
        c->g->font = &c->font;
        c->g->back = c->back; c->g->fore = c->fore;
        bool border = propn(c->def->props, "BorderStyle", 1) != 0;
        double bw = border ? 4 * TPP : 0;
        gfx_from_props(c->g, c->def->props, c->width - bw, c->height - bw);
        auto *cv = new Canvas(c->g, parent);
        c->rs_w = c->width; c->rs_h = c->height;    /* (its Resize only from a change of this size) */
        if (border) { cv->setFrameStyle(QFrame::Panel | QFrame::Sunken); cv->setLineWidth(2); }
        cv->setFocusPolicy(Qt::StrongFocus);
        w = cv; break;
    }
    case K_TIMER: {
        c->timer = new QTimer();
        QObject::connect(c->timer, &QTimer::timeout, [self]() { Ctl *x = C(self); if (x->form && x->enabled && !vbweb_waiting) fire_ctl(x, "timer"); });
        return;
    }
    case K_MENU: return;                       /* made by build_menus */
    case K_USER:
        w = uctl_make(c, parent);
        break;
    case K_DATA:
        data_load(c, c->def ? c->def->props : nullptr);
        w = data_make(c, parent);
        break;
    case K_OLE:
        w = ole_make(c, parent);
        break;
    case K_OCX:
        c->ocx = ocx_new(c);
        w = ocx_make(c, parent);
        if (!w) return;                         /* ImageList, PictureClip: no window */
        break;
    case K_DIALOG: {                            /* no window: the dialogs come with Show... */
        auto *d = c->dlg = new CDlg;
        const char *const *p = c->def->props;
        QString v;
        if (prop(p, "DialogTitle", &v)) d->title = v;
        if (prop(p, "Filter", &v)) d->filter = v;
        if (prop(p, "FileName", &v)) d->filename = v;
        if (prop(p, "InitDir", &v)) d->initdir = v;
        if (prop(p, "DefaultExt", &v)) d->defaultext = v;
        if (prop(p, "FontName", &v)) d->fontname = v;
        d->filterindex = (int)propn(p, "FilterIndex", 0);
        d->flags = (long)propn(p, "Flags", 0);
        d->cancelerror = propn(p, "CancelError", 0) != 0;
        d->color = (long)propn(p, "Color", 0);
        d->fontsize = propn(p, "FontSize", 8.25);
        d->min = (int)propn(p, "Min", 0); d->max = (int)propn(p, "Max", 0);
        if (prop(p, "HelpFile", &v)) d->helpfile = v;
        if (prop(p, "HelpKey", &v)) d->helpkey = v;
        d->helpcommand = (vb_i32)propn(p, "HelpCommand", 0); d->helpcontext = (vb_i32)propn(p, "HelpContext", 0);
        return;
    }
    case K_IMAGE: { auto *l = new QLabel(parent); l->setScaledContents(c->stretch); w = l; break; }
    case K_SHAPE: w = new ShapeWidget(self, parent); break;
    case K_LINE: w = new LineWidget(self, parent); break;
    case K_HSCROLL: case K_VSCROLL: {
        auto *sb = new QScrollBar(c->kind == K_HSCROLL ? Qt::Horizontal : Qt::Vertical, parent);
        sb->setFocusPolicy(Qt::StrongFocus);
        QObject::connect(sb, &QScrollBar::valueChanged, [self](int v) {
            Ctl *x = C(self);
            int nv = x->smin + sdir(x) * v;
            if (nv == x->sval) return;
            x->sval = nv;
            QScrollBar *s = SB(x);
            fire_ctl(x, s && s->isSliderDown() ? "scroll" : "change");
        });
        QObject::connect(sb, &QScrollBar::sliderReleased, [self]() { fire_ctl(C(self), "change"); });
        w = sb; break;
    }
    case K_DRIVE: {
        auto *cb = new QComboBox(parent);
        QObject::connect(cb, QOverload<int>::of(&QComboBox::activated), [self](int i) {
            Ctl *x = C(self); auto *b = CB(x);
            if (!b || i < 0) return;
            if (b->itemText(i) != x->path) { x->path = b->itemText(i); fire_ctl(x, "change"); }
        });
        w = cb; break;
    }
    case K_DIR: {
        auto *lw = new QListWidget(parent);
        QObject::connect(lw, &QListWidget::itemClicked, [self](QListWidgetItem *) { fire_ctl(C(self), "click"); });
        QObject::connect(lw, &QListWidget::itemDoubleClicked, [self](QListWidgetItem *it) {
            Ctl *x = C(self); auto *l = qobject_cast<QListWidget *>(x->w.data());
            if (!l) return;
            int row = l->row(it);
            QStringList par = dir_parents(x), subs = dir_subs(x);
            QString to = row < par.size() ? par[row] : QDir(x->path).absoluteFilePath(subs.value(row - par.size()));
            dir_setpath(x, to);
        });
        w = lw; break;
    }
    case K_FILE: {
        auto *lw = new QListWidget(parent);
        QObject::connect(lw, &QListWidget::itemClicked, [self](QListWidgetItem *) { fire_ctl(C(self), "click"); });
        w = lw; break;
    }
#ifdef _WIN32
    case K_OTHER:
        if (c->def && prop(c->def->props, "_LbClsid", nullptr)) { w = new AxWidget(c, parent); break; }
        w = new QWidget(parent); break;
#endif
    default: w = new QWidget(parent); break;
    }
    c->w = w;
    if (!c->tooltip.isEmpty()) w->setToolTip(c->tooltip);
    if (c->kind == K_HSCROLL || c->kind == K_VSCROLL) scroll_sync(c);
    if (c->def) {                               /* MousePointer and MouseIcon of the designer */
        QImage mi = frx_image(c->def->props, "MouseIcon");
        if (!mi.isNull() && !c->mouseicon) { c->mouseicon = new_pic(mi, 3); vb_oaddref(c->mouseicon); }
    }
    if (c->mousepointer) apply_pointer(w, c->mousepointer, c->mouseicon);
    w->setProperty(PROP_KEY, QVariant::fromValue((qulonglong)(quintptr)self));
    ctl_geometry(c);
    apply_look(c);
    w->setEnabled(c->enabled);
    w->setVisible(c->visible);
    if (c->kind == K_OTHER) ax_attach(c);
}

static void timer_update(Ctl *c)
{
    if (!c->timer) return;
    if (c->enabled && c->interval > 0 && c->form && c->form->loaded) c->timer->start(c->interval);
    else c->timer->stop();
}

/* ---------------------------------------------------------------- the Font object */
struct FontRef { vbobj owner; VFont own; };     /* owner 0: a font of its own (New StdFont) */
static VFont *font_of(vbobj owner);
static void font_changed(vbobj owner);
static vbvar font_own(const VFont &f);
static VFont *font_in(vbobj o);
static vbvar font_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    FontRef *r = (FontRef *)vb_oid(o)->ext;
    VFont *f = r->owner ? font_of(r->owner) : &r->own;
    std::string n = lower(name);
    bool set = kind == VBM_LET || kind == VBM_SET;
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    *found = 1;
    if (!f) { vb_raise(91); return vb_v_empty(); }
    if (n == "name") { if (!set) return vstr(f->name); f->name = qs(vb_v2s(val)); }
    else if (n == "size") { if (!set) return vb_v_c((vb_cy)std::llround(f->size * 10000)); double s = vb_v2d(val); if (s <= 0 || s > 2160) { vb_raise(380); return vb_v_empty(); } f->size = real_size(s); }
    else if (n == "bold") { if (!set) return vb_v_bool(f->bold ? -1 : 0); f->bold = vb_v2bool(val) != 0; f->weight = f->bold ? 700 : 400; }
    else if (n == "italic") { if (!set) return vb_v_bool(f->italic ? -1 : 0); f->italic = vb_v2bool(val) != 0; }
    else if (n == "underline") { if (!set) return vb_v_bool(f->underline ? -1 : 0); f->underline = vb_v2bool(val) != 0; }
    else if (n == "strikethrough") { if (!set) return vb_v_bool(f->strike ? -1 : 0); f->strike = vb_v2bool(val) != 0; }
    else if (n == "weight") { if (!set) return vb_v_i((vb_i16)f->weight); f->weight = vb_v2i(val) > 550 ? 700 : 400; f->bold = f->weight == 700; }
    else if (n == "charset") { if (!set) return vb_v_i((vb_i16)f->charset); f->charset = vb_v2i(val); f->cs_given = true; }
    else if (n == "hfont" && !set) return vb_v_l(font_handle(*f));    /* IFont.hFont: for SelectObject */
    else if (n == "clone" && (kind & VBM_METHOD)) {   /* IFont.Clone f2: a font of its own, the same settings */
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vb_vset(&argv[0], font_own(*f));
        return vb_v_empty();
    }
    else if (n == "isequal" && (kind & VBM_METHOD)) {  /* S_OK (0) or S_FALSE (1) */
        VFont *g = argc && argv[0].vt == VT_DISPATCH ? font_in(vb_oid(argv[0].u.o)) : nullptr;
        return vb_v_l(g && g->name == f->name && g->size == f->size && g->bold == f->bold && g->italic == f->italic &&
                      g->underline == f->underline && g->strike == f->strike && g->charset == f->charset ? 0 : 1);
    }
    /* IFont.SetRatio / SetHdc / AddRefHfont / ReleaseHfont (fafalone's ucShellBrowse): nothing to do here */
    else if ((n == "setratio" || n == "sethdc" || n == "addrefhfont" || n == "releasehfont") && (kind & VBM_METHOD))
        return vb_v_empty();
    else { *found = 0; return vb_v_empty(); }
    if (r->owner) font_changed(r->owner);
    return vb_v_empty();
}
static void font_clear(vbobj o) { FontRef *r = (FontRef *)o->ext; if (r) { if (r->owner) vb_orelease(r->owner); delete r; } o->ext = nullptr; }
static void font_init(vbobj o) { if (!o->ext) o->ext = new FontRef{ nullptr, VFont() }; }
static const vb_class CLS_FONT = { "Font", (vb_i32)sizeof(vbobjh), font_init, nullptr, font_clear, nullptr, 0, "name",
                                   nullptr, nullptr, nullptr, font_member, nullptr };
static vbvar font_object(vbobj owner)
{
    vbobj o = vb_onew(&CLS_FONT);
    FontRef *r = (FontRef *)o->ext;
    r->owner = owner; vb_oaddref(owner);
    return vb_vtmp(vb_v_obj(o));
}
static vbvar font_own(const VFont &f)            /* a new font of its own with f's settings (IFont.Clone) */
{
    vbobj o = vb_onew(&CLS_FONT);
    ((FontRef *)o->ext)->own = f;
    return vb_vtmp(vb_v_obj(o));
}
static VFont *font_in(vbobj o)                  /* the settings of a Font object, or null */
{
    if (!o) return nullptr;
    if (o->cls != &CLS_FONT) {
        /* a StdFont of COM (the container's, a client's: Set UCPage1.Font = f of a form of VB6): its settings read
           by its IDispatch, into a copy (only read) */
        if (!vb_is_com(o)) return nullptr;
        static VFont cf;
        vb_i32 m = vb_mark();
        void *stash = vb_err_stash();
        vbvar nm = vb_late_o(o, "Name", VBM_GET, 0, nullptr);
        bool ok = !vb_errpend && nm.vt == VT_BSTR;
        if (ok) {
            VFont f;
            f.name = qs(vb_v2s(nm));
            f.size = vb_v2d(vb_late_o(o, "Size", VBM_GET, 0, nullptr));
            f.weight = (int)vb_v2l(vb_late_o(o, "Weight", VBM_GET, 0, nullptr));
            f.bold = vb_v2bool(vb_late_o(o, "Bold", VBM_GET, 0, nullptr)) != 0;
            if (f.bold && f.weight < 600) f.weight = 700;
            f.italic = vb_v2bool(vb_late_o(o, "Italic", VBM_GET, 0, nullptr)) != 0;
            f.underline = vb_v2bool(vb_late_o(o, "Underline", VBM_GET, 0, nullptr)) != 0;
            f.strike = vb_v2bool(vb_late_o(o, "Strikethrough", VBM_GET, 0, nullptr)) != 0;
            f.charset = (int)vb_v2l(vb_late_o(o, "Charset", VBM_GET, 0, nullptr));
            f.cs_given = true;
            ok = !vb_errpend;
            if (ok) cf = f;
        }
        vb_err_clear_pending();
        vb_err_unstash(stash);
        vb_release(m);
        return ok ? &cf : nullptr;
    }
    FontRef *r = (FontRef *)o->ext;
    return r->owner ? font_of(r->owner) : &r->own;
}
/* New StdFont, New StdPicture (the compiler: Dim f As New StdFont) */
extern "C" const vb_class *vbf_cls_stdfont(void) { return &CLS_FONT; }
/* FontName, FontSize, FontBold ... of forms and controls */
static vbvar font_prop(vbobj owner, VFont *f, const std::string &n, bool set, vbvar val, int *found)
{
    *found = 1;
    if (n == "font") {
        if (!set) return font_object(owner);
        if (val.vt != VT_DISPATCH) {            /* Text1.Font = "Arial": the font's default property (Name) */
            f->name = qs(vb_v2s(val));
            font_changed(owner);
            return vb_v_empty();
        }
        /* Set Text1.Font = f: the control takes the font's settings */
        vbobj fo = val.vt == VT_DISPATCH ? vb_oid(val.u.o) : nullptr;
        VFont *src = font_in(fo);               /* (a StdFont of COM too) */
        if (!src) { vb_raise(13); return vb_v_empty(); }
        if (src != f) *f = *src;
        font_changed(owner);
        return vb_v_empty();
    }
    if (n == "fontname") { if (!set) return vstr(f->name); f->name = qs(vb_v2s(val)); }
    else if (n == "fontsize") { if (!set) return vb_v_f((float)f->size); double s = vb_v2d(val); if (s <= 0 || s > 2160) { vb_raise(380); return vb_v_empty(); } f->size = real_size(s); }
    else if (n == "fontbold") { if (!set) return vb_v_bool(f->bold ? -1 : 0); f->bold = vb_v2bool(val) != 0; f->weight = f->bold ? 700 : 400; }
    else if (n == "fontitalic") { if (!set) return vb_v_bool(f->italic ? -1 : 0); f->italic = vb_v2bool(val) != 0; }
    else if (n == "fontunderline") { if (!set) return vb_v_bool(f->underline ? -1 : 0); f->underline = vb_v2bool(val) != 0; }
    else if (n == "fontstrikethru") { if (!set) return vb_v_bool(f->strike ? -1 : 0); f->strike = vb_v2bool(val) != 0; }
    else { *found = 0; return vb_v_empty(); }
    font_changed(owner);
    return vb_v_empty();
}

/* ---------------------------------------------------------------- focus */
static Ctl *ctl_of_widget(QObject *w)
{
    for (; w; w = w->parent()) {
        QVariant v = w->property(PROP_KEY);
        if (v.isValid()) { vbobj o = (vbobj)(quintptr)v.toULongLong(); return C(o); }
        if (dynamic_cast<FormWidget *>(w)) return nullptr;
    }
    return nullptr;
}
static FormState *form_of_widget(QObject *o)
{
    for (auto *w = qobject_cast<QWidget *>(o); w; w = w->parentWidget()) {
        if (auto *fw = dynamic_cast<FormWidget *>(w)) return fstate(fw->form);
        if (w->isWindow()) return nullptr;      /* a dialog (MsgBox ...) or another window */
    }
    return nullptr;
}
static QWidget *focus_widget(Ctl *c)
{
    if (!c || !c->w) return nullptr;
    if (c->kind == K_USER) return uctl_focus_widget(c);
    if (auto *cb = qobject_cast<QComboBox *>(c->w.data())) return cb->lineEdit() ? (QWidget *)cb->lineEdit() : (QWidget *)cb;
    return c->w;
}
static bool can_focus(Ctl *c)
{
    if (!c->w || !c->visible || !c->enabled) return false;
    if (c->kind == K_USER) {                    /* its own controls, or itself (CanGetFocus) */
        if (!uctl_can_focus(c)) return false;
        for (vbobj p = c->container; p; p = C(p)->container) if (!C(p)->visible || !C(p)->enabled) return false;
        return true;
    }
    switch (c->kind) {
    case K_COMMAND: case K_TEXT: case K_CHECK: case K_OPTION: case K_LIST: case K_COMBO: case K_PICTURE:
    case K_HSCROLL: case K_VSCROLL: case K_DRIVE: case K_DIR: case K_FILE: case K_OLE: break;
    case K_OCX: if (!ocx_focusable(c->ocx)) return false; break;
    case K_OTHER: if (!c->ax || c->axunseen || c->isie || !vb_ax_focusable(c->ax)) return false; break;   /* an ActiveX control */
    default: return false;
    }
    if (propn(c->def->props, "TabStop", -1) == 0 && c->kind != K_PICTURE) return true;
    for (vbobj p = c->container; p; p = C(p)->container) if (!C(p)->visible || !C(p)->enabled) return false;
    return true;
}
static Ctl *first_focusable(FormState *st)
{
    Ctl *best = nullptr;
    for (vbobj o : st->ctls) { Ctl *c = C(o); if (can_focus(c) && (!best || c->tabindex < best->tabindex)) best = c; }
    return best;
}
/* VB6 changes ActiveControl at once; LostFocus and GotFocus come from the message loop (f_ui) */
/* the Validate event of the control that has the focus; true: it may lose it */
static bool validate(Ctl *c)
{
    if (!c || !c->form) return true;
    vbvar a[1] = { vb_v_bool(0) };
    fire_ctl(c, "validate", 1, a);
    return !vb_v2bool(a[0]);
}
/* the focus of Qt, and of the window of an ActiveX control (its own window: Qt does not move the focus into or out
   of it; com.c vb_ax_focus / vb_ax_release_focus) */
static void ax_focus_qt(Ctl *c);
/* the form's window became the active one: the ActiveX control that has the form's focus gets the focus of Windows
   back (Qt gives it to the form's own window when Windows activates it; Phase 62: the keys reach the MSForms TextBox) */
static void form_activated_ax(vbobj form)
{
    FormState *st = fstate(form);
    if (!st || !st->loaded || !st->focus) return;
    Ctl *fc = C(st->focus);
    if (!fc || !fc->ax || fc->form != st) return;
    vbobj fo = st->focus;
    vb_oaddref(fo);
    post([fo]() { Ctl *c = C(fo); if (c && c->ax && c->form && c->form->focus == fo && !vb_ax_has_focus(c->ax)) ax_focus_qt(c); vb_orelease(fo); });
}
static void ax_focus_qt(Ctl *c)
{
    QWidget *w = focus_widget(c);
    if (c && c->ax) {                           /* into the control: the widget of Qt keeps none */
        if (QWidget *fw = QApplication::focusWidget()) if (fw->window() == (w ? w->window() : fw->window())) fw->clearFocus();
        vb_ax_focus(c->ax);
        return;
    }
    if (!w) return;
    if (vb_ax_release_focus((void *)w->window()->winId())) w->clearFocus();   /* (out of a control: Qt again) */
    w->setFocus(Qt::OtherFocusReason);
}
static bool focus_to(FormState *st, Ctl *c, bool events = true, bool user = false)
{
    vbobj old = st->focus, now = c ? c->self : nullptr;
    if (old == now) return true;
    /* Validate: when the user moves the focus (Tab, a click), not with SetFocus (f_misc) */
    if (events && user && old && c && c->causesval && !validate(C(old))) {   /* Cancel: the focus stays */
        if (QWidget *w = focus_widget(C(old))) w->setFocus(Qt::OtherFocusReason);
        return false;
    }
    /* a user control: the control in it that has the focus (or itself), and in it the events
     * VB6 sends (oracle f_uctl2): the old one's LostFocus and ExitFocus, the new one's EnterFocus,
     * then the form's LostFocus / GotFocus of the two, then the new one's own GotFocus */
    Ctl *oc = old ? C(old) : nullptr;
    vbobj old_uc = oc && oc->kind == K_USER ? oc->uc : nullptr, new_uc = c && c->kind == K_USER ? c->uc : nullptr;
    Ctl *oin = old_uc ? uctl_inner_focus(oc) : nullptr;
    Ctl *nin = new_uc ? uctl_inner_focus(c) : nullptr;
    vbobj old_in = oin ? oin->self : nullptr, new_in = nin ? nin->self : nullptr;
    if (new_uc) fstate(new_uc)->focus = new_in;
    st->focus = now;
    ax_focus_qt(c);
    if (!events) return true;
    for (vbobj x : { old, now, old_uc, new_uc, old_in, new_in }) if (x) vb_oaddref(x);
    /* SetFocus to a user control: its EnterFocus before the old one's LostFocus / ExitFocus; the user's click or Tab:
       after them (VB6 oracle tests/forms/f_ucevents, steps 3 and 5) */
    bool enter_first = !user;
    post([old, now, old_uc, new_uc, old_in, new_in, enter_first]() {
        if (new_uc && enter_first) fire_form(new_uc, "enterfocus");
        if (old_uc) {
            if (old_in) { Ctl *i = C(old_in); if (i && i->form) fire_ctl(i, "lostfocus"); }
            else fire_form(old_uc, "lostfocus");
            fire_form(old_uc, "exitfocus");
        }
        if (new_uc && !enter_first) fire_form(new_uc, "enterfocus");
        if (old) { Ctl *o = C(old); if (o && o->form) fire_ctl(o, "lostfocus"); }
        if (now) { Ctl *n = C(now); if (n && n->form) fire_ctl(n, "gotfocus"); }
        if (new_uc) {
            if (new_in) { Ctl *i = C(new_in); if (i && i->form) fire_ctl(i, "gotfocus"); }
            else fire_form(new_uc, "gotfocus");
        }
        for (vbobj x : { old, now, old_uc, new_uc, old_in, new_in }) if (x) vb_orelease(x);
    });
    return true;
}
/* the GotFocus of the first control when its form is activated; a user control: its EnterFocus, the form's GotFocus of
   it, then its own GotFocus or that of the control in it (VB6 oracle tests/forms/f_ucevents) */
static void first_gotfocus(FormState *s, Ctl *first)
{
    if (!first || !first->form || s->focus != first->self) return;
    vbobj uc = first->kind == K_USER ? first->uc : nullptr;
    if (!uc) { fire_ctl(first, "gotfocus"); return; }
    vbobj self = first->self, in = fstate(uc)->focus;
    for (vbobj x : { self, uc, in }) if (x) vb_oaddref(x);
    fire_form(uc, "enterfocus");
    if (Ctl *f = C(self)) if (f->form) fire_ctl(f, "gotfocus");
    if (in) { Ctl *i = C(in); if (i && i->form) fire_ctl(i, "gotfocus"); }
    else fire_form(uc, "gotfocus");
    for (vbobj x : { self, uc, in }) if (x) vb_orelease(x);
}
/* Tab / Shift+Tab: the next control in the tab order (the keys themselves have no events) */
static void tab_move(FormState *st, bool back)
{
    std::vector<Ctl *> v;
    for (vbobj o : st->ctls) { Ctl *c = C(o); if (can_focus(c) && propn(c->def->props, "TabStop", -1) != 0) v.push_back(c); }
    if (v.empty()) return;
    std::stable_sort(v.begin(), v.end(), [](Ctl *a, Ctl *b) { return a->tabindex < b->tabindex; });
    int cur = -1;
    for (size_t i = 0; i < v.size(); i++) if (st->focus == v[i]->self) cur = (int)i;
    int n = (int)v.size();
    int next = cur < 0 ? 0 : back ? (cur + n - 1) % n : (cur + 1) % n;
    focus_to(st, v[next], true, true);
}

/* ---------------------------------------------------------------- keyboard */
static int bypass;                               /* > 0: key events that go to Qt as they are */
static int vk_of_qt(int key, const QString &text)
{
    if (key >= Qt::Key_A && key <= Qt::Key_Z) return 'A' + (key - Qt::Key_A);
    if (key >= Qt::Key_0 && key <= Qt::Key_9) return '0' + (key - Qt::Key_0);
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24) return 112 + (key - Qt::Key_F1);
    switch (key) {
    case Qt::Key_Backspace: return 8; case Qt::Key_Tab: case Qt::Key_Backtab: return 9; case Qt::Key_Return: case Qt::Key_Enter: return 13;
    case Qt::Key_Shift: return 16; case Qt::Key_Control: return 17; case Qt::Key_Alt: return 18; case Qt::Key_Pause: return 19;
    case Qt::Key_CapsLock: return 20; case Qt::Key_Escape: return 27; case Qt::Key_Space: return 32; case Qt::Key_PageUp: return 33;
    case Qt::Key_PageDown: return 34; case Qt::Key_End: return 35; case Qt::Key_Home: return 36; case Qt::Key_Left: return 37;
    case Qt::Key_Up: return 38; case Qt::Key_Right: return 39; case Qt::Key_Down: return 40; case Qt::Key_Print: return 44;
    case Qt::Key_Insert: return 45; case Qt::Key_Delete: return 46; case Qt::Key_Help: return 47; case Qt::Key_NumLock: return 144;
    case Qt::Key_ScrollLock: return 145;
    default: break;
    }
    if (text.size() == 1) {                     /* the US keyboard */
        static const char *plain = ";=,-./`[\\]'", *shifted = ":+<_>?~{|}\"";
        static const int codes[] = { 186, 187, 188, 189, 190, 191, 192, 219, 220, 221, 222 };
        static const char *digits_sh = ")!@#$%^&*(";
        char ch = text[0].toLatin1();
        if (ch) {
            if (const char *p = strchr(plain, ch)) return codes[p - plain];
            if (const char *p = strchr(shifted, ch)) return codes[p - shifted];
            if (const char *p = strchr(digits_sh, ch)) return '0' + (int)(p - digits_sh);
        }
    }
    return 0;
}
static int shift_of(Qt::KeyboardModifiers m)
{
    return ((m & Qt::ShiftModifier) ? 1 : 0) | ((m & Qt::ControlModifier) ? 2 : 0) | ((m & Qt::AltModifier) ? 4 : 0);
}
static int ascii_of(const QString &text, Qt::KeyboardModifiers m, int vk)
{
    if ((m & Qt::ControlModifier) && vk >= 'A' && vk <= 'Z') return vk & 31;
    if (text.isEmpty()) return 0;
    ushort u = text[0].unicode();
    if (u < 32 || u == 127) return u;
    vb_i32 mk = vb_mark();
    int a = vb_asc(vs(QString(text[0])));
    vb_release(mk);
    return a & 0xFF;
}
static QString char_of(int ascii)
{
    if (ascii < 32) return QString(QChar((ushort)ascii));
    vb_i32 mk = vb_mark();
    QString r = qs(vb_chr(ascii));
    vb_release(mk);
    return r;
}
/* KeyDown / KeyUp: the form first when KeyPreview is on; KeyCode = 0 stops it */
/* the user control itself has the focus (none of its controls): its keys are the UserControl's own KeyDown / KeyPress
   / KeyUp, not events of the Extender; the arrow keys stay the control's, without the form's KeyPreview (VB6 oracle
   tests/forms/f_ucevents) */
static Ctl *key_target(Ctl *c, vbobj *uc, vbobj *preview)
{
    *uc = *preview = nullptr;
    while (c && c->kind == K_USER && c->uc && fstate(c->uc)) {
        FormState *us = fstate(c->uc);
        Ctl *in = us->focus ? C(us->focus) : nullptr;  /* one of its own controls has it: that control's events, */
        QWidget *iw = in ? focus_widget(in) : nullptr;  /* after the user control's own with its KeyPreview */
        if (in && in->form && iw && iw->hasFocus()) { if (us->keypreview) *preview = c->uc; c = in; continue; }
        *uc = c->uc;
        return c;
    }
    return c;
}
static int key_events(FormState *st, Ctl *c, const char *ev, int code, int shift)
{
    vbobj uc, pv;
    Ctl *t = key_target(c, &uc, &pv);
    if ((st->keypreview && !(uc && code >= 37 && code <= 40)) || !c) {
        vbvar a[2] = { vb_v_i((vb_i16)code), vb_v_i((vb_i16)shift) };
        fire_form(st->form, ev, 2, a);
        code = vb_v2i(a[0]);
    }
    if (pv && code) {
        vbvar a[2] = { vb_v_i((vb_i16)code), vb_v_i((vb_i16)shift) };
        fire_form(pv, ev, 2, a);
        code = vb_v2i(a[0]);
    }
    /* the scroll bars of MSWLESS.OCX keep their keys (VB6 oracle DEV-29 w1: no KeyDown of Right) */
    bool wl_keys = t && t->wl && (t->kind == K_HSCROLL || t->kind == K_VSCROLL) && code >= 33 && code <= 40;
    if (t && t->kind == K_OCX && ocx_own_key(t->ocx, code)) wl_keys = true;    /* (DEV-30 f_threed) */
    if (t && t->kind == K_OTHER && t->ax) wl_keys = true;   /* an ActiveX control: its own KeyDown (MSForms: KeyCode As
                                                   ReturnInteger), not the Extender's (Phase 62, DEV-62/x_fm20) */
    if (t && code && t->form && !wl_keys) {
        vbvar a[2] = { vb_v_i((vb_i16)code), vb_v_i((vb_i16)shift) };
        if (uc) fire_form(uc, ev, 2, a);
        else fire_ctl(t, ev, 2, a);
        code = vb_v2i(a[0]);
    }
    return code;
}
static int keypress_events(FormState *st, Ctl *c, int ascii)
{
    vbobj uc, pv;
    Ctl *t = key_target(c, &uc, &pv);
    if (st->keypreview || !c) {
        vbvar a[1] = { vb_v_i((vb_i16)ascii) };
        fire_form(st->form, "keypress", 1, a);
        ascii = vb_v2i(a[0]);
    }
    if (pv && ascii) {
        vbvar a[1] = { vb_v_i((vb_i16)ascii) };
        fire_form(pv, "keypress", 1, a);
        ascii = vb_v2i(a[0]);
    }
    if (t && ascii && t->form && !(t->kind == K_OTHER && t->ax)) {   /* (an ActiveX control: its own KeyPress) */
        vbvar a[1] = { vb_v_i((vb_i16)ascii) };
        if (uc) fire_form(uc, "keypress", 1, a);
        else fire_ctl(t, "keypress", 1, a);
        ascii = vb_v2i(a[0]);
    }
    return ascii;
}
static void deliver(QWidget *w, QEvent::Type t, int key, Qt::KeyboardModifiers m, const QString &text, bool rep = false)
{
    if (!w) return;
    QPointer<QWidget> p(w);
    QKeyEvent e(t, key, m, text, rep);
    bypass++;
    QCoreApplication::sendEvent(w, &e);
    bypass--;
}
/* the keys of a scroll bar (Windows): arrows SmallChange, PgUp/PgDn LargeChange, Home/End Min/Max */
static bool scroll_key(Ctl *c, int vk)
{
    int pos = std::abs(c->sval - c->smin), range = std::abs(c->smax - c->smin);
    switch (vk) {
    case 37: case 38: pos -= c->small; break;
    case 39: case 40: pos += c->small; break;
    case 33: pos -= c->large; break;
    case 34: pos += c->large; break;
    case 36: pos = 0; break;
    case 35: pos = range; break;
    default: return false;
    }
    pos = std::max(0, std::min(range, pos));
    int v = c->smin + sdir(c) * pos;
    if (v != c->sval) { c->sval = v; scroll_sync(c); fire_ctl(c, "change"); }
    return true;
}

/* help.inc */
static void help_f1(FormState *st, Ctl *c);
static bool help_menu_f1(QMenu *m);
static bool help_whatsthis_event(QObject *obj, QEvent *e);
static void help_whatsthis_mode();
static void whatsthis_ctl(Ctl *c, QPoint pt);
static vb_i32 ctl_helpid(Ctl *c, const char *name);
static void dlg_showhelp(Ctl *c);
static void msgbox_help();

/* the button of a form whose Default / Cancel is True (enabled and shown), or none */
static Ctl *form_button(FormState *st, const char *prop)
{
    for (vbobj o : st->ctls) {
        Ctl *c = C(o);
        if (!c || (c->kind != K_COMMAND && !(c->kind == K_OCX && ocx_defcancel(c->ocx))) || c->form != st) continue;
        auto it = c->misc.find(prop);
        vb_i32 on = it != c->misc.end() ? it->second : (c->def ? (vb_i32)propn(c->def->props, prop[0] == 'd' ? "Default" : "Cancel", 0) : 0);
        if (on && c->w && c->w->isEnabled() && c->w->isVisible()) return c;
    }
    return nullptr;
}
static int key_swallowed;                       /* Enter / Esc a button took: its KeyUp is not an event either */

/* one key: the VB6 events, then what the control does with what is left of the key */
static void key_down(FormState *st, int key, Qt::KeyboardModifiers m, const QString &text, int vk, bool rep = false)
{
    if (vk == 9 && !(m & (Qt::ControlModifier | Qt::AltModifier))) { tab_move(st, (m & Qt::ShiftModifier) || key == Qt::Key_Backtab); return; }
    /* Enter clicks the CommandButton that has the focus, else the Default button; Esc the Cancel button. Then the
     * key is no event at all, not even of the form with KeyPreview (VB6 oracle tests/forms/f_enterbtn; Discord:
     * MudCalc, Enter on a focused button did nothing) */
    if ((vk == 13 || vk == 27) && !(m & (Qt::ControlModifier | Qt::AltModifier))) {
        Ctl *fc = st->focus ? C(st->focus) : nullptr;
        Ctl *b = vk == 13 && fc && (fc->kind == K_COMMAND || (fc->kind == K_OCX && ocx_defcancel(fc->ocx))) && fc->w && fc->w->isEnabled()
                 ? fc : form_button(st, vk == 13 ? "default" : "cancel");
        if (b) { key_swallowed = vk; if (b->kind == K_OCX) ocx_press(b->ocx); else fire_ctl(b, "click"); return; }
    }
    if ((m & Qt::AltModifier) && !(m & Qt::ControlModifier) && text.size() == 1 && text[0].isLetterOrNumber()
        && uctl_access_key(st, text[0].toLower().unicode())) return;
    if ((m & Qt::AltModifier) && !(m & Qt::ControlModifier) && key >= Qt::Key_A && key <= Qt::Key_Z
        && uctl_access_key(st, 'a' + (key - Qt::Key_A))) return;
    Ctl *c = st->focus ? C(st->focus) : nullptr;
    QWidget *w = c ? focus_widget(c) : (QWidget *)st->canvas.data();
    QPointer<QWidget> pw(w);
    int code = key_events(st, c, "keydown", vk, shift_of(m));
    if (vb_errpend) return;
    QString t = text;
    int ascii = ascii_of(text, m, vk);
    bool pass = true;
    if (ascii) {
        int na = keypress_events(st, c, ascii);
        if (vb_errpend) return;
        if (!na) pass = false;
        else if (na != ascii) t = char_of(na);
    } else if (!code) pass = false;
    if (pass && vk == 112 && st->loaded && !(m & (Qt::ControlModifier | Qt::AltModifier))) {   /* F1: the help (help.inc) */
        if (!(m & Qt::ShiftModifier)) help_f1(st, c);
        else if (st->whatsthis) help_whatsthis_mode();             /* Shift+F1: What's This */
        return;
    }
    if (pass && pw && st->loaded) {
        if (c && (c->kind == K_HSCROLL || c->kind == K_VSCROLL) && scroll_key(c, vk)) return;
        deliver(pw, QEvent::KeyPress, key, m, t, rep);
    }
}
static void key_up(FormState *st, int key, Qt::KeyboardModifiers m, const QString &text, int vk)
{
    if (vk == 9 && !(m & (Qt::ControlModifier | Qt::AltModifier))) return;
    if (vk == key_swallowed) { key_swallowed = 0; return; }
    Ctl *c = st->focus ? C(st->focus) : nullptr;
    QWidget *w = c ? focus_widget(c) : (QWidget *)st->canvas.data();
    QPointer<QWidget> pw(w);
    key_events(st, c, "keyup", vk, shift_of(m));
    if (!vb_errpend && pw && st->loaded) deliver(pw, QEvent::KeyRelease, key, m, text);
}

/* ---------------------------------------------------------------- mouse
 * VB6: MouseDown, MouseUp, Click; a double click: MouseDown, MouseUp, Click, DblClick, MouseUp.
 * X and Y are in the scale of the form / PictureBox, for other controls in the scale of
 * their container. Click comes from here for the controls that have no Qt click signal. */
static int vb_button(Qt::MouseButtons b)
{
    return ((b & Qt::LeftButton) ? 1 : 0) | ((b & Qt::RightButton) ? 2 : 0) | ((b & Qt::MiddleButton) ? 4 : 0);
}
static int mouse_bypass;
static QPoint cursor_pos;                        /* SetCursorPos / the last mouse event */
static QWidget *widget_at(QPoint gp);

/* X, Y of a mouse or drag event: the scale of a form or PictureBox, for other controls the
 * scale of their container, from the top left corner of the control */
static void coords_of(FormState *st, Ctl *c, QPointF gp, double *x, double *y)
{
    QWidget *cw = c ? c->w.data() : (QWidget *)st->canvas.data();
    QPointF lp = cw ? map_from_global(cw, gp) : QPointF();
    if (c && c->g) { int b = border_px(c); *x = c->g->sl + un_w(c->g, lp.x() - b); *y = c->g->st + un_h(c->g, lp.y() - b); }
    else if (!c) { *x = st->g.sl + un_w(&st->g, lp.x()); *y = st->g.st + un_h(&st->g, lp.y()); }
    else { Gfx *g = container_gfx(c); *x = un_w(g, lp.x()); *y = un_h(g, lp.y()); }
}

/* ---------------------------------------------------------------- drag and drop (DragMode, Drag)
 * VB6's own drag: while a control is dragged, DragOver goes to what is under the cursor
 * (State 0 enter, 1 leave, 2 over) and DragDrop to where it is dropped; no mouse events. */
static vbobj drag_src;                           /* the control being dragged */
static vbobj drag_tgt;                           /* the control or form under it (weak) */
static void target_at(QPoint gp, FormState **tst, Ctl **tc)
{
    *tst = nullptr; *tc = nullptr;
    QWidget *w = widget_at(gp);
    if (!w) return;
    FormState *st = form_of_widget(w);
    if (!st || !st->loaded) return;
    Ctl *c = ctl_of_widget(w);
    if (c && !c->form) c = nullptr;
    *tst = st; *tc = c;
}
static void drag_event(FormState *st, Ctl *c, const char *ev, QPoint gp, int state)
{
    double x, y;
    coords_of(st, c, QPointF(gp), &x, &y);
    vbvar a[4] = { vb_vtmp(vb_v_obj(drag_src)), vb_v_f((float)x), vb_v_f((float)y), vb_v_i((vb_i16)state) };
    int n = state < 0 ? 3 : 4;
    if (c) fire_ctl(c, ev, n, a); else fire_form(st->form, ev, n, a);
}
static void drag_move(QPoint gp)
{
    FormState *tst; Ctl *tc;
    target_at(gp, &tst, &tc);
    vbobj t = tc ? tc->self : tst ? tst->form : nullptr;
    if (t != drag_tgt) {
        if (drag_tgt) {                          /* leave the old target */
            vbobj o = vb_oid(drag_tgt);
            if (o->cls->form) { if (fstate(o)->loaded) drag_event(fstate(o), nullptr, "dragover", gp, 1); }
            else if (C(o) && C(o)->form) drag_event(C(o)->form, C(o), "dragover", gp, 1);
        }
        drag_tgt = t;
        if (t) drag_event(tst, tc, "dragover", gp, 0);
    } else if (t) drag_event(tst, tc, "dragover", gp, 2);
}
static void drag_end(QPoint gp, bool drop)
{
    if (!drag_src) return;
    FormState *tst; Ctl *tc;
    target_at(gp, &tst, &tc);
    if (drop) { if (tst) drag_event(tst, tc, "dragdrop", gp, -1); }
    else if (drag_tgt) drag_move(QPoint(-100000, -100000));   /* cancel: leave */
    vb_orelease(drag_src);
    drag_src = nullptr; drag_tgt = nullptr;
}
static void drag_begin(Ctl *c)
{
    if (drag_src) drag_end(cursor_pos, false);
    drag_src = c->self; vb_oaddref(drag_src);
    /* the first DragOver goes to the dragged control itself, wherever the cursor is (f_misc) */
    drag_tgt = c->self;
    drag_event(c->form, c, "dragover", cursor_pos, 0);
}

static bool mouse_event(QObject *obj, QMouseEvent *me)
{
    if (mouse_bypass) return false;
    /* Qt passes an event that a widget ignores on to its parent as a new event object:
     * the same type, time and place is the same event (VB6: only the control gets it) */
    static QEvent::Type last_t; static quint64 last_ts; static QPointF last_gp;
    if (me->type() == last_t && me->timestamp() == last_ts && ev_gpos(me) == last_gp) return false;
    auto *w = qobject_cast<QWidget *>(obj);
    if (!w) return false;
    FormState *st = form_of_widget(w);
    if (!st || !st->loaded || !st->canvas || !(w == st->canvas || st->canvas->isAncestorOf(w))) return false;
    /* a window of CreateWindowEx (a trackbar of Krool's Slider ...): its mouse is its own, as on Windows - neither the
       UserControl nor the Extender on the form gets a MouseDown of it (the control raises its own events) */
    for (QWidget *p = w; p && p != st->canvas; p = p->parentWidget()) if (p->property("lbapiwnd").toBool()) return false;
    last_t = me->type(); last_ts = me->timestamp(); last_gp = ev_gpos(me);
    cursor_pos = ev_gpos(me).toPoint();
    Ctl *c = ctl_of_widget(w);
    if (c && !c->form) return false;
    if (c && c->kind == K_OCX && ocx_eat_mouse(c->ocx, me)) return true;   /* a CoolBar: a double click on a gripper */
    if (drag_src) {                             /* dragging: DragOver / DragDrop instead of mouse events */
        if (me->type() == QEvent::MouseMove) drag_move(cursor_pos);
        else if (me->type() == QEvent::MouseButtonRelease) { drag_move(cursor_pos); drag_end(cursor_pos, true); }   /* f_misc: over, then drop */
        return true;
    }
    if (c && c->dragmode == 1 && me->type() == QEvent::MouseButtonPress && me->button() == Qt::LeftButton) {
        drag_begin(c);                          /* DragMode = vbAutomatic: no MouseDown */
        return true;
    }
    /* the user control itself (its own surface, not one of its controls): its UserControl_MouseDown / MouseUp / Click
       in its own ScaleMode, as VB6 - the Extender on the form has no mouse events (VB6 oracle tests/forms/f_ucevents;
       Discord, FtaGuy: the clicks of his ModernButton never came) */
    Ctl *ucx = nullptr;                         /* (its Extender: a press gives it the focus, after the MouseDown) */
    FormState *ust = st;
    if (c && c->kind == K_USER && c->uc && fstate(c->uc) && fstate(c->uc)->canvas) { ucx = c; st = fstate(c->uc); c = nullptr; }
    QWidget *cw = c ? c->w.data() : (QWidget *)st->canvas.data();
    if (!cw) return false;
    QPointF lp = map_from_global(cw, ev_gpos(me));
    double x, y;
    coords_of(st, c, ev_gpos(me), &x, &y);
    int button = me->type() == QEvent::MouseMove ? vb_button(me->buttons()) : vb_button(me->button());
    vbvar a[4] = { vb_v_i((vb_i16)button), vb_v_i((vb_i16)shift_of(me->modifiers())), vb_v_f((float)x), vb_v_f((float)y) };
    bool own_click = !c || c->kind == K_LABEL || c->kind == K_IMAGE || c->kind == K_PICTURE || c->kind == K_FRAME ||
                     c->kind == K_TEXT || (c->kind == K_OCX && ocx_clicks(c->ocx));   /* (a TextBox: f_ucevents) */
    bool &dbl = c ? c->dbl : st->dbl;
    auto ev = [&](const char *name, int n) { if (c) fire_ctl(c, name, n, a); else fire_form(st->form, name, n, a); };
    switch (me->type()) {
    case QEvent::MouseButtonPress: {
        dbl = false;
        vbobj ux = ucx ? ucx->self : nullptr;
        if (ux) vb_oaddref(ux);
        ev("mousedown", 4);
        /* the user control itself was pressed: the focus to it (or to the first of its controls), as VB6 - after its
           MouseDown (f_ucevents: Qt gives no focus to its surface) */
        Ctl *x = ux ? C(ux) : nullptr;
        if (x && x->form == ust && ust->loaded && ust->focus != ux && can_focus(x)) focus_to(ust, x, true, true);
        if (ux) vb_orelease(ux);
        break;
    }
    case QEvent::MouseMove: ev("mousemove", 4); break;
    case QEvent::MouseButtonDblClick: dbl = true; ev("dblclick", 0); if (c && c->kind == K_OLE) ole_dblclick(c); break;
    case QEvent::MouseButtonRelease: {
        bool inside = c && c->kind == K_OCX ? ocx_inside(c->ocx, cw, lp.toPoint()) : cw->rect().contains(lp.toPoint());
        if (c && c->kind == K_COMMAND) {        /* a CommandButton: Click comes before MouseUp (f_mouse) */
            QMouseEvent copy(me->type(), ev_pos(me), ev_scenepos(me), ev_gpos(me), me->button(), me->buttons(), me->modifiers());
            copy.setTimestamp(me->timestamp());
            QPointer<QObject> keep(obj);
            mouse_bypass++;
            QCoreApplication::sendEvent(obj, &copy);
            mouse_bypass--;
            if (c->form) ev("mouseup", 4);
            dbl = false;
            return true;
        }
        ev("mouseup", 4);
        /* Click: the left button; on a form any button (f_mouse: a right click) */
        if (own_click && !dbl && inside && (button == 1 || !c) && st->loaded) ev("click", 0);
        dbl = false;
        break;
    }
    default: break;
    }
    return false;
}

/* the keys a user types go through the same way */
static void key_track(QKeyEvent *ke, bool down);   /* GetAsyncKeyState (winapi_gui.inc) */
static Qt::KeyboardModifiers held_synth;      /* Shift / Ctrl / Alt held: from their key events (KeyFilter) */
class KeyFilter : public QObject {
protected:
    bool eventFilter(QObject *obj, QEvent *e) override
    {
        QEvent::Type et = e->type();
        if (et == QEvent::MouseButtonPress || et == QEvent::MouseButtonRelease || et == QEvent::MouseButtonDblClick || et == QEvent::MouseMove)
            return mouse_event(obj, static_cast<QMouseEvent *>(e));
        if (et == QEvent::WhatsThis || et == QEvent::QueryWhatsThis) return help_whatsthis_event(obj, e);
        if (et == QEvent::ApplicationDeactivate) held_synth = Qt::NoModifier;   /* (a key released elsewhere) */
        if (bypass || (et != QEvent::KeyPress && et != QEvent::KeyRelease)) return false;
        if (et == QEvent::KeyPress) {           /* Enter in the text box of a ComboBox keeps its selection, as on Windows
                                                   (Qt's combo deselects it: the chosen item's text, axisdj) */
            int k = static_cast<QKeyEvent *>(e)->key();
            auto *cbx = (k == Qt::Key_Return || k == Qt::Key_Enter) ? qobject_cast<QComboBox *>(obj) : nullptr;
            QLineEdit *le = cbx ? cbx->lineEdit() : nullptr;   /* (the combo is the focus proxy of its text box) */
            if (le && le->hasSelectedText()) {
                int s0 = le->selectionStart(), n = le->selectedText().size();
                QPointer<QLineEdit> lp(le);
                QTimer::singleShot(0, le, [lp, s0, n] { if (lp) lp->setSelection(s0, n); });
            }
        }
        if (!static_cast<QKeyEvent *>(e)->isAutoRepeat()) key_track(static_cast<QKeyEvent *>(e), et == QEvent::KeyPress);
        {                                       /* the Shift / Ctrl / Alt held: SendKeys goes with them (send_one) */
            int k = static_cast<QKeyEvent *>(e)->key();
            Qt::KeyboardModifier mk = k == Qt::Key_Shift ? Qt::ShiftModifier : k == Qt::Key_Control ? Qt::ControlModifier
                                    : k == Qt::Key_Alt ? Qt::AltModifier : Qt::NoModifier;
            if (mk != Qt::NoModifier) { if (et == QEvent::KeyPress) held_synth |= mk; else held_synth &= ~Qt::KeyboardModifiers(mk); }
        }
        if (et == QEvent::KeyPress && static_cast<QKeyEvent *>(e)->key() == Qt::Key_F1)   /* F1 in an open menu */
            if (auto *mn = qobject_cast<QMenu *>(obj)) if (help_menu_f1(mn)) return true;
        if (obj != QApplication::focusWidget()) return false;
        /* (20.20) a window of CreateWindowEx in a form (an Edit in a PictureBox: fafalone's ucShellBrowse's search box)
           takes its keys itself, as on Windows: no KeyDown / KeyPress of the control it is in */
        for (QObject *o = obj; o; o = o->parent()) if (o->property("lbsyswnd").toBool()) return false;
        FormState *st = form_of_widget(obj);
        if (!st || !st->loaded) return false;
        auto *ke = static_cast<QKeyEvent *>(e);
        int vk = vk_of_qt(ke->key(), ke->text());
        if (!vk) return false;
        if (e->type() == QEvent::KeyPress) key_down(st, ke->key(), ke->modifiers(), ke->text(), vk, ke->isAutoRepeat());
        else if (!ke->isAutoRepeat()) key_up(st, ke->key(), ke->modifiers(), ke->text(), vk);
        return true;
    }
};

/* ---------------------------------------------------------------- SendKeys */
struct SKey { int key; int vk; QString text; };
static bool skey_named(const QString &name, SKey *k)
{
    static const std::map<QString, std::pair<int, int>> m = {
        { "BACKSPACE", { Qt::Key_Backspace, 8 } }, { "BS", { Qt::Key_Backspace, 8 } }, { "BKSP", { Qt::Key_Backspace, 8 } },
        { "BREAK", { Qt::Key_Pause, 19 } }, { "CAPSLOCK", { Qt::Key_CapsLock, 20 } }, { "DELETE", { Qt::Key_Delete, 46 } },
        { "DEL", { Qt::Key_Delete, 46 } }, { "DOWN", { Qt::Key_Down, 40 } }, { "END", { Qt::Key_End, 35 } },
        { "ENTER", { Qt::Key_Return, 13 } }, { "ESC", { Qt::Key_Escape, 27 } }, { "HELP", { Qt::Key_Help, 47 } },
        { "HOME", { Qt::Key_Home, 36 } }, { "INSERT", { Qt::Key_Insert, 45 } }, { "INS", { Qt::Key_Insert, 45 } },
        { "LEFT", { Qt::Key_Left, 37 } }, { "NUMLOCK", { Qt::Key_NumLock, 144 } }, { "PGDN", { Qt::Key_PageDown, 34 } },
        { "PGUP", { Qt::Key_PageUp, 33 } }, { "PRTSC", { Qt::Key_Print, 44 } }, { "RIGHT", { Qt::Key_Right, 39 } },
        { "SCROLLLOCK", { Qt::Key_ScrollLock, 145 } }, { "TAB", { Qt::Key_Tab, 9 } }, { "UP", { Qt::Key_Up, 38 } } };
    QString u = name.toUpper();
    auto it = m.find(u);
    if (it != m.end()) {
        k->key = it->second.first; k->vk = it->second.second;
        k->text = k->vk == 8 ? QString("\b") : k->vk == 13 ? QString("\r") : k->vk == 27 ? QString("\x1b") : k->vk == 9 ? QString("\t") : QString();
        return true;
    }
    if (u.size() >= 2 && u[0] == 'F') {
        bool ok; int f = u.mid(1).toInt(&ok);
        if (ok && f >= 1 && f <= 16) { k->key = Qt::Key_F1 + f - 1; k->vk = 111 + f; k->text.clear(); return true; }
    }
    return false;
}
static SKey skey_char(QChar ch, bool *shift)
{
    SKey k; k.text = QString(ch); *shift = false;
    ushort u = ch.unicode();
    if (u >= 'a' && u <= 'z') { k.key = Qt::Key_A + (u - 'a'); k.vk = 'A' + (u - 'a'); }
    else if (u >= 'A' && u <= 'Z') { k.key = Qt::Key_A + (u - 'A'); k.vk = u; *shift = true; }
    else if (u >= '0' && u <= '9') { k.key = Qt::Key_0 + (u - '0'); k.vk = u; }
    else if (u == ' ') { k.key = Qt::Key_Space; k.vk = 32; }
    else {
        k.key = Qt::Key_unknown;
        k.vk = vk_of_qt(Qt::Key_unknown, k.text);
        static const char *shifted = ":+<_>?~{|}\")!@#$%^&*(";
        if (ch.toLatin1() && strchr(shifted, ch.toLatin1())) *shift = true;
        if (!k.vk) k.vk = 0xE7;                 /* VK_PACKET: a character without a key */
    }
    return k;
}

static FormState *key_target_form()
{
    if (active_form && fstate(active_form)->loaded && fstate(active_form)->visible) return fstate(active_form);
    for (auto it = loaded_forms.rbegin(); it != loaded_forms.rend(); ++it) if (fstate(*it)->visible) return fstate(*it);
    return nullptr;
}

/* MsgBox, InputBox: the keys go to the dialog as they are */
static bool to_modal(int key, int mods, const QString &text, bool down, bool up)
{
    QWidget *m = QApplication::activePopupWidget();
    if (!m) m = QApplication::activeModalWidget();
    if (!m) return false;
    Qt::KeyboardModifiers qm;
    if (mods & 1) qm |= Qt::ShiftModifier;
    if (mods & 2) qm |= Qt::ControlModifier;
    if (mods & 4) qm |= Qt::AltModifier;
    QWidget *t = m->focusWidget() ? m->focusWidget() : m;
    if (down) deliver(t, QEvent::KeyPress, key, qm, text);
    t = QApplication::activeModalWidget() == m && m->focusWidget() ? m->focusWidget() : nullptr;
    if (up && t) deliver(t, QEvent::KeyRelease, key, qm, text);
    return true;
}

/* the Shift / Ctrl / Alt the user holds (or keybd_event: winapi_gui.inc): the keys of SendKeys go with them, as on
 * Windows -- Shift+Enter in a TextBox whose KeyPress sends {TAB} moves back, "ab" is typed "AB" (VB6 oracle
 * tests/forms/f_shiftsend; Discord: MudCalc) */
static Qt::KeyboardModifiers held_mods() { return held_synth; }
static int held_bits()
{
    Qt::KeyboardModifiers h = held_mods();
    return ((h & Qt::ShiftModifier) ? 1 : 0) | ((h & Qt::ControlModifier) ? 2 : 0) | ((h & Qt::AltModifier) ? 4 : 0);
}
static void send_one(const SKey &k0, int mods)
{
    SKey k = k0;
    mods |= held_bits();
    if ((mods & 1) && k.text.size() == 1 && k.text[0] >= 'a' && k.text[0] <= 'z') k.text = k.text.toUpper();
    if (to_modal(k.key, mods, k.text, true, true)) return;
    FormState *st = key_target_form();
    if (!st) return;
    if (Ctl *fc = st->focus ? C(st->focus) : nullptr) if (fc->ax && !vb_ax_has_focus(fc->ax) && vb_ax_focusable(fc->ax))
        ax_focus_qt(fc);                        /* (the form's focus is the control's: Windows' too) */
    if (Ctl *fc = st->focus ? C(st->focus) : nullptr) if (fc->ax && vb_ax_has_focus(fc->ax)) {
        /* an ActiveX control has the focus (its own window): the keys of Windows, as VB6's SendKeys */
        vb_ax_sendkey(k.vk, k.text.size() == 1 ? k.text[0].unicode() : 0, mods);
        return;
    }
    Qt::KeyboardModifiers m;
    if (mods & 1) m |= Qt::ShiftModifier;
    if (mods & 2) m |= Qt::ControlModifier;
    if (mods & 4) m |= Qt::AltModifier;
    key_down(st, k.key, m, k.text, k.vk);
    if (vb_errpend) return;
    st = key_target_form();
    if (st) key_up(st, k.key, m, k.text, k.vk);
}
static void send_mod(int which, bool down, int mods)
{
    static const int keys[] = { Qt::Key_Shift, Qt::Key_Control, Qt::Key_Alt }, vks[] = { 16, 17, 18 };
    if (to_modal(keys[which], mods, QString(), down, !down)) return;
    FormState *st = key_target_form();
    if (!st) return;
    if (Ctl *fc = st->focus ? C(st->focus) : nullptr) if (fc->ax && vb_ax_has_focus(fc->ax)) return;   /* (send_one) */
    Qt::KeyboardModifiers m;
    if (mods & 1) m |= Qt::ShiftModifier;
    if (mods & 2) m |= Qt::ControlModifier;
    if (mods & 4) m |= Qt::AltModifier;
    if (down) key_down(st, keys[which], m, QString(), vks[which]);
    else key_up(st, keys[which], m, QString(), vks[which]);
}

static void sendkeys_run(const QString &s)
{
    int i = 0, n = (int)s.size();
    std::function<bool(int)> one;             /* sends one item with the modifiers already down */
    auto with_mods = [&](const SKey &k, int mods, bool shift) {
        int m = mods | (shift ? 1 : 0);
        bool extra = shift && !(mods & 1);
        if (extra) send_mod(0, true, mods | 1);
        send_one(k, m);
        if (extra) send_mod(0, false, mods);
    };
    std::function<bool(int)> item = [&](int mods) -> bool {
        if (i >= n || vb_errpend) return false;
        QChar ch = s[i];
        if (ch == '+' || ch == '^' || ch == '%') {
            int bit = ch == '+' ? 1 : ch == '^' ? 2 : 4, which = ch == '+' ? 0 : ch == '^' ? 1 : 2;
            i++;
            send_mod(which, true, mods | bit);
            if (i < n && s[i] == '(') {
                i++;
                while (i < n && s[i] != ')') if (!item(mods | bit)) break;
                if (i < n) i++;
            } else item(mods | bit);
            send_mod(which, false, mods);
            return true;
        }
        if (ch == '~') { SKey k; skey_named("ENTER", &k); i++; send_one(k, mods); return true; }
        if (ch == '{') {
            int close = s.indexOf('}', i + 2);
            if (close < 0) { vb_raise(5); return false; }
            QString body = s.mid(i + 1, close - i - 1);
            i = close + 1;
            int count = 1;
            int sp = body.lastIndexOf(' ');
            if (sp > 0) { bool ok; int c = body.mid(sp + 1).toInt(&ok); if (ok) { count = c; body = body.left(sp); } }
            SKey k; bool shift = false;
            if (body.size() == 1) k = skey_char(body[0], &shift);
            else if (!skey_named(body, &k)) { vb_raise(5); return false; }
            for (int r = 0; r < count && !vb_errpend; r++) with_mods(k, mods, shift);
            return true;
        }
        if (ch == '}' || ch == '(' || ch == ')') { vb_raise(5); return false; }
        bool shift; SKey k = skey_char(ch, &shift);
        i++;
        with_mods(k, mods, shift);
        return true;
    };
    while (i < n && !vb_errpend) if (!item(0)) break;
}

static void sendkeys_hook(vbs keys, vb_i32 wait)
{
    ensure_app();
    QString s = qs(keys);
    flush_pending();                            /* what the message loop had to do first (GotFocus ...) */
    if (wait) { sendkeys_run(s); flush_pending(); }
    else QTimer::singleShot(0, [s]() { sendkeys_run(s); });
}


/* ---------------------------------------------------------------- MsgBox, InputBox */
static QWidget *dialog_parent()
{
    if (active_form && fstate(active_form)->loaded && fstate(active_form)->visible) return fstate(active_form)->w;
    return nullptr;
}
static bool greek() { return vb_lcid == 1032; }

class VBDialog : public QDialog {
public:
    int esc = 0;                                /* what Esc and the close box give; 0: nothing */
    int result_code = 0;
    bool help = false;                          /* MsgBox with a help file: F1 opens it (help.inc) */
    /* no ? in the title bar (Qt 5 gives dialogs one on Windows; VB6's MsgBox and InputBox: only X) */
    explicit VBDialog(QWidget *parent = nullptr) : QDialog(parent) { setWindowFlag(Qt::WindowContextHelpButtonHint, false); }
protected:
    void reject() override { if (esc) { result_code = esc; QDialog::reject(); } }
    void keyPressEvent(QKeyEvent *e) override
    {
        if (help && e->key() == Qt::Key_F1 && !(e->modifiers() & (Qt::ControlModifier | Qt::AltModifier))) { msgbox_help(); return; }
        QDialog::keyPressEvent(e);
    }
};

static bool monkey_on;
static void monkey_log(const QString &what);
static vb_i32 msgbox_hook(vbs prompt, vb_i32 buttons, vbs title)
{
    ensure_app();
    if (monkey_on) {                            /* the test robot: the first button, at once */
        /* the first button; the last one when the same question comes again and again (Retry) */
        static QString last; static int same;
        QString p = qs(prompt);
        same = p == last ? same + 1 : 0; last = p;
        if (same < 3 || same % 50 == 0) monkey_log("MsgBox: " + p.replace('\n', ' ').left(120));
        static const vb_i32 first[] = { 1, 1, 3, 6, 6, 4 }, final[] = { 1, 2, 5, 2, 7, 2 };
        int k = buttons & 7; if (k > 5) k = 5;
        return same >= 2 ? final[k] : first[k];
    }
    flush_pending();
    VBDialog dlg(dialog_parent());
    dlg.setWindowTitle(qs(title));
    dlg.setModal(true);
    auto *outer = new QVBoxLayout(&dlg);
    auto *top = new QHBoxLayout;
    outer->addLayout(top);
    QStyle::StandardPixmap icons[] = { QStyle::SP_MessageBoxCritical, QStyle::SP_MessageBoxQuestion, QStyle::SP_MessageBoxWarning, QStyle::SP_MessageBoxInformation };
    int ic = (buttons >> 4) & 7;
    if (ic >= 1 && ic <= 4) {
        auto *il = new QLabel(&dlg);
        il->setPixmap(dlg.style()->standardIcon(icons[ic - 1]).pixmap(32, 32));
        il->setAlignment(Qt::AlignTop);
        top->addWidget(il);
    }
    QString text = qs(prompt); text.replace("\r\n", "\n"); text.replace('\r', '\n');
    auto *tl = new QLabel(text, &dlg);
    tl->setTextFormat(Qt::PlainText);
    top->addWidget(tl, 1);
    struct B { const char *en, *el; int code; };
    static const B ok = { "OK", "OK", 1 }, cancel = { "Cancel", "Άκυρο", 2 }, abort_ = { "&Abort", "&Ματαίωση", 3 },
                   retry = { "&Retry", "&Επανάληψη", 4 }, ignore = { "&Ignore", "&Παράβλεψη", 5 }, yes = { "&Yes", "&Ναι", 6 }, no = { "&No", "Ό&χι", 7 };
    std::vector<B> set;
    switch (buttons & 7) {
    case 1: set.push_back(ok); set.push_back(cancel); break;
    case 2: set.push_back(abort_); set.push_back(retry); set.push_back(ignore); break;
    case 3: set.push_back(yes); set.push_back(no); set.push_back(cancel); break;
    case 4: set.push_back(yes); set.push_back(no); break;
    case 5: set.push_back(retry); set.push_back(cancel); break;
    default: set.push_back(ok); break;
    }
    for (auto &b : set) if (b.code == 2 || (set.size() == 1 && b.code == 1)) dlg.esc = b.code;
    auto *row = new QHBoxLayout;
    row->addStretch();
    outer->addLayout(row);
    int def = (buttons >> 8) & 3;
    if (def >= (int)set.size() + ((buttons & 0x4000) ? 1 : 0)) def = 0;   /* the Help button can be the default */
    QPushButton *defb = nullptr;
    for (size_t i = 0; i < set.size(); i++) {
        auto *pb = new QPushButton(QString::fromUtf8(greek() ? set[i].el : set[i].en), &dlg);
        pb->setAutoDefault(true);
        int code = set[i].code;
        VBDialog *d = &dlg;
        QObject::connect(pb, &QPushButton::clicked, [d, code]() { d->result_code = code; d->accept(); });
        row->addWidget(pb);
        if ((int)i == def) { pb->setDefault(true); defb = pb; }
    }
    {                                           /* vbMsgBoxHelpButton: Help opens the help, the MsgBox stays (h1) */
        vb_i32 mk = vb_mark();
        vbs hf;
        vb_msgbox_helpinfo(&hf);
        dlg.help = hf.len > 0;
        vb_release(mk);
    }
    if (buttons & 0x4000) {
        auto *pb = new QPushButton(QString::fromUtf8(greek() ? "Βοήθεια" : "Help"), &dlg);
        pb->setAutoDefault(true);
        QObject::connect(pb, &QPushButton::clicked, []() { msgbox_help(); });
        row->addWidget(pb);
        if (def == (int)set.size() && !defb) { pb->setDefault(true); defb = pb; }
    }
    row->addStretch();
    if (defb) defb->setFocus();
    dlg.exec();
    return dlg.result_code ? dlg.result_code : (dlg.esc ? dlg.esc : 1);
}

static vbs inputbox_hook(vbs prompt, vbs title, vbs def)
{
    if (monkey_on) { monkey_log("InputBox: " + qs(prompt).left(80)); return vb_scopy(def); }
    ensure_app();
    flush_pending();
    VBDialog dlg(dialog_parent());
    dlg.setWindowTitle(qs(title));
    dlg.setModal(true);
    dlg.esc = 2;
    auto *grid = new QGridLayout(&dlg);
    QString text = qs(prompt); text.replace("\r\n", "\n");
    auto *tl = new QLabel(text, &dlg);
    tl->setTextFormat(Qt::PlainText); tl->setWordWrap(true); tl->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    grid->addWidget(tl, 0, 0, 2, 1);
    auto *okb = new QPushButton("OK", &dlg);
    auto *cb = new QPushButton(QString::fromUtf8(greek() ? "Άκυρο" : "Cancel"), &dlg);
    okb->setAutoDefault(true); cb->setAutoDefault(true); okb->setDefault(true);
    grid->addWidget(okb, 0, 1); grid->addWidget(cb, 1, 1);
    auto *le = new QLineEdit(qs(def), &dlg);
    grid->addWidget(le, 2, 0, 1, 2);
    VBDialog *d = &dlg;
    QObject::connect(okb, &QPushButton::clicked, [d]() { d->result_code = 1; d->accept(); });
    QObject::connect(cb, &QPushButton::clicked, [d]() { d->result_code = 2; d->accept(); });
    le->selectAll();
    le->setFocus();
    dlg.exec();
    return dlg.result_code == 1 ? vs(le->text()) : vb_stmp(0);
}

/* ---------------------------------------------------------------- menus */
static QKeySequence shortcut_of(const QString &raw)
{
    QString s = raw.trimmed(), out;
    int i = 0;
    while (i < s.size() && (s[i] == '^' || s[i] == '+' || s[i] == '%')) {
        out += s[i] == '^' ? "Ctrl+" : s[i] == '+' ? "Shift+" : "Alt+";
        i++;
    }
    QString key = s.mid(i);
    if (key.startsWith('{') && key.endsWith('}')) {
        key = key.mid(1, key.size() - 2).toUpper();
        if (key == "DEL") key = "Del"; else if (key == "INSERT") key = "Ins"; else if (key == "BKSP") key = "Backspace";
    }
    return QKeySequence(out + key);
}

static bool menu_shown(FormState *st);
static void set_client(vbobj o, double cw, double ch, bool event);
static void ole_menus_changed(FormState *fs);   /* (ole.inc: the shared menu of an object in place follows) */
static void menu_apply(Ctl *c)
{
    QAction *a = c->act;
    if (!a) return;
    a->setText(a->isSeparator() ? QString() : c->caption);    /* a separator's "-" is not drawn (Fusion shows a text) */
    a->setEnabled(c->enabled);
    a->setVisible(c->visible);
    a->setCheckable(c->checked || a->isCheckable());
    a->setChecked(c->checked);
    if (c->form) ole_menus_changed(c->form);
}

static void build_menus(FormState *st)
{
    const vbf_formdef *d = st->def;
    std::vector<Ctl *> bydef(d->nctls, nullptr);
    for (vbobj o : st->ctls) { Ctl *c = C(o); for (int i = 0; i < d->nctls; i++) if (&d->ctls[i] == c->def && c->index == d->ctls[i].index) bydef[i] = c; }
    bool any = false;
    for (int i = 0; i < d->nctls; i++) if (bydef[i] && bydef[i]->kind == K_MENU) any = true;
    if (!any) return;
    st->menubar = new FormMenuBar(st->w);
    st->w->layout()->setMenuBar(st->menubar);
    for (int i = 0; i < d->nctls; i++) {
        Ctl *c = bydef[i];
        if (!c || c->kind != K_MENU) continue;
        bool has_children = false;
        for (int j = 0; j < d->nctls; j++) if (d->ctls[j].parent == i) has_children = true;
        Ctl *parent = d->ctls[i].parent >= 0 ? bydef[d->ctls[i].parent] : nullptr;
        vbobj self = c->self;
        if (has_children) {
            c->menu = parent && parent->menu ? parent->menu->addMenu(c->caption) : st->menubar->addMenu(c->caption);
            c->act = c->menu->menuAction();
            QObject::connect(c->menu, &QMenu::aboutToShow, [self]() { fire_ctl(C(self), "click"); });
        } else if (c->caption == "-") {
            c->act = parent && parent->menu ? parent->menu->addSeparator() : st->menubar->addSeparator();
        } else {
            c->act = parent && parent->menu ? parent->menu->addAction(c->caption) : st->menubar->addAction(c->caption);
            QObject::connect(c->act, &QAction::triggered, [self]() { fire_ctl(C(self), "click"); });
            if (!c->shortcut.isEmpty()) { c->act->setShortcut(shortcut_of(c->shortcut)); c->act->setShortcutContext(Qt::WindowShortcut); }
        }
        if (c->checked) c->act->setCheckable(true);
        c->act->setProperty("vbmenu", QVariant::fromValue((qulonglong)(quintptr)self));   /* F1 in a menu (help.inc) */
        menu_apply(c);
    }
}


/* ---------------------------------------------------------------- Picture properties */
static int border_px(Ctl *c) { return c->kind == K_PICTURE && propn(c->def->props, "BorderStyle", 1) != 0 ? 2 : 0; }
static void image_show(Ctl *c)
{
    auto *l = qobject_cast<QLabel *>(c->w.data());
    if (!l) return;
    Pic *p = pic_of(c->picture);
    l->setScaledContents(c->stretch);
    if (p && p->vec && c->stretch && l->width() > 0 && l->height() > 0) {
        /* an enhanced metafile stretched: drawn again at the size of the Image (vectors, not its pixels) */
        QImage im(l->size(), QImage::Format_ARGB32_Premultiplied);
        im.fill(Qt::transparent);
        QPainter q(&im);
        pic_draw_vec(q, p, QRectF(0, 0, p->img.width(), p->img.height()), QRectF(0, 0, im.width(), im.height()));
        q.end();
        l->setPixmap(QPixmap::fromImage(im));
        return;
    }
    l->setPixmap(p && p->type ? QPixmap::fromImage(p->img) : QPixmap());
}
static void set_picture(Ctl *c, vbobj pic)
{
    vbobj cp = pic && !pic_of(pic) ? pic_from_com(pic) : nullptr;   /* (a StdPicture of COM) */
    vbobj np = cp ? cp : pic && pic_of(pic) ? vb_oid(pic) : new_pic(QImage(), 0);
    vb_oaddref(np);
    if (c->picture) vb_orelease(c->picture);
    c->picture = np;
    Pic *p = pic_of(np);
    if (c->kind == K_IMAGE) {
        if (!c->stretch && p->type) { c->width = p->img.width() * TPP; c->height = p->img.height() * TPP; ctl_geometry(c); }
        image_show(c);
    } else if (c->g) {
        if (c->autosize && p->type) {
            int b = border_px(c);
            c->width = (p->img.width() + 2 * b) * TPP; c->height = (p->img.height() + 2 * b) * TPP;
            ctl_geometry(c);
        }
        c->g->pic = p->img;
        c->g->picdib = pic_gdi(p) ? p->gdi : 0;
        gfx_clear(c->g);
    }
}
static vbobj picture_get(vbobj *slot)
{
    if (!*slot) { *slot = new_pic(QImage(), 0); vb_oaddref(*slot); }
    return *slot;
}

/* Left, Top, Width, Height of a control are in the ScaleMode of its container (the form, a
 * PictureBox; a Frame has twips); the .frm and the runtime keep twips */
static Gfx *coord_gfx(Ctl *c)
{
    if (c->container) { Ctl *k = C(c->container); return k && k->g ? k->g : nullptr; }
    return c->form ? &c->form->g : nullptr;
}
static double to_twips(Ctl *c, double v, bool vert, bool pos)
{
    Gfx *g = coord_gfx(c);
    if (!g || g->scalemode == 1) return v;
    if (g->scalemode != 0) return v / units_per_twip(g->scalemode, vert);
    double span = vert ? g->sh : g->sw, tw = (vert ? g->ph : g->pw) * g->tpp;
    if (!span || !tw) return v;
    return ((pos ? v - (vert ? g->st : g->sl) : v) * tw / span);
}
/* VB6 keeps the Left / Top / Width / Height of a control in whole twips, rounded half to even (10.5 pixels: 157.5 ->
   158 twips, 10.5333 back; oracle DEV-22/twips, tests/compile c66) */
static double whole_twips(double t) { return std::nearbyint(t); }
static double from_twips(Ctl *c, double t, bool vert, bool pos)
{
    Gfx *g = coord_gfx(c);
    if (!g || g->scalemode == 1) return t;
    if (g->scalemode != 0) return t * units_per_twip(g->scalemode, vert);
    double span = vert ? g->sh : g->sw, tw = (vert ? g->ph : g->pw) * g->tpp;
    if (!span || !tw) return t;
    /* a user scale: VB6 goes through pixels in Single (229 twips of 2940 for 1000: 77.89115, not 77.89116) */
    float px = (float)(t / g->tpp), k = (float)(span / (vert ? g->ph : g->pw));
    return (double)(float)(px * k) + (pos ? (vert ? g->st : g->sl) : 0);
}

/* the Picture of a CommandButton, CheckBox or OptionButton: shown when its Style is 1 - Graphical */
static void button_icon(Ctl *c)
{
    auto *b = qobject_cast<QAbstractButton *>(c->w.data());
    if (!b) return;
    vbobj p = c->btnpic[c->enabled || !c->btnpic[2] ? 0 : 2];
    Pic *pp = p ? pic_of(p) : nullptr;
    bool on = c->def && propn(c->def->props, "Style", 0) == 1 && pp && !pp->img.isNull();
    if (auto *vb = dynamic_cast<VbButton *>(b)) {           /* a CommandButton: the layout of VB6 */
        vb->pic = on ? QPixmap::fromImage(pp->img) : QPixmap();
        vb->update();
        return;
    }
    if (on) {
        QPixmap px = QPixmap::fromImage(pp->img);
        b->setIcon(QIcon(px));
        b->setIconSize(px.size());
    } else {
        b->setIcon(QIcon());
    }
}

/* members of Image, Shape, Line, the scroll bars and the file controls; *found = 0: not one */
static vbvar more_member(Ctl *c, const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    if (n == "picture" && (c->kind == K_IMAGE || c->kind == K_PICTURE)) {
        if (set) {
            set_picture(c, val.vt == VT_DISPATCH ? val.u.o : nullptr);
            if (c->kind == K_PICTURE) fire_ctl(c, "change");    /* VB6: the Change of a PictureBox (DEV-16 dde2) */
            return vb_v_empty();
        }
        return vb_vtmp(vb_v_obj(picture_get(&c->picture)));
    }
    switch (c->kind) {
    case K_IMAGE:
        if (n == "stretch") { if (!set) return vb_v_bool(c->stretch ? -1 : 0); c->stretch = vb_v2bool(val) != 0; image_show(c); return vb_v_empty(); }
        if (n == "borderstyle") return vb_v_i((vb_i16)propn(c->def->props, "BorderStyle", 0));
        if (n == "backcolor" || n == "forecolor" || n == "hwnd" || n == "tabindex" || n == "setfocus" || n.compare(0, 4, "font") == 0) { *found = 0; return vb_v_empty(); }
        break;
    case K_PICTURE:
        if (n == "autosize") {
            if (!set) return vb_v_bool(c->autosize ? -1 : 0);
            c->autosize = vb_v2bool(val) != 0;
            if (c->autosize) set_picture(c, c->picture);
            return vb_v_empty();
        }
        break;
    case K_SHAPE: case K_LINE: {
        int *ip = n == "borderstyle" ? &c->borderstyle : n == "borderwidth" ? &c->borderwidth : nullptr;
        if (c->kind == K_SHAPE && !ip) ip = n == "shape" ? &c->shape : n == "backstyle" ? &c->backstyle : n == "fillstyle" ? &c->fillstyle : nullptr;
        if (ip) {
            if (!set) return vb_v_i((vb_i16)*ip);
            int v = vb_v2i(val);
            if (v < 0 || (n == "borderwidth" && (v < 1 || v > 8192)) || (n == "shape" && v > 5) || (n == "fillstyle" && v > 7) || (n == "borderstyle" && v > 6) || (n == "backstyle" && v > 1)) { vb_raise(380); return vb_v_empty(); }
            *ip = v; ctl_geometry(c); c->w->update();
            return vb_v_empty();
        }
        long *lp = n == "bordercolor" ? &c->bordercolor : (c->kind == K_SHAPE && n == "fillcolor") ? &c->fillcolor : (c->kind == K_SHAPE && n == "backcolor") ? &c->back : nullptr;
        if (lp) { if (!set) return vb_v_l((vb_i32)*lp); *lp = vb_v2l(val); c->w->update(); return vb_v_empty(); }
        if (n == "drawmode") return vb_v_i(13);
        if (c->kind == K_LINE) {
            double *dp = n == "x1" ? &c->x1 : n == "y1" ? &c->y1 : n == "x2" ? &c->x2 : n == "y2" ? &c->y2 : nullptr;
            bool vert = n == "y1" || n == "y2";
            if (dp) { if (!set) return vb_v_f((float)from_twips(c, *dp, vert, true)); *dp = to_twips(c, vb_v2d(val), vert, true); line_geometry(c); return vb_v_empty(); }
            if (n == "left" || n == "top" || n == "width" || n == "height" || n == "move") { *found = 0; return vb_v_empty(); }
        }
        if (n == "visible" || n == "left" || n == "top" || n == "width" || n == "height" || n == "move" || n == "container" || n == "zorder" || n == "refresh") break;
        *found = 0;
        return vb_v_empty();
    }
    case K_HSCROLL: case K_VSCROLL: {
        if (n == "value") { if (!set) return vb_v_i((vb_i16)c->sval); scroll_set(c, vb_v2i(val)); return vb_v_empty(); }
        int *ip = n == "min" ? &c->smin : n == "max" ? &c->smax : n == "smallchange" ? &c->small : n == "largechange" ? &c->large : nullptr;
        if (ip) {
            if (!set) return vb_v_i((vb_i16)*ip);
            int v = vb_v2i(val);
            if ((n == "smallchange" || n == "largechange") && (v < 1)) { vb_raise(380); return vb_v_empty(); }
            *ip = v;
            int lo = std::min(c->smin, c->smax), hi = std::max(c->smin, c->smax), old = c->sval;
            c->sval = std::max(lo, std::min(hi, c->sval));
            scroll_sync(c);
            if (c->sval != old) fire_ctl(c, "change");
            return vb_v_empty();
        }
        break;
    }
    case K_DRIVE:
        if (n == "drive") {
            if (!set) return vstr(c->path);
            QString d = qs(vb_v2s(val)).trimmed();
            auto *cb = CB(c);
            int found_i = -1;
            for (int i = 0; cb && i < cb->count(); i++) if (!d.isEmpty() && cb->itemText(i).startsWith(d, Qt::CaseInsensitive)) { found_i = i; break; }
            if (found_i < 0) { vb_raise(68); return vb_v_empty(); }   /* Device unavailable */
            if (cb->itemText(found_i) != c->path) { QSignalBlocker b(cb); cb->setCurrentIndex(found_i); c->path = cb->itemText(found_i); fire_ctl(c, "change"); }
            return vb_v_empty();
        }
        if (n == "list" || n == "listcount" || n == "listindex") break;
        break;
    case K_DIR:
        if (n == "path") { if (!set) return vstr(shown_path(c->path)); dir_setpath(c, qs(vb_v2s(val))); return vb_v_empty(); }
        if (n == "listcount") return vb_v_i((vb_i16)dir_subs(c).size());
        if (n == "list") {
            int i = (int)arg_l(argc, argv, 0);
            if (set) { vb_raise(383); return vb_v_empty(); }
            if (i >= 0) { QStringList subs = dir_subs(c); return vstr(i < subs.size() ? shown_path(QDir(c->path).absoluteFilePath(subs[i])) : QString()); }
            QStringList par = dir_parents(c);
            int k = par.size() + i;             /* -1: the folder itself, -2 its parent ... */
            return vstr(k >= 0 ? shown_path(par[k]) : QString());
        }
        if (n == "listindex") {
            auto *lw = qobject_cast<QListWidget *>(c->w.data());
            int np = dir_parents(c).size();
            if (!set) return vb_v_i((vb_i16)(lw ? lw->currentRow() - np : -1));
            int i = vb_v2i(val);
            if (lw) { QSignalBlocker b(lw); lw->setCurrentRow(np + i); }
            fire_ctl(c, "click");
            return vb_v_empty();
        }
        break;
    case K_FILE:
        if (n == "path") {
            if (!set) return vstr(shown_path(c->path));
            QFileInfo fi(QDir(c->path).absoluteFilePath(native(qs(vb_v2s(val)))));
            if (!fi.exists() || !fi.isDir()) { vb_raise(76); return vb_v_empty(); }
            QString np = QDir::cleanPath(fi.absoluteFilePath());
            if (np != c->path) { c->path = np; file_fill(c); fire_ctl(c, "pathchange"); }
            return vb_v_empty();
        }
        if (n == "pattern") {
            if (!set) return vstr(c->pattern);
            QString np = qs(vb_v2s(val));
            if (np != c->pattern) { c->pattern = np; file_fill(c); fire_ctl(c, "patternchange"); }
            return vb_v_empty();
        }
        if (n == "filename") {
            auto *lw = LW(c);
            if (!set) return vstr(lw && lw->currentRow() >= 0 ? lw->currentItem()->text() : QString());
            QString v = native(qs(vb_v2s(val)));
            if (v.contains('*') || v.contains('?')) { vbvar a = vstr(v); return more_member(c, "pattern", VBM_LET, true, a, 1, &a, found); }
            QFileInfo fi(QDir(c->path).absoluteFilePath(v));
            if (fi.isDir()) { vbvar a = vstr(fi.absoluteFilePath()); return more_member(c, "path", VBM_LET, true, a, 1, &a, found); }
            return vb_v_empty();
        }
        {
            bool *bp = n == "archive" ? &c->f_archive : n == "hidden" ? &c->f_hidden : n == "normal" ? &c->f_normal : n == "readonly" ? &c->f_readonly : n == "system" ? &c->f_system : nullptr;
            if (bp) { if (!set) return vb_v_bool(*bp ? -1 : 0); *bp = vb_v2bool(val) != 0; file_fill(c); return vb_v_empty(); }
        }
        break;
    default: break;
    }
    (void)kind;
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- controls: members */
static vbvar ctl_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static void dde_ctl_gone(Ctl *c);
static void ctl_clear(vbobj o)
{
    Ctl *c = (Ctl *)o->ext;
    if (!c) return;
    dde_ctl_gone(c);
    delete c->timer;
    if (c->ax) { vb_ax_destroy(c->ax); c->ax = nullptr; }   /* before its window goes */
    ole_free(c);
    if (c->uc) uctl_release(c);
    if (c->bag) vb_orelease(c->bag);
    if (c->w) { c->w->hide(); c->w->setParent(nullptr); c->w->deleteLater(); }   /* (no event of it after c->g goes) */
    if (c->picture) vb_orelease(c->picture);
    if (c->g) rdc_forget(c->g);
    delete c->g;
    bound_release(c);
    if (c->dfmt) vb_orelease(c->dfmt);
    ocx_delete(c->ocx);
    delete c;
    o->ext = nullptr;
}

#define CTL_CLASS(var, name, def) \
    static const vb_class var = { name, (vb_i32)sizeof(vbobjh), nullptr, nullptr, ctl_clear, nullptr, 0, def, nullptr, nullptr, nullptr, ctl_member, nullptr }
CTL_CLASS(CLS_COMMAND, "CommandButton", "value");
CTL_CLASS(CLS_LABEL, "Label", "caption");
CTL_CLASS(CLS_TEXT, "TextBox", "text");
CTL_CLASS(CLS_CHECK, "CheckBox", "value");
CTL_CLASS(CLS_OPTION, "OptionButton", "value");
CTL_CLASS(CLS_LIST, "ListBox", "text");
CTL_CLASS(CLS_COMBO, "ComboBox", "text");
CTL_CLASS(CLS_TIMER, "Timer", "enabled");
CTL_CLASS(CLS_FRAME, "Frame", "caption");
CTL_CLASS(CLS_PICTURE, "PictureBox", "picture");
CTL_CLASS(CLS_MENU, "Menu", "enabled");      /* the default properties of VB6 (Programmer's Guide) */
CTL_CLASS(CLS_IMAGE, "Image", "picture");
CTL_CLASS(CLS_SHAPE, "Shape", "shape");
CTL_CLASS(CLS_LINE, "Line", "visible");
CTL_CLASS(CLS_HSCROLL, "HScrollBar", "value");
CTL_CLASS(CLS_VSCROLL, "VScrollBar", "value");
CTL_CLASS(CLS_DRIVE, "DriveListBox", "drive");
CTL_CLASS(CLS_DIR, "DirListBox", "path");
CTL_CLASS(CLS_FILE, "FileListBox", "filename");

static const vb_class *ctl_class(Kind k, const std::string &type)
{
    if (type.size() > 2 && type.compare(0, 2, "WL") == 0 && k != K_OCX && k != K_USER && k != K_OTHER) {
        /* a Windowless Control: the class of its intrinsic control under its own name (TypeName WLText) */
        static std::map<std::string, vb_class *> wlc;
        auto it = wlc.find(type);
        if (it != wlc.end()) return it->second;
        vb_class *c = new vb_class(*ctl_class(k, std::string()));
        c->name = strdup(type.c_str());
        wlc[type] = c;
        return c;
    }
    switch (k) {
    case K_COMMAND: return &CLS_COMMAND; case K_LABEL: return &CLS_LABEL; case K_TEXT: return &CLS_TEXT;
    case K_CHECK: return &CLS_CHECK; case K_OPTION: return &CLS_OPTION; case K_LIST: return &CLS_LIST;
    case K_COMBO: return &CLS_COMBO; case K_TIMER: return &CLS_TIMER; case K_FRAME: return &CLS_FRAME;
    case K_PICTURE: return &CLS_PICTURE; case K_MENU: return &CLS_MENU;
    case K_IMAGE: return &CLS_IMAGE; case K_SHAPE: return &CLS_SHAPE; case K_LINE: return &CLS_LINE;
    case K_HSCROLL: return &CLS_HSCROLL; case K_VSCROLL: return &CLS_VSCROLL; case K_DRIVE: return &CLS_DRIVE;
    case K_DIR: return &CLS_DIR; case K_FILE: return &CLS_FILE;
    default: {
        static std::map<std::string, vb_class *> others;
        auto it = others.find(type);
        if (it != others.end()) return it->second;
        vb_class *c = new vb_class(CLS_PICTURE);
        c->name = strdup(type.c_str()); c->defmember = k == K_OCX ? ocx_default(type) : nullptr;
        if (k == K_USER) { const vb_class *u = uctl_class(type.c_str()); c->defmember = u ? u->defmember : nullptr; }
        if (k == K_DATA) c->defmember = "caption";
        others[type] = c;
        return c;
    }
    }
}

static int list_count(Ctl *c) { return LW(c) ? LW(c)->count() : CB(c) ? CB(c)->count() : 0; }
static int list_index(Ctl *c) { return LW(c) ? LW(c)->currentRow() : CB(c) ? CB(c)->currentIndex() : -1; }

static vbvar list_member(Ctl *c, const std::string &n, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    bool set = kind == VBM_LET || kind == VBM_SET;
    QListWidget *lw = LW(c); QComboBox *cb = CB(c);
    *found = 1;
    if (n == "additem") {
        QString item = arg_s(argc, argv, 0);
        int cnt = list_count(c), at = (int)arg_l(argc, argv, 1, cnt);
        if (at < 0 || at > cnt) { vb_raise(5); return vb_v_empty(); }
        if (lw) lw->insertItem(at, item);
        else {
            QSignalBlocker b(cb); QSignalBlocker b2(cb->lineEdit());
            QString t = cb->currentText();
            int was = cb->currentIndex();
            cb->insertItem(at, item);
            /* no item chosen yet stays so (ListIndex -1: Qt chose the first item of an empty combo - wqweto's NinePatch:
               ListIndex = 0 was then no change, no Click); a Dropdown Combo keeps its text */
            if (was < 0) cb->setCurrentIndex(-1);
            if (cb->isEditable()) cb->setEditText(t);
        }
        c->itemdata.insert(c->itemdata.begin() + at, 0);
        c->newindex = at;
        return vb_v_empty();
    }
    if (n == "removeitem") {
        int at = (int)arg_l(argc, argv, 0);
        if (at < 0 || at >= list_count(c)) { vb_raise(5); return vb_v_empty(); }
        if (lw) delete lw->takeItem(at); else { QSignalBlocker b(cb); QSignalBlocker b2(cb->lineEdit()); cb->removeItem(at); }
        c->itemdata.erase(c->itemdata.begin() + at);
        return vb_v_empty();
    }
    if (n == "clear") {
        if (lw) lw->clear(); else { QSignalBlocker b(cb); QSignalBlocker b2(cb->lineEdit()); cb->clear(); }
        c->itemdata.clear();
        return vb_v_empty();
    }
    if (n == "listcount") return vb_v_i((vb_i16)list_count(c));
    if (n == "newindex") return vb_v_i((vb_i16)c->newindex);
    if (n == "list") {
        int i = (int)arg_l(argc, argv, 0);
        if (set) {
            if (i < 0 || i >= list_count(c)) { vb_raise(381); return vb_v_empty(); }
            QString v = arg_s(argc, argv, argc - 1);
            if (lw) lw->item(i)->setText(v); else cb->setItemText(i, v);
            return vb_v_empty();
        }
        if (i < 0 || i >= list_count(c)) return vstr(QString());
        return vstr(lw ? lw->item(i)->text() : cb->itemText(i));
    }
    if (n == "itemdata") {
        int i = (int)arg_l(argc, argv, 0);
        if (i < 0 || i >= (int)c->itemdata.size()) { vb_raise(381); return vb_v_empty(); }
        if (set) { c->itemdata[i] = arg_l(argc, argv, argc - 1); return vb_v_empty(); }
        return vb_v_l((vb_i32)c->itemdata[i]);
    }
    if (n == "listindex") {
        if (!set) return vb_v_i((vb_i16)list_index(c));
        int i = (int)arg_l(argc, argv, 0);
        if (i < -1 || i >= list_count(c)) { vb_raise(380); return vb_v_empty(); }
        if (i == list_index(c)) return vb_v_empty();
        if (lw) { QSignalBlocker b(lw); lw->setCurrentRow(i); }
        else { QSignalBlocker b(cb); QSignalBlocker b2(cb->lineEdit()); cb->setCurrentIndex(i); if (i < 0) cb->setEditText(QString()); }
        fire_ctl(c, "click");
        return vb_v_empty();
    }
    if (n == "selected" && lw) {
        int i = (int)arg_l(argc, argv, 0);
        if (i < 0 || i >= lw->count()) { vb_raise(381); return vb_v_empty(); }
        if (set) { lw->item(i)->setSelected(vb_v2bool(argv[argc - 1]) != 0); return vb_v_empty(); }
        return vb_v_bool(lw->item(i)->isSelected() ? -1 : 0);
    }
    if (n == "text") {
        if (set) { set_text(c, arg_s(argc, argv, 0), true); return vb_v_empty(); }
        return vstr(get_text(c));
    }
    *found = 0;
    return vb_v_empty();
}

static vbvar menu_member(Ctl *c, const std::string &n, bool set, vbvar val, int *found)
{
    *found = 1;
    if (n == "caption") { if (!set) return vstr(c->caption); c->caption = qs(vb_v2s(val)); }
    else if (n == "checked") { if (!set) return vb_v_bool(c->checked ? -1 : 0); c->checked = vb_v2bool(val) != 0; if (c->act) c->act->setCheckable(true); }
    else if (n == "enabled") { if (!set) return vb_v_bool(c->enabled ? -1 : 0); c->enabled = vb_v2bool(val) != 0; }
    else if (n == "visible") {
        if (!set) return vb_v_bool(c->visible ? -1 : 0);
        { bool want = vb_v2bool(val) != 0; if (vb_errpend) return vb_v_empty(); c->visible = want; }
        FormState *st = c->form;
        if (st && c->def->parent < 0 && st->menubar && !st->mdi && !st->mdichild && !(st->def && st->def->mdi == 4)) {
            /* a menu of the top: the menu bar comes or goes; the window keeps its size and the client area changes
               (oracle AXIS-TB2/menu: Height the same, ScaleHeight 300 less / more, as Windows does it) */
            bool was = menu_shown(st);
            menu_apply(c);
            bool now = menu_shown(st);
            if (was != now) {
                double cw0 = st->clientw, ch0 = st->clienth;
                bool sz = st->sizing;
                st->sizing = true;              /* (the bar shown takes its room from the canvas at once: not twice) */
                st->menubar->setVisible(now);
                st->sizing = sz;
                if (st->w && st->form) set_client(st->form, cw0, ch0 + (now ? -MENU_PX : MENU_PX) * TPP, true);
            }
            return vb_v_empty();
        }
    }
    else if (n == "windowlist") { if (set) { vb_raise(382); return vb_v_empty(); } return vb_v_bool(propn(c->def->props, "WindowList", 0) ? -1 : 0); }
    else if (n == "negotiateposition") return vb_v_i((vb_i16)propn(c->def->props, "NegotiatePosition", 0));
    else if (n == "helpcontextid") { if (!set) return vb_v_l(ctl_helpid(c, "helpcontextid")); c->misc["helpcontextid"] = vb_v2l(val); return vb_v_empty(); }
    else { *found = 0; return vb_v_empty(); }
    menu_apply(c);
    return vb_v_empty();
}

/* "Text (*.txt)|*.txt|All|*.*" -> the filters of Qt: "Text (*.txt)", "All (*.*)" */
static QStringList dlg_filters(const QString &f)
{
    QStringList parts = f.split('|'), out;
    for (int i = 0; i + 1 < parts.size(); i += 2) {
        QString label = parts[i].trimmed(), pats = parts[i + 1];
        pats.replace(';', ' ');
        int k = label.lastIndexOf('(');
        if (label.endsWith(')') && k > 0) label = label.left(k).trimmed();
        out << label + " (" + pats.trimmed() + ")";
    }
    return out;
}
static bool dlg_cancel(Ctl *c)
{
    if (c->dlg->cancelerror) {
        vb_i32 m = vb_mark();
        vb_raise_full(32755, vs(QString("CommonDialog")), vs(QString("Cancel was selected.")));
        vb_release(m);
    }
    return false;
}
static QString win_path(const QString &p)
{
#ifdef _WIN32
    return QDir::toNativeSeparators(p);
#else
    return p;
#endif
}
static void dlg_file(Ctl *c, bool save)
{
    CDlg *d = c->dlg;
    if (monkey_on) { monkey_log(QString("CommonDialog %1: Cancel").arg(save ? "ShowSave" : "ShowOpen")); dlg_cancel(c); return; }
    QStringList filters = dlg_filters(d->filter);
    QString sel = filters.isEmpty() ? QString() : filters.value(std::max(1, d->filterindex) - 1, filters.first());
    QString start = d->filename;
    if (!d->initdir.isEmpty() && QFileInfo(start).isRelative()) start = QDir(native(d->initdir)).filePath(start);
    start = native(start);
    QString title = d->title.isEmpty() ? (save ? "Save As" : "Open") : d->title;
    QFileDialog::Options opt;
    if (!(d->flags & 0x2)) opt |= QFileDialog::DontConfirmOverwrite;       /* cdlOFNOverwritePrompt */
    QStringList files;
    if (save) {
        QString f = QFileDialog::getSaveFileName(dialog_parent(), title, start, filters.join(";;"), &sel, opt);
        if (!f.isEmpty()) {
            if (!d->defaultext.isEmpty() && QFileInfo(f).suffix().isEmpty()) f += "." + d->defaultext;
            files << f;
        }
    } else if (d->flags & 0x200) {                                       /* cdlOFNAllowMultiselect */
        files = QFileDialog::getOpenFileNames(dialog_parent(), title, start, filters.join(";;"), &sel, opt);
    } else {
        QString f = QFileDialog::getOpenFileName(dialog_parent(), title, start, filters.join(";;"), &sel, opt);
        if (!f.isEmpty()) files << f;
    }
    if (files.isEmpty()) { dlg_cancel(c); return; }
    int fi = filters.indexOf(sel);
    if (fi >= 0) d->filterindex = fi + 1;
    if (files.size() == 1) {
        d->filename = win_path(files[0]);
        d->filetitle = QFileInfo(files[0]).fileName();
    } else {                                    /* the folder, then the names: Chr(0) between them (Explorer) */
        QString sep = d->flags & 0x80000 ? QString(QChar(0)) : QString(" ");
        QString r = win_path(QFileInfo(files[0]).absolutePath());
        for (const QString &f : files) r += sep + QFileInfo(f).fileName();
        d->filename = r; d->filetitle.clear();
    }
}
/* the printers (printer.inc, included at the end) */
static void prn_showprinter(CDlg *d, bool *cancelled);
static void prn_printform(FormState *st);
static Gfx *prn_dc_gfx(vb_i32 h);
static void prn_touch(Gfx *g);
static bool prn_devcaps(Gfx *g, int idx, vb_i64 *r);
static Gfx *prn_gfx();
static void prn_print_pages(int npages, double, const std::function<void(QPainter &, int, double)> &draw, bool dialog,
                            int range, int from, int to, const QString &title);
static vbvar dialog_member(Ctl *c, const std::string &n, bool set, vbvar val, int *found)
{
    CDlg *d = c->dlg;
    auto str = [&](QString *f) { if (set) { *f = qs(vb_v2s(val)); return vb_v_empty(); } return vstr(*f); };
    auto num = [&](int *f) { if (set) { *f = vb_v2i(val); return vb_v_empty(); } return vb_v_i((vb_i16)*f); };
    auto lng = [&](long *f) { if (set) { *f = vb_v2l(val); return vb_v_empty(); } return vb_v_l((vb_i32)*f); };
    auto flag = [&](bool *f) { if (set) { *f = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(*f ? -1 : 0); };
    if (n == "filename") return str(&d->filename);
    if (n == "filetitle") return str(&d->filetitle);
    if (n == "filter") return str(&d->filter);
    if (n == "dialogtitle") return str(&d->title);
    if (n == "initdir") return str(&d->initdir);
    if (n == "defaultext") return str(&d->defaultext);
    if (n == "fontname") return str(&d->fontname);
    if (n == "filterindex") return num(&d->filterindex);
    if (n == "copies") return num(&d->copies);
    if (n == "frompage") return num(&d->frompage);
    if (n == "topage") return num(&d->topage);
    if (n == "min") return num(&d->min);
    if (n == "max") return num(&d->max);
    if (n == "orientation") return num(&d->orientation);
    if (n == "flags") return lng(&d->flags);
    if (n == "color") return lng(&d->color);
    if (n == "cancelerror") return flag(&d->cancelerror);
    if (n == "fontbold") return flag(&d->bold);
    if (n == "fontitalic") return flag(&d->italic);
    if (n == "fontunderline") return flag(&d->underline);
    if (n == "fontstrikethru") return flag(&d->strike);
    if (n == "fontsize") { if (set) { d->fontsize = vb_v2d(val); return vb_v_empty(); } return vb_v_f((float)d->fontsize); }
    if (n == "helpfile") { if (set) { d->helpfile = qs(vb_v2s(val)); return vb_v_empty(); } return vstr(d->helpfile); }
    if (n == "helpkey") { if (set) { d->helpkey = qs(vb_v2s(val)); return vb_v_empty(); } return vstr(d->helpkey); }
    if (n == "helpcommand") { if (set) { d->helpcommand = vb_v2l(val); return vb_v_empty(); } return vb_v_i((vb_i16)d->helpcommand); }
    if (n == "helpcontext") { if (set) { d->helpcontext = vb_v2l(val); return vb_v_empty(); } return vb_v_l(d->helpcontext); }
    if (n == "printerdefault") return flag(&d->printerdefault);
    if (n == "hdc") { if (set) { vb_raise(383); return vb_v_empty(); } return vb_v_l(d->hdc); }
    if (n == "maxfilesize")
        return set ? vb_v_empty() : vb_v_l(0);
    if (n == "showopen" || n == "showsave") { dlg_file(c, n == "showsave"); return vb_v_empty(); }
    if (n == "showcolor") {
        if (monkey_on) { monkey_log("CommonDialog ShowColor: Cancel"); dlg_cancel(c); return vb_v_empty(); }
        QColor q = QColorDialog::getColor(qcolor(d->color), dialog_parent(), d->title.isEmpty() ? "Color" : d->title);
        if (!q.isValid()) { dlg_cancel(c); return vb_v_empty(); }
        d->color = q.red() | (q.green() << 8) | (q.blue() << 16);
        return vb_v_empty();
    }
    if (n == "showfont") {
        if (monkey_on) { monkey_log("CommonDialog ShowFont: Cancel"); dlg_cancel(c); return vb_v_empty(); }
        QFont f(d->fontname);
        f.setPointSizeF(d->fontsize >= 1 && d->fontsize < 2160 ? d->fontsize : 8.25);
        f.setBold(d->bold); f.setItalic(d->italic); f.setUnderline(d->underline); f.setStrikeOut(d->strike);
        bool ok = false;
        QFont r = QFontDialog::getFont(&ok, f, dialog_parent(), d->title.isEmpty() ? "Font" : d->title);
        if (!ok) { dlg_cancel(c); return vb_v_empty(); }
        d->fontname = r.family(); d->fontsize = r.pointSizeF();
        d->bold = r.bold(); d->italic = r.italic(); d->underline = r.underline(); d->strike = r.strikeOut();
        if (d->flags & 0x100) d->color = d->color;                       /* cdlCFEffects: the color stays */
        return vb_v_empty();
    }
    if (n == "showprinter") {                   /* the Print dialog (printer.inc) */
        bool cancelled = false;
        prn_showprinter(d, &cancelled);
        if (cancelled) dlg_cancel(c);
        return vb_v_empty();
    }
    if (n == "showhelp") { dlg_showhelp(c); return vb_v_empty(); }
    if (n == "aboutbox") return vb_v_empty();
    if (n == "action") {                        /* the VB3 way: Action = 1 Open, 2 Save, 3 Color, 4 Font, 5 Printer, 6 Help */
        if (!set) return vb_v_i(0);
        static const char *const act[] = { "", "showopen", "showsave", "showcolor", "showfont", "showprinter", "showhelp" };
        vb_i32 a = vb_v2l(val);
        if (a < 0 || a > 6) { vb_raise(380); return vb_v_empty(); }
        if (a == 0) return vb_v_empty();
        return dialog_member(c, act[a], false, vb_v_empty(), found);
    }
    *found = 0;
    return vb_v_empty();
}

/* Caption of a Label: its Change when the text is another (VB6 oracle DEV-16 dde2: lblC change [lpoked]) */
static void label_caption(Ctl *c, const QString &t, bool event)
{
    bool other = t != c->caption;
    c->caption = t;
    if (auto *l = qobject_cast<QLabel *>(c->w.data())) l->setText(label_shown(c));
    label_fit(c);
    if (event && other) fire_ctl(c, "change");
}
/* DDE (dde.inc, Phase 16) */
static bool dde_member(Ctl *c, FormState *st, const std::string &n, bool set, vb_i32 argc, vbvar *argv, vbvar *r);
static void dde_changed(Ctl *c);
static void dde_form_loaded(FormState *st);
static void dde_form_unloading(FormState *st);
static void dde_ctl_gone(Ctl *c);
static vbvar ctl_member_raw(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
/* a property of a control given a String (or Null) that it cannot take: error 13 (94) and the property as it was, as
   VB6 (VB6 oracle DEV-SCH2: Height = "x", Enabled = "", BackColor = Null; Visible: in its own code - its value read
   is the control's and its containers', not the one set) */
static vbvar ctl_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    /* (the intrinsic controls only: a UserControl's Property Let is the program's code - VB6 does not call it at all,
       f_uctl; an ActiveX control's own properties are its own) */
    if (kind != VBM_LET || argc != 1 || !*name || vb_errpend || !strcasecmp(name, "visible") ||
        (argv[0].vt != VT_BSTR && argv[0].vt != VT_NULL) || !o || !vb_oid(o)->ext || C(o)->kind >= K_OCX)
        return ctl_member_raw(o, name, kind, argc, argv, found);
    int f2 = 0;
    vbvar old = ctl_member_raw(o, name, VBM_GET, 0, nullptr, &f2);
    bool had = !vb_errpend && f2 && (old.vt == VT_BOOL || old.vt == VT_I2 || old.vt == VT_I4 || old.vt == VT_R4 ||
                                     old.vt == VT_R8 || old.vt == VT_CY || old.vt == VT_DATE || old.vt == VT_UI1);
    vb_errpend = 0;                             /* (a property that cannot be read) */
    vbvar r = ctl_member_raw(o, name, kind, argc, argv, found);
    vb_i32 en = vb_err_number_pending();
    if (had && (en == 13 || en == 94)) {
        void *e = vb_err_stash();
        int f3 = 0;
        vbvar rr = ctl_member_raw(o, name, VBM_LET, 1, &old, &f3);
        vb_vfree(&rr);
        vb_errpend = 0;
        vb_err_unstash(e);
    }
    vb_vfree(&old);
    return r;
}
static vbvar ctl_member_raw(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    Ctl *c = C(o);
    std::string n = lower(name);
    bool set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!c || !c->form) { vb_raise(91); return vb_v_empty(); }
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    if (n == "name") { if (set) { vb_raise(382); return vb_v_empty(); } return vstr(c->name); }
    if (n == "index") { if (c->index < 0) { vb_raise(343); return vb_v_empty(); } return vb_v_i((vb_i16)c->index); }
    if (n == "tag") { if (set) { c->tag = qs(vb_v2s(val)); return vb_v_empty(); } return vstr(c->tag); }
    if (n == "parent") return vb_vtmp(vb_v_obj(c->form->form));
    if (c->ax) {                                /* an ActiveX control: the Extender, else the control itself */
        if (n == "object") { if (set) { vb_raise(383); return vb_v_empty(); } return vb_vtmp(vb_v_obj(vb_ax_object(c->ax))); }
        /* the VBControlExtender of one Controls.Add made has no default member: VarType 9, CStr(x) 438 (VB6 oracle
           DEV-26X/tname); x.Object has the control's */
        if (c->added && n.empty()) { vb_raise(438); return vb_v_empty(); }
        /* invisible at run time: Left / Top only at design time (VB6 oracle f_ocxscript), the rest the control's */
        if (c->axunseen && (n == "left" || n == "top")) { vb_raise(set ? 382 : 393); return vb_v_empty(); }
        if (c->axhidden && !ax_extender(n)) { vb_raise(438); return vb_v_empty(); }
        /* VB6's form: its WebBrowser tells ReadyState 1 until it navigates, or until Silent / Offline (VB6 oracles
           f_web: 1 at Form_Load; DEV-34 w34: 4 after Silent and Offline); IE in our window says 4 at once */
        if (c->iefresh) {
            if (n == "readystate" && !set) return vb_v_l(1);
            if (n == "silent" || n == "offline" || n.compare(0, 2, "go") == 0 || n == "navigate" || n == "navigate2"
                || n == "refresh" || n == "refresh2" || n == "stop" || n == "document") c->iefresh = false;
        }
        if (c->axunseen || !ax_extender(n)) {   /* early bound in VB6: the names in the text of an error (com.c) */
            vb_com_set_early(1);
            vbvar r = vb_late_o(vb_ax_object(c->ax), n.c_str(), kind, argc, argv);
            vb_com_set_early(0);
            return r;
        }
    }
    if (c->kind == K_OCX && ocx_unseen(c->ocx)) {   /* invisible at run time (the Script Control): as an ActiveX one */
        if (n == "left" || n == "top") { vb_raise(set ? 382 : 393); return vb_v_empty(); }
        int f2 = 0;
        vbvar r = ocx_member(c, n, kind, set, val, argc, argv, &f2);
        if (f2 || vb_errpend) return r;
        vb_raise(438);
        return vb_v_empty();
    }
    if (c->kind == K_OCX && n == "object") {   /* a control of an .ocx: x.Object is the control itself (MR's
                                                   mBrowser.Object.Navigate, Discord 2026-12-08) */
        if (set) { vb_raise(383); return vb_v_empty(); }
        return vb_vtmp(vb_v_obj(o));
    }
    if (c->kind == K_USER) {                    /* its own members, then those of the Extender */
        vbvar r = uctl_member(c, n, kind, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    if (c->kind == K_DIALOG) return dialog_member(c, n, set, val, found);
    if (c->kind == K_OLE) {
        vbvar r = ole_member(c, n, kind, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    if (c->kind == K_DATA) {
        vbvar r = data_member(c, n, kind, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    } else if (n.compare(0, 4, "data") == 0 && !(c->kind == K_OCX && ocx_data_aware(c->ocx))) {   /* DataField, DataSource, DataChanged of a bound control */
        vbvar r = bound_member(c, n, set, val, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    if (c->kind == K_OCX && c->ocx) {
        vbvar r = ocx_member(c, n, kind, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    if (c->wl) {                                /* a Windowless Control: what the .ocx does otherwise (wless.inc) */
        vbvar r = wl_member(c, n, kind, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    if (c->kind == K_MENU) {
        vbvar r = menu_member(c, n, set, val, found);
        return r;
    }
    if (c->kind >= K_IMAGE || c->kind == K_PICTURE) {
        vbvar r = more_member(c, n, kind, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
        if (c->kind == K_IMAGE && (n == "backcolor" || n == "forecolor" || n == "hwnd" || n == "tabindex" || n == "setfocus" || n.compare(0, 4, "font") == 0)) { *found = 0; return r; }
        if ((c->kind == K_SHAPE || c->kind == K_LINE) && !(n == "visible" || n == "left" || n == "top" || n == "width" || n == "height" || n == "move" || n == "container" || n == "zorder" || n == "refresh")) { *found = 0; return r; }
        /* a Line has X1 Y1 X2 Y2, not Left Top Width Height Move (VB6: 438) */
        if (c->kind == K_LINE && (n == "left" || n == "top" || n == "width" || n == "height" || n == "move")) { *found = 0; return r; }
    }
    /* the scroll bars have no colours and no font (VB6: 438) */
    if ((c->kind == K_HSCROLL || c->kind == K_VSCROLL) && (n == "backcolor" || n == "forecolor" || n.compare(0, 4, "font") == 0)) {
        *found = 0; return vb_v_empty();
    }
    /* a Timer has no window, no place in the tab order, no container (VB6 oracle DEV-29 w1: 438) */
    if (c->kind == K_TIMER && (n == "hwnd" || n == "hdc" || n == "tabindex" || n == "container" || n == "tabstop")) {
        *found = 0; return vb_v_empty();
    }
    if (n == "tooltiptext") {
        if (set) { c->tooltip = qs(vb_v2s(val)); if (c->w) c->w->setToolTip(c->tooltip); return vb_v_empty(); }
        return vstr(c->tooltip);
    }
    { vbvar dr; if (dde_member(c, nullptr, n, set, argc, argv, &dr)) return dr; }
    if (n == "whatsthishelpid" || n == "helpcontextid") {     /* F1, What's This (help.inc) */
        if (set) { c->misc[n] = vb_v2l(val); return vb_v_empty(); }
        return vb_v_l(ctl_helpid(c, n.c_str()));
    }
    if (n == "showwhatsthis") { whatsthis_ctl(c, QCursor::pos()); return vb_v_empty(); }   /* at the mouse pointer (h1) */
    if (n == "oledragmode" || n == "oledropmode") {
        auto &slot = c->misc[n];
        if (set) { slot = vb_v2l(val); return vb_v_empty(); }
        return vb_v_l(slot);
    }
    /* TabStop: the controls that can have the focus (False: Tab passes them, a click still gives it) */
    if (n == "tabstop" && c->kind != K_LABEL && c->kind != K_IMAGE && c->kind != K_SHAPE && c->kind != K_LINE &&
        c->kind != K_TIMER && c->kind != K_FRAME && c->kind != K_MENU) {
        auto it = c->misc.find(n);
        vb_i32 cur = it != c->misc.end() ? it->second : (c->def ? (propn(c->def->props, "TabStop", 1) ? -1 : 0) : -1);
        if (!set) return vb_v_bool(cur);
        bool on = vb_v2bool(val) != 0;
        c->misc[n] = on ? -1 : 0;
        if (c->w && c->w->focusPolicy() != Qt::NoFocus) c->w->setFocusPolicy(on ? Qt::StrongFocus : Qt::ClickFocus);
        return vb_v_empty();
    }
    /* kept as VB6 has them (what they change is not drawn): Label.UseMnemonic, the mask of graphical buttons */
    if ((n == "usemnemonic" && c->kind == K_LABEL) ||
        ((n == "usemaskcolor" || n == "maskcolor") && (c->kind == K_COMMAND || c->kind == K_CHECK || c->kind == K_OPTION))) {
        static const std::map<std::string, std::pair<const char *, vb_i32>> dflt = {
            { "usemnemonic", { "UseMnemonic", 1 } }, { "usemaskcolor", { "UseMaskColor", 0 } }, { "maskcolor", { "MaskColor", 0xC0C0C0 } } };
        auto d = dflt.at(n);
        auto it = c->misc.find(n);
        vb_i32 cur = it != c->misc.end() ? it->second : (c->def ? (vb_i32)propn(c->def->props, d.first, d.second) : d.second);
        if (n != "maskcolor") cur = cur ? -1 : 0;
        if (!set) return n == "maskcolor" ? vb_v_l(cur) : vb_v_bool(cur);
        c->misc[n] = n == "maskcolor" ? vb_v2l(val) : (vb_v2bool(val) ? -1 : 0);
        return vb_v_empty();
    }
    if (n == "left" || n == "top" || n == "width" || n == "height") {
        double *p = n == "left" ? &c->left : n == "top" ? &c->top : n == "width" ? &c->width : &c->height;
        bool vert = n == "top" || n == "height", pos = n == "left" || n == "top";
        /* the ActiveX control itself through its Extender (msvbvm60's UserControl.Height of a control of VB6): twips,
           not the ScaleMode of the form (VB6 oracle VB-TESTS/DEV-INNOVA/sz, a form in pixels) */
        bool tw = c->kind == K_OTHER && vb_com_ccw_self() == o;
        if (set) { *p = whole_twips(tw ? vb_v2d(val) : to_twips(c, vb_v2d(val), vert, pos)); ctl_geometry(c); return vb_v_empty(); }
        return vb_v_f((float)(tw ? *p : from_twips(c, *p, vert, pos)));
    }
    if (n == "visible") {
        if (set) {
            /* the control that has the focus hidden: the focus goes to the next one of the tab order (VB6 oracle
               DEV-29 w1: LostFocus, GotFocus; no Validate). Show in Form_Load gave the first control the focus at
               once in VB6 (its GotFocus later); here the activation is still to come */
            bool want = vb_v2bool(val) != 0;
            if (vb_errpend) return vb_v_empty();    /* (Visible = "": error 13, the control as it was - VB6, MR's School) */
            Ctl *had = !c->form ? nullptr : c->form->focus ? C(c->form->focus) :
                       c->form->activate_pending && c->form->visible ? first_focusable(c->form) : nullptr;
            c->visible = want;
            if (!c->visible && had == c && c->form->visible) {
                if (!c->form->focus) {
                    focus_to(c->form, c, false);
                    vbobj me = c->self;
                    vb_oaddref(me);
                    post([me]() { Ctl *x = C(me); if (x && x->form) fire_ctl(x, "gotfocus"); vb_orelease(me); });
                }
                Ctl *next = nullptr, *first = nullptr;
                for (vbobj h : c->form->ctls) {
                    Ctl *d = C(h);
                    if (d == c || !can_focus(d) || propn(d->def->props, "TabStop", -1) == 0) continue;
                    if (!first || d->tabindex < first->tabindex) first = d;
                    if (d->tabindex > c->tabindex && (!next || d->tabindex < next->tabindex)) next = d;
                }
                if (!next) next = first;
                if (next) { focus_to(c->form, next, true, false); if (QWidget *fw = focus_widget(next)) fw->setFocus(Qt::OtherFocusReason); }
            }
            if (c->w) c->w->setVisible(c->visible); if (c->align && c->form) align_layout(c->form); if (c->kind == K_USER) uctl_visible(c); return vb_v_empty(); }
        /* VB6 answers whether the control is on the screen: False in Form_Load (t: f_basic) */
        if (c->kind == K_IMAGE || c->kind == K_SHAPE || c->kind == K_LINE) return vb_v_bool(c->visible ? -1 : 0);
        bool on = c->visible && c->form->visible;
        for (vbobj p = c->container; on && p; p = C(p)->container) on = C(p)->visible;
        return vb_v_bool(on ? -1 : 0);
    }
    if (n == "enabled") {
        if (set) { c->enabled = vb_v2bool(val) != 0; if (c->w) c->w->setEnabled(c->enabled); timer_update(c); return vb_v_empty(); }
        return vb_v_bool(c->enabled ? -1 : 0);
    }
    if (n == "tabindex") { if (set) { c->tabindex = vb_v2i(val); return vb_v_empty(); } return vb_v_i((vb_i16)c->tabindex); }
    if (n == "causesvalidation") { if (set) { c->causesval = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(c->causesval ? -1 : 0); }
    /* RightToLeft: as on a Windows that is not BiDi (VB6 on Greek Windows 7, t: f_rtl) - it can be set, it stays False */
    if (n == "righttoleft" && c->kind != K_TIMER && c->kind != K_IMAGE && c->kind != K_SHAPE && c->kind != K_LINE &&
        c->kind != K_MENU) { if (set) return vb_v_empty(); return vb_v_bool(0); }
    if ((c->kind == K_CHECK || c->kind == K_OPTION) && n == "alignment") {   /* 0 left justify, 1 right justify */
        if (set) {
            int a = vb_v2i(val);
            if (a < 0 || a > 1) { vb_raise(380); return vb_v_empty(); }
            if (c->w) { c->w->setProperty("lbalign", a); c->w->setLayoutDirection(a ? Qt::RightToLeft : Qt::LeftToRight); }
            return vb_v_empty();
        }
        return vb_v_i((vb_i16)(c->w ? c->w->property("lbalign").toInt() : 0));
    }
    if (n == "dragmode") { if (set) { c->dragmode = vb_v2i(val); return vb_v_empty(); } return vb_v_i((vb_i16)c->dragmode); }
    if (n == "drag") {
        long act = arg_l(argc, argv, 0, 1);
        if (act == 1) drag_begin(c);
        else if (drag_src == c->self) drag_end(cursor_pos, act == 2);
        return vb_v_empty();
    }
    if (n == "mousepointer") {
        if (!set) return vb_v_i((vb_i16)c->mousepointer);
        c->mousepointer = vb_v2i(val);
        apply_pointer(c->w, c->mousepointer, c->mouseicon);
        return vb_v_empty();
    }
    if (n == "mouseicon") return mouseicon_member(&c->mouseicon, c->w, c->mousepointer, set, val);
    if (n == "container" && set && val.vt == VT_DISPATCH && val.u.o && c->w) {
        /* Set .Container = a Frame, a PictureBox, a container of an .ocx (SSFrame, SSPanel: DEV-30 f_threed) or the
           form; Left and Top stay as they are, in the new container */
        vbobj po = vb_oid(val.u.o);
        QWidget *par = nullptr;
        if (po == vb_oid(c->form->form)) par = c->form->canvas;
        else if (std::find(c->form->ctls.begin(), c->form->ctls.end(), po) != c->form->ctls.end() && po != c->self) {
            Ctl *pc = C(po);
            bool ok = pc->kind == K_FRAME || pc->kind == K_PICTURE || (pc->kind == K_OCX && ocx_is_container(pc->ocx)) ||
                      (pc->kind == K_USER && pc->uc && propn(fstate(pc->uc)->def->props, "ControlContainer", 0) != 0);
            /* (a user control that is a container: jcFrames of PSC's juan-carlos demo - 425 before, robot p48) */
            if (!ok && pc->kind == K_OCX) return vb_v_empty();      /* (another .ocx: as before) */
            if (!ok) { vb_raise(425); return vb_v_empty(); }
            for (vbobj p = po; p; p = C(p)->container) if (p == c->self) { vb_raise(5); return vb_v_empty(); }
            par = pc->w;
        }
        if (!par) return vb_v_empty();
        c->container = par == c->form->canvas ? nullptr : po;
        c->w->setParent(par);
        ctl_geometry(c);
        c->w->setVisible(c->visible);
        c->w->raise();
        return vb_v_empty();
    }
    if (n == "container") return vb_vtmp(vb_v_obj(c->container ? c->container : c->form->form));
    if (n == "hdc" && c->g && c->g->autoredraw && c->g->grow_failed) { vb_raise(480); return vb_v_empty(); }
#ifdef _WIN32
    if (n == "hdc" && c->g) { vb_i32 d = rdc_hdc(c->g); if (d) return vb_v_l(d); }   /* a real DC (realdc.inc) */
#endif
    if (n == "hwnd" || n == "hdc") return vb_v_l(hwnd_of(c->w, c->kind == K_PICTURE));
    if (n == "setfocus") {
        /* a control of an .ocx that does not take the focus here (the WebBrowser): no error, ActiveControl stays as it
           is (VB6 oracle DEV-26X/focus: SetFocus of Internet Explorer's control) */
        if (c->kind == K_OCX && c->visible && c->enabled && c->form->visible && !ocx_focusable(c->ocx)) return vb_v_empty();
        if (!can_focus(c) || !c->form->visible) { vb_raise(5); return vb_v_empty(); }   /* Invalid procedure call or argument */
        focus_to(c->form, c);
        return vb_v_empty();
    }
    if (n == "move") {                          /* (an ActiveX control itself through its Extender: twips, as above) */
        bool tw = c->kind == K_OTHER && vb_com_ccw_self() == o;
        auto tt = [&](double v, bool vert, bool pos) { return whole_twips(tw ? v : to_twips(c, v, vert, pos)); };
        if (argc > 0) c->left = tt(vb_v2d(argv[0]), false, true);
        if (argc > 1 && !vb_ismissing(argv[1])) c->top = tt(vb_v2d(argv[1]), true, true);
        if (argc > 2 && !vb_ismissing(argv[2])) c->width = tt(vb_v2d(argv[2]), false, false);
        if (argc > 3 && !vb_ismissing(argv[3])) c->height = tt(vb_v2d(argv[3]), true, false);
        ctl_geometry(c);
        return vb_v_empty();
    }
    if (n == "zorder") {                        /* ZOrder [0 | 1]: to the top / the bottom of its container, the graphical
                                                   controls (Label, Image, Shape, Line) staying under the others (the
                                                   panes of a wizard: fraWiz(i).ZOrder of the DirectPlay samples) */
        if (c->w && c->w->parentWidget()) {
            auto light = [](Ctl *x) { return x->kind == K_LABEL || x->kind == K_SHAPE || x->kind == K_LINE || x->kind == K_IMAGE; };
            QWidget *par = c->w->parentWidget();
            const QObjectList &kids = par->children();
            QWidget *lowest = nullptr;               /* the lowest windowed control beside it */
            int at = INT_MAX;
            for (vbobj h : c->form->ctls) {
                Ctl *d = C(h);
                if (d == c || !d->w || d->w->parentWidget() != par || light(d) || d->kind == K_MENU) continue;
                int k = (int)kids.indexOf(d->w);
                if (k >= 0 && k < at) { at = k; lowest = d->w; }
            }
            bool bottom = argc > 0 && !vb_ismissing(argv[0]) && vb_v2l(argv[0]) != 0;
            if (light(c)) { if (bottom || !lowest) { if (bottom) c->w->lower(); else c->w->raise(); } else c->w->stackUnder(lowest); }
            else if (bottom && lowest) c->w->stackUnder(lowest);
            else if (bottom) c->w->lower();
            else c->w->raise();
        }
        return vb_v_empty();
    }
    if (n == "refresh") return vb_v_empty();
    if (c->kind != K_TIMER) {
        if (n == "backcolor") {
            if (!set) return vb_v_l((vb_i32)c->back);
            c->back = vb_v2l(val);
            if (c->g) { c->g->back = c->back; gfx_cls(c->g); }
            apply_look(c);
            return vb_v_empty();
        }
        if (n == "forecolor" && c->kind != K_COMMAND) {
            if (!set) return vb_v_l((vb_i32)c->fore);
            c->fore = vb_v2l(val);
            if (c->g) c->g->fore = c->fore;
            apply_look(c);
            return vb_v_empty();
        }
        vbvar r = font_prop(c->self, &c->font, n, set, val, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    switch (c->kind) {
    case K_COMMAND:
        if (n == "caption") { if (set) { c->caption = qs(vb_v2s(val)); if (auto *b = qobject_cast<QPushButton *>(c->w.data())) b->setText(btn_text(c)); return vb_v_empty(); } return vstr(c->caption); }
        if (n == "value") { if (set) { if (vb_v2bool(val)) fire_ctl(c, "click"); return vb_v_empty(); } return vb_v_bool(0); }
        break;
    case K_LABEL: case K_FRAME:
        if (n == "caption") {
            if (set) {
                QString t = qs(vb_v2s(val));
                if (c->kind == K_LABEL) { label_caption(c, t, true); return vb_v_empty(); }
                c->caption = t;
                if (auto *g = qobject_cast<QGroupBox *>(c->w.data())) g->setTitle(c->caption);
                return vb_v_empty();
            }
            return vstr(c->caption);
        }
        if (c->kind == K_LABEL && (n == "autosize" || n == "wordwrap")) {
            bool &b = n == "autosize" ? c->autosize : c->wordwrap;
            if (!set) return vb_v_bool(b ? -1 : 0);
            b = vb_v2bool(val) != 0;
            label_style(c, qobject_cast<QLabel *>(c->w.data()));
            label_fit(c);
            return vb_v_empty();
        }
        if (c->kind == K_LABEL && n == "alignment") {
            if (!set) return vb_v_i((vb_i16)c->alignment);
            int v = vb_v2i(val);
            if (v < 0 || v > 2) { vb_raise(380); return vb_v_empty(); }
            c->alignment = v;
            label_style(c, qobject_cast<QLabel *>(c->w.data()));
            return vb_v_empty();
        }
        if (c->kind == K_LABEL && n == "backstyle") {
            if (!set) return vb_v_i((vb_i16)c->backstyle);
            c->backstyle = vb_v2i(val) ? 1 : 0;
            apply_look(c);
            return vb_v_empty();
        }
        break;
    case K_TEXT:
        if (n == "text") { if (set) { set_text(c, qs(vb_v2s(val)), true); return vb_v_empty(); } return vstr(get_text(c)); }
        if ((n == "selstart" || n == "sellength" || n == "seltext") && qobject_cast<QPlainTextEdit *>(c->w.data())) {
            /* positions of VB6 count CR LF as two characters; Qt has one (\n) */
            auto *pe = qobject_cast<QPlainTextEdit *>(c->w.data());
            QString q = pe->toPlainText();
            auto vbpos = [&](int qp) { return qp + (int)q.left(qp).count('\n'); };
            auto qpos = [&](int vp) { int i = 0, v = 0; while (i < q.size() && v < vp) { v += q[i] == '\n' ? 2 : 1; i++; } return i; };
            QTextCursor tc = pe->textCursor();
            int a = tc.selectionStart(), b = tc.selectionEnd();
            if (!set) {
                if (n == "selstart") return vb_v_l(vbpos(a));
                if (n == "sellength") return vb_v_l(vbpos(b) - vbpos(a));
                return vstr(q.mid(a, b - a).replace('\n', QStringLiteral("\r\n")));
            }
            if (n == "selstart") { int v = vb_v2l(val); if (v < 0) { vb_raise(380); return vb_v_empty(); } tc.setPosition(qpos(v)); pe->setTextCursor(tc); return vb_v_empty(); }
            if (n == "sellength") {
                int v = vb_v2l(val); if (v < 0) { vb_raise(380); return vb_v_empty(); }
                tc.setPosition(a); tc.setPosition(qpos(vbpos(a) + v), QTextCursor::KeepAnchor); pe->setTextCursor(tc); return vb_v_empty();
            }
            QString ins = qs(vb_v2s(val)).replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
            tc.insertText(ins);                     /* fires Change (textChanged) */
            pe->setTextCursor(tc);
            return vb_v_empty();
        }
        if (n == "selstart" || n == "sellength" || n == "seltext") {
            auto *le = qobject_cast<QLineEdit *>(c->w.data());
            if (!le) break;
            int start = le->hasSelectedText() ? le->selectionStart() : le->cursorPosition();
            int len = le->hasSelectedText() ? (int)le->selectedText().size() : 0;
            if (!set) return n == "selstart" ? vb_v_l(start) : n == "sellength" ? vb_v_l(len) : vstr(le->selectedText());
            if (n == "selstart") { le->setCursorPosition(vb_v2l(val)); return vb_v_empty(); }
            if (n == "sellength") { le->setSelection(start, vb_v2l(val)); return vb_v_empty(); }
            QString t = le->text(); t.replace(start, len, qs(vb_v2s(val)));
            set_text(c, t, true);
            le->setCursorPosition(start + (int)qs(vb_v2s(val)).size());
            return vb_v_empty();
        }
        if (n == "locked") {
            auto *le = qobject_cast<QLineEdit *>(c->w.data());
            auto *pe = qobject_cast<QPlainTextEdit *>(c->w.data());
            if (set) { if (le) le->setReadOnly(vb_v2bool(val) != 0); if (pe) pe->setReadOnly(vb_v2bool(val) != 0); return vb_v_empty(); }
            return vb_v_bool((le && le->isReadOnly()) || (pe && pe->isReadOnly()) ? -1 : 0);
        }
        if (n == "multiline") { if (set) { vb_raise(382); return vb_v_empty(); } return vb_v_bool(qobject_cast<QPlainTextEdit *>(c->w.data()) ? -1 : 0); }
        if (n == "scrollbars") { if (set) { vb_raise(382); return vb_v_empty(); } return vb_v_i((vb_i16)propn(c->def->props, "ScrollBars", 0)); }
        if (n == "maxlength") { auto *le = qobject_cast<QLineEdit *>(c->w.data()); if (set) { if (le) le->setMaxLength(vb_v2l(val) ? vb_v2l(val) : 32767); return vb_v_empty(); } return vb_v_l(le && le->maxLength() != 32767 ? le->maxLength() : 0); }
        break;
    case K_CHECK:
        if (n == "caption") { if (set) { c->caption = qs(vb_v2s(val)); if (auto *b = qobject_cast<QCheckBox *>(c->w.data())) b->setText(btn_text(c)); return vb_v_empty(); } return vstr(c->caption); }
        if (n == "value") {
            if (!set) return vb_v_i((vb_i16)c->value);
            int v = vb_v2i(val);
            if (v < 0 || v > 2) { vb_raise(380); return vb_v_empty(); }
            if (v == c->value) return vb_v_empty();
            c->value = v;
            if (auto *b = qobject_cast<QCheckBox *>(c->w.data())) { QSignalBlocker bl(b); b->setTristate(v == 2); b->setCheckState(v == 0 ? Qt::Unchecked : v == 1 ? Qt::Checked : Qt::PartiallyChecked); }
            fire_ctl(c, "click");
            return vb_v_empty();
        }
        break;
    case K_OPTION:
        if (n == "caption") { if (set) { c->caption = qs(vb_v2s(val)); if (auto *b = qobject_cast<QRadioButton *>(c->w.data())) b->setText(btn_text(c)); return vb_v_empty(); } return vstr(c->caption); }
        if (n == "value") {
            auto *rb = qobject_cast<QRadioButton *>(c->w.data());
            if (!set) return vb_v_bool(rb && rb->isChecked() ? -1 : 0);
            bool on = vb_v2bool(val) != 0;
            if (!rb || rb->isChecked() == on) return vb_v_empty();
            { QSignalBlocker bl(rb); if (on) rb->setChecked(true); else { rb->setAutoExclusive(false); rb->setChecked(false); rb->setAutoExclusive(true); } }
            if (on) fire_ctl(c, "click");
            return vb_v_empty();
        }
        break;
    case K_LIST: case K_COMBO: case K_FILE: case K_DRIVE: {
        if (c->kind != K_LIST && c->kind != K_COMBO && (n == "additem" || n == "removeitem" || n == "clear" || n == "text" || n == "itemdata" || n == "newindex")) break;
        vbvar r = list_member(c, n, kind, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
        break;
    }
    case K_PICTURE: {
        vbvar r = gfx_member(c->g, n, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
        if (n == "borderstyle") return vb_v_i((vb_i16)propn(c->def->props, "BorderStyle", 1));
        break;
    }
    case K_TIMER:
        if (n == "interval") {
            if (!set) return vb_v_l(c->interval);
            int v = vb_v2l(val);
            if (v < 0 || v > 65535) { vb_raise(380); return vb_v_empty(); }
            c->interval = v; timer_update(c);
            return vb_v_empty();
        }
        break;
    default: break;
    }
    /* what is left of VB6's members: Default / Cancel of a button, the ComboBox's text box, design-time
     * properties read at run time (Appearance, BorderStyle of a Label), DragIcon */
    if ((c->kind == K_COMMAND || (c->kind == K_OCX && ocx_defcancel(c->ocx)) || (c->uc && propn(fstate(c->uc)->def->props, "DefaultCancel", 0) != 0))
            && (n == "default" || n == "cancel")) {   /* a user control with DefaultCancel: its Extender has them */
        auto it = c->misc.find(n);
        vb_i32 cur = it != c->misc.end() ? it->second : (c->def ? (vb_i32)propn(c->def->props, n == "default" ? "Default" : "Cancel", 0) : 0);
        if (!set) return vb_v_bool(cur ? -1 : 0);
        c->misc[n] = vb_v2bool(val) ? -1 : 0;
        if (vb_v2bool(val) && (c->kind == K_COMMAND || c->kind == K_OCX) && c->form)    /* one Default / Cancel button on a form */
            for (vbobj o : c->form->ctls) {
                Ctl *d = C(o);
                if (d && d != c && (d->kind == K_COMMAND || (d->kind == K_OCX && ocx_defcancel(d->ocx)))) { d->misc[n] = 0; if (d->kind == K_OCX && d->w) d->w->update(); }
            }
        if (c->kind == K_OCX && c->w) c->w->update();
        if (n == "default") if (auto *b = qobject_cast<QPushButton *>(c->w.data())) { b->setDefault(vb_v2bool(val) != 0); b->setAutoDefault(vb_v2bool(val) != 0); }
        return vb_v_empty();
    }
    if (c->kind == K_COMBO && (n == "selstart" || n == "sellength" || n == "seltext" || n == "locked")) {
        auto *cb = qobject_cast<QComboBox *>(c->w.data());
        QLineEdit *le = cb ? cb->lineEdit() : nullptr;
        if (n == "locked") {
            auto it = c->misc.find(n);
            if (!set) return vb_v_bool(it != c->misc.end() && it->second ? -1 : 0);
            c->misc[n] = vb_v2bool(val) ? -1 : 0;
            if (le) le->setReadOnly(vb_v2bool(val) != 0);
            if (cb) cb->setEnabled(c->enabled);
            return vb_v_empty();
        }
        if (!le) return n == "seltext" ? vstr(QString()) : vb_v_l(0);
        int start = le->hasSelectedText() ? le->selectionStart() : le->cursorPosition(), len = le->selectedText().size();
        if (!set) return n == "selstart" ? vb_v_l(start) : n == "sellength" ? vb_v_l(len) : vstr(le->selectedText());
        if (n == "selstart") le->setCursorPosition(vb_v2l(val));
        else if (n == "sellength") le->setSelection(start, vb_v2l(val));
        else le->insert(qs(vb_v2s(val)));
        return vb_v_empty();
    }
    if (n == "appearance") { if (set) return vb_v_empty(); return vb_v_i((vb_i16)(c->def ? propn(c->def->props, "Appearance", 1) : 1)); }
    if (n == "borderstyle" && c->kind == K_LABEL) {
        auto it = c->misc.find(n);
        vb_i32 cur = it != c->misc.end() ? it->second : (c->def ? (vb_i32)propn(c->def->props, "BorderStyle", 0) : 0);
        if (!set) return vb_v_i((vb_i16)cur);
        c->misc[n] = vb_v2l(val);
        if (auto *f = qobject_cast<QFrame *>(c->w.data())) f->setFrameStyle(vb_v2l(val) ? (QFrame::Panel | QFrame::Sunken) : QFrame::NoFrame);
        return vb_v_empty();
    }
    if (n == "dragicon") return set ? vb_v_empty() : vb_vtmp(vb_v_obj(new_pic(QImage(), 0)));
    if ((c->kind == K_COMMAND || c->kind == K_CHECK || c->kind == K_OPTION) &&
            (n == "picture" || n == "downpicture" || n == "disabledpicture")) {
        int i = n == "picture" ? 0 : n == "downpicture" ? 1 : 2;
        if (set) {
            vbobj np = val.vt == VT_DISPATCH && val.u.o && pic_of(val.u.o) ? vb_oid(val.u.o) : nullptr;
            if (np) vb_oaddref(np);
            if (c->btnpic[i]) vb_orelease(c->btnpic[i]);
            c->btnpic[i] = np;
            button_icon(c);
            return vb_v_empty();
        }
        return vb_vtmp(vb_v_obj(picture_get(&c->btnpic[i])));
    }
    if (n == "style" && c->def && (c->kind == K_COMMAND || c->kind == K_CHECK || c->kind == K_OPTION ||
                                   c->kind == K_LIST || c->kind == K_COMBO)) {
        if (set) { vb_raise(382); return vb_v_empty(); }     /* read-only at run time */
        return vb_v_i((vb_i16)propn(c->def->props, "Style", 0));
    }
    if (c->kind == K_TEXT && n == "passwordchar") {
        auto it = c->misc.find(n);
        QString cur;
        if (it != c->misc.end()) { if (it->second) cur = QChar((char16_t)it->second); }
        else if (c->def) prop(c->def->props, "PasswordChar", &cur);
        if (!set) return vstr(cur.left(1));
        QString v = qs(vb_v2s(val)).left(1);
        c->misc[n] = v.isEmpty() ? 0 : v[0].unicode();
        if (auto *le = qobject_cast<QLineEdit *>(c->w.data())) le->setEchoMode(v.isEmpty() ? QLineEdit::Normal : QLineEdit::Password);
        return vb_v_empty();
    }
    if (c->kind == K_TEXT && n == "alignment") {
        if (!set) return vb_v_i((vb_i16)c->alignment);
        int v = (int)vb_v2l(val);
        if (v < 0 || v > 2) { vb_raise(380); return vb_v_empty(); }
        c->alignment = v;
        Qt::Alignment a = v == 1 ? Qt::AlignRight : v == 2 ? Qt::AlignHCenter : Qt::AlignLeft;
        if (auto *le = qobject_cast<QLineEdit *>(c->w.data())) le->setAlignment(a | Qt::AlignVCenter);
        return vb_v_empty();
    }
    if (c->kind == K_LIST && n == "columns") {
        auto it = c->misc.find(n);
        vb_i32 cur = it != c->misc.end() ? it->second : (c->def ? (vb_i32)propn(c->def->props, "Columns", 0) : 0);
        if (!set) return vb_v_i((vb_i16)cur);
        vb_i32 v = vb_v2l(val);
        if (vb_errpend) return vb_v_empty();
        if (v < 0 || v > 32767) { vb_raise(380); return vb_v_empty(); }
        c->misc[n] = v;
        list_columns(LW(c), (int)v);
        return vb_v_empty();
    }
    if (c->kind == K_LIST && (n == "selcount" || n == "topindex")) {
        QListWidget *lw = LW(c);
        if (n == "selcount") { if (set) { vb_raise(382); return vb_v_empty(); } return vb_v_i((vb_i16)(lw ? lw->selectedItems().size() : 0)); }
        if (!set) {
            QListWidgetItem *it = lw ? lw->itemAt(2, 2) : nullptr;
            return vb_v_i((vb_i16)(it ? lw->row(it) : 0));
        }
        int i = (int)vb_v2l(val);
        if (!lw || i < 0 || i >= lw->count()) { if (!(lw && i == 0)) { vb_raise(380); return vb_v_empty(); } return vb_v_empty(); }
        lw->scrollToItem(lw->item(i), QAbstractItemView::PositionAtTop);
        return vb_v_empty();
    }
    if (n == "align" && c->def && c->def->parent < 0 && (c->kind == K_PICTURE || c->kind == K_DATA || c->kind == K_OCX || c->kind == K_USER)) {
        if (!set) return vb_v_i((vb_i16)c->align);
        int v = (int)vb_v2l(val);
        if (vb_errpend) return vb_v_empty();
        if (v < 0 || v > 4) { vb_raise(380); return vb_v_empty(); }
        if (v == 0 && c->form && c->form->mdi) return vb_v_empty();   /* (an MDIForm's controls are aligned: Align = 0
                                                                          is not taken, no error - VB6, DEV-SCH) */
        c->align = v;
        if (c->form) align_layout(c->form);
        return vb_v_empty();
    }
    if (n == "align" && c->def && c->def->parent >= 0 && c->kind == K_USER) {
        /* an alignable UserControl inside a container (Krool's ToolBar in a CoolBar: Extender.Align = vbAlignTop in
           InitProperties): the value is kept, the container places it */
        if (!set) return vb_v_i((vb_i16)c->align);
        int v = (int)vb_v2l(val);
        if (v < 0 || v > 4) { vb_raise(380); return vb_v_empty(); }
        c->align = v;
        return vb_v_empty();
    }
    if (n == "borderstyle") {                    /* a design-time property: read back, kept when set */
        auto it = c->misc.find(n);
        int dflt = (c->kind == K_TEXT || c->kind == K_LIST || c->kind == K_COMBO || c->kind == K_FILE || c->kind == K_DIR ||
                    c->kind == K_DRIVE || c->kind == K_FRAME || c->kind == K_PICTURE) ? 1 : 0;
        vb_i32 cur = it != c->misc.end() ? it->second : (c->def ? (vb_i32)propn(c->def->props, "BorderStyle", dflt) : dflt);
        if (!set) return vb_v_i((vb_i16)cur);
        c->misc[n] = vb_v2l(val);
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- control arrays */
static vbvar arr_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static void arr_clear(vbobj o) { delete (CtlArray *)o->ext; o->ext = nullptr; }
/* For Each oText In Me.txtFields: the elements in the order of their Index (the Data Form Wizard, DEV-9 df3) */
static vb_i32 arr_count(vbobj o) { return (vb_i32)((CtlArray *)vb_oid(o)->ext)->elems.size(); }
static vbvar arr_item(vbobj o, vb_i32 i)
{
    CtlArray *a = (CtlArray *)vb_oid(o)->ext;
    auto it = a->elems.begin();
    std::advance(it, i);
    return vb_vtmp(vb_v_obj(it->second));
}
static const vb_class CLS_ARRAY = { "Object", (vb_i32)sizeof(vbobjh), nullptr, nullptr, arr_clear, nullptr, 0, "item",
                                    arr_count, arr_item, nullptr, arr_member, nullptr };

static vbvar arr_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    CtlArray *a = (CtlArray *)vb_oid(o)->ext;
    std::string n = lower(name);
    *found = 1;
    (void)kind;
    if (n == "count") return vb_v_i((vb_i16)a->elems.size());
    if (n == "lbound") return vb_v_i((vb_i16)(a->elems.empty() ? 0 : a->elems.begin()->first));
    if (n == "ubound") return vb_v_i((vb_i16)(a->elems.empty() ? -1 : a->elems.rbegin()->first));
    if (n == "item") {
        if (argc < 1 || vb_ismissing(argv[0])) { vb_raise(450); return vb_v_empty(); }
        int i = (int)vb_v2l(argv[0]);           /* (an Empty index is 0, as in VB6) */
        if (vb_errpend) return vb_v_empty();
        auto it = a->elems.find(i);
        if (it == a->elems.end()) { vb_raise_arg(340, std::to_string(i).c_str()); return vb_v_empty(); }
        if (argc > 1) {                         /* Option1(1) = True: the element's default property */
            if (kind == VBM_LET || kind == VBM_SET) return vb_late_o(it->second, "", kind, argc - 1, argv + 1);
            return vb_late_o(it->second, "", VBM_GET, argc - 1, argv + 1);
        }
        return vb_vtmp(vb_v_obj(it->second));
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- collections (Forms, Controls) */
struct Coll { std::vector<vbobj> items; };
static vbvar coll_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    Coll *c = (Coll *)vb_oid(o)->ext;
    std::string n = lower(name);
    *found = 1;
    (void)kind;
    if (n == "count") return vb_v_i((vb_i16)c->items.size());
    if (n == "item") {
        if (argc > 0 && argv[0].vt == VT_BSTR) {
            QString want = qs(argv[0].u.s).toLower();
            for (vbobj x : c->items) {
                vbvar nm = vb_late_o(x, "name", VBM_GET, 0, nullptr);
                if (qs(vb_v2s(nm)).toLower() == want) return vb_vtmp(vb_v_obj(x));
            }
            vb_raise(730); return vb_v_empty();
        }
        long i = arg_l(argc, argv, 0, -1);
        if (i < 0 || i >= (long)c->items.size()) { vb_raise(9); return vb_v_empty(); }
        return vb_vtmp(vb_v_obj(c->items[(size_t)i]));
    }
    *found = 0;
    return vb_v_empty();
}
static vb_i32 coll_count(vbobj o) { return (vb_i32)((Coll *)vb_oid(o)->ext)->items.size(); }
static vbvar coll_item(vbobj o, vb_i32 i) { return vb_vtmp(vb_v_obj(((Coll *)vb_oid(o)->ext)->items[(size_t)i])); }
static void coll_clear(vbobj o) { Coll *c = (Coll *)o->ext; if (c) { for (vbobj x : c->items) vb_orelease(x); delete c; } o->ext = nullptr; }
static const vb_class CLS_COLL = { "Object", (vb_i32)sizeof(vbobjh), nullptr, nullptr, coll_clear, nullptr, 0, "item",
                                   coll_count, coll_item, nullptr, coll_member, nullptr };
static vbvar ctl_list_item(const std::vector<vbobj> &items, vb_i32 argc, vbvar *argv)
{                                               /* Controls(i), ContainedControls("Name"): an item of the list */
    if (argc > 0 && argv[0].vt == VT_BSTR) {
        QString want = qs(argv[0].u.s).toLower();
        for (vbobj x : items) {
            vbvar nm = vb_late_o(x, "name", VBM_GET, 0, nullptr);
            if (qs(vb_v2s(nm)).toLower() == want) return vb_vtmp(vb_v_obj(x));
        }
        vb_raise(730); return vb_v_empty();
    }
    long i = arg_l(argc, argv, 0, -1);
    if (i < 0 || i >= (long)items.size()) { vb_raise(9); return vb_v_empty(); }
    return vb_vtmp(vb_v_obj(items[(size_t)i]));
}
static vbobj make_coll(const std::vector<vbobj> &items)
{
    vbobj o = vb_onew(&CLS_COLL);
    Coll *c = new Coll;
    for (vbobj x : items) { vb_oaddref(x); c->items.push_back(x); }
    o->ext = c;
    return o;
}

/* ---------------------------------------------------------------- fonts of forms and controls */
static VFont *printer_font();
static VFont *font_of(vbobj owner)
{
    owner = vb_oid(owner);
    if (owner->cls->form) return &fstate(owner)->font;
    if (!strcmp(owner->cls->name, "Printer")) return printer_font();
    Ctl *c = C(owner);
    return c ? &c->font : nullptr;
}
static void font_changed(vbobj owner)
{
    owner = vb_oid(owner);
    if (owner->cls->form) { FormState *st = fstate(owner); if (st->canvas) st->canvas->setFont(qfont(st->font)); return; }
    if (!strcmp(owner->cls->name, "Printer")) return;
    Ctl *c = C(owner);
    if (c) apply_look(c);
}

/* ---------------------------------------------------------------- loading */
static bool white_kind(Kind k) { return k == K_TEXT || k == K_LIST || k == K_COMBO || k == K_DRIVE || k == K_DIR || k == K_FILE || k == K_OLE; }
static long default_back(Kind k) { return white_kind(k) ? 0x80000005L : 0x8000000FL; }
static long default_fore(Kind k) { return white_kind(k) ? 0x80000008L : 0x80000012L; }

static vbobj new_ctl_object(FormState *st, const vbf_ctldef *d, Kind k, const std::string &type)
{
    vbobj o = vb_onew(ctl_class(k, type));
    vb_oaddref(o);                              /* the form keeps it */
    Ctl *c = new Ctl;
    c->kind = k; c->type = type; c->form = st; c->self = o; c->def = d;
    c->wl = type.size() > 2 && type.compare(0, 2, "WL") == 0 && k != K_OCX && k != K_USER && k != K_OTHER;
    c->name = QString::fromUtf8(d->name);
    c->index = d->index;
    const char *const *p = d->props;
    c->left = propn(p, "Left", 0); c->top = propn(p, "Top", 0);
    c->width = propn(p, "Width", k == K_TIMER ? 420 : 1215); c->height = propn(p, "Height", k == K_TIMER ? 420 : 495);
    if (!prop(p, "Width", nullptr) && prop(p, "_ExtentX", nullptr)) {      /* an .ocx control: its size in HiMetric */
        c->width = std::round(propn(p, "_ExtentX", 0) * 1440.0 / 2540.0);
        c->height = std::round(propn(p, "_ExtentY", 0) * 1440.0 / 2540.0);
    }
    c->visible = propn(p, "Visible", -1) != 0;
    c->enabled = propn(p, "Enabled", -1) != 0;
    c->checked = propn(p, "Checked", 0) != 0;
    c->tabindex = (int)propn(p, "TabIndex", 0);
    prop(p, "Tag", &c->tag);
    prop(p, "ToolTipText", &c->tooltip);
    prop(p, "Shortcut", &c->shortcut);
    prop(p, "DataField", &c->datafield);
    prop(p, "DataSource", &c->datasource);
    dfmt_from_props(c, p);
    prop(p, "Caption", &c->caption);            /* not in the .frm: "" (VB6 oracle f_data: a Label) */
    c->value = (int)propn(p, "Value", 0);
    c->interval = (int)propn(p, "Interval", 0);
    c->back = propc(p, "BackColor", default_back(k));
    c->fore = propc(p, "ForeColor", default_fore(k));
    c->font = st->font;                         /* the .frm has a Font only when it is not the form's */
    font_from_props(&c->font, p);
    c->stretch = propn(p, "Stretch", 0) != 0;
    c->autosize = propn(p, "AutoSize", 0) != 0;
    c->shape = (int)propn(p, "Shape", 0);
    c->backstyle = (int)propn(p, "BackStyle", k == K_SHAPE ? 0 : 1);
    c->wordwrap = propn(p, "WordWrap", 0) != 0;
    c->alignment = (int)propn(p, "Alignment", 0);
    if (c->def->parent < 0) c->align = (int)propn(p, "Align", 0);    /* on the form itself */
    c->borderstyle = (int)propn(p, "BorderStyle", c->wl ? 0 : 1);   /* (the .ocx does not write its BorderStyle 0) */
    c->borderwidth = (int)propn(p, "BorderWidth", 1);
    c->bordercolor = propc(p, "BorderColor", 0x80000008L);
    c->fillcolor = propc(p, "FillColor", 0);
    c->fillstyle = (int)propn(p, "FillStyle", 1);
    c->x1 = propn(p, "X1", 0); c->y1 = propn(p, "Y1", 0); c->x2 = propn(p, "X2", 0); c->y2 = propn(p, "Y2", 0);
    c->smin = (int)propn(p, "Min", 0); c->smax = (int)propn(p, "Max", 32767);
    c->sval = (int)propn(p, "Value", 0);
    c->small = (int)propn(p, "SmallChange", 1); c->large = (int)propn(p, "LargeChange", 1);
    if (k == K_DIR || k == K_FILE) c->path = QDir::currentPath();
    prop(p, "Pattern", &c->pattern);
    c->f_archive = propn(p, "Archive", -1) != 0; c->f_hidden = propn(p, "Hidden", 0) != 0;
    c->f_normal = propn(p, "Normal", -1) != 0; c->f_readonly = propn(p, "ReadOnly", -1) != 0;
    c->f_system = propn(p, "System", 0) != 0;
    c->causesval = propn(p, "CausesValidation", -1) != 0;
    c->dragmode = (int)propn(p, "DragMode", 0);
    c->mousepointer = (int)propn(p, "MousePointer", 0);
    o->ext = c;
    st->ctls.push_back(o);
    return o;
}

/* Align: the controls at the edges of the client area, in the order of the form; on an MDIForm the
 * children have the rest */
static void align_layout(FormState *st)
{
    if (!st->w || aligning) return;
    bool any = false;
    for (vbobj co : st->ctls) if (C(co)->align && C(co)->w) any = true;
    if (!any) return;
    aligning = true;
    int x0 = 0, y0 = 0, W, H;
    if (st->mdi) {
        QMenuBar *mb = st->w->layout() ? qobject_cast<QMenuBar *>(st->w->layout()->menuBar()) : nullptr;
        y0 = mb && mb->isVisible() ? mb->sizeHint().height() : 0;
        W = st->w->width(); H = st->w->height() - y0;
    } else {
        if (!st->canvas) { aligning = false; return; }
        QRect cr = st->canvas->contentsRect();
        W = cr.width(); H = cr.height();
        /* before the form is shown (Form_Load) its canvas has no size yet: the client area of the .frm
         * (VB6 oracle f_cool: an aligned CoolBar is 7200 wide in Form_Load) */
        if (!st->shown_once) { W = (int)std::lround(st->clientw / TPP); H = (int)std::lround(st->clienth / TPP); }
    }
    int l = 0, r = W, t = 0, b = H;
    /* the controls aligned to the same side are stacked in the order of their places in the .frm (the order VB6
     * keeps: a Toolbar at Top 0 above a PictureBox at Top 540 written before it, aw1 frmBrowser / Explorer); one
     * that gets Align later goes after them */
    std::vector<vbobj> order;
    for (vbobj co : st->ctls) {
        Ctl *c = C(co);
        if (!c->align || !c->w) continue;
        if (!c->align_keyed) {
            c->align_keyed = true;
            c->align_key = c->align == 1 ? c->top : c->align == 2 ? -(c->top + c->height) :
                           c->align == 3 ? c->left : -(c->left + c->width);
            if (st->shown_once) c->align_key = 1e12;
        }
        order.push_back(co);
    }
    for (int side = 1; side <= 4; side++) {     /* sort each side in its own places */
        std::vector<size_t> places;
        std::vector<vbobj> same;
        for (size_t i = 0; i < order.size(); i++) if (C(order[i])->align == side) { places.push_back(i); same.push_back(order[i]); }
        std::stable_sort(same.begin(), same.end(), [](vbobj a, vbobj b) { return C(a)->align_key < C(b)->align_key; });
        for (size_t k = 0; k < places.size(); k++) order[places[k]] = same[k];
    }
    for (vbobj co : order) {
        Ctl *c = C(co);
        if (!c->align || !c->w) continue;
        if (st->mdi && c->w->parentWidget() != st->w) { c->w->setParent(st->w); c->w->setVisible(c->visible); }
        if (!c->visible) continue;
        int w = (int)std::lround(c->width / TPP), h = (int)std::lround(c->height / TPP);
        QRect g;
        switch (c->align) {
        case 1: g = QRect(l, t, r - l, h); t += h; break;
        case 2: g = QRect(l, b - h, r - l, h); b -= h; break;
        case 3: g = QRect(l, t, w, b - t); l += w; break;
        default: g = QRect(r - w, t, w, b - t); r -= w; break;
        }
        c->left = g.x() * TPP; c->top = g.y() * TPP; c->width = g.width() * TPP; c->height = g.height() * TPP;
        c->w->setGeometry(g.translated(x0, y0));
        if (c->g) gfx_resize(c->g, g.width() - 2 * border_px(c), g.height() - 2 * border_px(c));
        c->w->raise();
        if (c->ocx) ocx_resized(c);
    }
    if (st->mdi && st->w->layout()) st->w->layout()->setContentsMargins(l, t, W - r, H - b);
    aligning = false;
}

static void apply_after_widget(Ctl *c)
{
    const char *const *p = c->def->props;
    QString v;
    if (c->kind == K_TEXT) {
        auto *le = qobject_cast<QLineEdit *>(c->w.data());
        if (le) { QSignalBlocker b(le); le->setText(prop(p, "Text", &v) ? v : QString()); le->setCursorPosition(0); }
        else if (prop(p, "Text", &v)) set_text(c, v, false);
    } else if (c->kind == K_COMBO || c->kind == K_LIST) {
        if (prop(p, "List", &v) && !v.isEmpty()) {
            QStringList items = v.split(QChar(0x1F));
            if (auto *lw = LW(c)) lw->addItems(items);
            if (auto *cb = CB(c)) { QSignalBlocker b(cb); QSignalBlocker b2(cb->lineEdit()); cb->addItems(items); }
            c->itemdata.assign(items.size(), 0);
            QString d;
            if (prop(p, "ItemData", &d) && !d.isEmpty()) {
                QStringList nums = d.split(QChar(0x1F));
                for (int i = 0; i < nums.size() && i < (int)c->itemdata.size(); i++) c->itemdata[i] = nums[i].toLong();
            }
        }
        if (auto *cb = CB(c)) { QSignalBlocker b(cb); QSignalBlocker b2(cb->lineEdit()); cb->setCurrentIndex(-1); cb->setEditText(prop(p, "Text", &v) ? v : QString()); }
    } else if (c->kind == K_IMAGE || c->kind == K_PICTURE) {
        QImage img = frx_image(p, "Picture");
        if (!img.isNull()) set_picture(c, new_pic(img, frx_pictype(p, "Picture")));
    } else if (c->kind == K_COMMAND || c->kind == K_CHECK || c->kind == K_OPTION) {
        static const char *const pn[3] = { "Picture", "DownPicture", "DisabledPicture" };
        for (int i = 0; i < 3; i++) {
            QImage img = frx_image(p, pn[i]);
            if (!img.isNull()) { c->btnpic[i] = new_pic(img, frx_pictype(p, pn[i])); vb_oaddref(c->btnpic[i]); }
        }
        button_icon(c);
    } else if (c->kind == K_DIR) {
        dir_fill(c);
    } else if (c->kind == K_FILE) {
        file_fill(c);
    } else if (c->kind == K_DRIVE) {
        drive_fill(c);
    }
    /* (the Value of the .frm: not in the chain above, whose branch of the pictures of the buttons took the CheckBox
       and the OptionButton too - an OptionButton with Value = True was False in Form_Load: the DX8 SDK's AudTut2) */
    if (c->kind == K_CHECK) {
        if (auto *b = qobject_cast<QCheckBox *>(c->w.data())) { QSignalBlocker bl(b); b->setCheckState(c->value == 1 ? Qt::Checked : c->value == 2 ? Qt::PartiallyChecked : Qt::Unchecked); }
    } else if (c->kind == K_OPTION) {
        if (auto *b = qobject_cast<QRadioButton *>(c->w.data())) { QSignalBlocker bl(b); b->setChecked(propn(p, "Value", 0) != 0); }
    }
    if (c->ocx) ocx_load(c, p);                 /* the .ocx control reads its part of the .frm */
    if (c->wl) wl_after(c);
    if (c->kind == K_USER) uctl_after(c);       /* Resize, ReadProperties */
}

static QWidget *container_widget(FormState *st, Ctl *c)
{
    if (c->def->parent >= 0) {
        const vbf_ctldef *pd = &st->def->ctls[c->def->parent];
        auto it = st->byname.find(lower(pd->name));
        if (it != st->byname.end()) {
            vbobj po = it->second;
            if (po->cls == &CLS_ARRAY) { auto *a = (CtlArray *)po->ext; auto e = a->elems.find(pd->index); po = e == a->elems.end() ? nullptr : e->second; }
            if (po) { c->container = po; Ctl *pc = C(po); if (pc->w) return pc->w; }
        }
    }
    return st->canvas;
}

static void set_tab_order(FormState *st)
{
    std::vector<Ctl *> v;
    for (vbobj o : st->ctls) { Ctl *c = C(o); if (c->w) v.push_back(c); }
    std::stable_sort(v.begin(), v.end(), [](Ctl *a, Ctl *b) { return a->tabindex < b->tabindex; });
    for (size_t i = 1; i < v.size(); i++) QWidget::setTabOrder(v[i - 1]->w, v[i]->w);
}


/* ---------------------------------------------------------------- the window frame (Windows 7)
 * Width/Height of a form include the frame that Windows draws; VB6 programs compute with
 * Width - ScaleWidth, so the runtime keeps the sizes of Windows 7 for each BorderStyle,
 * whatever the window manager of Linux draws (f_win). */
struct Frame { int l, t, r, b; };               /* pixels */
/* a form with menus has a frame and a title bar even with BorderStyle 0 - None: Windows gives a menu bar only to a
   window with a caption; VB6 makes it a Fixed Single one and BorderStyle still says 0 (oracle AXIS-TB2/menu: Width -
   ScaleWidth 90, Height - ScaleHeight 420, as BorderStyle 1; axisdj's FixtureList.frm) */
static bool def_menus(const vbf_formdef *d)
{
    for (int i = 0; d && i < d->nctls; i++) {
        const char *c = d->ctls[i].cls ? d->ctls[i].cls : "";
        const char *dot = strrchr(c, '.');
        if (!strcasecmp(dot ? dot + 1 : c, "Menu")) return true;
    }
    return false;
}
static int eff_bstyle(FormState *st)
{
    return st->bstyle == 0 && !st->mdichild && def_menus(st->def) ? 1 : st->bstyle;
}
/* the menu bar takes room only while a menu of its top is visible (oracle AXIS-TB2/menu: all top menus Visible False -
   no menu bar, Height - ScaleHeight 420 of a fixed form; a top menu made visible - Height stays and ScaleHeight is
   300 less) */
static bool menu_shown(FormState *st)
{
    if (!st->menubar) return false;
    for (QAction *a : st->menubar->actions()) if (a->isVisible()) return true;
    return false;
}
static Frame frame_of(FormState *st)
{
    Frame f;
    switch (eff_bstyle(st)) {
    case 0: f = { 0, 0, 0, 0 }; break;
    case 1: case 3: f = { 3, 25, 3, 3 }; break;     /* f_win: 90 / 420 twips, Left = ClientLeft - 45 */
    case 4: f = { 3, 21, 3, 3 }; break;             /* f_win: 90 / 360 */
    case 5: f = { 8, 26, 8, 8 }; break;
    default: f = { 8, 30, 8, 8 }; break;
    }
    /* no caption, no control box, no Min / Max buttons (and no menu): Windows gives it no title bar - its frame all
       round (vbAccelerator's DDFrm: frmPalette, a Sizable ToolWindow, dropped under its button by Move) */
    if (eff_bstyle(st) != 0 && st->notitle && !menu_shown(st)) f.t = f.b;
    if (menu_shown(st) && eff_bstyle(st) != 0 && !st->mdichild) f.t += 20;
    return f;
}
static double frame_w(FormState *st) { Frame f = frame_of(st); return (f.l + f.r) * TPP; }
static double frame_h(FormState *st) { Frame f = frame_of(st); return (f.t + f.b) * TPP; }

/* the client area changes size: the widgets, the scale, and the Resize event (sent at once, like WM_SIZE) */
static void set_client(vbobj o, double cw, double ch, bool event)
{
    FormState *st = fstate(o);
    if (cw < 0) cw = 0;
    if (ch < 0) ch = 0;
    bool changed = cw != st->clientw || ch != st->clienth;
    st->clientw = cw; st->clienth = ch;
    int mbh = menu_shown(st) && !st->mdichild ? MENU_PX : 0;
    if (st->w) {
        QSignalBlocker b(st->w);
        bool was = st->sizing;
        st->sizing = true;                      /* Windows resizes the canvas at once: no Resize of its own */
#ifdef _WIN32
        /* (Windows: the frame stays where it is - Qt would move it by the frame it guesses, 5 px for a fixed one) */
        int fx = 0, fy = 0;
        bool keep = !st->mdichild && st->w->isWindow() && native_frame_pos(st->w, &fx, &fy);
#endif
        st->w->resize((int)(cw / TPP), (int)(ch / TPP) + mbh);
#ifdef _WIN32
        if (keep) native_frame_move(st->w, fx, fy);
#endif
        st->sizing = was;
        if (st->sub) {                          /* the frame of the subwindow around the client area */
            QStyle *sy = st->sub->style();
            int fwid = sy->pixelMetric(QStyle::PM_MdiSubWindowFrameWidth, nullptr, st->sub);
            int th = sy->pixelMetric(QStyle::PM_TitleBarHeight, nullptr, st->sub);
            st->sub->resize((int)(cw / TPP) + 2 * fwid, (int)(ch / TPP) + th + fwid);
        }
    }
    gfx_resize(&st->g, (int)(cw / TPP), (int)(ch / TPP));
    st->winw = cw + frame_w(st); st->winh = ch + frame_h(st);
    if (changed && event && st->loaded && st->shown_once) fire_form(o, "resize");
}
/* the window gets its real size in whole pixels when it is shown: ClientHeight 2000 -> 1995 (f_win). VB6 rounds the
   corners of the client area of the .frm (ClientLeft / ClientTop and those plus ClientWidth / ClientHeight) to pixels,
   not the size: 2316 at ClientTop 456 -> 155 px, at ClientTop 345 -> 154 (Phase 58, VB6 oracle f_geo58 - a form made
   at 120 DPI, wqweto's VBD3D11 tutorials). A size in whole pixels stays as it is wherever the corner is */
static double snap_px(double at, double size)
{
    return (double)(std::lround((at + size) / TPP) - std::lround(at / TPP)) * TPP;
}
static void snap_client(vbobj o)
{
    FormState *st = fstate(o);
    set_client(o, snap_px(st->left, st->clientw), snap_px(st->top, st->clienth), false);
    st->norm_cw = st->clientw; st->norm_ch = st->clienth;
}
/* Width/Height/Move: the window is that size in pixels; the client area is what the frame leaves */
static void set_window(vbobj o, double w, double h, bool event)
{
    FormState *st = fstate(o);
    Frame f = frame_of(st);
    double cw = (std::floor(w / TPP) - f.l - f.r) * TPP, ch = (std::floor(h / TPP) - f.t - f.b) * TPP;
    set_client(o, cw, ch, event);
    st->winw = w; st->winh = h;
    st->norm_cw = st->clientw; st->norm_ch = st->clienth;
}

/* the window where Left / Top say. Windows: Left / Top are the place of the window's frame, as VB6's, and the frame is
   Windows' own: the window itself is put there (SetWindowPos). Qt's move() places the frame by the frame it knows,
   which is a sizable one's before the window is shown and for the fixed BorderStyles: Me.Move 0, 0 in Form_Load put
   the window 8 px right and 30 px lower than VB6's, a fixed one 5 px. Linux: the client area at Left / Top plus the
   frame of Windows 7 the runtime keeps (frame_of), whatever the window manager draws (f_win) */
static void move_window(FormState *st)
{
    if (!st->w || st->mdichild) return;
#ifdef _WIN32
    native_frame_move(st->w, (int)(st->left / TPP), (int)(st->top / TPP));
#else
    Frame f = frame_of(st);
    st->w->setGeometry(QRect(QPoint((int)(st->left / TPP) + f.l, (int)(st->top / TPP) + f.t), st->w->size()));
#endif
}

/* Left / Top of a form that is shown are where its window is (moved by the user or by MoveWindow, as VB6). Linux: its
   client area less the frame of Windows 7 (move_window) */
static void read_place(FormState *st)
{
#ifdef _WIN32
    int x, y;
    if (st->w && !st->mdichild && st->visible && st->wstate == 0 && native_frame_pos(st->w, &x, &y)) {
        st->left = x * TPP;
        st->top = y * TPP;
    }
#else
    if (st->w && !st->mdichild && st->visible && st->wstate == 0 && st->w->isWindow() && !st->w->isMinimized()
        && !st->w->isMaximized()) {
        Frame f = frame_of(st);
        QRect g = st->w->geometry();
        st->left = (g.x() - f.l) * TPP;
        st->top = (g.y() - f.t) * TPP;
    }
#endif
}

static void place_window(FormState *st)
{
    if (!st->w || st->mdichild) return;
    Frame f = frame_of(st);
    QRect scr = QGuiApplication::primaryScreen() ? QGuiApplication::primaryScreen()->availableGeometry() : QRect(0, 0, 1024, 768);
    double w = st->clientw + frame_w(st), h = st->clienth + frame_h(st);
    switch (st->startpos) {
    case 0:                                     /* manual: ClientLeft/ClientTop of the .frm */
        st->left = propn(st->def->props, "ClientLeft", 60) - f.l * TPP;
        st->top = propn(st->def->props, "ClientTop", 345) - f.t * TPP;
        break;
    case 1: case 2:                             /* center owner / screen */
        st->left = std::floor((scr.width() * TPP - w) / 2 / TPP) * TPP;
        st->top = std::floor((scr.height() * TPP - h) / 2 / TPP) * TPP;
        break;
    default: {                                  /* Windows default: a cascade */
        static int n;
        st->left = (26 * (n % 8) + 26) * TPP; st->top = (26 * (n % 8) + 26) * TPP;
        n++;
        break;
    }
    }
    move_window(st);
}

/* ---------------------------------------------------------------- MDI */
static vbobj *mdi_slot;
static const vb_class *mdi_cls;
extern "C" void vbf_mdi_register(vbobj *slot, const vb_class *cls) { mdi_slot = slot; mdi_cls = cls; }
/* the MDIForm of the project: the instance that is loaded (Set fMainForm = New frmMain, as the Application Wizard
 * writes it, aw25: not a second MDIForm for the children), else the predeclared one */
static vbobj mdi_live;                          /* weak: loaded_forms holds it while it is loaded */
static vbobj mdi_form()
{
    if (mdi_live) return mdi_live;
    return mdi_slot ? vbf_default(mdi_slot, mdi_cls) : nullptr;
}
static vbobj mdi_current() { return mdi_live ? mdi_live : mdi_slot ? *mdi_slot : nullptr; }
static void set_window(vbobj o, double w, double h, bool event);
static QSize mdi_client_size(FormState *ps)
{
    if (ps->area && ps->area->isVisible()) return ps->area->viewport()->size();
    int h = (int)(ps->clienth / TPP), w = (int)(ps->clientw / TPP);
    for (vbobj co : ps->ctls) {                 /* the aligned controls take their part */
        Ctl *c = C(co);
        if (c->align == 1 || c->align == 2) h -= (int)std::lround(c->height / TPP);
        else if (c->align == 3 || c->align == 4) w -= (int)std::lround(c->width / TPP);
    }
    return QSize(std::max(w, 50), std::max(h, 50));
}
/* Windows places a new child on a cascade and makes a sizable one as big as the cascade leaves
 * (the user32 rule: spacing = caption + frame, a third of the height in steps) */
static void mdi_child_default(vbobj o)
{
    FormState *st = fstate(o);
    vbobj p = mdi_current();
    if (!p) return;
    QSize a = mdi_client_size(fstate(p));
    const int sp = 25;
    int nst = std::max(1, a.height() / (3 * sp));
    static int n;
    int k = n++ % (nst + 1);
    st->left = sp * k * TPP; st->top = sp * k * TPP;
    if (st->bstyle == 2) set_window(o, (a.width() - sp * nst) * TPP, (a.height() - sp * nst) * TPP, false);
    if (st->sub) st->sub->move(sp * k, sp * k);
}
static void load_form(vbobj o);
static void cbt_form_created(FormState *st);

/* the active MDI child changes: ActiveForm at once; Deactivate of the old one and Activate of
 * the new one come from the message queue, after the MDIForm's own Activate (f_win) */
/* the menus of the active child replace those of the MDIForm (when it has a visible one) */
static void mdi_menus(vbobj parent)
{
    FormState *ps = fstate(parent);
    if (!ps->w || !ps->w->layout()) return;
    QMenuBar *want = ps->menubar;
    if (vbobj ch = ps->active_child) {
        FormState *cs = fstate(ch);
        if (cs->loaded && cs->visible && cs->menubar)
            for (QAction *a : cs->menubar->actions()) if (a->isVisible()) { want = cs->menubar; break; }
    }
    for (vbobj f : loaded_forms) {
        FormState *fs = fstate(f);
        if (fs->menubar && fs->mdichild && fs->menubar != want) fs->menubar->hide();
    }
    if (ps->menubar && ps->menubar != want) ps->menubar->hide();
    QLayout *lay = ps->w->layout();
    if (lay->menuBar() != want) lay->setMenuBar(want);
    if (want) want->show();
    align_layout(ps);
}
static void child_activate(vbobj parent, vbobj child)
{
    FormState *ps = fstate(parent);
    if (ps->active_child == child) return;
    vbobj old = ps->active_child;
    ps->active_child = child;
    mdi_menus(parent);
    FormState *cs = child ? fstate(child) : nullptr;
    if (cs && cs->sub && ps->area) { QSignalBlocker b(ps->area); ps->area->setActiveSubWindow(cs->sub); }
    if (old) vb_oaddref(old);
    if (child) vb_oaddref(child);
    post([old, child]() {
        if (old) { if (fstate(old)->loaded) fire_form(old, "deactivate"); vb_orelease(old); }
        if (child) {
            FormState *c = fstate(child);
            if (c->loaded && c->visible) {
                Ctl *first = c->focus ? nullptr : first_focusable(c);
                if (first) focus_to(c, first, false);
                fire_form(child, "activate");
                first_gotfocus(c, first);
            }
            vb_orelease(child);
        }
    });
}
static void child_gone(vbobj child)             /* hidden or unloaded: another child becomes active */
{
    vbobj p = mdi_current();
    if (!p) return;
    FormState *ps = fstate(p);
    if (ps->active_child != child) return;
    ps->active_child = nullptr;
    mdi_menus(p);
    vbobj next = nullptr;
    if (ps->area)
        for (QMdiSubWindow *sw : ps->area->subWindowList(QMdiArea::ActivationHistoryOrder))
            if (auto *fw = dynamic_cast<FormWidget *>(sw->widget()))
                if (fw->form != child && std::find(loaded_forms.begin(), loaded_forms.end(), fw->form) != loaded_forms.end() &&
                    fstate(fw->form)->loaded && fstate(fw->form)->visible) next = fw->form;
    if (next) child_activate(p, next);
}

/* the controls of a form or a user control (containers come before what they contain in the .frm) */
static void build_ctls(FormState *st)
{
    const vbf_formdef *d = st->def;
    for (int i = 0; i < d->nctls; i++) {
        const vbf_ctldef *cd = &d->ctls[i];
        std::string type; Kind k = kind_of(cd->cls, &type);
        if (k != K_OTHER && k != K_USER && prop(cd->props, "_LbClsid", nullptr)) k = K_OTHER;   /* not ours: the control of COM */
#ifndef _WIN32
        if (k == K_OTHER && !strcasecmp(cd->cls, "SHDocVwCtl.WebBrowser")) k = K_OCX;   /* (Linux: ours; Windows: IE's, Phase 34) */
#endif
        vbobj co = new_ctl_object(st, cd, k, type);
        Ctl *c = C(co);
        c->iefresh = k == K_OTHER && !strcasecmp(cd->cls, "SHDocVwCtl.WebBrowser");
        std::string key = lower(cd->name);
        if (cd->index >= 0) {
            auto it = st->byname.find(key);
            vbobj ao;
            if (it == st->byname.end()) {
                ao = vb_onew(&CLS_ARRAY); vb_oaddref(ao);
                CtlArray *a = new CtlArray; a->name = c->name; a->form = st; ao->ext = a;
                st->byname[key] = ao;
            } else ao = it->second;
            ((CtlArray *)ao->ext)->elems[cd->index] = co;
        } else st->byname[key] = co;
        make_widget(c, container_widget(st, c));
        apply_after_widget(c);
    }
    /* the .frm lists the controls from the top of the z-order down; the graphical ones (Label,
     * Shape, Line, Image) are under the others, as Windows draws them on their container */
    auto light = [](Ctl *c) { return c->kind == K_LABEL || c->kind == K_SHAPE || c->kind == K_LINE || c->kind == K_IMAGE; };
    for (int pass = 0; pass < 2; pass++)
        for (auto it = st->ctls.rbegin(); it != st->ctls.rend(); ++it) {
            Ctl *c = C(*it);
            if (c->w && light(c) == (pass == 0) && c->kind != K_MENU) c->w->raise();
        }
}

static void load_form(vbobj o)
{
    o = vb_oid(o);
    FormState *st = fstate(o);
    if (st->loaded) return;
    if (st->def && st->def->mdi >= 2) { uctl_load(o); return; }   /* a user control: inside its form (a page too) */
    ensure_app();
    const vbf_formdef *d = st->def;
    st->mdi = d->mdi != 0;
    if (d->mdi == 1 && !mdi_live) mdi_live = o;            /* this instance is the MDIForm of the children */
    st->mdichild = !st->mdi && propn(d->props, "MDIChild", 0) != 0;
    /* a form with an MDIActiveX control (ocx.inc): an MDI child of the MDIForm that is loaded - the forms of an ActiveX
       DLL in the program's MDIForm, as the control of Michael Wallner makes them with the MDI of Windows */
    if (!st->mdi && !st->mdichild && mdi_live && fstate(mdi_live)->loaded)
        for (int i = 0; i < d->nctls; i++) {
            const char *c = d->ctls[i].cls ? d->ctls[i].cls : "";
            const char *dot = strrchr(c, '.');
            if (!strcasecmp(dot ? dot + 1 : c, "MDIActiveX")) { st->mdichild = true; break; }
        }
    if (st->mdichild) {                         /* an MDI child loads its MDIForm first */
        vbobj p = mdi_form();
        if (!p) { vb_raise(366); return; }      /* No MDI form available to load */
        load_form(p);
        if (vb_errpend || !fstate(p)->loaded) return;
    }
    st->loaded = true; st->visible = false; st->shown_once = false; st->focus = nullptr;
    st->ctls.clear(); st->byname.clear();
    vb_oaddref(o);
    loaded_forms.push_back(o);
    FormWidget *fw = new FormWidget(o);
    st->w = fw;
    st->bstyle = st->mdi ? 2 : (int)propn(d->props, "BorderStyle", 2);
    st->controlbox = propn(d->props, "ControlBox", -1) != 0;
    st->minbtn = propn(d->props, "MinButton", st->bstyle == 2 ? -1 : 0) != 0;
    st->maxbtn = propn(d->props, "MaxButton", st->bstyle == 2 ? -1 : 0) != 0;
    st->taskbar = propn(d->props, "ShowInTaskbar", st->bstyle == 0 || st->bstyle >= 3 ? 0 : -1) != 0;
    st->moveable = propn(d->props, "Moveable", -1) != 0;
    st->startpos = st->mdichild ? 3 : (int)propn(d->props, "StartUpPosition", 3);
    st->wstate = (int)propn(d->props, "WindowState", 0);
    st->autoshow = propn(d->props, "AutoShowChildren", -1) != 0;
    st->whatsthis = propn(d->props, "WhatsThisHelp", 0) != 0;
    st->whatsthisbtn = propn(d->props, "WhatsThisButton", 0) != 0;
    st->active_child = nullptr;
    if (!st->mdichild) {
        Qt::WindowFlags fl = Qt::Window;
        switch (eff_bstyle(st)) {
        case 0: fl |= Qt::FramelessWindowHint; break;
        case 3: fl = Qt::Dialog | Qt::WindowTitleHint | Qt::WindowCloseButtonHint; break;
        case 4: case 5: fl = Qt::Tool | Qt::WindowTitleHint | Qt::WindowCloseButtonHint; break;
        default:
            fl |= Qt::WindowTitleHint | Qt::WindowSystemMenuHint;
            if (st->controlbox) fl |= Qt::WindowCloseButtonHint;
            if (st->minbtn) fl |= Qt::WindowMinimizeButtonHint;
            if (st->maxbtn) fl |= Qt::WindowMaximizeButtonHint;
            break;
        }
        /* the ? of the title bar: WhatsThisHelp and WhatsThisButton, a fixed dialog or a window without
         * Minimize and Maximize (VB6); where the window manager draws it */
        if (st->whatsthis && st->whatsthisbtn && st->controlbox &&
            (eff_bstyle(st) == 3 || ((eff_bstyle(st) == 1 || eff_bstyle(st) == 2) && !st->minbtn && !st->maxbtn)))
            fl |= Qt::WindowContextHelpButtonHint;
#ifdef _WIN32
        /* Fixed Single, Fixed Dialog, Fixed ToolWindow: the thin frame of Windows without WS_THICKFRAME, as VB6's (3 px
           on Windows 7; with the sizable frame of 8 px the client area was 5 px off Left / Top, and the user could
           resize it) */
        int eb = eff_bstyle(st);
        if (eb == 1 || eb == 3 || eb == 4) fl |= Qt::MSWindowsFixedSizeDialogHint;
#endif
        fw->setWindowFlags(fl);
    }
    /* (no Caption in the .frm: VB6 wrote none for an empty one - Caption "", oracle VB-TESTS/DEV-NOCAP) */
    if (!prop(d->props, "Caption", &st->caption)) st->caption = QString();
    st->notitle = !st->mdichild && !st->mdi && st->caption.isEmpty() && !st->controlbox && !st->minbtn && !st->maxbtn;
    fw->setWindowTitle(st->caption);
    /* the Tag of the .frm (MR's TagTest: Me.Tag was empty); a form loaded again starts from it, as in VB6 */
    if (!prop(d->props, "Tag", &st->tag)) st->tag.clear();
    {                                           /* Icon of the .frm */
        QImage ic = frx_image(d->props, "Icon");
        if (!ic.isNull()) {
            if (st->icon) vb_orelease(st->icon);
            st->icon = new_pic(ic, 3); vb_oaddref(st->icon);
            fw->setWindowIcon(QIcon(QPixmap::fromImage(ic)));
        }
    }
    st->clientw = propn(d->props, "ClientWidth", 4800); st->clienth = propn(d->props, "ClientHeight", 3600);
    st->left = propn(d->props, "ClientLeft", 60); st->top = propn(d->props, "ClientTop", 345);
    st->keypreview = propn(d->props, "KeyPreview", 0) != 0;
    st->helpctx = (vb_i32)propn(d->props, "HelpContextID", 0);
    st->font = VFont();
    font_from_props(&st->font, d->props);
    st->g = Gfx();
    st->g.back = propc(d->props, "BackColor", 0x8000000F);
    st->g.fore = propc(d->props, "ForeColor", 0x80000012);
    st->g.font = &st->font;
    gfx_from_props(&st->g, d->props, st->clientw, st->clienth);
    st->g.pic = frx_image(d->props, "Picture");
    if (st->picture) { vb_orelease(st->picture); st->picture = nullptr; }
    if (!st->g.pic.isNull()) { st->picture = new_pic(st->g.pic, 1); vb_oaddref(st->picture); gfx_clear(&st->g); }
    st->mousepointer = (int)propn(d->props, "MousePointer", 0);
    {
        QImage mi = frx_image(d->props, "MouseIcon");
        if (!mi.isNull() && !st->mouseicon) { st->mouseicon = new_pic(mi, 3); vb_oaddref(st->mouseicon); }
    }
    if (st->mousepointer) apply_pointer(fw, st->mousepointer, st->mouseicon);
    auto *lay = new QVBoxLayout(fw);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    Canvas *cv = new Canvas(&st->g, fw);
    cv->setAttribute(Qt::WA_StaticContents);    /* a smaller window has nothing new to paint: no Paint (VB6, t21 geo) */
    cv->setFont(qfont(st->font));
    cv->setFocusPolicy(Qt::StrongFocus);
    lay->addWidget(cv);
    st->canvas = cv;
    if (st->mdi) {                              /* the client area of an MDIForm holds the children */
        cv->hide();
        auto *area = new QMdiArea(fw);
        area->setBackground(qcolor(propc(d->props, "BackColor", 0x8000000C)));
        lay->addWidget(area);
        st->area = area;
        QObject::connect(area, &QMdiArea::subWindowActivated, [o](QMdiSubWindow *sw) {
            if (!sw) return;
            if (auto *cfw = dynamic_cast<FormWidget *>(sw->widget())) child_activate(o, cfw->form);
        });
    }
    cv->on_paint = [o]() { if (fstate(o)->activate_pending) activate_now(o); fire_form(o, "paint"); };
    cv->on_resize = [o](int w, int h) {
        FormState *s = fstate(o);
        if (s->sizing) { align_layout(s); return; }   /* set_client / WindowState give the size and the Resize */
        double cw = w * TPP, ch = h * TPP;
        bool changed = cw != s->clientw || ch != s->clienth;
        s->clientw = cw; s->clienth = ch;
        align_layout(s);
        if (changed && s->loaded && s->visible && s->shown_once) fire_form(o, "resize");
    };
    st->ctls_loading = true;
    build_ctls(st);
    cbt_form_created(st);                       /* WH_CBT's HCBT_CREATEWND of its windows (winapi_ext.inc) */
    build_menus(st);
    if (st->menubar && !st->mdi && !st->mdichild) st->menubar->setVisible(menu_shown(st));   /* no visible top menu: no bar */
    if (st->mdichild && st->menubar) {          /* shown in the MDIForm while the child is active */
        st->w->layout()->setMenuBar(nullptr);
        st->menubar->hide();
        st->menubar->setParent(fstate(mdi_form())->w);
    }
    if (st->mdichild) {
        FormState *ps = fstate(mdi_form());
        QSignalBlocker blk(ps->area);
        st->sub = ps->area->addSubWindow(fw);
        st->sub->setWindowTitle(st->caption);
        st->sub->hide();
    }
    set_client(o, st->clientw, st->clienth, false);
    snap_client(o);                             /* the window has its size in pixels at Load already, and the scale
                                                 * too (VB6: ScaleHeight 1995 of ClientHeight 2000 in Form_Load, t21 geo;
                                                 * Height - ScaleHeight 420 of a fixed form, f_win) */
    st->norm_cw = st->clientw; st->norm_ch = st->clienth;
    if (st->mdichild) mdi_child_default(o);
    place_window(st);
    align_layout(st);
    set_tab_order(st);
    for (vbobj co : st->ctls) timer_update(C(co));
    ocx_loaded(st);                             /* a Toolbar finds the ImageList written after it (aw24) */
    if (!vb_errpend) adodc_after_load(st);      /* an ADO Data control opens before Load (VB6 oracle f_dfmt3) */
    dde_form_loaded(st);                        /* a DDE source; the links of the .frm open before Load (DEV-16 dde2) */
    st->ctls_loading = false;
    fire_form(o, "load");
    if (st->loaded && !vb_errpend) data_after_load(st);    /* the Data controls open their recordsets */
    if (st->mdichild && st->loaded && !vb_errpend && fstate(mdi_form())->autoshow) form_show(o, 0);
}

/* Windows activates another window of the program when the active one is hidden or
 * unloaded: the form that was active before it (f_basic: Form1 Activate after Form2.Hide) */
static std::vector<vbobj> activation_order;     /* most recent last (weak) */
/* the Activate of a form that is shown: after the code that showed it (posted); a paint that comes
 * first (Windows sends WM_PAINT of a new window before the posted message: f_win in Windows 7) has it
 * done first, as Windows activates a window before it paints it */
static void activate_now(vbobj o)
{
    FormState *s = fstate(o);
    s->activate_pending = false;
    if (s->loaded && s->visible && active_form != o) {
        vbobj prev = active_form;
        active_form = o;
        activation_order.erase(std::remove(activation_order.begin(), activation_order.end(), o), activation_order.end());
        activation_order.push_back(o);
        if (s->w) s->w->activateWindow();
        /* an ActiveX control that got the focus before the form was shown (SetFocus in Form_Load): the focus of
           Windows into its window now, and once more after Qt's own activation (Phase 62: the keys of SendKeys / the
           keyboard reach the MSForms TextBox, VB6 oracle VB-TESTS/DEV-62/x_fm20) */
        if (getenv("VBRT_TRACE")) for (vbobj co : s->ctls) if (C(co) && C(co)->ax) { vb_ax_trace_windows(C(co)->ax); break; }
        if (s->focus && C(s->focus) && C(s->focus)->ax) {
            vbobj fo = s->focus;
            ax_focus_qt(C(fo));
            vb_oaddref(fo);
            post([fo]() { Ctl *fc = C(fo); if (fc && fc->ax && fc->form && fc->form->focus == fo) ax_focus_qt(fc); vb_orelease(fo); });
        }
        /* the first control in the tab order has the focus already in Form_Activate,
         * its GotFocus comes after it (f_ui) */
        Ctl *first = s->focus ? nullptr : first_focusable(s);
        if (first) focus_to(s, first, false);
        if (prev && fstate(prev)->loaded) fire_form(prev, "deactivate");
        fire_form(o, "activate");
        first_gotfocus(s, first);
    }
}
static void schedule_activate(vbobj o)
{
    fstate(o)->activate_pending = true;
    vb_oaddref(o);
    post([o]() {
        if (fstate(o)->activate_pending) activate_now(o);
        vb_orelease(o);
    });
}
static void lost_active(vbobj o, bool owned_unload = false)
{
    activation_order.erase(std::remove(activation_order.begin(), activation_order.end(), o), activation_order.end());
    if (active_form != o) return;
    active_form = nullptr;
    for (auto it = activation_order.rbegin(); it != activation_order.rend(); ++it) {
        FormState *s = fstate(*it);
        if (s->loaded && s->visible) {
            schedule_activate(*it);
            /* Windows: when a window without a taskbar button (ShowInTaskbar = False) is
             * destroyed, the next one is activated, deactivated and activated again (f_win) */
            if (owned_unload) {
                vbobj n = *it;
                vb_oaddref(n);
                post([n]() {
                    if (active_form == n && fstate(n)->loaded) { fire_form(n, "deactivate"); fire_form(n, "activate"); }
                    vb_orelease(n);
                });
            }
            return;
        }
    }
}

/* Load, Show or a member of a form that is not loaded: a form unloaded by its own Form_Load is
 * "Object was unloaded" to the code that loaded it (VB6 oracle do2: Load Form1 whose Load ends with
 * Unload Me); the startup form is shown by vbf_start, without it */
static bool load_checked(vbobj o)
{
    o = vb_oid(o);
    FormState *st = fstate(o);
    if (st->loaded) return true;
    if (st->def && st->def->mdi >= 2) { load_form(o); return !vb_errpend; }
    load_form(o);
    if (vb_errpend) return false;
    if (!st->loaded) { vb_raise(364); return false; }
    return true;
}

/* the owner of a form that is shown (VB6: Show vbModal, owner / Show 0, owner; a modal form without one is owned by
   the active form): its window, or null */
static QWidget *form_owner_widget(vbobj o, int modal, vbobj owner)
{
    vbobj f = owner ? vb_oid(owner) : (modal ? active_form : nullptr);
    if (modal && !owner && (!f || f == o)) {   /* no active form yet (Wine without a window manager): the last one shown */
        for (auto it = loaded_forms.rbegin(); it != loaded_forms.rend(); ++it) {
            FormState *gs = fstate(*it);
            if (*it != o && gs->visible && !gs->mdichild && gs->w && !(gs->def && gs->def->mdi >= 2)) { f = *it; break; }
        }
    }
    if (!f || f == o || std::find(loaded_forms.begin(), loaded_forms.end(), f) == loaded_forms.end()) return nullptr;
    FormState *fs = fstate(f);
    if (fs->sub) return fs->sub->window();      /* an MDI child: the MDI form's window */
    return fs->w ? fs->w->window() : nullptr;
}

static void form_show(vbobj o, int modal, vbobj owner)
{
    o = vb_oid(o);
    FormState *st = fstate(o);
    load_form(o);
    if (vb_errpend || !st->loaded) return;
    if (modal) spy_start();                     /* (Sub Main: frmX.Show vbModal never reaches vbf_run) */
    if (!st->visible && !st->mdichild && st->w) {
        /* the owner: the window stays over it (Qt: its transient parent; Windows: the owner window, GW_OWNER); a modal
           form blocks the input of the other windows of the program (Qt::ApplicationModal), as VB6 */
        QWidget *ow = form_owner_widget(o, modal, owner);
        st->ownerw = ow;
        if (ow) {
            st->w->winId();
            ow->winId();
        }
        if (QWindow *wh = st->w->windowHandle()) wh->setTransientParent(ow ? ow->windowHandle() : nullptr);
        st->w->setWindowModality(modal ? Qt::ApplicationModal : Qt::NonModal);
    }
    std::vector<vbobj> blocked;                 /* the forms this modal form disables (VB6: EnableWindow FALSE) */
    if (modal) {
        for (vbobj f : loaded_forms) {
            if (f == o) continue;
            FormState *fs = fstate(f);
            if (fs->mdichild || (fs->def && fs->def->mdi >= 2)) continue;
            vb_oaddref(f);
            blocked.push_back(f);
            if (++fs->blocked == 1 && fs->w) modal_native_enable(fs->w, false);
        }
    }
    if (!st->visible) {
        st->visible = true;
        if (st->mdichild) {
            vbobj p = mdi_form();
            if (p && !fstate(p)->visible) form_show(p, 0);
            {
                vbobj pf = mdi_form();
                QSignalBlocker b(fstate(pf)->area);
                if (st->w) st->w->show();
                if (st->sub) st->sub->show();
            }
            if (!st->shown_once) { st->shown_once = true; snap_client(o); fire_form(o, "resize"); }
            ocx_shown(st);
            child_activate(mdi_form(), o);
        } else {
            if (st->w) {
                QSignalBlocker blk(st->area.data());   /* an MDIForm: its children activate the VB6 way */
                if (st->wstate == 2) st->w->showMaximized();
                else if (st->wstate == 1) st->w->showMinimized();
                else {
                    st->w->show();
#ifdef _WIN32
                    /* once shown, the frame is the one of its BorderStyle (a fixed one is thinner than the frame Qt
                       guessed before): the window again where Left / Top say, as VB6 */
                    move_window(st);
#endif
                }
            }
            if (!st->shown_once) { st->shown_once = true; snap_client(o); fire_form(o, "resize"); }
            uctl_shown(st);                     /* the Show of its user controls: before Activate */
            ocx_shown(st);                      /* a CoolBar: its bands take their children */
            /* Activate comes from the message loop, after the code that showed the form */
            schedule_activate(o);
        }
    }
    if (modal) {
        extern std::vector<vbobj> modal_stack;
        modal_stack.push_back(o);
        vb_oaddref(o);
        /* the end of the modal form (unloaded, hidden, or an error): the forms it disabled are enabled again */
        struct Pop {
            vbobj o; std::vector<vbobj> &blocked;
            ~Pop() {
                if (!modal_stack.empty()) modal_stack.pop_back();
                for (vbobj f : blocked) {
                    FormState *fs = fstate(f);
                    if (fs->blocked > 0 && --fs->blocked == 0 && fs->w && fs->loaded) modal_native_enable(fs->w, true);
                    vb_orelease(f);
                }
                FormState *s = fstate(o);
                if (s->w && !s->visible) s->w->setWindowModality(Qt::NonModal);
                vb_orelease(o);
            }
        } pop{o, blocked};
        QEventLoop loop;
        QTimer poll;
        QObject::connect(&poll, &QTimer::timeout, [&]() { FormState *s = fstate(o); if (!s->loaded || !s->visible) loop.quit(); });
        poll.start(20);
        if (monkey_on) monkey_start();          /* the robot: frmX.Show vbModal in Sub Main never reaches vbf_run */
        if (st->loaded && st->visible) loop.exec();
    }
}

/* a window of a form that a modal form disables (IsWindowEnabled of the API on Linux) */
static bool form_widget_blocked(QWidget *w)
{
    if (!w) return false;
    QWidget *top = w->window();
    for (vbobj f : loaded_forms) {
        FormState *fs = fstate(f);
        if (fs->blocked && fs->w && (fs->w == top || fs->w == w)) return true;
    }
    return false;
}

/* the owner of a form's window (GetWindow GW_OWNER of the API on Linux), or null */
static QWidget *form_widget_owner(QWidget *w)
{
    for (vbobj f : loaded_forms) {
        FormState *fs = fstate(f);
        if (fs->w && fs->w == w) return fs->ownerw.data();
    }
    return nullptr;
}

static void form_hide(vbobj o)
{
    o = vb_oid(o);
    FormState *st = fstate(o);
    load_form(o);
    if (!st->loaded) return;
    read_place(st);                             /* (Windows: where the user left it, for the next Show) */
    st->visible = false;
    if (st->sub) { st->sub->hide(); child_gone(o); return; }
    if (st->w) st->w->hide();
    lost_active(o);
}

static bool unload_query(vbobj o, int mode)
{
    vbvar a[2] = { vb_v_i(0), vb_v_i((vb_i16)mode) };
    vb_i32 m = vb_mark();
    fire(o, ev_prefix(o) + "queryunload", 2, a);
    int cancel = vb_v2i(a[0]);
    vb_release(m);
    return !cancel && !vb_errpend;
}

static void unload_destroy(vbobj o)            /* the Unload event; then the form goes */
{
    FormState *st = fstate(o);
    vbvar b[1] = { vb_v_i(0) };
    vb_i32 m = vb_mark();
    fire(o, ev_prefix(o) + "unload", 1, b);
    int cancel = vb_v2i(b[0]);
    vb_release(m);
    if (cancel || vb_errpend) return;
    st->unloading = true;
    if (st->mdichild) child_gone(o); else lost_active(o, !st->taskbar && active_form == o);
    /* a user control has the focus with one of its controls: its ExitFocus (VB6 oracle tests/forms/f_ucevents) */
    if (Ctl *fc = st->focus ? C(st->focus) : nullptr)
        if (fc->kind == K_USER && fc->uc && fstate(fc->uc)->focus) { vb_i32 m2 = vb_mark(); fire_form(fc->uc, "exitfocus"); vb_release(m2); }
    st->focus = nullptr;
    for (vbobj co : st->ctls) { Ctl *c = C(co); if (c && c->kind == K_DATA) data_unload(c); }
    dde_form_unloading(st);                     /* its DDE conversations end (no LinkClose of its own) */
    for (vbobj co : st->ctls) { Ctl *c = C(co); if (c) { if (c->timer) c->timer->stop(); c->form = nullptr; } }
    if (st->sub) {
        QMdiSubWindow *sw = st->sub;
        st->sub = nullptr;
        if (st->w) { st->w->hide(); st->w->setParent(nullptr); st->w->deleteLater(); st->w = nullptr; }
        sw->hide(); sw->deleteLater();
    }
    if (st->canvas) { st->canvas->on_paint = nullptr; st->canvas->on_resize = nullptr; }   /* no events for a form that went */
    if (st->w) { st->w->hide(); st->w->deleteLater(); st->w = nullptr; }
    st->menubar = nullptr;
    std::vector<vbobj> ctls; ctls.swap(st->ctls);
    std::map<std::string, vbobj> names; names.swap(st->byname);
    /* (Phase 62c) the controls go while the form is still being unloaded: a user control's Hide / Terminate that reads
       its Parent (SimplyVBUnit's UIRunner: SaveFormConfiguration reads mContainer.WindowState, Left, Width ...) does
       not load the form again - VB6 does not (the program went on with a new instance of the form, never ending) */
    st->visible = false; st->active_child = nullptr;
    if (mdi_live == o) mdi_live = nullptr;
    for (auto &kv : names) if (kv.second->cls == &CLS_ARRAY) vb_orelease(kv.second);
    for (vbobj co : ctls) vb_orelease(co);
    st->loaded = false; st->visible = false; st->unloading = false; st->active_child = nullptr;
    auto it = std::find(loaded_forms.begin(), loaded_forms.end(), o);
    if (it != loaded_forms.end()) { loaded_forms.erase(it); vb_orelease(o); }   /* may run Form_Terminate */
    if (loaded_forms.empty() && running && app) QTimer::singleShot(0, []() { if (loaded_forms.empty()) app->quit(); });
}

static void unload_form(vbobj o, int mode)
{
    o = vb_oid(o);
    FormState *st = fstate(o);
    if (!st->loaded || st->unloading || st->in_unload) return;
    if (!st->mdi) {
        vb_oaddref(o);                          /* the form lives on until its own Unload code is done */
        st->in_unload = true;
        bool ok = unload_query(o, mode);
        if (ok && st->w) {                      /* the forms it owns go first: QueryUnload vbFormOwner, Unload (DEV-48/modal2) */
            std::vector<vbobj> owned;
            for (vbobj f : loaded_forms) {
                FormState *fs = fstate(f);
                if (f != o && fs->ownerw && fs->ownerw.data() == st->w.data()) { owned.push_back(f); vb_oaddref(f); }
            }
            for (vbobj k : owned) if (ok && fstate(k)->loaded) { unload_form(k, 5); if (fstate(k)->loaded) ok = false; }
            for (vbobj k : owned) vb_orelease(k);
        }
        if (ok && fstate(o)->loaded) unload_destroy(o);
        fstate(o)->in_unload = false;
        vb_orelease(o);
        return;
    }
    st->in_unload = true;
    /* an MDIForm: its QueryUnload, the children's QueryUnload (vbFormMDIForm), their Unload, its Unload */
    vb_oaddref(o);
    std::vector<vbobj> kids;
    for (vbobj f : loaded_forms) if (fstate(f)->mdichild) { kids.push_back(f); vb_oaddref(f); }
    bool ok = unload_query(o, mode);
    for (vbobj k : kids) if (ok && fstate(k)->loaded) ok = unload_query(k, 4);
    for (vbobj k : kids) if (ok && fstate(k)->loaded) { unload_destroy(k); if (fstate(k)->loaded) ok = false; }
    for (vbobj &k : kids) { vb_orelease(k); k = nullptr; }
    if (ok) unload_destroy(o);
    fstate(o)->in_unload = false;
    vb_orelease(o);
}



/* ---------------------------------------------------------------- the Controls collection of a form (Add, Remove) */
static vbvar ctls_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vbobj ctls_form(vbobj o) { return (vbobj)vb_oid(o)->ext; }
static vb_i32 ctls_count(vbobj o) { FormState *st = fstate(ctls_form(o)); return (vb_i32)st->ctls.size(); }
static vbvar ctls_item(vbobj o, vb_i32 i) { FormState *st = fstate(ctls_form(o)); return vb_vtmp(vb_v_obj(st->ctls[(size_t)i])); }
static void ctls_clear(vbobj o) { if (o->ext) vb_orelease((vbobj)o->ext); o->ext = nullptr; }
static const vb_class CLS_CTLS = { "Object", (vb_i32)sizeof(vbobjh), nullptr, nullptr, ctls_clear, nullptr, 0, "item",
                                   ctls_count, ctls_item, nullptr, ctls_member, nullptr, "_newenum" };
/* For Each c In Form.Controls goes over the controls the form has when the loop starts: a loop that adds controls
 * (a shadow Shape for each control) does not go over the new ones (robot 6.8: GiveShadow looped for ever) */
struct CtlSnap { std::vector<vbobj> v; };
static vb_i32 snap_count(vbobj o) { auto *s = (CtlSnap *)vb_oid(o)->ext; return s ? (vb_i32)s->v.size() : 0; }
static vbvar snap_item(vbobj o, vb_i32 i)
{
    auto *s = (CtlSnap *)vb_oid(o)->ext;
    if (!s || i < 0 || i >= (vb_i32)s->v.size()) return vb_v_empty();
    return vb_vtmp(vb_v_obj(s->v[(size_t)i]));
}
static void snap_clear(vbobj o)
{
    auto *s = (CtlSnap *)o->ext;
    o->ext = nullptr;
    if (s) { for (vbobj c : s->v) vb_orelease(c); delete s; }
}
static const vb_class CLS_CTLSNAP = { "Object", (vb_i32)sizeof(vbobjh), nullptr, nullptr, snap_clear, nullptr, 0, nullptr,
                                      snap_count, snap_item, nullptr, nullptr, nullptr };
static vbobj controls_of(vbobj form)
{
    vbobj o = vb_onew(&CLS_CTLS);
    vb_oaddref(form);
    o->ext = form;
    return o;
}
static QString lic_key_of(const QString &progid);   /* Licenses (below) */
static vbvar ctls_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    if (!strcmp(name, "_newenum")) {             /* For Each: the controls of now */
        *found = 1;
        FormState *sst = fstate(ctls_form(o));
        vbobj sn = vb_onew(&CLS_CTLSNAP);
        auto *cs = new CtlSnap;
        for (vbobj c : sst->ctls) { vb_oaddref(c); cs->v.push_back(c); }
        sn->ext = cs;
        return vb_vtmp(vb_v_obj(sn));
    }
    vbobj form = ctls_form(o);
    FormState *st = fstate(form);
    std::string n = lower(name);
    (void)kind;
    *found = 1;
    if (n == "count") return vb_v_i((vb_i16)st->ctls.size());
    if (n == "item") {
        if (argc > 0 && argv[0].vt == VT_BSTR) {
            auto it = st->byname.find(lower(qs(argv[0].u.s).toUtf8().constData()));
            if (it == st->byname.end()) { vb_raise(730); return vb_v_empty(); }
            return vb_vtmp(vb_v_obj(it->second));
        }
        long i = arg_l(argc, argv, 0, -1);
        if (i < 0 || i >= (long)st->ctls.size()) { vb_raise(9); return vb_v_empty(); }
        return vb_vtmp(vb_v_obj(st->ctls[(size_t)i]));
    }
    if (n == "add") {                           /* Controls.Add("VB.TextBox", "txtNew" [, container]) */
        QString progid = arg_s(argc, argv, 0), cname = arg_s(argc, argv, 1);
        std::string key = lower(cname.toUtf8().constData());
        if (cname.isEmpty()) { vb_raise(5); return vb_v_empty(); }
        if (st->byname.count(key)) { vb_raise(727); return vb_v_empty(); }   /* There is already a control with the name */
        std::string type; Kind k = kind_of(progid.toUtf8().constData(), &type);
        static const char *const no_props[] = { nullptr };
        const char *const *props = no_props;
        if (k == K_OTHER) {                     /* an ActiveX control of COM by its ProgID (Windows) */
            char clsid[64];
            if (vb_ax_clsid_of(progid.toUtf8().constData(), clsid + 1, (int)sizeof clsid - 1)) {
                clsid[0] = 's';
                QString lic = lic_key_of(progid);    /* a licensed control: the key of Licenses.Add (VB6) */
                const char **ap = new const char *[5];
                ap[0] = "_LbClsid"; ap[1] = strdup(clsid); ap[2] = nullptr;
                if (!lic.isEmpty()) { ap[2] = "_LbLicKey"; ap[3] = strdup(("s" + lic).toUtf8().constData()); ap[4] = nullptr; }
                props = ap;
            } else if (progid.startsWith("Shell.Explorer", Qt::CaseInsensitive)) {
                k = K_OCX; type = "WebBrowser";   /* Internet Explorer's control where there is none (Linux): the
                                                     WebBrowser of LinBASIC Studio (MR, Discord 2026-12-08) */
            } else { vb_raise(711); return vb_v_empty(); }
        }
        if (k == K_MENU) { vb_raise(711); return vb_v_empty(); }   /* Invalid class string */
        auto *d = new vbf_ctldef;
        d->cls = strdup(progid.toUtf8().constData()); d->name = strdup(cname.toUtf8().constData());
        d->index = -1; d->parent = -1; d->props = props;
        vbobj co = new_ctl_object(st, d, k, type);
        if (k == K_OTHER && progid.contains('.')) {
            /* TypeName of an ActiveX control of COM added by its ProgID: the ProgID without its library and its
               version, "Shell.Explorer.2" -> "Explorer.", "MSCAL.Calendar.7" -> "Calendar." (VB6 oracle
               DEV-26X/tname); its .Object keeps the control's own ("WebBrowser"). (A control of LinBASIC Studio is
               its own .Object too: its TypeName stays the control's, as TypeName(x.Object) of VB6.) */
            QString tn = progid.mid(progid.indexOf('.') + 1);
            while (!tn.isEmpty() && tn.back().isDigit()) tn.chop(1);
            static std::map<std::string, vb_class *> named;
            std::string key = type + "|" + tn.toStdString();
            auto it = named.find(key);
            if (it == named.end()) {
                vb_class *nc = new vb_class(*vb_oid(co)->cls);
                nc->name = strdup(tn.toUtf8().constData());
                it = named.emplace(key, nc).first;
            }
            vb_oid(co)->cls = it->second;
        }
        Ctl *c = C(co);
        c->added = true;
        c->visible = false;                     /* a new control is invisible, 1200 x 480, no caption (f_misc) */
        c->width = 1200; c->height = 480;
        if (k == K_USER) {                      /* a user control: the size of its designer (f_uctl2) */
            const vb_class *uc = uctl_class(progid.toUtf8().constData());
            const vbf_formdef *ud = uc ? (const vbf_formdef *)uc->form : nullptr;
            if (ud) { c->width = propn(ud->props, "ClientWidth", 4800); c->height = propn(ud->props, "ClientHeight", 3600); }
        }
        c->caption.clear();
        int maxtab = -1;
        for (vbobj x : st->ctls) {              /* (a Timer, Line, Shape, Image, Menu has no TabIndex: VB6 oracle
                                                   DEV-26X/focus, TabIndex 0 next to a Timer) */
            Kind xk = C(x)->kind;
            if (x != co && xk != K_TIMER && xk != K_LINE && xk != K_SHAPE && xk != K_IMAGE && xk != K_MENU)
                maxtab = std::max(maxtab, C(x)->tabindex);
        }
        c->tabindex = maxtab + 1;
        st->byname[key] = co;
        QWidget *parent = st->canvas;
        if (argc > 2 && argv[2].vt == VT_DISPATCH && argv[2].u.o) {
            vbobj po = vb_oid(argv[2].u.o);
            if (!po->cls->form && C(po) && C(po)->w) { c->container = po; parent = C(po)->w; }
        }
        make_widget(c, parent);
        if (k == K_OTHER && !c->ax) {           /* it could not be made: ActiveX component can't create object
                                                   (VB6 oracle DEV-LIC add: a licensed control without its key) */
            st->byname.erase(key);
            st->ctls.erase(std::remove(st->ctls.begin(), st->ctls.end(), co), st->ctls.end());
            vb_orelease(co);
            vb_raise(429); return vb_v_empty();
        }
        double ew, eh;
        /* the VBControlExtender of one invisible at run time (or without class information) reaches its members
           only through .Object (VB6 oracle f_ocxadd: ScriptControl 438, Calendar its own) */
        if (c->ax && (c->axunseen || !vb_ax_classinfo(c->ax))) c->axhidden = true;
        if (c->ax && vb_ax_extent(c->ax, &ew, &eh)) { c->width = std::round(ew); c->height = std::round(eh); ctl_geometry(c); }
        apply_after_widget(c);
        timer_update(c);
        return vb_vtmp(vb_v_obj(co));
    }
    if (n == "remove") {
        vbobj co = nullptr;
        if (argc > 0 && argv[0].vt == VT_DISPATCH) co = vb_oid(argv[0].u.o);
        else if (argc > 0) { auto it = st->byname.find(lower(arg_s(argc, argv, 0).toUtf8().constData())); if (it != st->byname.end()) co = it->second; }
        if (!co) { vb_raise(730); return vb_v_empty(); }      /* Control not found */
        Ctl *c = C(co);
        if (!c || !c->added) { vb_raise(729); return vb_v_empty(); }   /* f_misc: a control of the .frm */
        st->byname.erase(lower(c->name.toUtf8().constData()));
        if (st->focus == co) st->focus = nullptr;
        if (c->timer) c->timer->stop();
        if (c->w) { c->w->hide(); c->w->deleteLater(); c->w = nullptr; }
        c->form = nullptr;
        auto ci = std::find(st->ctls.begin(), st->ctls.end(), co);
        if (ci != st->ctls.end()) { st->ctls.erase(ci); vb_orelease(co); }
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- hWnd: numbers for the windows of forms and controls */
static std::map<vb_i32, QPointer<QWidget>> hwnds;
static int hwnd_of(QWidget *w, bool native)
{
    if (!w) return 0;
    QVariant v = w->property("vbhwnd");
#ifdef _WIN32
    /* (a number given before, then the real window asked for: UserControl.hWnd after a Declare had its number) */
    if (v.isValid() && !(native && !w->isWindow() && !w->testAttribute(Qt::WA_NativeWindow))) return v.toInt();
#else
    if (v.isValid()) return v.toInt();
#endif
#ifdef _WIN32
    static vb_i32 next = 0x7E010010;            /* (Windows: not a number of its windows - 0x00010010 is the desktop's, and
                                                   a procedure of user32 the runtime does not give went to it) */
#else
    static vb_i32 next = 0x00010010;
#endif
    vb_i32 h;
#ifdef _WIN32
    /* a form: its real HWND, for the Declares of user32; a PictureBox too (a native child window): what a program
       draws into with Direct2D / Direct3D / OpenGL of Windows (The trick's Direct2D demos: CreateHwndRenderTarget of
       picResult.hWnd was "Invalid window handle") */
    if (w->isWindow() || native) { h = (vb_i32)(intptr_t)w->winId(); rdc_hook_native(h); }
    else
#else
    (void)native;
#endif
    { h = next; next += 4; }
    w->setProperty("vbhwnd", h);
    hwnds[h] = w;
    if (getenv("VBRT_TRACE")) {
        fprintf(stderr, "hwnd: %s %s %d%s\n", w->metaObject()->className(), w->objectName().toUtf8().constData(), (int)h,
                native ? " (native)" : "");
        fflush(stderr);
    }
    return h;
}
static QWidget *widget_of_hwnd(vb_i32 h)
{
    auto it = hwnds.find(h);
    return it == hwnds.end() ? nullptr : it->second.data();
}
/* WM_SETFOCUS / WM_KILLFOCUS of a window of the API (subclassed, CreateWindowEx): wParam is the window that loses /
   gets the focus, as Windows has it (fafalone's ucPrinterComboEx moves the focus between its UserControl and its combo
   box by it: with 0 the two gave it to each other without end). The window with a handle that has the widget or holds
   it; 0 for none */
static QPointer<QWidget> focus_last;            /* (the widget that lost the focus last: Qt sends its FocusOut right
                                                   before the FocusIn of the next one, a nested change too) */
class FocusSpy : public QObject {
public:
    using QObject::QObject;
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (e->type() == QEvent::FocusOut && o->isWidgetType()) focus_last = static_cast<QWidget *>(o);
        return false;
    }
};
static void focus_track(void)
{
    static bool on = false;
    if (on || !qApp) return;
    on = true;
    qApp->installEventFilter(new FocusSpy(qApp));
}
static vb_i32 hwnd_known(QWidget *w)
{
    for (; w; w = w->parentWidget()) { QVariant v = w->property("vbhwnd"); if (v.isValid()) return v.toInt(); }
    return 0;
}
static vb_i32 focus_from(void) { focus_track(); return hwnd_known(focus_last.data()); }       /* (at FocusIn) */
static vb_i32 focus_to(void) { focus_track(); return hwnd_known(QApplication::focusWidget()); }   /* (at FocusOut) */

/* ---------------------------------------------------------------- the form's built-in members */
extern "C" vbvar vbf_form_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    o = vb_oid(o);
    std::string n = lower(name);
    bool set = kind == VBM_LET || kind == VBM_SET;
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    *found = 1;
    FormState *st = fstate(o);
    if (uctl_init_depth && st->def && st->def->mdi == 2) uctl_init_touched = true;   /* (uctl_make) */
    if (st->def && st->def->mdi == 2) {         /* UserControl.Extender, .Ambient ... */
        vbvar r = uctl_self_member(o, n, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    if (st->def && st->def->mdi == 4) {         /* UserDocument.Hyperlink, .Parent, .ViewportLeft ... (Phase 56) */
        vbvar r = udoc_self_member(o, st, n, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    if (st->def && st->def->mdi == 3) {         /* PropertyPage.Changed, .SelectedControls ... */
        vbvar r = ppg_self_member(o, st, n, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    if (n == "show") {
        int modal = (int)arg_l(argc, argv, 0, 0);
        vbobj owner = given(argc, argv, 1) && argv[1].vt == VT_DISPATCH ? argv[1].u.o : nullptr;
        if (load_checked(o)) {
            /* a DLL's form in a host without VB's runtime (cscript ...): only modal (VB6: 406, App.NonModalAllowed) */
            if (!modal && !vb_nonmodal_allowed && !fstate(o)->visible) { vb_raise(406); return vb_v_empty(); }
            extern std::vector<vbobj> modal_stack;
            /* VB6: "Form already displayed; can't show modally" (400); "Can't show non-modal form when modal form is
               displayed" (401: the form is loaded, not shown) */
            if (modal && fstate(o)->visible) { vb_raise(400); return vb_v_empty(); }
            bool modal_up = false;              /* a modal form that is still there (one unloaded in its own event is not:
                                                   DEV-48/modal2) */
            for (vbobj mf : modal_stack) { FormState *ms = fstate(mf); if (ms->loaded && ms->visible) { modal_up = true; break; } }
            if (!modal && !fstate(o)->visible && modal_up && !fstate(o)->mdichild) { vb_raise(401); return vb_v_empty(); }
            form_show(o, modal, owner);
        }
        return vb_v_empty();
    }
    if (n == "hide") { form_hide(o); return vb_v_empty(); }
    if (!load_checked(o)) return vb_v_empty(); /* any other member loads the form */
    if (n == "name") return vstr(QString::fromUtf8(st->def->name));
    if (n == "caption") {
        if (set) { st->caption = qs(vb_v2s(val)); if (st->w) st->w->setWindowTitle(st->caption); if (st->sub) st->sub->setWindowTitle(st->caption); return vb_v_empty(); }
        return vstr(st->caption);
    }
    if (n == "width" || n == "height") {
        bool wd = n == "width";
        if (!set) {                             /* a run of the IDE: before it is shown, Height has no menu bar yet
                                                 * (VB6 IDE: 2565, then 2865 at the Resize of Show, t21 geo in Windows 7);
                                                 * a made program has it from the Load (VB6 exe: 2865, DEV-43 geo / mh) */
            double v = wd ? st->winw : st->winh;
            static int ide_run = -1;
            if (ide_run < 0) { const char *e = getenv("VBRT_IDE_RUN"); ide_run = e && *e && strcmp(e, "0") != 0; }
            if (!wd && ide_run && !st->shown_once && menu_shown(st) && !st->mdichild && eff_bstyle(st) != 0)
                v -= MENU_PX * TPP;
            return vb_v_f((float)v);
        }
        double v = vb_v2d(val);
        if (st->wstate != 0 && st->visible) { vb_raise(384); return vb_v_empty(); }   /* can't be changed while minimized or
                                                 * maximized (VB6: only once shown; hidden it is fine, ws384) */
        if (wd) set_window(o, v, st->winh, true); else set_window(o, st->winw, v, true);
        return vb_v_empty();
    }
    if (n == "left" || n == "top") {
        double *p = n == "left" ? &st->left : &st->top;
        read_place(st);
        if (!set) return vb_v_f((float)*p);
        if (st->wstate != 0 && st->visible) { vb_raise(384); return vb_v_empty(); }
        *p = vb_v2d(val);
        if (st->w && !st->mdichild) move_window(st);
        else if (st->sub) st->sub->move((int)(st->left / TPP), (int)(st->top / TPP));
        return vb_v_empty();
    }
    if (n == "move") {
        if (st->wstate != 0 && st->visible) { vb_raise(384); return vb_v_empty(); }
        read_place(st);
        if (given(argc, argv, 0)) st->left = vb_v2d(argv[0]);
        if (given(argc, argv, 1)) st->top = vb_v2d(argv[1]);
        if (st->w && !st->mdichild) move_window(st);
        else if (st->sub) st->sub->move((int)(st->left / TPP), (int)(st->top / TPP));
        set_window(o, given(argc, argv, 2) ? vb_v2d(argv[2]) : st->winw, given(argc, argv, 3) ? vb_v2d(argv[3]) : st->winh, true);
        return vb_v_empty();
    }
    if (n == "windowstate") {
        if (!set) return vb_v_i((vb_i16)st->wstate);
        int v = vb_v2i(val);
        if (v < 0 || v > 2) { vb_raise(380); return vb_v_empty(); }
        if (v == st->wstate) return vb_v_empty();
        if (st->wstate == 0) { st->norm_cw = st->clientw; st->norm_ch = st->clienth; }
        st->wstate = v;
        if (v == 1) {                           /* minimized: Resize with ScaleWidth = ScaleHeight = 0 (f_win) */
            if (st->w && st->visible) { if (st->sub) st->sub->showMinimized(); else st->w->showMinimized(); }
            st->clientw = st->clienth = 0;
            st->g.sw = st->g.sh = 0;
            if (st->visible) fire_form(o, "resize");
        } else if (v == 2) {
            QRect scr = QGuiApplication::primaryScreen() ? QGuiApplication::primaryScreen()->availableGeometry() : QRect(0, 0, 1024, 768);
            if (st->w && st->visible) {         /* Windows resizes it at once: one Resize, with the new sizes */
                st->sizing = true;
                if (st->sub) st->sub->showMaximized(); else st->w->showMaximized();
                st->sizing = false;
            }
            Frame f = frame_of(st);
            set_client(o, scr.width() * TPP, (scr.height() - (f.t - f.b)) * TPP, st->visible);   /* the frame goes outside the screen */
        } else {
            if (st->w && st->visible) {
                st->sizing = true;
                if (st->sub) st->sub->showNormal(); else st->w->showNormal();
                st->sizing = false;
            }
            set_client(o, st->norm_cw, st->norm_ch, st->visible);   /* Width/Height: the real size again (4995) */
        }
        return vb_v_empty();
    }
    if (n == "borderstyle") { if (set) return vb_v_empty(); return vb_v_i((vb_i16)st->bstyle); }   /* f_win: no error */
    if (n == "controlbox" || n == "minbutton" || n == "maxbutton" || n == "showintaskbar" || n == "moveable") {
        if (set) { vb_raise(382); return vb_v_empty(); }   /* Set not supported at run time */
        bool v = n == "controlbox" ? st->controlbox : n == "minbutton" ? st->minbtn : n == "maxbutton" ? st->maxbtn : n == "showintaskbar" ? st->taskbar : st->moveable;
        return vb_v_bool(v ? -1 : 0);
    }
    if (n == "mdichild") { if (set) { vb_raise(382); return vb_v_empty(); } return vb_v_bool(st->mdichild ? -1 : 0); }
    if (n == "autoshowchildren" && st->mdi) { if (set) { st->autoshow = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(st->autoshow ? -1 : 0); }
    if (n == "activeform" && st->mdi) return vb_vtmp(vb_v_obj(st->active_child));
    if (n == "arrange" && st->mdi) {
        if (st->area) {
            long how = arg_l(argc, argv, 0);
            if (how == 0) {                     /* vbCascade as Windows' MDICASCADE: each window 3/4 of the client area,
                                                   one title bar down and right from the one before, the active one on
                                                   top (Qt's cascade gave them their smallest size: MDIActiveX's demo) */
                QList<QMdiSubWindow *> ws = st->area->subWindowList(QMdiArea::StackingOrder);
                QSize cl = st->area->viewport()->size();
                int w = std::max(100, cl.width() * 3 / 4), h = std::max(60, cl.height() * 3 / 4), step = 26, k = 0;
                for (QMdiSubWindow *sw : ws) {
                    if (!sw->isVisible() || sw->isMinimized()) continue;
                    if (sw->isMaximized()) sw->showNormal();
                    int x = (k * step) % std::max(step, cl.width() - w), y = (k * step) % std::max(step, cl.height() - h);
                    sw->setGeometry(x, y, w, h);
                    sw->raise();
                    k++;
                }
            } else st->area->tileSubWindows();
        }
        return vb_v_empty();
    }
    if (n == "visible") {
        if (set) {
            bool want = vb_v2bool(val) != 0;
            if (vb_errpend) return vb_v_empty();    /* (Visible = "": error 13, the form as it was) */
            if (want) {
                if (!vb_nonmodal_allowed && !st->visible) { vb_raise(406); return vb_v_empty(); }   /* (as Show) */
                form_show(o, 0);
            } else form_hide(o);
            return vb_v_empty();
        }
        return vb_v_bool(st->visible ? -1 : 0);
    }
    if (n == "enabled") { if (set) { st->enabled = vb_v2bool(val) != 0; if (st->w) st->w->setEnabled(st->enabled); return vb_v_empty(); }
                          return vb_v_bool(st->enabled && !st->blocked ? -1 : 0); }   /* (False under a modal form, as VB6) */
    if (n == "tag") { if (set) { st->tag = qs(vb_v2s(val)); return vb_v_empty(); } return vstr(st->tag); }
    if (n == "printform") { prn_printform(st); return vb_v_empty(); }   /* the picture of the form on the printer */
    { vbvar dr; if (dde_member(nullptr, st, n, set, argc, argv, &dr)) return dr; }
    if (n == "helpcontextid") { if (set) { st->helpctx = vb_v2l(val); return vb_v_empty(); } return vb_v_l(st->helpctx); }
    if (n == "whatsthishelp") { if (set) { vb_raise(382); return vb_v_empty(); } return vb_v_bool(st->whatsthis ? -1 : 0); }   /* read-only at run time (f_help: 382) */
    if (n == "whatsthisbutton") { if (set) { vb_raise(382); return vb_v_empty(); } return vb_v_bool(st->whatsthisbtn ? -1 : 0); }
    if (n == "whatsthismode") { help_whatsthis_mode(); return vb_v_empty(); }
    if (n == "oledropmode") return set ? vb_v_empty() : vb_v_l(0);
    if (n == "keypreview") { if (set) { st->keypreview = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(st->keypreview ? -1 : 0); }
    if (n == "appearance" && !st->host) {      /* read-only at run time (VB6: 382) */
        if (set) { vb_raise(382); return vb_v_empty(); }
        return vb_v_i((vb_i16)propn(st->def->props, "Appearance", 1));
    }
    if (n == "righttoleft") { if (set) return vb_v_empty(); return vb_v_bool(0); }   /* (not BiDi: stays False) */
    if (n == "backcolor") {
        if (!set) return vb_v_l((vb_i32)st->g.back);
        st->g.back = vb_v2l(val);
        gfx_cls(&st->g);
        return vb_v_empty();
    }
    if (n == "forecolor") { if (!set) return vb_v_l((vb_i32)st->g.fore); st->g.fore = vb_v2l(val); return vb_v_empty(); }
    if (n == "picture") {
        if (!set) return vb_vtmp(vb_v_obj(picture_get(&st->picture)));
        vbobj cp = val.vt == VT_DISPATCH && !pic_of(val.u.o) ? pic_from_com(val.u.o) : nullptr;
        vbobj np = cp ? cp : val.vt == VT_DISPATCH && pic_of(val.u.o) ? vb_oid(val.u.o) : new_pic(QImage(), 0);
        vb_oaddref(np);
        if (st->picture) vb_orelease(st->picture);
        st->picture = np;
        st->g.pic = pic_of(np)->img;
        st->g.picdib = pic_gdi(pic_of(np)) ? pic_of(np)->gdi : 0;
        gfx_clear(&st->g);
        return vb_v_empty();
    }
    if (n == "activecontrol") {
        if (set) { vb_raise(383); return vb_v_empty(); }
        if (!st->focus) { vb_raise(91); return vb_v_empty(); }
        return vb_vtmp(vb_v_obj(st->focus));
    }
    if (n == "hdc" && st->g.autoredraw && st->g.grow_failed) { vb_raise(480); return vb_v_empty(); }   /* (VB6, oracle
                                                   VB-TESTS/FTA-MC/p1: a user control of 10200 x 11235 pixels) */
#ifdef _WIN32
    if (n == "hdc") { vb_i32 d = rdc_hdc(&st->g); if (d) return vb_v_l(d); }   /* a real DC (realdc.inc) */
    /* UserControl.hWnd: a real child window, as in VB6 - the parent of the windows of comctl32 a control makes
       (fafalone's ucShellTree: CreateWindowEx(WC_TREEVIEW, ..., UserControl.hWnd) was error 1400 with a number) */
    if (n == "hwnd" && st->def && st->def->mdi == 2 && st->ocx_windowless) return vb_v_l(0);   /* Windowless = True */
    if (n == "hwnd" && st->def && st->def->mdi >= 2) return vb_v_l(hwnd_of(st->w, true));
#endif
    if (n == "hwnd" || n == "hdc") return vb_v_l(hwnd_of(st->w));     /* hDC: a handle for the Declares */
    if (n == "count" && !set) return vb_v_i((vb_i16)st->ctls.size());   /* Form.Count: of its controls */
    if (n == "controls" || (n.empty() && argc > 0 && !set)) {   /* Controls("Text1"), Controls(0), Form!Text1: an item */
        vbobj cs = controls_of(o);
        if (argc > 0 && !set) return vb_late_o(cs, "item", VBM_GET, argc, argv);
        return vb_vtmp(vb_v_obj(cs));
    }
    if (n == "mousepointer") {
        if (!set) return vb_v_i((vb_i16)st->mousepointer);
        st->mousepointer = vb_v2i(val);
        apply_pointer(st->w, st->mousepointer, st->mouseicon);
        return vb_v_empty();
    }
    if (n == "mouseicon") return mouseicon_member(&st->mouseicon, st->w, st->mousepointer, set, val);
    if (n == "icon") {
        if (!set) return vb_vtmp(vb_v_obj(picture_get(&st->icon)));
        vbobj np = val.vt == VT_DISPATCH && pic_of(val.u.o) ? vb_oid(val.u.o) : new_pic(QImage(), 0);
        vb_oaddref(np);
        if (st->icon) vb_orelease(st->icon);
        st->icon = np;
        if (st->w) st->w->setWindowIcon(pic_of(np)->type ? QIcon(QPixmap::fromImage(pic_of(np)->img)) : QIcon());
        return vb_v_empty();
    }
    if (n == "validatecontrols") {              /* the Validate event of the active control; Cancel: error 380 */
        if (st->focus && !validate(C(st->focus)) && !vb_errpend) vb_raise(380);
        return vb_v_empty();
    }
    if (n == "popupmenu") {
        vbobj mo = argc > 0 && argv[0].vt == VT_DISPATCH ? vb_oid(argv[0].u.o) : nullptr;
        Ctl *mc = mo && mo->cls == &CLS_MENU ? C(mo) : nullptr;
        if (!mc || !mc->menu) { vb_raise(490); return vb_v_empty(); }   /* Object must be a menu with a submenu */
        QPoint at = cursor_pos;
        if (given(argc, argv, 2) && given(argc, argv, 3) && st->canvas)
            at = st->canvas->mapToGlobal(QPoint(ipx(px_x(&st->g, vb_v2d(argv[2]))), ipx(px_y(&st->g, vb_v2d(argv[3])))));
        flush_pending();
        mc->menu->exec(at);                     /* modal: the Click of the chosen item runs inside */
        return vb_v_empty();
    }
    if (n == "refresh") {                       /* AutoRedraw = False: the Paint event at once */
        /* AutoRedraw = False: the Picture again, a DIB section with what the program wrote into it (AutoRedraw
           True: not until Cls - VB6 oracle DEV-48/dib1) */
        if (!st->g.autoredraw && gfx_picsync(&st->g) && !st->g.pic.isNull()) {
            QPainter q(&st->g.img); q.drawImage(0, 0, st->g.pic);
        }
        if (!st->g.autoredraw && st->canvas && !painting) { painting = true; fire_form(o, "paint"); painting = false; }
        if (st->canvas) st->canvas->update();
        return vb_v_empty();
    }
    if (n == "zorder") { if (st->w) { if (arg_l(argc, argv, 0)) st->w->lower(); else st->w->raise(); } return vb_v_empty(); }
    if (n == "setfocus") {
        if (!st->visible) { vb_raise(5); return vb_v_empty(); }
        if (st->mdichild) { vbobj p = mdi_form(); if (p) child_activate(p, o); return vb_v_empty(); }
        if (st->w) st->w->activateWindow();
        if (active_form != o) schedule_activate(o);
        return vb_v_empty();
    }
    {
        vbvar r = gfx_member(&st->g, n, set, val, argc, argv, found);
        if (*found || vb_errpend) return r;
        r = font_prop(o, &st->font, n, set, val, found);
        if (*found || vb_errpend) return r;
        *found = 1;
    }
    auto it = st->byname.find(n);              /* a control by name: Form2.Label1 */
    if (it != st->byname.end()) {
        if (argc && !set) return vb_late_o(it->second, "", VBM_GET, argc, argv);
        if (set) return vb_late_o(it->second, "", kind, argc, argv);
        return vb_vtmp(vb_v_obj(it->second));
    }
    *found = 0;
    return vb_v_empty();
}

static void udoc_forget(vbobj o);              /* udoc.inc: a user document that goes (Phase 56b) */
extern "C" void vbf_form_clear(vbobj o)
{
    FormState *st = (FormState *)o->ext;
    if (!st) return;
    if (st->def && st->def->mdi == 4) udoc_forget(o);
    if (st->canvas) { st->canvas->on_paint = nullptr; st->canvas->on_resize = nullptr; }
    /* (hidden and out of its parent first: no paint of its Canvas comes after its Gfx goes with st - a user control
       of an .ocx that a container released, with a paint of Qt still queued: ppcli.c in Wine) */
    if (st->w) { st->w->hide(); st->w->setParent(nullptr); st->w->deleteLater(); }
    if (st->picture) vb_orelease(st->picture);
    if (st->icon) vb_orelease(st->icon);
    rdc_forget(&st->g);
    delete st;
    o->ext = nullptr;
}

/* ---------------------------------------------------------------- C API */
extern "C" vbobj vbf_default(vbobj *slot, const vb_class *cls)
{
    return vb_odefault(slot, cls);              /* in the slot before Form_Initialize: Form1.Height there is this form */
}

extern "C" vbobj vbf_ctl(vbobj form, const char *name)
{
    form = vb_oid(form);
    if (!form) { vb_raise(91); return nullptr; }
    load_form(form);
    FormState *st = fstate(form);
    auto it = st->byname.find(name);
    if (it == st->byname.end()) { vb_raise(91); return nullptr; }
    return it->second;
}

extern "C" void vbf_load(vbobj o)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return; }
    if (o->cls->form) load_checked(o);
}

extern "C" void vbf_load_elem(vbobj arr, vb_i32 index)
{
    arr = vb_oid(arr);
    if (!arr || arr->cls != &CLS_ARRAY) { vb_raise(343); return; }    /* Object not an array */
    CtlArray *a = (CtlArray *)arr->ext;
    if (a->elems.count(index)) { vb_raise(360); return; }              /* Object already loaded */
    if (a->elems.empty() || !a->form) { vb_raise(91); return; }
    Ctl *src = C(a->elems.begin()->second);
    FormState *st = a->form;
    vbobj bag = src->kind == K_USER ? uctl_copy_bag(src) : nullptr;
    vbobj co = new_ctl_object(st, src->def, src->kind, src->type);
    Ctl *c = C(co);
    c->bag = bag;
    c->index = index; c->visible = false;      /* a new element is invisible, like in VB6 */
    c->left = src->left; c->top = src->top; c->width = src->width; c->height = src->height;
    c->caption = src->caption; c->enabled = src->enabled;
    c->back = src->back; c->fore = src->fore; c->font = src->font;
    a->elems[index] = co;
    make_widget(c, container_widget(st, c));
    apply_after_widget(c);
    if (c->kind == K_OPTION) if (auto *b = qobject_cast<QRadioButton *>(c->w.data())) { QSignalBlocker bl(b); b->setChecked(false); }
    timer_update(c);
}

extern "C" void vbf_unload(vbobj o)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return; }
    if (o->cls->form) { unload_form(o, 1); return; }                  /* vbFormCode */
    Ctl *c = C(o);
    if (!c || !c->form || c->index < 0) { vb_raise(362); return; }    /* Can't unload controls created at design time */
    FormState *st = c->form;
    auto it = st->byname.find(lower(c->name.toUtf8().constData()));
    if (it == st->byname.end()) return;
    CtlArray *a = (CtlArray *)it->second->ext;
    for (int i = 0; i < st->def->nctls; i++)   /* elements from the .frm cannot be unloaded */
        if (!strcasecmp(st->def->ctls[i].name, c->def->name) && st->def->ctls[i].index == c->index) { vb_raise(362); return; }
    a->elems.erase(c->index);
    if (st->focus == o) st->focus = nullptr;
    if (c->timer) c->timer->stop();
    if (c->uc) uctl_release(c);                 /* Hide (if it was shown), Terminate */
    /* hidden and out of the form at once: the form shown before the deletion would size it, its picture gone
     * (robot: Extract Icons unloads an element in Form_Load) */
    if (c->w) { c->w->hide(); c->w->setParent(nullptr); c->w->deleteLater(); c->w = nullptr; }
    c->form = nullptr;
    auto ci = std::find(st->ctls.begin(), st->ctls.end(), o);
    if (ci != st->ctls.end()) { st->ctls.erase(ci); vb_orelease(o); }
}


/* ---------------------------------------------------------------- Screen */
static int screen_pointer;
static vbvar screen_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o;
    ensure_app();
    std::string n = lower(name);
    bool set = kind == VBM_LET || kind == VBM_SET;
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    *found = 1;
    QScreen *scr = QGuiApplication::primaryScreen();
    QRect g = scr ? scr->geometry() : QRect(0, 0, 1024, 768);
    if (n == "twipsperpixelx" || n == "twipsperpixely") return vb_v_f((float)TPP);
    if (n == "width") return vb_v_f((float)(g.width() * TPP));
    if (n == "height") return vb_v_f((float)(g.height() * TPP));
    if (n == "activeform") {                    /* an MDIForm: its active child (f_win) */
        vbobj f = active_form;
        if (f && fstate(f)->mdi && fstate(f)->active_child) f = fstate(f)->active_child;
        return vb_vtmp(vb_v_obj(f));
    }
    if (n == "activecontrol") {                 /* of the active form: of the active child of an MDIForm */
        vbobj f = active_form;
        if (f && fstate(f)->mdi && fstate(f)->active_child) f = fstate(f)->active_child;
        if (!f || !fstate(f)->focus) { vb_raise(91); return vb_v_empty(); }
        return vb_vtmp(vb_v_obj(fstate(f)->focus));
    }
    if (n == "mouseicon") {                     /* Screen.MouseIcon: the cursor of MousePointer 99 */
        static vbobj screen_icon = nullptr;
        return mouseicon_member(&screen_icon, nullptr, screen_pointer, set, val);
    }
    if (n == "mousepointer") {
        if (!set) return vb_v_i((vb_i16)screen_pointer);
        int v = vb_v2i(val);
        if (screen_pointer) QApplication::restoreOverrideCursor();
        screen_pointer = v;
        static const Qt::CursorShape shapes[] = { Qt::ArrowCursor, Qt::ArrowCursor, Qt::CrossCursor, Qt::IBeamCursor, Qt::ArrowCursor,
            Qt::SizeAllCursor, Qt::SizeBDiagCursor, Qt::SizeVerCursor, Qt::SizeFDiagCursor, Qt::SizeHorCursor, Qt::UpArrowCursor,
            Qt::WaitCursor, Qt::ForbiddenCursor, Qt::BusyCursor, Qt::WhatsThisCursor, Qt::SizeAllCursor };
        if (v > 0 && v < 16) QApplication::setOverrideCursor(QCursor(shapes[v]));
        return vb_v_empty();
    }
    if (n == "fontcount") return vb_v_i((vb_i16)font_families().size());
    if (n == "fonts") { QStringList f = font_families(); long i = arg_l(argc, argv, 0); return vstr(i >= 0 && i < f.size() ? f[(int)i] : QString()); }
    *found = 0;
    return vb_v_empty();
}
static const vb_class CLS_SCREEN = { "Screen", (vb_i32)sizeof(vbobjh), nullptr, nullptr, nullptr, nullptr, 0, nullptr,
                                     nullptr, nullptr, nullptr, screen_member, nullptr };
extern "C" vbobj vbf_screen(void)
{
    static vbobj scr;
    if (!scr) { scr = vb_onew(&CLS_SCREEN); vb_oaddref(scr); }
    return scr;
}

/* ---------------------------------------------------------------- Clipboard */
/* vbCFLink (&HBF00): a DDE link "Application|Topic!Item" (Paste Link; Phase 16). Windows' "Link" format is
 * Application NUL Topic NUL Item NUL NUL in ANSI; the programs of LinBASIC on Linux have a format of their own */
#define CLIP_LINK_W "application/x-qt-windows-mime;value=\"Link\""
#define CLIP_LINK "application/x-linbasic-dde-link"
static void clip_set_link(QMimeData *m, const QString &s)
{
    int bar = s.indexOf('|'), bang = s.indexOf('!', bar < 0 ? 0 : bar + 1);
    QString app = bar < 0 ? s : s.left(bar);
    QString topic = bar < 0 ? QString() : s.mid(bar + 1, bang < 0 ? -1 : bang - bar - 1);
    QString item = bang < 0 ? QString() : s.mid(bang + 1);
    QByteArray w = app.toLocal8Bit() + '\0' + topic.toLocal8Bit() + '\0' + item.toLocal8Bit() + '\0' + '\0';
    m->setData(CLIP_LINK_W, w);
    m->setData(CLIP_LINK, s.toUtf8());
}
static QString clip_link(const QMimeData *md)
{
    if (!md) return QString();
    if (md->hasFormat(CLIP_LINK)) return QString::fromUtf8(md->data(CLIP_LINK));
    if (!md->hasFormat(CLIP_LINK_W)) return QString();
    QList<QByteArray> p = md->data(CLIP_LINK_W).split('\0');
    if (p.size() < 3) return QString();
    return QString::fromLocal8Bit(p[0]) + "|" + QString::fromLocal8Bit(p[1]) + "!" + QString::fromLocal8Bit(p[2]);
}
static bool clip_has_link(const QMimeData *md) { return md && (md->hasFormat(CLIP_LINK) || md->hasFormat(CLIP_LINK_W)); }
static vbvar clip_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)kind;
    ensure_app();
    std::string n = lower(name);
    QClipboard *cb = QGuiApplication::clipboard();
    *found = 1;
    const QMimeData *md = cb->mimeData();
    long fmt = arg_l(argc, argv, n == "settext" || n == "setdata" ? 1 : 0, n == "setdata" || n == "getdata" ? 2 : 1);
    if (n == "clear") { cb->clear(); return vb_v_empty(); }
    if (n == "settext") {
        auto *m = new QMimeData;                /* the other formats stay (SetText of one format) */
        if (md && md->hasImage()) m->setImageData(md->imageData());
        if (md && fmt != 1 && md->hasText()) m->setText(md->text());
        if (md && fmt != -16639 && md->hasFormat("text/rtf")) m->setData("text/rtf", md->data("text/rtf"));
        if (md && fmt != -16640 && clip_has_link(md)) clip_set_link(m, clip_link(md));
        if (fmt == -16639) m->setData("text/rtf", arg_s(argc, argv, 0).toUtf8());
        else if (fmt == -16640) clip_set_link(m, arg_s(argc, argv, 0));
        else m->setText(arg_s(argc, argv, 0));
        cb->setMimeData(m);
        return vb_v_empty();
    }
    if (n == "gettext") {
        if (fmt == -16639) return vstr(md && md->hasFormat("text/rtf") ? QString::fromUtf8(md->data("text/rtf")) : QString());
        if (fmt == -16640) return vstr(clip_link(md));
        return vstr(md && md->hasText() ? md->text() : QString());
    }
    if (n == "getformat") {
        bool r = false;
        if (md) switch (fmt) {
            case 1: r = md->hasText(); break;
            case 2: case 8: case 3: r = md->hasImage(); break;
            case -16639: r = md->hasFormat("text/rtf"); break;
            case -16640: r = clip_has_link(md); break;
            default: r = false; break;
        }
        return vb_v_bool(r ? -1 : 0);
    }
    if (n == "setdata") {
        Pic *p = argc > 0 && argv[0].vt == VT_DISPATCH ? pic_of(argv[0].u.o) : nullptr;
        if (!p) { vb_raise(13); return vb_v_empty(); }
        auto *m = new QMimeData;
        if (md && md->hasText()) m->setText(md->text());
        m->setImageData(p->img);
        cb->setMimeData(m);
        return vb_v_empty();
    }
    if (n == "getdata") {
        QImage img = md && md->hasImage() ? qvariant_cast<QImage>(md->imageData()) : QImage();
        return vb_vtmp(vb_v_obj(new_pic(img.isNull() ? QImage() : img.convertToFormat(QImage::Format_RGB32), 1)));
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class CLS_CLIP = { "Clipboard", (vb_i32)sizeof(vbobjh), nullptr, nullptr, nullptr, nullptr, 0, nullptr,
                                   nullptr, nullptr, nullptr, clip_member, nullptr };
extern "C" vbobj vbf_clipboard(void)
{
    static vbobj c;
    if (!c) { c = vb_onew(&CLS_CLIP); vb_oaddref(c); }
    return c;
}

/* ---------------------------------------------------------------- Licenses: the licenses of the controls a program
 * adds with Controls.Add; the controls of LinBASIC Studio need none, a key is kept as given */
static std::vector<std::pair<QString, QString>> g_licenses;
static vbvar lic_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)kind;
    std::string n = lower(name);
    *found = 1;
    auto find = [](vbvar k) -> int {
        vbvar x = vb_v_letval(k);
        if (x.vt == VT_BSTR) { QString s = qs(x.u.s); for (size_t i = 0; i < g_licenses.size(); i++) if (!s.compare(g_licenses[i].first, Qt::CaseInsensitive)) return (int)i; return -1; }
        int i = vb_v2l(x) - 1;
        return i >= 0 && i < (int)g_licenses.size() ? i : -1;
    };
    if (n == "count") return vb_v_l((vb_i32)g_licenses.size());
    if (n == "add") {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        QString id = qs(vb_v2s(argv[0])), key = argc > 1 && !vb_ismissing(argv[1]) ? qs(vb_v2s(argv[1])) : QString();
        int i = find(argv[0]);
        if (i >= 0) { vb_raise(732); return vb_v_empty(); }
        g_licenses.push_back({ id, key });
        return vstr(key);
    }
    if (n == "remove") {
        int i = argc ? find(argv[0]) : -1;
        if (i < 0) { vb_raise(731); return vb_v_empty(); }
        g_licenses.erase(g_licenses.begin() + i);
        return vb_v_empty();
    }
    if (n == "clear") { g_licenses.clear(); return vb_v_empty(); }
    if (n == "item" || n.empty()) {
        int i = argc ? find(argv[0]) : -1;
        if (i < 0) { vb_raise(9); return vb_v_empty(); }
        return vstr(g_licenses[i].second);
    }
    *found = 0;
    return vb_v_empty();
}
static QString lic_key_of(const QString &progid)
{
    for (auto &l : g_licenses) if (!progid.compare(l.first, Qt::CaseInsensitive)) return l.second;
    return QString();
}
static const vb_class CLS_LICENSES = { "Licenses", (vb_i32)sizeof(vbobjh), nullptr, nullptr, nullptr, nullptr, 0, "item",
                                       nullptr, nullptr, nullptr, lic_member, nullptr };
extern "C" vbobj vbf_licenses(void)
{
    static vbobj c;
    if (!c) { c = vb_onew(&CLS_LICENSES); vb_oaddref(c); }
    return c;
}


/* the Printer object and the Printers collection: printer.inc (Phase 23) */

/* ---------------------------------------------------------------- user32: the cursor and the mouse
 * SetCursorPos, GetCursorPos, mouse_event, ClientToScreen ... work on the windows of the
 * program: mouse_event gives the events to the widget under the cursor, as Windows does
 * (capture while a button is down, a double click from two clicks in time) (f_mouse). */
static QPointer<QWidget> mouse_capture, last_press_w;
static Qt::MouseButtons mouse_btns;
static qint64 last_press_ms = -100000;
static QPoint last_press_pos;
static Qt::MouseButton last_press_b;
static quint64 mouse_ts = 1000;

static QWidget *widget_at(QPoint gp)
{
    std::vector<QWidget *> wins;
    if (QWidget *m = QApplication::activeModalWidget()) wins.push_back(m);
    if (active_form && fstate(active_form)->w) wins.push_back(fstate(active_form)->w);
    for (auto it = activation_order.rbegin(); it != activation_order.rend(); ++it) if (fstate(*it)->w) wins.push_back(fstate(*it)->w);
    for (vbobj f : loaded_forms) if (fstate(f)->w && !fstate(f)->mdichild) wins.push_back(fstate(f)->w);
    for (QWidget *w : wins) {
        if (!w->isVisible() || !w->isWindow()) continue;
        QPoint lp = w->mapFromGlobal(gp);
        if (!w->rect().contains(lp)) continue;
        QWidget *c = w->childAt(lp);
        return c ? c : w;
    }
    return nullptr;
}
static void send_mouse(QEvent::Type type, Qt::MouseButton b)
{
    QWidget *target = ((type == QEvent::MouseButtonRelease || (type == QEvent::MouseMove && mouse_btns)) && mouse_capture) ? mouse_capture.data() : widget_at(cursor_pos);
    if (!target) return;
    QEvent::Type t = type;
    if (type == QEvent::MouseButtonPress) {
        qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (last_press_w == target && last_press_b == b && now - last_press_ms <= QApplication::doubleClickInterval()
            && (cursor_pos - last_press_pos).manhattanLength() <= 4) {
            t = QEvent::MouseButtonDblClick; last_press_ms = -100000;
        } else { last_press_ms = now; last_press_w = target; last_press_b = b; last_press_pos = cursor_pos; }
        mouse_btns |= b;
        mouse_capture = target;
    } else if (type == QEvent::MouseButtonRelease) mouse_btns &= ~b;
    /* the mouse dragged away from where the button went down: the next click is not a double click
     * (VB6 oracle f_cool7: a drag that began where the one before began, 0.4 s later) */
    else if (type == QEvent::MouseMove && mouse_btns && (cursor_pos - last_press_pos).manhattanLength() > 4) last_press_ms = -100000;
    QPointF gp(cursor_pos);
    QMouseEvent ev(t, map_from_global(target, gp), map_from_global(target->window(), gp), gp,
                   t == QEvent::MouseMove ? Qt::NoButton : b, mouse_btns, Qt::NoModifier);
    ev.setTimestamp(++mouse_ts);
    QPointer<QWidget> keep(target);
    QCoreApplication::sendEvent(target, &ev);
    if (type == QEvent::MouseButtonRelease && !mouse_btns) mouse_capture = nullptr;
}
static vb_i64 A(vb_dllarg *a) { return a->kind == VBD_DBL ? (vb_i64)a->d : a->i; }
static QWidget *client_of(QWidget *w)
{
    if (auto *fw = dynamic_cast<FormWidget *>(w)) {
        FormState *st = fstate(fw->form);
        if (st->area) return st->area->viewport();
        if (st->canvas) return st->canvas;
    }
    return w;
}
static vb_i64 u_SetCursorPos(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    cursor_pos = QPoint((int)A(&a[0]), (int)A(&a[1]));
    QTimer::singleShot(0, []() { send_mouse(QEvent::MouseMove, Qt::NoButton); });
    return 1;
}
static vb_i64 u_GetCursorPos(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 *p = argc ? (vb_i32 *)vb_dllarg_ptr(&a[0], 8) : nullptr;
    if (!p) return 0;
    p[0] = cursor_pos.x(); p[1] = cursor_pos.y();
    return 1;
}
static vb_i64 map_point(vb_i32 argc, vb_dllarg *a, bool to_screen)
{
    QWidget *w = argc >= 2 ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    vb_i32 *p = argc >= 2 ? (vb_i32 *)vb_dllarg_ptr(&a[1], 8) : nullptr;
    if (!w || !p) return 0;
    QWidget *c = client_of(w);
    QPoint r = to_screen ? c->mapToGlobal(QPoint(p[0], p[1])) : c->mapFromGlobal(QPoint(p[0], p[1]));
    p[0] = r.x(); p[1] = r.y();
    return 1;
}
static vb_i64 u_ClientToScreen(vb_i32 argc, vb_dllarg *a) { return map_point(argc, a, true); }
static vb_i64 u_ScreenToClient(vb_i32 argc, vb_dllarg *a) { return map_point(argc, a, false); }
/* MapWindowPoints(hFrom, hTo, pts, n): from the client area of one window to another's (0: the screen); the offset as
   VB6's callers read it (LOWORD dx, HIWORD dy) */
static vb_i64 u_MapWindowPoints(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 hf = (vb_i32)A(&a[0]), ht = (vb_i32)A(&a[1]), n = (vb_i32)A(&a[3]);
    QWidget *wf = hf ? widget_of_hwnd(hf) : nullptr, *wt = ht ? widget_of_hwnd(ht) : nullptr;
    QPoint o0(0, 0);
    QPoint g = wf ? client_of(wf)->mapToGlobal(o0) : o0;
    QPoint t = wt ? client_of(wt)->mapToGlobal(o0) : o0;
    int dx = g.x() - t.x(), dy = g.y() - t.y();
    vb_i32 *p = n > 0 && n < 100000 ? (vb_i32 *)vb_dllarg_ptr(&a[2], 8 * n) : nullptr;
    for (vb_i32 i = 0; p && i < n; i++) { p[2 * i] += dx; p[2 * i + 1] += dy; }
    return (vb_i64)(vb_u32)(((dy & 0xFFFF) << 16) | (dx & 0xFFFF));
}
static vb_i64 u_GetWindowRect(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc >= 2 ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    vb_i32 *r = argc >= 2 ? (vb_i32 *)vb_dllarg_ptr(&a[1], 16) : nullptr;
    if (!w || !r) return 0;
    if (auto *fw = dynamic_cast<FormWidget *>(w)) {
        FormState *st = fstate(fw->form);
        QPoint tl = client_of(w)->mapToGlobal(QPoint(0, 0));
        Frame f = frame_of(st);
        int mb = menu_shown(st) ? 20 : 0;
        r[0] = tl.x() - f.l; r[1] = tl.y() - (f.t - mb) - mb;
        r[2] = r[0] + (int)((st->clientw + frame_w(st)) / TPP); r[3] = r[1] + (int)((st->clienth + frame_h(st)) / TPP);
        return 1;
    }
    if (qobject_cast<QAbstractItemView *>(w) && !w->isWindow() && (w->window()->windowFlags() & Qt::Popup) == Qt::Popup)
        w = w->window();                        /* (the dropped list of a combo box: its popup, as SetWindowPos) */
    QPoint tl = w->mapToGlobal(QPoint(0, 0));
    r[0] = tl.x(); r[1] = tl.y(); r[2] = tl.x() + w->width(); r[3] = tl.y() + w->height();
    return 1;
}
static void ws_client_adjust(vb_i32 h, vb_i32 *r);   /* (winapi_ext.inc: the scroll bars of a window) */
static vb_i64 u_GetClientRect(vb_i32 argc, vb_dllarg *a)
{
    QWidget *w = argc >= 2 ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    vb_i32 *r = argc >= 2 ? (vb_i32 *)vb_dllarg_ptr(&a[1], 16) : nullptr;
    if (!w || !r) return 0;
    r[0] = 0; r[1] = 0;
    if (auto *fw = dynamic_cast<FormWidget *>(w)) {
        FormState *st = fstate(fw->form);
        if (!st->mdi) {                         /* the client area of the form, also in Form_Load (t21 geo: 200x133) */
            r[2] = (int)std::floor(st->clientw / TPP + 1e-6); r[3] = (int)std::floor(st->clienth / TPP + 1e-6);
            return 1;
        }
    }
    QWidget *c = client_of(w);
    /* (inside the border a control draws in its widget: a PictureBox of BorderStyle 1, 160 x 100 -> 156 x 96, as
       VB6 - Phase 58, VB6 oracle d11_t02p: the viewport of a swap chain in Picture1) */
    QRect cr = c->contentsRect();
    r[2] = cr.width(); r[3] = cr.height();
    ws_client_adjust((vb_i32)A(&a[0]), r);
    return 1;
}
static vb_i64 u_mouse_event(vb_i32 argc, vb_dllarg *a)
{
    long flags = argc > 0 ? (long)A(&a[0]) : 0, dx = argc > 1 ? (long)A(&a[1]) : 0, dy = argc > 2 ? (long)A(&a[2]) : 0;
    /* Windows puts the input in the queue: the program sees it in the message loop (DoEvents) */
    QTimer::singleShot(0, [flags, dx, dy]() {
        if (flags & 1) {                         /* MOUSEEVENTF_MOVE */
            if (flags & 0x8000) {
                QScreen *scr = QGuiApplication::primaryScreen();
                QRect g = scr ? scr->geometry() : QRect(0, 0, 1024, 768);
                cursor_pos = QPoint((int)(dx * g.width() / 65536), (int)(dy * g.height() / 65536));
            } else cursor_pos += QPoint((int)dx, (int)dy);
            send_mouse(QEvent::MouseMove, Qt::NoButton);
        }
        if (flags & 0x2) send_mouse(QEvent::MouseButtonPress, Qt::LeftButton);
        if (flags & 0x4) send_mouse(QEvent::MouseButtonRelease, Qt::LeftButton);
        if (flags & 0x8) send_mouse(QEvent::MouseButtonPress, Qt::RightButton);
        if (flags & 0x10) send_mouse(QEvent::MouseButtonRelease, Qt::RightButton);
        if (flags & 0x20) send_mouse(QEvent::MouseButtonPress, Qt::MiddleButton);
        if (flags & 0x40) send_mouse(QEvent::MouseButtonRelease, Qt::MiddleButton);
    });
    return 0;
}
static vb_i64 u_GetDoubleClickTime(vb_i32, vb_dllarg *) { return QApplication::doubleClickInterval(); }
static vb_i64 u_GetActiveWindow(vb_i32, vb_dllarg *) { return active_form ? hwnd_of(fstate(active_form)->w) : 0; }
/* ---------------------------------------------------------------- GDI and menus of user32 for the Declares
 * A device context is the hWnd of a form or a PictureBox (its hDC); BitBlt and the other GDI calls
 * draw on its picture (the image that AutoRedraw keeps). The desktop is a handle of its own: it can
 * be read (a picture of the screen), drawing on it does nothing. */
static const vb_i32 DESKTOP = 0x7FFE0010;
static const vb_i32 PRINTER_DC = 0x7FFD0010;    /* Printer.hDC on Linux: the Printer's page (printer.inc) */
static Gfx *memdc_gfx(vb_i32 h);                /* a memory DC (winapi_gui.inc) */
static Gfx *gfx_of_dc_(vb_i32 h)
{
    if (Gfx *m = memdc_gfx(h)) return m;
    if (Gfx *p = prn_dc_gfx(h)) return p;       /* the Printer's (printer.inc) */
    if (Gfx *r = rdc_gfx(h)) { prn_touch(r); return r; }   /* the real hDC of a picture (Windows) */
    QWidget *w = widget_of_hwnd(h);
    if (!w) return nullptr;
    if (auto *fw = dynamic_cast<FormWidget *>(w)) return &fstate(fw->form)->g;
    QVariant ag = w->property("vbapigfx");      /* a window of a class of the program (winapi_wnd.inc) */
    if (ag.isValid()) return (Gfx *)(quintptr)ag.toULongLong();
    QVariant uv = w->property("vbuctl");        /* UserControl.hWnd / hDC: the user control's own drawing */
    if (uv.isValid()) return &fstate((vbobj)(quintptr)uv.toULongLong())->g;
    Ctl *c = ctl_of_widget(w);
    return c && c->g ? c->g : nullptr;
}
static Gfx *gfx_of_dc(vb_i32 h) { Gfx *g = gfx_of_dc_(h); if (g) rdc_in(g); return g; }
#ifndef _WIN32
static bool sc_desktop(int x, int y, int w, int h, QImage &out);   /* (screencap.inc: X11, Wayland - Phase 59) */
#endif
static QImage desktop_image(int x, int y, int w, int h)
{
#ifndef _WIN32
    { QImage i; if (sc_desktop(x, y, w, h, i)) return i; }
#endif
    QScreen *s = QGuiApplication::primaryScreen();
    QImage img = s ? s->grabWindow(0, x, y, w, h).toImage().convertToFormat(QImage::Format_RGB32) : QImage();
    if (img.isNull()) { img = QImage(w, h, QImage::Format_RGB32); img.fill(Qt::black); }
    return img;
}
/* the raster operations of BitBlt / StretchBlt as GDI does them: only the ROP index, the byte 16-23 of dwRop, counts
   (VB6's vbBlackness is 1, the DrawMode constant: index 0, BLACKNESS; EGL25 of MR cleared its back buffer so). The
   index is the result of the operation for P = 0xF0, S = 0xCC, D = 0xAA, so all 256 of them: a bit of the result is
   the bit (p << 2 | s << 1 | d) of the index. P: the brush selected into the destination DC (rop_brush). */
static bool rop_uses_src(vb_u32 rop) { vb_u32 i = (rop >> 16) & 0xFF; return ((i >> 2) ^ i) & 0x33; }
static bool rop_uses_pat(vb_u32 rop) { vb_u32 i = (rop >> 16) & 0xFF; return ((i >> 4) ^ i) & 0x0F; }
static inline vb_u32 rop3(vb_u32 i, vb_u32 P, vb_u32 S, vb_u32 D)
{
    switch (i) {                                /* the usual ones at once */
    case 0xCC: return S;                        /* SRCCOPY */
    case 0x00: return 0;                        /* BLACKNESS */
    case 0xFF: return 0xFFFFFF;                 /* WHITENESS */
    case 0xEE: return S | D;                    /* SRCPAINT */
    case 0x88: return S & D;                    /* SRCAND */
    case 0x66: return S ^ D;                    /* SRCINVERT */
    case 0x55: return ~D;                       /* DSTINVERT */
    case 0xF0: return P;                        /* PATCOPY */
    }
    vb_u32 r = 0;
    for (int k = 0; k < 8; k++)
        if (i & (1u << k))
            r |= (k & 4 ? P : ~P) & (k & 2 ? S : ~S) & (k & 1 ? D : ~D);
    return r;
}
struct RopBrush { vb_u32 color = 0xFFFFFF; QImage pattern; };
static RopBrush rop_brush(vb_i32 hdc);          /* the brush of a DC (winapi_gui.inc) */
static void rop_blt(Gfx *d, int x, int y, const QImage &src, int sx, int sy, int w, int h, vb_u32 rop,
                    const RopBrush &br = RopBrush())
{
    QImage &di = d->img;
    vb_u32 idx = (rop >> 16) & 0xFF;
    bool pat = !br.pattern.isNull();
    for (int j = 0; j < h; j++) {
        int dy = y + j, syy = sy + j;
        if (dy < 0 || dy >= di.height()) continue;
        QRgb *dl = (QRgb *)di.scanLine(dy);
        const QRgb *sl = syy >= 0 && syy < src.height() ? (const QRgb *)src.constScanLine(syy) : nullptr;
        const QRgb *pl = pat ? (const QRgb *)br.pattern.constScanLine(dy % br.pattern.height()) : nullptr;
        for (int i = 0; i < w; i++) {
            int dx = x + i, sxx = sx + i;
            if (dx < 0 || dx >= di.width()) continue;
            vb_u32 D = dl[dx] & 0xFFFFFF, S = sl && sxx >= 0 && sxx < src.width() ? sl[sxx] & 0xFFFFFF : 0;
            vb_u32 P = pl ? pl[dx % br.pattern.width()] & 0xFFFFFF : br.color;
            dl[dx] = 0xFF000000u | (rop3(idx, P, S, D) & 0xFFFFFF);
        }
    }
    gfx_update(d);
}
static QImage source_image(vb_i32 hsrc, int sx, int sy, int w, int h, int *ox, int *oy)
{
    if (hsrc == DESKTOP || hsrc == 0) { *ox = 0; *oy = 0; return desktop_image(sx, sy, w, h); }
    Gfx *s = gfx_of_dc(hsrc);
    *ox = sx; *oy = sy;
    return s ? s->img : QImage();
}
static vb_i64 g_BitBlt(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 9) return 0;
    Gfx *d = gfx_of_dc((vb_i32)A(&a[0]));
    if (!d) return 1;                           /* the desktop, or a control without a picture */
    int ox = 0, oy = 0, w = (int)A(&a[3]), h = (int)A(&a[4]);
    vb_u32 rop = (vb_u32)A(&a[8]);
    QImage src;                                 /* GDI leaves hSrcDC alone when the operation has no source */
    if (rop_uses_src(rop)) {
        src = source_image((vb_i32)A(&a[5]), (int)A(&a[6]), (int)A(&a[7]), w, h, &ox, &oy);
        if (src.isNull()) return 0;
    }
    rop_blt(d, (int)A(&a[1]), (int)A(&a[2]), src, ox, oy, w, h, rop,
            rop_uses_pat(rop) ? rop_brush((vb_i32)A(&a[0])) : RopBrush());
    return 1;
}
static vb_i64 g_StretchBlt(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 11) return 0;
    Gfx *d = gfx_of_dc((vb_i32)A(&a[0]));
    if (!d) return 1;
    int w = (int)A(&a[3]), h = (int)A(&a[4]), sw = (int)A(&a[8]), sh = (int)A(&a[9]), ox, oy;
    vb_u32 rop = (vb_u32)A(&a[10]);
    if (!w || !h) return 0;
    RopBrush br = rop_uses_pat(rop) ? rop_brush((vb_i32)A(&a[0])) : RopBrush();
    int dx = (int)A(&a[1]) - (w < 0 ? std::abs(w) : 0), dy = (int)A(&a[2]) - (h < 0 ? std::abs(h) : 0);
    if (!rop_uses_src(rop)) {                   /* no source: the destination rectangle only */
        rop_blt(d, dx, dy, QImage(), 0, 0, std::abs(w), std::abs(h), rop, br);
        return 1;
    }
    QImage src = source_image((vb_i32)A(&a[5]), (int)A(&a[6]), (int)A(&a[7]), sw, sh, &ox, &oy);
    if (src.isNull() || !sw || !sh) return 0;
    QImage part = src.copy(ox, oy, std::abs(sw), std::abs(sh))
                     .mirrored((sw < 0) != (w < 0), (sh < 0) != (h < 0))
                     .scaled(std::abs(w), std::abs(h), Qt::IgnoreAspectRatio, Qt::FastTransformation);
    rop_blt(d, dx, dy, part, 0, 0, part.width(), part.height(), rop, br);
    return 1;
}
static vb_i64 g_GetPixel(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return -1;
    vb_i32 h = (vb_i32)A(&a[0]);
    int x = (int)A(&a[1]), y = (int)A(&a[2]);
    if (h == DESKTOP || h == 0) { QImage i = desktop_image(x, y, 1, 1); return (vb_i64)vbcolor(i.pixel(0, 0)); }
    Gfx *g = gfx_of_dc(h);
    if (!g || x < 0 || y < 0 || x >= g->img.width() || y >= g->img.height()) return 0xFFFFFFFF;   /* CLR_INVALID */
    return (vb_i64)vbcolor(g->img.pixel(x, y));
}
static vb_i64 g_SetPixel(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return -1;
    Gfx *g = gfx_of_dc((vb_i32)A(&a[0]));
    if (!g) return -1;
    long c = (long)A(&a[3]);
    put_px(g, (int)A(&a[1]), (int)A(&a[2]), qcolor(c & 0xFFFFFF));
    gfx_update(g);
    return c & 0xFFFFFF;
}
static vb_i64 g_GetDeviceCaps(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    ensure_app();
    {                                           /* the Printer's DC: the printer's (printer.inc) */
        vb_i32 h = (vb_i32)A(&a[0]);
        Gfx *pg = h == PRINTER_DC ? prn_gfx() : rdc_gfx(h);
        vb_i64 r = 0;
        if (pg && prn_devcaps(pg, (int)A(&a[1]), &r)) return r;
    }
    QScreen *s = QGuiApplication::primaryScreen();
    QRect r = s ? s->geometry() : QRect(0, 0, 1024, 768);
    switch ((int)A(&a[1])) {
    case 4: return s ? (vb_i64)s->physicalSize().width() : 320;     /* HORZSIZE (mm) */
    case 6: return s ? (vb_i64)s->physicalSize().height() : 240;    /* VERTSIZE */
    case 8: case 118: return r.width();                         /* HORZRES, DESKTOPHORZRES */
    case 10: case 117: return r.height();                       /* VERTRES, DESKTOPVERTRES */
    case 12: return 32;                                         /* BITSPIXEL */
    case 14: return 1;                                          /* PLANES */
    case 24: return -1;                                         /* NUMCOLORS: more than 256 */
    case 38: return 0x7E99;                                     /* RASTERCAPS */
    case 88: case 90: return 96;                                /* LOGPIXELSX/Y */
    case 104: return 0;                                         /* SIZEPALETTE */
    case 108: return 24;                                        /* COLORRES */
    case 116: return 60;                                        /* VREFRESH */
    }
    return 0;
}
static vb_i64 u_GetSystemMetrics(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 0;
    ensure_app();
    QScreen *s = QGuiApplication::primaryScreen();
    QRect r = s ? s->geometry() : QRect(0, 0, 1024, 768), av = s ? s->availableGeometry() : r;
    switch ((int)A(&a[0])) {
    case 0: return r.width(); case 1: return r.height();
    case 2: case 3: case 9: case 10: case 20: case 21: return 17;
    case 4: case 31: case 51: return 22;
    case 5: case 6: return 1;
    case 7: case 8: return 3;
    case 11: case 12: case 13: case 14: return 32;
    case 15: return 20;
    case 16: return av.width(); case 17: return av.height() - 22;
    case 19: return 1;                                          /* SM_MOUSEPRESENT */
    case 28: return 136; case 29: return 39;
    case 30: return 36;
    case 32: case 33: return 8;
    case 34: return 136; case 35: return 39;
    case 36: case 37: return 4;
    case 43: return 3;                                          /* SM_CMOUSEBUTTONS */
    case 49: case 50: return 16;
    case 63: return 1;                                          /* SM_NETWORK */
    case 75: return 1;                                          /* SM_MOUSEWHEELPRESENT */
    case 76: case 77: return 0;
    case 78: return QGuiApplication::primaryScreen() ? s->virtualGeometry().width() : r.width();
    case 79: return QGuiApplication::primaryScreen() ? s->virtualGeometry().height() : r.height();
    case 80: return QGuiApplication::screens().size();
    }
    return 0;
}
static vb_i64 u_GetDesktopWindow(vb_i32, vb_dllarg *) { return DESKTOP; }
static vb_i64 u_GetDC(vb_i32 argc, vb_dllarg *a) { vb_i32 h = argc ? (vb_i32)A(&a[0]) : 0; return h ? h : DESKTOP; }
static vb_i64 u_ReleaseDC(vb_i32, vb_dllarg *) { return 1; }
static vb_i64 u_MessageBeep(vb_i32, vb_dllarg *) { vb_beep(); return 1; }
/* the largest top-level window Windows makes (SM_CXMAXTRACK: the screen and a frame): a size in twips
 * given as pixels would ask for a picture of hundreds of megabytes */
static QSize max_window()
{
    QRect scr = QGuiApplication::primaryScreen() ? QGuiApplication::primaryScreen()->virtualGeometry() : QRect(0, 0, 1280, 1024);
    return QSize(scr.width() + 24, scr.height() + 24);
}
static int sys_clamp_cy(QWidget *w, int cy);     /* (winapi_ctl.inc) */
static vb_i64 u_SetWindowPos(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 7) return 0;
    QWidget *w = widget_of_hwnd((vb_i32)A(&a[0]));
    if (!w) return 0;
    vb_i64 after = A(&a[1]);
    int flags = (int)A(&a[6]);
    if (qobject_cast<QAbstractItemView *>(w) && !w->isWindow() && (w->window()->windowFlags() & Qt::Popup) == Qt::Popup) {
        /* (Phase 59b) the dropped list of a combo box (ComboLBox, a window of its own in Windows): its popup, in
           screen coordinates - wqweto's ctxOwnerDrawCombo widens it while it is down (the list moved inside its
           popup before: an empty list) */
        QWidget *box = w->window();
        if (!(flags & 2)) box->move((int)A(&a[2]), (int)A(&a[3]));
        if (!(flags & 1)) box->resize(std::max(1, (int)A(&a[4])), std::max(1, (int)A(&a[5])));
        return 1;
    }
    if (!w->isWindow() && !dynamic_cast<FormWidget *>(w)) {
        /* a child window (the list view, combo box ... of a user control: fafalone's ucShellBrowse): itself, in its
           parent's client area - not its form (the form became as small as the combo box: Form_Resize without end) */
        if (!(flags & 2)) w->move((int)A(&a[2]), (int)A(&a[3]));
        if (!(flags & 1)) w->resize(std::max(0, (int)A(&a[4])), sys_clamp_cy(w, std::max(0, (int)A(&a[5]))));
        if (!(flags & 4)) { if (after == 0 || after == -1) w->raise(); else if (after == 1) w->lower(); }   /* HWND_TOP / TOPMOST, BOTTOM */
        if (flags & 0x80) w->hide();
        if (flags & 0x40) w->show();
        return 1;
    }
    w = w->window();
    if (!(flags & 4) && (after == -1 || after == -2) &&           /* HWND_TOPMOST / HWND_NOTOPMOST */
        w->windowFlags().testFlag(Qt::WindowStaysOnTopHint) != (after == -1)) {
        /* (Qt makes the window anew: later, not inside a Paint event that is drawing it) */
        QPointer<QWidget> pw(w);
        bool top = after == -1;
        QTimer::singleShot(0, w, [pw, top]() {
            if (!pw) return;
            bool vis = pw->isVisible();
            pw->setWindowFlag(Qt::WindowStaysOnTopHint, top);
            if (vis) pw->show();
        });
    }
#ifndef _WIN32
    if (auto *fw = dynamic_cast<FormWidget *>(w)) {             /* a form: the place and size of the window of Windows */
        FormState *st = fstate(fw->form);
        if (!st->mdichild && st->wstate == 0) {
            if (!(flags & 1)) {
                QSize mx = max_window();
                int cx = std::min((int)A(&a[4]), mx.width()), cy = std::min((int)A(&a[5]), mx.height());
                if (cx != (int)(st->winw / TPP) || cy != (int)(st->winh / TPP))   /* (the same pixels: Width / Height stay) */
                    set_window(fw->form, cx * TPP, cy * TPP, true);
            }
            if (!(flags & 2)) { st->left = (int)A(&a[2]) * TPP; st->top = (int)A(&a[3]) * TPP; }
            move_window(st);
            if (flags & 0x80) w->hide();
            if (flags & 0x40) w->show();
            return 1;
        }
    }
#endif
    if (!(flags & 2)) w->move((int)A(&a[2]), (int)A(&a[3]));    /* SWP_NOMOVE */
    if (!(flags & 1)) {                                         /* SWP_NOSIZE: the outer size */
        QRect fg = w->frameGeometry(), g = w->geometry();
        QSize mx = max_window();                                /* (Windows: no bigger than the screen + frame) */
        int cx = std::min((int)A(&a[4]), mx.width()), cy = std::min((int)A(&a[5]), mx.height());
        w->resize(std::max(1, cx - (fg.width() - g.width())), std::max(1, cy - (fg.height() - g.height())));
    }
    if (flags & 0x80) w->hide();
    if (flags & 0x40) w->show();
    return 1;
}
/* menus: GetMenu (the bar of a form), GetSubMenu, GetMenuItemCount, TrackPopupMenu */
static std::map<vb_i32, QPointer<QWidget>> menu_handles;
static vb_i32 menu_handle(QWidget *m)
{
    if (!m) return 0;
    for (auto &e : menu_handles) if (e.second == m) return e.first;
    static vb_i32 next = 0x00090010;
    vb_i32 h = next; next += 4;
    menu_handles[h] = m;
    return h;
}
#ifdef _WIN32
/* (Phase 62b) user32's menus, for a menu of Windows on a form (end of this file: after windows.h) */
static vb_i64 wm_GetMenu(vb_i64 hwnd);
static vb_i64 wm_GetSubMenu(vb_i64 h, int pos);
static vb_i64 wm_GetMenuItemCount(vb_i64 h);
static vb_i64 wm_GetMenuString(vb_i64 h, vb_u32 item, void *buf, int n, vb_u32 fl, bool wide);
static vb_i64 wm_GetMenuState(vb_i64 h, vb_u32 item, vb_u32 fl);
static vb_i64 wm_GetMenuItemID(vb_i64 h, int pos);
static vb_i64 wm_SendMessage(vb_i64 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, bool post);
static vb_i64 u_GetMenuItemIDF(vb_i32 argc, vb_dllarg *a);
#endif
/* the items of a menu of the form as Windows has them in VB6's menu: the visible ones, separators too (Phase 62b) */
static QList<QAction *> visible_actions(QWidget *m)
{
    QList<QAction *> r;
    if (m) for (QAction *ac : m->actions()) if (ac->isVisible()) r.push_back(ac);
    return r;
}
static vb_i64 u_GetMenu(vb_i32 argc, vb_dllarg *a)
{
#ifdef _WIN32
    /* (Phase 62b) a menu of Windows on the form - the shared menu of an OLE object in place, VB6 oracle DEV-62b/olemenu:
       GetMenu gives it, as in VB6 */
    if (argc) if (vb_i64 m = wm_GetMenu(A(&a[0]))) return m;
#endif
    QWidget *w = argc ? widget_of_hwnd((vb_i32)A(&a[0])) : nullptr;
    auto *fw = w ? dynamic_cast<FormWidget *>(w->window()) : nullptr;
    return fw && fstate(fw->form)->menubar ? menu_handle(fstate(fw->form)->menubar) : 0;
}
static vb_i64 u_GetSubMenu(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    auto it = menu_handles.find((vb_i32)A(&a[0]));
#ifdef _WIN32
    if (it == menu_handles.end()) return wm_GetSubMenu(A(&a[0]), (int)A(&a[1]));
#endif
    if (it == menu_handles.end() || !it->second) return 0;
    QList<QAction *> acts = visible_actions(it->second);
    int pos = (int)A(&a[1]);
    if (pos < 0 || pos >= acts.size() || !acts[pos]->menu()) return 0;
    return menu_handle(acts[pos]->menu());
}
static vb_i64 u_GetMenuItemCount(vb_i32 argc, vb_dllarg *a)
{
    auto it = argc ? menu_handles.find((vb_i32)A(&a[0])) : menu_handles.end();
#ifdef _WIN32
    if (argc && it == menu_handles.end()) return wm_GetMenuItemCount(A(&a[0]));
#endif
    return it == menu_handles.end() || !it->second ? -1 : visible_actions(it->second).size();
}
/* GetMenuString / GetMenuState / GetMenuItemID of a menu of the form (Phase 62b): an item by its position, or by the
   number GetMenuItemID gave; the text as VB6's menu has it ("&New\tCtrl+N"), the state MF_ (checked 8, disabled 3,
   separator 0x800, a submenu 0x10 with its count in the high byte). True when the handle is one of the forms' menus */
static std::map<QAction *, vb_u32> fm_ids;
static QAction *fm_item(vb_i32 h, vb_u32 item, bool bypos)
{
    auto it = menu_handles.find(h);
    if (it == menu_handles.end() || !it->second) return nullptr;
    QList<QAction *> acts = visible_actions(it->second);
    if (bypos) return item < (vb_u32)acts.size() ? acts[(int)item] : nullptr;
    std::function<QAction *(QWidget *)> find = [&](QWidget *m) -> QAction * {
        for (QAction *ac : visible_actions(m)) {
            auto f = fm_ids.find(ac);
            if (f != fm_ids.end() && f->second == item) return ac;
            if (ac->menu()) if (QAction *r = find(ac->menu())) return r;
        }
        return nullptr;
    };
    return find(it->second);
}
static bool fm_menu_text(vb_i32 h, vb_u32 item, bool bypos, QString *out)
{
    if (menu_handles.find(h) == menu_handles.end()) return false;
    QAction *ac = fm_item(h, item, bypos);
    *out = !ac || ac->isSeparator() ? QString()
         : ac->text() + (ac->shortcut().isEmpty() ? QString() : "\t" + ac->shortcut().toString(QKeySequence::PortableText));
    return true;
}
static bool fm_menu_state(vb_i32 h, vb_u32 item, bool bypos, vb_i64 *r)
{
    if (menu_handles.find(h) == menu_handles.end()) return false;
    QAction *ac = fm_item(h, item, bypos);
    if (!ac) { *r = -1; return true; }
    vb_i64 s = (ac->isChecked() ? 8 : 0) | (ac->isEnabled() ? 0 : 3) | (ac->isSeparator() ? 0x800 : 0);
    if (ac->menu()) s = (s & 0xFF) | 0x10 | ((vb_i64)visible_actions(ac->menu()).size() << 8);
    *r = s;
    return true;
}
static bool fm_menu_id(vb_i32 h, vb_u32 pos, vb_i64 *r)
{
    if (menu_handles.find(h) == menu_handles.end()) return false;
    QAction *ac = fm_item(h, pos, true);
    if (!ac || ac->menu()) { *r = -1; return true; }
    if (ac->isSeparator()) { *r = 0; return true; }
    auto f = fm_ids.find(ac);
    if (f == fm_ids.end()) { static vb_u32 next = 2; f = fm_ids.emplace(ac, next++).first; }
    *r = f->second;
    return true;
}
static vb_i64 put_astr(vb_dllarg *a, vb_i64 n, const QString &v);
static void wstr_put(vb_wchar *w, int cap, const QString &s);
#ifdef _WIN32
static vb_i64 fm_getstring(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 5) return 0;
    QString t;
    if (!fm_menu_text((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), (A(&a[4]) & 0x400) != 0, &t)) {
        void *buf = wide ? vb_dllarg_ptr(&a[2], (vb_i32)A(&a[3]) * 2) : (void *)vb_dllarg_str(&a[2]);
        return wm_GetMenuString(A(&a[0]), (vb_u32)A(&a[1]), buf, (int)A(&a[3]), (vb_u32)A(&a[4]), wide);
    }
    vb_i64 n = A(&a[3]);
    if (n > 0) {
        if (wide) { vb_wchar *w = (vb_wchar *)vb_dllarg_ptr(&a[2], (vb_i32)n * 2); if (w) wstr_put(w, (int)n, t); }
        else put_astr(&a[2], n, t);
    }
    return n > 0 ? std::min((vb_i64)t.size(), n - 1) : (vb_i64)t.size();
}
static vb_i64 u_GetMenuStringFA(vb_i32 argc, vb_dllarg *a) { return fm_getstring(argc, a, false); }
static vb_i64 u_GetMenuStringFW(vb_i32 argc, vb_dllarg *a) { return fm_getstring(argc, a, true); }
static vb_i64 u_GetMenuStateF(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return -1;
    vb_i64 r;
    if (fm_menu_state((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), (A(&a[2]) & 0x400) != 0, &r)) return r;
    return wm_GetMenuState(A(&a[0]), (vb_u32)A(&a[1]), (vb_u32)A(&a[2]));
}
static vb_i64 u_GetMenuItemIDF(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return -1;
    vb_i64 r;
    if (fm_menu_id((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), &r)) return r;
    return wm_GetMenuItemID(A(&a[0]), (int)A(&a[1]));
}
#endif
static vb_i64 u_TrackPopupMenu(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    auto it = menu_handles.find((vb_i32)A(&a[0]));
    auto *m = it == menu_handles.end() ? nullptr : qobject_cast<QMenu *>(it->second.data());
    if (!m) return 0;
    flush_pending();
    m->exec(QPoint((int)A(&a[2]), (int)A(&a[3])));             /* the Click of the item runs inside */
    return 1;
}

/* SetTimer / KillTimer with a TimerProc (AddressOf): the runtime's timers call the procedure */
static std::map<vb_i32, QTimer *> api_timers;
static bool timer_fire(vb_i32 hwnd, vb_i32 id, vb_i64 proc);   /* winapi_wnd.inc: WM_TIMER through the queue */
static bool timer_window(vb_i32 hwnd);
static void timer_unqueue(vb_i32 hwnd, vb_i32 id);
static vb_i64 u_SetTimer(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 hwnd = (vb_i32)A(&a[0]), id = (vb_i32)A(&a[1]), ms = (vb_i32)A(&a[2]);
    vb_i64 proc = A(&a[3]);
    if (!proc && timer_window(hwnd)) ;          /* (no TimerProc: WM_TIMER to the window's procedure) */
    else if (!vb_callback_ok(proc)) return 0;   /* a TimerProc that is no AddressOf of the program (or its thunk) */
    static vb_i32 next_id = 1;
    if (!hwnd || !id) id = 0x4000 + next_id++;   /* SetTimer(0, 0, ...): a new timer number */
    auto old = api_timers.find(id);
    if (old != api_timers.end()) { old->second->stop(); old->second->deleteLater(); api_timers.erase(old); }
    auto *t = new QTimer();
    t->setInterval(std::max(1, ms));
    QObject::connect(t, &QTimer::timeout, [hwnd, id, proc]() {
        if (timer_fire(hwnd, id, proc)) return;
        vb_i32 args[4] = { hwnd, 0x113, id, (vb_i32)QDateTime::currentMSecsSinceEpoch() };   /* WM_TIMER */
        vb_callback(proc, 4, args);
        if (vb_errpend) vb_unhandled();
    });
    t->start();
    api_timers[id] = t;
    return id;
}
static vb_i64 u_KillTimer(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    timer_unqueue((vb_i32)A(&a[0]), (vb_i32)A(&a[1]));
    auto it = api_timers.find((vb_i32)A(&a[1]));
    if (it == api_timers.end()) return 0;
    it->second->stop();
    it->second->deleteLater();
    api_timers.erase(it);
    return 1;
}

#include "winapi_gui.inc"

/* a Picture over a bitmap of the program (Phase 48: dafhi's programs - CreateDIBSection, OleCreatePictureIndirect,
   Form.Picture = it, GetObject(Form.Picture) for bmBits, the bits written through a SAFEARRAY, Refresh / Cls) */
static bool pic_gdi(Pic *p)
{
    if (!p || !p->gdi) return false;
    GdiObj *o = gdi_of(p->gdi);
    return o && o->type == 3 && o->bmp;
}
static void pic_sync(Pic *p)
{
    if (!pic_gdi(p)) return;
    Gfx *b = gdi_of(p->gdi)->bmp;
    dib_in(b);
    if (b->img.cacheKey() != p->img.cacheKey()) p->img = b->img;
}
static void pic_gdi_drop(Pic *p)
{
    if (!p || !p->own || !pic_gdi(p)) return;
    for (auto &d : dcs) if (d.second.bitmap == p->gdi) return;   /* (selected into a DC: Windows keeps it too) */
    auto it = gdi.find(p->gdi);
    if (it->second.bmp) dib_forget(it->second.bmp);
    delete it->second.bmp;
    gdi.erase(it);
    p->gdi = 0;
}
static bool gfx_picsync(Gfx *g)
{
    if (!g->picdib) return false;
    GdiObj *o = gdi_of(g->picdib);
    if (!o || o->type != 3 || !o->bmp) { g->picdib = 0; return false; }
    dib_in(o->bmp);
    if (o->bmp->img.cacheKey() == g->pic.cacheKey()) return false;
    g->pic = o->bmp->img;
    return true;
}

/* AppActivate title: a form of the program whose caption is the title (or starts with it), then a window of another
   program (otherwnd.inc, Phase 38: also by its task ID); none: error 5 */
static void appactivate_hook(vbs title)
{
    QString t = qs(title);
    for (vbobj f : loaded_forms) {
        QWidget *w = fstate(f)->w;
        if (w && (w->windowTitle().compare(t, Qt::CaseInsensitive) == 0 || w->windowTitle().startsWith(t, Qt::CaseInsensitive))) {
            w->raise(); w->activateWindow();
            return;
        }
    }
    if (!appactivate_other(t)) vb_raise(5);
}

#include "screencap.inc"                        /* (the screen and the input of the desktop on Linux: Phase 59) */
static vb_apiext dx8_api(const char *lib, const char *name);   /* dx8.inc: the procedures of dx8vb.dll (Phase 20) */
#if !defined(_WIN32) || defined(_WIN64)
static vb_apiext d3d_api(const char *lib, const char *name);    /* (d3d11.inc: d3d11, dxgi, d3dcompiler_47, Phase 58;
                                                                   64-bit Windows: Phase 58b) */
#endif
static vb_apiext api_hook(const char *lib, const char *name)
{
#ifndef _WIN32
    if (vb_apiext f = sc_api(lib, name)) return f;
#endif
    if (vb_apiext f = gui_api(lib, name)) return f;
#if !defined(_WIN32) || defined(_WIN64)
    if (vb_apiext f = d3d_api(lib, name)) return f;
#endif
    if (vb_apiext f = dx8_api(lib, name)) return f;
    if (!strcmp(lib, "gdi32")) {
        static const struct { const char *n; vb_apiext f; } t[] = {
            { "BitBlt", g_BitBlt }, { "StretchBlt", g_StretchBlt }, { "GetPixel", g_GetPixel },
            { "SetPixel", g_SetPixel }, { "SetPixelV", g_SetPixel }, { "GetDeviceCaps", g_GetDeviceCaps } };
        for (auto &e : t)
            if (!strcmp(e.n, name)) {
#ifdef _WIN32
                return win_gdi_fwd("gdi32", e.n, e.f);   /* (DCs of Windows: Windows' own - CreateDC of "\\.\DISPLAY1",
                                                            wqweto's VbVncServer, Phase 59) */
#else
                return e.f;
#endif
            }
        return nullptr;
    }
    if (strcmp(lib, "user32")) return nullptr;
#ifdef _WIN32
    /* (Phase 59) the real pointer of Windows: VB6's SetCursorPos / GetCursorPos / mouse_event move and read it on the
       whole desktop (wqweto's VbVncServer: the pointer of its client), not only over the program's forms */
    if (!strcmp(name, "SetCursorPos") || !strcmp(name, "GetCursorPos") || !strcmp(name, "mouse_event")) return nullptr;
#endif
    static const struct { const char *n; vb_apiext f; } t2[] = {
        { "GetSystemMetrics", u_GetSystemMetrics }, { "GetDesktopWindow", u_GetDesktopWindow },
        { "GetDC", u_GetDC }, { "GetWindowDC", u_GetDC }, { "ReleaseDC", u_ReleaseDC },
        { "MessageBeep", u_MessageBeep }, { "SetWindowPos", u_SetWindowPos }, { "GetMenu", u_GetMenu },
        { "GetSubMenu", u_GetSubMenu }, { "GetMenuItemCount", u_GetMenuItemCount },
        { "TrackPopupMenu", u_TrackPopupMenu }, { "SetTimer", u_SetTimer }, { "KillTimer", u_KillTimer } };
    for (auto &e : t2) if (!strcmp(e.n, name)) return e.f;
#ifdef _WIN32
    /* (Phase 62b) the items of the forms' menus (Linux: apimenu.inc); a menu of Windows goes to user32 */
    static const struct { const char *n; vb_apiext f; } t3[] = {
        { "GetMenuStringA", u_GetMenuStringFA }, { "GetMenuString", u_GetMenuStringFA }, { "GetMenuStringW", u_GetMenuStringFW },
        { "GetMenuState", u_GetMenuStateF }, { "GetMenuItemID", u_GetMenuItemIDF } };
    for (auto &e : t3) if (!strcmp(e.n, name)) return e.f;
#endif
    static const struct { const char *n; vb_apiext f; } t[] = {
        { "SetCursorPos", u_SetCursorPos }, { "GetCursorPos", u_GetCursorPos }, { "ClientToScreen", u_ClientToScreen },
        { "ScreenToClient", u_ScreenToClient }, { "MapWindowPoints", u_MapWindowPoints }, { "GetWindowRect", u_GetWindowRect }, { "GetClientRect", u_GetClientRect },
        { "mouse_event", u_mouse_event }, { "GetDoubleClickTime", u_GetDoubleClickTime },
        { "GetActiveWindow", u_GetActiveWindow }, { "GetForegroundWindow", u_GetActiveWindow } };
    for (auto &e : t) if (!strcmp(e.n, name)) return e.f;
    return nullptr;
}

extern "C" vbobj vbf_forms(void)
{
    return make_coll(loaded_forms);
}

/* the user moves the focus (mouse, Tab): VB6 events as with SetFocus */
static void on_focus_changed(QWidget *, QWidget *now)
{
    if (!now) return;
    ole_focus_moved(now);                       /* an OLE object in place leaves when another control takes the focus */
    FormState *st = form_of_widget(now);
    if (!st || !st->loaded) return;
    Ctl *c = ctl_of_widget(now);
    if (c && c->form && c->form != st && c->form->host) {   /* a control in a user control: the user control */
        Ctl *inner = c;
        Ctl *h = c->form->host;
        if (h->form != st) return;
        if (h->self == st->focus) {             /* from one of its controls to another */
            FormState *us = c->form;
            vbobj was = us->focus;
            if (was == inner->self) return;
            us->focus = inner->self;
            vbobj now_in = inner->self;
            if (was) vb_oaddref(was);
            vb_oaddref(now_in);
            post([was, now_in]() {
                if (was) { Ctl *w = C(was); if (w && w->form) fire_ctl(w, "lostfocus"); vb_orelease(was); }
                Ctl *n = C(now_in); if (n && n->form) fire_ctl(n, "gotfocus");
                vb_orelease(now_in);
            });
            return;
        }
        c->form->focus = inner->self;           /* the one the user chose */
        focus_to(st, h, true, true);
        return;
    }
    if (c && c->form == st && c->self != st->focus) focus_to(st, c, true, true);
}

static void install_filters()
{
    static KeyFilter filter;
    app->installEventFilter(&filter);
    QObject::connect(app, &QApplication::focusChanged, on_focus_changed);
}

/* the background work of the runtime's libraries (lib.c vb_idle_run: RDS's asynchronous Refresh): a timer of the
 * event loop asks it while something waits */
static QTimer *idle_timer;
static void idle_wake(void)
{
    if (!app) return;
    if (!idle_timer) {
        idle_timer = new QTimer();
        idle_timer->setInterval(20);
        QObject::connect(idle_timer, &QTimer::timeout, []() { if (!vb_idle_run()) idle_timer->stop(); });
    }
    if (!idle_timer->isActive()) idle_timer->start();
}
static void monkey_start();
static void doevents_hook(void)
{
    /* the robot: also a program that never gets to the event loop (Do ... DoEvents ... Loop in Form_Load) */
    if (app && monkey_on && !loaded_forms.empty()) monkey_start();
    if (app) QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    flush_pending();
}

extern "C" void vbf_start(vbobj form) { form_show(form, 0); }

/* a program without forms that uses Screen, Clipboard or pictures: links this file (and its hooks) */
extern "C" void vbf_use(void) {}

/* ---------------------------------------------------------------- the test robot (VBRT_MONKEY=1)
 * LinBASIC Studio's own check of a program: it clicks every button, option, check box and menu
 * item of the forms that are open, one by one (the modal form first, the buttons that end the
 * program never), answers MsgBox with the first button, and writes every action and every
 * run-time error to stderr - an error does not end the program. */
std::vector<vbobj> modal_stack;
static QString monkey_doing;
static void monkey_log(const QString &what)
{
    fprintf(stderr, "monkey: %s\n", what.toUtf8().constData());
    fflush(stderr);
}
static int monkey_error(vb_i32 n, const char *d)
{
    if (!monkey_on) return 0;
    monkey_log(QString("ERROR %1 (%2) at %3 during %4").arg(n).arg(QString::fromUtf8(d)).arg(QString::fromUtf8(vb_where())).arg(monkey_doing));
    return 1;
}
static int monkey_compile_error(const char *m)
{
    if (!monkey_on) return 0;
    monkey_log(QString("COMPILE ERROR (%1) at %2 during %3").arg(QString::fromUtf8(m)).arg(QString::fromUtf8(vb_where())).arg(monkey_doing));
    return 1;
}
static QString plain_caption(const QString &c) { QString t = c; t.remove('&'); return t.trimmed().toLower().remove('.'); }
static bool ends_program(const QString &cap)
{
    static const QStringList w = { "exit", "quit", "end", "e&xit" };
    return w.contains(cap) || cap.startsWith("exit ") || cap.startsWith("quit ");
}
static bool dismisses(const QString &cap)
{
    static const QStringList w = { "ok", "cancel", "close", "done", "return", "back" };
    return w.contains(cap);
}
/* what was done: Form.Control(index) and its caption - a button whose caption changed (Start / Stop) is
 * new; a second instance of a form (File > New) is not */
static std::set<std::string> monkey_done;
/* the action runs after the timer's slot has returned: a Click that shows a modal form or loops
 * with DoEvents does not stop the robot (Qt does not run a timer's slot inside itself) */
static void monkey_later(std::function<void()> f) { QTimer::singleShot(0, app, std::move(f)); }
/* a menu item can be clicked when every menu above it is visible and enabled */
static bool menu_reachable(FormState *st, Ctl *c)
{
    for (int depth = 0; depth < 10; depth++) {
        Ctl *up = nullptr;
        for (vbobj o : st->ctls) {
            Ctl *m = C(o);
            if (m && m->kind == K_MENU && m->menu && m->menu->actions().contains(c->act)) { up = m; break; }
        }
        if (!up) return true;
        if (!up->enabled || !up->visible) return false;
        c = up;
    }
    return true;
}
static int monkey_idle;
/* a control array: the robot tries its first elements only (a grid of 300 buttons kept the robot busy past its
 * 45 seconds and the program counted as HANG: minesweeper, sudoku, dynamic buttons) */
static const int MONKEY_ARRAY_MAX = 6;
static std::map<std::string, int> monkey_arr;
static void monkey_took(const QString &fname, Ctl *c)
{
    if (c->index >= 0) monkey_arr[(fname + "." + c->name).toStdString()]++;
}
static bool monkey_try(vbobj form, bool dismiss_ok, bool main_form)
{
    FormState *st = fstate(form);
    if (!st->loaded) return false;
    QString fname = QString::fromUtf8(formdef(form)->name);
    for (vbobj co : st->ctls) {
        Ctl *c = C(co);
        if (!c || !c->enabled || !c->visible) continue;
        if (!st->visible && c->kind != K_MENU) continue;    /* a hidden form: its menus (PopupMenu) */
        QString cap = plain_caption(c->caption), lname = c->name.toLower();
        if (ends_program(cap) || lname.contains("exit") || lname.contains("quit")) continue;
        bool dism = dismisses(cap);
        if (dism != dismiss_ok) continue;
        if (dism && main_form) continue;
        QString who = fname + "." + c->name + (c->index >= 0 ? QString("(%1)").arg(c->index) : QString());
        std::string key = (who + "|" + c->caption).toStdString();
        if (monkey_done.count(key)) continue;
        if (c->index >= 0 && monkey_arr[(fname + "." + c->name).toStdString()] >= MONKEY_ARRAY_MAX) continue;
        if (c->kind == K_MENU) {
            if (!c->act || c->menu || !c->act->isEnabled() || cap == "-" || cap.isEmpty() || !menu_reachable(st, c)) continue;
            monkey_done.insert(key); monkey_took(fname, c);
            monkey_doing = who + " [menu " + c->caption + "]";
            monkey_log("click " + monkey_doing);
            QPointer<QAction> a = c->act;
            monkey_later([a] { if (a) a->trigger(); });
            return true;
        }
        if (c->kind == K_COMMAND || c->kind == K_CHECK || c->kind == K_OPTION) {
            auto *b = qobject_cast<QAbstractButton *>(c->w.data());
            if (!b || !b->isVisibleTo(st->w)) continue;
            monkey_done.insert(key); monkey_took(fname, c);
            monkey_doing = who + " [" + c->caption + "]";
            monkey_log("click " + monkey_doing);
            QPointer<QAbstractButton> pb = b;
            monkey_later([pb] { if (pb) pb->click(); });
            return true;
        }
        if (c->kind == K_TEXT && c->w && c->w->isVisibleTo(st->w) && get_text(c).isEmpty()) {
            auto *le = qobject_cast<QLineEdit *>(c->w.data());
            auto *pe = qobject_cast<QPlainTextEdit *>(c->w.data());
            if ((le && le->isReadOnly()) || (pe && pe->isReadOnly())) continue;
            monkey_done.insert(key); monkey_took(fname, c);            /* an empty text box gets "1": buttons that wait for text */
            monkey_doing = who + " [type 1]";
            monkey_log("type " + monkey_doing);
            vbobj self = c->self;
            monkey_later([self] { Ctl *x = C(self); if (x && x->form) { set_text(x, "1", true); } });
            return true;
        }
        if (c->kind == K_OCX && c->w && c->w->isVisibleTo(st->w)) {
            /* the parts of an .ocx control the user clicks: Toolbar buttons, tabs, the first nodes and items */
            std::vector<std::pair<QString, std::function<void()>>> parts;
            for (auto *tb : c->w->findChildren<QToolButton *>()) {
                if (!tb->isVisible() || !tb->isEnabled()) continue;
                QString t = tb->text().isEmpty() ? tb->toolTip() : tb->text();
                QPointer<QToolButton> p = tb;
                parts.push_back({"button " + t + QString::number(parts.size()), [p] { if (p) p->click(); }});
            }
            for (auto *bar : c->w->findChildren<QTabBar *>()) {
                QPointer<QTabBar> p = bar;
                for (int i = 0; i < bar->count(); i++)
                    if (bar->isTabEnabled(i)) parts.push_back({"tab " + bar->tabText(i), [p, i] { if (p) p->setCurrentIndex(i); }});
            }
            for (auto *tw : c->w->findChildren<QTreeWidget *>()) {
                if (!tw->isVisible()) continue;
                QPointer<QTreeWidget> p = tw;
                for (int i = 0; i < std::min(5, tw->topLevelItemCount()); i++)
                    parts.push_back({"item " + tw->topLevelItem(i)->text(0), [p, i] {
                        if (!p || i >= p->topLevelItemCount()) return;
                        QTreeWidgetItem *it = p->topLevelItem(i); p->setCurrentItem(it); emit p->itemClicked(it, 0); }});
            }
            for (auto *lw : c->w->findChildren<QListWidget *>()) {
                if (!lw->isVisible()) continue;
                QPointer<QListWidget> p = lw;
                for (int i = 0; i < std::min(5, lw->count()); i++)
                    parts.push_back({"item " + lw->item(i)->text(), [p, i] {
                        if (!p || i >= p->count()) return;
                        p->setCurrentRow(i); emit p->itemClicked(p->item(i)); }});
            }
            for (auto &pt : parts) {
                std::string k = (who + "|" + pt.first).toStdString();
                if (monkey_done.count(k)) continue;
                monkey_done.insert(k); monkey_took(fname, c);
                monkey_doing = who + " [" + pt.first + "]";
                monkey_log("click " + monkey_doing);
                monkey_later(pt.second);
                return true;
            }
            continue;
        }
        if ((c->kind == K_LIST || c->kind == K_COMBO || c->kind == K_FILE || c->kind == K_DIR) && list_count(c) > 0) {
            monkey_done.insert(key); monkey_took(fname, c);
            int i = std::min(1, list_count(c) - 1);
            monkey_doing = who + QString(" [select %1]").arg(i);
            monkey_log("click " + monkey_doing);
            QPointer<QWidget> w = c->w;
            Ctl *cc = c;
            monkey_later([w, cc, i] {
                if (!w) return;
                if (auto *lw = LW(cc)) { lw->setCurrentRow(i); if (lw->item(i)) emit lw->itemClicked(lw->item(i)); }
                else if (auto *cb = CB(cc)) { cb->setCurrentIndex(i); emit cb->activated(i); }
            });
            return true;
        }
    }
    return false;
}
/* pictures of the forms that are open (VBRT_MONKEY_SHOTS=folder) */
static void monkey_shots(const char *when)
{
    const char *dir = getenv("VBRT_MONKEY_SHOTS");
    if (!dir) return;
    for (vbobj f : loaded_forms) {
        FormState *st = fstate(f);
        if (!st->visible || !st->w) continue;
        QWidget *top = st->w->window();
        top->grab().save(QString("%1/%2-%3.png").arg(QString::fromUtf8(dir), QString::fromUtf8(formdef(f)->name), when));
    }
}
static void monkey_step()
{
    if (!monkey_on) return;
    static int steps;
    if (++steps == 3) monkey_shots("start");
    std::vector<vbobj> forms;
    if (!modal_stack.empty()) forms.push_back(modal_stack.back());
    else for (auto it = loaded_forms.rbegin(); it != loaded_forms.rend(); ++it) forms.push_back(*it);
    vbobj main_form = loaded_forms.empty() ? nullptr : loaded_forms.front();
    for (vbobj f : forms) if (monkey_try(f, false, f == main_form)) { monkey_idle = 0; return; }
    for (vbobj f : forms) if (f != main_form && monkey_try(f, true, false)) { monkey_idle = 0; return; }
    if (!modal_stack.empty()) {                 /* a modal form with nothing more to do: close it */
        vbobj f = modal_stack.back();
        /* a modal form that hid itself (Hide in its OK button: its loop ends after this event) is not closed - the
           program goes on with it (robot p48: derio's Sudoku, FLoad) */
        if (FormState *ms = fstate(f)) if (!ms->visible && ++monkey_idle < 8) return;
        /* a form that will not unload (Cancel in QueryUnload, or it loads itself again) kept the robot unloading
         * it until the 45 seconds were over (robot: super error handler, puzzle game): Hide it (that ends a modal
         * Show too), and at last the end of the run */
        static vbobj last; static int tries;
        tries = (f == last) ? tries + 1 : 1; last = f;
        if (tries > 6) {
            monkey_log("modal form " + QString::fromUtf8(formdef(f)->name) + " does not close: done");
            monkey_shots("end");
            monkey_log("done");
            fflush(stdout);
            std::_Exit(0);
        }
        if (tries > 3) {
            monkey_log("hide " + QString::fromUtf8(formdef(f)->name));
            vb_oaddref(f);                      /* (the program may let it go before: robot p48, use after free) */
            monkey_later([f] { if (std::find(loaded_forms.begin(), loaded_forms.end(), f) != loaded_forms.end()) form_hide(f);
                               vb_orelease(f); });
            return;
        }
        monkey_log("unload " + QString::fromUtf8(formdef(f)->name));
        vb_oaddref(f);                          /* (Unload + Set Nothing of the program first: robot p48 PalMaker) */
        monkey_later([f] { if (std::find(loaded_forms.begin(), loaded_forms.end(), f) != loaded_forms.end()) unload_form(f, 0);
                           vb_orelease(f); });
        return;
    }
    if (++monkey_idle >= 8) {
        monkey_shots("end");
        monkey_log("done");
        fflush(stdout);
        std::_Exit(0);
    }
}
static void monkey_start()
{
    static bool started;
    if (started) return;                        /* (from vbf_run, or from a DoEvents loop in Form_Load) */
    started = true;
    monkey_on = true;
    vb_unhandled_hook = monkey_error;
    auto *t = new QTimer(app);
    QObject::connect(t, &QTimer::timeout, monkey_step);
    t->start(150);
}

/* a program started on its own (not in the IDE, not the robot): VB6's error box, then the end */
static int error_box(vb_i32 n, const char *d)
{
    if (!app || getenv("VBRT_NO_ERRBOX") || getenv("VBRT_DEBUG")) return 0;
    vb_i32 m = vb_mark();
    QString title = qs(vb_app_title());        /* VB6: App.Title (h1: "H1"), not the name Qt has ("vbapp") */
    vb_release(m);
    QMessageBox::warning(dialog_parent(), title,       /* VB6's made program: the exclamation mark (h1, H-3) */ QString("Run-time error '%1':\n\n%2").arg(n).arg(QString::fromUtf8(d)));
    return 0;
}

static QString first_upper(QString s) { if (!s.isEmpty()) s[0] = s[0].toUpper(); return s; }
/* Compile On Demand: VB6's box "Compile error:" (a --debug program started on its own), then the end */
static int compile_box(const char *m)
{
    if (!app || getenv("VBRT_NO_ERRBOX") || getenv("VBRT_DEBUG")) return 0;
    vb_i32 mk = vb_mark();
    QString title = qs(vb_app_title());
    vb_release(mk);
    QMessageBox::critical(dialog_parent(), title, QString("Compile error:\n\n%1").arg(first_upper(QString::fromUtf8(m))));
    return 0;
}

/* VBRT_SCREENSHOT=file.png: a picture of the program's forms after VBRT_SCREENSHOT_DELAY ms (default 1500),
 * then the program ends (pictures for documentation; the active form, or each form as file-<Form>.png) */
static void screenshot_start(const char *file)
{
    const char *d = getenv("VBRT_SCREENSHOT_DELAY");
    QString path = QString::fromUtf8(file);
    QTimer::singleShot(d ? atoi(d) : 1500, app, [path]() {
        std::vector<vbobj> shown;
        for (vbobj f : loaded_forms) if (fstate(f)->visible && fstate(f)->w) shown.push_back(f);
        for (vbobj f : shown) {
            QString out = path;
            if (shown.size() > 1 && f != active_form) {
                int dot = out.lastIndexOf('.');
                out.insert(dot < 0 ? out.size() : dot, QString("-") + QString::fromUtf8(formdef(f)->name));
            }
            fstate(f)->w->window()->grab().save(out);
        }
        fflush(stdout);
        std::_Exit(0);
    });
}

extern "C" void vbf_run(void)
{
    vb_doevents_hook = doevents_hook;
    if (loaded_forms.empty() || !app) return;
    if (getenv("VBRT_MONKEY")) monkey_start();
    else if (const char *shot = getenv("VBRT_SCREENSHOT")) screenshot_start(shot);
    spy_start();
    running = true;
    app->exec();
    running = false;
}

#include "ocx.inc"
#include "wless.inc"
#include "uctl.inc"
#include "propstream.inc"
#include "uctl_async.inc"
#include "udoc.inc"
#include "dhtml.inc"                     /* the host of a DHTML Application (Phase 61) */
#include "data.inc"
#include "report.inc"
#include "ocx_data.inc"
#include "ocx_rdc.inc"
#include "ocx_drep.inc"
#include "help.inc"
#include "ole.inc"
#include "dde.inc"
#include "dx.inc"
#include "shellimg.inc"
#include "shellns.inc"
#include "d3d11.inc"
#include "shellops.inc"
#include "shellsrch.inc"
#include "realdc.inc"
#include "ocxhost.inc"
#include "ppghost.inc"
#include "ucdesign.inc"
#include "printer.inc"
#include "spy.inc"

/* a form under a modal one: its window disabled as VB6 does it (EnableWindow), for the Declares of user32 on
   Windows (IsWindowEnabled); the input is blocked by the modality of Qt on every system */
static bool native_frame_pos(QWidget *w, int *x, int *y)
{
#ifdef _WIN32
    if (!w || !w->isWindow() || !w->testAttribute(Qt::WA_WState_Created)) return false;
    HWND h = (HWND)w->winId();
    RECT r;
    if (::IsIconic(h) || ::IsZoomed(h) || !::GetWindowRect(h, &r)) return false;
    *x = r.left; *y = r.top;
    return true;
#else
    (void)w; (void)x; (void)y;
    return false;
#endif
}

static void native_frame_move(QWidget *w, int x, int y)
{
#ifdef _WIN32
    w->winId();
    ::SetWindowPos((HWND)w->winId(), nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
#else
    w->move(x, y);
#endif
}

static void modal_native_enable(QWidget *w, bool on)
{
#ifdef _WIN32
    if (w && w->isWindow() && w->testAttribute(Qt::WA_WState_Created)) ::EnableWindow((HWND)w->winId(), on ? TRUE : FALSE);
#else
    (void)w; (void)on;
#endif
}

#ifndef _WIN32
/* the timer of Winsock's WSAAsyncSelect (dll.c wsock.inc: the FD_* messages, Phase 36) */
static void ws_timer_hook(int on)
{
    static QTimer *t;
    if (!t) {
        if (!on) return;
        t = new QTimer();
        QObject::connect(t, &QTimer::timeout, []() { vb_ws_poll(); });
    }
    if (on && !t->isActive()) t->start(10);
    else if (!on) t->stop();
}
#endif

static struct Init {
    Init()
    {
        vb_doevents_hook = doevents_hook; vb_sendkeys_hook = sendkeys_hook; vb_appactivate_hook = appactivate_hook;
        vb_idle_wake_hook = idle_wake;
#ifndef _WIN32
        vb_createobject_hook = ieapp_create;     /* InternetExplorer.Application (ocx_web.inc, Phase 34) */
#endif
        vb_loadpicture_hook = loadpicture_hook; vb_savepicture_hook = savepicture_hook; vb_picture_data_hook = picture_data_hook;
        vb_msgbox_hook = msgbox_hook; vb_inputbox_hook = inputbox_hook;
        vb_api_hook = api_hook;
#ifndef _WIN32
        vb_api_first = shellops_first;           /* (20.20: the shell's file operations, drag and drop, clipboard) */
        vb_ws_timer_hook = ws_timer_hook;
        vb_ownif_nslots = d3_nslots_chain;
#endif
        vb_ds_changed_ctls_hook = ds_changed_ctls;
        vb_obj_inner = uctl_inner;
#ifndef _WIN32
        vb_comhost_started_hook = comhost_watch;
        vb_objptr_hook = imlo_objptr;
        vb_vtcall_hook = d3_vtcall_chain;        /* (Direct3D 11 of d3d11.inc, then the shell's objects) */
        vb_ownif_rawobj = d3_rawobj;
        vb_typeof_hook = d3_typeof;
        vb_com_class_hook = shell_com_class;
#else
        vb_hwnd_foreign = hwnd_foreign;
        vb_native_target_hook = rdc_mark_native;
        vb_postq_take = postq_take;              /* (the program's posts to its windows for user32's PeekMessage) */
        vb_postq_dispatch = postq_dispatch;
#if defined(_WIN64)
        vb_syswnd_create = syswnd_create_hook;
        vb_ownif_nslots = d3_nslots;             /* (Direct3D 11 of d3d11.inc: VBD3D11's 32-bit records, Phase 58b) */
        vb_vtcall_hook = d3_vtcall;
        vb_ownif_rawobj = d3_rawobj;
        vb_typeof_hook = d3_typeof;
#endif
#endif
        monkey_on = getenv("VBRT_MONKEY") != nullptr;
        vb_unhandled_hook = monkey_on ? monkey_error : error_box;
        vb_compile_hook = monkey_on ? monkey_compile_error : compile_box;
    }
} init_hook;

/* (a debugger's view of the windows: gdb "call lbf_dump_widgets()" - each widget, its class, place, visibility) */
static void dump_widget(QWidget *w, int depth)
{
    QRect g = w->geometry();
    fprintf(stderr, "%*s%s %s %d,%d %dx%d%s hwnd=%d\n", depth * 2, "", w->metaObject()->className(),
            w->objectName().toUtf8().constData(), g.x(), g.y(), g.width(), g.height(), w->isVisible() ? "" : " hidden",
            w->property("vbhwnd").isValid() ? w->property("vbhwnd").toInt() : 0);
    for (QObject *o : w->children())
        if (auto *c = qobject_cast<QWidget *>(o)) dump_widget(c, depth + 1);
}
extern "C" void lbf_dump_widgets(void)
{
    for (QWidget *w : QApplication::topLevelWidgets()) if (w->isVisible()) dump_widget(w, 0);
    fflush(stderr);
}

#ifdef _WIN32
/* (Phase 62b) user32's menus (see u_GetMenu) */
static vb_i64 wm_GetMenu(vb_i64 hwnd) { return (vb_i64)(intptr_t)::GetMenu((HWND)(intptr_t)hwnd); }
static vb_i64 wm_GetSubMenu(vb_i64 h, int pos) { return (vb_i64)(intptr_t)::GetSubMenu((HMENU)(intptr_t)h, pos); }
static vb_i64 wm_GetMenuItemCount(vb_i64 h) { return ::GetMenuItemCount((HMENU)(intptr_t)h); }
static vb_i64 wm_GetMenuString(vb_i64 h, vb_u32 item, void *buf, int n, vb_u32 fl, bool wide)
{
    if (wide) return ::GetMenuStringW((HMENU)(intptr_t)h, item, (LPWSTR)buf, n, fl);
    return ::GetMenuStringA((HMENU)(intptr_t)h, item, (LPSTR)buf, n, fl);
}
static vb_i64 wm_GetMenuState(vb_i64 h, vb_u32 item, vb_u32 fl) { return (vb_i64)(vb_i32)::GetMenuState((HMENU)(intptr_t)h, item, fl); }
static vb_i64 wm_GetMenuItemID(vb_i64 h, int pos) { return (vb_i64)(vb_i32)::GetMenuItemID((HMENU)(intptr_t)h, pos); }
static vb_i64 wm_SendMessage(vb_i64 h, vb_u32 msg, vb_i64 wp, vb_i64 lp, bool post)
{
    if (post) return ::PostMessageW((HWND)(intptr_t)h, msg, (WPARAM)wp, (LPARAM)lp);
    return (vb_i64)::SendMessageW((HWND)(intptr_t)h, msg, (WPARAM)wp, (LPARAM)lp);
}
#endif
