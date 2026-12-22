/* shellns.inc - the Printers folder of the shell written again for Linux (Phase 20.18.3): the objects of the shell's
 * namespace that fafalone's ucPrinterComboEx walks to list the printers - KnownFolderManager (CLSID 4DF0C730-...)
 * with GetFolder(FOLDERID_PrintersFolder), the IKnownFolder, its IShellItem (BindToHandler BHID_EnumItems), the
 * IEnumShellItems of the printers, each an IShellItem2 (GetDisplayName, GetAttributes, GetPropertyStore, GetProperty)
 * with an IShellItemImageFactory (GetImage: an HBITMAP of the GDI of the runtime), IParentAndItem (by name), and the
 * IPropertyStore of a printer (System.Printer.Location, .Model, .Status, .Default). The printers: the runtime's own
 * (LinBASIC PDF, the default, as GetDefaultPrinterW and Printer.DeviceName say) and those of CUPS (lpstat).
 * The item lists of the printers are paths of the runtime's PIDLs: "::printers", "::printers/<name>" (SHGetFileInfo
 * of winapi_ext.inc gives them the printer icon). The vtables are of our own, as those of shellimg.inc / dx.inc.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <QCryptographicHash>
#include <QUrl>
#include <QTemporaryDir>
#include <QImageWriter>
#include <QStandardPaths>

/* ---------------------------------------------------------------- the printers */
struct ShPrn { QString name, model, location, status; bool def; };
static QString shns_ppd_model(const QString &ppd)
{
    QFile f(ppd);
    if (ppd.isEmpty() || !f.open(QIODevice::ReadOnly)) return QString();
    while (!f.atEnd()) {
        QByteArray l = f.readLine(4096);
        if (l.startsWith("*ModelName:") || l.startsWith("*NickName:")) {
            int a = l.indexOf('"'), b = l.lastIndexOf('"');
            if (a >= 0 && b > a) return QString::fromUtf8(l.mid(a + 1, b - a - 1)).trimmed();
        }
    }
    return QString();
}
static std::vector<ShPrn> &shns_printers()
{
    static std::vector<ShPrn> v;
    static bool done = false;
    if (done) return v;
    done = true;
    v.push_back({ "LinBASIC PDF", "LinBASIC PDF Writer", QString(), "Ready", true });
    QProcess p;
    QProcessEnvironment e = QProcessEnvironment::systemEnvironment();
    e.insert("LANG", "C"); e.insert("LC_ALL", "C");
    p.setProcessEnvironment(e);
    p.start("lpstat", { "-l", "-p" });
    if (!p.waitForStarted(1500) || !p.waitForFinished(4000)) { p.kill(); p.waitForFinished(500); return v; }
    QString ppd;
    for (const QString &raw : QString::fromUtf8(p.readAllStandardOutput()).split('\n')) {
        QString l = raw.trimmed();
        if (raw.startsWith("printer ")) {
            if (v.size() > 1 && v.back().model.isEmpty()) v.back().model = shns_ppd_model(ppd);
            ppd.clear();
            QStringList w = l.split(' ', Qt::SkipEmptyParts);
            if (w.size() < 2) continue;
            ShPrn n; n.name = w[1]; n.def = false;
            n.status = l.contains(" is idle") ? "Ready" : l.contains("now printing") ? "Printing" :
                       l.contains("disabled") ? "Offline" : "Ready";
            v.push_back(n);
        } else if (v.size() > 1) {
            if (l.startsWith("Description:")) v.back().model = l.mid(12).trimmed();
            else if (l.startsWith("Location:")) v.back().location = l.mid(9).trimmed();
            else if (l.startsWith("Interface:")) ppd = l.mid(10).trimmed();
        }
    }
    if (v.size() > 1 && v.back().model.isEmpty()) v.back().model = shns_ppd_model(ppd);
    for (size_t i = 1; i < v.size() && i < 16; i++) {   /* (no description, a PPD that only lp reads: CUPS's model) */
        if (!v[i].model.isEmpty()) continue;
        QProcess q;
        q.setProcessEnvironment(e);
        q.start("lpoptions", { "-p", v[i].name });
        if (!q.waitForStarted(1500) || !q.waitForFinished(3000)) { q.kill(); q.waitForFinished(500); continue; }
        QRegularExpressionMatch m = QRegularExpression("printer-make-and-model='([^']*)'").match(QString::fromUtf8(q.readAllStandardOutput()));
        if (m.hasMatch()) v[i].model = m.captured(1).trimmed();
    }
    return v;
}
static QIcon shns_icon(void) { return printer_icon(); }   /* (winapi_ext.inc) */

/* ---------------------------------------------------------------- the objects */
enum { SHNS_KFM = 1, SHNS_KF, SHNS_ITEM, SHNS_ENUM, SHNS_STORE, SHNS_FOLDER, SHNS_QINFO, SHNS_DDH, SHNS_PSYS, SHNS_PDLIST,
       SHNS_PDESC, SHNS_PETL, SHNS_PET,           /* (the last five: propsys.inc) */
       SHNS_ARRAY, SHNS_CTX, SHNS_DOBJ, SHNS_FOP, SHNS_XICON, SHNS_EFMT, SHNS_DTGT, SHNS_VIEW, SHNS_TCACHE, SHNS_SBMP,   /* (20.20: shellops.inc) */
       SHNS_LIB, SHNS_CONDF, SHNS_COND, SHNS_SRCHF, SHNS_PREVIEW, SHNS_QPM, SHNS_QP, SHNS_QSOL,   /* (shellsrch.inc) */
       SHNS_KINDS };
struct ShNs;
struct shns_itf { void *const *vtbl; ShNs *self; };
struct ShNs {
    vbobjh h;
    shns_itf itf;                               /* the interface of its kind */
    shns_itf img;                               /* (an item) IShellItemImageFactory */
    int kind;
    int prn;                                    /* an item, a property store: the printer; -1: the Printers folder */
    int pos;                                    /* IEnumShellItems: the next one */
    QString *path;                              /* (20.19.1) prn SHNS_PATH: a place of the file system or a virtual folder */
    QStringList *list;                          /* (20.19.1) IEnumShellItems of such a folder: its children */
    shns_itf more[4];                           /* (20.20) the other interfaces of the kinds of shellops.inc */
    struct ShX *x;                              /* (20.20) their data */
};
/* (20.20) the interfaces of the kinds of shellops.inc / shellsrch.inc: the vtable of each IID, which of the interface
   pointers of the object it is (0 itf, 1 img, 2.. more) */
struct ShIfDef { int kind; const char *iid; int slot; void *const *vtbl; size_t nslots; };
static const ShIfDef *shx_ifdef(int kind, const char *iid);
static const ShIfDef *shx_ifdef_bin(int kind, const void *iid);
static void *shx_ptr(ShNs *s, int slot);
static void shx_init(ShNs *s);
static void shx_free(ShNs *s);
static void *const *shx_vtbl(int kind);
static bool shx_member(ShNs *s, const std::string &n, vb_i32 argc, vbvar *argv, vbvar *ret);
static bool shx_strict(int kind);
static bool shx_vloc(const QString &loc);       /* a place of shellsrch.inc ("::libraries", "::search/n") */
static QStringList shx_vchildren(const QString &loc);
static QString shx_vdisplay(const QString &loc);
static QString shx_vparent(const QString &loc);
static QString shx_vparsing(const QString &loc);
static QString shx_vfrom_parsing(const QString &n);
#define SHNS_PATH (-2)
static std::set<const void *> shns_live;
static std::set<const void *> shns_idl;         /* (Phase 59) the IEnumShellItems that are IEnumIDList (EnumObjects) */
static const vb_class *shns_cls(int kind);
static ShNs *shns_of(void *t) { return t ? ((shns_itf *)t)->self : nullptr; }
#define SHNS_OK 0
#define SHNS_FALSE 1
#define SHNS_FAIL ((vb_i32)0x80004005)
#define SHNS_NOTIMPL ((vb_i32)0x80004001)
#define SHNS_INVALIDARG ((vb_i32)0x80070057)
#define SHNS_POINTER ((vb_i32)0x80004003)

static bool shns_guid(const void *p, const char *s)   /* a GUID in memory, as "{XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}" */
{
    if (!p) return false;
    unsigned d1, d2, d3, b[8];
    if (sscanf(s, "{%8x-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x}", &d1, &d2, &d3, &b[0], &b[1], &b[2], &b[3], &b[4], &b[5],
               &b[6], &b[7]) != 11) return false;
    unsigned char g[16];
    vb_u32 a = d1; vb_u16 c = (vb_u16)d2, d = (vb_u16)d3;
    memcpy(g, &a, 4); memcpy(g + 4, &c, 2); memcpy(g + 6, &d, 2);
    for (int i = 0; i < 8; i++) g[8 + i] = (unsigned char)b[i];
    return !memcmp(p, g, 16);
}
static void shns_guid_put(void *p, const char *s)
{
    unsigned d1, d2, d3, b[8];
    if (!p || sscanf(s, "{%8x-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x}", &d1, &d2, &d3, &b[0], &b[1], &b[2], &b[3], &b[4],
                     &b[5], &b[6], &b[7]) != 11) return;
    unsigned char *g = (unsigned char *)p;
    vb_u32 a = d1; vb_u16 c = (vb_u16)d2, d = (vb_u16)d3;
    memcpy(g, &a, 4); memcpy(g + 4, &c, 2); memcpy(g + 6, &d, 2);
    for (int i = 0; i < 8; i++) g[8 + i] = (unsigned char)b[i];
}
static const char SHNS_FOLDERID_PRINTERS[] = "{76FC4E2D-D6AD-4519-A663-37BD56068185}";
static const char SHNS_BHID_ENUMITEMS[] = "{94F60519-2850-4924-AA5A-D15E84868039}";
static const char SHNS_BHID_SFUIOBJECT[] = "{3981E225-F559-11D3-8E3A-00C04F6837D5}";
static const char SHNS_IID_IMAGEFACTORY[] = "{BCC18B79-BA16-442F-80C4-8A59C30C463B}";
static const char SHNS_FMTID_PRINTER[] = "{FE9E4C12-AACB-4AA3-966D-91A29E6128B5}";
static const char SHNS_FMTID_STORAGE[] = "{B725F130-47EF-101A-A5F1-02608C9EEBAC}";   /* (PKEY_ItemNameDisplay: 10) */

/* a String for the program as a number (an LPWSTR of COM: SysReAllocStringW VarPtr(s), p; CoTaskMemFree p) */
static vb_i32 shns_bstr(const QString &s)
{
    vb_i32 mk = vb_mark();
    vbs v = vs(s);
    void *b = vb_com_bstr_make(&v);
    vb_release(mk);
    return b ? vb_varptr(b, (vb_i32)(2 * s.size() + 2)) : 0;
}
static QString shns_name(int prn)
{
    auto &v = shns_printers();
    return prn >= 0 && prn < (int)v.size() ? v[(size_t)prn].name : QString("Printers");
}
static vb_i32 shns_pidl(int prn) { return vb_pidl_make((prn < 0 ? QString("::printers") : "::printers/" + shns_name(prn)).toUtf8().constData()); }
static vbobj shns_new(int kind, int prn)        /* (a temporary reference) */
{
    vbobj o = vb_onew(shns_cls(kind));
    if (o) ((ShNs *)o)->prn = prn;
    return o;
}
static vb_i32 shns_give(int kind, int prn, void **pp)   /* a new object; its reference goes to the caller */
{
    if (!pp) return SHNS_POINTER;
    vbobj o = shns_new(kind, prn);
    if (!o) return (vb_i32)0x8007000E;
    vb_oaddref(o);                              /* (vb_com_from_unk: the reference of the pointer) */
    *pp = (void *)&((ShNs *)o)->itf;
    return SHNS_OK;
}
/* a PROPVARIANT of the program (the 16 bytes of its Variant, dll.c var_put / var_get) */
static void shns_var_str(unsigned char *b, const QString &s)
{
    memset(b, 0, 16);
    if (s.isEmpty()) return;                    /* (VT_EMPTY) */
    vb_u16 vt = 8; memcpy(b, &vt, 2);           /* VT_BSTR */
    vb_i32 n = shns_bstr(s); memcpy(b + 8, &n, 4);
}
static vb_i32 shns_prop(int prn, const unsigned char *key, unsigned char *var)
{
    if (!key || !var) return SHNS_POINTER;
    memset(var, 0, 16);
    vb_u32 pid; memcpy(&pid, key + 16, 4);
    auto &v = shns_printers();
    if (shns_guid(key, SHNS_FMTID_STORAGE) && pid == 10) { shns_var_str(var, shns_name(prn)); return SHNS_OK; }
    if (prn < 0 || prn >= (int)v.size() || !shns_guid(key, SHNS_FMTID_PRINTER)) return SHNS_OK;   /* (VT_EMPTY) */
    const ShPrn &p = v[(size_t)prn];
    switch (pid) {
    case 3:                                     /* System.Printer.Default: VT_BOOL, only the default one has it */
        if (p.def) { vb_u16 vt = 11; vb_i16 t = -1; memcpy(var, &vt, 2); memcpy(var + 8, &t, 2); }
        break;
    case 4: shns_var_str(var, p.location); break;
    case 5: shns_var_str(var, p.model); break;
    case 7: shns_var_str(var, p.status); break;
    }
    return SHNS_OK;
}

