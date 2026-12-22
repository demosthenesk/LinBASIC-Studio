# LinBASIC Studio - the Visual Modeler (Phase 60)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""Add-Ins > Visual Modeler (Phase 60): the add-ins "Visual Modeler Add-In" and "Visual Modeler Menus Add-In" of the
Add-In Manager. With the Menus add-in loaded the Add-Ins menu has VB6's submenu Visual Modeler: Reverse Engineering
Wizard..., Browse Class Diagram, About Visual Modeler AddIn... (VB-TESTS/DEV-60 p60_o2b); they need the Visual Modeler
Add-In loaded too, as VB6's ("A connection to the Visual Modeler Add-Ins in Visual Basic could not be established.").

The Visual Modeler window (VB6's MSVM.EXE 2.0, shots p60_re*, p60_cw*, p60_gc*): the browser (Logical View with the
three tiers and Unassigned, Component View, Deployment View), the documentation of the selected element, the class
diagram "Three-Tiered Service Model" (User Services | Business Services | Data Services) with the classes as UML boxes
(<<stereotype>>, name, attributes "Name : String", operations "<<Get>> Balance()"), the associations (+Role) and the
realized interfaces; the classes are moved with the mouse, a double click opens the Class Specification (General,
Methods, Properties, Relations). Menus: File (New, Open..., Save, Save As..., Export Diagram..., Close), Edit (Delete),
Tools (Class Wizard..., Generate Code, Layout Diagram, Visual Basic > Reverse Engineering Wizard...), Help.

The wizards are VB6's: the Reverse Engineering Wizard (Selection of Model, Welcome, Selection of Project Items,
Assignment of Project Items, Finish with the estimate, Summary / Log), the Class Wizard (Name of new class,
Documentation, Service type, Inheritance, Methods, Properties, Summary) and the Code Generation Wizard (Welcome, Select
Classes, Preview Classes, General Options, Finish, Summary / Log). What they make is vmmodel's."""
import html
import os

from PyQt6.QtCore import Qt, QRectF, QPointF, QSizeF
from PyQt6.QtGui import (QAction, QColor, QPen, QBrush, QFont, QFontMetricsF, QPainter, QPolygonF, QImage, QIcon,
                         QPixmap, QKeySequence)
from PyQt6.QtWidgets import (QMainWindow, QWidget, QVBoxLayout, QHBoxLayout, QSplitter, QTreeWidget, QTreeWidgetItem,
                             QPlainTextEdit, QGraphicsView, QGraphicsScene, QGraphicsItem, QGraphicsObject, QMessageBox,
                             QFileDialog, QDialog, QLabel, QPushButton, QListWidget, QListWidgetItem, QStackedWidget,
                             QFrame, QCheckBox, QLineEdit, QComboBox, QRadioButton, QButtonGroup, QGroupBox,
                             QTabWidget, QTableWidget, QTableWidgetItem, QGridLayout, QAbstractItemView, QMenu,
                             QApplication)

from . import vmmodel as V

TITLE = "Visual Modeler"
ADDIN = "Visual Modeler Add-In"
MENUS_ADDIN = "Visual Modeler Menus Add-In"
NO_CONNECTION = ("Error: A connection to the Visual Modeler Add-Ins in Visual Basic could not be established.\n\n"
                 "Choose Add-In Manager from the Add-Ins menu in Visual Basic.\nMake sure that:\n- The Visual Modeler "
                 "API and Menus add-ins have the \"Loaded\" and \"Load at startup\" settings checked.")
NO_PROJECT = "No Visual Basic project was selected for reverse engineering."
SCALE = 0.42                                    # scene pixels per Rose unit


def vmodeler_icon(size=16):
    pm = QPixmap(size, size)
    pm.fill(Qt.GlobalColor.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.RenderHint.Antialiasing)
    s = size / 16.0
    p.scale(s, s)
    p.setPen(QPen(QColor(0, 0, 0), 1))
    p.setBrush(QColor(255, 255, 210))
    p.drawRect(QRectF(1.5, 1.5, 7, 6))
    p.drawRect(QRectF(7.5, 9.5, 7, 5))
    p.setPen(QPen(QColor(150, 0, 0), 1.2))
    p.drawLine(5, 8, 5, 12)
    p.drawLine(5, 12, 7, 12)
    p.end()
    return QIcon(pm)


# ---------------------------------------------------------------------------------------------------- the diagram
def _font(bold=False, italic=False):
    f = QFont("Tahoma")
    f.setPixelSize(12)
    f.setBold(bold)
    f.setItalic(italic)
    return f


class ClassItem(QGraphicsObject):
    """a class on the diagram: <<stereotype>>, the name, the attributes, the operations"""

    def __init__(self, view, cls):
        super().__init__()
        self.view, self.cls = view, cls
        self.setFlags(QGraphicsItem.GraphicsItemFlag.ItemIsMovable | QGraphicsItem.GraphicsItemFlag.ItemIsSelectable |
                      QGraphicsItem.GraphicsItemFlag.ItemSendsGeometryChanges)
        self._size = self.measure()

    def lines(self):
        c = self.cls
        top = ([f"<<{c.stereotype}>>"] if c.stereotype else []) + [c.name]
        attrs = [a.label() for a in c.attributes]
        ops = [o.label() for o in c.operations]
        return top, attrs, ops

    def measure(self):
        top, attrs, ops = self.lines()
        fm = QFontMetricsF(_font())
        fb = QFontMetricsF(_font(True))
        w = max([fb.horizontalAdvance(t) for t in top] + [fm.horizontalAdvance(t) + 18 for t in attrs + ops] + [60])
        h = (len(top) + len(attrs) + len(ops)) * 15 + 18
        return QSizeF(w + 14, h)

    def boundingRect(self):
        s = self._size
        return QRectF(-s.width() / 2 - 2, -s.height() / 2 - 2, s.width() + 4, s.height() + 4)

    def rect(self):
        s = self._size
        return QRectF(-s.width() / 2, -s.height() / 2, s.width(), s.height())

    def paint(self, p, opt, widget=None):
        r = self.rect()
        p.setPen(QPen(QColor(0, 0, 0), 1))
        p.setBrush(QColor(255, 255, 255))
        p.drawRect(r)
        top, attrs, ops = self.lines()
        y = r.top() + 2
        for k, t in enumerate(top):
            p.setFont(_font(bold=(k == len(top) - 1)))
            p.drawText(QRectF(r.left(), y, r.width(), 15), int(Qt.AlignmentFlag.AlignHCenter), t)
            y += 15
        y += 3
        p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y))
        p.setFont(_font())
        for i, a in enumerate(self.cls.attributes):
            self._icon(p, r.left() + 4, y + 4, "attr", a.export)
            p.drawText(QRectF(r.left() + 16, y + 1, r.width() - 16, 15), 0, attrs[i])
            y += 15
        y += 3
        p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y))
        for i, o in enumerate(self.cls.operations):
            self._icon(p, r.left() + 4, y + 4, "op", o.export)
            p.drawText(QRectF(r.left() + 16, y + 1, r.width() - 16, 15), 0, ops[i])
            y += 15
        if self.isSelected():
            p.setBrush(QColor(0, 0, 0))
            for x, yy in ((r.left(), r.top()), (r.right(), r.top()), (r.left(), r.bottom()), (r.right(), r.bottom())):
                p.drawRect(QRectF(x - 3, yy - 3, 6, 6))

    @staticmethod
    def _icon(p, x, y, kind, export):
        """our own marks: a diamond (attribute) / a block (operation), with a lock when not Public"""
        p.save()
        p.setPen(QPen(QColor(0, 0, 0), 0.6))
        p.setBrush(QColor(0, 170, 220) if kind == "attr" else QColor(220, 0, 200))
        if kind == "attr":
            p.drawPolygon(QPolygonF([QPointF(x + 4, y), QPointF(x + 8, y + 4), QPointF(x + 4, y + 8), QPointF(x, y + 4)]))
        else:
            p.drawPolygon(QPolygonF([QPointF(x, y + 2), QPointF(x + 5, y), QPointF(x + 8, y + 3), QPointF(x + 3, y + 7)]))
        if export != "Public":
            p.setBrush(QColor(240, 200, 60))
            p.drawRect(QRectF(x + 3, y + 4, 5, 4))
        p.restore()

    def itemChange(self, change, value):
        if change == QGraphicsItem.GraphicsItemChange.ItemPositionHasChanged:
            pos = self.pos()
            self.cls.pos = (int(pos.x() / SCALE), int(pos.y() / SCALE))
            self.view.model.dirty = True
            self.view.update_lines()
        return super().itemChange(change, value)

    def mouseDoubleClickEvent(self, ev):
        self.view.window.open_spec(self.cls)

    def mouseReleaseEvent(self, ev):
        super().mouseReleaseEvent(ev)
        self.view.after_move()


