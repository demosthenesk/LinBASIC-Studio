# LinBASIC Studio - the projects of VB3 (and VB2): the .MAK, as VB6 reads them
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""A .MAK of VB3 lists the files of the project one by one (forms, modules, the .VBX of its custom controls),
then a few Key=Value lines (ProjWinSize, IconForm, Title, ExeName, HelpFile, Command). VB6 opens it and writes
it back in its own format under the same name (VB6 oracle VB-TESTS/DEV-43):

  - a form saved in binary format: "'X.FRM' is in binary format and cannot be loaded into VB6.--Continue
    Loading Project?"; Yes leaves it out of the project
  - a .VBX that is not there: "File not found: '...'" (its folder is there) or "Path not found: '...'"
  - a .VBX that is there but is not a Windows (NE) file: VB6 adds it as a module (Module=NAME; path)
  - the .VBX that are (NE files) and have a line in [VBX Conversions32] of VB.INI: the Custom Control Upgrade
    dialog, then their controls become those of the .OCX; the ones without a line: PictureBoxes
  - MSOLE2.VBX (the OLE container of VB3): VB6's own OLE control, nothing asked

This module is the part both the compiler and the IDE need: the reading of the .MAK and of the files it names.
The conversion of the forms is in the IDE (ide/lbstudio/vb3conv.py: it writes them as the designer does).
"""
import os
import re

# [VBX Conversions32] of VB.INI (the VM of the oracle): the file of the custom control -> the library of its .OCX
# (the keys of ide/lbstudio/ocxlib.py, whose GUID / version / file VB6 writes: the newest version registered)
VBX_TABLE = {
    "msmapi.vbx": "MSMAPI", "mci.vbx": "MCI", "mscomm.vbx": "MSCommLib", "msmasked.vbx": "MSMask",
    "picclip.vbx": "PicClip", "cmdialog.vbx": "MSComDlg", "msoutlin.vbx": "MSOutl", "anibuton.vbx": "AniBtn",
    "graph.vbx": "GraphLib", "gauge.vbx": "GaugeLib", "keystat.vbx": "KeyStatLib", "spin.vbx": "Spin",
    "threed.vbx": "Threed", "grid.vbx": "MSGrid",
}
# the controls of each of them (their class in a form of VB3, lower case) -> the class of the .OCX that replaces them
VBX_CLASSES = {
    "threed.vbx": {"sspanel": "SSPanel", "sscommand": "SSCommand", "sscheck": "SSCheck", "ssoption": "SSOption",
                   "ssframe": "SSFrame", "ssribbon": "SSRibbon"},
    "grid.vbx": {"grid": "Grid"},
    "spin.vbx": {"spinbutton": "SpinButton"},
    "gauge.vbx": {"gauge": "Gauge"},
    "graph.vbx": {"graph": "Graph"},
    "keystat.vbx": {"mhstate": "MhState"},
    "anibuton.vbx": {"anipushbutton": "AniPushButton"},
    "msoutlin.vbx": {"outline": "Outline"},
    "picclip.vbx": {"pictureclip": "PictureClip"},
    "mscomm.vbx": {"mscomm": "MSComm"},
    "msmasked.vbx": {"maskedbox": "MaskEdBox"},
    "cmdialog.vbx": {"commondialog": "CommonDialog"},
    "mci.vbx": {"mmcontrol": "MMControl"},
    "msmapi.vbx": {"mapisession": "MAPISession", "mapimessages": "MAPIMessages"},
}
MSOLE2 = "msole2.vbx"

# the intrinsic controls of VB3 (the rest of a form's classes come from its .VBX)
INTRINSIC = {"form", "mdiform", "commandbutton", "checkbox", "optionbutton", "label", "textbox", "frame", "combobox",
             "listbox", "hscrollbar", "vscrollbar", "timer", "drivelistbox", "dirlistbox", "filelistbox", "shape",
             "line", "image", "picturebox", "menu", "data", "ole"}


def is_vb3_mak(path):
    """a .MAK of VB3: its first line names a file (VB6 writes Key=Value lines even into a .MAK it saves)"""
    if not str(path).lower().endswith(".mak"):
        return False
    try:
        with open(path, "rb") as f:
            data = f.read(8192)
    except OSError:
        return False
    for line in data.decode("cp1252", errors="replace").splitlines():
        s = line.strip()
        if s:
            return "=" not in s and not s.startswith("[")
    return False


class MakEntry:
    """one line of a .MAK: kind form / module / vbx / file (another file) / key"""
    __slots__ = ("kind", "text", "key", "value", "line")

    def __init__(self, kind, text, key=None, value=None, line=0):
        self.kind, self.text, self.key, self.value, self.line = kind, text, key, value, line

    def __repr__(self):
        return f"MakEntry({self.kind}, {self.text!r})"


def parse_mak(text):
    out = []
    for i, line in enumerate(text.splitlines()):
        s = line.strip()
        if not s:
            continue
        if "=" in s:
            k, _, v = s.partition("=")
            out.append(MakEntry("key", s, k.strip(), v.strip(), i + 1))
            continue
        ext = os.path.splitext(s.replace("\\", "/"))[1].lower()
        kind = {".frm": "form", ".bas": "module", ".vbx": "vbx"}.get(ext, "file")
        out.append(MakEntry(kind, s, line=i + 1))
    return out


def unquote(v):
    v = (v or "").strip()
    if len(v) >= 2 and v[0] == '"' and v[-1] == '"':
        return v[1:-1].replace('""', '"')
    return v


def wine_prefix():
    return os.environ.get("WINEPREFIX") or os.path.join(os.path.expanduser("~"), ".wine")


def host_path(project_dir, rel):
    """the file a path of the .MAK names on this computer: a path of the project folder, or (C:\\WINDOWS\\SYSTEM\\
    GRID.VBX) a path of a drive of the Wine prefix (its dosdevices), found whatever the case of its names"""
    from .fsutil import ci_path
    s = rel.replace("\\", "/")
    m = re.match(r"^([A-Za-z]):/?(.*)$", s)
    if m:
        drive = m.group(1).lower()
        base = os.path.join(wine_prefix(), "dosdevices", drive + ":")
        if not os.path.exists(base) and drive == "c":
            base = os.path.join(wine_prefix(), "drive_c")
        return ci_path(os.path.join(base, m.group(2)))
    if s.startswith("/"):
        return ci_path(s)
    return ci_path(os.path.normpath(os.path.join(project_dir, s)))


def is_ne(path):
    """a Windows 3.x executable (a .VBX, a 16-bit .DLL): MZ, then NE at the offset of the new header"""
    try:
        with open(path, "rb") as f:
            head = f.read(64)
            if len(head) < 64 or head[:2] != b"MZ":
                return False
            off = int.from_bytes(head[60:64], "little")
            f.seek(off)
            return f.read(2) == b"NE"
    except OSError:
        return False


def vbx_state(project_dir, rel):
    """'ne': a custom control; 'text': a file that is not one (VB6 adds it as a module); 'nofile' / 'nopath':
    VB6's File not found / Path not found"""
    p = host_path(project_dir, rel)
    if os.path.isfile(p):
        return "ne" if is_ne(p) else "text"
    return "nofile" if os.path.isdir(os.path.dirname(p)) else "nopath"


