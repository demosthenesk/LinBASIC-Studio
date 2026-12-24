"""The add-ins of the user (phase 12.5): an add-in project of LinBASIC Studio (an ActiveX DLL with the Connect designer)
is made as a program; Make registers it (S["user_addins"]) and the Add-In Manager loads it: the IDE starts the program
and talks with it (runtime/addin.c: TCP on 127.0.0.1, a key, one message a line) - it calls the events of Connect
(OnConnection, OnDisconnection, OnStartupComplete ...), the add-in uses the objects of the IDE (vbide.py) and gets the
events of its command bar controls. VB6 loads the add-in as a COM DLL into its own process; here it is a process of
its own, without COM (decision of the user, 2026-11-27).

The protocol (as lbdbinfo -server writes values: e, m, n, s:, h:, i:, f:, d:, c:, t:, b:, y:, o:<id>[:<TypeName>]):
    the add-in:  K <key> | C <id> <M|G|L|S> <member> <arg>... (-> OK <value> | ER <n> <text>) | R <id>
    the IDE:     X connect <app> <mode> <inst> | X disconnect <mode> | X startup | X update | X shutdown |
                 X event <id> <event> <arg>... | X quit                (-> D <arg>... | ER <n> <text>)
"""
import os
import secrets
import sys
from contextlib import contextmanager

from PyQt6.QtCore import QObject, QProcess, QProcessEnvironment, QElapsedTimer, QCoreApplication, QEventLoop
from PyQt6.QtNetwork import QTcpServer, QHostAddress

from . import vbide
from .vbide import AddInError, NOTHING, VBObject, Out

# ext_ConnectMode, ext_DisconnectMode (AddInDesignerObjects)
CM_AFTERSTARTUP, CM_STARTUP, CM_EXTERNAL, CM_COMMANDLINE = 0, 1, 2, 3
DM_HOSTSHUTDOWN, DM_USERCLOSED = 0, 1
EMPTY = object()


def _esc(s):
    return s.replace("\\", "\\\\").replace("\t", "\\t").replace("\n", "\\n").replace("\r", "\\r")


def _unesc(s):
    out, i = [], 0
    while i < len(s):
        if s[i] == "\\" and i + 1 < len(s):
            out.append({"t": "\t", "n": "\n", "r": "\r"}.get(s[i + 1], s[i + 1]))
            i += 2
        else:
            out.append(s[i])
            i += 1
    return "".join(out)


# ---------------------------------------------------------------- the registry of the add-ins
def user_addins(main):
    return list(main.S["user_addins"] or [])


def com_addins(main, refresh=False):
    """the add-ins compiled by VB6 (COM DLLs) of the registry and VBADDIN.INI - Windows only (Phase 63, comaddins.py)"""
    if os.environ.get("LBSTUDIO_NO_COM_ADDINS") == "1" and getattr(main, "_com_addins", None) is None:
        return []                               # (the tests: none of the computer's add-ins)
    if refresh or getattr(main, "_com_addins", None) is None:
        from . import comaddins
        try:
            main._com_addins = comaddins.available()
        except Exception:                       # noqa: BLE001 - a registry that cannot be read: none
            main._com_addins = []
    return list(main._com_addins)


def all_addins(main):
    """the add-ins of the user (BASIC, Make of an add-in project) and the COM add-ins (Windows)"""
    return user_addins(main) + com_addins(main)


def register_addin(main, info):
    """Make of an add-in project: it goes into the Add-In Manager (again: its file and texts are updated, its Load
    Behavior kept)"""
    lst = user_addins(main)
    for a in lst:
        if a["progid"].lower() == info["progid"].lower():
            for k in ("exe", "vbp", "name", "description", "cmdsafe"):
                a[k] = info[k]
            break
    else:
        lst.append(info)
    main.S["user_addins"] = lst
    main.S.save()


def loaded_host(main, progid, managed=False):
    """the running add-in of that ProgID; managed: as the Add-In Manager sees it - a VB4-style add-in VB6 connected
    after its question is not "loaded" there (VB6 oracle DEV-63b ora63g)"""
    h = getattr(main, "addin_hosts", {}).get(progid.lower())
    if h is not None and managed and getattr(h, "vb4", False):
        return None
    return h if h is not None and h.running() else None


def vb4_question(main, info):
    """VB6's question for an add-in it cannot load as one (no IDTExtensibility - a VB4-style add-in, or not an add-in
    at all): "'<ProgID>' could not be loaded. Remove it from the list of available Add-Ins?" - "yes" | "no" (VB6 oracle
    DEV-63b ora63g; the tests replace this function)"""
    from PyQt6.QtWidgets import QMessageBox
    B = QMessageBox.StandardButton
    r = QMessageBox.warning(main, "LinBASIC Studio",
                            f"'{info['progid']}' could not be loaded.\n\nRemove it from the list of available Add-Ins?",
                            B.Yes | B.No, B.Yes)
    return "yes" if r == B.Yes else "no"


def _vb4_or_none(main, h, info):
    """an add-in without IDTExtensibility (Phase 63b, VB6 oracle DEV-63b ora63g, log-s5-vb6.txt): a VB4-style one
    (ConnectAddIn) is connected first as VB6 connects it - ConnectAddIn(VBIDE.Application) -, then VB6's question
    "could not be loaded. Remove it from the list?" - Yes: its line / key goes at once, the add-in stays connected for
    this session; No: it stays in the list. Not an add-in at all: the question, nothing loaded. None: an ordinary add-in;
    True: h is a VB4 add-in now; False: nothing loaded"""
    try:
        kind = (h.call("kind") or [""])[0]
    except AddInError:
        kind = "ext2"
    if kind not in ("vb4", "none"):
        return None
    if kind == "vb4":
        h.vb4 = True
        h.call("connect4", h.vbe.wrap(vbide.Application, main))
    if vb4_question(main, info) == "yes":
        from . import comaddins
        comaddins.remove(info)
        h.removed = True
        com_addins(main, refresh=True)
    return kind == "vb4"