/* ---------------------------------------------------------------- the file system and the virtual folders (20.19.1)
 * The places of the items: "::desktop" (the root of the namespace: Computer, the home folder, what ~/Desktop holds),
 * "::computer" (Computer: the folders of the user and the disk, "C:\" being /), "::favorites" (Favorites, Links:
 * Desktop, Downloads, the home folder) and the paths of the file system. Their parsing names (SIGDN_DESKTOPABSOLUTE-
 * PARSING) are those of Windows: C:\home\me for /home/me (the runtime's paths: C:\x is /x), ::{20D04FE0-...} for
 * Computer - what fafalone's ucShellTree splits at its backslashes and gives SHCreateItemFromParsingName again. */
static const char SHNS_CLSID_COMPUTER[] = "::{20D04FE0-3AEA-1069-A2D8-08002B30309D}";
static const char SHNS_CLSID_DESKTOP[] = "::{00021400-0000-0000-C000-000000000046}";
static const char SHNS_CLSID_FAVORITES[] = "::{323CA680-C24D-4099-B94D-446DD2D7249E}";
static bool shns_is_path(const ShNs *s) { return s && s->prn == SHNS_PATH && s->path; }
static QString shns_loc(const ShNs *s) __attribute__((unused));
static QString shns_loc(const ShNs *s) { return shns_is_path(s) ? *s->path : QString(); }
static QString shns_home(void) { return QDir::homePath(); }
static QString shns_winpath(const QString &loc)   /* the parsing name of a place */
{
    if (shx_vloc(loc)) return shx_vparsing(loc);
    if (loc == "::desktop") return SHNS_CLSID_DESKTOP;
    if (loc == "::computer") return SHNS_CLSID_COMPUTER;
    if (loc == "::favorites") return SHNS_CLSID_FAVORITES;
    if (loc == "/") return "C:\\";
    QString w = loc; w.replace('/', '\\');
    return "C:" + w;
}
static QString shns_from_parsing(QString n)       /* a place from a parsing name, a path; "" for none */
{
    n = n.trimmed();
    if (n.isEmpty()) return "::desktop";
    if (n.startsWith(SHNS_CLSID_COMPUTER, Qt::CaseInsensitive)) {
        QString r = n.mid((int)strlen(SHNS_CLSID_COMPUTER));
        if (r.startsWith('\\')) r = r.mid(1);
        if (r.isEmpty()) return "::computer";
        n = r;                                  /* (::{Computer}\C:\x) */
    }
    { QString v = shx_vfrom_parsing(n); if (!v.isEmpty()) return v; }
    if (n.startsWith(SHNS_CLSID_DESKTOP, Qt::CaseInsensitive)) return "::desktop";
    if (n.startsWith(SHNS_CLSID_FAVORITES, Qt::CaseInsensitive)) return "::favorites";
    if (n.startsWith("::")) return n.startsWith("::desktop") || n.startsWith("::computer") || n.startsWith("::favorites") || shx_vloc(n) ? n : QString();
    QString p = n;
    p.replace('\\', '/');
    if (p.size() >= 2 && p[1] == ':' && p[0].isLetter()) p = p.mid(2);
    if (p.isEmpty() || p[0] != '/') return QString();
    p = QDir::cleanPath(p);
    return QFileInfo::exists(p) ? p : QString();
}
static QString shns_display(const QString &loc)
{
    if (shx_vloc(loc)) return shx_vdisplay(loc);
    if (loc == "::desktop") return "Desktop";
    if (loc == "::computer") return "Computer";
    if (loc == "::favorites") return "Favorites";
    if (loc == "/") return "Local Disk (C:)";
    QString n = QFileInfo(loc).fileName();
    return n.isEmpty() ? loc : n;
}
static QStringList shns_children(const QString &loc)
{
    QStringList l;
    QString h = shns_home();
    auto add = [&](const QString &p) { if (QFileInfo(p).isDir() && !l.contains(p)) l << p; };
    if (shx_vloc(loc)) return shx_vchildren(loc);
    if (loc == "::desktop") {
        l << "::libraries" << "::computer";
        add(h);
        QDir d(h + "/Desktop");
        if (d.exists())
            for (const QFileInfo &fi : d.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::DirsFirst | QDir::Name | QDir::IgnoreCase))
                l << fi.absoluteFilePath();
    } else if (loc == "::computer") {
        for (const char *k : { "Desktop", "Documents", "Downloads", "Music", "Pictures", "Videos" }) add(h + "/" + k);
        add("/");
        for (const QString &base : { QString("/media/") + qgetenv("USER"), QString("/run/media/") + qgetenv("USER"), QString("/mnt") }) {
            QDir d(base);
            if (d.exists()) for (const QFileInfo &fi : d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) add(fi.absoluteFilePath());
        }
    } else if (loc == "::favorites") {
        add(h + "/Desktop"); add(h + "/Downloads"); add(h);
    } else if (loc.startsWith('/')) {
        QDir d(loc);
        for (const QFileInfo &fi : d.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                                                   QDir::DirsFirst | QDir::Name | QDir::IgnoreCase))
            l << fi.absoluteFilePath();
    }
    return l;
}
static QString shns_parent(const QString &loc)    /* "" for none (the Desktop) */
{
    if (loc == "::desktop") return QString();
    if (shx_vloc(loc)) return shx_vparent(loc);
    if (loc == "::computer" || loc == "::favorites") return "::desktop";
    if (loc == "/") return "::computer";
    QString p = QFileInfo(loc).absolutePath();
    return p.isEmpty() ? QString("::computer") : p;
}
static vb_u32 shns_attrs(const QString &loc)       /* SFGAO_ */
{
    if (loc.startsWith("::")) return 0x20000000u | 0x80000000u | 0x10000000u | 0x100u;   /* FOLDER, HASSUBFOLDER, FILESYSANCESTOR, DROPTARGET */
    QFileInfo fi(loc);
    if (!fi.exists()) return 0;
    vb_u32 a = 0x40000000u | 0x1 | 0x2 | 0x10 | 0x20 | 0x40;   /* FILESYSTEM, CANCOPY / MOVE / RENAME / DELETE, HASPROPSHEET */
    if (fi.isDir()) {
        a |= 0x20000000u | 0x10000000u | 0x100u | 0x01000000u;   /* FOLDER, FILESYSANCESTOR, DROPTARGET, BROWSABLE? (STORAGE) */
        QDir d(loc);
        if (!d.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden).isEmpty()) a |= 0x80000000u;   /* HASSUBFOLDER */
    } else a |= 0x400000u | 0x8u;               /* STREAM, STORAGEANCESTOR? (CANLINK) */
    if (fi.isSymLink()) a |= 0x10000u;          /* LINK */
    if (fi.isHidden()) a |= 0x80000u;           /* HIDDEN */
    if (!fi.isWritable()) a |= 0x40000u;        /* READONLY */
    return a;
}
static vb_i32 shns_pidl_loc(const QString &loc) { return vb_pidl_make(loc.toUtf8().constData()); }
static int shns_find(QString path);
static vbobj shns_new_loc(int kind, const QString &loc)   /* (a temporary reference) */
{
    int prn = loc.startsWith("::printers") ? shns_find(loc) : SHNS_PATH;
    vbobj o = vb_onew(shns_cls(kind));
    if (!o) return o;
    ShNs *s = (ShNs *)o;
    s->prn = prn == SHNS_PATH || prn >= -1 ? prn : -1;
    if (prn == SHNS_PATH) s->path = new QString(loc);
    return o;
}
static vb_i32 shns_give_loc(int kind, const QString &loc, void **pp)
{
    if (!pp) return SHNS_POINTER;
    vbobj o = shns_new_loc(kind, loc);
    if (!o) return (vb_i32)0x8007000E;
    vb_oaddref(o);
    *pp = (void *)&((ShNs *)o)->itf;
    return SHNS_OK;
}
/* the index of a place's icon in the system image lists (SHGetFileInfo of winapi_ext.inc with its item list) */
static vb_i32 shns_sysicon(const QString &loc, bool small)
{
    unsigned char sfi[700]; memset(sfi, 0, sizeof sfi);
    vb_dllarg a[5];
    memset(a, 0, sizeof a);
    a[0].kind = VBD_INT; a[0].i = shns_pidl_loc(loc);
    a[1].kind = VBD_INT; a[1].i = 0;
    a[2].kind = VBD_PTR; a[2].p = sfi;
    a[3].kind = VBD_INT; a[3].i = 692;
    a[4].kind = VBD_INT; a[4].i = 0x8 | 0x4000 | (small ? 1 : 0);   /* SHGFI_PIDL, SYSICONINDEX, SMALLICON */
    shgetfileinfo(5, a, true);
    vb_i32 ix; memcpy(&ix, sfi + 4, 4);
    return ix;
}
static QIcon shns_icon_loc(const QString &loc)
{
    static QFileIconProvider *prov = nullptr;
    if (!prov) prov = new QFileIconProvider;
    shell_icon_theme();
    if (loc == "::computer") return QIcon::fromTheme("computer", prov->icon(QFileIconProvider::Computer));
    if (loc == "::desktop") return QIcon::fromTheme("user-desktop", prov->icon(QFileIconProvider::Desktop));
    if (loc == "::favorites") return QIcon::fromTheme("user-bookmarks", QIcon::fromTheme("bookmarks", prov->icon(QFileIconProvider::Folder)));
    if (loc == "/") return QIcon::fromTheme("drive-harddisk", prov->icon(QFileIconProvider::Drive));
    QFileInfo fi(loc);
    return shell_file_icon(loc, fi.isDir(), fi.exists());
}
static QString shns_type(const QString &loc)
{
    if (loc.startsWith("::")) return "System Folder";
    QFileInfo fi(loc);
    if (loc == "/") return "Local Disk";
    if (fi.isDir()) return "File folder";
    QMimeDatabase db;
    QString t = db.mimeTypeForFile(fi).comment();
    return t.isEmpty() ? (fi.suffix().isEmpty() ? QString("File") : fi.suffix().toUpper() + " File") : t;
}
static QString shns_tip_loc(const QString &loc)
{
    QStringList l;
    l << "Type: " + shns_type(loc);
    QFileInfo fi(loc);
    if (fi.isFile()) {
        double z = (double)fi.size();
        l << (z < 1024 ? QString("Size: %1 bytes").arg((qint64)z) : z < 1048576 ? QString("Size: %1 KB").arg(z / 1024, 0, 'f', 1)
                                                                       : QString("Size: %1 MB").arg(z / 1048576, 0, 'f', 1));
    }
    if (fi.exists() && !loc.startsWith("::")) l << "Date modified: " + fi.lastModified().toString("dd/MM/yyyy HH:mm");
    return l.join("\r\n");
}
/* the known folders (FOLDERID_): their places */
static QString shns_known_loc(const void *rfid)
{
    static const struct { const char *g, *w; } k[] = {
        { "{B4BFCC3A-DB2C-424C-B029-7FE99A87C641}", "::desktop" },          /* Desktop: the root of the namespace */
        { "{FDD39AD0-238F-46AF-ADB4-6C85480369C7}", "~/Documents" }, { "{374DE290-123F-4565-9164-39C4925E467B}", "~/Downloads" },
        { "{4BD8D571-6D19-48D3-BE97-422220080E43}", "~/Music" }, { "{33E28130-4E1E-4676-835A-98395C3BC3BB}", "~/Pictures" },
        { "{18989B1D-99B5-455B-841C-AB7C74E4DDFC}", "~/Videos" }, { "{5E6C858F-0E22-4760-9AFE-EA3317B67173}", "~" },
        { "{0762D272-C50A-4BB0-A382-697DCD729B80}", "/home" }, { "{0AC0837C-BBF8-452A-850D-79D08E667CA7}", "::computer" },
        { "{1777F761-68AD-4D8A-87BD-30B759FA33DD}", "::favorites" }, { "{BFB9D5E0-C6A9-404C-B2B2-AE6DB6AF4968}", "::favorites" },
        { "{F38BF404-1D43-42F2-9305-67DE0B28FC23}", "/usr" }, { "{1AC14E77-02E7-4E5D-B744-2EB1AE5198B7}", "/usr/bin" },
        { "{905E63B6-C1BF-494E-B29C-65B732D3D21A}", "/opt" }, { "{3EB685DB-65F9-4CF6-A03A-E3EF65729F3D}", "~/.local/share" },
        { "{F1B32785-6FBA-4FCF-9D55-7B8E7F157091}", "~/.cache" }, { "{8983036C-27C0-404B-8F08-102D10DCFD74}", "~/.local/share" },
        { "{DFDF76A2-C82A-4D63-906A-5644AC457385}", "/" },               /* Public */
        { "{76FC4E2D-D6AD-4519-A663-37BD56068185}", "::printers" },
        { "{1B3EA5DC-B587-4786-B4EF-BD1DC332AEAE}", "::libraries" },      /* Libraries (20.20.5) */
        { "{7B0DB17D-9CD2-4A93-9733-46CC89022E7C}", "::libraries/Documents" }, { "{2112AB0A-C86A-4FFE-A368-0DE96E47012E}", "::libraries/Music" },
        { "{A990AE9F-A03B-4E80-94BC-9912D7504104}", "::libraries/Pictures" }, { "{491E922F-5643-4AF4-A7EB-4E7A138D8174}", "::libraries/Videos" },
        { "{FD228CB7-AE11-4AE3-864C-16F3910AB8FE}", "/usr/share/fonts" },   /* Fonts */
        { "{B7534046-3ECB-4C18-BE4E-64CD4CB7D6AC}", "~/.local/share/Trash" },   /* RecycleBinFolder */
        { "{62AB5D82-FDC1-4DC3-A9DD-070D1D495D97}", "/var/lib" },        /* ProgramData */
        { "{DE974D24-D9C6-4D3E-BF91-F4455120B917}", "/opt" },            /* ProgramFilesCommon */
        { "{6D809377-6AF0-444B-8957-A3773F02200E}", "/opt" },            /* ProgramFilesX64 */
        { "{7C5A40EF-A0FB-4BFC-874A-C0F2E0B9FA8E}", "/opt" },            /* ProgramFilesX86 */
    };
    for (auto &e : k)
        if (shns_guid(rfid, e.g)) {
            QString w = e.w;
            if (w.startsWith("~")) { w = shns_home() + w.mid(1); if (!QFileInfo(w).isDir()) w = shns_home(); }
            return w;
        }
    return QString();
}
/* (20.20) the interfaces of the items, folders and property stores (any other: E_NOINTERFACE, as Windows - a loose
   answer gave IPropertyStoreCapabilities.IsPropertyWritable(key) the vtable of IPropertyStore: GetCount wrote over the
   program's PROPERTYKEY) */
