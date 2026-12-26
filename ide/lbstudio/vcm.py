# LinBASIC Studio - the Visual Component Manager (Phase 60)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""View > Visual Component Manager (Phase 60): the add-in "Visual Component Manager 6.0" of the Add-In Manager (loaded
on startup, as VB6 6.0 Enterprise installs it). As VB6's (oracle VB-TESTS/DEV-60, shots p60_vcm*, p60_pub*, p60_find*):

  - the window "Visual Component Manager": a combo with the current folder, Up One Level, New Folder, Publish New
    Item, Find, Cut, Copy, Paste, Show Folders, Properties, Help; the Folders tree (VCM > Local Database > Active
    Documents ... Visual Basic > ActiveX Designer Templates, Projects, Templates ...), "Contents of '<folder>'" and the
    details pane (Component Name, Type, Description, Keywords, File Name, Author, Date Published ...); the status
    "Ready" / "<n> Items"; the first time a repository opens: "Do you want to Import the VB Templates on your system
    now?" (the templates of New Project / Add Form ... into Visual Basic\\Templates);
  - Publish: the Project Explorer's Publish > Source Files... / Build Outputs... and Publish New Item...: the Visual
    Component Manager Publish Wizard (Introduction, Select a Repository/Folder, Title and Properties, More Properties
    with Item Keywords and Add a Keyword, Select Additional File(s), COM registration, Finished!);
  - Find Items in Visual Component Manager (Named, Containing text, Of type, Keywords / Description / Annotations,
    Look In; "<n> items(s) found"), the items with their context menu: Add to project..., Save to disk..., Open...,
    Open in Visual Modeler..., Delete, Rename, Properties; Add to project of a project: Select Folder ("The folder,
    '<x>' does not exist. Would you like to create it?"), its files, then the project added ("A project with the name
    '<x>' is already loaded."); of a form, class, module ...: its file into the project's folder and the project; of a
    COM server / ActiveX control (Phase 60b, DEV-60b p60b_c*): its files into a folder, the files of the COM
    registration page registered (register_file), the reference / the control added with VB6's messages.
The repository is ours (vcmrepo: SQLite, .lbvcm); VB6's VCM.MDB opens read-only (Open Repository...), or written
as VB6's VCM writes it when Tools > Options allows it (Phase 68: vcmmdb.py; a backup of the file in the folder
vcm-backups of the settings before the first write of a session)."""
import os

from PyQt6.QtCore import Qt, QSize
from PyQt6.QtGui import QIcon, QPixmap, QPainter, QColor, QPen, QAction
from PyQt6.QtCore import QRectF
from PyQt6.QtWidgets import (QWidget, QVBoxLayout, QHBoxLayout, QToolBar, QComboBox, QTreeWidget, QTreeWidgetItem,
                             QListWidget, QListWidgetItem, QTextBrowser, QSplitter, QLabel, QMenu, QMessageBox,
                             QDialog, QLineEdit, QPushButton, QFileDialog, QCheckBox, QGroupBox, QGridLayout,
                             QStackedWidget, QFrame, QTabWidget, QPlainTextEdit, QInputDialog, QTreeWidgetItemIterator,
                             QStatusBar, QAbstractItemView, QListView)

from . import vcmrepo as R

TITLE = "Visual Component Manager"
ADDIN = "Visual Component Manager 6.0"
WIZ = "Visual Component Manager Publish Wizard"
FIND_TITLE = "Find Items in Visual Component Manager"
IMPORT_Q = ("Do you want to Import the VB Templates on your system now?\n\nIf not, you can do it at any time from the "
            "context menu on the Folders Tree.")
NO_PROJECT = "A project must be selected before this item can be added to a project."
COM_TYPES = ("COM Server Library", "ActiveX Control", "COM Server Application")


def register_file(path, unregister=False):
    """the COM registration VCM's Add to project does for the files checked on the COM registration page (VB6
    DEV-60b p60b_c12, c28: registered where they were extracted, silently): on Windows regsvr32 /s (an .exe:
    /regserver); elsewhere LinBASIC Studio's registry of components: an ActiveX project (.vbp) in lbvc's registry, a
    type library (.tlb, or an .ocx / .dll / .exe that has one) by its folder in the folders of type libraries (Tools >
    Options), which Project > References / Components and lbvc read. -> (ok, needs registration)"""
    ext = os.path.splitext(path)[1].lower()
    if os.name == "nt":
        import subprocess
        if ext not in (".dll", ".ocx", ".exe"):
            return False, False
        cmd = [path, "/unregserver" if unregister else "/regserver"] if ext == ".exe" else \
            ["regsvr32", "/s"] + (["/u"] if unregister else []) + [path]
        try:
            return subprocess.run(cmd, capture_output=True, timeout=120).returncode == 0, True
        except (OSError, subprocess.TimeoutExpired):
            return False, True
    if ext == ".vbp":
        try:
            from lbvc.driver import register_component
            register_component(path)
            return True, True
        except Exception:                       # noqa: BLE001 - not a project lbvc reads
            return False, True
    if ext not in (".tlb", ".olb", ".dll", ".ocx", ".exe"):
        return False, False
    try:
        from lbvc.typelib import TypeLib
        TypeLib.load(path)
    except Exception:                           # noqa: BLE001 - no type library in it
        return False, True
    from . import settings
    S = settings.S
    if S is not None:
        folder = os.path.dirname(os.path.abspath(path))
        have = list(S["typelib_folders"] or [])
        if unregister and folder in have:
            have.remove(folder)
        elif not unregister and folder not in have:
            have.append(folder)
        S["typelib_folders"] = have
        S.save()
    return True, True


# ---------------------------------------------------------------------------------------------------- pictures
def _pm(size=32):
    pm = QPixmap(size, size)
    pm.fill(Qt.GlobalColor.transparent)
    return pm


def type_icon(kind, size=32):
    """our own pictures of the folders and items (VCM's are Microsoft's)"""
    pm = _pm(size)
    p = QPainter(pm)
    p.setRenderHint(QPainter.RenderHint.Antialiasing)
    s = size / 32.0
    p.scale(s, s)
    ink = QColor(40, 40, 40)
    p.setPen(QPen(ink, 1))
    if kind in ("folder", "root"):
        p.setBrush(QColor(250, 214, 80) if kind == "folder" else QColor(200, 200, 200))
        p.drawRect(QRectF(3.5, 10.5, 25, 17))
        p.drawRect(QRectF(3.5, 6.5, 10, 4))
    elif kind == "database":
        p.setBrush(QColor(190, 190, 200))
        p.drawRect(QRectF(5.5, 9.5, 21, 16))
        p.drawEllipse(QRectF(5.5, 5.5, 21, 8))
        p.setBrush(QColor(60, 60, 150))
        p.drawRect(QRectF(20, 19, 4, 2))
    elif kind == "VB Project":
        p.setBrush(QColor(255, 255, 255))
        for k, c in enumerate((QColor(200, 0, 0), QColor(0, 140, 0), QColor(0, 0, 200))):
            p.setBrush(c)
            p.drawRect(QRectF(4.5 + 8 * k, 14.5 + (k % 2) * 4, 7, 7))
        p.setPen(QPen(ink, 1.5))
        p.drawLine(8, 14, 16, 6)
        p.drawLine(24, 14, 16, 6)
    elif kind == "Visual Model":
        p.setBrush(QColor(255, 255, 230))
        p.drawRect(QRectF(3.5, 4.5, 12, 10))
        p.drawRect(QRectF(16.5, 17.5, 12, 10))
        p.drawLine(9, 15, 9, 22)
        p.drawLine(9, 22, 16, 22)
    else:                                       # a page with a mark of its kind
        p.setBrush(QColor(255, 255, 255))
        p.drawRect(QRectF(7.5, 3.5, 18, 25))
        mark = {"VB Form Template": QColor(0, 0, 160), "VB Class Template": QColor(160, 0, 160),
                "VB Module Template": QColor(0, 120, 0), "VB User Control Template": QColor(160, 80, 0)}.get(
                    kind, QColor(120, 120, 120))
        p.setBrush(mark)
        p.drawRect(QRectF(11.5, 8.5, 10, 6))
        for y in (18, 21, 24):
            p.drawLine(11, y, 22, y)
    p.end()
    return QIcon(pm)


def vcm_icon(size=16):
    from . import edicons
    return edicons.icon("component_manager")


# ---------------------------------------------------------------------------------------------------- the window
class VCMWindow(QWidget):
    """the window of the Visual Component Manager (in a dock of the main window, as VB6's tool window)"""

    def __init__(self, main, quiet=False):
        super().__init__(main)
        self.main = main
        self.quiet = quiet
        self.messages = []
        self.answers = {}                       # the tests: the answer to a question by its first words
        self.repos = []
        self.clip = None                        # (cut / copy, repo, ("item" | "folder", id))
        self.show_folders = True
        lay = QVBoxLayout(self)
        lay.setContentsMargins(0, 0, 0, 0)
        lay.setSpacing(1)
        tb = QToolBar()
        tb.setIconSize(QSize(16, 16))
        self.combo = QComboBox()
        self.combo.setMinimumWidth(170)
        self.combo.activated.connect(self._combo_go)
        tb.addWidget(self.combo)
        self.toolbar = tb
        self.a_up = self._tb("Up One Level", self.up_one_level, "up")
        tb.addSeparator()
        self.a_new_folder = self._tb("New Folder", self.new_folder_ask, "newfolder")
        self.a_publish = self._tb("Publish New Item", self.publish_new_item, "new")
        self.a_find = self._tb("Find", self.find_dialog, "find")
        tb.addSeparator()
        self.a_cut = self._tb("Cut", lambda: self.cut_copy(True), "cut")
        self.a_copy = self._tb("Copy", lambda: self.cut_copy(False), "copy")
        self.a_paste = self._tb("Paste", self.paste, "paste")
        tb.addSeparator()
        self.a_folders = self._tb("Show Folders", self.toggle_folders, "folders")
        self.a_folders.setCheckable(True)
        self.a_folders.setChecked(True)
        self.a_props = self._tb("Properties", self.properties, "props")
        tb.addSeparator()
        self.a_help = self._tb("Help", self.help, "help")
        lay.addWidget(tb)
        sp = QSplitter(Qt.Orientation.Horizontal)
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["Folders"])
        self.tree.itemSelectionChanged.connect(self._folder_selected)
        self.tree.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.tree.customContextMenuRequested.connect(self._tree_menu)
        sp.addWidget(self.tree)
        right = QSplitter(Qt.Orientation.Vertical)
        box = QWidget()
        bl = QVBoxLayout(box)
        bl.setContentsMargins(0, 0, 0, 0)
        bl.setSpacing(0)
        self.contents_label = QLabel("Contents of 'VCM'")
        bl.addWidget(self.contents_label)
        self.contents = QListWidget()
        self.contents.setViewMode(QListView.ViewMode.IconMode)
        self.contents.setIconSize(QSize(32, 32))
        self.contents.setResizeMode(QListView.ResizeMode.Adjust)
        self.contents.setMovement(QListView.Movement.Static)
        self.contents.setGridSize(QSize(84, 64))
        self.contents.setWordWrap(True)
        self.contents.itemSelectionChanged.connect(self._item_selected)
        self.contents.itemDoubleClicked.connect(self._double)
        self.contents.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.contents.customContextMenuRequested.connect(self._item_menu)
        bl.addWidget(self.contents, 1)
        right.addWidget(box)
        self.details = QTextBrowser()
        right.addWidget(self.details)
        right.setSizes([200, 120])
        sp.addWidget(right)
        sp.setSizes([220, 480])
        lay.addWidget(sp, 1)
        self.status = QStatusBar()
        self.status.setSizeGripEnabled(False)
        self.status_left = QLabel("Ready")
        self.status_right = QLabel("")
        self.status.addWidget(self.status_left, 1)
        self.status.addPermanentWidget(self.status_right)
        lay.addWidget(self.status)
        self.open_local()
        for p in self._settings().get("vcm_repositories", []) or []:
            try:
                self.add_repo(self._open_repo(p))
            except R.RepoError:
                pass
        self.fill()

    def _tb(self, text, slot, icon):
        a = QAction(_tb_icon(icon), text, self)
        a.setToolTip(text)
        a.triggered.connect(slot)
        self.toolbar.addAction(a)
        return a

    def _settings(self):
        S = getattr(self.main, "S", None)
        return S if S is not None else {}

    # ------------------------------------------------------------ messages
    def message(self, text, title=TITLE, info=False):
        self.messages.append(text)
        if not self.quiet:
            (QMessageBox.information if info else QMessageBox.warning)(self, title, text)

    def ask(self, text, title=TITLE):
        """Yes / No: True for Yes (the tests: answers by the first words, else Yes)"""
        self.messages.append(text)
        if self.quiet:
            for k, v in self.answers.items():
                if text.startswith(k):
                    return v
            return True
        B = QMessageBox.StandardButton
        return QMessageBox.question(self, title, text, B.Yes | B.No) == B.Yes

    def help(self):
        if hasattr(self.main, "help_keyword"):
            self.main.help_keyword("Visual Component Manager")

    # ------------------------------------------------------------ repositories
    def open_local(self):
        from . import paths
        S = self._settings()
        first = not os.path.exists(os.path.join(paths.config_dir(), "vcm.lbvcm"))
        repo = R.Repository.local(paths.config_dir())
        self.add_repo(repo)
        if first and not S.get("vcm_templates_asked", False):
            if isinstance(S, dict):
                S["vcm_templates_asked"] = True
            else:
                S["vcm_templates_asked"] = True
                S.save()
            if self.ask(IMPORT_Q):
                self.import_templates(repo)

    def _open_repo(self, path):
        """a repository by its file; VB6's VCM.MDB writable when Tools > Options allows it (Phase 68), the backup of
        the file before the first write of the session in vcm-backups of the folder of the settings"""
        from . import paths
        S = self._settings()
        return R.open_repository(path, bool(S.get("vcm_mdb_write", False)),
                                 os.path.join(paths.config_dir(), "vcm-backups"))

    def add_repo(self, repo):
        self.repos.append(repo)
        return repo

    def open_repository(self, path=None):
        """the context menu of VCM: Open Repository... - one of ours (.lbvcm) or VB6's VCM.MDB (read-only, or
        written when Tools > Options allows it)"""
        if path is None:
            if self.quiet:
                return None
            path, _ = QFileDialog.getOpenFileName(self, "Open Repository Database", "",
                                                  "Repositories (*.lbvcm *.mdb);;All Files (*)")
            if not path:
                return None
        if any(r.path and os.path.abspath(r.path) == os.path.abspath(path) for r in self.repos):
            self.message(f"'{os.path.basename(path)}' is Already Open!")
            return None
        try:
            repo = self._open_repo(path)
        except R.RepoError as e:
            self.message(str(e))
            return None
        self.add_repo(repo)
        S = self._settings()
        lst = list(S.get("vcm_repositories", []) or [])
        if path not in lst:
            lst.append(path)
            S["vcm_repositories"] = lst
            if hasattr(S, "save"):
                S.save()
        self.fill()
        return repo

    def new_repository(self, path=None):
        if path is None:
            if self.quiet:
                return None
            path, _ = QFileDialog.getSaveFileName(self, "Create Repository Database", "", "Repositories (*.lbvcm)")
            if not path:
                return None
        if not path.lower().endswith(".lbvcm"):
            path += ".lbvcm"
        repo = R.Repository(path, title=os.path.splitext(os.path.basename(path))[0])
        self.add_repo(repo)
        S = self._settings()
        lst = list(S.get("vcm_repositories", []) or [])
        lst.append(path)
        S["vcm_repositories"] = lst
        if hasattr(S, "save"):
            S.save()
        self.fill()
        return repo

    def close_repository(self, repo):
        if repo is self.repos[0]:
            return
        self.repos.remove(repo)
        S = self._settings()
        S["vcm_repositories"] = [p for p in (S.get("vcm_repositories", []) or []) if p != repo.path]
        if hasattr(S, "save"):
            S.save()
        self.fill(keep=False)
        repo.close()

    # ------------------------------------------------------------ the tree
    def fill(self, keep=True):
        sel = self.current() if keep else None
        self.tree.blockSignals(True)
        self.tree.clear()
        top = QTreeWidgetItem(["VCM"])
        top.setIcon(0, vcm_icon())
        top.setData(0, Qt.ItemDataRole.UserRole, None)
        self.tree.addTopLevelItem(top)
        for repo in self.repos:
            self._add_folder(top, repo, repo.root(), repo.title if repo is not self.repos[0] else R.LOCAL)
        top.setExpanded(True)
        self.tree.blockSignals(False)
        if sel and sel[0] is not None:
            self.select_folder_id(*sel)
        else:
            self.tree.setCurrentItem(top)
        self._folder_selected()

    def _add_folder(self, parent, repo, fid, name=None):
        it = QTreeWidgetItem([name or repo.folder_name(fid)])
        it.setIcon(0, type_icon("database" if fid == repo.root() else "folder", 16))
        it.setData(0, Qt.ItemDataRole.UserRole, (repo, fid))
        parent.addChild(it)
        for sub in repo.subfolders(fid):
            self._add_folder(it, repo, sub)
        return it

    def current(self):
        it = self.tree.currentItem()
        d = it.data(0, Qt.ItemDataRole.UserRole) if it is not None else None
        return d if d else (None, None)

    def select_folder_id(self, repo, fid):
        it = QTreeWidgetItemIterator(self.tree)
        while it.value():
            d = it.value().data(0, Qt.ItemDataRole.UserRole)
            if d and d[0] is repo and d[1] == fid:
                self.tree.setCurrentItem(it.value())
                self._folder_selected()
                return True
            it += 1
        return False

    def select_folder(self, *names, repo=None):
        """the tests: a folder by its path under the repository (select_folder("Visual Basic", "Projects"))"""
        repo = repo or self.repos[0]
        fid = repo.find_folder(*names)
        return fid is not None and self.select_folder_id(repo, fid)

    def _combo_go(self, i):
        d = self.combo.itemData(i)
        if d:
            self.select_folder_id(*d)

    def _folder_selected(self):
        repo, fid = self.current()
        self.contents.clear()
        self.combo.blockSignals(True)
        self.combo.clear()
        if repo is None:
            self.contents_label.setText("Contents of 'VCM'")
            for r in self.repos:
                it = QListWidgetItem(type_icon("database"), R.LOCAL if r is self.repos[0] else r.title)
                it.setData(Qt.ItemDataRole.UserRole, ("folder", r, r.root()))
                self.contents.addItem(it)
            self.combo.addItem(vcm_icon(), "VCM", None)
        else:
            name = R.LOCAL if (fid == repo.root() and repo is self.repos[0]) else \
                (repo.title if fid == repo.root() else repo.folder_name(fid))
            self.contents_label.setText(f"Contents of '{name}'")
            for sub in repo.subfolders(fid):
                it = QListWidgetItem(type_icon("folder"), repo.folder_name(sub))
                it.setData(Qt.ItemDataRole.UserRole, ("folder", repo, sub))
                self.contents.addItem(it)
            for item in repo.items(fid):
                it = QListWidgetItem(type_icon(item.type or ""), item.name)
                it.setData(Qt.ItemDataRole.UserRole, ("item", repo, item.id))
                self.contents.addItem(it)
            path = []
            f = fid
            while f is not None:
                path.insert(0, f)
                f = repo.parent(f)
            self.combo.addItem(vcm_icon(), "VCM", None)
            for k, f in enumerate(path):
                n = R.LOCAL if (k == 0 and repo is self.repos[0]) else (repo.title if k == 0 else repo.folder_name(f))
                self.combo.addItem(type_icon("database" if k == 0 else "folder", 16), "  " * (k + 1) + n, (repo, f))
            self.combo.setCurrentIndex(self.combo.count() - 1)
        self.combo.blockSignals(False)
        self.status_left.setText("Ready")
        self.status_right.setText(f"{self.contents.count()} Items")
        self.a_up.setEnabled(repo is not None)
        ro = repo is None or repo.read_only
        for a in (self.a_new_folder, self.a_publish, self.a_cut, self.a_paste):
            a.setEnabled(not ro)
        self.details.clear()
        if self.contents.count():
            self.contents.setCurrentRow(0)
            self._item_selected()

    def up_one_level(self):
        repo, fid = self.current()
        if repo is None:
            return
        parent = repo.parent(fid)
        if parent is None:
            self.tree.setCurrentItem(self.tree.topLevelItem(0))
            self._folder_selected()
        else:
            self.select_folder_id(repo, parent)

    def toggle_folders(self):
        self.show_folders = not self.tree.isVisible()
        self.tree.setVisible(self.show_folders)
        self.a_folders.setChecked(self.show_folders)

    # ------------------------------------------------------------ the contents
    def shown(self):
        """the tests: the names in the contents"""
        return [self.contents.item(i).text() for i in range(self.contents.count())]

    def selected(self):
        it = self.contents.currentItem()
        return it.data(Qt.ItemDataRole.UserRole) if it is not None else None

    def select_item(self, name):
        for i in range(self.contents.count()):
            if self.contents.item(i).text().lower() == name.lower():
                self.contents.setCurrentRow(i)
                self._item_selected()
                return True
        return False

    def details_text(self):
        return self.details.toPlainText()

    def _item_selected(self):
        d = self.selected()
        if not d:
            self.details.clear()
            return
        kind, repo, oid = d
        if kind == "folder":
            name = R.LOCAL if (oid == repo.root() and repo is self.repos[0]) else repo.folder_name(oid)
            rows = [("Component Name", name), ("Type", "Folder")]
        else:
            it = repo.item(oid)
            rows = [("Component Name", it.name), ("Type", it.type or ""), ("Description", it.description or ""),
                    ("Keywords", ", ".join(it.keywords)), ("File Name", ", ".join(it.files)),
                    ("Author", it.author or ""), ("Date Published", R.date_text(it.date_published))]
            if it.date_republished:
                rows += [("Date Last Republished", R.date_text(it.date_republished)),
                         ("Republished by Author", it.republished_by or "")]
            if it.annotations:
                rows.append(("User Annotations", it.annotations))
            rows = [r for r in rows if r[1] or r[0] in ("Component Name", "Type")]
        esc = lambda s: str(s).replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
        self.details.setHtml("<br>".join(f"<b>{esc(k)} :</b> {esc(v)}" for k, v in rows))

    def _double(self, it):
        kind, repo, oid = it.data(Qt.ItemDataRole.UserRole)
        if kind == "folder":
            self.select_folder_id(repo, oid)
        else:
            self.add_to_project(repo, oid)

    # ------------------------------------------------------------ menus
    def item_menu(self, repo, iid):
        """the context menu of an item (also for the tests: the texts)"""
        it = repo.item(iid)
        m = QMenu(self)
        if it.type == "Visual Model":
            m.addAction("Open in Visual Modeler...", lambda: self.open_model(repo, iid))
        if it.type in R.VB_FILE_TYPES or it.type in ("VB Project", "VB Project Template", "VB Sample") or \
                it.type in COM_TYPES:
            m.addAction("Add to project...", lambda: self.add_to_project(repo, iid))
        m.addAction("Save to disk...", lambda: self.save_to_disk(repo, iid))
        m.addAction("Open...", lambda: self.open_item(repo, iid))
        m.addSeparator()
        m.addAction("Find...", self.find_dialog)
        m.addSeparator()
        ro = repo.read_only
        for text, slot in (("Cut", lambda: self.cut_copy(True)), ("Copy", lambda: self.cut_copy(False)),
                           ("Delete", lambda: self.delete_item(repo, iid)),
                           ("Rename", lambda: self.rename_item(repo, iid))):
            a = m.addAction(text, slot)
            a.setEnabled(not ro or text == "Copy")
        m.addSeparator()
        m.addAction("Properties...", lambda: self.properties(repo, iid))
        return m

    def folder_menu(self, repo, fid):
        m = QMenu(self)
        ro = repo is None or repo.read_only
        if repo is not None:
            nm = m.addMenu("New")
            nm.addAction("Folder", lambda: self.new_folder_ask(repo, fid)).setEnabled(not ro)
            nm.addAction("Item...", lambda: self.publish_new_item(repo, fid)).setEnabled(not ro)
            m.addAction("Import VB Templates", lambda: self.import_templates(repo)).setEnabled(not ro)
            m.addSeparator()
            m.addAction("Paste", self.paste).setEnabled(not ro and self.clip is not None)
            m.addAction("Delete Folder", lambda: self.delete_folder(repo, fid)).setEnabled(
                not ro and fid != repo.root())
            m.addAction("Rename", lambda: self.rename_folder(repo, fid)).setEnabled(not ro and fid != repo.root())
            m.addSeparator()
        m.addAction("Find...", self.find_dialog)
        m.addAction("Refresh", lambda: self.fill())
        m.addSeparator()
        m.addAction("Open Repository...", self.open_repository)
        m.addAction("New Repository...", self.new_repository)
        if repo is not None and repo is not self.repos[0] and fid == repo.root():
            m.addAction("Close Repository", lambda: self.close_repository(repo))
        return m

    def _tree_menu(self, pos):
        it = self.tree.itemAt(pos)
        if it is not None:
            self.tree.setCurrentItem(it)
        repo, fid = self.current()
        self.folder_menu(repo, fid).exec(self.tree.viewport().mapToGlobal(pos))

    def _item_menu(self, pos):
        it = self.contents.itemAt(pos)
        if it is None:
            repo, fid = self.current()
            self.folder_menu(repo, fid).exec(self.contents.viewport().mapToGlobal(pos))
            return
        self.contents.setCurrentItem(it)
        kind, repo, oid = it.data(Qt.ItemDataRole.UserRole)
        m = self.item_menu(repo, oid) if kind == "item" else self.folder_menu(repo, oid)
        m.exec(self.contents.viewport().mapToGlobal(pos))

    # ------------------------------------------------------------ folders
    def new_folder_ask(self, repo=None, fid=None, name=None):
        if repo is None:
            repo, fid = self.current()
        if repo is None or repo.read_only:
            return None
        if name is None:
            if self.quiet:
                return None
            name, ok = QInputDialog.getText(self, "New Folder", "Enter the name of the new folder:")
            if not ok:
                return None
        try:
            new = repo.new_folder(fid, name.strip())
        except R.RepoError as e:
            self.message(str(e))
            return None
        self.fill()
        self.select_folder_id(repo, fid)
        return new

    def delete_folder(self, repo, fid):
        if not self.ask(f"Are you sure you want to delete the '{repo.folder_name(fid)}' Folder and all Items it "
                        "contains?", "Delete Folder"):
            return
        parent = repo.parent(fid)
        try:
            repo.delete_folder(fid)
        except R.RepoError as e:
            self.message(str(e))
            return
        self.fill(keep=False)
        self.select_folder_id(repo, parent)

    def rename_folder(self, repo, fid, name=None):
        if name is None and not self.quiet:
            name, ok = QInputDialog.getText(self, "Rename", "Name:", text=repo.folder_name(fid))
            if not ok:
                return
        if name:
            try:
                repo.rename_folder(fid, name)
            except R.RepoError as e:             # (VB6's VCM.MDB that cannot be written now)
                self.message(str(e))
            self.fill()

    # ------------------------------------------------------------ items
    def delete_item(self, repo, iid):
        it = repo.item(iid)
        if not self.ask(f"Are you sure you want to delete '{it.name}'?"):
            return
        try:
            repo.delete_item(iid)
        except R.RepoError as e:
            self.message(str(e))
        self._folder_selected()

    def rename_item(self, repo, iid, name=None):
        if name is None and not self.quiet:
            name, ok = QInputDialog.getText(self, "Rename", "Name:", text=repo.item(iid).name)
            if not ok:
                return
        if name:
            try:
                repo.update_item(iid, name=name)
            except R.RepoError as e:
                self.message(str(e))
            self._folder_selected()

    def cut_copy(self, cut):
        d = self.selected()
        if not d:
            repo, fid = self.current()
            if repo is None:
                return
            d = ("folder", repo, fid)
        kind, repo, oid = d
        self.clip = ("cut" if cut else "copy", repo, kind, oid)

    def paste(self):
        if self.clip is None:
            return
        how, src, kind, oid = self.clip
        repo, fid = self.current()
        if repo is None or repo.read_only:
            return
        try:
            if kind == "item":
                if src is repo and how == "cut":
                    repo.move_item(oid, fid)
                elif src is repo:
                    name = src.item(oid).name
                    repo.copy_item(oid, fid, name if repo.item_by_name(fid, name) is None else f"Copy of {name}")
                else:
                    self._copy_between(src, oid, repo, fid)
                    if how == "cut" and not src.read_only:
                        src.delete_item(oid)
            elif src is repo and how == "cut":
                repo.move_folder(oid, fid)
        except R.RepoError as e:
            self.message(str(e))
            return
        if how == "cut":
            self.clip = None
        self.fill()

    def _copy_between(self, src, iid, dst, fid):
        """an item of one repository into another (VB6's VCM.MDB -> ours)"""
        import tempfile
        it = src.item(iid)
        d = tempfile.mkdtemp(prefix="lbvcm-")
        paths = src.extract(iid, d)
        return dst.publish(fid, it.name, it.type, paths, it.author or "", it.description or "", it.keywords,
                           it.annotations or "", paths[0] if paths else None, bool(it.has_source), bool(it.has_doc),
                           bool(it.has_help), bool(it.has_sample), src.registered(iid))

    def properties(self, repo=None, iid=None):
        if repo is None:
            d = self.selected()
            if not d or d[0] != "item":
                return
            repo, iid = d[1], d[2]
        dlg = ItemProperties(self, repo, iid)
        if self.quiet:
            return dlg
        if dlg.exec():
            dlg.apply()
            self._item_selected()
        return dlg

    def save_to_disk(self, repo, iid, folder=None):
        if folder is None:
            if self.quiet:
                return []
            folder = QFileDialog.getExistingDirectory(self, "Select Install Location")
            if not folder:
                return []
        return repo.extract(iid, folder, overwrite=lambda n: self.ask(f"'{n}' already exists, overwrite it?"))

    def open_item(self, repo, iid):
        """Open...: a project opens in the IDE (its files into a folder first), a document with its program"""
        it = repo.item(iid)
        if it.type in ("VB Project", "VB Project Template", "VB Sample") or it.type in R.VB_FILE_TYPES:
            return self.add_to_project(repo, iid)
        import tempfile
        paths = repo.extract(iid, tempfile.mkdtemp(prefix="lbvcm-"))
        if paths and not self.quiet:
            from . import filewatch
            if hasattr(filewatch, "open_with_system"):
                filewatch.open_with_system(paths[0])
            else:
                from PyQt6.QtGui import QDesktopServices
                from PyQt6.QtCore import QUrl
                QDesktopServices.openUrl(QUrl.fromLocalFile(paths[0]))
        return paths

    def open_model(self, repo, iid):
        import tempfile
        paths = repo.extract(iid, tempfile.mkdtemp(prefix="lbvcm-"))
        mdl = next((p for p in paths if p.lower().endswith(".mdl")), None)
        if mdl and hasattr(self.main, "visual_modeler"):
            return self.main.visual_modeler(path=mdl)
        return None

    def add_to_project(self, repo, iid, folder=None):
        """Add to project...: a project (its files into a folder, then the project into the group), a form / class /
        module ... (its file into the folder of the project, then into the project)"""
        it = repo.item(iid)
        main = self.main
        if it.type in ("VB Project", "VB Project Template", "VB Sample"):
            if folder is None:
                if self.quiet:
                    return None
                dlg = SelectFolder(self, os.path.dirname(getattr(getattr(main, "project", None), "path", "") or "") or
                                   os.path.expanduser("~"))
                if not dlg.exec():
                    return None
                folder = dlg.path.text().strip()
            if not os.path.isdir(folder):
                if not self.ask(f"The folder, '{folder}' does not exist. Would you like to create it?"):
                    return None
                os.makedirs(folder, exist_ok=True)
            paths = repo.extract(iid, folder, overwrite=lambda n: self.ask(f"'{n}' already exists, overwrite it?"))
            repo.used(iid)
            vbp = next((p for p in paths if p.lower().endswith((".vbp", ".vbg"))), None)
            if vbp is None:
                return paths
            from .vbmodel import VBProject
            try:
                name = VBProject.open(vbp, main.codepage() if hasattr(main, "codepage") else None).name
            except Exception:                   # noqa: BLE001 - the project could not be read
                name = None
            loaded = [p for p in (main.group.projects if getattr(main, "group", None) else
                                  ([main.project] if getattr(main, "project", None) else []))]
            if name and any(p.name.lower() == name.lower() for p in loaded):
                self.message(f"A project with the name '{name}' is already loaded.", info=True)
                return paths
            if getattr(main, "project", None) is None:
                main.open_project(vbp)
            elif hasattr(main, "add_project"):
                main.add_project(path=vbp)
            return paths
        if it.type in R.VB_FILE_TYPES:
            project = getattr(main, "project", None)
            if project is None:
                self.message(NO_PROJECT)
                return None
            folder = folder or (os.path.dirname(project.path) if project.path else None)
            if folder is None:
                if self.quiet:
                    return None
                folder = QFileDialog.getExistingDirectory(self, "Select Install Location")
                if not folder:
                    return None
            paths = repo.extract(iid, folder, overwrite=lambda n: self.ask(f"'{n}' already exists, overwrite it?"))
            repo.used(iid)
            exts = (".frm", ".bas", ".cls", ".ctl", ".dob", ".pag", ".dsr")
            for p in paths:
                if p.lower().endswith(exts) and project.module_by_path(p) is None:
                    if hasattr(main, "add_file_path"):
                        main.add_file_path(p)
            return paths
        if it.type in COM_TYPES:
            return self.add_com(repo, iid, folder)
        if self.ask("Item is not applicable in this context, would you like to extract the files anyway?"):
            return self.save_to_disk(repo, iid, folder)
        return None

    def add_com(self, repo, iid, folder=None):
        """Add to project... of a COM server / ActiveX control (VB6 DEV-60b p60b_c23 .. c28): Select Folder ("does not
        exist...create it?"), its files there, the files the COM registration page checked registered there
        ("Unable to register '<x>'!"), then a reference to the server ("A Reference to the '<x>' Server has been
        successfully added to your Project.") or the control in the toolbox ("The '<x>' Control has been
        successfully added to the Toolbox.")"""
        it = repo.item(iid)
        main = self.main
        project = getattr(main, "project", None)
        if project is None:
            self.message(NO_PROJECT)
            return None
        if folder is None:
            if self.quiet:
                return None
            dlg = SelectFolder(self, os.path.dirname(project.path or "") or os.path.expanduser("~"))
            if not dlg.exec():
                return None
            folder = dlg.path.text().strip()
        if not os.path.isdir(folder):
            if not self.ask(f"The folder, '{folder}' does not exist. Would you like to create it?"):
                return None
            os.makedirs(folder, exist_ok=True)
        paths = repo.extract(iid, folder, overwrite=lambda n: self.ask(f"'{n}' already exists, overwrite it?"))
        repo.used(iid)
        reg = {n.lower() for n in repo.registered(iid)}
        self.registered_now = []
        for p in paths:
            if os.path.basename(p).lower() not in reg:
                continue
            ok, needs = register_file(p)
            if ok:
                self.registered_now.append(p)
            elif not needs:
                self.message(f"'{os.path.basename(p)}' does not require Registration!", info=True)
            else:
                self.message(f"Unable to register '{os.path.basename(p)}'!")
        primary = next((p for p in paths if os.path.basename(p).lower() == (it.primary_file or "").lower()),
                       paths[0] if paths else None)
        if primary is None:
            return paths
        if it.type == "ActiveX Control":
            if self._add_control(project, primary):
                if hasattr(main, "refresh_toolbox"):
                    main.refresh_toolbox()
                self.message(f"The '{it.name}' Control has been successfully added to the Toolbox.", info=True)
            else:
                self.message("Unable to add the Control, please ensure that it is not already in the toolbox")
        else:
            if self._add_reference(project, primary):
                self.message(f"A Reference to the '{it.name}' Server has been successfully added to your Project.",
                             info=True)
            else:
                self.message("Unable to add the Reference, please try the Project|References dialog.")
        if hasattr(main, "update_title"):
            main.update_title()
        return paths

    @staticmethod
    def _add_reference(project, path):
        """Reference=*\\G{guid}#ver#0#<the path from the project>#<the description of the type library> (VB6 DEV-60b
        Host.vbp)"""
        try:
            from lbvc.typelib import TypeLib
            from lbvc.reflibs import reference_line
            lib = TypeLib.load(path)
        except Exception:                       # noqa: BLE001 - no type library
            return False
        base = os.path.dirname(project.path) if project.path else os.getcwd()
        rel = os.path.relpath(path, base).replace("/", "\\")
        project.add_references([reference_line((lib.guid or "").upper(), "%x.%x" % tuple(lib.version[:2]), "0", rel,
                                               lib.helpstring or lib.name)])
        return True

    @staticmethod
    def _add_control(project, path):
        try:
            from lbvc.typelib import TypeLib
            from .ocxlib import ext_lib
            lib = TypeLib.load(path)
            ol = ext_lib((lib.guid or "").upper(), "%x.%x" % tuple(lib.version[:2]), "0", os.path.basename(path),
                         path=path)
        except Exception:                       # noqa: BLE001 - no controls in it
            return False
        if ol is None:
            return False
        keys = list(project.components()) if hasattr(project, "components") else []
        if ol.key in keys:
            return False
        project.set_components(keys + [ol.key])
        return True

    # ------------------------------------------------------------ publish
    def default_folder(self, type_):
        repo, fid = self.current()
        if repo is not None and not repo.read_only and fid != repo.root():
            return repo, fid
        repo = self.repos[0]
        return repo, repo.find_folder(*R.FOLDER_OF_TYPE.get(type_, ("Documents/Misc. Files",))) or repo.root()

    def publish_project(self, project, outputs=False):
        """Publish > Source Files... / Build Outputs... of the Project Explorer: the Publish Wizard"""
        if project.path is None or project.untitled or project.any_dirty():
            name = project.name
            self.message(f"'{name}' must be saved before it can be published.")
            if project.path is None or project.untitled:
                return None
        if outputs:
            exe = project_output(project)
            if exe is None:
                self.message("Primary File does not exist.")
                return None
            files = [exe]
            type_ = R.type_of_file(exe) if not exe.lower().endswith(".exe") else (
                "COM Server Application" if project.ptype == "OleExe" else "Standard Binary")
            if project.ptype in ("OleDll", "Control"):
                type_ = "ActiveX Control" if project.ptype == "Control" else "COM Server Library"
        else:
            files = R.project_files(project)
            type_ = "VB Project"
        return self.publish_wizard(project.name, files, type_, has_source=not outputs)

    def publish_new_item(self, repo=None, fid=None, path=None):
        if path is None:
            if self.quiet:
                return None
            path, _ = QFileDialog.getOpenFileName(self, "Primary File", "", "All Files (*)")
            if not path:
                return None
        name = os.path.splitext(os.path.basename(path))[0]
        if repo is not None:
            self.select_folder_id(repo, fid)
        return self.publish_wizard(name, [path], R.type_of_file(path),
                                   has_source=os.path.splitext(path)[1].lower() in (".frm", ".bas", ".cls", ".ctl",
                                                                                    ".dob", ".pag", ".vbp"))

    def publish_wizard(self, name, files, type_, has_source=True):
        wz = PublishWizard(self, name, files, type_, has_source)
        self.last_wizard = wz
        if self.quiet:
            return wz
        wz.exec()
        return wz

    # ------------------------------------------------------------ find
    def find_dialog(self):
        dlg = FindDialog(self)
        self.last_find = dlg
        if not self.quiet:
            dlg.show()
        return dlg

    # ------------------------------------------------------------ templates
    def import_templates(self, repo=None):
        """the templates of New Project / Add Form ... into Visual Basic\\Templates (VCM's Import VB Templates)"""
        repo = repo or self.repos[0]
        if repo.read_only:
            return 0
        from . import templdlg
        n = 0
        kinds = [("Forms", "Form", "VB Form Template"), ("MDI Forms", "MDIForm", "VB MDI Form Template"),
                 ("Modules", "Module", "VB Module Template"), ("Classes", "Class", "VB Class Template"),
                 ("User Controls", "UserControl", "VB User Control Template"),
                 ("Property Pages", "PropertyPage", "VB Property Page Template"),
                 ("User Documents", "UserDocument", "VB User Document Template")]
        for folder, kind, type_ in kinds:
            fid = repo.find_folder("Visual Basic", "Templates", folder)
            src = templdlg.folder_of(self.main, templdlg.KINDS[kind][1])
            if fid is None or not os.path.isdir(src):
                continue
            ext = templdlg.KINDS[kind][3]
            for fn in sorted(os.listdir(src)):
                p = os.path.join(src, fn)
                if not fn.lower().endswith(ext) or repo.item_by_name(fid, os.path.splitext(fn)[0]) is not None:
                    continue
                files = [p] + [os.path.splitext(p)[0] + x for x in (".frx", ".ctx", ".pgx", ".dox")
                               if os.path.isfile(os.path.splitext(p)[0] + x)]
                repo.publish(fid, os.path.splitext(fn)[0], type_, files, "", "", ["Template"], has_source=True)
                n += 1
        fid = repo.find_folder("Visual Basic", "Templates", "Project Templates")
        src = templdlg.folder_of(self.main, "Projects")
        if fid is not None and os.path.isdir(src):
            for fn in sorted(os.listdir(src)):
                if fn.lower().endswith(".vbp") and repo.item_by_name(fid, os.path.splitext(fn)[0]) is None:
                    from .vbmodel import VBProject
                    try:
                        q = VBProject.open(os.path.join(src, fn), "cp1252")
                        files = R.project_files(q)
                    except Exception:           # noqa: BLE001 - a template that does not open: its .vbp only
                        files = [os.path.join(src, fn)]
                    repo.publish(fid, os.path.splitext(fn)[0], "VB Project Template", files, "", "", ["Template"],
                                 has_source=True)
                    n += 1
        if self.tree.topLevelItemCount():
            self.fill()
        return n


