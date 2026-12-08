/* printer.inc - the Printer object, the Printers collection and printing to the printers of the system (Phase 23):
 * Linux through CUPS (libcups.so.2, opened when it is there: no dependency), Windows through winspool and GDI, and the
 * runtime's own PDF printer ("LinBASIC PDF": the file $VBRT_PRINTER_FILE or <App.Path>/<EXEName>-printer.pdf, the
 * behaviour of the runtime before Phase 23). The Printer draws its pages as a PictureBox does (Gfx) at the printer's
 * resolution (at most 600 dpi); each page goes to the job when it ends (NewPage, EndDoc). What VB6 does was taken from
 * VB6 on Windows 7 with the Microsoft XPS Document Writer and the Fax printer (VB-TESTS/DEV-23 pr1 ... pr6):
 * - Printers(i): the printers of the system in the order of win.ini [Devices]; their objects answer the properties but
 *   not TextHeight / TextWidth / the methods (438); Printers(Count) 9, Printers("name") 13.
 * - the page in whole twips (Width 11906 for A4 at 600 dpi: 4961 pixels), ScaleWidth in pixels 11906 / 2.4.
 * - the properties are checked against the printer: a paper, bin, number of copies, duplex mode the driver does not
 *   have is error 380 (PaperSize 256 too); PrintQuality -1 ... -4 or > 0 is taken but reads the resolution; Zoom >= 1
 *   is taken, it reads 0 where the driver has no scaling; Width / Height = PaperSize 256 (the XPS Writer: Letter).
 * - within a page (after something was drawn) Orientation, PaperSize, Copies, Duplex, ColorMode, PrintQuality,
 *   PaperBin, Zoom, Width, Height are error 396 "'X' property cannot be set within a page".
 * - Page: 1 when a document starts, + 1 at NewPage and at EndDoc; KillDoc leaves it; EndDoc without a document 1.
 * - the default font of a printer: Arial 8.28 (69 pixels at 600 dpi); FontSize in whole pixels of the printer.
 * The environment: VBRT_PRINTERS=pdf (only the PDF printer: the test suites), =fake (the XPS Writer and the Fax of
 * the oracle, for the tests), VBRT_PRINTER=<name> (the default one), VBRT_PRINTER_OUTPUT=<file.pdf> (what would go to a
 * printer of the system is written there instead), VBRT_PRINTDLG=<answer> (the Print dialogs answer by themselves:
 * "cancel", "ok;copies=2;pages=2-5;orient=2;printer=Fax;collate;tofile").
 * Part of vbforms.cpp (after realdc.inc). Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifdef _WIN32
#include <winspool.h>
#else
#include <dlfcn.h>
#endif
#include <QTabWidget>
#include <QSpinBox>
#include <QTemporaryFile>

/* ---------------------------------------------------------------- the printers */
struct PrnPaper {
    int id = 9;                                 /* DMPAPER_ / vbPRPS (256: user defined) */
    double wmm = 210, hmm = 297;                /* the paper (portrait) */
    double ml = 0, mt = 0, mr = 0, mb = 0;      /* what cannot be printed at its edges, mm */
    QString media;                              /* CUPS: the PWG name */
};
struct PrnDev {
    QString name, port, driver = "winspool", location, comment, model;
    int kind = 0;                               /* 0 the PDF printer, 1 CUPS, 2 Windows, 3 a fake printer (tests) */
    bool loaded = false;                        /* the capabilities were asked for */
    int dpi = 600;                              /* its resolution */
    std::vector<PrnPaper> papers;
    int defpaper = 9;
    bool custom = false;                        /* takes any size (Width / Height) */
    int maxcopies = 9999, defcopies = 1;
    bool duplex = false, color = true;
    int defduplex = 1, defcolor = 2;
    std::vector<int> bins { 15 };
    int defbin = 15;
    bool zoom = false;                          /* scales (DM_SCALE) */
    int defquality = 0;                         /* what PrintQuality reads: the resolution (the PDF printer: -4) */
    int deforient = 1;
    bool isdefault = false;
#ifdef _WIN32
    std::vector<char> devmode;                  /* its DEVMODEW */
#endif
};
struct PrnSet {
    int orientation = 1, papersize = 9, copies = 1, duplex = 1, colormode = 2, paperbin = 15, zoom = 0;
    double cwmm = 0, chmm = 0;                  /* PaperSize 256: the size Width / Height asked for */
};
/* the page of a printer with its settings: pixels of the raster (at most 600 dpi) and whole twips */
struct PrnMetrics {
    int dpi = 600;                              /* of the raster */
    int physw = 0, physh = 0;                   /* the paper, pixels */
    int offx = 0, offy = 0;                     /* where the printable part begins */
    int horz = 0, vert = 0;                     /* the printable part */
    double wmm = 210, hmm = 297;                /* the paper as it lies (landscape: wide) */
};

static int prn_px(double mm, int dpi) { return (int)std::lround(mm / 25.4 * dpi); }
static int prn_tw(int px, int dpi) { return (int)std::lround((double)px * 1440 / dpi); }
static QString prn_paper_name(int id)
{
    if (id == 256) return "User-defined";
    QPageSize ps(QPageSize::id(id));
    return ps.isValid() && id ? ps.name() : QString("Paper %1").arg(id);
}
static PrnPaper prn_paper_of(int id)
{
    PrnPaper p; p.id = id;
    QPageSize ps(QPageSize::id(id));
    if (ps.isValid() && ps.id() != QPageSize::Custom) {
        QSizeF s = ps.size(QPageSize::Millimeter);
        p.wmm = s.width(); p.hmm = s.height();
    }
    return p;
}

