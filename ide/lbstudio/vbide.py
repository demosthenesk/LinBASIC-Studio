"""The object model of the IDE for the add-ins of the user (phase 12.5): VBIDE (Microsoft Visual Basic 6.0
Extensibility) and the command bars of Office, as an add-in sees them - VBE, its projects, components, code modules,
code panes, windows, command bars and the events of the command bars. Our own code, written from the members of
VBIDE (data/vb6/typelibs/VBIDE.json) and from what VB6 does with them; an add-in reaches these objects through its host
(runtime/addin.c, addinhost.py): a member "Get" of an object is get_<member>, a method call_<member>, "Let" / "Set"
let_<member> (names in lower case, as the compiler gives them)."""
import os
import re

from PyQt6.QtGui import QAction, QIcon, QPixmap
from PyQt6.QtWidgets import QApplication, QMenu, QToolBar


class AddInError(Exception):
    """a run-time error for the add-in: its number and description (Err of the add-in)"""

    def __init__(self, number, description):
        super().__init__(f"{description} ({number})")
        self.number = number
        self.description = description


def not_found():
    return AddInError(9, "Subscript out of range")


class Nothing:
    """Nothing (an object variable not set)"""


NOTHING = Nothing()

E_INVALIDARG = -2147024809                      # VB6's "Invalid procedure call or argument" of VBIDE (oracle evlog)


class Out:
    """a value and the new values of ByRef arguments (Find: StartLine ...; ProcOfLine: ProcKind): {index: value}"""

    def __init__(self, value, back):
        self.value = value
        self.back = back


def ide_changed(vbe):
    """after a member of the add-in changed the IDE: the events of the change for the add-ins (addinhost.sync_all)"""
    from .addinhost import sync_all
    sync_all(vbe.main)

# vbext_ComponentType
CT = {"Module": 1, "Class": 2, "Form": 5, "UserControl": 8, "PropertyPage": 7, "Designer": 11}
CT_KIND = {1: "Module", 2: "Class", 5: "Form", 8: "UserControl", 7: "PropertyPage"}
# vbext_ProjectType
PT = {"Exe": 0, "OleExe": 1, "OleDll": 2, "Control": 3}
# vbext_ProcKind
PK_PROC, PK_LET, PK_SET, PK_GET = 0, 1, 2, 3
# vbext_FileType
FT = {"Form": 0, "Module": 1, "Class": 2, "UserControl": 7, "PropertyPage": 8, "UserDocument": 9, "Designer": 12}
FT_PROJECT, FT_GROUP = 3, 11
# the references every project has, not written in the .vbp (VB6: References(1..3), BuiltIn True)
BUILTIN_REFS = ["{000204EF-0000-0000-C000-000000000046}", "{EA544A21-C82D-11D1-A3E4-00A0C90AEA82}",
                "{FCFB3D2E-A0FA-1068-A738-08002B3371B5}"]


def file_type(m):
    return FT.get(m.kind, 0)


_TYPELIBS = None


def typelibs():
    """the type libraries LinBASIC Studio knows (data/vb6/typelibs/index.json)"""
    global _TYPELIBS
    if _TYPELIBS is None:
        import json
        from . import paths
        try:
            with open(os.path.join(paths.VB6_DATA, "typelibs", "index.json"), encoding="utf-8") as f:
                _TYPELIBS = json.load(f)
        except (OSError, ValueError):
            _TYPELIBS = []
    return _TYPELIBS


def typelib_by_guid(guid):
    g = str(guid).strip().lower()
    return next((t for t in typelibs() if t["guid"].lower() == g), None)


def reference_line(lib):
    """the Reference= line of the .vbp for a library, as VB6 writes it"""
    return f"*\\G{lib['guid']}#{lib['version']}#0#{lib['file']}#{lib.get('library') or lib['short']}"

_HEAD = re.compile(r"^\s*(?:(?:Public|Private|Friend|Static)\s+)*(Sub|Function|Property\s+(Get|Let|Set))\s+"
                   r"([A-Za-z_][A-Za-z0-9_]*)", re.IGNORECASE)
_END = re.compile(r"^\s*End\s+(Sub|Function|Property)\b", re.IGNORECASE)
_BLANK = re.compile(r"^\s*(?:'.*|Rem(?:\s.*)?)?$", re.IGNORECASE)


def _first_proc(lines):
    return next((i for i, ln in enumerate(lines) if _HEAD.match(ln)), len(lines))


def declaration_lines(lines):
    """CountOfDeclarationLines: the lines before the first procedure, without the comments and empty lines just
    before it (they belong to the procedure)"""
    i = _first_proc(lines)
    while i > 0 and _BLANK.match(lines[i - 1]):
        i -= 1
    return i


def procedures(lines):
    """[(name, vbext_ProcKind, start line, body line, end line)], lines from 1: a procedure begins after the one
    before it (its comments), as ProcStartLine of VB6"""
    out = []
    prev_end = declaration_lines(lines)
    i = 0
    while i < len(lines):
        m = _HEAD.match(lines[i])
        if not m:
            i += 1
            continue
        kind = {None: PK_PROC, "get": PK_GET, "let": PK_LET, "set": PK_SET}[(m.group(2) or "").lower() or None]
        j = i
        while j < len(lines) and not _END.match(lines[j]):
            j += 1
        out.append((m.group(3), kind, prev_end + 1, i + 1, min(j, len(lines) - 1) + 1))
        prev_end = j + 1
        i = j + 1
    return out


class VBObject:
    """an object of the IDE for the add-ins"""
    TYPENAME = "Object"

    def __init__(self, vbe):
        self.vbe = vbe

    def typename(self):
        return self.TYPENAME

    def get_vbe(self):
        return self.vbe


class Collection(VBObject):
    """a collection of VBIDE: Count, Item (by number from 1 or by name), the default member"""

    def items(self):
        return []

    def name_of(self, it):
        return getattr(it, "name_", None)

    def get_count(self):
        return len(self.items())

    def call_item(self, index):
        its = self.items()
        if isinstance(index, (int, float)) and not isinstance(index, bool):
            i = int(index)
            if 1 <= i <= len(its):
                return its[i - 1]
            raise not_found()
        key = str(index).lower()
        for it in its:
            n = self.name_of(it)
            if n is not None and n.lower() == key:
                return it
        raise not_found()

    get_item = call_item

    def get_parent(self):
        return self.vbe


# ---------------------------------------------------------------- VBE
class VBE(VBObject):
    TYPENAME = "VBE"

    def __init__(self, main, host=None):
        super().__init__(self)
        self.main = main
        self.host = host                        # the add-in that has this VBE (addinhost.AddInHost)
        self._wrap = {}                         # an object of the IDE -> its object for the add-ins (identity)
        self._events = Events(self)

    def form_designer(self, m):
        """the designer of a form / user control (opened as VB6 has it open for a new form)"""
        main = self.main
        sw = getattr(main, "design_windows", {}).get(m)
        if sw is None:
            main.open_designer(m)
            sw = getattr(main, "design_windows", {}).get(m)
        d = sw.widget() if sw is not None else None
        return d if d is not None and hasattr(d, "place_new") else None

    def wrap(self, cls, key, *args):
        """one object for the add-ins for each thing of the IDE (VBInstance.ActiveVBProject Is ...)"""
        k = (cls, id(key)) + tuple(a for a in args if isinstance(a, (str, int)))   # (Events: one object each)
        o = self._wrap.get(k)
        if o is None or getattr(o, "_key", None) is not key:
            o = cls(self, key, *args)
            o._key = key
            self._wrap[k] = o
        return o

    def projects(self):
        if self.host is not None and getattr(self.host, "hide_projects", False):
            return []
        m = self.main
        g = getattr(m, "group", None)
        if g is not None:
            return list(g.projects)
        return [m.project] if getattr(m, "project", None) is not None else []

    def get_fullname(self):
        import sys
        return os.path.abspath(sys.argv[0]) if sys.argv and sys.argv[0] else "lbstudio"

    def get_version(self):
        return "6.00"

    def get_templatepath(self):
        """the templates of the IDE (Tools > Options > Environment; VB6: VB98\\Template) - Phase 63, Template Manager"""
        from .templmgr import templates_dir
        return os.path.join(templates_dir(self.main), "")

    def get_name(self):
        return "Microsoft Visual Basic"

    def get_activevbproject(self):
        p = getattr(self.main, "project", None)
        return self.wrap(VBProject, p) if p is not None and self.projects() else NOTHING

    def let_activevbproject(self, proj):
        """(VB6: no ItemActivated for it, oracle evlog)"""
        if isinstance(proj, VBProject) and proj.p in self.projects():
            from .addinhost import quiet_active, hold, sync_all
            quiet_active(self.main)
            with hold(self.main):
                self.main.set_active(proj.p)
                sel = getattr(self.main, "select_project_in_tree", None)
                if sel is not None:             # (the project, not a component of it: no ItemSelected)
                    sel(proj.p)
            sync_all(self.main)

    def get_vbprojects(self):
        return self.wrap(VBProjects, self.main)

    def get_commandbars(self, *args):
        cb = self.wrap(CommandBars, self.main)
        return cb.call_item(args[0]) if args else cb

    def get_events(self):
        return self._events

    def get_windows(self, *args):
        w = self.wrap(Windows, self.main)
        return w.call_item(args[0]) if args else w

    def get_mainwindow(self):
        return self.wrap(Window, self.main, "main")

    def get_activewindow(self):
        sw = self.main.mdi.activeSubWindow() if hasattr(self.main, "mdi") else None
        return self.wrap(Window, sw) if sw is not None else NOTHING

    def get_codepanes(self, *args):
        c = self.wrap(CodePanes, self.main)
        return c.call_item(args[0]) if args else c

    def get_activecodepane(self):
        cw = self._active_code()
        return self.wrap(CodePane, cw.module) if cw is not None else NOTHING

    def _active_code(self):
        from .codewin import CodeWindow
        sw = self.main.mdi.activeSubWindow() if hasattr(self.main, "mdi") else None
        w = sw.widget() if sw is not None else None
        return w if isinstance(w, CodeWindow) else None

    def get_selectedvbcomponent(self):
        m = getattr(self.main, "selected_module", lambda: None)()
        if m is None:
            cw = self._active_code()
            m = cw.module if cw is not None else None
        return self.wrap(VBComponent, m) if m is not None else NOTHING

    def get_addins(self, *args):
        a = self.wrap(AddIns, self.main)
        return a.call_item(args[0]) if args else a

    def get_lastusedpath(self):
        return self.main.S["last_dir"] or ""

    def let_lastusedpath(self, v):
        self.main.S["last_dir"] = str(v)

    def get_displaymodel(self):
        return 0                                # vbext_dm_SDI? VB6 gives 1 for MDI
    get_readonlymode = lambda self: 0           # noqa: E731

    def call_quit(self):
        self.main.close()


