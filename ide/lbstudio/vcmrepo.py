# LinBASIC Studio - the repository of the Visual Component Manager (Phase 60)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The repository of the Visual Component Manager (View > Visual Component Manager, Phase 60): folders and the items
published into them - a project, a form, a class, a module, a user control, a document, a model ... - with VB6's
properties of an item (Component Name, Type, Description, Keywords, Author, Date Published, Date Last Republished,
Republished by Author, Usage Count, User Annotations, Has Source Code / Documentation / Help File / Sample Code) and
its files.

Our repository is one SQLite file (.lbvcm; the "Local Database" is vcm.lbvcm in the folder of the settings), made
with VB6's folders (Local Database > Active Documents, ActiveX Controls, COM Servers, Documents/Misc. Files, HTML,
Standard Binaries, Visual Basic > ActiveX Designer Templates, Projects, Templates > Classes, Forms ...; Visual C++,
Visual InterDev, Visual J++, Visual Models) and its keywords.

VB6's own repository (VCM.MDB: a Microsoft Repository 2.0 database, VB-TESTS/DEV-60 vcm1) is read: its folders (the
Contains relationship of the folder objects), items (VcmPublish, RTblNamedObj, RTblSumInfo), keywords and types
(their relationships), and the files of each item from its cabinet (VcmComponentContainer.Cabinet). Phase 68: it is
written too when Tools > Options allows it (MdbRepository, vcmmdb.py: the rows as VB6's VCM writes them, written by
the runtime's Jet as one transaction, a backup of the file before the first write of the session); otherwise it
stays read-only."""
import datetime
import os
import sqlite3

LOCAL = "Local Database"
FOLDERS = ["Active Documents", "ActiveX Controls", "COM Servers", "Documents/Misc. Files", "HTML", "Standard Binaries",
           ("Visual Basic", ["ActiveX Designer Templates", "Projects",
                             ("Templates", ["Classes", "Code Procedures", "Control Sets", "Forms", "MDI Forms", "Menus",
                                            "Modules", "Project Templates", "Property Pages", "User Controls",
                                            "User Documents"])]),
           "Visual C++", "Visual InterDev", "Visual J++", "Visual Models"]
KEYWORDS = ["ActiveX", "Addin", "ADO", "Advertisement", "ASP", "ATL", "AVI", "Banner", "Basic", "C++", "Chart",
            "Combo", "Controls", "Cookies", "Data", "Database", "DHTML", "Document", "Explorer", "Form", "Graph",
            "Help", "HTML", "Internet", "Java", "List", "Menu", "MFC", "Model", "OLEDB", "Project", "Property",
            "Report", "Server", "Template", "Toolbar", "Treeview", "Web", "Wizard"]
TYPES = ["Active Document", "Active Server Page", "ActiveX Control", "COM Server Application", "COM Server Library",
         "Design-Time Control", "Document/File", "HTML Page", "Java Class", "Java Project", "Java Source",
         "Standard Binary", "VB ActiveX Designer Template", "VB Class Template", "VB Code Procedure Template",
         "VB Control Set Template", "VB Form Template", "VB MDI Form Template", "VB Menu Template",
         "VB Module Template", "VB Project", "VB Project Template", "VB Property Page Template", "VB Sample",
         "VB User Control Template", "VB User Document Template", "Visual Model"]
TYPE_OF_EXT = {".vbp": "VB Project", ".vbg": "VB Project", ".frm": "VB Form Template", ".cls": "VB Class Template",
               ".bas": "VB Module Template", ".ctl": "VB User Control Template", ".dob": "VB User Document Template",
               ".pag": "VB Property Page Template", ".dsr": "VB ActiveX Designer Template", ".mdl": "Visual Model",
               ".ocx": "ActiveX Control", ".dll": "COM Server Library", ".exe": "Standard Binary",
               ".htm": "HTML Page", ".html": "HTML Page", ".asp": "Active Server Page", ".vbd": "Active Document"}
# the folder VCM proposes for a type (the folder the Publish Wizard starts in when no folder is selected)
FOLDER_OF_TYPE = {"VB Project": ("Visual Basic", "Projects"), "VB Form Template": ("Visual Basic", "Templates", "Forms"),
                  "VB MDI Form Template": ("Visual Basic", "Templates", "MDI Forms"),
                  "VB Class Template": ("Visual Basic", "Templates", "Classes"),
                  "VB Module Template": ("Visual Basic", "Templates", "Modules"),
                  "VB User Control Template": ("Visual Basic", "Templates", "User Controls"),
                  "VB User Document Template": ("Visual Basic", "Templates", "User Documents"),
                  "VB Property Page Template": ("Visual Basic", "Templates", "Property Pages"),
                  "VB ActiveX Designer Template": ("Visual Basic", "ActiveX Designer Templates"),
                  "Visual Model": ("Visual Models",), "ActiveX Control": ("ActiveX Controls",),
                  "COM Server Library": ("COM Servers",), "COM Server Application": ("COM Servers",),
                  "Standard Binary": ("Standard Binaries",), "HTML Page": ("HTML",),
                  "Document/File": ("Documents/Misc. Files",), "Active Document": ("Active Documents",)}
VB_FILE_TYPES = {"VB Form Template", "VB MDI Form Template", "VB Class Template", "VB Module Template",
                 "VB User Control Template", "VB User Document Template", "VB Property Page Template",
                 "VB ActiveX Designer Template"}

SCHEMA = """
CREATE TABLE IF NOT EXISTS info (key TEXT PRIMARY KEY, value TEXT);
CREATE TABLE IF NOT EXISTS folders (id INTEGER PRIMARY KEY, parent INTEGER, name TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS items (id INTEGER PRIMARY KEY, folder INTEGER NOT NULL, name TEXT NOT NULL, type TEXT,
    author TEXT, description TEXT, annotations TEXT, primary_file TEXT, date_published TEXT, date_republished TEXT,
    republished_by TEXT, usage_count INTEGER DEFAULT 0, has_source INTEGER DEFAULT 0, has_doc INTEGER DEFAULT 0,
    has_help INTEGER DEFAULT 0, has_sample INTEGER DEFAULT 0, startup_item TEXT, dependencies TEXT);
CREATE TABLE IF NOT EXISTS keywords (name TEXT PRIMARY KEY COLLATE NOCASE);
CREATE TABLE IF NOT EXISTS item_keywords (item INTEGER, keyword TEXT COLLATE NOCASE);
CREATE TABLE IF NOT EXISTS files (item INTEGER, seq INTEGER, name TEXT, source_path TEXT, data BLOB,
    registered INTEGER DEFAULT 0, mtime REAL);
"""


class RepoError(Exception):
    pass


def now_text():
    return datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")


def date_text(s):
    """Date Published as VB6's details pane shows it (the short date of the system)"""
    if not s:
        return ""
    try:
        d = datetime.datetime.strptime(s[:19], "%Y-%m-%d %H:%M:%S")
    except ValueError:
        return s
    try:
        from PyQt6.QtCore import QLocale, QDate
        return QLocale().toString(QDate(d.year, d.month, d.day), QLocale.FormatType.ShortFormat)
    except Exception:                           # noqa: BLE001 - without Qt (the tests of the model)
        return d.strftime("%d/%m/%Y")


class Item:
    FIELDS = ("id", "folder", "name", "type", "author", "description", "annotations", "primary_file", "date_published",
              "date_republished", "republished_by", "usage_count", "has_source", "has_doc", "has_help", "has_sample",
              "startup_item", "dependencies")

    def __init__(self, row, keywords=(), files=()):
        for k, v in zip(self.FIELDS, row):
            setattr(self, k, v)
        self.keywords = list(keywords)
        self.files = list(files)                # [file names]


class Repository:
    """a repository: one .lbvcm file (SQLite), or VB6's VCM.MDB read into memory (read_only)"""

    def __init__(self, path=None, read_only=False, title=None):
        self.path = path
        self.read_only = read_only
        self.db = sqlite3.connect(":memory:" if path is None else path)
        self.db.executescript(SCHEMA)
        self.title = title or (LOCAL if path is None else None)
        if self.root() is None:
            self._create()
        if self.title is None:
            self.title = self.info("title") or os.path.splitext(os.path.basename(path))[0]

    # ------------------------------------------------------------ creation
    def _create(self):
        cur = self.db.cursor()
        cur.execute("INSERT INTO folders (parent, name) VALUES (NULL, ?)", (self.title or LOCAL,))
        root = cur.lastrowid

        def add(parent, items):
            for it in items:
                name, sub = (it, []) if isinstance(it, str) else it
                cur.execute("INSERT INTO folders (parent, name) VALUES (?, ?)", (parent, name))
                add(cur.lastrowid, sub)
        add(root, FOLDERS)
        cur.executemany("INSERT OR IGNORE INTO keywords (name) VALUES (?)", [(k,) for k in KEYWORDS])
        cur.execute("INSERT OR REPLACE INTO info VALUES ('title', ?)", (self.title or LOCAL,))
        cur.execute("INSERT OR REPLACE INTO info VALUES ('format', 'LinBASIC Studio VCM 1')")
        self.db.commit()

    @classmethod
    def local(cls, folder):
        """the Local Database of the user (made on the first use)"""
        os.makedirs(folder, exist_ok=True)
        r = cls(os.path.join(folder, "vcm.lbvcm"), title=LOCAL)
        return r

    def info(self, key):
        row = self.db.execute("SELECT value FROM info WHERE key = ?", (key,)).fetchone()
        return row[0] if row else None

    def close(self):
        self.db.close()

    def _w(self):
        if self.read_only:
            raise RepoError(f"'{self.title}' is a read-only repository (VB6's VCM.MDB)")

    # ------------------------------------------------------------ folders
    def root(self):
        row = self.db.execute("SELECT id FROM folders WHERE parent IS NULL ORDER BY id LIMIT 1").fetchone()
        return row[0] if row else None

    def folder_name(self, fid):
        row = self.db.execute("SELECT name FROM folders WHERE id = ?", (fid,)).fetchone()
        return row[0] if row else None

    def parent(self, fid):
        row = self.db.execute("SELECT parent FROM folders WHERE id = ?", (fid,)).fetchone()
        return row[0] if row else None

    def subfolders(self, fid):
        return [r[0] for r in self.db.execute("SELECT id FROM folders WHERE parent = ? ORDER BY name COLLATE NOCASE",
                                              (fid,))]

    def folder_path(self, fid):
        out = []
        while fid is not None:
            out.insert(0, self.folder_name(fid))
            fid = self.parent(fid)
        return out

    def find_folder(self, *names):
        """the folder under the root by its names ("Visual Basic", "Projects")"""
        fid = self.root()
        for n in names:
            fid = next((f for f in self.subfolders(fid) if self.folder_name(f).lower() == n.lower()), None)
            if fid is None:
                return None
        return fid

    def new_folder(self, parent, name):
        self._w()
        if not name.strip():
            raise RepoError("You must enter an Folder Name.")
        if any(self.folder_name(f).lower() == name.lower() for f in self.subfolders(parent)):
            raise RepoError(f"'{name}' already exists as a folder.")
        cur = self.db.execute("INSERT INTO folders (parent, name) VALUES (?, ?)", (parent, name))
        self.db.commit()
        return cur.lastrowid

    def rename_folder(self, fid, name):
        self._w()
        self.db.execute("UPDATE folders SET name = ? WHERE id = ?", (name, fid))
        self.db.commit()

    def delete_folder(self, fid):
        self._w()
        if fid == self.root():
            raise RepoError("Folder is locked and cannot be deleted!")
        for sub in self.subfolders(fid):
            self.delete_folder(sub)
        for it in self.items(fid):
            self.delete_item(it.id, commit=False)
        self.db.execute("DELETE FROM folders WHERE id = ?", (fid,))
        self.db.commit()

    def move_folder(self, fid, parent):
        self._w()
        p = parent
        while p is not None:
            if p == fid:
                raise RepoError(f"Cannot Paste '{self.folder_name(fid)}': The destination Folder is a subfolder of "
                                "the source folder.")
            p = self.parent(p)
        self.db.execute("UPDATE folders SET parent = ? WHERE id = ?", (parent, fid))
        self.db.commit()

    # ------------------------------------------------------------ items
    def _item(self, row):
        iid = row[0]
        kws = [r[0] for r in self.db.execute("SELECT keyword FROM item_keywords WHERE item = ? ORDER BY rowid", (iid,))]
        fs = [r[0] for r in self.db.execute("SELECT name FROM files WHERE item = ? ORDER BY seq", (iid,))]
        return Item(row, kws, fs)

    def items(self, fid):
        rows = self.db.execute(f"SELECT {', '.join(Item.FIELDS)} FROM items WHERE folder = ? ORDER BY name COLLATE NOCASE",
                               (fid,)).fetchall()
        return [self._item(r) for r in rows]

    def item(self, iid):
        row = self.db.execute(f"SELECT {', '.join(Item.FIELDS)} FROM items WHERE id = ?", (iid,)).fetchone()
        return self._item(row) if row else None

    def item_by_name(self, fid, name):
        row = self.db.execute(f"SELECT {', '.join(Item.FIELDS)} FROM items WHERE folder = ? AND name = ? COLLATE NOCASE",
                              (fid, name)).fetchone()
        return self._item(row) if row else None

    def keywords(self):
        return [r[0] for r in self.db.execute("SELECT name FROM keywords ORDER BY name COLLATE NOCASE")]

    def add_keyword(self, name):
        self._w()
        self.db.execute("INSERT OR IGNORE INTO keywords (name) VALUES (?)", (name,))
        self.db.commit()

    def types(self):
        used = [r[0] for r in self.db.execute("SELECT DISTINCT type FROM items WHERE type IS NOT NULL")]
        return sorted(set(TYPES) | set(used), key=str.lower)

    def publish(self, folder, name, type_, files, author="", description="", keywords=(), annotations="",
                primary=None, has_source=False, has_doc=False, has_help=False, has_sample=False, registered=(),
                republish=None):
        """a new item (or the item republished: republish = its id) with the files [path]: its id"""
        self._w()
        if not name.strip():
            raise RepoError("You must supply a Component Name.")
        if not files:
            raise RepoError("You must enter a Primary File Name.")
        primary = primary or files[0]
        if not os.path.isfile(primary):
            raise RepoError("Primary File does not exist.")
        cur = self.db.cursor()
        flags = (int(bool(has_source)), int(bool(has_doc)), int(bool(has_help)), int(bool(has_sample)))
        if republish is not None:
            old = self.item(republish)
            cur.execute("UPDATE items SET name=?, type=?, description=?, annotations=?, primary_file=?, "
                        "date_republished=?, republished_by=?, has_source=?, has_doc=?, has_help=?, has_sample=? "
                        "WHERE id=?", (name, type_, description, annotations, os.path.basename(primary), now_text(),
                                       author or old.author, *flags, republish))
            cur.execute("DELETE FROM files WHERE item = ?", (republish,))
            cur.execute("DELETE FROM item_keywords WHERE item = ?", (republish,))
            iid = republish
        else:
            cur.execute("INSERT INTO items (folder, name, type, author, description, annotations, primary_file, "
                        "date_published, usage_count, has_source, has_doc, has_help, has_sample) "
                        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1, ?, ?, ?, ?)",
                        (folder, name, type_, author, description, annotations, os.path.basename(primary), now_text(),
                         *flags))
            iid = cur.lastrowid
        for k in keywords:
            cur.execute("INSERT OR IGNORE INTO keywords (name) VALUES (?)", (k,))
            cur.execute("INSERT INTO item_keywords (item, keyword) VALUES (?, ?)", (iid, k))
        reg = {os.path.basename(r).lower() for r in registered}
        order = [primary] + [f for f in files if os.path.abspath(f) != os.path.abspath(primary)]
        for seq, path in enumerate(order):
            with open(path, "rb") as fh:
                data = fh.read()
            cur.execute("INSERT INTO files (item, seq, name, source_path, data, registered, mtime) VALUES (?, ?, ?, ?, ?, ?, ?)",
                        (iid, seq, os.path.basename(path), os.path.abspath(path), data,
                         int(os.path.basename(path).lower() in reg), os.path.getmtime(path)))
        self.db.commit()
        return iid

    def update_item(self, iid, **kw):
        """the properties of an item (the Properties dialog: Description, Keywords, User Annotations ...)"""
        self._w()
        kws = kw.pop("keywords", None)
        for k, v in kw.items():
            if k not in Item.FIELDS or k == "id":
                raise RepoError(f"no property {k}")
            self.db.execute(f"UPDATE items SET {k} = ? WHERE id = ?", (v, iid))
        if kws is not None:
            self.db.execute("DELETE FROM item_keywords WHERE item = ?", (iid,))
            for k in kws:
                self.db.execute("INSERT OR IGNORE INTO keywords (name) VALUES (?)", (k,))
                self.db.execute("INSERT INTO item_keywords (item, keyword) VALUES (?, ?)", (iid, k))
        self.db.commit()

    def delete_item(self, iid, commit=True):
        self._w()
        for t, col in (("files", "item"), ("item_keywords", "item"), ("items", "id")):
            self.db.execute(f"DELETE FROM {t} WHERE {col} = ?", (iid,))
        if commit:
            self.db.commit()

    def move_item(self, iid, folder):
        self._w()
        self.db.execute("UPDATE items SET folder = ? WHERE id = ?", (folder, iid))
        self.db.commit()

    def copy_item(self, iid, folder, name=None):
        self._w()
        it = self.item(iid)
        cur = self.db.cursor()
        cols = [f for f in Item.FIELDS if f != "id"]
        vals = [getattr(it, f) for f in cols]
        vals[cols.index("folder")] = folder
        vals[cols.index("name")] = name or it.name
        cur.execute(f"INSERT INTO items ({', '.join(cols)}) VALUES ({', '.join('?' * len(cols))})", vals)
        new = cur.lastrowid
        cur.execute("INSERT INTO item_keywords (item, keyword) SELECT ?, keyword FROM item_keywords WHERE item = ?",
                    (new, iid))
        cur.execute("INSERT INTO files (item, seq, name, source_path, data, registered, mtime) SELECT ?, seq, name, "
                    "source_path, data, registered, mtime FROM files WHERE item = ?", (new, iid))
        self.db.commit()
        return new

    def file_data(self, iid):
        """[(name, bytes, mtime)] of an item, the primary file first"""
        return [(n, d, m) for n, d, m in self.db.execute("SELECT name, data, mtime FROM files WHERE item = ? ORDER BY seq",
                                                         (iid,))]

    def extract(self, iid, dest, overwrite=None):
        """the files of an item into a folder: [paths]; overwrite(name) -> bool asks for a file that is there"""
        os.makedirs(dest, exist_ok=True)
        out = []
        for name, data, mtime in self.file_data(iid):
            path = os.path.join(dest, name.replace("\\", "/").split("/")[-1])
            if os.path.exists(path) and overwrite is not None and not overwrite(os.path.basename(path)):
                out.append(path)
                continue
            with open(path, "wb") as f:
                f.write(data)
            if mtime:
                try:
                    os.utime(path, (mtime, mtime))
                except OSError:
                    pass
            out.append(path)
        return out

    def registered(self, iid):
        """the names of the files of an item that need COM registration (the COM registration page of the Publish
        Wizard; VB6's VcmComponentContainerFile.InstallationType "Register")"""
        return [n for (n,) in self.db.execute("SELECT name FROM files WHERE item = ? AND registered = 1 ORDER BY seq",
                                               (iid,))]

    def used(self, iid):
        """Usage Count + 1 (an item added to a project)"""
        if not self.read_only:
            self.db.execute("UPDATE items SET usage_count = COALESCE(usage_count, 0) + 1 WHERE id = ?", (iid,))
            self.db.commit()

    # ------------------------------------------------------------ Find
    def all_folders(self, fid=None):
        fid = self.root() if fid is None else fid
        out = [fid]
        for s in self.subfolders(fid):
            out += self.all_folders(s)
        return out

    def find(self, named="", text="", type_="", in_keywords=False, in_description=False, in_annotations=False,
             folder=None):
        """Find Items: the items whose name has `named`, whose keywords / description / annotations have `text` (the
        boxes of Containing text in:), of a type; with text and no box, as VB6's: every item (and folder)"""
        folders = set(self.all_folders(folder))
        out = []
        for row in self.db.execute(f"SELECT {', '.join(Item.FIELDS)} FROM items ORDER BY name COLLATE NOCASE"):
            it = self._item(row)
            if it.folder not in folders:
                continue
            if named and named.lower() not in it.name.lower():
                continue
            if type_ and type_ != "<All Types>" and (it.type or "") != type_:
                continue
            if text and (in_keywords or in_description or in_annotations):
                t = text.lower()
                hit = (in_keywords and any(t in k.lower() for k in it.keywords)) or \
                    (in_description and t in (it.description or "").lower()) or \
                    (in_annotations and t in (it.annotations or "").lower())
                if not hit:
                    continue
            out.append(it)
        return out


# ---------------------------------------------------------------------------------------------------- VB6's VCM.MDB
_FOLDER = "05000000c10f0000"            # the type of a folder object
_KEYWORD = "05000000bf0f0000"           # a keyword
_CONTAINS = "0100000022000000"          # folder -> its subfolders and items (and VCMKeywords -> the keywords)
_ITEM_TYPE = "05000000ce0f0000"         # item -> its type (a named object: "VB Project" ...)
_ITEM_KEYWORD = "05000000c80f0000"      # item -> a keyword
_ITEM_FILE = "0d00000057270000"         # item -> a file (GenSurrogate / VcmComponentContainerFile)
_ITEM_LINK = "0100000038000000"         # item -> the link to its container
_CONT_LINK = "010000003b000000"         # container (VcmComponentContainer) -> that link


def _days(v):
    """an OLE date (days from 30/12/1899) as our text"""
    if v is None:
        return ""
    try:
        d = datetime.datetime(1899, 12, 30) + datetime.timedelta(days=float(v))
        return d.strftime("%Y-%m-%d %H:%M:%S")
    except (OverflowError, ValueError):
        return ""


def _int(v):
    if isinstance(v, (bytes, bytearray)):
        return int.from_bytes(v, "little") if v else 0
    return int(v or 0)


def open_vcm_mdb(path, writable=False, backup_dir=None, author=None):
    """VB6's repository (VCM.MDB) in memory: read-only, or written through the runtime's Jet (writable: Tools >
    Options "vcm_mdb_write"; vcmmdb.py) with a backup in backup_dir before the first write of the session"""
    from . import vcmmdb as M
    from .cabread import files as cab_files, CabError
    mdb = M.VcmMdb(path, backup_dir=backup_dir, author=author)
    try:
        mdb.load()
    except M.MdbError as e:
        raise RepoError(str(e)) from e
    db = mdb.db
    names, types = mdb.names, mdb.types
    h = lambda b: bytes(b).hex() if isinstance(b, (bytes, bytearray)) else ""
    pub = {h(r["IntID"]): r for r in db.rows("VcmPublish")}
    summ = {h(r["IntID"]): r for r in db.rows("RTblSumInfo")}
    files_of = {h(r["IntID"]): r for r in db.rows("VcmComponentContainerFile")}
    urls = {h(r["IntID"]): r["URL"] for r in db.rows("GenSurrogate")}
    cabs = {h(r["IntID"]): r["Cabinet"] for r in db.rows("VcmComponentContainer")}
    link_to_cab = {}
    for r in mdb.rels:
        if r["RelTypeID"] == _CONT_LINK:
            link_to_cab[r["DstID"]] = r["OrgID"]
    repo = MdbRepository(None, title=os.path.basename(path))
    repo.mdb = mdb
    cur = repo.db.cursor()
    cur.execute("DELETE FROM folders")
    cur.execute("DELETE FROM keywords")
    cur.execute("INSERT INTO folders (parent, name) VALUES (NULL, ?)", (LOCAL,))
    root = cur.lastrowid
    repo.foid[root] = M.ROOT
    folders = {o for o, t in types.items() if t == _FOLDER}
    kwf = mdb.keyword_folder()
    for k in mdb.out(kwf, _CONTAINS):
        if names.get(k):
            cur.execute("INSERT OR IGNORE INTO keywords (name) VALUES (?)", (names[k],))
    # the top folders: the folders of VisualComponentManager98 (else, as Phase 60: the folders no folder contains)
    start = [d for d in mdb.out(M.ROOT, M.R_TOP) if d in folders and d != kwf]
    if not start:
        contained = {r["DstID"] for r in mdb.rels if r["RelTypeID"] == _CONTAINS}
        tops = [f for f in folders if f not in contained and names.get(f) not in (None, "VCMKeywords")]
        start = [f for t in tops for f in mdb.out(t, _CONTAINS) if f in folders] if len(tops) == 1 else tops

    def add_folder(obj, parent, depth=0):
        if depth > 30:
            return
        cur.execute("INSERT INTO folders (parent, name) VALUES (?, ?)", (parent, names.get(obj, "?")))
        fid = cur.lastrowid
        repo.foid[fid] = obj
        for d in mdb.out(obj, _CONTAINS):
            if d in folders:
                add_folder(d, fid, depth + 1)
            elif d in pub:
                add_item(d, fid)

    def add_item(obj, fid):
        p, s = pub[obj], summ.get(obj, {})
        tid = (mdb.out(obj, _ITEM_TYPE) or [None])[0]
        cur.execute("INSERT INTO items (folder, name, type, author, description, annotations, date_published, "
                    "date_republished, republished_by, usage_count, has_source, has_doc, has_help, has_sample) VALUES "
                    "(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                    (fid, names.get(obj, "?"), names.get(tid, ""), s.get("Author") or "", s.get("ShortDesc") or "",
                     p.get("UserAnnotations") or "", _days(p.get("DatePublished")), _days(p.get("DateLastRepublished")),
                     p.get("RepublishedByAuthor") or "", _int(p.get("UsageCount")), _int(p.get("HasSourceCode")),
                     _int(p.get("HasDocumentation")), _int(p.get("HasHelpFile")), _int(p.get("HasSampleCode"))))
        iid = cur.lastrowid
        repo.ioid[iid] = obj
        for k in mdb.out(obj, _ITEM_KEYWORD):
            if names.get(k):
                cur.execute("INSERT INTO item_keywords (item, keyword) VALUES (?, ?)", (iid, names[k]))
        # the files in the order of the ordered relationship; their names: GenSurrogate.URL (a copy of VB6's VCM has
        # no SourceFileName)
        fobjs = mdb.out(obj, _ITEM_FILE)
        fname = {f: (urls.get(f) or (files_of.get(f) or {}).get("SourceFileName") or "") for f in fobjs}
        order = [fname[f] for f in fobjs if fname[f]]
        reg = {fname[f].lower() for f in fobjs
               if ((files_of.get(f) or {}).get("InstallationType") or "").lower() == "register"}
        srcs = {fname[f].lower(): (files_of.get(f) or {}).get("SourcePath") or "" for f in fobjs}
        data = {}
        for link in mdb.out(obj, _ITEM_LINK):
            blob = cabs.get(link_to_cab.get(link, ""))
            if blob:
                try:
                    for name, b, dt, attr in cab_files(blob):
                        data[name.lower()] = (name, b, dt)
                except CabError:
                    pass
        names_done = set()
        seq = 0
        for n in order + [v[0] for v in data.values()]:
            if n is None or n.lower() in names_done:
                continue
            names_done.add(n.lower())
            name, b, dt = data.get(n.lower(), (n, b"", None))
            cur.execute("INSERT INTO files (item, seq, name, source_path, data, registered, mtime) "
                        "VALUES (?, ?, ?, ?, ?, ?, ?)", (iid, seq, name, srcs.get(name.lower(), ""), b,
                                                         int(name.lower() in reg), _dos_time(dt)))
            seq += 1
        if order:
            cur.execute("UPDATE items SET primary_file = ? WHERE id = ?", (order[0], iid))

    for f in sorted(start, key=lambda o: (names.get(o) or "").lower()):
        if names.get(f) != "VCMKeywords":
            add_folder(f, root)
    repo.db.commit()
    repo.read_only = not writable
    repo.path = path
    return repo