#ifndef _WIN32
/* ---------------------------------------------------------------- CUPS (Linux), opened at run time */
struct CupsOpt { char *name, *value; };
struct CupsDest { char *name, *instance; int is_default; int num_options; CupsOpt *options; };
struct CupsSize { char media[128]; int width, length, bottom, left, right, top; };   /* hundredths of a mm */
static struct CupsApi {
    int state = 0;                              /* 0 not tried, 1 there, -1 not there */
    int (*getDests)(CupsDest **);
    void (*freeDests)(int, CupsDest *);
    const char *(*getOption)(const char *, int, CupsOpt *);
    void *(*copyDestInfo)(void *, CupsDest *);
    void (*freeDestInfo)(void *);
    int (*mediaCount)(void *, CupsDest *, void *, unsigned);
    int (*mediaByIndex)(void *, CupsDest *, void *, int, unsigned, CupsSize *);
    int (*mediaDefault)(void *, CupsDest *, void *, unsigned, CupsSize *);
    int (*checkSupported)(void *, CupsDest *, void *, const char *, const char *);
    void *(*findSupported)(void *, CupsDest *, void *, const char *);
    void *(*findDefault)(void *, CupsDest *, void *, const char *);
    int (*getRange)(void *, int, int *);
    int (*getResolution)(void *, int, int *, int *);
    int (*addOption)(const char *, const char *, int, CupsOpt **);
    void (*freeOptions)(int, CupsOpt *);
    int (*printFile)(const char *, const char *, const char *, int, CupsOpt *);
} cups;
static bool cups_open()
{
    if (cups.state) return cups.state > 0;
    cups.state = -1;
    void *h = dlopen("libcups.so.2", RTLD_LAZY);
    if (!h) return false;
    auto f = [&](const char *n) { return dlsym(h, n); };
#define CUPSF(m, n) cups.m = reinterpret_cast<decltype(cups.m)>(f(n)); if (!cups.m) return false
    CUPSF(getDests, "cupsGetDests"); CUPSF(freeDests, "cupsFreeDests"); CUPSF(getOption, "cupsGetOption");
    CUPSF(copyDestInfo, "cupsCopyDestInfo"); CUPSF(freeDestInfo, "cupsFreeDestInfo");
    CUPSF(mediaCount, "cupsGetDestMediaCount"); CUPSF(mediaByIndex, "cupsGetDestMediaByIndex");
    CUPSF(mediaDefault, "cupsGetDestMediaDefault"); CUPSF(checkSupported, "cupsCheckDestSupported");
    CUPSF(findSupported, "cupsFindDestSupported"); CUPSF(findDefault, "cupsFindDestDefault");
    CUPSF(getRange, "ippGetRange"); CUPSF(getResolution, "ippGetResolution");
    CUPSF(addOption, "cupsAddOption"); CUPSF(freeOptions, "cupsFreeOptions"); CUPSF(printFile, "cupsPrintFile");
#undef CUPSF
    cups.state = 1;
    return true;
}
static void cups_list(std::vector<PrnDev> &v)
{
    if (!cups_open()) return;
    CupsDest *d = nullptr;
    int n = cups.getDests(&d);
    for (int i = 0; i < n; i++) {
        if (d[i].instance) continue;            /* (lpoptions instances: the printer once) */
        PrnDev p;
        p.kind = 1;
        p.name = QString::fromUtf8(d[i].name);
        p.isdefault = d[i].is_default != 0;
        const char *s;
        if ((s = cups.getOption("printer-location", d[i].num_options, d[i].options))) p.location = QString::fromUtf8(s);
        if ((s = cups.getOption("printer-info", d[i].num_options, d[i].options))) p.comment = QString::fromUtf8(s);
        if ((s = cups.getOption("printer-make-and-model", d[i].num_options, d[i].options))) p.model = QString::fromUtf8(s);
        /* Port: the device of the queue (ipp://..., usb://...), or a port as Windows names them */
        if ((s = cups.getOption("device-uri", d[i].num_options, d[i].options)) && *s) p.port = QString::fromUtf8(s);
        else p.port = QString("Ne%1:").arg((int)v.size(), 2, 10, QChar('0'));
        v.push_back(p);
    }
    cups.freeDests(n, d);
}
/* the capabilities of a CUPS printer: its media (as DMPAPER numbers), resolution, copies, sides, colour */
static void cups_load(PrnDev &p)
{
    if (!cups_open()) return;
    CupsDest *d = nullptr;
    int n = cups.getDests(&d);
    QByteArray nm = p.name.toUtf8();
    for (int i = 0; i < n; i++) {
        if (d[i].instance || strcmp(d[i].name, nm.constData())) continue;
        void *info = cups.copyDestInfo(nullptr, &d[i]);
        if (!info) break;
        p.papers.clear();
        int mc = cups.mediaCount(nullptr, &d[i], info, 0);
        auto add = [&](const CupsSize &s) -> int {
            QPageSize ps(QSizeF(s.width / 100.0, s.length / 100.0), QPageSize::Millimeter, QString(), QPageSize::FuzzyMatch);
            int id = ps.isValid() ? ps.windowsId() : 0;
            if (!id || id == 256) return 0;
            for (auto &q : p.papers) if (q.id == id) return id;
            PrnPaper q; q.id = id; q.wmm = s.width / 100.0; q.hmm = s.length / 100.0;
            q.ml = s.left / 100.0; q.mt = s.top / 100.0; q.mr = s.right / 100.0; q.mb = s.bottom / 100.0;
            q.media = QString::fromUtf8(s.media);
            p.papers.push_back(q);
            return id;
        };
        for (int k = 0; k < mc; k++) { CupsSize s; if (cups.mediaByIndex(nullptr, &d[i], info, k, 0, &s)) add(s); }
        CupsSize s;
        if (cups.mediaDefault(nullptr, &d[i], info, 0, &s)) { int id = add(s); if (id) p.defpaper = id; }
        if (p.papers.empty()) { p.papers.push_back(prn_paper_of(9)); p.defpaper = 9; }
        bool hasdef = false;
        for (auto &q : p.papers) if (q.id == p.defpaper) hasdef = true;
        if (!hasdef) p.defpaper = p.papers[0].id;
        if (void *a = cups.findDefault(nullptr, &d[i], info, "printer-resolution")) {
            int y = 0, u = 0, x = cups.getResolution(a, 0, &y, &u);
            if (u == 4) x = (int)std::lround(x * 2.54);   /* IPP_RES_PER_CM */
            if (x > 0) p.dpi = x;
        }
        if (void *a = cups.findSupported(nullptr, &d[i], info, "copies")) {
            int up = 0; cups.getRange(a, 0, &up);
            if (up >= 1) p.maxcopies = up;
        } else p.maxcopies = 1;
        p.duplex = cups.checkSupported(nullptr, &d[i], info, "sides", "two-sided-long-edge") != 0;
        p.color = cups.checkSupported(nullptr, &d[i], info, "print-color-mode", "color") != 0;
        p.defcolor = p.color ? 2 : 1;
        p.bins = { 7, 15 }; p.defbin = 7;       /* (the trays of CUPS are not asked for: Auto and the form's source) */
        cups.freeDestInfo(info);
        break;
    }
    cups.freeDests(n, d);
    p.defquality = p.dpi;
}
#else
/* ---------------------------------------------------------------- winspool (Windows) */
static QString w2q(const wchar_t *s) { return QString::fromWCharArray(s); }
static void win_list(std::vector<PrnDev> &v)
{
    /* the printers in the order of win.ini [Devices], as VB6 has them: "name=winspool,Ne00:" */
    std::vector<wchar_t> keys(32768);
    DWORD n = GetProfileStringW(L"Devices", nullptr, L"", keys.data(), (DWORD)keys.size());
    wchar_t defb[1024] = L"";
    DWORD dl = 1024;
    QString def;
    if (GetDefaultPrinterW(defb, &dl)) def = w2q(defb);
    for (DWORD i = 0; i < n && keys[i]; ) {
        std::wstring k(&keys[i]);
        i += (DWORD)k.size() + 1;
        wchar_t val[512] = L"";
        GetProfileStringW(L"Devices", k.c_str(), L"", val, 512);
        PrnDev p;
        p.kind = 2;
        p.name = QString::fromStdWString(k);
        QStringList parts = w2q(val).split(',');
        if (parts.size() > 0 && !parts[0].isEmpty()) p.driver = parts[0];
        if (parts.size() > 1) p.port = parts[1];
        p.isdefault = p.name.compare(def, Qt::CaseInsensitive) == 0;
        v.push_back(p);
    }
}
static void win_load(PrnDev &p)
{
    std::wstring nm = p.name.toStdWString(), port = p.port.toStdWString();
    HANDLE h = nullptr;
    if (OpenPrinterW((LPWSTR)nm.c_str(), &h, nullptr)) {
        LONG sz = DocumentPropertiesW(nullptr, h, (LPWSTR)nm.c_str(), nullptr, nullptr, 0);
        if (sz > 0) {
            p.devmode.assign((size_t)sz, 0);
            if (DocumentPropertiesW(nullptr, h, (LPWSTR)nm.c_str(), (DEVMODEW *)p.devmode.data(), nullptr, DM_OUT_BUFFER) < 0)
                p.devmode.clear();
        }
        ClosePrinter(h);
    }
    int np = DeviceCapabilitiesW(nm.c_str(), port.c_str(), DC_PAPERS, nullptr, nullptr);
    if (np > 0) {
        std::vector<WORD> ids((size_t)np);
        std::vector<POINT> szs((size_t)np);
        DeviceCapabilitiesW(nm.c_str(), port.c_str(), DC_PAPERS, (LPWSTR)ids.data(), nullptr);
        DeviceCapabilitiesW(nm.c_str(), port.c_str(), DC_PAPERSIZE, (LPWSTR)szs.data(), nullptr);
        p.papers.clear();
        for (int i = 0; i < np; i++) {
            if (ids[(size_t)i] == DMPAPER_USER) { p.custom = true; continue; }
            PrnPaper q; q.id = ids[(size_t)i]; q.wmm = szs[(size_t)i].x / 10.0; q.hmm = szs[(size_t)i].y / 10.0;
            p.papers.push_back(q);
        }
    }
    int nb = DeviceCapabilitiesW(nm.c_str(), port.c_str(), DC_BINS, nullptr, nullptr);
    if (nb > 0) {
        std::vector<WORD> b((size_t)nb);
        DeviceCapabilitiesW(nm.c_str(), port.c_str(), DC_BINS, (LPWSTR)b.data(), nullptr);
        p.bins.assign(b.begin(), b.end());
    }
    int mc = DeviceCapabilitiesW(nm.c_str(), port.c_str(), DC_COPIES, nullptr, nullptr);
    p.maxcopies = mc > 0 ? mc : 1;
    p.duplex = DeviceCapabilitiesW(nm.c_str(), port.c_str(), DC_DUPLEX, nullptr, nullptr) == 1;
    p.color = DeviceCapabilitiesW(nm.c_str(), port.c_str(), DC_COLORDEVICE, nullptr, nullptr) == 1;
    p.defcopies = 0;                            /* (VB6: 0 when the driver's DEVMODE has no copies - the Fax) */
    if (!p.devmode.empty()) {
        const DEVMODEW *dm = (const DEVMODEW *)p.devmode.data();
        if (dm->dmFields & DM_ORIENTATION) p.deforient = dm->dmOrientation == DMORIENT_LANDSCAPE ? 2 : 1;
        if (dm->dmFields & DM_PAPERSIZE) p.defpaper = dm->dmPaperSize;
        if (dm->dmFields & DM_COPIES) p.defcopies = dm->dmCopies;
        if (dm->dmFields & DM_DUPLEX) p.defduplex = dm->dmDuplex;
        if (dm->dmFields & DM_COLOR) p.defcolor = dm->dmColor;
        if (dm->dmFields & DM_DEFAULTSOURCE) p.defbin = dm->dmDefaultSource;
        p.zoom = (dm->dmFields & DM_SCALE) != 0;
    }
    HDC ic = CreateICW(L"WINSPOOL", nm.c_str(), nullptr, p.devmode.empty() ? nullptr : (const DEVMODEW *)p.devmode.data());
    if (ic) { p.dpi = GetDeviceCaps(ic, LOGPIXELSX); DeleteDC(ic); }
    if (p.dpi <= 0) p.dpi = 600;
    p.defquality = p.dpi;
    if (p.papers.empty()) p.papers.push_back(prn_paper_of(p.defpaper ? p.defpaper : 9));
}
/* a DEVMODE of the printer with the settings of the program */
static std::vector<char> win_devmode(const PrnDev &p, const PrnSet &s)
{
    std::vector<char> v = p.devmode;
    if (v.empty()) return v;
    DEVMODEW *dm = (DEVMODEW *)v.data();
    dm->dmOrientation = (short)(s.orientation == 2 ? DMORIENT_LANDSCAPE : DMORIENT_PORTRAIT); dm->dmFields |= DM_ORIENTATION;
    dm->dmPaperSize = (short)s.papersize; dm->dmFields |= DM_PAPERSIZE;   /* (256: DMPAPER_USER alone, as VB6 - the
                                                                               XPS Writer then gives Letter, VB6 oracle pr1) */
    if (s.copies >= 1) { dm->dmCopies = (short)s.copies; dm->dmFields |= DM_COPIES; }
    if (p.duplex) { dm->dmDuplex = (short)s.duplex; dm->dmFields |= DM_DUPLEX; }
    dm->dmColor = (short)s.colormode; dm->dmFields |= DM_COLOR;
    dm->dmDefaultSource = (short)s.paperbin; dm->dmFields |= DM_DEFAULTSOURCE;
    if (p.zoom && s.zoom > 0) { dm->dmScale = (short)s.zoom; dm->dmFields |= DM_SCALE; }
    return v;
}
#endif

