#!/usr/bin/env python3
# LinBASIC Studio - the objects of COM of the programs on Linux (Phase 15.6): the tests c_com* are VB6 projects whose
# program writes out.txt; lbvc compiles them for Linux, the program runs its objects in Wine through lbcomhost.exe
# (runtime/comhost.c), and its output is compared with what VB6 wrote in the VM (<test>/expected/out.txt).
# The objects are Wine's own (vbscript, msxml3, msscript): where they differ from Windows' the output differs from
# VB6's, so each test also has expected/out-wine.txt, what it must write in Wine (the differences listed in KNOWN,
# with their reason); out-wine.txt is compared exactly, so a change of LinBASIC shows.
# The f_* tests (ActiveX controls, the OLE container) are of Windows: they run in the VM (com.c).
# Phase 62 (Windows only; this script does not run them): each is built with lbvc --target win32 (f_ole62 also win64)
# and run on Windows 7; its out*.txt is compared with expected/, what VB6 wrote there (VB-TESTS/DEV-62).
#   f_ole62   the OLE container: Form1 takes a scenario on its command line (bmp paint wordpad rtf word worddoc action
#             frx frxload wpshow pshow inplace show open uiact deact insdlg) and writes out-<scenario>.txt; sc.bat runs
#             one and kills the servers it started. doc.doc of word/worddoc is made on the VM by Word 2000
#             (cscript mkdoc.vbs <path>\doc.doc); win64 on Win7-64: bmp paint wordpad wpshow pshow (no Office there).
#             The lines "ev Updated 0" are left out of the comparison: servers send them as they save, a number that
#             changes from run to run.
#   f_olefrx  an OleObjectBlob of the .frx (a Paint picture of pic.bmp, made by lbaxhost olenew) read back.
#   f_fm20, f_fm20c  the Forms 2.0 controls of Office 2000's FM20.DLL (registered on the VM; never in source/):
#             their properties, events, the keys and Tab, windowless drawing. The difference: VB6 + FM20 refuses
#             TextBox.Text / ComboBox.Text set from code (-2147417848), fires no Change while typing and gives
#             ListBox.Text "" - a LinBASIC program sets the text and fires Change (README, Known differences).
#   f_vbal    vbAccelerator's vbalImageList and vbalGrid (registered on the VM).   f_wmp   Windows Media Player (wmp.dll).
#   f_media   the old MediaPlayer (msdxm.ocx): no expected/ - VB6 on Windows 7 cannot load it; a LinBASIC program hosts it.
# Phase 62b (the same way; VB-TESTS/DEV-62b):
#   f_olemenu Word 2000 in place on forms with menus: the shared menu (NegotiateMenus, NegotiatePosition) dumped with
#             GetMenu / GetMenuString, the form's commands and the opening of its menus while merged, the keys of the
#             object (scenarios merge merge0 nonego nonego0; keys: the host types Ctrl+A Ctrl+B Ctrl+F1). doc.doc as f_ole62.
#   f_oledlg  Insert Object / Paste Special: where they open (out-<scen>-rect.txt of VB6 is not compared: a shot is),
#             PasteOK / Paste / PasteSpecialDlg with a picture, a text, nothing, a copied Word object (insdlg insdlg2
#             pastenone pastetxt pastebmp pastebmpok pastebmp2 pasteok2; pasteword / pastewordesc: Enter / Esc at 8 s).
#   f_axkeys  the keys of in-process objects: mnem (Forms 2.0 Accelerator of a CommandButton and a Label, a VB &Go:
#             Alt+K Alt+L Alt+G), cal (the Calendar control of MSCAL in place in an OLE container: Right Right Down).
#   f_x62e    vbAccelerator's vbaListView6, vbalColumnTreeView6, vbalDDFm6 (registered on the VM): code, keys (Down End).
#             "items ... 9": the Err.Number 9 the control's own error handling leaves (a VB6 .exe and a VB6 .ocx share
#             msvbvm60's Err object; since Phase 62c a LinBASIC program reads it back after each call of such a control).
#   f_frxvb   the .frx VB6 wrote (Save Form As of VB6's IDE) for f_olefrx's object, read by a LinBASIC program.
# Phase 62c (the same way; VB-TESTS/DEV-62c):
#   f_svu2    SimplyVBUnit.Component.ocx (registered on the VM; never in source/) on the form of an ActiveX EXE:
#             UIRunner1.Init(App) (VB6's _App interface of the program's App), a Public test class, Run from a Timer:
#             the runner runs its three tests (setup / test / teardown). Its type library SimplyVBUnitType.tlb is MIT
#             (Kelly Ethridge) but stays out of source/ too: LBVC_TYPELIB_PATH as for the others.
# The compile-time check of foreign controls' members (lbvc, VB6's "Method or data member not found") is checked on the
# host against VB6's make.log: Claude Enviroment/tools/p62b/cmemcheck.sh (VB-TESTS/DEV-62b/cmem, 78 cases).
# The programs need the type libraries of their controls when compiled on Linux: LBVC_TYPELIB_PATH = a folder with
# copies of the VM's .ocx / .dll / .tlb (never in source/).
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/com/run_tests.py [names...]       (LBVC_COM_PREFIX: the Wine prefix; default work/wpfx)
import os, shutil, subprocess, sys
# these tests are of COM: MSXML is the library of COM they use, Wine's (since Phase 20.8 a program has MSXML of its
# own, runtime/xml.c: LBVC_MSXML / LINBASIC_MSXML = com keep the COM one here)
os.environ['LBVC_MSXML'] = 'com'
os.environ['LINBASIC_MSXML'] = 'com'
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))
from lbvc.driver import compile_project, build_exe, find_runtime, comhost_exe   # noqa: E402