# ---------------------------------------------------------------- projects and components
class VBProjects(Collection):
    TYPENAME = "VBProjects"

    def __init__(self, vbe, main):
        super().__init__(vbe)
        self.main = main

    def items(self):
        return [self.vbe.wrap(VBProject, p) for p in self.vbe.projects()]

    def name_of(self, it):
        return it.p.name

    def get_startproject(self):
        g = getattr(self.main, "group", None)
        p = g.startup if g is not None else getattr(self.main, "project", None)
        return self.vbe.wrap(VBProject, p) if p is not None else NOTHING

    def call_add(self, ptype, exclusive=False):
        """Add(vbext_pt_StandardExe ...): a new project in the group, the active one (VB6: its components
        ItemAdded, then the project's ItemAdded - no ItemActivated)"""
        kind = {0: "Exe", 1: "OleExe", 2: "OleDll", 3: "Control"}.get(int(ptype))
        if kind is None:
            raise AddInError(E_INVALIDARG, "Invalid procedure call or argument")
        main = self.main
        from .addinhost import quiet_active, hold
        with hold(main):
            if not getattr(main, "project", None):
                main.new_project(kind)
            else:
                main.add_project(kind)
        p = main.project
        quiet_active(main)
        ide_changed(self.vbe)
        return self.vbe.wrap(VBProject, p)

    def call_remove(self, proj):
        """Remove: VB6 writes its files that were never saved first (in the current folder, with the events of
        the files: oracle evlog), then the project goes without a question"""
        if not isinstance(proj, VBProject) or proj.p not in self.vbe.projects():
            raise AddInError(E_INVALIDARG, "Invalid procedure call or argument")
        p = proj.p
        main = self.main
        if p.untitled:
            base = os.getcwd()
            p.save(os.path.join(base, p.name + ".vbp"))
        else:
            for m in p.modules:
                if getattr(m, "never_saved", False) or not os.path.exists(m.path):
                    m.save()
        from .addinhost import hold
        with hold(main):
            main.remove_project(p, ask=False)
            sel = getattr(main, "select_project_in_tree", None)
            if sel is not None and main.project is not None:
                sel(main.project)               # (the active project, not a component of it)
        ide_changed(self)


class VBProject(VBObject):
    TYPENAME = "VBProject"

    def __init__(self, vbe, p):
        super().__init__(vbe)
        self.p = p

    def get_name(self):
        return self.p.name

    def let_name(self, v):
        import re
        v = str(v)
        if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]{0,39}", v):
            raise AddInError(380, "Invalid property value")
        self.p.vbp.set("Name", v, quote=True)
        self.p.dirty = True
        self.vbe.main.fill_tree()
        self.vbe.main.update_title()

    def get_description(self):
        return (self.p.vbp.get("Description") or "").strip('"')

    def let_description(self, v):
        self.p.vbp.set("Description", str(v), quote=True)
        self.p.dirty = True

    def get_filename(self):
        return self.p.path or ""

    def get_buildfilename(self):
        return (self.p.vbp.get("ExeName32") or "").strip('"') if self.p.vbp else ""

    def get_type(self):
        return PT.get(self.p.ptype, 0)

    def get_saved(self):
        return not self.p.any_dirty()

    def get_isdirty(self):
        return self.p.any_dirty()

    def get_vbcomponents(self, *args):
        c = self.vbe.wrap(VBComponents, self.p)
        return c.call_item(args[0]) if args else c

    def get_collection(self):
        return self.vbe.get_vbprojects()

    def get_mode(self):
        st = getattr(getattr(self.vbe.main, "runner", None), "state", "design")
        return {"design": 2, "running": 0, "break": 1}.get(st, 2)   # vbext_vm_Run 0, vbext_vm_Break 1, vbext_vm_Design 2

    def get_references(self):
        return self.vbe.wrap(References, self.p)

    def call_readproperty(self, section, key):
        """ReadProperty(Section, Key): an add-in's value kept in the .vbp ([Section] Key=...); "" when it is not there
        (Phase 63: the Visual Modeler add-in reads RVB_UniqueId of every project without trapping an error)"""
        v = self.p.vbp.section_get(str(section), str(key)) if self.p.vbp is not None else None
        return "" if v is None else v

    def call_writeproperty(self, section, key, value):
        if self.p.vbp is None:
            raise AddInError(5, "Invalid procedure call or argument")
        self.p.vbp.section_set(str(section), str(key), str(value))
        self.p.dirty = True


class References(Collection):
    TYPENAME = "References"

    def __init__(self, vbe, p):
        super().__init__(vbe)
        self.p = p

    def items(self):
        out = [self.vbe.wrap(Reference, b, "BuiltIn") for b in BUILTIN_REFS]
        for k, v in self.p.vbp.entries:
            if v is not None and k.strip() == "Reference":
                out.append(self.vbe.wrap(Reference, v, k.strip()))
        return out

    def name_of(self, it):
        return it.get_name()

    def get_parent(self):
        return self.vbe.wrap(VBProject, self.p)

    def _add(self, lib):
        line = reference_line(lib)
        have = [x for x in self.items() if x.get_guid().lower() == lib["guid"].lower()]
        if have:
            raise AddInError(32813, "Name conflicts with existing module, project, or object library")
        self.p.add_references([line])
        self.p.dirty = True
        ide_changed(self.vbe)
        return next(x for x in self.items() if x.get_guid().lower() == lib["guid"].lower())

    def call_addfromguid(self, guid, major, minor):
        lib = typelib_by_guid(str(guid))
        if lib is None:
            raise AddInError(-2147319779, "Library not registered.")
        return self._add(lib)

    def call_addfromfile(self, path):
        name = os.path.basename(str(path).replace("\\", "/")).lower()
        lib = next((t for t in typelibs() if t["file"].lower() == name), None)
        if lib is None:
            raise AddInError(48, "Error in loading DLL")
        return self._add(lib)

    def call_remove(self, ref):
        if not isinstance(ref, Reference) or ref.kind != "Reference" or ref.line not in [
                v for k, v in self.p.vbp.entries if v is not None and k.strip() == "Reference"]:
            raise AddInError(E_INVALIDARG, "Invalid procedure call or argument")
        self.p.vbp.entries = [[k, v] for k, v in self.p.vbp.entries if not (k.strip() == "Reference" and v == ref.line)]
        self.p.dirty = True
        ide_changed(self.vbe)


class Reference(VBObject):
    TYPENAME = "Reference"

    def __init__(self, vbe, line, kind):
        super().__init__(vbe)
        self.line, self.kind = line, kind       # kind: Reference (a line of the .vbp) / BuiltIn (a GUID)

    def _parts(self):
        return self.line.split("#") if self.kind != "BuiltIn" else [self.line]

    def _lib(self):
        return typelib_by_guid(self.get_guid())

    def get_guid(self):
        g = self._parts()[0]
        return g[g.find("{"):] if "{" in g else g

    def get_fullpath(self):
        ps = self._parts()
        if len(ps) > 3:
            return ps[3]
        lib = self._lib()
        return lib["file"] if lib else ""

    def get_description(self):
        ps = self._parts()
        if len(ps) > 4:
            return ps[4]
        lib = self._lib()
        return lib.get("library", "") if lib else ""

    def get_name(self):
        """the name of the library (stdole, not stdole2), as VB6 gives it"""
        lib = self._lib()
        if lib:
            return lib["short"]
        return os.path.splitext(os.path.basename(self.get_fullpath().replace("\\", "/")))[0]

    def _version(self):
        ps = self._parts()
        if len(ps) > 1:
            return ps[1]
        lib = self._lib()
        return lib["version"] if lib else "0.0"

    def get_major(self):
        try:
            return int(self._version().split(".")[0])
        except (IndexError, ValueError):
            return 0

    def get_minor(self):
        try:
            return int(self._version().split(".")[1])
        except (IndexError, ValueError):
            return 0

    def get_isbroken(self):
        return False

    def get_builtin(self):
        return self.kind == "BuiltIn"

    def get_collection(self):
        return NOTHING

    def get_type(self):
        """vbext_rk_TypeLib 0, vbext_rk_Project 1 (a project of the group: *\\A)"""
        return 1 if self.line.startswith("*\\A") else 0


class VBComponents(Collection):
    TYPENAME = "VBComponents"

    def __init__(self, vbe, p):
        super().__init__(vbe)
        self.p = p

    def items(self):
        return [self.vbe.wrap(VBComponent, m) for m in self.p.modules]

    def name_of(self, it):
        return it.m.name

    def get_parent(self):
        return self.vbe.wrap(VBProject, self.p)

    def get_vbe(self):
        return self.vbe

    def call_add(self, comptype):
        """Add(vbext_ct_StdModule ...): a new module of the project"""
        kind = CT_KIND.get(int(comptype))
        if kind is None:
            raise AddInError(E_INVALIDARG, "Invalid procedure call or argument")
        main = self.vbe.main
        from .addinhost import hold
        with hold(main):                        # (the events after: the new one is the selected one too)
            m = self.p.add_module(kind)
            main.fill_tree()
            sel = getattr(main, "select_in_tree", None)
            if sel is not None:
                sel(m)
            main.update_title()
        return self.vbe.wrap(VBComponent, m)

    def call_remove(self, comp):
        """Remove: a component never saved is written to its file first (VB6, oracle evlog: DoGetNewFileName ...
        AfterWriteFile, then ItemRemoved, ItemSelected, AfterRemoveFile)"""
        if not isinstance(comp, VBComponent) or comp.m not in self.p.modules:
            raise AddInError(E_INVALIDARG, "Invalid procedure call or argument")
        m = comp.m
        main = self.vbe.main
        sync = getattr(main, "_sync_editors", None)
        if sync is not None:
            sync()
        if getattr(m, "never_saved", False) or not os.path.exists(m.path):
            if self.p.untitled:
                m.save(os.path.join(os.getcwd(), os.path.basename(m.rel)))
            else:
                m.save()
        nxt = _tree_next_module(main, m)
        from .addinhost import file_event, hold
        with hold(main):                        # (ItemRemoved, then the next one in the Project Explorer selected)
            for d in (getattr(main, "code_windows", {}), getattr(main, "design_windows", {})):
                sw = d.get(m)
                if sw is not None:
                    sw.close()
            self.p.remove_module(m)
            main.fill_tree()
            if nxt is not None and hasattr(main, "select_in_tree"):
                main.select_in_tree(nxt)
            elif hasattr(main, "select_project_in_tree"):
                main.select_project_in_tree(self.p)
        ide_changed(self.vbe)
        file_event(main, "AfterRemoveFile", self.p, file_type(m), m.path)

    def call_addfile(self, path, related=False):
        """AddFile (VB6 has no Import): the component comes under the name of a new one (Module1), its own name
        after its code is used (VB6: ItemAdded Module1, AfterAddFile, then ItemRenamed - oracle evlog)"""
        from .vbmodel import KIND_OF_EXT
        path = str(path)
        if not os.path.isfile(path):
            raise AddInError(53, "File not found")
        kind = KIND_OF_EXT.get(os.path.splitext(path)[1].lower())
        main = self.vbe.main
        before = list(self.p.modules)
        temp = self.p.unique_name(kind) if kind in ("Form", "Module", "Class", "UserControl", "PropertyPage") else None
        from .addinhost import sync_all, file_event, hold
        with hold(main):
            if main.project is not self.p:
                main.set_active(self.p)
            main.add_file_path(path, events=False)
            new = [m for m in self.p.modules if m not in before]
            if not new:
                raise AddInError(53, "File not found")
            c = self.vbe.wrap(VBComponent, new[0])
            if temp and temp.lower() != new[0].name.lower():
                c.pending = temp
        sync_all(main)
        file_event(main, "AfterAddFile", self.p, file_type(new[0]), path)
        return c


