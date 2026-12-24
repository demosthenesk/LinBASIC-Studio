"""The member Attribute lines of a module and the lines of its code window (Phase 63c).

VB6 keeps the attributes of the members ("Attribute Foo.VB_Description = ...", written in the file under the header
of the member's procedure or under the declaration of its variable) apart from the code: its code window does not
show them, CodeModule does not count them (Phase 63b). The module's text keeps them (the file is written as it was
read, the compiler gets them); the code window shows the code without them and keeps them aside, each group of them
attached to the line it follows (the "anchor"). These functions are the line map between the two:

  * split(text) -> (shown lines, {shown line: [its attribute lines]})
  * compose(shown lines, groups) -> the module's lines again
  * full_index / shown_index: a line of one in the other
  * normalize: after an edit, a group whose line no longer declares its member goes under the member's first
    procedure / declaration (a Property Get deleted: under its Let), or is dropped when the member is gone (a
    procedure deleted, cut or renamed - VB6 oracle DEV-63b ora63e, DEV-63c ora63j)

HIDE: the code windows hide them (Tools > Options > Editor > "Show member Attribute lines" off, the default).
"""
import re

HIDE = True

MATTR = re.compile(r'^\s*Attribute\s+([A-Za-z_]\w*)\.(VB_[A-Za-z_.]+)\s*=\s*(.*?)\s*$', re.IGNORECASE)

_HEAD = re.compile(r"^\s*(?:(?:Public|Private|Friend|Static)\s+)*(?:Sub|Function|Property\s+(?:Get|Let|Set))\s+"
                   r"([A-Za-z_][A-Za-z0-9_]*)", re.IGNORECASE)
_EVENT = re.compile(r"^\s*(?:(?:Public|Private)\s+)?Event\s+(\w+)", re.IGNORECASE)
_DECLARE = re.compile(r"^\s*(?:(?:Public|Private)\s+)?Declare\s+(?:Sub|Function)\s+(\w+)", re.IGNORECASE)
_DECL = re.compile(r"^\s*(?:Public|Private|Global|Dim|Friend)\s+(.*)$", re.IGNORECASE)
_BLANK = re.compile(r"^\s*(?:'.*|Rem(?:\s.*)?)?$", re.IGNORECASE)


def is_attr(line):
    return MATTR.match(line.rstrip("\r")) is not None


def attr_name(line):
    m = MATTR.match(line.rstrip("\r"))
    return m.group(1) if m else None


def split(text, literal=()):
    """(the lines the code window shows, {line: [the attribute lines under it]}); text: a str or a list of lines.
    literal: Attribute lines that stay ordinary code (inserted by an add-in: VB6 shows them, Phase 63b)"""
    lines = text.split("\n") if isinstance(text, str) else list(text)
    lit = [x.rstrip("\r") for x in literal]
    shown, groups = [], {}
    for ln in lines:
        if shown and HIDE and is_attr(ln):
            if ln.rstrip("\r") in lit:
                lit.remove(ln.rstrip("\r"))
            else:
                groups.setdefault(len(shown) - 1, []).append(ln)
                continue
        shown.append(ln)
    return shown, groups


def compose(shown, groups):
    """the module's lines: each shown line, then its attribute lines (with the line's own end: CR LF or LF)"""
    if not groups:
        return list(shown)
    out = []
    for i, ln in enumerate(shown):
        out.append(ln)
        for a in groups.get(i, ()):
            a = a.rstrip("\r")
            out.append(a + "\r" if ln.endswith("\r") else a)
    return out


def full_index(groups, i):
    """the line (from 0) of the module's text of the shown line i (from 0)"""
    return i + sum(len(v) for k, v in groups.items() if k < i)


def shown_index(groups, j):
    """the shown line (from 0) of the line j (from 0) of the module's text (an attribute line: the line it follows)"""
    if not groups:
        return j
    full = 0
    i = 0
    for k in sorted(groups):
        n = len(groups[k])
        # the shown lines before k, one by one
        if j <= full + (k - i):
            return i + (j - full)
        full += k - i + 1               # the shown lines i .. k
        if j < full + n:
            return k                    # one of the attribute lines of k
        full += n
        i = k + 1
    return i + (j - full)


