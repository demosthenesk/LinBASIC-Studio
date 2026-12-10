"""The dialogs of the Visual Database Tools (phase 32, VB6 oracle VB-TESTS/DEV-32): Choose Name, Save Change Script,
Save (the tables of a diagram), Save As (a diagram), Create Relationship and the Properties of a table (Tables,
Relationships, Indexes/Keys). ask / tell / ask_name are what the designers ask with (the tests replace them)."""
import os

from PyQt6.QtCore import Qt
from PyQt6.QtWidgets import (QDialog, QVBoxLayout, QHBoxLayout, QGridLayout, QLabel, QLineEdit, QPushButton,
                             QPlainTextEdit, QCheckBox, QTabWidget, QWidget, QComboBox, QTableWidget, QTableWidgetItem,
                             QGroupBox, QRadioButton, QSpinBox, QMessageBox, QListWidget, QHeaderView, QStyle,
                             QAbstractItemView, QFileDialog)

from . import dbschema as S


# ---------------------------------------------------------------- what the designers ask (the tests replace them)
def tell(parent, text, title="Visual Basic"):
    QMessageBox.information(parent, title, text)


def ask(parent, text, title="Data View", buttons=("Yes", "No", "Cancel")):
    """a question: the button chosen ("Yes", "No", "Cancel")"""
    mb = QMessageBox(QMessageBox.Icon.Question, title, text, parent=parent)
    std = {"Yes": QMessageBox.StandardButton.Yes, "No": QMessageBox.StandardButton.No,
           "Cancel": QMessageBox.StandardButton.Cancel, "OK": QMessageBox.StandardButton.Ok}
    for b in buttons:
        mb.addButton(std[b])
    r = mb.exec()
    for b in buttons:
        if r == std[b]:
            return b
    return buttons[-1]


def ask_name(parent, title, label, text):
    """Choose Name (a new table): the name, None when Cancel"""
    d = NameDialog(parent, title, label, text)
    return d.text() if d.exec() else None


def ask_script(parent, script):
    """Save Change Script: "Yes" / "No" and whether to make it on every save"""
    d = ChangeScriptDialog(parent, script)
    r = d.exec()
    return ("Yes" if r == 1 else "No"), d.auto.isChecked()


def ask_save_tables(parent, tables, script):
    """the Save of a diagram: "Yes" / "No" ("Save Text File" saves the script and asks again)"""
    d = SaveTablesDialog(parent, tables, script)
    d.exec()
    return d.answer


# ---------------------------------------------------------------- Choose Name / Save As
class NameDialog(QDialog):
    def __init__(self, parent, title, label, text):
        super().__init__(parent)
        self.setWindowTitle(title)
        g = QGridLayout(self)
        g.addWidget(QLabel(label), 0, 0)
        self.edit = QLineEdit(text)
        self.edit.selectAll()
        g.addWidget(self.edit, 1, 0)
        col = QVBoxLayout()
        ok, cancel, hlp = QPushButton("OK"), QPushButton("Cancel"), QPushButton("Help")
        ok.setDefault(True)
        ok.clicked.connect(self.accept)
        cancel.clicked.connect(self.reject)
        for b in (ok, cancel, hlp):
            col.addWidget(b)
        col.addStretch()
        g.addLayout(col, 0, 1, 3, 1)
        g.setRowStretch(2, 1)

    def text(self):
        return self.edit.text().strip()


# ---------------------------------------------------------------- Save Change Script
def _warn_icon(w):
    lab = QLabel()
    lab.setPixmap(w.style().standardIcon(QStyle.StandardPixmap.SP_MessageBoxWarning).pixmap(32, 32))
    return lab


class ChangeScriptDialog(QDialog):
    def __init__(self, parent, script):
        super().__init__(parent)
        self.setWindowTitle("Save Change Script")
        v = QVBoxLayout(self)
        h = QHBoxLayout()
        h.addWidget(_warn_icon(self))
        h.addWidget(QLabel("Do you want to save this change script to a text file?"), 1)
        v.addLayout(h)
        self.text = QPlainTextEdit(script)
        self.text.setReadOnly(True)
        self.text.setLineWrapMode(QPlainTextEdit.LineWrapMode.NoWrap)
        self.text.setMinimumSize(420, 170)
        v.addWidget(self.text, 1)
        self.auto = QCheckBox("Automatically generate change script on every save")
        v.addWidget(self.auto)
        h = QHBoxLayout()
        h.addStretch()
        yes, no, hlp = QPushButton("Yes"), QPushButton("No"), QPushButton("Help")
        yes.setDefault(True)
        yes.clicked.connect(lambda: self.done(1))
        no.clicked.connect(lambda: self.done(0))
        for b in (yes, no, hlp):
            h.addWidget(b)
        v.addLayout(h)


