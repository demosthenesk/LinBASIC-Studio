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

# the HTML tab of the Toolbox: (tool, the base of the IDs it gives, the HTML it inserts). VB6's designer
# (MSHtmPgd.dll, VB-TESTS/DEV-61b): the item "DHTMLPage.<n>" of the Toolbox, its HTML (a wsprintf format: the first
# %s the style, every other %s the ID - a button's value and a link's text are its ID), its ID "<base><k>" with k
# from 1 ("%.117s%lu") while the page has that name
TOOLS = [
    ("Pointer", None, None),
    ("Button", "Button", '<input type="button" %s name="%s" id="%s" value="%s">'),
    ("SubmitButton", "SubmitButton", '<input type="submit" %s name="%s" id="%s" value="%s">'),
    ("ResetButton", "ResetButton", '<input type="reset" %s name="%s" id="%s" value="%s">'),
    ("TextField", "TextField", '<input type="text" %s name="%s" id="%s" value="%s">'),
    ("TextArea", "TextArea", '<textarea rows=4 cols=25 %s name="%s" id="%s">TextArea</textarea>'),
    ("PasswordField", "PasswordField", '<input type="password" %s name="%s" id="%s" value="%s">'),
    ("Option", "Option", '<input type="radio" %s name="%s" id="%s" value="%s">'),
    ("Checkbox", "Checkbox", '<input type="checkbox" %s name="%s" id="%s" value="%s">'),
    ("Select", "Select", '<select %s id="%s" name="%s" value="%s"><option value="Select">Select</select>'),
    ("Image", "Image", '<img %s src="" id="%s" name="%s">'),
    ("Hyperlink", "Hyperlink", '<a href="" %s id="%s" name="%s">%s</a>'),
    ("HorizontalRule", "HorizontalRule", '<hr %s id="%s">'),
    ("FileUpload", "FileUpload", '<input type="file" %s name="%s" id="%s" value="%s">'),
    ("HiddenField", "HiddenField", '<input type="hidden" %s name="%s" id="%s" value="%s">'),
    ("InputImage", "InputImage", '<input type="image" %s src="" name="%s" id="%s" value="%s">'),
    ("List", "List", '<select %s id="%s" name="%s" value="%s" size=4><option value="List"></select>'),
]
TOOL_OF = {t: (b, h) for t, b, h in TOOLS}


def tool_style(size=None, pos=None):
    """the style VB6's designer gives an element it inserts: STYLE="%s %s" of the size drawn ("Width: %d px; Height:
    %d px;") and, in Absolute Position Mode, the place ("Position: absolute; left: %d px; top: %d px;"); none when the
    tool was double-clicked (and the first %s of the HTML is empty: two spaces)"""
    if size is None and pos is None:
        return ""
    a = "Width: %d px; Height: %d px;" % (int(size[0]), int(size[1])) if size is not None else ""
    b = "Position: absolute; left: %d px; top: %d px;" % (int(pos[0]), int(pos[1])) if pos is not None else ""
    return 'STYLE="%s %s"' % (a, b)


def tool_html(tool, ident, left=None, top=None, size=None):
    """the HTML a tool inserts with that ID, as VB6's designer makes it; left / top (pixels): absolutely positioned
    (Absolute Position Mode), size: (width, height) drawn. A hyperlink never has the style (VB6)"""
    base, tpl = TOOL_OF[tool]
    s = "" if tool == "Hyperlink" else tool_style(size, None if left is None else (left, top))
    return tpl % tuple([s] + [ident] * (tpl.count("%s") - 1))


# ---------------------------------------------------------------------------------------------------- the IE version
# VB6's designer edits and saves the page with the MSHTML of the computer's Internet Explorer: Tools > Options >
# Environment > DHTML Page Designer ("11": Windows 7 and later, "7": Windows XP; LBSTUDIO_DHTML_IE for the tests)
IE = "11"


def set_ie(v):
    global IE
    IE = "7" if str(v).strip() == "7" else "11"


