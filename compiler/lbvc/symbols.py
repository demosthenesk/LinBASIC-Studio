# LinBASIC Studio - lbvc: types, symbols and the VBA constants
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
import json, os, re

NUMERIC = ('Byte', 'Integer', 'Long', 'LongLong', 'Single', 'Currency', 'Double')
RANK = {'Byte': 1, 'Boolean': 2, 'Integer': 2, 'Long': 3, 'LongLong': 3.5, 'Single': 4, 'Currency': 5, 'Double': 6,
        'Date': 7}
CT = {'Integer': 'vb_i16', 'Long': 'vb_i32', 'Single': 'float', 'Double': 'double', 'Currency': 'vb_cy', 'LongLong': 'vb_i64',
      'Boolean': 'vb_bool', 'Byte': 'vb_u8', 'String': 'vbs', 'Variant': 'vbvar', 'Date': 'vb_date'}
ZERO = {'vbs': '{0, 0, 0}', 'vbvar': '{0}'}
ARRAY_KIND = {'String': 'VBA_STR', 'Variant': 'VBA_VAR'}
SUPPORTED_TYPES = set(CT)


def is_num(t):
    return t in RANK


def is_obj(t):
    """an object type: Object (late bound) or 'O:<class key>'"""
    return bool(t) and (t == 'Object' or t.startswith('O:'))


def is_udt(t):
    """a user-defined type: 'U:<type key>'"""
    return bool(t) and t.startswith('U:')


def is_arr(t):
    """an array value: 'A:<element type>' (functions returning arrays, Split ...)"""
    return bool(t) and t.startswith('A:')


VT_OF = {'Integer': 'VT_I2', 'Long': 'VT_I4', 'Single': 'VT_R4', 'Double': 'VT_R8', 'Currency': 'VT_CY', 'LongLong': 'VT_I8',
         'Date': 'VT_DATE', 'String': 'VT_BSTR', 'Boolean': 'VT_BOOL', 'Variant': 'VT_VARIANT', 'Byte': 'VT_UI1'}


def vt_of(t):
    """VarType constant of an element type"""
    if t == 'Object' or (t or '').startswith('O:'):
        return 'VT_DISPATCH'
    return VT_OF.get(t, 'VT_VARIANT')


def ctype(t):
    if is_arr(t):
        return 'vbarr'
    if is_udt(t):
        return 'U_' + t[2:]
    if is_obj(t):
        return 'vbobj'
    return CT[t]


def zero(t):
    if is_udt(t) or is_arr(t):
        return '{0}'
    if is_obj(t):
        return '0'
    return ZERO.get(CT[t], '0')


def akind(t):
    """element kind of an array of t (runtime VBA_*)"""
    if is_udt(t):
        return 'VBA_UDT'
    if is_obj(t):
        return 'VBA_OBJ'
    return ARRAY_KIND.get(t, 'VBA_PLAIN')


def known_type(t):
    return t in CT or is_obj(t) or is_udt(t) or is_arr(t)


def cident(name):
    """C identifier for a (case-insensitive) VB name"""
    out = []
    for ch in name.lower():
        if ch.isalnum() and ch.isascii() or ch == '_':
            out.append(ch)
        else:
            out.append('_u%04x' % ord(ch))
    return ''.join(out)


class Sym:
    def __init__(self, kind, name, **kw):
        self.kind = kind                 # 'var' 'const' 'proc' 'enum'
        self.name = name
        self.__dict__.update(kw)

    def __repr__(self):
        return f"Sym({self.kind} {self.name})"


_VBA_CONSTS = None

# the documents of the other type libraries the project references (reflibs.py, Phase 15.1); driver.py sets them
EXT_DOCS = ()


def set_ext_libs(docs):
    global EXT_DOCS, _LIB_ENUMS, _PARAMS
    EXT_DOCS = tuple(docs or ())
    _LIB_ENUMS = _PARAMS = None


def const_entry(v, ty):
    """(value, VB type) of a constant of a type library, or None"""
    if isinstance(v, str):
        return (v, 'String')
    if isinstance(v, bool):
        return (-1 if v else 0, 'Boolean')
    if isinstance(v, float):
        return (v, 'Double')
    if v is not None:
        return (v, 'Integer' if ty == 'Integer' else 'Long')
    return None