def _tree_next_module(main, m):
    """the component after m in the Project Explorer (None: none after it)"""
    from PyQt6.QtCore import Qt
    tree = getattr(main, "tree", None)
    if tree is None:
        return None
    order = []

    def walk(x):
        for i in range(x.childCount()):
            c = x.child(i)
            order.append(c.data(0, Qt.ItemDataRole.UserRole))
            walk(c)
    walk(tree.invisibleRootItem())
    if m not in order:
        return None
    for x in order[order.index(m) + 1:]:
        if x is not None and x is not m and hasattr(x, "kind"):
            return x
    return None


class VBComponent(VBObject):
    TYPENAME = "VBComponent"

    def __init__(self, vbe, m):
        super().__init__(vbe)
        self.m = m
        self.pending = None                     # AddFile: the name it shows until its code is used

    def get_name(self):
        return self.pending or self.m.name

    def let_name(self, v):
        self.settle()
        err = self.vbe.main.rename_module(self.m, str(v))
        if err:
            raise AddInError(380 if err == "Invalid property value" else 32813, err)
        self.vbe.main.fill_tree()

    def settle(self):
        """(AddFile) the component takes its own name: ItemRenamed"""
        if self.pending:
            old, self.pending = self.pending, None
            from .addinhost import fire_all
            fire_all(self.vbe.main, "VBComponentsEvents", "ItemRenamed", self.m.project, ("c", self.m), old)

    def get_type(self):
        k = self.m.kind
        if k == "Form" and getattr(self.m, "display_kind", "") == "MDIForm":
            return 5
        return CT.get(k, 11)

    def get_codemodule(self):
        self.settle()
        return self.vbe.wrap(CodeModule, self.m)

    def get_properties(self, *args):
        root = self.m.sf.root if self.m.sf is not None else None
        if root is None or not self.m.has_designer:
            c = self.vbe.wrap(Properties, self.m, None)
        else:
            c = self.vbe.wrap(Properties, root, self.m)
        return c.call_item(args[0]) if args else c

    def get_designer(self):
        if not self.m.has_designer or self.m.kind == "Designer":
            return NOTHING
        d = self.vbe.form_designer(self.m)
        return self.vbe.wrap(VBForm, d.root, self.m) if d is not None else NOTHING

    def get_collection(self):
        return self.vbe.wrap(VBComponents, self.m.project)

    def get_isdirty(self):
        return bool(self.m.dirty)

    def get_saved(self):
        return not self.m.dirty

    def get_filenames(self, index=1):
        return self.m.path if self.m.project.path or os.path.exists(self.m.path) else ""

    def call_activate(self):
        main = self.vbe.main
        if self.m.has_designer:
            main.open_designer(self.m)
        else:
            main.open_code(self.m)

    def call_savefile(self, path=None):
        self.m.save(str(path) if path else None)

    def call_export(self, path):
        self.m.sync()
        self.m.write_form(str(path), permanent=False)

    def _attrs(self):
        """the Attribute lines of the component's header [(name, value, line)], None without a header"""
        sf = getattr(self.m, "sf", None)
        return sf.attributes if sf is not None and getattr(sf, "attributes", None) is not None else None

    def _attr(self, name):
        for n, v, _ in self._attrs() or []:
            if n.strip().lower() == name.lower():
                return v
        return None

    def _set_attr(self, name, value):
        """an Attribute line of the header set (value: its text as written, quoted or a number), the component changed"""
        attrs = self._attrs()
        if attrs is None:
            return False
        line = f"Attribute {name} = {value}"
        for i, (n, v, raw) in enumerate(attrs):
            if n.strip().lower() == name.lower():
                if v.strip() != value:
                    attrs[i] = (n, value, line)
                    self.m.dirty = True
                return True
        attrs.append((name, value, line))
        self._order()
        self.m.dirty = True
        return True

    def _order(self):
        """the header as VB6 writes it after an add-in set these (oracle ora63d, Class2-vb6.cls): the others, then
        VB_HelpID, VB_Description, the VB_Ext_KEY lines"""
        attrs = self._attrs()
        rank = {"vb_helpid": 1, "vb_description": 2, "vb_ext_key": 3}
        attrs[:] = sorted(attrs, key=lambda a: rank.get(a[0].strip().lower(), 0))

    @staticmethod
    def _q(s):
        return '"' + str(s).replace('"', '""') + '"'

    @staticmethod
    def _unq(v):
        v = (v or "").strip()
        return v[1:-1].replace('""', '"') if len(v) >= 2 and v[0] == v[-1] == '"' else v

    _EXT = re.compile(r'^\s*"([^"]*)"\s*,\s*"(.*)"\s*$')

    def call_readproperty(self, key):
        """ReadProperty(Key) / WriteProperty(Key, Value) of a component: as VB6, the VB_Ext_KEY attributes of its header
        (Attribute VB_Ext_KEY = "Key" ,"Value" - Class Builder's SavedWithClassBuilder6, Top_Level, Member<n>; Phase 63);
        a component without a header: kept while the IDE runs"""
        attrs = self._attrs()
        if attrs is None:
            return getattr(self.m, "addin_props", {}).get(str(key).lower(), "")
        for n, v, _ in attrs:
            if n.strip().lower() == "vb_ext_key":
                mt = self._EXT.match(v or "")
                if mt and mt.group(1).lower() == str(key).lower():
                    return mt.group(2).replace('""', '"')
        return ""

    def call_writeproperty(self, key, value):
        attrs = self._attrs()
        if attrs is None:
            if not hasattr(self.m, "addin_props"):
                self.m.addin_props = {}
            self.m.addin_props[str(key).lower()] = str(value)
            return
        val = f"{self._q(key)} ,{self._q(value)}"
        line = f"Attribute VB_Ext_KEY = {val}"
        for i, (n, v, _) in enumerate(attrs):
            if n.strip().lower() == "vb_ext_key":
                mt = self._EXT.match(v or "")
                if mt and mt.group(1).lower() == str(key).lower():
                    if v.strip() != val:
                        attrs[i] = (n, val, line)
                        self.m.dirty = True
                    return
        attrs.append(("VB_Ext_KEY", val, line))
        self._order()
        self.m.dirty = True

    def get_description(self):
        """Description / HelpContextID: VB_Description / VB_HelpID of the header (Project > Procedure Attributes of the
        module; the Object Browser)"""
        return self._unq(self._attr("VB_Description"))

    def let_description(self, v):
        self._set_attr("VB_Description", self._q(v))

    def get_helpcontextid(self):
        try:
            return int(str(self._attr("VB_HelpID") or 0).strip())
        except ValueError:
            return 0

    def let_helpcontextid(self, v):
        self._set_attr("VB_HelpID", str(int(v)))

    def get_filecount(self):
        """the component's files: its own (.frm/.cls ...) and its binary one (.frx/.ctx ...) when there is one"""
        p = getattr(self.m, "path", "") or ""
        if not p:
            return 0
        x = os.path.splitext(p)[0] + {".frm": ".frx", ".ctl": ".ctx", ".pag": ".pgx", ".dob": ".dox",
                                       ".dsr": ".dca"}.get(os.path.splitext(p)[1].lower(), "")
        return 2 if x != os.path.splitext(p)[0] and os.path.exists(x) else 1

    def get_designerid(self):
        """"" for a module, a class (VB6 oracle ora63d); an ActiveX designer: its ProgID"""
        if getattr(self.m, "kind", "") != "Designer":
            return ""
        return str(getattr(self.m, "designer_progid", "") or "")

    def get_iconstate(self):
        return getattr(self.m, "addin_iconstate", 0)

    def let_iconstate(self, v):
        self.m.addin_iconstate = int(v)

    def get_hasopendesigner(self):
        return self.m in getattr(self.vbe.main, "design_windows", {})


