# LinBASIC Studio - the Automation Manager (Phase 65 part 2), as AUTMGR32 of VB6 Enterprise
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The Automation Manager: the server of Remote Automation on this computer (Tools > Automation Manager..., and on its
own: python3 -m lbstudio.automgr). Clients of Remote Automation - VB6's AUTPRX32 and the runtime of LinBASIC Studio -
create objects of the classes of this computer through it and call their members.

Windows: our lbautmgr.exe (runtime/lbautmgr.c, the 32-bit one as AUTMGR32), with its own small window: it serves
the COM classes of the computer, as the policy of the Remote Automation Connection Manager allows (Client Access:
RemoteActivationPolicy, a class's AllowRemoteActivation key), with the RPC of Windows (endpoint mapper, NTLM).

Linux: lbautmgr built by lbvc --automation-manager (in the cache folder, again when the runtime is newer); it serves
the components of LinBASIC Studio (plug-ins of lbvc --plugin in the folders of components, and the folders given
here), as the policy in the registry file of LinBASIC Studio allows (Client Access in the Remote Automation
Connection Manager); the accounts that may connect: the file automation-manager-users (lines user:password, chmod
600) or the one given here. A port of its own: clients of LinBASIC Studio name it (NetworkAddress "host[port]");
VB6's clients ask the endpoint mapper on port 135, which the Automation Manager answers when it may listen there.

    python3 -m lbstudio.automgr [lbautmgr options]   (with options: no window, the server itself)"""
import json
import os
import subprocess
import sys
import tempfile

from . import paths

TITLE = "Automation Manager"
EXE = "lbautmgr.exe"


def windows_exe():
    """lbautmgr.exe of the runtime: the 32-bit one first (as AUTMGR32), else the IDE's own bitness"""
    for t in ("win32", paths.host_target()):
        p = os.path.join(paths.RUNTIME, t, EXE)
        if os.path.exists(p):
            return p
    return None


def linux_exe():
    return paths.cache_dir("automgr", "lbautmgr")


def build_linux(log=None):
    """lbvc --automation-manager into the cache folder (nothing when it is up to date): (ok, message)"""
    from .runner import lbvc_command
    out = linux_exe()
    r = subprocess.run(lbvc_command() + ["--automation-manager", "-o", out], capture_output=True, text=True,
                       env=paths.temp_env(dict(os.environ)))
    msg = (r.stderr or r.stdout or "").strip()
    return r.returncode == 0 and os.path.exists(out), msg


def start_windows(args=()):
    """the Windows Automation Manager, on its own (its window); the Popen or an error text"""
    exe = windows_exe()
    if not exe:
        return f"{EXE} is not here (runtime/build-win.sh win32)."
    try:
        return subprocess.Popen([exe] + list(args), close_fds=True)
    except OSError as e:
        return str(e)


def settings_file():
    return paths.cfg("automation-manager.json")


DEFAULTS = {"port": 0, "epmap": False, "anonymous": False, "users": "", "folders": ""}


def load_settings():
    s = dict(DEFAULTS)
    try:
        with open(settings_file(), encoding="utf-8") as f:
            s.update({k: v for k, v in json.load(f).items() if k in DEFAULTS})
    except (OSError, ValueError):
        pass
    return s


def save_settings(s):
    try:
        with open(settings_file(), "w", encoding="utf-8") as f:
            json.dump({k: s.get(k, v) for k, v in DEFAULTS.items()}, f, indent=1)
    except OSError:
        pass


def command(exe, s, port_file, log_file):
    """the command line of lbautmgr for the settings s"""
    cmd = [exe, "--port", str(int(s.get("port") or 0)), "--port-file", port_file, "--log", log_file]
    if s.get("epmap"):
        cmd.append("--epmap")
    if s.get("anonymous"):
        cmd.append("--anonymous")
    if s.get("users"):
        cmd += ["--users", os.path.expanduser(s["users"])]
    for d in (s.get("folders") or "").split(os.pathsep):
        if d.strip():
            cmd += ["--path", os.path.expanduser(d.strip())]
    return cmd


# ---------------------------------------------------------------- the window (Linux)
def make_window(parent=None):
    import threading
    from PyQt6.QtCore import QTimer
    from PyQt6.QtGui import QFont
    from PyQt6.QtWidgets import (QWidget, QGridLayout, QHBoxLayout, QLabel, QSpinBox, QCheckBox, QLineEdit, QPushButton,
                                 QPlainTextEdit, QFileDialog, QMessageBox)

    class AutoMgr(QWidget):
        def __init__(self):
            super().__init__(parent)
            from PyQt6.QtCore import Qt
            self.setWindowFlag(Qt.WindowType.Window, True)
            self.setWindowTitle(TITLE)
            self.proc = None
            self.port = None
            self.log_pos = 0
            self.td = None
            self.building = None
            s = load_settings()
            g = QGridLayout(self)
            g.addWidget(QLabel("&Port:"), 0, 0)
            self.port_box = QSpinBox()
            self.port_box.setRange(0, 65535)
            self.port_box.setSpecialValueText("a free one")
            self.port_box.setValue(int(s["port"] or 0))
            g.addWidget(self.port_box, 0, 1)
            g.itemAtPosition(0, 0).widget().setBuddy(self.port_box)
            self.epmap = QCheckBox("Answer the endpoint mapper's port 135 too (VB6's clients ask there)")
            self.epmap.setChecked(bool(s["epmap"]))
            g.addWidget(self.epmap, 1, 0, 1, 3)
            self.anon = QCheckBox("Clients &without authentication too (AuthenticationLevel 1)")
            self.anon.setChecked(bool(s["anonymous"]))
            g.addWidget(self.anon, 2, 0, 1, 3)
            lab = QLabel("&Accounts:")
            g.addWidget(lab, 3, 0)
            self.users = QLineEdit(s["users"])
            self.users.setPlaceholderText(os.path.join(paths.default_config_dir(), "automation-manager-users"))
            self.users.setToolTip("The accounts that may connect: lines user:password, a file only you may read (chmod 600)")
            lab.setBuddy(self.users)
            g.addWidget(self.users, 3, 1)
            b = QPushButton("...")
            b.setFixedWidth(32)
            b.clicked.connect(self.pick_users)
            g.addWidget(b, 3, 2)
            lab = QLabel("&Folders:")
            g.addWidget(lab, 4, 0)
            self.folders = QLineEdit(s["folders"])
            self.folders.setPlaceholderText("more folders of components (plug-ins), separated by " + os.pathsep)
            lab.setBuddy(self.folders)
            g.addWidget(self.folders, 4, 1)
            b = QPushButton("...")
            b.setFixedWidth(32)
            b.clicked.connect(self.pick_folder)
            g.addWidget(b, 4, 2)
            row = QHBoxLayout()
            self.start_btn = QPushButton("&Start")
            self.start_btn.clicked.connect(self.toggle)
            row.addWidget(self.start_btn)
            b = QPushButton("&Client Access...")
            b.setToolTip("The Remote Automation Connection Manager: which classes other computers may create here")
            b.clicked.connect(self.client_access)
            row.addWidget(b)
            row.addStretch()
            g.addLayout(row, 5, 0, 1, 3)
            self.status = QLabel("Stopped")
            g.addWidget(self.status, 6, 0, 1, 3)
            self.log = QPlainTextEdit()
            self.log.setReadOnly(True)
            self.log.setFont(QFont("Monospace", 9))
            g.addWidget(self.log, 7, 0, 1, 3)
            g.setRowStretch(7, 1)
            self.timer = QTimer(self)
            self.timer.timeout.connect(self.poll)
            self.timer.start(500)

        def settings(self):
            return {"port": self.port_box.value(), "epmap": self.epmap.isChecked(), "anonymous": self.anon.isChecked(),
                    "users": self.users.text().strip(), "folders": self.folders.text().strip()}

        def pick_users(self):
            p, _ = QFileDialog.getOpenFileName(self, "The accounts of the Automation Manager",
                                               os.path.dirname(self.users.text() or self.users.placeholderText()))
            if p:
                self.users.setText(p)

        def pick_folder(self):
            d = QFileDialog.getExistingDirectory(self, "A folder of components")
            if d:
                t = self.folders.text().strip()
                self.folders.setText(t + os.pathsep + d if t else d)

        def client_access(self):
            from .racmgr import make_window as rac
            w = rac(self)
            w.resize(520, 440)
            w.tabs.setCurrentIndex(0)
            w.show()

        def running(self):
            return self.proc is not None and self.proc.poll() is None

        def toggle(self):
            if self.running():
                self.stop()
            elif not self.building:
                self.start()

        def start(self):
            s = self.settings()
            save_settings(s)
            self.status.setText("Building the Automation Manager...")
            self.start_btn.setEnabled(False)
            res = {}
            self.building = (threading.Thread(target=lambda: res.update(r=build_linux()), daemon=True), res, s)
            self.building[0].start()

        def built(self):
            t, res, s = self.building
            self.building = None
            self.start_btn.setEnabled(True)
            ok, msg = res.get("r", (False, ""))
            if not ok:
                self.status.setText("Stopped")
                QMessageBox.critical(self, TITLE, "The Automation Manager could not be built.\n\n" + msg[-2000:])
                return
            self.td = tempfile.mkdtemp(prefix="lbautmgr-")
            self.port_file = os.path.join(self.td, "port")
            self.log_file = os.path.join(self.td, "log")
            self.log_pos = 0
            self.port = None
            env = dict(os.environ)
            try:
                self.proc = subprocess.Popen(command(linux_exe(), s, self.port_file, self.log_file), env=env,
                                             stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                             stderr=subprocess.DEVNULL, start_new_session=True)
            except OSError as e:
                self.status.setText("Stopped")
                QMessageBox.critical(self, TITLE, str(e))
                return
            self.status.setText("Starting...")
            self.start_btn.setText("&Stop")

        def stop(self):
            if self.running():
                self.proc.terminate()
                try:
                    self.proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    self.proc.kill()
                    self.proc.wait()
            self.poll()

        def poll(self):
            if self.building and not self.building[0].is_alive():
                self.built()
            if self.td and os.path.exists(self.log_file):
                try:
                    with open(self.log_file, encoding="utf-8", errors="replace") as f:
                        f.seek(self.log_pos)
                        t = f.read()
                        self.log_pos = f.tell()
                except OSError:
                    t = ""
                if t:
                    self.log.appendPlainText(t.rstrip("\n"))
            if self.proc is None:
                return
            if self.running():
                if self.port is None and os.path.exists(self.port_file):
                    try:
                        self.port = int(open(self.port_file).read().strip() or 0) or None
                    except (OSError, ValueError):
                        pass
                if self.port:
                    self.status.setText(f"Running: port {self.port} (clients of LinBASIC Studio: NetworkAddress "
                                        f"\"{os.uname().nodename}[{self.port}]\")")
            else:
                code = self.proc.returncode
                self.proc = None
                self.port = None
                self.start_btn.setText("&Start")
                self.status.setText("Stopped" + (f" (exit code {code})" if code else ""))

        def closeEvent(self, e):
            self.stop()
            self.timer.stop()
            if self.td:
                import shutil
                shutil.rmtree(self.td, ignore_errors=True)
                self.td = None
            super().closeEvent(e)

    return AutoMgr()


def open_tool(parent=None):
    """Tools > Automation Manager...: on Windows lbautmgr.exe with its window (None, or the text of an error), on Linux
    the window that runs lbautmgr"""
    if os.name == "nt":
        r = start_windows()
        return r if isinstance(r, str) else None
    w = make_window(parent)
    w.resize(600, 420)
    return w


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if os.name == "nt":
        r = start_windows(argv)
        if isinstance(r, str):
            sys.stderr.write(r + "\n")
            return 1
        return 0
    if argv:                                    # the server itself, in this terminal
        ok, msg = build_linux()
        if not ok:
            sys.stderr.write(msg + "\n")
            return 1
        os.execv(linux_exe(), [linux_exe()] + argv)
    from PyQt6.QtWidgets import QApplication
    app = QApplication.instance() or QApplication(sys.argv[:1])
    w = make_window()
    w.resize(600, 420)
    w.show()
    return app.exec()


if __name__ == '__main__':
    sys.exit(main())
