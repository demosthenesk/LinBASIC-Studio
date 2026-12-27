"""comsrv.py - LinBASIC Studio: the COM server of an ActiveX project (Phase 21, Windows only).

From the public classes of a compiled project (cgen.Compiler) it makes:
  - the description of its type library, as VB6 writes it (tlbwrite.TypeLibDesc): for each public class a dual
    dispinterface _Class, a dispinterface __Class for its events and a coclass; the public Enums (of the classes and
    of the standard modules) and the public Types of the classes;
  - the members of each _Class in the order of its vtable, with the procedures that implement them, for the vtables
    of the runtime (cgen.own_vtables, com.c vb_comvt_call);
  - the GUIDs: new ones, or those of the compatible component (Project / Binary Compatibility, 21.3).

The DISPIDs follow VB6 (oracle VB-TESTS/DEV-21/axdll): a public variable 0x40030000 + its index among the variables of
the module; a property 0x68030000 + n, n counting the properties; a method 0x60030000 + (number of properties) + k;
a member with VB_UserMemId keeps it (0: the default member, -4: NewEnum) and is not counted. An event: 1, 2 ...
Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception."""
import os
from . import tlbwrite as tw
from .tlbwrite import Func, Param, TypeLibDesc, new_guid

SIMPLE = {'Integer': 'i2', 'Long': 'i4', 'Single': 'r4', 'Double': 'r8', 'Currency': 'cy', 'Date': 'date',
          'String': 'bstr', 'Boolean': 'bool', 'Variant': 'variant', 'Byte': 'ui1', 'LongLong': 'i8',
          'Object': 'dispatch'}
LETTER = {'i2': 'i', 'i4': 'l', 'r4': 'f', 'r8': 'd', 'cy': 'c', 'date': 't', 'bstr': 's', 'bool': 'b', 'variant': 'v',
          'ui1': 'y', 'dispatch': 'o', 'unknown': 'o', 'i8': 'l'}

IN, OUT, OPT, HASDEF = tw.PARAMFLAG_FIN, tw.PARAMFLAG_FOUT, tw.PARAMFLAG_FOPT, tw.PARAMFLAG_FHASDEFAULT
COMPAT_NONE, COMPAT_PROJECT, COMPAT_BINARY = 0, 1, 2


class Slot:
    """a function of the vtable of _Class: name, memid, invkind; target ('proc', Sym) or ('field', Sym, 'get'|'let'|'set');
    kinds: the letters of its parameters for com.c (upper case: by reference; p: a ParamArray); ret: the letter of its
    [out, retval] or None; udts: the record keys of 'r' parameters (and of the value, last)"""

    def __init__(self, name, memid, invkind, target, func, kinds, ret, udts):
        self.name, self.memid, self.invkind, self.target, self.func = name, memid, invkind, target, func
        self.kinds, self.ret, self.udts = kinds, ret, udts
        self.vtindex = None                     # its place in the vtable after IDispatch's (None: its index)


class ClassModel:
    def __init__(self, key, ci, ast):
        self.key, self.ci, self.ast, self.name = key, ci, ast, ci.name
        self.slots, self.events = [], []
        self.iid = self.clsid = self.evt_iid = None
        self.helpstring = ''


class ServerModel:
    """the server of a project: .lib (TypeLibDesc), .classes ([ClassModel] of the public classes, in project order),
    .lib_guid, .version"""

    def __init__(self):
        self.lib = None
        self.classes = []


# ---------------------------------------------------------------- GUIDs (21.3)
def compat_guids(pr, mode=None):
    """(mode, (library GUID, version) or None, {type name (lower): GUID}, the compatible type library or None) from
    the compatible component of the .vbp (CompatibleEXE32). What VB6 keeps (oracle DEV-21/compat, compatp):
    Project Compatibility the library's GUID (its version major + 1) and the CLSIDs; Binary Compatibility all of them
    (build() checks the interfaces). Without a compatible component: new GUIDs, as No Compatibility."""
    mode = int(pr.get('CompatibleMode', '0') or 0) if mode is None else mode
    exe = (pr.get('CompatibleEXE32') or '').strip('"')
    if mode == COMPAT_NONE or not exe:
        return mode, None, {}, None
    from .project.fsutil import ci_path
    p = ci_path(pr.resolve(exe.replace('\\', '/')) if hasattr(pr, 'resolve') else exe)
    real = os.environ.get('LBVC_PROJECT_VBP')     # a Make of the IDE compiles a copy: the project's own folder
    if not os.path.isfile(p) and real and not os.path.isabs(exe.replace('\\', '/')):
        p = ci_path(os.path.join(os.path.dirname(os.path.abspath(real)), exe.replace('\\', '/')))
    if not os.path.isfile(p):
        return mode, None, {}, None
    from . import typelib
    try:
        raw = data = open(p, 'rb').read()
        if data[:2] == b'MZ':
            data = typelib.extract_typelib_resource(data, 1)
        lib = typelib.TypeLib(data)
        lib.binary = raw if raw[:2] == b'MZ' else None
    except Exception:                           # noqa: BLE001 - not a component with a type library: new GUIDs
        return mode, None, {}, None
    if mode == COMPAT_BINARY:
        guids = {t.name.lower(): t.guid for t in lib.types}
    else:                                       # Project Compatibility: the classes keep their CLSIDs
        guids = {t.name.lower(): t.guid for t in lib.types if t.kind == 'coclass'}
    return mode, (lib.guid, tuple(lib.version)), guids, lib