# ---------------------------------------------------------------- the code
class CodeModule(VBObject):
    TYPENAME = "CodeModule"

    def __init__(self, vbe, m):
        super().__init__(vbe)
        self.m = m

    def _cw(self):
        sw = getattr(self.vbe.main, "code_windows", {}).get(self.m)
        return sw.widget() if sw is not None else None

    def _lines(self):
        cw = self._cw()
        text = cw.text() if cw is not None else self.m.code_text()
        lines = text.replace("\r\n", "\n").split("\n")
        if lines and lines[-1] == "":
            lines.pop()
        return lines

    def _put(self, lines):
        text = "\n".join(lines) + ("\n" if lines else "")
        cw = self._cw()
        if cw is not None:
            cw.set_text(text)
        self.m.set_code(text)
        self.m.dirty = True
        upd = getattr(self.vbe.main, "update_tab_title", None)
        if cw is not None and upd is not None:
            upd(cw)

    def get_name(self):
        return self.m.name

    def get_parent(self):
        return self.vbe.wrap(VBComponent, self.m)

    def get_codepane(self):
        return self.vbe.wrap(CodePane, self.m)

    def get_countoflines(self):
        return len(self._lines())

    def get_countofdeclarationlines(self):
        return declaration_lines(self._lines())

    def get_lines(self, start, count):
        ls = self._lines()
        start, count = int(start), int(count)
        if start < 1 or count < 1 or start > len(ls):    # (VB6: Lines(1, 0) is an error too, oracle evlog)
            raise AddInError(E_INVALIDARG, "Invalid procedure call or argument")
        return "\r\n".join(ls[start - 1:start - 1 + count])

    call_lines = get_lines

    def call_insertlines(self, line, text):
        ls = self._lines()
        line = int(line)
        if line < 1:
            raise AddInError(5, "Invalid procedure call or argument")
        new = str(text).replace("\r\n", "\n").split("\n")
        i = min(line - 1, len(ls))
        ls[i:i] = new
        self._put(ls)

    def call_deletelines(self, start, count=1):
        ls = self._lines()
        start, count = int(start), int(count)
        if start < 1 or start + count - 1 > len(ls):
            raise AddInError(5, "Invalid procedure call or argument")
        del ls[start - 1:start - 1 + count]
        self._put(ls)

    def call_replaceline(self, line, text):
        ls = self._lines()
        line = int(line)
        if not 1 <= line <= len(ls):
            raise AddInError(5, "Invalid procedure call or argument")
        ls[line - 1:line] = str(text).replace("\r\n", "\n").split("\n")
        self._put(ls)

    def call_addfromstring(self, text):
        """AddFromString: after the declarations, as VB6 puts it"""
        ls = self._lines()
        i = declaration_lines(ls)
        ls[i:i] = str(text).replace("\r\n", "\n").split("\n")
        self._put(ls)

    def call_addfromfile(self, path):
        with open(str(path), "rb") as f:
            self.call_addfromstring(f.read().decode(self.m.project.encoding, "replace"))

    def call_find(self, target, startline=1, startcol=1, endline=-1, endcol=-1, wholeword=False, matchcase=False,
                  patternsearch=False):
        import re
        ls = self._lines()
        sl, el = max(1, int(startline)), int(endline)
        if el < 0 or el > len(ls):
            el = len(ls)
        pat = str(target) if patternsearch else re.escape(str(target))
        if wholeword:
            pat = r"\b" + pat + r"\b"
        rx = re.compile(pat, 0 if matchcase else re.IGNORECASE)
        for n in range(sl, el + 1):
            mt = rx.search(ls[n - 1], (int(startcol) - 1) if n == sl else 0)
            if mt:                              # where it is: the columns from 1, the end after it (oracle evlog)
                return Out(True, {1: n, 2: mt.start() + 1, 3: n, 4: mt.end() + 1})
        return False

    # the procedures: (name, kind) -> lines
    def _procs(self):
        return procedures(self._lines())

    def _proc(self, name, kind):
        for p in self._procs():
            if p[0].lower() == str(name).lower() and (kind is None or p[1] == int(kind)):
                return p
        raise AddInError(35, "Sub or Function not defined")

    def get_procstartline(self, name, kind):
        return self._proc(name, kind)[2]

    def get_procbodyline(self, name, kind):
        return self._proc(name, kind)[3]

    def get_proccountlines(self, name, kind):
        p = self._proc(name, kind)
        return p[4] - p[2] + 1

    def get_procofline(self, line, kind=None):
        """the procedure of a line, its kind ByRef in the second argument"""
        line = int(line)
        for p in self._procs():
            if p[2] <= line <= p[4]:
                return Out(p[0], {1: p[1]})
        return ""

    call_procofline = get_procofline

    def get_members(self, *args):
        """the members of the module (Phase 63, VB6 oracle DEV-63: Module1's Counter, Foo, Bar - 3)"""
        c = self.vbe.wrap(Members, self.m)
        return c.call_item(args[0]) if args else c

    def call_createeventproc(self, event, obj):
        """CreateEventProc: Private Sub <object>_<event>(<its parameters>) ... End Sub at the end, as the code window
        adds it; its line (VB6, oracle evlog: 1 in an empty module); an object or event that is not there: 57017"""
        from . import vbtypes
        from .codewin import uctl_events
        m = self.m
        obj, event = str(obj), str(event)
        tname, arr = None, False
        root_kind = None
        if m.is_form or m.kind in ("UserControl", "PropertyPage"):
            root_kind = m.kind if m.kind in ("UserControl", "PropertyPage") else \
                "MDIForm" if getattr(m, "display_kind", "") == "MDIForm" else "Form"
        if root_kind and obj.lower() == root_kind.lower():
            tname, obj = root_kind, root_kind
        elif m.kind == "Class" and obj.lower() == "class":
            tname, obj = "Class", "Class"
        else:
            for name, t, a in (m.controls() if root_kind else []):
                if name.lower() == obj.lower():
                    tname, arr, obj = t, a, name
                    break
        if tname is None:
            raise AddInError(57017, "Event handler is invalid")
        evs = [("Initialize", ""), ("Terminate", "")] if tname == "Class" else vbtypes.events(tname) or uctl_events(tname)
        ev = next((e for e in evs if e[0].lower() == event.lower()), None)
        if ev is None:
            raise AddInError(57017, "Event handler is invalid")
        name = f"{obj}_{ev[0]}"
        for p in self._procs():
            if p[0].lower() == name.lower():
                return p[3]
        params = ev[1] or ""
        if arr:
            params = "Index As Integer" + (", " + params if params else "")
        ls = self._lines()
        if any(x.strip() for x in ls):
            ls.append("")
        ls += [f"Private Sub {name}({params})", "", "End Sub"]
        self._put(ls)
        return len(ls) - 2


_DECL = re.compile(r"^\s*(Public|Private|Global|Dim|Friend)\s+(.*)$", re.IGNORECASE)
_EVENT = re.compile(r"^\s*(?:(Public|Private)\s+)?Event\s+(\w+)", re.IGNORECASE)
_DECLARE = re.compile(r"^\s*(?:(Public|Private)\s+)?Declare\s+(?:Sub|Function)\s+(\w+)", re.IGNORECASE)
MT_METHOD, MT_PROPERTY, MT_VARIABLE, MT_EVENT, MT_CONST = 1, 2, 3, 4, 5
SC_PRIVATE, SC_PUBLIC, SC_FRIEND = 1, 2, 3


def module_members(lines, is_bas):
    """[(name, vbext_MemberType, vbext_Scope, line, static, procedure)] of a module's code: its variables, constants,
    events and Declares, then its procedures (a property once, at its first procedure)"""
    out = []
    nd = declaration_lines(lines)
    for i in range(nd):
        ln = lines[i].split("'", 1)[0]
        m = _EVENT.match(ln)
        if m:
            out.append((m.group(2), MT_EVENT, SC_PRIVATE if (m.group(1) or "").lower() == "private" else SC_PUBLIC, i + 1, False,
                        False))
            continue
        m = _DECLARE.match(ln)
        if m:
            out.append((m.group(2), MT_METHOD, SC_PRIVATE if (m.group(1) or "").lower() == "private" else SC_PUBLIC, i + 1, False,
                        False))
            continue
        m = _DECL.match(ln)
        if not m or _HEAD.match(ln):
            continue
        scope = {"public": SC_PUBLIC, "global": SC_PUBLIC, "friend": SC_FRIEND}.get(m.group(1).lower(), SC_PRIVATE)
        rest = m.group(2).strip()
        if re.match(r"(Type|Enum)\s", rest, re.IGNORECASE):     # (a Type / Enum block: not a member)
            continue
        kind = MT_VARIABLE
        if rest.lower().startswith("const "):
            kind, rest = MT_CONST, rest[6:]
        if rest.lower().startswith("withevents "):
            rest = rest[11:]
        depth, cur, parts = 0, "", []
        for ch in rest:                         # (a, b As Long, c(1 To 2): the names, not inside parentheses)
            depth += ch == "("
            depth -= ch == ")"
            if ch == "," and depth == 0:
                parts.append(cur)
                cur = ""
            else:
                cur += ch
        parts.append(cur)
        for part in parts:
            nm = re.match(r"\s*(\w+)", part)
            if nm:
                out.append((nm.group(1), kind, scope, i + 1, False, False))
    seen = set()
    for i, ln in enumerate(lines):
        m = _HEAD.match(ln)
        if not m:
            continue
        name = m.group(3)
        if name.lower() in seen:
            continue
        seen.add(name.lower())
        head = ln.lower().split()
        scope = SC_PRIVATE if "private" in head[:2] else SC_FRIEND if "friend" in head[:2] else SC_PUBLIC
        kind = MT_PROPERTY if m.group(2) else MT_METHOD
        out.append((name, kind, scope, i + 1, "static" in head[:3], True))
    if is_bas:                                  # (VB6 oracle DEV-63 ora63d: a .bas's variables and constants are Static)
        out = [x[:4] + (True, False) if x[1] in (MT_VARIABLE, MT_CONST) else x for x in out]
    return out


def vb6_member_order(members):
    """Members in VB6's order (VB6 oracle DEV-63 ora63d): the events, then the procedures from the last, then the
    variables, constants and Declares from the last"""
    ev = [x for x in members if x[1] == MT_EVENT]
    procs = [x for x in members if x[1] != MT_EVENT and x[5]]
    decl = [x for x in members if x[1] != MT_EVENT and not x[5]]
    return ev + procs[::-1] + decl[::-1]


# the attributes of a member (Procedure Attributes): of a procedure, property or event under its header, in this order
# (VB6 oracle DEV-63 ora63d, Class2-vb6.cls); of a variable (VB_Var...) under its declaration, in the reverse order
MEMBER_ATTRS = ("VB_Description", "VB_HelpID", "VB_ProcData.VB_Invoke_Property", "VB_UserMemId", "VB_MemberFlags")
VAR_ATTRS = ("VB_VarUserMemId", "VB_VarMemberFlags", "VB_VarProcData", "VB_VarHelpID", "VB_VarDescription")
_MATTR = re.compile(r'^\s*Attribute\s+([A-Za-z_]\w*)\.(VB_[A-Za-z_.]+)\s*=\s*(.*?)\s*$', re.IGNORECASE)


class Members(Collection):
    TYPENAME = "Members"

    def __init__(self, vbe, m):
        super().__init__(vbe)
        self.m = m

    def items(self):
        cm = self.vbe.wrap(CodeModule, self.m)
        mem = module_members(cm._lines(), getattr(self.m, "kind", "") == "Module")
        return [self.vbe.wrap(Member, self.m, x[0]) for x in vb6_member_order(mem)]

    def name_of(self, it):
        return it.name

    def get_parent(self):
        return self.vbe.wrap(CodeModule, self.m)


