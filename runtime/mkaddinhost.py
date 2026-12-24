#!/usr/bin/env python3
"""mkaddinhost.py - the tables of lbaddinhost.c (Phase 63: add-ins compiled by VB6 in the Windows IDE): the VBIDE and
Office command bar interfaces an add-in DLL calls, as real COM objects of the helper. Writes lbaddinhost_tab.inc:

  - for each interface: its members (name, DISPID, kind, the types of the parameters) in the order of its vtable slots
    (the order of the dual interface in the type library: VB6-compiled add-ins call them early bound, by slot);
  - a thunk for each slot with the C signature of the slot: the arguments into VARIANTs, then ah_call() (the member,
    by name, to the IDE over the add-in protocol of runtime/addin.c / ide/lbstudio/addinhost.py);
  - the vtables (IUnknown and IDispatch of the helper, then the base interface's slots, then its own);
  - the event dispinterfaces (the add-in's WithEvents sinks are called through IDispatch::Invoke by DISPID);
  - the TypeNames of the IDE's objects -> the interface of the object and its event interface.

The VBIDE interfaces come from data/vb6/typelibs/VBIDE.json (the dual interfaces' members are in slot order there);
the Office 8.0 command bar interfaces (VBE.CommandBars) from the description below (names, DISPIDs, kinds and
parameter types only, read from the Office 8.0 Object Library that VB6 installs): types S String, L Long (and enums),
I Integer, B Boolean, D Double, F Single, V Variant, O:<interface> an object (O: Object), U IUnknown, A an array;
p ByRef / out, r the return value, o optional.

Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception."""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "..", "data", "vb6", "typelibs")
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "lbaddinhost_tab.inc")

