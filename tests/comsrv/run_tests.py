#!/usr/bin/env python3
# LinBASIC Studio - the COM servers of Phase 21: an ActiveX DLL project made as a COM server of Windows.
#   - the type library the compiler makes (compiler/lbvc/comsrv.py, tlbwrite.py) against the one VB6 made of the same
#     project in the VM (VB-TESTS/DEV-21: axdll, order, compat): expected/tlb-*.txt, the dump of VB6's type library
#     without its GUIDs (they are new in every build), read back by our reader (lbvc/typelib.py);
#   - Binary Compatibility (lbsrv1v2: two members added, against the library of lbsrv1): what VB6 made (compat);
#   - with mingw-w64 and Wine: the server made for win32 and win64, registered with regsvr32 in a prefix of its own,
#     and its clients: comcli.c (the calls of a VB6 client made against the type library: the vtables, events by a
#     connection point, a record, Err.Raise, For Each) -> expected/comcli.txt, the lines of VB6's client1 out.txt; and
#     test.vbs (VBScript, IDispatch) -> expected/vbs-wine.txt, VB6's vbs.txt but for what Wine's VBScript does
#     otherwise (KNOWN).
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/comsrv/run_tests.py [tlb] [compat] [win32] [win64]     (LBVC_COMSRV_PREFIX: the Wine prefix)
#   python3 tests/comsrv/run_tests.py --dump <dll or tlb>                 (the dump the expected files hold)
import os, shutil, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))
from lbvc import driver, comsrv, typelib   # noqa: E402

KNOWN = {
    'typename': "Wine's VBScript gives the name of the interface (_CCalc) for TypeName, Windows' strips the underscore",
    'array': "Wine's VBScript has no LBound / UBound / TypeName of an array of Longs (VT_I4 | VT_ARRAY)",
}


def dump(data):
    """the type library as text without its GUIDs (and without what only the file layout decides)"""
    if data[:2] == b'MZ':
        data = typelib.extract_typelib_resource(data, 1)
    lib = typelib.TypeLib(data)
    out = [f"lib {lib.name} version={lib.version} syskind={lib.syskind} doc={lib.helpstring!r}"]
    for t in lib.types:
        out.append(f"== {t.name} kind={t.kind} flags={t.flags:#x} version={t.version} doc={t.helpstring!r} "
                   f"impl={[(n if not n.startswith('{') else '?', f) for n, f in (t.impl or [])]} alias={t.alias}")
        for m in t.members:
            ps = ' '.join(f"[{p.name}:{p.type}:{p.flags:#x}:{p.default!r}]" for p in (m.params or []))
            out.append(f"   - {m.name} {m.kind} {m.invkind} memid={m.memid & 0xFFFFFFFF:#x} vt={m.vtoffset} "
                       f"flags={m.flags:#x} nopt={m.nopt} ret={m.type} value={m.value!r} offset={m.offset} "
                       f"doc={m.helpstring!r} {ps}")
    return '\n'.join(out) + '\n'


def compare(name, got, exp_file):
    exp = open(os.path.join(HERE, 'expected', exp_file), encoding='utf-8').read()
    if got == exp:
        print(f"PASS {name}")
        return True
    print(f"FAIL {name}")
    import difflib
    for l in list(difflib.unified_diff(exp.splitlines(), got.splitlines(), 'VB6', 'LinBASIC', lineterm=''))[:30]:
        print('   ', l)
    return False


def model(vbp, syskind=1, compat=(0, None, {}, None)):
    csrc, _ = driver.compile_project([vbp], 'cp1252', com_syskind=syskind)   # (a server: its property pages too)
    return comsrv.build(csrc.comp, csrc.project, syskind, compat), csrc


