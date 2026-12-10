"""The Database Diagrams of the Visual Database Tools (phase 32, VB6 oracle VB-TESTS/DEV-32 dg32 / dm32 / pp32):
the tables dragged from the Data View, their columns (Column Names, Keys, Name Only, Column Properties, Custom), the
relationships (a row selector dragged onto a column of another table: Create Relationship; a key at the primary key
table, infinity at the other), the menus of a table, a relationship and the diagram, Properties (Tables,
Relationships, Indexes/Keys), Save (the tables it changed, then the diagram), Save Change Script.

A diagram is kept in the database in a table of LinBASIC Studio, lb_diagrams (name, definition: a JSON text): in every
database. The diagrams VB6 saved in SQL Server (dtproperties: a Forms 2.0 form of the MSDDS control) are read - their
tables and where they are - and saved again as ours (the decision of 32a, notes/phase-32.md)."""
import json
import struct

from PyQt6.QtCore import Qt, QRectF, QPointF
from PyQt6.QtGui import QBrush, QColor, QFont, QPainter, QPainterPath, QPen
from PyQt6.QtWidgets import (QWidget, QVBoxLayout, QGraphicsView, QGraphicsScene, QGraphicsRectItem, QGraphicsPathItem,
                             QGraphicsProxyWidget, QGraphicsSimpleTextItem, QGraphicsItem, QMenu, QFontDialog)

from . import dbschema as S
from . import vdtdialogs as V
from .querydesign import TABLE_MIME, Annotation, ZOOMS, TABLE_VIEWS
from .tabledesign import ColumnGrid, VIEW_COLUMNS, KEYS, HEADERS

DIAGRAM_TABLE = "lb_diagrams"
DTG_GUID = "{EA3E6268-D998-11CE-9454-00AA00A3F36E}"
BOX_W, TITLE_H, ROW_H = 150, 20, 16
HIMETRIC = 96 / 2540


# ---------------------------------------------------------------- where the diagrams are kept
def diagram_table_sql(dialect):
    t = {"mssql": "nvarchar(128) NOT NULL, definition ntext NULL", "jet": "TEXT(128) NOT NULL, definition MEMO",
         "sqlite": "TEXT NOT NULL, definition TEXT", "mysql": "varchar(128) NOT NULL, definition longtext NULL",
         "pg": "varchar(128) NOT NULL, definition text NULL"}[dialect]
    return f"CREATE TABLE {DIAGRAM_TABLE} (name {t}, CONSTRAINT PK_{DIAGRAM_TABLE} PRIMARY KEY (name))"


def list_diagrams(conn):
    """the names of the diagrams: ours and (SQL Server) VB6's"""
    names = []
    try:
        names = [S._v(r[0]) for r in conn.run(f"SELECT name FROM {DIAGRAM_TABLE} ORDER BY name")]
    except Exception:                           # noqa: BLE001 - (no diagram saved yet)
        pass
    if conn.dialect == "mssql":
        try:
            for r in conn.run("SELECT value FROM dtproperties WHERE property = 'DtgSchemaNAME' ORDER BY value"):
                if S._v(r[0]).lower() not in {n.lower() for n in names}:
                    names.append(S._v(r[0]))
        except Exception:                       # noqa: BLE001
            pass
    return sorted(names, key=str.lower)


def load_diagram(conn, name):
    """the definition of a diagram (a dict), None when there is none"""
    try:
        rows = conn.run(f"SELECT definition FROM {DIAGRAM_TABLE} WHERE name = {S.sql_str(name)}")
        if rows and rows[0][0]:
            return json.loads(S._v(rows[0][0]))
    except Exception:                           # noqa: BLE001
        pass
    if conn.dialect == "mssql":
        return load_vb6_diagram(conn, name)
    return None


def save_diagram(conn, name, data):
    text = json.dumps(data, separators=(",", ":"))
    try:
        conn.run(f"SELECT name FROM {DIAGRAM_TABLE} WHERE 1 = 0")
    except Exception:                           # noqa: BLE001
        conn.execute(diagram_table_sql(conn.dialect))
    conn.execute(f"DELETE FROM {DIAGRAM_TABLE} WHERE name = {S.sql_str(name)}")
    conn.execute(f"INSERT INTO {DIAGRAM_TABLE} (name, definition) VALUES ({S.sql_str(name)}, {S.sql_str(text)})")


def delete_diagram(conn, name):
    try:
        conn.execute(f"DELETE FROM {DIAGRAM_TABLE} WHERE name = {S.sql_str(name)}")
    except Exception:                           # noqa: BLE001
        pass
    if conn.dialect == "mssql":                 # (one of VB6: its rows of dtproperties)
        try:
            conn.execute("DELETE FROM dtproperties WHERE objectid IN (SELECT objectid FROM dtproperties WHERE "
                         f"property = 'DtgSchemaNAME' AND value = {S.sql_str(name)})")
        except Exception:                       # noqa: BLE001
            pass