def _declaration_count(lines):
    i = next((k for k, ln in enumerate(lines) if _HEAD.match(ln)), len(lines))
    while i > 0 and _BLANK.match(lines[i - 1]):
        i -= 1
    return i


def _anchor(lines, i):
    """the last line of the logical line that starts at i (a header continued with " _")"""
    while i + 1 < len(lines) and re.search(r"(^|\s)_$", lines[i].rstrip()):
        i += 1
    return i


def _decl_names(rest):
    rest = rest.strip()
    if re.match(r"(Type|Enum)\s", rest, re.IGNORECASE):
        return []
    if rest.lower().startswith("const "):
        rest = rest[6:]
    if rest.lower().startswith("withevents "):
        rest = rest[11:]
    depth, cur, parts = 0, "", []
    for ch in rest:
        depth += ch == "("
        depth -= ch == ")"
        if ch == "," and depth == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    parts.append(cur)
    out = []
    for p in parts:
        m = re.match(r"\s*(\w+)", p)
        if m:
            out.append(m.group(1))
    return out


def declared(lines):
    """{member name (lower case): [the lines (from 0) its attributes may follow]} - the headers of its procedures
    (each Property Get / Let / Set), its Event / Declare / variable / constant declaration; the first one is where
    VB6 writes them"""
    lines = [ln.rstrip("\r") for ln in lines]
    out = {}
    nd = _declaration_count(lines)
    for i, ln in enumerate(lines):
        code = ln.split("'", 1)[0]
        names = []
        m = _HEAD.match(code)
        if m:
            names = [m.group(1)]
        elif i < nd:
            m = _EVENT.match(code) or _DECLARE.match(code)
            if m:
                names = [m.group(1)]
            else:
                m = _DECL.match(code)
                if m:
                    names = _decl_names(m.group(1))
        if names:
            a = _anchor(lines, i)
            for n in names:
                out.setdefault(n.lower(), []).append(a)
    return out


def normalize(shown, groups, edited=None):
    """(groups, changed): each attribute line under a line that declares its member - where it is if that line does,
    else under the member's first one; dropped when the module no longer has the member. edited: the line that was
    edited (typed in) - a member renamed there keeps its attributes under the new name (VB6 oracle DEV-63c cw1: Bar
    renamed Baz in the code window -> "Attribute Baz.VB_Description")"""
    if not groups:
        return groups, False
    dec = declared(shown)
    names_at = {}
    for n, lines in dec.items():
        for ln in lines:
            names_at.setdefault(ln, []).append(n)
    new, changed = {}, False
    for i in sorted(groups):
        for a in groups[i]:
            n = (attr_name(a) or "").lower()
            where = dec.get(n, [])
            if i in where:
                t = i
            elif where:
                t, changed = where[0], True
            elif i == edited and len(names_at.get(i, ())) == 1:
                old = attr_name(a)
                n2 = _declared_name(shown, i, names_at[i][0])
                a = re.sub(r"^(\s*Attribute\s+)" + re.escape(old) + r"(?=\.)", lambda mo: mo.group(1) + n2, a)
                t, changed = i, True
            else:
                changed = True
                continue
            new.setdefault(t, []).append(a)
    return new, changed


def _declared_name(shown, i, low):
    """the name (as written) of the member declared by the logical line that ends at i"""
    j = i
    while j > 0 and re.search(r"(^|\s)_$", shown[j - 1].rstrip()):
        j -= 1
    text = " ".join(shown[k].rstrip("\r") for k in range(j, i + 1))
    m = re.search(r"\b(" + re.escape(low) + r")\b", text, re.IGNORECASE)
    return m.group(1) if m else low


def rename(groups, old, new):
    """the attribute lines of member old written for new (Rename Symbol of the IDE: the member keeps them)"""
    out, low = {}, old.lower()
    for k, v in groups.items():
        out[k] = [re.sub(r"^(\s*Attribute\s+)" + re.escape(old) + r"(?=\.)", lambda mo: mo.group(1) + new, a,
                         flags=re.IGNORECASE) if (attr_name(a) or "").lower() == low else a for a in v]
    return out
