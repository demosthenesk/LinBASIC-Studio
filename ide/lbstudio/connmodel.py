"""The UserConnection designer of VB6 Enterprise (RDO, MSCONDES.DLL) kept in a .dsr: the connection and its queries
as objects the IDE edits, and back as the text VB6 writes (Phase 31, VB6 oracles DEV-31 d0..d3). VB6 keeps the type
library of the designer in a .DCA next to the .dsr: a cache it makes again when it is missing (DEV-31 d1n), so a .dsr
LinBASIC Studio changes loses its .DCA. What the IDE does not know of the .dsr stays as it was."""
import os
import uuid

from lbvc.project.source import Property, PropertyBlock, parse_source

UC_GUID = "{FB079AE3-551B-11CF-A0BE-00AA0062BE57}"
# the references VB6 adds with the designer (DEV-31 d1/UC1.vbp): the run mode of the designer, then RDO 2.0
REF_RUNMODE = "*\\G{8C344710-5FEC-11CF-A0BF-00AA0062BE57}#1.0#0#mscdrun.dll#Microsoft Connection Designer Instance 1.0"
REF_RDO = "*\\G{EE008642-64A8-11CE-920F-08002B369A33}#2.0#0#msrdo20.dll#Microsoft Remote Data Object 2.0"

# the lists of the dialogs (MSCONDES.DLL): ODBC Prompt Behavior, Cursor Library, Direction, the ODBC types and the
# Visual Basic types of a parameter. VB6 lists SQL_DECIMAL twice: the second one is SQL_REAL (7)
PROMPTS = [("Always", 0), ("Never", 1), ("Only when needed", 2)]
PROMPT_DEFAULT = 2                              # (not written: DEV-31 d2)
CURSORS = ["Use server-side if available", "Use ODBC cursor library", "Use server-side cursors",
           "Use Client-Batch cursors", "Use None"]
DIRECTIONS = ["Input", "Input/Output", "Output", "Return Value"]
ODBC_TYPES = [("SQL_CHAR (rdTypeCHAR)", 1), ("SQL_NUMERIC (rdTypeNUMERIC)", 2), ("SQL_DECIMAL (rdTypeDECIMAL)", 3),
              ("SQL_VARCHAR (rdTypeVARCHAR)", 12), ("SQL_LONGVARCHAR (rdTypeLONGVARCHAR)", -1),
              ("SQL_INTEGER (rdTypeINTEGER)", 4), ("SQL_SMALLINT (rdTypeSMALLINT)", 5), ("SQL_FLOAT (rdTypeFLOAT)", 6),
              ("SQL_DECIMAL (rdTypeDECIMAL)", 7), ("SQL_DOUBLE (rdTypeDOUBLE)", 8), ("SQL_BIGINT (rdTypeBIGINT)", -5),
              ("SQL_DATE (rdTypeDATE)", 9), ("SQL_TIME (rdTypeTIME)", 10), ("SQL_TIMESTAMP (rdTypeTIMESTAMP)", 11),
              ("SQL_BINARY (rdTypeBINARY)", -2), ("SQL_VARBINARY (rdTypeVARBINARY)", -3),
              ("SQL_LONGVARBINARY (rdTypeLONGVARBINARY)", -4), ("SQL_TINYINT (rdTypeTINYINT)", -6),
              ("SQL_BIT (rdTypeBIT)", -7), ("SQL_WCHAR (rdTypeWCHAR)", -8), ("SQL_WVARCHAR (rdTypeWVARCHAR)", -9),
              ("SQL_WLONGVARCHAR (rdTypeWLONGVARCHAR)", -10), ("SQL_GUID (rdTypeGUID)", -11)]
VB_TYPES = [("Integer (VT_I2)", 2), ("Long (VT_I4)", 3), ("Float (VT_R4)", 4), ("Double (VT_R8)", 5),
            ("Currency (VT_CY)", 6), ("Date (VT_DATE)", 7), ("String (VT_BSTR)", 8), ("Boolean (VT_BOOL)", 11),
            ("Byte (VT_UI1)", 17), ("Variant (VT_VARIANT)", 12)]


def vb_type_of(odbc):
    """the Visual Basic type the designer gives a parameter of an ODBC type"""
    return {4: 3, 5: 2, -6: 17, -7: 11, 7: 4, 6: 5, 8: 5, 2: 6, 3: 6, 9: 7, 10: 7, 11: 7, -5: 12,
            -2: 12, -3: 12, -4: 12}.get(odbc, 8)


def _fmt(v):
    if isinstance(v, bool):
        return "-1  'True" if v else "0   'False"
    if isinstance(v, int):
        return str(v)
    return '"' + str(v).replace('"', '""') + '"'


def _line(depth, name, value):
    return f"{'   ' * depth}{name:<16}=   {_fmt(value)}"


