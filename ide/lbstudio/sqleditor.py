"""The SQL editor of the Visual Database Tools (phase 32, VB6 oracle VB-TESTS/DEV-32 sp32 / tr32): New Stored Procedure,
New Trigger and the Design of a procedure or a trigger. Its toolbar: New Stored Procedure (New Trigger), Open Text
File, Save To Database, Save As Text | Print | Find | Cut, Copy, Paste | Debug (procedures of SQL Server: the T-SQL Debugger,
Phase 64) or Run (the procedures of the other databases). The keywords dark red, comments green, numbers and
operators blue; Line: n Column: n in the status bar."""
import re

from PyQt6.QtCore import Qt, QRegularExpression
from PyQt6.QtGui import QColor, QFont, QSyntaxHighlighter, QTextCharFormat, QTextDocument, QAction, QIcon, QKeySequence
from PyQt6.QtWidgets import (QWidget, QVBoxLayout, QHBoxLayout, QToolBar, QPlainTextEdit, QLabel, QFileDialog,
                             QInputDialog, QDialog, QTableWidget, QTableWidgetItem, QPushButton, QHeaderView, QStyle,
                             QStatusBar)

from . import dbschema as S
from . import vdtdialogs as V

KEYWORDS = ("add all alter and any as asc authorization backup begin between break browse bulk by cascade case check "
            "checkpoint close clustered coalesce collate column commit compute constraint contains continue convert "
            "create cross current cursor database dbcc deallocate declare default delete deny desc disk distinct "
            "distributed double drop dump else end errlvl escape except exec execute exists exit fetch file "
            "fillfactor for foreign freetext from full function goto grant group having holdlock identity "
            "identity_insert identitycol if in index inner insert intersect into is join key kill left like lineno "
            "load national nocheck nonclustered not null nullif of off offsets on open opendatasource openquery "
            "openrowset openxml option or order outer output over percent plan precision primary print proc "
            "procedure public raiserror read readtext reconfigure references replication restore restrict return "
            "revoke right rollback rowcount rowguidcol rule save schema select session_user set setuser shutdown "
            "some statistics system_user table textsize then to top tran transaction trigger truncate tsequal union "
            "unique update updatetext use user values varying view waitfor when where while with writetext after "
            "before each row returns language replace instead limit parameters").split()


class SqlHighlighter(QSyntaxHighlighter):
    def __init__(self, doc):
        super().__init__(doc)
        self.kw = QTextCharFormat()
        self.kw.setForeground(QColor("#a00000"))
        self.cm = QTextCharFormat()
        self.cm.setForeground(QColor("#008000"))
        self.num = QTextCharFormat()
        self.num.setForeground(QColor("#0000ff"))
        self.op = QTextCharFormat()
        self.op.setForeground(QColor("#0080ff"))
        self.st = QTextCharFormat()
        self.st.setForeground(QColor("#ff0000"))
        self.re_kw = QRegularExpression(r"\b(" + "|".join(KEYWORDS) + r")\b",
                                        QRegularExpression.PatternOption.CaseInsensitiveOption)
        self.re_num = QRegularExpression(r"\b\d+(\.\d+)?\b")
        self.re_op = QRegularExpression(r"[=<>!+\-*/%]+")
        self.re_str = QRegularExpression(r"'[^']*'?")
        self.re_line = QRegularExpression(r"--[^\n]*")

    def highlightBlock(self, text):
        for rx, f in ((self.re_kw, self.kw), (self.re_num, self.num), (self.re_op, self.op), (self.re_str, self.st),
                      (self.re_line, self.cm)):
            it = rx.globalMatch(text)
            while it.hasNext():
                m = it.next()
                self.setFormat(m.capturedStart(), m.capturedLength(), f)
        # /* comments */, over lines
        self.setCurrentBlockState(0)
        start = 0 if self.previousBlockState() == 1 else text.find("/*")
        while start >= 0:
            end = text.find("*/", start + (0 if self.previousBlockState() == 1 and start == 0 else 2))
            if end < 0:
                self.setCurrentBlockState(1)
                self.setFormat(start, len(text) - start, self.cm)
                break
            self.setFormat(start, end + 2 - start, self.cm)
            start = text.find("/*", end + 2)