OFFICE = """
I IAccessible {618736E0-3C3D-11CF-810C-00AA00389B71} IDispatch
M accParent -5000 get rpO:
M accChildCount -5001 get rpL
M accChild -5002 get V,rpO:
M accName -5003 get oV,rpS
M accValue -5004 get oV,rpS
M accDescription -5005 get oV,rpS
M accRole -5006 get oV,rpV
M accState -5007 get oV,rpV
M accHelp -5008 get oV,rpS
M accHelpTopic -5009 get pS,oV,rpL
M accKeyboardShortcut -5010 get oV,rpS
M accFocus -5011 get rpV
M accSelection -5012 get rpV
M accDefaultAction -5013 get oV,rpS
M accSelect -5014 func L,oV
M accLocation -5015 func pL,pL,pL,pL,oV
M accNavigate -5016 func L,oV,rpV
M accHitTest -5017 func L,L,rpV
M accDoDefaultAction -5018 func oV
M accName -5003 let oV,S
M accValue -5004 let oV,S
I _IMsoDispObj {000C0300-0000-0000-C000-000000000046} IDispatch
M Application 1610743808 get rpO:
M Creator 1610743809 get rpL
I _IMsoOleAccDispObj {000C0301-0000-0000-C000-000000000046} IAccessible
M Application 1610809344 get rpO:
M Creator 1610809345 get rpL
I CommandBars {000C0302-0000-0000-C000-000000000046} _IMsoDispObj
M ActionControl 1610809344 get rpO:CommandBarControl
M ActiveMenuBar 1610809345 get rpO:CommandBar
M Add 1610809346 func oV,oV,oV,oV,rpO:CommandBar
M Count 1610809347 get rpL
M DisplayTooltips 1610809348 get rpB
M DisplayTooltips 1610809348 let B
M DisplayKeysInTooltips 1610809350 get rpB
M DisplayKeysInTooltips 1610809350 let B
M FindControl 1610809352 func oV,oV,oV,oV,rpO:CommandBarControl
M Item 0 get V,rpO:CommandBar
M LargeButtons 1610809354 get rpB
M LargeButtons 1610809354 let B
M MenuAnimationStyle 1610809356 get rpL
M MenuAnimationStyle 1610809356 let L
M _NewEnum -4 get rpU
M Parent 1610809359 get rpO:
M ReleaseFocus 1610809360 func 
I CommandBar {000C0304-0000-0000-C000-000000000046} _IMsoOleAccDispObj
M BuiltIn 1610874880 get rpB
M Context 1610874881 get rpS
M Context 1610874881 let S
M Controls 1610874883 get rpO:CommandBarControls
M Delete 1610874884 func 
M Enabled 1610874885 get rpB
M Enabled 1610874885 let B
M FindControl 1610874887 func oV,oV,oV,oV,oV,rpO:CommandBarControl
M Height 1610874888 get rpL
M Height 1610874888 let L
M Index 1610874890 get rpL
M InstanceId 1610874891 get rpL
M Left 1610874892 get rpL
M Left 1610874892 let L
M Name 1610874894 get rpS
M Name 1610874894 let S
M NameLocal 1610874896 get rpS
M NameLocal 1610874896 let S
M Parent 1610874898 get rpO:
M Position 1610874899 get rpL
M Position 1610874899 let L
M RowIndex 1610874901 get rpL
M RowIndex 1610874901 let L
M Protection 1610874903 get rpL
M Protection 1610874903 let L
M Reset 1610874905 func 
M ShowPopup 1610874906 func oV,oV
M Top 1610874907 get rpL
M Top 1610874907 let L
M Type 1610874909 get rpL
M Visible 1610874910 get rpB
M Visible 1610874910 let B
M Width 1610874912 get rpL
M Width 1610874912 let L
I CommandBarControls {000C0306-0000-0000-C000-000000000046} _IMsoDispObj
M Add 1610809344 func oV,oV,oV,oV,oV,rpO:CommandBarControl
M Count 1610809345 get rpL
M Item 0 get V,rpO:CommandBarControl
M _NewEnum -4 get rpU
M Parent 1610809348 get rpO:CommandBar
I CommandBarControl {000C0308-0000-0000-C000-000000000046} _IMsoOleAccDispObj
M BeginGroup 1610874880 get rpB
M BeginGroup 1610874880 let B
M BuiltIn 1610874882 get rpB
M Caption 1610874883 get rpS
M Caption 1610874883 let S
M Control 1610874885 get rpO:
M Copy 1610874886 func oV,oV,rpO:CommandBarControl
M Delete 1610874887 func oV
M DescriptionText 1610874888 get rpS
M DescriptionText 1610874888 let S
M Enabled 1610874890 get rpB
M Enabled 1610874890 let B
M Execute 1610874892 func 
M Height 1610874893 get rpL
M Height 1610874893 let L
M HelpContextId 1610874895 get rpL
M HelpContextId 1610874895 let L
M HelpFile 1610874897 get rpS
M HelpFile 1610874897 let S
M Id 1610874899 get rpL
M Index 1610874900 get rpL
M InstanceId 1610874901 get rpL
M Move 1610874902 func oV,oV,rpO:CommandBarControl
M Left 1610874903 get rpL
M OLEUsage 1610874904 get rpL
M OLEUsage 1610874904 let L
M OnAction 1610874906 get rpS
M OnAction 1610874906 let S
M Parent 1610874908 get rpO:CommandBar
M Parameter 1610874909 get rpS
M Parameter 1610874909 let S
M Priority 1610874911 get rpL
M Priority 1610874911 let L
M Reset 1610874913 func 
M SetFocus 1610874914 func 
M Tag 1610874915 get rpS
M Tag 1610874915 let S
M TooltipText 1610874917 get rpS
M TooltipText 1610874917 let S
M Top 1610874919 get rpL
M Type 1610874920 get rpL
M Visible 1610874921 get rpB
M Visible 1610874921 let B
M Width 1610874923 get rpL
M Width 1610874923 let L
M Reserved1 1610874925 func 
M Reserved2 1610874926 func 
M Reserved3 1610874927 func 
M Reserved4 1610874928 func 
M Reserved5 1610874929 func 
M Reserved6 1610874930 func 
M Reserved7 1610874931 func 
M Reserved8 1610874932 func 
I CommandBarButton {000C030E-0000-0000-C000-000000000046} CommandBarControl
M BuiltInFace 1610940416 get rpB
M BuiltInFace 1610940416 let B
M CopyFace 1610940418 func 
M FaceId 1610940419 get rpL
M FaceId 1610940419 let L
M PasteFace 1610940421 func 
M ShortcutText 1610940422 get rpS
M ShortcutText 1610940422 let S
M State 1610940424 get rpL
M State 1610940424 let L
M Style 1610940426 get rpL
M Style 1610940426 let L
I CommandBarPopup {000C030A-0000-0000-C000-000000000046} CommandBarControl
M CommandBar 1610940416 get rpO:CommandBar
M Controls 1610940417 get rpO:CommandBarControls
M OLEMenuGroup 1610940418 get rpL
M OLEMenuGroup 1610940418 let L
I CommandBarComboBox {000C030C-0000-0000-C000-000000000046} CommandBarControl
M AddItem 1610940416 func S,oV
M Clear 1610940417 func 
M DropDownLines 1610940418 get rpL
M DropDownLines 1610940418 let L
M DropDownWidth 1610940420 get rpL
M DropDownWidth 1610940420 let L
M List 1610940422 get L,rpS
M List 1610940422 let L,S
M ListCount 1610940424 get rpL
M ListHeaderCount 1610940425 get rpL
M ListHeaderCount 1610940425 let L
M ListIndex 1610940427 get rpL
M ListIndex 1610940427 let L
M RemoveItem 1610940429 func L
M Style 1610940430 get rpL
M Style 1610940430 let L
M Text 1610940432 get rpS
M Text 1610940432 let S
"""

