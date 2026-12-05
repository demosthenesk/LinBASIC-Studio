/* shellsrch.inc - the libraries, the searches and the previews of the shell written again for Linux (Phase 20.20;
 * after shellops.inc): the Libraries folder (Documents, Music, Pictures, Videos: the desktop's folders of the user,
 * XDG) with ShellLibrary (IShellLibrary), the searches - ConditionFactory (IConditionFactory(2), ICondition(2)),
 * QueryParserManager / IQueryParser / IQuerySolution (Advanced Query Syntax: words, name:, kind:, ext:, size:, date:,
 * OR, NOT), SearchFolderItemFactory (ISearchFolderItemFactory) whose item is a folder of the results ("::search/n":
 * the files under its scope the condition takes) -, the preview handler of the runtime (IPreviewHandler with
 * IInitializeWithFile / Item / Stream, IPreviewHandlerVisuals: text, source code, HTML, Markdown, PDF pages
 * (pdftoppm), fonts, OpenDocument, pictures) that AssocQueryString gives for the types it previews, and the table of
 * the interfaces of the objects of shellops.inc and of this file.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <QPlainTextEdit>
#include <QTextBrowser>
#include <QScrollArea>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

/* ---------------------------------------------------------------- the libraries */
static const char SHL_CLSID_LIBRARIES[] = "::{031E4825-7B94-4DC3-B131-E946B44C8DD5}";
struct ShLibDef { const char *name, *kfid; QStandardPaths::StandardLocation where; const char *ftype; };
static const ShLibDef shl_libs[] = {
    { "Documents", "{7B0DB17D-9CD2-4A93-9733-46CC89022E7C}", QStandardPaths::DocumentsLocation, "{7D49D726-3C21-4F05-99AA-FDC2C9474656}" },
    { "Music", "{2112AB0A-C86A-4FFE-A368-0DE96E47012E}", QStandardPaths::MusicLocation, "{94D6DDCC-4A68-4175-A374-BD584A510B78}" },
    { "Pictures", "{A990AE9F-A03B-4E80-94BC-9912D7504104}", QStandardPaths::PicturesLocation, "{B3690E58-E961-423B-B687-386EBFD83239}" },
    { "Videos", "{491E922F-5643-4AF4-A7EB-4E7A138D8174}", QStandardPaths::MoviesLocation, "{5FA96407-7E77-483C-AC93-691D05850DE8}" },
};
static int shl_index(const QString &loc)
{
    if (!loc.startsWith("::libraries/")) return -1;
    QString n = loc.mid(12);
    for (int i = 0; i < 4; i++) if (!n.compare(shl_libs[i].name, Qt::CaseInsensitive)) return i;
    return -1;
}
static QStringList shl_folders(int i)
{
    QStringList r;
    if (i < 0 || i > 3) return r;
    for (const QString &p : QStandardPaths::standardLocations(shl_libs[i].where))
        if (QFileInfo(p).isDir() && QDir::cleanPath(p) != QDir::homePath()) r << QDir::cleanPath(p);
    if (r.isEmpty()) r << QDir::homePath() + "/" + shl_libs[i].name;
    return r;
}
/* ---------------------------------------------------------------- the searches: their folders "::search/n" */
struct ShSearch { QString name; QStringList scope; ShCond cond; QStringList found; qint64 when = 0; };
static std::vector<ShSearch> shs_list;
static int shs_index(const QString &loc)
{
    if (!loc.startsWith("::search/")) return -1;
    bool ok; int n = loc.mid(9).toInt(&ok);
    return ok && n >= 0 && n < (int)shs_list.size() ? n : -1;
}
/* the places of shellsrch.inc for shellns.inc */
static bool shx_vloc(const QString &loc) { return loc == "::libraries" || loc.startsWith("::libraries/") || loc.startsWith("::search/"); }
static QString shx_vdisplay(const QString &loc)
{
    if (loc == "::libraries") return "Libraries";
    int i = shl_index(loc);
    if (i >= 0) return shl_libs[i].name;
    int k = shs_index(loc);
    if (k >= 0) return shs_list[(size_t)k].name.isEmpty() ? QString("Search Results") : shs_list[(size_t)k].name;
    return loc.mid(2);
}
static QString shx_vparent(const QString &loc)
{
    if (loc == "::libraries" || loc.startsWith("::search/")) return "::desktop";
    return "::libraries";
}
static QString shx_vparsing(const QString &loc)
{
    if (loc == "::libraries") return SHL_CLSID_LIBRARIES;
    int i = shl_index(loc);
    if (i >= 0) return QString(SHL_CLSID_LIBRARIES) + "\\" + shl_libs[i].name + ".library-ms";
    int k = shs_index(loc);
    if (k >= 0) return QString("search-ms:displayname=%1&crumb=lbsearch:%2").arg(QString::fromUtf8(QUrl::toPercentEncoding(shx_vdisplay(loc)))).arg(k);
    return loc;
}
static QString shx_vfrom_parsing(const QString &n)
{
    if (n.startsWith(SHL_CLSID_LIBRARIES, Qt::CaseInsensitive)) {
        QString r = n.mid((int)strlen(SHL_CLSID_LIBRARIES));
        if (r.startsWith('\\')) r = r.mid(1);
        if (r.isEmpty()) return "::libraries";
        if (r.endsWith(".library-ms", Qt::CaseInsensitive)) r.chop(11);
        for (int i = 0; i < 4; i++) if (!r.compare(shl_libs[i].name, Qt::CaseInsensitive)) return QString("::libraries/") + shl_libs[i].name;
        return QString();
    }
    if (n.startsWith("search-ms:", Qt::CaseInsensitive)) {
        int k = n.indexOf("lbsearch:");
        if (k >= 0) { int x = n.mid(k + 9).section('&', 0, 0).toInt(); if (x >= 0 && x < (int)shs_list.size()) return QString("::search/%1").arg(x); }
        return QString();
    }
    if (n.startsWith("::libraries") || n.startsWith("::search/")) return n;
    return QString();
}
static QStringList shs_run(ShSearch &s);
static QStringList shx_vchildren(const QString &loc)
{
    QStringList l;
    if (loc == "::libraries") { for (int i = 0; i < 4; i++) l << QString("::libraries/") + shl_libs[i].name; return l; }
    int i = shl_index(loc);
    if (i >= 0) {
        for (const QString &f : shl_folders(i)) {
            QDir d(f);
            for (const QFileInfo &fi : d.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::DirsFirst | QDir::Name | QDir::IgnoreCase))
                l << fi.absoluteFilePath();
        }
        return l;
    }
    int k = shs_index(loc);
    if (k >= 0) return shs_run(shs_list[(size_t)k]);
    return l;
}

/* ---------------------------------------------------------------- the conditions */
static QString shc_prop_name(const unsigned char *key)
{
    int i = key ? shps_find(key) : -1;
    return i >= 0 ? QString(shps[i].name) : QString();
}
static QVariant shc_value(const QString &loc, const QString &prop)
{
    QFileInfo fi(loc);
    QString p = prop.toLower();
    if (p == "system.itemnamedisplay" || p == "system.filename" || p == "system.itemname" || p.isEmpty())
        return loc.startsWith('/') ? fi.fileName() : shns_display(loc);
    if (p == "system.size") return (qlonglong)fi.size();
    if (p == "system.datemodified" || p == "system.itemdate") return fi.lastModified();
    if (p == "system.datecreated") return fi.birthTime().isValid() ? fi.birthTime() : fi.lastModified();
    if (p == "system.dateaccessed") return fi.lastRead();
    if (p == "system.fileextension") return fi.suffix().isEmpty() ? QString() : "." + fi.suffix();
    if (p == "system.itemtypetext" || p == "system.itemtype") return shns_type(loc);
    if (p == "system.itempathdisplay" || p == "system.parsingpath") return shx_win(loc);
    if (p == "system.itemfolderpathdisplay") return shx_win(fi.absolutePath());
    if (p == "system.kind") {
        QMimeDatabase db; QString m = fi.isDir() ? QString("inode/directory") : db.mimeTypeForFile(fi).name();
        if (fi.isDir()) return "folder";
        if (m.startsWith("image/")) return "picture";
        if (m.startsWith("audio/")) return "music";
        if (m.startsWith("video/")) return "video";
        if (m.startsWith("text/") || m.contains("document") || m.contains("pdf") || m.contains("msword") || m.contains("opendocument")) return "document";
        if (m.contains("zip") || m.contains("compressed") || m.contains("archive") || m.contains("tar")) return "compressed";
        if (m.contains("executable") || m.contains("x-sh") || m.contains("x-ms-dos")) return "program";
        return "unknown";
    }
    return QVariant();
}
static bool shc_wild(const QString &v, const QString &pat)
{
    QRegularExpression re(QRegularExpression::wildcardToRegularExpression(pat, QRegularExpression::UnanchoredWildcardConversion),
                          QRegularExpression::CaseInsensitiveOption);
    QRegularExpression full("^(?:" + re.pattern() + ")$", QRegularExpression::CaseInsensitiveOption);
    return full.match(v).hasMatch();
}
static bool shc_match(const ShCond &c, const QString &loc)
{
    switch (c.type) {
    case 1: for (const ShCond &s : c.subs) if (!shc_match(s, loc)) return false; return true;
    case 2: for (const ShCond &s : c.subs) if (shc_match(s, loc)) return true; return c.subs.empty();
    case 3: return c.subs.empty() ? true : !shc_match(c.subs[0], loc);
    case 4: return true;
    case 5: return false;
    }
    QVariant v = shc_value(loc, c.prop);
    if (!v.isValid()) return false;
    if (v.typeId() == QMetaType::QString || c.val.typeId() == QMetaType::QString) {
        QString a = v.toString(), b = c.val.toString();
        switch (c.cop) {
        case 0: case 9: case 13: return a.contains(b, Qt::CaseInsensitive);   /* IMPLICIT, VALUE_CONTAINS, WORD_STARTSWITH (of any word) */
        case 1: case 12: return !a.compare(b, Qt::CaseInsensitive);
        case 2: return a.compare(b, Qt::CaseInsensitive) != 0;
        case 3: return a.compare(b, Qt::CaseInsensitive) < 0;
        case 4: return a.compare(b, Qt::CaseInsensitive) > 0;
        case 5: return a.compare(b, Qt::CaseInsensitive) <= 0;
        case 6: return a.compare(b, Qt::CaseInsensitive) >= 0;
        case 7: return a.startsWith(b, Qt::CaseInsensitive);
        case 8: return a.endsWith(b, Qt::CaseInsensitive);
        case 10: return !a.contains(b, Qt::CaseInsensitive);
        case 11: return shc_wild(a, b);         /* COP_DOSWILDCARDS */
        }
        return false;
    }
    double a, b;
    if (v.typeId() == QMetaType::QDateTime) { a = (double)v.toDateTime().toSecsSinceEpoch(); b = c.val.typeId() == QMetaType::QDateTime ? (double)c.val.toDateTime().toSecsSinceEpoch() : c.val.toDouble(); }
    else { a = v.toDouble(); b = c.val.toDouble(); }
    switch (c.cop) {
    case 0: case 1: return a == b;
    case 2: return a != b;
    case 3: return a < b;
    case 4: return a > b;
    case 5: return a <= b;
    case 6: return a >= b;
    }
    return false;
}
/* a search: the files and folders under its scope (the home folder without one) the condition takes - no hidden
   folders, at most 5000 results in 20 seconds; kept 5 seconds for the next enumeration */
