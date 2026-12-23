"""The DHTML Page designer's model (Phase 61): the .Dsr of a page as VB6 writes it (VB-TESTS/DEV-61 a1, a2s: the
properties of the page, HTMLDocument naming its .dsx) and its HTML (the .dsx: a size, the CLSID of VB6's stream helper,
a length and the bytes; or the SourceFile of "Save HTML in an external file"); the HTML as a small tree of nodes that
the designer shows and changes, written back as VB6's designer writes it through MSHTML (the "classic" serialization
of Internet Explorer: tag names in capitals, a line break before a block, attributes quoted when they must be - a2s);
the HTML each tool of the Toolbox's HTML tab inserts (the 16 tools of VB6's designer, their insert templates)."""
import os
import re
from html.parser import HTMLParser

from lbvc.project.source import Property, parse_source

DHTML_GUID = "{90290CCD-F27D-11D0-8031-00C04FB6C701}"
# VB6's new project (a1): the run-time library of the designer and MSHTML's type library, after OLE Automation
REFERENCES = [
    "*\\G{90290CCA-F27D-11D0-8031-00C04FB6C701}#1.0#0#C:\\Program Files\\Common Files\\DESIGNER\\MSHtmPgr.dll#"
    "MSHTMLPG Control Library ",
    "*\\G{3050F1C5-98B5-11CF-BB82-00AA00BDCE0B}#4.0#0#C:\\Windows\\System32\\mshtml.tlb#Microsoft HTML Object Library"]
# the HTML of a new page (a1: VB6's .dsx of a page never edited)
NEW_HTML = b'<!DOCTYPE HTML PUBLIC "-//W3C//DTD HTML 4.0 Transitional//EN">\r\n\r\n'
ATTRS = ["VB_Name", "VB_GlobalNameSpace", "VB_Creatable", "VB_PredeclaredId", "VB_Exposed"]

# the HTML tab of the Toolbox: (tool, the base of the IDs it gives, the HTML it inserts: VB6's templates, %s = style,
# name, id, value / text)
TOOLS = [
    ("Pointer", None, None),
    ("Button", "Button", '<input type="button" {s}name="{id}" id="{id}" value="{id}">'),
    ("SubmitButton", "SubmitButton", '<input type="submit" {s}name="{id}" id="{id}" value="{id}">'),
    ("ResetButton", "ResetButton", '<input type="reset" {s}name="{id}" id="{id}" value="{id}">'),
    ("TextField", "TextField", '<input type="text" {s}name="{id}" id="{id}" value="{id}">'),
    ("TextArea", "TextArea", '<textarea rows=4 cols=25 {s}name="{id}" id="{id}">TextArea</textarea>'),
    ("PasswordField", "PasswordField", '<input type="password" {s}name="{id}" id="{id}" value="{id}">'),
    ("Option", "Option", '<input type="radio" {s}name="{id}" id="{id}" value="{id}">'),
    ("Checkbox", "Checkbox", '<input type="checkbox" {s}name="{id}" id="{id}" value="{id}">'),
    ("Select", "Select", '<select {s}id="{id}" name="{id}" value="{id}"><option value="Select">Select</select>'),
    ("Image", "Image", '<img {s}src="" id="{id}" name="{id}">'),
    ("Hyperlink", "Hyperlink", '<a href="" {s}id="{id}" name="{id}">{id}</a>'),
    ("HorizontalRule", "HorizontalRule", '<hr {s}id="{id}">'),
    ("FileUpload", "FileUpload", '<input type="file" {s}name="{id}" id="{id}" value="{id}">'),
    ("HiddenField", "HiddenField", '<input type="hidden" {s}name="{id}" id="{id}" value="{id}">'),
    ("InputImage", "InputImage", '<input type="image" {s}src="" name="{id}" id="{id}" value="{id}">'),
    ("List", "List", '<select {s}id="{id}" name="{id}" value="{id}" size=4><option value="List"></select>'),
]
TOOL_OF = {t: (b, h) for t, b, h in TOOLS}


