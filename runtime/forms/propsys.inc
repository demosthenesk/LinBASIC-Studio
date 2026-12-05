/* ---------------------------------------------------------------- the property system of the shell, Linux (Phase 20.19.5)
 * propsys.dll of Windows for fafalone's ucShellBrowse: PSGetPropertySystem (IPropertySystem: its descriptions of the
 * columns), PSGetPropertyDescription (IPropertyDescription: the key, names, width, flags, FormatForDisplay),
 * PSGetPropertyKeyFromName / PSGetNameFromPropertyKey, PSFormatPropertyValue (the text of a property of an item's
 * IPropertyStore, as Explorer shows it). The properties are those of the file system the items of shellns.inc have
 * (name, size, type, dates, attributes, paths ...); their values come from shps_value. Included by shellns.inc. */

#include <QTimeZone>

struct ShProp {
    const char *name, *fmtid; vb_u32 pid;
    const char *disp;                           /* (English, as Windows 7) */
    vb_u16 vt;                                  /* GetPropertyType */
    int width;                                  /* GetDefaultColumnWidth (characters) */
    int disptype;                               /* PROPDESC_DISPLAYTYPE: 0 string, 1 number, 3 date */
    vb_u32 colstate;                            /* SHCOLSTATEF */
    vb_u32 view;                                /* PROPDESC_VIEW_FLAGS */
    bool column;                                /* (EnumeratePropertyDescriptions PDEF_COLUMN) */
};
static const char SHPS_STORAGE[] = "{B725F130-47EF-101A-A5F1-02608C9EEBAC}";
static const char SHPS_SHELL[] = "{28636AA6-953D-11D2-B5D6-00C04FD918D0}";
static const char SHPS_PATHS[] = "{E3E0584C-B788-4A5A-BB20-7F5A44C9ACDD}";
static const char SHPS_SUMMARY[] = "{F29F85E0-4FF9-1068-AB91-08002B27B3D9}";
static const ShProp shps[] = {
    { "System.ItemNameDisplay", SHPS_STORAGE, 10, "Name", 31, 30, 0, 0x11, 0x80, true },
    { "System.Size", SHPS_STORAGE, 12, "Size", 21, 12, 1, 0x12, 0x2, true },
    { "System.ItemTypeText", SHPS_STORAGE, 4, "Type", 31, 20, 0, 0x11, 0, true },
    { "System.DateModified", SHPS_STORAGE, 14, "Date modified", 64, 20, 3, 0x13, 0, true },
    { "System.DateCreated", SHPS_STORAGE, 15, "Date created", 64, 20, 3, 0x3, 0, true },
    { "System.DateAccessed", SHPS_STORAGE, 16, "Date accessed", 64, 20, 3, 0x3, 0, true },
    { "System.FileAttributes", SHPS_STORAGE, 13, "Attributes", 19, 10, 0, 0x1, 0, true },
    { "System.ItemFolderNameDisplay", SHPS_STORAGE, 2, "Folder name", 31, 24, 0, 0x1, 0, true },
    { "System.FileName", "{41CF5AE0-F75A-4806-BD87-59C7D9248EB9}", 100, "Filename", 31, 30, 0, 0x1, 0, true },
    { "System.FileExtension", "{E4F10A3C-49E6-405D-8288-A23BD4EEAA6C}", 100, "File extension", 31, 10, 0, 0x1, 0, true },
    { "System.ItemFolderPathDisplay", SHPS_PATHS, 6, "Folder path", 31, 40, 0, 0x1, 0, true },
    { "System.ItemPathDisplay", SHPS_PATHS, 7, "Path", 31, 40, 0, 0x1, 0, true },
    { "System.ItemType", SHPS_SHELL, 11, "Item type", 31, 12, 0, 0x1, 0, true },
    { "System.PerceivedType", SHPS_SHELL, 9, "Perceived type", 3, 12, 4, 0x2, 0, false },
    { "System.ParsingName", SHPS_SHELL, 24, "", 31, 30, 0, 0x101, 0x800, false },
    { "System.SFGAOFlags", SHPS_SHELL, 25, "", 19, 10, 1, 0x102, 0x800, false },
    { "System.ParsingPath", SHPS_SHELL, 30, "", 31, 40, 0, 0x101, 0x800, false },
    { "System.Kind", "{1E3EE840-BC2B-476C-8237-2ACD1A839B22}", 3, "Kind", 31, 16, 0, 0x1, 0, true },
    { "System.Rating", "{64440492-4C8B-11D1-8B70-080036B11A03}", 9, "Rating", 19, 14, 1, 0x2, 0, true },
    { "System.Title", SHPS_SUMMARY, 2, "Title", 31, 26, 0, 0x1, 0, true },
    { "System.Author", SHPS_SUMMARY, 4, "Authors", 31, 24, 0, 0x1, 0, true },
    { "System.Keywords", SHPS_SUMMARY, 5, "Tags", 31, 24, 0, 0x1, 0, true },
    { "System.Comment", SHPS_SUMMARY, 6, "Comments", 31, 30, 0, 0x1, 0, true },
    { "System.Image.Dimensions", "{6444048F-4C8B-11D1-8B70-080036B11A03}", 13, "Dimensions", 31, 14, 0, 0x1, 0, true },
    { "System.Media.Duration", "{64440490-4C8B-11D1-8B70-080036B11A03}", 3, "Length", 21, 12, 1, 0x2, 0, true },
    { "System.ItemDate", "{F7DB74B4-4287-4103-AFBA-F1B13DCD75CF}", 100, "Date", 64, 20, 3, 0x3, 0, true },
    { "System.PropList.PreviewDetails", "{C9944A21-A406-48FE-8225-AEC7E24C211B}", 8, "", 31, 30, 0, 0x101, 0x800, false },
    { "System.PropList.TileInfo", "{C9944A21-A406-48FE-8225-AEC7E24C211B}", 3, "", 31, 30, 0, 0x101, 0x800, false },
    { "System.PropList.ExtendedTileInfo", "{C9944A21-A406-48FE-8225-AEC7E24C211B}", 9, "", 31, 30, 0, 0x101, 0x800, false },
    { "System.PropList.InfoTip", "{C9944A21-A406-48FE-8225-AEC7E24C211B}", 4, "", 31, 30, 0, 0x101, 0x800, false },
    { "System.PropList.FullDetails", "{C9944A21-A406-48FE-8225-AEC7E24C211B}", 2, "", 31, 30, 0, 0x101, 0x800, false },
};
static const int nshps = (int)(sizeof shps / sizeof shps[0]);
static int shps_find(const unsigned char *key)  /* the index of a PROPERTYKEY (fmtid, pid); -1 for none */
{
    if (!key) return -1;
    vb_u32 pid; memcpy(&pid, key + 16, 4);
    for (int i = 0; i < nshps; i++) if (shps[i].pid == pid && shns_guid(key, shps[i].fmtid)) return i;
    return -1;
}
static int shps_find_name(QString n)
{
    n = n.trimmed();
    if (n.startsWith('*')) n = n.mid(1);
    for (int i = 0; i < nshps; i++) if (!n.compare(shps[i].name, Qt::CaseInsensitive)) return i;
    return -1;
}
static void shps_key(int i, unsigned char *key) { shns_guid_put(key, shps[i].fmtid); memcpy(key + 16, &shps[i].pid, 4); }
static QString shps_wstr(vb_i64 n)              /* an LPCWSTR the program passed (StrPtr) */
{
    if (!n) return QString();
    const vb_wchar *w = (const vb_wchar *)vb_ptr_try(n, 2);
    if (!w) return QString();
    int len = 0; while (w[len] && len < 32768) len++;
    return QString::fromUtf16((const char16_t *)w, len);
}