# the TypeName the IDE gives an object (vbide.py) -> its interface, and the dispinterface of its events
TYPEMAP = {
    "VBE": ("VBE", None), "Application": ("Application", None), "VBProjects": ("_VBProjects", None),
    "VBProject": ("_VBProject", None), "References": ("_References", None), "Reference": ("Reference", None),
    "VBComponents": ("_VBComponents", None), "VBComponent": ("_VBComponent", None),
    "CodeModule": ("_CodeModule", None), "CodePanes": ("_CodePanes", None), "CodePane": ("_CodePane", None),
    "Windows": ("_Windows", None), "Window": ("Window", None), "LinkedWindows": ("_LinkedWindows", None),
    "CommandBars": ("CommandBars", None), "CommandBar": ("CommandBar", None),
    "CommandBarControls": ("CommandBarControls", None), "CommandBarControl": ("CommandBarControl", None),
    "CommandBarButton": ("CommandBarButton", None), "CommandBarPopup": ("CommandBarPopup", None),
    "CommandBarComboBox": ("CommandBarComboBox", None),
    "Events": ("Events2", None), "Addins": ("_AddIns", None), "AddIn": ("AddIn", None),
    "Properties": ("_Properties", None), "Property": ("Property", None), "VBForm": ("VBForm", None),
    "VBControls": ("_VBControls", None), "ContainedVBControls": ("_ContainedVBControls", None),
    "SelectedVBControls": ("_SelectedControls", None), "VBControl": ("VBControl", None),
    "Members": ("_Members", None), "Member": ("Member", None), "VBNewProjects": ("VBNewProjects", None),
    "CommandBarEvents": ("_CommandBarControlEvents", "_dispCommandBarControlEvents"),
    "VBProjectsEvents": ("_VBProjectsEvents", "_dispVBProjectsEvents"),
    "VBComponentsEvents": ("_VBComponentsEvents", "_dispVBComponentsEvents"),
    "ReferencesEvents": ("_ReferencesEvents", "_dispReferencesEvents"),
    "VBControlsEvents": ("_ContainedVBControlsEvents", "_dispContainedVBControlsEvents"),
    "SelectedVBControlsEvents": ("_SelectedVBControlsEvents", "_dispSelectedVBControlsEvents"),
    "FileControlEvents": ("_VBFileControlEvents", "_dispVBFileControlEvents"),
    "VBBuildEvents": ("_VBBuildEvents", "_dispVBBuildEvents"),
    # VB4's add-in objects (VBIDE.Application and its menus, Phase 63b: a VB4-style add-in's ConnectAddIn)
    "SubMenu": ("SubMenu", None), "MenuItems": ("MenuItems", None), "MenuLine": ("_MenuLine", "MenuLineEvents"),
    "ProjectTemplate": ("_ProjectTemplate", "ProjectTemplateEvents"), "FileControl": ("_FileControl", "_FileControlEvents"),
    "Components": ("_Components", None), "Component": ("_Component", None),
    "SelectedComponents": ("SelectedComponents", None),
    # VB4's form templates (Phase 63c)
    "FormTemplate": ("FormTemplate", None), "ControlTemplates": ("ControlTemplates", None),
    "ControlTemplate": ("ControlTemplate", None), "SelectedControlTemplates": ("SelectedControlTemplates", None),
}
CTYPE = {"S": "BSTR", "L": "LONG", "I": "SHORT", "B": "VARIANT_BOOL", "D": "DOUBLE", "F": "FLOAT", "V": "VARIANT",
         "O": "IDispatch *", "U": "IUnknown *", "A": "SAFEARRAY *"}