def project_output(project):
    """the program Make wrote (its ExeName32 / Path32 next to the project), or None"""
    folder = os.path.dirname(project.path)
    exe = project.vbp.get("ExeName32") or (project.name + ".exe")
    sub = project.vbp.get("Path32") or ""
    for d in (os.path.join(folder, sub.replace("\\", "/")) if sub else folder, folder):
        for cand in (exe, os.path.splitext(exe)[0]):
            p = os.path.join(d, cand)
            if os.path.isfile(p):
                return p
    return None


def _tb_icon(name):
    pm = _pm(16)
    p = QPainter(pm)
    p.setRenderHint(QPainter.RenderHint.Antialiasing)
    ink = QColor(0, 0, 0)
    p.setPen(QPen(ink, 1))
    if name in ("up", "newfolder", "folders"):
        p.setBrush(QColor(250, 214, 80))
        p.drawRect(QRectF(1.5, 5.5, 13, 9))
        p.drawRect(QRectF(1.5, 3.5, 5, 2))
        if name == "up":
            p.setPen(QPen(QColor(0, 0, 0), 1.5))
            p.drawLine(8, 12, 8, 7)
            p.drawLine(6, 9, 8, 7)
            p.drawLine(10, 9, 8, 7)
        elif name == "newfolder":
            p.setPen(QPen(QColor(200, 0, 0), 1.5))
            p.drawLine(12, 1, 12, 6)
            p.drawLine(10, 3, 14, 3)
        else:
            p.setPen(QPen(ink, 1))
            p.drawLine(4, 9, 12, 9)
            p.drawLine(4, 12, 12, 12)
    elif name == "new":
        p.setBrush(QColor(255, 255, 255))
        p.drawRect(QRectF(3.5, 1.5, 9, 13))
    elif name == "find":
        p.setBrush(QColor(200, 230, 255))
        p.drawEllipse(QRectF(1.5, 4.5, 6, 6))
        p.drawEllipse(QRectF(8.5, 4.5, 6, 6))
    elif name in ("cut", "copy", "paste", "props"):
        p.setBrush(QColor(255, 255, 255))
        if name == "cut":
            p.drawEllipse(QRectF(2, 10, 4, 4))
            p.drawEllipse(QRectF(10, 10, 4, 4))
            p.drawLine(5, 10, 11, 1)
            p.drawLine(11, 10, 5, 1)
        elif name == "copy":
            p.drawRect(QRectF(1.5, 1.5, 8, 9))
            p.drawRect(QRectF(6.5, 5.5, 8, 9))
        elif name == "paste":
            p.setBrush(QColor(200, 160, 90))
            p.drawRect(QRectF(2.5, 2.5, 10, 12))
            p.setBrush(QColor(255, 255, 255))
            p.drawRect(QRectF(6.5, 6.5, 8, 8))
        else:
            p.drawRect(QRectF(2.5, 2.5, 11, 11))
            for y in (5, 8, 11):
                p.drawLine(5, y, 11, y)
    elif name == "help":
        p.setPen(QColor(0, 0, 128))
        f = p.font()
        f.setBold(True)
        f.setPixelSize(13)
        p.setFont(f)
        p.drawText(QRectF(0, 0, 16, 16), int(Qt.AlignmentFlag.AlignCenter), "?")
    p.end()
    return QIcon(pm)