def ext_constants():
    """name (lower) -> (value, type): the constants of the Enums and modules of the referenced libraries"""
    out = {}
    for doc in EXT_DOCS:
        for t in doc.get('types', []):
            if t['kind'] not in ('enum', 'module'):
                continue
            for m in t.get('members', []):
                if m['kind'] != 'const':
                    continue
                e = const_entry(m.get('value'), m.get('type', 'Long'))
                if e is not None:
                    out.setdefault(m['name'].lower(), e)
    return out


def ext_type(name):
    """(document, type) of a name of a referenced library: 'Shell32.Folder' or 'Folder' (the first library that
    has it, in the order of the references), or (None, None)"""
    low = name.lower()
    lib, _, short = low.rpartition('.')
    for doc in EXT_DOCS:
        if lib and lib != doc['library'].lower():
            continue
        for t in doc.get('types', []):
            if t['name'].lower() == short:
                return doc, t
    return None, None


def ext_appobject(name, lib=None):
    """(document, coclass) of the appobject coclass of a referenced library (flags 'appobject': TLBINF32's
    TLIApplication) whose default interface has the member name, or (None, None); lib: the library's name given
    (TLI.TypeLibInfoFromFile)"""
    low = name.lower()
    for doc in EXT_DOCS:
        if lib and lib.lower() != doc['library'].lower():
            continue
        types = {t['name'].lower(): t for t in doc.get('types', [])}
        for t in doc.get('types', []):
            if t['kind'] != 'coclass' or 'appobject' not in (t.get('flags') or []):
                continue
            for imp in t.get('implements', []):
                if imp.get('default') and not imp.get('source'):
                    it = types.get((imp.get('name') or '').lower())
                    if it and any(m['name'].lower() == low for m in it.get('members', [])):
                        return doc, t
    return None, None


def vba_constants():
    """name (lower) -> (value, type) for every constant of the VBA, VBRUN and MSComDlg libraries"""
    global _VBA_CONSTS
    if _VBA_CONSTS is not None:
        return _VBA_CONSTS
    here = os.path.dirname(os.path.abspath(__file__))
    base = os.path.join(here, '..', '..', 'data', 'vb6', 'typelibs')
    out = {}
    for lib in ('VBA', 'VBRUN', 'MSComDlg', 'Scripting', 'MSComctlLib', 'MSComCtl2', 'MSFlexGridLib', 'TabDlg',
                'RichTextLib', 'MSChart20Lib', 'MCI', 'MSCommLib', 'PicClip', 'DAO', 'ADODB', 'ADOX', 'JRO', 'MSBind', 'MSAdodcLib', 'MSDataGridLib', 'MSDataListLib', 'MSDataReportLib', 'MSWinsockLib', 'InetCtlsObjects', 'MSMask', 'MSWLess', 'Threed', 'GaugeLib', 'GraphLib', 'MSGrid', 'MSOutl', 'Spin', 'AniBtn', 'KeyStatLib', 'MSDBGrid', 'MSDBCtls', 'StdFormat', 'ComCtl3', 'RDO', 'RDS', 'RDSServer', 'MSRDC', 'MSDataRepeaterLib', 'MSMAPI', 'SHDocVw', 'MSXML2', 'MSXML', 'VBIDE', 'AddInDesignerObjects', 'stdole'):   # MSComDlg: CommonDialog (cdl...); Scripting: ForReading ...
        p = os.path.join(base, lib + '.json')
        if not os.path.exists(p):
            continue
        for t in json.load(open(p, encoding='utf-8'))['types']:
            if t['kind'] not in ('enum', 'module'):
                continue
            for m in t.get('members', []):
                if m['kind'] != 'const' or m['name'].startswith('_'):
                    continue
                v, ty = m.get('value'), m.get('type', 'Long')
                if lib == 'stdole' and m['name'].lower() in out:   # stdole (Checked, Default ...): after the others
                    continue
                if isinstance(v, str):
                    out[m['name'].lower()] = (v, 'String')
                elif isinstance(v, bool):
                    out[m['name'].lower()] = (-1 if v else 0, 'Boolean')
                elif isinstance(v, float):
                    out[m['name'].lower()] = (v, 'Double')
                elif v is not None:
                    out[m['name'].lower()] = (v, 'Integer' if ty == 'Integer' else 'Long')
    for k, v in OFFICE_CONSTS.items():           # the command bars of an add-in (Office; no type library here)
        out.setdefault(k.lower(), (v, 'Long'))
    out.setdefault('vblonglong', (20, 'Integer'))   # VbVarType of VBA 7 (LongLong, Phase 20.14)
    _VBA_CONSTS = out
    return out


