#!/usr/bin/env python3
# LinBASIC Studio - DDE between programs (Phase 16). The tests are VB6 projects that write what happens to srv.txt /
# cli.txt / cli3.txt; expected/ has what VB6's programs wrote in the Win7 VM (VB-TESTS/DEV-16, made by mkdde*.py).
# lbvc builds them for Linux (DDE over local sockets) or, with --wine, for win32 (DDEML, in Wine), and the programs
# run as the make.bat of the VM runs them: the source first, then the destinations.
# The events of different controls that come in one DoEvents (lines with two spaces in front) are compared as a
# set: their order is that of the conversations inside DDEML, which a program cannot count on.
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/dde/run_tests.py [--wine | --wine64] [names...]
import os, shutil, subprocess, sys, tempfile, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))
from lbvc.driver import compile_project, build_exe, find_runtime   # noqa: E402

# name: (projects, steps); a step: ('start', exe) in the background, ('run', exe) waiting, ('sleep', s),
# ('built',) the line make.bat writes to srv.txt between making the programs and running them
TESTS = {
    'dde1': (['DdeSrv', 'DdeCli'], [('start', 'DdeSrv'), ('sleep', 2), ('run', 'DdeCli'), ('sleep', 2)]),
    'dde2': (['Srv2', 'Cli2', 'Cli3'], [('start', 'Srv2'), ('sleep', 2), ('built',), ('start', 'Cli3'), ('sleep', 4),
                                        ('run', 'Cli2'), ('sleep', 2)]),
}
OUTS = ['srv.txt', 'cli.txt', 'cli3.txt']


def lines(b):
    return b.decode('cp1252', 'replace').replace('\r', '').rstrip('\n').split('\n') if b else []


def norm(ls):
    """the events of one DoEvents as a set"""
    out, block = [], []
    for l in ls + [None]:
        if l is not None and l.startswith('  '):
            block.append(l)
            continue
        out.extend(sorted(block))
        block = []
        if l is not None:
            out.append(l)
    return out


# Wine's DDEML is not Windows': on Windows 7 the programs of LinBASIC give VB6's output in every pair of source and
# destination, LinBASIC's or VB6's (VB-TESTS/DEV-16/lb1, lb2: run.bat); in Wine expected/<out>-wine.txt is what they
# give, compared exactly, so a change shows
KNOWN_WINE = [
    "Wine's DDEML loses the advise loop of an item that the same conversation also asks for (LinkRequest): an "
    "Automatic link of an item it also asked for gets no more changes, and LinkRequest gives 285",
    "a conversation the source ends (DdeDisconnect: its LinkTopic, LinkMode 0, LinkOpen Cancel, its Unload) does not "
    "reach the destination in Wine at once: no LinkClose there, its next method gives 285, not 282 / 293",
    "Wine acknowledges a LinkPoke that the source refused (285 on Windows)",
]


def vb6_expected(name, out, wine=False):
    if wine and os.path.exists(os.path.join(HERE, name, 'expected', out.replace('.txt', '-wine.txt'))):
        out = out.replace('.txt', '-wine.txt')
        return lines(open(os.path.join(HERE, name, 'expected', out), 'rb').read())
    p = os.path.join(HERE, name, 'expected', out)
    if not os.path.exists(p):
        return None
    ls = lines(open(p, 'rb').read())
    if name == 'dde2' and out == 'srv.txt' and 'built ' in ls:
        # VB6's IDE opens the links of frmC3.frm when it makes Cli3 (two conversations before "built"): not a program
        i = ls.index('built ')
        ls = [l for l in ls[:i] if l not in ('linkopen 0 False', 'linkclose')] + ls[i:]
    return ls


