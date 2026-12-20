"""The templates of New Project, Add Project and Project > Add Form / Add MDI Form / Add Module / Add Class Module /
Add User Control / Add Property Page (phase 25), as VB6 has them (oracle VB-TESTS/DEV-25, notes/phase-25.md):

- the folders of the templates directory (Tools > Options > Environment > Templates Directory: LinBASIC Studio's own,
  data/templates, or the VB98\\Template of the user's VB6): Projects, Forms, MDIForms, Modules, Classes, Userctls,
  Proppage. The list of a dialog: what VB6 makes itself first (Standard EXE ...; Form ...), then the wizards (.vbz:
  "Wizard=<ProgID>"), then the templates, each sorted by name.
- New Project when LinBASIC Studio starts (Environment > When Visual Basic starts: Prompt for project): the tabs New,
  Existing, Recent and "Don't show this dialog in the future" (then Create default project); File > Add Project: the
  same tabs; File > New Project: the list only (OK, Cancel, Help).
- Add Form ...: New and Existing, "Don't show this dialog in the future" (Open: Environment > Show Templates For loses
  that kind; Cancel keeps it). Without the dialog the plain module is added.
- A template becomes a module of the project under its own name (frmAbout, then frmAbout1 ... as VB6), not saved yet;
  a project template a new project, not saved yet."""
import os

from PyQt6.QtCore import Qt, QSize, QRectF, QPointF
from PyQt6.QtGui import QIcon, QPixmap, QPainter, QPen, QColor, QFont, QLinearGradient
from PyQt6.QtWidgets import (QDialog, QVBoxLayout, QHBoxLayout, QListWidget, QListWidgetItem, QListView, QPushButton,
                             QTabWidget, QWidget, QCheckBox, QFileDialog, QTreeWidget, QTreeWidgetItem, QLabel,
                             QAbstractItemView)

# kind -> (title of the dialog, folder of the templates, what VB6 makes itself, extension, filter of Existing,
#          the setting of "Don't show this dialog in the future", the row of Show Templates For)
KINDS = {
    "Form": ("Add Form", "Forms", "Form", ".frm", "Form Files (*.frm)", "add_form_nodialog", "Forms"),
    "MDIForm": ("Add MDI Form", "MDIForms", "MDI Form", ".frm", "Form Files (*.frm)", "add_mdi_nodialog",
                "MDI Forms"),
    "Module": ("Add Module", "Modules", "Module", ".bas", "Basic Files (*.bas)", "add_module_nodialog", "Modules"),
    "Class": ("Add Class Module", "Classes", "Class Module", ".cls", "Class Files (*.cls)", "add_class_nodialog",
              "Class Modules"),
    "UserControl": ("Add User Control", "Userctls", "User Control", ".ctl", "User Control Files (*.ctl)",
                    "add_uctl_nodialog", "User Controls"),
    "PropertyPage": ("Add PropertyPage", "Proppage", "Property Page", ".pag", "Property Page Files (*.pag)",
                     "add_ppage_nodialog", "Property Pages"),
    "UserDocument": ("Add User Document", "Userdocs", "User Document", ".dob", "User Document Files (*.dob)",
                     "add_udoc_nodialog", "User Documents"),
}
# the wizards of the .vbz files (VB6's ProgIDs) -> the method of the main window that opens ours
WIZARDS = {"appwizard6.wizard": "application_wizard", "wizman6.connect": "wizard_manager",
           "dataformwizard6.wizard": "data_form_wizard", "classbuilder6.wizard": "class_builder",
           "controlwiz6.wizard": "activex_wizard", "propertypagewizard6.wizard": "property_page_wizard"}
PROJECT_FILTER = "Project Files (*.vbp *.mak *.vbg)"     # (Qt: patterns apart by spaces; ";" made one pattern)


def template_root(main):
    from .templmgr import templates_dir
    return templates_dir(main)


def folder_of(main, name):
    from .templmgr import _sub
    return _sub(template_root(main), name)