static QStringList shs_run(ShSearch &s)
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (s.when && now - s.when < 5000) return s.found;
    QStringList scope, within;
    bool inres = false;
    for (const QString &l : s.scope) {
        if (l.startsWith("::search/")) {       /* (a search in the results of a search: those it takes again) */
            int k = l.mid(9).toInt();
            if (k >= 0 && k < (int)shs_list.size() && &shs_list[(size_t)k] != &s) { within << shs_run(shs_list[(size_t)k]); inres = true; }
        }
        else if (l == "::desktop" || l == "::computer") scope << QDir::homePath();
        else if (l == "::libraries") { for (int i = 0; i < 4; i++) scope << shl_folders(i); }
        else if (shl_index(l) >= 0) scope << shl_folders(shl_index(l));
        else if (l.startsWith('/')) scope << l;
    }
    QStringList r;
    if (inres && scope.isEmpty()) {
        within.removeDuplicates();
        for (const QString &p : within) if (shc_match(s.cond, p)) r << p;
        s.found = r; s.when = QDateTime::currentMSecsSinceEpoch();
        return r;
    }
    if (scope.isEmpty()) scope << QDir::homePath();
    scope.removeDuplicates();
    QElapsedTimer t; t.start();
    for (const QString &root : scope) {
        QDirIterator it(root, QDir::AllEntries | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext() && r.size() < 5000 && t.elapsed() < 20000) {
            QString p = it.next();
            if (p.contains("/.")) continue;     /* (the hidden folders of the desktop: caches, settings) */
            if (shc_match(s.cond, p) && !r.contains(p)) r << p;
            if ((r.size() & 63) == 0) QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        }
    }
    s.found = r; s.when = QDateTime::currentMSecsSinceEpoch();
    return r;
}
static vb_i32 shc_give(const ShCond &c, void **pp)
{
    vb_i32 hr = shx_give(SHNS_COND, QStringList(), pp);
    if (!hr) { ShNs *s = shns_of(*pp); s->x->cond = c; s->x->hascond = true; }
    return hr;
}
static bool shc_of(void *p, ShCond &c)
{
    vbobj o = shns_object(p);
    ShNs *s = o ? (ShNs *)o : nullptr;
    if (!shx_has(s) || !s->x->hascond) return false;
    c = s->x->cond;
    return true;
}
/* a PROPVARIANT (16 bytes) as a value */
static QVariant shc_var(const unsigned char *v)
{
    if (!v) return QVariant();
    vb_u16 vt; memcpy(&vt, v, 2);
    switch (vt) {
    case 8: case 31: { vb_i32 n; memcpy(&n, v + 8, 4); return shx_wstr(n); }
    case 3: case 19: case 22: case 23: { vb_i32 n; memcpy(&n, v + 8, 4); return (qlonglong)n; }
    case 2: case 18: { vb_i16 n; memcpy(&n, v + 8, 2); return (qlonglong)n; }
    case 11: { vb_i16 n; memcpy(&n, v + 8, 2); return n != 0; }
    case 20: case 21: { vb_i64 n; memcpy(&n, v + 8, 8); return (qlonglong)n; }
    case 5: { double d; memcpy(&d, v + 8, 8); return d; }
    case 7: { double d; memcpy(&d, v + 8, 8); return QDateTime(QDate(1899, 12, 30), QTime(0, 0)).addMSecs((qint64)(d * 86400000.0)); }
    case 64: { vb_i64 ft; memcpy(&ft, v + 8, 8); return QDateTime::fromMSecsSinceEpoch(ft / 10000 - 11644473600000LL); }
    }
    return QVariant();
}
/* IConditionFactory: MakeNot, MakeAndOr, MakeLeaf, Resolve; IConditionFactory2: CreateTrueFalse, CreateNegation,
   CreateCompoundFromObjectArray, CreateCompoundFromArray, CreateStringLeaf, CreateIntegerLeaf, CreateBooleanLeaf,
   CreateLeaf, ResolveCondition */
static vb_i32 cf_MakeNot(void *t, void *sub, vb_i64 simp, void **pp)
{
    (void)t; (void)simp;
    ShCond c, s; c.type = 3;
    if (shc_of(sub, s)) c.subs.push_back(s);
    return shc_give(c, pp);
}
static vb_i32 cf_MakeLeaf(void *t, vb_i64 prop, vb_i64 cop, vb_i64 vtype, const unsigned char *var, void *a, void *b, void *cc, vb_i64 expand, void **pp)
{
    (void)t; (void)vtype; (void)a; (void)b; (void)cc; (void)expand;
    ShCond c; c.prop = shx_wstr(prop); c.cop = (int)cop; c.val = shc_var(var);
    return shc_give(c, pp);
}
static vb_i32 cf_Resolve(void *t, void *pc, vb_i64 opt, const void *st, void **pp)
{
    (void)t; (void)opt; (void)st;
    ShCond c;
    if (!shc_of(pc, c)) return SHNS_INVALIDARG;
    return shc_give(c, pp);
}
static vb_i32 cf_CreateTrueFalse(void *t, vb_i64 v, vb_i64 cco, const void *riid, void **pp)
{
    (void)t; (void)cco; (void)riid;
    ShCond c; c.type = v ? 4 : 5;
    return shc_give(c, pp);
}
static vb_i32 cf_CreateNegation(void *t, void *sub, vb_i64 cco, const void *riid, void **pp) { (void)cco; (void)riid; return cf_MakeNot(t, sub, 0, pp); }
static vb_i32 cf_CreateCompoundFromArray(void *t, vb_i64 ct, void *const *subs, vb_i64 n, vb_i64 cco, const void *riid, void **pp)
{
    (void)t; (void)cco; (void)riid;
    ShCond c; c.type = ct == 1 ? 2 : 1;         /* CT_OR_CONDITION 1, else AND */
    for (vb_i64 i = 0; subs && i < n && i < 256; i++) { ShCond s; if (shc_of(subs[i], s)) c.subs.push_back(s); }
    return shc_give(c, pp);
}
static vb_i32 cf_CreateStringLeaf(void *t, const unsigned char *key, vb_i64 cop, vb_i64 val, vb_i64 loc, vb_i64 cco, const void *riid, void **pp)
{
    (void)t; (void)loc; (void)cco; (void)riid;
    ShCond c; c.prop = shc_prop_name(key); c.cop = (int)cop; c.val = shx_wstr(val);
    return shc_give(c, pp);
}
static vb_i32 cf_CreateIntegerLeaf(void *t, const unsigned char *key, vb_i64 cop, vb_i64 val, vb_i64 cco, const void *riid, void **pp)
{
    (void)t; (void)cco; (void)riid;
    ShCond c; c.prop = shc_prop_name(key); c.cop = (int)cop; c.val = (qlonglong)(vb_i32)val;
    return shc_give(c, pp);
}
static vb_i32 cf_CreateBooleanLeaf(void *t, const unsigned char *key, vb_i64 cop, vb_i64 val, vb_i64 cco, const void *riid, void **pp)
{
    (void)t; (void)cco; (void)riid;
    ShCond c; c.prop = shc_prop_name(key); c.cop = (int)cop; c.val = val != 0;
    return shc_give(c, pp);
}
static vb_i32 cf_CreateLeaf(void *t, const unsigned char *key, vb_i64 cop, const unsigned char *var, vb_i64 sem, vb_i64 loc, void *a, void *b,
                            void *cc, vb_i64 cco, const void *riid, void **pp)
{
    (void)t; (void)sem; (void)loc; (void)a; (void)b; (void)cc; (void)cco; (void)riid;
    ShCond c; c.prop = shc_prop_name(key); c.cop = (int)cop; c.val = shc_var(var);
    return shc_give(c, pp);
}
static vb_i32 cf_ResolveCondition(void *t, void *pc, vb_i64 opt, const void *st, const void *riid, void **pp) { (void)riid; return cf_Resolve(t, pc, opt, st, pp); }
static void *const cf_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)cf_MakeNot, (void *)shns_notimpl /* MakeAndOr (an IEnumUnknown) */, (void *)cf_MakeLeaf, (void *)cf_Resolve,
    (void *)cf_CreateTrueFalse, (void *)cf_CreateNegation, (void *)shns_notimpl /* CreateCompoundFromObjectArray */,
    (void *)cf_CreateCompoundFromArray, (void *)cf_CreateStringLeaf, (void *)cf_CreateIntegerLeaf, (void *)cf_CreateBooleanLeaf,
    (void *)cf_CreateLeaf, (void *)cf_ResolveCondition,
};
/* ICondition(2): GetClassID, IsDirty, Load, Save, GetSizeMax, GetConditionType, GetSubConditions, GetComparisonInfo,
   GetValueType, GetValueNormalization, GetInputTerms, Clone, GetLocale, GetLeafConditionInfo */