class Diagram(QGraphicsView):
    """the class diagram "Three-Tiered Service Model": the tiers side by side, the classes, their relations"""

    def __init__(self, window):
        self.scene_ = QGraphicsScene()
        super().__init__(self.scene_)
        self.window = window
        self.model = window.model
        self.items = {}
        self.setRenderHint(QPainter.RenderHint.Antialiasing)
        self.setBackgroundBrush(QColor(255, 255, 255))
        self.setDragMode(QGraphicsView.DragMode.RubberBandDrag)
        self.scene_.selectionChanged.connect(window.selection_changed)

    def rebuild(self):
        self.model = self.window.model
        self.scene_.clear()
        self.items = {}
        dirty = self.model.dirty
        made = {c.name: ClassItem(self, c) for c in self.model.classes}
        self.relayout(made)
        for c in self.model.classes:
            it = made[c.name]
            it.setPos(c.pos[0] * SCALE, c.pos[1] * SCALE)
            self.scene_.addItem(it)
            self.items[c.name] = it
        self.model.dirty = dirty                # (the boxes placed: not a change of the model)
        self.update_lines()
        self.fit_scene()

    def relayout(self, items=None):
        """the tiers as VB6's Visual Modeler has them (vmmodel.tier_layout), with the sizes of the boxes drawn here"""
        items = items or self.items

        def size(c):                            # (room for the box drawn here and for VB6's, which is taller)
            w, h = V.class_size(c)
            it = items.get(c.name)
            if it is None:
                return w, h
            r = it.rect()
            return max(w, int(r.width() / SCALE) + 1), max(h, int(r.height() / SCALE) + 1)
        self.bounds = V.tier_layout(self.model, size, top=int(40 / SCALE), strict=True)
        self.model.tier_left = {t: self.bounds[t][0] for t in V.TIERS}     # (the TierViews of the .mdl)
        return self.bounds

    def after_move(self):
        """a class moved by the mouse: the tiers again (a class stays in its tier, a tier grows)"""
        self.relayout()
        for it in self.items.values():
            x, y = it.cls.pos
            if abs(it.pos().x() - x * SCALE) > 1 or abs(it.pos().y() - y * SCALE) > 1:
                it.setPos(x * SCALE, y * SCALE)
        self.fit_scene()

    def fit_scene(self):
        r = self.scene_.itemsBoundingRect()
        right = self.tier_columns()[-1][2] * SCALE
        self.scene_.setSceneRect(QRectF(0, 0, max(r.right() + 60, right + 40), max(r.bottom() + 60, 600)))
        self.viewport().update()

    def tier_columns(self):
        """[(tier, left, right)] in Rose units: the three tiers, and Unassigned when it has classes"""
        b = getattr(self, "bounds", None) or self.relayout()
        tiers = V.TIERS + ([V.UNASSIGNED] if self.model.package_classes(V.UNASSIGNED) else [])
        order = V.TIERS + [V.UNASSIGNED]
        return [(t, b[t][0], b[order[k + 1]][0] if k + 1 < len(order) else b[t][1])   # (to the next tier's edge)
                for k, t in ((order.index(t), t) for t in tiers)]

    def drawBackground(self, p, rect):
        super().drawBackground(p, rect)
        p.setPen(QPen(QColor(0, 0, 0), 1))
        p.setFont(_font(True))
        h = max(self.sceneRect().height(), 600)
        for k, (t, left, right) in enumerate(self.tier_columns()):
            x, w = left * SCALE, (right - left) * SCALE
            p.drawText(QRectF(x, 4, w, 20), int(Qt.AlignmentFlag.AlignHCenter), t)
            p.drawLine(QPointF(x, 26), QPointF(x + w, 26))
            if k:
                p.drawLine(QPointF(x, 0), QPointF(x, h))

    def update_lines(self):
        for it in list(self.scene_.items()):
            if it.data(0) == "line":
                self.scene_.removeItem(it)
        pen = QPen(QColor(0, 0, 0), 1)
        for c, r in self.model.associations():
            a, b = self.items.get(c.name), self.items.get(r.supplier)
            if a is None or b is None:
                continue
            p1, p2 = self._edge(a, b), self._edge(b, a)
            line = self.scene_.addLine(p1.x(), p1.y(), p2.x(), p2.y(), pen)
            line.setData(0, "line")
            self._arrow(p1, p2, open_=True)
            t = self.scene_.addSimpleText(("+" if r.export == "Public" else "-") + r.name, _font())
            t.setPos(p2.x() + (p1.x() - p2.x()) * 0.18 + 3, p2.y() + (p1.y() - p2.y()) * 0.18 - 14)
            t.setData(0, "line")
        for c, i in self.model.realizations():
            a, b = self.items.get(c.name), self.items.get(i)
            if a is None or b is None:
                continue
            p1, p2 = self._edge(a, b), self._edge(b, a)
            line = self.scene_.addLine(p1.x(), p1.y(), p2.x(), p2.y(), pen)
            line.setData(0, "line")
            self._arrow(p1, p2, open_=False)

    @staticmethod
    def _edge(a, b):
        """where the line from a's centre to b's leaves a's box"""
        ca, cb = a.pos(), b.pos()
        r = a.rect()
        dx, dy = cb.x() - ca.x(), cb.y() - ca.y()
        if dx == 0 and dy == 0:
            return ca
        tx = (r.width() / 2) / abs(dx) if dx else 1e9
        ty = (r.height() / 2) / abs(dy) if dy else 1e9
        t = min(tx, ty)
        return QPointF(ca.x() + dx * t, ca.y() + dy * t)

    def _arrow(self, p1, p2, open_=True):
        import math
        ang = math.atan2(p2.y() - p1.y(), p2.x() - p1.x())
        size = 10
        a1 = QPointF(p2.x() - size * math.cos(ang - 0.45), p2.y() - size * math.sin(ang - 0.45))
        a2 = QPointF(p2.x() - size * math.cos(ang + 0.45), p2.y() - size * math.sin(ang + 0.45))
        pen = QPen(QColor(0, 0, 0), 1)
        if open_:
            for q in (a1, a2):
                ln = self.scene_.addLine(p2.x(), p2.y(), q.x(), q.y(), pen)
                ln.setData(0, "line")
        else:
            poly = self.scene_.addPolygon(QPolygonF([p2, a1, a2]), pen, QBrush(QColor(255, 255, 255)))
            poly.setData(0, "line")

    def selected_classes(self):
        return [it.cls for it in self.scene_.selectedItems() if isinstance(it, ClassItem)]

    # ------------------------------------------------------------ export
    def export_png(self, path):
        r = self.scene_.itemsBoundingRect().adjusted(-20, -40, 20, 20)
        r.setTop(0)
        r.setLeft(0)
        img = QImage(int(r.width()), int(r.height()), QImage.Format.Format_ARGB32)
        img.fill(QColor(255, 255, 255))
        p = QPainter(img)
        p.setRenderHint(QPainter.RenderHint.Antialiasing)
        self.drawBackground(p, r)
        self.scene_.render(p, QRectF(0, 0, r.width(), r.height()), r)
        p.end()
        return img.save(path, "PNG")

    def export_svg(self, path):
        """our own SVG of the diagram: the tiers, the boxes and their texts, the lines"""
        r = self.scene_.itemsBoundingRect()
        cols = self.tier_columns()
        w, h = int(max(r.right() + 40, cols[-1][2] * SCALE)), int(r.bottom() + 40)
        out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" font-family="Tahoma, sans-serif" '
               f'font-size="12"><rect width="{w}" height="{h}" fill="white"/>']
        for k, (t, left, right) in enumerate(cols):
            x, cw = left * SCALE, (right - left) * SCALE
            out.append(f'<text x="{x + cw / 2:.1f}" y="18" text-anchor="middle" font-weight="bold">'
                       f'{html.escape(t)}</text><line x1="{x:.1f}" y1="26" x2="{x + cw:.1f}" y2="26" '
                       f'stroke="black"/>' + (f'<line x1="{x:.1f}" y1="0" x2="{x:.1f}" y2="{h}" stroke="black"/>'
                                               if k else ""))
        for it in self.scene_.items():
            if isinstance(it, ClassItem):
                rr = it.rect().translated(it.pos())
                out.append(f'<rect x="{rr.x():.1f}" y="{rr.y():.1f}" width="{rr.width():.1f}" height="{rr.height():.1f}" '
                           'fill="white" stroke="black"/>')
                top, attrs, ops = it.lines()
                y = rr.y() + 14
                for k, t in enumerate(top):
                    fw = ' font-weight="bold"' if k == len(top) - 1 else ""
                    out.append(f'<text x="{rr.center().x():.1f}" y="{y:.1f}" text-anchor="middle"{fw}>'
                               f'{html.escape(t)}</text>')
                    y += 15
                y += 3 - 11
                out.append(f'<line x1="{rr.x():.1f}" y1="{y:.1f}" x2="{rr.right():.1f}" y2="{y:.1f}" stroke="black"/>')
                for t in attrs:
                    out.append(f'<text x="{rr.x() + 16:.1f}" y="{y + 12:.1f}">{html.escape(t)}</text>')
                    y += 15
                y += 3
                out.append(f'<line x1="{rr.x():.1f}" y1="{y:.1f}" x2="{rr.right():.1f}" y2="{y:.1f}" stroke="black"/>')
                for t in ops:
                    out.append(f'<text x="{rr.x() + 16:.1f}" y="{y + 12:.1f}">{html.escape(t)}</text>')
                    y += 15
            elif it.data(0) == "line":
                if hasattr(it, "line"):
                    ln = it.line()
                    out.append(f'<line x1="{ln.x1():.1f}" y1="{ln.y1():.1f}" x2="{ln.x2():.1f}" y2="{ln.y2():.1f}" '
                               'stroke="black"/>')
                elif hasattr(it, "polygon"):
                    pts = " ".join(f"{q.x():.1f},{q.y():.1f}" for q in it.polygon())
                    out.append(f'<polygon points="{pts}" fill="white" stroke="black"/>')
                elif hasattr(it, "text"):
                    out.append(f'<text x="{it.pos().x():.1f}" y="{it.pos().y() + 12:.1f}">{html.escape(it.text())}</text>')
        out.append("</svg>")
        with open(path, "w", encoding="utf-8") as f:
            f.write("\n".join(out) + "\n")
        return True


