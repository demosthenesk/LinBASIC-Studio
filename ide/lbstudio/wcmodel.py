"""The WebClass designer of VB6 (IIS Applications, MSWCRUN / WBCLSDSR) kept in a .Dsr: the WebClass, its WebItems
(HTML Template WebItems and Custom WebItems), their events and the tags of the templates connected to them, as
objects the IDE edits, and back as the text VB6 writes (Phase 57, VB6 oracles VB-TESTS/DEV-57: snap/fresh, s1, s2,
o2). A WebClass .Dsr is all text (VB6 writes no .dsx for it); its .DCA is the cache of the type library that VB6 makes
again when it is missing.

The templates: an HTML Template WebItem has a copy of its .htm in the folder of the project (UsesRelativePath, the
file it came from in OriginalTemplate). The tags of a template with a URL (A HREF, FORM ACTION, IMG SRC ...) are its
"tags" (the right pane of the designer); one connected to a WebItem or to an event of the item has the URL of the
WebClass in the copy (WebClass1.ASP?WCI=Page2&amp;WCU), as VB6's designer writes it. VB6 writes the whole copy again
through MSHTML (its own way of writing HTML: lower case attributes, quotes...); here only the connected attribute
changes, and the copy is written as MSHTML writes it (mshtmlfmt.py: the rules VB6 + IE 11 show, Phase 57b)."""
import os
import re
import shutil
import uuid

from lbvc.project.source import Property, PropertyBlock, parse_source

WC_GUID = "{17016CEE-E118-11D0-94B8-00A0C91110ED}"
DIID_WEBCLASS = "{12CBA1F6-9056-11D1-8544-00A024A55AB0}"
DIID_WEBCLASS_EVENTS = "{12CBA1F5-9056-11D1-8544-00A024A55AB0}"
G_WEBITEMS = "{193556CD-4486-11D1-9C70-00C04FB987DF}"
G_WEBITEM = "{FA6A55FE-458A-11D1-9C71-00C04FB987DF}"
G_EVENTS = "{193556D1-4486-11D1-9C70-00C04FB987DF}"
G_EVENT = "{193556D3-4486-11D1-9C70-00C04FB987DF}"
G_BOUNDTAGS = "{FA6A55FA-458A-11D1-9C71-00C04FB987DF}"
G_ATTRIB = "{FA6A55FC-458A-11D1-9C71-00C04FB987DF}"
FIRST_DISPID = 1280                             # (the first WebItem, the first event of an item: DEV-57 o2)
CUSTOM_EVENT_TAGTYPE = 7536755                  # (what VB6 writes for a custom event: DEV-57 o2, Info.Detail)
# the references of an IIS Application (DEV-57 snap/fresh: the WebClass library before the designer, ASP after it)
REF_WCLIB = "*\\G{198887E2-AC76-11D0-A77C-00A024A55AB0}#1.0#0#mswcrun.dll#Microsoft WebClass Library"
REF_ASP = "*\\G{D97A6DA0-A85C-11CF-83AE-00A0C90C2BD8}#2.0#0#ASP.TLB#Microsoft Active Server Pages Object Library"
STATES = [(1, "wcNoState"), (2, "wcRetainInstance")]

