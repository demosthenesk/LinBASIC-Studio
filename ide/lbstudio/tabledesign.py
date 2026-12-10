"""The Table Designer of the Visual Database Tools (phase 32, VB6 oracle VB-TESTS/DEV-32): "Design Table:Books",
"New Table:" after Choose Name. The grid of the columns (Column Name, Datatype, Length, Precision, Scale, Allow Nulls,
Default Value, Identity, Identity Seed, Identity Increment, Is RowGuid), the key of the primary key in the row
selector, the menu of a row (Set Primary Key, Insert Column, Delete Column, Properties), File > Save <table> (the DDL of
the database, dbschema) and Save Change Script. ColumnGrid is the grid of a table in a diagram too."""
import os

from PyQt6.QtCore import Qt, QMimeData, pyqtSignal
from PyQt6.QtGui import QColor, QDrag, QIcon, QPainter, QPixmap, QPen, QBrush
from PyQt6.QtWidgets import (QWidget, QVBoxLayout, QTableWidget, QTableWidgetItem, QStyledItemDelegate, QComboBox,
                             QMenu, QHeaderView, QAbstractItemView)

from . import dbschema as S
from . import vdtdialogs as V

COLUMN_MIME = "application/x-lbstudio-dbcolumn"     # a column dragged to another table (a relationship): "table\tcolumn"
HEADERS = ["Column Name", "Datatype", "Length", "Precision", "Scale", "Allow Nulls", "Default Value", "Identity",
           "Identity Seed", "Identity Increment", "Is RowGuid"]
KEYS = ["name", "type", "length", "precision", "scale", "nullable", "default", "identity", "seed", "incr", "rowguid"]
CHECKBOXES = {"nullable", "identity", "rowguid"}
# the Custom view of a diagram (Modify Custom View): its columns
VIEW_COLUMNS = {"Column Names": ["name"], "Keys": ["name"], "Column Properties": KEYS,
                "Custom": ["name", "type", "length", "precision", "nullable"]}
EXTRA_ROWS = 1


def key_icon():
    pm = QPixmap(12, 12)
    pm.fill(Qt.GlobalColor.transparent)
    p = QPainter(pm)
    p.setPen(QPen(QColor("#000000")))
    p.setBrush(QBrush(QColor("#ffd700")))
    p.drawEllipse(1, 1, 5, 5)
    p.drawLine(5, 5, 10, 10)
    p.drawLine(8, 8, 10, 6)
    p.end()
    return QIcon(pm)


class _TypeDelegate(QStyledItemDelegate):
    def __init__(self, grid):
        super().__init__(grid)
        self.grid = grid

    def createEditor(self, parent, opt, idx):
        if self.grid.key_of(idx.column()) != "type":
            return super().createEditor(parent, opt, idx)
        cb = QComboBox(parent)
        cb.setEditable(True)
        cb.addItems(list(S.TYPES.get(self.grid.dialect, {})))
        return cb

    def setEditorData(self, ed, idx):
        if isinstance(ed, QComboBox):
            ed.setCurrentText(idx.data() or "")
        else:
            super().setEditorData(ed, idx)

    def setModelData(self, ed, model, idx):
        if isinstance(ed, QComboBox):
            model.setData(idx, ed.currentText())
        else:
            super().setModelData(ed, model, idx)


