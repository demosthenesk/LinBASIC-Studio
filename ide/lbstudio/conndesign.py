"""The UserConnection designer (Phase 31): the window of VB6's Microsoft UserConnection (MSCONDES.DLL) - the
connection with its queries in a tree, its toolbar (Insert Query, Insert Multiple Queries, View Code, Delete Query,
Properties, Preferences), the property dialogs of the connection (Connection, Authentication, Miscellaneous) and of a
query (General, Parameters, Advanced), Insert Stored Procedures, and the Preferences. Its words, lists and messages are
VB6's (VB6 oracle DEV-31, the strings of MSCONDES.DLL)."""
import os
import re
import subprocess

from PyQt6.QtCore import Qt, pyqtSignal
from PyQt6.QtWidgets import (QCheckBox, QComboBox, QDialog, QDialogButtonBox, QFormLayout, QGridLayout, QGroupBox,
                             QHBoxLayout, QLabel, QLineEdit, QListWidget, QMenu, QMessageBox, QPlainTextEdit,
                             QPushButton, QRadioButton, QStyle, QTabWidget, QToolBar, QTreeWidget, QTreeWidgetItem,
                             QVBoxLayout, QWidget)

from . import connmodel as U

TITLE = "Microsoft Connection Designer"
MSG_DELETE = "Are you sure you want to delete this query?"
MSG_CHANGE = ("Changing the connection information may make one or more of your queries invalid.  Are you sure "
              "you wish to continue?")
MSG_BADNAME = "Not a valid name for a query"
MSG_SAMENAME = "A query with the same name already exists"
MSG_PARTYPES = ("There was a problem attempting to get the data type of one or more parameters.  SQL_INTEGER has "
                "been substituted for these paramaters")
MSG_NOPROCS = "Unable to show the list of stored procedures"
MSG_NOCONN = "The properties for the connection have not yet been set up"
NAME_RE = re.compile(r"[A-Za-z]\w{0,39}$")


def ask(parent, text):
    """Yes / No of the designer (a test puts its own answer here)"""
    return QMessageBox.question(parent, TITLE, text) == QMessageBox.StandardButton.Yes


def tell(parent, text):
    QMessageBox.warning(parent, TITLE, text)


def pref(key, default=True):
    from . import settings
    return settings.S.get(key, default) if settings.S is not None else default


def set_pref(key, value):
    from . import settings
    if settings.S is not None:
        settings.S[key] = value
        settings.S.save()


def odbc_list(what):
    """the ODBC drivers (-d) or data sources (-s) of this computer (unixODBC's odbcinst)"""
    try:
        r = subprocess.run(["odbcinst", "-q", what], capture_output=True, text=True, timeout=20)
    except (OSError, subprocess.TimeoutExpired):
        return []
    return [ln.strip()[1:-1] for ln in r.stdout.splitlines() if ln.strip().startswith("[") and ln.strip().endswith("]")
            and ln.strip()[1:-1] != "ODBC"]


def design_cs(cs, base_dir):
    """the connect string as this computer can open it at design time: a database file named with a Windows path or a
    relative one is looked for in the folder of the project; None when its file is not there (an ODBC driver of a
    file database would make an empty one)"""
    m = re.search(r"(Database|DBQ|Data Source)\s*=\s*([^;]*)", cs, re.IGNORECASE)
    if not m:
        return cs
    src = m.group(2).strip().strip('"')
    if os.path.isfile(src):
        return cs
    unix = src.replace("\\", "/")
    for cand in (os.path.join(base_dir, unix), os.path.join(base_dir, unix.split("/")[-1])):
        if os.path.isfile(cand):
            return cs[:m.start(2)] + cand + cs[m.end(2):]
    return None


def markers(sql):
    """the ? of a statement, outside its quotes"""
    n, q = 0, None
    for ch in sql or "":
        if q:
            if ch == q:
                q = None
            continue
        if ch in "'\"[":
            q = "]" if ch == "[" else ch
        elif ch == "?":
            n += 1
    return n