/* the fake printers of the tests (VBRT_PRINTERS=fake): the XPS Writer and the Fax of the oracle (DEV-23 pr1) */
static void fake_list(std::vector<PrnDev> &v)
{
    PrnDev x;
    x.kind = 3; x.name = "Microsoft XPS Document Writer"; x.port = "Ne00:"; x.dpi = 600; x.loaded = true;
    for (int id : { 1, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 20, 27, 28, 34 }) x.papers.push_back(prn_paper_of(id));
    x.defpaper = 9; x.maxcopies = 1; x.duplex = false; x.color = true; x.defcolor = 2; x.bins = { 15 }; x.defbin = 15;
    x.defquality = 600; x.isdefault = true; x.comment = ""; x.location = "";
    v.push_back(x);
    PrnDev f;
    f.kind = 3; f.name = "Fax"; f.port = "Ne01:"; f.dpi = 200; f.loaded = true;
    for (int id : { 1, 5, 9 }) f.papers.push_back(prn_paper_of(id));
    f.defpaper = 1; f.maxcopies = 1; f.defcopies = 0; f.duplex = false; f.color = false; f.defcolor = 1; f.bins = { 1 };
    f.defbin = 1; f.defquality = 200;
    v.push_back(f);
}
static QString prn_file()
{
    const char *e = getenv("VBRT_PRINTER_FILE");
    if (e && *e) return QString::fromUtf8(e);
    vb_i32 m = vb_mark();
    QString r = qs(vb_app_path()) + "/" + qs(vb_app_exename()) + "-printer.pdf";
    vb_release(m);
    return r;
}
static PrnDev prn_pdf_dev()
{
    PrnDev p;
    p.kind = 0; p.name = "LinBASIC PDF"; p.driver = "PDF"; p.port = prn_file(); p.dpi = 192; p.loaded = true;
    for (int id : { 1, 5, 7, 8, 9, 11, 13 }) p.papers.push_back(prn_paper_of(id));
    p.defpaper = 9; p.custom = true; p.defquality = -4; p.bins = { 15 }; p.defbin = 15; p.zoom = true;
    p.comment = "The printout as a PDF file";
    return p;
}
static QString prn_mode()
{
    const char *e = getenv("VBRT_PRINTERS");
    if (!e && getenv("VBRT_MONKEY")) return "pdf"; /* (the test robot never prints on a printer of the computer) */
    return e ? QString::fromLatin1(e).toLower() : QString();
}
static std::vector<PrnDev> prn_devlist;
static int prn_override = -1;                   /* the default printer after a Print dialog with PrinterDefault */
static std::vector<PrnDev> &prn_devs()
{
    static bool made = false;
    if (made) return prn_devlist;
    made = true;
    QString mode = prn_mode();
    if (mode == "fake") fake_list(prn_devlist);
    else if (mode != "pdf") {
#ifdef _WIN32
        win_list(prn_devlist);
#else
        cups_list(prn_devlist);
#endif
    }
    /* the PDF printer: always on Linux; on Windows (VB6's Printers has the printers of Windows only) with
       VBRT_PRINTER_FILE or when there is no printer */
    bool pdf = mode != "fake";
#ifdef _WIN32
    const char *pf = getenv("VBRT_PRINTER_FILE");
    if (!prn_devlist.empty() && !(pf && *pf) && mode != "pdf") pdf = false;
#endif
    if (pdf) prn_devlist.push_back(prn_pdf_dev());
    return prn_devlist;
}
static int prn_default()
{
    auto &v = prn_devs();
    if (prn_override >= 0 && prn_override < (int)v.size()) return prn_override;
    const char *want = getenv("VBRT_PRINTER");
    if (want && *want)
        for (size_t i = 0; i < v.size(); i++) if (v[i].name.compare(QString::fromUtf8(want), Qt::CaseInsensitive) == 0) return (int)i;
    const char *f = getenv("VBRT_PRINTER_FILE");
    if (f && *f && prn_mode() != "fake")
        for (size_t i = 0; i < v.size(); i++) if (v[i].kind == 0) return (int)i;
    for (size_t i = 0; i < v.size(); i++) if (v[i].isdefault) return (int)i;
    return v.empty() ? -1 : (int)v.size() - 1;  /* (none of the system: the PDF printer, the last one) */
}
static PrnDev &prn_dev(int i)
{
    auto &v = prn_devs();
    PrnDev &p = v[(size_t)std::max(0, std::min(i, (int)v.size() - 1))];
    if (!p.loaded) {
        p.loaded = true;
#ifdef _WIN32
        if (p.kind == 2) win_load(p);
#else
        if (p.kind == 1) cups_load(p);
#endif
    }
    return p;
}
static PrnSet prn_defaults(const PrnDev &p)
{
    PrnSet s;
    s.orientation = p.deforient; s.papersize = p.defpaper; s.copies = p.defcopies; s.duplex = p.defduplex;
    s.colormode = p.defcolor; s.paperbin = p.defbin; s.zoom = 0;
    return s;
}
static const PrnPaper *prn_find_paper(const PrnDev &p, int id)
{
    for (auto &q : p.papers) if (q.id == id) return &q;
    return nullptr;
}
static PrnMetrics prn_metrics(const PrnDev &p, const PrnSet &s)
{
    PrnMetrics m;
    m.dpi = std::min(p.dpi > 0 ? p.dpi : 600, 600);
    PrnPaper q;
    if (s.papersize == 256) {
        if (p.custom && s.cwmm > 0 && s.chmm > 0) { q.wmm = s.cwmm; q.hmm = s.chmm; }
        else q = prn_paper_of(1);               /* (the XPS Writer: a size it does not take is Letter) */
    } else if (const PrnPaper *f = prn_find_paper(p, s.papersize)) q = *f;
    else q = prn_paper_of(s.papersize);
#ifdef _WIN32
    if (p.kind == 2) {                          /* what the driver says */
        std::vector<char> dm = win_devmode(p, s);
        std::wstring nm = p.name.toStdWString();
        HDC ic = CreateICW(L"WINSPOOL", nm.c_str(), nullptr, dm.empty() ? nullptr : (const DEVMODEW *)dm.data());
        if (ic) {
            double k = (double)m.dpi / std::max(1, GetDeviceCaps(ic, LOGPIXELSX));
            m.physw = (int)std::lround(GetDeviceCaps(ic, PHYSICALWIDTH) * k);
            m.physh = (int)std::lround(GetDeviceCaps(ic, PHYSICALHEIGHT) * k);
            m.offx = (int)std::lround(GetDeviceCaps(ic, PHYSICALOFFSETX) * k);
            m.offy = (int)std::lround(GetDeviceCaps(ic, PHYSICALOFFSETY) * k);
            m.horz = (int)std::lround(GetDeviceCaps(ic, HORZRES) * k);
            m.vert = (int)std::lround(GetDeviceCaps(ic, VERTRES) * k);
            DeleteDC(ic);
            m.wmm = m.physw * 25.4 / m.dpi; m.hmm = m.physh * 25.4 / m.dpi;
            if (m.physw > 0 && m.horz > 0) return m;
        }
    }
#endif
    double w = q.wmm, h = q.hmm, ml = q.ml, mt = q.mt, mr = q.mr, mb = q.mb;
    if (s.orientation == 2) { std::swap(w, h); double t = ml; ml = mb; mb = mr; mr = mt; mt = t; }
    m.wmm = w; m.hmm = h;
    m.physw = prn_px(w, m.dpi); m.physh = prn_px(h, m.dpi);
    m.offx = prn_px(ml, m.dpi); m.offy = prn_px(mt, m.dpi);
    m.horz = std::max(1, m.physw - m.offx - prn_px(mr, m.dpi));
    m.vert = std::max(1, m.physh - m.offy - prn_px(mb, m.dpi));
    return m;
}

/* ---------------------------------------------------------------- a print job
 * The PDF printer, a CUPS printer and VBRT_PRINTER_OUTPUT: a PDF (for CUPS a temporary one that cupsPrintFile sends
 * when the document ends); Windows: a DC of the printer (StartDoc when the document starts, as VB6: the XPS Writer asks
 * for its file then), each page a StretchDIBits of the page's pixels. */
