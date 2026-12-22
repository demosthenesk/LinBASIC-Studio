/* shellops.inc - the operations of the shell written again for Linux (Phase 20.20; after shellns.inc): the item
 * arrays (IShellItemArray, SHCreateShellItemArray*), the data objects of the shell (IDataObject with CF_HDROP,
 * "Shell IDList Array", "Preferred DropEffect", the clipboard of the desktop: text/uri-list and
 * x-special/gnome-copied-files), the context menus of files and folders (IContextMenu / 2 / 3: Open, Open with the
 * applications of the desktop, Cut, Copy, Paste, Create shortcut, Delete, Rename, Properties), the file operations
 * (SHFileOperation, IFileOperation: copy, move, delete to the desktop's Trash or for good, rename, new items, with
 * Windows' questions and progress), the Properties window of files, IExtractIcon, the drop targets of folders, and
 * the drag and drop between programs (RegisterDragDrop with the program's IDropTarget, DoDragDrop / SHDoDragDrop
 * through Qt's drag and drop - XDND - with the file managers and other programs).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <QDrag>
#include <QDesktopServices>
#include <QDirIterator>
#include <QProgressDialog>
#include <QStorageInfo>
#include <QTabWidget>
#include <QFormLayout>
#include <QFileSystemWatcher>

static vb_apiext shellsrch_first(const char *lib, const char *name);   /* (shellsrch.inc) */
static int shx_nslots_x(void *const *vt);

/* the data of the objects of shellops.inc / shellsrch.inc */
struct ShCond {                                 /* a condition of a search (shellsrch.inc) */
    int type = 0;                               /* 0 a leaf, 1 AND, 2 OR, 3 NOT, 4 true, 5 false */
    QString prop;                               /* (a leaf) the canonical name of its property */
    int cop = 0;                                /* CONDITION_OPERATION */
    QVariant val;
    std::vector<ShCond> subs;
};
struct ShFileOp { int type; QStringList src; QString dest, name; vb_u32 attr; };   /* 1 move 2 copy 3 delete 4 rename 5 new */
struct ShX {
    QStringList items;                          /* an array, a menu, a data object: the places; a library: its folders */
    /* IContextMenu */
    vb_u32 idfirst = 0;
    std::vector<QString> verbs;                 /* by offset ("" for a separator / a submenu) */
    std::vector<QString> helps;
    QString target;                             /* the folder of Paste / a background menu */
    /* IDataObject */
    std::map<vb_u32, QByteArray> fmts;          /* what SetData gave: the bytes of its HGLOBAL */
    /* IEnumFORMATETC */
    std::vector<vb_u16> cfs;
    size_t pos = 0;
    /* FileOperation */
    std::vector<ShFileOp> ops;
    vb_u32 flags = 0x40;                        /* FOF_ALLOWUNDO */
    vb_i32 owner = 0;
    bool aborted = false;
    QString progress;
    /* ShellLibrary, SearchFolderItemFactory, conditions, the preview, the query parser (shellsrch.inc) */
    QString name, file;
    QStringList scope;
    ShCond cond;
    bool hascond = false;
    int lib = -1;
    QPointer<QWidget> pw;
    vb_i32 hwnd = 0;
    QRect rc;
    vb_u32 bk = 0xFFFFFF, fg = 0;
};
static bool shx_has(ShNs *s) { return s && s->x; }
/* a string of the program's memory: a number (StrPtr, a field of a Type) or a pointer of this process (a BSTR the
   *vtbl call made of a String) */
static QString shx_wstr(vb_i64 p)
{
    if (!p) return QString();
    const vb_wchar *w = (const vb_wchar *)vb_ptr_try(p, 2);
    if (!w && (vb_u64)p > 0xFFFFFFFFull) w = (const vb_wchar *)(intptr_t)p;
    if (!w) return QString();
    int n = 0; while (w[n] && n < 32768) n++;
    return QString::fromUtf16((const char16_t *)w, n);
}
static void shx_wput(vb_i64 p, vb_i64 cch, const QString &s)
{
    if (!p || cch <= 0) return;
    vb_wchar *w = (vb_wchar *)vb_ptr_try(p, (vb_i32)(cch * 2));
    if (w) wstr_put(w, (int)cch, s);
}
static void shx_aput(vb_i64 p, vb_i64 cch, const QString &s)
{
    if (!p || cch <= 0) return;
    char *c = (char *)vb_ptr_try(p, (vb_i32)cch);
    if (!c) return;
    vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(s), &an);
    int k = std::min(an, (int)cch - 1); memcpy(c, t, (size_t)k); c[k] = 0;
    vb_release(mk);
}
/* the places of an object of the program's: an item, an array, a data object of these (others: none) */
static QStringList shx_items_of(void *p)
{
    vbobj o = shns_object(p);
    ShNs *s = o ? (ShNs *)o : nullptr;
    if (!s) return QStringList();
    if (s->x && (s->kind == SHNS_ARRAY || s->kind == SHNS_DOBJ || s->kind == SHNS_CTX)) return s->x->items;
    if (s->kind == SHNS_ITEM || s->kind == SHNS_FOLDER || s->kind == SHNS_KF) {
        if (shns_is_path(s)) return QStringList{ *s->path };
        return QStringList{ s->prn < 0 ? QString("::printers") : "::printers/" + shns_name(s->prn) };
    }
    return QStringList();
}
static QStringList shx_items_obj(vbobj o) { o = vb_oid(o); return o && shns_ours(o) ? shx_items_of(&((ShNs *)o)->itf) : QStringList(); }
static const ShIfDef *shx_ifdef_bin(int kind, const void *iid);
static vb_i32 shx_give(int kind, const QStringList &items, void **pp, int slot = 0);
/* an object of a kind for the interface the program asked (riid) */
static vb_i32 shx_give_riid(int kind, const QStringList &items, const void *riid, void **pp)
{
    const ShIfDef *d = riid ? shx_ifdef_bin(kind, riid) : nullptr;
    return shx_give(kind, items, pp, d ? d->slot : 0);
}
static vb_i32 shx_give(int kind, const QStringList &items, void **pp, int slot)
{
    if (!pp) return SHNS_POINTER;
    vbobj o = vb_onew(shns_cls(kind));
    if (!o) return (vb_i32)0x8007000E;
    ShNs *s = (ShNs *)o;
    if (s->x) s->x->items = items;
    vb_oaddref(o);
    *pp = shx_ptr(s, slot);
    return SHNS_OK;
}
/* a place's path of Windows (C:\x for /x) */
static QString shx_win(const QString &loc) { return loc.startsWith('/') ? shns_winpath(loc) : shns_winpath(loc); }
/* a Windows path (C:\x, x relative to a folder) as a place */
static QString shx_loc_of_win(QString p)
{
    p = p.trimmed();
    if (p.isEmpty()) return QString();
    if (p.startsWith("::")) return shns_from_parsing(p);
    p.replace('\\', '/');
    if (p.size() >= 2 && p[1] == ':' && p[0].isLetter()) p = p.mid(2);
    if (p.startsWith("file://")) p = QUrl(p).toLocalFile();
    if (p.isEmpty()) p = "/";
    return QDir::cleanPath(p);
}

/* ---------------------------------------------------------------- IShellItemArray: BindToHandler, GetPropertyStore,
   GetPropertyDescriptionList, GetAttributes, GetCount, GetItemAt, EnumItems */
static vb_i32 sia_BindToHandler(void *t, vb_i64 pbc, const void *bhid, const void *riid, void **pp)
{
    (void)pbc; (void)bhid;
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    return shx_ui_object(s->x->items, riid, pp);
}
static vb_i32 sia_GetAttributes(void *t, vb_i64 how, vb_i64 mask, vb_u32 *out)
{
    ShNs *s = shns_of(t);
    if (!out) return SHNS_POINTER;
    *out = 0;
    if (!shx_has(s) || s->x->items.isEmpty()) return SHNS_FALSE;
    vb_u32 a = 0xFFFFFFFFu, o = 0;
    for (const QString &l : s->x->items) { vb_u32 k = shns_attrs(l); a &= k; o |= k; }
    vb_u32 r = ((how & 3) == 2 ? o : a) & (vb_u32)mask;   /* SIATTRIBFLAGS_OR 2, else AND */
    *out = r;
    return r == (vb_u32)mask ? SHNS_OK : SHNS_FALSE;
}
static vb_i32 sia_GetCount(void *t, vb_u32 *n)
{
    ShNs *s = shns_of(t);
    if (n) *n = shx_has(s) ? (vb_u32)s->x->items.size() : 0;
    return SHNS_OK;
}
static vb_i32 sia_GetItemAt(void *t, vb_i64 i, void **pp)
{
    ShNs *s = shns_of(t);
    if (!shx_has(s) || i < 0 || i >= s->x->items.size()) { if (pp) *pp = nullptr; return SHNS_INVALIDARG; }
    return shns_give_loc(SHNS_ITEM, s->x->items[(int)i], pp);
}
static vb_i32 sia_EnumItems(void *t, void **pp)
{
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    vb_i32 hr = shns_give_loc(SHNS_ENUM, "::desktop", pp);
    if (!hr) { ShNs *e = shns_of(*pp); e->list = new QStringList(s->x->items); }
    return hr;
}
static vb_i32 sia_GetPropertyStore(void *t, vb_i64 flags, const void *riid, void **pp)
{
    (void)flags; (void)riid;
    ShNs *s = shns_of(t);
    if (!shx_has(s) || s->x->items.isEmpty()) return SHNS_FAIL;
    return shns_give_loc(SHNS_STORE, s->x->items[0], pp);
}
/* IObjectArray / IObjectCollection of an array (the folders of a library: GetFolders(IID_IObjectCollection), then
   AddObject - fafalone's ucShellBrowse's scope of a search): GetCount, GetAt, AddObject, AddFromArray, RemoveObjectAt, Clear */
static vb_i32 soa_GetAt(void *t, vb_i64 i, const void *riid, void **pp) { (void)riid; return sia_GetItemAt(t, i, pp); }
static vb_i32 soc_AddObject(void *t, vb_i64 punk)
{
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    QStringList l;
    if ((vb_u64)punk > 0xFFFFFFFFull) l = shx_items_of((void *)(intptr_t)punk);
    else if (vbobj o = punk ? (vbobj)vb_ptr_try(punk, 1) : nullptr) l = shx_items_obj(o);
    if (l.isEmpty()) return SHNS_INVALIDARG;
    s->x->items << l;
    return SHNS_OK;
}
static vb_i32 soc_AddFromArray(void *t, void *src) { ShNs *s = shns_of(t); if (shx_has(s)) s->x->items << shx_items_of(src); return SHNS_OK; }
static vb_i32 soc_RemoveObjectAt(void *t, vb_i64 i) { ShNs *s = shns_of(t); if (!shx_has(s) || i < 0 || i >= s->x->items.size()) return SHNS_INVALIDARG; s->x->items.removeAt((int)i); return SHNS_OK; }
static vb_i32 soc_Clear(void *t) { ShNs *s = shns_of(t); if (shx_has(s)) s->x->items.clear(); return SHNS_OK; }
static vb_i32 sia_GetCount(void *t, vb_u32 *n);
static void *const soa_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)sia_GetCount, (void *)soa_GetAt };
static void *const soc_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)sia_GetCount, (void *)soa_GetAt,
    (void *)soc_AddObject, (void *)soc_AddFromArray, (void *)soc_RemoveObjectAt, (void *)soc_Clear,
};
static void *const sia_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)sia_BindToHandler, (void *)sia_GetPropertyStore, (void *)shns_notimpl /* GetPropertyDescriptionList */,
    (void *)sia_GetAttributes, (void *)sia_GetCount, (void *)sia_GetItemAt, (void *)sia_EnumItems,
};

/* ---------------------------------------------------------------- the data objects of the shell
 * FORMATETC (32-bit): cfFormat (2) + 2, ptd, dwAspect, lindex, tymed (20 bytes); STGMEDIUM: tymed, hGlobal,
 * pUnkForRelease (12). CF_HDROP: a DROPFILES (pFiles 20, pt, fNC, fWide 1) and the paths of Windows, Unicode, each
 * ended with a 0 and one more 0 at the end */
static vb_u32 shx_cf(const char *name) { return (vb_u32)vb_cf_register(name); }
static QByteArray shx_dropfiles(const QStringList &items)
{
    QByteArray b(20, 0);
    vb_u32 off = 20, wide = 1; memcpy(b.data(), &off, 4); memcpy(b.data() + 16, &wide, 4);
    for (const QString &l : items) {
        QString w = shx_win(l);
        b.append((const char *)w.utf16(), (int)w.size() * 2);
        b.append(2, 0);
    }
    b.append(2, 0);
    return b;
}
static QStringList shx_dropfiles_in(const unsigned char *p, vb_i32 n)
{
    QStringList r;
    if (!p || n < 20) return r;
    vb_u32 off, wide; memcpy(&off, p, 4); memcpy(&wide, p + 16, 4);
    if (off >= (vb_u32)n) return r;
    if (wide) {
        const vb_wchar *w = (const vb_wchar *)(p + off);
        int max = (n - (int)off) / 2, i = 0;
        while (i < max && w[i]) {
            int k = i; while (k < max && w[k]) k++;
            r << shx_loc_of_win(QString::fromUtf16((const char16_t *)(w + i), k - i));
            i = k + 1;
        }
    } else {
        const char *c = (const char *)(p + off);
        int max = n - (int)off, i = 0;
        while (i < max && c[i]) {
            int k = i; while (k < max && c[k]) k++;
            r << shx_loc_of_win(QString::fromLocal8Bit(c + i, k - i));
            i = k + 1;
        }
    }
    return r;
}
static bool shx_dobj_has(ShNs *s, vb_u32 cf)
{
    if (!shx_has(s)) return false;
    if (s->x->fmts.count(cf)) return true;
    if (s->x->items.isEmpty()) return false;
    bool fs = false;
    for (const QString &l : s->x->items) if (l.startsWith('/')) fs = true;
    if (cf == 15 && fs) return true;            /* CF_HDROP: places of the file system */
    if (cf == shx_cf("Shell IDList Array")) return true;
    if (cf == shx_cf("PrinterFriendlyName")) {  /* (CFSTR_PRINTERGROUP: printers - wqweto's PrintersCombo) */
        for (const QString &l : s->x->items) if (!l.startsWith("::printers/")) return false;
        return true;
    }
    if (fs && (cf == shx_cf("FileNameW") || cf == shx_cf("FileName"))) return true;
    if (cf == 13 || cf == 1) return fs;         /* CF_UNICODETEXT, CF_TEXT: the paths */
    return false;
}
/* the bytes of a format: CF_HDROP, "Shell IDList Array" (CIDA: the count, the offsets, the item lists of the
   runtime - its numbers), "FileNameW", the text */
