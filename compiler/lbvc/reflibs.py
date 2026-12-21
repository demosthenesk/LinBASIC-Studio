# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The type libraries a project references (Reference=*\\G{GUID}#maj.min#lcid#path#description) that LinBASIC
Studio does not carry in data/vb6/typelibs (Phase 15.1): where the file is, its types as the same JSON document
tools/rea/dump_typelibs.py writes, and a cache of those documents.

Where a library is looked for, in this order:
  * Windows: the registry (HKCR\\TypeLib\\{GUID}\\maj.min\\lcid\\win32 | win64), as VB6 finds it;
  * the path the .vbp gives (on Linux inside the Wine prefix: C:\\ -> $WINEPREFIX/drive_c, letters as they are);
  * Linux: the TypeLib keys of the Wine registry (system.reg), their path inside the prefix as above;
  * the folder of the project, the folders of the project (<project>.lbproj next to the .vbp: [TypeLibs] Folder1=...),
    the folders of LBVC_TYPELIB_PATH (os.pathsep between them; the IDE puts its setting there), the folders of the
    IDE's setting (config.json "typelib_folders": a Make from the command line);
a file is taken only when its GUID is the one of the reference (the user's decision of 28/11/2026: folders both in
the IDE, for all projects, and per project, in a file of LinBASIC Studio, so that the .vbp stays as VB6 writes it)."""
import json
import os
import re

from .typelib import TypeLib, FUNCFLAG, _flags

PFLAGS = {1: "in", 2: "out", 4: "lcid", 8: "retval", 0x10: "optional", 0x20: "hasdefault"}
HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, '..', '..', 'data', 'vb6', 'typelibs')
SRC_ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))


# ---------------------------------------------------------------- the JSON document of a library
SCHEMA = 8      # 2: "sig" of the functions of interfaces (Implements of a library, Phase 15.3); 3: libflags;
                # 4: modules of DLL entries ("dll", "entry"), the offsets of records; 5: the types of an imported
                # library by its index (Win32API.tlb:#174 -> Win32Tlb_Lib.BGRA, issue #2); 6: by its GUID
                # (dwvb_impl.tlb's DWVB.tlb:{GUID} -> DWVBLib.IDWriteFontFileLoader, Phase 20.15); 7: "byref2" of
                # a parameter IFoo ** (Phase 20.20); 8: the bounds of a fixed array of 2 or more dimensions as VB6
                # sees them, the last first (VBD3D11's XMFLOAT3X3 m(0 To 3, 0 To 2), Phase 58)


def raw_type(td, fix):
    """[vt, pointer levels, referenced type or None] of a type: what a vtable call passes"""
    pl = 0
    while td is not None and td.vt == 26:
        pl += 1
        td = td.inner
    if td is None:
        return [24, pl, None]
    if td.vt == 27:
        inner = td.inner
        while inner is not None and inner.vt == 26:
            inner = inner.inner
        return [0x2000 | (inner.vt if inner is not None and inner.vt != 29 else 12), pl, None]
    if td.vt == 29:
        return [29, pl, fix(td.ref)]
    return [td.vt, pl, None]


def lib_doc(lib, short, file, fix=lambda n: n, exports=None):
    """the document data/vb6/typelibs keeps of one library (tools/rea/dump_typelibs.py writes the same)"""
    def tdesc(td):
        return None if td is None else fix(td.vb())
    ptr = 8 if getattr(lib, 'syskind', 1) == 3 else 4

    types = []
    for t in lib.types:
        ty = {"name": t.name, "kind": t.kind, "guid": t.guid, "flags": t.flag_names, "helpcontext": t.helpcontext}
        if t.impl:
            ty["implements"] = [{"name": fix(n), "default": bool(f & 1), "source": bool(f & 2)} for n, f in t.impl]
        if t.alias is not None:
            ty["alias"] = tdesc(t.alias)
        if getattr(t, 'dll', None):               # a module of DLL entries (as Declare: symbols.tlb_declares)
            ty["dll"] = t.dll
        mems = []
        for m in t.members:
            e = {"name": m.name, "memid": m.memid, "kind": m.kind}
            if m.kind == "func":
                e["invoke"] = m.invkind
                e["returns"] = tdesc(m.vb_type())
                e["params"] = [{"name": p.name,
                                "type": tdesc(p.type.inner if p.type.is_ptr() and p.type.inner else p.type),
                                "byref": p.type.is_ptr(), "flags": _flags(p.flags, PFLAGS),
                                **({"byref2": True} if p.type.is_ptr() and p.type.inner and p.type.inner.is_ptr() else {}),
                                **({"default": p.default} if p.default is not None else {})}
                               for p in m.params]
                if m.nopt:                      # cParamsOpt: the last n are optional (Variant); -1: ParamArray
                    e["optcount"] = m.nopt
                if getattr(m, 'dllentry', None):
                    e["entry"] = m.dllentry       # the entry of the module's DLL: a name, or "#ordinal"
                if m.entry not in (None, -1, 0) and exports:
                    e["export"] = exports.get(m.entry, m.entry)
                if m.vtoffset is not None and t.kind == "interface":
                    e["vtoffset"] = m.vtoffset
                if m.vtoffset is not None and m.vtoffset >= 0 and (t.kind == "interface" or (
                        t.kind == "dispatch" and t.flags & 0x40)) and exports is None:
                    # the raw signature (a vtable of an Implements of this interface): vtable slot, return type,
                    # parameters with their PARAMFLAGs
                    e["sig"] = {"slot": m.vtoffset // ptr, "ret": raw_type(m.type, fix),
                                "params": [raw_type(p.type, fix) + [p.flags] for p in m.params]}
            else:
                e["type"] = tdesc(m.type)
                if m.kind == "const":
                    e["value"] = m.value
                elif getattr(m, 'offset', None) is not None and t.kind == "record":
                    e["offset"] = m.offset
            fl = _flags(m.flags or 0, FUNCFLAG)
            if fl:
                e["flags"] = fl
            if m.helpcontext:
                e["helpcontext"] = m.helpcontext
            mems.append(e)
        if mems:
            ty["members"] = mems
        types.append(ty)
    doc = {"library": lib.name, "short": short, "guid": lib.guid, "version": "%d.%d" % lib.version,
           "lcid": lib.lcid, "helpfile": lib.helpfile, "file": file, "types": types}
    if exports is None:
        doc["lbdoc"] = SCHEMA
        doc["libflags"] = getattr(lib, 'libflags', 0)    # LIBFLAG_FCONTROL 2: a library of controls only
    return doc


_KNOWN = None
_LIBS = None


def known_libs():
    """{library GUID (upper): short name} of data/vb6/typelibs"""
    global _LIBS
    if _LIBS is None:
        try:
            index = json.load(open(os.path.join(DATA, 'index.json'), encoding='utf-8'))
        except (OSError, ValueError):
            index = []
        _LIBS = {(e.get('guid') or '').upper(): e['short'] for e in index}
    return _LIBS


def known_guids():
    """{type GUID: 'Library.Type'} and {library GUID (upper): short name} of data/vb6/typelibs"""
    global _KNOWN
    if _KNOWN is None:
        types, libs = {}, dict(known_libs())
        for short in libs.values():
            e = {'short': short}
            try:
                doc = json.load(open(os.path.join(DATA, e['short'] + '.json'), encoding='utf-8'))
            except (OSError, ValueError):
                continue
            for t in doc.get('types', []):
                if t.get('guid'):
                    types[t['guid'].upper()] = f"{doc['library']}.{t['name']}"
        _KNOWN = (types, libs)
    return _KNOWN


_KINDS = None


def known_kind(guid):
    """the kind ('enum', 'interface' ...) of a type of data/vb6/typelibs by its GUID, or None"""
    global _KINDS
    if _KINDS is None:
        _KINDS = {}
        for short in known_libs().values():
            try:
                doc = json.load(open(os.path.join(DATA, short + '.json'), encoding='utf-8'))
            except (OSError, ValueError):
                continue
            for t in doc.get('types', []):
                if t.get('guid'):
                    _KINDS[t['guid'].upper()] = t.get('kind')
                _KINDS[f"{doc.get('library', short)}.{t.get('name')}".upper()] = t.get('kind')   # (by 'Lib.Name' too)
    return _KINDS.get((guid or '').upper())


_LIBIID = None


def known_iid(name):
    """the IID of a type 'Lib.Name' of data/vb6/typelibs (an interface, or the default interface of a coclass:
    ADODB.Connection -> _Connection), or None"""
    global _LIBIID
    if _LIBIID is None:
        _LIBIID = {}
        for short in known_libs().values():
            try:
                doc = json.load(open(os.path.join(DATA, short + '.json'), encoding='utf-8'))
            except (OSError, ValueError):
                continue
            lib = doc.get('library', short)
            byname = {t.get('name', '').lower(): t for t in doc.get('types', [])}
            for t in doc.get('types', []):
                g = None
                if t.get('kind') in ('interface', 'dispatch'):
                    g = t.get('guid')
                elif t.get('kind') == 'coclass':
                    imp = [i for i in t.get('implements', []) if not i.get('source')]
                    imp = [i for i in imp if i.get('default')] or imp
                    d = byname.get(imp[0]['name'].split('.')[-1].lower()) if imp else None
                    g = d.get('guid') if d else None
                if g:
                    _LIBIID[f"{lib}.{t.get('name')}".upper()] = g
    return _LIBIID.get((name or '').upper())


_IMPORTED = {}


def imported_names(base, dirs):
    """(library name, [type names in their order]) of a type library another one imports by its file name (a type by
    its index: Win32API.tlb:#174), found in dirs (the folder of the importing library, the project's ...), or None"""
    for d in dirs:
        if not d:
            continue
        p = ci_join(d, [base])
        if not p or not os.path.isfile(p):
            continue
        key = (os.path.abspath(p), os.path.getmtime(p))
        if key not in _IMPORTED:
            try:
                lb = TypeLib.load(p, 1)
                _IMPORTED[key] = (re.sub(r'\W', '_', lb.name or 'Library'), [t.name for t in lb.types])
            except Exception:                   # noqa: BLE001 - not a type library
                _IMPORTED[key] = None
        if _IMPORTED[key]:
            return _IMPORTED[key]
    return None


_IMPORTED_G = {}


def imported_guids(base, dirs):
    """{GUID: 'Lib.Type'} of a type library another one imports by its file name (dwvb_impl.tlb's
    'DWVB.tlb:{GUID}' of The trick's DirectWrite libraries), found in dirs, or {}"""
    for d in dirs:
        if not d:
            continue
        p = ci_join(d, [base])
        if not p or not os.path.isfile(p):
            continue
        key = (os.path.abspath(p), os.path.getmtime(p))
        if key not in _IMPORTED_G:
            try:
                lb = TypeLib.load(p, 1)
                nm = re.sub(r'\W', '_', lb.name or 'Library')
                _IMPORTED_G[key] = {t.guid.upper(): f"{nm}.{t.name}" for t in lb.types if t.guid}
            except Exception:                   # noqa: BLE001 - not a type library
                _IMPORTED_G[key] = {}
        if _IMPORTED_G[key]:
            return _IMPORTED_G[key]
    return {}


def make_fix(lib, dirs=()):
    """'stdole2.tlb:{GUID}' -> 'stdole.IDispatch' (a type of a library data/vb6 has or of this one); a type of another
    library by its index ('Win32API.tlb:#174' -> 'Win32Tlb_Lib.BGRA', issue #2) when that library is in dirs"""
    types = dict(known_guids()[0])
    for t in lib.types:
        if t.guid:
            types.setdefault(t.guid.upper(), f"{lib.name}.{t.name}")
    ref_re = re.compile(r"[\w.\\]+:(\{[0-9A-Fa-f-]+\})")
    idx_re = re.compile(r"([\w.\\]+):#(\d+)")     # a type of another library by its index (STDOLE2.TLB:#32)

    def by_index(m):
        base = re.split(r"[\\/]", m.group(1))[-1].lower()
        if base.startswith("stdole"):
            names = stdole_names()
            i = int(m.group(2))
            if i < len(names):
                return "stdole." + names[i]
        imp = imported_names(re.split(r"[\\/]", m.group(1))[-1], dirs)
        if imp and int(m.group(2)) < len(imp[1]):
            return f"{imp[0]}.{imp[1][int(m.group(2))]}"
        return m.group(0)

    full_re = re.compile(r"([\w.\\]+):(\{[0-9A-Fa-f-]+\})")

    def by_guid(m):
        g = m.group(2).upper()
        if g in types:
            return types[g]
        other = imported_guids(re.split(r"[\\/]", m.group(1))[-1], dirs)   # a type of another library
        return other.get(g, m.group(0))

    def fix(name):
        if not name:
            return name
        return idx_re.sub(by_index, full_re.sub(by_guid, name))
    return fix


_STDOLE = None


def stdole_names():
    """the names of the types of stdole2.tlb in their order (data/vb6/typelibs/stdole.json)"""
    global _STDOLE
    if _STDOLE is None:
        try:
            with open(os.path.join(DATA, 'stdole.json'), encoding='utf-8') as f:
                _STDOLE = [t['name'] for t in json.load(f)['types']]
        except (OSError, ValueError, KeyError):
            _STDOLE = []
    return _STDOLE


# ---------------------------------------------------------------- finding the file
def wine_prefix():
    """the prefix of Tools > Options (lbvc/wine.py), else WINEPREFIX, else ~/.wine: the one the programs use too"""
    from . import wine
    p = wine.prefix()
    return p if os.path.isdir(os.path.join(p, 'drive_c')) else None


def ci_join(base, parts):
    """base/parts..., each part matched without regard to case (the files of Windows on Linux)"""
    cur = base
    for part in parts:
        if not part:
            continue
        nxt = os.path.join(cur, part)
        if not os.path.exists(nxt):
            try:
                low = part.lower()
                hit = next((n for n in os.listdir(cur) if n.lower() == low), None)
            except OSError:
                hit = None
            if hit is None:
                return None
            nxt = os.path.join(cur, hit)
        cur = nxt
    return cur


def split_index(path):
    """'C:\\...\\msvbvm60.dll\\3' -> ('C:\\...\\msvbvm60.dll', 3): the TYPELIB resource of a file"""
    m = re.match(r'^(.*\.\w+)\\(\d+)$', path.strip())
    return (m.group(1), int(m.group(2))) if m else (path.strip(), 1)


def map_windows_path(path):
    """a path of Windows to one this computer opens (Linux: inside the Wine prefix), or None"""
    if not path:
        return None
    if os.name == 'nt':
        return path if os.path.exists(path) else None
    m = re.match(r'^([A-Za-z]):[\\/](.*)$', path)
    pre = wine_prefix()
    if not m or pre is None:
        return None
    drive = ci_join(pre, ['dosdevices', m.group(1).lower() + ':'])
    base = drive if drive and os.path.isdir(drive) else (os.path.join(pre, 'drive_c')
                                                          if m.group(1).lower() == 'c' else None)
    if base is None:
        return None
    parts = re.split(r'[\\/]+', m.group(2))
    hit = ci_join(base, parts)
    if hit is None and m.group(1).lower() == 'c' and parts and parts[0].lower() == 'windows' and len(parts) > 2 \
            and parts[1].lower() == 'system32':
        hit = ci_join(base, ['windows', 'syswow64'] + parts[2:])    # a 32-bit library of a 64-bit prefix
    return hit


def registry_paths(guid, version, lcid):
    """the paths the registry (Windows) or the Wine registry (Linux) gives for a type library, best first"""
    out = []
    want = version.lower()
    if os.name == 'nt':
        try:
            import winreg
            import struct
            arch = ['win64', 'win32'] if struct.calcsize('P') == 8 else ['win32', 'win64']
            with winreg.OpenKey(winreg.HKEY_CLASSES_ROOT, f"TypeLib\\{guid}") as k:
                vers = []
                i = 0
                while True:
                    try:
                        vers.append(winreg.EnumKey(k, i))
                    except OSError:
                        break
                    i += 1
                vers.sort(key=lambda v: (v.lower() != want, [-int(x, 16) if re.fullmatch(r'[0-9a-fA-F]+', x) else 0
                                                              for x in v.split('.')]))
                for v in vers:
                    for lc in (lcid, '0', '9', '409'):
                        for a in arch:
                            try:
                                out.append(winreg.QueryValue(k, f"{v}\\{lc}\\{a}"))
                            except OSError:
                                pass
        except OSError:
            pass
        return out
    text = wine_registry()
    if text is None:
        return out
    key = f"[software\\\\classes\\\\typelib\\\\{guid.lower()}\\\\"
    hits = []
    low = text.lower()
    pos = 0
    while True:
        i = low.find(key, pos)
        if i < 0:
            break
        end = text.find('\n', i)
        head = text[i:end]
        m = re.match(r'\[Software\\\\Classes\\\\TypeLib\\\\[^\\]+\\\\([^\\]+)\\\\([^\\]+)\\\\(win32|win64)\]', head, re.I)
        nxt = text.find('\n[', end)
        body = text[end:nxt if nxt > 0 else len(text)]
        v = re.search(r'^@="(.*)"\s*$', body, re.M)
        if m and v:
            hits.append((m.group(1).lower() != want, m.group(1), v.group(1).replace('\\\\', '\\')))
        pos = end
    hits.sort()
    return [h[2] for h in hits]


_WREG = {}


def wine_registry():
    """the text of system.reg of the Wine prefix (read once), or None"""
    pre = wine_prefix()
    if pre is None:
        return None
    if pre not in _WREG:
        try:
            _WREG[pre] = open(os.path.join(pre, 'system.reg'), encoding='utf-8', errors='replace').read()
        except OSError:
            _WREG[pre] = None
    return _WREG[pre]


def config_file():
    """config.json of the IDE (the same folder as components.json of driver.registry_path)"""
    if os.path.exists(os.path.join(SRC_ROOT, 'portable.ini')):
        return os.path.join(SRC_ROOT, 'settings', 'config.json')
    if os.name == 'nt':
        base = os.environ.get('APPDATA') or os.path.expanduser('~')
    else:
        base = os.environ.get('XDG_CONFIG_HOME') or os.path.join(os.path.expanduser('~'), '.config')
    return os.path.join(base, 'linbasic-studio', 'config.json')


def global_folders():
    """the folders of type libraries the IDE's setting names (Tools > Options), for all projects"""
    try:
        v = json.load(open(config_file(), encoding='utf-8')).get('typelib_folders', [])
        return [d for d in v if isinstance(d, str) and d]
    except (OSError, ValueError, AttributeError):
        return []


def settings_path(vbp):
    return os.path.splitext(os.path.abspath(vbp))[0] + '.lbproj'


def project_folders(vbp):
    """the folders of type libraries of one project: <project>.lbproj, [TypeLibs] Folder1=... (relative to the
    folder of the .vbp, or absolute)"""
    if not vbp:
        return []
    out, sec = [], None
    try:
        lines = open(settings_path(vbp), encoding='utf-8-sig').read().splitlines()
    except OSError:
        return []
    base = os.path.dirname(os.path.abspath(vbp))
    for line in lines:
        line = line.strip()
        if not line or line.startswith(';'):
            continue
        if line.startswith('[') and line.endswith(']'):
            sec = line[1:-1].strip().lower()
            continue
        k, _, v = line.partition('=')
        if sec == 'typelibs' and k.strip().lower().startswith('folder') and v.strip():
            d = os.path.expanduser(v.strip())
            out.append(d if os.path.isabs(d) else os.path.normpath(os.path.join(base, d)))
    return out


def save_project_folders(vbp, folders):
    """writes [TypeLibs] of <project>.lbproj (the other sections stay)"""
    path = settings_path(vbp)
    keep, sec = [], None
    try:
        for line in open(path, encoding='utf-8-sig').read().splitlines():
            s = line.strip()
            if s.startswith('[') and s.endswith(']'):
                sec = s[1:-1].strip().lower()
            if sec != 'typelibs':
                keep.append(line)
    except OSError:
        pass
    while keep and not keep[-1].strip():
        keep.pop()
    base = os.path.dirname(os.path.abspath(vbp))
    out = keep + ([''] if keep else [])
    if folders:
        out.append('[TypeLibs]')
        for i, d in enumerate(folders, 1):
            try:
                rel = os.path.relpath(d, base)
            except ValueError:                  # another drive (Windows)
                rel = d
            out.append(f"Folder{i}={rel if not rel.startswith('..' + os.sep + '..') else d}")
    if not [x for x in out if x.strip()]:
        if os.path.exists(path):
            os.remove(path)
        return
    with open(path, 'w', encoding='utf-8', newline='\r\n') as f:
        f.write('\n'.join(out) + '\n')


def extra_dirs(vbp=None, ide_folders=None):
    """the folders a library is looked for in, after the registry and the path of the .vbp"""
    out = project_folders(vbp)
    out += [d for d in os.environ.get('LBVC_TYPELIB_PATH', '').split(os.pathsep) if d]
    out += global_folders() if ide_folders is None else list(ide_folders)
    seen, res = set(), []
    for d in out:
        k = os.path.normcase(os.path.abspath(d))
        if k not in seen:
            seen.add(k)
            res.append(d)
    return res


def find_typelib(ref, project_dir=None, vbp=None, ide_folders=None):
    """(path, resource index, TypeLib) of a reference, or None"""
    guid = (ref.guid or '').upper()
    tried = set()

    def attempt(p, idx):
        if not p or (p, idx) in tried or not os.path.isfile(p):
            return None
        tried.add((p, idx))
        try:
            lib = TypeLib.load(p, idx)
        except Exception:                       # noqa: BLE001 - not a type library, or not that one
            return None
        return (p, idx, lib) if (lib.guid or '').upper() == guid else None

    wpath, widx = split_index(ref.path or '')
    for rp in registry_paths(ref.guid, ref.version, ref.lcid or '0'):
        p, idx = split_index(rp)
        hit = attempt(p if os.name == 'nt' else map_windows_path(p), idx)
        if hit:
            return hit
    hit = attempt(map_windows_path(wpath), widx)
    if hit:
        return hit
    if wpath and os.path.isabs(wpath):         # a path of this computer (References > Browse on Linux)
        hit = attempt(wpath, widx)
        if hit:
            return hit
    if wpath and project_dir and not re.match(r'^([A-Za-z]:|[\\/])', wpath):   # ..\lib\x.tlb: from the project
        hit = attempt(ci_join(project_dir, [x for x in re.split(r'[\\/]', wpath) if x]), widx)
        if hit:
            return hit
    base = re.split(r'[\\/]', wpath)[-1] if wpath else ''
    if base:
        for d in ([project_dir] if project_dir else []) + extra_dirs(vbp, ide_folders):
            hit = attempt(ci_join(d, [base]), widx)
            if hit:
                return hit
        # the same library (its GUID) elsewhere in the project's tree - VB6 finds it by the registry of the computer
        # it was made on (wqweto's VbVncServer: ..\..\..\Dreem\1.5\Bin\VBD3D11.tlb, the file in lib\VBD3D11\typelib).
        # Only when the compiler looks (no folders of the IDE): the References dialog says MISSING until the
        # project's folders name it, as VB6's (tests/ide t_refs15)
        if project_dir and ide_folders is None:
            hit = _tree_search(os.path.dirname(os.path.dirname(os.path.abspath(project_dir))), base.lower(), widx,
                               attempt)
            if hit:
                return hit
    return None


def _tree_search(root, base, idx, attempt, limit=20000):
    seen = 0
    for d, dirs, files in os.walk(root):
        dirs[:] = [x for x in dirs if not x.startswith('.') and x.lower() not in ('node_modules', '__pycache__')]
        for f in files:
            seen += 1
            if f.lower() == base:
                hit = attempt(os.path.join(d, f), idx)
                if hit:
                    return hit
        if seen > limit:
            break
    return None


# ---------------------------------------------------------------- the cache
def cache_root():
    p = os.environ.get('LBVC_TYPELIB_CACHE')
    if p:
        return p
    if os.path.exists(os.path.join(SRC_ROOT, 'portable.ini')):
        return os.path.join(SRC_ROOT, 'settings', 'cache', 'typelibs')
    if os.name == 'nt':
        base = os.path.join(os.environ.get('LOCALAPPDATA') or os.path.expanduser('~'), 'linbasic-studio', 'cache')
    else:
        base = os.path.join(os.environ.get('XDG_CACHE_HOME') or os.path.join(os.path.expanduser('~'), '.cache'),
                            'linbasic-studio')
    return os.path.join(base, 'typelibs')


def load_reference(ref, project_dir=None, vbp=None, ide_folders=None):
    """the JSON document of a referenced library (from the cache when its file has not changed), or None"""
    hit = find_typelib(ref, project_dir, vbp, ide_folders)
    if hit is None:
        return None
    path, idx, lib = hit
    st = os.stat(path)
    stamp = {'path': os.path.abspath(path), 'index': idx, 'size': st.st_size, 'mtime': int(st.st_mtime)}
    cf = os.path.join(cache_root(), f"{lib.guid.strip('{}')}-{lib.version[0]}.{lib.version[1]}-{idx}.json")
    try:
        doc = json.load(open(cf, encoding='utf-8'))
        if doc.get('source') == stamp and doc.get('lbdoc') == SCHEMA:
            return doc
    except (OSError, ValueError):
        pass
    short = re.sub(r'\W', '_', lib.name or 'Library')
    doc = lib_doc(lib, short, os.path.basename(path), make_fix(lib, [os.path.dirname(os.path.abspath(path)),
                                                                     project_dir] + extra_dirs(vbp, ide_folders)))
    doc['source'] = stamp
    try:
        os.makedirs(os.path.dirname(cf), exist_ok=True)
        with open(cf + '.tmp', 'w', encoding='utf-8') as f:
            json.dump(doc, f, ensure_ascii=False, indent=1, default=str)
        os.replace(cf + '.tmp', cf)
    except OSError:
        pass                                    # no cache this time: the document is still good
    return doc


# ---------------------------------------------------------------- what Project > References lists
def registered_typelibs():
    """[{guid, version, lcid, description, path}] the registry knows (Windows), or the Wine registry (Linux)"""
    out = []
    if os.name == 'nt':
        try:
            import winreg
            import struct
            arch = ['win64', 'win32'] if struct.calcsize('P') == 8 else ['win32', 'win64']

            def subkeys(k):
                i = 0
                while True:
                    try:
                        yield winreg.EnumKey(k, i)
                    except OSError:
                        return
                    i += 1
            with winreg.OpenKey(winreg.HKEY_CLASSES_ROOT, "TypeLib") as root:
                for g in list(subkeys(root)):
                    try:
                        with winreg.OpenKey(root, g) as kg:
                            for v in list(subkeys(kg)):
                                try:
                                    desc = winreg.QueryValue(kg, v)
                                except OSError:
                                    desc = ''
                                with winreg.OpenKey(kg, v) as kv:
                                    for lc in list(subkeys(kv)):
                                        if not re.fullmatch(r'[0-9a-fA-F]+', lc):
                                            continue
                                        for a in arch:
                                            try:
                                                path = winreg.QueryValue(kv, f"{lc}\\{a}")
                                            except OSError:
                                                continue
                                            out.append({'guid': g.upper(), 'version': v, 'lcid': lc,
                                                        'description': desc, 'path': path})
                                            break
                    except OSError:
                        continue
        except OSError:
            pass
        return out
    text = wine_registry()
    if not text:
        return out
    descs = {}
    for m in re.finditer(r'^\[Software\\\\Classes\\\\Typelib\\\\(\{[^}\\]+\})\\\\([^\\\]]+)\][^\n]*\n((?:(?!\[).*\n)*)',
                         text, re.I | re.M):
        v = re.search(r'^@="(.*)"\s*$', m.group(3), re.M)
        descs[(m.group(1).upper(), m.group(2))] = v.group(1) if v else ''
    seen = set()
    for m in re.finditer(r'^\[Software\\\\Classes\\\\Typelib\\\\(\{[^}\\]+\})\\\\([^\\\]]+)\\\\([0-9a-fA-F]+)\\\\'
                         r'(win32|win64)\][^\n]*\n((?:(?!\[).*\n)*)', text, re.I | re.M):
        v = re.search(r'^@="(.*)"\s*$', m.group(5), re.M)
        key = (m.group(1).upper(), m.group(2))
        if not v or key in seen:
            continue
        seen.add(key)
        out.append({'guid': key[0], 'version': key[1], 'lcid': m.group(3), 'description': descs.get(key, ''),
                    'path': v.group(1).replace('\\\\', '\\')})
    return out


_FOLDER_LIBS = {}


def folder_typelibs(folders):
    """[{guid, version, lcid, description, path}] of the type libraries in folders (.tlb .olb .dll .ocx .exe)"""
    out = []
    for d in folders:
        try:
            names = sorted(os.listdir(d))
        except OSError:
            continue
        for n in names:
            if os.path.splitext(n)[1].lower() not in ('.tlb', '.olb', '.dll', '.ocx', '.exe'):
                continue
            p = os.path.join(d, n)
            try:
                st = os.stat(p)
            except OSError:
                continue
            key = (p, st.st_size, int(st.st_mtime))
            if key not in _FOLDER_LIBS:
                try:
                    lib = TypeLib.load(p)
                    _FOLDER_LIBS[key] = {'guid': (lib.guid or '').upper(),
                                         'version': '%x.%x' % lib.version, 'lcid': '0',
                                         'description': lib.helpstring or lib.name, 'path': p, 'name': lib.name}
                except Exception:               # noqa: BLE001 - not a type library
                    _FOLDER_LIBS[key] = None
            if _FOLDER_LIBS[key] is not None:
                out.append(_FOLDER_LIBS[key])
    return out


def reference_line(guid, version, lcid, path, description):
    """Reference=*\\G{GUID}#maj.min#lcid#path#description, as VB6 writes it"""
    return f"*\\G{guid}#{version}#{lcid or '0'}#{path}#{description}"