def wide_types(connect, types):
    """the text types as the SQLite ODBC driver of Windows gives them (wide: DEV-31 d1 SQL_WLONGVARCHAR), as the
    runtime's RDO does (rdo_wide_sql)"""
    if "sqlite" not in (connect or "").lower():
        return list(types)
    return [{1: -8, 12: -9, -1: -10}.get(t, t) for t in types]


def call_syntax(proc, params):
    """the ODBC call of a stored procedure, as the designer writes it (DEV-31 d2: { CALL qByYear(?, ?, ?, ?) })"""
    ret = [p for p in params if p.direction == 3]
    rest = [p for p in params if p.direction != 3]
    head = "{ ? = CALL " if ret else "{ CALL "
    return head + proc + ("(" + ", ".join("?" for _ in rest) + ")" if rest else "") + " }"


def _num(e, old):
    try:
        return int(e.text().strip())
    except ValueError:
        return old


def _buttons(dlg, ok, apply):
    bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel |
                          QDialogButtonBox.StandardButton.Apply)
    bb.accepted.connect(ok)
    bb.rejected.connect(dlg.reject)
    bb.button(QDialogButtonBox.StandardButton.Apply).clicked.connect(apply)
    return bb


# ====================================================================== the dialogs
class ConnDialog(QDialog):
    """<name> Properties of the connection: Connection, Authentication, Miscellaneous"""

    def __init__(self, d):
        super().__init__(d)
        self.d = d
        m = d.model
        self.setWindowTitle(f"{m.name} Properties")
        v = QVBoxLayout(self)
        self.tabs = QTabWidget()
        v.addWidget(self.tabs)
        # Connection
        w = QWidget()
        g = QVBoxLayout(w)
        box = QGroupBox("Source Of Data")
        gl = QGridLayout(box)
        self.use_dsn = QRadioButton("Use &ODBC Datasource")
        self.dsn = QComboBox()
        self.dsn.setEditable(True)
        self.dsn.addItems(odbc_list("-s"))
        self.dsn.setEditText(m.dsn)
        self.new_dsn = QPushButton("&New...")
        self.new_dsn.setEnabled(False)          # (the ODBC Data Source Administrator of Windows)
        self.use_custom = QRadioButton("Use DSN-less &Connection String")
        self.driver = QComboBox()
        self.driver.setEditable(True)
        self.driver.addItems(odbc_list("-d"))
        self.driver.setEditText(m.driver or (self.driver.itemText(0) if self.driver.count() else ""))
        self.server = QLineEdit(m.server)
        gl.addWidget(self.use_dsn, 0, 0, 1, 3)
        gl.addWidget(self.dsn, 1, 1)
        gl.addWidget(self.new_dsn, 1, 2)
        gl.addWidget(self.use_custom, 2, 0, 1, 3)
        gl.addWidget(QLabel("ODBC &Driver:"), 3, 1)
        gl.addWidget(self.driver, 3, 2)
        gl.addWidget(QLabel("Ser&ver Name:"), 4, 1)
        gl.addWidget(self.server, 4, 2)
        g.addWidget(box)
        g.addWidget(QLabel("Other ODBC &Attributes:"))
        self.attrs = QLineEdit(m.attributes)
        g.addWidget(self.attrs)
        g.addStretch(1)
        (self.use_custom if m.custom else self.use_dsn).setChecked(True)
        self.use_dsn.toggled.connect(self._source)
        self._source()
        self.tabs.addTab(w, "Connection")
        # Authentication
        w = QWidget()
        g = QVBoxLayout(w)
        box = QGroupBox("Authentication Information")
        f = QFormLayout(box)
        self.user = QLineEdit(m.user)
        self.password = QLineEdit(m.password)
        self.password.setEchoMode(QLineEdit.EchoMode.Password)
        f.addRow("&User Name:", self.user)
        f.addRow("&Password:", self.password)
        g.addWidget(box)
        box = QGroupBox("Authentication Options")
        f = QFormLayout(box)
        self.prompt = QComboBox()
        for t, val in U.PROMPTS:
            self.prompt.addItem(t, val)
        self.prompt.setCurrentIndex(max(0, self.prompt.findData(m.prompt)))
        f.addRow("ODBC Prompt &Behavior:", self.prompt)
        self.run_persist = QCheckBox("Save Connection Information for &new Run-mode Class")
        self.run_persist.setChecked(m.run_persist)
        self.design_persist = QCheckBox("Save Connection Information for &Design Time")
        self.design_persist.setChecked(m.design_persist)
        f.addRow(self.run_persist)
        f.addRow(self.design_persist)
        g.addWidget(box)
        g.addStretch(1)
        self.tabs.addTab(w, "Authentication")
        # Miscellaneous
        w = QWidget()
        g = QVBoxLayout(w)
        box = QGroupBox("Timeouts")
        f = QFormLayout(box)
        self.login = QLineEdit(str(m.login))
        self.qtimeout = QLineEdit(str(m.qtimeout))
        f.addRow("&Login Timeout:", self.login)
        f.addRow("&Query Timeout:", self.qtimeout)
        g.addWidget(box)
        box = QGroupBox("Other")
        f = QFormLayout(box)
        self.cursor = QComboBox()
        self.cursor.addItems(U.CURSORS)
        self.cursor.setCurrentIndex(m.cursor if 0 <= m.cursor < len(U.CURSORS) else 0)
        f.addRow("&Cursor Library:", self.cursor)
        g.addWidget(box)
        g.addStretch(1)
        self.tabs.addTab(w, "Miscellaneous")
        v.addWidget(_buttons(self, self.ok, self.apply))

    def _source(self):
        dsn = self.use_dsn.isChecked()
        self.dsn.setEnabled(dsn)
        self.driver.setEnabled(not dsn)
        self.server.setEnabled(not dsn)

    def values(self):
        m = self.d.model
        custom = self.use_custom.isChecked()
        return {"custom": custom, "dsn": "" if custom else self.dsn.currentText().strip(),
                "driver": self.driver.currentText().strip() if custom else m.driver,
                "server": self.server.text().strip() if custom else m.server,
                "attributes": self.attrs.text(), "user": self.user.text(), "password": self.password.text(),
                "prompt": self.prompt.currentData(), "run_persist": self.run_persist.isChecked(),
                "design_persist": self.design_persist.isChecked(), "login": _num(self.login, m.login),
                "qtimeout": _num(self.qtimeout, m.qtimeout), "cursor": self.cursor.currentIndex()}

    def apply(self):
        """the values to the connection; False when the program said No to the change"""
        m = self.d.model
        changed = {k: v for k, v in self.values().items() if getattr(m, k) != v}
        if not changed:
            return True
        if m.queries and not ask(self, MSG_CHANGE):
            return False
        for k, v in changed.items():
            setattr(m, k, v)
        self.d.changed()
        return True

    def ok(self):
        if self.apply():
            self.accept()


