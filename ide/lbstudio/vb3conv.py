"""The projects of VB3 / VB2 (.MAK) and of VB4 (16-bit and 32-bit), opened as VB6 opens them (Phase 43).

What VB6 does with them was measured with the VB6 IDE (VB6 oracle VB-TESTS/DEV-43, t2 t3 t3b t3c t4 t5 pong):

  .MAK of VB3   lbvc/project/vb3.py reads it; the questions VB6 asks come in its order (a binary form, a .VBX
                that is not there, the Custom Control Upgrade dialog, "This file was saved in a previous version
                of Visual Basic" for each form, the DAO 2.5 reference); the forms become forms of VB6 here, as
                VB6 writes them when the project is saved (the .vbp under the name of the .MAK)
  forms of VB4  VERSION 4.00: the same question, then their fonts, PaletteMode, the 16-bit controls of the
                .VBX (PictureBoxes) and the attributes as VB6 writes them

The forms are written with the property tables of the designer (vbprops, ocxlib), so a converted form is the form
the designer of LinBASIC Studio would write.
"""
import os
import re

from lbvc.project import vb3
from lbvc.project.source import (Control, Property, PropertyBlock, SourceFile, FrxRef, parse_value,
                                 split_comment)
from lbvc.project.frx import FrxData

from . import vbprops as V
from . import ocxlib

# the font VB3 gives a form and its controls when the .FRM names none (VB6 oracle t3 Form2, t5 MDI1 / FORM6)
VB3_FONT = {"Name": "MS Sans Serif", "Size": 8.25, "Charset": None, "Weight": 700, "Underline": False,
            "Italic": False, "Strikethrough": False}
VB6_FONT = {"Name": "MS Sans Serif", "Size": 8.25, "Charset": None, "Weight": 400, "Underline": False,
            "Italic": False, "Strikethrough": False}
# the fonts of Windows that have one character set (VB6 keeps the one of the ANSI code page: Charset 161 on a
# Greek Windows); a TrueType font keeps 0 (Times New Roman, Courier New, Arial)
RASTER_FONTS = {"ms sans serif", "ms serif", "system", "small fonts", "courier", "fixedsys", "terminal", "modern",
                "roman", "script"}

# the intrinsic controls of a form of VB3 (lower case) -> the class of VB6
VB_CLASS = {"form": "Form", "mdiform": "MDIForm", "commandbutton": "CommandButton", "checkbox": "CheckBox",
            "optionbutton": "OptionButton", "label": "Label", "textbox": "TextBox", "frame": "Frame",
            "combobox": "ComboBox", "listbox": "ListBox", "hscrollbar": "HScrollBar", "vscrollbar": "VScrollBar",
            "timer": "Timer", "drivelistbox": "DriveListBox", "dirlistbox": "DirListBox",
            "filelistbox": "FileListBox", "shape": "Shape", "line": "Line", "image": "Image",
            "picturebox": "PictureBox", "menu": "Menu", "data": "Data", "ole": "OLE"}
# VB3 had no Appearance (its controls are flat), its windows have the colours of a window, not of a button
FLAT = {"Form", "MDIForm", "CommandButton", "CheckBox", "OptionButton", "Frame", "Label", "TextBox", "ListBox",
        "ComboBox", "PictureBox", "Image", "Data", "DriveListBox", "DirListBox", "FileListBox", "OLE"}
WINDOW_COLORS = {"Form", "PictureBox", "Label", "Frame", "CheckBox", "OptionButton"}
HAS_FONT = {"Form", "CommandButton", "CheckBox", "OptionButton", "Frame", "Label", "TextBox", "ListBox", "ComboBox",
            "PictureBox", "Data", "DriveListBox", "DirListBox", "FileListBox"}
FONT_PROPS = {"fontname", "fontsize", "fontbold", "fontitalic", "fontstrikethru", "fontunderline"}
VB2_PROPS = {"ctlname", "formname"}             # the name of VB1 / VB2: VB6 logs them as invalid

# an .OCX that replaces a .VBX writes these itself (VB6 oracle t3c FORM2, t5 FORM5)
CONV_EXTRA = {
    "SSPanel": [("BackColor", -2147483633)], "SSRibbon": [("BackColor", -2147483633)],
    "MSComm": [("DTREnable", True), ("ParityReplace", 32)],
    "CommonDialog": [("FontSize", 0), ("MaxFileSize", 256)],
    "MMControl": [("FileName", "")],
    "MAPISession": [("DownloadMail", True), ("LogonUI", True), ("NewSession", False)],
    "MAPIMessages": [("AddressEditFieldCount", 1), ("AddressModifiable", False), ("AddressResolveUI", False),
                     ("FetchSorted", False), ("FetchUnreadOnly", False)],
    "Graph": [("BorderStyle", 1), ("RandomData", 1), ("ColorData", 0), ("ExtraData", 0), ("ExtraData[]", 0),
              ("FontFamily", 0), ("FontSize", 0), ("FontStyle", 0), ("GraphData", 0), ("GraphData[]", 0),
              ("LabelText", 0), ("LegendText", 0), ("PatternData", 0), ("SymbolData", 0), ("XPosData", 0),
              ("XPosData[]", 0)],
    "AniPushButton": [("Picture", "$ANIFRAMES")],
    "MaskEdBox": [("PromptChar", "_")],
}
# the size in HIMETRIC it writes: the one the .OCX starts with (100 x 50 pixels for the controls of MFC), not the
# size on the form; the MMControl writes its size on the form (None)
CONV_EXTENT = {"Graph": (1500, 1500), "MSComm": (570, 570), "CommonDialog": (480, 480), "PictureClip": (975, 375),
               "MAPISession": (570, 570), "MAPIMessages": (570, 570), "MMControl": None}
