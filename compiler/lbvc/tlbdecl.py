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
         'decimal': 'Variant', 'lpstr': 'String', 'lpwstr': 'String',
         'longlong': 'LongLong', 'ulonglong': 'LongLong'}   # (VT_I8 / VT_UI8: LARGE_INTEGER of wicvb.tlb, Phase 20.14)
# the DLLs whose module procedures the runtime gives itself (vb_api_hook): an [out, retval] last parameter is the value
# of the Function (DirectX 8's NewBuffer, GetStringFromBuffer), as VB6 shows them
OWN_DLLS = {'dx8vb.dll', 'dx7vb.dll'}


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
        if '.' in tname and k is None:          # stdole.OLE_COLOR: an alias of another library (a Long)
            try:
                from .symbols import ext_type
                _, x = ext_type(low)
            except Exception:                   # noqa: BLE001
                x = None
            if x is not None and x['kind'] == 'alias' and x.get('alias'):
                return self.vb(x['alias'], field)
            if low in ('stdole.ole_color', 'stdole.ole_handle', 'stdole.ole_xpos_pixels', 'stdole.ole_ypos_pixels'):
                return ('Long', False)
        if field and k in ('interface', 'dispatch') and '.' not in tname and \
                low not in ('iunknown', 'idispatch'):
            # a field of a record that is an interface of this library (DWRITE_GLYPH_RUN.fontFace As IDWriteFontFace
            # of dwvb.tlb): typed as VB6 shows it, so that glyphRun.fontFace.GetGlyphRunOutline is early bound
            return (f"{self.lib}.{tname}", False)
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
            if any(int(a) > int(b) for a, b in re.findall(r'(-?\d+) To (-?\d+)', am.group(2))):
                return None                     # a C array of no elements (abData[] of MSHTML): no Type, as VB6 has
                                                # nothing for it (robot p48: "range has no values")
        v = lb.vb(ty, field=True)
        if v is None and isinstance(ty, str) and lb.kind_of(ty) == 'union' and not dims:
            n = _rec_size(lb, ty)               # a union (PROPVARIANT of wicvb.tlb): its bytes, VB has no union
            if n:
                nm = re.sub(r'\W', '_', m['name'] or 'x')
                nm = 'u' + nm.lstrip('_') if nm.startswith('_') else nm   # (__MIDL_0005: no name of VB)
                lines.append(f"    {nm}(0 To {n - 1}) As Byte")
                continue
        if v is None:
            return None                         # a field VB has no type for: no Type (VB6 cannot use it either)
        nm = re.sub(r'\W', '_', m['name'] or 'x')
        if v[0].endswith('()'):                 # a SAFEARRAY: a dynamic array of the Type (DIACTIONFORMAT.ActionArray)
            if dims:
                return None
            nm, v = nm + '()', (v[0][:-2], v[1])
        # a field named as a keyword (D3DLIGHT8.Type of DirectX 8): [Type], so that light.Type is the field, as VB6
        lines.append(f"    {'[' + nm + ']' if nm.upper() in KEYWORDS else nm}{dims} As {v[0]}")
    if len(lines) == 1:
        return None                             # no fields (a C bit field: DWRITE_SHAPING_TEXT_PROPERTIES of dwvb.tlb)
    lines.append("End Type")
    return lines