# ---------------------------------------------------------------------------------------------------- dialogs
class SelectFolder(QDialog):
    """Add to project of a project: "Select Folder:" - Enter or select a destination folder."""

    def __init__(self, parent, start):
        super().__init__(parent)
        self.setWindowTitle("Select Folder:")
        lay = QGridLayout(self)
        lay.addWidget(QLabel("Enter or select a destination folder."), 0, 0, 1, 2)
        lay.addWidget(QLabel("&Path:"), 1, 0, 1, 2)
        self.path = QLineEdit(start)
        lay.addWidget(self.path, 2, 0)
        b = QPushButton("&Browse...")
        b.clicked.connect(self._browse)
        lay.addWidget(b, 2, 1)
        row = QHBoxLayout()
        row.addStretch(1)
        for text, slot in (("OK", self.accept), ("Cancel", self.reject)):
            bb = QPushButton(text)
            bb.clicked.connect(slot)
            row.addWidget(bb)
        lay.addLayout(row, 3, 0, 1, 2)
        self.resize(420, 120)

    def _browse(self):
        d = QFileDialog.getExistingDirectory(self, "Select Folder", self.path.text())
        if d:
            self.path.setText(d)


class KeywordsDialog(QDialog):
    """Item Keywords: List Keywords in, Available Keywords, Selected Keywords, >> > < <<, Add a Keyword"""

    def __init__(self, parent, repos, selected):
        super().__init__(parent)
        self.setWindowTitle("Item Keywords")
        self.repos = repos
        lay = QGridLayout(self)
        lay.addWidget(QLabel("&List Keywords in:"), 0, 0, 1, 3)
        self.in_combo = QComboBox()
        for r in repos:
            self.in_combo.addItem(R.LOCAL if r is repos[0] else r.title, r)
        self.in_combo.currentIndexChanged.connect(self._fill)
        lay.addWidget(self.in_combo, 1, 0, 1, 3)
        lay.addWidget(QLabel("&Available Keywords"), 2, 0)
        lay.addWidget(QLabel("&Selected Keywords"), 2, 2)
        self.available = QListWidget()
        self.selected = QListWidget()
        for k in selected:
            self.selected.addItem(k)
        lay.addWidget(self.available, 3, 0)
        mid = QVBoxLayout()
        for text, slot in ((">>", self.add_all), (">", self.add_one), ("<", self.remove_one), ("<<", self.remove_all)):
            b = QPushButton(text)
            b.setFixedWidth(34)
            b.clicked.connect(slot)
            mid.addWidget(b)
        mid.addStretch(1)
        lay.addLayout(mid, 3, 1)
        lay.addWidget(self.selected, 3, 2)
        side = QVBoxLayout()
        b = QPushButton("+")
        b.setToolTip("Add a Keyword")
        b.setFixedWidth(30)
        b.clicked.connect(lambda: self.new_keyword())
        side.addWidget(b)
        side.addStretch(1)
        lay.addLayout(side, 3, 3)
        row = QHBoxLayout()
        row.addStretch(1)
        for text, slot in (("OK", self.accept), ("Cancel", self.reject)):
            bb = QPushButton(text)
            bb.clicked.connect(slot)
            row.addWidget(bb)
        lay.addLayout(row, 4, 0, 1, 4)
        self._fill()

    def _fill(self):
        repo = self.in_combo.currentData()
        self.available.clear()
        for k in repo.keywords() if repo is not None else []:
            self.available.addItem(k)

    def chosen(self):
        return [self.selected.item(i).text() for i in range(self.selected.count())]

    def _add(self, k):
        if k and k.lower() not in [x.lower() for x in self.chosen()]:
            self.selected.addItem(k)

    def add_one(self, name=None):
        if name is None:
            it = self.available.currentItem()
            name = it.text() if it is not None else None
        self._add(name)

    def add_all(self):
        for i in range(self.available.count()):
            self._add(self.available.item(i).text())

    def remove_one(self):
        r = self.selected.currentRow()
        if r >= 0:
            self.selected.takeItem(r)

    def remove_all(self):
        self.selected.clear()

    def new_keyword(self, name=None):
        """the + button: "Add a Keyword" - Enter New Keyword:"""
        if name is None:
            name, ok = QInputDialog.getText(self, "Add a Keyword", "Enter New Keyword:")
            if not ok:
                return
        name = name.strip()
        if not name:
            return
        repo = self.in_combo.currentData()
        if repo is not None and not repo.read_only:
            repo.add_keyword(name)
            self._fill()
        self._add(name)