# the order in which an .OCX writes what the .VBX had, when ocxlib has none for the designer
CONV_BAG = {"PictureClip": ["Rows", "Cols"]}
# the properties of the extender (written before _ExtentX, in alphabetical order)
EXTENDER = {"(Name)", "Index", "Left", "Top", "Width", "Height", "TabIndex", "TabStop", "Tag", "Visible",
            "ToolTipText", "HelpContextID", "WhatsThisHelpID", "DragIcon", "DragMode", "CausesValidation"}

LOG_CLASS = "Line {line}: Class {cls} of control {name} was not a loaded control class."
LOG_PROP = "Line {line}: The property name {prop} in {name} is invalid."

# the 16-bit Standard OLE Types of VB4 (OC25.DLL) -> stdole2 of VB6 (VB6 oracle t4)
OLE16_GUID = "{BEF6E001-A874-101A-8BBA-00AA00300CAB}"
STDOLE2_REF = r"*\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\Windows\system32\stdole2.tlb#Standard OLE Types"
# Add of the DAO question: the DAO 2.5/3.5 Compatibility Library (dao2535.tlb; the compiler's DAO)
DAO25_REF = (r"*\G{00025E04-0000-0000-C000-000000000046}#3.5#0#..\..\..\Program Files\Common Files\Microsoft "
             r"Shared\DAO\dao2535.tlb#Microsoft DAO 2.5/3.5 Compatibility Library")

# the keys of a .vbp after its members, in the order VB6 writes them (a project VB6 converts: DEV-43 t3 / t4)
VBP_ORDER = ["IconForm", "Startup", "HelpFile", "Title", "ExeName32", "Path32", "Command32", "Name",
             "HelpContextID", "Description", "CompatibleMode", "CompatibleEXE32", "VersionCompatible32", "MajorVer",
             "MinorVer", "RevisionVer", "AutoIncrementVer", "ServerSupportFiles", "VersionComments",
             "VersionCompanyName", "VersionFileDescription", "VersionLegalCopyright", "VersionLegalTrademarks",
             "VersionProductName", "CondComp", "CompilationType", "OptimizationType", "FavorPentiumPro(tm)",
             "CodeViewDebugInfo", "NoAliasing", "BoundsCheck", "OverflowCheck", "FlPointCheck", "FDIVCheck",
             "UnroundedFP", "StartMode", "Unattended", "Retained", "ThreadPerObject", "MaxNumberOfThreads",
             "ThreadingModel", "DebugStartupOption"]
VBP_DEFAULTS = [("Command32", '""'), ("HelpContextID", '"0"'), ("CompatibleMode", '"0"'), ("MajorVer", "1"),
                ("MinorVer", "0"), ("RevisionVer", "0"), ("AutoIncrementVer", "0"), ("ServerSupportFiles", "0"),
                ("CompilationType", "0"), ("OptimizationType", "0"), ("FavorPentiumPro(tm)", "0"),
                ("CodeViewDebugInfo", "0"), ("NoAliasing", "0"), ("BoundsCheck", "0"), ("OverflowCheck", "0"),
                ("FlPointCheck", "0"), ("FDIVCheck", "0"), ("UnroundedFP", "0"), ("StartMode", "0"),
                ("Unattended", "0"), ("Retained", "0"), ("ThreadPerObject", "0"), ("MaxNumberOfThreads", "1")]
MEMBER_KEYS = ("Type", "Reference", "Object", "Form", "Module", "Class", "UserControl", "PropertyPage",
               "UserDocument", "Designer", "RelatedDoc", "ResFile32")


# the OLE container of a form of VB3 (MSOLE2.VBX): VB6's OLE control (its TabIndex, its Appearance: t3 FORM2)
OLE_PROPS = V.COMMON + [V.APPEARANCE, V._c("BackColor", V.WINDOW), V._e("BackStyle", "backstyle", 1),
                        V._e("BorderStyle", "border", 1), V.HELPID, V.TABINDEX, V.TABSTOP]


def _props_type(cls):
    """the property table of a class of VB6 (the OLE control: OLE_PROPS)"""
    return "OLE" if cls == "OLE" else cls


if "OLE" not in V.CLASSES:
    V.CLASSES["OLE"] = OLE_PROPS


def charset_for(name, encoding):
    if str(name).strip().lower() in RASTER_FONTS:
        return V.CHARSET_OF_CODEPAGE.get(encoding, 0)
    return 0


def _ask_default(kind, **kw):
    """the answers when nobody is asked (lbvc, tests): continue, OK, the upgrade, no DAO reference"""
    return {"dao": ("dont", False), "oldform": "ok"}.get(kind, True)