static QByteArray shx_dobj_bytes(ShNs *s, vb_u32 cf)
{
    auto it = s->x->fmts.find(cf);
    if (it != s->x->fmts.end()) return it->second;
    const QStringList &items = s->x->items;
    if (cf == 15) return shx_dropfiles(items);
    if (cf == shx_cf("PrinterFriendlyName")) {  /* a DROPFILES (fWide) of the printers' names */
        QByteArray b(20, 0);
        vb_u32 off = 20, wide = 1; memcpy(b.data(), &off, 4); memcpy(b.data() + 16, &wide, 4);
        for (const QString &l : items) {
            QString w = l.mid(11);
            b.append((const char *)w.utf16(), (int)w.size() * 2);
            b.append(2, 0);
        }
        b.append(2, 0);
        return b;
    }
    if (cf == shx_cf("Shell IDList Array")) {
        /* CIDA: cidl, aoffset[cidl + 1] (the parent first), then the item lists: here each a 4-byte number of the
           runtime's item lists after a 2-byte size, as the program only gives them back to the shell */
        int n = items.size();
        QByteArray b(4 + 4 * (n + 1), 0);
        vb_u32 c = (vb_u32)n; memcpy(b.data(), &c, 4);
        auto add = [&](int k, const QString &loc) {
            vb_u32 off = (vb_u32)b.size(); memcpy(b.data() + 4 + 4 * k, &off, 4);
            QByteArray u = loc.toUtf8();
            vb_u16 cb = (vb_u16)(u.size() + 2); b.append((const char *)&cb, 2); b.append(u); b.append(4, 0);
        };
        add(0, n ? shns_parent(items[0]) : QString());
        for (int k = 0; k < n; k++) add(k + 1, items[k]);
        return b;
    }
    QStringList w;
    for (const QString &l : items) w << shx_win(l);
    if (cf == shx_cf("FileNameW") || cf == 13) { QString t = cf == 13 ? w.join("\r\n") : (w.isEmpty() ? QString() : w[0]); QByteArray b((const char *)t.utf16(), (int)t.size() * 2); b.append(2, 0); return b; }
    if (cf == shx_cf("FileName") || cf == 1) { QByteArray b = (cf == 1 ? w.join("\r\n") : (w.isEmpty() ? QString() : w[0])).toLocal8Bit(); b.append('\0'); return b; }
    return QByteArray();
}
static vb_i32 dobj_GetData(void *t, const unsigned char *fe, unsigned char *stg)
{
    ShNs *s = shns_of(t);
    if (!fe || !stg) return SHNS_POINTER;
    memset(stg, 0, 12);
    vb_u16 cf; memcpy(&cf, fe, 2);
    vb_u32 tymed; memcpy(&tymed, fe + 16, 4);
    if (!shx_dobj_has(s, cf)) return (vb_i32)0x80040064;   /* DV_E_FORMATETC */
    if (!(tymed & 1)) return (vb_i32)0x80040069;           /* DV_E_TYMED: an HGLOBAL only */
    QByteArray b = shx_dobj_bytes(s, cf);
    vb_i32 h = vb_galloc(b.constData(), (vb_i32)b.size());
    if (!h) return (vb_i32)0x8007000E;
    vb_u32 one = 1; memcpy(stg, &one, 4); memcpy(stg + 4, &h, 4);
    return SHNS_OK;
}
static vb_i32 dobj_QueryGetData(void *t, const unsigned char *fe)
{
    if (!fe) return SHNS_POINTER;
    vb_u16 cf; memcpy(&cf, fe, 2);
    return shx_dobj_has(shns_of(t), cf) ? SHNS_OK : (vb_i32)0x80040064;
}
static vb_i32 dobj_GetCanonicalFormatEtc(void *t, const unsigned char *in, unsigned char *out)
{
    (void)t;
    if (out && in) { memcpy(out, in, 20); memset(out + 4, 0, 4); }
    return (vb_i32)0x00040130;                  /* DATA_S_SAMEFORMATETC */
}
/* SetData(pformatetc, pmedium, fRelease): the program's format kept (an HGLOBAL: its bytes) */
static vb_i32 dobj_SetData(void *t, const unsigned char *fe, const unsigned char *stg, vb_i64 release)
{
    (void)release;
    ShNs *s = shns_of(t);
    if (!shx_has(s) || !fe || !stg) return SHNS_POINTER;
    vb_u16 cf; memcpy(&cf, fe, 2);
    vb_i32 h; memcpy(&h, stg + 4, 4);
    vb_i32 n = vb_gsize(h);
    const char *p = h && n > 0 ? (const char *)vb_ptr_try(h, n) : nullptr;
    s->x->fmts[cf] = p ? QByteArray(p, n) : QByteArray();
    if (cf == 15 && p) s->x->items = shx_dropfiles_in((const unsigned char *)p, n);
    return SHNS_OK;
}
static vb_i32 dobj_EnumFormatEtc(void *t, vb_i64 dir, void **pp)
{
    ShNs *s = shns_of(t);
    if (!shx_has(s) || !pp) return SHNS_POINTER;
    if (dir != 1) return SHNS_NOTIMPL;          /* DATADIR_GET */
    vb_i32 hr = shx_give(SHNS_EFMT, QStringList(), pp);
    if (hr) return hr;
    ShNs *e = shns_of(*pp);
    vb_u16 cand[] = { 15, (vb_u16)shx_cf("Shell IDList Array"), (vb_u16)shx_cf("FileNameW"), (vb_u16)shx_cf("FileName"), 13, 1 };
    for (vb_u16 c : cand) if (shx_dobj_has(s, c)) e->x->cfs.push_back(c);
    for (auto &f : s->x->fmts) if (std::find(e->x->cfs.begin(), e->x->cfs.end(), (vb_u16)f.first) == e->x->cfs.end()) e->x->cfs.push_back((vb_u16)f.first);
    return SHNS_OK;
}
static vb_i32 dobj_nosupport(void *t) { (void)t; return (vb_i32)0x80040003; }   /* OLE_E_ADVISENOTSUPPORTED */
static void *const dobj_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)dobj_GetData, (void *)shns_notimpl /* GetDataHere */, (void *)dobj_QueryGetData,
    (void *)dobj_GetCanonicalFormatEtc, (void *)dobj_SetData, (void *)dobj_EnumFormatEtc,
    (void *)dobj_nosupport /* DAdvise */, (void *)dobj_nosupport /* DUnadvise */, (void *)dobj_nosupport /* EnumDAdvise */,
};
/* IEnumFORMATETC: Next(celt, rgelt, pceltFetched), Skip, Reset, Clone */
static vb_i32 efmt_Next(void *t, vb_i64 celt, unsigned char *rg, vb_u32 *fetched)
{
    ShNs *s = shns_of(t);
    if (fetched) *fetched = 0;
    if (!shx_has(s) || !rg) return SHNS_POINTER;
    vb_u32 k = 0;
    while ((vb_i64)k < celt && s->x->pos < s->x->cfs.size()) {
        unsigned char *f = rg + 20 * k;
        memset(f, 0, 20);
        vb_u16 cf = s->x->cfs[s->x->pos++]; memcpy(f, &cf, 2);
        vb_u32 asp = 1, lix = (vb_u32)-1, ty = 1; memcpy(f + 8, &asp, 4); memcpy(f + 12, &lix, 4); memcpy(f + 16, &ty, 4);
        k++;
    }
    if (fetched) *fetched = k;
    return (vb_i64)k == celt ? SHNS_OK : SHNS_FALSE;
}
static vb_i32 efmt_Skip(void *t, vb_i64 n) { ShNs *s = shns_of(t); if (shx_has(s)) s->x->pos += (size_t)n; return shx_has(s) && s->x->pos <= s->x->cfs.size() ? SHNS_OK : SHNS_FALSE; }
static vb_i32 efmt_Reset(void *t) { ShNs *s = shns_of(t); if (shx_has(s)) s->x->pos = 0; return SHNS_OK; }
static void *const efmt_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)efmt_Next, (void *)efmt_Skip, (void *)efmt_Reset, (void *)shns_notimpl /* Clone */,
};
/* ---------------------------------------------------------------- the clipboard of the desktop */
static QMimeData *shx_mime(const QStringList &items, bool cut)
{
    QMimeData *m = new QMimeData;
    QList<QUrl> urls;
    QStringList paths;
    QByteArray gnome = cut ? "cut" : "copy";
    for (const QString &l : items) {
        if (!l.startsWith('/')) continue;
        QUrl u = QUrl::fromLocalFile(l);
        urls << u; paths << l;
        gnome += "\n" + u.toEncoded();
    }
    m->setUrls(urls);
    m->setText(paths.join("\n"));
    m->setData("x-special/gnome-copied-files", gnome);
    if (cut) m->setData("application/x-kde-cutselection", "1");
    return m;
}
static QStringList shx_mime_items(const QMimeData *m, bool *cut)
{
    QStringList r;
    if (cut) *cut = false;
    if (!m) return r;
    if (m->hasFormat("x-special/gnome-copied-files")) {
        QList<QByteArray> l = m->data("x-special/gnome-copied-files").split('\n');
        if (!l.isEmpty() && cut) *cut = l[0].trimmed() == "cut";
    }
    if (cut && m->data("application/x-kde-cutselection") == "1") *cut = true;
    for (const QUrl &u : m->urls()) if (u.isLocalFile()) r << QDir::cleanPath(u.toLocalFile());
    return r;
}
static void shx_clip_put(const QStringList &items, bool cut)
{
    QGuiApplication::clipboard()->setMimeData(shx_mime(items, cut));
}
static QStringList shx_clip_items(bool *cut) { return shx_mime_items(QGuiApplication::clipboard()->mimeData(), cut); }

/* ---------------------------------------------------------------- the change notices of the shell
 * SHChangeNotifyRegister(hwnd, fSources, fEvents, wMsg, cEntries, pshcne): the folders (SHChangeNotifyEntry: pidl,
 * fRecursive) watched (QFileSystemWatcher; the operations of this file tell it at once); a notice is wMsg to the
 * window - SHCNRF_NewDelivery (0x8000): wParam a handle for SHChangeNotification_Lock, lParam the process; else
 * wParam the address of the two item lists, lParam the event (SHCNE_) */
struct ShNotifyReg { vb_i32 hwnd; vb_u32 events, msg, srcs; QStringList dirs; bool recursive; };
static std::map<vb_i32, ShNotifyReg> shn_regs;
static vb_i32 shn_next = 0x7100;
struct ShNotice { vb_i32 mem; vb_u32 event; };
static std::map<vb_i32, ShNotice> shn_locks;
static vb_i32 shn_locknext = 0x7E0000;
static QFileSystemWatcher *shn_watch = nullptr;
static std::map<QString, QStringList> shn_seen;   /* a folder: its children when last seen (a folder with a "/" after it) */
static QStringList shn_list(const QString &dir)
{
    QStringList now;
    for (const QFileInfo &fi : QDir(dir).entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
        now << fi.absoluteFilePath() + (fi.isDir() ? "/" : "");
    return now;
}
static bool shn_under(const QString &loc, const ShNotifyReg &r)
{
    for (const QString &d : r.dirs) {
        if (d == "::desktop" && r.recursive) return true;
        QString p = shns_parent(loc);
        if (loc == d || p == d) return true;
        if (r.recursive && d.startsWith('/') && loc.startsWith(d == "/" ? d : d + "/")) return true;
    }
    return false;
}
static void shn_post(vb_i32 hwnd, vb_u32 msg, vb_i64 wp, vb_i64 lp)
{
    vb_dllarg d[4];
    memset(d, 0, sizeof d);
    for (int i = 0; i < 4; i++) d[i].kind = VBD_INT;
    d[0].i = hwnd; d[1].i = msg; d[2].i = wp; d[3].i = lp;
    u_PostMessageA(4, d);
}
static void shx_notify(vb_u32 event, const QString &a, const QString &b = QString())
{
    for (auto &e : shn_regs) {
        ShNotifyReg &r = e.second;
        if (!(r.events & event)) continue;
        if (!shn_under(a, r) && (b.isEmpty() || !shn_under(b, r))) continue;
        vb_i32 two[2] = { a.isEmpty() ? 0 : shns_pidl_loc(a), b.isEmpty() ? 0 : shns_pidl_loc(b) };
        vb_i32 mem = vb_galloc(two, 8);
        if (r.srcs & 0x8000) {                  /* SHCNRF_NewDelivery */
            vb_i32 h = shn_locknext; shn_locknext += 4;
            shn_locks[h] = { mem, event };
            shn_post(r.hwnd, r.msg, h, (vb_i64)QCoreApplication::applicationPid());
        } else shn_post(r.hwnd, r.msg, mem, event);
    }
}
static void shn_rescan(const QString &dir)
{
    QStringList now = shn_list(dir);
    QStringList &was = shn_seen[dir];
    QSet<QString> a(was.begin(), was.end()), b(now.begin(), now.end());
    /* one event a notice, as Windows: MKDIR / CREATE, RMDIR / DELETE (ucShellBrowse's Select Case of the code) */
    for (const QString &p : now) if (!a.contains(p)) { bool d = p.endsWith('/'); shx_notify(d ? 0x8u : 0x2u, d ? p.chopped(1) : p); }
    for (const QString &p : was) if (!b.contains(p)) { bool d = p.endsWith('/'); shx_notify(d ? 0x10u : 0x4u, d ? p.chopped(1) : p); }
    if (!QFileInfo::exists(dir)) shx_notify(0x10u, dir);
    was = now;
}
static void shn_watch_dir(const QString &dir)
{
    if (!dir.startsWith('/') || !QFileInfo(dir).isDir()) return;
    if (!shn_watch) {
        shn_watch = new QFileSystemWatcher;
        QObject::connect(shn_watch, &QFileSystemWatcher::directoryChanged, [](const QString &d) { shn_rescan(d); });
        QObject::connect(shn_watch, &QFileSystemWatcher::fileChanged, [](const QString &f) { shx_notify(0x2000u, f); });   /* UPDATEITEM */
    }
    if (!shn_watch->directories().contains(dir)) {
        shn_watch->addPath(dir);
        shn_seen[dir] = shn_list(dir);
    }
}
static vb_i64 s_SHChangeNotifyRegister(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 6) return 0;
    ShNotifyReg r;
    r.hwnd = (vb_i32)A(&a[0]); r.srcs = (vb_u32)A(&a[1]); r.events = (vb_u32)A(&a[2]); r.msg = (vb_u32)A(&a[3]);
    r.recursive = false;
    vb_i32 n = (vb_i32)A(&a[4]);
    const unsigned char *e = n > 0 ? (const unsigned char *)vb_dllarg_ptr(&a[5], 8 * n) : nullptr;
    for (vb_i32 i = 0; e && i < n && i < 64; i++) {
        vb_i32 pidl, rec; memcpy(&pidl, e + 8 * i, 4); memcpy(&rec, e + 8 * i + 4, 4);
        const char *p = pidl ? vb_pidl_path(pidl) : nullptr;
        QString loc = p ? QString::fromUtf8(p) : QString("::desktop");
        if (loc == "::desktop") loc = "::desktop";
        r.dirs << loc;
        if (rec) r.recursive = true;
        shn_watch_dir(loc == "::desktop" ? shns_fspath(loc) : loc);
    }
    vb_i32 id = shn_next++;
    shn_regs[id] = r;
    return id;
}
static vb_i64 s_SHChangeNotifyDeregister(vb_i32 argc, vb_dllarg *a) { return argc && shn_regs.erase((vb_i32)A(&a[0])) ? 1 : 0; }
/* SHChangeNotification_Lock(hChange, dwProcId, pppidl, plEvent): the two item lists and the event of a notice */
static vb_i64 s_SHChangeNotification_Lock(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    auto it = shn_locks.find((vb_i32)A(&a[0]));
    if (it == shn_locks.end()) return 0;
    vb_i32 *pp = (vb_i32 *)vb_dllarg_ptr(&a[2], 4), *pe = (vb_i32 *)vb_dllarg_ptr(&a[3], 4);
    if (pp) *pp = it->second.mem;
    if (pe) *pe = (vb_i32)it->second.event;
    return it->first;
}
static vb_i64 s_SHChangeNotification_Unlock(vb_i32 argc, vb_dllarg *a) { if (argc) shn_locks.erase((vb_i32)A(&a[0])); return 1; }
/* SHChangeNotify(wEventId, uFlags, dwItem1, dwItem2): SHCNF_IDLIST 0, PATHA 1, PATHW 5 */
static vb_i64 s_SHChangeNotify(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_u32 ev = (vb_u32)A(&a[0]), fl = (vb_u32)A(&a[1]) & 0xFF;
    auto loc = [&](vb_dllarg *x) -> QString {
        vb_i64 v = A(x);
        if (!v) return QString();
        if (fl == 0) { const char *p = vb_pidl_path((vb_i32)v); return p ? QString::fromUtf8(p) : QString(); }
        if (fl == 5) return shx_loc_of_win(x->kind == VBD_INT ? shx_wstr(v) : wstr_arg(x));
        if (fl == 1) return shx_loc_of_win(astr(x));
        return QString();
    };
    shx_notify(ev, loc(&a[2]), loc(&a[3]));
    return 0;
}

/* ---------------------------------------------------------------- the file operations
 * As Windows' shell does them: copy / move (in one file system a rename), delete (FOF_ALLOWUNDO: into the Trash of
 * the desktop, QFile::moveToTrash; else for good), rename, new items; the questions of Windows 7 (FOF_NOCONFIRMATION:
 * none), the names of copies ("x - Copy", FOF_RENAMEONCOLLISION: "x (2)"), a progress window (FOF_SILENT: none), the
 * errors (FOF_NOERRORUI: none) */