struct PrnJob {
    int dev = 0;
    PrnSet set;
    QString title, pdfpath, target;             /* target: the file the PDF goes to (empty: a CUPS printer) */
    QPdfWriter *pdf = nullptr;
    QPainter *painter = nullptr;
    int pages = 0;
    int inked = 0;                              /* pages with something on them */
#ifdef _WIN32
    HDC dc = nullptr;
#endif
};
static QString prn_output_env()
{
    const char *e = getenv("VBRT_PRINTER_OUTPUT");
    return e && *e ? QString::fromUtf8(e) : QString();
}
static QPageLayout prn_layout(const PrnMetrics &m)
{
    bool land = m.wmm > m.hmm;
    QPageSize ps(land ? QSizeF(m.hmm, m.wmm) : QSizeF(m.wmm, m.hmm), QPageSize::Millimeter, QString(), QPageSize::ExactMatch);
    return QPageLayout(ps, land ? QPageLayout::Landscape : QPageLayout::Portrait, QMarginsF(0, 0, 0, 0));
}
static PrnJob *job_begin(int dev, const PrnSet &s, const QString &title)
{
    PrnDev &p = prn_dev(dev);
    PrnJob *j = new PrnJob;
    j->dev = dev; j->set = s; j->title = title.isEmpty() ? QString("Document") : title;
    QString out = prn_output_env();
#ifdef _WIN32
    if (p.kind == 2 && out.isEmpty()) {
        std::vector<char> dm = win_devmode(p, s);
        std::wstring nm = p.name.toStdWString(), t = j->title.toStdWString();
        j->dc = CreateDCW(L"WINSPOOL", nm.c_str(), nullptr, dm.empty() ? nullptr : (const DEVMODEW *)dm.data());
        if (j->dc) {
            DOCINFOW di; memset(&di, 0, sizeof di);
            di.cbSize = sizeof di; di.lpszDocName = t.c_str();
            if (StartDocW(j->dc, &di) <= 0) { DeleteDC(j->dc); j->dc = nullptr; }
        }
        if (!j->dc) { delete j; vb_raise(482); return nullptr; }
        return j;
    }
#endif
    if (p.kind == 0) j->target = prn_file();
    else if (!out.isEmpty()) j->target = out;
    else if (p.kind == 3) j->target.clear();    /* a fake printer without VBRT_PRINTER_OUTPUT: nowhere */
    if (p.kind == 1 && out.isEmpty()) {
        QTemporaryFile tf(QDir::tempPath() + "/lbprint-XXXXXX.pdf");
        tf.setAutoRemove(false);
        if (tf.open()) { j->pdfpath = tf.fileName(); tf.close(); }
    } else j->pdfpath = j->target;
    return j;
}
/* the next page of the job: its layout first (the orientation / paper may change between pages) */
static QPainter *job_newpage(PrnJob *j, const PrnMetrics &m)
{
    if (j->pdfpath.isEmpty()) { j->pages++; return nullptr; }
    if (!j->pdf) {
        j->pdf = new QPdfWriter(j->pdfpath);
        j->pdf->setResolution(m.dpi);
        j->pdf->setTitle(j->title);
        j->pdf->setCreator("LinBASIC Studio");
        j->pdf->setPageLayout(prn_layout(m));
        j->painter = new QPainter(j->pdf);
    } else {
        j->pdf->setPageLayout(prn_layout(m));
        j->pdf->newPage();
    }
    j->pages++;
    return j->painter;
}
/* a page of pixels (the Printer, PrintForm): img is the printable part */
static void job_page(PrnJob *j, const QImage &img, const PrnMetrics &m, bool inked = true)
{
    if (!j) return;
    if (inked) j->inked++;
#ifdef _WIN32
    if (j->dc) {
        PrnDev &p = prn_dev(j->dev);
        if (j->pages) { std::vector<char> dm = win_devmode(p, j->set); if (!dm.empty()) ResetDCW(j->dc, (const DEVMODEW *)dm.data()); }
        StartPage(j->dc);
        QImage im = img.convertToFormat(QImage::Format_RGB32);
        BITMAPINFO bi; memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = im.width(); bi.bmiHeader.biHeight = -im.height();
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        SetStretchBltMode(j->dc, HALFTONE);
        StretchDIBits(j->dc, 0, 0, GetDeviceCaps(j->dc, HORZRES) * im.width() / std::max(1, m.horz),
                      GetDeviceCaps(j->dc, VERTRES) * im.height() / std::max(1, m.vert),
                      0, 0, im.width(), im.height(), im.constBits(), &bi, DIB_RGB_COLORS, SRCCOPY);
        EndPage(j->dc);
        j->pages++;
        return;
    }
#endif
    QPainter *p = job_newpage(j, m);
    if (p) p->drawImage(QRect(m.offx, m.offy, img.width(), img.height()), img);
}
/* a page drawn by a function (the Data Report: vectors in a PDF), scale: device pixels per twip */
static void job_page_draw(PrnJob *j, const PrnMetrics &m, const std::function<void(QPainter &, double)> &draw)
{
    if (!j) return;
#ifdef _WIN32
    if (j->dc) {
        QImage img(m.physw, m.physh, QImage::Format_RGB32);
        img.fill(Qt::white);
        { QPainter p(&img); p.setRenderHint(QPainter::Antialiasing); draw(p, m.dpi / 1440.0); }
        job_page(j, img.copy(m.offx, m.offy, m.horz, m.vert), m);
        return;
    }
#endif
    QPainter *p = job_newpage(j, m);
    if (p) { p->save(); draw(*p, m.dpi / 1440.0); p->restore(); }
}
/* the end of the job: ok - printed (EndDoc), else thrown away (KillDoc: but the pages already printed stay, as VB6's -
   oracle pr1: the XPS of Print, NewPage, KillDoc has the first page; a document with no output goes away) */
static void job_end(PrnJob *j, bool ok)
{
    if (!j) return;
    if (!ok && j->inked) ok = true;
#ifdef _WIN32
    if (j->dc) {
        if (ok) EndDoc(j->dc); else AbortDoc(j->dc);
        DeleteDC(j->dc);
        delete j;
        return;
    }
#endif
    if (j->painter) { j->painter->end(); delete j->painter; }
    delete j->pdf;
    PrnDev &p = prn_dev(j->dev);
    (void)p;
    if (!ok && !j->pdfpath.isEmpty() && j->pdfpath != j->target) QFile::remove(j->pdfpath);
#ifndef _WIN32
    if (p.kind == 1 && j->target.isEmpty() && !j->pdfpath.isEmpty()) {
        if (ok && j->pages && cups_open()) {
            CupsOpt *o = nullptr;
            int n = 0;
            QByteArray copies = QByteArray::number(std::max(1, j->set.copies));
            n = cups.addOption("copies", copies.constData(), n, &o);
            if (p.duplex) n = cups.addOption("sides", j->set.duplex == 2 ? "two-sided-long-edge" : j->set.duplex == 3 ? "two-sided-short-edge" : "one-sided", n, &o);
            n = cups.addOption("print-color-mode", j->set.colormode == 1 ? "monochrome" : "color", n, &o);
            QByteArray media;
            if (const PrnPaper *q = prn_find_paper(p, j->set.papersize)) media = q->media.toUtf8();
            if (!media.isEmpty()) n = cups.addOption("media", media.constData(), n, &o);
            QByteArray nm = p.name.toUtf8(), fn = QFile::encodeName(j->pdfpath), t = j->title.toUtf8();
            if (!cups.printFile(nm.constData(), fn.constData(), t.constData(), n, o)) {
                cups.freeOptions(n, o); QFile::remove(j->pdfpath); delete j; vb_raise(482); return;
            }
            cups.freeOptions(n, o);
        }
        QFile::remove(j->pdfpath);
    }
#endif
    delete j;
}

/* ---------------------------------------------------------------- the Printer object */
struct PrinterState {
    Gfx g;
    VFont font;
    int dev = 0;
    PrnSet set;
    PrnMetrics m;
    bool track = true;                          /* TrackDefault */
    int page = 1;
    bool started = false;                       /* a document is open */
    bool inpage = false;                        /* something was drawn on this page */
    PrnJob *job = nullptr;
    double fontreq = 8.28;                      /* the FontSize asked for: in whole pixels of each printer */
};
static PrinterState *prn;
static double prn_font_size(const PrnDev &p, double pt)
{
    if (p.kind == 0) return real_size(pt);      /* (the PDF printer: as the screen, the runtime before Phase 23) */
    int dpi = std::min(p.dpi > 0 ? p.dpi : 600, 600);
    double px = std::floor(pt * dpi / 72.0 + 0.5);
    if (px < 1) px = 1;
    return px * 72.0 / dpi;
}
/* the page of the printer as it is set: the picture, whole twips (VB6 keeps the page in whole twips: ScaleWidth in
   pixels 11906 / 2.4 = 4960.833 for an A4 at 600 dpi) */
static void prn_page_setup(bool keepscale = false)
{
    Gfx &g = prn->g;
    PrnDev &p = prn_dev(prn->dev);
    prn->m = prn_metrics(p, prn->set);
    int mode = g.scalemode; double sl = g.sl, st = g.st, sw = g.sw, sh = g.sh;
    g.tpp = 1440.0 / prn->m.dpi;
    g.back = 0xFFFFFF;
    g.img = QImage(); g.pic = QImage();
    g.tww = prn_tw(prn->m.horz, prn->m.dpi); g.twh = prn_tw(prn->m.vert, prn->m.dpi);
    gfx_resize(&g, prn->m.horz, prn->m.vert);
    g.img.fill(Qt::white);
    g.cx = g.cy = 0;
    if (keepscale && mode == 0) { g.scalemode = 0; g.sl = sl; g.st = st; g.sw = sw; g.sh = sh; }
}
static void prn_use(int dev, const PrnSet *s)
{
    PrnDev &p = prn_dev(dev);
    prn->dev = dev;
    prn->set = s ? *s : prn_defaults(p);
    prn->font.size = prn_font_size(p, prn->fontreq);
}
/* a document starts with the first output (VB6: StartDoc) */
static void prn_start()
{
    if (prn->started) return;
    if (prn->track) {                           /* TrackDefault: the printer of the system's default */
        int d = prn_default();
        if (d >= 0 && d != prn->dev) { prn_use(d, nullptr); prn_page_setup(true); }
    }
    vb_i32 mk = vb_mark();
    QString title = qs(vb_app_title());
    vb_release(mk);
    prn->job = job_begin(prn->dev, prn->set, title);
    if (!prn->job) return;
    prn->started = true;
    prn->page = 1;
}
static void prn_endpage()
{
    if (!prn->job) return;
    prn->job->set = prn->set;
    job_page(prn->job, prn->g.img.copy(0, 0, prn->m.horz, prn->m.vert), prn->m, prn->inpage);
}
static void prn_enddoc(bool write)
{
    if (!prn->started) { if (write) prn->page = 1; return; }
    if (write) {
        if (prn->inpage || !prn->job || prn->job->pages == 0) prn_endpage();   /* (not an empty page after NewPage) */
        job_end(prn->job, true);
        prn->page++;
    } else job_end(prn->job, false);
    prn->job = nullptr;
    prn->started = prn->inpage = false;
    prn_page_setup(true);
}
static void prn_drawn() { prn_start(); if (prn->started) prn->inpage = true; }
static void prn_touch(Gfx *g) { if (prn && g == &prn->g) prn_drawn(); }
static bool prn_check_page(const char *prop)
{
    if (prn->started && prn->inpage) {
        char b[64];
        snprintf(b, sizeof b, "%s", prop);
        vb_raise_arg(396, b);
        return false;
    }
    return true;
}
static void prn_init()
{
    if (prn) return;
    ensure_app();
    prn = new PrinterState;
    prn->font.name = "Arial";
    int d = prn_default();
    PrnDev &p = prn_dev(d < 0 ? 0 : d);
    prn->fontreq = p.kind == 0 ? 10 : 8.28;
    prn->font.size = prn_font_size(p, prn->fontreq);
    prn->g.font = &prn->font;
    prn->g.fore = 0;
    prn_use(d < 0 ? 0 : d, nullptr);
    prn_page_setup();
}
static VFont *printer_font() { return prn ? &prn->font : nullptr; }
static Gfx *prn_gfx() { return prn ? &prn->g : nullptr; }

