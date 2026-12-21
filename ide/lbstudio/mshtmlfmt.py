"""mshtmlfmt.py - the HTML template copy of a WebClass as VB6's designer writes it (Phase 57b).

VB6's WebClass designer loads a template into MSHTML (the Internet Explorer of the machine) and writes the copy in the
project's folder back from it, in MSHTML's "preserve the source" way: most of the file stays as it was, but MSHTML
writes again the elements it changed or knows better, and normalizes some text. These are the rules seen in VB6 with
IE 11 on Windows 7 (oracles VB-TESTS/DEV-57: tpl57b/src -> tpl57b/add1, conn2; o2 Page1.htm / Page2.htm):

- A with HREF, IMG, TEXTAREA, APPLET, OBJECT and a LINK in the body are written again: the tag name in capitals,
  the attributes with lower case names (codeBase, useMap) in MSHTML's order, URLs quoted, other values quoted only
  when they must be; " >" after a connected URL or a last attribute MSHTML adds itself (target, height ...);
- FORM keeps its text but METHOD="post" (added when missing: a WebClass needs POST); INPUT TYPE in lower case, a
  text box loses TYPE=text and an empty VALUE, a reset / submit button without VALUE gets MSHTML's caption;
- enumerated values in lower case (METHOD, TYPE, ALIGN, colours);
- the end tags of the body in capitals, the end tags MSHTML adds (</OPTION></SELECT>, </LI></UL>, </P> at the end of
  the body); the custom tags of a template (<wc@name>) as MSHTML names them (<wc@NAME> ... </WC@NAME>);
- &copy; and &quot; as characters; the line break after <PRE> dropped; the white space before </FORM> or a
  TEXTAREA written again is one space, and a body whose last content is inline text gets a space before its end;
- a fragment without <HTML> gets <HTML>, an empty <HEAD><TITLE></TITLE></HEAD> and <BODY> around it.
Whatever MSHTML does beyond these (another IE, a FRAMESET document - IE 11 writes it whole, wrapped at its own
width, with its GENERATOR META) stays as the file has it. format_template(text) is idempotent, as VB6 writing a
template again leaves it as it was."""
import re

_TOKEN = re.compile(r"<!--.*?-->|<![^>]*>|</?[A-Za-z][^\s>/]*(?:\s+[^\s=>]+(?:\s*=\s*(?:\"[^\"]*\"|'[^']*'|[^\s>]*))?)*\s*/?>",
                    re.S)
_ATTR = re.compile(r"([^\s=>/]+)(?:(\s*=\s*)(\"[^\"]*\"|'[^']*'|[^\s>]*))?", re.S)
_RAW = ("script", "style", "xmp", "textarea_")   # (their content is text as it is)
_INLINE_END = ("a", "b", "i", "u", "font", "span", "em", "strong", "img", "input", "select", "textarea", "label")
_URL_ATTRS = ("href", "src", "lowsrc", "dynsrc", "background", "action", "codebase", "data")
_CAMEL = {"codebase": "codeBase", "usemap": "useMap"}
_COLORS = ("bgcolor", "color", "text", "link", "vlink", "alink")
_ENUM = ("method", "type", "align", "valign", "dir")
_IMG_ORDER = ("name", "id", "border", "alt", "lowsrc", "src", "dynsrc", "width", "align", "height", "usemap")
_SPACE_AFTER = ("target", "height", "width", "align", "border", "hspace", "vspace", "usemap")


class Attr:
    def __init__(self, raw, name, eq, val):
        self.raw, self.name, self.eq, self.val = raw, name, eq, val   # val: as written, with its quotes (None: none)

    @property
    def low(self):
        return self.name.lower()

    @property
    def value(self):
        v = self.val
        if v is None:
            return None
        return v[1:-1] if v[:1] in "\"'" and len(v) >= 2 else v


class Tag:
    def __init__(self, text):
        self.text = text
        m = re.match(r"<(/?)([^\s>/]+)", text)
        self.end = m.group(1) == "/"
        self.name = m.group(2)
        rest = text[m.end():].rstrip(">").rstrip("/")
        self.attrs = [Attr(a.group(0), a.group(1), a.group(2), a.group(3)) for a in _ATTR.finditer(rest)]

    @property
    def low(self):
        return self.name.lower()

    def get(self, n):
        return next((a for a in self.attrs if a.low == n), None)


def _connected(v):
    return v is not None and "?WCI=" in v and "WCU" in v


def _q(name, v, force=False):
    """a value as MSHTML writes it: URLs in quotes, others in quotes when they must be"""
    if v is None:
        return ""
    if name == "usemap" and v and not re.search(r"\s", v):
        return f"={v}"                          # (MSHTML writes useMap without quotes)
    if force or name in _URL_ATTRS or v == "" or re.search(r"[\s\"'<>=`]", v):
        return f'="{v}"'
    return f"={v}"