struct ShOpRun {
    QWidget *parent = nullptr;
    vb_u32 flags = 0;
    bool aborted = false;
    int all = 0;                                /* the answer for all the conflicts: 1 replace, 2 skip, 3 keep both */
    QProgressDialog *pd = nullptr;
    qint64 total = 0, done = 0;
    int errors = 0;
};
static QWidget *shx_owner_widget(vb_i32 h)
{
    QWidget *w = h ? widget_of_hwnd(h) : nullptr;
    if (!w) w = QApplication::activeWindow();
    return w ? w->window() : nullptr;
}
static QString shx_name_copy(const QString &dir, const QString &name, bool keepboth)
{
    QFileInfo fi(name);
    QString base = fi.completeBaseName(), suf = fi.suffix();
    if (QFileInfo(dir + "/" + name).isDir() || base.isEmpty()) { base = name; suf.clear(); }
    for (int k = 1; k < 10000; k++) {
        QString n = keepboth ? QString("%1 (%2)").arg(base).arg(k + 1) : (k == 1 ? base + " - Copy" : QString("%1 - Copy (%2)").arg(base).arg(k));
        if (!suf.isEmpty()) n += "." + suf;
        if (!QFileInfo::exists(dir + "/" + n)) return n;
    }
    return name;
}
static qint64 shx_size(const QString &p)
{
    QFileInfo fi(p);
    if (!fi.isDir() || fi.isSymLink()) return fi.size();
    qint64 n = 0;
    QDirIterator it(p, QDir::Files | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) { it.next(); n += it.fileInfo().size(); }
    return n;
}
static void shx_error(ShOpRun &r, const QString &title, const QString &text)
{
    r.errors++;
    if (r.flags & 0x400) return;                /* FOF_NOERRORUI */
    QMessageBox::warning(r.parent, title, text);
}
static bool shx_progress(ShOpRun &r, qint64 add)
{
    r.done += add;
    if (r.pd) {
        int v = r.total > 0 ? (int)std::min<qint64>(1000, r.done * 1000 / r.total) : 0;
        r.pd->setValue(v);
        QCoreApplication::processEvents();
        if (r.pd->wasCanceled()) r.aborted = true;
    }
    return !r.aborted;
}
/* a conflict: 1 replace, 2 skip, 3 keep both, 0 cancel */
static int shx_conflict(ShOpRun &r, const QString &src, const QString &dst, bool move)
{
    if (r.flags & 0x8) return 3;                /* FOF_RENAMEONCOLLISION */
    if (r.flags & 0x10) return 1;               /* FOF_NOCONFIRMATION */
    if (r.all) return r.all;
    QFileInfo a(src), b(dst);
    QMessageBox m(r.parent);
    m.setWindowTitle(move ? "Move File" : "Copy File");
    m.setIcon(QMessageBox::Question);
    m.setText("There is already a file with the same name in this location.");
    m.setInformativeText(QString("%1\n\nSource: %2 (%3 bytes, %4)\nDestination: %5 (%6 bytes, %7)")
                         .arg(b.fileName(), shx_win(a.absolutePath()), QString::number(a.size()), a.lastModified().toString("M/d/yyyy h:mm AP"),
                              shx_win(b.absolutePath()), QString::number(b.size()), b.lastModified().toString("M/d/yyyy h:mm AP")));
    QPushButton *rep = m.addButton(move ? "Move and Replace" : "Copy and Replace", QMessageBox::AcceptRole);
    QPushButton *skip = m.addButton(move ? "Don't move" : "Don't copy", QMessageBox::RejectRole);
    QPushButton *both = m.addButton(move ? "Move, but keep both files" : "Copy, but keep both files", QMessageBox::ActionRole);
    m.addButton(QMessageBox::Cancel);
    QCheckBox *all = new QCheckBox("Do this for the next conflicts");
    m.setCheckBox(all);
    m.exec();
    int k = m.clickedButton() == rep ? 1 : m.clickedButton() == skip ? 2 : m.clickedButton() == both ? 3 : 0;
    if (k && all->isChecked()) r.all = k;
    return k;
}
static bool shx_copy_rec(ShOpRun &r, const QString &src, const QString &dst)
{
    if (r.aborted) return false;
    QFileInfo fi(src);
    if (fi.isSymLink()) {
        QFile::remove(dst);
        if (!QFile::link(fi.symLinkTarget(), dst)) { shx_error(r, "Copy File", "Cannot copy " + fi.fileName()); return false; }
        return shx_progress(r, 0);
    }
    if (fi.isDir()) {
        if (!QDir().mkpath(dst)) { shx_error(r, "Copy Folder", "Cannot create the folder " + shx_win(dst)); return false; }
        QDir d(src);
        for (const QFileInfo &c : d.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
            if (!shx_copy_rec(r, c.absoluteFilePath(), dst + "/" + c.fileName()) && r.aborted) return false;
        return true;
    }
    if (QFileInfo::exists(dst)) QFile::remove(dst);
    QFile in(src), out(dst);
    if (!in.open(QIODevice::ReadOnly) || !out.open(QIODevice::WriteOnly)) {
        shx_error(r, "Copy File", QString("Cannot copy %1: %2").arg(fi.fileName(), in.isOpen() ? out.errorString() : in.errorString()));
        return false;
    }
    QByteArray buf;
    while (!in.atEnd()) {
        buf = in.read(1 << 20);
        if (out.write(buf) != buf.size()) { shx_error(r, "Copy File", "Cannot copy " + fi.fileName() + ": " + out.errorString()); out.close(); QFile::remove(dst); return false; }
        if (!shx_progress(r, buf.size())) { out.close(); QFile::remove(dst); return false; }
    }
    out.close();
    out.setPermissions(in.permissions());
    { QFile t(dst); if (t.open(QIODevice::ReadWrite)) { t.setFileTime(fi.lastModified(), QFileDevice::FileModificationTime); t.close(); } }
    return true;
}
static bool shx_remove_rec(const QString &p)
{
    QFileInfo fi(p);
    if (fi.isDir() && !fi.isSymLink()) return QDir(p).removeRecursively();
    return QFile::remove(p);
}
/* one copy / move of src into the folder dir (name: its new name) */
static void shx_copymove(ShOpRun &r, const QString &src, const QString &dir, QString name, bool move)
{
    if (r.aborted) return;
    QFileInfo fi(src);
    if (!fi.exists() && !fi.isSymLink()) { shx_error(r, move ? "Move File" : "Copy File", "Cannot find " + shx_win(src)); return; }
    if (name.isEmpty()) name = fi.fileName();
    QString dst = dir + "/" + name;
    bool isdir = fi.isDir() && !fi.isSymLink();
    if (QDir::cleanPath(dst) == QDir::cleanPath(src)) {   /* the same place: Windows makes "x - Copy" (a move: nothing) */
        if (move) return;
        dst = dir + "/" + shx_name_copy(dir, name, false);
    } else if (isdir && (dst + "/").startsWith(QDir::cleanPath(src) + "/")) {
        shx_error(r, move ? "Move Folder" : "Copy Folder", "The destination folder is a subfolder of the source folder.");
        return;
    } else if (QFileInfo::exists(dst) || QFileInfo(dst).isSymLink()) {
        if (isdir && QFileInfo(dst).isDir()) {  /* (a folder into one of the same name: merged, as Windows 7) */
            if (!(r.flags & 0x10) && !r.all) {
                QMessageBox::StandardButton b = QMessageBox::question(r.parent, "Confirm Folder Replace",
                    QString("This destination already contains a folder named '%1'.\n\nIf any files have the same names, "
                            "you will be asked if you want to replace those files.\n\nDo you still want to %2 this folder?").arg(name, move ? "move" : "copy"),
                    QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
                if (b == QMessageBox::Cancel) { r.aborted = true; return; }
                if (b == QMessageBox::No) return;
            }
            QDir d(src);
            for (const QFileInfo &c : d.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
                shx_copymove(r, c.absoluteFilePath(), dst, c.fileName(), move);
            if (move && !r.aborted && QDir(src).entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot).isEmpty()) {
                QDir().rmdir(src); shx_notify(0x10, src);
            }
            return;
        }
        int k = shx_conflict(r, src, dst, move);
        if (k == 0) { r.aborted = true; return; }
        if (k == 2) return;
        if (k == 3) dst = dir + "/" + shx_name_copy(dir, name, true);
        else if (!shx_remove_rec(dst)) { shx_error(r, move ? "Move File" : "Copy File", "Cannot replace " + shx_win(dst)); return; }
    }
    if (move) {
        if (QFile::rename(src, dst)) {          /* (one file system) */
            shx_progress(r, isdir ? 0 : fi.size());
            shx_notify(isdir ? 0x20000u : 0x1u, src, dst);   /* RENAMEFOLDER / RENAMEITEM */
            shx_notify(isdir ? 0x10u : 0x4u, src); shx_notify(isdir ? 0x8u : 0x2u, dst);
            return;
        }
        if (shx_copy_rec(r, src, dst) && !r.aborted) {
            shx_remove_rec(src);
            shx_notify(isdir ? 0x10u : 0x4u, src); shx_notify(isdir ? 0x8u : 0x2u, dst);
        }
        return;
    }
    if (shx_copy_rec(r, src, dst)) shx_notify(isdir ? 0x8u : 0x2u, dst);
}
static void shx_delete(ShOpRun &r, const QString &p)
{
    if (r.aborted) return;
    QFileInfo fi(p);
    if (!fi.exists() && !fi.isSymLink()) { shx_error(r, "Delete File", "Cannot find " + shx_win(p)); return; }
    bool dir = fi.isDir() && !fi.isSymLink();
    qint64 z = dir ? 0 : fi.size();
    bool ok;
    if (r.flags & 0x40) {                       /* FOF_ALLOWUNDO: the Trash of the desktop */
        QFile f(p);
        ok = f.moveToTrash();
        if (!ok) {                              /* (no Trash there: a file system of its own) */
            if (!(r.flags & 0x10) && QMessageBox::question(r.parent, "Delete File",
                    QString("'%1' is too big to recycle or cannot be moved to the Recycle Bin.\n\nDo you want to permanently delete it?").arg(fi.fileName()),
                    QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) return;
            ok = shx_remove_rec(p);
        }
    } else ok = shx_remove_rec(p);
    if (!ok) { shx_error(r, "Delete File", "Cannot delete " + shx_win(p)); return; }
    shx_progress(r, z);
    shx_notify(dir ? 0x10u : 0x4u, p);
}
static bool shx_confirm_delete(ShOpRun &r, const QStringList &items)
{
    if (r.flags & 0x10) return true;            /* FOF_NOCONFIRMATION */
    bool trash = (r.flags & 0x40) != 0;
    QString text;
    if (items.size() == 1) {
        QFileInfo fi(items[0]);
        text = QString(trash ? "Are you sure you want to move this %1 to the Recycle Bin?" : "Are you sure you want to permanently delete this %1?")
                   .arg(fi.isDir() ? "folder" : "file") + "\n\n" + fi.fileName();
    } else text = QString(trash ? "Are you sure you want to move these %1 items to the Recycle Bin?" : "Are you sure you want to permanently delete these %1 items?").arg(items.size());
    return QMessageBox::question(r.parent, items.size() == 1 ? (QFileInfo(items[0]).isDir() ? "Delete Folder" : "Delete File") : "Delete Multiple Items",
                                 text, QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes;
}
/* the operations in order; 0, or the error of the first that failed (ERROR_CANCELLED 1223 when cancelled) */
static vb_i32 shx_perform(std::vector<ShFileOp> &ops, vb_u32 flags, vb_i32 owner, bool *aborted)
{
    ShOpRun r;
    r.parent = shx_owner_widget(owner);
    r.flags = flags;
    if (aborted) *aborted = false;
    /* the deletions are asked once for all of them, as Windows */
    QStringList dels;
    for (auto &o : ops) if (o.type == 3) dels << o.src;
    if (!dels.isEmpty() && !shx_confirm_delete(r, dels)) {
        if (aborted) *aborted = true;
        return 1223;
    }
    for (auto &o : ops) if (o.type == 1 || o.type == 2) for (const QString &s : o.src) r.total += shx_size(s);
    if (!(flags & 0x4) && (r.total > (8 << 20) || dels.size() > 20)) {   /* not FOF_SILENT: a progress window */
        QString what = ops.empty() ? QString() : ops[0].type == 1 ? "Moving" : ops[0].type == 2 ? "Copying" : ops[0].type == 3 ? "Deleting" : "Working";
        r.pd = new QProgressDialog(what + "...", "Cancel", 0, 1000, r.parent);
        r.pd->setWindowTitle(what);
        r.pd->setWindowModality(Qt::WindowModal);
        r.pd->setMinimumDuration(700);
        r.pd->setValue(0);
    }
    for (auto &o : ops) {
        if (r.aborted) break;
        switch (o.type) {
        case 1: case 2:
            for (const QString &s : o.src) {
                QString dest = o.dest;
                if (!QFileInfo(dest).isDir()) {
                    if (!(flags & 0x200) && !(flags & 0x10) && o.src.size() > 1 &&
                        QMessageBox::question(r.parent, "Confirm Folder Create", QString("The folder '%1' does not exist.\n\nDo you want to create it?").arg(shx_win(dest)),
                                              QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) { r.aborted = true; break; }
                    if (o.src.size() == 1 && o.name.isEmpty()) { QDir().mkpath(QFileInfo(dest).absolutePath()); shx_copymove(r, s, QFileInfo(dest).absolutePath(), QFileInfo(dest).fileName(), o.type == 1); continue; }
                    QDir().mkpath(dest);
                    shx_notify(0x8, dest);
                }
                shx_copymove(r, s, dest, o.src.size() == 1 ? o.name : QString(), o.type == 1);
            }
            break;
        case 3:
            for (const QString &s : o.src) shx_delete(r, s);
            break;
        case 4: {
            if (o.src.isEmpty()) break;
            QString s = o.src[0], dst = QFileInfo(s).absolutePath() + "/" + o.name;
            if (o.name.isEmpty() || o.name.contains('/')) { shx_error(r, "Rename", "A file name can't contain any of the following characters:\n\\ / : * ? \" < > |"); break; }
            if (dst == s) break;
            if (QFileInfo::exists(dst) && QString::compare(dst, s, Qt::CaseInsensitive)) {
                shx_error(r, "Rename File", QString("There is already a file with the same name in this location: %1").arg(o.name));
                break;
            }
            bool dir = QFileInfo(s).isDir();
            if (!QFile::rename(s, dst)) { shx_error(r, "Rename File", "Cannot rename " + QFileInfo(s).fileName()); break; }
            shx_notify(dir ? 0x20000u : 0x1u, s, dst);
            break;
        }
        case 5: {
            QString dst = o.dest + "/" + o.name;
            if (QFileInfo::exists(dst)) dst = o.dest + "/" + shx_name_copy(o.dest, o.name, true);
            bool ok = (o.attr & 0x10) ? QDir().mkpath(dst) : QFile(dst).open(QIODevice::WriteOnly);
            if (!ok) shx_error(r, "New", "Cannot create " + shx_win(dst));
            else shx_notify((o.attr & 0x10) ? 0x8u : 0x2u, dst);
            break;
        }
        }
    }
    delete r.pd;
    if (aborted) *aborted = r.aborted;
    return r.aborted ? 1223 : r.errors ? 0x7C : 0;   /* (DE_INVALIDFILES for the others, as old shell32) */
}

/* SHFileOperation(A / W)(lpFileOp): SHFILEOPSTRUCT (VB6, 4-byte members): hwnd, wFunc, pFrom, pTo, fFlags (2 bytes),
   fAnyOperationsAborted (at 18 in shell32's packed layout), hNameMappings, lpszProgressTitle. The lists: 0 between
   the names, two at the end; wildcards in the last part of a name */
static QStringList shx_list_at(vb_i64 p, bool wide)
{
    QStringList r;
    if (!p) return r;
    if (wide) {
        const vb_wchar *w = (const vb_wchar *)vb_ptr_try(p, 4);
        if (!w) return r;
        for (int i = 0, guard = 0; w[i] && guard < 4096; guard++) {
            int k = i; while (w[k]) k++;
            r << QString::fromUtf16((const char16_t *)(w + i), k - i);
            i = k + 1;
        }
    } else {
        const char *c = (const char *)vb_ptr_try(p, 2);
        if (!c) return r;
        for (int i = 0, guard = 0; c[i] && guard < 4096; guard++) {
            int k = i; while (c[k]) k++;
            vb_i32 mk = vb_mark(); r << qs(vb_sfromansi(c + i, k - i)); vb_release(mk);
            i = k + 1;
        }
    }
    return r;
}
static QStringList shx_expand(const QStringList &names, bool filesonly)
{
    QStringList r;
    for (const QString &n : names) {
        QString l = shx_loc_of_win(n);
        QFileInfo fi(l);
        if (fi.fileName().contains('*') || fi.fileName().contains('?')) {
            QDir d(fi.absolutePath());
            for (const QFileInfo &c : d.entryInfoList({ fi.fileName() }, (filesonly ? QDir::Files : QDir::AllEntries) | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
                r << c.absoluteFilePath();
        } else r << l;
    }
    return r;
}
static vb_i64 shfileop(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 1) return 0x57;
    unsigned char *s = (unsigned char *)vb_dllarg_ptr(&a[0], 30);
    if (!s) return 0x57;
    vb_i32 hwnd, func, from, to; vb_u16 fl;
    memcpy(&hwnd, s, 4); memcpy(&func, s + 4, 4); memcpy(&from, s + 8, 4); memcpy(&to, s + 12, 4); memcpy(&fl, s + 16, 2);
    QStringList src = shx_expand(shx_list_at(from, wide), (fl & 0x80) != 0);
    QStringList dst = shx_list_at(to, wide);
    std::vector<ShFileOp> ops;
    if (src.isEmpty()) return 0x7C;
    if (func == 3) ops.push_back({ 3, src, QString(), QString(), 0 });
    else if (func == 4) {
        if (dst.isEmpty()) return 0x7C;
        QString t = shx_loc_of_win(dst[0]);
        if (QFileInfo(t).absolutePath() != QFileInfo(src[0]).absolutePath()) ops.push_back({ 1, { src[0] }, QFileInfo(t).absolutePath(), QFileInfo(t).fileName(), 0 });
        else ops.push_back({ 4, { src[0] }, QString(), QFileInfo(t).fileName(), 0 });
    } else if (func == 1 || func == 2) {
        if (dst.isEmpty()) return 0x7C;
        if ((fl & 1) && dst.size() >= src.size()) {   /* FOF_MULTIDESTFILES: a destination for each */
            for (int i = 0; i < src.size(); i++) {
                QString t = shx_loc_of_win(dst[i]);
                if (QFileInfo(t).isDir() && !QFileInfo(src[i]).isDir()) ops.push_back({ func, { src[i] }, t, QString(), 0 });
                else ops.push_back({ func, { src[i] }, QFileInfo(t).absolutePath(), QFileInfo(t).fileName(), 0 });
            }
        } else ops.push_back({ func, src, shx_loc_of_win(dst[0]), QString(), 0 });
    } else return 0x57;
    bool ab = false;
    vb_i32 r = shx_perform(ops, fl, hwnd, &ab);
    vb_i32 b = ab ? 1 : 0; memcpy(s + 18, &b, 4);   /* (shell32's packed member: VB6's padding and fAnyOperationsAborted's low half) */
    return r;
}
static vb_i64 s_SHFileOperationA2(vb_i32 argc, vb_dllarg *a) { return shfileop(argc, a, false); }
static vb_i64 s_SHFileOperationW(vb_i32 argc, vb_dllarg *a) { return shfileop(argc, a, true); }

/* ---------------------------------------------------------------- IFileOperation (CLSID_FileOperation)
   Advise, Unadvise, SetOperationFlags, SetProgressMessage, SetProgressDialog, SetProperties, SetOwnerWindow,
   ApplyPropertiesToItem, ApplyPropertiesToItems, RenameItem, RenameItems, MoveItem, MoveItems, CopyItem, CopyItems,
   DeleteItem, DeleteItems, NewItem, PerformOperations, GetAnyOperationsAborted */
static ShX *fop_x(void *t) { ShNs *s = shns_of(t); return shx_has(s) ? s->x : nullptr; }
static vb_i32 fop_Advise(void *t, void *sink, vb_u32 *cookie) { (void)t; (void)sink; if (cookie) *cookie = 1; return SHNS_OK; }
static vb_i32 fop_ok1(void *t, vb_i64 a) { (void)t; (void)a; return SHNS_OK; }
static vb_i32 fop_SetOperationFlags(void *t, vb_i64 f) { if (ShX *x = fop_x(t)) x->flags = (vb_u32)f; return SHNS_OK; }
static vb_i32 fop_SetProgressMessage(void *t, vb_i64 m) { if (ShX *x = fop_x(t)) x->progress = shx_wstr(m); return SHNS_OK; }
static vb_i32 fop_SetOwnerWindow(void *t, vb_i64 h) { if (ShX *x = fop_x(t)) x->owner = (vb_i32)h; return SHNS_OK; }
static QString fop_one(void *item) { QStringList l = shx_items_of(item); return l.isEmpty() ? QString() : l[0]; }
static vb_i32 fop_add(void *t, int type, const QStringList &src, void *destitem, const QString &name, vb_u32 attr = 0)
{
    ShX *x = fop_x(t);
    if (!x) return SHNS_FAIL;
    if (src.isEmpty() && type != 5) return SHNS_INVALIDARG;
    QString dest = destitem ? fop_one(destitem) : QString();
    if (dest == "::desktop") dest = shns_fspath(dest);
    if ((type == 1 || type == 2 || type == 5) && !dest.startsWith('/')) return SHNS_INVALIDARG;
    x->ops.push_back({ type, src, dest, name, attr });
    return SHNS_OK;
}
static vb_i32 fop_RenameItem(void *t, void *item, vb_i64 name, void *sink) { (void)sink; return fop_add(t, 4, shx_items_of(item), nullptr, shx_wstr(name)); }
static vb_i32 fop_RenameItems(void *t, void *items, vb_i64 name)
{
    for (const QString &l : shx_items_of(items)) fop_add(t, 4, { l }, nullptr, shx_wstr(name));
    return SHNS_OK;
}
static vb_i32 fop_MoveItem(void *t, void *item, void *dest, vb_i64 name, void *sink) { (void)sink; return fop_add(t, 1, shx_items_of(item), dest, shx_wstr(name)); }
static vb_i32 fop_MoveItems(void *t, void *items, void *dest) { return fop_add(t, 1, shx_items_of(items), dest, QString()); }
static vb_i32 fop_CopyItem(void *t, void *item, void *dest, vb_i64 name, void *sink) { (void)sink; return fop_add(t, 2, shx_items_of(item), dest, shx_wstr(name)); }
static vb_i32 fop_CopyItems(void *t, void *items, void *dest) { return fop_add(t, 2, shx_items_of(items), dest, QString()); }
static vb_i32 fop_DeleteItem(void *t, void *item, void *sink) { (void)sink; return fop_add(t, 3, shx_items_of(item), nullptr, QString()); }
static vb_i32 fop_DeleteItems(void *t, void *items) { return fop_add(t, 3, shx_items_of(items), nullptr, QString()); }
static vb_i32 fop_NewItem(void *t, void *dest, vb_i64 attr, vb_i64 name, vb_i64 tmpl, void *sink)
{
    (void)tmpl; (void)sink;
    return fop_add(t, 5, QStringList(), dest, shx_wstr(name), (vb_u32)attr);
}
static vb_i32 fop_PerformOperations(void *t)
{
    ShX *x = fop_x(t);
    if (!x) return SHNS_FAIL;
    if (x->ops.empty()) return (vb_i32)0x8000FFFF;   /* E_UNEXPECTED: nothing to do */
    bool ab = false;
    vb_i32 r = shx_perform(x->ops, x->flags, x->owner, &ab);
    x->ops.clear();
    x->aborted = x->aborted || ab;
    return r == 1223 ? (vb_i32)0x80270000 : r ? (vb_i32)0x80004005 : SHNS_OK;   /* COPYENGINE_E_USER_CANCELLED */
}
static vb_i32 fop_GetAnyOperationsAborted(void *t, vb_i32 *b)
{
    ShX *x = fop_x(t);
    if (b) *b = x && x->aborted ? 1 : 0;
    return SHNS_OK;
}
static void *const fop_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)fop_Advise, (void *)fop_ok1 /* Unadvise */, (void *)fop_SetOperationFlags, (void *)fop_SetProgressMessage,
    (void *)fop_ok1 /* SetProgressDialog */, (void *)fop_ok1 /* SetProperties */, (void *)fop_SetOwnerWindow,
    (void *)fop_ok1 /* ApplyPropertiesToItem */, (void *)fop_ok1 /* ApplyPropertiesToItems */,
    (void *)fop_RenameItem, (void *)fop_RenameItems, (void *)fop_MoveItem, (void *)fop_MoveItems,
    (void *)fop_CopyItem, (void *)fop_CopyItems, (void *)fop_DeleteItem, (void *)fop_DeleteItems, (void *)fop_NewItem,
    (void *)fop_PerformOperations, (void *)fop_GetAnyOperationsAborted,
};

/* ---------------------------------------------------------------- the applications of the desktop for a type
 * (gio mime: the default and the registered ones; their .desktop files for the names and icons) */
struct ShApp { QString id, file, name, icon; };
static QString shx_desktop_file(const QString &id)
{
    QStringList dirs;
    QString dh = qEnvironmentVariable("XDG_DATA_HOME");
    dirs << (dh.isEmpty() ? QDir::homePath() + "/.local/share" : dh);
    QString dd = qEnvironmentVariable("XDG_DATA_DIRS");
    dirs << (dd.isEmpty() ? QString("/usr/local/share:/usr/share") : dd).split(':', Qt::SkipEmptyParts);
    for (const QString &d : dirs) {
        QString f = d + "/applications/" + id;
        if (QFileInfo::exists(f)) return f;
        QString g = id; g.replace('-', '/');     /* (kde4-x.desktop: applications/kde4/x.desktop) */
        if (QFileInfo::exists(d + "/applications/" + g)) return d + "/applications/" + g;
    }
    return QString();
}
static std::vector<ShApp> shx_apps(const QString &mime)
{
    static std::map<QString, std::vector<ShApp>> cache;
    auto it = cache.find(mime);
    if (it != cache.end()) return it->second;
    std::vector<ShApp> v;
    QProcess p;
    QProcessEnvironment e = QProcessEnvironment::systemEnvironment();
    e.insert("LANG", "C"); e.insert("LC_ALL", "C");
    p.setProcessEnvironment(e);
    p.start("gio", { "mime", mime });
    if (p.waitForStarted(1500) && p.waitForFinished(4000)) {
        QStringList ids;
        for (const QString &l : QString::fromUtf8(p.readAllStandardOutput()).split('\n')) {
            QString t = l.trimmed();
            if (t.startsWith("Default application")) { int k = t.lastIndexOf(':'); if (k > 0) ids << t.mid(k + 1).trimmed(); continue; }
            if (t.endsWith(".desktop") && !t.contains(' ') && !ids.contains(t)) ids << t;
        }
        {   /* the desktop's own default first (xdg-mime: mimeapps.list of XFCE / KDE, which gio may not follow) */
            QProcess q;
            q.setProcessEnvironment(e);
            q.start("xdg-mime", { "query", "default", mime });
            if (q.waitForStarted(1500) && q.waitForFinished(3000)) {
                QString d = QString::fromUtf8(q.readAllStandardOutput()).trimmed();
                if (d.endsWith(".desktop")) { ids.removeAll(d); ids.prepend(d); }
            } else { q.kill(); q.waitForFinished(300); }
        }
        for (const QString &id : ids) {
            ShApp a; a.id = id; a.file = shx_desktop_file(id);
            if (a.file.isEmpty()) continue;
            QFile df(a.file);
            bool hidden = false, sec = false;
            if (df.open(QIODevice::ReadOnly | QIODevice::Text))
                while (!df.atEnd()) {
                    QString l = QString::fromUtf8(df.readLine(4096)).trimmed();
                    if (l.startsWith('[')) { sec = l == "[Desktop Entry]"; continue; }
                    if (!sec) continue;
                    if (l.startsWith("Name=")) a.name = l.mid(5);
                    else if (l.startsWith("Icon=")) a.icon = l.mid(5);
                    else if (l == "NoDisplay=true" || l == "Hidden=true") hidden = true;
                }
            if (hidden && (!v.empty() || ids.size() > 1)) continue;
            if (a.name.isEmpty()) a.name = QFileInfo(id).completeBaseName();
            v.push_back(a);
            if (v.size() >= 12) break;
        }
    } else { p.kill(); p.waitForFinished(300); }
    cache[mime] = v;
    return v;
}
static void shx_launch(const ShApp &a, const QStringList &files)
{
    QStringList args{ "launch", a.file };
    args << files;
    QProcess::startDetached("gio", args);
}
static QString shx_mime_of(const QString &loc)
{
    QMimeDatabase db;
    return QFileInfo(loc).isDir() ? QString("inode/directory") : db.mimeTypeForFile(loc).name();
}
static void shx_open(const QStringList &items)
{
    for (const QString &l : items) {
        QString p = l.startsWith("::") ? shns_fspath(l) : l;
        if (!p.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(p));
    }
}

/* ---------------------------------------------------------------- the Properties window (General, as Windows 7) */
static QString shx_bytes(qint64 n)
{
    QString b = QLocale(QLocale::English).toString(n);
    if (n < 1024) return QString("%1 bytes").arg(b);
    double k = n / 1024.0;
    QString u = k < 1024 ? QString("%1 KB").arg(k, 0, 'f', k < 10 ? 2 : k < 100 ? 1 : 0)
              : k < 1048576 ? QString("%1 MB").arg(k / 1024, 0, 'f', k / 1024 < 10 ? 2 : 1) : QString("%1 GB").arg(k / 1048576, 0, 'f', 2);
    return QString("%1 (%2 bytes)").arg(u, b);
}
static void shx_properties(const QStringList &items, vb_i32 owner)
{
    if (items.isEmpty()) return;
    QDialog *dlg = new QDialog(shx_owner_widget(owner));
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    QString first = items[0];
    bool one = items.size() == 1;
    dlg->setWindowTitle((one ? shns_display(first) : shns_display(first) + ", ...") + " Properties");
    QVBoxLayout *vl = new QVBoxLayout(dlg);
    QTabWidget *tabs = new QTabWidget(dlg);
    QWidget *gen = new QWidget;
    QFormLayout *f = new QFormLayout(gen);
    QLabel *ic = new QLabel;
    QIcon icon = shns_icon_loc(first);
    ic->setPixmap(icon.pixmap(32, 32));
    QLineEdit *nm = new QLineEdit(one ? shns_display(first) : QString("%1 items").arg(items.size()));
    nm->setReadOnly(true);
    f->addRow(ic, nm);
    qint64 size = 0, ondisk = 0; int nf = 0, nd = 0;
    for (const QString &l : items) {
        if (!l.startsWith('/')) continue;
        QFileInfo fi(l);
        if (fi.isDir() && !fi.isSymLink()) {
            nd++;
            QDirIterator it(l, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            while (it.hasNext()) { it.next(); if (it.fileInfo().isDir()) nd++; else { nf++; size += it.fileInfo().size(); ondisk += (it.fileInfo().size() + 4095) / 4096 * 4096; } }
            nd--;                               /* (the folder itself) */
        } else { size += fi.size(); ondisk += (fi.size() + 4095) / 4096 * 4096; }
    }
    if (one) {
        QFileInfo fi(first);
        f->addRow(fi.isDir() ? "Type:" : "Type of file:", new QLabel(shns_type(first)));
        if (fi.isFile()) {
            std::vector<ShApp> apps = shx_apps(shx_mime_of(first));
            f->addRow("Opens with:", new QLabel(apps.empty() ? QString("Unknown application") : apps[0].name));
        }
        f->addRow("Location:", new QLabel(first.startsWith('/') ? shx_win(fi.absolutePath()) : QString()));
    } else {
        QString loc = shns_parent(first);
        bool same = true; for (const QString &l : items) if (shns_parent(l) != loc) same = false;
        f->addRow("Location:", new QLabel(same ? "All in " + shx_win(loc) : QString("Various folders")));
    }
    if (first.startsWith('/')) {
        f->addRow("Size:", new QLabel(shx_bytes(size)));
        f->addRow("Size on disk:", new QLabel(shx_bytes(ondisk)));
        if (!one || QFileInfo(first).isDir()) f->addRow("Contains:", new QLabel(QString("%1 Files, %2 Folders").arg(nf).arg(nd + (one ? 0 : 0))));
    }
    if (one && first.startsWith('/')) {
        QFileInfo fi(first);
        QString fmt = "dddd, MMMM d, yyyy, h:mm:ss AP";
        QLocale en(QLocale::English);
        f->addRow("Created:", new QLabel(en.toString(fi.birthTime().isValid() ? fi.birthTime() : fi.metadataChangeTime(), fmt)));
        f->addRow("Modified:", new QLabel(en.toString(fi.lastModified(), fmt)));
        f->addRow("Accessed:", new QLabel(en.toString(fi.lastRead(), fmt)));
        QHBoxLayout *at = new QHBoxLayout;
        QCheckBox *ro = new QCheckBox("Read-only"), *hid = new QCheckBox("Hidden");
        ro->setChecked(!fi.isWritable()); hid->setChecked(fi.isHidden());
        ro->setEnabled(false); hid->setEnabled(false);
        at->addWidget(ro); at->addWidget(hid); at->addStretch();
        f->addRow("Attributes:", at);
    }
    tabs->addTab(gen, "General");
    vl->addWidget(tabs);
    QDialogButtonBox *bb = new QDialogButtonBox(QDialogButtonBox::Close);
    QObject::connect(bb, &QDialogButtonBox::rejected, dlg, &QDialog::close);
    vl->addWidget(bb);
    dlg->resize(380, 460);
    dlg->show();
}

/* ---------------------------------------------------------------- IContextMenu / IContextMenu2 / IContextMenu3:
   QueryContextMenu, InvokeCommand, GetCommandString, HandleMenuMsg, HandleMenuMsg2 */
static bool shx_clip_has_files(void) { bool c; return !shx_clip_items(&c).isEmpty(); }
static void ctx_add(ShX *x, vb_i32 hmenu, int &pos, vb_u32 idfirst, vb_u32 idlast, const QString &verb, const QString &text,
                    const QString &help, vb_u32 state = 0, vb_i32 sub = 0)
{
    AMenu *m = amenu_of(hmenu);
    if (!m) return;
    AMItem it;
    if (verb == "-") {
        if (pos == 0 || (pos <= (int)m->items.size() && pos > 0 && (m->items[(size_t)pos - 1].type & 0x800))) return;   /* (no separator first or twice) */
        it.type = 0x800;
    } else {
        vb_u32 off = (vb_u32)x->verbs.size();
        if (idfirst + off > idlast) return;
        it.id = idfirst + off; it.text = text; it.state = state; it.sub = sub;
        x->verbs.push_back(verb); x->helps.push_back(help);
    }
    if (pos > (int)m->items.size()) pos = (int)m->items.size();
    m->items.insert(m->items.begin() + pos, it);
    pos++;
}
static vb_i32 ctx_QueryContextMenu(void *t, vb_i64 hmenu, vb_i64 index, vb_i64 idfirst, vb_i64 idlast, vb_i64 flags)
{
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    ShX *x = s->x;
    x->verbs.clear(); x->helps.clear();
    x->idfirst = (vb_u32)idfirst;
    if (!amenu_of((vb_i32)hmenu)) return SHNS_INVALIDARG;
    int pos = index < 0 ? 0 : (int)index;
    vb_u32 fl = (vb_u32)flags, first = (vb_u32)idfirst, last = (vb_u32)idlast;
    if (fl & 0x8) return 0;                     /* CMF_NOVERBS */
    const QStringList &items = x->items;
    bool fs = !items.isEmpty(), dirs = true, files = true;
    for (const QString &l : items) {
        if (!l.startsWith('/')) fs = false;
        bool d = QFileInfo(l).isDir() || l.startsWith("::");
        if (d) files = false; else dirs = false;
    }
    vb_u32 def = (fl & 0x20) ? 0 : 0x1000;      /* CMF_NODEFAULT: no default item */
    bool background = items.isEmpty() && !x->target.isEmpty();
    if (background) {                           /* (the menu of a folder's background) */
        ctx_add(x, (vb_i32)hmenu, pos, first, last, "paste", "&Paste", "Inserts the items you have copied or cut into the selected location.", shx_clip_has_files() ? 0 : 3);
        ctx_add(x, (vb_i32)hmenu, pos, first, last, "-", "", "");
        ctx_add(x, (vb_i32)hmenu, pos, first, last, "properties", "P&roperties", "Displays the properties of the selected items.");
        return (vb_i32)x->verbs.size();
    }
    ctx_add(x, (vb_i32)hmenu, pos, first, last, "open", "&Open", "Opens the selected item.", def);
    if (fl & 0x1) return (vb_i32)x->verbs.size();   /* CMF_DEFAULTONLY */
    if (fs && files && items.size() == 1) {     /* Open with: the applications of its type */
        std::vector<ShApp> apps = shx_apps(shx_mime_of(items[0]));
        if (apps.size() > 1) {
            vb_i32 sub = amenu_new(true);
            int sp = 0;
            for (const ShApp &a : apps) ctx_add(x, sub, sp, first, last, "openwith:" + a.id, a.name, "Opens the item with " + a.name + ".");
            ctx_add(x, (vb_i32)hmenu, pos, first, last, "", "Open wit&h", "Opens the item with the program you choose.", 0, sub);
        }
    }
    if (fs) {
        ctx_add(x, (vb_i32)hmenu, pos, first, last, "-", "", "");
        ctx_add(x, (vb_i32)hmenu, pos, first, last, "cut", "Cu&t", "Removes the selected items and copies them onto the Clipboard.");
        ctx_add(x, (vb_i32)hmenu, pos, first, last, "copy", "&Copy", "Copies the selected items to the Clipboard. To put them in the new location, use the Paste command.");
        if (dirs && items.size() == 1)
            ctx_add(x, (vb_i32)hmenu, pos, first, last, "paste", "&Paste", "Inserts the items you have copied or cut into the selected location.", shx_clip_has_files() ? 0 : 3);
        if (fl & 0x100) ctx_add(x, (vb_i32)hmenu, pos, first, last, "copyaspath", "Copy as path", "Copies the path of the selected items to the Clipboard.");   /* CMF_EXTENDEDVERBS */
        ctx_add(x, (vb_i32)hmenu, pos, first, last, "-", "", "");
        ctx_add(x, (vb_i32)hmenu, pos, first, last, "link", "Create &shortcut", "Creates shortcuts to the selected items.");
        ctx_add(x, (vb_i32)hmenu, pos, first, last, "delete", "&Delete", "Deletes the selected items.");
        if (fl & 0x10) ctx_add(x, (vb_i32)hmenu, pos, first, last, "rename", "Rena&me", "Renames the selected item.", items.size() == 1 ? 0 : 3);   /* CMF_CANRENAME */
    }
    ctx_add(x, (vb_i32)hmenu, pos, first, last, "-", "", "");
    ctx_add(x, (vb_i32)hmenu, pos, first, last, "properties", "P&roperties", "Displays the properties of the selected items.");
    return (vb_i32)x->verbs.size();             /* MAKE_HRESULT(SEVERITY_SUCCESS, 0, the largest offset + 1) */
}
static void ctx_do(ShX *x, const QString &verb, vb_i32 hwnd, bool noui)
{
    const QStringList &items = x->items;
    vb_u32 quiet = noui ? 0x10 | 0x400 : 0;
    if (verb == "open") shx_open(items);
    else if (verb.startsWith("openwith:")) {
        QString id = verb.mid(9);
        for (const ShApp &a : shx_apps(shx_mime_of(items.value(0)))) if (a.id == id) { shx_launch(a, items); break; }
    } else if (verb == "cut" || verb == "copy") shx_clip_put(items, verb == "cut");
    else if (verb == "copyaspath") {
        QStringList w; for (const QString &l : items) w << "\"" + shx_win(l) + "\"";
        QGuiApplication::clipboard()->setText(w.join("\r\n"));
    } else if (verb == "paste") {
        QString dir = items.isEmpty() ? x->target : items[0];
        if (dir == "::desktop") dir = shns_fspath(dir);
        bool cut = false;
        QStringList src = shx_clip_items(&cut);
        if (src.isEmpty() || !dir.startsWith('/')) return;
        std::vector<ShFileOp> ops{ { cut ? 1 : 2, src, dir, QString(), 0 } };
        bool ab;
        shx_perform(ops, 0x40 | quiet, hwnd, &ab);
        if (cut && !ab) QGuiApplication::clipboard()->clear();
    } else if (verb == "link") {
        for (const QString &l : items) {
            QFileInfo fi(l);
            QString dir = fi.absolutePath(), n = fi.fileName() + " - Shortcut";
            int k = 2; while (QFileInfo::exists(dir + "/" + n) || QFileInfo(dir + "/" + n).isSymLink()) n = QString("%1 - Shortcut (%2)").arg(fi.fileName()).arg(k++);
            if (QFile::link(l, dir + "/" + n)) shx_notify(0x2, dir + "/" + n);
        }
    } else if (verb == "delete") {
        std::vector<ShFileOp> ops{ { 3, items, QString(), QString(), 0 } };
        bool ab;
        shx_perform(ops, 0x40 | quiet, hwnd, &ab);
    } else if (verb == "properties") shx_properties(items.isEmpty() ? QStringList{ x->target } : items, hwnd);
    /* rename: the program edits the name (Explorer does it in its view; ucShellBrowse: LVM_EDITLABEL) */
}
/* InvokeCommand(pici): CMINVOKECOMMANDINFO(EX) - cbSize, fMask, hwnd, lpVerb (an offset or an ANSI verb), ...,
   lpVerbW at 40 (CMIC_MASK_UNICODE 0x4000) */
static vb_i32 ctx_InvokeCommand(void *t, vb_i64 pici)
{
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    const unsigned char *c = (const unsigned char *)vb_ptr_try(pici, 16);
    if (!c && (vb_u64)pici > 0xFFFFFFFFull) c = (const unsigned char *)(intptr_t)pici;
    if (!c) return SHNS_INVALIDARG;
    vb_u32 cb, mask; vb_i32 hwnd, verb;
    memcpy(&cb, c, 4); memcpy(&mask, c + 4, 4); memcpy(&hwnd, c + 8, 4); memcpy(&verb, c + 12, 4);
    QString v;
    if (((vb_u32)verb & 0xFFFF0000u) == 0) {
        if ((size_t)(vb_u32)verb >= s->x->verbs.size()) return SHNS_INVALIDARG;
        v = s->x->verbs[(size_t)(vb_u32)verb];
    } else if ((mask & 0x4000) && cb >= 44) {
        const unsigned char *e = (const unsigned char *)vb_ptr_try(pici, (vb_i32)cb);
        vb_i32 w = 0; if (e) memcpy(&w, e + 40, 4);
        v = shx_wstr(w);
    } else v = am_astr_at(verb);
    v = v.toLower();
    if (v.isEmpty()) return SHNS_INVALIDARG;
    if (v == "runas" || v == "edit" || v == "print") v = "open";
    ctx_do(s->x, v, hwnd, (mask & 0x400) != 0);   /* CMIC_MASK_FLAG_NO_UI */
    return SHNS_OK;
}
/* GetCommandString(idCmd, uType, pReserved, pszName, cchMax): GCS_VERBA 0, HELPTEXTA 1, VALIDATEA 2, VERBW 4,
   HELPTEXTW 5, VALIDATEW 6 */
static vb_i32 ctx_GetCommandString(void *t, vb_i64 id, vb_i64 type, vb_i64 res, vb_i64 psz, vb_i64 cch)
{
    (void)res;
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    if (id < 0 || (size_t)id >= s->x->verbs.size() || s->x->verbs[(size_t)id].isEmpty()) return SHNS_INVALIDARG;
    QString v = s->x->verbs[(size_t)id].startsWith("openwith:") ? QString("openwith") : s->x->verbs[(size_t)id];
    switch (type & 7) {
    case 0: shx_aput(psz, cch, v); return SHNS_OK;
    case 4: shx_wput(psz, cch, v); return SHNS_OK;
    case 1: shx_aput(psz, cch, s->x->helps[(size_t)id]); return SHNS_OK;
    case 5: shx_wput(psz, cch, s->x->helps[(size_t)id]); return SHNS_OK;
    case 2: case 6: return SHNS_OK;
    }
    return SHNS_INVALIDARG;
}
static vb_i32 ctx_HandleMenuMsg(void *t, vb_i64 m, vb_i64 w, vb_i64 l) { (void)t; (void)m; (void)w; (void)l; return SHNS_OK; }
static vb_i32 ctx_HandleMenuMsg2(void *t, vb_i64 m, vb_i64 w, vb_i64 l, vb_i32 *r) { (void)t; (void)m; (void)w; (void)l; if (r) *r = 0; return SHNS_OK; }
static void *const ctx_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)ctx_QueryContextMenu, (void *)ctx_InvokeCommand, (void *)ctx_GetCommandString,
    (void *)ctx_HandleMenuMsg, (void *)ctx_HandleMenuMsg2,
};

/* ---------------------------------------------------------------- IExtractIconW / A: GetIconLocation(uFlags,
   szIconFile, cchMax, piIndex, pwFlags), Extract(pszFile, nIconIndex, phiconLarge, phiconSmall, nIconSize) - the
   icon of the system image lists (GIL_NOTFILENAME | GIL_DONTCACHE: Extract makes it) */
static vb_i32 xic_GetIconLocationW(void *t, vb_i64 fl, vb_i64 psz, vb_i64 cch, vb_i32 *idx, vb_u32 *flags)
{
    (void)fl;
    ShNs *s = shns_of(t);
    if (!shx_has(s) || s->x->items.isEmpty()) return SHNS_FAIL;
    shx_wput(psz, cch, "*");
    if (idx) *idx = shns_sysicon(s->x->items[0], false);
    if (flags) *flags = 0x8 | 0x10;
    return SHNS_OK;
}
static vb_i32 xic_GetIconLocationA(void *t, vb_i64 fl, vb_i64 psz, vb_i64 cch, vb_i32 *idx, vb_u32 *flags)
{
    (void)fl;
    ShNs *s = shns_of(t);
    if (!shx_has(s) || s->x->items.isEmpty()) return SHNS_FAIL;
    shx_aput(psz, cch, "*");
    if (idx) *idx = shns_sysicon(s->x->items[0], false);
    if (flags) *flags = 0x8 | 0x10;
    return SHNS_OK;
}
static vb_i32 xic_Extract(void *t, vb_i64 file, vb_i64 index, vb_i32 *large, vb_i32 *small, vb_i64 size)
{
    (void)file; (void)index;
    ShNs *s = shns_of(t);
    if (!shx_has(s) || s->x->items.isEmpty()) return SHNS_FAIL;
    QIcon ic = shns_icon_loc(s->x->items[0]);
    int lg = (int)(size & 0xFFFF), sm = (int)((size >> 16) & 0xFFFF);
    if (lg <= 0) lg = 32;
    if (sm <= 0) sm = 16;
    if (large) *large = icon_new(ic.pixmap(lg, lg).toImage().convertToFormat(QImage::Format_ARGB32));
    if (small) *small = icon_new(ic.pixmap(sm, sm).toImage().convertToFormat(QImage::Format_ARGB32));
    return SHNS_OK;
}
static void *const xicw_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)xic_GetIconLocationW, (void *)xic_Extract };
static void *const xica_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)xic_GetIconLocationA, (void *)xic_Extract };