def script_file(folder):
    """where Save Change Script puts the script: DbDgmN.sql, the first N free in the folder (VB6)"""
    n = 1
    while os.path.exists(os.path.join(folder, f"DbDgm{n}.sql")):
        n += 1
    return os.path.join(folder, f"DbDgm{n}.sql")


def write_script(path, text):
    """the script as VB6 writes it: ANSI (the code page of the computer: cp1252 when the text is not in it, UTF-8)"""
    try:
        data = text.encode("cp1252")
    except UnicodeEncodeError:
        data = text.encode("utf-8")
    with open(path, "wb") as f:
        f.write(data)


class SaveTablesDialog(QDialog):
    """the Save of a diagram: the tables it changes"""

    def __init__(self, parent, tables, script):
        super().__init__(parent)
        self.setWindowTitle("Save")
        self.answer = "No"
        self.script = script
        v = QVBoxLayout(self)
        h = QHBoxLayout()
        h.addWidget(_warn_icon(self))
        h.addWidget(QLabel("The following tables will be saved to your database. Do you want to continue?"), 1)
        v.addLayout(h)
        self.list = QPlainTextEdit("\n".join(tables))
        self.list.setReadOnly(True)
        self.list.setMinimumSize(420, 170)
        v.addWidget(self.list, 1)
        h = QHBoxLayout()
        h.addStretch()
        yes, no, txt, hlp = QPushButton("&Yes"), QPushButton("&No"), QPushButton("Save &Text File"), QPushButton("&Help")
        yes.setDefault(True)
        yes.clicked.connect(lambda: self._end("Yes"))
        no.clicked.connect(lambda: self._end("No"))
        txt.clicked.connect(self.save_text)
        for b in (yes, no, txt, hlp):
            h.addWidget(b)
        v.addLayout(h)

    def _end(self, a):
        self.answer = a
        self.accept()

    def save_text(self):
        p, _f = QFileDialog.getSaveFileName(self, "Save Text File", "DbDgm1.sql", "SQL Files (*.sql);;All Files (*)")
        if p:
            write_script(p, self.script)


# ---------------------------------------------------------------- Create Relationship
class RelationshipEditor(QWidget):
    """the name, the two tables and their columns, the three boxes (Create Relationship, the Relationships tab)"""

    def __init__(self, columns_of, with_name=True):
        super().__init__()
        self.columns_of = columns_of
        v = QVBoxLayout(self)
        v.setContentsMargins(0, 0, 0, 0)
        self.name = QLineEdit()
        if with_name:
            v.addWidget(QLabel("Relationship name:"))
            v.addWidget(self.name)
        h = QHBoxLayout()
        h.addWidget(QLabel("Primary key table"), 1)
        h.addWidget(QLabel("Foreign key table"), 1)
        v.addLayout(h)
        self.grid = QTableWidget(5, 2)
        self.grid.verticalHeader().hide()
        self.grid.horizontalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Stretch)
        self.grid.setMinimumHeight(110)
        v.addWidget(self.grid)
        self.check = QCheckBox("Check existing data on creation")
        self.enforce = QCheckBox("Enable relationship for INSERT and UPDATE")
        self.repl = QCheckBox("Enable relationship for replication")
        for c in (self.check, self.enforce, self.repl):
            c.setChecked(True)
            v.addWidget(c)
        self.pk_table = self.fk_table = ""

    def set(self, fk, fk_table):
        self.pk_table, self.fk_table = fk.ref_table, fk_table
        self.name.setText(fk.name)
        self.grid.setHorizontalHeaderLabels([fk.ref_table, fk_table])
        pcols, fcols = [""] + self.columns_of(fk.ref_table), [""] + self.columns_of(fk_table)
        self.grid.setRowCount(max(5, len(fk.columns) + 1))
        for r in range(self.grid.rowCount()):
            for c, (cols, vals) in enumerate(((pcols, fk.ref_columns), (fcols, fk.columns))):
                cb = QComboBox()
                cb.addItems(cols)
                cb.setCurrentText(vals[r] if r < len(vals) else "")
                self.grid.setCellWidget(r, c, cb)
        self.check.setChecked(fk.check_existing)
        self.enforce.setChecked(fk.enforce)
        self.repl.setChecked(fk.replication)

    def get(self):
        pc, fc = [], []
        for r in range(self.grid.rowCount()):
            a, b = self.grid.cellWidget(r, 0), self.grid.cellWidget(r, 1)
            if a is not None and b is not None and a.currentText() and b.currentText():
                pc.append(a.currentText())
                fc.append(b.currentText())
        return S.ForeignKey(self.name.text().strip(), fc, self.pk_table, pc, self.check.isChecked(),
                            self.enforce.isChecked(), self.repl.isChecked())


