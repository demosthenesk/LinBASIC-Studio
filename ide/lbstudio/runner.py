"""Run (F5) and Make EXE: lbvc compiles the project, the program runs with its output in the
Immediate window. The project is compiled as it is in the editors: an unsaved project or
unsaved changes are written to a temporary copy first, like VB6 runs what is in memory."""
import os
import re
import shutil
import sys
import tempfile

from PyQt6.QtCore import QObject, QProcess, QProcessEnvironment, QTimer, pyqtSignal
from PyQt6.QtNetwork import QLocalServer

from . import paths

ERROR_RE = re.compile(r"^(.*?):(\d+):(\d+): error: (.*)$")
NO_WINDOW = {"creationflags": 0x08000000} if os.name == "nt" else {}   # (Windows: lbvc without a console window)
WARNING_RE = re.compile(r"^(.*?):(\d+):(\d+): warning: (.*)$")
RUNTIME_RE = re.compile(r"Run-time error '(\d+)':\s*\n\s*\n?(.*)", re.S)


def lbvc_command():
    exe = sys.executable
    if os.name == "nt" and os.path.basename(exe).lower() == "pythonw.exe":   # the console Python: its output
        exe = os.path.join(os.path.dirname(exe), "python.exe")             # comes to the IDE
    return [exe, os.path.join(paths.COMPILER, "lbvc.py")]


# ------------------------------------------------------------ a console program with F5 (Linux)
# A project without forms runs in a terminal window: its standard input and output there (Open "/dev/stdout",
# Line Input from "/dev/stdin", GetStdHandle + WriteFile / ReadFile). Debug.Print still goes to the Immediate
# window (VBRT_DEBUG_OUT), run-time errors to the Output window, and the debugger works as for any program.
TERMINALS = (("gnome-terminal", ["--"]), ("konsole", ["-e"]), ("xfce4-terminal", ["-x"]),
             ("mate-terminal", ["-x"]), ("tilix", ["-e"]), ("terminator", ["-x"]), ("kitty", []),
             ("alacritty", ["-e"]), ("xterm", ["-e"]), ("x-terminal-emulator", ["-e"]))

# run in the terminal: the program, its exit code into console.rc; the window stays until Enter
CONSOLE_RUN = r'''#!/bin/bash
echo $$ > "$LB_T/console.pid"
printf '\033]0;%s\007' "$LB_TITLE"
cd "$LB_DIR" 2>/dev/null
exec 3>&2
"$LB_EXE" 2> >(tee -a "$LB_T/console.err" >&3)
rc=$?
wait $! 2>/dev/null
echo "$rc" > "$LB_T/console.rc.tmp" && mv "$LB_T/console.rc.tmp" "$LB_T/console.rc"
echo
read -r -p "Press Enter to close this window..." _
'''
# run by the IDE (QProcess): starts the terminal, gives Debug.Print to the Immediate window, ends with the program
CONSOLE_LAUNCH = r'''#!/bin/bash
T="$1"; EXE="$2"; shift 2
"$@" > /dev/null 2>&1 &
tp=$!
n=0
while [ ! -s "$T/console.pid" ]; do
    sleep 0.1; n=$((n + 1))
    if [ $n -gt 150 ]; then             # no terminal window: the program runs without one (output: Immediate)
        kill $tp 2> /dev/null
        echo "(the terminal window $1 did not open: the program runs here, without its input)"
        exec "$EXE" < /dev/null
    fi
done
pid=$(cat "$T/console.pid")
tail -n +1 -f --pid=$$ "$T/debug.out" &
while [ ! -e "$T/console.rc" ] && kill -0 "$pid" 2> /dev/null; do sleep 0.1; done
sleep 0.3
[ -e "$T/console.err" ] && cat "$T/console.err" >&2
[ -e "$T/console.rc" ] && exit "$(cat "$T/console.rc")"
exit 0
'''


# Windows: run by the IDE's Python (QProcess): cmd.exe in a console of its own (CREATE_NEW_CONSOLE) runs the program
# (its exit code into console.rc, its errors into console.err and shown again), the window waits for a key; this
# gives Debug.Print (debug.out) to the Immediate window and ends with the program
CONSOLE_WIN = r'''import os, subprocess, sys, time
T, EXE, DIR, TITLE = sys.argv[1:5]
err, rc, dbg = (os.path.join(T, n) for n in ("console.err", "console.rc", "debug.out"))
line = ('cmd.exe /v:on /c "title %s & cd /d "%s" & "%s" 2>"%s" & (echo !ERRORLEVEL!)>"%s" & type "%s" & echo. & pause"'
        % (TITLE, DIR, EXE, err, rc, err))
c = subprocess.Popen(line, creationflags=subprocess.CREATE_NEW_CONSOLE)
with open(os.path.join(T, "console.pid"), "w") as f:
    f.write(str(c.pid))
pos = 0


def debug_print():
    global pos
    try:
        with open(dbg, "rb") as f:
            f.seek(pos)
            data = f.read()
    except OSError:
        return
    if data:
        pos += len(data)
        sys.stdout.buffer.write(data)
        sys.stdout.flush()


while not os.path.exists(rc) and c.poll() is None:
    debug_print()
    time.sleep(0.1)
time.sleep(0.3)
debug_print()
try:
    with open(err, "rb") as f:
        sys.stderr.buffer.write(f.read())
    sys.stderr.flush()
except OSError:
    pass
try:
    with open(rc) as f:
        sys.exit(int(f.read().strip() or 0))
except (OSError, ValueError):
    sys.exit(0)
'''

CONSOLE_RE = re.compile(r'"(?:/dev/(?:stdin|stdout|stderr|tty|fd/[012])|CON|CONIN\$|CONOUT\$)"|'
                        r'\b(?:GetStdHandle|ReadConsole[AW]?|WriteConsole[AW]?|AllocConsole)\b', re.I)