def ie():
    e = os.environ.get("LBSTUDIO_DHTML_IE", "").strip()
    return e if e in ("7", "11") else IE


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
    __slots__ = ("kind", "tag", "attrs", "children", "text", "parent", "decls", "raw", "end")

    def __init__(self, kind, tag="", attrs=None, text=""):
        self.kind = kind                        # "el", "text", "comment", "decl"
        self.tag = tag
        self.attrs = attrs if attrs is not None else []     # [[name, value]] (value None: a bare attribute)
        self.children = []
        self.text = text
        self.parent = None
        self.decls = []
        # (Phase 61b) the start tag as the source has it: MSHTML keeps it while the element is not changed
        # (VB-TESTS/DEV-61b t5x, t5w); its end: "explicit" (in the source), "implied" (ended by the start of another
        # element: none written, as MSHTML), None (written)
        self.raw = None
        self.end = None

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
        """an attribute (None: removed); the element is then written as MSHTML writes a changed one"""
        self.raw = None
        for i, (k, v) in enumerate(self.attrs):
            if k.lower() == name.lower():
                if value is None:
                    del self.attrs[i]
                else:
                    self.attrs[i] = [k, value]
                return
        if value is not None:
            self.attrs.append([name, value])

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
            self.root.raw = self.get_starttag_text()
            return
        if tag == "HEAD":
            h = self._ensure_head()
            for k, v in attrs:
                h.set(k, v)
            h.raw = self.get_starttag_text()
            if self._cur() is self.root:
                self.stack.append(h)
            return
        if tag == "BODY":
            if self._cur() is self.head:
                self.stack.pop()
            b = self._ensure_body()
            for k, v in attrs:
                b.set(k, v)
            b.raw = self.get_starttag_text()
            if self._cur() is self.root:
                self.stack.append(b)
            return
        self._place(tag)
        # implied end tags
        while len(self.stack) > 1:
            top = self._cur().tag
            if top in CLOSES and tag in CLOSES[top]:
                self.stack.pop().end = "implied"
                continue
            break
        n = self._cur().add(Node("el", tag, [[k.lower(), v] for k, v in attrs]))
        n.raw = self.get_starttag_text()
        if tag not in VOID:
            self.stack.append(n)

    def handle_startendtag(self, tag, attrs):
        self.handle_starttag(tag, attrs)
        if tag.upper() not in VOID and tag.upper() not in ("HTML", "HEAD", "BODY") and self._cur().tag == tag.upper():
            self.stack.pop()

    def handle_endtag(self, tag):
        tag = tag.upper()
        if tag in ("HTML", "BODY"):
            self.ended = True                   # (the white space after </BODY> </HTML>: MSHTML writes its own)
        if tag in ("HTML", "BODY", "HEAD"):
            if tag == "HEAD" and self._cur() is self.head:
                self.stack.pop()
            return
        for i in range(len(self.stack) - 1, 0, -1):
            if self.stack[i].tag == tag:
                self.stack[i].end = "explicit"
                del self.stack[i:]
                return
        if tag == "P" and self.body is not None:    # (a </P> with no P open: an empty P, as MSHTML - t5x)
            cur = self._cur()
            if cur is self.root or cur is self.head:
                cur = self._ensure_body()
            cur.add(Node("el", "P")).end = "explicit"

    def handle_data(self, data):
        cur = self._cur()
        if not data.strip(WS) and getattr(self, "ended", False):
            return
        if not data.strip(WS) and (cur is self.root or cur is self.head or cur.tag in NO_TEXT):
            # (kept where the source has it - MSHTML keeps the source's white space between the elements it keeps;
            # nothing before <HTML>'s first element)
            if cur is self.root and not cur.children and self.seen_html and self.head is None:
                cur.text += data                # (between <HTML> and <HEAD>: kept with the HTML element)
            elif cur.children or cur is not self.root:
                cur.add(Node("text", text=data)) if not (cur.children and cur.children[-1].kind == "text") \
                    else setattr(cur.children[-1], "text", cur.children[-1].text + data)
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


