#!/usr/bin/env python3
# LinBASIC Studio - IIS Applications (WebClasses, Phase 57): the oracle project of VB-TESTS/DEV-57 (wc57/: Wc57.vbp
# with WebClass1 - no state, the templates Page1 / Page2, the custom WebItem Info - and WebClass2 - wcRetainInstance)
# made by lbvc as the web server program of Linux, run, and asked what the VB6 DLL under IIS 7.5 was asked
# (wcclient.py: 75 requests); the answers, normalized (Date, Server, the session cookie's value), must be VB6's
# (wc57/expected/iis.txt) byte for byte. Also: the .asp files lbvc writes are VB6's (expected/*.ASP), and the same
# server behind FastCGI (-f host:port) answers the same page.
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/web/run_tests.py [names...]
import os
import shutil
import socket
import struct
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
COMPILER = os.path.join(ROOT, "compiler")


def free_port():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def wait_port(port, proc, seconds=30):
    t0 = time.time()
    while time.time() - t0 < seconds:
        if proc.poll() is not None:
            return False
        try:
            socket.create_connection(("127.0.0.1", port), timeout=0.2).close()
            return True
        except OSError:
            time.sleep(0.1)
    return False


def build(name):
    src = os.path.join(HERE, name)
    work = os.path.join(HERE, "work", name)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(src, work, ignore=shutil.ignore_patterns("expected"))
    os.makedirs(os.path.join(work, "ev"))
    vbp = next(f for f in os.listdir(work) if f.lower().endswith(".vbp"))
    exe = os.path.join(work, "server")
    r = subprocess.run([sys.executable, "-m", "lbvc", os.path.join(work, vbp), "-o", exe], cwd=COMPILER,
                       capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(exe):
        raise AssertionError("lbvc failed:\n" + r.stdout + r.stderr)
    return work, exe


def env():
    e = dict(os.environ)
    e["VBRT_CODEPAGE"] = "1253"                 # (the ANSI code page of the oracle's Windows: Greek)
    return e


def t_wc57(extra=()):
    """the 75 requests of the oracle: VB6's answers (IIS 7.5, VB6's Wc57.dll), byte for byte"""
    work, exe = build("wc57")
    exp = os.path.join(HERE, "wc57", "expected")
    for n in ("WebClass1.ASP", "WebClass2.ASP"):            # (VB6's Make writes them next to the DLL)
        got = open(os.path.join(work, n), "rb").read()
        want = open(os.path.join(exp, n), "rb").read()
        assert got == want, (n, got, want)
    port = free_port()
    p = subprocess.Popen([exe, "-p", str(port), "-a", "/wc57", "-r", work, "-q"] + list(extra), env=env(), cwd=work,
                         stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    try:
        assert wait_port(port, p), "the server did not start: " + (p.stderr.read().decode() if p.poll() is not None else "")
        out = os.path.join(work, "transcript.txt")
        r = subprocess.run([sys.executable, os.path.join(HERE, "wcclient.py"), f"http://127.0.0.1:{port}/wc57/", out],
                           capture_output=True, text=True, timeout=600)
        assert r.returncode == 0, r.stdout + r.stderr
        assert p.poll() is None, "the server ended"
    finally:
        p.kill()
        p.wait()
    got = open(out, "rb").read()
    want = open(os.path.join(exp, "iis.txt"), "rb").read()
    if got != want:
        import difflib
        d = list(difflib.unified_diff(want.decode("latin-1").splitlines(), got.decode("latin-1").splitlines(),
                                      "VB6 (IIS)", "LinBASIC", lineterm=""))
        raise AssertionError("\n".join(d[:80]))


def _fcgi_record(t, rid, content):
    return struct.pack(">BBHHBB", 1, t, rid, len(content), 0, 0) + content


def _fcgi_pair(n, v):
    n, v = n.encode(), v.encode()
    enc = lambda x: bytes([len(x)]) if len(x) < 128 else struct.pack(">I", len(x) | 0x80000000)
    return enc(n) + enc(v) + n + v


def fcgi_get(port, script, query="", headers=()):
    """a request of a web server to the FastCGI program: STDOUT (the CGI headers and the body)"""
    s = socket.create_connection(("127.0.0.1", port), timeout=30)
    params = b"".join(_fcgi_pair(k, v) for k, v in [("REQUEST_METHOD", "GET"), ("SCRIPT_NAME", script),
                                                     ("REQUEST_URI", script + ("?" + query if query else "")),
                                                     ("QUERY_STRING", query), ("SERVER_PROTOCOL", "HTTP/1.1"),
                                                     ("SERVER_NAME", "localhost"), ("SERVER_PORT", "80"),
                                                     ("REMOTE_ADDR", "127.0.0.1")] + list(headers))
    s.sendall(_fcgi_record(1, 1, struct.pack(">HB5x", 1, 0)) + _fcgi_record(4, 1, params) + _fcgi_record(4, 1, b"") +
              _fcgi_record(5, 1, b""))
    data = b""
    while True:
        b = s.recv(65536)
        if not b:
            break
        data += b
    s.close()
    out, i, ended = b"", 0, False
    while i + 8 <= len(data):
        _v, t, _rid, n, pad = struct.unpack(">BBHHB", data[i:i + 7])
        if t == 6:
            out += data[i + 8:i + 8 + n]
        elif t == 3:
            ended = True
        i += 8 + n + pad
    assert ended, "no FCGI_END_REQUEST"
    return out


def t_fastcgi():
    """the same program as a FastCGI application (-f host:port: Apache's mod_proxy_fcgi, nginx's fastcgi_pass):
    the page of the start as IIS sent it, with Status: and the headers of ASP"""
    work, exe = build("wc57")
    port = free_port()
    p = subprocess.Popen([exe, "-f", f"127.0.0.1:{port}", "-a", "/wc57", "-r", work, "-q"], env=env(), cwd=work,
                         stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    try:
        assert wait_port(port, p), "the FastCGI server did not start"
        out = fcgi_get(port, "/wc57/WebClass1.ASP", "", [("HTTP_USER_AGENT", "Mozilla/4.0 (compatible; MSIE 6.0; "
                                                                               "Windows NT 5.1)")])
        head, _, body = out.partition(b"\r\n\r\n")
        lines = head.decode("latin-1").split("\r\n")
        assert lines[0] == "Status: 200 OK", lines
        assert "Content-Type: text/html" in lines and any(x.startswith("Set-Cookie: ASPSESSIONID") for x in lines), lines
        want = open(os.path.join(HERE, "wc57", "expected", "iis.txt"), "rb").read().decode("latin-1")
        a = want.index("### start:")
        page = want[a:want.index("### ", a + 5)].split("\n\n", 1)[1]
        assert body.decode("latin-1") + "\n\n" == page, (body, page)
        out = fcgi_get(port, "/wc57/WebClass1.ASP", "WCI=Info&act=redirect")
        assert out.startswith(b"Status: 302 Object moved\r\n") and b"\r\nLocation: " in out, out[:300]
    finally:
        p.kill()
        p.wait()


def t_wc57_one():
    """the same with -t 1: one process, the requests one at a time (the IDE's F5)"""
    t_wc57(["-t", "1"])


def t_thr57():
    """requests at once (Phase 57b): the oracle Thr57 (VB-TESTS/DEV-57/thr) - VB6's DLL under IIS runs them on
    several threads at the same time, each thread with its own module data, one Application; LinBASIC's server with
    its workers must show the same (thrclient.py: properties that do not depend on which thread got which request)"""
    work, exe = build("thr57")
    port = free_port()
    p = subprocess.Popen([exe, "-p", str(port), "-a", "/thr57", "-r", work, "-q"], env=env(), cwd=work,
                         stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    try:
        assert wait_port(port, p), "the server did not start"
        out = os.path.join(work, "threads.txt")
        r = subprocess.run([sys.executable, os.path.join(HERE, "thrclient.py"), f"http://127.0.0.1:{port}/thr57/", out],
                           capture_output=True, text=True, timeout=300)
        assert r.returncode == 0, r.stdout + r.stderr
    finally:
        p.kill()
        p.wait()
    got = open(out).read()
    want = open(os.path.join(HERE, "thr57", "expected", "vb6.txt")).read()
    assert got == want, got + "\n---- raw:\n" + open(out + ".raw").read()[:2000]


TESTS = {"wc57": t_wc57, "wc57one": t_wc57_one, "thr57": t_thr57, "fastcgi": t_fastcgi}


def main():
    names = sys.argv[1:] or list(TESTS)
    passed = 0
    for n in names:
        try:
            TESTS[n]()
            print(f"PASS {n}")
            passed += 1
        except Exception as e:                  # noqa: BLE001 - the report of the test
            import traceback
            print(f"FAIL {n}: {e}")
            traceback.print_exc()
    print(f"{passed}/{len(names)} passed")
    return 0 if passed == len(names) else 1


if __name__ == "__main__":
    sys.exit(main())