def _declare(lb, t, m):
    """the Declare of a function of a module, and the names of its wide parameters; None: not expressible"""
    entry = m.get('entry') or m['name']
    params, wide, used = [], set(), set()
    ps = m.get('params', [])
    if ps and 'retval' in (ps[-1].get('flags') or []) and str(t.get('dll', '')).lower() not in OWN_DLLS:
        return _retval_declare(lb, t, m)
    if ret_record(lb, m):
        return _record_ret_declare(lb, t, m)
    # [optional] / [defaultvalue] only at the end count, as VB6 calls the function (win.tlb of WinApiTlb: an optional
    # parameter before ones that are not)
    last_req = max([i for i, p in enumerate(ps) if not {'optional', 'hasdefault', 'retval', 'lcid'} &
                    set(p.get('flags') or [])] or [-1])
    for i, p in enumerate(ps):
        fl = p.get('flags') or []
        if i < last_req:
            fl = [f for f in fl if f not in ('optional', 'hasdefault')]
        if 'retval' in fl and i == len(ps) - 1 and str(t.get('dll', '')).lower() in OWN_DLLS:
            continue                            # (a library of the runtime: the value of the Function, NewBuffer)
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
        elif byref and (k in ('interface', 'dispatch', 'coclass') or
                        str(ty).lower().split('.')[-1] in ('iunknown', 'idispatch')):
            # IFoo *, IUnknown * (stdole's: oleexp's SHGetIDListFromObject(pUnk) - ByRef passed an IUnknown ** and
            # shell32 crashed): the object; IFoo ** ([out]: oleexp's SHCreateShellItemArrayFromIDLists(cidl, rgpidl,
            # ppsiItemArray)): the variable, ByRef, as VB6 shows it
            s = f"{name} As {vt}" if p.get('byref2') else f"ByVal {name} As Object"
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


_SIZES = {'Byte': 1, 'Integer': 2, 'Boolean': 2, 'Long': 4, 'Single': 4, 'Double': 8, 'Currency': 8, 'Date': 8,
          'LongLong': 8, 'String': 4, 'Object': 4}


def _rec_size(lb, name, depth=0):
    """the size of a record of the library in 32-bit Windows (fields aligned to their size up to 4), or None"""
    t = lb.types.get(name.rpartition('.')[2].lower())
    if t is None or t['kind'] not in ('record', 'union') or depth > 8:
        return None
    union = t['kind'] == 'union'
    off = al = 0
    for m in t.get('members', []):
        if m['kind'] != 'var':
            continue
        ty, n = m.get('type') or '', 1
        am = re.fullmatch(r'(.+?)\(((?:-?\d+ To -?\d+,?)+)\)', ty)
        if am:
            ty = am.group(1)
            for lo, hi in re.findall(r'(-?\d+) To (-?\d+)', am.group(2)):
                n *= int(hi) - int(lo) + 1
        v = lb.vb(ty, field=True)
        if v is None and lb.kind_of(ty) == 'union':
            v = ('Byte', False)
        if v is None and ty.lower() in ('lpstr', 'lpwstr', 'void', 'iunknown', 'idispatch') or \
                v is None and lb.kind_of(ty) in ('interface', 'dispatch', 'coclass'):
            v = ('Long', False)                 # (a pointer in a union)
        if v is None:
            if union:
                continue
            return None
        if lb.kind_of(ty) in ('record', 'union'):
            one = _rec_size(lb, ty, depth + 1)
            if one is None or (union and one > 8):
                # (in a union of a type library a pointer to a record shows as the record - CAH's LARGE_INTEGER *,
                # PROPVARIANT's GUID *: what is more than 8 bytes there is taken as such a pointer)
                if union:
                    continue
                return None
            a = 4
        else:
            one = _SIZES.get(v[0], 4 if '.' in v[0] else None)   # (an interface field: a pointer)
            if one is None:
                return None
            a = min(one, 4)
        al = max(al, a)
        off = max(off, one * n) if union else (off + a - 1) // a * a + one * n
    return (off + al - 1) // al * al if al else 0


def ret_record(lb, m):
    """the record a function of a module returns by value (D2D1ConvertColorSpace of The trick's D2DVB.tlb), or None"""
    ret = m.get('returns')
    return ret if isinstance(ret, str) and lb.kind_of(ret) == 'record' else None


def _record_ret_declare(lb, t, m):
    """a function of a DLL that returns a record by value: Windows passes the address of the result first (stdcall:
    the function takes it off the stack too; x64: in RCX) - a Declare Sub with that parameter, and ':recret:<Type>'
    tells cgen to give the record as the Function's value. A record of 1, 2, 4 or 8 bytes comes back in registers:
    not here"""
    rec = ret_record(lb, m)
    size = _rec_size(lb, rec)
    if size is None or size in (1, 2, 4, 8):
        return None
    d = _declare(lb, t, dict(m, returns='void', params=[{'name': 'LbRet', 'type': rec, 'byref': True, 'flags': []}]
                             + list(m.get('params', []))))
    if d is None:
        return None
    return d[0], set(d[1] or ()) | {f':recret:{rec.rpartition(".")[2]}'}


