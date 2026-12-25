"""tlbwrite.py - writes a type library in the MSFT format (what MIDL, VB6 and oleaut32's ICreateTypeLib2 write), for the
COM servers LinBASIC Studio makes (Phase 21: ActiveX DLL / EXE / Control). The reader of the same format is typelib.py.

The layout follows what VB6 writes for an ActiveX project (oracle VB-TESTS/DEV-21/axdll, LbSrv1.dll): a dual
dispinterface _Class for each public class, a dispinterface __Class for its events, a coclass, the public Enums
and Types; names hashed as oleaut32's LHashValOfNameSysA hashes them (the Latin table of lcid 0x409), the GUID and name
hash tables, the type descriptions, default values and member tables in the places oleaut32 reads them from.

The description it takes (all names as they should appear; GUIDs as '{...}' strings):

    lib = TypeLibDesc(name, guid, version=(1, 0), helpstring='', lcid=0x409, syskind=1, flags=0)
    lib.types: TypeDesc entries made with lib.dispatch(...), lib.coclass(...), lib.enum(...), lib.record(...)

Types of members and parameters: 'i2' 'i4' 'r4' 'r8' 'cy' 'date' 'bstr' 'dispatch' 'error' 'bool' 'variant' 'unknown'
'ui1' 'i8' 'hresult' 'void' (simple), ('ptr', t), ('array', t) (a SAFEARRAY), ('user', 'TypeName') (a type of the
library), ('import', 'IDispatch' | 'IUnknown') (stdole2).
Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception."""
import struct
import uuid

# VARTYPEs
VT = {'empty': 0, 'null': 1, 'i2': 2, 'i4': 3, 'r4': 4, 'r8': 5, 'cy': 6, 'date': 7, 'bstr': 8, 'dispatch': 9, 'error': 10,
      'bool': 11, 'variant': 12, 'unknown': 13, 'decimal': 14, 'i1': 16, 'ui1': 17, 'ui2': 18, 'ui4': 19, 'i8': 20,
      'ui8': 21, 'int': 22, 'uint': 23, 'void': 24, 'hresult': 25, 'ptr': 26, 'safearray': 27, 'userdefined': 29,
      'lpstr': 30, 'lpwstr': 31}

# TYPEKIND, TYPEFLAGS, FUNCFLAGS, PARAMFLAGS, IMPLTYPEFLAGS
TKIND_ENUM, TKIND_RECORD, TKIND_MODULE, TKIND_INTERFACE, TKIND_DISPATCH, TKIND_COCLASS, TKIND_ALIAS = range(7)
TYPEFLAG_FAPPOBJECT, TYPEFLAG_FCANCREATE, TYPEFLAG_FLICENSED, TYPEFLAG_FPREDECLID = 1, 2, 4, 8
TYPEFLAG_FHIDDEN, TYPEFLAG_FCONTROL, TYPEFLAG_FDUAL, TYPEFLAG_FNONEXTENSIBLE = 0x10, 0x20, 0x40, 0x80
TYPEFLAG_FOLEAUTOMATION, TYPEFLAG_FRESTRICTED, TYPEFLAG_FAGGREGATABLE = 0x100, 0x200, 0x400
TYPEFLAG_FREPLACEABLE, TYPEFLAG_FDISPATCHABLE = 0x800, 0x1000
FUNCFLAG_FRESTRICTED, FUNCFLAG_FSOURCE, FUNCFLAG_FBINDABLE, FUNCFLAG_FHIDDEN = 1, 2, 4, 0x40
FUNCFLAG_FDEFAULTBIND, FUNCFLAG_FUIDEFAULT, FUNCFLAG_FNONBROWSABLE = 0x20, 0x200, 0x400
PARAMFLAG_FIN, PARAMFLAG_FOUT, PARAMFLAG_FLCID, PARAMFLAG_FRETVAL, PARAMFLAG_FOPT, PARAMFLAG_FHASDEFAULT = \
    1, 2, 4, 8, 0x10, 0x20
IMPLTYPEFLAG_FDEFAULT, IMPLTYPEFLAG_FSOURCE = 1, 2
INVOKE = {'func': 1, 'get': 2, 'let': 4, 'set': 8}
FUNC_PUREVIRTUAL, FUNC_DISPATCH = 1, 4
CC_STDCALL = 4