def load_addin(main, progid, mode=CM_AFTERSTARTUP, update=True):
    """Loaded: the program of the add-in starts, then OnConnection. update False (the IDE's start): OnAddInsUpdate and
    the projects' events later, by startup_update - VB6 connects all the add-ins first (VB6 oracle DEV-63b: F's and E's
    OnConnection, a VB4 add-in's ConnectAddIn, then F's and E's OnAddInsUpdate)"""
    if loaded_host(main, progid) is not None:
        return loaded_host(main, progid)
    info = next((a for a in all_addins(main) if a["progid"].lower() == progid.lower()), None)
    if info is None:
        return None
    h = AddInHost(main, info)
    if not h.start():
        main.addin_error(info, h.error)
        return None
    if info.get("com"):
        try:
            h.hide_projects = mode in (CM_STARTUP, CM_COMMANDLINE)     # (VB6: no project yet - ActiveProject Nothing)
            v4 = _vb4_or_none(main, h, info)
            h.hide_projects = False
        except AddInError as e:
            main.addin_error(info, f"{e.description} ({e.number})")
            v4 = False
        if v4 is False:
            h.stop()
            return None
        if v4:
            if not hasattr(main, "addin_hosts"):
                main.addin_hosts = {}
            main.addin_hosts[progid.lower()] = h
            install_file_hook(main)             # (VB4's FileControl events, Phase 63c)
            h.snap = Snap() if mode in (CM_STARTUP, CM_COMMANDLINE) else Snap.of(main)
            return h
    if not hasattr(main, "addin_hosts"):
        main.addin_hosts = {}
    main.addin_hosts[progid.lower()] = h
    install_file_hook(main)
    if mode in (CM_STARTUP, CM_COMMANDLINE):
        # VB6 (oracle evlog): OnConnection before the projects are there (VBProjects.Count 0), OnAddInsUpdate, then
        # the events of the projects loading (ItemRenamed "", ItemAdded of each component, ItemAdded), then
        # OnStartupComplete (load_startup_addins)
        h.hide_projects = True
        h.snap = Snap()
    else:
        h.snap = Snap.of(main)
    try:
        h.connect(mode)
    except AddInError as e:
        main.addin_error(info, f"{e.description} ({e.number})")
    if mode in (CM_STARTUP, CM_COMMANDLINE) and update:
        startup_update(h)
    return h


def startup_update(h):
    """an add-in loaded on startup: OnAddInsUpdate, then the events of the projects loading (a VB4-style add-in:
    BeforeLoadFile / AfterNewProject of the project of the command line, after its ConnectAddIn - VB6 oracle DEV-63c)"""
    if getattr(h, "vb4", False):
        h.hide_projects = False
        sync(h)
        return
    try:
        if h.running():
            h.call("update")
    except AddInError as e:
        h.main.addin_error(h.info, f"{e.description} ({e.number})")
    h.hide_projects = False
    sync(h)


def run_external(main, progid):
    """a button of the Add-In Toolbar (phase 22.1): OnConnection with ext_cm_External - the add-in runs without being
    loaded in the Add-In Manager (VB6: the Addin template shows its form at once, it adds no command); another press:
    OnConnection again. It ends with the IDE (OnDisconnection with ext_dm_HostShutdown)"""
    key = "ext:" + progid.lower()
    if not hasattr(main, "addin_hosts"):
        main.addin_hosts = {}
    h = main.addin_hosts.get(key)
    if h is None or not h.running():
        info = next((a for a in all_addins(main) if a["progid"].lower() == progid.lower()), None)
        if info is None:
            return None
        h = AddInHost(main, info)
        if not h.start():
            main.addin_error(info, h.error)
            return None
        main.addin_hosts[key] = h
        install_file_hook(main)
        h.snap = Snap.of(main)
    try:
        h.connect(CM_EXTERNAL)
    except AddInError as e:
        main.addin_error(h.info, f"{e.description} ({e.number})")
    return h


def unload_addin(main, progid, mode=DM_USERCLOSED):
    """Unloaded: OnDisconnection, then the program ends"""
    unload_key(main, progid.lower(), mode)


def unload_key(main, key, mode=DM_USERCLOSED):
    """the program of an add-in under its key in main.addin_hosts (its ProgID, or "ext:" + it for the Add-In
    Toolbar)"""
    h = getattr(main, "addin_hosts", {}).pop(key, None)
    if h is None:
        return
    try:
        if h.running():
            h.call("disconnect", mode)
    except AddInError as e:
        main.addin_error(h.info, f"{e.description} ({e.number})")
    h.stop()


def load_behavior_text(loaded, startup, cmdline):
    """the column Load Behavior of the Add-In Manager (VB6 oracles 12.5/addinmgr-*: "Startup / Command Line",
    "Startup / Loaded", all three "ALL")"""
    if loaded and startup and cmdline:
        return "ALL"
    return " / ".join(t for t, on in (("Startup", startup), ("Loaded", loaded), ("Command Line", cmdline)) if on)


# ---------------------------------------------------------------- the events of the IDE for the add-ins
# VBProjectsEvents, VBComponentsEvents, ReferencesEvents, VBControlsEvents, SelectedVBControlsEvents: each add-in has a
# picture of the IDE as it last saw it (Snap); after a change (a member of an add-in, Project Explorer, a designer ...)
# the differences are its events, in the order VB6 gives them (VB6 oracle: oracles/12.5/evlog-vb6*.txt).
# FileControlEvents come from the writing of the files (vbmodel.FILE_HOOK) and from Add / Remove File.
def ide_projects(main):
    g = getattr(main, "group", None)
    if g is not None:
        return list(g.projects)
    p = getattr(main, "project", None)
    return [p] if p is not None else []


def selected_module(main):
    """the component selected in the Project Explorer (None: a project, a folder, nothing)"""
    from PyQt6.QtCore import Qt
    tree = getattr(main, "tree", None)
    try:
        it = tree.currentItem() if tree is not None else None
        m = it.data(0, Qt.ItemDataRole.UserRole) if it is not None else None
    except RuntimeError:                        # (the tree being rebuilt)
        return None
    return m if m is not None and hasattr(m, "kind") else None


def form_roots(main):
    """the open form designers: root control -> (module, designer)"""
    out = {}
    for m, sw in list(getattr(main, "design_windows", {}).items()):
        d = sw.widget() if sw is not None else None
        if d is not None and hasattr(d, "root") and hasattr(d, "place_new"):
            out[id(d.root)] = (m, d)
    return out


class Snap:
    """what an add-in saw of the IDE"""

    def __init__(self):
        self.projects = []                      # [project]
        self.pnames = {}                        # id(project) -> name
        self.comps = {}                         # id(project) -> [(module, name)]
        self.refs = {}                          # id(project) -> [Reference line]
        self.selected = None
        self.active = None
        self.ctls = {}                          # id(form root) -> [(control, name, index)]
        self.sel_ctls = {}                      # id(form root) -> [control]

    @classmethod
    def of(cls, main):
        s = cls()
        for p in ide_projects(main):
            s.projects.append(p)
            s.pnames[id(p)] = p.name
            s.comps[id(p)] = [(m, m.name) for m in p.modules]
            s.refs[id(p)] = project_refs(p)
        s.selected = selected_module(main)
        s.active = getattr(main, "project", None)
        for k, (m, d) in form_roots(main).items():
            s.ctls[k] = [(c, c.name, c.index) for c in d.root.walk() if c is not d.root]
            s.sel_ctls[k] = [it.ctl for it in getattr(d, "selection", [])]
        return s


def project_refs(p):
    return [v for k, v in (p.vbp.entries if p.vbp else []) if v is not None and k.strip() == "Reference"]