/* ---------------------------------------------------------------- IDropTarget of a folder: DragEnter(pDataObj,
   grfKeyState, pt, pdwEffect), DragOver, DragLeave, Drop - the shell's: a move in one file system, a copy else
   (Ctrl: copy, Shift: move, Ctrl+Shift / Alt: a shortcut); Drop does it */
static vb_u32 dtg_effect(const QString &folder, const QStringList &src, vb_u32 keys, vb_u32 allowed)
{
    if (src.isEmpty() || !folder.startsWith('/')) return 0;
    vb_u32 want;
    if ((keys & 0xC) == 0xC || (keys & 0x20)) want = 4;   /* MK_CONTROL | MK_SHIFT, MK_ALT: DROPEFFECT_LINK */
    else if (keys & 0x8) want = 1;              /* MK_CONTROL: COPY */
    else if (keys & 0x4) want = 2;              /* MK_SHIFT: MOVE */
    else {
        QStorageInfo a(folder), b(QFileInfo(src[0]).absolutePath());
        want = a.rootPath() == b.rootPath() ? 2 : 1;
    }
    for (const QString &s : src) if (QDir::cleanPath(s) == QDir::cleanPath(folder) || QFileInfo(s).absolutePath() == QDir::cleanPath(folder)) if (want == 2) return 0;
    if (!(allowed & want)) want = (allowed & 1) ? 1 : (allowed & 2) ? 2 : (allowed & 4) ? 4 : 0;
    return want;
}
static QString dtg_folder(ShNs *s) { QString f = shx_has(s) && !s->x->items.isEmpty() ? s->x->items[0] : QString(); return f == "::desktop" ? shns_fspath(f) : f; }
static vb_i32 dtg_DragEnter(void *t, void *dobj, vb_i64 keys, vb_i64 x, vb_i64 y, vb_u32 *eff)
{
    (void)x; (void)y;
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    s->x->scope = shx_items_of(dobj);
    if (eff) *eff = dtg_effect(dtg_folder(s), s->x->scope, (vb_u32)keys, *eff);
    return SHNS_OK;
}
static vb_i32 dtg_DragOver(void *t, vb_i64 keys, vb_i64 x, vb_i64 y, vb_u32 *eff)
{
    (void)x; (void)y;
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    if (eff) *eff = dtg_effect(dtg_folder(s), s->x->scope, (vb_u32)keys, *eff);
    return SHNS_OK;
}
static vb_i32 dtg_DragLeave(void *t) { ShNs *s = shns_of(t); if (shx_has(s)) s->x->scope.clear(); return SHNS_OK; }
static vb_i32 dtg_Drop(void *t, void *dobj, vb_i64 keys, vb_i64 x, vb_i64 y, vb_u32 *eff)
{
    (void)x; (void)y;
    ShNs *s = shns_of(t);
    if (!shx_has(s)) return SHNS_FAIL;
    QStringList src = shx_items_of(dobj);
    if (src.isEmpty()) src = s->x->scope;
    QString folder = dtg_folder(s);
    vb_u32 e = dtg_effect(folder, src, (vb_u32)keys, eff ? *eff : 7);
    if (eff) *eff = e;
    if (!e) return SHNS_OK;
    if (e == 4) {
        for (const QString &l : src) { QString n = folder + "/" + QFileInfo(l).fileName() + " - Shortcut"; if (QFile::link(l, n)) shx_notify(0x2, n); }
        return SHNS_OK;
    }
    std::vector<ShFileOp> ops{ { e == 2 ? 1 : 2, src, folder, QString(), 0 } };
    bool ab;
    shx_perform(ops, 0x40, 0, &ab);
    if (eff && ab) *eff = 0;
    return SHNS_OK;
}
static void *const dtg_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)dtg_DragEnter, (void *)dtg_DragOver, (void *)dtg_DragLeave, (void *)dtg_Drop,
};