# ---------------------------------------------------------------------------------------------------- the window
class ModelerWindow(QMainWindow):
    """the window of the Visual Modeler: "Visual Modeler - <model> - [Class Diagram: Logical View / Three-Tiered
    Service Model]" """

    def __init__(self, main, model=None, quiet=False):
        super().__init__(main)
        self.setWindowFlag(Qt.WindowType.Window, True)
        self.main = main
        self.quiet = quiet
        self.messages = []
        self.answers = {}
        self.model = model or V.Model()
        self.setWindowIcon(vmodeler_icon(16))
        sp = QSplitter(Qt.Orientation.Horizontal)
        left = QSplitter(Qt.Orientation.Vertical)
        self.browser = QTreeWidget()
        self.browser.setHeaderHidden(True)
        self.browser.itemSelectionChanged.connect(self.browser_selected)
        self.browser.itemDoubleClicked.connect(self._browser_double)
        left.addWidget(self.browser)
        self.doc = QPlainTextEdit()
        self.doc.textChanged.connect(self._doc_changed)
        left.addWidget(self.doc)
        left.setSizes([400, 150])
        sp.addWidget(left)
        self.diagram = Diagram(self)
        sp.addWidget(self.diagram)
        sp.setSizes([220, 760])
        self.setCentralWidget(sp)
        self._doc_target = None
        self._menus()
        self.refresh()
        self.resize(1000, 640)

    def _act(self, menu, text, slot, key=None):
        a = QAction(text, self)
        if key:
            a.setShortcut(QKeySequence(key))
        a.triggered.connect(lambda _=False: slot())
        menu.addAction(a)
        return a

    def _menus(self):
        mb = self.menuBar()
        m = mb.addMenu("&File")
        self._act(m, "&New", self.new_model, "Ctrl+N")
        self._act(m, "&Open...", self.open_dialog, "Ctrl+O")
        self._act(m, "&Save", self.save, "Ctrl+S")
        self._act(m, "Save &As...", self.save_as)
        m.addSeparator()
        self._act(m, "&Export Diagram...", self.export_dialog)
        m.addSeparator()
        self._act(m, "&Close", self.close)
        m = mb.addMenu("&Edit")
        self._act(m, "&Delete", self.delete_selected, "Del")
        self._act(m, "Select &All", lambda: [it.setSelected(True) for it in self.diagram.items.values()], "Ctrl+A")
        m = mb.addMenu("&Tools")
        self._act(m, "&Layout Diagram", self.layout_diagram)
        m.addSeparator()
        self._act(m, "Class &Wizard...", self.class_wizard)
        self._act(m, "&Generate Code", self.generate_code)
        vb = m.addMenu("Visual &Basic")
        self._act(vb, "&Reverse Engineering Wizard...", lambda: reverse_engineering_wizard(self.main, self))
        m = mb.addMenu("&Help")
        self._act(m, "&About Visual Modeler...", lambda: about(self))

    # ------------------------------------------------------------ messages
    def message(self, text, title=TITLE, info=False):
        self.messages.append(text)
        if not self.quiet:
            (QMessageBox.information if info else QMessageBox.warning)(self, title, text)

    def ask(self, text, title=TITLE, cancel=False):
        self.messages.append(text)
        if self.quiet:
            for k, v in self.answers.items():
                if text.startswith(k):
                    return v
            return "yes"
        B = QMessageBox.StandardButton
        r = QMessageBox.question(self, title, text, B.Yes | B.No | (B.Cancel if cancel else B.NoButton))
        return {B.Yes: "yes", B.No: "no"}.get(r, "cancel")

    # ------------------------------------------------------------ the model
    def name(self):
        return os.path.basename(self.model.path) if self.model.path else "(untitled)"

    def refresh(self):
        self.setWindowTitle(f"{TITLE} - {self.name()} - [Class Diagram: Logical View / Three-Tiered Service Model]")
        self.fill_browser()
        self.diagram.rebuild()

    def fill_browser(self):
        self.browser.clear()
        lv = QTreeWidgetItem(["Logical View"])
        self.browser.addTopLevelItem(lv)
        QTreeWidgetItem(lv, ["Three-Tiered Service Model"]).setData(0, Qt.ItemDataRole.UserRole, ("diagram", None))
        for p in V.TIERS + [x for x in self.model.packages if x not in V.TIERS and self.model.package_classes(x)]:
            pi = QTreeWidgetItem(lv, [p])
            pi.setData(0, Qt.ItemDataRole.UserRole, ("package", p))
            for c in self.model.package_classes(p):
                comp = f" ( {c.component} )" if c.component else ""
                st = f"<<{c.stereotype}>> " if c.stereotype else ""
                ci = QTreeWidgetItem(pi, [st + c.name + comp])
                ci.setData(0, Qt.ItemDataRole.UserRole, ("class", c.name))
                for a in c.attributes:
                    QTreeWidgetItem(ci, [a.name]).setData(0, Qt.ItemDataRole.UserRole, ("member", (c.name, a)))
                for r in c.roles:
                    QTreeWidgetItem(ci, [r.name]).setData(0, Qt.ItemDataRole.UserRole, ("member", (c.name, r)))
                for o in c.operations:
                    QTreeWidgetItem(ci, [o.name]).setData(0, Qt.ItemDataRole.UserRole, ("member", (c.name, o)))
        lv.setExpanded(True)
        cv = QTreeWidgetItem(["Component View"])
        self.browser.addTopLevelItem(cv)
        if self.model.component:
            QTreeWidgetItem(cv, [f"<<{self.model.component.get('type', 'EXE')}>> {self.model.component['name']}"])
        cv.setExpanded(True)
        self.browser.addTopLevelItem(QTreeWidgetItem(["Deployment View"]))

    def browser_selected(self):
        it = self.browser.currentItem()
        d = it.data(0, Qt.ItemDataRole.UserRole) if it is not None else None
        target = None
        if d and d[0] == "class":
            target = self.model.cls(d[1])
            if target is not None and target.name in self.diagram.items:
                self.diagram.scene_.clearSelection()
                self.diagram.items[target.name].setSelected(True)
                self.diagram.centerOn(self.diagram.items[target.name])
        elif d and d[0] == "member":
            target = d[1][1]
        elif d and d[0] == "package":
            target = ("package", d[1])
        self._show_doc(target)

    def _browser_double(self, it):
        d = it.data(0, Qt.ItemDataRole.UserRole)
        if d and d[0] == "class":
            self.open_spec(self.model.cls(d[1]))

    def selection_changed(self):
        sel = self.diagram.selected_classes()
        self._show_doc(sel[0] if len(sel) == 1 else None)

    def _show_doc(self, target):
        self._doc_target = None
        if isinstance(target, tuple):
            self.doc.setPlainText(V.TIER_DOC.get(target[1], ""))
            self.doc.setReadOnly(True)
            return
        self.doc.setReadOnly(target is None)
        self.doc.setPlainText(getattr(target, "doc", "") if target is not None else "")
        self._doc_target = target

    def _doc_changed(self):
        t = self._doc_target
        if t is not None and getattr(t, "doc", None) != self.doc.toPlainText():
            t.doc = self.doc.toPlainText()
            self.model.dirty = True

    def layout_diagram(self):
        for c in self.model.classes:
            c.pos = None
        self.model.tier_left = {}
        self.model.dirty = True
        self.diagram.rebuild()

    def delete_selected(self):
        sel = self.diagram.selected_classes()
        for c in sel:
            self.model.remove_class(c.name)
        if sel:
            self.refresh()

    # ------------------------------------------------------------ files
    def maybe_save(self):
        if not self.model.dirty:
            return True
        r = self.ask(f"Save changes to {self.name()}?", cancel=True)
        if r == "cancel":
            return False
        if r == "yes":
            return self.save()
        return True

    def new_model(self):
        if not self.maybe_save():
            return
        self.model = V.Model()
        self.refresh()

    def open_dialog(self):
        if not self.maybe_save():
            return
        path, _ = QFileDialog.getOpenFileName(self, "Open", "", "Models (*.mdl);;All Files (*)")
        if path:
            self.open_path(path)

    def open_path(self, path):
        try:
            self.model = V.read_petal(path)
        except (OSError, V.PetalError) as e:
            self.message(f"Unable to open '{path}': {e}")
            return False
        self._recent(path)
        self.refresh()
        return True

    def _recent(self, path):
        S = getattr(self.main, "S", None)
        if S is not None:
            lst = [p for p in (S.get("vmodeler_recent", []) or []) if p != path]
            S["vmodeler_recent"] = [path] + lst[:7]
            S.save()

    def save(self):
        if self.model.path is None:
            return self.save_as()
        V.write_petal(self.model, self.model.path)
        self.refresh()
        return True

    def save_as(self, path=None):
        if path is None:
            if self.quiet:
                return False
            start = ""
            q = getattr(self.main, "project", None)
            if q is not None and q.path:
                start = os.path.join(os.path.dirname(q.path), q.name + ".mdl")
            path, _ = QFileDialog.getSaveFileName(self, "Save As", start, "Models (*.mdl)")
            if not path:
                return False
        if not path.lower().endswith(".mdl"):
            path += ".mdl"
        V.write_petal(self.model, path)
        self._recent(path)
        self.refresh()
        return True

    def export_dialog(self, path=None):
        if path is None:
            path, _ = QFileDialog.getSaveFileName(self, "Export Diagram", "", "PNG Image (*.png);;SVG Image (*.svg)")
            if not path:
                return False
        return self.diagram.export_svg(path) if path.lower().endswith(".svg") else self.diagram.export_png(path)

    def closeEvent(self, ev):
        if not self.quiet and not self.maybe_save():
            ev.ignore()
            return
        wins = getattr(self.main, "_vmodeler_windows", [])
        if self in wins:
            wins.remove(self)
        super().closeEvent(ev)

    # ------------------------------------------------------------ dialogs
    def open_spec(self, cls):
        if cls is None:
            return None
        dlg = ClassSpec(self, cls)
        self.last_spec = dlg
        if self.quiet:
            return dlg
        if dlg.exec():
            dlg.apply()
            self.refresh()
        return dlg

    def class_wizard(self):
        wz = ClassWizard(self)
        self.last_class_wizard = wz
        if self.quiet:
            return wz
        wz.exec()
        return wz

    def generate_code(self):
        wz = CodeGenWizard(self)
        self.last_codegen = wz
        if self.quiet:
            return wz
        wz.exec()
        return wz