# the tags of a template the designer lists, with the number of their type in TagType (VB6 Phase 57b oracles,
# VB-TESTS/DEV-57/tpl57b conn1 / conn2: every kind connected). The tags of the body only (a SCRIPT or LINK of the head
# is not listed, a LINK not at all); BODY, IMG, APPLET and OBJECT always with all their attributes, the others when
# the attribute is there.
TAG_KINDS = [  # (HTML tag, the name of its tags, TagType, the attributes with a URL)
    ("A", "Hyperlink", 0, ("HREF",)),
    ("FORM", "Form", 1, ("ACTION",)),
    ("IMG", "Img", 2, ("SRC", "DYNSRC", "LOWSRC", "USEMAP")),
    ("AREA", "Area", 3, ("HREF",)),
    ("BGSOUND", "BgSound", 4, ("SRC",)),
    ("FRAME", "Frame", 5, ("SRC",)),
    ("IFRAME", "IFrame", 6, ("SRC",)),
    ("SCRIPT", "Script", 7, ("SRC",)),
    ("EMBED", "Embed", 9, ("SRC",)),
    ("OBJECT", "Object", 11, ("CODE",)),
    ("APPLET", "Applet", 12, ("CODE",)),
    ("BODY", "Body", 14, ("BACKGROUND",)),
    ("TABLE", "Table", 16, ("BACKGROUND",)),
    ("TH", "Th", 17, ("BACKGROUND",)),
    ("TD", "Td", 18, ("BACKGROUND",)),
    ("INPUT", "Input", 20, ("SRC",)),
]
ALWAYS_LISTED = ("IMG", "BODY", "APPLET", "OBJECT")
# the kinds whose events (and connections) carry the attribute in their name: Img1Src, Img1LowSrc, Applet1Code ...
SUFFIXES = {"IMG": {"SRC": "Src", "DYNSRC": "DynSrc", "LOWSRC": "LowSrc", "USEMAP": "UseMap"},
            "APPLET": {"CODE": "Code"}, "OBJECT": {"CODE": "Code"}}
TAG_EVENT_TYPE = 1                              # (TagType of the event of a connected tag: conn1)
_KIND = {k[0]: k for k in TAG_KINDS}
NAME_RE = re.compile(r"^[A-Za-z][A-Za-z0-9_]{0,39}$")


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


def _block(block, name):
    return next((it for it in block.items if isinstance(it, PropertyBlock) and it.name.lower() == name.lower()), None)


def new_guid():
    return "{%s}" % str(uuid.uuid4()).upper()


class WcAttrib:
    """a tag of a template connected to a WebItem (State 2, BoundItem) or to an event (State 3, BoundEvent)"""

    def __init__(self, tagname="", attribute="HREF", tagtype=0, template="", original="", bound_event="",
                 bound_item="", anon=True, number=0):
        self.tagtype, self.attribute, self.tagname, self.original = tagtype, attribute, tagname, original
        self.state = 3 if bound_event else 2
        self.parent, self.template, self.suffix = "", template, ""
        self.bound_event, self.bound_item = bound_event, bound_item
        self.anon, self.number = anon, number

    @classmethod
    def read(cls, b):
        a = cls()
        a.tagtype = _int(_get(b, "TagType"))
        a.attribute = _str(_get(b, "Attribute"))
        a.state = _int(_get(b, "State"), 2)
        a.tagname = _str(_get(b, "TagName"))
        a.original = _str(_get(b, "OriginalURL"))
        a.parent = _str(_get(b, "Parent"))
        a.template = _str(_get(b, "Template"))
        a.bound_event = _str(_get(b, "BoundEvent"))
        a.bound_item = _str(_get(b, "BoundItem"))
        a.suffix = _str(_get(b, "Suffix"))
        a.anon = _int(_get(b, "UsesAnonymousName")) != 0
        a.number = _int(_get(b, "TagNumber"))
        return a

    def lines(self, depth, i):
        d = depth
        return [f"{'   ' * d}BeginProperty Attrib{i} {G_ATTRIB} ",
                _line(d + 1, "TagType", self.tagtype), _line(d + 1, "Attribute", self.attribute),
                _line(d + 1, "State", self.state), _line(d + 1, "TagName", self.tagname),
                _line(d + 1, "OriginalURL", self.original), _line(d + 1, "Parent", self.parent),
                _line(d + 1, "Template", self.template), _line(d + 1, "BoundEvent", self.bound_event),
                _line(d + 1, "BoundItem", self.bound_item), _line(d + 1, "Suffix", self.suffix),
                _line(d + 1, "UsesAnonymousName", -1 if self.anon else 0), _line(d + 1, "TagNumber", self.number),
                f"{'   ' * d}EndProperty"]


def _bound_lines(depth, bound):
    L = [f"{'   ' * depth}BeginProperty BoundTags {G_BOUNDTAGS} ", _line(depth + 1, "AttribCount", len(bound))]
    for i, a in enumerate(bound):
        L += a.lines(depth + 1, i)
    L.append(f"{'   ' * depth}EndProperty")
    return L