static ShCond *cond_of(void *t) { ShNs *s = shns_of(t); return shx_has(s) ? &s->x->cond : nullptr; }
static vb_i32 cond_GetConditionType(void *t, vb_i32 *ct)
{
    ShCond *c = cond_of(t);
    if (!c || !ct) return SHNS_POINTER;
    *ct = c->type == 1 ? 0 : c->type == 2 ? 1 : c->type == 3 ? 2 : 3;   /* CT_AND 0, OR 1, NOT 2, LEAF 3 */
    return SHNS_OK;
}
static vb_i32 cond_GetSubConditions(void *t, const void *riid, void **pp)
{
    (void)riid;
    ShCond *c = cond_of(t);
    if (!c || !pp) return SHNS_POINTER;
    if (c->subs.empty()) { *pp = nullptr; return SHNS_FALSE; }
    return shc_give(c->subs[0], pp);            /* (an IEnumUnknown of Windows: the first here) */
}
static vb_i32 cond_GetComparisonInfo(void *t, vb_i32 *pname, vb_i32 *cop, unsigned char *var)
{
    ShCond *c = cond_of(t);
    if (!c) return SHNS_POINTER;
    if (pname) *pname = shns_bstr(c->prop);
    if (cop) *cop = c->cop;
    if (var) { memset(var, 0, 16); if (c->val.isValid()) shns_var_str(var, c->val.toString()); }
    return c->type == 0 ? SHNS_OK : SHNS_FALSE;
}
static vb_i32 cond_Clone(void *t, void **pp) { ShCond *c = cond_of(t); return c ? shc_give(*c, pp) : SHNS_POINTER; }
static vb_i32 cond_GetClassID(void *t, void *id) { (void)t; shns_guid_put(id, "{52F15C89-5A17-48E1-BBCD-46A3F89C7CC2}"); return SHNS_OK; }
static void *const cond_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)cond_GetClassID, (void *)shps_ok /* IsDirty: S_FALSE would be right, nothing changes */, (void *)shns_notimpl /* Load */,
    (void *)shns_notimpl /* Save */, (void *)shns_notimpl /* GetSizeMax */, (void *)cond_GetConditionType,
    (void *)cond_GetSubConditions, (void *)cond_GetComparisonInfo, (void *)shns_notimpl /* GetValueType */,
    (void *)shns_notimpl /* GetValueNormalization */, (void *)shns_notimpl /* GetInputTerms */, (void *)cond_Clone,
    (void *)shns_notimpl /* GetLocale */, (void *)shns_notimpl /* GetLeafConditionInfo */,
};

/* ---------------------------------------------------------------- the query parser (Advanced Query Syntax, a part):
   words (in the name), "a phrase", name: / filename:, ext: / type: / fileext:, kind:, size: (>1MB, <=200KB,
   empty / tiny / small / medium / large / huge / gigantic), date: / datemodified: (today, yesterday, >YYYY-MM-DD),
   OR, NOT / - ; the rest AND */
static qlonglong shq_bytes(QString v)
{
    v = v.trimmed().toUpper();
    double m = 1;
    if (v.endsWith("KB")) { m = 1024; v.chop(2); } else if (v.endsWith("MB")) { m = 1048576; v.chop(2); }
    else if (v.endsWith("GB")) { m = 1073741824.0; v.chop(2); } else if (v.endsWith("B")) v.chop(1);
    return (qlonglong)(v.toDouble() * m);
}
static ShCond shq_term(QString w)
{
    ShCond c;
    bool neg = false;
    if (w.startsWith('-')) { neg = true; w = w.mid(1); }
    int k = w.indexOf(':');
    QString prop = k > 0 ? w.left(k).toLower() : QString(), v = k > 0 ? w.mid(k + 1) : w;
    v.remove('"');
    int cop = 9;
    auto ops = [&](QString &x) {
        if (x.startsWith(">=")) { cop = 6; x = x.mid(2); } else if (x.startsWith("<=")) { cop = 5; x = x.mid(2); }
        else if (x.startsWith("<>")) { cop = 2; x = x.mid(2); } else if (x.startsWith('>')) { cop = 4; x = x.mid(1); }
        else if (x.startsWith('<')) { cop = 3; x = x.mid(1); } else if (x.startsWith('=')) { cop = 1; x = x.mid(1); }
    };
    if (prop == "size") {
        static const struct { const char *n; qlonglong a, b; } sz[] = { { "empty", 0, 0 }, { "tiny", 0, 10240 }, { "small", 10241, 102400 },
            { "medium", 102401, 1048576 }, { "large", 1048577, 16777216 }, { "huge", 16777217, 134217728 }, { "gigantic", 134217729, (qlonglong)1 << 50 } };
        for (auto &e : sz) if (!v.compare(e.n, Qt::CaseInsensitive)) {
            c.type = 1;
            ShCond a; a.prop = "System.Size"; a.cop = 6; a.val = e.a;
            ShCond b; b.prop = "System.Size"; b.cop = 5; b.val = e.b;
            c.subs = { a, b };
            goto done;
        }
        cop = 1; ops(v);
        c.prop = "System.Size"; c.cop = cop; c.val = shq_bytes(v);
    } else if (prop == "date" || prop == "datemodified" || prop == "modified") {
        QDate d = QDate::currentDate();
        cop = 1; ops(v);
        QString lv = v.toLower();
        if (lv == "today") { } else if (lv == "yesterday") d = d.addDays(-1);
        else d = QDate::fromString(v, Qt::ISODate).isValid() ? QDate::fromString(v, Qt::ISODate) : QDate::fromString(v, "M/d/yyyy");
        QDateTime s(d, QTime(0, 0)), e(d, QTime(23, 59, 59));
        if (cop == 1) {
            c.type = 1;
            ShCond a; a.prop = "System.DateModified"; a.cop = 6; a.val = s;
            ShCond b; b.prop = "System.DateModified"; b.cop = 5; b.val = e;
            c.subs = { a, b };
        } else { c.prop = "System.DateModified"; c.cop = cop; c.val = cop == 4 || cop == 5 ? e : s; }
    } else if (prop == "kind") { c.prop = "System.Kind"; c.cop = 1; c.val = v.toLower() == "pictures" ? QString("picture") : v.toLower(); }
    else if (prop == "ext" || prop == "fileext" || prop == "type") { c.prop = "System.FileExtension"; c.cop = 1; c.val = v.startsWith('.') ? v : "." + v; }
    else {
        c.prop = "System.ItemNameDisplay";
        if (v.contains('*') || v.contains('?')) { c.cop = 11; c.val = v; }
        else { c.cop = 9; c.val = v; }
    }
done:
    if (neg) { ShCond n; n.type = 3; n.subs.push_back(c); return n; }
    return c;
}
static ShCond shq_parse(const QString &q)
{
    QStringList words;
    QString cur; bool quote = false;
    for (QChar ch : q) {
        if (ch == '"') { quote = !quote; cur += ch; continue; }
        if (ch.isSpace() && !quote) { if (!cur.isEmpty()) words << cur; cur.clear(); continue; }
        cur += ch;
    }
    if (!cur.isEmpty()) words << cur;
    ShCond all; all.type = 1;
    std::vector<ShCond> ors;
    bool notnext = false;
    for (const QString &w : words) {
        if (w == "OR") { ors.push_back(all.subs.empty() ? ShCond() : all.subs.back()); if (!all.subs.empty()) all.subs.pop_back(); continue; }
        if (w == "AND") continue;
        if (w == "NOT") { notnext = true; continue; }
        ShCond c = shq_term(w);
        if (notnext) { ShCond n; n.type = 3; n.subs.push_back(c); c = n; notnext = false; }
        if (!ors.empty()) { ShCond o; o.type = 2; o.subs = ors; o.subs.push_back(c); ors.clear(); all.subs.push_back(o); }
        else all.subs.push_back(c);
    }
    if (all.subs.size() == 1) return all.subs[0];
    if (all.subs.empty()) { ShCond t; t.type = 4; return t; }
    return all;
}
/* IQueryParserManager: CreateLoadedParser(pszCatalog, langid, riid, ppQueryParser), InitializeOptions, SetOption */
static vb_i32 qpm_CreateLoadedParser(void *t, vb_i64 cat, vb_i64 lang, const void *riid, void **pp) { (void)t; (void)cat; (void)lang; (void)riid; return shx_give(SHNS_QP, QStringList(), pp); }
static vb_i32 qpm_ok3(void *t, vb_i64 a, vb_i64 b, vb_i64 c) { (void)t; (void)a; (void)b; (void)c; return SHNS_OK; }
static void *const qpm_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)qpm_CreateLoadedParser, (void *)qpm_ok3, (void *)qpm_ok3 };
/* IQueryParser: Parse(pszInputString, pCustomProperties, ppSolution) ... */
static vb_i32 qp_Parse(void *t, vb_i64 psz, void *custom, void **pp)
{
    (void)t; (void)custom;
    vb_i32 hr = shx_give(SHNS_QSOL, QStringList(), pp);
    if (!hr) { ShNs *s = shns_of(*pp); s->x->name = shx_wstr(psz); s->x->cond = shq_parse(s->x->name); s->x->hascond = true; }
    return hr;
}
static vb_i32 qp_ok2(void *t, vb_i64 a, vb_i64 b) { (void)t; (void)a; (void)b; return SHNS_OK; }
static void *const qp_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)qp_Parse, (void *)qp_ok2 /* SetOption */,
    (void *)shns_notimpl /* GetOption */, (void *)qpm_ok3 /* SetMultiOption */, (void *)shns_notimpl /* GetSchemaProvider */,
    (void *)shns_notimpl /* RestateToString */, (void *)shns_notimpl /* ParsePropertyValue */, (void *)shns_notimpl /* RestatePropertyValueToString */,
};
/* IQuerySolution (an IConditionFactory): MakeNot, MakeAndOr, MakeLeaf, Resolve, GetQuery(ppQueryNode, ppMainType),
   GetErrors, GetLexicalData */
