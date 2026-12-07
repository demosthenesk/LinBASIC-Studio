"""The VB 6 Add-In Toolbar (phase 22.1), as VB6 has it (oracle VB-TESTS/DEV-22/addins, notes/phase-22.md): loaded in the
Add-In Manager it gives the toolbar "Add-In Toolbar" under the Standard one - the button "Add/Remove Toolbar Items" (+/-),
then a button for each add-in the user chose, with its picture and its name as the tip. A button runs its add-in without
loading it in the Add-In Manager (VB6: the API Viewer opens; an add-in of the user gets OnConnection with
ext_cm_External, and the Addin template shows its form at once). The buttons are kept when the toolbar is unloaded.

Add/Remove Toolbar Items: "Available Add-Ins (check to show on Toolbar)", the add-ins with a check box, OK, Cancel,
Browse... (an add-in program made by File > Make: "'<file>' is not a Valid Add-In!" for another file), Delete ("Are you
sure you want to Delete this Add-In?": it goes from the list), Help. Our own code and pictures."""
import os

from PyQt6.QtCore import Qt, QRectF, QPointF, QSize
from PyQt6.QtGui import QIcon, QPixmap, QPainter, QPen, QColor, QPolygonF
from PyQt6.QtWidgets import (QDialog, QGridLayout, QVBoxLayout, QLabel, QListWidget, QListWidgetItem, QPushButton,
                             QToolBar, QFileDialog, QMessageBox)

TITLE = "Add/Remove Toolbar Items"
TOOLBAR = "Add-In Toolbar"


def _pix(draw, size):
    pm = QPixmap(32, 32)
    pm.fill(Qt.GlobalColor.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.RenderHint.Antialiasing, True)
    draw(p)
    p.end()
    return QIcon(pm.scaled(size, size, Qt.AspectRatioMode.KeepAspectRatio,
                           Qt.TransformationMode.SmoothTransformation))


def add_remove_icon(size=16):
    """the first button: a framed square with + over a slash over - (our own drawing)"""
    def draw(p):
        p.setPen(QPen(QColor("#202020"), 2.2))
        p.setBrush(QColor("#FFFFFF"))
        p.drawRect(QRectF(3, 3, 26, 26))
        p.drawLine(QPointF(8, 11), QPointF(15, 11))
        p.drawLine(QPointF(11.5, 7.5), QPointF(11.5, 14.5))
        p.drawLine(QPointF(17, 21), QPointF(24, 21))
        p.setPen(QPen(QColor("#202020"), 1.6))
        p.drawLine(QPointF(24, 7), QPointF(8, 25))
    return _pix(draw, size)


def addin_icon(size=16):
    """the picture of an add-in without one of its own: a wand and its sparks (our own drawing)"""
    def draw(p):
        p.setPen(QPen(QColor("#202020"), 4.5, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap))
        p.drawLine(QPointF(9, 9), QPointF(27, 27))
        p.setPen(QPen(QColor("#F0F0F0"), 1.4, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap))
        p.drawLine(QPointF(9, 9), QPointF(12, 12))
        p.setPen(Qt.PenStyle.NoPen)
        for (x, y), c in (((5, 3), "#E03030"), ((13, 4), "#20A040"), ((3, 13), "#2060E0"), ((17, 9), "#E0B000"),
                          ((10, 17), "#C040C0")):
            p.setBrush(QColor(c))
            p.drawPolygon(QPolygonF([QPointF(x, y - 2.5), QPointF(x + 1, y - 1), QPointF(x + 2.5, y),
                                     QPointF(x + 1, y + 1), QPointF(x, y + 2.5), QPointF(x - 1, y + 1),
                                     QPointF(x - 2.5, y), QPointF(x - 1, y - 1)]))
    return _pix(draw, size)


class AddInToolbar:
    """the toolbar of a MainWindow while the VB 6 Add-In Toolbar is loaded"""

    def __init__(self, main):
        self.main = main
        self.tb = None

    # ------------------------------------------------------------ the add-ins it can show
    def available_all(self):
        """[(name, icon, run)]: the add-ins of LinBASIC Studio that run from a button, and the add-ins of the user, in
        the order of the Add-In Manager (VB6 leaves out DTC Framework Registrar, Source Code Control and itself; the
        add-ins LinBASIC Studio has not are not there)"""
        from . import resedit as R
        from . import addinhost as AH
        m = self.main
        out = [(name, icon, run) for name, icon, run in m.builtin_addin_commands()]
        for a in AH.user_addins(m):
            out.append((a["name"], addin_icon(16), lambda p=a["progid"]: AH.run_external(m, p)))
        out = [x for x in out if x[0] != R.AITOOL]
        return sorted(out, key=lambda x: x[0].lower())

    def available(self):
        """the same without the add-ins Delete took away from the list"""
        deleted = {n.lower() for n in (self.main.S["aitool_deleted"] or [])}
        return [x for x in self.available_all() if x[0].lower() not in deleted]

    def items(self):
        """the names of the add-ins that have a button"""
        return [n for n in (self.main.S["aitool_items"] or [])]

    # ------------------------------------------------------------ the toolbar
    def show(self):
        m = self.main
        if self.tb is None:
            tb = QToolBar(TOOLBAR, m)
            tb.setObjectName("AddInToolbar")
            tb.setIconSize(QSize(16, 16))
            m.addToolBarBreak()
            m.addToolBar(tb)
            self.tb = tb
            a = m.view_toolbars_action(tb, "&" + TOOLBAR)
            self.view_action = a
        self.fill()
        self.tb.show()

    def hide(self):
        if self.tb is None:
            return
        m = self.main
        m.remove_view_toolbars_action(getattr(self, "view_action", None))
        m.removeToolBarBreak(self.tb)
        m.removeToolBar(self.tb)
        self.tb.deleteLater()
        self.tb = None

    def fill(self):
        tb = self.tb
        tb.clear()
        a = tb.addAction(add_remove_icon(16), TITLE)
        a.triggered.connect(self.add_remove)
        self.a_add_remove = a
        tb.addSeparator()
        chosen = {n.lower() for n in self.items()}
        self.buttons = {}
        for name, icon, run in self.available():
            if name.lower() in chosen:
                b = tb.addAction(icon, name)
                b.setToolTip(name)
                b.triggered.connect(lambda _c=False, f=run: f())
                self.buttons[name] = b

    def press(self, name):
        """(the tests) the button of an add-in"""
        b = self.buttons.get(name)
        if b is not None:
            b.trigger()
        return b is not None

    # ------------------------------------------------------------ Add/Remove Toolbar Items
    def add_remove(self):
        dlg = AddRemoveDialog(self)
        self.main._aitool_dialog = dlg          # (the tests)
        if dlg.exec():
            self.main.S["aitool_items"] = dlg.chosen()
            self.main.S["aitool_deleted"] = sorted(dlg.deleted)
            self.main.S.save()
            if self.tb is not None:
                self.fill()


