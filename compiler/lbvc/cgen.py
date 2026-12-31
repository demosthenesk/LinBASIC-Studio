# LinBASIC Studio - lbvc: name/type resolution and C code generation
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""One pass over the syntax tree of all modules of a project:

  * collects the module-level symbols (constants, enums, variables, procedures),
  * resolves every name and computes the static type of every expression,
  * inserts the VB conversions between types,
  * writes C that calls the libvbrt runtime.
"""
import os
from types import SimpleNamespace
import re
from .lexer import VBError
from .parser import N
from .symbols import (NUMERIC, RANK, CT, ARRAY_KIND, SUPPORTED_TYPES, Sym, ctype, zero, cident, is_num,
                      vba_constants, date_literal, is_obj, is_udt, akind, known_type, is_arr, vt_of)
from . import builtins as B
from .evalorder import Model as OrderModel


_LC_SEPS = {1033: ('en_US', '.', ','), 2057: ('en_GB', '.', ','), 1032: ('el_GR', ',', '.'), 1031: ('de_DE', ',', '.'),
            1036: ('fr_FR', ',', ' '), 1040: ('it_IT', ',', '.'), 3082: ('es_ES', ',', '.'), 1043: ('nl_NL', ',', '.'),
            2070: ('pt_PT', ',', ' '), 1046: ('pt_BR', ',', '.'), 1049: ('ru_RU', ',', ' '), 1045: ('pl_PL', ',', ' '),
            1055: ('tr_TR', ',', '.'), 1053: ('sv_SE', ',', ' '), 1041: ('ja_JP', '.', ','), 2052: ('zh_CN', '.', ','),
            1042: ('ko_KR', '.', ',')}


def locale_numsep():
    """(decimal separator, grouping symbol) of the regional settings, as the runtime takes them (core.c lc_table:
    VBRT_LCID, else LC_ALL / LC_NUMERIC / LANG); VB6 converts a String constant with them when it compiles"""
    try:
        lcid = int(os.environ.get('VBRT_LCID', '0'))
    except ValueError:
        lcid = 0
    if lcid in _LC_SEPS:
        return _LC_SEPS[lcid][1:]
    if os.name == 'nt':                          # the regional settings of Windows (the runtime: vbos_user_lcid)
        try:
            import ctypes
            lcid = ctypes.windll.kernel32.GetUserDefaultLCID()
            if lcid in _LC_SEPS:
                return _LC_SEPS[lcid][1:]
        except Exception:                        # noqa: BLE001
            pass
    loc = os.environ.get('LC_ALL') or os.environ.get('LC_NUMERIC') or os.environ.get('LANG') or ''
    for tag, dec, grp in _LC_SEPS.values():
        if loc.startswith(tag):
            return dec, grp
    for tag, dec, grp in _LC_SEPS.values():
        if loc[:2] and loc.startswith(tag[:2]):
            return dec, grp
    return '.', ','


def cstr_lit(text):
    """a C string literal of text (UTF-8, every byte outside printable ASCII as an octal escape)"""
    out = []
    for b in str(text).encode('utf-8'):
        c = chr(b)
        if c in '\\"?':
            out.append('\\' + c)
        elif 32 <= b < 127:
            out.append(c)
        else:
            out.append('\\%03o' % b)
    return '"' + ''.join(out) + '"'

VARIANT = 'Variant'

# the properties of the font and picture objects of stdole, as VB6 binds them early (stdole2.tlb): ByVal oFont.Name
# to As Any passes the String, not a Variant (fafalone's Lems64 ucProgress: was error 49)
STD_PROPS = {'font': {'name': 'String', 'bold': 'Boolean', 'italic': 'Boolean', 'underline': 'Boolean',
                      'strikethrough': 'Boolean', 'weight': 'Integer', 'charset': 'Integer'},
             'picture': {'handle': 'Long', 'hpal': 'Long', 'type': 'Integer', 'width': 'Long', 'height': 'Long'}}
STD_KIND = {'stdfont': 'font', 'font': 'font', 'ifontdisp': 'font',
            'stdpicture': 'picture', 'picture': 'picture', 'ipicturedisp': 'picture'}


def std_t_of(t, tnode):
    """x As StdFont / StdPicture (stdole., VB. or none): 'font' / 'picture', or None"""
    if t != 'Object' or tnode is None or not getattr(tnode, 'name', None):
        return None
    lib, _, short = tnode.name.lower().rpartition('.')
    return STD_KIND.get(short) if lib in ('', 'stdole', 'vb') else None


class ExtObj(str):
    """the type 'Object' of a variable As Comp.Class, a class of a component the program uses (late bound), with the
    class: a call through the variable goes to the members of an object of that class, or - an object of another class
    that implements it - to its implementation of the interface (vb_late_as: "iface.member"), as VB6 calls through
    an interface; also between a program and a plug-in (lbvc --plugin), which each have a copy of the interface"""
    def __new__(cls, progid):
        s = super().__new__(cls, 'Object')
        s.ext_progid = progid
        return s


class E:
    """a compiled expression: C code, VB type, and (for variables) the C pointer to it.
    arr: for an array inside a Type used without an index, the C pointer to its vbarr.
    prop: a public variable of an object (passed ByRef as a copy, like a property)."""
    __slots__ = ('code', 't', 'ptr', 'const', 'arr', 'prop', 'wev', 'fix', 'ext', 'aref', 'late_call')

    def __init__(self, code, t, ptr=None, const=None, arr=None, prop=False, wev=None, fix=None, ext=False):
        self.code, self.t, self.ptr, self.const, self.arr, self.prop = code, t, ptr, const, arr, prop
        self.ext = ext                   # a Single / Double in extended precision (vb_ld), not rounded yet
        self.fix = fix                   # String * n: n
        self.wev = wev                   # WithEvents variable: (handler table, C code of the listener)
        self.aref = None                 # an element of an array: the C pointer to its vbarr (VarPtr)
        self.late_call = False           # a late-bound call with its ByRef values back (late)


# the .ocx libraries whose controls the forms runtime has (ocx.inc); their objects are late bound
OCX_LIBS = {'buttonplusctl', 'frameplusctl', 'scrollbarplusctl', 'mscomctllib', 'comctllib', 'mscomctl2', 'comct2lib', 'msflexgridlib', 'tabdlg', 'richtextlib',
            'picclip', 'mschart20lib', 'mscomdlg', 'mci', 'mscommlib', 'msadodclib', 'msdatagridlib',
            'msdatalistlib', 'msdatareportlib', 'stdformat', 'sysinfolib', 'mswinsocklib', 'inetctlsobjects',
            'msmask', 'msdbgrid', 'msdbctls', 'comctl3', 'msrdc', 'msdatarepeaterlib', 'msmapi',
            'mshierarchicalflexgridlib', 'shdocvw', 'shdocvwctl', 'agentobjects', 'agentobjectsctl',
            'inkedlib', 'inkedlibctl', 'mswless', 'threed', 'gaugelib', 'graphlib', 'msgrid', 'msoutl', 'spin',
            'anibtn', 'keystatlib'}   # (InkEdit of Tablet PC: the RichTextBox of the forms runtime)
OCX_TYPES = {'node', 'nodes', 'listitem', 'listitems', 'listsubitem', 'listsubitems', 'columnheader',
             'columnheaders', 'panel', 'panels', 'button', 'buttons', 'buttonmenu', 'buttonmenus', 'tab', 'tabs',
             'listimage', 'listimages', 'comboitem', 'comboitems', 'imagelist', 'treeview', 'listview', 'toolbar',
             'statusbar', 'progressbar', 'slider', 'tabstrip', 'imagecombo', 'updown', 'dtpicker', 'monthview',
             'flatscrollbar', 'animation', 'msflexgrid', 'sstab', 'richtextbox', 'pictureclip', 'mschart',
             'commondialog', 'adodc', 'datagrid', 'datalist', 'datacombo', 'column', 'columns', 'split', 'splits',
             'selbookmarks', 'mmcontrol', 'mscomm', 'sysinfo', 'winsock', 'inet', 'maskedbox', 'dbgrid', 'dblist',
             'dbcombo', 'coolbar', 'band', 'bands', 'msrdc', 'datarepeater', 'repeaterbindings', 'repeaterbinding',
             'mapisession', 'mapimessages', 'mshflexgrid', 'webbrowser', 'inkedit',
             # the old controls of the VB6 CD (phase 30; Grid, Outline, Graph only with their library)
             'sscheck', 'ssoption', 'ssframe', 'sscommand', 'sspanel', 'ssribbon', 'gauge', 'spinbutton',
             'anipushbutton', 'mhstate',
             # Innovasys ButtonPlus (runtime/forms/ocx_btnplus.inc, 16/12/2026)
             'buttonplus', 'dropdownitems', 'dropdownitem',
             # Innovasys FramePlus, ScrollbarPlus (ocx_frameplus.inc, ocx_sbplus.inc, 16/12/2026)
             'frameplus', 'scrollbarplus',
             # Microsoft Agent (runtime/forms/ocx_agent.inc, Phase 17)
             'iagentctl', 'iagentctlex', 'iagentctlcharacters', 'iagentctlcharacter', 'iagentctlcharacterex',
             'iagentctlballoon', 'iagentctlballoonex', 'iagentctlcommands', 'iagentctlcommandsex', 'iagentctlcommand',
             'iagentctlcommandex', 'iagentctlrequest', 'iagentctlanimationnames', 'iagentctlaudioobject',
             'iagentctlaudioobjectex', 'iagentctlspeechinput', 'iagentctlpropertysheet', 'iagentctluserinput',
             'iagentctlcommandswindow',
             # the Windowless Controls (MSWLESS.OCX, Phase 29): the intrinsic controls of the forms runtime
             'wltext', 'wlframe', 'wlcommand', 'wlcheck', 'wloption', 'wlcombo', 'wllist', 'wlhscroll', 'wlvscroll'}

# the objects of the IDE an add-in uses (phase 12.5): VBIDE, Office (the command bars), AddInDesignerObjects; late
# bound, their events by name (runtime/addin.c)
ADDIN_LIBS = {'vbide', 'office', 'addindesignerobjects'}
ADDIN_TYPES = {'application', 'vbe', 'filecontrol', 'menuitems', 'submenu', 'menuline', 'window', 'windows',
               'linkedwindows', 'events', 'events2', 'vbprojectsevents', 'vbcomponentsevents', 'referencesevents',
               'vbcontrolsevents', 'selectedvbcontrolsevents', 'commandbarevents', 'filecontrolevents',
               'projecttemplate', 'vbproject', 'vbnewprojects', 'vbprojects', 'selectedcomponents', 'components',
               'vbcomponents', 'component', 'vbcomponent', 'formtemplate', 'vbform', 'controltemplate', 'vbcontrol',
               'property', 'properties', 'controltemplates', 'containedvbcontrols', 'vbcontrols',
               'selectedcontroltemplates', 'selectedvbcontrols', 'addins', 'addin', 'idtextensibility', 'codemodule',
               'codepanes', 'codepane', 'references', 'reference', 'members', 'member', 'vbbuildevents',
               'commandbars', 'commandbar', 'commandbarcontrols', 'commandbarcontrol', 'commandbarbutton',
               'commandbarpopup', 'commandbarcombobox', 'addindesigner', 'addininstance', 'idtextensibility2'}

# the classes of the Data Formatting Object Library (runtime/stdfmt.c, MSSTDFMT.DLL), by their names in VB
STDFMT_TYPES = {'stddataformat': 'stddataformat', 'stddataformat2': 'stddataformat', 'istddataformatdisp': 'stddataformat',
                'dataformat': 'stddataformat', 'idataformatdisp': 'stddataformat',
                'stddataformats': 'stddataformats', 'stddataformats2': 'stddataformats',
                'istddataformatsdisp': 'stddataformats', 'dataformats': 'stddataformats', 'idataformatsdisp': 'stddataformats',
                'stddatavalue': 'stddatavalue', 'stddatavalue2': 'stddatavalue', 'istddatavaluedisp': 'stddatavalue'}
STDFMT_NEW = {'stddataformat', 'stddataformats'}

# the classes of the Scripting runtime (runtime/scripting.c), by their names in VB
SCRIPTING_TYPES = {'filesystemobject': 'fso', 'dictionary': 'dictionary', 'textstream': 'textstream',
                   'file': 'file', 'files': 'files', 'folder': 'folder', 'folders': 'folders',
                   'drive': 'drive', 'drives': 'drives',
                   # the interfaces of the type library (As Scripting.IDictionary, IFileSystem ...): the same objects
                   'idictionary': 'dictionary', 'ifilesystem': 'fso', 'ifilesystem3': 'fso', 'itextstream': 'textstream',
                   'ifile': 'file', 'ifilecollection': 'files', 'ifolder': 'folder', 'ifoldercollection': 'folders',
                   'idrive': 'drive', 'idrivecollection': 'drives'}


# MSXML (runtime/xml.c): the documents are classes of the runtime; the interfaces of the nodes (IXMLDOMNode ...)
# are late bound (Object): one object of the runtime is an element and a node
MSXML_DOCS = {'domdocument': 'document', 'domdocument26': 'document26', 'domdocument30': 'document30',
              'domdocument40': 'document40', 'domdocument60': 'document60', 'freethreadeddomdocument': 'ftdocument',
              'freethreadeddomdocument26': 'ftdocument', 'freethreadeddomdocument30': 'ftdocument',
              'freethreadeddomdocument40': 'ftdocument60', 'freethreadeddomdocument60': 'ftdocument60',
              # XSLT and the schema cache (Phase 33: runtime/xmlxslt.inc, xmlval.inc)
              'xsltemplate': 'template', 'xsltemplate26': 'template', 'xsltemplate30': 'template', 'xsltemplate40': 'template60',
              'xsltemplate60': 'template60', 'xmlschemacache': 'schemacache', 'xmlschemacache26': 'schemacache',
              'xmlschemacache30': 'schemacache', 'xmlschemacache40': 'schemacache60', 'xmlschemacache60': 'schemacache60',
              'domfreethreadeddocument': 'ftdocument',
              # XMLHTTP and ServerXMLHTTP (runtime/xmlhttp.c; on Windows the library's, through the same class)
              'xmlhttp': 'xmlhttp', 'xmlhttp26': 'xmlhttp', 'xmlhttp30': 'xmlhttp', 'xmlhttp40': 'xmlhttp',
              'xmlhttp60': 'xmlhttp', 'serverxmlhttp': 'serverxmlhttp', 'serverxmlhttp30': 'serverxmlhttp',
              'serverxmlhttp40': 'serverxmlhttp', 'serverxmlhttp60': 'serverxmlhttp',
              # SAX (runtime/xmlsax.c): the reader, the writer, the attributes (the handlers stay the library's
              # interfaces: a class of the program Implements them)
              'saxxmlreader': 'saxreader', 'saxxmlreader30': 'saxreader', 'saxxmlreader40': 'saxreader',
              'saxxmlreader60': 'saxreader', 'mxxmlwriter': 'mxwriter', 'mxxmlwriter30': 'mxwriter',
              'mxxmlwriter40': 'mxwriter', 'mxxmlwriter60': 'mxwriter', 'saxattributes': 'saxattributes',
              'saxattributes30': 'saxattributes', 'saxattributes40': 'saxattributes', 'saxattributes60': 'saxattributes'}
# interfaces of SAX the runtime's objects answer by late binding (kept in the type library: the handlers' signatures)
# user32 procedures of window classes and the message loop: on Linux the forms runtime has them (winapi_wnd.inc)
WINGUI_PROCS = {'registerclassexa', 'registerclassa', 'registerclassex', 'registerclass', 'createwindowexa',
                'createwindowex', 'getmessagea', 'getmessage', 'dispatchmessagea', 'dispatchmessage',
                'defwindowproca', 'defwindowproc', 'callwindowproca', 'callwindowproc', 'beginpaint'}

# user32 procedures without windows or device contexts (winapi.inc of the runtime itself): no forms runtime for them
USER32_NOGUI = {'setrect', 'setrectempty', 'copyrect', 'inflaterect', 'offsetrect', 'intersectrect', 'unionrect',
                'ptinrect', 'equalrect', 'isrectempty', 'subtractrect', 'charuppera', 'charlowera', 'charupper',
                'charlower', 'wsprintfa', 'wsprintf', 'wsprintfw', 'getsystemmetrics', 'getdoubleclicktime', 'getkeyboardlayout',
                'getkeyboardlayoutname', 'getkeyboardlayoutnamea', 'messagebeep'}
GUI_LIBS = {'gdi32', 'comctl32', 'comdlg32', 'msimg32', 'gdiplus'}

MSXML_LATE = {'ivbsaxxmlreader', 'isaxxmlreader', 'ivbsaxattributes', 'ivbsaxlocator', 'imxwriter', 'imxattributes'}


def _msxml_names():
    import json as _j
    out = set()
    base = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'data', 'vb6', 'typelibs')
    for n in ('MSXML2', 'MSXML'):
        try:
            for t in _j.load(open(os.path.join(base, n + '.json'), encoding='utf-8'))['types']:
                n = t['name'].lower()           # (the DOM only: SAX, XMLHTTP ... stay the library's, by COM)
                if t['kind'] in ('interface', 'dispatch') and n.startswith(('ixmldom', 'ixmlerror', 'ixmlhttprequest',
                                                                            'iserverxmlhttprequest')):
                    out.add(n)
        except (OSError, ValueError):
            pass
    return out


MSXML_NAMES = _msxml_names()


def _msxml_iids():
    """{'MSXML2' / 'MSXML': {name in lower case: (interface in lower case, its IID)}}: TypeOf x Is Lib.Name asks the
    object for the interface (QueryInterface), a coclass for its default interface (VB6: oracle VB-TESTS/DEV-COM438b
    typeof3 / typeof6 - the QueryInterface VB6 makes for each name of MSXML)"""
    import json as _j
    out = {}
    base = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'data', 'vb6', 'typelibs')
    for lib in ('MSXML2', 'MSXML'):
        m = out.setdefault(lib, {})
        try:
            types = _j.load(open(os.path.join(base, lib + '.json'), encoding='utf-8'))['types']
        except (OSError, ValueError):
            continue
        ifs = {t['name'].lower(): t.get('guid') for t in types if t['kind'] in ('interface', 'dispatch') and t.get('guid')}
        for n, g in ifs.items():
            m[n] = (n, g)
        for t in types:
            if t['kind'] != 'coclass':
                continue
            imp = [i for i in t.get('implements', []) if i.get('default') and not i.get('source')] or \
                  [i for i in t.get('implements', []) if not i.get('source')]
            if imp and imp[0]['name'].lower() in ifs:
                d = imp[0]['name'].lower()
                m[t['name'].lower()] = (d, ifs[d])
    return out


MSXML_IIDS = _msxml_iids()


# the classes of DAO (runtime/db/dao.c), by their names in VB; the collections are one class
DAO_TYPES = {'dbengine': 'dbengine', 'privdbengine': 'dbengine', 'workspace': 'workspace', 'database': 'database',
             'tabledef': 'tabledef', 'field': 'field', 'index': 'index', 'relation': 'relation', 'querydef': 'querydef',
             'parameter': 'parameter', 'recordset': 'recordset', 'error': 'error', 'property': 'property',
             # the workgroup security of Jet (phase 39: runtime/db/daosec.inc)
             'user': 'user', 'group': 'group', 'container': 'container', 'document': 'document'}
DAO_COLLS = {'workspaces', 'databases', 'tabledefs', 'fields', 'indexes', 'relations', 'querydefs', 'parameters',
             'recordsets', 'errors', 'properties', 'containers', 'documents', 'users', 'groups', 'connections',
             'indexfields'}
DAO_NEW = {'tabledef', 'field', 'index', 'relation', 'querydef', 'dbengine'}
# the classes of ADO (runtime/db/ado.c)
ADO_TYPES = {'connection': 'connection', 'recordset': 'recordset', 'command': 'command', 'field': 'field',
             'fields': 'fields', 'parameter': 'parameter', 'parameters': 'parameters', 'error': 'error',
             'errors': 'errors', 'properties': 'properties', 'property': 'property',
             '_connection': 'connection', '_recordset': 'recordset', '_command': 'command', '_parameter': 'parameter',
             'stream': 'stream', '_stream': 'stream'}   # (ADODB.Stream: runtime/db/adostream.inc, Phase 58)
ADO_NEW = {'connection', 'recordset', 'command', 'parameter', 'stream'}
# members of type libraries whose ByRef Long is the first element of an array (the call passes its address: com_call_fn)
VT_ARRAY_MEMBERS = {('dxvbliba', 'direct3ddevice8', 'createpixelshader'),
                    # the item lists of a selection (apidl(0)) of oleexp's IShellFolder (fafalone's ucShellBrowse: the
                    # context menu, the data object of the selected files, 20.20)
                    ('oleexp', 'ishellfolder', 'getuiobjectof'), ('oleexp', 'ishellfolder2', 'getuiobjectof'),
                    ('oleexp', 'ishellfolder', 'getattributesof'), ('oleexp', 'ishellfolder2', 'getattributesof'),
                    ('oleexp', 'iconditionfactory2', 'createcompoundfromarray'),
                    ('oleexp', 'icolumnmanager', 'getcolumns'), ('oleexp', 'icolumnmanager', 'setcolumns')}
# the classes of ADOX (runtime/db/adox.inc); Properties and Property are ADO's
ADOX_TYPES = {'catalog': 'catalog', '_catalog': 'catalog', 'table': 'table', '_table': 'table', 'tables': 'tables',
              'column': 'column', '_column': 'column', 'columns': 'columns', 'index': 'index', '_index': 'index',
              'indexes': 'indexes', 'key': 'key', '_key': 'key', 'keys': 'keys', 'view': 'view', 'views': 'views',
              'procedure': 'procedure', 'procedures': 'procedures', 'group': 'group', '_group': 'group',
              '_group25': 'group', 'user': 'user', '_user': 'user', '_user25': 'user'}
ADOX_NEW = {'catalog', 'table', 'column', 'index', 'key', 'group', 'user'}
# the classes of JRO, Jet and Replication Objects (runtime/db/jro.inc, Phase 53 part 2)
JRO_TYPES = {'replica': 'replica', 'ireplica': 'replica', 'jetengine': 'jetengine', 'ijetengine': 'jetengine',
             'filters': 'filters', 'filter': 'filter'}
JRO_NEW = {'replica', 'jetengine'}
# the classes of RDO 2.0 (runtime/db/rdo.inc); the collections are one class
RDO_TYPES = {'rdoengine': 'engine', '_rdoengine': 'engine', 'rdoenvironment': 'environment',
             '_rdoenvironment': 'environment', 'rdoconnection': 'connection', '_rdoconnection': 'connection',
             'rdoquery': 'query', 'rdopreparedstatement': 'query', 'rdoresultset': 'resultset',
             '_rdoresultset': 'resultset', 'rdocolumn': 'column', '_rdocolumn': 'column', 'rdoparameter': 'parameter',
             'rdotable': 'table', 'rdoerror': 'error', 'rdoenvironments': 'coll', 'rdoconnections': 'coll',
             'rdoqueries': 'coll', 'rdopreparedstatements': 'coll', 'rdoresultsets': 'coll', 'rdocolumns': 'coll',
             'rdoparameters': 'coll', 'rdotables': 'coll', 'rdoerrors': 'coll'}
RDO_NEW = {'connection', 'query'}
# the classes of RDS (runtime/db/rds.inc, Phase 41)
RDS_TYPES = {'datacontrol': 'datacontrol', 'dataspace': 'dataspace', 'datafactory': 'datafactory'}
# the members of DBEngine a program uses without "DBEngine." (it is the application object of DAO)
DAO25_GLOBALS = {'freelocks', 'setdefaultworkspace', 'setdataaccessoption'}   # DBEngine's, of DAO 2.x (phase 43)
DAO_GLOBALS = {'opendatabase', 'createdatabase', 'workspaces', 'errors', 'begintrans', 'committrans', 'rollback',
               'compactdatabase', 'repairdatabase', 'createworkspace', 'idle', 'setoption', 'registerdatabase',
               'version', 'inipath', 'systemdb', 'defaultuser', 'defaultpassword', 'logintimeout', 'defaulttype',
               'opendatabase'}


class ClassInfo:
    def __init__(self, name, mk):
        self.name, self.mk = name, mk
        self.fields = []                 # Sym (storage 'field')
        self.members = {}                # lower name -> Sym (field / proc / prop)
        self.init = self.term = None
        self.defmember = None
        self.enummember = None            # NewEnum (VB_UserMemId = -4): For Each
        self.bindable = []               # the properties marked data bound (VB_MemberFlags with "bindable"), as written
        self.events = {}                 # lower name -> N('event') with .index .psyms
        self.implements = []             # (class key, node) of Implements lines
        self.com_impls = []              # (interface of a type library (com_iface), node): Implements Lib.IFace
        self.implementors = []           # keys of the classes that implement this one
        self.dispatch = {}               # C name of a member proc -> Sym of its interface dispatcher
        self.is_form = False
        self.controls = {}               # form: lower control name -> (name, is control array)
        self.ctl_cls = {}                # form: lower control name -> its class (VB.TextBox, Proj.UserCtl)
        self.ctl_invis = set()           # form: the foreign controls invisible at run time (Phase 62b)
        self.form_root = None            # form: the designer tree of the .frm
        self.form_dir = self.form_enc = None
        self.is_mdi = False
        self.is_uctl = False             # a user control (.ctl): a form inside the form that has it
        self.is_ppg = False              # a property page (.pag) of an .ocx: a form inside a designer's window
        self.is_udoc = False             # a user document (.dob, Phase 56): a user control inside the document host
        self.predeclared = False         # a class with VB_PredeclaredId = True (a DataEnvironment): its default instance
        self.exposed = self.creatable = self.global_ns = False   # Instancing (VB_Exposed, VB_Creatable ...)
        self.progid = None               # an exposed class: "project.class" (one class in every unit)
        self.single_ast = False          # MultiUse = 0 (SingleUse / GlobalSingleUse of an ActiveX EXE)
        self.comp = None                 # a class of a component (ActiveX DLL/EXE) the program uses: CompInfo
        self.persistable = False         # Persistable = 1 where VB6 keeps it (Phase 24)
        self.databinding = False         # DataBindingBehavior <> 0
        self.initprops = self.readprops = self.writeprops = None   # Class_InitProperties / Read / WriteProperties


def udt_free_code(t, ref):
    """C statement freeing the value at ref (a pointer expression) of type t, or None"""
    if t == 'String':
        return f"vb_sfree({ref});"
    if t == 'Variant':
        return f"vb_vfree({ref});"
    if is_obj(t):
        return f"vb_ofree({ref});"
    if is_udt(t):
        return f"U_{t[2:]}_free({ref});"
    if is_arr(t):
        return f"vb_afree({ref});"
    return None


class NullStr(str):
    """the value of vbNullString as the default of an Optional String (a null pointer, not an empty string)"""


class CompInfo:
    """a component (ActiveX DLL / EXE project) compiled into the program: its name, the C function that
    registers it, and its public classes (lower name -> ClassInfo)"""

    def __init__(self, name, reg, classes):
        self.name, self.reg, self.classes = name, reg, classes


STATIC_EXTS = ('.obj', '.lib', '.o', '.a')


def is_static_lib(lib):
    """Declare ... Lib "x.obj" / "x.lib" (Windows) or "x.o" / "x.a" (Linux): an object file linked into the program"""
    return lib.lower().endswith(STATIC_EXTS)


# the classes of type libraries the runtime implements itself (driver.OWN_TYPELIBS): CLSID -> the C function
# giving its vb_class
OWN_COCLASSES = {
    '{E1211353-8E94-11D1-8808-00C04FC2C602}': 'vb_dx_class',     # DxVBLib.DirectX7 (runtime/forms/dx.inc)
    '{E7FF1300-96A5-11D3-AC85-00C04FC2C602}': 'vb_dx8_class',    # DxVBLibA.DirectX8 (runtime/forms/dx8.inc, Phase 20)
    '{58356C5D-0BFD-48ED-93C5-F4520B6233DE}': 'vb_d3dx8_class',  # DxVBLibA.D3DX8
    # the COM+ Services Type Library (runtime/mts.c, Phase 40)
    '{71E38F91-7E88-11CF-9EDE-0080C78B7F89}': 'vb_mts_appserver_class',   # COMSVCSLib.AppServer: GetObjectContext
    '{ECABB0A8-7F19-11D2-978E-0000F8757E2A}': 'vb_mts_secappobj_class',   # GetSecurityCallContextAppObject
    '{7999FC25-D3C6-11CF-ACAB-00A024A55AEF}': 'vb_mts_txctx_class',       # TransactionContext
    '{5CB66670-D3D4-11CF-ACAB-00A024A55AEF}': 'vb_mts_txctx_class',       # TransactionContextEx
    '{2A005C11-A5DE-11CF-9E66-00AA00A3F464}': 'vb_mts_spm_class',         # SharedPropertyGroupManager
    # MSScriptControl.ScriptControl: the runtime's own with its VBScript (runtime/vbscript.c, task #57); a 32-bit
    # program of Windows keeps Microsoft's msscript.ocx, as VB6 (own_coclass)
    '{0E59F1D5-1FBE-11D0-8FF2-00A0D10038BC}': 'vb_vbs_sc_class',
    # Phase 67: the Microsoft Message Queue Object Library (mqoa.dll) - the runtime's own queues on Linux
    # (runtime/msmq.c); on Windows the system's MSMQ by COM (MSMQ_COCLASSES)
    '{D7D6E07C-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_qinfo_class',      # MSMQQueueInfo
    '{D7D6E07E-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_qinfos_class',     # MSMQQueueInfos
    '{D7D6E073-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_query_class',      # MSMQQuery
    '{D7D6E079-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_queue_class',      # MSMQQueue
    '{D7D6E075-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_msg_class',        # MSMQMessage
    '{D7D6E07A-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_event_class',      # MSMQEvent
    '{D7D6E080-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_tx_class',         # MSMQTransaction
    '{D7D6E084-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_disp_class',       # MSMQTransactionDispenser
    '{D7D6E082-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_cdisp_class',      # MSMQCoordinatedTransactionDispenser
    '{D7D6E086-DCCD-11D0-AA4B-0060970DEBAE}': 'vb_msmq_app_class',        # MSMQApplication
    '{39CE96FE-F4C5-4484-A143-4C2D5D324229}': 'vb_msmq_mgmt_class',       # MSMQManagement
    '{EBA96B18-2168-11D3-898C-00E02C074F6B}': 'vb_msmq_dest_class',       # MSMQDestination
    '{33B6D07E-F27D-42FA-B2D7-BF82E11E9374}': 'vb_msmq_nocreate_class',   # MSMQQueueManagement (429, as mqoa.dll)
    '{0188401C-247A-4FED-99C6-BF14119D7055}': 'vb_msmq_nocreate_class',   # MSMQOutgoingQueueManagement
    '{F72B9031-2F0C-43E8-924E-E6052CDC493F}': 'vb_msmq_nocreate_class',   # MSMQCollection
}
WIN32_COM_COCLASSES = {'{0E59F1D5-1FBE-11D0-8FF2-00A0D10038BC}'}
MSMQ_COCLASSES = {c for c, f in OWN_COCLASSES.items() if f.startswith('vb_msmq_')}


def own_coclass(clsid):
    """the runtime's own class of a coclass of a type library, or None"""
    c = (clsid or '').upper()
    if c in WIN32_COM_COCLASSES:
        from . import ocxlic as _ocxlic
        if _ocxlic.TARGET == 'win32' and os.environ.get('LINBASIC_SCRIPT') != 'native':
            return None
    if c in MSMQ_COCLASSES:
        from . import ocxlic as _ocxlic
        if _ocxlic.TARGET in ('win32', 'win64'):
            return None                         # (Windows: MSMQ of the system, by COM)
    return OWN_COCLASSES.get(c)


def ptr_param_name(name):
    """a parameter name that says it is a pointer, in the naming of the Windows API: lp... (lpString2, lpBuffer),
    p and a capital (pData, pvSrc, psz...), ...Ptr / ...Addr... (SrcPtr, lpAddress) - a ByVal LongLong of such a
    name gets the real address of a VarPtr / StrPtr / AddressOf number on 64-bit (dll.c ll_addr); a LongLong of
    another name (liDistanceToMove, qwSize, Offset) is a number - lParam too (MAKELPARAM, x + y * 65536)"""
    return bool(re.match(r'lp[a-zA-Z0-9_]', name) or
                re.match(r'(p|pv|psz|pb|pw|pch|ph|pp|ppv|pdw|pcb)([A-Z0-9_]|$)', name) or
                re.search(r'ptr|addr', name, re.I))


def own_uses_forms(fn):
    """a class of OWN_COCLASSES the forms runtime has (DirectX); the others are libvbrt's"""
    return not fn.startswith('vb_mts_') and not fn.startswith('vb_vbs_') and not fn.startswith('vb_msmq_')

class Compiler:
    def __init__(self, modules, project_name='Project1', startup='Sub Main', app=None, debug=False,
                 component=False, components=None):
        self.modules = modules           # [(module name, syntax tree)]
        self.component = component       # compiled as a component of another program: no main
        self.components = components or []   # the components this program uses (CompInfo)
        self.debug = debug               # lbvc --debug: the hooks of the debugger of the IDE
        self.comp_hooks = False          # a component compiled into a program: its hooks (idle unless a debugger is
                                         # there), its modules after the program's (vb_mbase: vb_dbg_component)
        self.modid = {m.lower(): i for i, (m, _) in enumerate(modules)}
        self.app = app or {}             # App.Title, App.Major ... from the .vbp
        self.uses_forms = False          # Screen, Clipboard, LoadPicture: the forms runtime
        self.uses_web = False            # the WebBrowser: libvbweb.so next to the program (Linux, Phase 34)
        self.ptype = 'exe'               # the type of the project (exe, oleexe, oledll, control)
        self.typelibs = set()            # the type libraries it references: 'dao', 'adodb'
        self.uses_db = False             # a Data control, CreateObject("DAO.DBEngine..."): libvbdb
        self.uses_com = False            # CreateObject of a class the runtime has not: COM (Linux: Wine, 15.6)
        self.static_libs = []            # Declare ... Lib "x.obj" / "x.o": the object files linked into the program
        self.wingui = False              # Declares of window classes (RegisterClassEx ...): Linux needs the forms runtime
        self.uses_d3d11 = False          # Declares of d3d11 / dxgi / d3dcompiler_*: DXVK, vkd3d (Linux, Phase 58)
        self.global_cnames = []          # the module variables and Static locals: a copy of the server swaps them
        self.static_cnames = []
        self.global_types = {}           # cname -> (type, array): the reset of a document server (Phase 56b)
        self.warnings = []               # (file, message): what compiles but will not work
        self.project_name = project_name
        self.startup = startup
        self.globals = {}                # public symbols of all modules
        self.mscopes = {}                # module name (lower) -> {name: Sym}
        self.strings = {}                # literal -> C name
        self.out = []
        self.protos = []
        self.inits = []
        self.consts = dict(vba_constants())
        from . import symbols as _sym       # the other type libraries the project references (Phase 15.1)
        for k, v in _sym.ext_constants().items():
            self.consts.setdefault(k, v)
        self.ext_quals = {d['library'].lower() for d in _sym.EXT_DOCS}
        self.comp_enums = set()          # the Public Enums of the components it uses (lower names)
        for comp in self.components:     # the members of the Public Enums of the components it uses
            for k, v in getattr(comp, 'consts', {}).items():
                self.consts.setdefault(k, v)
            self.comp_enums |= getattr(comp, 'enums', set())
        self.frx_cache = {}
        self.module_names = {m.lower() for m, _ in modules}
        self.tlb_libs = {}               # a referenced type library -> its hidden modules (Types, DLL entries)
        for m, ast in modules:
            if getattr(ast, 'tlb_lib', None):
                self.tlb_libs.setdefault(ast.tlb_lib, set()).add(m.lower())
        self.udts = {}                   # type key -> N('type') with .key .mk .ftypes
        self.udt_names = {}              # (module key or '', lower name) -> type key
        self.udt_own = {}                # (module key, lower name) -> the key of a Public Type of that module
        self.udt_dup = {}                # lower name -> the keys of a Public Type declared in more than one module
        self.enum_names = set()          # (module key or '', lower name) of the Enum types
        self.classes = {}                # class key -> ClassInfo
        self.class_support = []          # C code of class descriptors and late-binding thunks
        self.addressof = {}              # AddressOf: C name of the thunk -> its code
        self.ao_nargs = {}               # (and the Long arguments of the procedure: Windows' real thunk)
        self.keep_debug = True           # Debug.Print: in the IDE (Run) yes; in a made program (Make) no
        self.on_demand = False           # Compile On Demand (IDE runs, --debug): a procedure with a compile error
        self.on_demand_warn = False      # becomes a stub that reports it when called; warn (not in the IDE)
        self.order = ('pcode', False, False, False, False)   # the code VB6 makes (Compile tab; evalorder.py):
        #   mode (pcode/fast/noopt), Remove Integer Overflow Checks, Remove Array Bounds Checks,
        #   Remove Floating Point Error Checks, Allow Unrounded Floating Point Operations (P-code: none of them)

    # ---------------------------------------------------------------- errors
    def err(self, msg, node=None, mod=None):
        raise VBError(msg, getattr(node, 'line', 0), 1, (mod or self.cur_mod_file))

    # ---------------------------------------------------------------- types
    def deftype(self, mod, name):
        return self.mdeftypes[mod].get(name[0].upper(), VARIANT)

    def resolve_type(self, mod, name, node, new=False):
        """VB type of 'As name' in module mod"""
        if name in SUPPORTED_TYPES:
            if new:
                self.err("invalid use of New keyword", node)
            return name
        low = name.lower()
        if low.startswith(('vba.', 'vbrun.')):
            low = low.split('.', 1)[1]
        if low.startswith(self.project_name.lower() + '.'):   # ThisProject.Class: a class of the project itself
            low = low[len(self.project_name) + 1:]
        if new and low in ('stdfont', 'stdole.stdfont', 'stdpicture', 'stdole.stdpicture', 'propertybag', 'vb.propertybag'):
            self.uses_forms = True               # New StdFont / New StdPicture: objects of the forms runtime
            return 'O:' + low.split('.')[-1]
        if low in ('object', 'iunknown', 'stdole.iunknown', 'idispatch', 'stdole.idispatch', 'ienumvariant',
                   'stdole.ienumvariant'):     # (IEnumVARIANT: stdole's, hidden; As IEnumVARIANT in VBCCR's NewEnum)
            if new:
                self.err("invalid use of New keyword", node)
            return 'Object'
        if low in self.classes and not self.udt_names.get((mod, low)):   # (a Private Type of the module wins)
            return 'O:' + low
        lib, _, short = low.rpartition('.')
        if lib and short in self.classes and self.classes[short].progid == low:
            return 'O:' + short                  # Lib.IFace: the copy of a component's interface in this program
        if low.startswith('vb.'):
            low = low[3:]
        if low.startswith('stdole.'):
            low = low[7:]
        from .symbols import lib_enums
        if low in lib_enums() and low not in self.classes:   # As AlignmentConstants: a Long
            if new:
                self.err("invalid use of New keyword", node)
            return 'Long'
        if low in OLE_TYPES:                    # OLE_COLOR ... (stdole): numbers
            if new:
                self.err("invalid use of New keyword", node)
            return OLE_TYPES[low]
        if low in VB_OBJECT_TYPES:              # Control, Form, TextBox ...: late bound
            if new:
                self.err("invalid use of New keyword", node)
            return 'Object'
        if low == 'collection':
            return 'O:collection'
        if (mod, low) in self.enum_names or ('', low) in self.enum_names or low in self.comp_enums or \
                (low.count('.') == 1 and (('', low.split('.')[1]) in self.enum_names
                                          or low.split('.')[1] in self.comp_enums
                                          or tuple(low.split('.')) in self.enum_names)):
            if new:
                self.err("invalid use of New keyword", node)
            return 'Long'
        key = self.udt_names.get((mod, low)) or self.udt_own.get((mod, low)) or self.udt_names.get(('', low))
        if key and low in self.udt_dup and not self.udt_names.get((mod, low)) and not self.udt_own.get((mod, low)) \
                and not self.udts_alike(self.udt_dup[low]):
            self.err(f"ambiguous name detected: {name}", node)   # the Public Types of two other modules differ
        if not key and low.count('.') == 1:      # Module1.MEMORYSTATUS: a Type of that module
            m1, t1 = low.split('.')
            key = self.udt_names.get((m1, t1)) or self.udt_own.get((m1, t1)) or \
                (m1 in self.module_names and self.udt_names.get(('', t1)))
        if key:
            if new:
                self.err("invalid use of New keyword", node)
            return 'U:' + key
        lib, _, short = low.rpartition('.')
        if lib == 'ador':                        # ADOR.Recordset: the Recordset of ADO (its library of MDAC)
            lib = 'adodb'
        if short in STDFMT_TYPES and (lib == 'stdformat' or (not lib and 'stdformat' in self.typelibs)):
            t = STDFMT_TYPES[short]                # StdDataFormat ... (runtime/stdfmt.c)
            if new and t not in STDFMT_NEW:
                self.err("invalid use of New keyword", node)
            return 'O:stdformat.' + t
        if lib in OCX_LIBS or (not lib and short in OCX_TYPES):
            if new:                              # the objects of the .ocx controls: late bound
                self.err("invalid use of New keyword", node)
            return 'Object'
        ec = self.ext_class(low)
        if ec:                                   # a class of a component the program uses: late bound (through it as
            return ExtObj(f"{ec[0].name.lower()}.{low.rpartition('.')[2]}")   # through an interface: ExtObj)
        if lib in ADDIN_LIBS or (not lib and short in ADDIN_TYPES and ADDIN_LIBS & set(self.typelibs)):
            if new:                              # the objects of the IDE (an add-in): late bound
                self.err("invalid use of New keyword", node)
            return 'Object'
        t = SCRIPTING_TYPES.get(low[10:] if low.startswith('scripting.') else low)
        if t:                                    # the Scripting runtime (scripting.c)
            if new and t not in ('fso', 'dictionary'):
                self.err("invalid use of New keyword", node)
            return 'O:scripting.' + t
        if 'msxml' in self.typelibs and lib in ('', 'msxml', 'msxml2') and short in MSXML_LATE:
            if new:
                self.err("invalid use of New keyword", node)
            return 'Object'
        if 'msxml' in self.typelibs and lib in ('', 'msxml', 'msxml2') and (short in MSXML_DOCS or short in MSXML_NAMES):
            t = MSXML_DOCS.get(short)            # MSXML (runtime/xml.c)
            if t is None:
                if new:
                    self.err("invalid use of New keyword", node)
                return 'Object'
            return 'O:msxml.' + t
        order = getattr(self.typelibs, 'order', ()) or tuple(sorted(self.typelibs))
        ado_first = 'adodb' in self.typelibs and (lib == 'adodb' or (not lib and (
            'dao' not in self.typelibs or order.index('adodb') < order.index('dao'))))
        if ado_first and short in ADO_TYPES:     # ADO (runtime/db/ado.c)
            t = ADO_TYPES[short]
            if new and t not in ADO_NEW:
                self.err("invalid use of New keyword", node)
            return 'O:adodb.' + t
        dao_before = 'dao' in self.typelibs and 'adox' in order and 'dao' in order and \
            order.index('dao') < order.index('adox') and (short in DAO_TYPES or short in DAO_COLLS)
        if 'adox' in self.typelibs and (lib == 'adox' or (not lib and not dao_before)) and short in ADOX_TYPES:
            # ADOX (runtime/db/adox.inc); Index, Indexes of DAO when DAO is listed first
            t = ADOX_TYPES[short]
            if new and t not in ADOX_NEW:
                self.err("invalid use of New keyword", node)
            return 'O:adox.' + t
        if 'jro' in self.typelibs and (lib == 'jro' or (not lib and short in ('replica', 'jetengine', 'ireplica',
                                                                             'ijetengine', 'filters', 'filter'))) and short in JRO_TYPES:
            t = JRO_TYPES[short]               # JRO (runtime/db/jro.inc)
            if new and t not in JRO_NEW:
                self.err("invalid use of New keyword", node)
            return 'O:jro.' + t
        if lib == 'adox' and short in ('properties', 'property') and 'adox' in self.typelibs:   # (ADO's, in ADOX)
            return 'O:adodb.' + ADO_TYPES[short]
        if ({'rds', 'rdsserver'} & self.typelibs) and lib in ('', 'rds', 'rdsserver') and short in RDS_TYPES and \
                (lib or not ('adodb' in self.typelibs and short in ADO_TYPES)):   # RDS (runtime/db/rds.inc)
            return 'O:rds.' + RDS_TYPES[short]
        if 'rdo' in self.typelibs and (not lib or lib == 'rdo') and short in RDO_TYPES:   # RDO (runtime/db/rdo.inc)
            t = RDO_TYPES[short]
            if new and t not in RDO_NEW:
                self.err("invalid use of New keyword", node)
            return 'O:rdo.' + t
        if 'msbind' in self.typelibs and (not lib or lib == 'msbind') and short in ('bindingcollection', 'binding'):
            if new and short != 'bindingcollection':
                self.err("invalid use of New keyword", node)
            return 'O:msbind.' + short
        if 'dao' in self.typelibs and (not lib or lib == 'dao'):   # DAO (runtime/db)
            if 'dao25' in self.typelibs and short in ('dynaset', 'snapshot', 'table'):
                if new:                          # (the DAO 2.5/3.51 Compatibility Library: a Recordset, phase 43)
                    self.err("invalid use of New keyword", node)
                return 'O:dao.recordset'
            if short in DAO_TYPES:
                if new and short not in DAO_NEW:
                    self.err("invalid use of New keyword", node)
                return 'O:dao.' + DAO_TYPES[short]
            if short in DAO_COLLS:
                if new:
                    self.err("invalid use of New keyword", node)
                return 'O:dao.coll'
        t = self.ext_lib_type(low, new, node)
        if t:
            return t
        missing = getattr(self.typelibs, 'missing', ())
        if missing:                              # VB6: a reference marked MISSING: in Project > References
            self.err(f"Can't find project or library (MISSING: {missing[0]}): {name}", node)
        self.err(f"user-defined type not defined: {name}", node)

    def com_events(self, tn, node):
        """WithEvents x As Lib.Class of a type library: (IID of its default source interface, [(DISPID, lower name)])
        for the sink of the runtime (com.c); None if tn is no class of such a library"""
        from .symbols import ext_type
        doc, t = ext_type(tn)
        if t is None or t['kind'] != 'coclass':
            return None
        src = [i for i in t.get('implements', []) if i.get('source')]
        src = [i for i in src if i.get('default')] or src
        if not src:
            self.err(f"object does not source automation events: {t['name']}", node)
            return None
        name = src[0]['name'].split('.')[-1]
        _, it = ext_type(f"{doc['library']}.{name}")
        if it is None or not it.get('guid'):
            self.err(f"object does not source automation events: {t['name']}", node)
            return None
        evs = [(m['memid'], m['name'].lower()) for m in it.get('members', []) if m.get('kind') == 'func'
               and not (0x60000000 <= (m.get('memid') or 0) < 0x60020000)]
        return it['guid'], evs

    COM_LETTER = {2: 'i', 3: 'l', 4: 'f', 5: 'd', 6: 'c', 7: 't', 8: 's', 9: 'o', 13: 'o', 11: 'b', 12: 'v', 17: 'y',
                  16: 'y', 18: 'i', 19: 'l', 22: 'l', 23: 'l'}
    COM_CTYPE = {'i': 'short', 'l': 'int', 'f': 'float', 'd': 'double', 'c': 'long long', 't': 'double',
                 's': 'vb_wchar *', 'o': 'void *', 'b': 'short', 'v': 'vb_VARIANT', 'y': 'unsigned char', 'a': 'void *',
                 'r': 'char'}

    def com_iface(self, name, node):
        """Implements Lib.IFace of a referenced type library: {'name', 'iid', 'dual', 'members'} (the members of the
        interface and of those it derives from, but IUnknown's and IDispatch's), or None"""
        from .symbols import ext_type
        doc, t = ext_type(name)
        shown = t['name'] if t is not None else None     # (the procedures are IReportDriver_Init ...)
        if t is not None and t['kind'] == 'coclass':
            # a class of an ActiveX DLL of VB6 (Implements LbImplTest.IReportDriver, a PublicNotCreatable
            # class): its default interface (_IReportDriver), as VB6 does
            imp = [i for i in t.get('implements', []) if not i.get('source')]
            imp = [i for i in imp if i.get('default')] or imp
            t = None
            if imp:
                doc, t = ext_type(f"{doc['library']}.{imp[0]['name'].split('.')[-1]}")
        if t is None or t['kind'] not in ('interface', 'dispatch') or not t.get('guid'):
            return None
        if t['kind'] == 'dispatch' and 'dual' not in t.get('flags', []):
            self.err(f"bad interface for Implements: {name} (a dispinterface; only dual and vtable interfaces)", node)
            return None
        members, seen, dual = [], set(), t['kind'] == 'dispatch'
        cur, depth = t, 0
        chain = []
        while cur is not None and depth < 16:
            chain.append(cur)
            base = [i['name'] for i in cur.get('implements', [])]
            if not base:
                break
            bn = base[0].split('.')[-1].lower()
            if bn == 'idispatch':
                dual = True
                break
            if bn == 'iunknown':
                break
            _, cur = ext_type(base[0] if '.' in base[0] else f"{doc['library']}.{base[0]}")
            depth += 1
        for it in reversed(chain):
            for m in it.get('members', []):
                # (the members of IUnknown and IDispatch a type library lists again; not a member of the interface
                # whose memid MIDL numbered from 0x60000000: DXCallback of DxVBLib.DirectXEvent. An interface on
                # IUnknown keeps a method of its own named Invoke, memid 0x60010000: czWebview's handlers)
                if m.get('kind') != 'func' or (0x60000000 <= (m.get('memid') or 0) < 0x60020000 and
                                               m['name'].lower() in (self.IUNK_IDISP if dual else self.IUNK_ONLY)):
                    continue
                if 'sig' not in m:
                    self.err(f"bad interface for Implements: {name} (no vtable in its type library)", node)
                    return None
                key = (m['name'].lower(), m.get('invoke'))
                if key not in seen:
                    seen.add(key)
                    members.append(m)
        return {'name': shown or t['name'], 'iid': t['guid'], 'dual': dual, 'members': members, 'lib': doc['library']}

    def com_t_of(self, t, tnode):
        """x As Lib.IFace / Lib.Class of a type library: the name of the type, for early binding, or None"""
        if t != 'Object' or tnode is None or getattr(tnode, 'new', False) and False:
            return None
        if self.ext_class(tnode.name.lower()):   # a class of a component compiled in (its project in the group: wqweto's
            return None                         # RotServerUI references RotServer.dll and has RotServer.vbp), as New
        return tnode.name if self.com_static_iface(tnode.name) is not None else None

    IUNK_IDISP = {'queryinterface', 'addref', 'release', 'gettypeinfocount', 'gettypeinfo', 'getidsofnames', 'invoke'}
    IUNK_ONLY = {'queryinterface', 'addref', 'release'}

    def com_static_iface(self, name, depth=0):
        """{'name', 'iid', 'lib', 'members'} of an interface (or dual interface; a coclass: its default interface) of a
        referenced type library, its members and those of the interfaces it derives from; None otherwise"""
        if not name or depth > 8:
            return None
        cache = self.__dict__.setdefault('_com_ifaces', {})
        key = name.lower()
        if key in cache:
            return cache[key]
        from .symbols import ext_type
        doc, t = ext_type(name)
        res = None
        if t is not None and t['kind'] == 'coclass':
            imp = [i for i in t.get('implements', []) if i.get('default') and not i.get('source')] or \
                  [i for i in t.get('implements', []) if not i.get('source')]
            if imp:
                n = imp[0]['name']
                res = self.com_static_iface(n if '.' in n else f"{doc['library']}.{n}", depth + 1)
        elif t is not None and t.get('guid') and (t['kind'] == 'interface' or (
                t['kind'] == 'dispatch' and 'dual' in t.get('flags', []))):
            members, chain, cur = [], [], t
            on_disp = t['kind'] == 'dispatch'
            while cur is not None and len(chain) < 16:
                chain.append(cur)
                base = [i['name'] for i in cur.get('implements', [])]
                if not base or base[0].split('.')[-1].lower() in ('idispatch', 'iunknown'):
                    on_disp = on_disp or bool(base) and base[0].split('.')[-1].lower() == 'idispatch'
                    break
                _, cur = ext_type(base[0] if '.' in base[0] else f"{doc['library']}.{base[0]}")
            skip = self.IUNK_IDISP if on_disp else self.IUNK_ONLY
            for it in reversed(chain):
                # (the members of IUnknown and IDispatch a dual interface lists; an interface derived from IUnknown
                # numbers its own from 0x60010000 too: IClassFactory.CreateInstance, issue #2 - and keeps a method of
                # its own named Invoke: czWebview's handlers)
                members += [m for m in it.get('members', []) if m.get('kind') == 'func' and 'sig' in m
                            and not (0x60000000 <= (m.get('memid') or 0) < 0x60020000
                                     and m['name'].lower() in skip
                                     and it['name'].lower() not in ('iunknown', 'idispatch'))]
            res = {'name': t['name'], 'iid': t['guid'], 'lib': doc['library'], 'members': members}
        cache[key] = res
        return res

    def com_ret_iface(self, iface, mem):
        """the interface of the object a member gives ([out, retval] IFoo **), or None"""
        raw = None
        for p in mem['sig']['params']:
            if len(p) > 3 and p[3] & 8:
                raw = p
        if raw is None or raw[0] != 29 or not raw[2]:
            return None
        return self.com_static_iface(raw[2] if '.' in raw[2] else f"{iface['lib']}.{raw[2]}")

    def com_member(self, iface, low, kind):
        """the member of an interface a call of kind uses (Get / a function, Let, Set), or None"""
        want = {'VBM_GET': ('get', 'func'), 'VBM_METHOD': ('func', 'get'), 'VBM_LET': ('let',),
                'VBM_SET': ('set', 'let')}[kind]
        for w in want:
            for m in iface['members']:
                if m['name'].lower() == low and m.get('invoke', 'func') == w and m['sig']['ret'][0] == 25:
                    return m
        return None

    def com_call_fn(self, iface, mem, node):
        """a C function calling vb_com_call with the descriptor of the member (vb_comcall), or None when a parameter
        is of a type early binding does not take (the call is then late bound)"""
        from .symbols import ext_type
        sig = mem['sig']
        # a ByRef Long that is the first of an array (Direct3DDevice8.CreatePixelShader(tokens(0))): VB6 passes the
        # address of the element, so the call goes as a Declare does (com_vt_decl), not through a VARIANT copy
        if (iface.get('lib', '').lower(), iface.get('name', '').lower(), mem['name'].lower()) in VT_ARRAY_MEMBERS:
            return None
        kinds, ret, iids, riid = '', '0', [], '0'
        for raw in sig['params']:
            flags = raw[3] if len(raw) > 3 else 1
            if flags & 4:
                return None
            try:
                k = self.com_kind_quiet(raw, iface['lib'])
            except ValueError:
                return None
            iid = '0'
            if k.lower() == 'o' and raw[0] == 29 and raw[2]:
                _, rt = ext_type(raw[2] if '.' in raw[2] else f"{iface['lib']}.{raw[2]}")
                if rt is not None and rt.get('guid') and rt['kind'] in ('interface', 'dispatch'):
                    iid = f'"{rt["guid"]}"'
                elif rt is None:                  # ADODB.Connection (a library LinBASIC has itself): MDAC's
                    from .reflibs import known_iid  # _Connection - our own object has it not: error 13, as VB6,
                    g = known_iid(raw[2] if '.' in raw[2] else f"{iface['lib']}.{raw[2]}")   # not a crash
                    if g:
                        iid = f'"{g}"'
            if flags & 8:
                ret, riid = f"'{k.lower()}'", iid
                continue
            kinds += k
            iids.append(iid)
        if mem.get('optcount') == -1:           # [vararg] (a ParamArray of VB6: IReportDriver.Render, c_impl):
            if not kinds or kinds[-1] != 'A':     # the arguments from the last one on, gathered by com.c
                return None
            kinds = kinds[:-1] + 'P'
        n = self.__dict__.setdefault('_ncc', [0])
        n[0] += 1
        i = n[0]
        self.protos.append(f"static const char *const CCI_{i}[] = {{ {', '.join(iids + [riid])} }};")
        self.protos.append(f'static const vb_comcall CC_{i} = {{ "{iface["iid"]}", "{c_utf8(mem["name"].lower())}", '
                           f'{sig["slot"]}, "{kinds}", {ret}, CCI_{i} }};')
        self.protos.append(f"static vbvar CCF_{i}(vbobj o, const char *nm, vb_i32 k, vb_i32 c, vbvar *v) "
                           f"{{ (void)nm; return vb_com_call(o, &CC_{i}, k, c, v); }}")
        # the optional parameters a call leaves out: their [defaultvalue] (IDWriteFactory.GetSystemFontCollection
        # fontCollection of The trick's dwvb.tlb, its checkForUpdates = 0: vb_com_call takes them all, error 450)
        defs = []
        for pr in mem.get('params', []):
            fl = pr.get('flags') or []
            if 'retval' in fl:
                continue
            d = pr.get('default')
            if isinstance(d, bool):
                defs.append(f"vb_v_bool({-1 if d else 0})")
            elif isinstance(d, int) and -0x80000000 <= d <= 0xFFFFFFFF:
                defs.append(f"vb_v_l((vb_i32){d})")
            elif isinstance(d, float):
                defs.append(f"vb_v_d({d!r})")
            elif isinstance(d, str) and 'hasdefault' in fl:
                # a String / Variant [defaultvalue] (Innovasys InnovaDemo1 MenuItems.Add Key = "", Before = "": VB6
                # passes "", the .ocx raised error 5 for the missing ones - VB-TESTS/DEV-INNOVA, 16/12/2026)
                defs.append(f"vb_v_s({self.strlit(d)})")
            elif 'optional' in fl or 'hasdefault' in fl:
                defs.append('vb_v_missing()')
            else:
                defs.append(None)
        self.__dict__.setdefault('_ccdefs', {})[f"CCF_{i}"] = defs
        return f"CCF_{i}"

    def com_vt_decl(self, iface, mem):
        """a member of a vtable or dual interface whose parameters early binding through VARIANTs does not take (void *,
        a record, LPSTR ...): VB6 calls its slot with the parameters as a Declare passes them. The Declare (Lib "*vtbl",
        Alias "<slot>") a call gives its arguments to, the interface pointer first (vb_com_vtthis): a Sym of kind proc
        with .vtbl, .hresult, .retval (the type of an [out, retval], a pointer the call passes last) and .bad (what this
        cannot pass yet: the call is error 458 when it runs, as VB6 makes the program all the same). Issue #2:
        IClassFactory.CreateInstance of Win32API.tlb, the records of the members of BaseEx.tlb"""
        from .symbols import ext_type
        from . import tlbdecl
        cache = self.__dict__.setdefault('_vtdecls', {})
        key = (iface['iid'], mem['name'].lower())
        if key in cache:
            return cache[key]
        cache[key] = None
        doc, _ = ext_type(f"{iface['lib']}.{iface['name']}")
        if doc is None or 'slot' not in mem.get('sig', {}):
            return None
        lb = tlbdecl._Lib(doc)
        params, retval, bad, used = [], None, None, set()
        # a void ** VB6 refuses when it compiles the call (VB6 oracle DEV-15/c_vtblerr: void * is As Any, a record with a
        # C array and the names of IDispatch are taken)
        restricted = any(raw[0] == 24 and raw[1] >= 2 for raw in mem['sig']['params'])

        def qual(t):
            return t if '.' in t else f"{doc['library']}.{t}"

        for i, pr in enumerate(mem.get('params', [])):
            fl = pr.get('flags') or []
            ty, byref = pr.get('type'), bool(pr.get('byref'))
            if 'lcid' in fl:
                return None
            if 'retval' in fl:
                v = lb.vb(ty) if isinstance(ty, str) else None
                ukey = self.udt_names.get(('', v[0].lower())) if v and lb.kind_of(ty) == 'record' else None
                if ukey is not None:
                    retval = 'U:' + ukey        # a record: the method fills one the call gives
                elif v is None or v[0].endswith('()') or v[0] == 'Variant' or lb.kind_of(ty) == 'record':
                    bad = bad or f"an [out, retval] {ty}"
                    retval = 'Variant'
                else:
                    retval = v[0]
                continue
            name = tlbdecl._ident(pr.get('name') or f"p{i + 1}", used)
            used.add(name.lower())
            ps = Sym('param', name, t='Long', byval=not byref, optional='optional' in fl, default=None, array=False,
                     paramarray=False, ext=None, wide=False)
            params.append(ps)
            dflt = pr.get('default')                 # [defaultvalue] of an optional one the call leaves out
            if isinstance(dflt, bool):               # (DrawBitmap opacity 1.0, DrawLine strokeWidth 1.0 of D2DVB)
                ps.default = (-1 if dflt else 0, 'Boolean')
            elif isinstance(dflt, int) and not isinstance(dflt, bool):
                ps.default = (dflt, 'Long')
            elif isinstance(dflt, float):
                ps.default = (dflt, 'Double')
            if not isinstance(ty, str):
                bad = bad or f"the parameter {name}"
                continue
            low = ty.lower()
            if low == 'void':
                # void *: As Any; a VOID by value: ByVal As Any, as VB6 shows it (ID2D1RenderTarget.EndDraw of D2DVB.tlb:
                # EndDraw ByVal 0&, ByVal 0&; ID2D1Factory.CreateWicBitmapRenderTarget(cBitmap, ...) of The trick's
                # SaveImage: the interface pointer of cBitmap - the address of the variable was a crash in d2d1)
                ps.t, ps.byval = 'Any', not byref
                continue
            v = lb.vb(ty)
            if v is not None and v[0].endswith('()') and doc['library'].lower() in ('dxvblib', 'dxvbliba'):
                # an array of DxVBLib (the runtime's own, Phase 20: DrawIndexedPrimitive's indices() beside a
                # vertices As Any): its slot takes the vbvar of the array (rm_varr)
                ps.t, ps.byval, ps.rawvar = 'Variant', False, True
                continue
            if v is not None and v[0] == 'Variant' and byref:
                # VARIANT * / PROPVARIANT *: the Variant as a Declare passes it ByRef (its 16 bytes, read back:
                # IShellItem2.GetProperty / IPropertyStore.GetValue of fafalone's ucPrinterComboEx; error 458 before)
                ps.t, ps.byval = 'Variant', False
                continue
            if v is None or v[0].endswith('()') or v[0] == 'Variant':
                bad = bad or f"the parameter {name} As {ty}"
                continue
            vt, wide = v
            k = lb.kind_of(ty)
            if k == 'record':
                ukey = self.udt_names.get(('', vt.lower()))
                if ukey is None or not byref:
                    bad = bad or f"the parameter {name} As {ty}"
                    continue
                ps.t = 'U:' + ukey
            elif vt == 'String':
                ps.t = 'String'
                if low == 'lpwstr':
                    ps.wide = True
                elif low != 'lpstr':
                    ps.bstr = True              # a BSTR, Unicode, as COM has it (not the ANSI of a Declare)
            elif vt == 'Object':
                ps.t = 'Object'
                _, it = ext_type(qual(ty)) if low not in ('iunknown', 'idispatch', 'object') else (None, None)
                ps.iid = (it or {}).get('guid') or ''
                # the pointer levels of the signature: IFoo * (an interface of the library: 1, IUnknown: 0) is the
                # object, IFoo ** what the method leaves in the variable (VBD_OREF)
                sigp = mem['sig']['params']
                raw = sigp[i] if i < len(sigp) else None
                levels = raw[1] if raw else (1 if byref else 0)
                ps.byval = levels - (1 if raw and raw[0] == 29 else 0) <= 0
            else:
                ps.t = vt
        n = self.__dict__.setdefault('_nvt', [0])
        n[0] += 1
        ret = mem['sig']['ret'][0]
        rty = mem.get('returns')
        if not params and retval is None and isinstance(rty, str) and lb.kind_of(rty) == 'record':
            # a record by value (ID2D1RenderTarget.GetSize of D2DVB.tlb: D2D1_SIZE_F): a method of C++ / COM gives it
            # through a pointer after the interface pointer (x86 and x64 alike), as a lone [out, retval]
            v = lb.vb(rty)
            ukey = self.udt_names.get(('', v[0].lower())) if v else None
            if ukey is not None:
                retval, ret = 'U:' + ukey, 24
        rt = None if ret in (24, 0) else 'Long' if ret == 25 else (lb.vb(mem.get('returns')) or ('Long',))[0]
        if rt not in (None, 'Long', 'Integer', 'Byte', 'Boolean', 'Single', 'Double', 'Currency', 'Date'):
            bad = bad or f"the result {mem.get('returns')}"
            rt = 'Long'
        sym = Sym('proc', mem['name'], pkind='function' if rt else 'sub', rt=rt, params=params, node=None,
                  module='', cname=f"DV_{n[0]}", cls=None, public=True)
        sym.dll = sym.vtbl = True
        sym.hresult = ret == 25                 # an HRESULT VB6 checks: an error when it failed
        sym.retval, sym.bad, sym.restricted = retval, bad, restricted
        self.protos.append(f'static vb_declare DV_{n[0]} = {{ "*vtbl", "{mem["sig"]["slot"]}", 0, 0, 0 }};')
        cache[key] = sym
        return sym

    def com_call_fn_quiet(self, iface, mem):
        """whether early binding through VARIANTs takes every parameter of a member (com_call_fn would make it)"""
        if (iface.get('lib', '').lower(), iface.get('name', '').lower(), mem['name'].lower()) in VT_ARRAY_MEMBERS:
            return False
        for raw in mem['sig']['params']:
            if (raw[3] if len(raw) > 3 else 1) & 4:
                return False
            try:
                self.com_kind_quiet(raw, iface['lib'])
            except ValueError:
                return False
        return mem['sig']['ret'][0] == 25

    def com_kind_quiet(self, raw, lib):
        """com_kind without errors: ValueError for a type early binding does not take"""
        errs = []
        saved = self.err
        self.err = lambda msg, node=None: errs.append(msg)
        try:
            k = self.com_kind(raw, lib, None)
        finally:
            self.err = saved
        if errs:
            raise ValueError(errs[0])
        if k.lower() == 'r':                    # a record: a call passes it as a Declare does (com_vt_decl)
            raise ValueError('a record')
        return k

    def com_kind(self, raw, lib, node):
        """the letter of a parameter of a vtable function (upper case: by reference) from [vt, pointer levels, ref]"""
        from .symbols import ext_type
        vt, pl, ref = raw[0], raw[1], raw[2]
        letter = None
        if vt == 29 and ref and ':{' in ref:
            # a type another library imports from a file, by its GUID: RC6's DrawText(..., Alignment As
            # AlignmentConstants) is 'msvbvm60.dll\3:{AD4EF4DE-...}' - VBRUN.AlignmentConstants of data/vb6
            from .reflibs import known_guids, known_kind
            g = ref[ref.index(':{') + 1:].upper()
            ref = known_guids()[0].get(g, ref)
            if known_kind(g) == 'enum':
                letter = 'l'                      # (an enum of VBRUN / VBA: a Long; ByRef: its address)
        elif vt == 29 and ref and '.' in ref and ext_type(ref)[1] is None:
            from .reflibs import known_kind
            if known_kind(ref) == 'enum':         # (already 'VBRUN.AlignmentConstants': a library of data/vb6
                letter = 'l'                      # the project does not reference)
        if vt == 29 and ref:
            _, t = (None, None) if letter else ext_type(ref if '.' in ref else f"{lib}.{ref}")
            depth = 0
            while t is not None and t['kind'] == 'alias' and depth < 8:
                a = (t.get('alias') or '')
                vb = {'Integer': 'i', 'Long': 'l', 'Single': 'f', 'Double': 'd', 'Currency': 'c', 'Date': 't',
                      'String': 's', 'Boolean': 'b', 'Variant': 'v', 'Byte': 'y', 'Object': 'o', 'ULong': 'l',
                      'UShort': 'i', 'LongPtr': 'l'}.get(a)
                if vb:
                    letter = vb
                    t = None
                    break
                _, t = ext_type(a if '.' in a else f"{lib}.{a}")
                depth += 1
            if t is None and not letter:
                # a class of a library LinBASIC has itself (ADODB, ADOX, DAO, RDO ...: data/vb6/typelibs, no type
                # library of the program): ADODB.Connection of IReportDriver.Init (c_impl) - an object all the same
                from .reflibs import known_kind
                if known_kind(ref if '.' in ref else f"{lib}.{ref}") in ('interface', 'dispatch', 'coclass'):
                    letter, pl = 'o', pl - 1
            if t is not None and t['kind'] in ('interface', 'dispatch', 'coclass'):
                letter, pl = 'o', pl - 1          # IFoo *: an object passed by value
            elif t is not None and t['kind'] == 'enum':
                letter = 'l'
            elif t is not None and t['kind'] == 'record' and pl == 1:
                letter = 'r'                      # a record by reference (DPNMSG_RECEIVE of DirectPlay8Event): the
                #                                   callbacks of the runtime give it as a Variant holding the record
        elif vt & 0x2000:
            letter, pl = 'a', pl                  # SAFEARRAY(x): a SAFEARRAY * by value, ** by reference
        else:
            letter = self.COM_LETTER.get(vt)
        if letter is None or pl not in (0, 1):
            self.err(f"a parameter type of the type library is not supported yet in Implements: {raw}", node)
            return 'l'
        return letter.upper() if pl == 1 else letter

    def own_vtable(self, cm, k, th, out, tag='own', impl=None):
        """the COM server (Phase 21, comsrv.py): the vtable of the class's own dual interface _Class, a function for
        each member in the order of the type library, calling vb_comvt_call with the procedure (or variable) behind it;
        impl: the ClassInfo of a class that Implements cm's class (the vtable of _IFace on it)"""
        slots, funcs = [], []
        for idx, s in enumerate(cm.slots):
            cdecl, uds, ai = [], [], 0
            for kl in s.kinds:
                ct = self.COM_CTYPE['a' if kl.lower() == 'p' else kl.lower()]
                cdecl.append(f"{ct} {'*' if kl.isupper() else ''}a{ai}")
                ai += 1
            ud_keys = list(s.udts)
            for kl in s.kinds:
                uds.append(f"&UD_{ud_keys.pop(0)}" if kl.lower() == 'r' and ud_keys else '0')
            if s.ret:
                cdecl.append(f"{self.COM_CTYPE[s.ret]} *a{ai}")
                uds.append(f"&UD_{ud_keys.pop(0)}" if s.ret == 'r' and ud_keys else '0')
                ai += 1
            fname = f"CVF_{k}_{tag}_{idx}"
            addrs = ', '.join(f"&a{i}" for i in range(ai))
            funcs.append(f"static vb_i32 VB_STDCALL {fname}({', '.join(['void *t'] + cdecl)}) "
                         f"{{ void *a[] = {{ {addrs + ', ' if addrs else ''}0 }}; return vb_comvt_call(t, {idx}, a); }}")
            udn = '0'
            if any(u != '0' for u in uds):
                udn = f"UDS_{k}_{tag}_{idx}"
                funcs.append(f"static const void *const {udn}[] = {{ {', '.join(uds)} }};")
            kd = {'func': 'VBM_METHOD', 'get': 'VBM_GET', 'let': 'VBM_LET', 'set': 'VBM_SET'}[s.invkind]
            if impl is not None:                # Implements IFace of the project: the class's IFace_Member
                low = f"{cm.name.lower()}_{s.name.lower()}"
                ip = impl.members.get(low)
                if ip is not None and ip.kind == 'prop':
                    ip = getattr(ip, s.invkind if s.invkind in ('get', 'let', 'set') else 'get', None)
                fn = th.proc(ip) if ip is not None and ip.kind == 'proc' else 'vb_com_notimpl'
            elif s.target[0] == 'field':
                fn = th.field(s.target[1], s.target[2])
            else:
                fn = th.proc(s.target[1])
            ret = f"'{s.ret}'" if s.ret else '0'
            # an object typed with a public class of the server: given as that class's interface (vtable phase:
            # Public G As J1 of VtB B05 - VB6's client calls _J1's vtable on it)
            oiid = ''
            if s.ret == 'o':
                ot = getattr(s.target[1], 't', None) if s.target[0] == 'field' else getattr(s.target[1], 'rt', None)
                ocm = self.com_model.by_key.get(ot[2:].lower()) if isinstance(ot, str) and ot.startswith('O:') and \
                    getattr(self, 'com_model', None) else None
                if ocm is not None and ocm.iid:
                    oiid = f', "{ocm.iid}"'
            slots.append(f'{{ "{c_utf8(s.name.lower())}", {kd}, {fn}, {s.memid}, "{s.kinds}", {ret}, {udn}{oiid} }}')
        base = ['(void *)vb_comvt_qi', '(void *)vb_comvt_addref', '(void *)vb_comvt_release', '(void *)vb_comvt_tic',
                '(void *)vb_comvt_ti', '(void *)vb_comvt_ids', '(void *)vb_comvt_invoke']
        places = [s.vtindex if getattr(s, 'vtindex', None) is not None else i for i, s in enumerate(cm.slots)]
        rest = ['(void *)vb_comvt_pad'] * (max(places) + 1 if places else 0)   # (the places VB6 leaves: Implements)
        for i, pl in enumerate(places):
            rest[pl] = f"(void *)CVF_{k}_{tag}_{i}"
        tbl = base + rest
        out.extend(funcs)
        out.append(f"static const vb_comslot CS_{k}_{tag}[] = {{ {', '.join(slots) or '{ 0, 0, 0, 0, 0, 0, 0 }'} }};")
        out.append(f"static void *const CVT_{k}_{tag}[] = {{ {', '.join(tbl)} }};")
        out.append(f'static const vb_comvt CV_{k}_{tag} = {{ "{cm.iid}", 1, {len(cm.slots)}, CS_{k}_{tag}, CVT_{k}_{tag} }};')
        names = [f"&CV_{k}_{tag}"]
        for j, old in enumerate(getattr(cm, 'old_iids', []) or []):   # Binary Compatibility: the earlier IIDs, the same
            out.append(f'static const vb_comvt CV_{k}_{tag}_o{j} = {{ "{old}", 1, {len(cm.slots)}, CS_{k}_{tag}, '
                       f'CVT_{k}_{tag} }};')          # vtable (its old members first)
            names.append(f"&CV_{k}_{tag}_o{j}")
        return names

    def com_vtables(self, ci, k, th, out, own=()):
        """the vtables of Implements Lib.IFace (vb_comvt): a function for each member with the signature of the type
        library, calling vb_comvt_call; the slots name the thunks of the procedures that implement the members.
        own: the vtables of the COM server's own interfaces (own_vtable), first"""
        names = list(own)
        for j, (iface, node) in enumerate(ci.com_impls):
            slots, funcs, vt = [], [], {}
            for m in iface['members']:          # what VB6 refuses of the interface itself (oracle DEV-15/c_implnh)
                if m['sig']['ret'][0] != 25:
                    self.err("Bad interface for Implements: method does not return HRESULT", node)
                for raw in m['sig']['params']:
                    fl = raw[3] if len(raw) > 3 else 1
                    if fl & 4 or (fl & 2 and not fl & 1 and not fl & 8):
                        self.err("Bad interface for Implements: method has out-only or LCID parameter", node)
            for m in iface['members']:
                inv = m.get('invoke', 'func')
                pk = {'func': ('sub', 'function'), 'get': ('property get',), 'let': ('property let',),
                      'set': ('property set',)}[inv]
                pname = f"{iface['name']}_{m['name']}".lower()
                p = ci.members.get(pname)
                if p is not None and p.kind == 'prop':
                    p = getattr(p, inv if inv in ('get', 'let', 'set') else 'get', None)
                if p is None or p.kind != 'proc' or p.pkind not in pk:
                    self.err(f"object module needs to implement '{m['name']}' for interface '{iface['name']}'", node)
                    continue
                sig = m['sig']
                kinds, ret, cdecl, uds, ret_ud = '', '0', [], [], '0'
                for i, raw in enumerate(sig['params']):
                    flags = raw[3] if len(raw) > 3 else 1
                    kl = self.com_kind(raw, iface['lib'], node)
                    if (kl.lower() == 'a' and not flags & 8 and p.params and getattr(p.params[-1], 'paramarray', False)
                            and all((r[3] if len(r) > 3 else 1) & 8 for r in sig['params'][i + 1:])):
                        kl = 'P'                  # [vararg] SAFEARRAY(VARIANT) * of the interface for a ParamArray
                        #                           (IReportDriver.Render, c_impl): its elements, the arguments
                    ud = '0'
                    if kl.lower() == 'r':         # a record: its vb_udt (com.c vb_comvt_call converts it)
                        ref = str(raw[2] or '').split('.')[-1].lower()
                        uk = self.udt_names.get(('', ref))
                        ud = f"&UD_{uk}" if uk is not None else '0'
                    if flags & 8:
                        ret_ud = ud               # (an [out, retval] record: GetCurrentTransform's DWRITE_MATRIX)
                    else:
                        uds.append(ud)
                    if flags & 8:                 # [out, retval]: the value of the Function / Property Get
                        ret = f"'{kl.lower()}'"
                        cdecl.append(f"{self.COM_CTYPE[kl.lower()]} *a{i}")
                        continue
                    kinds += kl
                    ct = self.COM_CTYPE['a' if kl.lower() == 'p' else kl.lower()]
                    cdecl.append(f"{ct} {'*' if kl.isupper() else ''}a{i}")
                idx = len(slots)
                fname = f"CVF_{k}_{j}_{idx}"
                addrs = ', '.join(f"&a{i}" for i in range(len(sig['params'])))
                funcs.append(f"static vb_i32 VB_STDCALL {fname}({', '.join(['void *t'] + cdecl)}) "
                             f"{{ void *a[] = {{ {addrs + ', ' if addrs else ''}0 }}; return vb_comvt_call(t, {idx}, a); }}")
                kd = {'func': 'VBM_METHOD', 'get': 'VBM_GET', 'let': 'VBM_LET', 'set': 'VBM_SET'}[inv]
                udn = '0'
                if ret_ud != '0':
                    uds.append(ret_ud)            # (after the parameters: index argc)
                if any(u != '0' for u in uds):
                    udn = f"UDS_{k}_{j}_{idx}"
                    funcs.append(f"static const void *const {udn}[] = {{ {', '.join(uds)} }};")
                slots.append(f'{{ "{c_utf8(m["name"].lower())}", {kd}, {th.proc(p)}, {m["memid"]}, "{kinds}", {ret}, {udn} }}')
                vt[sig['slot']] = fname
            base = ['(void *)vb_comvt_qi', '(void *)vb_comvt_addref', '(void *)vb_comvt_release']
            if iface['dual']:
                base += ['(void *)vb_comvt_tic', '(void *)vb_comvt_ti', '(void *)vb_comvt_ids', '(void *)vb_comvt_invoke']
            top = max(list(vt) + [len(base) - 1])
            tbl = [base[i] if i < len(base) else (f"(void *){vt[i]}" if i in vt else '0') for i in range(top + 1)]
            out.extend(funcs)
            out.append(f"static const vb_comslot CS_{k}_{j}[] = {{ {', '.join(slots) or '{ 0, 0, 0, 0, 0, 0 }'} }};")
            out.append(f"static void *const CVT_{k}_{j}[] = {{ {', '.join(tbl)} }};")
            out.append(f'static const vb_comvt CV_{k}_{j} = {{ "{iface["iid"]}", {1 if iface["dual"] else 0}, '
                       f'{len(slots)}, CS_{k}_{j}, CVT_{k}_{j} }};')
            names.append(f"&CV_{k}_{j}")
        out.append(f"static const vb_comvt *const CVL_{k}[] = {{ {', '.join(names)}, 0 }};")
        return f"CVL_{k}"

    def com_events_end(self, f, key, out):
        """the end of the table of handlers of a WithEvents variable; for a class of COM it carries the source interface
        (vb_comev): the runtime connects to it when the variable is Set"""
        ce = getattr(f, 'wev_com', None)
        if not ce:
            return '{ 0, 0, 0 }'
        iid, evs = ce
        n = len(evs)
        ids = ', '.join(str(i) for i, _ in evs) or '0'
        names = ', '.join(f'"{c_utf8(nm)}"' for _, nm in evs) or '0'
        out.append(f"static const vb_i32 CEI_{key}[] = {{ {ids} }};")
        out.append(f"static const char *const CEN_{key}[] = {{ {names} }};")
        out.append(f'static const vb_comev CE_{key} = {{ "{iid}", {n}, CEI_{key}, CEN_{key} }};')
        return f"{{ 0, VBM_COMEV, (vb_thunk)(void *)&CE_{key} }}"

    VB_NAMES = {'Integer', 'Long', 'Single', 'Double', 'Currency', 'Date', 'String', 'Boolean', 'Variant', 'Byte',
                'Object'}
    VT_NAMES = {'ULong': 'Long', 'UShort': 'Integer', 'SByte': 'Byte', 'LongPtr': 'Long', 'ULongPtr': 'Long',
                'SCODE': 'Long', 'IUnknown': 'Object', 'LPSTR': 'String', 'LPWSTR': 'String', 'Decimal': 'Variant',
                'LongLong': 'Currency', 'ULongLong': 'Currency'}

    def ext_lib_type(self, low, new, node, depth=0):
        """As Lib.Type of another type library the project references (Phase 15.1): an Enum is a Long, an alias
        the type it names, an interface or a class an object (late bound until 15.3)"""
        from .symbols import ext_type
        doc, t = ext_type(low)
        if t is None or depth > 8:
            return None
        kind = t['kind']
        if kind in ('enum', 'alias', 'record', 'union') and new:
            self.err("invalid use of New keyword", node)
        if kind == 'enum':
            return 'Long'
        if kind == 'alias':
            a = (t.get('alias') or '').replace('()', '')
            if a in self.VB_NAMES:
                return a
            if a in self.VT_NAMES:
                return self.VT_NAMES[a]
            r = self.ext_lib_type(a.lower() if '.' in a else f"{doc['library'].lower()}.{a.lower()}", False, node,
                                  depth + 1)
            return r or 'Variant'
        if kind in ('record', 'union'):
            key = self.udt_names.get(('', t['name'].lower()))   # As Lib.RECT: its Type (tlbdecl.py)
            if key is not None:
                return 'U:' + key
            self.err(f"a Type of the type library {doc['library']} is not supported yet: {t['name']}", node)
        if kind == 'module':
            self.err(f"user-defined type not defined: {t['name']}", node)
        if new and kind != 'coclass':
            self.err("invalid use of New keyword", node)
        return 'Object'

    def ext_of(self, t, tnode):
        """As Lib.Class (a class of a component, late bound in C): its ClassInfo, for the members VB6
        checks when it compiles (early binding)"""
        if t != 'Object' or tnode is None:
            return None
        e = self.ext_class(tnode.name.lower())
        return e[1] if e else None

    def autonew_of(self, t, tnode):
        """the class of Dim x As New C: a type, 'P:proj.class' for a class of a component, 'C:{CLSID}|Name' for a class
        of a type library (COM)"""
        ext = self.ext_class(tnode.name.lower()) if t == 'Object' and tnode is not None else None
        if ext:
            return f"P:{ext[0].name}.{ext[1].name}"
        co = self.com_coclass(tnode.name, tnode) if t == 'Object' and tnode is not None else None
        return f"C:{co[0]}|{co[1]}" if co else t

    def com_coclass(self, name, node):
        """New Lib.Class of a referenced type library: (CLSID, its name), or None; VB6's error when it cannot be made"""
        from .symbols import ext_type
        doc, t = ext_type(name)
        if t is None or t['kind'] != 'coclass' or not t.get('guid'):
            return None
        if 'cancreate' not in t.get('flags', []):
            self.err("invalid use of New keyword", node)
        return t['guid'], t['name']

    def ext_class(self, low):
        """'proj.class' or 'class' of a component the program uses -> (CompInfo, ClassInfo), or None"""
        proj, _, cls = low.rpartition('.')
        for ci in self.components:
            if proj and proj != ci.name.lower():
                continue
            if cls in ci.classes and (proj or cls not in self.classes):
                return ci, ci.classes[cls]
        return None

    def type_of_decl(self, mod, name, suffix, tnode, node, allow_any=False):
        if tnode is not None:
            if suffix:
                self.err("a variable with a type suffix cannot also have As <type>", node)
            if tnode.name == 'Any':
                if not allow_any:
                    self.err("As Any is only valid in a Declare statement", node)
                return 'Any'
            return self.resolve_type(mod, tnode.name, node, tnode.new)
        if suffix:
            from .lexer import SUFFIX_TYPE
            return SUFFIX_TYPE[suffix]
        return self.deftype(mod, name)

    def fixlen_of(self, mod, tnode, node, local=None):
        """n of 'As String * n', or None"""
        if tnode is None or getattr(tnode, 'fixlen', None) is None:
            return None
        v, t = self.eval_const(tnode.fixlen, mod, local)
        n = int(self.coerce_const(v, t, 'Long', node))
        if not 1 <= n <= 65526:
            self.err("invalid length for a fixed-length string", node)
        return n

    def udt_len(self, t):
        """Len() of a Type: the bytes Put writes for it (variable-length strings count 4)"""
        total = 0
        for f in self.udts[t[2:]].fields:
            if f.dims is not None and not f.fixed_dims:
                total += 4
                continue
            n = 1
            for lo, hi in (f.fixed_dims or []):
                n *= hi - lo + 1
            if f.fixlen:
                one = f.fixlen
            elif is_udt(f.t):
                one = self.udt_len(f.t)
            else:
                one = {'Integer': 2, 'Boolean': 2, 'Long': 4, 'Single': 4, 'Double': 8, 'Currency': 8, 'Date': 8,
                       'Byte': 1, 'String': 4, 'Variant': 16, 'LongLong': 8}.get(f.t, 4)
            total += one * n
        return total

    def udt_lenb(self, t, align=False):
        """LenB() of a Type: its size in the memory of VB6 - fixed strings in Unicode, fields at multiples
        of their size up to 4, the whole a multiple of its largest alignment"""
        off, al = 0, 1
        for f in self.udts[t[2:]].fields:
            n = 1
            for lo, hi in (f.fixed_dims or []):
                n *= hi - lo + 1
            if f.dims is not None and not f.fixed_dims:
                one, a = 4, 4                   # a dynamic array: a pointer to its SAFEARRAY
            elif f.fixlen:
                one, a = f.fixlen * 2, 2
            elif is_udt(f.t):
                one, a = self.udt_lenb(f.t, True)
            else:
                one = {'Integer': 2, 'Boolean': 2, 'Long': 4, 'Single': 4, 'Double': 8, 'Currency': 8, 'Date': 8,
                       'Byte': 1, 'String': 4, 'Variant': 16, 'LongLong': 8}.get(f.t, 4)
                a = min(one, 4)
            al = max(al, a)
            off = (off + a - 1) // a * a + one * n
        size = (off + al - 1) // al * al
        return (size, al) if align else size

    @staticmethod
    def vbk(t, fix=None):
        """runtime VBK_ kind of a type (Get/Put)"""
        if fix:
            return 'VBK_FSTR'
        if is_udt(t):
            return 'VBK_UDT'
        if is_obj(t):
            return 'VBK_OBJ'
        return {'Integer': 'VBK_I2', 'Long': 'VBK_I4', 'Single': 'VBK_R4', 'Double': 'VBK_R8', 'Currency': 'VBK_CY',
                'Date': 'VBK_DATE', 'Boolean': 'VBK_BOOL', 'Byte': 'VBK_U8', 'String': 'VBK_STR',
                'Variant': 'VBK_VAR', 'LongLong': 'VBK_I8'}[t]

    # ---------------------------------------------------------------- literals
    def non_scripting_consts(self):
        """the constants of the libraries other than Scripting (a name both have stays)"""
        from .symbols import lib_const_names
        out = set()
        for lib in ('VBA', 'VBRUN', 'stdole', 'MSComDlg'):
            out |= lib_const_names(lib)
        return out

    def app_object(self):
        """App as a value: the object of the runtime, told what the .vbp says when the program starts"""
        if not getattr(self, '_app_obj', False):
            self._app_obj = True
            info = dict(self.app)
            if info.get('title') is None and self.project_name:
                info['title'] = self.project_name
            for k in ('title', 'helpfile', 'major', 'minor', 'revision', 'comments', 'companyname', 'filedescription',
                      'legalcopyright', 'legaltrademarks', 'productname'):
                v = info.get(k)
                if v is not None:
                    self.inits.append(f'vb_app_info("{k}", {self.strlit(str(v))});')
        return 'vb_app_obj()'

    def strlit(self, s):
        if 'shell.explorer' in s.lower() or 'internetexplorer.application' in s.lower():
            self.uses_web = True                 # Controls.Add("Shell.Explorer.2"), CreateObject: the WebBrowser (Phase 34)
        if s not in self.strings:
            self.strings[s] = f"S{len(self.strings)}"
        name = self.strings[s]
        return f"vb_slit({name}, {len(s)})"

    def const_code(self, v, t):
        if t == 'String':
            if isinstance(v, NullStr):
                return "((vbs){ 0, 0, 0 })"
            return self.strlit(v)
        if t == 'Boolean':
            return '((vb_bool)-1)' if v else '((vb_bool)0)'
        if t == 'Currency':
            n = int(round(v * 10000))
            return f"((vb_cy){n}LL)" if n != -2**63 else "((vb_cy)(-9223372036854775807LL-1))"
        if t in ('Double', 'Date'):
            r = repr(float(v))
            return f"({r})" if 'e' in r or '.' in r or 'inf' in r else f"({r}.0)"
        if t == 'Single':
            return f"({float(v)!r}f)"
        if t == 'Integer':
            return f"((vb_i16){int(v)})"
        if t == 'LongLong':
            n = int(v)
            return f"((vb_i64){n}LL)" if n != -2**63 else "((vb_i64)(-9223372036854775807LL-1))"
        if t == 'Byte':
            return f"((vb_u8){int(v)})"
        if t == 'Long':
            return f"((vb_i32){int(v)})" if int(v) != -2147483648 else "((vb_i32)(-2147483647-1))"
        if t == 'Variant':
            return 'vb_v_empty()' if v is None else 'vb_v_obj((vbobj)0)' if v == 'Nothing' else 'vb_v_null()'
        if is_obj(t):                           # an Optional object parameter: Nothing
            return '((vbobj)0)'
        raise AssertionError(t)

    INTRINSIC = {'commandbutton', 'label', 'textbox', 'checkbox', 'optionbutton', 'listbox', 'combobox', 'timer',
                 'frame', 'picturebox', 'image', 'shape', 'line', 'hscrollbar', 'vscrollbar', 'drivelistbox',
                 'dirlistbox', 'filelistbox', 'menu'}

    SUPPORTED_OCX = {'mscomdlg.commondialog', 'picclip.pictureclip'} | {
        f'{lib}.{t}' for lib in ('mscomctllib', 'comctllib')
        for t in ('imagelist', 'progressbar', 'slider', 'statusbar', 'toolbar', 'tabstrip', 'treeview', 'listview',
                  'imagecombo')} | {f'{lib}.{t}' for lib in ('mscomctl2', 'comct2lib')
                                     for t in ('updown', 'dtpicker', 'monthview', 'flatscrollbar')} | {
        'tabdlg.sstab', 'msflexgridlib.msflexgrid', 'mshierarchicalflexgridlib.mshflexgrid',
        'richtextlib.richtextbox', 'mschart20lib.mschart', 'mscomctl2.animation', 'comct2lib.animation',
        'msadodclib.adodc', 'msdatagridlib.datagrid', 'msdatalistlib.datalist', 'msdatalistlib.datacombo',
        'mci.mmcontrol', 'mscommlib.mscomm', 'sysinfolib.sysinfo', 'mswinsocklib.winsock', 'inetctlsobjects.inet',
        'msmask.maskedbox', 'msdbgrid.dbgrid', 'msdbctls.dblist', 'msdbctls.dbcombo', 'comctl3.coolbar',
        'msrdc.msrdc', 'msdatarepeaterlib.datarepeater', 'msmapi.mapisession', 'msmapi.mapimessages',
        'shdocvwctl.webbrowser', 'shdocvw.webbrowser', 'agentobjectsctl.agent', 'agentobjects.agent'} | {
        f'mswless.{t}' for t in ('wltext', 'wlframe', 'wlcommand', 'wlcheck', 'wloption', 'wlcombo', 'wllist',
                                 'wlhscroll', 'wlvscroll')} | {     # phase 30: the old controls of the VB6 CD
        'threed.sscheck', 'threed.ssoption', 'threed.ssframe', 'threed.sscommand', 'threed.sspanel', 'threed.ssribbon',
        'gaugelib.gauge', 'graphlib.graph', 'msgrid.grid', 'msoutl.outline', 'spin.spinbutton', 'anibtn.anipushbutton',
        'keystatlib.mhstate'} | {
        'smdiinactivex.mdiactivex',   # 16/12/2026: Michael Wallner's MDIActiveX (MDI children from an ActiveX DLL)
        'buttonplusctl.buttonplus',   # 16/12/2026: Innovasys ButtonPlus (ocx_btnplus.inc)
        'frameplusctl.frameplus',     # 16/12/2026: Innovasys FramePlus (ocx_frameplus.inc)
        'scrollbarplusctl.scrollbarplus',   # 16/12/2026: Innovasys ScrollbarPlus (ocx_sbplus.inc)
        'msscriptcontrolctl.scriptcontrol'}   # the Script Control (ocx.inc OcxScript, runtime/vbscript.c)
    # controls of an .ocx the forms runtime has, whose .ocx a 32-bit program of Windows still uses, as VB6 (the
    # native one: Linux, Windows 64; LBVC_NATIVE_OCX=1: there too)
    # (FramePlus is a container: the controls of the program cannot go inside the window of the .ocx, so the native
    # one on Windows 32 too - VB-TESTS/DEV-INNOVA/lb32)
    WIN32_REAL_OCX = {'buttonplusctl.buttonplus', 'scrollbarplusctl.scrollbarplus', 'msscriptcontrolctl.scriptcontrol'}
    DB_OCX = {'msadodclib.adodc', 'msdatagridlib.datagrid', 'msdatalistlib.datalist', 'msdatalistlib.datacombo',
              'msdbgrid.dbgrid', 'msdbctls.dblist', 'msdbctls.dbcombo', 'msrdc.msrdc', 'msdatarepeaterlib.datarepeater'}

    def is_ax(self, c):
        """a control of an .ocx the forms runtime does not have: the control of COM (Windows, 15.4)"""
        lib, _, cls = c.cls.rpartition('.')
        low = c.cls.lower()
        if low in self.WIN32_REAL_OCX and self.real_ocx(low):
            return True
        if not lib or lib.lower() == 'vb' or low in self.SUPPORTED_OCX or low in getattr(self, 'uctl_names', ()):
            return False
        return low not in self.DB_OCX

    @staticmethod
    def real_ocx(low=''):
        """a 32-bit program of Windows: the controls of WIN32_REAL_OCX are their .ocx (LBVC_NATIVE_OCX=1: ours; the
        Script Control: LINBASIC_SCRIPT=native)"""
        from . import ocxlic as _ocxlic
        if low == 'msscriptcontrolctl.scriptcontrol' and os.environ.get('LINBASIC_SCRIPT') == 'native':
            return False
        return _ocxlic.TARGET == 'win32' and not os.environ.get('LBVC_NATIVE_OCX')

    def ax_clsid(self, c):
        """the CLSID of the class of an ActiveX control, from the type library of its .ocx (Object= of the .vbp)"""
        from . import symbols as _sym
        lib, _, cls = c.cls.rpartition('.')
        libs = {lib.lower()}
        if lib.lower().endswith('ctl'):         # the controls of a library that also has classes: MSScriptControlCtl,
            libs.add(lib.lower()[:-3])          # WMPLibCtl (VB6 names them so)
        for doc in _sym.EXT_DOCS:
            if (doc.get('library') or '').lower() not in libs:
                continue
            for t in doc.get('types', []):
                if t.get('kind') == 'coclass' and (t.get('name') or '').lower() == cls.lower() and t.get('guid'):
                    return t['guid'].upper()
        return None

    def ax_members(self, cls):
        """(Phase 62b) (the names of the members of the default interface of a control of another .ocx, whether one of
        them is bindable) from its type library (Object= of the .vbp), or None when lbvc does not have it"""
        cache = self.__dict__.setdefault('_ax_members', {})
        key = cls.lower()
        if key in cache:
            return cache[key]
        from . import symbols as _sym
        lib, _, short = cls.rpartition('.')
        libs = {lib.lower()}
        if lib.lower().endswith('ctl'):
            libs.add(lib.lower()[:-3])
        res = None
        for doc in _sym.EXT_DOCS:
            if (doc.get('library') or '').lower() not in libs:
                continue
            types = {(t.get('name') or '').lower(): t for t in doc.get('types', [])}
            co = types.get(short.lower())
            if not co or co.get('kind') != 'coclass':
                continue
            names, bind, seen = set(), False, set()
            todo = [i['name'] for i in co.get('implements', []) if i.get('default') and not i.get('source')]
            if not todo:
                continue
            # like VB6, only an interface marked nonextensible is checked at compile time: an extensible one
            # (Forms 2.0, for example) can have members that are not in its type library -> error 438 at run time
            first = types.get((todo[0] or '').rpartition('.')[2].lower())
            if not first or 'nonextensible' not in (first.get('flags') or []):
                break
            while todo:
                n = (todo.pop() or '').rpartition('.')[2].lower()
                if n in seen or n not in types:
                    continue
                seen.add(n)
                t = types[n]
                for mm in t.get('members', []):
                    names.add((mm.get('name') or '').lower())
                    if 'bindable' in (mm.get('flags') or ()):
                        bind = True
                todo += [i['name'] for i in t.get('implements', [])]
            res = (names, bind)
            break
        cache[key] = res
        return res

    def check_control(self, ast, c):
        """a warning for a control that the forms runtime does not have (it stays an empty box)"""
        lib, _, cls = c.cls.rpartition('.')
        if self.is_ax(c):
            if (ast.file, c.cls.lower()) in {(f, k) for f, k, _ in self.warnings}:
                return
            if self.ax_clsid(c):
                msg = (f"{c.name} is an ActiveX control ({c.cls}): the control itself on Windows; "
                       f"on Linux it stays an empty box")
            else:
                msg = (f"{c.name} is an ActiveX control ({c.cls}) whose type library was not found "
                       f"(Project > References > Folders): it stays an empty box")
            self.warnings.append((ast.file, c.cls.lower(), msg))
            return
        if c.cls.lower() == 'vb.data' or c.cls.lower() in self.DB_OCX:   # the database runtime (libvbdb)
            self.uses_db = True
            if c.cls.lower() == 'vb.data':
                return
        if lib.lower() == 'vb' and cls.lower() in self.INTRINSIC:
            return
        if c.cls.lower() == 'vb.ole':           # the OLE container (Phase 15.5): on Windows the object itself
            if (ast.file, 'vb.ole') not in {(f, k) for f, k, _ in self.warnings}:
                self.warnings.append((ast.file, 'vb.ole', f"{c.name} is an OLE container: the object itself on "
                                                           f"Windows; on Linux it stays an empty box"))
            return
        if c.cls.lower() in self.SUPPORTED_OCX or c.cls.lower() in self.uctl_names:
            return
        if (ast.file, c.cls.lower()) in {(f, k) for f, k, _ in self.warnings}:
            return
        what = {'vb.data': "a Data control (databases: DAO/Jet)", 'vb.ole': "an OLE container"}.get(
            c.cls.lower(), f"an ActiveX control ({c.cls})")
        self.warnings.append((ast.file, c.cls.lower(),
                              f"{c.name} is {what}, which LinBASIC Studio does not support yet: it stays an empty box"))

    # ---------------------------------------------------------------- pass 1: module symbols
    def collect_types(self):
        """pass 0: names of classes and user-defined types, then the fields of the types"""
        # the user controls a form can have: of this project, and of the control projects it uses
        self.uctl_names = {f"{self.project_name}.{m}".lower() for m, a in self.modules if getattr(a, 'is_uctl', False)}
        for comp in self.components:
            self.uctl_names |= {f"{comp.name}.{c.name}".lower() for c in comp.classes.values() if c.is_uctl}
        for mname, ast in self.modules:
            if getattr(ast, 'is_class', False):
                ci = self.classes[mname.lower()] = ClassInfo(mname, mname.lower())
                va = getattr(ast, 'vb_attrs', {})
                if not getattr(ast, 'is_form', False) or getattr(ast, 'is_uctl', False) or getattr(ast, 'is_ppg', False) \
                        or getattr(ast, 'is_udoc', False):
                    ci.exposed = va.get('vb_exposed') == 'true'
                    ci.creatable = ci.exposed and va.get('vb_creatable') == 'true'
                    ci.global_ns = ci.exposed and va.get('vb_globalnamespace') == 'true'
                    ci.single_ast = ci.creatable and not getattr(ast, 'multiuse', True)
                    if ci.exposed:            # its identity across the units of a program (Implements)
                        owner = getattr(ast, 'vb_owner', None) or self.project_name
                        ci.progid = f"{owner}.{mname}".lower()
                if not getattr(ast, 'is_form', False):
                    ci.databinding = bool(getattr(ast, 'databinding', False))
                    # Persistable (VB6, oracle DEV-24): an ActiveX project's creatable class (MultiUse ..., and
                    # Private); PublicNotCreatable loses it, and a Standard EXE with a warning
                    if getattr(ast, 'persistable', False):
                        ax = getattr(ast, 'vb_owner', None) or getattr(self, 'ptype', 'exe') in ('oledll', 'oleexe', 'control')
                        if not ax:
                            self.warnings.append((ast.file, 'persistable:' + mname.lower(),
                                                  f"'{mname}' cannot support persistence in this type of project.  "
                                                  f"The Persistable property has been removed."))
                        elif va.get('vb_creatable') == 'true':
                            ci.persistable = True
                ci.mts_mode = getattr(ast, 'mts_mode', 0) if ci.creatable else 0   # MTSTransactionMode (Phase 40)
                if not getattr(ast, 'is_form', False) and va.get('vb_predeclaredid') == 'true':
                    ci.predeclared = True
                ci.no_events = bool(getattr(ast, 'uc_designer', False))   # a UserConnection: no WithEvents (Phase 31)
                ci.is_webclass = bool(getattr(ast, 'webclass', False))     # a WebClass: IProcessWebClass (Phase 57)
                ci.is_dhtml = bool(getattr(ast, 'dhtml', False))     # a DHTML page: the object of the page in IE (Phase 61)
                if getattr(ast, 'is_form', False):
                    ci.is_form = True
                    ci.is_mdi = ast.form_root.type_name == 'MDIForm'
                    ci.is_uctl = ast.form_root.type_name in ('UserControl', 'UserDocument')
                    ci.is_udoc = ast.form_root.type_name == 'UserDocument'   # (Phase 56: a user control of the host)
                    ci.is_ppg = ast.form_root.type_name == 'PropertyPage'
                    ci.form_root = ast.form_root
                    ci.form_dir = getattr(ast, 'form_dir', None)
                    ci.form_enc = getattr(ast, 'form_enc', None)
                    for c in ast.form_root.walk():
                        if c is ast.form_root:
                            continue
                        if c.cls.lower() == 'inkedlibctl.inkedit':
                            # Tablet PC's InkEdit (Inked.dll: a RichEdit that also takes ink; wqweto's RotClient):
                            # the RichTextBox of the forms runtime, multi-line with its scroll bar as InkEdit's
                            # defaults; its OleObjectBlob (ink settings) is left out
                            from .project.source import Property
                            c.cls = 'RichTextLib.RichTextBox'
                            c.items = [it for it in c.items
                                       if not (isinstance(it, Property) and it.name.lower() == 'oleobjectblob')]
                            have = {it.name.lower() for it in c.items if isinstance(it, Property)}
                            if 'multiline' not in have:
                                c.items.append(Property('MultiLine', -1, "-1  'True"))
                            if 'scrollbars' not in have:
                                c.items.append(Property('ScrollBars', 2, '2'))
                        self.check_control(ast, c)
                        key = c.name.lower()
                        arr = c.index is not None
                        if key in ci.controls and ci.controls[key][1] != arr:
                            self.cur_mod_file = ast.file
                            self.err(f"control {c.name}: an array element and a single control with the same name")
                        ci.controls[key] = (c.name, arr)
                        ci.ctl_cls[key] = c.cls
                        if self.is_ax(c):                # (Phase 62b) a foreign control with no Width / Height in
                            from .project.source import Property   # the .frm: invisible at run time (VB6 writes none)
                            have = {it.name.lower() for it in c.items if isinstance(it, Property)}
                            if 'width' not in have and 'height' not in have:
                                ci.ctl_invis.add(key)
        for mname, ast in self.modules:          # the Enum types: As Colors is a Long
            for it in ast.items:
                if it.kind == 'enum':
                    self.enum_names.add(('' if it.scope in ('public', 'global') else mname.lower(), it.name.lower()))
        imported = self.import_comp_types()
        for mname, ast in self.modules:
            self.cur_mod_file = ast.file
            mk = mname.lower()
            for it in ast.items:
                if it.kind == 'type':
                    # a Public Type in a class: VB6 allows it in the public classes of ActiveX projects; here it
                    # is visible to the whole program as in a standard module. It can go in a Variant (VT_RECORD,
                    # its name "Project.Type" identifies it in the components too)
                    it.public_obj = it.scope in ('public', 'global') and getattr(ast, 'is_class', False)
                    it.rec_name = f"{self.project_name}.{it.name}"
                    if getattr(ast, 'tlb_lib', None) and getattr(ast, 'tlb_lib_name', None):
                        # a record of a type library: "Lib.Type", the same in every program; it goes in a Variant
                        # (a record argument of a callback the runtime makes: DPNMSG_RECEIVE of DirectPlay8Event)
                        it.public_obj, it.tlb_rec = True, True
                        it.rec_name = f"{ast.tlb_lib_name}.{it.name}"
                    it.imported = False
                    key = cident(mk) + '_' + cident(it.name)
                    scope = '' if it.scope in ('public', 'global') else mk
                    if not scope:                # a Public Type: its own module sees it first (VB6)
                        self.udt_own[(mk, it.name.lower())] = key
                    if (scope, it.name.lower()) in self.udt_names:
                        if scope:
                            self.err(f"ambiguous name detected: {it.name}", it)
                        # the same Public Type in two modules (POINTAPI ...): each module uses its own; another
                        # module gets the first one when they are alike, VB6's "Ambiguous name detected" when not
                        self.udt_dup.setdefault(it.name.lower(), [self.udt_names[(scope, it.name.lower())]]).append(key)
                    else:
                        self.udt_names[(scope, it.name.lower())] = key
                    it.key, it.mk = key, mk
                    self.udts[key] = it
        for low, hk in imported:                 # As ChartItem: a Type of a component, unless the program has one
            self.udt_names.setdefault(('', low), hk)
        for key, it in self.udts.items():
            if getattr(it, 'imported', False):  # (resolved in its component)
                continue
            self.cur_mod_file = dict((m.lower(), a.file) for m, a in self.modules)[it.mk]
            seen = set()
            for f in it.fields:
                if f.name.lower() in seen:
                    self.err(f"duplicate declaration in current scope: {f.name}", f)
                seen.add(f.name.lower())
                f.t = self.type_of_decl(it.mk, f.name, f.suffix, f.type, f) if (f.type or f.suffix) else 'Variant'
                f.cname = 'f_' + cident(f.name)
                f.fixed_dims, f.fixlen = None, None         # resolve_udt_sizes, once the constants are known
                f.autonew = self.autonew_of(f.t, f.type) if (f.type is not None and f.type.new) else None
                if getattr(it, 'public_obj', False) and f.type is not None and (f.type.new or f.type.fixlen is not None):
                    self.err("Fixed-length strings and use of the 'new' qualifier are not allowed for fields in a "
                             "public user defined type defined in an object module", f)
        # order: a Type used inside another comes first; a Type cannot contain itself
        order, state = [], {}

        def visit(k, node):
            if state.get(k) == 1:
                self.err("a Type cannot contain itself", node)
            if state.get(k) == 2:
                return
            state[k] = 1
            for f in self.udts[k].fields:
                if is_udt(f.t) and f.dims is None:
                    visit(f.t[2:], f)
            state[k] = 2
            order.append(k)
        for k, it in self.udts.items():
            visit(k, it)
        self.udt_order = order

    def udts_alike(self, keys):
        """the same Public Type declared in several modules: alike when its fields have the same names and
        declarations (POINTAPI copied into two modules)"""
        def ft(f):
            t = getattr(f, 't', None)
            if isinstance(t, str) and t.startswith('U:') and t[2:] in self.udts:
                return 'U:' + self.udts[t[2:]].name.lower()
            if t is None:
                ty = getattr(f, 'type', None)
                t = (getattr(ty, 'name', None) or '').lower() if ty is not None else ''
            return str(t)

        def sig(k):
            it = self.udts[k]
            return [(f.name.lower(), ft(f), getattr(f, 'suffix', None), getattr(f, 'dims', None) is not None)
                    for f in it.fields]
        first = sig(keys[0])
        return all(sig(k) == first for k in keys[1:])

    def import_comp_types(self):
        """the Public Types of the components this program uses (their CompInfo.types, resolved there): a copy in
        this program (U_x<component>_<key>, the same fields, so the same layout), named "Component.Type"; gives the
        bare names to register once the program's own Types are known"""
        import copy
        bare = []
        for comp in self.components:
            types = getattr(comp, 'types', None) or {}
            kmap = {ck: 'x' + cident(comp.name.lower()) + '_' + ck for ck in types}
            ok = {}
            for ck, it in types.items():         # (a field of a Type the component does not give: left out)
                ok[ck] = all(not is_udt(f.t) or f.t[2:] in kmap for f in it.fields)
            for ck, it in types.items():
                hk = kmap[ck]
                if not ok[ck] or hk in self.udts:
                    continue
                n = copy.copy(it)
                n.fields = []
                for f in it.fields:
                    g = copy.copy(f)
                    if is_udt(f.t):
                        g.t = 'U:' + kmap[f.t[2:]]
                    elif is_obj(f.t) and f.t not in ('Object', 'O:collection', 'O:stdfont', 'O:stdpicture'):
                        g.t, g.autonew = 'Object', None       # a class of the component: late bound here
                    n.fields.append(g)
                n.key, n.mk, n.imported, n.public_obj = hk, None, True, True
                n.rec_name = getattr(it, 'rec_name', None) or f"{comp.name}.{it.name}"
                self.udts[hk] = n
                self.udt_names.setdefault(('', f"{comp.name.lower()}.{it.name.lower()}"), hk)
                bare.append((it.name.lower(), hk))
        return bare

    def rec_ok(self, t):
        """a Type that can go in a Variant: a Public Type of a public object module (a class, a user control), its
        own or a component's"""
        it = self.udts.get(t[2:]) if is_udt(t) else None
        return bool(it is not None and getattr(it, 'public_obj', False))

    # ---------------------------------------------------------------- Implements, events
    @staticmethod
    def same_signature(a, b):
        if len(a.params) != len(b.params) or (a.rt or None) != (b.rt or None):
            return False
        return all(x.t == y.t and bool(x.byval) == bool(y.byval) and bool(x.array) == bool(y.array) and
                   bool(x.optional) == bool(y.optional) for x, y in zip(a.params, b.params))

    def implements(self, a, b):
        """class key a implements class key b"""
        return b in (k for k, _ in self.classes[a].implements) if a in self.classes else False

    @staticmethod
    def cparams(sym):
        """C parameter declarations and argument names of a procedure (without self)"""
        decls, names = [], []
        for i, p in enumerate(sym.params):
            n = f"p{i}"
            if p.array:
                decls.append(f"vbarr *{n}")
            elif p.byval:
                decls.append(f"{ctype(p.t)} {n}")
            else:
                decls.append(f"{ctype(p.t)} *{n}")
            names.append(n)
        return decls, names

    def link_classes(self):
        files = dict((m.lower(), a.file) for m, a in self.modules)
        sup = self.class_support
        for key, ci in self.classes.items():
            self.cur_mod_file = files[key]
            # Implements: every public member of the interface needs <Interface>_<member>
            for ik, node in ci.implements:
                iface = self.classes[ik]
                iface.implementors.append(key)
                for low, m in iface.members.items():
                    if m.kind == 'var':
                        if m.public:
                            self.err(f"Implements {iface.name}: public variables in an interface are not "
                                     f"supported yet ({m.name})", node)
                        continue
                    impl = ci.members.get(f"{iface.name.lower()}_{low}")
                    slots = [('proc', m)] if m.kind == 'proc' else \
                        [(sl, getattr(m, sl)) for sl in ('get', 'let', 'set') if getattr(m, sl) is not None]
                    for sl, p in slots:
                        if not p.public or getattr(p, 'friend', False):   # (a Friend member is no part of the
                            continue                                       # interface: SimplyVBUnit's ContextMethods.Init)
                        ip = impl if sl == 'proc' else (getattr(impl, sl, None) if impl is not None and impl.kind == 'prop' else None)
                        if ip is None or ip.kind != 'proc' or ip.pkind != p.pkind:
                            self.err(f"object module needs to implement '{p.name}' for interface '{iface.name}'",
                                     node)
                        if not self.same_signature(p, ip):
                            self.err(f"procedure declaration does not match description of event or procedure "
                                     f"having the same name: {iface.name}_{p.name}", ip.node)
                        p.impls = getattr(p, 'impls', []) + [(key, ip)]
            # WithEvents variables: handler tables
            for f in ci.fields:
                if not getattr(f, 'withevents', False):
                    continue
                if getattr(f, 'wev_ctl', False):
                    pre = f.name.lower() + '_'
                    f.wev_handlers = [(low[len(pre):], m) for low, m in ci.members.items()
                                      if low.startswith(pre) and m.kind == 'proc' and m.pkind == 'sub']
                    f.htable = f"HT_{cident(key)}_{f.cname}"
                    self.protos.append(f"static const vb_member {f.htable}_m[{len(f.wev_handlers) + 1}];")
                    f.htable = f"((const vb_fn *){f.htable}_m)"
                    continue
                ext = getattr(f, 'wev_ext', None)
                src = ext or self.classes[f.t[2:]]
                if not src.events:
                    self.err(f"object does not source automation events: {src.name}", f)
                hs = []
                for ev in sorted(src.events.values(), key=lambda e: e.index):
                    h = ci.members.get(f"{f.name.lower()}_{ev.name.lower()}")
                    if h is not None:
                        same = (len(ev.sym.params) == len(h.params) if ext else self.same_signature(ev.sym, h))
                        if h.kind != 'proc' or h.pkind != 'sub' or not same:
                            self.err(f"procedure declaration does not match description of event or procedure "
                                     f"having the same name: {f.name}_{ev.name}", h.node if h.kind == 'proc' else None)
                        hs.append(f"(vb_fn){h.cname}")
                    else:
                        hs.append("0")
                f.htable = f"HT_{cident(key)}_{f.cname}"
                self.protos.append(f"static const vb_fn {f.htable}[{len(hs)}];")
                sup.append(f"static const vb_fn {f.htable}[{len(hs)}] = {{ {', '.join(hs)} }};")
            # RaiseEvent: one function per event, calling the handlers of every listener
            for ev in ci.events.values():
                decls, names = self.cparams(ev.sym)
                proto = f"static void {ev.sym.cname}({', '.join(['vbobj vb_self'] + decls)})"
                self.protos.append(proto + ';')
                ftype = f"void (*)({', '.join(['vbobj'] + decls)})"
                call = f"(({ftype})h)({', '.join(['ls[i]'] + names)});"
                host = ''

                def by_name(fire, dispid=None):
                    """the arguments as Variants (ByRef ones back after), to handlers found by the event's name;
                    dispid: to the clients of a COM server instead (vb_com_srv_fire, the ByRef ones by a mask)"""
                    pg = ThunkGen(self, ci).pg
                    vals, back = [], []
                    for i, (p, nm) in enumerate(zip(ev.sym.params, names)):
                        if p.array:
                            # the array itself, lent (a String array of fafalone's ucShellBrowse DropFiles: the
                            # handler's thunk takes VT_ARRAY | its type and uses that vbarr, ByRef as VB6), not freed
                            et = p.t[2:] if is_arr(p.t) else p.t
                            vals.append(f"av[{i}].vt = (vb_u16)(VT_ARRAY | {vt_of(et)}); av[{i}].u.a = {nm};")
                            back.append(f"av[{i}].vt = VT_EMPTY; av[{i}].u.a = 0;")
                            continue
                        x = E(nm, p.t) if p.byval else E(f"(*{nm})", p.t, ptr=nm)
                        vals.append(f"vb_vset(&av[{i}], {pg.conv(x, 'Variant')});")
                        if not p.byval:
                            back.append(f"if (!vb_errpend) {pg.store_code(x, E(f'av[{i}]', 'Variant'), None)}")
                    k = len(vals)
                    if dispid is not None:
                        mask = sum(1 << i for i, p in enumerate(ev.sym.params) if not p.byval or p.array)
                        call_fire = f' {fire}(vb_self, {dispid}, {k}, av, {mask}u); '
                    else:
                        call_fire = f' {fire}(vb_self, "{c_utf8(ev.name.lower())}", {k}, av); '
                    return (f" {{ vbvar av[{max(k, 1)}] = {{ {{ 0 }} }}; " + ' '.join(v for v in vals if v.startswith(('vb_vset', 'av[')))
                            + call_fire + ' '.join(back) + f" for (i = 0; i < {k}; i++) vb_vfree(&av[i]); }}")
                if ci.is_form and not ci.is_uctl:   # WithEvents f As Form1: the listeners have tables of handlers by name
                    sup.append(proto + " { vb_i32 i;" + by_name('vb_fire_named') + " }")
                    continue
                if ci.is_uctl:                  # a user control: the event goes to the form that has it too
                    host = by_name('vbf_uctl_event')
                    if getattr(self, 'com_model', None) and key in self.com_model.by_key:
                        host += by_name('vb_com_srv_fire', ev.index + 1)
                    # (Phase 59b) its WithEvents variables have tables of handlers by name (wev_ctl, as a form's):
                    # by name too - the place of the event in a table of names called another handler, or none
                    # (wqweto's cPrintersCombo: WithEvents m_oCtl As ctxOwnerDrawCombo, DrawItem never came)
                    sup.append(proto + " { vb_i32 i;" + by_name('vb_fire_named') + host + " }")
                    continue
                if getattr(self, 'com_model', None) and key in self.com_model.by_key:
                    host += by_name('vb_com_srv_fire', ev.index + 1)  # a COM server: to its clients too (Phase 21)
                sup.append(proto + " { vbobj *ls; const vb_fn **ts; vb_i32 i, n = vb_sinks_begin(vb_self, &ls, &ts); "
                           f"for (i = 0; i < n && !vb_errpend; i++) {{ vb_fn h = ts[i][{ev.index}]; if (h) {call} }} "
                           "vb_sinks_end(ls, ts, n);" + host + " }")
        # interface dispatchers: a call through a variable of the interface type goes to the
        # implementation of the object's class
        for key, ci in self.classes.items():
            # a public class of a component may be implemented by a class of the program that uses it
            if not ci.implementors and not (self.component and ci.exposed):
                continue
            procs = []
            for m in ci.members.values():
                if m.kind == 'proc':
                    procs.append(m)
                elif m.kind == 'prop':
                    procs += [getattr(m, sl) for sl in ('get', 'let', 'set') if getattr(m, sl) is not None]
            pg = None
            for p in procs:
                if not p.public or (not getattr(p, 'impls', None) and not (self.component and ci.exposed)
                                    and not ci.implementors):
                    continue
                d = Sym('proc', p.name, pkind=p.pkind, rt=p.rt, params=p.params, node=p.node, module=p.module,
                        cname='IF_' + p.cname, cls=key, public=True)
                ci.dispatch[p.cname] = d
                decls, names = self.cparams(p)
                rt = ctype(p.rt) if p.rt else 'void'
                proto = f"static {rt} {d.cname}({', '.join(['vbobj vb_self'] + decls)})"
                self.protos.append(proto + ';')
                args = ', '.join(['o'] + names)
                body = ["vbobj o = vb_oid(vb_self);"]
                for ik, ip in getattr(p, 'impls', []):
                    call = f"{ip.cname}({args})"
                    body.append(f"if (o && o->cls == &CLS_{cident(ik)}) "
                                + (f"return {call};" if p.rt else f"{{ {call}; return; }}"))
                # an object of another program or component: its implementation by name ("iface.member")
                if pg is None:
                    pg = ThunkGen(self, ci).pg
                late = self.late_impl(pg, ci, p, names)
                if late:
                    body.append(f"if (o && o->cls != &CLS_{cident(key)}) {{ {late} }}")
                body.append(f"return {p.cname}({args});" if p.rt else f"{p.cname}({args});")
                sup.append(proto + " { " + ' '.join(body) + " }")

    @staticmethod
    def ao_body(call, s, post=''):
        """the body of an AddressOf thunk: the call, its temporaries released, the result as a Long"""
        if s.rt in ('Long', 'Integer', 'Byte', 'Boolean'):
            return f"vb_i32 r = (vb_i32){call}; {post} vb_release(m); return r;"
        if s.rt:
            return f"(void){call}; {post} vb_release(m); return 0;"
        return f"{call}; {post} vb_release(m); return 0;"

    def late_impl(self, pg, ci, p, names):
        """C code calling member p of interface ci late bound, as "<interface>.<member>", or None"""
        if any(q.array for q in p.params) or is_udt(p.rt or '') or (p.rt and is_arr(p.rt)):
            return None
        vals = []
        for q, n in zip(p.params, names):
            if is_udt(q.t):
                return None
            vals.append(pg.conv(E(n if q.byval else f"(*{n})", q.t), 'Variant'))
        kind = {'property get': 'VBM_GET', 'property let': 'VBM_LET', 'property set': 'VBM_SET'}.get(p.pkind, 'VBM_METHOD')
        argv = f"{len(vals)}, (vbvar[]){{ {', '.join(vals)} }}" if vals else "0, 0"
        call = f'vb_late_o(o, "{c_utf8(ci.name.lower())}.{c_utf8(p.name.lower())}", {kind}, {argv})'
        if p.rt:
            return f"return {pg.conv(E(call, 'Variant'), p.rt)};"
        return f"(void){call}; return;"

    def minfo(self, name, params, rt):
        """what TLI's MemberInfo tells of a member of the late-binding table (runtime tli.c): its name as written,
        its parameters, the Optional ones among them and the VarType of its value (24, VT_VOID: none)"""
        ps = list(params or [])
        nopt = sum(1 for p in ps if getattr(p, 'optional', False) or getattr(p, 'paramarray', False))
        rvt = 24 if not rt else vt_of(rt[2:] if is_arr(rt) else rt) + (' | VT_ARRAY' if is_arr(rt) else '')
        # the names of the parameters, lower case, for named arguments of a late-bound call (object.c vb_late_on:
        # With ctxFlexContainer1.Root: .AddLabel(CssClass:="x") of wqweto's FlexContainer - error 446 before)
        pn = ','.join((getattr(p, 'name', '') or '').lower() for p in ps)
        return f'"{c_utf8(name)}", {len(ps)}, {nopt}, {rvt}, "{c_utf8(pn)}"'

    def res_code(self):
        """the resource file of the project as C data (LoadResString, LoadResData, LoadResPicture)"""
        res = self.app.get('res') or []
        if not res:
            return []
        out, rows = [], []
        for i, (t, n, data) in enumerate(res):
            out.append(f"static const unsigned char VB_RES_{i}[] = {{{','.join(str(x) for x in data) or '0'}}};")
            tid, tname = (t, '0') if isinstance(t, int) else (0, f'"{c_utf8(t)}"')
            nid, nname = (n, '0') if isinstance(n, int) else (0, f'"{c_utf8(n)}"')
            rows.append(f"{{{tid}, {tname}, {nid}, {nname}, VB_RES_{i}, {len(data)}}}")
        out.append(f"static const vb_res VB_RES[] = {{ {', '.join(rows)} }};")
        return out + ['']

    def interface_vars(self):
        """Public x As T in a class another class Implements: VB6 makes it a property of the interface
        (the implementing class has Property Get / Let / Set Iface_x); here it becomes such a property,
        kept in a private variable of its own"""
        from .parser import parse_module
        impl = {it.name.lower().rpartition('.')[2] for _, ast in self.modules for it in ast.items
                if it.kind == 'implements'}
        for mname, ast in self.modules:
            mk = mname.lower()
            if mk not in impl or mk not in self.classes:
                continue
            items, extra = [], []
            for it in ast.items:
                if it.kind != 'dim' or it.scope not in ('public', 'global'):
                    items.append(it)
                    continue
                keep = []
                for v in it.vars:
                    if v.dims is not None or getattr(v, 'withevents', False) or (v.type is not None and (
                            v.type.new or v.type.fixlen)):
                        keep.append(v)
                        continue
                    t = self.type_of_decl(mk, v.name, v.suffix, v.type, v)
                    tn = v.type.name if v.type is not None else {None: 'Variant', '%': 'Integer', '&': 'Long',
                                                                 '!': 'Single', '#': 'Double', '@': 'Currency',
                                                                 '$': 'String', '^': 'LongLong'}.get(v.suffix, 'Variant')
                    n, f = v.name, f"lbIf_{v.name}"
                    src = [f"Private {f} As {tn}"]
                    if t == 'Variant':
                        src += [f"Public Property Get {n}() As {tn}",
                                f"If IsObject({f}) Then Set {n} = {f} Else {n} = {f}", "End Property"]
                    elif is_obj(t) or t == 'Object':
                        src += [f"Public Property Get {n}() As {tn}", f"Set {n} = {f}", "End Property"]
                    else:
                        src += [f"Public Property Get {n}() As {tn}", f"{n} = {f}", "End Property"]
                    # the signatures VB6 wants of the implementing class (compile-6.8 c17-c25): a Variant has
                    # Let and Set ByRef, an object Set ByVal, the others Let ByVal
                    bv = '' if t == 'Variant' else 'ByVal '
                    if not (is_obj(t) or t == 'Object'):
                        src += [f"Public Property Let {n}({bv}lbV As {tn})", f"{f} = lbV", "End Property"]
                    if is_obj(t) or t in ('Object', 'Variant'):
                        src += [f"Public Property Set {n}({bv}lbV As {tn})", f"Set {f} = lbV", "End Property"]
                    gen = parse_module('\r\n'.join(src) + '\r\n', ast.file, mname).items
                    for g in gen:
                        g.line = v.line
                    items.append(gen[0])
                    extra += gen[1:]
                if keep:
                    it.vars = keep
                    items.append(it)
            ast.items = items + extra

    def collect_consts(self):
        """the module-level constants of all the modules first, in the order their values become
        known: Const A = B where B is a Global Const of a module that comes later in the project"""
        done = set()
        progress = True
        while progress:
            progress = False
            for mname, ast in self.modules:
                self.cur_mod_file = ast.file
                mk = mname.lower()
                for it in ast.items:
                    if it.kind == 'enum' and id(it) not in done:
                        # Enum members, with the constants: Const A = EnumMember, Optional x As E = M before the Enum
                        vals, nxt, local = [], 0, {}
                        try:
                            for m in it.members:     # (a member can use the ones before it: C = A Or B)
                                if m.value is not None:
                                    v, t = self.eval_const(m.value, mk, local)
                                    nxt = int(self.coerce_const(v, t, 'Long', m))
                                vals.append(nxt)
                                local[m.name.lower()] = Sym('const', m.name, value=nxt, t='Long')
                                nxt += 1
                        except VBError:
                            continue
                        for m, v in zip(it.members, vals):
                            self.declare(mk, it.scope, Sym('const', m.name, value=v, t='Long', enum_member=True,
                                                           public=it.scope != 'private',
                                                           decl_line=getattr(m, 'line', 0)), m)
                        es = Sym('enum', it.name, public=it.scope != 'private')
                        es.members = {m.name.lower(): v for m, v in zip(it.members, vals)}   # (ErrorCode.Argument)
                        self.declare(mk, it.scope, es, it)
                        done.add(id(it))
                        progress = True
                        continue
                    if it.kind != 'const':
                        continue
                    for c in it.items:
                        if id(c) in done:
                            continue
                        try:
                            v, t = self.eval_const(c.value, mk)
                        except VBError:
                            continue
                        tt = self.type_of_decl(mk, c.name, c.suffix, c.type, c) if (c.type or c.suffix) else t
                        v = self.coerce_const(v, t, tt, c)
                        self.declare(mk, it.scope, Sym('const', c.name, value=v, t=tt, decl_line=getattr(c, 'line', 0)), c)
                        done.add(id(c))
                        progress = True
        return done

    def resolve_udt_sizes(self):
        """the bounds of the fixed arrays and the lengths of the fixed strings of the Type fields:
        a(MAXN) As Long, s As String * LEN_NAME, with constants of any module"""
        files = dict((m.lower(), a.file) for m, a in self.modules)
        for key, it in self.udts.items():
            if getattr(it, 'imported', False):
                continue
            self.cur_mod_file = files[it.mk]
            for f in it.fields:
                f.fixed_dims = [self.dim_bounds(d, it.mk, f) for d in f.dims] if f.dims else None
                f.fixlen = self.fixlen_of(it.mk, f.type, f)   # (a(9) As String * 8: an array of them too)
                f.com_t = self.com_t_of(f.t, f.type)          # (Surf As DirectDrawSurface7: early binding of t.Surf.Blt)

    def collect(self):
        self.mdeftypes = {}
        for mname, ast in self.modules:
            self.mscopes.setdefault(mname.lower(), {})
        self.collect_types()
        for mname, ast in self.modules:
            mk = mname.lower()
            self.mscopes.setdefault(mk, {})
            self.mdeftypes[mk] = {}
            for it in ast.items:
                if it.kind == 'deftype':
                    for a, b in it.ranges:
                        for c in range(ord(a), ord(b) + 1):
                            self.mdeftypes[mk][chr(c)] = it.type
        self.interface_vars()
        done = self.collect_consts()
        self.resolve_udt_sizes()
        for mname, ast in self.modules:
            self.cur_mod_file = ast.file
            mk = mname.lower()
            scope = self.mscopes.setdefault(mk, {})
            for it in ast.items:
                if it.kind in ('event', 'implements') and mk not in self.classes:
                    self.err(f"{'Event' if it.kind == 'event' else 'Implements'} is only valid in a class module", it)
            for it in ast.items:
                if it.kind == 'const':
                    for c in it.items:
                        if id(c) in done:
                            continue
                        v, t = self.eval_const(c.value, mk)
                        tt = self.type_of_decl(mk, c.name, c.suffix, c.type, c) if (c.type or c.suffix) else t
                        v = self.coerce_const(v, t, tt, c)
                        self.declare(mk, it.scope, Sym('const', c.name, value=v, t=tt), c)
                elif it.kind == 'enum' and id(it) not in done:
                    nxt, mems = 0, {}
                    for m in it.members:
                        if m.value is not None:
                            v, t = self.eval_const(m.value, mk)
                            nxt = int(self.coerce_const(v, t, 'Long', m))
                        self.declare(mk, it.scope, Sym('const', m.name, value=nxt, t='Long', enum_member=True, public=it.scope != 'private'), m)
                        mems[m.name.lower()] = nxt
                        nxt += 1
                    es = Sym('enum', it.name, public=it.scope != 'private')
                    es.members = mems
                    self.declare(mk, it.scope, es, it)
                elif it.kind == 'dim':
                    cls = self.classes.get(mk)
                    for v in it.vars:
                        t = self.type_of_decl(mk, v.name, v.suffix, v.type, v)
                        public = it.scope in ('public', 'global')
                        if cls:
                            if public and (v.dims is not None or is_udt(t)):
                                self.err("arrays and user-defined types are not allowed as Public members "
                                         "of class modules", v)
                            sym = Sym('var', v.name, t=t, cname='f_' + cident(v.name), array=v.dims is not None,
                                      ndims=len(v.dims) if v.dims else None, byref=False, storage='field',
                                      cls=mk, public=public)
                        else:
                            cname = f"G_{cident(mname)}_{cident(v.name)}"
                            sym = Sym('var', v.name, t=t, cname=cname, array=v.dims is not None,
                                      ndims=len(v.dims) if v.dims else None, byref=False, storage='global')
                        sym.fixed_dims = [self.dim_bounds(d, mk, v) for d in v.dims] if v.dims else None
                        sym.fixlen = self.fixlen_of(mk, v.type, v)
                        sym.autonew = self.autonew_of(t, v.type) if (v.type is not None and v.type.new) else None
                        sym.ext = self.ext_of(t, v.type)
                        sym.com_t = self.com_t_of(t, v.type)
                        sym.decl_tname = (getattr(v.type, 'name', '') or '') if v.type is not None else ''
                        sym.std_t = std_t_of(t, v.type)
                        sym.withevents = getattr(v, 'withevents', False)
                        if sym.withevents:
                            if not cls:
                                self.err("WithEvents is only valid in a class module", v)
                            tn = v.type.name.lower() if v.type is not None else ''
                            tn = tn[3:] if tn.startswith('vb.') else tn
                            tlib, _, tshort = tn.rpartition('.')
                            if t == 'Object' and ((tn in VB_OBJECT_TYPES and tn not in ('control', 'stdpicture', 'picture'))
                                                  or tlib in OCX_LIBS or (not tlib and tshort in OCX_TYPES)
                                                  or tlib in ADDIN_LIBS or (not tlib and tshort in ADDIN_TYPES)):
                                sym.wev_ctl = True       # WithEvents mText As TextBox / As Form / As TreeView: the events of
                                                         # a control or a form, by name (StdFont: none come)
                            elif t.startswith('O:') and t[2:] in self.classes and self.classes[t[2:]].is_form:
                                sym.wev_ctl = True       # WithEvents f As Form1: the events of the form
                            elif t in ('O:adodb.recordset', 'O:adodb.connection', 'O:stdformat.stddataformat',
                                       'O:rdo.connection', 'O:rds.datacontrol') or t.startswith('O:msxml.'):
                                sym.wev_ctl = True       # the events of ADO (and of RDO's rdoConnection, Phase 31): by name, as a control's
                                sym.wev_rt = True
                            elif t == 'Object' and self.ext_class(tn):
                                sym.wev_ext = self.ext_class(tn)[1]   # a class of a component: its events
                            elif t == 'Object' and self.com_events(tn, v) is not None:
                                sym.wev_ctl = True       # a class of a type library (COM, Phase 15.2): its events by name
                                sym.wev_com = self.com_events(tn, v)
                            elif not (t.startswith('O:') and t[2:] in self.classes):
                                self.err("WithEvents needs a class of this project", v)
                            elif getattr(self.classes[t[2:]], 'no_events', False):
                                # WithEvents x As UserConnection1 (VB6 oracle DEV-31: the build stops there)
                                self.err("Object does not source automation events", v)
                        if cls:
                            self.declare(mk, 'private', sym, v)
                            cls.fields.append(sym)
                            cls.members[v.name.lower()] = sym
                        else:
                            self.declare(mk, 'public' if public else 'private', sym, v)
                elif it.kind == 'proc':
                    rt = None
                    if it.pkind in ('function', 'property get'):
                        rt = self.type_of_decl(mk, it.name, it.suffix, it.rtype, it)
                        if getattr(it.rtype, 'isarray', False):
                            rt = 'A:' + rt
                    params = []
                    dll = getattr(it, 'lib', None) is not None
                    if dll and mk in self.classes and it.scope != 'private':
                        self.err("Declare statements are not allowed as Public members of class modules", it)
                    vararg = None
                    for p in it.params:
                        if dll and getattr(p, 'vararg', None):
                            vararg = p.vararg            # ByVal / ByRef ParamArray Args() As Any: C's "..." (issue #11)
                            continue
                        pt = self.type_of_decl(mk, p.name, p.suffix, p.type, p, allow_any=dll)
                        dv = None
                        if p.default is not None:
                            self._const_conv = True       # Optional x As Long = CLng(vbBlue): VB6 takes it (c4)
                            try:
                                v, t = self.eval_const(p.default, mk)
                            finally:
                                self._const_conv = False
                            # (Optional b = 16, a Variant: the constant as its own type, an Integer 16 - VB6;
                            # not a Variant constant, which was Null: PSC DX8 SDK ActionMapper)
                            dv = (self.coerce_const(v, t, pt, p), t if pt == 'Variant' and t != 'Variant' else pt)
                            d0 = p.default
                            if pt == 'String' and dv[0] == '' and \
                                    str(getattr(d0, 'name', '') or getattr(d0, 'member', '') or '').lower() == 'vbnullstring':
                                dv = (NullStr(''), dv[1])   # = vbNullString: StrPtr 0 when it is left out (Krool's
                                                             # Animation.LoadRes: LoadLibrary("") before, error 53)
                        if p.optional and p.isarray:
                            self.err("an Optional parameter cannot be an array", p)
                        if p.byval and is_udt(pt) and not p.isarray and not dll:
                            self.err("user-defined types cannot be passed ByVal", p)
                        params.append(Sym('param', p.name, t=pt, byval=p.byval, optional=p.optional,
                                          default=dv, array=p.isarray, paramarray=getattr(p, 'paramarray', False),
                                          ext=self.ext_of(pt, p.type), wide=getattr(p, 'wide', False)))
                        if p.byval and is_udt(pt) and not p.isarray and dll:
                            params[-1].byval_udt = True   # a Declare takes it; a call of it does not (VB6 rd44, rd45)
                        if getattr(p, 'bstr', False):
                            params[-1].bstr = True   # a BSTR of a function of a type library (tlbdecl)
                        params[-1].com_t = self.com_t_of(pt, p.type)
                        params[-1].decl_tname = (getattr(p.type, 'name', '') or '') if p.type is not None else ''
                        params[-1].std_t = std_t_of(pt, p.type)
                        if params[-1].paramarray and p is not it.params[-1]:
                            self.err("ParamArray must be the last parameter", p)
                    seen_opt = False
                    letval = params[-1] if it.pkind in ('property let', 'property set') and params else None
                    for p in params:
                        if p.optional:
                            seen_opt = True
                        elif seen_opt and p is not letval:   # Property Let P(Optional i, v): v is the value
                            self.err("parameters after an Optional parameter must also be Optional", it)
                    cls = self.classes.get(mk)
                    prefix = {'sub': 'P', 'function': 'P', 'property get': 'PG', 'property let': 'PL',
                              'property set': 'PS'}[it.pkind]
                    sym = Sym('proc', it.name, pkind=it.pkind, rt=rt, params=params, node=it, module=mk,
                              cname=f"{prefix}_{cident(mname)}_{cident(it.name)}", cls=mk if cls else None,
                              public=it.scope != 'private')
                    sym.friend = it.scope == 'friend'            # (no member of the class's interface)
                    it.sym = sym
                    if rt and rt == 'Object':                    # Function F() As Lib.IFace: F(1).Member early bound
                        sym.com_t = self.com_t_of(rt, it.rtype)
                    if dll:
                        sym.dll = True
                        sym.tlb_retval = getattr(it, 'tlb_retval', None)   # (a type library's [out, retval])
                        sym.tlb_recret = getattr(it, 'tlb_recret', None)   # (a record returned by value)
                        sym.tlb_let = getattr(it, 'tlb_let', None)         # (its [propput]: MemLong(a) = v)
                        sym.dll_entry, sym.dll_lib = it.alias or it.name, it.lib   # (SafeArrayCreateVector)
                        if sym.tlb_recret and params:
                            sym.rt = params[0].t                # the Function's value: the record (call_dll)
                            sym.pkind = 'function'
                        sym.cls = None
                        sym.cname = f"DD_{cident(mname)}_{cident(it.name)}"
                        cconv = 1 if getattr(it, 'cdecl', False) else 0
                        sym.vararg = vararg
                        if vararg:                      # (dll.c: 2 variadic, 4 its arguments as a va_list, the
                            cconv |= 2 | (4 if vararg == 'byref' else 0) | (len(params) << 8)   # fixed ones << 8)
                        fn, state = '0', 0
                        lb = os.path.basename((it.lib or '').replace('\\', '/')).lower()
                        if lb.endswith('.dll'):
                            lb = lb[:-4]
                        en = (it.alias or it.name).lower()
                        if lb == 'oleaut32' and en in ('registeractiveobject', 'getactiveobject'):
                            self.uses_com = True        # the running object table: Wine's, through lbcomhost.exe (Linux)
                        if (lb == 'user32' and (en in WINGUI_PROCS or en not in USER32_NOGUI)) or lb in GUI_LIBS or \
                                (lb == 'shell32' and en.startswith(('shgetfileinfo', 'shell_notifyicon', 'shbrowseforfolder'))):
                            self.wingui = True      # (Linux: the GDI / windows / image lists of the forms runtime)
                        if lb in ('d3d11', 'dxgi') or lb.startswith('d3dcompiler'):
                            self.wingui = True      # (Linux: Direct3D 11 of the forms runtime - DXVK, vkd3d: Phase 58)
                            self.uses_d3d11 = True  # (lbvc --package: their libraries in lib/)
                        if is_static_lib(it.lib):   # an object file of the program: linked in (issue #7)
                            label = self.static_label(it, params, cconv)
                            proc = 'LBX_SPROC' if label.startswith('LBX_STDCALL') else 'LBX_CPROC'
                            self.protos.append(f'{proc}(LBX_{sym.cname}) __asm__({label});')
                            fn, state = f'(void *)LBX_{sym.cname}', 2
                            sym.static_obj = True       # (AddressOf of it: the address of its symbol, issue #13)
                            if it.lib not in self.static_libs:
                                self.static_libs.append(it.lib)
                        self.protos.append(f'static vb_declare {sym.cname} = {{ "{c_utf8(it.lib)}", '
                                           f'"{c_utf8(it.alias)}", {fn}, {state}, {cconv} }};')
                    scope = 'private' if (it.scope == 'private' or cls) else 'public'
                    if it.pkind.startswith('property'):
                        if it.pkind in ('property let', 'property set') and (
                                params[-1].optional):
                            self.err("the value parameter of a Property Let/Set cannot be Optional or an array", it)
                        key = it.name.lower()
                        prop = self.mscopes[mk].get(key)
                        if prop is not None and prop.kind == 'enum':   # Property Get Align() As Align
                            prop = None
                        if prop is None:
                            prop = Sym('prop', it.name, get=None, let=None, set=None, cls=mk if cls else None,
                                       public=False, module=mk)
                            self.declare(mk, scope, prop, it)
                        elif prop.kind != 'prop':
                            self.err(f"ambiguous name detected: {it.name}", it)
                        slot = it.pkind.split()[1]
                        if getattr(prop, slot) is not None:
                            self.err(f"ambiguous name detected: {it.name}", it)
                        setattr(prop, slot, sym)
                        prop.public = prop.public or sym.public
                        if cls:
                            cls.members[key] = prop
                    else:
                        self.declare(mk, scope, sym, it)
                        if cls:
                            cls.members[it.name.lower()] = sym
                            low = it.name.lower()
                            pfx = 'userdocument' if cls.is_udoc else 'usercontrol' if cls.is_uctl else \
                                'propertypage' if cls.is_ppg else 'form' if cls.is_form else 'class'
                            init_name, term_name = pfx + '_initialize', pfx + '_terminate'
                            if low == init_name and it.pkind == 'sub' and not params:
                                cls.init = sym
                            if low == term_name and it.pkind == 'sub' and not params:
                                cls.term = sym
                            if pfx == 'class' and it.pkind == 'sub':     # a Persistable class's events (Phase 24)
                                if low == 'class_initproperties' and not params:
                                    cls.initprops = sym
                                elif low == 'class_readproperties' and len(params) == 1:
                                    cls.readprops = sym
                                elif low == 'class_writeproperties' and len(params) == 1:
                                    cls.writeprops = sym
            if mk in self.classes:
                for it in ast.items:
                    if it.kind == 'event':
                        ci = self.classes[mk]
                        if it.name.lower() in ci.events:     # (an Event and a Sub may have the same name)
                            self.err(f"ambiguous name detected: {it.name}", it)
                        it.index = len(ci.events)
                        it.psyms = [Sym('param', p.name, t=self.type_of_decl(mk, p.name, p.suffix, p.type, p),
                                        byval=p.byval, optional=False, default=None, array=p.isarray)
                                    for p in it.params]
                        it.sym = Sym('proc', it.name, pkind='sub', rt=None, params=it.psyms, node=it, module=mk,
                                     cname=f"RE_{cident(mk)}_{cident(it.name)}", cls=mk, public=False)
                        ci.events[it.name.lower()] = it
                    elif it.kind == 'implements':
                        iname = it.name
                        if '.' in iname:          # Implements Lib.IFace: the copy of the interface in this program
                            q, _, last = iname.partition('.')
                            if last.lower() in self.classes and (q.lower() == self.project_name.lower() or any(
                                    q.lower() == c.name.lower() for c in self.components)):
                                iname = last
                        if iname.lower() not in self.classes:
                            ci_com = self.com_iface(iname, it)
                            if ci_com is not None:   # an interface of a type library: a vtable for COM (com.c)
                                self.classes[mk].com_impls.append((ci_com, it))
                                continue
                        t = self.resolve_type(mk, iname, it)
                        if not (t.startswith('O:') and t[2:] in self.classes) or t[2:] == mk:
                            self.err(f"bad interface for Implements: {it.name}", it)
                        self.classes[mk].implements.append((t[2:], it))
                for target, attr, val in ast.attrs:
                    if attr.lower() == 'vb_usermemid' and val == 0 and target:
                        self.classes[mk].defmember = target.lower()
                    if attr.lower() == 'vb_usermemid' and val == -4 and target:     # NewEnum: For Each
                        self.classes[mk].enummember = target.lower()
                    # Procedure Attributes > "Property is data bound" (FUNCFLAG_FBINDABLE 0x4): what a DataRepeater binds
                    if attr.lower() == 'vb_memberflags' and target and isinstance(val, str):
                        try:
                            flags = int(val, 16)
                        except ValueError:
                            flags = 0
                        b = self.classes[mk].bindable
                        if flags & 0x4 and all(x.lower() != target.lower() for x in b):
                            b.append(target)

    @staticmethod
    def tolerated(old, new):
        """the first of two declarations with the same name that VB6 lets stand side by side: an Enum and a
        member (Property Get Align() As Align), the members of two Enums (None = 0), the same API Declared
        in two modules; None when the names clash"""
        if old.kind == 'enum' and new.kind == 'var':
            return old                  # an Enum and a variable of one module: the Enum (VB6: myMode.x works,
        if new.kind == 'enum' and old.kind == 'var':     # myMode = 1 is "not enum type"; axisdj, item 23)
            return new
        if old.kind == 'enum' and new.kind != 'enum':
            return new
        if new.kind == 'enum':
            return old
        if getattr(old, 'enum_member', False) and getattr(new, 'enum_member', False):
            return old
        if getattr(old, 'dll', False) and getattr(new, 'dll', False):
            return old
        return None

    def declare(self, mk, scope, sym, node):
        key = sym.name.lower()
        ms = self.mscopes[mk]
        if key in ms:
            keep = self.tolerated(ms[key], sym)
            if keep is None:
                self.err(f"ambiguous name detected: {sym.name}", node)
            if keep is not sym:
                return
        if mk in self.classes and sym.kind in ('var', 'proc', 'prop'):
            scope = 'private'            # members of a class are reached through an object
        ms[key] = sym
        if scope in ('public', 'global'):
            old = self.globals.get(key)
            if old is not None and old is not sym:
                keep = self.tolerated(old, sym) if old != 'ambiguous' else None
                self.globals[key] = keep if keep is not None else 'ambiguous'
            else:
                self.globals[key] = sym

    def dim_bounds(self, d, mk, node, local=None):
        lb, ub = d
        base = self.mopts[mk].get('base', 0) if hasattr(self, 'mopts') else 0
        old_ctx = getattr(self, '_len_ctx', None)
        self._len_ctx = 'proc' if local is not None else 'module'   # Len(var) is a constant in the bounds of a Dim of a
        try:                                                         # procedure (len_const)
            lo = int(self.coerce_const(*self.eval_const(lb, mk, local), 'Long', node)) if lb is not None else base
            hi = int(self.coerce_const(*self.eval_const(ub, mk, local), 'Long', node))
        finally:
            self._len_ctx = old_ctx
        if hi < lo:
            self.err("range has no values", node)
        return lo, hi

    # ---------------------------------------------------------------- constant expressions
    def eval_const(self, e, mk, local=None):
        k = e.kind
        if k == 'num':
            return e.value, e.type
        if k == 'str':
            return e.value, 'String'
        if k == 'bool':
            return (-1 if e.value else 0), 'Boolean'
        if k == 'date':
            v = date_literal(e.text)
            if v is None:
                self.err(f"invalid date literal #{e.text}#", e)
            return v, 'Date'
        if k == 'paren':
            return self.eval_const(e.e, mk, local)
        if k == 'null':                          # Const c = Null, Optional v As Variant = Null
            return 'Null', 'Variant'
        if k == 'nothing':                       # Optional o As Object = Nothing
            return 'Nothing', 'Object'
        if k == 'empty':
            return None, 'Variant'
        if k == 'member' and getattr(e.base, 'kind', '') in ('name', 'member') and not e.suffix:
            # EnumName.Member, Library.Constant: the constant itself
            s = self.lookup_const(e.name, mk, local, getattr(e, 'line', 0))
            if s is not None:
                return s
        if k == 'name':
            s = self.lookup_const(e.name, mk, local, getattr(e, 'line', 0))
            if s is None:
                self.err(f"constant expression required: {e.name}", e)
            return s
        if k == 'apply' and getattr(e.base, 'kind', '') == 'name' and len(e.args) == 1 and e.args[0] is not None \
                and e.args[0].kind != 'named':
            # Optional c As Long = CLng(vbBlue): VB6 takes a conversion of a constant (compile-6.8 c4)
            to = {'clng': 'Long', 'cint': 'Integer', 'cbyte': 'Byte', 'cdbl': 'Double', 'csng': 'Single',
                  'ccur': 'Currency', 'cbool': 'Boolean', 'cstr': 'String', 'clnglng': 'LongLong',
                  'clngptr': 'Long'}.get(e.base.name.lower())
            if to and getattr(self, '_const_conv', False) and not e.base.suffix \
                    and self.lookup_const(e.base.name, mk, local) is None:
                v, t = self.eval_const(e.args[0], mk, local)
                return self.coerce_const(v, t, to, e), to
        if k == 'apply' and getattr(e.base, 'kind', '') == 'name' and not e.base.suffix \
                and e.base.name.lower() in ('len', 'lenb') and len(e.args) == 1 and e.args[0] is not None \
                and e.args[0].kind != 'named' and getattr(self, '_len_ctx', None) \
                and self.lookup_const(e.base.name, mk, local) is None \
                and getattr(self.mscopes.get(mk, {}).get(e.base.name.lower()), 'kind', '') != 'proc' \
                and getattr(self.globals.get(e.base.name.lower()), 'kind', '') != 'proc':
            return self.len_const(e.args[0], e.base.name.lower() == 'lenb', mk, local, e), 'Long'
        if k == 'un':
            v, t = self.eval_const(e.e, mk, local)
            if e.op == '-':
                return -v, ('Integer' if t == 'Boolean' else t)
            if e.op == 'NOT':
                return ~int(v), t
        if k == 'bin':
            a, ta = self.eval_const(e.l, mk, local)
            b, tb = self.eval_const(e.r, mk, local)
            op = e.op
            if op == '&':
                return self.const_str(a, ta) + self.const_str(b, tb), 'String'
            if op == '+' and ta == 'String' and tb == 'String':
                return a + b, 'String'
            if ta == 'String' or tb == 'String':
                self.err("constant expression required", e)
            t = max(ta, tb, key=lambda x: RANK.get(x, 0))
            if t in ('Boolean', 'Byte'):
                t = 'Integer'
            if op in ('+', '-', '*'):
                v = a + b if op == '+' else a - b if op == '-' else a * b
                if t == 'Integer' and not -32768 <= v <= 32767:
                    t = 'Long'
                if t == 'Long' and not -2147483648 <= v <= 2147483647:
                    t = 'Double'
                if t == 'LongLong' and not -2**63 <= v < 2**63:
                    self.err("overflow", e)
                return v, t
            if op == '/':
                return a / b, 'Double'
            if op == '\\':
                return int(round(a) // round(b)) if (round(a) // round(b)) >= 0 else -(abs(round(a)) // abs(round(b))), t if t in ('Integer', 'Long', 'LongLong') else 'Long'
            if op == 'MOD':
                q = int(round(a)) % int(round(b))
                return (q if a >= 0 else -(abs(int(round(a))) % abs(int(round(b))))), t if t in ('Integer', 'Long', 'LongLong') else 'Long'
            if op == '^':
                return float(a) ** b, 'Double'
            if op in ('AND', 'OR', 'XOR'):
                x, y = int(a), int(b)
                return (x & y if op == 'AND' else x | y if op == 'OR' else x ^ y), t
            if op in ('=', '<>', '<', '>', '<=', '>='):
                r = {'=': a == b, '<>': a != b, '<': a < b, '>': a > b, '<=': a <= b, '>=': a >= b}[op]
                return (-1 if r else 0), 'Boolean'
        self.err("constant expression required", e)

    _LEN_SIZES = {'Integer': 2, 'Boolean': 2, 'Long': 4, 'Single': 4, 'Double': 8, 'Currency': 8, 'Date': 8,
                  'Byte': 1, 'LongLong': 8}

    def len_const(self, a, lenb, mk, local, node):
        """Len(x) / LenB(x) in the bounds of a Dim of a procedure, worked out at compile time as VB6 does
        (oracle VB-TESTS/AXIS-TB5*, item 29): a numeric variable, a variable of a Type (any fields), an element of
        an array of them, a field (x.y, x.y(0)); LenB of a fixed-length string; a string literal or String
        constant. Len of a fixed-length string, a String / Variant / Object variable, a function: "Constant
        expression required"; a whole array or a numeric constant: "Variable required"; at module level (a Dim
        of the module, the bounds of a Type field) VB6 itself fails: "Unexpected error (32809)"."""
        while a.kind == 'paren':
            a = a.e
        if a.kind in ('str', 'bin'):                 # Len("abcd"), Len("ab" & "cd"), LenB("abcd")
            v, t = self.eval_const(a, mk, local)
            if t != 'String':
                self.err("constant expression required", node)
            return len(v) * (2 if lenb else 1)

        def var_of(name):
            key = name.lower()
            s = local.get(key) if local else None
            if s is None:
                s = self.mscopes.get(mk, {}).get(key)
            if s is None:
                g = self.globals.get(key)
                s = g if g != 'ambiguous' else None
            return s

        # the reference: name, name(i...), x.field, x.field(i), x(i).field ...
        def resolve(r):
            """(type, fixlen, is_array_not_indexed) of a reference, or an error"""
            if r.kind == 'name':
                c = self.lookup_const(r.name, mk, local, getattr(r, 'line', 0))
                if c is not None:
                    if c[1] == 'String':
                        return 'CONSTSTR', len(c[0]), False
                    self.err("variable required - can't assign to this expression", node)
                if self._len_ctx != 'proc':
                    self.err("unexpected error (32809)", node)
                s = var_of(r.name)
                if s is None or s.kind != 'var' or getattr(s, 'storage', '') == 'ret':
                    self.err("constant expression required", node)
                return s.t, getattr(s, 'fixlen', None), bool(s.array)
            if r.kind == 'apply' and r.args and all(x is not None and x.kind != 'named' for x in r.args):
                t, fl, arr = resolve(r.base)
                if not arr:
                    self.err("constant expression required", node)
                return t, fl, False
            if r.kind == 'member' and not getattr(r, 'suffix', None):
                t, fl, arr = resolve(r.base)
                if arr or not is_udt(t):
                    self.err("constant expression required", node)
                for f in self.udts[t[2:]].fields:
                    if f.name.lower() == r.name.lower():
                        return f.t, f.fixlen, f.dims is not None
                self.err("constant expression required", node)
            self.err("constant expression required", node)

        t, fl, arr = resolve(a)
        if t == 'CONSTSTR':
            return fl * (2 if lenb else 1)
        if arr:
            self.err("variable required - can't assign to this expression", node)
        if fl:
            if not lenb:
                self.err("constant expression required", node)
            return fl * 2
        if is_udt(t):
            return self.udt_lenb(t) if lenb else self.udt_len(t)
        n = self._LEN_SIZES.get(t)
        if n is None:                                # String, Variant, Object: their length is known when it runs
            self.err("constant expression required", node)
        return n

    def const_str(self, v, t):
        if t == 'String':
            return v
        if t == 'Boolean':
            return 'True' if v else 'False'
        if isinstance(v, float) and v == int(v) and abs(v) < 1e15:
            return str(int(v))
        return str(v)

    def coerce_const(self, v, t, to, node):
        if to == t or to == 'Variant' or (t == 'Object' and is_obj(to)):
            return v
        if t == 'Object':
            self.err("type mismatch", node)
        if t == 'Variant':                       # Null / Empty to a typed constant or parameter
            if v is None:
                return '' if to == 'String' else 0
            self.err("invalid use of Null", node)
        if to == 'String':
            return self.const_str(v, t)
        if t == 'String':                        # Const C As Long = "&H80000017": as CLng("&H80000017")
            dec, grp = locale_numsep()           # the regional separators (Greek: "3.5" = 35, compile-6.8 c14)
            txt = v.strip().replace(grp, '').replace(dec, '.') if not v.strip()[:2].upper() in ('&H', '&O') else v.strip()
            try:
                if txt[:2].upper() in ('&H', '&O'):
                    n = int(txt[2:].rstrip('&^'), 16 if txt[1] in 'hH' else 8)
                    lim = 1 << (64 if txt.endswith('^') else 16 if len(txt[2:].rstrip('&')) <= 4 and not txt.endswith('&')
                                else 32)
                    v = n - lim if n >= lim // 2 else n
                else:
                    v = int(txt) if to == 'LongLong' and txt.lstrip('+-').isdigit() else float(txt)
            except ValueError:
                self.err("type mismatch", node)
        if to in ('Integer', 'Long', 'Byte', 'LongLong'):
            r = int(round(v)) if not isinstance(v, int) else v   # Python rounds half to even, like VB
            lim = {'Integer': (-32768, 32767), 'Long': (-2147483648, 2147483647), 'Byte': (0, 255),
                   'LongLong': (-2**63, 2**63 - 1)}[to]
            if not lim[0] <= r <= lim[1]:
                self.err("overflow", node)
            return r
        if to == 'Boolean':
            return -1 if v else 0
        return float(v)

    def lookup_const(self, name, mk, local, ref_line=0):
        key = name.lower()
        if local and key in local and local[key].kind == 'const':
            s = local[key]
            return s.value, s.t
        own = self.mscopes[mk].get(key)
        if own is not None and ref_line and getattr(own, 'decl_line', 0) > ref_line:
            return None                          # a constant of this module declared further down: VB6 does not
                                                 # know it yet ("Constant expression required", compile-6.8 c29/c31)
        s = own or (self.globals.get(key) if self.globals.get(key) != 'ambiguous' else None)
        if s is not None and s.kind == 'const':
            return s.value, s.t
        if key in self.consts:
            return self.consts[key]
        return None

    # ---------------------------------------------------------------- program
    def compile(self):
        if getattr(self, 'from_vbp', False) and 'scripting' not in self.typelibs:
            # a project without a reference to the Scripting Runtime: Normal, Directory ... are not constants
            from .symbols import lib_const_names
            sc = lib_const_names('Scripting') - self.non_scripting_consts()
            for k in sc:
                self.consts.pop(k, None)
        if getattr(self, 'from_vbp', False) and 'msxml' not in self.typelibs:
            from .symbols import lib_const_names; from . import symbols as _sym   # (NODE_ELEMENT ...: constants of MSXML only when it is
            if not any(d['library'].lower() in ('msxml', 'msxml2') for d in _sym.EXT_DOCS):   # referenced, ours or COM's)
                for k in lib_const_names('MSXML2') | lib_const_names('MSXML'):
                    self.consts.pop(k, None)
        self.mopts = {name.lower(): ast.options for name, ast in self.modules}
        for _, ast in self.modules:
            # Implements I1 gives the class a hidden Private I1 As I1 too (Nothing until set): SimplyVBUnit's
            # UniqueItemsConstraint has Set IEqualityExpression = mExpression.OrElse (oracle DEV-22/implname)
            own = set()
            for it in ast.items:
                if getattr(it, 'name', None) and it.kind != 'implements':
                    own.add(it.name.lower())
                for v in (getattr(it, 'vars', None) or ()) if it.kind == 'dim' else ():
                    own.add(v.name.lower())
                for c in (getattr(it, 'items', None) or ()) if it.kind == 'const' else ():
                    own.add(c.name.lower())
            for it in [i for i in ast.items if i.kind == 'implements']:
                last = it.name.rpartition('.')[2]
                if last.lower() in own:
                    continue
                own.add(last.lower())
                ast.items.append(N('dim', it.line, scope='private', vars=[
                    N('var', it.line, name=last, suffix=None, dims=None, withevents=False, hidden=True,
                      type=N('type', it.line, name=it.name, new=False, fixlen=None))]))
        self.collect()
        if getattr(self, 'com_server', None):    # an ActiveX DLL made as a COM server (Phase 21): comsrv.ServerModel
            self.com_model = self.com_server(self)
        self.link_classes()
        for mname, ast in self.modules:          # a declaration after a procedure (parser)
            if getattr(ast, 'late_err', None) is not None:
                raise ast.late_err
        body = []
        for mname, ast in self.modules:
            self.cur_mod_file = ast.file
            mk = mname.lower()
            for s in self.mscopes[mk].values():
                if s.kind == 'var' and s.storage == 'global':
                    self.global_var(s, body)
        for mname, ast in self.modules:
            self.cur_mod_file = ast.file
            for it in ast.items:
                if it.kind == 'proc' and not getattr(it.sym, 'dll', False):
                    pe = getattr(it, 'parse_error', None)
                    if pe is not None:              # a syntax error in it (parser.RECOVER): a stub, as below
                        if not self.on_demand:
                            raise pe
                        if self.on_demand_warn:
                            self.warnings.append((pe.file or ast.file, pe.line,
                                                  f"compile error when called: {pe.msg} (line {pe.line})"))
                        body.extend(ProcGen(self, mname.lower(), ast, it.sym).gen(stub=pe))
                        continue
                    if not self.on_demand:
                        body.extend(ProcGen(self, mname.lower(), ast, it.sym).gen())
                        continue
                    # Compile On Demand (a run of the IDE, --debug): VB6 compiles a procedure when it is first
                    # called, so a compile error in a procedure the program never calls does not stop the run;
                    # the procedure becomes a stub that reports the compile error when it is called
                    np, na = len(self.protos), set(self.addressof)
                    try:
                        body.extend(ProcGen(self, mname.lower(), ast, it.sym).gen())
                    except VBError as e:
                        del self.protos[np:]
                        for k in set(self.addressof) - na:
                            del self.addressof[k]
                        if self.on_demand_warn:
                            self.warnings.append((e.file or ast.file, e.line,
                                                  f"compile error when called: {e.msg} (line {e.line})"))
                        body.extend(ProcGen(self, mname.lower(), ast, it.sym).gen(stub=e))
        if self.ctx:
            self.protos.append("static vb_ctxdef LB_CTX;   /* the copies of the server (SingleUse) */")
        if self.comp_hooks:
            self.protos.append("static vb_i32 vb_mbase;   /* its modules in the debugger's table (vb_dbg_component) */")
        for key in self.classes:
            self.class_code(key)
        main = self.entry_point()
        if self.ctx:
            body += self.ctx_code()
        head = ['/* generated by lbvc (LinBASIC Studio) - do not edit */', '#include "vbrt.h"', '']
        dx8_link = 'dxvbliba' in self.typelibs   # DirectX 8 for VB: its procedures (D3DXMatrix...) are the forms runtime's
        if dx8_link:
            self.uses_forms = True
        if self.uses_web:
            self.uses_forms = True
            head.insert(1, '/* lbvc:web */')
        if self.uses_forms or any(ci.is_form for ci in self.classes.values()):
            head.insert(1, '/* lbvc:forms */')
        elif self.wingui:                       # the forms runtime on Linux alone (driver.uses_forms)
            head.insert(1, '/* lbvc:wingui */')
        if self.needs_db():
            head.insert(1, '/* lbvc:db */')
        # (Phase 67) MSMQ on Linux and Persistable classes in the program (or a component of it): the IPersistStream of
        # such an object, a message's Body, is the property stream of the forms runtime (driver.uses_forms)
        if 'msmq' in self.typelibs:
            head.insert(1, '/* lbvc:msmq */')
        if any(getattr(ci, 'persistable', False) for ci in self.classes.values()):
            head.insert(1, '/* lbvc:persist */')
        if self.uses_d3d11:
            head.insert(1, '/* lbvc:d3d11 */')
        if self.uses_com:
            head.insert(1, '/* lbvc:com */')
        base = self.app.get('dir') or os.getcwd()
        for lib in self.static_libs:              # the object files Declare names (driver.static_libs)
            p = lib if os.path.isabs(lib.replace('\\', '/')) else os.path.join(base, lib.replace('\\', '/'))
            head.insert(1, f'/* lbvc:link {os.path.normpath(p)} */')
        for s, cname in self.strings.items():
            units = unescape_bytes(s).encode('utf-16-le')
            vals = [str(int.from_bytes(units[i:i + 2], 'little')) for i in range(0, len(units), 2)]
            head.append(f"static const vb_wchar {cname}[] = {{{', '.join(vals + ['0'])}}};")
        if dx8_link:                             # (a reference that links the forms runtime and its hook of dx8vb.dll)
            head.append('const vb_class *(*vb_dx8_link)(void) = vb_dx8_class;')
        head.append('')
        head += self.res_code()
        head += self.types_code()
        return '\n'.join(head + self.protos + [''] + body + self.class_support + list(self.addressof.values())
                         + main) + '\n'

    def global_var(self, s, body):
        self.global_cnames.append(s.cname)
        self.global_types[s.cname] = (s.t, bool(s.array))
        if s.array:
            body.append(f"static vbarr {s.cname};")
            if s.fixed_dims:
                self.inits.extend(self.adim_code(f"&{s.cname}", s.t, s.fixed_dims, fixed=True,
                                                 fixlen=getattr(s, 'fixlen', None)))
        else:
            body.append(f"static {ctype(s.t)} {s.cname} = {zero(s.t)};")
            if is_udt(s.t):
                self.inits.append(f"U_{s.t[2:]}_init(&{s.cname});")
            if getattr(s, 'fixlen', None):
                self.inits.append(f"vb_sfix_init(&{s.cname}, {s.fixlen});")

    @property
    def ctx(self):
        """an ActiveX EXE with SingleUse classes: each of their objects a copy of the server of its own"""
        return self.component and self.ptype == 'oleexe' and any(
            ci.single_ast and ci.exposed for ci in self.classes.values())

    def ctx_code(self):
        """the globals of a copy of the server: swapped with a buffer when a call goes to an object of
        another copy; a new copy starts with them empty, the initialisations, and its Sub Main"""
        names = self.global_cnames + self.static_cnames
        out = ["static void LB_swap(void *p)", "{", "    char *b = (char *)p; unsigned long o = 0; (void)b; (void)o;"]
        for n in names:                          # byte by byte: the generated C needs no header for it
            out.append(f"    {{ char *g = (char *)&{n}; unsigned long i; for (i = 0; i < sizeof({n}); i++) "
                       f"{{ char t = g[i]; g[i] = b[o + i]; b[o + i] = t; }} o += sizeof({n}); }}")
        out.append("}")
        size = ' + '.join(f"sizeof({n})" for n in names) or '1'
        out.append(f"static unsigned long LB_size(void) {{ return (unsigned long)({size}); }}")
        out += ["static void LB_init(void)", "{"] + ['    ' + i for i in self.inits] + ["}"]
        main = self.component_main()
        out.append(f"static vb_ctxdef LB_CTX = {{ LB_size, LB_swap, LB_init, {main.cname if main else '0'}, 0 }};")
        return out

    def udoc_reset_code(self, restart):
        """Phase 56b: an ActiveX Document project that its container lets go between documents (VB6 in Internet
        Explorer: the DLL is unloaded when no document is left - VB-TESTS/DEV-56/b t5 -, the EXE ends): its module
        variables and Static locals freed (the Class_Terminate of the objects they hold), zeroed and initialised
        again; restart: the component's Sub Main runs again before its next object (component.c)"""
        names = self.global_cnames + self.static_cnames
        out = ["static void lbvc_udoc_reset(void)", "{"]
        for n in names:
            t, arr = self.global_types.get(n, (None, False))
            if arr:
                out.append(f"    vb_afree(&{n});")
            elif t is not None:
                c = udt_free_code(t, '&' + n)
                if c:
                    out.append('    ' + c)
        for n in names:                          # byte by byte, as LB_swap: the generated C needs no header for it
            out.append(f"    {{ char *g = (char *)&{n}; unsigned long i; for (i = 0; i < sizeof({n}); i++) g[i] = 0; }}")
        out += ['    ' + i for i in self.inits]
        if restart:
            out.append(f'    vb_component_restart("{c_utf8(self.project_name)}");')
        out.append("}")
        return out

    def component_main(self):
        st = self.startup.strip().strip('"').lower()
        if st != 'sub main':
            return None
        main = self.globals.get('main')
        if not (isinstance(main, Sym) and main.kind == 'proc'):
            main = next((self.mscopes[mk].get('main') for mk in self.mscopes
                         if isinstance(self.mscopes[mk].get('main'), Sym)), None)
        return main

    def adim_code(self, ref, t, bounds, fixed, fixlen=None):
        """C statements dimensioning the array at ref with constant bounds [(lo, hi)]"""
        out = []
        if is_udt(t):
            out.append(f"({ref})->udt = &UD_{t[2:]};")
        b = ', '.join(f"{lo}, {hi}" for lo, hi in bounds)
        out.append(f"vb_adim({ref}, sizeof({ctype(t)}), {akind(t)}, {1 if fixed else 0}, {len(bounds)}, {b});")
        if fixlen:                               # Dim a(9) As String * 8: each element is 8 characters
            out.append(f"vb_afix_init({ref}, {fixlen});")
        return out

    def static_label(self, it, params, cconv):
        """the name of the procedure in an object file, as a C string for __asm__: a __stdcall name of x86 is
        _Name@bytes (the bytes of its arguments), a C (cdecl) name is _Name for Microsoft's tools and mingw-w64, Name
        for tcc (LBX_CDECL of vbrt.h); on x64 and Linux the name as it is. An Alias with @ is the name itself."""
        name = it.alias
        m = re.fullmatch(r'_?([A-Za-z_$?][\w$?@]*?)@(\d+)', name)
        if m:                                  # Alias "_AddS@8": __stdcall with its bytes
            return f'LBX_STDCALL("{m.group(1)}", "{m.group(2)}")'
        if name.startswith('@') or name.startswith('?'):
            self.err(f"the procedure {name} of {it.lib}: only C (cdecl) and __stdcall procedures can be declared", it)
        if cconv:
            return f'LBX_CDECL "{name[1:] if name.startswith("_") else name}"'
        if name.startswith('_'):               # Alias "_Name": the C name of Microsoft's tools
            return f'LBX_CDECL "{name[1:]}"'
        nb = 0
        for p in params:                       # the bytes __stdcall takes off the stack (as dll.c pushes them)
            t = p.t if isinstance(p.t, str) else ''
            if p.byval and t in ('Double', 'Currency', 'Date', 'LongLong'):
                nb += 8
            elif p.byval and t == 'Variant':
                nb += 16
            else:
                nb += 4
        return f'LBX_STDCALL("{name}", "{nb}")'

    def oauto(self, ptr, t):
        """Dim x As New: made on first use (a class of a component: vb_oauto_comp, its context of COM+, Phase 40)"""
        if t.startswith('P:'):
            return f'vb_oauto_comp({ptr}, "{c_utf8(t[2:])}")'
        return f"vb_oauto({ptr}, {self.cls_ref(t)})"

    def ocast(self, c, to):
        """the object c as the class to: a class of a library of the runtime (ADODB, DAO ...) also takes an object of
        COM (vb_ocast_lib: MDAC's own Connection a VB6 host gives to Init(ByVal Conn As ADODB.Connection) of a
        class that Implements an interface such as IReportDriver of c_impl)"""
        r = self.cls_ref(to)
        return f"vb_ocast_lib({c}, {r})" if r.startswith('&vb_cls_') else f"vb_ocast({c}, {r})"

    def cls_ref(self, t):
        """C pointer to the vb_class of an object type (0 for Object)"""
        if t == 'Object':
            return '0'
        if t == 'O:collection' and 'collection' not in self.classes:
            return '&vb_cls_collection'
        if t in ('O:stdfont', 'O:stdpicture', 'O:propertybag') and t[2:] not in self.classes:
            return f"vbf_cls_{t[2:]}()"
        if t.startswith('O:scripting.'):
            return f"&vb_cls_{t[12:]}"
        if t.startswith('O:msxml.'):
            return f"&vb_cls_xml_{t[8:]}"
        if t.startswith('O:dao.'):
            return f"&vb_cls_dao_{t[6:]}"
        if t.startswith('O:adodb.'):
            return f"&vb_cls_ado_{t[8:]}"
        if t.startswith('O:adox.'):
            return f"&vb_cls_adox_{t[7:]}"
        if t.startswith('O:jro.'):
            return f"&vb_cls_jro_{t[6:]}"
        if t.startswith('O:rdo.'):
            return f"&vb_cls_rdo_{t[6:]}"
        if t.startswith('O:rds.'):
            return f"&vb_cls_rds_{t[6:]}"
        if t.startswith('O:msbind.'):
            return f"&vb_cls_{t[9:]}"
        if t.startswith('O:stdformat.'):
            return f"&vb_cls_{t[12:]}"
        if t.startswith('P:'):                  # a class of a component (Dim x As New Proj.Class)
            return f'vb_component_class("{c_utf8(t[2:])}")'
        if t.startswith('C:'):                  # a class of a type library (COM): made when first used
            clsid, _, name = t[2:].partition('|')
            own = own_coclass(clsid)
            if own:                             # DirectX7 of DxVBLib: the runtime's own (forms runtime, Phase 18)
                self.uses_forms = self.uses_forms or own_uses_forms(own)
                return f'{own}()'
            self.uses_com = True
            return f'vb_com_class("{clsid}", "{c_utf8(name)}")'
        return f"&CLS_{cident(t[2:])}"

    # ---------------------------------------------------------------- user-defined types
    def field_init(self, ref, f):
        """C statements setting up field f at ref (pointer to the field)"""
        if f.dims:
            return self.adim_code(ref, f.t, f.fixed_dims, fixed=True, fixlen=getattr(f, 'fixlen', None))
        if f.dims is not None and is_udt(f.t):
            return [f"({ref})->udt = &UD_{f.t[2:]};"]
        if is_udt(f.t):
            return [f"U_{f.t[2:]}_init({ref});"]
        if getattr(f, 'fixlen', None):
            return [f"vb_sfix_init({ref}, {f.fixlen});"]
        return []

    def field_free(self, ref, f):
        if f.dims is not None:
            return [f"vb_afree({ref});"]
        c = udt_free_code(f.t, ref)
        return [c] if c else []

    def field_copy(self, d, s, f):
        """copy field f from s to d (C lvalues)"""
        if f.dims is not None:
            return f"vb_acopy(&{d}, &{s});"
        t = f.t
        if t == 'String':
            return f"vb_sset(&{d}, {s});"
        if t == 'Variant':
            return f"vb_vset(&{d}, {s});"
        if is_obj(t):
            return f"vb_oset(&{d}, {s});"
        if is_udt(t):
            return f"U_{t[2:]}_copy(&{d}, &{s});"
        return f"{d} = {s};"

    def types_code(self):
        out = []
        for k in self.udt_order:
            out.append(f"typedef struct U_{k} U_{k};")
        for k in self.udt_order:
            it = self.udts[k]
            out.append(f"struct U_{k} {{")
            for f in it.fields:
                out.append(f"    {'vbarr' if f.dims is not None else ctype(f.t)} {f.cname};")
            out.append("};")
        for k in self.udt_order:
            out.append(f"static void U_{k}_init(void *p_); static void U_{k}_free(void *p_); "
                       f"static void U_{k}_copy(void *d_, const void *s_);")
            out.append(f"static const vb_udt UD_{k};")
        for k in self.udt_order:
            it = self.udts[k]
            fl = []
            for f in it.fields:
                arr = 0 if f.dims is None else (1 if f.fixed_dims else 2)
                fl.append(f"{{ {self.vbk(f.t, f.fixlen)}, {f.fixlen or 0}, VB_OFFSETOF(U_{k}, {f.cname}), {arr}, "
                          f"{'&UD_' + f.t[2:] if is_udt(f.t) else '0'} }}")
            out.append(f"static const vb_ufield UF_{k}[] = {{ {', '.join(fl)} }};")
            rn, fn = '0', '0'
            if getattr(it, 'public_obj', False):     # it can go in a Variant: its name, and the names of its fields
                rn, fn = f'"{c_utf8(it.rec_name)}"', f"UN_{k}"
                out.append(f"static const char *const UN_{k}[] = {{ "
                           f"{', '.join(chr(34) + c_utf8(f.name) + chr(34) for f in it.fields)} }};")
            out.append(f"static const vb_udt UD_{k} = {{ sizeof(U_{k}), U_{k}_init, U_{k}_free, U_{k}_copy, "
                       f"UF_{k}, {len(it.fields)}, {rn}, {fn} }};")
        for k in self.udt_order:
            it = self.udts[k]
            init = [c for f in it.fields for c in self.field_init(f"&p->{f.cname}", f)]
            free = [c for f in it.fields for c in self.field_free(f"&p->{f.cname}", f)]
            copy = [self.field_copy(f"d->{f.cname}", f"s->{f.cname}", f) for f in it.fields]
            out.append(f"static void U_{k}_init(void *p_) {{ U_{k} *p = (U_{k} *)p_; (void)p; {' '.join(init)} }}")
            out.append(f"static void U_{k}_free(void *p_) {{ U_{k} *p = (U_{k} *)p_; (void)p; {' '.join(free)} }}")
            out.append(f"static void U_{k}_copy(void *d_, const void *s_) {{ U_{k} *d = (U_{k} *)d_; "
                       f"const U_{k} *s = (const U_{k} *)s_; {' '.join(copy)} }}")
        # classes: instance structs and descriptors
        for key, ci in self.classes.items():
            k = cident(key)
            out.append(f"typedef struct C_{k} {{ vbobjh h;")
            for f in ci.fields:
                out.append(f"    {'vbarr' if f.array else ctype(f.t)} {f.cname};")
            out.append(f"}} C_{k};")
            out.append(f"static C_{k} D_{k};                   /* stands in for Nothing after error 91 */")
            slots = self.vt6_slots(ci) if ci.is_form else []
            if slots:                            # win32: the vtable of VB6 after the class (vt6_code)
                off = 0x7A4 if ci.is_uctl else 0x710 if ci.is_ppg else 0x6F8
                out.append("#if defined(_WIN32) && !defined(_WIN64)")
                out.append(f"typedef struct {{ vb_class c; char pad[{off} - sizeof(vb_class)]; void *vt[{len(slots) + 1}]; }} VTW_{k}_t;")
                out.append(f"static VTW_{k}_t VTW_{k};")
                out.append(f"#define CLS_{k} (VTW_{k}.c)")
                out.append("#else")
                out.append(f"static const vb_class CLS_{k};")
                out.append("#endif")
            else:
                out.append(f"static const vb_class CLS_{k};")
            if ci.is_form:
                out.append(f"static const vbf_formdef FD_{k};")
            if (ci.is_form and not ci.is_uctl and not ci.is_ppg) or ci.predeclared:
                out.append(f"static vbobj G_FORM_{k};           /* the default instance: {ci.name} */")
        out.append('')
        return out

    # ---------------------------------------------------------------- forms
    def frm_props(self, ci, ctl):
        """design-time properties of a control as C strings: name, "s<text>" / "n<number>" / "r<raw>" /
        "l<item>\\037<item>..." (List, ItemData from the .frx); BeginProperty blocks as Font.Name ..."""
        from .project.source import Property, PropertyBlock, FrxRef
        from .project.frx import FrxStore
        out = []
        ax = self.ax_clsid(ctl) if ctl is not ci.form_root and self.is_ax(ctl) else None
        if ctl is not ci.form_root and ctl.cls.lower() == 'shdocvwctl.webbrowser':
            ax = '{8856F961-340A-11D0-A96B-00C04FD705A2}'   # Windows: Internet Explorer's own (Linux: ours, libvbweb.so)
            self.uses_web = True
        ole = ctl is not ci.form_root and ctl.cls.lower() == 'vb.ole'   # its object: the bytes of the .frx
        wl = ctl is not ci.form_root and ctl.cls.lower().startswith('mswless.')   # Phase 29: MSWLESS.OCX
        from .project.fsutil import ci_path
        if ax:
            out.extend(['"_LbClsid"', f'"s{ax}"'])
            from .ocxlic import runtime_key    # a licensed control: its runtime licence key, as VB6's Make keeps it
            lic = runtime_key(ax)
            if lic:
                out.extend(['"_LbLicKey"', cstr_lit('s' + lic)])

        def frx_raw(it):
            """the bytes of a value of the .frx (an ActiveX control: IPersistPropertyBag / IPersistStreamInit)"""
            from .project.fsutil import ci_path
            v = it.value
            path = ci_path(os.path.join(ci.form_dir or '.', v.file))
            if not os.path.exists(path):
                return None
            key = (path, ci.form_enc)
            st = self.frx_cache.get(key)
            if st is None:
                offs = [x.value.offset for c in ci.form_root.walk() for x in c.items
                        if isinstance(x, Property) and isinstance(x.value, FrxRef) and x.value.file == v.file]
                st = self.frx_cache[key] = FrxStore.load(path, offs, encoding=ci.form_enc or 'cp1252')
            return 'b' + bytes(st.raw(v.offset)).hex()

        def frx_bytes(it):
            """a Byte array VB6 wrote into the .frx for a user control's WriteProperty: the size, 16 bytes, VT_UI1, the
            dimensions (1), the number of bytes, the lower bound, the bytes -> 'b' + their hex"""
            r = frx_raw(it)
            if r is None:
                return None
            d = bytes.fromhex(r[1:])
            if len(d) < 32 or d[4:20] != bytes.fromhex('0074e8b1f901d011b3de00a0c90f2731') or \
                    d[20:22] != b'\x11\x00' or d[22:24] != b'\x01\x00':
                return None
            n = int.from_bytes(d[24:28], 'little')
            if 32 + n > len(d):
                return None
            return 'b' + d[32:32 + n].hex()

        def value(it):
            v = it.value
            if isinstance(v, FrxRef):
                from .project.fsutil import ci_path
                path = ci_path(os.path.join(ci.form_dir or '.', v.file))
                if not os.path.exists(path):
                    return None
                key = (path, ci.form_enc)
                st = self.frx_cache.get(key)
                if st is None:
                    offs = [x.value.offset for c in ci.form_root.walk() for x in c.items
                            if isinstance(x, Property) and isinstance(x.value, FrxRef) and x.value.file == v.file]
                    st = self.frx_cache[key] = FrxStore.load(path, offs, encoding=ci.form_enc or 'cp1252')
                d = st.decode(it.name, v)
                if isinstance(d, list):
                    return 'l' + '\037'.join(str(x) for x in d)
                if isinstance(d, str):
                    return 's' + d
                if isinstance(d, tuple) and len(d) == 2 and d[1]:
                    return 'x' + d[1].hex()     # a picture: its file (BMP, ICO, GIF, JPG ...) in hex
                if isinstance(d, (bytes, bytearray)) and it.name.lower() == 'bindings':
                    return 'x' + bytes(d).hex()   # the data binding of an .ocx control (MSFlexGrid)
                return None
            if isinstance(v, str) and it.raw_value is not None and it.raw_value.strip().startswith('"'):
                return 's' + v
            if isinstance(v, (int, float)) and not isinstance(v, bool):
                return 'n' + (repr(v) if isinstance(v, float) else str(v))
            return 'r' + str(v)

        def blob(it):
            """the OleObjectBlob of a DBGrid (project/oleblob.py) or of an MSChart (project/chartblob.py): its
            design-time properties"""
            from .project.oleblob import decode as grid_decode
            from .project import chartblob
            from .project.fsutil import ci_path
            v = it.value
            path = ci_path(os.path.join(ci.form_dir or '.', v.file))
            if not os.path.exists(path):
                return
            key = (path, ci.form_enc)
            st = self.frx_cache.get(key)
            if st is None:
                offs = [x.value.offset for c in ci.form_root.walk() for x in c.items
                        if isinstance(x, Property) and isinstance(x.value, FrxRef) and x.value.file == v.file]
                st = self.frx_cache[key] = FrxStore.load(path, offs, encoding=ci.form_enc or 'cp1252')
            data = st.raw(v.offset)
            if chartblob.is_chart_blob(data):
                try:
                    items = chartblob.decode(data)
                except chartblob.ChartError:
                    items = []                  # a chart we cannot read: the defaults
            else:
                items = grid_decode(data)
            for k, x in items:
                if isinstance(x, bool):
                    val = 'n' + ('-1' if x else '0')
                elif isinstance(x, str):
                    val = 's' + x
                elif isinstance(x, float):
                    val = 'n' + repr(x)
                else:
                    val = 'n' + str(x)
                out.extend([f'"{c_utf8(k)}"', f'"{c_utf8(val)}"'])

        uc = ctl is not ci.form_root and ctl.cls.lower() in getattr(self, 'uctl_names', ())
        std = ('{0BE35203-8F91-11CE-9DE3-00AA004BB851}', '{0BE35204-8F91-11CE-9DE3-00AA004BB851}')

        def walk(items, prefix):
            for it in items:
                if isinstance(it, PropertyBlock):
                    g = (it.guid or '').strip()
                    g = (g if g.startswith('{') else '{' + g + '}').upper() if g else ''
                    if g and (ax or (uc and g not in std)):
                        # an object of the control (StdFont ...; of a user control: a Persistable class, Phase 24):
                        # its CLSID, then its properties
                        out.extend([f'"{c_utf8(prefix + it.name)}"', f'"c{g}"'])
                    walk(it.items, prefix + it.name + '.')
                elif (ax or ole) and isinstance(it, Property) and isinstance(it.value, FrxRef) and \
                        (it.name.lower() == 'oleobjectblob' or value(it) is None):
                    val = frx_raw(it)
                    if val is not None:
                        out.extend([f'"{c_utf8(prefix + it.name)}"', f'"{val}"'])
                elif isinstance(it, Property) and it.name.lower() == 'oleobjectblob' and isinstance(it.value, FrxRef):
                    blob(it)
                elif isinstance(it, Property) and it.name.lower() == 'buddyproperty' and not prefix:
                    out.extend(['"BuddyProperty"', f'"s{c_utf8(buddy_property(it))}"'])
                elif isinstance(it, Property):
                    val = None
                    if isinstance(it.value, FrxRef) and ctl is not ci.form_root:
                        val = frx_bytes(it)     # a Byte array of a user control's PropertyBag (Krool's InitPanels =
                                                # "MainForm.frx":0000: the Contents of a bag - error 13 before; its
                                                # Text = "MainForm.frx":0F5C: StrToVar's bytes, not a String)
                    if val is None:
                        val = value(it)
                    if val is not None:
                        out.extend([f'"{c_utf8(prefix + it.name)}"', f'"{c_utf8(val)}"'])
                    if val is not None and wl and it.name.lower() == 'list' and isinstance(it.value, FrxRef):
                        # the List of a WLList / WLCombo keeps the ItemData of its items (frx.py WL_LIST_GUID)
                        st = self.frx_cache.get((ci_path(os.path.join(ci.form_dir or '.', it.value.file)), ci.form_enc))
                        if st is not None and st.is_wl_list(it.value.offset):
                            items = st.wl_list(it.value.offset)
                            out.extend(['"ItemData"', f'"{c_utf8("l" + chr(31).join(str(v) for _, v in items))}"'])

        def buddy_property(it):
            """BuddyProperty of an UpDown: the DISPID VB6 writes -> the name of the property of the buddy ("" the
            default property)"""
            v = it.value
            try:
                n = int(str(v).strip())
            except (TypeError, ValueError):
                return str(v or "")
            if n == 0:
                return ""
            from .symbols import prop_dispids
            name = str(ctl.get("BuddyControl") or "").split("(")[0].strip().lower()
            b = next((x for x in ci.form_root.walk() if x.name.lower() == name), None)
            if b is None:
                return ""
            return next((k for k, d in prop_dispids(b.cls).items() if d == n), "")
        walk(ctl.items, '')
        return out

    def form_def(self, ci, th):
        k = cident(ci.mk)
        sup = self.class_support
        root = ci.form_root
        ctls = [c for c in root.walk() if c is not root]
        pos = {id(c): i for i, c in enumerate(ctls)}
        sup.append(f"static const char *const FP_{k}[] = {{ {', '.join(self.frm_props(ci, root) + ['0'])} }};")
        rows = []
        for i, c in enumerate(ctls):
            sup.append(f"static const char *const CP_{k}_{i}[] = {{ {', '.join(self.frm_props(ci, c) + ['0'])} }};")
            parent = pos.get(id(c.parent), -1) if c.parent is not None else -1
            rows.append(f'{{ "{c_utf8(c.cls)}", "{c_utf8(c.name)}", {c.index if c.index is not None else -1}, '
                        f'{parent}, CP_{k}_{i} }}')
        sup.append(f"static const vbf_ctldef CD_{k}[] = {{ {', '.join(rows) or '{ 0, 0, 0, 0, 0 }'} }};")
        # event procedures: Form_Load, Command1_Click ...
        evs = []
        for low, m in ci.members.items():
            if m.kind != 'proc' or m.pkind != 'sub' or '_' not in low:
                continue
            obj = low.rsplit('_', 1)[0]
            if obj == ('mdiform' if ci.is_mdi else 'userdocument' if ci.is_udoc else 'usercontrol' if ci.is_uctl else
                       'propertypage' if ci.is_ppg else 'form') \
                    or obj in ci.controls:
                evs.append((low, th.proc(m)))
        tbl = ', '.join(f'{{ "{c_utf8(n)}", VBM_METHOD, {fn} }}' for n, fn in evs) or '{ 0, 0, 0 }'
        sup.append(f"static const vb_member EV_{k}[] = {{ {tbl} }};")
        for f in ci.fields:                     # WithEvents variables of controls: event name -> handler
            if getattr(f, 'wev_ctl', False):
                rows = [f'{{ "{c_utf8(n)}", VBM_METHOD, {th.proc(m)} }}' for n, m in f.wev_handlers] + \
                    [self.com_events_end(f, f"{k}_{f.cname}", sup)]
                sup.append(f"static const vb_member HT_{k}_{f.cname}_m[{len(rows)}] = {{ {', '.join(rows)} }};")
        sup.append(f'static const vbf_formdef FD_{k} = {{ "{c_utf8(ci.name)}", FP_{k}, {len(ctls)}, CD_{k}, EV_{k}, {len(evs)}, {1 if ci.is_mdi else 4 if ci.is_udoc else 2 if ci.is_uctl else 3 if ci.is_ppg else 0} }};')

    # ---------------------------------------------------------------- classes
    def class_code(self, key):
        ci = self.classes[key]
        k = cident(key)
        out = self.class_support
        fld = lambda f: f"&((C_{k} *)o)->{f.cname}"
        init = []
        for f in ci.fields:
            if f.array:
                if f.fixed_dims:
                    init += self.adim_code(fld(f), f.t, f.fixed_dims, fixed=True, fixlen=getattr(f, 'fixlen', None))
                elif is_udt(f.t):
                    init.append(f"({fld(f)})->udt = &UD_{f.t[2:]};")
            elif is_udt(f.t):
                init.append(f"U_{f.t[2:]}_init({fld(f)});")
            elif getattr(f, 'fixlen', None):
                init.append(f"vb_sfix_init({fld(f)}, {f.fixlen});")
        if ci.init:
            init.append(f"{ci.init.cname}(o);")
        if self.ctx and not ci.is_form:          # the object belongs to a copy of the server
            single = 1 if ci.single_ast and ci.exposed else 0
            init = [f"void *lb_sv = vb_ctx_begin(o, &LB_CTX, {single});"] + init + ["vb_ctx_end(&LB_CTX, lb_sv);"]
        out.append(f"static void CI_{k}(vbobj o) {{ {' '.join(init)} }}")
        if ci.term:
            if self.ctx and not ci.is_form:
                out.append(f"static void CT_{k}(vbobj o) {{ void *lb_sv = vb_ctx_enter(o, &LB_CTX); {ci.term.cname}(o); "
                           f"vb_ctx_end(&LB_CTX, lb_sv); }}")
            else:
                out.append(f"static void CT_{k}(vbobj o) {{ {ci.term.cname}(o); }}")
        clear = [f"vbf_form_clear(o);"] if ci.is_form else []
        for f in ci.fields:
            if getattr(f, 'withevents', False):
                clear.append(f"vb_wev_set(o, {fld(f)}, 0, 0);")
            elif f.array:
                clear.append(f"vb_afree({fld(f)});")
            else:
                c = udt_free_code(f.t, fld(f))
                if c:
                    clear.append(c)
        out.append(f"static void CC_{k}(vbobj o) {{ {' '.join(clear)} }}")
        # late binding: one thunk per public member
        members = []
        th = ThunkGen(self, ci)
        if not ci.is_form:                       # WithEvents variables of controls, forms, ADO objects: event name -> handler
            for f in ci.fields:
                if getattr(f, 'wev_ctl', False):
                    rows = [f'{{ "{c_utf8(n)}", VBM_METHOD, {th.proc(m)} }}' for n, m in f.wev_handlers] + \
                        [self.com_events_end(f, f"{k}_{f.cname}", out)]
                    out.append(f"static const vb_member HT_{k}_{f.cname}_m[{len(rows)}] = {{ {', '.join(rows)} }};")
        for low, m in ci.members.items():
            if m.kind == 'var':
                if not m.public:
                    continue
                members.append((low, 'VBM_GET', th.field(m, 'get'), self.minfo(m.name, [], m.t)))
                members.append((low, 'VBM_SET' if is_obj(m.t) else 'VBM_LET', th.field(m, 'set' if is_obj(m.t) else 'let'),
                                self.minfo(m.name, [m], None)))
                if m.t == 'Variant':
                    members.append((low, 'VBM_SET', th.field(m, 'set'), self.minfo(m.name, [m], None)))
            elif m.kind == 'proc':
                if not m.public or (is_udt(m.rt or '') and not self.rec_ok(m.rt)):   # a Public Type: a Variant
                    continue
                members.append((low, 'VBM_METHOD', th.proc(m), self.minfo(m.name, m.params, m.rt)))
            elif m.kind == 'prop':
                for slot, kind in (('get', 'VBM_GET'), ('let', 'VBM_LET'), ('set', 'VBM_SET')):
                    p = getattr(m, slot)
                    if p is not None and p.public and not (is_udt(p.rt or '') and not self.rec_ok(p.rt)):
                        members.append((low, kind, th.proc(p), self.minfo(p.name, p.params, p.rt if slot == 'get' else None)))
        # a data source (DataSourceBehavior = vbDataSource): its GetDataMember, for the runtime's binders
        gdm = ci.members.get('class_getdatamember') or ci.members.get('usercontrol_getdatamember')
        if gdm is not None and gdm.kind == 'proc':
            members.append(('lb_getdatamember', 'VBM_METHOD', th.proc(gdm)))
            # DataMembers / DataMemberChanged of a class that is a data source: the runtime's (object.c)
            if not ci.is_uctl and 'datamembers' not in ci.members:
                members.append(('datamembers', 'VBM_GET', 'vb_ds_datamembers'))
            if not ci.is_uctl and 'datamemberchanged' not in ci.members:
                members.append(('datamemberchanged', 'VBM_METHOD', 'vb_ds_datamemberchanged'))
        # Implements: the implementations by "<interface>.<member>", for interface calls of other programs
        for ik, _ in ci.implements:
            iface = self.classes[ik]
            for low, m in iface.members.items():
                slots = [('proc', m)] if m.kind == 'proc' else \
                    [(sl, getattr(m, sl)) for sl in ('get', 'let', 'set') if getattr(m, sl, None) is not None] if m.kind == 'prop' else []
                for sl, p in slots:
                    ip = next((x for kk, x in getattr(p, 'impls', []) if kk == key), None)
                    if ip is None or not p.public or is_udt(ip.rt or ''):
                        continue
                    kd = {'proc': 'VBM_METHOD', 'get': 'VBM_GET', 'let': 'VBM_LET', 'set': 'VBM_SET'}[sl]
                    members.append((f"{iface.name.lower()}.{low}", kd, th.proc(ip)))
        # the data-bound properties: entries of no kind ("lb_bind:<Name>"), for the DataRepeater (ocx_drep.inc)
        for b in getattr(ci, 'bindable', []):
            if b.lower() in ci.members:
                members.append((f"lb_bind:{b}", '0', '0'))
        # (the name as written, the parameters, Optional ones among them, the VarType of the value: TLI's MemberInfo)
        tbl = ', '.join(f'{{ "{c_utf8(x[0])}", {x[1]}, {x[2]}' + (f', {x[3]}' if len(x) > 3 else '') + ' }'
                        for x in members) or '{ 0, 0, 0 }'
        out.append(f"static const vb_member MB_{k}[] = {{ {tbl} }};")
        dm = f'"{c_utf8(ci.defmember)}"' if ci.defmember else '0'
        ifl = '0'
        if ci.implements:
            out.append(f"static const vb_class *const IFL_{k}[] = {{ "
                       f"{', '.join('&CLS_' + cident(i) for i, _ in ci.implements)}, 0 }};")
            ifl = f"IFL_{k}"
        form = ', 0, 0'
        if ci.is_form:
            self.form_def(ci, th)
            form = f', vbf_form_member, &FD_{k}'
        em = getattr(ci, 'enummember', None)
        form += f', "{c_utf8(em)}"' if em else ', 0'
        form += f', "{c_utf8(ci.progid)}"' if ci.progid else ', 0'
        cm = (getattr(self, 'com_model', None) and self.com_model.by_key.get(key))
        own = self.own_vtable(cm, k, th, out) if cm else []     # the COM server: its _Class (Phase 21)
        for ik, _ in (ci.implements if cm else []):            # and _IFace of the interfaces of the project it Implements
            icm = self.com_model.by_key.get(ik)
            if icm is not None:
                own += self.own_vtable(icm, k, th, out, tag=f"impl_{cident(ik)}", impl=ci)
        if ci.com_impls or own:                  # Implements Lib.IFace: the vtables COM calls
            # (its errors name the class's own file: the last module compiled was named before - a real project
            # gave a Public declaration of another module for an Implements of a class; c_implerr)
            saved_file = self.cur_mod_file
            self.cur_mod_file = dict((m.lower(), a.file) for m, a in self.modules).get(key, saved_file)
            try:
                form += f', {self.com_vtables(ci, k, th, out, own)}'
            finally:
                self.cur_mod_file = saved_file
        if ci.persistable:                       # Phase 24: its CLSID and events for PropertyBag
            if not (ci.com_impls or own):
                form += ', 0'
            cb = ', '.join(f'0x{x:02x}' for x in self.persist_clsid(ci, cm))
            ev = [th.proc(m) if m is not None else '0' for m in (ci.initprops, ci.readprops, ci.writeprops)]
            out.append(f"static const vb_persist PS_{k} = {{ {{ {cb} }}, {ev[0]}, {ev[1]}, {ev[2]} }};")
            form += f', &PS_{k}'
        init = (f'{{ "{c_utf8(ci.name)}", sizeof(C_{k}), CI_{k}, '
                f'{"CT_" + k if ci.term else "0"}, CC_{k}, MB_{k}, {len(members)}, {dm}, 0, 0, {ifl}{form} }}')
        slots = self.vt6_slots(ci)
        if slots:
            n = len(slots)
            out.append("#if defined(_WIN32) && !defined(_WIN64)")
            out.extend(self.vt6_code(ci, k, slots, 32))
            if ci.is_form:                       # (the vtable after the class: [ObjPtr] + &H6F8 / &H7A4 / &H710)
                off = 0x7A4 if ci.is_uctl else 0x710 if ci.is_ppg else 0x6F8
                out.append(f"static VTW_{k}_t VTW_{k} = {{ {init} }};")
                out.append(f"_Static_assert(__builtin_offsetof(VTW_{k}_t, vt) == {off}, \"the vtable of VB6 at its offset\");")
                out.append(f"__attribute__((constructor)) static void VTI_{k}(void) "
                           f"{{ vb_vt6_fill(VTW_{k}.vt, VTFN_{k}, VTFA_{k}, {n}); VTFOI_{k}(); "
                           f"vb_vt6_info(&CLS_{k}, VTW_{k}.vt, VTFN_{k}, VTFM_{k}, VTFS_{k}, VTFO_{k}, {n}, {off // 4}); }}")
            else:                                # a class (Phase 59): the vtable of the runtime (winui.c)
                out.append(f'static const vb_class CLS_{k} = {init};')
                out.append(f"__attribute__((constructor)) static void VTI_{k}(void) "
                           f"{{ VTFOI_{k}(); vb_vt6_info(&CLS_{k}, vb_vt6_class32(&CLS_{k}, VTFN_{k}, VTFA_{k}, {n}), VTFN_{k}, "
                           f"VTFM_{k}, VTFS_{k}, VTFO_{k}, {n}, 7); }}")
            out.append("#else")                  # Linux (Phase 20.19.3) and 64-bit Windows (Phase 59): called by the runtime
            out.extend(self.vt6_code(ci, k, slots, 64))
            out.append(f'static const vb_class CLS_{k} = {init};')
            kind = 1 if ci.is_uctl else 2 if ci.is_ppg else 0 if ci.is_form else 3
            out.append(f"__attribute__((constructor)) static void VTLI_{k}(void) "
                       f"{{ vb_vt6_register(&CLS_{k}, VTLN_{k}, VTLA_{k}, {n}, {kind}); VTLOI_{k}(); "
                       f"vb_vt6_info(&CLS_{k}, 0, VTLN_{k}, VTLM_{k}, VTLS_{k}, VTLO_{k}, {n}, "
                       f"{(0x7A4 if ci.is_uctl else 0x710 if ci.is_ppg else 0x6F8) // 4 if ci.is_form else 7}); }}")
            out.append("#endif")
        else:
            out.append(f'static const vb_class CLS_{k} = {init};')
        if ci.persistable and ci.exposed:        # (a Private one is written, but not made by ReadProperty: 713 as VB6)
            out.append(f"__attribute__((constructor)) static void PSR_{k}(void) {{ vb_persist_register(&CLS_{k}); }}")
        if not ci.progid:                       # a private class (a Standard EXE's, Instancing Private, a form): its
            # objects cannot leave the program - RegisterActiveObject gives 0x800A0062 as VB6 (oracle DEV-22/apis)
            out.append(f"__attribute__((constructor)) static void PV_{k}(void) {{ vb_class_private(&CLS_{k}); }}")
        out.append('')

    def udoc_guid(self, key):
        """Phase 56: the CLSID of a user document (the one its .vbd names): the COM server's on Windows, else the
        compatible component's, else one of its own that stays the same from build to build"""
        import uuid
        ci = self.classes[key]
        cm = getattr(self, 'com_model', None) and self.com_model.by_key.get(key)
        g = getattr(cm, 'clsid', None) if cm else None
        if g:
            return '{' + str(g).strip('{}').upper() + '}'
        b = self.persist_clsid(ci, None) if not getattr(self, '_udoc_own', False) else None
        if b is None or ci.progid is None:
            b = uuid.uuid5(uuid.NAMESPACE_URL, f"linbasic:userdocument:{self.project_name}.{ci.name}".lower()).bytes_le
        else:
            own = uuid.uuid5(uuid.NAMESPACE_URL, f"linbasic:persistable:{ci.progid}".lower()).bytes_le
            if b == own:                        # not a compatible component's: the document's own
                b = uuid.uuid5(uuid.NAMESPACE_URL, f"linbasic:userdocument:{self.project_name}.{ci.name}".lower()).bytes_le
        return '{' + str(uuid.UUID(bytes_le=b)).upper() + '}'

    def udoc_guids(self):
        """[(name, CLSID)] of the user documents (the .vbd files Make writes)"""
        return [(ci.name, self.udoc_guid(k)) for k, ci in self.classes.items() if ci.is_udoc]

    def persist_clsid(self, ci, cm=None):
        """the 16 bytes of the CLSID of a Persistable class in PropertyBag.Contents: the COM server's, the compatible
        component's (CompatibleEXE32 of the .vbp: a VB6 component or its type library - the same bytes as VB6), else
        one of its own that stays the same from build to build (VB6 makes a new one each time)"""
        import uuid
        g = getattr(cm, 'clsid', None) if cm is not None else None
        if not g and ci.exposed and not getattr(ci, 'comp', None):
            if not hasattr(self, '_persist_compat'):
                self._persist_compat = {}
                pr = getattr(self, 'vbp_project', None)
                if pr is not None:
                    try:
                        from .comsrv import compat_guids
                        self._persist_compat = compat_guids(pr)[2] or {}
                    except Exception:           # noqa: BLE001 - no compatible component: its own
                        self._persist_compat = {}
            g = self._persist_compat.get(ci.name.lower())
        if g:
            try:
                return uuid.UUID(g.strip('{}')).bytes_le
            except ValueError:
                pass
        owner = ci.progid.split('.')[0] if ci.progid else self.project_name
        return uuid.uuid5(uuid.NAMESPACE_URL, f"linbasic:persistable:{owner}.{ci.name}".lower()).bytes_le

    def vt6_slots(self, ci):
        """the slots of the vtable of VB6 of a form / user control (win32: Phase 20.17) and of a class (Phase 59), in
        VB6's order (oracle VB-TESTS/DEV-59/vt59): the Public variables (a Long, String ... two slots: Get, Let; an
        Object or a Variant three: Get, Let, Set), the Public procedures - each Property Get / Let / Set one, in the
        order of the source -, then the other procedures (Private, Friend, the events of the class or form) in the
        order of the source. Each: (kind, Sym, accessor) - ('var', field, 'get' | 'let' | 'set') or ('proc', Sym, None).
        For the self-subclassers of Paul Caton / LaVolpe (a form's slots at &H6F8 / &H7A4) and wqweto's MST
        (InitAddressOfMethod: the slot of a method, which his thunks call with the object, the arguments and the
        address of the result)"""
        if getattr(ci, 'mk', None) is None or getattr(ci, 'comp', None) is not None:
            return []
        if hasattr(ci, '_vt6'):
            return ci._vt6
        pub, priv, procs = [], [], []
        for low, m in ci.members.items():
            if getattr(m, 'dll', False) or getattr(m, 'is_event', False):   # (a Declare, an Event: no slot)
                continue
            if m.kind == 'var':
                if m.public and not getattr(m, 'array', False):
                    acc = ('get', 'let', 'set') if (is_obj(m.t) or m.t == 'Variant') else ('get', 'let')
                    pub += [('var', m, a) for a in acc]
            elif m.kind == 'proc':
                procs.append(m)
            elif m.kind == 'prop':
                for slot in ('get', 'let', 'set'):
                    q = getattr(m, slot, None)
                    if q is not None:
                        procs.append(q)
        line = lambda q: (getattr(getattr(q, 'node', None), 'line', 0) or 0)
        procs.sort(key=line)                     # (each Property Get / Let / Set where it is in the source)
        for q in procs:
            (pub if q.public and not getattr(q, 'friend', False) else priv).append(('proc', q, None))
        if not ci.is_form and not (pub or priv):
            return []
        ci._vt6 = pub + priv
        return ci._vt6

    def vt6_names(self, slots):
        """the member of each slot: "g:name" / "l:" / "s:" (a variable or a property), "m:name" (a procedure) - the
        runtime finds InitAddressOfMethod's member by it (dll.c vb_mst_member)"""
        out = []
        for kind, m, acc in slots:
            if kind == 'var':
                out.append(f"{acc[0]}:{m.name.lower()}")
            else:
                pk = getattr(m, 'pkind', 'sub')
                c = {'property get': 'g', 'property let': 'l', 'property set': 's'}.get(pk, 'm')
                out.append(f"{c}:{m.name.lower()}")
        return out

    def vt6_code(self, ci, k, slots, bits=32):
        """the procedures of the slots: vb_cbfn (argc, argv: the object, then the arguments as VB6 passes them - a
        pointer for ByRef -, the address of the result of a Function), which call the procedure and give its error as
        VB6's HRESULT (0x800A0000 | number; Err keeps it). bits 32 (win32: the words of the stack, a Double in two;
        vb_vt6_fill makes each slot a real procedure that starts with a jmp, the signature GetAddressOfEx looks for) or
        64 (Linux and 64-bit Windows: one vb_i64 per word of VB6's stack, a pointer real - the runtime makes them from
        the program's numbers, dll.c vt6_call; a Double's 8 bytes in the first of its two). VTSG_<k>: the words of each
        slot for that: i a value, d/D and c/C the two words of a Double / Currency, s a String ByVal (vbs *), v/V a
        Variant ByVal (vbvar * in the first of four), o an object ByVal, p a pointer (ByRef, the result), x a pointer
        the slot does not take (E_NOTIMPL: a Type, ParamArray)"""
        A = 'vb_i32' if bits == 32 else 'vb_i64'
        P = 'unsigned long' if bits == 32 else 'vb_i64'
        tag = 'VTF' if bits == 32 else 'VTL'
        simple = ('vb_i32', 'vb_i16', 'vb_u8', 'vb_bool')
        out, fns, nas, sigs = [], [], [], []
        ptr = lambda n, t: f"(({t} *)({P})argv[{n}])"

        def slot_fn(i, body, n, sig, ok=True):
            fn = f"{tag}_{k}_{i}"
            fns.append(fn)
            nas.append(n)
            sigs.append(sig)
            if not ok:
                out.append(f"static vb_i32 {fn}(vb_i32 argc, {A} *argv) {{ (void)argc; (void)argv; return (vb_i32)0x80004001; }}")
            else:
                out.append(f"static vb_i32 {fn}(vb_i32 argc, {A} *argv) {{ vbobj o = (vbobj)({P})argv[0]; "
                           f"vb_i32 m = vb_mark(); (void)argc; (void)o; {body} vb_i32 hr = vb_vt6_hr(); vb_release(m); return hr; }}")

        def take(t, n):
            """a ByVal argument of type t at word n: (C expression, words, signature, ok)"""
            if is_obj(t):
                return f"(vbobj)({P})argv[{n}]", 1, 'o', True
            if t == 'String':
                return f"(*{ptr(n, 'vbs')})", 1, 's', True
            if t == 'Variant':
                return f"(*{ptr(n, 'vbvar')})", 4, 'vVVV', True
            try:
                ct = ctype(t)
            except Exception:
                return '0', 1, 'x', False
            if ct in ('double', 'vb_date', 'vb_cy'):
                return f"vt6_{'cy' if ct == 'vb_cy' else 'dbl'}(&argv[{n}])", 2, 'cC' if ct == 'vb_cy' else 'dD', True
            if ct == 'float':
                return f"vt6_flt(&argv[{n}])", 1, 'i', True
            if ct in simple:
                return f"({ct})argv[{n}]", 1, 'i', True
            return '0', 1, 'x', False

        def put(t, n, val):
            """the value val of type t into the result at the pointer of word n"""
            if is_obj(t):
                return f"{{ vbobj r = {val}; vb_oaddref(r); *{ptr(n, 'vbobj')} = r; }}"
            if t == 'String':
                return f"vb_sset({ptr(n, 'vbs')}, {val});"
            if t == 'Variant':
                return f"vb_vset({ptr(n, 'vbvar')}, {val});"
            ct = ctype(t)
            return f"*{ptr(n, ct)} = {val};"

        for i, (kind, m, acc) in enumerate(slots):
            if kind == 'var':
                fld = f"((C_{k} *)o)->{m.cname}"
                t = m.t
                if is_udt(t) or getattr(m, 'fixlen', None):
                    slot_fn(i, '', 2, 'x', ok=False)
                elif acc == 'get':
                    try:
                        slot_fn(i, put(t, 1, fld), 2, 'p')
                    except Exception:
                        slot_fn(i, '', 2, 'x', ok=False)
                elif acc == 'set':
                    if is_obj(t):
                        slot_fn(i, f"vb_oset(&{fld}, (vbobj)({P})argv[1]);", 2, 'o')
                    else:                         # (a Variant)
                        slot_fn(i, f"vb_vset(&{fld}, vb_v_obj((vbobj)({P})argv[1]));", 2, 'o')
                elif is_obj(t):                   # (Let of an Object variable: its default property - not done)
                    slot_fn(i, '', 2, 'x', ok=False)
                elif t == 'Variant':              # (Let of a Variant: the VARIANT by its address - the oracle)
                    slot_fn(i, f"vb_vset(&{fld}, *{ptr(1, 'vbvar')});", 2, 'p')
                else:
                    expr, w, sg, ok = take(t, 1)
                    body = f"vb_sset(&{fld}, {expr});" if t == 'String' else f"{fld} = {expr};"
                    slot_fn(i, body, 1 + w, sg, ok)
                continue
            m = ci.dispatch.get(m.cname, m)
            n, args, ok, sig = 1, ['o'], True, ''
            for q in m.params:
                if getattr(q, 'paramarray', False) or (q.byval and is_udt(q.t)):
                    ok = False; n += 1; sig += 'x'; continue
                if not q.byval or q.array:
                    if is_udt(q.t) and not q.array:
                        ok = False; n += 1; sig += 'x'; continue
                    try:
                        ct = 'vbarr' if q.array else ctype(q.t)
                    except Exception:
                        ok = False; n += 1; sig += 'x'; continue
                    args.append(ptr(n, ct))
                    n += 1; sig += 'p'; continue
                expr, w, sg, good = take(q.t, n)
                ok = ok and good
                args.append(expr)
                n += w; sig += sg
            call = f"{m.cname}({', '.join(args)})"
            rt = m.rt
            if rt and getattr(m, 'pkind', '') in ('function', 'property get'):
                if is_udt(rt) or rt.startswith('A:'):
                    ok = False; body = ''
                else:
                    try:
                        body = put(rt, n, call)
                    except Exception:
                        ok = False; body = ''
                n += 1; sig += 'p'
            else:
                body = f"{call};"
            slot_fn(i, body, n, sig, ok)
        out.append(f"static const vb_cbfn{'' if bits == 32 else '64'} {tag}N_{k}[] = {{ {', '.join(fns)} }};")
        out.append(f"static const unsigned char {tag}A_{k}[] = {{ {', '.join(str(x) for x in nas)} }};")
        out.append(f"static const char *const {tag}S_{k}[] = {{ {', '.join(chr(34) + s + chr(34) for s in sigs)} }};")
        nm = self.vt6_names(slots)
        out.append(f"static const char *const {tag}M_{k}[] = {{ {', '.join(chr(34) + c_utf8(s) + chr(34) for s in nm)} }};")
        # the offsets of the fields of the Public variables (p.Var on InitAddressOfMethod's object: dll.c vb_mst_fields)
        offs = [f"{tag}O_{k}[{i}] = (int)((char *)&z.{m.cname} - (char *)&z);" for i, (kind, m, acc) in enumerate(slots)
                if kind == 'var' and acc == 'get']
        out.append(f"static int {tag}O_{k}[{len(slots)}];")
        out.append(f"static void {tag}OI_{k}(void) {{ C_{k} z; for (int i = 0; i < {len(slots)}; i++) {tag}O_{k}[i] = -1; "
                   f"{' '.join(offs)} }}")
        return out

    @property
    def reg_name(self):
        """the C function a component registers itself with"""
        return f"lbvc_comp_{cident(self.project_name)}"

    def debug_init(self, component=False):
        """the start of the debugger of the IDE (lbvc --debug): the modules, the global variables, the kinds of the
        modules (Break in Class Module), then vb_dbg_init (VBRT_DEBUG: the IDE's socket / pipe); a component in a
        program (component): vb_dbg_component, its modules after the program's"""
        names = ', '.join(f'"{c_utf8(m)}"' for m, _ in self.modules)
        rows = []
        for mname, _ in self.modules:
            for s in self.mscopes[mname.lower()].values():
                if s.kind == 'var' and s.storage == 'global' and s.t is not None:
                    vt = (f"VT_ARRAY | {36 if is_udt(s.t) else vt_of(s.t)}" if s.array else
                          "36" if is_udt(s.t) else "VT_DISPATCH" if is_obj(s.t) else vt_of(s.t))
                    rows.append(f'{{"{c_utf8(s.name)}", {vt}, (void *)&{s.cname}}}')
        for key, ci in self.classes.items():
            if ci.is_form and not ci.is_uctl:
                rows.append(f'{{"{c_utf8(ci.name)}", VT_DISPATCH, (void *)&G_FORM_{cident(key)}}}')
        kinds = ''
        for mname, _ in self.modules:         # Break in Class Module / on Unhandled Errors: the class modules
            ci = self.classes.get(mname.lower())
            kinds += 'M' if ci is None else 'U' if ci.is_uctl else 'F' if ci.is_form else 'C'
        dbg = [f'    static const char *const vb_dbg_mods[] = {{ {names} }};',
               f'    static const vb_dbgvar vb_dbg_g[] = {{ {", ".join(rows) or "{0, 0, 0}"} }};']
        if component:
            return dbg + [f'    vb_dbg_component("{c_utf8(self.project_name)}", vb_dbg_mods, {len(self.modules)}, '
                          f'"{kinds}", vb_dbg_g, {len(rows)}, &vb_mbase);']
        return dbg + [f'    vb_dbg_kinds("{kinds}");',
                      f'    vb_dbg_init(vb_dbg_mods, {len(self.modules)}, vb_dbg_g, {len(rows)});']

    def component_entry(self):
        """a component: no main; a function that registers its public classes with the runtime, and
        runs its Sub Main before its first object is made"""
        st = self.startup.strip().strip('"').lower()
        main = None
        if st == 'sub main':
            main = self.globals.get('main')
            if not (isinstance(main, Sym) and main.kind == 'proc'):
                main = next((self.mscopes[mk].get('main') for mk in self.mscopes
                             if isinstance(self.mscopes[mk].get('main'), Sym)), None)
            if main is None:
                raise VBError("Sub Main is not defined", 0, 0, self.project_name)
        rows = []
        cmod = getattr(self, 'com_model', None)
        # MTS / COM+ (Phase 40): an ActiveX DLL with MTSTransactionMode in a class is as COM+ has it once installed
        # in a library application - every creatable class a configured component (runtime/mts.c); 0 and 1 give
        # NotSupported, 2 Required, 3 Supported, 4 RequiresNew (oracle VB-TESTS/DEV-40, com_lib.txt)
        mts = cmod is None and self.component and getattr(self, 'ptype', '') == 'oledll' and \
            any(getattr(ci, 'mts_mode', 0) for ci in self.classes.values())
        for key, ci in self.classes.items():
            # (an .ocx made as a COM server: its user controls are made by its class factory too)
            if (ci.is_form and not ((ci.is_uctl or ci.is_ppg) and cmod is not None)) or not ci.exposed:
                continue
            flags = ' | '.join(f for f, on in (('VBC_CREATABLE', ci.creatable), ('VBC_GLOBAL', ci.global_ns),
                                               ('VBC_SINGLE', self.ctx and ci.single_ast)) if on) or '0'
            if mts and ci.creatable and not ci.global_ns:
                attr = {0: 1, 1: 1, 2: 3, 3: 2, 4: 4}.get(getattr(ci, 'mts_mode', 0), 1)
                flags += f' | ({attr} << VBC_MTSSHIFT)'
            rows.append(f'{{ "{c_utf8(key)}", &CLS_{cident(key)}, {flags} }}')
        out = []
        init = '0'
        if main is not None and not self.ctx:    # (with SingleUse classes each copy runs it: LB_CTX)
            out.append(f"static void lbvc_comp_main(void) {{ {main.cname}(); }}")
            init = 'lbvc_comp_main'
        # Phase 56b: the documents of a COM server: the server unloaded by its container between documents (VB6)
        udoc_life = cmod is not None and not self.ctx and any(ci.is_udoc for ci in self.classes.values())
        if udoc_life:
            out += self.udoc_reset_code(True)
            out.append(f'static void lbvc_udoc_main(void) {{ vb_component_start("{c_utf8(self.project_name)}"); }}')
        out += [f'void {self.reg_name}(void)', '{']
        out += ['    ' + i for i in self.inits]
        if udoc_life:
            out.append('    vbf_udoc_lifetime(lbvc_udoc_reset, lbvc_udoc_main);')
        if self.debug and cmod is not None:      # a COM server made for a run of the IDE: its code breaks there
            out += self.debug_init()
        elif self.comp_hooks:                    # a component in a program: its modules for the debugger
            out += self.debug_init(component=True)
        for key, ci in self.classes.items():
            if ci.is_form and ci.is_mdi:
                out.append(f'    vbf_mdi_register(&G_FORM_{cident(key)}, &CLS_{cident(key)});')
            if ci.is_udoc:                      # Phase 56: a user document (the COM server: Internet Explorer's)
                out.append(f'    vbf_udoc_register("{c_utf8(self.project_name)}.{c_utf8(ci.name)}", '
                           f'"{self.udoc_guid(key)}", &CLS_{cident(key)});')
            elif ci.is_uctl:
                out.append(f'    vbf_uctl_register("{c_utf8(self.project_name.lower())}.{c_utf8(key)}", &CLS_{cident(key)});')
        out.append(f"    static const vb_progclass T[] = {{ {', '.join(rows) or '{ 0, 0, 0 }'} }};")
        out.append(f'    vb_register_component("{c_utf8(self.project_name)}", T, {len(rows)}, {init});')
        out.append('}')
        if cmod is not None:                     # the COM server (runtime/comserver.c): its classes and type library
            rows = []
            page_ids = {cm.ci.name.lower(): cm.clsid for cm in cmod.classes if cm.ci.is_ppg}
            ctls = [cm for cm in cmod.classes if cm.ci.is_uctl and not cm.ci.is_udoc]
            for cm in cmod.classes:
                ci = cm.ci
                fl = ' | '.join(f for f, on in (('VBC_CREATABLE', ci.creatable), ('VBC_GLOBAL', ci.global_ns),
                                                ('VBC_SINGLE', ci.single_ast), ('VBC_CONTROL', ci.is_uctl and not ci.is_udoc),
                                                ('VBC_PAGE', ci.is_ppg), ('VBC_DOCUMENT', ci.is_udoc),
                                                ('VBC_WEBCLASS', getattr(ci, 'is_webclass', False)),
                                                ('VBC_DHTML', getattr(ci, 'is_dhtml', False)),
                                                ('VBC_WINDOWLESS', ci.is_uctl and self.root_prop(ci, 'Windowless') in ('-1', 'True')))
                                if on) or '0'
                ev = f'"{cm.evt_iid}"' if cm.evt_iid else '0'
                eo = ';'.join(getattr(cm, 'old_evt_iids', []) or [])
                pages = ';'.join(page_ids.get(n.lower()) or self.STD_PAGES.get(n.lower(), '') for n in self.ctl_pages(ci))
                pages = ';'.join(g for g in pages.split(';') if g)
                # (the toolbox bitmaps: VB6 numbers them from the last control, 30000 ...: oracle DEV-21/axocx2 reg2.txt)
                bmp = 30000 + len(ctls) - 1 - ctls.index(cm) if ci.is_uctl and not ci.is_udoc else 0
                rows.append(f'{{ "{c_utf8(ci.name)}", "{cm.clsid}", "{cm.iid}", {ev}, {fl}, "{c_utf8(cm.helpstring)}", '
                            f'{chr(34) + eo + chr(34) if eo else "0"}, {chr(34) + pages + chr(34) if pages else "0"}, {bmp} }}')
            ver = cmod.version
            out.append(f"static const vb_comsrv_class LBS_CLASSES[] = {{ {', '.join(rows) or '{ 0 }'} }};")
            # the start of the server: the components it uses, then its own registration (as the main of a program)
            out += [f'void {c.reg}(void);' for c in self.components]
            title = c_utf8(str(self.app.get("title") or self.project_name).strip(chr(34)))
            out.append('static void lbvc_srv_start(void) {' + f' vb_set_project("{title}");' +
                       (' vb_db_init();' if self.needs_db() else '') + (' vb_db_dao35();' if 'dao35' in self.typelibs else '') + ''.join(f' {c.reg}();' for c in self.components) +
                       (' vbf_use();' if any(getattr(c, 'uses_forms', False) for c in self.components) or
                        self.uses_forms or any(ci.is_form for ci in self.classes.values()) else '') +
                       f' {self.reg_name}(); }}')
            out.append(f'const vb_comsrv vb_comsrv_def = {{ "{c_utf8(self.project_name)}", "{cmod.lib_guid}", {ver[0]}, '
                       f'{ver[1]}, "{c_utf8(cmod.lib.helpstring)}", LBS_CLASSES, {len(rows)}, lbvc_srv_start }};')
            if self.ptype == 'oleexe':          # an ActiveX EXE (Phase 21.6): the program, started by COM or by its user
                udoc = any(ci.is_udoc for ci in self.classes.values())
                if main is not None or udoc:
                    go = ('vb_ctx_start0(&LB_CTX);' if self.ctx else
                          f'vb_component_start("{c_utf8(self.project_name)}");') if main is not None else ''
                    # Phase 56: an ActiveX Document EXE started with a .vbd (or a URL) on its command line: the
                    # document host of LinBASIC (started alone, VB6's ends, as ours does without one)
                    if udoc:
                        go += ' vbf_udoc_main(-1, 0);'
                    # (Phase 62c) the forms Sub Main showed run until they are unloaded, as in a Standard EXE - the
                    # program ended after Sub Main unless a client held one of its objects (VB6 goes on while a form
                    # is loaded: DEV-62c/svu2, an ActiveX EXE with SimplyVBUnit's runner on its form)
                    elif main is not None and (self.uses_forms or any(ci.is_form for ci in self.classes.values())):
                        go += ' if (vb_errpend) vb_unhandled(); vbf_run();'
                    out.append(f'static void lbvc_exe_standalone(void) {{ {go.strip()} }}')
                    sa = 'lbvc_exe_standalone'
                else:
                    sa = '0'
                out += ['int main(int argc, char **argv)', '{'] + self.check_init() + \
                       [f'    return vb_comsrv_exe_main(argc, argv, {sa});', '}']
        return out

    STD_PAGES = {'standardfont': '{7EBDAAE0-8120-11CF-899F-00AA00688B10}',
                 'standardcolor': '{7EBDAAE1-8120-11CF-899F-00AA00688B10}',
                 'standardpicture': '{7EBDAAE2-8120-11CF-899F-00AA00688B10}'}

    def root_prop(self, ci, name):
        """a property of a form's root (Windowless of a .ctl ...) as its text, or None"""
        from .project.source import Property
        for it in getattr(ci.form_root, 'items', []) if ci.form_root is not None else []:
            if isinstance(it, Property) and it.name.lower() == name.lower():
                return str(it.value).strip().strip('"')
        return None

    def ctl_pages(self, ci):
        """the names in PropertyPages of a .ctl (its .ctx: u32 the count, then u16 the length with its 0, the name)"""
        from .project.source import Property, FrxRef
        from .project.fsutil import ci_path
        import struct
        for it in getattr(ci.form_root, 'items', []) if ci.form_root is not None else []:
            if isinstance(it, Property) and it.name.lower() == 'propertypages' and isinstance(it.value, FrxRef):
                path = ci_path(os.path.join(ci.form_dir or '.', it.value.file))
                try:
                    with open(path, 'rb') as f:
                        d = f.read()
                except OSError:
                    return []
                at = it.value.offset
                if at + 4 > len(d):
                    return []
                n = struct.unpack_from('<I', d, at)[0]
                at += 4
                out = []
                for _ in range(min(n, 64)):
                    if at + 2 > len(d):
                        break
                    ln = struct.unpack_from('<H', d, at)[0]
                    out.append(d[at + 2:at + 2 + ln].split(b'\0')[0].decode(ci.form_enc or 'cp1252', 'replace'))
                    at += 2 + ln
                return out
        return []

    def needs_db(self):
        return bool({'dao', 'adodb', 'adox', 'jro', 'msbind', 'rdo', 'rds', 'rdsserver'} & self.typelibs) or self.uses_db or \
            any(s.lower().startswith(('dao.dbengine', 'dao.privatedbengine', 'adodb.', 'ador.', 'adox.', 'jro.', 'rdo.', 'msrdo20.', 'rds.',
                                      'rdsserver.')) for s in self.strings)

    def check_init(self):
        """the run-time switches of the code VB6 makes: Remove Floating Point Error Checks; the code page of the
        project ([LinBASIC] CodePage of the .vbp): the ANSI code page of the program on Linux; its Theme"""
        cp = getattr(self, 'project_cp', 0)
        th = getattr(self, 'project_theme', 0)   # [LinBASIC] Theme: 1 dark, 2 system (0 light: the runtime's default)
        return (['    vb_fpchecks = 0;'] if self.order[0] != 'pcode' and self.order[3] else []) + \
               (['    vb_lasterr_keep = 1;'] if self.order[0] == 'pcode' else []) + \
               ([f'    vb_project_codepage({cp});'] if cp else []) + \
               ([f'    vb_project_theme({th});'] if th else [])

    def entry_point(self):
        if self.component:
            return self.component_entry()
        st = self.startup.strip().strip('"')
        udocs = [k for k, ci in self.classes.items() if ci.is_udoc]
        if udocs and st.lower() in ('(none)', ''):   # Phase 56: an ActiveX Document project: the document host
            st = '(none)'
        elif st.lower() == '(none)':             # an ActiveX EXE started on its own, with no startup object
            return [f'void {c.reg}(void);' for c in self.components] + \
                   ['int main(int argc, char **argv)', '{', '    vb_init(argc, argv);'] + self.check_init() + \
                   [f'    {c.reg}();' for c in self.components] + ['    ' + i for i in self.inits] + \
                   ['    vb_end();', '    return 0;', '}']
        if st.lower() == '(none)':
            main = None
        elif st.lower() in ('sub main', ''):
            cands = [s for s in (self.globals.get('main'),) if isinstance(s, Sym) and s.kind == 'proc']
            if not cands:
                for mk in self.mscopes:
                    s = self.mscopes[mk].get('main')
                    if s is not None and s.kind == 'proc':
                        cands.append(s)
            if not cands:
                raise VBError("Sub Main is not defined", 0, 0, self.project_name)
            main = cands[0]
            if main.pkind != 'sub' or main.params:
                raise VBError("Main must be a Sub without parameters", main.node.line, 1, self.project_name)
        else:
            key = st.lower()
            if key not in self.classes or not self.classes[key].is_form:
                raise VBError(f"startup object not found: {st}", 0, 0, self.project_name)
            main = None
        forms = any(ci.is_form for ci in self.classes.values())
        pre = (['    vb_db_init();'] if self.needs_db() else []) + (['    vb_db_dao35();'] if 'dao35' in self.typelibs else [])
        pre.insert(0, f'    vb_set_project("{c_utf8(str(self.app.get("title") or self.project_name).strip(chr(34)))}");')
        for key, ci in self.classes.items():
            if ci.is_form and ci.is_mdi:
                pre.append(f'    vbf_mdi_register(&G_FORM_{cident(key)}, &CLS_{cident(key)});')
            if ci.is_udoc:                      # Phase 56: the documents of the host, by their CLSID in the .vbd
                pre.append(f'    vbf_udoc_register("{c_utf8(self.project_name)}.{c_utf8(ci.name)}", '
                           f'"{self.udoc_guid(key)}", &CLS_{cident(key)});')
            elif ci.is_uctl:
                pre.append(f'    vbf_uctl_register("{c_utf8(self.project_name.lower())}.{c_utf8(key)}", &CLS_{cident(key)});')
        if getattr(self, 'ptype', 'exe') in ('oleexe', 'oledll', 'control'):
            # an ActiveX project run as a program: CreateObject("Proj.Class") of its own classes (VB6, DEV-24/ps1)
            own = [f'{{ "{c_utf8(key)}", &CLS_{cident(key)}, {"VBC_CREATABLE" if ci.creatable else "0"} }}'
                   for key, ci in self.classes.items() if ci.exposed and not ci.is_form]
            if own:
                pre.append(f"    static const vb_progclass VB_OWN[] = {{ {', '.join(own)} }};")
                pre.append(f'    vb_register_component("{c_utf8(self.project_name)}", VB_OWN, {len(own)}, 0);')
        if forms and (any(ci.is_uctl for ci in self.classes.values()) or
                      any(getattr(k, 'is_uctl', False) for c in self.components for k in (c.classes or {}).values())):
            pre.append('    vbf_uc_design();')     # the IDE's designer: a user control drawn, then the end (ucdesign.inc)
        if udocs:                               # Sub Main first when it is the startup, then the host's window
            start = ([f'    {main.cname}();', '    if (vb_errpend) vb_unhandled();'] if main is not None else []) + \
                    ['    vbf_udoc_main(argc, argv);', '    if (vb_errpend) vb_unhandled();']
        elif main is not None:
            start = [f'    {main.cname}();', '    if (vb_errpend) vb_unhandled();']
        else:
            k = cident(st.lower())
            # (the temporary reference of the new default instance goes after the statement, as in Sub Main's
            # Form1.Show: the form can go at the end, with Form_Terminate and the Terminate of its user controls -
            # VB6 oracle VB-TESTS/DEV-FTA: Startup="Form1", Unload Me, then UserControl_Terminate)
            start = [f'    {{ vb_i32 vb_m0 = vb_mark(); vbf_start(vbf_default(&G_FORM_{k}, &CLS_{k})); vb_release(vb_m0); }}',
                     '    if (vb_errpend) vb_unhandled();']
        if forms:
            start.append('    vbf_run();')
            # the program ends: the default instances go, so Form_Terminate runs (f_basic)
            for key, ci in self.classes.items():
                if ci.is_form and not ci.is_uctl:
                    start.append(f'    vb_ofree(&G_FORM_{cident(key)});')
        for key, ci in self.classes.items():       # the default instances of classes (DataEnvironment)
            if ci.predeclared:
                start.append(f'    vb_ofree(&G_FORM_{cident(key)});')
        dbg = self.debug_init() if self.debug else []
        if self.app.get('res'):
            dbg.append(f"    vb_res_init(VB_RES, {len(self.app['res'])});")
        recs = [k for k in self.udt_order if getattr(self.udts[k], 'tlb_rec', False)]
        if recs:                                # the records of the type libraries, by name (vb_rec_find)
            dbg.append(f"    static const vb_udt *const VB_RECS[] = {{ {', '.join('&UD_' + k for k in recs)} }};")
            dbg.append(f"    vb_rec_table(VB_RECS, {len(recs)});")
        if self.uses_forms and not forms:
            dbg.append("    vbf_use();")
        elif self.wingui and not forms:         # Linux: the windows of the program's classes (winapi_wnd.inc)
            dbg += ['#ifndef _WIN32', '    vbf_use();', '#endif']
        regs = [f'    {c.reg}();' for c in self.components]   # the components the program uses
        if any(getattr(c, 'uses_forms', False) for c in self.components) and not forms and not self.uses_forms:
            regs.append("    vbf_use();")
        protos = [f'void {c.reg}(void);' for c in self.components]
        if udocs:                               # Phase 56b: the module state again when no document is left (VB6 in IE)
            protos += self.udoc_reset_code(False)
            if main is not None:
                protos.append(f"static void lbvc_udoc_main(void) {{ {main.cname}(); }}")
            pre.append(f"    vbf_udoc_lifetime(lbvc_udoc_reset, {'lbvc_udoc_main' if main is not None else '0'});")
        return protos + ['int main(int argc, char **argv)', '{', '    vb_init(argc, argv);'] + self.check_init() + regs + dbg + \
               ['    ' + i for i in self.inits] + pre + start + ['    vb_end();', '    return 0;', '}']


class ProcGen:
    """C code for one procedure"""

    def __init__(self, comp, mk, ast, sym):
        self.c = comp
        if getattr(comp, 'ext_quals', None):
            self.LIB_QUALS = ProcGen.LIB_QUALS | comp.ext_quals     # Shell32.ssfWINDOWS
        self.mk = mk
        self.ast = ast
        self.sym = sym
        self.node = sym.node
        self.locals = {}
        self.decls = []               # declarations at the top of the C function
        self.cleanup = []             # code at exit (free strings, variants, arrays)
        self.lines = []
        self.ntmp = 0
        self.nstmt = 0
        self.dbg_lines = []                      # (line, statement) of --debug: Set Next Statement
        self.dbg_tmps = []                       # (key, name) of the temporaries: Edit and Continue (Phase 46)
        self.tk_line, self.tk_n = 0, 0           # (the statement whose temporaries tmp() makes: their keys)
        self.labels = {}              # VB label -> index
        self.goto_labels = set()
        self.loops = []               # stack of (kind, exit label)
        self.explicit = ast.options.get('explicit', False)
        self.compare_text = 1 if ast.options.get('compare') == 'text' else 0
        self.uses_eh = False
        self.withs = []               # stack of With targets (E)
        self.prologue = []
        self.cls = getattr(sym, 'cls', None)
        self.handler = has_onerror(self.node.body)   # On Error in the procedure: the optimizer of VB6 keeps the order
        self.sched = {}               # id(node) -> [node, E, uses]: calls evaluated before (evalorder.py)
        self._lread, self._rdevs, self._lateevs = False, set(), set()   # (Phase 65 part 3: late calls, ev_tree)
        self._brv = set()             # variables given to a call of the expression (ByRef): their reads are events
        self.xdepth = 0               # depth of expr(): 0 for an expression of the statement itself
        self.sched_ok = not os.environ.get('LBVC_ORDER_OFF')   # (to find a bug of the scheduler)
        self.dry = 0                  # > 0: compiling only to learn a type (dry_type)
        self._dtc = {}

    def err(self, msg, node=None):
        raise VBError(msg, getattr(node, 'line', 0) or self.node.line, 1, self.ast.file)

    def tramp_prologue(self, prologue):
        """an empty procedure of a module whose first parameter is ByVal Pfn As Long, which the program may patch at
        its AddressOf into a trampoline that calls Pfn with the other arguments (wqweto's mdTlsThunks pvPatchTrampoline:
        "pop eax; pop ecx; push eax; jmp ecx"): once patched, a call of it calls what Pfn stands for (runtime
        vb_tramp_call: the thunk of mdTlsThunks, Phase 37)"""
        s = self.sym
        ps = s.params
        if self.cls or getattr(s, 'dll', False) or self.node.body or not ps or len(ps) > 12:
            return
        if not (ps[0].byval and ps[0].t == 'Long' and not ps[0].array):
            return
        if s.rt not in (None, 'Long'):
            return
        vals, kinds = [], ''
        for p in ps[1:]:
            pc = 'a_' + cident(p.name)
            if p.array or p.t not in ('Long', 'Integer', 'Byte'):
                return
            if p.byval:
                vals.append(f"(vb_i64){pc}"); kinds += 'v'
            else:
                vals.append(f"(vb_i64)(__INTPTR_TYPE__){pc}"); kinds += 'p'
        import types
        self.x_addressof(types.SimpleNamespace(mod=None, name=s.name, line=self.node.line))
        th = 'AO_' + s.cname
        if th not in self.c.addressof:
            return
        arr = ', '.join(vals) if vals else '0'
        ret = 'vb_ret = (vb_i32)' if s.rt == 'Long' else '(void)'
        prologue.append(f"if (vb_ao_ntramp && vb_ao_tramped({th}) == 1) {{ vb_i64 vb_ta[] = {{ {arr} }}; "
                        f"{ret}vb_tramp_call(a_{cident(ps[0].name)}, {len(vals)}, vb_ta, \"{kinds}\"); goto vb_exit; }}")

    def method_tramp_prologue(self, prologue):
        """a procedure of a module whose first parameter is ByVal an object and the others Variants, which the
        program may patch at its AddressOf into a trampoline to a method of the object's vtable (wqweto's
        pvPatchMethodTrampoline: pvCallCollectionItem / pvCallCollectionRemove of mdTlsThunks): once patched, a call
        of it is that method, with its HRESULT (runtime vb_tramp_method, Phase 37)"""
        s = self.sym
        ps = s.params
        if self.cls or getattr(s, 'dll', False) or not ps or len(ps) > 5 or s.rt != 'Long':
            return
        if not (ps[0].byval and not ps[0].array and is_obj(ps[0].t)):
            return
        if any(p.array or p.t != 'Variant' for p in ps[1:]):
            return
        if not any(st.kind != 'label' for st in self.node.body or []):
            return
        vals = [f"&a_{cident(p.name)}" if p.byval else f"a_{cident(p.name)}" for p in ps[1:]]
        import types
        self.x_addressof(types.SimpleNamespace(mod=None, name=s.name, line=self.node.line))
        th = 'AO_' + s.cname
        if th not in self.c.addressof:
            return
        arr = ', '.join(vals) if vals else '0'
        prologue.append(f"if (vb_ao_ntramp && vb_ao_tramped({th}) == 2) {{ vbvar *vb_tv[] = {{ {arr} }}; "
                        f"vb_ret = vb_tramp_method({th}, a_{cident(ps[0].name)}, {len(vals)}, vb_tv); goto vb_exit; }}")

    # the code VB6 makes (Compile tab): native code and its advanced optimizations (P-code has none)
    @property
    def native(self):
        return self.c.order[0] != 'pcode'

    @property
    def noovf(self):                             # Remove Integer Overflow Checks
        return self.native and self.c.order[1]

    @property
    def nobounds(self):                          # Remove Array Bounds Checks
        return self.native and self.c.order[2]

    @property
    def noflpt(self):                            # Remove Floating Point Error Checks
        return self.native and self.c.order[3]

    @property
    def unrounded(self):                         # Allow Unrounded Floating Point Operations
        return self.native and self.c.order[4]

    def tmp(self, t, init=True):
        self.ntmp += 1
        name = f"t{self.ntmp}"
        if self.c.debug:                         # its key: the line of its statement, its order there, its C type
            self.dbg_tmps.append((f"{self.tk_line}.{self.tk_n}:{ctype(t) if known_type(t) else t}", name))
            self.tk_n += 1
        self.decls.append(f"{ctype(t) if known_type(t) else t} {name}" + (f" = {zero(t)};" if init and known_type(t)
                                                                      else " = 0;" if init and t == 'int' else ";"))
        return name

    def emit(self, s):
        self.lines.append(s)

    # ---------------------------------------------------------------- procedure
    def gen(self, stub=None):
        s = self.sym
        cparams = ['vbobj vb_self'] if self.cls else []
        ecargs = ['vb_self'] if self.cls else []    # (Edit and Continue: the call of the new version)
        prologue = self.prologue
        # ByVal Long parameters only: VB6 has them one after the other on the stack, and a program may copy them as one
        # block from the first (wqweto's pvAppendBuffer: CopyMemory m_baBuffer(i), a01, 4 * 32 - the thunks of
        # mdTlsThunks, Phase 37): here too, in an array the parameters are copied to at the start
        stackimg = len(s.params) >= 2 and all(p.byval and not p.array and p.t == 'Long' for p in s.params)
        if stackimg:
            self.decls.append(f"vb_i32 vb_pa[{len(s.params)}];")
            for i, p in enumerate(s.params):
                prologue.append(f"vb_pa[{i}] = a_{cident(p.name)};")
        for p in s.params:
            pc = 'a_' + cident(p.name)
            ecargs.append(f"vb_pa[{s.params.index(p)}]" if stackimg else pc)
            if stackimg:
                cparams.append(f"vb_i32 {pc}")
                self.locals[p.name.lower()] = Sym('var', p.name, t=p.t, cname=f"vb_pa[{s.params.index(p)}]",
                                                  array=False, byref=False, storage='param')
                self.locals[p.name.lower()].ismissing_ok = False
                self.locals[p.name.lower()].ext = getattr(p, 'ext', None)
                self.locals[p.name.lower()].com_t = getattr(p, 'com_t', None); self.locals[p.name.lower()].decl_tname = getattr(p, 'decl_tname', None)
                self.locals[p.name.lower()].std_t = getattr(p, 'std_t', None)
                continue
            if p.array:
                cparams.append(f"vbarr *{pc}")
                self.locals[p.name.lower()] = Sym('var', p.name, t=p.t, cname=pc, array=True, ndims=None,
                                                  byref=True, storage='param')
            elif p.byval:
                if p.t in ('String', 'Variant') or is_obj(p.t):
                    cparams.append(f"{ctype(p.t)} {pc}_in")
                    self.decls.append(f"{ctype(p.t)} {pc} = {zero(p.t)};")
                    prologue.append({'String': f"vb_sset(&{pc}, {pc}_in);", 'Variant': f"vb_vset(&{pc}, {pc}_in);"}
                                    .get(p.t, f"vb_oset(&{pc}, {pc}_in);"))
                    self.cleanup.append(udt_free_code(p.t, '&' + pc))
                else:
                    cparams.append(f"{ctype(p.t)} {pc}")
                self.locals[p.name.lower()] = Sym('var', p.name, t=p.t, cname=pc, array=False, byref=False,
                                                  storage='param')
            else:
                cparams.append(f"{ctype(p.t)} *{pc}")
                self.locals[p.name.lower()] = Sym('var', p.name, t=p.t, cname=pc, array=False, byref=True,
                                                  storage='param', optional=p.optional)
            self.locals[p.name.lower()].ismissing_ok = p.optional and p.t == 'Variant'
            self.locals[p.name.lower()].ext = getattr(p, 'ext', None)
            self.locals[p.name.lower()].com_t = getattr(p, 'com_t', None); self.locals[p.name.lower()].decl_tname = getattr(p, 'decl_tname', None)
            self.locals[p.name.lower()].std_t = getattr(p, 'std_t', None)
        # Out of stack space (28): an endless recursion is an error the program can trap, as in VB6
        prologue.append("{ char vb_sc; if ((char *)&vb_sc < vb_stack_lim) { vb_raise(28); goto vb_exit; } }")
        if self.cls:
            prologue.append("if (!vb_self) { vb_raise(91); goto vb_exit; }")
        self.tramp_prologue(prologue)
        self.method_tramp_prologue(prologue)
        rt = s.rt
        if self.cls and s.pkind in ('function', 'property get') and not getattr(s, 'dll', False) and \
                getattr(s, 'public', False):
            # called on the object of wqweto's InitAddressOfMethod (MST): the address of this member's slot of the
            # object behind it, which the thunk writes as the value (the low 4 bytes of a Double / Currency; a String,
            # Variant or object: nothing); a Friend member: error 97, as VB6 (oracle DEV-59/vt59, Phase 59)
            if getattr(s, 'friend', False):
                prologue.append('if (vb_self->cls == &vb_cls_mstaddr) { vb_raise(97); goto vb_exit; }')
            elif rt in ('Long', 'Integer', 'Byte', 'Boolean'):
                prologue.append(f'if (vb_self->cls == &vb_cls_mstaddr) {{ vb_ret = ({ctype(rt)})vb_mst_member(vb_self, '
                                f'"{s.name.lower()}"); goto vb_exit; }}')
            elif rt in ('Double', 'Single', 'Currency', 'Date'):
                prologue.append(f'if (vb_self->cls == &vb_cls_mstaddr) {{ vb_i32 a_ = vb_mst_member(vb_self, '
                                f'"{s.name.lower()}"); vt6_mv(&vb_ret, &a_, 4); goto vb_exit; }}')
            elif rt:
                prologue.append('if (vb_self->cls == &vb_cls_mstaddr) goto vb_exit;')
        if rt:
            self.decls.append(f"{ctype(rt)} vb_ret = {zero(rt)};")
            if is_udt(rt):
                prologue.insert(0, f"U_{rt[2:]}_init(&vb_ret);")
            self.locals[s.name.lower()] = Sym('var', s.name, t=rt, cname='vb_ret', array=False, byref=False,
                                              storage='ret')
            # Function F() As Lib.IFace: F.Member inside it is early bound, as for a variable (Addr.SetSP of rd42)
            self.locals[s.name.lower()].com_t = getattr(s, 'com_t', None)
        proto = f"static {ctype(rt) if rt else 'void'} {s.cname}({', '.join(cparams) or 'void'})"
        self.c.protos.append(proto + ';')
        if stub is None:
            self.collect_labels(self.node.body)
            self.block(self.node.body)
        else:                                    # Compile On Demand: the compile error, when it is called
            self.lines = [f"vb_compile_error({cstr_lit(stub.file or self.ast.file or '')}, "
                          f"{int(stub.line or 0)}, {cstr_lit(stub.msg)});", "goto vb_exit;"]
        out = [proto, '{', '    vb_i32 vb_m0 = vb_mark();',
               '    vb_i32 vb_ehmode = 0, vb_ehlabel = 0, vb_inh = 0, vb_cur = 0, vb_rs = 0, vb_line = 0;',
               '    (void)vb_ehmode; (void)vb_ehlabel; (void)vb_inh; (void)vb_cur; (void)vb_rs; (void)vb_line;']
        out += ['    ' + d for d in self.decls]
        if self.c.debug:
            out += ['    ' + d for d in self.debug_frame()]
            prologue.insert(0, "if (vb_dbg_on) vb_dbg_enter(&vb_dbgf);")
        out += ['    ' + p for p in prologue]
        out += ['    ' + l if not l.endswith(':;') else l for l in self.lines]
        out += ['vb_exit:', '    if (!vb_errpend && vb_inh) vb_err_clear();']
        if self.c.debug:
            out.append('    if (vb_dbg_on) vb_dbg_leave(&vb_dbgf);')
        out += ['    ' + c for c in self.cleanup]
        out.append('    vb_release(vb_m0);')
        if rt == 'String':
            out += ['    { vbs r = vb_scopy(vb_ret); vb_sfree(&vb_ret); return r; }']
        elif rt == 'Variant':
            out += ['    { vbvar r = vb_vtmp(vb_ret); vb_vfree(&vb_ret); return r; }']
        elif is_obj(rt):
            out += ['    return vb_otmp(vb_ret);']           # the reference of vb_ret goes to the caller
        elif rt:
            out.append('    return vb_ret;')
        else:
            out.append('    return;')
        if self.c.debug:                         # Edit and Continue (Phase 46): the rest of the call in the new version
            ret = f"{ctype(rt)} vb_ecr = " if rt else ''
            out += ['vb_ec_swap:', '    if (vb_dbg_on) vb_dbg_leave(&vb_dbgf);', '    vb_release(vb_m0);',
                    '    vb_ec_handoff(&vb_dbgf);',    # (released first: what the new version returns is a temporary)
                    f"    {{ {ret}{s.cname}({', '.join(ecargs)});"]
            out += ['    ' + c for c in self.cleanup]
            out += ['    return vb_ecr; }' if rt else '    return; }']
        # error dispatch
        out += ['vb_eh:',
                ('    if (vb_inh || vb_ehmode == 0) { if (vb_dbg_on) { vb_dbg_error(&vb_dbgf); if (vb_dbgf.jump) '
                 '{ if (vb_dbgf.jump < 0) goto vb_ec_swap; vb_rs = vb_dbgf.jump; vb_dbgf.jump = 0; goto vb_resume_same; } } goto vb_exit; }'
                 if self.c.debug else '    if (vb_inh || vb_ehmode == 0) goto vb_exit;'),
                # Break on All Errors: an error the procedure handles stops too (then F5 runs the statement again)
                *(['    if (vb_dbg_on) { vb_dbg_trap(&vb_dbgf); if (vb_dbgf.jump) '
                   '{ if (vb_dbgf.jump < 0) goto vb_ec_swap; vb_rs = vb_dbgf.jump; vb_dbgf.jump = 0; goto vb_resume_same; } }'] if self.c.debug else []),
                '    vb_err_take(vb_line);',
                '    vb_rs = vb_cur;',
                '    if (vb_ehmode == 1) goto vb_resume_next;',
                '    vb_inh = 1;',
                '    switch (vb_ehlabel) {']
        for name, idx in sorted(self.labels.items(), key=lambda x: x[1]):
            out.append(f'    case {idx}: goto L{idx};')
        out += ['    }', '    goto vb_exit;',
                'vb_resume_next:', '    switch (vb_rs) {']
        out += [f'    case {k}: goto R{k};' for k in range(1, self.nstmt + 1)]
        out += ['    }', '    goto vb_exit;', 'vb_resume_same:', '    switch (vb_rs) {']
        out += [f'    case {k}: goto S{k};' for k in range(1, self.nstmt + 1)]
        out += ['    }', '    goto vb_exit;']
        if getattr(self, 'gs_declared', False):
            out += ['vb_gsret:', '    switch (vb_gs[--vb_gsn]) {']
            out += [f'    case {k}: goto G{k};' for k in range(1, getattr(self, 'ngosub', 0) + 1)]
            out += ['    }', '    goto vb_exit;']
        out += ['}', '']
        return out

    def debug_frame(self):
        """lbvc --debug: the variables of the procedure for the Locals window and the Immediate"""
        def entry(name, t, ptr, array):
            if array:
                vt = f"VT_ARRAY | {36 if is_udt(t) else vt_of(t)}"
            elif is_udt(t):
                vt = "36"
            elif is_obj(t):
                vt = "VT_DISPATCH"
            else:
                vt = vt_of(t)
            return f'{{"{c_utf8(name)}", {vt}, (void *)({ptr})}}'
        rows, sizes = [], []
        for key, s in self.locals.items():
            if s.kind != 'var' or s.t is None:
                continue
            if s.array:
                ptr = s.cname if s.byref else f"&{s.cname}"
            else:
                ptr = s.cname if s.byref else f"&{s.cname}"
            rows.append(entry(s.name, s.t[2:] if s.array and is_arr(s.t) else s.t, ptr, s.array))
            sizes.append(f"(vb_i32)sizeof({'*' if s.byref else ''}{s.cname})")
        mrows = []
        for key, s in self.c.mscopes.get(self.mk, {}).items():
            if s.kind != 'var' or s.t is None:
                continue
            if s.storage == 'field':
                if not self.cls:
                    continue
                ptr = f"vb_self ? (void *)&((C_{cident(s.cls)} *)vb_self)->{s.cname} : 0"
            elif s.storage == 'global':
                ptr = f"&{s.cname}"
            else:
                continue
            mrows.append(entry(s.name, s.t, ptr, s.array))
        mid = self.c.modid.get(self.mk, -1)
        name = c_utf8(self.sym.name)
        first = {}                               # a line: its first statement (Set Next Statement)
        for ln, n in self.dbg_lines:
            first.setdefault(ln, n)
        pairs = ", ".join(f"{ln}, {n}" for ln, n in sorted(first.items())) or "0, 0"
        trows = [f'{{"{k}", 0, (void *)&{n}}}' for k, n in self.dbg_tmps]
        tsz = [f"(vb_i32)sizeof({n})" for _, n in self.dbg_tmps]
        return [f"vb_dbgvar vb_dbgv[] = {{ {', '.join(rows) or '{0, 0, 0}'} }};",
                f"vb_dbgvar vb_dbgm[] = {{ {', '.join(mrows) or '{0, 0, 0}'} }};",
                f"static const vb_i32 vb_dbgl[] = {{ {pairs} }};",
                f"const vb_i32 vb_dbgz[] = {{ {', '.join(sizes) or '0'} }};",
                f"vb_dbgvar vb_dbgt[] = {{ {', '.join(trows) or '{0, 0, 0}'} }};",
                f"const vb_i32 vb_dbgtz[] = {{ {', '.join(tsz) or '0'} }};",
                f'vb_dbgframe vb_dbgf = {{ "{name}", {"vb_mbase + " if self.c.comp_hooks else ""}{mid}, 0, {len(rows)}, '
                f'vb_dbgv, {len(mrows)}, vb_dbgm, 0, 0, '
                f'&vb_ehmode, &vb_inh, {"vb_self" if self.cls else "0"}, vb_dbgl, {len(first)}, &vb_cur, 0, '
                f'vb_dbgz, vb_dbgt, {len(trows)}, vb_dbgtz, &vb_ehlabel, "{self.sym.cname}", 0, 0 }};',
                "(void)vb_dbgv; (void)vb_dbgm; (void)vb_dbgz; (void)vb_dbgt; (void)vb_dbgtz;"]

    def collect_labels(self, stmts):
        for st in stmts:
            if st.kind == 'label':
                key = st.name.lower()
                if key in self.labels:
                    self.err(f"label defined more than once: {st.name}", st)
                self.labels[key] = len(self.labels) + 1
            for attr in ('then', 'els', 'body'):
                sub = getattr(st, attr, None)
                if isinstance(sub, list):
                    self.collect_labels(sub)
            if st.kind == 'if':
                for _, b in st.elifs:
                    self.collect_labels(b)
            if st.kind == 'select':
                for _, b, _ in st.cases:
                    self.collect_labels(b)

    # ---------------------------------------------------------------- names
    def lookup(self, name, node, create=True):
        key = name.lower()
        if getattr(node, 'lib_qual', False):     # VB.Load, VBA.Left: the library's, not a name of the program
            if key in self.c.consts:             # VBA.vbNullString, VBRUN.vbLeftButton, DAO.dbText: its constant
                v, t = self.c.consts[key]
                return Sym('const', name, value=v, t=t)
            return None
        qm = getattr(node, 'qual_mod', None)
        if qm:                                   # Module1.Name
            s = self.c.mscopes[qm].get(key)
            if s is not None:
                return s
        s = self.locals.get(key)
        if s:
            return s
        if key == 'me':
            if not self.cls:
                self.err("invalid use of Me keyword", node)
            return Sym('me', 'Me', t='O:' + self.cls)
        s = self.c.mscopes[self.mk].get(key)
        if s:
            sfx = getattr(node, 'suffix', None)
            if sfx and s.kind in ('proc', 'prop') and B.lookup(name, sfx) is not None:
                from .lexer import SUFFIX_TYPE
                if getattr(s, 'rt', None) != SUFFIX_TYPE.get(sfx):
                    return None                  # Left$(s, 1) in a user control with a Property Get Left() As
                                                 # Single: VBA's Left$, as VB6 (VBCCR's controls)
            return s
        if self.cls and self.c.classes[self.cls].is_form and key in self.c.classes[self.cls].controls:
            return Sym('ctl', name, t='Object')
        if key == 'usercontrol' and self.cls and self.c.classes[self.cls].is_uctl and not self.c.classes[self.cls].is_udoc:
            return Sym('me', 'UserControl', t='O:' + self.cls)       # UserControl.Enabled: Me
        if key == 'userdocument' and self.cls and self.c.classes[self.cls].is_udoc:
            return Sym('me', 'UserDocument', t='O:' + self.cls)      # UserDocument.Hyperlink: Me (Phase 56)
        if key == 'propertypage' and self.cls and self.c.classes[self.cls].is_ppg:
            return Sym('me', 'PropertyPage', t='O:' + self.cls)      # PropertyPage.Changed: Me
        if key in self.c.classes and ((self.c.classes[key].is_form and not self.c.classes[key].is_uctl and
                                       not self.c.classes[key].is_ppg) or
                                      self.c.classes[key].predeclared):
            return Sym('formdefault', self.c.classes[key].name, t='O:' + key, key=key)
        g = self.c.globals.get(key)
        if g == 'ambiguous':
            self.err(f"ambiguous name detected: {name}", node)
        if g:
            return g
        if key in self.c.module_names:
            if B.lookup(name, getattr(node, 'suffix', None)) is not None:
                return None                      # Exp(x) inside a class called Exp: the function of VBA
            self.err(f"expected variable or procedure, not module: {name}", node)
        if key in self.c.consts:
            v, t = self.c.consts[key]
            return Sym('const', name, value=v, t=t)
        return None

    def implicit_var(self, name, suffix, node):
        if self.explicit:
            self.err(f"variable not defined: {name}", node)
        t = self.c.type_of_decl(self.mk, name, suffix, None, node)
        return self.new_local(name, t, node)

    def new_local(self, name, t, node, array=False, ndims=None, static=False):
        key = name.lower()
        if key in self.locals and self.locals[key].storage != 'ret':
            self.err(f"duplicate declaration in current scope: {name}", node)
        cname = ('st_' if static else 'v_') + cident(name)
        if static:
            cname = f"st_{cident(self.mk)}_{cident(self.sym.name)}_{cident(name)}"
            self.c.static_cnames.append(cname)
            self.c.global_types[cname] = (t, bool(array))
        sym = Sym('var', name, t=t, cname=cname, array=array, ndims=ndims, byref=False,
                  storage='static' if static else 'local')
        self.locals[key] = sym
        decl_target = self.c.protos if static else self.decls
        if array:
            decl_target.append(f"static vbarr {cname};" if static else f"vbarr {cname} = {{0}};")
            if not static:
                self.cleanup.append(f"vb_afree(&{cname});")
            if is_udt(t):
                self.prologue.append(f"{cname}.udt = &UD_{t[2:]};")
        else:
            decl_target.append(f"static {ctype(t)} {cname} = {zero(t)};" if static else f"{ctype(t)} {cname} = {zero(t)};")
            if is_udt(t):
                if static:
                    self.c.protos.append(f"static int {cname}_set;")
                    self.c.static_cnames.append(f"{cname}_set")
                    self.prologue.append(f"if (!{cname}_set) {{ {cname}_set = 1; U_{t[2:]}_init(&{cname}); }}")
                else:
                    self.prologue.append(f"U_{t[2:]}_init(&{cname});")
            if not static:
                c = udt_free_code(t, '&' + cname)
                if c:
                    self.cleanup.append(c)
        sym.autonew = None
        return sym

    # ---------------------------------------------------------------- conversions
    def conv(self, e, to, node=None):
        """code of expression e converted to type 'to'"""
        f = e.t
        c = e.code
        if c == 'vb_err_number()' and (to == 'Object' or is_obj(to)):
            return 'vb_err_obj()'                # ShowErrorMsg Err: the Err object itself
        if (to == 'Object' or is_obj(to)) and not is_obj(f) and getattr(node, 'kind', None) == 'pre' and \
                getattr(getattr(node, 'orig', None), 'kind', None) == 'name' and node.orig.name.lower() == 'err':
            return 'vb_err_obj()'                # (Err evaluated first among the arguments: OSInfo's ErrorMsg Err, "...")
        if e.ext and c is not None:              # an extended value: rounded to its type (error 6 when too big)
            c = f"vb_rf({c})" if f == 'Single' else f"vb_rd({c})"
            if f == to:
                return c
        if e.arr is not None and c is None:     # a whole array
            et = f[2:] if is_arr(f) else f
            if to == 'Variant':
                return f"vb_v_arr({e.arr}, {vt_of(et)})"
            if to == 'String' and et == 'Byte':  # s = b
                return f"vb_barr2s({e.arr})"
            self.err("type mismatch: an array cannot be used here", node)
        if f == to:
            return c
        if is_arr(f) and to == 'Variant' and e.ptr is not None:
            # the array a Function returns, by its name inside it (Call Fill(FuncName, ...) to a Variant): FreeImage
            return f"vb_v_arr({e.ptr}, {vt_of(f[2:])})"
        if f == 'void':
            self.err("expected function or variable", node)
        if is_udt(f) and to == 'Variant' and self.c.rec_ok(f):
            # a Public Type of a public class into a Variant: a copy of it (VT_RECORD)
            return f"vb_v_rec(&{self.udt_addr_value(e)}, &UD_{f[2:]})"
        if is_udt(f) or is_udt(to):
            self.err("type mismatch" + ("" if not (to == 'Variant' or f == 'Variant') else
                                        ": only user-defined types of public object modules can go into a Variant"),
                     node)
        if is_obj(to):
            if is_obj(f):
                if to == 'Object':
                    return c
                if f == 'Object':
                    return self.c.ocast(c, to)
                if self.c.implements(f[2:], to[2:]):            # class -> its interface: a view
                    return f"vb_oview({c}, {self.c.cls_ref(to)})"
                if self.c.implements(to[2:], f[2:]):           # interface -> class: checked when it runs
                    return self.c.ocast(c, to)
                # unrelated classes: VB6 compiles it and asks the object when it runs (error 13 if it has no such
                # interface; oracle DEV-22/setcls; SimplyVBUnit Set ITest = <TestFixture> that is a TestSuite)
                return self.c.ocast(c, to)
            if f == 'Variant':
                oc = f"vb_v2obj({c})"
                return oc if to == 'Object' else self.c.ocast(oc, to)
            self.err("type mismatch (object required)", node)
        if is_obj(f):
            if to == 'Variant':
                return f"vb_v_obj({c})"
            # (a class of the project without a default member: VB6 compiles it, and it is error 438 when it runs -
            # s = n, l = n + 1, If n = 1: oracle DEV-24/ve, vc1-3)
            return self.conv(E(f"vb_late_o({c}, \"\", VBM_GET, 0, 0)", 'Variant'), to, node)
        if to == 'Variant':
            return {'Integer': f"vb_v_i({c})", 'Long': f"vb_v_l({c})", 'Single': f"vb_v_f({c})",
                    'Double': f"vb_v_d({c})", 'Currency': f"vb_v_c({c})", 'Boolean': f"vb_v_bool({c})",
                    'Byte': f"vb_v_byte({c})", 'String': f"vb_v_s({c})", 'Date': f"vb_v_date({c})",
                    'LongLong': f"vb_v_ll({c})"}[f]
        if f == 'Variant':
            return {'Integer': f"vb_v2i({c})", 'Long': f"vb_v2l({c})", 'Single': f"vb_v2f({c})",
                    'Double': f"vb_v2d({c})", 'Currency': f"vb_v2c({c})", 'Boolean': f"vb_v2bool({c})",
                    'Byte': f"vb_v2byte({c})", 'String': f"vb_v2s({c})", 'Date': f"vb_v2date({c})",
                    'LongLong': f"vb_v2ll({c})"}[to]
        if to == 'String':
            return {'Integer': f"vb_cstr_i({c})", 'Long': f"vb_cstr_i({c})", 'Byte': f"vb_cstr_i({c})",
                    'Single': f"vb_cstr_f({c})", 'Double': f"vb_cstr_d({c})", 'Currency': f"vb_cstr_c({c})",
                    'Boolean': f"vb_cstr_b({c})", 'Date': f"vb_cstr_date({c})", 'LongLong': f"vb_cstr_ll({c})"}[f]
        if f == 'String':
            if to == 'Boolean':
                return f"vb_s2bool({c})"
            if to == 'Date':
                return f"vb_s2date({c})"
            if to == 'LongLong':                # (all its 19 digits: not through a Double)
                return f"vb_s2ll({c})"
            d = E(f"vb_s2d({c})", 'Double')
            return self.conv(d, to, node)
        # numeric (Boolean, Date included) -> numeric
        if to == 'LongLong':
            if f in ('Integer', 'Long', 'Byte', 'Boolean'):
                return f"((vb_i64)({c}))"
            if f == 'Currency':
                return f"vb_cy2ll({c})"
            return f"vb_cll((double)({c}))"
        if f == 'LongLong':
            if to == 'Boolean':
                return f"(({c}) != 0 ? (vb_bool)-1 : (vb_bool)0)"
            if to == 'Currency':
                return f"vb_ll2cy({c})"
            if to == 'Long' and self.noovf:
                return f"((vb_i32)({c}))"
            c, f = f"((double)({c}))", 'Double'     # (outside the range of a Long: overflow either way)
        if f == 'Currency':
            if to == 'Boolean':
                return f"(({c}) != 0 ? (vb_bool)-1 : (vb_bool)0)"
            c, f = f"vb_cy2d({c})", 'Double'
            if to == 'Double':
                return c
        if to == 'Integer':
            if f == 'Long' and self.noovf:     # Remove Integer Overflow Checks: the low 16 bits
                return f"((vb_i16)({c}))"
            return f"vb_cint((double)({c}))" if f in ('Long', 'Single', 'Double', 'Date') else f"((vb_i16)({c}))"
        if to == 'Long':
            return f"vb_clng((double)({c}))" if f in ('Single', 'Double', 'Date') else f"((vb_i32)({c}))"
        if to == 'Byte':
            if f in ('Integer', 'Long', 'Boolean') and self.noovf:
                return f"((vb_u8)({c}))"
            return f"vb_cbyte((double)({c}))"
        if to == 'Single':
            if f in ('Double', 'Date'):         # P-code: error 6 after the store; native code: no check (VB6)
                return f"vb_rf((vb_ld)({c}))" if not self.native else f"((float)({c}))"
            return f"((float)({c}))"
        if to in ('Double', 'Date'):
            return f"((double)({c}))"
        if to == 'Currency':
            return f"vb_ccur((double)({c}))"
        if to == 'Boolean':
            return f"(({c}) != 0 ? (vb_bool)-1 : (vb_bool)0)"
        self.err(f"type mismatch ({f} to {to})", node)

    def cv(self, e, to, node=None):
        return E(self.conv(e, to, node), to)

    # ---------------------------------------------------------------- expressions
    VBA_QUALS = {'vba', 'vb', 'strings', 'datetime', 'math', 'interaction', 'filesystem', 'conversion', 'information',
                 'financial', 'vbrun'}
    LIB_QUALS = {'vba', 'vb', 'vbrun', 'stdole', 'dao', 'adodb', 'adox', 'jro', 'msbind', 'rdo', 'rds', 'rdsserver', 'msrdc', 'msadodclib', 'msdatagridlib',
                 'msdatalistlib', 'msdatareportlib', 'mscomdlg', 'scripting', 'mscomctllib', 'mscomctl2',
                 'msflexgridlib', 'mshierarchicalflexgridlib', 'tabdlg', 'richtextlib', 'mschart20lib', 'mci',
                 'mscommlib', 'picclip', 'comctl3', 'sysinfolib', 'msdbctls', 'msdbgrid', 'stdformat', 'mswinsocklib', 'inetctlsobjects',
                 'msmask', 'msdatarepeaterlib', 'msmapi', 'msxml', 'msxml2', 'mswless', 'threed', 'gaugelib', 'graphlib',
                 'msgrid', 'msoutl', 'spin', 'anibtn', 'keystatlib'}

    def unqual(self, e):
        """VBA.Mid$(...), VB.Screen, DateTime.Now, VBA.FileSystem.Kill ...: the library and module names
        before a name of VBA or VB are left out (when the program has no name of its own like them)"""
        if e is None or e.kind not in ('member', 'apply'):
            return e
        if e.kind == 'apply':
            b = self.unqual(e.base)
            return e if b is e.base else N('apply', e.line, **{**{k: v for k, v in e.__dict__.items()
                                                                   if k not in ('kind', 'line')}, 'base': b})
        # (mPE.HeaderSections(i).Size: the module before an element of its array - robot p48, since 1.3.0)
        base = self.unqual(e.base) if e.base.kind in ('member', 'apply') else e.base
        if base.kind == 'name' and getattr(base, 'suffix', None) is None:
            key = base.name.lower()                 # Module1.Proc: a name of a standard module
            if key in self.c.module_names and key not in self.c.classes and key not in self.locals \
                    and self.c.mscopes.get(key, {}).get(e.name.lower()) is not None:
                return N('name', e.line, name=e.name, suffix=e.suffix, qual_mod=key)
        if base.kind == 'name' and base.name.lower() in self.VBA_QUALS and base.suffix is None:
            key = base.name.lower()
            if self.lookup(base.name, base) is None and key not in self.c.classes and key not in self.c.module_names:
                self.check_lib_member(key, e)
                return N('name', e.line, name=e.name, suffix=e.suffix, lib_qual=True)
        if base.kind == 'name' and base.suffix is None and getattr(self.c, 'tlb_libs', None) and \
                base.name.lower() in self.c.tlb_libs and not getattr(base, 'lib_qual', False):
            # oleexp.SHCreateItemFromParsingName, LbApi.Kernel.lstrlenA, Lib.CONSTANT, Lib.Enum.Const:
            # a referenced type library before a name of its modules (when the program has no such name)
            key, low = base.name.lower(), e.name.lower()
            if self.lookup(base.name, base) is None and key not in self.c.classes and key not in self.c.module_names:
                mods = self.c.tlb_libs[key]
                if low in mods:
                    return N('name', e.line, name=e.name, suffix=e.suffix)              # Lib.Module
                for m in sorted(mods):
                    if self.c.mscopes.get(m, {}).get(low) is not None:
                        return N('name', e.line, name=e.name, suffix=e.suffix, qual_mod=m)
                if low in self.c.consts:
                    return N('name', e.line, name=e.name, suffix=e.suffix, lib_qual=True)
                from .symbols import lib_enums
                if e.suffix is None and low in lib_enums():
                    return N('name', e.line, name=e.name, suffix=e.suffix)              # Lib.Enum(.Const)
        if base.kind == 'name' and base.suffix is None and base.name.lower() == 'global' and (
                getattr(base, 'lib_qual', False) or self.lookup(base.name, base) is None):
            return N('name', e.line, name=e.name, suffix=e.suffix, lib_qual=True)    # VB.Global.Forms: Forms
        if base.kind == 'name' and base.suffix is None and e.suffix is None:
            # DAO.dbText, MSComctlLib.ListViewConstants.lvwReport, MouseButtonConstants.vbLeftButton:
            # a type library or one of its Enums before one of its constants (or Library.Enum.Constant)
            from .symbols import lib_enums
            key, low = base.name.lower(), e.name.lower()
            qual = key in self.LIB_QUALS or (key in lib_enums() and '.' not in key)
            nxt = low in self.c.consts or (key in self.LIB_QUALS and low in lib_enums())
            if qual and nxt and key in self.LIB_QUALS and not getattr(base, 'lib_qual', False):
                self.check_lib_member(key, e)
            if qual and nxt and (getattr(base, 'lib_qual', False) or (
                    self.lookup(base.name, base) is None and key not in self.c.classes
                    and key not in self.c.module_names and ('', key) not in self.c.enum_names
                    and (self.mk, key) not in self.c.enum_names)):
                return N('name', e.line, name=e.name, suffix=e.suffix, lib_qual=True)
        if base is not e.base:
            return N('member', e.line, base=base, name=e.name, suffix=e.suffix)
        return e

    _LIB_STEMS = None

    def check_lib_member(self, lib, e):
        """VBA.ColorConstants, VBA.vbLeftButton: an Enum or a constant of another library -> VB6's compile
        error (ColorConstants and vbLeftButton are VBRUN's)"""
        from .symbols import lib_enums, lib_const_names
        if ProcGen._LIB_STEMS is None:
            base = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'data', 'vb6', 'typelibs')
            ProcGen._LIB_STEMS = {f[:-5].lower(): f[:-5] for f in os.listdir(base) if f.endswith('.json')} \
                if os.path.isdir(base) else {}
        stem = ProcGen._LIB_STEMS.get(lib)
        if stem is None:
            return
        low = e.name.lower()
        if low in lib_enums() and f"{lib}.{low}" not in lib_enums():
            self.err(f"method or data member not found: {e.name}", e)
        if low in self.c.consts and low not in lib_enums() and low not in lib_const_names(stem) and \
                lib in ('vba', 'vbrun', 'vb', 'stdole'):
            self.err(f"method or data member not found: {e.name}", e)

    def expr(self, e, ltr=False):
        hit = self.sched.get(id(e))
        if hit is not None and hit[0] is e:      # a call already evaluated into a temporary
            if not self.dry:
                hit[2] += 1
            return hit[1]
        if self.xdepth == 0 and self.sched_ok and not self.dry:
            r = self.scheduled(e, ltr)
            if r is not None:
                return r
        if e.kind in ('member', 'apply'):
            e = self.unqual(e)
        k = e.kind
        m = getattr(self, 'x_' + k, None)
        if m is None:
            self.err(f"unsupported expression ({k})", e)
        self.xdepth += 1
        try:
            return m(e)
        finally:
            self.xdepth -= 1

    # ---------------------------------------------------------------- order of evaluation (evalorder.py)
    ORDER_TYPES = ('Integer', 'Long', 'Byte', 'Boolean', 'Single', 'Double', 'Currency', 'Date', 'Variant', 'String',
                   'LongLong')
    # functions of VBA whose calls are events: they do something, or read what other calls change
    SIDE_FX = {'rnd', 'inputbox', 'msgbox', 'dir', 'dir$', 'eof', 'lof', 'loc', 'seek', 'input', 'input$', 'inputb',
               'inputb$', 'freefile', 'shell', 'doevents', 'createobject', 'getobject', 'loadpicture', 'timer',
               'now', 'getsetting', 'getallsettings', 'callbyname', 'curdir', 'curdir$', 'filelen', 'filedatetime',
               'getattr', 'err', 'erl', 'environ', 'environ$', 'loadresstring', 'loadresdata', 'loadrespicture'}
    BYREF_FUNCS = {'strptr', 'varptr', 'objptr', 'varptrarray', 'varptrstringarray', 'callbyname', 'ismissing'}
    ORDER_OPS = {'=': '=', '<>': '=', '<': '=', '>': '=', '<=': '=', '>=': '=', 'LIKE': 'Like', 'IS': 'Like',
                 'AND': 'And', 'OR': 'Or', 'XOR': 'Xor', 'EQV': 'Xor', 'IMP': 'Xor', 'MOD': 'Mod'}
    CONST_KINDS = ('num', 'str', 'date', 'bool', 'empty', 'null', 'nothing', 'pre', 'addressof', 'filenum')

    def order_model(self, evs=()):
        mode, noovf = self.c.order[0], self.c.order[1]
        reads = []
        for i, n in enumerate(evs):
            if n.kind == 'name':
                sy = self._lookup_quiet(n)
                if sy is not None and sy.kind == 'var':
                    reads.append(i)
        rd = getattr(self, '_rdevs', set())
        reads += [i for i in sorted(rd) if i not in reads]
        return OrderModel('adv' if mode == 'fast' and noovf else mode, self.handler, self.otype,
                          [i for i, n in enumerate(evs) if self.is_dll_call(n)], getattr(self, '_bcalls', ()), reads,
                          getattr(self, '_lateevs', ()), rd)

    def is_dll_call(self, node):
        """a call of a Declare (or of a type library's module): VB6 makes those first (evalorder.py)"""
        u = self.unqual(node) if node.kind in ('member', 'apply') else node
        nm = u.base if u.kind == 'apply' else u
        if nm.kind == 'member':
            nm = self.unqual(nm)
        if nm.kind != 'name':
            return False
        sy = self._lookup_quiet(nm)
        return sy is not None and sy.kind == 'proc' and bool(getattr(sy, 'dll', False))

    def otype(self, node):
        if node is None:                         # a missing argument
            return 'Variant'
        t = self.dry_type(node)
        return t if t in self.ORDER_TYPES else 'Variant'

    def snapshot(self):
        lists = [self.pre, self.post, self.lines, self.decls, self.cleanup, self.prologue, self.c.protos,
                 self.c.class_support, self.c.static_cnames, self.c.global_cnames, self.dbg_tmps]
        # the AddressOf thunks too: one made while trying keeps its name in addressof but loses its prototype
        # (protos), and the real compile then finds it made and leaves the C without the prototype
        # the vtable calls as Declares (com_vt_decl) too: one made while trying keeps its DV_n but loses its prototype
        vt = self.c.__dict__.setdefault('_vtdecls', {})
        return [(x, len(x)) for x in lists] + [(self.locals, dict(self.locals)),
                                               (self.c.addressof, dict(self.c.addressof)), (vt, dict(vt))]

    @staticmethod
    def rollback(snap):
        for x, n in snap:
            if isinstance(x, dict):              # (an implicit variable made while trying)
                x.clear()
                x.update(n)
            else:
                del x[n:]

    def dry_type(self, node):
        """the type of an expression, compiled without keeping its code"""
        hit = self._dtc.get(id(node))
        if hit is not None and hit[0] is node:
            return hit[1]
        snap, depth = self.snapshot(), self.xdepth
        self.dry += 1
        self.xdepth = 1
        try:
            t = self.expr(node).t
        except Exception:
            t = None
        finally:
            self.rollback(snap)
            self.dry -= 1
            self.xdepth = depth
        self._dtc[id(node)] = (node, t)
        return t

    def _leaf(self, node, evs, method):
        evs.append(node)
        return ('leaf', len(evs) - 1, node, method)

    # (Phase 65 part 3) an expression with a late-bound call: its calls on Object / Variant (_lateevs) and the reads of
    # its variables, elements of arrays and fields of Types as events of their own (_rdevs; evalorder.py, 'rd')
    def _late_base(self, b, depth=0):
        """is b an object VB6 calls late bound (As Object / Variant, what such a call gives)? A control of a form
        (its type library: MSComm1.Input), a variable As Comp.Class of a component of the group (ext_progid) are
        early bound in VB6"""
        if b is None or depth > 8:
            return False
        if b.kind == 'withref':
            wn = getattr(self, 'with_nodes', [])
            return bool(wn) and self._late_base(wn[-1], depth + 1)
        if b.kind == 'paren':
            return self._late_base(b.e, depth + 1)
        t = self.dry_type(b)
        if t not in ('Object', 'Variant') or getattr(t, 'ext_progid', None):
            return False
        # what a control gives (MSRDC1.Resultset.RowCount: the control's type library types it) is early bound too
        nm = b
        for _ in range(12):
            nm = nm.base if nm.kind == 'apply' else nm
            if nm.kind == 'name':
                # a variable As Object / Variant (not one As an interface of a type library: com_t - pa As
                # Direct3DRMPickArray), a function giving one; the runtime's objects (Screen, App ...) are typed
                # (a variable As CodeModule / As a class of a type library the runtime provides: early bound in VB6 -
                # cm.Find(s, sl, ...) & sl reads the new sl, the add-in test t_addin125)
                sy = self._lookup_quiet(nm)
                dt = getattr(sy, 'decl_tname', None) if sy is not None and sy.kind == 'var' else None
                if dt is not None and dt.lower().replace('vba.', '').replace('stdole.', '') not in ('', 'object', 'variant'):
                    return False
                return sy is not None and sy.kind != 'ctl' and not getattr(sy, 'com_t', None)
            if nm.kind != 'member':
                return True
            u = self.unqual(nm)
            if u.kind != 'member':
                return True
            bt = self.dry_type(u.base)
            ci = self.c.classes.get(bt[2:]) if bt and is_obj(bt) and bt != 'Object' else None
            if ci is not None and ci.is_form and u.name.lower() in ci.controls:
                return False                     # (Form1.Text1, Me.MSComm1)
            nm = u.base
        return True

    def _late_node_base(self, node):
        """the object of a call node (o.M args, o.M(a), o(a)), or None"""
        n = node
        if n is not None and n.kind == 'call':
            n = getattr(n, 'target', None)
        if n is None or not hasattr(n, 'kind'):
            return None
        if n.kind == 'apply':
            return n.base.base if n.base.kind == 'member' else n.base
        if n.kind == 'member':
            return n.base
        return None

    def _lleaf(self, node, evs, base):
        r = self._leaf(node, evs, True)
        if base is not None and self._late_base(base):
            self.__dict__.setdefault('_lateevs', set()).add(r[1])
        return r

    def has_late_call(self, e):
        """does e call a member of an Object / a Variant (late bound)?"""
        evs = []
        saved = (self._lread, self._rdevs, self._lateevs, self._brv)
        self._lread, self._rdevs, self._lateevs, self._brv = False, set(), set(), set()
        try:
            self.ev_tree(e, evs)
            return bool(self._lateevs)
        finally:
            self._lread, self._rdevs, self._lateevs, self._brv = saved

    @staticmethod
    def pure_const(a):
        return a.kind in ('num', 'str', 'date', 'bool')

    def lvalue_arg(self, x):
        """an argument that is an element of an array or a field of a Type (the call gets it by reference)"""
        if x.kind == 'apply' and x.base.kind == 'name' and x.args:
            sy = self._lookup_quiet(x.base)
            return sy is not None and sy.kind == 'var' and bool(sy.array)
        if x.kind == 'member':
            u = self.unqual(x)
            if u.kind != 'member':
                return False
            if u.base.kind == 'withref':
                return bool(self.withs) and is_udt(self.withs[-1].t)
            bt = self.dry_type(u.base)
            return bt is not None and is_udt(bt)
        return False

    def _rd(self, node, evs):
        if self.otype(node) not in self.ORDER_TYPES or self.dry_type(node) not in self.ORDER_TYPES:
            return ('var', node)
        evs.append(node)
        self.__dict__.setdefault('_rdevs', set()).add(len(evs) - 1)
        return ('rd', len(evs) - 1, node)

    def _lookup_quiet(self, nm):
        try:
            return self.lookup(nm.name, nm, create=False)
        except VBError:
            return None

    def ev_tree(self, e, evs):
        """the tree of evalorder.py for an expression: its calls that are events go to evs"""
        if e is None:
            return ('const', None)
        if id(e) in self.sched:                  # evaluated already (a part of the statement)
            return ('var', e)
        k = e.kind
        if k == 'named':
            return self.ev_tree(e.e, evs)
        if k == 'paren':
            return self.ev_tree(e.e, evs)
        if k == 'un':
            return ('not' if e.op == 'NOT' else 'neg', self.ev_tree(e.e, evs))
        if k == 'bin':
            return ('bin', self.ORDER_OPS.get(e.op, e.op), self.ev_tree(e.l, evs), self.ev_tree(e.r, evs))
        if k in self.CONST_KINDS:
            return ('const', e)
        if k == 'name':
            return self.ev_name(e, e, evs)
        if k == 'member':
            u = self.unqual(e)
            if u.kind == 'name':
                return self.ev_name(e, u, evs)
            if u.base.kind == 'withref':
                if self.withs and is_udt(self.withs[-1].t):
                    return self._rd(e, evs) if self._lread else ('var', e)
                return self._lleaf(e, evs, u.base)
            if self.ev_count(u.base):
                return self._lleaf(e, evs, u.base)  # a.b().c: the whole chain is one event
            if u.base.kind == 'name' and self._lookup_quiet(u.base) is None:
                if u.base.name.lower() == 'err':  # Err.Number ...: what the calls around it change, in its place
                    return self._leaf(e, evs, True)   # (VB6 oracle DEV-15/l_errord, native code)
                return ('var', e)                # App.Path, an Enum's member
            bt = self.dry_type(u.base)
            if bt is not None and is_udt(bt) and self._lread:
                return self._rd(e, evs)          # (a field of a Type, read)
            if bt is None or is_udt(bt):         # Enum.Member, a field of a Type
                return ('var', e)
            return self._lleaf(e, evs, u.base)
        if k == 'apply':
            return self.ev_apply(e, evs)
        if k == 'withref':
            return ('var', e) if self.withs and is_udt(self.withs[-1].t) else self._lleaf(e, evs, e)
        if k == 'new':
            return self._leaf(e, evs, False)
        if k == 'typeof':
            return ('call', 'typeof', [self.ev_tree(e.e, evs)], e, None, False)
        return ('var', e)

    def ev_count(self, e):
        evs = []
        saved = (self._lread, self._rdevs, self._lateevs)    # (the calls only, not part of the statement's tree)
        self._lread, self._rdevs, self._lateevs = False, set(), set()
        try:
            self.ev_tree(e, evs)
        finally:
            self._lread, self._rdevs, self._lateevs = saved
        return len(evs)

    def ev_name(self, e, nm, evs):
        sy = self._lookup_quiet(nm)
        if sy is None:
            low = nm.name.lower() + (nm.suffix or '' if nm.suffix == '$' else '')
            if B.lookup(nm.name, nm.suffix) is not None:
                return self._leaf(e, evs, False) if low in self.SIDE_FX or nm.name.lower() in self.SIDE_FX \
                    else ('var', e)
            if self.form_builtin(nm.name, nm):
                return self._leaf(e, evs, True)
            return ('var', e)
        if sy.kind in ('proc', 'prop'):
            return self._leaf(e, evs, False)
        if sy.kind == 'const':
            return ('const', e)
        if self._brv and e is nm and sy.kind == 'var' and not sy.array and nm.name.lower() in self._brv:
            # a call may write it: its read is in VB6's order
            return self._rd(e, evs) if self._lread else self._leaf(e, evs, False)
        if self._lread and e is nm and sy.kind == 'var' and not sy.array:
            return self._rd(e, evs)
        return ('var', e)

    def byref_vars(self, e, out):
        """the variables given as they are (a plain name) to a call in e: the call may write them (ByRef)"""
        if e is None or not hasattr(e, 'kind'):
            return out
        if e.kind == 'apply':
            for a in (e.args or []):
                x = a.e if a is not None and a.kind == 'named' else a
                if x is not None and x.kind == 'name':
                    sy = self._lookup_quiet(x)
                    if sy is not None and sy.kind == 'var' and not sy.array:
                        out.add(x.name.lower())
        for v in e.__dict__.values():
            if isinstance(v, N):
                self.byref_vars(v, out)
            elif isinstance(v, list):
                for x in v:
                    if isinstance(x, N):
                        self.byref_vars(x, out)
        return out

    def ev_apply(self, e, evs):
        u = self.unqual(e)
        base = u.base
        args = list(u.args or [])
        def arg_tree(a, byval=False):            # a variable given to the call: the call's own (ByRef)
            x = a.e if a is not None and a.kind == 'named' else a
            if byval and self._lread:            # (a function of VBA: it reads the value - Phase 65 part 3)
                return self.ev_tree(a, evs)
            if self._brv and x is not None and x.kind == 'name' and x.name.lower() in self._brv:
                return ('var', a)
            if self._lread and x is not None and self.lvalue_arg(x):
                return ('var', a)                # (an element of an array, a field of a Type: ByRef too)
            return self.ev_tree(a, evs)
        def call(name, ev, method, lbase=None, byval=False):
            ts = [arg_tree(a, byval) for a in args]
            return ('call', name, ts, e, (self._lleaf(e, evs, lbase) if lbase is not None else
                                          self._leaf(e, evs, method))[1] if ev else None, method)
        if base.kind == 'name':
            sy = self._lookup_quiet(base)
            if sy is not None and sy.kind == 'var' and sy.array:
                if args and self._lread:         # (an element read)
                    return self._rd(e, evs)
                return call('()', False, False) if args else ('var', e)
            if sy is not None and sy.kind == 'var' and sy.storage == 'ret':
                return call(base.name.lower(), True, False)
            if sy is not None and sy.kind in ('proc', 'prop'):
                return call(base.name.lower(), True, False)
            if sy is not None and sy.kind in ('var', 'me', 'formdefault') and is_obj(sy.t):
                return call(base.name.lower(), True, True, base)
            if sy is not None:                   # a Variant holding an array, a control array, ...
                return call('()', False, False)
            low = base.name.lower()
            if B.lookup(base.name, base.suffix) is not None:
                if low in ('abs', 'cdbl', 'clng', 'cint', 'cdate', 'len') and len(args) == 1:
                    return call(low, False, False, byval=True)
                self.__dict__.setdefault('_bcalls', set()).add(id(e))   # (evalorder.py: a function of VBA)
                # (StrPtr(s), VarPtr(x): the variable itself; CallByName passes its arguments ByRef)
                return call(low, low in self.SIDE_FX or low + '$' in self.SIDE_FX, False,
                            byval=low not in self.BYREF_FUNCS)
            if self.form_builtin(base.name, base) or self.comp_global(base.name) is not None:
                return call(low, True, True)
            return ('var', e)
        if base.kind == 'member':
            if self.ev_count(base.base) if base.base.kind != 'withref' else False:
                return self._lleaf(e, evs, base.base)
            bb = base.base
            if bb.kind == 'withref':
                if self.withs and is_udt(self.withs[-1].t):
                    return call('()', False, False)
                return call(base.name.lower(), True, True, bb)
            if bb.kind == 'name' and self._lookup_quiet(bb) is None:
                return call(base.name.lower(), True, True)  # Printer.TextWidth(s), Clipboard.GetText()
            bt = self.dry_type(bb)
            if bt is not None and is_udt(bt):    # t.Arr(i): an element of an array in a Type
                return call('()', False, False)
            return call(base.name.lower(), True, True, bb)
        return self._leaf(e, evs, True)

    def hoistable(self, x):
        return (x.code is not None and x.arr is None and not is_udt(x.t) and not is_arr(x.t) and x.t != 'void'
                and known_type(x.t))

    def hoist_events(self, nodes, order, keys):
        """evaluate the calls nodes[i], i in order, into temporaries; False: one cannot be"""
        for i in order:
            node = nodes[i]
            p0 = len(self.pre)
            self.xdepth += 1
            try:
                x = self.expr(node)
            finally:
                self.xdepth -= 1
            if not self.hoistable(x):
                return False
            t = self.tmp(x.t)
            code = x.code
            if x.ptr is not None and x.t == 'String':      # a variable's value, before a call that may write it
                code = f"vb_scopy({code})"                  # (ByRef, a late call's copy back): its own copy
            elif x.ptr is not None and x.t == 'Variant':
                code = f"vb_vtmp({code})"
            self.pre.append(f"{t} = {code};")
            # an error in a call ends the statement: VB6 does not make the calls after it
            self.pre[p0:] = ["if (!vb_errpend) { " + " ".join(self.pre[p0:]) + " }"]
            self.sched[id(node)] = [node, E(t, x.t), 0]
            keys.append(id(node))
        return True

    def scheduled(self, e, ltr=False):
        """an expression with two calls or more: its calls are evaluated first, into temporaries, in the
        order of VB6 (evalorder.py), then the expression with them; None: compile it as it is"""
        evs = []
        self._brv = self.byref_vars(e, set())
        self._bcalls = set()
        self._lread, self._rdevs, self._lateevs = False, set(), set()
        try:
            tree = self.ev_tree(e, evs)
            # a late-bound call, or a call in P-code: the reads are events too, in VB6's order (Phase 65 part 3: VB6
            # P-code reads a variable in its place, from left to right - oracle VB-TESTS/DEV-65C o2, o4)
            if self._lateevs or (evs and not self.native):
                evs, self._bcalls, self._lread, self._rdevs, self._lateevs = [], set(), True, set(), set()
                tree = self.ev_tree(e, evs)
        finally:
            self._brv = set()
            self._lread = False
        if len(evs) < 2:
            return None
        self._dtc = {}
        m = self.order_model(evs)
        order = m.leaves(tree) if ltr else m.events(tree)
        snap, keys = self.snapshot(), []
        try:
            if self.hoist_events(evs, order, keys):
                self.xdepth += 1
                try:
                    r = self.expr(e)
                finally:
                    self.xdepth -= 1
                if all(self.sched[k][2] for k in keys):
                    return r
            self.rollback(snap)                  # a call the code takes another way: as it is
            return None
        except BaseException:
            self.rollback(snap)
            raise
        finally:
            for k in keys:
                self.sched.pop(k, None)
            self._dtc = {}

    def stmt_hoist(self, e, keys, ltr=False, args=None):
        """evaluate the calls of e (or of the arguments args, as those of a call) into temporaries now, for the
        rest of the statement"""
        evs = []
        self._bcalls = set()
        self._lread, self._rdevs, self._lateevs = False, set(), set()
        try:
            tree = ('call', '()', [self.ev_tree(a, evs) for a in args], None, None, False) if args is not None \
                else self.ev_tree(e, evs)
            if self._lateevs or (evs and not self.native):   # (Phase 65 part 3, as scheduled)
                evs, self._bcalls, self._lread, self._rdevs, self._lateevs = [], set(), True, set(), set()
                tree = ('call', '()', [self.ev_tree(a, evs) for a in args], None, None, False) if args is not None \
                    else self.ev_tree(e, evs)
        finally:
            self._lread = False
        if not evs:
            return True
        self._dtc = {}
        m = self.order_model(evs)
        ok = self.hoist_events(evs, m.leaves(tree) if ltr else m.events(tree), keys)
        self._dtc = {}
        return ok

    def array_reads(self, e, out):
        """the elements of arrays read in e, a(i): VB6 native code computes their indices first"""
        if e is None or not hasattr(e, 'kind'):
            return out
        if e.kind == 'apply' and e.base.kind == 'name' and e.args:
            sy = self._lookup_quiet(e.base)
            if sy is not None and sy.kind == 'var' and sy.array:
                out.append(e)
        for k, v in e.__dict__.items():
            if isinstance(v, N):
                self.array_reads(v, out)
            elif isinstance(v, list):
                for x in v:
                    if isinstance(x, N):
                        self.array_reads(x, out)
        return out

    def x_num(self, e):
        return E(self.c.const_code(e.value, e.type), e.type, const=(e.value, e.type))

    def x_str(self, e):
        return E(self.c.strlit(e.value), 'String', const=(e.value, 'String'))

    def x_bool(self, e):
        return E(self.c.const_code(-1 if e.value else 0, 'Boolean'), 'Boolean', const=(-1 if e.value else 0, 'Boolean'))

    def x_date(self, e):
        v = date_literal(e.text)
        if v is None:
            self.err(f"invalid date literal #{e.text}#", e)
        return E(self.c.const_code(v, 'Date'), 'Date')

    def x_empty(self, e):
        return E('vb_v_empty()', 'Variant')

    def x_null(self, e):
        return E('vb_v_null()', 'Variant')

    def x_filenum(self, e):
        return self.expr(e.e)                     # #1 as an argument: the file number

    def x_paren(self, e):
        r = self.expr(e.e)
        if r.code is None and r.arr is not None:  # (b) of a whole array: its value (x.send (b) - a copy, by value)
            return E(None, r.t, arr=r.arr)
        return E(r.code, r.t, const=r.const, ext=r.ext)   # no pointer: (x) is a value

    def var_ref(self, s):
        """E for a scalar variable symbol"""
        if s.kind == 'me':
            return E('vb_self', s.t)
        if s.kind == 'ctl':
            return E(f'vbf_ctl(vb_self, "{c_utf8(s.name.lower())}")', 'Object')
        if s.kind == 'formdefault':
            k = cident(s.key)
            fn = 'vb_odefault' if self.c.classes[s.key].predeclared else 'vbf_default'
            return E(f"{fn}(&G_FORM_{k}, &CLS_{k})", s.t, ptr=f"&G_FORM_{k}")
        if getattr(s, 'storage', None) == 'field':
            code = f"((C_{cident(s.cls)} *)vb_self)->{s.cname}"
            ptr = '&' + code
            if getattr(s, 'withevents', False):
                return E(code, s.t, ptr=ptr, wev=(s.htable, 'vb_self'))
        elif s.byref:
            code, ptr = f"(*{s.cname})", s.cname
        else:
            code, ptr = s.cname, f"&{s.cname}"
        if getattr(s, "autonew", None) and not s.array:
            return E(self.c.oauto(ptr, s.autonew), s.t, ptr=ptr)
        return E(code, s.t, ptr=ptr, fix=getattr(s, 'fixlen', None))

    def arr_ref(self, s):
        """C pointer to the vbarr of an array variable symbol"""
        if getattr(s, 'storage', None) == 'field':
            return f"&((C_{cident(s.cls)} *)vb_self)->{s.cname}"
        return s.cname if s.byref else f"&{s.cname}"

    def array_temp(self, x, et, node):
        """a temporary array (pointer) with the value of an expression: an array function result or a
        Variant holding an array, for an array parameter"""
        self.ntmp += 1
        a = f"t{self.ntmp}"
        self.decls.append(f"vbarr {a} = {{0}};")
        if x.arr is not None and x.code is None:
            xt = x.t[2:] if is_arr(x.t) else x.t
            if xt != et:
                self.err("type mismatch: arrays of different types", node)
            self.pre.append(f"vb_acopy(&{a}, {x.arr});")
        elif x.t == 'Variant':
            self.pre.append(f"vb_v2arr({x.code}, &{a}, {vt_of(et)});")
        elif x.t == 'String' and et == 'Byte':
            self.pre.append(f"vb_s2barr({x.code}, &{a});")
        else:
            self.err("expected array", node)
        self.cleanup.append(f"vb_afree(&{a});")
        return f"&{a}"

    def locked_array(self, a):
        """the vbarr of a(i) passed ByRef when a is a dynamic array variable (else None)"""
        if a.kind != 'apply' or not a.args or a.base.kind != 'name':
            return None
        sy = self.lookup_quiet(a.base.name) if hasattr(self, 'lookup_quiet') else None
        if sy is None:
            try:
                sy = self.lookup(a.base.name, a.base, create=False)
            except Exception:
                return None
        if sy is None or sy.kind != 'var' or not sy.array or getattr(sy, 'fixed_dims', None) or self.is_fixed_local(sy):
            return None
        return self.arr_ref(sy)

    def array_target(self, e, node):
        """(C pointer to vbarr, element type, dims or None) of an array expression: a name or an
        array inside a Type (p.Scores)"""
        self.target_fixlen = None                # (String * n elements: the length, for ReDim)
        if e.kind == 'name':
            sy = self.lookup(e.name, e)
            if sy is not None and sy.kind == 'var' and sy.storage == 'ret' and is_arr(sy.t):
                self.target_fixlen = None        # the result of the function (Get #f, , F; Erase F)
                return f"&{sy.cname}", sy.t[2:], None
            if sy is not None and sy.kind == 'proc' and is_arr(getattr(sy, 'rt', None) or ''):
                x = self.expr(e)                 # F of a function that gives an array (F() as an argument): its
                if x.arr is not None and x.code is None:   # result, a temporary (Lems64: UpdatePalette(GetGlobalPalette()))
                    return x.arr, (x.t[2:] if is_arr(x.t) else x.t), None
            if sy is None or sy.kind != 'var' or not sy.array:
                self.err(f"expected array: {e.name}", node)
            self.target_fixlen = getattr(sy, 'fixlen', None)
            return self.arr_ref(sy), sy.t, sy.ndims
        if e.kind == 'member':
            x = self.member(e, None, e)
            if x.arr is not None:
                self.target_fixlen = x.fix
                # (o.Contents of a Property Get / Function As Byte(): its result, an array type 'A:Byte')
                return x.arr, (x.t[2:] if is_arr(x.t) else x.t), None
        if e.kind == 'apply' and not e.args:     # Erase a()
            return self.array_target(e.base, node)
        if e.kind == 'pre' and e.value.arr is not None and e.value.code is None:   # (an argument made already: r.Data)
            return e.value.arr, e.value.t, None
        self.err("expected array", node)

    def x_name(self, e):
        s = self.lookup(e.name, e)
        if s is None:
            fm = self.form_builtin(e.name, e) if not e.suffix else None
            if fm:                                   # Left inside a form is Me.Left, not the function
                return self.late(E('vb_self', 'O:' + self.cls), fm, [], e, 'VBM_GET')
            b = B.lookup(e.name, e.suffix)
            if b:
                return b(self, e, [])
            if e.name.lower() in ('err',):
                return E('vb_err_number()', 'Long')
            if e.name.lower() == 'app':              # ShowAbout App, Me: App as an object
                return E(self.c.app_object(), 'Object')
            if e.name.lower() == 'global' and not e.suffix:     # Set g = VB.Global
                return E('vb_global_obj()', 'Object')
            if e.name.lower() == 'dbengine' and 'dao' in self.c.typelibs:
                return E('vb_dao_dbengine()', 'O:dao.dbengine')
            if e.name.lower() == 'rdoengine' and 'rdo' in self.c.typelibs:
                return E('vb_rdo_engine()', 'O:rdo.engine')
            g = self.comp_global(e.name)
            if g is not None:
                return self.late(g, e.name.lower(), [], e, 'VBM_GET')
            fm = self.form_builtin(e.name, e)
            if fm:
                return self.late(E('vb_self', 'O:' + self.cls), fm, [], e, 'VBM_GET')
            s = self.implicit_var(e.name, e.suffix, e)
        if s.kind == 'const':
            if s.t == 'String' and s.value == '' and s.name.lower() == 'vbnullstring':
                return E("((vbs){ 0, 0, 0 })", 'String', const=('', 'String'))   # a null pointer (StrPtr = 0)
            return E(self.c.const_code(s.value, s.t), s.t, const=(s.value, s.t))
        if s.kind in ('me', 'ctl', 'formdefault'):
            return self.var_ref(s)
        if s.kind == 'proc':
            if s.pkind == 'sub':
                self.err(f"expected function or variable: {s.name} is a Sub", e)
            return self.call_proc(s, [], e)
        if s.kind == 'prop':
            return self.prop_get(s, [], e)
        if s.kind == 'var':
            self.check_suffix(s, e)
            if s.array:
                return E(None, 'A:' + s.t, arr=self.arr_ref(s))     # the whole array (assignment, Join ...)
            if s.storage == 'ret' and is_arr(s.t):   # a = F in Function F() As Long(): its result so far
                return E(None, s.t, arr=f"&{s.cname}")
            return self.var_ref(s)
        if s.kind == 'enum':
            self.err(f"type mismatch: {s.name} is an Enum", e)    # (VB6: "x" & EnumName)
        self.err(f"invalid use of {s.name}", e)

    FORM_BUILTINS = {'caption', 'show', 'hide', 'visible', 'enabled', 'left', 'top', 'width', 'height', 'scalewidth',
                     'scaleheight', 'controls', 'name', 'tag', 'refresh', 'cls', 'move', 'setfocus', 'zorder', 'hwnd',
                     'windowstate', 'backcolor', 'forecolor', 'activecontrol', 'mousepointer', 'icon', 'keypreview',
                     'font', 'fontname', 'fontsize', 'fontbold', 'fontitalic', 'fontunderline', 'fontstrikethru',
                     'currentx', 'currenty', 'scalemode', 'scaleleft', 'scaletop', 'point', 'textwidth', 'textheight',
                     'drawwidth', 'drawstyle', 'drawmode', 'fillstyle', 'fillcolor', 'autoredraw', 'fonttransparent',
                     'image', 'picture', 'borderstyle', 'popupmenu', 'printform', 'scalex', 'scaley', 'appearance',
                     'activeform', 'arrange', 'autoshowchildren', 'mdichild', 'minbutton', 'maxbutton', 'controlbox',
                     'showintaskbar', 'moveable', 'startupposition', 'paint', 'icon', 'whatsthisbutton',
                     'whatsthishelp', 'whatsthismode', 'helpcontextid',
                     'validatecontrols', 'mousepointer', 'drag', 'dragmode', 'hdc', 'paintpicture', 'mouseicon', 'count',
                     'linkmode', 'linktopic'}
    UCTL_BUILTINS = {'ambient', 'extender', 'propertychanged', 'canpropertychange', 'size', 'parent',
                     'parentcontrols', 'backstyle', 'hasdc', 'clipcontrols', 'accesskeys', 'eventsfrozen',
                     'containedcontrols', 'canGetFocus', 'forwardfocus', 'controlcontainer', 'maskcolor',
                     'maskpicture', 'palette', 'palettemode', 'toolboxbitmap', 'windowless', 'invisibleatruntime',
                     'hyperlink', 'righttoleft', 'scalemode', 'olemousepointer', 'asyncread', 'cancelasyncread',
                     'containerhwnd'}
    # (ContainerHwnd without UserControl.: wqweto's AlphaBlendImage, NinePatch, VBTixyLand, FlexContainer)
    PPG_BUILTINS = {'changed', 'selectedcontrols', 'standardsize'}   # a property page (.pag)
    # a user document (.dob, Phase 56): its own members of VB6's UserDocument
    UDOC_BUILTINS = {'hyperlink', 'parent', 'propertychanged', 'asyncread', 'cancelasyncread', 'viewportleft',
                     'viewporttop', 'viewportwidth', 'viewportheight', 'minwidth', 'minheight', 'scrollbars',
                     'hscrollsmallchange', 'vscrollsmallchange', 'continuousscroll', 'setviewport', 'scalemode',
                     'hasdc', 'clipcontrols', 'palette', 'palettemode', 'righttoleft', 'olemousepointer'}

    def form_builtin(self, name, node=None):
        """an unqualified built-in member of the form inside its own code (Caption = "x", Hide)"""
        if getattr(node, 'lib_qual', False):     # VBA.Left is the function, not Me.Left
            return None
        if self.cls and self.c.classes[self.cls].is_form and name.lower() in self.FORM_BUILTINS:
            return name.lower()
        if self.cls and self.c.classes[self.cls].is_udoc:
            return name.lower() if name.lower() in self.UDOC_BUILTINS else None
        if self.cls and self.c.classes[self.cls].is_uctl and name.lower() in {b.lower() for b in self.UCTL_BUILTINS}:
            return name.lower()
        if self.cls and self.c.classes[self.cls].is_ppg and name.lower() in self.PPG_BUILTINS:
            return name.lower()
        if self.cls and name.lower() in ('datamembers', 'datamemberchanged'):   # a class that is a data source
            ci = self.c.classes[self.cls]
            if not ci.is_form and not ci.is_uctl and 'class_getdatamember' in ci.members:
                return name.lower()
        return None

    def prop_get(self, prop, args, node, self_code=None):
        if prop.get is None:
            self.err(f"invalid use of property: {prop.name} has no Property Get", node)
        return self.call_proc(prop.get, args, node, self_code=self_code)

    def check_suffix(self, s, e):
        from .lexer import SUFFIX_TYPE
        if e.suffix and SUFFIX_TYPE[e.suffix] != s.t:
            self.err(f"type-declaration character does not match declared data type: {e.name}{e.suffix}", e)

    def variant_elem(self, x):
        """v(i, ...) of a Variant variable (no array) with pure indexes: an element of the array it holds"""
        if x.kind != 'apply' or not x.args or x.base.kind != 'name':
            return False
        if not all(g is not None and g.kind != 'named' and self.pure(g) for g in x.args):
            return False
        sy = self._lookup_quiet(x.base)
        return sy is not None and sy.kind == 'var' and not sy.array and sy.t == 'Variant' \
            and getattr(sy, 'storage', None) != 'ret'

    def order_args(self, args):
        """VB evaluates the arguments of a call from left to right, C in any order: with two or more
        arguments that call something, all but the last of them are evaluated first, into temporaries"""
        if not args:
            return args
        exprs = [(a.e if a is not None and a.kind == 'named' else a) for a in args]
        imp = [i for i, x in enumerate(exprs) if x is not None and not self.pure(x) and not self.variant_elem(x)]
        if not imp or imp == [len(args) - 1]:
            return args
        out = list(args)
        for i in (imp if imp[-1] != len(args) - 1 else imp[:-1]):
            x = self.expr(exprs[i], ltr=True)     # (an argument but the last: its calls from left to right)
            if (x.code is not None and x.arr is None and not is_udt(x.t) and not is_arr(x.t) and x.t != 'void'
                    and known_type(x.t) and x.ptr is None):     # (not a variable: it goes ByRef)
                t = self.tmp(x.t)
                self.pre.append(f"{t} = {self.conv(x, x.t)};")
                x = E(t, x.t)
            p = _Pre(x)
            p.orig = exprs[i]                     # (what it was: ByVal Text1.Text for a Declare, ctl_prop_type)
            if args[i].kind in ('paren', 'filenum'):     # ByVal x, #1: the mark stays
                p = N(args[i].kind, args[i].line, e=p)
            out[i] = N('named', args[i].line, name=args[i].name, e=p) if args[i].kind == 'named' else p
        return out

    def x_apply(self, e):
        base = e.base
        if e.args:
            e = N('apply', e.line, base=base, args=self.order_args(e.args))
        if base.kind == 'name':
            s = self.lookup(base.name, base)
            if s is not None and s.kind == 'var' and s.array:
                if not e.args:                       # a(): the whole array (UBound(a()), f(a()) ...)
                    return self.expr(base)
                return self.array_elem(s, e.args, e)
            if s is not None and s.kind == 'var' and s.storage == 'ret':
                # recursive call: the function's own name with arguments
                return self.call_proc(self.sym, e.args, e)
            if s is not None and s.kind == 'proc':
                if s.pkind == 'sub':
                    self.err(f"expected function or variable: {s.name} is a Sub", e)
                if e.args and not s.params and not getattr(s, 'dll', False) and (
                        is_obj(s.rt or '') or s.rt in ('Object', 'Variant')):
                    # Coll(1) with Function Coll() As Collection: the default member of what it gives (VB6:
                    # oracle DEV-24/ve)
                    return self.default_member(self.call_proc(s, [], e), e.args, e)
                return self.call_proc(s, e.args, e)
            if s is not None and s.kind == 'prop':
                if e.args and s.get is not None and not s.get.params and (
                        is_obj(s.get.rt or '') or s.get.rt in ('Object', 'Variant')):
                    # Menus(i) with Property Get Menus() As Collection: the default member of what it gives
                    return self.default_member(self.prop_get(s, [], e), e.args, e)
                if e.args and s.get is not None and not s.get.params and not str(s.get.rt or '').startswith('A:'):
                    b = B.lookup(base.name, base.suffix)
                    if b:                        # Left(Text, 2) in a user control with Property Get Left() As
                        return b(self, base, e.args)   # Single: VBA's Left, as VB6 compiles it (VBCCR)
                return self.prop_get(s, e.args, e)
            if s is not None and s.kind in ('var', 'me', 'ctl', 'formdefault') and (is_obj(s.t) or s.t == 'Variant'):
                return self.default_member(self.var_ref(s), e.args, e)
            if s is None:
                b = B.lookup(base.name, base.suffix)
                if b:
                    return b(self, base, e.args)
                fm = self.form_builtin(base.name, base)
                if fm:
                    return self.late(E('vb_self', 'O:' + self.cls), fm, e.args, e, 'VBM_GET')
                g = self.comp_global(base.name)
                if g is not None:
                    return self.late(g, base.name.lower(), e.args, e, 'VBM_GET')
                if not self.explicit and base.name.lower() not in B.KNOWN_VBA:
                    self.err(f"Sub or Function not defined: {base.name}", e)   # (VB6 too, without Option Explicit)
                self.err(f"{base.name} is not supported yet" if base.name.lower() in B.KNOWN_VBA
                         else f"Sub or Function not defined: {base.name}", e)
            self.err(f"expected array or function: {base.name}", e)
        if base.kind == 'member':
            return self.member(base, e.args, e)
        if base.kind in ('apply', 'withref'):    # f(1)(2), !Field in With: default member of the object
            x = self.expr(base)
            if x.code is None and x.arr is not None and e.args:   # Split(s, ",")(2): an element of the result
                return self.elem_ref(x.arr, x.t[2:] if is_arr(x.t) else x.t, None, e.args, e)
            return self.default_member(x, e.args, e)
        self.err("expected: function, array or method", e)

    def default_needs_args(self, t):
        """the default member of class t takes an argument that is not Optional (Item of a Collection)"""
        if t in ('O:collection', 'O:scripting.dictionary'):
            return True
        ci = self.c.classes.get(t[2:]) if t.startswith('O:') else None
        if ci is None or not ci.defmember:
            return False
        m = ci.members.get(ci.defmember.lower())
        if m is None:
            return False
        procs = [m] if m.kind == 'proc' else [p for p in (getattr(m, 'let', None), getattr(m, 'get', None)) if p]
        if not procs:
            return False
        p = procs[0]
        params = p.params[:-1] if getattr(p, 'pkind', '') in ('property let', 'property set') else p.params
        return any(not getattr(a, 'optional', False) and not getattr(a, 'paramarray', False) for a in params)

    def default_member(self, obj, args, node, kind='VBM_GET', value=None):
        """obj(args): the default member (Item of a Collection, VB_UserMemId = 0 of a class)"""
        t = obj.t
        if obj.code is None and obj.arr is not None and args and kind in ('VBM_GET', 'VBM_METHOD'):
            return self.elem_ref(obj.arr, t[2:] if is_arr(t) else t, None, args, node)   # f()(i): an element
        if t not in ('Object', 'Variant') and t.startswith('O:') and t[2:] in self.c.classes:
            ci = self.c.classes[t[2:]]
            if not ci.defmember and ci.is_form and args:   # Form2!Combo1, Form2("Text1"): a control of the form
                ctl = self.late(obj, 'controls', args, node, 'VBM_GET')
                if kind in ('VBM_GET', 'VBM_METHOD'):
                    return ctl
                return self.late(ctl, '', [], node, kind, value)
            if not ci.defmember:
                self.err(f"{ci.name} has no default member", node)
            return self.member_of(obj, ci.defmember, args, node, kind, value)
        if t == 'Variant':                      # v(i): an element of an array in the Variant (or a default member)
            vals = ['vb_v_missing()' if a is None else self.conv(self.expr(a), 'Variant', a) for a in (args or [])]
            argv = f"{len(vals)}, (vbvar[]){{ {', '.join(vals)} }}" if vals else "0, 0"
            if kind in ('VBM_GET', 'VBM_METHOD'):
                return E(f"vb_v_index({obj.code}, {argv})", 'Variant')
            if obj.ptr is None:                  # !Field = v in With .Recordset: the object's default member
                return self.late(obj, '', args, node, kind, value)
            return E(f"vb_v_setindex({obj.ptr}, {self.conv(value, 'Variant', node)}, {argv}, "
                     f"{1 if kind == 'VBM_SET' else 0})", 'void')
        return self.late(obj, '', args, node, kind, value)

    def x_member(self, e):
        return self.member(e, None, e)

    def with_target(self, node):
        if not self.withs:
            self.err("invalid or unqualified reference (. outside With)", node)
        return self.withs[-1]

    def member_base(self, m):
        if m.base.kind == 'withref':
            return self.with_target(m)
        return self.expr(m.base)

    def comp_global(self, name, proj=None):
        """a member of a GlobalMultiUse class of a component, used without an object (Twice(2) or
        Lib.Twice(2)): the expression of that class's one object, or None"""
        low = name.lower()
        if proj is None and 'dao' in self.c.typelibs and (low in DAO_GLOBALS or (
                'dao25' in self.c.typelibs and low in DAO25_GLOBALS)) and not self.c.classes.get(low):
            return E('vb_dao_dbengine()', 'O:dao.dbengine')
        for comp in self.c.components:
            if proj is not None and comp.name.lower() != proj.lower():
                continue
            for ci in comp.classes.values():
                if getattr(ci, 'global_ns', False) and low in ci.members:
                    return E(f'vb_component_global("{c_utf8(comp.name.lower())}.{c_utf8(ci.name.lower())}")', 'Object')
        from .symbols import ext_appobject
        doc, co = ext_appobject(name, proj)          # TypeLibInfoFromFile of TLBINF32 (wqweto's UMMM, VbCodeLines)
        own = own_coclass((co or {}).get('guid', '')) if doc is not None else None
        if own:                                      # GetObjectContext: AppServer of COM+, the runtime's own (mts.c)
            return E(f'vb_own_appobject({own}())', 'Object')
        if doc is not None:
            # an object of COM (RC6's Cairo, axisdj's testButton): on Linux lbcomhost.exe goes next to the program
            self.c.uses_com = True
            return E(f'vb_appobject("{c_utf8(doc["library"] + "." + co["name"])}")', 'Object')
        return None

    # members of the Extender of a control (Counter1.Left ...): not the user control's own
    EXTENDER = {'name', 'index', 'tag', 'parent', 'left', 'top', 'width', 'height', 'visible', 'move', 'zorder',
                'setfocus', 'tabindex', 'tabstop', 'container', 'tooltiptext', 'dragicon', 'dragmode', 'drag',
                'helpcontextid', 'whatsthishelpid', 'cancel', 'default', 'causesvalidation', 'object',
                'datafield', 'datamember', 'datasource', 'datachanged', 'dataformat', 'showwhatsthis'}

    # (Phase 62b) VB6's Extender of a control of another .ocx (oracle DEV-62b/cmem: vbalGrid, vbalImageList)
    EXTENDER_AX = {'name', 'index', 'tag', 'parent', 'object', 'left', 'top', 'width', 'height', 'visible', 'container',
                   'tabindex', 'tabstop', 'tooltiptext', 'helpcontextid', 'whatsthishelpid', 'dragicon', 'dragmode',
                   'drag', 'move', 'zorder', 'setfocus', 'showwhatsthis', 'causesvalidation'}
    EXTENDER_INVIS = {'name', 'index', 'tag', 'parent', 'object'}
    EXTENDER_DATA = {'datafield', 'datasource', 'datamember', 'datachanged', 'dataformat'}

    def static_class(self, base, ax=False):
        """(ClassInfo, is a control) of an expression whose class VB6 knows when it compiles, though it
        is late bound in C: a user control on the form, a variable As Lib.Class / As UserCtl; ax: also a control of
        another .ocx (a namespace of its members: check_member)"""
        name = base.base if base.kind == 'apply' else base
        owner = self.cls
        if name.kind == 'member' and name.base.kind in ('name', 'me'):
            # Form1.IMCanvas1 / Me.IMCanvas1: a user control on a form of the project (the DX7 SDK fireworks sample)
            on = 'me' if name.base.kind == 'me' else name.base.name.lower()
            owner = self.cls if on == 'me' else on
            fi = self.c.classes.get(owner) if owner else None
            shadow = self._lookup_quiet(name.base) if on != 'me' else None
            if fi is None or not getattr(fi, 'is_form', False) or getattr(fi, 'is_uctl', False) or \
                    (shadow is not None and shadow.kind == 'var' and getattr(shadow, 'scope', '') == 'local'):
                return None
            cls = fi.ctl_cls.get(name.name.lower())
            sy = None
        elif name.kind != 'name':
            return None
        else:
            sy = self.lookup(name.name, name)
            if sy is None:
                return None
            cls = None
        if (sy is None or sy.kind == 'ctl') and owner:
            if sy is not None:
                cls = self.c.classes[owner].ctl_cls.get(name.name.lower())
            if cls and self.c.is_ax(SimpleNamespace(cls=cls)):
                if ax:                           # (Phase 62b) a control of another .ocx whose type library lbvc has
                    mem = self.c.ax_members(cls)
                    if mem is not None:
                        invis = name.name.lower() in getattr(self.c.classes[owner], 'ctl_invis', ())
                        return SimpleNamespace(ax=True, members=mem[0], bindable=mem[1], invis=invis), True
                return None
            if cls and cls.lower() in getattr(self.c, 'uctl_names', ()):
                proj, _, short = cls.lower().rpartition('.')
                ci = self.c.classes.get(short) if proj == self.c.project_name.lower() else None
                if ci is None:
                    for comp in self.c.components:
                        if comp.name.lower() == proj:
                            ci = comp.classes.get(short)
                return (ci, True) if ci is not None else None
            return None
        if sy.kind == 'var' and base.kind == 'name' and getattr(sy, 'ext', None) is not None:
            return sy.ext, False
        return None

    def ctl_prop_type(self, node):
        """Text1.Text, Me.Text1.Text, Form1.Label1.Caption: the type of the property of an intrinsic control (VB
        library), or None"""
        if node is not None and node.kind == 'pre':
            node = getattr(node, 'orig', None)
        if node is not None and node.kind == 'paren':
            node = node.e
        if node is None or node.kind != 'member':
            return None
        b = node.base
        if b.kind == 'member' and b.base.kind in ('name', 'me'):      # Me.Text1 / Form1.Text1
            owner = self.cls if b.base.kind == 'me' or b.base.name.lower() == 'me' else b.base.name.lower()
            ci, cname = self.c.classes.get(owner), b.name.lower()
        elif b.kind == 'name':
            sy = self._lookup_quiet(b)
            if sy is None or sy.kind != 'ctl' or not self.cls:
                return None
            ci, cname = self.c.classes.get(self.cls), b.name.lower()
        else:
            return None
        if ci is None or not getattr(ci, 'is_form', False):
            return None
        cls = (getattr(ci, 'ctl_cls', {}) or {}).get(cname)
        if not cls or not cls.lower().startswith('vb.'):
            return None
        from .symbols import vb_prop_type
        return vb_prop_type(cls[3:], node.name)

    def std_prop_type(self, node):
        """oFont.Name (oFont As StdFont), pic.Handle (As StdPicture): the type of the property, or None"""
        while node is not None and node.kind in ('pre', 'paren'):
            node = getattr(node, 'orig', None) if node.kind == 'pre' else node.e
        if node is None or node.kind != 'member' or node.base.kind != 'name':
            return None
        sy = self._lookup_quiet(node.base)
        if sy is None or sy.kind != 'var' or getattr(sy, 'array', False):
            return None
        kind = getattr(sy, 'std_t', None)
        return STD_PROPS[kind].get(node.name.lower()) if kind else None

    def check_member(self, m, node):
        """VB6: Method or data member not found, for a class it binds early"""
        st = self.static_class(m.base, ax=True)
        if st is None:
            return
        ci, is_ctl = st
        low = m.name.lower()
        if getattr(ci, 'ax', False):
            # (Phase 62b, VB6 oracle VB-TESTS/DEV-62b/cmem) a foreign control: the members of its type library and of
            # VB6's Extender - for a control invisible at run time only Name, Index, Tag, Parent, Object; the data
            # members only for a control with a bindable property; Cancel / Default (a control that acts like a button:
            # the registry says it, not the type library) are let through
            if low in ci.members:
                return
            ext = self.EXTENDER_INVIS if ci.invis else self.EXTENDER_AX
            if low in ext or (not ci.invis and (low in ('cancel', 'default') or
                                                (ci.bindable and low in self.EXTENDER_DATA))):
                return
            if low in ('count', 'ubound', 'lbound', 'item') and m.base.kind == 'name':
                return                           # (a control array)
            self.err(f"method or data member not found: {m.name}", node)
            return
        sy = ci.members.get(low)
        if sy is not None and getattr(sy, 'public', False) and sy.kind in ('var', 'proc', 'prop'):
            return
        if is_ctl and (low in self.EXTENDER or low in ('count', 'ubound', 'lbound', 'item')):
            return                               # (Count ...: of a control array of user controls)
        self.err(f"method or data member not found: {m.name}", node)

    def member(self, m, args, node, kind='VBM_GET', value=None):
        self.check_member(m, node)
        if m.base.kind == 'name' and ((m.base.name.lower() == 'usercontrol' and self.cls and self.c.classes[self.cls].is_uctl)
                                      or (m.base.name.lower() == 'userdocument' and self.cls and
                                          self.c.classes[self.cls].is_udoc)
                                      or (m.base.name.lower() == 'propertypage' and self.cls and
                                          self.c.classes[self.cls].is_ppg)):
            sy = self.lookup(m.base.name, m.base)
            if sy is not None and sy.kind == 'me':   # UserControl.Enabled: the built-in member, not the class's own
                return self.late(E('vb_self', 'Object'), m.name.lower(), args, node, kind, value,
                                 callfn='vbf_uc_member')
        if m.base.kind == 'name' and m.base.name.lower() == 'error' and not m.base.suffix \
                and self.lookup(m.base.name, m.base) is None and self.comp_global(m.name, m.base.name) is None:
            # Error.Number: Error() gives a Variant (a String), so VB6 makes the program and the member is
            # error 424 (Object required) when it runs (compile-6.8 c16)
            return E("(vb_raise(424), vb_v_empty())", 'Variant')
        if m.base.kind == 'name' and self.lookup(m.base.name, m.base) is None:
            g = self.comp_global(m.name, m.base.name)
            if g is not None:
                return self.late(g, m.name.lower(), args, node, kind, value)
        if m.base.kind == 'name' and kind == 'VBM_GET' and not args:
            # EnumName.Member: the constant (an Enum of the program or of a type library)
            sy = self.lookup(m.base.name, m.base)
            bl = m.base.name.lower()
            is_enum = (sy is not None and sy.kind == 'enum') or (sy is None and (
                (self.mk, bl) in self.c.enum_names or ('', bl) in self.c.enum_names or bl in self.c.comp_enums))
            if is_enum and sy is not None and m.name.lower() in (getattr(sy, 'members', None) or {}):
                # ErrorCode.Argument inside a class with a Sub Argument (SimplyVBUnit's ErrorHelper): that Enum's
                v = sy.members[m.name.lower()]
                return E(self.c.const_code(v, 'Long'), 'Long', const=(v, 'Long'))
            if is_enum:
                cv = self.c.lookup_const(m.name, self.mk, None)
                if cv is not None:
                    return E(self.c.const_code(cv[0], cv[1]), cv[1], const=cv)
        if m.base.kind == 'name' and kind == 'VBM_GET':
            obj = m.base.name.lower()
            if self.lookup(m.base.name, m.base) is None:
                h = B.lookup_member(obj, m.name.lower())
                if h:
                    return h(self, node, args or [])
                if obj == 'err' and m.name.lower() not in ('number', 'description', 'source', 'helpfile', 'helpcontext',
                                                           'lastdllerror', 'clear', 'raise'):
                    # Err.numer: VB6 compiles it (the Err object is late bound) and it is error 438 when it runs
                    return E("(vb_raise(438), vb_v_empty())", 'Variant')
                if obj in ('err', 'app', 'debug'):
                    self.err(f"{self.describe(m)} is not supported yet", node)
        cc = self.com_early(m, kind if not args else 'VBM_GET')
        if cc is None and kind in ('VBM_GET', 'VBM_METHOD'):
            vt = self.com_vtcall(m, args, node)   # a member only a Declare can call (void *, records ...)
            if vt is not None:
                return vt
        if cc is not None:                       # x.Member of x As Lib.IFace: through its vtable (VB6)
            fn, np = cc
            b = self.member_base(m)
            if b.t == 'Variant':                 # what an early-bound member gave (mb.GetFace(0).GetVertexCount)
                b = E(self.conv(b, 'Object', node), 'Object')
            if b.t == 'Object':
                if args and np == 0:             # x.Attributes(0): the default member of what Attributes gives
                    got = self.late(b, m.name.lower(), [], node, 'VBM_GET', None, callfn=fn)
                    return self.default_member(got, args, node, kind, value)
                if args and kind != 'VBM_GET':
                    cc = self.com_early(m, kind)
                    if cc is None:
                        return self.member_of(b, m.name, args, node, kind, value)
                    fn = cc[0]
                return self.late(b, m.name.lower(), args, node, kind, value, callfn=fn)
        b = self.member_base(m)
        self.dao_restricted(b.t, m.name, node)
        return self.member_of(b, m.name, args, node, kind, value)

    # the members of DAO 2.x that DAO 3.51 and 3.6 have restricted: only the DAO 2.5/3.51 Compatibility Library of a
    # VB3 project has them (VB6 oracle VB-TESTS/DEV-43 d1, d2: a compile error)
    DAO_COMPAT = {'O:dao.database': {'createdynaset', 'createsnapshot', 'opentable', 'listtables', 'listfields',
                                     'executesql', 'openquerydef', 'deletequerydef', 'begintrans', 'committrans',
                                     'rollback'},
                  'O:dao.recordset': {'createdynaset', 'createsnapshot', 'listfields', 'listindexes'},
                  'O:dao.querydef': {'createdynaset', 'createsnapshot', 'listparameters'},
                  'O:dao.dbengine': {'freelocks', 'setdefaultworkspace', 'setdataaccessoption'}}

    def dao_restricted(self, t, name, node):
        if t in self.DAO_COMPAT and name.lower() in self.DAO_COMPAT[t] and 'dao25' not in self.c.typelibs:
            self.err("Function or interface marked as restricted, or the function uses an Automation type not "
                     "supported in Visual Basic", node)

    def com_expr_iface(self, node, depth=0):
        """the interface of a type library an expression is statically of (x As Lib.IFace, x.Member that gives one),
        as com_static_iface gives it, or None"""
        if node is None or depth > 16:
            return None
        if node.kind == 'withref':                  # .Member in With x.Member(...): what the With names
            wi = getattr(self, 'with_ifaces', None)
            return wi[-1] if wi else None
        if node.kind == 'name':
            sy = self._lookup_quiet(node)
            if sy is not None and sy.kind not in ('var', 'proc') and getattr(sy, 'get', None) is not None:
                sy = sy.get                      # a Property Get of the module (screenSurface of the DX7 SDK IMCanvas)
            ct = getattr(sy, 'com_t', None) if sy is not None and (sy.kind == 'var' and not sy.array or sy.kind == 'proc') else None
            return self.c.com_static_iface(ct) if ct else None
        if node.kind == 'apply' and node.base.kind == 'name':   # s(i) of Dim s() As Lib.IFace; F(x) As Lib.IFace
            sy = self._lookup_quiet(node.base)
            if sy is not None and (sy.kind == 'var' and sy.array and node.args or sy.kind == 'proc'):
                ct = getattr(sy, 'com_t', None)
                return self.c.com_static_iface(ct) if ct else None
        f = self.udt_field_of(node)                 # t.Surf / t.Surfs(i) of a Type: the field's interface
        if f is not None:
            ct = getattr(f, 'com_t', None)
            return self.c.com_static_iface(ct) if ct else None
        m, base = None, None
        if node.kind == 'member':
            m, base = node, node.base
        elif node.kind == 'apply' and node.base.kind == 'member':
            m, base = node.base, node.base.base
        if m is None:
            return None
        sb = base                                   # RMCanvas1.D3DRM of a user control (a component class):
        if sb is not None and sb.kind == 'withref':  # its Function D3DRM() As Direct3DRM3
            wn = getattr(self, 'with_nodes', None)
            sb = wn[-1] if wn else None
        st = self.static_class(sb) if sb is not None and sb.kind in ('name', 'apply', 'member') else None
        if st is None and sb is not None and sb.kind in ('name', 'member', 'apply'):
            try:                                     # w.m_cameraFrame of w As RMWindow (a class of the program)
                bt = self.dry_type(sb)
            except Exception:                        # noqa: BLE001
                bt = None
            ci = self.c.classes.get(bt[2:]) if bt and bt.startswith('O:') else None
            st = (ci, False) if ci is not None else None
        if st is not None and st[0] is not None:
            sy = st[0].members.get(m.name.lower())
            g = sy if sy is not None and sy.kind in ('proc', 'var') else getattr(sy, 'get', None) if sy is not None else None
            ct = getattr(g, 'com_t', None) if g is not None and getattr(g, 'public', True) else None
            return self.c.com_static_iface(ct) if ct else None
        par = self.com_expr_iface(base, depth + 1)
        if par is None:
            return None
        mem = self.c.com_member(par, m.name.lower(), 'VBM_GET')
        if mem is None:
            return None
        res = self.c.com_ret_iface(par, mem)
        nparams = sum(1 for p in mem['sig']['params'] if not (len(p) > 3 and p[3] & 8))
        if res is not None and node.kind == 'apply' and node.args and nparams == 0:
            dm = next((x for x in res['members'] if x.get('memid') == 0 and x.get('invoke', 'func') in ('get', 'func')
                       and x['sig']['ret'][0] == 25), None)       # x.Attributes(0): of the default member
            res = self.c.com_ret_iface(res, dm) if dm is not None else None
        return res

    def udt_field_of(self, node):
        """the field of a Type that node (t.Surf, t.Surfs(i)) is, or None"""
        m = node if node.kind == 'member' else node.base if node.kind == 'apply' and node.base.kind == 'member' else None
        if m is None or m.base is None or m.base.kind not in ('name', 'member', 'apply', 'withref'):
            return None
        if node.kind == 'apply' and not node.args:
            return None
        try:
            bt = self.dry_type(m.base)
        except Exception:                        # noqa: BLE001
            return None
        if not bt or not is_udt(bt):
            return None
        it = self.c.udts.get(bt[2:])
        f = next((f for f in it.fields if f.name.lower() == m.name.lower()), None) if it is not None else None
        if f is None or (node.kind == 'apply') != (f.dims is not None):
            return None
        return f

    def com_vtcall(self, m, args, node):
        """x.Member(args) of x As Lib.IFace (a vtable interface) whose parameters early binding through VARIANTs does
        not take: VB6 calls the slot as a Declare, the interface pointer first; so does this (call_dll, Compiler.com_vt_decl)"""
        iface = self.com_expr_iface(m.base)
        if iface is None:
            return None
        low = m.name.lower()
        mem = next((x for x in iface['members'] if x['name'].lower() == low and x.get('invoke', 'func') == 'func'), None)
        if mem is None or self.c.com_call_fn_quiet(iface, mem):
            return None
        sym = self.c.com_vt_decl(iface, mem)
        if sym is None:
            return None
        b = self.member_base(m)
        if b.t not in ('Object', 'Variant'):     # (Variant: what an early-bound member gave, mb.GetFace(0).GetNormal v)
            return None
        if sym.restricted:
            self.err("Function or interface marked as restricted, or the function uses an Automation type not supported "
                     "in Visual Basic", node)
        if sym.bad:                              # VB6 makes the program; the call is an error when it runs
            # (458: Variable uses an Automation type not supported in Visual Basic)
            return E("(vb_raise(458), vb_v_empty())", 'Variant')
        this = f'vb_com_vtthis({self.conv(b, "Object", node)}, "{iface["iid"]}", &{sym.cname})'
        rv = sym.retval
        if rv is None:
            r = self.call_dll(sym, [a for a in (args or [])], node, this=this)
            if getattr(sym, 'hresult', False):   # an HRESULT: VB6 raises its error, the member is a Sub
                return E(f"vb_com_hrchk((vb_i32)({r.code}))", 'void')
            return r
        self.ntmp += 1
        k = self.ntmp
        ex = f"{{ VBD_PTR, 0, 0, (void *)&_r{k}, 0 }}"
        if rv in ('String', 'Object'):
            decl, tail = f"void *_r{k} = 0;", (f"vb_com_bstr_take(_r{k})" if rv == 'String' else
                                              f"vb_com_from_unk(_r{k})")
        elif is_udt(rv):                         # a record: in VB6's layout, made and read back by the runtime
            u, tv = rv[2:], self.tmp(rv, init=False)
            r = self.call_dll(sym, [a for a in (args or [])], node, this=this,
                              extra=f"{{ VBD_UDT, 0, 0, (void *)&{tv}, (vbs *)&UD_{u} }}")
            chk = f"{r.code};" if sym.rt is None else f"vb_com_hrchk((vb_i32)({r.code}));"
            self.pre.append(f"memset(&{tv}, 0, sizeof {tv}); U_{u}_init(&{tv}); {chk}")
            self.post.append(udt_free_code(rv, '&' + tv))
            return E(tv, rv, ptr=f"&{tv}")
        else:
            decl, tail = f"{ctype(rv)} _r{k} = 0;", f"_r{k}"
        r = self.call_dll(sym, [a for a in (args or [])], node, this=this, extra=ex)
        if sym.rt is None:                       # a void method with an [out, retval] (ID2D1Effect.GetOutput of
            return E(f"({{ {decl} {r.code}; {tail}; }})", rv)   # D2DVB.tlb): no HRESULT to check
        return E(f"({{ {decl} vb_com_hrchk((vb_i32)({r.code})); {tail}; }})", rv)

    def com_early(self, m, kind):
        """(the call function, the number of its parameters) of x.Member when x is statically of an interface of a type
        library (early binding), or None"""
        iface = self.com_expr_iface(m.base)
        if iface is None:
            return None
        mem = self.c.com_member(iface, m.name.lower(), kind)
        if mem is None:
            return None
        fn = self.c.com_call_fn(iface, mem, m)
        if fn is None:
            return None
        return fn, sum(1 for p in mem['sig']['params'] if not (len(p) > 3 and p[3] & 8))

    def member_of(self, b, name, args, node, kind='VBM_GET', value=None):
        """b.name(args): read (VBM_GET / VBM_METHOD), or assign value (VBM_LET / VBM_SET)"""
        t = b.t
        low = name.lower()
        if is_udt(t):
            it = self.c.udts[t[2:]]
            f = next((f for f in it.fields if f.name.lower() == low), None)
            if f is None:
                self.err(f"method or data member not found: {name}", node)
            if b.ptr is None:
                self.err("invalid use of a Type value (assign it to a variable first)", node)
            code = f"({b.code}).{f.cname}"
            if f.dims is not None:
                ref = f"&{code}"
                if not args:                         # r.field or r.field(): the whole array
                    return E(None, f.t, arr=ref, fix=getattr(f, 'fixlen', None))
                x = self.elem_ref(ref, f.t, len(f.dims) if f.dims else None, args, node)
                if getattr(f, 'fixlen', None):       # an element of name(9) As String * 35: padded, cut
                    x.fix = f.fixlen
                return x
            if args and (f.t == 'Variant' or is_obj(f.t)):   # t.Items(0) = x: the array in a Variant field
                return self.default_member(E(code, f.t, ptr=f"&{code}"), args, node, kind, value)
            if args:
                self.err(f"{name} is not an array", node)
            if getattr(f, 'autonew', None):        # c As New Collection in a Type: made when it is used
                return E(self.c.oauto("&" + code, f.autonew), f.t, ptr=f"&{code}")
            x = E(code, f.t, ptr=f"&{code}", fix=f.fixlen)
            if getattr(b, 'aref', None) and all(ctype(g.t) in ('vb_i32', 'vb_i16', 'vb_u8', 'float') and g.dims is None
                                                 and not g.fixlen for g in it.fields):
                # VarPtr(a(0).nButtonID) of a Type of Longs (TASKDIALOG_BUTTON): its layout is VB6's, so the address
                # stands for the elements after it too, as VarPtr(a(0)) does
                x.aref = b.aref
            return x
        if is_obj(t) and t != 'Object' and t[2:] in self.c.classes:
            ci = self.c.classes[t[2:]]
            m = ci.members.get(low)
            if m is None and ci.is_form:            # built-in members and controls of a form
                return self.late(b, low, args, node, kind, value)
            if m is None and 'lb_inner' in ci.members:   # a designer (DataReport): the object of the runtime inside
                inner = self.member_of(b, 'lb_inner', None, node)
                return self.late(inner, low, args, node, kind, value)
            if m is None:
                self.err(f"method or data member not found: {name}", node)
            if not getattr(m, 'public', False) and self.cls != t[2:]:
                self.err(f"method or data member not found: {name} (Private)", node)
            if m.kind == 'var':
                code = f"((C_{cident(t[2:])} *)vb_ofields({b.code}, &D_{cident(t[2:])}))->{m.cname}"
                if m.array:
                    if args is None:
                        return E(None, m.t, arr=f"&{code}")
                    return self.elem_ref(f"&{code}", m.t, m.ndims, args, node)
                if args:
                    return self.default_member(E(code, m.t), args, node, kind, value)
                if getattr(m, 'autonew', None):
                    return E(self.c.oauto("&" + code, m.autonew), m.t, ptr=f"&{code}", prop=True)
                if getattr(m, 'withevents', False):
                    return E(code, m.t, ptr=f"&{code}", prop=True, wev=(m.htable, b.code))
                return E(code, m.t, ptr=f"&{code}", prop=True, fix=getattr(m, 'fixlen', None))
            disp = lambda p: ci.dispatch.get(p.cname, p) if p is not None else None
            if m.kind == 'prop':
                if kind in ('VBM_GET', 'VBM_METHOD'):
                    if m.get is None:
                        self.err(f"invalid use of property: {m.name} has no Property Get", node)
                    if args and not m.get.params and (is_obj(m.get.rt or '') or m.get.rt == 'Variant'):
                        # obj.Commands(1): the default member; reg.Data(i): an element of the array it gives
                        return self.default_member(self.call_proc(disp(m.get), [], node, self_code=b.code), args, node, kind, value)
                    return self.call_proc(disp(m.get), args or [], node, self_code=b.code)
                p = m.let if kind == 'VBM_LET' else m.set
                if args and m.get is not None and not m.get.params and is_obj(m.get.rt or '') and (
                        p is None or len(p.params) - 1 != len(args)):
                    # x.Attributes("color") = v: the default member of the object Attributes gives
                    got = self.call_proc(disp(m.get), [], node, self_code=b.code)
                    return self.default_member(got, args, node, kind, value)
                if p is None and kind == 'VBM_LET' and m.get is not None and (
                        is_obj(m.get.rt or '') or m.get.rt in ('Object', 'Variant')):
                    # x.Font = "Arial" with Get / Set only: the default member of what Get gives (Font.Name)
                    got = self.call_proc(disp(m.get), args or [], node, self_code=b.code)
                    return self.late(got, '', [], node, 'VBM_LET', value)
                if p is None:
                    self.err(f"invalid use of property: {name} has no Property {'Let' if kind == 'VBM_LET' else 'Set'}",
                             node)
                return self.call_proc(disp(p), list(args or []) + [_PropVal(value)], node, as_stmt=True, self_code=b.code)
            if m.kind == 'proc':
                if kind in ('VBM_LET', 'VBM_SET'):
                    self.err(f"function call on left-hand side of assignment: {name}", node)
                if args and not m.params and (is_obj(m.rt or '') or m.rt == 'Variant') and kind != 'VBM_METHOD':
                    return self.default_member(self.call_proc(disp(m), [], node, self_code=b.code), args, node, kind, value)
                return self.call_proc(disp(m), args or [], node, as_stmt=(kind == 'VBM_METHOD'), self_code=b.code)
            self.err(f"invalid use of {name}", node)
        if is_obj(t) or t == 'Variant':
            return self.late(b, low, args, node, kind, value)
        self.err(f"invalid qualifier: {self.describe_t(t)}", node)

    def describe_t(self, t):
        if is_udt(t):
            return self.c.udts[t[2:]].name
        return t[2:] if t.startswith('O:') else t

    def late_byref_field(self, a, x):
        """a field of a Type (r.Width, .Width in With, the function's own result Redir.Width) given to a late-bound
        call or CallByName: VB6 passes it ByRef, so what the callee leaves there comes back (VbYoga's
        YogaNodeMeasureRedirect: CallByName oFunc, ..., YogaNodeMeasureRedirect.Width, .Height)"""
        if a is not None and a.kind == 'pre':     # (an argument made already: its expression)
            a = getattr(a, 'orig', None)
        return (a is not None and a.kind in ('member', 'withref') and x.ptr is not None and not x.prop and not x.fix
                and x.arr is None and not is_obj(x.t) and not is_udt(x.t) and not is_arr(x.t))

    def late_back_ok(self, a, x):
        """an argument of CallByName that gets the callee's value back: a plain variable (not an array, an object or
        a Type) or a field of a Type"""
        if a is not None and a.kind == 'name' and x.ptr is not None and not x.prop and not x.fix and x.arr is None \
                and not is_udt(x.t) and not is_obj(x.t):
            sy = self.lookup(a.name, a)
            return sy is not None and sy.kind == 'var' and not sy.array
        return self.late_byref_field(a, x)

    def late_elem(self, a, x):
        """an element of an array of the program, a(i) (not of a Type, an object or a fixed-length String), given to a
        late-bound call: VB6 passes it by reference"""
        if a is None or a.kind != 'apply' or a.base.kind != 'name' or not a.args or x.ptr is None or x.prop \
                or x.fix or x.arr is not None or is_obj(x.t) or is_udt(x.t) or is_arr(x.t):
            return False
        if any(g is None or g.kind == 'named' for g in a.args):
            return False
        sy = self._lookup_quiet(a.base)
        return sy is not None and sy.kind == 'var' and bool(sy.array)

    def late(self, b, name, args, node, kind, value=None, callfn=None):
        """late-bound call (Object, Variant, Collection)"""
        vals = []
        args = list(args or [])
        names = []
        if any(a is not None and a.kind == 'named' for a in args):
            if b.t in ('Object', 'Variant') and not self.named_known(b.t, name, args, node):
                # an object known only when the program runs (CreateObject("Word.Application")): the names go to
                # it (IDispatch, as VB6: vb_late_on); the named ones last
                pos = []
                for a in args:
                    if a is not None and a.kind == 'named':
                        break
                    pos.append(a)
                rest = args[len(pos):]
                if any(a is None or a.kind != 'named' for a in rest):
                    self.err("named arguments must come after the others", node)
                if len({a.name.lower() for a in rest}) != len(rest):
                    self.err("named argument already specified", node)
                names = [a.name for a in rest]
                args = pos + [a.e for a in rest]
            else:
                args = self.order_named(b.t, name, args, node)
        back = []                                # ByRef: plain variables get the callee's value back
        xelem = set()                            # (the arguments that are elements of arrays)
        owned = False                            # an object among the arguments: the callee may write a ByRef
        for i, a in enumerate(args):             # value over it (Solve(Text1)), so the arguments are copies
            if a is None:
                vals.append('vb_v_missing()')
                continue
            x = self.expr(a)
            if a.kind == 'paren' and is_obj(x.t) and not callfn and not names:
                # o.M((obj)): the value of the object, its default member (VB6: 438 if it has none - oracle
                # VB-TESTS/DEV-65C o1 t_latetype)
                x = E(f"vb_late_o({x.code}, \"\", VBM_GET, 0, 0)", 'Variant')
            vals.append(self.conv(x, 'Variant', a))
            if is_obj(x.t):
                owned = True
            if a.kind == 'name' and x.ptr is not None and not x.prop and not x.fix and x.t != 'Variant' \
                    and not is_udt(x.t) and x.arr is None:
                sy = self.lookup(a.name, a)
                if sy is not None and sy.kind == 'var' and not sy.array:
                    back.append((i, x, a))
            elif a.kind == 'name' and x.ptr is not None and x.t == 'Variant' and not x.prop:
                sy = self.lookup(a.name, a)
                if sy is not None and sy.kind == 'var' and not sy.array:
                    back.append((i, x, a))
            elif a.kind == 'name' and x.ptr is not None and is_udt(x.t) and self.c.rec_ok(x.t) and not x.prop:
                sy = self.lookup(a.name, a)      # XChart1.AddItem item: a Type ByRef, its new value back
                if sy is not None and sy.kind == 'var' and not sy.array:
                    back.append((i, x, a))
            elif self.late_byref_field(a, x):
                back.append((i, x, a))
            elif not callfn and self.late_elem(a, x):
                # (Phase 65 part 3) an element of an array: VB6 passes it by reference too (o.RefSub a(1) changes a(1),
                # oracle VB-TESTS/DEV-65C o1)
                back.append((i, x, a))
                xelem.add(i)
            elif x.arr is not None and (a.kind == 'name' or (callfn and a.kind == 'apply' and not a.args and
                                                             a.base.kind == 'name')):
                # a dynamic array: the callee may give another one back (Winsock GetData b, vbArray + vbByte)
                if a.kind == 'apply':            # pe() of an early-bound member
                    a = a.base
                sy = self.lookup(a.name, a)
                # (a fixed array to a member of a type library, early bound: VB6 passes the array itself, so what the
                # member leaves comes back into its elements - GetEntries pe() of DirectDrawPalette, vb_v2arr)
                if sy is not None and sy.kind == 'var' and sy.array and (callfn or (not getattr(sy, 'fixed_dims', None)
                                                                                     and not self.is_fixed_local(sy))):
                    back.append((i, x, a))
        if isinstance(callfn, str) and callfn.startswith('CCF_') and value is None and not names:
            # the optional parameters of the member the call leaves out (Compiler.com_call_fn: their defaults)
            defs = self.c.__dict__.get('_ccdefs', {}).get(callfn) or []
            for j, a in enumerate(args):
                if a is None and j < len(defs) and defs[j] and defs[j] != 'vb_v_missing()':
                    vals[j] = defs[j]
            # the ones at the end up to the last with a [defaultvalue]: an Optional without one before it is missing
            # (RC6's cCairoContext.DrawText ..., ExtendedFlags, Alpha = 1: Alpha 0 drew no text); none after the last
            # default (the runtime's own objects - DirectX 8 - take fewer)
            last = len(vals) - 1
            for j in range(len(vals), len(defs)):
                if defs[j] is None:
                    break
                if defs[j] != 'vb_v_missing()':
                    last = j
            for j in range(len(vals), last + 1):
                vals.append(defs[j])
        if value is not None:
            vals.append(self.conv(value, 'Variant', node))
        argv = f"{len(vals)}, (vbvar[]){{ {', '.join(vals)} }}" if vals else "0, 0"
        backs = []
        if back or owned:
            self.ntmp += 1
            arr = f"t{self.ntmp}"
            self.decls.append(f"vbvar {arr}[{len(vals)}] = {{ {{ 0 }} }};")
            for i, v in enumerate(vals):
                self.pre.append(f"vb_vset(&{arr}[{i}], {v});")
            # the call before the statement, its values back right after it (VB6 goes from left to right:
            # cm.Find(..., sl, ...) & sl reads the new sl; x = o.M(x) gets the value of the function last)
            for i, x, a in back:
                if x.arr is not None:
                    et = x.t[2:] if is_arr(x.t) else x.t
                    backs.append(f"if (!vb_errpend && vb_isarray({arr}[{i}])) vb_v2arr({arr}[{i}], {x.arr}, {vt_of(et)});")
                    continue
                # (a member of a type library through its vtable writes into the variable itself, so the value is
                # there when the member fails too: the ErrLog of D3DX8.AssembleShader, oracle DEV-20/rd34)
                guard = '' if isinstance(callfn, str) and callfn.startswith('CCF_') else 'if (!vb_errpend) '
                backs.append(f"{guard}{self.store_code(x, E(f'{arr}[{i}]', 'Variant'), a)}")
            for i in range(len(vals)):
                backs.append(f"vb_vfree(&{arr}[{i}]);")
            argv = f"{len(vals)}, {arr}"
        lname = c_utf8(name)
        # the name as VB6 gives it to IDispatch: its spelling in the project (casing.py; a server such as JScript
        # tells names apart by their case): "\1Spelling\0spelling" when it is not the lower case the members of the
        # program and of the runtime are found by (object.c vb_late_name)
        ct = getattr(self.c, 'case_table', None)
        sp = ct.get(name, name) if ct is not None and name else name
        sname = lname if sp == name else '\\001' + c_utf8(sp) + '\\000' + lname
        if names:
            nl = ', '.join(f'"{c_utf8(ct.get(n, n) if ct is not None else n)}"' for n in names)
            fn = 'vb_late_on' if is_obj(b.t) else 'vb_late_n'
            call = f"{fn}({b.code}, \"{sname}\", {kind}, {argv}, {len(names)}, (const char *const[]){{ {nl} }})"
        elif callfn:                             # (UserControl.TextHeight: the built-in member, not the class's own)
            call = f"{callfn}({b.code}, \"{lname}\", {kind}, {argv})"
        elif is_obj(b.t) and getattr(b.t, 'ext_progid', None):   # As Comp.Class: perhaps an interface (vb_late_as)
            call = f"vb_late_as({b.code}, \"{c_utf8(b.t.ext_progid)}\", \"{sname}\", {kind}, {argv})"
        else:
            # (Phase 65 part 2) the arguments that are variables: an object of another computer (Remote Automation,
            # DCOM on Linux) passes them by reference as VB6 does (VT_BYREF of their type, a Variant's VT_VARIANT)
            refs = vars_ = xr = xv = 0
            ptrs = []
            for i, x, a in back:
                if i < 32:
                    if i not in xelem:           # (the masks of Phase 65 part 2: objects of other computers)
                        refs |= 1 << i
                        if x.t == 'Variant' and x.arr is None:
                            vars_ |= 1 << i
                    # (Phase 65 part 3) every variable, and its address: a member of a class of the program takes it by
                    # reference (an element of an array whose index has no call: its address once more)
                    xr |= 1 << i
                    if x.t == 'Variant' and x.arr is None:
                        xv |= 1 << i
                    if x.arr is None and not is_udt(x.t) and x.ptr is not None and (i not in xelem or self.pure(a)):
                        ptrs.append((i, x.ptr))
            pv = '0'
            if ptrs:
                self.ntmp += 1
                pv = f"t{self.ntmp}"
                self.decls.append(f"void *{pv}[{len(vals)}] = {{ 0 }};")
                for i, p in ptrs:
                    self.pre.append(f"{pv}[{i}] = (void *)({p});")
            bn = self._late_node_base(node) if not self.dry else None
            if bn is not None and not self._late_base(bn):
                # (an object VB6 calls early bound - a control of a form: as before, no late-binding rules)
                if refs and is_obj(b.t):
                    call = f"vb_late_or({refs}u, {vars_}u, {b.code}, \"{sname}\", {kind}, {argv})"
                elif refs:
                    call = f"vb_late_r({refs}u, {vars_}u, {b.code}, \"{sname}\", {kind}, {argv})"
                elif is_obj(b.t):
                    call = f"vb_late_o({b.code}, \"{sname}\", {kind}, {argv})"
                else:
                    call = f"vb_late({b.code}, \"{sname}\", {kind}, {argv})"
            elif is_obj(b.t):
                call = f"vb_late_ox({refs}u, {vars_}u, {xr}u, {xv}u, {pv}, {b.code}, \"{sname}\", {kind}, {argv})"
            else:
                call = f"vb_late_rx({refs}u, {vars_}u, {xr}u, {xv}u, {pv}, {b.code}, \"{sname}\", {kind}, {argv})"
        if backs:
            self.ntmp += 1
            r = f"t{self.ntmp}"
            self.decls.append(f"vbvar {r};")
            self.pre.append(f"{r} = {call};")
            self.pre.extend(backs)
            e = E(r, 'Variant')
            e.late_call = True
            return e
        return E(call, 'Variant')

    # the interface of the objects whose members the type libraries describe
    LATE_IFACES = {'O:dao.recordset': 'recordset', 'O:dao.database': 'database', 'O:dao.workspace': 'workspace',
                   'O:dao.querydef': '_querydef', 'O:dao.tabledef': '_tabledef', 'O:dao.field': '_field',
                   'O:dao.dbengine': '_dbengine', 'O:dao.index': '_index', 'O:dao.relation': '_relation',
                   'O:adodb.recordset': 'recordset15', 'O:adodb.connection': 'connection15',
                   'O:adodb.command': 'command15', 'O:adodb.field': 'field20', 'O:adodb.fields': 'fields',
                   'O:adodb.parameter': '_parameter', 'O:adodb.parameters': 'parameters', 'O:adodb.stream': '_stream',
                   'O:adox.catalog': '_catalog', 'O:adox.table': '_table', 'O:adox.column': '_column',
                   'O:adox.index': '_index', 'O:adox.key': '_key', 'O:adox.tables': 'tables', 'O:adox.columns': 'columns',
                   'O:adox.indexes': 'indexes', 'O:adox.keys': 'keys', 'O:adox.views': 'views',
                   'O:adox.procedures': 'procedures',
                   'O:jro.replica': 'ireplica', 'O:jro.jetengine': 'ijetengine', 'O:jro.filters': 'filters',
                   'O:jro.filter': 'filter',
                   'O:rdo.engine': '_rdoengine', 'O:rdo.environment': '_rdoenvironment',
                   'O:rdo.connection': '_rdoconnection', 'O:rdo.query': 'rdopreparedstatement',
                   'O:rdo.resultset': '_rdoresultset', 'O:rdo.column': '_rdocolumn', 'O:rdo.table': 'rdotable',
                   'O:collection': '_collection', 'O:scripting.fso': 'ifilesystem3', 'O:scripting.dictionary': 'idictionary',
                   'O:scripting.textstream': 'itextstream', 'O:scripting.file': 'ifile', 'O:scripting.folder': 'ifolder',
                   'O:scripting.drive': 'idrive', 'O:scripting.files': 'ifilecollection',
                   'O:scripting.folders': 'ifoldercollection', 'O:scripting.drives': 'idrivecollection'}

    def named_known(self, t, name, args, node):
        """can the compiler put the named arguments in order itself (an object of the runtime by the name of its
        member: order_named)? Else they go to the object when the program runs"""
        try:
            self.order_named(t, name, args, node)
            return True
        except VBError:
            return False

    def order_named(self, t, name, args, node):
        """Add Item:=x, Key:=k on an object of the runtime: the arguments in the order of the type library"""
        from .symbols import member_params
        names = [a.name.lower() for a in args if a is not None and a.kind == 'named']
        cands = member_params().get(name.lower(), [])
        iface = self.LATE_IFACES.get(t)
        ext = self.ext_class(t[2:].lower()) if t.startswith('P:') else None
        eci = ext[1] if ext is not None else None
        if eci is None:                          # x.Method(A:=1) on x As Lib.Class, a user control: early bound
            tgt = getattr(node, 'target', None) if getattr(node, 'kind', '') == 'call' else node
            if getattr(tgt, 'kind', '') == 'apply':
                tgt = tgt.base
            base = getattr(tgt, 'base', None) if getattr(tgt, 'kind', '') == 'member' else None
            st = self.static_class(base) if base is not None and base.kind in ('name', 'apply') else None
            eci = st[0] if st else None
        if eci is not None:                      # a class of a component: the parameters of its member
            m = eci.members.get(name.lower())
            p = m if m is not None and m.kind == 'proc' else getattr(m, 'get', None) if m is not None else None
            if p is not None:
                ps = [q.name for q in p.params]
                bad = next((n for n in names if n not in [q.lower() for q in ps]), None)
                if bad is not None:
                    self.err(f"named argument not found: {bad}", node)
                cands, iface = [('', ps)], 'component'
        if iface:
            cands = [c for c in cands if c[0] == iface or (iface == 'ifilesystem3' and c[0] == 'ifilesystem')] or cands
        fits = [ps for _, ps in cands if all(n in [p.lower() for p in ps] for n in names)]
        if fits and any([p.lower() for p in f] != [p.lower() for p in fits[0]] for f in fits[1:]) and not iface:
            # x.ListItems.Add Key:=...: the collection's name chooses the interface (IListItems)
            tgt = getattr(node, 'target', None) if getattr(node, 'kind', '') == 'call' else node
            if getattr(tgt, 'kind', '') == 'apply':      # Set n = X.Nodes.Add(Key:=...)
                tgt = tgt.base
            base = getattr(tgt, 'base', None) if getattr(tgt, 'kind', '') == 'member' else None
            if getattr(base, 'kind', '') == 'withref' and getattr(self, 'with_nodes', None):
                base = self.with_nodes[-1]               # With lvw.ListItems: .Add Text:=...
            if getattr(base, 'kind', '') == 'apply':     # .ListItems.Add(...) on With lvwFreq.ListItems.Add(...)
                base = base.base
            hint = (getattr(base, 'name', '') or '').lower() if base is not None else ''
            hint = {'listimages': 'images', 'buttons': 'buttons'}.get(hint, hint)   # ImageList.ListImages: IImages
            if hint:
                pick = [ps for ifc, ps in cands if ifc in (hint, 'i' + hint, '_' + hint, 'i' + hint.rstrip('s'))
                        and all(n in [p.lower() for p in ps] for n in names)]
                if pick and all([p.lower() for p in f] == [p.lower() for p in pick[0]] for f in pick[1:]):
                    fits = pick
        if not fits or any([p.lower() for p in f] != [p.lower() for p in fits[0]] for f in fits[1:]) and not iface:
            self.err(f"named arguments: the parameters of {name} are not known", node)
        order = [p.lower() for p in fits[0]]
        out = []
        for a in args:
            if a is not None and a.kind == 'named':
                break
            out.append(a)
        for a in args[len(out):]:
            if a is None or a.kind != 'named':
                self.err("named arguments must come after the others", node)
            i = order.index(a.name.lower())
            if i < len(out) and out[i] is not None:
                self.err(f"argument {a.name} given twice", node)
            while len(out) <= i:
                out.append(None)
            out[i] = a.e
        return out

    def describe(self, e):
        if e.kind == 'name':
            return e.name
        if e.kind == 'member':
            return self.describe(e.base) + '.' + e.name
        if e.kind == 'withref':
            return ''
        return '...'

    def array_elem(self, s, args, node):
        x = self.elem_ref(self.arr_ref(s), s.t, s.ndims, args, node)
        if getattr(s, 'autonew', None):
            return E(self.c.oauto(x.ptr, s.autonew), s.t, ptr=x.ptr)
        if getattr(s, 'fixlen', None):           # an element of an array of String * n
            x.fix = s.fixlen
        return x

    def elem_ref(self, ref, t, ndims, args, node):
        if any(a is None or a.kind == 'named' for a in args):
            self.err("invalid array index", node)
        if ndims is not None and len(args) != ndims:
            self.err("wrong number of dimensions", node)
        idx = [self.conv(self.expr(a), 'Long', a) for a in args]
        ct = ctype(t)
        nc = '_nc' if self.nobounds else ''      # Remove Array Bounds Checks
        if len(idx) == 1:
            p = f"(({ct} *)vb_aelem1{nc}({ref}, {idx[0]}))"
        else:
            p = f"(({ct} *)vb_aelem{nc}({ref}, {len(idx)}, {', '.join(idx)}))"
        x = E(f"(*{p})", t, ptr=p)
        x.aref = ref                             # (VarPtr(a(0)): the elements after it too)
        return x

    def x_addressof(self, e):
        """AddressOf Proc: a number that stands for the procedure (callbacks: SetTimer ...); the runtime
        calls it through a thunk that takes the arguments as Long values"""
        s = None
        if e.mod:
            s = self.c.mscopes.get(e.mod.lower(), {}).get(e.name.lower())
        else:
            s = self.lookup(e.name, e, create=False)
        if s is not None and s.kind == 'prop' and not getattr(s, 'cls', None):
            s = s.get or s.let or s.set          # a Property of a module: VB6 takes its address too (issue #2)
        if s is not None and s.kind == 'proc' and getattr(s, 'static_obj', False):
            # a Declare of an object file (Lib "x.obj" / "x.o"): the address of its symbol - a procedure or the data
            # of a block (bin2coff, objcopy -I binary), as EXTERN of MASM / POASM gives it (issue #13, an extension of
            # LinBASIC Studio); a number of 32 bits as VarPtr's, the runtime's map on 64-bit systems (dll.c)
            return E(f'vb_extaddr((const void *)LBX_{s.cname})', 'Long')
        if s is None or s.kind != 'proc' or getattr(s, 'cls', None) or getattr(s, 'dll', False):
            if s is not None and s.kind == 'proc' and getattr(s, 'dll', False):
                self.err(f"AddressOf of a Declare needs an object file (Lib \"x.obj\" / \"x.o\"): {e.name}", e)
            self.err(f"AddressOf needs a Sub or Function of a standard module: {e.name}", e)
        th = 'AO_' + s.cname
        if th not in self.c.addressof:
            args, pre, post = [], [], []
            bad = None                           # a parameter a callback cannot give: VB6 compiles it all the same
            k = 0                                # the slot of argv (a ByVal Currency takes two)
            for p in s.params:
                i = k
                k += 1
                v = f"(argc > {i} ? argv[{i}] : 0)"
                if is_udt(p.t) and not p.array and not p.byval:
                    # ByRef r As RECT: the caller's memory, copied in before the call and back after it
                    u = p.t[2:]
                    pre.append(f"U_{u} a{i} = {{0}}; U_{u}_init(&a{i}); vb_cb_udt_in(&UD_{u}, &a{i}, {v});")
                    post.append(f"vb_cb_udt_out(&UD_{u}, &a{i}, {v}); U_{u}_free(&a{i});")
                    args.append(f"&a{i}")
                    continue
                if (is_obj(p.t) or p.t == 'Object') and not p.array:
                    # ByVal lParam As Object (an ObjPtr): the object itself, without a reference of its own
                    o = f"vb_cb_obj({v})"
                    if p.byval:
                        args.append(o)
                    else:
                        pre.append(f"vbobj a{i} = {o};")
                        args.append(f"&a{i}")
                    continue
                if p.t in ('Currency', 'LongLong') and not p.array:
                    k += 1 if p.byval else 0     # a ByVal LARGE_INTEGER: two Longs
                    c = (f"((vb_cy)(((vb_u64)(vb_u32)(argc > {i} ? argv[{i}] : 0)) | "
                         f"((vb_u64)(vb_u32)(argc > {i + 1} ? argv[{i + 1}] : 0) << 32)))") if p.byval else \
                        f"(vb_cy)0"
                    if p.byval:
                        args.append(c)
                    else:
                        pre.append(f"vb_cy a{i} = 0; {{ char *q = (char *)vb_ptr_resolve({v}, 8); if (q) memcpy(&a{i}, q, 8); else vb_errpend = 0; }}")
                        args.append(f"&a{i}")
                    continue
                if p.array or p.t not in ('Long', 'Integer', 'Byte', 'Boolean', 'Single', 'Double', 'Variant', 'String'):
                    # (an array, a Date ...: VB6 makes AddressOf of any procedure of a module; such a procedure is
                    # used as an address only, e.g. patched by the program, issue #2 BaseEx.bas: error 5 if called)
                    bad = p
                    break
                if p.t == 'Variant' and not p.byval:
                    # ByRef prgVar As Variant (IEnumVARIANT's Next of SimplyVBUnit's lightweight objects): the
                    # caller's Variant, as VB6 (before: a Variant holding the address)
                    pre.append(f"vbvar a{i}t; vbvar *a{i} = vb_cb_var({v}, &a{i}t);")
                    post.append(f"vb_cb_var_out({v}, a{i}, &a{i}t);")
                    args.append(f"a{i}")
                    continue
                if p.t == 'Variant':
                    v = f"vb_v_l({v})"
                elif p.t == 'String':
                    v = "vb_stmp(0)"
                elif p.t == 'Single' and p.byval:
                    v = f"vb_bits2f({v})"        # (its bits, as a caller of Windows pushes it: not its value)
                else:
                    v = f"({ctype(p.t)}){v}"
                if p.byval:
                    args.append(v)
                elif p.t != 'String':
                    # ByRef pcvFetched As Long: the caller's variable at that address, written back after the call
                    # (VB6); a number that is no address: the value itself, as before
                    ct = ctype(p.t)
                    pre.append(f"{ct} *a{i}p = (argc > {i} && argv[{i}]) ? ({ct} *)vb_ptr_try(argv[{i}], "
                               f"(vb_i32)sizeof({ct})) : 0; {ct} a{i} = a{i}p ? *a{i}p : {v};")
                    post.append(f"if (a{i}p) *a{i}p = a{i};")
                    args.append(f"&a{i}")
                else:
                    pre.append(f"{ctype(p.t)} a{i} = {v};")
                    args.append(f"&a{i}")
            # (the Long arguments it takes from a caller of Windows: a ByVal Currency two)
            nslots = sum(2 if (p.t in ('Currency', 'LongLong') and p.byval and not p.array) else 1 for p in s.params)
            self.c.ao_nargs[th] = nslots
            if bad is not None:
                self.c.addressof[th] = (f"static vb_i32 {th}(vb_i32 argc, vb_i32 *argv) {{ (void)argc; (void)argv; "
                                        f"vb_raise(5); return 0; }}")
                self.c.protos.append(f"static vb_i32 {th}(vb_i32 argc, vb_i32 *argv);")
                return E(f"vb_addressof_n({th}, {nslots})", 'Long')
            call = f"{s.cname}({', '.join(args)})"
            self.c.addressof[th] = (f"static vb_i32 {th}(vb_i32 argc, vb_i32 *argv) {{ vb_i32 m = vb_mark(); "
                                    f"{' '.join(pre)} {self.c.ao_body(call, s, ' '.join(post))} }}")
            self.c.protos.append(f"static vb_i32 {th}(vb_i32 argc, vb_i32 *argv);")
            na = self.native_callback(s)
            if na:
                self.c.addressof['NA_' + th[3:]] = na
                self.c.protos.append(na.split(' {', 1)[0] + ';')
        if 'NA_' + th[3:] in self.c.addressof:
            return E(f"vb_addressof_nat({th}, {self.c.ao_nargs.get(th, len(s.params))}, (void *)NA_{th[3:]})", 'Long')
        return E(f"vb_addressof_n({th}, {self.c.ao_nargs.get(th, len(s.params))})", 'Long')

    NATIVE_CB = {'Long': 'int', 'Integer': 'int', 'Byte': 'int', 'Boolean': 'int', 'Single': 'float', 'Double': 'double'}

    def native_callback(self, s):
        """the procedure of AddressOf s with the C signature of its parameters, for a shared object of Linux that
        calls it itself (runtime vb_addressof_nat; wqweto's VbYoga: YGMeasureFunc of libyoga.so - ByVal Long /
        Single ..., a Type of Singles and Longs as its value); None when its parameters are not such"""
        ps = []
        for i, p in enumerate(s.params):
            if not p.byval or p.array or p.t not in self.NATIVE_CB:
                return None
            ps.append((self.NATIVE_CB[p.t], f"({ctype(p.t)})a{i}"))
        rt = s.rt
        if rt and is_udt(rt):
            u = self.c.udts.get(rt[2:])
            if u is None or any(f.dims is not None or f.fixlen or f.t not in self.NATIVE_CB for f in u.fields):
                return None
            ret = f"U_{rt[2:]}"
        elif rt:
            if rt not in self.NATIVE_CB:
                return None
            ret = self.NATIVE_CB[rt]
        else:
            ret = 'void'
        sig = ', '.join(f"{t} a{i}" for i, (t, _) in enumerate(ps)) or 'void'
        call = f"{s.cname}({', '.join(c for _, c in ps)})"
        body = (f"{ret} r = ({ret}){call}; " if ret not in ('void',) and not ret.startswith('U_') else
                f"{ret} r = {call}; " if ret.startswith('U_') else f"{call}; ")
        tail = "vb_release(m); if (vb_errpend) vb_native_cb_error();" + ("" if ret == 'void' else " return r;")
        return f"static {ret} NA_{s.cname}({sig}) {{ vb_i32 m = vb_mark(); {body}{tail} }}"

    def x_nothing(self, e):
        return E('((vbobj)0)', 'Object')

    def x_withref(self, e):
        return self.with_target(e)

    def x_new(self, e):
        if e.cls.lower().startswith(self.c.project_name.lower() + '.'):
            e = N('new', e.line, cls=e.cls[len(self.c.project_name) + 1:])
        ext = self.c.ext_class(e.cls.lower())
        if ext and e.cls.lower() not in self.c.classes:  # New Proj.Class: a class of a component
            return E(f'vb_component_new("{c_utf8(ext[0].name)}.{c_utf8(ext[1].name)}")', 'Object')
        if e.cls.lower() not in self.c.classes:
            co = self.c.com_coclass(e.cls, e)
            own = own_coclass(co[0]) if co else None
            if own:                              # New DirectX7: the runtime's own (Phase 18)
                self.c.uses_forms = self.c.uses_forms or own_uses_forms(own)
                return E(f'vb_onew({own}())', 'Object')
            if co:                               # New Lib.Class of a type library: CoCreateInstance (com.c)
                self.c.uses_com = True
                return E(f'vb_com_new("{co[0]}", "{c_utf8(co[1])}")', 'Object')
        t = self.c.resolve_type(self.mk, e.cls, e, new=True)
        if not t.startswith('O:'):
            self.err(f"invalid use of New keyword: {e.cls}", e)
        return E(f"vb_onew({self.c.cls_ref(t)})", t)

    def x_typeof(self, e):
        x = self.expr(e.e)
        tv = None
        if x.t == 'Variant':
            # TypeOf v Is <any type> of a Variant that holds no object (a String, a number, Empty, Null, an Error, an
            # array) is False, not error 424; Nothing is error 91 (VB6 oracle VB-TESTS/DEV-TYPEOFV; Kinex's
            # cString.Append(arg As Variant): If TypeOf arg Is cString ... Else Len(arg))
            tv, x0 = self.tmp('Variant'), x.code
            x = E(tv, 'Variant')
        elif not is_obj(x.t) and x.t != 'Object':
            self.err("type mismatch", e)                # TypeOf s Is ... of a String / a number: VB6's compile error
        r = self.x_typeof_obj(x, e)
        if tv is None:
            return r
        return E(f"(({tv} = {x0}), vb_isobject({tv}) ? {r.code} : 0)", 'Boolean')

    def x_typeof_obj(self, x, e):
        low = e.cls.lower()
        low = low[3:] if low.startswith('vb.') else low
        if low in VB_OBJECT_TYPES and low not in self.c.classes:
            return E(f'vb_typeof_name({self.conv(x, "Object", e)}, "{low}")', 'Boolean')
        t = self.c.resolve_type(self.mk, e.cls, e)
        if not is_obj(t):
            self.err(f"expected: class name ({e.cls})", e)
        short = low.rpartition('.')[2]
        if 'msxml' in self.c.typelibs and (t.startswith('O:msxml.') or (t == 'Object' and short in MSXML_NAMES)):
            # (runtime/xml.c: an object of COM - Windows' MSXML - is asked for the IID of the interface, a coclass its
            # default interface, as VB6 does; one of the runtime's own answers by the interface's name)
            v2 = low.startswith('msxml.') or not any(str(d.get('guid', '')).upper() == '{F5078F18-C551-11D3-89B9-0000F81FE221}'
                                                     for d in getattr(self.c.typelibs, 'ext', ()))
            hit = MSXML_IIDS['MSXML' if v2 and short in MSXML_IIDS['MSXML'] else 'MSXML2'].get(short)
            if hit:
                return E(f'vb_xml_typeof_iid({self.conv(x, "Object", e)}, "{hit[0]}", "{hit[1]}")', 'Boolean')
            return E(f'vb_xml_typeof({self.conv(x, "Object", e)}, "{short}")', 'Boolean')   # (runtime/xml.c)
        if t == 'Object' and e.cls.lower() != 'object':
            st = self.c.com_static_iface(e.cls)  # Lib.IFace / Lib.Class of a type library: QueryInterface (com.c)
            if st is not None and st.get('iid'):
                return E(f'vb_typeof_iid({self.conv(x, "Object", e)}, "{st["iid"]}")', 'Boolean')
        return E(f"vb_typeof({self.conv(x, 'Object', e)}, {self.c.cls_ref(t)})", 'Boolean')

    def x_un(self, e):
        a = self.expr(e.e)
        if e.op == 'NOT' and a.arr is not None and a.code is None:
            # Not arr: VB6 gives the complement of the array's SAFEARRAY pointer (-1: not dimensioned yet)
            return E(f"((vb_i32)~(({a.arr})->nd ? vb_varptr({a.arr}, (vb_i32)sizeof(vbarr)) : 0))", 'Long')
        if is_obj(a.t) and a.code is not None:  # -Text1, Not Check1: the value of the default property
            a = E(f'vb_late_o({self.conv(a, "Object", e)}, "", VBM_GET, 0, 0)', 'Variant')
        if e.op == '-':
            t = a.t
            if a.const and t in ('Integer', 'Long', 'Double', 'Single', 'Currency', 'LongLong') and \
                    not (t == 'Integer' and a.const[0] == -32768):
                return E(self.c.const_code(-a.const[0], t), t, const=(-a.const[0], t))
            if t == 'Variant':
                return E(f"vb_v_neg({a.code})", 'Variant')
            if t == 'String':
                return E(f"(-vb_s2d({a.code}))", 'Double')
            if a.ext:
                return E(f"(-({a.code}))", t, ext=True)
            if t in ('Integer', 'Boolean', 'Byte', 'Long') and self.native:   # native code: no overflow check
                return self.neg_wrap(E(a.code, 'Long' if t == 'Long' else 'Integer'))
            if t in ('Integer', 'Boolean', 'Byte'):
                return E(f"vb_sub_i(0, {a.code})", 'Integer')
            if t == 'Long':
                return E(f"vb_sub_l(0, {a.code})", 'Long')
            if t == 'Currency':
                return E(f"vb_sub_c(0, {a.code})", 'Currency')
            if t == 'LongLong':
                return E(f"((vb_i64)(0ull - (vb_u64)({a.code})))" if self.native else f"vb_sub_ll(0, {a.code})", t)
            return E(f"(-({a.code}))", t)
        # Not
        t = a.t
        if t == 'Variant':
            return E(f"vb_v_not({a.code})", 'Variant')
        if t == 'Boolean':
            return E(f"((vb_bool)~({a.code}))", 'Boolean')
        if t in ('Integer', 'Byte'):
            return E(f"((vb_i16)~({a.code}))", 'Integer') if t == 'Integer' else E(f"((vb_u8)~({a.code}))", 'Byte')
        if t == 'Long':
            return E(f"((vb_i32)~({a.code}))", 'Long')
        if t == 'LongLong':
            return E(f"((vb_i64)~({a.code}))", 'LongLong')
        return E(f"((vb_i32)~{self.conv(a, 'Long', e)})", 'Long')

    def num_type(self, ta, tb):
        """result type of + - * on two numeric types"""
        if 'Date' in (ta, tb):
            return 'Date'
        ra, rb = RANK[ta], RANK[tb]
        t = ta if ra >= rb else tb
        if t == 'Boolean':
            t = 'Integer'
        if {ta, tb} in ({'Single', 'Long'}, {'Single', 'LongLong'}):
            t = 'Double'
        if ta == 'Byte' and tb == 'Byte':
            t = 'Byte'
        elif t == 'Byte':
            t = 'Integer'
        return t

    def pure(self, e):
        """an expression without calls (literals, variables, operators on them): it can be evaluated in any order"""
        k = e.kind
        if k in ('num', 'str', 'date', 'bool', 'empty', 'null', 'nothing', 'pre'):
            return True
        hit = self.sched.get(id(e))
        if hit is not None and hit[0] is e:
            return True
        if k == 'paren':
            return self.pure(e.e)
        if k == 'un':
            return self.pure(e.e) if hasattr(e, 'e') else False
        if k == 'bin':
            return self.pure(e.l) and self.pure(e.r)
        if k == 'apply' and e.base.kind == 'name' and not e.args and getattr(e.base, 'suffix', None) is None:
            sy = self._lookup_quiet(e.base)      # a(): the whole array (an argument ByRef: not into a temporary,
            return sy is not None and sy.kind == 'var' and sy.array     # which would pass a copy - GamaSort)
        if k == 'apply' and e.base.kind == 'name' and e.args and getattr(e.base, 'suffix', None) is None:
            sy = self._lookup_quiet(e.base)      # a(i): an element of an array
            return (sy is not None and sy.kind == 'var' and sy.array
                    and all(a is not None and a.kind != 'named' and self.pure(a) for a in e.args))
        if k == 'name':
            try:
                sy = self.lookup(e.name, e, create=False)
            except Exception:
                return False
            return sy is not None and getattr(sy, 'kind', '') in ('var', 'const')
        return False

    def x_bin(self, e):
        op = e.op
        a = self.expr(e.l)
        # VB evaluates from left to right; C does not promise it for the arguments of a function:
        # when both sides call something, the left one is kept in a temporary first
        if (op != "IS" and a.code and a.arr is None and not is_udt(a.t) and not is_arr(a.t) and a.t != "void"
                and known_type(a.t) and not self.pure(e.l) and not self.pure(e.r)):
            t = self.tmp(a.t)
            self.pre.append(f"{t} = {self.conv(a, a.t)};")
            a = E(t, a.t)
        b = self.expr(e.r)
        if op == 'IS':
            for x in (a, b):
                if not (is_obj(x.t) or x.t == 'Variant'):
                    self.err("type mismatch: Is compares objects", e)
            return E(f"vb_ois({self.conv(a, 'Object', e)}, {self.conv(b, 'Object', e)})", 'Boolean')
        if is_udt(a.t) or is_udt(b.t):
            self.err("type mismatch: a Type cannot be used in an expression", e)
        if is_obj(a.t):
            a = self.cv(a, 'Variant', e)
        if is_obj(b.t):
            b = self.cv(b, 'Variant', e)
        if op == 'LIKE':
            return E(f"vb_like({self.conv(a, 'String', e)}, {self.conv(b, 'String', e)}, {self.compare_text})", 'Boolean')
        if op in ('AND', 'OR', 'XOR', 'EQV', 'IMP'):
            return self.logic(op, a, b, e)
        if op in ('=', '<>', '<', '>', '<=', '>='):
            return self.compare(op, a, b, e)
        if op == '&':
            if a.t == 'Variant' or b.t == 'Variant':
                return E(f"vb_v_cat({self.conv(a, 'Variant')}, {self.conv(b, 'Variant')})", 'Variant')
            return E(f"vb_scat({self.conv(a, 'String', e)}, {self.conv(b, 'String', e)})", 'String')
        if a.t == 'Variant' or b.t == 'Variant':
            fn = {'+': 'add', '-': 'sub', '*': 'mul', '/': 'div', '\\': 'idiv', 'MOD': 'mod', '^': 'pow'}[op]
            return E(f"vb_v_{fn}({self.conv(a, 'Variant')}, {self.conv(b, 'Variant')})", 'Variant')
        if op == '+' and a.t == 'String' and b.t == 'String':
            return E(f"vb_scat({a.code}, {b.code})", 'String')
        if a.t == 'String':
            a = self.cv(a, 'Double', e)
        if b.t == 'String':
            b = self.cv(b, 'Double', e)
        if op == '^':
            return E(f"vb_pow({self.conv(a, 'Double')}, {self.conv(b, 'Double')})", 'Double')
        if op == '/':
            # Single only when a Single meets a Single/Integer/Byte (Integer / Integer is a Double)
            if all(x.t in ('Byte', 'Integer', 'Single', 'Boolean') for x in (a, b)) and 'Single' in (a.t, b.t):
                return self.fop(a, '/', b, 'Single')
            return self.fop(a, '/', b, 'Double')
        if op in ('\\', 'MOD'):
            small = all(x.t in ('Byte', 'Integer', 'Boolean') for x in (a, b))
            if (op == '\\' and self.native and self.c.order[0] == 'fast' and b.const is not None
                    and b.const[0] == -1 and a.t in ('Integer', 'Long', 'Byte', 'Boolean')):
                # x \ -1 in native Fast code: a negation, without the overflow check (VB6)
                return self.neg_wrap(E(self.conv(a, 'Long' if not small else 'Integer'), 'Long' if not small else 'Integer'))
            fn = 'vb_idiv' if op == '\\' else 'vb_mod'
            if 'LongLong' in (a.t, b.t):         # (VBA 7: a LongLong operand: the whole of it)
                return E(f"{fn}_ll({self.conv(a, 'LongLong')}, {self.conv(b, 'LongLong')})", 'LongLong')
            r = f"{fn}({self.conv(a, 'Long')}, {self.conv(b, 'Long')})"
            if a.t == 'Byte' and b.t == 'Byte':
                return E(f"((vb_u8){r})", 'Byte')
            if small:
                return E(f"vb_cint((double){r})", 'Integer')
            return E(r, 'Long')
        t = self.num_type(a.t, b.t)
        fn = {'+': 'add', '-': 'sub', '*': 'mul'}[op]
        if self.noovf and t in ('Integer', 'Long', 'Byte', 'LongLong') or (self.noovf and t == 'Currency' and op != '*'):
            # Remove Integer Overflow Checks: two's complement, as the processor does it
            A, B = self.conv(a, t), self.conv(b, t)
            sym = {'+': '+', '-': '-', '*': '*'}[op]
            if t == 'Integer':
                return E(f"((vb_i16)((vb_i32)({A}) {sym} (vb_i32)({B})))", t)
            if t == 'Byte':
                return E(f"((vb_u8)((vb_i32)({A}) {sym} (vb_i32)({B})))", t)
            if t == 'Long':
                return E(f"((vb_i32)((vb_u32)({A}) {sym} (vb_u32)({B})))", t)
            if t == 'LongLong':
                return E(f"((vb_i64)((vb_u64)({A}) {sym} (vb_u64)({B})))", t)
            return E(f"((vb_cy)((vb_u64)({A}) {sym} (vb_u64)({B})))", t)
        if t == 'Date':
            if op == '-' and a.t == 'Date' and b.t == 'Date':
                return E(f"vb_chkd((double)({a.code}) - (double)({b.code}))", 'Double')
            sym = {'+': '+', '-': '-', '*': '*'}[op]
            return E(f"vb_chkd({self.conv(a, 'Double')} {sym} {self.conv(b, 'Double')})",
                     'Double' if op == '*' else 'Date')
        if t == 'Integer':
            return E(f"vb_{fn}_i({self.conv(a, 'Integer')}, {self.conv(b, 'Integer')})", 'Integer')
        if t == 'Long':
            return E(f"vb_{fn}_l({self.conv(a, 'Long')}, {self.conv(b, 'Long')})", 'Long')
        if t == 'Byte':
            return E(f"vb_{fn}_b({a.code}, {b.code})", 'Byte')
        if t == 'Currency':
            return E(f"vb_{fn}_c({self.conv(a, 'Currency')}, {self.conv(b, 'Currency')})", 'Currency')
        if t == 'LongLong':
            return E(f"vb_{fn}_ll({self.conv(a, 'LongLong')}, {self.conv(b, 'LongLong')})", 'LongLong')
        return self.fop(a, op, b, t)

    def ld(self, x):
        """an operand of a floating-point operation, in extended precision"""
        if x.ext:
            return f"({x.code})"
        return f"((vb_ld){self.conv(x, 'Double')})"

    def fop(self, a, op, b, t):
        """a + b, a - b, a * b, a / b of Single / Double: on the FPU of VB6, in extended precision; the value is
        rounded when it is stored, passed or compared"""
        fn = 'vb_fxd' if op == '/' else 'vb_fx'
        return E(f"{fn}({self.ld(a)} {op} {self.ld(b)})", t, ext=True)

    def neg_wrap(self, a):
        """-a of an Integer / Long without the overflow check: -(-32768) = -32768 (native code of VB6)"""
        if a.t == 'Long':
            return E(f"((vb_i32)(0u - (vb_u32)({a.code})))", 'Long')
        return E(f"((vb_i16)-(vb_i32)({a.code}))", 'Integer')

    def logic(self, op, a, b, e):
        if a.t == 'Variant' or b.t == 'Variant':
            return E(f"vb_v_{op.lower()}({self.conv(a, 'Variant')}, {self.conv(b, 'Variant')})", 'Variant')
        if a.t == 'Boolean' and b.t == 'Boolean':
            t, ct = 'Boolean', 'vb_bool'
        elif all(x.t in ('Boolean', 'Byte', 'Integer') for x in (a, b)):
            t, ct = ('Byte', 'vb_u8') if a.t == b.t == 'Byte' else ('Integer', 'vb_i16')
        elif 'LongLong' in (a.t, b.t):
            t, ct = 'LongLong', 'vb_i64'
        else:
            t, ct = 'Long', 'vb_i32'
        x, y = self.conv(a, t, e), self.conv(b, t, e)
        expr = {'AND': f"({x}) & ({y})", 'OR': f"({x}) | ({y})", 'XOR': f"({x}) ^ ({y})",
                'EQV': f"~(({x}) ^ ({y}))", 'IMP': f"(~({x})) | ({y})"}[op]
        return E(f"(({ct})({expr}))", t)

    def compare(self, op, a, b, e):
        opi = {'=': 0, '<>': 1, '<': 2, '>': 3, '<=': 4, '>=': 5}[op]
        if a.t == 'Variant' or b.t == 'Variant':
            flags = self.compare_text | (2 if a.t != 'Variant' else 0) | (4 if b.t != 'Variant' else 0)
            return E(f"vb_v_cmp({self.conv(a, 'Variant')}, {self.conv(b, 'Variant')}, {opi}, {flags})", 'Variant')
        if a.t == 'String' and b.t == 'String':
            return E(f"((vb_bool)-(vb_scmp({a.code}, {b.code}, {self.compare_text}) {op_c(op)} 0))", 'Boolean')
        if a.t == 'String':
            a = self.cv(a, 'Double', e)
        if b.t == 'String':
            b = self.cv(b, 'Double', e)
        t = 'Double'
        if a.t == 'Currency' and b.t == 'Currency':
            t = 'Currency'
        elif a.t in ('Integer', 'Long', 'Byte', 'Boolean') and b.t in ('Integer', 'Long', 'Byte', 'Boolean'):
            t = 'Long'
        elif a.t in ('Integer', 'Long', 'Byte', 'Boolean', 'LongLong') and \
                b.t in ('Integer', 'Long', 'Byte', 'Boolean', 'LongLong'):
            t = 'LongLong'                       # (exact: all 64 bits)
        if t == 'Double' and 'Date' not in (a.t, b.t):
            # VB6 rounds each side to its type (a Single to a Single), unless Allow Unrounded Floating Point
            A, B = (self.ld(a), self.ld(b)) if self.unrounded else (self.conv(a, t), self.conv(b, t))
            if self.noflpt or self.unrounded:
                # NaN (no checks): the flags of the FPU say "equal" and "below". (Both sides go into variables
                # first: the Tiny C Compiler compares a long double that a function returns wrong.)
                self.ntmp += 1
                k = self.ntmp
                nan = ('-1' if op in ('=', '<', '<=') else '0') if self.noflpt else '0'
                return E(f"((vb_bool)({{ vb_ld _a{k} = {A}, _b{k} = {B}; (_a{k} != _a{k} || _b{k} != _b{k}) ? {nan} "
                         f": -(_a{k} {op_c(op)} _b{k}); }}))", 'Boolean')
            return E(f"((vb_bool)-({A} {op_c(op)} {B}))", 'Boolean')
        return E(f"((vb_bool)-({self.conv(a, t)} {op_c(op)} {self.conv(b, t)}))", 'Boolean')

    def cond(self, e):
        """C condition (int) of a VB expression used in If/While/Until"""
        x = self.expr(e)
        if is_obj(x.t):
            x = self.cv(x, 'Variant', e)
        if is_udt(x.t):
            self.err("type mismatch", e)
        if x.t == 'Variant':
            return f"vb_v_truth({x.code})"
        if x.t == 'String':
            return f"vb_s2bool({x.code})"
        if x.t == 'Currency':
            return f"(({x.code}) != 0)"
        return f"(({x.code}) != 0)"

    # ---------------------------------------------------------------- calls
    def safearray_vector(self, s, args, node):
        """Declare Function EmptyByteArray Lib "oleaut32" Alias "SafeArrayCreateVector" (Optional ByVal VarType As
        VbVarType = vbByte, Optional ByVal Low As Long = 0, Optional ByVal Count As Long = 0) As Byte(): the VB6 idiom
        for an array with Count elements from Low (UBound = Low - 1 when Count is 0); made here as an array of the
        program, on every system (wqweto's Biff12Writer, VbPeg, ZipArchive, NinePatch, VbGcp)"""
        entry = (getattr(s, 'dll_entry', None) or s.name or '').lower()
        lib = os.path.basename((getattr(s, 'dll_lib', '') or '').replace('\\', '/')).lower()
        if entry != 'safearraycreatevector' or not lib.startswith('oleaut32'):
            self.err(f"a Declare that returns an array is supported only for oleaut32's SafeArrayCreateVector: "
                     f"{s.name}", node)
        params = list(s.params)
        vals = [None] * len(params)
        for i, a in enumerate(args):
            if a is None:
                continue
            if a.kind == 'named':
                k = next((j for j, p in enumerate(params) if p.name.lower() == a.name.lower()), None)
                if k is None:
                    self.err(f"named argument not found: {a.name}", node)
                vals[k] = a.e
            elif i < len(vals):
                vals[i] = a
            else:
                self.err(f"wrong number of arguments: {s.name}", node)
        codes = []
        for j, p in enumerate(params[:3]):
            if vals[j] is not None:
                codes.append(self.conv(self.expr(vals[j]), 'Long', vals[j]))
            elif p.default:
                codes.append(self.conv(E(self.c.const_code(*p.default), p.default[1]), 'Long'))
            elif p.optional:
                codes.append('0')
            else:
                self.err(f"argument not optional: {p.name}", node)
        while len(codes) < 3:
            codes.append('0')
        et = s.rt[2:]
        if is_udt(et):
            self.err("SafeArrayCreateVector of a Type is not supported", node)
        r = self.tmp(s.rt)
        self.pre.append(f"{{ vb_i32 lb_lo = {codes[1]}, lb_n = {codes[2]}; if (lb_n < 0) vb_raise(5); "
                        f"else if (lb_n == 0) {{ vb_aempty(&{r}, sizeof({ctype(et)}), {akind(et)}); {r}.lb[0] = lb_lo; "
                        f"{r}.ub[0] = lb_lo - 1; }} "
                        f"else vb_adim(&{r}, sizeof({ctype(et)}), {akind(et)}, 0, 1, lb_lo, lb_lo + lb_n - 1); }}")
        self.post.append(f"vb_afree(&{r});")
        return E(None, s.rt, arr=f"&{r}")

    def vararg_arg(self, s, a, node):
        """an argument of the "..." of a variadic C procedure (issue #11): as its own type, with C's default argument
        promotions - an integer as an int (8 bytes for LongLong / Currency), a Single or Double as a double, a String
        as the address of its ANSI copy (of the String itself, Unicode, when the procedure's name ends in W), a
        Variant as what it holds"""
        if a is None:
            self.err(f"an argument of {s.name} is missing", node)
        if a.kind == 'named':
            self.err("named arguments are not supported with Declare procedures yet", node)
        x = self.expr(a.e if a.kind == 'paren' else a)
        t = x.t
        wide = str(getattr(s, 'dll_entry', '') or '').endswith('W')
        if t == 'String':
            if wide:
                sx = f"*{x.ptr}" if x.ptr is not None and not x.prop and not x.fix else self.conv(x, 'String', a)
                return f"{{ VBD_INT, (vb_i64)vb_strptr({sx}), 0, 0, 0 }}"
            if x.ptr is not None and not x.prop and not x.fix:
                ptr = x.ptr
            else:
                tmp = self.tmp('String')
                self.pre.append(f"vb_sset(&{tmp}, {self.conv(x, 'String', a)});")
                self.post.append(f"vb_sfree(&{tmp});")
                ptr = f"&{tmp}"
            return f"{{ VBD_STR, 0, 0, 0, {ptr} }}"
        if t in ('Double', 'Date', 'Single'):
            return f"{{ VBD_DBL, 0, (double)({self.conv(x, t, a)}), 0, 0 }}"
        if t in ('Currency', 'LongLong'):
            return f"{{ VBD_CUR, (vb_i64)({self.conv(x, t, a)}), 0, 0, 0 }}"
        if t in ('Byte', 'Integer', 'Long', 'Boolean'):
            return f"{{ VBD_INT, (vb_i64)({self.conv(x, 'Long', a)}), 0, 0, 0 }}"
        if t == 'LongPtr':
            return f"{{ VBD_INT, (vb_i64)({self.conv(x, t, a)}), 0, 0, 0 }}"
        if t == 'Variant':
            tmp = self.tmp('String')
            self.post.append(f"vb_sfree(&{tmp});")
            return f"vb_dllarg_var({self.conv(x, 'Variant', a)}, &{tmp}, {1 if wide else 0})"
        what = 'a user-defined type' if is_udt(t) else 'an array' if is_arr(t) else 'an object' if (
            is_obj(t) or t == 'Object') else t
        self.err(f"an argument of a variadic procedure is a number or a String, not {what}", node)

    def call_dll(self, s, args, node, this=None, extra=None, raw=False, first=None):
        """call of a Declare procedure: vb_dllcall with one vb_dllarg per argument (this: the interface pointer a
        method of a vtable gets first, com_vtcall)"""
        rr = getattr(s, 'tlb_recret', None)
        if rr and extra is None and this is None and s.params:
            # a function of a type library that returns a record by value (D2D1ConvertColorSpace of D2DVB.tlb): the
            # address of a record of ours first (tlbdecl _record_ret_declare), the record is the value
            import copy
            t = s.params[0].t
            slot = self.tmp(t, init=False)
            self.decls[-1] = f"{ctype(t)} {slot};"
            self.pre.append(f"memset(&{slot}, 0, sizeof {slot}); U_{t[2:]}_init(&{slot});")
            self.free_after(slot, t, self.post)
            s2 = copy.copy(s)
            s2.params, s2.tlb_recret, s2.rt = s.params[1:], None, None
            r = self.call_dll(s2, args, node, first=f"{{ VBD_PTR, 0, 0, (void *)&{slot}, 0 }}")
            self.pre.append(f"{r.code};")
            return E(slot, t, ptr=f"&{slot}")
        rv = getattr(s, 'tlb_retval', None)
        if rv and rv.startswith('rec:') and extra is None and this is None and is_udt(s.rt or ''):
            # [out, retval] of a record (IIDFromString of wqweto's VBD3D11.tlb As VBGUID): a record of ours in VB6's
            # layout for the DLL (VBD_UDT), the HRESULT raised when it fails
            u, tv = s.rt[2:], self.tmp(s.rt, init=False)
            r = self.call_dll(s, args, node, extra=f"{{ VBD_UDT, 0, 0, (void *)&{tv}, (vbs *)&UD_{u} }}", raw=True)
            self.pre.append(f"memset(&{tv}, 0, sizeof {tv}); U_{u}_init(&{tv}); vb_com_hrchk((vb_i32)({r.code}));")
            self.post.append(udt_free_code(s.rt, '&' + tv))
            return E(tv, s.rt, ptr=f"&{tv}")
        if rv and extra is None and this is None:
            # a module function of a type library with an [out, retval] parameter (oleexp's SHGetDesktopFolder,
            # OleTranslateColor): the slot of the value as the last argument, the HRESULT raised when it fails
            slot = self.tmp('LongLong' if rv == 'Object' else rv)
            self.pre.append(f"{slot} = 0;")
            r = self.call_dll(s, args, node, extra=f"{{ VBD_PTR, 0, 0, (void *)&{slot}, 0 }}", raw=True)
            hr = f"((vb_i32){r.code})"
            val = f"vb_com_from_ret({slot})" if rv == 'Object' else slot
            fail = '(vbobj)0' if rv == 'Object' else '0'
            return E(f"({{ vb_com_hrchk({hr}); vb_errpend ? {fail} : {val}; }})", s.rt)
        if s.rt and is_arr(s.rt) and extra is None and this is None:
            return self.safearray_vector(s, args, node)
        if any(a is not None and a.kind == 'named' for a in args):
            self.err("named arguments are not supported with Declare procedures yet", node)
        vararg = getattr(s, 'vararg', None)
        if len(args) > len(s.params) and not vararg:
            self.err(f"wrong number of arguments: {s.name}", node)
        if any(getattr(p, 'byval_udt', False) for p in s.params):
            self.err("User-defined type may not be passed ByVal", node)
        out = []
        for i, p in enumerate(s.params):
            a = args[i] if i < len(args) else None
            if a is None:
                if not p.optional:
                    self.err(f"argument not optional: {p.name}", node)
                if p.default:
                    dv = E(self.c.const_code(*p.default), p.default[1])
                elif is_obj(p.t):                # (an optional object of a type library: Nothing - the DirectSound
                    dv = E('((vbobj)0)', p.t)    # of DirectMusicPerformance8.InitAudio, the DX8 SDK samples)
                elif p.t == 'Variant' and not p.byval and not getattr(p, 'rawvar', False):
                    # an optional Variant left out (VARIANT * of a type library: IVBCollection.Add's Key / Before /
                    # After of wqweto's VBWebView2Impl.tlb): VB6 passes a missing one, VT_ERROR DISP_E_PARAMNOTFOUND
                    # (Phase 59b; a Long 0 before - Collection.Add got Before = 0, error 5)
                    dv = E('vb_v_missing()', 'Variant')
                else:
                    dv = E('0', 'Long')
                x = dv
            elif a.kind == 'paren':             # ByVal s: the String itself (the procedure writes into it)
                x = self.expr(a.e)
            else:
                x = self.expr(a)
            byval = p.byval or (p.t == 'Any' and a is not None and a.kind == 'paren')
            if getattr(p, 'bstr', False):        # a method of a vtable: a BSTR (Unicode) as COM has it
                if x.ptr is not None and x.t == 'String' and not x.prop and not x.fix:
                    ptr = x.ptr
                else:
                    tmp = self.tmp('String')
                    self.pre.append(f"vb_sset(&{tmp}, {self.conv(x, 'String', a)});")
                    if not byval and x.ptr is not None and not x.prop:
                        self.post.append(f"if (!vb_errpend) {self.store_code(x, E(tmp, 'String'), a)}")
                    self.post.append(f"vb_sfree(&{tmp});")
                    ptr = f"&{tmp}"
                out.append(f"{{ {'VBD_BSTR' if byval else 'VBD_BSREF'}, 0, 0, 0, {ptr} }}")
                continue
            if getattr(p, 'iid', None) is not None and byval:   # IFoo *: the interface pointer of the object
                iid = f'"{p.iid}"' if p.iid else '0'
                out.append(f"{{ VBD_OBJ, 0, 0, (void *)({self.conv(x, 'Object', a)}), (vbs *){iid} }}")
                continue
            if p.array:
                ref, _, _ = self.array_target(a, a)
                out.append(f"{{ VBD_ARR, 0, 0, (void *)({ref}), 0 }}")   # (dll.c: its data for a DLL)
                continue
            if p.t == 'Any' and is_udt(x.t):
                byval = False                   # ByVal t (a Type) for As Any: its address all the same
            if byval:
                t = x.t if p.t == 'Any' else p.t
                if t == 'Variant' and p.t == 'Any':
                    pt = self.ctl_prop_type(a.e if a.kind == 'paren' else a) or self.std_prop_type(a)
                    if pt in ('String', 'Long', 'Integer', 'Boolean', 'Byte', 'Single', 'Double'):
                        # ByVal Text1.Text: VB6 binds the property of an intrinsic control early, its type (String)
                        # goes, not a Variant (WizzForm Sender, Sound Association: was error 49)
                        x, t = E(self.conv(x, pt, a), pt), pt
                if t == 'Variant' and p.t == 'Any':
                    # VB6 pushes the 16 bytes of the VARIANT: "Bad DLL calling convention" (error 49)
                    self.pre.append(f"(void)({self.conv(x, 'Variant', a)});")
                    out.append("{ VBD_BADCC, 0, 0, 0, 0 }")
                    continue
                if t == 'Variant':
                    t = 'Long'
                if t == 'String' and getattr(p, 'wide', False):
                    # [in] LPWSTR of a type library: the String itself, Unicode (VB6 passes its BSTR as it is)
                    sx = f"*{x.ptr}" if x.ptr is not None and x.t == 'String' and not x.prop else self.conv(x, 'String', a)
                    out.append(f"{{ VBD_INT, (vb_i64)vb_strptr({sx}), 0, 0, 0 }}")
                    continue
                if t == 'String':
                    if x.ptr is not None and x.t == 'String' and not x.prop:
                        ptr = x.ptr
                    else:
                        tmp = self.tmp('String')
                        self.pre.append(f"vb_sset(&{tmp}, {self.conv(x, 'String', a)});")
                        self.post.append(f"vb_sfree(&{tmp});")
                        ptr = f"&{tmp}"
                    out.append(f"{{ VBD_STR, 0, 0, 0, {ptr} }}")
                elif t in ('Double', 'Date'):
                    out.append(f"{{ VBD_DBL, 0, (double)({self.conv(x, t, a)}), 0, 0 }}")
                elif t == 'Single':                  # 4 bytes on the stack of x86, a float in XMM on x86-64
                    out.append(f"{{ VBD_SNG, 0, (double)({self.conv(x, t, a)}), 0, 0 }}")
                elif t in ('Currency', 'LongLong'):  # its 8 bytes
                    # a ByVal LongLong parameter whose name says it is a pointer (lpString2, pData, SrcPtr): d = 1,
                    # dll.c ll_addr gives the procedure the real address of a VarPtr / StrPtr / AddressOf number
                    mark = 1 if (t == 'LongLong' and p.t == 'LongLong' and this is None and
                                 ptr_param_name(getattr(p, 'name', '') or '')) else 0
                    out.append(f"{{ VBD_CUR, (vb_i64)({self.conv(x, t, a)}), {mark}, 0, 0 }}")
                elif is_obj(t) and this is not None:
                    # a method of a vtable (a type library): VB6 pushes the interface pointer the variable holds -
                    # that of its type (CreateBitmapFromWicBitmap(ByVal cConverter, ...) of The trick's Direct2D:
                    # the ObjPtr number of the runtime was called as an IWICBitmapSource)
                    try:
                        ifc = self.com_expr_iface(a.e if a is not None and a.kind == 'paren' else a)
                    except Exception:                # noqa: BLE001
                        ifc = None
                    iid = f'"{ifc["iid"]}"' if ifc and ifc.get('iid') else '0'
                    out.append(f"{{ VBD_OBJ, 0, 0, (void *)({self.conv(x, 'Object', a)}), (vbs *){iid} }}")
                elif is_obj(t):
                    # a Declare: the ObjPtr number of an object of the program; an object of COM: its interface
                    # pointer, as VB6 passes it (GdipLoadImageFromStream(ByVal Stream As IUnknown, ...) of an IStream
                    # from CreateStreamOnHGlobal: fafalone's ucShellBrowse crashed in gdiplus) - dll.c vb_dllarg_obj
                    iid = '"{00000000-0000-0000-C000-000000000046}"' if (
                        str(p.t).lower().split('.')[-1] == 'iunknown' or
                        (getattr(p, 'decl_tname', '') or '').lower().split('.')[-1] == 'iunknown') else '0'
                    if iid == '0':                   # ByVal x As Lib.IFace: its IID (an object of the program that
                        try:                         # Implements it passes its interface: RegisterDragDrop(h, Me))
                            ifc = self.c.com_static_iface(getattr(p, 'com_t', None) or str(p.t))
                        except Exception:            # noqa: BLE001
                            ifc = None
                        if ifc and ifc.get('iid'):
                            iid = f'"{ifc["iid"]}"'
                    out.append(f"vb_dllarg_obj({self.conv(x, 'Object', a)}, {iid})")
                else:
                    out.append(f"{{ VBD_INT, (vb_i64)({self.conv(x, t, a)}), 0, 0, 0 }}")
                continue
            # ByRef: the address of the variable (a copy for an expression)
            t = x.t if p.t == 'Any' else p.t
            if is_udt(t) and x.t == t and x.ptr is not None and not x.prop and t[2:] in self.c.udts:
                # a Type: in the layout of VB6 (ANSI strings), made and read back by the runtime
                # an element of an array of a Type (GetColumns(flags, keys(0), n) of IColumnManager): the elements from it
                # to the end go too, in the VB6 layout, as VB6 passes the array's memory (dll.c marshal_in)
                cnt = f"vb_arest({x.ptr}, {x.aref})" if getattr(x, 'aref', None) else '0'
                out.append(f"{{ VBD_UDT, {cnt}, 0, (void *)({x.ptr}), (vbs *)&UD_{t[2:]} }}")
                continue
            # (IFoo ** of a method of a type library: the IID of IFoo, so that Windows gives the method that interface of
            # an object of COM - its IUnknown was another pointer for Direct3D 11's views, OMSetRenderTargets 1, rtv:
            # a crash in d3d11.dll, Phase 58b)
            oiid = f'(vbs *)"{p.iid}"' if getattr(p, 'iid', None) else '0'
            if (p.t == 'Any' or is_obj(p.t) or p.t == 'Object') and is_obj(x.t) and x.ptr is not None and not x.prop:
                # (IPic As IPicture of OleCreatePictureIndirect: the object the procedure makes)
                # an object variable: its ObjPtr, and what the procedure leaves becomes the object (VB6 trick)
                out.append(f"{{ VBD_OREF, 0, 0, (void *)({x.ptr}), {oiid} }}")
                continue
            # a String: the address of an ANSI BSTR (also for As Any); a Variant: a VARIANT
            def arg(ref):
                if t == 'String':
                    return f"{{ VBD_SREF, 0, 0, 0, {ref} }}"
                if is_obj(t) or t == 'Object':
                    # an object expression (Nothing, a call) ByRef: a temporary object variable, as one of the
                    # program (its ObjPtr; what the procedure leaves there: InitAudio's DirectSound, DEV-20 rd39)
                    return f"{{ VBD_OREF, 0, 0, (void *)({ref}), {oiid} }}"
                # (an array of DxVBLib, com_vt_decl: the runtime's own slot takes the vbvar itself)
                vk = 'VBD_VAR' if t == 'Variant' and not getattr(p, 'rawvar', False) else 'VBD_PTR'
                if vk == 'VBD_PTR' and p.t == 'Long' and re.fullmatch(r'&[A-Za-z_]\w*', ref.strip()):
                    # a Long variable of its own (not a member, not an element): 64-bit Windows gives a DLL an
                    # 8-byte slot for it (a handle written there: dll.c)
                    return f"{{ VBD_PTR, -4, 0, (void *)({ref}), 0 }}"
                return f"{{ {vk}, 0, 0, (void *)({ref}), 0 }}"
            if x.ptr is not None and (x.t == t) and not x.prop and not (t == 'String' and x.fix):
                out.append(arg(x.ptr))
                continue
            tmp = self.tmp(t)
            self.pre.append(self.store_code(E(tmp, t, ptr=f"&{tmp}"), x, a))
            if x.ptr is not None and not x.prop:
                self.post.append(f"if (!vb_errpend) {self.store_code(x, E(tmp, t), a)}")
            self.free_after(tmp, t, self.post)
            out.append(arg(f"&{tmp}"))
        if vararg:
            for a in args[len(s.params):]:
                out.append(self.vararg_arg(s, a, node))
        if this is not None:
            out.insert(0, f"{{ VBD_INT, (vb_i64)({this}), 0, 0, 0 }}")
        if first is not None:
            out.insert(0, first)
        if extra is not None:
            out.append(extra)
        argv = f"{len(out)}, (vb_dllarg[]){{ {', '.join(out)} }}" if out else "0, 0"
        if raw:
            return E(f"vb_dllcall(&{s.cname}, {argv})", 'Long')
        rt = s.rt
        if rt is None:
            return E(f"(void)vb_dllcall(&{s.cname}, {argv})", 'void')
        if rt in ('Double', 'Date'):
            return E(f"(({ctype(rt)})vb_dllcall_d(&{s.cname}, {argv}))", rt)
        if rt == 'Single':
            return E(f"(({ctype(rt)})vb_dllcall_f(&{s.cname}, {argv}))", rt)
        if rt in ('Long', 'Integer', 'Byte', 'Boolean', 'Currency', 'LongLong'):
            return E(f"(({ctype(rt)})vb_dllcall(&{s.cname}, {argv}))", rt)
        if rt == 'Variant':
            return E(f"vb_v_l((vb_i32)vb_dllcall(&{s.cname}, {argv}))", rt)
        if rt == 'String':
            return E(f"vb_dllcall_s(&{s.cname}, {argv})", rt)
        if is_obj(rt):                          # an interface pointer (SHCreateMemStream As IStream of oleexp): the
            return E(f"vb_com_from_ret(vb_dllcall(&{s.cname}, {argv}))", rt)   # object, its reference
        if is_udt(rt):
            # a Type returned by value (VbYoga's YGNodeStyleGetWidth As YogaValue; VB6 takes it): one of 8 bytes or
            # less comes back in EAX:EDX (x64: RAX), a larger one through a hidden first pointer - in VB6's layout,
            # made into ours by the runtime
            u, tv = rt[2:], self.tmp(rt, init=False)
            self.pre.append(f"memset(&{tv}, 0, sizeof {tv}); U_{u}_init(&{tv});")
            self.post.append(udt_free_code(rt, '&' + tv))
            if self.c.udt_lenb(rt) <= 8:
                self.pre.append(f"{{ vb_i64 lb_rv = vb_dllcall(&{s.cname}, {argv}); "
                                f"if (!vb_errpend) vb_udt_from_native(&UD_{u}, &{tv}, &lb_rv); }}")
            else:
                out2 = [f"{{ VBD_UDT, 0, 0, (void *)&{tv}, (vbs *)&UD_{u} }}"] + out
                self.pre.append(f"(void)vb_dllcall(&{s.cname}, {len(out2)}, (vb_dllarg[]){{ {', '.join(out2)} }});")
            return E(tv, rt, ptr=f"&{tv}")
        self.err(f"Declare functions returning {rt} are not supported yet", node)

    def call_proc(self, s, args, node, as_stmt=False, self_code=None):
        if getattr(s, 'dll', False):
            return self.call_dll(s, args, node)
        if getattr(s, 'cls', None) and self_code is None:
            if self.cls != s.cls:
                self.err(f"{s.name} is a member of class {self.c.classes[s.cls].name}: use object.{s.name}", node)
            self_code = 'vb_self'
        params = s.params
        pos, named = [], {}
        for a in args:
            if a is not None and a.kind == 'named':
                named[a.name.lower()] = a.e
            else:
                if named:
                    self.err("expected: named argument", node)
                pos.append(a)
        if pos and isinstance(pos[-1], _PropVal) and len(pos) < len(params) and \
                not getattr(params[-1], 'paramarray', False):
            # Property Let / Set: the value is the last parameter, also when Optional ones before it are left out
            # (VBCCR's Set FBandPicture(ID) = v with Optional ByRef Picture before ByVal Value)
            pos = pos[:-1] + [None] * (len(params) - len(pos)) + [pos[-1]]
        cargs, post = [], []
        if params and getattr(params[-1], 'paramarray', False):
            rest = pos[len(params) - 1:]
            pos = pos[:len(params) - 1]
            vals = []
            for a in rest:
                if a is None:
                    vals.append('vb_v_missing()')
                else:
                    x = self.expr(a)
                    vals.append(self.conv(x, 'Variant', a))
            t = self.tmp('A:Variant')
            self.pre.append(f"vb_aparam(&{t}, {len(vals)}, " + (f"(vbvar[]){{ {', '.join(vals)} }});" if vals else "0);"))
            post.append(f"vb_afree(&{t});")
            params = params[:-1]
            pa_arg = f"&{t}"
        else:
            pa_arg = None
        if len(pos) > len(params):
            self.err(f"wrong number of arguments: {s.name}", node)
        for i, p in enumerate(params):
            a = pos[i] if i < len(pos) else named.pop(p.name.lower(), None)
            if a is None:
                if not p.optional:
                    self.err(f"argument not optional: {p.name}", node)
                if p.default is not None:
                    dv = E(self.c.const_code(*p.default), p.default[1])
                elif p.t == 'Variant':
                    dv = E('vb_v_missing()', 'Variant')
                else:
                    dv = E(self.c.const_code(*default_of(p.t)), p.t)
                if p.byval:
                    cargs.append(self.conv(dv, p.t))
                else:
                    t = self.tmp(p.t)
                    self.pre.append(self.store_code(E(t, p.t, ptr=f"&{t}"), dv, node))
                    self.free_after(t, p.t, post)
                    cargs.append(f"&{t}")
                continue
            if p.array:
                if a.kind == 'apply' and not a.args:           # Fill s(): the array named with ()
                    a = a.base
                if a.kind == 'member':
                    x = self.member(a, None, a)
                    if x.arr is None:            # a member that gives no array variable (a late-bound method of a
                        cargs.append(self.array_temp(x, p.t, a))   # component: oRs.ToJSONUTF8() of wqweto's TC6
                        continue                 # TestRunnerBin): its value, as a temporary array
                    et = x.t[2:] if is_arr(x.t) else x.t
                    if et != p.t:
                        self.err(f"ByRef argument type mismatch: {self.describe(a)}", a)
                    cargs.append(x.arr)
                    continue
                if a.kind == 'name':
                    ref, et, _ = self.array_target(a, a)
                    if et != p.t:
                        self.err(f"ByRef argument type mismatch: {self.describe(a)}", a)
                    cargs.append(ref)
                    continue
                if a.kind == 'pre' and a.value.arr is not None and a.value.code is None:
                    # an array evaluated first (order_args: another argument calls something): the array itself,
                    # ByRef, not a copy - Wav_BuildHeader udt(i).bytes, rate, ... (a UDT field), as GamaSort t()
                    x = a.value
                    xt = x.t[2:] if is_arr(x.t) else x.t
                    if xt != p.t:
                        self.err(f"ByRef argument type mismatch: {self.describe(a)}", a)
                    cargs.append(x.arr)
                    continue
                cargs.append(self.array_temp(self.expr(a), p.t, a))   # Inv(Inv(m)), StrConv(s, vbFromUnicode)
                continue
            if not p.byval and p.t == 'Variant' and a.kind == 'apply' and a.args and a.base.kind == 'name' \
                    and all(g is not None and g.kind != 'named' for g in a.args):
                vsy = self._lookup_quiet(a.base)
                if vsy is not None and vsy.kind == 'var' and not vsy.array and vsy.t == 'Variant' \
                        and getattr(vsy, 'storage', None) != 'ret':   # (F(x) in Function F: a call, mdJson)
                    # v(i) of a Variant that holds an array, to a ByRef Variant: the element ByRef, as VB6 - what the
                    # procedure leaves comes back into it (VB6 oracle DEV-48/varswap: SWAP ArrayName(i), ArrayName(j))
                    vv = self.var_ref(vsy)
                    ix = []
                    for g in a.args:
                        ixt = self.tmp('Variant')
                        self.pre.append(f"vb_vset(&{ixt}, {self.conv(self.expr(g), 'Variant', g)});")
                        ix.append(ixt)
                    il = f"{len(ix)}, (vbvar[]){{ {', '.join(ix)} }}"
                    t = self.tmp('Variant')
                    self.pre.append(f"vb_vset(&{t}, vb_v_index({vv.code}, {il}));")
                    post.append(f"if (!vb_errpend && vb_isarray({vv.code})) vb_v_setindex({vv.ptr}, {t}, {il}, 0);")
                    for ixt in ix + [t]:
                        self.free_after(ixt, 'Variant', post)
                    cargs.append(f"&{t}")
                    continue
            x = self.expr(a)
            if x.t == 'void':
                self.err(f"expected function or variable: {self.describe(a)}", a)
            if p.byval:
                cargs.append(self.conv(x, p.t, a))
                continue
            if x.ptr is not None and x.t == p.t and not x.prop and not x.fix:
                lk = self.locked_array(a)
                if lk:                          # an element of a dynamic array: locked while the call runs
                    self.pre.append(f"vb_alock({lk});")
                    post.append(f"vb_aunlock({lk});")
                if x.code.startswith(('vb_oauto(', 'vb_oauto_comp(')):   # a variable As New given to a procedure: made first, as VB6
                    cargs.append(f"({x.code}, {x.ptr})")
                else:
                    cargs.append(x.ptr)
                continue
            if is_udt(p.t) and x.t == 'Variant' and self.c.rec_ok(p.t):
                # a Variant holding the Type (VT_RECORD) to a ByRef parameter of that Type: a copy, back after
                k = p.t[2:]
                t = self.tmp(p.t)
                self.pre.append(f"U_{k}_init(&{t}); vb_v2rec({self.conv(x, 'Variant', a)}, &UD_{k}, &{t});")
                if x.ptr is not None and a.kind not in ('paren', 'pre') and not x.prop:
                    post.append(f"if (!vb_errpend) vb_vset({x.ptr}, vb_v_rec(&{t}, &UD_{k}));")
                self.free_after(t, p.t, post)
                cargs.append(f"&{t}")
                continue
            if is_udt(p.t):
                if x.t != p.t:
                    self.err(f"ByRef argument type mismatch: {self.describe(a)}", a)
                t = self.tmp(p.t)
                self.pre.append(f"U_{p.t[2:]}_copy(&{t}, &{self.udt_value(x)});")
                self.free_after(t, p.t, post)
                cargs.append(f"&{t}")
                continue
            if x.ptr is not None and not x.prop and not x.fix and a.kind not in ('paren', 'pre') and p.t != 'Variant' \
                    and not (is_obj(p.t) and is_obj(x.t)):
                self.err(f"ByRef argument type mismatch: {self.describe(a)}", a)
            if is_arr(x.t) and p.t == 'Variant' and x.ptr is not None and a.kind not in ('paren', 'pre'):
                # the array of a Function, by its name inside it, to a ByRef Variant: the array goes in a Variant
                # and comes back from it (FreeImage_ZLibCompressEx(FreeImage_ZLibCompressVB, ...))
                t = self.tmp('Variant')
                self.pre.append(f"vb_vset(&{t}, {self.conv(x, 'Variant', a)});")
                post.append(f"if (!vb_errpend) vb_v2arr({t}, {x.ptr}, {vt_of(x.t[2:])});")
                self.free_after(t, 'Variant', post)
                cargs.append(f"&{t}")
                continue
            if is_arr(x.t) and p.t == 'Variant' and x.arr and a.kind not in ('paren', 'pre'):
                # an array variable to a ByRef Variant (VT_BYREF | VT_ARRAY in VB6): the array the procedure leaves in
                # the Variant comes back into the variable (wqweto's SearchCollection(c, 1, RetVal:=baKey) - Phase 37)
                vt = vt_of(x.t[2:])
                t = self.tmp('Variant')
                self.pre.append(f"vb_vset(&{t}, {self.conv(x, 'Variant', a)});")
                post.append(f"if (!vb_errpend && ({t}.vt & VT_ARRAY) && ({t}.vt & 0xFFF) == {vt}) "
                            f"vb_v2arr({t}, {x.arr}, {vt});")
                self.free_after(t, 'Variant', post)
                cargs.append(f"&{t}")
                continue
            # a value (or a variable of another type passed to a Variant): pass a copy
            t = self.tmp(p.t)
            self.pre.append(self.store_code(E(t, p.t, ptr=f"&{t}"), x, a))
            if x.ptr is not None and a.kind not in ('paren', 'pre') and not x.prop:
                # ByRef Variant parameter with a typed variable: copy the result back
                post.append(f"if (!vb_errpend) {self.store_code(x, E(t, p.t), a)}")
            self.free_after(t, p.t, post)
            cargs.append(f"&{t}")
        if named:
            self.err(f"named argument not found: {next(iter(named))}", node)
        if pa_arg is not None:
            cargs.append(pa_arg)
        if self_code is not None:
            cargs.insert(0, self_code)
        call = f"{s.cname}({', '.join(cargs)})"
        if s.rt and is_arr(s.rt):
            r = self.tmp(s.rt)
            self.pre.append(f"{r} = {call};")
            self.post.extend(post)
            self.post.append(f"vb_afree(&{r});")
            return E(None, s.rt, arr=f"&{r}")
        if s.rt and is_udt(s.rt):
            # a Type returned by value: keep it in a temporary until the end of the statement
            r = self.tmp(s.rt)
            self.pre.append(f"{r} = {call};")
            self.post.extend(post)
            self.post.append(f"U_{s.rt[2:]}_free(&{r});")
            return E(r, s.rt, ptr=f"&{r}")
        if post:
            if s.rt and not as_stmt:
                r = self.tmp(s.rt)
                self.pre.append(f"{r} = {call};")
                self.post.extend(post)
                return E(r, s.rt)
            self.post.extend(post)
        return E(call, s.rt or 'void')

    def free_after(self, t, ty, post):
        # temporaries that may receive an owned value from the callee
        c = udt_free_code(ty, '&' + t)
        if c:
            post.append(c)

    def udt_value(self, x):
        """C lvalue holding the Type value x"""
        if x.ptr is not None:
            return f"(*{x.ptr})"
        return x.code

    def udt_addr_value(self, x):
        """as udt_value, also for a Type a function gives (kept in a temporary first)"""
        if x.ptr is not None or not x.code or not re.search(r'\w\(', x.code):
            return self.udt_value(x)
        t = self.tmp(x.t)
        self.pre.append(f"{t} = {x.code};")
        self.free_after(t, x.t, self.cleanup)
        return t

    # ---------------------------------------------------------------- assignment
    def store_code(self, target, value, node):
        """C statement storing value into the variable expression target"""
        t = target.t
        if t == 'String' and target.fix:
            return f"vb_sset_fix({target.ptr}, {self.conv(value, 'String', node)}, {target.fix});"
        if t == 'String':
            return f"vb_sset({target.ptr}, {self.conv(value, 'String', node)});"
        if t == 'Variant':
            return f"vb_vset({target.ptr}, {self.conv(value, 'Variant', node)});"
        if is_obj(t):
            return f"vb_oset({target.ptr}, {self.conv(value, t, node)});"
        if is_udt(t):
            if value.t == 'Variant' and self.c.rec_ok(t):     # oItem = cItems(1): the Type in the Variant
                return f"vb_v2rec({self.conv(value, 'Variant', node)}, &UD_{t[2:]}, {target.ptr});"
            if value.t != t:
                self.err("type mismatch", node)
            # (a Function that failed - pi = dpp.GetPeerInfo(id) of an id not there - leaves the Type as it was: VB6
            # with On Error Resume Next, rd43)
            return f"{{ if (!vb_errpend) U_{t[2:]}_copy({target.ptr}, &{self.udt_value(value)}); }}"
        return f"*{target.ptr} = {self.conv(value, t, node)};"

    def lvalue(self, e):
        if e.kind == 'name':
            s = self.lookup(e.name, e)
            if s is not None and s.kind == 'formdefault':
                return self.var_ref(s)
            if s is None:
                s = self.implicit_var(e.name, e.suffix, e)
            if s.kind == 'const':
                self.err(f"assignment to constant not permitted: {e.name}", e)
            if s.kind == 'proc':
                self.err(f"function call on left-hand side of assignment: {e.name}", e)
            if s.kind == 'enum':
                self.err(f"expected variable or procedure, not enum type: {e.name}", e)
            if s.kind != 'var':
                self.err(f"invalid assignment target: {e.name}", e)
            if s.array:
                self.err(f"can't assign to array: {e.name}", e)
            self.check_suffix(s, e)
            return self.var_ref(s)
        if e.kind == 'apply' and e.base.kind == 'name':
            s = self.lookup(e.base.name, e.base)
            if s is not None and s.kind == 'var' and s.array:
                return self.array_elem(s, e.args, e)
        if e.kind == 'apply' and e.base.kind == 'member':
            return None
        if e.kind == 'member':
            return None
        self.err("invalid assignment target", e)

    # ---------------------------------------------------------------- statements
    def block(self, stmts):
        for st in stmts:
            self.statement(st)

    def statement(self, st):
        k = st.kind
        if k == 'label':
            idx = self.labels[st.name.lower()]
            self.emit(f"L{idx}:;")
            if st.name.isdigit():
                self.emit(f"vb_line = {st.name};")
            return
        if k == 'nop':
            return
        self.nstmt += 1
        n = self.nstmt
        self.pre, self.post = [], []
        pre, post = self.pre, self.post         # this statement's own (the statements of a block have theirs)
        self.emit(f"S{n}:;")
        self.emit(f"vb_cur = {n};")
        if self.c.debug and getattr(st, 'line', 0):
            self.emit(f"VB_DBG({st.line});")
            self.dbg_lines.append((st.line, n))
        save = self.lines
        self.lines = []
        m = getattr(self, 's_' + k, None)
        if m is None:
            self.err(f"unsupported statement ({k})", st)
        tk = (self.tk_line, self.tk_n)
        self.tk_line, self.tk_n = getattr(st, 'line', 0) or tk[0], 0
        m(st)
        self.tk_line, self.tk_n = tk
        body = self.lines
        self.lines = save
        # temporaries prepared for the calls of this statement come first
        for p in pre:
            self.emit(p)
        self.lines.extend(body)
        for p in post:
            self.emit(p)
        if k not in ('if', 'for', 'do', 'select', 'with', 'foreach'):
            self.emit("vb_release(vb_m0);")
            self.emit("if (vb_errpend) goto vb_eh;")
        self.emit(f"R{n}:;")

    def check(self):
        """release temporaries and jump to the handler after an expression evaluated inside a block statement"""
        for p in self.post:
            self.emit(p)
        del self.post[:]
        self.emit("vb_release(vb_m0);")
        self.emit("if (vb_errpend) goto vb_eh;")

    def flush_pre(self):
        for p in self.pre:
            self.emit(p)
        del self.pre[:]

    def sub_target(self, b):
        """b is a Sub (or Debug.Assert / Debug.Print), so b (x) = y is a call, not an assignment"""
        if b.kind == 'member' and b.base.kind == 'name' and b.base.name.lower() == 'debug' \
                and b.name.lower() in ('assert', 'print') and self.lookup(b.base.name, b.base) is None:
            return True
        if b.kind == 'name':
            s = self.lookup(b.name, b)
            return s is not None and s.kind == 'proc' and getattr(s, 'pkind', '') == 'sub'
        return False

    def s_assign(self, st):
        tg = self.unqual(st.target)              # Module1.Count = 0
        st.target = tg
        if tg.kind == 'name' and not st.set and tg.name.lower() in ('date', 'time') and self.lookup(tg.name, tg) is None:
            # Date = d / Time = t: VB6 sets the clock of the system; here the value is only checked (13)
            self.emit(f"(void)({self.conv(self.expr(st.value), 'Date', st)});")
            return
        if tg.kind == 'apply' and len(tg.args or []) == 1 and tg.args[0] is not None and tg.args[0].kind != 'named' \
                and self.sub_target(tg.base):
            # Debug.Assert (n Mod 4) = 0: a call with a comparison; MySub (a) = b is VB6's compile error
            # "Expected Function or variable" (compile-6.8 c5)
            if tg.base.kind == 'name':
                self.err("expected Function or variable", tg)
            arg = N('bin', st.line, op='=', l=N('paren', st.line, e=tg.args[0]), r=st.value)
            return self.s_call(N('call', st.line, target=tg.base, args=[arg], paren=False))
        if tg.kind == 'apply' and not tg.args and tg.base.kind in ('name', 'member'):
            tg = st.target = tg.base            # parts() = Split(s, ":"): the whole array
        kind = 'VBM_SET' if st.set else 'VBM_LET'
        # property of this module / class used by name: Name = v
        if tg.kind in ('name', 'apply') and (tg.base if tg.kind == 'apply' else tg).kind == 'name':
            nm = tg.base if tg.kind == 'apply' else tg
            sy = self.lookup(nm.name, nm)
            if sy is not None and sy.kind == 'prop':
                p = sy.let if not st.set else sy.set
                args = list(tg.args) if tg.kind == 'apply' else []
                if p is None and not st.set and sy.get is not None and (
                        is_obj(sy.get.rt or '') or sy.get.rt in ('Object', 'Variant')):
                    # Font = Parent.Font.Name with Get / Set only: the default member of what Get gives
                    got = self.call_proc(sy.get, args, st)
                    r = self.late(got, '', [], st, 'VBM_LET', self.expr(st.value))
                    self.emit(f"(void)({r.code});")
                    return
                if p is None and st.set and sy.get is not None and (
                        is_obj(sy.get.rt or '') or sy.get.rt in ('Object', 'Variant')):
                    # Set NextSibling = cNod in another Property Get (vbAccelerator's cCTreeViewNode.PreviousSibling):
                    # VB6 calls the Get and sets the default member of what it gives - 438 without one (DEV-SETF)
                    got = self.call_proc(sy.get, args, st)
                    snap = self.snapshot()
                    try:
                        r = self.default_member(got, [], st, kind='VBM_SET', value=self.expr(st.value))
                    except VBError:
                        self.rollback(snap)
                        r = None
                    if r is None:
                        self.emit(f"(void)({self.conv(got, 'Object', st)}); vb_raise(438);")
                    else:
                        self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
                    return
                if p is None:
                    self.err(f"invalid use of property: {sy.name} has no Property {'Set' if st.set else 'Let'}", st)
                r = self.call_proc(p, args + [_PropVal(self.expr(st.value))], st, as_stmt=True)
                self.emit(r.code + ';')
                return
            if sy is not None and sy.kind == 'proc' and getattr(sy, 'tlb_let', None):
                # MemLong(a) = v: the [propput] of a type library's module (a hidden Declare Sub, value last)
                ls = self.lookup(sy.tlb_let, nm)
                if ls is not None:
                    r = self.call_dll(ls, (list(tg.args) if tg.kind == 'apply' else []) + [st.value], st)
                    self.emit(r.code + ';' if r.t == 'void' else f"(void)({r.code});")
                    return
            if sy is not None and sy.kind == 'me' and tg.kind == 'apply' and not st.set and \
                    self.c.classes[self.cls].is_form:
                # Me!txtOut = s, Me("Text1") = s: the default property of that control of the form
                ctl = self.late(E('vb_self', 'Object'), 'controls', list(tg.args), st, 'VBM_GET')
                r = self.late(ctl, '', [], st, 'VBM_LET', self.expr(st.value))
                self.emit(f"(void)({r.code});")
                return
            if sy is not None and sy.kind == 'me':
                self.err("invalid use of Me keyword", st)
            if sy is not None and sy.kind == 'ctl' and not st.set:   # Text1 = "x": the default property
                r = self.default_member(self.var_ref(sy), list(tg.args) if tg.kind == 'apply' else [], st,
                                        kind='VBM_LET', value=self.expr(st.value))
                self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
                return
            if sy is None and tg.kind == 'name' and nm.name.lower() == 'printer' and st.set:
                # Set Printer = Printers(i): the Printer prints on that printer (runtime printer.inc)
                self.emit(f"vbf_set_printer({self.conv(self.expr(st.value), 'Object', st)});")
                return
            if sy is None and tg.kind == 'name' and nm.name.lower() == 'err' and not st.set:   # Err = 0: Err.Number
                B.lookup_member_set('err', 'number')(self, st, self.expr(st.value))
                return
            if sy is None and tg.kind == 'name' and self.form_builtin(nm.name):
                r = self.late(E('vb_self', 'O:' + self.cls), nm.name.lower(), [], st, kind, self.expr(st.value))
                self.emit(f"(void)({r.code});")
                return
        if tg.kind == 'member' or (tg.kind == 'apply' and tg.base.kind == 'member'):
            m = tg if tg.kind == 'member' else tg.base
            args = None if tg.kind == 'member' else tg.args
            if m.base.kind == 'name' and self.lookup(m.base.name, m.base) is None and not st.set:
                h = B.lookup_member_set(m.base.name.lower(), m.name.lower())
                if h:
                    h(self, st, self.expr(st.value))
                    return
            value = self.expr(st.value)
            r = self.member(m, args, st, kind=kind, value=value)
            if r.code is None and r.arr is not None and not args:   # t.Data = Split(s, ","): an array in a Type
                self.assign_array(r.arr, r.t[2:] if is_arr(r.t) else r.t, value, st)
                return
            if r.code is None:
                self.err("can't assign to array", st)
            if r.t == 'void' or (r.t == 'Variant' and r.ptr is None and (r.code.startswith(('vb_late', 'vb_late_o', 'vbf_uc_member', 'CCF_')) or getattr(r, 'late_call', False))):
                self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
                return
            if r.ptr is None:
                self.err("invalid assignment target", st)
            self.assign_to(r, value, st)
            return
        if (st.set and st.value.kind != 'nothing' and tg.kind == 'apply' and tg.base.kind == 'name' and self.cls
                and tg.base.name.lower() in getattr(self.c.classes.get(self.cls), 'controls', {})
                and self.lookup(tg.base.name, tg.base) is not None and self.lookup(tg.base.name, tg.base).kind == 'ctl'):
            # Set Image1(i) = pic: the default property of the element (Picture)
            self.s_assign(N('assign', st.line, target=N('member', st.line, base=tg, name='Picture', suffix=None),
                            value=st.value, set=True))
            return
        if (st.set and st.value.kind != 'nothing' and tg.kind == 'name' and self.cls
                and tg.name.lower() in getattr(self.c.classes.get(self.cls), 'controls', {})
                and str(self.c.classes[self.cls].ctl_cls.get(tg.name.lower(), '')).lower() in (
                    'vb.image', 'vb.picturebox')
                and self.lookup(tg.name, tg) is not None and self.lookup(tg.name, tg).kind == 'ctl'):
            # Set Picture1 = LoadPicture(f): the default property of the control (Picture)
            self.s_assign(N('assign', st.line, target=N('member', st.line, base=tg, name='Picture', suffix=None),
                            value=st.value, set=True))
            return
        if (st.set and st.value.kind == 'nothing' and tg.kind in ('apply', 'name') and self.cls
                and (tg.base.name if tg.kind == 'apply' and tg.base.kind == 'name' else getattr(tg, 'name', '')).lower()
                in getattr(self.c.classes.get(self.cls), 'controls', {})):
            return                               # Set Image1(i) = Nothing: VB6 accepts it and nothing happens
        if tg.kind in ('apply', 'name') and (tg.base if tg.kind == 'apply' else tg).kind == 'name':
            nm = tg.base if tg.kind == 'apply' else tg
            if self.lookup(nm.name, nm) is None:
                g = self.comp_global(nm.name)    # ShowHeaderIcon(h) = True: a property of a GlobalMultiUse class
                if g is not None:
                    r = self.late(g, nm.name.lower(), list(tg.args) if tg.kind == 'apply' else [], st, kind,
                                  self.expr(st.value))
                    self.emit(f"(void)({r.code});")
                    return
        if tg.kind == 'apply' and tg.base.kind == 'name':
            sy = self.lookup(tg.base.name, tg.base)
            if sy is not None and sy.kind in ('var', 'me') and not sy.array and (is_obj(sy.t) or sy.t == 'Variant'):
                value = self.expr(st.value)
                r = self.default_member(self.var_ref(sy), tg.args, st, kind=kind, value=value)
                self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
                return
        if tg.kind == 'apply' and tg.base.kind in ('apply', 'withref'):   # arr(i)("key") = v, !Field = v in With
            obj = self.expr(tg.base)
            if is_obj(obj.t) or obj.t == 'Variant':
                r = self.default_member(obj, tg.args, st, kind=kind, value=self.expr(st.value))
                self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
                return
        if tg.kind == 'name' and not st.set:
            sy = self.lookup(tg.name, tg)
            if sy is not None and sy.kind == 'var' and sy.array:
                self.assign_array(self.arr_ref(sy), sy.t, self.expr(st.value), st,
                                  fixed=bool(getattr(sy, 'fixed_dims', None)) or self.is_fixed_local(sy))
                return
        if tg.kind == 'apply' and tg.base.kind == 'name' and tg.args and self.assign_elem(tg, st):
            return
        if tg.kind == 'name':
            sy = self._lookup_quiet(tg)
            if sy is not None and sy.kind == 'proc' and not getattr(sy, 'dll', None) and \
                    (is_obj(getattr(sy, 'rt', None) or '') or getattr(sy, 'rt', None) in ('Object', 'Variant')):
                # Set AddChildNode = nodRet in another Function (vbAccelerator's cCTreeViewNode.InsertNodeBefore): VB6
                # calls that Function (its Optional arguments as they default) and assigns to the default member of
                # what it gives - error 438 for an object without one (VB6 oracle DEV-SETF)
                got = self.call_proc(sy, [], st)
                snap = self.snapshot()
                try:
                    r = self.default_member(got, [], st, kind=kind, value=self.expr(st.value))
                except VBError:                 # (a class without a default member: 438 when it runs)
                    self.rollback(snap)
                    r = None
                if r is None:
                    self.emit(f"(void)({self.conv(got, 'Object', st)}); vb_raise(438);")
                else:
                    self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
                return
        target = self.lvalue(tg)
        if target is None:
            self.err(f"invalid assignment target ({self.describe(tg)})", st)
        value = self.expr(st.value)
        if st.set and tg.kind == 'name' and st.value.kind != 'nothing':
            sy = self._lookup_quiet(tg)
            ct = getattr(sy, 'com_t', None) if sy is not None and sy.kind == 'var' and not sy.array else None
            iface = self.c.com_static_iface(ct) if ct else None
            if iface is not None:               # Set x = obj, x As Lib.IFace: VB6 asks the object (error 13 without it)
                value = E(f'vb_com_as({self.conv(value, "Object", st)}, "{iface["iid"]}")', 'Object')
        self.assign_to(target, value, st)

    def assign_elem(self, tg, st):
        """a(i) = v with calls in i: P-code (and native code without the array bounds checks) evaluates v, then
        i; native code the indices of the arrays read in v, then i, then v"""
        sy = self._lookup_quiet(tg.base)
        if sy is None or sy.kind != 'var' or not sy.array:
            return False
        if all(self.ev_count(a) == 0 for a in tg.args if a is not None):
            # (Phase 65 part 3) native code with a late-bound call in v: the indices first (a2(i) = o.RefT(i) stores
            # into a2(1) - oracle VB-TESTS/DEV-65C o1n "lhs"; P-code: a2(2))
            idx = [a for a in tg.args if a is not None and not self.pure_const(a)]
            if not (self.native and idx and self.has_late_call(st.value)):
                return False
            snap, keys = self.snapshot(), []
            try:
                if self.hoist_events(idx, range(len(idx)), keys):
                    target = self.lvalue(tg)
                    value = self.expr(st.value)
                    if target is not None:
                        self.assign_to(target, value, st)
                        return True
                self.rollback(snap)
                return False
            except BaseException:
                self.rollback(snap)
                raise
            finally:
                for k in keys:
                    self.sched.pop(k, None)
        mode, nobounds = self.c.order[0], self.c.order[2]
        snap, keys = self.snapshot(), []
        try:
            if mode == 'pcode' or nobounds:
                ok = self.stmt_hoist(st.value, keys)
            else:
                ok = all(self.stmt_hoist(None, keys, args=list(r.args)) for r in self.array_reads(st.value, []))
            ok = ok and self.stmt_hoist(None, keys, args=list(tg.args))
            if ok:
                target = self.lvalue(tg)
                value = self.expr(st.value)
                if target is not None and all(self.sched[k][2] for k in keys):
                    self.assign_to(target, value, st)
                    return True
            self.rollback(snap)
            return False
        except BaseException:
            self.rollback(snap)
            raise
        finally:
            for k in keys:
                self.sched.pop(k, None)

    def is_fixed_local(self, sy):
        return getattr(sy, 'fixed_local', False)

    def assign_array(self, ref, et, value, st, fixed=False):
        """array = array / Variant / function result"""
        if fixed:
            self.err("can't assign to array", st)
        vt = value.t[2:] if is_arr(value.t) else value.t
        if is_arr(value.t) and vt != et and 'Variant' in (vt, et):
            # a() As Variant = Split(...): VB6 makes the program, the assignment is error 13 when it runs
            # (compile-6.8 c13)
            if value.code is not None:
                self.emit(f"(void)({value.code});")
            self.emit("vb_raise(13);")
            return
        if value.arr is not None and value.code is None:
            if vt != et:
                self.err("type mismatch: arrays of different types", st)
            self.emit(f"vb_acopy({ref}, {value.arr});")
        elif value.t == 'Variant':
            self.emit(f"vb_v2arr({value.code}, {ref}, {vt_of(et)});")
        elif value.t == 'String' and et == 'Byte':      # b = "text" / StrConv(s, vbFromUnicode)
            self.emit(f"vb_s2barr({value.code}, {ref});")
        else:
            self.err("type mismatch: an array is needed", st)

    def assign_to(self, target, value, st):
        if is_arr(target.t):                    # Function F() As T(): F = array
            self.assign_array(target.ptr, target.t[2:], value, st)
            return
        if value.t == 'void':
            self.err("expected function or variable", st)
        if st.set:
            if not (is_obj(target.t) or target.t == 'Variant'):
                self.err("Set needs an object variable (or a Variant)", st)
            if value.code == 'vb_err_number()':  # Set LastError = Err (As VBA.ErrObject, wqweto's cAsyncSocket)
                value = E('vb_err_obj()', 'Object')
            if not (is_obj(value.t) or value.t == 'Variant'):
                self.err("type mismatch: Set needs an object", st)
            if value.code == 'vb_global_obj()':
                # Set g = VB.Global: VB6 raises 13 (t_ph68: VB.Global is no Automation object; TypeName "Unknown")
                self.emit("vb_raise(13);")
                return
            # an error in the value (On Error Resume Next): the variable keeps its object (VB6 oracle d_ado2)
            if target.t == 'Variant':
                self.emit(f"{{ vbobj lb_so = {self.conv(value, 'Object', st)}; if (!vb_errpend) vb_vset({target.ptr}, vb_v_obj(lb_so)); }}")
            elif target.wev:
                self.emit(f"{{ vbobj lb_so = {self.conv(value, target.t, st)}; if (!vb_errpend) vb_wev_set({target.wev[1]}, {target.ptr}, lb_so, {target.wev[0]}); }}")
            else:
                self.emit(f"{{ vbobj lb_so = {self.conv(value, target.t, st)}; if (!vb_errpend) vb_oset({target.ptr}, lb_so); }}")
            return
        if is_obj(target.t):
            if getattr(st, 'value', None) is not None and getattr(st.value, 'kind', '') == 'nothing':
                self.err("invalid use of object: use Set to assign an object", st)
            # a default member that needs an argument (Item of a Collection): VB6's compile error
            # "Argument not optional" (compile-6.8 c1: F = New Collection in Function F() As Collection)
            if self.default_needs_args(target.t):
                self.err("argument not optional", st)
            # obj = value (Let) on an object variable: its default property, at run time (VB6: error 91 if
            # Nothing, 438 if the class has none)
            self.emit(f'(void)vb_late_o({target.code}, "", VBM_LET, 1, (vbvar[]){{ {self.conv(value, "Variant", st)} }});')
            return
        if target.t == 'Variant':               # v = Label1 (Let): the value of the default property, not the object
            if value.ptr is None and (is_obj(value.t) or (value.t == 'Variant' and value.const is None)) and \
                    not getattr(value, 'prop', False) and value.code and '(' in value.code:
                # the object a call gave (v = GetObj(), v = col(1)): VB6 puts it in v, then takes its default value
                # - when that fails (438, 91, an error of the default property) v is Empty; an error of the call
                # itself leaves v as it was (oracle DEV-24/ve). An object variable: v keeps what it had.
                if is_obj(value.t):
                    o, get = self.conv(value, "Object", st), 'vb_late_o(lb_lo, "", VBM_GET, 0, 0)'
                    ot = 'vbobj'
                else:
                    o, get, ot = value.code, 'vb_v_letval(lb_lo)', 'vbvar'
                self.emit(f"{{ {ot} lb_lo = {o}; if (!vb_errpend) {{ vbvar lb_sv = {get}; "
                          f"if (!vb_errpend) {self.store_code(target, E('lb_sv', 'Variant'), st)} "
                          f"else {self.store_code(target, E('vb_v_empty()', 'Variant'), st)} }} }}")
                return
            if is_obj(value.t):
                value = E(f'vb_late_o({self.conv(value, "Object", st)}, "", VBM_GET, 0, 0)', 'Variant')
            elif value.t == 'Variant' and value.const is None:
                value = E(f"vb_v_letval({value.code})", 'Variant')
        if target.t in ('String', 'Variant'):
            # an error in the value: the variable keeps what it had (VB6)
            ct = 'vbs' if target.t == 'String' else 'vbvar'
            v = self.conv(value, target.t, st)
            self.emit(f"{{ {ct} lb_sv = {v}; if (!vb_errpend) {self.store_code(target, E('lb_sv', target.t), st)} }}")
        elif is_udt(target.t):
            self.emit(self.store_code(target, value, st))
        else:
            value = self.byte_quirk(target, value)
            tmp = self.tmp(target.t)
            self.emit(f"{tmp} = {self.conv(value, target.t, st)};")
            # a floating-point error: VB6 stores the result (Inf, NaN), then raises the error
            guard = "!vb_errpend || vb_fpstore" if target.t in ('Single', 'Double') else "!vb_errpend"
            self.emit(f"if ({guard}) *{target.ptr} = {tmp};")

    def byte_quirk(self, target, value):
        """Byte + Byte stored in an Integer / Long: native Fast code, in a procedure without On Error, makes it
        without the overflow check (VB6: 255 + 255 -> 254)"""
        if not (self.c.order[0] == 'fast' and not self.handler and target.t in ('Integer', 'Long')
                and value.t == 'Byte' and value.code):
            return value
        for f in ('vb_add_b(', 'vb_sub_b(', 'vb_mul_b('):
            c = value.code
            if c.startswith(f):
                depth = 0
                for i, ch in enumerate(c):
                    depth += ch == '('
                    depth -= ch == ')'
                    if depth == 0 and ch == ')':
                        break
                if i == len(c) - 1:
                    return E(f[:-1] + 'w(' + c[len(f):], 'Byte')
        return value

    def s_call(self, st):
        tgt = self.unqual(st.target)
        if tgt is not st.target:
            st = N(st.kind, st.line, **{**{k: v for k, v in st.__dict__.items() if k not in ('kind', 'line')}, 'target': tgt})
        if st.args:
            st = N(st.kind, st.line, **{**{k: v for k, v in st.__dict__.items() if k not in ('kind', 'line')},
                                        'args': self.order_args(st.args)})
        if tgt.kind == 'name':
            s = self.lookup(tgt.name, tgt)
            if getattr(st, 'namestmt', False) and (s is None or s.kind != 'proc'):
                s = None                            # the Name statement, with a variable called name (VB6: d_lock27)
            if s is not None and s.kind == 'proc':
                r = self.call_proc(s, st.args, st, as_stmt=True)
                if r.code is not None:               # (a Function returning an array: its call is done already)
                    self.emit(r.code + ';')
                return
            if s is None:
                b = B.lookup_stmt(tgt.name)
                if b:
                    b(self, st, st.args)
                    return
                if tgt.name.lower() == 'randomize' and len(st.args or []) <= 1:   # Call VBA.Randomize(Timer)
                    self.s_randomize(N('randomize', st.line, seed=st.args[0] if st.args else None))
                    return
                fm = self.form_builtin(tgt.name, tgt)
                if fm:
                    r = self.late(E('vb_self', 'O:' + self.cls), fm, st.args, st, 'VBM_METHOD')
                    self.emit(f"(void)({r.code});")
                    return
                if tgt.name.lower() == 'propertychanged' and self.cls and len(st.args or []) == 1:
                    ci0 = self.c.classes.get(self.cls)
                    if ci0 is not None and not ci0.is_form and not (ci0.persistable or ci0.databinding):
                        self.err("Sub or Function not defined", tgt)   # (VB6: a class neither Persistable nor bound)
                    # a class bound by a BindingCollection: the binding learns that the property changed
                    a = self.conv(self.expr(st.args[0] if st.args[0].kind != 'named' else st.args[0].e), 'String', st)
                    self.emit(f"vb_prop_changed(vb_self, {a});")
                    return
                b = B.lookup(tgt.name, tgt.suffix)
                if b:
                    r = b(self, tgt, st.args)
                    self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
                    return
                g = self.comp_global(tgt.name)
                if g is not None:
                    r = self.late(g, tgt.name.lower(), st.args, st, 'VBM_METHOD')
                    self.emit(f"(void)({r.code});")
                    return
                self.err(f"Sub or Function not defined: {tgt.name}", st)
            if s.kind == 'prop' and s.get is not None:
                r = self.prop_get(s, st.args, st)
                self.emit(f"(void)({r.code});")
                return
            if s.kind == 'var' and s.storage == 'ret' and self.sym is not None and self.sym.kind == 'proc':
                # QuickSort a, lo, hi / Call Walk(x) inside Function QuickSort: a recursive call, as in VB6
                r = self.call_proc(self.sym, st.args, st, as_stmt=True)
                if r.code is not None:
                    self.emit(r.code + ';')
                return
            if s.kind == 'var' and (is_obj(s.t) or s.t == 'Variant') and not getattr(s, 'array', False):
                # Call oFunc(a, b): the default member of the object, as VB6 (wqweto's VbYoga mdYogaGlobals)
                r = self.expr(N('apply', st.line, base=tgt, args=st.args or []))
                self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
                return
            self.err(f"Expected Sub, Function, or Property: {tgt.name}", st)
        if tgt.kind == 'member':
            if tgt.base.kind == 'name' and self.lookup(tgt.base.name, tgt.base) is None:
                h = B.lookup_method(tgt.base.name.lower(), tgt.name.lower())
                if h:
                    h(self, st, st.args)
                    return
            r = self.member(tgt, st.args, st, kind='VBM_METHOD')
            if r.code is None and r.arr is not None:     # a method returning an array: called already
                return
            if r.code is None:
                self.err("Expected Sub, Function, or Property", st)
            self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
            return
        if tgt.kind == 'apply':
            r = self.expr(N('apply', st.line, base=tgt, args=st.args)) if st.args else self.expr(tgt)
            self.emit(f"(void)({r.code});" if r.t != 'void' else r.code + ';')
            return
        self.err(f"Expected Sub, Function, or Property ({self.describe(tgt)})", st)

    def s_dim(self, st):
        static = st.scope == 'static' or self.sym.node.static
        for v in st.vars:
            t = self.c.type_of_decl(self.mk, v.name, v.suffix, v.type, v)
            fixlen = self.c.fixlen_of(self.mk, v.type, v, self.locals)
            if v.dims is None:
                sym = self.new_local(v.name, t, v, static=static)
                sym.ext = self.c.ext_of(t, v.type)
                sym.com_t = self.c.com_t_of(t, v.type)
                sym.decl_tname = (getattr(v.type, 'name', '') or '') if v.type is not None else ''
                sym.std_t = std_t_of(t, v.type)
                if v.type is not None and v.type.new:
                    sym.autonew = self.c.autonew_of(t, v.type)
                if fixlen:
                    sym.fixlen = fixlen
                    if static:
                        self.c.protos.append(f"static int {sym.cname}_set;")
                        self.c.static_cnames.append(f"{sym.cname}_set")
                        self.prologue.append(f"if (!{sym.cname}_set) {{ {sym.cname}_set = 1; vb_sfix_init(&{sym.cname}, {fixlen}); }}")
                    else:
                        self.prologue.append(f"vb_sfix_init(&{sym.cname}, {fixlen});")
                continue
            sym = self.new_local(v.name, t, v, array=True, ndims=len(v.dims) if v.dims else None, static=static)
            sym.fixlen = fixlen
            sym.com_t = self.c.com_t_of(t, v.type)       # (Dim s(9) As DirectDrawSurface7: s(i).Blt early bound)
            sym.decl_tname = (getattr(v.type, 'name', '') or '') if v.type is not None else ''
            if v.type is not None and v.type.new:
                sym.autonew = self.c.autonew_of(t, v.type)   # Dim a(3) As New C: each element is made when it is used
            sym.fixed_local = bool(v.dims)
            if v.dims:
                bounds = [self.c.dim_bounds(d, self.mk, v, self.locals) for d in v.dims]
                code = ' '.join(self.c.adim_code(f"&{sym.cname}", t, bounds, fixed=True, fixlen=fixlen))
                if static:
                    self.prologue.append(f"if (!{sym.cname}.data) {{ {code} }}")
                else:
                    self.prologue.append(code)

    def s_const(self, st):
        for c in st.items:
            v, t = self.c.eval_const(c.value, self.mk, self.locals)
            tt = self.c.type_of_decl(self.mk, c.name, c.suffix, c.type, c) if (c.type or c.suffix) else t
            self.locals[c.name.lower()] = Sym('const', c.name, value=self.c.coerce_const(v, t, tt, c), t=tt)

    def s_redim(self, st):
        base = self.ast.options.get('base', 0)
        for it in st.items:
            if it.target is not None:
                tg = self.unqual(it.target)      # ReDim Preserve Module1.arr(n)
                if tg.kind == 'name':
                    s = self.lookup(tg.name, tg)
                    if s is not None and s.kind == 'var' and s.array:
                        ref = self.arr_ref(s)
                        t = s.t
                        bounds = []
                        for lb, ub in it.dims:
                            lo = self.conv(self.expr(lb), 'Long', lb) if lb is not None else str(base)
                            bounds += [lo, self.conv(self.expr(ub), 'Long', ub)]
                        if is_udt(t):
                            self.emit(f"({ref})->udt = &UD_{t[2:]};")
                        self.emit(f"vb_aredim({ref}, sizeof({ctype(t)}), {akind(t)}, {1 if st.preserve else 0}, "
                                  f"{len(it.dims)}, {', '.join(bounds)});")
                        continue
                if tg.kind == 'member':          # ReDim t.Items(n): a Variant field becomes an array
                    x = self.member(tg, None, tg)
                    if x.code is not None and x.t == 'Variant' and x.ptr is not None and x.arr is None:
                        self.redim_variant(None, it, st.preserve, v=x)
                        continue
                ref, t, _ = self.array_target(it.target, it)
                fixlen = self.target_fixlen
                bounds = []
                for lb, ub in it.dims:
                    lo = self.conv(self.expr(lb), 'Long', lb) if lb is not None else str(base)
                    bounds += [lo, self.conv(self.expr(ub), 'Long', ub)]
                if is_udt(t):
                    self.emit(f"({ref})->udt = &UD_{t[2:]};")
                self.emit(f"vb_aredim({ref}, sizeof({ctype(t)}), {akind(t)}, {1 if st.preserve else 0}, "
                          f"{len(it.dims)}, {', '.join(bounds)});")
                if fixlen:                       # ReDim g.Member(n): Member() As String * 20 in a Type
                    self.emit(f"vb_afix_init({ref}, {fixlen});")
                continue
            s = self.lookup(it.name, it)
            if s is None:
                t = self.c.type_of_decl(self.mk, it.name, it.suffix, it.type, it)
                s = self.new_local(it.name, t, it, array=True, ndims=len(it.dims))
            elif s.kind == 'var' and not s.array and s.t == 'Variant':
                self.redim_variant(s, it, st.preserve)   # Dim v: ReDim v(10) makes it an array
                continue
            elif s.kind == 'var' and s.storage == 'ret' and is_arr(s.t):
                # ReDim F(n) in Function F() As Byte(): its result (VB6 oracle DEV-15/redimf; wqweto,
                # ReDim LoadIcoFile(LOF(f)))
                et = s.t[2:]
                bounds = []
                for lb, ub in it.dims:
                    lo = self.conv(self.expr(lb), 'Long', lb) if lb is not None else str(base)
                    bounds += [lo, self.conv(self.expr(ub), 'Long', ub)]
                if is_udt(et):
                    self.emit(f"(&{s.cname})->udt = &UD_{et[2:]};")
                self.emit(f"vb_aredim(&{s.cname}, sizeof({ctype(et)}), {akind(et)}, {1 if st.preserve else 0}, "
                          f"{len(it.dims)}, {', '.join(bounds)});")
                continue
            elif s.kind != 'var' or not s.array:
                self.err(f"expected array: {it.name}", it)
            elif s.fixed_dims if hasattr(s, 'fixed_dims') else False:
                self.err(f"array already dimensioned: {it.name}", it)
            if it.type is not None and self.c.type_of_decl(self.mk, it.name, it.suffix, it.type, it) != s.t:
                self.err(f"can't change data types of array elements: {it.name}", it)
            if s.ndims is not None and len(it.dims) != s.ndims and st.preserve:
                pass
            bounds = []
            for lb, ub in it.dims:
                lo = self.conv(self.expr(lb), 'Long', lb) if lb is not None else str(base)
                hi = self.conv(self.expr(ub), 'Long', ub)
                bounds += [lo, hi]
            ref = self.arr_ref(s)
            if is_udt(s.t):
                self.emit(f"({ref})->udt = &UD_{s.t[2:]};")
            self.emit(f"vb_aredim({ref}, sizeof({ctype(s.t)}), {akind(s.t)}, "
                      f"{1 if st.preserve else 0}, {len(it.dims)}, {', '.join(bounds)});")
            if getattr(s, 'fixlen', None):
                self.emit(f"vb_afix_init({ref}, {s.fixlen});")

    def redim_variant(self, s, it, preserve, v=None):
        base = self.ast.options.get('base', 0)
        et = self.c.type_of_decl(self.mk, it.name or 'v', it.suffix, it.type, it) if it.type is not None else 'Variant'
        if is_udt(et) or is_obj(et) and et != 'Object':
            et = 'Variant'
        self.ntmp += 1
        a = f"t{self.ntmp}"
        self.decls.append(f"vbarr {a} = {{0}};")
        v = v or self.var_ref(s)
        bounds = []
        for lb, ub in it.dims:
            lo = self.conv(self.expr(lb), 'Long', lb) if lb is not None else str(base)
            bounds += [lo, self.conv(self.expr(ub), 'Long', ub)]
        keep = preserve and it.type is None     # ReDim Preserve v(..) of a Variant that holds a Single(): a Single() still
        if keep:                                # (VB6 oracle DEV-48/varswap: Push's ReDim Preserve Stack(1 To n))
            self.emit(f"if (vb_isarray(*{v.ptr}) && ({v.ptr})->u.a && (({v.ptr})->vt & 0xFFF) != VT_VARIANT) "
                      f"vb_aredim(({v.ptr})->u.a, ({v.ptr})->u.a->esz, ({v.ptr})->u.a->kind, 1, {len(it.dims)}, "
                      f"{', '.join(bounds)}); else {{")
        if preserve:
            self.emit(f"if (vb_isarray(*{v.ptr})) vb_v2arr(*{v.ptr}, &{a}, {vt_of(et)});")
        self.emit(f"vb_aredim(&{a}, sizeof({ctype(et)}), {akind(et)}, {1 if preserve else 0}, "
                  f"{len(it.dims)}, {', '.join(bounds)});")
        self.emit(f"vb_vset({v.ptr}, vb_v_arr(&{a}, {vt_of(et)}));")
        self.emit(f"vb_afree(&{a});")
        if keep:
            self.emit("}")

    def s_erase(self, st):
        for nm in st.names:
            nm = self.unqual(nm)                 # Erase Module1.arr
            if nm.kind == 'name':
                sy = self.lookup(nm.name, nm)
                if sy is not None and sy.kind == 'var' and not sy.array and sy.t == 'Variant':
                    x = self.var_ref(sy)                 # Erase v: a Variant holding an array is emptied
                    self.emit(f"vb_v_erase({x.ptr});")
                    continue
            elif nm.kind == 'member':
                x = self.member(nm, None, nm)
                if x.code is not None and x.t == 'Variant' and x.ptr is not None:   # Erase b(1).Items: a Variant field
                    self.emit(f"vb_v_erase({x.ptr});")
                    continue
            ref, _, _ = self.array_target(nm, nm)
            self.emit(f"vb_aerase({ref});")
            if self.target_fixlen:              # a fixed array of String * n: n times Chr(0) in each (VB6 l_fixarr)
                self.emit(f"vb_afix_init({ref}, {self.target_fixlen});")

    def gosub_jump(self, label, node):
        key = label.lower()
        if key not in self.labels:
            self.err(f"label not defined: {label}", node)
        if not getattr(self, 'gs_declared', False):
            self.gs_declared = True
            self.ngosub = 0
            self.decls.append("vb_i32 vb_gs[256], vb_gsn = 0;")
        self.ngosub += 1
        return self.ngosub, f"if (vb_gsn >= 256) vb_raise(28); else {{ vb_gs[vb_gsn++] = {self.ngosub}; goto L{self.labels[key]}; }}"

    def s_gosub(self, st):
        k, code = self.gosub_jump(st.label, st)
        self.emit(code)
        self.emit(f"G{k}:;")

    def s_return(self, st):
        if not getattr(self, 'gs_declared', False):
            self.gs_declared = True
            self.ngosub = 0
            self.decls.append("vb_i32 vb_gs[256], vb_gsn = 0;")
        self.uses_return = True
        self.emit("if (vb_gsn <= 0) vb_raise(3); else goto vb_gsret;")

    def s_ongoto(self, st):
        v = self.tmp('Long')
        self.emit(f"{v} = {self.conv(self.expr(st.e), 'Long', st)};")
        self.emit(f"if ({v} < 0 || {v} > 255) vb_raise(5); else switch ({v}) {{")
        k = None
        for i, lab in enumerate(st.labels, 1):
            if st.gosub:
                k, code = self.gosub_jump(lab, st)
                self.ngosub -= 1                    # every case comes back to the same place
                code = code.replace(f"vb_gs[vb_gsn++] = {k};", f"vb_gs[vb_gsn++] = {k};")
                self.emit(f"case {i}: {code} break;")
            else:
                key = lab.lower()
                if key not in self.labels:
                    self.err(f"label not defined: {lab}", st)
                self.emit(f"case {i}: goto L{self.labels[key]};")
        self.emit("}")
        if st.gosub:
            self.ngosub += 1
            self.emit(f"G{self.ngosub}:;")

    def s_raiseevent(self, st):
        ci = self.c.classes.get(self.cls) if self.cls else None
        ev = ci.events.get(st.name.lower()) if ci else None
        if ev is None:
            self.err(f"event not found: {st.name}", st)
        r = self.call_proc(ev.sym, st.args, st, as_stmt=True)
        self.emit(r.code + ';')

    # ---------------------------------------------------------------- With, For Each
    def s_with(self, st):
        uc = (st.e.kind == 'name' and st.e.name.lower() in ('usercontrol', 'userdocument') and self.cls and self.c.classes[self.cls].is_uctl
              and getattr(self.lookup(st.e.name, st.e), 'kind', None) == 'me')
        if uc or (st.e.kind == 'name' and st.e.name.lower() in ('err', 'app', 'debug') and self.lookup(st.e.name, st.e) is None):
            # With Err / With App: .Number ... are Err.Number ...; With UserControl: the built-in members
            name = st.e

            def sub(n):
                if isinstance(n, list):
                    return [sub(x) for x in n]
                if isinstance(n, tuple):
                    return tuple(sub(x) for x in n)
                if not isinstance(n, N):
                    return n
                if n.kind == 'withref':
                    return N('name', n.line, name=name.name, suffix=None)
                d = {k: v for k, v in n.__dict__.items() if k not in ('kind', 'line')}
                if n.kind == 'with':                 # a With inside: its own .names stay
                    d['e'] = sub(d['e'])
                    return N('with', n.line, **d)
                return N(n.kind, n.line, **{k: sub(v) for k, v in d.items()})
            self.block(sub(st.body))
            return
        # the object of With is a statement of its own for Resume Next: VB6 goes on into the block, where the
        # members of an object that is not set give 91 (DEV-9 f_chart92: With c.Title.Backdrop)
        m = self.cond_stmt()
        x = self.expr(st.e)
        self.flush_pre()
        if is_udt(x.t):
            if x.ptr is None:
                w = self.tmp(x.t)
                self.emit(f"{w} = {x.code};")
                tgt = E(w, x.t, ptr=f"&{w}")
            else:
                w = self.tmp(f"{ctype(x.t)} *", init=False)
                self.emit(f"{w} = {x.ptr};")
                tgt = E(f"(*{w})", x.t, ptr=w)
            free = None
        elif is_obj(x.t) or x.t == 'Variant':
            w = self.tmp(x.t)
            self.emit(self.store_code(E(w, x.t, ptr=f"&{w}"), x, st) if x.t == 'Variant'
                      else f"vb_oset(&{w}, {x.code});")
            if x.t == 'Variant':                # VB6: after an error in the object, the block sees Nothing (91, not 424)
                self.emit(f"if (vb_errpend) vb_vset(&{w}, vb_v_obj((vbobj)0));")
            free = udt_free_code(x.t, '&' + w)
            self.cleanup.append(free)
            tgt = E(w, x.t)
        else:
            self.err("With needs an object or a user-defined type", st)
        self.check()
        udt = is_udt(x.t)
        if not udt:                             # (a user-defined type: on after the block, its pointer is not set)
            self.emit(f"R{m}:;")
        # the interface the With names, found while the outer With is still the innermost (With .Direct3DDevice in
        # With IMCanvas1: the DX7 SDK xfile sample)
        try:
            wif = None if udt else self.com_expr_iface(st.e)
        except Exception:                        # noqa: BLE001
            wif = None
        self.withs.append(tgt)
        self.with_nodes = getattr(self, 'with_nodes', []) + [st.e]   # (what the With names: named arguments)
        self.with_ifaces = getattr(self, 'with_ifaces', []) + [wif]
        self.block(st.body)
        self.withs.pop()
        self.with_nodes = self.with_nodes[:-1]
        self.with_ifaces = self.with_ifaces[:-1]
        if free:
            self.emit(free)
        if udt:
            self.emit(f"R{m}:;")

    def s_foreach(self, st):
        var = self.lvalue(st.var)
        if var is None or not (var.t == 'Variant' or is_obj(var.t)):
            self.err("For Each control variable must be a Variant or an object", st)
        n = self.nstmt
        lbl = f"F{n}"
        i = self.tmp('vb_i32')
        coll = self.unqual(st.coll)               # For Each f In VB.Forms
        if coll.kind == 'apply' and not coll.args and coll.base.kind in ('name', 'member'):
            coll = coll.base                       # For Each v In arr(): the whole array
        arr = None
        if coll.kind == 'name':
            sy = self.lookup(coll.name, coll)
            if sy is not None and sy.kind == 'var' and sy.array:
                arr = (self.arr_ref(sy), sy.t)
        elif coll.kind == 'member':
            x = self.member(coll, None, coll)
            if x.arr is not None:
                arr = (x.arr, x.t)
        set_ = is_obj(var.t)
        if arr is not None:
            ref, et = arr
            if is_udt(et):
                self.err("For Each over an array of user-defined types is not allowed", st)
            self.check()
            self.emit(f"for ({i} = 0; {i} < ({ref})->n; {i}++) {{")
            elem = E(f"(*(({ctype(et)} *)vb_aelem_lin({ref}, {i})))", et)
        else:
            x = self.expr(coll)
            # an array a function gives (For Each v In Split(s, " ")): its elements, through a Variant holding it
            if not (is_obj(x.t) or x.t == 'Variant' or (x.arr is not None and x.code is None)):
                self.err("For Each needs an array or a collection", st)
            c = self.tmp('Variant')
            self.flush_pre()                       # (the call that makes the array: Split ...)
            self.emit(f"vb_vset(&{c}, {self.conv(x, 'Variant', st)});")
            self.emit(f"vb_each_begin(&{c});")
            self.cleanup.append(f"vb_vfree(&{c});")
            self.emit(f"(void)vb_each_count({c});")     # not a collection (438, 424, 91): an error here
            # VB6 (compile-6.8 c10): with Resume Next an error of For Each goes on INTO the body (once, the
            # variable unchanged), and Next is then error 92 (For loop not initialized)
            bad = self.tmp('int')
            self.nstmt += 1
            m = self.nstmt
            for p in self.post:
                self.emit(p)
            del self.post[:]
            self.emit("vb_release(vb_m0);")
            self.emit(f"{bad} = 0;")
            self.emit(f"if (vb_errpend) {{ {bad} = 1; vb_cur = {m}; goto vb_eh; }}")
            self.emit(f"for ({i} = 0; {bad} || {i} < vb_each_count({c}); {i}++) {{")
            elem = E(f"vb_each_item({c}, {i})", 'Variant')
        self.pre, self.post = [], []
        if arr is None:
            self.emit(f"if (!{bad}) {{")
        if set_:
            self.emit(f"vb_oset({var.ptr}, {self.conv(elem, var.t, st)});")
        else:
            self.emit(self.store_code(var, elem, st))
        self.check()
        if arr is None:
            self.emit("}")
            self.emit(f"S{m}:;")
            self.emit(f"R{m}:;")
        self.loops.append(('for', lbl))
        self.block(st.body)
        self.loops.pop()
        if arr is None:
            self.emit(f"if ({bad}) {{ vb_cur = {n}; vb_raise(92); goto vb_eh; }}")
        self.emit("}")
        # VB6: at the end of the loop the variable is Empty (Nothing); Exit For keeps it (oracle f_inet)
        if set_:
            self.emit(f"vb_oset({var.ptr}, (vbobj)0);")
        else:
            self.emit(f"vb_vset({var.ptr}, vb_v_empty());")
        self.emit(f"{lbl}:;")
        # (Phase 62c) the enumerator goes when the loop ends (Next or Exit For), as VB6 releases it - a lightweight
        # IEnumVARIANT of the program got its Release only at the end of the procedure (VB6 oracle tests/compile
        # c123_lwenum: the block's Release after each loop)
        if arr is None:
            self.emit(f"vb_vset(&{c}, vb_v_empty());")

    def cond_stmt(self):
        """the condition of If / ElseIf / Do / Loop is a statement of its own for Resume and Resume Next: VB6 goes on
        with the next line, so an error in the condition of If, ElseIf, Do While/Until goes into the block, and one in
        Loop While/Until goes on after the loop (robot 6.8: Jumble, SkinDemo looped on Loop Until EOF(n) of a file
        that was not open, because Resume Next went back before the condition)"""
        self.nstmt += 1
        m = self.nstmt
        self.emit(f"S{m}:;")
        self.emit(f"vb_cur = {m};")
        return m

    def s_if(self, st):
        m = self.cond_stmt()
        c = self.cond(st.cond)
        self.flush_pre()
        f = self.tmp('int')
        self.emit(f"{f} = {c};")
        self.check()
        self.emit(f"if ({f}) {{")
        self.emit(f"R{m}:;")
        self.block(st.then)
        self.emit("}")
        n_close = 0
        for cnd, body in st.elifs:
            self.emit("else {")
            n_close += 1
            self.pre, self.post = [], []
            m = self.cond_stmt()
            c = self.cond(cnd)
            self.flush_pre()
            self.emit(f"{f} = {c};")
            self.check()
            self.emit(f"if ({f}) {{")
            self.emit(f"R{m}:;")
            self.block(body)
            self.emit("}")
        if st.els:
            self.emit("else {")
            self.block(st.els)
            self.emit("}")
        for _ in range(n_close):
            self.emit("}")

    def s_select(self, st):
        # Select Case x and each Case line are statements of their own for Resume Next (VB6 oracles DEV-19/rd12 - rd14):
        # an error in a Case line goes into that Case's block; one in x: native code goes on with the Cases, x Empty,
        # P-code on after End Select (the statement's own Resume Next)
        pcode = self.c.order[0] == 'pcode'
        m = None if pcode else self.cond_stmt()
        subj = self.expr(st.subject)
        self.flush_pre()
        t = subj.t if subj.t in ('String', 'Variant') or is_num(subj.t) else 'Variant'
        v = self.tmp(t)
        if t in ('String', 'Variant'):
            self.emit(f"vb_sfree(&{v});" if t == 'String' else f"vb_vfree(&{v});")
            self.emit(self.store_code(E(v, t, ptr=f"&{v}"), subj, st))
            self.cleanup.append(f"vb_sfree(&{v});" if t == 'String' else f"vb_vfree(&{v});")
        else:
            self.emit(f"{v} = 0;")
            self.emit(f"{v} = {self.conv(subj, t, st)};")
        self.check()
        if m is not None:
            self.emit(f"R{m}:;")
        sv = E(v, t)
        f = self.tmp('int')
        depth = 0
        for i, (conds, body, line) in enumerate(st.cases):
            node = N('case', line)
            if i:
                self.emit("else {")
                depth += 1
            mc = self.cond_stmt()
            self.emit(f"{f} = 0;")
            for cnd in conds:               # in order, until one is true
                self.pre, self.post = [], []
                if cnd[0] == 'val':
                    test = self.compare('=', sv, self.expr(cnd[1]), node)
                elif cnd[0] == 'is':
                    test = self.compare(cnd[1], sv, self.expr(cnd[2]), node)
                else:
                    lo = self.compare('>=', sv, self.expr(cnd[1]), node)
                    hi = self.compare('<=', sv, self.expr(cnd[2]), node)
                    test = E(f"({self.truth(lo)} && {self.truth(hi)})", 'Boolean')
                self.emit(f"if (!{f}) {{")
                self.flush_pre()
                self.emit(f"{f} = {self.truth(test)};")
                self.check()
                self.emit("}")
            self.emit(f"if ({f}) {{")
            self.emit(f"R{mc}:;")
            self.block(body)
            self.emit("}")
        if st.els is not None:
            if st.cases:
                self.emit("else {")
                depth += 1
            self.block(st.els)
        self.emit("}" * depth)
        if t in ('String', 'Variant'):
            self.emit(f"vb_sfree(&{v});" if t == 'String' else f"vb_vfree(&{v});")

    def truth(self, x):
        if x.t == 'Variant':
            return f"vb_v_truth({x.code})"
        return f"(({x.code}) != 0)"

    def s_for(self, st):
        var = self.lvalue(st.var)
        if var is None and st.var.kind in ('member', 'apply'):
            x = self.expr(st.var)               # For v.Y = ...: a field of a Type
            if x.ptr is not None and not x.prop:
                var = x
        if var is None or var.t not in RANK and var.t != 'Variant':
            self.err("For loop control variable must be numeric", st)
        t = var.t
        lt = 'Double' if t == 'Variant' else t
        # P-code evaluates the start, the limit and the step; native code the limit, the step, then the start
        te, ts = self.tmp(lt), self.tmp(lt)
        tv = self.tmp(t) if t != 'Variant' else None
        # the header is a statement of its own for Resume Next (VB6 oracles DEV-19/rd12 - rd14): an error in it goes
        # into the body once, the variable as it was, and Next goes on with the limit and the step it has. Native code
        # keeps what it evaluated before the error (limit, step, start), the rest 0; P-code (start, limit, step) keeps
        # nothing: limit 0, step 0 (1 without Step for an Integer, Long or Byte variable: rd14)
        pcode = self.c.order[0] == 'pcode'
        if pcode:
            self.emit(f"{te} = 0; {ts} = {1 if st.step is None and t in ('Integer', 'Long', 'Byte', 'LongLong') else 0};")
            pe, ps = self.tmp(lt), self.tmp(lt)
        else:
            self.emit(f"{te} = 0; {ts} = 0;")
            pe, ps = te, ts
        vs = self.tmp('Variant') if t == 'Variant' else None
        if vs:
            self.cleanup.append(f"vb_vfree(&{vs});")
        # a Variant counter: when the header failed (Resume Next into the body) Next ends the loop, the variable as it
        # was (VB6 oracle DEV-48/fornext t6: once, a Empty); the other types go on with the limit and step they have
        fh = self.tmp('Long') if t == 'Variant' else None
        if fh:
            self.emit(f"{fh} = 0;")
        n = self.nstmt                          # the For statement (Next: Resume Next after the loop)
        m = self.cond_stmt()
        for part in (('start', 'end', 'step') if pcode else ('end', 'step', 'start')):
            if part == 'step':
                step = self.expr(st.step) if st.step is not None else E('((vb_i16)1)', 'Integer')
                self.flush_pre()
                self.emit(f"{{ {ctype(lt)} lb_fv = {self.conv(step, lt, st)}; if (!vb_errpend) {ps} = lb_fv; }}")
            elif part == 'end':
                end = self.expr(st.end)
                self.flush_pre()
                self.emit(f"{{ {ctype(lt)} lb_fv = {self.conv(end, lt, st)}; if (!vb_errpend) {pe} = lb_fv; }}")
            else:
                start = self.expr(st.start)
                self.flush_pre()
                if t == 'Variant':
                    self.emit(f"vb_vfree(&{vs});")
                    self.emit(f"{{ vbvar lb_fv = {self.conv(start, 'Variant', st)}; if (!vb_errpend) vb_vset(&{vs}, lb_fv); }}")
                else:
                    self.emit(f"{tv} = {self.conv(start, t, st)};")
            self.check()
        if pcode:
            self.emit(f"{te} = {pe}; {ts} = {ps};")
        if tv is not None:
            self.emit(f"*{var.ptr} = {tv};")
        else:
            self.emit(f"vb_vset({var.ptr}, {vs}); vb_vfree(&{vs});")
        if fh:
            self.emit(f"{fh} = 1;")
        cur = f"vb_v2d(*{var.ptr})" if t == 'Variant' else f"(*{var.ptr})"
        lbl = f"F{n}"
        # a label inside: GoTo can come in without the For statement (VB6 P-code: Overflow at Next, 6)
        fi = self.tmp('Long') if self.has_label(st.body) else None   # (Long: declared = 0)
        if fi:
            self.emit(f"{fi} = 1;")
        self.emit(f"while ({ts} >= 0 ? {cur} <= {te} : {cur} >= {te}) {{")
        self.emit(f"R{m}:;")
        self.loops.append(('for', lbl))
        self.block(st.body)
        self.loops.pop()
        if fi:
            self.emit(f"vb_cur = {n};")
            self.emit(f"if (!{fi}) {{ vb_raise(6); goto vb_eh; }}")
        if t == 'Variant':
            self.emit(f"vb_cur = {n};")   # (an error at Next: Resume Next goes on after the loop, the variable as it was)
            self.emit(f"if (!{fh}) goto {lbl};")
            self.emit(f"{{ vbvar lb_nv = vb_v_add(*{var.ptr}, {self.conv(E(ts, lt), 'Variant')}); "
                      f"if (!vb_errpend) vb_vset({var.ptr}, lb_nv); }}")
        else:
            add = self.x_bin_code('+', E(f"(*{var.ptr})", t), E(ts, lt))
            # an error at Next is the For statement's: Resume Next goes on after the loop (VB6)
            self.emit(f"vb_cur = {n};")
            self.emit(f"{{ {ctype(t)} lb_nx = {self.conv(add, t, st)}; if (!vb_errpend) *{var.ptr} = lb_nx; }}")
        self.emit("if (vb_errpend) goto vb_eh;")
        self.emit("}")
        self.emit(f"{lbl}:;")
        if fi:
            self.emit(f"{fi} = 0;")

    def has_label(self, stmts):
        for st in stmts:
            if st.kind == 'label':
                return True
            for attr in ('then', 'els', 'body'):
                sub = getattr(st, attr, None)
                if isinstance(sub, list) and self.has_label(sub):
                    return True
            if st.kind == 'if' and any(self.has_label(b) for _, b in st.elifs):
                return True
            if st.kind == 'select' and any(self.has_label(b) for _, b, _ in st.cases):
                return True
        return False

    def x_bin_code(self, op, a, b):
        return self.x_bin(N('bin', 0, op=op, l=_Pre(a), r=_Pre(b)))

    def x_pre(self, e):
        return e.value

    def s_do(self, st):
        n = self.nstmt
        lbl = f"D{n}"
        self.emit("for (;;) {")
        if st.pre:
            self.pre, self.post = [], []
            m = self.cond_stmt()
            c = self.cond(st.pre[1])
            self.flush_pre()
            f = self.tmp('int')
            self.emit(f"{f} = {c};")
            self.check()
            self.emit(f"if ({'!' if st.pre[0] == 'while' else ''}{f}) break;")
            self.emit(f"R{m}:;")
        self.loops.append(('do', lbl))
        self.block(st.body)
        self.loops.pop()
        mpost = None
        if st.post:
            self.pre, self.post = [], []
            mpost = self.cond_stmt()
            c = self.cond(st.post[1])
            self.flush_pre()
            f = self.tmp('int')
            self.emit(f"{f} = {c};")
            self.check()
            self.emit(f"if ({'!' if st.post[0] == 'while' else ''}{f}) break;")
        self.emit("}")
        self.emit(f"{lbl}:;")
        if mpost:
            self.emit(f"R{mpost}:;")

    def s_exit(self, st):
        w = st.what
        if w in ('sub', 'function', 'property'):
            # VB6 (compile-6.8 c2, c3) makes a program with Exit Function / Exit Sub in a Property
            if w != self.sym.pkind and not self.sym.pkind.startswith('property'):
                self.err(f"Exit {w.title()} not allowed in {self.sym.pkind.title()}", st)
            self.emit("goto vb_exit;")
            return
        for kind, lbl in reversed(self.loops):
            if kind == w:
                self.emit(f"goto {lbl};")
                return
        self.err(f"Exit {w.title()} not within {w.title()}", st)

    def s_goto(self, st):
        key = st.label.lower()
        if key not in self.labels:
            self.err(f"label not defined: {st.label}", st)
        self.emit(f"goto L{self.labels[key]};")

    def s_onerror(self, st):
        self.emit("vb_err_clear();")
        if st.mode == 'resumenext':
            self.emit("vb_ehmode = 1;")
        elif st.mode == 'goto0':
            self.emit("vb_ehmode = 0;")
        elif st.mode == 'goto-1':
            self.emit("vb_inh = 0;")
        else:
            key = st.label.lower()
            if key not in self.labels:
                self.err(f"label not defined: {st.label}", st)
            self.emit(f"vb_ehmode = 2; vb_ehlabel = {self.labels[key]};")

    def s_resume(self, st):
        self.emit("if (!vb_inh) { vb_raise(20); goto vb_eh; }")
        self.emit("vb_inh = 0; vb_err_clear();")
        if st.target == 'next':
            self.emit("goto vb_resume_next;")
        elif st.target == '':
            self.emit("goto vb_resume_same;")
        else:
            key = st.target.lower()
            if key not in self.labels:
                self.err(f"label not defined: {st.target}", st)
            self.emit(f"goto L{self.labels[key]};")

    def s_end(self, st):
        self.emit("vb_end();")

    def s_stop(self, st):
        self.emit("vb_dbg_stop(&vb_dbgf); if (vb_dbgf.jump < 0) goto vb_ec_swap;" if self.c.debug else "vb_stop();")

    def s_errorstmt(self, st):
        self.emit(f"vb_err_raise({self.conv(self.expr(st.number), 'Long', st)}, vb_stmp(0), vb_stmp(0), 0, 16);")   # (16: nothing of Err kept)

    def s_randomize(self, st):
        if st.seed is None:
            self.emit("vb_randomize(0, 0);")
        else:
            self.emit(f"vb_randomize({self.conv(self.expr(st.seed), 'Double', st)}, 1);")

    def s_print(self, st):
        if getattr(st, 'debug', False) and not self.c.keep_debug:
            return                               # Debug.Print: a made program has none (VB6), its arguments either
        f = '0' if st.file is None else self.conv(self.expr(st.file), 'Long', st)
        self.emit(f"vb_pr_begin({f});")
        newline = self.pr_items(st)
        self.emit(f"vb_pr_end({1 if newline else 0});")

    def s_gmethod(self, st):
        """graphics methods of forms and PictureBoxes: Print, PSet, Line, Circle, Scale"""
        if st.obj is None:
            if not (self.cls and self.c.classes[self.cls].is_form):
                self.err(f"method not valid without suitable object: {st.name.capitalize()}", st)
            b = E('vb_self', 'O:' + self.cls)
        else:
            b = self.expr(st.obj)
            if not (is_obj(b.t) or b.t == 'Variant'):
                self.err(f"invalid qualifier: {self.describe_t(b.t)}", st)
        call = 'vb_late_o' if is_obj(b.t) else 'vb_late'
        if st.name == 'print':
            self.emit("vb_pr_begin(-2);")
            nl = self.pr_items(st)
            self.emit(f"vb_pr_end({1 if nl else 0});")
            self.emit(f"{{ vb_i32 nl_; vbs s_ = vb_pr_take(&nl_); "
                      f"{call}({b.code}, \"$print\", VBM_METHOD, 2, (vbvar[]){{ vb_v_s(s_), vb_v_bool(nl_ ? -1 : 0) }}); }}")
            return
        V = lambda x: 'vb_v_missing()' if x is None else self.conv(self.expr(x), 'Variant', st)
        S = lambda f: f"vb_v_bool({-1 if f else 0})"
        if st.name == 'pset':
            vals = [S(st.step), V(st.x), V(st.y), V(st.color)]
        elif st.name == 'line':
            p1 = st.p1 or (False, None, None)
            vals = [S(st.p1 is not None), S(p1[0]), V(p1[1]), V(p1[2]), S(st.p2[0]), V(st.p2[1]), V(st.p2[2]),
                    V(st.color), f"vb_v_i({st.box})"]
        elif st.name == 'circle':
            ex = list(st.extra) + [None] * (4 - len(st.extra))
            vals = [S(st.step), V(st.x), V(st.y), V(st.r)] + [V(x) for x in ex[:4]]
        else:   # scale
            if st.p1 is None:
                vals = []
            else:
                vals = [V(st.p1[1]), V(st.p1[2]), V(st.p2[1]), V(st.p2[2])]
        argv = f"{len(vals)}, (vbvar[]){{ {', '.join(vals)} }}" if vals else "0, 0"
        self.emit(f"{call}({b.code}, \"${st.name}\", VBM_METHOD, {argv});")

    def pr_items(self, st):
        newline = True
        for it in st.items:
            newline = it[0] not in (';', ',')
            if it[0] == ';':
                continue
            if it[0] == ',':
                self.emit("vb_pr_comma();")
            elif it[0] == 'spc':
                self.emit(f"vb_pr_spc({self.conv(self.expr(it[1]), 'Long', st)});")
            elif it[0] == 'tab':
                self.emit(f"vb_pr_tab({self.conv(self.expr(it[1]), 'Long', st) if it[1] is not None else '0'});")
            else:
                x = self.expr(it[1])
                if is_obj(x.t):
                    x = self.cv(x, 'Variant', st)
                if is_udt(x.t):
                    self.err("type mismatch: a Type cannot be printed", st)
                fn = {'String': 'vb_pr_s', 'Integer': 'vb_pr_i', 'Long': 'vb_pr_i', 'Byte': 'vb_pr_i',
                      'Single': 'vb_pr_f', 'Double': 'vb_pr_d', 'Currency': 'vb_pr_c', 'Boolean': 'vb_pr_bool',
                      'Date': 'vb_pr_date', 'Variant': 'vb_pr_v', 'LongLong': 'vb_pr_ll'}.get(x.t)
                if fn is None:
                    self.err("invalid use of a procedure in Print", st)
                self.emit(f"{fn}({x.code});")
        return newline

    def s_write(self, st):
        f = self.conv(self.expr(st.file), 'Long', st)
        self.emit(f"vb_wr_begin({f});")
        for x in st.exprs:
            self.emit(f"vb_wr_v({self.conv(self.expr(x), 'Variant', st)});")
        self.emit("vb_wr_end();")

    def s_open(self, st):
        mode = {'input': 'VBF_INPUT', 'output': 'VBF_OUTPUT', 'append': 'VBF_APPEND', 'binary': 'VBF_BINARY',
                'random': 'VBF_RANDOM'}[st.mode]
        rl = self.conv(self.expr(st.reclen), 'Long', st) if st.reclen is not None else '0'
        self.emit(f"vb_open({self.conv(self.expr(st.path), 'String', st)}, {mode}, "
                  f"{self.conv(self.expr(st.file), 'Long', st)}, {rl});")

    def getput_target(self, st):
        """(code of the call arguments for vb_get/vb_put) of the target variable"""
        tg = st.target
        if tg.kind == 'apply' and not tg.args and tg.base.kind in ('name', 'member'):   # Get #1, , b()
            tg = tg.base
        arr = None
        if tg.kind == 'name':
            sy = self.lookup(tg.name, tg)
            if sy is not None and sy.kind == 'var' and sy.array:
                arr = (self.arr_ref(sy), sy.t, not getattr(sy, 'fixed_dims', None), getattr(sy, 'fixlen', None))
            elif sy is not None and sy.kind == 'var' and sy.storage == 'ret' and is_arr(sy.t):
                arr = (f"&{sy.cname}", sy.t[2:], True, None)    # Get #f, , F in Function F() As Byte()
        elif tg.kind == 'member':
            x = self.member(tg, None, tg)
            if x.arr is not None:
                arr = (x.arr, x.t, True, x.fix)
        if arr is not None:
            ref, t, dynamic, fixlen = arr       # (an array of String * n: each element n bytes, as VB6 writes it)
            udt = f"&UD_{t[2:]}" if is_udt(t) else '0'
            return 'arr', f"{self.c.vbk(t, fixlen)}, {fixlen or 0}, {udt}, {ref}, {1 if dynamic else 0}"
        x = self.expr(tg)
        if x.code is None and x.arr is not None and st.kind == 'put':    # Put #1, , ReadFile(f): the array it gives
            t = x.t[2:] if is_arr(x.t) else x.t
            udt = f"&UD_{t[2:]}" if is_udt(t) else '0'
            return 'arr', f"{self.c.vbk(t)}, 0, {udt}, {x.arr}, 1"
        if (x.ptr is None or x.prop) and st.kind == 'put' and not is_udt(x.t) and not is_obj(x.t) and \
                x.arr is None and x.t in ('String', 'Variant', 'Integer', 'Long', 'Byte', 'Boolean', 'Single',
                                          'Double', 'Currency', 'Date', 'LongLong'):
            tmp = self.tmp(x.t)                 # Put #1, , "PNG" & s: the value of an expression
            self.emit(self.store_code(E(tmp, x.t, ptr=f"&{tmp}"), x, st))
            self.free_after(tmp, x.t, self.cleanup)
            x = E(tmp, x.t, ptr=f"&{tmp}")
        if x.ptr is None or x.prop:
            self.err("Get/Put needs a variable", st)
        if is_obj(x.t):
            self.err("Get/Put cannot write objects", st)
        udt = f"&UD_{x.t[2:]}" if is_udt(x.t) else '0'
        return 'val', f"{self.c.vbk(x.t, x.fix)}, {x.fix or 0}, {udt}, {x.ptr}"

    def s_get(self, st):
        self.getput(st, 'get')

    def s_put(self, st):
        self.getput(st, 'put')

    def getput(self, st, op):
        f = self.conv(self.expr(st.file), 'Long', st)
        rec = f"vb_recno({self.conv(self.expr(st.rec), 'Long', st)})" if st.rec is not None else '0'
        kind, rest = self.getput_target(st)
        self.emit(f"vb_{op}{'_arr' if kind == 'arr' else ''}({f}, {rec}, {rest});")

    def s_seek(self, st):
        self.emit(f"vb_seek({self.conv(self.expr(st.file), 'Long', st)}, {self.conv(self.expr(st.pos), 'Long', st)});")

    def s_close(self, st):
        if not st.files:
            self.emit("vb_close(0);")
        for f in st.files:
            self.emit(f"vb_close({self.conv(self.expr(f), 'Long', st)});")

    def assign_read(self, tg, tmp, t, st):
        """Input # / Line Input # into a property or a field (Text1.Text, x(i).Name): as an assignment"""
        self.s_assign(N('assign', st.line, target=tg, value=_Pre(E(tmp, t)), set=False))

    def input_target(self, tg):
        """the variable Input # / Line Input # reads into, or None: through an assignment (a property, a
        field, v(i) of a Variant that holds an array)"""
        if tg.kind == 'apply' and tg.base.kind == 'name':
            sy = self.lookup(tg.base.name, tg.base)
            if sy is not None and sy.kind == 'var' and not sy.array and sy.t == 'Variant':
                return None
        return self.lvalue(tg)

    def s_lineinput(self, st):
        t = self.input_target(st.target)
        f = self.conv(self.expr(st.file), 'Long', st)
        if t is None:
            tmp = self.tmp('String')
            self.emit(f"vb_line_input({f}, &{tmp});")
            self.emit("if (!vb_errpend) {")
            self.assign_read(st.target, tmp, 'String', st)
            self.emit("}")
            self.cleanup.append(f"vb_sfree(&{tmp});")
            return
        if t.t == 'String' and not t.fix:
            self.emit(f"vb_line_input({f}, {t.ptr});")
        else:
            tmp = self.tmp('String')
            self.emit(f"vb_line_input({f}, &{tmp});")
            self.emit(f"if (!vb_errpend) {self.store_code(t, E(tmp, 'String'), st)}")
            self.cleanup.append(f"vb_sfree(&{tmp});")

    def s_input(self, st):
        f = self.conv(self.expr(st.file), 'Long', st)
        for tg in st.targets:
            t = self.input_target(tg)
            if t is None:                       # a property or a field: a Variant, then assigned
                tmp = self.tmp('Variant')
                self.emit(f"vb_input_v({f}, &{tmp});")
                self.emit("if (!vb_errpend) {")
                self.assign_read(tg, tmp, 'Variant', st)
                self.emit("}")
                self.cleanup.append(f"vb_vfree(&{tmp});")
                continue
            if t.t == 'String':
                self.emit(f"vb_input_s({f}, {t.ptr});")
            elif t.t == 'Variant':
                self.emit(f"vb_input_v({f}, {t.ptr});")
            else:
                d = self.tmp('Double')
                self.emit(f"vb_input_d({f}, &{d});")
                self.emit(f"if (!vb_errpend) {self.store_code(t, E(d, 'Double'), st)}")

    def s_lset(self, st):
        """LSet / RSet s = v: v in the length of s, left or right aligned; LSet a = b of two Types:
        the bytes of b over those of a (in the layout of VB6)"""
        t = self.expr(st.target)
        v = self.expr(st.value)
        if is_udt(t.t):
            if not is_udt(v.t) or t.ptr is None:
                self.err("type mismatch", st)
            if st.right:
                self.err("RSet works with strings only", st)
            src = v.ptr if v.ptr is not None else f"&{self.udt_value(v)}"
            self.emit(f"vb_udt_lset((void *)({t.ptr}), &UD_{t.t[2:]}, (const void *)({src}), &UD_{v.t[2:]});")
            return
        if t.t != 'String' or t.ptr is None:
            self.err("LSet / RSet needs a String variable", st)
        self.emit(f"vb_slset({t.ptr}, {self.conv(v, 'String', st)}, {1 if st.right else 0});")

    def s_midstmt(self, st):
        keys, snap = [], self.snapshot()        # Mid$(s, a, b) = c: a, b, then c
        try:
            if self.stmt_hoist(None, keys, args=[st.start, st.length, st.value]):
                return self.midstmt(st)
            self.rollback(snap)
        finally:
            for k in keys:
                self.sched.pop(k, None)
        return self.midstmt(st)

    def midstmt(self, st):
        t = self.lvalue(st.target)
        if t is None:                            # Mid(udt.Field, 1) = s: a member
            t = self.expr(st.target)
        if t.t == 'Variant' and t.ptr is not None:   # Mid(v, 2) = "x": a Variant holding a String
            w = self.tmp('String')
            self.emit(f"vb_sset(&{w}, vb_v2s(*{t.ptr}));")
            n = self.conv(self.expr(st.length), 'Long', st) if st.length is not None else '-1'
            fn = 'vb_midb_stmt' if getattr(st, 'byte', False) else 'vb_mid_stmt'
            self.emit(f"{fn}(&{w}, {self.conv(self.expr(st.start), 'Long', st)}, {n}, "
                      f"{self.conv(self.expr(st.value), 'String', st)});")
            self.emit(f"vb_vset({t.ptr}, vb_v_s({w}));")
            self.free_after(w, 'String', self.cleanup)
            return
        if t.t not in ('String',) or t.ptr is None:
            self.err("Mid statement needs a String variable", st)
        n = self.conv(self.expr(st.length), 'Long', st) if st.length is not None else '-1'
        fn = 'vb_midb_stmt' if getattr(st, 'byte', False) else 'vb_mid_stmt'
        self.emit(f"{fn}({t.ptr}, {self.conv(self.expr(st.start), 'Long', st)}, {n}, "
                  f"{self.conv(self.expr(st.value), 'String', st)});")


class ThunkGen:
    """late-binding entry points of the public members of a class:
    vbvar TH_x(vbobj self, vb_i32 argc, vbvar *argv)"""

    def __init__(self, comp, ci):
        self.c = comp
        self.ci = ci
        self.k = cident(ci.mk)
        self.n = 0
        ast = dict((m.lower(), a) for m, a in comp.modules)[ci.mk]
        pg = ProcGen.__new__(ProcGen)
        pg.c, pg.ast, pg.mk = comp, ast, ci.mk
        pg.node = ast
        self.pg = pg

    def name(self, base):
        self.n += 1
        return f"TH_{self.k}_{self.n}_{base}"

    def field(self, f, mode):
        fn = self.name(f.cname)
        fld = f"((C_{self.k} *)self)->{f.cname}"
        pg = self.pg
        if mode == 'get':
            val = self.c.oauto("&" + fld, f.autonew) if getattr(f, 'autonew', None) else fld
            body = [f"if (argc) {{ vb_raise(450); return vb_v_empty(); }}",
                    f"return vb_vtmp({pg.conv(E(val, f.t), 'Variant')});"]
        else:
            arg = E('argv[0]', 'Variant')
            if mode == 'set':
                st = (f"vb_vset(&{fld}, vb_v_obj(vb_v2obj(argv[0])));" if f.t == 'Variant'
                      else f"vb_oset(&{fld}, {pg.conv(arg, f.t)});")
            else:
                st = pg.store_code(E(fld, f.t, ptr=f"&{fld}"), arg, None)
            body = ["if (argc != 1) { vb_raise(450); return vb_v_empty(); }", st, "return vb_v_empty();"]
        self.c.class_support.append(f"static vbvar {fn}(vbobj self, vb_i32 argc, vbvar *argv) {{ "
                                    f"(void)argv; {' '.join(body)} }}")
        return fn

    def proc(self, m):
        fn = self.name(m.cname)
        m = self.ci.dispatch.get(m.cname, m)        # an interface: go to the implementation
        pg = self.pg
        pg.node = m.node
        decls, pre, post, cargs = [], [], [], ['self']
        params = list(m.params)
        pa = params and getattr(params[-1], 'paramarray', False)
        if pa:                                      # ParamArray: the arguments from there on, as an array
            params = params[:-1]
        nreq = sum(1 for p in params if not p.optional)
        if params:
            # (Phase 65 part 3) a late-bound call (or a client of COM / of the Automation Manager): which arguments are
            # variables (lr_r; lr_v: Variant variables) and their addresses (lr_p) - VB6's rules for them below
            decls.append("vb_u32 lr_r = 0, lr_v = 0; void *const *lr_p = 0; "
                         "int lr = vb_lateref_take(argv, &lr_r, &lr_v, &lr_p); (void)lr_p;")
        for i, p in enumerate(params):
            et = p.t[2:] if p.array and is_arr(p.t) else p.t
            bit = f"{1 << i if i < 32 else 0}u"
            if p.array and not is_udt(et) and not is_obj(et) and not (is_udt(m.rt or '') and not self.c.rec_ok(m.rt)):
                # an array (ByRef a() As Byte, late bound: With ucScreen: .UpdatePalette(GetGlobalPalette()) - fafalone's
                # Lems64 was error 13): the Variant's own array (ByRef: what the member does to it stays there); an
                # array of another type is converted (a copy)
                t, vt = f"a{i}", vt_of(et)
                decls.append(f"vbarr {t} = {{ 0 }}; vbarr *{t}p = &{t};")
                # a variable of the program (late binding): an array of this very type, not one in a Variant (VB6: 13)
                pre.append(f"if (lr && argc > {i} && (lr_r & {bit}) && ((lr_v & {bit}) || !((argv[{i}].vt & VT_ARRAY) "
                           f"&& (argv[{i}].vt & 0xFFF) == {vt}))) return vb_lateref_fail(13);")
                pre.append(f"if (argc > {i} && (argv[{i}].vt & VT_ARRAY) && (argv[{i}].vt & 0xFFF) == {vt} && "
                           f"argv[{i}].u.a) {t}p = argv[{i}].u.a; "
                           f"else if (argc > {i} && vb_isarray(argv[{i}])) vb_v2arr(argv[{i}], &{t}, {vt}); "
                           f"else if (argc > {i}) {{ vb_raise(13); return vb_v_empty(); }}")
                post.append(f"vb_afree(&{t});")
                cargs.append(f"{t}p")
                continue
            if p.array or (is_udt(p.t) and not self.c.rec_ok(p.t)) or (is_udt(m.rt or '') and not self.c.rec_ok(m.rt)):
                self.c.class_support.append(f"static vbvar {fn}(vbobj self, vb_i32 argc, vbvar *argv) {{ "
                                            f"(void)self; (void)argc; (void)argv; vb_raise(13); return vb_v_empty(); }}")
                return fn
            present = f"(argc > {i} && !vb_ismissing(argv[{i}]))"
            if is_udt(p.t):                     # a Public Type (ByRef): from the Variant, its new value back
                k, t = p.t[2:], f"a{i}"
                decls.append(f"U_{k} {t} = {{0}};")     # (zeroed: _init sets up only its arrays)
                pre.append(f"U_{k}_init(&{t}); if ({present}) vb_v2rec(argv[{i}], &UD_{k}, &{t});")
                post.append(f"if (argc > {i}) vb_vset(&argv[{i}], vb_v_rec(&{t}, &UD_{k})); U_{k}_free(&{t});")
                cargs.append(f"&{t}")
                continue
            if p.default is not None:
                dflt = self.c.const_code(*p.default)
                dflt_t = p.default[1]
            elif p.t == 'Variant':
                dflt, dflt_t = 'vb_v_missing()', 'Variant'
            else:
                v, dflt_t = default_of(p.t)
                dflt = '((vbobj)0)' if is_obj(p.t) else self.c.const_code(v, dflt_t)
            dv = pg.conv(E(dflt, dflt_t), p.t) if not is_obj(p.t) else dflt
            conv = pg.conv(E(f'argv[{i}]', 'Variant'), p.t)
            if p.t == 'Byte':                    # (late binding: VariantChangeType makes True 255)
                conv = f"((lr && argv[{i}].vt == VT_BOOL) ? (vb_u8)(vb_v2l(argv[{i}]) & 255) : {conv})"
            val = f"({present} ? {conv} : {dv})"
            vt = vt_of(p.t)
            # a value given by late binding to a typed parameter: Null, an Error value - VB6's 13; an object parameter
            # takes only an object (Nothing too)
            latechk = ""
            if p.t != 'Variant':
                latechk = (f"if (lr && {present}) {{ vb_i32 lre = vb_lateref_vt(argv[{i}], {vt}); "
                           + (f"if (!lre && argv[{i}].vt != VT_DISPATCH && argv[{i}].vt != 13) lre = 13; "
                              if is_obj(p.t) else "")
                           + "if (lre) return vb_lateref_fail(lre); }")
            if p.byval:
                if latechk:
                    pre.append(latechk)
                cargs.append(val)
            elif p.t == 'Variant':
                t = f"a{i}"
                decls.append(f"vbvar {t} = {{0}};")
                dfv = pg.conv(E(dflt, dflt_t), 'Variant')
                pre.append(f"if ({present}) {t}p = &argv[{i}]; else {{ vb_vset(&{t}, {dfv}); {t}p = &{t}; }}")
                # a Variant variable of the program: the variable itself (VB6: VT_BYREF | VT_VARIANT)
                pre.append(f"if (lr && argc > {i} && (lr_r & {bit}) && (lr_v & {bit}) && lr_p && lr_p[{i}]) "
                           f"{t}p = (vbvar *)lr_p[{i}];")
                decls.append(f"vbvar *{t}p;")
                post.append(f"if (argc > {i} && {t}p != &argv[{i}] && {t}p != &{t}) vb_vset(&argv[{i}], *{t}p);")
                post.append(f"vb_vfree(&{t});")
                cargs.append(f"{t}p")
            else:
                t = f"a{i}"
                decls.append(f"{ctype(p.t)} {t} = {zero(p.t)}; {ctype(p.t)} *{t}p = &{t};")
                own = pg.store_code(E(t, p.t, ptr=f"&{t}"), E(val, p.t), None)
                # a variable of the program given by late binding: one of this very type (not a Variant, VB6: 13),
                # by reference - the member writes into it (an element of a class: of that class)
                cls_chk = f"(void){conv}; if (vb_errpend) return vb_lateref_fail(0); " if is_obj(p.t) and p.t != 'Object' else ""
                pre.append(f"if (lr && argc > {i} && (lr_r & {bit})) {{ if ((lr_v & {bit}) || argv[{i}].vt != {vt}) "
                           f"return vb_lateref_fail(13); {cls_chk}"
                           f"if (lr_p && lr_p[{i}]) {t}p = ({ctype(p.t)} *)lr_p[{i}]; else {{ {own} }} }} "
                           f"else {{ {latechk} {own} }}")
                # ByRef: the new value goes back to the caller's argument (Cancel = True in an event)
                post.append(f"if (argc > {i}) vb_vset(&argv[{i}], {pg.conv(E(f'(*{t}p)', p.t), 'Variant')});")
                c = udt_free_code(p.t, '&' + t)
                if c:
                    post.append(c)
                cargs.append(f"{t}p")
        if pa:
            n = len(params)
            decls.append("vbarr pa = { 0 };")
            pre.append(f"vb_aparam(&pa, argc > {n} ? argc - {n} : 0, argc > {n} ? argv + {n} : 0);")
            post.append("vb_afree(&pa);")
            cargs.append("&pa")
        call = f"{m.cname}({', '.join(cargs)})"
        too_many = "" if pa else f" || argc > {len(params)}"
        if params:                              # (late binding: an argument that could not be converted - VB6's
            pre.append("if (lr && vb_errpend) return vb_lateref_fail(0);")   # DispInvoke does not call the member)
        body = decls + [f"if (argc < {nreq}{too_many}) {{ vb_raise(450); return vb_v_empty(); }}"] + pre
        if self.c.ctx and not self.ci.is_form:   # the call runs in the copy of the server the object belongs to
            body.insert(len(decls), "void *lb_sv = vb_ctx_enter(self, &LB_CTX);")
            body[len(decls) + 1] = body[len(decls) + 1].replace("{ vb_raise(450); return vb_v_empty(); }",
                                                                  "{ vb_raise(450); vb_ctx_end(&LB_CTX, lb_sv); return vb_v_empty(); }")
            for k in range(len(decls) + 2, len(body)):   # (an argument refused: out of the copy too)
                body[k] = body[k].replace("return vb_lateref_fail(", "return vb_ctx_end(&LB_CTX, lb_sv), vb_lateref_fail(")
            post = post + ["vb_ctx_end(&LB_CTX, lb_sv);"]
        if not params and not pa and m.rt and (is_obj(m.rt) or m.rt in ('Object', 'Variant')) and not self.c.ctx:
            # x.Items(1) late bound, Items without parameters: its object's default member gets them, as VB6
            # (Krool's ListView1.ColumnHeaders(1) on a form: error 450 before)
            body.insert(len(decls), f"if (argc > 0) {{ vbvar o = {fn}(self, 0, argv); if (vb_errpend) return vb_v_empty(); "
                                    f"return vb_late(o, \"\", VBM_GET, argc, argv); }}")
        if self.c.component:                    # an error going back to the client: Source = this project
            post = [f'if (vb_errpend) vb_err_source_default("{c_utf8(self.c.project_name)}");'] + post
        if m.rt and is_arr(m.rt):               # a Function returning an array: a Variant holding it
            body.append(f"vbarr r = {call};")
            body += post
            body.append(f"{{ vbvar v = vb_v_arr(&r, {vt_of(m.rt[2:])}); vb_afree(&r); return v; }}")
        elif m.rt and is_udt(m.rt):             # a Function giving a Public Type: a Variant holding it
            body.append(f"{ctype(m.rt)} r = {call};")
            body += post
            body.append(f"{{ vbvar v = vb_v_rec(&r, &UD_{m.rt[2:]}); U_{m.rt[2:]}_free(&r); return v; }}")
        elif m.rt:
            body.append(f"{ctype(m.rt)} r = {call};")
            body += post
            body.append(f"return {pg.conv(E('r', m.rt), 'Variant')};")
        else:
            body.append(call + ';')
            body += post
            body.append("return vb_v_empty();")
        self.c.class_support.append(f"static vbvar {fn}(vbobj self, vb_i32 argc, vbvar *argv) {{ "
                                    f"(void)argv; {' '.join(body)} }}")
        return fn


def has_onerror(stmts):
    """does the procedure contain an On Error statement"""
    stack = list(stmts)
    while stack:
        x = stack.pop()
        if isinstance(x, list):
            stack.extend(x)
        elif isinstance(x, N):
            if x.kind == 'onerror':
                return True
            stack.extend(v for v in x.__dict__.values() if isinstance(v, (list, N)))
    return False


class _Pre(N):
    """an already compiled expression inside a synthesized node"""

    def __init__(self, e):
        super().__init__('pre', 0, value=e)


class _PropVal(_Pre):
    """the value of a Property Let / Set (x.P(i) = v): the last parameter, also when Optional ones before it are left
    out - only this one (a call P a, b, Size:=2 keeps b where it is: wqweto's pvBufferWriteLong)"""


def op_c(op):
    return {'=': '==', '<>': '!=', '<': '<', '>': '>', '<=': '<=', '>=': '>='}[op]


def default_of(t):
    if t == 'String':
        return '', 'String'
    if t == 'Variant':
        return None, 'Variant'
    return 0, t


# the object types of the VB library: forms and the intrinsic controls
VB_OBJECT_TYPES = {'control', 'form', 'mdiform', 'commandbutton', 'label', 'textbox', 'checkbox', 'optionbutton', 'listbox',
                   'combobox', 'timer', 'frame', 'picturebox', 'image', 'shape', 'line', 'hscrollbar', 'vscrollbar',
                   'drivelistbox', 'dirlistbox', 'filelistbox', 'menu', 'data', 'ole', 'stdfont', 'stdpicture',
                   'picture', 'font', 'propertybag', 'ambientproperties', 'usercontrol', 'parentcontrols',
                   'containedcontrols', 'extender', 'datamembers', 'databindings', 'databinding', 'licenses',
                   'licenseinfo', 'dataobject', 'dataobjectfiles', 'ipicturedisp', 'ipicture', 'ifontdisp', 'ifont',
                   'errobject', 'printer', 'asyncproperty', 'vbcontrolextender', 'screen', 'app', 'clipboard', 'global',
                   'propertypage', 'userdocument', 'selectedcontrols', 'hyperlink',
                   'eventinfo', 'eventparameters', 'eventparameter'}   # (VBRUN: ObjectEvent of a VBControlExtender)

# the numeric types of stdole that user controls use (OLE_COLOR ...)
OLE_TYPES = {'ole_color': 'Long', 'ole_handle': 'Long', 'ole_tristate': 'Long', 'ole_optexclusive': 'Variant',
             'ole_cancelbool': 'Boolean', 'ole_enabledefaultbool': 'Boolean',
             **{f'ole_{a}{b}_pixels': 'Long' for a in 'xy' for b in ('pos', 'size')},
             **{f'ole_{a}{b}_himetric': 'Long' for a in 'xy' for b in ('pos', 'size')},
             **{f'ole_{a}{b}_container': 'Single' for a in 'xy' for b in ('pos', 'size')}}


def unescape_bytes(text):
    """the bytes the code page of the source does not define (kept as surrogates when the file was
    read): the character of the same number, as Windows reads them (0x8D -> U+008D)"""
    return re.sub('[\udc80-\udcff]', lambda m: chr(ord(m.group()) - 0xDC00), text)


def c_utf8(text):
    """C string literal contents (UTF-8, escaped) for text"""
    out = []
    for b in unescape_bytes(text).encode('utf-8'):
        if 32 <= b < 127 and chr(b) not in '"\\?':
            out.append(chr(b))
        else:
            out.append('\\%03o' % b)
    return ''.join(out)
