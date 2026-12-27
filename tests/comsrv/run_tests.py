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
#   - Remote Server Files (Phase 65, rsf): the .VBR and .TLB of VB6 (VB-TESTS/DEV-65) byte for byte (no Wine);
#   - the Client Registration utility (Phase 65, clireg): CLIREG32's registry, state by state (no Wine);
#   - the Remote Automation Connection Manager (Phase 65, racmgr): RACMGR32's registry, step by step (no Wine);
#   - the packages of a client of a remote server (Phase 65, rsfpkg: mingw-w64, no Wine);
#   - Remote Automation on Linux (Phase 65 part 2, ra): the runtime's client against VB6's Automation Manager's answers
#     (rafake.py) and against our Automation Manager (lbautmgr), the errors of VB6's client (no Wine);
#   - DCOM on Linux (Phase 65 part 2, dcom): the runtime's client against Windows' answers (dcomfake.c) (no Wine);
#   python3 tests/comsrv/run_tests.py [tlb] [vt] [compat] [rsf] [clireg] [racmgr] [rsfpkg] [ra] [dcom] [win32] [win64]     (LBVC_COMSRV_PREFIX: the Wine prefix)
#   python3 tests/comsrv/run_tests.py --dump <dll or tlb>                 (the dump the expected files hold)
#   python3 tests/comsrv/run_tests.py --vtdump <dll or tlb>               (the dump of expected/vt-*.txt)
#   - the vtable of a class's default interface (vtable phase, vt): vt/* (our sources) against the dumps of the type
#     libraries VB6 made of them (VB-TESTS/DEV-VT) and the places of the runtime's vtables in the C of the server;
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


def _vt_type(t):
    """a type with its pointers (VARIANT and VARIANT * apart)"""
    if t is None:
        return 'None'
    if t.vt == 26:
        return _vt_type(t.inner) + '*'
    if t.vt == 27:
        return 'SA(' + _vt_type(t.inner) + ')'
    return t.vb() if not str(t.vb()).startswith('{') else '?'


def vt_dump(data):
    """the type library as the vtable tests compare it: every type and member with its place in the vtable, DISPID,
    flags, parameters with their pointers; no GUIDs; the interfaces of a coclass: the default one first, then the
    others sorted (VB6's order of several Implements is a known difference: README)"""
    if data[:2] == b'MZ':
        data = typelib.extract_typelib_resource(data, 1)
    lib = typelib.TypeLib(data)
    out = [f"lib {lib.name} syskind={lib.syskind} doc={lib.helpstring!r}"]
    for t in lib.types:
        impl = [(n if not n.startswith('{') else '?', f) for n, f in (t.impl or [])]
        impl = [n.split(':')[0] if ':' in n else n for n, _ in impl[:1]] + sorted(
            (n.split(':')[0] if ':' in n else n) for n, _ in impl[1:])
        out.append(f"== {t.name} kind={t.kind} flags={t.flags:#x} impl={impl}")
        for m in t.members:
            if m.kind in ('var', 'const'):
                out.append(f"   {m.name} {m.kind} memid={m.memid & 0xFFFFFFFF:#x} type={_vt_type(m.type)} "
                           f"value={m.value!r}")
                continue
            ps = ' '.join(f"[{p.name if p.named else '-'}:{_vt_type(p.type)}:{p.flags:#x}:{p.default!r}]"
                          for p in (m.params or []))
            out.append(f"   {m.vtoffset if m.vtoffset is not None else -1:#06x} {m.invkind} {m.name} "
                       f"memid={m.memid & 0xFFFFFFFF:#x} flags={m.flags:#x} nopt={m.nopt} ret={_vt_type(m.type)} {ps}")
    return '\n'.join(out) + '\n'


VT_PROJECTS = (('vta', 'VtA.vbp'), ('vtb', 'VtB.vbp'), ('vtc', 'VtC.vbp'), ('vtd', 'VtD.vbp'), ('vte', 'VtE.vbp'),
               ('vtf', 'VtF.vbp'), ('vtx', 'VtX.vbp'))