def _arg(h, a):
    """an argument of an event: ("c", module) a VBComponent, ("p", project), ("r", line), ("x", control, module)"""
    if isinstance(a, tuple) and a:
        k = a[0]
        if k == "c":
            return h.vbe.wrap(vbide.VBComponent, a[1])
        if k == "p":
            return h.vbe.wrap(vbide.VBProject, a[1])
        if k == "r":
            return h.vbe.wrap(vbide.Reference, a[1], "Reference")
        if k == "x":
            return h.vbe.wrap(vbide.VBControl, a[1], a[2])
    return a


def _sources(h, typename, project=None, root=None):
    """the event objects of this type the add-in took (Events.VBComponentsEvents(Nothing): all the projects)"""
    out = []
    for o in list(h.vbe._wrap.values()):
        if not isinstance(o, vbide.SourceEvents) or o.TYPENAME != typename:
            continue
        k = getattr(o, "_key", None)
        if root is not None:
            if k is not root:
                continue
        elif isinstance(k, vbide.VBProject) and project is not None and k.p is not project:
            continue
        out.append(o)
    return out


def fire(h, typename, name, project, *args, root=None):
    """an event for one add-in; the values the add-in gave back (ByRef Cancel ...)"""
    backs = []
    for src in _sources(h, typename, project, root):
        if not h.running():
            break
        try:
            backs.append(h.fire_event(src, name, *[_arg(h, a) for a in args]))
        except AddInError as e:
            h.main.addin_error(h.info, f"{e.description} ({e.number})")
    return backs


def hosts(main):
    return [h for h in list(getattr(main, "addin_hosts", {}).values()) if h.running()]


def fire_all(main, typename, name, project, *args, root=None):
    out = []
    for h in hosts(main):
        out += fire(h, typename, name, project, *args, root=root)
    return out


def sync(h):
    """the events of what changed since the add-in last saw the IDE"""
    if not h.running() or getattr(h, "syncing", False) or getattr(h, "hide_projects", False):
        return
    h.syncing = True
    try:
        for _ in range(4):                      # (its event procedures may change the IDE again)
            if not _sync_once(h):
                break
    finally:
        h.syncing = False


def _sync_once(h):
    main = h.main
    old = getattr(h, "snap", None) or Snap()
    new = Snap.of(main)
    h.snap = new
    changed = False
    projs = new.projects
    sel_done = getattr(h, "_sel_pre", False)    # (projects that went: done for all the add-ins at once - _gone_all)
    act_done = getattr(h, "_act_pre", False)
    h._sel_pre = h._act_pre = False
    # projects that went: ItemRemoved, the References, the new active one, the files closed (oracle evlog)
    for p in old.projects:
        if p in projs:
            continue
        changed = True
        sel_done = True                         # (VB6: no ItemSelected when a project goes)
        fire(h, "VBProjectsEvents", "ItemRemoved", None, ("p", p))
        for line in old.refs.get(id(p), []):
            fire(h, "ReferencesEvents", "ItemRemoved", p, ("r", line))
        if new.active is not None and new.active in old.projects and new.active is not old.active and not act_done:
            fire(h, "VBProjectsEvents", "ItemActivated", None, ("p", new.active))
            act_done = True
        for m, _ in reversed(old.comps.get(id(p), [])):
            if m.path and os.path.exists(m.path):
                fire(h, "FileControlEvents", "AfterCloseFile", p, ("p", p), vbide.file_type(m), m.path, bool(m.dirty))
        vb4_closed(h, p, [m for m, _ in old.comps.get(id(p), [])], before_vbp=True)
        if p.path:
            fire(h, "FileControlEvents", "AfterCloseFile", p, ("p", p), vbide.FT_PROJECT, p.path, bool(p.any_dirty()))
        vb4_closed(h, p, [], before_vbp=False)
    # projects that came: (opened from a file: ItemRenamed "") the components, ItemAdded
    for p in projs:
        if p in old.projects:
            continue
        changed = True
        if (p.path and os.path.exists(p.path)) or getattr(p, "template_path", None):
            # (a project of a template too: VB6 DEV-25 evlog-templates "PE renamed DataProject")
            fire(h, "VBProjectsEvents", "ItemRenamed", None, ("p", p), "")
        for m in p.modules:
            fire(h, "VBComponentsEvents", "ItemAdded", p, ("c", m))
        fire(h, "VBProjectsEvents", "ItemAdded", None, ("p", p))
        vb4_opened(h, p)
        if p is new.active:
            act_done = True                     # (a new project is the active one without ItemActivated)
        if new.selected is not None and new.selected in p.modules:
            sel_done = True                     # (nor ItemSelected for its component)
    for p in projs:
        if p not in old.projects:
            continue
        if old.pnames.get(id(p)) != p.name:
            changed = True
            fire(h, "VBProjectsEvents", "ItemRenamed", None, ("p", p), old.pnames.get(id(p), ""))
        before = old.comps.get(id(p), [])
        had = {id(m): n for m, n in before}
        for m, n in before:
            if m not in p.modules:
                changed = True
                fire(h, "VBComponentsEvents", "ItemRemoved", p, ("c", m))
        for m in p.modules:
            if id(m) not in had:
                changed = True
                # VB6: a code module is selected first, a form after its ItemAdded (oracle evlog)
                sel_first = m is new.selected and new.selected is not old.selected and not m.has_designer
                if sel_first:
                    fire(h, "VBComponentsEvents", "ItemSelected", p, ("c", m))
                    sel_done = True
                fire(h, "VBComponentsEvents", "ItemAdded", p, ("c", m))
            elif had[id(m)] != m.name:
                changed = True
                w = h.vbe._wrap.get((vbide.VBComponent, id(m)))
                if w is None or not w.pending:
                    fire(h, "VBComponentsEvents", "ItemRenamed", p, ("c", m), had[id(m)])
        old_refs = old.refs.get(id(p), [])
        cur = new.refs.get(id(p), [])
        for line in cur:
            if line not in old_refs:
                changed = True
                fire(h, "ReferencesEvents", "ItemAdded", p, ("r", line))
        for line in old_refs:
            if line not in cur:
                changed = True
                fire(h, "ReferencesEvents", "ItemRemoved", p, ("r", line))
    if new.selected is not None and new.selected is not old.selected and not sel_done:
        changed = True
        fire(h, "VBComponentsEvents", "ItemSelected", new.selected.project, ("c", new.selected))
    if new.active is not None and new.active is not old.active and old.active in projs and not act_done \
            and not getattr(h, "quiet_active", False):
        changed = True
        fire(h, "VBProjectsEvents", "ItemActivated", None, ("p", new.active))
    h.quiet_active = False
    # the controls of the forms the add-in watches
    roots = form_roots(main)
    for k, (m, d) in roots.items():
        root = d.root
        if not _sources(h, "VBControlsEvents", root=root) and not _sources(h, "SelectedVBControlsEvents", root=root):
            continue
        before = old.ctls.get(k)
        if before is None:
            continue
        cur = new.ctls.get(k, [])
        bids = {id(c): (n, i) for c, n, i in before}
        cids = {id(c) for c, _, _ in cur}
        for c, n, i in before:
            if id(c) not in cids:
                changed = True
                fire(h, "VBControlsEvents", "ItemRemoved", None, ("x", c, m), root=root)
        for c, n, i in cur:
            if id(c) not in bids:
                changed = True
                fire(h, "VBControlsEvents", "ItemAdded", None, ("x", c, m), root=root)
            elif bids[id(c)] != (n, i):
                changed = True
                on, oi = bids[id(c)]
                fire(h, "VBControlsEvents", "ItemRenamed", None, ("x", c, m), on, -1 if oi is None else oi, root=root)
        if not getattr(main, "_addin_api", 0):  # (VB6: no selection events for the members of an add-in)
            osel = old.sel_ctls.get(k, [])
            nsel = new.sel_ctls.get(k, [])
            for c in osel:
                if c not in nsel and id(c) in cids:
                    changed = True
                    fire(h, "SelectedVBControlsEvents", "ItemRemoved", None, ("x", c, m), root=root)
            for c in nsel:
                if c not in osel:
                    changed = True
                    fire(h, "SelectedVBControlsEvents", "ItemAdded", None, ("x", c, m), root=root)
    if changed:
        h.snap = Snap.of(main)
    return changed