def tool_html(tool, ident, left=None, top=None):
    """the HTML a tool inserts with that ID; left / top (pixels): absolutely positioned (VB6's "Absolute Position
    Mode")"""
    base, tpl = TOOL_OF[tool]
    s = "" if left is None else f'style="Position: absolute; left: {int(left)}px; top: {int(top)}px;" '
    return tpl.replace("{s}", s).replace("{id}", ident)


# ---------------------------------------------------------------------------------------------------- the tree
VOID = {"AREA", "BASE", "BASEFONT", "BGSOUND", "BR", "COL", "EMBED", "FRAME", "HR", "IMG", "INPUT", "ISINDEX", "KEYGEN",
        "LINK", "META", "PARAM", "SOURCE", "TRACK", "WBR"}
RAW = {"SCRIPT", "STYLE", "XMP", "TEXTAREA", "TITLE"}
# a line break before them (IE's classic serialization: a2s "<HTML>\r\n<HEAD>", "</HEAD>\r\n<BODY>\r\n<P>")
BLOCK = {"HEAD", "BODY", "P", "DIV", "H1", "H2", "H3", "H4", "H5", "H6", "PRE", "BLOCKQUOTE", "ADDRESS", "CENTER",
         "TABLE", "THEAD", "TBODY", "TFOOT", "TR", "TD", "TH", "CAPTION", "UL", "OL", "LI", "DL", "DT", "DD", "DIR",
         "MENU", "FORM", "HR", "FIELDSET", "META", "LINK", "STYLE", "SCRIPT", "NOSCRIPT", "LISTING", "PLAINTEXT",
         "XMP", "MAP", "OBJECT", "FRAMESET", "FRAME", "IFRAME", "COLGROUP", "BASE"}
# whitespace between their children means nothing
NO_TEXT = {"HTML", "HEAD", "TABLE", "THEAD", "TBODY", "TFOOT", "TR", "UL", "OL", "DL", "SELECT", "COLGROUP",
           "FRAMESET", "MAP"}
WS = " \t\r\n\f"
HEAD_ONLY = {"TITLE", "META", "LINK", "BASE", "STYLE"}
# IE writes these without a value, in capitals (CHECKED)
BOOLEAN = {"checked", "disabled", "selected", "readonly", "multiple", "nowrap", "noshade", "compact", "defer",
           "ismap", "declare", "noresize", "hidden"}
# an end tag implied by a start tag (P before a block, LI before LI ...)
CLOSES = {"P": {"P", "DIV", "H1", "H2", "H3", "H4", "H5", "H6", "PRE", "BLOCKQUOTE", "ADDRESS", "CENTER", "TABLE",
                "UL", "OL", "DL", "DIR", "MENU", "FORM", "HR", "FIELDSET", "LISTING", "XMP"},
          "LI": {"LI"}, "OPTION": {"OPTION", "OPTGROUP"}, "DT": {"DT", "DD"}, "DD": {"DT", "DD"},
          "TD": {"TD", "TH", "TR"}, "TH": {"TD", "TH", "TR"}, "TR": {"TR"}}


class Node:
    __slots__ = ("kind", "tag", "attrs", "children", "text", "parent", "decls")

    def __init__(self, kind, tag="", attrs=None, text=""):
        self.kind = kind                        # "el", "text", "comment", "decl"
        self.tag = tag
        self.attrs = attrs if attrs is not None else []     # [[name, value]] (value None: a bare attribute)
        self.children = []
        self.text = text
        self.parent = None
        self.decls = []

    def add(self, n):
        n.parent = self
        self.children.append(n)
        return n

    def elements(self):
        return [c for c in self.children if c.kind == "el"]

    def get(self, name, default=None):
        for k, v in self.attrs:
            if k.lower() == name.lower():
                return v if v is not None else ""
        return default

    def set(self, name, value):
        """an attribute (None: removed)"""
        for i, (k, v) in enumerate(self.attrs):
            if k.lower() == name.lower():
                if value is None:
                    del self.attrs[i]
                else:
                    self.attrs[i] = [k, value]
                return
        if value is not None:
            self.attrs.append([name.lower(), value])

    @property
    def id(self):
        return self.get("id") or ""

    def walk(self):
        yield self
        for c in self.children:
            yield from c.walk()

    def inner_text(self):
        return "".join(n.text for n in self.walk() if n.kind == "text")