def _icon(w, sp):
    return w.style().standardIcon(sp)


class SqlEditor(QWidget):
    """kind: "procedure" or "trigger"; name None: a new one (its template)"""

    def __init__(self, main, conn, kind, name=None, table=None, text=None, folder=None):
        super().__init__()
        self.main, self.conn, self.dialect = main, conn, conn.dialect
        self.kind, self.name, self.table = kind, name, table
        self.folder = folder
        self.quiet = False
        v = QVBoxLayout(self)
        v.setContentsMargins(0, 0, 0, 0)
        v.setSpacing(0)
        tb = QToolBar()
        st = QStyle.StandardPixmap
        self.a_new = tb.addAction(_icon(self, st.SP_FileIcon), "New Stored Procedure" if kind == "procedure" else
                                  "New Trigger", self.new)
        self.a_open = tb.addAction(_icon(self, st.SP_DialogOpenButton), "Open Text File", self.open_text)
        self.a_db = tb.addAction(_icon(self, st.SP_DriveHDIcon), "Save To Database", self.save)
        self.a_text = tb.addAction(_icon(self, st.SP_DialogSaveButton), "Save As Text", self.save_text)
        tb.addSeparator()
        self.a_print = tb.addAction(_icon(self, st.SP_FileDialogDetailedView), "Print", self.print_text)
        tb.addSeparator()
        self.a_find = tb.addAction(_icon(self, st.SP_FileDialogContentsView), "Find", self.find)
        tb.addSeparator()
        self.a_cut = tb.addAction(QIcon.fromTheme("edit-cut"), "Cut", lambda: self.edit.cut())
        self.a_copy = tb.addAction(QIcon.fromTheme("edit-copy"), "Copy", lambda: self.edit.copy())
        self.a_paste = tb.addAction(QIcon.fromTheme("edit-paste"), "Paste", lambda: self.edit.paste())
        self.a_run = self.a_debug = None
        if kind == "procedure" and self.dialect == "mssql":     # VB6: Debug, the T-SQL Debugger (Phase 64)
            tb.addSeparator()
            from .tsqlwin import tsql_icon
            self.a_debug = tb.addAction(tsql_icon(16), "Debug", self.debug)
        elif kind == "procedure":
            tb.addSeparator()
            self.a_run = tb.addAction(_icon(self, st.SP_MediaPlay), "Run", self.run)
        v.addWidget(tb)
        self.toolbar = tb
        self.edit = QPlainTextEdit()
        f = QFont(self.font())                  # (VB6: the font of the dialogs, not a fixed one - DEV-32 sp32)
        self.edit.setFont(f)
        self.edit.setTabStopDistance(self.edit.fontMetrics().horizontalAdvance(" ") * 8)
        self.edit.setLineWrapMode(QPlainTextEdit.LineWrapMode.NoWrap)
        self.hl = SqlHighlighter(self.edit.document())
        v.addWidget(self.edit, 1)
        self.status = QStatusBar()
        self.pos_label = QLabel("")
        self.status.addWidget(self.pos_label, 1)
        for t in ("NUM", "CAPS", "INS"):
            lab = QLabel(t)
            lab.setMinimumWidth(80)
            self.status.addPermanentWidget(lab)
        v.addWidget(self.status)
        self.edit.cursorPositionChanged.connect(self._pos)
        if text is None:
            text = self._template() if name is None else self.definition()
        self.edit.setPlainText(text)
        self.edit.document().setModified(False)
        self.saved_name = name

    # ---------------------------------------------------------------- the text
    @property
    def title(self):
        if self.saved_name is None:
            return "New Stored Procedure:" if self.kind == "procedure" else "New Trigger:"
        return f"Design: {self.saved_name}"

    @property
    def vdt_name(self):
        return self.saved_name or ("StoredProcedure1" if self.kind == "procedure" else "Trigger1")

    def _template(self):
        if self.kind == "procedure":
            return S.sp_template(self.dialect, self._free_name("StoredProcedure"))
        return S.trigger_template(self.dialect, self._free_name(f"{self.table}_Trigger"), self.table,
                                  getattr(self, "owner", "dbo"))

    def _free_name(self, base):
        """the first number free among the open windows (VB6: Books_Trigger2 with Books_Trigger1 open)"""
        used = set()
        for w in getattr(self.main, "vdt_windows", lambda: [])():
            if isinstance(w, SqlEditor) and w is not self:
                used.add((S.object_name(w.edit.toPlainText()) or "").lower())
        n = 1
        while f"{base}{n}".lower() in used:
            n += 1
        return f"{base}{n}"

    def definition(self):
        """the text of a procedure / trigger of the database (Design; SQL Server: CREATE as Alter, VB6)"""
        d, n = self.dialect, self.name
        try:
            if d == "mssql":
                rows = self.conn.run(f"SELECT c.text FROM syscomments c WHERE c.id = OBJECT_ID({S.sql_str(n)}) "
                                     "ORDER BY c.colid")
                return S.as_alter("".join(S._v(r[0]) for r in rows))
            if d == "sqlite":
                rows = self.conn.run(f"SELECT sql FROM sqlite_master WHERE name = {S.sql_str(n)}")
                return S._v(rows[0][0]) if rows else ""
            if d == "mysql":
                if self.kind == "trigger":
                    t = self.conn.table(self.table)
                    return next((x for k, x in t.triggers if k.lower() == n.lower()), "")
                rows = self.conn.run(f"SHOW CREATE PROCEDURE {S.q(d, n)}")
                return S._v(rows[0][2]) if rows else ""
            if d == "pg":
                if self.kind == "trigger":
                    rows = self.conn.run(f"SELECT pg_get_triggerdef(oid) FROM pg_trigger WHERE tgname = {S.sql_str(n)}")
                else:
                    rows = self.conn.run(f"SELECT pg_get_functiondef({S.sql_str(n)}::regproc)")
                return S._v(rows[0][0]) if rows else ""
            if d == "jet":
                rows = self.conn.run(f"SELECT sql FROM MSysLB_Queries WHERE name = {S.sql_str(n)}")
                return S._v(rows[0][0]).replace("\r\n", "\n") if rows else ""
        except Exception as e:                  # noqa: BLE001
            V.tell(self, str(e), "Data View")
        return ""

    def _pos(self):
        c = self.edit.textCursor()
        self.pos_label.setText(f"Line: {c.blockNumber() + 1} Column: {c.positionInBlock() + 1}")

    # ---------------------------------------------------------------- the commands
    def new(self):
        """New Stored Procedure / New Trigger: another window"""
        w = SqlEditor(self.main, type(self.conn)(self.conn.connect), self.kind, table=self.table, folder=self.folder)
        if hasattr(self.main, "add_query_window"):
            self.main.add_query_window(w)
        return w

    def open_text(self, path=None):
        if path is None:
            path, _f = QFileDialog.getOpenFileName(self, "Open Text File", self.folder or "",
                                                   "Text Files (*.txt);;SQL Files (*.sql);;All Files (*)")
        if not path:
            return
        data = open(path, "rb").read()
        try:
            text = data.decode("utf-8")
        except UnicodeDecodeError:
            text = data.decode("cp1252", "replace")
        self.edit.setPlainText(text.replace("\r\n", "\n"))
        self.edit.document().setModified(True)

    def save_text(self, path=None):
        """Save As Text: the text, CR LF (VB6)"""
        if path is None:
            path, _f = QFileDialog.getSaveFileName(self, "Save As text", self.folder or "", "Text Files (*.txt)")
        if not path:
            return None
        V.write_script(path, self.edit.toPlainText().replace("\n", "\r\n") + "\r\n")
        return path

    def save(self):
        """Save To Database: the text run (a changed name or a new object: CREATE; SQL Server keeps Alter)"""
        text = self.edit.toPlainText().strip()
        if not text:
            return False
        name = S.object_name(text) or self.saved_name
        stmts = []
        d = self.dialect
        if d == "jet":
            return self._save_jet(text, name)
        if self.saved_name is not None and d != "mssql":
            drop = {"procedure": {"mysql": f"DROP PROCEDURE IF EXISTS {S.q(d, self.saved_name)}",
                                  "pg": None},
                    "trigger": {"sqlite": f"DROP TRIGGER IF EXISTS {S.q(d, self.saved_name)}",
                                "mysql": f"DROP TRIGGER IF EXISTS {S.q(d, self.saved_name)}",
                                "pg": f"DROP TRIGGER IF EXISTS {S.q(d, self.saved_name)} ON {S.q(d, self.table or '')}"}}
            sql = drop[self.kind].get(d)
            if sql:
                stmts.append(sql)
            if d == "pg" and self.kind == "procedure":
                text = re.sub(r"(?is)^\s*create\s+(?!or\s+replace)", "CREATE OR REPLACE ", text, count=1)
        if d == "mssql" and self.saved_name is not None and name and name.lower() != self.saved_name.lower():
            text = re.sub(r"(?is)^(\s*)alter\b", r"\1CREATE", text, count=1)
        stmts.append(text)
        try:
            for s in stmts:
                self.conn.execute(s)
        except Exception as e:                  # noqa: BLE001
            V.tell(self, str(e), "Data View")
            return False
        self.saved_name = name
        if d == "mssql":                        # (the next Save To Database: Alter, as Design shows it)
            new = S.as_alter(text)
            if new != text:
                c = self.edit.textCursor().position()
                self.edit.setPlainText(new)
                cur = self.edit.textCursor()
                cur.setPosition(min(c, len(new)))
                self.edit.setTextCursor(cur)
        self.edit.document().setModified(False)
        self._refresh()
        return True

    def _save_jet(self, text, name):
        """Jet: a query (a stored procedure is a QueryDef of the database)"""
        if not name:
            name = self.saved_name or V.ask_name(self, "Save As", "Name of the query:", "Query1")
            if not name:
                return False
        try:
            from . import rtobj
            srv = rtobj.Server()
            e = srv.create("DAO.DBEngine.36")
            path = re.search(r"(?i)data source\s*=\s*([^;]+)", self.conn.connect)
            db = e.call("OpenDatabase", path.group(1).strip() if path else "")
            try:
                db.call("QueryDefs").call("Delete", self.saved_name or name)
            except rtobj.RtError:
                pass
            db.call("CreateQueryDef", name, text)
            db.call("Close")
            srv.close()
        except Exception as e:                  # noqa: BLE001
            V.tell(self, str(e), "Data View")
            return False
        self.saved_name = name
        self.edit.document().setModified(False)
        self._refresh()
        return True

    def _refresh(self):
        dv = getattr(self.main, "dataview", None)
        if dv is not None:
            from . import dbinfo
            dbinfo.forget()
            dv.fill()
        sw = self.parentWidget()
        if sw is not None and hasattr(sw, "setWindowTitle"):
            sw.setWindowTitle(self.title)

    def find(self):
        text, ok = QInputDialog.getText(self, "Find", "Find what:")
        if ok and text:
            if not self.edit.find(text):
                c = self.edit.textCursor()
                c.movePosition(c.MoveOperation.Start)
                self.edit.setTextCursor(c)
                self.edit.find(text)

    def print_text(self):
        from PyQt6.QtPrintSupport import QPrinter, QPrintDialog
        p = QPrinter()
        if QPrintDialog(p, self).exec():
            self.edit.print(p)

    def params(self):
        return S.procedure_params(self.dialect, self.edit.toPlainText())

    def debug(self, values=None):
        """Debug (SQL Server): the procedure saved, then the T-SQL Debugger on it (its parameters asked)"""
        if self.edit.document().isModified() or self.saved_name is None:
            if not self.save():
                return None
        from .tsqlwin import debug_procedure
        return debug_procedure(self.main, self.conn.connect, self.saved_name, parent=self, values=values,
                               ask=values is None)

    def run(self, values=None):
        """Run: the procedure saved, its parameters asked, the rows it gives shown"""
        if self.edit.document().isModified() or self.saved_name is None:
            if not self.save():
                return None
        ps = [p for p in self.params()]
        if values is None and ps:
            d = ParamsDialog(self, ps)
            if not d.exec():
                return None
            values = d.values()
        sql = S.call_sql(self.dialect, self.saved_name, ps, values or [], getattr(self, "owner", "dbo"))
        try:
            rows = self.conn.run(sql)
            cols = self._columns(sql)
        except Exception as e:                  # noqa: BLE001
            V.tell(self, str(e), "Data View")
            return None
        w = RunResults(self.saved_name, sql, cols, rows)
        self.last_run = w
        if hasattr(self.main, "add_query_window") and not self.quiet:
            self.main.add_query_window(w)
        return w

    def _columns(self, sql):
        from . import dbinfo
        try:
            cols, _rows, _m = dbinfo.ado_query(self.conn.connect, sql, 0)
            return [c for c, _t in cols]
        except dbinfo.AdoError:
            return []

    def can_close(self):
        if not self.edit.document().isModified() or self.quiet:
            return True
        a = V.ask(self, "Save changes to Database?")
        if a == "Cancel":
            return False
        if a == "Yes":
            return self.save()
        return True