static vb_i32 qs_GetQuery(void *t, void **ppnode, void **ppmain)
{
    ShNs *s = shns_of(t);
    if (ppmain) *ppmain = nullptr;
    if (!shx_has(s) || !ppnode) return SHNS_POINTER;
    return shc_give(s->x->cond, ppnode);
}
static vb_i32 qs_GetErrors(void *t, const void *riid, void **pp) { (void)t; (void)riid; if (pp) *pp = nullptr; return SHNS_FALSE; }
static void *const qs_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)cf_MakeNot, (void *)shns_notimpl /* MakeAndOr */,
    (void *)cf_MakeLeaf, (void *)cf_Resolve, (void *)qs_GetQuery, (void *)qs_GetErrors, (void *)shns_notimpl /* GetLexicalData */,
};

/* ---------------------------------------------------------------- ISearchFolderItemFactory: SetDisplayName,
   SetFolderTypeID, SetFolderLogicalViewMode, SetIconSize, SetVisibleColumns, SetSortColumns, SetGroupColumn,
   SetStacks, SetScope, SetCondition, GetShellItem, GetIDList */
static vb_i32 sff_SetDisplayName(void *t, vb_i64 psz) { ShNs *s = shns_of(t); if (shx_has(s)) s->x->name = shx_wstr(psz); return SHNS_OK; }
static vb_i32 sff_ok1(void *t, vb_i64 a) { (void)t; (void)a; return SHNS_OK; }
static vb_i32 sff_ok2(void *t, vb_i64 a, vb_i64 b) { (void)t; (void)a; (void)b; return SHNS_OK; }
static vb_i32 sff_SetScope(void *t, void *sia) { ShNs *s = shns_of(t); if (shx_has(s)) s->x->scope = shx_items_of(sia); return SHNS_OK; }
static vb_i32 sff_SetCondition(void *t, void *pc)
{
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    s->x->hascond = shc_of(pc, s->x->cond);
    return SHNS_OK;
}
static QString sff_loc(ShNs *s)
{
    ShSearch r;
    r.name = s->x->name; r.scope = s->x->scope;
    if (s->x->hascond) r.cond = s->x->cond; else r.cond.type = 4;
    if (r.name.isEmpty()) r.name = "Search Results";
    if (s->x->lib >= 0 && s->x->lib < (int)shs_list.size()) { shs_list[(size_t)s->x->lib] = r; return QString("::search/%1").arg(s->x->lib); }
    shs_list.push_back(r);
    s->x->lib = (int)shs_list.size() - 1;
    return QString("::search/%1").arg(s->x->lib);
}
static vb_i32 sff_GetShellItem(void *t, const void *riid, void **pp)
{
    (void)riid;
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    return shns_give_loc(SHNS_ITEM, sff_loc(s), pp);
}
static vb_i32 sff_GetIDList(void *t, vb_i32 *ppidl)
{
    ShNs *s = shns_of(t);
    if (!shx_has(s) || !ppidl) return SHNS_POINTER;
    *ppidl = shns_pidl_loc(sff_loc(s));
    return SHNS_OK;
}
static void *const sff_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)sff_SetDisplayName, (void *)sff_ok1 /* SetFolderTypeID */, (void *)sff_ok1 /* SetFolderLogicalViewMode */,
    (void *)sff_ok1 /* SetIconSize */, (void *)sff_ok2 /* SetVisibleColumns */, (void *)sff_ok2 /* SetSortColumns */,
    (void *)sff_ok1 /* SetGroupColumn */, (void *)sff_ok2 /* SetStacks */, (void *)sff_SetScope, (void *)sff_SetCondition,
    (void *)sff_GetShellItem, (void *)sff_GetIDList,
};

/* ---------------------------------------------------------------- IShellLibrary */
static ShX *lib_x(void *t) { ShNs *s = shns_of(t); return shx_has(s) ? s->x : nullptr; }
static vb_i32 lib_load(void *t, int i)
{
    ShX *x = lib_x(t);
    if (!x || i < 0) return (vb_i32)0x80070002;
    x->lib = i; x->items = shl_folders(i);
    return SHNS_OK;
}
static vb_i32 lib_LoadLibraryFromItem(void *t, void *item, vb_i64 mode)
{
    (void)mode;
    QStringList l = shx_items_of(item);
    return lib_load(t, l.isEmpty() ? -1 : shl_index(l[0]));
}
static vb_i32 lib_LoadLibraryFromKnownFolder(void *t, const void *kfid, vb_i64 mode)
{
    (void)mode;
    for (int i = 0; i < 4; i++) if (shns_guid(kfid, shl_libs[i].kfid)) return lib_load(t, i);
    return (vb_i32)0x80070002;
}
static vb_i32 lib_AddFolder(void *t, void *item) { ShX *x = lib_x(t); if (x) x->items << shx_items_of(item); return SHNS_OK; }
static vb_i32 lib_RemoveFolder(void *t, void *item) { ShX *x = lib_x(t); if (x) for (const QString &l : shx_items_of(item)) x->items.removeAll(l); return SHNS_OK; }
static vb_i32 lib_GetFolders(void *t, vb_i64 lff, const void *riid, void **pp)
{
    (void)lff;
    ShX *x = lib_x(t);
    if (!x) return SHNS_FAIL;
    return shx_give_riid(SHNS_ARRAY, x->items, riid, pp);
}
static vb_i32 lib_ResolveFolder(void *t, void *item, vb_i64 timeout, const void *riid, void **pp)
{
    (void)t; (void)timeout; (void)riid;
    QStringList l = shx_items_of(item);
    if (l.isEmpty() || !QFileInfo(l[0]).isDir()) return (vb_i32)0x80070002;
    return shns_give_loc(SHNS_ITEM, l[0], pp);
}
static vb_i32 lib_GetDefaultSaveFolder(void *t, vb_i64 dsft, const void *riid, void **pp)
{
    (void)dsft; (void)riid;
    ShX *x = lib_x(t);
    if (!x || x->items.isEmpty()) return (vb_i32)0x80070002;
    return shns_give_loc(SHNS_ITEM, x->items[0], pp);
}
static vb_i32 lib_GetOptions(void *t, vb_u32 *o) { (void)t; if (o) *o = 0; return SHNS_OK; }
static vb_i32 lib_GetFolderType(void *t, void *ftid)
{
    ShX *x = lib_x(t);
    shns_guid_put(ftid, x && x->lib >= 0 ? shl_libs[x->lib].ftype : "{5C4F28B5-F869-4E84-8E60-F11DB97C5CC7}");
    return SHNS_OK;
}
static vb_i32 lib_GetIcon(void *t, vb_i32 *psz) { (void)t; if (psz) *psz = shns_bstr("imageres.dll,-1002"); return SHNS_OK; }
static void *const lib_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)lib_LoadLibraryFromItem, (void *)lib_LoadLibraryFromKnownFolder, (void *)lib_AddFolder, (void *)lib_RemoveFolder,
    (void *)lib_GetFolders, (void *)lib_ResolveFolder, (void *)lib_GetDefaultSaveFolder, (void *)sff_ok2 /* SetDefaultSaveFolder */,
    (void *)lib_GetOptions, (void *)sff_ok2 /* SetOptions */, (void *)lib_GetFolderType, (void *)sff_ok1 /* SetFolderType */,
    (void *)lib_GetIcon, (void *)sff_ok1 /* SetIcon */, (void *)shps_ok /* Commit */, (void *)shns_notimpl /* Save */,
    (void *)shns_notimpl /* SaveInKnownFolder */,
};