def _retval_declare(lb, t, m):
    """a function of a DLL whose last parameter is [out, retval] (oleexp's OleTranslateColor, SHGetDesktopFolder): VB6
    shows it as a Function of that value and raises the HRESULT when it fails. The Declare leaves the parameter out
    and gives its type; ':retval:<type>' among its wide names tells cgen to pass the slot and check the HRESULT"""
    ps = m.get('params', [])
    rty = ps[-1].get('type') or ''
    rv = lb.vb(rty)
    kind = lb.kind_of(rty) if isinstance(rty, str) else None
    if rv is None or rv[0] in ('Variant', 'String') or rv[0].endswith('()'):
        return None                             # (a Variant or a BSTR of the DLL: not here)
    if kind == 'record':                        # IIDFromString(sz) As VBGUID (wqweto's VBD3D11.tlb, SevenZip.tlb):
        rt_name, mark = rv[0], 'rec:' + rv[0]   # the record in VB6's layout, made and read back by the runtime
    elif rv[0] == 'Object':                       # IShellFolder of SHGetDesktopFolder: the interface of the library
        rt_name = rty if kind in ('interface', 'dispatch', 'coclass') and rty.lower() not in ('iunknown', 'idispatch') \
            else 'Object'
        mark = 'Object'
    else:
        rt_name = mark = rv[0]
    d = _declare(lb, t, dict(m, params=ps[:-1], returns='void'))
    if d is None:
        return None
    decl = re.sub(r'^Public Declare Sub ', 'Public Declare Function ', d[0]) + f" As {rt_name}"
    return decl, set(d[1] or ()) | {f':retval:{mark}'}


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
            out.append((name, '\n'.join(recs), {}, doc['library']))
        for t in doc.get('types', []):
            if t['kind'] != 'module' or not t.get('dll'):
                continue
            lines, wides, lets = [], {}, []
            for m in t.get('members', []):
                if m['kind'] == 'func' and m.get('invoke') in ('let', 'set') and m.get('params'):
                    lets.append(m)              # [propput] of a module: after the [propget] of the same name
                    continue
                if m['kind'] != 'func' or m['name'].lower() in seen_procs:
                    continue
                d = _declare(lb, t, m)
                if d is None:
                    continue
                seen_procs.add(m['name'].lower())
                lines.append(d[0])
                if d[1]:
                    wides[m['name'].lower()] = d[1]
            for m in lets:
                # MemLong(Address) = v, ObjectPtr(o) = p of the VBVM60 module of SimplyVBUnitType.tlb ([propput,
                # entry("PutMem4")]): a hidden Declare Sub with the value last; ':let:<it>' on the Function of that
                # name tells cgen to call it for an assignment (wqweto's VbYogaTests)
                g = m['name'].lower()
                if g not in wides and not any(re.match(rf'Public Declare \w+ {re.escape(m["name"])} ', x, re.I)
                                              for x in lines):
                    continue
                ln = _ident('LbLet_' + m['name'], taken | seen_procs)
                d = _declare(lb, t, dict(m, name=ln, returns='void'))
                if d is None:
                    continue
                seen_procs.add(ln.lower())
                lines.append(d[0])
                if d[1]:
                    wides[ln.lower()] = d[1]
                wides[g] = set(wides.get(g) or ()) | {':let:' + ln}
            if not lines:
                continue
            name = t['name'] if t['name'].lower() not in taken and t['name'].upper() not in KEYWORDS else \
                _ident('LbTlb_' + t['name'], taken)
            taken.add(name.lower())
            out.append((name, '\n'.join(lines) + '\n', wides, doc['library']))
    return out