class ColumnGrid(QTableWidget):
    """the columns of a table: one row each, an empty row at the end for a new one"""
    changed = pyqtSignal()

    def __init__(self, table, dialect, host=None, keys=KEYS):
        super().__init__()
        self.table, self.dialect, self.host = table, dialect, host
        self.keys = list(keys)
        self.setItemDelegate(_TypeDelegate(self))
        self.setSelectionBehavior(QAbstractItemView.SelectionBehavior.SelectItems)
        self.verticalHeader().setDefaultSectionSize(16)
        self.verticalHeader().setFixedWidth(20)
        self.verticalHeader().setSectionsClickable(True)
        self.verticalHeader().sectionClicked.connect(self.selectRow)
        self.verticalHeader().setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.verticalHeader().customContextMenuRequested.connect(
            lambda pos: self.row_menu(self.verticalHeader().logicalIndexAt(pos), self.verticalHeader().mapToGlobal(pos)))
        self.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.customContextMenuRequested.connect(lambda pos: self.row_menu(self.rowAt(pos.y()),
                                                                          self.viewport().mapToGlobal(pos)))
        self.itemChanged.connect(self._edited)
        self.verticalHeader().viewport().installEventFilter(self)
        self.setAcceptDrops(True)
        self.viewport().setAcceptDrops(True)
        self._drag_row = None
        self._filling = False
        self.key = key_icon()
        self.only_keys = False
        self.extra = EXTRA_ROWS                 # (the empty row of a new column; none in Column Names of a diagram)
        self.fill()

    def key_of(self, col):
        return self.keys[col] if 0 <= col < len(self.keys) else None

    def set_keys(self, keys, only_keys=False):
        self.keys = list(keys)
        self.only_keys = only_keys
        self.fill()

    def visible_columns(self):
        if self.only_keys:
            keys = {c.lower() for c in self.table.key_columns()}
            return [c for c in self.table.columns if c.name.lower() in keys]
        return list(self.table.columns)

    # ---------------------------------------------------------------- the rows
    def fill(self):
        self._filling = True
        cols = self.visible_columns()
        self.setColumnCount(len(self.keys))
        self.setHorizontalHeaderLabels([HEADERS[KEYS.index(k)] for k in self.keys])
        self.horizontalHeader().setVisible(len(self.keys) > 1)
        n = len(cols) + (0 if self.only_keys else self.extra)
        self.setRowCount(n)
        keyset = {c.lower() for c in self.table.key_columns()}
        for r in range(n):
            col = cols[r] if r < len(cols) else None
            hi = QTableWidgetItem()
            if col is not None and col.name.lower() in keyset:
                hi.setIcon(self.key)
            self.setVerticalHeaderItem(r, hi)
            for c, k in enumerate(self.keys):
                it = QTableWidgetItem()
                if k in CHECKBOXES:
                    it.setFlags(Qt.ItemFlag.ItemIsEnabled | Qt.ItemFlag.ItemIsUserCheckable | Qt.ItemFlag.ItemIsSelectable)
                    on = bool(col is not None and getattr(col, k))
                    if col is None and k == "nullable":
                        on = False
                    it.setCheckState(Qt.CheckState.Checked if on else Qt.CheckState.Unchecked)
                    if col is None or not self._can(col, k):
                        it.setFlags(Qt.ItemFlag.ItemIsSelectable)
                else:
                    v = getattr(col, k) if col is not None else ""
                    if col is not None and k in ("seed", "incr") and not col.identity:
                        v = ""
                    it.setText(str(v) if v is not None else "")
                    if col is None and k != "name" or col is not None and not self._can(col, k):
                        it.setFlags(Qt.ItemFlag.ItemIsSelectable | Qt.ItemFlag.ItemIsEnabled)
                self.setItem(r, c, it)
        self.resizeColumnsToContents()
        for c, k in enumerate(self.keys):
            if k == "name":
                self.setColumnWidth(c, max(self.columnWidth(c), 110))
        self._filling = False

    def _can(self, col, k):
        """can this cell be changed? (the type says: Length of nvarchar, Precision / Scale of decimal ...)"""
        flags = S.type_info(self.dialect, col.type)[1][3]
        if k == "length":
            return "L" in flags
        if k in ("precision", "scale"):
            return k[0].upper() in flags
        if k == "identity":
            return col.type in S.IDENTITY_TYPES.get(self.dialect, ())
        if k in ("seed", "incr"):
            return col.identity and self.dialect != "sqlite"
        if k == "rowguid":
            return self.dialect == "mssql" and col.type == "uniqueidentifier"
        if k == "nullable":
            return not col.identity or self.dialect not in ("sqlite",)
        return True

    def column_at(self, row):
        cols = self.visible_columns()
        return cols[row] if 0 <= row < len(cols) else None

    def _edited(self, it):
        if self._filling:
            return
        r, k = it.row(), self.key_of(it.column())
        col = self.column_at(r)
        if col is None:                         # a name in the empty row: a new column (char(10), Allow Nulls: VB6)
            if k != "name" or not it.text().strip():
                return
            col = S.Column(self._unique(it.text().strip()), S.NEW_COLUMN_TYPE.get(self.dialect, "char"))
            S.set_type(col, self.dialect, col.type)
            col.length = 10 if self.dialect in ("mssql", "mysql", "pg") else col.length
            self.table.columns.append(col)
            self.fill()
            self.changed.emit()
            return
        if k in CHECKBOXES:
            on = it.checkState() == Qt.CheckState.Checked
            if k == "nullable" and on and col.name.lower() in {c.lower() for c in self.table.key_columns()}:
                V.tell(self, f"A primary key can't be created on column '{col.name}' because it allows null values."
                             "\n\nClear the Allow Nulls check box for each column in the primary key.")
                self.fill()
                return
            setattr(col, k, on)
            if k == "identity" and on:
                col.nullable = False
                col.seed, col.incr = col.seed or 1, col.incr or 1
        else:
            text = it.text().strip()
            if k == "name":
                if not text:
                    self.fill()
                    return
                col.name = text
            elif k == "type":
                S.set_type(col, self.dialect, text)
            elif k in ("length", "precision", "scale", "seed", "incr"):
                try:
                    v = int(text)
                except ValueError:
                    self.fill()
                    return
                old = getattr(col, k)
                setattr(col, k, v)
                err = S.length_error(self.dialect, col) if k == "length" else None
                if err:
                    setattr(col, k, old)
                    V.tell(self, err)
                    self.fill()
                    return
            elif k == "default":
                col.default = text
        self.fill()
        self.changed.emit()

    def _unique(self, name):
        names = {c.name.lower() for c in self.table.columns}
        base, n = name, 1
        while name.lower() in names:
            name = f"{base}{n}"
            n += 1
        return name

    # ---------------------------------------------------------------- Set Primary Key, Insert / Delete Column
    def selected_columns(self):
        rows = sorted({i.row() for i in self.selectedIndexes()} | ({self.currentRow()} if self.currentRow() >= 0 else set()))
        return [c for c in (self.column_at(r) for r in rows) if c is not None]

    def set_primary_key(self, cols=None):
        cols = cols if cols is not None else self.selected_columns()
        if not cols:
            return False
        for c in cols:
            if c.nullable:
                V.tell(self, f"A primary key can't be created on column '{c.name}' because it allows null values."
                             "\n\nClear the Allow Nulls check box for each column in the primary key.")
                return False
        pk = self.table.primary()
        names = [c.name for c in cols]
        if pk is not None and [c.lower() for c, _d in pk.columns] == [n.lower() for n in names]:
            self.table.indexes.remove(pk)       # (the same columns again: no primary key)
        elif pk is not None:
            pk.columns = [(n, False) for n in names]
        else:
            self.table.indexes.insert(0, S.Index(f"PK_{self.table.name}", [(n, False) for n in names], primary=True,
                                                 clustered=False))
        self.fill()
        self.changed.emit()
        return True

    def insert_column(self, row=None):
        row = self.currentRow() if row is None else row
        cols = self.table.columns
        at = cols.index(self.column_at(row)) if self.column_at(row) is not None else len(cols)
        col = S.Column("", S.NEW_COLUMN_TYPE.get(self.dialect, "char"))
        S.set_type(col, self.dialect, col.type)
        col.length = 10 if self.dialect in ("mssql", "mysql", "pg") else col.length
        col.name = self._unique("Column")
        cols.insert(at, col)
        self.fill()
        self.setCurrentCell(at, 0)
        self.changed.emit()
        return col

    def delete_columns(self, cols=None):
        cols = cols if cols is not None else self.selected_columns()
        if not cols:
            return
        names = {c.name.lower() for c in cols}
        self.table.columns = [c for c in self.table.columns if c.name.lower() not in names]
        for ix in list(self.table.indexes):
            ix.columns = [(c, d) for c, d in ix.columns if c.lower() not in names]
            if not ix.columns:
                self.table.indexes.remove(ix)
        self.table.fkeys = [f for f in self.table.fkeys if not any(c.lower() in names for c in f.columns)]
        self.fill()
        self.changed.emit()

    def row_menu(self, row, gpos):
        if row >= 0 and row not in {i.row() for i in self.selectedIndexes()}:
            self.selectRow(row)
        col = self.column_at(row)
        m = QMenu(self)
        a = m.addAction(self.key, "Set Primary &Key", lambda: self.set_primary_key())
        a.setCheckable(True)
        a.setChecked(col is not None and col.name.lower() in {c.lower() for c in self.table.key_columns()})
        a.setEnabled(col is not None)
        m.addAction("&Insert Column", lambda: self.insert_column(row))
        d = m.addAction("&Delete Column", lambda: self.delete_columns())
        d.setEnabled(col is not None)
        m.addSeparator()
        m.addAction("P&roperties", lambda: self.host.properties() if self.host else None)
        self.last_menu = m
        if not getattr(self.host, "quiet", False):
            m.exec(gpos)
        return m

    # ---------------------------------------------------------------- a relationship: the row selector dragged
    def eventFilter(self, obj, e):
        from PyQt6.QtCore import QEvent
        if obj is self.verticalHeader().viewport():
            if e.type() == QEvent.Type.MouseButtonPress and e.button() == Qt.MouseButton.LeftButton:
                self._drag_row = self.verticalHeader().logicalIndexAt(e.position().toPoint())
                self._drag_from = e.position().toPoint()
            elif e.type() == QEvent.Type.MouseMove and self._drag_row is not None and self.host is not None \
                    and getattr(self.host, "relates", False):
                if (e.position().toPoint() - self._drag_from).manhattanLength() > 6:
                    col = self.column_at(self._drag_row)
                    self._drag_row = None
                    if col is not None:
                        md = QMimeData()
                        md.setData(COLUMN_MIME, f"{self.table.name}\t{col.name}".encode("utf-8"))
                        drag = QDrag(self)
                        drag.setMimeData(md)
                        drag.exec(Qt.DropAction.LinkAction)
                        return True
            elif e.type() == QEvent.Type.MouseButtonRelease:
                self._drag_row = None
        return super().eventFilter(obj, e)

    def dragEnterEvent(self, e):
        if e.mimeData().hasFormat(COLUMN_MIME):
            e.acceptProposedAction()
        else:
            super().dragEnterEvent(e)

    def dragMoveEvent(self, e):
        if e.mimeData().hasFormat(COLUMN_MIME):
            e.acceptProposedAction()
        else:
            super().dragMoveEvent(e)

    def dropEvent(self, e):
        if e.mimeData().hasFormat(COLUMN_MIME):
            src_t, src_c = bytes(e.mimeData().data(COLUMN_MIME)).decode("utf-8").split("\t", 1)
            col = self.column_at(self.rowAt(e.position().toPoint().y()))
            if col is not None and self.host is not None:
                self.host.relate(src_t, src_c, self.table.name, col.name)
            e.acceptProposedAction()
        else:
            super().dropEvent(e)