# (Phase 61b) MSHTML's save keeps the start tag of an element that was not changed as the source has it (VB-TESTS/
# DEV-61b t5x: IE 7, t5w: IE 11): a tool's HTML stays as VB6's designer inserted it; what it rewrites in such a tag:
# a default type="text" and a file field's value go (the runs of white space stay where they were, the attributes
# move), the style becomes IE's (capitals, "50px", IE's order; the tag one character shorter, the difference as
# spaces after the next attribute's name), TEXTAREA is written anew, the first OPTION of a single SELECT gets
# "selected"; IE 11 writes every end tag in capitals, IE 7 as the start tag is written
_ATTR_RE = re.compile(r"""(\s+)([^\s=>/"']+)((?:\s*=\s*)(?:"[^"]*"|'[^']*'|[^\s>]*))?""")
# the order of IE's style text (the observed ones: the properties of the tools' styles; others after them)
STYLE_ORDER = {"11": ["height", "width", "position", "left", "top"],
               "7": ["left", "width", "position", "top", "height"]}
TEXTAREA_ORDER = {"11": ["id", "rows", "cols", "name"], "7": ["id", "name", "rows", "cols"]}


def ie_style(text, version=None):
    """a style attribute as MSHTML writes it: "HEIGHT: 30px; WIDTH: 100px; POSITION: absolute" (VB6's own template
    "Width: 100 px;" included)"""
    order = STYLE_ORDER[version or ie()]
    parts = []
    for part in (text or "").split(";"):
        k, _, v = part.partition(":")
        k, v = k.strip(), v.strip()
        if not k:
            continue
        v = re.sub(r"(-?\d+(?:\.\d+)?)\s+(px|pt|em|ex|in|cm|mm|pc|%)\b", r"\1\2", v, flags=re.I)
        parts.append((k.lower(), k.upper(), v))
    rank = {k: i for i, k in enumerate(order)}
    keyed = sorted(enumerate(parts), key=lambda ip: (rank.get(ip[1][0], len(order)), ip[0]))
    return "; ".join(f"{u}: {v}" for _, (_, u, v) in keyed)


def _tokens(raw):
    """a start tag's text: (head "<input", [[ws, name, rest]], tail "" before ">", close ">")"""
    m = re.match(r"<[^\s>/]+", raw)
    head = m.group(0) if m else raw
    close = "/>" if raw.endswith("/>") else ">"
    body = raw[len(head):len(raw) - len(close)]
    toks, pos = [], 0
    for a in _ATTR_RE.finditer(body):
        if a.start() != pos:
            break
        toks.append([a.group(1), a.group(2), a.group(3) or ""])
        pos = a.end()
    return head, toks, body[pos:], close


def _value_of(rest):
    v = rest.split("=", 1)[1].strip() if "=" in rest else ""
    return v[1:-1] if len(v) >= 2 and v[0] == v[-1] and v[0] in "\"'" else v


def _raw_tag(n, version):
    head, toks, tail, close = _tokens(n.raw)
    names = [t[1].lower() for t in toks]

    def drop(k):
        nonlocal tail
        runs = [t[0] for t in toks]
        del toks[k]
        for i, t in enumerate(toks):
            t[0] = runs[i]
        tail = runs[-1] + tail
    if n.tag == "INPUT":
        typ = (n.get("type") or "").lower()
        if typ == "text" and "type" in names:
            drop(names.index("type"))
        elif typ == "file" and "value" in names:
            drop(names.index("value"))
        names = [t[1].lower() for t in toks]
    before = len(head) + sum(len(t[0]) + len(t[1]) + len(t[2]) for t in toks) + len(tail) + len(close)
    if "style" in names:
        i = names.index("style")
        old = _value_of(toks[i][2])
        new = ie_style(old, version)
        if new != old:
            q = toks[i][2].split("=", 1)[1].lstrip()[:1]
            q = q if q in "\"'" else '"'
            toks[i][2] = f"={q}{new}{q}"
            tail = ""
            now = len(head) + sum(len(t[0]) + len(t[1]) + len(t[2]) for t in toks) + len(close)
            pad = " " * max(0, before - 1 - now)
            if i + 1 < len(toks):
                toks[i + 1][1] += pad
            else:
                tail = pad
    if n.tag == "OPTION" and n.get("selected") is None and _first_option(n):
        if version == "7":
            tail += " selected \r\n "
        else:
            tail += " \r\n  selected"
    return head + "".join(t[0] + t[1] + t[2] for t in toks) + tail + close