VTOF = {"S": "VT_BSTR", "L": "VT_I4", "I": "VT_I2", "B": "VT_BOOL", "D": "VT_R8", "F": "VT_R4", "V": "VT_VARIANT",
        "O": "VT_DISPATCH", "U": "VT_UNKNOWN", "A": "VT_ARRAY|VT_VARIANT"}

ifaces = {}     # name -> {"name", "iid", "base", "members": [(name, memid, inv, types)], "dual"}
order = []


def add(name, iid, base, members, dual=True):
    ifaces[name] = {"name": name, "iid": iid, "base": base, "members": members, "dual": dual}
    order.append(name)


# ---------------------------------------------------------------- Office (the description above)
cur = None
for line in OFFICE.strip().splitlines():
    f = line.split(" ")
    if f[0] == "I":
        cur = []
        add(f[1], f[2], None if f[3] == "IDispatch" else f[3], cur)
    elif f[0] == "M":
        cur.append((f[1], int(f[2]), f[3], f[4] if len(f) > 4 else ""))

# ---------------------------------------------------------------- VBIDE (data/vb6/typelibs/VBIDE.json)
doc = json.load(open(os.path.join(DATA, "VBIDE.json"), encoding="utf-8"))
T = {t["name"]: t for t in doc["types"]}
ENUMS = {n for n, t in T.items() if t["kind"] == "enum"}
MSO = {"{000C0302-0000-0000-C000-000000000046}": "CommandBars"}


def default_iface(name):
    t = T.get(name)
    if t is None:
        return name
    if t["kind"] == "coclass":
        imp = [i for i in t.get("implements", []) if not i.get("source")]
        imp = [i for i in imp if i.get("default")] or imp
        return imp[0]["name"].split(".")[-1] if imp else name
    return name


def vbtype(p):
    t, byref, fl = p["type"], p.get("byref"), p.get("flags", [])
    if t.startswith("mso97.dll:"):
        t = MSO.get(t.split(":", 1)[1], "Object")
    if t == "String":
        c = "S"
    elif t == "Long" or t in ENUMS:
        c = "L"
    elif t == "Integer":
        c = "I"
    elif t == "Boolean":
        c = "B"
    elif t == "Double":
        c = "D"
    elif t == "Single":
        c = "F"
    elif t == "Variant":
        c = "V"
    elif t == "Object":
        c = "O:"
    elif t in ("IUnknown", "Unknown"):
        c = "U"
    elif t.endswith("()"):
        c = "A"
    else:
        c = "O:" + default_iface(t)
    if c[0] in "OU":
        p_ = "out" in fl                        # (an object's pointer is ByRef in the JSON; out: its address)
    else:
        p_ = bool(byref)
    s = ("p" if p_ else "") + c
    if "retval" in fl:
        s = "r" + s
    elif "optional" in fl:
        s = "o" + s
    return s


for t in doc["types"]:
    if t["kind"] not in ("dispatch", "interface"):
        continue
    base = None
    for i in t.get("implements", []):
        b = i["name"].split(".")[-1]
        if b not in ("IDispatch", "IUnknown"):
            base = b
    mem = [(m["name"], m["memid"], m.get("invoke", "func"), ",".join(vbtype(p) for p in m.get("params", [])))
           for m in t.get("members", []) if m.get("kind") == "func"]
    add(t["name"], t["guid"], base, mem, dual="dual" in t.get("flags", []) or t["kind"] == "interface")

for n, (i, e) in TYPEMAP.items():
    assert i in ifaces, i
    assert e is None or e in ifaces, e


# ---------------------------------------------------------------- C
def cid(s):
    return s.replace("_", "U_") if s.startswith("_") else s


def guid_c(g):
    g = g.strip("{}")
    a, b, c, d, e = g.split("-")
    by = d + e
    return "{0x%s,0x%s,0x%s,{%s}}" % (a, b, c, ",".join("0x" + by[k:k + 2] for k in range(0, 16, 2)))


def ctype(tok):
    tok = tok.lstrip("ro")
    p = tok.startswith("p")
    if p:
        tok = tok[1:]
    base = CTYPE[tok[0]]
    return base + (" *" if p else "")


