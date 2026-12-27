# LinBASIC Studio - lbvc driver: VB6 project -> C -> native executable
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
import argparse, json, os, re, shutil, struct, subprocess, sys, tempfile

from .lexer import VBError
from .parser import parse_module
from .cgen import Compiler, CompInfo
from .project import load_project, load_source
from .project.vbp import codepage_number

HERE = os.path.dirname(os.path.abspath(__file__))
SRC_ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
NO_WINDOW = {'creationflags': 0x08000000} if os.name == 'nt' else {}   # CREATE_NO_WINDOW: tcc from the IDE


def host_target():
    """the system lbvc runs on: what a program is built for by default (the IDE of Windows: win32/win64)"""
    if os.name != 'nt':
        return 'linux'
    import struct
    return 'win64' if struct.calcsize('P') == 8 else 'win32'


def find_runtime():
    rt = os.environ.get('LBVC_RUNTIME') or os.path.join(SRC_ROOT, 'runtime')
    if os.name == 'nt':                         # the IDE of Windows: vbrt.h, <target>/dll and <target>/tcc
        if not os.path.exists(os.path.join(rt, 'vbrt.h')):
            raise SystemExit("lbvc: vbrt.h not found (set LBVC_RUNTIME)")
        return rt
    lib = os.path.join(rt, 'libvbrt.a')
    if not os.path.exists(lib) and os.path.exists(os.path.join(rt, 'build.sh')):
        subprocess.run(['sh', os.path.join(rt, 'build.sh')], check=True, stdout=subprocess.DEVNULL)
    if not os.path.exists(lib):
        raise SystemExit("lbvc: libvbrt.a not found (set LBVC_RUNTIME)")
    return rt


def load_module(path, encoding, consts=None):
    """(module name, syntax tree) of a .bas file; consts: the CondComp constants of the project"""
    sf = load_source(path, encoding=encoding)
    if sf.kind not in ('Module', 'Class', 'Form', 'UserControl', 'PropertyPage', 'UserDocument'):
        what = {'UserControl': 'user controls', 'UserDocument': 'user documents',
                'PropertyPage': 'property pages'}.get(sf.kind, sf.kind)
        raise VBError(f"{what} are not supported yet", 1, 1, path)
    if sf.kind == 'Form' and sf.root is not None and sf.root.type_name not in ('Form', 'MDIForm', 'UserControl'):
        raise VBError(f"{sf.root.type_name} is not supported yet", 1, 1, path)
    name = sf.name or os.path.splitext(os.path.basename(path))[0]
    hl = header_lines(path, encoding)
    code = sf.code
    if any(l.lstrip().startswith('#') for l in code):
        from .condcomp import preprocess
        code = preprocess(code, consts or {}, hl + 1, path)
    text = '\n' * hl + '\n'.join(code)    # keep the line numbers of the file
    ast = parse_module(text, path, name)
    ast.raw_code = list(sf.code)          # (every line, #If branches too: the spelling of names, comsrv.vb_spelling)
    ast.is_class = sf.kind in ('Class', 'Form', 'UserControl', 'PropertyPage', 'UserDocument')
    ast.vb_attrs = {n.lower(): v.strip('"').strip().lower() for n, v, _ in sf.attributes}
    ast.vb_attrs_raw = {n.lower(): v.strip().strip('"') for n, v, _ in sf.attributes}   # (VB_Description: its case)
    # MultiUse = 0 in the header of a class: SingleUse (an ActiveX EXE: a copy of the server for each object)
    ast.multiuse = not any(p.name.lower() == 'multiuse' and p.value in (0, '0') for p in (sf.class_props or []))
    # Persistable = 1 (Phase 24: the compiler decides where VB6 keeps it), DataBindingBehavior (PropertyChanged)
    ast.persistable = any(p.name.lower() == 'persistable' and str(p.value).strip() == '1' for p in (sf.class_props or []))
    # MTSTransactionMode (Phase 40): 0 NotAnMTSObject ... 4 RequiresNewTransaction
    ast.mts_mode = next((int(str(p.value).strip()) for p in (sf.class_props or [])
                         if p.name.lower() == 'mtstransactionmode' and str(p.value).strip().isdigit()), 0)
    ast.databinding = any(p.name.lower() == 'databindingbehavior' and str(p.value).strip() not in ('0', '')
                          for p in (sf.class_props or []))
    ast.is_form = sf.kind in ('Form', 'UserControl', 'PropertyPage', 'UserDocument')   # a user control: a form inside another form
    ast.is_uctl = sf.root is not None and sf.root.type_name == 'UserControl'
    # Phase 56: a user document (.dob) of an ActiveX Document project: a form inside the document host (Internet
    # Explorer, or the host window of the runtime), compiled as a user control is
    ast.is_udoc = sf.root is not None and sf.root.type_name == 'UserDocument'
    ast.is_ppg = sf.root is not None and sf.root.type_name == 'PropertyPage'   # a property page of an .ocx
    ast.form_root = sf.root if ast.is_form else None
    ast.form_dir = os.path.dirname(os.path.abspath(path))
    ast.form_enc = encoding
    return name, ast


def load_designer(path, encoding, consts=None):
    """the modules of a designer (.dsr): a DataEnvironment becomes a class with a default instance"""
    from .designers import designer_kind, dataenv_source, datareport_source, addin_source, userconn_source, \
        webclass_source, webclass_info, dhtml_source, dhtml_info
    sf = load_source(path, encoding=encoding)
    kind = designer_kind(sf)
    if kind not in ('DataEnvironment', 'DataReport', 'AddIn', 'UserConnection', 'WebClass', 'DHTMLPage'):
        raise VBError(f"the designer {sf.root.type_name if sf.root else ''} ({kind or 'unknown'}) is not supported yet", 1, 1, path)
    hl = header_lines(path, encoding)
    out = []
    mods = dataenv_source(sf) if kind == 'DataEnvironment' else addin_source(sf) if kind == 'AddIn' else \
        userconn_source(sf) if kind == 'UserConnection' else webclass_source(sf) if kind == 'WebClass' else \
        dhtml_source(sf, path) if kind == 'DHTMLPage' else datareport_source(sf, path)
    for name, (decls, user, procs), attrs in mods:
        if user:                                # the code of the .dsr keeps its line numbers
            if len(decls) > hl:
                hl2 = len(decls)
                lines = decls + user + procs
            else:
                lines = decls + [''] * (hl - len(decls)) + user + procs
        else:
            lines = decls + user + procs
        code = lines
        if any(l.lstrip().startswith('#') for l in code):
            from .condcomp import preprocess
            code = preprocess(code, consts or {}, 1, path)
        ast = parse_module('\n'.join(code), path, name)
        ast.is_class = True
        ast.vb_attrs = {n.lower(): str(v).strip('"').strip().lower() for n, v in attrs}
        ast.multiuse = True
        ast.is_form = False
        ast.is_uctl = False
        ast.form_root = None
        ast.form_dir = os.path.dirname(os.path.abspath(path))
        ast.form_enc = encoding
        ast.addin = kind == 'AddIn'             # the Connect of an add-in (phase 12.5)
        ast.uc_designer = kind == 'UserConnection'
        ast.webclass = kind == 'WebClass'       # a WebClass of an IIS Application (Phase 57)
        ast.wc_state = webclass_info(sf)['state'] if kind == 'WebClass' else 0
        ast.wc_nameinurl = webclass_info(sf)['nameinurl'] if kind == 'WebClass' else ''
        ast.dhtml = kind == 'DHTMLPage'         # a page of a DHTML Application (Phase 61)
        ast.dhtml_info = dhtml_info(sf, path) if kind == 'DHTMLPage' else None
        out.append((name, ast))
    return out


def webclass_file(path):
    """a .dsr of the WebClass designer (Phase 57)"""
    try:
        with open(path, 'rb') as f:
            head = f.read(400).decode('latin-1')
    except OSError:
        return False
    return '{17016CEE-E118-11D0-94B8-00A0C91110ED}' in head.upper()


def header_lines(path, encoding):
    """number of lines before the code: VERSION, BEGIN ... END block, Attribute lines"""
    with open(path, 'rb') as f:
        lines = f.read().decode(encoding, 'replace').splitlines()
    n, depth, blank = 0, 0, 0
    for ln in lines:
        u = ln.strip().upper()
        if not u and not depth and n:           # an empty line inside the header (after VERSION ...): the header
            blank += 1                          # goes on only if a header line follows
            continue
        if blank and not (u.startswith('BEGIN') or u.startswith('OBJECT') or u.startswith('ATTRIBUTE ')):
            break
        n, blank = n + blank, 0
        if depth or u.startswith('VERSION ') or u.startswith('BEGIN') or u.startswith('OBJECT ='):
            if u.startswith('BEGIN') or u.startswith('BEGINPROPERTY'):
                depth += 1
            elif u in ('END', 'ENDPROPERTY'):
                depth -= 1
            n += 1
            continue
        if u.startswith('ATTRIBUTE '):
            n += 1
            continue
        break
    return n


WARNINGS = []                                   # of the last compile_project


class CSource(str):
    """the C of a program, with the C units of the components compiled into it (.units)"""
    units = ()
    infos = ()
    component = False
    addin = False
    console = False                              # a Windows console program (Project Properties > Make)


COMPONENT_TYPES = {'oledll': 'an ActiveX DLL', 'oleexe': 'an ActiveX EXE', 'control': 'an ActiveX Control'}


# ---------------------------------------------------------------- the registry of components
def registry_path():
    """components.json: the ActiveX DLL / EXE projects made with LinBASIC Studio (Make registers them)"""
    p = os.environ.get('LBVC_REGISTRY')
    if p:
        return p
    if os.path.exists(os.path.join(SRC_ROOT, 'portable.ini')):     # the portable package of Windows
        return os.path.join(SRC_ROOT, 'settings', 'components.json')
    if os.name == 'nt':
        base = os.environ.get('APPDATA') or os.path.expanduser('~')
    else:
        base = os.environ.get('XDG_CONFIG_HOME') or os.path.join(os.path.expanduser('~'), '.config')
    return os.path.join(base, 'linbasic-studio', 'components.json')