class PublishWizard(QDialog):
    """the Visual Component Manager Publish Wizard (VB6 DEV-60 p60_pub4 .. p60_pub15)"""
    KEYS = ["intro", "folder", "props", "more", "files", "com", "finish"]
    TITLES = {"intro": "Introduction", "folder": "Select a Repository/Folder", "props": "Title and Properties",
              "more": "More Properties", "files": "Select Additional File(s)", "com": "COM registration",
              "finish": "Finished!"}

    def __init__(self, vcm, name, files, type_, has_source=True):
        super().__init__(vcm)
        self.vcm = vcm
        self.files = list(files)
        self.published = None
        self._prefilled = None
        S = vcm._settings()
        outer = QVBoxLayout(self)
        body = QHBoxLayout()
        self.picture = QLabel()
        self.picture.setFixedSize(150, 200)
        self.picture.setStyleSheet("background: #3a8a8a;")
        body.addWidget(self.picture, 0, Qt.AlignmentFlag.AlignTop)
        self.stack = QStackedWidget()
        body.addWidget(self.stack, 1)
        outer.addLayout(body, 1)
        line = QFrame()
        line.setFrameShape(QFrame.Shape.HLine)
        outer.addWidget(line)
        row = QHBoxLayout()
        b = QPushButton("Help")
        b.clicked.connect(vcm.help)
        row.addWidget(b)
        row.addStretch(1)
        self.b_cancel = QPushButton("Cancel")
        self.b_back = QPushButton("< &Back")
        self.b_next = QPushButton("&Next >")
        self.b_finish = QPushButton("&Finish")
        for b in (self.b_cancel, self.b_back, self.b_next, self.b_finish):
            row.addWidget(b)
        self.b_cancel.clicked.connect(self.reject)
        self.b_back.clicked.connect(lambda: self.step(-1))
        self.b_next.clicked.connect(lambda: self.step(1))
        self.b_finish.clicked.connect(self.finish)
        outer.addLayout(row)
        self.pages = {}
        repo, fid = vcm.default_folder(type_)
        self.repo, self.fid = repo, fid
        builders = {"intro": self._intro, "folder": self._folder, "props": self._props, "more": self._more,
                    "files": self._files, "com": self._com, "finish": self._finish}
        for key in self.KEYS:
            w = QFrame()
            lay = QVBoxLayout(w)
            lay.setContentsMargins(8, 0, 0, 0)
            builders[key](lay)
            self.pages[key] = self.stack.addWidget(w)
        self.name.setText(name)
        self.new_name.setText(name)
        self.primary.setText(self.files[0] if self.files else "")
        i = self.type_combo.findText(type_)
        self.type_combo.setCurrentIndex(i if i >= 0 else 0)
        self.cb_source.setChecked(has_source)
        import getpass
        try:
            user = getpass.getuser()
        except Exception:                       # noqa: BLE001
            user = ""
        self.author.setText(user)
        self._fill_folder()
        self._fill_files()
        self.resize(560, 400)
        self.show_page("folder" if S.get("vcm_skip_intro", False) else "intro")

    @staticmethod
    def _text(lay, text):
        t = QLabel(text)
        t.setWordWrap(True)
        lay.addWidget(t)
        return t

    def _intro(self, lay):
        self._text(lay, "The Publish Wizard will help you publish a component to a repository by adding the necessary "
                        "file(s) and information.")
        lay.addStretch(1)
        self.cb_skip = QCheckBox("&Skip this screen in the future.")
        lay.addWidget(self.cb_skip)
        lay.addStretch(1)

    def _folder(self, lay):
        self._text(lay, "Select a Repository and Folder to Publish to, then select an Item to Republish or enter the "
                        "name of a new item.")
        row = QHBoxLayout()
        self.folder_combo = QComboBox()
        self.folder_combo.activated.connect(lambda i: self._go_folder(self.folder_combo.itemData(i)))
        row.addWidget(self.folder_combo, 1)
        b = QPushButton()
        b.setIcon(_tb_icon("newfolder"))
        b.setToolTip("New Folder")
        b.clicked.connect(self._new_folder)
        row.addWidget(b)
        lay.addLayout(row)
        self.folder_list = QListWidget()
        self.folder_list.itemDoubleClicked.connect(self._list_double)
        self.folder_list.itemClicked.connect(self._list_click)
        lay.addWidget(self.folder_list, 1)
        lay.addWidget(QLabel("New &Item Name"))
        self.new_name = QLineEdit()
        lay.addWidget(self.new_name)

    def _props(self, lay):
        self._text(lay, "Complete the following information that describes the component.")
        lay.addWidget(QLabel("&Component Name:"))
        self.name = QLineEdit()
        lay.addWidget(self.name)
        lay.addWidget(QLabel("&Primary File Name:"))
        row = QHBoxLayout()
        self.primary = QLineEdit()
        row.addWidget(self.primary, 1)
        b = QPushButton("...")
        b.setFixedWidth(28)
        b.clicked.connect(self._browse_primary)
        row.addWidget(b)
        lay.addLayout(row)
        lay.addWidget(QLabel("&Type:"))
        self.type_combo = QComboBox()
        self.type_combo.addItems(self.vcm.repos[0].types())
        lay.addWidget(self.type_combo)
        lay.addWidget(QLabel("&Author:"))
        self.author = QLineEdit()
        lay.addWidget(self.author)
        lay.addWidget(QLabel("The component includes:"))
        g = QGridLayout()
        self.cb_sample = QCheckBox("Sa&mple Code")
        self.cb_source = QCheckBox("&Source Code")
        self.cb_doc = QCheckBox("&Documentation")
        self.cb_help = QCheckBox("&Help File")
        g.addWidget(self.cb_sample, 0, 0)
        g.addWidget(self.cb_source, 0, 1)
        g.addWidget(self.cb_doc, 1, 0)
        g.addWidget(self.cb_help, 1, 1)
        lay.addLayout(g)

    def _more(self, lay):
        self._text(lay, "Enter a description and add keywords to help identify the component during searches.")
        lay.addWidget(QLabel("&Description:"))
        self.description = QPlainTextEdit()
        self.description.setFixedHeight(70)
        lay.addWidget(self.description)
        lay.addWidget(QLabel("&Keywords:"))
        row = QHBoxLayout()
        self.keywords = QListWidget()
        row.addWidget(self.keywords, 1)
        col = QVBoxLayout()
        for text, slot in (("&Add", self.add_keywords), ("&Remove", self._remove_keyword)):
            b = QPushButton(text)
            b.clicked.connect(lambda _=False, s=slot: s())
            col.addWidget(b)
        col.addStretch(1)
        row.addLayout(col)
        lay.addLayout(row, 1)

    def _files(self, lay):
        self._text(lay, "The following files will be published with the component. Add or remove files if necessary.")
        self.file_list = QListWidget()
        lay.addWidget(self.file_list, 1)
        row = QHBoxLayout()
        for text, slot in (("&Add Files...", self.add_files), ("&Remove File", self.remove_file)):
            b = QPushButton(text)
            b.clicked.connect(lambda _=False, s=slot: s())
            row.addWidget(b)
        lay.addLayout(row)

    def _com(self, lay):
        self._text(lay, "Check the files that require COM registration.")
        self.com_list = QListWidget()
        lay.addWidget(self.com_list, 1)

    def _finish(self, lay):
        self._text(lay, "The Publish Wizard is finished collecting information.\n\nTo publish the component to the "
                        "selected Repository, press Finish!")
        lay.addStretch(1)

    # ------------------------------------------------------------ the folder page
    def _fill_folder(self):
        repo, fid = self.repo, self.fid
        self.folder_combo.clear()
        for r in self.vcm.repos:
            if r.read_only:
                continue
            for f in r.all_folders():
                depth = len(r.folder_path(f)) - 1
                n = (R.LOCAL if r is self.vcm.repos[0] else r.title) if depth == 0 else r.folder_name(f)
                self.folder_combo.addItem(type_icon("database" if depth == 0 else "folder", 16), "  " * depth + n,
                                          (r, f))
                if r is repo and f == fid:
                    self.folder_combo.setCurrentIndex(self.folder_combo.count() - 1)
        self.folder_list.clear()
        for sub in repo.subfolders(fid):
            it = QListWidgetItem(type_icon("folder", 16), repo.folder_name(sub))
            it.setData(Qt.ItemDataRole.UserRole, ("folder", sub))
            self.folder_list.addItem(it)
        for item in repo.items(fid):
            it = QListWidgetItem(type_icon(item.type or "", 16), item.name)
            it.setData(Qt.ItemDataRole.UserRole, ("item", item.id))
            self.folder_list.addItem(it)

    def _go_folder(self, d):
        if d:
            self.repo, self.fid = d
            self._fill_folder()

    def open_folder(self, name):
        """the tests (and a double click): into a subfolder of the list"""
        sub = next((f for f in self.repo.subfolders(self.fid) if self.repo.folder_name(f).lower() == name.lower()), None)
        if sub is not None:
            self.fid = sub
            self._fill_folder()
        return sub is not None

    def _list_double(self, it):
        kind, oid = it.data(Qt.ItemDataRole.UserRole)
        if kind == "folder":
            self.fid = oid
            self._fill_folder()

    def _list_click(self, it):
        kind, oid = it.data(Qt.ItemDataRole.UserRole)
        if kind == "item":                      # an item to republish
            self.new_name.setText(it.text())

    def _new_folder(self):
        name, ok = QInputDialog.getText(self, "New Folder", "Enter the name of the new folder:")
        if ok and name.strip():
            try:
                self.fid = self.repo.new_folder(self.fid, name.strip())
            except R.RepoError as e:
                self.vcm.message(str(e))
            self._fill_folder()

    # ------------------------------------------------------------ the other pages
    def _browse_primary(self):
        p, _ = QFileDialog.getOpenFileName(self, "Select File Location", self.primary.text())
        if p:
            self.primary.setText(p)

    def add_keywords(self, chosen=None):
        """Add: the Item Keywords dialog (the tests: chosen = the keywords to have)"""
        cur = [self.keywords.item(i).text() for i in range(self.keywords.count())]
        if chosen is None:
            dlg = KeywordsDialog(self, self.vcm.repos, cur)
            if not dlg.exec():
                return
            chosen = dlg.chosen()
        self.keywords.clear()
        for k in chosen:
            self.keywords.addItem(k)

    def _remove_keyword(self):
        r = self.keywords.currentRow()
        if r >= 0:
            self.keywords.takeItem(r)

    def _fill_files(self):
        self.file_list.clear()
        self.com_list.clear()
        com = self.type_combo.currentText() in COM_TYPES if hasattr(self, "type_combo") else False
        for p in self.files:
            self.file_list.addItem(p)
            it = QListWidgetItem(os.path.basename(p))
            it.setFlags(it.flags() | Qt.ItemFlag.ItemIsUserCheckable)
            ext = os.path.splitext(p)[1].lower()     # (VB6 p60b_c12: the server of Build Outputs checked)
            on = com and (ext in (".dll", ".ocx", ".tlb") or (ext == ".exe" and
                                                               self.type_combo.currentText() == "COM Server Application"))
            it.setCheckState(Qt.CheckState.Checked if on else Qt.CheckState.Unchecked)
            self.com_list.addItem(it)

    def add_files(self, paths=None):
        if paths is None:
            paths, _ = QFileDialog.getOpenFileNames(self, "Add File", os.path.dirname(self.primary.text()))
        for p in paths:
            if p in self.files:
                self.vcm.message(f"'{p}' is already in the list.")
                continue
            self.files.append(p)
        self._fill_files()

    def remove_file(self, row=None):
        row = self.file_list.currentRow() if row is None else row
        if row < 0:
            return
        if os.path.abspath(self.files[row]) == os.path.abspath(self.primary.text()):
            self.vcm.message("Can't Remove the Primary File.")
            return
        del self.files[row]
        self._fill_files()

    # ------------------------------------------------------------ the order of the pages
    def show_page(self, key):
        self.key = key
        self.stack.setCurrentIndex(self.pages[key])
        self.setWindowTitle(f"{WIZ} - {self.TITLES[key]}")
        i = self.KEYS.index(key)
        self.b_back.setEnabled(i > 0)
        self.b_next.setEnabled(i < len(self.KEYS) - 1)
        self.b_finish.setEnabled(key in ("files", "com", "finish"))
        (self.b_finish if key == "finish" else self.b_next).setDefault(True)

    def check_page(self, key):
        if key == "folder" and not self.new_name.text().strip():
            self.vcm.message("You must enter an Item Name.")
            return False
        if key == "props":
            if not self.name.text().strip():
                self.vcm.message("You must supply a Component Name.")
                return False
            if not self.primary.text().strip():
                self.vcm.message("You must enter a Primary File Name.")
                return False
            if not os.path.isfile(self.primary.text()):
                self.vcm.message("Primary File does not exist.")
                return False
        return True

    def step(self, d):
        if self.key == "intro":
            S = self.vcm._settings()
            if S.get("vcm_skip_intro", False) != self.cb_skip.isChecked():
                S["vcm_skip_intro"] = self.cb_skip.isChecked()
                if hasattr(S, "save"):
                    S.save()
        if d > 0 and not self.check_page(self.key):
            return
        if self.key == "folder" and d > 0:
            if self.name.text() != self.new_name.text():
                self.name.setText(self.new_name.text())
            self.prefill()
        if self.key == "props" and d > 0:
            p = self.primary.text()
            if p and p not in self.files:
                self.files.insert(0, p)
            self._fill_files()                  # (the type chosen: what the COM registration page checks)
        i = self.KEYS.index(self.key)
        self.show_page(self.KEYS[max(0, min(len(self.KEYS) - 1, i + d))])

    def prefill(self):
        """an item to republish (its name in the folder): its properties into the pages, as VB6's wizard has them"""
        old = self.repo.item_by_name(self.fid, self.new_name.text().strip())
        if old is None or self._prefilled == old.id:
            return
        self._prefilled = old.id
        i = self.type_combo.findText(old.type or "")
        if i >= 0:
            self.type_combo.setCurrentIndex(i)
        self.author.setText(old.author or self.author.text())
        self.description.setPlainText(old.description or "")
        self.add_keywords(old.keywords)
        for cb, v in ((self.cb_source, old.has_source), (self.cb_doc, old.has_doc), (self.cb_help, old.has_help),
                      (self.cb_sample, old.has_sample)):
            cb.setChecked(bool(v))

    def finish(self):
        for key in ("folder", "props"):
            if not self.check_page(key):
                return None
        if self.key in ("intro", "folder"):
            self.prefill()
        repo, fid = self.repo, self.fid
        name = self.name.text().strip()
        old = repo.item_by_name(fid, name)
        republish = None
        if old is not None:
            if old.type != self.type_combo.currentText() and not self.vcm.ask(
                    "Warning: You are republishing as a different type. Continuing will delete the old item, do you "
                    "want to continue?"):
                return None
            if not self.vcm.ask(f"'{name}' already exists, Republish?"):
                return None
            republish = old.id
        reg = [self.com_list.item(i).text() for i in range(self.com_list.count())
               if self.com_list.item(i).checkState() == Qt.CheckState.Checked]
        kws = [self.keywords.item(i).text() for i in range(self.keywords.count())]
        try:
            self.published = repo.publish(fid, name, self.type_combo.currentText(), self.files, self.author.text(),
                                          self.description.toPlainText(), kws, "", self.primary.text(),
                                          self.cb_source.isChecked(), self.cb_doc.isChecked(), self.cb_help.isChecked(),
                                          self.cb_sample.isChecked(), reg, republish)
        except (R.RepoError, OSError) as e:
            self.vcm.message(str(e))
            return None
        self.accept()
        self.vcm.fill(keep=False)
        self.vcm.select_folder_id(repo, fid)
        self.vcm.select_item(name)
        return self.published