# ---------------------------------------------------------------------------------------------------- Class Specification
class ClassSpec(QDialog):
    """Class Specification for <class>: General (Name, Stereotype, Documentation), Methods, Properties, Relations"""

    def __init__(self, window, cls):
        super().__init__(window)
        self.window, self.cls = window, cls
        self.setWindowTitle(f"Class Specification for {cls.name}")
        lay = QVBoxLayout(self)
        self.tabs = QTabWidget()
        g = QWidget()
        gl = QGridLayout(g)
        gl.addWidget(QLabel("Name:"), 0, 0)
        self.name = QLineEdit(cls.name)
        gl.addWidget(self.name, 0, 1)
        gl.addWidget(QLabel("Stereotype:"), 1, 0)
        self.stereotype = QComboBox()
        self.stereotype.setEditable(True)
        self.stereotype.addItems(V.STEREOTYPES)
        self.stereotype.setCurrentText(cls.stereotype)
        gl.addWidget(self.stereotype, 1, 1)
        gl.addWidget(QLabel("Documentation:"), 2, 0)
        self.doc = QPlainTextEdit(cls.doc)
        gl.addWidget(self.doc, 3, 0, 1, 2)
        self.tabs.addTab(g, "General")
        self.ops = self._table(["Stereotype", "Operation", "Parameters", "Return Type", "Export"],
                               [[o.stereotype, o.name, ", ".join(p.text() for p in o.params), o.result, o.export]
                                for o in cls.operations])
        self.tabs.addTab(self._with_buttons(self.ops, 5), "Methods")
        self.attrs = self._table(["Name", "Type", "Initial", "Export"],
                                 [[a.name, a.type, a.initial, a.export] for a in cls.attributes])
        self.tabs.addTab(self._with_buttons(self.attrs, 4), "Properties")
        rel = self._table(["Relation", "Name", "Supplier"],
                          [["Association", r.name, r.supplier] for r in cls.roles] +
                          [["Realizes", "", i] for i in cls.implements])
        self.rels = rel
        self.tabs.addTab(self._with_buttons(rel, 3), "Relations")
        lay.addWidget(self.tabs)
        row = QHBoxLayout()
        row.addStretch(1)
        for text, slot in (("OK", self.accept), ("Cancel", self.reject)):
            b = QPushButton(text)
            b.clicked.connect(slot)
            row.addWidget(b)
        lay.addLayout(row)
        self.resize(560, 420)

    @staticmethod
    def _table(headers, rows):
        t = QTableWidget(len(rows), len(headers))
        t.setHorizontalHeaderLabels(headers)
        t.verticalHeader().hide()
        t.horizontalHeader().setStretchLastSection(True)
        for i, r in enumerate(rows):
            for j, v in enumerate(r):
                t.setItem(i, j, QTableWidgetItem(v))
        return t

    def _with_buttons(self, table, ncols):
        w = QWidget()
        lay = QVBoxLayout(w)
        lay.addWidget(table)
        row = QHBoxLayout()
        b = QPushButton("Insert")
        b.clicked.connect(lambda: self.insert_row(table))
        row.addWidget(b)
        b = QPushButton("Delete")
        b.clicked.connect(lambda: table.removeRow(table.currentRow()) if table.currentRow() >= 0 else None)
        row.addWidget(b)
        row.addStretch(1)
        lay.addLayout(row)
        return w

    @staticmethod
    def insert_row(table, values=None):
        r = table.rowCount()
        table.insertRow(r)
        defaults = {"Export": "Public", "Type": "Variant"}
        for j in range(table.columnCount()):
            h = table.horizontalHeaderItem(j).text()
            v = values[j] if values and j < len(values) else defaults.get(h, "")
            table.setItem(r, j, QTableWidgetItem(v))
        return r

    @staticmethod
    def _cell(t, i, j):
        it = t.item(i, j)
        return it.text().strip() if it is not None else ""

    def apply(self):
        c, model = self.cls, self.window.model
        old = c.name
        c.name = self.name.text().strip() or c.name
        if c.name != old:
            for o in model.classes:
                for r in o.roles:
                    if r.supplier == old:
                        r.supplier = c.name
                o.implements = [c.name if i == old else i for i in o.implements]
        c.stereotype = self.stereotype.currentText().strip()
        c.doc = self.doc.toPlainText()
        old_ops = {(o.name, o.stereotype): o for o in c.operations}
        ops = []
        for i in range(self.ops.rowCount()):
            st, name, params, result, export = (self._cell(self.ops, i, j) for j in range(5))
            if not name:
                continue
            o = old_ops.get((name, st)) or V.Operation(name, quid=model.quids.new())
            o.name, o.stereotype, o.params, o.result, o.export = name, st, V.split_params(params), result, export or \
                "Public"
            ops.append(o)
        c.operations = ops
        old_attrs = {a.name: a for a in c.attributes}
        attrs = []
        for i in range(self.attrs.rowCount()):
            name, type_, init, export = (self._cell(self.attrs, i, j) for j in range(4))
            if not name:
                continue
            a = old_attrs.get(name) or V.Attribute(name, quid=model.quids.new())
            a.type, a.initial, a.export = type_ or "Variant", init, export or "Private"
            attrs.append(a)
        c.attributes = attrs
        old_roles = {r.name: r for r in c.roles}
        roles, impl = [], []
        for i in range(self.rels.rowCount()):
            kind, name, sup = (self._cell(self.rels, i, j) for j in range(3))
            if kind.lower().startswith("real") and sup:
                impl.append(sup)
            elif name and sup:
                r = old_roles.get(name) or V.Role(name, sup, quid=model.quids.new())
                r.supplier = sup
                roles.append(r)
        c.roles = roles
        c.implements = impl
        model.dirty = True


# ---------------------------------------------------------------------------------------------------- wizards
class _Wizard(QDialog):
    """the frame of the wizards: a picture, the pages, Help | Cancel < Back Next > Finish"""
    KEYS = []
    TITLES = {}
    NAME = ""

    def __init__(self, parent, quiet=False):
        super().__init__(parent)
        self.quiet = quiet
        self.messages = []
        outer = QVBoxLayout(self)
        body = QHBoxLayout()
        self.picture = QLabel()
        self.picture.setFixedSize(120, 240)
        self.picture.setStyleSheet("background: #ccf2f6;")
        body.addWidget(self.picture, 0, Qt.AlignmentFlag.AlignTop)
        self.stack = QStackedWidget()
        body.addWidget(self.stack, 1)
        outer.addLayout(body, 1)
        line = QFrame()
        line.setFrameShape(QFrame.Shape.HLine)
        outer.addWidget(line)
        row = QHBoxLayout()
        b = QPushButton("&Help")
        row.addWidget(b)
        row.addStretch(1)
        self.b_cancel = QPushButton("&Cancel")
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

    def build(self, builders):
        for key in self.KEYS:
            w = QFrame()
            lay = QVBoxLayout(w)
            lay.setContentsMargins(8, 0, 0, 0)
            builders[key](lay)
            self.pages[key] = self.stack.addWidget(w)

    @staticmethod
    def text(lay, t):
        lab = QLabel(t)
        lab.setWordWrap(True)
        lay.addWidget(lab)
        return lab

    def message(self, text, info=False):
        self.messages.append(text)
        if not self.quiet:
            (QMessageBox.information if info else QMessageBox.warning)(self, self.NAME, text)

    def show_page(self, key):
        self.key = key
        self.stack.setCurrentIndex(self.pages[key])
        self.setWindowTitle(f"{self.NAME} - {self.TITLES[key]}")
        i = self.KEYS.index(key)
        self.b_back.setEnabled(i > 0)
        self.b_next.setEnabled(i < len(self.KEYS) - 1)
        self.b_finish.setEnabled(self.can_finish(key))
        (self.b_finish if i == len(self.KEYS) - 1 else self.b_next).setDefault(True)
        self.entered(key)

    def can_finish(self, key):
        return True

    def entered(self, key):
        pass

    def check(self, key):
        return True

    def step(self, d):
        if d > 0 and not self.check(self.key):
            return
        i = self.KEYS.index(self.key)
        self.show_page(self.KEYS[max(0, min(len(self.KEYS) - 1, i + d))])

    def finish(self):
        raise NotImplementedError