def vb6_reg_iids(binary, clsid, cur_iid, cur_evt):
    """(the earlier default IIDs, the earlier event IIDs) of a class of a component VB6 made, from the COM registration
    data it keeps in the file (its type library has aliases for the earlier _Class IIDs only): after the class's
    CLSID the number of its interfaces, the places of the two lists and the number of its event interfaces, the
    current one last in each (oracle VB-TESTS/DEV-65/w7/make2/tlbord2: the .VBR forwards both)"""
    import struct
    import uuid
    if not binary or not clsid or not cur_iid:
        return [], []

    def gb(g):
        return uuid.UUID(g.strip('{}')).bytes_le

    def fmt(b):
        return '{' + str(uuid.UUID(bytes_le=bytes(b))).upper() + '}'
    cb, ib = gb(clsid), gb(cur_iid)
    eb = gb(cur_evt) if cur_evt else None
    pos = binary.find(cb)
    while pos >= 0:
        if pos + 32 <= len(binary):
            n, o1, o2, m = struct.unpack_from('<4I', binary, pos + 16)
            if 0 < n < 64 and m < 64:
                j = binary.find(ib)
                while j >= 0:
                    base = j - 16 * (n - 1) - o1
                    if base >= 0 and base + o2 + 16 * m <= len(binary):
                        iids = [binary[base + o1 + 16 * k: base + o1 + 16 * k + 16] for k in range(n)]
                        evs = [binary[base + o2 + 16 * k: base + o2 + 16 * k + 16] for k in range(m)]
                        if iids[-1] == ib and (eb is None or (evs and evs[-1] == eb)):
                            return [fmt(x) for x in iids[:-1]], [fmt(x) for x in evs[:-1]]
                    j = binary.find(ib, j + 1)
        pos = binary.find(cb, pos + 1)
    return [], []


def _sig(m):
    """what Binary Compatibility compares of a member of an interface (the reader's Member)"""
    return (m.invkind, tuple((str(p.type), p.flags & 0x3B) for p in (m.params or [])), m.nopt)


from .lexer import VBError


class CompatError(VBError):
    """Binary Compatibility broken (VB6 asks whether to break it)"""


def _binary_merge(cm, new_ti, old_ti):
    """the members of the class in the order of the compatible _Class (their DISPIDs too), new ones after them;
    'same', 'added', or CompatError when a member of the compatible interface is gone or changed"""
    new_by = {(m.name.lower(), m.invkind): m for m in new_ti.members}
    slots_by = {(s.name.lower(), s.invkind): s for s in cm.slots}
    order = []
    for om in old_ti.members:
        key = (om.name.lower(), om.invkind)
        nm = new_by.get(key)
        if nm is None:
            raise CompatError(f"'{om.name}' of the class {cm.name} was removed or changed")
        if _sig(nm) != _sig(om):
            raise CompatError(f"the declaration of '{om.name}' of the class {cm.name} was changed")
        s = slots_by[key]
        s.memid = s.func.memid = om.memid
        # (a Let / Set of a Public Variant variable in a component an earlier LinBASIC made: its VARIANT by value
        #  stays - its clients pass it so; VB6's own and ours now take a VARIANT *)
        if s.invkind in ('let', 'set') and om.params and nm.params and om.params[0].type is not None and \
                om.params[0].type.vt == 12 and nm.params[0].type is not None and nm.params[0].type.is_ptr() and \
                s.func.params and isinstance(s.func.params[0].type, tuple) and s.func.params[0].type[0] == 'ptr':
            s.func.params[0].type = s.func.params[0].type[1]
            s.kinds = s.kinds.lower()
        if om.vtoffset is not None and om.vtoffset >= 0:
            # (the place in the compatible interface: its own pointer size - a win64 build against VB6's win32 file)
            s.vtindex = s.func.vtindex = om.vtoffset // (8 if old_ti.lib.syskind == 3 else 4) - 7
        order.append(s)
    added = [s for s in cm.slots if s not in order]
    if not added:
        cm.slots = order
        return 'same'
    # a new member keeps its new DISPID unless an old member has that number; then the next number after the old
    # members' (oracle: Triple keeps 0x6003000E; Version, whose 0x68030000 is Mode's, gets 0x6803000B, the old ones
    # ending at 0x6003000A)
    old_used = {s.memid & 0xFFFF for s in order if s.memid > 0}
    used = old_used | {s.memid & 0xFFFF for s in added if s.memid > 0}
    top = max(old_used) if old_used else 0
    done = set()
    for s in added:
        if s.memid <= 0 or (s.name.lower(), s.memid) in done or (s.memid & 0xFFFF) not in old_used:
            continue
        same = [x for x in added if x.name.lower() == s.name.lower() and x.memid == s.memid]
        top += 1
        while top in used:
            top += 1
        used.add(top)
        for x in same:
            x.memid = x.func.memid = (x.memid & ~0xFFFF) | top
            done.add((x.name.lower(), x.memid))
    top_vt = max([x.vtindex for x in order if x.vtindex is not None] + [-1])
    for x in added:
        top_vt += 1
        x.vtindex = x.func.vtindex = top_vt
    cm.slots = order + added
    return 'added'


# ---------------------------------------------------------------- types
def _ext_ref(library, name):
    """('ext', file, library GUID, version, GUID or index, TYPEKIND) of a type of a referenced type library, as VB6
    imports it into the library it makes (wqweto's TC6SQLite.cmp: VBA6.dll's _Collection; VbWebView2.cmp:
    VBWebView2Impl.tlb's record APIPOINT by its index)"""
    from . import symbols as _sym
    docs = list(_sym.EXT_DOCS)
    if (library or '').lower() == 'vba':        # (VBA is not among the references of the project: the builtin one)
        import json
        from .reflibs import DATA
        try:
            docs.append(json.load(open(os.path.join(DATA, 'VBA.json'), encoding='utf-8')))
        except (OSError, ValueError):
            pass
    kinds = {'enum': 0, 'record': 1, 'module': 2, 'interface': 3, 'dispatch': 4, 'coclass': 5, 'alias': 6, 'union': 7}
    for doc in docs:
        if (doc.get('library') or '').lower() != (library or '').lower() or not doc.get('guid'):
            continue
        for i, t in enumerate(doc.get('types', [])):
            if t['name'].lower() != name.lower() or t.get('kind') not in kinds:
                continue
            ver = tuple(int(x) for x in str(doc.get('version') or '1.0').split('.')[:2]) + (0,)
            f = 'VBA6.dll' if doc['library'].lower() == 'vba' else os.path.basename(
                (doc.get('file') or doc['library'] + '.tlb').replace('\\', '/'))
            return ('ext', f, doc['guid'], ver[:2], t.get('guid') or i, kinds[t['kind']])
    return None