def wizard_progid(path):
    """the ProgID of a .vbz ("VBWIZARD 5.0", "Wizard=AppWizard6.Wizard"), lower case, or ''"""
    try:
        with open(path, "rb") as f:
            for ln in f.read().decode("cp1252", "replace").splitlines():
                k, _, v = ln.partition("=")
                if k.strip().lower() == "wizard":
                    return v.strip().strip('"').lower()
    except OSError:
        pass
    return ""


def entries(main, kind):
    """[(text, (what, data))] of the New list: what is "builtin" (data: the project type or the module kind),
    "wizard" (data: the .vbz) or "template" (data: the file)"""
    from . import vbmodel
    if kind == "Project":
        out = [(text, ("builtin", key)) for key, text in vbmodel.PROJECT_TYPES]
        folder, exts = folder_of(main, "Projects"), (".vbp",)
    else:
        title, fname, builtin, ext = KINDS[kind][:4]
        out = [(builtin, ("builtin", kind))]
        folder, exts = folder_of(main, fname), (ext,)
    wiz, files = [], []
    if os.path.isdir(folder):
        for n in os.listdir(folder):
            p = os.path.join(folder, n)
            low = n.lower()
            if not os.path.isfile(p):
                continue
            if low.endswith(".vbz"):
                wiz.append((os.path.splitext(n)[0], ("wizard", p)))
            elif low.endswith(exts):
                files.append((os.path.splitext(n)[0], ("template", p)))
    key = lambda x: x[0].lower()
    return out + sorted(wiz, key=key) + sorted(files, key=key)


# ---------------------------------------------------------------- pictures (our own drawings)
def _pm(size=32):
    pm = QPixmap(size, size)
    pm.fill(Qt.GlobalColor.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.RenderHint.Antialiasing, True)
    p.scale(size / 32.0, size / 32.0)
    return pm, p


def _window(p, x, y, w, h, title="#2A5CAA"):
    p.setPen(QPen(QColor("#303030"), 1))
    p.setBrush(QColor("#FFFFFF"))
    p.drawRect(QRectF(x, y, w, h))
    p.setBrush(QColor(title))
    p.drawRect(QRectF(x, y, w, 4))


def item_icon(kind, what, data, style=None):
    """the picture of an entry of the New list"""
    if what == "wizard":
        from .appwizard import wizard_icon
        return wizard_icon(32)
    pm, p = _pm()
    if kind == "Project":
        if what == "builtin":
            colors = {"Exe": "#2A5CAA", "OleExe": "#2A8A5C", "OleDll": "#B08A20", "Control": "#8A2AAA"}
            _window(p, 3, 5, 20, 15, colors.get(data, "#2A5CAA"))
            _window(p, 10, 12, 19, 15, colors.get(data, "#2A5CAA"))
        else:
            _window(p, 3, 5, 18, 13)
            _window(p, 11, 13, 18, 13, "#7A7A7A")
            p.setPen(QPen(QColor("#C03030"), 2))
            p.drawLine(QPointF(25, 3), QPointF(29, 7))
    elif kind in ("Form", "MDIForm", "PropertyPage"):
        if kind == "MDIForm":
            _window(p, 2, 3, 26, 22, "#2A5CAA")
            _window(p, 9, 11, 16, 12, "#7A7A7A")
        else:
            _window(p, 4, 5, 24, 20, "#2A5CAA" if kind == "Form" else "#2A8A5C")
            if what == "template":
                p.setPen(QPen(QColor("#808080"), 1))
                for yy in (13, 17, 21):
                    p.drawLine(QPointF(8, yy), QPointF(22, yy))
    elif kind == "Module":
        p.setPen(QPen(QColor("#303030"), 1))
        p.setBrush(QColor("#FFFFFF"))
        p.drawRect(QRectF(6, 3, 20, 26))
        p.setPen(QPen(QColor("#1F5FBF"), 2))
        for yy, w in ((9, 14), (14, 10), (19, 12), (24, 8)):
            p.drawLine(QPointF(9, yy), QPointF(9 + w, yy))
    elif kind == "Class":
        p.end()
        from .classbuilder import template_picture
        name = os.path.splitext(os.path.basename(data))[0].lower() if what == "template" else ""
        k = "class" if what == "builtin" else "source" if "source" in name else "consumer" if "consumer" in name \
            else "class"
        return QIcon(template_picture(k, 32))
    elif kind == "UserControl":
        p.setPen(QPen(QColor("#303030"), 1))
        p.setBrush(QColor("#E8E8E8"))
        p.drawRect(QRectF(4, 4, 24, 24))
        p.setBrush(QColor("#2A5CAA") if what == "builtin" else QColor("#C08020"))
        for i in range(3):
            for j in range(3):
                p.drawRect(QRectF(7 + 7 * i, 7 + 7 * j, 5, 5))
    p.end()
    return QIcon(pm)