static bool shns_iid_ok(int kind, const char *iid)
{
    static const char *const any[] = { "{00000000-0000-0000-C000-000000000046}", "{00020400-0000-0000-C000-000000000046}", nullptr };
    static const char *const item[] = { "{43826D1E-E718-42EE-BC55-A1E261C37BFE}", "{7E9FB0D3-919F-4307-AB2E-9B1860310C93}",
        "{BCC18B79-BA16-442F-80C4-8A59C30C463B}", "{B3A4B685-B685-4805-99D9-5DEAD2873236}", "{1079ACFC-29BD-11D3-8E0D-00C04F6837D5}",
        "{0000010C-0000-0000-C000-000000000046}", nullptr };
    static const char *const folder[] = { "{000214E6-0000-0000-C000-000000000046}", "{93F2F68C-1D1B-11D3-A30E-00C04F79ABD1}",
        "{000214E5-0000-0000-C000-000000000046}", "{7D688A70-C613-11D0-999B-00C04FD655E1}", "{1AC3D9F0-175C-11D1-95BE-00609797EA4F}",
        "{000214EA-0000-0000-C000-000000000046}", "{1079ACFC-29BD-11D3-8E0D-00C04F6837D5}", "{0000010C-0000-0000-C000-000000000046}",
        "{B3A4B685-B685-4805-99D9-5DEAD2873236}", nullptr };
    static const char *const store[] = { "{886D8EEB-8CF2-4446-8D02-CDBA1DBDCF99}", nullptr };
    static const char *const en[] = { "{70629033-E363-4A28-A567-0DB78006E6D7}", nullptr };
    const char *const *l = kind == SHNS_ITEM ? item : kind == SHNS_FOLDER ? folder : kind == SHNS_STORE ? store : kind == SHNS_ENUM ? en : nullptr;
    if (!l || !iid || !*iid) return true;       /* (the others: as before) */
    for (int i = 0; any[i]; i++) if (!strcasecmp(any[i], iid)) return true;
    for (int i = 0; l[i]; i++) if (!strcasecmp(l[i], iid)) return true;
    return false;
}
static bool shns_iid_ok_bin(int kind, const void *riid)
{
    if (!riid) return true;
    const unsigned char *g = (const unsigned char *)riid;
    vb_u32 d1; vb_u16 d2, d3; memcpy(&d1, g, 4); memcpy(&d2, g + 4, 2); memcpy(&d3, g + 6, 2);
    char cs[40];
    snprintf(cs, sizeof cs, "{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", d1, d2, d3, g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
    return shns_iid_ok(kind, cs);
}
/* QueryInterface: the object itself (its IShellItemImageFactory: the second interface), with a reference for the
   pointer (dll.c: vb_com_from_unk takes it - without it fafalone's ucShellTree freed its folder while pIcon held it) */
static vb_i32 shns_qi(void *t, const void *riid, void **pv)
{
    if (!pv) return SHNS_POINTER;
    ShNs *s = shns_of(t);
    if (!s) { *pv = 0; return (vb_i32)0x80004002; }
    if (const ShIfDef *d = shx_ifdef_bin(s->kind, riid)) { vb_oaddref((vbobj)s); *pv = shx_ptr(s, d->slot); return SHNS_OK; }
    if (shx_strict(s->kind) && !shns_guid(riid, "{00000000-0000-0000-C000-000000000046}")) { *pv = 0; return (vb_i32)0x80004002; }
    if (!shns_iid_ok_bin(s->kind, riid)) { *pv = 0; return (vb_i32)0x80004002; }
    vb_oaddref((vbobj)s);
    *pv = shns_guid(riid, "{BCC18B79-BA16-442F-80C4-8A59C30C463B}") ? (void *)&s->img : (void *)&s->itf;
    return SHNS_OK;
}
static vb_u32 shns_addref(void *t) { (void)t; return 1; }
static vb_u32 shns_release(void *t) { (void)t; return 1; }
static vb_i32 shns_notimpl(void *t) { (void)t; return SHNS_NOTIMPL; }

/* IKnownFolderManager: FolderIdFromCsidl, FolderIdToCsidl, GetFolderIds, GetFolder, GetFolderByName, RegisterFolder,
   UnregisterFolder, FindFolderFromPath, FindFolderFromIDList, Redirect */
static vb_i32 kfm_FolderIdFromCsidl(void *t, vb_i64 csidl, void *id)
{
    (void)t;
    if ((csidl & 0xFF) != 4) return SHNS_INVALIDARG;
    shns_guid_put(id, SHNS_FOLDERID_PRINTERS);
    return SHNS_OK;
}
static vb_i32 kfm_FolderIdToCsidl(void *t, const void *id, vb_i32 *c)
{
    (void)t;
    if (!shns_guid(id, SHNS_FOLDERID_PRINTERS)) return SHNS_INVALIDARG;
    if (c) *c = 4;
    return SHNS_OK;
}
static vb_i32 kfm_GetFolder(void *t, const void *id, void **pp)
{
    (void)t;
    if (shns_guid(id, SHNS_FOLDERID_PRINTERS)) return shns_give(SHNS_KF, -1, pp);
    QString loc = shns_known_loc(id);
    if (loc.isEmpty()) return (vb_i32)0x80070002;
    return shns_give_loc(SHNS_KF, loc, pp);
}
static vb_i32 kfm_GetFolderByName(void *t, vb_i64 psz, void **pp)
{
    (void)t;
    const vb_wchar *w = psz ? (const vb_wchar *)vb_ptr_try(psz, 2) : nullptr;
    QString n;
    if (w) { int k = 0; while (w[k]) k++; n = QString::fromUtf16((const char16_t *)w, k); }
    if (n.compare("PrintersFolder", Qt::CaseInsensitive)) return (vb_i32)0x80070002;
    return shns_give(SHNS_KF, -1, pp);
}
static void *const kfm_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)kfm_FolderIdFromCsidl, (void *)kfm_FolderIdToCsidl, (void *)shns_notimpl /* GetFolderIds */,
    (void *)kfm_GetFolder, (void *)kfm_GetFolderByName, (void *)shns_notimpl /* RegisterFolder */,
    (void *)shns_notimpl /* UnregisterFolder */, (void *)shns_notimpl /* FindFolderFromPath */,
    (void *)shns_notimpl /* FindFolderFromIDList */, (void *)shns_notimpl /* Redirect */,
};
/* IKnownFolder: GetId, GetCategory, GetShellItem, GetPath, SetPath, GetIDList, GetFolderType,
   GetRedirectionCapabilities, GetFolderDefinition */
static vb_i32 kf_GetId(void *t, void *id) { (void)t; shns_guid_put(id, SHNS_FOLDERID_PRINTERS); return SHNS_OK; }
static vb_i32 kf_GetCategory(void *t, vb_i32 *c) { (void)t; if (c) *c = 1; return SHNS_OK; }   /* KF_CATEGORY_VIRTUAL */
static vb_i32 kf_GetShellItem(void *t, vb_i64 flags, const void *riid, void **pp)
{
    (void)flags; (void)riid;
    ShNs *s = shns_of(t);
    if (shns_is_path(s)) return shns_give_loc(SHNS_ITEM, *s->path, pp);
    return shns_give(SHNS_ITEM, -1, pp);
}
static QString shns_fspath(const QString &loc)   /* a known folder's path in the file system (the Desktop: ~/Desktop) */
{
    if (loc == "::desktop") { QString d = shns_home() + "/Desktop"; return QFileInfo(d).isDir() ? d : shns_home(); }
    return loc.startsWith('/') ? loc : QString();
}
static vb_i32 kf_GetPath(void *t, vb_i64 flags, vb_i32 *p)
{
    (void)flags;
    ShNs *s = shns_of(t);
    if (p) *p = 0;
    QString f = shns_is_path(s) ? shns_fspath(*s->path) : QString();
    if (f.isEmpty()) return SHNS_FAIL;
    if (p) *p = shns_bstr(shns_winpath(f));
    return SHNS_OK;
}
static vb_i32 kf_GetIDList(void *t, vb_i64 flags, vb_i32 *p)
{
    (void)flags;
    ShNs *s = shns_of(t);
    if (!p) return SHNS_POINTER;
    *p = shns_is_path(s) ? shns_pidl_loc(*s->path) : shns_pidl(-1);
    return SHNS_OK;
}
static void *const kf_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)kf_GetId, (void *)kf_GetCategory, (void *)kf_GetShellItem, (void *)kf_GetPath, (void *)shns_notimpl /* SetPath */,
    (void *)kf_GetIDList, (void *)shns_notimpl /* GetFolderType */, (void *)shns_notimpl /* GetRedirectionCapabilities */,
    (void *)shns_notimpl /* GetFolderDefinition */,
};
/* IShellItem: BindToHandler, GetParent, GetDisplayName, GetAttributes, Compare; IShellItem2: GetPropertyStore,
   GetPropertyStoreWithCreateObject, GetPropertyStoreForKeys, GetPropertyDescriptionList, Update, GetProperty, GetCLSID,
   GetFileTime, GetInt32, GetString, GetUInt32, GetUInt64, GetBool */