/* ---- the values of an item (a place of shellns.inc) */
static qint64 shps_ft(const QDateTime &d) { return d.isValid() ? (d.toMSecsSinceEpoch() + 11644473600000LL) * 10000LL : 0; }
static void shps_var_i4(unsigned char *v, vb_i32 x) { memset(v, 0, 16); vb_u16 vt = 3; memcpy(v, &vt, 2); memcpy(v + 8, &x, 4); }
static void shps_var_u8(unsigned char *v, vb_u16 vt, qint64 x) { memset(v, 0, 16); memcpy(v, &vt, 2); memcpy(v + 8, &x, 8); }
static QString shps_ext(const QString &loc)
{
    if (loc.startsWith("::")) return QString();
    QFileInfo fi(loc);
    if (fi.isDir()) return QString();
    QString n = fi.fileName();
    int k = n.lastIndexOf('.');
    return k > 0 ? n.mid(k) : QString();
}
static vb_u32 shps_fattr(const QString &loc)    /* FILE_ATTRIBUTE_ */
{
    QFileInfo fi(loc);
    vb_u32 a = 0;
    if (!fi.exists()) return 0;
    if (fi.isDir()) a |= 0x10; else a |= 0x20;  /* DIRECTORY, ARCHIVE */
    if (!fi.isWritable()) a |= 0x1;             /* READONLY */
    if (fi.isHidden()) a |= 0x2;                /* HIDDEN */
    return a;
}
/* the PROPVARIANT (16 bytes) of property i of a place: VT_EMPTY when it has none */
static void shps_value(const QString &loc, int i, unsigned char *v)
{
    memset(v, 0, 16);
    if (i < 0) return;
    const char *n = shps[i].name + 7;           /* (after "System.") */
    QFileInfo fi(loc);
    bool fs = loc.startsWith('/');
    if (!strcmp(n, "ItemNameDisplay")) shns_var_str(v, shns_display(loc));
    else if (!strcmp(n, "ItemTypeText")) shns_var_str(v, shns_type(loc));
    else if (!strcmp(n, "Size")) { if (fs && fi.isFile()) shps_var_u8(v, 21, fi.size()); }
    else if (!strcmp(n, "DateModified") || !strcmp(n, "ItemDate")) { if (fs && fi.exists()) shps_var_u8(v, 64, shps_ft(fi.lastModified())); }
    else if (!strcmp(n, "DateCreated")) { if (fs && fi.exists()) shps_var_u8(v, 64, shps_ft(fi.birthTime().isValid() ? fi.birthTime() : fi.metadataChangeTime())); }
    else if (!strcmp(n, "DateAccessed")) { if (fs && fi.exists()) shps_var_u8(v, 64, shps_ft(fi.lastRead())); }
    else if (!strcmp(n, "FileAttributes")) { if (fs) shps_var_i4(v, (vb_i32)shps_fattr(loc)); }
    else if (!strcmp(n, "ItemFolderNameDisplay")) { QString p = shns_parent(loc); if (!p.isEmpty()) shns_var_str(v, shns_display(p)); }
    else if (!strcmp(n, "FileName")) { if (fs) shns_var_str(v, loc == "/" ? QString() : fi.fileName()); }
    else if (!strcmp(n, "FileExtension")) shns_var_str(v, shps_ext(loc));
    else if (!strcmp(n, "ItemFolderPathDisplay")) { QString p = shns_parent(loc); if (!p.isEmpty()) shns_var_str(v, p.startsWith('/') ? shns_winpath(p) : shns_display(p)); }
    else if (!strcmp(n, "ItemPathDisplay")) shns_var_str(v, fs ? shns_winpath(loc) : shns_display(loc));
    else if (!strcmp(n, "ItemType")) shns_var_str(v, fs && fi.isDir() ? QString("Directory") : shps_ext(loc));
    else if (!strcmp(n, "ParsingName")) shns_var_str(v, loc.startsWith("::") ? shns_winpath(loc) : loc == "/" ? QString("C:\\") : fi.fileName());
    else if (!strcmp(n, "SFGAOFlags")) shps_var_i4(v, (vb_i32)shns_attrs(loc));
    else if (!strcmp(n, "ParsingPath")) shns_var_str(v, shns_winpath(loc));
    else if (!strcmp(n, "Kind")) { if (fs && fi.isDir()) shns_var_str(v, "Folder"); }
    else if (!strcmp(n, "PerceivedType")) shps_var_i4(v, fs && fi.isDir() ? 1 : 0);   /* (PERCEIVED_TYPE_FOLDER / CUSTOM) */
    else if (!strcmp(n, "Image.Dimensions")) {
        if (fs && fi.isFile()) {
            QImageReader r(loc);
            QSize z = r.canRead() ? r.size() : QSize();
            if (z.isValid()) shns_var_str(v, QString::fromUtf8("%1 x %2").arg(z.width()).arg(z.height()));
        }
    }
    else if (!strcmp(n, "PropList.PreviewDetails")) shns_var_str(v, "prop:System.DateModified;System.Size;System.DateCreated");
    else if (!strcmp(n, "PropList.TileInfo")) shns_var_str(v, "prop:System.ItemTypeText;System.Size");
    else if (!strcmp(n, "PropList.ExtendedTileInfo")) shns_var_str(v, "prop:System.ItemTypeText;System.Size;System.DateModified");
    else if (!strcmp(n, "PropList.InfoTip")) shns_var_str(v, "prop:System.ItemTypeText;System.Size;System.DateModified");
    else if (!strcmp(n, "PropList.FullDetails")) shns_var_str(v, "prop:System.ItemNameDisplay;System.ItemTypeText;System.ItemFolderPathDisplay;System.Size;System.DateCreated;System.DateModified;System.FileAttributes");
}