class _Types:
    def __init__(self, comp, model):
        self.c, self.m = comp, model

    def of(self, t, tnode, mk, byref=False, array=False, ret=False):
        """(type of the type library, letter for com.c, record key or None) of a VB type of the compiler (t) and its
        declaration (tnode: the As of the source, for the Enum types the compiler makes Longs)"""
        base, letter, ud = self.base(t[2:] if t and t.startswith('A:') else t, tnode, mk)
        if array or (t and t.startswith('A:')):
            ty = ('array', base)
            return (ty if ret else ('ptr', ty)), ('a' if ret else 'A'), None
        if byref:
            return ('ptr', base), letter.upper(), ud
        return base, letter, ud

    def base(self, t, tnode, mk):
        name = (getattr(tnode, 'name', '') or '').lower()
        if name.startswith(self.c.project_name.lower() + '.'):
            name = name[len(self.c.project_name) + 1:]
        short = name[7:] if name.startswith('stdole.') else name
        if short.startswith('ole_') and tw.stdole_type(short) and t in SIMPLE:   # As OLE_COLOR: stdole2's alias
            return ('import', tw.stdole_type(short) and short.upper()), LETTER[SIMPLE[t]], None
        if short in ('stdfont', 'font', 'stdpicture', 'picture', 'ipicturedisp', 'ifontdisp'):
            return ('ptr', ('import', 'Font' if 'font' in short else 'Picture')), 'o', None
        if t == 'Long' and name and name not in ('long',):
            e = self.enum(name, mk)
            if e:
                return ('user', e), 'l', None
            if name.rpartition('.')[2].startswith('vb') and (not name.count('.') or name.startswith('vba.')):
                ext = _ext_ref('VBA', name.rpartition('.')[2])   # an Enum of VBA (As VbCallType): imported
                if ext and ext[5] == 0:
                    return ext, 'l', None
        if t == 'O:collection' and 'collection' not in self.c.classes:
            ext = _ext_ref('VBA', '_Collection')   # As Collection: VBA's, imported as VB6 writes it (VBA6.dll)
            if ext:
                return ('ptr', ext), 'o', None
        if t in SIMPLE:
            if t == 'Object' and name in ('iunknown', 'stdole.iunknown'):
                return ('ptr', ('import', 'IUnknown')), 'o', None
            return SIMPLE[t], LETTER[SIMPLE[t]], None
        if t and t.startswith('O:'):
            k = t[2:]
            ci = self.c.classes.get(k)
            if ci is not None and ci.exposed and not ci.is_form:
                return ('ptr', ('user', '_' + ci.name)), 'o', None
            return 'dispatch', 'o', None
        if t and t.startswith('U:'):
            it = self.c.udts.get(t[2:])
            if it is not None and getattr(it, 'tlb_rec', False):
                ext = _ext_ref(it.rec_name.rpartition('.')[0], it.name)   # a Type of a referenced type library
                if ext:
                    return ext, 'r', t[2:]
            if it is not None and getattr(it, 'public_obj', False):
                return ('user', it.name), 'r', t[2:]
            return 'variant', 'v', None
        return 'variant', 'v', None

    def enum(self, low, mk):
        """the name of a public Enum of the project As low names, or None"""
        if '.' in low:
            low = low.split('.')[-1]
        for e in self.m.enums:
            if e[0].lower() == low:
                return e[0]
        return None


# ---------------------------------------------------------------- the model
def _member_attrs(ast):
    """{member (lower): {attribute (lower): value}} of a module's Attribute lines"""
    out = {}
    for target, attr, val in getattr(ast, 'attrs', []):
        if target:
            out.setdefault(target.lower(), {})[attr.lower()] = val
    return out


def _field_nodes(ast):
    out = {}
    for it in ast.items:
        if it.kind == 'dim':
            for v in it.vars:
                out[v.name.lower()] = v
    return out


def _default_value(p, ty):
    """the defaultvalue of an Optional parameter, as VB6 writes it: only the declared one - Optional ByVal a As Long has
    none (oracle DEV-22/optdef: [in, optional] 0x11; wqweto's OpenGridEX20.cmp: Binary Compatibility broken before)"""
    if p.default is not None:
        return p.default[0]
    return None


def _params(types, sym, mk, drop_last_name=False):
    """the Params of a procedure, its kinds and record keys"""
    out, kinds, uds = [], '', []
    nodes = list(getattr(sym.node, 'params', []) or [])
    n = len(sym.params)
    for i, p in enumerate(sym.params):
        tnode = nodes[i].type if i < len(nodes) else None
        if getattr(p, 'paramarray', False):
            ty = ('ptr', ('array', 'variant'))
            out.append(Param(p.name, ty, IN | OUT))
            kinds += 'P'
            continue
        byref = not p.byval and not p.array
        ty, letter, ud = types.of(p.t, tnode, mk, byref=byref, array=p.array)
        flags = IN | (OUT if (byref or p.array) else 0)
        default = None
        if p.optional:
            flags |= OPT
            dv = _default_value(p, ty)
            if dv is not None:
                flags |= HASDEF
                default = dv
        name = None if (drop_last_name and i == n - 1) else p.name
        out.append(Param(name, ty, flags, default))
        kinds += letter
        if letter.lower() == 'r':
            uds.append(ud)
    # cParamsOpt: the Optional Variants without a default at the end of the list (oracles: DEV-21/axdll Calc's c 1,
    # DEV-22/optdef M's v before an "= 3" 0, typed ones 0; OpenGridEX20.cmp SetCondition's ByVal Value2 1)
    nopt = 0
    for q in reversed(out):
        if not (q.flags & OPT) or q.flags & HASDEF or q.type not in ('variant', ('ptr', 'variant')):
            break
        nopt += 1
    if kinds.endswith('P'):
        nopt = -1
    return out, kinds, uds, nopt