/* ---------------------------------------------------------------- the preview handler of the runtime
 * IPreviewHandler: SetWindow(hwnd, prc), SetRect(prc), DoPreview, Unload, SetFocus, QueryFocus, TranslateAccelerator;
 * IInitializeWithFile.Initialize(pszFilePath, grfMode), IInitializeWithItem.Initialize(psi, grfMode),
 * IInitializeWithStream.Initialize(pstream, grfMode); IPreviewHandlerVisuals: SetBackgroundColor, SetFont,
 * SetTextColor. The preview is a widget of Qt in the program's window */
static const char SHP_CLSID[] = "{B9E5B0D3-4C1A-4F2E-9D6B-0A1C2D3E4F51}";   /* (LinBASIC's preview handler) */
static int shp_kind(const QString &file)        /* 0 none, 1 text, 2 HTML, 3 Markdown, 4 PDF, 5 font, 6 picture, 7 OpenDocument */
{
    QMimeDatabase db;
    QMimeType m = file.startsWith('.') ? db.mimeTypeForFile("x" + file, QMimeDatabase::MatchExtension)
                                       : db.mimeTypeForFile(file, QFileInfo(file).exists() ? QMimeDatabase::MatchDefault : QMimeDatabase::MatchExtension);
    QString n = m.name();
    if (n == "text/html" || n == "application/xhtml+xml") return 2;
    if (n == "text/markdown") return 3;
    if (n == "application/pdf") return QStandardPaths::findExecutable("pdftoppm").isEmpty() ? 0 : 4;
    if (n.startsWith("font/") || n.contains("font-ttf") || n.contains("font-otf") || n == "application/vnd.ms-opentype") return 5;
    if (n.startsWith("application/vnd.oasis.opendocument")) return QStandardPaths::findExecutable("unzip").isEmpty() ? 0 : 7;
    if (m.inherits("text/plain") || n == "application/json" || n == "application/xml" || n == "application/x-shellscript" ||
        n == "application/javascript" || n == "application/x-desktop") return 1;
    if (n.startsWith("video/")) return 8;       /* (as the Rich Preview of Windows Media Player: a frame, the facts, Play) */
    if (n.startsWith("audio/")) return 9;
    return 0;                                   /* (pictures: ucShellBrowse shows their thumbnails itself) */
}
static ShX *pv_x(void *t) { ShNs *s = shns_of(t); return shx_has(s) ? s->x : nullptr; }
static QRect pv_rect(const void *prc)
{
    const vb_i32 *r = (const vb_i32 *)prc;
    if (!r) return QRect();
    return QRect(QPoint(r[0], r[1]), QPoint(r[2] - 1, r[3] - 1));
}
static vb_i32 pv_SetWindow(void *t, vb_i64 hwnd, const void *prc)
{
    ShX *x = pv_x(t);
    if (!x) return SHNS_FAIL;
    x->hwnd = (vb_i32)hwnd; x->rc = pv_rect(prc);
    if (x->pw) { QWidget *p = widget_of_hwnd(x->hwnd); if (p) x->pw->setParent(p); x->pw->setGeometry(x->rc); x->pw->show(); }
    return SHNS_OK;
}
static vb_i32 pv_SetRect(void *t, const void *prc)
{
    ShX *x = pv_x(t);
    if (!x) return SHNS_FAIL;
    x->rc = pv_rect(prc);
    if (x->pw) x->pw->setGeometry(x->rc);
    return SHNS_OK;
}
static void pv_colors(ShX *x)
{
    if (!x->pw) return;
    QPalette p = x->pw->palette();
    QColor bk(x->bk & 0xFF, (x->bk >> 8) & 0xFF, (x->bk >> 16) & 0xFF), fg(x->fg & 0xFF, (x->fg >> 8) & 0xFF, (x->fg >> 16) & 0xFF);
    p.setColor(QPalette::Base, bk); p.setColor(QPalette::Window, bk); p.setColor(QPalette::Text, fg); p.setColor(QPalette::WindowText, fg);
    x->pw->setPalette(p);
    x->pw->setAutoFillBackground(true);
    for (QWidget *c : x->pw->findChildren<QWidget *>()) c->setPalette(p);
}
static QWidget *pv_images(const QList<QImage> &imgs, QWidget *parent)
{
    QScrollArea *sa = new QScrollArea(parent);
    QWidget *in = new QWidget;
    QVBoxLayout *l = new QVBoxLayout(in);
    for (const QImage &im : imgs) {
        QLabel *lb = new QLabel;
        lb->setPixmap(QPixmap::fromImage(im));
        lb->setAlignment(Qt::AlignHCenter);
        l->addWidget(lb);
    }
    l->addStretch();
    sa->setWidget(in);
    sa->setWidgetResizable(true);
    sa->setAlignment(Qt::AlignHCenter);
    return sa;
}
/* the facts of a video or a sound (ffprobe): length, size of the picture, title, artist */
static QStringList pv_media_facts(const QString &f)
{
    QStringList out;
    if (QStandardPaths::findExecutable("ffprobe").isEmpty()) return out;
    QProcess p;
    p.start("ffprobe", { "-v", "quiet", "-print_format", "json", "-show_format", "-show_streams", f });
    if (!p.waitForStarted(3000) || !p.waitForFinished(8000)) { p.kill(); p.waitForFinished(300); return out; }
    QJsonObject o = QJsonDocument::fromJson(p.readAllStandardOutput()).object();
    QJsonObject fmt = o.value("format").toObject(), tags = fmt.value("tags").toObject();
    auto tag = [&](const char *k) { for (auto it = tags.begin(); it != tags.end(); ++it) if (!it.key().compare(k, Qt::CaseInsensitive)) return it.value().toString(); return QString(); };
    if (!tag("title").isEmpty()) out << "Title: " + tag("title");
    if (!tag("artist").isEmpty()) out << "Artist: " + tag("artist");
    if (!tag("album").isEmpty()) out << "Album: " + tag("album");
    double d = fmt.value("duration").toString().toDouble();
    if (d > 0) { int sec = (int)(d + 0.5); out << QString("Length: %1:%2:%3").arg(sec / 3600, 2, 10, QChar('0')).arg(sec / 60 % 60, 2, 10, QChar('0')).arg(sec % 60, 2, 10, QChar('0')); }
    for (const QJsonValue &v : o.value("streams").toArray()) {
        QJsonObject st = v.toObject();
        if (st.value("codec_type").toString() == "video" && st.value("width").toInt() > 0) { out << QString("Frame size: %1 x %2").arg(st.value("width").toInt()).arg(st.value("height").toInt()); break; }
    }
    int br = fmt.value("bit_rate").toString().toInt();
    if (br > 0) out << QString("Bit rate: %1 kbps").arg(br / 1000);
    return out;
}
static vb_i32 pv_DoPreview(void *t)
{
    ShX *x = pv_x(t);
    if (!x) return SHNS_FAIL;
    QWidget *parent = widget_of_hwnd(x->hwnd);
    if (!parent) return (vb_i32)0x80004005;
    delete x->pw.data();
    QString f = x->file;
    int k = shp_kind(f);
    QWidget *w = nullptr;
    int width = std::max(64, x->rc.width() - 24);
    switch (k) {
    case 1: case 2: case 3: {
        QFile in(f);
        if (!in.open(QIODevice::ReadOnly)) return (vb_i32)0x80070002;
        QByteArray b = in.read(1 << 20);
        QString text = QString::fromUtf8(b);
        if (k == 1) {
            QPlainTextEdit *e = new QPlainTextEdit(parent);
            e->setReadOnly(true);
            e->setPlainText(text);
            QMimeDatabase db;
            if (db.mimeTypeForFile(f).name() != "text/plain") e->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
            e->setLineWrapMode(QPlainTextEdit::NoWrap);
            w = e;
        } else {
            QTextBrowser *e = new QTextBrowser(parent);
            e->setOpenLinks(false);
            if (k == 2) e->setHtml(text); else e->setMarkdown(text);
            w = e;
        }
        break;
    }
    case 4: {                                   /* the first pages of a PDF (poppler's pdftoppm) */
        QTemporaryDir tmp;
        QProcess p;
        p.start("pdftoppm", { "-png", "-f", "1", "-l", "5", "-scale-to-x", QString::number(width), "-scale-to-y", "-1", f, tmp.path() + "/p" });
        if (!p.waitForStarted(3000) || !p.waitForFinished(20000)) { p.kill(); p.waitForFinished(300); return (vb_i32)0x80004005; }
        QList<QImage> imgs;
        QDir d(tmp.path());
        for (const QString &n : d.entryList({ "p*.png" }, QDir::Files, QDir::Name)) imgs << QImage(tmp.path() + "/" + n);
        if (imgs.isEmpty()) return (vb_i32)0x80004005;
        w = pv_images(imgs, parent);
        break;
    }
    case 5: {                                   /* a font: its name and samples, as the font previewer of Windows */
        int id = QFontDatabase::addApplicationFont(f);
        QStringList fams = id >= 0 ? QFontDatabase::applicationFontFamilies(id) : QStringList();
        if (fams.isEmpty()) return (vb_i32)0x80004005;
        QTextBrowser *e = new QTextBrowser(parent);
        QString h = QString("<p style='font-family:sans-serif'><b>%1</b></p>").arg(fams[0].toHtmlEscaped());
        h += QString("<p style=\"font-family:'%1'; font-size:14pt\">abcdefghijklmnopqrstuvwxyz<br>ABCDEFGHIJKLMNOPQRSTUVWXYZ<br>1234567890.:,;(\"*!?')</p>").arg(fams[0]);
        for (int s : { 12, 18, 24, 36, 48 })
            h += QString("<p style=\"font-family:'%1'; font-size:%2pt\">%2 The quick brown fox jumps over the lazy dog. 1234567890</p>").arg(fams[0]).arg(s);
        e->setHtml(h);
        w = e;
        break;
    }
    case 7: {                                   /* OpenDocument: the thumbnail it keeps (Thumbnails/thumbnail.png) */
        QProcess p;
        p.start("unzip", { "-p", f, "Thumbnails/thumbnail.png" });
        if (!p.waitForStarted(3000) || !p.waitForFinished(10000)) { p.kill(); p.waitForFinished(300); return (vb_i32)0x80004005; }
        QImage im = QImage::fromData(p.readAllStandardOutput());
        if (im.isNull()) return (vb_i32)0x80004005;
        w = pv_images({ im.scaledToWidth(std::min(width, im.width() * 2), Qt::SmoothTransformation) }, parent);
        break;
    }
    case 8: case 9: {                           /* a video: its frame; a sound: its icon; the facts and a Play button */
        QWidget *box = new QWidget(parent);
        QVBoxLayout *l = new QVBoxLayout(box);
        QImage im = k == 8 ? shth_get(f, std::min(512, std::max(128, width)), false) : QImage();
        QLabel *pic = new QLabel;
        if (!im.isNull()) pic->setPixmap(QPixmap::fromImage(im.width() > width ? im.scaledToWidth(width, Qt::SmoothTransformation) : im));
        else pic->setPixmap(shell_file_icon(f, false, true).pixmap(96, 96));
        pic->setAlignment(Qt::AlignHCenter);
        l->addWidget(pic);
        QLabel *facts = new QLabel(pv_media_facts(f).join("\n"));
        facts->setAlignment(Qt::AlignHCenter);
        facts->setWordWrap(true);
        l->addWidget(facts);
        QPushButton *play = new QPushButton(QIcon::fromTheme("media-playback-start"), "Play");
        QObject::connect(play, &QPushButton::clicked, [f] { shx_open({ f }); });
        l->addWidget(play, 0, Qt::AlignHCenter);
        l->addStretch();
        w = box;
        break;
    }
    default: {
        QImageReader r(f);
        QImage im = r.canRead() ? r.read() : shth_get(f, 512, false);
        if (im.isNull()) return (vb_i32)0x80004005;
        if (im.width() > width) im = im.scaledToWidth(width, Qt::SmoothTransformation);
        w = pv_images({ im }, parent);
    }
    }
    x->pw = w;
    w->setGeometry(x->rc);
    pv_colors(x);
    w->show();
    return SHNS_OK;
}
static vb_i32 pv_Unload(void *t) { ShX *x = pv_x(t); if (x) { delete x->pw.data(); x->pw = nullptr; } return SHNS_OK; }
static vb_i32 pv_SetFocus(void *t) { ShX *x = pv_x(t); if (x && x->pw) x->pw->setFocus(); return SHNS_OK; }
static vb_i32 pv_QueryFocus(void *t, vb_i32 *ph) { ShX *x = pv_x(t); if (ph) *ph = x && x->pw && x->pw->hasFocus() ? x->hwnd : 0; return SHNS_OK; }
static vb_i32 pv_TranslateAccelerator(void *t, const void *msg) { (void)t; (void)msg; return SHNS_FALSE; }
static void *const pv_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)pv_SetWindow, (void *)pv_SetRect, (void *)pv_DoPreview, (void *)pv_Unload, (void *)pv_SetFocus,
    (void *)pv_QueryFocus, (void *)pv_TranslateAccelerator,
};
static vb_i32 piwf_Initialize(void *t, vb_i64 psz, vb_i64 mode) { (void)mode; ShX *x = pv_x(t); if (!x) return SHNS_FAIL; x->file = shx_loc_of_win(shx_wstr(psz)); return QFileInfo(x->file).isFile() ? SHNS_OK : (vb_i32)0x80070002; }
static vb_i32 piwi_Initialize(void *t, void *item, vb_i64 mode)
{
    (void)mode;
    ShX *x = pv_x(t);
    QStringList l = shx_items_of(item);
    if (!x || l.isEmpty()) return SHNS_INVALIDARG;
    x->file = l[0];
    return SHNS_OK;
}
static vb_i32 piws_Initialize(void *t, void *strm, vb_i64 mode) { (void)t; (void)strm; (void)mode; return SHNS_NOTIMPL; }   /* (no IStream of the runtime: File / Item first) */
static void *const piwf_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)piwf_Initialize };
static void *const piwi_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)piwi_Initialize };
static void *const piws_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)piws_Initialize };
static vb_i32 pvv_SetBackgroundColor(void *t, vb_i64 c) { ShX *x = pv_x(t); if (x) { x->bk = (vb_u32)c; pv_colors(x); } return SHNS_OK; }
static vb_i32 pvv_SetFont(void *t, const void *lf) { (void)t; (void)lf; return SHNS_OK; }
static vb_i32 pvv_SetTextColor(void *t, vb_i64 c) { ShX *x = pv_x(t); if (x) { x->fg = (vb_u32)c; pv_colors(x); } return SHNS_OK; }
static void *const pvv_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)pvv_SetBackgroundColor, (void *)pvv_SetFont, (void *)pvv_SetTextColor };

