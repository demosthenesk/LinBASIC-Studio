"""The VB 6 Template Manager (phase 22.2), as VB6 has it (oracle VB-TESTS/DEV-22/addins, notes/phase-22.md): loaded in
the Add-In Manager it puts Add Code Snippet, Add Menu and Add Control Set into the Tools menu (after Procedure
Attributes...). Each opens "Add Code Snippet - Form1" (Add Menu - ..., Add Control Set - ...): the templates of the
folders Code, Menus and Controls as big icons, Open and Cancel; a double click adds and keeps the dialog open, Open adds
and closes it.
- Add Code Snippet: the .bas without its Attribute lines, at the line of the caret of the code window (or at the end).
- Add Menu: the menus of the template form after the form's own (the window grows by the menu bar), its code too.
- Add Control Set: the controls of the template form, pasted at the top left, then its code.
No window in front: "No VB Module active!"; a menu or controls for a module: "Cannot contain add menus to 'Module1'!"
(VB6's words). The templates are LinBASIC Studio's own (data/templates, tools/mktemplates.py); Tools > Options >
Environment > Templates folder can name another one (the VB98\\Template of the user's VB6, say)."""
import copy
import os

from PyQt6.QtCore import Qt, QRectF, QPointF, QSize
from PyQt6.QtGui import QIcon, QPixmap, QPainter, QPen, QColor
from PyQt6.QtWidgets import (QDialog, QVBoxLayout, QHBoxLayout, QListWidget, QListWidgetItem, QPushButton,
                             QListView, QAbstractItemView, QMessageBox)

TITLE = "VBTemplateMgr"
NO_MODULE = "No VB Module active!"
KINDS = {"code": ("Add Code Snippet", "Code", ".bas"), "menu": ("Add Menu", "Menus", ".frm"),
         "controls": ("Add Control Set", "Controls", ".frm")}
FORMS = ("Form", "MDIForm", "UserControl", "PropertyPage", "UserDocument")


def default_dir():
    return os.path.join(os.path.dirname(os.path.abspath(__file__)), "data", "templates")


def templates_dir(main):
    d = (main.S["templates_dir"] or "").strip() if main is not None else ""
    return d if d and os.path.isdir(d) else default_dir()


def _sub(base, name):
    """the folder of a kind (VB98\\Template has Code, Menus, Controls; any case)"""
    p = os.path.join(base, name)
    if os.path.isdir(p):
        return p
    for n in os.listdir(base) if os.path.isdir(base) else []:
        if n.lower() == name.lower() and os.path.isdir(os.path.join(base, n)):
            return os.path.join(base, n)
    return p


def templates(main, kind):
    """[(the name without its extension, the path)] of a kind, sorted"""
    _, folder, ext = KINDS[kind]
    d = _sub(templates_dir(main), folder)
    if not os.path.isdir(d):
        return []
    out = [(os.path.splitext(n)[0], os.path.join(d, n)) for n in os.listdir(d) if n.lower().endswith(ext)]
    return sorted(out, key=lambda x: x[0].lower())


# ---------------------------------------------------------------- the pictures (our own drawings)
def _icon(draw, size):
    pm = QPixmap(32, 32)
    pm.fill(Qt.GlobalColor.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.RenderHint.Antialiasing, True)
    draw(p)
    p.end()
    return QIcon(pm.scaled(size, size, Qt.AspectRatioMode.KeepAspectRatio, Qt.TransformationMode.SmoothTransformation))


def snippet_icon(size=16):
    """Add Code Snippet: a page of code with a brace"""
    def draw(p):
        p.setPen(QPen(QColor("#404040"), 1.2))
        p.setBrush(QColor("#FFFFFF"))
        p.drawRect(QRectF(5, 3, 20, 26))
        for y, c, w in ((9, "#1F5FBF", 14), (13, "#1F5FBF", 10), (17, "#208020", 12), (21, "#1F5FBF", 8)):
            p.setPen(QPen(QColor(c), 1.8))
            p.drawLine(QPointF(9, y), QPointF(9 + w, y))
        p.setPen(QPen(QColor("#C03030"), 2.2))
        p.drawArc(QRectF(19, 13, 10, 14), 90 * 16, 180 * 16)
    return _icon(draw, size)