def build(comp, pr=None, syskind=1, compat=None):
    """the ServerModel of a compiled project (comp: cgen.Compiler after compile()); pr: its vbp.Project;
    syskind 1 win32, 3 win64; compat: (mode, (lib guid, version) or None, {type name: guid}) - compat_guids"""
    m = ServerModel()
    asts = {mn.lower(): a for mn, a in comp.modules}
    mode, libinfo, guids, old = (tuple(compat) + (None,))[:4] if compat is not None else \
        (compat_guids(pr) if pr is not None else (0, None, {}, None))
    made = {}

    def guid(name):                             # (the same new GUID for a name in both passes of Binary)
        low = name.lower()
        if low not in made:
            made[low] = guids.get(low) or new_guid()
        return made[low]

    desc = (pr.get('Description', '') if pr is not None else '') or ''
    # the help file (its name only, as VB6 keeps it in the library; HELPDIR is the folder) and HelpContextID
    hf = ((pr.get('HelpFile', '') if pr is not None else '') or '').strip('"')
    m.helpfile = hf.replace('/', '\\').rpartition('\\')[2]
    try:
        m.helpcontext = int(((pr.get('HelpContextID', '0') if pr is not None else '0') or '0').strip('"'))
    except ValueError:
        m.helpcontext = 0
    lib_guid = libinfo[0] if libinfo else new_guid()
    version = libinfo[1] if libinfo else (1, 0)
    m.lib_guid, m.version = lib_guid, version
    # the public Enums of the public classes (those of the standard modules are not in VB6's type library: they are
    # private to the component, oracle DEV-65/tlbord - "Private Enum ... cannot be used as parameters ...")
    m.enums = []                                # [(name, [(member, value)], helpstring, module, item)]
    for mn, ast in comp.modules:
        mk = mn.lower()
        ci = comp.classes.get(mk)
        if ci is None or not ci.exposed or (ci.is_form and not ci.is_uctl and not getattr(ci, 'is_ppg', False)):
            continue
        hs = (getattr(ast, 'vb_attrs_raw', {}) or {}).get('vb_description', '')
        for it in ast.items:
            if it.kind == 'enum' and it.scope in ('public', 'global'):
                vals = []
                for mem in it.members:
                    s = comp.mscopes.get(mk, {}).get(mem.name.lower())
                    vals.append((mem.name, int(getattr(s, 'value', 0) or 0)))
                m.enums.append((it.name, vals, hs, mk, it))
    types = _Types(comp, m)
    for mn, ast in comp.modules:
        mk = mn.lower()
        ci = comp.classes.get(mk)
        if ci is None or not ci.exposed or (ci.is_form and not ci.is_uctl and not getattr(ci, 'is_ppg', False)):
            continue
        cm = ClassModel(mk, ci, ast)
        cm.helpstring = (getattr(ast, 'vb_attrs_raw', {}) or {}).get('vb_description', '')
        cm.iid, cm.clsid = guid('_' + ci.name), guid(ci.name)
        # (a user control: its events interface even without events, as VB6's: oracle DEV-21/axocx2 __UCPage)
        cm.evt_iid = guid('__' + ci.name) if ci.events or ci.is_uctl else None
        _class_slots(comp, types, cm, ast)
        m.classes.append(cm)
    m.by_key = {cm.key: cm for cm in m.classes}
    for cm in m.classes:
        cm.old_iids, cm.old_evt_iids, cm.version = [], [], (1, 0)
    m.aliases = []                              # [(name, guid, of)]: the earlier interfaces kept (Binary)
    if mode == COMPAT_PROJECT and old is not None:
        m.version = version = (old.version[0] + 1, 0)          # (oracle compatp: 1.0 -> 2.0)
    elif mode == COMPAT_BINARY and old is not None:
        # the interfaces against those of the compatible component (oracle DEV-21/compat): a class whose interface
        # has new members gets a new IID, the old one stays (an alias Class___vN of the type library, and QueryInterface
        # takes it), the versions of its types and of the library go up by 0.1; a member removed or changed breaks the
        # compatibility (VB6 asks; here an error, or with LBVC_BREAK_COMPAT=1 as Project Compatibility)
        from . import typelib as _tl
        prov = _tl.TypeLib(tw.write_typelib(_make_lib(comp, m, types, asts, guid, version, desc, syskind)))
        changed = False
        try:
            for cm in m.classes:
                oti = old.by_name.get('_' + cm.name.lower())
                nti = prov.by_name.get('_' + cm.name.lower())
                if oti is None:                 # a new public class: the library changes
                    changed = True
                    continue
                if nti is None or oti.kind != 'dispatch':
                    continue
                r = _binary_merge(cm, nti, oti)
                ov = tuple(old.by_name[cm.name.lower()].version) if cm.name.lower() in old.by_name else (1, 0)
                cm.version = ov
                # the earlier event interfaces of a VB6 component (not in its type library: its registration data)
                _oi, oe = vb6_reg_iids(getattr(old, 'binary', None), cm.clsid, cm.iid, cm.evt_iid)
                cm.old_evt_iids = list(oe)
                if r == 'added':
                    changed = True
                    cm.old_iids.append(cm.iid)
                    cm.iid = new_guid()
                    if cm.evt_iid:
                        cm.old_evt_iids.append(cm.evt_iid)
                        cm.evt_iid = new_guid()
                    cm.version = (ov[0], ov[1] + 1)
                    n = sum(1 for t in old.types if t.kind == 'alias' and t.name.lower().startswith(cm.name.lower() + '___v'))
                    m.aliases.append((f"{cm.name}___v{n}", cm.old_iids[-1], '_' + cm.name))
        except CompatError as e:
            if os.environ.get('LBVC_BREAK_COMPAT') != '1':
                raise CompatError(f"{e.msg}: this breaks the binary compatibility with the existing component "
                                  f"(CompatibleEXE32); keep the declaration, or make it with LBVC_BREAK_COMPAT=1 "
                                  f"(new interfaces, version {old.version[0] + 1}.0) or without Binary Compatibility",
                                  0, 0, getattr(pr, 'path', None))
            for cm in m.classes:                # broken: new interfaces, as Project Compatibility
                cm.iid = new_guid()
                cm.evt_iid = new_guid() if cm.evt_iid else None
                cm.old_iids, cm.old_evt_iids = [], []
            guids.clear()
            guids.update({t.name.lower(): t.guid for t in old.types if t.kind == 'coclass'})
            m.version = version = (old.version[0] + 1, 0)
            changed = False
        for t in old.types:                     # the aliases of earlier builds stay, and QueryInterface takes them
            if t.kind == 'alias' and version[0] == old.version[0]:
                m.aliases.insert(0, (t.name, t.guid, t.alias if isinstance(t.alias, str) else '_' + t.name.split('___')[0]))
                cm0 = next((c for c in m.classes if t.name.lower().startswith(c.name.lower() + '___')), None)
                if cm0 is not None and t.guid not in cm0.old_iids:
                    cm0.old_iids.insert(0, t.guid)
        if changed:
            m.version = version = (old.version[0], old.version[1] + 1)
    m.lib = _make_lib(comp, m, types, asts, guid, version, desc, syskind)
    m.lib_guid = m.lib.guid
    m.ptype = getattr(comp, 'ptype', '')
    m.project_name = comp.project_name

    def lib_for(sk):                            # the same library for another syskind (the GUIDs of this build)
        if sk == m.lib.syskind:
            return m.lib
        known = {t.name.lower(): t.guid for t in m.lib.types}
        return _make_lib(comp, m, types, asts, lambda n: known.get(n.lower()) or guid(n), m.version, desc, sk)
    m.lib_for = lib_for
    return m


