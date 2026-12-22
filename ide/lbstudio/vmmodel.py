# LinBASIC Studio - the model of the Visual Modeler add-in (Phase 60)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The UML class model of the Visual Modeler (Add-Ins > Visual Modeler, Phase 60): classes with their stereotypes,
attributes, operations, association roles and realized interfaces, in the three-tiered packages of VB6's Visual
Modeler 2.0 (User Services, Business Services, Data Services; Unassigned for project items not assigned).

  - reverse(): the model from the modules of a project (Reverse Engineering Wizard): Public / Private variables and
    constants, Events, Sub / Function / Property Get / Let / Set, Declare, Implements; a variable whose type is a class
    of the project is an association role, as VB6's Visual Modeler makes it (VB-TESTS/DEV-60 re1);
  - update_code() / new_class_code(): the code of the model into the project (Code Generation Wizard) as VB6's Visual
    Modeler writes it: the '##ModelId=<quid> line above each member, Attribute VB_Ext_KEY = "RVB_UniqueId" ,"<quid>",
    the class documentation and Option Base 0, the debug code (DebugMode, Class_Initialize / Class_Terminate,
    ClassDebugID), the error handler (RaiseError) and the local superclass object of an implemented interface
    (VB-TESTS/DEV-60 gc1);
  - read_petal() / write_petal(): the model file (.mdl, Rational Rose's "Petal" text format, version 42, as Visual
    Modeler 2.0 writes it): classes, attributes, operations, associations, realizations, the class diagrams with the
    positions of the classes and the component of the project.