# ---------------------------------------------------------------- the dialogs
class _NewList(QListWidget):
    def __init__(self, main, kind):
        super().__init__()
        self.setViewMode(QListView.ViewMode.IconMode)
        self.setIconSize(QSize(32, 32))
        self.setGridSize(QSize(96, 76) if kind != "Project" else QSize(110, 90))
        self.setWordWrap(True)
        self.setMovement(QListView.Movement.Static)
        self.setResizeMode(QListView.ResizeMode.Adjust)
        self.setSelectionMode(QAbstractItemView.SelectionMode.SingleSelection)
        for text, (what, data) in entries(main, kind):
            it = QListWidgetItem(item_icon(kind, what, data), text)
            it.setData(Qt.ItemDataRole.UserRole, (what, data))
            self.addItem(it)
        self.setCurrentRow(0)

    def choice(self):
        it = self.currentItem()
        return it.data(Qt.ItemDataRole.UserRole) if it is not None else None


def _any_case(filt):
    """"Project Files (*.vbp *.mak)" -> its patterns in the cases Windows names have (*.vbp *.VBP *.Vbp), as the
    Open Project of the main window: Linux tells them apart"""
    import re
    m = re.match(r"^(.*?)\((.*)\)\s*$", filt)
    if not m:
        return filt
    pats = []
    for p in re.split(r"[\s;]+", m.group(2).strip()):
        if not p:
            continue
        head, dot, ext = p.rpartition(".")
        for v in ((p,) if not dot or "*" in ext or "?" in ext else
                  (f"{head}.{ext.lower()}", f"{head}.{ext.upper()}", f"{head}.{ext[:1].upper()}{ext[1:].lower()}")):
            if v not in pats:
                pats.append(v)
    return f"{m.group(1).rstrip()} ({' '.join(pats)})"


def _files(parent, start_dir, filt):
    files = QFileDialog(parent, "Existing", start_dir, _any_case(filt) + ";;All Files (*)")
    files.setOption(QFileDialog.Option.DontUseNativeDialog, True)
    files.setWindowFlags(Qt.WindowType.Widget)
    files.setFileMode(QFileDialog.FileMode.ExistingFile)
    return files


def banner():
    """the picture at the top of the New Project of the start (VB6: its product picture; ours: our name)"""
    from . import APP_NAME
    pm = QPixmap(426, 62)
    p = QPainter(pm)
    g = QLinearGradient(0, 0, 426, 62)
    g.setColorAt(0, QColor("#1C3F7A"))
    g.setColorAt(0.6, QColor("#3E73C6"))
    g.setColorAt(1, QColor("#E8B44A"))
    p.fillRect(0, 0, 426, 62, g)
    f = QFont()
    f.setPointSize(20)
    f.setBold(True)
    p.setFont(f)
    p.setPen(QColor("#FFFFFF"))
    p.drawText(QRectF(16, 0, 400, 62), Qt.AlignmentFlag.AlignVCenter | Qt.AlignmentFlag.AlignLeft, APP_NAME)
    p.end()
    return pm