/* the properties of a printer and its settings that are not drawing: the Printer and the objects of Printers.
   set: nullptr for a read. Returns false when the name is none of them. */
static const char *const prn_capnames[] = { "Orientation", "PaperSize", "Copies", "Duplex", "ColorMode", "PrintQuality",
                                            "PaperBin", "Zoom", "Width", "Height" };
static bool prn_devprop(int dev, PrnSet &s, const std::string &n, bool set, vbvar val, bool printer, vbvar *r)
{
    PrnDev &p = prn_dev(dev);
    *r = vb_v_empty();
    auto bad = [&]() { vb_raise(380); return true; };
    auto inpage = [&](const char *nm) { return printer && !prn_check_page(nm); };
    if (n == "devicename" || n == "drivername" || n == "port") {
        if (set) { vb_raise(383); return true; }
        *r = vstr(n == "devicename" ? p.name : n == "drivername" ? p.driver : (p.kind == 0 ? prn_file() : p.port));
        return true;
    }
    if (n == "orientation") {
        if (!set) { *r = vb_v_i((vb_i16)s.orientation); return true; }
        if (inpage("Orientation")) return true;
        int v = vb_v2i(val);
        if (v != 1 && v != 2) return bad();
        s.orientation = v;
        return true;
    }
    if (n == "papersize") {
        if (!set) { *r = vb_v_i((vb_i16)s.papersize); return true; }
        if (inpage("PaperSize")) return true;
        int v = vb_v2i(val);
        if (!prn_find_paper(p, v)) return bad();
        s.papersize = v; s.cwmm = s.chmm = 0;
        return true;
    }
    if (n == "width" || n == "height") {
        PrnMetrics m = prn_metrics(p, s);
        if (!set) { *r = vb_v_l(prn_tw(n == "width" ? m.physw : m.physh, m.dpi)); return true; }
        if (inpage(n == "width" ? "Width" : "Height")) return true;
        double tw = vb_v2d(val);
        if (tw <= 0) return bad();
        double mm = tw * 25.4 / 1440;
        double w = m.wmm, h = m.hmm;
        if (s.orientation == 2) std::swap(w, h);
        if ((n == "width") == (s.orientation != 2)) w = mm; else h = mm;
        s.papersize = 256; s.cwmm = w; s.chmm = h;
        return true;
    }
    if (n == "copies") {
        if (!set) { *r = vb_v_i((vb_i16)s.copies); return true; }
        if (inpage("Copies")) return true;
        int v = vb_v2i(val);
        if (v < 1 || v > p.maxcopies) return bad();
        s.copies = v;
        return true;
    }
    if (n == "duplex") {
        if (!set) { *r = vb_v_i((vb_i16)s.duplex); return true; }
        if (inpage("Duplex")) return true;
        int v = vb_v2i(val);
        if (v < 1 || v > 3 || (v > 1 && !p.duplex)) return bad();
        s.duplex = v;
        return true;
    }
    if (n == "colormode") {
        if (!set) { *r = vb_v_i((vb_i16)s.colormode); return true; }
        if (inpage("ColorMode")) return true;
        int v = vb_v2i(val);
        if (v < 1 || v > 2 || (v == 2 && !p.color)) return bad();
        s.colormode = v;
        return true;
    }
    if (n == "printquality") {
        if (!set) { *r = vb_v_i((vb_i16)p.defquality); return true; }
        if (inpage("PrintQuality")) return true;
        int v = vb_v2i(val);
        if (v == 0 || v < -4) return bad();
        return true;                            /* (taken: the driver keeps its resolution) */
    }
    if (n == "paperbin") {
        if (!set) { *r = vb_v_i((vb_i16)s.paperbin); return true; }
        if (inpage("PaperBin")) return true;
        int v = vb_v2i(val);
        if (std::find(p.bins.begin(), p.bins.end(), v) == p.bins.end()) return bad();
        s.paperbin = v;
        return true;
    }
    if (n == "zoom") {
        if (!set) { *r = vb_v_l(p.zoom ? s.zoom : 0); return true; }
        if (inpage("Zoom")) return true;
        vb_i32 v = vb_v2l(val);
        if (v < 1) return bad();
        s.zoom = v;
        return true;
    }
    return false;
}

static vbvar prn_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o;
    prn_init();
    std::string n = lower(name);
    bool set = kind == VBM_LET || kind == VBM_SET;
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    *found = 1;
    {
        vbvar r;
        PrnSet before = prn->set;
        if (prn_devprop(prn->dev, prn->set, n, set, val, true, &r)) {
            if (set && !vb_errpend && (before.orientation != prn->set.orientation || before.papersize != prn->set.papersize
                                       || before.cwmm != prn->set.cwmm || before.chmm != prn->set.chmm))
                prn_page_setup(true);
            return r;
        }
        if (vb_errpend) return vb_v_empty();
    }
    if (n == "enddoc") { prn_enddoc(true); return vb_v_empty(); }
    if (n == "killdoc") { prn_enddoc(false); return vb_v_empty(); }
    if (n == "newpage") {
        prn_start();
        if (!prn->started) return vb_v_empty();
        prn_endpage();
        prn_page_setup(true);
        prn->page++;
        prn->inpage = false;
        return vb_v_empty();
    }
    if (n == "page") return vb_v_i((vb_i16)prn->page);
    if (n == "trackdefault") { if (set) { prn->track = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(prn->track ? -1 : 0); }
    if (n == "fontcount") return vb_v_i((vb_i16)font_families().size());
    if (n == "fonts") {
        int i = argc ? vb_v2i(argv[0]) : 0;
        QStringList f = font_families();
        if (i < 0 || i > f.size()) { vb_raise(381); return vb_v_empty(); }
        return vstr(i == f.size() ? QString() : f[i]);   /* (Fonts(FontCount): "", as VB6) */
    }
    if (n == "twipsperpixelx" || n == "twipsperpixely") return vb_v_f((float)(1440.0 / prn->m.dpi));
    if (n == "forecolor") { if (set) { prn->g.fore = vb_v2l(val); return vb_v_empty(); } return vb_v_l((vb_i32)prn->g.fore); }
    if (n == "hdc") {
#ifdef _WIN32
        vb_i32 d = rdc_hdc(&prn->g);
        if (d) return vb_v_l(d);
#endif
        return vb_v_l(PRINTER_DC);
    }
    if (n == "fontsize" || n == "size") {
        if (set) {
            double v = vb_v2d(val);
            if (v <= 0 || v > 2160) { vb_raise(380); return vb_v_empty(); }
            prn->fontreq = v;
            prn->font.size = prn_font_size(prn_dev(prn->dev), v);
            return vb_v_empty();
        }
        return vb_v_f((float)prn->font.size);
    }
    if (n == "$pset" || n == "$line" || n == "$circle" || n == "$print" || n == "paintpicture") {
        prn_drawn();
        if (vb_errpend) return vb_v_empty();
    }
    if (n == "righttoleft") { if (set) return vb_v_empty(); return vb_v_bool(0); }
    vbvar r = gfx_member(&prn->g, n, set, val, argc, argv, found);
    /* in twips, what VB6 measures in whole pixels of the printer comes as whole twips (TextHeight 185 = 77 pixels at
       600 dpi; CurrentY after a Print the same) */
    if (*found && !vb_errpend && prn->g.scalemode == 1) {
        double t = prn->g.tpp;
        auto whole = [t](double v) { return (double)std::lround(std::lround(v / t) * t); };
        if (n == "textheight" && !set && prn_dev(prn->dev).kind != 0) {
            /* the height of a line as GDI has it: the font's ascent + descent at its size, rounded once (Arial 8.28 at
               600 dpi 77 pixels, 20.04: 187), not each rounded by FreeType's hinting */
            QFont f = qfont(prn->font);
            f.setPixelSize(2048);
            double em = prn->font.size * prn->m.dpi / 72.0;
            QString txt = argc ? qs(vb_v2s(argv[0])) : QString();
            int lines = std::max(1, (int)txt.count('\n') + 1);
            double px = std::lround(QFontMetricsF(f).height() * em / 2048) * lines;
            r = vb_v_f((float)std::lround(px * t));
        } else if ((n == "textheight" || n == "textwidth") && !set) r = vb_v_f((float)whole(vb_v2d(r)));
        if (n == "$print") { prn->g.cy = whole(prn->g.cy); prn->g.cx = whole(prn->g.cx); }
    }
    if (*found || vb_errpend) return r;
    return font_prop(o, &prn->font, n, set, val, found);
}
static const vb_class CLS_PRINTER = { "Printer", (vb_i32)sizeof(vbobjh), nullptr, nullptr, nullptr, nullptr, 0, nullptr,
                                      nullptr, nullptr, nullptr, prn_member, nullptr };