def t_vt(td):
    """the vtable of a class's default interface (vtable phase, oracle VB-TESTS/DEV-VT: our sources vt/*, built by VB6;
    expected/vt-*.txt the dump of VB6's type libraries): after IDispatch's the Public variables (Get, Let / a hidden
    place / Set), 3 places per Implements, the Public procedures in the order of the source; the DISPIDs, the names'
    spelling, the VARIANT * of a Variant variable's Let / Set. And the vtable the runtime builds (cgen own_vtable,
    the C of the server) has each member at the place of VB6's type library. (vt/cli, vt/clic: VB6 clients early
    bound to VtA / VtB and to VtC's controls; expected/vt-client*-vb6.txt their output with VB6's servers - the same,
    line for line, with LinBASIC's on Windows 7 32 and 64-bit; not run here)"""
    import re
    ok = True
    for d, vbp in VT_PROJECTS:
        m, csrc = model(os.path.join(HERE, 'vt', d, vbp))
        p = os.path.join(td, 'vt.tlb')
        comsrv.write_tlb(m, p)
        exp_file = f'vt-{d}.txt'
        got = vt_dump(open(p, 'rb').read())
        ok &= compare(f"vt tlb {d}", got, exp_file)
        # the runtime's vtables: CVT_<class>_own[place] = CVF_<class>_own_<member index>, at VB6's offset / 4
        exp = open(os.path.join(HERE, 'expected', exp_file), encoding='utf-8').read()
        places, cur = {}, None
        for ln in exp.splitlines():
            mm = re.match(r'== _([A-Za-z]\w*) kind=dispatch', ln)        # (not the events' __Class)
            if mm:
                cur = mm.group(1).lower()
                places[cur] = []
                continue
            if ln.startswith('== '):
                cur = None
            elif cur is not None:
                places[cur].append(int(ln.split()[0], 16) // 4)
        bad = []
        for cls, want in places.items():
            mt = re.search(r'static void \*const CVT_' + re.escape(cls) + r'_own\[\] = \{ ([^}]*) \};', csrc)
            if not mt:
                if want:
                    bad.append(f"{cls}: no vtable in the C")
                continue
            tbl = [x.strip() for x in mt.group(1).split(',')]
            for i, pl in enumerate(want):
                name = f"(void *)CVF_{cls}_own_{i}"
                if pl >= len(tbl) or tbl[pl] != name:
                    bad.append(f"{cls}: member {i} not at place {pl}")
                    break
        print(('PASS' if not bad else 'FAIL') + f" vt vtables {d} ({len(places)} interfaces)" +
              ''.join('\n    ' + b for b in bad[:10]))
        ok &= not bad
    return ok


RSF65 = (('rasrv', 'RaSrv65.vbp', 'RaSrv65.exe'), ('radll', 'RaDll65.vbp', 'RaDll65.dll'),
         ('tlbord', 'TlbOrd65.vbp', 'TlbOrd65.dll'), ('tlbord2', 'TlbOrd65.vbp', 'TlbOrd65.dll'),
         ('raocx', 'RaOcx65.vbp', 'RaOcx65.ocx'))
# the earlier event interface of tlbord2's CAlpha: VB6 keeps it in the registration data of its .dll (comsrv.vb6_reg_iids),
# not in the type library the test has
RSF65_OLD_EVT = {('tlbord2', 'calpha'): ['{FD7D1FA3-91A9-4573-85A2-577DA3689F99}']}


def t_rsf(td):
    """Phase 65 - Remote Server Files: the .VBR and .TLB VB6's Make wrote (VB-TESTS/DEV-65: RaSrv65 ActiveX EXE,
    RaDll65 DLL, TlbOrd65 DLL with help file, Enums, a Type, Implements, GlobalMultiUse, a private class, and its
    Binary Compatibility build with an added member, RaOcx65 control) against the ones lbvc writes of the same projects
    with VB6's GUIDs (Binary Compatibility against VB6's type library): byte for byte"""
    ok = True
    for name, vbp, exe in RSF65:
        vb_tlb = bytes.fromhex(open(os.path.join(HERE, 'expected', f'rsf65-{name}.tlb.hex')).read().replace('\n', ''))
        vb_vbr = open(os.path.join(HERE, 'expected', f'rsf65-{name}.VBR'), 'rb').read()
        old = typelib.TypeLib(vb_tlb)
        old.binary = None
        guids = {t.name.lower(): t.guid for t in old.types}
        csrc, _ = driver.compile_project([os.path.join(HERE, 'rsf65', name, vbp)], 'cp1252', com_syskind=1)
        m = comsrv.build(csrc.comp, csrc.project, 1, (comsrv.COMPAT_BINARY, (old.guid, tuple(old.version)), guids, old))
        for cm in m.classes:
            for g in RSF65_OLD_EVT.get((name, cm.name.lower()), []):
                if g not in cm.old_evt_iids:
                    cm.old_evt_iids.insert(0, g)
        out = os.path.join(td, f'rsf-{name}', exe)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        files = comsrv.remote_server_files(m, csrc.project, out)
        base = os.path.splitext(exe)[0]
        want = [os.path.join(os.path.dirname(out), base + '.VBR'), os.path.join(os.path.dirname(out), base + '.TLB')]
        bad = []
        if files != want:
            bad.append(f'files {files}')
        else:
            if open(want[1], 'rb').read() != vb_tlb:
                bad.append('the .TLB differs from VB6\'s')
            got = open(want[0], 'rb').read()
            if got != vb_vbr:
                import difflib
                bad.append('the .VBR differs from VB6\'s:\n' + '\n'.join(list(difflib.unified_diff(
                    vb_vbr.decode('cp1252').splitlines(), got.decode('cp1252').splitlines(), 'VB6', 'LinBASIC',
                    lineterm=''))[:12]))
        print(('PASS' if not bad else 'FAIL') + f' rsf {name}' + ''.join('\n    ' + b for b in bad))
        ok &= not bad
    # no Remote Server Files: nothing written
    csrc, _ = driver.compile_project([os.path.join(HERE, 'lbsrv1', 'LbSrv1.vbp')], 'cp1252', com_syskind=1)
    m = comsrv.build(csrc.comp, csrc.project, 1)
    out = os.path.join(td, 'rsf-none', 'LbSrv1.dll')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    r = comsrv.remote_server_files(m, csrc.project, out)
    good = r == [] and not os.listdir(os.path.dirname(out))
    print(('PASS' if good else 'FAIL') + ' rsf off (ServerSupportFiles=0: no .VBR / .TLB)')
    ok &= good
    # a win64 build: the same win32 files (VB6's), its own library stays win64
    csrc, _ = driver.compile_project([os.path.join(HERE, 'rsf65', 'rasrv', 'RaSrv65.vbp')], 'cp1252', com_syskind=3)
    vb_tlb = bytes.fromhex(open(os.path.join(HERE, 'expected', 'rsf65-rasrv.tlb.hex')).read().replace('\n', ''))
    old = typelib.TypeLib(vb_tlb)
    old.binary = None
    m = comsrv.build(csrc.comp, csrc.project, 3, (comsrv.COMPAT_BINARY, (old.guid, tuple(old.version)),
                                                  {t.name.lower(): t.guid for t in old.types}, old))
    out = os.path.join(td, 'rsf-w64', 'RaSrv65.exe')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    comsrv.remote_server_files(m, csrc.project, out)
    good = open(os.path.join(td, 'rsf-w64', 'RaSrv65.TLB'), 'rb').read() == vb_tlb and m.lib.syskind == 3 and \
        open(os.path.join(td, 'rsf-w64', 'RaSrv65.VBR'), 'rb').read() == \
        open(os.path.join(HERE, 'expected', 'rsf65-rasrv.VBR'), 'rb').read()
    print(('PASS' if good else 'FAIL') + ' rsf win64 (the win32 .TLB and .VBR of VB6)')
    ok &= good
    return ok


def t_rsfpkg(td):
    """Phase 65 - the Package and Deployment Wizard with a remote server: a client (RaCli65, a Standard EXE for
    win32) and the RaSrv65.VBR added: the package has the .VBR, its .TLB and a register.cmd / unregister.cmd that do
    what VB6's setup does with CLIREG32 /s /p /a /nologo /t X.TLB X.VBR (the settings of the Remote Servers page in
    the .lbpkg); the lines of reg.exe as clireg.cmd_lines makes them (their effect on Windows: the Windows checks)"""
    import shutil as _sh
    if not shutil.which('i686-w64-mingw32-gcc'):
        print('skip rsfpkg: no mingw-w64')
        return True
    from lbvc import package as P
    sys.path.insert(0, os.path.join(HERE, '..', '..', 'ide'))
    from lbstudio import clireg
    d = os.path.join(td, 'pkg')
    _sh.copytree(os.path.join(HERE, 'rsf65', 'racli'), d)
    open(os.path.join(d, 'RaSrv65.VBR'), 'wb').write(open(os.path.join(HERE, 'expected', 'rsf65-rasrv.VBR'), 'rb').read())
    open(os.path.join(d, 'RaSrv65.TLB'), 'wb').write(
        bytes.fromhex(open(os.path.join(HERE, 'expected', 'rsf65-rasrv.tlb.hex')).read().replace('\n', '')))
    vbp = os.path.join(d, 'RaCli65.vbp')
    s = P.Settings.load(vbp)
    s.put(P.DEFAULT_SCRIPT, {'Target': 'win32', 'Format': 'folder', 'PackageFolder': 'Package',
                             'added': ['RaSrv65.VBR'], 'removed': [],
                             'remote': {'rasrv65.vbr': ('RaSrv65.VBR', 'SRV65', 'RA', 'ncacn_ip_tcp', 1)}})
    s.save()
    bad = []
    try:
        rep = P.run(vbp, 'win32', recompile='yes', log=lambda *a: None)
    except SystemExit as e:
        print(f'FAIL rsfpkg: {e}')
        return False
    app = os.path.join(d, 'Package', 'RaCli65-win32')
    for n in ('RaCli65.exe', 'RaSrv65.VBR', 'RaSrv65.TLB', 'register.cmd', 'unregister.cmd'):
        if not os.path.exists(os.path.join(app, n)):
            bad.append('missing ' + n)
    if not bad:
        reg = open(os.path.join(app, 'register.cmd'), 'rb').read().decode('cp1252')
        want = clireg.cmd_lines(os.path.join(d, 'RaSrv65.VBR'), os.path.join(d, 'RaSrv65.TLB'), 'RA', 'SRV65',
                                'ncacn_ip_tcp', 1, 1)
        if not all(l in reg for l in want):
            bad.append('register.cmd: not the lines of clireg')
        for l in ('set SRV1=SRV65', 'set R32=', 'if defined ProgramFiles(x86) set R32=/reg:32',
                  'reg add "HKCR\\CLSID\\{8FADDAFE-D48D-4B36-89A0-C5E5984A9892}\\InprocServer32" /ve /d '
                  '"%SystemRoot%\\system32\\autprx32.dll" /f %R32% >nul',
                  'reg add "HKCR\\TypeLib\\{C4A60808-4262-4100-8C28-7B48434A7DBA}\\1.0\\0\\win32" /ve /d '
                  '"%~dp0RaSrv65.TLB" /f %R32% >nul'):
            if l not in reg:
                bad.append('register.cmd lacks: ' + l)
        un = open(os.path.join(app, 'unregister.cmd'), 'rb').read().decode('cp1252')
        if 'reg delete "HKCR\\RaSrv65.CCalc65" /f %R32% >nul 2>&1' not in un or \
                'reg delete "HKCR\\TypeLib\\{C4A60808-4262-4100-8C28-7B48434A7DBA}\\1.0" /f %R32% >nul 2>&1' not in un:
            bad.append('unregister.cmd')
        if 'Remote1=RaSrv65.VBR|SRV65|RA|ncacn_ip_tcp|1' not in open(os.path.join(d, 'RaCli65.lbpkg')).read():
            bad.append('the settings: no Remote1')
    print(('PASS' if not bad else 'FAIL') + ' rsfpkg (a client package with RaSrv65.VBR: .TLB, register.cmd)' +
          ''.join('\n    ' + b for b in bad))
    return not bad


CLIREG_ROOTS = (['HKEY_CLASSES_ROOT\\' + p for p in ('RaSrv65.CCalc65', 'RaSrv65.CItem65', 'RaSrv65.CDeny65', 'RaDll65.CDll65')] +
                [f'HKEY_CLASSES_ROOT\\{k}\\{c}' for c in ('{8FADDAFE-D48D-4B36-89A0-C5E5984A9892}',
                                                          '{49A98C75-749A-46FB-903E-99FDF8274F47}',
                                                          '{F60D794D-0DCD-4678-8BAB-9497C82F14BE}')
                 for k in ('CLSID', 'AppID')] +
                ['HKEY_CLASSES_ROOT\\Interface\\' + i for i in ('{0B5F5B53-E74E-452B-8F8E-E18063423535}',
                                                                '{F5018730-C679-4FE4-8BB5-5D308C37FDAF}',
                                                                '{0DC367A7-5725-401E-BC09-94784BECAC80}',
                                                                '{A815EE67-39F7-4BBB-B1D4-3AC304F8BA52}')] +
                ['HKEY_CLASSES_ROOT\\TypeLib\\{C4A60808-4262-4100-8C28-7B48434A7DBA}'])
CLIREG_TLB = 'C:\\p65\\rasrv\\out\\RaSrv65.TLB'      # (where the oracle's -t file was: the value of TypeLib\...\win32)


def _regquery(path):
    """{(key lower, value name lower): value} of a "reg query /s" output (VB-TESTS/DEV-65/reg, regsnap.cmd)"""
    out, cur = {}, None
    for ln in open(path, encoding='cp1252', errors='replace').read().splitlines():
        if ln.startswith('HKEY_'):
            cur = ln.strip()
            out[(cur.lower(), None)] = None             # (the key itself)
        elif cur and ln.startswith('    ') and '    REG_' in ln:
            name, _, rest = ln.strip().partition('    REG_')
            typ, _, val = rest.partition('    ')
            name = '' if name == '(Default)' else name
            out[(cur.lower(), name.lower())] = int(val, 16) if typ.startswith('DWORD') else val
    return out


def _in_roots(key):
    return any(key == r.lower() or key.startswith(r.lower() + '\\') for r in CLIREG_ROOTS)


def _store_dump(reg):
    out = {}
    for low, (spell, vals) in reg.keys.items():
        if not _in_roots(low):
            continue
        out[(low, None)] = None
        for vl, (n, v) in vals.items():
            out[(low, vl)] = v
    return out


def t_clireg(td):
    """Phase 65 - the Client Registration utility (ide/lbstudio/clireg.py) against CLIREG32's registry: the oracle
    sequence of VB-TESTS/DEV-65/reg (Remote Automation -s -p -a, -u, DCOM -d, -u, -t, -u -t; a computer where the
    server is registered: Remote Automation, -u), each state compared with VB6's snapshot of the same keys"""
    sys.path.insert(0, os.path.join(HERE, '..', '..', 'ide'))
    from lbstudio import clireg, regstore
    E = os.path.join(HERE, 'expected', 'clireg65')
    vbr = os.path.join(td, 'RaSrv65.VBR')
    open(vbr, 'wb').write(open(os.path.join(HERE, 'expected', 'rsf65-rasrv.VBR'), 'rb').read())
    tlb = os.path.join(td, 'RaSrv65.TLB')
    open(tlb, 'wb').write(bytes.fromhex(open(os.path.join(HERE, 'expected', 'rsf65-rasrv.tlb.hex')).read().replace('\n', '')))

    def start(snapshot):
        reg = regstore.FileRegistry(os.path.join(td, 'reg-' + snapshot + '.reg'))
        reg.keys = {}
        for (k, n), v in _regquery(os.path.join(E, snapshot + '.txt')).items():
            if not _in_roots(k):
                continue
            spell = k                           # (the spelling does not matter: compared without case)
            if n is None:
                reg._key(spell, create=True)
            else:
                reg.set(spell, n, v)
        return reg

    def check(reg, snapshot, label):
        want = {kv: v for kv, v in _regquery(os.path.join(E, snapshot + '.txt')).items() if _in_roots(kv[0])}
        got = _store_dump(reg)
        got = {kv: (CLIREG_TLB if v == tlb else v) for kv, v in got.items()}
        # (a key the oracle's "reg query" shows only through its values; parents the file makes)
        got = {kv: v for kv, v in got.items() if kv[1] is not None or kv in want or
               any(w[0] == kv[0] for w in want)}
        bad = [f"+ {k} {n}={v!r}" for (k, n), v in sorted(got.items(), key=str) if (k, n) not in want] + \
              [f"- {k} {n}={v!r}" for (k, n), v in sorted(want.items(), key=str) if (k, n) not in got] + \
              [f"! {k} {n}: {got[(k, n)]!r} / VB6 {v!r}" for (k, n), v in sorted(want.items(), key=str)
               if (k, n) in got and got[(k, n)] != v]
        print(('PASS' if not bad else 'FAIL') + f' clireg {label}' + ''.join('\n    ' + b for b in bad[:12]))
        return not bad
    ok = True
    reg = start('01-unregistered')
    steps = (('02-clireg-ra', ['-s', 'SRV65', '-p', 'ncacn_ip_tcp', '-a', '1', '-q', '-nologo'], 'RA -s -p -a'),
             ('03-clireg-ra-u', ['-u', '-q', '-nologo'], 'RA -u'),
             ('04-clireg-dcom', ['-d', '-s', 'SRV65', '-q', '-nologo'], 'DCOM -d -s'),
             ('05-clireg-dcom-u', ['-u', '-q', '-nologo'], 'DCOM -u'),
             ('06-clireg-ra-t', ['-s', 'SRV65', '-p', 'ncacn_ip_tcp', '-a', '1', '-q', '-nologo', '-t', tlb], 'RA -t'),
             ('07-clireg-ra-t-u', ['-u', '-q', '-nologo', '-t', tlb], '-u -t'))
    for snap, args, label in steps:
        code = clireg.main([vbr] + args, reg=reg)
        ok &= check(reg, snap, label) and code == 0
    reg = start('10-regserver')
    code = clireg.main([vbr, '-s', 'SRV65', '-p', 'ncacn_ip_tcp', '-a', '2', '-q', '-nologo'], reg=reg)
    ok &= check(reg, '11-regserver-then-ra', 'RA over a registered server (_LocalServer32)') and code == 0
    code = clireg.main([vbr, '-u', '-q', '-nologo'], reg=reg)
    ok &= check(reg, '12-then-u', 'its -u') and code == 0
    # the errors: exit codes and CLIREG.LOG (-l) as CLIREG32's (oracle job of 10:39)
    cwd = os.getcwd()
    os.chdir(td)
    bad = []
    try:
        open('bad.VBR', 'w').write('NOT A VBR\r\n')
        for args, code, what in ((['-s', 'X', '-p', 'ncacn_ip_tcp', '-a', '7'], 1, clireg.E_AUTH),
                                 (['-s', 'X'], 1, clireg.E_PROTOCOL), (['-p', 'ncacn_ip_tcp'], 1, clireg.E_ADDRESS),
                                 (['-x'], 1, clireg.E_UNKNOWN), (['-sX'], 1, clireg.E_SWITCH % 's')):
            r = clireg.main([vbr] + args + ['-q', '-nologo', '-l'], reg=start('01-unregistered'))
            log = open('CLIREG.LOG', encoding='cp1252').read().strip() if os.path.exists('CLIREG.LOG') else None
            if r != code or log != what:
                bad.append(f"{args}: {r} {log!r}")
            if os.path.exists('CLIREG.LOG'):
                os.remove('CLIREG.LOG')
        for argv, code, what in ((['-s', 'X', '-p', 'ncacn_ip_tcp'], 0, clireg.E_NO_VBR),
                                 (['nosuch.VBR', '-s', 'X', '-p', 'ncacn_ip_tcp'], 0, clireg.E_OPEN),
                                 (['bad.VBR', '-s', 'X', '-p', 'ncacn_ip_tcp'], 0, clireg.E_NOT_VBR),
                                 (['bad.VBR', vbr], 1, clireg.E_TOO_MANY)):
            r = clireg.main(argv + ['-q', '-nologo', '-l'], reg=start('01-unregistered'))
            log = open('CLIREG.LOG', encoding='cp1252').read().strip() if os.path.exists('CLIREG.LOG') else None
            if r != code or log != what:
                bad.append(f"{argv}: {r} {log!r}")
            if os.path.exists('CLIREG.LOG'):
                os.remove('CLIREG.LOG')
        r = clireg.main([vbr, '/s', 'SRV66', '/p', 'ncacn_np', '/a', '2', '/q', '/nologo'], reg=start('01-unregistered'))
        if r != 0 or os.path.exists('CLIREG.LOG'):
            bad.append('/ switches')
    finally:
        os.chdir(cwd)
    print(('PASS' if not bad else 'FAIL') + ' clireg errors (exit codes, CLIREG.LOG)' + ''.join('\n    ' + b for b in bad))
    return ok and not bad


def t_racmgr(td):
    """Phase 65 - the Remote Automation Connection Manager (ide/lbstudio/racmgr.py, its model) against RACMGR32's
    registry: Apply while Local, Register > Remote, Apply with DCOM, Register > Local (VB-TESTS/DEV-65/reg/20..26);
    and its window offscreen"""
    sys.path.insert(0, os.path.join(HERE, '..', '..', 'ide'))
    from lbstudio import racmgr, regstore
    E = os.path.join(HERE, 'expected', 'racmgr65')
    reg = regstore.FileRegistry(os.path.join(td, 'rac.reg'))
    reg.keys = {}
    for (k, n), v in _regquery(os.path.join(E, '20-rac-before.txt')).items():
        if _in_roots(k):
            if n is None:
                reg._key(k, create=True)
            else:
                reg.set(k, n, v)
    m = racmgr.Manager(reg)
    c = '{8FADDAFE-D48D-4B36-89A0-C5E5984A9892}'
    ok = True

    def check(snapshot, label):
        want = {kv: v for kv, v in _regquery(os.path.join(E, snapshot + '.txt')).items() if _in_roots(kv[0])}
        got = _store_dump(reg)
        got = {kv: v for kv, v in got.items() if kv[1] is not None or kv in want or any(w[0] == kv[0] for w in want)}
        bad = [f"+ {k} {n}={v!r}" for (k, n), v in sorted(got.items(), key=str) if (k, n) not in want] + \
              [f"- {k} {n}={v!r}" for (k, n), v in sorted(want.items(), key=str) if (k, n) not in got] + \
              [f"! {k} {n}: {got[(k, n)]!r} / VB6 {v!r}" for (k, n), v in sorted(want.items(), key=str)
               if (k, n) in got and got[(k, n)] != v]
        print(('PASS' if not bad else 'FAIL') + f' racmgr {label}' + ''.join('\n    ' + b for b in bad[:12]))
        return not bad
    ok &= m.state(c) == racmgr.LOCAL
    m.apply(c, 'ra', 'SRV65', 'ncacn_ip_tcp', 2)
    ok &= check('22-rac-apply', 'Apply while Local (kept aside)')
    m.set_remote(c, 'ra')
    ok &= check('23-rac-remote', 'Register > Remote (Remote Automation)') and m.state(c) == racmgr.REMOTE_RA
    s = m.settings(c)
    ok &= (s['address'], s['protocol'], s['auth']) == ('SRV65', 'ncacn_ip_tcp', '2')
    m.apply(c, 'dcom', 'SRV65', 'ncacn_ip_tcp', 2)
    ok &= check('25-rac-dcom-apply', 'Apply with Distributed COM') and m.state(c) == racmgr.REMOTE_DCOM
    m.set_local(c)
    ok &= check('26-rac-local', 'Register > Local') and m.state(c) == racmgr.LOCAL
    # the window: its list, tabs and menus
    from PyQt6.QtWidgets import QApplication
    app = QApplication.instance() or QApplication([])
    old_env = os.environ.get('LBVC_REGISTRY')
    os.environ['LBVC_REGISTRY'] = os.path.join(td, 'no-components.json')     # (the list: the classes of reg alone)
    w = racmgr.make_window(reg=reg)
    if old_env is None:
        os.environ.pop('LBVC_REGISTRY', None)
    else:
        os.environ['LBVC_REGISTRY'] = old_env
    names = [w.list.item(i).text().lower() for i in range(w.list.count())]
    good = 'rasrv65.ccalc65' in names and w.tabs.count() == 2 and w.tabs.tabText(1) == '&Server Connection' and \
        [w.proto.itemText(i) for i in range(w.proto.count())][:3] == ['(None)', 'TCP/IP', 'SPX'] and \
        w.auth.count() == 8
    w.list.setCurrentRow(names.index('rasrv65.ccalc65'))
    good &= w.state_label.text() == 'Local' and w.addr.currentText() == 'SRV65'
    w.close()
    print(('PASS' if good else 'FAIL') + ' racmgr window (COM Classes, the two tabs, the protocols, the levels)')
    return ok and good


# ---------------------------------------------------------------- Phase 65 part 2: Remote Automation and DCOM on Linux
RA65 = os.path.join(HERE, 'ra65b')
TEST_PW = 'Secret#65'                           # (the account of the tests' own servers, made in a temporary folder)
CL_CALC, CL_DENY = '{8FADDAFE-D48D-4B36-89A0-C5E5984A9892}', '{F60D794D-0DCD-4678-8BAB-9497C82F14BE}'
# the lines our runtime gives otherwise than VB6 (Phase 65 part 3: none left - the RefTyped line (late-bound ByRef
# arguments in native code), Twice v (a ByRef parameter of another type: 13) and Fail3 / Fail5 (Err.Raise keeps what
# Err has) are VB6's now)
RA_KNOWN = {}


def _ra_build(td, src_dir, vbp, name):
    """a client of the tests, built for Linux in td/name"""
    d = os.path.join(td, name)
    shutil.copytree(src_dir, d)
    csrc, _ = driver.compile_project([os.path.join(d, vbp)])
    exe = os.path.join(d, os.path.splitext(vbp)[0])
    driver.build_exe(csrc, exe, driver.find_runtime())
    return d, exe


def _ra_reg(path, entries):
    """the registry file of LinBASIC Studio (regstore's REGEDIT4) with these keys: [(key, value)]"""
    with open(path, 'w') as f:
        f.write('REGEDIT4\n')
        for k, v in entries:
            f.write('\n[%s]\n@="%s"\n' % (k, v.replace('\\', '\\\\')))


def _ra_client_reg(path, progid, clsid, address, level, protseq='ncacn_ip_tcp'):
    _ra_reg(path, [(f'HKEY_CLASSES_ROOT\\{progid}\\CLSID', clsid),
                   (f'HKEY_CLASSES_ROOT\\CLSID\\{clsid}\\InprocServer32', 'C:\\Windows\\system32\\autprx32.dll'),
                   (f'HKEY_CLASSES_ROOT\\CLSID\\{clsid}\\NetworkAddress', address),
                   (f'HKEY_CLASSES_ROOT\\CLSID\\{clsid}\\ProtocolSequence', protseq),
                   (f'HKEY_CLASSES_ROOT\\CLSID\\{clsid}\\AuthenticationLevel', str(level))])


def _wait_file(p, n=100):
    for _ in range(n):
        if os.path.exists(p) and open(p).read().strip():
            return open(p).read().split()
        import time
        time.sleep(0.1)
    return None


def _ra_out(d, tag):
    return open(os.path.join(d, f'out-{tag}.txt'), encoding='cp1253', errors='replace').read().replace('\r', '')


def _ra_compare(label, got, exp, known=()):
    """the lines of VB6's output, but those of the known differences (their first words)"""
    g = [l for l in got.splitlines() if not any(l.startswith(k) or l.startswith('  err ' + k) for k in known)]
    e = [l for l in exp.splitlines() if not any(l.startswith(k) or l.startswith('  err ' + k) for k in known)]
    if g == e:
        print(f'PASS {label}')
        return True
    print(f'FAIL {label}')
    import difflib
    for l in list(difflib.unified_diff(e, g, 'VB6', 'LinBASIC', lineterm=''))[:30]:
        print('   ', l)
    return False


def t_ra(td):
    """Phase 65 part 2 - Remote Automation on Linux (no Wine): the runtime's client (runtime/racli.c) against what
    VB6's Automation Manager answered to VB6's client (rafake.py, ra65b/replay.json: VB-TESTS/DEV-65B ra2); against
    our Automation Manager of Linux (runtime/lbautmgr.c, lbvc --automation-manager) with the server's classes as a
    plug-in, NTLM at the levels Connect, Packet Integrity and Packet Privacy; the errors of VB6's client (DEV-65/w64:
    a class without AllowRemoteActivation, no Automation Manager, a protocol that is not there, an unknown computer)"""
    if not sys.platform.startswith('linux'):
        print('SKIP ra (Linux)')
        return True
    import time
    old_reg = os.environ.get('LBVC_REGISTRY')
    os.environ['LBVC_REGISTRY'] = os.path.join(td, 'components-ra.json')   # (the user's list stays as it is)
    ok = True
    procs = []
    try:
        cdir, cexe = _ra_build(td, os.path.join(RA65, 'racli2'), 'RaCli65b.vbp', 'racli2')
        exp = open(os.path.join(HERE, 'expected', 'ra65b', 'out-ra2.txt'), encoding='cp1253').read().replace('\r', '')
        base_env = dict(os.environ, VBRT_LCID='1032')
        # 1. the replay of VB6's Automation Manager
        pf, log = os.path.join(td, 'ra-port'), os.path.join(td, 'rafake.log')
        p = subprocess.Popen([sys.executable, os.path.join(HERE, 'rafake.py'), pf, os.path.join(RA65, 'replay.json'), log,
                              '--once'])
        procs.append(p)
        port = (_wait_file(pf) or ['0'])[0]
        reg = os.path.join(td, 'ra-cli.reg')
        _ra_client_reg(reg, 'RaSrv65.CCalc65', CL_CALC, f'127.0.0.1[{port}]', 1)
        r = subprocess.run([cexe, 'local', 'x', 'rp'], cwd=cdir, env=dict(base_env, LBVC_REMOTE_REGISTRY=reg),
                           capture_output=True, text=True, timeout=120)
        p.wait(timeout=30)
        ok &= _ra_compare('ra replay: the output of VB6\'s client', _ra_out(cdir, 'rp'), exp)
        # the requests VB6's client sent otherwise: only an array held in a Variant ByRef parameter (Bk's v), which
        # VB6 passes as VT_BYREF | VT_ARRAY of the caller's array, we as VT_BYREF | VT_VARIANT
        diffs = [l for l in open(log).read().splitlines() if l.startswith('call ')]
        bad = [l for l in diffs if 'beyond' in l]
        good = len(diffs) <= 6 and not bad and 'calls 128 of 128' in open(log).read()
        print(('PASS' if good else 'FAIL') + f' ra replay: the requests ({len(diffs)} differ: arrays through a Variant '
              'ByRef parameter)')
        ok &= good
        # 2. our Automation Manager, its plug-in, NTLM
        plug = os.path.join(td, 'plug')
        os.makedirs(plug)
        shutil.copytree(os.path.join(RA65, 'rasrv2'), os.path.join(td, 'rasrv2'))
        rc = driver.main(['--plugin', os.path.join(td, 'rasrv2', 'RaSrv65.vbp'), '-o', os.path.join(plug, 'RaSrv65.so')])
        mgr = driver.build_automgr(os.path.join(td, 'lbautmgr'))
        ok &= rc == 0 and os.path.exists(mgr)
        sreg = os.path.join(td, 'ra-srv.reg')
        _ra_reg(sreg, [(f'HKEY_CLASSES_ROOT\\CLSID\\{CL_CALC}\\ProgID', 'RaSrv65.CCalc65'),
                       (f'HKEY_CLASSES_ROOT\\CLSID\\{CL_CALC}\\AllowRemoteActivation', 'Y'),
                       (f'HKEY_CLASSES_ROOT\\CLSID\\{CL_DENY}\\ProgID', 'RaSrv65.CDeny65')])
        users = os.path.join(td, 'users')
        with open(users, 'w') as f:
            f.write('tester:' + TEST_PW + '\n')
        os.chmod(users, 0o600)
        cred = os.path.join(td, 'cred')
        with open(cred, 'w') as f:
            f.write('user=tester\npass' + 'word=' + TEST_PW + '\ndomain=\n')
        os.chmod(cred, 0o600)
        badcred = os.path.join(td, 'badcred')
        with open(badcred, 'w') as f:
            f.write('user=tester\npass' + 'word=' + TEST_PW[::-1] + '\ndomain=\n')
        os.chmod(badcred, 0o600)
        mpf = os.path.join(td, 'mgr-port')
        m = subprocess.Popen([mgr, '--port-file', mpf, '--path', plug, '--users', users, '--log', os.path.join(td, 'mgr.log'),
                              '--epmap-port', '0'], env=dict(base_env, LBVC_REMOTE_REGISTRY=sreg))
        procs.append(m)
        mport = (_wait_file(mpf) or ['0'])[0]
        for level in (2, 5, 6):
            _ra_client_reg(reg, 'RaSrv65.CCalc65', CL_CALC, f'127.0.0.1[{mport}]', level)
            t0 = time.time()
            r = subprocess.run([cexe, 'local', 'x', f'lb{level}'], cwd=cdir, timeout=120, capture_output=True, text=True,
                               env=dict(base_env, LBVC_REMOTE_REGISTRY=reg, LBVC_RA_CREDENTIALS=cred))
            ok &= _ra_compare(f'ra lbautmgr level {level} ({time.time() - t0:.1f}s): the output of VB6\'s client with '
                              'AUTMGR32', _ra_out(cdir, f'lb{level}'), exp)
        # 3. the errors, with the client of part 1 (RaCli65) against VB6's outputs
        edir, eexe = _ra_build(td, os.path.join(HERE, 'rsf65', 'racli'), 'RaCli65.vbp', 'racli')
        E = os.path.join(HERE, 'expected', 'ra65b')

        def err_case(label, tag, mode, entries_reg, env_more, expfile):
            r = subprocess.run([eexe, mode, 'x', tag], cwd=edir, timeout=120, capture_output=True, text=True,
                               env=dict(base_env, LBVC_REMOTE_REGISTRY=entries_reg, **env_more))
            got = _ra_out(edir, tag)
            want = open(os.path.join(E, expfile), encoding='cp1253').read().replace('\r', '') if expfile else None
            return _ra_compare('ra error: ' + label, got, want) if want is not None else got
        _ra_client_reg(reg, 'RaSrv65.CDeny65', CL_DENY, f'127.0.0.1[{mport}]', 2)
        ok &= err_case('a class without AllowRemoteActivation (70)', 'deny', 'deny', reg,
                       {'LBVC_RA_CREDENTIALS': cred}, 'out-radeny1.txt')
        epf = os.path.join(td, 'ep-port')
        ep = subprocess.Popen([sys.executable, os.path.join(HERE, 'rafake.py'), epf, '-', os.path.join(td, 'ep.log'),
                               '--epmap-none'])
        procs.append(ep)
        eport = (_wait_file(epf) or ['0'])[0]
        _ra_client_reg(reg, 'RaSrv65.CCalc65', CL_CALC, '127.0.0.1', 2)
        ok &= err_case('no Automation Manager on the server (800706D9)', 'nosrv', 'local', reg,
                       {'LBVC_RA_CREDENTIALS': cred, 'LBVC_RPC_EPMAP_PORT': eport}, 'out-ranosrv.txt')
        _ra_client_reg(reg, 'RaSrv65.CCalc65', CL_CALC, f'127.0.0.1[{mport}]', 2, 'ncacn_spx')
        ok &= err_case('a protocol that is not there (800706A7)', 'badproto', 'local', reg,
                       {'LBVC_RA_CREDENTIALS': cred}, 'out-rabadproto.txt')
        _ra_client_reg(reg, 'RaSrv65.CCalc65', CL_CALC, 'no-such-computer.invalid', 2)
        ok &= err_case('an unknown computer (462)', 'badhost', 'local', reg, {'LBVC_RA_CREDENTIALS': cred},
                       'out-rabadhost.txt')
        # a wrong password: the server refuses the call (access denied), as a class without permission
        _ra_client_reg(reg, 'RaSrv65.CCalc65', CL_CALC, f'127.0.0.1[{mport}]', 2)
        got = err_case('', 'badpw', 'local', reg, {'LBVC_RA_CREDENTIALS': badcred}, None)
        good = 'create: 70 (46)' in got
        print(('PASS' if good else 'FAIL') + ' ra error: a wrong password (70)' + ('' if good else '\n    ' + got))
        ok &= good
        # the endpoint mapper of our Automation Manager (a port 135 redirected to it): NetworkAddress without a port
        _ra_client_reg(reg, 'RaSrv65.CCalc65', CL_CALC, '127.0.0.1', 2)
        mlog = open(os.path.join(td, 'mgr.log')).read()
        import re as _re
        mm = _re.search(r'the endpoint mapper on (\d+)', mlog)
        got = err_case('', 'epm', 'local', reg, {'LBVC_RA_CREDENTIALS': cred, 'LBVC_RPC_EPMAP_PORT': mm.group(1) if mm
                                                  else '1'}, None)
        good = 'TypeName Object' in got and 'Add 5 = 5' in got
        print(('PASS' if good else 'FAIL') + ' ra lbautmgr: the endpoint mapper (NetworkAddress without a port)' +
              ('' if good else '\n    ' + got))
        ok &= good
    finally:
        for p in procs:
            if p.poll() is None:
                p.terminate()
                try:
                    p.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    p.kill()
        if old_reg is None:
            os.environ.pop('LBVC_REGISTRY', None)
        else:
            os.environ['LBVC_REGISTRY'] = old_reg
    return ok


def t_dcom(td):
    """Phase 65 part 2 - DCOM on Linux (no Wine): the runtime's client (runtime/dcomcli.c) against what Windows
    answered to VB6's client (dcomfake.c, ra65b/dcom-replay.json: VB-TESTS/DEV-65B dcom2, Packet Integrity): the
    activation, the type's name, every type both ways, ByRef, arrays, errors; NTLM with signatures"""
    if not sys.platform.startswith('linux'):
        print('SKIP dcom (Linux)')
        return True
    import json
    old_reg = os.environ.get('LBVC_REGISTRY')
    os.environ['LBVC_REGISTRY'] = os.path.join(td, 'components-dc.json')
    procs = []
    try:
        rt = os.path.join(HERE, '..', '..', 'runtime')
        fake = os.path.join(td, 'dcomfake')
        r = subprocess.run(['gcc', '-O1', '-w', '-D_GNU_SOURCE', '-I', rt, os.path.join(HERE, 'dcomfake.c'),
                            os.path.join(rt, 'rpcnt.c'), '-o', fake], capture_output=True, text=True)
        if r.returncode:
            print('FAIL dcom: dcomfake.c\n' + r.stderr[-2000:])
            return False
        d = json.load(open(os.path.join(RA65, 'dcom-replay.json')))
        rp = os.path.join(td, 'dcom-replay.txt')
        with open(rp, 'w') as f:
            f.write(f"P {d['port']}\nA {d['act']}\n")
            for c in d['calls']:
                f.write(f"C {c['obj']} {c['op']} F {c['fault']}\n" if 'fault' in c else
                        f"C {c['obj']} {c['op']} R {c['req']} {c['resp'] or '00'}\n")
        cdir = os.path.join(td, 'racli2')
        if os.path.exists(os.path.join(cdir, 'RaCli65b')):
            cexe = os.path.join(cdir, 'RaCli65b')
        else:
            cdir, cexe = _ra_build(td, os.path.join(RA65, 'racli2'), 'RaCli65b.vbp', 'racli2')
        pf, log = os.path.join(td, 'dc-port'), os.path.join(td, 'dcomfake.log')
        p = subprocess.Popen([fake, pf, rp, log, 'tester', TEST_PW])
        procs.append(p)
        ep, _xp = _wait_file(pf) or ['0', '0']
        reg = os.path.join(td, 'dc.reg')
        _ra_reg(reg, [('HKEY_CLASSES_ROOT\\RaSrv65.CCalc65\\CLSID', CL_CALC)])
        cred = os.path.join(td, 'dc-cred')
        with open(cred, 'w') as f:
            f.write('user=tester\npass' + 'word=' + TEST_PW + '\ndomain=\n')
        os.chmod(cred, 0o600)
        r = subprocess.run([cexe, 'dcom', '127.0.0.1', 'dc'], cwd=cdir, timeout=180, capture_output=True, text=True,
                           env=dict(os.environ, VBRT_LCID='1032', LBVC_REMOTE_REGISTRY=reg, LBVC_RA_CREDENTIALS=cred,
                                    LBVC_RPC_EPMAP_PORT=ep))
        p.terminate()
        p.wait(timeout=10)
        exp = open(os.path.join(HERE, 'expected', 'ra65b', 'out-dc2.txt'), encoding='cp1253').read().replace('\r', '')
        ok = _ra_compare("dcom replay: the output of VB6's client", _ra_out(cdir, 'dc'), exp)
        lines = open(log).read().splitlines()
        # VB6's client's Obj(New Collection) went to the server (and failed there with 70, its callback refused);
        # ours refuses an object argument itself (70): that one call is not made
        nocall = [l for l in lines if l.startswith('no call') or l.startswith('cannot')]
        notmade = [l for l in lines if l.startswith("VB6's client's call")]
        good = not nocall and len(notmade) <= 1
        print(('PASS' if good else 'FAIL') + " dcom replay: every call answered as Windows answered VB6's client" +
              ''.join('\n    ' + l[:200] for l in (nocall + notmade)[:8]))
        ok &= good
    finally:
        for p in procs:
            if p.poll() is None:
                p.kill()
        if old_reg is None:
            os.environ.pop('LBVC_REGISTRY', None)
        else:
            os.environ['LBVC_REGISTRY'] = old_reg
    return ok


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
    if argv[:1] == ['--vtdump']:
        sys.stdout.write(vt_dump(open(argv[1], 'rb').read()))
        return 0
    what = argv or ['tlb', 'vt', 'compat', 'rsf', 'clireg', 'racmgr', 'rsfpkg', 'ra', 'dcom', 'win32', 'win64']
    ok = True
    with tempfile.TemporaryDirectory() as td:
        if 'tlb' in what:
            ok &= t_tlb(td)
        if 'vt' in what:
            ok &= t_vt(td)
        if 'compat' in what:
            ok &= t_compat(td)
        if 'rsf' in what:
            ok &= t_rsf(td)
        if 'clireg' in what:
            ok &= t_clireg(td)
        if 'rsfpkg' in what:
            ok &= t_rsfpkg(td)
        if 'racmgr' in what:
            ok &= t_racmgr(td)
        if 'ra' in what:
            ok &= t_ra(td)
        if 'dcom' in what:
            ok &= t_dcom(td)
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
    if 'ra' in what or 'dcom' in what:
        for k, v in RA_KNOWN.items():
            print(f"    KNOWN {k}: {v}")
    print('comsrv: ' + ('all passed' if ok else 'FAILED'))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
