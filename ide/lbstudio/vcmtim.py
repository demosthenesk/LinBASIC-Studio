# LinBASIC Studio - the type library of a published COM component in VB6's VCM.MDB (Phase 68 part 2)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""When VB6's Visual Component Manager publishes a COM component (ActiveX Control, COM Server Library, COM Server
Application) it imports the type library of its primary file into the Repository's Type Information Model: one object
for the library, its interfaces, coclasses, enums and records, every member, accessor, parameter and type, with their
relationships. The rows here are the rows VB6 writes (VB-TESTS/DEV-68: P68Srv.dll, P68Typ.dll, P68Ctl.ocx,
P68Exe.exe published by VB6; every new object, table and relationship compared).

The objects are made in VB6's order (their numbers are the same): the library, then every type of it in the order of
the library, then for each type its members (an interface: its functions, each with its parameters and their types,
then the return value; an accessor: the property it belongs to, made with its first accessor; a coclass: the interfaces
it supports and raises; an enum: its constants; a record: its fields).

Seen in VB6's file and kept:
  - the names of the parameters are the names of the first function with the same member id (ITypeInfo::GetNames):
    the value of a Property Let has the name of its Property Get's return value when that one has a name, else
    '<unnamed parameter>';
  - a row of the tables of an interface (CdeModelElement, CdeInterfaceSupport, UmlType of a coclass) only when one of
    its values is set: hidden / restricted, the default interface, a coclass that can be created;
  - Object / IUnknown and the types of other libraries: a pointer object without the type it points to;
  - a default value as text in the regional settings of the user ('1,5' with a decimal comma);
  - the library's locale 0; enum constants not browsable; record fields with Offset -1.
VB6 once wrote IsAccessor 1 for a method (no AccessorKind) and IsBrowsable 1 for enum constants in later imports of
one session: values VB6 does not compute (not reproduced)."""

# classes
TYPELIB = "0b000000a1170000"            # CdeTypeLibrary
INTERFACE = "0b000000a0170000"
COCLASS = "0b000000a2170000"
ENUM = "0b000000e1170000"
RECORD = "0b000000df170000"
OPERATION = "0b0000009e170000"          # UmlOperation (a function, an accessor)
ATTRIBUTE = "0b0000009f170000"          # UmlAttribute (a property, an enum constant)
FIELD = "0b000000ad170000"              # a field of a record
PARAMETER = "0b000000a3170000"
SUPPORT = "0b000000b1170000"            # CdeInterfaceSupport: "X supports _X"
SOURCED = "0b000000a5170000"            # CdeSourcedEvent: "X raises __X"
POINTER = "07000000ff070000"
COLLECTION = "0b000000db170000"         # DtmCollectionType: a SAFEARRAY
PAIR = "0d00000065270000"               # VcmClassVersionPair (of a registered file)
# relationships
R_ITEM_TLB = "09000000230c0000"
R_CONTAINS = "0100000022000000"
R_MEMBER = "01000000ac000000"           # ordered
R_PARAM = "01000000cb000000"            # ordered
R_PARAMTYPE = "01000000b2010000"
R_ATTRTYPE = "01000000a6010000"
R_ACCESSOR = "09000000200c0000"
R_POINTEE = "070000000c080000"
R_ELEMENT = "070000000f080000"
R_CO_SUPPORT = "010000006d010000"
R_IF_SUPPORT = "010000006a010000"
R_CO_RAISES = "090000002f0c0000"
R_RAISES_IF = "09000000080c0000"
R_APPOBJECT = ("0b000000eb170000", "0b000000ee170000")
R_FILE_PAIR = "0d00000066270000"

# the type objects by VT: class, table, row
_VT = {
    2: ("0700000023080000", "DtmNumeric", dict(NumericScale=0, NumericPrecision=5, IsSigned=1)),
    3: ("0700000024080000", "DtmNumeric", dict(NumericScale=0, NumericPrecision=10, IsSigned=1)),
    4: ("0700000027080000", "DtmFloat", dict(FloatPrecision=7)),
    5: ("0700000026080000", "DtmFloat", dict(FloatPrecision=16)),
    6: ("0b000000d1170000", "DtmNumeric", dict(NumericScale=4, NumericPrecision=19, IsSigned=1)),
    7: ("0b000000d7170000", None, None),                          # Date
    8: ("0b000000d4170000", "DtmString", dict(IsVariable=1, Length=None, IsCaseSensitive=0, CharacterType=None)),
    11: ("0b000000da170000", None, None),                         # Boolean
    12: ("0b000000dd170000", None, None),                         # Variant
    17: ("0700000022080000", "DtmNumeric", dict(NumericScale=0, NumericPrecision=3, IsSigned=0)),
    24: ("0700000005080000", None, None),                         # void (the return of an event)
    25: ("0b000000de170000", None, None),                         # HRESULT
}
COM_TYPES = ("ActiveX Control", "COM Server Library", "COM Server Application")
UNNAMED = "<unnamed parameter>"
DECIMAL = None                          # the decimal separator of the defaults (None: the user's)


def decimal_point():
    if DECIMAL:
        return DECIMAL
    import sys
    if sys.platform == "win32":
        try:
            import ctypes
            buf = ctypes.create_unicode_buffer(8)
            if ctypes.windll.kernel32.GetLocaleInfoW(0x0400, 0x0E, buf, 8):    # LOCALE_USER_DEFAULT, LOCALE_SDECIMAL
                return buf.value or "."
        except Exception:               # noqa: BLE001
            pass
    import locale
    try:
        return locale.localeconv().get("decimal_point") or "."
    except Exception:                   # noqa: BLE001
        return "."


def vstr(v):
    """a default value as VB6's VCM writes it (CStr in the regional settings)"""
    if v is None:
        return ""
    if isinstance(v, bool):
        return "True" if v else "False"
    if isinstance(v, float):
        if v == int(v) and abs(v) < 1e15:
            return str(int(v))
        return ("%.15g" % v).replace(".", decimal_point())
    return str(v)