STDOLE_GUID = '{00020430-0000-0000-C000-000000000046}'
# the types of stdole2 a VB6 type library refers to: (GUID, TYPEKIND), from the document of stdole2 (data/vb6/typelibs)
_STDOLE = None


def stdole_type(name):
    global _STDOLE
    if _STDOLE is None:
        _STDOLE = {'idispatch': ('{00020400-0000-0000-C000-000000000046}', 3),
                   'iunknown': ('{00000000-0000-0000-C000-000000000046}', 3)}
        try:
            import json, os
            from .reflibs import DATA
            kinds = {'enum': 0, 'record': 1, 'module': 2, 'interface': 3, 'dispatch': 4, 'coclass': 5, 'alias': 6}
            for t in json.load(open(os.path.join(DATA, 'stdole.json'), encoding='utf-8')).get('types', []):
                if t.get('guid') and t.get('kind') in kinds:
                    _STDOLE.setdefault(t['name'].lower(), (t['guid'], kinds[t['kind']]))
        except (OSError, ValueError, ImportError):
            pass
    return _STDOLE.get(name.lower())
IID_IDISPATCH = '{00020400-0000-0000-C000-000000000046}'
IID_IUNKNOWN = '{00000000-0000-0000-C000-000000000046}'

# oleaut32's LHashValOfNameSysA, the table of SYS_WIN32 lcid 0x409 (Latin): 'W' as 'V' and 'Y' as 'U' (read from
# oleaut32 with every character; it is what the names of VB6's type libraries carry)
_LHASH = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
          30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 0, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57,
          58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84,
          85, 86, 86, 88, 85, 90, 91, 92, 93, 94, 95, 96, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
          80, 81, 82, 83, 84, 85, 86, 86, 88, 85, 90, 123, 124, 125, 126, 127, 127, 127, 130, 70, 132, 133, 134, 135,
          127, 137, 83, 139, 140, 127, 127, 127, 127, 145, 146, 147, 148, 149, 150, 150, 152, 153, 83, 155, 140, 127,
          127, 85, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 65, 171, 172, 150, 174, 175, 176, 177, 50, 51, 180,
          181, 182, 183, 184, 49, 79, 187, 188, 189, 190, 191, 65, 65, 65, 65, 65, 65, 65, 67, 69, 69, 69, 69, 73, 73,
          73, 73, 68, 78, 79, 79, 79, 79, 79, 215, 79, 85, 85, 85, 85, 85, 222, 223, 65, 65, 65, 65, 65, 65, 65, 67, 69,
          69, 69, 69, 73, 73, 73, 73, 68, 78, 79, 79, 79, 79, 79, 247, 79, 85, 85, 85, 85, 85, 222, 85]


def lhash(name, syskind=1):
    """LHashValOfNameSysA(syskind, 0x409, name): the high word is that of the locale (0x10 for 0x409)"""
    lo = 0x0deadbee
    for ch in name.encode('cp1252', 'replace'):
        lo = (37 * lo + _LHASH[ch]) & 0xFFFFFFFF
    return (0x10 << 16) | ((lo % 65599) & 0xFFFF)


def guid_bytes(g):
    return uuid.UUID(g.strip('{}')).bytes_le


def new_guid():
    return '{' + str(uuid.uuid4()).upper() + '}'


def _i32(*v):
    """little-endian 32-bit words (negative numbers and the flag bit 0x80000000 alike)"""
    return struct.pack(f'<{len(v)}I', *[x & 0xFFFFFFFF for x in v])


def _pad57(b):
    """the padding of the segments: 'W' (0x57) up to 4 bytes, as oleaut32 writes it"""
    return b + b'W' * (-len(b) % 4)


# ---------------------------------------------------------------- the description
class Param:
    def __init__(self, name, type_, flags=PARAMFLAG_FIN, default=None):
        self.name, self.type, self.flags, self.default = name, type_, flags, default


