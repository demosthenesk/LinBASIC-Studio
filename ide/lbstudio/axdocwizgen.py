"""The VB 6 ActiveX Document Migration Wizard (Phase 56): what it makes of a form - a UserDocument (.dob) - and of the
project (.vbp), as VB6's add-in does (VB6 oracle VB-TESTS/DEV-56 mw: Form1 + Form2, "Comment out invalid code?" on,
the forms kept, an ActiveX DLL; mw2: Form3, the forms removed, an ActiveX EXE).

The rules (seen in the oracle's files):
- the header: VB.Form -> VB.UserDocument; the properties a user document has not (INVALID) are left out, and ScaleMode
  when it is 1 (twips, the default); HScrollSmallChange / VScrollSmallChange = 225 added; the properties in the order
  of their names; a top-level menu without NegotiatePosition gets "NegotiatePosition = 3 'Right";
- an OLE container control with an embedded object (OleObjectBlob) is removed (a message says so);
- the attributes: VB_Name the new name, GlobalNameSpace False, Creatable True, PredeclaredId False, Exposed True;
- the code: with a Form_Load, "Private Sub UserDocument_Initialize() / Call Form_Load / End Sub" after the
  declarations, or "Call Form_Load" at the end of a Form_Initialize (Phase 56b, mw3 - mw5); " Form_X" -> " UserDocument_X" (but Form_Load); with "Comment out invalid code?", a statement that
  begins with Load, Unload, End, Show or Hide, or with Me.X / X / <form>.X where X is in INVALID, is commented out
  ("'[AXDW] The following line was commented out ..." and the line after "'"); a line that uses Me.X or <form>.X
  further on gets "'[AXDW] The following statement may be invalid in a User Document:':X'" before it and stays as
  it is; in the other lines "Me." -> "UserDocument." (without the option: Me stays, nothing is commented; mw3, mw5);
- the client size in whole pixels (ClientHeight 2000 -> 1995: the form as VB6's designer loaded it);
- the new document's name: "doc" + the form's name when the forms are kept, the form's name when they are removed;
- the project: Type OleDll / OleExe (the options' choice for a Standard EXE), Startup "(None)", CompatibleMode "1"
  and StartMode 1 (an ActiveX component).
"""
import re

INVALID = ["BorderStyle", "Caption", "ControlBox", "Enabled", "Height", "HelpContextID", "Hide", "Icon", "Left",
           "Move", "Moveable", "LinkMode", "LinkTopic", "MaxButton", "MDIChild", "MinButton", "NegotiateMenus",
           "NegotiatePosition", "OLEDropMode", "Show", "ShowInTaskbar", "StartUpPosition", "Top", "Visible",
           "WhatsThisButton", "WhatsThisHelp", "Width", "WindowState"]
_INVALID = {n.lower(): n for n in INVALID}
STATEMENTS = ("load", "unload", "end", "show", "hide")

TITLE = "ActiveX Document Migration Wizard"
MSG_TITLE = "VB 6 ActiveX Document Migration Wizard"
COMMENTED = "'[AXDW] The following line was commented out by the ActiveX Document Migration Wizard."
MAY_BE = "'[AXDW] The following statement may be invalid in a User Document:"
FLAGGED = ("The Wizard found some invalid code in '{0}' and added comments to flag it. Search on '[AXDW]' to find "
           "the comments.")
OLE_REMOVED = "Ole Embedded Objects are not supported in ActiveX Documents.\r\n'{0}' will be removed."
MUST_SAVE = "'{0}' must be saved before conversion, Save now?"
NO_PROJECT = "This wizard cannot be run without a project loaded!"
NO_CONTROL = "User Documents are not allowed in User Control projects."
NO_FORM_TITLE = "Incomplete Data."
NO_FORM = "You must Select at least one form before you can continue."

_PROC = re.compile(r"^\s*(?:(?:Public|Private|Friend)\s+)?(?:Static\s+)?(?:Sub|Function|Property)\s+\w", re.I)
_PROP = re.compile(r"^(\s*)(\w+)\s*=")


class Converted:
    """a form made a user document: its text (CRLF lines), whether code was flagged, the controls removed"""

    def __init__(self, name, text, flagged, removed):
        self.name, self.text, self.flagged, self.removed = name, text, flagged, removed


