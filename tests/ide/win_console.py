"""F5 of a console program in the IDE on Windows (the portable package: Python 3.8 + PyQt5, tcc) in a Windows of the
VM: a Standard EXE without forms that reads and writes the console (Open "/dev/stdout", "/dev/stdin", "CON")
runs in a console window of its own; a line is typed there (WriteConsoleInputW: Greek letters too), the program
answers in it, Debug.Print reaches the Immediate window, the run ends with the program; a second run is ended with
Run > End, which closes the window.
    <python of the package> win_console.py <the package> <folder for the pictures' signal>   -> PASS / FAIL lines
Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later."""
import ctypes
import os
import sys
import tempfile
import time
import traceback
from ctypes import wintypes

PKG, SIG = sys.argv[1], sys.argv[2]
sys.path.insert(0, os.path.join(PKG, "ide"))
sys.path.insert(0, os.path.join(PKG, "compiler"))
work = tempfile.mkdtemp(prefix="lbwincon-")
os.environ.setdefault("QT_QPA_PLATFORM", "windows")

from lbstudio import paths, settings  # noqa: E402

paths.set_config_dir(os.path.join(work, "config"))
paths.ensure_user_files()
settings.init()
settings.S["codepage"] = "cp1252"

from PyQt6.QtWidgets import QApplication, QMessageBox  # noqa: E402

app = QApplication(sys.argv[:1])
QMessageBox.information = lambda *a, **k: None
QMessageBox.warning = lambda *a, **k: None
from lbstudio.mainwindow import MainWindow  # noqa: E402

k32 = ctypes.WinDLL("kernel32", use_last_error=True)


class KEY_EVENT_RECORD(ctypes.Structure):
    _fields_ = [("bKeyDown", wintypes.BOOL), ("wRepeatCount", wintypes.WORD), ("wVirtualKeyCode", wintypes.WORD),
                ("wVirtualScanCode", wintypes.WORD), ("UnicodeChar", wintypes.WCHAR), ("dwControlKeyState", wintypes.DWORD)]


class INPUT_RECORD(ctypes.Structure):
    class _U(ctypes.Union):
        _fields_ = [("KeyEvent", KEY_EVENT_RECORD), ("pad", ctypes.c_byte * 16)]
    _fields_ = [("EventType", wintypes.WORD), ("Event", _U)]


def type_into(pid, text):
    """the keys of text into the console of the process pid (as typed there)"""
    k32.FreeConsole()
    if not k32.AttachConsole(pid):
        raise OSError(f"AttachConsole({pid}): {ctypes.get_last_error()}")
    try:
        h = k32.CreateFileW("CONIN$", 0xC0000000, 3, None, 3, 0, None)
        recs = (INPUT_RECORD * (2 * len(text)))()
        for i, ch in enumerate(text):
            for j, down in enumerate((1, 0)):
                r = recs[2 * i + j]
                r.EventType = 1
                r.Event.KeyEvent.bKeyDown = down
                r.Event.KeyEvent.wRepeatCount = 1
                r.Event.KeyEvent.wVirtualKeyCode = 0x0D if ch == "\r" else 0
                r.Event.KeyEvent.UnicodeChar = ch
        n = wintypes.DWORD()
        k32.WriteConsoleInputW(h, recs, len(recs), ctypes.byref(n))
        k32.CloseHandle(h)
    finally:
        k32.FreeConsole()


def screen_text(pid, rows=12):
    """the first rows of the console of the process pid, as it shows them"""
    k32.FreeConsole()
    if not k32.AttachConsole(pid):
        return f"(AttachConsole: {ctypes.get_last_error()})"
    cp = k32.GetConsoleOutputCP()
    if cp == 65001:                             # (Windows 7, raster fonts: the cells read in the OEM code page)
        k32.SetConsoleOutputCP(k32.GetOEMCP())
    try:
        h = k32.CreateFileW("CONOUT$", 0xC0000000, 3, None, 3, 0, None)
        out = []
        for y in range(rows):
            buf = ctypes.create_unicode_buffer(81)
            n = wintypes.DWORD()
            k32.ReadConsoleOutputCharacterW(h, buf, 80, wintypes.DWORD(y << 16), ctypes.byref(n))
            out.append(buf.value[:n.value].rstrip())
        k32.CloseHandle(h)
        return "\n".join(out).rstrip()
    finally:
        if cp == 65001:
            k32.SetConsoleOutputCP(65001)
        k32.FreeConsole()


def log(s):
    with open(os.path.join(SIG, "wincon.txt"), "a", encoding="utf-8") as f:
        f.write(s + "\n")


def pump(cond, seconds):
    t0 = time.time()
    while time.time() - t0 < seconds:
        app.processEvents()
        time.sleep(0.02)
        if cond():
            return True
    return False