/* ---------------------------------------------------------------- LocalThumbnailCache (IThumbnailCache) and
   ISharedBitmap: the thumbnails of shth_get / the pictures (GetThumbnail(item, cxy, WTS_ flags, ppv, pOutFlags, pID)),
   WTS_E_FAILEDEXTRACTION for a file without one, as Windows (ucShellBrowse then uses the icon) */
static vb_i32 shx_hbitmap(const QImage &im)
{
    GdiObj o; o.type = 3; o.bmp = new_bitmap(im.width(), im.height()); o.bmp->img = im.convertToFormat(QImage::Format_ARGB32);
    return gdi_new(o);
}
static vb_i32 tc_GetThumbnail(void *t, void *item, vb_i64 cxy, vb_i64 flags, void **pp, vb_u32 *outfl, unsigned char *id)
{
    (void)t;
    if (pp) *pp = nullptr;
    QStringList l = shx_items_of(item);
    if (l.isEmpty()) return SHNS_INVALIDARG;
    QString f = l[0];
    int side = (int)std::max<vb_i64>(16, std::min<vb_i64>(cxy, 1024));
    QImage im;
    if (QFileInfo(f).isFile()) {
        im = shth_get(f, side, true);
        if (im.isNull()) {
            QImageReader r(f);
            if (r.canRead() && r.size().isValid() && (qint64)r.size().width() * r.size().height() < 40000000LL) {
                QSize z = r.size(); if (z.width() > side || z.height() > side) z.scale(side, side, Qt::KeepAspectRatio); r.setScaledSize(z);
                im = r.read();
            }
        }
        if (im.isNull() && !(flags & 1)) im = shth_get(f, side, false);   /* (not WTS_INCACHEONLY) */
    }
    if (im.isNull()) return (vb_i32)0x8004B200;   /* WTS_E_FAILEDEXTRACTION */
    if ((im.width() > side || im.height() > side) || ((flags & 0x40) && im.width() < side && im.height() < side))
        im = im.scaled(side, side, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    if (outfl) *outfl = 2;                      /* WTS_CACHED */
    if (id) { memset(id, 0, 16); QByteArray h = QCryptographicHash::hash(f.toUtf8(), QCryptographicHash::Md5); memcpy(id, h.constData(), 16); }
    vb_i32 hr = shx_give(SHNS_SBMP, QStringList{ f }, pp);
    if (!hr) { ShNs *b = shns_of(*pp); b->x->hwnd = shx_hbitmap(im); b->x->rc = QRect(0, 0, im.width(), im.height()); }
    return hr;
}
static vb_i32 sb_GetSharedBitmap(void *t, vb_i32 *phbm) { ShNs *s = shns_of(t); if (!phbm) return SHNS_POINTER; *phbm = shx_has(s) ? s->x->hwnd : 0; return *phbm ? SHNS_OK : SHNS_FAIL; }
static vb_i32 sb_GetSize(void *t, vb_i32 *sz) { ShNs *s = shns_of(t); if (!sz || !shx_has(s)) return SHNS_POINTER; sz[0] = s->x->rc.width(); sz[1] = s->x->rc.height(); return SHNS_OK; }
static vb_i32 sb_GetFormat(void *t, vb_i32 *f) { (void)t; if (f) *f = 2; return SHNS_OK; }   /* WTSAT_ARGB */
static vb_i32 sb_InitializeBitmap(void *t, vb_i64 hbm, vb_i64 at) { (void)at; ShNs *s = shns_of(t); if (shx_has(s)) s->x->hwnd = (vb_i32)hbm; return SHNS_OK; }
static vb_i32 sb_Detach(void *t, vb_i32 *phbm) { ShNs *s = shns_of(t); if (!phbm || !shx_has(s)) return SHNS_POINTER; *phbm = s->x->hwnd; s->x->hwnd = 0; return SHNS_OK; }
static void *const tc_vtbl[] = { (void *)shns_qi, (void *)shns_addref, (void *)shns_release, (void *)tc_GetThumbnail, (void *)shns_notimpl /* GetThumbnailByID */ };
static void *const sb_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)sb_GetSharedBitmap, (void *)sb_GetSize, (void *)sb_GetFormat, (void *)sb_InitializeBitmap, (void *)sb_Detach,
};