# ------------------------------------------------------------------ reading a form of VB3
class _Node:
    __slots__ = ("cls", "name", "props", "children", "line", "parent")

    def __init__(self, cls, name, line):
        self.cls, self.name, self.line = cls, name, line
        self.props = []                         # [(name, raw value, comment, line)]
        self.children = []
        self.parent = None

    def get(self, name):
        for n, raw, _c, _l in self.props:
            if n.lower() == name.lower():
                return raw
        return None

    def walk(self):
        yield self
        for c in self.children:
            yield from c.walk()


_VB3_FRX = re.compile(r'^"?([^":]+\.[Ff][Rr][Xx])"?:([0-9A-Fa-f]{4,8})$')


def _value(raw):
    """a value of a .FRM of VB3: as VB6's (a .FRX of VB3 is named without quotes: FORM1.FRX:0000)"""
    m = _VB3_FRX.match(raw.strip())
    if m and not raw.strip().startswith('"' + m.group(1) + '":') and '"' not in raw.strip()[1:-6]:
        return FrxRef(m.group(1), int(m.group(2), 16), False)
    return parse_value(raw)


def read_vb3_form(text):
    """(root node, code lines) of the text of a form of VB3 / VB2"""
    lines = text.replace("\r\n", "\n").split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    i, n = 0, len(lines)
    while i < n and not lines[i].strip():
        i += 1
    if i < n and lines[i].strip().upper().startswith("VERSION"):
        i += 1
    root, stack = None, []
    while i < n:
        s = lines[i].strip()
        no = i + 1
        i += 1
        if not s:
            continue
        if s.startswith("Begin "):
            parts = s.split()
            node = _Node(parts[1] if len(parts) > 1 else "", parts[2] if len(parts) > 2 else "", no)
            if stack:
                node.parent = stack[-1]
                stack[-1].children.append(node)
            else:
                root = node
            stack.append(node)
        elif s == "End":
            if stack:
                stack.pop()
            if not stack:
                break
        elif stack:
            key, sep, rest = s.partition("=")
            if sep:
                raw, com = split_comment(rest.strip())
                stack[-1].props.append((key.strip(), raw, com, no))
        else:
            i -= 1
            break
    return root, lines[i:]


# ------------------------------------------------------------------ writing the controls of VB6
def _typed(p, raw):
    """the value of a property for vbprops.apply, from the text of a .FRM"""
    v = _value(raw)
    if isinstance(v, FrxRef):
        return v
    if p.kind == "bool":
        return V._num(v) != 0
    if p.kind == "color":
        return int(V._num(v)) & 0xFFFFFFFF
    if p.kind in ("enum", "int", "index"):
        return int(V._num(v))
    if p.kind in ("pos", "scale", "num", "single", "formpos"):
        return V._num(v)
    if p.kind == "shortcut":
        return raw.strip()
    if isinstance(v, (int, float)) and p.kind in ("string", "text"):
        return raw.strip().strip('"')
    return v


def _set(ctl, type_name, name, raw):
    """a property of the .FRM of VB3 onto a control of VB6 as VB6 writes it; False when the class has none"""
    p = V.prop_def(type_name, name)
    if p is None or p.kind in ("name", "formpos", "font", "readonly"):
        return False
    v = _typed(p, raw)
    if isinstance(v, FrxRef):
        V.put(ctl, p.name, v)
        return True
    V.apply(ctl, p, v)
    return True


def _force(ctl, name, value):
    """a property an .OCX writes whatever its value (CONV_EXTRA): in its order, colours and enumerations as numbers"""
    if value == "$ANIFRAMES":
        value = FrxData("raw", ocxlib.ANI_NOFRAMES)
    V.remove(ctl, name)
    p = Property(name, value)
    bag = list(V._bag_of(ctl) or [])
    if name in bag or not bag:
        V._insert_item(ctl, p, name)
    else:
        ctl.items.append(p)
        ctl.order.append(("p", p))


def _font(node, encoding, base):
    """the Font of a control of VB3: its FontName ... over base (the font of VB3); None when it names none"""
    f = dict(base)
    named = False
    for n, raw, _c, _l in node.props:
        k = n.lower()
        if k not in FONT_PROPS:
            continue
        named = True
        v = parse_value(raw)
        if k == "fontname":
            f["Name"] = str(v)
        elif k == "fontsize":
            f["Size"] = V._num(v)
        elif k == "fontbold":
            f["Weight"] = 700 if V._num(v) else 400
        elif k == "fontitalic":
            f["Italic"] = bool(V._num(v))
        elif k == "fontunderline":
            f["Underline"] = bool(V._num(v))
        elif k == "fontstrikethru":
            f["Strikethrough"] = bool(V._num(v))
    f["Charset"] = charset_for(f["Name"], encoding)
    return f, named