class WcEvent:
    """an event of a WebItem: a custom event (Add Custom Event) or the event of a tag connected to it"""

    def __init__(self, name, dispid=FIRST_DISPID, tagtype=CUSTOM_EVENT_TAGTYPE):
        self.name, self.dispid, self.type, self.href, self.tagtype = name, dispid, 1, "", tagtype
        self.bound = []

    @classmethod
    def read(cls, b):
        e = cls(_str(_get(b, "Name")), _int(_get(b, "DISPID"), FIRST_DISPID), _int(_get(b, "TagType")))
        e.type = _int(_get(b, "Type"), 1)
        e.href = _str(_get(b, "OriginalHREF"))
        bt = _block(b, "BoundTags")
        e.bound = [WcAttrib.read(x) for x in _blocks(bt, "Attrib")] if bt is not None else []
        return e

    @property
    def custom(self):
        """a custom event (no tag connected to it)"""
        return not self.bound

    def lines(self, depth, i):
        d = depth
        return [f"{'   ' * d}BeginProperty Event{i} {G_EVENT} ",
                _line(d + 1, "Name", self.name), _line(d + 1, "DISPID", self.dispid), _line(d + 1, "Type", self.type),
                _line(d + 1, "OriginalHREF", self.href), _line(d + 1, "TagType", self.tagtype)] + \
            _bound_lines(d + 1, self.bound) + [f"{'   ' * d}EndProperty"]


class WcItem:
    """a WebItem: an HTML Template WebItem (template: its file in the project's folder) or a Custom WebItem"""

    def __init__(self, name, dispid=FIRST_DISPID, template="", original=""):
        self.name, self.dispid, self.template, self.original = name, dispid, template, original
        self.token = "WC@"
        self.diid = new_guid()
        self.rescan = False
        self.appended = ""
        self.hastemp = False
        self.relpath = bool(template)
        self.prefixinfo = 2
        self.events = []
        self.bound = []                         # the tags of the templates connected to this item

    @classmethod
    def read(cls, b):
        it = cls(_str(_get(b, "Name")), _int(_get(b, "DISPID"), FIRST_DISPID), _str(_get(b, "Template")),
                 _str(_get(b, "OriginalTemplate")))
        it.token = _str(_get(b, "Token", "WC@"))
        it.diid = _str(_get(b, "DIID_WebItemEvents")) or new_guid()
        it.rescan = _int(_get(b, "ParseReplacements")) != 0
        it.appended = _str(_get(b, "AppendedParams"))
        it.hastemp = _int(_get(b, "HasTempTemplate")) != 0
        it.relpath = _int(_get(b, "UsesRelativePath")) != 0
        it.prefixinfo = _int(_get(b, "TagPrefixInfo"), 2)
        eb = _block(b, "Events")
        it.events = [WcEvent.read(x) for x in _blocks(eb, "Event")] if eb is not None else []
        bt = _block(b, "BoundTags")
        it.bound = [WcAttrib.read(x) for x in _blocks(bt, "Attrib")] if bt is not None else []
        return it

    @property
    def is_template(self):
        return bool(self.template)

    def event(self, name):
        return next((e for e in self.events if e.name.lower() == (name or "").lower()), None)

    def lines(self, i):
        d = 2
        L = [f"{'   ' * d}BeginProperty WebItem{i} {G_WEBITEM} ",
             _line(d + 1, "MajorVersion", 0), _line(d + 1, "MinorVersion", 8), _line(d + 1, "Name", self.name),
             _line(d + 1, "DISPID", self.dispid), _line(d + 1, "Template", self.template),
             _line(d + 1, "Token", self.token), _line(d + 1, "DIID_WebItemEvents", self.diid),
             _line(d + 1, "ParseReplacements", self.rescan), _line(d + 1, "AppendedParams", self.appended),
             _line(d + 1, "HasTempTemplate", self.hastemp), _line(d + 1, "UsesRelativePath", self.relpath),
             _line(d + 1, "OriginalTemplate", self.original), _line(d + 1, "TagPrefixInfo", self.prefixinfo),
             f"{'   ' * (d + 1)}BeginProperty Events {G_EVENTS} ", _line(d + 2, "EventCount", len(self.events))]
        for j, e in enumerate(sorted(self.events, key=lambda e: e.name.lower())):   # (VB6: by name, DEV-57 o2)
            L += e.lines(d + 2, j)
        L.append(f"{'   ' * (d + 1)}EndProperty")
        L += _bound_lines(d + 1, self.bound)
        L.append(f"{'   ' * d}EndProperty")
        return L