/* ---------------------------------------------------------------- the view of a folder (BHID_SFViewObject,
   CreateViewObject): IShellView, IFolderView, IColumnManager - the columns Explorer shows for it (Windows 7: Name,
   Date modified, Type, Size; Computer: Name, Type; a search: and the folder) and all those it has */
static QList<int> shv_columns(const QString &loc, bool all)
{
    QList<int> r;
    int n = (int)(sizeof shps / sizeof shps[0]);
    if (all) { for (int i = 0; i < n; i++) if (shps[i].column) r << i; return r; }
    if (loc == "::computer" || loc == "::desktop" || loc == "::libraries") return { 0, 2 };
    if (loc.startsWith("::search/")) return { 0, 3, 2, 1, 10 };
    return { 0, 3, 2, 1 };
}
static vb_i32 shx_view(const QString &loc, void **pp) { return shx_give(SHNS_VIEW, QStringList{ loc }, pp); }
static QString shv_loc(void *t) { ShNs *s = shns_of(t); return shx_has(s) && !s->x->items.isEmpty() ? s->x->items[0] : QString(); }
static vb_i32 cm_GetColumnCount(void *t, vb_i64 flags, vb_u32 *n)
{
    if (n) *n = (vb_u32)shv_columns(shv_loc(t), (flags & 3) == 1).size();   /* CM_ENUM_ALL 1, CM_ENUM_VISIBLE 2 */
    return SHNS_OK;
}
static vb_i32 cm_GetColumns(void *t, vb_i64 flags, unsigned char *keys, vb_i64 n)
{
    QList<int> c = shv_columns(shv_loc(t), (flags & 3) == 1);
    if (!keys) return SHNS_POINTER;
    for (vb_i64 i = 0; i < n && i < c.size(); i++) shps_key(c[(int)i], keys + 20 * i);
    return SHNS_OK;
}
/* CM_COLUMNINFO: cbSize, dwMask, dwState, uWidth, uDefaultWidth, uIdealWidth, wszName[80] */
static vb_i32 cm_GetColumnInfo(void *t, const unsigned char *key, unsigned char *ci)
{
    int i = key ? shps_find(key) : -1;
    if (i < 0 || !ci) return SHNS_INVALIDARG;
    vb_u32 mask; memcpy(&mask, ci + 4, 4);
    vb_u32 st = shv_columns(shv_loc(t), false).contains(i) ? 1 : 0;   /* CM_STATE_VISIBLE */
    vb_u32 w = (vb_u32)shps[i].width * 7;
    if (mask & 2) memcpy(ci + 8, &st, 4);
    if (mask & 4) memcpy(ci + 12, &w, 4);
    if (mask & 8) memcpy(ci + 16, &w, 4);
    if (mask & 0x10) memcpy(ci + 20, &w, 4);
    if (mask & 1) wstr_put((vb_wchar *)(ci + 24), 80, QString(shps[i].disp));
    return SHNS_OK;
}
static vb_i32 cm_ok2(void *t, const void *a, const void *b) { (void)t; (void)a; (void)b; return SHNS_OK; }
static void *const cm_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)cm_ok2 /* SetColumnInfo */, (void *)cm_GetColumnInfo, (void *)cm_GetColumnCount, (void *)cm_GetColumns, (void *)cm_ok2 /* SetColumns */,
};
static vb_i32 fv_GetFolder(void *t, const void *riid, void **pp) { (void)riid; QString l = shv_loc(t); return l.isEmpty() ? SHNS_FAIL : shns_give_loc(SHNS_FOLDER, l, pp); }
static vb_i32 fv_GetCurrentViewMode(void *t, vb_u32 *m) { (void)t; if (m) *m = 4; return SHNS_OK; }   /* FVM_DETAILS */
static vb_i32 fv_ItemCount(void *t, vb_i64 fl, vb_i32 *n) { (void)fl; if (n) *n = shns_children(shv_loc(t)).size(); return SHNS_OK; }
static void *const fv_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)fv_GetCurrentViewMode, (void *)shps_ok /* SetCurrentViewMode */, (void *)fv_GetFolder, (void *)shns_notimpl /* Item */,
    (void *)fv_ItemCount, (void *)shns_notimpl /* Items */, (void *)shns_notimpl /* GetSelectionMarkedItem */,
    (void *)shns_notimpl /* GetFocusedItem */, (void *)shns_notimpl /* GetItemPosition */, (void *)shns_notimpl /* GetSpacing */,
    (void *)shns_notimpl /* GetDefaultSpacing */, (void *)shns_notimpl /* GetAutoArrange */, (void *)shns_notimpl /* SelectItem */,
    (void *)shns_notimpl /* SelectAndPositionItems */,
};
static vb_i32 sv_GetItemObject(void *t, vb_i64 what, const void *riid, void **pp)
{
    (void)what;
    QString l = shv_loc(t);
    vb_i32 hr = shx_ui_object(QStringList(), riid, pp);
    if (!hr && shns_guid(riid, "{000214E4-0000-0000-C000-000000000046}")) { ShNs *c = shns_of(*pp); c->x->target = l; }
    return hr;
}
static void *const sv_vtbl[] = {
    (void *)shns_qi, (void *)shns_addref, (void *)shns_release,
    (void *)shns_notimpl /* GetWindow */, (void *)shns_notimpl /* ContextSensitiveHelp */, (void *)shns_notimpl /* TranslateAccelerator */,
    (void *)shns_notimpl /* EnableModeless */, (void *)shns_notimpl /* UIActivate */, (void *)shps_ok /* Refresh */,
    (void *)shns_notimpl /* CreateViewWindow */, (void *)shns_notimpl /* DestroyViewWindow */, (void *)shns_notimpl /* GetCurrentInfo */,
    (void *)shns_notimpl /* AddPropertySheetPages */, (void *)shns_notimpl /* SaveViewState */, (void *)shns_notimpl /* SelectItem */,
    (void *)sv_GetItemObject,
};

/* IShellFolder2 of a place: its columns (all the column properties, as the view's IColumnManager has them) */
static QString sf2_loc(void *t) { ShNs *s = shns_of(t); return shns_is_path(s) ? *s->path : QString(); }
static vb_i32 sf2_GetDefaultColumn(void *t, vb_i64 res, vb_u32 *sort, vb_u32 *disp) { (void)t; (void)res; if (sort) *sort = 0; if (disp) *disp = 0; return SHNS_OK; }
static vb_i32 sf2_GetDefaultColumnState(void *t, vb_i64 col, vb_u32 *flags)
{
    QList<int> c = shv_columns(sf2_loc(t), true);
    if (col < 0 || col >= c.size()) return SHNS_INVALIDARG;
    if (flags) *flags = shps[c[(int)col]].colstate;
    return SHNS_OK;
}
static vb_i32 sf2_MapColumnToSCID(void *t, vb_i64 col, unsigned char *scid)
{
    QList<int> c = shv_columns(sf2_loc(t), true);
    if (!scid) return SHNS_POINTER;
    if (col < 0 || col >= c.size()) return SHNS_FAIL;
    shps_key(c[(int)col], scid);
    return SHNS_OK;
}
/* GetDetailsEx(pidl, pscid, pv): the value as a VARIANT (a date as VT_DATE, a size as VT_R8: VB6's types) */
static vb_i32 sf2_GetDetailsEx(void *t, vb_i64 pidl, const unsigned char *scid, unsigned char *v)
{
    (void)t;
    const char *p = pidl ? vb_pidl_path((vb_i32)pidl) : nullptr;
    int i = scid ? shps_find(scid) : -1;
    if (!v) return SHNS_POINTER;
    memset(v, 0, 16);
    if (!p || i < 0) return SHNS_FAIL;
    shps_value(QString::fromUtf8(p), i, v);
    vb_u16 vt; memcpy(&vt, v, 2);
    if (vt == 64) { vb_i64 ft; memcpy(&ft, v + 8, 8); double d = (ft / 10000.0 - 11644473600000.0) / 86400000.0 + 25569.0; vt = 7; memcpy(v, &vt, 2); memcpy(v + 8, &d, 8); }
    else if (vt == 21 || vt == 20) { vb_i64 n; memcpy(&n, v + 8, 8); double d = (double)n; vt = 5; memcpy(v, &vt, 2); memcpy(v + 8, &d, 8); }
    else if (vt == 19) { vt = 3; memcpy(v, &vt, 2); }
    else if (vt == 31) vt = 8, memcpy(v, &vt, 2);
    return vt ? SHNS_OK : SHNS_FAIL;
}
/* GetDetailsOf(pidl, iColumn, psd): SHELLDETAILS (fmt, cxChar, STRRET) - the heading (pidl 0) or the text */
static vb_i32 sf2_GetDetailsOf(void *t, vb_i64 pidl, vb_i64 col, unsigned char *sd)
{
    QList<int> c = shv_columns(sf2_loc(t), true);
    if (!sd) return SHNS_POINTER;
    if (col < 0 || col >= c.size()) return SHNS_FAIL;
    int i = c[(int)col];
    QString text;
    if (!pidl) text = shps[i].disp;
    else {
        const char *p = vb_pidl_path((vb_i32)pidl);
        unsigned char v[16];
        shps_value(p ? QString::fromUtf8(p) : QString(), i, v);
        text = shps_var_text(i, v);
    }
    vb_i32 fmt = shps[i].disptype == 1 ? 1 : 0, cx = shps[i].width;   /* LVCFMT_RIGHT for numbers */
    memcpy(sd, &fmt, 4); memcpy(sd + 4, &cx, 4);
    memset(sd + 8, 0, 8);
    vb_i32 b = shns_bstr(text); memcpy(sd + 12, &b, 4);   /* STRRET_WSTR */
    return SHNS_OK;
}
/* the slots of the vtables of these objects (com.c vb_ownif_nslots: a *vtbl call past them is E_NOTIMPL) */
static int shx_nslots(void *p)
{
    if (!p || !shns_live.count(p)) return -1;
    void *const *vt = *(void *const *const *)p;
    static const struct { void *const *v; size_t n; } t[] = {
        { kfm_vtbl, sizeof kfm_vtbl / sizeof kfm_vtbl[0] }, { kf_vtbl, sizeof kf_vtbl / sizeof kf_vtbl[0] },
        { si_vtbl, sizeof si_vtbl / sizeof si_vtbl[0] }, { sif_vtbl, sizeof sif_vtbl / sizeof sif_vtbl[0] },
        { esi_vtbl, sizeof esi_vtbl / sizeof esi_vtbl[0] }, { ps_vtbl, sizeof ps_vtbl / sizeof ps_vtbl[0] },
        { sf_vtbl, sizeof sf_vtbl / sizeof sf_vtbl[0] }, { qi_vtbl, sizeof qi_vtbl / sizeof qi_vtbl[0] },
        { ddh_vtbl, sizeof ddh_vtbl / sizeof ddh_vtbl[0] }, { psys_vtbl, sizeof psys_vtbl / sizeof psys_vtbl[0] },
        { pdl_vtbl, sizeof pdl_vtbl / sizeof pdl_vtbl[0] }, { pd_vtbl, sizeof pd_vtbl / sizeof pd_vtbl[0] },
        { petl_vtbl, sizeof petl_vtbl / sizeof petl_vtbl[0] }, { pet_vtbl, sizeof pet_vtbl / sizeof pet_vtbl[0] },
    };
    for (auto &e : t) if (e.v == vt) return (int)e.n;
    return shx_nslots_x(vt);
}

/* ---------------------------------------------------------------- the UI objects of places (GetUIObjectOf,
   BindToHandler BHID_SFUIObject): IContextMenu(2, 3), IDataObject, IDropTarget, IExtractIcon(W, A), IQueryInfo */