class FormConverter:
    """one form of VB3 / VB2 -> a SourceFile of VB6 and the lines of its .log"""

    def __init__(self, upgraded, encoding):
        self.upgraded = upgraded                # lower class of VB3 -> (OcxLib, OcxControl)
        self.encoding = encoding
        self.class_log, self.prop_log = [], []
        self.libs = []                          # the libraries the form uses (for its Object lines)
        self.tab = []                           # [(control, its TabIndex of VB3 or None)]

    # -- the form
    def convert(self, text, name_hint=None):
        root, code = read_vb3_form(text)
        if root is None:
            raise ValueError("not a form")
        cls = VB_CLASS.get(root.cls.lower(), "Form")
        name = root.name or name_hint or "Form1"
        form = Control(f"VB.{cls}", name)
        self.form = form
        self.form_font = None
        self._form_props(root, form, cls)
        for ch in root.children:
            self._add(form, ch)
        _graphical_last(form)
        self._form_geo(form, cls)
        self._tabindex()
        sf = SourceFile(None, "Form")
        sf.version = "VERSION 5.00"
        sf.root = form
        sf.encoding = self.encoding
        order = getattr(self, "lib_order", [])
        libs = sorted(self.libs, key=lambda l: order.index(l) if l in order else len(order))
        sf.objects = [lib.frm_line for lib in libs]
        sf.attributes = [(n, v, f"Attribute {n} = {v}") for n, v in
                         (("VB_Name", f'"{name}"'), ("VB_GlobalNameSpace", "False"), ("VB_Creatable", "False"),
                          ("VB_PredeclaredId", "True"), ("VB_Exposed", "False"))]
        sf.code = convert_code(code)
        return sf

    def _form_props(self, node, form, cls):
        geo = {}
        for n, raw, com, line in node.props:
            k = n.lower()
            if k in VB2_PROPS:
                self.prop_log.append((line, n, node.name))
                continue
            if k in FONT_PROPS:
                continue
            if k in ("height", "left", "top", "width", "clientheight", "clientleft", "clienttop", "clientwidth",
                     "scaleheight", "scalewidth"):
                geo[k] = V._num(parse_value(raw))
                continue
            if not _set(form, cls, n, raw):
                V.put(form, n, _value(raw))
        if cls in FLAT:
            V.apply(form, V.prop_def(cls, "Appearance"), 0)
        if form.prop("BackColor") is None:
            V.put(form, "BackColor", V.VBColor(V.APPWORKSPACE if cls == "MDIForm" else V.WINDOW))
        if cls == "Form":
            if form.prop("ForeColor") is None:
                V.put(form, "ForeColor", V.VBColor(V.WINDOWTEXT))
            f, _named = _font(node, self.encoding, VB3_FONT)
            self.form_font = f
            V.set_font(form, f, VB6_FONT)
            V.put(form, "PaletteMode", 1, comment="UseZOrder")
        self.geo = geo

    def _form_geo(self, form, cls):
        geo = self.geo
        # the place of the window on whole pixels (VB6 oracle t5); a form of VB2 has its outer size only (t2)
        if "clientwidth" in geo or "clientheight" in geo:
            cl, ct, cw, ch = vb3.client_rect(geo.get("clientleft", 0), geo.get("clienttop", 0),
                                             geo.get("clientwidth", 0), geo.get("clientheight", 0))
            for k, v in (("ClientHeight", ch), ("ClientLeft", cl), ("ClientTop", ct), ("ClientWidth", cw)):
                V.put(form, k, v)
        else:
            x, y = vb3.round_px(geo.get("left", 0)), vb3.round_px(geo.get("top", 0))
            w, h = vb3.round_px(geo.get("width", 4800)), vb3.round_px(geo.get("height", 3600))
            V.set_outer_rect(form, x, y, w, h)
        if cls == "Form":
            mode = V._num(form.get("ScaleMode", 1))
            if mode == 1 or "scaleheight" not in geo:
                V.put(form, "ScaleHeight", V._num(form.get("ClientHeight")))
                V.put(form, "ScaleWidth", V._num(form.get("ClientWidth")))
            else:
                V.put(form, "ScaleHeight", geo["scaleheight"])
                V.put(form, "ScaleWidth", geo.get("scalewidth", V._num(form.get("ClientWidth"))))

    # -- its controls
    def _ambient(self):
        return self.form_font if self.form_font is not None else VB6_FONT

    def _add(self, parent, node):
        low = node.cls.lower()
        if low in VB_CLASS and low not in ("form", "mdiform"):
            c = self._intrinsic(node, VB_CLASS[low])
        elif low in self.upgraded:
            c = self._ocx(node, *self.upgraded[low])
        else:
            c = self._picture(node)
        parent.add_child(c)
        for ch in node.children:
            self._add(c, ch)
        _graphical_last(c)

    def _intrinsic(self, node, cls):
        c = Control(f"VB.{cls}", node.name)
        text = None
        for n, raw, com, line in node.props:
            k = n.lower()
            if k in VB2_PROPS:
                self.prop_log.append((line, n, node.name))
                continue
            if k in FONT_PROPS:
                continue
            if k == "text" and cls == "TextBox":
                text = raw
                continue
            if k == "tabindex":
                continue
            if not _set(c, cls, n, raw):
                V.put(c, n, _value(raw))
        if cls == "TextBox" and text is not None:
            v = _value(text)
            v = v if isinstance(v, str) else text.strip().strip('"')
            if V._num(c.get("MultiLine", 0)) and v:   # VB6 keeps the Text of a MultiLine TextBox in the .frx (t5)
                V.put(c, "Text", FrxData("text", v))
            else:
                V.apply(c, V.prop_def("TextBox", "Text"), v)
        if cls in FLAT:
            V.apply(c, V.prop_def(cls, "Appearance"), 0)
        if cls in WINDOW_COLORS:
            if c.prop("BackColor") is None:
                V.put(c, "BackColor", V.VBColor(V.WINDOW))
            if c.prop("ForeColor") is None:
                V.put(c, "ForeColor", V.VBColor(V.WINDOWTEXT))
        if cls in HAS_FONT:
            f, _named = _font(node, self.encoding, VB3_FONT)
            V.set_font(c, f, self._ambient())
        if cls == "Data":                       # the database properties VB6 always writes (t5 FORM6)
            for p in V.props_of("Data"):
                if p.always and p.kind not in ("pos",) and c.prop(p.name) is None:
                    V.apply(c, p, "Access 2000;" if p.name == "Connect" else p.default)
            if (c.get("Connect") or "") == "":
                V.put(c, "Connect", "Access 2000;")
        self._tab(c, node)
        return c

    def _tab(self, c, node):
        if V.prop_def(c.type_name, "TabIndex") is None:
            return
        t = node.get("TabIndex")
        V.put(c, "TabIndex", 0)
        self.tab.append((c, int(V._num(parse_value(t))) if t is not None else None))

    def _ocx(self, node, lib, oc):
        cls = oc.cls
        c = Control(f"{lib.key}.{cls}", node.name)
        if lib not in self.libs:
            self.libs.append(lib)
        h, w = node.get("Height"), node.get("Width")
        x, y = node.get("Left"), node.get("Top")
        if cls == "PictureClip":                # VB6 places it at 15, 15 (t5 FORM5)
            V.put(c, "Left", 15)
            V.put(c, "Top", 15)
        elif oc.invisible:
            V.put(c, "Left", V._num(parse_value(x or "0")))
            V.put(c, "Top", V._num(parse_value(y or "0")))
        else:
            for k, raw, d in (("Height", h, oc.h), ("Left", x, 0), ("Top", y, 0), ("Width", w, oc.w)):
                V.put(c, k, V._num(parse_value(raw)) if raw is not None else d)
        idx = node.get("Index")
        if idx is not None:
            V.put(c, "Index", int(V._num(parse_value(idx))))
        ext = CONV_EXTENT.get(cls, (1500, 750))
        if ext is None:
            ext = (V._num(parse_value(w or str(oc.w))), V._num(parse_value(h or str(oc.h))))
        ex, ey = ocxlib.extent(ext[0]), ocxlib.extent(ext[1])
        head = []
        if oc.stock is not None:
            head = [("_Version", oc.version), ("_ExtentX", ex), ("_ExtentY", ey), ("_StockProps", oc.stock)]
        else:
            head = [("_ExtentX", ex), ("_ExtentY", ey)] + ([("_Version", oc.version)] if oc.version else [])
        for k, v in head:
            p = Property(k, v)
            c.items.append(p)
            c.order.append(("p", p))
        old_bag = oc.bag
        if not oc.bag:                          # (VB6: after _Version, in alphabetical order: CommonDialog)
            oc.bag = CONV_BAG.get(cls) or sorted((p.name for p in V.props_of(cls) if p.name not in EXTENDER),
                                                 key=str.lower)
        try:
            for n, raw, com, line in node.props:
                k = n.lower()
                if k in ("height", "left", "top", "width", "index", "tabindex") or k in FONT_PROPS:
                    continue
                _set(c, cls, n, raw)            # (a property the .OCX has not: VB6 drops it, logs nothing)
            for k, v in CONV_EXTRA.get(cls, []):
                if c.prop(k) is None:
                    _force(c, k, v)
            f, named = _font(node, self.encoding, VB3_FONT)
            if named:
                V.set_font(c, f, self._ambient())
        finally:
            oc.bag = old_bag
        self._tab(c, node)
        return c

    def _picture(self, node):
        """a control of a .VBX that is not upgraded: a PictureBox (VB6: 'was not a loaded control class')"""
        self.class_log.append((node.line, node.cls, node.name))
        c = Control("VB.PictureBox", node.name)
        V.apply(c, V.prop_def("PictureBox", "Appearance"), 0)
        V.put(c, "BackColor", V.VBColor(V.WINDOW))
        fore = node.get("ForeColor")
        V.put(c, "ForeColor", V.VBColor(V._num(parse_value(fore)) if fore is not None else V.WINDOWTEXT))
        h = V._num(parse_value(node.get("Height") or "480"))
        w = V._num(parse_value(node.get("Width") or "1200"))
        for k, v in (("Height", h), ("Left", V._num(parse_value(node.get("Left") or "0"))), ("ScaleHeight", h - 30),
                     ("ScaleWidth", w - 30), ("Top", V._num(parse_value(node.get("Top") or "0"))), ("Width", w)):
            V.put(c, k, v)
        for n, raw, com, line in node.props:
            k = n.lower()
            if k in ("height", "left", "top", "width", "tabindex", "forecolor") or k in FONT_PROPS:
                continue
            if not _set(c, "PictureBox", n, raw):
                self.prop_log.append((line, n, node.name))
        f, named = _font(node, self.encoding, VB3_FONT)
        if named:
            V.set_font(c, f, self._ambient())
        self._tab(c, node)
        return c

    def _tabindex(self):
        """the TabIndex of VB3 kept where it is one of 0 .. n-1 and not taken; the others (and the controls that
        had none) get the free numbers in the order of the form (VB6 oracle t3 FORM1 / FORM2, t5 FORM5)"""
        n = len(self.tab)
        taken, late = set(), []
        for c, t in self.tab:
            if t is not None and 0 <= t < n and t not in taken:
                taken.add(t)
                c.prop("TabIndex").value = t
            else:
                late.append(c)
        free = [i for i in range(n) if i not in taken]
        for c, i in zip(late, free):
            c.prop("TabIndex").value = i

    def log_lines(self):
        out = [LOG_CLASS.format(line=l, cls=c, name=n) for l, c, n in self.class_log]
        out += [LOG_PROP.format(line=l, prop=p, name=n) for l, p, n in sorted(self.prop_log)]
        return out