/* ---- the text of a value (PSFormatPropertyValue, FormatForDisplay: as Explorer, English) */
static QString shps_size_text(qint64 z)          /* StrFormatByteSize: 3 digits */
{
    if (z < 1024) return QString::number(z) + " bytes";
    static const char *const u[] = { "KB", "MB", "GB", "TB", "PB" };
    double d = (double)z; int k = -1;
    while (d >= 1024.0 && k < 4) { d /= 1024.0; k++; }
    int dec = d < 10 ? 2 : d < 100 ? 1 : 0;
    double m = std::pow(10.0, dec);
    d = std::floor(d * m) / m;                  /* (truncated, as Windows) */
    return QString::number(d, 'f', dec) + " " + u[k];
}
static QString shps_date_text(qint64 ft)
{
    if (!ft) return QString();
    QDateTime d = QDateTime::fromMSecsSinceEpoch(ft / 10000LL - 11644473600000LL).toLocalTime();
    return QLocale(QLocale::English, QLocale::UnitedStates).toString(d, "M/d/yyyy h:mm AP");
}
static QString shps_var_text(int i, const unsigned char *v)
{
    if (!v) return QString();
    vb_u16 vt; memcpy(&vt, v, 2);
    switch (vt) {
    case 8: case 31: {                          /* VT_BSTR (a number of the runtime), VT_LPWSTR */
        vb_i32 n; memcpy(&n, v + 8, 4);
        return shps_wstr(n);
    }
    case 2: { vb_i16 x; memcpy(&x, v + 8, 2); return QString::number(x); }
    case 3: case 19: case 22: case 23: {
        vb_i32 x; memcpy(&x, v + 8, 4);
        if (i >= 0 && !strcmp(shps[i].name, "System.FileAttributes")) {
            QString a;
            if (x & 0x1) a += 'R'; if (x & 0x2) a += 'H'; if (x & 0x4) a += 'S'; if (x & 0x10) a += 'D'; if (x & 0x20) a += 'A';
            return a;
        }
        if (i >= 0 && !strcmp(shps[i].name, "System.Rating")) return x ? QString::number((x + 19) / 20) + " Stars" : QString();
        return vt == 3 ? QString::number(x) : QString::number((vb_u32)x);
    }
    case 20: case 21: {
        qint64 x; memcpy(&x, v + 8, 8);
        if (i >= 0 && !strcmp(shps[i].name, "System.Size")) return shps_size_text(x);
        if (i >= 0 && !strcmp(shps[i].name, "System.Media.Duration")) {   /* (100 ns) */
            qint64 s = x / 10000000LL;
            return QString::asprintf("%02lld:%02lld:%02lld", s / 3600, (s / 60) % 60, s % 60);
        }
        return QString::number(x);
    }
    case 64: { qint64 ft; memcpy(&ft, v + 8, 8); return shps_date_text(ft); }
    case 7: {                                   /* VT_DATE */
        double d; memcpy(&d, v + 8, 8);
        qint64 ms = (qint64)std::llround((d - 25569.0) * 86400000.0);
        QDateTime t = QDateTime::fromMSecsSinceEpoch(ms, QTimeZone::utc());
        return QLocale(QLocale::English, QLocale::UnitedStates).toString(t, "M/d/yyyy h:mm AP");
    }
    case 11: { vb_i16 b; memcpy(&b, v + 8, 2); return b ? "Yes" : "No"; }
    }
    return QString();
}