class Member(VBObject):
    TYPENAME = "Member"

    def __init__(self, vbe, m, name):
        super().__init__(vbe)
        self.m, self.name = m, name

    def _it(self):
        cm = self.vbe.wrap(CodeModule, self.m)
        for x in module_members(cm._lines(), getattr(self.m, "kind", "") == "Module"):
            if x[0].lower() == self.name.lower():
                return x
        raise AddInError(9, "Subscript out of range")

    def get_name(self):
        return self._it()[0]

    def get_type(self):
        return self._it()[1]

    def get_scope(self):
        return self._it()[2]

    def get_codelocation(self):
        return self._it()[3]

    def get_static(self):
        return self._it()[4]

    # ------------------------------------------------ its attributes (Phase 63, VB6 oracle DEV-63 ora63d)
    def _var(self):
        return self._it()[1] in (MT_VARIABLE, MT_CONST)

    def _keys(self):
        return VAR_ATTRS if self._var() else MEMBER_ATTRS

    def _attrs(self):
        """{its attribute (VB_Description ... or VB_VarDescription ...): the value as written}"""
        out = {}
        low = self.name.lower()
        keys = {k.lower(): k for k in self._keys()}
        for ln in self.vbe.wrap(CodeModule, self.m)._lines():
            mt = _MATTR.match(ln)
            if mt and mt.group(1).lower() == low and mt.group(2).lower() in keys:
                out[keys[mt.group(2).lower()]] = mt.group(3)
        return out

    def _k(self, key):
        """VB_Description -> VB_VarDescription ... for a variable (VB_ProcData.VB_Invoke_Property -> VB_VarProcData)"""
        if not self._var():
            return key
        return "VB_VarProcData" if key.lower().startswith("vb_procdata") else "VB_Var" + key[3:]

    def _get(self, key):
        return self._attrs().get(self._k(key))

    def _set(self, key, value):
        """an attribute set (value: as written; None: the line goes) - all the member's attribute lines written again
        under its header / declaration in VB6's order"""
        cm = self.vbe.wrap(CodeModule, self.m)
        it = self._it()
        k = self._k(key)
        attrs = self._attrs()
        if value is None:
            attrs.pop(k, None)
        else:
            attrs[k] = value
        low = self.name.lower()
        lines = [ln for ln in cm._lines()
                 if not ((lambda mt: mt and mt.group(1).lower() == low and mt.group(2).lower() in
                          {x.lower() for x in self._keys()})(_MATTR.match(ln)))]
        mem = module_members(lines, getattr(self.m, "kind", "") == "Module")
        at = next((x[3] for x in mem if x[0].lower() == low), it[3])
        new = [f"Attribute {it[0]}.{n} = {attrs[n]}" for n in self._keys() if n in attrs]
        if lines[:at] + new + lines[at:] != cm._lines():
            cm._put(lines[:at] + new + lines[at:])

    def _flags(self):
        try:
            return int(_unq(self._get("VB_MemberFlags") or "0") or "0", 16)
        except ValueError:
            return 0

    def _set_flag(self, bit, on):
        f = (self._flags() | bit) if on else (self._flags() & ~bit)
        self._set("VB_MemberFlags", f'"{f:x}"' if f else None)

    def _auto_id(self):
        """the DISPID VB6 gives a member without a Procedure ID: procedures &H6003xxxx, properties &H6803xxxx, variables
        &H4003xxxx (a .bas: &H6000xxxx, &H4000xxxx), numbered in their order; an event 1, 2 ...; a constant -1"""
        bas = getattr(self.m, "kind", "") == "Module"
        mem = module_members(self.vbe.wrap(CodeModule, self.m)._lines(), bas)
        it = self._it()
        if it[1] == MT_CONST or (it[1] == MT_METHOD and not it[5]):
            return -1
        if it[1] == MT_EVENT:
            evs = [x[0].lower() for x in mem if x[1] == MT_EVENT]
            return evs.index(it[0].lower()) + 1
        mid = 0 if bas else 3
        base = {MT_METHOD: 0x6000, MT_PROPERTY: 0x6800, MT_VARIABLE: 0x4000}[it[1]] | mid
        n = 0
        for x in mem:
            if x[0].lower() == it[0].lower():
                break
            if x[1] != it[1] or (it[1] == MT_METHOD and not x[5]):
                continue
            mid_ = Member(self.vbe, self.m, x[0])._get("VB_UserMemId")
            # (an explicit Procedure ID: no number - but a procedure's (Default) 0 keeps its own, as VB6)
            if mid_ is None or (it[1] != MT_VARIABLE and mid_.strip() == "0"):
                n += 1
        v = (base << 16) + n
        return v - (1 << 32) if v >= 0x80000000 else v

    def get_description(self):
        return _unq(self._get("VB_Description") or "")

    def let_description(self, v):
        self._set("VB_Description", ('"' + str(v).replace('"', '""') + '"') if str(v) else None)

    def get_helpcontextid(self):
        try:
            return int((self._get("VB_HelpID") or "0").strip())
        except ValueError:
            return 0

    def let_helpcontextid(self, v):
        self._set("VB_HelpID", str(int(v)) if int(v) else None)

    def get_standardmethod(self):
        v = self._get("VB_UserMemId")
        if v is not None:
            try:
                return int(v.strip())
            except ValueError:
                pass
        return self._auto_id()

    def let_standardmethod(self, v):
        v = int(v)
        old = self._get("VB_UserMemId")
        if v == -1 or (old is None and v == self._auto_id()):
            self._set("VB_UserMemId", None)
        else:
            self._set("VB_UserMemId", str(v))

    def _procdata(self):
        k = "VB_ProcData.VB_Invoke_Property"
        page, _, cat = _unq(self._get(k) or "").partition(";")
        return page, cat

    def _set_procdata(self, page, cat):
        k = "VB_ProcData.VB_Invoke_Property"
        s = page + (";" + cat if cat else "")
        self._set(k, f'"{s}"' if s else None)

    def get_propertypage(self):
        return self._procdata()[0]

    def let_propertypage(self, v):
        self._set_procdata(str(v), getattr(self.m, "addin_member_cat", {}).get(self.name.lower(), ""))

    def get_category(self):
        """"" - as VB6 (oracle ora63d: also for a member whose ProcData has one, and after Category was set)"""
        return ""

    def let_category(self, v):
        """VB6 writes ProcData = "<page>;<category>" with the category set here; one there before is lost (oracle)"""
        if not hasattr(self.m, "addin_member_cat"):
            self.m.addin_member_cat = {}
        self.m.addin_member_cat[self.name.lower()] = str(v)
        self._set_procdata(self._procdata()[0], str(v))

    def get_hidden(self):
        return bool(self._flags() & 0x40)

    def let_hidden(self, v):
        self._set_flag(0x40, bool(v))

    def get_uidefault(self):
        return bool(self._flags() & 0x200)

    def let_uidefault(self, v):
        self._set_flag(0x200, bool(v))

    def get_browsable(self):
        return not self._flags() & 0x400

    def let_browsable(self, v):
        self._set_flag(0x400, not bool(v))

    def get_bindable(self):
        return bool(self._flags() & 0x4)

    def let_bindable(self, v):
        self._set_flag(0x4, bool(v))

    def get_requestedit(self):
        return bool(self._flags() & 0x8)

    def let_requestedit(self, v):
        self._set_flag(0x8, bool(v))

    def get_displaybind(self):
        return bool(self._flags() & 0x10)

    def let_displaybind(self, v):
        self._set_flag(0x10, bool(v))

    def get_defaultbind(self):
        return bool(self._flags() & 0x20)

    def let_defaultbind(self, v):
        self._set_flag(0x20, bool(v))

    def get_collection(self):
        return self.vbe.wrap(Members, self.m)


def _unq(v):
    v = (v or "").strip()
    return v[1:-1].replace('""', '"') if len(v) >= 2 and v[0] == v[-1] == '"' else v


class CodePanes(Collection):
    TYPENAME = "CodePanes"

    def __init__(self, vbe, main):
        super().__init__(vbe)
        self.main = main

    def items(self):
        return [self.vbe.wrap(CodePane, m) for m in getattr(self.main, "code_windows", {})]

    def get_current(self):
        return self.vbe.get_activecodepane()


class CodePane(VBObject):
    TYPENAME = "CodePane"

    def __init__(self, vbe, m):
        super().__init__(vbe)
        self.m = m

    def _cw(self):
        sw = getattr(self.vbe.main, "code_windows", {}).get(self.m)
        return sw.widget() if sw is not None else None

    def get_codemodule(self):
        return self.vbe.wrap(CodeModule, self.m)

    def get_window(self):
        sw = getattr(self.vbe.main, "code_windows", {}).get(self.m)
        return self.vbe.wrap(Window, sw) if sw is not None else NOTHING

    def get_collection(self):
        return self.vbe.get_codepanes()

    def call_show(self):
        self.vbe.main.open_code(self.m)

    def get_topline(self):
        cw = self._cw()
        return cw.editor.firstVisibleLine() + 1 if cw is not None else 1

    def let_topline(self, v):
        cw = self._cw()
        if cw is not None:
            cw.editor.setFirstVisibleLine(max(0, int(v) - 1))

    def get_countofvisiblelines(self):
        cw = self._cw()
        return cw.editor.SendScintilla(cw.editor.SCI_LINESONSCREEN) if cw is not None else 0

    def call_setselection(self, startline, startcol, endline, endcol):
        cw = self.vbe.main.open_code(self.m)
        cw.editor.setSelection(int(startline) - 1, int(startcol) - 1, int(endline) - 1, int(endcol) - 1)

    def call_getselection(self, *args):
        """GetSelection(StartLine, StartColumn, EndLine, EndColumn): all four ByRef, from 1 (Phase 63, VB6 oracle
        DEV-63: after SetSelection 2, 5, 2, 10 it gives 2, 5, 2, 10); no selection: the caret"""
        cw = self._cw()
        if cw is None:
            return Out(None, {0: 1, 1: 1, 2: 1, 3: 1})
        l1, c1, l2, c2 = cw.editor.getSelection()
        if l1 < 0:
            l1, c1 = cw.editor.getCursorPosition()
            l2, c2 = l1, c1
        return Out(None, {0: l1 + 1, 1: c1 + 1, 2: l2 + 1, 3: c2 + 1})

    def get_codepaneview(self):
        return 0


