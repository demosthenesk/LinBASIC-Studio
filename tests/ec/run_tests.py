#!/usr/bin/env python3
"""Tests of Edit and Continue (Phase 46): a program made by lbvc --debug --ide --ec stops; this script changes its
code as the IDE does (the files of a copy of the project), makes the library of the change (lbvc --ec-patch), sends
"ec" with the maps of the lines, and lets the program go on; its output is checked.

ec46/: the changes the VB6 IDE took in break mode (its oracle: what each program wrote after F5, ec46/cases.json -
the line of the code window and its new text; the program stops at the Stop of line 20). ec46b, ec46c, ec46d: a For
and its temporaries, two changes one after the other, a Function's value, With of a Type, a class, a form (Me, an
event procedure), On Error kept, the line of a run-time error fixed, F8 after a change (scenarios.json). ec49
(Phase 49): a change in the code of an ActiveX DLL, in a group (App + Lib) and in the Run of the DLL (a program
compiled while it runs: the socket in linbasic-debug-lib, the C of the component in linbasic-debug-lib.ec.c) - the
changes VB6 took there (VB-TESTS/DEV-49).

    python3 tests/ec/run_tests.py [name ...]
    python.exe tests\\ec\\run_tests.py         (Windows: a named pipe, as QLocalServer has there)
"""
import difflib
import json
import os
import shutil
import socket
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

# (the named pipe of Windows: as tests/debugger/run_tests.py)
def pipe_server(name):
    """Windows: a byte-mode named pipe; (its name, a function that waits for the program and gives
    the connection as a text file)"""
    import ctypes
    import msvcrt
    from ctypes import wintypes
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.CreateNamedPipeW.restype = wintypes.HANDLE
    k.CreateNamedPipeW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, wintypes.DWORD,
                                   wintypes.DWORD, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p]
    k.ConnectNamedPipe.argtypes = [wintypes.HANDLE, ctypes.c_void_p]
    path = "\\\\.\\pipe\\" + name
    h = k.CreateNamedPipeW(path, 3, 0, 1, 65536, 65536, 0, None)     # PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE

    def accept():
        k.ConnectNamedPipe(h, None)
        fd = msvcrt.open_osfhandle(h, 0)
        return os.fdopen(fd, "r+b", buffering=0)
    return path, accept


class LineFile:
    """readline / write / flush over a raw pipe (text, UTF-8, lines end with \\n)"""

    def __init__(self, raw):
        self.raw, self.buf = raw, b""

    def readline(self):
        while b"\n" not in self.buf:
            d = self.raw.read(4096)
            if not d:
                break
            self.buf += d
        line, _, self.buf = self.buf.partition(b"\n")
        return line.decode("utf-8") + "\n"

    def write(self, s):
        self.raw.write(s.encode("utf-8"))

    def flush(self):
        pass


LBVC = [sys.executable, os.path.join(ROOT, "compiler", "lbvc.py")]
EXE = ".exe" if os.name == "nt" else ""


def line_map(old, new):
    """the lines of old in the lines of new, as the IDE sends them (ide/lbstudio/ecrules.py line_map)"""
    pairs = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(a=old, b=new, autojunk=False).get_opcodes():
        for i in range(i1, i2):
            j = j1 + (i - i1) if tag == "equal" else j1 + min(i - i1, max(j2 - j1 - 1, 0))
            pairs.append(f"{i + 1}-{j + 1}" + ("" if tag == "equal" else "*"))
    return ",".join(pairs)