# ---------------------------------------------------------------- Remote Server Files (Phase 65)
def vbr_text(model, exe_name, app_version):
    """the .VBR VB6's Make writes next to an ActiveX component with Remote Server Files (Project Properties ->
    Component): the registry entries a client computer needs (CLIREG32 reads them). As VB6 writes it (oracle
    VB-TESTS/DEV-65: RaSrv65, RaDll65, TlbOrd65 and its Binary Compatibility build, RaOcx65): the library; then the
    public classes from the last to the first - the ProgID (with the class's description as its value when it has
    one), the CLSID, LocalServer32 = the file (a DLL's too) for a class that can be created; each interface of the
    class (the class's name without the underscores), the earlier ones of Binary Compatibility forwarded to the
    current one. An .ocx has the library alone. app_version: (major, minor, revision) of the project"""
    lib = model.lib
    lg = lib.guid.upper()
    lv = '%x.%x' % tuple(lib.version)
    hk = 'HKEY_CLASSES_ROOT\\'
    out = ['VB5SERVERINFO', 'VERSION=%d.%d.%d' % tuple(app_version)]
    if lib.helpstring:
        out.append(f'APPDESCRIPTION={lib.helpstring}')
        out.append(f'{hk}Typelib\\{lg}\\{lv} = {lib.helpstring}')
    out.append(f'{hk}Typelib\\{lg}\\{lv}\\0\\win32 = {exe_name}')
    out.append(f'{hk}Typelib\\{lg}\\{lv}\\FLAGS = {lib.flags}')
    if getattr(model, 'ptype', '') != 'control':
        cls = {t.name.lower(): t for t in lib.types if t.kind == tw.TKIND_COCLASS}
        proj = getattr(model, 'project_name', lib.name)
        for cm in reversed(model.classes):
            co = cls.get(cm.name.lower())
            if co is None:
                continue
            clsid = co.guid.upper()
            desc = co.helpstring
            if desc:
                out.append(f'{hk}{proj}.{cm.name} = {desc}')
            out.append(f'{hk}{proj}.{cm.name}\\CLSID = {clsid}')
            if desc:
                out.append(f'{hk}CLSID\\{clsid} = {desc}')
            out.append(f'{hk}CLSID\\{clsid}\\ProgID = {proj}.{cm.name}')
            out.append(f'{hk}CLSID\\{clsid}\\Version = {lv}')
            out.append(f'{hk}CLSID\\{clsid}\\Typelib = {lg}')
            if co.flags & tw.TYPEFLAG_FCANCREATE:
                out.append(f'{hk}CLSID\\{clsid}\\LocalServer32 = {exe_name}')
            for cur, olds in ((cm.iid, getattr(cm, 'old_iids', [])), (cm.evt_iid, getattr(cm, 'old_evt_iids', []))):
                if not cur:
                    continue
                cur = cur.upper()
                for o in olds:
                    o = o.upper()
                    out.append(f'{hk}INTERFACE\\{o} = {cm.name}')
                    out.append(f'{hk}INTERFACE\\{o}\\ProxyStubClsid = {PSDISPATCH}')
                    out.append(f'{hk}INTERFACE\\{o}\\ProxyStubClsid32 = {PSDISPATCH}')
                    out.append(f'{hk}INTERFACE\\{o}\\Forward = {cur}')
                out.append(f'{hk}INTERFACE\\{cur} = {cm.name}')
                out.append(f'{hk}INTERFACE\\{cur}\\ProxyStubClsid = {PSDISPATCH}')
                out.append(f'{hk}INTERFACE\\{cur}\\ProxyStubClsid32 = {PSDISPATCH}')
                out.append(f'{hk}INTERFACE\\{cur}\\Typelib = {lg}')
                out.append(f'{hk}INTERFACE\\{cur}\\Typelib\\"version" = {lv}')
    return ''.join(l + '\r\n' for l in out)


PSDISPATCH = '{00020420-0000-0000-C000-000000000046}'


def app_version(pr):
    """(MajorVer, MinorVer, RevisionVer) of a .vbp"""
    def num(k):
        try:
            return int(str(pr.get(k, '0') or '0').strip('"'))
        except ValueError:
            return 0
    return (num('MajorVer'), num('MinorVer'), num('RevisionVer')) if pr is not None else (1, 0, 0)