# ---------------------------------------------------------------- windows
def _foreign_box_class():
    from PyQt6.QtCore import Qt
    from PyQt6.QtWidgets import QWidget

    class _ForeignBox(QWidget):
        """a window of another process (the user document of an add-in compiled by VB6, in lbaddinhost.exe) inside a
        widget of the IDE: made its child (SetParent), sized with it (Windows only; Phase 63)"""

        def __init__(self, hwnd, parent=None):
            super().__init__(parent)
            self.hwnd = hwnd
            self.setAttribute(Qt.WidgetAttribute.WA_NativeWindow)
            self.adopted = False

        def _adopt(self):
            import ctypes
            u = ctypes.windll.user32
            me = int(self.winId())
            if not self.adopted:
                GWL_STYLE, WS_CHILD, WS_POPUP, WS_VISIBLE = -16, 0x40000000, 0x80000000, 0x10000000
                st = (u.GetWindowLongW(self.hwnd, GWL_STYLE) & 0xFFFFFFFF & ~WS_POPUP) | WS_CHILD | WS_VISIBLE
                u.SetWindowLongW(self.hwnd, GWL_STYLE, ctypes.c_long(st - (1 << 32) if st & 0x80000000 else st))
                u.SetParent(self.hwnd, me)
                self.adopted = True
            r = self.devicePixelRatioF()
            u.MoveWindow(self.hwnd, 0, 0, int(self.width() * r), int(self.height() * r), True)
            if os.environ.get("LBADDINHOST_LOG"):
                print("tool window", hex(self.hwnd), "in", hex(me), self.width(), self.height(), flush=True)
            u.ShowWindow(self.hwnd, 5)          # SW_SHOW

        def showEvent(self, e):
            super().showEvent(e)
            self._adopt()

        def resizeEvent(self, e):
            super().resizeEvent(e)
            if self.adopted:
                self._adopt()

    return _ForeignBox


_FOREIGN = []


def ForeignBox(hwnd, parent=None):
    if not _FOREIGN:
        _FOREIGN.append(_foreign_box_class())
    return _FOREIGN[0](hwnd, parent)


class Windows(Collection):
    TYPENAME = "Windows"

    def __init__(self, vbe, main):
        super().__init__(vbe)
        self.main = main

    def items(self):
        mdi = getattr(self.main, "mdi", None)
        out = [self.vbe.wrap(Window, sw) for sw in (mdi.subWindowList() if mdi is not None else [])]
        host = self.vbe.host
        return out + [self.vbe.wrap(Window, d, "tool") for d in getattr(host, "tool_windows", [])]

    def name_of(self, it):
        return it.get_caption()

    def call_createtoolwindow(self, addininst=None, progid="", caption="", guidpos="", docobj=None, hwnd=0):
        """CreateToolWindow (Phase 63): the add-in's user document in a dockable window of the IDE - an add-in compiled by
        VB6 only: lbaddinhost.exe made the document in a window of its own (hwnd), put here; hidden until the add-in
        sets Visible, as in VB6"""
        if not hwnd:
            raise AddInError(438, "Object doesn't support this property or method")
        from PyQt6.QtCore import Qt
        from PyQt6.QtWidgets import QDockWidget
        main = self.main
        dock = QDockWidget(str(caption), main)
        dock.setObjectName("addin_tool_" + str(guidpos))
        box = ForeignBox(int(hwnd) & 0xFFFFFFFF, dock)
        box.setMinimumSize(80, 60)
        dock.setWidget(box)
        main.addDockWidget(Qt.DockWidgetArea.RightDockWidgetArea, dock)
        dock.hide()
        host = self.vbe.host
        if host is not None:
            if not hasattr(host, "tool_windows"):
                host.tool_windows = []
            host.tool_windows.append(dock)
        return self.vbe.wrap(Window, dock, "tool")


class Window(VBObject):
    TYPENAME = "Window"

    def __init__(self, vbe, w, kind=None):
        super().__init__(vbe)
        self.w = w
        self.kind = kind

    def get_caption(self):
        return self.w.windowTitle()

    def get_visible(self):
        return self.w.isVisible()

    def let_visible(self, v):
        self.w.setVisible(bool(v))

    def call_close(self):
        if self.kind != "main":
            self.w.close()

    def call_setfocus(self):
        self.w.activateWindow()
        self.w.setFocus()

    def get_hwnd(self):
        return int(self.w.winId())

    def get_left(self):
        return self.w.x()

    def get_top(self):
        return self.w.y()

    def get_width(self):
        return self.w.width()

    def get_height(self):
        return self.w.height()

    def get_windowstate(self):
        return 1 if self.w.isMinimized() else 2 if self.w.isMaximized() else 0

    def get_type(self):
        """vbext_WindowType: the main window 12, a code window 0, a designer 1, another 15 (Phase 63, VB6 oracle
        DEV-63)"""
        main = self.vbe.main
        if self.kind == "main" or self.w is main:
            return 12
        if self.w in getattr(main, "code_windows", {}).values():
            return 0
        if self.w in getattr(main, "design_windows", {}).values():
            return 1
        return 15


# ---------------------------------------------------------------- the command bars (Office)
# the context menus of the IDE (the names of the Shortcut Menus toolbar, as VB6's command bars are named)
CONTEXT_BARS = {n.lower(): n for n in (
    "Project Window", "Project Window Project", "Project Window Form Folder", "Project Window Module/Class Folder",
    "Project Window Related Documents Folder", "Project Window (Break)", "Project Window Insert", "New Object Insert",
    "Code Window", "Code Window (Break)", "Forms", "Controls", "Data View")}


class CommandBars(Collection):
    TYPENAME = "CommandBars"

    def __init__(self, vbe, main):
        super().__init__(vbe)
        self.main = main

    def _menubar(self):
        return self.vbe.wrap(CommandBar, self.main.menuBar(), "Menu Bar")

    def items(self):
        """VB6's order (Phase 63: VB6's Resource Editor takes CommandBars(2), the Standard toolbar): the menu bar, the
        toolbars (Standard, Edit, Debug, Form Editor first), the menus, the context menus"""
        out = [self._menubar()]
        order = {"standard": 0, "edit": 1, "debug": 2, "form editor": 3}
        tbs = [tb for tb in self.main.findChildren(QToolBar) if tb.parent() is self.main or tb.windowTitle()]
        tbs.sort(key=lambda tb: order.get(tb.windowTitle().lower(), 9))
        for tb in tbs:
            out.append(self.vbe.wrap(CommandBar, tb, tb.windowTitle()))
        for a in self.main.menuBar().actions():        # each menu is a command bar too (VB6: "Add-Ins", "Tools")
            if a.menu() is not None:
                out.append(self.vbe.wrap(CommandBar, a.menu(), a.text().replace("&", "")))
        for name, menu in getattr(self.main, "addin_ctx_menus", {}).items():
            out.append(self.vbe.wrap(CommandBar, menu, name))
        return out

    def call_item(self, index):
        """(Phase 63) a context menu of the IDE by its name (VB6's Package and Deployment Wizard adds to "Project
        Window Project"): a bar whose commands the IDE puts at the end of that menu when it opens (shortcut_menu)"""
        try:
            return super().call_item(index)
        except AddInError:
            if isinstance(index, str) and index.strip().lower() in CONTEXT_BARS:
                name = CONTEXT_BARS[index.strip().lower()]
                if not hasattr(self.main, "addin_ctx_menus"):
                    self.main.addin_ctx_menus = {}
                menu = self.main.addin_ctx_menus.get(name)
                if menu is None:
                    menu = QMenu(name, self.main)
                    menu.setObjectName("addin:ctx:" + name)
                    self.main.addin_ctx_menus[name] = menu
                return self.vbe.wrap(CommandBar, menu, name)
            raise

    get_item = call_item

    def name_of(self, it):
        return it.name_

    def get_activemenubar(self):
        return self._menubar()

    def call_add(self, name="", position=None, menubar=False, temporary=False):
        tb = QToolBar(str(name) or "Custom", self.main)
        tb.setObjectName("addin:" + str(name))
        self.main.addToolBar(tb)
        tb.lb_temporary = bool(temporary)
        return self.vbe.wrap(CommandBar, tb, str(name))


class CommandBar(VBObject):
    TYPENAME = "CommandBar"

    def __init__(self, vbe, w, name):
        super().__init__(vbe)
        self.w = w                              # a QMenuBar, a QMenu or a QToolBar
        self.name_ = name

    def get_name(self):
        return self.name_

    def get_namelocal(self):
        return self.name_

    def get_controls(self, *args):
        c = self.vbe.wrap(CommandBarControls, self.w, self)
        return c.call_item(args[0]) if args else c

    def get_visible(self):
        return self.w.isVisible()

    def let_visible(self, v):
        if isinstance(self.w, QToolBar):
            self.w.setVisible(bool(v))

    def get_enabled(self):
        return self.w.isEnabled()

    def let_enabled(self, v):
        self.w.setEnabled(bool(v))

    def get_type(self):
        return 1 if self.name_ == "Menu Bar" else 2 if isinstance(self.w, QMenu) else 0   # msoBarType*

    def get_builtin(self):
        return not self.w.objectName().startswith("addin:")

    def get_index(self):
        its = self.vbe.get_commandbars().items()
        return next((i + 1 for i, it in enumerate(its) if it is self), 0)

    def call_delete(self):
        if isinstance(self.w, QToolBar) and self.w.objectName().startswith("addin:"):
            self.vbe.main.removeToolBar(self.w)
            self.w.deleteLater()

    def get_top(self):
        return self.w.geometry().top() if isinstance(self.w, QToolBar) else 0

    def get_left(self):
        return self.w.geometry().left() if isinstance(self.w, QToolBar) else 0

    def get_width(self):
        return self.w.width()

    def get_height(self):
        return self.w.height()

    def let_top(self, v):
        """(a floating toolbar moves; a docked one keeps its place in the IDE's layout)"""
        if isinstance(self.w, QToolBar) and self.w.isFloating():
            self.w.move(self.w.x(), int(v))

    def let_left(self, v):
        if isinstance(self.w, QToolBar) and self.w.isFloating():
            self.w.move(int(v), self.w.y())

    def let_width(self, v):
        pass

    def let_height(self, v):
        pass

    def get_rowindex(self):
        return 0

    def let_rowindex(self, v):
        pass

    def get_position(self):
        """msoBarPosition: a toolbar's place (0 left, 1 top, 2 right, 3 bottom, 4 floating), a menu 5 (popup)"""
        if isinstance(self.w, QToolBar):
            from PyQt6.QtCore import Qt
            if self.w.isFloating():
                return 4
            area = self.vbe.main.toolBarArea(self.w)
            return {Qt.ToolBarArea.LeftToolBarArea: 0, Qt.ToolBarArea.RightToolBarArea: 2,
                    Qt.ToolBarArea.BottomToolBarArea: 3}.get(area, 1)
        return 5 if isinstance(self.w, QMenu) else 1

    def let_position(self, v):
        if isinstance(self.w, QToolBar):
            from PyQt6.QtCore import Qt
            area = {0: Qt.ToolBarArea.LeftToolBarArea, 2: Qt.ToolBarArea.RightToolBarArea,
                    3: Qt.ToolBarArea.BottomToolBarArea}.get(int(v), Qt.ToolBarArea.TopToolBarArea)
            self.vbe.main.addToolBar(area, self.w)

    def call_findcontrol(self, type_=None, id_=None, tag=None, visible=None, recursive=False):
        for c in self.get_controls().items():
            if tag is not None and c.tag != str(tag):
                continue
            if id_ is not None and c.get_id() != int(id_):
                continue
            return c
        return NOTHING