static vb_i32 shx_ui_object(const QStringList &items, const void *riid, void **pp);   /* (shellops.inc) */
static vb_i32 shx_view(const QString &loc, void **pp);
static vb_i32 si_BindToHandler(void *t, vb_i64 pbc, const void *bhid, const void *riid, void **pp)
{
    (void)pbc; (void)riid;
    ShNs *s = shns_of(t);
    if (!s) return SHNS_FAIL;
    if (shns_is_path(s)) {
        if (shns_guid(bhid, SHNS_BHID_ENUMITEMS) && (shns_attrs(*s->path) & 0x20000000u)) {
            vb_i32 hr = shns_give_loc(SHNS_ENUM, *s->path, pp);
            if (!hr) { ShNs *e = shns_of(*pp); e->list = new QStringList(shns_children(*s->path)); }
            return hr;
        }
        if (shns_guid(bhid, "{3981E224-F559-11D3-8E3A-00C04F6837D5}") && (shns_attrs(*s->path) & 0x20000000u))   /* BHID_SFObject */
            return shns_give_loc(SHNS_FOLDER, *s->path, pp);
        if (shns_guid(bhid, SHNS_BHID_SFUIOBJECT) && shns_guid(riid, "{00021500-0000-0000-C000-000000000046}"))   /* IQueryInfo */
            return shns_give_loc(SHNS_QINFO, *s->path, pp);
        if (shns_guid(bhid, "{3981E226-F559-11D3-8E3A-00C04F6837D5}") && (shns_attrs(*s->path) & 0x20000000u))   /* BHID_SFViewObject */
            return shx_view(*s->path, pp);
        /* (20.20) BHID_SFUIObject: IContextMenu, IDataObject, IDropTarget, IExtractIcon; BHID_DataObject */
        if (shns_guid(bhid, SHNS_BHID_SFUIOBJECT) || shns_guid(bhid, "{B8C0BD9F-ED24-455C-83E6-D5390C4FE8C4}"))
            return shx_ui_object(QStringList{ *s->path }, riid, pp);
        return SHNS_NOTIMPL;
    }
    if (s->prn < 0 && shns_guid(bhid, SHNS_BHID_ENUMITEMS)) return shns_give(SHNS_ENUM, -1, pp);
    if (s->prn >= 0 && shns_guid(bhid, SHNS_BHID_SFUIOBJECT)) return shns_give(SHNS_QINFO, s->prn, pp);   /* IQueryInfo */
    return SHNS_NOTIMPL;
}
static vb_i32 si_GetParent(void *t, void **pp)
{
    ShNs *s = shns_of(t);
    if (shns_is_path(s)) {
        QString p = shns_parent(*s->path);
        if (p.isEmpty()) return (vb_i32)0x800401E5;
        return shns_give_loc(SHNS_ITEM, p, pp);
    }
    if (!s || s->prn < 0) return (vb_i32)0x800401E5;   /* MK_E_NOOBJECT */
    return shns_give(SHNS_ITEM, -1, pp);
}
static vb_i32 si_GetDisplayName(void *t, vb_i64 sigdn, vb_i32 *psz)
{
    ShNs *s = shns_of(t);
    if (!s || !psz) return SHNS_POINTER;
    *psz = 0;
    vb_u32 k = (vb_u32)sigdn;
    if (shns_is_path(s)) {
        const QString &loc = *s->path;
        QString n;
        if (k == 0x80058000u) { if (!loc.startsWith('/')) return SHNS_INVALIDARG; n = shns_winpath(loc); }   /* SIGDN_FILESYSPATH */
        else if (k == 0x80068000u) { if (!loc.startsWith('/')) return SHNS_INVALIDARG; n = "file:///" + shns_winpath(loc).replace('\\', '/'); }
        else if (k == 0x80028000u || k == 0x8004C000u || k == 0x80018001u)   /* DESKTOPABSOLUTEPARSING, -EDITING, PARENTRELATIVEFORADDRESSBAR? */
            n = k == 0x80028000u ? shns_winpath(loc == "::desktop" ? shns_fspath(loc) : loc) : shns_display(loc);   /* (the Desktop's: its folder, as Windows) */
        else if (k == 0x8001C001u || k == 0x80031001u) {   /* PARENTRELATIVEPARSING, PARENTRELATIVEEDITING */
            n = loc.startsWith("::") ? shns_winpath(loc) : loc == "/" ? QString("C:\\") : QFileInfo(loc).fileName();
        } else n = shns_display(loc);           /* NORMALDISPLAY, PARENTRELATIVE ... */
        *psz = shns_bstr(n);
        return SHNS_OK;
    }
    QString n = shns_name(s->prn);
    if (k == 0x80058000u || k == 0x80068000u) return SHNS_INVALIDARG;   /* SIGDN_FILESYSPATH, URL: none */
    if (k == 0x80028000u || (k == 0x8001C001u && s->prn < 0))            /* SIGDN_DESKTOPABSOLUTEPARSING */
        n = "::{2227A280-3AEA-1069-A2DE-08002B30309D}" + (s->prn >= 0 ? "\\" + n : QString());
    *psz = shns_bstr(n);
    return SHNS_OK;
}
static vb_i32 si_GetAttributes(void *t, vb_i64 mask, vb_u32 *attr)
{
    ShNs *s = shns_of(t);
    if (!s) return SHNS_FAIL;
    vb_u32 a = shns_is_path(s) ? shns_attrs(*s->path) : s->prn < 0 ? (0x20000000u | 0x80000000u) : (0x4u | 0x40u);   /* FOLDER, HASSUBFOLDER; CANLINK, HASPROPSHEET */
    a &= (vb_u32)mask;
    if (attr) *attr = a;
    return a == (vb_u32)mask ? SHNS_OK : SHNS_FALSE;
}
static vb_i32 si_GetPropertyStore(void *t, vb_i64 flags, const void *riid, void **pp)
{
    (void)flags; (void)riid;
    ShNs *s = shns_of(t);
    if (!s) return SHNS_FAIL;
    if (shns_is_path(s)) return shns_give_loc(SHNS_STORE, *s->path, pp);
    return shns_give(SHNS_STORE, s->prn, pp);
}
/* Compare(psi, hint, piOrder): the same place 0, else the order of their names */
static vb_i32 si_Compare(void *t, void *psi, vb_i64 hint, vb_i32 *order)
{
    (void)hint;
    ShNs *a = shns_of(t);
    vbobj ob = shns_object(psi);
    ShNs *b = ob ? (ShNs *)ob : nullptr;
    if (!a || !b || !order) return SHNS_INVALIDARG;
    QString x = shns_is_path(a) ? *a->path : "::printers/" + shns_name(a->prn), y = shns_is_path(b) ? *b->path : "::printers/" + shns_name(b->prn);
    int c = x == y ? 0 : QString::compare(shns_is_path(a) ? shns_display(x) : x, shns_is_path(b) ? shns_display(y) : y, Qt::CaseInsensitive);
    if (c == 0 && x != y) c = x < y ? -1 : 1;
    *order = c < 0 ? -1 : c > 0 ? 1 : 0;
    return c == 0 ? SHNS_OK : SHNS_FALSE;
}
static int shps_find(const unsigned char *key);   /* (propsys.inc) */
static void shps_value(const QString &loc, int i, unsigned char *v);
static vb_i32 shns_prop_loc(const QString &loc, const unsigned char *key, unsigned char *var)
{
    if (!key || !var) return SHNS_POINTER;
    shps_value(loc, shps_find(key), var);        /* (VT_EMPTY for a property it has not) */
    return SHNS_OK;
}
/* IShellItem2: GetPropertyStoreForKeys (the store of the item), GetFileTime, GetInt32, GetString, GetUInt32, GetUInt64,
   GetBool (its value of a property: E_INVALIDARG when it has none / another type, as propsys' PropVariantTo...) */
static vb_i32 si_GetPropertyStoreForKeys(void *t, const void *keys, vb_i64 n, vb_i64 flags, const void *riid, void **pp)
{
    (void)keys; (void)n;
    return si_GetPropertyStore(t, flags, riid, pp);
}
static vb_i32 shns_itemval(void *t, const unsigned char *key, unsigned char *v)
{
    ShNs *s = shns_of(t);
    memset(v, 0, 16);
    if (!s) return SHNS_FAIL;
    return shns_is_path(s) ? shns_prop_loc(*s->path, key, v) : shns_prop(s->prn, key, v);
}
static vb_i32 si_GetFileTime(void *t, const unsigned char *key, unsigned char *ft)
{
    unsigned char v[16]; shns_itemval(t, key, v);
    vb_u16 vt; memcpy(&vt, v, 2);
    if (!ft) return SHNS_POINTER;
    if (vt != 64) { memset(ft, 0, 8); return SHNS_INVALIDARG; }
    memcpy(ft, v + 8, 8);
    return SHNS_OK;
}
static vb_i32 si_GetInt32(void *t, const unsigned char *key, vb_i32 *x)
{
    unsigned char v[16]; shns_itemval(t, key, v);
    vb_u16 vt; memcpy(&vt, v, 2);
    if (!x) return SHNS_POINTER;
    *x = 0;
    if (vt != 3 && vt != 19 && vt != 22 && vt != 23 && vt != 2 && vt != 11) return SHNS_INVALIDARG;
    if (vt == 2 || vt == 11) { vb_i16 h; memcpy(&h, v + 8, 2); *x = h; } else memcpy(x, v + 8, 4);
    return SHNS_OK;
}
static vb_i32 si_GetUInt64(void *t, const unsigned char *key, unsigned char *x)
{
    unsigned char v[16]; shns_itemval(t, key, v);
    vb_u16 vt; memcpy(&vt, v, 2);
    if (!x) return SHNS_POINTER;
    memset(x, 0, 8);
    if (vt == 20 || vt == 21) { memcpy(x, v + 8, 8); return SHNS_OK; }
    if (vt == 3 || vt == 19) { vb_u64 u = 0; vb_u32 l; memcpy(&l, v + 8, 4); u = l; memcpy(x, &u, 8); return SHNS_OK; }
    return SHNS_INVALIDARG;
}
static vb_i32 si_GetString(void *t, const unsigned char *key, vb_i32 *psz)
{
    unsigned char v[16]; shns_itemval(t, key, v);
    vb_u16 vt; memcpy(&vt, v, 2);
    if (!psz) return SHNS_POINTER;
    *psz = 0;
    if (vt != 8 && vt != 31) return SHNS_INVALIDARG;
    vb_i32 n; memcpy(&n, v + 8, 4);
    *psz = n;                                   /* (the BSTR of the value: the caller frees it, CoTaskMemFree) */
    return SHNS_OK;
}
static vb_i32 si_GetBool(void *t, const unsigned char *key, vb_i32 *b)
{
    unsigned char v[16]; shns_itemval(t, key, v);
    vb_u16 vt; memcpy(&vt, v, 2);
    if (!b) return SHNS_POINTER;
    *b = 0;
    if (vt != 11) return SHNS_INVALIDARG;
    vb_i16 h; memcpy(&h, v + 8, 2); *b = h ? 1 : 0;
    return SHNS_OK;
}
static vb_i32 si_GetProperty(void *t, const unsigned char *key, unsigned char *var)
{
    ShNs *s = shns_of(t);
    if (!s) return SHNS_FAIL;
    if (shns_is_path(s)) return shns_prop_loc(*s->path, key, var);
    return shns_prop(s->prn, key, var);
}
static void *const si_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)si_BindToHandler, (void *)si_GetParent, (void *)si_GetDisplayName, (void *)si_GetAttributes,
    (void *)si_Compare,
    (void *)si_GetPropertyStore, (void *)shns_notimpl /* GetPropertyStoreWithCreateObject */,
    (void *)si_GetPropertyStoreForKeys, (void *)shns_notimpl /* GetPropertyDescriptionList */,
    (void *)shns_notimpl /* Update */, (void *)si_GetProperty, (void *)shns_notimpl /* GetCLSID */,
    (void *)si_GetFileTime, (void *)si_GetInt32, (void *)si_GetString,
    (void *)si_GetInt32 /* GetUInt32 */, (void *)si_GetUInt64, (void *)si_GetBool,
};
/* (20.20.6) thumbnails as the desktop has them: freedesktop.org's thumbnail cache (~/.cache/thumbnails/normal, large,
   x-large, xx-large: <md5 of the file's URI>.png with Thumb::URI / Thumb::MTime) and its thumbnailers
   (/usr/share/thumbnailers/<name>.thumbnailer: ffmpegthumbnailer for the videos, the PDF / font / SVG ones ...), whose
   new thumbnails go into the cache as the file managers put them there */
