"""Add-ins compiled by VB6 (and other vendors): COM DLL add-ins in the Windows IDE (Phase 63).

VB6 lists the add-ins of the registry (HKEY_CURRENT_USER\\Software\\Microsoft\\Visual Basic\\6.0\\Addins\\<ProgID>:
FriendlyName, Description, LoadBehavior, CommandLineSafe; a FriendlyName "#<n>" is the string <n> of the add-in's
satellite DLL, SatelliteDllName) and of VBADDIN.INI ([Add-Ins32] <ProgID>=<LoadBehavior>; the name is the class's
description in HKEY_CLASSES_ROOT\\<ProgID>), one row for each name. LoadBehavior: 1 Load on Startup, 2 loaded now,
4 Command Line (VB6's Add-In Manager writes it back on OK - oracle DEV-63, Phase 63 notes).

Such an add-in is a COM DLL: here it is loaded into runtime/<win32|win64>/lbaddinhost.exe (by the bitness of the DLL:
a 32-bit add-in, as all VB6 ones are, uses the 32-bit helper from the 64-bit IDE too), which gives it the VBIDE objects
as real COM objects and talks with the IDE like an add-in written in BASIC (addinhost.AddInHost). On Linux there is no
COM: these add-ins are not listed (the add-ins of LinBASIC Studio itself are written in BASIC).

The add-ins of VB6 that LinBASIC Studio has itself (Resource Editor, wizards, VCM, Visual Modeler ...) keep their rows
of the IDE: their DLLs are not listed a second time."""
import os
import struct
import sys

KEY = r"Software\Microsoft\Visual Basic\6.0\Addins"
LB_STARTUP, LB_LOADED, LB_CMDLINE = 1, 2, 4
# ProgIDs of VB6's add-ins that LinBASIC Studio has itself (resedit.ADDINS rows of its own)
NATIVE = {p.lower() for p in (
    "ActiveXDocumentWizard6.Wizard", "AddInToolbar6.Connect", "APIDeclarationLoader.AddInDesigner",
    "AppWizard6.Wizard", "ClassBuilder6.Wizard", "ControlWiz6.Wizard", "DataFormWizard6.Wizard",
    "MSVBDataObjGen.Wizard", "PDAddIn.AddIn", "PropertyPageWizard6.Wizard", "ResEdit6.Connect",
    "TempMgr.AddInDesigner1", "WizMan6.Connect", "VcmMgr.Connect", "RVBAddIn.Connector", "RVBAddInMenus.Connector")}


def supported():
    return sys.platform == "win32"


def _winreg():
    import winreg
    return winreg


def _value(k, name, default=None):
    try:
        return _winreg().QueryValueEx(k, name)[0]
    except OSError:
        return default


def vbaddin_ini():
    """C:\\Windows\\vbaddin.ini"""
    return os.path.join(os.environ.get("SystemRoot") or os.environ.get("windir") or r"C:\Windows", "vbaddin.ini")


def read_ini(path=None):
    """[(ProgID, LoadBehavior)] of [Add-Ins32] in VBADDIN.INI"""
    out, sect = [], None
    try:
        lines = open(path or vbaddin_ini(), encoding="mbcs" if os.name == "nt" else "latin-1").read().splitlines()
    except OSError:
        return out
    for ln in lines:
        s = ln.strip()
        if s.startswith("["):
            sect = s.strip("[]").strip().lower()
            continue
        if sect == "add-ins32" and "=" in s and not s.startswith(";"):
            k, _, v = s.partition("=")
            try:
                out.append((k.strip(), int(v.strip() or 0)))
            except ValueError:
                out.append((k.strip(), 0))
    return out


def write_ini(progid, behavior, path=None):
    """<ProgID>=<LoadBehavior> in [Add-Ins32] (the other lines kept)"""
    path = path or vbaddin_ini()
    try:
        lines = open(path, encoding="mbcs").read().splitlines()
    except OSError:
        return False
    sect, done = None, False
    for i, ln in enumerate(lines):
        s = ln.strip()
        if s.startswith("["):
            sect = s.strip("[]").strip().lower()
            continue
        if sect == "add-ins32" and s.partition("=")[0].strip().lower() == progid.lower():
            lines[i] = f"{progid}={behavior}"
            done = True
    if not done:
        return False
    try:
        with open(path, "w", encoding="mbcs", newline="\r\n") as f:
            f.write("\n".join(lines) + "\n")
    except OSError:
        return False
    return True