GRAPHICAL = {"Label", "Image", "Shape", "Line", "OLE"}


def _graphical_last(ctl):
    """VB6 writes the controls without a window of a form of VB3 after the others, the menus last (VB6 oracle
    t3 FORM2: OLE1 after FooBox1, t5 FORM6: Image1 after Text1)"""
    def rank(c):
        return 2 if c.type_name == "Menu" else 1 if c.cls.startswith("VB.") and c.type_name in GRAPHICAL else 0
    kids = sorted(ctl.children, key=rank)
    if kids == ctl.children:
        return
    ctl.children = kids
    props = [(k, it) for k, it in ctl.order if k != "c"]
    ctl.order = props + [("c", c) for c in kids]


_PROC = re.compile(r"^(\s*)((?:Static\s+)?)(Sub|Function)(\s+)([A-Za-z_]\w*)\s*\(", re.IGNORECASE)


def convert_code(lines):
    """the code of a form of VB3: its procedures are private to the form (VB6: Private Sub Form_Load(), the
    general procedures too: t5 FORM6 Helper)"""
    out = []
    for line in lines:
        m = _PROC.match(line)
        if m:
            line = f"{m.group(1)}Private {m.group(2)}{m.group(3)}{m.group(4)}{m.group(5)}(" + line[m.end():]
        out.append(line)
    return out