class ParamsDialog(QDialog):
    """Run: the values of the parameters"""

    def __init__(self, parent, params):
        super().__init__(parent)
        self.setWindowTitle("Run Stored Procedure")
        v = QVBoxLayout(self)
        self.grid = QTableWidget(len(params), 3)
        self.grid.setHorizontalHeaderLabels(["Name", "Data Type", "Value"])
        self.grid.horizontalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Stretch)
        for r, (n, t, out) in enumerate(params):
            for c, x in enumerate((n, t)):
                it = QTableWidgetItem(x + (" OUTPUT" if c == 1 and out else ""))
                it.setFlags(Qt.ItemFlag.ItemIsEnabled)
                self.grid.setItem(r, c, it)
            self.grid.setItem(r, 2, QTableWidgetItem(""))
        v.addWidget(self.grid)
        h = QHBoxLayout()
        h.addStretch()
        ok, cancel = QPushButton("OK"), QPushButton("Cancel")
        ok.clicked.connect(self.accept)
        cancel.clicked.connect(self.reject)
        h.addWidget(ok)
        h.addWidget(cancel)
        v.addLayout(h)

    def values(self):
        return [self.grid.item(r, 2).text() for r in range(self.grid.rowCount())]


class RunResults(QWidget):
    """the rows a procedure gave ("Run: <name>")"""

    def __init__(self, name, sql, cols, rows):
        super().__init__()
        self.title = f"Run: {name}"
        v = QVBoxLayout(self)
        v.setContentsMargins(0, 0, 0, 0)
        v.addWidget(QLabel(sql))
        n = max([len(r) for r in rows] + [len(cols)])
        self.grid = QTableWidget(len(rows), n)
        if cols:
            self.grid.setHorizontalHeaderLabels(cols + [""] * (n - len(cols)))
        for r, row in enumerate(rows):
            for c, x in enumerate(row):
                self.grid.setItem(r, c, QTableWidgetItem("<NULL>" if x is None else str(x)))
        v.addWidget(self.grid, 1)
        self.rows = rows

    def can_close(self):
        return True