class _Banner(QWidget):
    """the banner across the top of the New Project of the start (as VB6's picture, the width of the dialog)"""

    def __init__(self):
        super().__init__()
        self.setFixedHeight(62)

    def paintEvent(self, ev):
        from . import APP_NAME
        w = self.width()
        p = QPainter(self)
        g = QLinearGradient(0, 0, w, 62)
        g.setColorAt(0, QColor("#1C3F7A"))
        g.setColorAt(0.6, QColor("#3E73C6"))
        g.setColorAt(1, QColor("#E8B44A"))
        p.fillRect(0, 0, w, 62, g)
        f = QFont()
        f.setPointSize(20)
        f.setBold(True)
        p.setFont(f)
        p.setPen(QColor("#FFFFFF"))
        p.drawText(QRectF(16, 0, w - 20, 62), Qt.AlignmentFlag.AlignVCenter | Qt.AlignmentFlag.AlignLeft, APP_NAME)
        p.end()


class _Buttons(QWidget):
    """Open / Cancel / Help under the list, at the right, inside the tab (VB6 p25-new2, p25-af); the Existing tab has
    the buttons of its file browser"""

    def __init__(self, dlg):
        super().__init__()
        col = QVBoxLayout(self)
        col.setContentsMargins(0, 0, 0, 0)
        dlg.b_open = QPushButton("&Open")
        dlg.b_cancel = QPushButton("Cancel")
        dlg.b_help = QPushButton("&Help")
        for b in (dlg.b_open, dlg.b_cancel, dlg.b_help):
            b.setMinimumWidth(76)
            col.addWidget(b)


def _page(widget):
    """a tab: the list (or the recent files) and, under it at the right, the place of the buttons"""
    page = QWidget()
    v = QVBoxLayout(page)
    v.addWidget(widget, 1)
    row = QHBoxLayout()
    row.addStretch(1)
    v.addLayout(row)
    page.btn_row = row
    return page


def _move_buttons(tabs, buttons, pages):
    """the buttons into the tab shown (New, Recent); hidden on Existing"""
    page = tabs.currentWidget()
    if page in pages:
        page.btn_row.addWidget(buttons)
        buttons.show()
    else:
        buttons.hide()


class ProjectDialog(QDialog):
    """New Project when LinBASIC Studio starts (banner=True, "Don't show this dialog in the future") and File > Add
    Project: the tabs New, Existing and Recent, Open / Cancel / Help (VB6 DEV-25 p25-new1..4, p25-addproj). After
    exec(): choice is ("builtin", ptype), ("wizard", .vbz), ("template", .vbp), ("existing", path) or ("recent",
    path)."""

    def __init__(self, main, title="New Project", start=True):
        super().__init__(main)
        self.main = main
        self.setWindowTitle(title)
        self.choice = None
        lay = QVBoxLayout(self)
        if start:
            lay.addWidget(_Banner())
        self.tabs = QTabWidget()
        self.list = _NewList(main, "Project")
        self.list.itemDoubleClicked.connect(lambda *_: self._open())
        p_new = _page(self.list)
        self.tabs.addTab(p_new, "New")
        start_dir = (main.S["last_dir"] if main is not None else "") or os.path.expanduser("~")
        self.files = _files(self, start_dir, PROJECT_FILTER)
        self.files.accepted.connect(self._open)
        self.files.rejected.connect(self.reject)
        self.tabs.addTab(self.files, "Existing")
        self.recent = QTreeWidget()
        self.recent.setHeaderLabels(["File", "Folder"])
        self.recent.setRootIsDecorated(False)
        for path in (main.S["recent_projects"] or []) if main is not None else []:
            it = QTreeWidgetItem([os.path.splitext(os.path.basename(path))[0], os.path.dirname(path)])
            it.setData(0, Qt.ItemDataRole.UserRole, path)
            it.setIcon(0, item_icon("Project", "builtin", "Exe"))
            self.recent.addTopLevelItem(it)
        if self.recent.topLevelItemCount():
            self.recent.setCurrentItem(self.recent.topLevelItem(0))
        self.recent.resizeColumnToContents(0)
        self.recent.itemDoubleClicked.connect(lambda *_: self._open())
        p_rec = _page(self.recent)
        self.tabs.addTab(p_rec, "Recent")
        self.buttons = _Buttons(self)
        lay.addWidget(self.tabs, 1)
        self.dont_show = QCheckBox("Don't show this dialog in the future")
        self.dont_show.setVisible(start)
        if start:
            lay.addWidget(self.dont_show)
        self.b_open.setDefault(True)
        self.b_open.clicked.connect(self._open)
        self.b_cancel.clicked.connect(self.reject)
        self.b_help.clicked.connect(lambda: main.help_contents() if hasattr(main, "help_contents") else None)
        self.tabs.currentChanged.connect(lambda i: _move_buttons(self.tabs, self.buttons, (p_new, p_rec)))
        _move_buttons(self.tabs, self.buttons, (p_new, p_rec))
        self.resize(470, 470 if start else 400)

    def _open(self):
        i = self.tabs.currentIndex()
        if i == 1:
            sel = self.files.selectedFiles()
            if not sel or not os.path.isfile(sel[0]):
                return
            self.choice = ("existing", sel[0])
        elif i == 2:
            it = self.recent.currentItem()
            if it is None:
                return
            self.choice = ("recent", it.data(0, Qt.ItemDataRole.UserRole))
        else:
            self.choice = self.list.choice()
            if self.choice is None:
                return
        self.accept()


