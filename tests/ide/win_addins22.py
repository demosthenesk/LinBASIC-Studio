"""The add-ins of phase 22 in the IDE on Windows (the portable package: Python 3.8 + PyQt5, tcc), in a Windows of the VM:
the Add-In Toolbar (its button runs the API Viewer), the Template Manager (a snippet, the File Menu and the Mover ListBox
into a project that Make builds), the Wizard Manager (a new wizard project, a step added, Make: the add-in, started as
the Add-In Toolbar starts it).
    <python of the package> win_addins22.py <the package> <a work folder>      -> PASS / FAIL lines
Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later."""
import os
import sys
import tempfile
import time
import traceback

PKG, OUT = sys.argv[1], sys.argv[2]
sys.path.insert(0, os.path.join(PKG, "ide"))
sys.path.insert(0, os.path.join(PKG, "compiler"))
work = tempfile.mkdtemp(prefix="lbwin22-")
os.environ["LBVC_REGISTRY"] = os.path.join(work, "components.json")
os.environ.setdefault("QT_QPA_PLATFORM", "windows")

from lbstudio import paths, settings  # noqa: E402

paths.set_config_dir(os.path.join(work, "config"))
paths.ensure_user_files()
settings.init()
settings.S["codepage"] = "cp1252"

from PyQt6.QtWidgets import QApplication, QFileDialog, QMessageBox  # noqa: E402

app = QApplication(sys.argv[:1])
QMessageBox.information = lambda *a, **k: None
QMessageBox.warning = lambda *a, **k: None
from lbstudio.mainwindow import MainWindow  # noqa: E402
from lbstudio import resedit as R, templmgr as TM, wizmgr as WM, addinhost as AH  # noqa: E402
from lbstudio.dialogs import MakeDialog  # noqa: E402
import glob  # noqa: E402

MakeDialog.exec = lambda self: 1                # (Make: the target and the file the dialog proposes)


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


def saves(*files):
    it = iter(files)
    QFileDialog.getSaveFileName = lambda *a, **k: (next(it), "")


def check(name, f):
    try:
        f()
        log(f"PASS {name}")
        return True
    except Exception:                           # noqa: BLE001
        log(f"FAIL {name}")
        traceback.print_exc()
        sys.stdout.flush()
        return False


def t_aitool():
    w = MainWindow()
    w.show()
    am = R.AddInManagerDialog(w)
    am.state[R.AITOOL] = [True, False, False]
    am._ok()
    w.apply_addins()
    w.S["aitool_items"] = [R.APIVIEW]
    w.aitool.fill()
    assert w.aitool.tb is not None and w.aitool.press(R.APIVIEW)
    assert w._apiviewer.isVisible() and not w.apiviewer_loaded
    w._apiviewer.close()
    w.S["addin_aitool_startup"] = False
    w.close()


def t_tempmgr():
    d = os.path.join(OUT, "tm")
    os.makedirs(d, exist_ok=True)
    w = MainWindow()
    w.show()
    p = w.project
    frm = p.module("Form1")
    TM.add_template(w, "menu", frm, dict(TM.templates(w, "menu"))["File Menu"])
    TM.add_template(w, "controls", frm, dict(TM.templates(w, "controls"))["Mover ListBox"])
    w.add_module("Module")
    TM.add_template(w, "code", p.module("Module1"), dict(TM.templates(w, "code"))["INI Files"])
    for fn in ("Form1.frm", "Form1.frx", "Module1.bas", "Project1.vbp", "Project1.exe"):
        if os.path.exists(os.path.join(d, fn)):
            os.remove(os.path.join(d, fn))
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Project1.vbp"))
    w.save_project()
    assert os.path.getsize(os.path.join(d, "Form1.frx")) > 400
    w.make_exe()
    assert pump(lambda: w.runner.state == "design" and glob.glob(os.path.join(d, "**", "Project1.exe"), recursive=True),
                600), w.output.toPlainText()[-2000:]
    for m in p.modules:
        m.dirty = False
    p.dirty = False
    w.close()


def t_wizmgr():
    d = os.path.join(OUT, "wiz")
    os.makedirs(d, exist_ok=True)
    for fn in os.listdir(d):
        os.remove(os.path.join(d, fn))
    w = MainWindow()
    w.show()
    w.addin_question = lambda *a, **k: "yes"
    saves(os.path.join(d, "MyWizard.vbp"))
    wm = WM.open_manager(w)
    assert w.project.name == "MyWizard" and wm.steps() == WM.STEPS, wm.steps()
    wm.ask_name = lambda: "Options"
    wm.add_step()
    assert wm.steps()[-2:] == ["Options", "Finished!"]
    wm.move_off()
    saves(os.path.join(d, "MyWizard.dll"))
    w.save_project()
    w.make_exe()
    assert pump(lambda: w.runner.state == "design" and any(a["progid"] == "MyWizard.Connect"
                                                           for a in AH.user_addins(w)), 600), \
        w.output.toPlainText()[-2000:]       # (on Windows the program is MyWizard.dll.exe)
    reg = [a for a in AH.user_addins(w) if a["progid"] == "MyWizard.Connect"]
    assert reg and reg[0]["name"] == "My Wizard", AH.user_addins(w)
    h = AH.run_external(w, "MyWizard.Connect")
    pump(lambda: False, 2)
    assert h is not None and h.running() and not w.addin_errors, w.addin_errors
    w.unload_user_addins(shutdown=True)
    w.S["user_addins"] = []
    for m in w.project.modules:
        m.dirty = False
    w.project.dirty = False
    w.close()


ok = [check(n, f) for n, f in (("aitool", t_aitool), ("tempmgr", t_tempmgr), ("wizmgr", t_wizmgr))]
log("all passed" if all(ok) else "some failed")