def _get(block, name, default=None):
    for it in block.items:
        if isinstance(it, Property) and it.name.lower() == name.lower():
            return it.value
    return default


def _int(v, default=0):
    if v is None:
        return default
    try:
        return int(str(v).split("'")[0].strip())
    except ValueError:
        return default


def _str(v):
    return "" if v is None else str(v)


def _blocks(block, prefix):
    out = [it for it in block.items if isinstance(it, PropertyBlock) and it.name.lower().startswith(prefix.lower())
           and it.name[len(prefix):].isdigit()]
    return sorted(out, key=lambda b: int(b.name[len(prefix):]))


class UcParam:
    def __init__(self, real="Param1", user=None, direction=0, odbc=-10, ole=8):
        self.real = real
        self.user = user                        # written once the dialog showed it (DEV-31 d1 / d2)
        self.direction = direction
        self.odbc = odbc
        self.ole = ole

    @property
    def name(self):
        return self.user or self.real

    def to_lines(self, i):
        L = [f"      BeginProperty Parameter{i} ", _line(3, "RealName", self.real)]
        if self.user is not None:
            L.append(_line(3, "UserName", self.user))
        if self.direction:
            L.append(_line(3, "Direction", self.direction))
        L += [_line(3, "ODBCDataType", self.odbc), _line(3, "OLEDataType", self.ole), "      EndProperty"]
        return L


class UcQuery:
    def __init__(self, name="Query1"):
        self.name = name
        self.proc = ""                          # StoredProcName: a query of a stored procedure
        self.sql = ""                           # its Statement, or the CallSyntax of a procedure
        self.maxrows = 0
        self.timeout = 30
        self.keyset = 0
        self.rowset = 100
        self.bind = 1024
        self.prepare = True
        self.params = []

    def to_lines(self, i):
        L = [f"   BeginProperty Query{i} "]
        if self.maxrows:
            L.append(_line(2, "MaxRows", self.maxrows))
        L.append(_line(2, "QueryTimeout", self.timeout))
        L.append(_line(2, "CallSyntax" if self.proc else "Statement", self.sql))
        if self.keyset:
            L.append(_line(2, "KeysetSize", self.keyset))
        L.append(_line(2, "RowsetSize", self.rowset))
        if self.bind != 1024:
            L.append(_line(2, "BindThreshold", self.bind))
        if self.prepare:
            L.append("      PrepareBeforeExecution=   -1  'True")
        if not self.proc:
            L.append(_line(2, "StoredProcedure", False))
        L.append(_line(2, "ParameterCount", len(self.params)))
        L.append(_line(2, "Name", self.name))
        if self.proc:
            L.append(_line(2, "StoredProcName", self.proc))
        for j, p in enumerate(self.params):
            L += p.to_lines(j)
        L.append("   EndProperty")
        return L


