"""The windows of the T-SQL Debugger (Phase 64, VB6 oracle VB-TESTS/DEV-64): the debugger itself ("T-SQL Debugger":
File, Edit, Debug, View, Options, Help; the procedure combo and the toolbar; the code with its breakpoints and the
statement that runs next; Local Variables, Global Variables, the output; the status bar "Waiting for user input" |
"Connected" | "AutoRollback Mode"), Add-Ins > T-SQL Debugger... ("Visual Basic Batch T-SQL Debugger": Settings,
Stored Procedure, Batch Query), Tools > T-SQL Debugging Options... and "Enter Unassigned Parameters". The engine is
tsqldbg.py."""
import os
import re

from PyQt6.QtCore import Qt, QRect, QSize, QPoint, QRegularExpression
from PyQt6.QtGui import QAction, QColor, QFont, QKeySequence, QPainter, QPixmap, QIcon, QPolygon, QTextCursor, \
    QTextFormat, QSyntaxHighlighter, QTextCharFormat, QFontDatabase
from PyQt6.QtWidgets import (QMainWindow, QWidget, QVBoxLayout, QHBoxLayout, QGridLayout, QSplitter, QPlainTextEdit,
                             QTableWidget, QTableWidgetItem, QHeaderView, QLabel, QComboBox, QToolBar, QStatusBar,
                             QDialog, QPushButton, QTabWidget, QLineEdit, QListWidget, QCheckBox, QInputDialog,
                             QMessageBox, QFontDialog, QColorDialog, QTextEdit)

from . import tsqldbg as D

TITLE = "T-SQL Debugger"
BATCH_TITLE = "Visual Basic Batch T-SQL Debugger"
ST_WAIT = "Waiting for user input"
ST_EXEC = "Executing Query"
ST_STEP = "Processing Step Request"
ST_DONE = "Query Complete.  Select restart or exit to return to LinBASIC Studio."
ST_CANCEL = "Debugging session canceled."
NOT_DEBUGGING = "Invalid value or not debugging"
PARAMS_TEXT = "Please replace any parameter markers ( ? ) with their actual values so the query can be executed."
KEYWORDS = ("add all alter and any as asc begin between break by cascade case check checkpoint close clustered "
            "commit compute constraint continue convert create cross current cursor database deallocate declare "
            "default delete desc distinct drop else end exec execute exists exit fetch for foreign from goto grant "
            "group having holdlock identity if in index inner insert into is join key left like nocount not null "
            "of off on open option or order outer output print proc procedure raiserror return rollback rowcount "
            "save select set table then to tran transaction truncate union unique update values view when where "
            "while with int smallint tinyint bigint varchar char nvarchar nchar text ntext datetime smalldatetime "
            "money smallmoney decimal numeric float real bit binary varbinary image uniqueidentifier").split()


def tsql_icon(size=16):
    """the picture of the T-SQL Debugger's command (a database page with a lightning bolt, our own drawing)"""
    pm = QPixmap(size, size)
    pm.fill(Qt.GlobalColor.transparent)
    p = QPainter(pm)
    s = size / 16
    p.setPen(QColor(0, 0, 0))
    p.setBrush(QColor(255, 255, 255))
    p.drawRect(int(2 * s), int(1 * s), int(10 * s), int(13 * s))
    p.setPen(Qt.PenStyle.NoPen)
    p.setBrush(QColor(255, 200, 0))
    p.drawPolygon(QPolygon([v for v in (QPoint(int(9 * s), int(2 * s)), QPoint(int(5 * s), int(9 * s)),
                                        QPoint(int(8 * s), int(9 * s)), QPoint(int(6 * s), int(15 * s)),
                                        QPoint(int(12 * s), int(7 * s)), QPoint(int(9 * s), int(7 * s)),
                                        QPoint(int(11 * s), int(2 * s)))]))
    p.end()
    return QIcon(pm)



def _bar_icon(kind):
    """the pictures of the debugger's toolbar (our own drawings)"""
    pm = QPixmap(16, 16)
    pm.fill(Qt.GlobalColor.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.RenderHint.Antialiasing)
    blue, black, red = QColor(0, 0, 160), QColor(0, 0, 0), QColor(200, 0, 0)
    p.setPen(black)
    if kind == "go":
        for y in (3, 6, 9, 12):
            p.drawLine(2, y, 9, y)
        p.setBrush(blue)
        p.drawPolygon(QPolygon([QPoint(11, 4), QPoint(15, 9), QPoint(11, 14)]))
    elif kind in ("bp", "clear"):
        p.setBrush(QColor(240, 200, 160))
        p.drawEllipse(3, 3, 9, 9)
        if kind == "clear":
            p.setPen(red)
            p.drawLine(2, 2, 14, 14)
    elif kind in ("into", "over", "cursor"):
        p.setFont(QFont("Sans", 8, QFont.Weight.Bold))
        p.drawText(QRect(0, 0, 16, 16), Qt.AlignmentFlag.AlignCenter, "{}")
        p.setPen(blue)
        if kind == "into":
            p.drawLine(8, 1, 8, 9)
            p.drawLine(6, 7, 8, 9)
            p.drawLine(10, 7, 8, 9)
        elif kind == "over":
            p.drawArc(3, 0, 10, 8, 0, 180 * 16)
            p.drawLine(13, 4, 11, 2)
        else:
            p.drawText(QRect(0, 0, 6, 8), Qt.AlignmentFlag.AlignCenter, "*")
    elif kind == "help":
        p.setFont(QFont("Sans", 10, QFont.Weight.Bold))
        p.drawText(QRect(0, 0, 16, 16), Qt.AlignmentFlag.AlignCenter, "?")
    p.end()
    return QIcon(pm)


class CodeHighlighter(QSyntaxHighlighter):
    """VB6's debugger: keywords blue, strings red, numbers and operators orange"""

    def __init__(self, doc, colors):
        super().__init__(doc)
        self.colors = colors
        self.re_kw = QRegularExpression(r"\b(" + "|".join(KEYWORDS) + r")\b",
                                        QRegularExpression.PatternOption.CaseInsensitiveOption)
        self.re_num = QRegularExpression(r"\b\d+(\.\d+)?\b|[=<>!+\-*/%(),]")
        self.re_str = QRegularExpression(r"N?'[^']*'?")
        self.re_cm = QRegularExpression(r"--[^\n]*")

    def highlightBlock(self, text):
        for rx, key in ((self.re_kw, "keyword"), (self.re_num, "number"), (self.re_str, "string"),
                        (self.re_cm, "comment")):
            f = QTextCharFormat()
            f.setForeground(QColor(self.colors[key]))
            it = rx.globalMatch(text)
            while it.hasNext():
                m = it.next()
                self.setFormat(m.capturedStart(), m.capturedLength(), f)