def _first_option(n):
    """the first OPTION of a SELECT that shows one line (MSHTML marks it selected when it saves the page)"""
    sel = n.parent
    while sel is not None and sel.tag not in ("SELECT", "BODY"):
        sel = sel.parent
    if sel is None or sel.tag != "SELECT" or sel.get("multiple") is not None:
        return False
    try:
        if int(sel.get("size") or "1") > 1:
            return False
    except ValueError:
        pass
    opts = [x for x in sel.walk() if x.kind == "el" and x.tag == "OPTION"]
    return bool(opts) and opts[0] is n and not any(o.get("selected") is not None for o in opts)


_CANON = {}


def canon_attr(k, version):
    """an attribute's name as MSHTML writes it: its property's (tabIndex, maxLength, cellPadding ...)"""
    if version not in _CANON:
        c = {}
        for props in browse(version).get("props", {}).values():
            for name, _ in props:
                if name.lower() != name and prop_attr(name) == name.lower():
                    c[name.lower()] = name
        _CANON[version] = c
    return _CANON[version].get(k, k) if k == k.lower() else k


def _classic_tag(n, version):
    attrs = [[canon_attr(k, version), v] for k, v in n.attrs]
    if n.tag == "TEXTAREA":
        order = TEXTAREA_ORDER[version]
        rank = {k: i for i, k in enumerate(order)}
        attrs = [kv for _, kv in sorted(enumerate(attrs), key=lambda ik: (rank.get(ik[1][0].lower(), len(order)), ik[0]))]
    return "<" + n.tag + "".join(_attr(k, v) for k, v in attrs) + ">"


def _verbatim(n, i, sibs, version):
    """white space between two things MSHTML kept from the source: written as the source has it (None: not such)"""
    if n.kind != "text" or n.text.strip(WS):
        return None
    p = n.parent
    prev = sibs[i - 1] if i > 0 else None
    nxt = sibs[i + 1] if i + 1 < len(sibs) else None

    def kept(x, edge):
        if x is None:
            return edge
        return x.kind == "comment" or (x.kind == "el" and (x.raw is not None or x.end == "explicit"))
    edge = p is not None and p.raw is not None
    if not (kept(prev, edge) and kept(nxt, edge)):
        return None
    if nxt is not None and nxt.kind == "comment" and version == "7":
        return ""                               # (IE 7: none before a comment - t5x)
    if version == "11" and n.text == " " and nxt is not None and nxt.kind == "el" and nxt.tag in ("A", "IMG") and \
            prev is not None and prev.kind == "el":
        return ""                               # (IE 11: the space between an element and <A> / <IMG> goes - t5w)
    return n.text.replace("\r\n", "\n").replace("\n", "\r\n")   # (Chromium's page: LF)


def _children(n, out, version):
    sibs = n.children
    for i, c in enumerate(sibs):
        v = _verbatim(c, i, sibs, version)
        if v is not None:
            out.append(v)
        elif not _skip(c, i, sibs):
            _write(c, out, version)