def t_tlb(td):
    ok = True
    for proj, exp in (('lbsrv1/LbSrv1.vbp', 'tlb-axdll.txt'), ('order/LbOrder.vbp', 'tlb-order.txt'),
                      ('impl/LbImpl.vbp', 'tlb-impl.txt'), ('ocx/LbCtl1.vbp', 'tlb-ocx.txt'),
                      ('ocx2/LbCtl2.vbp', 'tlb-ocx2.txt')):   # (VB6's LbCtl2.ocx: a page, __UCPage without events)
        m, _ = model(os.path.join(HERE, proj))
        p = os.path.join(td, 'x.tlb')
        comsrv.write_tlb(m, p)
        ok &= compare(f"tlb {proj}", dump(open(p, 'rb').read()), exp)
    return ok


def t_compat(td):
    """Binary Compatibility: lbsrv1v2 (Triple, Property Get Version added to CCalc) against the library of lbsrv1"""
    m1, _ = model(os.path.join(HERE, 'lbsrv1', 'LbSrv1.vbp'))
    work = os.path.join(td, 'v2')
    shutil.copytree(os.path.join(HERE, 'lbsrv1v2'), work)
    comsrv.write_tlb(m1, os.path.join(work, 'LbSrv1v1.tlb'))
    csrc, _ = driver.compile_project([os.path.join(work, 'LbSrv1.vbp')], 'cp1252')
    m2 = comsrv.build(csrc.comp, csrc.project, 1)
    p = os.path.join(td, 'v2.tlb')
    comsrv.write_tlb(m2, p)
    ok = compare("compat (Binary)", dump(open(p, 'rb').read()), 'tlb-compat.txt')
    old = {t.name.lower(): t.guid for t in m1.lib.types}
    new = {t.name.lower(): t.guid for t in m2.lib.types}
    bad = []
    if m2.lib_guid != m1.lib_guid:
        bad.append('the library has a new GUID')
    if new.get('ccalc___v0') != old['_ccalc'] or new['_ccalc'] == old['_ccalc'] or new['__ccalc'] == old['__ccalc']:
        bad.append('CCalc: the old IID is not the alias CCalc___v0, or _CCalc / __CCalc kept their IIDs')
    for k in ('ccalc', '_citems', 'citems', '_cglobal', 'cglobal', '_chidden', 'chidden', 'calcmode', 'calcpair'):
        if new[k] != old[k]:
            bad.append(f'{k}: a new GUID')
    print(('PASS' if not bad else 'FAIL') + ' compat GUIDs' + ''.join('\n    ' + b for b in bad))
    # a member removed: the compatibility is broken (VB6 asks; lbvc refuses unless LBVC_BREAK_COMPAT=1)
    cc = os.path.join(work, 'CCalc.cls')
    src = open(cc, 'rb').read().replace(b'Public Function Fail(', b'Private Function Fail(')
    open(cc, 'wb').write(src)
    csrc, _ = driver.compile_project([os.path.join(work, 'LbSrv1.vbp')], 'cp1252')
    try:
        comsrv.build(csrc.comp, csrc.project, 1)
        print("FAIL compat broken: no error")
        return False
    except comsrv.CompatError as e:
        good = "'Fail'" in e.msg and 'binary compatibility' in e.msg
        print(('PASS' if good else 'FAIL') + f" compat broken ({e.msg[:70]}...)")
        return ok and not bad and good


_prefix_ready = set()


def wine_prefix():
    """the Wine prefix of the tests (made the first time). In it the crash dialog of winedbg is off
    (HKCU\\Software\\Wine\\WineDbg ShowCrashDialog = 0): a test program that crashes ends with its backtrace on
    stderr, instead of a dialog nobody answers on the tests' Xvfb (the test would hang until its timeout)"""
    p = os.environ.get('LBVC_COMSRV_PREFIX') or os.path.join(HERE, 'work', 'wpfx')
    env = dict(os.environ, WINEPREFIX=p, WINEDEBUG='-all')
    if not os.path.isdir(os.path.join(p, 'drive_c')):
        os.makedirs(p, exist_ok=True)
        subprocess.run(['wineboot', '-i'], env=env, capture_output=True, timeout=600)
        subprocess.run(['wineserver', '-w'], env=env, capture_output=True, timeout=600)
    if p not in _prefix_ready:
        subprocess.run(['wine', 'reg', 'add', r'HKCU\Software\Wine\WineDbg', '/v', 'ShowCrashDialog', '/t', 'REG_DWORD',
                        '/d', '0', '/f'], env=env, capture_output=True, timeout=120)
        _prefix_ready.add(p)
    return p