def remote_server_files(model, pr, out):
    """Remote Server Files (ServerSupportFiles=1 of the .vbp): <name>.VBR and <name>.TLB next to the component out,
    as VB6's Make writes them. The .TLB is the type library of the component (VB6's TYPELIB 1), as a 32-bit client
    reads it - a win64 build writes the win32 form, VB6's. Returns the two paths, or [] when the project has no
    Remote Server Files"""
    if pr is None or str(pr.get('ServerSupportFiles', '0') or '0').strip('"') != '1':
        return []
    base = os.path.splitext(out)[0]
    lib = model.lib_for(1) if hasattr(model, 'lib_for') else model.lib
    canon_names(lib)
    tlb = base + '.TLB'
    vbr = base + '.VBR'
    with open(tlb, 'wb') as f:
        f.write(tw.write_typelib(lib))
    saved = model.lib
    model.lib = lib
    try:
        text = vbr_text(model, os.path.basename(out), app_version(pr))
    finally:
        model.lib = saved
    with open(vbr, 'wb') as f:
        f.write(text.encode('cp1252', 'replace'))
    return [vbr, tlb]


def _make_lib(comp, m, types, asts, guid, version, desc, syskind):
    """the type library: _Class and Class of each public class, its earlier interfaces (aliases), the event
    interfaces, the Enums, the Types (the order of VB6)"""
    ctl = getattr(comp, 'ptype', '') == 'control'
    # (an .ocx without a Description: the name of the project, as VB6 - oracle DEV-65/raocx, its .VBR alike)
    lib = TypeLibDesc(comp.project_name, m.lib_guid, version, desc.strip('"') or (comp.project_name if ctl else ''),
                      syskind=syskind, flags=2 if ctl else 0,   # (LIBFLAG_FCONTROL of an .ocx)
                      helpfile=getattr(m, 'helpfile', ''), helpcontext=getattr(m, 'helpcontext', 0))
    lib.spell = vb_spelling(comp)               # (the spelling of the names: canon_names)
    group = {mn.lower(): i for i, (mn, _) in enumerate(comp.modules)}
    for cm in m.classes:
        ci = cm.ci
        lib.group = group.get(cm.key)
        ver = getattr(cm, 'version', (1, 0))
        lib.dispatch('_' + ci.name, cm.iid, [s.func for s in cm.slots], helpstring=cm.helpstring, version=ver)
        impls = [('_' + ci.name, tw.IMPLTYPEFLAG_FDEFAULT)]
        for ik, _ in ci.implements:              # Implements of a public class of the project: its interface too
            ic = comp.classes.get(ik)
            if ic is not None and ic.exposed:
                impls.append(('_' + ic.name, 0))
        for iface, _ in ci.com_impls:            # Implements Lib.IFace of a referenced library: it too, imported
            r = _ext_ref(iface.get('lib'), iface['name'])   # (oracle DEV-40 Mts40: comsvcs.dll's ObjectControl)
            if r is not None:
                impls.append((r, 0))
        if ci.events or ci.is_uctl:
            impls.append(('__' + ci.name, tw.IMPLTYPEFLAG_FDEFAULT | tw.IMPLTYPEFLAG_FSOURCE))
        if ci.is_uctl and not getattr(ci, 'is_udoc', False):   # (oracle DEV-21/axocx: FCONTROL alone)
            flags = tw.TYPEFLAG_FCONTROL
        elif getattr(ci, 'is_ppg', False):       # a property page: no flags (oracle DEV-21/axocx2)
            flags = 0
        elif ci.global_ns:
            flags = tw.TYPEFLAG_FAPPOBJECT | tw.TYPEFLAG_FCANCREATE | tw.TYPEFLAG_FPREDECLID
        elif ci.creatable:
            flags = tw.TYPEFLAG_FCANCREATE
        else:
            flags = 0
        co = lib.coclass(ci.name, cm.clsid, impls, flags=flags, helpstring=cm.helpstring, version=ver)
        # MTSTransactionMode (Phase 40): the transaction COM+ gives the component when it is installed, as VB6 writes
        # it - custom data of the coclass (mtxattr.h: TRANSACTION_REQUIRED CC5, _NOT_SUPPORTED CC6, _REQUIRES_NEW CC7,
        # _SUPPORTED CC8; oracle VB-TESTS/DEV-40, Mts40.dll)
        tx = {1: 'C6', 2: 'C5', 3: 'C8', 4: 'C7'}.get(getattr(ci, 'mts_mode', 0))
        if tx and ci.creatable:
            co.custdata.append((f'{{17093C{tx}-9BD2-11CF-AA4F-304BF89C0001}}', 0))
        for an, ag, of in getattr(m, 'aliases', []):
            if of.lower() == '_' + ci.name.lower():
                lib.alias(an, ag, of)
    for cm in m.classes:
        lib.group = group.get(cm.key)
        if cm.events or cm.ci.is_uctl:
            lib.dispatch('__' + cm.ci.name, cm.evt_iid, cm.events, dual=False, helpstring=cm.helpstring,
                         version=getattr(cm, 'version', (1, 0)))
    # the Enums and the Types of each public class, in the order of its source (oracle DEV-65/tlbord: EAlpha, TMod of
    # CAlpha, then EBeta of CBeta)
    enums = {id(e[4]): e for e in m.enums}
    for mn, ast in comp.modules:
        mk = mn.lower()
        lib.group = group[mk]
        for it in ast.items:
            if it.kind == 'enum' and id(it) in enums:
                name, vals, hs = enums[id(it)][:3]
                lib.enum(name, guid(name), vals, helpstring=hs)
            elif it.kind == 'type' and getattr(it, 'key', None) in comp.udts:
                if not getattr(it, 'public_obj', False) or getattr(it, 'imported', False) or getattr(it, 'tlb_rec', False):
                    continue
                ci = comp.classes.get(it.mk)
                if ci is None or not ci.exposed:
                    continue
                hs = (getattr(asts.get(it.mk), 'vb_attrs_raw', {}) or {}).get('vb_description', '')
                fields = [(f.name, types.of(f.t, f.type, it.mk, array=f.dims is not None, ret=True)[0]) for f in it.fields]
                lib.record(it.name, guid(it.name), fields, helpstring=hs)
    lib.group = None
    return lib