class WcTag:
    """a tag of a template with a URL: one row of the right pane (a tag with two URL attributes is two rows)"""

    def __init__(self, kind, name, attribute, value, number, anon, start, end, vstart, vend, context):
        self.kind, self.name, self.attribute, self.value = kind, name, attribute, value
        self.suffix = SUFFIXES.get(kind, {}).get(attribute, "")
        self.number, self.anon = number, anon
        self.start, self.end = start, end       # the tag in the text
        self.vstart, self.vend = vstart, vend   # its attribute's value (-1: the attribute is not there)
        self.context = context

    @property
    def tagtype(self):
        return _KIND[self.kind][2]


_TAG_RE = re.compile(r"<([A-Za-z][A-Za-z0-9]*)((?:\s+[^\s=>]+(?:\s*=\s*(?:\"[^\"]*\"|'[^']*'|[^\s>]*))?)*)\s*/?>", re.S)
_ATTR_RE = re.compile(r"([^\s=>]+)(?:\s*=\s*(\"[^\"]*\"|'[^']*'|[^\s>]*))?", re.S)


def parse_tags(text):
    """the tags of a template the designer lists: [WcTag] in the order of the file; a tag without NAME / ID is
    <Kind><n> (Hyperlink1, Hyperlink2 ...: UsesAnonymousName, TagNumber n - the n-th tag of that kind without a
    name: tpl57b tE, Hyperlink1 Link2 Hyperlink2), one with it has that name"""
    out = []
    counts = {}
    body = re.search(r"<body[\s>]", text, re.I)
    for m in _TAG_RE.finditer(text):
        tag = m.group(1).upper()
        k = _KIND.get(tag)
        if k is None:
            continue
        if body is not None and m.start() < body.start():
            continue                            # (the head: VB6 lists none of its tags)
        attrs = {}
        for a in _ATTR_RE.finditer(m.group(2)):
            v = a.group(2)
            vs = m.start(2) + a.start(2) if v is not None else -1
            if v is not None and v[:1] in "\"'":
                vs, v = vs + 1, v[1:-1]
            attrs.setdefault(a.group(1).upper(), (v, vs))
        nm = (attrs.get("NAME") or attrs.get("ID") or (None,))[0]
        anon = not (nm and NAME_RE.match(nm))
        if anon:
            counts[tag] = counts.get(tag, 0) + 1
        name = f"{k[1]}{counts[tag]}" if anon else nm
        ctx = re.sub(r"\s+", " ", text[m.start():m.start() + 120]).strip()
        for at in k[3]:
            if at not in attrs:
                if tag in ALWAYS_LISTED:        # (VB6 lists them all: Img1 SRC, DYNSRC, LOWSRC, USEMAP - DEV-57)
                    out.append(WcTag(tag, name, at, "", counts[tag] if anon else 0, anon, m.start(), m.end(), -1, -1, ctx))
                continue
            v, vs = attrs[at]
            out.append(WcTag(tag, name, at, v or "", counts[tag] if anon else 0, anon, m.start(), m.end(),
                             vs, vs + len(v or "") if vs >= 0 else -1, ctx))
    return out