def doc_name(form, remove):
    return form if remove else "doc" + form


def _prop_line(name, value):
    return f"   {name:<16}=   {value}"


def _header(lines, i, removed):
    """the form's Begin ... End: (new lines, index after it); lines[i] is "Begin VB.Form <name>" """
    out = []
    n = len(lines)
    # the root's own properties (a BeginProperty block is one), then its controls / menus
    items, j = [], i + 1
    while j < n:
        s = lines[j]
        st = s.strip()
        if s.startswith("   ") and not s.startswith("    ") and st.lower().startswith("beginproperty"):
            k = j + 1
            while k < n and not (lines[k].startswith("   ") and not lines[k].startswith("    ") and
                                 lines[k].strip().lower().startswith("endproperty")):
                k += 1
            name = st.split()[1] if len(st.split()) > 1 else ""
            items.append((name, lines[j:k + 1]))
            j = k + 1
            continue
        if st.lower().startswith("begin ") or st.lower() == "end":
            break
        m = _PROP.match(s)
        items.append((m.group(2) if m else "", [s]))
        j += 1
    # the size of the document: the form's client size in whole pixels (15 twips), as VB6's designer had it when the
    # add-in read it (ClientHeight 2000 -> 1995, VB-TESTS/DEV-56/b mw3 Form5; Phase 56b); ScaleWidth / ScaleHeight
    # with it in twips
    twips = not any(nm.lower() == "scalemode" and not re.match(r"^\s*ScaleMode\s*=\s*1\b", b[0], re.I)
                    for nm, b in items)
    size = {}
    for idx, (name, block) in enumerate(items):
        low = name.lower()
        m = re.match(r"^(\s*\w+\s*=\s*)(\d+)\s*$", block[0])
        if low in ("clientwidth", "clientheight") and m:
            v = int(int(m.group(2)) / 15.0 + 0.5) * 15
            size[low[6:]] = (int(m.group(2)), v)
            items[idx] = (name, [m.group(1) + str(v)])
    for idx, (name, block) in enumerate(items):
        low = name.lower()
        m = re.match(r"^(\s*\w+\s*=\s*)(\d+)\s*$", block[0])
        if twips and m and low in ("scalewidth", "scaleheight") and low[5:] in size and \
                int(m.group(2)) == size[low[5:]][0]:
            items[idx] = (name, [m.group(1) + str(size[low[5:]][1])])
    keep = []
    for name, block in items:
        low = name.lower()
        if low in _INVALID or low in ("hscrollsmallchange", "vscrollsmallchange"):
            continue
        if low == "scalemode" and re.match(r"^\s*ScaleMode\s*=\s*1\b", block[0], re.I):
            continue
        keep.append((name, block))
    keep.append(("HScrollSmallChange", [_prop_line("HScrollSmallChange", "225")]))
    keep.append(("VScrollSmallChange", [_prop_line("VScrollSmallChange", "225")]))
    keep.sort(key=lambda it: it[0].lower())
    for _, block in keep:
        out += block
    # the controls: an OLE container with an embedded object goes; a top menu gets its NegotiatePosition
    while j < n:
        s = lines[j]
        st = s.strip()
        if st.lower() == "end" and not s.startswith(" "):
            out.append(s)
            return out, j + 1
        if s.startswith("   Begin ") and not s.startswith("    "):
            k, depth = j + 1, 1
            while k < n and depth:
                t = lines[k].strip().lower()
                if t.startswith("begin ") or t == "begin":
                    depth += 1
                elif t == "end":
                    depth -= 1
                k += 1
            block = lines[j:k]
            parts = st.split()
            cls = parts[1] if len(parts) > 1 else ""
            cname = parts[2] if len(parts) > 2 else ""
            if cls.lower() == "vb.ole" and any(re.match(r"^\s*OleObjectBlob\s*=", b, re.I) for b in block):
                removed.append(cname)
                j = k
                continue
            if cls.lower() == "vb.menu":
                block = _menu(block)
            out += block
            j = k
            continue
        out.append(s)
        j += 1
    return out, j