def class_info(progid):
    """(CLSID, its description, the server's file, 'dll' | 'exe') of a ProgID (HKEY_CLASSES_ROOT; a 32-bit server
    of the 64-bit IDE under WOW6432Node)"""
    wr = _winreg()
    try:
        with wr.OpenKey(wr.HKEY_CLASSES_ROOT, progid) as k:
            desc = _value(k, "", "") or ""
        with wr.OpenKey(wr.HKEY_CLASSES_ROOT, progid + r"\CLSID") as k:
            clsid = _value(k, "", "") or ""
    except OSError:
        return None
    path, kind = "", ""
    for view in (0, getattr(wr, "KEY_WOW64_32KEY", 0), getattr(wr, "KEY_WOW64_64KEY", 0)):
        for sub, kd in (("InprocServer32", "dll"), ("LocalServer32", "exe")):
            try:
                with wr.OpenKey(wr.HKEY_CLASSES_ROOT, rf"CLSID\{clsid}\{sub}", 0, wr.KEY_READ | view) as k:
                    p = _value(k, "", "") or ""
            except OSError:
                continue
            if p:
                path, kind = os.path.expandvars(p.strip().strip('"')), kd
                break
        if path:
            break
    return clsid, desc, path, kind


def pe_bits(path):
    """32 or 64: the machine of a PE file (None: not readable)"""
    try:
        with open(path, "rb") as f:
            head = f.read(4096)
        off = struct.unpack_from("<I", head, 0x3C)[0]
        machine = struct.unpack_from("<H", head, off + 4)[0]
    except (OSError, struct.error):
        return None
    return 64 if machine in (0x8664, 0xAA64) else 32


def resource_string(dll, n):
    """the string n of a DLL's string table (the FriendlyName "#n" of an add-in)"""
    if not dll or not os.path.exists(dll):
        return None
    import ctypes
    from ctypes import wintypes
    k32 = ctypes.WinDLL("kernel32", use_last_error=True)
    k32.LoadLibraryExW.restype = wintypes.HMODULE
    k32.LoadLibraryExW.argtypes = [wintypes.LPCWSTR, wintypes.HANDLE, wintypes.DWORD]
    k32.FreeLibrary.argtypes = [wintypes.HMODULE]
    u32 = ctypes.WinDLL("user32")
    u32.LoadStringW.argtypes = [wintypes.HMODULE, wintypes.UINT, wintypes.LPWSTR, ctypes.c_int]
    h = k32.LoadLibraryExW(dll, None, 0x00000002 | 0x00000020)   # LOAD_LIBRARY_AS_DATAFILE | ..._AS_IMAGE_RESOURCE
    if not h:
        h = k32.LoadLibraryExW(dll, None, 0x00000002)
    if not h:
        return None
    try:
        buf = ctypes.create_unicode_buffer(1024)
        r = u32.LoadStringW(h, n, buf, 1024)
        return buf.value if r > 0 else None
    finally:
        k32.FreeLibrary(h)


def _text(v, sat, dll):
    """a FriendlyName / Description: "#n" -> the string of the satellite DLL (beside the add-in, in its language
    folder, or the add-in's own file)"""
    if not isinstance(v, str) or not v.startswith("#") or not v[1:].isdigit():
        return v or ""
    n = int(v[1:])
    d = os.path.dirname(dll) if dll else ""
    cands = []
    if sat:
        for name in (sat, sat + ".dll"):
            cands += [os.path.join(d, "1033", name), os.path.join(d, "Resources", "1033", name), os.path.join(d, name)]
    cands.append(dll)
    for c in cands:
        if c and os.path.exists(c):
            s = resource_string(c, n)
            if s:
                return s
    return v


def helper_for(bits):
    """runtime/<win32|win64>/lbaddinhost.exe for an add-in of these bits"""
    from . import paths
    rt = os.environ.get("LBVC_RUNTIME") or paths.RUNTIME
    want = ["win32"] if bits == 32 else ["win64"] if bits == 64 else [paths.host_target(), "win32"]
    for t in want:
        p = os.path.join(rt, t, "lbaddinhost.exe")
        if os.path.exists(p):
            return p
    return os.path.join(rt, want[0], "lbaddinhost.exe")