/* AssocQueryString(A / W)(flags, str, pszAssoc, pszExtra, pszOut, pcchOut): ASSOCSTR_SHELLEXTENSION 16 with the IID of
   IPreviewHandler (the runtime's preview handler for the types it previews), FRIENDLYDOCNAME 3, FRIENDLYAPPNAME 4,
   EXECUTABLE 2, COMMAND 1, CONTENTTYPE 14, DEFAULTICON 15; HRESULT_FROM_WIN32(ERROR_NO_ASSOCIATION) for none */
static QString shp_ext_of(QString a)
{
    a = a.trimmed();
    if (a.startsWith('.')) return a;
    if (a.endsWith("file", Qt::CaseInsensitive) && a.size() > 4 && !a.contains('.')) return "." + a.left(a.size() - 4);   /* (txtfile) */
    QFileInfo fi(shx_loc_of_win(a));
    return fi.suffix().isEmpty() ? QString() : "." + fi.suffix();
}
static vb_i64 assocquery(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 6) return SHNS_INVALIDARG;
    vb_u32 str = (vb_u32)A(&a[1]);
    QString assoc = wide ? (a[2].kind == VBD_INT ? shx_wstr(A(&a[2])) : wstr_arg(&a[2])) : astr(&a[2]);
    QString extra = wide ? (a[3].kind == VBD_INT ? shx_wstr(A(&a[3])) : wstr_arg(&a[3])) : astr(&a[3]);
    QString ext = shp_ext_of(assoc), out;
    QMimeDatabase db;
    QMimeType mt = db.mimeTypeForFile("x" + ext, QMimeDatabase::MatchExtension);
    bool known = !ext.isEmpty() && !mt.isDefault();
    switch (str) {
    case 16:                                    /* ASSOCSTR_SHELLEXTENSION */
        if (!extra.compare("{8895b1c6-b41f-4c1c-a562-0d564250836f}", Qt::CaseInsensitive) && known && shp_kind(ext)) out = SHP_CLSID;
        break;
    case 3: if (known) out = mt.comment(); break;
    case 14: if (known) out = mt.name(); break;
    case 4: case 2: case 1: {
        if (!known) break;
        std::vector<ShApp> apps = shx_apps(mt.name());
        if (apps.empty()) break;
        out = str == 4 ? apps[0].name : str == 2 ? apps[0].file : "gio launch \"" + apps[0].file + "\" \"%1\"";
        break;
    }
    case 15: if (known) out = mt.iconName(); break;
    }
    if (out.isEmpty()) return (vb_i32)0x80070483;   /* HRESULT_FROM_WIN32(ERROR_NO_ASSOCIATION) */
    vb_i32 *pcch = (vb_i32 *)vb_dllarg_ptr(&a[5], 4);
    vb_i32 room = pcch ? *pcch : 0;
    bool hasbuf = A(&a[4]) != 0 || a[4].kind == VBD_STR || a[4].kind == VBD_PTR;
    if (pcch) *pcch = (vb_i32)out.size() + 1;
    if (!hasbuf) return 1;                      /* S_FALSE: the size */
    if (room < (vb_i32)out.size() + 1) return SHNS_POINTER;
    if (wide) { vb_wchar *w = a[4].kind == VBD_INT ? (vb_wchar *)vb_ptr_try(A(&a[4]), room * 2) : (vb_wchar *)vb_dllarg_ptr(&a[4], room * 2); if (w) wstr_put(w, room, out); }
    else put_astr(&a[4], room, out);
    return SHNS_OK;
}
static vb_i64 s_AssocQueryStringA(vb_i32 argc, vb_dllarg *a) { return assocquery(argc, a, false); }
static vb_i64 s_AssocQueryStringW(vb_i32 argc, vb_dllarg *a) { return assocquery(argc, a, true); }
/* PathCompactPath(A / W)(hdc, lpszPath, dx): the path shortened with "..." to dx pixels (the font of the DC: the
   default one here) */