def slots(name):
    """the vtable slots after IDispatch: [(iface, index)]"""
    i = ifaces[name]
    out = slots(i["base"]) if i["base"] else []
    return out + [(name, k) for k in range(len(i["members"]))]


lines = ["/* lbaddinhost_tab.inc - made by mkaddinhost.py from data/vb6/typelibs/VBIDE.json and its Office description:",
         "   do not edit */", ""]
# members
for n in order:
    i = ifaces[n]
    if not i["members"]:
        lines.append(f"static const AMember M_{cid(n)}[1] = {{{{0, 0, 0, 0}}}};")
        continue
    lines.append(f"static const AMember M_{cid(n)}[{len(i['members'])}] = {{")
    for (mn, memid, inv, ty) in i["members"]:
        lines.append(f'    {{"{mn}", {memid}L, \'{inv[0]}\', "{ty}"}},')
    lines.append("};")
lines.append("")
# thunks
for n in order:
    i = ifaces[n]
    if not i["dual"]:
        continue
    for k, (mn, memid, inv, ty) in enumerate(i["members"]):
        toks = [x for x in ty.split(",") if x]
        args, sets, ret = ["void *t"], [], "0"
        na = 0
        for j, tok in enumerate(toks):
            ct = ctype(tok)
            if tok.startswith("r"):
                args.append(f"{ct} r")
                ret = "r"
                continue
            args.append(f"{ct} a{j}")
            core = tok.lstrip("o")
            if core.startswith("p"):
                vt = VTOF[core[1]]
                sets.append(f"    ah_ref(&v[{na}], VT_BYREF|{vt}, (void *)a{j});")
            elif core[0] == "V":
                sets.append(f"    v[{na}] = a{j};")
            else:
                fld = {"S": "bstrVal", "L": "lVal", "I": "iVal", "B": "boolVal", "D": "dblVal", "F": "fltVal",
                       "O": "pdispVal", "U": "punkVal", "A": "parray"}[core[0]]
                sets.append(f"    V_VT(&v[{na}]) = {VTOF[core[0]]}; v[{na}].{fld} = a{j};")
            na += 1
        lines.append(f"static HRESULT STDMETHODCALLTYPE T_{cid(n)}_{k}({', '.join(args)})")
        lines.append("{")
        lines.append(f"    VARIANT v[{max(na, 1)}];")
        lines += sets
        lines.append(f"    return ah_call(t, &M_{cid(n)}[{k}], v, {na}, {ret});")
        lines.append("}")
lines.append("")
# vtables and interfaces (bases first)
done = set()


def emit(n):
    if n in done:
        return
    i = ifaces[n]
    if i["base"]:
        emit(i["base"])
    done.add(n)
    if i["dual"]:
        sl = slots(n)
        lines.append(f"static void *const V_{cid(n)}[{7 + len(sl)}] = {{")
        lines.append("    (void *)ao_QueryInterface, (void *)ao_AddRef, (void *)ao_Release, (void *)ao_GetTypeInfoCount,")
        lines.append("    (void *)ao_GetTypeInfo, (void *)ao_GetIDsOfNames, (void *)ao_Invoke,")
        for (bn, k) in sl:
            lines.append(f"    (void *)T_{cid(bn)}_{k},")
        lines.append("};")
    base = f"&I_{cid(i['base'])}" if i["base"] else "0"
    vt = f"V_{cid(n)}" if i["dual"] else "0"
    lines.append(f'static const AIface I_{cid(n)} = {{"{n}", {guid_c(i["iid"])}, {base}, M_{cid(n)}, '
                 f'{len(i["members"])}, {vt}}};')


for n in order:
    emit(n)
lines.append("")
lines.append("static const ATypeMap TYPEMAP[] = {")
for tn, (i, e) in TYPEMAP.items():
    lines.append(f'    {{"{tn}", &I_{cid(i)}, {"&I_" + cid(e) if e else "0"}}},')
lines.append("    {0, 0, 0}")
lines.append("};")
lines.append("static const AIface *const ALL_IFACES[] = {")
for n in order:
    lines.append(f"    &I_{cid(n)},")
lines.append("    0")
lines.append("};")
open(OUT, "w", newline="\n").write("\n".join(lines) + "\n")
print(f"{OUT}: {len(order)} interfaces, {sum(len(ifaces[n]['members']) for n in order)} members")
