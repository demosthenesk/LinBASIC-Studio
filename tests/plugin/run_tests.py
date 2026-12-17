#!/usr/bin/env python3
# LinBASIC Studio - plug-ins (Linux): an ActiveX DLL / control project built with lbvc --plugin is a shared library
# <Project>.so that a program built for plug-ins ([LinBASIC] PluginHost=1, lbvc --plugin-host) loads at run time from
# its folders of components (runtime/probe.c, component.c). Each folder tests/plugin/<name>/ has the projects of the
# components (two versions of each, in a1/a2 and c1/c2), the program (host/) and what VB6 wrote with the same code and
# the VB6-made DLL / OCX registered (expected/out_<case>.txt; VB-TESTS/DEV-PROBE). The cases are the file
# <program>.components next to the program: its folders (a1 / a2 first / none) choose the version.
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/plugin/run_tests.py [names...]
import glob, os, shutil, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
LBVC = os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py')

# <program>.components of each case (None: no file - the program's folder, bin, plugins: no plug-in there)
CASES = {'1': 'path=a1\n', '2': 'path=a2\npath=a1\n', 'none': None}


def lbvc(args, env):
    r = subprocess.run([sys.executable, LBVC] + args, capture_output=True, text=True, env=env)
    if r.returncode != 0:
        sys.stderr.write(r.stdout + r.stderr)
    return r.returncode == 0


def main():
    names = sys.argv[1:] or sorted(os.path.basename(d) for d in glob.glob(os.path.join(HERE, '*'))
                                   if os.path.isdir(os.path.join(d, 'host')))
    passed = failed = 0
    for n in names:
        src = os.path.join(HERE, n)
        work = os.path.join(HERE, 'work', n)
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work)
        env = dict(os.environ, LBVC_REGISTRY=os.path.join(work, 'components.json'), QT_QPA_PLATFORM='offscreen')
        env.pop('LBVC_PROBE_TRACE', None)
        ok = True
        for d in sorted(os.listdir(src)):        # a1, a2, c1, c2: the plug-ins, in work/<a|c><n>/ as a1 / a2
            vbps = glob.glob(os.path.join(src, d, '*.vbp'))
            if d in ('host', 'if', 'expected') or not vbps:
                continue
            dest = os.path.join(work, 'a' + d[1:])
            os.makedirs(dest, exist_ok=True)
            name = os.path.splitext(os.path.basename(vbps[0]))[0]
            ok = ok and lbvc(['--plugin', vbps[0], '-o', os.path.join(dest, name + '.so')], env)
        vbp = glob.glob(os.path.join(src, 'host', '*.vbp'))[0]
        prog = os.path.join(work, os.path.splitext(os.path.basename(vbp))[0])
        ok = ok and lbvc([vbp, '-o', prog], env)
        if not ok:
            print(f'FAIL {n}: build')
            failed += 1
            continue
        for case, cfg in CASES.items():
            comp = prog + '.components'
            if cfg is None:
                if os.path.exists(comp):
                    os.remove(comp)
            else:
                with open(comp, 'w') as f:
                    f.write(cfg)
            out = os.path.join(work, 'out.txt')
            if os.path.exists(out):
                os.remove(out)
            subprocess.run([prog], cwd=work, env=env, capture_output=True, timeout=60)
            try:
                got = open(out, 'rb').read().decode('cp1252').replace('\r\n', '\n')
            except OSError:
                got = '(no out.txt)\n'
            want = open(os.path.join(src, 'expected', f'out_{case}.txt'), 'rb').read().decode('cp1252').replace('\r\n', '\n')
            if got == want:
                print(f'PASS {n} {case}')
                passed += 1
            else:
                print(f'FAIL {n} {case}\n--- expected\n{want}--- got\n{got}')
                failed += 1
    print(f'{passed} passed, {failed} failed')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