class QueryDialog(QDialog):
    """<query> Properties: General, Parameters, Advanced"""

    def __init__(self, d, q):
        super().__init__(d)
        self.d, self.q = d, q
        self.setWindowTitle(f"{q.name} Properties")
        self.params = [U.UcParam(p.real, p.user, p.direction, p.odbc, p.ole) for p in q.params]
        self.visited = set()
        v = QVBoxLayout(self)
        self.tabs = QTabWidget()
        v.addWidget(self.tabs)
        # General
        w = QWidget()
        g = QVBoxLayout(w)
        g.addWidget(QLabel("Query &Name:"))
        self.name = QLineEdit(q.name)
        g.addWidget(self.name)
        box = QGroupBox("Source of Query")
        gl = QGridLayout(box)
        self.by_proc = QRadioButton("Based on &Stored Procedure")
        self.proc = QComboBox()
        self.proc.setEditable(True)
        if q.proc:
            self.proc.addItem(q.proc)
        self.by_sql = QRadioButton("Based on &User-Defined SQL")
        self.build = QPushButton("&Build...")
        self.build.clicked.connect(self.build_sql)
        self.sql = QPlainTextEdit(q.sql if not q.proc else "")
        gl.addWidget(self.by_proc, 0, 0, 1, 2)
        gl.addWidget(self.proc, 1, 0, 1, 2)
        gl.addWidget(self.by_sql, 2, 0)
        gl.addWidget(self.build, 2, 1)
        gl.addWidget(self.sql, 3, 0, 1, 2)
        g.addWidget(box, 1)
        (self.by_proc if q.proc else self.by_sql).setChecked(True)
        self.by_proc.toggled.connect(self._source)
        self._source()
        self.tabs.addTab(w, "General")
        # Parameters
        w = QWidget()
        h = QHBoxLayout(w)
        left = QVBoxLayout()
        left.addWidget(QLabel("Parameters:"))
        self.plist = QListWidget()
        left.addWidget(self.plist, 1)
        h.addLayout(left, 1)
        box = QGroupBox("Parameter Properties")
        f = QFormLayout(box)
        self.pname = QLineEdit()
        self.pdir = QComboBox()
        self.pdir.addItems(U.DIRECTIONS)
        self.podbc = QComboBox()
        for t, val in U.ODBC_TYPES:
            self.podbc.addItem(t, val)
        self.pvb = QComboBox()
        for t, val in U.VB_TYPES:
            self.pvb.addItem(t, val)
        f.addRow("&Name:", self.pname)
        f.addRow("&Direction:", self.pdir)
        f.addRow("&ODBC Binding Data Type:", self.podbc)
        f.addRow("&Visual Basic Data Type:", self.pvb)
        h.addWidget(box, 1)
        self._cur = -1
        self.plist.currentRowChanged.connect(self._param_chosen)
        self.tabs.addTab(w, "Parameters")
        # Advanced
        w = QWidget()
        g = QVBoxLayout(w)
        box = QGroupBox("Options")
        f = QFormLayout(box)
        self.maxrows = QLineEdit(str(q.maxrows))
        self.timeout = QLineEdit(str(q.timeout))
        self.bind = QLineEdit(str(q.bind))
        self.rowset = QLineEdit(str(q.rowset))
        self.keyset = QLineEdit(str(q.keyset))
        f.addRow("Ma&x Rows:", self.maxrows)
        f.addRow("&Query Timeout:", self.timeout)
        f.addRow("&Bind Threshold:", self.bind)
        f.addRow("&Rowset Size:", self.rowset)
        f.addRow("&Keyset Size:", self.keyset)
        self.prepare = QCheckBox("&Prepare Query Before Execution")
        self.prepare.setChecked(q.prepare)
        f.addRow(self.prepare)
        g.addWidget(box)
        g.addWidget(QLabel("ODBC &Call Syntax:"))
        self.call = QLineEdit(q.sql if q.proc else "")
        self.call.setEnabled(bool(q.proc))
        g.addWidget(self.call)
        g.addStretch(1)
        self.tabs.addTab(w, "Advanced")
        self.tabs.currentChanged.connect(self._tab)
        v.addWidget(_buttons(self, self.ok, self.apply))
        self._fill_params()

    def _source(self):
        p = self.by_proc.isChecked()
        self.proc.setEnabled(p)
        self.sql.setEnabled(not p)
        self.build.setEnabled(not p)
        if p and self.proc.count() <= 1:
            for name in self.d.procedures(quiet=True):
                if self.proc.findText(name) < 0:
                    self.proc.addItem(name)

    def build_sql(self):
        """Build...: the SQL in the Query Designer (VB6 starts MS Query)"""
        self.d.build_sql(self.sql.toPlainText(), self.sql.setPlainText)

    # ------------------------------------------------------------ the parameters
    def sync_params(self):
        """the parameters of the SQL: one for each ?, those there keep what they had, the new ones the driver's type"""
        if self.by_proc.isChecked():
            return
        n = markers(self.sql.toPlainText())
        if n == len(self.params):
            return
        self._store()
        types = self.d.param_types(self.sql.toPlainText()) if n > len(self.params) else []
        while len(self.params) < n:
            i = len(self.params)
            odbc = types[i] if i < len(types) else 4
            self.params.append(U.UcParam(f"Param{i + 1}", None, 0, odbc, U.vb_type_of(odbc)))
        del self.params[n:]
        self.visited = {i for i in self.visited if i < n}
        self._cur = -1
        self._fill_params()

    def _fill_params(self, select=True):
        self.plist.blockSignals(True)
        self.plist.clear()
        for p in self.params:
            self.plist.addItem(p.name)
        self.plist.blockSignals(False)
        self._cur = -1

    def _tab(self, i):
        if i == 1:
            self.sync_params()
            if self.params and self.plist.currentRow() < 0:
                self.plist.setCurrentRow(0)     # (VB6 shows the first parameter: DEV-31 d1, d2)

    def _store(self):
        if 0 <= self._cur < len(self.params):
            p = self.params[self._cur]
            p.user = self.pname.text().strip() or p.real
            p.direction = self.pdir.currentIndex()
            p.odbc = self.podbc.currentData()
            p.ole = self.pvb.currentData()
            self.plist.item(self._cur).setText(p.name)

    def _param_chosen(self, row):
        self._store()
        self._cur = row
        if not 0 <= row < len(self.params):
            return
        p = self.params[row]
        self.visited.add(row)                   # (VB6 writes UserName of the parameters the dialog showed: DEV-31 d2)
        self.pname.setText(p.name)
        self.pdir.setCurrentIndex(p.direction if 0 <= p.direction < 4 else 0)
        self.podbc.setCurrentIndex(max(0, self.podbc.findData(p.odbc)))
        self.pvb.setCurrentIndex(max(0, self.pvb.findData(p.ole)))

    # ------------------------------------------------------------ OK
    def apply(self):
        m, q = self.d.model, self.q
        name = self.name.text().strip()
        if not NAME_RE.match(name):
            tell(self, MSG_BADNAME)
            return False
        if any(x is not q and x.name.lower() == name.lower() for x in m.queries):
            tell(self, MSG_SAMENAME)
            return False
        self.sync_params()
        self._store()
        q.name = name
        if self.by_proc.isChecked():
            proc = self.proc.currentText().strip()
            if proc != q.proc:
                self.params = self.d.proc_params(proc)
                self.visited = set()
                self._fill_params()
            q.proc = proc
            q.sql = call_syntax(proc, self.params)
            self.call.setText(q.sql)
        else:
            q.proc = ""
            q.sql = " ".join(self.sql.toPlainText().split("\n")).strip()
        for i, p in enumerate(self.params):
            if i in self.visited and p.user is None:
                p.user = p.real
        q.params = [U.UcParam(p.real, p.user, p.direction, p.odbc, p.ole) for p in self.params]
        q.maxrows = _num(self.maxrows, q.maxrows)
        q.timeout = _num(self.timeout, q.timeout)
        q.bind = _num(self.bind, q.bind)
        q.rowset = _num(self.rowset, q.rowset)
        q.keyset = _num(self.keyset, q.keyset)
        q.prepare = self.prepare.isChecked()
        self.setWindowTitle(f"{q.name} Properties")
        self.d.changed()
        self.d.fill_tree(q)
        return True

    def ok(self):
        if self.apply():
            self.accept()