struct ShThumbr { QStringList mimes; QString exec; };
static std::vector<ShThumbr> &shth_list(void)
{
    static std::vector<ShThumbr> v;
    static bool done = false;
    if (done) return v;
    done = true;
    QStringList dirs;
    QString dh = qEnvironmentVariable("XDG_DATA_HOME");
    dirs << (dh.isEmpty() ? QDir::homePath() + "/.local/share" : dh);
    QString dd = qEnvironmentVariable("XDG_DATA_DIRS");
    dirs << (dd.isEmpty() ? QString("/usr/local/share:/usr/share") : dd).split(':', Qt::SkipEmptyParts);
    for (const QString &d : dirs) {
        QDir t(d + "/thumbnailers");
        for (const QFileInfo &fi : t.entryInfoList({ "*.thumbnailer" }, QDir::Files, QDir::Name)) {
            QFile f(fi.absoluteFilePath());
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
            ShThumbr r; QString tryexec;
            bool sec = false;
            while (!f.atEnd()) {
                QString l = QString::fromUtf8(f.readLine(8192)).trimmed();
                if (l.startsWith('[')) { sec = l == "[Thumbnailer Entry]"; continue; }
                if (!sec) continue;
                if (l.startsWith("TryExec=")) tryexec = l.mid(8);
                else if (l.startsWith("Exec=")) r.exec = l.mid(5);
                else if (l.startsWith("MimeType=")) r.mimes = l.mid(9).split(';', Qt::SkipEmptyParts);
            }
            if (r.exec.isEmpty() || r.mimes.isEmpty()) continue;
            if (!tryexec.isEmpty() && (tryexec.startsWith('/') ? !QFileInfo(tryexec).isExecutable()
                                                               : QStandardPaths::findExecutable(tryexec).isEmpty())) continue;
            v.push_back(r);
        }
    }
    return v;
}
static QString shth_cache(void)
{
    QString c = qEnvironmentVariable("XDG_CACHE_HOME");
    return (c.isEmpty() ? QDir::homePath() + "/.cache" : c) + "/thumbnails";
}
/* the thumbnail of a file no bigger than side (0: none); cacheonly: only one the cache has */
static QImage shth_get(const QString &path, int side, bool cacheonly)
{
    QFileInfo fi(path);
    if (!fi.isFile()) return QImage();
    QString uri = QString::fromUtf8(QUrl::fromLocalFile(fi.absoluteFilePath()).toEncoded());
    QString md5 = QString::fromLatin1(QCryptographicHash::hash(uri.toUtf8(), QCryptographicHash::Md5).toHex());
    QString mt = QString::number(fi.lastModified().toSecsSinceEpoch());
    static const char *const dn[4] = { "normal", "large", "x-large", "xx-large" };
    static const int px[4] = { 128, 256, 512, 1024 };
    int want = side <= 128 ? 0 : side <= 256 ? 1 : side <= 512 ? 2 : 3;
    QString base = shth_cache();
    for (int k : { want, want + 1, want + 2, want + 3, want - 1, want - 2, want - 3 }) {
        if (k < 0 || k > 3) continue;
        QString f = base + "/" + dn[k] + "/" + md5 + ".png";
        if (!QFileInfo::exists(f)) continue;
        QImageReader r(f);
        QImage img = r.read();
        if (img.isNull() || img.text("Thumb::MTime") != mt) continue;
        return img;
    }
    if (cacheonly) return QImage();
    QString fail = base + "/fail/linbasic-studio/" + md5 + ".png";
    if (QFileInfo::exists(fail)) {
        QImageReader r(fail);
        QImage img = r.read();
        if (!img.isNull() && img.text("Thumb::MTime") == mt) return QImage();
    }
    QMimeDatabase db;
    QMimeType mime = db.mimeTypeForFile(fi);
    const ShThumbr *use = nullptr;
    for (const ShThumbr &t : shth_list()) {
        for (const QString &m : t.mimes)
            if (mime.name() == m || mime.aliases().contains(m) || mime.inherits(m)) { use = &t; break; }
        if (use) break;
    }
    if (!use) return QImage();
    QTemporaryDir tmp;
    if (!tmp.isValid()) return QImage();
    QString out = tmp.path() + "/thumb.png";
    QStringList w = QProcess::splitCommand(use->exec);
    if (w.isEmpty()) return QImage();
    for (QString &x : w) {
        QString y;
        for (int i = 0; i < x.size(); i++) {
            if (x[i] == '%' && i + 1 < x.size()) {
                QChar c = x[++i];
                if (c == 'i') y += fi.absoluteFilePath(); else if (c == 'u') y += uri; else if (c == 'o') y += out;
                else if (c == 's') y += QString::number(px[want]); else if (c == '%') y += '%';
            } else y += x[i];
        }
        x = y;
    }
    QProcess p;
    p.start(w[0], w.mid(1));
    bool ok = p.waitForStarted(3000) && p.waitForFinished(20000);
    if (!ok) { p.kill(); p.waitForFinished(500); }
    QImage img(out);
    auto save = [&](QImage im, const QString &file) {
        QDir().mkpath(QFileInfo(file).absolutePath());
        QFile::setPermissions(QFileInfo(file).absolutePath(), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        im.setText("Thumb::URI", uri);
        im.setText("Thumb::MTime", mt);
        im.setText("Thumb::Size", QString::number(fi.size()));
        im.setText("Software", "LinBASIC Studio");
        QString t = file + QString(".lb%1.tmp").arg(QCoreApplication::applicationPid());
        if (im.save(t, "PNG")) { QFile::remove(file); QFile::rename(t, file); } else QFile::remove(t);
    };
    if (img.isNull()) {                         /* (the spec's failure record: not asked again) */
        if (ok) { QImage f(1, 1, QImage::Format_ARGB32); f.fill(Qt::transparent); save(f, fail); }
        return QImage();
    }
    if (img.width() > px[want] || img.height() > px[want])
        img = img.scaled(px[want], px[want], Qt::KeepAspectRatio, Qt::SmoothTransformation);
    save(img, base + "/" + dn[want] + "/" + md5 + ".png");
    return img;
}
/* IShellItemImageFactory: GetImage(size (cx, cy), flags, HBITMAP *): a picture's own image or the thumbnail of the
   desktop (shth_get), else the icon - SIIGBF_ICONONLY 4: the icon; SIIGBF_THUMBNAILONLY 8: a thumbnail or E_FAIL, as
   Windows (ucShellBrowse then asks for the icon); SIIGBF_INCACHEONLY 0x10: none made now */
static vb_i32 sif_GetImage(void *t, vb_i64 cx, vb_i64 cy, vb_i64 flags, vb_i32 *phbm)
{
    ShNs *s = shns_of(t);
    if (!phbm) return SHNS_POINTER;
    *phbm = 0;
    int w = (int)std::min<vb_i64>(std::max<vb_i64>(cx, 1), 512), h = (int)std::min<vb_i64>(std::max<vb_i64>(cy, 1), 512);
    int side = std::min(w, h);
    QImage img(w, h, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    QImage ic;
    if (shns_is_path(s)) {
        if (!(flags & 0x4) && s->path->startsWith('/') && QFileInfo(*s->path).isFile()) {   /* (not SIIGBF_ICONONLY) */
            ic = shth_get(*s->path, side, true);
            if (ic.isNull()) {
                QImageReader r(*s->path);
                if (r.canRead() && r.size().isValid() && (qint64)r.size().width() * r.size().height() < 40000000LL) {
                    QSize z = r.size(); z.scale(side, side, Qt::KeepAspectRatio); r.setScaledSize(z);
                    ic = r.read();
                }
            }
            if (ic.isNull() && !(flags & 0x10)) ic = shth_get(*s->path, side, false);
            if (!ic.isNull()) {
                if (ic.width() > side || ic.height() > side || ((flags & 0x100) && ic.width() < side && ic.height() < side))
                    ic = ic.scaled(side, side, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                ic = ic.convertToFormat(QImage::Format_ARGB32);
            }
        }
        if (ic.isNull() && (flags & 0x8)) return SHNS_FAIL;   /* SIIGBF_THUMBNAILONLY: no thumbnail */
        if (ic.isNull()) ic = shns_icon_loc(*s->path).pixmap(side, side).toImage().convertToFormat(QImage::Format_ARGB32);
    } else ic = shns_icon().pixmap(side, side).toImage().convertToFormat(QImage::Format_ARGB32);
    if (!ic.isNull()) {
        QPainter p(&img);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawImage(QRect((w - ic.width()) / 2, (h - ic.height()) / 2, ic.width(), ic.height()), ic);
    }
    GdiObj o; o.type = 3; o.bmp = new_bitmap(w, h); o.bmp->img = img;
    *phbm = gdi_new(o);
    return SHNS_OK;
}
static void *const sif_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)sif_GetImage,
};
/* IEnumShellItems: Next(celt, rgelt, pceltFetched), Skip, Reset, Clone */
static vb_i32 esi_Next(void *t, vb_i64 celt, void **rg, vb_u32 *fetched)
{
    ShNs *s = shns_of(t);
    if (fetched) *fetched = 0;
    if (!s || !rg || celt < 1) return SHNS_INVALIDARG;
    if (s->list) {
        if (s->pos >= s->list->size()) return SHNS_FALSE;
        vb_i32 hr = shns_give_loc(SHNS_ITEM, s->list->at(s->pos), rg);
        if (hr) return hr;
        s->pos++;
        if (fetched) *fetched = 1;
        return celt == 1 ? SHNS_OK : SHNS_FALSE;
    }
    if (s->pos >= (int)shns_printers().size()) return SHNS_FALSE;
    vb_i32 hr = shns_give(SHNS_ITEM, s->pos, rg);   /* (one at a time: celt is 1 in VB6's programs) */
    if (hr) return hr;
    s->pos++;
    if (fetched) *fetched = 1;
    return celt == 1 ? SHNS_OK : SHNS_FALSE;
}
static vb_i32 esi_Skip(void *t, vb_i64 n)
{
    ShNs *s = shns_of(t);
    if (!s) return SHNS_FAIL;
    s->pos += (int)n;
    return s->pos <= (s->list ? s->list->size() : (int)shns_printers().size()) ? SHNS_OK : SHNS_FALSE;
}
static vb_i32 esi_Reset(void *t) { ShNs *s = shns_of(t); if (s) s->pos = 0; return SHNS_OK; }
static void *const esi_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)esi_Next, (void *)esi_Skip, (void *)esi_Reset, (void *)shns_notimpl /* Clone */,
};
/* IPropertyStore: GetCount, GetAt, GetValue, SetValue, Commit */
static const int shps_store_keys[] = { 0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11 };   /* (the properties of a place's store: propsys.inc) */
static void shps_key(int i, unsigned char *key);
static vb_i32 ps_GetCount(void *t, vb_u32 *n)
{
    ShNs *s = shns_of(t);
    if (n) *n = shns_is_path(s) ? (vb_u32)(sizeof shps_store_keys / sizeof shps_store_keys[0]) : s && s->prn >= 0 ? 5 : 1;
    return SHNS_OK;
}
static vb_i32 ps_GetAt(void *t, vb_i64 i, unsigned char *key)
{
    ShNs *s = shns_of(t);
    if (shns_is_path(s)) {
        if (!key || i < 0 || i >= (vb_i64)(sizeof shps_store_keys / sizeof shps_store_keys[0])) return SHNS_INVALIDARG;
        shps_key(shps_store_keys[i], key);
        return SHNS_OK;
    }
    static const vb_u32 pids[] = { 10, 3, 4, 5, 7 };
    if (!s || !key || i < 0 || i >= (s->prn >= 0 ? 5 : 1)) return SHNS_INVALIDARG;
    shns_guid_put(key, i == 0 ? SHNS_FMTID_STORAGE : SHNS_FMTID_PRINTER);
    memcpy(key + 16, &pids[i], 4);
    return SHNS_OK;
}
static vb_i32 ps_GetValue(void *t, const unsigned char *key, unsigned char *var)
{
    ShNs *s = shns_of(t);
    if (!s) return SHNS_FAIL;
    if (shns_is_path(s)) return shns_prop_loc(*s->path, key, var);
    return shns_prop(s->prn, key, var);
}
static vb_i32 ps_readonly(void *t) { (void)t; return (vb_i32)0x80030005; }   /* STG_E_ACCESSDENIED */
static void *const ps_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)ps_GetCount, (void *)ps_GetAt, (void *)ps_GetValue, (void *)ps_readonly /* SetValue */, (void *)ps_readonly /* Commit */,
};
/* IShellFolder of the Printers folder (IParentAndItem's parent): ParseDisplayName ... SetNameOf, none of them here
   (GetUIObjectOf: no IQueryInfo); IShellIconOverlay's GetOverlayIconIndex by name: no overlay */