def menu_icon(size=16):
    """Add Menu: a window with a menu bar and an open menu"""
    def draw(p):
        p.setPen(QPen(QColor("#202020"), 1.2))
        p.setBrush(QColor("#FFFFFF"))
        p.drawRect(QRectF(3, 4, 26, 24))
        p.setBrush(QColor("#2A5FC0"))
        p.drawRect(QRectF(3, 4, 26, 5))
        p.setBrush(QColor("#40C0E0"))
        p.drawRect(QRectF(8, 12, 15, 13))
        p.setPen(QPen(QColor("#103050"), 1.6))
        for y in (16, 19, 22):
            p.drawLine(QPointF(11, y), QPointF(20, y))
    return _icon(draw, size)


def controls_icon(size=16):
    """Add Control Set: a list box and two buttons"""
    def draw(p):
        p.setPen(QPen(QColor("#303030"), 1.2))
        p.setBrush(QColor("#FFFFFF"))
        p.drawRect(QRectF(3, 4, 14, 22))
        p.setPen(QPen(QColor("#2A5FC0"), 1.6))
        for y in (9, 13, 17):
            p.drawLine(QPointF(6, y), QPointF(14, y))
        p.setPen(QPen(QColor("#303030"), 1.2))
        p.setBrush(QColor("#E4E4E4"))
        p.drawRoundedRect(QRectF(19, 6, 10, 7), 1.5, 1.5)
        p.drawRoundedRect(QRectF(19, 16, 10, 7), 1.5, 1.5)
    return _icon(draw, size)


ICONS = {"code": snippet_icon, "menu": menu_icon, "controls": controls_icon}


# ---------------------------------------------------------------- what is in front
def active_module(main):
    """the module of the window in front (a code window or a designer), or None"""
    sw = main.current_sub() if hasattr(main, "current_sub") else None
    if sw is None:
        return None
    for d in (main.code_windows, main.design_windows):
        for m, s in d.items():
            if s is sw:
                return m
    return None


def _lines(main, m):
    sw = main.code_windows.get(m)
    cw = sw.widget() if sw is not None else None
    text = cw.text() if cw is not None else m.code_text()
    ls = text.replace("\r\n", "\n").split("\n")
    if ls and ls[-1] == "":
        ls.pop()
    return ls, cw


def insert_code(main, m, lines):
    """the lines of a template into the code of m: at the line of the caret of its code window (VB6), or at the end"""
    ls, cw = _lines(main, m)
    if cw is not None:                          # (the caret's line in the module's text: the window hides the
        at = cw.full_line(cw.editor.getCursorPosition()[0])     # member Attribute lines, Phase 63c)
        at = max(0, min(at, len(ls)))
    else:
        at = len(ls)
    lines = list(lines)
    while lines and not lines[0].strip():       # (an empty line between it and the code before, one only)
        lines.pop(0)
    while lines and not lines[-1].strip():
        lines.pop()
    if at > 0 and ls[at - 1].strip():
        lines.insert(0, "")
    if at < len(ls) and ls[at].strip():
        lines.append("")
    ls[at:at] = lines
    text = "\n".join(ls) + ("\n" if ls else "")
    if cw is not None:
        cw.set_text(text)
        cw.editor.setCursorPosition(cw.shown_line(at), 0)   # (VB6: the caret stays on its line; the next one goes there too)
        if hasattr(main, "update_tab_title"):
            main.update_tab_title(cw)
    m.set_code(text)
    m.dirty = True
    return at


class _TemplateProject:
    """the project of a template file: its .frx next to it"""

    def __init__(self, folder, encoding):
        self.folder = folder
        self.encoding = encoding

    def resolve(self, rel):
        return rel if os.path.isabs(rel) else os.path.join(self.folder, rel)


def load_template(main, path):
    """the source of a template (.bas / .frm) as a module of its own (its .frx read from its folder)"""
    from .vbmodel import Module
    from lbvc.project.source import parse_source
    proj = main.project
    enc = getattr(proj, "encoding", "cp1252") if proj is not None else "cp1252"
    with open(path, "rb") as f:
        text = f.read().decode(enc, errors="replace")
    kind = "Form" if path.lower().endswith(".frm") else "Module"
    sf = parse_source(text, path, kind, True, enc)
    tm = Module(_TemplateProject(os.path.dirname(path), enc), kind, sf.name or os.path.basename(path), path, sf)
    return tm