def load_registry():
    import json
    try:
        with open(registry_path(), encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        return {}


def register_component(vbp_path, encoding='cp1252'):
    """Make of an ActiveX project: the registry names it (as VB6 registers the .dll / .exe)"""
    import json
    pr = load_project(vbp_path, encoding)
    reg = load_registry()
    classes, controls = [], []
    for kind, mname, rel in pr.members():
        if kind == 'Class':
            classes.append(mname)
        elif kind == 'UserControl':
            controls.append(mname)
    reg[pr.name.lower()] = {'name': pr.name, 'vbp': os.path.abspath(vbp_path), 'type': pr.type, 'classes': classes,
                            'controls': controls,
                            'exe': os.path.basename((pr.get('ExeName32') or '').strip('"').replace('\\', '/')) or
                            pr.name + {'oledll': '.dll', 'control': '.ocx'}.get(pr.type.lower(), '.exe')}
    os.makedirs(os.path.dirname(registry_path()), exist_ok=True)
    with open(registry_path(), 'w', encoding='utf-8') as f:
        json.dump(reg, f, indent=1, ensure_ascii=False)
    return pr.name


def _project_info(vbp, encoding):
    try:
        pr = load_project(vbp, encoding)
        return pr.name, pr.type.lower()
    except Exception:                           # noqa: BLE001 - a .vbp that cannot be read is no component
        return None, None


def find_components(pr, vbp_path, encoding):
    """the .vbp of the components a project uses: its project references (Reference=*\\A..., in a group),
    the projects named in its code (CreateObject("Proj.Class"), New / As Proj.Class) that the registry
    knows or that are in the same folder"""
    import re, glob
    out = []
    base = os.path.dirname(os.path.abspath(vbp_path))
    from .project.fsutil import ci_path
    ocx_files = set()                           # Object={GUID}#1.0#0; CtlPlus.ocx: an ActiveX control project
    for k, v in pr.entries:
        if v is None or k.strip() not in ('Reference', 'Object'):
            continue
        m = re.match(r'\s*\*\\A(.+?)\s*$', v)
        if m:
            p = ci_path(os.path.join(base, m.group(1).replace('\\', '/')))
            if os.path.exists(p):
                out.append(os.path.abspath(p))
        elif k.strip() == 'Object' and ';' in v:
            ocx_files.add(v.rsplit(';', 1)[1].strip().lower())
    names, bare, ctls = set(), set(), set()
    for kind, mname, rel in pr.members():
        try:
            text = open(pr.resolve(rel), 'rb').read().decode(encoding, 'replace')
        except OSError:
            continue
        # a form with the controls of a control project: Object = "*\ACtlPlus.vbp", Begin CtlPlus.ShapeLabel
        for rp in re.findall(r'(?im)^Object\s*=\s*"\*\\A([^"]+)"', text):
            p = ci_path(os.path.join(os.path.dirname(pr.resolve(rel)), rp.replace('\\', '/')))
            if os.path.exists(p):
                out.append(os.path.abspath(p))
        names |= {a.lower() for a in re.findall(r'(?im)^\s*Begin\s+([A-Za-z_]\w*)\.\w+\s+\w+', text)} - {'vb'}
        ctls |= {(a.lower(), b.lower()) for a, b in
                 re.findall(r'(?im)^\s*Begin\s+([A-Za-z_]\w*)\.(\w+)\s+\w+', text) if a.lower() != 'vb'}
        text = re.sub(r"'[^\n]*", '', text)
        # "Proj.Class" in any string (CreateObject("..."), a constant with the ProgID ...)
        names |= {a.lower() for a in re.findall(r'"\s*([A-Za-z_]\w*)\.[A-Za-z_]\w*\s*"', text)}
        # the Data Source of Provider=MSDAOSP in a connection string (Phase 66): "...;Data Source=Proj.Class;..."
        names |= {a.lower() for a in re.findall(r'(?i)Data\s+Source\s*=\s*([A-Za-z_]\w*)\.[A-Za-z_]\w*\s*[;"]', text)}
        names |= {a.lower() for a in re.findall(r'(?i)\b(?:new|as)\s+([A-Za-z_]\w*)\.\w+', text)}
        # a class named without its project (As CoffeeMonitor): a component that has it
        bare |= {a.lower() for a in re.findall(r'(?i)\b(?:new|as|implements)\s+([A-Za-z_]\w*)\b(?!\.)', text)}
    names.discard(pr.name.lower())
    own = {m.lower() for _, m, _ in pr.members()}
    bare -= own
    reg = load_registry()
    local, local_classes, local_ctls = {}, {}, {}   # the component projects next to this one
    for v in glob.glob(os.path.join(base, '*.[vV][bB][pP]')):
        if os.path.abspath(v) == os.path.abspath(vbp_path):
            continue
        try:
            lp = load_project(v, encoding)
        except Exception:                       # noqa: BLE001 - a .vbp that cannot be read is no component
            continue
        if lp.type.lower() not in COMPONENT_TYPES:
            continue
        local[lp.name.lower()] = os.path.abspath(v)
        if os.path.basename(lp.exe_name).lower() in ocx_files:
            out.append(os.path.abspath(v))
        for kind, mname, _ in lp.members():
            if kind == 'Class':
                local_classes.setdefault(mname.lower(), os.path.abspath(v))
            elif kind == 'UserControl':
                local_ctls.setdefault(mname.lower(), os.path.abspath(v))
    for e in reg.values():
        if e.get('exe', '').lower() in ocx_files and os.path.exists(e.get('vbp', '')):
            out.append(os.path.abspath(e['vbp']))
    for n in sorted(names):
        e = reg.get(n)
        if e and os.path.exists(e.get('vbp', '')):
            out.append(os.path.abspath(e['vbp']))
        elif n in local:
            out.append(local[n])
    # Begin RMControl7.RMCanvas of an .ocx whose library is named otherwise than the control project that makes
    # it (its source, RMControl7Sample, with the user control RMCanvas): the project that has that user control
    for lib, ctl in sorted(ctls):
        if lib in reg or lib in local or f'{lib}.{ctl}' in Compiler.SUPPORTED_OCX or f'{lib}.{ctl}' in Compiler.DB_OCX:
            continue
        if ctl in local_ctls:
            out.append(local_ctls[ctl])
            continue
        for e in reg.values():
            if e.get('type', '').lower() == 'control' and ctl in {c.lower() for c in e.get('controls', [])} \
                    and os.path.exists(e.get('vbp', '')):
                out.append(os.path.abspath(e['vbp']))
                break
    for n in sorted(bare):
        if n in local_classes:
            out.append(local_classes[n])
            continue
        for e in reg.values():
            if n in {c.lower() for c in e.get('classes', [])} and os.path.exists(e.get('vbp', '')):
                out.append(os.path.abspath(e['vbp']))
                break
    seen, res = set(), []
    for p in out:
        if p not in seen and os.path.abspath(p) != os.path.abspath(vbp_path):
            seen.add(p)
            res.append(p)
    return res


# the type libraries a project references (Reference=*\G{GUID}...): DAO, ADO
TYPELIB_GUIDS = {
    '{00025e01-0000-0000-c000-000000000046}': 'dao',      # DAO 3.6 (and 3.5, 3.51)
    '{00025e04-0000-0000-c000-000000000046}': 'dao',      # DAO 2.5/3.0 compatibility
    '{00000200-0000-0010-8000-00aa006d2ea4}': 'adodb',    # ADO 2.0
    '{00000201-0000-0010-8000-00aa006d2ea4}': 'adodb',    # ADO 2.1
    '{00000205-0000-0010-8000-00aa006d2ea4}': 'adodb',    # ADO 2.5
    '{00000206-0000-0010-8000-00aa006d2ea4}': 'adodb',    # ADO 2.6
    '{ef53050b-882e-4776-b643-eda472e8e3f2}': 'adodb',    # ADO 2.7
    '{2a75196c-d9eb-4129-b803-931327f72d5c}': 'adodb',    # ADO 2.8
    '{b691e011-1797-432e-907a-4d8c69339129}': 'adodb',    # ADO 6.0
    '{00000300-0000-0010-8000-00aa006d2ea4}': 'adodb',    # ADOR: the Recordset library of ADO (msador15.dll)
    '{00000600-0000-0010-8000-00aa006d2ea4}': 'adox',     # ADOX 2.x / 6.0: Microsoft ADO Ext. for DDL and Security
    '{ac3b8b4c-b6ca-11d1-9f31-00c04fc29d52}': 'jro',      # Microsoft Jet and Replication Objects 2.x (Phase 53 part 2)
    '{56bf9020-7a2f-11d0-9482-00a0c91110ed}': 'msbind',   # Microsoft Data Binding Collection
    '{6b263850-900b-11d0-9484-00a0c91110ed}': 'stdformat',   # Microsoft Data Formatting Object Library
    '{420b2830-e718-11cf-893d-00a0c9054228}': 'scripting',   # Microsoft Scripting Runtime (its constants)
    '{d63e0ce2-a0a2-11d0-9c02-00c04fc99c8e}': 'msxml',    # Microsoft XML, version 2.0 (msxml.dll): runtime/xml.c
    '{f5078f18-c551-11d3-89b9-0000f81fe221}': 'msxml',    # Microsoft XML, v2.6 / v3.0 / v4.0 / v6.0 (MSXML2)
    '{ee008642-64a8-11ce-920f-08002b369a33}': 'rdo',      # Microsoft Remote Data Object 2.0
    '{bd96c556-65a3-11d0-983a-00c04fc29e30}': 'rds',      # Microsoft Remote Data Services (msadco.dll; Phase 41)
    '{9381d8f6-0288-11d0-9501-00aa00b911a5}': 'rdsserver',   # Microsoft Remote Data Services Server (msadcf.dll)
    # an add-in (phase 12.5): the objects of the IDE through the host of the runtime (addin.c), late bound
    '{ef404e00-eda6-101a-8daf-00dd010f7ebb}': 'vbide',    # Microsoft Visual Basic 6.0 Extensibility (VB6EXT.OLB)
    '{2df8d04c-5bfa-101b-bde5-00aa0044de52}': 'office',   # Microsoft Office 8.0 Object Library (CommandBars)
    '{ac0714f2-3d04-11d1-ae7d-00a0c90f26f4}': 'addindesignerobjects',   # Add-In Designer/Instance Control Library
}


# type libraries the runtime implements itself, described by a document of data/vb6/typelibs/own (made from the
# type library: its interfaces, slots and records), so a project compiles without the library on the computer
OWN_TYPELIBS = {
    '{e1211242-8e94-11d1-8808-00c04fc2c602}': ('dxvblib', 'DxVBLib'),   # DirectX 7 for Visual Basic (Phase 18)
    '{e1211242-8e94-11d1-8808-00c04fc2c603}': ('dxvbliba', 'DxVBLibA'), # DirectX 8 for Visual Basic (Phase 20)
    # MTS / COM+ (Phase 40, runtime/mts.c): the COM+ Services Type Library (comsvcs.dll), and the libraries of MTS
    # that Windows 2000 and later give from comsvcs.dll too (Microsoft Transaction Server Type Library, mtxas.dll;
    # Transaction Context Type Library, txctx.dll)
    '{2a005c00-a5de-11cf-9e66-00aa00a3f464}': ('comsvcslib', 'COMSVCSLib'),
    '{74c08640-cedb-11cf-8b49-00aa00b8a790}': ('comsvcslib', 'COMSVCSLib'),
    '{7999fc20-d3c6-11cf-acab-00a024a55aef}': ('comsvcslib', 'COMSVCSLib'),
    # Phase 61: the Microsoft HTML Object Library and the DHTML Page library of a DHTML Application - their types
    # by name, late bound: Internet Explorer's objects on Windows, the bridge's of Qt WebEngine on Linux
    '{3050f1c5-98b5-11cf-bb82-00aa00bdce0b}': ('mshtml', 'MSHTML'),
    '{90290cca-f27d-11d0-8031-00c04fb6c701}': ('dhtmlpagelib', 'DHTMLPageLib'),
    # Phase 66: the Microsoft OLE DB Simple Provider 1.5 Library (simpdata.tlb): OLEDBSimpleProvider and its listener,
    # Implements of a class of the program; the provider MSDAOSP of the ADO of the runtime (runtime/db/ado_osp.inc)
    '{e0e270c2-c0be-11d0-8fe4-00a0c90a6341}': ('msdaosp', 'MSDAOSP'),
    # ... and the OLE DB Errors Type Library (msdaer.dll, oledb32.dll on Windows 7): its HRESULT constants (E_FAIL ...)
    '{c8b522d5-5cf3-11ce-ade5-00aa0044773d}': ('oledberror', 'OLEDBError'),
    # Phase 67: the Microsoft Message Queue Object Library (mqoa.dll, versions 1.0 to 4.0 share the GUID): Windows'
    # MSMQ by COM on Windows, the runtime's own queues on Linux (runtime/msmq.c)
    '{d7d6e071-dccd-11d0-aa4b-0060970debae}': ('msmq', 'MSMQ'),
}
_OWN_DOCS = {}


def own_typelib_doc(short):
    if short not in _OWN_DOCS:
        from .reflibs import DATA
        try:
            _OWN_DOCS[short] = json.load(open(os.path.join(DATA, 'own', short + '.json'), encoding='utf-8'))
        except (OSError, ValueError):
            _OWN_DOCS[short] = None
    return _OWN_DOCS[short]


class TypeLibs(set):
    """the type libraries of a project; .order: as the project lists them (Recordset of DAO or of ADO:
    the one listed first, as VB6 resolves it); .ext: the documents of the other libraries it references
    (reflibs.py, Phase 15.1); .missing: the descriptions of those not found (VB6's MISSING:)"""
    order = ()
    ext = ()
    missing = ()


def project_typelibs(pr):
    out = TypeLibs()
    order, ext, missing = [], [], []
    from .reflibs import known_libs, load_reference
    known = known_libs()
    vbp = os.path.abspath(pr.path) if getattr(pr, 'path', None) else None
    real = os.environ.get('LBVC_PROJECT_VBP')    # a run of the IDE compiles a copy: the project's own .vbp
    if vbp and real and os.path.basename(real).lower() == os.path.basename(vbp).lower():
        vbp = real
    pdir = os.path.dirname(vbp) if vbp else None
    for r in pr.references():
        if r.kind != 'G':
            continue
        own = OWN_TYPELIBS.get(r.guid.lower())
        if own:                                 # DirectX 7 for VB ...: the runtime's own (OWN_TYPELIBS)
            doc = own_typelib_doc(own[1])
            if doc is None:
                missing.append(r.description or r.path or r.guid)
                continue
            out.add(own[0])
            if all(d['guid'] != doc['guid'] for d in ext):
                ext.append(doc)
            continue
        lib = TYPELIB_GUIDS.get(r.guid.lower())
        if lib == 'dao' and r.guid.lower() == '{00025e01-0000-0000-c000-000000000046}' and \
                (r.version.split('.')[0] or '5').isdigit() and int(r.version.split('.')[0] or '5') < 5:
            out.add('dao35')                    # DAO 3.51 / 3.5 (4.0): Jet 3.5 (DBEngine.Version, FoxPro ...), phase 28
        if lib == 'dao' and r.guid.lower() == '{00025e04-0000-0000-c000-000000000046}':
            out.add('dao35')                    # the DAO 2.5/3.51 Compatibility Library of a VB3 project: DAO 3.51 and
            out.add('dao25')                    # the members of DAO 2.x, Dynaset, Snapshot, Table (phase 43)
        if lib == 'msxml' and os.environ.get('LBVC_MSXML') == 'com':
            lib = None                          # (LBVC_MSXML=com: MSXML by COM, as before Phase 20.8: tests/com)
        if lib:
            out.add(lib)
            if lib not in order:
                order.append(lib)
            if lib != 'msxml':
                continue
            # MSXML: DOMDocument and its nodes are the runtime's (xml.c); the rest of the library (SAX, XMLHTTP,
            # XSLTemplate ...) stays the library's, by COM, when its type library is there
        if lib == 'msxml':
            doc = load_reference(r, pdir, vbp)
            if doc is not None and all(d['guid'] != doc['guid'] for d in ext):
                from .cgen import MSXML_DOCS, MSXML_NAMES   # (the DOM is the runtime's: its types are not COM's,
                own = lambda n: n in MSXML_DOCS or n in MSXML_NAMES or n.startswith('ixmldom') or \
                    n in ('xmldomdocumentevents', 'ixmlerror')   # also when the type library is there)
                doc = dict(doc, types=[t for t in doc.get('types', []) if t.get('kind') == 'enum' or
                                       not own(t['name'].lower())])
                ext.append(doc)
            continue
        if r.guid.upper() in known:             # VBA, VB, stdole, the controls ...: data/vb6/typelibs has it
            continue
        doc = load_reference(r, pdir, vbp)
        if doc is None:
            missing.append(r.description or r.path or r.guid)
        elif all(d['guid'] != doc['guid'] for d in ext):
            ext.append(doc)
    from types import SimpleNamespace
    for o in pr.objects():                      # Object={GUID}#7.0#0; MSCAL.OCX: its type library, as VB6 has it
        if not o.guid or o.guid.upper() in known or TYPELIB_GUIDS.get(o.guid.lower()):
            continue
        ref = SimpleNamespace(kind='G', guid=o.guid, version=o.version, lcid=o.lcid, path=o.file, description=o.file)
        doc = load_reference(ref, pdir, vbp)
        if doc is not None and all(d['guid'] != doc['guid'] for d in ext):
            ext.append(doc)
    out.order = tuple(order)
    out.ext = tuple(ext)
    out.missing = tuple(missing)
    return out


def uses_db(csrc):
    return '/* lbvc:db */' in csrc or any('/* lbvc:db */' in u for _, u in getattr(csrc, 'units', ()))


ORDER_MODES = ('pcode', 'fast', 'small', 'noopt')
ORDER_FLAGS = ('overflow', 'bounds', 'flpoint', 'unrounded')
PCODE = ('pcode', False, False, False, False)


def parse_order(spec):
    """--order MODE[,overflow][,bounds][,flpoint][,unrounded] -> (mode, Remove Integer Overflow Checks,
    Remove Array Bounds Checks, Remove Floating Point Error Checks, Allow Unrounded Floating Point Operations)"""
    parts = [x.strip().lower() for x in spec.split(',') if x.strip()]
    if not parts or parts[0] not in ORDER_MODES or any(x not in ORDER_FLAGS for x in parts[1:]):
        raise ValueError(f"invalid --order: {spec} (pcode, fast, small or noopt, then ,overflow ,bounds ,flpoint "
                         f",unrounded)")
    mode = 'fast' if parts[0] == 'small' else parts[0]
    if mode == 'pcode':                         # P-code has none of the advanced optimizations (VB6)
        return PCODE
    return (mode,) + tuple(f in parts[1:] for f in ORDER_FLAGS)


def project_order(pr):
    """the code VB6 makes with the settings of the project (Compile tab): P-code, native Fast/Small or No
    Optimization, and the advanced optimizations that change what a program does"""
    def flag(key):
        return (pr.get(key, '0') or '0').strip() not in ('0', '')
    if (pr.get('CompilationType', '0') or '0').strip() == '-1':
        return PCODE
    mode = 'noopt' if (pr.get('OptimizationType', '0') or '0').strip() == '2' else 'fast'
    return (mode, flag('OverflowCheck'), flag('BoundsCheck'), flag('FlPointCheck'), flag('UnroundedFP'))


def tlb_modules(docs, modules, encoding, file):
    """the hidden modules of the records and of the DLL entries of the referenced type libraries (tlbdecl.py)"""
    from .tlbdecl import sources
    texts = []
    for _, ast in modules:
        try:
            texts.append(open(ast.file, 'rb').read().decode(encoding, 'replace'))
        except (OSError, AttributeError, TypeError):
            pass
    out = []
    for name, text, wides, lib in sources(docs, texts, [m for m, _ in modules]):
        ast = parse_module(text, file, name)
        ast.is_class = ast.is_form = ast.is_uctl = False
        ast.vb_attrs, ast.form_root, ast.multiuse = {'vb_name': name.lower()}, None, True
        ast.form_dir, ast.form_enc = os.path.dirname(os.path.abspath(file)), encoding
        ast.tlb_module = True
        ast.tlb_lib = (lib or '').lower()      # oleexp.SHCreateItemFromParsingName: the library before it
        ast.tlb_lib_name = lib or ''
        for it in ast.items:
            w = wides.get(getattr(it, 'name', '').lower()) if getattr(it, 'kind', None) == 'proc' else None
            for p in (it.params if w else ()):
                if p.name.lower() in w:
                    p.wide = True               # [in] LPWSTR: the String as it is (Unicode)
                if p.name.lower() + ':bstr' in w:
                    p.bstr = True               # a BSTR (ByVal or ByRef): as COM has it
            for x in (w or ()):
                if x.startswith(':retval:'):    # [out, retval]: the Function's value (cgen call_dll)
                    it.tlb_retval = x[8:]
                if x.startswith(':recret:'):    # a record returned by value: its address first (cgen call_dll)
                    it.tlb_recret = x[8:]
                if x.startswith(':let:'):       # [propput] of the module: MemLong(a) = v (cgen s_assign)
                    it.tlb_let = x[5:]
        out.append((name, ast))
    return out


def _is_vbp(path):
    """a project: a .vbp, or a .MAK VB6 saved (Key=Value lines; a .MAK of VB3 is converted first: mak_input)"""
    p = path.lower()
    if p.endswith('.vbp'):
        return True
    if p.endswith('.mak'):
        from .project.vb3 import is_vb3_mak
        return not is_vb3_mak(path)
    return False


def mak_input(path, encoding):
    """a .MAK of VB3 (phase 43): the project VB6 makes of it (the IDE's conversion, lbstudio/vb3conv.py) in a
    folder of its own, and its .vbp; any other input as it is"""
    from .project.vb3 import is_vb3_mak
    if not is_vb3_mak(path):
        return path
    for d in (os.path.join(SRC_ROOT, 'lib'), os.path.join(SRC_ROOT, 'ide')):   # (lib: the PyQt6 of the AppImage)
        if os.path.isdir(d) and d not in sys.path:
            sys.path.insert(0, d)
    from lbstudio import vbmodel
    from lbstudio.vb3conv import _ask_default
    old = vbmodel.LOAD_ASK                      # nobody to ask: VB6's answers, and Add to the DAO 2.5 question (the
    vbmodel.LOAD_ASK = lambda kind, **kw: ("add", False) if kind == "dao" else _ask_default(kind, **kw)  # code of VB3
    try:                                        # that uses DAO 2.x compiles: the Compatibility Library)
        p = vbmodel.VBProject.open(path, encoding)
    finally:
        vbmodel.LOAD_ASK = old
    folder = tempfile.mkdtemp(prefix='lbvc-mak-')
    vbp = p.write_copy(folder)
    target = os.path.join(folder, os.path.splitext(os.path.basename(path))[0] + '.vbp')
    os.replace(vbp, target)
    return target


def compile_project(inputs, encoding='cp1252', debug=False, as_component=False, _done=None, order=None, ide=False,
                    com_syskind=0):
    """inputs: one .vbp, or .bas files -> CSource (the C of the program; .units: the C of the
    components it uses) and the project name. order: (mode, no overflow checks, no bounds checks) of
    the evaluation order (see evalorder.py); None: the settings of the .vbp (P-code for .bas files).
    ide: a run of the IDE (as VB6's Run): the order of P-code and Debug.Print; else a made program, which has no
    Debug.Print (VB6 leaves it out, with its arguments) unless debug"""
    modules, name, startup = [], 'Project1', 'Sub Main'
    from . import parser as _parser
    _parser.RECOVER = bool(debug or ide)          # Compile On Demand: a syntax error stays in its procedure
    if ide and order is None:
        order = PCODE
    order_set = order
    typelibs = set()
    app = {}
    comps, units = [], []
    missing = []
    _done = {} if _done is None else _done        # vbp -> (CompInfo, units) of components already compiled
    component = False
    addin = []
    console_prj = False
    project_cp = 0
    project_theme = 0
    case_files = []                               # (casing.py: the files in the order of the project)
    if len(inputs) == 1 and _is_vbp(inputs[0]):
        pr = load_project(inputs[0], encoding)
        if pr.codepage and pr.codepage != encoding:   # the code page of its files ([LinBASIC] CodePage) decides
            encoding = pr.codepage
            pr = load_project(inputs[0], encoding)
        name = pr.name
        console_prj = pr.console
        project_cp = codepage_number(pr.codepage)
        project_theme = pr.theme
        exe = os.path.splitext(os.path.basename(pr.exe_name))[0]
        app = {'title': pr.get('Title', name), 'exename': exe,
               'major': int(pr.get('MajorVer', '1') or 1), 'minor': int(pr.get('MinorVer', '0') or 0),
               'revision': int(pr.get('RevisionVer', '0') or 0), 'comments': pr.get('VersionComments', ''),
               'companyname': pr.get('VersionCompanyName', ''), 'filedescription': pr.get('VersionFileDescription', ''),
               'legalcopyright': pr.get('VersionLegalCopyright', ''), 'legaltrademarks': pr.get('VersionLegalTrademarks', ''),
               'productname': pr.get('VersionProductName', ''), 'helpfile': pr.get('HelpFile', '')}
        vbp = os.path.abspath(pr.path) if getattr(pr, 'path', None) else os.path.abspath(inputs[0])
        real = os.environ.get('LBVC_PROJECT_VBP')  # a run of the IDE compiles a copy: the project's own folder
        if real and os.path.basename(real).lower() == os.path.basename(vbp).lower():
            vbp = real
        app['dir'] = os.path.dirname(os.path.abspath(vbp))   # (Declare ... Lib "x.obj": relative to it)
        startup = pr.startup or 'Sub Main'
        if order_set is None:
            order = project_order(pr)
        typelibs = project_typelibs(pr)
        ptype = pr.type.lower()
        if ptype not in ('exe',) and ptype not in COMPONENT_TYPES:
            raise VBError(f"this project is a {pr.type} project, which LinBASIC Studio does not compile", 0, 0, inputs[0])
        component = as_component or ptype in ('oledll', 'control') or (ptype == 'oleexe' and bool(com_syskind))
        # Phase 56: an ActiveX Document project on Linux is a program: the host of its documents (Windows: a COM
        # server Internet Explorer opens, as VB6's)
        udoc_prj = any(k == 'UserDocument' for k, _, _ in pr.members())
        if udoc_prj and not com_syskind and not as_component:
            component = False
        res = pr.get('ResFile32', '').strip('"')
        if res and component:
            # a component's own resources (SimplyVBUnit's SVBUnit.RES: its LoadResString), as a DLL / OCX of VB6
            # has them: a table of its unit (cgen res_code, builtins LoadResString)
            from .project.resfile import read_res
            rp = pr.resolve(res)
            if os.path.exists(rp):
                app['res'] = read_res(rp)
                app['res_path_comp'] = rp       # (a server tcc makes: its resources too, peres.py - GitHub issue #14)
        elif res:
            from .project.resfile import read_res
            rp = pr.resolve(res)
            if not os.path.exists(rp):
                if not (ide or debug):
                    raise VBError(f"resource file not found: {res}", 0, 0, inputs[0])
                # a run in the IDE: VB6 says so and goes on without it (LoadResString ... then fail: 326)
                missing.append(f"{inputs[0]}:0:0: warning: resource file not found: {res} (the project is loaded without it)")
            else:
                app['res'] = read_res(rp)
                app['res_path'] = rp            # (Windows: linked as the resources of the .exe, as VB6: its manifest)
        from .condcomp import parse_condcomp
        consts = parse_condcomp(pr.get('CondComp', ''))
        from . import designers as _dsg
        _dsg.CURRENT_PROJECT = name             # (Phase 57: the ProgIDs of the WebClasses)
        for kind, mname, rel in pr.members():
            path = pr.resolve(rel)
            case_files.append(path)
            if kind == 'PropertyPage' and not (com_syskind and ptype == 'control' and not as_component):
                continue                        # design time only: the program does not need it (an .ocx: its pages)
            if kind == 'Designer':
                modules.extend(load_designer(path, encoding, consts))
                continue
            if kind not in ('Module', 'Class', 'Form', 'UserControl', 'PropertyPage', 'UserDocument'):
                raise VBError(f"{kind} {mname} is not supported yet", 0, 0, path)
            if (ide or debug) and not os.path.isfile(path):
                # a run in the IDE: VB6 says the file is not found and goes on loading the project without it
                missing.append(f"{inputs[0]}:0:0: warning: file not found: {rel} (the project is loaded without it)")
                continue
            modules.append(load_module(path, encoding, consts))
        # an add-in (the Connect designer, phase 12.5): made as a program, the host of the runtime talks with the IDE
        addin = [m for m, a in modules if getattr(a, 'addin', False)]
        if addin and not as_component:
            from .designers import addin_host_source
            hast = parse_module('\n'.join(addin_host_source(addin[0])), inputs[0], 'LbAddInHost')
            hast.is_class = hast.is_form = hast.is_uctl = False
            hast.vb_attrs, hast.multiuse, hast.form_root = {'vb_name': 'lbaddinhost'}, True, None
            hast.form_dir, hast.form_enc = os.path.dirname(os.path.abspath(inputs[0])), encoding
            modules.append(('LbAddInHost', hast))
            component = False
            startup = 'Sub Main'
        # an IIS Application (Phase 57): on Linux (and with --webserver) a program - the web server of the runtime with
        # its WebClasses (designers.webclass_host_source); for Windows the COM server IIS runs (the .asp of VB6)
        webcls = [(m, getattr(a, 'wc_state', 1) or 1) for m, a in modules if getattr(a, 'webclass', False)]
        if webcls and not com_syskind and not as_component:
            from .designers import webclass_host_source
            hl, fl = webclass_host_source(webcls)
            hast = parse_module('\n'.join(hl), inputs[0], 'LbWebClassHost')
            hast.is_class = hast.is_form = hast.is_uctl = False
            hast.vb_attrs, hast.multiuse, hast.form_root = {'vb_name': 'lbwebclasshost'}, True, None
            hast.form_dir, hast.form_enc = os.path.dirname(os.path.abspath(inputs[0])), encoding
            modules.append(('LbWebClassHost', hast))
            fast = parse_module('\n'.join(fl), inputs[0], 'LbWebClassFactory')
            fast.is_class = True
            fast.is_form = fast.is_uctl = False
            fast.vb_attrs = {'vb_name': 'lbwebclassfactory'}
            fast.multiuse, fast.form_root = True, None
            fast.form_dir, fast.form_enc = os.path.dirname(os.path.abspath(inputs[0])), encoding
            modules.append(('LbWebClassFactory', fast))
            component = False
            startup = 'Sub Main'
        # a DHTML Application (Phase 61): on Linux (and with --dhtml-host) a program - the host of the runtime that shows
        # its pages (Qt WebEngine) with a factory of their classes (designers.dhtml_host_source); for Windows the
        # ActiveX DLL Internet Explorer makes the objects of (VB6's), with the pages Make writes
        dhpages = [(m, a) for m, a in modules if getattr(a, 'dhtml', False)]
        if dhpages and not com_syskind and not as_component:
            from .designers import dhtml_host_source
            pg = [(m, dhtml_own_clsid(name, m), dhtml_page_file(name, m, a.dhtml_info), a.dhtml_info['id'] or m)
                  for m, a in dhpages]
            start = (pr.get('DebugStartupComponent', '') or '').strip().strip('"').lower()
            pg.sort(key=lambda x: 0 if x[0].lower() == start else 1)
            hl, fl = dhtml_host_source(pg, name)
            hast = parse_module('\n'.join(hl), inputs[0], 'LbDhtmlHost')
            hast.is_class = hast.is_form = hast.is_uctl = False
            hast.vb_attrs, hast.multiuse, hast.form_root = {'vb_name': 'lbdhtmlhost'}, True, None
            hast.form_dir, hast.form_enc = os.path.dirname(os.path.abspath(inputs[0])), encoding
            modules.append(('LbDhtmlHost', hast))
            fast = parse_module('\n'.join(fl), inputs[0], 'LbDhtmlFactory')
            fast.is_class = True
            fast.is_form = fast.is_uctl = False
            fast.vb_attrs = {'vb_name': 'lbdhtmlfactory'}
            fast.multiuse, fast.form_root = True, None
            fast.form_dir, fast.form_enc = os.path.dirname(os.path.abspath(inputs[0])), encoding
            modules.append(('LbDhtmlFactory', fast))
            component = False
            startup = 'Sub Main'
        # the components it uses: each compiled as a C unit of its own (its names cannot clash)
        for cv in find_components(pr, inputs[0], encoding):
            key = os.path.abspath(cv)
            if key not in _done:
                _done[key] = None                     # (a component that uses itself through another)
                # a run (IDE, --debug): the component Compile On Demand too, as VB6 runs a project group; one that
                # cannot be compiled at all (a type of a library this computer does not have: SSubTimer.EMsgResponse)
                # is left out, its controls empty boxes, as VB6 loads a form whose control does not load
                try:
                    csrc, cname = compile_project([cv], encoding, debug, True, _done, order_set, ide)
                except VBError as e:
                    if not (ide or debug):
                        raise
                    missing.append(f"{cv}:0:0: warning: the component could not be compiled ({e}): it is left out")
                    continue
                _done[key] = (list(csrc.infos) + [csrc.info], list(csrc.units) + [(cname, str(csrc))])
            if _done[key] is None:
                continue
            infos, cunits = _done[key]
            for info in infos:                    # with the components it uses itself (registered too)
                if all(info.name != c.name for c in comps):
                    comps.append(info)
            for u in cunits:
                if all(u[0] != x[0] for x in units):
                    units.append(u)
        # Implements of an interface of a component: the class is compiled into this program too
        have = {m.lower() for m, _ in modules}
        import re
        for mname, ast in list(modules):
            text = '\n'.join(open(ast.file, 'rb').read().decode(encoding, 'replace').splitlines())
            for iname in re.findall(r'(?im)^\s*implements\s+(?:\w+\.)?(\w+)', text):
                if iname.lower() in have:
                    continue
                for ci in comps:
                    c = ci.classes.get(iname.lower())
                    if c is not None and getattr(c, 'src_file', None):
                        m = load_module(c.src_file, encoding, consts)
                        m[1].vb_owner = ci.name           # the class of the component, not of this project
                        modules.append(m)
                        have.add(iname.lower())
                        break
    else:
        for p in inputs:
            modules.append(load_module(p, encoding))
        case_files = list(inputs)
        name = os.path.splitext(os.path.basename(inputs[0]))[0]
    from .symbols import set_ext_libs
    set_ext_libs(getattr(typelibs, 'ext', ()))    # the other type libraries it references (Phase 15.1)
    if getattr(typelibs, 'ext', ()):              # their records and modules of DLL entries: Types and Declares
        modules.extend(tlb_modules(typelibs.ext, modules, encoding, inputs[0]))
    # a control of an .ocx named otherwise than the control project compiled for it (RMControl7.RMCanvas made by
    # RMControl7Sample): the form has the user control of that project
    if comps:
        known = {c.name.lower() for c in comps} | {name.lower(), 'vb'}
        for _m, ast in modules:
            root = getattr(ast, 'form_root', None)
            if root is None:
                continue
            for c in root.walk():
                lib = c.library.lower()
                if not lib or lib in known or c.cls.lower() in Compiler.SUPPORTED_OCX or c.cls.lower() in Compiler.DB_OCX:
                    continue
                for ci in comps:
                    u = ci.classes.get(c.type_name.lower())
                    if u is not None and getattr(u, 'is_uctl', False):
                        c.cls = f"{ci.name}.{u.name}"
                        break
    ptype_of = ptype if len(inputs) == 1 and _is_vbp(inputs[0]) else 'exe'
    # the properties of the user controls on its forms as VB6's Make / Run gives them: what their WriteProperties
    # writes (makebags.py, oracle VB-TESTS/AXIS-TB2)
    if len(inputs) == 1 and _is_vbp(inputs[0]) and not component and not as_component:
        from .makebags import make_bags
        make_bags(inputs[0], modules, name, comps, encoding, missing.append)
    com_server = bool(com_syskind and component and not as_component and ptype_of in ('oledll', 'oleexe', 'control'))
    # the hooks of the debugger: a program, or a COM server of Windows made for a run of the IDE (F5 of an ActiveX
    # DLL / Control: its code breaks in the IDE while another program calls it; comserver.c finds the IDE by the
    # <server>.dbg the IDE writes next to it)
    # a component compiled into a program: the hooks of the debugger in its code, idle unless a debugger is there (a
    # run of the component in the IDE: vb_dbg_component, debug.c; LBVC_COMPONENT_HOOKS=0 leaves them out)
    hooks = bool(as_component and not com_server and os.environ.get('LBVC_COMPONENT_HOOKS', '1') != '0')
    comp = Compiler(modules, name, startup, app, debug=(debug and (not component or com_server)) or hooks,
                    component=component, components=comps)
    comp.comp_hooks = hooks
    # the spelling VB6 gives each name (casing.py): the names of late-bound calls go to IDispatch so
    from .casing import build as case_build
    comp.case_table = case_build(case_files, name if len(inputs) == 1 and _is_vbp(inputs[0]) else None, encoding)
    comp.ptype = ptype_of
    comp.vbp_project = pr if len(inputs) == 1 and _is_vbp(inputs[0]) else None
    if com_server:
        from . import comsrv                      # a COM server of Windows (Phase 21): its type library and vtables
        comp.com_server = lambda c: comsrv.build(c, pr, com_syskind)
    comp.typelibs = typelibs
    comp.from_vbp = len(inputs) == 1 and _is_vbp(inputs[0])
    comp.order = order or PCODE
    comp.keep_debug = bool(debug or ide)
    comp.on_demand = bool(debug or ide) and os.environ.get('LBVC_NO_ON_DEMAND') != '1'   # Compile On Demand, as a run in the VB6 IDE
    comp.on_demand_warn = not ide
    comp.project_cp = project_cp
    comp.project_theme = project_theme
    csrc = CSource(comp.compile())
    csrc.console = bool(console_prj) or os.environ.get('LBVC_CONSOLE', '') not in ('', '0')
    csrc.plugin_host = os.environ.get('LBVC_PLUGIN_HOST', '') not in ('', '0') or bool(
        len(inputs) == 1 and _is_vbp(inputs[0]) and
        (pr.section_get('LinBASIC', 'PluginHost') or '').strip().lower() in ('1', 'true', 'yes'))
    csrc.resfile = app.get('res_path') if isinstance(app, dict) else None
    csrc.resfile_comp = app.get('res_path_comp') if isinstance(app, dict) else None
    csrc.units = tuple(units)
    csrc.infos = tuple(comps)
    csrc.component = component
    csrc.addin = bool(addin) and not as_component
    # Phase 57: the WebClasses of an IIS Application (name, NameInURL, StateManagement): Make writes their .asp
    csrc.webclasses = tuple((m, getattr(a, 'wc_nameinurl', '') or m, getattr(a, 'wc_state', 1) or 1)
                            for m, a in modules if getattr(a, 'webclass', False))
    # Phase 61: the pages of a DHTML Application (class, info): Make writes their .htm
    csrc.dhtml_pages = tuple((m, a.dhtml_info) for m, a in modules if getattr(a, 'dhtml', False))
    csrc.project_name = name
    csrc.comp = comp                              # (the COM server of an ActiveX project: comsrv.py)
    csrc.project = pr if len(inputs) == 1 and _is_vbp(inputs[0]) else None
    if component:
        files = {m.lower(): a.file for m, a in modules}
        exposed = {}
        for k, ci in comp.classes.items():
            # its user controls too - every one of an ActiveX control project: the .ctl may say VB_Exposed = False
            # when the same file also serves Standard EXE projects (wqweto's ctxWinsock of WinsockTls.ocx)
            if (ci.exposed or (ci.is_uctl and ptype_of == 'control')) and (not ci.is_form or ci.is_uctl):
                ci.src_file = files.get(k)
                exposed[k] = ci
        csrc.info = CompInfo(name, comp.reg_name, exposed)
        csrc.info.consts = {key: (sy.value, sy.t) for k in exposed for key, sy in comp.mscopes.get(k, {}).items()
                            if sy.kind == 'const' and getattr(sy, 'enum_member', False) and sy.public}
        csrc.info.enums = {key for k in exposed for key, sy in comp.mscopes.get(k, {}).items()
                           if sy.kind == 'enum' and getattr(sy, 'public', True)}         # As enmMouseEvent in the program that uses it: a Long
        csrc.info.uses_forms = '/* lbvc:forms */' in csrc
        # its Public Types (of its public classes and user controls, and those it has from its own components): the
        # program that uses it gets a copy of each (Dim c As Comp.ChartItem, a Variant holding one, an event)
        csrc.info.types = {k: it for k, it in comp.udts.items()
                           if getattr(it, 'public_obj', False) or getattr(it, 'imported', False)}
    global WARNINGS
    WARNINGS = missing + [f"{f}:0:0: warning: {m}" for f, _, m in comp.warnings]
    return csrc, name


def _stale(lib, sources):
    """the library is missing or older than one of its sources"""
    if not os.path.exists(lib):
        return True
    t = os.path.getmtime(lib)
    return any(os.path.exists(s) and os.path.getmtime(s) > t for s in sources)


def ensure_runtime(rt):
    """build libvbrt.a (and libvbforms.a) again when the sources of the runtime are newer"""
    import glob
    if os.access(rt, os.W_OK) and _stale(os.path.join(rt, 'libvbrt.a'),
                                         glob.glob(os.path.join(rt, '*.c')) + glob.glob(os.path.join(rt, '*.h'))):
        subprocess.run(['sh', os.path.join(rt, 'build.sh')], check=True, stdout=subprocess.DEVNULL)


TARGETS = {'win64': 'x86_64-w64-mingw32', 'win32': 'i686-w64-mingw32'}


# a C unit too big for the optimizer (the 107 MB unit of fafalone's ucShellBrowse, a registered user control: gcc -O1
# took more than 20 minutes, mingw -O1 more than 40): compiled on its own with -O0, as VB6's own compile is seconds
BIG_UNIT = int(os.environ.get('LBVC_BIG_UNIT', str(24 << 20)))


def unit_opt(c):
    try:
        return '-O0' if os.path.getsize(c) > BIG_UNIT else '-O1'
    except OSError:
        return '-O1'


def big_units_to_objects(cc, flags, cfiles):
    """the big units of cfiles compiled to objects (-O0) with cc and flags; the list with those objects instead"""
    out = []
    for c in cfiles:
        if c.endswith('.c') and unit_opt(c) == '-O0':
            obj = c[:-2] + '.big.o'
            r = subprocess.run([cc, '-O0'] + flags + ['-c', c, '-o', obj], capture_output=True, text=True)
            if r.returncode != 0:
                sys.stderr.write(r.stderr)
                raise SystemExit("lbvc: C compiler failed (this is a bug in lbvc)")
            out.append(obj)
        else:
            out.append(c)
    return out


def mingw_cc(target, cxx=False):
    """the mingw-w64 compiler of a Windows target (posix threads: what Qt for Windows needs)"""
    t = TARGETS[target]
    tool = 'g++' if cxx else 'gcc'
    for name in (f"{t}-{tool}-posix", f"{t}-{tool}"):
        p = shutil.which(name)
        if p:
            return p
    raise SystemExit(f"lbvc: {t}-{tool} not found - install mingw-w64 (sudo apt install mingw-w64)")


def windows_kit(rt, target):
    """runtime/<target>: libvbrt.a, libvbforms.a and qt/ (bin, lib, plugins) of Qt for Windows"""
    kit = os.path.join(rt, target)
    lib = os.path.join(kit, 'libvbrt.a')
    if _stale(lib, [os.path.join(rt, f) for f in os.listdir(rt) if f.endswith(('.c', '.h', '.inc'))]) and os.access(rt, os.W_OK):
        r = subprocess.run(['sh', os.path.join(rt, 'build-win.sh'), target], capture_output=True, text=True)
        if r.returncode != 0:
            sys.stderr.write(r.stdout + r.stderr)
            raise SystemExit(f"lbvc: the runtime for {target} could not be built")
    if not os.path.exists(lib):
        raise SystemExit(f"lbvc: {lib} not found")
    return kit


def qt_major(kit):
    """the Qt of a Windows kit: 5 (Qt 5.15, Windows 7 and later) or 6"""
    return 5 if os.path.exists(os.path.join(kit, 'qt', 'bin', 'Qt5Core.dll')) else 6


def windows_dlls(kit, target, exe, forms):
    """the DLLs next to the .exe, so that the folder runs on any Windows (portable)"""
    dest = os.path.dirname(os.path.abspath(exe))
    for src, rel in windows_dll_list(kit, target, forms):
        if os.path.exists(src):
            d = os.path.join(dest, os.path.dirname(rel))
            os.makedirs(d, exist_ok=True)
            shutil.copyfile(src, os.path.join(dest, rel))
        elif rel.startswith(('Qt5', 'Qt6', 'platforms')) or rel.startswith('lib'):
            raise SystemExit(f"lbvc: {src} not found (the Qt for {target} of LinBASIC Studio is missing)")


def windows_dll_list(kit, target, forms):
    """[(file, name in the folder of the .exe)]: the DLLs of Qt (and its plugins) and of the C++ runtime of
    mingw that a program with forms needs next to it"""
    names = []
    qt = os.path.join(kit, 'qt')
    if forms:
        q = f"Qt{qt_major(kit)}"
        for n in (f'{q}Core.dll', f'{q}Gui.dll', f'{q}Widgets.dll'):
            names.append((os.path.join(qt, 'bin', n), n))
        for sub, n in (('platforms', 'qwindows.dll'), ('imageformats', 'qgif.dll'), ('imageformats', 'qico.dll'),
                       ('imageformats', 'qjpeg.dll'), ('styles', 'qwindowsvistastyle.dll')):
            names.append((os.path.join(qt, 'plugins', sub, n), os.path.join(sub, n)))
    # the C++ runtime of mingw (Qt needs it; the program itself is linked with -static)
    if forms:
        for n in ('libstdc++-6.dll', 'libwinpthread-1.dll',
                  'libgcc_s_seh-1.dll' if target == 'win64' else 'libgcc_s_dw2-1.dll'):
            p = os.path.join(qt, 'bin', n)             # the kit has them (stripped)
            if not os.path.exists(p):
                p = subprocess.run([mingw_cc(target), f'-print-file-name={n}'], capture_output=True, text=True).stdout.strip()
            names.append((p, n))
    return names


def runtime_files(csrc, rt, target, exe=None):
    """[(file, name)]: what a made program needs next to it, so that its folder runs on another computer as
    it is (the portable package, lbvc --package): on Windows the DLLs of the runtime (tcc) and of Qt, on
    Linux libvbforms.so when the program was linked with it (tcc). Qt for Linux: the system's."""
    forms, db = uses_forms(csrc, target), uses_db(csrc)
    if target in TARGETS:
        kit = os.path.join(rt, target)
        files = []
        if use_tcc(target):
            files = [(os.path.join(kit, 'dll', n + '.dll'), n + '.dll')
                     for n in ['vbrt'] + (['vbdb'] if db else []) + (['vbforms'] if forms else [])]
        return files + windows_dll_list(kit, target, forms)
    files = []
    if forms and exe and os.path.exists(exe):
        with open(exe, 'rb') as f:
            if b'libvbforms.so' in f.read():
                files.append((os.path.join(rt, 'forms', 'libvbforms.so'), 'libvbforms.so'))
    web = web_so(rt) if uses_web(csrc) else None   # the WebBrowser on Qt WebEngine (Phase 34): lib/, with Qt
    if web:
        files.append((web, 'lib/libvbweb.so'))
    if uses_com(csrc) and comhost_exe(rt):      # COM: the host in Wine (15.6)
        files.append((comhost_exe(rt), 'lbcomhost.exe'))
    files += openssl_files(csrc)
    files += d3d11_files(csrc)
    return files


D3D11_LIBS = ('libdxvk_d3d11.so.0', 'libdxvk_dxgi.so.0', 'libvkd3d-utils.so.1', 'libvkd3d-shader.so.1', 'libvkd3d.so.1')


def uses_d3d11(csrc):
    """the program declares d3d11.dll, dxgi.dll or d3dcompiler_*.dll (the type library VBD3D11 too): on Linux the
    forms runtime gives them DXVK and vkd3d (Phase 58), loaded when first called"""
    texts = [csrc] + [u for _, u in getattr(csrc, 'units', ())]
    return any('/* lbvc:d3d11 */' in t for t in texts)


def d3d11_dir():
    """the folder of the libraries of Direct3D 11 (runtime/forms/d3d11.inc looks in the same places): LINBASIC_D3D11,
    the AppImage of LinBASIC Studio ($APPDIR/usr/lib), the cache of packaging/build-d3d11.sh; or None"""
    cache = os.environ.get('LINBASIC_D3D11_CACHE') or os.path.join(
        os.environ.get('XDG_CACHE_HOME') or os.path.join(os.path.expanduser('~'), '.cache'), 'linbasic-studio', 'd3d11')
    dirs = [os.environ.get('LINBASIC_D3D11', '')]
    if os.environ.get('APPDIR'):
        dirs.append(os.path.join(os.environ['APPDIR'], 'usr', 'lib'))
    dirs.append(os.path.join(cache, 'lib'))
    for d in dirs:
        if d and all(os.path.exists(os.path.join(d, n)) for n in D3D11_LIBS):
            return d
    return None


def d3d11_files(csrc):
    """[(file, name)]: Direct3D 11 for the portable package of a Linux program (Phase 58): in lib/ the libraries of
    DXVK (zlib) and vkd3d (LGPL-2.1-or-later: shared libraries, which may be replaced) - their licenses go to
    licenses/d3d11 (package.license_files)"""
    if not uses_d3d11(csrc):
        return []
    d = d3d11_dir()
    return [(os.path.join(d, n), 'lib/' + n) for n in D3D11_LIBS] if d else []


OPENSSL_LIBS = re.compile(r'static vb_declare DD_\w+ = \{ "(?:(?:crypt32|bcrypt|ncrypt|secur32|libsodium)(?:\.dll)?"|'
                          r'advapi32(?:\.dll)?", "Crypt)', re.I)


def uses_openssl(csrc):
    """the program declares the cryptography of Windows (crypt32, bcrypt, ncrypt, SChannel of secur32, advapi32's
    CryptoAPI) or libsodium: on Linux the runtime does it with OpenSSL 3 (Phase 37), loaded when first needed"""
    texts = [csrc] + [u for _, u in getattr(csrc, 'units', ())]
    return any(OPENSSL_LIBS.search(t) for t in texts)


def openssl_dir():
    """the folder of libcrypto.so.3 (OpenSSL 3): the one of the AppImage of LinBASIC Studio, or the system's"""
    dirs = [os.path.join(os.environ['APPDIR'], 'usr', 'lib')] if os.environ.get('APPDIR') else []
    dirs += ['/usr/lib/x86_64-linux-gnu', '/lib/x86_64-linux-gnu', '/usr/lib64', '/usr/lib']
    for d in dirs:
        if os.path.exists(os.path.join(d, 'libcrypto.so.3')):
            return d
    return None


def openssl_files(csrc):
    """[(file, name)]: OpenSSL 3 for the portable package of a Linux program that uses the cryptography of Windows:
    lib/libcrypto.so.3, lib/libssl.so.3 (SChannel) and lib/ossl-modules/legacy.so (MD4, RC2, RC4, DES of
    CryptoAPI) - the runtime looks for them in the lib/ of the program first (Apache-2.0)"""
    if not uses_openssl(csrc):
        return []
    d = openssl_dir()
    if not d:
        return []
    out = [(os.path.join(d, 'libcrypto.so.3'), 'lib/libcrypto.so.3')]
    if os.path.exists(os.path.join(d, 'libssl.so.3')):
        out.append((os.path.join(d, 'libssl.so.3'), 'lib/libssl.so.3'))
    if os.path.exists(os.path.join(d, 'ossl-modules', 'legacy.so')):
        out.append((os.path.join(d, 'ossl-modules', 'legacy.so'), 'lib/ossl-modules/legacy.so'))
    return out


def write_units(csrc, td):
    """prog.c and the C files of the components compiled into the program"""
    c = os.path.join(td, 'prog.c')
    with open(c, 'w') as f:
        f.write(csrc)
    files = [c]
    for i, (_, src) in enumerate(getattr(csrc, 'units', ())):
        p = os.path.join(td, f'comp{i}.c')
        with open(p, 'w') as f:
            f.write(src)
        files.append(p)
    return files


def uses_web(csrc):
    """the program has a WebBrowser (a control, Controls.Add("Shell.Explorer..."), InternetExplorer.Application)"""
    texts = [csrc] + [u for _, u in getattr(csrc, 'units', ())]
    return any('/* lbvc:web */' in t for t in texts)


def web_so(rt):
    """runtime/forms/libvbweb.so (built when the computer has Qt WebEngine 6), or None"""
    p = os.path.join(rt, 'forms', 'libvbweb.so')
    return p if os.path.exists(p) else None


def msmq_persist(csrc):
    """(Phase 67) a program of MSMQ with Persistable classes: MSMQMessage.Body of such an object (runtime/msmq.c) needs
    the property stream of the forms runtime"""
    texts = [csrc] + [u for _, u in getattr(csrc, 'units', ())]
    return any('/* lbvc:msmq */' in t for t in texts) and any('/* lbvc:persist */' in t for t in texts)


def persist_keep(csrc, target):
    """(Phase 67 part 2) Persistable classes on Windows: the object of the forms runtime that has their property stream
    linked in (propstream.inc sets the hooks of com.c's IPersistStream when the program starts)"""
    texts = [csrc] + [u for _, u in getattr(csrc, 'units', ())]
    if target not in TARGETS or not any('/* lbvc:persist */' in t for t in texts):
        return []
    return ['-Wl,-u,' + ('_' if target == 'win32' else '') + 'vbf_ps_save_object']


def uses_forms(csrc, target='linux'):
    """the program needs the forms runtime (Qt): forms, Screen, Clipboard ...; on Linux also the Declares of window
    classes (lbvc:wingui: RegisterClassEx, CreateWindowEx, GetMessage ... of winapi_wnd.inc), which Windows has; on
    64-bit Windows also Direct3D 11 (lbvc:d3d11: the records of VB6 converted for the 64-bit DLLs by d3d11.inc of the
    forms runtime, Phase 58b - a program of Sub Main alone too)"""
    marks = ('/* lbvc:forms */', '/* lbvc:d3d11 */') if target == 'win64' else \
        ('/* lbvc:forms */',) if target in TARGETS else ('/* lbvc:forms */', '/* lbvc:wingui */')
    texts = [csrc] + [u for _, u in getattr(csrc, 'units', ())]
    if target not in TARGETS and msmq_persist(csrc):
        return True                             # (Phase 67: Body = a Persistable object - propstream.inc of the forms)
    if target in TARGETS and any('/* lbvc:persist */' in t for t in texts):
        return True                             # (Phase 67 part 2: their IPersistStream - com.c - is that property stream)
    return any(m in t for m in marks for t in texts)


STATIC_SWAP = {'.obj': '.o', '.o': '.obj', '.lib': '.a', '.a': '.lib'}


WIN_SYSLIBS = ('user32', 'gdi32', 'advapi32', 'shell32', 'ole32', 'oleaut32', 'comctl32', 'comdlg32', 'shlwapi',
               'version', 'winmm', 'winspool', 'wininet', 'msimg32')


def static_objects(csrc, target, td, tcc=False, tlib=None):
    """the object files of Declare ... Lib "x.obj" (the lbvc:link lines of the C), as the linker of the target takes
    them: Linux an ELF object or archive (x.o, x.a); Windows a COFF object or library (x.obj, x.lib: Pelles C, POASM,
    MASM, MSVC, mingw-w64, NASM), which tcc gets made into ELF (coff.py). The other kind of the same name is used
    when it is there (x.obj for Windows, x.o for Linux), so one project can carry both. A .lib may be (or hold) the
    import library of a DLL (issue #12): mingw-w64's ld reads it as it is; for tcc its procedures become .def files
    and, where tcc cannot match the names, an archive of stubs (coff.tcc_imports)."""
    from .coff import coff_to_elf, read_lib, tcc_imports, is_coff, CoffError, I386, AMD64, coff_data_only, coff_retarget
    paths = []
    imports = []
    for t in [csrc] + [u for _, u in getattr(csrc, 'units', ())]:
        for m in re.finditer(r'/\* lbvc:link (.*?) \*/', t):
            if m.group(1) not in paths:
                paths.append(m.group(1))
    win = target in TARGETS
    out = []
    archives = []                             # the libraries after all the objects: ld searches a library for what
    for p in paths:                           # the files before it call
        base, ext = os.path.splitext(p)
        alt = base + STATIC_SWAP.get(ext.lower(), ext)
        want_win = ext.lower() in ('.obj', '.lib')
        cands = [p, alt] if want_win == win else [alt, p]
        sub = target if win else 'linux'          # win32\x.obj, win64\x.obj, linux/x.o next to it: first
        cands = [os.path.join(os.path.dirname(c), sub, os.path.basename(c)) for c in cands] + cands
        from .project.fsutil import ci_path
        f = next((ci_path(c) for c in cands if os.path.isfile(ci_path(c))), None)
        if f is None:
            raise SystemExit(f"lbvc: {p}: the object file a Declare names is not found")
        data = open(f, 'rb').read()
        name = os.path.basename(f)
        if not win:
            if data[:4] == b'\x7fELF' or data.startswith(b'!<arch>\n') and not f.lower().endswith('.lib'):
                if data[:4] == b'\x7fELF' and data[4] != 2:
                    raise SystemExit(f"lbvc: {f}: a 32-bit object; a Linux program of LinBASIC Studio is 64-bit")
                (archives if data.startswith(b'!<arch>\n') else out).append(f)
                continue
            if is_coff(data) and coff_data_only(data):
                # an object of data alone made for Windows (bin2coff, issue #13): the same bytes, an ELF object of
                # x86-64 with the names of Linux (_pString -> pString)
                try:
                    elf = coff_to_elf(coff_retarget(data, AMD64), f, rename=False)
                except CoffError as e:
                    raise SystemExit(f"lbvc: {e}")
                o = os.path.join(td, f"lbx{len(out)}_d.o")
                with open(o, 'wb') as fh:
                    fh.write(elf)
                out.append(o)
                continue
            raise SystemExit(f"lbvc: {f}: an object file of Windows; for a Linux program put an ELF object "
                             f"({os.path.splitext(name)[0]}.o or .a) next to it")
        machine = I386 if target == 'win32' else AMD64
        members, imps = [], []
        if is_coff(data):
            members = [(name, data)]
        elif data.startswith(b'!<arch>\n'):
            try:
                members, imps = read_lib(data, f)
            except CoffError as e:
                raise SystemExit(f"lbvc: {e}")
        elif data[:4] == b'\x7fELF' and tcc:
            out.append(f)                     # an object of tcc itself (tcc -c)
            continue
        else:
            raise SystemExit(f"lbvc: {f}: not an object file of Windows (COFF .obj or .lib)")
        retarget = False
        for k, (mname, m) in enumerate(members):
            mm = int.from_bytes(m[:2], 'little')
            if mm != machine:
                if coff_data_only(m):           # data alone (bin2coff, issue #13): the same for x86 and x64
                    members[k] = (mname, coff_retarget(m, machine))
                    retarget = True
                    continue
                raise SystemExit(f"lbvc: {f}: an object of {'x64' if mm == AMD64 else 'x86'}, the program is {target}")
        for i in imps:
            if i['machine'] != machine:
                raise SystemExit(f"lbvc: {f}: an import library of {'x64' if i['machine'] == AMD64 else 'x86'}, "
                                 f"the program is {target}")
        if not tcc and retarget:              # mingw-w64's ld: the objects made for its machine
            for k, (mname, m) in enumerate(members):
                o = os.path.join(td, f"lbx{len(out)}_{k}.obj")
                with open(o, 'wb') as fh:
                    fh.write(m)
                out.append(o)
            continue
        if not tcc:                           # mingw-w64's ld reads them as they are
            (archives if data.startswith(b'!<arch>\n') else out).append(f)
            continue
        imports += imps
        for k, (mname, m) in enumerate(members):
            try:
                elf = coff_to_elf(m, f if len(members) == 1 else f"{f}({mname})")
            except CoffError as e:
                raise SystemExit(f"lbvc: {e}")
            o = os.path.join(td, f"lbx{len(out)}_{k}.o")
            with open(o, 'wb') as fh:
                fh.write(elf)
            out.append(o)
    out += archives
    if imports:                               # tcc: the procedures of the import libraries (after the objects)
        defs, stubs = tcc_imports(imports, target == 'win64')
        for k, text in enumerate(defs.values()):
            o = os.path.join(td, f"lbimp{k}.def")
            with open(o, 'w', encoding='latin-1') as fh:
                fh.write(text)
            out.append(o)
        if stubs:
            o = os.path.join(td, 'lbimp.a')
            with open(o, 'wb') as fh:
                fh.write(stubs)
            out.append(o)
    if win and out:
        # the DLLs of Windows an object file may call besides kernel32 and msvcrt: tcc has their .def files in its
        # lib/ (packaging/tcc-defs.py), mingw-w64 its import libraries; only what is called gets imported
        for n in WIN_SYSLIBS:
            if not tcc or (tlib and os.path.exists(os.path.join(tlib, n + '.def'))):
                out.append('-l' + n)
    return out


def uses_links(csrc):
    """object files of the user (Declare ... Lib "x.obj")"""
    return '/* lbvc:link ' in csrc or any('/* lbvc:link ' in u for _, u in getattr(csrc, 'units', ()))


def pe_low_addresses(exe, target):
    """64-bit Windows: the program's memory below 2 GB, as a VB6 program's. A program of VB6 keeps addresses in a Long
    (GlobalLock, HeapAlloc, VirtualAlloc, lstrcpy ... into a Type of 32-bit Windows); a 64-bit .exe without
    IMAGE_FILE_LARGE_ADDRESS_AWARE gets an address space of 2 GB from Windows (and Wine), so they fit. The flag and
    IMAGE_DLLCHARACTERISTICS_HIGH_ENTROPY_VA are cleared in the PE header after the link.
    32-bit Windows: no IMAGE_DLLCHARACTERISTICS_NX_COMPAT, as a VB6 .exe - its machine code written into GlobalAlloc /
    a Byte array and called (CallWindowProc, the CallInterface thunk of fafalone's ShellControls) runs without DEP,
    as in VB6 (the policy OptIn of Windows: DEP only for the programs that ask for it)."""
    if target not in ('win64', 'win32'):
        return
    import struct
    with open(exe, 'r+b') as f:
        head = bytearray(f.read(4096))
        if head[:2] != b'MZ':
            return
        pe = struct.unpack_from('<I', head, 0x3c)[0]
        if head[pe:pe + 4] != b'PE\0\0':
            return
        if target == 'win32':
            if struct.unpack_from('<H', head, pe + 24)[0] != 0x10b:            # PE32
                return
            dc = struct.unpack_from('<H', head, pe + 24 + 70)[0] & ~0x0100     # NX_COMPAT
            f.seek(pe + 24 + 70); f.write(struct.pack('<H', dc))
            return
        if struct.unpack_from('<H', head, pe + 24)[0] != 0x20b:   # PE32+
            return
        ch = struct.unpack_from('<H', head, pe + 22)[0] & ~0x0020          # IMAGE_FILE_LARGE_ADDRESS_AWARE
        dc = struct.unpack_from('<H', head, pe + 24 + 70)[0] & ~0x0020     # HIGH_ENTROPY_VA
        f.seek(pe + 22); f.write(struct.pack('<H', ch))
        f.seek(pe + 24 + 70); f.write(struct.pack('<H', dc))


def link_failed(r, csrc):
    """the C compiler or the linker failed: a procedure an object file of the user calls that is not found is the
    user's to fix, not a bug of lbvc"""
    text = (r.stdout or '') + (r.stderr or '')
    sys.stderr.write(text)
    if uses_links(csrc) and re.search(r'undefined (symbol|reference)|unresolved reference', text):
        raise SystemExit("lbvc: an object file of a Declare calls a procedure that is not found (see above): it needs "
                         "a library that is not linked, or the Declare and the procedure differ in calling convention")
    raise SystemExit("lbvc: C compiler failed (this is a bug in lbvc)")


def uses_com(csrc):
    """objects of COM (CreateObject of a class the runtime has not, New Lib.Class, GetObject): on Linux through
    lbcomhost.exe in Wine (runtime/comhost.c, Phase 15.6)"""
    return '/* lbvc:com */' in csrc or any('/* lbvc:com */' in u for _, u in getattr(csrc, 'units', ()))


def comhost_exe(rt):
    """lbcomhost.exe, the COM host of the programs on Linux (32-bit: it reaches the classes of 32 and, in a prefix of
    win64, the system's ones too): runtime/lbcomhost.exe (the AppImage), else runtime/win32/ (build-win.sh)"""
    for p in (os.path.join(rt, 'lbcomhost.exe'), os.path.join(rt, 'win32', 'lbcomhost.exe')):
        if os.path.exists(p):
            return p
    return None


COM_WARNING = ("the program uses objects of COM: on Linux they run in Wine (lbcomhost.exe goes next to the "
               "program; Tools > Options: which Wine and prefix, or a file <program>.wine next to it)")


def use_tcc(target):
    """the Windows programs are built by the bundled Tiny C Compiler on Windows (the IDE of Windows),
    here when LBVC_WIN_CC=tcc (the AppImage of LinBASIC Studio: its runtime/<target>/tcc/cross-tcc), or when
    there is no mingw-w64 but the cross tcc is there; else by mingw-w64, the runtime linked in"""
    if os.name == 'nt' or os.environ.get('LBVC_WIN_CC') == 'tcc':
        return True
    if os.environ.get('LBVC_WIN_CC') or target not in TARGETS:
        return False
    if any(shutil.which(f"{TARGETS[target]}-gcc{s}") for s in ('-posix', '')):
        return False
    rt = os.environ.get('LBVC_RUNTIME') or os.path.join(SRC_ROOT, 'runtime')
    return os.path.exists(os.path.join(rt, target, 'tcc', 'cross-tcc'))


def windows_tcc(rt, target):
    """the tcc of a target and its folder (include/, lib/): runtime/<target>/tcc (packaging/build-tcc.sh)"""
    d = os.environ.get('LBVC_TCC_DIR') or os.path.join(rt, target, 'tcc')
    exe = os.path.join(d, 'tcc.exe' if os.name == 'nt' else 'cross-tcc')
    if not os.path.exists(exe):
        raise SystemExit(f"lbvc: {exe} not found (the Tiny C Compiler for {target}: packaging/build-tcc.sh)")
    return exe, d


def build_exe_windows_tcc(csrc, out, rt, target, ec=False):
    """a Windows .exe with tcc: the program alone, the runtime in DLLs next to it (vbrt.dll, vbdb.dll,
    vbforms.dll: runtime/<target>/dll, build-dll-win.sh), and the DLLs of Qt for a program with forms"""
    kit = os.path.join(rt, target)
    dlld = os.path.join(kit, 'dll')
    tcc, tdir = windows_tcc(rt, target)
    forms, db = uses_forms(csrc, target), uses_db(csrc)
    if not out.lower().endswith('.exe'):
        out += '.exe'
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    libs = ['vbrt'] + (['vbdb'] if db else []) + (['vbforms'] if forms else [])
    for n in libs:
        if not os.path.exists(os.path.join(dlld, n + '.dll')):
            raise SystemExit(f"lbvc: {os.path.join(dlld, n + '.dll')} not found (runtime/build-dll-win.sh {target})")
    with tempfile.TemporaryDirectory(prefix='lbvc-') as td:
        cfiles = write_units(csrc, td) + static_objects(csrc, target, td, tcc=True, tlib=os.path.join(tdir, 'lib'))
        cmd = [tcc, '-B' + tdir, '-DVB_DLL_IMPORT', '-w', '-I', rt] + (['-rdynamic'] if ec else []) + cfiles + \
            ['-L', dlld] + [f'-l{n}' for n in libs] + ([] if getattr(csrc, 'console', False) else ['-Wl,-subsystem=gui']) + \
            ['-o', out]
        r = subprocess.run(cmd, capture_output=True, text=True, **NO_WINDOW)
        if r.returncode != 0:
            link_failed(r, csrc)
    tcc_add_res(out, [], getattr(csrc, 'resfile', None))
    dest = os.path.dirname(os.path.abspath(out))
    for n in libs:
        shutil.copyfile(os.path.join(dlld, n + '.dll'), os.path.join(dest, n + '.dll'))
    windows_dlls(kit, target, out, forms)
    pe_low_addresses(out, target)
    if ec:                                      # Edit and Continue: the names of the program, for the library of a change
        subprocess.run([tcc, '-B' + tdir, '-impdef', out, '-o', os.path.splitext(out)[0] + '.def'],
                       capture_output=True, text=True, **NO_WINDOW)
    return out


def tcc_add_res(out, own, rp):
    """the resources of a PE that tcc linked (tcc links none): the project's .res (ResFile32), every resource with its
    type, name and language, as VB6 links it into the .exe (GitHub issue #14: DialogBoxParam(App.hInstance, 101 ...)
    of a dialog of the .res gave 1812, no resource section), and own = [(type, id, bytes)] of lbvc (the TYPELIB of a
    server), which win over the .res's of the same type and id; True if they went in"""
    from . import peres
    from .project.resfile import read_res
    res = []
    try:
        if rp and os.path.isfile(rp):
            res = read_res(rp, lang=True)
    except (OSError, ValueError, struct.error) as e:
        sys.stderr.write(f"lbvc: warning: {os.path.basename(rp)} cannot be read ({e}); its resources are not in the "
                         f"{os.path.basename(out)}\n")
    mine = {(t, i) for t, i, _ in own}
    res = [r for r in res if (r[0], r[1]) not in mine] + [(t, i, 0, d) for t, i, d in own]
    if not res:
        return False
    try:
        peres.add_resources(out, res)
        return True
    except (OSError, peres.PeResError, struct.error) as e:
        sys.stderr.write(f"lbvc: warning: the resources are not linked into {os.path.basename(out)} ({e})\n")
        return False


def windows_res_object(csrc, target, td):
    """the .res of the project (ResFile32) as the resources of the .exe, as VB6 links it: the manifest of comctl32 6
    (fafalone's ShellControls: CreateWindowEx(WC_TREEVIEW) needs its window classes), the icons, the version; [] if
    none, or if windres cannot read it (a warning: LoadResData still has the data)"""
    rp = getattr(csrc, 'resfile', None)
    if not rp or not os.path.isfile(rp):
        return []
    t = TARGETS[target]
    wr = shutil.which(f"{t}-windres")
    if not wr:
        return []
    obj = os.path.join(td, 'lbvc_res.o')
    r = subprocess.run([wr, '-J', 'res', '-O', 'coff', '-i', rp, '-o', obj], capture_output=True, text=True)
    if r.returncode != 0:
        sys.stderr.write(f"lbvc: warning: the resources of {os.path.basename(rp)} are not linked into the .exe "
                         f"({(r.stderr or '').strip().splitlines()[-1:] or ''})\n")
        return []
    return [obj]


def build_exe_windows(csrc, out, rt, target, ec=False):
    """a Windows .exe with mingw-w64, with the DLLs of Qt when it has forms: a GUI program as VB6 makes them, or a
    console one when the project says so ([LinBASIC] Subsystem=Console of the .vbp, LBVC_CONSOLE=1, --console)"""
    if use_tcc(target):
        return build_exe_windows_tcc(csrc, out, rt, target, ec)
    kit = windows_kit(rt, target)
    forms = uses_forms(csrc, target)
    if not out.lower().endswith('.exe'):
        out += '.exe'
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    dblibs = []
    if uses_db(csrc):                          # DAO / ADO: the database runtime for Windows
        dl = os.path.join(kit, 'libvbdb.a')
        dsrc = [os.path.join(rt, 'db', f) for f in os.listdir(os.path.join(rt, 'db')) if f.endswith(('.c', '.h', '.inc'))]
        if _stale(dl, dsrc) and os.access(kit, os.W_OK):
            r = subprocess.run(['sh', os.path.join(rt, 'db', 'build-win.sh'), target], capture_output=True, text=True)
            if r.returncode != 0:
                sys.stderr.write(r.stdout + r.stderr)
                raise SystemExit(f"lbvc: the database runtime for {target} could not be built")
        if not os.path.exists(dl):
            raise SystemExit(f"lbvc: {dl} not found (the database runtime for {target} is missing)")
        dblibs = [dl]
    with tempfile.TemporaryDirectory(prefix='lbvc-') as td:
        cfiles = write_units(csrc, td)
        if forms:
            fl = os.path.join(kit, 'libvbforms.a')
            fsrc = [os.path.join(rt, 'forms', f) for f in os.listdir(os.path.join(rt, 'forms'))
                    if f.endswith(('.cpp', '.h', '.inc'))] + [os.path.join(rt, 'vbrt.h')]
            if _stale(fl, fsrc) and os.path.isdir(os.path.join(kit, 'qt', 'include')) and os.access(kit, os.W_OK):
                r = subprocess.run(['sh', os.path.join(rt, 'forms', 'build-win.sh'), target], capture_output=True, text=True)
                if r.returncode != 0:
                    sys.stderr.write(r.stdout + r.stderr)
                    raise SystemExit(f"lbvc: the forms runtime for {target} could not be built")
            if not os.path.exists(fl):
                raise SystemExit(f"lbvc: {fl} not found (the forms runtime for {target} is missing)")
            qt = os.path.join(kit, 'qt', 'lib')
            objs = []
            for c in cfiles:
                obj = c[:-2] + '.o'
                r = subprocess.run([mingw_cc(target), unit_opt(c), '-w', '-I', rt, '-c', c, '-o', obj], capture_output=True, text=True)
                if r.returncode != 0:
                    sys.stderr.write(r.stderr)
                    raise SystemExit("lbvc: C compiler failed (this is a bug in lbvc)")
                objs.append(obj)
            # (a program of Sub Main with Direct3D 11 alone calls nothing of the forms runtime: its Init - the hooks of
            # d3d11.inc - linked in all the same, Phase 58b)
            keep = (['-Wl,-u,vbf_forms'] if target == 'win64' else []) + persist_keep(csrc, target)
            cmd = [mingw_cc(target, cxx=True)] + objs + windows_res_object(csrc, target, td) + static_objects(csrc, target, td) + keep + [fl] + dblibs + [os.path.join(kit, 'libvbrt.a'), '-lwinmm', '-lws2_32', '-lwininet', '-L', qt,
                   f'-lQt{qt_major(kit)}Widgets', f'-lQt{qt_major(kit)}Gui', f'-lQt{qt_major(kit)}Core', '-lwinspool',
                   '-mconsole' if getattr(csrc, 'console', False) else '-mwindows'] + \
                  ([] if os.environ.get('LBVC_NOSTRIP') else ['-s']) + ['-o', out]   # (LBVC_NOSTRIP=1: the symbols kept, for winedbg)
        else:
            cfiles = big_units_to_objects(mingw_cc(target), ['-w', '-I', rt], cfiles)
            cmd = [mingw_cc(target), '-O1', '-w', '-I', rt] + cfiles + windows_res_object(csrc, target, td) + static_objects(csrc, target, td) + dblibs + [os.path.join(kit, 'libvbrt.a'), '-lwinmm', '-lws2_32', '-lwininet', '-lm',
                   '-static', '-s'] + ([] if getattr(csrc, 'console', False) else ['-mwindows']) + ['-o', out]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            link_failed(r, csrc)
    windows_dlls(kit, target, out, forms)
    pe_low_addresses(out, target)
    return out


def _rc_str(s):
    return '"' + str(s).replace('\\', '\\\\').replace('"', '""') + '"'


def server_rc(csrc, tlb, fname):
    """the resources of a COM server: its type library (TYPELIB 1, as VB6 links it) and its version (the Make tab of
    Project Properties)"""
    app = getattr(csrc.comp, 'app', {}) or {}
    ma, mi, rv = app.get('major', 1), app.get('minor', 0), app.get('revision', 0)
    vals = [('CompanyName', app.get('companyname', '')), ('FileDescription', app.get('filedescription', '')),
            ('FileVersion', f"{ma}.{mi:02d}.{rv:04d}"), ('InternalName', os.path.splitext(fname)[0]),
            ('LegalCopyright', app.get('legalcopyright', '')), ('LegalTrademarks', app.get('legaltrademarks', '')),
            ('OriginalFilename', fname), ('ProductName', app.get('productname', '') or app.get('title', '')),
            ('ProductVersion', f"{ma}.{mi:02d}.{rv:04d}"), ('Comments', app.get('comments', ''))]
    lines = [f'1 TYPELIB {_rc_str(tlb)}',
             '1 VERSIONINFO', f'FILEVERSION {ma},{mi},0,{rv}', f'PRODUCTVERSION {ma},{mi},0,{rv}',
             'FILEOS 0x4', 'FILETYPE ' + ('0x1' if fname.lower().endswith('.exe') else '0x2'), 'BEGIN', ' BLOCK "StringFileInfo"', ' BEGIN', '  BLOCK "040904b0"', '  BEGIN']
    lines += [f'   VALUE {_rc_str(k)}, {_rc_str(v)}' for k, v in vals if v != '']
    lines += ['   VALUE "OLESelfRegister", ""', '  END', ' END', ' BLOCK "VarFileInfo"', ' BEGIN',
              '  VALUE "Translation", 0x409, 0x4b0', ' END', 'END']
    return '\n'.join(lines) + '\n'


def toolbox_bitmap():
    """the picture of an .ocx's controls in a toolbox (resource BITMAP 30000): 16 x 15, a small control of our own"""
    import struct
    w, h = 16, 15
    rows = []
    for y in range(h - 1, -1, -1):              # (bottom-up)
        row = b''
        for x in range(w):
            if x in (1, 14) or y in (1, 13):
                px = (64, 64, 64)               # the border
            elif 1 < x < 14 and 1 < y < 13:
                px = (166, 84, 0) if y < 5 else (255, 255, 255)   # a title bar (BGR) and the client area
            else:
                px = (192, 192, 192)
            row += bytes(px)
        rows.append(row + b'\0' * ((4 - len(row) % 4) % 4))
    data = b''.join(rows)
    info = struct.pack('<IiiHHIIiiII', 40, w, h, 1, 24, 0, len(data), 2835, 2835, 0, 0)
    return b'BM' + struct.pack('<IHHI', 14 + len(info) + len(data), 0, 0, 14 + len(info)) + info + data


SERVER_EXPORTS = ('DllCanUnloadNow', 'DllGetClassObject', 'DllRegisterServer', 'DllUnregisterServer', 'DllInstall')


SERVER_STUB = r"""/* the entries of a COM server made by tcc (lbvc): comserver.c's (runtime/<target>/dll/lbsrv*.o) by their names
   (asm labels: the names without tcc's decoration of __stdcall, _DllGetClassObject@12) */
typedef long HRESULT_;
HRESULT_ lb_srv_getclassobject(const void *c, const void *i, void **pv);
HRESULT_ lb_srv_canunloadnow(void);
HRESULT_ lb_srv_registerserver(void);
HRESULT_ lb_srv_unregisterserver(void);
HRESULT_ lb_srv_install(int install, const unsigned short *cmd);
#define LB_EXPORT __attribute__((dllexport, __stdcall__)) HRESULT_
LB_EXPORT DllGetClassObject(const void *c, const void *i, void **pv) __asm__("DllGetClassObject");
LB_EXPORT DllCanUnloadNow(void) __asm__("DllCanUnloadNow");
LB_EXPORT DllRegisterServer(void) __asm__("DllRegisterServer");
LB_EXPORT DllUnregisterServer(void) __asm__("DllUnregisterServer");
LB_EXPORT DllInstall(int install, const unsigned short *cmd) __asm__("DllInstall");
LB_EXPORT DllGetClassObject(const void *c, const void *i, void **pv) { return lb_srv_getclassobject(c, i, pv); }
LB_EXPORT DllCanUnloadNow(void) { return lb_srv_canunloadnow(); }
LB_EXPORT DllRegisterServer(void) { return lb_srv_registerserver(); }
LB_EXPORT DllUnregisterServer(void) { return lb_srv_unregisterserver(); }
LB_EXPORT DllInstall(int install, const unsigned short *cmd) { return lb_srv_install(install, cmd); }
/* the server stays loaded once loaded: its classes are in vbrt.dll, which a LinBASIC program that loads it shares;
   FreeLibrary of the server would leave them there without their code (FtaGuy's LayeredImageSDK: a host of LinBASIC
   that rejected a plugin of LinBASIC and freed it crashed later) */
void lb_srv_pin(void);
__attribute__((constructor)) static void lb_srv_pin_at_load(void) { lb_srv_pin(); }
"""


def build_server_windows_tcc(csrc, out, rt, target, ec=False):
    """a COM server made by tcc (the IDE of Windows, LBVC_WIN_CC=tcc; Phase 21): the program's C by tcc, comserver.c
    (and ocxsrv.c) as runtime/<target>/dll/lbsrv*.o (build-dll-win.sh: made by mingw-w64, made ELF here as the objects
    of a Declare), the runtime in vbrt.dll / vbforms.dll next to it. tcc links no resources: the type library is put
    in afterwards (peres.py, TYPELIB 1) and is also the .tlb of the same name next to the server (comserver.c finds
    it there and registers it); the toolbox has no picture of its own"""
    from . import comsrv
    from .coff import coff_to_elf, CoffError
    model = csrc.comp.com_model
    kit = os.path.join(rt, target)
    dlld = os.path.join(kit, 'dll')
    tcc, tdir = windows_tcc(rt, target)
    exe = csrc.comp.ptype == 'oleexe'
    ocx = csrc.comp.ptype == 'control'
    if not out.lower().endswith(('.exe',) if exe else ('.dll', '.ocx')):
        out += '.exe' if exe else '.ocx' if ocx else '.dll'
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    forms, db = uses_forms(csrc, target) or ocx, uses_db(csrc)
    libs = ['vbrt'] + (['vbdb'] if db else []) + (['vbforms'] if forms else [])
    udoc = any(getattr(ci, 'is_udoc', False) for ci in csrc.comp.classes.values())   # (Phase 56: IOleDocument ...)
    dhtml = any(getattr(ci, 'is_dhtml', False) for ci in csrc.comp.classes.values())   # (Phase 61: the pages in IE)
    srv = os.path.join(dlld, 'lbsrv-ocx.o' if ocx else 'lbsrv-doc.o' if udoc else 'lbsrv-dhtml.o' if dhtml else
                       'lbsrv-exe.o' if exe else 'lbsrv.o')
    for f in [os.path.join(dlld, n + '.dll') for n in libs] + [srv]:
        if not os.path.exists(f):
            raise SystemExit(f"lbvc: {f} not found (runtime/build-dll-win.sh {target})")
    comsrv.write_tlb(model, os.path.splitext(out)[0] + '.tlb')
    with tempfile.TemporaryDirectory(prefix='lbvc-') as td:
        try:
            elf = coff_to_elf(open(srv, 'rb').read(), srv)
        except CoffError as e:
            raise SystemExit(f"lbvc: {e}")
        so = os.path.join(td, 'lbsrv.o')
        with open(so, 'wb') as fh:
            fh.write(elf)
        cfiles = write_units(csrc, td) + [so]
        if not exe:
            stub = os.path.join(td, 'lbsrv_exports.c')
            with open(stub, 'w') as fh:
                fh.write(SERVER_STUB)
            cfiles.append(stub)
        cfiles += static_objects(csrc, target, td, tcc=True, tlib=os.path.join(tdir, 'lib'))
        sys_libs = [f'-l{n}' for n in ('ole32', 'oleaut32', 'advapi32', 'user32', 'gdi32')
                    if os.path.exists(os.path.join(tdir, 'lib', n + '.def'))]
        cmd = [tcc, '-B' + tdir, '-DVB_DLL_IMPORT', '-w', '-I', rt] + (['-shared'] if not exe else []) + \
            (['-rdynamic'] if ec else []) + cfiles + \
            ['-L', dlld] + [f'-l{n}' for n in libs] + sys_libs + \
            (['-Wl,-subsystem=gui'] if exe and not getattr(csrc, 'console', False) else []) + ['-o', out]
        r = subprocess.run(cmd, capture_output=True, text=True, **NO_WINDOW)
        if r.returncode != 0:
            link_failed(r, csrc)
    # the type library inside the server too (TYPELIB 1), as VB6 links it: LoadTypeLibEx of the .dll itself (FtaGuy's
    # LayeredImageSDK loads its plugins without registration). The .tlb next to it stays: comserver.c registers it
    # The project's .res goes in with it (its LoadResString / LoadResData stay the table of the server's unit)
    try:
        with open(os.path.splitext(out)[0] + '.tlb', 'rb') as fh:
            tlb = fh.read()
    except OSError as e:
        tlb = None
        sys.stderr.write(f"lbvc: warning: the type library is not inside {os.path.basename(out)} ({e}); "
                         f"it is the .tlb next to it\n")
    tcc_add_res(out, [('TYPELIB', 1, tlb)] if tlb else [], getattr(csrc, 'resfile_comp', None))
    dest = os.path.dirname(os.path.abspath(out))
    for n in libs:
        shutil.copyfile(os.path.join(dlld, n + '.dll'), os.path.join(dest, n + '.dll'))
    for junk in (os.path.splitext(out)[0] + '.def',):   # (tcc -shared writes the .def of what it exports; with
        if os.path.exists(junk) and not ec:     # -rdynamic - Edit and Continue - all its names: the library of a
            os.remove(junk)                     # change imports them)
    if ec and exe:
        subprocess.run([tcc, '-B' + tdir, '-impdef', out, '-o', os.path.splitext(out)[0] + '.def'],
                       capture_output=True, text=True, **NO_WINDOW)
    windows_dlls(kit, target, out, forms)
    if exe:
        pe_low_addresses(out, target)
    comsrv.remote_server_files(model, getattr(csrc, 'project', None), out)   # (Remote Server Files: .VBR, .TLB)
    return out


def build_server_windows(csrc, out, rt, target, ec=False):
    """an ActiveX DLL as a COM server of Windows (Phase 21): the program's C, runtime/comserver.c, the type library and
    the version as resources, the runtime linked in; the exports of a COM server (.def)"""
    if use_tcc(target):
        return build_server_windows_tcc(csrc, out, rt, target, ec)
    from . import comsrv
    model = csrc.comp.com_model
    kit = windows_kit(rt, target)
    exe = csrc.comp.ptype == 'oleexe'           # an ActiveX EXE (21.6): a program, the server of its own process
    ocx = csrc.comp.ptype == 'control'          # an ActiveX control (21.7): a DLL whose user controls are OLE controls
    if not out.lower().endswith(('.exe',) if exe else ('.dll', '.ocx')):
        out += '.exe' if exe else '.ocx' if ocx else '.dll'
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    forms = uses_forms(csrc, target) or ocx
    with tempfile.TemporaryDirectory(prefix='lbvc-') as td:
        tlb = os.path.join(td, 'server.tlb')
        comsrv.write_tlb(model, tlb)
        rc = os.path.join(td, 'server.rc')
        with open(rc, 'w', encoding='utf-8') as f:
            f.write(server_rc(csrc, tlb, os.path.basename(out)))
            if ocx:                             # ToolboxBitmap32 "<the .ocx>, 30000" ... (VB6's registration): one each
                bmp = os.path.join(td, 'toolbox.bmp')
                with open(bmp, 'wb') as b:
                    b.write(toolbox_bitmap())
                nctl = max(1, sum(1 for cm in model.classes if cm.ci.is_uctl))
                for i in range(nctl):
                    f.write(f'{30000 + i} BITMAP {_rc_str(bmp)}\n')
        res = os.path.join(td, 'server_res.o')
        wr = shutil.which(f"{TARGETS[target]}-windres")
        if not wr:
            raise SystemExit(f"lbvc: {TARGETS[target]}-windres not found (mingw-w64)")
        r = subprocess.run([wr, '-c', '65001', '-i', rc, '-O', 'coff', '-o', res], capture_output=True, text=True)
        if r.returncode != 0:
            sys.stderr.write(r.stdout + r.stderr)
            raise SystemExit("lbvc: the resources of the server could not be made (this is a bug in lbvc)")
        df = os.path.join(td, 'server.def')
        with open(df, 'w') as f:
            f.write(f'LIBRARY "{os.path.basename(out)}"\nEXPORTS\n' + ''.join(f'    {e} PRIVATE\n' for e in SERVER_EXPORTS))
        link = (['-mconsole' if getattr(csrc, 'console', False) else '-mwindows'] if exe else ['-shared']) + \
            windows_res_object(csrc, target, td)
        udoc = any(getattr(ci, 'is_udoc', False) for ci in csrc.comp.classes.values())   # (Phase 56: IOleDocument ...)
        dhtml = any(getattr(ci, 'is_dhtml', False) for ci in csrc.comp.classes.values())   # (Phase 61: the pages in IE)
        cfiles = write_units(csrc, td) + [os.path.join(rt, 'comserver.c')] + ([os.path.join(rt, 'ocxsrv.c')] if ocx else []) + \
            ([os.path.join(rt, 'udocsrv.c')] if udoc else []) + ([os.path.join(rt, 'dhtmlsrv.c')] if dhtml else [])
        dblibs = [os.path.join(kit, 'libvbdb.a')] if uses_db(csrc) else []
        syslibs = ['-lwinmm', '-lws2_32', '-lwininet', '-lole32', '-loleaut32', '-luuid', '-ladvapi32', '-lgdi32', '-lwinspool']
        defs = (['-DVB_OCX'] if ocx else []) + (['-DVB_UDOC'] if udoc else []) + (['-DVB_DHTML'] if dhtml else []) + \
            (['-DVB_APT_COPIES'] if not (exe or forms or ocx or udoc) else [])   # (one image per thread, Phase 57b)
        if forms:
            qt = os.path.join(kit, 'qt', 'lib')
            objs = []
            for c in cfiles:
                obj = c[:-2] + '.o' if c.startswith(td) else os.path.join(td, 'rt_' + os.path.basename(c)[:-2] + '.o')
                r = subprocess.run([mingw_cc(target), unit_opt(c), '-w', '-I', rt] + defs + ['-c', c, '-o', obj], capture_output=True, text=True)
                if r.returncode != 0:
                    sys.stderr.write(r.stderr)
                    raise SystemExit("lbvc: C compiler failed (this is a bug in lbvc)")
                objs.append(obj)
            cmd = [mingw_cc(target, cxx=True)] + link + objs + [res] + ([] if exe else [df]) + static_objects(csrc, target, td) + \
                persist_keep(csrc, target) + [os.path.join(kit, 'libvbforms.a')] + dblibs + [os.path.join(kit, 'libvbrt.a')] + syslibs + \
                ['-L', qt, f'-lQt{qt_major(kit)}Widgets', f'-lQt{qt_major(kit)}Gui', f'-lQt{qt_major(kit)}Core'] + \
                ([] if os.environ.get('LBVC_NOSTRIP') else ['-s']) + ['-o', out]
        else:
            cfiles = big_units_to_objects(mingw_cc(target), ['-w', '-I', rt] + defs, cfiles)
            cmd = [mingw_cc(target)] + link + ['-O1', '-w', '-I', rt] + defs + cfiles + [res] + ([] if exe else [df]) + \
                static_objects(csrc, target, td) + dblibs + [os.path.join(kit, 'libvbrt.a')] + syslibs + \
                ['-lm', '-static'] + ([] if os.environ.get('LBVC_NOSTRIP') else ['-s']) + ['-o', out]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            link_failed(r, csrc)
    windows_dlls(kit, target, out, forms)
    if exe:
        pe_low_addresses(out, target)
    comsrv.remote_server_files(model, getattr(csrc, 'project', None), out)   # (Remote Server Files: .VBR, .TLB)
    return out


def linux_tcc():
    """the Tiny C Compiler the AppImage of LinBASIC Studio carries (packaging/build-tcc-linux.sh):
    the programs are built without a C compiler on the computer. LBVC_LINUX_TCC names its folder."""
    d = os.environ.get('LBVC_LINUX_TCC')
    if d and os.path.exists(os.path.join(d, 'tcc')):
        return [os.path.join(d, 'tcc'), '-B' + d]
    return None


# the Qt 6 of a portable package for Linux (lbvc --package): lib/ next to the program. A DT_RPATH (not RUNPATH: it is
# used for the libraries of Qt too, and for its plugins) that finds it first; without lib/, the system's Qt.
PACKAGE_LIBDIR = '$ORIGIN/lib'


def qt_link_flags():
    """the Qt 6 of a program with forms: LBVC_QT_LIBDIR (the Qt of the AppImage), else pkg-config"""
    d = os.environ.get('LBVC_QT_LIBDIR')
    if d and os.path.isdir(d):
        return [os.path.join(d, f'libQt6{n}.so.6') for n in ('Widgets', 'Gui', 'Core')] + ['-Wl,-rpath=' + d]
    return subprocess.run(['pkg-config', '--libs', os.environ.get('LBVC_QT_PKG', 'Qt6Widgets')],
                          capture_output=True, text=True).stdout.split()


def forms_so_for_tcc(rt, out):
    """a program with forms built by tcc: runtime/forms/libvbforms.so (packaging/build-appimage.sh)
    goes next to it (rpath $ORIGIN), Qt 6 from the AppImage while the IDE runs it, else the system's"""
    so = os.path.join(rt, 'forms', 'libvbforms.so')
    if not os.path.exists(so):
        raise SystemExit(f"lbvc: {so} not found (the forms runtime for tcc)")
    dest = os.path.dirname(os.path.abspath(out))
    os.makedirs(dest, exist_ok=True)
    shutil.copyfile(so, os.path.join(dest, 'libvbforms.so'))
    rpath = '$ORIGIN:' + PACKAGE_LIBDIR + (':' + os.environ['LBVC_QT_LIBDIR'] if os.environ.get('LBVC_QT_LIBDIR') else '')
    return [os.path.join(dest, 'libvbforms.so'), '-Wl,-rpath=' + rpath]


def build_exe(csrc, out, rt, cc=None, optimize=True, debug_build=False, target='linux', ec=False):
    if target in TARGETS:
        return build_exe_windows(csrc, out, rt, target, ec and use_tcc(target))
    tcc = None if (cc or os.environ.get('CC')) else linux_tcc()
    cc = cc or os.environ.get('CC') or shutil.which('gcc') or shutil.which('tcc') or 'cc'
    if not tcc and not shutil.which(cc) and not os.path.exists(cc):
        raise SystemExit("lbvc: no C compiler (gcc) on this computer: sudo apt install gcc")
    if not tcc:
        ensure_runtime(rt)
    with tempfile.TemporaryDirectory(prefix='lbvc-') as td:
        cfiles = write_units(csrc, td) + static_objects(csrc, target, td)
        libs = [os.path.join(rt, 'libvbrt.a'), '-lm', '-ldl']
        if uses_db(csrc):                          # DAO / ADO: SQLite and the database runtime
            dl = os.path.join(rt, 'libvbdb.a')
            dsrc = [os.path.join(rt, 'db', f) for f in os.listdir(os.path.join(rt, 'db')) if f.endswith(('.c', '.h', '.inc'))]
            if not tcc and _stale(dl, dsrc) and os.access(os.path.join(rt, 'db'), os.W_OK):
                subprocess.run(['sh', os.path.join(rt, 'db', 'build.sh')], check=True, stdout=subprocess.DEVNULL)
            libs = [dl] + libs
        if uses_forms(csrc):                       # forms: the Qt6 runtime
            fl = os.path.join(rt, 'forms', 'libvbforms.a')
            fsrc = [os.path.join(rt, 'forms', f) for f in os.listdir(os.path.join(rt, 'forms'))
                    if f.endswith(('.cpp', '.h', '.inc'))] + [os.path.join(rt, 'vbrt.h')]
            if not tcc and _stale(fl, fsrc) and os.access(os.path.join(rt, 'forms'), os.W_OK):
                subprocess.run(['sh', os.path.join(rt, 'forms', 'build.sh')], check=True, stdout=subprocess.DEVNULL)
            if tcc:                                 # tcc links the C++ of the forms as a shared library
                libs = forms_so_for_tcc(rt, out) + libs
            else:
                libs = [fl] + libs + ['-Wl,--disable-new-dtags', '-Wl,-rpath,' + PACKAGE_LIBDIR] + qt_link_flags() + \
                    ['-lstdc++']
                if msmq_persist(csrc):          # (Phase 67: msmq.c's weak references, made strong for the archive)
                    libs = ['-Wl,-u,vbf_ps_save_object', '-Wl,-u,vbf_ps_load_object'] + libs
        plugin_host = getattr(csrc, 'plugin_host', False) and not tcc
        if plugin_host:                         # a program that loads plug-ins (probe.c, component.c): all of the
            dl = os.path.join(rt, 'libvbdb.a')  # runtime exported to them - the language, the data, the forms it has
            if os.path.join(rt, 'libvbdb.a') not in libs and os.path.exists(dl):
                libs = [dl] + libs
            for lib in (os.path.join(rt, 'libvbrt.a'), dl, os.path.join(rt, 'forms', 'libvbforms.a')):
                if lib in libs:
                    i = libs.index(lib)
                    libs[i:i + 1] = ['-Wl,--whole-archive', lib, '-Wl,--no-whole-archive']
            libs.insert(0, '-rdynamic')
        if ec and not plugin_host:              # Edit and Continue: the library of a change uses the program's names
            i = libs.index(os.path.join(rt, 'libvbrt.a'))   # and all of the runtime (what the new code calls)
            libs[i:i + 1] = ['-Wl,--whole-archive', libs[i], '-Wl,--no-whole-archive']
            libs.insert(0, '-rdynamic')
        if tcc:
            if uses_forms(csrc) and not ec:         # libvbforms.so calls libvbrt: all of it, exported
                i = libs.index(os.path.join(rt, 'libvbrt.a'))
                libs[i:i + 1] = ['-Wl,--whole-archive', libs[i], '-Wl,--no-whole-archive']
                libs.insert(0, '-rdynamic')
            cmd = tcc + ['-w', '-I', rt] + cfiles + libs + ['-o', out]
        else:
            if optimize and not debug_build:
                cfiles = big_units_to_objects(cc, ['-w', '-fPIC', '-I', rt], cfiles)
            cmd = [cc, '-O1' if optimize else '-O0', '-w', '-fPIC', '-I', rt] + cfiles + libs + ['-o', out]
            if debug_build:
                cmd[1] = '-O0'                      # quick to compile; the program waits for the IDE anyway
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            link_failed(r, csrc)
    if uses_web(csrc) and web_so(rt):           # the WebBrowser: libvbweb.so next to the program (Phase 34)
        dest = os.path.dirname(os.path.abspath(out))
        if os.path.abspath(web_so(rt)) != os.path.join(dest, 'libvbweb.so'):
            shutil.copyfile(web_so(rt), os.path.join(dest, 'libvbweb.so'))
    if uses_com(csrc):                          # COM: the host in Wine goes next to the program (15.6)
        host = comhost_exe(rt)
        if host:
            dest = os.path.dirname(os.path.abspath(out))
            if os.path.abspath(host) != os.path.join(dest, 'lbcomhost.exe'):
                shutil.copyfile(host, os.path.join(dest, 'lbcomhost.exe'))
        else:
            sys.stderr.write("lbvc: warning: lbcomhost.exe not found (runtime/build-win.sh win32): the objects of COM "
                             "of the program will not be created\n")


COMPLUS_VBS = r"""' {name}.complus.vbs - LinBASIC Studio: {dll} in the COM+ application "{app}" ({kind} application),
' as Component Services (dcomcnfg) installs it; "cscript {name}.complus.vbs /remove" removes the application.
' It needs the rights of an administrator. The transactions of the classes come from their MTSTransactionMode.
Option Explicit
Dim cat, apps, app, i, fso, dll, remove
Set fso = CreateObject("Scripting.FileSystemObject")
dll = fso.BuildPath(fso.GetParentFolderName(WScript.ScriptFullName), "{dll}")
remove = WScript.Arguments.Count > 0
If remove Then remove = LCase(WScript.Arguments(0)) = "/remove"
Set cat = CreateObject("COMAdmin.COMAdminCatalog")
Set apps = cat.GetCollection("Applications")
apps.Populate
For i = apps.Count - 1 To 0 Step -1
    If LCase(apps.Item(i).Name) = LCase("{app}") Then
        On Error Resume Next
        cat.ShutdownApplication apps.Item(i).Name
        On Error GoTo 0
        apps.Remove i
    End If
Next
apps.SaveChanges
If remove Then
    WScript.Echo "COM+ application {app} removed"
    WScript.Quit 0
End If
Set app = apps.Add
app.Value("Name") = "{app}"
app.Value("Activation") = {activation}
apps.SaveChanges
cat.InstallComponent app.Value("ID"), dll, "", ""
WScript.Echo "{dll} installed in the COM+ application {app}"
"""


def complus_install(dll, app, server=False, catalog=None):
    """--complus APP: the script that installs the COM server dll in a COM+ application (next to it), run here on
    Windows (cscript; the rights of an administrator). Phase 54: with the catalog of the component (<Project>.complus
    next to the project or the DLL, lbvc --complus-admin) the script makes its roles and the settings of its classes too"""
    name = os.path.splitext(os.path.basename(dll))[0]
    vbs = os.path.join(os.path.dirname(os.path.abspath(dll)), name + '.complus.vbs')
    if catalog and os.path.exists(catalog):
        from . import complus
        complus.vbs(complus.Catalog(catalog), dll, vbs, app_name=app.replace('"', ''), server=server or None)
    else:
        text = COMPLUS_VBS.format(name=name, dll=os.path.basename(dll), app=app.replace('"', ''),
                                  kind='a server' if server else 'a library', activation=1 if server else 0)
        with open(vbs, 'w', encoding='cp1252', newline='\r\n') as f:
            f.write(text)
    if os.name == 'nt':
        r = subprocess.run(['cscript', '//nologo', vbs], capture_output=True, text=True)
        sys.stderr.write(r.stdout + r.stderr)
        if r.returncode != 0:
            raise SystemExit(f"lbvc: the COM+ application {app} was not made (the rights of an administrator?)")
    else:
        sys.stderr.write(f"lbvc: {vbs} written: run it on Windows (cscript, as an administrator) to install "
                         f"{os.path.basename(dll)} in the COM+ application {app}\n")


def main(argv=None):
    args = sys.argv[1:] if argv is None else list(argv)
    if args and args[0] == '--complus-admin':   # Phase 54: the COM+ catalog of a component (complus.py)
        from . import complus
        return complus.main(args[1:])
    ap = argparse.ArgumentParser(prog='lbvc', description='LinBASIC Studio VB6 compiler')
    ap.add_argument('inputs', nargs='*', help='a .vbp project (or a .MAK of VB3), or .bas modules')
    ap.add_argument('-o', '--output', help='executable to write')
    ap.add_argument('-C', '--emit-c', action='store_true', help='write the generated C and stop')
    ap.add_argument('--codepage', default='cp1252', help='code page of the source files (default cp1252)')
    ap.add_argument('--check', action='store_true', help='check syntax and types only')
    ap.add_argument('--console', action='store_true',
                    help='Windows: a console program (default: a GUI program, as VB6; the .vbp: [LinBASIC] Subsystem=Console)')
    ap.add_argument('--debug', action='store_true', help='with the hooks of the debugger of LinBASIC Studio')
    ap.add_argument('--complus', metavar='APP', default=None,
                    help='an ActiveX DLL for Windows: install it in the COM+ application APP (a library application; '
                         'with --complus-server a server application), as Component Services does; the script '
                         '<dll>.complus.vbs next to the DLL does it on Windows (run there by lbvc on Windows)')
    ap.add_argument('--complus-server', action='store_true', help='with --complus: a server application (dllhost.exe)')
    ap.add_argument('--target', choices=['linux', 'win32', 'win64'], default=host_target(),
                    help='the system of the executable: linux, win32 or win64 (.exe; with mingw-w64 on Linux, '
                         'the bundled tcc on Windows); default: the system lbvc runs on')
    ap.add_argument('--order', default=None, metavar='MODE[,overflow][,bounds][,flpoint][,unrounded]',
                    help="the code of VB6 to follow (order of evaluation, checks): pcode (as the IDE runs it), fast, "
                         "small or noopt (native code), with ,overflow ,bounds ,flpoint for Remove Integer Overflow / "
                         "Array Bounds / Floating Point Error Checks and ,unrounded for Allow Unrounded Floating Point "
                         "Operations; default: the Compile settings of the .vbp (pcode for .bas files)")
    ap.add_argument('--ide', action='store_true',
                    help='a run of the IDE (as Run in VB6): the order of P-code, and Debug.Print (a made program has '
                         'no Debug.Print, as in VB6)')
    ap.add_argument('--webserver', action='store_true',
                    help='an IIS Application (WebClass designers): make the web server program of LinBASIC Studio '
                         '(the default on Linux) instead of the COM server IIS runs (Phase 57)')
    ap.add_argument('--udoc-host', action='store_true',
                    help='an ActiveX Document project for Windows as the document host program of LinBASIC (its '
                         'window opens the .vbd files), not as the COM server for Internet Explorer')
    ap.add_argument('--ec', action='store_true',
                    help='with --debug: a run of the IDE that can change in break mode (Edit and Continue): its C kept '
                         'as <program>.ec.c')
    ap.add_argument('--ec-patch', default=None, metavar='OLD.ec.c',
                    help='with --debug: the change of the project since OLD.ec.c as a library for the running program '
                         '(-o: the .so / .dll); on stdout a line of JSON: the functions it replaces, or why it cannot')
    ap.add_argument('--ec-gen', type=int, default=1, metavar='N', help='with --ec-patch: the number of the change')
    ap.add_argument('--rdsd', action='store_true',
                    help='Linux: a server of RDS (lbrdsd) with the classes of the ActiveX DLL projects given as its '
                         'business objects (DataSpace.CreateObject of the clients); -o: the server (default: '
                         '<first project>-rdsd); it takes the command line of lbrdsd')
    ap.add_argument('--plugin', action='store_true',
                    help='Linux: the ActiveX DLL / control project as a plug-in, a shared library <Project>.so that a '
                         'program built with --plugin-host loads from its folders of components at run time (-o: the '
                         '.so; default <Project>.so next to the .vbp)')
    ap.add_argument('--plugin-host', action='store_true',
                    help='Linux: a program that loads plug-ins (lbvc --plugin) from its folders of components: its '
                         'runtime is exported to them (the .vbp: [LinBASIC] PluginHost=1)')
    ap.add_argument('--automation-manager', action='store_true',
                    help='Linux: build the Automation Manager (lbautmgr), the server of Remote Automation for the '
                         'components of LinBASIC Studio (plug-ins of lbvc --plugin) (-o: the program; default: the '
                         'one the IDE uses, in the cache folder of LinBASIC Studio); lbautmgr --help for its options')
    ap.add_argument('--temp', default=None, metavar='FOLDER',
                    help='the folder of the temporary files of lbvc and of the C compiler it runs (default: TMPDIR, '
                         'TEMP or TMP, else the folder of the system); one folder an antivirus can leave alone')
    pk = ap.add_argument_group('portable package (the Package and Deployment Wizard of VB6)')
    pk.add_argument('--package', nargs='?', const='', default=None, metavar='FOLDER',
                    help='make the portable package of a .vbp: FOLDER/<program>-<target>/ with all the program needs '
                         'next to it, and its archive (default FOLDER: Package in the project folder, or the last one)')
    pk.add_argument('--format', choices=['folder', 'zip', 'tar.gz', 'appimage'], default=None,
                    help='the archive of the package, or an AppImage (Linux) (default: zip for Windows, tar.gz for Linux, '
                         'or the last one)')
    pk.add_argument('--add', action='append', default=[], metavar='FILE', help='a file of the user to put in the package')
    pk.add_argument('--remove', action='append', default=[], metavar='NAME', help='a file of the list to leave out')
    pk.add_argument('--recompile', choices=['auto', 'yes', 'no'], default='auto',
                    help='make the program again: auto (when a source is newer than it, or there is none), yes, no')
    pk.add_argument('--script', default=None, metavar='NAME', help='the name of the settings (<project>.lbpkg)')
    a = ap.parse_args(argv)
    if not a.inputs and not a.automation_manager:
        ap.error('the following arguments are required: inputs')
    if a.temp:                                  # --temp: tempfile here, TMPDIR / TEMP / TMP for tcc, gcc, mingw
        t = os.path.abspath(os.path.expanduser(a.temp))
        try:
            os.makedirs(t, exist_ok=True)
        except OSError as e:
            ap.error(f'--temp {a.temp}: {e.strerror or e}')
        tempfile.tempdir = t
        for n in ('TMPDIR', 'TEMP', 'TMP'):
            os.environ[n] = t
    if len(a.inputs) == 1 and a.inputs[0].lower().endswith('.mak'):
        try:
            a.inputs[0] = mak_input(a.inputs[0], a.codepage)
        except Exception as e:                  # noqa: BLE001 - a .MAK that cannot be read
            sys.stderr.write(f'{a.inputs[0]}: {e}\n')
            return 1
    if a.automation_manager:
        if a.target != 'linux':
            ap.error('--automation-manager: Linux (on Windows: runtime/win32/lbautmgr.exe, runtime/build-win.sh)')
        sys.stderr.write(f"lbvc: Automation Manager {build_automgr(a.output)} made\n")   # (as it was, when up to date)
        return 0
    if a.rdsd:
        return build_rdsd(a, ap)
    if a.plugin:
        return build_plugin(a, ap)
    if a.plugin_host:
        os.environ['LBVC_PLUGIN_HOST'] = '1'
    if a.package is not None:
        if len(a.inputs) != 1 or not _is_vbp(a.inputs[0]):
            ap.error('--package: one .vbp')
        from .package import run as package
        try:
            sys.stdout.write(package(a.inputs[0], a.target, a.package or None, a.format, a.add, a.remove,
                                     a.recompile, a.script, a.codepage, log=lambda s: sys.stderr.write(s + '\n')))
        except VBError as e:
            sys.stderr.write(str(e) + '\n')
            return 1
        return 0
    try:
        order = parse_order(a.order) if a.order else None
    except ValueError as e:
        ap.error(str(e))
    if os.environ.get('LBVC_DEBUG') == '1' and a.target == host_target():   # the tests: with the hooks of the debugger
        a.debug = True
    com_syskind = 0                             # an ActiveX DLL for Windows: a COM server (Phase 21)
    if a.target in TARGETS and len(a.inputs) == 1 and _is_vbp(a.inputs[0]) and not a.check:
        try:
            pr = load_project(a.inputs[0], a.codepage)
            if pr.type.lower() in ('oledll', 'oleexe', 'control'):
                com_syskind = 3 if a.target == 'win64' else 1
                # an ActiveX Document project (Phase 56) run by the IDE, or --udoc-host: the document host program
                # of LinBASIC (as on Linux), not the COM server of Internet Explorer
                if (a.ide or a.udoc_host) and any(k == 'UserDocument' for k, _, _ in pr.members()):
                    com_syskind = 0
                # an IIS Application run by the IDE, or --webserver: the web server program of LinBASIC (Phase 57)
                if (a.ide or a.webserver) and any(k == 'Designer' and webclass_file(pr.resolve(r))
                                                  for k, _, r in pr.members()):
                    com_syskind = 0
        except Exception:                       # noqa: BLE001 - compile_project reports what is wrong with it
            pass
    if a.target != host_target() and not (a.target in TARGETS and use_tcc(a.target)) and not com_syskind:
        a.debug = False                         # the debugger: a program that runs here (a COM server: <server>.dbg)
    if a.ec_patch:                              # (a change in break mode: its compile errors now, as VB6 at F5)
        os.environ['LBVC_NO_ON_DEMAND'] = '1'
        try:
            with open(a.ec_patch) as f:
                flags = '/* lbvc:ec-flags ' in f.read(200)
        except OSError:
            flags = False
        if flags and len(a.inputs) == 1 and _is_vbp(a.inputs[0]):
            try:                                # a component the IDE runs (Phase 49): its unit, as the program has it
                if load_project(a.inputs[0], a.codepage).type.lower() in ('oledll', 'control', 'oleexe'):
                    return ec_component_patch(a)
            except Exception:                   # noqa: BLE001 - compile_project reports what is wrong with it
                pass
    from . import ocxlic
    ocxlic.TARGET = a.target                    # (the runtime licence keys of licensed controls: Make on Windows)
    try:
        csrc, name = compile_project(a.inputs, a.codepage, a.debug, order=order, ide=a.ide, com_syskind=com_syskind)
        if a.console:
            csrc.console = True
        for w in WARNINGS:
            sys.stderr.write(w + '\n')
        if a.target == 'linux' and uses_com(csrc):
            sys.stderr.write(f"{name}:0:0: warning: {COM_WARNING}\n")
    except VBError as e:
        sys.stderr.write(str(e) + '\n')
        return 1
    except OSError as e:
        sys.stderr.write(f"lbvc: {e}\n")
        return 1
    if a.check:
        return 0
    # the components the IDE runs now (Run of an ActiveX DLL, its file linbasic-debug-<name>): their units external,
    # the program linked for a library of a change - Edit and Continue in the component (Phase 49, Linux)
    live = [cn for cn, _ in getattr(csrc, 'units', ()) if os.path.exists(component_debug_path(cn))] \
        if a.target == 'linux' and not a.ec_patch and not csrc.component else []
    if live and not ((a.ec or a.ec_patch) and a.debug):
        from . import ecpatch
        ext = type(csrc)(csrc)
        ext.__dict__.update(csrc.__dict__)
        ext.units = tuple((cn, ecpatch.externalize_unit(u, cn) if cn in live else u) for cn, u in csrc.units)
        csrc = ext
    server = csrc.component and getattr(csrc.comp, 'com_model', None) is not None
    if (a.ec or a.ec_patch) and a.debug and (not csrc.component or server and use_tcc(a.target)):
        # Edit and Continue (Phase 46; the COM server of the Run of an ActiveX DLL on Windows: Phase 49)
        from . import ecpatch
        ext = type(csrc)(ecpatch.externalize(csrc))
        ext.__dict__.update(csrc.__dict__)
        # the components compiled into it (a project group, Phase 49): their units external too, each with its names
        ext.units = tuple((cn, ecpatch.externalize_unit(u, cn)) for cn, u in getattr(csrc, 'units', ()))
        csrc = ext
        if a.ec_patch:
            return ec_patch(csrc, a, ecpatch)
    if csrc.component and getattr(csrc.comp, 'com_model', None) is not None:
        # an ActiveX DLL for Windows: the COM server (Phase 21); registered for the programs of LinBASIC too, which
        # compile it into themselves
        pr = csrc.project
        ext = {'oleexe': '.exe', 'control': '.ocx'}.get(csrc.comp.ptype, '.dll')
        dll = a.output or os.path.join(os.path.dirname(os.path.abspath(a.inputs[0])),
                                       os.path.basename(pr.exe_name) if pr.exe_name.lower().endswith(ext)
                                       else name + ext)
        if a.emit_c:
            with open(os.path.splitext(dll)[0] + '.c', 'w') as f:
                f.write(csrc)
            return 0
        ec = a.ec and a.debug and use_tcc(a.target)
        out = build_server_windows(csrc, dll, find_runtime(), a.target, ec=ec)
        if ec:                                  # (Phase 49: the library of a change imports the server's names)
            from . import ecpatch
            with open(out + '.ec.c', 'w') as f:
                f.write(f"/* lbvc:ec-def {os.path.splitext(out)[0] + '.def'} */\n")
                f.write(ecpatch.join_units(csrc, csrc.units))
        nm = register_component(a.inputs[0], a.codepage)
        write_vbds(csrc, os.path.dirname(os.path.abspath(out)))   # (Phase 56: the .vbd of its user documents)
        write_asps(csrc, os.path.dirname(os.path.abspath(out)))   # (Phase 57: the .asp of its WebClasses)
        write_dhtml_pages(csrc, os.path.dirname(os.path.abspath(out)))   # (Phase 61: the pages of its designers)
        how = f"{os.path.basename(out)} /regserver" if ext == '.exe' else "regsvr32"
        sys.stderr.write(f"lbvc: COM server {out} made ({a.target}); register it with {how}\n")
        if a.complus and ext == '.dll':
            cat = None                          # (Phase 54: the catalog of the component, if it has one)
            for d in (os.path.dirname(os.path.abspath(a.inputs[0])), os.path.dirname(os.path.abspath(out))):
                for n in (getattr(csrc, 'project_name', '') or '', os.path.splitext(os.path.basename(out))[0]):
                    if n and os.path.exists(os.path.join(d, n + '.complus')) and not cat:
                        cat = os.path.join(d, n + '.complus')
            complus_install(out, a.complus, a.complus_server, cat)
        return 0
    if csrc.component:                          # an ActiveX DLL: no program of its own; Make registers it
        with tempfile.TemporaryDirectory(prefix='lbvc-') as td:
            rt = find_runtime()
            check = (linux_tcc() + ['-c', '-o', os.path.join(td, 'x.o')] if linux_tcc() else
                     [os.environ.get('CC') or 'gcc', '-fsyntax-only']) if os.name != 'nt' else \
                [windows_tcc(rt, host_target())[0], '-B' + windows_tcc(rt, host_target())[1], '-c', '-o', os.path.join(td, 'x.o')]
            for c in write_units(csrc, td):
                r = subprocess.run(check + ['-w', '-I', rt, c],
                                   capture_output=True, text=True)
                if r.returncode != 0:
                    sys.stderr.write(r.stderr)
                    raise SystemExit("lbvc: C compiler failed (this is a bug in lbvc)")
        nm = register_component(a.inputs[0], a.codepage)
        sys.stderr.write(f"lbvc: component {nm} registered ({registry_path()}); the programs that use it "
                         f"compile it into themselves\n")
        return 0
    if _is_vbp(a.inputs[0]) and not getattr(csrc, 'addin', False) and not getattr(csrc, 'webclasses', ()) and \
            not getattr(csrc, 'dhtml_pages', ()) and \
            load_project(a.inputs[0], a.codepage).type.lower() in COMPONENT_TYPES:
        nm = register_component(a.inputs[0], a.codepage)    # an ActiveX EXE: a program, and a component
        sys.stderr.write(f"lbvc: component {nm} registered ({registry_path()})\n")
    out = a.output or os.path.join(os.path.dirname(os.path.abspath(a.inputs[0])), name)
    if a.emit_c:
        with open(out if out.endswith('.c') else out + '.c', 'w') as f:
            f.write(csrc)
        for i, (cn, u) in enumerate(csrc.units):
            with open((out[:-2] if out.endswith('.c') else out) + f'-{cn}.c', 'w') as f:
                f.write(u)
        return 0
    ec = a.ec and a.debug and (a.target == 'linux' or use_tcc(a.target))   # (Windows: the programs tcc makes)
    build_exe(csrc, out, find_runtime(), debug_build=a.debug, target=a.target, ec=ec or bool(live))
    write_vbds(csrc, os.path.dirname(os.path.abspath(out)))   # (Phase 56: the .vbd of its user documents)
    write_asps(csrc, os.path.dirname(os.path.abspath(out)))   # (Phase 57: the .asp of its WebClasses)
    write_dhtml_pages(csrc, os.path.dirname(os.path.abspath(out)))   # (Phase 61: the pages of its designers)
    if live:                                    # the C of each component the IDE runs, as this program has it
        from . import ecpatch
        units = dict(csrc.units)
        for cn in live:
            try:
                with open(component_debug_path(cn) + '.ec.c', 'w') as f:
                    f.write(f"/* lbvc:ec-flags debug={int(bool(a.debug))} ide={int(bool(a.ide))} "
                            f"order={a.order or ''} */\n")
                    f.write(ecpatch.join_units('', [(cn, units[cn])]))
            except OSError as e:
                sys.stderr.write(f"lbvc: {e}\n")
    if ec:
        exe = out if a.target == 'linux' or out.lower().endswith('.exe') else out + '.exe'
        from . import ecpatch
        with open(out + '.ec.c', 'w') as f:
            if a.target != 'linux':             # (the names the library of a change imports from the program)
                f.write(f"/* lbvc:ec-def {os.path.splitext(exe)[0] + '.def'} */\n")
            f.write(ecpatch.join_units(csrc, csrc.units))   # (the units of the components of a group: Phase 49)
    return 0


def vbd_bytes(clsid):
    """Phase 56: a .vbd as VB6's Make writes it - an OLE compound file with no stream, its root storage the CLSID of
    the user document and the time of now (VB-TESTS/DEV-56 p1/made: 1536 bytes)"""
    import struct, time, uuid
    b = bytearray(1536)
    b[0:8] = bytes((0xD0, 0xCF, 0x11, 0xE0, 0xA1, 0xB1, 0x1A, 0xE1))
    struct.pack_into('<HHHHH', b, 0x18, 0x3E, 3, 0xFFFE, 9, 6)
    struct.pack_into('<IIIIIIIII', b, 0x2C, 1, 1, 0, 0x1000, 0xFFFFFFFE, 0, 0xFFFFFFFE, 0, 0)
    for i in range(1, 109):
        struct.pack_into('<I', b, 0x4C + 4 * i, 0xFFFFFFFF)
    for i in range(128):                        # the FAT: itself, the directory
        struct.pack_into('<I', b, 512 + 4 * i, 0xFFFFFFFD if i == 0 else 0xFFFFFFFE if i == 1 else 0xFFFFFFFF)
    d = 1024
    name = 'Root Entry'.encode('utf-16-le')
    b[d:d + len(name)] = name
    struct.pack_into('<HBB', b, d + 0x40, len(name) + 2, 5, 0)
    for e in range(4):
        struct.pack_into('<III', b, d + 128 * e + 0x44, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF)
    b[d + 0x50:d + 0x60] = uuid.UUID(clsid.strip('{}')).bytes_le
    struct.pack_into('<Q', b, d + 0x6C, int(time.time() * 10000000) + 116444736000000000)
    struct.pack_into('<II', b, d + 0x74, 0xFFFFFFFE, 0)
    return bytes(b)


def write_vbds(csrc, folder):
    """Phase 56: Make of an ActiveX Document project writes the .vbd of each user document next to the program"""
    comp = getattr(csrc, 'comp', None)
    if comp is None or not hasattr(comp, 'udoc_guids'):
        return
    for nm, g in comp.udoc_guids():
        try:
            with open(os.path.join(folder, nm + '.vbd'), 'wb') as f:
                f.write(vbd_bytes(g))
        except OSError as e:
            sys.stderr.write(f"lbvc: {e}\n")


def dhtml_own_clsid(project, cls):
    """Phase 61: the CLSID of a page of a DHTML Application made as a program (Linux): its own, the same from build to
    build (the object of the page names it)"""
    import uuid
    return '{' + str(uuid.uuid5(uuid.NAMESPACE_URL, f"linbasic:dhtmlpage:{project}.{cls}".lower())).upper() + '}'


def dhtml_page_file(project, cls, info):
    """the name of the .htm Make writes for a page: BuildFile's (VB6 writes it there; LinBASIC next to the program),
    else VB6's default <Project>_<Page>.htm"""
    import re
    b = (info or {}).get('build') or ''
    return re.split(r'[\\/]', b)[-1] if b.strip() else f"{project}_{cls}.htm"


def write_dhtml_pages(csrc, folder):
    """Phase 61: Make of a DHTML Application writes the page of each designer next to the program / the DLL: its HTML
    with the object of its class after <BODY> (VB6's bytes, oracle VB-TESTS/DEV-61/t1); the CLSID is the COM
    server's (Windows) or the program's own (Linux)"""
    from .designers import dhtml_page
    comp = getattr(csrc, 'comp', None)
    proj = getattr(csrc, 'project_name', '')
    for nm, info in getattr(csrc, 'dhtml_pages', ()):
        g = None
        if comp is not None and getattr(comp, 'com_model', None) is not None:
            cm = comp.com_model.by_key.get(nm.lower())
            g = getattr(cm, 'clsid', None) if cm else None
        g = '{' + str(g).strip('{}').upper() + '}' if g else dhtml_own_clsid(proj, nm)
        try:
            with open(os.path.join(folder, dhtml_page_file(proj, nm, info)), 'wb') as f:
                f.write(dhtml_page(info.get('html') or b'', info.get('id') or nm, g))
        except OSError as e:
            sys.stderr.write(f"lbvc: {e}\n")


def write_asps(csrc, folder):
    """Phase 57: Make of an IIS Application writes the .asp of each WebClass (NameInURL.ASP, VB6's bytes) next to the
    program or the COM server - the page IIS (or the server of the program) runs"""
    from .designers import webclass_asp
    for nm, url, state in getattr(csrc, 'webclasses', ()):
        try:
            with open(os.path.join(folder, url + '.ASP'), 'wb') as f:
                f.write(webclass_asp(f"{getattr(csrc, 'project_name', '')}.{nm}", state).encode('cp1252'))
        except OSError as e:
            sys.stderr.write(f"lbvc: {e}\n")


def rdsd_classes(pr):
    """the creatable public classes of an ActiveX DLL project (VB_Exposed and VB_Creatable): its business objects"""
    out = []
    for kind, mname, rel in pr.members():
        if kind != 'Class':
            continue
        try:
            text = open(pr.resolve(rel), 'rb').read().decode('latin-1')
        except OSError:
            continue
        exposed = re.search(r'(?im)^Attribute\s+VB_Exposed\s*=\s*True', text)
        creatable = re.search(r'(?im)^Attribute\s+VB_Creatable\s*=\s*True', text)
        if exposed and creatable:
            out.append(mname)
    return out


def build_rdsd(a, ap):
    """lbvc --rdsd DLL.vbp... [-o SERVER] (Phase 51): the server of RDS with the classes of these ActiveX DLL projects as
    its business objects - a program (Standard EXE) whose Sub Main is lbrdsd, the DLLs compiled into it as every
    program of LinBASIC Studio on Linux has its components; lbrdsd's command line, with -o for each class"""
    if a.target != 'linux':
        ap.error('--rdsd: a server for Linux (on Windows the business objects are COM servers under IIS: regsvr32 '
                 'and the ADCLaunch key)')
    refs, progids = [], []
    for vbp in a.inputs:
        if not _is_vbp(vbp):
            ap.error(f'--rdsd: {vbp}: an ActiveX DLL project (.vbp)')
        try:
            pr = load_project(vbp, a.codepage)
        except Exception as e:                  # noqa: BLE001 - a .vbp that cannot be read
            sys.stderr.write(f'{vbp}: {e}\n')
            return 1
        if pr.type.lower() != 'oledll':
            ap.error(f'--rdsd: {vbp}: not an ActiveX DLL project (Type=OleDll)')
        refs.append(os.path.abspath(vbp))
        progids += [f'{pr.name}.{c}' for c in rdsd_classes(pr)]
    first = os.path.splitext(os.path.basename(a.inputs[0]))[0]
    out = os.path.abspath(a.output or os.path.join(os.path.dirname(os.path.abspath(a.inputs[0])), first + '-rdsd'))
    opts = ' '.join(f'-o {p}' for p in progids)
    with tempfile.TemporaryDirectory(prefix='lbvc-rdsd-') as td:
        with open(os.path.join(td, 'LbRdsd.bas'), 'w', newline='\r\n') as f:
            f.write('Attribute VB_Name = "LbRdsd"\n'
                    "' the server of RDS (lbvc --rdsd): lbrdsd with the business objects of the DLLs\n"
                    'Sub Main()\n'
                    '    Dim df As Object, e As Long\n'
                    '    Set df = CreateObject("RDSServer.DataFactory")\n'
                    f'    e = df.LbServe("{opts}")\n'
                    'End Sub\n')
        nm = re.sub(r'\W', '_', os.path.basename(out)) or 'rdsd'
        with open(os.path.join(td, 'LbRdsd.vbp'), 'w', newline='\r\n') as f:
            f.write('Type=Exe\n' + ''.join(f'Reference=*\\A{r}\n' for r in refs) +
                    'Module=LbRdsd; LbRdsd.bas\nStartup="Sub Main"\n'
                    f'Name="{nm}"\nExeName32="{nm}"\nCompatibleMode="0"\n')
        try:
            csrc, _ = compile_project([os.path.join(td, 'LbRdsd.vbp')], a.codepage)
        except VBError as e:
            sys.stderr.write(str(e) + '\n')
            return 1
        build_exe(csrc, out, find_runtime(), target='linux')
    sys.stderr.write(f"lbvc: server of RDS {out} made; business objects: {', '.join(progids) or '(none)'}\n"
                     f"      {os.path.basename(out)} -p 8080 [-s 8443 -c cert.pem -k key.pem] [-m 'C:\\data=/srv/data'] ...\n")
    return 0


def automgr_path():
    """where the IDE keeps the Automation Manager of Linux it builds (lbvc --automation-manager)"""
    base = os.environ.get('XDG_CACHE_HOME') or os.path.join(os.path.expanduser('~'), '.cache')
    return os.path.join(base, 'linbasic-studio', 'automgr', 'lbautmgr')


def build_automgr(out=None, rt=None, cc=None, force=False):
    """the Automation Manager of Linux (Phase 65 part 2, runtime/lbautmgr.c): the server of Remote Automation for the
    components of LinBASIC Studio, which it loads as plug-ins (lbvc --plugin) from the folders of components - so it
    is linked as a program that loads plug-ins: all of the runtime exported (the language, the data, the forms when
    the forms runtime is there). Built again when a source of the runtime is newer; returns its path."""
    import glob
    rt = rt or find_runtime()
    out = os.path.abspath(out or automgr_path())
    src = os.path.join(rt, 'lbautmgr.c')
    if not os.path.exists(src):
        raise SystemExit(f"lbvc: {src} not found")
    tcc = None if (cc or os.environ.get('CC')) else linux_tcc()
    cc = cc or os.environ.get('CC') or shutil.which('gcc') or shutil.which('cc')
    if not tcc:
        if not cc:
            raise SystemExit("lbvc: no C compiler (gcc) on this computer: sudo apt install gcc")
        ensure_runtime(rt)
    deps = [src, os.path.join(rt, 'libvbrt.a'), os.path.join(rt, 'libvbdb.a'), os.path.join(rt, 'forms', 'libvbforms.a')]
    deps += glob.glob(os.path.join(rt, '*.h'))
    if not force and not _stale(out, deps):
        return out
    os.makedirs(os.path.dirname(out), exist_ok=True)
    whole = lambda lib: ['-Wl,--whole-archive', lib, '-Wl,--no-whole-archive']
    libs = []
    fl = os.path.join(rt, 'forms', 'libvbforms.a')
    qt = qt_link_flags() if (not tcc and os.path.exists(fl)) else []
    if qt:                                      # components with forms: the Qt runtime, as a program with forms
        libs += whole(fl)
    dl = os.path.join(rt, 'libvbdb.a')
    if os.path.exists(dl):
        libs += whole(dl)
    libs += whole(os.path.join(rt, 'libvbrt.a')) + ['-lm', '-ldl', '-lpthread']
    if qt:
        libs += ['-Wl,--disable-new-dtags', '-Wl,-rpath,' + PACKAGE_LIBDIR] + qt + ['-lstdc++']
    if tcc:
        cmd = tcc + ['-w', '-D_GNU_SOURCE', '-I', rt, '-rdynamic', src] + libs + ['-o', out + '.tmp']
    else:
        cmd = [cc, '-O1', '-w', '-fPIC', '-D_GNU_SOURCE', '-I', rt, '-rdynamic', src] + libs + ['-o', out + '.tmp']
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        sys.stderr.write(r.stderr[-4000:])
        raise SystemExit("lbvc: the Automation Manager could not be built")
    os.replace(out + '.tmp', out)
    return out


PLUGIN_REG = """/* lbvc --plugin: the registration of the components of the plug-in (component.c loads it) */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <string.h>
#include "vbrt.h"
%(decls)s
/* App.Path / App.EXEName in the plug-in: its own folder and name, as VB6 gives them in a DLL (the units are compiled
   with -Dvb_app_path=lb_plugin_app_path ...) */
#undef vb_app_path
#undef vb_app_exename
vbs vb_app_path(void);
vbs vb_app_exename(void);
vbs lb_plugin_app_path(void);
vbs lb_plugin_app_path(void)
{
    Dl_info di;
    if (!dladdr((void *)lb_plugin_app_path, &di) || !di.dli_fname) return vb_app_path();
    char b[4096];
    strncpy(b, di.dli_fname, sizeof b - 1); b[sizeof b - 1] = 0;
    char *s = strrchr(b, '/');
    if (s && s != b) *s = 0; else if (s) s[1] = 0; else strcpy(b, ".");
    return vb_sfromutf8(b);
}
vbs lb_plugin_app_exename(void) { return vb_sfromutf8("%(name)s"); }
__attribute__((visibility("default"))) const char lb_plugin_name[] = "%(name)s";
__attribute__((visibility("default"))) void lb_plugin_register(void)
{
%(calls)s}
"""


def build_plugin(a, ap):
    """lbvc --plugin PROJECT.vbp [-o FILE.so] (Linux): an ActiveX DLL / control project as a plug-in - its C (and that
    of the components it uses) as a program of LinBASIC Studio has it compiled into itself, in a shared library whose
    names stay inside it (but lb_plugin_register, which registers the components); the runtime is the program's
    (lbvc --plugin-host). component.c loads <Project>.so from the folders of components (probe.c) when a class
    "Project.Class" is asked for that the program does not have"""
    if a.target != 'linux':
        ap.error('--plugin: Linux (on Windows an ActiveX DLL / OCX made by lbvc is found in the folders of components '
                 'as it is, without registration)')
    if len(a.inputs) != 1 or not _is_vbp(a.inputs[0]):
        ap.error('--plugin: one ActiveX DLL or ActiveX control project (.vbp)')
    vbp = a.inputs[0]
    try:
        pr = load_project(vbp, a.codepage)
    except Exception as e:                      # noqa: BLE001 - a .vbp that cannot be read
        sys.stderr.write(f'{vbp}: {e}\n')
        return 1
    if pr.type.lower() not in ('oledll', 'control', 'oleexe'):
        ap.error(f'--plugin: {vbp}: not an ActiveX DLL / EXE / control project')
    out = os.path.abspath(a.output or os.path.join(os.path.dirname(os.path.abspath(vbp)), pr.name + '.so'))
    os.environ['LBVC_COMPONENT_HOOKS'] = '0'    # (no debugger in a plug-in)
    with tempfile.TemporaryDirectory(prefix='lbvc-plugin-') as td:
        with open(os.path.join(td, 'LbPlug.bas'), 'w', newline='\r\n') as f:
            f.write('Attribute VB_Name = "LbPlug"\nSub Main()\nEnd Sub\n')
        with open(os.path.join(td, 'LbPlug.vbp'), 'w', newline='\r\n') as f:
            f.write('Type=Exe\n' f'Reference=*\\A{os.path.abspath(vbp)}\n'
                    'Module=LbPlug; LbPlug.bas\nStartup="Sub Main"\nName="LbPlugHost"\nCompatibleMode="0"\n')
        try:
            csrc, _ = compile_project([os.path.join(td, 'LbPlug.vbp')], a.codepage)
        except VBError as e:
            sys.stderr.write(str(e) + '\n')
            return 1
        for w in WARNINGS:
            if 'objects of COM' not in w:
                sys.stderr.write(w + '\n')
        units = list(getattr(csrc, 'units', ()))
        if not units:
            sys.stderr.write(f'{vbp}: nothing to put in the plug-in\n')
            return 1
        regs = re.findall(r'\b(lbvc_comp_\w+)\(\);', csrc)   # (in the order the program calls them)
        regs = list(dict.fromkeys(regs))
        db = any('/* lbvc:db */' in u for _, u in units)
        decls = ''.join(f'void {r}(void);\n' for r in regs) + ('void vb_db_init(void);\n' if db else '')
        calls = ('    vb_db_init();\n' if db else '') + ''.join(f'    {r}();\n' for r in regs)
        cfiles = []
        for i, (_, u) in enumerate(units):
            p = os.path.join(td, f'comp{i}.c')
            with open(p, 'w') as f:
                f.write(u)
            cfiles.append(p)
        reg = os.path.join(td, 'lbplugin.c')
        with open(reg, 'w') as f:
            f.write(PLUGIN_REG % {'decls': decls, 'calls': calls, 'name': pr.name})
        cfiles.append(reg)
        rt = find_runtime()
        cc = os.environ.get('CC') or shutil.which('gcc') or 'cc'
        cmd = [cc, '-O1', '-w', '-fPIC', '-fvisibility=hidden', '-shared', '-Wl,-Bsymbolic', '-I', rt,
               '-Dvb_app_path=lb_plugin_app_path', '-Dvb_app_exename=lb_plugin_app_exename'] + cfiles[:-1] + \
            [cfiles[-1], '-ldl', '-o', out]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            link_failed(r, csrc)
    names = ', '.join(cn for cn, _ in units)
    sys.stderr.write(f"lbvc: plug-in {out} made ({names}); a program built with --plugin-host loads it from its "
                     f"folders of components\n")
    return 0


def component_debug_path(name):
    """the file of a component the IDE runs (Run of an ActiveX DLL / Control, runner.component_debug_file): the IDE's
    socket; <it>.ec.c the C of the component as a program that has it was compiled (Edit and Continue, Phase 49)"""
    d = os.environ.get('XDG_RUNTIME_DIR') or (os.environ.get('TEMP') if os.name == 'nt' else '') or '/tmp'
    return os.path.join(d, 'linbasic-debug-' + name.lower())


def ec_component_patch(a):
    """lbvc --debug --ec-patch OLD COMPONENT.vbp: the change of a component that the IDE runs, for a program that has
    it compiled into itself (OLD: <component file>.ec.c, written when that program was compiled; Phase 49)"""
    from . import ecpatch
    try:
        with open(a.ec_patch) as f:
            old = f.read()
    except OSError as e:
        sys.stderr.write(f"lbvc: {a.ec_patch}: {e.strerror}\n")
        return 1
    m = re.search(r'/\* lbvc:ec-flags debug=(\d) ide=(\d) order=(.*?) \*/', old)
    debug = bool(m and m.group(1) == '1')
    ide = bool(m and m.group(2) == '1')
    order = parse_order(m.group(3)) if m and m.group(3) else None
    os.environ['LBVC_NO_ON_DEMAND'] = '1'
    try:
        csrc, name = compile_project(a.inputs, a.codepage, debug, True, None, order, ide)
    except VBError as e:
        sys.stderr.write(str(e) + '\n')
        return 1
    pc = type(csrc)(ecpatch.split_units(old)[''])     # (the program's part: the flags, as in OLD)
    pc.__dict__.update(csrc.__dict__)
    pc.units = ((name, ecpatch.externalize_unit(csrc, name)),)
    return ec_patch(pc, a, ecpatch)


def ec_patch(csrc, a, ecpatch):
    """lbvc --debug --ec-patch OLD.ec.c -o PATCH: the library of a change made in break mode (Edit and Continue)"""
    import json
    try:
        with open(a.ec_patch) as f:
            old = f.read()
    except OSError as e:
        sys.stderr.write(f"lbvc: {a.ec_patch}: {e.strerror}\n")
        return 1
    m = re.search(r'/\* lbvc:ec-def (.*?) \*/', old)
    win = a.target in TARGETS
    out = a.output or os.path.splitext(a.ec_patch)[0] + f'.ec{a.ec_gen}' + ('.dll' if a.target in TARGETS else '.so')
    # the program and the units of its components (a group, Phase 49): a patch of each that changed, one library
    oparts = ecpatch.split_units(old)
    nparts = {'': str(csrc)}
    if csrc.component and getattr(csrc.comp, 'com_model', None) is not None and '' in oparts:
        nparts[''] = ecpatch.same_guids(oparts[''], nparts[''])     # (a COM server: the GUIDs it was made with)
    nparts.update(dict(getattr(csrc, 'units', ())))
    pairs, reason, cfiles, keep = [], None, [], {}
    for key, ntext in nparts.items():
        otext = oparts.get(key)
        if otext is None:
            reason = reason or f"a new component ({key})"
            continue
        keep[key] = ecpatch.keep_types(otext, ntext)   # (the structs of the classes as the program has them)
        if otext == ntext:
            continue
        text, kp, kr = ecpatch.make_patch(otext, ntext, a.ec_gen, windows=win)
        reason = reason or kr
        if kp:
            cfile = os.path.splitext(out)[0] + ('' if not key else '-' + re.sub(r'\W', '_', key)) + '.c'
            with open(cfile, 'w') as f:
                f.write(text)
            cfiles.append(cfile)
            pairs += kp
    for key in oparts:
        if key not in nparts:
            reason = reason or f"a component left the program ({key})"
    res = {'funcs': pairs, 'reset': reason}
    if reason is None and pairs:
        rt = find_runtime()
        if win:
            r = build_ec_dll(cfiles, out, rt, a.target, m.group(1) if m else None, csrc)
        else:
            tcc = linux_tcc()
            cc = tcc if tcc else [os.environ.get('CC') or shutil.which('gcc') or 'cc', '-O0', '-fPIC']
            r = subprocess.run(cc + ['-w', '-shared', '-I', rt] + cfiles + ['-o', out],
                               capture_output=True, text=True)
        if r.returncode != 0:
            res['reset'] = 'the C compiler failed: ' + (r.stderr.strip().splitlines() or ['?'])[-1]
        else:
            res['lib'] = os.path.abspath(out)
    with open(os.path.splitext(out)[0] + '.new.ec.c', 'w') as f:   # the C of the program after the change
        if m:
            f.write(m.group(0) + '\n')
        f.write(ecpatch.join_units(keep.get('', str(csrc)), [(cn, keep.get(cn, u)) for cn, u in
                                                              getattr(csrc, 'units', ())]))
    res['c'] = os.path.abspath(os.path.splitext(out)[0] + '.new.ec.c')
    sys.stdout.write(json.dumps(res) + '\n')
    return 0


def build_ec_dll(c, out, rt, target, deffile, csrc):
    """the library of a change for a program of Windows (Phase 46γ): tcc, as the program; it imports the program's
    names through the .def of the program (tcc -impdef: the program is linked with -rdynamic) and the runtime's DLLs"""
    class R:
        returncode, stderr = 1, 'lbvc: the names of the program (.def) are missing: make it with --ec'
    if not deffile or not os.path.exists(deffile) or not use_tcc(target):
        return R()
    tcc, tdir = windows_tcc(rt, target)
    dlld = os.path.join(rt, target, 'dll')
    libs = ['vbrt'] + (['vbdb'] if uses_db(csrc) else []) + (['vbforms'] if uses_forms(csrc, target) else [])
    return subprocess.run([tcc, '-B' + tdir, '-DVB_DLL_IMPORT', '-w', '-I', rt, '-shared'] +
                          (list(c) if isinstance(c, (list, tuple)) else [c]) + [deffile, '-L', dlld] +
                          [f'-l{n}' for n in libs] + ['-o', out], capture_output=True, text=True, **NO_WINDOW)