/* IShellFolder of a place (20.19.5): ParseDisplayName (a name in it: its item list - the full place, as the runtime's
   item lists are), BindToObject (a folder in it), CompareIDs (by name, folders first), GetAttributesOf,
   GetDisplayNameOf (STRRET_WSTR); the others E_NOTIMPL (fafalone's ucShellBrowse: psfCur.ParseDisplayName, then
   IShellIcon.GetIconOf of the item list) */
static QString sf_loc_of(vb_i64 pidl)
{
    const char *p = pidl ? vb_pidl_path((vb_i32)pidl) : nullptr;
    return p ? QString::fromUtf8(p) : QString();
}
static vb_i32 sf_ParseDisplayName(void *t, vb_i64 hwnd, vb_i64 pbc, vb_i64 psz, vb_u32 *eaten, vb_i32 *ppidl, vb_u32 *attr)
{
    (void)hwnd; (void)pbc;
    ShNs *s = shns_of(t);
    if (ppidl) *ppidl = 0;
    const vb_wchar *w = psz ? (const vb_wchar *)vb_ptr_try(psz, 2) : nullptr;
    if (!s || !w || !ppidl) return SHNS_INVALIDARG;
    int k = 0; while (w[k]) k++;
    QString n = QString::fromUtf16((const char16_t *)w, k), loc;
    if (shns_is_path(s) && s->path->startsWith('/') && !n.contains('\\') && !n.contains(':')) loc = QDir(*s->path).filePath(n);
    else loc = shns_from_parsing(n);
    if (loc.isEmpty() || (loc.startsWith('/') && !QFileInfo::exists(loc))) return (vb_i32)0x80070002;
    *ppidl = shns_pidl_loc(loc);
    if (eaten) *eaten = (vb_u32)k;
    if (attr) *attr &= shns_attrs(loc);
    return SHNS_OK;
}
static vb_i32 sf_BindToObject(void *t, vb_i64 pidl, vb_i64 pbc, const void *riid, void **pp)
{
    (void)t; (void)pbc; (void)riid;
    QString loc = sf_loc_of(pidl);
    if (pp) *pp = 0;
    if (loc.isEmpty() || !(shns_attrs(loc) & 0x20000000u)) return (vb_i32)0x80004002;
    return shns_give_loc(SHNS_FOLDER, loc, pp);
}
static vb_i32 sf_CompareIDs(void *t, vb_i64 lp, vb_i64 p1, vb_i64 p2)
{
    (void)t; (void)lp;
    QString a = sf_loc_of(p1), b = sf_loc_of(p2);
    bool da = (shns_attrs(a) & 0x20000000u) != 0, db = (shns_attrs(b) & 0x20000000u) != 0;
    int c = da != db ? (da ? -1 : 1) : QString::compare(shns_display(a), shns_display(b), Qt::CaseInsensitive);
    return (vb_i32)(vb_u16)(vb_i16)(c < 0 ? -1 : c > 0 ? 1 : 0);
}
static vb_i32 sf_GetAttributesOf(void *t, vb_i64 n, const vb_i32 *apidl, vb_u32 *inout)
{
    (void)t;
    if (!inout) return SHNS_POINTER;
    vb_u32 a = *inout;
    for (vb_i64 i = 0; apidl && i < n; i++) a &= shns_attrs(sf_loc_of(apidl[i]));
    *inout = a;
    return SHNS_OK;
}
static vb_i32 sf_GetDisplayNameOf(void *t, vb_i64 pidl, vb_i64 flags, unsigned char *strret)
{
    (void)t;
    QString loc = sf_loc_of(pidl);
    if (!strret || loc.isEmpty()) return SHNS_INVALIDARG;
    QString n = (flags & 0x8000) ? (loc.startsWith('/') ? shns_winpath(loc) : shns_winpath(loc)) : shns_display(loc);   /* SHGDN_FORPARSING */
    memset(strret, 0, 8);
    vb_i32 b = shns_bstr(n); memcpy(strret + 4, &b, 4);   /* STRRET_WSTR 0, pOleStr */
    return SHNS_OK;
}
static vb_i32 sf_GetUIObjectOf(void *t, vb_i64 hwnd, vb_i64 cidl, const vb_i32 *apidl, const void *riid, vb_u32 *res, void **ppv);
static vb_i32 sf_CreateViewObject(void *t, vb_i64 hwnd, const void *riid, void **pp)
{
    (void)hwnd;
    ShNs *s = shns_of(t);
    if (!shns_is_path(s)) return SHNS_NOTIMPL;
    if (shns_guid(riid, "{000214E3-0000-0000-C000-000000000046}")) return shx_view(*s->path, pp);   /* IShellView */
    return shx_ui_object(QStringList(), riid, pp);
}
/* IShellFolder2 (shellops.inc, 20.20): GetDefaultSearchGUID, EnumSearches, GetDefaultColumn, GetDefaultColumnState,
   GetDetailsEx, GetDetailsOf, MapColumnToSCID */
static vb_i32 sf2_GetDefaultColumn(void *t, vb_i64 res, vb_u32 *sort, vb_u32 *disp);
static vb_i32 sf2_GetDefaultColumnState(void *t, vb_i64 col, vb_u32 *flags);
static vb_i32 sf2_GetDetailsEx(void *t, vb_i64 pidl, const unsigned char *scid, unsigned char *v);
static vb_i32 sf2_GetDetailsOf(void *t, vb_i64 pidl, vb_i64 col, unsigned char *sd);
static vb_i32 sf2_MapColumnToSCID(void *t, vb_i64 col, unsigned char *scid);
static void *const sf_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)sf_ParseDisplayName, (void *)shns_notimpl /* EnumObjects */, (void *)sf_BindToObject,
    (void *)shns_notimpl /* BindToStorage */, (void *)sf_CompareIDs, (void *)sf_CreateViewObject,
    (void *)sf_GetAttributesOf, (void *)sf_GetUIObjectOf, (void *)sf_GetDisplayNameOf,
    (void *)shns_notimpl /* SetNameOf */,
    (void *)shns_notimpl /* GetDefaultSearchGUID */, (void *)shns_notimpl /* EnumSearches */, (void *)sf2_GetDefaultColumn,
    (void *)sf2_GetDefaultColumnState, (void *)sf2_GetDetailsEx, (void *)sf2_GetDetailsOf, (void *)sf2_MapColumnToSCID,
};
/* IQueryInfo of a printer (BindToHandler BHID_SFUIObject): GetInfoTip(dwFlags, LPWSTR *), GetInfoFlags(DWORD *) - the
   tip of Explorer: its status, model, location */
static QString shns_tip(int prn)
{
    auto &v = shns_printers();
    if (prn < 0 || prn >= (int)v.size()) return QString();
    const ShPrn &p = v[(size_t)prn];
    QStringList l;
    if (!p.status.isEmpty()) l << "Status: " + p.status;
    if (!p.model.isEmpty()) l << "Model: " + p.model;
    if (!p.location.isEmpty()) l << "Location: " + p.location;
    if (p.def) l << "Default printer";
    return l.join("\r\n");
}
static vb_i32 qi_GetInfoTip(void *t, vb_i64 flags, vb_i32 *psz)
{
    (void)flags;
    ShNs *s = shns_of(t);
    if (!s || !psz) return SHNS_POINTER;
    *psz = shns_bstr(shns_is_path(s) ? shns_tip_loc(*s->path) : shns_tip(s->prn));
    return SHNS_OK;
}
static vb_i32 qi_GetInfoFlags(void *t, vb_u32 *f) { (void)t; if (f) *f = 0; return SHNS_OK; }
static void *const qi_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)qi_GetInfoTip, (void *)qi_GetInfoFlags,
};
/* DragDropHelper (CLSID 4657278A-411B-11D2-839A-00C04FD918D0): IDropTargetHelper (DragEnter, DragLeave, DragOver,
   Drop, Show) and IDragSourceHelper (InitializeFromBitmap, InitializeFromWindow) of the shell - the drag images of
   Explorer, which Qt draws itself here: each method S_OK (fafalone's ucShellTree: New DragDropHelper was error 429) */
static vb_i32 ddh_ok(void *t) { (void)t; return SHNS_OK; }
static void *const ddh_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)ddh_ok, (void *)ddh_ok, (void *)ddh_ok, (void *)ddh_ok, (void *)ddh_ok, (void *)ddh_ok, (void *)ddh_ok, (void *)ddh_ok,
};
static void *const *psys_vtbl_of(int kind);     /* (propsys.inc) */
static void *const *shns_vtbl_of(int kind)
{
    if (void *const *v = psys_vtbl_of(kind)) return v;
    if (void *const *v = shx_vtbl(kind)) return v;
    switch (kind) {
    case SHNS_KFM: return kfm_vtbl;
    case SHNS_KF: return kf_vtbl;
    case SHNS_ITEM: return si_vtbl;
    case SHNS_ENUM: return esi_vtbl;
    case SHNS_STORE: return ps_vtbl;
    case SHNS_QINFO: return qi_vtbl;
    case SHNS_DDH: return ddh_vtbl;
    default: return sf_vtbl;
    }
}

/* the members the compiler calls by name: IParentAndItem's GetParentAndItem(pidlParent, psf, pidlChild) (ByRef: the
   item lists, the folder), IShellIconOverlay's GetOverlayIconIndex (none), IQueryInfo's GetInfoTip (none) */