def _menu(block):
    """a top-level menu: NegotiatePosition = 3 'Right when it has none, among its properties by their names"""
    props_end = 1
    while props_end < len(block) and not block[props_end].strip().lower().startswith(("begin ", "end")):
        props_end += 1
    props = block[1:props_end]
    if any(re.match(r"^\s*NegotiatePosition\s*=", p, re.I) for p in props):
        return block
    line = "      NegotiatePosition=   3  'Right"
    at = len(props)
    for idx, p in enumerate(props):
        m = _PROP.match(p)
        if m and m.group(2).lower() > "negotiateposition":
            at = idx
            break
    props = props[:at] + [line] + props[at:]
    return [block[0]] + props + block[props_end:]


def _attributes(attrs, new):
    out = []
    for s in attrs:
        m = re.match(r"^Attribute\s+(VB_\w+)\s*=", s, re.I)
        key = m.group(1).lower() if m else ""
        out.append({"vb_name": f'Attribute VB_Name = "{new}"',
                    "vb_globalnamespace": "Attribute VB_GlobalNameSpace = False",
                    "vb_creatable": "Attribute VB_Creatable = True",
                    "vb_predeclaredid": "Attribute VB_PredeclaredId = False",
                    "vb_exposed": "Attribute VB_Exposed = True"}.get(key, s))
    return out


def _code_body(line):
    """the statement of a line without its indent and its comment (a ' outside strings)"""
    s, q = [], False
    for c in line:
        if c == '"':
            q = not q
        elif c == "'" and not q:
            break
        s.append(c)
    return "".join(s).strip()


def _invalid_statement(line, form):
    body = _code_body(line)
    if not body:
        return False
    first = re.match(r"^([A-Za-z_]\w*)(\.([A-Za-z_]\w*))?", body)
    if not first:
        return False
    word, member = first.group(1), first.group(3)
    rest = body[first.end():]
    if member is None:
        if word.lower() in STATEMENTS and (rest == "" or rest[0] in " :\t"):
            return word.lower() != "end" or rest.strip() == "" or rest.strip().startswith(":")
        return word.lower() in _INVALID and (rest == "" or rest[0] in " =:\t(")
    return word.lower() in ("me", form.lower()) and member.lower() in _INVALID


def _invalid_member(line, form):
    body = _code_body(line)
    for m in re.finditer(r"\b(Me|" + re.escape(form) + r")\.([A-Za-z_]\w*)", body, re.I):
        if m.group(2).lower() in _INVALID:
            return _INVALID[m.group(2).lower()]
    return None


def _rename_events(line):
    return re.sub(r" Form_(?!Load\b)", " UserDocument_", line)


def convert_code(code, form, comment=True):
    """the code lines of a form for its user document: (lines, flagged)"""
    flagged = False
    out = []
    for line in code:
        if comment and _invalid_statement(line, form):
            out += [COMMENTED, "'" + line]
            flagged = True
            continue
        line = _rename_events(line)
        x = _invalid_member(line, form) if comment else None
        if x is not None:
            out += [MAY_BE + "':" + x + "'", line]
            flagged = True
            continue
        # (without "Comment out invalid code?" VB6's add-in leaves Me as it is: VB-TESTS/DEV-56/b mw5, Phase 56b)
        out.append(re.sub(r"\bMe\.", "UserDocument.", line) if comment else line)
    # a Form_Load: the document's Initialize calls it (after the declarations)
    if any(re.match(r"^\s*(?:(?:Public|Private)\s+)?Sub\s+Form_Load\s*\(", s, re.I) for s in out):
        init = next((i for i, s in enumerate(out)
                     if re.match(r"^\s*(?:(?:Public|Private)\s+)?Sub\s+UserDocument_Initialize\s*\(", s, re.I)), None)
        if init is not None:                    # a Form_Initialize too: the call at its end (VB6, DEV-56/b mw3 - mw5)
            end = next((i for i in range(init + 1, len(out)) if re.match(r"^\s*End\s+Sub\b", out[i], re.I)), None)
            out.insert(end if end is not None else init + 1, "    Call Form_Load")
        else:
            first = next((i for i, s in enumerate(out) if _PROC.match(s)), len(out))
            last = first
            while last > 0 and not out[last - 1].strip():
                last -= 1
            out[last:last] = ["Private Sub UserDocument_Initialize()", "    Call Form_Load", "End Sub", "", ""]
    return out, flagged