static vbobj prn_obj;
extern "C" vbobj vbf_printer(void)
{
    if (!prn_obj) {
        prn_init();
        prn_obj = vb_onew(&CLS_PRINTER); vb_oaddref(prn_obj);
    }
    return prn_obj;
}

/* ---------------------------------------------------------------- Printers: the printers of the system */
struct PrnItem { int dev; PrnSet set; };
static vbvar prnitem_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    PrnItem *it = (PrnItem *)vb_oid(o)->ext;
    std::string n = lower(name);
    bool set = kind == VBM_LET || kind == VBM_SET;
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    *found = 1;
    vbvar r;
    if (prn_devprop(it->dev, it->set, n, set, val, false, &r)) return r;
    if (vb_errpend) return vb_v_empty();
    PrnDev &p = prn_dev(it->dev);
    PrnMetrics m = prn_metrics(p, it->set);
    double tpp = 1440.0 / m.dpi;
    if (set) { *found = 0; return vb_v_empty(); }
    if (n == "twipsperpixelx" || n == "twipsperpixely") return vb_v_f((float)tpp);
    if (n == "scalemode") return vb_v_i(1);
    if (n == "scaleleft" || n == "scaletop" || n == "currentx" || n == "currenty") return vb_v_f(0);
    if (n == "scalewidth") return vb_v_f((float)prn_tw(m.horz, m.dpi));
    if (n == "scaleheight") return vb_v_f((float)prn_tw(m.vert, m.dpi));
    if (n == "page" || n == "drawwidth" || n == "fillstyle") return vb_v_i(1);
    if (n == "hdc") return vb_v_l(PRINTER_DC + 4 * (it->dev + 1));
    if (n == "trackdefault" || n == "righttoleft") return vb_v_bool(0);
    if (n == "fonttransparent") return vb_v_bool(-1);
    if (n == "fontname") return vstr("Arial");
    if (n == "fontsize") return vb_v_f((float)(p.kind == 0 ? real_size(10) : prn_font_size(p, 8.28)));
    if (n == "fontcount") return vb_v_i((vb_i16)font_families().size());
    if (n == "drawmode") return vb_v_i(13);
    if (n == "drawstyle") return vb_v_i(0);
    if (n == "fillcolor" || n == "forecolor") return vb_v_l(0);
    *found = 0;
    return vb_v_empty();
}
static void prnitem_clear(vbobj o) { delete (PrnItem *)o->ext; o->ext = nullptr; }
static const vb_class CLS_PRNITEM = { "Printer", (vb_i32)sizeof(vbobjh), nullptr, nullptr, prnitem_clear, nullptr, 0, nullptr,
                                      nullptr, nullptr, nullptr, prnitem_member, nullptr };
struct PrnColl { std::vector<vbobj> items; };
static vbvar prncoll_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    PrnColl *c = (PrnColl *)vb_oid(o)->ext;
    std::string n = lower(name);
    *found = 1;
    if (kind == VBM_LET || kind == VBM_SET) { *found = 0; return vb_v_empty(); }
    if (n == "count") return vb_v_i((vb_i16)c->items.size());
    if (n == "item" || n.empty()) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (argv[0].vt == VT_BSTR) { vb_raise(13); return vb_v_empty(); }
        long i = vb_v2l(argv[0]);
        if (vb_errpend) return vb_v_empty();
        if (i < 0 || i >= (long)c->items.size()) { vb_raise(9); return vb_v_empty(); }
        return vb_vtmp(vb_v_obj(c->items[(size_t)i]));
    }
    *found = 0;
    return vb_v_empty();
}
static vb_i32 prncoll_count(vbobj o) { return (vb_i32)((PrnColl *)vb_oid(o)->ext)->items.size(); }
static vbvar prncoll_item(vbobj o, vb_i32 i) { return vb_vtmp(vb_v_obj(((PrnColl *)vb_oid(o)->ext)->items[(size_t)i])); }
static void prncoll_clear(vbobj o) { PrnColl *c = (PrnColl *)o->ext; if (c) { for (vbobj x : c->items) vb_orelease(x); delete c; } o->ext = nullptr; }
static const vb_class CLS_PRNCOLL = { "Printers", (vb_i32)sizeof(vbobjh), nullptr, nullptr, prncoll_clear, nullptr, 0, "item",
                                      prncoll_count, prncoll_item, nullptr, prncoll_member, nullptr };
extern "C" vbobj vbf_printers(void)
{
    prn_init();
    vbobj o = vb_onew(&CLS_PRNCOLL);
    PrnColl *c = new PrnColl;
    auto &v = prn_devs();
    for (size_t i = 0; i < v.size(); i++) {
        vbobj x = vb_onew(&CLS_PRNITEM);
        PrnItem *it = new PrnItem;
        it->dev = (int)i;
        it->set = prn_defaults(prn_dev((int)i));
        x->ext = it;
        vb_oaddref(x);
        c->items.push_back(x);
    }
    o->ext = c;
    return o;
}
/* Set Printer = Printers(i): the Printer prints on that printer, with its settings; TrackDefault goes False */
extern "C" void vbf_set_printer(vbobj x)
{
    prn_init();
    if (!x) { vb_raise(91); return; }
    vbobj y = vb_oid(x);
    if (y->cls == &CLS_PRINTER) return;
    if (y->cls != &CLS_PRNITEM) { vb_raise(13); return; }
    PrnItem *it = (PrnItem *)y->ext;
    prn_use(it->dev, &it->set);
    prn->track = false;
    if (!prn->started) prn_page_setup(true);
}

/* ---------------------------------------------------------------- the hDC of the Printer for the Declares */
static Gfx *prn_dc_gfx(vb_i32 h)
{
    if (h != PRINTER_DC || !prn) return nullptr;
    prn_drawn();
    return &prn->g;
}
/* GetDeviceCaps of the Printer's DC (Linux: PRINTER_DC; Windows: its real hDC, realdc.inc) */
static bool prn_devcaps(Gfx *g, int idx, vb_i64 *r)
{
    if (!prn || g != &prn->g) return false;
    const PrnMetrics &m = prn->m;
    switch (idx) {
    case 2: *r = 2; break;                      /* TECHNOLOGY: DT_RASPRINTER */
    case 4: *r = std::lround(m.horz * 25.4 / m.dpi); break;   /* HORZSIZE (mm) */
    case 6: *r = std::lround(m.vert * 25.4 / m.dpi); break;
    case 8: *r = m.horz; break;                 /* HORZRES */
    case 10: *r = m.vert; break;
    case 12: *r = 24; break;                    /* BITSPIXEL */
    case 14: *r = 1; break;
    case 24: *r = -1; break;
    case 88: case 90: *r = m.dpi; break;        /* LOGPIXELSX / Y */
    case 110: *r = m.physw; break;              /* PHYSICALWIDTH */
    case 111: *r = m.physh; break;
    case 112: *r = m.offx; break;               /* PHYSICALOFFSETX */
    case 113: *r = m.offy; break;
    case 114: case 115: *r = 0; break;          /* SCALINGFACTORX / Y */
    default: *r = 0; break;
    }
    return true;
}

/* ---------------------------------------------------------------- PrintForm: the picture of the form on the printer,
   at its size (a pixel of the screen is 15 twips), at the top left of the printable part; a document of its own */
static void prn_printform(FormState *st)
{
    prn_init();
    QWidget *w = st->canvas ? (QWidget *)st->canvas.data() : st->w.data();
    if (!w) return;
    QImage img = w->grab().toImage().convertToFormat(QImage::Format_RGB32);
    int dev = prn->dev;
    if (prn->track) { int d = prn_default(); if (d >= 0) dev = d; }
    PrnSet s = dev == prn->dev ? prn->set : prn_defaults(prn_dev(dev));
    PrnMetrics m = prn_metrics(prn_dev(dev), s);
    QImage page(m.horz, m.vert, QImage::Format_RGB32);
    page.fill(Qt::white);
    {
        QPainter p(&page);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        double k = 15.0 * m.dpi / 1440;
        p.drawImage(QRectF(0, 0, img.width() * k, img.height() * k), img);
    }
    vb_i32 mk = vb_mark();
    QString title = qs(vb_app_title());
    vb_release(mk);
    PrnJob *j = job_begin(dev, s, title);
    if (!j) return;
    job_page(j, page, m);
    job_end(j, true);
}