def template_added(main, project, m, old_name, binfile):
    """Add Form ... > a template (mainwindow.add_template_file): its events in VB6's order (oracle DEV-25
    evlog-templates) - a class ItemRenamed from Class1 first, ItemAdded, AfterCloseFile of its .frx (type 10, dirty),
    ItemSelected; what the add-in saw is then the IDE as it is"""
    for h in hosts(main):
        if getattr(h, "syncing", False) or getattr(h, "hide_projects", False):
            continue
        old = getattr(h, "snap", None)
        if old is not None and m in [x for x, _ in old.comps.get(id(project), [])]:
            continue                            # (seen already)
        if old_name:
            fire(h, "VBComponentsEvents", "ItemRenamed", project, ("c", m), old_name)
        fire(h, "VBComponentsEvents", "ItemAdded", project, ("c", m))
        if binfile:
            fire(h, "FileControlEvents", "AfterCloseFile", project, ("p", project), 10, binfile, True)
        fire(h, "VBComponentsEvents", "ItemSelected", project, ("c", m))
        h.snap = Snap.of(main)


def hook_build_events(main):
    """VBBuildEvents of the add-ins as VB6 gives them (VB6 oracle DEV-63b ora63e, log-s7-vb6.txt): a run that starts
    (Start, Start With Full Compile) -> EnterRunMode, once - not after a break; the run that ends -> EnterDesignMode;
    BeginCompile only for File > Make (make_begin), with VBProject Nothing, before the Make dialog"""
    runner = getattr(main, "runner", None)
    if runner is None or getattr(main, "_addin_build_hooked", False):
        return
    main._addin_build_hooked = True
    last = {"st": getattr(runner, "state", "design")}

    def changed(st):
        prev, last["st"] = last["st"], st
        if st == "running" and prev in ("design", "compiling"):
            fire_all(main, "VBBuildEvents", "EnterRunMode", None)
        elif st == "design" and prev in ("running", "break"):
            fire_all(main, "VBBuildEvents", "EnterDesignMode", None)
    runner.state_changed.connect(changed)


def make_begin(main):
    """File > Make: BeginCompile (VBProject Nothing, as VB6 gives it) for the add-ins that took VBBuildEvents"""
    if getattr(main, "_addin_build_hooked", False):
        fire_all(main, "VBBuildEvents", "BeginCompile", None, NOTHING)


def _project_closed(holders, p, refs_of, mods, active=None, activated=None):
    """a project that went, for the add-ins that saw it, all at once: each one's ItemRemoved, its References' and the
    new active project's ItemActivated, then the files closed event by event across the add-ins (VB6 oracle DEV-63c
    ora63j: each add-in's AfterCloseFile of a file in turn, the VB4 add-in's AfterCloseFile of them all, then the .vbp's)"""
    for h in holders:
        fire(h, "VBProjectsEvents", "ItemRemoved", None, ("p", p))
        for line in refs_of(h):
            fire(h, "ReferencesEvents", "ItemRemoved", p, ("r", line))
        if active is not None and activated is not None and activated(h) and not getattr(h, "_act_pre", False):
            fire(h, "VBProjectsEvents", "ItemActivated", None, ("p", active))
            h._act_pre = True
        h._sel_pre = True                       # (VB6: no ItemSelected when a project goes)
    for m in reversed(mods):
        if m.path and os.path.exists(m.path):
            for h in holders:
                fire(h, "FileControlEvents", "AfterCloseFile", p, ("p", p), vbide.file_type(m), m.path, bool(m.dirty))
    for h in holders:
        vb4_closed(h, p, mods, before_vbp=True)
    if p.path:
        for h in holders:
            fire(h, "FileControlEvents", "AfterCloseFile", p, ("p", p), vbide.FT_PROJECT, p.path, bool(p.any_dirty()))
    for h in holders:
        vb4_closed(h, p, [], before_vbp=False)


def _gone_all(main):
    """the projects that went since the add-ins last saw the IDE (New Project, Open Project, Remove Project): their
    events for all the add-ins at once (_project_closed); the add-ins' pictures then without them"""
    hs = [h for h in hosts(main) if not getattr(h, "syncing", False) and not getattr(h, "hide_projects", False)
          and getattr(h, "snap", None) is not None]
    cur = ide_projects(main)
    gone = []
    for h in hs:
        for p in h.snap.projects:
            if p not in cur and p not in gone:
                gone.append(p)
    if not gone or getattr(main, "_addin_gone_busy", False):
        return
    active = getattr(main, "project", None)
    jobs = []
    for p in gone:                              # (out of the pictures first: an add-in that changes the IDE from its
        holders = [h for h in hs if p in h.snap.projects]          # event syncs again)
        mods = [m for m, _ in holders[0].snap.comps.get(id(p), [])]
        refs = {id(h): list(h.snap.refs.get(id(p), [])) for h in holders}
        wasact = {id(h): (active is not None and active in h.snap.projects and active is not h.snap.active)
                  for h in holders}
        for h in holders:
            sn = h.snap
            sn.projects = [x for x in sn.projects if x is not p]
            for d_ in (sn.pnames, sn.comps, sn.refs):
                d_.pop(id(p), None)
        jobs.append((p, holders, mods, refs, wasact))
    main._addin_gone_busy = True
    try:
        for p, holders, mods, refs, wasact in jobs:
            _project_closed(holders, p, lambda h, r=refs: r.get(id(h), []), mods,
                            active, lambda h, w=wasact: w.get(id(h), False))
    finally:
        main._addin_gone_busy = False


def sync_all(main):
    if getattr(main, "_addin_hold", 0) or getattr(main, "_addin_gone_busy", False):
        return                                  # (inside the closing events: the rest after them)
    _gone_all(main)
    for h in hosts(main):
        sync(h)