class WcModel:
    """a WebClass .Dsr"""

    def __init__(self, sf=None):
        self.sf = sf
        self.name = "WebClass1"
        self.client = [5445, 750, 1425, 7320]
        self.extent = [9657, 8440]
        self.minor = 8
        self.state = 1
        self.aspfile = ""
        self.cookie = 0
        self.nameinurl = "WebClass1"
        self.items = []
        self.restore = {}                       # (item, tag, attribute) -> the URL a disconnected tag gets back
        # the interfaces of the class: the template's WebClass1 has VB6's own, a WebClass added later new ones
        # (DEV-57 o2: WebClass2)
        self.diid, self.diid_events = DIID_WEBCLASS, DIID_WEBCLASS_EVENTS
        if sf is None or sf.root is None:
            return
        root = sf.root
        self.name = root.name
        g = lambda n, d=None: _get(root, n, d)
        self.client = [_int(g("ClientHeight"), 5445), _int(g("ClientLeft"), 750), _int(g("ClientTop"), 1425),
                       _int(g("ClientWidth"), 7320)]
        self.extent = [_int(g("_ExtentX"), 9657), _int(g("_ExtentY"), 8440)]
        self.minor = _int(g("MinorVersion"), 8)
        self.state = _int(g("StateManagementType"), 1) or 1
        self.aspfile = _str(g("ASPFileName"))
        self.cookie = _int(g("TypeInfoCookie"))
        self.nameinurl = _str(g("NameInURL")) or self.name
        self.diid = _str(g("DIID_WebClass")) or DIID_WEBCLASS
        self.diid_events = _str(g("DIID_WebClassEvents")) or DIID_WEBCLASS_EVENTS
        wi = _block(root, "WebItems")
        self.items = [WcItem.read(b) for b in _blocks(wi, "WebItem")] if wi is not None else []

    # ------------------------------------------------------------ the items
    def item(self, name):
        return next((i for i in self.items if i.name.lower() == (name or "").lower()), None)

    def templates(self):
        return sorted([i for i in self.items if i.is_template], key=lambda i: i.name.lower())

    def customs(self):
        return sorted([i for i in self.items if not i.is_template], key=lambda i: i.name.lower())

    def names_taken(self):
        return {i.name.lower() for i in self.items} | {self.name.lower()}

    def unique(self, base):
        base = re.sub(r"[^A-Za-z0-9_]", "", base) or "WebItem"
        if not base[0].isalpha():
            base = "WebItem" + base
        base = base[:40]
        low = self.names_taken()
        if base.lower() not in low:
            return base
        stem = re.sub(r"\d+$", "", base) or "WebItem"
        i = 1
        while f"{stem}{i}".lower() in low:
            i += 1
        return f"{stem}{i}"

    def next_dispid(self):
        return max([i.dispid for i in self.items] + [FIRST_DISPID - 1]) + 1

    def add_custom(self, name=None):
        it = WcItem(name or self.unique("WebItem1"), self.next_dispid())
        self.items.append(it)
        return it

    def add_event(self, item, name=None, tagtype=CUSTOM_EVENT_TAGTYPE):
        low = {e.name.lower() for e in item.events}
        if name is None:                        # (VB6: Event1, Event2 ... - tpl57b final)
            i = 1
            while f"Event{i}".lower() in low:
                i += 1
            name = f"Event{i}"
        e = WcEvent(name, max([x.dispid for x in item.events] + [FIRST_DISPID - 1]) + 1, tagtype)
        item.events.append(e)
        return e

    def remove(self, item):
        """an item goes, with the connections of the tags to it and the tags of its template connected elsewhere"""
        for a in item.bound:                    # (the tags connected to it: their own URLs back)
            self.restore[(a.template.lower(), a.tagname.lower(), a.attribute.upper())] = a.original
        self.items.remove(item)
        for other in self.items:
            other.bound = [a for a in other.bound if a.template.lower() != item.name.lower()]
            for e in other.events:
                e.bound = [a for a in e.bound if a.template.lower() != item.name.lower()]
        return item

    def rename(self, item, new):
        old = item.name
        item.name = new
        for other in self.items:
            for a in other.bound + [a for e in other.events for a in e.bound]:
                if a.template.lower() == old.lower():
                    a.template = new
                if a.bound_item.lower() == old.lower():
                    a.bound_item = new

    # ------------------------------------------------------------ the tags of a template
    def connection(self, item, tag):
        """where a tag of item's template goes: ("item", WcItem) / ("event", WcEvent) / None"""
        for other in self.items:
            for a in other.bound:
                if a.template.lower() == item.name.lower() and a.tagname.lower() == tag.name.lower() and \
                        a.attribute.upper() == tag.attribute:
                    return ("item", other)
        for e in item.events:
            for a in e.bound:
                if a.tagname.lower() == tag.name.lower() and a.attribute.upper() == tag.attribute:
                    return ("event", e)
        return None

    def disconnect(self, item, tag):
        key = (item.name.lower(), tag.name.lower(), tag.attribute)
        if self.connection(item, tag) is not None:
            self.restore[key] = self.original_of(item, tag)
        for other in self.items:
            other.bound = [a for a in other.bound if not (a.template.lower() == item.name.lower() and
                                                          a.tagname.lower() == tag.name.lower() and
                                                          a.attribute.upper() == tag.attribute)]
        for e in list(item.events):
            n = len(e.bound)
            e.bound = [a for a in e.bound if not (a.tagname.lower() == tag.name.lower() and a.attribute.upper() == tag.attribute)]
            if n and not e.bound:               # (the event of a tag goes with the tag's connection)
                item.events.remove(e)

    def _attrib(self, item, tag, original, event="", target=""):
        a = WcAttrib(tag.name, tag.attribute, tag.tagtype, item.name, original, bound_event=event,
                     bound_item=target, anon=tag.anon, number=tag.number)
        a.suffix = tag.suffix
        return a

    def original_of(self, item, tag):
        """the URL the tag had before it was connected"""
        for other in self.items:
            for a in other.bound + [a for e in other.events for a in e.bound]:
                if a.template.lower() == item.name.lower() and a.tagname.lower() == tag.name.lower() and \
                        a.attribute.upper() == tag.attribute:
                    return a.original
        return tag.value

    def connect_item(self, item, tag, target):
        original = self.original_of(item, tag)
        self.disconnect(item, tag)
        target.bound.append(self._attrib(item, tag, original, target=target.name))

    def connect_event(self, item, tag, name=None):
        """Connect to Custom Event: an event of the item named after the tag (VB6: Form1, Hyperlink3; Img1Src,
        Img1LowSrc, Applet1Code: tpl57b conn1)"""
        original = self.original_of(item, tag)
        self.disconnect(item, tag)
        name = name or tag.name + tag.suffix
        e = item.event(name)
        if e is None:
            e = self.add_event(item, name, TAG_EVENT_TYPE)
        e.tagtype = TAG_EVENT_TYPE
        e.bound.append(self._attrib(item, tag, original, event=e.name))
        return e

    def url_for(self, item, tag):
        """the URL of a connected tag in the template, as VB6's designer writes it (DEV-57 s1): <NameInURL>.ASP?
        WCI=<item>&amp;WCU, with &amp;WCE=<event> before WCU for an event; None: not connected"""
        c = self.connection(item, tag)
        if c is None:
            return None
        asp = (self.aspfile or self.nameinurl or self.name)
        if not asp.lower().endswith(".asp"):
            asp += ".ASP"
        if c[0] == "item":
            return f"{asp}?WCI={c[1].name}&amp;WCU"
        return f"{asp}?WCI={item.name}&amp;WCE={c[1].name}&amp;WCU"

    # ------------------------------------------------------------ the .Dsr
    def header_lines(self):
        L = ["VERSION 5.00", f"Begin {WC_GUID} {self.name} ",
             _line(1, "ClientHeight", self.client[0]), _line(1, "ClientLeft", self.client[1]),
             _line(1, "ClientTop", self.client[2]), _line(1, "ClientWidth", self.client[3]),
             _line(1, "_ExtentX", self.extent[0]), _line(1, "_ExtentY", self.extent[1]),
             _line(1, "MajorVersion", 0), _line(1, "MinorVersion", self.minor),
             _line(1, "StateManagementType", self.state), _line(1, "ASPFileName", self.aspfile),
             _line(1, "DIID_WebClass", self.diid), _line(1, "DIID_WebClassEvents", self.diid_events),
             _line(1, "TypeInfoCookie", self.cookie),
             f"   BeginProperty WebItems {G_WEBITEMS} ", _line(2, "WebItemCount", len(self.items))]
        for i, it in enumerate(sorted(self.items, key=lambda x: x.name.lower())):   # (VB6: by name, DEV-57 o2)
            L += it.lines(i + 1)
        L += ["   EndProperty", _line(1, "NameInURL", self.nameinurl), "End"]
        return L

    def text(self):
        return "\n".join(self.header_lines())

    def apply(self):
        new = parse_source(self.text().replace("\n", "\r\n"), None, "Designer", True, self.sf.encoding)
        self.sf.root = new.root
        self.sf.version = new.version or self.sf.version