def own_data(tm, ctl):
    """the properties of a control of a template that point into its .frx: their data in them (the form they go to
    writes them into its own .frx)"""
    from lbvc.project.source import Property, PropertyBlock, FrxRef

    def walk(c):
        stack = list(c.items)
        while stack:
            it = stack.pop()
            if isinstance(it, PropertyBlock):
                stack.extend(it.items)
            elif isinstance(it, Property) and isinstance(it.value, FrxRef):
                d = tm.frx_data(it)
                if d is not None:
                    it.value = d
                    it.raw = None
        for ch in c.children:
            walk(ch)
    walk(ctl)
    return ctl


def code_of(tm):
    """the code of a template: what follows its Attribute lines"""
    return list(tm.sf.code)


# ---------------------------------------------------------------- the commands
def run(main, kind):
    """Tools > Add Code Snippet / Add Menu / Add Control Set"""
    m = active_module(main)
    if m is None:
        main.addin_message(QMessageBox.Icon.Critical, TITLE, NO_MODULE)
        return None
    form = m.kind in FORMS and m.sf is not None and m.sf.root is not None
    if kind != "code" and not form:
        what = "menus" if kind == "menu" else "controls"
        main.addin_message(QMessageBox.Icon.Critical, TITLE, f"Cannot contain add {what} to '{m.name}'!")
        return None
    dlg = TemplateDialog(main, kind, m)
    main._template_dialog = dlg                 # (the tests)
    dlg.exec()
    return dlg


def add_template(main, kind, m, path):
    """one template into m"""
    tm = load_template(main, path)
    if kind == "code":
        return insert_code(main, m, code_of(tm))
    d = main.open_designer(m)
    if d is None or not hasattr(d, "insert_template_controls"):
        return None
    root = tm.sf.root
    if kind == "menu":
        menus = [own_data(tm, copy.deepcopy(c)) for c in root.children if c.type_name == "Menu"]
        d.insert_template_menus(menus)
    else:
        ctls = [own_data(tm, copy.deepcopy(c)) for c in root.children if c.type_name != "Menu"]
        d.insert_template_controls(ctls)
    code = code_of(tm)
    if any(ln.strip() for ln in code):
        insert_code(main, m, code)
    m.dirty = True
    if hasattr(main, "update_title"):
        main.update_title()
    return True


class TemplateDialog(QDialog):
    def __init__(self, main, kind, module):
        super().__init__(main)
        self.main, self.kind, self.module = main, kind, module
        self.setWindowTitle(f"{KINDS[kind][0]} - {module.name}")
        lay = QVBoxLayout(self)
        self.list = QListWidget()
        self.list.setViewMode(QListView.ViewMode.IconMode)
        self.list.setIconSize(QSize(32, 32))
        self.list.setGridSize(QSize(84, 72))
        self.list.setResizeMode(QListView.ResizeMode.Adjust)
        self.list.setMovement(QListView.Movement.Static)
        self.list.setWordWrap(True)
        self.list.setSelectionMode(QAbstractItemView.SelectionMode.SingleSelection)
        icon = ICONS[kind](32)
        for name, path in templates(main, kind):
            it = QListWidgetItem(icon, name)
            it.setData(Qt.ItemDataRole.UserRole, path)
            self.list.addItem(it)
        if self.list.count():
            self.list.setCurrentRow(0)
        self.list.itemDoubleClicked.connect(lambda it: self.add(it))
        lay.addWidget(self.list)
        row = QHBoxLayout()
        row.addStretch(1)
        self.open_b = QPushButton("Open")
        self.open_b.setDefault(True)
        self.open_b.clicked.connect(self.open)
        self.cancel_b = QPushButton("Cancel")
        self.cancel_b.clicked.connect(self.reject)
        row.addWidget(self.open_b)
        row.addWidget(self.cancel_b)
        lay.addLayout(row)
        self.added = []
        self.resize(440, 300)

    def names(self):
        return [self.list.item(i).text() for i in range(self.list.count())]

    def select(self, name):
        for i in range(self.list.count()):
            if self.list.item(i).text() == name:
                self.list.setCurrentRow(i)
                return self.list.item(i)
        return None

    def add(self, it=None):
        """a double click: the template goes in, the dialog stays (VB6)"""
        it = it or self.list.currentItem()
        if it is None:
            return None
        r = add_template(self.main, self.kind, self.module, it.data(Qt.ItemDataRole.UserRole))
        self.added.append(it.text())
        return r

    def open(self):
        """Open: the template goes in, the dialog closes"""
        try:
            if self.list.currentItem() is not None:
                self.add()
        finally:
            self.accept()