class CommandBarControls(Collection):
    TYPENAME = "CommandBarControls"

    def __init__(self, vbe, w, bar):
        super().__init__(vbe)
        self.w = w
        self.bar = bar

    def items(self):
        out = []
        for a in self.w.actions():
            if a.isSeparator():
                continue
            out.append(self.vbe.wrap(CommandBarControl, a, self.bar))
        return out

    def name_of(self, it):
        return it.a.text().replace("&", "")

    def get_parent(self):
        return self.bar

    def call_add(self, type_=1, id_=1, parameter=None, before=None, temporary=False):
        """Add(msoControlButton / msoControlPopup, Id, Parameter, Before, Temporary): a new command at the end of
        the bar (or before the control number Before)"""
        t = int(type_) if type_ not in (None, "") else 1
        acts = [a for a in self.w.actions() if not a.isSeparator()]
        at = None
        if before not in (None, "") and 1 <= int(before) <= len(acts):
            at = acts[int(before) - 1]
        if t == 10:                             # msoControlPopup: a submenu
            sub = QMenu("", self.w)
            a = sub.menuAction()
        else:
            a = QAction("", self.w)
        a.lb_addin = True
        a.lb_type = t
        a.lb_temporary = bool(temporary)
        if at is not None:
            self.w.insertAction(at, a)
        else:
            self.w.addAction(a)
        c = self.vbe.wrap(CommandBarControl, a, self.bar)
        if parameter not in (None, ""):
            c.parameter = str(parameter)
        if self.vbe.host is not None:
            self.vbe.host.control_added(c)
            a.triggered.connect(lambda checked=False, c=c, h=self.vbe.host: h.control_clicked(c))
        return c