/* ---- the objects: IPropertySystem (SHNS_PSYS), IPropertyDescriptionList (SHNS_PDLIST: the indexes in s->list),
   IPropertyDescription (SHNS_PDESC: the index in s->pos) */
static vb_i32 shps_give_desc(int i, void **pp)
{
    if (!pp) return SHNS_POINTER;
    *pp = 0;
    if (i < 0) return (vb_i32)0x80070490;      /* TYPE_E_ELEMENTNOTFOUND */
    vb_i32 hr = shns_give(SHNS_PDESC, -1, pp);
    if (!hr) shns_of(*pp)->pos = i;
    return hr;
}
static vb_i32 shps_give_list(const QList<int> &ix, void **pp)
{
    vb_i32 hr = shns_give(SHNS_PDLIST, -1, pp);
    if (hr) return hr;
    ShNs *s = shns_of(*pp);
    s->list = new QStringList();
    for (int i : ix) *s->list << QString::number(i);
    return SHNS_OK;
}
static QList<int> shps_parse_list(QString str)  /* "prop:System.A;*System.B" */
{
    QList<int> r;
    str = str.trimmed();
    if (str.startsWith("prop:", Qt::CaseInsensitive)) str = str.mid(5);
    for (const QString &p : str.split(';', Qt::SkipEmptyParts)) { int i = shps_find_name(p); if (i >= 0) r << i; }
    return r;
}
static vb_i32 psys_GetPropertyDescription(void *t, const unsigned char *key, const void *riid, void **pp) { (void)t; (void)riid; return shps_give_desc(shps_find(key), pp); }
static vb_i32 psys_GetPropertyDescriptionByName(void *t, vb_i64 name, const void *riid, void **pp) { (void)t; (void)riid; return shps_give_desc(shps_find_name(shps_wstr(name)), pp); }
static vb_i32 psys_GetPropertyDescriptionListFromString(void *t, vb_i64 str, const void *riid, void **pp) { (void)t; (void)riid; return shps_give_list(shps_parse_list(shps_wstr(str)), pp); }
static vb_i32 psys_EnumeratePropertyDescriptions(void *t, vb_i64 filter, const void *riid, void **pp)
{
    (void)t; (void)riid;
    QList<int> l;
    for (int i = 0; i < nshps; i++) if (filter != 6 || shps[i].column) l << i;   /* PDEF_COLUMN 6; else all */
    return shps_give_list(l, pp);
}
static vb_i32 psys_FormatForDisplay(void *t, const unsigned char *key, const unsigned char *var, vb_i64 flags, vb_i64 psz, vb_i64 cch)
{
    (void)t; (void)flags;
    QString s = shps_var_text(shps_find(key), var);
    vb_wchar *w = psz ? (vb_wchar *)vb_ptr_try(psz, 2) : nullptr;
    if (!w || cch <= 0) return SHNS_INVALIDARG;
    int n = std::min<qsizetype>(s.size(), cch - 1);
    memcpy(w, s.utf16(), 2 * (size_t)n); w[n] = 0;
    return SHNS_OK;
}
static vb_i32 psys_FormatForDisplayAlloc(void *t, const unsigned char *key, const unsigned char *var, vb_i64 flags, vb_i32 *ppsz)
{
    (void)t; (void)flags;
    if (!ppsz) return SHNS_POINTER;
    *ppsz = shns_bstr(shps_var_text(shps_find(key), var));
    return SHNS_OK;
}
static vb_i32 shps_ok(void *t) { (void)t; return SHNS_OK; }
static void *const psys_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)psys_GetPropertyDescription, (void *)psys_GetPropertyDescriptionByName,
    (void *)psys_GetPropertyDescriptionListFromString, (void *)psys_EnumeratePropertyDescriptions,
    (void *)psys_FormatForDisplay, (void *)psys_FormatForDisplayAlloc,
    (void *)shps_ok /* RegisterPropertySchema */, (void *)shps_ok /* UnregisterPropertySchema */, (void *)shps_ok /* RefreshPropertySchema */,
};
static vb_i32 pdl_GetCount(void *t, vb_u32 *n) { ShNs *s = shns_of(t); if (n) *n = s && s->list ? (vb_u32)s->list->size() : 0; return SHNS_OK; }
static vb_i32 pdl_GetAt(void *t, vb_i64 i, const void *riid, void **pp)
{
    (void)riid;
    ShNs *s = shns_of(t);
    if (!s || !s->list || i < 0 || i >= s->list->size()) { if (pp) *pp = 0; return SHNS_INVALIDARG; }
    return shps_give_desc(s->list->at((int)i).toInt(), pp);
}
static void *const pdl_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)pdl_GetCount, (void *)pdl_GetAt,
};
static const ShProp *pd_of(void *t) { ShNs *s = shns_of(t); return s && s->pos >= 0 && s->pos < nshps ? &shps[s->pos] : nullptr; }
static vb_i32 pd_GetPropertyKey(void *t, unsigned char *key) { ShNs *s = shns_of(t); if (!pd_of(t) || !key) return SHNS_POINTER; shps_key(s->pos, key); return SHNS_OK; }
static vb_i32 pd_GetCanonicalName(void *t, vb_i32 *p) { const ShProp *d = pd_of(t); if (!d || !p) return SHNS_POINTER; *p = shns_bstr(d->name); return SHNS_OK; }
static vb_i32 pd_GetPropertyType(void *t, vb_u16 *vt) { const ShProp *d = pd_of(t); if (!d || !vt) return SHNS_POINTER; *vt = d->vt; return SHNS_OK; }
static vb_i32 pd_GetDisplayName(void *t, vb_i32 *p)
{
    const ShProp *d = pd_of(t);
    if (!d || !p) return SHNS_POINTER;
    *p = 0;
    if (!*d->disp) return SHNS_FAIL;            /* (an internal property: no display name, as Windows) */
    *p = shns_bstr(d->disp);
    return SHNS_OK;
}
static vb_i32 pd_GetEditInvitation(void *t, vb_i32 *p) { (void)t; if (p) *p = 0; return SHNS_FAIL; }
static vb_i32 pd_GetTypeFlags(void *t, vb_i64 mask, vb_u32 *f)
{
    const ShProp *d = pd_of(t);
    if (!d || !f) return SHNS_POINTER;
    vb_u32 v = 0x80000000u | 0x2u;              /* PDTF_ISSYSTEMPROPERTY, PDTF_ISINNATE */
    if (d->column) v |= 0x80u | 0x8u | 0x100u;  /* PDTF_ISVIEWABLE, PDTF_CANGROUPBY, PDTF_ISQUERYABLE */
    *f = v & (vb_u32)mask;
    return SHNS_OK;
}
static vb_i32 pd_GetViewFlags(void *t, vb_u32 *f) { const ShProp *d = pd_of(t); if (!d || !f) return SHNS_POINTER; *f = d->view; return SHNS_OK; }
static vb_i32 pd_GetDefaultColumnWidth(void *t, vb_u32 *n) { const ShProp *d = pd_of(t); if (!d || !n) return SHNS_POINTER; *n = (vb_u32)d->width; return SHNS_OK; }
static vb_i32 pd_GetDisplayType(void *t, vb_u32 *n) { const ShProp *d = pd_of(t); if (!d || !n) return SHNS_POINTER; *n = (vb_u32)d->disptype; return SHNS_OK; }
static vb_i32 pd_GetColumnState(void *t, vb_u32 *n) { const ShProp *d = pd_of(t); if (!d || !n) return SHNS_POINTER; *n = d->colstate; return SHNS_OK; }
static vb_i32 pd_GetGroupingRange(void *t, vb_u32 *n) { const ShProp *d = pd_of(t); if (n) *n = d && d->disptype == 3 ? 4 : d && d->disptype == 1 ? 1 : 0; return SHNS_OK; }   /* PDGR_DATE / PDGR_DYNAMIC / DISCRETE */
static vb_i32 pd_GetRelativeDescriptionType(void *t, vb_u32 *n) { const ShProp *d = pd_of(t); if (n) *n = d && d->disptype == 3 ? 2 : d && !strcmp(d->name, "System.Size") ? 3 : 0; return SHNS_OK; }
static vb_i32 pd_GetRelativeDescription(void *t, const unsigned char *v1, const unsigned char *v2, vb_i32 *p1, vb_i32 *p2)
{
    ShNs *s = shns_of(t);
    int i = s ? s->pos : -1;
    if (p1) *p1 = shns_bstr(shps_var_text(i, v1));
    if (p2) *p2 = shns_bstr(shps_var_text(i, v2));
    return SHNS_OK;
}
static vb_i32 pd_GetSortDescription(void *t, vb_u32 *n) { const ShProp *d = pd_of(t); if (n) *n = d && d->disptype == 3 ? 4 : d && d->disptype == 1 ? 1 : 0; return SHNS_OK; }   /* PDSD_OLDEST_NEWEST, SMALLEST_BIGGEST, A_Z */
static vb_i32 pd_GetSortDescriptionLabel(void *t, vb_i64 desc, vb_i32 *p)
{
    const ShProp *d = pd_of(t);
    if (!p) return SHNS_POINTER;
    const char *l = d && d->disptype == 3 ? (desc ? "Newest on top" : "Oldest on top") : d && d->disptype == 1 ? (desc ? "Largest on top" : "Smallest on top") : (desc ? "Z on top" : "A on top");
    *p = shns_bstr(l);
    return SHNS_OK;
}
static vb_i32 pd_GetAggregationType(void *t, vb_u32 *n) { (void)t; if (n) *n = 0; return SHNS_OK; }   /* PDAT_DEFAULT */
static vb_i32 pd_GetConditionType(void *t, vb_u32 *ct, vb_u32 *op) { const ShProp *d = pd_of(t); if (ct) *ct = d && d->disptype == 3 ? 3 : d && d->disptype == 1 ? 2 : 1; if (op) *op = 0; return SHNS_OK; }
/* IPropertyEnumTypeList of System.Kind (SHNS_PETL; s->list: "value\ttext"), IPropertyEnumType (SHNS_PET; s->path: the
   value, s->list: the text) - the kinds of Windows 7, for the search of ucShellBrowse */