def available(include_native=False):
    """the COM add-ins of the registry and of VBADDIN.INI: [info] as addinhost keeps the add-ins (progid, name,
    description, exe = the helper, args = [ProgID], startup, cmdline, cmdsafe; com, source 'reg' | 'ini', dll, bits,
    behavior)"""
    if not supported():
        return []
    wr = _winreg()
    out, seen = [], set()

    def add(progid, name, desc, behavior, cmdsafe, source, ci):
        if progid.lower() in seen or (not include_native and progid.lower() in NATIVE):
            return
        seen.add(progid.lower())
        clsid, _, dll, kind = ci if ci else ("", "", "", "")
        bits = pe_bits(dll) if kind == "dll" else None
        out.append({"progid": progid, "name": name or progid, "description": desc or "", "com": True,
                    "source": source, "behavior": int(behavior or 0), "startup": bool(int(behavior or 0) & LB_STARTUP),
                    "cmdline": bool(int(behavior or 0) & LB_CMDLINE), "cmdsafe": bool(cmdsafe), "clsid": clsid,
                    "dll": dll, "bits": bits, "exe": helper_for(bits), "args": [progid], "vbp": ""})

    for hive in (wr.HKEY_CURRENT_USER, wr.HKEY_LOCAL_MACHINE):
        try:
            root = wr.OpenKey(hive, KEY)
        except OSError:
            continue
        with root:
            keys, i = [], 0
            while True:
                try:
                    keys.append(wr.EnumKey(root, i))
                except OSError:
                    break
                i += 1
            # (VB6's order - VBE.Addins and the order it loads them on startup, oracle DEV-63 ora63c: the keys from the
            # last to the first, then VBADDIN.INI from its last line to its first)
            for progid in sorted(keys, key=str.lower, reverse=True):
                try:
                    with wr.OpenKey(root, progid) as k:
                        fn, ds = _value(k, "FriendlyName", ""), _value(k, "Description", "")
                        lb, cs, sat = _value(k, "LoadBehavior", 0), _value(k, "CommandLineSafe", 0), _value(k, "SatelliteDllName", "")
                except OSError:
                    continue
                ci = class_info(progid)
                dll = ci[2] if ci else ""
                add(progid, _text(fn, sat, dll), _text(ds, sat, dll), lb, cs, "reg", ci)
    for progid, lb in reversed(read_ini()):
        ci = class_info(progid)
        add(progid, (ci[1] if ci else "") or progid, "", lb, 0, "ini", ci)
    return out


def set_behavior(info, loaded, startup, cmdline):
    """VB6's Add-In Manager on OK: LoadBehavior = 1 Startup | 2 Loaded | 4 Command Line, into the add-in's key (or
    its VBADDIN.INI line)"""
    if not supported():
        return False
    v = (LB_STARTUP if startup else 0) | (LB_LOADED if loaded else 0) | (LB_CMDLINE if cmdline else 0)
    info["behavior"], info["startup"], info["cmdline"] = v, bool(startup), bool(cmdline)
    if info.get("source") == "ini":
        return write_ini(info["progid"], v)
    wr = _winreg()
    try:
        with wr.OpenKey(wr.HKEY_CURRENT_USER, KEY + "\\" + info["progid"], 0, wr.KEY_SET_VALUE) as k:
            wr.SetValueEx(k, "LoadBehavior", 0, wr.REG_DWORD, v)
    except OSError:
        return False
    return True


def remove(info):
    """VB6's question for an add-in it cannot load (Phase 63b): Yes - "Remove it from the list of available Add-Ins": its
    line of VBADDIN.INI goes, or its key of HKEY_CURRENT_USER\\...\\6.0\\Addins"""
    if not supported():
        return False
    if info.get("source") == "ini":
        path = vbaddin_ini()
        try:
            lines = open(path, encoding="mbcs").read().splitlines()
        except OSError:
            return False
        sect, keep = None, []
        for ln in lines:
            s = ln.strip()
            if s.startswith("["):
                sect = s.strip("[]").strip().lower()
            elif sect == "add-ins32" and s.partition("=")[0].strip().lower() == info["progid"].lower():
                continue
            keep.append(ln)
        try:
            with open(path, "w", encoding="mbcs", newline="\r\n") as f:
                f.write("\n".join(keep) + "\n")
        except OSError:
            return False
        return True
    wr = _winreg()
    try:
        wr.DeleteKey(wr.HKEY_CURRENT_USER, KEY + "\\" + info["progid"])
    except OSError:
        return False
    return True