# ---------------------------------------------------------------- a diagram of VB6 (dtproperties)
def cfb_streams(data):
    """the streams of a compound file (OLE2): {name: bytes}"""
    sec = 1 << struct.unpack_from("<H", data, 30)[0]
    mini = 1 << struct.unpack_from("<H", data, 32)[0]
    nfat, dir0, _x, cutoff, minifat0, nminifat, _d0, _nd = struct.unpack_from("<IIIIIIII", data, 44)
    difat = list(struct.unpack_from("<109I", data, 76))
    sector = lambda n: data[(n + 1) * sec:(n + 2) * sec]
    fat = []
    for n in difat[:nfat]:
        fat += struct.unpack("<%dI" % (sec // 4), sector(n))

    def chain(n):
        out = []
        while n < 0xFFFFFFF0 and len(out) <= len(fat):
            out.append(n)
            n = fat[n]
        return out
    dirs = b"".join(sector(n) for n in chain(dir0))
    ents = []
    for i in range(len(dirs) // 128):
        e = dirs[i * 128:(i + 1) * 128]
        nl = struct.unpack_from("<H", e, 64)[0]
        ents.append((e[:max(nl - 2, 0)].decode("utf-16le", "replace"), e[66], *struct.unpack_from("<II", e, 116)))
    root = ents[0]
    ministream = b"".join(sector(n) for n in chain(root[2]))
    minifat = []
    if nminifat:
        for n in chain(minifat0):
            minifat += struct.unpack("<%dI" % (sec // 4), sector(n))
    out = {}
    for name, typ, start, size in ents[1:]:
        if typ != 2:
            continue
        if size < cutoff:
            b, n = b"", start
            while n < 0xFFFFFFF0 and len(b) < size:
                b += ministream[n * mini:(n + 1) * mini]
                n = minifat[n]
        else:
            b = b"".join(sector(n) for n in chain(start))
        out[name] = b[:size]
    return out


def dsref_tables(b):
    """the tables of a DSREF (DSREF-SCHEMA-CONTENTS): [(table, owner)]"""
    out = []
    i = 0
    while True:
        i = b.find(b"\x00\x02", i)
        if i < 0 or i + 8 > len(b):
            break
        n = struct.unpack_from("<I", b, i + 4)[0] if i + 8 <= len(b) else 0
        # 00 02 <2 bytes> <len of the name in bytes, with its 0> <the name> <len> <the owner>
        if 2 < n < 512 and i + 8 + n <= len(b) and b[i + 8 + n - 2:i + 8 + n] == b"\x00\x00":
            name = b[i + 8:i + 8 + n - 2].decode("utf-16le", "replace")
            j = i + 8 + n
            m = struct.unpack_from("<I", b, j)[0] if j + 4 <= len(b) else 0
            owner = b[j + 4:j + 4 + m - 2].decode("utf-16le", "replace") if 2 < m < 512 else ""
            if name.isprintable():
                out.append((name, owner))
                i = j + 4 + max(m, 0)
                continue
        i += 2
    return out


def f_sites(f):
    """the SchGridN sites of the f stream of the form: {N: (x, y) in HIMETRIC}"""
    out = {}
    i = 0
    while True:
        i = f.find(b"SchGrid", i)
        if i < 0:
            break
        j = i + 7
        while j < len(f) and 48 <= f[j] <= 57:
            j += 1
        if j > i + 7:
            n = int(f[i + 7:j])
            k = i + ((j - i + 3) // 4) * 4      # (the name padded to 4 bytes)
            if k + 8 <= len(f):
                out[n] = struct.unpack_from("<ii", f, k)
        i = j
    return out


def vb6_diagram(blob):
    """a dict of ours from the DtgSchemaDATA of VB6"""
    st = cfb_streams(blob)
    tables = dsref_tables(st.get("DSREF-SCHEMA-CONTENTS", b""))
    sites = f_sites(st.get("f", b""))
    out = {"version": 1, "tables": [], "notes": [], "labels": False, "zoom": 100, "view": "Column Names", "vb6": True}
    for k, (name, owner) in enumerate(tables, 1):
        x, y = sites.get(k, (0, 0))
        out["tables"].append({"name": name, "owner": owner, "x": int(round(x * HIMETRIC)), "y": int(round(y * HIMETRIC))})
    return out


def load_vb6_diagram(conn, name):
    try:
        rows = conn.run("SELECT lvalue FROM dtproperties WHERE property = 'DtgSchemaDATA' AND objectid IN (SELECT "
                        f"objectid FROM dtproperties WHERE property = 'DtgSchemaNAME' AND value = {S.sql_str(name)})")
    except Exception:                           # noqa: BLE001
        return None
    if not rows or not isinstance(rows[0][0], (bytes, bytearray)):
        return None
    try:
        return vb6_diagram(bytes(rows[0][0]))
    except Exception:                           # noqa: BLE001 - (not a compound file)
        return None


# ---------------------------------------------------------------- the tables and relationships
class DbTableBox(QGraphicsRectItem):
    def __init__(self, diagram, table, x=0, y=0):
        super().__init__(0, 0, BOX_W, 60)
        self.diagram = diagram
        self.table = table
        self.view = None
        self.setFlags(QGraphicsItem.GraphicsItemFlag.ItemIsMovable | QGraphicsItem.GraphicsItemFlag.ItemIsSelectable |
                      QGraphicsItem.GraphicsItemFlag.ItemSendsGeometryChanges)
        self.grid = ColumnGrid(table, diagram.dialect, diagram, keys=["name"])
        self.grid.changed.connect(lambda: diagram.changed(self.table))
        self.grid.setHorizontalScrollBarPolicy(Qt.ScrollBarPolicy.ScrollBarAlwaysOff)
        self.grid.setVerticalScrollBarPolicy(Qt.ScrollBarPolicy.ScrollBarAlwaysOff)
        self.grid.setFrameShape(self.grid.Shape.NoFrame)
        self.proxy = QGraphicsProxyWidget(self)
        self.proxy.setWidget(self.grid)
        self.width = BOX_W
        self.setPos(x, y)
        self.set_view(diagram.table_view)

    def set_view(self, view):
        self.view = view
        if view == "Name Only":
            self.proxy.hide()
        else:
            self.proxy.show()
            keys = VIEW_COLUMNS["Custom"] if view == "Custom" and not self.diagram.custom_props else (
                self.diagram.custom_props if view == "Custom" else VIEW_COLUMNS.get(view, ["name"]))
            self.grid.extra = 1 if view in ("Column Properties", "Custom") else 0
            self.grid.set_keys(keys, only_keys=view == "Keys")
            self.grid.horizontalHeader().setVisible(view in ("Column Properties", "Custom"))
        self.relayout()

    def relayout(self):
        if self.view == "Name Only":
            self.setRect(0, 0, self.width, TITLE_H + 2)
        else:
            hh = self.grid.horizontalHeader().sizeHint().height() if self.grid.horizontalHeader().isVisible() else 0
            w = self.width
            if self.view in ("Column Properties", "Custom"):
                w = max(self.width, sum(self.grid.columnWidth(c) for c in range(self.grid.columnCount())) + 26)
            else:
                self.grid.setColumnWidth(0, w - 26)
            h = TITLE_H + hh + self.grid.verticalHeader().length() + 6
            self.setRect(0, 0, w, h)
            self.proxy.setGeometry(QRectF(2, TITLE_H + 1, w - 4, h - TITLE_H - 3))
        self.update()
        self.diagram.update_lines()

    def title(self):
        return self.table.name + (" *" if self.diagram.is_changed(self.table) else "")

    def paint(self, p, opt, w=None):
        r = self.rect()
        sel = self.isSelected()
        p.setPen(QPen(QColor("#808080"), 1))
        p.setBrush(QBrush(QColor("#ffffff")))
        p.drawRect(r)
        title = QRectF(1, 1, r.width() - 2, TITLE_H - 1)
        p.fillRect(title, QColor("#0a246a") if sel else QColor("#7a96df"))
        f = QFont(p.font())
        f.setBold(True)
        f.setPointSize(f.pointSize() + 2)
        p.setFont(f)
        p.setPen(QColor("#ffffff"))
        p.drawText(title.adjusted(4, 0, -2, 0), int(Qt.AlignmentFlag.AlignVCenter), self.title())

    def mousePressEvent(self, e):
        if e.button() == Qt.MouseButton.RightButton:
            self.diagram.scene.clearSelection()
            self.setSelected(True)
            self.diagram.table_menu(self, e.screenPos())
            return
        super().mousePressEvent(e)

    def itemChange(self, change, value):
        if change == QGraphicsItem.GraphicsItemChange.ItemPositionHasChanged:
            self.diagram.update_lines()
            self.diagram.moved = True
        return super().itemChange(change, value)

    def row_y(self, column):
        if self.view == "Name Only" or not self.proxy.isVisible():
            return self.scenePos().y() + TITLE_H / 2
        cols = self.grid.visible_columns()
        for i, c in enumerate(cols):
            if c.name.lower() == column.lower():
                hh = self.grid.horizontalHeader().sizeHint().height() if self.grid.horizontalHeader().isVisible() else 0
                return (self.scenePos().y() + TITLE_H + 1 + hh + self.grid.rowViewportPosition(i) +
                        self.grid.rowHeight(i) / 2)
        return self.scenePos().y() + TITLE_H / 2


class RelLine(QGraphicsPathItem):
    """a relationship: from the table of the foreign key (infinity) to the primary key table (a key)"""

    def __init__(self, diagram, owner, fk):
        super().__init__()
        self.diagram, self.owner, self.fk = diagram, owner, fk
        self.setPen(QPen(QColor("#000000"), 2))
        self.setFlags(QGraphicsItem.GraphicsItemFlag.ItemIsSelectable)
        self.setZValue(-1)
        self.label = QGraphicsSimpleTextItem(self)
        self.setToolTip(f"Relationship '{fk.name}' between '{fk.ref_table}' and '{owner.name}'")

    def relayout(self):
        d = self.diagram
        a, b = d.box(self.fk.ref_table), d.box(self.owner.name)
        if a is None or b is None:
            self.hide()
            return
        self.show()
        ar, br = a.sceneBoundingRect(), b.sceneBoundingRect()
        ay = a.row_y(self.fk.ref_columns[0]) if self.fk.ref_columns else ar.top() + TITLE_H / 2
        by = b.row_y(self.fk.columns[0]) if self.fk.columns else br.top() + TITLE_H / 2
        if ar.right() < br.left():
            p1, p2, s1, s2 = QPointF(ar.right(), ay), QPointF(br.left(), by), 1, -1
        elif br.right() < ar.left():
            p1, p2, s1, s2 = QPointF(ar.left(), ay), QPointF(br.right(), by), -1, 1
        else:
            p1, p2, s1, s2 = QPointF(ar.right(), ay), QPointF(br.right(), by), 1, 1
        path = QPainterPath(p1)
        q1, q2 = QPointF(p1.x() + 14 * s1, p1.y()), QPointF(p2.x() + 14 * s2, p2.y())
        path.lineTo(q1)
        path.lineTo(q2)
        path.lineTo(p2)
        # the key at the primary key table, infinity at the other (VB6)
        k = QPointF(p1.x() + 6 * s1, p1.y())
        path.addEllipse(k, 3, 3)
        inf = QPointF(p2.x() + 7 * s2, p2.y())
        path.addEllipse(QPointF(inf.x() - 3, inf.y()), 3, 2)
        path.addEllipse(QPointF(inf.x() + 3, inf.y()), 3, 2)
        self.setPath(path)
        if d.show_labels:
            self.label.setText(self.fk.name)
            self.label.setPos((q1 + q2) / 2 + QPointF(4, -16))
            self.label.show()
        else:
            self.label.hide()

    def mousePressEvent(self, e):
        if e.button() == Qt.MouseButton.RightButton:
            self.diagram.rel_menu(self, e.screenPos())
            return
        super().mousePressEvent(e)


class _View(QGraphicsView):
    def __init__(self, diagram):
        super().__init__()
        self.diagram = diagram
        self.setScene(QGraphicsScene(self))
        self.scene().setSceneRect(0, 0, 2400, 1600)
        self.setBackgroundBrush(QBrush(QColor("#ffffff")))
        self.setAcceptDrops(True)
        self.setDragMode(QGraphicsView.DragMode.RubberBandDrag)
        self.page_breaks = False

    def dragEnterEvent(self, e):
        if e.mimeData().hasFormat(TABLE_MIME):
            e.acceptProposedAction()
        else:
            super().dragEnterEvent(e)

    def dragMoveEvent(self, e):
        if e.mimeData().hasFormat(TABLE_MIME):
            e.acceptProposedAction()
        else:
            super().dragMoveEvent(e)

    def dropEvent(self, e):
        if e.mimeData().hasFormat(TABLE_MIME):
            name = bytes(e.mimeData().data(TABLE_MIME)).decode("utf-8")
            pos = self.mapToScene(e.position().toPoint())
            self.diagram.add_table(name, int(pos.x()), int(pos.y()))
            e.acceptProposedAction()
        else:
            super().dropEvent(e)

    def contextMenuEvent(self, e):
        if self.itemAt(e.pos()) is not None:
            return super().contextMenuEvent(e)
        self.diagram.diagram_menu(e.globalPos())

    def drawForeground(self, p, rect):
        if not self.page_breaks:
            return
        p.setPen(QPen(QColor("#a0a0a0"), 1, Qt.PenStyle.DashLine))
        pw, ph = 794, 1123
        x = pw
        while x < rect.right():
            if x > rect.left():
                p.drawLine(QPointF(x, rect.top()), QPointF(x, rect.bottom()))
            x += pw
        y = ph
        while y < rect.bottom():
            if y > rect.top():
                p.drawLine(QPointF(rect.left(), y), QPointF(rect.right(), y))
            y += ph


# ====================================================================== the diagram window
class DbDiagram(QWidget):
    relates = True                              # (the row selectors of its grids are dragged: a relationship)

    def __init__(self, main, conn, name=None, conn_label="", folder=None):
        super().__init__()
        import os
        self.main, self.conn, self.dialect = main, conn, conn.dialect
        self.name = name
        self.conn_label = conn_label
        self.folder = folder or os.getcwd()
        self.quiet = False
        self.auto_script = False
        self.table_view = "Column Names"
        self.custom_props = []
        self.show_labels = False
        self.zoom = 100
        self.boxes = []
        self.lines = []
        self.notes = []
        self.tables = {}                        # {name lower: Table} as the diagram has them
        self.orig = {}                          # {name lower: Table} as the database has them
        self.dropped = []                       # the tables deleted from the database (Delete Table from Database)
        self.moved = False
        self.dirty = False
        self.props = None
        v = QVBoxLayout(self)
        v.setContentsMargins(0, 0, 0, 0)
        self.diagram = _View(self)
        self.scene = self.diagram.scene()
        v.addWidget(self.diagram)
        if name is not None:
            self.load(name)
        self.dirty = False
        self.moved = False

    @property
    def title(self):
        return f"Database Diagram:{self.name}" if self.name else "New Database Diagram:"

    @property
    def vdt_name(self):
        return "Diagram"

    # ---------------------------------------------------------------- the tables
    def table(self, name):
        return self.tables.get((name or "").lower())

    def box(self, name):
        return next((b for b in self.boxes if b.table.name.lower() == (name or "").lower()), None)

    def columns_of(self, name):
        t = self.table(name)
        if t is None:
            try:
                t = self.conn.table(name)
            except Exception:                   # noqa: BLE001
                return []
        return [c.name for c in t.columns]

    def add_table(self, name, x=None, y=None, owner=""):
        if self.box(name) is not None:
            return self.box(name)
        t = self.table(name)
        if t is None:
            try:
                o = self.conn.table(name)
            except Exception as e:              # noqa: BLE001
                V.tell(self, str(e), "Data View")
                return None
            self.orig[name.lower()] = o
            t = o.copy()
            self.tables[name.lower()] = t
        if x is None:
            x = 20 + 190 * len(self.boxes)
            y = 20
        b = DbTableBox(self, t, x, y)
        self.scene.addItem(b)
        self.boxes.append(b)
        self.update_lines()
        self.moved = True
        return b

    def new_table(self, name, x=20, y=20):
        """New Table (a table of the diagram not yet in the database)"""
        t = S.Table(name, "dbo" if self.dialect == "mssql" else "", new=True)
        self.tables[name.lower()] = t
        self.orig[name.lower()] = None
        b = DbTableBox(self, t, x, y)
        b.set_view("Column Properties")
        self.scene.addItem(b)
        self.boxes.append(b)
        self.changed(t)
        return b

    def remove_box(self, box):
        """Remove Table from Diagram"""
        self.scene.removeItem(box)
        self.boxes.remove(box)
        self.update_lines()
        self.moved = True

    def update_lines(self):
        for ln in self.lines:
            self.scene.removeItem(ln)
        self.lines = []
        shown = {b.table.name.lower() for b in self.boxes}
        for b in self.boxes:
            for f in b.table.fkeys:
                if f.ref_table.lower() in shown:
                    ln = RelLine(self, b.table, f)
                    self.scene.addItem(ln)
                    self.lines.append(ln)
                    ln.relayout()

    def is_changed(self, t):
        o = self.orig.get(t.name.lower(), "none")
        if o == "none":
            return False
        if o is None:
            return True
        return bool(S.table_change(self.dialect, o, t).statements())

    def changed(self, t=None):
        self.dirty = True
        for b in self.boxes:
            b.grid.fill()
            b.relayout()
            b.update()
        self.update_lines()
        if self.props is not None:
            self.props.fill()

    # ---------------------------------------------------------------- a relationship
    def relate(self, src_t, src_c, dst_t, dst_c):
        """a column dragged onto a column of another table: Create Relationship (the primary key table is the one
        whose column is in its key; else the one dragged from)"""
        a, b = self.table(src_t), self.table(dst_t)
        if a is None or b is None or a is b:
            return None
        pk_t, pk_c, fk_t, fk_c = a, src_c, b, dst_c
        if src_c.lower() not in {c.lower() for c in a.key_columns()} and \
                dst_c.lower() in {c.lower() for c in b.key_columns()}:
            pk_t, pk_c, fk_t, fk_c = b, dst_c, a, src_c
        names = {f.name.lower() for t in self.tables.values() for f in t.fkeys}
        base = f"FK_{fk_t.name}_{pk_t.name}"
        name, n = base, 1
        while name.lower() in names:
            name = f"{base}{n}"
            n += 1
        fk = S.ForeignKey(name, [fk_c], pk_t.name, [pk_c])
        fk = V.ask_relationship(self, fk, fk_t.name, self.columns_of)
        if fk is None or not fk.columns:
            return None
        fk_t.fkeys.append(fk)
        self.changed(fk_t)
        return fk

    # ---------------------------------------------------------------- the menus (VB6 dm32)
    def selected_boxes(self):
        return [b for b in self.boxes if b.isSelected()]

    def _menu(self, items, gpos):
        m = QMenu(self)
        for e in items:
            if e is None:
                m.addSeparator()
                continue
            a = m.addAction(e[0])
            a.triggered.connect(lambda _c=False, fn=e[1]: fn())
            if len(e) > 2:
                a.setCheckable(e[2] is not None)
                a.setChecked(bool(e[2]))
            if len(e) > 3:
                a.setEnabled(bool(e[3]))
        self.last_menu = m
        if not self.quiet:
            m.exec(gpos if not hasattr(gpos, "toPoint") else gpos.toPoint())
        return m

    def table_menu(self, box, gpos):
        cols = box.grid.selected_columns()
        keyed = bool(cols) and all(c.name.lower() in {k.lower() for k in box.table.key_columns()} for c in cols)
        view = box.view
        return self._menu([
            ("Column &Properties", lambda: self._box_view(box, "Column Properties"), view == "Column Properties"),
            ("Column &Names", lambda: self._box_view(box, "Column Names"), view == "Column Names"),
            ("&Keys", lambda: self._box_view(box, "Keys"), view == "Keys"),
            ("Name &Only", lambda: self._box_view(box, "Name Only"), view == "Name Only"),
            ("&Custom", lambda: self._box_view(box, "Custom"), view == "Custom"),
            None,
            ("&Modify Custom View...", self.modify_custom_view),
            None,
            ("Set Primary &Key", lambda: box.grid.set_primary_key(), keyed, bool(cols)),
            ("&Insert Column", lambda: self._insert_column(box)),
            ("&Delete Column", lambda: box.grid.delete_columns(), None, bool(cols)),
            None,
            ("D&elete Table from Database", lambda: self.delete_table(box)),
            ("&Remove Table from Diagram", lambda: self.remove_box(box)),
            None,
            ("Add Related &Tables", lambda: self.add_related([box])),
            None,
            ("&Autosize", lambda: self.autosize([box])),
            ("Arrange &Selection", lambda: self.arrange(True)),
            ("&Zoom to Selection", lambda: self.set_zoom("Selection")),
            None,
            ("P&roperties", lambda: self.properties(box.table.name, 0)),
        ], gpos)

    def _box_view(self, box, view):
        box.set_view(view)

    def _insert_column(self, box):
        if box.view not in ("Column Properties", "Custom"):
            box.set_view("Column Properties")
        box.grid.insert_column()
        box.relayout()

    def rel_menu(self, line, gpos):
        return self._menu([("&Delete Relationship from Database", lambda: self.delete_relationship(line.owner, line.fk)),
                           None, ("P&roperties", lambda: self.properties(line.owner.name, 1))], gpos)

    def diagram_menu(self, gpos):
        items = [("New &Text Annotation", self.new_annotation), None, ("&Paste", lambda: None, None, False),
                 ("Select &All", self.select_all), None,
                 ("Show Relationship &Labels", self.toggle_labels, self.show_labels),
                 ("&View Page Breaks", self.page_breaks, self.diagram.page_breaks),
                 ("&Recalculate Page Breaks", lambda: self.diagram.viewport().update(), None, self.diagram.page_breaks),
                 None, ("Page Set&up...", self.page_setup), None, ("Arrange Ta&bles", self.arrange), None]
        for z in ZOOMS:
            items.append((f"Zoom {z}%", lambda zz=z: self.set_zoom(zz), self.zoom == z))
        items += [None, ("P&roperties", lambda: self.properties(None, 0))]
        return self._menu(items, gpos)

    # ---------------------------------------------------------------- the commands of the Diagram menu
    def new_annotation(self):
        a = Annotation()
        a.setPos(40 + 20 * len(self.notes), 40 + 20 * len(self.notes))
        self.scene.addItem(a)
        self.notes.append(a)
        self.moved = True
        return a

    def set_text_font(self):
        sel = [n for n in self.notes if n.isSelected()] or self.notes
        if not sel:
            return
        f, ok = QFontDialog.getFont(sel[0].font(), self)
        if ok:
            for n in sel:
                n.setFont(f)
            self.moved = True

    def add_related(self, boxes=None):
        """Add Related Tables: the tables the selected ones have relationships with"""
        boxes = boxes or self.selected_boxes() or list(self.boxes)
        names = {b.table.name.lower() for b in self.boxes}
        want = []
        for b in boxes:
            for f in b.table.fkeys:
                want.append(f.ref_table)
            try:
                for t, _f in S.inbound_keys(self.conn.run, self.dialect, b.table.name, self.conn.table_names()):
                    want.append(t.name)
            except Exception:                   # noqa: BLE001
                pass
        x = 20 + max([b.pos().x() + b.rect().width() for b in self.boxes] + [0]) + 40
        for n in want:
            if n.lower() not in names:
                self.add_table(n, int(x), 20)
                names.add(n.lower())
                x += 190

    def toggle_labels(self, on=None):
        self.show_labels = (not self.show_labels) if on is None else bool(on)
        self.update_lines()

    def modify_custom_view(self, props=None):
        """Modify Custom View: the columns of the grids in the Custom view"""
        if props is None:
            from .querydesign import QueryDesigner
            from PyQt6.QtWidgets import QDialog, QListWidget, QListWidgetItem, QDialogButtonBox
            d = QDialog(self)
            d.setWindowTitle("Column Selection")
            lv = QVBoxLayout(d)
            lst = QListWidget()
            cur = self.custom_props or VIEW_COLUMNS["Custom"]
            for k in KEYS:
                it = QListWidgetItem(HEADERS[KEYS.index(k)])
                it.setData(Qt.ItemDataRole.UserRole, k)
                it.setFlags(it.flags() | Qt.ItemFlag.ItemIsUserCheckable)
                it.setCheckState(Qt.CheckState.Checked if k in cur else Qt.CheckState.Unchecked)
                lst.addItem(it)
            lv.addWidget(lst)
            bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel)
            bb.accepted.connect(d.accept)
            bb.rejected.connect(d.reject)
            lv.addWidget(bb)
            if not d.exec():
                return
            props = [lst.item(i).data(Qt.ItemDataRole.UserRole) for i in range(lst.count())
                     if lst.item(i).checkState() == Qt.CheckState.Checked]
        self.custom_props = ["name"] + [p for p in props if p != "name"]
        for b in self.boxes:
            if b.view == "Custom":
                b.set_view("Custom")

    def page_breaks(self, on=None):
        self.diagram.page_breaks = (not self.diagram.page_breaks) if on is None else bool(on)
        self.diagram.viewport().update()

    def page_setup(self):
        from PyQt6.QtPrintSupport import QPrinter, QPageSetupDialog
        QPageSetupDialog(QPrinter(), self).exec()

    def select_all(self):
        for b in self.boxes:
            b.setSelected(True)

    def arrange(self, selection=False):
        boxes = self.selected_boxes() if selection else self.boxes
        x, y, row_h = 20, 20, 0
        for b in boxes:
            if x + b.rect().width() > 1200:
                x, y, row_h = 20, y + row_h + 40, 0
            b.setPos(x, y)
            x += b.rect().width() + 50
            row_h = max(row_h, b.rect().height())
        self.update_lines()

    def autosize(self, boxes=None):
        for b in (boxes or self.selected_boxes()):
            b.width = max(BOX_W, b.grid.fontMetrics().horizontalAdvance(b.table.name) + 40,
                          max([b.grid.fontMetrics().horizontalAdvance(c.name) + 40 for c in b.table.columns] + [0]))
            b.relayout()

    def set_zoom(self, z):
        if z == "Selection":
            sel = self.selected_boxes()
            if sel:
                r = sel[0].sceneBoundingRect()
                for b in sel[1:]:
                    r = r.united(b.sceneBoundingRect())
                self.diagram.fitInView(r, Qt.AspectRatioMode.KeepAspectRatio)
            return
        self.zoom = z
        self.diagram.resetTransform()
        self.diagram.scale(z / 100, z / 100)

    def set_table_view(self, view):
        """View > Table: the view of the selected tables (all when none is selected)"""
        self.table_view = view
        for b in (self.selected_boxes() or self.boxes):
            b.set_view(view)

    # ---------------------------------------------------------------- deleting
    def delete_table(self, box):
        """Delete Table from Database: dropped when the diagram is saved"""
        t = box.table
        if V.ask(self, f"Are you sure you want to permanently delete table '{t.name}' from your database?",
                 "Visual Basic", ("Yes", "No")) != "Yes":
            return False
        self.remove_box(box)
        o = self.orig.get(t.name.lower())
        self.tables.pop(t.name.lower(), None)
        self.orig.pop(t.name.lower(), None)
        for other in self.tables.values():
            other.fkeys = [f for f in other.fkeys if f.ref_table.lower() != t.name.lower()]
        if o is not None:
            self.dropped.append(o)
        self.changed()
        return True

    def delete_relationship(self, owner, fk):
        if V.ask(self, "Are you sure you want to delete the selected relationship from your database?",
                 "Visual Basic", ("Yes", "No")) != "Yes":
            return False
        owner.fkeys = [f for f in owner.fkeys if f is not fk]
        self.changed(owner)
        return True

    # ---------------------------------------------------------------- the Properties
    def properties(self, table_name=None, tab=0):
        if not self.boxes:
            return None
        self.props = V.PropertiesDialog(self, _DiagramHost(self), table_name or self.boxes[0].table.name, tab)
        self.last_properties = self.props
        if not self.quiet:
            self.props.show()
        return self.props

    # ---------------------------------------------------------------- Save, Save Change Script
    def change(self):
        chs = []
        for o in self.dropped:
            chs.append(S.drop_table_change(self.dialect, o))
        new_first = sorted(self.tables.values(), key=lambda t: (self.orig.get(t.name.lower()) is not None,
                                                                bool(t.fkeys)))
        for t in new_first:
            o = self.orig.get(t.name.lower())
            ch = S.table_change(self.dialect, o, t, owner=t.owner or "dbo")
            if ch.statements():
                chs.append(ch)
        return S.merge(self.dialect, chs)

    def script(self, change=None):
        from .tabledesign import TableDesigner
        return S.script_text(change or self.change(), TableDesigner.header(self))

    def data(self):
        return {"version": 1, "view": self.table_view, "labels": self.show_labels, "zoom": self.zoom,
                "custom": self.custom_props,
                "tables": [{"name": b.table.name, "owner": b.table.owner, "x": int(b.pos().x()), "y": int(b.pos().y()),
                            "w": b.width, "view": b.view} for b in self.boxes],
                "notes": [{"text": n.toPlainText(), "x": int(n.pos().x()), "y": int(n.pos().y()),
                           "font": n.font().toString()} for n in self.notes]}

    def load(self, name):
        d = load_diagram(self.conn, name)
        if d is None:
            return False
        self.table_view = d.get("view", "Column Names")
        self.show_labels = bool(d.get("labels"))
        self.custom_props = d.get("custom") or []
        for t in d.get("tables", []):
            b = self.add_table(t["name"], t.get("x", 0), t.get("y", 0))
            if b is not None:
                b.width = t.get("w", BOX_W)
                b.set_view(t.get("view", self.table_view))
        for n in d.get("notes", []):
            a = Annotation(n.get("text", ""))
            if n.get("font"):
                f = QFont()
                f.fromString(n["font"])
                a.setFont(f)
            a.setPos(n.get("x", 0), n.get("y", 0))
            self.scene.addItem(a)
            self.notes.append(a)
        if d.get("zoom", 100) != 100:
            self.set_zoom(d["zoom"])
        self.update_lines()
        return True

    def save(self, name=None):
        if self.name is None or name is not None:
            name = name or V.ask_name(self, "Save As", "Save this database diagram as:", self._free_name())
            if not name:
                return False
        ch = self.change()
        if not ch.empty():
            if self.auto_script:
                from .tabledesign import TableDesigner
                TableDesigner._write_script(self, self.script(ch))
            if V.ask_save_tables(self, [t for t in ch.tables()], self.script(ch)) != "Yes":
                return False
            try:
                self.conn.run_change(ch)
            except Exception as e:              # noqa: BLE001
                V.tell(self, f"- Unable to save the tables.\n{e}", "Data View")
                return False
        try:
            save_diagram(self.conn, name, self.data())
        except Exception as e:                  # noqa: BLE001
            V.tell(self, str(e), "Data View")
            return False
        self.name = name
        for t in list(self.tables.values()):    # the tables as the database has them now
            try:
                o = self.conn.table(t.name)
                self.orig[t.name.lower()] = o
                nt = o.copy()
                self.tables[t.name.lower()] = nt
                b = self.box(t.name)
                if b is not None:
                    b.table = nt
                    b.grid.table = nt
                    b.grid.fill()
                    b.relayout()
            except Exception:                   # noqa: BLE001
                pass
        self.dropped = []
        self.dirty = self.moved = False
        self.update_lines()
        from .tabledesign import TableDesigner
        TableDesigner._refresh(self)
        return True

    def save_as(self):
        return self.save(V.ask_name(self, "Save As", "Save this database diagram as:", self.name or self._free_name()))

    def _free_name(self):
        names = {n.lower() for n in list_diagrams(self.conn)}
        n = 1
        while f"diagram{n}" in names:
            n += 1
        return f"Diagram{n}"

    def save_change_script(self):
        from .tabledesign import TableDesigner
        return TableDesigner.save_change_script(self)

    def save_selection(self):
        """Save Selection: the tables selected (their changes only)"""
        sel = {b.table.name.lower() for b in self.selected_boxes()}
        if not sel:
            return False
        keep = dict(self.tables)
        self.tables = {k: v for k, v in self.tables.items() if k in sel}
        try:
            ch = self.change()
            if not ch.empty():
                self.conn.run_change(ch)
        except Exception as e:                  # noqa: BLE001
            V.tell(self, str(e), "Data View")
            return False
        finally:
            self.tables = keep
        for k in sel:
            try:
                self.orig[k] = self.conn.table(self.tables[k].name)
            except Exception:                   # noqa: BLE001
                pass
        self.changed()
        return True

    def can_close(self):
        if self.quiet or not (self.dirty or self.moved):
            return True
        a = V.ask(self, f"Do you want to save changes to the following items?\n\n{self.name or 'Diagram'}",
                  "Microsoft Visual Basic")
        if a == "Cancel":
            return False
        if a == "Yes":
            return self.save()
        return True


class _DiagramHost:
    def __init__(self, d):
        self.d = d
        self.dialect = d.dialect

    def tables(self):
        return [b.table for b in self.d.boxes]

    def table(self, name):
        return self.d.table(name)

    def columns_of(self, name):
        return self.d.columns_of(name)

    def changed(self, t):
        self.d.changed(t)