class CommandBarControl(VBObject):
    TYPENAME = "CommandBarControl"

    def __init__(self, vbe, a, bar):
        super().__init__(vbe)
        self.a = a                              # its QAction
        self.bar = bar
        self.tag = ""
        self.parameter = ""
        self.description = ""
        self.group_sep = None

    def typename(self):
        return "CommandBarPopup" if self.a.menu() is not None else "CommandBarButton"

    def get_caption(self):
        return self.a.text()

    def let_caption(self, v):
        self.a.setText(str(v))

    def get_enabled(self):
        return self.a.isEnabled()

    def let_enabled(self, v):
        self.a.setEnabled(bool(v))

    def get_visible(self):
        return self.a.isVisible()

    def let_visible(self, v):
        self.a.setVisible(bool(v))

    def get_tag(self):
        return self.tag

    def let_tag(self, v):
        self.tag = str(v)

    def get_parameter(self):
        return self.parameter

    def let_parameter(self, v):
        self.parameter = str(v)

    def get_control(self):
        """(an OLE control on a bar: none here) VB6 fails it for a button - its Add-In Toolbar then says "Method '~' of
        object '~' failed" (VB6 oracle DEV-63, the add-ins loaded on startup)"""
        raise AddInError(-2147467259, "Method '~' of object '~' failed")

    def get_onaction(self):
        return getattr(self, "onaction", "")

    def let_onaction(self, v):
        self.onaction = str(v)

    def get_tooltiptext(self):
        return self.a.toolTip()

    def let_tooltiptext(self, v):
        self.a.setToolTip(str(v))

    def get_descriptiontext(self):
        return self.description

    def let_descriptiontext(self, v):
        self.description = str(v)
        self.a.setStatusTip(str(v))

    def get_begingroup(self):
        return self.group_sep is not None

    def let_begingroup(self, v):
        w = self.bar.w
        if bool(v) and self.group_sep is None:
            self.group_sep = w.insertSeparator(self.a)
        elif not bool(v) and self.group_sep is not None:
            w.removeAction(self.group_sep)
            self.group_sep = None

    def get_type(self):
        return getattr(self.a, "lb_type", 10 if self.a.menu() is not None else 1)

    def get_id(self):
        return 1 if getattr(self.a, "lb_addin", False) else abs(hash(self.a.text())) % 30000 + 2

    def get_builtin(self):
        return not getattr(self.a, "lb_addin", False)

    def get_index(self):
        acts = [x for x in self.bar.w.actions() if not x.isSeparator()]
        return acts.index(self.a) + 1 if self.a in acts else 0

    def get_parent(self):
        return self.bar

    def get_state(self):
        return -1 if self.a.isChecked() else 0

    def let_state(self, v):
        self.a.setCheckable(True)
        self.a.setChecked(int(v) != 0)

    def get_style(self):
        return getattr(self, "style_", 0)

    def let_style(self, v):
        self.style_ = int(v)

    def get_faceid(self):
        return 0

    def let_faceid(self, v):
        pass

    def get_commandbar(self):
        """a popup: the command bar of its menu"""
        m = self.a.menu()
        if m is None:
            raise AddInError(438, "Object doesn't support this property or method")
        return self.vbe.wrap(CommandBar, m, self.a.text().replace("&", ""))

    def get_controls(self, *args):
        return self.get_commandbar().get_controls(*args)

    def call_pasteface(self, data=None):
        """PasteFace: the picture on the clipboard as the picture of the command (data: a .bmp in hex, the clipboard's
        bitmap as lbaddinhost.exe read it for an add-in compiled by VB6 - Phase 63)"""
        from PyQt6.QtGui import QImage
        img = QImage.fromData(bytes.fromhex(data), "BMP") if data else QApplication.clipboard().image()
        if img is not None and not img.isNull():
            # (Phase 63: an add-in compiled by VB6 puts a bitmap without alpha there - Qt reads it transparent / black;
            # as Office, the colour of its corner is the transparent one)
            from PyQt6.QtGui import QImage, QColor
            from PyQt6.QtCore import Qt
            if img.hasAlphaChannel() and all(QColor(img.pixel(x, y)).alpha() == 0
                                             for x in range(0, img.width(), max(1, img.width() // 4))
                                             for y in range(0, img.height(), max(1, img.height() // 4))):
                img = img.convertToFormat(QImage.Format.Format_RGB32)
            if not img.hasAlphaChannel():
                key = img.pixel(0, img.height() - 1)
                pm = QPixmap.fromImage(img)
                pm.setMask(pm.createMaskFromColor(QColor(key), Qt.MaskMode.MaskInColor))
                self.a.setIcon(QIcon(pm))
                return
            self.a.setIcon(QIcon(QPixmap.fromImage(img)))

    def call_copyface(self):
        ic = self.a.icon()
        if not ic.isNull():
            QApplication.clipboard().setPixmap(ic.pixmap(16, 16))

    def call_execute(self):
        self.a.trigger()

    def call_setfocus(self):
        pass

    def call_reset(self):
        pass

    def call_delete(self, temporary=False):
        w = self.bar.w
        if self.group_sep is not None:
            w.removeAction(self.group_sep)
            self.group_sep = None
        w.removeAction(self.a)
        if self.vbe.host is not None:
            self.vbe.host.control_deleted(self)


# ---------------------------------------------------------------- events
class Events(VBObject):
    TYPENAME = "Events"

    def __init__(self, vbe):
        super().__init__(vbe)
        self.bar_events = []

    def get_commandbarevents(self, ctl):
        """the Click of a command bar control (WithEvents ... As CommandBarEvents)"""
        if not isinstance(ctl, CommandBarControl):
            raise AddInError(5, "Invalid procedure call or argument")
        for e in self.bar_events:
            if e.ctl is ctl:
                return e
        e = CommandBarEvents(self.vbe, ctl)
        self.bar_events.append(e)
        return e

    call_commandbarevents = get_commandbarevents

    def get_vbprojectsevents(self):
        return self.vbe.wrap(SourceEvents, self.vbe.main, "VBProjectsEvents")

    def get_vbcomponentsevents(self, project=None):
        return self.vbe.wrap(SourceEvents, project if project is not None else self.vbe.main, "VBComponentsEvents")

    def get_referencesevents(self, project=None):
        return self.vbe.wrap(SourceEvents, project if project is not None else self, "ReferencesEvents")

    def get_vbcontrolsevents(self, project=None, form=None):
        """the controls added, removed, renamed on a form (VBForm: its root control); VBControlsEvents(Nothing,
        Nothing) as VB6's Application Wizard asks for it: an object (Phase 63)"""
        if (project is None or project is NOTHING) and (form is None or form is NOTHING):
            return self.vbe.wrap(SourceEvents, self.vbe.main, "VBControlsEvents")
        if not isinstance(form, VBForm):
            raise AddInError(E_INVALIDARG, "Invalid procedure call or argument")
        return self.vbe.wrap(SourceEvents, form.root, "VBControlsEvents")

    def get_selectedvbcontrolsevents(self, project=None, form=None):
        if not isinstance(form, VBForm):
            raise AddInError(E_INVALIDARG, "Invalid procedure call or argument")
        return self.vbe.wrap(SourceEvents, form.root, "SelectedVBControlsEvents")

    def get_filecontrolevents(self, project=None):
        return self.vbe.wrap(SourceEvents, project if project is not None else self, "FileControlEvents")

    def get_vbbuildevents(self):
        """(Events2) BeginCompile, EnterRunMode, EnterDesignMode - from the states of Run (Phase 63: the T-SQL Debugger
        of VB6 takes them)"""
        from .addinhost import hook_build_events
        hook_build_events(self.vbe.main)
        return self.vbe.wrap(SourceEvents, self.vbe.main, "VBBuildEvents")


class CommandBarEvents(VBObject):
    TYPENAME = "CommandBarEvents"

    def __init__(self, vbe, ctl):
        super().__init__(vbe)
        self.ctl = ctl


class SourceEvents(VBObject):
    """the events of the projects, components ...: an object whose events the add-in can take (WithEvents); the IDE
    raises ItemAdded / ItemRemoved / ItemRenamed / ItemActivated / ItemSelected through the host"""

    def __init__(self, vbe, key, name):
        super().__init__(vbe)
        self.TYPENAME = name


# ---------------------------------------------------------------- the add-ins
class AddIns(Collection):
    TYPENAME = "Addins"

    def __init__(self, vbe, main):
        super().__init__(vbe)
        self.main = main

    def items(self):
        from .addinhost import all_addins
        return [self.vbe.wrap(AddIn, self.main, a["progid"]) for a in all_addins(self.main)]

    def name_of(self, it):
        return it.progid

    def call_update(self):
        pass


class AddIn(VBObject):
    TYPENAME = "AddIn"

    def __init__(self, vbe, main, progid):
        super().__init__(vbe)
        self.main = main
        self.progid = progid

    def _info(self):
        from .addinhost import all_addins
        return next((a for a in all_addins(self.main) if a["progid"].lower() == self.progid.lower()), {})

    def get_progid(self):
        return self.progid

    def get_description(self):
        return self._info().get("description", "")

    def get_guid(self):
        return self._info().get("clsid", "")    # (a COM add-in: its CLSID, as VB6; Phase 63)

    def get_connect(self):
        from .addinhost import loaded_host
        return loaded_host(self.main, self.progid) is not None

    def let_connect(self, v):
        from .addinhost import load_addin, unload_addin
        if bool(v):
            load_addin(self.main, self.progid, 0)
        else:
            unload_addin(self.main, self.progid, 1)

    def get_collection(self):
        return self.vbe.get_addins()

    def get_object(self):
        return NOTHING


# ---------------------------------------------------------------- the designers of forms: VBForm, VBControls, Properties
class Properties(Collection):
    """the properties of a form, a control (as the Properties window has them) or a code module (its Name)"""
    TYPENAME = "Properties"

    def __init__(self, vbe, ctl, m):
        super().__init__(vbe)
        self.ctl = ctl                          # a Control of the .frm, or a Module without a designer
        self.m = m

    def items(self):
        from . import vbprops as V
        if self.m is None:                      # a module / class: its Name
            return [self.vbe.wrap(Property, self.ctl, None, "Name")]
        return [self.vbe.wrap(Property, self.ctl, self.m, p.name) for p in V.props_of(self.ctl.type_name)]

    def name_of(self, it):
        return it.get_name()


class Property(VBObject):
    TYPENAME = "Property"

    def __init__(self, vbe, ctl, m, name):
        super().__init__(vbe)
        self.ctl, self.m, self.pname = ctl, m, name

    def _p(self):
        from . import vbprops as V
        return V.prop_def(self.ctl.type_name, self.pname)

    def get_name(self):
        return "Name" if self.pname == "(Name)" else self.pname

    def get_numindices(self):
        return 0

    def get_value(self):
        from . import vbprops as V
        if self.m is None:
            return self.ctl.name
        p = self._p()
        if p is None:
            raise AddInError(438, "Object doesn't support this property or method")
        d = self.vbe.form_designer(self.m)
        v = V.value_of(self.ctl, p, d.root if d is not None else None)
        if p.kind == "font":
            raise AddInError(438, "Object doesn't support this property or method")
        if p.kind == "color":
            v = int(v) - 0x100000000 if int(v) >= 0x80000000 else int(v)
        return v

    def let_value(self, v):
        from . import vbprops as V
        if self.m is None:
            err = self.vbe.main.rename_module(self.ctl, str(v))
            if err:
                raise AddInError(380, err)
            self.vbe.main.fill_tree()
            return
        p = self._p()
        d = self.vbe.form_designer(self.m)
        if p is None or d is None or p.kind in ("font", "picture", "readonly"):
            raise AddInError(383, "'Item' property cannot be set") if p is not None and p.kind == "readonly" else \
                AddInError(438, "Object doesn't support this property or method")
        try:
            if p.kind == "name":
                val = str(v)
            elif isinstance(v, str) and p.kind not in ("string", "list"):
                val = V.parse_input(p, v)
            elif p.kind == "bool":
                val = bool(v)
            elif p.kind == "color":
                val = int(v) & 0xFFFFFFFF
            elif p.kind in ("enum", "int", "index"):
                val = int(v)
            elif p.kind in ("pos", "scale", "formpos", "num", "single"):
                val = int(v) if float(v) == int(float(v)) else float(v)
            else:
                val = v if not isinstance(v, (int, float)) or isinstance(v, bool) else str(v) if p.kind == "string" else v
        except (TypeError, ValueError):
            raise AddInError(380, "Invalid property value")
        from .addinhost import api_change
        with api_change(self.vbe.main):
            err = d.set_property(self.ctl, p, val)
        if err:
            raise AddInError(380, err)
        ide_changed(self.vbe)

    def get_parent(self):
        return self.vbe.wrap(Properties, self.ctl, self.m)

    def get_collection(self):
        return self.get_parent()


class VBForm(VBObject):
    """the designer of a form (VBComponent.Designer): its controls"""
    TYPENAME = "VBForm"

    def __init__(self, vbe, root, m):
        super().__init__(vbe)
        self.root, self.m = root, m

    def get_vbcontrols(self):
        return self.vbe.wrap(VBControls, self.root, self.m, True)

    def get_selectedvbcontrols(self):
        return self.vbe.wrap(SelectedVBControls, self.root, self.m)

    def get_canpastefromclipboard(self):
        return QApplication.clipboard().mimeData().hasFormat("application/x-lbstudio-controls")

    def call_pastefromclipboard(self, container=None):
        d = self.vbe.form_designer(self.m)
        if d is not None:
            from .addinhost import api_change
            with api_change(self.vbe.main):
                d.paste()
            ide_changed(self.vbe)

    def get_parent(self):
        return self.vbe.wrap(VBComponent, self.m)

    def get_vbe(self):
        return self.vbe


def _controls_under(c, deep):
    out = []
    for ch in reversed(c.children):             # (the newest first in the .frm: VB6's order is the oldest first)
        out.append(ch)
        if deep:
            out += _controls_under(ch, True)
    return out


class VBControls(Collection):
    TYPENAME = "VBControls"

    def __init__(self, vbe, container, m, all_=False):
        super().__init__(vbe)
        self.container, self.m, self.all = container, m, all_

    def items(self):
        return [self.vbe.wrap(VBControl, c, self.m) for c in _controls_under(self.container, self.all)]

    def name_of(self, it):
        return it.ctl.name

    def call_add(self, *args):
        """Add(ProgId, RelativeVBControl, fContainer): VB6 gives Type mismatch when the last two are left out
        (oracle evlog); the new control at the top left of the form or of its container"""
        from PyQt6.QtCore import QRect
        if len(args) < 2:
            raise AddInError(13, "Type mismatch")
        progid, rel = str(args[0]), args[1]
        container = bool(args[2]) if len(args) > 2 and args[2] is not None else False
        d = self.vbe.form_designer(self.m)
        if d is None:
            raise AddInError(E_INVALIDARG, "Invalid procedure call or argument")
        cls = progid[3:] if progid.lower().startswith("vb.") else progid
        item = None
        if isinstance(rel, VBControl) and container:
            item = d.items.get(rel.ctl)
        from .addinhost import api_change
        with api_change(self.vbe.main):
            c = d.place_new(cls, QRect(0, 0, 0, 0), item)
        if c is None:
            raise AddInError(711, f"Invalid class string: {progid}")
        ide_changed(self.vbe)
        return self.vbe.wrap(VBControl, c, self.m)

    def call_remove(self, ctl):
        d = self.vbe.form_designer(self.m)
        if not isinstance(ctl, VBControl) or d is None or ctl.ctl not in d.items:
            raise AddInError(-2147417848, "Method '~' of object '~' failed")
        from .addinhost import api_change
        with api_change(self.vbe.main):
            d.select_control(ctl.ctl)
            d.delete_selection()
        ide_changed(self.vbe)


class SelectedVBControls(Collection):
    TYPENAME = "SelectedVBControls"

    def __init__(self, vbe, root, m):
        super().__init__(vbe)
        self.root, self.m = root, m

    def items(self):
        d = getattr(self.vbe.main, "design_windows", {}).get(self.m)
        d = d.widget() if d is not None else None
        sel = [it.ctl for it in getattr(d, "selection", [])] if d is not None else []
        return [self.vbe.wrap(VBControl, c, self.m) for c in sel]

    def name_of(self, it):
        return it.ctl.name

    def call_clear(self):
        d = self.vbe.form_designer(self.m)
        if d is not None:
            d.select([])


class VBControl(VBObject):
    TYPENAME = "VBControl"

    def __init__(self, vbe, ctl, m):
        super().__init__(vbe)
        self.ctl, self.m = ctl, m

    def get_properties(self, *args):
        c = self.vbe.wrap(Properties, self.ctl, self.m)
        return c.call_item(args[0]) if args else c

    def get_progid(self):
        return self.ctl.cls

    def get_classname(self):
        return self.ctl.type_name

    def get_containedvbcontrols(self):
        return self.vbe.wrap(VBControls, self.ctl, self.m, False)

    def get_collection(self):
        return self.vbe.wrap(VBControls, self.ctl.parent or self.ctl, self.m, True)

    def get_controlobject(self):
        return NOTHING

    def get_container(self):
        par = self.ctl.parent
        if par is None or par.parent is None:
            return NOTHING
        return self.vbe.wrap(VBControl, par, self.m)

    def call_inselection(self):
        d = getattr(self.vbe.main, "design_windows", {}).get(self.m)
        d = d.widget() if d is not None else None
        return d is not None and any(it.ctl is self.ctl for it in getattr(d, "selection", []))

    get_inselection = call_inselection

    def let_inselection(self, v):
        d = self.vbe.form_designer(self.m)
        if d is None:
            return
        sel = [it for it in d.selection if it.ctl is not self.ctl]
        if bool(v) and self.ctl in d.items:
            sel.append(d.items[self.ctl])
        d.select(sel)

    def get_vbe(self):
        return self.vbe