# ------------------------------------------------------------------ the project
def upgraded_classes(keys):
    """lower class of a form of VB3 -> (OcxLib, OcxControl), for the libraries of the upgraded .VBX"""
    out = {}
    for vbx_low, key in keys:
        lib = ocxlib.LIB_BY_KEY.get(key.lower())
        if lib is None:
            continue
        for low, cls in vb3.VBX_CLASSES.get(vbx_low, {}).items():
            oc = next((c for c in lib.controls if c.cls.lower() == cls.lower()), None)
            if oc is not None:
                out[low] = (lib, oc)
    return out


class MakResult:
    def __init__(self):
        self.vbp_lines = []                     # [[key, value]]
        self.members = []                       # [(kind, name, rel, sf or None, dirty)]
        self.logs = []                          # [(log path, lines)]


def convert_mak(path, encoding, ask=None):
    """a .MAK of VB3 -> MakResult (None: the user cancelled the load), asking what VB6 asks"""
    ask = ask or _ask_default
    pdir = os.path.dirname(os.path.abspath(path))
    with open(path, "rb") as f:
        text = f.read().decode(encoding, errors="surrogateescape")
    entries = vb3.parse_mak(text)
    keys = {e.key.lower(): e.value for e in entries if e.kind == "key"}
    forms, mods, ne, textvbx = [], [], [], []
    for e in entries:
        if e.kind == "form":
            full = vb3.host_path(pdir, e.text)
            if not os.path.isfile(full):
                st = "nofile" if os.path.isdir(os.path.dirname(full)) else "nopath"
                msg = ("File not found: '{0}'" if st == "nofile" else "Path not found: '{0}'").format(e.text)
                if not ask("missing", message=msg + "--Continue Loading Project?"):
                    return None
                continue
            if vb3.is_binary_form(full):
                name = os.path.basename(e.text.replace("\\", "/"))
                if not ask("binary", message=f"'{name}' is in binary format and cannot be loaded into VB6."
                                             f"--Continue Loading Project?"):
                    return None
                continue
            forms.append((e, full))
        elif e.kind in ("module", "file"):
            mods.append(e)
        elif e.kind == "vbx":
            low = os.path.basename(e.text.replace("\\", "/")).lower()
            if low == vb3.MSOLE2:
                continue
            st = vb3.vbx_state(pdir, e.text)
            if st in ("nofile", "nopath"):
                msg = ("File not found: '{0}'" if st == "nofile" else "Path not found: '{0}'").format(e.text)
                if not ask("missing", message=msg + "--Continue Loading Project?"):
                    return None
            elif st == "text":
                textvbx.append(e)
            else:
                ne.append((e, low))
    up = [(low, vb3.VBX_TABLE[low]) for e, low in ne if low in vb3.VBX_TABLE]
    nokey = [os.path.basename(e.text.replace("\\", "/")).upper() for e, low in ne if low not in vb3.VBX_TABLE]
    if ne:
        names = sorted(os.path.basename(e.text.replace("\\", "/")).upper() for e, low in ne if low in vb3.VBX_TABLE)
        if not ask("upgrade", upgrade=names, nokey=sorted(nokey)):
            return None
    upgraded = upgraded_classes(up)
    res = MakResult()
    res.vbp_lines.append(["Type", "Exe"])
    first_form = None
    all_ok = False
    convs = {}
    for e, full in forms:
        if not all_ok:
            a = ask("oldform", path=full)
            all_ok = a == "all"
        with open(full, "rb") as f:
            data = f.read().decode(encoding, errors="surrogateescape")
        conv = FormConverter(upgraded, encoding)
        conv.lib_order = [ocxlib.LIB_BY_KEY.get(k.lower()) for _l, k in up]
        try:
            sf = conv.convert(data, os.path.splitext(os.path.basename(full))[0])
        except ValueError:
            continue
        sf.path = full
        convs[id(e)] = (conv, sf, full)
    ordinal = 0
    names = set()
    for e in entries:
        if e.kind == "form" and id(e) in convs:
            conv, sf, full = convs[id(e)]
            res.vbp_lines.append(["Form", e.text])
            res.members.append(("Form", sf.root.name, e.text, sf, True))
            first_form = first_form or sf.root.name
            names.add(sf.root.name.lower())
            if conv.class_log or conv.prop_log:
                res.logs.append((os.path.splitext(full)[0] + ".log", conv.log_lines()))
        elif e.kind in ("module", "file") and e in mods:
            ordinal += 1
            stem = os.path.splitext(os.path.basename(e.text.replace("\\", "/")))[0]
            name = vb3.module_name(stem, ordinal)
            names.add(name.lower())
            res.vbp_lines.append(["Module", f"{name}; {e.text}"])
            res.members.append(("Module", name, e.text, None, False))
    seen = []
    for low, key in up:
        lib = ocxlib.LIB_BY_KEY.get(key.lower())
        if lib is not None and lib not in seen:
            seen.append(lib)
            res.vbp_lines.append(["Object", lib.vbp_line])
    for e in textvbx:                           # a .VBX that is not one: VB6 makes it a module (t3b)
        stem = os.path.splitext(os.path.basename(e.text.replace("\\", "/")))[0]
        res.vbp_lines.append(["Module", f"{stem}; {e.text}"])
        res.members.append(("Module", stem, e.text, None, False))
    choice = ask("dao")
    if isinstance(choice, tuple) and choice[0] == "add":
        res.vbp_lines.insert(1, ["Reference", DAO25_REF])
    if "iconform" in keys:
        res.vbp_lines.append(["IconForm", keys["iconform"]])
    elif first_form:                            # (VB6: the first form, t2 / t5)
        res.vbp_lines.append(["IconForm", f'"{first_form}"'])
    res.vbp_lines.append(["Startup", f'"{first_form}"' if first_form else '"Sub Main"'])
    if "helpfile" in keys:
        res.vbp_lines.append(["HelpFile", keys["helpfile"]])
    if "title" in keys:
        res.vbp_lines.append(["Title", keys["title"]])
    res.vbp_lines.append(["Command32", '"' + vb3.unquote(keys.get("command", "")).replace('"', '""') + '"'])
    res.vbp_lines.append(["Name", '"' + os.path.splitext(os.path.basename(path))[0] + '"'])
    for k, v in VBP_DEFAULTS:
        if k not in ("Command32",):
            res.vbp_lines.append([k, v])
    for log, lines in res.logs:                 # VB6 writes the .log when it loads the form
        try:
            with open(log, "wb") as f:
                f.write(("\r\n".join(lines) + "\r\n").encode(encoding, errors="replace"))
        except OSError:
            pass
    return res


