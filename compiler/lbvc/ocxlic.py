"""The runtime licence keys of licensed ActiveX controls (IClassFactory2), as VB6's Make puts them into the .exe.

A licensed control (Innovasys ButtonPlus, MR on Discord 15/12/2026) is made only with a key: on the computer of the
programmer its design licence (HKEY_CLASSES_ROOT\\Licenses) gives one; a computer that runs the program has none, so
VB6's Make asks the control for its runtime key (IClassFactory2::RequestLicKey) and keeps it in the program, which
makes the control with it (CreateInstanceLic). lbvc does the same when it runs on Windows: runtime/<target>/
lbaxhost.exe lickey <CLSID> (the bitness of the program: a 32-bit .ocx in a 32-bit program); the key goes into the
properties of the control (_LbLicKey, cgen.frm_props; com.c ax_new). On Linux the control cannot be asked: the
program makes the control with the key of the computer it runs on, when there is one - or with a key given in
LBVC_LICKEYS: a file of "{CLSID}<TAB>key" lines (the keys lbaxhost.exe lickey {CLSID} printed on a Windows computer
that has the design licence), for a program of Windows made on Linux.

LBVC_NO_LICKEY=1: no key is asked for."""
import os
import subprocess

TARGET = None                                   # the target of this compile (driver.main)
_CACHE = {}


def helper(target):
    rt = os.environ.get('LBVC_RUNTIME') or os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(
        os.path.abspath(__file__)))), 'runtime')
    p = os.path.join(rt, target, 'lbaxhost.exe')
    return p if os.path.isfile(p) else None


def given_keys():
    """{CLSID upper: key} of the file of LBVC_LICKEYS"""
    path = os.environ.get('LBVC_LICKEYS')
    out = {}
    if not path:
        return out
    try:
        with open(path, encoding='utf-8') as f:
            for line in f:
                line = line.rstrip('\r\n')
                if '\t' in line:
                    g, k = line.split('\t', 1)
                    if g.strip() and k:
                        out[g.strip().upper()] = k
    except OSError:
        pass
    return out


def runtime_key(clsid, target=None):
    """the runtime licence key of the control of clsid (str), or None (not licensed, no design licence here, not
    Windows)"""
    target = target or TARGET
    if target not in ('win32', 'win64') or not clsid or os.environ.get('LBVC_NO_LICKEY') == '1':
        return None
    given = given_keys().get(clsid.upper())
    if given:
        return given
    if os.name != 'nt':
        return None
    k = (clsid.upper(), target)
    if k in _CACHE:
        return _CACHE[k]
    key = None
    exe = helper(target)
    if exe:
        try:
            r = subprocess.run([exe, 'lickey', clsid], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=60,
                               creationflags=0x08000000)    # (CREATE_NO_WINDOW)
            if r.returncode == 0 and r.stdout:
                key = r.stdout.decode('utf-8', 'replace')
        except (OSError, subprocess.SubprocessError):
            key = None
    _CACHE[k] = key
    return key