def kind_is_webclass(sf):
    return sf is not None and sf.root is not None and (sf.root.type_name or "").upper() == WC_GUID


START_CODE = """Option Explicit
Option Compare Text

Private Sub WebClass_Start()
    
    'Write a reply to the user
    With Response
        .Write "<html>"
        .Write "<body>"
        .Write "<h1><font face=""Arial"">{name}'s Starting Page</font></h1>"
        .Write "<p>This response was created in the Start event of {name}.</p>"
        .Write "</body>"
        .Write "</html>"
    End With

End Sub
"""


def new_webclass_text(name, new_interfaces=True):
    """a new WebClass as Project > Add WebClass (new_interfaces: its own DIIDs) / the IIS Application template make
    it (DEV-57 snap/fresh)"""
    m = WcModel()
    m.name = m.nameinurl = name
    if new_interfaces:
        m.diid, m.diid_events = new_guid(), new_guid()
    m.client = [9210, 750, 1425, 22335]
    m.extent = [39396, 16245]
    return (m.text() + f'\nAttribute VB_Name = "{name}"\nAttribute VB_GlobalNameSpace = False\n'
            "Attribute VB_Creatable = True\nAttribute VB_PredeclaredId = False\nAttribute VB_Exposed = True\n" +
            START_CODE.replace("{name}", name))