# ------------------------------------------------------------------ the forms of VB4
def _font_block(blk, encoding):
    """BeginProperty Font of VB4 (name, charset, weight, size ... in lower case) as VB6 writes it"""
    vals = {}
    for it in blk.items:
        if isinstance(it, Property):
            vals[it.name.lower()] = it.value
    name = str(vals.get("name", "MS Sans Serif"))
    cs = V._num(vals.get("charset", 0))
    if cs == 1:                                 # DEFAULT_CHARSET: the one Windows gives the font (161 on Greek)
        cs = charset_for(name, encoding)
    items = [Property("Name", name), Property("Size", V.font_size(V._num(vals.get("size", 8.25)))),
             Property("Charset", int(cs)), Property("Weight", int(V._num(vals.get("weight", 400)))),
             Property("Underline", bool(V._num(vals.get("underline", 0)))),
             Property("Italic", bool(V._num(vals.get("italic", 0)))),
             Property("Strikethrough", bool(V._num(vals.get("strikethrough", 0))))]
    blk.items = items
    blk.raw_begin = blk.raw_end = None
    blk.name = "Font"


def upgrade_vb4_form(sf, encoding):
    """a form of VB4 (VERSION 4.00) as VB6 saves it (VB6 oracle t4): VERSION 5.00, no outer size of the form,
    PaletteMode = 1, its fonts, the Object lines of its .OCX, the controls of a .VBX (no library) as PictureBoxes,
    the attributes of VB6; returns the lines of its .log"""
    log_class, log_prop = [], []
    lines = list(sf.lines())
    sf.version = "VERSION 5.00"
    root = sf.root
    if root is None:
        return []
    for k in ("Height", "Left", "Top", "Width"):
        V.remove(root, k)
    for c in root.walk():
        for blk in [it for it in c.items if isinstance(it, PropertyBlock) and it.name.lower() == "font"]:
            _font_block(blk, encoding)
    if root.type_name == "Form" and root.prop("PaletteMode") is None:
        V.put(root, "PaletteMode", 1, comment="UseZOrder")
    for c in list(root.walk()):
        if c is root:
            continue
        if "." not in c.cls:                    # a control of a .VBX in a form of VB4-16
            line = next((i + 1 for i, s in enumerate(lines) if s is c.raw_begin), 0)
            log_class.append(LOG_CLASS.format(line=line, cls=c.cls, name=c.name))
            p = Control("VB.PictureBox", c.name)
            h, w = V._num(c.get("Height", 480)), V._num(c.get("Width", 1200))
            for k, v in (("Height", h), ("Left", V._num(c.get("Left", 0))), ("ScaleHeight", h - 60),
                         ("ScaleWidth", w - 60), ("Top", V._num(c.get("Top", 0))), ("Width", w)):
                V.put(p, k, v)
            if c.get("TabIndex") is not None:
                V.put(p, "TabIndex", int(V._num(c.get("TabIndex"))))
            else:
                V.put(p, "TabIndex", -1)
            par = c.parent
            p.parent = par
            for i, ch in enumerate(par.children):
                if ch is c:
                    par.children[i] = p
            par.order = [(k, p if it is c else it) for k, it in par.order]
            for ch in c.children:
                p.add_child(ch)
    used = [it for it in root.walk() if V.prop_def(it.type_name, "TabIndex") is not None and it is not root]
    have = {int(V._num(it.get("TabIndex"))) for it in used if it.get("TabIndex") is not None
            and V._num(it.get("TabIndex")) >= 0}
    nxt = (max(have) + 1) if have else 0
    for it in used:
        if it.prop("TabIndex") is not None and V._num(it.get("TabIndex")) < 0:
            it.prop("TabIndex").value = nxt
            nxt += 1
    libs = []
    for c in root.walk():
        lc = ocxlib.control_of(c.cls)
        if lc and lc[0] not in libs:
            libs.append(lc[0])
    have_obj = {(o.split("#")[0].split('"')[-1]).upper() for o in sf.objects}
    for lib in libs:
        if lib.guid.upper() not in have_obj:
            sf.objects.append(lib.frm_line)
    attrs = {n.lower(): (n, v, raw) for n, v, raw in sf.attributes}
    name = sf.attribute("VB_Name") or root.name
    order = (("VB_Name", f'"{name}"'), ("VB_GlobalNameSpace", "False"), ("VB_Creatable", "False"),
             ("VB_PredeclaredId", "True"), ("VB_Exposed", "False"))
    new = []
    for n, v in order:
        if n.lower() in attrs and n != "VB_Name":
            on, ov, raw = attrs.pop(n.lower())
            new.append((on, ov, raw))
        else:
            attrs.pop(n.lower(), None)
            new.append((n, v, f"Attribute {n} = {v}"))
    new += list(attrs.values())
    sf.attributes = new
    return log_class + log_prop