def wine(prefix, args, cwd, timeout=120, display=None):
    env = dict(os.environ, WINEPREFIX=prefix, WINEDEBUG='-all')
    if display:
        env['DISPLAY'] = display
    r = subprocess.run(['wine'] + args, cwd=cwd, env=env, capture_output=True, timeout=timeout)
    return r.returncode, r.stdout.decode('utf-8', 'replace').replace('\r', '')


def t_wine(target):
    if not shutil.which('wine'):
        print(f"skip {target}: no wine")
        return True
    try:
        cc = driver.mingw_cc(target)
    except SystemExit:
        print(f"skip {target}: no mingw-w64")
        return True
    work = os.path.join(HERE, 'work', target)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(os.path.join(HERE, 'lbsrv1'), work)
    dll = os.path.join(work, 'LbSrv1.dll')
    r = subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py'), '--target', target,
                        os.path.join(work, 'LbSrv1.vbp'), '-o', dll], capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(dll):
        print(f"FAIL {target}: the server was not made\n{r.stdout}{r.stderr}")
        return False
    cli = os.path.join(work, 'comcli.exe')
    r = subprocess.run([cc, '-O1', '-w', '-o', cli, os.path.join(HERE, 'comcli.c'), '-lole32', '-loleaut32', '-luuid',
                        '-ladvapi32'], capture_output=True, text=True)
    if r.returncode != 0:
        print(f"FAIL {target}: comcli.c\n{r.stderr}")
        return False
    pfx = wine_prefix()
    sysdir = 'syswow64' if target == 'win32' else 'system32'
    regsvr = os.path.join(pfx, 'drive_c', 'windows', sysdir, 'regsvr32.exe')
    rc, out = wine(pfx, [regsvr, '/s', 'LbSrv1.dll'], work)
    ok = True
    rc, out = wine(pfx, [cli], work)
    ok &= compare(f"comcli {target}", out, 'comcli.txt')
    if target == 'win32':                       # (Wine's cscript is a 32-bit program)
        cs = os.path.join(pfx, 'drive_c', 'windows', 'syswow64', 'cscript.exe')
        shutil.copy(os.path.join(HERE, 'test.vbs'), work)
        rc, out = wine(pfx, [cs, '//nologo', 'test.vbs'], work)
        ok &= compare(f"vbs {target}", out, 'vbs-wine.txt')
    wine(pfx, [regsvr, '/s', '/u', 'LbSrv1.dll'], work)
    return ok


