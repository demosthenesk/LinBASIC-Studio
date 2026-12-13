#!/usr/bin/env python3
"""Phase 45 (Error Lookup): the tables of ide/lbstudio/data/errlook.json from what LinBASIC Studio already has:
  vb       data/vb6/runtime_errors.json (the errors of VBA and VB6, MSVBVM60.DLL)
  jet      the messages the runtime's DAO / Jet raises (runtime/db: dao_raise(n, src, "text")), the Jet 4 texts of
           runtime/db/jet35msg.inc first
  ado      the messages the runtime's ADO raises (runtime/db/ado.c: raise(n, src, MSG_x / "text"))
  win32    FormatMessage of Windows 7 (English) for 0..15999 (VB-TESTS/DEV-45/fmtmsg: our own FmtMsg program)
  hresult  FormatMessage for the HRESULTs of facilities 0, 1, 2, 3, 4, 9, 0xB, 0x10, 0x11, 0x19; and the HRESULTs the
           runtime's ADO raises (OLE DB)
    python3 tools/errlook/mkerrlook.py . <winmsg.txt of FmtMsg (tools/errlook/FmtMsg.vbp, run on Windows)>
"""
import glob, json, os, re, sys

W, WIN = sys.argv[1], sys.argv[2]
rt = json.load(open(os.path.join(W, "data/vb6/runtime_errors.json")))
vb = {}
for k in ("vba", "vb"):
    for n, t in rt[k].items():
        vb[int(n)] = t


def cstr(s):
    s = bytes(s, "utf-8").decode("unicode_escape")
    return re.sub(r"%[-+ 0#]*\d*(\.\d+)?(l|ll|z|h)?[sdiuxXfgc]", "|", s)


LIT = r'"((?:[^"\\]|\\.)*)"'
jet, ado, hres = {}, {}, {}
for f in sorted(glob.glob(os.path.join(W, "runtime/db/*.c")) + glob.glob(os.path.join(W, "runtime/db/*.inc"))):
    text = open(f, encoding="utf-8", errors="replace").read()
    defs = {m.group(1): cstr(m.group(2)) for m in re.finditer(r"(?:#define\s+|static\s+const\s+char\s*\*\s*)(MSG_\w+)\s*=?\s*" + LIT, text)}
    for m in re.finditer(r"\b(dao_raise|raise)\(\s*(-?\d+)\s*,\s*[^,;]+?,\s*(?:" + LIT + r"|(MSG_\w+))", text):
        n = int(m.group(2))
        msg = cstr(m.group(3)) if m.group(3) is not None else defs.get(m.group(4))
        if not msg:
            continue
        tab = jet if m.group(1) == "dao_raise" or os.path.basename(f).startswith(("dao", "jet", "isam")) else ado
        if n < 0:
            hres.setdefault("%08X" % (n & 0xFFFFFFFF), msg)
        else:
            tab.setdefault(n, msg)
j35 = open(os.path.join(W, "runtime/db/jet35msg.inc"), encoding="utf-8").read()
for m in re.finditer(r"\{\s*(\d+),\s*" + LIT + r",", j35):
    jet[int(m.group(1))] = cstr(m.group(2))
win32 = {}
for ln in open(WIN, encoding="cp1252", errors="replace").read().splitlines():
    code, _, t = ln.partition("\t")
    if not t:
        continue
    c = int(code, 16)
    if c < 0x80000000:
        win32[c] = t.strip()
    else:
        hres["%08X" % c] = t.strip()
out = {"source": "tools/p45/mkerrlook.py (Phase 45): VB6's errors (runtime_errors.json), the runtime's DAO / Jet and "
                 "ADO messages, FormatMessage of Windows 7 (English)",
       "vb": {str(k): v for k, v in sorted(vb.items())}, "jet": {str(k): v for k, v in sorted(jet.items())},
       "ado": {str(k): v for k, v in sorted(ado.items())}, "win32": {str(k): v for k, v in sorted(win32.items())},
       "hresult": dict(sorted(hres.items()))}
p = os.path.join(W, "ide/lbstudio/data/errlook.json")
json.dump(out, open(p, "w", encoding="utf-8"), ensure_ascii=False, indent=0, sort_keys=False)
print(p, {k: len(v) for k, v in out.items() if isinstance(v, dict)})