static vbvar shns_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind;
    ShNs *s = (ShNs *)vb_oid(o);
    *found = 1;
    std::string n = lower(name);
    if (s) { vbvar r; if (shx_member(s, n, argc, argv, &r)) return r; }
    if (s && s->kind == SHNS_DDH) return vb_v_l(SHNS_OK);   /* (DragDropHelper: every member does nothing) */
    if (n == "getparentanditem" && argc >= 3 && s && shns_is_path(s)) {
        QString par = shns_parent(*s->path);
        if (par.isEmpty()) par = *s->path;          /* (the Desktop: its own folder, as SHGetDesktopFolder) */
        vb_vset(&argv[0], vb_v_l(shns_pidl_loc(par)));
        vb_vset(&argv[1], vb_v_obj(shns_new_loc(SHNS_FOLDER, par)));
        vb_vset(&argv[2], vb_v_l(shns_pidl_loc(*s->path)));
        return vb_v_l(SHNS_OK);
    }
    if (n == "geticonof" && argc >= 3) {        /* IShellIcon.GetIconOf(pidl, flags, ByRef index) */
        const char *p = vb_pidl_path((vb_i32)vb_v2l(argv[0]));
        if (!p) return vb_v_l(SHNS_FALSE);
        vb_vset(&argv[2], vb_v_l(shns_sysicon(QString::fromUtf8(p), (vb_v2l(argv[1]) & 1) != 0)));
        return vb_v_l(SHNS_OK);
    }
    if (n == "getparentanditem" && argc >= 3 && s) {
        if (s->prn >= 0) {
            vb_vset(&argv[0], vb_v_l(shns_pidl(-1)));
            vb_vset(&argv[1], vb_v_obj(shns_new(SHNS_FOLDER, -1)));   /* (a temporary reference: the argument keeps it) */
            vb_vset(&argv[2], vb_v_l(shns_pidl(s->prn)));
        } else {
            vb_vset(&argv[0], vb_v_l(0));
            vb_vset(&argv[1], vb_v_obj(0));
            vb_vset(&argv[2], vb_v_l(shns_pidl(-1)));
        }
        return vb_v_l(SHNS_OK);
    }
    if (n == "getidlist" && s && argc >= 1) {   /* IKnownFolder.GetIDList(flags, ByRef pidl), IPersistIDList.GetIDList(ByRef pidl) */
        vb_i32 pidl = shns_is_path(s) ? shns_pidl_loc(*s->path) : shns_pidl(s->prn);
        vb_vset(&argv[argc >= 2 ? 1 : 0], vb_v_l(pidl));
        return vb_v_l(SHNS_OK);
    }
    if (n == "getpath" && s && argc >= 2 && s->kind == SHNS_KF) {   /* IKnownFolder.GetPath(flags, ByRef psz) */
        QString f = shns_is_path(s) ? shns_fspath(*s->path) : QString();
        vb_vset(&argv[1], vb_v_l(!f.isEmpty() ? shns_bstr(shns_winpath(f)) : 0));
        return vb_v_l(!f.isEmpty() ? SHNS_OK : SHNS_FAIL);
    }
    if (n == "getoverlayiconindex" || n == "getoverlayindex") return vb_v_l(SHNS_FALSE);
    if (n == "getinfotip" && s) {
        if (argc >= 2) vb_vset(&argv[1], vb_v_l(s->kind == SHNS_QINFO ? shns_bstr(shns_is_path(s) ? shns_tip_loc(*s->path) : shns_tip(s->prn)) : 0));
        return vb_v_l(s->kind == SHNS_QINFO ? SHNS_OK : SHNS_NOTIMPL);
    }
    if (n == "getinfoflags" && s) { if (argc >= 1) vb_vset(&argv[0], vb_v_l(0)); return vb_v_l(SHNS_OK); }
    *found = 0;
    return vb_v_empty();
}
static void shns_init(vbobj o, int kind)
{
    ShNs *s = (ShNs *)o;
    s->kind = kind; s->prn = -1; s->pos = 0; s->path = nullptr; s->list = nullptr;
    s->itf.vtbl = shns_vtbl_of(kind); s->itf.self = s;
    s->img.vtbl = sif_vtbl; s->img.self = s;
    s->x = nullptr;
    for (auto &m : s->more) { m.vtbl = nullptr; m.self = s; }
    o->ext = (void *)&s->itf;                   /* (vb_com_as: an object of the runtime, as it is) */
    shns_live.insert(&s->itf); shns_live.insert(&s->img);
    shx_init(s);
}
template <int K> static void shns_init_k(vbobj o) { shns_init(o, K); }
static void shns_clear(vbobj o)
{
    ShNs *s = (ShNs *)o;
    shns_live.erase(&s->itf); shns_live.erase(&s->img); shns_idl.erase(&s->itf);
    for (auto &m : s->more) shns_live.erase(&m);
    shx_free(s);
    delete s->path; s->path = nullptr;
    delete s->list; s->list = nullptr;
    o->ext = nullptr;
}
static const vb_class *shns_cls(int kind)
{
    static vb_class c[SHNS_KINDS];
    static void (*const inits[SHNS_KINDS])(vbobj) = { nullptr, shns_init_k<SHNS_KFM>, shns_init_k<SHNS_KF>,
        shns_init_k<SHNS_ITEM>, shns_init_k<SHNS_ENUM>, shns_init_k<SHNS_STORE>, shns_init_k<SHNS_FOLDER>,
        shns_init_k<SHNS_QINFO>, shns_init_k<SHNS_DDH>, shns_init_k<SHNS_PSYS>, shns_init_k<SHNS_PDLIST>,
        shns_init_k<SHNS_PDESC>, shns_init_k<SHNS_PETL>, shns_init_k<SHNS_PET>, shns_init_k<SHNS_ARRAY>,
        shns_init_k<SHNS_CTX>, shns_init_k<SHNS_DOBJ>, shns_init_k<SHNS_FOP>, shns_init_k<SHNS_XICON>,
        shns_init_k<SHNS_EFMT>, shns_init_k<SHNS_DTGT>, shns_init_k<SHNS_VIEW>, shns_init_k<SHNS_TCACHE>, shns_init_k<SHNS_SBMP>, shns_init_k<SHNS_LIB>, shns_init_k<SHNS_CONDF>, shns_init_k<SHNS_COND>,
        shns_init_k<SHNS_SRCHF>, shns_init_k<SHNS_PREVIEW>, shns_init_k<SHNS_QPM>, shns_init_k<SHNS_QP>,
        shns_init_k<SHNS_QSOL> };
    static const char *const names[SHNS_KINDS] = { nullptr, "KnownFolderManager", "IKnownFolder", "IShellItem2",
        "IEnumShellItems", "IPropertyStore", "IShellFolder", "IQueryInfo", "DragDropHelper", "IPropertySystem",
        "IPropertyDescriptionList", "IPropertyDescription", "IPropertyEnumTypeList", "IPropertyEnumType",
        "IShellItemArray", "IContextMenu", "IDataObject", "FileOperation", "IExtractIcon", "IEnumFORMATETC", "IDropTarget", "IShellView", "LocalThumbnailCache", "ISharedBitmap",
        "ShellLibrary", "ConditionFactory", "ICondition", "SearchFolderItemFactory", "IPreviewHandler",
        "QueryParserManager", "IQueryParser", "IQuerySolution" };
    if (kind < 1 || kind >= SHNS_KINDS) kind = SHNS_FOLDER;
    vb_class &k = c[kind];
    if (!k.name) {
        memset(&k, 0, sizeof k);
        k.name = names[kind]; k.size = (vb_i32)sizeof(ShNs); k.init = inits[kind]; k.clear = shns_clear;
        k.fallback = shns_member;
    }
    return &k;
}
/* the hooks (shellimg.inc's, for dx.inc): one of these objects, its interface for an IID, the object of a pointer */
static bool shns_ours(vbobj o)
{
    o = vb_oid(o);
    if (!o) return false;
    for (int k = 1; k < SHNS_KINDS; k++) if (o->cls == shns_cls(k)) return true;
    return false;
}
static void *shns_iface(vbobj o, const char *iid)
{
    if (!shns_ours(o)) return nullptr;
    ShNs *s = (ShNs *)vb_oid(o);
    if (iid) if (const ShIfDef *d = shx_ifdef(s->kind, iid)) return shx_ptr(s, d->slot);
    if (!shns_iid_ok(s->kind, iid)) return nullptr;
    if (iid && s->kind == SHNS_ITEM && !strcasecmp(iid, SHNS_IID_IMAGEFACTORY)) return (void *)&s->img;
    return (void *)&s->itf;
}
static vbobj shns_object(void *p)
{
    if (!p || !shns_live.count(p)) return nullptr;
    return (vbobj)((shns_itf *)p)->self;
}

/* SHCreateItemFromParsingName(pszPath, pbc, riid, ppv), SHCreateItemFromIDList(pidl, riid, ppv): the item of a printer
   from its parsing name ("::{2227A280-...}\<name>", GetDisplayName's SIGDN_DESKTOPABSOLUTEPARSING) or its item list
   ("::printers/<name>"); the Printers folder itself. Others: no item (ERROR_FILE_NOT_FOUND). The object goes into
   the variable the program passed, as its ObjPtr (dll.c: what a Declare of the runtime leaves there, no AddRef) */
static int shns_find(QString path)
{
    path.replace('/', '\\');
    static const QString root = "::{2227A280-3AEA-1069-A2DE-08002B30309D}", root2 = "::printers";
    QString rest;
    if (path.startsWith(root, Qt::CaseInsensitive)) rest = path.mid(root.size());
    else if (path.startsWith(root2, Qt::CaseInsensitive)) rest = path.mid(root2.size());
    else return -2;
    if (rest.isEmpty() || rest == "\\") return -1;
    if (!rest.startsWith('\\')) return -2;
    rest = rest.mid(1);
    auto &v = shns_printers();
    for (size_t i = 0; i < v.size(); i++) if (!v[i].name.compare(rest, Qt::CaseInsensitive)) return (int)i;
    return -2;
}
static vb_i64 shns_item_out_loc(vb_dllarg *out, const QString &loc)   /* a place: its item, as shns_item_out */
{
    unsigned char *pp = (unsigned char *)vb_dllarg_ptr(out, 4);
    if (!pp) return SHNS_POINTER;
    if (loc.isEmpty()) { memset(pp, 0, 4); return (vb_i32)0x80070002; }
    vbobj o = shns_new_loc(SHNS_ITEM, loc);
    if (!o) return (vb_i32)0x8007000E;
    vb_oaddref(o);
    vb_i32 n = vb_objptr(o, nullptr);
    memcpy(pp, &n, 4);
    return SHNS_OK;
}
static vb_i64 shns_item_out(vb_dllarg *out, int prn)
{
    unsigned char *pp = (unsigned char *)vb_dllarg_ptr(out, 4);
    if (!pp) return SHNS_POINTER;
    if (prn < -1) { memset(pp, 0, 4); return (vb_i32)0x80070002; }
    vbobj o = shns_new(SHNS_ITEM, prn);        /* (a temporary reference) */
    if (!o) return (vb_i32)0x8007000E;
    vb_oaddref(o);                              /* (the variable's: dll.c sets it without AddRef, as VB6) */
    vb_i32 n = vb_objptr(o, nullptr);
    memcpy(pp, &n, 4);
    return SHNS_OK;
}
static vb_i64 s_SHCreateItemFromParsingName(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return SHNS_INVALIDARG;
    QString path = a[0].kind == VBD_INT || a[0].kind == VBD_PTR ? wstr_arg(&a[0]) : QString();
    int prn = shns_find(path);
    vb_i64 hr = prn >= -1 ? shns_item_out(&a[3], prn) : shns_item_out_loc(&a[3], shns_from_parsing(path));
    vb_ownif = &dx_ownif_ops;                    /* (vb_com_vtthis: the vtables of these objects) */
    return hr;
}
static vb_i64 s_SHCreateItemFromIDList(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return SHNS_INVALIDARG;
    vb_i32 num = (vb_i32)A(&a[0]);
    const char *p = vb_pidl_path(num);
    vb_i64 hr;
    if (p) {
        QString loc = QString::fromUtf8(p);
        int prn = shns_find(loc);
        /* (a file no longer there too: Windows makes the item of any absolute item list - the SHCNE_DELETE /
           RENAMEITEM notices of a file moved away, which ucShellBrowse takes out of its list by that item) */
        hr = prn >= -1 ? shns_item_out(&a[2], prn) : shns_item_out_loc(&a[2], loc.startsWith("::") || loc.startsWith('/') ? loc : QString());
    } else {                                    /* the empty item list (VarPtr of a 0): the Desktop */
        const unsigned char *m = num ? (const unsigned char *)vb_ptr_try(num, 2) : nullptr;
        hr = shns_item_out_loc(&a[2], (!num || (m && !m[0] && !m[1])) ? QString("::desktop") : QString());
    }
    vb_ownif = &dx_ownif_ops;
    return hr;
}
/* SHGetKnownFolderItem(rfid, flags, hToken, riid, ppv), SHGetKnownFolderIDList(rfid, flags, hToken, ppidl),
   SHGetKnownFolderPath(rfid, flags, hToken, ppszPath), ILCreateFromPath(W)(pszPath) */
static vb_i64 s_SHGetKnownFolderItem(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return SHNS_INVALIDARG;
    QString loc = shns_known_loc(vb_dllarg_ptr(&a[0], 16));
    vb_i64 hr = loc == "::printers" ? shns_item_out(&a[4], -1) : shns_item_out_loc(&a[4], loc);
    vb_ownif = &dx_ownif_ops;
    return hr;
}
static vb_i64 s_SHGetKnownFolderIDList(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return SHNS_INVALIDARG;
    QString loc = shns_known_loc(vb_dllarg_ptr(&a[0], 16));
    vb_i32 *out = (vb_i32 *)vb_dllarg_ptr(&a[3], 4);
    if (!out) return SHNS_POINTER;
    *out = loc.isEmpty() ? 0 : shns_pidl_loc(loc);
    return loc.isEmpty() ? (vb_i32)0x80070002 : SHNS_OK;
}
static vb_i64 s_SHGetKnownFolderPath(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return SHNS_INVALIDARG;
    QString loc = shns_fspath(shns_known_loc(vb_dllarg_ptr(&a[0], 16)));
    vb_i32 *out = (vb_i32 *)vb_dllarg_ptr(&a[3], 4);
    if (!out) return SHNS_POINTER;
    *out = 0;
    if (!loc.startsWith('/')) return (vb_i32)0x80070002;
    *out = shns_bstr(shns_winpath(loc));
    return SHNS_OK;
}
static vb_i64 s_ILCreateFromPathW(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return 0;
    QString loc = shns_from_parsing(a[0].kind == VBD_INT || a[0].kind == VBD_PTR ? wstr_arg(&a[0]) : astr(&a[0]));
    return loc.isEmpty() ? 0 : shns_pidl_loc(loc);
}