static const char *const shps_kinds[][2] = {
    { "calendar", "Calendar" }, { "communication", "Communication" }, { "contact", "Contact" }, { "document", "Document" },
    { "email", "E-mail" }, { "feed", "Feed" }, { "folder", "Folder" }, { "game", "Game" },
    { "instantmessage", "Instant Message" }, { "journal", "Journal" }, { "link", "Link" }, { "movie", "Movie" },
    { "music", "Music" }, { "note", "Note" }, { "picture", "Picture" }, { "program", "Program" },
    { "recordedtv", "Recorded TV" }, { "searchfolder", "Saved Search" }, { "task", "Task" }, { "video", "Video" },
    { "webhistory", "Web History" },
};
static vb_i32 pd_GetEnumTypeList(void *t, const void *riid, void **pp)
{
    (void)riid;
    const ShProp *d = pd_of(t);
    if (!pp) return SHNS_POINTER;
    *pp = 0;
    if (!d || strcmp(d->name, "System.Kind")) return (vb_i32)0x80070490;
    vb_i32 hr = shns_give(SHNS_PETL, -1, pp);
    if (hr) return hr;
    ShNs *s = shns_of(*pp);
    s->list = new QStringList();
    for (auto &k : shps_kinds) *s->list << QString(k[0]) + "\t" + k[1];
    return SHNS_OK;
}
static vb_i32 petl_GetCount(void *t, vb_u32 *n) { ShNs *s = shns_of(t); if (n) *n = s && s->list ? (vb_u32)s->list->size() : 0; return SHNS_OK; }
static vb_i32 petl_GetAt(void *t, vb_i64 i, const void *riid, void **pp)
{
    (void)riid;
    ShNs *s = shns_of(t);
    if (!pp) return SHNS_POINTER;
    *pp = 0;
    if (!s || !s->list || i < 0 || i >= s->list->size()) return SHNS_INVALIDARG;
    vb_i32 hr = shns_give(SHNS_PET, -1, pp);
    if (hr) return hr;
    ShNs *e = shns_of(*pp);
    QStringList f = s->list->at((int)i).split('\t');
    e->path = new QString(f.value(0)); e->list = new QStringList(f.value(1));
    return SHNS_OK;
}
static vb_i32 petl_FindMatchingIndex(void *t, const unsigned char *v, vb_u32 *idx)
{
    ShNs *s = shns_of(t);
    if (!idx) return SHNS_POINTER;
    QString x = shps_var_text(-1, v);
    for (int i = 0; s && s->list && i < s->list->size(); i++)
        if (!s->list->at(i).section('\t', 0, 0).compare(x, Qt::CaseInsensitive)) { *idx = (vb_u32)i; return SHNS_OK; }
    return (vb_i32)0x80070490;
}
static vb_i32 shps_notimpl_pp(void *t, vb_i64 i, const void *riid, void **pp) { (void)t; (void)i; (void)riid; if (pp) *pp = 0; return SHNS_NOTIMPL; }
static void *const petl_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)petl_GetCount, (void *)petl_GetAt, (void *)shps_notimpl_pp /* GetConditionAt */, (void *)petl_FindMatchingIndex,
};
static vb_i32 pet_GetEnumType(void *t, vb_u32 *e) { (void)t; if (e) *e = 0; return SHNS_OK; }   /* PET_DISCRETEVALUE */
static vb_i32 pet_GetValue(void *t, unsigned char *v)
{
    ShNs *s = shns_of(t);
    if (!v) return SHNS_POINTER;
    shns_var_str(v, s && s->path ? *s->path : QString());
    return SHNS_OK;
}
static vb_i32 pet_GetRange(void *t, unsigned char *v) { (void)t; if (v) memset(v, 0, 16); return SHNS_OK; }
static vb_i32 pet_GetDisplayText(void *t, vb_i32 *p)
{
    ShNs *s = shns_of(t);
    if (!p) return SHNS_POINTER;
    *p = shns_bstr(s && s->list ? s->list->value(0) : QString());
    return SHNS_OK;
}
static void *const pet_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)pet_GetEnumType, (void *)pet_GetValue, (void *)pet_GetRange /* GetRangeMinValue */,
    (void *)pet_GetRange /* GetRangeSetValue */, (void *)pet_GetDisplayText,
};
static vb_i32 pd_CoerceToCanonicalValue(void *t, unsigned char *v) { (void)t; (void)v; return SHNS_OK; }
static vb_i32 pd_FormatForDisplay(void *t, const unsigned char *var, vb_i64 flags, vb_i32 *ppsz)
{
    (void)flags;
    ShNs *s = shns_of(t);
    if (!s || !ppsz) return SHNS_POINTER;
    *ppsz = shns_bstr(shps_var_text(s->pos, var));
    return SHNS_OK;
}
static vb_i32 pd_IsValueCanonical(void *t, const unsigned char *v) { (void)t; (void)v; return SHNS_OK; }
static void *const pd_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)pd_GetPropertyKey, (void *)pd_GetCanonicalName, (void *)pd_GetPropertyType, (void *)pd_GetDisplayName,
    (void *)pd_GetEditInvitation, (void *)pd_GetTypeFlags, (void *)pd_GetViewFlags, (void *)pd_GetDefaultColumnWidth,
    (void *)pd_GetDisplayType, (void *)pd_GetColumnState, (void *)pd_GetGroupingRange, (void *)pd_GetRelativeDescriptionType,
    (void *)pd_GetRelativeDescription, (void *)pd_GetSortDescription, (void *)pd_GetSortDescriptionLabel,
    (void *)pd_GetAggregationType, (void *)pd_GetConditionType, (void *)pd_GetEnumTypeList,
    (void *)pd_CoerceToCanonicalValue, (void *)pd_FormatForDisplay, (void *)pd_IsValueCanonical,
};
static void *const *psys_vtbl_of(int kind)
{
    switch (kind) {
    case SHNS_PSYS: return psys_vtbl;
    case SHNS_PDLIST: return pdl_vtbl;
    case SHNS_PDESC: return pd_vtbl;
    case SHNS_PETL: return petl_vtbl;
    case SHNS_PET: return pet_vtbl;
    }
    return nullptr;
}