static vb_i32 shx_ui_object(const QStringList &items, const void *riid, void **pp)
{
    if (!pp) return SHNS_POINTER;
    *pp = nullptr;
    if (shns_guid(riid, "{000214E4-0000-0000-C000-000000000046}") || shns_guid(riid, "{000214F4-0000-0000-C000-000000000046}") ||
        shns_guid(riid, "{BCFCE0A0-EC17-11D0-8D10-00A0C90F2719}"))
        return shx_give(SHNS_CTX, items, pp);
    if (shns_guid(riid, "{0000010E-0000-0000-C000-000000000046}")) return shx_give(SHNS_DOBJ, items, pp);
    if (shns_guid(riid, "{00000122-0000-0000-C000-000000000046}")) {
        if (items.size() != 1 || !(shns_attrs(items[0]) & 0x100)) return (vb_i32)0x80004002;   /* SFGAO_DROPTARGET */
        return shx_give(SHNS_DTGT, items, pp);
    }
    if (shns_guid(riid, "{000214FA-0000-0000-C000-000000000046}")) return shx_give(SHNS_XICON, items, pp);
    if (shns_guid(riid, "{000214EB-0000-0000-C000-000000000046}")) return shx_give(SHNS_XICON, items, pp, 2);
    if (shns_guid(riid, "{00021500-0000-0000-C000-000000000046}") && items.size() == 1) return shns_give_loc(SHNS_QINFO, items[0], pp);
    return (vb_i32)0x80004002;                  /* E_NOINTERFACE */
}
/* IShellFolder.GetUIObjectOf(hwndOwner, cidl, apidl, riid, rgfReserved, ppv): the item lists of the runtime are whole
   places; a relative one (a name) is in this folder */
static vb_i32 sf_GetUIObjectOf(void *t, vb_i64 hwnd, vb_i64 cidl, const vb_i32 *apidl, const void *riid, vb_u32 *res, void **ppv)
{
    (void)hwnd; (void)res;
    ShNs *s = shns_of(t);
    QStringList items;
    for (vb_i64 i = 0; apidl && i < cidl && i < 4096; i++) {
        const char *p = vb_pidl_path(apidl[i]);
        if (!p) continue;
        QString l = QString::fromUtf8(p);
        if (!l.startsWith('/') && !l.startsWith("::") && shns_is_path(s)) l = QDir(*s->path).filePath(l);
        items << l;
    }
    if (items.isEmpty() && cidl == 0 && shns_is_path(s)) {   /* (no items: the folder's own background objects) */
        vb_i32 hr = shx_ui_object(QStringList{ *s->path }, riid, ppv);
        if (!hr && shns_guid(riid, "{000214E4-0000-0000-C000-000000000046}")) {
            ShNs *c = shns_of(*ppv); c->x->target = *s->path; c->x->items.clear();
        }
        return hr;
    }
    return shx_ui_object(items, riid, ppv);
}

/* ---------------------------------------------------------------- the procedures */
/* an object a Declare passes: an interface pointer (ByVal IFoo) or an ObjPtr (ByVal Long) */
static QStringList shx_items_arg(vb_dllarg *a)
{
    vb_i64 v = A(a);
    if (!v) return QStringList();
    if ((vb_u64)v > 0xFFFFFFFFull) return shx_items_of((void *)(intptr_t)v);
    if (vbobj o = (vbobj)vb_ptr_try(v, 1)) { QStringList l = shx_items_obj(o); if (!l.isEmpty()) return l; }
    return shx_items_of((void *)(intptr_t)v);
}
static vb_i64 shx_out(vb_dllarg *a, int kind, const QStringList &items)   /* an object into the variable (its ObjPtr) */
{
    unsigned char *pp = (unsigned char *)vb_dllarg_ptr(a, 4);
    if (!pp) return SHNS_POINTER;
    vbobj o = vb_onew(shns_cls(kind));
    if (!o) return (vb_i32)0x8007000E;
    if (((ShNs *)o)->x) ((ShNs *)o)->x->items = items;
    vb_oaddref(o);
    vb_i32 n = vb_objptr(o, nullptr);
    memcpy(pp, &n, 4);
    vb_ownif = &dx_ownif_ops;
    return SHNS_OK;
}
/* SHGetDesktopFolder(ppshf): the IShellFolder of the Desktop - [out, retval] of oleexp (the slot of an interface
   pointer: Set psf = oleexp.SHGetDesktopFolder()) or the ByRef object of a Declare (its ObjPtr) */
static vb_i64 s_SHGetDesktopFolder(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return SHNS_INVALIDARG;
    vb_i64 hr;
    if (a[0].kind == VBD_PTR && a[0].s) {     /* (a Declare's ByRef object: its ObjPtr) */
        unsigned char *pp = (unsigned char *)vb_dllarg_ptr(&a[0], 4);
        vbobj o = pp ? shns_new_loc(SHNS_FOLDER, "::desktop") : nullptr;
        if (!o) return pp ? (vb_i32)0x8007000E : SHNS_POINTER;
        vb_oaddref(o);
        vb_i32 n = vb_objptr(o, nullptr);
        memcpy(pp, &n, 4);
        hr = SHNS_OK;
    } else {
        void **pp = (void **)vb_dllarg_ptr(&a[0], (vb_i32)sizeof(void *));
        hr = shns_give_loc(SHNS_FOLDER, "::desktop", pp);
    }
    vb_ownif = &dx_ownif_ops;
    return hr;
}
/* SHCreateShellItemArrayFromIDLists(cidl, rgpidl, ppsiItemArray) */
/* the array of PIDLs: rgpidl is LONG * in oleexp - a program that passes VarPtr(apidl(0)) to it (fafalone's
   ucShellBrowse) gives the address of a Long holding the array's address: that array then */
static const vb_i32 *shx_pidl_array(const vb_i32 *p, vb_i32 n)
{
    if (!p || n <= 0 || vb_pidl_path(p[0])) return p;
    const vb_i32 *q = (const vb_i32 *)vb_ptr_try(p[0], 4 * n);
    return q && vb_pidl_path(q[0]) ? q : p;
}
static vb_i64 s_SHCreateShellItemArrayFromIDLists(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return SHNS_INVALIDARG;
    vb_i32 n = (vb_i32)A(&a[0]);
    const vb_i32 *p = shx_pidl_array(n > 0 ? (const vb_i32 *)vb_dllarg_ptr(&a[1], 4 * n) : nullptr, n);
    QStringList items;
    for (vb_i32 i = 0; p && i < n; i++) { const char *c = vb_pidl_path(p[i]); if (c) items << QString::fromUtf8(c); }
    return shx_out(&a[2], SHNS_ARRAY, items);
}
/* SHCreateShellItemArray(pidlParent, psf, cidl, ppidl, ppsiItemArray) */
static vb_i64 s_SHCreateShellItemArray(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return SHNS_INVALIDARG;
    const char *par = A(&a[0]) ? vb_pidl_path((vb_i32)A(&a[0])) : nullptr;
    vb_i32 n = (vb_i32)A(&a[2]);
    const vb_i32 *p = shx_pidl_array(n > 0 ? (const vb_i32 *)vb_dllarg_ptr(&a[3], 4 * n) : nullptr, n);
    QStringList items;
    for (vb_i32 i = 0; p && i < n; i++) {
        const char *c = vb_pidl_path(p[i]);
        if (!c) continue;
        QString l = QString::fromUtf8(c);
        if (par && !l.startsWith('/') && !l.startsWith("::")) l = QDir(QString::fromUtf8(par)).filePath(l);
        items << l;
    }
    return shx_out(&a[4], SHNS_ARRAY, items);
}
/* SHCreateShellItemArrayFromShellItem(psi, riid, ppv), SHCreateShellItemArrayFromDataObject(pdo, riid, ppv) */
static vb_i64 s_SHCreateShellItemArrayFromShellItem(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return SHNS_INVALIDARG;
    QStringList l = shx_items_arg(&a[0]);
    if (l.isEmpty()) return SHNS_INVALIDARG;
    return shx_out(&a[2], SHNS_ARRAY, l.mid(0, 1));
}
static vb_i64 s_SHCreateShellItemArrayFromDataObject(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return SHNS_INVALIDARG;
    QStringList l = shx_items_arg(&a[0]);
    if (l.isEmpty()) { if (unsigned char *pp = (unsigned char *)vb_dllarg_ptr(&a[2], 4)) memset(pp, 0, 4); return (vb_i32)0x80004002; }
    return shx_out(&a[2], SHNS_ARRAY, l);
}
/* DragQueryFile(A / W)(hDrop, iFile, lpszFile, cch): 0xFFFFFFFF the count; the length of a name */
static vb_i64 dragqueryfile(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 2) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    vb_i32 n = vb_gsize(h);
    const unsigned char *p = h && n > 0 ? (const unsigned char *)vb_ptr_try(h, n) : nullptr;
    QStringList l = shx_dropfiles_in(p, n);
    vb_u32 i = (vb_u32)A(&a[1]);
    if (i == 0xFFFFFFFFu) return l.size();
    if (i >= (vb_u32)l.size()) return 0;
    QString w = shx_win(l[(int)i]);
    vb_i64 cch = argc > 3 ? A(&a[3]) : 0;
    if (argc > 2 && cch > 0) {
        if (wide) { vb_wchar *b = (vb_wchar *)vb_dllarg_ptr(&a[2], (vb_i32)cch * 2); if (b) wstr_put(b, (int)cch, w); }
        else put_astr(&a[2], cch, w);
    }
    return w.size();
}
static vb_i64 s_DragQueryFileA(vb_i32 argc, vb_dllarg *a) { return dragqueryfile(argc, a, false); }
static vb_i64 s_DragQueryFileW(vb_i32 argc, vb_dllarg *a) { return dragqueryfile(argc, a, true); }
static vb_i64 s_DragFinish(vb_i32, vb_dllarg *) { return 0; }
static vb_i64 s_DragQueryPoint(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    const unsigned char *p = h ? (const unsigned char *)vb_ptr_try(h, 20) : nullptr;
    unsigned char *pt = (unsigned char *)vb_dllarg_ptr(&a[1], 8);
    if (p && pt) memcpy(pt, p + 4, 8);
    return p ? 1 : 0;
}
/* OleGetClipboard(ppDataObj): the files of the desktop's clipboard as a data object ("Preferred DropEffect": a cut
   is DROPEFFECT_MOVE); OleSetClipboard(pDataObj): its files onto it; OleFlushClipboard, OleIsCurrentClipboard */
static vb_i64 o_OleGetClipboard(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return SHNS_INVALIDARG;
    bool cut = false;
    QStringList l = shx_clip_items(&cut);
    vb_i64 hr = shx_out(&a[0], SHNS_DOBJ, l);
    if (hr) return hr;
    vb_i32 n; memcpy(&n, vb_dllarg_ptr(&a[0], 4), 4);
    if (vbobj o = (vbobj)vb_ptr_try(n, 1)) {
        ShNs *s = (ShNs *)vb_oid(o);
        if (shx_has(s)) {
            vb_u32 e = cut ? 2 : 5;
            s->x->fmts[shx_cf("Preferred DropEffect")] = QByteArray((const char *)&e, 4);
            if (l.isEmpty()) { QString t = QGuiApplication::clipboard()->text(); if (!t.isEmpty()) { QByteArray b((const char *)t.utf16(), (int)t.size() * 2); b.append(2, 0); s->x->fmts[13] = b; } }
        }
    }
    return SHNS_OK;
}
static vb_i64 o_OleSetClipboard(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return SHNS_INVALIDARG;
    vb_i64 v = A(&a[0]);
    if (!v) { QGuiApplication::clipboard()->clear(); return SHNS_OK; }
    QStringList l = shx_items_arg(&a[0]);
    bool cut = false;
    vbobj o = (vb_u64)v > 0xFFFFFFFFull ? shns_object((void *)(intptr_t)v) : (vbobj)vb_ptr_try(v, 1);
    ShNs *s = o && shns_ours(vb_oid(o)) ? (ShNs *)vb_oid(o) : nullptr;
    if (shx_has(s)) {
        auto it = s->x->fmts.find(shx_cf("Preferred DropEffect"));
        if (it != s->x->fmts.end() && it->second.size() >= 4) { vb_u32 e; memcpy(&e, it->second.constData(), 4); cut = (e & 2) && !(e & 1); }
    }
    shx_clip_put(l, cut);
    return SHNS_OK;
}
static vb_i64 o_OleFlushClipboard(vb_i32, vb_dllarg *) { return SHNS_OK; }
static vb_i64 o_OleIsCurrentClipboard(vb_i32, vb_dllarg *) { return SHNS_FALSE; }

/* ---------------------------------------------------------------- drag and drop between programs (Qt's: XDND)
 * RegisterDragDrop(hwnd, pDropTarget): the window (and the viewport of a list / tree) takes the drops; the program's
 * IDropTarget (Implements) is called as OLE calls it - DragEnter(pDataObj, grfKeyState, pt.x, pt.y, pdwEffect),
 * DragOver, DragLeave, Drop - with a data object of the dragged files and the point on the screen */
static vb_u32 dnd_keys(Qt::MouseButtons b, Qt::KeyboardModifiers m)
{
    vb_u32 k = 0;
    if (b & Qt::LeftButton) k |= 1;
    if (b & Qt::RightButton) k |= 2;
    if (b & Qt::MiddleButton) k |= 0x10;
    if (m & Qt::ShiftModifier) k |= 4;
    if (m & Qt::ControlModifier) k |= 8;
    if (m & Qt::AltModifier) k |= 0x20;
    return k;
}
static vb_u32 dnd_effects(Qt::DropActions a)
{
    vb_u32 e = 0;
    if (a & Qt::CopyAction) e |= 1;
    if (a & Qt::MoveAction) e |= 2;
    if (a & Qt::LinkAction) e |= 4;
    return e;
}
static Qt::DropAction dnd_action(vb_u32 e) { return (e & 2) ? Qt::MoveAction : (e & 1) ? Qt::CopyAction : (e & 4) ? Qt::LinkAction : Qt::IgnoreAction; }
static vbvar dnd_call(vbobj target, const char *name, vb_i32 argc, vbvar *argv)
{
    static const char *const iids[] = { 0, 0, 0, 0, 0, 0 };
    vb_comcall d = { "{00000122-0000-0000-C000-000000000046}", name, 0, nullptr, 0, iids };
    vb_i32 mk = vb_mark();
    vbvar r = vb_com_call(target, &d, VBM_METHOD, argc, argv);
    vb_release(mk);
    if (vb_errpend) vb_err_clear_pending();
    return r;
}
class ShDropFilter : public QObject {
public:
    vbobj target = nullptr;
    vbobj dobj = nullptr;
    ShDropFilter(QObject *p, vbobj t) : QObject(p), target(t) { vb_oaddref(t); }
    ~ShDropFilter() override { if (dobj) vb_orelease(dobj); if (target) vb_orelease(target); }
    vb_u32 call(const char *name, QDropEvent *e, bool withdata)
    {
        QPoint g = e->position().toPoint();
        if (QWidget *w = qobject_cast<QWidget *>(parent())) g = w->mapToGlobal(g);
        vbvar av[5];
        vb_i32 n = 0;
        if (withdata) {
            if (!dobj) {
                dobj = vb_onew(shns_cls(SHNS_DOBJ));
                vb_oaddref(dobj);
                ShNs *s = (ShNs *)dobj;
                if (s->x) s->x->items = shx_mime_items(e->mimeData(), nullptr);
                QString txt = e->mimeData()->text();
                if (s->x && s->x->items.isEmpty() && !txt.isEmpty()) { QByteArray b((const char *)txt.utf16(), (int)txt.size() * 2); b.append(2, 0); s->x->fmts[13] = b; }
            }
            av[n++] = vb_v_obj(dobj);
        }
        av[n++] = vb_v_l((vb_i32)dnd_keys(e->buttons(), e->modifiers()));
        av[n++] = vb_v_l(g.x());
        av[n++] = vb_v_l(g.y());
        av[n++] = vb_v_l((vb_i32)dnd_effects(e->possibleActions()));
        dnd_call(target, name, n, av);
        return (vb_u32)vb_v2l(av[n - 1]);
    }
    bool eventFilter(QObject *o, QEvent *ev) override
    {
        (void)o;
        switch (ev->type()) {
        case QEvent::DragEnter: {
            auto *e = static_cast<QDragEnterEvent *>(ev);
            if (dobj) { vb_orelease(dobj); dobj = nullptr; }
            vb_u32 r = call("dragenter", e, true);
            e->setDropAction(dnd_action(r));
            e->accept();                        /* (the moves come, with their effects) */
            return true;
        }
        case QEvent::DragMove: {
            auto *e = static_cast<QDragMoveEvent *>(ev);
            vb_u32 r = call("dragover", e, false);
            Qt::DropAction act = dnd_action(r);
            if (act == Qt::IgnoreAction) e->ignore(); else { e->setDropAction(act); e->accept(); }
            return true;
        }
        case QEvent::DragLeave: {
            dnd_call(target, "dragleave", 0, nullptr);
            if (dobj) { vb_orelease(dobj); dobj = nullptr; }
            return true;
        }
        case QEvent::Drop: {
            auto *e = static_cast<QDropEvent *>(ev);
            vb_u32 r = call("drop", e, true);
            if (dobj) { vb_orelease(dobj); dobj = nullptr; }
            Qt::DropAction act = dnd_action(r);
            if (act == Qt::IgnoreAction) e->ignore(); else { e->setDropAction(act); e->accept(); }
            return true;
        }
        default: return false;
        }
    }
};
static std::map<vb_i32, std::vector<QPointer<ShDropFilter>>> dnd_regs;
static vb_i64 o_RegisterDragDrop(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return SHNS_INVALIDARG;
    vb_i32 h = (vb_i32)A(&a[0]);
    QWidget *w = widget_of_hwnd(h);
    if (!w) return (vb_i32)0x80040100;          /* DRAGDROP_E_INVALIDHWND */
    if (dnd_regs.count(h) && !dnd_regs[h].empty()) return (vb_i32)0x80040101;   /* DRAGDROP_E_ALREADYREGISTERED */
    vb_i64 v = A(&a[1]);
    vbobj t = nullptr;
    if (v && vb_ownif) t = vb_ownif->object((void *)(intptr_t)v);
    if (!t && v && (vb_u64)v <= 0xFFFFFFFFull) t = (vbobj)vb_ptr_try(v, 1);
    t = vb_oid(t);
    if (!t) return SHNS_INVALIDARG;
    std::vector<QPointer<ShDropFilter>> fs;
    QList<QWidget *> ws{ w };
    if (auto *sa = qobject_cast<QAbstractScrollArea *>(w)) ws << sa->viewport();
    for (QAbstractScrollArea *x : w->findChildren<QAbstractScrollArea *>()) ws << x << x->viewport();
    for (QWidget *x : ws) {
        x->setAcceptDrops(true);
        ShDropFilter *f = new ShDropFilter(x, t);
        x->installEventFilter(f);
        fs.push_back(f);
    }
    dnd_regs[h] = fs;
    return SHNS_OK;
}
static vb_i64 o_RevokeDragDrop(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 1) return SHNS_INVALIDARG;
    auto it = dnd_regs.find((vb_i32)A(&a[0]));
    if (it == dnd_regs.end()) return (vb_i32)0x80040100;   /* DRAGDROP_E_NOTREGISTERED */
    for (auto &f : it->second) if (f) delete f.data();
    dnd_regs.erase(it);
    return SHNS_OK;
}
/* DoDragDrop(pDataObj, pDropSource, dwOKEffects, pdwEffect), SHDoDragDrop(hwnd, pdtobj, pdsrc, dwEffect, pdwEffect):
   the files of the data object dragged with Qt (to this program's targets or another's, a file manager ...);
   DRAGDROP_S_DROP / DRAGDROP_S_CANCEL */