# the constants of the Microsoft Office Object Library an add-in uses with the command bars of the IDE (phase 12.5)
OFFICE_CONSTS = {
    'msoControlCustom': 0, 'msoControlButton': 1, 'msoControlEdit': 2, 'msoControlDropdown': 3,
    'msoControlComboBox': 4, 'msoControlButtonDropdown': 5, 'msoControlSplitDropdown': 6,
    'msoControlOCXDropdown': 7, 'msoControlGenericDropdown': 8, 'msoControlGraphicDropdown': 9,
    'msoControlPopup': 10, 'msoControlGraphicPopup': 11, 'msoControlButtonPopup': 12, 'msoControlSplitButtonPopup': 13,
    'msoControlSplitButtonMRUPopup': 14, 'msoControlLabel': 15, 'msoControlExpandingGrid': 16,
    'msoControlSplitExpandingGrid': 17, 'msoControlGrid': 18, 'msoControlGauge': 19,
    'msoControlGraphicCombo': 20,
    'msoButtonAutomatic': 0, 'msoButtonIcon': 1, 'msoButtonCaption': 2, 'msoButtonIconAndCaption': 3,
    'msoButtonUp': 0, 'msoButtonDown': -1, 'msoButtonMixed': 2,
    'msoBarLeft': 0, 'msoBarTop': 1, 'msoBarRight': 2, 'msoBarBottom': 3, 'msoBarFloating': 4, 'msoBarPopup': 5,
    'msoBarMenuBar': 6,
    'msoBarTypeNormal': 0, 'msoBarTypeMenuBar': 1, 'msoBarTypePopup': 2,
    'msoControlOLEUsageNeither': 0, 'msoControlOLEUsageServer': 1, 'msoControlOLEUsageClient': 2,
    'msoControlOLEUsageBoth': 3,
}


def lib_const_names(lib):
    """the lower names of the constants of one type library (Scripting: Normal, Directory ...)"""
    here = os.path.dirname(os.path.abspath(__file__))
    p = os.path.join(here, '..', '..', 'data', 'vb6', 'typelibs', lib + '.json')
    out = set()
    if os.path.exists(p):
        for t in json.load(open(p, encoding='utf-8'))['types']:
            if t['kind'] in ('enum', 'module'):
                out |= {m['name'].lower() for m in t.get('members', []) if m['kind'] == 'const'}
    for doc in EXT_DOCS:
        if doc['library'].lower() == lib.lower():
            for t in doc.get('types', []):
                if t['kind'] in ('enum', 'module'):
                    out |= {m['name'].lower() for m in t.get('members', []) if m['kind'] == 'const'}
    return out


_LIB_ENUMS = None