TESTS = ['c_com1', 'c_com2', 'c_typeof', 'c_tlbapi', 'c_implnh', 'c_named', 'c_vtbl', 'c_vtblerr', 'c_privtype', 'c_tlblibq',
         'c_vbs', 'c_js', 'c_impl', 'c_implerr', 'c_typeof3', 'c_typeof6', 'c_xmlerr', 'c_xmlq']   # c_vbs: the ScriptControl of the runtime (vbscript.c, task #57): no Wine, VB6's
# output exactly; c_js: the same with Language = "JScript" (jscript.inc; VB6 + msscript.ocx / jscript.dll on Win7-32,
# VB-TESTS/DEV-XSLT/c_js), with the runtime's own MSXML (OWN_MSXML: no Wine at all); c_impl: Implements of an interface of a type library (LbImplTest.dll, a VB6 ActiveX DLL) whose members
# take an ADODB.Connection, a ParamArray, an object ByVal / ByRef, return an array (VB6 oracle VB-TESTS/DEV-IMPL/c_impl)
# Windows programs (in Wine, which gives COM in the process): vtable calls reach the object itself (issue #2);
# expected/out.txt is VB6's (VB-TESTS/DEV-15/c_vtbl, with the LbVt.tlb mktlb.exe /vtbl made there)
WIN_TESTS = {'c_vtbl'}
# Windows only, in the VM (as the f_* tests): c_hrerr (what each way a COM server fails becomes in Err: an HRESULT,
# DISP_E_EXCEPTION with its EXCEPINFO, IErrorInfo, GetIDsOfNames, CallByName, the type information; then MSXML and
# the Script Control) and c_case (the names a late-bound call gives GetIDsOfNames: VB6's spelling in the project).
# Both use LbDispErr.Probe, a COM object of their own (c_hrerr/probe: lbdisperr.c, build.sh for mingw-w64, reg.bat /
# unreg.bat for the user); built for win32 and win64, out.txt = expected/out.txt (VB6 on Win7-32, VB-TESTS/DEV-COM438)
VM_TESTS = ['c_hrerr', 'c_case']
OWN_MSXML = {'c_js', 'c_typeof3', 'c_typeof6', 'c_xmlerr', 'c_xmlq'}   # (the MSXML of the runtime, not Wine's: LBVC_MSXML /
# LINBASIC_MSXML unset). c_typeof3 / c_typeof6: TypeOf x Is MSXML2.<name> of each object of MSXML (VB6: QueryInterface,
# a coclass by its default interface); c_xmlerr: the errors of MSXML (texts, HelpContext 1000440 ...); c_xmlq: selectNodes
# of good and bad queries in the three query languages and the parse errors of loadXML - expected = VB6 + Microsoft's
# MSXML on Win7-32 (VB-TESTS/DEV-COM438b); on Windows they run against Microsoft's MSXML (the VM checks)
# what Wine's own objects do otherwise than Windows' (not LinBASIC): the lines of the output, and why
KNOWN = {
    'c_vtbl': {
        'doc': "Wine's msxml3 gives the typeinfo of IXMLDOMDocument3, Windows' msxml3 that of IXMLDOMDocument2",
        'coclass': "the coclass is domDocument in the type library of Wine's msxml3, DOMDocument in Windows' one",
    },
    'c_com1': {
        'events': "Wine's msxml3 has no onreadystatechange events (VB6: rs;rs;rs;rs;); the ScriptControl is LinBASIC's "
                  "own since task #57 (runtime/vbscript.c): its Error event and 1002 as VB6's",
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
    'c_vtblerr': [('VoidPp.vbp', 'Function or interface marked as restricted, or the function uses an Automation type '
                                 'not supported in Visual Basic')],
}


# compile errors whose place is checked too: (project, file, line, part of the message). c_implerr: an Implements error
# of a class names the class's own file and its Implements line, not the module compiled last (task #60)
COMPILE_PLACES = {
    'c_implerr': [('ImplErr.vbp', 'RptDrv.cls', 16, "needs to implement 'Count' for interface 'IReportDriver'")],
}


def compile_places(name):
    from lbvc.lexer import VBError
    bad = []
    for vbp, fname, line, msg in COMPILE_PLACES[name]:
        try:
            compile_project([os.path.join(HERE, name, vbp)], 'cp1252')
            bad.append(f'{vbp}: compiled (expected: {fname}({line}): {msg})')
        except VBError as e:
            if msg not in e.msg or os.path.basename(str(e.file or '')) != fname or e.line != line:
                bad.append(f'{vbp}: {e} (expected: {fname}({line}): {msg})')
    return bad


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
    if name in OWN_MSXML:
        saved = {k: os.environ.pop(k, None) for k in ('LBVC_MSXML', 'LINBASIC_MSXML')}
        try:
            return run1(name, prefix)
        finally:
            os.environ.update({k: v for k, v in saved.items() if v is not None})
    return run1(name, prefix)


def run1(name, prefix):
    src = os.path.join(HERE, name)
    work = os.path.join(HERE, 'work', name)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(src, work, ignore=shutil.ignore_patterns('expected'))
    vbp = next(f for f in os.listdir(work) if f.lower().endswith('.vbp'))
    exe = os.path.join(work, os.path.splitext(vbp)[0])
    csrc, _ = compile_project([os.path.join(work, vbp)], 'cp1252')
    env = dict(os.environ, WINEPREFIX=prefix, WINEDEBUG='-all', QT_QPA_PLATFORM='offscreen')
    env.pop('LBVC_COMHOST', None)
    out = os.path.join(work, 'out.txt')
    if name in WIN_TESTS:                        # win32 and win64 must both give it
        got = []
        for target in ('win32', 'win64'):
            if os.path.exists(out):
                os.remove(out)
            exe2 = build_exe(csrc, exe + '-' + target, find_runtime(), target=target) or exe + '-' + target + '.exe'
            subprocess.run(['wine', exe2], cwd=work, env=env, capture_output=True, timeout=600)
            got.append(open(out, 'rb').read() if os.path.exists(out) else b'')
        return got[0] if got[0] == got[1] else got[0] + b'[win64]\r\n' + got[1]
    build_exe(csrc, exe, find_runtime())
    subprocess.run([exe], cwd=work, env=env, capture_output=True, timeout=600)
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
        if n in COMPILE_PLACES:
            bad = compile_places(n)
            print(f'FAIL {n}' if bad else f'PASS {n} (the place of the compile error)')
            for b in bad:
                print('    ' + b)
            fails += bool(bad)
            continue
        if n in COMPILE_ERRORS:
            bad = compile_errors(n)
            print(f'FAIL {n}' if bad else f'PASS {n} (the compile errors of VB6)')
            for b in bad:
                print('    ' + b)
            fails += bool(bad)
            continue
        got = run(n, prefix)
        exp = os.path.join(HERE, n, 'expected', 'out.txt')
        vb6 = open(exp, 'rb').read() if os.path.exists(exp) else None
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
        if vb6 is None:
            print(f'PASS {n} (no VB6 output: checked by hand)')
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