def load_typelib(data):
    """the type library of a file's bytes (.dll .ocx .exe .tlb), or None"""
    try:
        from lbvc import typelib as T
    except ImportError:
        import os
        import sys
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "compiler"))
        from lbvc import typelib as T
    try:
        if data[:2] == b"MZ":
            data = T.extract_typelib_resource(data, 1)
        if data[:4] != b"MSFT":
            return None
        return T.TypeLib(data)
    except Exception:                   # noqa: BLE001 - no type library
        return None


def tlb_version(lib):
    return "%d.%d" % lib.version


class TimWriter:
    """the import of one library into a VcmMdb that is writing (its ops, its numbering)"""

    def __init__(self, mdb, lib, url):
        self.m = mdb
        self.lib = lib
        self.url = url
        self.objs = {}                  # name of a type -> its object

    def _row(self, table, oid, **d):
        self.m.ops.insert(table, IntID=oid, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=0x7FFFFFFF, **d)

    def _sum(self, oid, desc, ctx=None):
        self._row("RTblSumInfo", oid, ShortDesc=desc or "", HelpContext=ctx)

    def _model(self, oid, flags, hidden, restricted):
        h, r = bool(flags & hidden), bool(flags & restricted)
        if h or r:
            self._row("CdeModelElement", oid, IsHidden=int(h), IsRestricted=int(r), IsExpert=0)

    def run(self, item):
        m, lib = self.m, self.lib
        tlb = m._named(TYPELIB, lib.name or "")
        self._row("CdeTypeLibrary", tlb, TypeLibID=lib.guid, LocaleID=0, IsControl=int(bool(lib.libflags & 2)))
        self._row("GenNamedVersion", tlb, MajorVersion=str(lib.version[0]), MinorVersion=str(lib.version[1]),
                  Revision=None)
        self._row("GenSurrogate", tlb, URL=self.url)
        self._sum(tlb, lib.helpstring, str(lib.helpcontext or 0))
        m._rel(item, R_ITEM_TLB, tlb)
        types = [t for t in lib.types if t.kind in ("dispatch", "interface", "coclass", "enum", "record")]
        for t in types:
            cls = {"dispatch": INTERFACE, "interface": INTERFACE, "coclass": COCLASS, "enum": ENUM,
                   "record": RECORD}[t.kind]
            o = m._named(cls, t.name)
            self.objs[t.name] = o
            m._rel(tlb, R_CONTAINS, o, t.name)
            f = t.flags or 0
            if cls == INTERFACE:
                self._row("CdeInterface", o, IsDual=int(bool(f & 0x40)), InterfaceID=t.guid,
                          IsAutomationCompatible=int(bool(f & 0x100)), IsExtensible=int(not f & 0x80))
                self._model(o, f, 0x10, 0x200)
                self._sum(o, t.helpstring)
            elif cls == COCLASS:
                self._sum(o, t.helpstring)
                self._row("UmlComponent", o, IsLicensed=int(bool(f & 0x4)), ClassID=t.guid, ProgID=None)
                if f & 0x2:
                    self._row("UmlType", o, IsTemplate=0, IsIndependentlyCreatable=1, IsInterfaceSetOpen=0,
                              IsAggregatable=int(bool(f & 0x400)))
                self._model(o, f, 0x10, 0x200)
            else:
                self._sum(o, t.helpstring)
                self._row("UmlType", o, IsTemplate=0, TypeID=t.guid)
        for t in types:
            o = self.objs[t.name]
            if t.kind in ("dispatch", "interface"):
                self._interface(t, o)
            elif t.kind == "coclass":
                self._coclass(t, o, tlb)
            elif t.kind == "enum":
                self._enum(t, o)
            else:
                self._record(t, o)
        return tlb

    # ------------------------------------------------------------ types
    def _type(self, td):
        """the object of a type (new, or the object of a type of the library), or None"""
        if td is None:
            return None
        m = self.m
        vt = td.vt
        if vt == 26:                                    # a pointer: the pointer, then what it points to
            p = m._new(POINTER)
            inner = self._type(td.inner)
            if inner:
                m._rel(p, R_POINTEE, inner)
            return p
        if vt in (9, 13):                               # Object / IUnknown: a pointer to nothing of this library
            return m._new(POINTER)
        if vt == 29:
            ref = td.ref or ""
            return self.objs.get(ref) if ":" not in ref else None
        if vt in (27, 28):                              # an array
            c = m._new(COLLECTION)
            lo, hi = 0, 0
            if vt == 28 and td.dims:
                n, lo = td.dims[0]
                hi = lo + n - 1
            self._row("DtmCollectionType", c, LowerBound=lo, UpperBound=hi, IsSequenced=1, IsNamed=0)
            inner = self._type(td.inner)
            if inner:
                m._rel(c, R_ELEMENT, inner)
            return c
        spec = _VT.get(vt)
        if spec is None:
            return None
        cls, table, row = spec
        o = m._new(cls)
        if table:
            self._row(table, o, **row)
        return o

    # ------------------------------------------------------------ an interface
    def _names(self, t, f):
        first = next((g for g in t.members if g.kind == "func" and g.memid == f.memid), f)
        out = [first.name]
        for p in first.params or []:
            if not getattr(p, "named", True):
                break
            out.append(p.name)
        return out

    def _interface(self, t, o):
        m = self.m
        funcs = [f for f in t.members if f.kind == "func"]
        attrs = {}
        prev = None
        for f in funcs:
            inv = f.invkind or "func"
            name = f.name
            opname = {"get": "Get_", "let": "Put_", "set": "PutRef_"}.get(inv, "") + name
            op = m._named(OPERATION, opname)
            m._rel(o, R_MEMBER, op, name, prev, order=True)
            m._rel(o, R_MEMBER, op, name)
            prev = op
            fl = f.flags or 0
            acc = inv != "func"
            self._row("UmlOperation", op, IsPolymorphic=0, IsQuery=0, IsAbstract=0, IsAccessor=int(acc),
                      AccessorKind={"get": 2, "let": 4, "set": 8}.get(inv), IsVarArg=int(f.nopt == -1),
                      IsIdempotent=0, VTBLOffset=-1 if f.funckind == 4 else (f.vtoffset or 0))
            self._model(op, fl, 0x40, 0x1)
            if acc:
                a = attrs.get(f.memid)
                if a is None:
                    a = m._named(ATTRIBUTE, name)
                    attrs[f.memid] = a
                    m._rel(o, R_MEMBER, a, name, prev, order=True)
                    m._rel(o, R_MEMBER, a, name)
                    prev = a
                    writable = any(g.memid == f.memid and g.invkind in ("let", "set") for g in funcs)
                    self._sum(a, f.helpstring)
                    self._row("UmlAttribute", a, IsNullable=0, IsReadOnly=int(not writable), IsConstant=0,
                              IsBrowsable=int(not fl & 0x400), IsDefaultCollElem=int(bool(fl & 0x100)),
                              IsBindable=int(bool(fl & 0x4)), IsDisplayBind=int(bool(fl & 0x10)),
                              SupportsOnRequestEdit=int(bool(fl & 0x8)), IsDefaultBind=int(bool(fl & 0x20)),
                              SupportsImmediateBind=int(bool(fl & 0x1000)))
                    self._row("UmlMember", a, IsTypeScope=0, IsUIDefault=int(bool(fl & 0x200)), IsEventSource=0,
                              IsReplaceable=0, MemberID=f.memid)
                    pt = None
                    if inv == "get":
                        rv = next((p for p in f.params or [] if p.retval), None)
                        if rv is not None:
                            pt = rv.type.inner if rv.type.vt == 26 and rv.type.inner else rv.type
                        else:
                            pt = f.type
                    elif f.params:
                        pt = f.params[-1].type
                    to = self._type(pt)
                    if to:
                        m._rel(a, R_ATTRTYPE, to)
                m._rel(a, R_ACCESSOR, op)
            else:
                self._sum(op, f.helpstring)
                self._row("UmlMember", op, IsTypeScope=0, IsUIDefault=int(bool(fl & 0x200)), IsEventSource=0,
                          IsReplaceable=0, MemberID=f.memid)
            names = self._names(t, f)
            pprev = None
            for i, p in enumerate(f.params or []):
                pname = names[i + 1] if i + 1 < len(names) else UNNAMED
                po = m._named(PARAMETER, pname)
                pf = p.flags or 0
                if p.retval or (pf & 3) == 2:
                    kind = "out"
                elif (pf & 3) == 3:
                    kind = "inout"
                else:
                    kind = "in"
                self._row("UmlParameter", po, DefaultValue=vstr(p.default) if pf & 0x20 else "", Kind=kind,
                          TypeExpression="", IsOptional=int(bool(pf & 0x30)), IsReturnValue=int(bool(pf & 8)),
                          IsLocaleID=int(bool(pf & 4)))
                to = self._type(p.type)
                if to:
                    m._rel(po, R_PARAMTYPE, to)
                m._rel(op, R_PARAM, po, pname, pprev, order=True)
                m._rel(op, R_PARAM, po, pname)
                pprev = po
            ro = m._named(PARAMETER, name)
            self._row("UmlParameter", ro, DefaultValue=None, Kind="return", TypeExpression=None, IsOptional=0,
                      IsReturnValue=0, IsLocaleID=0)
            to = self._type(f.type)
            if to:
                m._rel(ro, R_PARAMTYPE, to)
            m._rel(op, R_PARAM, ro, name, pprev, order=True)
            m._rel(op, R_PARAM, ro, name)

    # ------------------------------------------------------------ a coclass, an enum, a record
    def _coclass(self, t, o, tlb):
        m = self.m
        if (t.flags or 0) & 0x1:                        # appobject (GlobalMultiUse ...)
            for r in R_APPOBJECT:
                m._rel(tlb, r, o)
        for iname, iflags in t.impl:
            io = self.objs.get(iname or "")
            if io is None:
                continue
            if iflags & 2:
                s = m._named(SOURCED, f"{t.name} raises {iname}")
                self._row("CdeSourcedEvent", s, IsDefault=int(bool(iflags & 1)), EventModel=1, IsDefaultVTBL=0)
                m._rel(o, R_CO_RAISES, s)
                m._rel(s, R_RAISES_IF, io)
            else:
                s = m._named(SUPPORT, f"{t.name} supports {iname}")
                if iflags & 1:
                    self._row("CdeInterfaceSupport", s, IsDefault=1, IsAlwaysSupported=0)
                m._rel(o, R_CO_SUPPORT, s)
                m._rel(io, R_IF_SUPPORT, s)

    def _enum(self, t, o):
        m = self.m
        prev = None
        for c in t.members:
            if c.kind != "const":
                continue
            a = m._named(ATTRIBUTE, c.name)
            self._row("UmlAttribute", a, InitialValue=vstr(c.value), IsNullable=0, IsReadOnly=0, IsConstant=1,
                      IsBrowsable=0, IsDefaultCollElem=0, IsBindable=0, IsDisplayBind=0, SupportsOnRequestEdit=0,
                      IsDefaultBind=0, SupportsImmediateBind=0)
            m._rel(o, R_MEMBER, a, c.name, prev, order=True)
            m._rel(o, R_MEMBER, a, c.name)
            prev = a

    def _record(self, t, o):
        m = self.m
        prev = None
        for v in t.members:
            if v.kind != "var":
                continue
            a = m._named(FIELD, v.name)
            self._sum(a, v.helpstring)
            self._row("UmlAttribute", a, IsNullable=0, IsReadOnly=0, IsConstant=0, Offset=-1)
            self._row("UmlMember", a, IsTypeScope=0, MemberID=v.memid)
            to = self._type(v.type)
            if to:
                m._rel(a, R_ATTRTYPE, to)
            m._rel(o, R_MEMBER, a, v.name, prev, order=True)
            m._rel(o, R_MEMBER, a, v.name)
            prev = a