Quids (the ModelIds) are 12 hex digits: the seconds of the clock (8) and a counter (4), as Visual Modeler makes them."""
import os
import re
import time

TIERS = ["User Services", "Business Services", "Data Services"]
UNASSIGNED = "Unassigned"
FUNDAMENTAL = ["Boolean", "Byte", "Currency", "Date", "Decimal", "Double", "Integer", "Long", "Object", "Single",
               "String", "Variant"]
KIND_STEREO = {"Class": "Class Module", "Form": "Form", "MDIForm": "MDI Form", "Module": "Module",
               "UserControl": "User Control", "UserDocument": "User Document", "PropertyPage": "Property Page"}
STEREO_KIND = {v: k for k, v in KIND_STEREO.items()}
STEREOTYPES = ["Class Module", "Form", "MDI Form", "Module", "User Control", "User Document", "Property Page",
               "Interface", "Enum", "Data Type", "Data Class", "Control"]
OP_STEREOTYPES = ["", "Get", "Let", "Set", "Event", "Declare"]
TIER_DOC = {
    "User Services": "User services provide the visual interface for presenting information and gathering data in an "
                     "application. The user services connect the user with the application and request the business "
                     "and/or data services needed by the user to execute business tasks.",
    "Business Services": "Business services respond to requests from the user (or other business services) in order "
                         "to execute a business task. They accomplish this by requesting the data services needed and "
                         "applying formal procedures and business rules to the relevant data. This protocol insulates "
                         "the user from direct interaction with the database.",
    "Data Services": "Data services maintain, access, and update data. They also manage and satisfy requests to "
                     "manipulate data that are initiated by business services. Separating data services allows the "
                     "data structure and access mechanisms to be maintained, modified, or, if necessary, even "
                     "re-architected without affecting business or user services."}
TIER_DIAGRAM_DOC = ("A three-tiered architectural approach separates the various components of a client/server system "
                    "into three tiers of services. The user services, business and other middle tier services, and "
                    "data services are the logical tiers that collaborate in an application")

DEBUG_COMMENT = "set this to 0 to disable debug code in this class"
DEBUG_VAR_DOC = "local variable to hold the serialized class ID that was created in Class_Initialize"
SUPER_DOC = "local superclass object (generated)"
CODE_HERE = "your code goes here..."
ENTRY_DOC = "generated Entry Code"
EXIT_DOC = "generated Exit Code"
# the Class Options of the Code Generation Wizard: Instancing (the codes of the .mdl's CreatableSet), Option Compare
INSTANCING = ["Private", "PublicNotCreatable", "SingleUse", "GlobalSingleUse", "MultiUse", "GlobalMultiUse"]
CREATABLE = {"Private": 221, "PublicNotCreatable": 213, "SingleUse": 214, "GlobalSingleUse": 215, "MultiUse": 219,
             "GlobalMultiUse": 220}
COMPARE = {"None": 202, "Binary": 203, "Text": 204}
OBJECT_TYPES = {"Object"}                       # (with the classes: Set, not Let)


# ---------------------------------------------------------------------------------------------------- quids
class Quids:
    """unique ids: the seconds of the clock as 8 hex digits and a counter of 4 (Visual Modeler's quids)"""

    def __init__(self, clock=None):
        self.clock = clock or time.time
        self.t = None
        self.n = 0
        self.used = set()

    def new(self):
        t = int(self.clock()) & 0xFFFFFFFF
        if t != self.t:
            self.t, self.n = t, 0
        while True:
            q = "%08X%04X" % (self.t, self.n & 0xFFFF)
            self.n += 1
            if q not in self.used:
                self.used.add(q)
                return q

    def keep(self, q):
        if q:
            self.used.add(q.upper())
        return q


# ---------------------------------------------------------------------------------------------------- the model
class Param:
    def __init__(self, name, type_="Variant", byval=False, byref=False, optional=False, default=""):
        self.name, self.type, self.byval, self.byref = name, type_, byval, byref
        self.optional, self.default = optional, default

    def text(self):
        s = ("Optional " if self.optional else "") + ("ByVal " if self.byval else "") + ("ByRef " if self.byref else "")
        s += self.name
        if self.type:
            s += " As " + self.type
        if self.default != "":
            s += " = " + self.default
        return s

    def petal_name(self):
        return ("Optional " if self.optional else "") + ("ByVal " if self.byval else "") + \
            ("ByRef " if self.byref else "") + self.name


class _VBProps:
    """the "Visual Basic" properties of a model element (the Attribute_Set of the .mdl; VB6's Code Generation Wizard
    edits them on its Class / Property / Role / Method Options pages)"""

    def prop(self, name, default=None):
        v = self.vb.get(name, default)
        return v

    def flag(self, name, default=False):
        v = self.vb.get(name, default)
        return v if isinstance(v, bool) else str(v).upper() == "TRUE"

    def set_flag(self, name, value):
        self.vb[name] = bool(value)

    @property
    def get_op(self):
        return self.flag("GenerateGetOperation")

    @property
    def let_op(self):
        return self.flag("GenerateLetOperation")

    @property
    def set_op(self):
        return self.flag("GenerateSetOperation")

    @property
    def gen_member(self):
        return self.flag("GenerateDataMember", True)

    def has_procs(self):
        return self.get_op or self.let_op or self.set_op


class Attribute(_VBProps):
    def __init__(self, name, type_="Variant", export="Private", quid="", doc="", initial="", const=False, new=False,
                 withevents=False, subscript=""):
        self.name, self.type, self.export, self.quid, self.doc = name, type_, export, quid, doc
        self.initial, self.const, self.new, self.withevents, self.subscript = initial, const, new, withevents, subscript
        self.vb = {}

    def decl(self, in_module=False):
        if self.const:
            s = f"{self.export} Const {self.name}"
            if self.type:
                s += f" As {self.type}"
            return s + f" = {self.initial or '0'}"
        s = f"{self.export} " + ("WithEvents " if self.withevents else "") + self.name + self.subscript
        s += " As " + ("New " if self.new else "") + (self.type or "Variant")
        return s

    def label(self):
        return f"{self.name} : {self.type}" if self.type else self.name


class Operation(_VBProps):
    def __init__(self, name, params=None, result="", stereotype="", export="Public", quid="", doc="", lib="",
                 alias="", static=False):
        self.name, self.params, self.result, self.stereotype = name, params or [], result, stereotype
        self.export, self.quid, self.doc, self.lib, self.alias, self.static = export, quid, doc, lib, alias, static
        self.vb = {}

    @property
    def entry_code(self):
        return _text(self.vb.get("EntryCode", "")).strip("\n")

    @property
    def exit_code(self):
        return _text(self.vb.get("ExitCode", "")).strip("\n")

    @property
    def keyword(self):
        st = self.stereotype
        if st in ("Get", "Let", "Set"):
            return "Property " + st
        if st == "Event":
            return "Event"
        return "Function" if self.result else "Sub"

    def signature(self):
        ps = ", ".join(p.text() for p in self.params)
        if self.stereotype == "Event":
            return f"Event {self.name}({ps})"
        if self.stereotype == "Declare":
            kw = "Function" if self.result else "Sub"
            s = f"{self.export} Declare {kw} {self.name} Lib \"{self.lib}\""
            if self.alias:
                s += f" Alias \"{self.alias}\""
            s += f" ({ps})"
            return s + (f" As {self.result}" if self.result else "")
        kw = self.keyword
        s = f"{self.export} " + ("Static " if self.static else "") + f"{kw} {self.name}({ps})"
        if self.result and kw in ("Function", "Property Get"):
            s += f" As {self.result}"
        return s

    def label(self):
        st = f"<<{self.stereotype}>> " if self.stereotype else ""
        return f"{st}{self.name}()"


def card_bounds(card):
    """the multiplicity of a role ("1", "0..1", "0..n", "1..*", "0..5"): (lower, upper) with None for n / *"""
    s = str(card or "").strip()
    if not s:
        return None, 1
    lo, _, hi = s.partition("..")
    hi = hi or lo
    up = None if hi.strip().lower() in ("n", "*") else (int(hi) if hi.strip().isdigit() else 1)
    return (int(lo) if lo.strip().isdigit() else 0), up


class Role(_VBProps):
    """an association role: the class (client) has the other (supplier) under the name of the role"""

    def __init__(self, name, supplier, export="Public", quid="", doc="", assoc_quid="", other_quid="", new=False,
                 withevents=False):
        self.name, self.supplier, self.export, self.quid, self.doc = name, supplier, export, quid, doc
        self.assoc_quid, self.other_quid, self.new, self.withevents = assoc_quid, other_quid, new, withevents
        self.vb = {}
        self.card = ""                          # the multiplicity at the supplier ("0..n", "1", "0..5")
        self.subscript = ""

    def many(self):
        return card_bounds(self.card)[1] is None

    def bound(self):
        """the upper bound of a multiplicity more than 1 and not n (an array of the role), or None"""
        up = card_bounds(self.card)[1]
        return up if up is not None and up > 1 else None

    def type_in(self, model):
        """the type of the role's variable: the supplier, or its collection class for a multiplicity of n"""
        if self.many():
            sup = model.cls(self.supplier) if model is not None else None
            return (sup.collection_class() if sup is not None else "") or "Collection"
        return self.supplier

    def decl(self, model=None):
        sub = self.subscript or (f"({self.bound()})" if self.bound() else "")
        return f"{self.export} " + ("WithEvents " if self.withevents else "") + \
            f"{self.name}{sub} As " + ("New " if self.new else "") + self.type_in(model)


class ModelClass(_VBProps):
    def __init__(self, name, stereotype="Class Module", package=UNASSIGNED, quid="", doc=""):
        self.name, self.stereotype, self.package, self.quid, self.doc = name, stereotype, package, quid, doc
        self.attributes, self.operations, self.roles, self.implements = [], [], [], []
        self.impl_quids = {}                    # interface -> the quid of the realization
        self.pos = None                         # (x, y) of the centre on the class diagram (Rose units)
        self.component = ""                     # the component (project) it is generated into
        self.file = ""                          # the file of the project (as the .vbp has it)
        self.controls = []                      # the controls of a form: (name, type, quids...) of the .mdl
        self.vb = {"OptionExplicit": True}      # the Class Options (OptionBase, OptionCompare, Creatable ...)
        self.no_stereo = False                  # (a collection class VB6 generated has no stereotype in the .mdl)

    def option_base(self):
        return str(self.vb.get("OptionBase", "0") or "0")

    def option_compare(self):
        v = self.vb.get("OptionCompare")
        code = v[1] if isinstance(v, tuple) and len(v) > 1 else v
        return {203: "Binary", 204: "Text"}.get(code) if isinstance(code, int) else \
            (code if code in ("Binary", "Text") else None)

    def instancing(self):
        v = self.vb.get("Creatable")
        code = v[1] if isinstance(v, tuple) and len(v) > 1 else v
        return {c: n for n, c in CREATABLE.items()}.get(code, code if code in CREATABLE else "Private")

    def collection_class(self):
        return str(self.vb.get("CollectionClass", "Collection") or "Collection")

    def members(self):
        return list(self.attributes) + list(self.roles) + list(self.operations)

    def attribute(self, name):
        return next((a for a in self.attributes if a.name.lower() == name.lower()), None)

    def role(self, name):
        return next((r for r in self.roles if r.name.lower() == name.lower()), None)

    def operation(self, name, stereotype=None):
        return next((o for o in self.operations if o.name.lower() == name.lower() and
                     (stereotype is None or o.stereotype == stereotype)), None)

    def member_names(self):
        """the members as VB6's wizard counts them: a Property Get / Let pair is one"""
        seen = []
        for m in self.members():
            if m.name.lower() not in [s.lower() for s in seen]:
                seen.append(m.name)
        return seen


class Model:
    def __init__(self):
        self.classes = []
        self.packages = list(TIERS)
        self.component = None                   # {"name", "type" (EXE / DLL), "quid", "file"}
        self.path = None
        self.dirty = False
        self.quids = Quids()
        self.quid = self.quids.new()            # the quids of the views and packages
        self.pkg_quids = {p: self.quids.new() for p in TIERS + [UNASSIGNED]}
        self.tier_left = {}                     # the left edges of the tiers a .mdl gave (its TierViews)
        self.properties_text = None             # the "properties" of a .mdl read (Rose's tool properties), as it was

    def cls(self, name):
        return next((c for c in self.classes if c.name.lower() == name.lower()), None)

    def add_class(self, c):
        if not c.quid:
            c.quid = self.quids.new()
        else:
            self.quids.keep(c.quid)
        self.classes.append(c)
        if c.package not in self.packages:
            self.packages.append(c.package)
        self.dirty = True
        return c

    def remove_class(self, name):
        c = self.cls(name)
        if c is None:
            return
        self.classes.remove(c)
        for o in self.classes:
            o.roles = [r for r in o.roles if r.supplier.lower() != name.lower()]
            o.implements = [i for i in o.implements if i.lower() != name.lower()]
        self.dirty = True

    def package_classes(self, package):
        return [c for c in self.classes if c.package == package]

    def associations(self):
        """[(client, role)] - the roles whose supplier is a class of the model"""
        return [(c, r) for c in self.classes for r in c.roles if self.cls(r.supplier) is not None]

    def realizations(self):
        return [(c, i) for c in self.classes for i in c.implements if self.cls(i) is not None]


# ---------------------------------------------------------------------------------------------------- reading code
_DECL_VAR = re.compile(r"^(Public|Private|Dim|Global|Friend)\s+(?!Sub\b|Function\b|Property\b|Declare\b|Event\b|"
                       r"Const\b|Enum\b|Type\b)(.*)$", re.I)
_PROC = re.compile(r"^(?:(Public|Private|Friend)\s+)?(Static\s+)?(Sub|Function|Property\s+Get|Property\s+Let|"
                   r"Property\s+Set)\s+([A-Za-z_]\w*)\s*(?:\((.*)\))?\s*(?:As\s+(.+))?$", re.I)
_EVENT = re.compile(r"^(?:(Public)\s+)?Event\s+([A-Za-z_]\w*)\s*(?:\((.*)\))?\s*$", re.I)
_CONST = re.compile(r"^(?:(Public|Private|Global)\s+)?Const\s+(.*)$", re.I)
_DECLARE = re.compile(r"^(?:(Public|Private)\s+)?Declare\s+(Sub|Function)\s+([A-Za-z_]\w*)\s+Lib\s+\"([^\"]*)\"\s*"
                      r"(?:Alias\s+\"([^\"]*)\"\s*)?(?:\((.*)\))?\s*(?:As\s+(.+))?$", re.I)
_IMPL = re.compile(r"^Implements\s+([A-Za-z_][\w.]*)\s*$", re.I)
_END = re.compile(r"^End\s+(Sub|Function|Property|Type|Enum)\b", re.I)
_TYPE = re.compile(r"^(?:(Public|Private)\s+)?(Type|Enum)\s+([A-Za-z_]\w*)", re.I)
MODELID = re.compile(r"^\s*'##ModelId=([0-9A-Fa-f]+)\s*$")
EXT_KEY = re.compile(r'^Attribute\s+VB_Ext_KEY\s*=\s*"RVB_UniqueId"\s*,\s*"([0-9A-Fa-f]+)"', re.I)


def strip_comment(s):
    """the code of a line without its comment (strings kept)"""
    out, q = [], False
    for ch in s:
        if ch == '"':
            q = not q
        elif ch == "'" and not q:
            break
        out.append(ch)
    t = "".join(out).rstrip()
    if re.match(r"^\s*Rem(\s|$)", t, re.I):
        return ""
    return t


def split_params(s):
    """the parameters of a declaration: [Param]"""
    if not s or not s.strip():
        return []
    parts, depth, cur, q = [], 0, [], False
    for ch in s:
        if ch == '"':
            q = not q
        if not q and ch == "(":
            depth += 1
        elif not q and ch == ")":
            depth -= 1
        if ch == "," and depth == 0 and not q:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    parts.append("".join(cur))
    out = []
    for p in parts:
        p = p.strip()
        if not p:
            continue
        default = ""
        if "=" in p:
            p, default = [x.strip() for x in p.split("=", 1)]
        words = p.split()
        optional = byval = byref = False
        while words and words[0].lower() in ("optional", "byval", "byref", "paramarray"):
            w = words.pop(0).lower()
            optional |= w == "optional"
            byval |= w == "byval"
            byref |= w == "byref"
        rest = " ".join(words)
        m = re.match(r"^([A-Za-z_]\w*[\$%&!#@]?(?:\(\))?)\s*(?:As\s+(.+))?$", rest, re.I)
        if m:
            out.append(Param(m.group(1), (m.group(2) or "").strip(), byval, byref, optional, default))
    return out


class Decl:
    """a declaration at the level of the module: its lines [start, end) (the first one: the declaration)"""

    def __init__(self, kind, name, start, end, **kw):
        self.kind, self.name, self.start, self.end = kind, name, start, end
        self.quid = ""                          # its '##ModelId line, if there is one
        self.mid_line = None                    # the index of that line
        self.doc = ""
        self.__dict__.update(kw)


def logical_lines(lines):
    """[(first physical index, last physical index, joined text)] with the line continuations joined"""
    out, i = [], 0
    while i < len(lines):
        start, text = i, lines[i]
        while strip_comment(text).endswith(" _") or strip_comment(text) == "_" and i + 1 < len(lines):
            i += 1
            if i >= len(lines):
                break
            text = strip_comment(text)[:-1] + " " + lines[i].strip()
        out.append((start, i, text))
        i += 1
    return out


def parse_code(lines):
    """the declarations of a module's code (the lines after its Attribute lines): [Decl]"""
    decls = []
    depth = None                                # the procedure / Type / Enum we are in
    cur = None
    for start, last, text in logical_lines(lines):
        code = strip_comment(text).strip()
        if depth is not None:
            if _END.match(code) and _END.match(code).group(1).lower() == depth:
                cur.end = last + 1
                depth = None
            continue
        if not code or code.startswith("#") or code.lower().startswith("option ") or code.lower().startswith("attribute "):
            continue
        m = _PROC.match(code)
        if m and not code.lower().startswith(("declare", "public declare", "private declare")):
            kw = re.sub(r"\s+", " ", m.group(3)).title()
            st = {"Property Get": "Get", "Property Let": "Let", "Property Set": "Set"}.get(kw, "")
            cur = Decl("proc", m.group(4), start, last + 1, export=(m.group(1) or "Public").title(), stereotype=st,
                       params=split_params(m.group(5) or ""), result=(m.group(6) or "").strip(),
                       static=bool(m.group(2)), keyword=kw)
            decls.append(cur)
            depth = kw.split()[0].lower()
            continue
        m = _TYPE.match(code)
        if m:
            cur = Decl(m.group(2).lower(), m.group(3), start, last + 1, export=(m.group(1) or "Public").title())
            decls.append(cur)
            depth = m.group(2).lower()
            continue
        m = _DECLARE.match(code)
        if m:
            decls.append(Decl("declare", m.group(3), start, last + 1, export=(m.group(1) or "Public").title(),
                              lib=m.group(4), alias=m.group(5) or "", params=split_params(m.group(6) or ""),
                              result=(m.group(7) or "").strip()))
            continue
        m = _EVENT.match(code)
        if m:
            decls.append(Decl("event", m.group(2), start, last + 1, export="Public",
                              params=split_params(m.group(3) or "")))
            continue
        m = _IMPL.match(code)
        if m:
            decls.append(Decl("implements", m.group(1), start, last + 1))
            continue
        m = _CONST.match(code)
        if m:
            export = (m.group(1) or "Private").title()
            export = "Public" if export == "Global" else export
            for part in _split_top(m.group(2)):
                mm = re.match(r"^([A-Za-z_]\w*)\s*(?:As\s+([\w.]+))?\s*=\s*(.*)$", part.strip(), re.I)
                if mm:
                    decls.append(Decl("const", mm.group(1), start, last + 1, export=export,
                                      type=mm.group(2) or "", initial=mm.group(3).strip()))
            continue
        m = _DECL_VAR.match(code)
        if m:
            export = m.group(1).title()
            export = {"Dim": "Private", "Global": "Public"}.get(export, export)
            for part in _split_top(m.group(2)):
                mm = re.match(r"^(WithEvents\s+)?([A-Za-z_]\w*)\s*(\([^)]*\))?\s*(?:As\s+(New\s+)?([\w.]+)"
                              r"(\s*\*\s*\d+)?)?\s*$", part.strip(), re.I)
                if mm:
                    decls.append(Decl("var", mm.group(2), start, last + 1, export=export,
                                      type=(mm.group(5) or "Variant") + (mm.group(6) or "").replace(" ", ""),
                                      new=bool(mm.group(4)), withevents=bool(mm.group(1)),
                                      subscript=mm.group(3) or ""))
            continue
    # the '##ModelId lines and the comments just above each declaration
    for d in decls:
        i = d.start - 1
        if i >= 0:
            m = MODELID.match(lines[i])
            if m:
                d.quid, d.mid_line = m.group(1).upper(), i
                i -= 1
        doc = []
        while i >= 0 and lines[i].strip().startswith("'") and not MODELID.match(lines[i]):
            doc.insert(0, lines[i].strip()[1:])
            i -= 1
        if doc and (i < 0 or not lines[i].strip() or True):
            d.doc = "\n".join(doc)
    return decls


def _split_top(s):
    parts, depth, cur, q = [], 0, [], False
    for ch in s:
        if ch == '"':
            q = not q
        if not q and ch == "(":
            depth += 1
        elif not q and ch == ")":
            depth -= 1
        if ch == "," and depth == 0 and not q:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    parts.append("".join(cur))
    return [p for p in parts if p.strip()]


def module_ext_key(module):
    """the RVB_UniqueId of a module (its Attribute VB_Ext_KEY line), or ''"""
    sf = getattr(module, "sf", None)
    for n, v, raw in (sf.attributes if sf is not None else []):
        m = EXT_KEY.match(raw.strip())
        if m:
            return m.group(1).upper()
    return ""


def module_stereotype(module):
    kind = getattr(module, "display_kind", module.kind)
    return KIND_STEREO.get(kind, KIND_STEREO.get(module.kind, "Class Module"))


# ---------------------------------------------------------------------------------------------------- reverse engineering
def reverse(project, model=None, assign=None, items=None):
    """the model of a project's modules (the Reverse Engineering Wizard): (model, log lines, summary lines);
    assign: {module name: package}; items: the module names to read (default: forms, modules, classes ...)"""
    model = model or Model()
    assign = assign or {}
    log = ["Reverse Engineering for LinBASIC Studio"]
    summary = ["The following project items were reverse engineered:"]
    mods = [m for m in project.modules if m.kind in KIND_STEREO and (items is None or m.name in items)]
    if model.component is None:
        model.component = {"name": project.name, "type": "DLL" if project.ptype in ("OleDll", "Control") else "EXE",
                           "quid": model.quids.new(), "file": os.path.basename(project.path or project.name + ".vbp")}
    names = {m.name.lower() for m in project.modules if m.kind in KIND_STEREO}
    for m in mods:
        pkg = assign.get(m.name)
        old = model.cls(m.name)
        if pkg is None:
            pkg = old.package if old is not None and old.package != UNASSIGNED else None
        if pkg is None:
            log.append(f"Warning: Project item '{m.name}' is not assigned to any logical package; assigning to "
                       f"{UNASSIGNED}")
            pkg = UNASSIGNED
    for m in mods:
        log.append(f"Analyzing {m.name}")
        stereo = module_stereotype(m)
        c = model.cls(m.name)
        pkg = assign.get(m.name) or (c.package if c is not None and c.package != UNASSIGNED else UNASSIGNED)
        quid = module_ext_key(m) or (c.quid if c is not None else "")
        pos = c.pos if c is not None else None
        old_controls = {k[0].lower(): k for k in (c.controls if c is not None else [])}
        if c is not None:
            model.classes.remove(c)
        c = ModelClass(m.name, stereo, pkg, model.quids.keep(quid) or model.quids.new())
        c.pos = pos
        root = getattr(getattr(m, "sf", None), "root", None)
        if stereo == "Form" and root is not None:   # (VB6: an association "Contained Control" for each control)
            seen = set()
            for ctl in list(root.walk())[1:]:
                if ctl.name.lower() in seen:
                    continue                    # (a control array: once)
                seen.add(ctl.name.lower())
                o = old_controls.get(ctl.name.lower())
                c.controls.append((ctl.name, ctl.type_name) + (tuple(o[2:]) if o else ("", "", "")))
        c.component = project.name
        c.file = m.rel
        lines = m.code_text().replace("\r\n", "\n").split("\n")
        c.doc = class_doc(lines)
        for d in parse_code(lines):
            q = model.quids.keep(d.quid) if d.quid else model.quids.new()
            doc = d.doc
            if d.kind == "implements":
                c.implements.append(d.name)
                c.impl_quids[d.name] = model.quids.new()
            elif d.kind in ("var", "const"):
                if d.kind == "var" and d.type.lower() in names and d.type.lower() != m.name.lower():
                    c.roles.append(Role(d.name, _proper(project, d.type), d.export, q, doc,
                                        model.quids.new(), model.quids.new(), d.new, d.withevents))
                else:
                    c.attributes.append(Attribute(d.name, d.type if d.kind == "var" else d.type, d.export, q, doc,
                                                  getattr(d, "initial", ""), d.kind == "const", getattr(d, "new", False),
                                                  getattr(d, "withevents", False), getattr(d, "subscript", "")))
            elif d.kind == "event":
                c.operations.append(Operation(d.name, d.params, "", "Event", "Public", q, doc))
            elif d.kind == "declare":
                c.operations.append(Operation(d.name, d.params, d.result, "Declare", d.export, q, doc, d.lib, d.alias))
            elif d.kind == "proc":
                c.operations.append(Operation(d.name, d.params, d.result, d.stereotype, d.export, q, doc,
                                              static=d.static))
        model.classes.append(c)
        if pkg not in model.packages:
            model.packages.append(pkg)
        kind = {"Class Module": "Class Module", "Form": "Form", "Module": "Module"}.get(stereo, stereo)
        summary.append(f"{kind} {m.name}")
    log.append("Reverse Engineering end")
    model.dirty = True
    return model, log, summary


def _proper(project, name):
    m = next((x for x in project.modules if x.name.lower() == name.lower()), None)
    return m.name if m is not None else name


def class_doc(lines):
    """the documentation of a class: the comment lines at the top of its code (Visual Modeler writes it there)"""
    doc = []
    for ln in lines:
        s = ln.strip()
        if s.startswith("'") and not MODELID.match(s):
            doc.append(s[1:])
            continue
        break
    return "\n".join(doc).strip()


def estimate(model, names):
    """the Finish page of the Reverse Engineering Wizard: the members of each item and the time (VB6's texts)"""
    out, total = [], 0
    for n in names:
        c = model.cls(n) if model is not None else None
        k = len(c.member_names()) if c is not None else 0
        total += k
        out.append(f"{n},  {k} members. Estimated to less than one minute.")
    minutes = max(1, -(-total * 10 // 60))
    out.append("")
    out.append(f"A total of {len(names)} classes containing {total} members will be reverse engineered.")
    out.append(f"The estimated time to do this is {minutes} minutes. The time may vary depending on your hardware "
               "configuration.")
    return out


# ---------------------------------------------------------------------------------------------------- code generation
class GenOptions:
    def __init__(self, debug=True, err=True, comments=True, collections=True, save=True):
        self.debug, self.err, self.comments, self.collections, self.save = debug, err, comments, collections, save


def _doc_lines(doc, indent=""):
    return [indent + "'" + ln for ln in doc.replace("\r\n", "\n").split("\n")] if doc else []


def debug_terminate(quid):
    return [f"'##ModelId={quid}", "Private Sub Class_Terminate()", "    #If DebugMode Then",
            "    'the class is being destroyed",
            "    Debug.Print \"'\" & TypeName(Me) & \"' instance \" & CStr(mlClassDebugID) & \" is terminating\"",
            "    #End If", "End Sub"]


def debug_initialize(quid):
    return [f"'##ModelId={quid}", "Private Sub Class_Initialize()", "    #If DebugMode Then",
            "        'get the next available class ID, and print out",
            "        'that the class was created successfully",
            "        mlClassDebugID = GetNextClassDebugID()",
            "        Debug.Print \"'\" & TypeName(Me) & \"' instance \" & CStr(mlClassDebugID) & \" created\"",
            "    #End If", "End Sub"]


def op_body(cls, op, opts):
    """the lines of a new operation (after its '##ModelId line), as VB6's Visual Modeler writes them (VB-TESTS/DEV-60b
    g1..g4): with its Entry / Exit Code (Method Options) the code and no error handler; else with Err.Raise the
    handler (the label <name>[Get|Let|Set]Err, the source "<class>:<name> Method" or "... Property Get"), "your code
    goes here..." only with the comments too; without Err.Raise an empty procedure"""
    kw = op.keyword
    if op.stereotype in ("Event", "Declare"):
        return [op.signature()]
    end = {"Sub": "End Sub", "Function": "End Function"}.get(kw, "End Property")
    exit_ = {"Sub": "Exit Sub", "Function": "Exit Function"}.get(kw, "Exit Property")
    what = "Method" if kw in ("Sub", "Function") else kw
    out = [op.signature()]
    entry, exit_code = op.entry_code, op.exit_code
    if entry or exit_code:
        if entry:
            out += ([f"'{ENTRY_DOC}"] if opts.comments else []) + entry.split("\n") + [""]
        if opts.comments:
            out += [f"'{CODE_HERE}", ""]
        if exit_code:
            out += ([f"'{EXIT_DOC}"] if opts.comments else []) + exit_code.split("\n")
        while out[-1] == "" and len(out) > 1:
            out.pop()
    elif opts.err:
        label = op.name + (op.stereotype if op.stereotype in ("Get", "Let", "Set") else "") + "Err"
        out += [f"    On Error GoTo {label}", ""] + ([f"    '{CODE_HERE}", ""] if opts.comments else []) + \
            [f"    {exit_}", f"{label}:", f"    Call RaiseError(MyUnhandledError, \"{cls.name}:{op.name} {what}\")"]
    return out + [end]


def is_object_type(model, type_):
    """a type whose Property procedure is Set (an object: Object, a class of the model, any other not fundamental)"""
    t = (type_ or "Variant").strip()
    return t in OBJECT_TYPES or t.split(".")[-1] not in FUNDAMENTAL


def member_type(model, member):
    return member.type_in(model) if isinstance(member, Role) else (member.type or "Variant")


def prop_procs(model, member, name=None, flags=None):
    """the Property Get / Set / Let of an attribute or a role whose Property / Role Options ask for them (VB6 DEV-60b
    g1: the data member m<Name>; a Get of a fundamental type with Let and three spaces, a blank line more after the
    Get of a fundamental type and of a role): [(stereotype, lines)]"""
    name = name or member.name
    get_op, let_op, set_op = flags or (member.get_op, member.let_op, member.set_op)
    data = "m" + name
    t = member_type(model, member)
    is_role = isinstance(member, Role)
    obj = is_object_type(model, t)
    out = []
    if get_op:
        body = f"    Set {name} = {data}" if obj else f"   Let {name} = {data}"
        extra = [""] if (is_role or not obj) else []
        out.append(("Get", [f"Public Property Get {name}() As {t}", body, "End Property"] + extra))
    if set_op and obj:
        out.append(("Set", [f"Public Property Set {name}(ByVal Value As {t})", f"    Set {data} = Value",
                            "End Property"]))
    if let_op and not obj:
        out.append(("Let", [f"Public Property Let {name}(ByVal Value As {t})", f"    Let {data} = Value",
                            "End Property"]))
    return out


def by_type(members, type_of):
    """VB6's lists of the Property / Role / Method Options (and the order of the generated procedures): by type"""
    return sorted(members, key=lambda m: (type_of(m) or "").lower())


def apply_procs(model, cls, log=None):
    """the attributes and roles with Property procedures (Property / Role Options), as VB6's generation leaves the
    model: the data member renamed m<Name>, Private, the options off (DataMemberName "$relationship"), the procedures
    added (Let / Set before Get, in the order of the members), the warning of VB6's log.
    -> [[(stereotype, Operation, lines)]] in the order of the code (the attributes, then the roles, each by type)"""
    q = model.quids if model is not None else Quids()
    done = []
    for members in (cls.attributes, cls.roles):
        for m in members:
            if not m.has_procs():
                continue
            old = m.name
            procs = prop_procs(model, m)
            m.name = "m" + old
            m.export = "Private"
            if isinstance(m, Role):
                m.label = m.name
            for k in ("GenerateGetOperation", "GenerateLetOperation", "GenerateSetOperation"):
                m.vb[k] = False
            m.vb["DataMemberName"] = "$relationship"
            if log is not None:
                log.append(f"Warning: Name of property ' {old} ' changed to ' {m.name} '. Model updated.")
            t = member_type(model, m)
            ops = {}
            for st, _lines in sorted(procs, key=lambda p: p[0] == "Get"):     # (the model: Let / Set, then Get)
                o = Operation(old, [] if st == "Get" else [Param("Value", t, byval=True)], t if st == "Get" else "",
                              st, "Public", q.new())
                cls.operations.append(o)
                ops[st] = o
            done.append((m, t, [(st, ops[st], lines) for st, lines in procs]))
    attrs = by_type([d for d in done if not isinstance(d[0], Role)], lambda d: d[1])
    roles = by_type([d for d in done if isinstance(d[0], Role)], lambda d: d[0].supplier)
    return [d[2] for d in attrs + roles]


def _public_arrays(cls, log):
    """VB6: a Public array in a class is made Private (with its warning)"""
    if cls.stereotype == "Module":
        return
    for m in list(cls.attributes) + list(cls.roles):
        arr = bool(getattr(m, "subscript", "")) or (isinstance(m, Role) and m.bound())
        if arr and m.export == "Public" and not getattr(m, "const", False):
            m.export = "Private"
            if log is not None:
                log.append(f"Warning: Public arrays only allowed in Modules. Export control for property ' {m.name} ' "
                           "set to Private. Model updated.")


def interface_ops(model, iface):
    c = model.cls(iface) if model is not None else None
    if c is None:
        return []
    return [o for o in c.operations if o.export == "Public" and o.stereotype not in ("Event", "Declare")]


def impl_body(iface, op):
    args = ", ".join(p.name for p in op.params)
    obj = f"m{iface}Object"
    kw = op.keyword
    st = op.stereotype
    sig = Operation(f"{iface}_{op.name}", op.params, op.result, st, "Private").signature()
    end = {"Sub": "End Sub", "Function": "End Function"}.get(kw, "End Property")
    if kw == "Sub":
        body = f"    {obj}.{op.name}" + (f" {args}" if args else "")
    elif kw == "Function":
        body = f"    {iface}_{op.name} = {obj}.{op.name}" + (f"({args})" if args else "")
    elif st == "Get":
        body = f"    {iface}_{op.name} = {obj}.{op.name}" + (f"({args})" if args else "")
    else:
        val = op.params[-1].name if op.params else "vData"
        body = f"    {obj}.{op.name} = {val}"
    return [sig, body, end]


def class_head(cls, opts):
    """the top of a new class: its documentation (an empty one "'" with the debug code), its Options of the Class
    Options page, Implements, then one blank line (two after Implements) - VB6 DEV-60b g1..g4, DEV-60 gc1"""
    out = ["'" + ln for ln in cls.doc.split("\n")] if cls.doc else (["'"] if opts.debug else [])
    if cls.option_compare():
        out.append(f"Option Compare {cls.option_compare()}")
    out.append(f"Option Base {cls.option_base()}")
    if cls.flag("OptionExplicit", True):
        out.append("Option Explicit")
    out += [f"Implements {i}" for i in cls.implements]
    return out + [""] + ([""] if cls.implements else [])


def new_class_code(model, cls, opts, log=None):
    """the code of a class the model has and the project not (after its Attribute lines), as VB6's Visual Modeler
    writes a new class (DEV-60 gc1 CProduct.cls, DEV-60b g1..g4 CItem.cls / CBasket.cls): the head, the debug
    variable, the attributes, the roles, the events, the local superclass objects, Class_Terminate / Class_Initialize
    (the debug ones, or empty ones of GenerateTermination / GenerateInitialization), the operations, the implemented
    interfaces, ClassDebugID, then the Property procedures of the attributes / roles that ask for them"""
    is_class = cls.stereotype == "Class Module"
    procs = apply_procs(model, cls, log)
    _public_arrays(cls, log)
    out = class_head(cls, opts)
    if opts.debug and is_class:
        q = _member_quid(model, cls, "mlClassDebugID", "attr")
        out += [f"'{DEBUG_COMMENT}", "#Const DebugMode = 1", "#If DebugMode Then", f"    '{DEBUG_VAR_DOC}",
                f"    '##ModelId={q}", "    Private mlClassDebugID As Long", "#End If", ""]
    for a in cls.attributes:
        if a.name == "mlClassDebugID" or (a.name.startswith("m") and a.name.endswith("Object") and
                                           a.type in cls.implements) or not a.gen_member:
            continue
        out += _doc_lines(a.doc) + [f"'##ModelId={a.quid}", a.decl(), ""]
    for r in cls.roles:
        if r.gen_member:
            out += _doc_lines(r.doc) + [f"'##ModelId={r.quid}", r.decl(model), ""]
    for o in cls.operations:
        if o.stereotype == "Event":
            out += _doc_lines(o.doc) + [f"'##ModelId={o.quid}", o.signature(), ""]
    for i in cls.implements:
        q = _member_quid(model, cls, f"m{i}Object", "attr")
        out += [f"'{SUPER_DOC}", f"'##ModelId={q}", f"Private m{i}Object As New {i}", ""]
    if is_class:
        for n, dbg, want in (("Class_Terminate", debug_terminate, cls.flag("GenerateTermination")),
                             ("Class_Initialize", debug_initialize, cls.flag("GenerateInitialization"))):
            if cls.operation(n) is not None:
                continue
            q = _member_quid(model, cls, n, "op")
            if opts.debug:
                out += dbg(q) + [""]
            elif want:
                out += [f"'##ModelId={q}", f"Private Sub {n}()", "End Sub", ""]
                o = Operation(n, [], "", "", "Private", q)
                o.generated_debug = True
                cls.operations.append(o)
    impl_names = {f"{i}_{o.name}".lower() for i in cls.implements for o in interface_ops(model, i)}
    made = {id(o) for p in procs for _st, o, _ln in p}
    for o in cls.operations:
        if o.name in ("Class_Initialize", "Class_Terminate") and is_class and _is_debug_op(o):
            continue
        if o.name.lower() in impl_names or (o.name == "ClassDebugID" and opts.debug) or o.stereotype == "Event" or \
                id(o) in made:
            continue
        out += _doc_lines(o.doc) + [f"'##ModelId={o.quid}"] + op_body(cls, o, opts) + [""]
    for i in cls.implements:
        for o in interface_ops(model, i):
            q = _member_quid(model, cls, f"{i}_{o.name}", "op")
            out += [f"'##ModelId={q}"] + impl_body(i, o) + [""]
    if opts.debug and is_class:
        q = _member_quid(model, cls, "ClassDebugID", "op")
        out += ["#If DebugMode Then", f"    '##ModelId={q}", "    Public Property Get ClassDebugID() As Long",
                "        'if we are in debug mode, surface this property that consumers can query",
                "        ClassDebugID = mlClassDebugID", "    End Property", "#End If", ""]
    for p in procs:
        for _st, o, lines in p:
            out += [f"'##ModelId={o.quid}"] + lines + [""]
    while out and out[-1] == "":
        out.pop()
    _add_generated_members(model, cls, opts)
    return out


# the collection class VB6's Code Generation Wizard makes for a class whose Class Options name one that does not exist
# ("Generate new collection classes"; VB-TESTS/DEV-60b g1 CItems.cls: the code VB6 generated for our oracle model)
COLL_DOC = "Collection class {} (generated)"
COLL_MEMBERS = [
    ("mCol", "attr", ["local variable to hold collection"]),
    ("Item", "Get", ["used when referencing an element in the collection",
                     "vntIndexKey contains either the Index or Key, which is why", "it is declared as a Variant",
                     "Syntax: Set foo = x.Item(xyz) or Set foo = x.Item(5)"]),
    ("Remove", "", ["used when removing an element from the collection",
                    "vntIndexKey contains either the Index or Key, which is why", "it is declared as a Variant",
                    "Syntax: x.Remove"]),
    ("Add", "", ["used when adding a new item to the collection.", "Syntax: x.Add xyz"]),
    ("Count", "Get", ["used when retrieving the number of elements in the collection.", "Syntax: Debug.Print x.Count"]),
    ("NewEnum", "Get", ["this property allows you to enumerate", "this collection with the For...Each syntax"]),
    ("Class_Initialize", "", ["creates the collection when this class is created"]),
    ("Class_Terminate", "", ["destroys collection when this class is terminated"])]


def collection_class(model, name, item, component=""):
    """the model class of a new collection class <name> of <item> (VB6 DEV-60b g1 Shop1.mdl: no stereotype, the
    members in reverse order, an association to the item with the role "Collection" that generates no member)"""
    q = model.quids
    c = ModelClass(name, "Class Module", item.package, q.new(), COLL_DOC.format(name))
    c.no_stereo = True
    c.vb = {}
    c.component = component or item.component
    ops = {"Item": Operation("Item", [Param("vntIndexKey", "Variant")], item.name, "Get"),
           "Remove": Operation("Remove", [Param("vntIndexKey", "Variant")]),
           "Add": Operation("Add", [Param("Item", item.name), Param("Key", "String", optional=True),
                                    Param("Before", "Variant", optional=True), Param("After", "Variant", optional=True)]),
           "Count": Operation("Count", [], "Long", "Get"), "NewEnum": Operation("NewEnum", [], "IUnknown", "Get"),
           "Class_Initialize": Operation("Class_Initialize", export="Private"),
           "Class_Terminate": Operation("Class_Terminate", export="Private")}
    quids = {}
    for n, kind, doc in reversed(COLL_MEMBERS):            # (VB6 makes them from the last one)
        quids[n] = q.new()
        if kind == "attr":
            c.attributes.append(Attribute("mCol", "Collection", "Private", quids[n], doc[0]))
        else:
            o = ops[n]
            o.quid, o.doc = quids[n], "\n".join(doc)
            c.operations.append(o)
    r = Role("Collection", item.name, "Private", q.new(), "", q.new(), q.new())
    r.vb = {"GenerateDataMember": False}
    r.card = "0..*"
    c.roles.append(r)
    model.add_class(c)
    return c


def collection_class_code(c, item):
    """the code of a collection class (after its Attribute lines), VB6's lines (DEV-60b g1 CItems.cls)"""
    body = {
        "mCol": ["Private mCol As Collection"],
        "Item": [f"Public Property Get Item(vntIndexKey As Variant) As {item}", "Attribute Item.VB_UserMemId = 0",
                 "   Set Item = mCol(vntIndexKey)", "End Property"],
        "Remove": ["Public Sub Remove(vntIndexKey As Variant)", "   mCol.Remove vntIndexKey", "End Sub"],
        "Add": [f"Public Sub Add(Item As {item}, Optional Key As String, Optional Before As Variant, "
                "Optional After As Variant)", "    If IsMissing(Key) Then", "        mCol.Add Item", "    Else",
                "        mCol.Add Item, Key", "    End If", "", "End Sub"],
        "Count": ["Public Property Get Count() As Long", "   Count = mCol.Count", "End Property"],
        "NewEnum": ["Public Property Get NewEnum() As IUnknown", "Attribute NewEnum.VB_UserMemId = -4",
                    "   Set NewEnum = mCol.[_NewEnum]", "End Property"],
        "Class_Initialize": ["Private Sub Class_Initialize()", "   Set mCol = New Collection", "End Sub"],
        "Class_Terminate": ["Private Sub Class_Terminate()", "   Set mCol = Nothing", "End Sub"]}
    out = [f"'{c.doc}", "", ""]
    for n, kind, doc in COLL_MEMBERS:
        m = c.attribute(n) if kind == "attr" else c.operation(n)
        out += ["'" + d for d in doc] + [f"'##ModelId={m.quid if m is not None else ''}"] + body[n] + [""]
    while out and out[-1] == "":
        out.pop()
    return out


def _is_debug_op(o):
    return getattr(o, "generated_debug", False)


def _member_quid(model, cls, name, what):
    """the quid of a member the generation adds (kept in the model, so a second generation finds it again)"""
    m = cls.attribute(name) if what == "attr" else cls.operation(name)
    if m is not None:
        return m.quid
    gq = cls.__dict__.setdefault("_gen_quids", {})
    if name not in gq:                          # (the same quid for the code and for the member the model gets)
        gq[name] = model.quids.new() if model is not None else Quids().new()
    return gq[name]


def _add_generated_members(model, cls, opts):
    """the members the generation wrote, into the model (VB6's model has them after the generation: Class_Initialize,
    Class_Terminate, ClassDebugID, mlClassDebugID, m<Interface>Object, <Interface>_<op>), with the quids of the code"""
    q = model.quids if model is not None else Quids()
    gq = cls.__dict__.get("_gen_quids", {})
    nq = lambda n: gq.pop(n, None) or q.new()
    is_class = cls.stereotype == "Class Module"
    if opts.debug and is_class and getattr(cls, "_new", False):     # (VB6's order: gc2 CProduct, DEV-60b g1 CItem)
        if cls.attribute("mlClassDebugID") is None:
            cls.attributes.append(Attribute("mlClassDebugID", "Long", "Private", nq("mlClassDebugID"), DEBUG_VAR_DOC))
        if cls.operation("ClassDebugID") is None:
            cls.operations.append(Operation("ClassDebugID", [], "Long", "Get", "Public", nq("ClassDebugID")))
    for i in cls.implements:
        if cls.attribute(f"m{i}Object") is None:
            cls.attributes.append(Attribute(f"m{i}Object", i, "Private", nq(f"m{i}Object"), SUPER_DOC, new=True))
        for o in interface_ops(model, i):
            if cls.operation(f"{i}_{o.name}") is None:
                cls.operations.append(Operation(f"{i}_{o.name}", o.params, o.result, o.stereotype, "Private",
                                                nq(f"{i}_{o.name}")))
    if opts.debug and is_class:
        for n in ("Class_Initialize", "Class_Terminate"):
            if cls.operation(n) is None:
                o = Operation(n, [], "", "", "Private", nq(n))
                o.generated_debug = True
                cls.operations.append(o)
    cls.__dict__.pop("_gen_quids", None)


def update_code(model, cls, lines, kind, opts):
    """the code of a class the project has, after the generation (VB6's Visual Modeler, DEV-60 gc1): the class
    documentation and Option Base 0 at the top (not for a form), a '##ModelId line above each member, Event without
    Public, the local superclass object of an implemented interface, Class_Terminate / Class_Initialize with the debug
    code before the first procedure, the members of the model that the code does not have"""
    lines = list(lines)
    decls = parse_code(lines)
    stereo = cls.stereotype
    is_class = stereo == "Class Module"
    first_gen = not any(d.quid for d in decls)
    ins = {}                                    # index -> lines inserted before it
    repl = {}                                   # index -> the new text of the line

    def before(i, new):
        ins.setdefault(i, []).extend(new)

    if first_gen and stereo not in ("Form", "MDI Form"):
        head = (["'" + ln for ln in cls.doc.split("\n")] if cls.doc else (["'"] if opts.debug else []))
        if not any(ln.strip().lower().startswith("option base") for ln in lines):
            head += [f"Option Base {cls.option_base()}"]
        before(0, head + [""])
    elif not first_gen and not cls.doc and not opts.debug and lines and lines[0].strip() == "'":
        repl[0] = None                          # (VB6 DEV-60b g2..g4: the empty documentation goes without debug code)
    member_of = {}
    for a in cls.attributes:
        member_of[("var", a.name.lower())] = a
        member_of[("const", a.name.lower())] = a
    for r in cls.roles:
        member_of[("var", r.name.lower())] = r
    for o in cls.operations:
        k = ("event" if o.stereotype == "Event" else "declare" if o.stereotype == "Declare" else "proc")
        member_of[(k, o.name.lower(), o.stereotype)] = o
        member_of.setdefault((k, o.name.lower()), o)
    seen_lines = set()
    for d in decls:
        if d.kind in ("implements", "type", "enum"):
            continue
        m = member_of.get((d.kind, d.name.lower(), getattr(d, "stereotype", ""))) or member_of.get((d.kind, d.name.lower()))
        if d.mid_line is None and d.start not in seen_lines:
            q = m.quid if m is not None else (model.quids.new() if model is not None else Quids().new())
            before(d.start, [f"'##ModelId={q}"])
            seen_lines.add(d.start)
        if d.kind == "event":
            code = lines[d.start]
            repl[d.start] = re.sub(r"^(\s*)Public\s+Event\b", r"\1Event", code, flags=re.I)
    procs = [d for d in decls if d.kind == "proc"]
    vars_ = [d for d in decls if d.kind in ("var", "const", "event", "declare")]
    have = {(d.kind, d.name.lower()) for d in decls}
    # the members of the model that the code does not have
    new_decl = []
    for a in cls.attributes:
        if ("var", a.name.lower()) in have or ("const", a.name.lower()) in have:
            continue
        if a.name == "mlClassDebugID" or (a.name.startswith("m") and a.name.endswith("Object") and a.type in cls.implements):
            continue
        new_decl += _doc_lines(a.doc) + [f"'##ModelId={a.quid}", a.decl()]
    for r in cls.roles:
        if ("var", r.name.lower()) not in have and r.gen_member:
            new_decl += _doc_lines(r.doc) + [f"'##ModelId={r.quid}", r.decl(model)]
    for o in cls.operations:
        if o.stereotype == "Event" and ("event", o.name.lower()) not in have:
            new_decl += _doc_lines(o.doc) + [f"'##ModelId={o.quid}", o.signature()]
    sup = []
    for i in cls.implements:
        if ("var", f"m{i}Object".lower()) not in have and is_class:
            q = _member_quid(model, cls, f"m{i}Object", "attr")
            sup += ["", f"'{SUPER_DOC}", f"'##ModelId={q}", f"Private m{i}Object As New {i}"]
    after_decl = new_decl + sup
    if after_decl:
        if vars_:
            at = max(d.end for d in vars_)
        else:
            at = next((i + 1 for i, ln in enumerate(lines) if re.match(r"^\s*(Option\s|Implements\s)", ln, re.I)
                       and not any(re.match(r"^\s*(Option\s|Implements\s)", x, re.I) for x in lines[i + 1:i + 2])), 0)
        before(at, after_decl)
    dbg = []
    if opts.debug and is_class:
        if ("proc", "class_terminate") not in have:
            dbg += debug_terminate(_member_quid(model, cls, "Class_Terminate", "op")) + [""]
        if ("proc", "class_initialize") not in have:
            dbg += debug_initialize(_member_quid(model, cls, "Class_Initialize", "op")) + [""]
    new_ops = []
    impl_have = {d.name.lower() for d in procs}
    for o in cls.operations:
        if o.stereotype in ("Event",):
            continue
        k = "declare" if o.stereotype == "Declare" else "proc"
        if (k, o.name.lower()) in have or o.name in ("Class_Initialize", "Class_Terminate") or \
                o.name == "ClassDebugID":
            continue
        new_ops += [""] + _doc_lines(o.doc) + [f"'##ModelId={o.quid}"] + op_body(cls, o, opts)
    for i in cls.implements:
        for o in interface_ops(model, i):
            if f"{i}_{o.name}".lower() not in impl_have:
                q = _member_quid(model, cls, f"{i}_{o.name}", "op")
                new_ops += ["", f"'##ModelId={q}"] + impl_body(i, o)
    if dbg:
        if procs:
            first = procs[0]
            at = first.mid_line if first.mid_line is not None else first.start
            ins.setdefault(at, [])[0:0] = dbg   # (before the '##ModelId line the procedure gets)
        else:
            new_ops = [""] + dbg[:-1] + new_ops
    out = []
    for i, ln in enumerate(lines):
        out += ins.get(i, [])
        if repl.get(i, ln) is not None:
            out.append(repl.get(i, ln))
    out += ins.get(len(lines), [])
    while out and out[-1] == "":
        out.pop()
    out += new_ops
    _add_generated_members(model, cls, opts)
    return out


def ext_key_line(quid):
    return f'Attribute VB_Ext_KEY = "RVB_UniqueId" ,"{quid}"'


# the template modules the generation adds (LinBASIC Studio's own text; VB6 adds its Templates\modErrorHandling.bas and
# modClassIDGenerator.bas, whose names and Public members these keep)
TEMPLATE_ERRORS = """Attribute VB_Name = "modErrorHandling"
' The errors of the classes the Visual Modeler generates: RaiseError gives the error to the caller.
' Add your own error numbers here (above 512, so they do not meet the numbers of the system).

Public Const MyObjectError1 = 1000
Public Const MyObjectError2 = 1010
Public Const MyObjectErrorN = 1234
Public Const MyUnhandledError = 9999

' The text of an error: the string of the resource file with the number of the error, if the project has one
Private Function GetErrorTextFromResource(ErrorNum As Long) As String
    On Error GoTo NoText
    GetErrorTextFromResource = LoadResString(ErrorNum)
    Exit Function
NoText:
    GetErrorTextFromResource = "An unknown error has occurred!"
End Function

' Raise the error to the caller of the class (vbObjectError + the number)
Public Sub RaiseError(ErrorNumber As Long, Source As String)
    Err.Raise vbObjectError + ErrorNumber, Source, GetErrorTextFromResource(ErrorNumber)
End Sub
"""

TEMPLATE_CLASSID = """Attribute VB_Name = "modClassIDGenerator"
' The numbers of the objects the debug code of the generated classes prints (Class_Initialize / Class_Terminate)
Function GetNextClassDebugID() As Long
    Static lClassDebugID As Long
    lClassDebugID = lClassDebugID + 1
    GetNextClassDebugID = lClassDebugID
End Function
"""


# ---------------------------------------------------------------------------------------------------- Petal (.mdl)
class PObj:
    """(object Type "name" ... @n  key value ...)"""

    def __init__(self, type_, names=None, ref=None):
        self.type, self.names, self.ref, self.fields = type_, names or [], ref, []

    def get(self, key, default=None):
        return next((v for k, v in self.fields if k == key), default)

    def getall(self, key):
        return [v for k, v in self.fields if k == key]

    @property
    def name(self):
        return self.names[0] if self.names else ""


class PList:
    def __init__(self, type_, items=None):
        self.type, self.items = type_, items or []


class PValue:
    def __init__(self, type_, text):
        self.type, self.text = type_, text


class PetalError(Exception):
    pass


def _tokens(text):
    i, n = 0, len(text)
    while i < n:
        ch = text[i]
        if ch in " \t\r\n":
            i += 1
        elif ch in "()":
            yield ch
            i += 1
        elif ch == '"':
            j = i + 1
            buf = []
            while j < n and text[j] != '"':
                if text[j] == "\\" and j + 1 < n:
                    buf.append(text[j + 1])
                    j += 2
                    continue
                buf.append(text[j])
                j += 1
            yield ("str", "".join(buf))
            i = j + 1
        elif ch == "|":                         # a line of a multi-line text
            j = text.find("\n", i)
            j = n if j < 0 else j
            yield ("bar", text[i + 1:j].rstrip("\r"))
            i = j + 1
        elif ch == ",":
            i += 1
        else:
            j = i
            while j < n and text[j] not in " \t\r\n()\",":
                j += 1
            yield ("atom", text[i:j])
            i = j


def parse_petal(text):
    """[top-level objects] of a Petal file"""
    toks = list(_tokens(text))
    pos = [0]

    def peek():
        return toks[pos[0]] if pos[0] < len(toks) else None

    def nxt():
        t = toks[pos[0]]
        pos[0] += 1
        return t

    def value():
        t = nxt()
        if t == "(":
            return compound()
        if isinstance(t, tuple):
            if t[0] == "str":
                return t[1]
            if t[0] == "bar":                   # a text of more lines: |line |line ...
                parts = [t[1]]
                while isinstance(peek(), tuple) and peek()[0] == "bar":
                    parts.append(nxt()[1])
                return "\n".join(parts)
            a = t[1]
            if a == "TRUE":
                return True
            if a == "FALSE":
                return False
            try:
                return int(a)
            except ValueError:
                try:
                    return float(a)
                except ValueError:
                    return a
        raise PetalError("unexpected token")

    def compound():
        head = nxt()
        word = head[1] if isinstance(head, tuple) else ""
        if word == "object":
            t = nxt()
            o = PObj(t[1])
            while isinstance(peek(), tuple) and peek()[0] == "str":
                o.names.append(nxt()[1])
            if isinstance(peek(), tuple) and peek()[0] == "atom" and peek()[1].startswith("@"):
                o.ref = nxt()[1]
            while peek() != ")":
                k = nxt()
                if not isinstance(k, tuple):
                    raise PetalError("a key expected")
                o.fields.append((k[1], value()))
            nxt()
            return o
        if word == "list":
            lt = ""
            if isinstance(peek(), tuple) and peek()[0] == "atom":
                lt = nxt()[1]
            items = []
            while peek() != ")":
                items.append(value())
            nxt()
            return PList(lt, items)
        if word == "value":
            vt = nxt()[1]
            parts = []
            while peek() != ")":
                t = nxt()
                parts.append(t[1] if isinstance(t, tuple) else "")
            nxt()
            return PValue(vt, "\n".join(parts))
        # a tuple (x, y) or ("Set" n)
        items = [head[1] if isinstance(head, tuple) else head]
        while peek() != ")":
            items.append(value())
        nxt()
        conv = []
        for x in items:
            try:
                conv.append(int(x))
            except (TypeError, ValueError):
                conv.append(x)
        return tuple(conv)

    out = []
    while pos[0] < len(toks):
        if nxt() != "(":
            raise PetalError("( expected")
        out.append(compound())
    return out


def _text(v):
    if isinstance(v, PValue):
        return v.text
    return v if isinstance(v, str) else ""


def _walk(o):
    yield o
    items = o.items if isinstance(o, PList) else [v for _, v in o.fields] if isinstance(o, PObj) else []
    for v in items:
        if isinstance(v, (PObj, PList)):
            yield from _walk(v)


def read_petal(path):
    """a Model of a .mdl file (Visual Modeler 2.0 / Rose): its classes, associations, realizations, positions"""
    with open(path, "rb") as f:
        raw = f.read()
    text = raw.decode("cp1252", "replace")
    objs = parse_petal(text)
    model = Model()
    model.path = path
    design = next((o for o in objs if isinstance(o, PObj) and o.type == "Design"), None)
    if design is None:
        raise PetalError("not a model file (no Design)")
    root = design.get("root_category")
    by_quid = {}
    pending_assoc = []

    def package_of(cat, pkg):
        for item in (cat.get("logical_models").items if isinstance(cat.get("logical_models"), PList) else []):
            if not isinstance(item, PObj):
                continue
            if item.type == "Class_Category":
                package_of(item, item.name)
            elif item.type in ("Class", "Class_Utility"):
                c = _read_class(item, pkg or UNASSIGNED, model)
                by_quid[c.quid] = c
                model.classes.append(c)
                if c.package not in model.packages:
                    model.packages.append(c.package)
            elif item.type == "Association":
                pending_assoc.append(item)

    if isinstance(root, PObj):
        package_of(root, None)
    for a in pending_assoc:
        roles = a.get("roles")
        roles = [r for r in (roles.items if isinstance(roles, PList) else []) if isinstance(r, PObj)]
        if len(roles) != 2:
            continue
        if a.get("stereotype") == "Contained Control":     # the controls of a form (not drawn)
            client = by_quid.get(str(roles[0].get("quidu", "")))
            if client is not None:
                client.controls.append((roles[1].name, str(roles[1].get("supplier", "")), a.get("quid", ""),
                                        roles[0].get("quid", ""), roles[1].get("quid", "")))
            continue
        for me, other in ((roles[0], roles[1]), (roles[1], roles[0])):
            if not other.get("is_navigable") or other.name.startswith("$UNNAMED$"):
                continue
            client = by_quid.get(str(me.get("quidu", ""))) or model.cls(str(me.get("supplier", "")).split("::")[-1])
            sup = str(other.get("supplier", "")).split("::")[-1]
            if client is None:
                continue
            r = Role(other.get("label") or other.name, sup, other.get("exportControl", "Public"),
                     model.quids.keep(other.get("quid", "")), _text(other.get("documentation", "")),
                     a.get("quid", ""), me.get("quid", ""))
            r.vb = _vb_props(other)
            r.new, r.withevents = bool(r.vb.get("New")), bool(r.vb.get("WithEvents"))
            r.subscript = _text(r.vb.get("Subscript", "")) or ""
            r.card = _text(other.get("client_cardinality", "")) or ""
            client.roles.append(r)
    # the positions: those of the three-tiered diagram (with the left edges of its tiers), else of another diagram
    tier = next((o for o in _walk(design) if isinstance(o, PObj) and o.type == "Tier_Diagram"), None)
    for d in ([tier] if tier is not None else []) + [design]:
        for o in _walk(d):
            if not isinstance(o, PObj):
                continue
            loc = o.get("location")
            if o.type == "TierView" and d is tier and o.name in TIERS:
                model.tier_left[o.name] = int(loc[0]) if isinstance(loc, tuple) and len(loc) == 2 else 0
            if o.type == "ClassView":
                c = by_quid.get(str(o.get("quidu", "")))
                if c is not None and isinstance(loc, tuple) and len(loc) == 2 and c.pos is None:
                    c.pos = (int(loc[0]), int(loc[1]))
    sub = design.get("root_subsystem")
    if isinstance(sub, PObj):
        for m in (sub.get("physical_models").items if isinstance(sub.get("physical_models"), PList) else []):
            if isinstance(m, PObj) and m.type.lower() == "module":
                pf = ""
                attrs = m.get("attributes")
                for at in (attrs.items if isinstance(attrs, PList) else []):
                    if isinstance(at, PObj) and at.get("name") == "ProjectFile":
                        pf = at.get("value", "")
                model.component = {"name": m.name, "type": m.get("stereotype", "EXE"), "quid": m.get("quid", ""),
                                   "file": pf}
                break
        for o in _walk(sub):                    # the component on the component diagram "Main"
            if isinstance(o, PObj) and o.type == "ModView" and model.component and \
                    str(o.get("quidu", "")) == model.component.get("quid") and isinstance(o.get("location"), tuple):
                model.component["pos"] = tuple(int(v) for v in o.get("location")[:2])
    model.properties_text = raw_field(text, "properties")
    model.dirty = False
    return model


def raw_field(text, key):
    """the text of a field of the Design object as the file has it ("properties": Rose's tool properties, which we keep
    as data of the user's own file and write back unchanged), or None"""
    m = re.search(r"\n[ \t]+" + re.escape(key) + r"[ \t]+\(", text)
    if m is None:
        return None
    i = m.end() - 1
    depth, n = 0, len(text)
    while i < n:
        ch = text[i]
        if ch == '"':
            i += 1
            while i < n and text[i] != '"':
                i += 2 if text[i] == "\\" else 1
        elif ch == "|":                         # a line of a text: to its end
            j = text.find("\n", i)
            i = n if j < 0 else j
            continue
        elif ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                return text[m.end() - 1:i + 1].replace("\r\n", "\n")
        i += 1
    return None


def _vb_props(o):
    attrs = o.get("attributes")
    out = {}
    for at in (attrs.items if isinstance(attrs, PList) else []):
        if isinstance(at, PObj):
            out[at.get("name")] = at.get("value")
    return out


def _read_class(o, pkg, model):
    c = ModelClass(o.name, o.get("stereotype", "Class Module") or "Class Module", pkg,
                   model.quids.keep(o.get("quid", "")), _text(o.get("documentation", "")))
    c.no_stereo = o.get("stereotype") is None and o.type == "Class"
    c.vb = _vb_props(o)
    mod = str(o.get("module", ""))
    c.component = mod.split("::")[-1].replace(" (task spec)", "") if mod else ""
    for sup in (o.get("superclasses").items if isinstance(o.get("superclasses"), PList) else []):
        if isinstance(sup, PObj):
            n = str(sup.get("supplier", "")).split("::")[-1]
            c.implements.append(n)
            c.impl_quids[n] = sup.get("quid", "")
    for op in (o.get("operations").items if isinstance(o.get("operations"), PList) else []):
        if not isinstance(op, PObj):
            continue
        params = []
        for p in (op.get("parameters").items if isinstance(op.get("parameters"), PList) else []):
            if isinstance(p, PObj):
                words = p.name.split()
                byval = "ByVal" in words
                byref = "ByRef" in words
                optional = "Optional" in words
                params.append(Param(words[-1] if words else "", p.get("type", ""), byval, byref, optional,
                                    str(p.get("initv", "") or "")))
        props = _vb_props(op)
        oo = Operation(op.name, params, op.get("result", ""), op.get("stereotype", ""),
                       op.get("opExportControl", "Public"), model.quids.keep(op.get("quid", "")),
                       _text(op.get("documentation", "")), props.get("LibraryName", "") or "",
                       props.get("AliasName", "") or "", bool(props.get("IsStatic")))
        oo.vb = props
        c.operations.append(oo)
    for a in (o.get("class_attributes").items if isinstance(o.get("class_attributes"), PList) else []):
        if not isinstance(a, PObj):
            continue
        props = _vb_props(a)
        at = Attribute(a.name, a.get("type", ""), a.get("exportControl", "Private"),
                       model.quids.keep(a.get("quid", "")), _text(a.get("documentation", "")),
                       str(a.get("initv", "") or ""), bool(props.get("IsConst")),
                       bool(props.get("New")), bool(props.get("WithEvents")), props.get("Subscript", "") or "")
        at.vb = props
        c.attributes.append(at)
    return c


# ------------------------------------------------------------ writing
class _Ref:
    def __init__(self, n):
        self.n = n

    def __str__(self):
        return f"@{self.n}"


def _q(s):
    return '"' + str(s).replace("\\", "\\\\").replace('"', '\\"') + '"'


def O(type_, names=(), ref=None, fields=()):
    """an object of the Petal file to write: ("obj", "Type \"name\" @n", [(key, value)])"""
    head = type_ + "".join(" " + _q(n) for n in names) + (f" {ref}" if ref is not None else "")
    return ("obj", head, [f for f in fields if f is not None])


def L(type_, items):
    return ("list", type_, [i for i in items if i is not None])


def T(s):
    """a text: one line in quotes, more lines as |lines"""
    s = s.replace("\r\n", "\n")
    return ("text", s) if "\n" in s else _q(s)


def _ser(v, ind, out, first_line):
    """v at the end of first_line; the lines of out"""
    pad = lambda n: "\t" * (n // 8) + " " * (n % 8)
    if isinstance(v, tuple) and v[0] == "obj":
        out.append(first_line + "(object " + v[1])
        for k, val in v[2]:
            _ser(val, ind + 4, out, pad(ind + 4) + k.ljust(10) + " \t")
        out[-1] += ")"
    elif isinstance(v, tuple) and v[0] == "list":
        if not v[2]:
            out.append(first_line + f"(list {v[1]})".replace("(list )", "(list)"))
            return
        out.append(first_line + (f"(list {v[1]}" if v[1] else "(list"))
        for item in v[2]:
            _ser(item, ind + 4, out, pad(ind + 4))
        out[-1] += ")"
    elif isinstance(v, tuple) and v[0] == "text":
        out.append(first_line.rstrip(" \t") + " \t")
        for ln in v[1].split("\n"):
            out.append("|" + ln)
        out.append(pad(ind))
    elif isinstance(v, tuple) and v[0] == "pt":
        out.append(first_line + f"({v[1]}, {v[2]})")
    elif isinstance(v, tuple) and v[0] == "value":
        if "\n" in v[2] or v[1] == "Text":
            out.append(first_line + f"(value {v[1]} ")
            for ln in v[2].split("\n"):
                out.append("|" + ln)
            out.append(pad(ind) + ")")
        else:
            out.append(first_line + f"(value {v[1]} {_q(v[2])})")
    elif isinstance(v, tuple) and v[0] == "raw":  # a part of a file we read, as it was
        lines = v[1].split("\n")
        out.append(first_line + lines[0])
        out.extend(lines[1:])
    else:
        out.append(first_line + str(v))


def B(b):
    return "TRUE" if b else "FALSE"


def P(x, y):
    return ("pt", int(x), int(y))


def _pval(v):
    """a value of a "Visual Basic" property as the .mdl writes it"""
    if isinstance(v, bool):
        return B(v)
    if isinstance(v, int):
        return str(v)
    if isinstance(v, tuple):                    # ("CompareSet" 204)
        return "(" + " ".join(_q(x) if isinstance(x, str) else str(x) for x in v) + ")"
    if isinstance(v, PValue):
        return ("value", v.type, v.text)
    return _q(v)


def _vbattrs(items):
    if not items:
        return None
    return ("attributes", L("Attribute_Set", [O("Attribute", fields=[("tool", _q("Visual Basic")), ("name", _q(n)),
                                                                     ("value", _pval(v))])
                                              for n, v in items]))


def _merged(vb, fixed):
    """the properties of an element: those it had (read from a .mdl or set on the Options pages) with ours over them"""
    out = dict(vb or {})
    for k, v in fixed:
        if v is None:
            out.pop(k, None)
        else:
            out[k] = v
    return list(out.items())


def _diagram_fields(title, quid, items, doc=None):
    return [("quid", _q(quid)), ("title", _q(title)), ("documentation", T(doc)) if doc else None, ("zoom", "100"),
            ("max_height", "28350"), ("max_width", "21600"), ("origin_x", "0"), ("origin_y", "0"),
            ("items", L("diagram_item_list", items))]


def class_size(c):
    """the size of a class's box in Rose units, as VB6's Visual Modeler makes it (its Shop1.mdl: Form1 386 x 228 with
    one operation, CCustomer 418 x 510 with seven members: 47 units a line, about 10.7 a character)"""
    texts = [c.name, f"<<{c.stereotype}>>"] + [a.label() for a in c.attributes] + [o.label() for o in c.operations]
    width = 216 + 32 * max(len(t) for t in texts) // 3
    height = 181 + 47 * (len(c.attributes) + len(c.operations)) - (0 if c.stereotype else 47)
    return width, height


def auto_place(model, classes, x0=200, y0=200, width=1800):
    """positions for classes that have none: in rows inside their area"""
    x, y, rowh = x0, y0, 0
    taken = [c for c in classes if c.pos is not None]
    if taken:
        y = max(c.pos[1] + class_size(c)[1] // 2 for c in taken) + 120
    for c in classes:
        if c.pos is not None:
            continue
        wd, ht = class_size(c)
        if x + wd > x0 + width and x > x0:
            x, y, rowh = x0, y + rowh + 120, 0
        c.pos = (x + wd // 2, y + ht // 2)
        x += wd + 120
        rowh = max(rowh, ht)


TIER_MIN = 600                  # the width of a tier without classes (VB6: User Services at 0, Business Services at 600)


def tier_layout(model, size=class_size, top=120, gap=96, strict=False):
    """the tiers of the three-tiered diagram side by side as VB6's Visual Modeler has them: each one as wide as its
    classes need (at least TIER_MIN); a class without a position goes under the others of its tier, in the middle of
    it, and a class left of its tier's edge is moved into it (Visual Modeler does not show a class outside its tier).
    The left edges a .mdl or the diagram gave (model.tier_left) are kept where the classes of the tier before are left
    of them (strict, the diagram: their whole boxes; else their centres). Unassigned classes are not on it (VB6 shows
    them on the Package Overview of Unassigned only: VB-TESTS/DEV-60b p60b_cv6). -> {tier: (left, right)}"""
    out, x, prev, prev_left = {}, 0, None, 0
    for t in TIERS:
        given = model.tier_left.get(t)
        if prev is not None:
            need = max([prev_left + TIER_MIN] + [c.pos[0] + (size(c)[0] // 2 + 80 if strict else 40) for c in prev])
            if given is not None and given >= need:
                x = given                       # (else x is the right edge of the tier before)
        classes = model.package_classes(t)
        width = max([TIER_MIN] + [size(c)[0] + 160 for c in classes])
        placed = [c for c in classes if c.pos is not None]
        y = max([c.pos[1] + size(c)[1] // 2 + gap for c in placed] + [top])
        for c in classes:
            w, h = size(c)
            if c.pos is None:
                c.pos = (x + width // 2, y + h // 2)
                y += h + gap
            elif c.pos[0] - (w // 2 if strict else 40) < x + (16 if strict else 0):
                c.pos = (x + 16 + (w + 1) // 2, c.pos[1])
        # a box that grew (members the code generation added) or was moved onto another: the one below goes down
        # (Visual Modeler draws an association between two boxes that overlap from the corner of the diagram)
        done = []
        for c in sorted(classes, key=lambda k: k.pos[1]):
            w, h = size(c)
            for o in done:
                ow, oh = size(o)
                if abs(o.pos[0] - c.pos[0]) * 2 < w + ow and c.pos[1] - h // 2 < o.pos[1] + oh // 2 + gap // 2:
                    c.pos = (c.pos[0], o.pos[1] + oh // 2 + gap // 2 + h // 2)
            done.append(c)
        right = max([x + width] + [c.pos[0] + size(c)[0] // 2 + 80 for c in classes])
        out[t] = (x, right)
        x, prev, prev_left = right, classes, x
    return out


def _tier_views(model, bounds, refs):
    """the TierViews of VB6's three-tiered diagram: the left edge of each tier"""
    items = []
    for t in TIERS:
        r = refs.new()
        left = bounds[t][0]
        items.append(O("TierView", (t,), r, [
            ("location", P(left, 0)) if left else None,
            ("label", O("ItemLabel", fields=[("Parent_View", str(r)), ("location", P(left + 6, 6)), ("nlines", "2"),
                                            ("max_width", "288"), ("justify", "0"), ("label", _q(t))])),
            ("icon_style", _q("Icon")), ("hidden", "TRUE"), ("quidu", _q(model.pkg_quids.setdefault(t, model.quids.new()))),
            ("width", "300"), ("height", "180")]))
    return items


def _box_edge(a, b):
    """where the line from the centre of a's box to b's leaves a's box (Rose units)"""
    (x1, y1), (x2, y2) = a.pos, b.pos
    w, h = class_size(a)
    dx, dy = x2 - x1, y2 - y1
    if dx == 0 and dy == 0:
        return x1, y1
    t = min((w / 2) / abs(dx) if dx else 1e9, (h / 2) / abs(dy) if dy else 1e9, 1.0)
    return int(x1 + dx * t), int(y1 + dy * t)


def _views(model, classes, refs):
    auto_place(model, classes)
    items = []
    views = {}
    for c in classes:
        r = refs.new()
        views[c.name] = r
        wd, ht = class_size(c)
        x, y = c.pos
        items.append(O("ClassView", ("Class", f"Logical View::{c.package}::{c.name}"), r, [
            ("ShowCompartmentStereotypes", "TRUE"), ("IncludeAttribute", "TRUE"), ("IncludeOperation", "TRUE"),
            ("location", P(x, y)),
            ("label", O("ItemLabel", fields=[("Parent_View", str(r)), ("location", P(x - wd // 2 + 20, y - ht // 2 + 56)),
                                            ("nlines", "1"), ("max_width", str(wd - 18)), ("justify", "0"),
                                            ("label", _q(c.name))])),
            ("stereotype", O("ItemLabel", fields=[("Parent_View", str(r)),
                                                 ("location", P(x - wd // 2 + 20, y - ht // 2 + 12)),
                                                 ("anchor", "10"), ("nlines", "1"), ("max_width", str(wd - 18)),
                                                 ("justify", "0"), ("label", _q(f"<<{c.stereotype}>>"))]))
            if c.stereotype else None,
            ("icon_style", _q("Icon")), ("quidu", _q(c.quid)),
            ("compartment", O("Compartment", fields=[("Parent_View", str(r)),
                                                     ("location", P(x - wd // 2 + 20, y - ht // 2 + 113)),
                                                     ("icon_style", _q("Icon")), ("anchor", "2"),
                                                     ("nlines", str(len(c.attributes) + len(c.operations) + 1)),
                                                     ("max_width", str(wd - 21))])),
            ("width", str(wd)), ("height", str(ht)), ("annotation", "8"), ("autoResize", "TRUE")]))
    for c, role in model.associations():
        if c.name not in views or role.supplier not in views:
            continue
        sup = model.cls(role.supplier)
        a = refs.new()
        x1, y1 = c.pos
        x2, y2 = sup.pos
        # (the middle between the edges of the two boxes: a point inside one of them - a big box near another - makes
        # VB6's Visual Modeler draw the association from the corner of the diagram, VB-TESTS/DEV-60b p60b_v13..v18)
        (ex1, ey1), (ex2, ey2) = _box_edge(c, sup), _box_edge(sup, c)
        mx, my = (ex1 + ex2) // 2, (ey1 + ey2) // 2

        r1, l1, r2, l2 = refs.new(), refs.new(), refs.new(), refs.new()
        vn = getattr(role, "view_n", None)
        items.append(O("AssociationViewNew", (f"$UNNAMED${vn}" if vn is not None else "$UNNAMED$",), a, [
            ("location", P(mx, my)), ("stereotype", "TRUE"), ("quidu", _q(role.assoc_quid)),
            ("roleview_list", L("RoleViews", [
                O("RoleView", (role.name,), r1, [
                    ("Parent_View", str(a)), ("location", P(mx - x1, my - y1)),
                    ("label", O("SegLabel", (), l1, [("Parent_View", str(r1)), ("location", P((mx + x2) // 2, (my + y2) // 2)),
                                                    ("anchor", "1"), ("anchor_loc", "1"), ("nlines", "1"),
                                                    ("max_width", "144"), ("justify", "0"),
                                                    ("label", _q(("+" if role.export == "Public" else "-") + role.name)),
                                                    ("pctDist", "0.800000"), ("height", "42"), ("orientation", "1")])),
                    ("stereotype", "TRUE"), ("quidu", _q(role.quid)), ("client", str(a)), ("supplier", str(views[sup.name])),
                    ("line_style", "0")]),
                O("RoleView", (f"$UNNAMED${vn + 1}" if vn is not None else "$UNNAMED$",), r2, [
                    ("Parent_View", str(a)), ("location", P(mx - x1, my - y1)),
                    ("label", O("SegLabel", (), l2, [("Parent_View", str(r2)), ("location", P((mx + x1) // 2, (my + y1) // 2)),
                                                    ("hidden", "TRUE"), ("anchor", "1"), ("anchor_loc", "1"),
                                                    ("nlines", "1"), ("max_width", "450"), ("justify", "0"),
                                                    ("label", '""'), ("pctDist", "0.800000"), ("height", "42"),
                                                    ("orientation", "0")])),
                    ("stereotype", "TRUE"), ("quidu", _q(role.other_quid)), ("client", str(a)),
                    ("supplier", str(views[c.name])), ("line_style", "0")])]))]))
    for c, i in model.realizations():
        if c.name in views and i in views:
            items.append(O("InheritView", ("",), refs.new(), [("stereotype", "TRUE"), ("quidu", _q(c.impl_quids.get(i, ""))),
                                                            ("client", str(views[c.name])), ("supplier", str(views[i])),
                                                            ("line_style", "0")]))
    return items


def _mod_views(model, refs):
    """the component of the project on the component diagram "Main" (VB6's Shop1.mdl: at (256, 256), 228 x 162, the
    icon of its stereotype)"""
    comp = model.component
    if not comp:
        return []
    r = refs.new()
    x, y = comp.get("pos") or (256, 256)
    return [("obj", f'ModView "Component View::{comp["name"]}" "TaskType" "Specification" {r}', [
        ("location", P(x, y)),
        ("label", O("ItemLabel", fields=[("Parent_View", str(r)), ("location", P(x - 35, y - 25)), ("anchor_loc", "3"),
                                        ("nlines", "2"), ("max_width", "127"), ("label", _q(comp["name"]))])),
        ("icon", _q(comp.get("type", "EXE"))), ("icon_style", _q("Icon")), ("quidu", _q(comp.get("quid", ""))),
        ("width", "228"), ("autoResize", "TRUE"), ("height", "162")])]


class _Refs:
    def __init__(self):
        self.n = 0

    def new(self):
        self.n += 1
        return _Ref(self.n)


def _class_obj(model, c):
    ops = []
    for o in c.operations:
        fixed = [("LibraryName", o.lib), ("AliasName", o.alias), ("IsStatic", bool(o.static))] \
            if (o.stereotype == "Declare" or o.static) else [("IsStatic", True if o.static else None)]
        ops.append(O("Operation", (o.name,), None, [
            _vbattrs(_merged(o.vb, fixed)),
            ("quid", _q(o.quid)), ("documentation", T(o.doc)) if o.doc else None,
            ("stereotype", _q(o.stereotype)) if o.stereotype else None,
            ("parameters", L("Parameters", [O("Parameter", (p.petal_name(),), None,
                                              [("type", _q(p.type))] + ([("initv", _q(p.default))] if p.default else []))
                                            for p in o.params])) if o.params else None,
            ("result", _q(o.result)) if o.result else None,
            ("concurrency", _q("Sequential")), ("opExportControl", _q(o.export)), ("uid", "0")]))
    attrs = []
    for a in c.attributes:
        props = _merged(a.vb, [("New", True if a.new else (False if "New" in a.vb else None)),
                               ("IsConst", True if a.const else (False if "IsConst" in a.vb else None)),
                               ("WithEvents", True if a.withevents else (False if "WithEvents" in a.vb else None)),
                               ("Subscript", a.subscript if a.subscript else ("" if "Subscript" in a.vb else None))])
        attrs.append(O("ClassAttribute", (a.name,), None, [
            _vbattrs(props), ("quid", _q(a.quid)), ("documentation", T(a.doc)) if a.doc else None,
            ("type", _q(a.type)), ("initv", _q(a.initial)) if (a.const or a.initial) else None,
            ("exportControl", _q(a.export)) if a.export != "Private" else None]))
    sups = []
    for i in c.implements:
        s = model.cls(i)
        if not c.impl_quids.get(i):
            c.impl_quids[i] = model.quids.new()
        sups.append(O("Inheritance_Relationship", (), None, [
            ("quid", _q(c.impl_quids[i])), ("supplier", _q(f"Logical View::{s.package if s else UNASSIGNED}::{i}")),
            ("quidu", _q(s.quid if s else ""))]))
    comp = c.component or (model.component or {}).get("name")
    return O("Class_Utility" if c.stereotype == "Module" else "Class", (c.name,), None, [
        _vbattrs(list(c.vb.items())), ("quid", _q(c.quid)), ("documentation", T(c.doc)) if c.doc else None,
        ("stereotype", _q(c.stereotype)) if c.stereotype and not c.no_stereo else None,
        ("superclasses", L("inheritance_relationship_list", sups)) if sups else None,
        ("operations", L("Operations", ops)) if ops else None,
        ("class_attributes", L("class_attribute_list", attrs)) if attrs else None,
        ("module", _q(f"Component View::{comp} (task spec)")) if comp else None,
        ("quidu", _q(model.component.get("quid", ""))) if comp and model.component else None,
        ("language", _q("Visual Basic"))])


def _assoc_objs(model, pkg):
    out, n = [], getattr(model, "_assoc_next", 0)     # (numbered through the whole model, as VB6 does)
    for c, r in model.associations():
        if c.package != pkg:
            continue
        r.view_n = n                            # (its views have the names of the association and its roles)
        sup = model.cls(r.supplier)
        if not r.assoc_quid:
            r.assoc_quid = model.quids.new()
        if not r.other_quid:
            r.other_quid = model.quids.new()
        out.append(O("Association", (f"$UNNAMED${n}",), None, [
            ("quid", _q(r.assoc_quid)),
            ("roles", L("role_list", [
                O("Role", (f"$UNNAMED${n + 1}",), None, [("quid", _q(r.other_quid)),
                                                        ("supplier", _q(f"Logical View::{c.package}::{c.name}")),
                                                        ("quidu", _q(c.quid))]),
                O("Role", (r.name,), None, [_vbattrs(_merged(r.vb, [
                                               ("New", True if r.new else (False if "New" in r.vb else None)),
                                               ("WithEvents", True if r.withevents else
                                                (False if "WithEvents" in r.vb else None)),
                                               ("Subscript", r.subscript if r.subscript else
                                                ("" if "Subscript" in r.vb else None))])),
                                           ("quid", _q(r.quid)), ("documentation", T(r.doc)) if r.doc else None,
                                           ("label", _q(r.name)),
                                           ("supplier", _q(f"Logical View::{sup.package}::{sup.name}")),
                                           ("quidu", _q(sup.quid)),
                                           ("client_cardinality", ("value", "cardinality", r.card)) if r.card else None,
                                           ("exportControl", _q(r.export)) if r.export != "Public" else None,
                                           ("is_navigable", "TRUE")])]))]))
        n += 2
    for c in model.package_classes(pkg):
        for k, (name, sup, aq, q1, q2) in enumerate(c.controls):
            aq, q1, q2 = aq or model.quids.new(), q1 or model.quids.new(), q2 or model.quids.new()
            c.controls[k] = (name, sup, aq, q1, q2)     # (the same quids in the next save)
            out.append(O("Association", (f"$UNNAMED${n}",), None, [
                ("quid", _q(aq)), ("stereotype", _q("Contained Control")),
                ("roles", L("role_list", [
                    O("Role", (f"$UNNAMED${n + 1}",), None, [("quid", _q(q1)),
                                                            ("supplier", _q(f"Logical View::{c.package}::{c.name}")),
                                                            ("quidu", _q(c.quid)), ("is_aggregate", "TRUE")]),
                    O("Role", (name,), None, [_vbattrs([("GenerateDataMember", False)]),
                                             ("quid", _q(q2)), ("label", _q(name)),
                                             ("supplier", _q(sup)), ("is_navigable", "TRUE")])]))]))
            n += 2
    model._assoc_next = n
    return out


def write_petal(model, path):
    """the model as a .mdl file (Petal version 42, the parts of it Visual Modeler 2.0 writes for a model of a Visual
    Basic project: the three tiers, the classes and their relations, the class diagrams, the component)"""
    q = model.quids
    pq = model.pkg_quids
    refs = _Refs()
    model._assoc_next = 0
    for c in model.classes:                     # roles and realizations need their quids before the diagrams
        for r in c.roles:
            r.assoc_quid = r.assoc_quid or q.new()
            r.other_quid = r.other_quid or q.new()
            r.quid = r.quid or q.new()
    bounds = tier_layout(model)
    pkgs = [p for p in model.packages if p in TIERS or model.package_classes(p)]
    cats = []
    for p in pkgs:
        classes = model.package_classes(p)
        cats.append(O("Class_Category", (p,), None, [
            _vbattrs([("TierPackage", p)]) if p in TIERS else None,
            ("quid", _q(pq.setdefault(p, q.new()))),
            ("documentation", T(TIER_DOC[p])) if p in TIER_DOC else None,
            ("exportControl", _q("Public")),
            ("logical_models", L("unit_reference_list", [_class_obj(model, c) for c in classes] + _assoc_objs(model, p))),
            ("logical_presentations", L("unit_reference_list", [
                O("ClassDiagram", ("Package Overview",), None,
                  _diagram_fields("Package Overview", pq.setdefault(p + "$diagram", q.new()),
                                  _views(model, classes, refs)))]))]))
    tier = O("Tier_Diagram", ("Three-Tiered Service Model",), None,
             _diagram_fields("Three-Tiered Service Model", pq.setdefault("$tier", q.new()),
                             _tier_views(model, bounds, refs) +
                             _views(model, [c for c in model.classes if c.package in TIERS], refs), TIER_DIAGRAM_DOC))
    comp = model.component
    comp_objs = []
    if comp:
        comp["quid"] = comp.get("quid") or q.new()
        comp_objs.append(("obj", f'module {_q(comp["name"])} "TaskType" "Specification"', [
            _vbattrs([("ProjectFile", comp.get("file", ""))]), ("quid", _q(comp["quid"])),
            ("stereotype", _q(comp.get("type", "EXE"))), ("language", _q("Visual Basic"))]))
    design = O("Design", ("Logical View",), None, [
        ("is_unit", "TRUE"), ("is_loaded", "TRUE"), ("quid", _q(model.quid)),
        ("defaults", O("defaults", fields=[
            ("rightMargin", "0.250000"), ("leftMargin", "0.250000"), ("topMargin", "0.250000"),
            ("bottomMargin", "0.500000"), ("pageOverlap", "0.250000"), ("clipIconLabels", "TRUE"),
            ("autoResize", "TRUE"), ("snapToGrid", "TRUE"), ("gridX", "16"), ("gridY", "16"),
            ("defaultFont", O("Font", fields=[("size", "9"), ("face", _q("Tahoma")), ("charSet", "0"),
                                              ("bold", "FALSE"), ("italics", "FALSE"), ("underline", "FALSE"),
                                              ("strike", "FALSE"), ("color", "0"), ("default_color", "TRUE")])),
            ("showMessageNum", "3"), ("showClassOfObject", "TRUE"), ("notation", _q("Unified"))])),
        ("root_usecase_package", O("Class_Category", ("Use Case View",), None, [
            ("quid", _q(pq.setdefault("$usecase", q.new()))), ("exportControl", _q("Public")), ("global", "TRUE"),
            ("logical_models", L("unit_reference_list", [])),
            ("logical_presentations", L("unit_reference_list", [
                O("UseCaseDiagram", ("Main",), None, _diagram_fields("Main", pq.setdefault("$ucd", q.new()), []))]))])),
        ("root_category", O("Class_Category", ("Logical View",), None, [
            ("quid", _q(pq.setdefault("$logical", q.new()))), ("exportControl", _q("Public")), ("global", "TRUE"),
            ("subsystem", _q("Component View")), ("quidu", _q(pq.setdefault("$component", q.new()))),
            ("logical_models", L("unit_reference_list", cats)),
            ("logical_presentations", L("unit_reference_list", [tier]))])),
        ("root_subsystem", O("SubSystem", ("Component View",), None, [
            ("quid", _q(pq["$component"])),
            ("physical_models", L("unit_reference_list", comp_objs)),
            ("physical_presentations", L("unit_reference_list", [
                O("Module_Diagram", ("Main",), None, _diagram_fields("Main", pq.setdefault("$md", q.new()),
                                                                     _mod_views(model, refs)))]))])),
        ("process_structure", O("Processes", (), None, [
            ("quid", _q(pq.setdefault("$process", q.new()))),
            ("ProcsNDevs", L("", [O("Process_Diagram", ("Deployment View",), None,
                                    _diagram_fields("Deployment View", pq.setdefault("$pd", q.new()), []))]))])),
        ("properties", ("raw", model.properties_text) if getattr(model, "properties_text", None) else
         O("Properties", (), None, [("quid", _q(pq.setdefault("$props", q.new())))]))])
    out = [""]
    _ser(O("Petal", (), None, [("version", "42"), ("_written", _q("LinBASIC Studio Visual Modeler")),
                               ("charSet", "0")]), 0, out, "")
    out.append("")
    _ser(design, 0, out, "")
    out.append("")
    data = "\r\n".join(out)
    with open(path, "wb") as f:
        f.write(data.encode("cp1252", "replace"))
    model.path = path
    model.dirty = False