def _regen(tag, order=None, first=None):
    """a start tag written again by MSHTML"""
    attrs = list(tag.attrs)
    if order:
        rank = {n: i for i, n in enumerate(order)}
        attrs.sort(key=lambda a: (rank.get(a.low, len(order)), 0))
    if first:
        attrs.sort(key=lambda a: 0 if a.low == first else 1)
    out = "<" + tag.name.upper()
    last = None
    for a in attrs:
        nm = _CAMEL.get(a.low, a.low)
        v = a.value
        if a.low in _ENUM and v is not None:
            v = v.lower()
        if a.low == "align" and tag.low == "img":
            out += f" {nm} " + _q(a.low, v)   # (MSHTML: "align =left")
        else:
            out += f" {nm}" + _q(a.low, v)
        last = a
    if last is not None and (_connected(last.value) or last.low in _SPACE_AFTER):
        out += " "
    return out + ">"


def _inplace(tag, fn):
    """the tag's own text with some values changed: fn(attr) -> the new value or None (as it is)"""
    text = tag.text
    out, pos = [], 0
    head = re.match(r"<[^\s>/]+", text).end()
    for a in tag.attrs:
        nv = fn(a)
        if nv is None or a.val is None:
            continue
        i = text.find(a.raw, max(pos, head))
        if i < 0:
            continue
        j = i + len(a.name) + len(a.eq or "")
        q = a.val[0] if a.val[:1] in "\"'" else ""
        out.append(text[pos:j] + q + nv + q)
        pos = j + len(a.val)
    out.append(text[pos:])
    return "".join(out)


def _start(tag, in_body):
    """a start tag as the copy has it"""
    t = tag.low
    if "@" in tag.name:                       # a custom tag of the template: <wc@NAME>
        pre, _, nm = tag.name.partition("@")
        pre = pre if pre == pre.lower() else pre.upper()
        return "<" + pre + "@" + nm.upper() + tag.text[1 + len(tag.name):]
    if t == "isindex":                          # (MSHTML makes it the form it stands for)
        act = tag.get("action")
        a = f" action={act.value}" if act is not None and act.value else ""
        return (f"<FORM method=post{a}>\r\n<HR>\r\nYou can search this index. Type the keyword(s) you want to "
                "search for:\r\n<INPUT name=isindex>\r\n<HR>\r\n</FORM>")
    if t == "a" and tag.get("href") is not None:
        return _regen(tag, first="href")
    if t == "img":
        return _regen(tag, order=_IMG_ORDER)
    if t == "textarea":
        attrs = [a for a in tag.attrs if not (a.low == "rows" and a.value == "2")]
        tag2 = Tag("<x>")
        tag2.name, tag2.attrs = "TEXTAREA", attrs
        return _regen(tag2, order=("cols", "name", "rows"))
    if t in ("applet", "object") or (t == "link" and in_body):
        order = ("codebase", "code", "data", "rel", "href") if t != "link" else ("rel", "href")
        return _regen(tag, order=order)
    if t == "input":
        ty = tag.get("type")
        tyv = (ty.value or "").lower() if ty is not None else "text"
        if tyv == "text":
            keep = [a.raw for a in tag.attrs if a.low != "type" and not (a.low == "value" and a.value == "")]
            if len(keep) != len(tag.attrs):     # (TYPE=text / an empty VALUE dropped: MSHTML writes it again)
                return "<" + tag.name + "".join(" " + k for k in keep) + " >"
            return tag.text
        text = _inplace(tag, lambda a: a.value.lower() if a.low == "type" and a.value != a.value.lower() else None)
        if tyv in ("submit", "reset") and tag.get("value") is None:
            cap = "Reset" if tyv == "reset" else "Submit Query"
            text = text[:-1] + (" value=" + cap if " " not in cap else f' value="{cap}"') + ">"
        return text
    if t == "form":
        m = tag.get("method")
        if m is None:
            return tag.text[:-1].rstrip() + " method=post>"
        return _inplace(tag, lambda a: "post" if a.low == "method" and a.value != "post" else None)

    def low(a):
        v = a.value
        if v is None:
            return None
        if (a.low in _COLORS or a.low in _ENUM) and v != v.lower():
            return v.lower()
        return None
    return _inplace(tag, low)


_IMPLIED = {"option": ("select",), "li": ("ul", "ol"), "p": ("body", "div", "td", "form", "html"),
            "td": ("tr",), "th": ("tr",), "tr": ("table", "tbody")}
_CLOSED_BY = {"option": ("option",), "li": ("li",), "p": ("p", "div", "table", "ul", "ol", "form", "h1", "h2", "h3",
                                                       "h4", "h5", "h6", "pre", "center", "hr", "blockquote"),
              "td": ("td", "th"), "th": ("td", "th"), "tr": ("tr",)}


def _decode_entities(s):
    return s.replace("&copy;", "\u00a9").replace("&quot;", '"')