class SummaryDialog(QDialog):
    """"<wizard> - Summary": Summary and Log tabs"""

    def __init__(self, parent, title, head, summary, log):
        super().__init__(parent)
        self.setWindowTitle(title)
        lay = QVBoxLayout(self)
        lay.addWidget(QLabel(head))
        self.tabs = QTabWidget()
        self.summary = QPlainTextEdit("\n".join(summary))
        self.summary.setReadOnly(True)
        self.log = QPlainTextEdit("\n".join(log))
        self.log.setReadOnly(True)
        self.tabs.addTab(self.summary, "Summary")
        self.tabs.addTab(self.log, "Log")
        lay.addWidget(self.tabs, 1)
        row = QHBoxLayout()
        row.addStretch(1)
        b = QPushButton("&Close")
        b.clicked.connect(self.accept)
        row.addWidget(b)
        lay.addLayout(row)
        self.resize(560, 380)


class REWizard(_Wizard):
    """the Reverse Engineering Wizard (VB6 DEV-60 p60_re_w2 .. w10)"""
    NAME = "Reverse Engineering Wizard"
    KEYS = ["welcome", "items", "assign", "finish"]
    TITLES = {"welcome": "Welcome", "items": "Selection of Project Items", "assign": "Assignment of Project Items",
              "finish": "Finish"}

    def __init__(self, main, window, project, quiet=False):
        super().__init__(window, quiet)
        self.main, self.window, self.project = main, window, project
        self.summary_dialog = None
        self.assign = {}
        model = window.model
        for m in project.modules:
            c = model.cls(m.name)
            if c is not None and c.package != V.UNASSIGNED:
                self.assign[m.name] = c.package
        self.build({"welcome": self._welcome, "items": self._items, "assign": self._assign_page,
                    "finish": self._finish})
        self.resize(640, 440)
        S = getattr(main, "S", None)
        self.show_page("items" if S is not None and S.get("vmodeler_re_skip_intro", False) else "welcome")

    def _welcome(self, lay):
        self.text(lay, "Reverse engineering and code generation are important aspects of round-trip engineering. The "
                       "combination of these features makes it easy for you to keep a design model and the "
                       "corresponding source code consistent with each other.\n\nThe Reverse Engineering Wizard will "
                       "take you through the different steps needed to update a design model from changes in the "
                       "corresponding Visual Basic source code.\n\nWhen you are finished, the Reverse Engineering "
                       "Wizard creates new classes in the model for new project items and updates existing classes "
                       "with any changes made to their corresponding project items. All new classes are inserted into "
                       "the main three-tiered diagram and the main diagrams of the packages to which they belong. "
                       "Afterwards, you get a summary of the reverse engineering and a list of any problems that might "
                       "have occurred.")
        lay.addStretch(1)
        self.cb_skip = QCheckBox("Don't show this page in the future.")
        lay.addWidget(self.cb_skip)

    def _items(self, lay):
        self.text(lay, "Select those project items that should be reverse engineered into the model.")
        self.cb_save = QCheckBox("Save model and project before reverse engineering")
        self.cb_save.setChecked(True)
        lay.addWidget(self.cb_save)
        self.items_tree = QTreeWidget()
        self.items_tree.setHeaderHidden(True)
        root = QTreeWidgetItem([f"Project: {self.project.path or self.project.name}"])
        self.items_tree.addTopLevelItem(root)
        groups = {}
        for title, kinds in (("Class Modules", ("Class",)), ("Modules", ("Module",)),
                             ("Forms", ("Form",)), ("User Controls", ("UserControl",)),
                             ("User Documents", ("UserDocument",)), ("Property Pages", ("PropertyPage",))):
            ms = [m for m in self.project.modules if m.kind in kinds]
            if not ms:
                continue
            g = QTreeWidgetItem(root, [title])
            g.setFlags(g.flags() | Qt.ItemFlag.ItemIsUserCheckable | Qt.ItemFlag.ItemIsAutoTristate)
            g.setCheckState(0, Qt.CheckState.Checked)
            for m in ms:
                it = QTreeWidgetItem(g, [m.name])
                it.setFlags(it.flags() | Qt.ItemFlag.ItemIsUserCheckable)
                it.setCheckState(0, Qt.CheckState.Checked)
                it.setData(0, Qt.ItemDataRole.UserRole, m.name)
            groups[title] = g
        root.setExpanded(True)
        lay.addWidget(self.items_tree, 1)

    def chosen(self):
        out = []
        root = self.items_tree.topLevelItem(0)
        for i in range(root.childCount()):
            g = root.child(i)
            for j in range(g.childCount()):
                it = g.child(j)
                if it.checkState(0) == Qt.CheckState.Checked:
                    out.append(it.data(0, Qt.ItemDataRole.UserRole))
        # VB6's order: the forms, the modules, the classes ... as the project lists them
        return [m.name for m in self.project.modules if m.name in out]

    def set_item(self, name, on):
        root = self.items_tree.topLevelItem(0)
        for i in range(root.childCount()):
            g = root.child(i)
            for j in range(g.childCount()):
                if g.child(j).text(0).lower() == name.lower():
                    g.child(j).setCheckState(0, Qt.CheckState.Checked if on else Qt.CheckState.Unchecked)

    def _assign_page(self, lay):
        self.text(lay, "Assign each selected project item to a logical package in the model.")
        lay.addWidget(QLabel("Selected project items"))
        self.assign_table = QTableWidget(0, 3)
        self.assign_table.setHorizontalHeaderLabels(["Name", "Type", "Assigned To"])
        self.assign_table.verticalHeader().hide()
        self.assign_table.setSelectionBehavior(QAbstractItemView.SelectionBehavior.SelectRows)
        self.assign_table.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
        self.assign_table.horizontalHeader().setStretchLastSection(True)
        lay.addWidget(self.assign_table, 1)
        row = QHBoxLayout()
        col = QVBoxLayout()
        col.addWidget(QLabel("Logical packages"))
        self.packages = QTreeWidget()
        self.packages.setHeaderHidden(True)
        lv = QTreeWidgetItem(["Logical View"])
        self.packages.addTopLevelItem(lv)
        for p in V.TIERS:
            QTreeWidgetItem(lv, [p])
        lv.setExpanded(True)
        col.addWidget(self.packages)
        row.addLayout(col)
        b = QPushButton("Assign >")
        b.setToolTip("Assign the selected project item to the selected package (or drag it in VB6)")
        b.clicked.connect(self._assign_selected)
        row.addWidget(b, 0, Qt.AlignmentFlag.AlignVCenter)
        lay.addLayout(row)
        self.text(lay, "HINT: Assign a project item by selecting it and a package, then Assign >.")

    def _assign_selected(self):
        r = self.assign_table.currentRow()
        p = self.packages.currentItem()
        if r < 0 or p is None or p.parent() is None:
            return
        self.assign_to(self.assign_table.item(r, 0).text(), p.text(0))

    def assign_to(self, name, package):
        self.assign[name] = package
        self.entered("assign")

    def _finish(self, lay):
        self.text(lay, "The Reverse Engineering Wizard is now about to finish. The following project items will be "
                       "analyzed and used for updating the design model.\n\nPress the 'Finish' button to start the "
                       "design model update.")
        self.estimate = QPlainTextEdit()
        self.estimate.setReadOnly(True)
        lay.addWidget(self.estimate, 1)

    def entered(self, key):
        if key == "assign":
            names = self.chosen()
            self.assign_table.setRowCount(len(names))
            for i, n in enumerate(names):
                m = self.project.module(n)
                kind = V.module_stereotype(m) if m is not None else ""
                for j, v in enumerate((n, kind, self.assign.get(n, "Not assigned"))):
                    self.assign_table.setItem(i, j, QTableWidgetItem(v))
        elif key == "finish":
            tmp = V.Model()
            V.reverse(self.project, tmp, dict(self.assign), self.chosen())
            self.estimate.setPlainText("\n".join(V.estimate(tmp, self.chosen())))

    def check(self, key):
        if key == "welcome":
            S = getattr(self.main, "S", None)
            if S is not None and S.get("vmodeler_re_skip_intro", False) != self.cb_skip.isChecked():
                S["vmodeler_re_skip_intro"] = self.cb_skip.isChecked()
                S.save()
        if key == "items" and not self.chosen():
            self.message(NO_PROJECT)
            return False
        return True

    def finish(self):
        names = self.chosen()
        if not names:
            self.message(NO_PROJECT)
            return None
        w = self.window
        log = ["LinBASIC Studio Visual Modeler"]
        if self.cb_save.isChecked():
            if w.model.path:
                V.write_petal(w.model, w.model.path)
            else:
                log.append("Warning: Model not saved to file. No related document added to the Visual Basic project.")
            if hasattr(self.main, "save_project") and self.project.path and not self.project.untitled:
                try:
                    self.main.save_project()
                except Exception:               # noqa: BLE001 - saving is a courtesy here
                    pass
        else:
            self.main._sync_editors() if hasattr(self.main, "_sync_editors") else None
        model, rlog, summary = V.reverse(self.project, w.model, dict(self.assign), names)
        w.model = model
        w.refresh()
        self.accept()
        self.result_log, self.result_summary = log + rlog, summary
        self.summary_dialog = SummaryDialog(w, "Reverse Engineering - Summary",
                                            "The reverse engineering is completed.\n\n- Select the Summary tab to view "
                                            "a brief summary\n- Select the Log tab to view errors and warnings",
                                            summary, log + rlog)
        if not self.quiet:
            self.summary_dialog.exec()
        return model