class MdbRepository(Repository):
    """VB6's VCM.MDB in memory (the tree of folders and items as our Repository shows them); when writable, every
    change is written to the file first (vcmmdb.VcmMdb: one transaction of the runtime's Jet), then to the memory"""

    def __init__(self, path=None, read_only=False, title=None):
        self.mdb = None
        self.foid = {}                          # our folder id -> the object of the Repository
        self.ioid = {}                          # our item id -> its object
        self._local = 0
        super().__init__(path, read_only, title)

    def _mdb(self, what, *args, **kw):
        if self._local:
            return None
        from . import vcmmdb as M
        try:
            return getattr(self.mdb, what)(*args, **kw)
        except M.MdbError as e:
            raise RepoError(str(e)) from e

    def _mirror(self, fn, *args, **kw):
        self._local += 1
        try:
            return fn(*args, **kw)
        finally:
            self._local -= 1

    @property
    def backup(self):
        return self.mdb.backed_up if self.mdb is not None else None

    def new_folder(self, parent, name):
        self._w()
        if not name.strip():
            raise RepoError("You must enter an Folder Name.")
        if any(self.folder_name(f).lower() == name.lower() for f in self.subfolders(parent)):
            raise RepoError(f"'{name}' already exists as a folder.")
        oid = self._mdb("new_folder", self.foid[parent], name)
        fid = self._mirror(super().new_folder, parent, name)
        if oid:
            self.foid[fid] = oid
        return fid

    def rename_folder(self, fid, name):
        self._w()
        if fid == self.root():
            raise RepoError("Folder is locked and cannot be renamed!")
        self._mdb("rename", self.foid[fid], name)
        self._mirror(super().rename_folder, fid, name)

    def delete_folder(self, fid):
        self._w()
        if fid == self.root():
            raise RepoError("Folder is locked and cannot be deleted!")
        self._mdb("delete_folder", self.foid[fid])
        self._mirror(super().delete_folder, fid)

    def move_folder(self, fid, parent):
        self._w()
        p = parent
        while p is not None:
            if p == fid:
                raise RepoError(f"Cannot Paste '{self.folder_name(fid)}': The destination Folder is a subfolder of "
                                "the source folder.")
            p = self.parent(p)
        mapping = self._mdb("move_folder", self.foid[fid], self.foid[parent])
        self._mirror(super().move_folder, fid, parent)
        if mapping:                             # (VB6's Cut / Paste: a new folder, copies of the items: new objects)
            for f in self.all_folders(fid):
                if self.foid.get(f) in mapping:
                    self.foid[f] = mapping[self.foid[f]]
                for it in self.items(f):
                    if self.ioid.get(it.id) in mapping:
                        self.ioid[it.id] = mapping[self.ioid[it.id]]

    def publish(self, folder, name, type_, files, author="", description="", keywords=(), annotations="",
                primary=None, has_source=False, has_doc=False, has_help=False, has_sample=False, registered=(),
                republish=None):
        self._w()
        if not name.strip():
            raise RepoError("You must supply a Component Name.")
        if not files:
            raise RepoError("You must enter a Primary File Name.")
        primary = primary or files[0]
        if not os.path.isfile(primary):
            raise RepoError("Primary File does not exist.")
        order = [primary] + [f for f in files if os.path.abspath(f) != os.path.abspath(primary)]
        data = []
        for p in order:
            with open(p, "rb") as fh:
                data.append((os.path.basename(p), fh.read(), os.path.getmtime(p)))
        src = {os.path.basename(p): os.path.abspath(p) for p in order}
        reg = [os.path.basename(r) for r in registered]
        args = dict(author=author or "", description=description or "", keywords=list(keywords),
                    annotations=annotations or "", has_source=has_source, has_doc=has_doc, has_help=has_help,
                    has_sample=has_sample, registered=reg, source_paths=src)
        if republish is not None:
            self._mdb("republish", self.ioid[republish], name, type_, data, **args)
            oid = None
        else:
            oid = self._mdb("publish", self.foid[folder], name, type_, data, **args)
        iid = self._mirror(super().publish, folder, name, type_, files, author, description, keywords, annotations,
                           primary, has_source, has_doc, has_help, has_sample, registered, republish)
        if oid:
            self.ioid[iid] = oid
        return iid

    def update_item(self, iid, **kw):
        self._w()
        mk = {k: kw[k] for k in ("name", "description", "keywords", "annotations") if k in kw}
        if mk:
            self._mdb("update_item", self.ioid[iid], **mk)
        self._mirror(super().update_item, iid, **kw)

    def delete_item(self, iid, commit=True):
        self._w()
        self._mdb("delete_item", self.ioid[iid])
        self._mirror(super().delete_item, iid, commit)
        if not self._local:
            self.ioid.pop(iid, None)

    def move_item(self, iid, folder):
        self._w()
        new = self._mdb("move_item", self.ioid[iid], self.foid[folder])
        self._mirror(super().move_item, iid, folder)
        if new:
            self.ioid[iid] = new

    def copy_item(self, iid, folder, name=None):
        self._w()
        new = self._mdb("copy_item", self.ioid[iid], self.foid[folder], name)
        nid = self._mirror(super().copy_item, iid, folder, name)
        if new:
            self.ioid[nid] = new
        return nid

    def used(self, iid):
        """Usage Count + 1 (not written when the file cannot be written now: the item was added anyway)"""
        if not self.read_only:
            try:
                self._mdb("used", self.ioid[iid])
            except RepoError:
                return
        super().used(iid)

    def add_keyword(self, name):
        """(in memory: VB6's VCM.MDB gets a keyword with the first item that has it)"""
        self._w()
        self._mirror(super().add_keyword, name)