def is_console_program(project):
    """a Standard EXE without forms that is a console program: Project Properties > Make > Console program
    ([LinBASIC] Subsystem=Console), or code that reads / writes the console (Open "/dev/stdout", GetStdHandle ...).
    A program without forms that only shows MsgBox or its own windows gets no terminal window."""
    if getattr(project, "ptype", "Exe") != "Exe" or any(m.kind == "Form" for m in project.modules):
        return False
    vbp = getattr(project, "vbp", None)
    if vbp is not None and getattr(vbp, "console", False):
        return True
    return any(m.sf is not None and CONSOLE_RE.search(m.code_text()) for m in project.modules)


def find_terminal():
    """[program, arguments before the command] of a terminal window, or None (no display: none)"""
    if not (os.environ.get("DISPLAY") or os.environ.get("WAYLAND_DISPLAY")) or os.environ.get("LBSTUDIO_NO_TERMINAL"):
        return None
    for name, args in TERMINALS:
        path = shutil.which(name)
        if path:
            return [path] + args
    return None


def component_debug_file(name):
    """the file a program of LinBASIC reads at the registration of a component it has compiled into itself: the
    socket of the IDE that runs that component (debug.c vb_dbg_component)"""
    d = os.environ.get("XDG_RUNTIME_DIR") or (os.environ.get("TEMP") if os.name == "nt" else "") or "/tmp"
    return os.path.join(d, "linbasic-debug-" + name.lower())


def unescape_field(s):
    """a field of the sqlcall line of the program: its escapes undone; the Null value (backslash 0): None"""
    if s == "\\0":
        return None
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == "\\" and i + 1 < len(s):
            out.append({"t": "\t", "n": "\n", "r": "\r", "\\": "\\"}.get(s[i + 1], s[i + 1]))
            i += 2
            continue
        out.append(c)
        i += 1
    return "".join(out)