class _Parser(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.decls = []
        self.root = Node("el", "HTML")
        self.head = self.body = None
        self.stack = [self.root]
        self.seen_html = False

    def _cur(self):
        return self.stack[-1]

    def _ensure_head(self):
        if self.head is None:
            self.head = self.root.add(Node("el", "HEAD"))
        return self.head

    def _ensure_body(self):
        if self.body is None:
            self._ensure_head()
            self.body = self.root.add(Node("el", "BODY"))
        return self.body

    def _place(self, tag):
        """where a start tag goes: the head or the body (the elements of the head only before the body)"""
        cur = self._cur()
        if cur is self.root:
            if tag in HEAD_ONLY or (tag == "SCRIPT" and self.body is None):
                self.stack.append(self._ensure_head())
            else:
                self.stack.append(self._ensure_body())
        elif cur is self.head and tag not in HEAD_ONLY and tag not in ("SCRIPT", "NOSCRIPT", "OBJECT"):
            self.stack.pop()
            self.stack.append(self._ensure_body())

    def handle_decl(self, decl):
        if not self.seen_html and self.head is None:
            self.decls.append(decl)

    def handle_starttag(self, tag, attrs):
        tag = tag.upper()
        if tag == "HTML":
            self.seen_html = True
            for k, v in attrs:
                self.root.set(k, v)
            return
        if tag == "HEAD":
            h = self._ensure_head()
            for k, v in attrs:
                h.set(k, v)
            if self._cur() is self.root:
                self.stack.append(h)
            return
        if tag == "BODY":
            if self._cur() is self.head:
                self.stack.pop()
            b = self._ensure_body()
            for k, v in attrs:
                b.set(k, v)
            if self._cur() is self.root:
                self.stack.append(b)
            return
        self._place(tag)
        # implied end tags
        while len(self.stack) > 1:
            top = self._cur().tag
            if top in CLOSES and tag in CLOSES[top]:
                self.stack.pop()
                continue
            break
        n = self._cur().add(Node("el", tag, [[k.lower(), v] for k, v in attrs]))
        if tag not in VOID:
            self.stack.append(n)

    def handle_startendtag(self, tag, attrs):
        self.handle_starttag(tag, attrs)
        if tag.upper() not in VOID and tag.upper() not in ("HTML", "HEAD", "BODY") and self._cur().tag == tag.upper():
            self.stack.pop()

    def handle_endtag(self, tag):
        tag = tag.upper()
        if tag in ("HTML", "BODY", "HEAD"):
            if tag == "HEAD" and self._cur() is self.head:
                self.stack.pop()
            return
        for i in range(len(self.stack) - 1, 0, -1):
            if self.stack[i].tag == tag:
                del self.stack[i:]
                return

    def handle_data(self, data):
        cur = self._cur()
        if not data.strip(WS) and (cur is self.root or cur is self.head or cur.tag in NO_TEXT):
            return
        if cur is self.root or cur is self.head and data.strip(WS):
            if cur is self.head:
                self.stack.pop()
            self.stack.append(self._ensure_body())
            cur = self._cur()
        if cur.children and cur.children[-1].kind == "text":
            cur.children[-1].text += data
        else:
            cur.add(Node("text", text=data))

    def handle_comment(self, data):
        cur = self._cur()
        cur.add(Node("comment", text=data))


def parse(html):
    """the tree of a page (str or bytes): the HTML element with its HEAD and BODY, the declarations before it"""
    if isinstance(html, (bytes, bytearray)):
        html = bytes(html).decode("cp1252", "replace")
    p = _Parser()
    p.feed(html)
    p.close()
    p._ensure_body()
    p.root.decls = p.decls
    return p.root


def from_json(j, parent=None):
    """the tree of the designer's page (Qt WebEngine): ["e", tag, [[name, value]...], [children]] / ["t", text] /
    ["c", text]"""
    if j[0] == "e":
        n = Node("el", j[1].upper(), [[k.lower(), v] for k, v in j[2]])
        for c in j[3]:
            x = from_json(c)
            if x is not None:
                n.add(x)
        return n
    if j[0] == "t":
        return Node("text", text=j[1])
    if j[0] == "c":
        return Node("comment", text=j[1])
    return None


# ---------------------------------------------------------------------------------------------------- writing
_UNQUOTED = re.compile(r"^[A-Za-z0-9_.\-#]+$")


def _esc_text(s):
    s = s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace("\u00a0", "&nbsp;")
    return s.replace("\r\n", "\n").replace("\n", "\r\n")


def _attr(k, v):
    if v is None or (k in BOOLEAN and (v == "" or v.lower() == k)):
        return " " + k.upper() if k in BOOLEAN else " " + k
    v = v.replace("&", "&amp;").replace("\u00a0", "&nbsp;")
    if _UNQUOTED.match(v):
        return f" {k}={v}"
    if '"' in v and "'" not in v:
        return f" {k}='{v}'"
    return f' {k}="' + v.replace('"', "&quot;") + '"'


def _skip(n, i, sibs):
    """whitespace that means nothing (between blocks, inside a table ...)"""
    if n.kind != "text" or n.text.strip(WS):
        return False
    p = n.parent
    if p is None or p.tag in NO_TEXT or p.tag in ("BODY", "HEAD", "HTML"):
        return True
    prev = sibs[i - 1] if i > 0 else None
    nxt = sibs[i + 1] if i + 1 < len(sibs) else None
    return (prev is None or prev.kind == "el" and prev.tag in BLOCK) or (nxt is None or nxt.kind == "el" and nxt.tag in BLOCK)


def _write(n, out):
    if n.kind == "text":
        out.append(n.text if n.parent is not None and n.parent.tag in ("SCRIPT", "STYLE", "XMP") else _esc_text(n.text))
        return
    if n.kind == "comment":
        out.append(f"<!--{n.text}-->")
        return
    if n.tag in BLOCK:
        out.append("\r\n")
    out.append("<" + n.tag + "".join(_attr(k, v) for k, v in n.attrs) + ">")
    if n.tag in VOID:
        return
    sibs = n.children
    for i, c in enumerate(sibs):
        if not _skip(c, i, sibs):
            _write(c, out)
    out.append(f"</{n.tag}>")


def serialize(root):
    """the page as VB6's designer saves it (a2s: no DOCTYPE, IE's classic serialization, CR LF at the end)"""
    out = ["<HTML" + "".join(_attr(k, v) for k, v in root.attrs) + ">"]
    for c in root.elements():
        _write(c, out)
    out.append("</HTML>\r\n")
    return "".join(out)


def to_bytes(text):
    return text.encode("cp1252", "xmlcharrefreplace")


# ---------------------------------------------------------------------------------------------------- finding
def path_of(root, node):
    p = []
    while node is not None and node is not root:
        par = node.parent
        if par is None:
            return None
        p.insert(0, par.elements().index(node))
        node = par
    return p


def at_path(root, path):
    n = root
    for i in path or []:
        els = n.elements() if n is not None else []
        if i >= len(els):
            return None
        n = els[i]
    return n


def body_of(root):
    return next((c for c in root.elements() if c.tag == "BODY"), None)


def ids(root):
    """the IDs of the page, in their order"""
    return [n.id for n in root.walk() if n.kind == "el" and n.id]


def unique_id(root, base, taken=()):
    have = {i.lower() for i in ids(root)} | {t.lower() for t in taken}
    k = 1
    while f"{base}{k}".lower() in have:
        k += 1
    return f"{base}{k}"


ID_RE = re.compile(r"^[A-Za-z][A-Za-z0-9_]{0,39}$")
# the object box of the Properties window names an element by its ID and its dispinterface (VB6 on WinXP, DEV-61/xp:
# "DispHTMLBody" for a BODY without an ID)
IFACE = {"INPUT": "DispHTMLInputElement", "A": "DispHTMLAnchorElement", "IMG": "DispHTMLImg",
         "SELECT": "DispHTMLSelectElement", "TEXTAREA": "DispHTMLTextAreaElement", "P": "DispHTMLParaElement",
         "DIV": "DispHTMLDivElement", "SPAN": "DispHTMLSpanElement", "HR": "DispHTMLHRElement", "TABLE": "DispHTMLTable",
         "TD": "DispHTMLTableCell", "TH": "DispHTMLTableCell", "TR": "DispHTMLTableRow", "FORM": "DispHTMLFormElement",
         "BODY": "DispHTMLBody", "BUTTON": "DispHTMLButtonElement", "OPTION": "DispHTMLOptionElement",
         "LI": "DispHTMLLIElement", "UL": "DispHTMLUListElement", "OL": "DispHTMLOListElement",
         "H1": "DispHTMLHeaderElement", "H2": "DispHTMLHeaderElement", "H3": "DispHTMLHeaderElement",
         "H4": "DispHTMLHeaderElement", "H5": "DispHTMLHeaderElement", "H6": "DispHTMLHeaderElement",
         "FONT": "DispHTMLFontElement", "B": "DispHTMLPhraseElement", "I": "DispHTMLPhraseElement",
         "U": "DispHTMLPhraseElement", "STRONG": "DispHTMLPhraseElement", "EM": "DispHTMLPhraseElement",
         "BR": "DispHTMLBRElement", "LABEL": "DispHTMLLabelElement", "PRE": "DispHTMLPreElement",
         "BLOCKQUOTE": "DispHTMLBlockElement", "ADDRESS": "DispHTMLBlockElement", "CENTER": "DispHTMLBlockElement"}


def iface_of(n):
    return IFACE.get(n.tag, "DispHTMLGenericElement")


def label_of(n, detail=False):
    """the name of an element in the designer's tree, as VB6's designer writes it ("%s (%s)", "%s %s (%s)": BODY (abc)
    with Show Details, DEV-61/xp): its tag, its ID, and with Show Details its text in parentheses"""
    s = n.tag + (" " + n.id if n.id else "")
    if detail:
        s += " (" + n.inner_text().replace("\r", "").replace("\n", "") + ")"
    return s


# ---------------------------------------------------------------------------------------------------- the .Dsr
PROP_ORDER = ["ClientHeight", "ClientLeft", "ClientTop", "ClientWidth", "_ExtentX", "_ExtentY", "SourceFile",
              "BuildFile", "BuildMode", "TypeLibCookie", "AsyncLoad", "id", "ShowBorder", "ShowDetail", "AbsPos"]
DEFAULTS = {"ClientHeight": 4110, "ClientLeft": 1815, "ClientTop": 1545, "ClientWidth": 7215, "_ExtentX": 12726,
            "_ExtentY": 7250, "SourceFile": "", "BuildFile": "", "BuildMode": 0, "TypeLibCookie": 1, "AsyncLoad": False,
            "id": "DHTMLPage1", "ShowBorder": True, "ShowDetail": True, "AbsPos": False}
BOOLS = {"AsyncLoad", "ShowBorder", "ShowDetail", "AbsPos"}


def _val(v, d):
    if isinstance(d, bool):
        try:
            return int(str(v).split("'")[0].strip() or 0) != 0
        except ValueError:
            return str(v).strip().lower() == "true"
    if isinstance(d, int):
        try:
            return int(float(str(v).split("'")[0].strip() or 0))
        except ValueError:
            return d
    return "" if v is None else str(v)


def _line(name, value):
    if isinstance(value, bool):
        v = "-1  'True" if value else "0   'False"
    elif isinstance(value, int):
        v = str(value)
    else:
        v = '"' + str(value).replace('"', '""') + '"'
    return f"   {name:<16}=   {v}"


class PageModel:
    """the properties of a DHTML page (.Dsr)"""

    def __init__(self, sf=None, name="DHTMLPage1"):
        self.sf = sf
        self.name = sf.root.name if sf is not None and sf.root is not None else name
        self.props = dict(DEFAULTS)
        self.props["id"] = self.name
        self.dsx = self.name + ".dsx"
        if sf is None or sf.root is None:
            return
        for it in sf.root.items:
            if not isinstance(it, Property):
                continue
            k = next((p for p in PROP_ORDER if p.lower() == it.name.lower()), None)
            if k is not None:
                self.props[k] = _val(it.value, DEFAULTS[k])
            elif it.name.lower() == "htmldocument":
                self.dsx = getattr(it.value, "file", None) or self.dsx

    def header_lines(self):
        L = ["VERSION 5.00", f"Begin {DHTML_GUID} {self.name} "]
        L += [_line(k, self.props[k]) for k in PROP_ORDER]
        L += [f'   HTMLDocument    =   "{self.dsx}":0000', "End"]
        return L

    def text(self):
        return "\n".join(self.header_lines())

    def apply(self):
        new = parse_source(self.text().replace("\n", "\r\n"), None, "Designer", True, self.sf.encoding)
        self.sf.root = new.root
        self.sf.version = new.version or self.sf.version


def new_page_text(name):
    """a new page as Project > Add DHTML Page / the DHTML Application template make it (a1)"""
    m = PageModel(name=name)
    m.props["TypeLibCookie"] = 1
    return (m.text() + f'\nAttribute VB_Name = "{name}"\nAttribute VB_GlobalNameSpace = False\n'
            "Attribute VB_Creatable = True\nAttribute VB_PredeclaredId = False\nAttribute VB_Exposed = True\n")


def kind_is_dhtml(sf):
    return sf is not None and sf.root is not None and (sf.root.type_name or "").upper() == DHTML_GUID


def module_dir(module):
    p = getattr(module, "path", None) or getattr(getattr(module, "project", None), "path", None)
    return os.path.dirname(p) if p else None


def source_path(module, source):
    """the file of SourceFile (relative: to the .Dsr's folder)"""
    if not source:
        return None
    s = source.replace("\\", "/")
    if os.path.isabs(s) or re.match(r"^[A-Za-z]:", source):
        if re.match(r"^[A-Za-z]:", source) and os.name != "nt":
            from lbvc.designers import _find_near
            return _find_near(getattr(module, "path", None) or "x", source) or s
        return s
    base = module_dir(module) or os.getcwd()
    return os.path.join(base, s)


def read_html(module):
    """the bytes of a page's HTML: the .dsx the designer changed, the SourceFile, or the .dsx on disk; a new page's
    (VB6's) when there is none"""
    from lbvc.designers import dsx_html
    m = PageModel(module.sf)
    ext = getattr(module, "dhtml_external", None)
    if ext is not None:
        return ext[1]
    if m.props["SourceFile"]:
        p = source_path(module, m.props["SourceFile"])
        if p and os.path.isfile(p):
            with open(p, "rb") as f:
                return f.read()
    data = getattr(module, "dsx_data", None)
    if data is None and getattr(module, "path", None):
        from lbvc.project.fsutil import ci_path
        f = ci_path(os.path.join(os.path.dirname(module.path), m.dsx))
        if os.path.isfile(f):
            with open(f, "rb") as fh:
                data = fh.read()
    html = dsx_html(data) if data else None
    return html if html is not None else NEW_HTML


# ---------------------------------------------------------------------------------------------------- the code window
# the objects of a page in the code window and their events (VB6: DHTMLPage, BaseWindow, Document and every element
# with an ID; the events of MSHTML's event interfaces, a Function ... As Boolean for those that return a value - the
# value False cancels what the browser does next)
B = "\x00Boolean"
PAGE_EVENTS = [("Initialize", ""), ("Load", ""), ("Terminate", ""), ("Unload", "")]
WINDOW_EVENTS = [("onafterprint", ""), ("onbeforeprint", ""), ("onbeforeunload", ""), ("onblur", ""),
                 ("onerror", "ByVal description As String, ByVal url As String, ByVal line As Long"),
                 ("onfocus", ""), ("onhelp", B), ("onload", ""), ("onresize", ""), ("onscroll", ""), ("onunload", "")]
_BOOL_EVENTS = {"onhelp", "onclick", "ondblclick", "onkeypress", "onselectstart", "ondragstart", "onbeforeupdate",
                "onerrorupdate", "onrowexit", "ondrag", "ondragenter", "ondragover", "ondrop", "onbeforecut", "oncut",
                "onbeforecopy", "oncopy", "onbeforepaste", "onpaste", "oncontextmenu", "onbeforeeditfocus",
                "oncontrolselect", "onmovestart", "onresizestart", "onmousewheel", "onbeforeactivate",
                "onbeforedeactivate", "onstop", "onsubmit", "onreset"}
_ELEMENT = ["onactivate", "onafterupdate", "onbeforeactivate", "onbeforecopy", "onbeforecut", "onbeforedeactivate",
            "onbeforeeditfocus", "onbeforepaste", "onbeforeupdate", "onblur", "oncellchange", "onclick",
            "oncontextmenu", "oncontrolselect", "oncopy", "oncut", "ondataavailable", "ondatasetchanged",
            "ondatasetcomplete", "ondblclick", "ondeactivate", "ondrag", "ondragend", "ondragenter", "ondragleave",
            "ondragover", "ondragstart", "ondrop", "onerrorupdate", "onfilterchange", "onfocus", "onfocusin",
            "onfocusout", "onhelp", "onkeydown", "onkeypress", "onkeyup", "onlayoutcomplete", "onlosecapture",
            "onmousedown", "onmouseenter", "onmouseleave", "onmousemove", "onmouseout", "onmouseover", "onmouseup",
            "onmousewheel", "onmove", "onmoveend", "onmovestart", "onpage", "onpaste", "onpropertychange",
            "onreadystatechange", "onresize", "onresizeend", "onresizestart", "onrowenter", "onrowexit",
            "onrowsdelete", "onrowsinserted", "onscroll", "onselectstart"]
_DOCUMENT = ["onactivate", "onafterupdate", "onbeforeactivate", "onbeforedeactivate", "onbeforeeditfocus",
             "onbeforeupdate", "oncellchange", "onclick", "oncontextmenu", "oncontrolselect", "ondataavailable",
             "ondatasetchanged", "ondatasetcomplete", "ondblclick", "ondeactivate", "ondragstart", "onerrorupdate",
             "onfocusin", "onfocusout", "onhelp", "onkeydown", "onkeypress", "onkeyup", "onmousedown", "onmousemove",
             "onmouseout", "onmouseover", "onmouseup", "onmousewheel", "onpropertychange", "onreadystatechange",
             "onrowenter", "onrowexit", "onrowsdelete", "onrowsinserted", "onselectionchange", "onselectstart",
             "onstop"]
_EXTRA = {"INPUT": [("onchange", B), ("onselect", "")], "TEXTAREA": [("onchange", ""), ("onselect", "")],
          "SELECT": [("onchange", "")], "FORM": [("onreset", B), ("onsubmit", B)],
          "IMG": [("onabort", ""), ("onerror", ""), ("onload", "")], "BODY": [("onselect", "")]}


def _evs(names):
    return [(n, B if n in _BOOL_EVENTS else "") for n in names]


def events(kind, tag=None):
    """[(event, params)] of an object of a page: "page", "window", "document" or "element" (its tag)"""
    if kind == "page":
        return list(PAGE_EVENTS)
    if kind == "window":
        return list(WINDOW_EVENTS)
    if kind == "document":
        return _evs(_DOCUMENT)
    return sorted(_evs(_ELEMENT) + _EXTRA.get((tag or "").upper(), []), key=lambda e: e[0])


def code_objects(module):
    """[(name, kind, tag)] of the code window: BaseWindow, DHTMLPage, Document, then the elements with an ID"""
    out = [("BaseWindow", "window", None), ("DHTMLPage", "page", None), ("Document", "document", None)]
    try:
        root = parse(read_html(module))
    except Exception:                           # noqa: BLE001 - a page that can't be read: the page's objects only
        return out
    seen = set()
    for n in root.walk():
        if n.kind == "el" and n.id and n.id.lower() not in seen and ID_RE.match(n.id):
            seen.add(n.id.lower())
            out.append((n.id, "element", n.tag))
    return out


# ---------------------------------------------------------------------------------------------------- styles
def style_get(style, name):
    for part in (style or "").split(";"):
        k, _, v = part.partition(":")
        if k.strip().lower() == name.lower():
            return v.strip()
    return None


def style_set(style, name, value):
    """the style text with one property changed (None: removed), as IE writes it ("POSITION: absolute; LEFT: 10px")"""
    parts, done = [], False
    for part in (style or "").split(";"):
        k, _, v = part.partition(":")
        if not k.strip():
            continue
        if k.strip().lower() == name.lower():
            done = True
            if value is not None:
                parts.append(f"{k.strip()}: {value}")
        else:
            parts.append(f"{k.strip()}: {v.strip()}")
    if not done and value is not None:
        parts.append(f"{name.upper()}: {value}")
    return "; ".join(parts)