class Func:
    def __init__(self, name, memid, invkind='func', params=(), ret=None, helpstring='', funcflags=0, nopt=0,
                 retval_name=None, helpcontext=0):
        """ret: the type of the [out, retval] parameter (None: none); nopt: cParamsOpt (-1 for a ParamArray);
        helpcontext: the member's VB_HelpID"""
        self.name, self.memid, self.invkind = name, memid, invkind
        self.params, self.ret, self.helpstring = list(params), ret, helpstring
        self.funcflags, self.nopt, self.retval_name = funcflags, nopt, retval_name
        self.helpcontext = helpcontext


class Var:
    def __init__(self, name, memid, type_, value=None, offset=0, helpstring=''):
        self.name, self.memid, self.type, self.value, self.offset, self.helpstring = \
            name, memid, type_, value, offset, helpstring


class Type:
    def __init__(self, kind, name, guid, flags=0, helpstring='', version=(1, 0)):
        self.kind, self.name, self.guid, self.flags, self.helpstring, self.version = \
            kind, name, guid, flags, helpstring, version
        self.funcs, self.vars, self.impls = [], [], []
        self.custdata = []               # [(GUID, small integer)]: the custom data of the type (MTSTransactionMode)
        self.dual = False
        self.size = 4
        self.group = None                # the module it comes from (VB6 writes the members module by module)


# the custom data VB6 gives its type libraries: {50867B00-BB69-11D0-A8FF-00A0C9110059} = the build of VB6 (9782,
# SP6), a VT_I4 (oracle VB-TESTS/DEV-65: every .TLB of the Remote Server Files, the TYPELIB of the server alike)
VB6_BUILD_GUID, VB6_BUILD = '{50867B00-BB69-11D0-A8FF-00A0C9110059}', 9782


class TypeLibDesc:
    def __init__(self, name, guid, version=(1, 0), helpstring='', lcid=0x409, syskind=1, flags=0, helpfile='',
                 helpcontext=0, custdata=None):
        self.name, self.guid, self.version, self.helpstring = name, guid, version, helpstring
        self.lcid, self.syskind, self.flags, self.helpfile = lcid, syskind, flags, helpfile
        self.helpcontext = helpcontext
        self.custdata = [(VB6_BUILD_GUID, VB6_BUILD)] if custdata is None else list(custdata)
        self.types = []
        self.group = None                # the group the next types get (_make_lib: one for each module)

    def _add(self, t):
        t.group = self.group
        self.types.append(t)
        return t

    def dispatch(self, name, guid, funcs, dual=True, helpstring='', hidden=True, flags=None, version=(1, 0)):
        """a dual interface (VB6's _Class: hidden, dual, nonextensible, oleautomation) or an event dispinterface"""
        if flags is None:
            flags = (TYPEFLAG_FHIDDEN if hidden else 0) | TYPEFLAG_FNONEXTENSIBLE | TYPEFLAG_FDISPATCHABLE | \
                (TYPEFLAG_FDUAL | TYPEFLAG_FOLEAUTOMATION if dual else 0)
        t = Type(TKIND_DISPATCH, name, guid, flags, helpstring, version)
        t.dual = dual
        t.funcs = list(funcs)
        return self._add(t)

    def coclass(self, name, guid, impls, flags=TYPEFLAG_FCANCREATE, helpstring='', version=(1, 0)):
        """impls: [(type name, IMPLTYPEFLAGs)]"""
        t = Type(TKIND_COCLASS, name, guid, flags, helpstring, version)
        t.impls = list(impls)
        return self._add(t)

    def alias(self, name, guid, target, flags=TYPEFLAG_FHIDDEN, version=(1, 0)):
        """an alias of a type of the library: VB6's Class___v0, the IID of an earlier _Class kept by Binary
        Compatibility (oracle DEV-21/compat)"""
        t = Type(TKIND_ALIAS, name, guid, flags, '', version)
        t.alias_of = target
        return self._add(t)

    def enum(self, name, guid, values, helpstring=''):
        """values: [(name, value)]"""
        t = Type(TKIND_ENUM, name, guid, 0, helpstring)
        t.vars = [Var(n, 0x40000000 + i, 'i4', value=v, helpstring=n) for i, (n, v) in enumerate(values)]
        return self._add(t)

    def record(self, name, guid, fields, helpstring=''):
        """fields: [(name, type)]: the offsets of VB6 (4-byte packing)"""
        t = Type(TKIND_RECORD, name, guid, 0, helpstring)
        off = 0
        ptr = 8 if self.syskind == 3 else 4     # (win64: BSTR, objects, arrays 8 bytes, a VARIANT 24: the runtime's)
        for i, (n, ty) in enumerate(fields):
            sz = _size(ty, ptr)
            al = min(sz, 4) if sz else 4
            off = (off + al - 1) // al * al
            t.vars.append(Var(n, 0x40000000 + i, ty, offset=off, helpstring=n))
            off += sz
        t.size = (off + 3) // 4 * 4
        return self._add(t)