class InsertProcsDialog(QDialog):
    """Insert Stored Procedures: Available -> Add"""

    def __init__(self, d, names):
        super().__init__(d)
        self.setWindowTitle("Insert Stored Procedures")
        v = QVBoxLayout(self)
        t = QLabel("The list on the left contains all available stored procedures in the current database.  "
                   "Please select which ones you would like to add to the Connection.")
        t.setWordWrap(True)
        v.addWidget(t)
        h = QHBoxLayout()
        a = QVBoxLayout()
        a.addWidget(QLabel("&Available:"))
        self.avail = QListWidget()
        self.avail.addItems(names)
        a.addWidget(self.avail)
        h.addLayout(a)
        mid = QVBoxLayout()
        for text, fn in ((">", self.one), (">>", self.all), ("<<", self.none), ("<", self.back)):
            b = QPushButton(text)
            b.clicked.connect(fn)
            mid.addWidget(b)
        h.addLayout(mid)
        a = QVBoxLayout()
        a.addWidget(QLabel("&Add:"))
        self.add = QListWidget()
        a.addWidget(self.add)
        h.addLayout(a)
        v.addLayout(h)
        bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel)
        bb.accepted.connect(self.accept)
        bb.rejected.connect(self.reject)
        v.addWidget(bb)

    @staticmethod
    def _move(src, dst, every):
        rows = list(range(src.count())) if every else [src.currentRow()] if src.currentRow() >= 0 else []
        texts = [src.item(r).text() for r in rows]
        for r in sorted(rows, reverse=True):
            src.takeItem(r)
        dst.addItems(texts)

    def one(self):
        self._move(self.avail, self.add, False)

    def all(self):
        self._move(self.avail, self.add, True)

    def back(self):
        self._move(self.add, self.avail, False)

    def none(self):
        self._move(self.add, self.avail, True)

    def chosen(self):
        return [self.add.item(i).text() for i in range(self.add.count())]