@contextmanager
def hold(main):
    """a change in steps: the events after the last one"""
    main._addin_hold = getattr(main, "_addin_hold", 0) + 1
    try:
        yield
    finally:
        main._addin_hold -= 1


def quiet_active(main):
    """the active project changed without ItemActivated (VB6: ActiveVBProject set by an add-in, a new project)"""
    for h in hosts(main):
        h.quiet_active = True


@contextmanager
def api_change(main):
    main._addin_api = getattr(main, "_addin_api", 0) + 1
    try:
        yield
    finally:
        main._addin_api -= 1


def file_event(main, name, project, *args):
    """a FileControlEvents event for every add-in; True when one of them cancelled it (Cancel / CancelDefault). Then its
    twin of VB4's FileControl for the VB4-style add-ins (VB6 oracle DEV-63c ora63j: right after the VB5/6 event, without
    the project - and AfterWriteFile, AfterAddFile, AfterRemoveFile without the file type)"""
    backs = fire_all(main, "FileControlEvents", name, project, ("p", project), *args)
    conv = VB4_FILE_ARGS.get(name)
    if conv is not None:
        backs += vb4_all(main, name, *conv(*args))
    return any(bool(b[-1]) for b in backs if b)


# ---------------------------------------------------------------- VB4's FileControl events (Phase 63c)
# VB6 fires them for a VB4-style add-in on the object it gave FileControl.ConnectEvents (lbaddinhost.exe calls its
# methods by name), each right after the VB5/6 FileControlEvents event it matches (VB6 oracle DEV-63c ora63j,
# logj-s2-vb6.txt); VB4's own: BeforeLoadFile (the .vbp, then its files, on opening a project; the file of Add File),
# DoGetAddFileName before the Add File dialog, DoGetOpenProjectName before the Open Project dialog, AfterNewProject
# (a project opened or new), AfterCloseFile with the project's files in one String() (and the .vbp's alone).
VB4_FILE_ARGS = {
    "DoGetNewFileName": lambda ft, new, old, cancel: (ft, new, old, cancel),
    "RequestChangeFileName": lambda ft, new, old, cancel: (ft, new, old, cancel),
    "RequestWriteFile": lambda fn, cancel: (fn, cancel),
    "AfterWriteFile": lambda ft, fn, result: (fn, result),
    "AfterChangeFileName": lambda ft, new, old: (ft, new, old),
    "AfterAddFile": lambda ft, fn: (fn,),
    "AfterRemoveFile": lambda ft, fn: (fn,),
}


def vb4_fire(h, name, *args):
    """a VB4 FileControl event for one VB4-style add-in; the values it gave back (ByRef Cancel ...) or None"""
    if not getattr(h, "vb4", False) or not h.running():
        return None
    try:
        return h.fire_event(h.vbe.wrap(vbide.FileControl, h.main), name, *args)
    except AddInError as e:
        h.main.addin_error(h.info, f"{e.description} ({e.number})")
        return None


def vb4_all(main, name, *args):
    return [b for b in (vb4_fire(h, name, *args) for h in hosts(main)) if b is not None]


def vb4_opened(h, p):
    """a project opened (or made): BeforeLoadFile of its .vbp, then of its files, AfterNewProject"""
    if not getattr(h, "vb4", False):
        return
    if p.path and os.path.exists(p.path):
        vb4_fire(h, "BeforeLoadFile", [p.path])
        files = [m.path for m in p.modules if m.path]
        if files:
            vb4_fire(h, "BeforeLoadFile", files)
    vb4_fire(h, "AfterNewProject", p.name)


def vb4_closed(h, p, mods, before_vbp):
    """a project closed: AfterCloseFile of its files (saved ones, in the project's order) - before the .vbp's VB5/6
    event - then of its .vbp"""
    if not getattr(h, "vb4", False):
        return
    if before_vbp:
        files = [m.path for m in mods if m.path and os.path.exists(m.path)]
        if files:
            vb4_fire(h, "AfterCloseFile", files)
    elif p.path:
        vb4_fire(h, "AfterCloseFile", [p.path])


def _file_hook(event, project, m, target):
    """vbmodel.FILE_HOOK: the writing of a file of a project (m None: the .vbp). before: the events before it (a file
    never written: DoGetNewFileName, RequestChangeFileName; RequestWriteFile) - False when an add-in cancelled it;
    after: AfterWriteFile (AfterChangeFileName for a new one)"""
    main = _HOOK_MAIN[0]
    if main is None or not hosts(main):
        return True
    ft = vbide.file_type(m) if m is not None else vbide.FT_PROJECT
    name = m.name if m is not None else project.name
    obj = m if m is not None else project
    old = getattr(obj, "_lb_old_path", None)    # (Save File As of a saved file: its old file - Phase 63c)
    if old:
        name = old
    if event == "before":
        obj = m if m is not None else project     # never written (a new one), even if a file of its name is there
        new = getattr(obj, "never_saved", False) or not os.path.exists(target)
        setattr(m if m is not None else project, "_lb_was_new", new)
        if new:
            if not getattr(obj, "_lb_getnew_done", False):     # (Save File As fired it before its dialog)
                file_event(main, "DoGetNewFileName", project, ft, name, name, False)
            obj._lb_getnew_done = False
            if file_event(main, "RequestChangeFileName", project, ft, target, name, False):
                return False
        return not file_event(main, "RequestWriteFile", project, target, False)
    if event == "after":
        file_event(main, "AfterWriteFile", project, ft, target, 0)
        if getattr(m if m is not None else project, "_lb_was_new", False):
            file_event(main, "AfterChangeFileName", project, ft, target, name)
        obj._lb_old_path = None
    return True


_HOOK_MAIN = [None]


def install_file_hook(main):
    from . import vbmodel
    _HOOK_MAIN[0] = main
    vbmodel.FILE_HOOK = _file_hook


def close_events(main):
    """the IDE closes (after OnBeginShutdown and its question): for each project ItemRemoved, its References, its
    files closed (VB6, oracle evlog-vb6-shutdown1)"""
    hs = hosts(main)
    for h in hs:
        if getattr(h, "snap", None) is None:
            h.snap = Snap.of(main)
    order = []
    for h in hs:
        for p in h.snap.projects:
            if p not in order:
                order.append(p)
    for p in order:                             # (all the add-ins at once, event by event - VB6 oracle DEV-63c ora63j)
        holders = [h for h in hs if p in h.snap.projects]
        _project_closed(holders, p, lambda h: h.snap.refs.get(id(p), []),
                        [m for m, _ in holders[0].snap.comps.get(id(p), [])])
    for h in hs:
        h.snap = Snap()


_QUIET = [0, False]