class Margin(QWidget):
    """the grey margin of the code: the breakpoints (red dots) and the statement that runs next (a yellow arrow)"""

    def __init__(self, win):
        super().__init__(win.code)
        self.win = win

    def sizeHint(self):
        return QSize(18, 0)

    def paintEvent(self, ev):
        p = QPainter(self)
        p.fillRect(ev.rect(), QColor(236, 233, 216))
        code = self.win.code
        block = code.firstVisibleBlock()
        top = round(code.blockBoundingGeometry(block).translated(code.contentOffset()).top())
        h = round(code.blockBoundingRect(block).height())
        bps = self.win.bp_lines()
        cur = self.win.current_line()
        while block.isValid() and top <= ev.rect().bottom():
            line = block.blockNumber() + 1
            if line in bps:
                p.setBrush(QColor(128, 0, 0))
                p.setPen(Qt.PenStyle.NoPen)
                d = min(h, 12) - 2
                p.drawEllipse(3, top + (h - d) // 2, d, d)
            if line == cur:
                p.setBrush(QColor(255, 255, 0))
                p.setPen(QColor(0, 0, 0))
                m = top + h // 2
                p.drawPolygon(QPolygon([QPoint(2, m - 3), QPoint(9, m - 3), QPoint(9, m - 6), QPoint(15, m),
                                        QPoint(9, m + 6), QPoint(9, m + 3), QPoint(2, m + 3)]))
            block = block.next()
            top += h

    def mousePressEvent(self, ev):
        c = self.win.code.cursorForPosition(QPoint(0, int(ev.position().y())))
        self.win.toggle_breakpoint(c.blockNumber() + 1)


class DebuggerWindow(QMainWindow):
    """the T-SQL Debugger (one session): open with a procedure (and the values of its parameters) or a batch"""

    def __init__(self, main, connect, proc=None, values=None, batch=None, executor=None, safe=None, runtime=False,
                 session=None, go=None):
        super().__init__(main if isinstance(main, QWidget) else None)
        self.setWindowFlag(Qt.WindowType.Window, True)
        self.main = main
        S = getattr(main, "S", None)
        self.S = S if S is not None else {}
        self.connect, self.proc_name, self.values, self.batch_text = connect, proc, values, batch
        self.ex = executor
        self.force_safe = safe
        self.runtime = runtime                  # 64d: a program's call (VB6: "Runtime Mode", no output of its own)
        self.sdi_error = None                   # (why the server mode did not start, in "auto")
        self.on_finished = None                 # (a call of the program: it goes on when the debugging ends)
        self.pre_session = session              # (Phase 64 part 4) the program's own call, SQL Server debugging it
        self.go_fn = go                         # ... what lets the program run its call (the runtime's sqlgo sdi)
        self.session = None
        self.view_proc = None                   # the procedure shown (the combo)
        self.view_level = None                  # a frame of the Call Stack shown
        self.colors = {"keyword": "#0000c0", "string": "#ff0000", "number": "#ff8000", "comment": "#008000",
                       "current": "#00ffff", "breakpoint": "#800000"}   # (VB6: the next statement on cyan)
        self.colors.update(self.S.get("tsql_colors", {}) if hasattr(self.S, "get") else {})
        self.setWindowTitle(TITLE)
        self.setWindowIcon(tsql_icon(32))
        self.resize(620, 470)
        self._build()
        self.start()

    # ------------------------------------------------------------------ the window
    def _build(self):
        mb = self.menuBar()
        m = mb.addMenu("&File")
        self.a_exit = m.addAction("E&xit", self.close)
        m = mb.addMenu("&Edit")
        self.a_clear = m.addAction("ClearAll Breakpoints", self.clear_breakpoints)
        self.a_clear.setShortcut(QKeySequence("Ctrl+Shift+F9"))
        self.a_toggle = m.addAction("Toggle Breakpoint", lambda: self.toggle_breakpoint())
        self.a_toggle.setShortcut(QKeySequence("F9"))
        m.addSeparator()
        self.a_watch = m.addAction("Add Watch...", self.add_watch)
        m = mb.addMenu("&Debug")
        self.a_go = m.addAction("&Go", self.go)
        self.a_go.setShortcut(QKeySequence("F5"))
        self.a_stop = m.addAction("Stop &Debugging", self.stop)
        self.a_stop.setShortcut(QKeySequence("Alt+F5"))
        self.a_restart = m.addAction("&Restart", self.restart)
        self.a_restart.setShortcut(QKeySequence("Shift+F5"))
        m.addSeparator()
        self.a_step = m.addAction("&Step", self.step_into)
        self.a_step.setShortcut(QKeySequence("F8"))
        self.a_over = QAction("Step Over", self)
        self.a_over.setShortcut(QKeySequence("Shift+F8"))
        self.a_over.triggered.connect(self.step_over)
        self.addAction(self.a_over)
        self.a_cursor = m.addAction("Run to &Cursor", self.run_to_cursor)
        self.a_cursor.setShortcut(QKeySequence("Ctrl+F8"))
        m = mb.addMenu("&View")
        self.a_output = m.addAction("&Output Window")
        self.a_output.setCheckable(True)
        self.a_output.setChecked(True)
        self.a_output.toggled.connect(lambda on: self.output.setVisible(on))
        self.a_dump = m.addAction("&Temp Table Dump", self.temp_table_dump)
        self.a_stack = m.addAction("&Call Stack", self.call_stack)
        m = mb.addMenu("&Options")
        m.addAction("&Font...", self.choose_font)
        cm = m.addMenu("&Colors")
        for key, text in (("keyword", "&Keywords..."), ("string", "&Strings..."), ("number", "&Numbers and Operators..."),
                          ("comment", "&Comments...")):
            cm.addAction(text, lambda k=key: self.choose_color(k))
        self.a_safe = m.addAction("Safe (AutoRollback) &Mode")
        self.a_safe.setCheckable(True)
        self.a_safe.setChecked(bool(self.S.get("tsql_safe", True)) if hasattr(self.S, "get") else True)
        self.a_safe.toggled.connect(self._safe_changed)
        m = mb.addMenu("&Help")
        m.addAction("&About T-SQL Debugging", self.about)

        tb = QToolBar()
        tb.setMovable(False)
        tb.setIconSize(QSize(16, 16))
        self.combo = QComboBox()
        self.combo.setMinimumWidth(140)
        self.combo.activated.connect(lambda _i: self.show_proc(self.combo.currentText()))
        tb.addWidget(self.combo)
        tb.addSeparator()
        for a, icon, tip in ((self.a_go, "go", "Go"), (self.a_toggle, "bp", "Toggle Breakpoint"),
                             (self.a_clear, "clear", "ClearAll Breakpoints")):
            a.setIcon(_bar_icon(icon))
            a.setToolTip(tip)
            tb.addAction(a)
        tb.addSeparator()
        self.a_step.setIcon(_bar_icon("into"))
        self.a_step.setToolTip("Step Into")
        self.a_over.setIcon(_bar_icon("over"))
        self.a_cursor.setIcon(_bar_icon("cursor"))
        for a in (self.a_step, self.a_over, self.a_cursor):
            tb.addAction(a)
        tb.addSeparator()
        tb.addAction(_bar_icon("help"), "Help", self.about)
        self.addToolBar(tb)
        self.toolbar = tb

        sp = QSplitter(Qt.Orientation.Vertical)
        self.code = QPlainTextEdit()
        self.code.setReadOnly(True)
        self.code.setLineWrapMode(QPlainTextEdit.LineWrapMode.NoWrap)
        f = QFontDatabase.systemFont(QFontDatabase.SystemFont.FixedFont)
        fs = self.S.get("tsql_font", "") if hasattr(self.S, "get") else ""
        if fs:
            f.fromString(fs)
        self.code.setFont(f)
        self.code.setTabStopDistance(self.code.fontMetrics().horizontalAdvance(" ") * 4)
        self.hl = CodeHighlighter(self.code.document(), self.colors)
        self.margin = Margin(self)
        self.code.setViewportMargins(18, 0, 0, 0)
        self.code.updateRequest.connect(lambda *_: self.margin.update())
        sp.addWidget(self.code)
        mid = QSplitter(Qt.Orientation.Horizontal)
        self.locals = self._grid("Local Variables", editable_col=1)
        self.globals = self._grid("Global Variables", editable_col=0)
        self.locals_tbl.itemChanged.connect(self._local_edited)
        self.globals_tbl.itemChanged.connect(self._global_edited)
        mid.addWidget(self.locals)
        mid.addWidget(self.globals)
        sp.addWidget(mid)
        self.output = QPlainTextEdit()
        self.output.setReadOnly(True)
        self.output.setFont(f)
        self.output.setLineWrapMode(QPlainTextEdit.LineWrapMode.NoWrap)
        sp.addWidget(self.output)
        sp.setSizes([260, 100, 90])
        self.setCentralWidget(sp)
        st = QStatusBar()
        self.st_msg = QLabel(ST_WAIT)
        self.st_conn = QLabel("")
        self.st_mode = QLabel("")
        st.addWidget(self.st_msg, 3)
        st.addPermanentWidget(self.st_conn, 1)
        st.addPermanentWidget(self.st_mode, 1)
        self.setStatusBar(st)
        self._add_global_row("")
        self.resizeEvent(None)

    def resizeEvent(self, ev):
        if ev is not None:
            super().resizeEvent(ev)
        cr = self.code.contentsRect()
        self.margin.setGeometry(QRect(cr.left(), cr.top(), 18, cr.height()))

    def _grid(self, title, editable_col):
        w = QWidget()
        v = QVBoxLayout(w)
        v.setContentsMargins(0, 0, 0, 0)
        v.setSpacing(0)
        lab = QLabel(title)
        lab.setStyleSheet("background: #7a96df; color: white; padding: 1px 3px;")
        v.addWidget(lab)
        t = QTableWidget(0, 2)
        t.setHorizontalHeaderLabels(["Name", "Value"])
        t.verticalHeader().hide()
        t.horizontalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Interactive)
        t.horizontalHeader().setStretchLastSection(True)
        t.editable_col = editable_col
        v.addWidget(t)
        if title.startswith("Local"):
            self.locals_tbl = t
        else:
            self.globals_tbl = t
        return w

    # ------------------------------------------------------------------ the session
    def start(self):
        self.output.clear()
        self._status(ST_EXEC)
        if self.pre_session is not None:
            return self._start_attached()
        try:
            if self.ex is None and not self._server_wanted():   # (the login timeout of the Options, milliseconds)
                ms = int(self.S.get("tsql_login_timeout", 10000)) if hasattr(self.S, "get") else 10000
                self.ex = D.open_executor(self.connect, timeout=max(1, ms // 1000))
            safe = self.a_safe.isChecked() if self.force_safe is None else self.force_safe
            rows = int(self.S.get("tsql_max_rows", 500)) if hasattr(self.S, "get") else 500
            if self._start_server(safe, rows):
                return True
            self.session = D.Session(self.ex, safe=safe, max_rows=rows, on_output=self._out)
            self.session.runtime = self.runtime
            self._load_breakpoints()
            if self.batch_text is not None:
                self.session.start_batch(self.batch_text)
                names = ["(batch)"]
            else:
                self.session.start_proc(self.proc_name, self.values)
                names = [self.session.norm(self.proc_name)] + self.session.dependencies(self.proc_name)
            self.combo.clear()
            self.combo.addItems(names)
            self.st_conn.setText("Connected")
        except D.DebugError as e:
            self.st_conn.setText("")
            self._out(str(e))
            self._status(str(e))
            self._update()
            return False
        self._mode_text()
        self.view_proc = None
        self._update()
        return True

    def _mode_text(self):
        """the third panel of the status bar: "Runtime Mode" (a program's call, 64d) or "AutoRollback Mode" (VB6)"""
        s = self.session
        self.st_mode.setText("Runtime Mode" if self.runtime else ("AutoRollback Mode" if s is not None and s.safe else ""))
        self.st_conn.setToolTip("Stepped by SQL Server (server mode)" if getattr(s, "mode_name", "") == "server" else
                                "Stepped by LinBASIC Studio (client mode)")

    def _setting(self, key, default):
        return self.S.get(key, default) if hasattr(self.S, "get") else default

    def _server_wanted(self):
        return self.batch_text is None and self._setting("tsql_server_mode", "auto") in ("auto", "server")

    def _start_server(self, safe, rows):
        """the server mode (tsqlsdi): SQL Server steps the procedure; True when it runs. In "auto" mode a server
        that cannot (no SDI.DLL, a LocalSystem service, no lbsdicli.exe ...) leaves it to the client mode."""
        if not self._server_wanted():
            return False
        from . import tsqlsdi as SD
        from PyQt6.QtWidgets import QApplication
        mode = self._setting("tsql_server_mode", "auto")
        ms = int(self._setting("tsql_login_timeout", 10000))
        try:
            s = SD.ServerSession(self.connect, safe=safe, max_rows=rows, on_output=self._out,
                                 where=self._setting("tsql_sdi_where", "server"),
                                 port=int(self._setting("tsql_sdi_port", SD.DEFAULT_PORT) or SD.DEFAULT_PORT),
                                 machine=self._setting("tsql_sdi_machine", ""), timeout=max(1, ms // 1000),
                                 pump=QApplication.processEvents)
        except SD.SdiUnavailable as e:
            if mode == "server":
                raise D.DebugError(str(e))
            self.sdi_error = str(e)
            if self.ex is None:
                self.ex = D.open_executor(self.connect, timeout=max(1, ms // 1000))
            return False
        s.runtime = self.runtime
        self.session = s
        self._load_breakpoints()
        try:
            s.start_proc(self.proc_name, self.values)
        except SD.SdiUnavailable as e:
            s.close()
            self.session = None
            if mode == "server":
                raise D.DebugError(str(e))
            self.sdi_error = str(e)
            if self.ex is None:
                self.ex = D.open_executor(self.connect, timeout=max(1, ms // 1000))
            return False
        names = [s.norm(self.proc_name)] + s.dependencies(self.proc_name)
        self.combo.clear()
        self.combo.addItems(names)
        self.st_conn.setText("Connected")
        self._mode_text()
        self.view_proc = None
        self._update()
        return True

    def _start_attached(self):
        """64d (Phase 64 part 4): the program's own call of the procedure, which SQL Server debugs (tsqlsdi
        ServerSession.prepare_attached ran sp_sdidebug 'on' on the program's connection): the program runs its call
        now; the window stops at its first statement, "Runtime Mode", and closes at its end (VB6)"""
        s, self.pre_session = self.pre_session, None
        self.session = s
        s.on_output = self._out
        s.runtime = True
        self._load_breakpoints()
        names = [s.norm(self.proc_name)]
        try:
            names += s.dependencies(self.proc_name)
        except D.DebugError:
            pass
        self.combo.clear()
        self.combo.addItems(names)
        self.st_conn.setText("Connected")
        self._mode_text()
        try:
            s.run_attached(self.go_fn)
        except D.DebugError as e:
            self._out(str(e))
            self._status(str(e))
        self.view_proc = None
        self._update()
        return True

    def _load_breakpoints(self):
        bps = self.S.get("tsql_breakpoints", {}) if hasattr(self.S, "get") else {}
        for k, lines in (bps or {}).items():
            self.session.breakpoints[k] = set(lines)

    def _save_breakpoints(self):
        if self.session is None or not hasattr(self.S, "get"):
            return
        bps = dict(self.S.get("tsql_breakpoints", {}) or {})
        for k, lines in self.session.breakpoints.items():
            if lines:
                bps[k] = sorted(lines)
            else:
                bps.pop(k, None)
        self.S["tsql_breakpoints"] = bps

    def _out(self, line):
        self.output.appendPlainText(line)

    def _status(self, text):
        self.st_msg.setText(text)

    def _safe_changed(self, on):
        if hasattr(self.S, "get"):
            self.S["tsql_safe"] = bool(on)

    # ------------------------------------------------------------------ what is shown
    def shown_proc(self):
        if self.view_proc:
            return self.session.procs.get(self.view_proc) if self.session else None
        if self.session and self.session.frames:
            lvl = self.view_level or len(self.session.frames)
            return self.session.frames[lvl - 1].proc
        if self.session:
            n = self.session.norm(self.proc_name) if self.proc_name else "(batch)"
            return self.session.procs.get(n)
        return None

    def current_line(self):
        s = self.session
        pr = self.shown_proc()
        if s is None or not s.frames or pr is None:
            return 0
        lvl = self.view_level or len(s.frames)
        f = s.frames[lvl - 1]
        return f.line if f.proc is pr else 0

    def bp_lines(self):
        pr = self.shown_proc()
        if self.session is None or pr is None:
            return set()
        return self.session.breakpoints.get(pr.name, set())

    def show_proc(self, name):
        """the combo: the text of another procedure of the session (to set its breakpoints)"""
        if self.session is None:
            return
        n = self.session.norm(name) if name != "(batch)" else name
        try:
            if n not in self.session.procs:
                self.session.load(n)
        except D.DebugError as e:
            self._status(str(e))
        self.view_proc = n if self.session.procs.get(n) is not None else None
        self.view_level = None
        self._update()

    def _update(self):
        s = self.session
        pr = self.shown_proc()
        text = pr.text.replace("\r\n", "\n") if pr is not None else ""
        if self.code.toPlainText() != text:
            self.code.setPlainText(text)
        if pr is not None and self.combo.findText(pr.name) >= 0:
            self.combo.setCurrentIndex(self.combo.findText(pr.name))
        line = self.current_line()
        sel = []
        if line:
            es = QTextEdit.ExtraSelection()             # (VB6: from the line's first column to its text's end)
            es.format.setBackground(QColor(self.colors["current"]))
            blk = self.code.document().findBlockByNumber(line - 1)
            c = QTextCursor(blk)
            es.cursor = QTextCursor(blk)
            es.cursor.setPosition(blk.position() + len(blk.text().rstrip()), QTextCursor.MoveMode.KeepAnchor)
            sel.append(es)
            self.code.setTextCursor(c)
            self.code.ensureCursorVisible()
        self.code.setExtraSelections(sel)
        self.margin.update()
        brk = s is not None and s.state == "break"
        for a in (self.a_go, self.a_step, self.a_over, self.a_cursor, self.a_stop, self.a_watch, self.a_dump):
            a.setEnabled(brk)
        self.a_restart.setEnabled(s is not None and s.state in ("done", "error", "break"))
        self.locals_tbl.blockSignals(True)
        rows = s.locals(self.view_level) if brk else []
        self.locals_tbl.setRowCount(len(rows))
        for r, (name, _t, v) in enumerate(rows):
            a = QTableWidgetItem(name)
            a.setFlags(a.flags() & ~Qt.ItemFlag.ItemIsEditable)
            b = QTableWidgetItem("" if v is None else D.show_value(v))      # (VB6: NULL is an empty cell)
            self.locals_tbl.setItem(r, 0, a)
            self.locals_tbl.setItem(r, 1, b)
        self.locals_tbl.blockSignals(False)
        self._refresh_globals()
        if s is not None:
            if s.state == "break":
                self._status(ST_WAIT)
            elif s.state == "done":
                self._status(ST_DONE)
                self._mode_text()
            elif s.state == "error":
                self._status(s.error or "")
            if s.state in ("done", "error"):
                self.finished()
                if s.state == "done" and self.runtime:     # (VB6, Runtime Mode: the window closes at the end)
                    from PyQt6.QtCore import QTimer
                    QTimer.singleShot(0, self.close)

    def finished(self):
        """the end of the debugging: the program that called the procedure goes on (once)"""
        f, self.on_finished = self.on_finished, None
        if f is not None:
            f()

    def _add_global_row(self, name):
        t = self.globals_tbl
        t.blockSignals(True)
        r = t.rowCount()
        t.insertRow(r)
        t.setItem(r, 0, QTableWidgetItem(name))
        v = QTableWidgetItem("")
        v.setFlags(v.flags() & ~Qt.ItemFlag.ItemIsEditable)
        t.setItem(r, 1, v)
        t.blockSignals(False)

    def _refresh_globals(self):
        t = self.globals_tbl
        t.blockSignals(True)
        for r in range(t.rowCount()):
            name = t.item(r, 0).text().strip() if t.item(r, 0) else ""
            val = ""
            if name and self.session is not None and self.session.state == "break":
                try:
                    gv = self.session.global_value(name) if name.startswith("@@") else self.session.watch(name)
                    val = "" if gv is None else D.show_value(gv)
                except D.DebugError as e:
                    val = str(e)
            elif name:
                val = NOT_DEBUGGING
            t.item(r, 1).setText(val)
        t.blockSignals(False)

    def _global_edited(self, item):
        if item.column() != 0:
            return
        t = self.globals_tbl
        last = t.rowCount() - 1
        if item.row() == last and item.text().strip():
            self._add_global_row("")
        self._refresh_globals()

    def _local_edited(self, item):
        if item.column() != 1 or self.session is None or self.session.state != "break":
            return
        name = self.locals_tbl.item(item.row(), 0).text()
        try:
            self.session.set_local(name, item.text(), self.view_level)
        except D.DebugError as e:
            QMessageBox.warning(self, TITLE, str(e))
        self._update()

    # ------------------------------------------------------------------ the commands
    def _cmd(self, f):
        if self.session is None or self.session.state != "break":
            return
        self.view_proc = None
        self.view_level = None
        self._status(ST_STEP)
        f()
        self._update()

    def step_into(self):
        self._cmd(self.session.step_into if self.session else None)

    def step_over(self):
        self._cmd(self.session.step_over if self.session else None)

    def go(self):
        self._cmd(self.session.go if self.session else None)

    def run_to_cursor(self):
        pr = self.shown_proc()
        if pr is None or self.session is None:
            return
        line = self.code.textCursor().blockNumber() + 1
        self._cmd(lambda: self.session.run_to_cursor(pr.name, line))

    def stop(self):
        if self.session is not None:
            self.session.stop()
            self._status(ST_CANCEL)
            self._update()
            self._status(ST_CANCEL)

    def restart(self):
        if self.go_fn is not None:              # (the program's own call: it runs once)
            return
        if self.session is not None and self.session.state == "break":
            self.session.stop()
        self._save_breakpoints()
        self.start()

    def toggle_breakpoint(self, line=None):
        pr = self.shown_proc()
        if pr is None or self.session is None:
            return
        if line is None:
            line = self.code.textCursor().blockNumber() + 1
        self.session.toggle_breakpoint(pr.name, line)
        self._save_breakpoints()
        self.margin.update()

    def clear_breakpoints(self):
        if self.session is not None:
            self.session.clear_breakpoints()
            if hasattr(self.S, "get"):
                self.S["tsql_breakpoints"] = {}
            self._save_breakpoints()
            self.margin.update()

    def add_watch(self, expr=None):
        if expr is None:
            c = self.code.textCursor()
            c.select(QTextCursor.SelectionType.WordUnderCursor)
            expr, ok = QInputDialog.getText(self, "Add Watch", "Expression:", text=c.selectedText())
            if not ok:
                return
        if expr.strip():
            t = self.globals_tbl
            r = t.rowCount() - 1
            t.blockSignals(True)
            t.item(r, 0).setText(expr.strip())
            t.blockSignals(False)
            self._add_global_row("")
            self._refresh_globals()

    def temp_table_dump(self, name=None):
        if self.session is None or self.session.state != "break":
            return
        if name is None:
            name, ok = QInputDialog.getText(self, "Temp Table Dump", "Select the name of the global temp table to view "
                                            "the contents of or enter a name")
            if not ok:
                return
        try:
            self.session.temp_table_dump(name)
        except D.DebugError as e:
            QMessageBox.warning(self, TITLE, str(e))

    def call_stack(self):
        if self.session is None or not self.session.frames:
            return None
        d = CallStackDialog(self)
        d.show()
        self._stack_dialog = d
        return d

    def show_level(self, level):
        """the Call Stack: a frame below the top shown (its text, its line, its variables)"""
        self.view_proc = None
        self.view_level = level if self.session and level < len(self.session.frames) else None
        self._update()

    def choose_font(self):
        f, ok = QFontDialog.getFont(self.code.font(), self, "Font")
        if ok:
            self.code.setFont(f)
            self.output.setFont(f)
            if hasattr(self.S, "get"):
                self.S["tsql_font"] = f.toString()

    def choose_color(self, key):
        c = QColorDialog.getColor(QColor(self.colors[key]), self)
        if c.isValid():
            self.colors[key] = c.name()
            self.hl.rehighlight()
            if hasattr(self.S, "get"):
                cs = dict(self.S.get("tsql_colors", {}) or {})
                cs[key] = c.name()
                self.S["tsql_colors"] = cs

    def about(self):
        QMessageBox.about(self, "About T-SQL Debugging",
                          "T-SQL Debugger of LinBASIC Studio\n\nSteps through the stored procedures of Microsoft SQL "
                          "Server 7.0 and later on its own connection: breakpoints, Step, Step Over, Run to Cursor, "
                          "the local variables (they can be changed), global variables and watches, the call stack, "
                          "the output of each statement. Safe Mode rolls back what the procedure changed.")

    def closeEvent(self, ev):
        self._save_breakpoints()
        if self.session is not None and self.session.state == "break":
            self.session.stop()
        self.finished()
        if self.session is not None:
            self.session.close()
            self.session = None
        elif self.ex is not None:
            try:
                self.ex.close()
            except Exception:
                pass
        wins = getattr(self.main, "tsql_windows", None)
        if isinstance(wins, list) and self in wins:
            wins.remove(self)
        super().closeEvent(ev)


class CallStackDialog(QDialog):
    def __init__(self, win):
        super().__init__(win)
        self.win = win
        self.setWindowTitle("Call Stack")
        v = QVBoxLayout(self)
        self.list = QListWidget()
        s = win.session
        n = len(s.frames)
        ids = [getattr(f.proc, "procid", 0) or 0 for f in reversed(s.frames)]
        for k, (name, line) in enumerate(s.call_stack()):
            pid = ids[k] if k < len(ids) else 0          # (VB6: "213575799, lbt_inner (3)" - the line counted from 0)
            self.list.addItem(f"{pid}, {name} ({max(0, line - 1)})" if pid else f"{name} ({max(0, line - 1)})")
            self.list.item(k).setData(Qt.ItemDataRole.UserRole, n - k)
        self.list.itemDoubleClicked.connect(lambda it: self.win.show_level(it.data(Qt.ItemDataRole.UserRole)))
        v.addWidget(self.list)
        h = QHBoxLayout()
        h.addStretch()
        b = QPushButton("&Show")
        b.clicked.connect(lambda: self.list.currentItem() and self.win.show_level(
            self.list.currentItem().data(Qt.ItemDataRole.UserRole)))
        c = QPushButton("Close")
        c.clicked.connect(self.close)
        h.addWidget(b)
        h.addWidget(c)
        v.addLayout(h)


# ---------------------------------------------------------------------------------------------------- dialogs
class ParamsDialog(QDialog):
    """Enter Unassigned Parameters (VB6: the query with its ? markers, the parameters, Data Type, Value)"""

    def __init__(self, parent, proc, params):
        super().__init__(parent)
        self.setWindowTitle("Enter Unassigned Parameters")
        self.proc, self.params = proc, params
        self.vals = ["" if p[2] is None else "" for p in params]
        g = QGridLayout(self)
        g.addWidget(QLabel(PARAMS_TEXT), 0, 0, 1, 2)
        self.query = QPlainTextEdit()
        self.query.setReadOnly(True)
        self.query.setFixedHeight(80)
        g.addWidget(self.query, 1, 0, 1, 2)
        self.list = QListWidget()
        for p in params:
            self.list.addItem(p[0])
        g.addWidget(self.list, 2, 0, 3, 1)
        g.addWidget(QLabel("Data Type:"), 2, 1)
        self.dtype = QLineEdit()
        self.dtype.setReadOnly(True)
        g.addWidget(self.dtype, 3, 1)
        vb = QVBoxLayout()
        vb.addWidget(QLabel("&Value:"))
        self.value = QLineEdit()
        vb.addWidget(self.value)
        vb.addStretch()
        g.addLayout(vb, 4, 1)
        bx = QVBoxLayout()
        self.ok = QPushButton("OK")
        self.cancel = QPushButton("Cancel")
        self.ok.clicked.connect(self.accept)
        self.cancel.clicked.connect(self.reject)
        bx.addWidget(self.ok)
        bx.addWidget(self.cancel)
        bx.addStretch()
        g.addLayout(bx, 0, 2, 5, 1)
        self.list.currentRowChanged.connect(self._row)
        self.value.textEdited.connect(self._edited)
        if params:
            self.list.setCurrentRow(0)
        self._query()

    def _row(self, r):
        if 0 <= r < len(self.params):
            self.dtype.setText(self.params[r][1])
            self.value.setText(self.vals[r])

    def _edited(self, text):
        r = self.list.currentRow()
        if 0 <= r < len(self.vals):
            self.vals[r] = text
        self._query()

    def _query(self):
        marks = ", ".join((("'" + v.replace("'", "''") + "'") if v and not re.match(r"^-?[\d.]+$", v) else (v or "?"))
                          for v in self.vals)
        self.query.setPlainText("{ CALL " + self.proc + ("(" + marks + ")" if self.params else "") + " }")

    def values(self):
        return {p[0]: v for p, v in zip(self.params, self.vals) if v != ""}


class OptionsDialog(QDialog):
    """Tools > T-SQL Debugging Options..."""

    def __init__(self, parent, S):
        super().__init__(parent)
        self.S = S
        self.setWindowTitle("T-SQL Debugging Options...")
        g = QGridLayout(self)
        self.auto = QCheckBox("Automatically &step into Stored Procedures through RDO and ADO connections")
        self.safe = QCheckBox("Use &Safe Mode (transaction rollback) for Stored Procedure calls")
        self.rows = QLineEdit(str(S.get("tsql_max_rows", 500)))
        self.timeout = QLineEdit(str(S.get("tsql_login_timeout", 10000)))
        for w in (self.rows, self.timeout):
            w.setAlignment(Qt.AlignmentFlag.AlignRight)
            w.setMaximumWidth(72)
        self.auto.setChecked(bool(S.get("tsql_auto_step", True)))
        self.safe.setChecked(bool(S.get("tsql_safe", True)))
        g.addWidget(self.auto, 0, 0, 1, 2)
        g.addWidget(self.safe, 1, 0, 1, 2)
        g.addWidget(QLabel("&Limit SQL Output to the following number of lines\nper resultset:"), 2, 0)
        g.addWidget(self.rows, 2, 1)
        g.addWidget(QLabel("Login &Timeout value for retrieving stored\nprocedure text:"), 3, 0)
        g.addWidget(self.timeout, 3, 1)
        # LinBASIC Studio's own (Phase 64 part 3): who steps the procedure
        self.mode = QComboBox()
        self.mode.addItems(["Automatic (SQL Server when it can)", "SQL Server (sp_sdidebug)", "LinBASIC Studio"])
        self.mode.setCurrentIndex({"auto": 0, "server": 1, "client": 2}.get(S.get("tsql_server_mode", "auto"), 0))
        self.where = QComboBox()
        self.where.addItems(["The SQL Server computer", "This computer"])
        self.where.setCurrentIndex(1 if S.get("tsql_sdi_where", "server") == "client" else 0)
        self.port = QLineEdit(str(S.get("tsql_sdi_port", 47164)))
        self.port.setMaximumWidth(72)
        self.port.setAlignment(Qt.AlignmentFlag.AlignRight)
        self.machine = QLineEdit(str(S.get("tsql_sdi_machine", "") or ""))
        lab = QLabel("&Debugging done by:")
        lab.setBuddy(self.mode)
        g.addWidget(lab, 4, 0)
        g.addWidget(self.mode, 4, 1)
        lab = QLabel("lbsdicli.exe registered on:")
        lab.setBuddy(self.where)
        g.addWidget(lab, 5, 0)
        g.addWidget(self.where, 5, 1)
        lab = QLabel("Its &port:")
        lab.setBuddy(self.port)
        g.addWidget(lab, 6, 0)
        g.addWidget(self.port, 6, 1)
        lab = QLabel("Machine name for sp_sdidebug (empty: automatic):")
        lab.setBuddy(self.machine)
        g.addWidget(lab, 7, 0)
        g.addWidget(self.machine, 7, 1)
        h = QHBoxLayout()
        h.addStretch()
        ok, cancel = QPushButton("OK"), QPushButton("Cancel")
        ok.clicked.connect(self._ok)
        cancel.clicked.connect(self.reject)
        h.addWidget(ok)
        h.addWidget(cancel)
        g.addLayout(h, 8, 0, 1, 2)

    def _ok(self):
        try:
            rows, tmo, port = int(self.rows.text()), int(self.timeout.text()), int(self.port.text())
        except ValueError:
            QMessageBox.warning(self, "T-SQL Debugging Options", "Please enter a number.")
            return
        self.S["tsql_auto_step"] = self.auto.isChecked()
        self.S["tsql_safe"] = self.safe.isChecked()
        self.S["tsql_max_rows"] = max(1, rows)
        self.S["tsql_login_timeout"] = max(0, tmo)
        self.S["tsql_server_mode"] = ("auto", "server", "client")[self.mode.currentIndex()]
        self.S["tsql_sdi_where"] = "client" if self.where.currentIndex() == 1 else "server"
        self.S["tsql_sdi_port"] = port if 0 < port < 65536 else 47164
        self.S["tsql_sdi_machine"] = self.machine.text().strip()
        self.accept()


def odbc_dsns():
    """the ODBC data sources of this computer (names)"""
    names = []
    if os.name == "nt":
        import winreg
        for root in (winreg.HKEY_CURRENT_USER, winreg.HKEY_LOCAL_MACHINE):
            try:
                with winreg.OpenKey(root, "Software\\ODBC\\ODBC.INI\\ODBC Data Sources") as k:
                    i = 0
                    while True:
                        try:
                            n, _v, _t = winreg.EnumValue(k, i)
                        except OSError:
                            break
                        if n not in names:
                            names.append(n)
                        i += 1
            except OSError:
                pass
    else:
        import configparser
        for p in (os.environ.get("ODBCINI"), os.path.expanduser("~/.odbc.ini"), "/etc/odbc.ini"):
            if p and os.path.isfile(p):
                cp = configparser.RawConfigParser(strict=False)
                try:
                    cp.read(p)
                except configparser.Error:
                    continue
                for s in cp.sections():
                    if s != "ODBC Data Sources" and s not in names:
                        names.append(s)
    return sorted(names, key=str.lower)


class BatchDialog(QDialog):
    """Add-Ins > T-SQL Debugger...: "Visual Basic Batch T-SQL Debugger" (Settings, Stored Procedure, Batch Query)"""

    def __init__(self, main):
        super().__init__(main if isinstance(main, QWidget) else None)
        self.main = main
        self.setWindowTitle(BATCH_TITLE)
        self.setWindowIcon(tsql_icon(16))
        self.procs = []
        self.params = []
        self.vals = []
        v = QVBoxLayout(self)
        self.tabs = QTabWidget()
        # Settings
        w = QWidget()
        g = QGridLayout(w)
        self.dsn = QComboBox()
        self.dsn.setEditable(True)
        self.dsn.addItems([""] + odbc_dsns())
        self.dsn.setCurrentText("")
        self.register = QPushButton("&Register DSN")
        self.register.clicked.connect(self.register_dsn)
        self.server = QComboBox()
        self.server.setEditable(True)
        self.database = QComboBox()
        self.database.setEditable(True)
        self.uid = QLineEdit("sa")
        self.pwd = QLineEdit()
        self.pwd.setEchoMode(QLineEdit.EchoMode.Password)
        self.lock = QComboBox()
        self.lock.addItems(["rdConcurReadOnly", "rdConcurLock", "rdConcurRowVer", "rdConcurValues", "rdConcurBatch"])
        self.rstype = QComboBox()
        self.rstype.addItems(["rdOpenKeyset", "rdOpenForwardOnly", "rdOpenStatic", "rdOpenDynamic"])
        self.opts = QComboBox()
        self.opts.addItems(["rdExecDirect", "rdAsyncEnable", "(none)"])
        for r, (lab, wd) in enumerate((("DS&N:", self.dsn), ("S&QL Server:", self.server), ("D&atabase:", self.database),
                                       ("&UID:", self.uid), ("Pass&word:", self.pwd), ("Lock &Type:", self.lock),
                                       ("Re&sult Set:", self.rstype), ("&Options:", self.opts))):
            lb = QLabel(lab)
            lb.setBuddy(wd)
            lb.setAlignment(Qt.AlignmentFlag.AlignRight | Qt.AlignmentFlag.AlignVCenter)
            g.addWidget(lb, r, 0)
            g.addWidget(wd, r, 1)
        g.addWidget(self.register, 0, 2)
        g.setRowStretch(8, 1)
        self.dsn.activated.connect(lambda _i: self._dsn_chosen())
        self.dsn.lineEdit().editingFinished.connect(self._dsn_chosen)
        self.tabs.addTab(w, "&Settings")
        # Stored Procedure
        w = QWidget()
        g = QGridLayout(w)
        self.proc = QComboBox()
        self.proc.activated.connect(lambda _i: self._proc_chosen())
        lb = QLabel("Procedure &Name:")
        lb.setBuddy(self.proc)
        g.addWidget(lb, 0, 0)
        g.addWidget(self.proc, 0, 1, 1, 2)
        g.addWidget(QLabel("&Query:"), 1, 0)
        self.query = QLineEdit()
        g.addWidget(self.query, 2, 0, 1, 3)
        g.addWidget(QLabel("&Parameters:"), 3, 0)
        self.plist = QListWidget()
        g.addWidget(self.plist, 4, 0, 3, 1)
        g.addWidget(QLabel("Data &Type:"), 3, 1)
        self.dtype = QLineEdit()
        self.dtype.setReadOnly(True)
        g.addWidget(self.dtype, 4, 1)
        vb = QVBoxLayout()
        vb.addWidget(QLabel("&Value:"))
        self.value = QLineEdit()
        vb.addWidget(self.value)
        vb.addStretch()
        g.addLayout(vb, 5, 1)
        self.plist.currentRowChanged.connect(self._param_row)
        self.value.textEdited.connect(self._value_edited)
        self.tabs.addTab(w, "Stored &Procedure")
        # Batch Query
        w = QWidget()
        g = QVBoxLayout(w)
        g.addWidget(QLabel("Batch &Text"))
        self.batch = QPlainTextEdit()
        self.batch.textChanged.connect(self._enable)
        g.addWidget(self.batch)
        self.tabs.addTab(w, "&Batch Query")
        self.tabs.currentChanged.connect(self._tab)
        v.addWidget(self.tabs)
        h = QHBoxLayout()
        h.addStretch()
        self.execute = QPushButton("E&xecute")
        self.execute.clicked.connect(self.run)
        self.close_b = QPushButton("&Close")
        self.close_b.clicked.connect(self.reject)
        h.addWidget(self.execute)
        h.addWidget(self.close_b)
        v.addLayout(h)
        self.resize(520, 400)
        self._enable()

    def connect_string(self):
        parts = []
        if self.dsn.currentText().strip():
            parts.append("DSN=" + self.dsn.currentText().strip())
        if self.server.currentText().strip():
            parts.append("Server=" + self.server.currentText().strip())
        if self.database.currentText().strip():
            parts.append("Database=" + self.database.currentText().strip())
        parts.append("UID=" + self.uid.text())
        parts.append("PWD=" + self.pwd.text())
        return ";".join(parts)

    def _dsn_chosen(self):
        from .tdsclient import dsn_settings
        n = self.dsn.currentText().strip()
        if not n:
            return
        s = dsn_settings(n)
        srv = s.get("server") or s.get("servername") or ""
        if srv:
            self.server.setCurrentText(srv)
        if s.get("database"):
            self.database.setCurrentText(s["database"])
        if s.get("lastuser"):
            self.uid.setText(s["lastuser"])
        self._enable()

    def register_dsn(self):
        QMessageBox.information(self, BATCH_TITLE, "Data sources are made with the ODBC administrator of this computer "
                                "(Windows: ODBC Data Sources; Linux: odbcinst / ~/.odbc.ini).")

    def _tab(self, i):
        if i == 1 and not self.procs:
            self.load_procs()
        self._enable()

    def load_procs(self):
        """the procedures of the database (Stored Procedure)"""
        try:
            ex = D.open_executor(self.connect_string())
        except D.DebugError as e:
            QMessageBox.warning(self, BATCH_TITLE, str(e))
            return False
        try:
            res = ex.batch("SELECT name FROM sysobjects WHERE type = 'P' AND name NOT LIKE 'dt[_]%' ORDER BY name")
            rows = next((r.rows for r in res if r.kind == "rows"), [])
            self.procs = [r[0] for r in rows]
            self.proc.clear()
            self.proc.addItems(self.procs)
            self.ex_params = ex
        except D.DebugError as e:
            QMessageBox.warning(self, BATCH_TITLE, str(e))
            ex.close()
            return False
        if self.procs:
            self.proc.setCurrentIndex(0)
            self._proc_chosen()
        return True

    def _proc_chosen(self):
        name = self.proc.currentText()
        self.params = []
        ex = getattr(self, "ex_params", None)
        if ex is not None and name:
            res = ex.batch("SELECT c.text FROM syscomments c WHERE c.id = OBJECT_ID(N'" + name.replace("'", "''") +
                           "') ORDER BY c.number, c.colid")
            text = "".join(r[0] or "" for r in next((x.rows for x in res if x.kind == "rows"), []))
            try:
                self.params = D.parse_header(text)[1]
            except D.ParseError:
                self.params = []
        self.vals = ["" for _p in self.params]
        self.plist.clear()
        for p in self.params:
            self.plist.addItem(p[0])
        if self.params:
            self.plist.setCurrentRow(0)
        self._query()
        self._enable()

    def _param_row(self, r):
        if 0 <= r < len(self.params):
            self.dtype.setText(self.params[r][1])
            self.value.setText(self.vals[r] or "")

    def _value_edited(self, text):
        r = self.plist.currentRow()
        if 0 <= r < len(self.vals):
            self.vals[r] = text
        self._query()

    def _query(self):
        name = self.proc.currentText()
        if not name:
            self.query.setText("")
            return
        args = []
        for (pn, typ, default, out), v in zip(self.params, self.vals):
            if v == "":
                v = "0" if re.search(r"int|money|dec|num|float|real|bit", typ, re.I) else ""
                args.append(v if v else "''")
            elif re.match(r"^-?\d+(\.\d+)?$", v) and re.search(r"int|money|dec|num|float|real|bit", typ, re.I):
                args.append(v)
            else:
                args.append("'" + v.replace("'", "''") + "'")
        self.query.setText("{CALL " + name + (" (" + ", ".join(args) + ")}" if args else " }"))

    def _enable(self):
        i = self.tabs.currentIndex()
        if i == 0:
            self.execute.setEnabled(False)
        elif i == 1:
            self.execute.setEnabled(bool(self.proc.currentText()))
        else:
            self.execute.setEnabled(bool(self.batch.toPlainText().strip()))

    def run(self):
        """Execute: the T-SQL Debugger on the procedure (with the values typed) or on the batch"""
        cs = self.connect_string()
        if self.tabs.currentIndex() == 2:
            return open_debugger(self.main, cs, batch=self.batch.toPlainText())
        vals = {p[0]: v for p, v in zip(self.params, self.vals) if v != ""}
        return open_debugger(self.main, cs, proc=self.proc.currentText(), values=vals)

    def done(self, r):
        ex = getattr(self, "ex_params", None)
        if ex is not None:
            ex.close()
            self.ex_params = None
        super().done(r)


# ---------------------------------------------------------------------------------------------------- entry points
def parse_call(sql, values=()):
    """the stored procedure a program's statement calls: "{ [? =] CALL name [(args)] }" or "EXEC[UTE] [@r =] name
    args", its ? markers given the values -> (name, [value ...]) or None (not a call, or a system procedure)"""
    vals = list(values)
    m = re.match(r"(?is)^\s*\{\s*(\?\s*=\s*)?call\s+([^\s(}]+)\s*(?:\((.*)\))?\s*\}\s*$", sql or "")
    if m:
        if m.group(1) and vals:
            vals.pop(0)                         # (the return value's marker)
        name, args = m.group(2), m.group(3) or ""
    else:
        m = re.match(r"(?is)^\s*exec(?:ute)?\s+(?:@\w+\s*=\s*)?([^\s(;]+)\s*(.*?)\s*;?\s*$", sql or "")
        if not m or m.group(1).startswith("("):
            return None
        name, args = m.group(1), m.group(2)
    if D.Session.norm(name).startswith(("sp_", "xp_")):
        return None
    out = []
    toks = [t for t in D.tokenize(args)]
    cur = []
    for t in toks + [None]:
        if t is None or t.val == ",":
            if cur:
                text = args[cur[0].start:cur[-1].end]
                text = re.sub(r"(?is)\s+(output|out)$", "", text)
                text = re.sub(r"^@\w+\s*=\s*", "", text)
                if text == "?":
                    out.append(vals.pop(0) if vals else None)
                elif text.upper() == "NULL" or text.startswith("@"):
                    out.append(None)
                elif len(text) >= 2 and text[0] == "'" and text[-1] == "'":
                    out.append(text[1:-1].replace("''", "'"))
                elif text.upper().startswith("N'") and text.endswith("'"):
                    out.append(text[2:-1].replace("''", "'"))
                else:
                    out.append(text)
            cur = []
        else:
            cur.append(t)
    return name, out


def open_debugger(main, connect, proc=None, values=None, batch=None, executor=None, show=True, safe=None, runtime=False,
                  session=None, go=None):
    """the T-SQL Debugger window on a procedure (or a batch); main keeps it in main.tsql_windows"""
    w = DebuggerWindow(main, connect, proc=proc, values=values, batch=batch, executor=executor, safe=safe,
                       runtime=runtime, session=session, go=go)
    wins = getattr(main, "tsql_windows", None)
    if wins is None and main is not None:
        try:
            main.tsql_windows = wins = []
        except AttributeError:
            wins = None
    if isinstance(wins, list):
        wins.append(w)
    if show:
        w.show()
        w.raise_()
    return w


def open_program_call(main, connect, proc, values, exec_fn, go):
    """64d (Phase 64 part 4): the program's call of a stored procedure, debugged by SQL Server on the program's own
    connection (as VB6: exec_fn runs select @@SPID / sp_sdidebug 'on' there; go lets the program run the call). ->
    the window, or None when the server mode is not wanted or cannot start in "Automatic" (the caller then uses the
    client stepper, which runs the procedure in the debugger first: the rehearsal); DebugError in "SQL Server" mode"""
    from . import tsqlsdi as SD
    from PyQt6.QtWidgets import QApplication
    S = getattr(main, "S", None)
    get = (lambda k, d: S.get(k, d)) if hasattr(S, "get") else (lambda k, d: d)
    mode = get("tsql_server_mode", "auto")
    if mode not in ("auto", "server"):
        return None
    ms = int(get("tsql_login_timeout", 10000))
    s = None
    try:
        s = SD.ServerSession(connect, safe=False, max_rows=int(get("tsql_max_rows", 500)),
                             where=get("tsql_sdi_where", "server"),
                             port=int(get("tsql_sdi_port", SD.DEFAULT_PORT) or SD.DEFAULT_PORT),
                             machine=get("tsql_sdi_machine", ""), timeout=max(1, ms // 1000),
                             pump=QApplication.processEvents, attach=exec_fn)
        s.prepare_attached(proc)
    except SD.SdiUnavailable as e:
        if s is not None:
            s.close()
        if mode == "server":
            raise D.DebugError(str(e))
        return None
    live = getattr(main, "tsql_live", None)
    if isinstance(live, list):
        live.append(s)
    return open_debugger(main, connect, proc=proc, values=values, safe=False, runtime=True, session=s, go=go)


def debug_procedure(main, connect, proc, parent=None, values=None, ask=True):
    """Data View > Debug..., the SQL editor's Debug, the UserConnection designer's Debug Stored Procedure: the values
    of the parameters asked (Enter Unassigned Parameters) when the procedure has some, then the debugger"""
    if values is None and ask:
        try:
            ex = D.open_executor(connect)
        except D.DebugError as e:
            QMessageBox.warning(parent, TITLE, str(e))
            return None
        try:
            res = ex.batch("SELECT c.text FROM syscomments c WHERE c.id = OBJECT_ID(N'" + D.Session.norm(proc).replace(
                "'", "''") + "') ORDER BY c.number, c.colid")
            text = "".join(r[0] or "" for r in next((x.rows for x in res if x.kind == "rows"), []))
            params = D.parse_header(text)[1] if text else []
        except (D.DebugError, D.ParseError):
            params = []
        if params:
            d = ParamsDialog(parent, D.Session.norm(proc), params)
            if not d.exec():
                ex.close()
                return None
            values = d.values()
        return open_debugger(main, connect, proc=proc, values=values, executor=ex)
    return open_debugger(main, connect, proc=proc, values=values)