class PrefsDialog(QDialog):
    """Preferences (Microsoft Connection Designer: General)"""

    def __init__(self, parent):
        super().__init__(parent)
        self.setWindowTitle(TITLE)
        v = QVBoxLayout(self)
        tabs = QTabWidget()
        w = QWidget()
        g = QVBoxLayout(w)
        self.show_props = QCheckBox("&Show Properties immediately after creation")
        self.show_props.setChecked(pref("uc_show_props"))
        self.prompt_delete = QCheckBox("&Prompt before deleting Query")
        self.prompt_delete.setChecked(pref("uc_prompt_delete"))
        g.addWidget(self.show_props)
        g.addWidget(self.prompt_delete)
        g.addStretch(1)
        tabs.addTab(w, "General")
        v.addWidget(tabs)
        v.addWidget(_buttons(self, self.ok, self.apply))

    def apply(self):
        set_pref("uc_show_props", self.show_props.isChecked())
        set_pref("uc_prompt_delete", self.prompt_delete.isChecked())

    def ok(self):
        self.apply()
        self.accept()


# ====================================================================== the designer
def _icon(w, sp):
    return w.style().standardIcon(sp)


class ConnDesigner(QWidget):
    modified = pyqtSignal(object)
    selection_changed = pyqtSignal(object, object)

    def __init__(self, main, module):
        super().__init__()
        self.main = main
        self.module = module
        self.model = U.UcModel(module.sf)
        self.dialog = None                      # the dialog open (not modal: the tests use it)
        v = QVBoxLayout(self)
        v.setContentsMargins(0, 0, 0, 0)
        tb = QToolBar()
        P = QStyle.StandardPixmap
        self.actions_ = []
        for icon, tip, fn in ((P.SP_FileIcon, "Insert Query", self.insert_query),
                              (P.SP_FileDialogDetailedView, "Insert Multiple Queries", lambda: self.insert_procs()),
                              (P.SP_FileDialogContentsView, "View Code", lambda: self.main.open_code(self.module)),
                              (P.SP_DialogDiscardButton, "Delete Query", self.delete),
                              (P.SP_FileDialogInfoView, "Properties", self.properties),
                              (P.SP_ComputerIcon, "Preferences", self.preferences)):
            a = tb.addAction(_icon(self, icon), "", fn)
            a.setToolTip(tip)
            self.actions_.append(a)
            if tip in ("Delete Query", "Properties"):
                tb.addSeparator()
        self.a_delete = self.actions_[3]
        v.addWidget(tb)
        self.tree = QTreeWidget()
        self.tree.setHeaderHidden(True)
        self.tree.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.tree.customContextMenuRequested.connect(self._menu)
        self.tree.itemDoubleClicked.connect(lambda it, col: self.properties())
        self.tree.itemChanged.connect(self._renamed)
        self.tree.currentItemChanged.connect(lambda *a: self._enable())
        v.addWidget(self.tree, 1)
        self.status = QLabel("")
        v.addWidget(self.status)
        self.surface = self.tree
        self.fill_tree()

    # ------------------------------------------------------------ the model
    def changed(self):
        self.model.name = self.module.name
        self.model.apply()
        self.module.dirty = True
        U.drop_cache(getattr(self.module, "path", None))
        self.modified.emit(self.module)
        self._count()

    def project_dir(self):
        p = self.module.project.path
        return os.path.dirname(p) if p else os.getcwd()

    def say(self, text):
        self.status.setText(text)

    def _count(self):
        n = len(self.model.queries)
        self.status.setText(f"{n} Query" if n == 1 else f"{n} Queries")

    def design_connect(self):
        """the connect string of the designer as this computer opens it, or None"""
        if not (self.model.dsn or self.model.driver):
            return None
        return design_cs(self.model.connect(), self.project_dir())

    # ------------------------------------------------------------ the tree
    def fill_tree(self, select=None):
        self.model.name = self.module.name
        self.tree.blockSignals(True)
        self.tree.clear()
        root = QTreeWidgetItem([self.model.name])
        root.setIcon(0, _icon(self, QStyle.StandardPixmap.SP_DriveNetIcon))
        self.tree.addTopLevelItem(root)
        sel = root
        for q in self.model.queries:
            it = QTreeWidgetItem([q.name])
            it.setIcon(0, _icon(self, QStyle.StandardPixmap.SP_FileDialogListView))
            it.setData(0, Qt.ItemDataRole.UserRole, q)
            it.setFlags(it.flags() | Qt.ItemFlag.ItemIsEditable)
            root.addChild(it)
            if q is select:
                sel = it
        root.setExpanded(True)
        self.tree.setCurrentItem(sel)
        self.tree.blockSignals(False)
        self._count()
        self._enable()

    def selected(self):
        it = self.tree.currentItem()
        return it.data(0, Qt.ItemDataRole.UserRole) if it is not None else None

    def select(self, name):
        root = self.tree.topLevelItem(0)
        for i in range(root.childCount()):
            if root.child(i).text(0).lower() == (name or "").lower():
                self.tree.setCurrentItem(root.child(i))
                return
        self.tree.setCurrentItem(root)

    def _enable(self):
        self.a_delete.setEnabled(isinstance(self.selected(), U.UcQuery))

    def _renamed(self, it, col):
        q = it.data(0, Qt.ItemDataRole.UserRole)
        if not isinstance(q, U.UcQuery):
            return
        new = it.text(0).strip()
        if new == q.name:
            return
        if not NAME_RE.match(new):
            tell(self, MSG_BADNAME)
        elif any(x is not q and x.name.lower() == new.lower() for x in self.model.queries):
            tell(self, MSG_SAMENAME)
        else:
            q.name = new
            self.changed()
        self.fill_tree(q)

    def _menu(self, pos):
        q = self.selected()
        m = QMenu(self)
        a = m.addAction("&Rename Query", lambda: self.tree.editItem(self.tree.currentItem(), 0))
        a.setEnabled(isinstance(q, U.UcQuery))
        a = m.addAction("&Delete", self.delete)
        a.setEnabled(isinstance(q, U.UcQuery))
        m.addAction("&View Code", lambda: self.main.open_code(self.module))
        a = m.addAction("&Debug Stored Procedure", lambda: self.debug_procedure(q))
        a.setEnabled(isinstance(q, U.UcQuery) and bool(q.proc))   # (the T-SQL Debugger, Phase 64)
        m.addSeparator()
        m.addAction("Insert &Query", self.insert_query)
        m.addAction("&Insert Multiple Queries", lambda: self.insert_procs())
        m.addSeparator()
        m.addAction("&Properties", self.properties)
        m.popup(self.tree.viewport().mapToGlobal(pos))
        return m

    # ------------------------------------------------------------ the commands
    def debug_procedure(self, q, values=None):
        """Debug Stored Procedure: the T-SQL Debugger on the query's procedure (Phase 64)"""
        cs = self.design_connect()
        if cs is None:
            tell(self, MSG_NOCONN)
            return None
        from .tsqlwin import debug_procedure
        return debug_procedure(self.main, cs, q.proc, parent=self, values=values, ask=values is None)

    def insert_query(self):
        """Insert Query: QueryN, the query timeout of the connection (DEV-31 d1: 40)"""
        q = U.UcQuery(self.model.unique("Query"))
        q.timeout = self.model.qtimeout
        self.model.queries.append(q)
        self.changed()
        self.fill_tree(q)
        if pref("uc_show_props"):
            self.properties()
        return q

    def procedures(self, quiet=False):
        cs = self.design_connect()
        if cs is None:
            if not quiet:
                tell(self, MSG_NOCONN)
            return []
        from . import dbinfo
        try:
            return dbinfo.odbc_procedures(cs)
        except dbinfo.AdoError as e:
            if not quiet:
                tell(self, f"{MSG_NOPROCS}\n\n{e}")
            return []

    def proc_params(self, proc):
        """the parameters of a stored procedure (DEV-31 d2: its columns too, as the driver gives them)"""
        cs = self.design_connect()
        cols = []
        if cs is not None and proc:
            from . import dbinfo
            try:
                cols = dbinfo.odbc_procedure_columns(cs, proc)
            except dbinfo.AdoError:
                cols = []
        out = []
        wide = wide_types(cs, [c[2] for c in cols])
        for (name, kind, _odbc), odbc in zip(cols, wide):
            d = {2: 1, 4: 2, 5: 3}.get(kind, 0)
            out.append(U.UcParam(name, None, d, odbc, U.vb_type_of(odbc)))
        return out

    def param_types(self, sql):
        cs = self.design_connect()
        if cs is None:
            return []
        from . import dbinfo
        try:
            return wide_types(cs, dbinfo.odbc_params(cs, sql))
        except dbinfo.AdoError:
            self.say(MSG_PARTYPES)
            return []

    def insert_procs(self, names=None):
        """Insert Multiple Queries: the stored procedures chosen in Insert Stored Procedures become queries"""
        if names is None:
            avail = self.procedures()
            if not avail:
                return []
            self.dialog = dlg = InsertProcsDialog(self, avail)
            if dlg.exec() != QDialog.DialogCode.Accepted:
                return []
            names = dlg.chosen()
        made = []
        for proc in names:
            name = proc if NAME_RE.match(proc) else "Query"
            if self.model.query(name) is not None or name == "Query":
                name = self.model.unique(re.sub(r"\d+$", "", name) or "Query")
            q = U.UcQuery(name)
            q.timeout = self.model.qtimeout
            q.proc = proc
            q.params = self.proc_params(proc)
            q.sql = call_syntax(proc, q.params)
            self.model.queries.append(q)
            made.append(q)
        if made:
            self.changed()
            self.fill_tree(made[-1])
            if pref("uc_show_props"):
                self.properties()
        return made

    def delete(self):
        q = self.selected()
        if not isinstance(q, U.UcQuery):
            return False
        if pref("uc_prompt_delete") and not ask(self, MSG_DELETE):
            return False
        self.model.queries.remove(q)
        self.changed()
        self.fill_tree()
        return True

    def properties(self):
        """the property dialog of the connection or of the query chosen"""
        q = self.selected()
        self.dialog = QueryDialog(self, q) if isinstance(q, U.UcQuery) else ConnDialog(self)
        self.dialog.setWindowModality(Qt.WindowModality.WindowModal)
        self.dialog.show()
        return self.dialog

    def preferences(self):
        self.dialog = PrefsDialog(self)
        self.dialog.setWindowModality(Qt.WindowModality.WindowModal)
        self.dialog.show()
        return self.dialog

    def build_sql(self, sql, done):
        """Build... of a query: the Query Designer on the connection (VB6: MS Query)"""
        cs = self.design_connect()
        if cs is None:
            tell(self, MSG_NOCONN)
            return None
        from .querydesign import QueryDesigner
        w = QueryDesigner(self.main, cs, sql, title="Query", base_dir=self.project_dir(),
                          on_save=lambda text: done(" ".join(x.strip() for x in text.splitlines() if x.strip())))
        return self.main.add_query_window(w)