class AddItemDialog(QDialog):
    """Project > Add Form / Add MDI Form / Add Module / Add Class Module / Add User Control / Add Property Page: New
    (the template list) and Existing, "Don't show this dialog in the future" (VB6 DEV-25 p25-af, p25-adds). After
    exec(): path (Existing) or choice ("builtin", kind) / ("wizard", .vbz) / ("template", file)."""

    def __init__(self, main, kind, start_dir):
        super().__init__(main)
        self.main = main
        self.kind_of = kind
        title, _, _, _, filt = KINDS[kind][:5]
        self.setWindowTitle(title)
        lay = QVBoxLayout(self)
        self.tabs = QTabWidget()
        self.items = _NewList(main, kind)
        self.items.itemDoubleClicked.connect(lambda *_: self._open())
        p_new = _page(self.items)
        self.tabs.addTab(p_new, "New")
        self.files = _files(self, start_dir, filt)
        self.files.accepted.connect(self._open)
        self.files.rejected.connect(self.reject)
        self.tabs.addTab(self.files, "Existing")
        self.buttons = _Buttons(self)
        lay.addWidget(self.tabs, 1)
        self.dont_show = QCheckBox("Don't show this dialog in the future")
        lay.addWidget(self.dont_show)
        self.b_open.setDefault(True)
        self.b_open.clicked.connect(self._open)
        self.b_cancel.clicked.connect(self.reject)
        self.b_help.clicked.connect(lambda: main.help_contents() if hasattr(main, "help_contents") else None)
        self.tabs.currentChanged.connect(lambda i: _move_buttons(self.tabs, self.buttons, (p_new,)))
        _move_buttons(self.tabs, self.buttons, (p_new,))
        self.path = None
        self.choice = ("builtin", kind)
        self.resize(560, 380)

    def _open(self):
        if self.tabs.currentIndex() == 1:
            sel = self.files.selectedFiles()
            if not sel or not os.path.isfile(sel[0]):
                return
            self.path = sel[0]
        else:
            self.choice = self.items.choice() or ("builtin", self.kind_of)
        self.accept()


def show_templates(S, kind):
    """Environment > Show Templates For: the dialog of Add <kind> (False: the plain module at once)"""
    return not S[KINDS[kind][5]]


def run_wizard(main, path):
    """a .vbz: the wizard of its ProgID; False when LinBASIC Studio has none"""
    name = WIZARDS.get(wizard_progid(path))
    if name is None or not hasattr(main, name):
        main.message(f"The wizard of {os.path.basename(path)} is not available in LinBASIC Studio", "error", show=True)
        return False
    getattr(main, name)()
    return True


__all__ = ["KINDS", "WIZARDS", "entries", "wizard_progid", "ProjectDialog", "AddItemDialog", "show_templates",
           "run_wizard", "template_root", "item_icon", "banner"]