/* ---------------------------------------------------------------- the Print and Print Setup dialogs (as Windows 7's) */
struct PrnDlgIO {
    bool setup = false;                         /* Print Setup (cdlPDPrintSetup) */
    int dev = 0;
    PrnSet set;                                 /* the orientation, paper, bin of the printer chosen */
    int copies = 1;
    bool collate = false, tofile = false;
    int range = 0;                              /* 0 All, 1 Selection, 2 Pages, 3 Current Page */
    int from = 0, to = 0;
    bool nosel = false, nopages = false, nocurrent = true, hidefile = false, disablefile = false;
    QString title;
};
static QString prn_bin_name(int b)
{
    switch (b) {
    case 1: return "Upper Tray"; case 2: return "Lower Tray"; case 3: return "Middle Tray"; case 4: return "Manual Feed";
    case 5: return "Envelope"; case 6: return "Envelope Manual Feed"; case 7: return "Auto Select";
    case 8: return "Tractor"; case 9: return "Small Format"; case 10: return "Large Format"; case 11: return "Large Capacity";
    case 14: return "Cassette"; case 15: return "Automatically Select";
    }
    return QString("Tray %1").arg(b);
}
static QString prn_pages_text(int from, int to)
{
    if (from <= 0 && to <= 0) return QString();
    if (from == to || to <= 0) return QString::number(from);
    return QString("%1-%2").arg(from).arg(to);
}
static bool prn_parse_pages(const QString &t, int *from, int *to)
{
    QRegularExpressionMatch m = QRegularExpression("^\\s*(\\d+)\\s*(?:-\\s*(\\d+))?\\s*$").match(t);
    if (!m.hasMatch()) return false;
    *from = m.captured(1).toInt();
    *to = m.captured(2).isEmpty() ? *from : m.captured(2).toInt();
    return true;
}
/* VBRT_PRINTDLG: the answer of the dialog without a person (the tests) */
static int prn_auto_n;                          /* (the answers, one for each dialog: "ok|cancel|ok;copies=2") */
static int prn_auto(PrnDlgIO &io, bool next = true)
{
    const char *e = getenv("VBRT_PRINTDLG");
    if (!e || !*e) return -1;
    QStringList all = QString::fromUtf8(e).split('|');
    int k = next ? prn_auto_n++ : prn_auto_n - 1;
    QStringList parts = all.value(std::min(std::max(k, 0), (int)all.size() - 1)).split(';');
    if (parts.value(0).trimmed().toLower() == "cancel") return 0;
    for (int i = 1; i < parts.size(); i++) {
        QString k = parts[i].section('=', 0, 0).trimmed().toLower(), v = parts[i].section('=', 1).trimmed();
        if (k == "copies") io.copies = std::max(1, v.toInt());
        else if (k == "pages") { if (prn_parse_pages(v, &io.from, &io.to)) io.range = 2; }
        else if (k == "sel") io.range = 1;
        else if (k == "all") io.range = 0;
        else if (k == "orient") io.set.orientation = v.toInt() == 2 ? 2 : 1;
        else if (k == "paper") io.set.papersize = v.toInt();
        else if (k == "collate") io.collate = true;
        else if (k == "tofile") io.tofile = true;
        else if (k == "printer") {
            auto &d = prn_devs();
            for (size_t j = 0; j < d.size(); j++) if (d[j].name.compare(v, Qt::CaseInsensitive) == 0) { io.dev = (int)j; break; }
        }
    }
    return 1;
}
class PrnDialog : public QDialog {
public:
    PrnDlgIO &io;
    QListWidget *list = nullptr;
    QComboBox *name = nullptr, *paper = nullptr, *source = nullptr;
    QLabel *status = nullptr, *type = nullptr, *where = nullptr, *comment = nullptr;
    QRadioButton *rall = nullptr, *rsel = nullptr, *rcur = nullptr, *rpages = nullptr, *rport = nullptr, *rland = nullptr;
    QLineEdit *pages = nullptr;
    QSpinBox *copies = nullptr;
    QCheckBox *collate = nullptr, *tofile = nullptr;
    PrnDialog(QWidget *parent, PrnDlgIO &d) : QDialog(parent), io(d)
    {
        setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
        if (io.setup) build_setup(); else build_print();
    }
    int curdev() const { return list ? list->currentRow() : name ? name->currentIndex() : io.dev; }
    void show_dev(int i)
    {
        PrnDev &p = prn_dev(i);
        if (status) status->setText("Ready");
        if (type) type->setText(p.model.isEmpty() ? p.name : p.model);
        if (where) where->setText(p.kind == 0 ? QString("PDF:") : p.port);
        if (comment) comment->setText(p.comment);
        if (copies) copies->setMaximum(std::max(1, std::max(p.maxcopies, io.copies)));
        if (paper) {
            paper->clear();
            for (auto &q : p.papers) paper->addItem(prn_paper_name(q.id), q.id);
            int k = paper->findData(i == io.dev ? io.set.papersize : p.defpaper);
            paper->setCurrentIndex(k < 0 ? 0 : k);
        }
        if (source) {
            source->clear();
            for (int b : p.bins) source->addItem(prn_bin_name(b), b);
            int k = source->findData(i == io.dev ? io.set.paperbin : p.defbin);
            source->setCurrentIndex(k < 0 ? 0 : k);
        }
    }
    void build_print()
    {
        setWindowTitle(io.title.isEmpty() ? QString("Print") : io.title);
        auto *top = new QVBoxLayout(this);
        auto *tabs = new QTabWidget;
        auto *gen = new QWidget;
        tabs->addTab(gen, "General");
        top->addWidget(tabs);
        auto *gl = new QVBoxLayout(gen);
        auto *sel = new QGroupBox("Select Printer");
        auto *sl = new QGridLayout(sel);
        list = new QListWidget;
        list->setMinimumHeight(80);
        auto &v = prn_devs();
        for (auto &p : v) list->addItem(p.name);
        sl->addWidget(list, 0, 0, 1, 4);
        status = new QLabel; where = new QLabel; comment = new QLabel;
        sl->addWidget(new QLabel("Status:"), 1, 0); sl->addWidget(status, 1, 1);
        sl->addWidget(new QLabel("Location:"), 2, 0); sl->addWidget(where, 2, 1);
        sl->addWidget(new QLabel("Comment:"), 3, 0); sl->addWidget(comment, 3, 1);
        tofile = new QCheckBox("Print to &file");
        tofile->setChecked(io.tofile);
        tofile->setVisible(!io.hidefile);
        tofile->setEnabled(!io.disablefile);
        auto *pref = new QPushButton("P&references");
        auto *find = new QPushButton("Fin&d Printer...");
        find->setEnabled(false);
        sl->addWidget(tofile, 1, 2); sl->addWidget(pref, 1, 3); sl->addWidget(find, 2, 3);
        gl->addWidget(sel);
        auto *row = new QHBoxLayout;
        auto *rg = new QGroupBox("Page Range");
        auto *rl = new QGridLayout(rg);
        rall = new QRadioButton("Al&l"); rsel = new QRadioButton("Selec&tion"); rcur = new QRadioButton("C&urrent Page");
        rpages = new QRadioButton("Pa&ges:");
        pages = new QLineEdit(prn_pages_text(io.from, io.to));
        rsel->setEnabled(!io.nosel); rcur->setEnabled(!io.nocurrent);
        rpages->setEnabled(!io.nopages); pages->setEnabled(!io.nopages);
        (io.range == 1 ? rsel : io.range == 2 ? rpages : io.range == 3 ? rcur : rall)->setChecked(true);
        rl->addWidget(rall, 0, 0); rl->addWidget(rsel, 1, 0); rl->addWidget(rcur, 1, 1); rl->addWidget(rpages, 2, 0);
        rl->addWidget(pages, 2, 1);
        auto *hint = new QLabel("Enter either a single page number or a single\npage range.  For example, 5-12");
        rl->addWidget(hint, 3, 0, 1, 2);
        QObject::connect(pages, &QLineEdit::textEdited, [this] { rpages->setChecked(true); });
        row->addWidget(rg);
        auto *cg = new QGroupBox;
        auto *cl = new QGridLayout(cg);
        copies = new QSpinBox;
        copies->setMinimum(1);
        copies->setMaximum(std::max(9999, io.copies));
        copies->setValue(std::max(1, io.copies));
        collate = new QCheckBox("C&ollate");
        collate->setChecked(io.collate);
        auto *cpl = new QLabel("Number of &copies:");
        cpl->setBuddy(copies);
        cl->addWidget(cpl, 0, 0); cl->addWidget(copies, 0, 1); cl->addWidget(collate, 1, 0);
        row->addWidget(cg);
        gl->addLayout(row);
        auto *bb = new QDialogButtonBox;
        auto *ok = bb->addButton("&Print", QDialogButtonBox::AcceptRole);
        bb->addButton("Cancel", QDialogButtonBox::RejectRole);
        ok->setDefault(true);
        QObject::connect(bb, &QDialogButtonBox::accepted, this, &QDialog::accept);
        QObject::connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
        top->addWidget(bb);
        QObject::connect(list, &QListWidget::currentRowChanged, [this](int i) { if (i >= 0) show_dev(i); });
        QObject::connect(pref, &QPushButton::clicked, [this] {
            PrnDlgIO s = io; s.setup = true; s.dev = curdev();
            if (s.dev != io.dev) s.set = prn_defaults(prn_dev(s.dev));
            PrnDialog d(this, s);
            if (d.exec() == QDialog::Accepted) { d.take(); io.set = s.set; }
        });
        list->setCurrentRow(io.dev);
        list->setFocus();
    }
    void build_setup()
    {
        setWindowTitle(io.title.isEmpty() ? QString("Print Setup") : io.title);
        auto *top = new QVBoxLayout(this);
        auto *pg = new QGroupBox("Printer");
        auto *pl = new QGridLayout(pg);
        name = new QComboBox;
        auto &v = prn_devs();
        for (auto &p : v) name->addItem(p.name);
        auto *nl = new QLabel("&Name:"); nl->setBuddy(name);
        auto *props = new QPushButton("&Properties...");
        status = new QLabel; type = new QLabel; where = new QLabel; comment = new QLabel;
        pl->addWidget(nl, 0, 0); pl->addWidget(name, 0, 1); pl->addWidget(props, 0, 2);
        pl->addWidget(new QLabel("Status:"), 1, 0); pl->addWidget(status, 1, 1, 1, 2);
        pl->addWidget(new QLabel("Type:"), 2, 0); pl->addWidget(type, 2, 1, 1, 2);
        pl->addWidget(new QLabel("Where:"), 3, 0); pl->addWidget(where, 3, 1, 1, 2);
        pl->addWidget(new QLabel("Comment:"), 4, 0); pl->addWidget(comment, 4, 1, 1, 2);
        top->addWidget(pg);
        auto *row = new QHBoxLayout;
        auto *ppg = new QGroupBox("Paper");
        auto *ppl = new QGridLayout(ppg);
        paper = new QComboBox; source = new QComboBox;
        auto *zl = new QLabel("Si&ze:"); zl->setBuddy(paper);
        auto *sl = new QLabel("&Source:"); sl->setBuddy(source);
        ppl->addWidget(zl, 0, 0); ppl->addWidget(paper, 0, 1); ppl->addWidget(sl, 1, 0); ppl->addWidget(source, 1, 1);
        row->addWidget(ppg);
        auto *og = new QGroupBox("Orientation");
        auto *ol = new QGridLayout(og);
        auto *icon = new QLabel("A");
        QFont f("Times New Roman"); f.setPixelSize(28); f.setBold(true); icon->setFont(f);
        icon->setFrameShape(QFrame::Box); icon->setAlignment(Qt::AlignCenter); icon->setFixedSize(30, 38);
        rport = new QRadioButton("P&ortrait"); rland = new QRadioButton("L&andscape");
        (io.set.orientation == 2 ? rland : rport)->setChecked(true);
        ol->addWidget(icon, 0, 0, 2, 1); ol->addWidget(rport, 0, 1); ol->addWidget(rland, 1, 1);
        row->addWidget(og);
        top->addLayout(row);
        auto *bl = new QHBoxLayout;
        auto *net = new QPushButton("Net&work...");
        net->setEnabled(false);
        bl->addWidget(net); bl->addStretch();
        auto *ok = new QPushButton("OK"), *cancel = new QPushButton("Cancel");
        ok->setDefault(true);
        QObject::connect(ok, &QPushButton::clicked, this, &QDialog::accept);
        QObject::connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        QObject::connect(props, &QPushButton::clicked, [] {});
        bl->addWidget(ok); bl->addWidget(cancel);
        top->addLayout(bl);
        QObject::connect(name, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int i) { if (i >= 0) show_dev(i); });
        name->setCurrentIndex(io.dev);
        show_dev(io.dev);
    }
    /* what was chosen, into io */
    void take()
    {
        int d = curdev();
        if (d >= 0 && d != io.dev) { io.set = prn_defaults(prn_dev(d)); io.dev = d; }
        if (copies) io.copies = copies->value();
        if (collate) io.collate = collate->isChecked();
        if (tofile) io.tofile = tofile->isChecked();
        if (rall) {
            io.range = rsel->isChecked() ? 1 : rpages->isChecked() ? 2 : rcur->isChecked() ? 3 : 0;
            int f = 0, t = 0;
            if (prn_parse_pages(pages->text(), &f, &t)) { io.from = f; io.to = t; }
        }
        if (rport) io.set.orientation = rland->isChecked() ? 2 : 1;
        if (paper && paper->currentIndex() >= 0) io.set.papersize = paper->currentData().toInt();
        if (source && source->currentIndex() >= 0) io.set.paperbin = source->currentData().toInt();
    }
};
static bool prn_dialog(PrnDlgIO &io)
{
    int a = prn_auto(io);
    if (a >= 0 && !getenv("VBRT_PRINTDLG_SHOT")) return a == 1;
    if (monkey_on) { monkey_log(io.setup ? "Print Setup: Cancel" : "Print: Cancel"); return false; }
    PrnDlgIO keep = io;
    PrnDialog d(dialog_parent(), io);
    if (a >= 0) {                               /* the picture of the dialog for the tests, then the answer */
        QString shot = QString::fromUtf8(getenv("VBRT_PRINTDLG_SHOT"));
        QTimer::singleShot(400, &d, [&d, shot, a] { d.grab().save(shot); a == 1 ? d.accept() : d.reject(); });
        int r = d.exec();
        io = keep;
        prn_auto(io, false);
        return r == QDialog::Accepted && a == 1;
    }
    if (d.exec() != QDialog::Accepted) return false;
    d.take();
    return true;
}