def format_template(text):
    """the template text (str: its cp1252 decoded) as VB6's designer writes the copy"""
    has_html = re.search(r"<html[\s>]", text, re.I) is not None
    if re.search(r"<frameset[\s>]", text, re.I):
        return text                             # (IE 11 writes a FRAMESET document whole: not done here)
    toks = []
    pos = 0
    raw_until = None
    for m in _TOKEN.finditer(text):
        if raw_until is not None:
            if not re.match(rf"</{raw_until}\s*>", m.group(0), re.I):
                continue
            toks.append(("text", text[pos:m.start()]))
            raw_until = None
        elif m.start() > pos:
            toks.append(("text", text[pos:m.start()]))
        s = m.group(0)
        if s.startswith("<!"):
            toks.append(("comment", s))
        else:
            tg = Tag(s)
            toks.append(("tag", tg))
            if not tg.end and tg.low in ("script", "style", "xmp"):
                raw_until = tg.low
        pos = m.end()
    if pos < len(text):
        toks.append(("text", text[pos:]))
    out = []
    stack = []                                  # the open elements that MSHTML closes itself
    in_body = not has_html
    after_comment = False
    prev_inline = False
    prev_input = False                          # (the last tag an INPUT / SELECT / TEXTAREA of a form)
    for i, (k, v) in enumerate(toks):
        nxt = toks[i + 1] if i + 1 < len(toks) else None
        if k == "text":
            s = v
            if in_body and not (stack and stack[-1] in ("script", "style")):
                s = _decode_entities(s)
                if after_comment and s.strip():
                    s = s.lstrip()
                if out and out[-1].upper() == "<PRE>" and s.startswith("\r\n"):
                    s = s[2:]
                if nxt is not None and nxt[0] == "tag":
                    nt = nxt[1]
                    if not s.strip() and ((nt.end and nt.low == "form" and prev_input) or
                                          (not nt.end and nt.low == "textarea")):
                        s = " "
                    elif nt.end and nt.low == "body" and (prev_inline or s.strip()) and s != s.rstrip():
                        body, ws = s.rstrip(), s[len(s.rstrip()):]
                        if not ws.startswith(" ") and not body.endswith(" "):
                            s = body + " " + ws     # (inline content last: a space before the body ends)
                    elif not s.strip() and not nt.end and nt.low == "object" and out and \
                            out[-1].endswith("</APPLET>") and s == "\r\n":
                        s = "\r\n\t\r\n"
                if nxt is None and not has_html and s.endswith("\r\n") and not s.strip():
                    s = " " + s[2:]             # (a fragment: its last line break goes after </HTML>)
            out.append(s)
            if s.strip():
                prev_inline = True
            after_comment = False
            continue
        if k == "comment":
            out.append(v)
            after_comment = True
            continue
        tg = v
        after_comment = False
        t = tg.low
        prev_input = t in ("input", "select", "textarea")
        if not tg.end:
            if t == "body":
                in_body = True
            if in_body:
                while stack and stack[-1] in _CLOSED_BY and t in _CLOSED_BY[stack[-1]]:
                    stack.pop()                 # (closed by the next one: no end tag written)
                if t in _CLOSED_BY or t in ("select", "ul", "ol", "table", "tr", "form"):
                    stack.append(t)
                out.append(_start(tg, in_body))
            else:
                out.append(tg.text)
            prev_inline = t in _INLINE_END
            continue
        # an end tag
        if in_body and t not in ("body", "html"):
            while stack and stack[-1] != t and stack[-1] in _IMPLIED and t in _IMPLIED[stack[-1]]:
                out.append("</" + stack.pop().upper() + ">")
            if stack and stack[-1] == t:
                stack.pop()
            if t == "applet":
                if out and not out[-1].strip() and not out[-1].startswith("<"):
                    out.pop()                   # (MSHTML writes its own line and tab before it)
                out.append("\r\n\t</APPLET>")
            else:
                out.append("</" + tg.name.upper() + ">")
            prev_inline = t in _INLINE_END
            continue
        if in_body and t == "body":
            while stack:
                x = stack.pop()
                if x in _IMPLIED:
                    out.append("</" + x.upper() + ">")
            in_body = False
        out.append(tg.text)
    res = "".join(out)
    if not has_html:
        body = res
        nl = ""
        if body.endswith(" "):
            pass
        tail = ""
        for x in reversed(stack):
            if x in _IMPLIED:
                tail += "</" + x.upper() + ">"
        res = "<HTML>\r\n<HEAD><TITLE></TITLE></HEAD>\r\n<BODY>" + body + tail + "</BODY></HTML>\r\n" + nl
    return res


def forms_without_post(text):
    """the forms of a template without METHOD=POST, as VB6's designer tells them before it changes them (tpl57b tB,
    tE, tF): [(the form's name - NAME / ID, else Form<n> among the forms without one -, its text up to </FORM>)]"""
    out = []
    n = 0
    for m in re.finditer(r"<(form|isindex)\b[^>]*>", text, re.I):
        tg = Tag(m.group(0))
        nm = tg.get("name") or tg.get("id")
        name = nm.value if nm is not None and nm.value else None
        if name is None:
            n += 1
            name = f"Form{n}"
        meth = tg.get("method")
        if tg.low == "form" and meth is not None and (meth.value or "").lower() == "post":
            continue
        e = re.search(r"</form\s*>", text[m.end():], re.I) if tg.low == "form" else None
        body = text[m.start():m.end() + e.end()] if e else m.group(0)
        out.append((name, body))
    return out