def is_binary_form(path):
    """a form VB3 saved in its binary format (the default of VB3): not text that starts with VERSION / Begin"""
    try:
        with open(path, "rb") as f:
            head = f.read(64)
    except OSError:
        return False
    t = head.lstrip(b" \t\r\n")
    if t[:7].upper() == b"VERSION" or t[:5].upper() == b"BEGIN":
        return False
    return any(b < 9 or b == 0xFF for b in head[:16])


def module_name(stem, ordinal):
    """the name VB6 gives a module of VB3 (it has no Attribute VB_Name): the name of its file (UTILS.BAS ->
    UTILS); when that is the name VB6 gives the n-th new module itself (MODULE1.BAS, the first one), VB6 makes it
    unique with a 1 more (MODULE11)"""
    if stem.lower() == f"module{ordinal}":
        return stem + "1"
    return stem


def round_px(twips):
    """VB6 places a window on whole pixels (15 twips)"""
    return int(round(float(twips) / 15.0)) * 15


def client_rect(left, top, width, height):
    """the Client* of a form of VB3 as VB6 keeps them: its left and top edges on pixels, then its right and bottom
    edges on pixels (VB6 oracle DEV-43 t5: ClientLeft 1000 -> 1005, ClientWidth 7000 -> 6990)"""
    l, t = round_px(left), round_px(top)
    r, b = round_px(float(left) + float(width)), round_px(float(top) + float(height))
    return l, t, r - l, b - t