def alive(pid):
    h = k32.OpenProcess(0x1000, False, pid)      # PROCESS_QUERY_LIMITED_INFORMATION
    if not h:
        return False
    code = wintypes.DWORD()
    k32.GetExitCodeProcess(h, ctypes.byref(code))
    k32.CloseHandle(h)
    return code.value == 259                      # STILL_ACTIVE


ok = True
try:
    d = os.path.join(work, "Hello")
    os.makedirs(d)
    with open(os.path.join(d, "Hello.vbp"), "w", encoding="cp1252", newline="\r\n") as f:
        f.write('Type=Exe\nModule=Module1; main.bas\nStartup="Sub Main"\nName="Hello"\n\n[LinBASIC]\nCodePage=cp1253\n')
    code = ('Attribute VB_Name = "Module1"\nOption Explicit\nSub Main()\n'
            '    Dim fo As Integer, fi As Integer, s As String, c As Integer\n'
            '    fo = FreeFile: Open "/dev/stdout" For Output As #fo\n'
            '    fi = FreeFile: Open "/dev/stdin" For Input As #fi\n'
            '    Print #fo, "Πώς σε λένε;"\n    Line Input #fi, s\n    Print #fo, "Γεια σου, "; s; "!"\n'
            '    c = FreeFile: Open "CON" For Output As #c\n    Print #c, "CON: "; Len(s)\n    Close #c\n'
            '    Debug.Print "debug:"; s\n'
            '    Open App.Path & "\\result.txt" For Output As #5\n    Print #5, s\n    Close #5\n'
            '    Close #fi, #fo\nEnd Sub\n')
    with open(os.path.join(d, "main.bas"), "w", encoding="cp1253", newline="\r\n") as f:
        f.write(code)
    w = MainWindow()
    w.open_project(os.path.join(d, "Hello.vbp"))
    log(f"project {w.project.name} {w.project.encoding}")
    imm = []
    w.runner.output.connect(imm.append)
    errs = []
    w.runner.compile_error.connect(lambda *a: errs.append(a))
    w.runner.runtime_error.connect(lambda *a: errs.append(a))
    w.run_start()
    r = w.runner
    pidf = lambda: os.path.join(r.tmp, "console.pid") if r.tmp else ""
    if not pump(lambda: r.tmp and os.path.exists(pidf()) and os.path.getsize(pidf()), 120):
        raise AssertionError(f"no console window: state {r.state}, errors {errs}, stderr {r.stderr!r}")
    pid = int(open(pidf()).read())
    log(f"console run {r.console_run}, cmd pid {pid}")
    pump(lambda: False, 3)
    log("before typing:\n" + screen_text(pid))
    type_into(pid, "Νίκος\r")
    pump(lambda: os.path.exists(os.path.join(d, "result.txt")), 20)
    pump(lambda: False, 1)
    scr = screen_text(pid)
    log("console window:\n" + scr)
    open(os.path.join(SIG, "shot-now.txt"), "w").close()      # (the host takes a picture of the VM now)
    pump(lambda: not os.path.exists(os.path.join(SIG, "shot-now.txt")), 30)
    if not pump(lambda: r.state == "design", 30):
        raise AssertionError(f"the run did not end: state {r.state}")
    res = open(os.path.join(d, "result.txt"), encoding="cp1253").read().strip()
    log(f"result {res!r} immediate {''.join(imm)!r} errors {errs}")
    assert res == "Νίκος", res
    lines = [x for x in scr.splitlines() if x.strip()]
    assert lines[:4] == ["Πώς σε λένε;", "Νίκος", "Γεια σου, Νίκος!", "CON:  5"], lines
    assert "debug:Νίκος" in "".join(imm), imm
    assert alive(pid), "the window should wait for a key"
    type_into(pid, "\r")
    pump(lambda: not alive(pid), 10)
    log(f"window closed after a key: {not alive(pid)}")
    log("PASS console")
    # Run > End: the program and its window
    w.run_start()
    os.remove(os.path.join(d, "result.txt"))
    if not pump(lambda: r.tmp and os.path.exists(pidf()) and os.path.getsize(pidf()), 120):
        raise AssertionError("no console window (2)")
    pid = int(open(pidf()).read())
    pump(lambda: False, 2)
    w.run_end() if hasattr(w, "run_end") else r.stop()
    pump(lambda: r.state == "design", 15)
    pump(lambda: False, 1)
    log(f"End: state {r.state}, window alive {alive(pid)}")
    assert r.state == "design" and not alive(pid)
    log("PASS end")
    for m in w.project.modules:
        m.dirty = False
    w.project.dirty = False
    w.close()
except Exception:                               # noqa: BLE001
    ok = False
    log(traceback.format_exc())
    log("FAIL")
log("win_console: " + ("all passed" if ok else "failed"))