_SIZES = {'i2': 2, 'i4': 4, 'r4': 4, 'r8': 8, 'cy': 8, 'date': 8, 'bstr': 4, 'dispatch': 4, 'error': 4, 'bool': 2,
          'variant': 16, 'unknown': 4, 'ui1': 1, 'i1': 1, 'ui2': 2, 'ui4': 4, 'i8': 8, 'ui8': 8, 'int': 4, 'uint': 4,
          'decimal': 16}


def _size(t, ptr=4):
    if isinstance(t, str):
        if t in ('bstr', 'dispatch', 'unknown'):
            return ptr
        if t == 'variant':
            return 16 if ptr == 4 else 24
        return _SIZES.get(t, 4)
    if t[0] in ('ptr', 'array', 'import', 'ext'):
        return ptr
    return 4                                    # (a record inside a record: not used by the writer's callers)


# ---------------------------------------------------------------- the writer
class _Writer:
    def __init__(self, lib):
        self.lib = lib
        self.ptr = 8 if lib.syskind == 3 else 4
        self.seg = {i: bytearray() for i in range(15)}
        self.namehash = [-1] * 128
        self.guidhash = [-1] * 32
        self.names = {}                         # lower name -> offset
        self.strings = {}
        self.guids = {}
        self.tdescs = {}
        self.impfiles = {}                      # (library GUID, version) -> offset of its ImpFile
        self.impinfos = {}                      # (ImpFile, IID or type index) -> offset
        self.ti_index = {t.name.lower(): i for i, t in enumerate(lib.types)}
        self.nchars = 0

    # -- names, strings, GUIDs
    def name(self, s, href=-1, kind='param'):
        """the offset of a name in the name table (one entry for each name, without case: the first spelling stays).
        As oleaut32's ICreateTypeLib2 keeps them for VB6 (oracle DEV-65): a type's name has its typeinfo and the
        flags 0x38; a member's name gets the typeinfo of the first member that has it (a parameter's name none),
        a variable's the flag 0x10 with it, an Enum member's 0x20 too"""
        k = s.lower()
        if k not in self.names:
            h = lhash(s, self.lib.syskind)
            b = s.encode('cp1252', 'replace')
            off = len(self.seg[7])
            bucket = h & 0x7F
            self.seg[7] += _i32(-1, self.namehash[bucket], len(b) | ((h & 0xFFFF) << 16)) + _pad57(b)
            self.namehash[bucket] = off
            self.names[k] = off
            self.nchars += len(b)
        off = self.names[k]
        if kind == 'type':
            struct.pack_into('<I', self.seg[7], off, href & 0xFFFFFFFF)
            self.seg[7][off + 9] = 0x38
        elif kind in ('func', 'var', 'enum') and href != -1 and struct.unpack_from('<i', self.seg[7], off)[0] == -1:
            struct.pack_into('<I', self.seg[7], off, href & 0xFFFFFFFF)
            if kind != 'func':
                self.seg[7][off + 9] |= 0x10
        if kind == 'enum':
            self.seg[7][off + 9] |= 0x20
        return off

    def string(self, s):
        if not s:
            return -1
        if s in self.strings:
            return self.strings[s]
        b = s.encode('cp1252', 'replace')
        off = len(self.seg[8])
        e = struct.pack('<H', len(b)) + b
        e = e + b'W' * (max(8, len(e)) - len(e))
        self.seg[8] += _pad57(e)
        self.strings[s] = off
        return off

    def guid(self, g, href):
        k = g.upper()
        if k in self.guids:
            return self.guids[k]
        gb = guid_bytes(g)
        h = 0
        for i in range(8):
            h ^= struct.unpack_from('<h', gb, 2 * i)[0]
        bucket = h & 0x1F
        off = len(self.seg[5])
        self.seg[5] += gb + _i32(href, self.guidhash[bucket])
        self.guidhash[bucket] = off
        self.guids[k] = off
        return off

    # -- imports (stdole2: IDispatch, IUnknown; a type of another referenced library: ('ext', ...))
    def ext_href(self, filename, lib_guid, version, key, kind):
        """the reference of a type of an imported library: key its GUID, or its index there (a record without one:
        VB6's 'VBWebView2Impl.tlb:#1')"""
        fk = (lib_guid.upper(), tuple(version))
        if fk not in self.impfiles:
            goff = self.guid(lib_guid, 2)
            nb = filename.encode('cp1252', 'replace')
            self.impfiles[fk] = len(self.seg[2])
            self.seg[2] += _pad57(_i32(goff, 0, (version[0] & 0xFFFF) | ((version[1] & 0xFFFF) << 16)) +
                                  struct.pack('<H', (len(nb) << 2) | 1) + nb)
        ofile = self.impfiles[fk]
        ik = (ofile, key.upper() if isinstance(key, str) else key)
        if ik in self.impinfos:
            return self.impinfos[ik] | 1
        off = len(self.seg[1])
        if isinstance(key, str):
            self.seg[1] += _i32((kind << 24) | 0x10000 | len(self.impinfos), ofile, self.guid(key, off | 1))
        else:
            self.seg[1] += _i32((kind << 24) | len(self.impinfos), ofile, int(key))
        self.impinfos[ik] = off
        return off | 1

    def import_href(self, iid, kind=TKIND_INTERFACE):
        return self.ext_href('stdole2.tlb', STDOLE_GUID, (2, 0), iid, kind)

    def href(self, typename):
        if isinstance(typename, tuple) and typename[0] == 'ext':   # ('ext', file, lib GUID, version, key, kind)
            return self.ext_href(*typename[1:])
        if isinstance(typename, tuple):         # ('import', 'IDispatch'), ('import', 'OLE_COLOR') of stdole2
            iid, kind = stdole_type(typename[1]) or (IID_IUNKNOWN, TKIND_INTERFACE)
            return self.import_href(iid, kind)
        return self.ti_index[typename.lower()] * 0x64

    # -- type descriptions
    def tdesc(self, t, enum_const=False):
        """the encoded type: a simple one in the value itself, else the offset of its TYPEDESC"""
        if isinstance(t, str):
            vt = VT[t]
            if enum_const:
                return 0x80000000 | (VT['i4'] << 16) | VT['int']
            return 0x80000000 | (vt << 16) | vt
        kind = t[0]
        if kind in ('ptr', 'array'):
            inner = self.tdesc(t[1])
            if inner & 0x80000000:
                mix = (inner >> 16) & 0xFFF
            else:
                mix = struct.unpack_from('<h', self.seg[9], inner + 2)[0] & 0xFFFF
            if mix != 0x7FFF:
                mix |= 0x4000 if kind == 'ptr' else 0x2000
            vt = VT['ptr'] if kind == 'ptr' else VT['safearray']
            data = struct.pack('<HHI', vt, mix, inner & 0xFFFFFFFF)
        elif kind == 'user':
            ti = self.lib.types[self.ti_index[t[1].lower()]]
            mix = VT['i4'] if ti.kind == TKIND_ENUM else 0x7FFF
            data = struct.pack('<HHI', VT['userdefined'], mix, self.href(t[1]))
        elif kind in ('import', 'ext'):
            data = struct.pack('<HHI', VT['userdefined'], 0x7FFF, self.href(t))
        else:
            raise ValueError(f"tlbwrite: type {t!r}")
        if data in self.tdescs:
            return self.tdescs[data]
        off = len(self.seg[9])
        self.seg[9] += data
        self.tdescs[data] = off
        return off

    def depth(self, t):
        """the TYPEDESCs a FUNCDESC carries for a parameter of this type (8 bytes each: its funcdescsize)"""
        n = 0
        while not isinstance(t, str) and t[0] in ('ptr', 'array'):
            n += 1
            t = t[1]
        return n

    def value(self, v, vt_name):
        """a constant / default value: small integers in the value itself, others in the custom data segment"""
        if isinstance(v, bool):
            v = -1 if v else 0
            vt = VT['bool']
        elif isinstance(v, int) and vt_name in ('i2', 'i4', 'bool', 'ui1', 'int') and -0x2000000 <= v < 0x4000000 and v >= 0:
            vt = VT[vt_name] if vt_name != 'int' else VT['i4']
            return 0x80000000 | (vt << 26) | (v & 0x3FFFFFF)
        elif isinstance(v, str):
            b = v.encode('cp1252', 'replace')
            data = struct.pack('<Hi', VT['bstr'], len(b)) + b
            return self._custdata(data)
        else:
            vt = VT.get(vt_name, VT['r8'])
        if vt in (VT['r8'], VT['date']):
            data = struct.pack('<Hd', vt, float(v))
        elif vt == VT['r4']:
            data = struct.pack('<Hf', vt, float(v))
        elif vt == VT['cy']:
            data = struct.pack('<Hq', vt, int(round(float(v) * 10000)))
        elif vt == VT['i2'] or vt == VT['bool']:
            data = struct.pack('<Hh', vt, int(v))
        elif vt == VT['ui1']:
            data = struct.pack('<HB', vt, int(v) & 0xFF)
        else:
            data = struct.pack('<Hi', VT['i4'], int(v))
        return self._custdata(data)

    def _custdata(self, data):
        off = len(self.seg[11])
        self.seg[11] += _pad57(data)
        return off

    # -- the members of a type
    def member_block(self, t, href=-1):
        recs, memids, names = [], [], []
        funcs = t.funcs
        # FKCCIC bits 16-31: the next function with the same DISPID (accessors of a property in a ring)
        ring = {}
        for i, f in enumerate(funcs):
            ring.setdefault(f.memid, []).append(i)
        for i, f in enumerate(funcs):
            same = ring[f.memid]
            nxt = same[(same.index(i) + 1) % len(same)]
            params = list(f.params)
            has_def = any(p.flags & PARAMFLAG_FHASDEFAULT for p in params)
            fname = self.name(f.name, href, 'func')     # (the member's name, then its parameters', as VB6)
            pinfo, extra = [], 0
            allp = params + ([Param(f.retval_name, ('ptr', f.ret), PARAMFLAG_FOUT | PARAMFLAG_FRETVAL)] if f.ret is not None else [])
            for p in allp:
                extra += 8 * self.depth(p.type)
                if p.flags & PARAMFLAG_FHASDEFAULT:
                    extra += 24
                pinfo.append(_i32(self.tdesc(p.type), self.name(p.name) if p.name else -1, p.flags))
            nargs = len(allp)
            disp = t.kind == TKIND_DISPATCH and not t.dual
            ret = 0x80000018 if disp else 0x80000000 | (VT['hresult'] << 16) | VT['hresult']
            funckind = FUNC_DISPATCH if disp else FUNC_PUREVIRTUAL
            vti = f.vtindex if getattr(f, 'vtindex', None) is not None else i     # (VB6 leaves places: Implements)
            vtoff = vti * self.ptr if disp else ((7 + vti) * self.ptr) | 1   # (events: 0, 4 ...)
            descsize = (52 if self.ptr == 4 else 0x40) + 16 * nargs + extra
            fkccic = funckind | (INVOKE[f.invkind] << 3) | (CC_STDCALL << 8) | (0x1000 if has_def else 0) | \
                (0x4000 if f.ret is not None else 0) | (nxt << 16)
            opt = []
            hc = getattr(f, 'helpcontext', 0) or 0
            if f.helpstring:
                opt = [hc, self.string(f.helpstring)]
            elif hc:
                opt = [hc]
            defs = []
            if has_def:
                for p in allp:
                    if p.flags & PARAMFLAG_FHASDEFAULT and p.default is not None:
                        base = p.type if isinstance(p.type, str) else 'variant'
                        defs.append(self.value(p.default, base))
                    else:
                        defs.append(-1)
            body = _i32(0, ret, f.funcflags, (vtoff & 0xFFFF) | (descsize << 16), fkccic,
                               (nargs & 0xFFFF) | ((f.nopt & 0xFFFF) << 16))
            body += b''.join(_i32(x) for x in opt + defs) + b''.join(pinfo)
            body = _i32((i << 16) | len(body)) + body[4:]
            recs.append(body)
            memids.append(f.memid)
            names.append(fname)
        for j, v in enumerate(t.vars):
            const = t.kind == TKIND_ENUM
            vname = self.name(v.name, href, 'enum' if const else 'var')
            dtype = self.tdesc(v.type, enum_const=const)
            opt = [0, self.string(v.helpstring)] if v.helpstring else []
            if const:
                offv = self.value(v.value, 'i4')
                kd = 2 | (0x34 << 16)
            else:
                offv = v.offset
                kd = 0 | (0x24 << 16)
            body = _i32(0, dtype, 0, kd, offv) + b''.join(_i32(x) for x in opt)
            body = _i32((j << 16) | len(body)) + body[4:]
            recs.append(body)
            memids.append(v.memid)
            names.append(vname)
        if not recs:
            return None
        offs, p = [], 0
        for r in recs:
            offs.append(p)
            p += len(r)
        blob = _i32(p) + b''.join(recs)
        blob += b''.join(_i32(x) for x in memids)
        blob += b''.join(_i32(x) for x in names)
        blob += b''.join(_i32(x) for x in offs)
        return blob

    def _custdata_chain(self, entries):
        """the entries of custom data (GUID, small integer) in the CDGuids segment, the values inline (as VB6): the
        offset of the first one, or -1"""
        cdoff = -1
        for g, v in reversed(entries):
            go = self.guid(g, -1)
            do = self.value(v, 'i4')
            off = len(self.seg[12])
            self.seg[12] += _i32(go, do, cdoff)
            cdoff = off
        return cdoff

    def build(self):
        """the order of VB6's calls of ICreateTypeLib2 (oracle DEV-65: RaSrv65, TlbOrd65 and its Binary Compatibility
        build), which decides where each name, GUID and string goes: the library (its custom data, name, GUID,
        strings), the names and help strings of all the types; the GUIDs class by class (the coclass, stdole2's
        IDispatch when it is first needed, the interface, its aliases), then those of the other types; the members
        module by module (the class's interface, its events, its Enums and Types in the order of the source)"""
        lib = self.lib
        n = len(lib.types)
        lib_cd = self._custdata_chain(getattr(lib, 'custdata', []))
        name_off = self.name(lib.name)
        libguid = self.guid(lib.guid, -2)
        helpstring = self.string(lib.helpstring)
        helpfile = self.string(lib.helpfile)
        for i, t in enumerate(lib.types):
            self.name(t.name, i * 0x64, 'type')
        docs = [self.string(t.helpstring) for t in lib.types]
        pgs = [-1] * n
        alias_td = {}
        dispatch_href = -1

        def tguid(i):
            nonlocal dispatch_href
            t = lib.types[i]
            if t.kind == TKIND_DISPATCH and t.dual and dispatch_href == -1:
                dispatch_href = self.import_href(IID_IDISPATCH)
            if t.guid and pgs[i] == -1:
                pgs[i] = self.guid(t.guid, i * 0x64)
            if t.kind == TKIND_ALIAS and i not in alias_td:     # (its TYPEDESC with it, before the members: VB6)
                alias_td[i] = self.tdesc(('user', t.alias_of))
        done = set()
        for i, t in enumerate(lib.types):
            if t.kind != TKIND_COCLASS:
                continue
            block = [i]
            if i > 0 and lib.types[i - 1].kind == TKIND_DISPATCH and lib.types[i - 1].dual and \
                    lib.types[i - 1].group == t.group and i - 1 not in done:
                block.append(i - 1)
            j = i + 1
            while j < n and lib.types[j].kind == TKIND_ALIAS and lib.types[j].group == t.group:
                block.append(j)
                j += 1
            for k in block:
                tguid(k)
                done.add(k)
        for i in range(n):
            if i not in done:
                tguid(i)
        if dispatch_href == -1 and any(t.kind == TKIND_DISPATCH and t.dual for t in lib.types):
            dispatch_href = self.import_href(IID_IDISPATCH)
        blocks = [None] * n
        order = sorted(range(n), key=lambda i: (lib.types[i].group if lib.types[i].group is not None else 10 ** 6 + i, i))
        for i in order:
            blocks[i] = self.member_block(lib.types[i], i * 0x64)
        tinfos = []
        for i, t in enumerate(lib.types):
            pg, doc = pgs[i], docs[i]
            cimpl, vft, dt1, dt2 = 0, 0, -1, 0
            if t.kind == TKIND_DISPATCH:
                if t.dual:
                    nv = max([len(t.funcs)] + [f.vtindex + 1 for f in t.funcs if getattr(f, 'vtindex', None) is not None])
                    cimpl, vft = 1, (7 + nv) * self.ptr
                    dt1, dt2 = dispatch_href, (7 << 16) | (2 if self.ptr == 4 else 3)
                else:
                    cimpl, vft = 1, len(t.funcs) * self.ptr
            elif t.kind == TKIND_ALIAS:
                dt1 = alias_td[i] if i in alias_td else self.tdesc(('user', t.alias_of))
            elif t.kind == TKIND_COCLASS:
                cimpl = len(t.impls)
                dt1 = len(self.seg[3])
                for j, (iname, iflags) in enumerate(t.impls):
                    last = j == len(t.impls) - 1
                    self.seg[3] += _i32(self.href(iname), iflags, -1, -1 if last else len(self.seg[3]) + 16)
            cdoff = self._custdata_chain(t.custdata)   # its custom data (MTSTransactionMode)
            kind = t.kind | 0x2120 | (0x10 if t.kind == TKIND_DISPATCH and t.dual else 0) | (i << 16)
            if self.ptr == 8:
                kind = (kind & ~0xF800) | (8 << 11)
            tinfos.append([kind, 0, 0, 0, 3, 0, len(t.funcs) | (len(t.vars) << 16), 0, 0, 0, 0, pg, t.flags,
                           self.names[t.name.lower()], t.version[0] | (t.version[1] << 16), doc, 0, 0, cdoff,
                           cimpl | (vft << 16), t.size if t.kind == TKIND_RECORD else self.ptr, dt1, dt2, 0, -1])
        ntypes = len(lib.types)
        # the file: header, the offsets of the type infos, the segment directory, the segments, the member blocks
        self.seg[0] = bytearray(b''.join(_i32(*ti) for ti in tinfos))
        self.seg[4] = bytearray(_i32(*self.guidhash))
        self.seg[6] = bytearray(_i32(*self.namehash))
        order = [0, 4, 5, 3, 1, 2, 6, 7, 8, 9, 10, 11, 12, 13, 14]
        varflags = lib.syskind | 0x40 | (0x10 if helpfile != -1 else 0)
        hdr_len = 0x54 + 4 * ntypes + 15 * 16
        pos = hdr_len
        segdir = {}
        for k in order:
            if self.seg[k]:
                segdir[k] = (pos, len(self.seg[k]))
                pos += len(self.seg[k])
            else:
                segdir[k] = (-1, 0)
        blk_pos = []
        for b in blocks:
            blk_pos.append(pos)
            if b:
                pos += len(b)
        # memoffset of each type info: its block (a type without members: where the next one would be, as VB6)
        for i, ti in enumerate(tinfos):
            ti[1] = blk_pos[i]
            struct.pack_into('<I', self.seg[0], i * 0x64 + 4, blk_pos[i] & 0xFFFFFFFF)
        hdr = _i32(0x5446534D, 0x00010002, libguid, lib.lcid, 0, varflags,
                          lib.version[0] | (lib.version[1] << 16), lib.flags, ntypes, helpstring, 0,
                          getattr(lib, 'helpcontext', 0) or 0,
                          len(self.names), self.nchars, name_off, helpfile, lib_cd, 0x20, 0x80, dispatch_href,
                          len(self.impinfos))
        out = bytearray(hdr)
        out += b''.join(_i32(i * 0x64) for i in range(ntypes))
        for k in range(15):
            off, ln = segdir[k]
            out += _i32(off, ln, -1, 0x0F)
        for k in order:
            out += self.seg[k]
        for b in blocks:
            if b:
                out += b
        return bytes(out)


def write_typelib(lib):
    """the bytes of the MSFT type library of a TypeLibDesc"""
    return _Writer(lib).build()
