# LinBASIC Studio - lbvc: the records and the modules of DLL entries of referenced type libraries (Phase 15.3)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""A type library can carry what a program would otherwise declare itself: records (Type) and modules whose functions
are entries of DLLs (win.tlb, olelib.tlb, the API type libraries of VB6 programs). VB6 lets the program use them as
its own Types and Declares (GetTickCount, Kernel.GetTickCount, Dim r As RECT, As Lib.RECT).

They become hidden modules of VB source the compiler reads as any other: a Public Type for each record and a
Public Declare for each function (Lib "<the module's DLL>" Alias "<its entry>"), with the parameters as VB6 passes
them: [in] LPSTR a ByVal String (ANSI), [in] LPWSTR a ByVal String passed as it is (Unicode: StrPtr; the parameter
gets .wide), a pointer to a record or a number ByRef, IFoo * an object ByVal. What the project declares itself
(a Declare, a Type or a procedure of the same name) is the project's: VB6 takes the project's names first."""
import re

from .lexer import KEYWORDS

PLAIN = {'integer': 'Integer', 'long': 'Long', 'single': 'Single', 'double': 'Double', 'currency': 'Currency',
         'date': 'Date', 'string': 'String', 'boolean': 'Boolean', 'variant': 'Variant', 'byte': 'Byte',
         'object': 'Object', 'iunknown': 'Object', 'idispatch': 'Object', 'scode': 'Long', 'hresult': 'Long',
         'ushort': 'Integer', 'ulong': 'Long', 'sbyte': 'Byte', 'longptr': 'Long', 'ulongptr': 'Long',
         'decimal': 'Variant', 'lpstr': 'String', 'lpwstr': 'String'}


def _ident(name, taken=()):
    n = re.sub(r'\W', '_', name or 'x')
    if n.upper() in KEYWORDS or n.lower() in taken:
        n += '_'
    return n


class _Lib:
    def __init__(self, doc):
        self.doc = doc
        self.lib = doc['library']
        self.types = {t['name'].lower(): t for t in doc.get('types', [])}

    def kind_of(self, name):
        """the kind of a type this library has ('record', 'enum', 'interface' ...), or None"""
        short = name.rpartition('.')[2].lower()
        lib = name.rpartition('.')[0].lower()
        if lib and lib != self.lib.lower():
            try:                                # a type of another referenced library (Win32Tlb_Lib.BGRA, issue #2)
                from .symbols import ext_type
                _, t = ext_type(name.lower())
            except Exception:                   # noqa: BLE001 - the libraries are not registered (yet)
                t = None
            if t is not None and t['kind'] == 'alias':
                return None
            if t is None:                       # an Enum of VB's own libraries (VBA.VbCompareMethod)
                try:
                    from .symbols import lib_enums
                    if short in lib_enums():
                        return 'enum'
                except Exception:               # noqa: BLE001
                    pass
            return t['kind'] if t else None
        t = self.types.get(short)
        return t['kind'] if t else None

    def vb(self, tname, field=False):
        """(VB type, wide) of a type of the document; None: VB has nothing for it"""
        if tname is None:
            return None
        if isinstance(tname, list):             # (an array of the raw form: not in these documents)
            return None
        m = re.fullmatch(r'(.+?)\((.*)\)', tname)
        if m and m.group(2) == '':              # SAFEARRAY(T): T()
            inner = self.vb(m.group(1))
            return (inner[0] + '()', False) if inner else None
        low = tname.lower()
        if low in ('lpstr', 'lpwstr') and field:
            return ('Long', False)              # a pointer to characters inside a record
        if low in PLAIN:
            return (PLAIN[low], low == 'lpwstr')
        k = self.kind_of(tname)
        if k == 'record':
            return (tname.rpartition('.')[2], False)
        if k in ('enum',):
            return ('Long', False)
        if k == 'alias':
            t = self.types[tname.rpartition('.')[2].lower()]
            return self.vb(t.get('alias'), field)
        if k in ('interface', 'dispatch', 'coclass') or '.' in tname:
            return ('Object', False)
        return None


def _record(lb, t, taken):
    lines = [f"Public Type {t['name']}"]
    for m in t.get('members', []):
        if m['kind'] != 'var':
            continue
        ty = m.get('type')
        dims = ''
        am = re.fullmatch(r'(.+?)\(((?:-?\d+ To -?\d+,?)+)\)', ty or '')
        if am:                                  # a C array: name(lo To hi) As T
            ty, dims = am.group(1), '(' + am.group(2) + ')'
        v = lb.vb(ty, field=True)
        if v is None or v[0].endswith('()'):
            return None                         # a field VB has no type for: no Type (VB6 cannot use it either)
        lines.append(f"    {_ident(m['name'])}{dims} As {v[0]}")
    lines.append("End Type")
    return lines


def _declare(lb, t, m):
    """the Declare of a function of a module, and the names of its wide parameters; None: not expressible"""
    entry = m.get('entry') or m['name']
    params, wide, used = [], set(), set()
    for i, p in enumerate(m.get('params', [])):
        fl = p.get('flags') or []
        if 'retval' in fl or 'lcid' in fl:
            return None
        ty, byref = p.get('type'), p.get('byref')
        if isinstance(ty, str) and ty.lower() == 'void' and byref:
            name = _ident(p.get('name') or f"p{i + 1}", used)   # void *: As Any, as VB6 shows it
            used.add(name.lower())
            s = f"{name} As Any"
            if 'optional' in fl:
                s = 'Optional ' + s
            params.append(s)
            continue
        v = lb.vb(ty)
        if v is None:
            return None
        vt, w = v
        name = _ident(p.get('name') or f"p{i + 1}", used)
        used.add(name.lower())
        k = lb.kind_of(ty) if isinstance(ty, str) else None
        if vt.endswith('()'):
            s = f"{name}() As {vt[:-2]}"
        elif ty and ty.lower() in ('lpstr', 'lpwstr') and not byref:
            s = f"ByVal {name} As String"
            if w:
                wide.add(name.lower())
        elif ty and ty.lower() == 'string':     # a BSTR: as it is (Unicode), not the ANSI of a Declare (VB6)
            s = f"{'' if byref else 'ByVal '}{name} As String"
            wide.add(name.lower() + ':bstr')
        elif byref and k in ('interface', 'dispatch', 'coclass'):
            s = f"ByVal {name} As Object"       # IFoo *: the object
        elif byref or k == 'record':
            s = f"{name} As {vt}"
        else:
            s = f"ByVal {name} As {vt}"
        if 'optional' in fl or 'hasdefault' in fl:
            d = p.get('default')
            s = 'Optional ' + s + (f" = {d!r}" if isinstance(d, (int, float)) and not isinstance(d, bool) else
                                   f' = "{d}"' if isinstance(d, str) and '"' not in d else '')
        params.append(s)
    ret = m.get('returns')
    sub = ret is None or str(ret).lower() in ('void',)
    if not sub:
        rv = lb.vb(ret)
        if rv is None or rv[0].endswith('()') or lb.kind_of(ret) == 'record':
            return None
    head = f'Public Declare {"Sub" if sub else "Function"} {m["name"]} Lib "{t["dll"]}" Alias "{entry}" '
    return head + f"({', '.join(params)})" + ("" if sub else f" As {lb.vb(ret)[0]}"), wide


def sources(docs, project_texts, module_names):
    """[(module name, VB source, {procedure (lower): {wide parameters (lower)}})] for the referenced libraries
    (docs: in the order of the references); the names the project declares itself are left to the project"""
    # VB6 keeps the names of types (Type, Enum, classes) apart from those of procedures: a project's Function BGRA
    # does not hide the BGRA record of a type library (issue #2: Win32API.tlb and BaseEx.bas)
    # A Private Type / Function of a module hides the library's name in that module only: the library keeps its own
    # (fafalone: a Private Type BITMAPINFOHEADER of a module, and oleexp.tlb's BITMAPINFOHEADER in its interfaces)
    own_types, own_procs = set(), set()
    for text in project_texts:
        for vis, kw, n in re.findall(r'(?im)^\s*(?:(public|private|global|friend)\s+)?(?:static\s+)?'
                                     r'(?:declare\s+)?(sub|function|type|enum)\s+(\w+)', text):
            if vis.lower() == 'private':
                continue
            (own_types if kw.lower() in ('type', 'enum') else own_procs).add(n.lower())
    taken = {n.lower() for n in module_names}
    seen = set(own_types)                       # the records
    seen_procs = set(own_procs)                 # the functions of the modules
    out = []
    for doc in docs:
        lb = _Lib(doc)
        recs = []
        for t in doc.get('types', []):
            if t['kind'] == 'record' and t['name'].lower() not in seen:
                r = _record(lb, t, seen)
                if r:
                    seen.add(t['name'].lower())
                    recs += r + ['']
        if recs:
            name = _ident('LbTlbTypes_' + doc['library'], taken)
            taken.add(name.lower())
            out.append((name, '\n'.join(recs), {}))
        for t in doc.get('types', []):
            if t['kind'] != 'module' or not t.get('dll'):
                continue
            lines, wides = [], {}
            for m in t.get('members', []):
                if m['kind'] != 'func' or m['name'].lower() in seen_procs:
                    continue
                d = _declare(lb, t, m)
                if d is None:
                    continue
                seen_procs.add(m['name'].lower())
                lines.append(d[0])
                if d[1]:
                    wides[m['name'].lower()] = d[1]
            if not lines:
                continue
            name = t['name'] if t['name'].lower() not in taken and t['name'].upper() not in KEYWORDS else \
                _ident('LbTlb_' + t['name'], taken)
            taken.add(name.lower())
            out.append((name, '\n'.join(lines) + '\n', wides))
    return out