class Runner(QObject):
    output = pyqtSignal(str)                    # text for the Immediate window
    compile_error = pyqtSignal(str, int, int, str)   # file, line (1-based, of the file), column, message
    compile_warning = pyqtSignal(str, int, int, str)
    runtime_error = pyqtSignal(int, str)
    state_changed = pyqtSignal(str)             # "design" | "compiling" | "running" | "break"
    built = pyqtSignal(str)                     # Make EXE: the executable
    broke = pyqtSignal(str, int, str, str)      # module, line of the file, reason, detail (error n<TAB>text)
    info = pyqtSignal(str, str)                 # a line for the Output window, its kind ("info", "ok", "error")
    sql_call = pyqtSignal(list)                 # the program calls a stored procedure while stepping (Phase 64):
                                                # [connect, sql, values...]; the IDE answers sqlgo
    sql_end = pyqtSignal()                      # (Phase 64 part 4) the program's call that SQL Server debugged ended

    def __init__(self, parent=None):
        super().__init__(parent)
        self.proc = None
        self.state = "design"
        self.tmp = None
        self.copy_dir = None
        self.project_dir = None
        self.exe = None
        self.make_target = None
        self.stderr = ""
        self.debug = False
        self.first = "go"
        self.server = None
        self.spy = None                         # the Spy's server of a run (Tools > Spy..., phase 45)
        self.sock = None
        self.buf = b""
        self.pending = []                       # [(kind, callback, lines)] answers of the program, in order
        self.bp_provider = lambda: []           # [(module, line of the file)] of the IDE
        self.trap_provider = lambda: 1          # Error Trapping: 0 all errors, 1 in class module, 2 unhandled
        self.watch_provider = lambda: []        # the watch commands of the watches that break
        self.sql_auto_provider = lambda: False  # (Phase 64 part 4) the T-SQL Debugger on every procedure call
        self._sql_reply = None
        self.session = None                     # Run of an ActiveX DLL / Control: its components for other programs
        self.ec = False                         # Edit and Continue (Phase 46): a run whose code can change in break mode
        self.ec_c = None                        # the C of the program as it runs now (lbvc --ec / --ec-patch)
        self.ec_texts = {}                      # the code of each module as the program has it (the editors' at Run)
        self.ec_gen = 0
        self.group_names = []                   # a group's other projects (Phase 49: their code is the program's)

    def _set(self, st):
        self.state = st
        self.state_changed.emit(st)

    def _env(self, codepage):
        env = QProcessEnvironment.systemEnvironment()
        env.insert("LBVC_RUNTIME", paths.RUNTIME)
        paths.temp_env(env)                     # lbvc and its C compiler: the temporary folder of the IDE
        # the type libraries (Phase 15.1): the compiler gets a copy of the project; it finds them through the
        # project's own .vbp (its folder, <project>.lbproj) and the folders of Tools > Options
        if getattr(self, "project_vbp", None):
            env.insert("LBVC_PROJECT_VBP", self.project_vbp)
        from . import settings
        if settings.S is not None and settings.S["typelib_folders"]:
            env.insert("LBVC_TYPELIB_PATH", os.pathsep.join(settings.S["typelib_folders"]))
        # the characters of Microsoft Agent (Phase 17): the folder of Tools > Options first (the runtime then looks
        # in its own folders: runtime/forms/ocx_agent.inc ag_char_dirs)
        if settings.S is not None and (settings.S["agent_chars"] or "").strip():
            old = env.value("LINBASIC_AGENT_CHARS", "")
            env.insert("LINBASIC_AGENT_CHARS", os.pathsep.join([settings.S["agent_chars"].strip()] + ([old] if old else [])))
        return env

    def start(self, project, codepage, make_target=None, debug=False, first="go", target=None):
        """compile, then run (make_target None) or only build make_target; debug: with the
        debugger (F5 and F8 of the IDE), first: "go" or "step" (F8 stops at the first line)"""
        if self.state != "design":
            return
        # (a run of an ActiveX DLL / Control on Windows: its COM server made with the hooks of the debugger)
        self.debug = debug and (make_target is None or self.session is not None)
        self.codepage = codepage
        self.first = first
        self.cleanup()
        self.tmp = tempfile.mkdtemp(prefix="lbstudio-")
        self.copy_dir = os.path.join(self.tmp, "src")
        group = getattr(project, "group", None)
        self.project = project
        try:
            vbp = group.write_copy(self.copy_dir, project) if group is not None else project.write_copy(self.copy_dir)
        except Exception as e:                  # noqa: BLE001 - a code page the code does not fit, a disk error ...
            self.cleanup()
            self.compile_error.emit("", 0, 0, str(e) if isinstance(e, OSError) and not e.errno else
                                    f"can't write the project for the compiler: {e}")
            return
        # the files are in the project's own code page ([LinBASIC] CodePage, or the one of Tools > Options)
        codepage = getattr(project, "encoding", None) or codepage
        self.codepage = codepage
        self.project_dir = os.path.dirname(project.path) if project.path else os.path.expanduser("~")
        self.project_vbp = project.path
        # F5 of a console program: in a terminal window (Linux) or a console window (Windows)
        self.console_run = make_target is None and getattr(self, "session", None) is None and \
            is_console_program(project)
        self.console_title = project.name
        if make_target and (target or paths.host_target()) in ("win32", "win64") and is_console_program(project) \
                and not getattr(getattr(project, "vbp", None), "console", False):
            self.info.emit("The program reads or writes the console, but Project Properties > Make says "
                           "\"Windows program\": in Windows its console output will not show. Choose "
                           "\"Console program\" there for a console program.", "info")
        com_server = target is not None and target != "linux"   # (Phase 21: Make of a COM server of Windows)
        target = target or paths.host_target()
        self.exe = make_target or os.path.join(self.tmp, project.name + (".exe" if os.name == "nt" else ""))
        self.make_target = make_target
        # Make of an ActiveX DLL or Control: no program; the registry names the project (its real .vbp)
        self.register = project.path if make_target and getattr(project, "is_component", False) else None
        udoc = any(getattr(m, "kind", "") == "UserDocument" for m in getattr(project, "modules", []))
        # an IIS Application (Phase 57): on Linux a web server program, not a component
        webclass = getattr(project, "ptype", "Exe") == "OleDll" and any(
            getattr(m, "kind", "") == "Designer" and getattr(m, "designer_kind", None) == "WebClass"
            for m in getattr(project, "modules", []))
        # a DHTML Application (Phase 61): on Linux the program that shows its pages, not a component
        dhtml = getattr(project, "ptype", "Exe") == "OleDll" and any(
            getattr(m, "kind", "") == "Designer" and getattr(m, "designer_kind", None) == "DHTMLPage"
            for m in getattr(project, "modules", []))
        if (webclass or dhtml) and target == "linux":
            self.register = None
            udoc = True                         # (made as the document host of 56b is: a program)
        self.no_exe = make_target is not None and getattr(project, "ptype", "Exe") in ("OleDll", "Control") and \
            not getattr(project, "is_addin", False) and not com_server and \
            not (udoc and target == "linux")    # (an add-in is made as a program, 12.5; Linux: a document host, 56b)
        # Make of a component that is also a plug-in ([LinBASIC] Plugin=1, Project Properties > Make; Linux): lbvc
        # --plugin builds <Project>.so next to the file Make names, and the component is registered as always
        vbpo = getattr(project, "vbp", None)
        self.plugin = bool(self.no_exe and target == "linux" and vbpo is not None and hasattr(vbpo, "section_get") and
                           (vbpo.section_get("LinBASIC", "Plugin") or "").strip().lower() in ("1", "true", "yes"))
        if self.plugin:
            self.exe = self.make_target = os.path.splitext(make_target)[0] + ".so"
            self.no_exe = False
        self.stderr = ""
        # Edit and Continue (Phase 46): F5 of a project (in a group too: the other projects are compiled into the
        # program and their code changes as well - Phase 49), not a component's Run here, a program of the system the
        # IDE runs on (Linux; Windows, where tcc makes the programs)
        run_projects = [project] + ([q for q in group.projects if q is not project] if group is not None else [])
        self.group_names = [q.name for q in run_projects[1:]]    # (their code is shown: VBRT_DEBUG_GROUP)
        mods = [m for q in run_projects for m in q.modules]
        unique = len({m.name.lower() for m in mods}) == len(mods)  # (the debugger knows a module by its name)
        native = self.session is not None and self.session.get("native")   # (the COM server of Windows, Phase 49)
        self.ec = bool(self.debug and (make_target is None and self.session is None or native) and unique and
                       target == paths.host_target() and os.environ.get("LBSTUDIO_NO_EC") != "1")
        self.ec_c, self.ec_gen = None, 0
        self.ec_texts = {m.name: m.code_text().replace("\r\n", "\n") for m in mods} if self.ec else {}
        p = QProcess(self)
        p.setProcessEnvironment(self._env(codepage))
        p.setProcessChannelMode(QProcess.ProcessChannelMode.SeparateChannels)
        p.readyReadStandardError.connect(lambda: self._collect_err(p))
        p.finished.connect(self._compiled)
        self.proc = p
        self._set("compiling")
        p.start(lbvc_command()[0], lbvc_command()[1:] + (["--plugin"] if self.plugin else []) +
                [vbp, "-o", self.exe, "--codepage", codepage] +
                (["--debug"] if self.debug else []) + (["--ec"] if self.ec else []) +
                # Run (F5) is a run of the IDE: the order of P-code and Debug.Print; Make: the order the Compile
                # settings of the project ask for, and no Debug.Print (as VB6)
                (["--ide"] if make_target is None else []) +
                # F5 of a console program on Windows: a console program (its standard input and output in the
                # console window of the run), whatever Project Properties > Make says
                (["--console"] if self.console_run and os.name == "nt" else []) +
                (["--target", target] if target != paths.host_target() else []))

    def ec_patch(self):
        """Edit and Continue: the change of the code since the program was compiled (or last changed), as a library
        for it (lbvc --ec-patch): {"funcs": [[old, new]...], "reset": why or None, "lib": ..., "c": ...}, or
        {"error": (file, line, col, message)} for a compile error"""
        import json
        import subprocess
        self.ec_gen += 1
        d = os.path.join(self.tmp, f"ec{self.ec_gen}")
        try:
            group = getattr(self.project, "group", None)
            vbp = group.write_copy(d, self.project) if group is not None else self.project.write_copy(d)
        except Exception as e:                  # noqa: BLE001
            return {"error": ("", 0, 0, f"can't write the project for the compiler: {e}")}
        env = {}
        for kv in self._env(self.codepage).toStringList():
            k, _, v = kv.partition("=")
            env[k] = v
        out = os.path.join(d, f"patch{self.ec_gen}" + (".dll" if os.name == "nt" else ".so"))
        native = bool(self.session and self.session.get("native"))   # (the COM server: made as Make, no --ide)
        r = subprocess.run(lbvc_command() + [vbp, "--codepage", self.codepage, "--debug"] +
                           ([] if native else ["--ide"]) + ["--ec-patch",
                                             self.ec_c, "--ec-gen", str(self.ec_gen), "-o", out],
                           capture_output=True, text=True, env=env, **NO_WINDOW)
        if r.returncode != 0:
            msg = (r.stderr + r.stdout).strip()
            for line in msg.splitlines():
                m = ERROR_RE.match(line.strip())
                if m:
                    f = m.group(1)
                    if f.startswith(d):
                        f = f[len(d) + 1:]
                    return {"error": (f, int(m.group(2)), int(m.group(3)), m.group(4))}
            return {"error": ("", 0, 0, msg or "the compiler failed")}
        try:
            return json.loads(r.stdout.strip().splitlines()[-1])
        except (ValueError, IndexError):
            return {"error": ("", 0, 0, r.stdout + r.stderr)}

    def _collect_err(self, p):
        self.stderr += bytes(p.readAllStandardError()).decode("utf-8", "replace")

    def _compiled(self, code, status):
        p = self.proc
        self._collect_err(p)
        out = bytes(p.readAllStandardOutput()).decode("utf-8", "replace")
        self.proc = None
        if code == 0 and not os.path.exists(self.exe) and os.path.exists(self.exe + ".exe"):
            # a program for Windows whose name has no .exe (an add-in: <name>.dll, phase 22.3): lbvc adds .exe
            self.exe += ".exe"
            if self.make_target:
                self.make_target = self.exe
        if code != 0 or (not os.path.exists(self.exe) and not self.no_exe):
            self._set("design")
            msg = (self.stderr + out).strip()
            for line in msg.splitlines():
                m = ERROR_RE.match(line.strip())
                if m:
                    f = m.group(1)
                    if self.copy_dir and f.startswith(self.copy_dir):
                        f = f[len(self.copy_dir) + 1:]      # relative to the project
                    self.compile_error.emit(f, int(m.group(2)), int(m.group(3)), m.group(4))
                    return
            self.compile_error.emit("", 0, 0, msg or "the compiler failed")
            return
        for line in (self.stderr + out).splitlines():  # it compiles, but something will not work
            m = WARNING_RE.match(line.strip())
            if m:
                f = m.group(1)
                if self.copy_dir and f.startswith(self.copy_dir):
                    f = f[len(self.copy_dir) + 1:]
                self.compile_warning.emit(f, int(m.group(2)), int(m.group(3)), m.group(4))
        if self.ec:
            self.ec_c = self.exe + ".ec.c" if os.path.exists(self.exe + ".ec.c") else None
            self.ec = self.ec_c is not None
        if self.make_target and self.session is not None:
            self._session_begin()
            return
        if self.make_target:
            if self.register:
                from lbvc.driver import register_component
                try:
                    register_component(self.register, self.codepage)
                except Exception as e:          # noqa: BLE001 - shown as a compile error
                    self._set("design")
                    self.compile_error.emit("", 0, 0, f"can't register the component: {e}")
                    return
            self._set("design")
            self.built.emit(self.make_target)
            return
        self._run()

    def _run(self):
        p = QProcess(self)
        env = QProcessEnvironment.systemEnvironment()
        env.insert("VBRT_APP_PATH", self.project_dir)    # App.Path: the project folder, as in the VB6 IDE
        env.insert("VBRT_IDE_RUN", "1")                   # a run of the IDE (VB6: Height before Show, phase 43)
        env.insert("VBRT_NO_ERRBOX", "1")                 # run-time errors go to the Output tab
        if getattr(self, "udoc_start", None):           # an ActiveX Document project: its document to open (Phase 56)
            env.insert("VBRT_UDOC_START", self.udoc_start)
        if self.debug:
            if os.name == "nt":                         # a named pipe (QLocalServer on Windows)
                path = "\\\\.\\pipe\\" + os.path.basename(self.tmp) + "-debug"
            else:
                path = os.path.join(self.tmp, "debug.sock")
            self.server = QLocalServer(self)
            QLocalServer.removeServer(path)
            if self.server.listen(path):
                self.server.newConnection.connect(self._connected)
                env.insert("VBRT_DEBUG", path)
            if getattr(self, "group_names", None):    # a group: the code of its other projects is the program's
                env.insert("VBRT_DEBUG_GROUP", ",".join(self.group_names))
        # the Spy of Tools: the program connects to it when its forms come (runtime/forms/spy.inc)
        from .spy import SpyServer, spy_server_name
        self.spy = SpyServer(spy_server_name(self.tmp), self)
        if self.spy.ok:
            env.insert("VBRT_SPY", self.spy.path())
        p.setProcessEnvironment(env)
        p.setWorkingDirectory(self.project_dir)
        p.readyReadStandardOutput.connect(lambda: self.output.emit(bytes(p.readAllStandardOutput()).decode("utf-8", "replace")))
        self.stderr = ""
        p.readyReadStandardError.connect(lambda: self._collect_err(p))
        p.finished.connect(self._ended)
        self.proc = p
        self._set("running")
        if getattr(self, "console_run", False) and os.name == "nt":
            p.start(lbvc_command()[0], self._console_win(p, env))
            return
        term = find_terminal() if getattr(self, "console_run", False) else None
        if term:
            p.start("/bin/bash", self._console_scripts(env, term))
            return
        ws = getattr(self, "webclass_start", None)
        if ws:                                  # an IIS Application (Phase 57): its web server, then the browser
            # (-t 1: one process, the requests one at a time on the debugger's thread, as VB6's IDE runs them)
            p.start(self.exe, ["-p", str(ws["port"]), "-r", self.project_dir, "-a", ws["app"], "-t", "1"])
            self._browse_tries = 0
            self._browse_later()
            return
        dh = getattr(self, "dhtml_start", None)
        if dh:                                  # a DHTML Application (Phase 61): its page of the start
            p.start(self.exe, [os.path.join(os.path.dirname(self.exe), dh)])
            return
        p.start(self.exe, [])

    def _browse_later(self):
        """the page of the start of an IIS Application once its server answers (VB6: the browser on
        http://localhost/<project>/<WebClass>.ASP); LBSTUDIO_BROWSER=none: no browser (the tests: webclass_url)"""
        from PyQt6.QtCore import QTimer
        ws = getattr(self, "webclass_start", None)
        if not ws or self.proc is None:
            return
        import socket
        try:
            socket.create_connection(("127.0.0.1", ws["port"]), timeout=0.2).close()
        except OSError:
            self._browse_tries += 1
            if self._browse_tries < 50:
                QTimer.singleShot(200, self._browse_later)
            return
        self.webclass_url = ws["url"]
        self.info.emit(f"{ws['url']}", "info")
        if os.environ.get("LBSTUDIO_BROWSER", "") == "none":
            return
        from PyQt6.QtCore import QUrl
        from PyQt6.QtGui import QDesktopServices
        QDesktopServices.openUrl(QUrl(ws["url"]))

    def _console_scripts(self, env, term):
        """the scripts of a run in a terminal window (CONSOLE_RUN, CONSOLE_LAUNCH): the arguments of the launcher.
        The values go into the script itself: a terminal that is already running (its server) does not pass the
        environment of the IDE on."""
        import shlex
        t = self.tmp
        open(os.path.join(t, "debug.out"), "wb").close()
        names = ["VBRT_APP_PATH", "VBRT_NO_ERRBOX", "VBRT_DEBUG", "VBRT_DEBUG_GROUP", "LBVC_RUNTIME", "LD_LIBRARY_PATH",
                 "LINBASIC_AGENT_CHARS", "LBVC_TYPELIB_PATH"]
        lines = ["#!/bin/bash"] + [f"export {n}={shlex.quote(env.value(n))}" for n in names if env.contains(n)]
        lines += [f"export VBRT_DEBUG_OUT={shlex.quote(os.path.join(t, 'debug.out'))}",
                  f"LB_T={shlex.quote(t)}", f"LB_EXE={shlex.quote(self.exe)}",
                  f"LB_DIR={shlex.quote(self.project_dir)}", f"LB_TITLE={shlex.quote(self.console_title)}"]
        run = os.path.join(t, "console-run.sh")
        with open(run, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n" + CONSOLE_RUN.split("\n", 1)[1])
        launch = os.path.join(t, "console-launch.sh")
        with open(launch, "w", encoding="utf-8") as f:
            f.write(CONSOLE_LAUNCH)
        return [launch, t, self.exe] + term + ["/bin/bash", run]

    def _console_win(self, p, env):
        """Windows: the arguments of the Python of the IDE for CONSOLE_WIN (a console window of its own for the
        program); Debug.Print through VBRT_DEBUG_OUT as on Linux"""
        t = self.tmp
        open(os.path.join(t, "debug.out"), "wb").close()
        env.insert("VBRT_DEBUG_OUT", os.path.join(t, "debug.out"))
        p.setProcessEnvironment(env)
        helper = os.path.join(t, "console-win.py")
        with open(helper, "w", encoding="utf-8") as f:
            f.write(CONSOLE_WIN)
        return [helper, t, self.exe, self.project_dir, self.console_title]

    def _console_kill(self):
        """Run > End of a program in a terminal window: the program and its window"""
        import signal
        try:
            with open(os.path.join(self.tmp, "console.pid")) as f:
                pid = int(f.read().strip())
        except (OSError, ValueError, TypeError):
            return
        if os.name == "nt":                     # cmd.exe of the window and the program in it
            import subprocess
            subprocess.run(["taskkill", "/PID", str(pid), "/T", "/F"], stdin=subprocess.DEVNULL,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, creationflags=0x08000000)
            return
        try:
            pg = os.getpgid(pid)
            if pg == pid:
                os.killpg(pg, signal.SIGHUP)
            else:
                os.kill(pid, signal.SIGHUP)
        except OSError:
            pass

    # ------------------------------------------------------------ the debugger
    def _connected(self):
        sock = self.server.nextPendingConnection()
        if sock is None:
            return
        if self.session is not None:            # a component: each program that loads it connects (the last one is
            if self.sock is not None:           # the one that breaks; an earlier one goes on)
                self.sock.close()
            self.buf = b""
            self.pending.clear()
            sock.disconnected.connect(lambda s=sock: self._gone(s))
            self._session_ec()
        self.sock = sock
        self.sock.readyRead.connect(self._read)

    def _session_ec(self):
        """a program that has the component connected: Edit and Continue with it when it was compiled while the
        component runs (lbvc wrote <component file>.ec.c, Phase 49): its C is the base of the changes"""
        ss = self.session or {}
        # (Windows: the COM server made with --ec, its C next to it - each program loads it as it was made)
        base = (ss.get("path") or "") + ".ec.c" if ss.get("native") else (ss.get("dbgfile") or "") + ".ec.c"
        self.ec, self.ec_c, self.ec_texts = False, None, {}
        if ss.get("ec_base") is None or not (ss.get("dbgfile") or ss.get("native")) or not os.path.exists(base) \
                or not self.tmp:
            return
        ss["ec_n"] = ss.get("ec_n", 0) + 1
        own = os.path.join(self.tmp, f"base{ss['ec_n']}.ec.c")
        try:
            shutil.copyfile(base, own)
        except OSError:
            return
        self.ec, self.ec_c, self.ec_texts = True, own, dict(ss["ec_base"])

    def _gone(self, sock):
        """the program that called the component ended (or unloaded it): the run waits for the next one"""
        if sock is not self.sock:
            return
        self.sock = None
        self.pending.clear()
        self.buf = b""
        if self.state == "break":
            self._set("running")

    def _read(self):
        if self.sock is None:
            return
        self.buf += bytes(self.sock.readAll())
        while b"\n" in self.buf:
            line, self.buf = self.buf.split(b"\n", 1)
            self._line(line.decode("utf-8", "replace"))

    def _line(self, line):
        parts = line.split("\t")
        if parts[0] == "hello":
            self.send(f"trap {self.trap_provider()}")
            if self.sql_auto_provider():
                self.send("sqlauto 1")
            for cmd in self.watch_provider():
                self.send(cmd)
            for mod, ln in self.bp_provider():
                self.send(f"bp+ {mod} {ln}")
            self.send(self.first)
            return
        if parts[0] == "sqlcall":               # (Phase 64: the T-SQL Debugger; nothing connected: on at once)
            vals = [unescape_field(x) for x in parts[1:]]
            if self.receivers(self.sql_call) > 0:
                self.sql_call.emit(vals)
            else:
                self.send("sqlgo")
            return
        if parts[0] in ("sqlrow", "sqlfail"):  # (the answer of a sqlexec: Phase 64 part 4)
            self._sql_reply = parts
            return
        if parts[0] == "sqlend":
            self.sql_end.emit()
            return
        if parts[0] == "break" and len(parts) >= 4:
            self._set("break")
            self.broke.emit(parts[1], int(parts[2]), parts[3], "\t".join(parts[4:]))
            return
        if not self.pending:
            return
        kind, cb, acc = self.pending[0]
        if kind == "multi":
            if line == "end":
                self.pending.pop(0)
                cb(acc)
            else:
                acc.append(parts)
        else:
            self.pending.pop(0)
            cb(parts[0] == "ok", "\t".join(parts[1:]))

    def send(self, cmd):
        if self.sock is not None:
            self.sock.write((cmd.replace("\n", " ") + "\n").encode("utf-8"))
            self.sock.flush()

    def sql_exec(self, sql, timeout=30):
        """(Phase 64 part 4) a statement of the T-SQL Debugger on the connection of the program's call (it waits in
        its sqlcall): -> the values of its first row; tsqldbg.DebugError when it fails"""
        import time
        from PyQt6.QtCore import QCoreApplication
        from .tsqldbg import DebugError
        if self.sock is None:
            raise DebugError("The program is not running.")
        self._sql_reply = None
        esc = sql.replace("\\", "\\\\").replace("\t", "\\t").replace("\n", "\\n").replace("\r", "\\r")
        self.send("sqlexec\t" + esc)
        end = time.time() + timeout
        while self._sql_reply is None and self.sock is not None and time.time() < end:
            if self.sock.bytesAvailable() > 0 or self.sock.waitForReadyRead(20):
                self._read()                    # (readyRead is not emitted again inside its own slot)
            if self._sql_reply is None:
                QCoreApplication.processEvents()
        r, self._sql_reply = self._sql_reply, None
        if r is None:
            raise DebugError("The program does not answer.")
        vals = [unescape_field(x) for x in r[1:]]
        if r[0] == "sqlfail":
            raise DebugError(vals[0] if vals else "The statement failed.")
        return vals

    def request(self, cmd, cb, multi=False):
        """a question to the program in break mode; cb(rows) for locals/stack, cb(ok, text) else"""
        if self.sock is None or self.state != "break":
            return False
        self.pending.append(("multi" if multi else "one", cb, []))
        self.send(cmd)
        return True

    def resume(self, cmd):
        """go, step, over, out, runto <module> <line>, errgo, errstep"""
        if self.state == "break":
            self.pending.clear()
            self._set("running")
            self.send(cmd)

    def pause(self):
        if self.state == "running":
            self.send("pause")

    def _ended(self, code, status):
        p = self.proc
        if p is not None:
            self._collect_err(p)
            rest = bytes(p.readAllStandardOutput()).decode("utf-8", "replace")
            if rest:
                self.output.emit(rest)
        self.proc = None
        if self.sock is not None:
            self.sock.close()
            self.sock = None
        if self.server is not None:
            self.server.close()
            self.server = None
        if self.spy is not None:
            self.spy.close()
            self.spy = None
        self.pending.clear()
        self.buf = b""
        self._set("design")
        for line in self.stderr.splitlines():       # Compile On Demand: a procedure with a compile error was called
            ce = ERROR_RE.match(line.strip())
            if ce:
                f = ce.group(1)
                if self.copy_dir and f.startswith(self.copy_dir):
                    f = f[len(self.copy_dir) + 1:]
                self.compile_error.emit(f, int(ce.group(2)), int(ce.group(3)), ce.group(4))
                self.cleanup()
                return
        m = RUNTIME_RE.search(self.stderr)
        if m:
            self.runtime_error.emit(int(m.group(1)), m.group(2).strip())
        self.cleanup()

    # ------------------------------------------------------------ Run of an ActiveX DLL / Control (Project Properties >
    # Debugging, as VB6's): "Wait for components to be created" - the project's classes are registered while it runs,
    # for the programs that create its objects (CreateObject, New, a control on their forms); "Start program" - that
    # program starts too, and the run ends with it. On Windows the COM server is made into a temporary folder and
    # registered (regsvr32: the user's own registry without administrator rights), unregistered at the end; on Linux
    # the project is registered for the programs of LinBASIC (which compile it into themselves) and the registry is
    # given back at the end. Its code breaks in the IDE while the other program calls it: on Windows the server is
    # made with the hooks of the debugger and <server>.dbg next to it names the IDE's pipe (comserver.c); on Linux
    # the component's code in the other program has the hooks (lbvc: idle there) and <XDG_RUNTIME_DIR or
    # /tmp>/linbasic-debug-<component> names the IDE's socket (debug.c vb_dbg_component).
    def start_component(self, project, codepage, option=0, program="", target=None, debug=True, dhtml_page=None):
        if self.state != "design":
            return
        self.group_names = []
        self.project, self.codepage = project, codepage
        self.ec, self.ec_c, self.ec_gen, self.ec_texts = False, None, 0, {}
        ext = {"OleDll": ".dll", "Control": ".ocx"}.get(getattr(project, "ptype", ""), ".dll")
        self.session = {"name": project.name, "program": program if option == 2 else "", "vbp": project.path,
                        "codepage": codepage, "path": None, "proc": None, "prev": None, "native": os.name == "nt"}
        if os.name == "nt":                     # the COM server, made as Make makes it, in a temporary folder
            target = target or ("win64" if sys.maxsize > 2 ** 32 else "win32")
            tmp_out = os.path.join(tempfile.mkdtemp(prefix="lbstudio-comp-"), project.name + ext)
            self.session["path"] = tmp_out
            if dhtml_page:                      # a DHTML Application (Phase 61): its page in the browser
                prog, args = dhtml_browser()
                self.session["program"] = prog
                self.session["args"] = args + [os.path.join(os.path.dirname(tmp_out), dhtml_page)]
                self.session["ie64"] = sys.maxsize > 2 ** 32 and os.path.basename(prog).lower() == "iexplore.exe" \
                    and not os.environ.get("LBSTUDIO_DHTML_BROWSER", "").strip()
            self.start(project, codepage, make_target=tmp_out, target=target, debug=debug)
            return
        self.debug = debug
        self._session_begin()

    def _session_begin(self):
        ss = self.session
        if ss["native"]:
            ok, text = self._regsvr(ss["path"], False)
            self.info.emit(text, "ok" if ok else "error")
            ss["ec_base"] = dict(self.ec_texts) if self.ec else None    # (Edit and Continue: the code it was made of)
            if not ok:
                self._session_end()
                return
            if self.debug:                      # the debugger: the pipe the server finds in <server>.dbg
                path = "\\\\.\\pipe\\" + os.path.basename(os.path.dirname(ss["path"])) + "-debug"
                self.server = QLocalServer(self)
                QLocalServer.removeServer(path)
                if self.server.listen(path):
                    self.server.newConnection.connect(self._connected)
                    try:
                        with open(ss["path"] + ".dbg", "w", encoding="utf-8") as f:
                            f.write(path + "\n")
                    except OSError as e:
                        self.info.emit(f"no break points in the component: {e}", "error")
                else:
                    self.server = None
        else:
            from lbvc import driver
            try:
                ss["prev"] = driver.load_registry().get(ss["name"].lower())
                driver.register_component(ss["vbp"], ss["codepage"])
                self.info.emit(f"{ss['name']} is registered for the programs of LinBASIC while it runs", "ok")
            except Exception as e:              # noqa: BLE001 - shown in the Output window
                self.info.emit(f"can't register the component: {e}", "error")
                self.session = None
                self._set("design")
                return
            if self.debug:                      # the debugger: the socket the programs find in linbasic-debug-<name>
                self.tmp = tempfile.mkdtemp(prefix="lbstudio-comp-")
                path = os.path.join(self.tmp, "debug.sock")
                self.server = QLocalServer(self)
                QLocalServer.removeServer(path)
                if self.server.listen(path):
                    self.server.newConnection.connect(self._connected)
                    ss["dbgfile"] = component_debug_file(ss["name"])
                    try:
                        with open(ss["dbgfile"], "w", encoding="utf-8") as f:
                            f.write(path + "\n")
                    except OSError as e:
                        self.info.emit(f"no break points in the component: {e}", "error")
                    # Edit and Continue (Phase 49): a program compiled while the component runs has its code in a
                    # form a change can go into (lbvc writes <file>.ec.c); the code the IDE has now is that code
                    try:
                        os.remove(ss["dbgfile"] + ".ec.c")
                    except OSError:
                        pass
                    ss["ec_base"] = {m.name: m.code_text().replace("\r\n", "\n") for m in self.project.modules} \
                        if os.environ.get("LBSTUDIO_NO_EC") != "1" else None
                else:
                    self.server = None
        self._set("running")
        if ss["program"]:
            p = QProcess(self)
            p.setWorkingDirectory(os.path.dirname(ss["program"]) or self.project_dir or os.path.expanduser("~"))
            p.finished.connect(lambda *a: self._session_end())
            p.errorOccurred.connect(lambda e: self._session_end() if e == QProcess.ProcessError.FailedToStart else None)
            ss["proc"] = p
            if ss.get("ie64"):                  # (Phase 61b: IE 11's 64-bit tab for the 64-bit DLL)
                ss["tabproc"] = ie64_single_process(True)
                QTimer.singleShot(15000, lambda s=ss: ie64_single_process(False, s.pop("tabproc", None))
                                  if "tabproc" in s else None)
            self.info.emit(f"Started {ss['program']}: the run ends with it", "info")
            p.start(ss["program"], ss.get("args") or [])
        else:
            self.info.emit("Waiting for components to be created (Run > End to stop)", "info")

    def _regsvr(self, path, unregister):
        import subprocess
        cmd = ["regsvr32", "/s"] + (["/u"] if unregister else []) + [path]
        try:
            r = subprocess.run(cmd, capture_output=True, timeout=120)
        except (OSError, subprocess.TimeoutExpired) as e:
            return False, f"regsvr32 {path}: {e}"
        what = "unregistered" if unregister else "registered for this run"
        return r.returncode == 0, (f"{os.path.basename(path)} {what}" if r.returncode == 0 else
                                   f"regsvr32 {path} failed ({r.returncode})")

    def _session_end(self):
        ss, self.session = self.session, None
        if ss is None:
            return
        if "tabproc" in ss:                     # (IE's setting as it was)
            ie64_single_process(False, ss.pop("tabproc"))
        p = ss.get("proc")
        if p is not None and p.state() != QProcess.ProcessState.NotRunning:
            p.kill()
            p.waitForFinished(2000)
        if self.sock is not None:               # (a program stopped in the component goes on)
            self.sock.close()
            self.sock = None
        if self.server is not None:
            self.server.close()
            self.server = None
        self.pending.clear()
        self.buf = b""
        self.debug = False
        if ss.get("dbgfile"):
            for f in (ss["dbgfile"], ss["dbgfile"] + ".ec.c"):
                try:
                    os.remove(f)
                except OSError:
                    pass
        self.ec, self.ec_c, self.ec_texts = False, None, {}
        if ss["native"] and ss.get("path") and os.path.exists(ss["path"]):
            ok, text = self._regsvr(ss["path"], True)
            self.info.emit(text, "info" if ok else "error")
            shutil.rmtree(os.path.dirname(ss["path"]), ignore_errors=True)
        elif not ss["native"]:
            from lbvc import driver
            import json
            try:                                # the registry as it was before the run
                reg = driver.load_registry()
                if ss.get("prev") is None:
                    reg.pop(ss["name"].lower(), None)
                else:
                    reg[ss["name"].lower()] = ss["prev"]
                with open(driver.registry_path(), "w", encoding="utf-8") as f:
                    json.dump(reg, f, indent=1, ensure_ascii=False)
            except Exception:                   # noqa: BLE001 - best effort
                pass
        self._set("design")
        self.cleanup()

    def stop(self):
        """Run > End"""
        if self.session is not None and self.proc is None:
            self._session_end()
            return
        if self.proc is not None:
            if getattr(self, "console_run", False) and self.tmp:
                self._console_kill()
            self.proc.kill()
            self.proc.waitForFinished(2000)

    def cleanup(self):
        if self.tmp and os.path.isdir(self.tmp) and self.state == "design":
            shutil.rmtree(self.tmp, ignore_errors=True)
            self.tmp = None


_KEEP = object()


def ie64_single_process(on, prev=_KEEP):
    """(64-bit IDE, F5 of a DHTML Application - Phase 61b) IE 11 on 64-bit Windows shows pages in 32-bit tab
    processes, which cannot load the 64-bit DLL; with TabProcGrowth = 0 (HKCU\\Software\\Microsoft\\Internet
    Explorer\\Main) a new 64-bit iexplore.exe shows them in its own 64-bit process. on: set for the start of IE (the
    value it had returned); off: the value given back (None: there was none)"""
    try:
        import winreg
    except ImportError:
        return None
    key = r"Software\Microsoft\Internet Explorer\Main"
    try:
        with winreg.CreateKey(winreg.HKEY_CURRENT_USER, key) as k:
            if on:
                try:
                    old = winreg.QueryValueEx(k, "TabProcGrowth")[0]
                except OSError:
                    old = None
                winreg.SetValueEx(k, "TabProcGrowth", 0, winreg.REG_DWORD, 0)
                return old
            if prev is _KEEP:
                return None
            if prev is None:
                try:
                    winreg.DeleteValue(k, "TabProcGrowth")
                except OSError:
                    pass
            else:
                winreg.SetValueEx(k, "TabProcGrowth", 0, winreg.REG_DWORD if isinstance(prev, int) else winreg.REG_SZ,
                                  prev)
    except OSError:
        return None
    return None


def dhtml_browser():
    """Windows, F5 of a DHTML Application (Phase 61): the program that shows its page with the DLL just made -
    Internet Explorer (32-bit IDE: its 32-bit tabs; 64-bit IDE: the 64-bit iexplore.exe in one process, TabProcGrowth
    = 0 while it starts - ie64_single_process; LBSTUDIO_DHTML_IE64=0, or no 64-bit IE: the HTML Application host of the
    system, mshta.exe of System32, 64-bit, whose pages have the document mode of an HTML Application).
    LBSTUDIO_DHTML_BROWSER: another program."""
    own = os.environ.get("LBSTUDIO_DHTML_BROWSER", "").strip()
    if own:                                     # (a program and its first arguments; "..." around a path)
        import shlex
        parts = [x.strip('"') for x in shlex.split(own, posix=False)]
        return parts[0], parts[1:]
    if sys.maxsize > 2 ** 32:
        ie64 = os.path.join(os.environ.get("ProgramW6432") or os.environ.get("ProgramFiles", "C:\\Program Files"),
                            "Internet Explorer", "iexplore.exe")
        if os.environ.get("LBSTUDIO_DHTML_IE64", "1") != "0" and os.path.isfile(ie64):
            return ie64, ["-noframemerging"]
        return os.path.join(os.environ.get("SystemRoot", "C:\\Windows"), "System32", "mshta.exe"), []
    ie = os.path.join(os.environ.get("ProgramFiles", "C:\\Program Files"), "Internet Explorer", "iexplore.exe")
    return ie, ["-noframemerging"]