static vb_i64 pathcompact(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 3) return 0;
    QString p = wide ? (a[1].kind == VBD_INT ? shx_wstr(A(&a[1])) : wstr_arg(&a[1])) : astr(&a[1]);
    int dx = (int)A(&a[2]);
    QFontMetrics fm(QApplication::font());
    if (fm.horizontalAdvance(p) <= dx) return 1;
    QString f = p.section('\\', -1), d = p.left(p.size() - f.size());
    QString r;
    for (int k = d.size(); k >= 0; k--) { r = d.left(k) + "...\\" + f; if (k == 0 || fm.horizontalAdvance(r) <= dx) break; }
    if (fm.horizontalAdvance(r) > dx) r = "..." + f.right(std::max(1, (int)f.size() - 1));
    if (wide) {
        vb_wchar *w = a[1].kind == VBD_INT ? (vb_wchar *)vb_ptr_try(A(&a[1]), 520) : (vb_wchar *)vb_dllarg_ptr(&a[1], 520);
        if (w) wstr_put(w, 260, r);
    } else put_astr(&a[1], 260, r);
    return 1;
}
static vb_i64 s_PathCompactPathA(vb_i32 argc, vb_dllarg *a) { return pathcompact(argc, a, false); }
static vb_i64 s_PathCompactPathW(vb_i32 argc, vb_dllarg *a) { return pathcompact(argc, a, true); }
/* StrFormatByteSize(W / A / 64A)(qdw, pszBuf, cchBuf): "1.02 KB" as Explorer (3 digits); StrFormatKBSize(W / A): "12 KB"
   - the buffer's pointer (A(): a String ByVal or a number) */
static vb_i64 strfmt(vb_i32 argc, vb_dllarg *a, bool wide, bool kb)
{
    if (argc < 3) return 0;
    vb_i64 z = a[0].kind == VBD_DBL ? (vb_i64)a[0].d : a[0].i;
    QString t;
    if (kb) { qint64 k = (z + 1023) / 1024; t = QLocale(QLocale::English).toString(k) + " KB"; }
    else t = shps_size_text(z);
    vb_i64 buf = a[1].kind == VBD_INT ? a[1].i : 0, cch = A(&a[2]);
    if (a[1].kind == VBD_STR || a[1].kind == VBD_PTR) {
        if (void *p = vb_dllarg_ptr(&a[1], (vb_i32)(wide ? cch * 2 : cch))) {
            if (wide) wstr_put((vb_wchar *)p, (int)cch, t);
            else { QByteArray b = t.toLatin1(); int k = std::min((int)b.size(), (int)cch - 1); if (k >= 0) { memcpy(p, b.constData(), (size_t)k); ((char *)p)[k] = 0; } }
        }
        return buf;
    }
    if (wide) shx_wput(buf, cch, t); else shx_aput(buf, cch, t);
    return buf;
}
static vb_i64 s_StrFormatByteSizeW(vb_i32 argc, vb_dllarg *a) { return strfmt(argc, a, true, false); }
static vb_i64 s_StrFormatByteSizeA(vb_i32 argc, vb_dllarg *a) { return strfmt(argc, a, false, false); }
static vb_i64 s_StrFormatKBSizeW(vb_i32 argc, vb_dllarg *a) { return strfmt(argc, a, true, true); }
static vb_i64 s_StrFormatKBSizeA(vb_i32 argc, vb_dllarg *a) { return strfmt(argc, a, false, true); }
/* AssocGetPerceivedType(pszExt, ptype, pflag, ppszType): the kind of a type (PERCEIVED_TYPE_: TEXT 1, IMAGE 2, AUDIO 3,
   VIDEO 4, COMPRESSED 5, DOCUMENT 6, SYSTEM 7, APPLICATION 8; UNSPECIFIED -2) from its MIME type */
static vb_i64 s_AssocGetPerceivedType(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return SHNS_INVALIDARG;
    QString ext = a[0].kind == VBD_INT ? shx_wstr(A(&a[0])) : a[0].kind == VBD_STR ? astr(&a[0]) : wstr_arg(&a[0]);
    QMimeDatabase db;
    QMimeType m = db.mimeTypeForFile("x" + (ext.startsWith('.') ? ext : "." + ext), QMimeDatabase::MatchExtension);
    QString n = m.name();
    int t = -2; QString name;
    if (m.isDefault()) t = -2;
    else if (n.startsWith("image/")) { t = 2; name = "image"; }
    else if (n.startsWith("audio/")) { t = 3; name = "audio"; }
    else if (n.startsWith("video/")) { t = 4; name = "video"; }
    else if (n.contains("zip") || n.contains("compressed") || n.contains("x-tar") || n.contains("x-7z") || n.contains("x-rar")) { t = 5; name = "compressed"; }
    else if (n.contains("executable") || n.contains("x-ms-dos") || n == "application/x-msi") { t = 8; name = "application"; }
    else if (n.contains("pdf") || n.contains("opendocument") || n.contains("msword") || n.contains("officedocument") || n.contains("rtf")) { t = 6; name = "document"; }
    else if (m.inherits("text/plain")) { t = 1; name = "text"; }
    else if (n.contains("font")) { t = 7; name = "system"; }
    vb_i32 *pt = (vb_i32 *)vb_dllarg_ptr(&a[1], 4), *pf = (vb_i32 *)vb_dllarg_ptr(&a[2], 4);
    if (pt) *pt = t;
    if (pf) *pf = t == 2 ? 0x4 | 0x10 : t > 0 ? 0x4 : 0;   /* HARDCODED, GDIPLUS */
    if (argc > 3) if (vb_i32 *pp = (vb_i32 *)vb_dllarg_ptr(&a[3], 4)) *pp = name.isEmpty() ? 0 : shns_bstr(name);
    return t == -2 ? (vb_i32)0x80070483 : SHNS_OK;
}
static vb_apiext shellsrch_first(const char *lib, const char *name)
{
    if (!strcmp(lib, "shlwapi") && !strcmp(name, "AssocGetPerceivedType")) { ensure_app(); return s_AssocGetPerceivedType; }
    if (!strcmp(lib, "shlwapi") && (!strcmp(name, "PathCompactPathA") || !strcmp(name, "PathCompactPath"))) { ensure_app(); return s_PathCompactPathA; }
    if (!strcmp(lib, "shlwapi") && !strcmp(name, "PathCompactPathW")) { ensure_app(); return s_PathCompactPathW; }
    if (!strcmp(lib, "shlwapi") && !strcmp(name, "StrFormatByteSizeW")) return s_StrFormatByteSizeW;
    if (!strcmp(lib, "shlwapi") && (!strcmp(name, "StrFormatByteSizeA") || !strcmp(name, "StrFormatByteSize64A") || !strcmp(name, "StrFormatByteSize"))) return s_StrFormatByteSizeA;
    if (!strcmp(lib, "shlwapi") && !strcmp(name, "StrFormatKBSizeW")) return s_StrFormatKBSizeW;
    if (!strcmp(lib, "shlwapi") && (!strcmp(name, "StrFormatKBSizeA") || !strcmp(name, "StrFormatKBSize"))) return s_StrFormatKBSizeA;
    if (!strcmp(lib, "shlwapi") && (!strcmp(name, "AssocQueryStringA") || !strcmp(name, "AssocQueryString"))) { ensure_app(); return s_AssocQueryStringA; }
    if (!strcmp(lib, "shlwapi") && !strcmp(name, "AssocQueryStringW")) { ensure_app(); return s_AssocQueryStringW; }
    return nullptr;
}

/* IPropertyStoreCapabilities of a store: IsPropertyWritable(key) - S_FALSE (the stores here are read-only) */
static vb_i32 psc_IsPropertyWritable(void *t, const void *key) { (void)t; (void)key; return SHNS_FALSE; }
static void *const psc_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)psc_IsPropertyWritable };
/* ---------------------------------------------------------------- the interfaces of the kinds of shellops.inc and
   of this file: the vtable of each IID (slot: which interface pointer of the object) */