def _dos_time(dt):
    if not dt:
        return None
    date, tm = dt
    try:
        d = datetime.datetime(1980 + (date >> 9), (date >> 5) & 15, date & 31, tm >> 11, (tm >> 5) & 63, (tm & 31) * 2)
        return d.timestamp()
    except ValueError:
        return None


def open_repository(path, writable_mdb=False, backup_dir=None, author=None):
    """a repository by its file: our .lbvcm, or VB6's .mdb (read-only unless writable_mdb: Tools > Options)"""
    if path.lower().endswith(".mdb"):
        return open_vcm_mdb(path, writable_mdb, backup_dir, author)
    if not os.path.isfile(path):
        raise RepoError(f"Unable to open '{path}' '{path}' no longer exists!")
    with open(path, "rb") as f:
        head = f.read(16)
    if head != b"SQLite format 3\0":
        raise RepoError(f"'{path}' is not a valid Repository Database!")
    return Repository(path)


def type_of_file(path):
    return TYPE_OF_EXT.get(os.path.splitext(path)[1].lower(), "Document/File")


def project_files(project):
    """the files of a project to publish (Source Files): the .vbp, its modules and their .frx / .ctx ..., the related
    documents (the resource file, the model of the Visual Modeler)"""
    out = []
    if project.path:
        out.append(project.path)
    folder = os.path.dirname(project.path) if project.path else ""
    vbp = getattr(project, "vbp", None)

    def add(p):
        if p and os.path.isfile(p) and p not in out:
            out.append(p)
            base = os.path.splitext(p)[0]
            for ext in (".frx", ".ctx", ".dox", ".pgx", ".dsx", ".dca", ".dcx"):
                for cand in (base + ext, base + ext.upper()):
                    if os.path.isfile(cand) and cand not in out:
                        out.append(cand)
    keys = ("Form", "Module", "Class", "UserControl", "PropertyPage", "UserDocument", "Designer", "RelatedDoc",
            "ResFile32")
    for k, v in (vbp.entries if vbp is not None else []):     # (in the order of the .vbp, as VB6's wizard lists them)
        if v is None or k.strip() not in keys:
            continue
        v = v.strip()
        if k.strip() in ("Module", "Class") and ";" in v:
            v = v.partition(";")[2].strip()
        add(os.path.normpath(os.path.join(folder, v.strip('"').replace("\\", "/"))))
    for m in project.modules:                   # (the modules not yet in the .vbp)
        add(m.path)
    return out