class ClassWizard(_Wizard):
    """the Class Wizard (VB6 DEV-60 p60_cw1 .. cw19)"""
    NAME = "Class Wizard"
    KEYS = ["name", "doc", "tier", "inherit", "methods", "props", "summary"]
    TITLES = {"name": "Name of new class", "doc": "Documentation of class", "tier": "Service type of class",
              "inherit": "Inheritance of class", "methods": "Methods of class", "props": "Properties of class",
              "summary": "Summary of class"}

    def __init__(self, window, quiet=None):
        super().__init__(window, window.quiet if quiet is None else quiet)
        self.window = window
        self.made = None
        self.build({"name": self._name, "doc": self._doc, "tier": self._tier, "inherit": self._inherit,
                    "methods": self._methods, "props": self._props, "summary": self._summary})
        self.resize(620, 440)
        self.show_page("name")

    def show_page(self, key):
        super().show_page(key)
        if key != "name":
            self.setWindowTitle(f"{self.NAME} - {self.TITLES[key]} {self.name.text().strip()}")

    def _name(self, lay):
        self.text(lay, "The Class Wizard guides you in modeling a new class.\n\nEach object is defined by a class. The "
                       "class module specifies the properties and methods that each object in that class will have. "
                       "Modeling your classes allows you to design an architecture for your application that reflects "
                       "your business requirements.\n\nThe first step in modeling a class is to choose a name for the "
                       "class. The name should reflect a valid business object in your application. For example, if "
                       "you are modeling the properties and methods of a customer, then the class might be named "
                       "Customer.\n\nPlease choose a name for this class.")
        lay.addWidget(QLabel("Name of class"))
        self.name = QLineEdit()
        self.name.textChanged.connect(lambda: self.b_next.setEnabled(bool(self.name.text().strip())))
        lay.addWidget(self.name)
        lay.addStretch(1)

    def _doc(self, lay):
        self.text(lay, "Classes are described in terms of their responsibilities.\n\nThe responsibilities of a class "
                       "are a succinct description of the behavior that business objects of that class must provide. "
                       "This description will be generated as comments in Visual Basic.\n\nPlease document this class "
                       "in terms of its responsibilities.")
        self.doc = QPlainTextEdit()
        lay.addWidget(self.doc, 1)

    def _tier(self, lay):
        self.text(lay, "Classes are categorized into service types, which are modeled as logical sets of classes "
                       "called Packages.\n\nEvery class belongs to one of the fundamental service types: User Services, "
                       "Business Services, or Data Services. Classes can also belong to a logically related group of "
                       "classes called a package, which belongs to one of the three fundamental service types.")
        box = QGroupBox("Service types")
        bl = QVBoxLayout(box)
        self.tier_buttons = {}
        grp = QButtonGroup(self)
        for t in V.TIERS + ["Other"]:
            b = QRadioButton(t)
            grp.addButton(b)
            bl.addWidget(b)
            self.tier_buttons[t] = b
        self.tier_buttons["User Services"].setChecked(True)
        lay.addWidget(box)
        lay.addStretch(1)

    def _inherit(self, lay):
        self.text(lay, "Inheritance is designed to reuse the implementation and/or interface of another class. By "
                       "inheriting an interface, the new class agrees to respond when any property or method of the "
                       "inherited interface is invoked. Inheritance is modeled by a Generalization relation in UML.\n\n"
                       "Does this class inherit the implementation and/or interface of another class?")
        row = QHBoxLayout()
        self.inh_yes = QRadioButton("Yes")
        self.inh_no = QRadioButton("No")
        self.inh_no.setChecked(True)
        grp = QButtonGroup(self)
        grp.addButton(self.inh_yes)
        grp.addButton(self.inh_no)
        row.addWidget(self.inh_yes)
        row.addWidget(self.inh_no)
        row.addStretch(1)
        lay.addLayout(row)
        row = QHBoxLayout()
        self.available = QListWidget()
        self.inherited = QListWidget()
        for c in self.window.model.classes:
            self.available.addItem(c.name)
        row.addWidget(self.available)
        col = QVBoxLayout()
        b = QPushButton("Add >")
        b.clicked.connect(lambda: self.inherit(self.available.currentItem().text())
                          if self.available.currentItem() else None)
        col.addWidget(b)
        b = QPushButton("< Remove")
        b.clicked.connect(lambda: self.inherited.takeItem(self.inherited.currentRow()))
        col.addWidget(b)
        col.addStretch(1)
        row.addLayout(col)
        row.addWidget(self.inherited)
        lay.addLayout(row, 1)

    def inherit(self, name):
        if name and name not in [self.inherited.item(i).text() for i in range(self.inherited.count())]:
            self.inherited.addItem(name)
            self.inh_yes.setChecked(True)

    def _methods(self, lay):
        self.text(lay, "Methods (also called operations) define the behavior of a class. A method has a name, a set of "
                       "arguments, and optionally a return type. Please provide the methods for this class.")
        self.methods = QTableWidget(0, 4)
        self.methods.setHorizontalHeaderLabels(["Name", "Arguments", "Return type", "Documentation"])
        self.methods.verticalHeader().hide()
        self.methods.horizontalHeader().setStretchLastSection(True)
        lay.addWidget(self.methods, 1)
        b = QPushButton("Insert")
        b.clicked.connect(lambda: self.add_method("NewMethod"))
        lay.addWidget(b, 0, Qt.AlignmentFlag.AlignLeft)
        self.text(lay, "HINT: Arguments as in Visual Basic: Percent As Integer, ByVal Name As String")

    def add_method(self, name, args="", result="Variant", doc=""):
        r = self.methods.rowCount()
        self.methods.insertRow(r)
        for j, v in enumerate((name, args, result, doc)):
            self.methods.setItem(r, j, QTableWidgetItem(v))
        return r

    def _props(self, lay):
        self.text(lay, "A property is a data value held by the objects in a class. Examples for a Customer class "
                       "include Name and Address. Properties have a name, a type, and optionally an initial value. "
                       "Properties are also known as attributes.\n\nPlease provide the properties of this class.")
        self.props = QTableWidget(0, 4)
        self.props.setHorizontalHeaderLabels(["Name", "Type", "Initial", "Documentation"])
        self.props.verticalHeader().hide()
        self.props.horizontalHeader().setStretchLastSection(True)
        lay.addWidget(self.props, 1)
        b = QPushButton("Insert")
        b.clicked.connect(lambda: self.add_property("NewProperty"))
        lay.addWidget(b, 0, Qt.AlignmentFlag.AlignLeft)

    def add_property(self, name, type_="Variant", initial="", doc=""):
        r = self.props.rowCount()
        self.props.insertRow(r)
        for j, v in enumerate((name, type_, initial, doc)):
            self.props.setItem(r, j, QTableWidgetItem(v))
        return r

    def _summary(self, lay):
        self.text(lay, "You have finished specifying a new class.\n\nTo add this class to your model, please press the "
                       "Finish button.")
        lay.addWidget(QLabel("The following will be generated in the current model:"))
        self.summary = QPlainTextEdit()
        self.summary.setReadOnly(True)
        lay.addWidget(self.summary, 1)

    def tier(self):
        return next((t for t, b in self.tier_buttons.items() if b.isChecked()), "User Services")

    def entered(self, key):
        if key == "name":
            self.b_next.setEnabled(bool(self.name.text().strip()))
        if key == "summary":
            t = self.tier()
            lines = [f"Name of the created class: {self.name.text().strip()}", "", "----------", "Class description:", "",
                     self.doc.toPlainText(), "", "----------", f"Package of the class: {t}"]
            if self.inh_yes.isChecked() and self.inherited.count():
                lines += ["", "----------", "Inherited classes:"] + \
                    [self.inherited.item(i).text() for i in range(self.inherited.count())]
            self.summary.setPlainText("\n".join(lines))

    def can_finish(self, key):
        return key != "name" or bool(self.name.text().strip())

    def check(self, key):
        if key == "name":
            n = self.name.text().strip()
            if not n or not n.replace("_", "a").isalnum() or n[0].isdigit():
                self.message("NOTE: You must enter a valid class name!")
                return False
            if self.window.model.cls(n) is not None:
                self.message(f"A class named '{n}' already exists.")
                return False
        return True

    def finish(self):
        if not self.check("name"):
            return None
        model = self.window.model
        t = self.tier()
        c = V.ModelClass(self.name.text().strip(), "", V.UNASSIGNED if t == "Other" else t, model.quids.new(),
                         self.doc.toPlainText().strip())
        if self.inh_yes.isChecked():
            c.implements = [self.inherited.item(i).text() for i in range(self.inherited.count())]
        for i in range(self.methods.rowCount()):
            cell = lambda j: (self.methods.item(i, j).text().strip() if self.methods.item(i, j) else "")
            if cell(0):
                res = cell(2)
                c.operations.append(V.Operation(cell(0), V.split_params(cell(1)), "" if res in ("", "(none)") else res,
                                                "", "Public", model.quids.new(), cell(3)))
        for i in range(self.props.rowCount()):
            cell = lambda j: (self.props.item(i, j).text().strip() if self.props.item(i, j) else "")
            if cell(0):
                c.attributes.append(V.Attribute(cell(0), cell(1) or "Variant", "Public", model.quids.new(), cell(3),
                                                cell(2)))
        c._new = True
        model.add_class(c)
        self.made = c
        self.accept()
        self.window.refresh()
        return c


