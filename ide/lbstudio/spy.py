# LinBASIC Studio - the Spy (Phase 45γ): the windows of a program of LinBASIC Studio that runs, their properties
# and their messages, as Spy++ of the Visual Studio 6 CD shows those of Windows
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The Spy of LinBASIC Studio (Tools > Spy..., and on its own: python3 -m lbstudio.spy <program> [arguments]).

The program tells it what it has through the runtime (runtime/forms/spy.inc): the IDE listens on a local server
(VBRT_SPY) before it starts the program, and the program connects to it when its forms come. The window is Spy++'s
(VB-TESTS/DEV-45 sp1): the tree of the windows ("<hWnd> "<caption>" <class>"), the Properties of one (General: as
Spy++'s, Properties: those of VB), and a log of the messages of the windows ("<00001> <hWnd> S WM_SIZE ...", the
names of Windows for the events of the program's windows) and of the events that the program fires (E).
"""
import os
import sys
import tempfile

from PyQt6.QtCore import Qt, QObject, pyqtSignal, QProcess, QProcessEnvironment, QTimer, QElapsedTimer
from PyQt6.QtGui import QAction, QIcon, QPixmap, QPainter, QColor, QPen, QFont, QFontDatabase
from PyQt6.QtNetwork import QLocalServer, QLocalSocket
from PyQt6.QtWidgets import (QMainWindow, QWidget, QVBoxLayout, QHBoxLayout, QTreeWidget, QTreeWidgetItem, QSplitter,
                             QListWidget, QDialog, QTabWidget, QFormLayout, QLabel, QLineEdit, QDialogButtonBox,
                             QTableWidget, QTableWidgetItem, QAbstractItemView, QHeaderView, QCheckBox, QGroupBox,
                             QApplication, QMessageBox, QFileDialog, QToolBar)

TITLE = "Spy"
NOT_RUNNING = "No program of LinBASIC Studio is running with the Spy (Run > Start, or python3 -m lbstudio.spy <program>)."
GROUPS = (("Mouse", ("WM_MOUSEMOVE", "WM_LBUTTONDOWN", "WM_LBUTTONUP", "WM_LBUTTONDBLCLK", "WM_RBUTTONDOWN",
                     "WM_RBUTTONUP", "WM_RBUTTONDBLCLK", "WM_MBUTTONDOWN", "WM_MBUTTONUP", "WM_MBUTTONDBLCLK",
                     "WM_MOUSEWHEEL", "WM_MOUSEHOVER", "WM_MOUSELEAVE")),
          ("Keyboard", ("WM_KEYDOWN", "WM_KEYUP", "WM_CHAR")),
          ("Focus", ("WM_SETFOCUS", "WM_KILLFOCUS", "WM_ENABLE")),
          ("Size and Move", ("WM_SIZE", "WM_MOVE", "WM_SHOWWINDOW", "WM_CLOSE", "WM_SETTEXT")),
          ("Paint", ("WM_PAINT",)),
          ("Events of the program", ("E",)))


def spy_server_name(tmp):
    """the name of the local server of a run: a socket in its folder (Linux), a named pipe (Windows)"""
    if os.name == "nt":
        return "\\\\.\\pipe\\" + os.path.basename(tmp.rstrip("\\/")) + "-spy"
    return os.path.join(tmp, "spy.sock")


def spy_icon(size=16):
    pm = QPixmap(size, size)
    pm.fill(Qt.GlobalColor.transparent)
    g = QPainter(pm)
    g.setRenderHint(QPainter.RenderHint.Antialiasing, True)
    s = size / 16.0
    g.setPen(QPen(QColor(40, 40, 40), 1.4 * s))
    g.setBrush(QColor(170, 210, 255))
    g.drawEllipse(int(2 * s), int(2 * s), int(8 * s), int(8 * s))
    g.setPen(QPen(QColor(90, 60, 20), 2.2 * s))
    g.drawLine(int(9 * s), int(9 * s), int(14 * s), int(14 * s))
    g.end()
    return QIcon(pm)


class SpyLink(QObject):
    """the connection to one program: commands, their answers (a block up to "end", or one "ok" / "err" line) and
    what the program sends by itself (m: a message, e: an event)"""
    message = pyqtSignal(list)                  # ["m", seq, hwnd, code, msg, params]
    event = pyqtSignal(list)                    # ["e", seq, id, object, event, args...]
    closed = pyqtSignal()
    hello = pyqtSignal(list)

    def __init__(self, sock, parent=None):
        super().__init__(parent)
        self.sock = sock
        self.buf = b""
        self.pending = []                       # [(kind "block"/"one", callback, lines)]
        self.info = []
        sock.readyRead.connect(self._read)
        sock.disconnected.connect(self._gone)

    def _gone(self):
        try:
            self.closed.emit()
        except (RuntimeError, AttributeError):  # (the link went with its window)
            pass

    def alive(self):
        return self.sock is not None and self.sock.state() == QLocalSocket.LocalSocketState.ConnectedState

    def send(self, *fields):
        if self.alive():
            self.sock.write(("\t".join(str(f) for f in fields) + "\n").encode("utf-8"))
            self.sock.flush()

    def request(self, fields, kind, callback):
        self.pending.append([kind, callback, []])
        self.send(*fields)

    def _read(self):
        self.buf += bytes(self.sock.readAll())
        while b"\n" in self.buf:
            line, self.buf = self.buf.split(b"\n", 1)
            self._line(line.decode("utf-8", "replace").rstrip("\r").split("\t"))

    def _line(self, f):
        k = f[0]
        if k == "m":
            self.message.emit(f)
        elif k == "e":
            self.event.emit(f[:5] + (f[5].split("\x1f") if len(f) > 5 and f[5] else []))
        elif k == "hello":
            self.info = f
            self.hello.emit(f)
        elif self.pending:
            p = self.pending[0]
            if p[0] == "one":
                self.pending.pop(0)
                p[1](f)
            elif k == "end":
                self.pending.pop(0)
                p[1](p[2])
            else:
                p[2].append(f)

    def wait(self, ms=5000):
        """(the tests, a command line: waits for the answers of the requests sent)"""
        t = QElapsedTimer()
        t.start()
        while self.pending and self.alive() and t.elapsed() < ms:
            self.sock.waitForReadyRead(100)
            self._read()
        return not self.pending

    def call(self, fields, kind="block", ms=5000):
        out = []
        self.request(fields, kind, out.append)
        self.wait(ms)
        return out[0] if out else None


class SpyServer(QObject):
    """the local server of a run: the program connects to it at its start (VBRT_SPY)"""
    connected = pyqtSignal(object)

    def __init__(self, name, parent=None):
        super().__init__(parent)
        self.name = name
        self.link = None
        self.server = QLocalServer(self)
        QLocalServer.removeServer(name)
        self.ok = self.server.listen(name)
        self.server.newConnection.connect(self._new)

    def path(self):
        return self.server.fullServerName() if self.ok else ""

    def _new(self):
        s = self.server.nextPendingConnection()
        if s is None:
            return
        self.link = SpyLink(s, self)
        self.connected.emit(self.link)

    def wait_link(self, ms=10000):
        t = QElapsedTimer()
        t.start()
        while self.link is None and t.elapsed() < ms:
            self.server.waitForNewConnection(100)
        return self.link

    def close(self):
        self.server.close()


EVENTS = {e.lower(): e for e in (
    "Click", "DblClick", "KeyPress", "KeyDown", "KeyUp", "MouseDown", "MouseUp", "MouseMove", "Change", "GotFocus",
    "LostFocus", "Load", "Unload", "QueryUnload", "Resize", "Activate", "Deactivate", "Paint", "Timer", "Initialize",
    "Terminate", "Validate", "DragDrop", "DragOver", "Scroll", "ItemCheck", "PathChange", "PatternChange", "LinkOpen",
    "LinkClose", "LinkError", "LinkExecute", "LinkNotify", "ReadProperties", "WriteProperties", "InitProperties", "Show",
    "Hide", "AmbientChanged", "EnterFocus", "ExitFocus", "AccessKeyPress", "OLEDragDrop", "OLEDragOver",
    "OLECompleteDrag", "OLEGiveFeedback", "OLESetData", "OLEStartDrag", "Reposition", "Error", "Updated",
    "AsyncReadComplete", "AsyncReadProgress", "GetDataMember", "Hyperlink")}


def event_name(n):
    """an event as the runtime names it (click) -> as VB6 does (Click)"""
    return EVENTS.get(n.lower(), n[:1].upper() + n[1:])


def hx(h):
    try:
        return "%08X" % (int(h) & 0xFFFFFFFF)
    except ValueError:
        return h


class PropertiesDialog(QDialog):
    """the Properties of a window: General (as Spy++'s: Window Caption, Window Handle, Rectangle ...), Properties
    (those of VB: Name, Left, Visible ...)"""

    def __init__(self, parent, item, props):
        super().__init__(parent)
        p = dict((r[1], r[2] if len(r) > 2 else "") for r in props if len(r) > 1)
        w = item
        self.setWindowTitle("Window Properties")
        lay = QVBoxLayout(self)
        tabs = QTabWidget()
        lay.addWidget(tabs)
        gen = QWidget()
        fl = QFormLayout(gen)
        for label, val in (("Window Caption:", w["caption"]), ("Window Handle:", hx(w["hwnd"]) if w["hwnd"] != "0" else "(windowless)"),
                           ("Window Class:", p.get("Window Class", "")), ("Rectangle:", p.get("Rectangle", "")),
                           ("Client Rect:", p.get("Client Rect", "")), ("Control ID:", w["id"]),
                           ("Object:", "%s (%s)" % (w["name"], w["type"])), ("Window Id:", p.get("Window Id", ""))):
            e = QLineEdit(val)
            e.setReadOnly(True)
            fl.addRow(label, e)
        tabs.addTab(gen, "General")
        t = QTableWidget(0, 2)
        t.setHorizontalHeaderLabels(["Property", "Value"])
        t.verticalHeader().setVisible(False)
        t.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
        for r in props:
            if len(r) < 2 or r[1] in ("Window Class", "Rectangle", "Client Rect", "Window Id"):
                continue
            i = t.rowCount()
            t.insertRow(i)
            t.setItem(i, 0, QTableWidgetItem(r[1]))
            t.setItem(i, 1, QTableWidgetItem(r[2] if len(r) > 2 else ""))
        t.horizontalHeader().setSectionResizeMode(1, QHeaderView.ResizeMode.Stretch)
        tabs.addTab(t, "Properties")
        bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Close)
        bb.rejected.connect(self.reject)
        bb.accepted.connect(self.accept)
        lay.addWidget(bb)
        self.resize(420, 380)


class FilterDialog(QDialog):
    """Messages > Options...: which messages the log shows"""

    def __init__(self, parent, shown):
        super().__init__(parent)
        self.setWindowTitle("Message Options")
        lay = QVBoxLayout(self)
        box = QGroupBox("Messages to View")
        bl = QVBoxLayout(box)
        self.checks = []
        for name, _ in GROUPS:
            c = QCheckBox(name)
            c.setChecked(name in shown)
            bl.addWidget(c)
            self.checks.append(c)
        lay.addWidget(box)
        bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel)
        bb.accepted.connect(self.accept)
        bb.rejected.connect(self.reject)
        lay.addWidget(bb)

    def shown(self):
        return {GROUPS[i][0] for i, c in enumerate(self.checks) if c.isChecked()}


class SpyWindow(QMainWindow):
    def __init__(self, link=None, title_exe=""):
        super().__init__()
        self.link = None
        self.items = {}
        self.count = 0
        self.logging = False
        self.shown = {n for n, _ in GROUPS if n != "Paint"}
        self.setWindowTitle(TITLE)
        self.setWindowIcon(spy_icon(32))
        mb = self.menuBar()
        m = mb.addMenu("&Spy")
        self.a_refresh = m.addAction("&Refresh", self.refresh)
        self.a_refresh.setShortcut("F5")
        m.addSeparator()
        m.addAction("E&xit", self.close)
        m = mb.addMenu("&View")
        self.a_props = m.addAction("&Properties...", self.properties)
        self.a_props.setShortcut("Alt+Return")
        m = mb.addMenu("&Messages")
        self.a_log = m.addAction("&Log Messages", self.toggle_log)
        self.a_log.setCheckable(True)
        self.a_all = m.addAction("All &Windows")
        self.a_all.setCheckable(True)
        self.a_all.setChecked(False)
        m.addAction("&Clear", self.clear)
        m.addAction("&Options...", self.options)
        tb = QToolBar("Spy")
        tb.setMovable(False)
        self.addToolBar(tb)
        tb.addAction(self.a_refresh)
        tb.addAction(self.a_props)
        tb.addAction(self.a_log)
        sp = QSplitter(Qt.Orientation.Vertical)
        self.tree = QTreeWidget()
        self.tree.setHeaderHidden(True)
        self.tree.itemDoubleClicked.connect(lambda it, c: self.properties())
        self.log = QListWidget()
        f = QFontDatabase.systemFont(QFontDatabase.SystemFont.FixedFont)
        self.log.setFont(f)
        self.tree.setFont(f)
        sp.addWidget(self.tree)
        sp.addWidget(self.log)
        sp.setSizes([300, 200])
        self.setCentralWidget(sp)
        self.status = self.statusBar()
        self.resize(720, 560)
        if link is not None:
            self.attach(link, title_exe)

    def attach(self, link, exe=""):
        self.link = link
        link.message.connect(self.on_message)
        link.event.connect(self.on_event)
        link.closed.connect(self.on_closed)
        name = exe or (link.info[2] if len(link.info) > 2 else "")
        self.setWindowTitle("%s - %s" % (TITLE, os.path.basename(name)) if name else TITLE)
        self.refresh()

    def on_closed(self):
        self.status.showMessage("The program ended.")
        self.a_log.setChecked(False)
        self.logging = False

    def refresh(self):
        if self.link is None or not self.link.alive():
            self.status.showMessage(NOT_RUNNING)
            return
        self.link.request(["tree"], "block", self.fill)

    def fill(self, rows):
        sel = self.tree.currentItem()
        sel_id = sel.data(0, Qt.ItemDataRole.UserRole)["id"] if sel else None
        self.tree.clear()
        self.items = {}
        for r in rows:
            if len(r) < 15:
                continue
            w = dict(zip(("tag", "id", "parent", "hwnd", "kind", "type", "name", "caption", "left", "top", "width",
                          "height", "visible", "enabled", "winid"), r))
            text = '%s "%s" %s %s' % (hx(w["hwnd"]) if w["hwnd"] != "0" else "--------", w["caption"], w["type"], w["name"])
            parent = self.items.get(w["parent"])
            it = QTreeWidgetItem(parent if parent is not None else self.tree, [text])
            it.setData(0, Qt.ItemDataRole.UserRole, w)
            if w["visible"] != "1":
                it.setForeground(0, QColor(128, 128, 128))
            self.items[w["id"]] = it
            if w["id"] == sel_id:
                self.tree.setCurrentItem(it)
        self.tree.expandAll()
        self.status.showMessage("%d windows" % len(self.items))

    def current(self):
        it = self.tree.currentItem()
        return it.data(0, Qt.ItemDataRole.UserRole) if it else None

    def properties(self):
        w = self.current()
        if w is None or self.link is None:
            return
        self.link.request(["props", w["id"]], "block", lambda rows: PropertiesDialog(self, w, rows).exec())

    def toggle_log(self):
        if self.link is None:
            return
        self.logging = self.a_log.isChecked()
        if self.logging:
            w = self.current()
            h = "0" if self.a_all.isChecked() or w is None else w["hwnd"]
            self.link.send("watch", h)
            self.link.send("events", 1)
        else:
            self.link.send("unwatch")
            self.link.send("events", 0)

    def _wants(self, msg):
        for name, msgs in GROUPS:
            if msg in msgs:
                return name in self.shown
        return True

    def on_message(self, f):
        if not self.logging or len(f) < 6 or not self._wants(f[4]):
            return
        self.count += 1
        self._add("<%05d> %s %s %s %s" % (self.count, hx(f[2]), f[3], f[4], f[5]))

    def on_event(self, f):
        if not self.logging or not self._wants("E"):
            return
        w = self.items.get(f[2])
        h = w.data(0, Qt.ItemDataRole.UserRole)["hwnd"] if w is not None else "0"
        self.count += 1
        self._add("<%05d> %s E %s.%s%s" % (self.count, hx(h) if h != "0" else "--------", f[3], event_name(f[4]),
                                            (" " + ", ".join(f[5:])) if len(f) > 5 else ""))

    def _add(self, line):
        self.log.addItem(line)
        if self.log.count() > 5000:
            self.log.takeItem(0)
        self.log.scrollToBottom()

    def clear(self):
        self.log.clear()
        self.count = 0

    def options(self):
        d = FilterDialog(self, self.shown)
        if d.exec() == QDialog.DialogCode.Accepted:
            self.shown = d.shown()


def run_with_spy(program, args, parent=None):
    """a program started with a Spy server: (QProcess, SpyServer)"""
    tmp = tempfile.mkdtemp(prefix="lbspy-")
    srv = SpyServer(spy_server_name(tmp), parent)
    p = QProcess(parent)
    env = QProcessEnvironment.systemEnvironment()
    env.insert("VBRT_SPY", srv.path())
    p.setProcessEnvironment(env)
    p.setWorkingDirectory(os.path.dirname(os.path.abspath(program)))
    p.start(program, list(args))
    return p, srv


def main_standalone(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    app = QApplication.instance() or QApplication(sys.argv[:1])
    from . import paths
    paths.set_app_icon(app)                     # (phase 47: the task bar; the window keeps the picture of Spy)
    prog = argv[0] if argv else QFileDialog.getOpenFileName(None, "Spy - the program to run", os.getcwd())[0]
    if not prog:
        return 0
    win = SpyWindow()
    p, srv = run_with_spy(prog, argv[1:], win)
    srv.connected.connect(lambda link: win.attach(link, prog))
    p.finished.connect(lambda *a: win.status.showMessage("The program ended."))
    win.show()
    r = app.exec()
    if p.state() != QProcess.ProcessState.NotRunning:
        p.kill()
        p.waitForFinished(2000)
    return r


if __name__ == "__main__":
    sys.exit(main_standalone())
