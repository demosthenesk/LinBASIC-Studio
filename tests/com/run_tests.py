#!/usr/bin/env python3
# LinBASIC Studio - the objects of COM of the programs on Linux (Phase 15.6): the tests c_com* are VB6 projects whose
# program writes out.txt; lbvc compiles them for Linux, the program runs its objects in Wine through lbcomhost.exe
# (runtime/comhost.c), and its output is compared with what VB6 wrote in the VM (<test>/expected/out.txt).
# The objects are Wine's own (vbscript, msxml3, msscript): where they differ from Windows' the output differs from
# VB6's, so each test also has expected/out-wine.txt, what it must write in Wine (the differences listed in KNOWN,
# with their reason); out-wine.txt is compared exactly, so a change of LinBASIC shows.
# The f_* tests (ActiveX controls, the OLE container) are of Windows: they run in the VM (com.c).
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/com/run_tests.py [names...]       (LBVC_COM_PREFIX: the Wine prefix; default work/wpfx)
import os, shutil, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))
from lbvc.driver import compile_project, build_exe, find_runtime, comhost_exe   # noqa: E402

TESTS = ['c_com1', 'c_com2', 'c_typeof', 'c_tlbapi', 'c_implnh', 'c_named']
# what Wine's own objects do otherwise than Windows' (not LinBASIC): the lines of the output, and why
KNOWN = {
    'c_com1': {
        'err4': "Wine's msscript.ocx does not keep the description of an error of an object of the script (AddObject); "
                "with the msscript.ocx of Windows in the prefix it is VB6's (\"failed 7\")",
        'events': "Wine's vbscript gives E_FAIL for a syntax error (Windows: 1002), Wine's msscript.ocx has no events "
                  "(Error) and Wine's msxml3 none of onreadystatechange; with the msscript.ocx of Windows the Error "
                  "event comes (scerr:)",
    },
    'c_com2': {
        'new': "Wine's DOMDocument has no IProvideClassInfo: TypeName is its interface (as VB6 shows an object "
               "without it), Windows' has it (DOMDocument)",
        'auto': "(the same: TypeName of Wine's DOMDocument)",
        'get1': "(the same: TypeName of Wine's DOMDocument)",
        'saxerr': "Wine's SAX reader gives E_FAIL (80004005) for a parse error, Windows' its own code (C00CE56D)",
        'stop': "an error of our handler stops Wine's SAX reader with our error as it is; Windows' msxml3 puts its "
                "own text (\"System error: -2146823288.\" and a line break)",
    },
}


# compile errors VB6 gives (its make log in <test>/expected/): the projects and the message
COMPILE_ERRORS = {
    'c_implnh': [('ImplNoHr.vbp', 'Bad interface for Implements: method does not return HRESULT'),
                 ('ImplLcid.vbp', 'Bad interface for Implements: method has out-only or LCID parameter')],
}


def compile_errors(name):
    """the projects of a test VB6 does not compile: lbvc must refuse them with VB6's message"""
    from lbvc.lexer import VBError
    bad = []
    for vbp, msg in COMPILE_ERRORS[name]:
        try:
            compile_project([os.path.join(HERE, name, vbp)], 'cp1252')
            bad.append(f'{vbp}: compiled (VB6: {msg})')
        except VBError as e:
            if msg not in str(e):
                bad.append(f'{vbp}: {e} (VB6: {msg})')
    return bad


def wine_prefix():
    p = os.environ.get('LBVC_COM_PREFIX') or os.path.join(HERE, 'work', 'wpfx')
    if not os.path.isdir(os.path.join(p, 'drive_c')):
        os.makedirs(p, exist_ok=True)
        env = dict(os.environ, WINEPREFIX=p, WINEDEBUG='-all')
        subprocess.run(['wineboot', '-i'], env=env, capture_output=True, timeout=600)
        subprocess.run(['wineserver', '-w'], env=env, capture_output=True, timeout=600)
    return p


def run(name, prefix):
    src = os.path.join(HERE, name)
    work = os.path.join(HERE, 'work', name)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(src, work, ignore=shutil.ignore_patterns('expected'))
    vbp = next(f for f in os.listdir(work) if f.lower().endswith('.vbp'))
    exe = os.path.join(work, os.path.splitext(vbp)[0])
    csrc, _ = compile_project([os.path.join(work, vbp)], 'cp1252')
    build_exe(csrc, exe, find_runtime())
    env = dict(os.environ, WINEPREFIX=prefix, WINEDEBUG='-all', QT_QPA_PLATFORM='offscreen')
    env.pop('LBVC_COMHOST', None)
    subprocess.run([exe], cwd=work, env=env, capture_output=True, timeout=600)
    out = os.path.join(work, 'out.txt')
    return open(out, 'rb').read() if os.path.exists(out) else b''


def main():
    names = sys.argv[1:] or TESTS
    if not shutil.which('wine'):
        print('SKIP com: Wine is not installed')
        return 0
    if not comhost_exe(find_runtime()):
        print('FAIL com: lbcomhost.exe not built (runtime/build-win.sh win32)')
        return 1
    prefix = wine_prefix()
    os.environ['WINEPREFIX'] = prefix            # (the type libraries of the references: its registry, reflibs)
    if os.environ.get('VB6_REA'):
        os.environ.setdefault('LBVC_TYPELIB_PATH', os.path.join(os.environ['VB6_REA'], 'System32'))
    fails = 0
    for n in names:
        if n in COMPILE_ERRORS:
            bad = compile_errors(n)
            print(f'FAIL {n}' if bad else f'PASS {n} (the compile errors of VB6)')
            for b in bad:
                print('    ' + b)
            fails += bool(bad)
            continue
        got = run(n, prefix)
        vb6 = open(os.path.join(HERE, n, 'expected', 'out.txt'), 'rb').read()
        wine = os.path.join(HERE, n, 'expected', 'out-wine.txt')
        want = open(wine, 'rb').read() if os.path.exists(wine) else vb6
        if got != want:
            fails += 1
            print(f'FAIL {n}')
            g, w = got.decode('cp1252', 'replace').splitlines(), want.decode('cp1252', 'replace').splitlines()
            for i in range(max(len(g), len(w))):
                a, b = (g[i] if i < len(g) else '<none>'), (w[i] if i < len(w) else '<none>')
                if a != b:
                    print(f'    line {i + 1}: got  {a!r}\n             want {b!r}')
            continue
        diff = [ln.split()[0] for ln, v in zip(got.decode('cp1252').splitlines(), vb6.decode('cp1252').splitlines())
                if ln != v and ln.split()]
        print(f'PASS {n}' + (f' (as VB6 but {", ".join(diff)}: KNOWN, Wine)' if diff else ' (as VB6)'))
        for k in diff:
            if k in KNOWN.get(n, {}):
                print(f'    KNOWN {k}: {KNOWN[n][k]}')
    print(f'com: {len(names) - fails}/{len(names)}')
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