def scenario(name, pdir, sc, log):
    """one run: build, the steps (wait for a break, change, ec, go on); the lines the program wrote, or None"""
    td = tempfile.mkdtemp(prefix="lbec-")
    src = os.path.join(td, "src")
    shutil.copytree(pdir, src)
    vbp = os.path.join(src, sc["vbp"])
    exe = os.path.join(td, "prog" + EXE)
    env = dict(os.environ)
    if os.name != "nt":
        env.setdefault("QT_QPA_PLATFORM", "offscreen")
        env.setdefault("XDG_RUNTIME_DIR", tempfile.mkdtemp(prefix="lbec-rt-"))
    comp = sc.get("component")                  # (Phase 49: Run of an ActiveX DLL - a program that has it in itself)
    cserver = sc.get("server")                  # (Phase 49, Windows: Run of an ActiveX DLL - its COM server)
    if sc.get("group"):                         # (Phase 49: a group - the code of its DLL in the program, not hidden)
        env["VBRT_DEBUG_GROUP"] = ",".join(sc["group"])
    if os.name == "nt":
        path, accept = pipe_server(os.path.basename(td))
    else:
        path = os.path.join(td, "dbg.sock")
        srv = socket.socket(socket.AF_UNIX)
        srv.bind(path)
        srv.listen(1)
        srv.settimeout(30)
    dbgfile, dll, reg = None, None, []
    if cserver:                                 # (the server as the IDE makes it - with its C and .def -, <server>.dbg
        dll = os.path.join(td, "srv", "Lib.dll")    # names the pipe, registered for the run; the program: COM)
        r = subprocess.run(LBVC + [os.path.join(src, cserver), "--debug", "--ide", "--ec", "-o", dll], capture_output=True,
                           text=True, env=env)
        if r.returncode or not os.path.exists(dll + ".ec.c"):
            log.append(f"the server: {r.stderr[-600:]}")
            return None
        with open(dll + ".dbg", "w", encoding="utf-8") as f:
            f.write(path + "\n")
        reg = ["regsvr32", "/s", dll]
        subprocess.run(reg, capture_output=True, timeout=120)
        env["LBVC_REGISTRY"] = os.path.join(td, "registry.json")    # (not the units of the component: CreateObject)
        shutil.copy(dll + ".ec.c", os.path.join(td, "base.ec.c"))
    if comp:                                    # (the IDE's socket: runner.component_debug_file, before the program
        cname = next(ln.split("=", 1)[1].strip().strip('"') for ln in open(os.path.join(src, comp))
                     if ln.startswith("Name="))
        dbgfile = os.path.join(env.get("XDG_RUNTIME_DIR") or env.get("TEMP") or "/tmp", "linbasic-debug-" + cname.lower())
        with open(dbgfile, "w", encoding="utf-8") as f:
            f.write(path + "\n")
        r = subprocess.run(LBVC + [vbp, "--ide", "-o", exe], capture_output=True, text=True, env=env)   # (--ide: its
        # Debug.Print on the output, as the lines of the other scenarios)
    elif cserver:
        r = subprocess.run(LBVC + [vbp, "--ide", "-o", exe], capture_output=True, text=True, env=env)
    else:
        r = subprocess.run(LBVC + [vbp, "--debug", "--ide", "--ec", "-o", exe], capture_output=True, text=True, env=env)
    if r.returncode:
        log.append(f"compile: {r.stderr}")
        if reg:
            subprocess.run(reg[:2] + ["/u"] + reg[2:], capture_output=True, timeout=120)
        return None
    if comp:
        if not os.path.exists(dbgfile + ".ec.c"):
            log.append("no C of the component for Edit and Continue")
            return None
        shutil.copy(dbgfile + ".ec.c", os.path.join(td, "base.ec.c"))
    p = subprocess.Popen([exe], env=env if comp or cserver else dict(env, VBRT_DEBUG=path), stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, cwd=src)
    if os.name == "nt":                         # (a program that dies before it connects: no endless wait)
        import threading
        got = []
        th = threading.Thread(target=lambda: got.append(accept()), daemon=True)
        th.start()
        th.join(60)
        if not got:
            p.kill()
            log.append("the program did not connect: " + (p.communicate(timeout=10)[0] or "")[-300:])
            return None
        f = LineFile(got[0])
    else:
        c, _ = srv.accept()
        c.settimeout(30)
        f = c.makefile("rw", newline="\n", encoding="utf-8")

    def send(s):
        log.append(">> " + s.replace("\t", " | ")[:160])
        f.write(s + "\n")
        f.flush()

    def recv():
        ln = f.readline()
        if not ln:
            return None
        ln = ln.rstrip("\n")
        log.append("<< " + ln.replace("\t", " | ")[:160])
        return ln

    ok = recv() == "hello"
    for m, l in sc.get("bps", []):
        send(f"bp+ {m} {l}")
    send("go")
    cur_c, gen, hits = os.path.join(td, "base.ec.c") if comp or cserver else exe + ".ec.c", 0, {}
    for st in sc["steps"] if ok else []:
        while True:
            b = recv()
            while b is not None and not b.startswith("break"):
                b = recv()
            if b is None:
                log.append("the program ended before the break")
                ok = False
                break
            _, mod, line = b.split("\t")[:3]
            k = (mod, int(line))
            hits[k] = hits.get(k, 0) + 1
            at = st["at"]
            if k == (at[0], at[1]) and hits[k] >= (at[2] if len(at) > 2 else 1):
                break
            send("go")
        if not ok:
            break
        if st.get("edit"):
            maps = []
            for fn, edits in st["edit"].items():
                fp = os.path.join(src, fn)
                raw = open(fp, newline="").read()
                eol = "\r\n" if "\r\n" in raw else "\n"
                old = raw.split(eol)
                new = list(old)
                for ln, text in sorted(edits, key=lambda x: -x[0]):
                    new[ln - 1:ln] = [] if text is None else text.split("\n")
                open(fp, "w", newline="").write(eol.join(new))
                maps.append(f"{os.path.splitext(os.path.basename(fn))[0]}:{line_map(old, new)}")
            gen += 1
            t0 = time.time()
            r = subprocess.run(LBVC + [os.path.join(src, comp or cserver) if comp or cserver else vbp, "--debug", "--ide",
                                       "--ec-patch", cur_c, "--ec-gen", str(gen),
                                       "-o", os.path.join(td, f"p{gen}" + (".dll" if os.name == "nt" else ".so"))],
                               capture_output=True, text=True, env=env)
            log.append(f"patch {time.time() - t0:.2f} s {r.stdout.strip()} {r.stderr.strip()[-400:]}")
            try:
                res = json.loads(r.stdout.strip().splitlines()[-1])
            except (ValueError, IndexError):
                ok = False
                break
            if res.get("reset"):
                log.append("reset: " + res["reset"])
                ok = False
                break
            if res["funcs"]:
                send("ec\t" + res["lib"] + "\t" + ",".join(f"{a}={b}" for a, b in res["funcs"]) + "\t" + ";".join(maps))
                if not (recv() or "").startswith("ok"):
                    ok = False
                    break
            cur_c = res["c"]
        send(st.get("then", "go"))
    send("bpclear")
    send("go")
    try:
        while recv() is not None:
            send("go")
    except (OSError, socket.timeout):
        pass
    try:
        out = p.communicate(timeout=30)[0].replace("\r\n", "\n")
    except subprocess.TimeoutExpired:
        p.kill()
        out = None
    if reg:
        subprocess.run(reg[:2] + ["/u"] + reg[2:], capture_output=True, timeout=120)
    shutil.rmtree(td, ignore_errors=True)
    for f in (dbgfile, (dbgfile or "") + ".ec.c") if dbgfile else ():
        if os.path.exists(f):
            os.remove(f)
    if not ok or out is None:
        return None
    return [x.rstrip() for x in out.split("\n") if x.strip() and not x.startswith("QStandardPaths")]