# ---------------------------------------------------------------- the templates on disk
def template_path(module, item):
    """the copy of the template of an item: next to the .Dsr (UsesRelativePath), or where Template says"""
    base = os.path.dirname(getattr(module, "path", None) or "") or os.getcwd()
    t = item.template.replace("\\", "/")
    return t if os.path.isabs(t) else os.path.join(base, t)


def read_template(path):
    try:
        with open(path, "rb") as f:
            return f.read().decode("cp1252", "replace")
    except OSError:
        return None


def copy_template(src, folder, taken=()):
    """Add HTML Template: the file copied into the folder of the project (VB6: the same name; a file of that name
    already there that is another file: <name>1.htm ...); the name of the copy"""
    base = os.path.basename(src)
    stem, ext = os.path.splitext(base)
    dst = os.path.join(folder, base)
    n = 0
    taken = {t.lower() for t in taken}
    while (os.path.exists(dst) and not os.path.samefile(src, dst)) or os.path.basename(dst).lower() in taken:
        n += 1
        dst = os.path.join(folder, f"{stem}{n}{ext}")
    if not (os.path.exists(dst) and os.path.samefile(src, dst)):
        shutil.copyfile(src, dst)
    return os.path.basename(dst)


def format_file(path):
    """the copy written as VB6's designer writes it (mshtmlfmt); the forms that had no METHOD=POST (their text), as
    VB6 tells them"""
    from .mshtmlfmt import format_template, forms_without_post
    text = read_template(path)
    if text is None:
        return []
    bad = forms_without_post(text)
    new = format_template(text)
    if new != text:
        with open(path, "wb") as f:
            f.write(new.encode("cp1252", "replace"))
    return bad


def rewrite_template(model, item, path):
    """the URLs of the tags of the template as their connections say (connected: the URL of the WebClass;
    disconnected: the URL the tag had); True when the file changed"""
    text = read_template(path)
    if text is None:
        return False
    tags = parse_tags(text)
    edits = []
    for t in tags:
        if t.vstart < 0:
            continue
        url = model.url_for(item, t)
        want = url if url is not None else None
        if want is None:                        # (a tag that was connected: its own URL back)
            want = model.restore.pop((item.name.lower(), t.name.lower(), t.attribute), None)
        if want is not None and want != t.value:
            edits.append((t.vstart, t.vend, want))
    for s, e, v in sorted(edits, reverse=True):
        text = text[:s] + v + text[e:]
    from .mshtmlfmt import format_template
    new = format_template(text)
    if new == read_template(path):
        return False
    with open(path, "wb") as f:
        f.write(new.encode("cp1252", "replace"))
    return True
