"""The temporary folder of the IDE on Windows (MR, Discord 2026-12-08), in the portable package in a Windows of the VM:
by default %TEMP%\\LinBASIC Studio; F5 builds and runs its program there (tcc, a path with a space), the program keeps
the system's TEMP; Tools > Options > Environment > Temporary folder moves it (F5 and Make); nothing of LinBASIC Studio is
left in the system's %TEMP%; lbvc --temp.
    <python of the package> win_tempdir.py <the package> <a work folder>      -> PASS / FAIL lines
Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later."""
import glob
import os
import subprocess
import sys
import tempfile
import time
import traceback

PKG, OUT = sys.argv[1], sys.argv[2]
sys.path.insert(0, os.path.join(PKG, "ide"))
sys.path.insert(0, os.path.join(PKG, "compiler"))
SYS_TEMP = tempfile.gettempdir()
LOCAL = os.path.join((os.environ.get("SystemDrive") or "C:") + "\\", "lb tmp")
work = tempfile.mkdtemp(prefix="lbwintmp-")
os.environ["LBVC_REGISTRY"] = os.path.join(work, "components.json")
os.environ.setdefault("QT_QPA_PLATFORM", "windows")

from lbstudio import paths, settings  # noqa: E402

paths.set_config_dir(os.path.join(work, "config"))
paths.ensure_user_files()
settings.init()
settings.S["codepage"] = "cp1252"
paths.set_temp_dir("")                          # (as app.py does)

from PyQt6.QtWidgets import QApplication, QFileDialog, QMessageBox  # noqa: E402

app = QApplication(sys.argv[:1])
QMessageBox.information = lambda *a, **k: None
QMessageBox.warning = lambda *a, **k: None
from lbstudio.mainwindow import MainWindow  # noqa: E402
from lbstudio.dialogs import MakeDialog, OptionsDialog  # noqa: E402

MakeDialog.exec = lambda self: 1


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


CODE = ("Option Explicit\r\n\r\nSub Main()\r\n    Dim f As Integer\r\n    f = FreeFile\r\n"
        "    Open App.Path & \"\\out.txt\" For Output As #f\r\n"
        "    Print #f, \"[\" & Environ$(\"TEMP\") & \"|\" & Environ$(\"TMP\") & \"]\"\r\n    Close #f\r\nEnd Sub\r\n")


def ours_in_system_temp():
    return [n for n in os.listdir(SYS_TEMP) if n.startswith(("lbstudio-", "lbvc-", "lbax"))]


def run_project(d, tmp):
    os.makedirs(d, exist_ok=True)
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Module")
    w.open_code(p.module("Module1")).editor.setText(CODE)
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "TempDir.vbp"))
    assert w.save_project()
    before = set(ours_in_system_temp())
    w.run_start()
    exe = w.runner.exe
    assert os.path.normcase(os.path.commonpath([exe, tmp])) == os.path.normcase(tmp), (exe, tmp)
    assert pump(lambda: w.runner.state == "design" and os.path.isfile(os.path.join(d, "out.txt")), 300), \
        w.output.toPlainText()[-2000:]
    out = open(os.path.join(d, "out.txt")).read().strip()
    want = "[" + os.environ.get("TEMP", "") + "|" + os.environ.get("TMP", "") + "]"
    assert out == want, (out, want)             # the program: the system's TEMP
    new = set(ours_in_system_temp()) - before
    assert not new, new                          # nothing of ours in the system's %TEMP%
    return w


def t_default():
    tmp = paths.default_temp_dir()
    assert tmp == os.path.join(SYS_TEMP, "LinBASIC Studio") and tempfile.gettempdir() == tmp, (tmp, SYS_TEMP)
    w = run_project(os.path.join(OUT, "def"), tmp)
    w.project.dirty = False
    for m in w.project.modules:
        m.dirty = False
    w.close()


def t_option():
    tmp = os.path.join(LOCAL, "custom")         # (a local folder with a space in its path)
    w = MainWindow()
    dlg = OptionsDialog(w)
    assert dlg.temp_dir.placeholderText() == paths.default_temp_dir()
    dlg.temp_dir.setText(tmp)
    dlg._ok()
    assert tempfile.gettempdir() == tmp and os.path.isdir(tmp) and not paths.TEMP_ERROR, paths.TEMP_ERROR
    w.close()
    d = os.path.join(OUT, "opt")
    w = run_project(d, tmp)
    for f in glob.glob(os.path.join(d, "**", "*.exe"), recursive=True):
        os.remove(f)
    before = set(ours_in_system_temp())
    w.make_exe()
    assert pump(lambda: w.runner.state == "design" and glob.glob(os.path.join(d, "**", "*.exe"), recursive=True),
                600), w.output.toPlainText()[-2000:]
    assert not set(ours_in_system_temp()) - before, ours_in_system_temp()
    w.project.dirty = False
    for m in w.project.modules:
        m.dirty = False
    w.close()
    settings.S["temp_dir"] = ""
    paths.set_temp_dir("")


def t_lbvc():
    c = os.path.join(LOCAL, "lbvc temp")
    bas = os.path.join(OUT, "m.bas")
    with open(bas, "w", encoding="cp1252", newline="\r\n") as fh:
        fh.write('Attribute VB_Name = "M"\nSub Main()\nEnd Sub\n')
    exe = os.path.join(OUT, "m.exe")
    from lbstudio.runner import lbvc_command
    env = dict(os.environ, LBVC_RUNTIME=paths.RUNTIME)
    r = subprocess.run(lbvc_command() + [bas, "-o", exe, "--temp", c], capture_output=True, text=True, env=env, stdin=subprocess.DEVNULL,
                       timeout=600, **paths.NO_WINDOW)
    assert r.returncode == 0 and os.path.isfile(exe) and os.path.isdir(c), (r.returncode, r.stderr[-2000:])
    assert not os.listdir(c), os.listdir(c)


ok = [check(n, f) for n, f in (("default", t_default), ("option", t_option), ("lbvc", t_lbvc))]
log("all passed" if all(ok) else "some failed")