class UcModel:
    """a UserConnection .dsr"""

    def __init__(self, sf=None):
        self.sf = sf
        if sf is None or sf.root is None:
            return
        root = sf.root
        self.name = root.name
        g = lambda n, d=None: _get(root, n, d)
        self.client = [_int(g("ClientHeight"), 5640), _int(g("ClientLeft")), _int(g("ClientTop")),
                       _int(g("ClientWidth"), 19095)]
        self.extent = [_int(g("_ExtentX"), 33681), _int(g("_ExtentY"), 9948)]
        self.user = _str(g("UserName"))
        self.dsn = _str(g("DataSourceName"))
        self.password = _str(g("Password"))
        self.attributes = _str(g("Attributes"))
        self.driver = _str(g("DriverName"))
        self.server = _str(g("ServerName"))
        self.prompt = _int(g("PromptBehaviour"), PROMPT_DEFAULT)
        self.qtimeout = _int(g("QueryTimeout"), 30)
        self.login = _int(g("LoginTimeout"), 15)
        self.cursor = _int(g("CursorDriver"))
        self.custom = _int(g("UseCustom")) != 0
        self.design_persist = _int(g("DesignPersist")) != 0
        self.run_persist = _int(g("RunModePersist")) != 0
        self.typelib = _str(g("TypeLibGuid")) or "{%s}" % str(uuid.uuid4()).upper()
        self.typeinfo = _str(g("TypeInfoGuid")) or "{%s}" % str(uuid.uuid4()).upper()
        self.cookie = _int(g("TypeInfoCookie"))
        self.queries = []
        for b in _blocks(root, "Query"):
            q = UcQuery(_str(_get(b, "Name")))
            q.proc = _str(_get(b, "StoredProcName"))
            q.sql = _str(_get(b, "CallSyntax") if q.proc else _get(b, "Statement"))
            q.maxrows = _int(_get(b, "MaxRows"))
            q.timeout = _int(_get(b, "QueryTimeout"), 30)
            q.keyset = _int(_get(b, "KeysetSize"))
            q.rowset = _int(_get(b, "RowsetSize"), 100)
            q.bind = _int(_get(b, "BindThreshold"), 1024)
            q.prepare = _int(_get(b, "PrepareBeforeExecution")) != 0
            for pb in _blocks(b, "Parameter"):
                u = _get(pb, "UserName")
                q.params.append(UcParam(_str(_get(pb, "RealName")), None if u is None else str(u),
                                        _int(_get(pb, "Direction")), _int(_get(pb, "ODBCDataType"), 12),
                                        _int(_get(pb, "OLEDataType"), 8)))
            self.queries.append(q)

    # ------------------------------------------------------------ what VB6 makes of it
    def connect(self):
        """the Connect of the run mode (VB6 oracle DEV-31 f_uc31: DRIVER={..};SERVER=..;UID=..;PWD=..;attributes)"""
        parts = ["DRIVER={%s}" % self.driver] + (["SERVER=" + self.server] if self.server else []) if self.custom \
            else ["DSN=" + self.dsn]
        if self.user or self.password:
            parts += ["UID=" + self.user, "PWD=" + self.password]
        if self.attributes:
            parts.append(self.attributes)
        return ";".join(parts)

    def query(self, name):
        return next((q for q in self.queries if q.name.lower() == (name or "").lower()), None)

    def unique(self, base="Query"):
        low = {q.name.lower() for q in self.queries}
        i = 1
        while f"{base}{i}".lower() in low:
            i += 1
        return f"{base}{i}"

    def text(self):
        L = ["VERSION 5.00", f"Begin {UC_GUID} {self.name} ",
             _line(1, "ClientHeight", self.client[0]), _line(1, "ClientLeft", self.client[1]),
             _line(1, "ClientTop", self.client[2]), _line(1, "ClientWidth", self.client[3]),
             _line(1, "_ExtentX", self.extent[0]), _line(1, "_ExtentY", self.extent[1]), _line(1, "_Version", 393216)]
        for name, v in (("UserName", self.user), ("DataSourceName", self.dsn), ("Password", self.password),
                        ("Attributes", self.attributes), ("DriverName", self.driver), ("ServerName", self.server)):
            if v:
                L.append(_line(1, name, v))
        if self.prompt != PROMPT_DEFAULT:
            L.append(_line(1, "PromptBehaviour", self.prompt))
        L += [_line(1, "QueryTimeout", self.qtimeout), _line(1, "LoginTimeout", self.login)]
        if self.cursor:
            L.append(_line(1, "CursorDriver", self.cursor))
        for name, v in (("UseCustom", self.custom), ("DesignPersist", self.design_persist),
                        ("RunModePersist", self.run_persist)):
            if v:
                L.append(_line(1, name, True))
        L += [_line(1, "TypeLibGuid", self.typelib), _line(1, "TypeInfoGuid", self.typeinfo),
              _line(1, "TypeInfoCookie", self.cookie), _line(1, "QueryCount", len(self.queries))]
        for i, q in enumerate(self.queries):
            L += q.to_lines(i + 1)
        L.append("End")
        return "\n".join(L)

    def apply(self):
        new = parse_source(self.text().replace("\n", "\r\n"), None, "Designer", True, self.sf.encoding)
        self.sf.root = new.root
        self.sf.version = new.version or self.sf.version


def kind_is_uc(sf):
    return sf is not None and sf.root is not None and (sf.root.type_name or "").upper() == UC_GUID


def new_uc_text(name):
    """a new UserConnection, as Project > More ActiveX Designers > Microsoft UserConnection makes it (DEV-31 d0)"""
    m = UcModel.__new__(UcModel)
    m.sf = None
    m.name = name
    m.client = [5640, 0, 0, 19095]
    m.extent = [33681, 9948]
    m.user = m.dsn = m.password = m.attributes = m.driver = m.server = ""
    m.prompt = PROMPT_DEFAULT
    m.qtimeout, m.login, m.cursor = 30, 15, 0
    m.custom = m.design_persist = m.run_persist = False
    m.typelib = "{%s}" % str(uuid.uuid4()).upper()
    m.typeinfo = "{%s}" % str(uuid.uuid4()).upper()
    m.cookie = 0
    m.queries = []
    return (m.text() + f'\nAttribute VB_Name = "{name}"\nAttribute VB_GlobalNameSpace = False\n'
            "Attribute VB_Creatable = False\nAttribute VB_PredeclaredId = False\nAttribute VB_Exposed = False\n")


def drop_cache(dsr_path):
    """the .DCA of a .dsr whose designer changed: VB6 makes it again from the .dsr (DEV-31 d1n)"""
    if not dsr_path:
        return
    base = os.path.splitext(dsr_path)[0]
    for ext in (".DCA", ".dca", ".Dca"):
        try:
            os.remove(base + ext)
        except OSError:
            pass