def t_ocx(target):
    """an ActiveX control (21.7): ocx/LbCtl1.vbp made as LbCtl1.ocx, registered, and ocxcli.c (a container of OLE
    controls doing what OcxCli.exe of VB6 does: the properties VB6 kept, the ambient properties, the extender, the
    events, Save and Load) -> expected/ocxcli.txt"""
    if not shutil.which('wine'):
        print(f"skip ocx {target}: no wine")
        return True
    try:
        cc = driver.mingw_cc(target)
    except SystemExit:
        print(f"skip ocx {target}: no mingw-w64")
        return True
    work = os.path.join(HERE, 'work', 'ocx-' + target)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(os.path.join(HERE, 'ocx'), work)
    ocx = os.path.join(work, 'LbCtl1.ocx')
    r = subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py'), '--target', target,
                        os.path.join(work, 'LbCtl1.vbp'), '-o', ocx], capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(ocx):
        print(f"FAIL ocx {target}: the control was not made\n{r.stdout}{r.stderr}")
        return False
    cli = os.path.join(work, 'ocxcli.exe')
    r = subprocess.run([cc, '-O1', '-w', '-o', cli, os.path.join(HERE, 'ocxcli.c'), '-lole32', '-loleaut32', '-luuid'],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(f"FAIL ocx {target}: ocxcli.c\n{r.stderr}")
        return False
    pfx = wine_prefix()
    sysdir = 'syswow64' if target == 'win32' else 'system32'
    regsvr = os.path.join(pfx, 'drive_c', 'windows', sysdir, 'regsvr32.exe')
    wine(pfx, [regsvr, '/s', 'LbCtl1.ocx'], work)
    rc, out = wine(pfx, [cli], work)
    ok = compare(f"ocx {target}", out, 'ocxcli.txt')
    wine(pfx, [regsvr, '/s', '/u', 'LbCtl1.ocx'], work)
    return ok


def t_dbg(target):
    """break points in a COM server while another program calls it (Phase 21, open items: F5 of an ActiveX DLL on
    Windows, ide/lbstudio/runner.py start_component): lbsrv1 made with --debug, registered; dbgide.c is the IDE's
    side (<server>.dbg names its pipe, as the IDE writes it) and starts comcli.exe: the server's code stops at the
    break points of CCalc (Add, Property Let Value) and at its Err.Raise (Break in Class Module), with its locals
    and the call stack, and goes on (the error: to the client); the client's output is still VB6's (comcli.txt)
    -> expected/dbg.txt"""
    if not shutil.which('wine'):
        print(f"skip dbg {target}: no wine")
        return True
    try:
        cc = driver.mingw_cc(target)
    except SystemExit:
        print(f"skip dbg {target}: no mingw-w64")
        return True
    work = os.path.join(HERE, 'work', 'dbg-' + target)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(os.path.join(HERE, 'lbsrv1'), work)
    dll = os.path.join(work, 'LbSrv1.dll')
    r = subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py'), '--target', target,
                        '--debug', os.path.join(work, 'LbSrv1.vbp'), '-o', dll], capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(dll):
        print(f"FAIL dbg {target}: the server was not made\n{r.stdout}{r.stderr}")
        return False
    for src, exe in (('comcli.c', 'comcli.exe'), ('dbgide.c', 'dbgide.exe')):
        r = subprocess.run([cc, '-O1', '-w', '-o', os.path.join(work, exe), os.path.join(HERE, src), '-lole32',
                            '-loleaut32', '-luuid', '-ladvapi32'], capture_output=True, text=True)
        if r.returncode != 0:
            print(f"FAIL dbg {target}: {src}\n{r.stderr}")
            return False
    pfx = wine_prefix()
    sysdir = 'syswow64' if target == 'win32' else 'system32'
    regsvr = os.path.join(pfx, 'drive_c', 'windows', sysdir, 'regsvr32.exe')
    wine(pfx, [regsvr, '/s', 'LbSrv1.dll'], work)
    try:
        rc, out = wine(pfx, ['dbgide.exe', 'LbSrv1.dll', 'comcli.exe', '1', 'CCalc', '57', 'CCalc', '44'], work)
    finally:
        wine(pfx, [regsvr, '/s', '/u', 'LbSrv1.dll'], work)
    ok = compare(f"dbg {target}", out, 'dbg.txt')
    cli = open(os.path.join(work, 'cli.txt'), encoding='utf-8', errors='replace').read().replace('\r', '')
    return compare(f"dbg {target}: the client", cli, 'comcli.txt') and ok


class Screen:
    """a screen of Xvfb of our own (the windows of a control or a page need one; Wine without it makes none)"""
    def __enter__(self):
        self.proc, self.display = None, None
        if not shutil.which('Xvfb'):
            return self
        for n in range(140, 200):
            if not os.path.exists(f'/tmp/.X11-unix/X{n}') and not os.path.exists(f'/tmp/.X{n}-lock'):
                self.display = f':{n}'
                break
        if self.display:
            self.proc = subprocess.Popen(['Xvfb', self.display, '-screen', '0', '1024x768x24', '-nolisten', 'tcp'],
                                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            import time
            time.sleep(1.5)
        return self

    def __exit__(self, *a):
        if self.proc:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=10)
            except subprocess.TimeoutExpired:
                self.proc.kill()