def run(name, wine, target='win32'):
    projects, steps = TESTS[name]
    work = os.path.join(HERE, 'work', name + (('-wine' if target == 'win32' else '-wine64') if wine else ''))
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(os.path.join(HERE, name), work, ignore=shutil.ignore_patterns('expected', '*.py'))
    exes = {}
    for p in projects:
        csrc, _ = compile_project([os.path.join(work, p + '.vbp')], 'cp1252')
        if wine:
            exes[p] = build_exe(csrc, os.path.join(work, p), find_runtime(), target=target) or os.path.join(work, p + '.exe')
        else:
            build_exe(csrc, os.path.join(work, p), find_runtime())
            exes[p] = os.path.join(work, p)
    env = dict(os.environ, QT_QPA_PLATFORM='offscreen', WINEDEBUG='-all')
    xvfb = None
    if wine:
        # a prefix of the tests (the user's may have DXVK, whose d3d9 Qt's Windows platform loads) and a screen of
        # Xvfb: the Qt of Windows has no offscreen platform
        env['WINEPREFIX'] = os.environ.get('LBVC_DDE_PREFIX') or os.path.join(HERE, 'work', 'wpfx')
        if not os.path.isdir(os.path.join(env['WINEPREFIX'], 'drive_c')):
            os.makedirs(env['WINEPREFIX'], exist_ok=True)
            subprocess.run(['wineboot', '-i'], env=env, capture_output=True, timeout=600)
            subprocess.run(['wineserver', '-w'], env=env, capture_output=True, timeout=600)
        if shutil.which('Xvfb'):
            env['DISPLAY'] = ':%d' % (90 + os.getpid() % 9)
            xvfb = subprocess.Popen(['Xvfb', env['DISPLAY'], '-screen', '0', '1280x1024x24'],
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            time.sleep(1)
    if not wine:
        env['XDG_RUNTIME_DIR'] = tempfile.mkdtemp(prefix='lbdde')  # its own folder of sockets (a short name)
    procs = []
    cmd = (lambda e: ['wine', exes[e]]) if wine else (lambda e: [exes[e]])
    for st in steps:
        if st[0] == 'start':
            procs.append(subprocess.Popen(cmd(st[1]), cwd=work, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
        elif st[0] == 'run':
            subprocess.run(cmd(st[1]), cwd=work, env=env, capture_output=True, timeout=120)
        elif st[0] == 'sleep':
            time.sleep(st[1] * (2 if wine else 1))   # (Wine starts a program more slowly)
        elif st[0] == 'built':
            with open(os.path.join(work, 'srv.txt'), 'ab') as f:
                f.write(b'built \r\n')
    for p in procs:
        try:
            p.wait(timeout=15)
        except subprocess.TimeoutExpired:
            p.kill()
    if not wine:
        shutil.rmtree(env['XDG_RUNTIME_DIR'], ignore_errors=True)
    else:
        subprocess.run(['wineserver', '-k'], env=env, capture_output=True, timeout=60)
        if xvfb:
            xvfb.kill()
    return {o: (lines(open(os.path.join(work, o), 'rb').read()) if os.path.exists(os.path.join(work, o)) else [])
            for o in OUTS}


def main():
    args = sys.argv[1:]
    target = 'win64' if '--wine64' in args else 'win32'
    wine = '--wine' in args or '--wine64' in args
    names = [a for a in args if not a.startswith('--')] or list(TESTS)
    if wine and not shutil.which('wine'):
        print('SKIP dde --wine: Wine is not installed')
        return 0
    fails = 0
    for n in names:
        got = run(n, wine, target)
        bad = []
        for o in OUTS:
            want = vb6_expected(n, o, wine)
            if want is None:
                continue
            g, w = norm(got[o]), norm(want)
            if g != w:
                bad.append(o)
                for i in range(max(len(g), len(w))):
                    a, b = (g[i] if i < len(g) else '<none>'), (w[i] if i < len(w) else '<none>')
                    if a != b:
                        print(f'    {o} line {i + 1}: got  {a!r}\n    {" " * len(o)}         want {b!r}')
        print(f'FAIL {n}' if bad else f'PASS {n} (as {"expected/*-wine.txt" if wine else "VB6"})')
        fails += bool(bad)
    if wine:
        for k in KNOWN_WINE:
            print('    KNOWN (Wine): ' + k)
    print(f'dde{f" ({target}, wine)" if wine else ""}: {len(names) - fails}/{len(names)}')
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