def lib_enums():
    """the enum types of the libraries (AlignmentConstants, VbMsgBoxResult ...): their lower names, also
    as Library.Name; As one of them is a Long"""
    global _LIB_ENUMS
    if _LIB_ENUMS is not None:
        return _LIB_ENUMS
    here = os.path.dirname(os.path.abspath(__file__))
    base = os.path.join(here, '..', '..', 'data', 'vb6', 'typelibs')
    out = set()
    for lib in ('VBA', 'VBRUN', 'VB', 'stdole', 'MSComDlg', 'Scripting', 'MSComctlLib', 'MSComCtl2', 'MSFlexGridLib',
                'TabDlg', 'RichTextLib', 'MSChart20Lib', 'MCI', 'MSCommLib', 'PicClip', 'DAO', 'ADODB', 'ADOX', 'JRO', 'MSBind', 'MSAdodcLib', 'MSDataGridLib', 'MSDataListLib', 'MSDataReportLib', 'MSWinsockLib', 'InetCtlsObjects', 'MSMask', 'MSWLess', 'Threed', 'GaugeLib', 'GraphLib', 'MSGrid', 'MSOutl', 'Spin', 'AniBtn', 'KeyStatLib', 'MSDBGrid', 'MSDBCtls', 'StdFormat', 'ComCtl3', 'RDO', 'RDS', 'RDSServer', 'MSRDC', 'MSDataRepeaterLib', 'MSMAPI', 'SHDocVw', 'MSXML2', 'MSXML', 'VBIDE', 'AddInDesignerObjects'):
        p = os.path.join(base, lib + '.json')
        if not os.path.exists(p):
            continue
        for t in json.load(open(p, encoding='utf-8'))['types']:
            if t['kind'] == 'enum' and not t['name'].startswith('_'):
                out.add(t['name'].lower())
                out.add(f"{lib.lower()}.{t['name'].lower()}")
    for doc in EXT_DOCS:                        # and those of the other libraries the project references
        for t in doc.get('types', []):
            if t['kind'] == 'enum' and not t['name'].startswith('_'):
                out.add(t['name'].lower())
                out.add(f"{doc['library'].lower()}.{t['name'].lower()}")
    _LIB_ENUMS = out
    return out


_DATE_RE = re.compile(r'^\s*(?:(\d{1,4})[/-](\d{1,2})[/-](\d{1,4}))?\s*(?:(\d{1,2}):(\d{2})(?::(\d{2}))?\s*(AM|PM)?)?\s*$', re.I)


def date_literal(text):
    """#m/d/yyyy hh:mm:ss AM# -> days since 30 Dec 1899 (VB date literals are always month/day/year)"""
    import datetime
    m = _DATE_RE.match(text)
    if not m or not (m.group(1) or m.group(4)):
        return None
    v = 0.0
    if m.group(1):
        a, b, c = int(m.group(1)), int(m.group(2)), int(m.group(3))
        if a > 31:
            y, mo, d = a, b, c                       # yyyy-mm-dd
        else:
            mo, d, y = a, b, c
        if y < 30:
            y += 2000
        elif y < 100:
            y += 1900
        v = (datetime.date(y, mo, d) - datetime.date(1899, 12, 30)).days
    if m.group(4):
        h, mi, s = int(m.group(4)), int(m.group(5)), int(m.group(6) or 0)
        ap = (m.group(7) or '').upper()
        if ap == 'PM' and h < 12:
            h += 12
        if ap == 'AM' and h == 12:
            h = 0
        t = (h * 3600 + mi * 60 + s) / 86400.0
        v = v + t if v >= 0 else v - t
    return float(v)


_VBA_VARIANT = None


def vba_variant_funcs():
    """the lower names of the functions of the VBA library that give a Variant (Hour, Year, TimeSerial ...): lbvc
    types some of them (Integer, Date), VB6 gives Len of them the length of the text (Len(Hour(Now)) = 2)"""
    global _VBA_VARIANT
    if _VBA_VARIANT is not None:
        return _VBA_VARIANT
    here = os.path.dirname(os.path.abspath(__file__))
    p = os.path.join(here, '..', '..', 'data', 'vb6', 'typelibs', 'VBA.json')
    out = set()
    try:
        for t in json.load(open(p, encoding='utf-8')).get('types', []):
            for m in t.get('members', []):
                if m.get('kind') == 'func' and m.get('returns') == 'Variant':
                    out.add(m['name'].lower())
    except (OSError, ValueError):
        pass
    _VBA_VARIANT = out
    return out


_VB_PROPS = None