/* ---- the APIs of propsys.dll */
static vb_i64 shps_obj_out(vb_dllarg *out, vbobj o)   /* an object into a ppv As Any (its ObjPtr; dll.c sets the variable) */
{
    unsigned char *pp = (unsigned char *)vb_dllarg_ptr(out, 4);
    if (!pp) return SHNS_POINTER;
    vb_i32 n = 0;
    if (o) { vb_oaddref(o); n = vb_objptr(o, nullptr); }
    memcpy(pp, &n, 4);
    vb_ownif = &dx_ownif_ops;                    /* (vb_com_vtthis: the vtables of these objects) */
    return o ? SHNS_OK : (vb_i32)0x80070490;
}
static vbobj shps_new_desc(int i)
{
    if (i < 0) return nullptr;
    vbobj o = shns_new(SHNS_PDESC, -1);
    if (o) ((ShNs *)o)->pos = i;
    return o;
}
static const unsigned char *shps_key_arg(vb_dllarg *a) { return (const unsigned char *)vb_dllarg_ptr(a, 20); }
/* PSGetPropertySystem(riid, ppv) */
static vb_i64 ps_GetPropertySystem(vb_i32 argc, vb_dllarg *a) { if (argc < 2) return SHNS_INVALIDARG; return shps_obj_out(&a[1], shns_new(SHNS_PSYS, -1)); }
/* PSGetPropertyDescription(key, riid, ppv), PSGetPropertyDescriptionByName(name, riid, ppv) */
static vb_i64 ps_GetPropertyDescription(vb_i32 argc, vb_dllarg *a) { if (argc < 3) return SHNS_INVALIDARG; return shps_obj_out(&a[2], shps_new_desc(shps_find(shps_key_arg(&a[0])))); }
static vb_i64 ps_GetPropertyDescriptionByName(vb_i32 argc, vb_dllarg *a) { if (argc < 3) return SHNS_INVALIDARG; return shps_obj_out(&a[2], shps_new_desc(shps_find_name(wstr_arg(&a[0])))); }
/* PSGetPropertyDescriptionListFromString(str, riid, ppv) */
static vb_i64 ps_GetPropertyDescriptionListFromString(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return SHNS_INVALIDARG;
    vbobj o = shns_new(SHNS_PDLIST, -1);
    if (o) { ShNs *s = (ShNs *)o; s->list = new QStringList(); for (int i : shps_parse_list(wstr_arg(&a[0]))) *s->list << QString::number(i); }
    return shps_obj_out(&a[2], o);
}
/* PSGetPropertyKeyFromName(name, pkey), PSGetNameFromPropertyKey(key, ppsz) */
static vb_i64 ps_GetPropertyKeyFromName(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return SHNS_INVALIDARG;
    unsigned char *k = (unsigned char *)vb_dllarg_ptr(&a[1], 20);
    int i = shps_find_name(wstr_arg(&a[0]));
    if (!k) return SHNS_POINTER;
    if (i < 0) { memset(k, 0, 20); return (vb_i32)0x80070490; }
    shps_key(i, k);
    return SHNS_OK;
}
static vb_i64 ps_GetNameFromPropertyKey(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return SHNS_INVALIDARG;
    vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[1], 4);
    int i = shps_find(shps_key_arg(&a[0]));
    if (!p) return SHNS_POINTER;
    *p = i >= 0 ? shns_bstr(shps[i].name) : 0;
    return i >= 0 ? SHNS_OK : (vb_i32)0x80070490;
}
/* PSFormatPropertyValue(pps, ppd, flags, ppsz): ObjPtr of an IPropertyStore of shellns.inc and of a description */
static ShNs *shps_of_num(vb_i64 n)
{
    if (!n) return nullptr;
    vbobj o = (vbobj)vb_ptr_try(n, (vb_i32)sizeof(vbobjh));
    if (!o || !shns_ours(o)) o = shns_object((void *)(intptr_t)n);   /* (an interface pointer) */
    return o && shns_ours(o) ? (ShNs *)vb_oid(o) : nullptr;
}
static vb_i64 ps_FormatPropertyValue(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return SHNS_INVALIDARG;
    ShNs *st = shps_of_num(A(&a[0])), *pd = shps_of_num(A(&a[1]));
    vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[3], 4);
    if (!p) return SHNS_POINTER;
    *p = 0;
    if (!st || !pd || pd->kind != SHNS_PDESC) return SHNS_INVALIDARG;
    unsigned char v[16], key[20];
    shps_key(pd->pos, key);
    if (shns_is_path(st)) shps_value(*st->path, pd->pos, v);
    else shns_prop(st->prn, key, v);
    *p = shns_bstr(shps_var_text(pd->pos, v));
    return SHNS_OK;
}

/* SHGetIDListFromObject(punk, ppidl): the item list of an item / folder of shellns.inc (its ObjPtr or interface);
   ExtractIconExW(file, index, phLarge, phSmall, n): no icons of DLLs here (0, the handles 0) */
static vb_i64 s_SHGetIDListFromObject(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return SHNS_INVALIDARG;
    vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[1], 4);
    if (!p) return SHNS_POINTER;
    *p = 0;
    ShNs *s = a[0].kind == VBD_OBJ ? (shns_ours((vbobj)a[0].p) ? (ShNs *)vb_oid((vbobj)a[0].p) : nullptr) : shps_of_num(A(&a[0]));
    if (!s) return SHNS_INVALIDARG;
    *p = shns_is_path(s) ? shns_pidl_loc(*s->path) : shns_pidl(s->prn);
    return SHNS_OK;
}
static vb_i64 s_ExtractIconExW(vb_i32 argc, vb_dllarg *a)
{
    for (int i = 2; i < 4 && i < argc; i++) { vb_i32 *p = (vb_i32 *)vb_dllarg_ptr(&a[i], 4); if (p) *p = 0; }
    return 0;
}