#define SHX_N(v) (sizeof v / sizeof v[0])
static const ShIfDef shx_ifs[] = {
    { SHNS_ARRAY, "{B63EA76D-1F85-456F-A19C-48159EFA858B}", 0, sia_vtbl, SHX_N(sia_vtbl) },
    { SHNS_ARRAY, "{92CA9DCD-5622-4BBA-A805-5E9F541BD8C9}", 2, soa_vtbl, SHX_N(soa_vtbl) },   /* IObjectArray */
    { SHNS_ARRAY, "{5632B1A4-E38A-400A-928A-D4CD63230295}", 3, soc_vtbl, SHX_N(soc_vtbl) },   /* IObjectCollection */
    { SHNS_CTX, "{000214E4-0000-0000-C000-000000000046}", 0, ctx_vtbl, 6 },
    { SHNS_CTX, "{000214F4-0000-0000-C000-000000000046}", 0, ctx_vtbl, 7 },
    { SHNS_CTX, "{BCFCE0A0-EC17-11D0-8D10-00A0C90F2719}", 0, ctx_vtbl, SHX_N(ctx_vtbl) },
    { SHNS_DOBJ, "{0000010E-0000-0000-C000-000000000046}", 0, dobj_vtbl, SHX_N(dobj_vtbl) },
    { SHNS_EFMT, "{00000103-0000-0000-C000-000000000046}", 0, efmt_vtbl, SHX_N(efmt_vtbl) },
    { SHNS_FOP, "{947AAB5F-0A5C-4C13-B4D6-4BF7836FC9F8}", 0, fop_vtbl, SHX_N(fop_vtbl) },
    { SHNS_XICON, "{000214FA-0000-0000-C000-000000000046}", 0, xicw_vtbl, SHX_N(xicw_vtbl) },
    { SHNS_XICON, "{000214EB-0000-0000-C000-000000000046}", 2, xica_vtbl, SHX_N(xica_vtbl) },
    { SHNS_DTGT, "{00000122-0000-0000-C000-000000000046}", 0, dtg_vtbl, SHX_N(dtg_vtbl) },
    { SHNS_STORE, "{C8E2D566-186E-4D49-BF41-6909EAD56ACC}", 2, psc_vtbl, SHX_N(psc_vtbl) },   /* IPropertyStoreCapabilities */
    { SHNS_VIEW, "{000214E3-0000-0000-C000-000000000046}", 0, sv_vtbl, SHX_N(sv_vtbl) },
    { SHNS_VIEW, "{CDE725B0-CCC9-4519-917E-325D72FAB4CE}", 2, fv_vtbl, SHX_N(fv_vtbl) },
    { SHNS_VIEW, "{D8EC27BB-3F3B-4042-B10A-4ACFD924D453}", 3, cm_vtbl, SHX_N(cm_vtbl) },
    { SHNS_LIB, "{11A66EFA-382E-451A-9234-1E0E12EF3085}", 0, lib_vtbl, SHX_N(lib_vtbl) },
    { SHNS_TCACHE, "{F676C15D-596A-4CE2-8234-33996F445DB1}", 0, tc_vtbl, SHX_N(tc_vtbl) },
    { SHNS_SBMP, "{091162A4-BC96-411F-AAE8-C5122CD03363}", 0, sb_vtbl, SHX_N(sb_vtbl) },
    { SHNS_CONDF, "{71D222E1-432F-429E-8C13-B6DAFDE5077A}", 0, cf_vtbl, SHX_N(cf_vtbl) },
    { SHNS_CONDF, "{A5EFE073-B16F-474F-9F3E-9F8B497A3E08}", 0, cf_vtbl, 7 },
    { SHNS_COND, "{0FC988D4-C935-4B97-A973-46282EA175C8}", 0, cond_vtbl, 15 },
    { SHNS_COND, "{0DB8851D-2E5B-47EB-9208-D28C325A01D7}", 0, cond_vtbl, SHX_N(cond_vtbl) },
    { SHNS_SRCHF, "{A0FFBC28-5482-4366-BE27-3E81E78E06C2}", 0, sff_vtbl, SHX_N(sff_vtbl) },
    { SHNS_QPM, "{A879E3C4-AF77-44FB-8F37-EBD1487CF920}", 0, qpm_vtbl, SHX_N(qpm_vtbl) },
    { SHNS_QP, "{2EBDEE67-3505-43F8-9946-EA44ABC8E5B0}", 0, qp_vtbl, SHX_N(qp_vtbl) },
    { SHNS_QSOL, "{D6EBC66B-8921-4193-AFDD-A1789FB7FF57}", 0, qs_vtbl, SHX_N(qs_vtbl) },
    { SHNS_PREVIEW, "{8895B1C6-B41F-4C1C-A562-0D564250836F}", 0, pv_vtbl, SHX_N(pv_vtbl) },
    { SHNS_PREVIEW, "{B7D14566-0509-4CCE-A71F-0A554233BD9B}", 2, piwf_vtbl, SHX_N(piwf_vtbl) },
    { SHNS_PREVIEW, "{7F73BE3F-FB79-493C-A6C7-7EE14E245841}", 3, piwi_vtbl, SHX_N(piwi_vtbl) },
    { SHNS_PREVIEW, "{B824B49D-22AC-4161-AC8A-9916E8FA3F7F}", 4, piws_vtbl, SHX_N(piws_vtbl) },
    { SHNS_PREVIEW, "{196BF9A5-B346-4EF0-AA1E-5DCDB76768B1}", 5, pvv_vtbl, SHX_N(pvv_vtbl) },
};
static bool shx_newkind(int kind) { return kind >= SHNS_ARRAY && kind < SHNS_KINDS; }
static int shx_nslots_x(void *const *vt)
{
    size_t n = 0;
    for (auto &d : shx_ifs) if (d.vtbl == vt && d.nslots > n) n = d.nslots;
    return n ? (int)n : -1;
}
static const ShIfDef *shx_ifdef(int kind, const char *iid)
{
    if (!iid) return nullptr;
    for (auto &d : shx_ifs) if (d.kind == kind && !strcasecmp(d.iid, iid)) return &d;
    return nullptr;
}
static const ShIfDef *shx_ifdef_bin(int kind, const void *iid)
{
    if (!iid) return nullptr;
    for (auto &d : shx_ifs) if (d.kind == kind && shns_guid(iid, d.iid)) return &d;
    return nullptr;
}
static bool shx_strict(int kind) { return shx_newkind(kind); }
static void *shx_ptr(ShNs *s, int slot)
{
    if (slot == 1) return &s->img;
    if (slot >= 2 && slot < 6 && s->more[slot - 2].vtbl) return &s->more[slot - 2];
    return &s->itf;
}
static void *const *shx_vtbl(int kind)
{
    if (!shx_newkind(kind)) return nullptr;
    for (auto &d : shx_ifs) if (d.kind == kind && d.slot == 0) return d.vtbl;
    return nullptr;
}
static void shx_init(ShNs *s)
{
    if (shx_newkind(s->kind)) s->x = new ShX;
    for (auto &d : shx_ifs)
        if (d.kind == s->kind && d.slot >= 2 && d.slot < 6) {
            s->more[d.slot - 2].vtbl = d.vtbl;
            s->more[d.slot - 2].self = s;
            shns_live.insert(&s->more[d.slot - 2]);
        }
}
static void shx_free(ShNs *s)
{
    if (!s->x) return;
    if (s->x->pw) delete s->x->pw.data();
    delete s->x;
    s->x = nullptr;
}
/* the members by name: QueryInterface (IUnknown of oleexp: an IID record, the object variable) for every kind; the
   String parameters early binding leaves to the names (IInitializeWithFile.Initialize sFile) */
static bool shx_member(ShNs *s, const std::string &n, vb_i32 argc, vbvar *argv, vbvar *ret)
{
    if (n == "queryinterface" && argc >= 2 && argv[0].vt == VT_RECORD && argv[0].u.rec) {
        const void *iid = vb_rec_data(argv[0].u.rec);
        void *p = nullptr;
        vb_i32 hr = shns_qi(&s->itf, iid, &p);
        vb_vset(&argv[1], vb_v_obj(hr == SHNS_OK ? (vbobj)s : nullptr));
        if (hr == SHNS_OK) vb_orelease((vbobj)s);   /* (the reference of the pointer: the variable has its own) */
        *ret = vb_v_l(hr);
        return true;
    }
    if (!s->x) return false;
    if (s->kind == SHNS_PREVIEW && n == "initialize" && argc >= 1) {
        if (argv[0].vt == VT_BSTR) { s->x->file = shx_loc_of_win(qs(argv[0].u.s)); *ret = vb_v_l(QFileInfo(s->x->file).isFile() ? SHNS_OK : (vb_i32)0x80070002); return true; }
        if (argv[0].vt == VT_DISPATCH) { QStringList l = shx_items_obj(argv[0].u.o); if (!l.isEmpty()) s->x->file = l[0]; *ret = vb_v_l(l.isEmpty() ? SHNS_INVALIDARG : SHNS_OK); return true; }
    }
    return false;
}
/* the classes of New / CoCreateInstance (shellimg.inc shell_com_class) */
static const vb_class *shx_com_class(const char *clsid)
{
    static const struct { const char *c; int kind; } t[] = {
        { "{3AD05575-8857-4850-9277-11B85BDB8E09}", SHNS_FOP }, { "{D9B3211D-E57F-4426-AAEF-30A806ADD397}", SHNS_LIB },
        { "{E03E85B0-7BE3-4000-BA98-6C13DE9FA486}", SHNS_CONDF }, { "{14010E02-BBBD-41F0-88E3-EDA371216584}", SHNS_SRCHF },
        { "{5088B39A-29B4-4D9D-8245-4EE289222F66}", SHNS_QPM }, { SHP_CLSID, SHNS_PREVIEW },
        { "{50EF4544-AC9F-4A8E-B21B-8A26180DB13F}", SHNS_TCACHE },   /* LocalThumbnailCache */
    };
    for (auto &e : t) if (clsid && !strcasecmp(clsid, e.c)) return shns_cls(e.kind);
    return nullptr;
}
#endif