def _write(n, out, version="11"):
    if n.kind == "text":
        out.append(n.text if n.parent is not None and n.parent.tag in ("SCRIPT", "STYLE", "XMP") else _esc_text(n.text))
        return
    if n.kind == "comment":
        out.append(f"<!--{n.text}-->")
        return
    raw = n.raw is not None and n.tag != "TEXTAREA"
    if n.tag in BLOCK and not raw:
        out.append("\r\n")
    out.append(_raw_tag(n, version) if raw else _classic_tag(n, version))
    if n.tag in VOID:
        return
    _children(n, out, version)
    if raw and n.end == "implied":
        return                                  # (ended by the next element's start tag: MSHTML writes no end tag)
    name = n.tag
    if raw and version == "7":
        name = _tokens(n.raw)[0][1:]           # (IE 7: as the start tag is written)
    out.append(f"</{name}>")


def serialize(root, version=None):
    """the page as VB6's designer saves it through MSHTML (a2s: no DOCTYPE, IE's classic serialization, CR LF at the
    end; the elements that were not changed as the source has them; version: the Internet Explorer, ie())"""
    version = version or ie()
    out = []
    if version == "7":                          # (IE 7, DEV-61/xp a1x: the DOCTYPE kept, MSHTML's META in a new head)
        for d in getattr(root, "decls", []) or []:
            out.append(f"<!{d}>\r\n")
    out.append(_raw_tag(root, version) if root.raw is not None else
               "<HTML" + "".join(_attr(k, v) for k, v in root.attrs) + ">")
    sibs = root.children
    for i, c in enumerate(sibs):
        if version == "7" and c.kind == "el" and c.tag == "HEAD" and c.raw is None and not c.elements():
            out.append("<HEAD>\r\n" + "\r\n".join(ie7_meta()) + "</HEAD>")
            continue
        if c.kind == "el" and c.tag == "HEAD" and c.raw is not None:
            if root.raw is not None and i == 0:
                out.append(root.text)           # (the source's white space between <HTML> and <HEAD>)
            out.append(_raw_tag(c, version))
            _children(c, out, version)
            out.append("</HEAD>" if version == "11" else "</" + _tokens(c.raw)[0][1:] + ">")
            continue
        v = _verbatim(c, i, sibs, version)
        if v is not None:
            out.append(v)
        elif c.kind != "text" or c.text.strip(WS):
            _write(c, out, version)
    out.append("</HTML>\r\n")
    return "".join(out)


# the head IE 7's MSHTML writes for a page that had none (DEV-61/xp a1x: a page of VB6's new project, saved on XP);
# the code page is the computer's (here the one of the IDE's projects)
CHARSET = "windows-1252"


def ie7_meta():
    return ['<META http-equiv=Content-Type content="text/html; charset=%s">' % CHARSET,
            '<META content="MSHTML 6.00.5730.13" name=GENERATOR>']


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


# ---------------------------------------------------------------------------------------------------- the Properties
# what VB6's Properties window lists for an element and for the document, per Internet Explorer (the "browse" part of
# data/vb6/typelibs/own/MSHTML.json, tools/p61b/mkprops.py: the element's dispinterface by its tag, its properties
# [name, VARTYPE] - VB6: those of the runtime type information with a get and a put, not hidden, not an object, whose
# get succeeds; not id ("(Id)"), lang, innerHTML, innerText, outerHTML, outerText, the events - and the value each
# has on an element without attributes)
_BROWSE = {}


def browse(version=None):
    version = version or ie()
    if version not in _BROWSE:
        import json
        try:
            from lbvc.reflibs import DATA
            doc = json.load(open(os.path.join(DATA, "own", "MSHTML.json"), encoding="utf-8"))
            _BROWSE[version] = doc.get("browse", {}).get(version) or {}
        except (OSError, ValueError, ImportError):
            _BROWSE[version] = {}
    return _BROWSE[version]


def kind_key(n):
    if n.tag == "INPUT":
        return "INPUT/" + ((n.get("type") or "text").strip().lower() or "text")
    return n.tag


def iface_of(n, version=None):
    """the object box of the Properties window: the element's dispinterface (VB6: "Button1 DispHTMLInputElement",
    "DispHTMLBody")"""
    return browse(version).get("tags", {}).get(n.tag, "DispHTMLUnknownElement")