class CodeGenWizard(_Wizard):
    """the Code Generation Wizard (VB6 DEV-60 p60_cg2 .. cg8)"""
    NAME = "Code Generation Wizard"
    KEYS = ["welcome", "select", "preview", "options", "finish"]
    TITLES = {"welcome": "Welcome", "select": "Select Classes", "preview": "Preview Classes",
              "options": "General Options", "finish": "Finish"}

    def __init__(self, window, quiet=None):
        super().__init__(window, window.quiet if quiet is None else quiet)
        self.window = window
        self.main = window.main
        self.summary_dialog = None
        self.build({"welcome": self._welcome, "select": self._select, "preview": self._preview,
                    "options": self._options, "finish": self._finish})
        for c in window.diagram.selected_classes():
            self.selected.addItem(c.name)
        self.resize(640, 440)
        S = getattr(self.main, "S", None)
        self.show_page("select" if S is not None and S.get("vmodeler_cg_skip_intro", False) else "welcome")

    def _welcome(self, lay):
        self.text(lay, "Reengineering and code generation are important aspects of round-trip engineering. The "
                       "combination of these features makes it easy for you to keep a design model and the "
                       "corresponding source code consistent with each other. This wizard takes you through the "
                       "process of generating code from your design model directly into the corresponding Visual Basic "
                       "project. These are the steps:\n\n - Select the classes from which you want to generate code.\n"
                       " - For each class, preview the code to be generated and define implementation details "
                       "regarding its properties, relationships, and methods.\n - Choose whether or not to insert debug "
                       "code, comments, error handling code, etc.\n\nWhen you are finished, the Code Generation Wizard "
                       "updates or creates the code corresponding to the selected design classes. Afterwards, you get a "
                       "summary of the effects of the code generation and a list of any problems.")
        lay.addStretch(1)
        self.cb_skip = QCheckBox("Don't show this page in the future.")
        lay.addWidget(self.cb_skip)

    def _select(self, lay):
        self.text(lay, "Select the classes in the model for which you want to generate code.\n\nThe Selected classes "
                       "list shows the classes you selected in the browser or on the current diagram. You may use the "
                       "buttons to edit the list, either by removing selected classes or adding other classes from the "
                       "model. The All>> button will update your full project.")
        row = QHBoxLayout()
        self.in_model = QListWidget()
        for c in self.window.model.classes:
            self.in_model.addItem(c.name)
        row.addWidget(self.in_model)
        col = QVBoxLayout()
        for text, slot in (("Add >", self.add_one), ("All >>", self.add_all), ("< Remove", self.remove_one),
                           ("<< All", self.remove_all)):
            b = QPushButton(text)
            b.clicked.connect(lambda _=False, s=slot: s())
            col.addWidget(b)
        col.addStretch(1)
        row.addLayout(col)
        self.selected = QListWidget()
        row.addWidget(self.selected)
        lay.addLayout(row, 1)
        self.text(lay, "HINT: Select at least one class to move next.")

    def names(self):
        return [self.selected.item(i).text() for i in range(self.selected.count())]

    def add_one(self, name=None):
        if name is None:
            it = self.in_model.currentItem()
            name = it.text() if it else None
        if name and name not in self.names():
            self.selected.addItem(name)

    def add_all(self):
        """All>>: every class of the model, in VB6's order (the classes, then the modules)"""
        self.selected.clear()
        model = self.window.model
        classes = [c for c in model.classes if c.stereotype not in ("Form", "MDI Form", "Module")]
        mods = [c for c in model.classes if c.stereotype == "Module"]
        for c in classes + mods:
            self.selected.addItem(c.name)

    def remove_one(self):
        r = self.selected.currentRow()
        if r >= 0:
            self.selected.takeItem(r)

    def remove_all(self):
        self.selected.clear()

    def _preview(self, lay):
        self.text(lay, "Preview the code to be generated for each class by selecting the class and clicking the "
                       "Preview button.")
        self.preview_list = QTableWidget(0, 2)
        self.preview_list.setHorizontalHeaderLabels(["Name", "Components"])
        self.preview_list.verticalHeader().hide()
        self.preview_list.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
        lay.addWidget(self.preview_list, 1)
        b = QPushButton("Preview...")
        b.clicked.connect(self.preview)
        lay.addWidget(b, 0, Qt.AlignmentFlag.AlignRight)

    def preview(self, name=None):
        if name is None:
            r = self.preview_list.currentRow()
            if r < 0:
                return None
            name = self.preview_list.item(r, 0).text()
        text = "\n".join(preview_code(self.main, self.window.model, name, self.options()))
        if self.quiet:
            return text
        d = QDialog(self)
        d.setWindowTitle(f"Preview of {name}")
        lay = QVBoxLayout(d)
        e = QPlainTextEdit(text)
        e.setReadOnly(True)
        e.setFont(QFont("Monospace"))
        lay.addWidget(e)
        d.resize(600, 500)
        d.exec()
        return text

    def _options(self, lay):
        self.text(lay, "On this page you select general code generation options.\n\nThe Include... options allow you to "
                       "include predefined code structures in classes and methods that are generated for the first "
                       "time. The Generate new collection classes option allows you to create the collection classes "
                       "that are referred to on the Class Options pages. Also, on this page you can choose to save the "
                       "current model and project before generating code.")
        S = getattr(self.main, "S", None)
        o = list(S.get("vmodeler_cg_options", [True] * 5)) if S is not None else [True] * 5
        self.cb_save = QCheckBox("Save model and project before generating code")
        lay.addWidget(self.cb_save)
        box = QGroupBox("Code Generation Options")
        bl = QVBoxLayout(box)
        self.cb_debug = QCheckBox("Include debug code")
        self.cb_err = QCheckBox("Include Err.Raise in all generated methods")
        self.cb_comments = QCheckBox("Include comments")
        self.cb_collections = QCheckBox("Generate new collection classes")
        for c, v in zip((self.cb_save, self.cb_debug, self.cb_err, self.cb_comments, self.cb_collections), o):
            c.setChecked(bool(v))
        for c in (self.cb_debug, self.cb_err, self.cb_comments, self.cb_collections):
            bl.addWidget(c)
        lay.addWidget(box)
        lay.addStretch(1)

    def options(self):
        return V.GenOptions(self.cb_debug.isChecked(), self.cb_err.isChecked(), self.cb_comments.isChecked(),
                            self.cb_collections.isChecked(), self.cb_save.isChecked())

    def _finish(self, lay):
        self.text(lay, "The Code Generation Wizard is about to finish.\n\nVerify that you intend to update the "
                       "components named in the list below.\n\nThe time to complete the code generation process "
                       "depends on the size and complexity of your code and your hardware configuration.")
        lay.addWidget(QLabel("The following will be generated in the current Visual Basic project:"))
        self.finish_text = QPlainTextEdit()
        self.finish_text.setReadOnly(True)
        lay.addWidget(self.finish_text, 1)

    def entered(self, key):
        if key == "preview":
            names = self.names()
            self.preview_list.setRowCount(len(names))
            comp = (self.window.model.component or {}).get("name", "")
            for i, n in enumerate(names):
                c = self.window.model.cls(n)
                self.preview_list.setItem(i, 0, QTableWidgetItem(n))
                self.preview_list.setItem(i, 1, QTableWidgetItem((c.component if c else "") or comp))
        elif key == "finish":
            q = getattr(self.main, "project", None)
            lines = [f"Project {q.name if q else ''}"]
            for n in self.names():
                c = self.window.model.cls(n)
                lines.append(f"            ({c.stereotype or 'Class Module'}) {n}")
            self.finish_text.setPlainText("\n".join(lines))

    def check(self, key):
        if key == "welcome":
            S = getattr(self.main, "S", None)
            if S is not None and S.get("vmodeler_cg_skip_intro", False) != self.cb_skip.isChecked():
                S["vmodeler_cg_skip_intro"] = self.cb_skip.isChecked()
                S.save()
        if key == "select" and not self.names():
            self.message("Select at least one class to move next.")
            return False
        if key == "options":
            S = getattr(self.main, "S", None)
            if S is not None:
                S["vmodeler_cg_options"] = [c.isChecked() for c in (self.cb_save, self.cb_debug, self.cb_err,
                                                                    self.cb_comments, self.cb_collections)]
                S.save()
        return True

    def can_finish(self, key):
        return key not in ("welcome",) and bool(self.names())

    def finish(self):
        names = self.names()
        if not names:
            self.message("Select at least one class to move next.")
            return None
        opts = self.options()
        res = generate_into_project(self.main, self.window, names, opts)
        if res is None:
            return None
        summary, log = res
        self.accept()
        self.window.refresh()
        self.summary_dialog = SummaryDialog(self.window, "Code Generation - Summary",
                                            "The code generation is completed.\n\n- Select the Summary tab to view a "
                                            "brief summary\n- Select the Log tab to view errors and warnings",
                                            summary, log)
        if not self.quiet:
            self.summary_dialog.exec()
        return res


# ---------------------------------------------------------------------------------------------------- generation
def _set_code(main, m, text):
    sw = getattr(main, "code_windows", {}).get(m)
    cw = sw.widget() if sw is not None else None
    if cw is not None and hasattr(main, "_set_code_text"):
        main._set_code_text(cw, text)
        m.set_code(cw.text())
    else:
        m.editor_text = None
        m.sf.code = text.split("\n")
    m.dirty = True


def _ensure_ext_key(m, quid):
    if V.module_ext_key(m):
        return
    m.sf.attributes.append(("VB_Ext_KEY", f'"RVB_UniqueId" ,"{quid}"', V.ext_key_line(quid)))
    m.dirty = True