def t_pp(target):
    """property pages and windowless controls (Phase 21, open items): ocx2/LbCtl2.vbp (UCPage with its page PPCap
    and StandardFont and a Font property, UCWl with Windowless = True) made as LbCtl2.ocx, registered, and ppcli.c
    (a designer's and a windowless container's calls) -> expected/ppcli.txt, what ppcli.c wrote in the VM with VB6's
    LbCtl2.ocx (oracle DEV-21/axocx2; its 8,25 of a Greek Windows written 8.25)"""
    if not shutil.which('wine'):
        print(f"skip pp {target}: no wine")
        return True
    try:
        cc = driver.mingw_cc(target)
    except SystemExit:
        print(f"skip pp {target}: no mingw-w64")
        return True
    work = os.path.join(HERE, 'work', 'pp-' + target)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(os.path.join(HERE, 'ocx2'), work)
    ocx = os.path.join(work, 'LbCtl2.ocx')
    r = subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py'), '--target', target,
                        os.path.join(work, 'LbCtl2.vbp'), '-o', ocx], capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(ocx):
        print(f"FAIL pp {target}: the controls were not made\n{r.stdout}{r.stderr}")
        return False
    cli = os.path.join(work, 'ppcli.exe')
    r = subprocess.run([cc, '-O1', '-w', '-o', cli, os.path.join(HERE, 'ppcli.c'), '-lole32', '-loleaut32', '-luuid',
                        '-lgdi32', '-luser32', '-ladvapi32'], capture_output=True, text=True)
    if r.returncode != 0:
        print(f"FAIL pp {target}: ppcli.c\n{r.stderr}")
        return False
    pfx = wine_prefix()
    sysdir = 'syswow64' if target == 'win32' else 'system32'
    regsvr = os.path.join(pfx, 'drive_c', 'windows', sysdir, 'regsvr32.exe')
    wine(pfx, [regsvr, '/s', 'LbCtl2.ocx'], work)
    with Screen() as scr:
        rc, out = wine(pfx, [cli], work, display=scr.display)
    ok = compare(f"pp {target}", out.replace('8,25', '8.25'), 'ppcli.txt')
    wine(pfx, [regsvr, '/s', '/u', 'LbCtl2.ocx'], work)
    return ok


def t_axhost(target):
    """our .ocx in a form of LinBASIC (Phase 21, open items): ocx/LbCtl1.vbp made as LbCtl1.ocx and registered; then
    axhost/OcxCli.vbp, VB6's client of DEV-21/axocx/cli (its Form1.frm as it is), made as a program of Windows that has
    only the .ocx (no source of the control: the control of COM, the vb_ax host of the forms) -> expected/axhost.txt,
    VB6's out.txt of that client with VB6's LbCtl1.ocx"""
    if not shutil.which('wine'):
        print(f"skip axhost {target}: no wine")
        return True
    work = os.path.join(HERE, 'work', 'axhost-' + target)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(os.path.join(HERE, 'ocx'), os.path.join(work, 'ctl'))
    ocx = os.path.join(work, 'ctl', 'LbCtl1.ocx')
    r = subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py'), '--target', target,
                        os.path.join(work, 'ctl', 'LbCtl1.vbp'), '-o', ocx], capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(ocx):
        print(f"FAIL axhost {target}: the control was not made\n{r.stdout}{r.stderr}")
        return False
    cli = os.path.join(work, 'cli')
    shutil.copytree(os.path.join(HERE, 'axhost'), cli)
    shutil.copy(ocx, cli)                       # (the type library of Object=: the .ocx in the project's folder)
    data = open(ocx, 'rb').read()
    lib = typelib.TypeLib(typelib.extract_typelib_resource(data, 1))
    vbp = os.path.join(cli, 'OcxCli.vbp')
    txt = open(vbp, encoding='cp1252').read()
    import re
    txt = re.sub(r'Object=\{[^}]*\}', 'Object=' + lib.guid, txt)
    open(vbp, 'w', encoding='cp1252').write(txt)
    exe = os.path.join(cli, 'OcxCli.exe')
    with tempfile.TemporaryDirectory() as td:   # (no component of the IDE's registry: the control is COM's here)
        env = dict(os.environ, LBVC_REGISTRY=os.path.join(td, 'components.json'))
        r = subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py'), '--target', target,
                            vbp, '-o', exe], capture_output=True, text=True, env=env)
    if r.returncode != 0 or not os.path.exists(exe):
        print(f"FAIL axhost {target}: the client was not made\n{r.stdout}{r.stderr}")
        return False
    if b'usercontrol_readproperties' in open(exe, 'rb').read():
        print(f"FAIL axhost {target}: the control was compiled into the client (not the control of COM)")
        return False
    pfx = wine_prefix()
    sysdir = 'syswow64' if target == 'win32' else 'system32'
    regsvr = os.path.join(pfx, 'drive_c', 'windows', sysdir, 'regsvr32.exe')
    wine(pfx, [regsvr, '/s', 'LbCtl1.ocx'], os.path.join(work, 'ctl'))
    out_txt = os.path.join(cli, 'out.txt')
    with Screen() as scr:
        try:
            wine(pfx, [exe], cli, timeout=60, display=scr.display)
        except subprocess.TimeoutExpired:
            print(f"    (axhost {target}: the client did not end)")
    wine(pfx, [regsvr, '/s', '/u', 'LbCtl1.ocx'], os.path.join(work, 'ctl'))
    got = open(out_txt, encoding='cp1252', errors='replace').read().replace('\r', '') if os.path.exists(out_txt) else ''
    return compare(f"axhost {target}", got, 'axhost.txt')