def convert_form(text, form, new, comment=True):
    """the text of a .frm (its lines, CRLF or LF) as the .dob of the user document new: a Converted"""
    lines = text.replace("\r\n", "\n").split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    out, removed = [], []
    i, n = 0, len(lines)
    while i < n:
        s = lines[i]
        m = re.match(r"^Begin\s+VB\.Form\s+(\w+)(\s*)$", s)
        if m:
            out.append(f"Begin VB.UserDocument {new}{m.group(2)}")
            body, i = _header(lines, i, removed)
            out += body
            break
        out.append(s)
        i += 1
    attrs = []
    while i < n and lines[i].startswith("Attribute "):
        attrs.append(lines[i])
        i += 1
    out += _attributes(attrs, new)
    code, flagged = convert_code(lines[i:], form, comment)
    out += code
    return Converted(new, "\r\n".join(out) + "\r\n", flagged, removed)


def convert_vbp_entries(entries, ptype, docs, removed_forms):
    """the entries ([key, value] of the .vbp) after the conversion: Type, the user documents after the last member,
    the forms removed, Startup "(None)", CompatibleMode "1", StartMode 1"""
    rm = {f.lower() for f in removed_forms}
    out = []
    for k, v in entries:
        key = k.strip()
        if v is not None and key == "Form" and v.strip().strip('"').lower() in rm:
            continue
        if v is not None and key == "Type":
            v = ptype
        elif v is not None and key == "Startup":
            v = '"(None)"'
        elif v is not None and key == "CompatibleMode":
            v = '"1"'
        elif v is not None and key == "StartMode":
            v = "1"
        out.append([k, v])
    last = max([i for i, (k, v) in enumerate(out) if v is not None and k.strip() in
                ("Reference", "Object", "Form", "Module", "Class", "UserControl", "PropertyPage", "UserDocument",
                 "Designer")] or [0])
    for d in docs:
        last += 1
        out.insert(last, ["UserDocument", d])
    return out


def summary():
    """the Summary Report: VB6's words (its add-in's AXDocWiz.txt, VB-TESTS/DEV-56 mw; Phase 56b)"""
    return ('The ActiveX Document Migration Wizard has finished converting your forms.\r\n'
            '\r\n'
            'What To Do Next\r\n'
            '===============\r\n'
            'ActiveX Document based applications provide a seamless way for Visual Basic developers to create '
            'applications that run in-place in ActiveX Document container applications, such as Microsoft '
            'Internet Explorer and Microsoft Office Binder. \r\n'
            'While a UserDocument is very similar to a standard Visual Basic form, there are subtle differences. '
            'For example, with a standard form, there are methods to show, hide, load, and unload forms. But '
            "because the UserDocument object's display and lifetime are handled by the container, these methods "
            "don't apply. Additionally, navigating between ActiveX documents typically requires using the "
            'Hyperlink object.\r\n'
            '\r\n'
            'To test your new ActiveX document in Internet Explorer:\r\n'
            '1 Press F5 to run your project.\r\n'
            '2 Switch to Internet Explorer.\r\n'
            '3 On the File menu, click Open, and type in the name of the temporary .vbd file created for your '
            'ActiveX document, then click OK.\r\n'
            '4 You can then test and debug your project in the same manner as any other ActiveX DLL or EXE '
            'project.\r\n'
            '\r\n'
            'To test your new ActiveX document in Office Binder:\r\n'
            '1 Press F5 to run your project.\r\n'
            '2 Switch to Office Binder\r\n'
            "3 On the Section menu click Add to display the Add Section dialog box. From the list of ProgID's, "
            'double-click the ProgID of your ActiveX document.\r\n'
            '4 You can then test and debug your project in the same manner as any other ActiveX DLL or EXE '
            'project.\r\n'
            ' \r\n'
            'For a step-by-step lesson that teaches the basic principles of creating an ActiveX document from '
            'scratch, see Chapter 5, "Creating an ActiveX Document," in "Creating ActiveX Components," in the '
            'Component Tools Guide, available in the Professional and Enterprise editions.\r\n'
            '\r\n'
            'For more details about ActiveX document creation, see Chapter 11, "Building an ActiveX Document," '
            'in "Creating ActiveX Components," in the Component Tools Guide, available in the Professional and '
            'Enterprise editions.\r\n'
            '\r\n'
            '\r\n'
            '\r\n')



__all__ = ["INVALID", "convert_form", "convert_code", "convert_vbp_entries", "doc_name", "summary", "Converted"]