def vb_prop_type(cls, prop):
    """the type of a property of an intrinsic control of VB6 (cls: TextBox, Label ...) from the VB library: Text of
    a TextBox is a String; None if not known"""
    global _VB_PROPS
    if _VB_PROPS is None:
        _VB_PROPS = {}
        here = os.path.dirname(os.path.abspath(__file__))
        p = os.path.join(here, '..', '..', 'data', 'vb6', 'typelibs', 'VB.json')
        try:
            for t in json.load(open(p, encoding='utf-8')).get('types', []):
                if t.get('kind') != 'interface' or not t['name'].startswith('_'):
                    continue
                for m in t.get('members', []):
                    ps = [q for q in m.get('params', []) if 'retval' not in q.get('flags', [])]
                    if m.get('invoke') == 'get' and not ps:
                        _VB_PROPS[(t['name'][1:].lower(), m['name'].lower())] = m.get('returns')
        except (OSError, ValueError):
            pass
    return _VB_PROPS.get((cls.lower(), prop.lower()))


_DISPIDS = None


def prop_dispids(cls):
    """{property name: its DISPID} of a control from the type libraries of data/vb6/typelibs (cls: "TextBox" or
    "MSComctlLib.Slider"): what an UpDown keeps in BuddyProperty (the corpus of PSC: Text of a TextBox 65547,
    Caption of a Label 65537; 0 the default property)"""
    global _DISPIDS
    if _DISPIDS is None:
        _DISPIDS = {}
        here = os.path.dirname(os.path.abspath(__file__))
        base = os.path.join(here, '..', '..', 'data', 'vb6', 'typelibs')
        try:
            names = sorted(os.listdir(base))
        except OSError:
            names = []
        for f in names:
            if not f.endswith('.json'):
                continue
            try:
                d = json.load(open(os.path.join(base, f), encoding='utf-8'))
            except (OSError, ValueError):
                continue
            if not isinstance(d, dict):
                continue
            lib = d.get('library', f[:-5])
            for t in d.get('types', []):
                if t.get('kind') not in ('interface', 'dispinterface') or not t['name'].startswith('_'):
                    continue
                m = {}
                for x in t.get('members', []):
                    if x.get('invoke') in ('get', 'let', 'prop') and x['name'] != '_Default' and x.get('memid') is not None:
                        m.setdefault(x['name'], int(x['memid']))
                key = t['name'][1:].lower()
                _DISPIDS.setdefault(key, m)
                _DISPIDS.setdefault(f"{lib}.{t['name'][1:]}".lower(), m)
    c = (cls or '').lower()
    return _DISPIDS.get(c) or _DISPIDS.get(c.split('.')[-1].replace('vb.', '')) or {}


_PARAMS = None


def member_params():
    """lower member name -> [(interface lower, [parameter names in order])] from every type library in
    data/vb6/typelibs: the order of named arguments (Item:=..., Key:=...) in late-bound calls"""
    global _PARAMS
    if _PARAMS is not None:
        return _PARAMS
    here = os.path.dirname(os.path.abspath(__file__))
    base = os.path.join(here, '..', '..', 'data', 'vb6', 'typelibs')
    out = {}
    docs = []
    for fn in sorted(os.listdir(base)) if os.path.isdir(base) else []:
        if not fn.endswith('.json') or fn == 'index.json':
            continue
        if fn.lower().startswith('msxml'):      # MSXML's IDispatch takes no named arguments (448 in VB6,
            continue                             # VB-TESTS/DEV-20/cnamed): the names go to the object
        try:
            docs.append(json.load(open(os.path.join(base, fn), encoding='utf-8')).get('types', []))
        except (OSError, ValueError):
            continue
    docs += [d.get('types', []) for d in EXT_DOCS]
    for types in docs:
        for t in types:
            if t.get('kind') not in ('dispatch', 'interface'):
                continue
            for m in t.get('members', []):
                ps = [p['name'] for p in m.get('params', []) if 'retval' not in p.get('flags', [])]
                if m.get('invoke') in ('let', 'set') and ps:
                    ps = ps[:-1]                 # the value of a Property Let is not a named argument
                lst = out.setdefault(m['name'].lower(), [])
                entry = (t['name'].lower(), ps)
                if entry not in lst:
                    lst.append(entry)
    _PARAMS = out
    return out