def element_props(n, version=None):
    """[(name, VARTYPE, default)] VB6's Properties window lists for an element, in its order (alphabetical)"""
    b = browse(version)
    key = kind_key(n)
    omit = set(b.get("omit", {}).get(key, []))
    dflt = b.get("defaults", {}).get(key) or b.get("defaults", {}).get(n.tag) or {}
    return [(k, vt, dflt.get(k, "")) for k, vt in b.get("props", {}).get(iface_of(n, version), []) if k not in omit]


def document_props(version=None):
    return [tuple(x) for x in browse(version).get("document", [])]


# the attribute a property of an element is written as (MSHTML: lower case, but these)
PROP_ATTR = {"className": "class", "htmlFor": "for", "httpEquiv": "http-equiv", "acceptCharset": "accept-charset",
             "xmsAcceleratorKey": "x-ms-acceleratorkey", "defaultChecked": "checked", "defaultSelected": "selected",
             "defaultValue": "value"}
# properties of the element's state, not attributes: shown, not written into the page
RUNTIME = {"scrollleft", "scrolltop", "nodevalue", "textcontent", "valueasnumber", "status", "indeterminate",
           "selectionstart", "selectionend", "selectedindex", "length", "prefix", "readystate", "ie9_value"}


def prop_attr(name):
    """the attribute of a property (None: not an attribute)"""
    if name.lower() in RUNTIME:
        return None
    if name in PROP_ATTR:
        return PROP_ATTR[name]
    if name.startswith("aria") and len(name) > 4:
        return "aria-" + name[4:].lower()
    if re.match(r"^ie\d+_", name):
        return name.split("_", 1)[1].lower()
    return name.lower()


def label_of(n, detail=False):
    """the name of an element in the designer's tree, as VB6's designer writes it (MSHtmPgd.dll, VB-TESTS/DEV-61b):
    "%s (%s)" - its tag and its text -, "%s %s (%s)" with an ID: the ID first ("Button1 INPUT ()", "BODY (abc)");
    the text is its innerText (its innerHTML when that is empty) without control characters and doubled spaces, at
    most 47 characters ("..."), cut to 48 - the ID - the tag - 4 when the whole is longer"""
    raw = n.inner_text()
    if not raw:
        out = []
        for c in n.children:
            _write(c, out, ie())
        raw = "".join(out)
    limit = 128 if n.kind == "comment" else 48
    txt = []
    i = 0
    while i < len(raw) and len(txt) < limit - 1:
        c = raw[i]
        if c == "\r" or c == "\n" or c == "\t" or ord(c) < 32:
            i += 1
            continue
        if c == " " and i + 1 < len(raw) and raw[i + 1] == " ":
            i += 1
            continue
        txt.append(c)
        i += 1
    s = "".join(txt)
    if len(txt) >= limit - 1:
        s = s[:limit - 6] + "..."
    if len(raw) + len(n.tag) + len(n.id) + len(s) >= limit:
        s = s[:max(0, limit - len(n.id) - len(n.tag) - 4)]
    return f"{n.id} {n.tag} ({s})" if n.id else f"{n.tag} ({s})"


def raw_key(n):
    """(the designer of Qt WebEngine) an element known by its tag and attributes: the start tag the source had is kept
    while they are the same"""
    return (n.tag, tuple(sorted((k.lower(), v if v is not None else "") for k, v in n.attrs)))


def dom_html(html):
    """a tool's HTML as the page of the designer shows it (Chromium does not take VB6's "10 px"): the style as MSHTML
    writes it"""
    return re.sub(r'STYLE="([^"]*)"', lambda m: 'STYLE="%s"' % ie_style(m.group(1)), html)


# the elements VB6's tree does not show (nor what is inside them)
NOT_IN_TREE = {"SCRIPT", "META", "NOSCRIPT", "HTML", "HEAD"}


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
        if not self.props["SourceFile"]:        # (VB6: a page in an external file has no .dsx - DEV-61b s3)
            L.append(f'   HTMLDocument    =   "{self.dsx}":0000')
        L.append("End")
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