#include "propsys.inc"

/* ---------------------------------------------------------------- x.Member through the vtable (vb_vtcall_hook)
 * An early-bound call (vb_com_call) of an interface whose vtable the object has here is made on the vtable, as VB6 makes
 * it: ByVal integers as numbers, ByRef ones and [out, retval] as pointers to their value, Types as their data, objects
 * as their interface pointers - the members of the oleexp interfaces of ucShellBrowse (pPropList.GetCount n, pProp
 * .GetDisplayName lp ...) went by name before (438). Others (floats, strings, Variants, an interface the object has
 * no vtable of): by name, as before. */
static bool shns_has_iid(const ShNs *s, const char *iid, bool *img)
{
    static const struct { int kind; const char *iid; } t[] = {
        { SHNS_KFM, "{8BE2D872-86AA-4D47-B776-32CCA40C7018}" }, { SHNS_KF, "{3AA7AF7E-9B36-420C-A8E3-F77D4674A488}" },
        { SHNS_ITEM, "{43826D1E-E718-42EE-BC55-A1E261C37BFE}" }, { SHNS_ITEM, "{7E9FB0D3-919F-4307-AB2E-9B1860310C93}" },
        { SHNS_ENUM, "{70629033-E363-4A28-A567-0DB78006E6D7}" }, { SHNS_STORE, "{886D8EEB-8CF2-4446-8D02-CDBA1DBDCF99}" },
        { SHNS_QINFO, "{00021500-0000-0000-C000-000000000046}" }, { SHNS_PSYS, "{CA724E8A-C3E6-442B-88A4-6FB0DB8035A3}" },
        { SHNS_PDLIST, "{1F9FC1D0-C39B-4B26-817F-011967D3440E}" }, { SHNS_PDESC, "{6F79D558-3E96-4549-A1D1-7D75D2288814}" },
        { SHNS_PETL, "{A99400F4-3D84-4557-94BA-1242FB2CC9A6}" }, { SHNS_PET, "{11E1FBF9-2D56-4A6B-8DB3-7CD193A471F2}" },
        { SHNS_FOLDER, "{000214E6-0000-0000-C000-000000000046}" }, { SHNS_FOLDER, "{93F2F68C-1D1B-11D3-A30E-00C04F79ABD1}" },
    };
    *img = false;
    if (!iid) return false;
    if (s->kind == SHNS_ITEM && !strcasecmp(iid, SHNS_IID_IMAGEFACTORY)) { *img = true; return true; }
    for (auto &e : t) if (e.kind == s->kind && !strcasecmp(e.iid, iid)) return true;
    return false;
}
/* a Variant of the program as a PROPVARIANT for a method (24 bytes), and back: a String as a BSTR number (shns_bstr) */
static void shns_var_in(unsigned char *b, const vbvar &v)
{
    memset(b, 0, 24);
    vb_u16 vt = v.vt;
    switch (vt) {
    case VT_I2: case VT_BOOL: memcpy(b + 8, &v.u.i, 2); break;
    case VT_I4: case VT_ERROR: memcpy(b + 8, &v.u.l, 4); break;
    case VT_R4: memcpy(b + 8, &v.u.f, 4); break;
    case VT_R8: case VT_DATE: memcpy(b + 8, &v.u.d, 8); break;
    case VT_UI1: b[8] = v.u.b; break;
    case VT_I8: memcpy(b + 8, &v.u.ll, 8); break;
    case VT_BSTR: { vb_i32 m = vb_mark(); vb_i32 n = shns_bstr(qs(v.u.s)); vb_release(m); memcpy(b + 8, &n, 4); break; }
    default:
        if (vb_vt_raw(vt)) memcpy(b + 8, &v.u.ll, 8);
        else vt = VT_EMPTY;
    }
    memcpy(b, &vt, 2);
}
static vbvar shns_var_out(const unsigned char *b)
{
    vb_u16 vt; memcpy(&vt, b, 2);
    vbvar r = vb_v_empty();
    switch (vt) {
    case VT_I2: { vb_i16 x; memcpy(&x, b + 8, 2); return vb_v_i(x); }
    case VT_BOOL: { vb_i16 x; memcpy(&x, b + 8, 2); return vb_v_bool(x ? -1 : 0); }
    case VT_I4: { vb_i32 x; memcpy(&x, b + 8, 4); return vb_v_l(x); }
    case VT_R8: { double x; memcpy(&x, b + 8, 8); return vb_v_d(x); }
    case VT_DATE: { double x; memcpy(&x, b + 8, 8); return vb_v_date(x); }
    case VT_UI1: return vb_v_byte(b[8]);
    case VT_I8: { vb_i64 x; memcpy(&x, b + 8, 8); return vb_v_ll(x); }
    case VT_BSTR: { vb_i32 n; memcpy(&n, b + 8, 4); return vb_v_s(vs(shps_wstr(n))); }
    default:
        if (vb_vt_raw(vt)) { r.vt = vt; memcpy(&r.u.ll, b + 8, 8); }
    }
    return r;
}
static vbvar shns_vtcall(vbobj o, const vb_comcall *d, vb_i32 kind, vb_i32 argc, vbvar *argv, int *done)
{
    *done = 0;
    o = vb_oid(o);
    if (!o || !shns_ours(o) || !d || !d->kinds || d->slot < 3) return vb_v_empty();
    ShNs *s = (ShNs *)o;
    bool img = false;
    const ShIfDef *xd = d->iid ? shx_ifdef(s->kind, d->iid) : nullptr;
    if (!xd && !shns_has_iid(s, d->iid, &img)) return vb_v_empty();
    void *const *vt = xd ? xd->vtbl : img ? s->img.vtbl : s->itf.vtbl;
    void *self = xd ? shx_ptr(s, xd->slot) : img ? (void *)&s->img : (void *)&s->itf;
    vb_i32 n = (vb_i32)strlen(d->kinds);
    if (argc != n || n > 10) return vb_v_empty();
    char rk = d->ret ? (char)(d->ret | 0x20) : 0;
    if (rk && rk != 'l' && rk != 'i' && rk != 'b' && rk != 'y' && rk != 'o') return vb_v_empty();
    for (vb_i32 i = 0; i < n; i++) {
        char t = (char)(d->kinds[i] | 0x20);
        if (t != 'l' && t != 'i' && t != 'b' && t != 'y' && t != 'o' && t != 'r' && t != 'v') return vb_v_empty();
        if (t == 'r' && (argv[i].vt != VT_RECORD || !argv[i].u.rec)) return vb_v_empty();
    }
    vb_i64 a[12] = { 0 }, val[12] = { 0 };
    void *obj[12] = { 0 };
    unsigned char vbuf[12][24];
    for (vb_i32 i = 0; i < n; i++) {
        char k = d->kinds[i], t = (char)(k | 0x20);
        bool byref = k >= 'A' && k <= 'Z';
        if (t == 'r') { a[i] = (vb_i64)(intptr_t)vb_rec_data(argv[i].u.rec); continue; }
        if (t == 'v') { shns_var_in(vbuf[i], argv[i]); a[i] = (vb_i64)(intptr_t)vbuf[i]; continue; }   /* (a PROPVARIANT *) */
        if (t == 'o') {
            if (byref) { obj[i] = nullptr; a[i] = (vb_i64)(intptr_t)&obj[i]; }
            else {
                vbobj x = argv[i].vt == VT_DISPATCH ? argv[i].u.o : nullptr;
                if (!x && argv[i].vt == VT_I4 && argv[i].u.l) x = (vbobj)vb_ptr_try(argv[i].u.l, 1);   /* (ByVal ObjPtr(o): AddObject) */
                void *q = x && vb_ownif ? vb_ownif->iface(x, d->iids ? d->iids[i] : nullptr) : nullptr;
                if (x && !q) return vb_v_empty();   /* (an object of the program: by name) */
                a[i] = (vb_i64)(intptr_t)q;
            }
            continue;
        }
        vb_i32 v = vb_v2l(argv[i]);
        if (vb_errpend) return vb_v_empty();
        if (byref) { val[i] = v; a[i] = (vb_i64)(intptr_t)&val[i]; }
        else a[i] = t == 'i' || t == 'b' ? (vb_i64)(vb_i16)v : t == 'y' ? (vb_i64)(vb_u8)v : (vb_i64)v;
    }
    vb_i64 rv = 0; void *ro = nullptr;
    if (rk) a[n] = rk == 'o' ? (vb_i64)(intptr_t)&ro : (vb_i64)(intptr_t)&rv;
    typedef vb_i32 (*VtFn)(void *, vb_i64, vb_i64, vb_i64, vb_i64, vb_i64, vb_i64, vb_i64, vb_i64, vb_i64, vb_i64, vb_i64, vb_i64);
    void *const *vt0 = vt;
    size_t nslots = xd ? xd->nslots : vt0 == s->img.vtbl ? 4 : 0;
    if (!nslots) {
        static const struct { int k; size_t n; } sz[] = {
            { SHNS_KFM, sizeof kfm_vtbl / sizeof kfm_vtbl[0] }, { SHNS_KF, sizeof kf_vtbl / sizeof kf_vtbl[0] },
            { SHNS_ITEM, sizeof si_vtbl / sizeof si_vtbl[0] }, { SHNS_ENUM, sizeof esi_vtbl / sizeof esi_vtbl[0] },
            { SHNS_STORE, sizeof ps_vtbl / sizeof ps_vtbl[0] }, { SHNS_QINFO, sizeof qi_vtbl / sizeof qi_vtbl[0] },
            { SHNS_PSYS, sizeof psys_vtbl / sizeof psys_vtbl[0] }, { SHNS_PDLIST, sizeof pdl_vtbl / sizeof pdl_vtbl[0] },
            { SHNS_PDESC, sizeof pd_vtbl / sizeof pd_vtbl[0] }, { SHNS_PETL, sizeof petl_vtbl / sizeof petl_vtbl[0] },
            { SHNS_PET, sizeof pet_vtbl / sizeof pet_vtbl[0] },
            { SHNS_FOLDER, sizeof sf_vtbl / sizeof sf_vtbl[0] },
        };
        for (auto &e : sz) if (e.k == s->kind) nslots = e.n;
    }
    if ((size_t)d->slot >= nslots) return vb_v_empty();
    *done = 1;
    (void)kind;
    vb_i32 hr = ((VtFn)vt[d->slot])(self, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11]);
    for (vb_i32 i = 0; i < n; i++) {
        char k = d->kinds[i], t = (char)(k | 0x20);
        if (!(k >= 'A' && k <= 'Z') || t == 'r') continue;
        if (t == 'v') { vb_vset(&argv[i], shns_var_out(vbuf[i])); continue; }
        if (t == 'o') { vb_vset(&argv[i], vb_v_obj(obj[i] ? vb_com_from_unk(obj[i]) : nullptr)); continue; }
        vb_i32 v = (vb_i32)val[i];
        vb_vset(&argv[i], t == 'i' ? vb_v_i((vb_i16)v) : t == 'b' ? vb_v_bool(v ? -1 : 0) : t == 'y' ? vb_v_byte((vb_u8)v) : vb_v_l(v));
    }
    if (hr < 0) { vb_com_raise_hr(hr); return vb_v_empty(); }
    if (rk == 'o') return vb_v_obj(ro ? vb_com_from_unk(ro) : nullptr);
    if (rk) { vb_i32 v = (vb_i32)rv; return rk == 'i' ? vb_v_i((vb_i16)v) : rk == 'b' ? vb_v_bool(v ? -1 : 0) : rk == 'y' ? vb_v_byte((vb_u8)v) : vb_v_l(v); }
    return vb_v_l(hr);
}

#endif