def is_old_form(sf):
    v = (sf.version or "").upper()
    m = re.search(r"VERSION\s+(\d+)", v)
    return bool(m) and int(m.group(1)) < 5 and "CLASS" not in v


def vb4_vbp(vbp, encoding, ask=None):
    """the .vbp of a VB4 project as VB6 reads it (VB6 oracle t4): a line that is not Key=Value joins the next one
    ("contains invalid key"), the 16-bit Standard OLE Types become stdole2, the .OCX of 16 bits those of 32;
    returns False when the user cancelled"""
    ask = ask or _ask_default
    ents = vbp.entries
    out = []
    i = 0
    while i < len(ents):
        k, v = ents[i]
        if v is None and k.strip():
            key = k.strip()
            j = i + 1
            while j < len(ents) and ents[j][1] is None and ents[j][0].strip():
                key += "\r\n" + ents[j][0].strip()
                j += 1
            if j < len(ents):
                key += "\r\n" + ents[j][0].strip()
            msg = f"The project file '{vbp.path}' contains invalid key '{key}'.--Continue Loading Project?"
            if not ask("invalidkey", message=msg):
                return False
            i = j + 1
            continue
        out.append([k, v])
        i += 1
    vbp.entries = out
    if vbp.get("Type") is not None:
        return True
    for e in vbp.entries:
        if e[1] is None:
            continue
        key = e[0].strip()
        if key == "Reference" and OLE16_GUID.lower() in e[1].lower():
            e[1] = STDOLE2_REF
        elif key == "Object":
            lib = ocxlib.lib_of_object_line(e[1])
            if lib is not None:
                e[1] = lib.vbp_line
    members = [e for e in vbp.entries if e[1] is not None and e[0].strip() in MEMBER_KEYS]
    rest = {e[0].strip().lower(): e for e in vbp.entries if e[1] is not None and e[0].strip() not in MEMBER_KEYS}
    lines = [["Type", "Exe"]] + members
    if "startup" not in rest:
        first = next((e for e in members if e[0].strip() == "Form"), None)
        if first is not None:
            stem = os.path.splitext(os.path.basename(first[1].strip().strip('"').replace("\\", "/")))[0]
            rest["startup"] = ["Startup", f'"{stem}"']
        else:
            rest["startup"] = ["Startup", '"Sub Main"']
    for k, v in VBP_DEFAULTS:
        rest.setdefault(k.lower(), [k, v])
    for key in VBP_ORDER:
        e = rest.get(key.lower())
        if e is None:
            continue
        if key.lower().startswith("version") and e[1].strip() in ('""', ""):
            continue                            # (an empty version text of VB4: VB6 leaves it out)
        lines.append([key, e[1]])
    vbp.entries = lines
    return True