class AddRemoveDialog(QDialog):
    def __init__(self, bar):
        super().__init__(bar.main)
        self.bar = bar
        self.main = bar.main
        self.setWindowTitle(TITLE)
        self.deleted = set(self.main.S["aitool_deleted"] or [])
        lay = QGridLayout(self)
        lab = QLabel("&Available Add-Ins (check to show on Toolbar)")
        self.list = QListWidget()
        lab.setBuddy(self.list)
        lay.addWidget(lab, 0, 0)
        lay.addWidget(self.list, 1, 0)
        btns = QVBoxLayout()
        self.ok = QPushButton("OK")
        self.ok.setDefault(True)
        self.ok.clicked.connect(self.accept)
        self.cancel = QPushButton("Cancel")
        self.cancel.clicked.connect(self.reject)
        self.browse_b = QPushButton("&Browse...")
        self.browse_b.clicked.connect(self.browse)
        self.delete_b = QPushButton("&Delete")
        self.delete_b.clicked.connect(self.delete)
        self.help_b = QPushButton("&Help")
        self.help_b.clicked.connect(lambda: self.main.help_keyword("Add-In Toolbar")
                                    if hasattr(self.main, "help_keyword") else None)
        for b in (self.ok, self.cancel):
            btns.addWidget(b)
        btns.addSpacing(12)
        for b in (self.browse_b, self.delete_b):
            btns.addWidget(b)
        btns.addStretch(1)
        btns.addWidget(self.help_b)
        lay.addLayout(btns, 0, 1, 2, 1)
        self.fill()
        self.resize(430, 250)

    def fill(self, keep=None):
        chosen = {n.lower() for n in (keep if keep is not None else self.bar.items())}
        self.list.clear()
        gone = {n.lower() for n in self.deleted}
        for name, icon, run in self.bar.available_all():
            if name.lower() in gone:
                continue
            it = QListWidgetItem(name)
            it.setFlags(it.flags() | Qt.ItemFlag.ItemIsUserCheckable)
            it.setCheckState(Qt.CheckState.Checked if name.lower() in chosen else Qt.CheckState.Unchecked)
            self.list.addItem(it)
        self.list.setCurrentRow(-1)

    def chosen(self):
        return [self.list.item(i).text() for i in range(self.list.count())
                if self.list.item(i).checkState() == Qt.CheckState.Checked]

    def set_checked(self, name, on=True):
        for i in range(self.list.count()):
            it = self.list.item(i)
            if it.text() == name:
                it.setCheckState(Qt.CheckState.Checked if on else Qt.CheckState.Unchecked)
                return True
        return False

    def browse(self, path=None):
        """New Add-In: an add-in program that File > Make made (VB6: a .dll, .exe or .ocx)"""
        if path is None:
            flt = "Add-Ins (*.exe *)" if os.name != "nt" else "Add-Ins (*.exe)"
            path, _ = QFileDialog.getOpenFileName(self, "New Add-In", self.main.S["last_dir"] or os.path.expanduser("~"),
                                                  flt)
            if not path:
                return None
        from . import addinhost as AH
        real = os.path.realpath(path)
        a = next((x for x in AH.user_addins(self.main) if x.get("exe") and os.path.realpath(x["exe"]) == real), None)
        if a is None:
            self.main.addin_message(QMessageBox.Icon.Critical, TITLE, f"'{path}' is not a Valid Add-In!")
            return None
        keep = self.chosen() + [a["name"]]
        self.deleted = {n for n in self.deleted if n.lower() != a["name"].lower()}
        self.fill(keep)
        return a["name"]

    def delete(self):
        it = self.list.currentItem()
        if it is None or not it.isSelected():
            return False
        r = self.main.addin_question(TITLE, "Are you sure you want to Delete this Add-In?")
        if r != "yes":
            return False
        self.deleted.add(it.text())
        keep = [n for n in self.chosen() if n != it.text()]
        self.fill(keep)
        return True