def _class_slots(comp, types, cm, ast):
    ci, mk = cm.ci, cm.key
    attrs = _member_attrs(ast)
    fnodes = _field_nodes(ast)
    field_index = {f.name.lower(): i for i, f in enumerate(ci.fields)}

    def user_memid(low):
        v = attrs.get(low, {}).get('vb_usermemid')
        return int(v) if isinstance(v, (int, float)) else None

    def helpid(low):
        v = attrs.get(low, {}).get('vb_helpid')
        try:
            return int(v)
        except (TypeError, ValueError):
            return 0

    def extras(low):
        a = attrs.get(low, {})
        hs = a.get('vb_description') or ''
        ff = 0
        mf = a.get('vb_memberflags')
        if isinstance(mf, str):
            try:
                ff = int(mf, 16)
            except ValueError:
                ff = 0
        return (hs if isinstance(hs, str) else ''), ff

    def friend(sym):
        return getattr(getattr(sym, 'node', None), 'scope', '') == 'friend'

    # numbering (oracle DEV-21/order): every property of the class, Private and Friend ones too, from the last in the
    # source (0) to the first; then every procedure, Private and Friend ones (Class_Initialize) too, in the order of the
    # source, after them; members with VB_UserMemId apart
    # Public x As T of a class another one Implements: cgen.interface_vars made it a property kept in lbIf_x; in the
    # type library it stays the variable (oracle DEV-21/impl: IAnimal's Name, 0x40030000, first)
    synth = {low for low, s in ci.members.items() if s.kind == 'prop' and f"lbif_{low}" in field_index}
    props = [low for low, s in ci.members.items() if s.kind == 'prop' and user_memid(low) is None and low not in synth]
    # (an empty Class_Initialize / Class_Terminate - no statement - is not numbered, an empty Private Sub is: oracle
    #  VB-TESTS/DEV-VT VtD D04..D08, VtA K18)
    procs = [low for low, s in ci.members.items() if s.kind == 'proc' and not getattr(s, 'dll', False)
             and user_memid(low) is None
             and not (low in ('class_initialize', 'class_terminate') and not getattr(getattr(s, 'node', None), 'body', [1]))]
    nprops = len(props)
    prop_index = {low: nprops - 1 - i for i, low in enumerate(props)}
    proc_index = {low: nprops + i for i, low in enumerate(procs)}
    # the vtable of _Class (oracle VB-TESTS/DEV-VT, VB6's VtA / VtB / VtC): after IDispatch's (a user control's own
    # vtable first: its members at 0x7A4, a page's at 0x710) the Public variables in the order of their declarations
    # (Get, Let, and Set of a Variant; Get, a place left for a Let, Set of an object type), then three places for
    # each Implements line (wherever it stands, whatever the interface: an empty one too), then every Public
    # procedure in the order of the source, each Property Get / Let / Set at its own place; the procedures that
    # implement an interface's members, Friend and Private ones: no place
    impl_members = set()
    for ik, _ in ci.implements:
        ic = comp.classes.get(ik)
        if ic is not None:
            impl_members |= {f"{ic.name.lower()}_{n}" for n in ic.members}
    for iface, _ in ci.com_impls:
        impl_members |= {f"{iface['name'].lower()}_{m['name'].lower()}" for m in iface['members']}
    vti = 482 if ci.is_uctl else 445 if getattr(ci, 'is_ppg', False) else 0
    procs_at = []          # (line, order, the slots of a procedure): placed after the variables and the Implements
    for low, s in ci.members.items():
        hs, ff = extras(low)
        um = user_memid(low)
        if low in impl_members and s.kind in ('proc', 'prop'):
            continue
        first = len(cm.slots)
        if s.kind == 'prop' and low in synth:
            continue
        if s.kind == 'var' and low.startswith('lbif_') and low[5:] in synth:
            ps = ci.members[low[5:]]
            name = ps.name
            memid = 0x40030000 + field_index[low]
            g = ps.get
            ty, letter, ud = types.of(g.rt, getattr(g.node, 'rtype', None), mk)
            hs, ff = extras(low[5:])
            cm.slots.append(Slot(name, memid, 'get', ('proc', g), Func(name, memid, 'get', [], ty, hs, ff,
                                                                         retval_name=name), '', letter, []))
            pty, pk = ty, letter
            if letter == 'v':                   # (a Variant variable: its Let / Set take a VARIANT *, as VB6's)
                pty, pk = types.of(g.rt, getattr(g.node, 'rtype', None), mk, byref=True)[0], 'V'
            for sl in ('let', 'set'):
                p = getattr(ps, sl)
                if p is not None:
                    cm.slots.append(Slot(name, memid, sl, ('proc', p), Func(name, memid, sl, [Param(None, pty)], None,
                                                                              hs, ff), pk, None, []))
        elif s.kind == 'var':
            if not s.public:
                continue
            memid = um if um is not None else 0x40030000 + field_index[low]
            tnode = getattr(fnodes.get(low), 'type', None)
            ty, letter, ud = types.of(s.t, tnode, mk)
            uds = [ud] if ud else []
            cm.slots.append(Slot(s.name, memid, 'get', ('field', s, 'get'),
                                 Func(s.name, memid, 'get', [], ty, hs, ff, retval_name=s.name), '', letter, uds))
            put = 'set' if letter == 'o' else 'let'
            pty, pk = ty, letter
            if s.t == 'Variant':                # (its Let and Set take a VARIANT *: oracle DEV-VT VtA K09.V, VtB B08.E)
                pty, pk = types.of(s.t, tnode, mk, byref=True)[0], 'V'
            cm.slots.append(Slot(s.name, memid, put, ('field', s, put),
                                 Func(s.name, memid, put, [Param(None, pty)], None, hs, ff), pk, None, uds))
            if s.t == 'Variant':
                cm.slots.append(Slot(s.name, memid, 'set', ('field', s, 'set'),
                                     Func(s.name, memid, 'set', [Param(None, pty)], None, hs, ff), pk, None, []))
        elif s.kind == 'prop':
            if not _prop_public(s):
                continue
            memid = um if um is not None else 0x68030000 + prop_index[low]
            procs = [(sl, getattr(s, sl)) for sl in ('get', 'let', 'set') if getattr(s, sl) is not None]
            procs.sort(key=lambda x: getattr(x[1].node, 'line', 0))
            for sl, p in procs:
                if not p.public or friend(p):
                    continue
                if sl == 'get':
                    params, kinds, uds, nopt = _params(types, p, mk)
                    rty, rl, rud = types.of(p.rt, getattr(p.node, 'rtype', None), mk, ret=True)
                    if rud:
                        uds = uds + [rud]
                    f = Func(s.name, memid, 'get', params, rty, hs, ff, nopt)
                    cm.slots.append(Slot(s.name, memid, 'get', ('proc', p), f, kinds, rl, uds))
                else:
                    params, kinds, uds, nopt = _params(types, p, mk, drop_last_name=True)
                    f = Func(s.name, memid, sl, params, None, hs, ff, nopt)
                    cm.slots.append(Slot(s.name, memid, sl, ('proc', p), f, kinds, None, uds))
        elif s.kind == 'proc':
            if not s.public or friend(s) or getattr(s, 'dll', False):
                continue
            memid = um if um is not None else 0x60030000 + proc_index[low]
            params, kinds, uds, nopt = _params(types, s, mk)
            rty = rl = None
            if s.pkind == 'function':
                rty, rl, rud = types.of(s.rt, getattr(s.node, 'rtype', None), mk, ret=True)
                if rud:
                    uds = uds + [rud]
            f = Func(s.name, memid, 'func', params, rty, hs, ff, nopt)
            cm.slots.append(Slot(s.name, memid, 'func', ('proc', s), f, kinds, rl, uds))
        new = cm.slots[first:]
        for x in new:
            x.func.helpcontext = helpid(low[5:] if low.startswith('lbif_') else low)   # (VB_HelpID)
        if s.kind == 'var':                     # a variable: its places now
            has_let = any(x.invkind == 'let' for x in new)
            for x in new:
                if x.invkind == 'set' and not has_let:
                    vti += 1                    # (the place VB6 leaves for a Let of an object variable)
                x.vtindex = x.func.vtindex = vti
                vti += 1
        else:                                   # a procedure: after the variables and the Implements
            del cm.slots[first:]
            for x in new:
                procs_at.append((getattr(getattr(x.target[1], 'node', None), 'line', 0) or 0, len(procs_at), x))
    vti += 3 * (len(ci.implements) + len(ci.com_impls))
    for _, _, x in sorted(procs_at, key=lambda e: (e[0], e[1])):
        x.vtindex = x.func.vtindex = vti
        vti += 1
        cm.slots.append(x)
    # the events: a dispinterface of their own (DISPIDs 1, 2 ...)
    for low, ev in ci.events.items():
        params = []
        for i, p in enumerate(ev.psyms):
            tnode = ev.params[i].type if i < len(ev.params) else None
            byref = not p.byval and not p.array
            ty, _, _ = types.of(p.t, tnode, mk, byref=byref, array=p.array)
            params.append(Param(p.name, ty, IN | (OUT if byref or p.array else 0)))
        cm.events.append(Func(ev.name, ev.index + 1, 'func', params))


