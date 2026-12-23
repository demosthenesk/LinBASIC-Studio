#!/usr/bin/env python3
# LinBASIC Studio - DHTML Application tests (Phase 61): each folder tests/dhtml/<name>/ is a DHTML Application
# project of VB6 (DHTML Page designers, LinBASIC Studio's own modDHTML). lbvc makes the host program and its pages
# (<Project>_<Page>.htm); the program shows the first page on Qt WebEngine (Qt "offscreen") and, once it has come,
# clicks the elements named in <name>/clicks.txt (LINBASIC_DHTML_TEST, as VB-TESTS/DEV-61/ie.vbs does in Internet
# Explorer); then the last page's address and about:blank (Unload, Terminate). What the pages wrote (dhlog.txt) and
# the address ("url <file>") are compared with what VB6's DLL wrote in Internet Explorer 11 on Windows 7
# (<name>/expected/<name>.txt, VB6 oracle VB-TESTS/DEV-61).
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/dhtml/run_tests.py [names...]
import glob, os, re, shutil, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))
sys.path.insert(0, os.path.join(HERE, '..'))
from progrun import run_prog   # noqa: E402
from lbvc.driver import compile_project, build_exe, find_runtime, write_dhtml_pages, web_so   # noqa: E402


def main():
    names = sys.argv[1:] or sorted(os.path.basename(d) for d in glob.glob(os.path.join(HERE, '*')) if os.path.isdir(d)
                                   and glob.glob(os.path.join(d, '*.vbp')))
    rt = find_runtime()
    passed = failed = pending = 0
    if not web_so(rt):
        print("skip: runtime/forms/libvbweb.so is not there (no Qt WebEngine)")
        print("passed 0, failed 0, without VB6 output 0")
        return
    for n in names:
        src = os.path.join(HERE, n)
        vbp = glob.glob(os.path.join(src, '*.vbp'))[0]
        work = os.path.join(HERE, 'work', n)
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work)
        for f in os.listdir(src):               # the files of the pages (other .htm, pictures ...)
            fp = os.path.join(src, f)
            if os.path.isfile(fp) and os.path.splitext(f)[1].lower() in ('.htm', '.html', '.gif', '.jpg', '.png', '.css'):
                shutil.copy(fp, work)
        try:
            csrc, _ = compile_project([vbp])
        except Exception as e:
            print(f"FAIL {n} (compile): {e}")
            failed += 1
            continue
        exe = os.path.join(work, 'prog')
        build_exe(csrc, exe, rt)
        write_dhtml_pages(csrc, work)
        cf = os.path.join(src, 'clicks.txt')
        clicks = open(cf).read().strip() if os.path.exists(cf) else ''
        xr = os.path.join(work, '.xdg')
        os.makedirs(xr, mode=0o700, exist_ok=True)
        env = dict(os.environ, QT_QPA_PLATFORM='offscreen', XDG_RUNTIME_DIR=xr, VBRT_NO_ERRBOX='1',
                   LINBASIC_DHTML_TEST=clicks, LINBASIC_DHTML_URLLOG=os.path.join(work, 'urllog.txt'))
        cmd = [exe]
        if os.path.exists(os.path.join(src, 'page.txt')):
            cmd.append(open(os.path.join(src, 'page.txt')).read().strip())
        import resource                         # Chromium (Qt WebEngine) reserves more address space than the
        lim = resource.getrlimit(resource.RLIMIT_AS)        # ulimit -v of the suites (a soft limit): not for these
        resource.setrlimit(resource.RLIMIT_AS, (lim[1], lim[1]))
        try:
            r = run_prog(cmd, 240, cwd=work, capture_output=True, text=True, env=env)
        finally:
            resource.setrlimit(resource.RLIMIT_AS, lim)
        got = b''
        for f in ('dhlog.txt', 'urllog.txt'):
            p = os.path.join(work, f)
            if os.path.exists(p):
                got += open(p, 'rb').read()
        if r.returncode != 0:
            got += f"[exit {r.returncode}] {(r.stderr or '')[-2000:]}".encode()
        got = got.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
        clsid = re.compile(rb'clsid:[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}')
        got = clsid.sub(b'clsid:*', got)        # (the CLSID of the page's class: VB6's DLL's, the program's own)
        exp_path = os.path.join(src, 'expected', n + '.txt')
        if not os.path.exists(exp_path):
            with open(os.path.join(work, n + '.txt'), 'wb') as f:
                f.write(got)
            print(f"---- {n}: no VB6 output yet; lbvc wrote work/{n}/{n}.txt")
            pending += 1
            continue
        exp = clsid.sub(b'clsid:*', open(exp_path, 'rb').read().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))
        if got == exp:
            print(f"ok   {n}")
            passed += 1
            continue
        failed += 1
        print(f"FAIL {n}")
        el, gl = exp.decode('cp1252').split('\r\n'), got.decode('cp1252', 'replace').split('\r\n')
        for i in range(max(len(el), len(gl))):
            a = el[i] if i < len(el) else '<none>'
            b = gl[i] if i < len(gl) else '<none>'
            if a != b:
                print(f"   line {i + 1}\n     VB6:  {a!r}\n     lbvc: {b!r}")
    print(f"passed {passed}, failed {failed}, without VB6 output {pending}")


if __name__ == '__main__':
    main()