# ====================================================================== the Table Designer window
class TableDesigner(QWidget):
    def __init__(self, main, conn, name=None, conn_label="", folder=None):
        super().__init__()
        self.main, self.conn, self.dialect = main, conn, conn.dialect
        self.conn_label = conn_label
        self.folder = folder or os.getcwd()
        self.quiet = False
        self.auto_script = False
        if name is None:
            self.old = None
            self.table = S.Table("", "dbo" if self.dialect == "mssql" else "", new=True)
        else:
            self.old = conn.table(name)
            self.table = self.old.copy()
        v = QVBoxLayout(self)
        v.setContentsMargins(0, 0, 0, 0)
        self.grid = ColumnGrid(self.table, self.dialect, self)
        self.grid.changed.connect(self._changed)
        v.addWidget(self.grid)
        self.dirty = False
        self.props = None

    # the window
    @property
    def title(self):
        return "New Table:" if self.old is None else f"Design Table:{self.table.name}"

    @property
    def vdt_name(self):
        return self.table.name or "Table1"

    def set_new_name(self, name):
        self.table.name = name
        self.table.orig_name = None

    def _changed(self):
        self.dirty = True
        if self.props is not None:
            self.props.fill()

    # the host of the Properties
    def tables(self):
        return [self.table]

    def table_of(self, name):
        return self.table if name.lower() == self.table.name.lower() else None


    def columns_of(self, name):
        if name.lower() == self.table.name.lower():
            return [c.name for c in self.table.columns]
        try:
            return [c.name for c in self.conn.table(name).columns]
        except Exception:
            return []

    def changed(self, table):
        self.grid.fill()
        self.dirty = True

    def properties(self):
        """Properties: the tabs of the table (VB6: reached from a diagram; "Operation Failed." in its table designer)"""
        host = _Host(self)
        self.props = V.PropertiesDialog(self, host, self.table.name)
        self.last_properties = self.props
        if not self.quiet:
            self.props.show()
        return self.props

    # Save, Save Change Script
    def change(self):
        inbound = []
        if self.old is not None and self.dialect != "sqlite":
            inbound = []                         # (made again only when the table is: see _inbound)
        ch = S.table_change(self.dialect, self.old, self.table, inbound=self._inbound(), owner=self.table.owner or "dbo")
        return ch

    def _inbound(self):
        if self.old is None:
            return []
        if not S._structural(self.old, self.table, self.dialect) and self.table.name == self.old.name:
            return []
        try:
            return S.inbound_keys(self.conn.run, self.dialect, self.old.name, self.conn.table_names())
        except Exception:
            return []

    def script(self, change=None):
        ch = change or self.change()
        return S.script_text(ch, self.header())

    def header(self):
        import re
        cs = self.conn.connect
        get = lambda k: (re.search(rf"(?i)(?:^|;)\s*{k}\s*=\s*([^;]*)", cs) or [None, ""])[1].strip()
        server = get("data source") or get("server")
        db = get("initial catalog") or get("database") or get("dbq") or ""
        return S.script_header(server, db, get("user id") or get("uid"))

    def save(self):
        """File > Save <table>: the DDL run; the table read again from the database"""
        if not self.table.name:
            return False
        if not self.table.columns:
            V.tell(self, "The table must have at least one column.")
            return False
        ch = self.change()
        if ch.empty():
            self.dirty = False
            return True
        if self.auto_script:
            self._write_script(self.script(ch))
        try:
            self.conn.run_change(ch)
        except Exception as e:                  # noqa: BLE001
            V.tell(self, f"'{self.table.name}' table\n- Unable to {'create' if self.old is None else 'modify'} "
                         f"table.\n{e}", "Data View")
            return False
        self.old = self.conn.table(self.table.name)
        self.table = self.old.copy()
        self.grid.table = self.table
        self.grid.fill()
        self.dirty = False
        self._refresh()
        return True

    def save_as(self):
        return self.save()

    def save_change_script(self):
        ch = self.change()
        if ch.empty():
            return None
        text = self.script(ch)
        ans, auto = V.ask_script(self, text)
        self.auto_script = auto
        if ans != "Yes":
            return None
        return self._write_script(text)

    def _write_script(self, text):
        path = V.script_file(self.folder)
        V.write_script(path, text)
        V.tell(self, f"Contents of display saved to file: {path}")
        return path

    def _refresh(self):
        dv = getattr(self.main, "dataview", None)
        if dv is not None:
            from . import dbinfo
            dbinfo.forget()
            dv.fill()
        sw = self.parentWidget()
        if sw is not None and hasattr(sw, "setWindowTitle"):
            sw.setWindowTitle(self.title)

    def can_close(self):
        if not self.dirty or self.quiet:
            self.conn.close()
            return True
        a = V.ask(self, "Save changes to Database?")
        if a == "Cancel":
            return False
        if a == "Yes" and not self.save():
            return False
        self.conn.close()
        return True


class _Host:
    """the Properties of the Table Designer: its one table, the other tables by name"""

    def __init__(self, d):
        self.d = d
        self.dialect = d.dialect

    def tables(self):
        return [self.d.table]

    def table(self, name):
        return self.d.table if name and name.lower() == self.d.table.name.lower() else self.d.table

    def columns_of(self, name):
        return self.d.columns_of(name)

    def changed(self, t):
        self.d.changed(t)