class FindDialog(QDialog):
    """Find Items in Visual Component Manager (VB6 DEV-60 p60_find*)"""

    def __init__(self, vcm):
        super().__init__(vcm)
        self.vcm = vcm
        self.setWindowTitle(FIND_TITLE)
        self.results = []
        lay = QVBoxLayout(self)
        top = QHBoxLayout()
        self.tabs = QTabWidget()
        page = QWidget()
        g = QGridLayout(page)
        g.addWidget(QLabel("&Named:"), 0, 0)
        self.named = QLineEdit()
        g.addWidget(self.named, 0, 1, 1, 2)
        g.addWidget(QLabel("&Containing text:"), 1, 0)
        self.text = QLineEdit()
        self.text.textChanged.connect(self._text_changed)
        g.addWidget(self.text, 1, 1)
        g.addWidget(QLabel("&Of type:"), 2, 0)
        self.of_type = QComboBox()
        self.of_type.addItem("<All Types>")
        self.of_type.addItems(vcm.repos[0].types())
        g.addWidget(self.of_type, 2, 1, 1, 2)
        box = QGroupBox("Containing text in:")
        bl = QVBoxLayout(box)
        self.cb_keywords = QCheckBox("&Keywords")
        self.cb_description = QCheckBox("De&scription")
        self.cb_annotations = QCheckBox("&Annotations")
        for c in (self.cb_keywords, self.cb_description, self.cb_annotations):
            bl.addWidget(c)
        g.addWidget(box, 3, 0, 1, 2)
        lb = QVBoxLayout()
        lb.addWidget(QLabel("Look In:"))
        self.look_in = QListWidget()
        for r in vcm.repos:
            it = QListWidgetItem(R.LOCAL if r is vcm.repos[0] else r.title)
            it.setData(Qt.ItemDataRole.UserRole, r)
            self.look_in.addItem(it)
            it.setSelected(r is vcm.repos[0])
        self.look_in.setSelectionMode(QAbstractItemView.SelectionMode.MultiSelection)
        lb.addWidget(self.look_in)
        g.addLayout(lb, 3, 2)
        self.tabs.addTab(page, "Description")
        self.tabs.addTab(QWidget(), "History")
        self.tabs.addTab(QWidget(), "Related Files")
        top.addWidget(self.tabs, 1)
        col = QVBoxLayout()
        self.b_find = QPushButton("F&ind Now")
        self.b_find.clicked.connect(self.find_now)
        self.b_stop = QPushButton("S&top")
        self.b_stop.setEnabled(False)
        self.b_new = QPushButton("Ne&w Search")
        self.b_new.clicked.connect(self.new_search)
        for b in (self.b_find, self.b_stop, self.b_new):
            col.addWidget(b)
        col.addStretch(1)
        top.addLayout(col)
        lay.addLayout(top)
        from PyQt6.QtWidgets import QTreeWidget as _T
        self.list = _T()
        self.list.setHeaderLabels(["Name", "Type", "Description"])
        self.list.setRootIsDecorated(False)
        self.list.itemDoubleClicked.connect(self._go)
        self.list.hide()
        lay.addWidget(self.list, 1)
        self.found = QLabel("")
        lay.addWidget(self.found)
        self._text_changed()
        self.resize(500, 260)

    def _text_changed(self):
        on = bool(self.text.text())
        for c in (self.cb_keywords, self.cb_description, self.cb_annotations):
            c.setEnabled(on)

    def new_search(self):
        self.named.clear()
        self.text.clear()
        self.of_type.setCurrentIndex(0)
        for c in (self.cb_keywords, self.cb_description, self.cb_annotations):
            c.setChecked(False)
        self.list.clear()
        self.list.hide()
        self.found.setText("")

    def find_now(self):
        repos = [self.look_in.item(i).data(Qt.ItemDataRole.UserRole) for i in range(self.look_in.count())
                 if self.look_in.item(i).isSelected()]
        if not repos:
            self.vcm.message("You must select at least one 'Find In' item!")
            return []
        self.results = []
        self.list.clear()
        for r in repos:
            for it in r.find(self.named.text(), self.text.text(), self.of_type.currentText(),
                             self.cb_keywords.isChecked(), self.cb_description.isChecked(),
                             self.cb_annotations.isChecked()):
                self.results.append((r, it))
                row = QTreeWidgetItem([it.name, it.type or "", (it.description or "").replace("\n", " ")])
                row.setIcon(0, type_icon(it.type or "", 16))
                row.setData(0, Qt.ItemDataRole.UserRole, (r, it.id))
                self.list.addTopLevelItem(row)
        self.list.show()
        self.found.setText(f"{len(self.results)} items(s) found")
        if self.height() < 400:
            self.resize(self.width(), 420)
        return self.results

    def _go(self, row):
        r, iid = row.data(0, Qt.ItemDataRole.UserRole)
        it = r.item(iid)
        self.vcm.select_folder_id(r, it.folder)
        self.vcm.select_item(it.name)