class CreateRelationshipDialog(QDialog):
    def __init__(self, parent, fk, fk_table, columns_of):
        super().__init__(parent)
        self.setWindowTitle("Create Relationship")
        v = QVBoxLayout(self)
        self.editor = RelationshipEditor(columns_of)
        self.editor.set(fk, fk_table)
        v.addWidget(self.editor)
        h = QHBoxLayout()
        h.addStretch()
        ok, cancel, hlp = QPushButton("OK"), QPushButton("Cancel"), QPushButton("Help")
        ok.setDefault(True)
        ok.clicked.connect(self.accept)
        cancel.clicked.connect(self.reject)
        for b in (ok, cancel, hlp):
            h.addWidget(b)
        v.addLayout(h)

    def relationship(self):
        return self.editor.get()


def ask_relationship(parent, fk, fk_table, columns_of):
    """Create Relationship: the ForeignKey, None when Cancel"""
    d = CreateRelationshipDialog(parent, fk, fk_table, columns_of)
    return d.relationship() if d.exec() else None


# ---------------------------------------------------------------- the Properties of a table
class PropertiesDialog(QDialog):
    """Properties (modeless; Help only, VB6): Tables, Relationships, Indexes/Keys. host: tables() [Table],
    table(name), columns_of(name), changed(table), dialect"""

    def __init__(self, parent, host, table_name=None, tab=0):
        super().__init__(parent)
        self.host = host
        self.dialect = host.dialect
        self.setWindowTitle("Properties")
        self.setModal(False)
        v = QVBoxLayout(self)
        self.tabs = QTabWidget()
        v.addWidget(self.tabs)
        self._loading = False
        self._build_tables()
        self._build_rels()
        self._build_indexes()
        h = QHBoxLayout()
        h.addStretch()
        h.addWidget(QPushButton("Help"))
        v.addLayout(h)
        names = [t.name for t in host.tables()]
        self.tsel.addItems(names)
        if table_name:
            self.tsel.setCurrentText(table_name)
        self.tabs.setCurrentIndex(tab)
        self.fill()

    # -------------------------------------------------- Tables
    def _build_tables(self):
        w = QWidget()
        g = QGridLayout(w)
        self.tsel = QComboBox()
        self.tsel.currentTextChanged.connect(lambda _t: self.fill())
        g.addWidget(QLabel("Selected table:"), 0, 0)
        g.addWidget(self.tsel, 0, 1)
        self.tname = QLineEdit()
        self.tname.editingFinished.connect(self._rename_table)
        g.addWidget(QLabel("Table name:"), 1, 0)
        g.addWidget(self.tname, 1, 1)
        self.tfg, self.xfg = QComboBox(), QComboBox()
        for c in (self.tfg, self.xfg):
            c.addItem("PRIMARY")
            c.setEnabled(self.dialect == "mssql")
        g.addWidget(QLabel("Table File Group:"), 2, 0)
        g.addWidget(self.tfg, 2, 1)
        g.addWidget(QLabel("Text File Group:"), 3, 0)
        g.addWidget(self.xfg, 3, 1)
        box = QGroupBox("CHECK constraints for table and columns")
        bg = QGridLayout(box)
        self.csel = QComboBox()
        self.csel.currentIndexChanged.connect(lambda _i: self._show_check())
        bg.addWidget(QLabel("Selected constraint:"), 0, 0)
        bg.addWidget(self.csel, 0, 1, 1, 2)
        self.cnew, self.cdel = QPushButton("New"), QPushButton("Delete")
        self.cnew.clicked.connect(self.new_check)
        self.cdel.clicked.connect(self.delete_check)
        bg.addWidget(self.cnew, 1, 1)
        bg.addWidget(self.cdel, 1, 2)
        bg.addWidget(QLabel("Constraint expression:"), 2, 0, 1, 3)
        self.cexpr = QPlainTextEdit()
        self.cexpr.setFixedHeight(60)
        self.cexpr.textChanged.connect(self._check_edited)
        bg.addWidget(self.cexpr, 3, 0, 1, 3)
        self.cname = QLineEdit()
        self.cname.editingFinished.connect(self._check_edited)
        bg.addWidget(QLabel("Constraint name:"), 4, 0)
        bg.addWidget(self.cname, 4, 1, 1, 2)
        self.ccheck = QCheckBox("Check existing data on creation")
        self.cenf = QCheckBox("Enable constraint for INSERT and UPDATE")
        self.crepl = QCheckBox("Enable constraint for replication")
        for i, c in enumerate((self.ccheck, self.cenf, self.crepl)):
            c.toggled.connect(lambda _on: self._check_edited())
            bg.addWidget(c, 5 + i, 0, 1, 3)
        g.addWidget(box, 4, 0, 1, 2)
        g.setRowStretch(5, 1)
        self.tabs.addTab(w, "Tables")

    def table(self):
        return self.host.table(self.tsel.currentText())

    def _rename_table(self):
        t = self.table()
        new = self.tname.text().strip()
        if t is None or not new or new == t.name:
            return
        t.name = new
        self._loading = True
        self.tsel.setItemText(self.tsel.currentIndex(), new)
        self._loading = False
        self.host.changed(t)

    def _show_check(self):
        t = self.table()
        self._loading = True
        i = self.csel.currentIndex()
        ck = t.checks[i] if t is not None and 0 <= i < len(t.checks) else None
        on = ck is not None
        for w in (self.cexpr, self.cname, self.ccheck, self.cenf, self.crepl, self.cdel):
            w.setEnabled(on)
        self.cexpr.setPlainText(ck.expr if on else "")
        self.cname.setText(ck.name if on else "")
        self.ccheck.setChecked(on and ck.check_existing)
        self.cenf.setChecked(on and ck.enforce)
        self.crepl.setChecked(on and ck.replication)
        self._loading = False

    def _check_edited(self):
        if self._loading:
            return
        t = self.table()
        i = self.csel.currentIndex()
        if t is None or not 0 <= i < len(t.checks):
            return
        ck = t.checks[i]
        ck.expr = self.cexpr.toPlainText()
        name = self.cname.text().strip() or ck.name
        if name != ck.name:
            ck.name = name
            self._loading = True
            self.csel.setItemText(i, name)
            self._loading = False
        ck.check_existing, ck.enforce, ck.replication = (self.ccheck.isChecked(), self.cenf.isChecked(),
                                                          self.crepl.isChecked())
        self.host.changed(t)

    def new_check(self):
        t = self.table()
        if t is None:
            return
        n = 1
        names = {c.name.lower() for c in t.checks}
        while f"ck_{t.name}{'' if n == 1 else n}".lower() in names:
            n += 1
        ck = S.Check(f"CK_{t.name}" + ("" if n == 1 else str(n)), "")
        t.checks.append(ck)
        self.csel.addItem(ck.name)
        self.csel.setCurrentIndex(self.csel.count() - 1)
        self.host.changed(t)

    def delete_check(self):
        t = self.table()
        i = self.csel.currentIndex()
        if t is None or not 0 <= i < len(t.checks):
            return
        del t.checks[i]
        self.fill()
        self.host.changed(t)

    # -------------------------------------------------- Relationships
    def _build_rels(self):
        w = QWidget()
        v = QVBoxLayout(w)
        v.addWidget(QLabel("Selected relationship:"))
        self.rsel = QComboBox()
        self.rsel.currentIndexChanged.connect(lambda _i: self._show_rel())
        v.addWidget(self.rsel)
        self.rdel = QPushButton("Delete")
        self.rdel.clicked.connect(self.delete_rel)
        h = QHBoxLayout()
        h.addStretch()
        h.addWidget(self.rdel)
        v.addLayout(h)
        self.rel = RelationshipEditor(self.host.columns_of)
        for c in (self.rel.check, self.rel.enforce, self.rel.repl):
            c.toggled.connect(lambda _on: self._rel_edited())
        self.rel.name.editingFinished.connect(self._rel_edited)
        v.addWidget(self.rel)
        v.addStretch()
        self.tabs.addTab(w, "Relationships")

    def _rels(self):
        """the relationships the selected table takes part in: [(owner Table, ForeignKey)]"""
        t = self.table()
        out = []
        if t is None:
            return out
        for x in self.host.tables():
            for f in x.fkeys:
                if x is t or f.ref_table.lower() == t.name.lower():
                    out.append((x, f))
        return out

    def _show_rel(self):
        rels = self._rels()
        i = self.rsel.currentIndex()
        on = 0 <= i < len(rels)
        self.rel.setEnabled(on)
        self.rdel.setEnabled(on)
        self._loading = True
        if on:
            self.rel.set(rels[i][1], rels[i][0].name)
        self._loading = False

    def _rel_edited(self):
        if self._loading:
            return
        rels = self._rels()
        i = self.rsel.currentIndex()
        if not 0 <= i < len(rels):
            return
        owner, f = rels[i]
        g = self.rel.get()
        f.name, f.check_existing, f.enforce, f.replication = g.name or f.name, g.check_existing, g.enforce, g.replication
        if g.columns:
            f.columns, f.ref_columns = g.columns, g.ref_columns
        self.host.changed(owner)

    def delete_rel(self):
        rels = self._rels()
        i = self.rsel.currentIndex()
        if 0 <= i < len(rels):
            owner, f = rels[i]
            owner.fkeys.remove(f)
            self.host.changed(owner)
            self.fill()

    # -------------------------------------------------- Indexes/Keys
    def _build_indexes(self):
        w = QWidget()
        g = QGridLayout(w)
        g.addWidget(QLabel("Selected index:"), 0, 0)
        self.isel = QComboBox()
        self.isel.currentIndexChanged.connect(lambda _i: self._show_index())
        g.addWidget(self.isel, 0, 1, 1, 3)
        g.addWidget(QLabel("Type:"), 1, 0)
        self.itype = QLabel("")
        g.addWidget(self.itype, 1, 1)
        self.inew, self.idel = QPushButton("New"), QPushButton("Delete")
        self.inew.clicked.connect(self.new_index)
        self.idel.clicked.connect(self.delete_index)
        g.addWidget(self.inew, 1, 2)
        g.addWidget(self.idel, 1, 3)
        self.icols = QTableWidget(4, 1)
        self.icols.setHorizontalHeaderLabels(["Column name"])
        self.icols.horizontalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Stretch)
        self.icols.verticalHeader().hide()
        self.icols.setFixedHeight(100)
        g.addWidget(self.icols, 2, 1, 1, 3)
        g.addWidget(QLabel("Index name:"), 3, 0)
        self.iname = QLineEdit()
        self.iname.editingFinished.connect(self._index_edited)
        g.addWidget(self.iname, 3, 1, 1, 3)
        g.addWidget(QLabel("Index file group:"), 4, 0)
        self.ifg = QComboBox()
        self.ifg.addItem("PRIMARY")
        self.ifg.setEnabled(False)
        g.addWidget(self.ifg, 4, 1, 1, 3)
        box = QGroupBox("Create UNIQUE")
        box.setCheckable(True)
        self.iunique = box
        bl = QGridLayout(box)
        self.iconstraint, self.iindex = QRadioButton("Constraint"), QRadioButton("Index")
        self.iignore = QCheckBox("Ignore duplicate key")
        bl.addWidget(self.iconstraint, 0, 0)
        bl.addWidget(self.iindex, 1, 0)
        bl.addWidget(self.iignore, 1, 1)
        g.addWidget(box, 5, 0, 1, 3)
        fl = QVBoxLayout()
        fl.addWidget(QLabel("Fill factor:"))
        self.ifill = QSpinBox()
        self.ifill.setRange(0, 100)
        self.ifill.setSuffix(" %")
        fl.addWidget(self.ifill)
        self.ipad = QCheckBox("Pad Index")
        self.ipad.setEnabled(False)
        fl.addWidget(self.ipad)
        g.addLayout(fl, 5, 3)
        self.iclustered = QCheckBox("Create as CLUSTERED")
        self.istats = QCheckBox("Don't automatically recompute statistics")
        self.istats.setEnabled(False)
        g.addWidget(self.iclustered, 6, 0, 1, 4)
        g.addWidget(self.istats, 7, 0, 1, 4)
        for wdg in (self.iconstraint, self.iindex, self.iignore, self.iclustered):
            wdg.toggled.connect(lambda _on: self._index_edited())
        box.toggled.connect(lambda _on: self._index_edited())
        self.ifill.valueChanged.connect(lambda _v: self._index_edited())
        g.setRowStretch(8, 1)
        mssql = self.dialect == "mssql"
        for wdg in (self.iclustered, self.ifill, self.iignore):
            wdg.setEnabled(mssql)
        self.tabs.addTab(w, "Indexes/Keys")

    def _show_index(self):
        t = self.table()
        i = self.isel.currentIndex()
        ix = t.indexes[i] if t is not None and 0 <= i < len(t.indexes) else None
        self._loading = True
        on = ix is not None
        self.itype.setText("" if not on else "Primary key" if ix.primary else "Unique key" if ix.constraint else "Index")
        self.idel.setEnabled(on)
        self.iname.setEnabled(on)
        self.iname.setText(ix.name if on else "")
        cols = [""] + (self.host.columns_of(t.name) if t is not None else [])
        n = max(4, len(ix.columns) + 1) if on else 4
        self.icols.setRowCount(n)
        for r in range(n):
            cb = QComboBox()
            cb.addItems(cols)
            cb.setCurrentText(ix.columns[r][0] if on and r < len(ix.columns) else "")
            cb.currentTextChanged.connect(lambda _t: self._index_edited())
            cb.setEnabled(on)
            self.icols.setCellWidget(r, 0, cb)
        self.iunique.setChecked(bool(on and ix.unique))
        self.iunique.setEnabled(bool(on and not ix.primary))
        self.iconstraint.setChecked(bool(on and ix.constraint))
        self.iindex.setChecked(bool(on and not ix.constraint))
        self.iignore.setChecked(bool(on and ix.ignore_dup))
        self.iclustered.setChecked(bool(on and ix.clustered))
        self.ifill.setValue(ix.fill if on else 0)
        self._loading = False

    def _index_edited(self):
        if self._loading:
            return
        t = self.table()
        i = self.isel.currentIndex()
        if t is None or not 0 <= i < len(t.indexes):
            return
        ix = t.indexes[i]
        name = self.iname.text().strip()
        if name and name != ix.name:
            ix.name = name
            self._loading = True
            self.isel.setItemText(i, name)
            self._loading = False
        cols = []
        for r in range(self.icols.rowCount()):
            cb = self.icols.cellWidget(r, 0)
            if cb is not None and cb.currentText():
                desc = next((d for c, d in ix.columns if c == cb.currentText()), False)
                cols.append((cb.currentText(), desc))
        if cols:
            ix.columns = cols
        if not ix.primary:
            ix.unique = self.iunique.isChecked()
            ix.constraint = ix.unique and self.iconstraint.isChecked()
        ix.ignore_dup, ix.clustered, ix.fill = self.iignore.isChecked(), self.iclustered.isChecked(), self.ifill.value()
        if ix.clustered:                        # (one clustered index a table)
            for other in t.indexes:
                if other is not ix:
                    other.clustered = False
        self.itype.setText("Primary key" if ix.primary else "Unique key" if ix.constraint else "Index")
        self.host.changed(t)

    def new_index(self):
        t = self.table()
        if t is None:
            return
        n = 1
        names = {i.name.lower() for i in t.indexes}
        while f"ix_{t.name}{'' if n == 1 else n}".lower() in names:
            n += 1
        cols = self.host.columns_of(t.name)
        ix = S.Index(f"IX_{t.name}" + ("" if n == 1 else str(n)), [(cols[0], False)] if cols else [])
        t.indexes.append(ix)
        self.fill()
        self.isel.setCurrentIndex(len(t.indexes) - 1)
        self.host.changed(t)

    def delete_index(self):
        t = self.table()
        i = self.isel.currentIndex()
        if t is None or not 0 <= i < len(t.indexes):
            return
        del t.indexes[i]
        self.fill()
        self.host.changed(t)

    # -------------------------------------------------- all again
    def fill(self):
        if self._loading:
            return
        t = self.table()
        self._loading = True
        self.tname.setText(t.name if t else "")
        self.csel.clear()
        if t is not None:
            self.csel.addItems([c.name for c in t.checks])
        on = S.CHECKS.get(self.dialect, False)
        self.cnew.setEnabled(on and t is not None)
        self.rsel.clear()
        self.rsel.addItems([f.name for _o, f in self._rels()])
        self.isel.clear()
        if t is not None:
            self.isel.addItems([i.name for i in t.indexes])
        self._loading = False
        self._show_check()
        self._show_rel()
        self._show_index()