def _prop_public(s):
    return any(getattr(s, sl) is not None and getattr(s, sl).public and
               getattr(getattr(s, sl), 'node', None) is not None and getattr(s, sl).node.scope != 'friend'
               for sl in ('get', 'let', 'set'))


def vb_spelling(comp):
    """the spelling VB6's project keeps of each name (its name table has one spelling for a name, whatever the case):
    the spelling of the last occurrence of the identifier in the code of the modules, in the order of the project,
    a name after a "." or "!" (a member of something else) aside - oracle VB-TESTS/DEV-VT (VtA: Public V of K09 is
    "v" as the ParamArray v() of K13 after it; the parameter x of K13's Op is "X" as the X of K19's event after it)
    and every VB6 server of VB-TESTS with its sources (tools/vt/casescan.sh: 47 projects, no name otherwise)"""
    sp = getattr(comp, '_vb_spelling', None)
    if sp is not None:
        return sp
    from .lexer import tokenize
    sp = {}
    for _mn, ast in comp.modules:
        code = getattr(ast, 'raw_code', None)
        if not code:
            continue
        try:
            toks = tokenize('\n'.join(code))
        except Exception:                       # (what the lexer refuses was refused when it was compiled)
            continue
        prev = None
        for t in toks:
            if t.kind == 'id' and t.text and not (prev is not None and prev.kind == 'op' and prev.value in ('.', '!')):
                sp[t.text.lower()] = t.text
            prev = t
    comp._vb_spelling = sp
    return sp


def canon_names(lib):
    """one spelling for each name of the library (its name table is shared, without case), the one VB6 keeps: the
    spelling of the project's code (vb_spelling, lib.spell); a name not in the code: of the types and members first,
    then of the parameters, then of the fields and Enum members"""
    spell = dict(getattr(lib, 'spell', None) or {})
    for t in lib.types:
        spell.setdefault(t.name.lower(), t.name)
    for t in lib.types:
        for f in t.funcs:
            spell.setdefault(f.name.lower(), f.name)
    for t in lib.types:
        for f in t.funcs:
            for p in f.params:
                if p.name:
                    spell.setdefault(p.name.lower(), p.name)
            if f.retval_name:
                spell.setdefault(f.retval_name.lower(), f.retval_name)
    for t in lib.types:
        for v in t.vars:
            spell.setdefault(v.name.lower(), v.name)
    for t in lib.types:
        for f in t.funcs:
            f.name = spell[f.name.lower()]
            for p in f.params:
                if p.name:
                    p.name = spell[p.name.lower()]
            if f.retval_name:
                f.retval_name = spell[f.retval_name.lower()]
        for v in t.vars:
            if v.helpstring == v.name:          # (an Enum member's, a field's: its name)
                v.helpstring = spell[v.name.lower()]
            v.name = spell[v.name.lower()]


def write_tlb(model, path):
    canon_names(model.lib)
    data = tw.write_typelib(model.lib)
    with open(path, 'wb') as f:
        f.write(data)
    return data