def t_tcc(target):
    """the servers made by tcc (the IDE of Windows; LBVC_WIN_CC=tcc, runtime/<target>/dll of build-dll-win.sh): the
    ActiveX DLL with its clients (comcli.c, VBScript), the .ocx with ocxcli.c and ppcli.c, as made by mingw-w64"""
    from lbvc.driver import windows_tcc, find_runtime
    try:
        windows_tcc(find_runtime(), target)
    except SystemExit:
        print(f"skip tcc {target}: no tcc")
        return True
    if not os.path.exists(os.path.join(find_runtime(), target, 'dll', 'lbsrv.o')):
        print(f"skip tcc {target}: no runtime/{target}/dll (build-dll-win.sh {target})")
        return True
    old = os.environ.get('LBVC_WIN_CC')
    os.environ['LBVC_WIN_CC'] = 'tcc'
    print(f"  (tcc {target})")
    try:
        return t_wine(target) & t_ocx(target) & t_pp(target) & t_exe(target) & t_frm(target)
    finally:
        if old is None:
            os.environ.pop('LBVC_WIN_CC', None)
        else:
            os.environ['LBVC_WIN_CC'] = old


def t_exe(target):
    """an ActiveX EXE (21.6): exe/LbExe1.vbp made as LbExe1.exe, /regserver, and execli.c (what ExeCli.exe of VB6 does
    out of process, by IDispatch through COM's marshaling) -> expected/execli.txt (VB6's out.txt)"""
    if not shutil.which('wine'):
        print(f"skip exe {target}: no wine")
        return True
    try:
        cc = driver.mingw_cc(target)
    except SystemExit:
        print(f"skip exe {target}: no mingw-w64")
        return True
    work = os.path.join(HERE, 'work', 'exe-' + target)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(os.path.join(HERE, 'exe'), work)
    exe = os.path.join(work, 'LbExe1.exe')
    r = subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py'), '--target', target,
                        os.path.join(work, 'LbExe1.vbp'), '-o', exe], capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(exe):
        print(f"FAIL exe {target}: the server was not made\n{r.stdout}{r.stderr}")
        return False
    cli = os.path.join(work, 'execli.exe')
    r = subprocess.run([cc, '-O1', '-w', '-o', cli, os.path.join(HERE, 'execli.c'), '-lole32', '-loleaut32', '-luuid'],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print(f"FAIL exe {target}: execli.c\n{r.stderr}")
        return False
    pfx = wine_prefix()
    wine(pfx, ['LbExe1.exe', '/regserver'], work)
    rc, out = wine(pfx, [cli, 'out.txt'], work, timeout=180)
    got = open(os.path.join(work, 'out.txt'), encoding='utf-8', errors='replace').read() \
        if os.path.exists(os.path.join(work, 'out.txt')) else out
    ok = compare(f"exe {target}", got.replace('\r', ''), 'execli.txt')
    wine(pfx, ['LbExe1.exe', '/unregserver'], work)
    return ok


def t_frm(target):
    """forms in an ActiveX DLL (21.6): frmsrv/LbFrm1.vbp, its form shown modally and closed by its Timer, a modeless
    one refused in cscript (error 406, App.NonModalAllowed False) -> expected/frm-vbs.txt (VB6's vbs.txt, DEV-21/frmsrv)"""
    if not shutil.which('wine'):
        print(f"skip frm {target}: no wine")
        return True
    work = os.path.join(HERE, 'work', 'frm-' + target)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(os.path.join(HERE, 'frmsrv'), work)
    shutil.copy(os.path.join(HERE, 'frm.vbs'), work)
    dll = os.path.join(work, 'LbFrm1.dll')
    r = subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py'), '--target', target,
                        os.path.join(work, 'LbFrm1.vbp'), '-o', dll], capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(dll):
        print(f"FAIL frm {target}: the server was not made\n{r.stdout}{r.stderr}")
        return False
    pfx = wine_prefix()
    sysdir = 'syswow64' if target == 'win32' else 'system32'
    regsvr = os.path.join(pfx, 'drive_c', 'windows', sysdir, 'regsvr32.exe')
    wine(pfx, [regsvr, '/s', 'LbFrm1.dll'], work)
    if target == 'win32':                       # VBScript (Wine's 64-bit cscript writes nothing: frmcli.c instead)
        cs = os.path.join(pfx, 'drive_c', 'windows', sysdir, 'cscript.exe')
        rc, out = wine(pfx, [cs, '//nologo', 'frm.vbs'], work, timeout=180)
    else:
        cli = os.path.join(work, 'frmcli.exe')
        r = subprocess.run([driver.mingw_cc(target), '-O1', '-w', '-o', cli, os.path.join(HERE, 'frmcli.c'), '-lole32',
                            '-loleaut32', '-luuid'], capture_output=True, text=True)
        if r.returncode != 0:
            print(f"FAIL frm {target}: frmcli.c\n{r.stderr}")
            return False
        rc, out = wine(pfx, [cli], work, timeout=180)
    ok = compare(f"frm {target}", out, 'frm-vbs.txt')
    wine(pfx, [regsvr, '/s', '/u', 'LbFrm1.dll'], work)
    return ok


def main(argv):
    if argv[:1] == ['--dump']:
        sys.stdout.write(dump(open(argv[1], 'rb').read()))
        return 0
    what = argv or ['tlb', 'compat', 'win32', 'win64']
    ok = True
    with tempfile.TemporaryDirectory() as td:
        if 'tlb' in what:
            ok &= t_tlb(td)
        if 'compat' in what:
            ok &= t_compat(td)
    for t in ('win32', 'win64'):
        if t in what:
            ok &= t_wine(t)
        if t in what or 'dbg-' + t in what:
            ok &= t_dbg(t)
        if t in what or 'ocx-' + t in what:
            ok &= t_ocx(t)
        if t in what or 'pp-' + t in what:
            ok &= t_pp(t)
        if t in what or 'axhost-' + t in what:
            ok &= t_axhost(t)
        if t in what or 'tcc-' + t in what:
            ok &= t_tcc(t)
        if t in what or 'exe-' + t in what:
            ok &= t_exe(t)
        if t in what or 'frm-' + t in what:
            ok &= t_frm(t)
    for k, v in KNOWN.items():
        print(f"    KNOWN {k}: {v}")
    print('comsrv: ' + ('all passed' if ok else 'FAILED'))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