class ItemProperties(QDialog):
    """the properties of an item: VB6's names, Description, Keywords and User Annotations to change"""

    def __init__(self, vcm, repo, iid):
        super().__init__(vcm)
        self.vcm, self.repo, self.iid = vcm, repo, iid
        it = repo.item(iid)
        self.setWindowTitle(f"{it.name} Properties")
        lay = QGridLayout(self)
        rows = [("Component Name", it.name), ("Type", it.type or ""), ("Author", it.author or ""),
                ("Date Published", R.date_text(it.date_published)),
                ("Date Last Republished", R.date_text(it.date_republished)),
                ("Republished by Author", it.republished_by or ""), ("Usage Count", str(it.usage_count or 0)),
                ("Has Source Code", "Yes" if it.has_source else "No"),
                ("Has Documentation", "Yes" if it.has_doc else "No"), ("Has Help File", "Yes" if it.has_help else "No"),
                ("Has Sample Code", "Yes" if it.has_sample else "No"), ("File Name", ", ".join(it.files))]
        for i, (k, v) in enumerate(rows):
            lay.addWidget(QLabel(k + ":"), i, 0)
            e = QLineEdit(v)
            e.setReadOnly(True)
            lay.addWidget(e, i, 1)
        n = len(rows)
        lay.addWidget(QLabel("Description:"), n, 0)
        self.description = QPlainTextEdit(it.description or "")
        self.description.setFixedHeight(60)
        lay.addWidget(self.description, n, 1)
        lay.addWidget(QLabel("Keywords:"), n + 1, 0)
        self.keywords = QLineEdit(", ".join(it.keywords))
        lay.addWidget(self.keywords, n + 1, 1)
        lay.addWidget(QLabel("User Annotations:"), n + 2, 0)
        self.annotations = QPlainTextEdit(it.annotations or "")
        self.annotations.setFixedHeight(60)
        lay.addWidget(self.annotations, n + 2, 1)
        ro = repo.read_only
        for w in (self.description, self.keywords, self.annotations):
            w.setReadOnly(ro)
        row = QHBoxLayout()
        row.addStretch(1)
        for text, slot in (("OK", self.accept), ("Cancel", self.reject)):
            b = QPushButton(text)
            b.clicked.connect(slot)
            row.addWidget(b)
        lay.addLayout(row, n + 3, 0, 1, 2)

    def apply(self):
        if self.repo.read_only:
            return
        try:
            self.repo.update_item(self.iid, description=self.description.toPlainText(),
                                  annotations=self.annotations.toPlainText(),
                                  keywords=[k.strip() for k in self.keywords.text().split(",") if k.strip()])
        except R.RepoError as e:                 # (VB6's VCM.MDB that cannot be written now)
            self.vcm.message(str(e))
