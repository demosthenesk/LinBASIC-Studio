"""F5 in the IDE on Windows (Phase 21, open items): what tests/ide t_types does on Linux, with the Windows IDE (the
portable package: Python 3.8 + PyQt5, tcc) in a Windows of the VM:
  1. a Standard EXE: F5 (tcc, the debugger's named pipe), Debug.Print in the Immediate window, a break point in
     Form_Load, its line, F5 again, the end;
  2. an ActiveX DLL (tests/comsrv/lbsrv1) with Project Properties > Debugging "Start program": the COM server made
     with the hooks of the debugger in a temporary folder, registered (regsvr32), <server>.dbg; the program
     (comcli.exe) creates its objects: break points in CCalc (Add, Property Let Value) stop in the IDE, the locals
     there, F5; its Err.Raise stops too (Break in Class Module), Alt+F5 gives the error to the program; the program
     ends, the server unregistered, the IDE back in design.
    <python of the package> win_f5.py <the package> <lbsrv1 folder> <comcli.exe>      -> PASS / FAIL lines
Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later."""
import os
import shutil
import sys
import tempfile
import time
import traceback

PKG, SRV, CLI = sys.argv[1], sys.argv[2], sys.argv[3]
sys.path.insert(0, os.path.join(PKG, "ide"))
sys.path.insert(0, os.path.join(PKG, "compiler"))
work = tempfile.mkdtemp(prefix="lbwinf5-")
os.environ["LBVC_REGISTRY"] = os.path.join(work, "components.json")
os.environ.setdefault("QT_QPA_PLATFORM", "windows")

from lbstudio import paths, settings  # noqa: E402  (the names of PyQt6 for PyQt5: lbstudio/__init__.py)

paths.set_config_dir(os.path.join(work, "config"))
paths.ensure_user_files()
settings.init()
settings.S["codepage"] = "cp1252"

from PyQt6.QtWidgets import QApplication, QFileDialog, QMessageBox  # noqa: E402

app = QApplication(sys.argv[:1])
QMessageBox.information = lambda *a, **k: None
QMessageBox.warning = lambda *a, **k: None
from lbstudio.mainwindow import MainWindow  # noqa: E402


def log(s):
    print(s)
    sys.stdout.flush()


def pump(cond, seconds):
    t0 = time.time()
    while time.time() - t0 < seconds:
        app.processEvents()
        time.sleep(0.02)
        if cond():
            return True
    return False


def done(w):
    for m in w.project.modules:
        m.dirty = False
    w.project.dirty = False
    w.close()


def t_exe():
    w = MainWindow()
    w.show()
    f = w.project.module("Form1")
    w.open_code(f).editor.setText('Private Sub Form_Load()\n    Dim n As Long\n    n = 6 * 7\n'
                                  '    Debug.Print "hello"; n\n    Unload Me\nEnd Sub\n')
    out, breaks = [], []
    w.runner.output.connect(out.append)
    w.runner.broke.connect(lambda mod, ln, why, det: breaks.append((mod, ln - f.code_offset() - 1, why)))
    w.runner.bp_provider = lambda: [("Form1", f.code_offset() + 1 + 3)]     # the line of Debug.Print
    w.run_start()
    ok = pump(lambda: w.runner.state == "break", 180)
    log(f"exe: break {breaks} (state {w.runner.state})")
    got = []
    if ok:
        w.runner.request("locals", lambda rows: got.extend(rows), multi=True)
        pump(lambda: not w.runner.pending, 30)
        log("exe: locals " + " ".join("=".join(r[1:4:2]) for r in got if r and r[0] == "var"))
        w.runner.resume("go")
    pump(lambda: w.runner.state == "design", 60)
    text = "".join(out)
    log(f"exe: output {text.strip()!r}, state {w.runner.state}")
    good = ok and breaks == [("Form1", 3, "bp")] and any(r[1] == "n" and r[3] == "42" for r in got if len(r) > 3) and \
        "hello" in text and "42" in text and w.runner.state == "design"
    done(w)
    return good


def t_component():
    d = os.path.join(work, "lbsrv1")
    shutil.copytree(SRV, d)
    w = MainWindow()
    w.show()
    w.open_project(os.path.join(d, "LbSrv1.vbp"))
    log(f"dll: project {w.project.name} {w.project.ptype}")
    m = w.project.module("CCalc")
    breaks, infos = [], []
    w.runner.info.connect(lambda t, k: infos.append(t))
    w.runner.bp_provider = lambda: [("CCalc", 57), ("CCalc", 44)]          # Add = a + b; RaiseEvent Changed(v, c)
    seen = []

    def broke(mod, ln, why, det):
        breaks.append((mod, ln, why))
        got = []
        w.runner.request("locals", lambda rows: got.extend(rows), multi=True)
        pump(lambda: not w.runner.pending, 30)
        seen.append(" ".join("=".join(r[1:4:2]) for r in got if r and r[0] == "var"))
        # Break in Class Module (the default) stops at its Err.Raise: Alt+F5 goes on with the error (to the program)
        w.runner.resume("errgo" if why == "error" else "go")
    w.runner.broke.connect(broke)
    w.runner.start_component(w.project, w.codepage(), 2, CLI)
    pump(lambda: w.runner.state == "running", 300)
    log(f"dll: {w.runner.state} after the compile; " + " | ".join(infos))
    pump(lambda: w.runner.state == "design", 180)
    log(f"dll: breaks {breaks}")
    log(f"dll: locals {seen}")
    log(f"dll: state {w.runner.state}; " + " | ".join(infos))
    good = breaks == [("CCalc", 57, "bp"), ("CCalc", 44, "bp"), ("CCalc", 96, "error"), ("CCalc", 44, "bp"),
                      ("CCalc", 44, "bp")] and seen[:3] == ["a=2 b=3 Add=0", "v=7 c=False", "n=2 Fail=0"] and \
        w.runner.state == "design" and any("unregistered" in i for i in infos)
    del m
    done(w)
    return good


ok = True
for name, t in (("exe", t_exe), ("component", t_component)):
    try:
        r = t()
    except Exception:                           # noqa: BLE001 - the report
        traceback.print_exc()
        r = False
    log(("PASS " if r else "FAIL ") + name)
    ok &= r
log("win_f5: " + ("all passed" if ok else "FAILED"))
shutil.rmtree(work, ignore_errors=True)
sys.exit(0 if ok else 1)
