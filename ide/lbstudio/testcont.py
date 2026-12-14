# LinBASIC Studio - the ActiveX Control Test Container (Phase 45α), as TSTCON32 of the Visual Studio 6 CD
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The ActiveX Control Test Container of LinBASIC Studio (Tools > ActiveX Control Test Container..., and on its own:
python3 -m lbstudio.testcont [<control>.ctl [<project>.vbp]]).

Edit > Insert New Control... takes a user control (.ctl) of the open project or of a file: the Test Container makes a
small program around it (the control's project with a form of its own, TcHost, that has one instance of it), compiles
it with lbvc and runs it with the Spy's connection (runtime/forms/spy.inc), through which it

  - calls the members of the control (Control > Invoke Methods...: the dialog of TSTCON32, VB-TESTS/DEV-45 tc9-tc11:
    Method Name "Value (PropGet)" / "Value (PropPut)" / "Refresh (Method)", Parameters, Parameter Value and Type, Set
    Value, Return Value "5 (VT_I4)", Exception Description and Source);
  - logs its events ("UserControl11: Changed {NewValue=5}", "UserControl11: Property Change: Value": tc12);
  - shows its property bag (Control > Save to Property Bag...: Property, Value, Type, as tc13: what its
    WriteProperties writes);
  - saves that state into a file (Control > Save State..., the lines of a .frm) and starts the control again from it
    (Control > Load State...: its ReadProperties reads them, as from a form).

The control's window is the TcHost form of that program; where the windowing system lets it (X11, Windows) it is
put inside the Test Container.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

from PyQt6.QtCore import Qt, QProcess, QProcessEnvironment, QTimer
from PyQt6.QtGui import QFontDatabase, QWindow
from PyQt6.QtWidgets import (QMainWindow, QWidget, QVBoxLayout, QHBoxLayout, QGridLayout, QSplitter, QListWidget,
                             QDialog, QLabel, QComboBox, QLineEdit, QPushButton, QTableWidget, QTableWidgetItem,
                             QAbstractItemView, QHeaderView, QDialogButtonBox, QFileDialog, QMessageBox, QApplication,
                             QListWidgetItem)

from .spy import SpyServer, spy_server_name

TITLE = "ActiveX Control Test Container"
NO_CONTROL = "Insert a control first (Edit > Insert New Control...)."
VTS = ("VT_EMPTY", "VT_I2", "VT_I4", "VT_R4", "VT_R8", "VT_CY", "VT_DATE", "VT_BSTR", "VT_BOOL", "VT_UI1", "VT_VARIANT")
VT_OF = {"integer": "VT_I2", "long": "VT_I4", "single": "VT_R4", "double": "VT_R8", "currency": "VT_CY", "date": "VT_DATE",
         "string": "VT_BSTR", "boolean": "VT_BOOL", "byte": "VT_UI1", "ole_color": "VT_I4", "variant": "VT_VARIANT",
         "longlong": "VT_I8", "olecolor": "VT_I4", "": "VT_VARIANT"}
ARG_OF = {"VT_I2": "I", "VT_I4": "L", "VT_R4": "F", "VT_R8": "D", "VT_CY": "C", "VT_DATE": "S", "VT_BSTR": "S",
          "VT_BOOL": "B", "VT_UI1": "Y", "VT_EMPTY": "E", "VT_VARIANT": "S", "VT_I8": "D"}
KINDS = {"get": "PropGet", "let": "PropPut", "set": "PropPutRef", "sub": "Method", "function": "Method"}

# ------------------------------------------------------------------ the control's source
PROC_RE = re.compile(r"^\s*(?:(Public|Private|Friend)\s+)?(?:Static\s+)?(Property\s+(Get|Let|Set)|Sub|Function)\s+(\w+)\s*"
                     r"(?:\((.*)\))?\s*(?:As\s+([\w.]+)(?:\s*\(\s*\))?)?", re.I)
EVENT_RE = re.compile(r"^\s*(?:Public\s+)?Event\s+(\w+)\s*(?:\((.*)\))?", re.I)
PARAM_RE = re.compile(r"^\s*(Optional\s+)?(ByVal\s+|ByRef\s+)?(ParamArray\s+)?(\w+)\s*(\(\s*\))?\s*(?:As\s+([\w.]+))?", re.I)


def _params(text):
    out = []
    for p in (text or "").split(","):
        p = p.split("=")[0].strip()
        if not p:
            continue
        m = PARAM_RE.match(p)
        if m:
            out.append((m.group(4), (m.group(6) or "Variant"), bool(m.group(1))))
    return out


def parse_ctl(path, encoding="cp1252"):
    """a user control: its name, size (twips), members [(name, kind, params, type)] and events {lower: (name,
    [param names])}"""
    text = open(path, encoding=encoding, errors="replace").read()
    name = os.path.splitext(os.path.basename(path))[0]
    m = re.search(r"^Begin\s+VB\.UserControl\s+(\w+)", text, re.M | re.I)
    if m:
        name = m.group(1)
    size = []
    for k in ("ClientWidth", "ClientHeight"):
        m = re.search(r"^\s*%s\s*=\s*(\d+)" % k, text, re.M)
        size.append(int(m.group(1)) if m else 2400 if k == "ClientWidth" else 1800)
    members, events = [], {}
    lines = text.replace("\r\n", "\n").split("\n")
    i = 0
    while i < len(lines):                       # the continued lines ( _) joined
        ln = lines[i]
        while ln.rstrip().endswith(" _") and i + 1 < len(lines):
            i += 1
            ln = ln.rstrip()[:-1] + " " + lines[i].strip()
        i += 1
        if ln.lstrip().startswith("'"):
            continue
        e = EVENT_RE.match(ln)
        if e:
            events[e.group(1).lower()] = (e.group(1), [p[0] for p in _params(e.group(2))])
            continue
        p = PROC_RE.match(ln)
        if not p or (p.group(1) or "Public").lower() not in ("public",):
            continue
        what = (p.group(3) or p.group(2)).lower()
        if "_" in p.group(4) and p.group(4).lower().startswith(("usercontrol_", "class_")):
            continue
        members.append((p.group(4), KINDS[what.split()[-1]], _params(p.group(5)), p.group(6) or ("" if what == "sub" else "Variant")))
    return {"name": name, "size": size, "members": members, "events": events, "path": path}


def vbp_files(vbp):
    """the files of a project: (key, relative path) of Form=, Module=, Class=, UserControl=, PropertyPage= ..."""
    out = []
    for ln in open(vbp, encoding="cp1252", errors="replace").read().splitlines():
        k, _, v = ln.partition("=")
        k = k.strip()
        if k in ("Form", "Module", "Class", "UserControl", "PropertyPage", "Designer", "UserDocument", "RelatedDoc",
                 "ResFile32"):
            f = v.split(";")[-1].strip().strip('"')
            out.append((k, f))
    return out


def frm_value(v, vt):
    """a value of the property bag as a line of a .frm writes it"""
    if vt == "VT_BSTR":
        return '"%s"' % v.replace('"', '""')
    if vt == "VT_BOOL":
        return "-1  'True" if v.lower() == "true" else "0   'False"
    return v


def host_project(ctl, vbp, out, state=None, codepage="cp1252"):
    """the program around the control in the folder out: its .vbp (the control's project made a Standard EXE with
    TcHost first), TcHost.frm with one instance of the control; state: the .frm lines of its properties"""
    info = parse_ctl(ctl, codepage)
    os.makedirs(out, exist_ok=True)
    pname = "TcProject"
    lines = []
    if vbp:
        base = os.path.dirname(os.path.abspath(vbp))
        for ln in open(vbp, encoding=codepage, errors="replace").read().splitlines():
            k = ln.partition("=")[0].strip()
            if k == "Name":
                pname = ln.partition("=")[2].strip().strip('"') or pname
            if k in ("Type", "Startup", "ExeName32", "Command32", "StartMode", "CompatibleMode", "CompatibleEXE32",
                     "VersionCompatible32", "Path32", "ThreadingModel"):
                continue
            lines.append(ln)
        for k, f in vbp_files(vbp):
            src = os.path.join(base, f.replace("\\", os.sep))
            dst = os.path.join(out, os.path.basename(src))
            for x in (src,) + tuple(os.path.splitext(src)[0] + e for e in (".frx", ".ctx", ".pgx", ".dsx", ".FRX", ".CTX")):
                if os.path.isfile(x):
                    shutil.copy(x, os.path.join(out, os.path.basename(x)))
            lines = [ln.replace(f, os.path.basename(dst)) if ln.partition("=")[0].strip() == k and f in ln else ln for ln in lines]
    else:
        lines = ['UserControl=%s' % os.path.basename(ctl), 'Name="%s"' % pname]
        for x in (ctl, os.path.splitext(ctl)[0] + ".ctx"):
            if os.path.isfile(x):
                shutil.copy(x, os.path.join(out, os.path.basename(x)))
    w, h = info["size"]
    props = "".join("      %-16s=   %s\n" % (k, v) for k, v in (state or []))
    frm = ("VERSION 5.00\nBegin VB.Form TcHost\n   Caption         =   \"Test Container\"\n"
           "   ClientHeight    =   %d\n   ClientLeft      =   60\n   ClientTop       =   345\n   ClientWidth     =   %d\n"
           "   LinkTopic       =   \"TcHost\"\n   ScaleHeight     =   %d\n   ScaleWidth      =   %d\n"
           "   StartUpPosition =   3  'Windows Default\n"
           "   Begin %s.%s %s1\n      Height          =   %d\n      Left            =   120\n      TabIndex        =   0\n"
           "      Top             =   120\n      Width           =   %d\n%s   End\nEnd\n"
           "Attribute VB_Name = \"TcHost\"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\n"
           "Attribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\nOption Explicit\n"
           "' the form of the ActiveX Control Test Container of LinBASIC Studio: one instance of the control\n"
           % (h + 240, w + 240, h + 240, w + 240, pname, info["name"], info["name"], h, w, props))
    with open(os.path.join(out, "TcHost.frm"), "w", encoding=codepage, newline="\r\n") as f:
        f.write(frm)
    vbpo = os.path.join(out, "TcHost.vbp")
    body = ["Type=Exe", "Form=TcHost.frm"] + [ln for ln in lines if ln.strip()] + ['Startup="TcHost"', 'ExeName32="TcHost.exe"']
    with open(vbpo, "w", encoding=codepage, newline="\r\n") as f:
        f.write("\n".join(body) + "\n")
    return vbpo, info


def compile_host(vbpo, exe, codepage="cp1252"):
    """lbvc of the program: "" or the compiler's message"""
    from .runner import lbvc_command
    r = subprocess.run(lbvc_command() + [vbpo, "-o", exe, "--codepage", codepage], capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    if r.returncode != 0 or not (os.path.exists(exe) or os.path.exists(exe + ".exe")):
        return (r.stderr + r.stdout).strip() or "the compiler failed"
    return ""


def _vt(t):
    return VT_OF.get((t or "").lower(), "VT_DISPATCH" if t and "." in t or (t or "").lower() in ("object", "picture", "stdfont", "font") else "VT_VARIANT")


def method_entries(members):
    """the Method Name list: "Value (PropGet)", "Value (PropPut)", "Refresh (Method)"; (label, member, calltype,
    params [(name, VT)])"""
    out = []
    for name, kind, params, typ in members:
        ps = [(p[0], _vt(p[1])) for p in params]
        if kind == "PropGet":
            out.append(("%s (PropGet)" % name, name, "get", ps, _vt(typ)))
        elif kind in ("PropPut", "PropPutRef"):
            out.append(("%s (%s)" % (name, kind), name, "let", ps[:-1], ps[-1][1] if ps else "VT_VARIANT"))
        else:
            out.append(("%s (Method)" % name, name, "call", ps, _vt(typ)))
    return sorted(out, key=lambda e: e[0].lower())


class InvokeDialog(QDialog):
    """Control > Invoke Methods... (TSTCON32's dialog)"""

    def __init__(self, tc):
        super().__init__(tc)
        self.tc = tc
        self.setWindowTitle("Invoke Methods")
        g = QGridLayout(self)
        g.addWidget(QLabel("Method &Name:"), 0, 0, 1, 2)
        self.method = QComboBox()
        self.entries = method_entries(tc.info["members"]) if tc.info else []
        for e in self.entries:
            self.method.addItem(e[0])
        g.addWidget(self.method, 1, 0, 1, 2)
        g.addWidget(QLabel("Parameters:"), 2, 0, 1, 2)
        self.params = QTableWidget(0, 3)
        self.params.setHorizontalHeaderLabels(["Parameter", "Value", "Type"])
        self.params.verticalHeader().setVisible(False)
        self.params.setSelectionBehavior(QAbstractItemView.SelectionBehavior.SelectRows)
        self.params.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
        self.params.horizontalHeader().setSectionResizeMode(1, QHeaderView.ResizeMode.Stretch)
        g.addWidget(self.params, 3, 0, 1, 3)
        g.addWidget(QLabel("Parameter &Value:"), 4, 0)
        g.addWidget(QLabel("Parameter &Type:"), 4, 1)
        self.pvalue = QLineEdit()
        self.ptype = QComboBox()
        self.ptype.addItems(VTS)
        self.set_btn = QPushButton("&Set Value")
        g.addWidget(self.pvalue, 5, 0)
        g.addWidget(self.ptype, 5, 1)
        g.addWidget(self.set_btn, 5, 2)
        g.addWidget(QLabel("Return Value:"), 6, 0, 1, 2)
        self.ret = QLineEdit()
        self.ret.setReadOnly(True)
        g.addWidget(self.ret, 7, 0)
        g.addWidget(QLabel("Exception Description"), 8, 0, 1, 2)
        self.exdesc = QLineEdit()
        self.exdesc.setReadOnly(True)
        g.addWidget(self.exdesc, 9, 0, 1, 2)
        g.addWidget(QLabel("Exception Source:"), 10, 0, 1, 2)
        self.exsrc = QLineEdit()
        self.exsrc.setReadOnly(True)
        g.addWidget(self.exsrc, 11, 0)
        self.invoke_btn = QPushButton("&Invoke")
        self.invoke_btn.setDefault(True)
        close = QPushButton("Close")
        g.addWidget(self.invoke_btn, 0, 2)
        g.addWidget(close, 1, 2)
        close.clicked.connect(self.reject)
        self.invoke_btn.clicked.connect(self.invoke)
        self.set_btn.clicked.connect(self.set_value)
        self.params.currentCellChanged.connect(lambda *a: self.pick_param())
        self.method.currentIndexChanged.connect(self.fill)
        self.fill()
        self.resize(400, 400)

    def entry(self):
        i = self.method.currentIndex()
        return self.entries[i] if 0 <= i < len(self.entries) else None

    def fill(self):
        e = self.entry()
        self.params.setRowCount(0)
        if e is None:
            return
        ps = list(e[3]) + ([("Value", e[4] or "VT_VARIANT")] if e[2] == "let" else [])   # (a PropPut: its value last)
        for n, vt in ps:
            r = self.params.rowCount()
            self.params.insertRow(r)
            for k, v in enumerate((n, "", vt)):
                self.params.setItem(r, k, QTableWidgetItem(v))
        has = bool(ps)
        for w in (self.pvalue, self.ptype, self.set_btn):
            w.setEnabled(has)
        if has:
            self.params.setCurrentCell(0, 0)

    def pick_param(self):
        r = self.params.currentRow()
        if r < 0:
            return
        self.pvalue.setText(self.params.item(r, 1).text())
        self.ptype.setCurrentText(self.params.item(r, 2).text() if self.params.item(r, 2).text() in VTS else "VT_BSTR")

    def set_value(self):
        r = self.params.currentRow()
        if r < 0:
            return
        self.params.item(r, 1).setText(self.pvalue.text())
        self.params.item(r, 2).setText(self.ptype.currentText())
        if r + 1 < self.params.rowCount():
            self.params.setCurrentCell(r + 1, 0)

    def invoke(self):
        e = self.entry()
        if e is None:
            return
        args = ["%s:%s" % (ARG_OF.get(self.params.item(r, 2).text(), "S"), self.params.item(r, 1).text())
                for r in range(self.params.rowCount())]
        res = self.tc.invoke(e[2], e[1], args)
        self.show_result(res)

    def show_result(self, res):
        self.exdesc.clear()
        self.exsrc.clear()
        self.ret.clear()
        if not res:
            self.exdesc.setText("The control's program does not answer.")
        elif res[0] == "ok":
            if len(res) > 2 and res[2] != "VT_EMPTY":
                self.ret.setText("%s (%s)" % (res[1], res[2]))
        else:
            self.exdesc.setText(res[2] if len(res) > 2 else "")
            self.exsrc.setText(res[3] if len(res) > 3 else "")
            self.ret.setText("Error %s" % (res[1] if len(res) > 1 else ""))


class BagDialog(QDialog):
    """Control > Save to Property Bag... (TSTCON32: Property, Value, Type)"""

    def __init__(self, parent, rows):
        super().__init__(parent)
        self.setWindowTitle("Property Bag")
        lay = QVBoxLayout(self)
        t = QTableWidget(0, 3)
        t.setHorizontalHeaderLabels(["Property", "Value", "Type"])
        t.verticalHeader().setVisible(False)
        t.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
        for r in rows:
            i = t.rowCount()
            t.insertRow(i)
            for k in range(3):
                t.setItem(i, k, QTableWidgetItem(r[k + 1] if len(r) > k + 1 else ""))
        t.horizontalHeader().setSectionResizeMode(1, QHeaderView.ResizeMode.Stretch)
        lay.addWidget(t)
        self.table = t
        self.resize(400, 240)


class InsertDialog(QDialog):
    """Edit > Insert New Control...: the user controls of the open project, or a .ctl file"""

    def __init__(self, parent, controls):
        super().__init__(parent)
        self.setWindowTitle("Insert Control")
        lay = QHBoxLayout(self)
        self.list = QListWidget()
        for path, vbp in controls:
            it = QListWidgetItem(os.path.splitext(os.path.basename(path))[0])
            it.setData(Qt.ItemDataRole.UserRole, (path, vbp))
            self.list.addItem(it)
        if self.list.count():
            self.list.setCurrentRow(0)
        lay.addWidget(self.list, 1)
        col = QVBoxLayout()
        ok = QPushButton("OK")
        ok.setDefault(True)
        cancel = QPushButton("Cancel")
        browse = QPushButton("&Browse...")
        for b in (ok, cancel):
            col.addWidget(b)
        col.addSpacing(12)
        col.addWidget(browse)
        col.addStretch()
        lay.addLayout(col)
        ok.clicked.connect(self.accept)
        cancel.clicked.connect(self.reject)
        browse.clicked.connect(self.browse)
        self.list.itemDoubleClicked.connect(lambda *a: self.accept())
        self.choice = None
        self.resize(380, 220)

    def browse(self):
        f, _ = QFileDialog.getOpenFileName(self, "Insert Control", os.getcwd(), "User Controls (*.ctl *.CTL)")
        if f:
            self.choice = (f, None)
            self.accept()

    def picked(self):
        if self.choice:
            return self.choice
        it = self.list.currentItem()
        return it.data(Qt.ItemDataRole.UserRole) if it else None


class TestContainer(QMainWindow):
    def __init__(self, project=None, codepage="cp1252"):
        super().__init__()
        self.project = project
        self.codepage = codepage
        self.info = None
        self.ctl = self.vbp = None
        self.proc = self.server = self.link = None
        self.ctl_id = None
        self.tmp = None
        self.logging = True
        self.embedded = None
        self.setWindowTitle(TITLE)
        mb = self.menuBar()
        m = mb.addMenu("&File")
        m.addAction("&New", self.clear)
        m.addSeparator()
        m.addAction("E&xit", self.close)
        m = mb.addMenu("&Edit")
        m.addAction("Insert New &Control...", self.insert_dialog)
        self.a_delete = m.addAction("&Delete", self.clear)
        m = mb.addMenu("&Control")
        self.ctl_actions = [m.addAction("&Invoke Methods...", self.invoke_dialog),
                            m.addAction("Save to Property &Bag...", self.bag_dialog),
                            m.addAction("&Save State...", self.save_state),
                            m.addAction("&Load State...", self.load_state)]
        m.addSeparator()
        self.a_log = m.addAction("&Logging", self.toggle_log)
        self.a_log.setCheckable(True)
        self.a_log.setChecked(True)
        sp = QSplitter(Qt.Orientation.Vertical)
        self.area = QWidget()
        self.area_lay = QVBoxLayout(self.area)
        self.note = QLabel("")
        self.note.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.area_lay.addWidget(self.note)
        self.log = QListWidget()
        self.log.setFont(QFontDatabase.systemFont(QFontDatabase.SystemFont.FixedFont))
        sp.addWidget(self.area)
        sp.addWidget(self.log)
        sp.setSizes([300, 140])
        self.setCentralWidget(sp)
        self.status = self.statusBar()
        self.status.showMessage("For Help, press F1")
        self._enable()
        self.resize(720, 520)

    def _enable(self):
        on = self.link is not None and self.link.alive()
        for a in self.ctl_actions + [self.a_delete]:
            a.setEnabled(on)

    def project_controls(self):
        p = self.project
        if p is None or not getattr(p, "path", None):
            return []
        out = []
        for m in getattr(p, "modules", []):
            if getattr(m, "kind", "") == "UserControl" and getattr(m, "path", None):
                out.append((m.path, p.path))
        return out

    def insert_dialog(self):
        d = InsertDialog(self, self.project_controls())
        if d.exec() != QDialog.DialogCode.Accepted or not d.picked():
            return
        path, vbp = d.picked()
        self.insert(path, vbp)

    def insert(self, ctl, vbp=None, state=None):
        """the program around the control, compiled and started; False with a message"""
        self.clear()
        self.ctl, self.vbp = ctl, vbp
        self.tmp = tempfile.mkdtemp(prefix="lbtcon-")
        src = os.path.join(self.tmp, "src")
        vbpo, self.info = host_project(ctl, vbp, src, state, self.codepage)
        exe = os.path.join(self.tmp, "tchost" + (".exe" if os.name == "nt" else ""))
        QApplication.setOverrideCursor(Qt.CursorShape.WaitCursor)
        try:
            err = compile_host(vbpo, exe, self.codepage)
        finally:
            QApplication.restoreOverrideCursor()
        if err:
            QMessageBox.warning(self, TITLE, "The control could not be compiled:\n\n" + err)
            return False
        self.server = SpyServer(spy_server_name(self.tmp), self)
        p = QProcess(self)
        env = QProcessEnvironment.systemEnvironment()
        env.insert("VBRT_SPY", self.server.path())
        env.insert("VBRT_APP_PATH", os.path.dirname(os.path.abspath(ctl)))
        env.insert("VBRT_NO_ERRBOX", "1")
        p.setProcessEnvironment(env)
        p.setWorkingDirectory(os.path.dirname(os.path.abspath(ctl)))
        p.finished.connect(self._ended)
        self.server.connected.connect(self._connected)
        p.start(exe if os.path.exists(exe) else exe + ".exe", [])
        self.proc = p
        self.setWindowTitle("%s - %s" % (TITLE, self.info["name"]))
        self.note.setText("%s: starting ..." % self.info["name"])
        return True

    def _connected(self, link):
        self.link = link
        link.event.connect(self.on_event)
        link.closed.connect(self._enable)
        link.request(["tree"], "block", self._tree)

    def _tree(self, rows):
        host = None
        for r in rows:
            if len(r) >= 15 and r[4] == "U" and r[5].split(".")[-1].lower() == self.info["name"].lower() and self.ctl_id is None:
                self.ctl_id = r[1]
                self.ctl_name = r[6]
            if len(r) >= 15 and r[4] == "F":
                host = r
        if self.ctl_id is None:
            self.note.setText("The control is not in its program.")
            return
        if self.logging:
            self.link.send("events", 1)
        self._enable()
        self.note.setText("%s (%s)" % (self.ctl_name, self.info["name"]))
        if host is not None:
            self._embed(int(host[14] or 0))
        self.status.showMessage("UIActive")

    def _embed(self, winid):
        """the TcHost window inside the Test Container (X11, Windows); elsewhere it stays a window of its own"""
        if not winid or QApplication.platformName() not in ("xcb", "windows"):
            return
        try:
            win = QWindow.fromWinId(winid)
            box = QWidget.createWindowContainer(win, self.area)
        except Exception:                       # noqa: BLE001 - a window that cannot be taken in
            return
        self.embedded = box
        self.area_lay.insertWidget(0, box, 1)

    def _ended(self, *a):
        self.status.showMessage("The control's program ended.")
        self._enable()

    def clear(self):
        if self.link is not None:
            self.link.send("events", 0)
        if self.proc is not None and self.proc.state() != QProcess.ProcessState.NotRunning:
            self.proc.kill()
            self.proc.waitForFinished(3000)
        if self.server is not None:
            self.server.close()
        if self.embedded is not None:
            self.embedded.setParent(None)
            self.embedded.deleteLater()
            self.embedded = None
        self.proc = self.server = self.link = None
        self.ctl_id = None
        self.note.setText("")
        if self.tmp:
            shutil.rmtree(self.tmp, ignore_errors=True)
            self.tmp = None
        self.setWindowTitle(TITLE)
        self._enable()

    def wait_ready(self, ms=30000):
        """(the tests: until the control's program is connected and its control found)"""
        from PyQt6.QtCore import QElapsedTimer
        t = QElapsedTimer()
        t.start()
        while self.ctl_id is None and t.elapsed() < ms:
            QApplication.processEvents()
            if self.server is not None and self.link is None:
                self.server.server.waitForNewConnection(50)
            elif self.link is not None:
                self.link.sock.waitForReadyRead(50)
                self.link._read()
        return self.ctl_id is not None

    # ------------------------------------------------------------ the control
    def invoke(self, calltype, member, args):
        if self.link is None or self.ctl_id is None:
            return None
        return self.link.call([calltype, self.ctl_id, member] + list(args), "one")

    def bag(self):
        if self.link is None or self.ctl_id is None:
            return []
        return self.link.call(["bag", self.ctl_id]) or []

    def on_event(self, f):
        if not self.logging or f[2] != self.ctl_id:
            return
        name = self.info["name"] if self.info else f[3]
        if f[4] == "~propchange":
            line = "%s: Property Change: %s" % (name, f[5] if len(f) > 5 else "")
        else:
            ev = self.info["events"].get(f[4].lower()) if self.info else None
            if ev is None:                      # (the events of the extender: GotFocus, LostFocus ...)
                from .spy import event_name
                ev = (event_name(f[4]), [])
            args = f[5:]
            if args:
                names = ev[1] + ["arg%d" % k for k in range(len(ev[1]), len(args))]
                line = "%s: %s {%s}" % (name, ev[0], ", ".join("%s=%s" % (n, v) for n, v in zip(names, args)))
            else:
                line = "%s: %s" % (name, ev[0])
        self.log.addItem(line)
        self.log.scrollToBottom()

    def toggle_log(self):
        self.logging = self.a_log.isChecked()
        if self.link is not None:
            self.link.send("events", 1 if self.logging else 0)

    def invoke_dialog(self):
        if self.ctl_id is None:
            QMessageBox.information(self, TITLE, NO_CONTROL)
            return
        InvokeDialog(self).exec()

    def bag_dialog(self):
        if self.ctl_id is None:
            QMessageBox.information(self, TITLE, NO_CONTROL)
            return
        BagDialog(self, self.bag()).exec()

    def state_lines(self):
        """the property bag as the lines of a .frm: [(name, value)]"""
        out = []
        for r in self.bag():
            if len(r) >= 4 and r[3] not in ("VT_DISPATCH", "VT_UNKNOWN", "VT_ARRAY", "VT_EMPTY"):
                out.append((r[1], frm_value(r[2], r[3])))
        return out

    def save_state(self, path=None):
        if self.ctl_id is None:
            return False
        if not path:
            path, _ = QFileDialog.getSaveFileName(self, "Save State", os.getcwd(), "Control State (*.tcs)")
        if not path:
            return False
        with open(path, "w", encoding="utf-8") as f:
            f.write("' ActiveX Control Test Container of LinBASIC Studio: the state of %s\n" % self.info["name"])
            for k, v in self.state_lines():
                f.write("%s = %s\n" % (k, v))
        return True

    def load_state(self, path=None):
        if self.ctl is None:
            return False
        if not path:
            path, _ = QFileDialog.getOpenFileName(self, "Load State", os.getcwd(), "Control State (*.tcs)")
        if not path:
            return False
        state = []
        for ln in open(path, encoding="utf-8").read().splitlines():
            if ln.startswith("'") or "=" not in ln:
                continue
            k, _, v = ln.partition("=")
            state.append((k.strip(), v.strip()))
        return self.insert(self.ctl, self.vbp, state)

    def closeEvent(self, e):
        self.clear()
        super().closeEvent(e)


def main_standalone(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    app = QApplication.instance() or QApplication(sys.argv[:1])
    from . import paths
    paths.set_app_icon(app)                     # (phase 47)
    w = TestContainer()
    w.show()
    if argv:
        QTimer.singleShot(0, lambda: w.insert(argv[0], argv[1] if len(argv) > 1 else None))
    return app.exec()


if __name__ == "__main__":
    sys.exit(main_standalone())