def _add_template(main, project, name, text, log, summary):
    if project.module(name) is not None:
        return
    m = project.add_module("Module", name)
    _set_code(main, m, "\n".join(ln for ln in text.rstrip("\n").split("\n") if not ln.startswith("Attribute VB_Name")))
    log.append(f"Adding {name}.bas from \\Templates.")
    summary.append(f"Module '{name}' added.")


def preview_code(main, model, name, opts):
    """the code the generation would write for a class (Preview...)"""
    import copy
    c = copy.deepcopy(model.cls(name))
    mq = copy.deepcopy(model)
    project = getattr(main, "project", None)
    m = project.module(name) if project is not None else None
    if m is None:
        c._new = True
        return V.new_class_code(mq, c, opts)
    if hasattr(main, "_sync_editors"):
        main._sync_editors()
    return V.update_code(mq, c, m.code_text().split("\n"), m.kind, opts)


def generate_into_project(main, window, names, opts):
    """the classes of the model into the project (VB6's Code Generation Wizard): (summary lines, log lines)"""
    project = getattr(main, "project", None)
    model = window.model
    if project is None:
        window.message("There is no Visual Basic project to generate the code into.")
        return None
    if hasattr(main, "_sync_editors"):
        main._sync_editors()
    log = ["LinBASIC Studio Visual Modeler.", "Generating for LinBASIC Studio",
           f"Generating component '{(model.component or {}).get('name', project.name)}' to project '{project.name}'."]
    summary = ["The following components were generated:"]
    if model.component is None:
        model.component = {"name": project.name, "type": "DLL" if project.ptype in ("OleDll", "Control") else "EXE",
                           "quid": model.quids.new(), "file": os.path.basename(project.path or project.name + ".vbp")}
    if opts.save and model.path is None and project.path and not window.quiet:
        window.save_as(os.path.join(os.path.dirname(project.path), project.name + ".mdl")) \
            if window.ask(f"Save the model as {project.name}.mdl next to the project?") == "yes" else None
    if model.path and project.path:
        rel = os.path.relpath(model.path, os.path.dirname(project.path))
        if not any(k.strip() == "RelatedDoc" and v and v.strip().lower() == rel.lower()
                   for k, v in project.vbp.entries):
            last = max((i for i, (k, v) in enumerate(project.vbp.entries)
                        if v is not None and k.strip() in ("Reference", "Object", "Form", "Module", "Class",
                                                           "UserControl", "PropertyPage", "UserDocument", "Designer")),
                       default=-1)
            project.vbp.entries.insert(last + 1, ["RelatedDoc", rel])
            project.dirty = True
    if opts.err:
        _add_template(main, project, "modErrorHandling", V.TEMPLATE_ERRORS, log, summary)
    if opts.debug:
        _add_template(main, project, "modClassIDGenerator", V.TEMPLATE_CLASSID, log, summary)
    for n in names:
        c = model.cls(n)
        if c is None:
            continue
        log.append(f"Generating {n}")
        kind_word = {"Class Module": "Class Module", "Module": "Module", "Form": "Form"}.get(c.stereotype or
                                                                                          "Class Module", c.stereotype)
        m = project.module(n)
        if m is None:
            kind = V.STEREO_KIND.get(c.stereotype or "Class Module", "Class")
            if kind not in ("Class", "Module", "Form", "UserControl", "PropertyPage", "UserDocument"):
                kind = "Class"
            c.stereotype = c.stereotype or "Class Module"
            m = project.add_module(kind, n)
            c._new = True
            text = V.new_class_code(model, c, opts)
            _set_code(main, m, "\n".join(text))
            _ensure_ext_key(m, c.quid)
            c.component = project.name
            c.file = m.rel
            summary.append(f"{kind_word} '{n}' ({project.name}) added")
        else:
            text = V.update_code(model, c, m.code_text().split("\n"), m.kind, opts)
            _set_code(main, m, "\n".join(text))
            _ensure_ext_key(m, c.quid)
            c.component = c.component or project.name
            summary.append(f"{kind_word} '{n}' ({project.name}) updated")
    # the forms of the component: VB6 writes their quids too (VB_Ext_KEY, '##ModelId) though All>> does not list them
    for c in model.classes:
        if c.name in names or c.stereotype not in ("Form", "MDI Form"):
            continue
        m = project.module(c.name)
        if m is not None:
            _set_code(main, m, "\n".join(V.update_code(model, c, m.code_text().split("\n"), m.kind, opts)))
            _ensure_ext_key(m, c.quid)
    project.dirty = True
    model.dirty = True
    if model.path:
        V.write_petal(model, model.path)
    if hasattr(main, "fill_tree"):
        main.fill_tree()
    if hasattr(main, "update_title"):
        main.update_title()
    return summary, log


# ---------------------------------------------------------------------------------------------------- entry points
def windows(main):
    if not hasattr(main, "_vmodeler_windows"):
        main._vmodeler_windows = []
    return main._vmodeler_windows


def open_window(main, model=None, path=None, quiet=False):
    w = ModelerWindow(main, model, quiet)
    if path:
        w.open_path(path)
    windows(main).append(w)
    if not quiet:
        w.show()
        w.raise_()
    return w


def connected(main):
    """the Visual Modeler Add-In (the API) is loaded"""
    return bool(getattr(main, "vmodeler_loaded", False))


def reverse_engineering_wizard(main, window=None, quiet=False, choice=None):
    """Add-Ins > Visual Modeler > Reverse Engineering Wizard...: the Selection of Model, then the wizard"""
    if not connected(main):
        _say(main, NO_CONNECTION, quiet)
        return None
    project = getattr(main, "project", None)
    if project is None:
        _say(main, NO_PROJECT, quiet)
        return None
    if window is None:
        if choice is None and not quiet:
            choice = SelectModel(main).choose()
        if choice is None and quiet:
            choice = "new"
        if choice is None:
            return None
        if choice == "new":
            window = open_window(main, quiet=quiet)
        elif isinstance(choice, ModelerWindow):
            window = choice
        else:
            window = open_window(main, path=choice, quiet=quiet)
    wz = REWizard(main, window, project, quiet)
    main._last_re_wizard = wz
    if not quiet:
        window.show()
        wz.exec()
    return wz


def related_model(project):
    """the model of a project: its RelatedDoc .mdl"""
    if project is None or not project.path:
        return None
    folder = os.path.dirname(project.path)
    for v in project.vbp.get_all("RelatedDoc"):
        p = os.path.join(folder, v.strip().strip('"').replace("\\", "/"))
        if p.lower().endswith(".mdl") and os.path.isfile(p):
            return p
    return None


def browse_class_diagram(main, quiet=False):
    """Add-Ins > Visual Modeler > Browse Class Diagram: the model of the project with the selected component"""
    if not connected(main):
        _say(main, NO_CONNECTION, quiet)
        return None
    project = getattr(main, "project", None)
    path = related_model(project)
    win = next((w for w in windows(main) if w.model.path and path and os.path.samefile(w.model.path, path)), None)
    if win is None:
        win = open_window(main, path=path, quiet=quiet) if path else (windows(main)[0] if windows(main) else
                                                                    open_window(main, quiet=quiet))
    m = main.selected_module() if hasattr(main, "selected_module") else None
    if m is not None and m.name in win.diagram.items:
        win.diagram.scene_.clearSelection()
        win.diagram.items[m.name].setSelected(True)
        win.diagram.centerOn(win.diagram.items[m.name])
    if not quiet:
        win.show()
        win.raise_()
    return win


def about(parent):
    QMessageBox.about(parent, "About Visual Modeler AddIn",
                      "Visual Modeler AddIn\n\nLinBASIC Studio's own Visual Modeler: UML class diagrams of the "
                      "project, reverse engineering and code generation as VB6's Visual Modeler 2.0 writes it, the "
                      ".mdl model files.")


def _say(main, text, quiet):
    if hasattr(main, "_addin_messages"):
        main._addin_messages.append(text)
    else:
        main._addin_messages = [text]
    if not quiet:
        QMessageBox.warning(main, TITLE, text)


class SelectModel(QDialog):
    """Reverse Engineering Wizard - Selection of Model: the open models, New..., Browse..."""

    def __init__(self, main):
        super().__init__(main)
        self.main = main
        self.result_choice = None
        self.setWindowTitle("Reverse Engineering Wizard - Selection of Model")
        lay = QHBoxLayout(self)
        left = QVBoxLayout()
        left.addWidget(QLabel("Select a model to reverse engineer into."))
        self.list = QListWidget()
        for w in windows(main):
            it = QListWidgetItem(w.model.path or "(Untitled)")
            it.setData(Qt.ItemDataRole.UserRole, w)
            self.list.addItem(it)
        self.list.setCurrentRow(0)
        left.addWidget(self.list, 1)
        lay.addLayout(left, 1)
        col = QVBoxLayout()
        buttons = ([("OK", self._ok)] if self.list.count() else []) + [("Cancel", self.reject),
                                                                       ("Browse...", self._browse), ("New...", self._new)]
        for text, slot in buttons:
            b = QPushButton(text)
            b.clicked.connect(slot)
            col.addWidget(b)
        col.addStretch(1)
        lay.addLayout(col)
        self.resize(420, 220)

    def _ok(self):
        it = self.list.currentItem()
        if it is not None:
            self.result_choice = it.data(Qt.ItemDataRole.UserRole)
            self.accept()

    def _new(self):
        self.result_choice = "new"
        self.accept()

    def _browse(self):
        p, _ = QFileDialog.getOpenFileName(self, "Open", "", "Models (*.mdl)")
        if p:
            self.result_choice = p
            self.accept()

    def choose(self):
        return self.result_choice if self.exec() else None