def _clipboard_quiet(step):
    """while an add-in works (an X call), the IDE's widgets do not react to the clipboard - QScintilla and Qt open it
    on each change, and an add-in compiled by VB6 that puts a picture there and takes it again at once (VB6's Wizard
    Manager: CopyFace, OpenClipboard, PasteFace) found it open by the IDE; their update comes after the call (Phase 63b)"""
    try:
        from PyQt6.QtWidgets import QApplication
        cb = QApplication.clipboard()
    except Exception:
        return
    if cb is None:
        return
    if step > 0:
        if _QUIET[0] == 0:
            _QUIET[1] = cb.signalsBlocked()
            cb.blockSignals(True)
        _QUIET[0] += 1
        return
    _QUIET[0] = max(0, _QUIET[0] - 1)
    if _QUIET[0] == 0:
        cb.blockSignals(_QUIET[1])
        if not _QUIET[1]:
            cb.dataChanged.emit()


# ---------------------------------------------------------------- one helper for the COM add-ins (Phase 63b)
class ComHelper(QObject):
    """runtime/<t>/lbaddinhost.exe --shared: all the add-ins compiled by VB6 of one bitness in one process, as VB6 has
    them all in its own - an add-in's AddIn.Object is seen by the others (VB6 oracle DEV-63b ora63e / ora63f). A control
    connection asks it for each add-in ("L <ProgID> <port> <key>"); the add-in then talks with its AddInHost over a
    connection of its own, as before. LBSTUDIO_ADDIN_ISOLATE=1: one process for each add-in (Phase 63's way)."""

    def __init__(self, main, exe):
        super().__init__(main)
        self.main, self.exe = main, exe
        self.proc = self.sock = None
        self.buf = b""
        self.hosts = []
        self.error = ""

    def running(self):
        return self.proc is not None and self.proc.state() != QProcess.ProcessState.NotRunning and self.sock is not None

    def start(self, timeout=15000):
        if not os.path.exists(self.exe):
            self.error = f"The file of the add-in host is not there: {self.exe}"
            return False
        server = QTcpServer(self)
        if not server.listen(QHostAddress(QHostAddress.SpecialAddress.LocalHost), 0):
            self.error = "can't listen for the add-in host"
            return False
        key = secrets.token_hex(16)
        env = QProcessEnvironment.systemEnvironment()
        env.insert("LBADDIN_PORT", str(server.serverPort()))
        env.insert("LBADDIN_KEY", key)
        p = QProcess(self)
        p.setProcessEnvironment(env)
        p.setWorkingDirectory(os.path.dirname(os.path.abspath(self.exe)))
        p.setProcessChannelMode(QProcess.ProcessChannelMode.ForwardedChannels)
        p.finished.connect(self._ended)
        self.proc = p
        p.start(self.exe, ["--shared"])
        if not p.waitForStarted(timeout):
            self.error = f"The add-in host did not start: {self.exe}"
            return False
        t = QElapsedTimer()
        t.start()
        while not server.hasPendingConnections():
            if p.state() == QProcess.ProcessState.NotRunning or t.elapsed() > timeout:
                self.error = "The add-in host did not connect to LinBASIC Studio"
                p.kill()
                return False
            server.waitForNewConnection(50)
        self.sock = server.nextPendingConnection()
        server.close()
        while b"\n" not in self.buf and t.elapsed() < timeout:
            if self.sock.bytesAvailable() == 0:
                self.sock.waitForReadyRead(50)
            self.buf += bytes(self.sock.readAll())
        line, _, self.buf = self.buf.partition(b"\n")
        if line.decode("utf-8", "replace").strip().split("\t") != ["K", key]:
            self.error = "The add-in host did not give the key"
            self.stop()
            return False
        self.sock.readyRead.connect(self._ready)
        return True

    def load(self, progid, port, key):
        """an add-in of its own connection: the AddInHost waits for it"""
        self.error = ""
        self.sock.write(("\t".join(_esc(str(f)) for f in ("L", progid, port, key)) + "\n").encode("utf-8"))
        self.sock.flush()

    def _ready(self):
        """its answers to L: D, or ER <n> <text> (the add-in's connection did not come)"""
        if self.sock is None:
            return
        self.buf += bytes(self.sock.readAll())
        while b"\n" in self.buf:
            line, _, self.buf = self.buf.partition(b"\n")
            f = [_unesc(x) for x in line.decode("utf-8", "replace").rstrip("\r").split("\t")]
            if f[0] == "ER":
                self.error = f[2] if len(f) > 2 else "error"

    def release(self, host):
        """an add-in ended; the process with the last one"""
        if host in self.hosts:
            self.hosts.remove(host)
        if not self.hosts:
            self.stop()

    def stop(self):
        if self.sock is not None and self.running():
            self.sock.write(b"Q\n")
            self.sock.flush()
        p = self.proc
        if p is not None and p.state() != QProcess.ProcessState.NotRunning:
            if not p.waitForFinished(3000):
                p.kill()
                p.waitForFinished(1000)
        if self.sock is not None:
            self.sock.close()
        self.sock = None
        helpers = getattr(self.main, "_com_helpers", {})
        for k, v in list(helpers.items()):
            if v is self:
                helpers.pop(k)

    def _ended(self, *_):
        for h in list(self.hosts):
            h._ended()
        self.hosts = []
        if self.sock is not None:
            self.sock.close()
            self.sock = None
        helpers = getattr(self.main, "_com_helpers", {})
        for k, v in list(helpers.items()):
            if v is self:
                helpers.pop(k)


def com_helper(main, exe):
    """the running shared helper of this lbaddinhost.exe (started now if it is not); None when it cannot start"""
    if not hasattr(main, "_com_helpers"):
        main._com_helpers = {}
    k = os.path.normcase(os.path.abspath(exe))
    h = main._com_helpers.get(k)
    if h is not None and h.running():
        return h
    h = ComHelper(main, exe)
    if not h.start():
        main._com_helper_error = h.error
        return None
    main._com_helpers[k] = h
    return h


