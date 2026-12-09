#!/usr/bin/env python3
# LinBASIC Studio - object files linked into a program (issue #7): Declare ... Lib "x.obj" / "x.o", CDecl, and the
# arguments and results of Declare (Single, Double, Currency, String, ByRef). Each folder tests/link/<name>/ is a
# project whose program writes out.txt; it is compared with expected/<name>.txt (the lines VB6 can make with the same
# procedures in a DLL: VB-TESTS/DEV-15/link; the CDecl ones and the procedure of the assembler checked by hand).
# The objects: <name>/linux/*.o, <name>/win32/*.obj, <name>/win64/*.obj, made from <name>/src (see the files there).
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/link/run_tests.py [names...]      LBVC_TARGET=win32 / win64: as Windows programs in Wine;
#   LBVC_WIN_CC=tcc: linked by the Tiny C Compiler of LinBASIC Studio (the objects of Windows made ELF: coff.py)
import glob, os, shutil, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))
sys.path.insert(0, os.path.join(HERE, '..'))
from progrun import run_prog   # noqa: E402  (tests/progrun.py: a program that does not end, with its Wine)
from lbvc.driver import compile_project, build_exe, find_runtime   # noqa: E402


def main():
    names = sys.argv[1:] or sorted(os.path.basename(d) for d in glob.glob(os.path.join(HERE, '*'))
                                   if os.path.isdir(d) and glob.glob(os.path.join(d, '*.vbp')))
    target = os.environ.get('LBVC_TARGET', 'linux')
    rt = find_runtime()
    passed = failed = 0
    for n in names:
        src = os.path.join(HERE, n)
        if target == 'linux' and os.path.exists(os.path.join(src, 'WINDOWS-ONLY')):
            print(f"skip {n} (Windows only)")
            continue
        work = os.path.join(HERE, 'work', n)
        shutil.rmtree(work, ignore_errors=True)
        shutil.copytree(src, work, ignore=shutil.ignore_patterns('expected', 'src'))
        for dll in glob.glob(os.path.join(work, target, '*.dll')):   # a DLL of the project (t_import): by the .exe
            shutil.copy(dll, work)
        vbp = glob.glob(os.path.join(work, '*.vbp'))[0]
        try:
            csrc, _ = compile_project([vbp])
            exe = build_exe(csrc, os.path.join(work, 'prog'), rt, target=target) or os.path.join(work, 'prog')
        except (Exception, SystemExit) as e:
            print(f"FAIL {n} (compile): {e}")
            failed += 1
            continue
        cmd = [exe] if target == 'linux' else ['wine', exe]
        env = dict(os.environ, WINEDEBUG='-all', QT_QPA_PLATFORM='offscreen')
        r = run_prog(cmd, 120, cwd=work, capture_output=True, text=True, env=env)
        out = os.path.join(work, 'out.txt')
        got = open(out, 'rb').read() if os.path.exists(out) else b''
        if r.returncode != 0:
            got += f"[exit {r.returncode}] {r.stderr}".encode()
        exp = open(os.path.join(src, 'expected', n + '.txt'), 'rb').read()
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
    print(f"passed {passed}, failed {failed}")
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