/* CommonDialog.ShowPrinter (VB6 oracles DEV-23 pr4, pr5): Copies, FromPage / ToPage, Min / Max, Flags back; hDC with
   cdlPDReturnDC (0 after an OK without it, kept after a Cancel); the Printer itself keeps its settings (Orientation of
   the dialog: CommonDialog.Orientation); PrinterDefault: the printer chosen becomes the default one of the program */
static void prn_showprinter(CDlg *d, bool *cancelled)
{
    prn_init();
    *cancelled = false;
    long fl = d->flags;
    if ((fl & 2) && (d->frompage < d->min || d->frompage > d->max || d->topage < d->min || d->topage > d->max)) {
        vb_i32 m = vb_mark();
        vb_raise_full(28665, vs(QString("CommonDialog")), vs(QString("The PrintDlg function failed during initialization.")));
        vb_release(m);
        return;
    }
    PrnDlgIO io;
    io.setup = (fl & 0x40) != 0;
    io.dev = prn->dev;
    io.set = prn->set;
    io.set.orientation = d->orientation == 2 ? 2 : 1;
    io.copies = std::max(1, d->copies);
    io.collate = (fl & 0x10) != 0;
    io.tofile = (fl & 0x20) != 0;
    io.range = (fl & 1) ? 1 : (fl & 2) ? 2 : 0;
    io.from = d->frompage; io.to = d->topage;
    io.nosel = (fl & 4) != 0; io.nopages = (fl & 8) != 0;
    io.hidefile = (fl & 0x100000) != 0; io.disablefile = (fl & 0x80000) != 0;
    io.title = d->title;
    if (!(fl & 0x400)) {                        /* (cdlPDReturnDefault: no dialog) */
        if (!prn_dialog(io)) { *cancelled = true; return; }
    }
    d->copies = io.copies;
    fl &= ~(long)(1 | 2 | 0x10 | 0x20);
    if (io.range == 1) fl |= 1; else if (io.range == 2) fl |= 2;
    if (io.collate) fl |= 0x10;
    if (io.tofile) fl |= 0x20;
    d->flags = fl;
    if (io.range == 2 || io.from || io.to) { d->frompage = io.from; d->topage = io.to; }
    d->orientation = io.set.orientation;
    d->hdc = (fl & 0x100) ? PRINTER_DC : 0;
    if (d->printerdefault && io.dev != prn->dev) {
        prn_override = io.dev;
        if (prn->track && !prn->started) { prn_use(io.dev, nullptr); prn_page_setup(true); }
    }
}

/* the pages of a Data Report on the printer (report.inc): PrintReport(ShowDialog, Range, PageFrom, PageTo) (VB6 oracle
   DEV-23 pr6). Cancel prints nothing and is no error; pages out of the report: all of them. */
static void prn_print_pages(int npages, double scale_unused, const std::function<void(QPainter &, int, double)> &draw,
                            bool dialog, int range, int from, int to, const QString &title)
{
    (void)scale_unused;
    prn_init();
    int dev = prn->dev;
    if (prn->track) { int d = prn_default(); if (d >= 0) dev = d; }
    PrnSet s = dev == prn->dev ? prn->set : prn_defaults(prn_dev(dev));
    if (dialog) {
        PrnDlgIO io;
        io.dev = dev; io.set = s; io.copies = 1;
        io.range = range == 1 ? 2 : 0;
        io.from = range == 1 ? from : 0; io.to = range == 1 ? to : 0;
        io.nosel = true;
        if (!prn_dialog(io)) return;
        if (io.dev != dev) { dev = io.dev; s = prn_defaults(prn_dev(dev)); }
        s.orientation = io.set.orientation; s.papersize = io.set.papersize; s.paperbin = io.set.paperbin;
        s.copies = std::max(1, io.copies);
        range = io.range == 2 ? 1 : 0; from = io.from; to = io.to;
    }
    int a = 1, b = npages;
    if (range == 1 && from >= 1 && to >= from && to <= npages) { a = from; b = to; }
    PrnMetrics m = prn_metrics(prn_dev(dev), s);
    PrnJob *j = job_begin(dev, s, title);
    if (!j) return;
    for (int i = a; i <= b; i++) job_page_draw(j, m, [&](QPainter &p, double k) { draw(p, i - 1, k); });
    job_end(j, true);
}

/* the paper of a Data Report (report.inc): the default printer's, portrait, in twips; not the PDF printer's */
static bool prn_report_paper(double *w, double *h)
{
    prn_init();
    int dev = prn->track ? prn_default() : prn->dev;
    if (dev < 0) return false;
    PrnDev &p = prn_dev(dev);
    if (p.kind == 0) return false;
    PrnSet s = dev == prn->dev ? prn->set : prn_defaults(p);
    s.orientation = 1;
    PrnMetrics m = prn_metrics(p, s);
    *w = prn_tw(m.physw, m.dpi); *h = prn_tw(m.physh, m.dpi);
    return true;
}