static vb_i64 dnd_run(const QStringList &items, vbobj dobj, vb_u32 ok, vb_dllarg *peff, vb_i32 hwnd)
{
    QMimeData *m = shx_mime(items, false);
    m->removeFormat("x-special/gnome-copied-files");
    ShNs *s = dobj && shns_ours(vb_oid(dobj)) ? (ShNs *)vb_oid(dobj) : nullptr;
    if (shx_has(s) && items.isEmpty()) {        /* (text the program gave) */
        auto it = s->x->fmts.find(13);
        if (it != s->x->fmts.end()) m->setText(QString::fromUtf16((const char16_t *)it->second.constData()));
    }
    QWidget *src = hwnd ? widget_of_hwnd(hwnd) : nullptr;
    if (!src) src = QApplication::widgetAt(QCursor::pos());
    if (!src) src = QApplication::activeWindow();
    if (!src) { delete m; return 0x00040101; }
    QDrag *d = new QDrag(src);
    d->setMimeData(m);
    if (!items.isEmpty()) d->setPixmap(shns_icon_loc(items[0]).pixmap(32, 32));
    Qt::DropActions acts;
    if (ok & 1) acts |= Qt::CopyAction;
    if (ok & 2) acts |= Qt::MoveAction;
    if (ok & 4) acts |= Qt::LinkAction;
    Qt::DropAction r = d->exec(acts, (ok & 2) ? Qt::MoveAction : Qt::CopyAction);
    vb_u32 e = dnd_effects(r);
    if (vb_i32 *pe = (vb_i32 *)vb_dllarg_ptr(peff, 4)) *pe = (vb_i32)e;
    return r == Qt::IgnoreAction ? 0x00040101 : 0x00040100;
}
static vbobj dnd_obj(vb_dllarg *a)
{
    vb_i64 v = A(a);
    if (!v) return nullptr;
    if ((vb_u64)v > 0xFFFFFFFFull) return shns_object((void *)(intptr_t)v);
    if (vbobj o = (vbobj)vb_ptr_try(v, 1)) return o;
    return shns_object((void *)(intptr_t)v);
}
static vb_i64 o_DoDragDrop(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return SHNS_INVALIDARG;
    return dnd_run(shx_items_arg(&a[0]), dnd_obj(&a[0]), (vb_u32)A(&a[2]), &a[3], 0);
}
static vb_i64 s_SHDoDragDrop(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return SHNS_INVALIDARG;
    return dnd_run(shx_items_arg(&a[1]), dnd_obj(&a[1]), (vb_u32)A(&a[3]), &a[4], (vb_i32)A(&a[0]));
}
/* CoCreateInstance(rclsid, pUnkOuter, dwClsContext, riid, ppv): the classes of the shell this runtime has
   (shell_com_class of shellimg.inc), else REGDB_E_CLASSNOTREG as before */
static const vb_class *shell_com_class(const char *clsid);
static vb_i64 o_CoCreateInstance2(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return SHNS_INVALIDARG;
    const unsigned char *g = (const unsigned char *)vb_dllarg_ptr(&a[0], 16);
    unsigned char *pp = (unsigned char *)vb_dllarg_ptr(&a[4], 4);
    if (pp) memset(pp, 0, 4);
    if (!g) return SHNS_INVALIDARG;
    vb_u32 d1; vb_u16 d2, d3; memcpy(&d1, g, 4); memcpy(&d2, g + 4, 2); memcpy(&d3, g + 6, 2);
    char cs[40];
    snprintf(cs, sizeof cs, "{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", d1, d2, d3, g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
    const vb_class *c = shell_com_class(cs);
    if (!c || !pp) return (vb_i32)0x80040154;
    vbobj o = vb_onew(c);
    if (!o) return (vb_i32)0x8007000E;
    const void *riid = vb_dllarg_ptr(&a[3], 16);
    if (shns_ours(o) && riid) {
        ShNs *s = (ShNs *)o;
        if (shx_strict(s->kind) && !shx_ifdef_bin(s->kind, riid) && !shns_guid(riid, "{00000000-0000-0000-C000-000000000046}")) {
            vb_oaddref(o); vb_orelease(o);
            return (vb_i32)0x80004002;
        }
    }
    vb_oaddref(o);
    vb_i32 n = vb_objptr(o, nullptr);
    memcpy(pp, &n, 4);
    vb_ownif = &dx_ownif_ops;
    return SHNS_OK;
}

/* ---------------------------------------------------------------- DispCallFunc of these objects (Phase 59)
 * wqweto's PrintersCombo calls the shell's objects by their vtables with DispCallFunc(ObjPtr(o), slot * 4, ...):
 * IShellFolder EnumObjects (4: an IEnumIDList of the item lists of its children), BindToObject (5), GetAttributesOf
 * (9), GetUIObjectOf (10), GetDisplayNameOf (11); IEnumIDList Next / Skip / Reset; IDataObject GetData (3);
 * IQueryInfo GetInfoTip (3); IUnknown. raw: the program's numbers (an item list, VarPtr of an object variable for an
 * interface pointer out), x: the same with the records of the program in VB6's layout (FORMATETC). The HRESULT into
 * *ret; false: no object of these */
static void *shd_ptr(vb_i64 v, vb_i32 n) { if (!v) return nullptr; if ((vb_u64)v > 0xFFFFFFFFull) return (void *)(intptr_t)v; return vb_ptr_try(v, n); }
static vb_i32 shd_out(vb_i64 num, void *itf, vb_i32 hr)   /* an interface pointer of these (its reference) into the variable */
{
    if (hr < 0 || !itf) return hr;
    vbobj o = (vbobj)shns_of(itf);
    if (!o) return SHNS_POINTER;
    if (!vb_objvar_put(num, o)) hr = SHNS_POINTER;
    vb_orelease(o);                             /* (the variable has its own reference) */
    return hr;
}
static bool shns_dispcall(vb_i64 inst, int slot, const vb_i64 *raw, const vb_i64 *x, vb_i32 n, vb_i64 *ret)
{
    vbobj o = (vb_u64)inst < 0x100000000ull ? vb_objptr_obj((vb_i32)inst) : nullptr;
    o = o ? vb_oid(o) : nullptr;
    if (!o || !shns_ours(o)) return false;
    ShNs *s = (ShNs *)o;
    void *t = &s->itf;
    vb_i64 r0[8] = { 0 }, x0[8] = { 0 };
    for (vb_i32 i = 0; i < n && i < 8; i++) { r0[i] = raw[i]; x0[i] = x[i]; }
    vb_i32 hr = SHNS_NOTIMPL;
    if (slot == 1) { vb_oaddref(o); *ret = (vb_u32)o->refs; return true; }
    if (slot == 2) { vb_i32 c = o->refs - 1; vb_orelease(o); *ret = (vb_u32)(c < 0 ? 0 : c); return true; }
    if (slot == 0) {
        const void *iid = shd_ptr(x0[0], 16);
        if (!iid) hr = SHNS_POINTER;
        else if (shns_guid(iid, "{00000000-0000-0000-C000-000000000046}") || shns_iid_ok_bin(s->kind, iid) ||
                 (shns_idl.count(t) && shns_guid(iid, "{000214F2-0000-0000-C000-000000000046}"))) {
            vb_oaddref(o); hr = shd_out(r0[1], t, SHNS_OK);
        } else hr = (vb_i32)0x80004002;
        *ret = (vb_u32)hr; return true;
    }
    if (shns_idl.count(t)) {                    /* IEnumIDList: Next(celt, rgelt, pceltFetched), Skip, Reset */
        int cnt = s->list ? s->list->size() : 0;
        if (slot == 3) {
            vb_i32 celt = (vb_i32)r0[0];
            vb_i32 *rg = celt > 0 ? (vb_i32 *)shd_ptr(x0[1], 4 * celt) : nullptr;
            vb_u32 *got = (vb_u32 *)shd_ptr(x0[2], 4);
            if (!rg) hr = SHNS_INVALIDARG;
            else {
                vb_i32 k = 0;
                while (k < celt && s->pos < cnt) rg[k++] = shns_pidl_loc(s->list->at(s->pos++));
                if (got) *got = (vb_u32)k;
                hr = k == celt ? SHNS_OK : SHNS_FALSE;
            }
        } else if (slot == 4) { s->pos += (int)r0[0]; hr = s->pos <= cnt ? SHNS_OK : SHNS_FALSE; }
        else if (slot == 5) { s->pos = 0; hr = SHNS_OK; }
        *ret = (vb_u32)hr; return true;
    }
    void *p = nullptr;
    switch (s->kind) {
    case SHNS_FOLDER:
        if (slot == 4) {                        /* EnumObjects(hwnd, grfFlags, ppenumIDList) */
            vb_i32 fl = (vb_i32)r0[1];
            QStringList l;
            if (shns_is_path(s)) {
                for (const QString &c : shns_children(*s->path)) {
                    bool dir = (shns_attrs(c) & 0x20000000u) != 0;
                    if ((dir && !(fl & 0x20)) || (!dir && !(fl & 0x40))) continue;   /* SHCONTF_FOLDERS, NONFOLDERS */
                    if (c.startsWith('/') && QFileInfo(c).isHidden() && !(fl & 0x80)) continue;   /* INCLUDEHIDDEN */
                    l << c;
                }
            } else if (fl & 0x40)
                for (int i = 0; i < (int)shns_printers().size(); i++) l << "::printers/" + shns_name(i);
            vbobj e = vb_onew(shns_cls(SHNS_ENUM));
            if (!e) { hr = (vb_i32)0x8007000E; break; }
            ShNs *es = (ShNs *)e;
            es->list = new QStringList(l);
            shns_idl.insert(&es->itf);
            vb_oaddref(e);
            hr = shd_out(r0[2], &es->itf, SHNS_OK);
        } else if (slot == 5) {                 /* BindToObject(pidl, pbc, riid, ppv) */
            hr = sf_BindToObject(t, r0[0], r0[1], shd_ptr(x0[2], 16), &p);
            hr = shd_out(r0[3], p, hr);
        } else if (slot == 9) {                 /* GetAttributesOf(cidl, apidl, rgfInOut) */
            vb_i32 c = (vb_i32)r0[0];
            hr = sf_GetAttributesOf(t, c, c > 0 ? (const vb_i32 *)shd_ptr(r0[1], 4 * c) : nullptr, (vb_u32 *)shd_ptr(x0[2], 4));
        } else if (slot == 10) {                /* GetUIObjectOf(hwndOwner, cidl, apidl, riid, rgfReserved, ppv) */
            vb_i32 c = (vb_i32)r0[1];
            hr = sf_GetUIObjectOf(t, r0[0], c, c > 0 ? (const vb_i32 *)shd_ptr(r0[2], 4 * c) : nullptr,
                                  shd_ptr(x0[3], 16), nullptr, &p);
            hr = shd_out(r0[5], p, hr);
        } else if (slot == 11)                  /* GetDisplayNameOf(pidl, uFlags, pName) */
            hr = sf_GetDisplayNameOf(t, r0[0], r0[1], (unsigned char *)shd_ptr(x0[2], 8));
        break;
    case SHNS_DOBJ:
        if (slot == 3) hr = dobj_GetData(t, (const unsigned char *)shd_ptr(x0[0], 20), (unsigned char *)shd_ptr(x0[1], 12));
        else if (slot == 5) hr = dobj_QueryGetData(t, (const unsigned char *)shd_ptr(x0[0], 20));
        break;
    case SHNS_QINFO:
        if (slot == 3) hr = qi_GetInfoTip(t, r0[0], (vb_i32 *)shd_ptr(x0[1], 4));
        else if (slot == 4) hr = qi_GetInfoFlags(t, (vb_u32 *)shd_ptr(x0[0], 4));
        break;
    default: break;
    }
    *ret = (vb_u32)hr;
    return true;
}

/* the procedures before the runtime's own (dll.c vb_api_first) */
static vb_apiext shellops_first(const char *lib, const char *name)
{
    static const struct { const char *lib, *n; vb_apiext f; } t[] = {
        { "shell32", "SHFileOperationA", s_SHFileOperationA2 }, { "shell32", "SHFileOperation", s_SHFileOperationA2 },
        { "shell32", "SHFileOperationW", s_SHFileOperationW }, { "shell32", "SHDoDragDrop", s_SHDoDragDrop },
        { "shell32", "SHCreateShellItemArrayFromDataObject", s_SHCreateShellItemArrayFromDataObject },
        { "shell32", "SHCreateShellItemArrayFromIDLists", s_SHCreateShellItemArrayFromIDLists },
        { "shell32", "SHGetDesktopFolder", s_SHGetDesktopFolder },
        { "shell32", "SHCreateShellItemArray", s_SHCreateShellItemArray },
        { "shell32", "SHCreateShellItemArrayFromShellItem", s_SHCreateShellItemArrayFromShellItem },
        { "shell32", "SHChangeNotifyRegister", s_SHChangeNotifyRegister }, { "shell32", "#2", s_SHChangeNotifyRegister },
        { "shell32", "SHChangeNotifyDeregister", s_SHChangeNotifyDeregister }, { "shell32", "#4", s_SHChangeNotifyDeregister },
        { "shell32", "SHChangeNotification_Lock", s_SHChangeNotification_Lock }, { "shell32", "#644", s_SHChangeNotification_Lock },
        { "shell32", "SHChangeNotification_Unlock", s_SHChangeNotification_Unlock }, { "shell32", "#645", s_SHChangeNotification_Unlock },
        { "shell32", "SHChangeNotify", s_SHChangeNotify },
        { "shell32", "DragQueryFileA", s_DragQueryFileA }, { "shell32", "DragQueryFile", s_DragQueryFileA },
        { "shell32", "DragQueryFileW", s_DragQueryFileW }, { "shell32", "DragFinish", s_DragFinish },
        { "shell32", "DragQueryPoint", s_DragQueryPoint },
        { "ole32", "OleGetClipboard", o_OleGetClipboard }, { "ole32", "OleSetClipboard", o_OleSetClipboard },
        { "ole32", "OleFlushClipboard", o_OleFlushClipboard }, { "ole32", "OleIsCurrentClipboard", o_OleIsCurrentClipboard },
        { "ole32", "RegisterDragDrop", o_RegisterDragDrop }, { "ole32", "RevokeDragDrop", o_RevokeDragDrop },
        { "ole32", "DoDragDrop", o_DoDragDrop }, { "ole32", "CoCreateInstance", o_CoCreateInstance2 },
    };
    for (auto &e : t) if (!strcmp(e.lib, lib) && !strcmp(e.n, name)) { ensure_app(); return e.f; }
    return shellsrch_first(lib, name);
}
#endif