# ---------------------------------------------------------------- the program of an add-in
class AddInHost(QObject):
    def __init__(self, main, info):
        super().__init__(main)
        self.main = main
        self.info = info
        self.error = ""
        self.proc = None
        self.sock = None
        self.buf = b""
        self.waiting = 0
        self.vbe = vbide.VBE(main, self)
        self.ids = {}                           # id(object) -> its id for the add-in
        self.objs = {}                          # id -> object
        self.next_id = 1
        self.controls = []                      # the command bar controls the add-in added (gone on unload)
        self.hide_projects = False
        self.snap = None
        self.syncing = False
        self.quiet_active = False
        self.helper = None                      # (an add-in compiled by VB6 in the shared helper: ComHelper)
        self.vb4 = False                        # (a VB4-style add-in: ConnectAddIn, Phase 63b)

    # ------------------------------------------------------------ the process
    def running(self):
        if self.helper is not None:
            return self.sock is not None and self.helper.running()
        return self.proc is not None and self.proc.state() != QProcess.ProcessState.NotRunning and self.sock is not None

    def pid(self):
        p = self.helper.proc if self.helper is not None else self.proc
        return int(p.processId()) if p is not None else 0

    def _start_shared(self, exe, timeout):
        """an add-in compiled by VB6: its connection from the shared helper of its bitness (Phase 63b)"""
        helper = com_helper(self.main, exe)
        if helper is None:
            self.error = getattr(self.main, "_com_helper_error", "") or "The add-in host did not start"
            return False
        self.server = QTcpServer(self)
        if not self.server.listen(QHostAddress(QHostAddress.SpecialAddress.LocalHost), 0):
            self.error = "can't listen for the add-in"
            return False
        key = secrets.token_hex(16)
        helper.load(self.info.get("progid", ""), str(self.server.serverPort()), key)
        t = QElapsedTimer()
        t.start()
        while not self.server.hasPendingConnections():
            QCoreApplication.processEvents(QEventLoop.ProcessEventsFlag.ExcludeUserInputEvents)
            if not helper.running() or helper.error or t.elapsed() > timeout:
                self.error = helper.error or "The add-in did not connect to LinBASIC Studio"
                self.server.close()
                return False
            self.server.waitForNewConnection(50)
        self.sock = self.server.nextPendingConnection()
        self.server.close()
        self.helper = helper
        line = self._read_line(timeout)
        if line is None or line != ["K", key]:
            self.error = "The add-in did not give the key"
            self.stop()
            return False
        helper.hosts.append(self)
        self.sock.readyRead.connect(self._ready)
        return True

    def start(self, timeout=15000):
        exe = self.info.get("exe", "")
        if not exe or not os.path.exists(exe):
            self.error = f"The file of the add-in is not there: {exe}"
            return False
        if self.info.get("com") and os.environ.get("LBSTUDIO_ADDIN_ISOLATE") != "1":
            return self._start_shared(exe, timeout)
        self.server = QTcpServer(self)
        if not self.server.listen(QHostAddress(QHostAddress.SpecialAddress.LocalHost), 0):
            self.error = "can't listen for the add-in"
            return False
        key = secrets.token_hex(16)
        env = QProcessEnvironment.systemEnvironment()
        env.insert("LBADDIN_PORT", str(self.server.serverPort()))
        env.insert("LBADDIN_KEY", key)
        env.insert("VBRT_APP_PATH", os.path.dirname(os.path.abspath(exe)))
        # (an add-in compiled by VB6: the COM helper, runtime/<t>/lbaddinhost.exe, with its ProgID - Phase 63)
        p = QProcess(self)
        p.setProcessEnvironment(env)
        p.setWorkingDirectory(os.path.dirname(os.path.abspath(exe)))
        p.setProcessChannelMode(QProcess.ProcessChannelMode.ForwardedChannels)
        p.finished.connect(self._ended)
        self.proc = p
        p.start(exe, [str(a) for a in self.info.get("args", [])])
        if not p.waitForStarted(timeout):
            self.error = f"The add-in did not start: {exe}"
            return False
        t = QElapsedTimer()
        t.start()
        while not self.server.hasPendingConnections():
            if p.state() == QProcess.ProcessState.NotRunning or t.elapsed() > timeout:
                self.error = "The add-in did not connect to LinBASIC Studio"
                p.kill()
                return False
            self.server.waitForNewConnection(50)
        self.sock = self.server.nextPendingConnection()
        self.server.close()
        line = self._read_line(timeout)
        if line is None or line != ["K", key]:
            self.error = "The add-in did not give the key"
            self.stop()
            return False
        self.sock.readyRead.connect(self._ready)
        return True

    def drop_tool_windows(self):
        """the dockable windows of its user documents (CreateToolWindow) go with the add-in"""
        for d in list(getattr(self, "tool_windows", [])):
            try:
                vbide.save_tool_place(self.main, d)     # (its place for the next time, as VB6 keeps it)
                self.main.removeDockWidget(d)
                d.deleteLater()
            except RuntimeError:
                pass
        self.tool_windows = []

    def stop(self):
        for c in list(self.controls):           # (an add-in that did not delete its commands: they go with it)
            try:
                c.bar.w.removeAction(c.a)
            except RuntimeError:
                pass
        self.controls = []
        self.drop_tool_windows()
        if self.vb4:
            # (VB6: a VB4-style add-in is not "loaded" for the Add-In Manager - its line written 0 when VB6 closes, and
            # its DisconnectAddIn is not called; oracle DEV-63b ora63g)
            self.drop_vb4_menus()
            if not getattr(self, "removed", False):
                from . import comaddins
                comaddins.set_behavior(self.info, False, False, False)
        if self.helper is not None:
            if self.sock is not None and self.running():
                self._send(["X", "quit"])
                self.sock.flush()
                t = QElapsedTimer()
                t.start()
                while self.sock is not None and self.sock.state() != self.sock.SocketState.UnconnectedState \
                        and t.elapsed() < 3000:
                    self.sock.waitForDisconnected(50)
            if self.sock is not None:
                self.sock.close()
            self.sock = None
            helper, self.helper = self.helper, None
            helper.release(self)
            return
        p = self.proc
        if p is not None and p.state() != QProcess.ProcessState.NotRunning:
            if not p.waitForFinished(3000):
                p.kill()
                p.waitForFinished(1000)
        if self.sock is not None:
            self.sock.close()
        self.sock = None

    def _ended(self, *_):
        hosts = getattr(self.main, "addin_hosts", {})
        for k, h in list(hosts.items()):
            if h is self:
                hosts.pop(k)
        if self.sock is not None:
            self.sock.close()
            self.sock = None
        for c in list(self.controls):
            try:
                c.bar.w.removeAction(c.a)
            except RuntimeError:
                pass
        self.controls = []
        self.drop_tool_windows()

    # ------------------------------------------------------------ the lines
    def _send(self, fields):
        if self.sock is None:
            return
        self.sock.write(("\t".join(_esc(str(f)) for f in fields) + "\n").encode("utf-8"))
        self.sock.flush()

    def _take_line(self):
        if b"\n" not in self.buf:
            return None
        line, self.buf = self.buf.split(b"\n", 1)
        return [_unesc(f) for f in line.decode("utf-8", "replace").rstrip("\r").split("\t")]

    def _read_line(self, timeout=60000):
        t = QElapsedTimer()
        t.start()
        while True:
            ln = self._take_line()
            if ln is not None:
                return ln
            if self.sock is None or (self.proc is not None and self.proc.state() == QProcess.ProcessState.NotRunning
                                     and self.sock.bytesAvailable() == 0):
                return None
            if self.sock.bytesAvailable() == 0:
                self.sock.waitForReadyRead(20)
                QCoreApplication.processEvents(QEventLoop.ProcessEventsFlag.ExcludeUserInputEvents)
                if self.sock is None:           # (the add-in's program ended meanwhile: _ended)
                    return None
            self.buf += bytes(self.sock.readAll())
            if timeout and t.elapsed() > timeout and self.sock.bytesAvailable() == 0 and b"\n" not in self.buf:
                return None

    def _ready(self):
        """what the add-in asks by itself (its forms: a click on its button uses the IDE)"""
        if self.waiting or self.sock is None:
            return
        self.buf += bytes(self.sock.readAll())
        while True:
            ln = self._take_line()
            if ln is None:
                return
            self._request(ln)

    # ------------------------------------------------------------ values
    def ref(self, o):
        k = id(o)
        i = self.ids.get(k)
        if i is None or self.objs.get(i) is not o:
            i = self.next_id
            self.next_id += 1
            self.ids[k] = i
            self.objs[i] = o
        return i

    def enc(self, v):
        if v is EMPTY or v is None:
            return "e"
        if v is NOTHING:
            return "o:0"
        if isinstance(v, VBObject):
            return f"o:{self.ref(v)}:{v.typename()}"
        if isinstance(v, bool):
            return "b:1" if v else "b:0"
        if isinstance(v, vbide.Short):          # (an Integer: VT_I2)
            return f"h:{int(v)}"
        if isinstance(v, int):
            return f"i:{v}" if -2 ** 31 <= v < 2 ** 31 else f"d:{v}"
        if isinstance(v, float):
            return f"d:{v!r}"
        if isinstance(v, (list, tuple)):        # a String() (VB4's FileControl events, Phase 63c)
            return f"a:{len(v)}" + "".join("\x1f" + str(x) for x in v)
        return "s:" + str(v)

    def dec(self, a):
        k, _, v = a.partition(":")
        if k == "e" or k == "m":
            return None if k == "m" else EMPTY
        if k == "n":
            return None
        if k == "s":
            return v
        if k == "z":                            # (a NULL BSTR: vbNullString, a String never set)
            return vbide.NULL_BSTR
        if k in ("h", "i", "y"):
            return int(v)
        if k in ("f", "d", "c", "t"):
            return float(v)
        if k == "b":
            return v == "1"
        if k == "o":
            i = int(v.split(":")[0] or 0)
            return self.objs.get(i, NOTHING) if i else NOTHING
        return EMPTY

    # ------------------------------------------------------------ the add-in uses the IDE
    def _request(self, f):
        if f[0] == "R" and len(f) > 1:
            i = int(f[1] or 0)
            o = self.objs.pop(i, None)
            if o is not None and self.ids.get(id(o)) == i:
                self.ids.pop(id(o), None)
            return
        if f[0] != "C" or len(f) < 4:
            return
        o = self.objs.get(int(f[1] or 0))
        kind, name = f[2], f[3].lower()
        args = [self.dec(a) for a in f[4:]]
        args = [a for a in args] if args else []
        while args and args[-1] is None:        # (arguments left out at the end)
            args.pop()
        args = [None if a is EMPTY else a for a in args]
        try:
            if o is None:
                raise AddInError(91, "Object variable or With block variable not set")
            r = self.member(o, kind, name or "item", args)
            sync_all(self.main)                 # (the events of the change come before the answer, as in VB6)
            if isinstance(r, Out):              # ByRef arguments back: the fields after the value ("-" unchanged)
                n = max(r.back) + 1 if r.back else 0
                self._send(["OK", self.enc(r.value)] + [self.enc(r.back[i]) if i in r.back else "-" for i in range(n)])
            else:
                self._send(["OK", self.enc(r)])
        except AddInError as e:
            self._send(["ER", e.number, e.description])
        except (TypeError, ValueError) as e:
            self._send(["ER", 5, f"Invalid procedure call or argument ({e})"])
        except Exception as e:                  # noqa: BLE001 - the IDE goes on; the add-in gets an error
            self._send(["ER", 440, f"Automation error ({e})"])

    def member(self, o, kind, name, args):
        if kind in ("L", "S"):
            fn = getattr(o, "let_" + name, None)
        elif kind == "G":
            fn = getattr(o, "get_" + name, None) or (getattr(o, "call_" + name, None) if args else None)
        else:
            fn = getattr(o, "call_" + name, None) or getattr(o, "get_" + name, None)
        if fn is None:
            raise AddInError(438, "Object doesn't support this property or method")
        return fn(*args)

    # ------------------------------------------------------------ the IDE calls the add-in
    def call(self, op, *args, raw=None):
        """X <op> <args>: the add-in does it (its event procedures may use the IDE meanwhile); its arguments after it.
        raw: fields already written (the object and the name of an event)"""
        if self.sock is None:
            raise AddInError(440, "The add-in is not running")
        if sys.platform == "win32" and self.pid():
            # (Windows: the add-in's program may bring its own windows to the front - the dialogs of an add-in
            # compiled by VB6 in lbaddinhost.exe, which would open behind the IDE otherwise)
            try:
                import ctypes
                ctypes.windll.user32.AllowSetForegroundWindow(self.pid())
            except Exception:
                pass
        self._send(["X", op] + list(raw or []) + [self.enc(a) for a in args])
        self.waiting += 1
        _clipboard_quiet(+1)
        try:
            while True:
                ln = self._read_line(0)
                if ln is None:
                    raise AddInError(440, "The add-in ended")
                if ln[0] == "D":
                    return [self.dec(a) for a in ln[1:]]
                if ln[0] == "ER":
                    raise AddInError(int(ln[1]) if len(ln) > 1 and ln[1].lstrip("-").isdigit() else 5,
                                     ln[2] if len(ln) > 2 else "")
                self._request(ln)
        finally:
            self.waiting -= 1
            _clipboard_quiet(-1)

    def connect(self, mode):
        inst = vbide.AddIn(self.vbe, self.main, self.info["progid"])
        self.call("connect", self.vbe, mode, inst)

    def fire_event(self, src, name, *args):
        return self.call("event", *args, raw=[str(self.ref(src)), name])

    def control_clicked(self, ctl):
        """a command bar control of the add-in: the Click of its CommandBarEvents (handled, CancelDefault)"""
        for e in list(self.vbe.get_events().bar_events):
            if e.ctl is ctl:
                try:
                    self.fire_event(e, "Click", ctl, False, False)
                except AddInError as er:
                    self.main.addin_error(self.info, f"{er.description} ({er.number})")

    def control_added(self, ctl):
        self.controls.append(ctl)

    def drop_vb4_menus(self):
        """the menu lines a VB4-style add-in added to the Add-Ins menu (AddInMenu.MenuItems) go with it"""
        for a in list(getattr(self, "vb4_actions", [])):
            try:
                a.parent_menu.removeAction(a.action)
            except (RuntimeError, AttributeError):
                pass
        self.vb4_actions = []

    def menu_clicked(self, line):
        """a menu line of a VB4-style add-in: AfterClick of the objects connected to it (ConnectEvents)"""
        try:
            self.fire_event(line, "AfterClick")
        except AddInError as er:
            self.main.addin_error(self.info, f"{er.description} ({er.number})")

    def control_deleted(self, ctl):
        if ctl in self.controls:
            self.controls.remove(ctl)