def cases():
    """the oracle of VB6: (name, project folder, scenario)"""
    d = os.path.join(HERE, "ec46")
    out = []
    for n, c in json.load(open(os.path.join(d, "cases.json"))).items():
        line, text = c["line"], c["text"]
        if text.lower().startswith(("sub ", "private sub ")):   # (the editor of VB6 adds the End Sub)
            text += "\nEnd Sub"
        lead = "" if line in (1, 2, 3, 5, 14, 25, 37) else "    "
        out.append((n, d, {"vbp": "Ec.vbp", "steps": [{"at": ["Module1", 21], "edit": {
            "Module1.bas": [[line + 1, (lead + text) if text else ""]]}}], "expect": c["expect"]}))
    for sub in ("ec46b", "ec46c", "ec46d", "ec49"):
        d = os.path.join(HERE, sub)
        for n, sc in json.load(open(os.path.join(d, "scenarios.json"))).items():
            out.append((f"{sub}.{n}", d, sc))
    return out


def main():
    want = set(sys.argv[1:])
    total = failed = 0
    for n, d, sc in cases():
        if want and n not in want:
            continue
        if sc.get("os", os.name) != os.name:    # (ec49: the Run of a component - Linux: in the program; Windows: COM)
            continue
        total += 1
        log = []
        got = scenario(n, d, sc, log)
        if got == sc["expect"]:
            print(f"ok    {n}", flush=True)
        else:
            failed += 1
            print(f"FAIL  {n}: want {sc['expect']} got {got}")
            print("      " + "\n      ".join(log[-25:]), flush=True)
    print(f"{total - failed}/{total} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
