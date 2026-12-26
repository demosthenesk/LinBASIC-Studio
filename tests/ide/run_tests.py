#!/usr/bin/env python3
"""Tests of the IDE of LinBASIC Studio (phase 4.3): what the user does with the menus and the windows,
checked in the files the IDE writes and in the program it runs.

    t_resize   a control placed in the designer is sized with the mouse (one drag, many moves)
    t_types    New Project of each type (Standard EXE, ActiveX EXE / DLL / Control), Instancing, Make
    t_uctl     a user control: its designer, the Toolbox, placed on a form, its properties, F5
    t_group    a project group: Add Project, References, Save Project Group, F5, open again
    t_refs15   Project > References (phase 15.1): a type library of the user (VB6_REA), MISSING:, the folders of the
               project, IntelliSense, F5 with its constants and types
    t_dsr      Add Data Environment / Add Data Report: a connection and a hierarchy of commands (the
               fields from the database), the report's sections from it (Retrieve Structure), its
               controls, the code window's objects, Save (the .dsr / .dsx as VB6 writes them), F5
    t_refactor Definition, Find References, Rename Symbol (a variable, a procedure, a control with its
               event procedures, a class with its WithEvents variable, a module), Extract Procedure, F5
    t_ondemand Compile On Demand: a procedure with a compile error stops the run only when it is called
    t_dsr2     a command with parameters (from the ? of its SQL), fields dragged from the Data Environment
               onto the report, the events of a control of a component in the code window, F5
    t_dbgrid   a DBGrid and a DBList on two Data controls (phase 7.6): the properties of the grid in its
               OleObjectBlob, its columns (the Columns dialog), DataSource / RowSource in the Bindings of the
               .frx, Save, F5
    t_dfmt     the DataFormat of two TextBoxes (phase 7.7): the Format page (Number, Boolean), BeginProperty
               DataFormat in the .frm, the page opened again on it, F5 (the DataFormat of the controls)
    t_dgcols   a DataGrid and a DataList on an ADO Data control (phase 7.7): the columns of the design of the grid
               with their DataFormat (the Columns dialog), DataSource in the Bindings of the .frx (dispid 42), the
               DataFormat of the DataList (an .ocx: the block with the CLSID), Save, F5
    t_coolbar  a CoolBar (phase 7.4): placed on the form (Align Top), a TextBox in it, its bands (the Bands dialog):
               the child of a band laid out as the runtime does it, the flat properties of the bands in the .frm, F5
    t_rdc      a RemoteData control (phase 7.8) and a TextBox bound to it: its properties in the .frm as the VB6 IDE
               writes them (RecordsetType, RecordSource ...), F5 over the SQLite ODBC driver (when it is installed)
    t_objbrowser  the Object Browser (phase 8.1): libraries, classes, members, the details as VB6 shows them,
               Search, the project's members, View Definition, Definition on MsgBox, Go Back / Forward
    t_marks_lbw  the bookmarks and the breakpoints kept in <project>.lbw (MR): save, open again, a file changed outside
               the IDE, a project closed without saving its code, Clear All, a project group
    t_appicon47  the icon of LinBASIC Studio (phase 47): every size, transparent, the About box, the tools on their
               own, packaging/make-icons.py --check
    t_diskwatch  files changed outside the IDE (MR, Discord): Reload / Ignore, Reload All, deleted, the .vbp
    t_paths_mr the full path of References / Components with Copy, Selected Items Only, Open Containing Folder
    t_lickey   a licensed control: its runtime licence key in a program of Windows (MR, ButtonPlus)
    t_ec49     Edit and Continue in a project group (phase 49): the DLL's code in break mode
    t_ec49c    Edit and Continue in the Run of an ActiveX DLL (phase 49): the program that calls it
    t_ec46     Edit and Continue (phase 46): a change in break mode goes on in the program (F5, Set Next
               Statement in the changed procedure), a Public declaration asks to reset (Cancel: the code back)
    t_debug82  the debugger of phase 8.2: Set Next Statement (Ctrl+F9; a line of another procedure is refused),
               Add Watch with its Context and Watch Type (Break When Value Is True), a watch out of its context,
               Disable All Breakpoints, Error Trapping (Toggle > Break on All Errors), Alt+F5 at an error,
               Edit and Continue (an edit in break mode resets the project)
    t_editor83 the code window of phase 8.3: Comment Block / Uncomment Block and Add Procedure as the VB6 IDE wrote
               them (VB6 oracle DEV-8/ed1, five stages), one undo for each, the Add Procedure dialog and its messages,
               Edit > Bookmarks across the modules, the Edit toolbar
    t_procattr83  Tools > Procedure Attributes (phase 8.3): the dialog on a class (what is on for a Sub and for a
               Property), Procedure ID, Hide this member, User Interface Default, Property Category, Data Binding, the
               Attribute lines as the VB6 IDE wrote them (VB6 oracle DEV-8/ed2), read back, a standard module
    t_print83  File > Print (phase 8.3): the pages as the VB6 IDE printed them (VB6 oracle DEV-8/pr1, through the XPS
               writer): "<module> - <page>" and an empty line on every page, 79 lines on A4, Current Project in the
               order of the project, Form As Text, Form Image, Selection; the Print dialog; a PDF of 5 pages
    t_projprops85  Project > Properties (phase 8.5): the five pages, what is on for each Project Type, the .vbp lines as
               the VB6 IDE wrote them (VB6 oracle DEV-8/pp1: General, Make, Compile, Advanced Optimizations, Component,
               Debugging, Version Compatibility and its message, a new Project Type and "Start Mode has been changed";
               and Make > Windows Program, GUI / Console: [LinBASIC] Subsystem=Console, phase 20.11)
    t_formdesign84  the form designer (phase 8.4): Horizontal / Vertical Spacing, Size to Grid, Lock Controls, the arrow
               keys, the tab order, the Form Layout window, the grid of Tools > Options, the .frm as the VB6 IDE wrote it
               at each step (VB6 oracle DEV-8/fd1)
    t_drep     a DataRepeater (phase 7.5): its properties, RepeatedControlName and RepeaterBindings set in the Properties
               window; the .frm as the VB6 IDE wrote the same control (VB6 oracle f_drep3), the .vbp

    t_customize12 View > Toolbars > Customize... (phase 12.2): the commands, the bars and menus of the user
    t_addin125 the add-ins of the user (phase 12.5): the Addin template, Make, the Add-In Manager, its command and form;
               EvLog (VBIDE: projects, components, code modules, designers, references, command bars and their events)
               with its log as VB6 wrote it (VB6 oracle DEV-12/evlog)
    t_ppages11 the property pages of the ActiveX controls (phase 11): (Custom), Shift+F4, the tabs and the layout of VB6
               (VB6 oracle DEV-11/ppcap), General / Color / Font set on Apply, the .frm

    t_wless29  the Windowless Controls (MSWLESS.OCX, phase 29): forms VB6 wrote opened and written again byte for byte
               (VB6 oracles DEV-29 w0 ... w0d), the Toolbox defaults, the Properties window, the List page

    t_ucdesign21  the user controls of the project drawn by their own code in the form designer (issue #5): the events
               and Ambient.UserMode False as VB6's designer runs them (VB6 oracle DEV-21/ucdes), the picture its Paint
               draws, a property changed in the Properties window drawn again without compiling the project again

    t_persist24   Persistable classes (phase 24): the Properties window of a class as VB6's, Persistable in the .cls; the
                  objects a user control makes in the designer written into the .frm (BeginProperty P {CLSID}), read back

    t_templates25  the templates of New Project / Add Project / Add Form ... (phase 25): VB6's lists and tabs, Don't show,
                  Options > Environment, each template added, compiled and run, the project templates

    t_api94    the API Viewer (phase 9.4): Add-Ins > API Viewer, the lists, Add, Declare Scope, Line Item, Remove,
               Copy, Insert into a module, Convert Text to Database, Load Last File, F5 with the inserted code

    t_spy45 / t_testcont45 / t_errlook45 / t_imgedit45  the tools of the Visual Studio 6 CD (phase 45): the Spy, the
               ActiveX Control Test Container, Error Lookup, the Image Editor of the Resource Editor

    t_vcm60 / t_vmod60  the Visual Component Manager and the Visual Modeler (Phase 60): the repository, Publish, Find, Add to
               project; reverse engineering, the Class Wizard, the code as VB6's Visual Modeler generates it (VB-TESTS/DEV-60)

    t_comaddin63 / t_comaddin63w  the add-ins compiled by VB6 (Phase 63): VBADDIN.INI, the Add-In Manager with COM add-ins,
               the tables of runtime/lbaddinhost.c; on Windows the oracle add-ins (comaddin63/) in lbaddinhost.exe, their
               logs as VB6 wrote them (VB-TESTS/DEV-63); t_members63 the members and attributes VB6's Class Builder
               reads and writes (VBComponent, Member; VB6 oracle ora63d); t_msaddins63w VB6's own add-ins (Windows)
    t_codemodule63b / t_addins63b / t_comaddin63bw  Phase 63b: CodeModule without the member Attribute lines (VB6's
               lines, the attributes following their member); VB4's add-in objects, PasteFace / CopyFace, the tool
               windows' places, VBBuildEvents; on Windows the oracle add-ins of comaddin63b/ in one shared
               lbaddinhost.exe (AddIn.Object across add-ins, a VB4-style add-in) - their logs as VB6 wrote them (DEV-63b)
    t_codewin63c  Phase 63c: the code window hides the member Attribute lines as VB6's (the line map: breakpoints,
               bookmarks, compile errors, the debugger, a code pane, Add Procedure) and edits move them as VB6's code
               window does (VB6 oracle DEV-63c cw1: codewin63c/vb6)
    t_vb4tpl63c  Phase 63c: VB4's FileControl events of the IDE's flows (VB6's log: vb4tpl63c/logj-vb6.txt) and VB4's
               ProjectTemplate / FormTemplate / ControlTemplate (VB6 oracle DEV-63c ora63j: vb4tpl63c/ora63j, built
               by VB6 on the VM only)
    t_dispid63c  Phase 63c: Member.StandardMethod numbered as VB6 (together, lazily - VB6 oracle DEV-63b ora63i)
    t_vb4ev63cw  Phase 63c (Windows): the oracle add-in LbOra63J (VB4-style Connector + Connect) in lbaddinhost.exe
               through VB6's steps - its log as VB6 wrote it (vb4tpl63c/logj-vb6.txt)
    t_cmdbars3p  third-party add-ins: VB6's Ids of the IDE's commands, FindControl (CommandBars, Recursive), FaceId,
               ActiveWindow / ActiveCodePane without Qt's activation, labels kept at column 1 by InsertLines /
               ReplaceLine as VB6 (VB6 oracles DEV-ADDINS orak, oral), the code window and the mouse wheel
    t_smartind3pw  third-party add-ins (Windows, when Smart Indenter for VB6 is installed): its commands where VB6
               puts them, Indent Project -> VB6's text (thirdparty/vb6-indented), Undo Indenting

    python3 tests/ide/run_tests.py [names...]
"""
import faulthandler
import os
import shutil
import sys
import tempfile
import time
import traceback

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "ide"))
os.environ.setdefault("QT_QPA_PLATFORM", "windows" if os.name == "nt" else "offscreen")   # the programs F5 runs: the Qt of the runtime
os.environ.setdefault("LBSTUDIO_NO_COM_ADDINS", "1")  # (Windows: not the add-ins of the computer's registry; Phase 63)
work = os.path.join(HERE, "work")
shutil.rmtree(work, ignore_errors=True)
os.makedirs(os.path.join(work, ".xdg"), mode=0o700)
os.environ["XDG_RUNTIME_DIR"] = os.path.join(work, ".xdg")
os.environ["LBVC_REGISTRY"] = os.path.join(work, "components.json")     # not the user's
os.environ["LBSTUDIO_NO_UCDESIGN"] = "1"        # (no programs made in the background for the user controls: t_ucdesign21)

from lbstudio import paths, settings  # noqa: E402

paths.set_config_dir(os.path.join(work, "config"))
paths.ensure_user_files()
settings.init()
settings.S["codepage"] = "cp1252"

from PyQt6.QtCore import QRect, QPoint, Qt  # noqa: E402
from PyQt6.QtTest import QTest  # noqa: E402
from PyQt6.QtWidgets import QApplication, QFileDialog, QMessageBox, QToolBar  # noqa: E402
from PyQt6.Qsci import QsciScintilla as S  # noqa: E402

from lbstudio.app import share_gl  # noqa: E402
share_gl()                                      # (the DHTML Page designer's Qt WebEngine, t_dhtml61)
app = QApplication(sys.argv[:1])
QMessageBox.information = lambda *a, **k: None
QMessageBox.warning = lambda *a, **k: None

from lbstudio.mainwindow import MainWindow  # noqa: E402
from lbstudio import filewatch as _FW  # noqa: E402


def _unexpected_ask(kind, path, dirty, many):
    """a file changed outside the IDE where a test did not mean it: said in the log, never a dialog (it would wait)"""
    print(f"UNEXPECTED file question: {kind} {path} dirty={dirty}", flush=True)
    return "no"


_FW.ASK = _unexpected_ask
from lbstudio import vbprops as V  # noqa: E402


def saves(*files):
    """the answers of the Save As dialogs, in the order the IDE asks"""
    it = iter(files)
    QFileDialog.getSaveFileName = lambda *a, **k: (next(it), "")


def wait(w, seconds=60):
    """until F5 or Make is over"""
    t0 = time.time()
    while time.time() - t0 < seconds:
        app.processEvents()
        time.sleep(0.03)
        if w.runner.state == "design" and time.time() - t0 > 0.3:
            return
    raise AssertionError("the program did not end")


def done(w):
    for q in (w.group.projects if w.group else [w.project]):
        q.dirty = False
        for m in q.modules:
            m.dirty = False
    if w.group:
        w.group.dirty = False
    w.close()


def code(w, m, text):
    """the code of a module, typed in its code window"""
    w.open_code(m).editor.setText(text)


def t_resize(d):
    w = MainWindow()
    w.show()
    f = w.current_designer()
    c = f.place_new("CommandButton", QRect(20, 20, 80, 30), None)
    app.processEvents()
    item = f.items[c]
    r0 = item.rect_twips()
    surf = item.parentWidget()
    h = next(x for x in surf.handles if x.pos_name == "e")
    p0 = h.pos() + QPoint(3, 3)
    QTest.mousePress(h, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, QPoint(3, 3))
    from PyQt6.QtGui import QMouseEvent
    from PyQt6.QtCore import QEvent, QPointF
    for i in range(1, 11):                          # the mouse moves on; the same handle has it
        lp = QPointF(p0 + QPoint(i * 4, 0) - h.pos())
        QApplication.sendEvent(h, QMouseEvent(QEvent.Type.MouseMove, lp, QPointF(h.mapToGlobal(lp.toPoint())),
                                              Qt.MouseButton.NoButton, Qt.MouseButton.LeftButton,
                                              Qt.KeyboardModifier.NoModifier))
        app.processEvents()
    QTest.mouseRelease(h, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, p0 + QPoint(40, 0) - h.pos())
    app.processEvents()
    r1 = item.rect_twips()
    assert r1.width() == r0.width() + 600, (r0, r1)
    assert h in surf.handles
    done(w)


def t_types(d):
    w = MainWindow()
    w.show()
    want = {"Exe": ("Form1", 1), "OleExe": ("Class1", 5), "OleDll": ("Class1", 5), "Control": ("UserControl1", 5)}
    for ptype, (first, inst) in want.items():
        w.new_project(ptype)
        p = w.project
        assert p.ptype == ptype and p.modules[0].name == first, (ptype, [m.name for m in p.modules])
        assert p.modules[0].instancing() == inst, (ptype, p.modules[0].instancing())
        st = (p.vbp.get("Startup") or "").strip('"')
        assert st == ("Form1" if ptype == "Exe" else "(None)"), (ptype, st)
    # an ActiveX DLL: Instancing in the Properties window, Save, Make (it registers the project)
    w.new_project("OleDll")
    p = w.project
    m = p.modules[0]
    w.select_in_tree(m)
    w.fill_properties()
    inst = next(r for r in w.props.rows if r.name == "Instancing")
    assert [n for n, _ in V.enum_items(inst)] == [1, 2, 5, 6]
    w.props.commit(inst, 6)
    assert m.instancing() == 6
    code(w, m, "Public Function Twice(ByVal n As Long) As Long\n    Twice = n * 2\nEnd Function\n")
    saves(os.path.join(d, "Class1.cls"), os.path.join(d, "MyLib.vbp"))
    assert w.save_project_as()
    cls = open(os.path.join(d, "Class1.cls"), encoding="cp1252").read()
    assert "Attribute VB_GlobalNameSpace = True" in cls and "Attribute VB_Exposed = True" in cls and "MultiUse = -1" in cls, cls
    vbp = open(os.path.join(d, "MyLib.vbp"), encoding="cp1252").read()
    assert vbp.startswith("Type=OleDll") and 'Startup="(None)"' in vbp and "Class=Class1; Class1.cls" in vbp, vbp
    assert w.a_make.text() == "Ma&ke Project1.dll...", w.a_make.text()
    from lbstudio.dialogs import MakeDialog     # (Phase 21: the Make dialog of a component: LinBASIC or a COM server)
    real_exec = MakeDialog.exec
    seen = {}

    def make_exec(self):
        seen.update({k: b.text() for k, b in self.buttons.items()})
        self.buttons["linux"].setChecked(True)
        return 1
    MakeDialog.exec = make_exec
    try:
        w.make_exe()
    finally:
        MakeDialog.exec = real_exec
    assert seen["linux"].startswith("LinBASIC component") and seen["win32"] == \
        "Windows 32-bit (ActiveX DLL, .dll: a COM server)", seen
    wait(w)
    import json
    reg = json.load(open(os.environ["LBVC_REGISTRY"]))
    assert reg["project1"]["vbp"] == os.path.join(d, "MyLib.vbp") and reg["project1"]["exe"] == "Project1.dll", reg
    # F5 of an ActiveX DLL (Project Properties > Debugging: "Wait for components to be created", as VB6): registered
    # for the programs while it runs, the registry as it was at Run > End
    del reg["project1"]
    json.dump(reg, open(os.environ["LBVC_REGISTRY"], "w"))
    w.run_start()
    assert w.runner.state == "running", w.runner.state
    assert "project1" in json.load(open(os.environ["LBVC_REGISTRY"]))
    assert not w.a_start.isEnabled() and w.a_end.isEnabled()
    w.run_end()
    assert w.runner.state == "design" and w.a_start.isEnabled()
    assert "project1" not in json.load(open(os.environ["LBVC_REGISTRY"]))
    # its break points while another program of LinBASIC calls it (Start program; Linux: the component's code is in
    # that program, with the hooks of the debugger, and linbasic-debug-project1 names the IDE's socket)
    import subprocess
    from lbvc import driver as D
    from PyQt6.QtCore import QTimer
    cdir = os.path.join(d, "cli")
    os.makedirs(cdir)
    with open(os.path.join(cdir, "Client.bas"), "w", encoding="cp1252") as f:
        f.write('Attribute VB_Name = "Client"\nSub Main()\n    Dim o As Object, f As Integer\n'
                '    Set o = CreateObject("Project1.Class1")\n    f = FreeFile\n'
                '    Open App.Path & "/out.txt" For Output As #f\n    Print #f, o.Twice(21)\n    Close #f\nEnd Sub\n')
    with open(os.path.join(cdir, "Client.vbp"), "w", encoding="cp1252") as f:
        f.write('Type=Exe\nModule=Client; Client.bas\nStartup="Sub Main"\nName="Client"\n')
    D.register_component(os.path.join(d, "MyLib.vbp"), "cp1252")
    r = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(cdir, "Client.vbp"),
                        "-o", os.path.join(cdir, "client")], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    reg = json.load(open(os.environ["LBVC_REGISTRY"]))
    del reg["project1"]
    json.dump(reg, open(os.environ["LBVC_REGISTRY"], "w"))
    ln = open(os.path.join(d, "Class1.cls"), encoding="cp1252").read().splitlines().index("    Twice = n * 2") + 1
    breaks, seen = [], []

    def broke(mod, line, why, det):             # (after the signal: the socket's answers come to the event loop)
        breaks.append((mod, line, why))

        def locals_seen(rows):
            seen.append(" ".join("=".join(r[1:4:2]) for r in rows if r and r[0] == "var"))
            w.runner.resume("go")
        QTimer.singleShot(0, lambda: w.runner.request("locals", locals_seen, multi=True))
    w.runner.broke.connect(broke)
    keep = w.runner.bp_provider
    w.runner.bp_provider = lambda: [("Class1", ln)]
    try:
        w.runner.start_component(w.project, w.codepage(), 2, os.path.join(cdir, "client"))
        assert w.runner.state == "running", w.runner.state
        wait(w)
    finally:
        w.runner.bp_provider = keep
        w.runner.broke.disconnect(broke)
    assert breaks == [("Class1", ln, "bp")] and seen == ["n=21 Twice=0"], (breaks, seen)
    assert open(os.path.join(cdir, "out.txt")).read().strip() == "42"
    assert "project1" not in json.load(open(os.environ["LBVC_REGISTRY"]))
    assert not os.path.exists(os.path.join(os.environ.get("XDG_RUNTIME_DIR") or "/tmp", "linbasic-debug-project1"))
    # a Standard EXE: Private only, and VB6's Properties window has no Instancing there (oracle DEV-24/ide3)
    w.new_project("Exe")
    w.add_module("Class")
    c = w.project.module("Class1")
    w.select_in_tree(c)
    w.fill_properties()
    assert not any(r.name == "Instancing" for r in w.props.rows) and c.instancing() == 1
    done(w)


def t_uctl(d):
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("UserControl")
    uc = p.module("UserControl1")
    u = w.current_designer()
    assert u.module is uc and u.frame_w.frame() == (0, 0, 0)     # no window frame around a user control
    u.set_client_size(2400, 900)
    u.place_new("CommandButton", QRect(8, 8, 100, 30), None)
    code(w, uc, "Public Event Pressed(ByVal n As Long)\n\nPrivate mN As Long\n\n"
                "Public Property Get Count() As Long\n    Count = mN\nEnd Property\n\n"
                "Public Property Let Count(ByVal v As Long)\n    mN = v\nEnd Property\n\n"
                "Private Sub UserControl_ReadProperties(PropBag As PropertyBag)\n"
                "    mN = PropBag.ReadProperty(\"Count\", 0)\nEnd Sub\n\n"
                "Private Sub Command1_Click()\n    mN = mN + 1\n    RaiseEvent Pressed(mN)\nEnd Sub\n")
    w.fill_tree()
    assert "Project1.UserControl1" in w.toolbox.buttons, list(w.toolbox.buttons)
    f = w.open_designer(p.module("Form1"))
    c = f.place_new("Project1.UserControl1", QRect(16, 16, 0, 0), None)
    assert f.place_new("Project1.UserControl1", QRect(0, 0, 0, 0), None) is not None
    assert u.place_new("Project1.UserControl1", QRect(0, 0, 0, 0), None) is None   # not inside itself
    w.props.show_object(f.module, f, c)
    names = [r.name for r in w.props.rows]
    assert "Count" in names and "Left" in names and "Tag" in names, names
    w.props.commit(V.prop_def("UserControl1", "Count"), 5)
    cw = w.open_code(p.module("Form1"))
    i = cw.obj_box.findText("UserControl11")
    cw._fill_procs("UserControl11")
    evs = [cw.proc_box.itemText(k) for k in range(cw.proc_box.count())]
    assert "Pressed" in evs and "GotFocus" in evs, evs
    code(w, p.module("Form1"), "Private Sub Form_Load()\n    Dim f As Integer\n    f = FreeFile\n"
                               "    Open App.Path & \"/out.txt\" For Output As #f\n"
                               "    Print #f, UserControl11.Count; TypeName(UserControl11); UserControl11.Left\n"
                               "    Close #f\n    Unload Me\nEnd Sub\n")
    w.add_module("PropertyPage")                # design time only: it opens in its designer, F5 leaves it out
    pg = w.current_designer()
    assert pg is not None and pg.module.kind == "PropertyPage" and pg.frame_w.frame() == (0, 0, 0)
    pg.place_new("CheckBox", QRect(8, 8, 120, 20), None)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "UserControl1.ctl"), os.path.join(d, "PropertyPage1.pag"),
          os.path.join(d, "UCDemo.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    assert "Begin Project1.UserControl1 UserControl11" in frm and "_ExtentX        =   4233" in frm and \
        "Count           =   5" in frm, frm
    vbp = open(os.path.join(d, "UCDemo.vbp"), encoding="cp1252").read()
    assert "UserControl=UserControl1.ctl" in vbp and "PropertyPage=PropertyPage1.pag" in vbp, vbp
    pag = open(os.path.join(d, "PropertyPage1.pag"), encoding="cp1252", newline="").read()
    assert pag.startswith("VERSION 5.00\r\nBegin VB.PropertyPage PropertyPage1") and "Begin VB.CheckBox Check1" in pag, pag
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "out.txt")).read()
    assert out.split() == ["5", "UserControl1", "240"], out
    done(w)


def t_group(d):
    os.makedirs(os.path.join(d, "App"))
    os.makedirs(os.path.join(d, "Lib"))
    w = MainWindow()
    w.show()
    app_p = w.project
    w.add_module("Module")
    code(w, app_p.module("Module1"),
         "Sub Main()\n    Dim c As New Project2.Class1\n    Dim f As Integer\n    f = FreeFile\n"
         "    Open App.Path & \"/out.txt\" For Output As #f\n    Print #f, c.Hello(\"group\"); \" \"; TypeName(c)\n"
         "    Close #f\nEnd Sub\n")
    app_p.vbp.set("Startup", "Sub Main", quote=True)
    lib = w.add_project("OleDll")
    assert w.group is not None and w.group.startup is app_p and w.project is lib
    cls = lib.module("Class1")
    cw = w.open_code(cls)
    cw.editor.setText(cw.editor.text() + "\nPublic Function Hello(ByVal s As String) As String\n"
                                         "    Hello = \"hello \" & s\nEnd Function\n")
    saves(*[os.path.join(d, x) for x in ("App/Form1.frm", "App/Module1.bas", "App/App.vbp", "Lib/Class1.cls",
                                         "Lib/Lib.vbp", "Both.vbg")])
    assert w.save_group()
    w.set_active(app_p)
    from lbstudio.references import ReferencesDialog
    dlg = ReferencesDialog(w, app_p, w.group)
    mine = [i for i, x in enumerate(dlg.items) if x["kind"] == "A" and x.get("where") == "group"]
    assert len(mine) == 1, [x["desc"] for x in dlg.items]
    assert [x["desc"] for x in dlg.items[:3]] == ["Visual Basic For Applications",
                                                  "Visual Basic runtime objects and procedures",
                                                  "Visual Basic objects and procedures"]
    dlg.list.item(mine[0]).setCheckState(Qt.CheckState.Checked)
    dlg._ok()
    assert w.save_project()
    vbg = open(os.path.join(d, "Both.vbg")).read().splitlines()
    assert vbg == ["VBGROUP 5.0", "StartupProject=App\\App.vbp", "Project=Lib\\Lib.vbp"], vbg
    vbp = open(os.path.join(d, "App", "App.vbp"), encoding="cp1252").read()
    assert "Reference=*\\A..\\Lib\\Lib.vbp" in vbp, vbp
    w.set_active(lib)                           # F5 runs the startup project, whichever is active
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "App", "out.txt")).read().strip()
    assert out == "hello group Class1", out
    # File > Make Project Group... (DEV-8/me2 pictures 26, 27): both projects chosen, the default options
    w._update_file_actions()
    assert w.a_make_group.isEnabled()
    from PyQt6.QtCore import QTimer as _QT
    seen = {}

    def _build():
        dlg = w._last_make_group
        seen["rows"] = [dlg.list.item(i).text() for i in range(dlg.list.count())]
        seen["chosen"] = dlg.chosen()
        seen["default"] = dlg.default_opts.isChecked()
        seen["title"] = dlg.windowTitle()
        dlg.accept()
    _QT.singleShot(0, _build)
    w.make_group()
    assert seen == {"rows": ["Project1", "Project2"], "chosen": [0, 1], "default": True,
                    "title": "LinBASIC Studio"}, seen
    t0 = time.time()
    while (w._group_jobs is not None or w.runner.state != "design") and time.time() - t0 < 180:
        app.processEvents()
        time.sleep(0.05)
    assert w._group_jobs is None and w.runner.state == "design"
    exe = os.path.join(d, "App", "Project1" + (".exe" if os.name == "nt" else ""))
    assert os.path.exists(exe), os.listdir(os.path.join(d, "App"))
    assert "Project2: making" in w.output.toPlainText() and "Project2 is registered" in w.output.toPlainText()
    w.group.projects[0].dirty = False
    w.close_project()
    w.open_project(os.path.join(d, "Both.vbg"))
    assert [q.name for q in w.group.projects] == ["Project1", "Project2"] and w.group.startup.name == "Project1"
    w.set_startup(w.group.projects[1])
    assert w.group.startup.name == "Project2" and w.group.dirty
    assert w.a_close_group.isEnabled()
    w.group.dirty = False
    w.set_active(w.group.projects[0])
    w.close_project()                           # in a group: only the active project closes
    assert w.group is not None and [q.name for q in w.group.projects] == ["Project2"], w.group.projects
    w.group.dirty = False
    w.close_group()                             # File > Close Project Group: everything
    assert w.project is None and w.group is None and w.tree.topLevelItemCount() == 0
    assert w.dock_project.windowTitle() == "Project Explorer"
    w.open_project(os.path.join(d, "Both.vbg"))
    assert len(w.group.projects) == 2           # the .vbg was not saved: both projects are still in it
    done(w)


def t_ondemand(d):
    """Compile On Demand (as the VB6 IDE, VB-TESTS ide-6.8): F5 runs a program with a compile error in a
    procedure; the program runs until that procedure is called, then the IDE shows the compile error at its line"""
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Module")
    code(w, p.module("Module1"),
         "Option Explicit\n\nSub Main()\n    Log \"start\"\n    GoodA\n    Log \"after GoodA\"\n    BadA\n"
         "    Log \"after BadA\"\nEnd Sub\n\nPrivate Sub GoodA()\n    Log \"in GoodA\"\nEnd Sub\n\n"
         "Private Sub BadA()\n    Log \"in BadA\"\n    undefinedA = 1\nEnd Sub\n\n"
         "Private Sub NeverCalled()\n    undefinedB = 2\nEnd Sub\n\n"
         "Public Sub Log(ByVal s As String)\n    Dim f As Integer\n    f = FreeFile\n"
         "    Open App.Path & \"/out.txt\" For Append As #f\n    Print #f, s\n    Close #f\nEnd Sub\n")
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "OnDemand.vbp"))
    assert w.save_project()
    errs = []
    w.runner.compile_error.connect(lambda f, line, col, msg: errs.append((os.path.basename(f), line, msg)))
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "out.txt")).read().split()
    assert out == ["start", "in", "GoodA", "after", "GoodA"], out
    assert len(errs) == 1 and errs[0][0] == "Module1.bas" and "undefineda" in errs[0][2].lower(), errs
    m = p.module("Module1")
    assert errs[0][1] - m.code_offset() == 17, (errs, m.code_offset())   # the line of undefinedA = 1
    done(w)


def t_tempdir(d):
    """the temporary folder of the IDE (MR, Discord 2026-12-08: one folder the antivirus leaves alone): by default a
    folder of LinBASIC Studio in the system's one; Tools > Options > Environment > Temporary folder; F5 builds and
    runs its program there, and the program keeps the system's TEMP; leftovers of earlier runs removed, other files
    kept; a folder that cannot be used falls back (a warning); lbvc --temp"""
    import subprocess
    import tempfile as tf
    from lbstudio.dialogs import OptionsDialog
    dflt = paths.default_temp_dir()
    assert os.path.dirname(dflt) == paths.SYSTEM_TEMP and os.path.basename(dflt).lower().startswith("linbasic"), dflt
    a = os.path.join(d, "tmpA")
    os.makedirs(a)
    old_t = time.time() - 2 * 86400
    for n, isdir in (("lbstudio-old", True), ("lbvc-old", True), ("lbax1.txt", False), ("other.txt", False),
                     ("lbstudio-new", True)):
        p = os.path.join(a, n)
        if isdir:
            os.makedirs(os.path.join(p, "x"))
        else:
            open(p, "w").close()
        if n != "lbstudio-new":
            os.utime(p, (old_t, old_t))
    try:
        assert paths.set_temp_dir(a) == a and tf.gettempdir() == a and not paths.TEMP_ERROR
        assert sorted(os.listdir(a)) == ["lbstudio-new", "other.txt"], os.listdir(a)
        f = os.path.join(d, "afile")
        open(f, "w").close()
        got = paths.set_temp_dir(os.path.join(f, "sub"))       # (not a folder): the default one, and why
        assert got == dflt and tf.gettempdir() == dflt and "cannot be used" in paths.TEMP_ERROR, paths.TEMP_ERROR
        w = MainWindow()
        w.show()
        dlg = OptionsDialog(w)
        assert dlg.temp_dir.text() == "" and dlg.temp_dir.placeholderText() == dflt
        b = os.path.join(d, "tmp B")
        dlg.temp_dir.setText(b)
        dlg._ok()
        assert w.S["temp_dir"] == b and tf.gettempdir() == b and os.path.isdir(b) and not paths.TEMP_ERROR
        assert OptionsDialog(w).temp_dir.text() == b
        p = w.project
        w.add_module("Module")
        code(w, p.module("Module1"),
             "Option Explicit\n\nSub Main()\n    Dim f As Integer\n    f = FreeFile\n"
             "    Open App.Path & \"/out.txt\" For Output As #f\n"
             "    Print #f, \"[\" & Environ$(\"TMPDIR\") & \"|\" & Environ$(\"TEMP\") & \"]\"\n    Close #f\nEnd Sub\n")
        p.vbp.set("Startup", "Sub Main", quote=True)
        saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "TempDir.vbp"))
        assert w.save_project()
        w.run_start()
        assert os.path.commonpath([w.runner.exe, b]) == b, w.runner.exe      # built and run in the folder
        wait(w)
        out = open(os.path.join(d, "out.txt")).read().strip()
        want = "[" + os.environ.get("TMPDIR", "") + "|" + os.environ.get("TEMP", "") + "]"
        assert out == want, (out, want)         # the program: the system's TEMP, as in VB6
        assert not [n for n in os.listdir(b) if n.startswith("lbstudio-")], os.listdir(b)   # (removed after the run)
        done(w)
        w.close()
        # lbvc --temp (the compiler without the IDE)
        c = os.path.join(d, "tmpC")
        bas = os.path.join(d, "m.bas")
        with open(bas, "w", encoding="cp1252", newline="\r\n") as fh:
            fh.write('Attribute VB_Name = "M"\nSub Main()\nEnd Sub\n')
        exe = os.path.join(d, "m" + (".exe" if os.name == "nt" else ""))
        from lbstudio.runner import lbvc_command
        env = dict(os.environ, LBVC_RUNTIME=paths.RUNTIME)
        r = subprocess.run(lbvc_command() + [bas, "-o", exe, "--temp", c], capture_output=True, text=True, env=env,
                           timeout=300)
        assert r.returncode == 0 and os.path.isfile(exe) and os.path.isdir(c), (r.returncode, r.stderr[-2000:])
        assert not os.listdir(c), os.listdir(c)    # (lbvc's own folders removed)
    finally:
        settings.S["temp_dir"] = ""
        paths.set_temp_dir("")


MAKE_DB = """Sub MakeDb()
    Dim e As Object, db As Object, p As String
    p = App.Path & "\\ide.mdb"
    If Dir(p) <> "" Then Exit Sub
    Set e = CreateObject("DAO.DBEngine.36")
    Set db = e.CreateDatabase(p, ";LANGID=0x0409;CP=1252;COUNTRY=0", 64)
    db.Execute "CREATE TABLE Customers (CustID TEXT(5) CONSTRAINT PrimaryKey PRIMARY KEY, Name TEXT(30), Country TEXT(15))"
    db.Execute "INSERT INTO Customers VALUES ('ALFKI', 'Alfreds', 'Germany')"
    db.Execute "INSERT INTO Customers VALUES ('BONAP', 'Bon app', 'France')"
    db.Execute "CREATE TABLE Orders (OrderID LONG CONSTRAINT PrimaryKey PRIMARY KEY, CustID TEXT(5), Amount CURRENCY)"
    db.Execute "INSERT INTO Orders VALUES (10, 'ALFKI', 100.5)"
    db.Execute "INSERT INTO Orders VALUES (11, 'ALFKI', 20)"
    db.Execute "INSERT INTO Orders VALUES (12, 'BONAP', 7.25)"
    db.Close
End Sub
"""


def t_dsr(d):
    from lbstudio import dsrmodel as M
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Module")
    code(w, p.module("Module1"), MAKE_DB + "\nSub Main()\n    MakeDb\nEnd Sub\n")
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Rpt.vbp"))
    assert w.save_project_as()
    w.run_start()                               # the database of the designers
    wait(w)
    db = os.path.join(d, "ide.mdb")
    assert os.path.isfile(db)
    # ---- the DataEnvironment
    w.add_module("DataEnvironment")
    dem = p.module("DataEnvironment1")
    assert dem.kind == "Designer" and dem.designer_kind == "DataEnvironment"
    de = w.design_windows[dem].widget()
    conn = de.model.conns[0]
    de.cpage.show_conn(conn)
    de.cpage.cs.setText(f"Provider=Microsoft.Jet.OLEDB.4.0;Data Source={db}")
    de.cpage.apply()
    de.add_command(False)
    cmd = de.model.cmds[0]
    pg = de.mpage
    pg.show_cmd(cmd)
    pg.name.setText("Customers")
    pg.rb_obj.setChecked(True)
    assert [pg.objname.itemText(i) for i in range(pg.objname.count())] == ["Customers", "Orders"]
    pg.objname.setEditText("Customers")
    pg.apply()
    assert cmd.fields == [("CustID", 202, 5, 255), ("Name", 202, 30, 255), ("Country", 202, 15, 255)], cmd.fields
    de.fill_tree(cmd)
    de.add_command(True)                        # a child command of Customers
    ch = de.model.cmds[1]
    assert ch.parent == "Customers"
    pg.show_cmd(ch)
    pg.name.setText("Orders")
    pg.rb_sql.setChecked(True)
    pg.sql.setPlainText("SELECT OrderID, CustID, Amount FROM Orders")
    pg.apply()
    pg.show_cmd(ch)
    pg.pfield.setCurrentText("CustID")
    pg.cfield.setCurrentText("CustID")
    pg._rel_add()
    pg.apply()
    assert ch.relations == [("CustID", "CustID")] and [f[0] for f in ch.fields] == ["OrderID", "CustID", "Amount"]
    pg.show_cmd(cmd)                            # an aggregate of the parent: the sum of the child's amounts
    pg._agg_row(("Total", "Orders", "Amount", 7))
    pg.apply()
    assert cmd.aggregates == [("Total", "Orders", "Amount", 7)], cmd.aggregates
    # ---- the DataReport
    w.add_module("DataReport")
    rm = p.module("DataReport1")
    rd = w.design_windows[rm].widget()
    assert [s.code for s in rd.model.sections] == [2, 4, 7]
    assert rd.data_environments() == ["DataEnvironment1"]
    rd._set_source("DataEnvironment1")
    assert rd.members() == ["Customers"]
    rd.model.datamember = "Customers"
    rd.retrieve_structure()
    assert [(s.code, s.name) for s in rd.model.sections] == [
        (2, "Section2"), (3, "Customers_Header"), (4, "Orders_Detail"), (5, "Customers_Footer"), (7, "Section3")], \
        [(s.code, s.name) for s in rd.model.sections]
    assert rd.members(all_levels=True) == ["Customers", "Orders"] and "Total" in rd.fields_of("Customers")
    secs = {s.name: s for s in rd.model.sections}

    def place(kind, sec, x, y, props):
        rd.tools.button([k for k, _ in __import__("lbstudio.dsrdesign", fromlist=["TOOLS"]).TOOLS].index(kind)).setChecked(True)
        body = next(b for s, _, b in rd.canvas.bands() if s is secs[sec])
        n = len(secs[sec].items)
        rd.create(secs[sec], QRect(body.left() + x, body.top() + y, 0, 0))
        if len(secs[sec].items) == n:
            return None
        it = secs[sec].items[-1]
        it.props.update(props)
        return it
    assert place("RptFunction", "Orders_Detail", 10, 2, {}) is None     # a Function only in a footer
    place("RptLabel", "Section2", 0, 0, {"Caption": "Orders"})
    place("RptTextBox", "Customers_Header", 0, 0, {"DataMember": "Customers", "DataField": "Name"})
    place("RptTextBox", "Orders_Detail", 96, 0, {"DataMember": "Orders", "DataField": "Amount"})
    place("RptTextBox", "Customers_Footer", 0, 0, {"DataMember": "Customers", "DataField": "Total"})
    fn = place("RptFunction", "Customers_Footer", 192, 0, {"DataMember": "Orders", "DataField": "Amount"})
    assert fn is not None and fn.name == "Function1"
    rd.changed()
    # the code windows: the objects of the designers and their events
    cw = w.open_code(dem)
    objs = [cw.obj_box.itemText(i) for i in range(cw.obj_box.count())]
    assert objs == ["(General)", "DataEnvironment", "Connection1", "rsCustomers"], objs
    cw._fill_procs("rsCustomers")
    evs = [cw.proc_box.itemText(k) for k in range(cw.proc_box.count())]
    assert "MoveComplete" in evs and cw.proc_box.itemData(evs.index("MoveComplete")).startswith("ByVal adReason As ADODB.EventReasonEnum"), evs
    cw = w.open_code(rm)
    cw._fill_procs("DataReport")
    evs = [cw.proc_box.itemText(k) for k in range(cw.proc_box.count())]
    assert "QueryClose" in evs and "Initialize" in evs, evs
    code(w, p.module("Module1"), MAKE_DB + "\nSub Main()\n    MakeDb\n"
         "    DataReport1.ExportReport \"key_def_Text\", App.Path & \"\\\\out.txt\", True, False\n"
         "    Unload DataReport1\nEnd Sub\n")
    assert w.save_project()
    vbp = open(os.path.join(d, "Rpt.vbp"), encoding="cp1252").read()
    assert "Designer=DataEnvironment1.Dsr" in vbp and "Designer=DataReport1.Dsr" in vbp and "msderun.dll" in vbp and \
        "MSDBRPTR.DLL" in vbp, vbp
    rpt = open(os.path.join(d, "DataReport1.Dsr"), encoding="cp1252", newline="").read()
    assert rpt.startswith("VERSION 5.00\r\nBegin {78E93846-85FD-11D0-8487-00A0C90DC8A9} DataReport1 \r\n"
                          "   Bindings        =   \"DataReport1.dsx\":0000\r\n"), rpt[:200]
    assert "Attribute VB_PredeclaredId = True" in rpt and "ItemType1       =   13" in rpt, rpt
    assert M.read_dsx(os.path.join(d, "DataReport1.Dsr")) == "DataEnvironment1"
    dsr = open(os.path.join(d, "DataEnvironment1.Dsr"), encoding="cp1252").read()
    assert 'ParentCommandName=   "Customers"' in dsr and 'AggField        =   "Amount"' in dsr, dsr
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "out.txt"), encoding="cp1252").read().split()
    assert out[:2] == ["Orders", "Alfreds"] and "120.5" in out and "Bon" in out and "7.25" in out, out
    # open again: the designers read what was written
    w.close_project()
    w.open_project(os.path.join(d, "Rpt.vbp"))
    m2 = w.project.module("DataReport1")
    r2 = w.open_designer(m2)
    assert w.design_windows[m2].widget().model.datasource == "DataEnvironment1"
    assert [s.name for s in w.design_windows[m2].widget().model.sections][1:4] == ["Customers_Header", "Orders_Detail", "Customers_Footer"]
    del r2
    done(w)


def t_dsr2(d):
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Module")
    code(w, p.module("Module1"), MAKE_DB + "\nSub Main()\n    MakeDb\nEnd Sub\n")
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Par.vbp"))
    assert w.save_project_as()
    w.run_start()
    wait(w)
    db = os.path.join(d, "ide.mdb")
    w.add_module("DataEnvironment")
    dem = p.module("DataEnvironment1")
    de = w.design_windows[dem].widget()
    de.cpage.show_conn(de.model.conns[0])
    de.cpage.cs.setText(f"Provider=Microsoft.Jet.OLEDB.4.0;Data Source={db}")
    de.cpage.apply()
    de.add_command(False)
    cmd = de.model.cmds[0]
    pg = de.mpage
    pg.show_cmd(cmd)
    pg.name.setText("OrdersOf")
    pg.rb_sql.setChecked(True)
    pg.sql.setPlainText("SELECT OrderID, Amount FROM Orders WHERE CustID = ? AND Amount > ? ORDER BY OrderID")
    pg.apply()                                  # the parameters from the ? of the statement
    assert [x.name for x in cmd.params] == ["Param1", "Param2"], [x.name for x in cmd.params]
    assert [f[0] for f in cmd.fields] == ["OrderID", "Amount"], cmd.fields     # its fields without values
    pg.show_cmd(cmd)
    pg.params.item(0, 0).setText("Cust")
    pg.params.cellWidget(1, 2).setCurrentIndex(pg.params.cellWidget(1, 2).findData(6))
    pg._host_follows(1, 6)
    pg.apply()
    assert [(x.name, x.v["DataType"], x.v["HostType"]) for x in cmd.params] == [("Cust", 202, 8), ("Param2", 6, 6)], \
        [(x.name, x.v["DataType"], x.v["HostType"]) for x in cmd.params]
    # the report: fields dragged from the Data Environment
    w.add_module("DataReport")
    rm = p.module("DataReport1")
    rd = w.design_windows[rm].widget()
    it = de.tree.findItems("OrdersOf", Qt.MatchFlag.MatchRecursive)[0]
    md = de.tree.mimeData([it])
    import json
    from lbstudio.dsrdesign import FIELDS_MIME
    info = json.loads(bytes(md.data(FIELDS_MIME)).decode())
    assert info == {"de": "DataEnvironment1", "member": "OrdersOf", "fields": ["OrderID", "Amount"]}, info
    det = next(s for s in rd.model.sections if s.code == 4)
    rd.drop_fields(det, 300, 0, info["de"], info["member"], info["fields"])
    assert rd.model.datasource == "DataEnvironment1" and rd.model.datamember == "OrdersOf"
    got = [(i.kind, i.name, i.props.get("Caption"), i.props.get("DataField"), i.props.get("DataMember")) for i in det.items]
    assert got == [("RptLabel", "Label1", "OrderID:", None, None), ("RptTextBox", "txtOrderID", None, "OrderID", "OrdersOf"),
                   ("RptLabel", "Label2", "Amount:", None, None), ("RptTextBox", "txtAmount", None, "Amount", "OrdersOf")], got
    # the events of a control of a component (SysInfo) in the code window
    p.set_components(["SysInfoLib"])
    f = w.open_designer(p.module("Form1"))
    f.place_new("SysInfoLib.SysInfo", QRect(8, 8, 0, 0), None)
    cw = w.open_code(p.module("Form1"))
    cw._fill_procs("SysInfo1")
    evs = [cw.proc_box.itemText(k) for k in range(cw.proc_box.count())]
    assert "PowerStatusChanged" in evs and "DeviceArrival" in evs, evs
    code(w, p.module("Module1"), MAKE_DB + "\nSub Main()\n    Dim f As Integer\n    MakeDb\n"
         "    DataEnvironment1.OrdersOf \"ALFKI\", 50\n"
         "    f = FreeFile\n    Open App.Path & \"\\\\out.txt\" For Output As #f\n"
         "    Do Until DataEnvironment1.rsOrdersOf.EOF\n"
         "        Print #f, DataEnvironment1.rsOrdersOf!OrderID; DataEnvironment1.rsOrdersOf!Amount\n"
         "        DataEnvironment1.rsOrdersOf.MoveNext\n    Loop\n    Close #f\n"
         "    DataEnvironment1.rsOrdersOf.Close\n"
         "    DataEnvironment1.Commands(\"OrdersOf\").Parameters(0).Value = \"ALFKI\"\n"
         "    DataEnvironment1.Commands(\"OrdersOf\").Parameters(1).Value = 0\n"
         "    DataReport1.ExportReport \"key_def_Text\", App.Path & \"\\\\rpt.txt\", True, False\n"
         "    Unload DataReport1\nEnd Sub\n")
    assert w.save_project()
    dsr = open(os.path.join(d, "DataEnvironment1.Dsr"), encoding="cp1252").read()
    assert "ParamCount      =   2" in dsr and 'UserName        =   "Cust"' in dsr, dsr
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "out.txt")).read().split()
    assert out == ["10", "100.5"], out
    rpt = open(os.path.join(d, "rpt.txt"), encoding="cp1252").read()
    assert "OrderID:" in rpt and "Amount:" in rpt, rpt
    done(w)


def _caret(w, m, text):
    """the caret on the first place of text in the code of m"""
    cw = w.open_code(m)
    ed = cw.editor
    i = cw.text().index(text)
    ed.SendScintilla(2025, len(cw.text()[:i].encode("utf-8")))      # SCI_GOTOPOS
    return cw


def t_refactor(d):
    from lbstudio import refactorui as RF
    w = MainWindow()
    w.show()
    p = w.project
    f = w.open_designer(p.module("Form1"))
    f.place_new("CommandButton", QRect(8, 8, 100, 30), None)
    w.add_module("Module")
    w.add_module("Class")
    code(w, p.module("Class1"), "Option Explicit\nPublic Event Changed(ByVal v As Long)\nPrivate mValue As Long\n\n"
         "Public Property Get Value() As Long\n    Value = mValue\nEnd Property\n\n"
         "Public Property Let Value(ByVal v As Long)\n    mValue = v\n    RaiseEvent Changed(v)\nEnd Property\n")
    code(w, p.module("Module1"), "Option Explicit\nPublic Total As Long\n\nPublic Sub AddUp(ByVal n As Long)\n"
         "    Dim i As Long\n    For i = 1 To n\n        Total = Total + i\n    Next i\nEnd Sub\n")
    code(w, p.module("Form1"), "Option Explicit\nPrivate WithEvents mCounter As Class1\n\n"
         "Private Sub Form_Load()\n    Dim f As Integer, x As Long, y As Long\n    Set mCounter = New Class1\n"
         "    mCounter.Value = 5\n    AddUp 4\n"
         "    x = Total * 2\n    y = x + mCounter.Value\n    Command1.Caption = CStr(y)\n"
         "    f = FreeFile\n    Open App.Path & \"/out.txt\" For Output As #f\n    Print #f, Command1.Caption\n"
         "    Close #f\n    Unload Me\nEnd Sub\n\n"
         "Private Sub Command1_Click()\n    Command1.Caption = \"x\"\nEnd Sub\n\n"
         "Private Sub mCounter_Changed(ByVal v As Long)\n    Debug.Print v\nEnd Sub\n")
    # Find References: Total
    _caret(w, p.module("Form1"), "Total * 2")
    RF.find_references(w)
    rows = [(w.references.topLevelItem(i).text(0), w.references.topLevelItem(i).text(1))
            for i in range(w.references.topLevelItemCount())]
    assert rows == [("Form1", "9"), ("Module1", "2"), ("Module1", "7"), ("Module1", "7")], rows
    # Definition: the declaration of AddUp
    _caret(w, p.module("Form1"), "AddUp 4")
    RF.definition(w)
    cw = w.current_cw()
    assert cw.module.name == "Module1" and cw.editor.sel_text() == "AddUp", (cw.module.name, cw.editor.sel_text())
    RF.last_position(w)
    assert w.current_cw().module.name == "Form1"
    # Rename: a procedure, a variable, a control (its events), a property, a class (the WithEvents variable stays)
    _caret(w, p.module("Form1"), "AddUp 4")
    assert RF.rename(w, "AddAll")
    _caret(w, p.module("Module1"), "Total As Long")
    assert RF.rename(w, "GrandTotal")
    _caret(w, p.module("Form1"), "Command1.Caption = CStr")
    assert RF.rename(w, "cmdGo")
    _caret(w, p.module("Class1"), "Value() As Long")
    assert RF.rename(w, "Amount")
    _caret(w, p.module("Form1"), "mCounter.Amount = 5")
    assert RF.rename(w, "mCnt")
    _caret(w, p.module("Form1"), "As Class1")
    w.current_cw().editor.SendScintilla(2025, w.current_cw().editor.pos() + 3)
    assert RF.rename(w, "Counter")
    assert not RF.rename(w, "Module1")          # a name that is taken
    frm = w.current_cw().text() if w.current_cw().module.name == "Form1" else p.module("Form1").code_text()
    frm = p.module("Form1").code_text()
    for want in ("Private WithEvents mCnt As Counter", "AddAll 4", "x = GrandTotal * 2", "y = x + mCnt.Amount",
                 "cmdGo.Caption = CStr(y)", "Private Sub cmdGo_Click()", "Private Sub mCnt_Changed(", "New Counter"):
        assert want in frm, (want, frm)
    assert "Public Sub AddAll(" in p.module("Module1").code_text() and "GrandTotal = GrandTotal + i" in p.module("Module1").code_text()
    assert p.module("Counter") is not None and "Public Property Let Amount(" in p.module("Counter").code_text()
    assert [c.name for c in p.module("Form1").sf.root.walk()][1] == "cmdGo"
    # Extract Procedure: the two lines that compute x and y
    cw = w.open_code(p.module("Form1"))
    ed = cw.editor
    t = cw.text()
    a = len(t[:t.index("    x = GrandTotal")].encode())
    b = len(t[:t.index("    cmdGo.Caption = CStr")].encode())
    ed.set_sel(a, b)
    assert RF.extract(w, "Compute")
    frm = p.module("Form1").code_text()
    assert "    Compute x, y\n" in frm.replace("\r\n", "\n") and "Private Sub Compute(x As Long, y As Long)" in frm, frm
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Counter.cls"),
          os.path.join(d, "Ref.vbp"))
    assert w.save_project_as()
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "out.txt")).read().split()
    assert out == ["25"], out                   # 2 * (1+2+3+4) + 5
    done(w)


def t_dbgrid(d):
    import re
    from lbvc.project import oleblob as OB
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    d1 = f.place_new("Data", QRect(8, 160, 160, 24), None)
    d2 = f.place_new("Data", QRect(176, 160, 160, 24), None)
    g = f.place_new("MSDBGrid.DBGrid", QRect(8, 8, 240, 120), None)
    lst = f.place_new("MSDBCtls.DBList", QRect(256, 8, 100, 80), None)
    assert g is not None and lst is not None and d1.name == "Data1" and d2.name == "Data2", (g, lst)
    w.props.show_object(f.module, f, g)
    names = [r.name for r in w.props.rows]
    assert "(Columns)" in names and "MarqueeStyle" in names and "DataSource" in names, names
    for name, v in (("Caption", "People"), ("AllowAddNew", True), ("MarqueeStyle", 3), ("DataSource", "Data1")):
        w.props.commit(V.prop_def("DBGrid", name), v)
    cols = [{"Caption": "Number", "DataField": "ID", "Width": 1764,
             "Alignment": 2}, {"Caption": "Name", "DataField": "Name", "Width": 3528, "Alignment": 3}]
    w.props.commit(V.prop_def("DBGrid", "(Columns)"), (cols, 4))
    assert w.props.value(V.prop_def("DBGrid", "Caption")) == "People"
    assert w.props.value(V.prop_def("DBGrid", "DataSource")) == "Data1"
    assert V.display(V.prop_def("DBGrid", "(Columns)"), w.props.value(V.prop_def("DBGrid", "(Columns)"))) == "(2 columns)"
    w.props.show_object(f.module, f, lst)
    for name, v in (("DataSource", "Data1"), ("DataField", "GroupID"), ("RowSource", "Data2"), ("ListField", "GName"),
                    ("BoundColumn", "GID")):
        w.props.commit(V.prop_def("DBList", name), v)
    assert w.props.value(V.prop_def("DBList", "RowSource")) == "Data2"
    code(w, p.module("Form1"),
         "Private Sub Form_Load()\n    Dim e As Object, db As Object, f As Integer, p As String\n"
         "    p = App.Path & \"/g.mdb\"\n    If Dir(p) <> \"\" Then Kill p\n"
         "    Set e = CreateObject(\"DAO.DBEngine.36\")\n"
         "    Set db = e.CreateDatabase(p, \";LANGID=0x0409;CP=1252;COUNTRY=0\", 32)\n"
         "    db.Execute \"CREATE TABLE People (ID COUNTER CONSTRAINT PrimaryKey PRIMARY KEY, Name TEXT(20), GroupID LONG)\"\n"
         "    db.Execute \"CREATE TABLE Groups (GID COUNTER CONSTRAINT PrimaryKey PRIMARY KEY, GName TEXT(20))\"\n"
         "    db.Execute \"INSERT INTO Groups (GName) VALUES ('Alpha')\"\n"
         "    db.Execute \"INSERT INTO People (Name, GroupID) VALUES ('Anna', 1)\"\n"
         "    db.Execute \"INSERT INTO People (Name, GroupID) VALUES ('Bill', 1)\"\n    db.Close\n"
         "    Data1.DatabaseName = p\n    Data1.RecordSource = \"People\"\n    Data1.Refresh\n"
         "    Data2.DatabaseName = p\n    Data2.RecordSource = \"Groups\"\n    Data2.Refresh\n"
         "    f = FreeFile\n    Open App.Path & \"/out.txt\" For Output As #f\n"
         "    Print #f, DBGrid1.Caption & \"|\" & DBGrid1.AllowAddNew & \"|\" & DBGrid1.MarqueeStyle & \"|\" & "
         "DBGrid1.Columns.Count & \"|\" & DBGrid1.Columns(0).Caption & \"|\" & DBGrid1.Columns(0).DataField & \"|\" & "
         "CLng(DBGrid1.Columns(0).Width) & \"|\" & DBGrid1.Columns(0).Alignment & \"|\" & DBGrid1.ApproxCount & \"|\" & "
         "DBGrid1.Columns(1).Text & \"|\" & DBList1.Text\n"
         "    Close #f\n    Unload Me\nEnd Sub\n")
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Grid.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    assert 'Object = "{00028C01-0000-0000-0000-000000000046}#1.0#0"; "DBGRID32.OCX"' in frm, frm
    assert 'Object = "{FAEEE763-117E-101B-8933-08002B2F4F5A}#1.1#0"; "DBLIST32.OCX"' in frm, frm
    grid = frm[frm.index("Begin MSDBGrid.DBGrid DBGrid1"):]
    grid = grid[:grid.index("   End")]
    assert "OleObjectBlob" in grid and "Bindings" in grid and "Caption" not in grid and "DataSource" not in grid, grid
    lblock = frm[frm.index("Begin MSDBCtls.DBList DBList1"):]
    lblock = lblock[:lblock.index("   End")]
    assert 'DataSource      =   "Data1"' in lblock and "RowSource" not in lblock and "Bindings" in lblock, lblock
    frx = open(os.path.join(d, "Form1.frx"), "rb").read()
    offs = sorted(int(x, 16) for x in re.findall(r'"Form1\.frx":([0-9A-Fa-f]+)', frm))
    def rec(prop, block):
        o = int(re.search(prop + r'\s+=\s+"Form1\.frx":([0-9A-Fa-f]+)', block).group(1), 16)
        nxt = [x for x in offs if x > o]
        return frx[o:nxt[0] if nxt else len(frx)]
    props = dict(OB.decode(rec("OleObjectBlob", grid)))
    assert props["Caption"] == "People" and props["AllowAddNew"] == -1 and props["Split0.MarqueeStyle"] == 3 and \
        props["_LayoutType"] == 4 and props["Columns.Count"] == 2 and props["Columns(0).DataField"] == "ID" and \
        props["Columns(0).Alignment"] == 2, props
    assert OB.bindings(rec("Bindings", grid)) == [(9, "Data1")]
    assert OB.bindings(rec("Bindings", lblock)) == [(3, "Data2")]
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "out.txt")).read().strip()
    assert out == "People|True|3|2|Number|ID|1000|2|2|Anna|Alpha", out
    done(w)


def t_dfmt(d):
    from lbstudio.dfmtdialog import DataFormatDialog, CATS
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    t1 = f.place_new("TextBox", QRect(8, 8, 120, 24), None)
    t2 = f.place_new("TextBox", QRect(8, 40, 120, 24), None)
    assert t1 is not None and t2 is not None
    pdf = V.prop_def("TextBox", "DataFormat")
    assert pdf is not None and pdf.kind == "dataformat", pdf
    dlg = DataFormatDialog(w, "Text1", None)        # Number: 2 decimal places, the 1000 separator
    dlg.cats.setCurrentRow(CATS.index("Number"))
    dlg.w["Number"]["dec"].setValue(2)
    dlg.w["Number"]["thou"].setChecked(True)
    v1 = dlg.chosen()
    assert v1["Type"] == 1 and v1["Format"] == "#,##0.00" and v1["SubFormatType"] == 1 and v1["LCID"] == 1033, v1
    w.props.show_object(f.module, f, t1)
    w.props.commit(pdf, v1)
    assert V.display(pdf, w.props.value(pdf)) == "Number (#,##0.00)", V.display(pdf, w.props.value(pdf))
    dlg = DataFormatDialog(w, "Text2", None)        # Boolean: Yes / No / ?
    dlg.cats.setCurrentRow(CATS.index("Boolean"))
    dlg.w["Boolean"]["true"].setText("Yes")
    dlg.w["Boolean"]["false"].setText("No")
    dlg.w["Boolean"]["null"].setText("?")
    v2 = dlg.chosen()
    assert v2["Type"] == 5 and v2["HaveTrueFalseNull"] == 1 and v2["SubFormatType"] == 7, v2
    w.props.show_object(f.module, f, t2)
    w.props.commit(pdf, v2)
    dlg = DataFormatDialog(w, "Text2", w.props.value(pdf))   # the page opened again: what the .frm has
    assert dlg._cat() == "Boolean" and dlg.w["Boolean"]["true"].text() == "Yes" and dlg.w["Boolean"]["null"].text() == "?"
    code(w, p.module("Form1"),
         "Private Sub Form_Load()\n    Dim f As Integer\n    f = FreeFile\n"
         "    Open App.Path & \"/out.txt\" For Output As #f\n"
         "    Print #f, TypeName(Text1.DataFormat) & \"|\" & Text1.DataFormat.Type & \"|\" & Text1.DataFormat.Format & \"|\" & "
         "Text2.DataFormat.Type & \"|\" & Text2.DataFormat.TrueValue & \"|\" & Text2.DataFormat.FalseValue & \"|\" & "
         "Text2.DataFormat.NullValue\n"
         "    Close #f\n    Unload Me\nEnd Sub\n")
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Dfmt.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    b1 = frm[frm.index("Begin VB.TextBox Text1"):]
    b1 = b1[:b1.index("   End")]
    assert "BeginProperty DataFormat \n" in b1 and 'Format          =   "#,##0.00"' in b1 and \
        "Type            =   1" in b1 and "SubFormatType   =   1" in b1 and "LCID            =   1033" in b1 and \
        "TrueValue" not in b1, b1
    b2 = frm[frm.index("Begin VB.TextBox Text2"):]
    b2 = b2[:b2.index("   End")]
    assert "HaveTrueFalseNull=   1" in b2 and 'TrueValue       =   "Yes"' in b2 and 'NullValue       =   "?"' in b2, b2
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "out.txt")).read().strip()
    assert out == "IStdDataFormatDisp|1|#,##0.00|5|Yes|No|?", out
    done(w)


def t_dgcols(d):
    import re
    from lbvc.project import oleblob as OB
    from lbstudio.dgcolumns import GridColumnsDialog
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    a = f.place_new("MSAdodcLib.Adodc", QRect(8, 200, 160, 24), None)
    g = f.place_new("MSDataGridLib.DataGrid", QRect(8, 8, 240, 120), None)
    lst = f.place_new("MSDataListLib.DataList", QRect(256, 8, 100, 80), None)
    assert a is not None and g is not None and lst is not None and a.name == "Adodc1", (a, g, lst)
    w.props.show_object(f.module, f, g)
    pc = V.prop_def("DataGrid", "(Columns)")
    assert pc is not None and "(Columns)" in [r.name for r in w.props.rows]
    w.props.commit(V.prop_def("DataGrid", "DataSource"), "Adodc1")
    dlg = GridColumnsDialog(w, "DataGrid1", [], ["ID", "Name", "Age"])
    dlg._fill([{"Caption": f, "DataField": f} for f in dlg.fields])    # Retrieve Fields
    dlg.table.item(2, 0).setText("Years")
    dlg.table.item(2, 2).setText("1200")
    dlg.table.cellWidget(2, 3).setCurrentIndex(2)
    dlg.table.cellWidget(0, 5).setChecked(False)
    dlg.set_format(2, {"Type": 1, "Format": "000", "HaveTrueFalseNull": 0, "LCID": 1033, "SubFormatType": 1})
    cols = dlg.chosen()
    assert len(cols) == 3 and cols[2]["Caption"] == "Years" and cols[2]["Width"] == 1200 and cols[2]["Alignment"] == 2 \
        and not cols[0]["Visible"] and cols[2]["DataFormat"]["Format"] == "000", cols
    w.props.commit(pc, cols)
    assert V.display(pc, w.props.value(pc)) == "(3 columns)"
    back = w.props.value(pc)
    assert back[2]["DataFormat"]["Format"] == "000" and back[2]["Width"] == 1200.189 and not back[0]["Visible"], back
    w.props.show_object(f.module, f, lst)
    w.props.commit(V.prop_def("DataList", "DataFormat"), {"Type": 1, "Format": "0.0", "HaveTrueFalseNull": 0,
                                                          "LCID": 1033, "SubFormatType": 1})
    code(w, p.module("Form1"),
         "Private Sub Form_Load()\n    Dim f As Integer, c As Object\n    f = FreeFile\n"
         "    Open App.Path & \"/out.txt\" For Output As #f\n"
         "    Set c = DataGrid1.Columns(2)\n"
         "    Print #f, DataGrid1.Columns.Count & \"|\" & DataGrid1.Columns(0).Visible & \"|\" & c.Caption & \"|\" & "
         "c.DataField & \"|\" & c.DataFormat.Format & \"|\" & c.NumberFormat & \"|\" & c.Alignment & \"|\" & "
         "CLng(c.Width) & \"|\" & DataList1.DataFormat.Format\n"
         "    Close #f\n    Unload Me\nEnd Sub\n")
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Cols.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    grid = frm[frm.index("Begin MSDataGridLib.DataGrid DataGrid1"):]
    grid = grid[:grid.index("\n   End")]
    assert "ColumnCount     =   3" in grid and 'Caption         =   "Years"' in grid and \
        "BeginProperty DataFormat {6D835690-900B-11D0-9484-00A0C91110ED}" in grid and 'Format          =   "000"' in grid and \
        "SplitCount      =   1" in grid and "ColumnWidth     =   1200.189" in grid and "Alignment       =   2" in grid and \
        "Object.Visible         =   0" in grid and "Bindings" in grid and "DataSource" not in grid, grid
    lblock = frm[frm.index("Begin MSDataListLib.DataList DataList1"):]
    lblock = lblock[:lblock.index("\n   End")]
    assert "BeginProperty DataFormat {6D835690-900B-11D0-9484-00A0C91110ED}" in lblock and 'Format          =   "0.0"' in lblock, lblock
    frx = open(os.path.join(d, "Form1.frx"), "rb").read()
    o = int(re.search(r'Bindings\s+=\s+"Form1\.frx":([0-9A-Fa-f]+)', grid).group(1), 16)
    offs = sorted(int(x, 16) for x in re.findall(r'"Form1\.frx":([0-9A-Fa-f]+)', frm))
    nxt = [x for x in offs if x > o]
    assert OB.bindings(frx[o:nxt[0] if nxt else len(frx)]) == [(42, "Adodc1")]
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "out.txt")).read().strip()
    assert out == "3|False|Years|Age|000|000|2|1200|0.0", out
    done(w)


def t_coolbar(d):
    import re
    from lbstudio.coolbands import CoolBandsDialog
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    p.set_components(["ComCtl3"])                       # Project > Components: the Object= line of the .vbp
    cb = f.place_new("ComCtl3.CoolBar", QRect(0, 0, 200, 28), None)
    assert cb is not None and cb.name == "CoolBar1", cb
    t = f.place_new("TextBox", QRect(20, 4, 80, 19), f.items.get(cb))
    assert t is not None and t.parent is cb, (t, t and t.parent)
    w.props.show_object(f.module, f, cb)
    pb = V.prop_def("CoolBar", "(Bands)")
    assert pb is not None and "(Bands)" in [r.name for r in w.props.rows]
    bands = w.props.value(pb)
    assert len(bands) == 3 and bands[0]["MinHeight"] == 360 and not bands[0]["NewRow"], bands
    dlg = CoolBandsDialog(w, "CoolBar1", bands, ["Text1"])
    dlg.table.item(0, 0).setText("One")                 # Caption
    dlg.table.cellWidget(0, 2).setCurrentText("Text1")  # Child
    dlg.table.item(0, 3).setText("2000")                # Width: whole pixels -> 1995
    dlg.table.item(0, 4).setText("1500")                # MinWidth
    dlg.table.selectRow(2)
    dlg.delete()
    dlg.table.cellWidget(1, 6).setChecked(True)         # NewRow
    dlg.table.item(1, 1).setText("two")                 # Key
    dlg.table.cellWidget(1, 8).setCurrentIndex(1)       # cc3BandFixedSize
    got = dlg.chosen()
    assert len(got) == 2 and got[0]["Width"] == 1995 and got[0]["Child"] == "Text1" and got[1]["NewRow"] and \
        got[1]["Style"] == 1 and got[1]["Key"] == "two", got
    w.props.commit(pb, got)
    assert V.display(pb, w.props.value(pb)) == "(2 bands)"
    cw = int(f.root.get("ClientWidth", 4800))
    # the band: no gripper (the other band has a fixed size), 4, "One" 20 + 6, the child, 4; the row: Width - 4
    tw = (cw // 15 - 4 - 30 - 4) * 15
    geo = [int(t.get(k)) for k in ("Left", "Top", "Width", "Height")]
    assert geo == [450, 0, tw, 360] and int(cb.get("Height")) == 810, (geo, cb.get("Height"))
    code(w, p.module("Form1"),
         "Private Sub Form_Activate()\n    Dim f As Integer\n    f = FreeFile\n"
         "    Open App.Path & \"/out.txt\" For Output As #f\n"
         "    Print #f, CoolBar1.Bands.Count & \"|\" & CoolBar1.Bands(1).Child.Name & \"|\" & Text1.Left & \"|\" & "
         "Text1.Width & \"|\" & CoolBar1.Height & \"|\" & CoolBar1.RowCount & \"|\" & CoolBar1.Bands(\"two\").Style & "
         "\"|\" & CoolBar1.Bands(1).Width & \"|\" & (cc3BandFixedSize = CoolBar1.Bands(2).Style)\n"
         "    Close #f\n    Unload Me\nEnd Sub\n")
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Cool.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    assert 'Object = "{38911DA0-E448-11D0-84A3-00DD01104159}#1.1#0"; "COMCT332.OCX"' in frm, frm[:300]
    blk = frm[frm.index("Begin ComCtl3.CoolBar CoolBar1"):]
    blk = blk[:blk.index("Begin VB.TextBox")]
    for pat in (r"BandCount\s+=\s+2\s", r'Caption1\s+=\s+"One"', r'Child1\s+=\s+"Text1"', r"MinWidth1\s+=\s+1500\s",
                r"Width1\s+=\s+1995\s", r"NewRow1\s+=\s+0\s", r"NewRow2\s+=\s+-1\s", r'Key2\s+=\s+"two"',
                r"BandStyle2\s+=\s+1\s", r"Align\s+=\s+1\s", r'_Version\s+=\s+"6\.7\.9839"'):
        assert re.search(pat, blk), (pat, blk)
    assert "MinHeight3" not in blk and "Caption2" not in blk, blk
    vbp = open(os.path.join(d, "Cool.vbp"), encoding="cp1252").read()
    assert "Object={38911DA0-E448-11D0-84A3-00DD01104159}#1.1#0; COMCT332.OCX" in vbp, vbp
    w.run_start()
    wait(w)
    out = open(os.path.join(d, "out.txt")).read().strip()
    assert out == f"2|Text1|450|{tw}|810|2|1|1995|True", out
    done(w)


def t_rdc(d):
    import re
    import subprocess
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    p.set_components(["MSRDC"])
    r = f.place_new("MSRDC.MSRDC", QRect(8, 120, 160, 22), None)
    assert r is not None and r.name == "MSRDC1", r
    t = f.place_new("TextBox", QRect(8, 8, 120, 21), None)
    w.props.show_object(f.module, f, r)
    w.props.commit(V.prop_def("MSRDC", "ResultsetType"), 3)
    w.props.commit(V.prop_def("MSRDC", "LockType"), 4)
    w.props.commit(V.prop_def("MSRDC", "Prompt"), 1)
    w.props.show_object(f.module, f, t)
    w.props.commit(V.prop_def("TextBox", "DataSource"), "MSRDC1")
    w.props.commit(V.prop_def("TextBox", "DataField"), "Name")
    code(w, p.module("Form1"),
         "Private Sub Form_Load()\n"
         "    MSRDC1.Connect = \"Driver={SQLite3 ODBC Driver};Database=\" & App.Path & \"/t.db\"\n"
         "    MSRDC1.SQL = \"SELECT 1 AS X\"\n    MSRDC1.Refresh\n"
         "    MSRDC1.Connection.Execute \"CREATE TABLE P (Name VARCHAR(20))\"\n"
         "    MSRDC1.Connection.Execute \"INSERT INTO P VALUES ('Zoe')\"\n"
         "    MSRDC1.SQL = \"SELECT * FROM P\"\n    MSRDC1.Refresh\nEnd Sub\n"
         "Private Sub Form_Activate()\n    Dim f As Integer\n    f = FreeFile\n"
         "    Open App.Path & \"/out.txt\" For Output As #f\n"
         "    Print #f, Text1.Text & \"|\" & MSRDC1.ResultsetType & \"|\" & MSRDC1.Resultset.Type & \"|\" & "
         "MSRDC1.LockType & \"|\" & MSRDC1.Caption & \"|\" & (rdOpenStatic = MSRDC1.ResultsetType)\n"
         "    Close #f\n    Unload Me\nEnd Sub\n")
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Rdc.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    assert 'Object = "{F6125AB1-8AB1-11CE-A77F-08002B2F4E98}#2.0#0"; "MSRDC20.OCX"' in frm, frm[:300]
    blk = frm[frm.index("Begin MSRDC.MSRDC MSRDC1"):]
    blk = blk[:blk.index("\n   End")]
    names = re.findall(r"^\s+(\w+)\s+=", blk, re.M)
    order = ["Options", "CursorDriver", "BOFAction", "EOFAction", "RecordsetType", "LockType", "QueryType", "Prompt",
             "Appearance", "QueryTimeout", "RowsetSize", "LoginTimeout", "KeysetSize", "MaxRows", "ErrorThreshold",
             "BatchSize", "BackColor", "ForeColor", "Enabled", "ReadOnly", "Appearance", "DataSourceName",
             "RecordSource", "UserName", "Password", "Connect", "LogMessages", "Caption"]
    assert names[names.index("Options"):names.index("Caption") + 1] == order, names
    for pat in (r"RecordsetType\s+=\s+3\s", r"LockType\s+=\s+4\s", r"Prompt\s+=\s+1\s", r'Caption\s+=\s+"MSRDC1"'):
        assert re.search(pat, blk), (pat, blk)
    assert re.search(r'DataSource\s+=\s+"MSRDC1"', frm) and re.search(r'DataField\s+=\s+"Name"', frm), frm
    vbp = open(os.path.join(d, "Rdc.vbp"), encoding="cp1252").read()
    assert "Object={F6125AB1-8AB1-11CE-A77F-08002B2F4E98}#2.0#0; MSRDC20.OCX" in vbp, vbp
    try:
        drivers = subprocess.run(["odbcinst", "-q", "-d"], capture_output=True, text=True, timeout=20).stdout.lower()
    except OSError:
        drivers = ""
    if "sqlite3" in drivers:                            # F5: the program over the SQLite ODBC driver
        w.run_start()
        wait(w)
        out = open(os.path.join(d, "out.txt")).read().strip()
        assert out == "Zoe|3|3|4|MSRDC1|True", out
    done(w)


# the DataRepeater the VB6 IDE wrote (VB6 oracle f_drep3, VB-TESTS/DEV-7/f_drep3/Form1.frm)
DREP_FRM = '''   Begin MSDataRepeaterLib.DataRepeater DataRepeater1
      Height          =   2205
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   4575
      _ExtentX        =   8070
      _ExtentY        =   3889
      _StreamID       =   -1412567295
      _Version        =   393216
      RowIndicator    =   0   'False
      BackColor       =   255
      ScrollBars      =   3
      RowDividerStyle =   1
      CaptionStyle    =   0
      Caption         =   "Edited"
      IntegralHeight  =   0   'False
      BeginProperty RepeatedControlName {21FC0FC0-1E5C-11D1-A327-00AA00688B10}
         _StreamID       =   -1412567295
         _Version        =   65536
         Name            =   "RepCtl.RowCtl"
      EndProperty
      RepeaterBindings=   3
      BeginProperty RepeaterBinding(0) {7D21A594-FC9B-11D0-A320-00AA00688B10}
         _StreamID       =   -1412567295
         _Version        =   65536
         PropertyName    =   "PName"
         DataField       =   "Name"
         Key             =   "kName"
      EndProperty
      BeginProperty RepeaterBinding(1) {7D21A594-FC9B-11D0-A320-00AA00688B10}
         _StreamID       =   -1412567295
         _Version        =   65536
         PropertyName    =   "PAge"
         DataField       =   "Age"
         Key             =   "kAge"
      EndProperty
      BeginProperty RepeaterBinding(2) {7D21A594-FC9B-11D0-A320-00AA00688B10}
         _StreamID       =   -1412567295
         _Version        =   65536
         PropertyName    =   "PActive"
         DataField       =   "Active"
      EndProperty
   End'''


def t_drep(d):
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    p.set_components(["MSDataRepeaterLib"])
    r = f.place_new("MSDataRepeaterLib.DataRepeater", QRect(8, 8, 305, 147), None)
    assert r is not None and r.name == "DataRepeater1", r
    w.props.show_object(f.module, f, r)
    for name, v in (("Width", 4575), ("Height", 2205), ("Caption", "Edited"), ("CaptionStyle", 0), ("RowDividerStyle", 1), ("ScrollBars", 3),
                    ("RowIndicator", False), ("IntegralHeight", False), ("BackColor", 255),
                    ("RepeatedControlName", "RepCtl.RowCtl")):
        w.props.commit(V.prop_def("DataRepeater", name), v)
    w.props.commit(V.prop_def("DataRepeater", "(RepeaterBindings)"), [
        {"PropertyName": "PName", "DataField": "Name", "Key": "kName"},
        {"PropertyName": "PAge", "DataField": "Age", "Key": "kAge"},
        {"PropertyName": "PActive", "DataField": "Active", "Key": ""}])
    assert V.drep_name(r) == "RepCtl.RowCtl" and len(V.drep_bindings(r)) == 3, (V.drep_name(r), V.drep_bindings(r))
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Drep.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    assert 'Object = "{5C8CED40-8909-11D0-9483-00A0C91110ED}#1.0#0"; "MSDatRep.Ocx"' in frm, frm[:300]
    blk = frm[frm.index("   Begin MSDataRepeaterLib.DataRepeater DataRepeater1"):]
    blk = blk[:blk.index("\n   End") + len("\n   End")]
    got = [x.rstrip() for x in blk.splitlines()]
    exp = DREP_FRM.splitlines()
    assert got == exp, "\n".join(f"{a!r} | {b!r}" for a, b in zip(got + [''] * len(exp), exp + [''] * len(got)) if a != b)
    vbp = open(os.path.join(d, "Drep.vbp"), encoding="cp1252").read()
    assert "Object={5C8CED40-8909-11D0-9483-00A0C91110ED}#1.0#0; MSDatRep.Ocx" in vbp, vbp
    # the bindings again, one less: the blocks are written anew (the control of the designer after the save)
    f = w.current_designer()
    r = next(c for c in f.root.walk() if c.name == "DataRepeater1")
    w.props.show_object(f.module, f, r)
    w.props.commit(V.prop_def("DataRepeater", "(RepeaterBindings)"), V.drep_bindings(r)[:1])
    assert [b["PropertyName"] for b in V.drep_bindings(r)] == ["PName"] and V.drep_name(r) == "RepCtl.RowCtl", \
        (V.drep_bindings(r), V.drep_name(r))
    done(w)


MAPI_FRM = '''   Begin MSMAPI.MAPISession MAPISession1
      Left            =   240
      Top             =   240
      _ExtentX        =   1005
      _ExtentY        =   1005
      _Version        =   393216
      DownloadMail    =   0   'False
      LogonUI         =   0   'False
      NewSession      =   -1  'True
      Password        =   "secret"
      UserName        =   "tester"
   End
   Begin MSMAPI.MAPIMessages MAPIMessages1
      Left            =   1200
      Top             =   240
      _ExtentX        =   1005
      _ExtentY        =   1005
      _Version        =   393216
      AddressEditFieldCount=   3
      AddressModifiable=   -1  'True
      AddressResolveUI=   -1  'True
      FetchSorted     =   -1  'True
      FetchUnreadOnly =   -1  'True
      AddressCaption  =   "Pick"
      AddressLabel    =   "To:"
      FetchMsgType    =   "IPM.Note"
   End'''


def t_mapi(d):
    """MAPISession and MAPIMessages as the VB6 IDE writes them (VB6 oracle f_mapi5: Form1.frm)"""
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    p.set_components(["MSMAPI"])
    s = f.place_new("MSMAPI.MAPISession", QRect(16, 16, 38, 38), None)
    m = f.place_new("MSMAPI.MAPIMessages", QRect(80, 16, 38, 38), None)
    assert s is not None and s.name == "MAPISession1" and m is not None and m.name == "MAPIMessages1", (s, m)
    w.props.show_object(f.module, f, s)
    for name, v in (("DownloadMail", False), ("LogonUI", False), ("NewSession", True), ("Password", "secret"),
                    ("UserName", "tester")):
        w.props.commit(V.prop_def("MAPISession", name), v)
    w.props.show_object(f.module, f, m)
    for name, v in (("AddressCaption", "Pick"), ("AddressEditFieldCount", 3), ("AddressLabel", "To:"),
                    ("AddressModifiable", True), ("AddressResolveUI", True), ("FetchMsgType", "IPM.Note"),
                    ("FetchSorted", True), ("FetchUnreadOnly", True)):
        w.props.commit(V.prop_def("MAPIMessages", name), v)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Mapi.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    assert 'Object = "{20C62CAE-15DA-101B-B9A8-444553540000}#1.1#0"; "msmapi32.Ocx"' in frm, frm[:300]
    got = []
    for head in ("   Begin MSMAPI.MAPISession MAPISession1", "   Begin MSMAPI.MAPIMessages MAPIMessages1"):
        assert head in frm, frm
        blk = frm[frm.index(head):]
        got += [x.rstrip() for x in blk[:blk.index("\n   End") + len("\n   End")].splitlines()]
    exp = MAPI_FRM.splitlines()
    assert got == exp, "\n".join(f"{a!r} | {b!r}" for a, b in zip(got + [''] * len(exp), exp + [''] * len(got)) if a != b)
    vbp = open(os.path.join(d, "Mapi.vbp"), encoding="cp1252").read()
    assert "Object={20C62CAE-15DA-101B-B9A8-444553540000}#1.1#0; msmapi32.Ocx" in vbp, vbp
    done(w)


AGENT_FRM = '''   Begin AgentObjectsCtl.Agent Agent1
      Left            =   600
      Top             =   480
   End
   Begin AgentObjectsCtl.Agent Agent2
      Left            =   2160
      Top             =   1320
   End'''


def t_agent17(d):
    """the Agent control (Phase 17) as the VB6 IDE writes it (VB6 oracle DEV-17/ide1: Form1.frm): Left and Top only,
    "agentctl.dll"; its properties (Name), Connected, Index, Left, RaiseRequestErrors, Tag, Top; a 32 x 32 icon"""
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    p.set_components(["AgentObjectsCtl"])
    a1 = f.place_new("AgentObjectsCtl.Agent", QRect(40, 32, 32, 32), None)
    a2 = f.place_new("AgentObjectsCtl.Agent", QRect(144, 88, 32, 32), None)
    assert a1 is not None and a1.name == "Agent1" and a2 is not None and a2.name == "Agent2", (a1, a2)
    names = [q.name for q in V.props_of("Agent")]
    assert names == ["(Name)", "Connected", "Index", "Left", "RaiseRequestErrors", "Tag", "Top"], names
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Agent.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    assert 'Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "agentctl.dll"' in frm, frm[:300]
    got = []
    for head in ("   Begin AgentObjectsCtl.Agent Agent1", "   Begin AgentObjectsCtl.Agent Agent2"):
        assert head in frm, frm
        blk = frm[frm.index(head):]
        got += [x.rstrip() for x in blk[:blk.index("\n   End") + len("\n   End")].splitlines()]
    exp = AGENT_FRM.splitlines()
    assert got == exp, "\n".join(f"{a!r} | {b!r}" for a, b in zip(got + [''] * len(exp), exp + [''] * len(got)) if a != b)
    vbp = open(os.path.join(d, "Agent.vbp"), encoding="cp1252").read()
    assert "Object={F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0; agentctl.dll" in vbp, vbp
    it = f.items[a1] if hasattr(f, "items") and isinstance(f.items, dict) else None
    if it is not None:
        assert (it.width(), it.height()) == (32, 32), (it.width(), it.height())
    done(w)


WEB_BAG = '''      ViewMode        =   0
      Offline         =   0
      Silent          =   0
      RegisterAsBrowser=   0
      RegisterAsDropTarget=   1
      AutoArrange     =   0   'False
      NoClientEdge    =   0   'False
      AlignLeft       =   0   'False
      NoWebView       =   0   'False
      HideFileNames   =   0   'False
      SingleClick     =   0   'False
      SingleSelection =   0   'False
      NoFolders       =   0   'False
      Transparent     =   0   'False
      ViewID          =   "{0057D0E0-3573-11CF-AE69-08002B2E1262}"
      Location        =   ""
   End'''


def t_appwiz92(d):
    """the Application Wizard in the IDE (phase 9.2a-3, VB6 oracle DEV-9/aw1): New Project has "VB Application
    Wizard"; the pages (SDI: Window not checked, the 17 buttons of the toolbar), Standard Forms, Form Templates,
    Resources (the String Table in the Resource Editor, not saved), Internet; Finish: the new project in the IDE,
    the profile .rwp; the designer draws the buttons of the toolbar with the pictures of the ImageList; Save, lbvc.
    Add-Ins: the "VB 6 Application Wizard" loaded gives Application Wizard... and Toolbar Wizard... (aw18). The
    Toolbar Wizard (9.2a-4, aw20 / aw21): Toolbar1 + imlToolbarIcons + Toolbar1_ButtonClick; without buttons only
    Toolbar1"""
    import subprocess
    from lbstudio import appwizgen as G
    from lbstudio.appwizard import AppWizard
    from lbstudio.tbwizard import ToolbarWizard
    from lbstudio.dialogs import NewProjectDialog
    from lbstudio.resedit import AddInManagerDialog, APPWIZ
    from lbstudio.designer import list_images
    w = MainWindow()
    w.show()
    w.S["appwiz_no_created"] = True             # no "Application Created" in the test
    npd = NewProjectDialog(w)
    items = [npd.list.item(i).text() for i in range(npd.list.count())]
    assert items[4:] == ["VB Application Wizard", "VB Wizard Manager", "ActiveX Document Dll", "ActiveX Document Exe",
                         "Addin", "Data Project", "DHTML Application", "IIS Application", "VB Enterprise Edition Controls"], items
    # (VB6 DEV-25: the wizards, then the templates; ActiveX Document Dll / Exe since Phase 56, IIS Application since 57,
    # DHTML Application since 61)
    dlg = AppWizard(w)
    assert dlg.windowTitle() == "Application Wizard - Introduction" and not dlg.b_finish.isEnabled()
    dlg.go(1)
    dlg.type_group.button(G.APP_SDI).click()
    assert dlg.hint.text() == "All windows exist at the same level."
    dlg.name.setText("Wiz1")
    dlg.go(2)
    caps = [(dlg.menu_list.item(i).text(), dlg.menu_list.item(i).checkState() == Qt.CheckState.Checked)
            for i in range(dlg.menu_list.count())]
    assert caps == [("&File", True), ("&Edit", True), ("&View", True), ("&Tools", False), ("&Window", False),
                    ("&Help", True)], caps
    dlg.menu_list.setCurrentRow(0)
    assert dlg.sub_list.count() == 18 and dlg.sub_list.item(17).text() == "E&xit" and \
        dlg.sub_list.item(16).text() == "MRU List", [dlg.sub_list.item(i).text() for i in range(dlg.sub_list.count())]
    dlg.go(3)
    assert dlg.tbed.chosen.count() == 17 and dlg.tbed.avail.item(0).text() == "[Separator]"
    assert len(dlg.tbed.preview.actions()) == 17
    dlg.go(4)
    dlg.res_group.button(1).setChecked(True)
    dlg.go(5)
    dlg.net_group.button(1).setChecked(True)
    dlg.go(6)
    dlg.form_checks["About"].setChecked(True)
    dlg.opts.templates = ["Tip of the Day"]
    dlg.go(8)
    assert not dlg.b_next.isEnabled() and dlg.b_finish.isEnabled()
    prof = os.path.join(d, "wiz.rwp")
    dlg.save_combo.addItem(prof)
    dlg.save_combo.setCurrentIndex(dlg.save_combo.count() - 1)
    dlg.finish()
    p = w.project
    assert [m.name for m in p.modules] == ["Module1", "frmMain", "frmBrowser", "frmAbout", "frmTip"], \
        [m.name for m in p.modules]
    assert p.name == "Wiz1" and (p.vbp.get("Startup") or "").strip('"') == "Sub Main"
    rwp = open(prof, encoding="cp1252").read()
    assert "ApplicationType=1" in rwp and "Resources=Yes" in rwp and "OtherForms3=1" in rwp, rwp
    ed = w.res_editor
    assert ed is not None and ed.modified and ed.res.strings[0][1000] == "&File", ed.res.strings
    d1 = w.current_designer()
    assert d1 is not None and d1.module.name == "frmMain"
    keyed, listed = list_images(d1.module, d1.root, "imlToolbarIcons")
    assert len(listed) == 13 and "bold" in keyed and keyed["new"].width() == 16, (len(listed), list(keyed))
    # F5 before Save: the copy that compiles has the String Table of the Resource Editor (AW29m)
    p.res_unsaved = ed.res.to_bytes()
    try:
        cvbp = p.write_copy(os.path.join(d, "wizcopy"))
    finally:
        p.res_unsaved = None
    assert 'ResFile32="Wiz1.RES"' in open(cvbp, encoding="cp1252").read() and p.vbp.get("ResFile32") is None
    from lbstudio.resmodel import ResFile as _Res
    assert _Res.load(os.path.join(d, "wizcopy", "Wiz1.RES")).strings[0][1000] == "&File"
    pd = os.path.join(d, "wiz")
    os.makedirs(pd)
    ed.res.save(os.path.join(pd, "Wiz1.RES"))
    from lbstudio.resedit import set_res_file
    set_res_file(p, "Wiz1.RES")
    p.save(os.path.join(pd, "Wiz1.vbp"))
    cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(pd, "Wiz1.vbp"),
                         "-o", os.path.join(pd, "Wiz1")], capture_output=True, text=True, timeout=900)
    assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
    # Add-Ins: the add-in loaded gives its two commands (aw18-01)
    assert not w.a_appwiz.isVisible() and not w.a_tbwiz.isVisible()
    am = AddInManagerDialog(w)
    am.state[APPWIZ] = [True, False, False]
    am._ok()
    w.apply_addins()
    assert w.appwiz_loaded and w.a_appwiz.text() == "Application Wizard..." and w.a_tbwiz.text() == "Toolbar Wizard..."
    # the Toolbar Wizard on a new form: three buttons
    for m in p.modules:
        m.dirty = False
    p.dirty = False
    ed.set_modified(False)
    w.new_project("Exe")
    d2 = w.current_designer()
    tw = ToolbarWizard(w, d2)
    assert tw.windowTitle() == "Toolbar Wizard - Introduction"
    tw.go(1)
    assert tw.tbed.chosen.count() == 0 and tw.tbed.avail.item(0).text() == "[Separator]"
    tw.buttons += [G.TbButton("New"), G.TbButton(""), G.TbButton("Bold")]
    tw.tbed.fill()
    assert tw.tbed.chosen.count() == 3
    tw.finish()
    names = [c.name for c in d2.root.children]
    assert names[:2] == ["Toolbar1", "imlToolbarIcons"], names
    assert "Private Sub Toolbar1_ButtonClick(ByVal Button As MSComctlLib.Button)" in d2.module.code_text()
    pd2 = os.path.join(d, "tb")
    os.makedirs(pd2)
    saves(os.path.join(pd2, "Form1.frm"), os.path.join(pd2, "Tb.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(pd2, "Form1.frm"), encoding="cp1252").read()
    for want in ("Begin MSComctlLib.Toolbar Toolbar1", 'ImageKey        =   "Bold"', "NumListImages   =   2",
                 'Object = "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.2#0"; "MSCOMCTL.OCX"',
                 "Case \"New\""):
        assert want.lower() in frm.lower(), (want, frm[:3000])
    vbp = open(os.path.join(pd2, "Tb.vbp"), encoding="cp1252").read()
    assert "object={831fdd16-0c5c-11d2-a9fc-0000f8754da1}#2.2#0; mscomctl.ocx" in vbp.lower(), vbp
    cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(pd2, "Tb.vbp"),
                         "-o", os.path.join(pd2, "Tb")], capture_output=True, text=True, timeout=900)
    assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
    # the Toolbar Wizard without buttons: Toolbar2 only (aw20)
    tw = ToolbarWizard(w, d2)
    tw.finish()
    names = [c.name for c in d2.root.children]
    assert names[0] == "Toolbar2" and "imlToolbarIcons2" not in names, names
    assert "Toolbar2_ButtonClick" not in d2.module.code_text()
    done(w)


def t_dfwiz92(d):
    """the Data Form Wizard (phase 9.2b, VB6 oracle DEV-9/df1, df2; the code of the forms is our own: dfwizgen):
    the Add-In Manager's "VB 6 Data Form Wizard" gives Add-Ins > Data Form Wizard...; the pages (Access, Single
    Record / ADO Code on Customers, MS Chart only with ADO Code); Finish: the form in the project with the ADO
    reference, the profile .rwp; the other layouts and bindings from their settings (a class with the member
    "Primary", Master/Detail with MSDataShape, Grid with the ADO Data Control, MS HFlexGrid, MS Chart); lbvc and the
    program: the first record in the text boxes and "Record 1 of 2" from the start, the class's records, the detail
    grid of the master's record, the rows of the grids and of the chart. The Application Wizard's Data Access Forms:
    the settings of Create New Form..., in its report"""
    import subprocess
    from lbstudio import dfwizgen as G
    from lbstudio.dfwizard import DataFormWizard, add_to_project, page_keys
    from lbstudio.resedit import AddInManagerDialog, DFWIZ
    w = MainWindow()
    w.show()
    w.S["dfwiz_no_created"] = True              # no "Data Form Created" in the test
    p = w.project
    w.add_module("Module")
    code(w, p.module("Module1"), MAKE_DB + "\nSub Main()\n    MakeDb\nEnd Sub\n")
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Dfw.vbp"))
    assert w.save_project_as()
    w.run_start()                               # the database of the wizard
    wait(w)
    db = os.path.join(d, "ide.mdb")
    assert os.path.isfile(db)
    # ---- Add-Ins
    assert not w.a_dfwiz.isVisible()
    am = AddInManagerDialog(w)
    am.state[DFWIZ] = [True, False, False]
    am._ok()
    w.apply_addins()
    assert w.dfwiz_loaded and w.a_dfwiz.isVisible() and w.a_dfwiz.text() == "Data Form Wizard..."
    # ---- the pages
    dlg = DataFormWizard(w)
    assert dlg.windowTitle() == "Data Form Wizard - Introduction" and not dlg.b_finish.isEnabled()
    dlg.step(1)
    assert dlg.windowTitle() == "Data Form Wizard - Database Type"
    assert [dlg.dbtype_list.item(i).text() for i in range(dlg.dbtype_list.count())] == ["Access", "Remote(ODBC)"]
    dlg.dbtype_list.setCurrentRow(0)
    dlg.step(1)
    assert dlg.windowTitle() == "Data Form Wizard - Database"
    dlg.db_name.setText(db)
    dlg.step(1)
    assert dlg.windowTitle() == "Data Form Wizard - Form", dlg.windowTitle()
    dlg.form_name.setText("frmCust")
    dlg.layout_list.setCurrentRow(G.L_CHART)    # VB6 df1-10: MS Chart only with ADO Code
    assert not dlg.bind_group.button(G.B_ADODC).isEnabled() and not dlg.bind_group.button(G.B_CLASS).isEnabled()
    assert dlg.bind_group.checkedId() == G.B_CODE
    dlg.layout_list.setCurrentRow(G.L_FLEX)     # VB6 df2-10: MS HFlexGrid without Class
    assert dlg.bind_group.button(G.B_ADODC).isEnabled() and not dlg.bind_group.button(G.B_CLASS).isEnabled()
    dlg.layout_list.setCurrentRow(G.L_SINGLE)
    dlg.bind_group.button(G.B_CODE).setChecked(True)
    dlg.step(1)
    assert dlg.windowTitle() == "Data Form Wizard - Record Source"
    assert [dlg.src.source.itemText(i) for i in range(dlg.src.source.count())] == ["Customers", "Orders"]
    dlg.src.source.setCurrentIndex(0)
    dlg.src.source_chosen()
    assert dlg.src.fields() == ["CustID", "Name", "Country"], dlg.src.fields()
    dlg.src.sort.setCurrentIndex(dlg.src.sort.findText("Name"))
    dlg.picker_changed()
    assert dlg.b_finish.isEnabled()
    dlg.step(1)
    assert dlg.windowTitle() == "Data Form Wizard - Control Selection" and not dlg.cb_datacontrol.isEnabled()
    dlg.step(1)
    assert dlg.windowTitle() == "Data Form Wizard - Finished!" and not dlg.b_next.isEnabled()
    prof = os.path.join(d, "dfw.rwp")
    dlg.save_combo.addItem(prof)
    dlg.save_combo.setCurrentIndex(dlg.save_combo.count() - 1)
    dlg.finish()
    m = p.module("frmCust")
    assert m is not None and m.dirty and dlg.created is m
    assert "{00000205-0000-0010-8000-00aa006d2ea4}" in "".join(v or "" for k, v in p.vbp.entries).lower()
    rwp = open(prof, encoding="cp1252").read()
    assert "[VB 6 Data Form Wizard]" in rwp and "BindType=1" in rwp and "FormLayout=0" in rwp and db in rwp, rwp
    back = G.load_profile(prof)
    assert back.binding == G.B_CODE and back.database == db and back.buttons["Delete"]
    assert page_keys(back) == ["intro", "dbtype", "database", "form", "source", "controls", "finished"]
    # ---- the other layouts and bindings
    def form(name, layout, binding, source, fields, sort=""):
        df = G.DataForm()
        df.database, df.name, df.layout, df.binding = db, name, layout, binding
        df.source, df.fields, df.sort = source, fields, sort
        return df
    df = form("frmCls", G.L_SINGLE, G.B_CLASS, "Orders", ["OrderID", "CustID", "Amount"], "OrderID")
    add_to_project(w, df)
    assert p.module("clsOrders") is not None and p.module("clsOrders").kind == "Class"
    df = form("frmMD", G.L_MD, G.B_CODE, "Customers", ["CustID", "Name"], "CustID")
    df.detail_source, df.detail_fields, df.master_key, df.detail_key = "Orders", ["OrderID", "Amount"], "CustID", "CustID"
    assert page_keys(df)[4:7] == ["master", "detail", "relation"]
    add_to_project(w, df)
    add_to_project(w, form("frmGrid", G.L_GRID, G.B_ADODC, "Orders", ["OrderID", "CustID", "Amount"]))
    df = form("frmFlex", G.L_FLEX, G.B_CODE, "Customers", ["CustID", "Name", "Country"], "CustID")
    df.grid_style, df.col_widths = 1, {"Country": 0}
    add_to_project(w, df)
    df = form("frmChart", G.L_CHART, G.B_CODE, "Orders", ["CustID", "Amount"])
    df.chart_x, df.chart_y, df.chart_agg, df.chart_style = "CustID", "Amount", 4, 1
    df.captions = {"Title": "Amounts"}
    assert G.check(df) is None
    df.chart_y = "CustID"
    assert "one axis" in G.check(df)
    df.chart_y = "Amount"
    add_to_project(w, df)
    libs = p.components()
    for k in ("MSAdodcLib", "MSDataGridLib", "MSHierarchicalFlexGridLib", "MSChart20Lib"):
        assert k in libs, libs
    assert p.vbp.get("RemoveUnusedControlInfo") is None   # the chart on the form, with its OleObjectBlob
    # a chart drawn in the designer: its OleObjectBlob at once (no _ExtentX), its new size in it when it is saved
    from lbvc.project.chartblob import is_chart_blob, geometry
    from lbstudio.designer import set_prop as dset
    w.open_designer(p.module("frmChart"))
    f = w.current_designer()
    ch = f.place_new("MSChart20Lib.MSChart", QRect(8, 8, 120, 80), None)
    assert ch is not None and ch.name == "MSChart1" and ch.prop("_ExtentX") is None, ch
    assert is_chart_blob(ch.get("OleObjectBlob").data)
    dset(ch, "Width", 3000)
    dset(ch, "Height", 2000)
    # ---- the program
    code(w, p.module("Module1"), MAKE_DB + """
Sub Main()
    Dim f As Integer
    MakeDb
    f = FreeFile
    Open App.Path & "/out.txt" For Output As #f
    Load frmCust
    Print #f, frmCust.txtField(1).Text & "|" & frmCust.lblStatus.Caption
    Load frmCls
    Print #f, frmCls.txtField(0).Text & "|" & frmCls.lblStatus.Caption
    Load frmMD
    Print #f, frmMD.txtField(0).Text & "|" & frmMD.grdDetail.ApproxCount
    Load frmGrid
    Print #f, CStr(frmGrid.grdData.ApproxCount)
    Load frmFlex
    Print #f, frmFlex.flxData.Rows & "|" & frmFlex.flxData.ColWidth(2)
    Load frmChart
    Print #f, frmChart.chtData.RowCount & "|" & frmChart.chtData.TitleText
    frmChart.MSChart1.Row = 1: frmChart.MSChart1.Column = 1
    Print #f, frmChart.MSChart1.RowCount & "|" & frmChart.MSChart1.Plot.SeriesCollection(1).DataPoints(-1).Brush.FillColor.Red & "|" & frmChart.MSChart1.Data
    Close #f
    End
End Sub
""")
    assert w.save_project()
    for n in ("frmCust.frm", "clsOrders.cls", "frmMD.frm", "frmChart.frm"):
        assert os.path.isfile(os.path.join(d, n)), n
    # the charts: their state in the .frx (VB6 cannot load an MSChart without it), no _ExtentX in the .frm
    import re
    ft = open(os.path.join(d, "frmChart.frm"), encoding="cp1252").read()
    offs = [int(x, 16) for x in re.findall(r'OleObjectBlob   =   "frmChart.frx":([0-9A-F]{4})', ft)]
    assert len(offs) == 2 and "_ExtentX" not in ft, ft[:1500]
    frx = open(os.path.join(d, "frmChart.frx"), "rb").read()
    geos = [geometry(frx[o:]) for o in offs]
    assert all(is_chart_blob(frx[o:]) for o in offs), geos
    assert (60, 60, 6360, 3840) in geos and sorted(g[2:] for g in geos)[0] == (3000, 2000), geos
    cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(d, "Dfw.vbp"),
                         "-o", os.path.join(d, "Dfw")], capture_output=True, text=True, timeout=900)
    assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
    out = os.path.join(d, "out.txt")
    if os.path.exists(out):
        os.remove(out)
    w.run_start()
    wait(w, 120)
    got = open(out, encoding="cp1252").read().splitlines()
    assert got == ["Alfreds|Record 1 of 2", "10|Record 1 of 3", "ALFKI|2", "3", "3|0", "2|Amounts", "5|255|30"], got
    # ---- the Application Wizard's Data Access Forms: the settings of Create New Form..., in its report
    from lbstudio.appwizard import AppWizard
    from lbstudio import appwizgen as AG
    aw = AppWizard(w)
    df = form("frmOrders", G.L_GRID, G.B_CODE, "Orders", ["OrderID", "Amount"])
    aw.opts.data_forms.append(df)
    aw.fill_data_forms()
    assert aw.data_list.count() == 1 and aw.chosen_data_forms() == [df]
    assert "Data forms: frmOrders (Orders)" in AG.summary(aw.opts)
    aw.reject()
    done(w)


def _cb_select(cb, *path):
    """the class of the tree of the Class Builder at that path from Project1"""
    it = cb.tree.topLevelItem(0)
    for n in path:
        it = next(it.child(i) for i in range(it.childCount()) if it.child(i).text(0) == n)
    cb.tree.setCurrentItem(it)
    return it


def _cb_tree(cb):
    out = []

    def walk(it, depth):
        out.append("  " * depth + it.text(0))
        for i in range(it.childCount()):
            walk(it.child(i), depth + 1)
    walk(cb.tree.topLevelItem(0), 0)
    return out


def _cb_rows(cb, tab=3):
    t = cb.lists[tab]
    return [" | ".join(t.topLevelItem(i).text(k) for k in range(t.columnCount())).rstrip(" |")
            for i in range(t.topLevelItemCount())]


def _cb_member(cb, name, tab=3):
    cb.tabs.setCurrentIndex(tab)
    t = cb.lists[tab]
    it = next(t.topLevelItem(i) for i in range(t.topLevelItemCount()) if t.topLevelItem(i).text(0) == name)
    t.setCurrentItem(it)
    return it.member


def _cb_prop(cb, c, name, type_, decl="public", default=False, desc=""):
    pb = cb.new_property()
    pb.name.setText(name)
    pb.type.setCurrentText(type_)
    {"public": pb.rb_public, "friend": pb.rb_friend, "var": pb.rb_var}[decl].setChecked(True)
    pb.cb_default.setChecked(default)
    pb.desc.setPlainText(desc)
    assert pb.apply(), pb.messages
    return cb.add_member(c, pb.result_member)


DOW_DB = """Sub MakeDb()
    Dim e As Object, db As Object, p As String
    p = App.Path & "\\dow.mdb"
    If Dir(p) <> "" Then Exit Sub
    Set e = CreateObject("DAO.DBEngine.36")
    Set db = e.CreateDatabase(p, ";LANGID=0x0409;CP=1252;COUNTRY=0", 64)
    db.Execute "CREATE TABLE Authors (Au_ID LONG CONSTRAINT PrimaryKey PRIMARY KEY, Author TEXT(50), YearBorn SHORT)"
    db.Execute "INSERT INTO Authors VALUES (1, 'Jacobs', 1950)"
    db.Execute "INSERT INTO Authors (Au_ID, Author) VALUES (2, 'Metzger')"
    db.Execute "INSERT INTO Authors VALUES (3, 'Boddie', 1960)"
    db.Execute "INSERT INTO Authors (Au_ID, Author) VALUES (4, 'Last')"
    db.Execute "CREATE TABLE Publishers (PubID LONG CONSTRAINT PrimaryKey PRIMARY KEY, Name TEXT(50))"
    db.Execute "INSERT INTO Publishers VALUES (1, 'Pub One')"
    db.Execute "INSERT INTO Publishers VALUES (2, 'Pub Two')"
    db.Execute "CREATE TABLE Titles (ISBN TEXT(20) CONSTRAINT PrimaryKey PRIMARY KEY, Title TEXT(50), PubID LONG)"
    db.Execute "INSERT INTO Titles VALUES ('A1', 'First', 1)"
    db.Execute "INSERT INTO Titles (ISBN, Title) VALUES ('B2', 'Second')"
    db.Execute "INSERT INTO Titles VALUES ('C3', 'Third', 2)"
    db.Close
End Sub

' the rows of Authors after the form is gone: its user controls, their classes and their connections are closed (Jet
' shows another connection what one wrote when it is closed: VB6 oracle do2)
Sub ShowDb()
    Dim cn As Object, r As Object, f As Integer
    f = FreeFile
    Open App.Path & "/out.txt" For Append As #f
    Set cn = CreateObject("ADODB.Connection")
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & App.Path & "\\dow.mdb"
    Set r = cn.Execute("SELECT Au_ID, Author, YearBorn FROM Authors ORDER BY Au_ID")
    Do While Not r.EOF
        Print #f, "db " & r("Au_ID") & "|" & r("Author") & "|" & r("YearBorn")
        r.MoveNext
    Loop
    cn.Close
    Close #f
End Sub
"""


def t_api94(d):
    """the API Viewer (phase 9.4, VB6 oracle DEV-9 api-w; our database LBAPI.TXT of tools/mkapi.py): the Add-In
    Manager's "VB 6 API Viewer" gives Add-Ins > API Viewer; a text file: API Type, the first letters, Add (a Declare,
    a Constant with its value, a Type), Declare Scope for all the selected items, Line Item / Full Text, Remove at the
    caret, Copy, Insert into a module (the end of its declarations, before its procedures; "This will Insert the
    selected items into: ..."); Convert Text to Database and the database (its order, the hint); the procedures the
    runtime carries out on Linux; the viewer on its own (no Insert); F5 with the inserted code"""
    from lbstudio import apimodel as A
    from lbstudio.apiviewer import ApiViewer, insert_msg, COPIED, SEARCH_HINT, LINUX_OK, TITLE
    from lbstudio.resedit import AddInManagerDialog, APIVIEW, ADDINS
    assert os.path.isfile(A.default_file()), "tools/mkapi.py first: " + A.default_file()
    w = MainWindow()
    w.show()
    p = w.project
    assert not w.a_apiview.isVisible() and any(n == APIVIEW and desc for n, desc in ADDINS)
    assert w.a_visdata.isEnabled()          # (Add-Ins > Visual Data Manager...: phase 12.4, t_visdata12)
    am = AddInManagerDialog(w)
    am.state[APIVIEW] = [True, False, False]
    am._ok()
    w.apply_addins()
    assert w.apiviewer_loaded and w.a_apiview.isVisible() and w.a_apiview.text() == "API Viewer"
    v = ApiViewer(w, quiet=True)
    w._apiviewer = v
    v.show()
    assert v.windowTitle() == TITLE and not v.b_add.isEnabled() and not v.scope_box.isEnabled()
    assert not v.a_convert.isEnabled() and not v.b_insert.isHidden() and v.kind.currentText() == "Declares"
    assert [v.kind.itemText(i) for i in range(v.kind.count())] == ["Constants", "Declares", "Types"]
    assert v.load(A.default_file())
    assert v.windowTitle() == "%s - %s" % (TITLE, A.default_file()) and v.a_convert.isEnabled()
    assert v.avail.count() > 3000 and v.statusBar().currentMessage() == ""
    assert v.avail.currentRow() < 0 and not v.b_add.isEnabled()      # (nothing chosen yet)
    names = [v.avail.item(i).text() for i in range(v.avail.count())]
    assert names == sorted(names, key=str.lower)
    v.find.setText("GetWin")
    assert v.selected_name().lower().startswith("getwin")
    v.avail.setCurrentRow(v._names.index("GetWindowText"))
    assert v.b_add.isEnabled() and v.add()
    assert v.selected.toPlainText() == ('Public Declare Function GetWindowText Lib "user32" Alias "GetWindowTextA" '
                                        '(ByVal hWnd As Long, ByVal lpString As String, ByVal nMaxCount As Long) '
                                        'As Long'), v.selected.toPlainText()
    assert not v.b_remove.isEnabled() and v.b_clear.isEnabled() and v.b_copy.isEnabled() and v.b_insert.isEnabled()
    v.find.setText("GetTickC")
    assert v.selected_name() == "GetTickCount" and v.statusBar().currentMessage() == LINUX_OK
    v.add()
    v.kind.setCurrentText("Constants")
    v.find.setText("WM_SETT")
    assert v.selected_name() == "WM_SETTEXT" and v.avail.currentItem().text() == "WM_SETTEXT = &HC"
    v.add()
    v.kind.setCurrentText("Types")
    v.find.setText("REC")
    assert v.selected_name().upper().startswith("REC")
    v.find.setText("RECT")
    assert v.selected_name() == "RECT"
    v.add()
    assert not v.add() or len(v.sel.items) == 4           # (the same item once)
    v.rb_private.setChecked(True)
    t = v.selected.toPlainText().split("\n")
    assert t[0].startswith("Private Declare Function GetWindowText ") and t[1] == ""
    assert t[2] == 'Private Declare Function GetTickCount Lib "kernel32" () As Long' and t[4] == \
        "Private Const WM_SETTEXT = &HC", t
    assert t[6:] == ["Private Type RECT", "    left As Long", "    top As Long", "    right As Long",
                     "    bottom As Long", "End Type"], t
    v.a_line.trigger()
    assert v.selected.toPlainText() == "GetWindowText\nGetTickCount\nWM_SETTEXT\nRECT"
    v.a_full.trigger()
    # Remove: the item at the caret
    v.selected.setFocus()
    from PyQt6.QtGui import QTextCursor
    c = QTextCursor(v.selected.document().findBlockByNumber(2))     # (the line of GetTickCount, not a wrapped one)
    v.selected.setTextCursor(c)
    app.processEvents()
    assert not v.b_remove.isEnabled()                   # (only an item chosen by the user)
    QTest.mouseClick(v.selected.viewport(), Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier,
                     v.selected.cursorRect(c).center())
    app.processEvents()
    assert v.b_remove.isEnabled() and v.sel.item_at_line(v.cursor_line()) == 1 and v.remove()
    assert [n for _k, n in v.sel.items] == ["GetWindowText", "WM_SETTEXT", "RECT"]
    v.copy()
    clip = QApplication.clipboard().text()
    assert v.statusBar().currentMessage() == COPIED and clip.startswith("Private Declare Function GetWindowText ")
    assert "\r\n\r\nPrivate Const WM_SETTEXT = &HC\r\n\r\nPrivate Type RECT" in clip, clip
    # Insert: into Module1 (empty), then into Form1 before Form_Load
    w.add_module("Module")
    m = p.module("Module1")
    w.select_in_tree(m)
    v.sel.clear()
    v.kind.setCurrentText("Declares")
    v.find.setText("GetTickCount")
    v.add()
    v.kind.setCurrentText("Constants")
    v.find.setText("WM_SETTEXT")
    v.add()
    v.kind.setCurrentText("Types")
    v.find.setText("RECT")
    v.add()
    assert v.insert() and v.messages[-1] == insert_msg("Module1")
    w._sync_editors()
    lines = m.code_text().replace("\r\n", "\n").split("\n")
    assert lines[:3] == ['Private Declare Function GetTickCount Lib "kernel32" () As Long', "",
                         "Private Const WM_SETTEXT = &HC"], lines
    code(w, m, m.code_text().replace("\r\n", "\n") +
         "\nSub Main()\n    Dim r As RECT\n    r.right = 5\n    Open App.Path & \"/api.txt\" For Output As #1\n"
         "    Print #1, CStr(GetTickCount() <> 0) & \" \" & CStr(r.right) & \" \" & CStr(WM_SETTEXT)\n"
         "    Close #1\nEnd Sub\n")
    v.sel.clear()
    v.kind.setCurrentText("Constants")
    v.find.setText("SW_SHOW")
    v.add()
    assert v.insert() and v.messages[-1] == insert_msg("Module1")
    w._sync_editors()
    lines = m.code_text().replace("\r\n", "\n").split("\n")
    k = lines.index("End Type")
    assert lines[k + 1:k + 5] == ["", "Private Const SW_SHOW = 5", "", "Sub Main()"], lines
    f = p.module("Form1")
    code(w, f, "Option Explicit\n\nPrivate Sub Form_Load()\n\nEnd Sub\n")
    w.select_in_tree(f)
    assert v.insert() and v.messages[-1] == insert_msg("Form1")
    w._sync_editors()
    assert f.code_text().replace("\r\n", "\n") == ("Option Explicit\n\nPrivate Const SW_SHOW = 5\n\n"
                                                      "Private Sub Form_Load()\n\nEnd Sub\n"), f.code_text()
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Api.vbp"))
    assert w.save_project_as()
    w.run_start()
    wait(w)
    with open(os.path.join(d, "api.txt")) as fh:
        assert fh.read().split() == ["True", "5", "12"]
    # Convert Text to Database: the database, loaded (its order: as it was written; the hint of the list)
    db = os.path.join(d, "LBAPI.db")
    assert v.convert(db) and os.path.isfile(db) and not v.data.is_text and not v.a_convert.isEnabled()
    assert v.statusBar().currentMessage() == SEARCH_HINT and v.windowTitle() == "%s - %s" % (TITLE, db)
    assert v.data.count() > 30000 and settings.S["apiviewer_last"] == db
    v.kind.setCurrentText("Declares")
    v.find.setText("SendMessage")
    assert v.selected_name() == "SendMessage"
    # View > Load Last File: the next viewer opens with it
    v.a_load_last.trigger()
    assert settings.S["apiviewer_load_last"]
    v2 = ApiViewer(None, settings.S, quiet=True)
    assert v2.loaded and v2.data.path == db and v2.b_insert.isHidden()    # (on its own: no Insert)
    v2.a_load_last.trigger()
    assert not settings.S["apiviewer_load_last"]
    v2.close()
    # unloading the add-in closes the viewer
    am = AddInManagerDialog(w)
    am.state[APIVIEW] = [False, False, False]
    am._ok()
    w.apply_addins()
    assert not w.a_apiview.isVisible() and not v.isVisible()
    done(w)


def t_dowiz92(d):
    """the Data Object Wizard (phase 9.2f, VB6 oracle DEV-9/do1; the code is our own: dowizgen): the Add-In
    Manager's "VB 6 Data Object Wizard" gives Add-Ins > VB 6 Data Object Wizard; a project without a Data
    Environment; the DataEnvironment designer does not run an action query to get its fields (an INSERT added a
    row); a class: Select Data Environment Command (a command not chosen, a field with a space, a command without
    fields), Define Class Field Information, Define Lookup Table Information (Add, the same field again), Define and
    Map Insert / Update / Delete (the parameters by name, one without a field), Finished! (no name), the modules
    (clsDow once, rsclsX, VB_Ext_KEY as VB6's, the references); a user control: Select the Data Class to Use (the
    data classes under their commands, read from their VB_Ext_KEY), Select User Control Type, Map Class Properties
    (the defaults: the key (None), a lookup ComboBox), Enter User Control Name (a name taken), Single Record,
    ListBox, Data Grid (MSDataGridLib); lbvc and the program: the controls on Form1 move through the rows (as VB6's
    do1: MoveNext, MoveLast, MoveToPK, MoveFirst; a Print # in the expression of a Print #), a lookup's descriptor,
    a row changed, added and deleted through the commands of the Data Environment"""
    import subprocess
    from lbstudio import dowizgen as G
    from lbstudio import dsrmodel as M
    from lbstudio.dowizard import DOWizard, UC_PAGES
    from lbstudio.resedit import AddInManagerDialog, DOWIZ, ADDINS
    w = MainWindow()
    w.show()
    p = w.project
    assert not w.a_dowiz.isVisible() and any(n == DOWIZ and desc for n, desc in ADDINS)
    am = AddInManagerDialog(w)
    am.state[DOWIZ] = [True, False, False]
    am._ok()
    w.apply_addins()
    assert w.dowiz_loaded and w.a_dowiz.isVisible() and w.a_dowiz.text() == "VB 6 Data Object Wizard"
    wz = DOWizard(w, quiet=True)
    assert wz.windowTitle() == "Data Object Wizard - Introduction" and not wz.b_finish.isEnabled()
    wz.step(1)
    assert wz.key == "create" and wz.rb_class.isChecked()
    wz.step(1)
    assert wz.key == "create" and wz.messages[-1] == G.NO_DE, wz.messages
    wz.reject()
    # ---- the database, the Data Environment
    w.add_module("Module")
    # (Jet commits a connection's changes for the other connections within half a second, and the OLE DB pool keeps
    # the connection of the classes open: ShowDb waits - VB6 oracle do2)
    code(w, p.module("Module1"), DOW_DB + "\nSub Main()\n    Dim fm As Form, t As Single\n    MakeDb\n    Load Form1\n"
                                          "    For Each fm In Forms\n        Unload fm\n    Next\n"
                                          "    Set Form1 = Nothing\n    t = Timer\n"
                                          "    Do While Timer - t < 2 And Timer >= t\n        DoEvents\n    Loop\n"
                                          "    ShowDb\nEnd Sub\n")
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Dow.vbp"))
    assert w.save_project_as()
    w.run_start()
    wait(w)
    db = os.path.join(d, "dow.mdb")
    assert os.path.isfile(db)
    w.add_module("DataEnvironment")
    dem = p.module("DataEnvironment1")
    de = w.design_windows[dem].widget()
    conn = de.model.conns[0]
    de.cpage.show_conn(conn)
    de.cpage.cs.setText(f"Provider=Microsoft.Jet.OLEDB.4.0;Data Source={db}")
    de.cpage.apply()

    def command(name, sql, params=()):
        de.add_command(False)
        c = de.model.cmds[-1]
        pg = de.mpage
        pg.show_cmd(c)
        pg.name.setText(name)
        pg.rb_sql.setChecked(True)
        pg.sql.setPlainText(sql)
        for n, t, s in params:
            pg._param_row(M.Param(n, t, s))
        pg.apply()
        return c
    command("Command1", "SELECT Au_ID, Author, YearBorn FROM Authors ORDER BY Au_ID")
    ins = command("AuInsert", "INSERT INTO Authors (Au_ID, Author, YearBorn) VALUES (?, ?, ?)",
                  [("Au_ID", 3, 4), ("Author", 202, 50), ("YearBorn", 2, 2)])
    assert ins.fields == [] and [x.name for x in ins.params] == ["Au_ID", "Author", "YearBorn"]
    command("AuUpdate", "UPDATE Authors SET Author = ?, YearBorn = ? WHERE Au_ID = ?",
            [("Author", 202, 50), ("YearBorn", 2, 2), ("Au_ID", 3, 4)])
    command("AuDelete", "DELETE FROM Authors WHERE Au_ID = ?", [("Au_ID", 3, 4)])
    command("BadDelete", "DELETE FROM Authors WHERE Au_ID = ?", [("Param1", 3, 4)])
    command("TitleList", "SELECT ISBN, Title, PubID FROM Titles ORDER BY ISBN")
    command("PubList", "SELECT PubID, Name FROM Publishers ORDER BY PubID")
    sp = command("Spaced", "SELECT Author AS [Author Name] FROM Authors")
    c1 = de.model.command("Command1")
    assert [(n, t) for n, t, _s, _p in c1.fields] == [("Au_ID", 3), ("Author", 202), ("YearBorn", 2)], c1.fields
    assert [f[0] for f in sp.fields] == ["Author Name"]
    assert [m.name for m, _de in G.data_environments(p)] == ["DataEnvironment1"]

    def texts(tree):
        return [it.text(0) for it in DOWizard._items(tree)]
    # ---- a class: Authors with its Insert / Update / Delete commands
    wz = DOWizard(w, quiet=True)
    wz.step(1)
    wz.step(1)
    assert wz.key == "command" and wz.windowTitle() == "Data Object Wizard - Select Data Environment Command"
    assert texts(wz.cmd_tree) == ["Project1", "DataEnvironment1", "Connection1", "Command1", "AuInsert", "AuUpdate",
                                  "AuDelete", "BadDelete", "TitleList", "PubList", "Spaced"], texts(wz.cmd_tree)
    wz.step(1)
    assert wz.key == "command" and wz.messages[-1] == G.NO_COMMAND
    wz.select_item(wz.cmd_tree, "Spaced")
    wz.step(1)
    assert wz.key == "command" and wz.messages[-1].startswith("The field 'Author Name' has a space"), wz.messages
    wz.select_item(wz.cmd_tree, "AuInsert")
    wz.step(1)
    assert wz.messages[-1] == G.NO_FIELDS % "AuInsert"
    wz.select_item(wz.cmd_tree, "Command1")
    wz.step(1)
    assert wz.key == "fields" and wz.windowTitle().endswith("Define Class Field Information")
    t = wz.field_table
    assert [t.item(r, 0).text() for r in range(t.rowCount())] == ["Au_ID", "Author", "YearBorn"]
    assert [(t.cellWidget(r, 1).currentText(), t.cellWidget(r, 2).currentText()) for r in range(3)] == \
        [("Yes", "No")] * 3
    wz.set_field("Au_ID", nullable=False, pk=True)
    wz.step(1)
    assert wz.key == "lookup" and [f.pk for f in wz.dc.fields] == [True, False, False]
    wz.step(1)
    assert wz.key == "insert" and [wz.chg_combo["insert"].itemText(i) for i in range(wz.chg_combo["insert"].count())] \
        == ["(None)", "AuInsert", "AuUpdate", "AuDelete", "BadDelete"]
    wz.choose_change("insert", "AuInsert")
    tb = wz.chg_table["insert"]
    assert [[tb.item(r, c).text() for c in range(3)] for r in range(tb.rowCount())] == \
        [["Au_ID", "->", "Au_ID"], ["Author", "->", "Author"], ["YearBorn", "->", "YearBorn"]]
    wz.step(1)
    assert wz.key == "update" and wz.cb_insert_as_update.isEnabled()
    wz.choose_change("update", "AuUpdate")
    wz.step(1)
    wz.choose_change("delete", "BadDelete")
    assert wz.messages[-1] == G.UNMAPPED % "Param1" and wz.dc.delete.pairs == []
    wz.choose_change("delete", "AuDelete")
    assert wz.dc.delete.pairs == [("Au_ID", "Au_ID")]
    wz.step(1)
    assert wz.key == "finished" and wz.b_finish.isEnabled() and not wz.b_next.isEnabled()
    assert wz.finish() is None and wz.messages[-1] == G.NO_CLASS_NAME
    wz.class_name.setText("clsAuthors")
    made = wz.finish()
    assert [m.name for m in made] == ["clsDow", "rsclsclsAuthors"], [m.name for m in made]
    cls = p.module("rsclsclsAuthors")
    attrs = [(a[0], a[1]) for a in cls.sf.attributes]
    for k, v in (("ClassType", "Data Class"), ("ClassRootName", "clsAuthors"), ("FieldPKAu_ID", "Yes"),
                 ("FieldNullableAu_ID", "No"), ("InsertCommandName", "AuInsert"), ("DeleteCommand_PARAMETERNAME1", "Au_ID"),
                 ("NumFKCommands", "0")):
        assert ("VB_Ext_KEY", '"%s" ,"%s"' % (k, v)) in attrs, (k, attrs)
    ct = cls.code_text()
    for s in ("Public Function MoveToPk(Au_ID As Variant) As Boolean", "Private Sub Class_GetDataMember(",
              'Set oCommand = de1.Commands("AuUpdate")', "rs(\"YearBorn\") = CInt(vValue)"):
        assert s in ct, (s, ct)
    assert "Enum EnumSaveMode" in p.module("clsDow").code_text()
    refs = [(v or "").lower() for k, v in p.vbp.entries if k == "Reference"]
    assert any("msdatsrc" in v for v in refs) and not any("msado25" in v for v in refs), refs    # one ADO (the DE's)
    # ---- a class with a lookup: Titles, PubID -> the Name of PubList
    wz = DOWizard(w, quiet=True)
    wz.step(1)
    wz.step(1)
    wz.select_item(wz.cmd_tree, "TitleList")
    wz.step(1)
    wz.set_field("ISBN", nullable=False, pk=True)
    wz.step(1)
    lk = wz.add_lookup("PubID", "PubList", "Name", "PubID")
    assert lk is not None and lk.descriptor == "PubListName" and lk.pairs == [("PubID", "PubID")]
    assert [wz.lk_table.item(0, c).text() for c in range(3)] == ["PubID", "PubList", "Name"]
    assert wz.add_lookup("PubID", "PubList", "Name", "PubID") is None and "has a lookup already" in wz.messages[-1]
    for _ in range(4):
        wz.step(1)
    assert wz.key == "finished"
    wz.class_name.setText("clsTitles")
    assert [m.name for m in wz.finish()] == ["rsclsclsTitles"]
    tt = p.module("rsclsclsTitles").code_text()
    assert "Public rsPubList As ADODB.Recordset" in tt and "Public Property Get PubListName() As Variant" in tt
    dcs = dict((m.name, dc) for m, dc in G.data_classes(p))
    assert sorted(dcs) == ["rsclsclsAuthors", "rsclsclsTitles"] and \
        [(lk.command, lk.display, lk.pairs) for lk in dcs["rsclsclsTitles"].lookups] == [("PubList", "Name", [("PubID", "PubID")])]
    # ---- the user controls
    def user_control(cls_name, kind, name=None, controls=None):
        wz = DOWizard(w, quiet=True)
        wz.step(1)
        wz.rb_uc.setChecked(True)
        assert wz.page_keys() == UC_PAGES
        wz.step(1)
        assert wz.key == "dataclass" and wz.windowTitle().endswith("Select the Data Class to Use")
        wz.select_item(wz.class_tree, cls_name)
        wz.step(1)
        assert wz.key == "uctype"
        wz.uc_radios[kind].setChecked(True)
        wz.step(1)
        assert wz.key == "map"
        t = wz.map_table
        wz.map_seen = [(t.item(r, 0).text(), t.cellWidget(r, 1).currentText()) for r in range(t.rowCount())]
        for f, k in (controls or {}).items():
            wz.set_control(f, k)
        wz.step(1)
        assert wz.key == "ucname" and wz.b_finish.isEnabled()
        if name:
            wz.uc_name.setText(name)
        return wz
    wz = DOWizard(w, quiet=True)
    wz.step(1)
    wz.rb_uc.setChecked(True)
    wz.step(1)
    assert texts(wz.class_tree) == ["Project1", "DataEnvironment1", "Connection1", "Command1", "AuInsert", "AuUpdate",
                                    "AuDelete", "BadDelete", "TitleList", "PubList", "Spaced", "rsclsclsAuthors",
                                    "rsclsclsTitles"], texts(wz.class_tree)
    wz.step(1)
    assert wz.key == "dataclass" and wz.messages[-1] == G.NO_DATA_CLASS
    wz.reject()
    wz = user_control("rsclsclsAuthors", "Single Record")
    assert wz.map_seen == [("Au_ID", "(None)"), ("Author", "TextBox"), ("YearBorn", "TextBox")], wz.map_seen
    assert wz.uc_name.text() == "clsAuthors"
    assert [m.name for m in wz.finish()] == ["uctclsAuthorsSingleRecord"]
    u1 = p.module("uctclsAuthorsSingleRecord")
    assert u1.kind == "UserControl" and [c.name for c in u1.sf.root.walk()][1:] == \
        ["txtYearBorn", "txtAuthor", "lblYearBorn", "lblAuthor"]
    assert ("VB_Ext_KEY", '"UserControlType" ,"Single Record"') in [(a[0], a[1]) for a in u1.sf.attributes]
    assert "Public Function InitclsAuthors(Optional oDataSource0 As Variant) As Object" in u1.code_text()
    wz = user_control("rsclsclsAuthors", "Single Record")
    assert wz.finish() is None and wz.messages[-1] == G.NAME_USED % "uctclsAuthorsSingleRecord"
    wz.reject()
    assert [m.name for m in user_control("rsclsclsAuthors", "ListBox").finish()] == ["uctclsAuthorsListBox"]
    wz = user_control("rsclsclsTitles", "Single Record", controls={"ISBN": "TextBox"})
    assert wz.map_seen == [("ISBN", "(None)"), ("Title", "TextBox"), ("PubID", "ComboBox")], wz.map_seen
    assert [m.name for m in wz.finish()] == ["uctclsTitlesSingleRecord"]
    names = [c.name for c in p.module("uctclsTitlesSingleRecord").sf.root.walk()][1:]
    assert names == ["cboPubID", "txtTitle", "txtISBN", "lblPubID", "lblTitle", "lblISBN"], names
    assert [m.name for m in user_control("rsclsclsTitles", "Data Grid").finish()] == ["uctclsTitlesDataGrid"]
    assert "MSDataGridLib" in p.components(), p.components()
    # ---- the program
    w.fill_tree()
    names = ["uctclsAuthorsSingleRecord", "uctclsAuthorsListBox", "uctclsTitlesSingleRecord", "uctclsTitlesDataGrid"]
    for n in names:
        assert f"{p.name}.{n}" in w.toolbox.buttons, n
    f = w.open_designer(p.module("Form1"))
    for i, n in enumerate(names):
        assert f.place_new(f"{p.name}.{n}", QRect(8, 8 + i * 110, 0, 0), None) is not None, n
    code(w, p.module("Form1"), """Private f As Integer, quiet As Boolean, cur As Object

Private Sub Form_Load()
    f = FreeFile
    Open App.Path & "/out.txt" For Output As #f
    Print #f, "load"
    uctclsAuthorsSingleRecord1.MoveNext
    uctclsAuthorsSingleRecord1.MoveLast
    Print #f, "pk " & uctclsAuthorsSingleRecord1.MoveToPK(3)
    uctclsAuthorsSingleRecord1.MoveFirst
    uctclsTitlesSingleRecord1.MoveNext
    uctclsTitlesSingleRecord1.MoveNext
    cur.Author = "Jacobs J"
    uctclsAuthorsSingleRecord1.MoveNext
    quiet = True
    uctclsAuthorsSingleRecord1.AddRecord
    cur.Au_ID = 5
    cur.Author = "New"
    cur.YearBorn = 1970
    uctclsAuthorsSingleRecord1.MoveFirst
    Print #f, "pk " & uctclsAuthorsSingleRecord1.MoveToPK(4)
    uctclsAuthorsSingleRecord1.Delete
    quiet = False
    Close #f
    f = 0
End Sub

Private Sub uctclsAuthorsSingleRecord1_MoveComplete(oDataSource As Object)
    Set cur = oDataSource
    If f = 0 Or quiet Then Exit Sub
    Print #f, "move " & oDataSource.Au_ID & "|" & oDataSource.Author & "|" & oDataSource.YearBorn & "|" & _
        oDataSource.AbsolutePosition
End Sub

Private Sub uctclsTitlesSingleRecord1_MoveComplete(oDataSource As Object)
    If f = 0 Then Exit Sub
    Print #f, "title " & oDataSource.ISBN & "|" & oDataSource.PubID & "|" & oDataSource.PubListName
End Sub

Private Sub uctclsAuthorsListBox1_ListBoxClick(Au_ID As Variant)
    If f = 0 Then Exit Sub
    Print #f, "click " & Au_ID
End Sub
""")
    assert w.save_project()                     # (Sub Main: MakeDb, Form1, ShowDb)
    cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(d, "Dow.vbp"),
                         "-o", os.path.join(d, "Dow")], capture_output=True, text=True, timeout=900)
    assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
    out = os.path.join(d, "out.txt")
    want = ["load", "move 2|Metzger||2", "move 4|Last||4", "move 1|Jacobs|1950|1", "move 2|Metzger||2",
            "move 3|Boddie|1960|3", "pk True", "move 1|Jacobs|1950|1", "title B2||(None)", "title C3|2|Pub Two",
            "move 2|Metzger||2", "pk True", "db 1|Jacobs J|1950", "db 2|Metzger|", "db 3|Boddie|1960", "db 5|New|1970"]
    try:                                        # the program lbvc made, on its own: what it says when it fails
        rp = subprocess.run([os.path.join(d, "Dow.exe" if os.name == "nt" else "Dow")], cwd=d, capture_output=True,
                            text=True, timeout=60, env=dict(os.environ, VBRT_NO_ERRBOX="1"))
        why = (rp.returncode, rp.stdout[-2000:], rp.stderr[-2000:])
    except subprocess.TimeoutExpired as ex:
        why = ("timeout", str(ex.stdout)[-2000:], str(ex.stderr)[-2000:])
    got = open(out, encoding="cp1252").read().splitlines() if os.path.isfile(out) else None
    assert got == want, (got, why)
    done(w)


def t_ppwiz92(d):
    """the Property Page Wizard (phase 9.2e, VB6 oracle DEV-9/pp1, pp2; the code is our own: ppwizgen): the Add-In
    Manager's "VB 6 Property Page Wizard" gives Add-Ins > Property Page Wizard...; a project without a user control;
    Select the Property Pages (StandardFont / StandardColor from the types of the properties, Add / Rename:
    "Property Page Name", a bad or a taken name, the order), Add Properties (the properties not on a page and not of
    the pages of the system, in the order of their names; the pages of the system cannot be changed), Finish: the
    page (the same .pag as VB6's for the same page: a CheckBox for a Boolean), PropertyPages in the .ctx, the
    VB_Invoke_Property attributes, VB_Ext_KEY; Property Page Created, the Summary Report; the PropertyPages property
    in the Properties window ("(2 Pages)", Connect Property Pages); the wizard again: it reads the pages, a page
    whose properties change is written again; lbvc and the program"""
    import subprocess
    from lbstudio import ppwizgen as G
    from lbstudio.ppwizard import PPWizard, PageNameDialog, CreatedDialog
    from lbstudio.resedit import AddInManagerDialog, PPWIZ, ADDINS
    w = MainWindow()
    w.show()
    p = w.project
    assert not w.a_ppwiz.isVisible() and any(n == PPWIZ and desc for n, desc in ADDINS)
    am = AddInManagerDialog(w)
    am.state[PPWIZ] = [True, False, False]
    am._ok()
    w.apply_addins()
    assert w.ppwiz_loaded and w.a_ppwiz.isVisible() and w.a_ppwiz.text() == "Property Page Wizard..."
    wz = PPWizard(w, quiet=True)
    wz.step(1)
    assert wz.key == "intro" and wz.messages and "user control" in wz.messages[0]
    wz.reject()
    # ---- a user control with properties of several types
    w.add_module("UserControl")
    uc = p.module("UserControl1")
    u = w.current_designer()
    u.set_client_size(3000, 1200)
    u.place_new("TextBox", QRect(8, 8, 120, 24), None)
    code(w, uc, """Private mAmount As Long, mActive As Boolean, mTitle As String, mShade As OLE_COLOR, mFont As Font

Public Property Get Amount() As Long
    Amount = mAmount
End Property

Public Property Let Amount(ByVal v As Long)
    mAmount = v
    PropertyChanged "Amount"
End Property

Public Property Get Active() As Boolean
    Active = mActive
End Property

Public Property Let Active(ByVal v As Boolean)
    mActive = v
End Property

Public Property Get Title() As String
Attribute Title.VB_Description = "The title"
    Title = mTitle
End Property

Public Property Let Title(ByVal v As String)
    mTitle = v
End Property

Public Property Get Shade() As OLE_COLOR
    Shade = mShade
End Property

Public Property Let Shade(ByVal v As OLE_COLOR)
    mShade = v
End Property

Public Property Get Font() As Font
    Set Font = mFont
End Property

Public Property Set Font(ByVal v As Font)
    Set mFont = v
End Property

Public Property Get Version() As String
    Version = "1"
End Property

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    mTitle = PropBag.ReadProperty("Title", "T")
    mAmount = PropBag.ReadProperty("Amount", 4)
End Sub
""")
    w._sync_editors()
    assert [n for n, _ in G.uc_properties(uc.code_text())] == ["Amount", "Active", "Title", "Shade", "Font"]
    # ---- the pages
    wz = PPWizard(w, quiet=True)
    assert wz.windowTitle() == "Property Page Wizard - Introduction" and not wz.b_finish.isEnabled()
    assert wz.page_keys() == ["intro", "pages", "props", "finished"]
    wz.step(1)
    assert wz.key == "pages" and wz.windowTitle().endswith("Select the Property Pages")

    def items(lst):
        return [lst.item(i).text() for i in range(lst.count())]

    def checked(lst):
        return [lst.item(i).checkState() == Qt.CheckState.Checked for i in range(lst.count())]
    assert items(wz.page_list) == ["StandardFont", "StandardColor"] and checked(wz.page_list) == [True, True]
    wz.check("StandardColor", False)
    assert not wz.model.page("StandardColor").checked
    dl = wz.add_page()
    assert isinstance(dl, PageNameDialog) and dl.windowTitle() == "Property Page Name" and \
        dl.name.text() == "PropertyPage1"
    dl.reject()
    wz.add_page("PropertyPage1")
    assert items(wz.page_list) == ["StandardFont", "StandardColor", "PropertyPage1"] and wz.b_rename.isEnabled()
    wz.rename_page("Options")
    assert wz.add_page("Bad Name") is None and wz.messages[-1] == "Invalid page name."
    assert wz.add_page("options") is None and wz.messages[-1] == "A page named 'options' already exists."
    wz.select_page("StandardFont")
    assert not wz.b_rename.isEnabled() and not wz.b_up.isEnabled()
    wz.select_page("Options")
    wz.move_page(-1)
    assert items(wz.page_list) == ["StandardFont", "Options", "StandardColor"], items(wz.page_list)
    wz.step(1)
    assert wz.key == "props" and wz.windowTitle().endswith("Add Properties") and wz.b_finish.isEnabled()
    assert items(wz.avail) == ["Active", "Amount", "Title"], items(wz.avail)
    assert [wz.tabs.tabText(i) for i in range(wz.tabs.count())] == ["StandardFont", "Options"]
    wz.select_tab("StandardFont")
    assert items(wz.tab_lists["StandardFont"]) == ["Font"] and not any(b.isEnabled() for b in wz.move_buttons)
    wz.select_tab("Options")
    assert all(b.isEnabled() for b in wz.move_buttons)
    wz.move_props(1, False, ["Title", "Active", "Amount"])
    assert items(wz.tab_lists["Options"]) == ["Title", "Active", "Amount"] and items(wz.avail) == []
    wz.move_props(-1, False, ["Amount"])
    assert items(wz.avail) == ["Amount"]
    wz.move_props(1, True)
    assert items(wz.tab_lists["Options"]) == ["Title", "Active", "Amount"]
    wz.step(1)
    assert wz.key == "finished" and wz.rb_yes.isChecked()
    made = wz.finish()
    pg = p.module("Options")
    assert [m.name for m in made] == ["Options"] and pg.kind == "PropertyPage"
    types = dict(G.uc_properties(uc.code_text()))
    want = G.page_text("Options", ["Title", "Active", "Amount"], types)
    assert pg.code_text().replace("\r\n", "\n").rstrip("\n") == \
        want.split("Attribute VB_Exposed = False\n", 1)[1].rstrip("\n")
    assert [c.name for c in pg.sf.root.walk()][1:] == ["txtAmount", "chkActive", "txtTitle", "lblAmount", "lblTitle"]
    assert "    chkActive.Value = (SelectedControls(0).Active And vbChecked)" in pg.code_text()
    assert isinstance(wz.created_dialog, CreatedDialog) and wz.created_dialog.windowTitle() == "Property Page Created"
    assert wz.summary_dialog.windowTitle() == "Property Page Wizard Summary Report"
    assert G.read_pages(uc.frx_value(uc.sf.root, "PropertyPages")) == ["StandardFont", "Options"]
    ct = uc.code_text()
    for n in ("Title", "Active", "Amount"):
        assert f'Attribute {n}.VB_ProcData.VB_Invoke_Property = "Options"' in ct, ct
    assert 'Attribute Title.VB_Description = "The title"\nAttribute Title.VB_ProcData.VB_Invoke_Property = "Options"' \
        in ct.replace("\r\n", "\n")
    assert ("VB_Ext_KEY", '"PropPageWizardRun" ,"Yes"') in [(a[0], a[1]) for a in uc.sf.attributes]
    # ---- the Properties window: PropertyPages, Connect Property Pages
    ud = w.open_designer(uc)
    w.props.show_object(uc, ud, ud.root)
    pp = V.prop_def("UserControl", "PropertyPages")
    assert V.display(pp, w.props.value(pp)) == "(2 Pages)"
    dlg = w.props._ppages_dialog(pp, answer=lambda dl: ["Options", "StandardFont", "StandardColor"])
    assert items(dlg.list) == ["StandardFont", "Options", "StandardColor", "StandardPicture", "StandardDataFormat"]
    assert checked(dlg.list) == [True, True, False, False, False]
    assert G.read_pages(uc.frx_value(uc.sf.root, "PropertyPages")) == ["Options", "StandardFont", "StandardColor"]
    w.props._ppages_dialog(pp, answer=lambda dl: ["StandardFont", "Options"])
    # ---- the wizard again: it reads the pages; a page whose properties change is written again
    wz = PPWizard(w, quiet=True)
    wz.step(1)
    assert items(wz.page_list) == ["StandardFont", "Options", "StandardColor"]
    assert checked(wz.page_list) == [True, True, False] and not wz.b_rename.isEnabled()
    assert wz.model.page("Options").props == ["Title", "Active", "Amount"]
    wz.step(1)
    assert items(wz.tab_lists["Options"]) == ["Title", "Active", "Amount"] and items(wz.avail) == []
    wz.select_tab("Options")
    wz.move_props(-1, False, ["Amount"])
    wz.go_to("finished")
    wz.rb_no.setChecked(True)
    made = wz.finish()
    assert [m.name for m in made] == ["Options"] and wz.summary_dialog is None
    assert "txtAmount" not in pg.code_text() and "Amount.VB_ProcData" not in uc.code_text()
    assert 'Attribute Title.VB_ProcData.VB_Invoke_Property = "Options"' in uc.code_text()
    # ---- the program
    f = w.open_designer(p.module("Form1"))
    c = f.place_new("Project1.UserControl1", QRect(16, 16, 0, 0), None)
    assert c is not None
    # ---- the Property Pages of the control at design time (Shift+F4; Properties in its menu)
    from lbstudio.ppdesign import bindings
    item = f.items[c]
    assert any(e and e[1] == "P&roperties" for e in w.designer_menu_items(f, item))
    dlg = w.property_pages(quiet=True)
    assert dlg.windowTitle() == "Property Pages" and [dlg.tabs.tabText(i) for i in range(dlg.tabs.count())] == \
        ["Font", "Options"]
    pw = dlg.page_widgets["Options"]
    assert pw["txttitle"].text() == "T" and not pw["chkactive"].isChecked() and "txtamount" not in pw
    assert pw["lbltitle"].text() == "Title:" and [dlg.font_props.item(i).text() for i in range(dlg.font_props.count())] == ["Font"]
    assert not dlg.b_apply.isEnabled()
    from PyQt6.QtWidgets import QLabel as _QLabel
    assert all(lab.buddy() is not None for lab in dlg.findChildren(_QLabel) if "&" in lab.text())
    assert dlg.font_name.currentText() == "MS Sans Serif"   # a font of Windows keeps its name (VB6 DEV-9/pp-linux)
    pw["txttitle"].setText("Hello")
    pw["txttitle"].textEdited.emit("Hello")
    pw["chkactive"].setChecked(True)
    assert dlg.b_apply.isEnabled()
    dlg.ok()
    assert V.value_of(c, V.prop_def("UserControl1", "Title")) == "Hello"
    assert V.value_of(c, V.prop_def("UserControl1", "Active")) is True
    b, other = bindings(pg)
    assert b == {"txttitle": ("Title", "text"), "chkactive": ("Active", "check")} and not other, (b, other)
    code(w, pg, pg.code_text() + "\nPrivate Sub PropertyPage_Initialize()\n    Caption = \"x\"\nEnd Sub\n")
    w._sync_editors()
    assert bindings(pg)[1]                      # code of its own: the page says it cannot work here
    code(w, p.module("Form1"), """Private Sub Form_Load()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "/out.txt" For Output As #f
    Print #f, UserControl11.Title & "|" & UserControl11.Amount & "|" & UserControl11.Active
    Close #f
    Unload Me
End Sub
""")
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "UserControl1.ctl"), os.path.join(d, "Options.pag"),
          os.path.join(d, "Pp.vbp"))
    assert w.save_project_as()
    ctl = open(os.path.join(d, "UserControl1.ctl"), encoding="cp1252").read()
    assert 'PropertyPages   =   "UserControl1.ctx":' in ctl and 'Attribute VB_Ext_KEY = "PropPageWizardRun" ,"Yes"' in ctl, ctl
    assert G.pages_blob(["StandardFont", "Options"]) in open(os.path.join(d, "UserControl1.ctx"), "rb").read()
    pag = open(os.path.join(d, "Options.pag"), encoding="cp1252", newline="").read()
    assert pag.replace("\r\n", "\n").startswith(G.page_text("Options", ["Title", "Active"], types).rstrip("\n")), pag
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    assert 'Title           =   "Hello"' in frm, frm
    cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(d, "Pp.vbp"),
                         "-o", os.path.join(d, "Pp")], capture_output=True, text=True, timeout=900)
    assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
    out = os.path.join(d, "out.txt")
    try:
        rp = subprocess.run([os.path.join(d, "Pp.exe" if os.name == "nt" else "Pp")], cwd=d, capture_output=True,
                            text=True, timeout=60)
        why = (rp.returncode, rp.stdout[-2000:], rp.stderr[-2000:])
    except subprocess.TimeoutExpired as ex:
        why = ("timeout", str(ex.stdout)[-2000:], str(ex.stderr)[-2000:])
    got = open(out, encoding="cp1252").read().splitlines() if os.path.isfile(out) else None
    assert got == ["Hello|4|False"], (got, why)
    done(w)


def t_axwiz92(d):
    """the ActiveX Control Interface Wizard (phase 9.2d, VB6 oracle DEV-9/ax1, ax2; the code is our own: axwizgen):
    the Add-In Manager's "VB 6 ActiveX Ctrl Interface Wizard" gives Add-Ins > ActiveX Control Interface Wizard...;
    a project without a user control; the pages (Introduction, Select Interface Members with the standard members
    chosen, Create Custom Interface Members: Add Custom Member, "Invalid Name!", a name already there, Delete; Set
    Mapping: a member of a control on the user control; Set Attributes: the unmapped members); Finish: the code
    ('MemberInfo / 'MappingInfo, Const m_def_, Dim m_, the events, Init/Read/WriteProperties); the summary report;
    the wizard again: it reads what it wrote, the changed members commented out and written again (Read Only, Not
    Available at run time, a method with arguments); lbvc and the program: the control on Form1"""
    import subprocess
    from lbstudio import axwizgen as G
    from lbstudio.axwizard import AxWizard, CustomMemberDialog, SummaryDialog
    from lbstudio.resedit import AddInManagerDialog, AXWIZ, ADDINS
    w = MainWindow()
    w.show()
    p = w.project
    # ---- Add-Ins
    assert not w.a_axwiz.isVisible()
    assert any(n == AXWIZ and desc for n, desc in ADDINS)
    am = AddInManagerDialog(w)
    am.state[AXWIZ] = [True, False, False]
    am._ok()
    w.apply_addins()
    assert w.axwiz_loaded and w.a_axwiz.isVisible() and w.a_axwiz.text() == "ActiveX Control Interface Wizard..."
    # ---- a project without a user control
    wz = AxWizard(w, quiet=True)
    assert wz.uc is None
    wz.step(1)
    assert wz.key == "intro" and wz.messages and "user control" in wz.messages[0]
    wz.reject()
    # ---- the user control: Text1, Command1
    w.add_module("UserControl")
    uc = p.module("UserControl1")
    u = w.current_designer()
    u.set_client_size(3000, 1200)
    u.place_new("TextBox", QRect(8, 8, 120, 24), None)
    u.place_new("CommandButton", QRect(8, 40, 100, 30), None)
    ctls = [(n, t) for n, t, _ in uc.controls()]       # VB6 writes the newest control first
    assert ctls == [("Command1", "CommandButton"), ("Text1", "TextBox")], ctls
    # ---- the pages
    wz = AxWizard(w, quiet=True)
    assert wz.windowTitle() == "ActiveX Control Interface Wizard - Introduction"
    assert wz.page_keys() == ["intro", "members", "custom", "mapping", "attributes", "finished"]
    assert not wz.b_back.isEnabled() and wz.b_next.isEnabled() and not wz.b_finish.isEnabled()
    assert wz.cb_skip.text() == "&Skip this screen in the future." and not wz.cb_skip.isChecked()
    wz.step(1)
    assert wz.key == "members" and wz.windowTitle().endswith("Select Interface Members") and wz.b_finish.isEnabled()

    def names(t):
        return [t.topLevelItem(i).text(0) for i in range(t.topLevelItemCount())]
    assert names(wz.chosen) == sorted(G.DEFAULT_SELECTED, key=str.lower), names(wz.chosen)
    assert "Text" in names(wz.avail) and "Text" not in names(wz.chosen)
    kinds = {wz.chosen.topLevelItem(i).text(0): wz.chosen.topLevelItem(i).text(1)
             for i in range(wz.chosen.topLevelItemCount())}
    assert kinds["Click"] == "Event" and kinds["BackColor"] == "Property" and kinds["Refresh"] == "Method", kinds
    wz.move_members(1, False, ["Text"])
    wz.move_members(-1, False, ["DblClick"])
    assert "Text" in names(wz.chosen) and "DblClick" in names(wz.avail) and "Text" not in names(wz.avail)
    wz.move_members(1, False, ["DblClick"])
    wz.step(1)
    assert wz.key == "custom" and wz.windowTitle().endswith("Create Custom Interface Members")
    dl = wz.new_custom()
    assert isinstance(dl, CustomMemberDialog) and dl.windowTitle() == "Add Custom Member"
    assert [rb.text() for rb in dl.kinds.values()] == ["&Property", "&Method", "&Event"] and dl.kind() == "property"
    dl.reject()
    wz.new_custom("Amount", "property")
    wz.new_custom("Restart", "method")
    wz.new_custom("Changed", "event")
    assert wz.new_custom("Go") is None and wz.messages[-1] == "Invalid Name!"
    assert wz.new_custom("Text") is None and wz.messages[-1] == "'Text' is already a member of the control."
    wz.new_custom("Temp", "property")
    assert names(wz.custom_list) == ["Amount", "Temp", "Restart", "Changed"]   # properties, methods, events (VB6)
    wz.custom_list.setCurrentItem(wz.custom_list.topLevelItem(1))
    assert wz.b_delete.isEnabled()
    wz.delete_custom()
    assert names(wz.custom_list) == ["Amount", "Restart", "Changed"]
    assert [wz.custom_list.topLevelItem(i).text(1) for i in range(3)] == ["Property", "Method", "Event"]
    from PyQt6.QtWidgets import QLabel
    labs = [lab for lab in wz.findChildren(QLabel) if "&" in lab.text()]
    assert len(labs) >= 10 and all(lab.buddy() is not None for lab in labs), \
        [lab.text() for lab in labs if lab.buddy() is None]                 # the & keys, not a & on the screen
    wz.step(1)
    assert wz.key == "mapping" and wz.windowTitle().endswith("Set Mapping")
    assert [wz.map_ctl.itemText(i) for i in range(wz.map_ctl.count())] == ["(None)", "Command1", "Text1", "UserControl"]
    assert names(wz.map_names) == wz.model.all_names() and "Amount" in names(wz.map_names)
    it = next(wz.map_names.topLevelItem(i) for i in range(wz.map_names.topLevelItemCount())
              if wz.map_names.topLevelItem(i).text(0) == "Text")
    wz.map_names.clearSelection()
    it.setSelected(True)
    wz.map_ctl.setCurrentText("Text1")
    wz.mapping_control_changed()
    t = wz.model.member("Text")
    assert (t.map_ctl, t.map_member, t.type) == ("Text1", "Text", "String"), (t.map_ctl, t.map_member, t.type)
    wz.set_mapping("Click", "Command1", "Click")
    wz.step(1)
    assert wz.key == "attributes" and wz.windowTitle().endswith("Set Attributes")
    un = names(wz.attr_names)
    assert "Text" not in un and "Click" not in un and "Amount" in un and un == wz.model.unmapped(), un
    it = next(wz.attr_names.topLevelItem(i) for i in range(wz.attr_names.topLevelItemCount())
              if wz.attr_names.topLevelItem(i).text(0) == "Amount")
    wz.attr_names.setCurrentItem(it)
    assert wz.attr_type.currentText() == "Variant" and wz.attr_default.isEnabled() and not wz.attr_args.isEnabled()
    assert not next(lab for lab in wz.findChildren(QLabel) if lab.buddy() is wz.attr_args).isEnabled()
    wz.attr_type.setCurrentText("Long")
    wz.attr_default.setText("3")
    wz.attr_desc.setPlainText("The amount")
    wz.step(1)
    a = wz.model.member("Amount")
    assert (a.type, a.default, a.description) == ("Long", "3", "The amount"), (a.type, a.default, a.description)
    assert wz.key == "finished" and wz.windowTitle().endswith("Finished!") and wz.cb_summary.isChecked()
    new = wz.finish()
    ct = uc.code_text()
    assert ct == new.rstrip("\n") and uc.dirty
    for s in ("'MemberInfo=8,0,0,3\nPublic Property Get Amount() As Long", "Const m_def_Amount = 3",
              "Dim m_Amount As Long", "Event Changed()", "Event Click() 'MappingInfo=Command1,Command1,-1,Click",
              "Private Sub Command1_Click()\n    RaiseEvent Click\nEnd Sub",
              "'MappingInfo=Text1,Text1,-1,Text\nPublic Property Get Text() As String",
              "    Text = Text1.Text", "'MemberInfo=14\nPublic Function Restart() As Variant",
              "Private Sub UserControl_InitProperties()", "    m_Amount = PropBag.ReadProperty(\"Amount\", m_def_Amount)",
              "    Text1.Text = PropBag.ReadProperty(\"Text\", \"Text1\")",
              "    Call PropBag.WriteProperty(\"Amount\", m_Amount, m_def_Amount)",
              'Attribute Amount.VB_Description = "The amount"'):
        assert s in ct, (s, ct)
    sd = wz.summary_dialog
    assert isinstance(sd, SummaryDialog) and sd.windowTitle() == "ActiveX Control Interface Wizard Summary"
    rep = os.path.join(d, "ctlwiz.txt")
    sd.save(rep)
    assert open(rep, encoding="utf-8").read() == G.summary(wz.model) and "Amount" in G.summary(wz.model)
    # ---- the wizard again: it reads what it wrote (the code window open)
    w.open_code(uc)
    wz = AxWizard(w, quiet=True)
    wz.step(1)
    m = wz.model
    assert "Text" in m.selected and sorted(m.custom) == ["Amount", "Changed", "Restart"], (m.selected, m.custom)
    assert (m.member("Text").map_ctl, m.member("Click").map_member) == ("Text1", "Click")
    assert (m.member("Amount").type, m.member("Amount").default) == ("Long", "3")
    wz.go_to("custom")
    wz.new_custom("Secret", "property")
    wz.go_to("attributes")
    wz.set_attributes("Amount", runtime=1)
    wz.set_attributes("Restart", type="String", args="ByVal Times As Integer")
    wz.set_attributes("Secret", type="String", runtime=3)
    wz.go_to("finished")
    wz.cb_summary.setChecked(False)
    wz.finish()
    ct = uc.code_text().replace("\r\n", "\n")
    assert ct.rstrip("\n") == w.code_windows[uc].widget().text().replace("\r\n", "\n").rstrip("\n"), ct
    for s in ("''MemberInfo=14\n'Public Function Restart() As Variant",
              "'MemberInfo=13\nPublic Function Restart(ByVal Times As Integer) As String",
              "'MemberInfo=8,1,0,3\nPublic Property Get Amount() As Long",
              "    If Ambient.UserMode Then Err.Raise 382\n    m_Amount = New_Amount",
              "'MemberInfo=13,3,0,0\nPublic Property Get Secret() As String",
              "    If Ambient.UserMode Then Err.Raise 393", "Dim m_Secret As String"):
        assert s in ct, (s, ct)
    assert ct.count("Public Property Get Text() As String") == 1 and ct.count("Private Sub UserControl_ReadProperties") == 1
    # ---- the program: the control on Form1
    w.fill_tree()
    assert "Project1.UserControl1" in w.toolbox.buttons
    # the Properties window: the defaults of ReadProperty (Const m_def_Amount = 3; "Text1")
    assert V.prop_def("UserControl1", "Amount").default == 3 and V.prop_def("UserControl1", "Text").default == "Text1"
    assert V.prop_def("UserControl1", "Enabled").default is False
    f = w.open_designer(p.module("Form1"))
    assert f.place_new("Project1.UserControl1", QRect(16, 16, 0, 0), None) is not None
    code(w, p.module("Form1"), """Private Sub Form_Load()
    Dim f As Integer, s As String
    f = FreeFile
    Open App.Path & "/out.txt" For Output As #f
    Print #f, UserControl11.Text & "|" & UserControl11.Amount
    UserControl11.Text = "abc"
    On Error Resume Next
    UserControl11.Amount = 9
    Print #f, Err.Number & "|" & UserControl11.Text & "|" & UserControl11.Amount & "|" & TypeName(UserControl11.Restart(2))
    Err.Clear
    s = UserControl11.Secret
    Print #f, Err.Number
    On Error GoTo 0
    Close #f
    Unload Me
End Sub
""")
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "UserControl1.ctl"), os.path.join(d, "Ax.vbp"))
    assert w.save_project_as()
    ctl = open(os.path.join(d, "UserControl1.ctl"), encoding="cp1252").read()
    assert "Begin VB.TextBox Text1" in ctl and "'MappingInfo=Text1,Text1,-1,Text" in ctl, ctl
    cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(d, "Ax.vbp"),
                         "-o", os.path.join(d, "Ax")], capture_output=True, text=True, timeout=900)
    assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
    out = os.path.join(d, "out.txt")
    want = ["Text1|3", "382|abc|3|String", " 393 "]          # a number: Print # puts its spaces
    try:                                        # the program lbvc made, on its own: what it says when it fails
        rp = subprocess.run([os.path.join(d, "Ax.exe" if os.name == "nt" else "Ax")], cwd=d, capture_output=True,
                            text=True, timeout=60)
        why = (rp.returncode, rp.stdout[-2000:], rp.stderr[-2000:])
    except subprocess.TimeoutExpired as ex:
        why = ("timeout", str(ex.stdout)[-2000:], str(ex.stderr)[-2000:])
    got = open(out, encoding="cp1252").read().splitlines() if os.path.isfile(out) else None
    assert got == want, (got, why)
    os.remove(out)
    # F5: the Err.Raise of the user control's Property Let breaks there with Break in Class Module (VB6's default,
    # as the IDE does); Break on Unhandled Errors gives the error to the On Error Resume Next of Form_Load
    w.trap_session = 2                          # Toggle > Break on Unhandled Errors (this session)
    w.run_start()
    try:
        wait(w, 120)
    except AssertionError:
        raise AssertionError(("F5", w.runner.state, w.runner.stderr[-2000:]))
    w.trap_session = None
    got = open(out, encoding="cp1252").read().splitlines()
    assert got == want, got
    done(w)


def t_classbuilder92(d):
    """the Class Builder Utility (phase 9.2c, VB6 oracle DEV-9/cb1 ... cb6; the code is our own: cbmodel): the
    Add-In Manager's "VB 6 Class Builder Utility" gives Add-Ins > Class Builder Utility...; Project > Add Class
    Module offers Class Module, VB Class Builder, Complex Data Consumer, Data Source; the window (menus, toolbar,
    Classes, the Properties / Methods / Events / All lists); the builders of a class (Based On: the members copied),
    a collection (of an existing class; of a new class with Key), a property, a method (Add Argument), an event,
    an enum; "Invalid Name!" for the words of the language (Text, Go), "'X' already exists!"; a class made in
    another one is a member of it; Update Project: the modules, their VB_Ext_KEY attributes; the Class Builder
    opened again: the tree from the attributes, the members in the code cannot be deleted / renamed / changed, a
    class it did not make, new members added to a class without changing its code, a class renamed, View >
    Options (modErrorHandling, modClassIDGenerator), Exit with changes; a tree that goes round (VB6 DEV-9/cb2-10)
    ends; lbvc and the program: properties, the default member, the class in the class, the collections (Add,
    Item, Count, Remove, For Each), Based On, the debug number"""
    import subprocess
    from lbstudio import cbmodel as CM
    from lbstudio.classbuilder import ClassBuilder, AddClassModuleDialog, add_template, EXISTING_MEMBER
    from lbstudio.resedit import AddInManagerDialog, CBUILDER
    w = MainWindow()
    w.show()
    p = w.project
    # ---- Add-Ins, Project > Add Class Module
    assert not w.a_cbuilder.isVisible()
    am = AddInManagerDialog(w)
    am.state[CBUILDER] = [True, False, False]
    am._ok()
    w.apply_addins()
    assert w.cbuilder_loaded and w.a_cbuilder.isVisible() and w.a_cbuilder.text() == "Class Builder Utility..."
    ac = AddClassModuleDialog(w, d)
    assert [ac.items.item(i).text() for i in range(ac.items.count())] == \
        ["Class Module", "VB Class Builder", "Complex Data Consumer", "Data Source"]
    assert [ac.tabs.tabText(i) for i in range(2)] == ["New", "Existing"]
    ac.reject()
    # ---- the window
    cb = ClassBuilder(w, quiet=True)
    assert cb.windowTitle() == "Class Builder"
    assert [a.text() for a in cb.menubar.actions()] == ["&File", "&Edit", "&View", "&Help"]
    assert [a.toolTip() for a in cb.toolbar.actions() if not a.isSeparator()] == \
        ["Add New Class", "Add New Collection", "Add New Property to Current Class", "Add New Method to Current Class",
         "Add New Event to Current Class", "Add New Enum to Current Class", "Show Properties for the current object",
         "Cut", "Copy", "Paste"]
    assert [cb.tabs.tabText(i) for i in range(4)] == ["Properties", "Methods", "Events", "All"]
    assert _cb_tree(cb) == ["Project1"] and not cb.a_new_prop.isEnabled()
    # ---- clsPerson
    dl = cb.new_class()
    assert dl.windowTitle() == "Class Module Builder" and dl.name.text() == "Class1"
    assert [dl.based.itemText(i) for i in range(dl.based.count())] == ["(New Class)"]
    dl.name.setText("clsPerson")
    dl.desc.setPlainText("A person")
    assert dl.apply()
    person = cb.new_class(dl)
    assert _cb_tree(cb) == ["Project1", "  clsPerson"] and cb.current_class() is person and cb.a_new_prop.isEnabled()
    pb = cb.new_property()
    assert pb.windowTitle() == "Property Builder"
    assert [pb.rb_public.text(), pb.rb_friend.text(), pb.rb_var.text(), pb.cb_default.text()] == \
        ["&Public Property (Let, Get, Set)", "&Friend Property (Let, Get, Set)", "Public &Variable", "De&fault Property?"]
    pb.name.setText("Text")                     # a word of the language (VB6 DEV-9/cb1-27)
    assert not pb.apply() and pb.messages == ["Invalid Name!"]
    _cb_prop(cb, person, "FullName", "String", default=True, desc="The full name")
    _cb_prop(cb, person, "Age", "Integer", "friend")
    _cb_prop(cb, person, "Tag", "Variant", "var")
    _cb_prop(cb, person, "Photo", "Object")
    _cb_prop(cb, person, "Extra", "Variant")
    pb = cb.new_property()
    pb.name.setText("Age")
    assert not pb.apply() and pb.messages == ["'Age' already exists!"]
    mb = cb.new_method()
    assert mb.windowTitle() == "Method Builder" and mb.ret.currentText() == "(None)"
    mb.name.setText("Speak")
    ad = mb.add_arg()
    assert ad.windowTitle() == "Add Argument" and ad.type.currentText() == "Variant"
    ad.name.setText("Text")
    ad._ok()
    assert ad.messages == ["Invalid Name!"] and ad.result_arg is None
    ad.name.setText("Phrase")
    ad.byval.setChecked(True)
    assert not ad.array.isEnabled() and not ad.default.isEnabled()
    ad.type.setCurrentText("String")
    ad._ok()
    mb.add_arg(ad.result_arg)
    ad = mb.add_arg()
    ad.name.setText("Repeats")
    ad.optional.setChecked(True)
    ad.type.setCurrentText("Integer")
    ad.default.setText("1")
    ad._ok()
    mb.add_arg(ad.result_arg)
    assert [mb.arg_list.item(i).text() for i in range(mb.arg_list.count())] == \
        ["ByVal Phrase As String", "Optional Repeats As Integer = 1"]
    mb.ret.setCurrentText("Boolean")
    assert mb.apply()
    cb.add_member(person, mb.result_member)
    mb = cb.new_method()
    mb.name.setText("Go")                       # VB6 DEV-9/cb3
    assert not mb.apply() and mb.messages == ["Invalid Name!"]
    mb.name.setText("Reset")
    mb.cb_friend.setChecked(True)
    assert mb.apply()
    cb.add_member(person, mb.result_member)
    eb = cb.new_event()
    eb.name.setText("Changed")
    ad = eb.add_arg()
    ad.name.setText("Reason")
    ad.byval.setChecked(True)
    ad.type.setCurrentText("String")
    ad._ok()
    eb.add_arg(ad.result_arg)
    assert eb.apply()
    cb.add_member(person, eb.result_member)
    en = cb.new_enum()
    assert en.windowTitle() == "Enum Builder" and not en.b_ok.isEnabled()
    en.name.setText("PersonKind")
    en.add_value("pkChild = 1")
    en.add_value("pkAdult=2")
    assert en.b_ok.isEnabled()
    en._ok()
    cb.add_member(person, en.result_member)
    cb.class_changed()
    assert _cb_rows(cb, 3) == [
        "Age | Integer |  | Get/Let", "Changed |  | ByVal Reason As String", "Extra | Variant |  | Get/Let/Set",
        "FullName | String |  | Get/Let", "PersonKind", "Photo | Object |  | Get/Set", "Reset",
        "Speak | Boolean | ByVal Phrase As String, Optional Repeats As Integer = 1", "Tag | Variant |  | Var"], \
        _cb_rows(cb, 3)
    assert _cb_rows(cb, 2) == ["Changed | ByVal Reason As String"]
    # ---- a class in clsPerson; collections; Based On
    dl = cb.new_class()
    dl.name.setText("clsAddress")
    assert dl.apply()
    addr = cb.new_class(dl)
    _cb_prop(cb, addr, "City", "String")
    _cb_select(cb)
    cd = cb.new_collection()
    assert cd.windowTitle() == "Collection Builder" and cd.name.text() == "Collection1"
    assert [cd.existing.item(i).text() for i in range(cd.existing.count())] == ["clsPerson", "clsAddress"]
    cd.name.setText("colPersons")
    cd.rb_existing.setChecked(True)
    assert not cd.apply() and cd.messages
    cd.existing.setCurrentRow(0)
    assert cd.apply()
    cb.new_collection(cd)
    _cb_select(cb)
    cd = cb.new_collection()
    cd.name.setText("colOrders")
    cd.rb_new.setChecked(True)
    cd.new_name.setText("clsOrder")
    assert cd.apply()
    cb.new_collection(cd)
    _cb_select(cb, "colOrders", "clsOrder")
    order = cb.current_class()
    assert order.name == "clsOrder" and _cb_rows(cb, 3) == ["Key | String |  | Var"]
    _cb_prop(cb, order, "Amount", "Currency")
    _cb_select(cb)
    dl = cb.new_class()
    dl.name.setText("clsBase")
    assert dl.apply()
    base = cb.new_class(dl)
    _cb_prop(cb, base, "Value", "Long")
    mb = cb.new_method()
    mb.name.setText("Run")
    assert mb.apply()
    cb.add_member(base, mb.result_member)
    _cb_select(cb)
    dl = cb.new_class()
    dl.name.setText("clsDerived")
    dl.based.setCurrentText("clsBase")
    assert dl.apply()
    cb.new_class(dl)
    assert _cb_rows(cb, 3) == ["Run", "Value | Long |  | Get/Let"]    # Based On: the members (VB6 DEV-9/cb2)
    _cb_member(cb, "Value")
    assert cb.copy(target="member")
    cb.paste()
    assert cb.messages[-1] == "'Value' already exists!"
    _cb_select(cb)
    dl = cb.new_class()
    dl.name.setText("clsList")
    assert dl.apply()
    cb.new_class(dl)
    cb.set_as_collection()
    assert cb.current_class().user_collection
    _cb_select(cb)
    dl = cb.new_class()
    dl.name.setText("clsTmp")
    assert dl.apply()
    cb.new_class(dl)
    assert cb.delete(target="class") and cb.model.cls("clsTmp") is None
    assert _cb_tree(cb) == ["Project1", "  clsBase", "  clsDerived", "  clsList", "  clsPerson", "    clsAddress",
                            "  colOrders", "    clsOrder", "  colPersons", "    clsPerson"], _cb_tree(cb)
    # ---- Update Project
    assert cb.model.dirty
    assert cb.update_project() and not cb.model.dirty
    for n in ("clsPerson", "clsAddress", "colPersons", "colOrders", "clsOrder", "clsBase", "clsDerived", "clsList"):
        m = p.module(n)
        assert m is not None and m.kind == "Class" and m.dirty, n
    keys = CM.ext_keys(p.module("clsPerson").sf.attributes)
    assert keys == [("SavedWithClassBuilder6", "Yes"), ("Member0", "clsAddress"), ("Top_Level", "Yes")], keys
    assert CM.ext_keys(p.module("colPersons").sf.attributes) == [
        ("SavedWithClassBuilder6", "Yes"), ("Collection", "clsPerson"), ("Member0", "clsPerson"), ("Top_Level", "Yes")]
    assert ("Top_Level", "No") in CM.ext_keys(p.module("clsAddress").sf.attributes)
    assert ("Collection", "UserDefinedCollection") in CM.ext_keys(p.module("clsList").sf.attributes)
    pt = p.module("clsPerson").code_text()
    for line in ("Private mvarFullName As String", "Public Tag As Variant", "Public Event Changed(ByVal Reason As String)",
                 "Friend Property Let Age(ByVal vData As Integer)", "Attribute FullName.VB_UserMemId = 0",
                 "Public Function Speak(ByVal Phrase As String, Optional Repeats As Integer = 1) As Boolean",
                 "    Set mvarclsAddress = New clsAddress", "    pkAdult = 2", "Friend Sub Reset()"):
        assert line in pt.split("\n"), line
    assert "Public Function Add(Key As String, Amount As Currency, Optional sKey As String) As clsOrder" in \
        p.module("colOrders").code_text()
    cb.reject()
    # ---- the Class Builder again: the tree of the attributes, a class it did not make
    w.add_module("Class")
    code(w, p.module("Class1"), "Public Nickname As String\nPublic Sub Hello()\nEnd Sub\n")
    w._sync_editors()
    cb = ClassBuilder(w, quiet=True)
    assert cb.foreign_message() is not None
    assert _cb_tree(cb) == ["Project1", "  Class1", "  clsBase", "  clsDerived", "  clsList", "  clsPerson",
                            "    clsAddress", "  colOrders", "    clsOrder", "  colPersons", "    clsPerson"], \
        _cb_tree(cb)
    _cb_select(cb, "clsPerson")
    assert "FullName | String |  | Get/Let" in _cb_rows(cb, 3) and "clsAddress | clsAddress |  | Get/Set" in _cb_rows(cb, 3)
    _cb_member(cb, "FullName")
    assert not cb.delete(target="member")
    assert cb.messages[-1] == EXISTING_MEMBER.format(name="FullName", what="delete", cls="clsPerson")
    assert not cb.rename_member(cb.current_class(), cb.current_member(), "Fullname2")
    cb.properties(target="member")
    assert cb.last_dialog.windowTitle() == "Property Builder" and not cb.last_dialog.name.isEnabled()
    assert not cb.delete(target="class") and "class module of the project already" in cb.messages[-1]
    _cb_prop(cb, cb.current_class(), "Nickname", "String")
    _cb_select(cb, "clsList")
    assert cb.rename_class(cb.current_class(), "clsItems")
    cb.options(True, True)                      # View > Options: debug code, Err.Raise
    _cb_select(cb)
    dl = cb.new_class()
    dl.name.setText("clsDbg")
    assert dl.apply()
    dbg = cb.new_class(dl)
    _cb_prop(cb, dbg, "Value", "Long")
    cb.answer = "yes"                           # Exit: "Update Project with changes?" Yes
    cb.reject()
    assert cb.messages[-1] == "Update Project with changes?" and not cb.model.dirty
    w.S["cb_debug_code"] = w.S["cb_err_raise"] = False
    pt2 = p.module("clsPerson").code_text()
    assert "Private mvarNickname As String" in pt2 and "Public Property Let Nickname(ByVal vData As String)" in pt2
    rest = iter(pt2.split("\n"))                # the old code as it was, in its order
    assert all(any(x == y for y in rest) for x in pt.split("\n") if x.strip()), pt2
    assert p.module("clsItems") is not None and p.module("clsList") is None
    assert ("SavedWithClassBuilder6", "Yes") in CM.ext_keys(p.module("Class1").sf.attributes)
    for n in ("modErrorHandling", "modClassIDGenerator"):
        assert p.module(n) is not None and p.module(n).kind == "Module", n
    dt = p.module("clsDbg").code_text()
    assert "#Const DebugMode = 1" in dt and "    On Error GoTo ValueLetErr" in dt, dt
    # a tree that goes round (VB6 DEV-9/cb2-10: clsAddress in clsAddress) ends
    mm = CM.Model()
    a = CM.CBClass("clsLoop")
    a.children = ["clsLoop"]
    mm.add(a)
    assert [(c.name, len(k)) for c, _, k in mm.tree()] == [("clsLoop", 1)] and mm.tree()[0][2][0][2] == []
    # ---- the templates of Add Class Module
    add_template(p, "source")
    add_template(p, "consumer")
    assert p.module("clsDataSource").sf.class_props is not None
    assert "Private Sub Class_GetDataMember(DataMember As String, Data As Object)" in p.module("clsDataSource").code_text()
    # ---- the program
    w.add_module("Module")
    code(w, p.module("Module1"), """
Sub Main()
    Dim f As Integer, ps As clsPerson, c As colPersons, o As colOrders, x As clsPerson, s As String
    Dim g As New clsDerived, dbg As New clsDbg
    f = FreeFile
    Open App.Path & "/out.txt" For Output As #f
    Set ps = New clsPerson
    ps.FullName = "Ann"
    ps.Age = 30
    ps.Tag = "t"
    ps.Extra = 5
    ps.clsAddress.City = "Athens"
    Print #f, ps & "|" & ps.Age & "|" & ps.Tag & "|" & ps.Extra & "|" & ps.clsAddress.City
    Print #f, ps.Speak("hi") & "|" & pkAdult
    Set c = New colPersons
    c.Add "Bob", 40, "", Nothing, 1, Nothing, "b"
    c.Add "Cy", 50, "", Nothing, 2, Nothing
    For Each x In c
        s = s & x.FullName & ","
    Next
    Print #f, c.Count & "|" & c("b").FullName & "|" & c(2).Age & "|" & s
    c.Remove 1
    Print #f, c.Count
    Set o = New colOrders
    o.Add "k1", 12.5, "k1"
    Print #f, o("k1").Amount & "|" & o(1).Key
    g.Value = 7
    Print #f, g.Value
    dbg.Value = 3
    Print #f, dbg.Value & "|" & dbg.ClassDebugID
    Close #f
    End
End Sub
""")
    p.vbp.set("Startup", "Sub Main", quote=True)
    files = [os.path.join(d, n) for n in ("Form1.frm", "clsPerson.cls", "clsAddress.cls", "colPersons.cls",
                                          "clsOrder.cls", "colOrders.cls", "clsBase.cls", "clsDerived.cls",
                                          "clsItems.cls", "Class1.cls", "clsDbg.cls", "modErrorHandling.bas",
                                          "modClassIDGenerator.bas", "clsDataSource.cls",
                                          "clsComplexDataConsumer.cls", "Module1.bas", "Cb.vbp")]
    saves(*files)
    assert w.save_project_as()
    for f in files:
        assert os.path.isfile(f), f
    cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(d, "Cb.vbp"),
                         "-o", os.path.join(d, "Cb")], capture_output=True, text=True, timeout=900)
    assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
    out = os.path.join(d, "out.txt")
    w.run_start()
    wait(w, 120)
    got = open(out, encoding="cp1252").read().splitlines()
    assert got == ["Ann|30|t|5|Athens", "False|2", "2|Bob|50|Bob,Cy,", " 1 ", "12.5|k1", " 7 ", "3|1"], got   # a number: Print # puts its spaces
    done(w)


def t_appwizgen92(d):
    """what the Application Wizard writes (phase 9.2a-2, appwizgen): the profile of the default choices as VB6 wrote
    it (VB6 oracle DEV-9/aw6 test1.rwp); four projects of the VB6 oracle aw1 (SDI with Resources, Internet and the
    four form templates: the String Table of its .res from 1000; SDI with the standard forms; MDI; Explorer with
    Options and About): their modules, .vbp, menus, toolbar pictures in the .frx; each compiled by lbvc"""
    import subprocess
    from lbstudio import appwizgen as G, tbicons
    from lbstudio.resedit import set_res_file
    rwp = open(os.path.join(HERE, "aw", "test1.rwp"), encoding="cp1252", newline="").read()
    o = G.AppOptions(G.APP_MDI)
    assert o.to_rwp() == rwp, "\n".join(f"{a!r} | {b!r}" for a, b in zip(o.to_rwp().splitlines(), rwp.splitlines())
                                       if a != b)
    back = G.AppOptions.from_rwp(rwp)
    assert back.to_rwp() == rwp and back.app_type == G.APP_MDI
    sdi = G.AppOptions(G.APP_SDI)
    assert [m.key for m in sdi.menus if m.on] == ["File", "Edit", "View", "Help"], [m.key for m in sdi.menus]
    exp = G.AppOptions(G.APP_EXPLORER)
    assert [m.key for m in exp.menus if m.on] == ["File", "Edit", "View", "Help"]
    assert [b.key for b in exp.toolbar][:3] == ["", "Back", "Forward"] and len(exp.toolbar) == 15

    def make(name, o):
        r = G.generate(o)
        p = G.build_project(r, o, tbicons.bmp, "cp1252")
        pd = os.path.join(d, name)
        os.makedirs(pd)
        res = G.result_res(r)
        if res is not None:
            res.save(os.path.join(pd, "Project1.RES"))
            set_res_file(p, "Project1.RES")
        p.save(os.path.join(pd, "Project1.vbp"))
        vbp = open(os.path.join(pd, "Project1.vbp"), encoding="cp1252").read()
        exe = os.path.join(pd, "Project1")
        cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(pd, "Project1.vbp"),
                             "-o", exe], capture_output=True, text=True, timeout=900)
        assert cp.returncode == 0, (name, cp.stdout[-3000:], cp.stderr[-3000:])
        return r, pd, vbp

    def frm(pd, name):
        return open(os.path.join(pd, name + ".frm"), encoding="cp1252").read()

    # 1. SDI, Resources, Internet, the four templates (aw1 project-sdi-all)
    o = G.AppOptions(G.APP_SDI)
    o.resources = o.internet = True
    o.templates = list(G.TEMPLATES)
    r, pd, vbp = make("sdi-all", o)
    assert [m.name for m in r.modules] == ["Module1", "frmMain", "frmBrowser", "Dialog", "frmODBCLogon", "frmTip",
                                           "frmBrowser1"], [m.name for m in r.modules]
    caps = ["&File", "&New", "&Open...", "&Close", "&Save", "Save &As...", "Save A&ll", "Propert&ies",
            "Page Set&up...", "Print Pre&view", "&Print...", "Sen&d...", "E&xit", "&Edit", "&Undo", "Cu&t", "&Copy",
            "&Paste", "Paste &Special...", "&View", "&Toolbar", "Status &Bar", "&Refresh", "&Options...",
            "&Web Browser", "&Help", "&Contents", "&Search For Help On...", "&About ", "New", "Open", "Save", "Print",
            "Cut", "Copy", "Paste", "Bold", "Italic", "Underline", "Align Left", "Center", "Align Right", "Back",
            "Forward", "Stop", "Refresh", "Home", "Search", "&Address:"]
    assert r.strings == {1000 + i: c for i, c in enumerate(caps)}, r.strings
    from lbstudio.resmodel import ResFile
    assert ResFile.load(os.path.join(pd, "Project1.RES")).strings[0][1048] == "&Address:"
    lines = [x for x in vbp.splitlines() if x.split("=")[0] in ("Module", "Form", "Object", "Startup", "ResFile32")]
    assert lines == ["Module=Module1; Module1.bas", "Form=frmMain.frm",
                     "Object={F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0; ComDlg32.OCX",
                     "Object={831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.2#0; mscomctl.OCX",
                     "Object={EAB22AC0-30C1-11CF-A7EB-0000C05BAE0B}#1.1#0; ieframe.dll", "Form=frmBrowser.frm",
                     "Form=Dialog.frm", "Form=frmODBCLogon.frm", "Form=frmTip.frm", "Form=frmBrowser1.frm",
                     'ResFile32="Project1.RES"', 'Startup="Sub Main"'], lines
    m = frm(pd, "frmMain")
    for want in ('      Caption         =   "1000"', "      Begin VB.Menu mnuFileMRU ", '      Shortcut        =   ^N',
                 '            Object.ToolTipText     =   "1029"', "    LoadResStrings Me",
                 '    frmB.StartingAddress = "http://www.microsoft.com"', '            Picture         =   "frmMain.frx":'):
        assert want in m, (want, m[:3000])
    assert os.path.getsize(os.path.join(pd, "frmMain.frx")) > 13 * 800
    # the 13 ListImages of the ImageList: StdPicture with its CLSID, as VB6 writes the pictures of an ActiveX
    # control (AW32)
    from lbvc.project.frx import CLSID_STDPICTURE
    fx = open(os.path.join(pd, "frmMain.frx"), "rb").read()
    assert fx.count(CLSID_STDPICTURE) == 13, fx.count(CLSID_STDPICTURE)
    assert "Sub LoadResStrings(frm As Form)" in open(os.path.join(pd, "Module1.bas"), encoding="cp1252").read()
    b = frm(pd, "frmBrowser")
    assert '      Tag             =   "1048"' in b and "Public StartingAddress As String" in b, b[:2500]
    assert os.path.exists(os.path.join(pd, "frmBrowser1.frx")) and os.path.exists(os.path.join(pd, "frmTip.frx"))
    # 2. SDI, the standard forms (aw1 project-sdi-forms)
    o = G.AppOptions(G.APP_SDI)
    o.forms = list(G.STANDARD_FORMS)
    r, pd, vbp = make("sdi-forms", o)
    assert [m.name for m in r.modules] == ["Module1", "frmMain", "frmSplash", "frmLogin", "frmOptions", "frmAbout"]
    mod = open(os.path.join(pd, "Module1.bas"), encoding="cp1252").read()
    assert mod.index("frmLogin") < mod.index("frmSplash.Show") < mod.index("Unload frmSplash") \
        < mod.index("fMainForm.Show"), mod
    m = frm(pd, "frmMain")
    assert "    frmOptions.Show vbModal, Me" in m and "    frmAbout.Show vbModal, Me" in m
    assert "Begin MSComctlLib.TabStrip tbsOptions" in frm(pd, "frmOptions")
    assert os.path.exists(os.path.join(pd, "frmSplash.frx")) and os.path.exists(os.path.join(pd, "frmAbout.frx"))
    # 3. MDI (aw1 project-mdi)
    r, pd, vbp = make("mdi", G.AppOptions(G.APP_MDI))
    assert [m.name for m in r.modules] == ["Module1", "frmMain", "frmDocument"]
    assert "Object={3B7C8863-D78F-101B-B9B5-04021C009402}#1.2#0; richtx32.Ocx" in vbp
    m = frm(pd, "frmMain")
    assert "Begin VB.MDIForm frmMain" in m and "WindowList      =   -1  'True" in m and "    Me.Arrange vbCascade" in m
    assert "    LoadNewDoc" in m and "MDIChild        =   -1  'True" in frm(pd, "frmDocument")
    # 4. Explorer Style, Options and About (aw1 project-explorer)
    o = G.AppOptions(G.APP_EXPLORER)
    o.forms = ["Options", "About"]
    r, pd, vbp = make("explorer", o)
    m = frm(pd, "frmMain")
    for want in ("Begin MSComctlLib.TreeView tvTreeView", "Begin MSComctlLib.ListView lvListView",
                 "Begin VB.Image imgSplitter", "Begin VB.Menu mnuListViewMode", "Private Sub SizeControls(",
                 "    SetViewMode Index"):
        assert want in m, want
    assert 'Public Const LISTVIEW_MODE0 = "View Large Icons"' in open(os.path.join(pd, "Module1.bas"),
                                                                      encoding="cp1252").read()


def t_web92(d):
    """the WebBrowser (Microsoft Internet Controls, phase 9.2) as the VB6 IDE writes it (VB6 oracle DEV-9/aw3
    frmBrowser): Begin SHDocVwCtl.WebBrowser, ExtentX / ExtentY without "_" after Width, no _Version, its properties;
    a new size changes ExtentX / ExtentY; the Properties window has its properties (VB6 oracle DEV-9 wb3-01, 02)"""
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    p.set_components(["SHDocVwCtl"])
    c = f.place_new("SHDocVwCtl.WebBrowser", QRect(8, 8, 385, 249), None)
    assert c is not None and c.name == "WebBrowser1", c
    for n in ("AddressBar", "FullScreen", "MenuBar", "Offline", "RegisterAsBrowser", "RegisterAsDropTarget", "Silent",
              "StatusBar", "TheaterMode", "ToolBar"):
        assert V.prop_def("WebBrowser", n) is not None, n
    f.set_rect(f.items[c], 120, 120, 5775, 3735)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Web.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    assert 'Object = "{EAB22AC0-30C1-11CF-A7EB-0000C05BAE0B}#1.1#0"; "ieframe.dll"' in frm, frm[:300]
    head = "   Begin SHDocVwCtl.WebBrowser WebBrowser1"
    assert head in frm, frm
    blk = frm[frm.index(head):]
    got = [x.rstrip() for x in blk[:blk.index("\n   End") + len("\n   End")].splitlines()]
    exp = [head, "      Height          =   3735", "      Left            =   120", "      TabIndex        =   0",
           "      Top             =   120", "      Width           =   5775", "      ExtentX         =   10186",
           "      ExtentY         =   6588"] + WEB_BAG.splitlines()
    assert got == exp, "\n".join(f"{a!r} | {b!r}" for a, b in zip(got + [''] * len(exp), exp + [''] * len(got)) if a != b)
    assert "_ExtentX" not in blk[:blk.index("\n   End")] and "_Version" not in blk[:blk.index("\n   End")], blk[:600]
    vbp = open(os.path.join(d, "Web.vbp"), encoding="cp1252").read()
    assert "Object={EAB22AC0-30C1-11CF-A7EB-0000C05BAE0B}#1.1#0; ieframe.dll" in vbp, vbp
    done(w)


def t_objbrowser(d):
    """the Object Browser (phase 8.1): the libraries, classes and members, the details as VB6 shows them (VB6
    oracle DEV-8/ob1), Show Hidden Members, Search, the members of the project and View Definition, Definition
    (Shift+F2) on MsgBox, Go Back / Forward, Copy"""
    from lbstudio import refactorui as RF
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Module")
    w.add_module("Class")
    code(w, p.module("Module1"), "Option Explicit\nPublic Const MAXV As Long = 10\nPublic Total As Long\n\n"
         "Public Enum Colors\n    cRed\n    cGreen = 5\n    cBlue\nEnd Enum\n\n"
         "Public Sub AddUp(ByVal n As Long)\n    Total = Total + n\nEnd Sub\n\n"
         "Private Function Twice(ByVal x As Long) As Long\n    Twice = x * 2\nEnd Function\n")
    code(w, p.module("Class1"), "Option Explicit\nPublic Event Changed(ByVal v As Long)\nPrivate mValue As Long\n\n"
         "Public Property Get Value() As Long\n    Value = mValue\nEnd Property\n\n"
         "Public Property Let Value(ByVal v As Long)\n    mValue = v\nEnd Property\n\n"
         "Public Property Get Count() As Long\n    Count = 1\nEnd Property\n")
    f = w.open_designer(p.module("Form1"))
    f.place_new("CommandButton", QRect(8, 8, 100, 30), None)
    ob = w.object_browser()
    libs = ob.library_names()
    assert libs[0] == "<All Libraries>" and {"Project1", "VB", "VBA", "VBRUN", "stdole"} <= set(libs), libs

    def first(*path):
        lib, cls, mem = path
        assert ob.set_library(lib) and ob.select_class(cls), (lib, cls, ob.class_names()[:20])
        assert ob.select_member(mem), (mem, ob.member_names()[:40])
        return ob.details_text().replace("\xa0", " ").splitlines()

    # the VB6 Object Browser (DEV-8/ob1)
    ob.set_library("VBA")
    cls = ob.class_names()
    assert cls[0] == "<globals>" and {"Strings", "Collection", "VbMsgBoxResult", "Interaction"} <= set(cls) and \
        "_HiddenModule" not in cls and "_Collection" not in cls, cls
    t = first("VBA", "Strings", "Left")
    assert t[0] == "Function Left(String, Length As Long)" and t[1].strip() == "Member of VBA.Strings", t
    assert "Left$" in ob.member_names()
    t = first("VBA", "Interaction", "MsgBox")
    assert t[0] == "Function MsgBox(Prompt, [Buttons As VbMsgBoxStyle = vbOKOnly], [Title], [HelpFile], [Context]) " \
                   "As VbMsgBoxResult", t
    t = first("VBA", "VbMsgBoxResult", "vbNo")
    assert t[0] == "Const vbNo = 7" and t[1].strip() == "Member of VBA.VbMsgBoxResult", t
    t = first("VBA", "Constants", "vbCrLf")
    assert t[0] == 'Const vbCrLf = "' and t[1] == '"', t
    t = first("VBA", "Collection", "Item")
    assert t[0] == "Function Item(Index)" and t[1].strip() == "Default member of VBA.Collection", t
    t = first("VB", "TextBox", "Move")
    assert t[0] == "Sub Move(Left As Single, [Top], [Width], [Height])" and t[1].strip() == "Member of VB.TextBox", t
    assert "Change" in ob.member_names() and "_Default" not in ob.member_names()
    t = first("VB", "Screen", "ActiveForm")
    assert t[0] == "Property ActiveForm As Form" and t[1].strip() == "read-only" and \
        t[2].strip() == "Member of VB.Screen", t
    ob.set_library("VBA")
    ob.select_class("<globals>")
    g = ob.member_names()
    assert {"vbOK", "vbOKCancel", "vbCrLf", "Left", "MsgBox", "Weekday"} <= set(g) and "VarPtr" not in g, g[:30]
    assert ob.details_text().replace("\xa0", " ").splitlines()[0] == "Library VBA"
    ob.set_show_hidden(True)
    assert "VarPtr" in ob.member_names()
    ob.set_show_hidden(False)
    # Search
    rows = ob.search("MsgBox")
    assert ("VBA", "Interaction", "MsgBox") in rows, rows[:5]
    rows = ob.search("vbYes*")
    assert ("VBA", "VbMsgBoxResult", "vbYes") in rows and ("VBA", "VbMsgBoxStyle", "vbYesNo") in rows, rows[:8]
    # the project
    ob.set_library("Project1")
    cl = ob.class_names()
    assert {"Module1", "Class1", "Form1", "Colors"} <= set(cl), cl
    ob.select_class("Module1")
    assert ob.member_names() == ["AddUp", "MAXV", "Total", "Twice"], ob.member_names()
    t = first("Project1", "Module1", "Twice")
    assert t[0] == "Function Twice(ByVal x As Long) As Long" and "Private" in [x.strip() for x in t], t
    t = first("Project1", "Module1", "MAXV")
    assert t[0] == "Const MAXV = 10", t
    t = first("Project1", "Colors", "cBlue")
    assert t[0] == "Const cBlue = 6" and t[1].strip() == "Member of Project1.Colors", t
    t = first("Project1", "Class1", "Count")
    assert t[0] == "Property Count As Long" and t[1].strip() == "read-only", t
    t = first("Project1", "Class1", "Value")
    assert t[0] == "Property Value As Long" and t[1].strip() == "Member of Project1.Class1", t
    t = first("Project1", "Form1", "Command1")
    assert t[0] == "Command1 As CommandButton", t
    assert "Caption" in ob.member_names()
    ob.select_class("<globals>")
    g = ob.member_names()
    assert {"AddUp", "MAXV", "Total", "cRed", "cGreen", "cBlue"} <= set(g) and "Twice" not in g, g
    # View Definition: the declaration in the code window
    first("Project1", "Module1", "AddUp")
    assert ob.view_definition()
    cw = w.current_cw()
    assert cw.module.name == "Module1" and cw.editor.sel_text() == "AddUp", (cw.module.name, cw.editor.sel_text())
    # Definition (Shift+F2) on MsgBox in the code: the Object Browser shows it
    code(w, p.module("Form1"), "Option Explicit\n\nPrivate Sub Form_Load()\n    MsgBox \"x\"\nEnd Sub\n")
    _caret(w, p.module("Form1"), "MsgBox")
    RF.definition(w)
    ob = w._objbrowser.widget()
    assert ob.current_class().name == "Interaction" and ob.current_member().name == "MsgBox", \
        (ob.current_class(), ob.current_member())
    assert ob.copy() == "MsgBox" and QApplication.clipboard().text() == "MsgBox"
    # Go Back / Go Forward
    ob.set_library("VB")
    ob.select_class("Screen")
    ob.back()
    assert ob.lib_combo.currentText() == "VB" and ob.current_class().name == "<globals>", ob.state()
    ob.back()
    assert ob.current_class().name == "Interaction" and ob.current_member().name == "MsgBox", ob.state()
    ob.forward()
    ob.forward()
    assert ob.lib_combo.currentText() == "VB" and ob.current_class().name == "Screen", ob.state()
    done(w)


DBG82 = """Option Explicit
Dim x As Long

Sub Main()
    Dim i As Long
    x = 1
    x = x + 10
    x = x + 100
    For i = 1 To 5
        x = x + 1
    Next
    Log CStr(x)
    On Error Resume Next
    x = 1 / 0
    On Error GoTo 0
    Log "handled"
    x = 1 / 0
    Log "after"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "/out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
"""


def t_debug82(d):
    """phase 8.2 (the lines below are the lines of the code window, from 0)"""
    from lbstudio import debugwin
    os.environ["LBSTUDIO_NO_EC"] = "1"          # (the run without Edit and Continue: a group, a component ...)
    try:
        _debug82(d, debugwin)
    finally:
        os.environ.pop("LBSTUDIO_NO_EC", None)


def _debug82(d, debugwin):
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Module")
    m = p.module("Module1")
    code(w, m, DBG82)
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Debug82.vbp"))
    assert w.save_project()
    breaks = []
    w.runner.broke.connect(lambda mod, ln, why, det: breaks.append((mod, ln - m.code_offset() - 1, why)))

    def settle(seconds=30):
        t0 = time.time()
        while time.time() - t0 < seconds:
            app.processEvents()
            time.sleep(0.02)
            if w.runner.state != "running" and not w.runner.pending and time.time() - t0 > 0.2:
                return
        raise AssertionError("no answer from the program")

    def wait_break(n, seconds=60):
        t0 = time.time()
        while time.time() - t0 < seconds:
            app.processEvents()
            time.sleep(0.02)
            if len(breaks) >= n and w.runner.state == "break":
                settle()
                return
            if w.runner.state == "design" and time.time() - t0 > 0.5:
                raise AssertionError(f"the program ended; breaks {breaks}; {w.output.toPlainText()}")
        raise AssertionError(f"no break {n}: {breaks}")

    def caret(line):
        ed = w.open_code(m).editor
        ed.goto_line(line)
        return ed

    caret(5)
    w.toggle_breakpoint()                       # x = 1
    caret(11)
    w.toggle_breakpoint()                       # Log CStr(x)
    w.run_start()
    wait_break(1)
    assert breaks[0] == ("Module1", 5, "bp"), breaks
    # Set Next Statement: a line of another procedure is refused; from x = 1 (not run yet) to x = x + 100
    caret(22)
    w.set_next_statement()
    settle()
    assert "Can't set the next statement" in w.output.toPlainText() and len(breaks) == 1, (breaks, w.output.toPlainText())
    caret(7)
    w.set_next_statement()
    wait_break(2)
    assert breaks[1][1:] == (7, "step") and w.break_at == (m, 7), (breaks, w.break_at)
    # Add Watch: the Context of the caret; Break When Value Is True
    seen = {}

    def fake_exec(dlg):
        seen["ctx"] = dlg.watch()
        dlg.expr.setText("x >= 104")
        dlg.set_kind(debugwin.WATCH_TRUE)
        return 1
    orig = debugwin.AddWatchDialog.exec
    debugwin.AddWatchDialog.exec = fake_exec
    caret(9)
    try:
        w.add_watch()
    finally:
        debugwin.AddWatchDialog.exec = orig
    assert seen["ctx"]["mod"] == "Module1" and seen["ctx"]["proc"] == "Main", seen
    assert [(x["expr"], x["kind"], x["mod"], x["proc"]) for x in w.watches] == [("x >= 104", 1, "Module1", "Main")], w.watches
    w.new_watch("x", debugwin.WATCH_EXPR, "Form1", "")          # out of its context in Main
    w.disable_breakpoints(True)                 # Log CStr(x) has a breakpoint: it does not stop there
    w.run_start()                               # Continue
    wait_break(3)
    assert breaks[2][2] == "watch", breaks
    assert w.watch_win.current() == 0, w.watch_win.current()
    t = w.watch_win.tree
    assert t.topLevelItem(0).text(1) == "True" and t.topLevelItem(1).text(1) == "<Out of context>", \
        [(t.topLevelItem(i).text(0), t.topLevelItem(i).text(1)) for i in range(t.topLevelItemCount())]
    assert t.topLevelItem(0).text(3) == "Module1.Main" and t.topLevelItem(1).text(3) == "Form1"
    assert t.topLevelItem(0).text(2) == "Boolean" and t.topLevelItem(1).text(2) == "Empty", \
        (t.topLevelItem(0).text(2), t.topLevelItem(1).text(2))            # the Type column (VB6 oracle dbg1)
    # Error Trapping, this session: Break on All Errors; the error of On Error Resume Next stops too
    w.set_trap(0)
    w.run_start()
    wait_break(4)
    assert breaks[3][1:] == (13, "error"), breaks          # the watch stays true: it does not stop again
    w.error_resume("errgo")                     # Alt+F5: On Error Resume Next takes the error
    wait_break(5)
    assert breaks[4][1:] == (16, "error"), breaks
    sub = w.toggle_menu(None)
    assert [a.isChecked() for a in sub.actions() if a.isCheckable()] == [True, False, False]
    # Edit and Continue: an edit in break mode resets the project (OK), then the edit is made
    oq = QMessageBox.question
    asked = []
    QMessageBox.question = lambda *a, **k: (asked.append(a[2] if len(a) > 2 else ""), QMessageBox.StandardButton.Ok)[1]
    try:
        ed = w.open_code(m).editor
        ed.SendScintilla(S.SCI_INSERTTEXT, ed.line_start(17), b"' ")
    finally:
        QMessageBox.question = oq
    wait(w)
    assert asked and "reset your project" in asked[0], asked
    assert w.runner.state == "design"
    lines = w.open_code(m).text().split("\n")
    assert lines[17].rstrip("\r") == "' " + '    Log "after"', lines[17]
    out = open(os.path.join(d, "out.txt")).read().split()
    assert out == ["105", "handled"], out           # x = 1 and x = x + 10 did not run: 100 + 5
    done(w)


EC46 = """Sub Main()
    Dim k As Long, r As String
    For k = 1 To 3
        r = "v" & k
        Log r
    Next
    Log "end"
End Sub

Sub Log(s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "/out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
"""


def t_ec46(d):
    """phase 46: Edit and Continue - a change in break mode goes into the running program (the lines below: the
    lines of the code window, from 0)"""
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Module")
    m = p.module("Module1")
    code(w, m, EC46)
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Ec46.vbp"))
    assert w.save_project()
    breaks = []
    w.runner.broke.connect(lambda mod, ln, why, det: breaks.append((mod, ln - m.code_offset() - 1, why)))

    def settle(seconds=30):
        t0 = time.time()
        while time.time() - t0 < seconds:
            app.processEvents()
            time.sleep(0.02)
            if w.runner.state != "running" and not w.runner.pending and time.time() - t0 > 0.2:
                return
        raise AssertionError("no answer from the program")

    def wait_break(n, seconds=60):
        t0 = time.time()
        while time.time() - t0 < seconds:
            app.processEvents()
            time.sleep(0.02)
            if len(breaks) >= n and w.runner.state == "break":
                settle()
                return
            if w.runner.state == "design" and time.time() - t0 > 0.5:
                raise AssertionError(f"the program ended; breaks {breaks}; {w.output.toPlainText()}")
        raise AssertionError(f"no break {n}: {breaks}")

    def caret(line):
        ed = w.open_code(m).editor
        ed.goto_line(line)
        return ed

    def settle_ui():                            # (Scintilla tells of the caret from the event loop)
        for _ in range(20):
            app.processEvents()
            time.sleep(0.01)

    def set_line(line, text):
        ed = w.open_code(m).editor
        ed.set_sel(ed.line_start(line), ed.line_end(line))
        ed.SendScintilla(S.SCI_REPLACESEL, 0, text.encode("utf-8"))

    asked = []
    oq = QMessageBox.question
    QMessageBox.question = lambda *a, **k: (asked.append(a[2] if len(a) > 2 else ""), QMessageBox.StandardButton.Cancel)[1]
    try:
        caret(4)
        w.toggle_breakpoint()                   # Log r
        w.run_start()
        wait_break(1)
        assert breaks[0] == ("Module1", 4, "bp") and w.runner.ec, (breaks, w.runner.ec)
        ed = w.open_code(m).editor
        assert not ed.SendScintilla(S.SCI_GETREADONLY), "the code is read-only in break mode"
        set_line(3, '        r = "w" & k')        # a statement: VB6 goes on with it
        caret(6)                                # (the line left: VB6's check)
        settle_ui()
        assert not asked, asked
        w.run_start()                           # F5: the change into the program, then on
        wait_break(2)
        assert breaks[1] == ("Module1", 4, "bp"), breaks
        assert w.runner.ec_gen == 1, w.runner.ec_gen
        set_line(4, '        Log r & "!"')        # the current line changes, then Set Next Statement to r = ...
        caret(3)
        w.set_next_statement()
        wait_break(3)
        assert breaks[2] == ("Module1", 3, "step"), breaks
        before = w.open_code(m).text().replace("\r\n", "\n")
        ed = caret(0)
        ed.SendScintilla(S.SCI_INSERTTEXT, ed.line_start(0), b"Public gX As Long\n")
        caret(5)                                # a Public variable: VB6 resets (Cancel: the code as it was)
        settle_ui()
        assert asked and "reset your project" in asked[0], asked
        assert w.open_code(m).text().replace("\r\n", "\n") == before, w.open_code(m).text()
        assert w.runner.state == "break"
        w.disable_breakpoints(True)
        w.run_start()
        wait(w)
    finally:
        QMessageBox.question = oq
    assert w.runner.state == "design", w.runner.state
    out = open(os.path.join(d, "out.txt")).read().split()
    assert out == ["v1", "w2!", "w3!", "end"], (out, w.output.toPlainText())
    done(w)


EC49_APP = """Sub Main()
    Dim c As New Project2.Class1
    Dim k As Long
    For k = 1 To 3
        c.Work k
    Next
    c.Done
End Sub
"""
EC49_LIB = """Public Sub Work(ByVal k As Long)
    Dim r As String
    r = "v" & k
    Log r
End Sub

Public Sub Done()
    Log "end"
End Sub

Private Sub Log(s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "/out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
"""


def t_ec49(d):
    """phase 49: a project group - the code of its ActiveX DLL is the program's (a break point in it, the yellow line,
    Edit and Continue there: a statement goes on, a new Public procedure of the class asks to reset - VB6 oracle
    VB-TESTS/DEV-49, cases g01 and g06)"""
    os.makedirs(os.path.join(d, "App"))
    os.makedirs(os.path.join(d, "Lib"))
    w = MainWindow()
    w.show()
    app_p = w.project
    w.add_module("Module")
    code(w, app_p.module("Module1"), EC49_APP)
    app_p.vbp.set("Startup", "Sub Main", quote=True)
    lib = w.add_project("OleDll")
    cls = lib.module("Class1")
    code(w, cls, EC49_LIB)
    saves(*[os.path.join(d, x) for x in ("App/Form1.frm", "App/Module1.bas", "App/App.vbp", "Lib/Class1.cls",
                                         "Lib/Lib.vbp", "Ec49.vbg")])
    assert w.save_group()
    w.group.set_reference(app_p, lib, True)
    w.set_active(app_p)
    assert w.save_project()
    breaks = []
    w.runner.broke.connect(lambda mod, ln, why, det: breaks.append((mod, ln - cls.code_offset() - 1, why)))

    def settle(seconds=30):
        t0 = time.time()
        while time.time() - t0 < seconds:
            app.processEvents()
            time.sleep(0.02)
            if w.runner.state != "running" and not w.runner.pending and time.time() - t0 > 0.2:
                return
        raise AssertionError("no answer from the program")

    def wait_break(n, seconds=90):
        t0 = time.time()
        while time.time() - t0 < seconds:
            app.processEvents()
            time.sleep(0.02)
            if len(breaks) >= n and w.runner.state == "break":
                settle()
                return
            if w.runner.state == "design" and time.time() - t0 > 0.5:
                raise AssertionError(f"the program ended; breaks {breaks}; {w.output.toPlainText()}")
        raise AssertionError(f"no break {n}: {breaks}")

    def caret(line):
        ed = w.open_code(cls).editor
        ed.goto_line(line)
        return ed

    def settle_ui():
        for _ in range(20):
            app.processEvents()
            time.sleep(0.01)

    def set_line(line, text):
        ed = w.open_code(cls).editor
        ed.set_sel(ed.line_start(line), ed.line_end(line))
        ed.SendScintilla(S.SCI_REPLACESEL, 0, text.encode("utf-8"))

    asked = []
    oq = QMessageBox.question
    QMessageBox.question = lambda *a, **k: (asked.append(a[2] if len(a) > 2 else ""), QMessageBox.StandardButton.Cancel)[1]
    try:
        caret(3)
        w.toggle_breakpoint()                   # Log r, in the class of the ActiveX DLL
        w.run_start()
        wait_break(1)
        assert breaks[0] == ("Class1", 3, "bp") and w.runner.ec, (breaks, w.runner.ec)
        assert w.runner.group_names == ["Project2"], w.runner.group_names
        ed = w.open_code(cls).editor
        assert not ed.SendScintilla(S.SCI_GETREADONLY), "the DLL's code is read-only in break mode"
        set_line(2, '    r = "w" & k')            # a statement: VB6 goes on with it (g01)
        caret(5)
        settle_ui()
        assert not asked, asked
        w.run_start()                           # F5: the change into the program (the DLL's unit), then on
        wait_break(2)
        assert breaks[1] == ("Class1", 3, "bp") and w.runner.ec_gen == 1, (breaks, w.runner.ec_gen)
        before = w.open_code(cls).text().replace("\r\n", "\n")
        ed = caret(5)
        ed.SendScintilla(S.SCI_INSERTTEXT, ed.line_start(5), b"Public Sub NewPub()\nEnd Sub\n")
        caret(0)                                # a new Public procedure of the class: VB6 resets (g06)
        settle_ui()
        assert asked and "reset your project" in asked[0], asked
        assert w.open_code(cls).text().replace("\r\n", "\n") == before, w.open_code(cls).text()
        assert w.runner.state == "break"
        w.disable_breakpoints(True)
        w.run_start()
        wait(w)
    finally:
        QMessageBox.question = oq
    assert w.runner.state == "design", w.runner.state
    out = open(os.path.join(d, "App", "out.txt")).read().split()
    assert out == ["v1", "w2", "w3", "end"], (out, w.output.toPlainText())
    done(w)


EC49C_LIB = """Public Sub Work(ByVal k As Long)
    Dim r As String
    r = "v" & k
    Log r
End Sub

Private Sub Log(s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "/out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
"""


def t_ec49c(d):
    """phase 49: Run of an ActiveX DLL (Wait for components to be created) - a program compiled while it runs calls
    it and stops in it; a statement changed there goes into that program (its copy of the component: lbvc wrote
    linbasic-debug-<component>.ec.c), a new Public procedure asks to reset (VB6 oracle VB-TESTS/DEV-49, c01, c06)"""
    import json
    import subprocess
    if os.name == "nt":
        return                                  # (Windows: the component is a COM server of its own - not here)
    w = MainWindow()
    w.show()
    w.new_project("OleDll")
    p = w.project
    cls = p.modules[0]
    code(w, cls, EC49C_LIB)
    saves(os.path.join(d, "Class1.cls"), os.path.join(d, "Ec49c.vbp"))
    assert w.save_project_as()
    cdir = os.path.join(d, "cli")
    os.makedirs(cdir)
    with open(os.path.join(cdir, "Client.bas"), "w", encoding="cp1252") as f:
        f.write('Attribute VB_Name = "Client"\nSub Main()\n    Dim o As Object, k As Long\n'
                '    Set o = CreateObject("Project1.Class1")\n    For k = 1 To 3\n        o.Work k\n    Next\nEnd Sub\n')
    with open(os.path.join(cdir, "Client.vbp"), "w", encoding="cp1252") as f:
        f.write('Type=Exe\nModule=Client; Client.bas\nStartup="Sub Main"\nName="Client"\n')
    dbgfile = os.path.join(os.environ.get("XDG_RUNTIME_DIR") or "/tmp", "linbasic-debug-project1")
    breaks = []
    w.runner.broke.connect(lambda mod, ln, why, det: breaks.append((mod, ln - cls.code_offset() - 1, why)))

    def until(cond, seconds=90, what=""):
        t0 = time.time()
        while time.time() - t0 < seconds:
            app.processEvents()
            time.sleep(0.02)
            if cond():
                for _ in range(10):
                    app.processEvents()
                    time.sleep(0.02)
                return
        raise AssertionError(f"{what}: {breaks}; {w.output.toPlainText()}")

    def caret(line):
        ed = w.open_code(cls).editor
        ed.goto_line(line)
        return ed

    def set_line(line, text):
        ed = w.open_code(cls).editor
        ed.set_sel(ed.line_start(line), ed.line_end(line))
        ed.SendScintilla(S.SCI_REPLACESEL, 0, text.encode("utf-8"))

    asked = []
    oq = QMessageBox.question
    QMessageBox.question = lambda *a, **k: (asked.append(a[2] if len(a) > 2 else ""), QMessageBox.StandardButton.Cancel)[1]
    cli = None
    try:
        caret(3)
        w.toggle_breakpoint()                   # Log r
        w.run_start()                           # F5 of the DLL: Wait for components to be created
        assert w.runner.state == "running" and os.path.exists(dbgfile), w.runner.state
        r = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(cdir, "Client.vbp"),
                            "-o", os.path.join(cdir, "client")], capture_output=True, text=True)
        assert r.returncode == 0, r.stderr
        assert os.path.exists(dbgfile + ".ec.c"), "the client has not the component's C for Edit and Continue"
        cli = subprocess.Popen([os.path.join(cdir, "client")], cwd=cdir)
        until(lambda: len(breaks) >= 1 and w.runner.state == "break", what="no break")
        assert breaks[0] == ("Class1", 3, "bp") and w.runner.ec, (breaks, w.runner.ec)
        set_line(2, '    r = "w" & k')            # a statement (c01)
        caret(5)
        until(lambda: True)
        assert not asked, asked
        w.run_start()                           # F5: the change into the client, then on
        until(lambda: len(breaks) >= 2 and w.runner.state == "break", what="no break 2")
        assert breaks[1] == ("Class1", 3, "bp") and w.runner.ec_gen == 1, (breaks, w.runner.ec_gen)
        before = w.open_code(cls).text().replace("\r\n", "\n")
        ed = caret(5)
        ed.SendScintilla(S.SCI_INSERTTEXT, ed.line_start(5), b"Public Sub NewPub()\nEnd Sub\n")
        caret(0)                                # a new Public procedure: VB6 resets (c06)
        until(lambda: True)
        assert asked and "reset your project" in asked[0], asked
        assert w.open_code(cls).text().replace("\r\n", "\n") == before
        w.disable_breakpoints(True)
        w.run_start()
        t0 = time.time()
        while cli.poll() is None and time.time() - t0 < 60:
            app.processEvents()
            time.sleep(0.02)
        assert cli.poll() == 0, cli.poll()
    finally:
        QMessageBox.question = oq
        if cli is not None and cli.poll() is None:
            cli.kill()
        w.run_end()
    assert w.runner.state == "design"
    assert not os.path.exists(dbgfile) and not os.path.exists(dbgfile + ".ec.c")
    out = open(os.path.join(cdir, "out.txt")).read().split()
    assert out == ["v1", "w2", "w3"], (out, w.output.toPlainText())
    done(w)


ED1_SRC = "Sub Main()\n    Dim a As Integer\n    a = 1\n    If a = 1 Then\n        a = 2\n    End If\nEnd Sub\n"
# what the VB6 IDE wrote at the end of every stage of DEV-8/ed1 (the code, without Attribute VB_Name)
ED1_ST1 = "Sub Main()\n'    Dim a As Integer\n'    a = 1\n'    If a = 1 Then\n'        a = 2\n'    End If\nEnd Sub\n"
ED1_ST2 = "Sub Main()\n    b = 3\n'    Dim a As Integer\n'    a = 1\n'    If a = 1 Then\n        a = 2\n    End If\nEnd Sub\n"
ED1_ST3 = ED1_ST2 + ("\nPublic Sub DoIt()\n\nEnd Sub\n\nPrivate Function Calc()\n\nEnd Function\n\n"
                     "Public Property Get Value() As Variant\n\nEnd Property\n\n"
                     "Public Property Let Value(ByVal vNewValue As Variant)\n\nEnd Property\n")
ED1_ST4 = "\nPublic Event Ev()\n" + ED1_ST3 + "\nPublic Static Sub Cnt()\n\nEnd Sub\n"
ED1_CLS = ("Option Explicit\nDim m As Long\n\nPublic Event Changed()\n\nSub Foo()\nEnd Sub\n\n\n"
           "Private Property Get Title() As Variant\n\nEnd Property\n\n"
           "Private Property Let Title(ByVal vNewValue As Variant)\n\nEnd Property\n")


def t_editor83(d):
    from lbstudio.dialogs import AddProcedureDialog
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Module")
    m = p.module("Module1")
    cw = w.open_code(m)
    ed = cw.editor
    ed.setText(ED1_SRC)

    def txt():
        return cw.text().replace("\r\n", "\n")

    def lines(a, b):                            # select from the start of line a to the end of line b
        ed.set_sel(ed.line_start(a), ed.line_end(b))

    def caret(line, col=6):
        ed.goto_pos(ed.line_start(line) + col)

    # stage 1: Comment Block on 4 selected lines, then on the caret's line
    lines(2, 5)
    w.comment_block()
    caret(1)
    w.comment_block()
    assert txt() == ED1_ST1, repr(txt())
    # a selection that ends at the start of a line leaves that line out
    ed.set_sel(ed.line_start(0), ed.line_start(1))
    w.comment_block()
    assert txt().startswith("'Sub Main()\n'    Dim"), repr(txt())
    ed.undo()
    assert txt() == ED1_ST1, repr(txt())        # one undo for the block
    # stage 2: Uncomment Block
    caret(3, 10)
    w.comment_block()                           # '' If
    caret(3, 10)
    w.comment_block(True)
    lines(4, 5)
    w.comment_block(True)
    ed.goto_pos(ed.line_end(0))
    ed.SendScintilla(S.SCI_INSERTTEXT, ed.line_end(0), b"\n    'b = 3")
    caret(1, 7)
    w.comment_block(True)
    caret(0, 3)
    w.comment_block(True)                       # no comment: nothing
    assert txt() == ED1_ST2, repr(txt())
    # stage 3: Add Procedure at the end of the module, wherever the caret is
    for name, kind, scope in (("DoIt", "Sub", "Public"), ("Calc", "Function", "Private"),
                              ("Value", "Property", "Public")):
        caret(0, 6)
        assert w.apply_add_procedure(cw, name, kind, scope, False) is None
    assert txt() == ED1_ST3, repr(txt())
    assert ed.line_from_pos(ed.pos()) == 18, ed.line_from_pos(ed.pos())     # the body of Property Get Value
    ed.undo()
    assert txt() == ED1_ST3[:ED1_ST3.index("\nPublic Property Get")], repr(txt())   # one undo for a procedure
    ed.redo()
    assert txt() == ED1_ST3, repr(txt())
    # stage 4: Statics; the messages (through the dialog); an Event in the declarations
    msgs = []
    oc = QMessageBox.critical
    QMessageBox.critical = lambda *a, **k: msgs.append(a[2])
    try:
        dlg = AddProcedureDialog(w, lambda *a: w.apply_add_procedure(cw, *a))
        dlg.set_values("Cnt", "Sub", "Public", True)
        dlg._ok()
        assert dlg.result() == 1 and not msgs, msgs
        dlg = AddProcedureDialog(w, lambda *a: w.apply_add_procedure(cw, *a))
        dlg.show()
        dlg.set_values("1abc")
        dlg._ok()
        assert msgs == ["Invalid procedure name"] and dlg.isVisible(), msgs      # the dialog stays
        dlg.set_values("DoIt")
        dlg._ok()
        assert msgs[-1] == "A procedure of that name already exists" and not dlg.isVisible(), msgs
    finally:
        QMessageBox.critical = oc
    caret(0, 6)
    assert w.apply_add_procedure(cw, "Ev", "Event", "Public", False) is None
    assert txt() == ED1_ST4, repr(txt())
    # stage 5: a class: the Event after the declarations, a Private Property
    w.add_module("Class")
    c1 = p.module("Class1")
    ccw = w.open_code(c1)
    ccw.editor.setText("Option Explicit\nDim m As Long\n\nSub Foo()\nEnd Sub\n\n")
    ccw.editor.goto_pos(ccw.editor.line_start(3) + 5)
    assert w.apply_add_procedure(ccw, "Changed", "Event", "Public", False) is None
    assert w.apply_add_procedure(ccw, "Title", "Property", "Private", False) is None
    assert ccw.text().replace("\r\n", "\n") == ED1_CLS, repr(ccw.text())
    # Bookmarks: Next / Previous through the modules, round
    cw = w.open_code(m)
    ed = cw.editor
    caret(2, 0)
    w.toggle_code_bookmark()
    caret(9, 0)
    w.toggle_code_bookmark()
    ccw = w.open_code(c1)
    ccw.editor.goto_line(1)
    w.toggle_code_bookmark()
    assert w._bookmarks(m) == [2, 9] and w._bookmarks(c1) == [1], (w._bookmarks(m), w._bookmarks(c1))
    cw = w.open_code(m)
    cw.editor.goto_line(0)
    seen = []
    for _ in range(4):
        w.next_bookmark(True)
        c = w.current_cw()
        seen.append((c.module.name, c.editor.line_from_pos(c.editor.pos())))
    assert seen == [("Module1", 2), ("Module1", 9), ("Class1", 1), ("Module1", 2)], seen
    w.next_bookmark(False)
    c = w.current_cw()
    assert (c.module.name, c.editor.line_from_pos(c.editor.pos())) == ("Class1", 1)
    # a code window closes: its bookmarks stay with the module
    w.code_windows[c1].close()
    app.processEvents()
    assert w._bookmarks(c1) == [1]
    ccw = w.open_code(c1)
    assert ccw.editor.SendScintilla(S.SCI_MARKERGET, 1) & (1 << 24)
    w.clear_bookmarks()
    assert not w._bookmarks(m) and not w._bookmarks(c1)
    # the Edit toolbar (View > Toolbars > Edit) has Comment Block and Uncomment Block
    acts = w.tb_edit.actions()
    assert w.a_comment in acts and w.a_uncomment in acts and w.a_bm_next in acts and w.tb_edit.isHidden()
    # Save: the .bas as VB6 wrote it
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Class1.cls"),
          os.path.join(d, "Ed83.vbp"))
    assert w.save_project()
    data = open(os.path.join(d, "Module1.bas"), newline="").read()
    assert data == 'Attribute VB_Name = "Module1"\r\n' + ED1_ST4.replace("\n", "\r\n"), repr(data)
    done(w)


ED2_SRC = ("Option Explicit\n\nPublic Sub Run()\nEnd Sub\n\nPublic Sub Hidden()\nEnd Sub\n\n"
           "Public Property Get Caption() As String\nEnd Property\n\nPublic Property Let Caption(ByVal v As String)\n"
           "End Property\n\nPublic Property Get Value() As Long\nEnd Property\n\n"
           "Public Property Let Value(ByVal n As Long)\nEnd Property\n")
# what the VB6 IDE wrote (DEV-8/ed2, stage 4)
ED2_ST4 = ("Option Explicit\n\nPublic Sub Run()\nAttribute Run.VB_UserMemId = 0\nEnd Sub\n\nPublic Sub Hidden()\n"
           "Attribute Hidden.VB_MemberFlags = \"40\"\nEnd Sub\n\nPublic Property Get Caption() As String\n"
           "Attribute Caption.VB_Description = \"Title Text\"\nAttribute Caption.VB_HelpID = 5\n"
           "Attribute Caption.VB_ProcData.VB_Invoke_Property = \";Appearance\"\nAttribute Caption.VB_UserMemId = -518\n"
           "Attribute Caption.VB_MemberFlags = \"200\"\nEnd Property\n\n"
           "Public Property Let Caption(ByVal v As String)\nEnd Property\n\nPublic Property Get Value() As Long\n"
           "Attribute Value.VB_MemberFlags = \"143c\"\nEnd Property\n\nPublic Property Let Value(ByVal n As Long)\n"
           "End Property\n")


def t_procattr83(d):
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Class")
    c1 = p.module("Class1")
    cw = w.open_code(c1)
    ed = cw.editor
    ed.setText(ED2_SRC)
    ed.goto_pos(ed.line_start(2) + 12)          # in "Public Sub Run()"
    dlg = w.procedure_attributes_dialog(cw)
    assert dlg.cur == "Run" and [dlg.name.itemText(i) for i in range(dlg.name.count())] == \
        ["Run", "Hidden", "Caption", "Value"]
    dlg.show_advanced()
    assert not dlg.adv_btn.isEnabled()
    # a Sub: Procedure ID (None, Default, AboutBox, Refresh) and Hide this member; the property options are off
    assert [dlg.procid.itemText(i) for i in range(dlg.procid.count())] == ["(None)", "(Default)", "AboutBox", "Refresh"]
    assert not dlg.category.isEnabled() and not dlg.flag_boxes["uidefault"].isEnabled() and \
        dlg.flag_boxes["hide"].isEnabled() and not dlg.binding_group.isEnabled()
    dlg.procid.setCurrentIndex(1)               # (Default)
    assert dlg.apply_btn.isEnabled()
    dlg._apply()
    assert "Attribute Run.VB_UserMemId = 0" in cw.text()
    # (the code window does not show the attribute lines, as VB6's: Apply leaves the code it shows as it was, and
    # Undo does not take it back - VB6 the same, DEV-63c)
    assert "Attribute" not in ed.text() and ed.text().replace("\r\n", "\n") == ED2_SRC
    assert not ed.isUndoAvailable() or ed.text().replace("\r\n", "\n") == ED2_SRC
    dlg.name.setCurrentIndex(1)                 # Hidden
    dlg.flag_boxes["hide"].setChecked(True)
    dlg.name.setCurrentIndex(2)                 # Caption: Hidden is applied on the way
    assert dlg.cur == "Caption" and dlg.category.isEnabled() and dlg.binding_group.isEnabled()
    assert dlg.procid.count() == 22 and dlg.procid.itemText(9) == "Caption"
    assert not dlg.flag_boxes["defaultbind"].isEnabled()      # until Property is data bound
    dlg.desc.setPlainText("Title Text")
    dlg.helpid.setText("5")
    dlg.procid.setCurrentIndex(9)
    dlg.category.setCurrentIndex(dlg.category.findText("Appearance"))
    dlg.flag_boxes["uidefault"].setChecked(True)
    dlg.name.setCurrentIndex(3)                 # Value
    for k in ("nobrowse", "bindable", "defaultbind", "displaybind", "requestedit", "immediatebind"):
        dlg.flag_boxes[k].setChecked(True)
    dlg._ok()
    got = cw.text().replace("\r\n", "\n")
    assert got == ED2_ST4, repr(got)
    # opened again: the values come back from the Attribute lines
    ed.goto_pos(ed.line_start(12) + 5)
    dlg = w.procedure_attributes_dialog(cw)
    assert dlg.cur == "Caption", dlg.cur
    assert dlg.desc.toPlainText() == "Title Text" and dlg.helpid.text() == "5" and \
        dlg.procid.currentText() == "Caption" and dlg.category.currentText() == "Appearance" and \
        dlg.flag_boxes["uidefault"].isChecked() and not dlg.flag_boxes["hide"].isChecked()
    dlg.reject()
    # a standard module: only Procedure ID and Hide this member, as in VB6 (DEV-8/ed2 stage 1)
    w.add_module("Module")
    m1 = p.module("Module1")
    mcw = w.open_code(m1)
    mcw.editor.setText("Option Explicit\n\nPublic Sub Run()\nEnd Sub\n\nPublic Property Get Caption() As String\n"
                       "End Property\n\nPublic Property Let Caption(ByVal v As String)\nEnd Property\n")
    dlg = w.procedure_attributes_dialog(mcw)
    dlg.name.setCurrentIndex(1)                 # a Property in a module
    assert not dlg.category.isEnabled() and not dlg.flag_boxes["nobrowse"].isEnabled()
    dlg.name.setCurrentIndex(0)
    dlg.desc.setPlainText("Runs It")
    dlg.helpid.setText("12")
    dlg._ok()
    assert mcw.text().replace("\r\n", "\n").startswith(
        "Option Explicit\n\nPublic Sub Run()\nAttribute Run.VB_Description = \"Runs It\"\nAttribute Run.VB_HelpID = 12\n"
        "End Sub\n"), repr(mcw.text())
    # Refresh and AboutBox (DEV-8/ed2 stage 6, Class6.cls)
    w.add_module("Class")
    c2 = p.module("Class2")
    c2cw = w.open_code(c2)
    c2cw.editor.setText("Public Sub Run()\nEnd Sub\n\nPublic Sub About()\nEnd Sub\n")
    c2cw.editor.goto_pos(c2cw.editor.length())   # the caret at the end: the dialog opens on About (as VB6)
    dlg = w.procedure_attributes_dialog(c2cw)
    assert dlg.cur == "About", dlg.cur
    dlg.name.setCurrentIndex(0)                 # Run
    assert dlg.cur == "Run"
    dlg.procid.setCurrentIndex(dlg.procid.findText("Refresh"))
    dlg._apply()
    dlg.name.setCurrentIndex(1)
    dlg.procid.setCurrentIndex(dlg.procid.findText("AboutBox"))
    dlg._ok()
    assert c2cw.text().replace("\r\n", "\n") == ("Public Sub Run()\nAttribute Run.VB_UserMemId = -550\nEnd Sub\n\n"
                                                 "Public Sub About()\nAttribute About.VB_UserMemId = -552\nEnd Sub\n"), \
        repr(c2cw.text())
    # Save: the Attribute lines in the .cls as VB6 writes them
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Class1.cls"), os.path.join(d, "Module1.bas"),
          os.path.join(d, "Class2.cls"), os.path.join(d, "Pa83.vbp"))
    assert w.save_project()
    data = open(os.path.join(d, "Class1.cls"), newline="").read()
    assert data.endswith("Attribute VB_Exposed = False\r\n" + ED2_ST4.replace("\n", "\r\n")), repr(data[-400:])
    done(w)


PR1_MODULE = ("Sub Main()\n    MsgBox \"Hello\"\nEnd Sub\n\nSub LongOne()\n    Dim x As Integer\n" +
              "".join(f"    x = {i} ' line {i:03d}\n" for i in range(1, 101)) + "End Sub\n")


def t_print83(d):
    from PyQt6.QtCore import QMarginsF
    from PyQt6.QtGui import QPageLayout, QPageSize
    from PyQt6.QtPrintSupport import QPrinter
    from lbstudio import printing
    from lbstudio.dialogs import PrintDialog
    w = MainWindow()
    w.show()
    p = w.project
    f1 = p.module("Form1")
    w.open_code(f1).editor.setText("Private Sub Command1_Click()\n    MsgBox \"Hi\"\nEnd Sub\n")
    w.add_module("Module")
    m1 = p.module("Module1")
    cw = w.open_code(m1)
    cw.editor.setText(PR1_MODULE)
    # Current Project, Code (DEV-8/pr1 project2.xps): Form1, then Module1 on two pages
    pages = w.print_layout("project", {"code"}, 79)
    assert [k for k, _ in pages] == ["text"] * 3, pages
    assert pages[0][1] == ["Form1 - 1", "", "Private Sub Command1_Click()", '    MsgBox "Hi"', "End Sub"], pages[0]
    p2, p3 = pages[1][1], pages[2][1]
    assert len(p2) == 79 and p2[:5] == ["Module1 - 1", "", "Sub Main()", '    MsgBox "Hello"', "End Sub"] and \
        p2[-1] == "    x = 71 ' line 071", (len(p2), p2[:5], p2[-1])
    assert p3[:3] == ["Module1 - 2", "", "    x = 72 ' line 072"] and p3[-1] == "End Sub" and len(p3) == 32, p3
    # Selection (selection.xps): the header too
    cw.editor.set_sel(cw.editor.line_start(0), cw.editor.line_start(3))
    assert w.print_layout("selection", {"code"}, 79) == \
        [("text", ["Module1 - 1", "", "Sub Main()", '    MsgBox "Hello"', "End Sub"])]
    # a form, Current Module (project.xps): its code, Form As Text, Form Image, each on its own pages
    w.open_designer(f1)
    pages = w.print_layout("module", {"code", "text", "image"}, 79)
    assert [k for k, _ in pages] == ["text", "text", "image"], pages
    ft = pages[1][1]
    assert ft[:4] == ["Form1 - 1", "", "VERSION 5.00", "Begin VB.Form Form1 "] and ft[-1] == "End", ft
    assert not any(x.startswith("Attribute") for x in ft)
    pm = w.form_image(f1)
    assert pm is not None and not pm.isNull() and pm.width() > 50, pm
    # the Print dialog: Selection when there is one; Form Image / Form As Text for a form or Current Project
    dlg = PrintDialog(w, "Test", has_selection=True, form_active=False)
    assert dlg.r_sel.isChecked() and not dlg.c_image.isEnabled() and dlg.c_code.isChecked()
    dlg.r_proj.setChecked(True)
    assert dlg.c_image.isEnabled() and dlg.c_text.isEnabled()
    dlg.c_text.setChecked(True)
    assert dlg.values() == {"range": "project", "what": {"code", "text"}, "quality": "High", "to_file": False}
    dlg = PrintDialog(w, "Test", has_selection=False, form_active=True)
    assert not dlg.r_sel.isEnabled() and dlg.r_mod.isChecked() and dlg.c_image.isEnabled()
    # printed: a PDF on A4 without margins at 600 dpi (as the XPS writer): 79 lines a page, 5 pages
    pr = QPrinter(QPrinter.PrinterMode.HighResolution)
    pr.setOutputFormat(QPrinter.OutputFormat.PdfFormat)
    out = os.path.join(d, "project.pdf")
    pr.setOutputFileName(out)
    pr.setPageSize(QPageSize(QPageSize.PageSizeId.A4))
    pr.setPageMargins(QMarginsF(0, 0, 0, 0), QPageLayout.Unit.Millimeter)
    pr.setResolution(600)
    assert printing.lines_per_page(pr) == 79, printing.lines_per_page(pr)
    assert printing.metrics(600) == (83, 88, 65)
    n = w.do_print("project", {"code", "text", "image"}, printer=pr)
    assert n == 5, n
    import re
    data = open(out, "rb").read()
    assert len(re.findall(rb"/Type\s*/Page[^s]", data)) == 5, len(re.findall(rb"/Type\s*/Page[^s]", data))
    done(w)



# the .vbp files the VB6 IDE wrote in DEV-8/pp1 (Project Properties, phase 8.5)
PP1 = {
    'base': 'Type=Exe\nForm=Form1.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="Form1"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'a': 'Type=Exe\nForm=F6.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="Form1"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'b': 'Type=Exe\nForm=F6.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="Form1"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'c': 'Type=Exe\nForm=F6.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nIconForm="Form1"\nStartup="Form1"\nHelpFile=""\nTitle="b"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'generall': 'Type=Exe\nForm=Form1.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="Form1"\nHelpFile="my.hlp"\nNoControlUpgrade=1\nCommand32=""\nName="MyProj"\nHelpContextID="7"\nDescription="Desc text"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'make': 'Type=Exe\nForm=Form1.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nIconForm="Form1"\nStartup="Form1"\nHelpFile="my.hlp"\nNoControlUpgrade=1\nTitle="My App"\nCommand32="-x 1"\nName="MyProj"\nHelpContextID="7"\nDescription="Desc text"\nCompatibleMode="0"\nMajorVer=2\nMinorVer=3\nRevisionVer=4\nAutoIncrementVer=1\nServerSupportFiles=0\nVersionComments="c1"\nVersionCompanyName="co1"\nVersionFileDescription="fd1"\nVersionLegalCopyright="lc1"\nVersionLegalTrademarks="lt1"\nVersionProductName="pn1"\nCondComp="DBG = 1"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nRemoveUnusedControlInfo=0\n',
    'compile': 'Type=Exe\nForm=Form1.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nIconForm="Form1"\nStartup="Form1"\nHelpFile="my.hlp"\nNoControlUpgrade=1\nTitle="My App"\nCommand32="-x 1"\nName="MyProj"\nHelpContextID="7"\nDescription="Desc text"\nCompatibleMode="0"\nMajorVer=2\nMinorVer=3\nRevisionVer=4\nAutoIncrementVer=1\nServerSupportFiles=0\nVersionComments="c1"\nVersionCompanyName="co1"\nVersionFileDescription="fd1"\nVersionLegalCopyright="lc1"\nVersionLegalTrademarks="lt1"\nVersionProductName="pn1"\nCondComp="DBG = 1"\nCompilationType=0\nOptimizationType=1\nFavorPentiumPro(tm)=-1\nCodeViewDebugInfo=-1\nNoAliasing=-1\nBoundsCheck=-1\nOverflowCheck=-1\nFlPointCheck=-1\nFDIVCheck=-1\nUnroundedFP=-1\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nRemoveUnusedControlInfo=0\n',
    'pcode': 'Type=Exe\nForm=Form1.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nIconForm="Form1"\nStartup="Form1"\nHelpFile="my.hlp"\nNoControlUpgrade=1\nTitle="My App"\nCommand32="-x 1"\nName="MyProj"\nHelpContextID="7"\nDescription="Desc text"\nCompatibleMode="0"\nMajorVer=2\nMinorVer=3\nRevisionVer=4\nAutoIncrementVer=1\nServerSupportFiles=0\nVersionComments="c1"\nVersionCompanyName="co1"\nVersionFileDescription="fd1"\nVersionLegalCopyright="lc1"\nVersionLegalTrademarks="lt1"\nVersionProductName="pn1"\nCondComp="DBG = 1"\nCompilationType=-1\nOptimizationType=1\nFavorPentiumPro(tm)=-1\nCodeViewDebugInfo=-1\nNoAliasing=-1\nBoundsCheck=-1\nOverflowCheck=-1\nFlPointCheck=-1\nFDIVCheck=-1\nUnroundedFP=-1\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nRemoveUnusedControlInfo=0\n',
    'ax1': 'Type=OleExe\nClass=Class1; C7.cls\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'ax2': 'Type=OleExe\nClass=Class1; C7.cls\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=1\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=-1\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=3\n',
    'ax3': 'Type=OleExe\nClass=Class1; C13.cls\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'ax4': 'Type=OleExe\nClass=Class1; C13.cls\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=-1\nMaxNumberOfThreads=1\n',
    'dll1': 'Type=OleDll\nClass=Class1; C8.cls\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=1\n',
    'dll2': 'Type=OleDll\nClass=Class1; C8.cls\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nDllBaseAddress=&H12340000\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=-1\nRetained=1\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=0\n',
    'dbg1': 'Type=OleDll\nClass=Class1; C8.cls\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nDllBaseAddress=&H12340000\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=-1\nRetained=1\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=0\nDebugStartupOption=2\nDebugStartupComponent=C:\\Windows\\notepad.exe\n',
    'dbg2': 'Type=OleDll\nClass=Class1; C8.cls\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nDllBaseAddress=&H12340000\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=-1\nRetained=1\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=0\nDebugStartupOption=3\nDebugStartupComponent=http://localhost/\nUseExistingBrowser=0\n',
    'dbg3': 'Type=OleDll\nClass=Class1; C8.cls\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nDllBaseAddress=&H12340000\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=-1\nRetained=1\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=0\nDebugStartupOption=0\nUseExistingBrowser=0\n',
    'ocx1': 'Type=Control\nUserControl=U10.ctl\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=1\n',
    'ocx2': 'Type=Control\nUserControl=U10.ctl\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nRequireLicenseKey=1\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=1\nDebugStartupOption=1\nDebugStartupComponent=UserControl1\n',
    'ocx3': 'Type=Control\nUserControl=U10.ctl\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nRequireLicenseKey=1\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=1\nDebugStartupOption=1\nDebugStartupComponent=UserControl1\n',
    'ocx4': 'Type=Control\nUserControl=U10.ctl\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nRequireLicenseKey=1\nNoControlUpgrade=1\nTitle="ocx3"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=1\nRemoveUnusedControlInfo=0\nDebugStartupOption=1\nDebugStartupComponent=UserControl1\n',
    'ocx5': 'Type=Control\nUserControl=U10.ctl\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nRequireLicenseKey=1\nNoControlUpgrade=1\nTitle="ocx3"\nExeName32="ocx4.ocx"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nCompatibleEXE32="ocx4.ocx"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=1\nRemoveUnusedControlInfo=0\nDebugStartupOption=1\nDebugStartupComponent=UserControl1\n',
    'ocx6': 'Type=Control\nUserControl=U10.ctl\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nRequireLicenseKey=1\nNoControlUpgrade=1\nTitle="ocx3"\nExeName32="ocx4.ocx"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="2"\nCompatibleEXE32="ocx4.ocx"\nVersionCompatible32="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=1\nRemoveUnusedControlInfo=0\nDebugStartupOption=1\nDebugStartupComponent=UserControl1\n',
    'ocx7': 'Type=Control\nUserControl=U10.ctl\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nRequireLicenseKey=1\nNoControlUpgrade=1\nTitle="ocx3"\nExeName32="ocx4.ocx"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nCompatibleEXE32="ocx4.ocx"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=1\nRemoveUnusedControlInfo=0\nDebugStartupOption=1\nDebugStartupComponent=UserControl1\n',
    'ocx8': 'Type=Control\nUserControl=U10.ctl\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="(None)"\nHelpFile=""\nRequireLicenseKey=1\nNoControlUpgrade=1\nTitle="ocx3"\nExeName32="ocx4.ocx"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nCompatibleEXE32="ocx4.ocx"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nThreadingModel=1\nRemoveUnusedControlInfo=0\nDebugStartupOption=1\nDebugStartupComponent=UserControl1\n',
    'ex1': 'Type=Exe\nForm=F14.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="Form1"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'ex2': 'Type=Exe\nForm=F14.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="Form1"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\nDebugStartupOption=0\n',
    'ex3': 'Type=OleDll\nForm=F14.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nIconForm="Form1"\nStartup="Sub Main"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'ex5': 'Type=Exe\nForm=F17.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="Form1"\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'ex6': 'Type=Exe\nForm=F17.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nStartup="Sub Main"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'ex7': 'Type=Exe\nForm=F14.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nIconForm="Form1"\nStartup="Sub Main"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="0"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=0\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'ex8': 'Type=OleExe\nForm=F17.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nIconForm="Form1"\nStartup="Sub Main"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
    'ex9': 'Type=Control\nForm=F17.frm\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation\nIconForm="Form1"\nStartup="Sub Main"\nHelpFile=""\nCommand32=""\nName="Project1"\nHelpContextID="0"\nCompatibleMode="1"\nMajorVer=1\nMinorVer=0\nRevisionVer=0\nAutoIncrementVer=0\nServerSupportFiles=0\nVersionCompanyName="home"\nCompilationType=0\nOptimizationType=0\nFavorPentiumPro(tm)=0\nCodeViewDebugInfo=0\nNoAliasing=0\nBoundsCheck=0\nOverflowCheck=0\nFlPointCheck=0\nFDIVCheck=0\nUnroundedFP=0\nStartMode=1\nUnattended=0\nRetained=0\nThreadPerObject=0\nMaxNumberOfThreads=1\n',
}


def _pp1_project(d, name, text=None):
    """the project of a .vbp of DEV-8/pp1 in a folder of its own (its form, class, user control made as VB6 makes
    them), opened as the IDE opens it"""
    from lbstudio import vbmodel
    folder = os.path.join(d, name)
    os.makedirs(folder, exist_ok=True)
    text = PP1[name] if text is None else text
    for line in text.split("\n"):
        k, _, v = line.partition("=")
        if k == "Form":
            src = vbmodel.NEW_FORM.format(name="Form1")
        elif k == "Class":
            v = v.split(";")[1].strip()
            src = vbmodel.NEW_CLASS.format(name="Class1", exposed="True")
        elif k == "UserControl":
            src = vbmodel.NEW_UCTL.format(name="UserControl1", exposed="True")
        else:
            continue
        with open(os.path.join(folder, v), "w", encoding="cp1252", newline="\r\n") as f:
            f.write(src)
    path = os.path.join(folder, name + ".vbp")
    with open(path, "w", encoding="cp1252", newline="\r\n") as f:
        f.write(text)
    return vbmodel.VBProject.open(path, "cp1252")


def _pp1_dialog(w, p, *pages):
    from lbstudio.dialogs import ProjectPropertiesDialog
    dlg = ProjectPropertiesDialog(w, p)
    assert dlg.tabs.currentIndex() == 0                 # it opens on General (DEV-8/pp1 stage 14)
    for page in pages:                                  # the pages shown: what VB6 writes on OK follows them
        dlg.tabs.setCurrentIndex(dlg.PAGES.index(page))
    return dlg


def _pp1_check(p, want):
    got = p.vbp.dumps().replace("\r\n", "\n")
    assert got == PP1[want], f"{want}:\n" + "\n".join(
        x for x in __import__("difflib").unified_diff(PP1[want].split("\n"), got.split("\n"), lineterm=""))


def t_projprops85(d):
    from lbstudio import projprops, vbmodel
    w = MainWindow()
    w.show()
    crit = QMessageBox.critical
    QMessageBox.critical = lambda *a, **k: None
    try:
        # General: OK alone writes HelpFile="" (a -> b); the name, the help file, Upgrade ActiveX Controls (generall)
        p = _pp1_project(d, "base")
        dlg = _pp1_dialog(w, p)
        assert [dlg.startup.itemText(i) for i in range(dlg.startup.count())] == ["Sub Main", "Form1"]
        assert not dlg.unattended.isEnabled() and not dlg.license.isEnabled() and not dlg.retained.isEnabled() and \
            not dlg.threading.isEnabled() and dlg.threading.currentIndex() == -1 and not dlg.per_object.isEnabled() \
            and dlg.pool.isChecked() and dlg.upgrade.isChecked()
        assert not dlg.compat_box.isEnabled() and not dlg.standalone.isEnabled() and not dlg.debug_box.isEnabled() \
            and not dlg.dllbase.isEnabled() and dlg.native.isChecked() and dlg.dllbase.text() == "&H11000000"
        assert dlg._ok() and not dlg.messages
        assert p.vbp.dumps().replace("\r\n", "\n") == PP1["base"].replace('Startup="Form1"\n',
                                                                          'Startup="Form1"\nHelpFile=""\n')
        p = _pp1_project(d, "base")
        dlg = _pp1_dialog(w, p)
        dlg.pname.setText("MyProj")
        dlg.helpfile.setText("my.hlp")
        dlg.helpctx.setText("7")
        dlg.desc.setText("Desc text")
        dlg.upgrade.setChecked(False)
        dlg._ok()
        _pp1_check(p, "generall")
        # Make: shown, it writes IconForm and Title (the name of the .vbp): b -> c
        p = _pp1_project(d, "b")
        dlg = _pp1_dialog(w, p, "make")
        assert dlg.title.text() == "b" and dlg.icon.currentText() == "Form1" and not dlg.icon_view.pixmap().isNull()
        dlg._ok()
        _pp1_check(p, "c")
        # Make: the version, the Version Information, the arguments (generall -> make)
        p = _pp1_project(d, "generall")
        dlg = _pp1_dialog(w, p, "make")
        dlg.major.setValue(2)
        dlg.minor.setValue(3)
        dlg.revision.setValue(4)
        dlg.autoinc.setChecked(True)
        dlg.title.setText("My App")
        for row, text in enumerate(("c1", "co1", "fd1", "lc1", "lt1", "pn1")):
            dlg.info_list.setCurrentRow(row)
            dlg.info_value.setPlainText(text)
        dlg.info_list.setCurrentRow(1)
        assert dlg.info_value.toPlainText() == "co1"
        dlg.command.setText("-x 1")
        dlg.condcomp.setText("DBG = 1")
        dlg.remove_unused.setChecked(False)
        dlg._ok()
        _pp1_check(p, "make")
        # (LinBASIC Studio's own, Phase 20.11: Make > Windows Program - GUI by default with no line, Console as
        # [LinBASIC] Subsystem=Console at the end of the .vbp, GUI again takes it away)
        pc = _pp1_project(d + "-console", "make")
        dlg = _pp1_dialog(w, pc, "make")
        assert dlg.gui.isChecked() and not dlg.console.isChecked()
        dlg.console.setChecked(True)
        dlg._ok()
        assert pc.vbp.dumps().replace("\r\n", "\n").endswith("[LinBASIC]\nSubsystem=Console\n") and pc.vbp.console
        dlg = _pp1_dialog(w, pc, "make")
        assert dlg.console.isChecked()
        dlg.gui.setChecked(True)
        dlg._ok()
        assert pc.vbp.dumps().replace("\r\n", "\n") == PP1["make"] and not pc.vbp.console
        # (LinBASIC Studio's own, task #63: Make > Linux Plug-ins - a program that loads plug-ins as [LinBASIC]
        # PluginHost=1; a component that Make also builds as a plug-in as [LinBASIC] Plugin=1, only for an ActiveX
        # DLL / Control; unchecked, no line)
        dlg = _pp1_dialog(w, pc, "make")
        assert not dlg.plugin.isEnabled() and not dlg.plugin_host.isChecked()
        dlg.plugin_host.setChecked(True)
        dlg._ok()
        assert pc.vbp.dumps().replace("\r\n", "\n").endswith("[LinBASIC]\nPluginHost=1\n")
        dlg = _pp1_dialog(w, pc, "make")
        assert dlg.plugin_host.isChecked()
        dlg.plugin_host.setChecked(False)
        dlg._ok()
        assert pc.vbp.dumps().replace("\r\n", "\n") == PP1["make"]
        pd = _pp1_project(d + "-plugin", "ex3")
        dlg = _pp1_dialog(w, pd, "make")
        assert dlg.plugin.isEnabled() and not dlg.plugin.isChecked()
        dlg.plugin.setChecked(True)
        dlg._ok()
        assert pd.vbp.dumps().replace("\r\n", "\n").endswith("[LinBASIC]\nPlugin=1\n")
        # Compile: Small Code, Pentium Pro, Symbolic Debug Info, the six Advanced Optimizations; then P-Code
        p = _pp1_project(d, "make")
        dlg = _pp1_dialog(w, p, "compile")
        dlg.small.setChecked(True)
        dlg.pentium.setChecked(True)
        dlg.symdebug.setChecked(True)
        from lbstudio.dialogs import AdvancedOptimizationsDialog
        adv = AdvancedOptimizationsDialog(dlg, dlg.s["advanced"])
        assert [cb.text() for cb in adv.boxes.values()] == [t for t, _ in projprops.ADVANCED]
        for cb in adv.boxes.values():
            cb.setChecked(True)
        dlg.s["advanced"] = adv.values()
        dlg._ok()
        _pp1_check(p, "compile")
        p = _pp1_project(d, "compile")
        dlg = _pp1_dialog(w, p, "compile")
        dlg.pcode.setChecked(True)
        assert not dlg.native_group.isEnabled()
        dlg._ok()
        _pp1_check(p, "pcode")
        # an ActiveX EXE: Unattended Execution, Thread Pool of 3, Remote Server Files, No Compatibility (ax1 -> ax2)
        p = _pp1_project(d, "ax1")
        dlg = _pp1_dialog(w, p, "component")
        assert dlg.unattended.isEnabled() and not dlg.license.isEnabled() and not dlg.retained.isEnabled() and \
            not dlg.threading.isEnabled() and dlg.per_object.isEnabled() and dlg.threads.isEnabled()
        assert [dlg.startup.itemText(i) for i in range(dlg.startup.count())] == ["(None)", "Sub Main"]
        assert dlg.activex.isChecked() and dlg.standalone.isEnabled() and dlg.proj_compat.isChecked()
        assert dlg.debug_box.isEnabled() and not dlg.dbg_comp.isEnabled() and dlg.dbg_wait.isChecked()
        dlg.unattended.setChecked(True)
        dlg.threads.setValue(3)
        dlg.remote.setChecked(True)
        dlg.no_compat.setChecked(True)
        assert not dlg.compat_path.isEnabled()
        dlg._ok()
        _pp1_check(p, "ax2")
        # Thread per Object: the threads are off (ax3 -> ax4)
        p = _pp1_project(d, "ax3")
        dlg = _pp1_dialog(w, p)
        dlg.per_object.setChecked(True)
        assert not dlg.threads.isEnabled()
        dlg._ok()
        _pp1_check(p, "ax4")
        # an ActiveX DLL: Retained In Memory once Unattended Execution is on, Single Threaded, DLL Base Address
        p = _pp1_project(d, "dll1")
        dlg = _pp1_dialog(w, p, "compile")
        assert dlg.threading.isEnabled() and dlg.threading.currentText() == "Apartment Threaded"
        assert not dlg.per_object.isEnabled() and dlg.unattended.isEnabled() and not dlg.retained.isEnabled()
        dlg.unattended.setChecked(True)
        assert dlg.retained.isEnabled()
        dlg.retained.setChecked(True)
        dlg.threading.setCurrentIndex(dlg.threading.findText("Single Threaded"))
        assert dlg.dllbase.isEnabled()
        dlg.dllbase.setText("&H12340000")
        dlg._ok()
        _pp1_check(p, "dll2")
        # Debugging: Start program, Start browser with URL, Wait for components (dll2 -> dbg1 / dbg2 / dbg3)
        p = _pp1_project(d, "dll2")
        dlg = _pp1_dialog(w, p, "debugging")
        assert not dlg.dbg_comp.isEnabled() and dlg.dbg_wait.isChecked() and dlg.use_existing.isChecked()
        dlg.dbg_prog.setChecked(True)
        assert dlg.dbg_prog_path.isEnabled() and not dlg.dbg_url_text.isEnabled()
        dlg.dbg_prog_path.setText("C:\\Windows\\notepad.exe")
        dlg._ok()
        _pp1_check(p, "dbg1")
        p = _pp1_project(d, "dbg1")
        dlg = _pp1_dialog(w, p, "debugging")
        assert dlg.dbg_prog.isChecked() and dlg.dbg_prog_path.text() == "C:\\Windows\\notepad.exe"
        dlg.dbg_url.setChecked(True)
        dlg.dbg_url_text.setText("http://localhost/")
        dlg.use_existing.setChecked(False)
        dlg._ok()
        _pp1_check(p, "dbg2")
        p = _pp1_project(d, "dbg2")
        dlg = _pp1_dialog(w, p, "debugging")
        dlg.dbg_wait.setChecked(True)
        dlg._ok()
        _pp1_check(p, "dbg3")
        # an ActiveX Control: Require License Key, Start component with its user controls (ocx1 -> ocx2)
        p = _pp1_project(d, "ocx1")
        dlg = _pp1_dialog(w, p, "debugging")
        assert not dlg.unattended.isEnabled() and dlg.license.isEnabled() and not dlg.retained.isEnabled() and \
            dlg.threading.isEnabled() and dlg.threading.currentText() == "Apartment Threaded"
        assert dlg.dbg_comp.isEnabled() and dlg.dbg_comp.isChecked() and \
            [dlg.dbg_comp_list.itemText(i) for i in range(dlg.dbg_comp_list.count())] == ["UserControl1"]
        dlg.license.setChecked(True)
        dlg._ok()
        _pp1_check(p, "ocx2")
        # Upgrade ActiveX Controls off, Make shown (no form: no IconForm), Remove information off (ocx3 -> ocx4)
        p = _pp1_project(d, "ocx3")
        dlg = _pp1_dialog(w, p, "make")
        assert not dlg.icon.isEnabled() and dlg.title.text() == "ocx3" and dlg.icon_view.pixmap().isNull()
        dlg.upgrade.setChecked(False)
        dlg.remove_unused.setChecked(False)
        dlg._ok()
        _pp1_check(p, "ocx4")
        # Binary Compatibility: a file that is not there is refused, the dialog stays on Component (stage 11)
        p = _pp1_project(d, "ocx4")
        before = p.vbp.dumps()
        dlg = _pp1_dialog(w, p)
        dlg.bin_compat.setChecked(True)
        dlg.compat_path.setText("C:\\pp1\\ocx1.ocx")
        assert dlg._ok() is False and dlg.result() == 0
        assert dlg.messages == [("error", "Unable to set the version compatible component: C:\\pp1\\ocx1.ocx")]
        assert dlg.tabs.currentIndex() == dlg.PAGES.index("component") and dlg.bin_compat.isChecked() and \
            dlg.compat_path.text() == "C:\\pp1\\ocx1.ocx" and p.vbp.dumps() == before
        dlg.reject()
        # Binary -> Project -> No with the made ocx4.ocx (ocx5 -> ocx6 -> ocx7 -> ocx8; stage 22)
        p = _pp1_project(d, "ocx5")
        open(os.path.join(os.path.dirname(p.path), "ocx4.ocx"), "wb").close()
        dlg = _pp1_dialog(w, p)
        assert dlg.proj_compat.isChecked() and dlg.compat_path.text() == "ocx4.ocx"
        dlg.bin_compat.setChecked(True)
        assert dlg._ok() and not dlg.messages
        _pp1_check(p, "ocx6")
        dlg = _pp1_dialog(w, p)
        dlg.proj_compat.setChecked(True)
        dlg._ok()
        _pp1_check(p, "ocx7")
        dlg = _pp1_dialog(w, p)
        dlg.no_compat.setChecked(True)
        assert not dlg.compat_path.isEnabled() and dlg.compat_path.text() == "ocx4.ocx"
        dlg._ok()
        _pp1_check(p, "ocx8")
        dlg = _pp1_dialog(w, p)                     # Project Compatibility with a file that is not there
        dlg.proj_compat.setChecked(True)
        dlg.compat_path.setText("C:\\pp1\\nofile.ocx")
        assert dlg._ok() is False and dlg.messages[0][1].endswith("C:\\pp1\\nofile.ocx")
        dlg.reject()
        dlg = _pp1_dialog(w, p)                     # Binary with an empty box: refused too (stage 23)
        dlg.bin_compat.setChecked(True)
        dlg.compat_path.setText("")
        assert dlg._ok() is False and dlg.messages == [("error", "Unable to set the version compatible component: ")]
        dlg.reject()
        # a Standard EXE: the Debugging page shown writes DebugStartupOption=0 (ex1 -> ex2); Sub Main (ex5 -> ex6)
        p = _pp1_project(d, "ex1")
        dlg = _pp1_dialog(w, p, "debugging")
        dlg._ok()
        _pp1_check(p, "ex2")
        p = _pp1_project(d, "ex5")
        dlg = _pp1_dialog(w, p)
        dlg.startup.setCurrentText("Sub Main")
        dlg._ok()
        assert not dlg.messages
        _pp1_check(p, "ex6")
        # a new Project Type (stages 15-20): Sub Main and IconForm, StartMode, CompatibleMode, the Debugging lines
        # dropped, no ThreadingModel; on OK "Project 'Start Mode' property has been changed."
        for src, ptype, want in (("ex2", "OleDll", "ex3"), ("ex3", "Exe", "ex7"), ("ex5", "OleExe", "ex8"),
                                 ("ex5", "Control", "ex9")):
            p = _pp1_project(d, src)
            dlg = _pp1_dialog(w, p)
            dlg.ptype.setCurrentIndex(dlg.ptype.findData(ptype))
            assert not dlg.messages                     # not when it is chosen: on OK
            if ptype != "Exe":
                assert [dlg.startup.itemText(i) for i in range(dlg.startup.count())] == ["(None)", "Sub Main"]
                assert dlg.startup.currentText() == "Sub Main" and not dlg.unattended.isEnabled()   # the form
            if ptype in ("OleDll", "Control"):
                assert dlg.threading.isEnabled() and dlg.threading.currentText() == "Single Threaded"
            assert dlg.license.isEnabled() == (ptype == "Control")
            assert dlg._ok()
            assert dlg.messages == [("warning", "Project 'Start Mode' property has been changed.")], dlg.messages
            _pp1_check(p, want)
        # a new project of each type: StartMode as VB6 (ax1, dll1, ocx1: 1), ThreadingModel for a DLL / a control
        for ptype, sm, tm in (("Exe", "0", None), ("OleExe", "1", None), ("OleDll", "1", "1"), ("Control", "1", "1")):
            p = vbmodel.VBProject.new("cp1252", ptype)
            assert p.vbp.get("StartMode") == sm and p.vbp.get("ThreadingModel") == tm, (ptype, p.vbp.dumps())
        # the menu: Project > Project1 Properties... on the project of the window
        dlg = w.project_properties_dialog()
        assert dlg.windowTitle() == "Project1 - Project Properties" and dlg.tabs.count() == 5 and \
            [dlg.tabs.tabText(i) for i in range(5)] == ["General", "Make", "Compile", "Component", "Debugging"]
        dlg.reject()
    finally:
        QMessageBox.critical = crit
    done(w)


# the .frm files the VB6 IDE wrote in DEV-8/fd1 (the form designer, phase 8.4)
FD1 = {
    'F1': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   3600\n      TabIndex        =   2\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   1\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'h1': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   3600\n      TabIndex        =   2\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1820\n      TabIndex        =   1\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'h2': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   3840\n      TabIndex        =   2\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1935\n      TabIndex        =   1\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'h3': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   3600\n      TabIndex        =   2\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1815\n      TabIndex        =   1\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'h4': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   2445\n      TabIndex        =   2\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1245\n      TabIndex        =   1\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'h5': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   2685\n      TabIndex        =   2\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1365\n      TabIndex        =   1\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'h6': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   2685\n      TabIndex        =   2\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1362\n      TabIndex        =   1\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'v1': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   2685\n      TabIndex        =   2\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1362\n      TabIndex        =   1\n      Top             =   1140\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'v2': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   2685\n      TabIndex        =   2\n      Top             =   2160\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1362\n      TabIndex        =   1\n      Top             =   1260\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'v3': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   2685\n      TabIndex        =   2\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1362\n      TabIndex        =   1\n      Top             =   1140\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'v4': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   2685\n      TabIndex        =   2\n      Top             =   1110\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1362\n      TabIndex        =   1\n      Top             =   735\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'm1': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command4 \n      Caption         =   "Command4"\n      Height          =   495\n      Left            =   5000\n      TabIndex        =   3\n      Top             =   240\n      Width           =   700\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   3612\n      TabIndex        =   2\n      Top             =   1110\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1826\n      TabIndex        =   1\n      Top             =   735\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'm2': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command4 \n      Caption         =   "Command4"\n      Height          =   495\n      Left            =   5715\n      TabIndex        =   3\n      Top             =   240\n      Width           =   700\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   4095\n      TabIndex        =   2\n      Top             =   1110\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   2070\n      TabIndex        =   1\n      Top             =   735\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1000\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    's3a': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command4 \n      Caption         =   "Command4"\n      Height          =   500\n      Left            =   5010\n      TabIndex        =   3\n      Top             =   1300\n      Width           =   700\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   4080\n      TabIndex        =   2\n      Top             =   1080\n      Width           =   855\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   2040\n      TabIndex        =   1\n      Top             =   720\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   500\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1095\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    's3': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command4 \n      Caption         =   "Command4"\n      Height          =   500\n      Left            =   5040\n      TabIndex        =   3\n      Top             =   1320\n      Width           =   735\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   4080\n      TabIndex        =   2\n      Top             =   1080\n      Width           =   855\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   2040\n      TabIndex        =   1\n      Top             =   720\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   500\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1095\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    's4a': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.TextBox Text1 \n      Height          =   500\n      Left            =   250\n      TabIndex        =   4\n      Text            =   "Text1"\n      Top             =   2010\n      Width           =   1010\n   End\n   Begin VB.CommandButton Command4 \n      Caption         =   "Command4"\n      Height          =   500\n      Left            =   5040\n      TabIndex        =   3\n      Top             =   1320\n      Width           =   735\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   4080\n      TabIndex        =   2\n      Top             =   1080\n      Width           =   855\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   2040\n      TabIndex        =   1\n      Top             =   720\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   500\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1095\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    's4': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.TextBox Text1 \n      Height          =   500\n      Left            =   240\n      TabIndex        =   4\n      Text            =   "Text1"\n      Top             =   2040\n      Width           =   1095\n   End\n   Begin VB.CommandButton Command4 \n      Caption         =   "Command4"\n      Height          =   500\n      Left            =   5040\n      TabIndex        =   3\n      Top             =   1320\n      Width           =   735\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   4080\n      TabIndex        =   2\n      Top             =   1080\n      Width           =   855\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   2040\n      TabIndex        =   1\n      Top             =   720\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   500\n      Left            =   240\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1095\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    's4-locked': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   LockControls    =   -1  \'True\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.TextBox Text1 \n      Height          =   500\n      Left            =   240\n      TabIndex        =   4\n      Text            =   "Text1"\n      Top             =   2040\n      Width           =   1095\n   End\n   Begin VB.CommandButton Command4 \n      Caption         =   "Command4"\n      Height          =   500\n      Left            =   5040\n      TabIndex        =   3\n      Top             =   1320\n      Width           =   735\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   4080\n      TabIndex        =   2\n      Top             =   1080\n      Width           =   855\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   2040\n      TabIndex        =   1\n      Top             =   720\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   500\n      Left            =   360\n      TabIndex        =   0\n      Top             =   240\n      Width           =   1215\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    't1': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   1800\n      TabIndex        =   0\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   2\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   5400\n      TabIndex        =   1\n      Top             =   2400\n      Width           =   1140\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    't2': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   1800\n      TabIndex        =   0\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   1\n      Top             =   960\n      Width           =   1200\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    't3': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   2\n      Top             =   1680\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   1800\n      TabIndex        =   0\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   1\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.Label Label1 \n      Caption         =   "Label1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   3\n      Top             =   1680\n      Width           =   1215\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    't4': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   3  \'Windows Default\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   3\n      Top             =   1680\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   1800\n      TabIndex        =   1\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   2\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.Label Label1 \n      Caption         =   "Label1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   0\n      Top             =   1680\n      Width           =   1215\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'l1': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   2  \'CenterScreen\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   3\n      Top             =   1680\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   1800\n      TabIndex        =   1\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   2\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.Label Label1 \n      Caption         =   "Label1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   0\n      Top             =   1680\n      Width           =   1215\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'l2': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   120\n   ClientTop       =   450\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   3\n      Top             =   1680\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   1800\n      TabIndex        =   1\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   2\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.Label Label1 \n      Caption         =   "Label1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   0\n      Top             =   1680\n      Width           =   1215\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'l3': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   4575\n   ClientTop       =   1875\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   3\n      Top             =   1680\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   1800\n      TabIndex        =   1\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   2\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.Label Label1 \n      Caption         =   "Label1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   0\n      Top             =   1680\n      Width           =   1215\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'l4': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   4575\n   ClientTop       =   1875\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   StartUpPosition =   1  \'CenterOwner\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   3\n      Top             =   1680\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   1800\n      TabIndex        =   1\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   2\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.Label Label1 \n      Caption         =   "Label1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   0\n      Top             =   1680\n      Width           =   1215\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
    'l5': 'VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   "Form1"\n   ClientHeight    =   3750\n   ClientLeft      =   9045\n   ClientTop       =   5310\n   ClientWidth     =   7305\n   LinkTopic       =   "Form1"\n   ScaleHeight     =   3750\n   ScaleWidth      =   7305\n   Begin VB.CommandButton Command1 \n      Caption         =   "Command1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   3\n      Top             =   1680\n      Width           =   1215\n   End\n   Begin VB.CommandButton Command3 \n      Caption         =   "Command3"\n      Height          =   615\n      Left            =   1800\n      TabIndex        =   1\n      Top             =   1920\n      Width           =   800\n   End\n   Begin VB.CommandButton Command2 \n      Caption         =   "Command2"\n      Height          =   375\n      Left            =   1560\n      TabIndex        =   2\n      Top             =   960\n      Width           =   1200\n   End\n   Begin VB.Label Label1 \n      Caption         =   "Label1"\n      Height          =   495\n      Left            =   3000\n      TabIndex        =   0\n      Top             =   1680\n      Width           =   1215\n   End\nEnd\nAttribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n',
}


def _fd1_designer(w, d, name, text):
    """a project with the form of a .frm of DEV-8/fd1, opened in the designer"""
    folder = os.path.join(d, name)
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, "F.frm"), "w", encoding="cp1252", newline="\r\n") as f:
        f.write(text)
    vbp = os.path.join(folder, "fd1.vbp")
    with open(vbp, "w", encoding="cp1252", newline="\r\n") as f:
        f.write(PP1["base"].replace("Form=Form1.frm", "Form=F.frm"))
    for q in ([w.project] if w.project else []):
        q.dirty = False
        for m in q.modules:
            m.dirty = False
    assert w.open_project(vbp)
    dz = w.current_designer()
    assert dz is not None and dz.root.name == "Form1"
    return dz


def _fd1_text(dz):
    """the .frm the designer would save"""
    out = os.path.join(os.path.dirname(dz.module.path), "out.frm")
    dz.module.write_form(out, permanent=False)
    return open(out, encoding="cp1252").read().replace("\r\n", "\n")


def _fd1_check(dz, want):
    got = _fd1_text(dz)
    assert got == FD1[want], f"{want}:\n" + "\n".join(
        __import__("difflib").unified_diff(FD1[want].split("\n"), got.split("\n"), lineterm=""))


def _fd1_items(dz, *names):
    byname = {c.name: c for c in dz.root.walk()}
    return [dz.items[byname[n]] for n in names]


def t_formdesign84(d):
    from lbstudio import formops as F
    from lbstudio.dialogs import OptionsDialog
    w = MainWindow()
    w.show()
    K = Qt.Key
    M = Qt.KeyboardModifier
    # Format menu: with the form selected only Lock Controls (DEV-8/fd1 stage 1)
    dz = _fd1_designer(w, d, "a", FD1["F1"])
    dz.select([])
    w.update_format_menu()
    assert not any(a.isEnabled() for acts in w.fmt_actions.values() for a in acts) and w.a_lock.isEnabled()
    titles = [a.text() for a in w.format_menu.actions() if not a.isSeparator()]
    assert titles == ["&Align", "&Make Same Size", "Size to Gr&id", "&Horizontal Spacing", "&Vertical Spacing",
                      "&Center in Form", "&Order", "&Lock Controls"], titles
    # Horizontal Spacing (stage 3): Command3 has the solid handles; the leftmost stays
    c1, c2, c3 = _fd1_items(dz, "Command1", "Command2", "Command3")
    dz.select([c1, c2, c3], primary=c3)
    w.update_format_menu()
    assert all(a.isEnabled() for acts in w.fmt_actions.values() for a in acts)
    for how, want in (("equal", "h1"), ("increase", "h2"), ("decrease", "h3"), ("remove", "h4")):
        dz.spacing(False, how)
        _fd1_check(dz, want)
    dz.select([c2, c1, c3], primary=c3)          # stage 4: the order of the selection does not matter
    dz.spacing(False, "increase")
    _fd1_check(dz, "h5")
    dz.spacing(False, "equal")
    _fd1_check(dz, "h6")
    dz.select([c1, c2, c3], primary=c3)          # stage 5: Vertical Spacing
    for how, want in (("equal", "v1"), ("increase", "v2"), ("decrease", "v3"), ("remove", "v4")):
        dz.spacing(True, how)
        _fd1_check(dz, want)
    # stage 6: a fourth button, Make Equal; Increase with a grid of 240
    dz.add_default("CommandButton")
    c4 = _fd1_items(dz, "Command4")[0]
    dz.set_rect(c4, 5000, 240, 700, 495)
    dz.select([c1, c2, c3, c4], primary=c4)
    dz.spacing(False, "equal")
    _fd1_check(dz, "m1")
    dz.grid_w = dz.grid_h = 240
    dz.spacing(False, "increase")
    _fd1_check(dz, "m2")
    # Size to Grid (stages 8, 9): Left / Top / right edge on the grid, the Height stays
    dz = _fd1_designer(w, d, "b", FD1["s3a"])
    dz.select(_fd1_items(dz, "Command4"))
    dz.size_to_grid()
    _fd1_check(dz, "s3")
    dz = _fd1_designer(w, d, "c", FD1["s4a"])
    dz.select(_fd1_items(dz, "Text1"))
    w.update_format_menu()                      # one control: Align to Grid, Size to Grid; not Spacing
    one = [a.text() for a in w.fmt_actions["one"] if a.isEnabled()]
    assert "Size to Gr&id" in one and "to &Grid" in one and not any(a.isEnabled() for a in w.fmt_actions["two"])
    # the IDE back from another program with a click on the menu: no current window in QMdiArea for a moment
    w.mdi.currentSubWindow = lambda: None
    try:
        for a in w.fmt_actions["one"]:
            a.setEnabled(False)
        w.a_lock.setEnabled(False)
        w.update_format_menu()
        assert w.current_designer() is dz and w.a_lock.isEnabled()
        assert all(a.isEnabled() for a in w.fmt_actions["one"])
    finally:
        del w.mdi.currentSubWindow
    dz.size_to_grid()
    _fd1_check(dz, "s4")
    # Lock Controls (stage 10): the mouse does not move or size them; Ctrl+arrow and Shift+arrow do
    dz.toggle_lock()
    assert dz.locked
    w.update_format_menu()
    assert w.a_lock.isChecked()
    b1 = _fd1_items(dz, "Command1")[0]
    # the designer draws light, whatever the theme of the IDE / the system (the program follows the system)
    from PyQt6.QtGui import QPalette
    assert b1.visual.palette().color(QPalette.ColorRole.Button).name() == "#f0f0f0"
    assert b1.visual.palette().color(QPalette.ColorRole.ButtonText).name() == "#000000"
    assert b1.visual.style().name().lower() == "fusion"
    assert dz.surface.palette().color(QPalette.ColorRole.Base).name() == "#ffffff"
    dz.select([b1])
    r0 = b1.rect_twips()
    QTest.mousePress(b1, Qt.MouseButton.LeftButton, M.NoModifier, QPoint(5, 5))
    QTest.mouseMove(b1, QPoint(60, 40))
    QTest.mouseRelease(b1, Qt.MouseButton.LeftButton, M.NoModifier, QPoint(60, 40))
    app.processEvents()
    assert b1.rect_twips() == r0, (r0, b1.rect_twips())
    hnd = next(x for x in dz.surface.handles if x.pos_name == "e")
    QTest.mousePress(hnd, Qt.MouseButton.LeftButton, M.NoModifier, QPoint(3, 3))
    assert dz.surface.resizing is None
    QTest.mouseRelease(hnd, Qt.MouseButton.LeftButton, M.NoModifier, QPoint(3, 3))
    assert dz.surface.handles and not any(h.solid() for h in dz.surface.handles)   # stage 20: all hollow
    dz.arrow_key(K.Key_Right, M.ControlModifier)
    dz.arrow_key(K.Key_Right, M.ShiftModifier)
    _fd1_check(dz, "s4-locked")
    dz.toggle_lock()
    assert not dz.locked and "LockControls" not in _fd1_text(dz)
    assert all(h.solid() for h in dz.surface.handles)          # one control: its handles solid again
    # the arrow keys (stages 11-15): Ctrl / Shift by the grid or by a pixel; an arrow alone selects
    assert F.nudge(240, 1, 120, True) == 360 and F.nudge(360, 1, 120, False) == 375 and \
        F.nudge(375, 1, 120, True) == 495 and F.nudge(1000, 1, 120, True, size=True) == 1125 and \
        F.nudge(1125, 1, 120, False, size=True) == 1140 and F.nudge(1260, -1, 120, True, size=True) == 1140
    dz = _fd1_designer(w, d, "e", FD1["F1"])
    c1, c2, c3 = _fd1_items(dz, "Command1", "Command2", "Command3")

    def arrow(start, key):
        dz.select([start])
        dz.arrow_key(key, M.NoModifier)
        return dz.primary.ctl.name

    assert arrow(c1, K.Key_Right) == "Command2"                       # stage 11
    dz.set_rect(c1, 5400, 2400, 1140, 495)                            # stage 14
    assert [arrow(c3, K.Key_Right), arrow(c2, K.Key_Left), arrow(c1, K.Key_Up), arrow(c2, K.Key_Down),
            arrow(c1, K.Key_Left)] == ["Command1", "Command2", "Command1", "Command2", "Command3"]
    dz.set_rect(c3, 1800, 1920, 800, 615)                             # stage 15
    assert [arrow(c2, K.Key_Right), arrow(c2, K.Key_Down), arrow(c3, K.Key_Up)] == \
        ["Command1", "Command3", "Command2"]
    # Tab order (stage 16, on the form of stage 15): TabIndex 0 moves the others up; Delete closes the gap; new
    # controls come last
    c1, c3 = _fd1_items(dz, "Command1", "Command3")
    dz.set_tabindex(c3.ctl, 0)
    _fd1_check(dz, "t1")
    dz.select([c1])
    dz.delete_selection()
    _fd1_check(dz, "t2")
    dz.add_default("CommandButton")
    dz.add_default("Label")
    _fd1_check(dz, "t3")
    dz.set_tabindex(_fd1_items(dz, "Label1")[0].ctl, 0)
    _fd1_check(dz, "t4")
    # Form Layout (stages 17-19): Startup Position, dragging, the forms whose designer is open
    fl = w.formlayout
    assert fl.designers() == [dz]
    fl.set_startup(dz, 2)
    _fd1_check(dz, "l1")
    fl.set_startup(dz, 0)
    _fd1_check(dz, "l2")
    b, cap, menu = dz.frame_w.frame()
    fl._place(dz, 4575 - b * 15, 1875 - (b + cap + menu) * 15, final=True)
    _fd1_check(dz, "l3")
    fl.set_startup(dz, 1)
    _fd1_check(dz, "l4")
    fl._place(dz, 9045 - b * 15, 5310 - (b + cap + menu) * 15, final=True)
    _fd1_check(dz, "l5")
    r = fl.to_widget(fl.window_twips(dz))
    menu_ = fl.context_menu(r.center().toPoint())
    texts = [a.text() for a in menu_.actions() if not a.isSeparator()]
    assert texts == ["Resolution &Guides", "Startup &Position", "Doc&kable", "&Hide"], texts
    sp = next(a for a in menu_.actions() if a.text() == "Startup &Position").menu()
    assert [a.text() for a in sp.actions()] == ["&Manual", "Center &Owner", "Center &Screen", "&Windows Default"] and \
        sp.actions()[0].isChecked()
    # stage 20: Resolution Guides on at first; Dockable off puts the window among the code and form windows
    assert settings.DEFAULTS["layout_guides"] is True and settings.DEFAULTS["layout_dockable"] is True
    acts = {a.text(): a for a in menu_.actions()}
    assert acts["Resolution &Guides"].isChecked() == fl.guides and acts["Doc&kable"].isEnabled() and \
        acts["Doc&kable"].isChecked()
    from PyQt6.QtWidgets import QMdiArea
    QDW = Qt.DockWidgetArea
    tabbed = w.mdi.viewMode() == QMdiArea.ViewMode.TabbedView
    if not tabbed:
        w.toggle_tabbed()
    w.set_layout_dockable(False)                # windows as tabs: a free window that does not dock
    app.processEvents()
    assert w.layout_sub is None and w.dock_layout.isFloating() and w.dock_layout.widget() is fl
    assert w.dock_layout.allowedAreas() == QDW.NoDockWidgetArea and not w.dock_layout.isHidden()
    assert w.dock_layout.width() < 400 and fl.designers() == [dz]
    vpr = QRect(w.mdi.viewport().mapToGlobal(QPoint(0, 0)), w.mdi.viewport().size())
    assert vpr.contains(w.dock_layout.pos()), (vpr, w.dock_layout.pos())     # in the MDI area, by the form
    acts = {a.text(): a for a in fl.context_menu(r.center().toPoint()).actions()}
    assert not acts["Doc&kable"].isChecked()
    w.hide_layout()
    assert w.dock_layout.isHidden()
    w.show_layout()
    assert not w.dock_layout.isHidden()
    w.toggle_tabbed()                           # the MDI view: a small window among the others (VB6)
    app.processEvents()
    assert w.layout_sub is not None and w.layout_sub.widget() is fl and w.layout_sub in w.mdi.subWindowList()
    assert w.dock_layout.isHidden() and not w.layout_sub.isMaximized() and w.layout_sub.width() < 400
    assert fl.designers() == [dz]
    w.hide_layout()
    assert w.layout_sub.isHidden()
    w.show_layout()
    assert not w.layout_sub.isHidden()
    w.toggle_tabbed()                           # back to tabs: the free window again
    app.processEvents()
    assert w.layout_sub is None and w.dock_layout.isFloating() and w.dock_layout.widget() is fl
    w.set_layout_dockable(True)
    app.processEvents()
    assert w.layout_sub is None and w.dock_layout.widget() is fl and settings.S["layout_dockable"] is True
    assert not w.dock_layout.isFloating() and w.dock_layout.allowedAreas() == QDW.AllDockWidgetAreas
    if not tabbed:
        w.toggle_tabbed()
    assert fl.designers() == [dz]
    w.add_module("Form")                        # a second form in the designer: two in the layout
    assert len(fl.designers()) == 2
    w.design_windows[w.project.module("Form2")].close()
    app.processEvents()
    assert fl.designers() == [dz]
    # Tools > Options > General: Form Grid Settings
    dlg = OptionsDialog(w)
    assert dlg.grid_w.value() == 120 and dlg.grid_h.value() == 120 and dlg.show_grid.isChecked() and \
        dlg.align_grid.isChecked()
    dlg.grid_w.setValue(240)
    dlg.align_grid.setChecked(False)
    dlg._ok()
    w.apply_grid_settings()
    assert dz.grid_w == 240 and dz.grid_h == 120 and not dz.align_grid
    settings.S["grid_width"] = 120
    settings.S["align_grid"] = True
    w.apply_grid_settings()
    done(w)


RS1 = os.path.join(HERE, "rs1")                 # the files the VB 6 Resource Editor wrote (DEV-8/rs1)


def _rs1(name):
    with open(os.path.join(RS1, name), "rb") as f:
        return f.read()


# the menus of VB6 (DEV-8/me1, Standard EXE with Form1 in the designer): text | shortcut, in order; the menus of
# LinBASIC Studio may have more items between them (its own commands)
VB6_MENUS = {
    "&File": ["&New Project|Ctrl+N", "&Open Project...|Ctrl+O", "A&dd Project...", "&Remove Project", "Sa&ve Project",
              "Sav&e Project As...", "&Save Form1|Ctrl+S", "Save Form1 &As...", "&Print...|Ctrl+P", "Print Set&up...",
              "Ma&ke Project1.exe...", "Make Project &Group...", "E&xit|Alt+Q"],
    "&Edit": ["Can't Undo|Ctrl+Z", "Can't Redo|", "Cu&t|Ctrl+X", "&Copy|Ctrl+C", "&Paste|Ctrl+V", "Paste Lin&k",
              "&Delete|Del", "Select &All|Ctrl+A", "&Find...|Ctrl+F", "Find &Next|F3", "R&eplace...|Ctrl+H",
              "&Indent|Tab", "&Outdent|Shift+Tab", "Insert Fi&le...", "List Properties/Met&hods|Ctrl+J",
              "Li&st Constants|Ctrl+Shift+J", "&Quick Info|Ctrl+I", "Para&meter Info|Ctrl+Shift+I",
              "Complete &Word|Ctrl+Space", "&Bookmarks"],
    "&View": ["&Code", "O&bject|Shift+F7", "&Definition|Shift+F2", "Last Positio&n|Ctrl+Shift+F2",
              "&Object Browser|F2", "&Immediate Window|Ctrl+G", "Local&s Window", "Watc&h Window",
              "Call Stac&k...|Ctrl+L", "&Project Explorer|Ctrl+R", "Properties &Window|F4", "&Form Layout Window",
              "Property Pa&ges|Shift+F4",
              "Toolbo&x", "Color Pa&lette", "&Toolbars"],
    "&Project": ["Add &Form", "Add MD&I Form", "Add &Module", "Add &Class Module", "Add &User Control",
                 "Add &Property Page", "Add User &Document", "Add WebClass", "Add Data Report", "Add DHTML Page",
                 "Add Data Environment", "More ActiveX Desi&gners...", "&Add File...|Ctrl+D", "&Remove Form1",
                 "Refere&nces...", "C&omponents...|Ctrl+T", "Project1 Prop&erties..."],
    "&Debug": ["Step &Into|F8", "Step &Over|Shift+F8", "Step O&ut|Ctrl+Shift+F8", "&Run To Cursor|Ctrl+F8",
               "&Add Watch...", "&Edit Watch...|Ctrl+W", "&Quick Watch...|Shift+F9", "&Toggle Breakpoint|F9",
               "&Clear All Breakpoints|Ctrl+Shift+F9", "Set &Next Statement|Ctrl+F9", "Show Ne&xt Statement"],
    "&Run": ["&Start|F5", "Start With &Full Compile|Ctrl+F5", "Brea&k|Ctrl+Break", "&End", "&Restart|Shift+F5"],
    "&Tools": ["Add &Procedure...", "Procedure &Attributes...", "&Menu Editor...|Ctrl+E", "&Options..."],
    "&Add-Ins": ["&Visual Data Manager...", "&Add-In Manager..."],
    "&Window": ["S&plit", "Tile &Horizontally", "Tile &Vertically", "&Cascade", "&Arrange Icons"],
    "&Help": ["&Contents...", "&Index...", "&Search...", "&About LinBASIC Studio..."],
}
# the commands of VB6's menus (data/vb6/ide_commands.json) that LinBASIC Studio leaves out (user, 2026-11-17):
# Data View, the Enterprise tools, SourceSafe, the Microsoft links, and what the IDE itself does not have
VB6_LEFT_OUT = {"Save Selection", "Save Change Script", "Get", "Check Out", "Check In", "Undo Check Out",
                "Technical Support", "Microsoft on the Web", "About Microsoft Visual Basic...", "Report Designer...",
                "Debug Options...  (Do not localize this string)", "Disable All Watches", "More Windows...",
                "Arrange Buttons", "Tab Order", "Undo", "Redo", "Save <File Name>", "Save <File Name> As...",
                "Remove <Item>", "<Project Name> Properties...", "Make <Project>..."}
# still to come in Phase 8.7
VB6_PENDING_87 = set()


def _menu_items(menu):
    out = []
    for a in menu.actions():
        if a.isSeparator():
            continue
        text, tab, shown = a.text().partition("\t")      # a shortcut Qt names otherwise (Ctrl+Break)
        out.append((text, shown if tab else a.shortcut().toString(), a))
    return out


def t_menus87(d):
    """Phase 8.7: the menus as VB6's (DEV-8/me1)"""
    import json
    w = MainWindow()
    w.show()
    app.processEvents()
    assert (w.tb_pos.text(), w.tb_size.text()) == ("0, 0", "4800 x 3600")   # at once, for the first form
    mb = w.menuBar()
    tops = [a.text() for a in mb.actions()]
    assert tops == ["&File", "&Edit", "&View", "&Project", "F&ormat", "&Debug", "&Run", "&Query", "D&iagram",
                    "&Tools", "&Add-Ins", "&Window", "&Help"], tops          # (Query, Diagram: phase 12.3)
    for a in mb.actions():
        a.menu().aboutToShow.emit()
    for title, want in VB6_MENUS.items():
        menu = next(a.menu() for a in mb.actions() if a.text() == title)
        have = _menu_items(menu)
        k = 0
        for item in want:
            text, _, key = item.partition("|")
            while k < len(have) and have[k][0] != text:
                k += 1
            assert k < len(have), (title, item, [h[0] for h in have])
            if "|" in item:
                assert have[k][1] == key, (title, item, have[k][1])
            k += 1
    # grey as in VB6 with the form in the designer
    edit = {t: a for t, _, a in _menu_items(next(a.menu() for a in mb.actions() if a.text() == "&Edit"))}
    assert not edit["Can't Undo"].isEnabled() and not edit["Paste Lin&k"].isEnabled()
    assert not edit["Insert Fi&le..."].isEnabled() and not edit["&Find..."].isEnabled()
    proj = {t: a for t, _, a in _menu_items(next(a.menu() for a in mb.actions() if a.text() == "&Project"))}
    for t in ("Add User &Document", "Add WebClass", "Add DHTML Page"):
        assert not proj[t].isEnabled(), t
    assert proj["More ActiveX Desi&gners..."].isEnabled()     # (phase 31: Microsoft UserConnection)
    assert proj["Add &Form"].isEnabled() and proj["&Remove Form1"].isEnabled()
    w._update_file_actions()                    # one project, no group: Make Project Group... grey (me2-23)
    assert not w.a_make_group.isEnabled()
    # Project > Add MDI Form (DEV-8/me2 stage 1): the dialog (New), the .frm as VB6 writes it, one per project
    from PyQt6.QtCore import QTimer as _QT0
    w.S["add_mdi_nodialog"] = False
    w.update_project_menu()
    assert w.a_add_mdi.isEnabled()

    def _new_mdi():
        dlg = w._last_add_mdi
        assert dlg.windowTitle() == "Add MDI Form" and dlg.tabs.tabText(0) == "New" and dlg.tabs.tabText(1) == "Existing"
        assert dlg.items.currentItem().text() == "MDI Form" and not dlg.dont_show.isChecked()
        dlg.b_open.click()
    _QT0.singleShot(0, _new_mdi)
    w.a_add_mdi.trigger()
    mdi = w.project.module("MDIForm1")
    assert mdi is not None and mdi.display_kind == "MDIForm" and w.project.mdi_form() is mdi
    mdi.save(os.path.join(d, "MDIForm1.frm"))
    got = open(os.path.join(d, "MDIForm1.frm"), "rb").read().decode("cp1252")
    want = ("VERSION 5.00\r\nBegin VB.MDIForm MDIForm1 \r\n   BackColor       =   &H8000000C&\r\n"
            "   Caption         =   \"MDIForm1\"\r\n   ClientHeight    =   3030\r\n   ClientLeft      =   120\r\n"
            "   ClientTop       =   450\r\n   ClientWidth     =   4560\r\n   LinkTopic       =   \"MDIForm1\"\r\n"
            "   StartUpPosition =   3  'Windows Default\r\nEnd\r\nAttribute VB_Name = \"MDIForm1\"\r\n"
            "Attribute VB_GlobalNameSpace = False\r\nAttribute VB_Creatable = False\r\n"
            "Attribute VB_PredeclaredId = True\r\nAttribute VB_Exposed = False\r\n")
    assert got == want, got
    ents = [(k.strip(), v) for k, v in w.project.vbp.entries if v is not None]
    i_mdi = next(i for i, (k, v) in enumerate(ents) if k == "Form" and "MDIForm1.frm" in v)
    i_ref = max(i for i, (k, v) in enumerate(ents) if k == "Reference")
    assert i_mdi == i_ref + 1, ents                     # Form=MDIForm1.frm right after the Reference (VB6)
    assert ents[:3] == [("Type", "Exe"), ("Form", "Form1.frm"), ("Reference", ents[2][1])], ents[:3]   # new project
    assert w.designer_title(mdi).startswith("Project1 - MDIForm1 (MDIForm)")
    md = w.design_windows[mdi].widget()
    assert md.surface.palette().window().color().name() == "#ababab"           # AppWorkspace
    w.update_project_menu()
    assert not w.a_add_mdi.isEnabled()                                          # one MDI form per project
    w.design_windows[mdi].close()
    w.project.remove_module(mdi)
    w.fill_tree()
    w.update_project_menu()
    assert w.a_add_mdi.isEnabled()
    # the code window: Undo after typing, Insert File, the window list
    m = w.project.modules[0]
    cw = w.open_code(m)
    app.processEvents()
    from PyQt6.Qsci import QsciScintilla as _S
    cw.editor.SendScintilla(_S.SCI_REPLACESEL, 0, b"' typed")         # an edit that can be undone
    w.update_edit_menu()
    assert w.current_editor() is cw.editor, w.current_sub()
    assert w.a_undo.text() == "&Undo" and w.a_undo.isEnabled(), w.a_undo.text()
    assert w.a_insert_file.isEnabled() and w.a_redo.text() == "Can't Redo"
    from lbstudio import mainwindow as _mw
    assert _mw.INSERT_FILE_FILTER.split(";;") == ["Text Files (*.txt)", "Basic Files (*.bas)",
                                                  "Class Files (*.cls)", "All Files (*)"]
    w.fill_window_menu()
    names = [a.text() for a in w.window_menu.actions() if not a.isSeparator()]
    assert names[:5] == ["S&plit", "Tile &Horizontally", "Tile &Vertically", "&Cascade", "&Arrange Icons"], names
    assert any(t.startswith("&1 ") for t in names) and any(a.isChecked() for a in w.window_menu.actions())
    # Window > Split: two panes of one text (DEV-8/me2 pictures 5, 6)
    assert w.a_split.isEnabled() and not w.a_split.isChecked()
    w.a_split.trigger()
    app.processEvents()
    assert cw.is_split() and len(cw.panes()) == 2 and cw.second.isVisible()
    top, bottom = cw.second, cw.first
    assert cw.splitter.indexOf(top) == 0 and cw.splitter.indexOf(bottom) == 1
    top.SendScintilla(_S.SCI_DOCUMENTEND)
    top.SendScintilla(_S.SCI_REPLACESEL, 0, b"\r\n' second pane")
    assert bottom.all_text() == top.all_text() and "' second pane" in bottom.all_text()
    top.setFocus()
    cw._pane_focused(top)
    assert w.current_editor() is top and w._cw_of(top) is cw
    w.fill_window_menu()
    assert w.a_split.isChecked()
    w.a_split.trigger()                                  # again: one pane, the text stays
    app.processEvents()
    assert not cw.is_split() and cw.panes() == [bottom] and w.current_editor() is bottom
    from PyQt6 import sip as _sip
    assert _sip.isdeleted(top)                           # gone at once: no orphan pane calling a closed window
    assert "' second pane" in bottom.all_text()
    cw.set_split(True)
    cw.splitter.setSizes([0, 300])                       # the bar dragged to the top: one pane again
    cw._splitter_moved(0, 1)
    assert not cw.is_split()
    # View > Color Palette (DEV-8/me2 pictures 7, 8): a colour of the palette is the BackColor of the form
    from lbstudio import colorpal as CP
    from lbstudio import vbprops as _V
    assert len(CP.PALETTE) == 48 and CP.PALETTE[34] == 0xFF0000 and CP.PALETTE[42] == 0x804040
    fd = w.open_designer(w.project.module("Form1"))
    app.processEvents()
    w.show_palette()
    app.processEvents()
    pal = w.palette_win
    assert w.dock_palette.isVisible() and w.dock_palette.isFloating()
    assert pal.designer is fd and pal.ctl is fd.root and pal.sample.target == "BackColor"
    assert not pal.b_define.isEnabled() and pal.grid.current == -1        # &H8000000F&: not a box of the palette
    pal.cell_clicked(34)                                                  # the red box
    root = w.project.module("Form1").sf.root
    back = _V.value_of(root, _V.prop_def("Form", "BackColor"))
    assert back == 0x000000FF, hex(back)                                  # &H000000FF&, as VB6 wrote it
    assert pal.grid.current == 34 and pal.sample.back.name() == "#ff0000" and fd.undo_stack
    pal.sample.target = "ForeColor"
    pal.cell_clicked(18)                                                  # FF8080
    fore = _V.value_of(w.project.module("Form1").sf.root, _V.prop_def("Form", "ForeColor"))
    assert fore == 0x008080FF, hex(fore)
    pal.sample.target = "BackColor"
    pal.set_default()                                                     # Default: &H8000000F& again
    back = _V.value_of(w.project.module("Form1").sf.root, _V.prop_def("Form", "BackColor"))
    assert back == 0x8000000F, hex(back)
    pal.cell_clicked(CP.COLS * 3 + 2)                                     # a colour of your own: Define Colors...
    assert pal.b_define.isEnabled()
    w.dock_palette.hide()
    # View > Toolbars: Debug, Edit, Form Editor, Standard (DEV-8/me2 pictures 13-16)
    assert [a.text() for a in w.m_toolbars.actions() if not a.isSeparator()][:4] == \
        ["&Debug", "&Edit", "&Form Editor", "&Standard"]
    assert w.tb_debug.isHidden() and w.tb_form_editor.isHidden()
    dbg = [a for a in w.tb_debug.actions()]
    assert [a for a in dbg if not a.isSeparator()] == [w.a_start, w.a_break, w.a_end, w.a_toggle_bp, w.a_step_into,
                                                        w.a_step_over, w.a_step_out, w.a_view_locals,
                                                        w.a_view_immediate, w.a_view_watch, w.a_quick_watch,
                                                        w.a_call_stack]
    assert sum(1 for a in dbg if a.isSeparator()) == 2
    fe = [a for a in w.tb_form_editor.actions() if not a.isSeparator()]
    assert fe[0] is w.a_front and fe[1] is w.a_back and fe[-1] is w.a_lock and len(w.fe_buttons) == 3
    assert [b.menu() for b in w.fe_buttons] == [w.m_align, w.m_center, w.m_same_size]
    fd.select([])                                      # the form: only Lock Controls (as the Format menu)
    w.update_format_menu()
    assert not w.a_front.isEnabled() and not w.fe_buttons[0].isEnabled() and w.a_lock.isEnabled()
    for tb in (w.tb_debug, w.tb_form_editor):
        tb.toggleViewAction().trigger()
        assert tb.isVisible()
        tb.toggleViewAction().trigger()
    # the Standard toolbar: where the selected control is and its size, the form's outer size, Ln / Col in code
    # (VB6: "0, 0"  "4800 x 3600" for a new form, "1680, 1320"  "1215 x 495" for a button, "Ln 2, Col 1")
    w.mdi.setActiveSubWindow(w.design_windows[fd.module])
    app.processEvents()
    fd.select([])
    assert w.toolbar_pos_text() == ("0, 0", "4800 x 3600"), w.toolbar_pos_text()
    assert w.tb_pos.text() == "0, 0" and w.tb_size.text() == "4800 x 3600" and not w.tb_size_icon.isHidden()
    btn = fd.place_new("CommandButton", QRect(16, 16, 80, 30), None)
    fd.set_rect(fd.items[btn], 1680, 1320, 1215, 495)              # moved / resized: the toolbar follows
    assert w.tb_pos.text() == "1680, 1320" and w.tb_size.text() == "1215 x 495", (w.tb_pos.text(), w.tb_size.text())
    cwb = w.open_code(fd.module)
    app.processEvents()
    w.update_status()
    assert w.tb_pos.text().startswith("Ln ") and ", Col " in w.tb_pos.text() and w.tb_size.text() == ""
    assert w.tb_pos_icon.isHidden() and w.tb_size_icon.isHidden()
    w.code_windows[fd.module].close()
    w.mdi.setActiveSubWindow(w.design_windows[fd.module])
    app.processEvents()
    fd.select([fd.items[btn]])
    fd.delete_selection()
    del cwb
    # View > Property Pages (DEV-8/me2 pictures 11, 12): the "None" page for the controls of the IDE
    from PyQt6.QtCore import QTimer as _QT
    _QT.singleShot(0, lambda: w._last_ppages.reject())
    w.a_view_ppages.trigger()
    dlg = w._last_ppages
    assert dlg.windowTitle() == "Property Pages" and dlg.tabs.tabText(0) == "None"
    assert dlg.message.text() == "There are no selected objects with property pages." and not dlg.b_apply.isEnabled()
    # every command of VB6's menus is there, left out on purpose, or still to come
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "data", "vb6", "ide_commands.json")
    cmds = json.load(open(path, encoding="utf-8"))["menus"]
    ours = set()
    stack = [a.menu() for a in mb.actions()]
    while stack:
        mm = stack.pop()
        for a in mm.actions():
            ours.add(a.text().partition("\t")[0].replace("&", "").strip())
            if a.menu() is not None:
                stack.append(a.menu())
    main_ids = list(range(19144, 19163)) + list(range(19176, 19196)) + list(range(19208, 19226)) + \
        list(range(19240, 19261)) + list(range(19305, 19318)) + list(range(19336, 19342)) + \
        list(range(19369, 19379)) + [19400, 19401] + list(range(19432, 19475))
    missing = []
    for i in main_ids:
        t = cmds.get(str(i))
        if t is None:
            continue
        t = t.replace("&", "").strip()
        if t in ours or t in VB6_LEFT_OUT or t in VB6_PENDING_87 or t in ("Module", "Class Module", "User Control",
                                                                          "Property Page", "User Document"):
            continue
        missing.append(t)
    assert not missing, missing


def t_theme(d):
    """Tools > Options > Theme: system (as the OS is; LBVC_THEME light in the tests), light, dark; the forms of
    the designer stay light"""
    from lbstudio.dialogs import OptionsDialog
    from PyQt6.QtGui import QPalette as _P
    w = MainWindow()
    w.show()                                    # the form of the new project fills its tab from the start
    app.processEvents()
    from PyQt6.QtWidgets import QMdiArea as _M
    if w.mdi.viewMode() == _M.ViewMode.TabbedView:
        assert w.current_sub() is not None and w.current_sub().isMaximized()
    S = w.S
    old = S["dark_mode"]
    try:
        dlg = OptionsDialog(w)
        assert [dlg.theme.itemText(i) for i in range(dlg.theme.count())] == ["system", "light", "dark"]
        win = lambda: app.palette().color(_P.ColorRole.Window).name()
        for mode, dark, colour in (("dark", True, "#2d2d30"), ("light", False, "#f0f0f0"), ("system", False, "#f0f0f0")):
            S["dark_mode"] = mode
            w.apply_theme()
            assert w.is_dark() is dark and win() == colour, (mode, win())
            assert w.mdi.background().color().name() == ("#1a1a1a" if dark else "#a0a0a0"), mode
            w.styles = w._load_styles()
        S["dark_mode"] = "dark"
        w.apply_theme()
        f = w.current_designer()
        assert f is not None and f.surface.palette().color(_P.ColorRole.Text).name() == "#000000"
        os.environ["LBVC_THEME"] = "dark"
        S["dark_mode"] = "system"
        assert w.is_dark()
        # the theme of the system, asked each time (MATE does not tell Qt): GTK_THEME first
        from lbstudio.mainwindow import system_dark
        gtk = os.environ.get("GTK_THEME")
        try:
            os.environ["GTK_THEME"] = "Yaru-blue-dark"
            assert system_dark()
            os.environ["GTK_THEME"] = "Yaru-blue"
            assert not system_dark()
        finally:
            if gtk is None:
                os.environ.pop("GTK_THEME", None)
            else:
                os.environ["GTK_THEME"] = gtk
        assert w.theme_timer.isActive() and w.theme_timer.interval() == 3000
    finally:
        os.environ["LBVC_THEME"] = "light"
        S["dark_mode"] = old
        w.apply_theme()


def t_resedit86(d):
    """Phase 8.6: the VB 6 Resource Editor (DEV-8/rs1)"""
    from lbstudio import resmodel as RM, lcid as LC, resedit as RE
    # the files of VB6, read and written again: the same bytes
    for n in ("s1-stage3.RES", "s1-stage3b.RES", "s1-stage4.RES", "s1-stage4b.RES"):
        b = _rs1(n)
        assert RM.ResFile.from_bytes(b, 0x0408).to_bytes() == b, n
    # made as VB6 made them (stages 2-4)
    r = RM.ResFile(0x0408)
    r.set_string(0x0408, 101, "Hello")
    r.set_string(0x0408, 102, "World")
    assert len(r.to_bytes()) == 116
    bm = r.add_bitmap(_rs1("input/pic1.bmp"))
    ic = r.add_icon(_rs1("input/icon1.ico"))
    cu = r.add_icon(_rs1("input/cur1.cur"), cursor=True)
    cs = r.add_custom(_rs1("input/data1.txt"))
    assert (bm.name, ic.name, cu.name, cs.name, cs.rtype) == (101, 101, 101, 101, "CUSTOM")
    assert r.to_bytes() == _rs1("s1-stage3.RES")
    cs.rtype, cs.name = RM.norm_name('"MYDATA"'), RM.norm_name('"INTRO"')
    ic.name, ic.lang = RM.norm_name("200"), 0x0409
    assert r.to_bytes() == _rs1("s1-stage3b.RES")
    r.set_string(0x0408, 120, "far")
    r.set_string(0x0409, 101, "Hi")
    assert r.to_bytes() == _rs1("s1-stage4.RES")
    ic2 = r.add_icon(_rs1("input/icon2.ico"))
    assert ic2.name == 201
    assert r.to_bytes() == _rs1("s1-stage4b.RES")
    assert r.duplicate(bm).name == 102
    assert RM.norm_name('"lower"') == "LOWER" and RM.norm_name('"intro"') == "INTRO" and RM.show_name("INTRO") == '"INTRO"'
    tr = dict(RM.tree(r))
    assert list(tr) == ['"MYDATA"', "Bitmap", "Cursor", "Icon", "String Table"], list(tr)
    assert [c for c, _ in tr["Icon"]] == ["200 [English (United States)]", "201"]
    assert [c for c, _ in tr["String Table"]] == ["String Table", "String Table [English (United States)]"]
    assert [c for c, _ in tr["Bitmap"]] == ["101", "102"]
    assert RE.renumber([102, 110], 300, True) == [402, 410] and RE.renumber([101, 103, 110], 200, False) == [200, 201, 202]
    assert LC.name(0x0408) == "Greek (Greece)" and LC.name(1112) == "1112" and LC.from_name("English (United States)") == 0x0409
    assert RE.changed_msg("Project1") == ("The resource file in Project1 has changed.  Click Yes to save the changes, "
                                          "or No to discard.")
    # the IDE: the add-in, the window, the string tables, the project
    w = MainWindow()
    w.show()
    oq, ow = QMessageBox.question, QMessageBox.warning
    asked = []
    QMessageBox.question = lambda *a, **k: QMessageBox.StandardButton.No
    QMessageBox.warning = lambda *a, **k: (asked.append(a[2] if len(a) > 2 else ""), QMessageBox.StandardButton.No)[1]
    try:
        w.res_loaded = False
        w.apply_addins()
        assert not w.a_res_editor.isVisible() and not w.a_new_res.isVisible()
        dlg = RE.AddInManagerDialog(w)
        row = [n for n, _ in RE.ADDINS].index(RE.ADDIN)
        dlg.list.setCurrentCell(row, 0)
        assert dlg.desc.toPlainText() == "Visual Basic 6 Resource Editor"
        dlg.cb_loaded.setChecked(True)
        assert dlg.list.item(row, 1).text() == "Loaded"
        dlg._ok()
        w.apply_addins()
        assert w.res_loaded and w.a_res_editor.isVisible() and w.a_new_res.isVisible()
        assert w.a_res_editor in w.tb_standard.actions()
        path = os.path.join(d, "s1.vbp")
        w.project.save(path)
        # the Project Explorer filled again (a Save, the Related Documents): the form stays selected
        from PyQt6.QtCore import Qt as _Qt
        m0 = w.project.modules[0]
        w.select_in_tree(m0)
        w.fill_tree()
        assert w.tree.currentItem() is not None and w.tree.currentItem().data(0, _Qt.ItemDataRole.UserRole) is m0
        ed = w.show_res_editor()
        assert ed.title() == "VB Resource Editor - " and ed.tree.topLevelItem(0).text(0) == "Resource File"
        assert not ed.acts["props"].isEnabled() or ed.selected() is None
        assert not ed.acts["undo"].isEnabled()
        ed.res.lang = 0x0408
        ed.edit_strings()
        st = ed.strings_win.widget()
        assert st.table.horizontalHeaderItem(1).text() == LC.name(0x0408) and st.table.item(0, 0).text() == "101"
        st.table.setCurrentCell(0, 1)
        st.table.item(0, 1).setText("Hello")
        st.enter_pressed()
        assert st.table.rowCount() == 2 and st.table.item(1, 0).text() == "102"
        st.table.item(1, 1).setText("World")
        assert ed.res.strings[0x0408] == {101: "Hello", 102: "World"} and ed.modified
        # Insert New String Table: a column at once, the Language list in its header, 1112 first (rs1 stage 4)
        assert LC.combo_items()[0] == (1112, "1112") and LC.combo_items()[len(LC.NUMERIC)][1] == LC.names()[0][1]
        st.insert_table()
        assert st.langs == [0x0408, 1112] and st.table.columnCount() == 3 and st.combo is not None
        assert not st.combo.isHidden() and st.combo.currentText() == "1112" and st.combo_lang == 1112
        st.pick_lang(0x0409)
        assert st.langs == [0x0408, 0x0409] and st.table.horizontalHeaderItem(2).text() == LC.name(0x0409)
        assert st.combo.currentData() == 0x0409 and ed.res.strings[0x0408] == {101: "Hello", 102: "World"}
        st.pick_lang(0x0408)                    # the language of the other table: nothing changes
        assert st.langs == [0x0408, 0x0409] and st.combo.currentData() == 0x0409
        st.undo()
        st.undo()
        assert st.langs == [0x0408] and st.combo.isHidden() and st.table.columnCount() == 2
        assert ed.res.strings[0x0408] == {101: "Hello", 102: "World"}
        st.table.setCurrentCell(1, 1)           # the table was filled again: back on the last row
        st.enter_pressed()                      # the empty row 103 is not written
        assert st.table.item(2, 0).text() == "103"
        w.res_sub.close()                       # the X hides the window, the changes stay
        assert w.res_sub.isHidden() and ed.modified
        w.show_res_editor()
        for kind, f in (("bitmap", "pic1.bmp"), ("icon", "icon1.ico"), ("cursor", "cur1.cur"), ("custom", "data1.txt")):
            assert ed.add_file(kind, os.path.join(RS1, "input", f)) is not None
        ed.save_as(os.path.join(d, "s1.res"))
        assert os.path.isfile(os.path.join(d, "s1.RES")) and ed.title().endswith("s1.RES")
        with open(os.path.join(d, "s1.RES"), "rb") as f:
            assert f.read() == _rs1("s1-stage3.RES")
        vbp = w.project.vbp.dumps() if hasattr(w.project.vbp, "dumps") else ""
        lines = [ln.split("=")[0] for ln in vbp.splitlines()]
        assert 'ResFile32="s1.RES"' in vbp and lines.index("ResFile32") < lines.index("Startup"), vbp
        assert lines.index("ResFile32") > max(i for i, k in enumerate(lines) if k in ("Form", "Reference"))
        texts = []
        for i in range(w.tree.topLevelItemCount()):
            root = w.tree.topLevelItem(i)
            for k in range(root.childCount()):
                texts.append((root.child(k).text(0), [root.child(k).child(j).text(0)
                                                      for j in range(root.child(k).childCount())]))
        assert ("Related Documents", ["(s1.RES)"]) in texts, texts
        # its menu, as VB6's: Properties | Add >, Save, Save As..., Remove s1.RES | Print... | Dockable, Hide
        from PyQt6.QtWidgets import QMenu as _QMenu
        mn = _QMenu()
        w.res_doc_menu(mn, w.project, "s1.RES")
        got = [a.text().replace("&", "") or "|" for a in mn.actions()]
        assert got == ["Properties", "|", "Add", "Save", "Save As...", "Remove s1.RES", "|", "Print...", "|",
                       "Dockable", "Hide"], got
        assert mn.actions()[2].menu() is not None and mn.actions()[-2].isChecked()
        sub = [(a.text().replace("&", ""), a.isEnabled()) for a in mn.actions()[2].menu().actions()]
        assert [t for t, _ in sub] == ["Form", "MDI Form", "Module", "Class Module", "User Control", "Property Page",
                                       "User Document", "WebClass", "Data Report", "DHTML Page", "Data Environment",
                                       "More ActiveX Designers...", "Add File...", "Resource File"], sub
        assert [t for t, on in sub if not on] == ["User Document", "WebClass", "DHTML Page"], sub   # (MDI Form: 8.7A)
        # Delete and one Undo; Duplicate: the largest id + 1
        item = next(it for it in ed.res.items if it.kind == "bitmap")
        ed.select(item)
        ed.delete()
        assert item not in ed.res.items and ed.acts["undo"].isEnabled()
        ed.undo()
        assert item in ed.res.items and not ed.acts["undo"].isEnabled()
        ed.select(item)
        ed.duplicate()
        assert [it.name for it in ed.res.items if it.kind == "bitmap"] == [101, 102]
        # Edit Properties: names in capitals
        cust = next(it for it in ed.res.items if it.kind == "custom")
        ed.apply_properties(cust, {"type": RM.norm_name('"lower"'), "name": RM.norm_name('"intro"'), "lang": 0x0408})
        assert (cust.rtype, cust.name) == ("LOWER", "INTRO")
        # Renumber Rows in the table
        st = ed.strings_win.widget() if ed.strings_win is not None else None
        if st is None:
            ed.edit_strings()
            st = ed.strings_win.widget()
        st.table.clearSelection()
        st.table.setRangeSelected(__import__("PyQt6.QtWidgets", fromlist=["QTableWidgetSelectionRange"])
                                  .QTableWidgetSelectionRange(0, 0, 1, 0), True)
        assert st.acts["renumber"].isEnabled()
        st.renumber_rows(base=300, rebase=True)
        assert sorted(ed.res.strings[0x0408]) == [401, 402], ed.res.strings
        w.project.save()
        # a new project: the question of the Resource Editor (Yes / No), then an empty resource file
        asked.clear()
        w.new_project("Exe")
        assert asked == [RE.changed_msg("Project1")], asked
        assert ed.project is w.project and not ed.res.items and not ed.modified and ed.title() == "VB Resource Editor - "
        # the project again: its resource file; Remove s1.RES
        assert w.open_project(path)
        assert len(ed.res.items) == 4 and ed.res.strings[0x0408] == {101: "Hello", 102: "World"}, ed.res.strings
        w.remove_res_file(w.project)
        assert w.project.vbp.get("ResFile32") is None and not ed.res.items
        # Project > Add File with a .res
        w.attach_res_file(os.path.join(d, "s1.RES"))
        assert (w.project.vbp.get("ResFile32") or "").strip('"') == "s1.RES"
        # Project > Add New Resource File, a name that is not there (stage 6): the question, an empty file of
        # 32 bytes, the project's resource file without a question
        asked.clear()
        QMessageBox.warning = lambda *a, **k: (asked.append(a[2] if len(a) > 2 else ""), QMessageBox.StandardButton.Yes)[1]
        newp = w.add_new_resource_file(os.path.join(d, "s3.res"))
        assert newp.endswith("s3.RES") and asked == [RE.res_create_msg(newp)], asked
        assert RE.res_create_msg(newp) == "s3.RES\nThis file doesn't exist.\n\nCreate the file?"
        with open(newp, "rb") as f:
            assert f.read() == RM.EMPTY and len(RM.EMPTY) == 32
        assert (w.project.vbp.get("ResFile32") or "").strip('"') == "s3.RES" and ed.res.path == newp
        ed.modified = False
    finally:
        QMessageBox.question, QMessageBox.warning = oq, ow
    done(w)


def t_help87(d):
    """Phase 8.7: Help > Contents / Index / Search as the MSDN Library of VB6 (DEV-8/me3), on a small library made
    here (the .CHM of MSDN are not part of LinBASIC Studio): the Contents of VBCON98 + VBREF98 under Visual Basic
    Documentation, the pages of other .CHMs that the Reference names, the full-text Search (Found, Rank, AND /
    OR / NOT, titles only, previous results), Locate, Previous / Next"""
    import struct
    from lbstudio import msdn
    from lbstudio.helpwin import HelpWindow
    folder = os.path.join(d, "msdn")
    cache = os.path.join(d, "cache")
    os.makedirs(folder)
    old_cache = msdn.CACHE
    msdn.CACHE = cache

    def system(title, home):
        rec = b""
        for code, val in ((2, home), (3, title)):
            b = val.encode() + b"\0"
            rec += struct.pack("<HH", code, len(b)) + b
        return struct.pack("<I", 3) + rec

    def sitemap(entries):
        out = ['<HTML><BODY><OBJECT type="text/site properties"></OBJECT><UL>']
        for depth, name, local in entries:
            out.append(depth)
            if name:
                out.append(f'<LI> <OBJECT type="text/sitemap"><param name="Name" value="{name}">' +
                           (f'<param name="Local" value="{local}">' if local else "") + "</OBJECT>")
        out.append("</UL></BODY></HTML>")
        return "\n".join(out)

    def chm(name, title, home, toc, pages, ivb=None):
        open(os.path.join(folder, name.upper() + ".CHM"), "wb").close()
        pd = os.path.join(cache, name)
        idx = os.path.join(cache, name + ".index")
        os.makedirs(os.path.join(pd, "html"))
        os.makedirs(idx)
        for x in (pd, idx):
            open(os.path.join(x, ".done"), "w").close()
            with open(os.path.join(x, "#SYSTEM"), "wb") as f:
                f.write(system(title, home))
        with open(os.path.join(pd, name + ".hhc"), "w", encoding="cp1252") as f:
            f.write(toc)
        if ivb:                                 # the help context numbers of F1 (#IVB -> #STRINGS)
            strings, table = b"\0", b""
            for cid, local in ivb.items():
                table += struct.pack("<II", cid, len(strings))
                strings += local.encode() + b"\0"
            with open(os.path.join(idx, "#IVB"), "wb") as f:
                f.write(struct.pack("<I", len(table)) + table)
            with open(os.path.join(idx, "#STRINGS"), "wb") as f:
                f.write(strings)
        for local, (ptitle, body) in pages.items():
            with open(os.path.join(pd, local), "w", encoding="cp1252") as f:
                f.write(f"<html><head><title>{ptitle}</title></head><body>{body}</body></html>")
    try:
        chm("vbcon98", "Visual Basic Concepts", "html/vbstartpage.htm",
            sitemap([("", "Visual Basic Start Page", "html/vbstartpage.htm"),
                     ("", "Using Visual Basic", None), ("<UL>", "Programmer's Guide", "html/guide.htm"),
                     ("</UL>", "", None)]),
            {"html/vbstartpage.htm": ("Visual Basic Start Page", "Welcome. MsgBox shows a message."),
             "html/guide.htm": ("Programmer's Guide", "Forms and controls. MsgBox, MsgBox and InputBox.")})
        chm("vbref98", "Visual Basic Reference", "html/ref.htm",
            sitemap([("", "Reference", "html/ref.htm"), ("<UL>", "Language Reference", None),
                     ("<UL>", "MsgBox Function", "vb98.chm::/html/vafctMsgBox.htm"),
                     ("", "InputBox Function", "vb98.chm::/html/vafctInputBox.htm"), ("</UL>", "", None),
                     ("</UL>", "", None)]),
            {"html/ref.htm": ("Reference", "The reference of the language.")})
        chm("vb98", "Visual Basic Reference", "html/vafctMsgBox.htm", sitemap([("", "MsgBox Function",
                                                                                "html/vafctMsgBox.htm")]),
            {"html/vafctMsgBox.htm": ("MsgBox Function", "MsgBox MsgBox MsgBox: displays a message. msgboxes"),
             "html/vafctInputBox.htm": ("InputBox Function", "InputBox displays a prompt <script>MsgBox</script>")},
            ivb={1008978: "html/vafctMsgBox.htm"})
        chm("xtra", "Extra Book", "html/x.htm", sitemap([("", "Extra Control", "html/x.htm")]),
            {"html/x.htm": ("Extra Control", '<meta http-equiv="Content-Type" content="text/html; '
                                             'charset=iso8859-1">We\u2019ve nothing here.')})
        for n, kids in (("defa", ["beta", "alpha"]), ("defb", ["gamma", "alpha"])):   # two books of one name
            chm(n, "Visual Basic Reference", "html/a.htm",
                sitemap([("", "Definitions", None), ("<UL>", kids[0], "html/a.htm")] +
                        [("", k, "html/a.htm") for k in kids[1:]] + [("</UL>", "", None)]),
                {"html/a.htm": ("A definition", "One word.")})
        lib = msdn.Library(folder)
        # Contents: the root, Visual Basic Documentation (VBCON98 + VBREF98), the .CHMs nobody names
        root = lib.contents()[0]
        assert root.name == "MSDN Library Visual Studio 6.0" and lib.resolve(root)[1] == "html/vbstartpage.htm"
        names = [n.name for n in root.children]
        assert names == ["Visual Basic Documentation", "Definitions", "Extra Control"], names
        assert [n.name for n in root.children[1].children] == ["alpha", "beta", "gamma"]       # merged, sorted
        vbdoc = root.children[0]
        assert [n.name for n in vbdoc.children] == ["Visual Basic Start Page", "Using Visual Basic", "Reference"]
        assert [n.name for n in vbdoc.children[1].children] == ["Programmer's Guide"]
        lang = vbdoc.children[2].children[0]
        assert [n.name for n in lang.children] == ["MsgBox Function", "InputBox Function"]
        f, local = lib.resolve(lang.children[0])
        assert f.name == "vb98" and local == "html/vafctMsgBox.htm" and f.title == "Visual Basic Reference"
        # Search: AND, rank by count, titles only, NOT, OR, similar words, previous results
        found = lib.search("MsgBox")
        assert [t for t, _f, _l, _r in found] == ["MsgBox Function", "Programmer's Guide", "Visual Basic Start Page"]
        assert [r for *_x, r in found] == [1, 2, 3] and found[0][1].name == "vb98"
        assert [t for t, *_x in lib.search("MsgBox", similar=False)] == \
            ["MsgBox Function", "Programmer's Guide", "Visual Basic Start Page"]
        assert [t for t, *_x in lib.search("msgbox", titles_only=True)] == ["MsgBox Function"]
        assert [t for t, *_x in lib.search("MsgBox NOT forms")] == ["MsgBox Function", "Visual Basic Start Page"]
        assert {t for t, *_x in lib.search("InputBox OR welcome")} == \
            {"InputBox Function", "Programmer's Guide", "Visual Basic Start Page"}
        assert [t for t, *_x in lib.search("prompt")] == ["InputBox Function"]      # not the words of a <script>
        assert [t for t, *_x in lib.search("message", within=lib.search("welcome"))] == ["Visual Basic Start Page"]
        assert os.path.exists(lib.fts_path())
        lib2 = msdn.Library(folder)                                                   # the index from the cache
        assert [t for t, *_x in lib2.search("MsgBox")][0] == "MsgBox Function"
        # the window: the three tabs, Contents, Locate, Previous / Next, List Topics
        w = MainWindow()
        # Help > Set Help Folder...: a folder with .CHM files only (the same setting as Tools > Options)
        helpm = next(a.menu() for a in w.menuBar().actions() if a.text() == "&Help")
        assert "Set Help &Folder..." in [a.text() for a in helpm.actions()]
        os.makedirs(os.path.join(d, "empty"))
        before = w.S["msdn_path"]
        assert not w.set_help_folder(os.path.join(d, "empty")) and w.S["msdn_path"] == before
        get_dir = QFileDialog.getExistingDirectory
        QFileDialog.getExistingDirectory = lambda *a, **k: folder
        try:
            assert w.set_help_folder() and w.S["msdn_path"] == folder
        finally:
            QFileDialog.getExistingDirectory = get_dir
        vbf = lib.file("vb98.chm")             # keywords of the Index (in a .CHM: $WWKeywordLinks)
        vbf.load()
        for kw in ("alerts", "MsgBox function"):
            vbf.keywords[kw.lower()] = (kw, [("MsgBox Function", "html/vafctMsgBox.htm")])
        hw = HelpWindow(w, lib)
        assert [hw.tabs.tabText(i) for i in range(3)] == ["&Contents", "I&ndex", "&Search"]
        tools = [a.text() for a in hw.findChildren(QToolBar)[0].actions()]
        assert tools == ["Hide", "Locate", "Previous", "Next", "Back", "Forward", "Stop", "Refresh", "Home",
                         "Print"], tools
        w._helpwin = hw
        w.help_window = lambda: hw
        w.help_contents()
        app.processEvents()
        assert hw.tabs.currentIndex() == 0 and hw.tree.topLevelItem(0).text(0) == "MSDN Library Visual Studio 6.0"
        assert hw.current[1] == "html/vbstartpage.htm"
        top = hw.tree.topLevelItem(0)
        assert top.isExpanded() and top.child(0).text(0) == "Visual Basic Documentation"
        hw.show_page(f, local)                                    # the MsgBox page, then Locate
        hw.locate()
        assert hw.tree.currentItem().text(0) == "MsgBox Function"
        assert hw.tree.currentItem().parent().text(0) == "Language Reference"
        hw.step_toc(1)
        assert hw.current[1] == "html/vafctInputBox.htm"
        hw.step_toc(-1)
        assert hw.current[1] == "html/vafctMsgBox.htm"
        w.help_contents(search=True)
        assert hw.tabs.currentIndex() == 2 and hw.similar.isChecked() and not hw.titles_only.isChecked()
        hw.words.setEditText("MsgBox")
        hw.list_topics()
        assert hw.found_label.text() == "Found: 3" and hw.found.topLevelItemCount() == 3
        first = hw.found.topLevelItem(0)
        assert [first.text(i) for i in range(3)] == ["MsgBox Function", "Visual Basic Reference", "1"]
        hw.found.setCurrentItem(hw.found.topLevelItem(1))
        hw._display_found()
        assert hw.current[1] == "html/guide.htm"
        w.help_contents(index=True)
        assert hw.tabs.currentIndex() == 1
        # F1 in the code window: MsgBox -> its help context number (1008978 of VBA) -> the page of the .CHM
        cw = w.open_code(w.project.modules[0])
        cw.editor.setText('Private Sub Form_Load()\r\n    MsgBox "x"\r\nEnd Sub\r\n')
        cw.editor.SendScintilla(S.SCI_GOTOPOS, cw.editor.text().index("MsgBox") + 2)
        hw.show_page(*lib.resolve(vbdoc.children[0]))
        from lbstudio import mainwindow as _mw
        focus = _mw.QApplication.focusWidget
        _mw.QApplication.focusWidget = staticmethod(lambda: cw.editor)
        try:
            w.context_help()
        finally:
            _mw.QApplication.focusWidget = focus
        assert hw.current[0].name == "vb98" and hw.current[1] == "html/vafctMsgBox.htm", hw.current
        # the Contents and the Index follow the page shown, the tab in front stays (offline issue O1: the user's
        # decision 2026-11-27; VB6's MSDN only with Locate): its place in the Contents, its keyword in the Index
        assert hw.tabs.currentIndex() == 1
        assert hw.tree.currentItem().text(0) == "MsgBox Function", hw.tree.currentItem().text(0)
        assert hw.tree.currentItem().parent().text(0) == "Language Reference"
        assert hw.find.text() == "MsgBox function" and hw.index.currentItem().text() == "MsgBox function", hw.find.text()
        hw.show_page(*lib.resolve(vbdoc.children[1].children[0]))   # a page of no keyword: the Contents follow
        assert hw.tree.currentItem().text(0) == "Programmer's Guide" and hw.find.text() == "MsgBox function"
        hw.go_back()
        assert hw.tree.currentItem().text(0) == "MsgBox Function"
        hw.show_page(lib.file("xtra.chm"), "html/x.htm")        # (in the Contents under its own book)
        assert hw.tree.currentItem().text(0) == "Extra Control"
        assert w.help_context_number(1008978, "VBA") and not w.help_context_number(4242, "VBA")
        hw.show_page(lib.file("xtra.chm"), "html/x.htm")         # charset=iso8859-1 is read as cp1252 (’)
        assert "We\u2019ve nothing here." in hw.view.toPlainText(), hw.view.toPlainText()
        # a dark theme of the IDE: the page stays black on white (the <pre> code of MSDN has no colour of its own)
        from PyQt6.QtGui import QPalette as _P
        mode = w.S["dark_mode"]
        w.S["dark_mode"] = "dark"
        w.apply_theme()
        app.processEvents()
        pal = hw.view.palette()
        assert pal.color(_P.ColorRole.Text).name() == "#000000" and pal.color(_P.ColorRole.Base).name() == "#ffffff"
        w.S["dark_mode"] = mode
        w.apply_theme()
        hw.toggle_side()
        assert hw.tabs.isHidden() and hw.a_hide.text() == "Show"
        hw.close()
        done(w)
    finally:
        msdn.CACHE = old_cache


def t_dock87(d):
    """Phase 8.7C: Dockable (DEV-8/me4): Tools > Options in VB6's tabs with Docking (the nine windows, the Object
    Browser not dockable at first), a window without Dockable floats and no side takes it, Immediate / Locals /
    Watches leave the tabs of the bottom dock and come back, the Object Browser docks when it is dockable, the
    right button of the tool windows (Dockable, Hide; the Immediate window's own commands first)"""
    from PyQt6.QtWidgets import QDockWidget
    from lbstudio.dialogs import OptionsDialog
    w = MainWindow()
    w.show()
    app.processEvents()
    dlg = OptionsDialog(w)
    assert [dlg.tabs.tabText(i) for i in range(dlg.tabs.count())] == ["Editor", "General", "Docking", "Environment"]
    assert [(k, cb.text()) for k, cb in dlg.dock_boxes.items()] == [
        ("immediate", "Immediate Window"), ("locals", "Locals Window"), ("watch", "Watch Window"),
        ("project", "Project Explorer"), ("props", "Properties Window"), ("objbrowser", "Object Browser"),
        ("layout", "Form Layout"), ("toolbox", "Toolbox"), ("palette", "Color Palette")]
    assert [cb.isChecked() for cb in dlg.dock_boxes.values()] == [True] * 5 + [False] + [True] * 3
    dlg.dock_boxes["props"].setChecked(False)
    dlg.dock_boxes["immediate"].setChecked(False)
    dlg._ok()
    w.apply_dockable()
    app.processEvents()
    NoArea = Qt.DockWidgetArea.NoDockWidgetArea
    assert w.dock_props.allowedAreas() == NoArea and w.dock_props.isFloating()
    assert "immediate" in w.free_docks and w.bottom_tabs.indexOf(w.immediate) == -1
    free = w.free_docks["immediate"]
    assert free.widget() is w.immediate and free.isFloating() and free.allowedAreas() == NoArea
    free.hide()
    w._show_dock(w.dock_immediate, w.immediate)                  # View > Immediate Window: its own window
    assert free.isVisible()
    w.set_dockable("immediate", True)                            # back: the second tab, after Output
    assert not w.free_docks and w.bottom_tabs.indexOf(w.immediate) == 1
    assert [w.bottom_tabs.tabText(i) for i in range(4)] == ["Output", "Immediate", "Locals", "Watches"]
    w.set_dockable("watch", False)
    assert w.bottom_tabs.indexOf(w.watch_win) == -1 and w.free_docks["watch"].windowTitle() == "Watches"
    w.set_dockable("watch", True)
    assert w.bottom_tabs.indexOf(w.watch_win) == 3
    w.set_dockable("props", True)
    assert w.dock_props.allowedAreas() == Qt.DockWidgetArea.AllDockWidgetAreas
    # the Object Browser: an MDI window, or a dock when it is dockable
    ob = w.object_browser()
    assert not isinstance(w._objbrowser, QDockWidget) and ob is w._objbrowser.widget()
    w.set_dockable("objbrowser", True)
    assert isinstance(w._objbrowser, QDockWidget) and w._objbrowser.isVisible()
    w.set_dockable("objbrowser", False)
    assert not isinstance(w._objbrowser, QDockWidget)
    w._close_objbrowser()
    # the right button: Dockable / Hide; the Immediate window: Cut, Copy, Paste | Object Browser, Definition |
    # Start, End first (DEV-8/me4 pictures 2, 3)
    for wd in (w.props.grid, w.immediate, w.locals_win, w.watch_win, w.toolbox, w.palette_win):
        assert wd.contextMenuPolicy() == Qt.ContextMenuPolicy.CustomContextMenu, wd
    items = w._immediate_menu()
    assert [e[0] if e else None for e in items] == ["Cu&t", "&Copy", "&Paste", None, "&Object Browser",
                                                     "&Definition", None, "&Start", "&End"]
    assert items[7][2] and not items[8][2]                      # design time: Start, not End
    from PyQt6.QtCore import QTimer as _QT, QPoint as _QP
    seen = {}

    def grab():
        m = w._last_tool_menu
        seen["items"] = [a.text() for a in m.actions() if not a.isSeparator()]
        seen["dockable"] = [a.isChecked() for a in m.actions() if a.text() == "Doc&kable"]
        m.close()
    _QT.singleShot(0, grab)
    w.props.grid.customContextMenuRequested.emit(_QP(5, 5))
    assert seen == {"items": ["&Description", "Doc&kable", "&Hide"], "dockable": [True]}, seen     # (me8-03)
    w.hide_tool("props", w.props.grid)
    assert w.dock_props.isHidden()
    w.dock_props.show()                         # the state of the window is kept for the next tests
    w.S["dockable"] = {}
    w.S["layout_dockable"] = True
    done(w)



def t_pe87(d):
    """the Project Explorer as VB6's (phase 8.7D, VB6 oracle DEV-8/me5): the names of what is not saved yet, the
    buttons, the menus of a form, a module, a folder and the project, Properties of the project, Toggle Folders,
    a project opened with its folders closed"""
    from PyQt6.QtWidgets import QMenu as _QMenu
    w = MainWindow()
    w.show()
    app.processEvents()
    w.res_loaded = False                        # (Add > Resource File: only with the Resource Editor loaded)
    w.new_project("Exe")
    w.add_module("Module")
    w.add_module("Class")
    p = w.project

    def kids(it):
        return [it.child(i) for i in range(it.childCount())]

    def label(it):
        return it.text(0).replace(" *", "")

    def item(text):
        stack = [w.tree.topLevelItem(i) for i in range(w.tree.topLevelItemCount())]
        while stack:
            x = stack.pop()
            if label(x) == text:
                return x
            stack += kids(x)
        raise AssertionError(text)

    def menu(it):
        w.tree.setCurrentItem(it)
        mn = _QMenu()
        w.pe_menu(mn, it)
        return mn, [a.text().replace("&", "") or "|" for a in mn.actions()]

    # me5-01: unsaved, the name in the brackets; the folders; "Project - Project1"
    root = w.tree.topLevelItem(0)
    assert label(root) == "Project1 (Project1)" and root.font(0).bold() and w.dock_project.windowTitle() == "Project - Project1"
    tree = [(label(f), [label(c) for c in kids(f)]) for f in kids(root)]
    assert tree == [("Forms", ["Form1 (Form1)"]), ("Modules", ["Module1 (Module1)"]),
                    ("Class Modules", ["Class1 (Class1)"])], tree
    assert [a.toolTip() for a in (w.a_pe_code, w.a_pe_object, w.a_pe_folders)] == ["View Code", "View Object",
                                                                                     "Toggle Folders"]
    # the buttons: a form both, a class View Code only, the project / a folder none (me5-02..07, 11)
    for text, code_on, obj_on in (("Form1 (Form1)", True, True), ("Class1 (Class1)", True, False),
                                  ("Module1 (Module1)", True, False), ("Project1 (Project1)", False, False),
                                  ("Forms", False, False)):
        w.tree.setCurrentItem(item(text))
        assert (w.a_pe_code.isEnabled(), w.a_pe_object.isEnabled()) == (code_on, obj_on), text
    # the menus (me5-05..09)
    mn, got = menu(item("Form1 (Form1)"))
    assert got == ["View Object", "View Code", "|", "Properties", "|", "Add", "Save Form1", "Save Form1 As...",
                   "Remove Form1", "|", "Print...", "|", "Open Containing Folder", "Copy Full Path", "|", "Dockable",
                   "Hide"], got                 # (Open Containing Folder, Copy Full Path: LinBASIC Studio's, MR)
    raw = [a.text() for a in mn.actions()]
    assert raw[:4] == ["View O&bject", "View C&ode", "", "Prope&rties"] and raw[6:9] == \
        ["&Save Form1", "Save Form1 &As...", "&Remove Form1"], raw
    assert all(not a.icon().isNull() for a in mn.actions() if a.text().replace("&", "") in
               ("View Object", "View Code", "Properties", "Print..."))
    _, got = menu(item("Class1 (Class1)"))
    assert got == ["View Code", "|", "Properties", "|", "Add", "Save Class1", "Save Class1 As...", "Remove Class1",
                   "|", "Print...", "|", "Open Containing Folder", "Copy Full Path", "|", "Dockable", "Hide"], got
    mn, got = menu(item("Forms"))
    assert got == ["View Code", "View Object", "|", "Project1 Properties...", "|", "Add", "Save", "Save As...",
                   "Print...", "|", "Dockable", "Hide"], got
    assert [a.text().replace("&", "") for a in mn.actions() if not a.isEnabled()] == ["View Code", "View Object",
                                                                                       "Save", "Save As..."]
    assert mn.actions()[3].text() == "Project1 Prop&erties..."
    mn, got = menu(item("Project1 (Project1)"))
    # (Publish: the Visual Component Manager, loaded on startup as in VB6 - VB-TESTS/DEV-60 p60_o2u, Phase 60)
    assert got == ["Set as Start Up", "Project1 Properties...", "|", "Save Project", "Remove Project", "Publish", "|",
                   "Add", "|", "Print...", "|", "Open Containing Folder", "Copy Full Path", "|", "Dockable", "Hide"], got
    assert mn.actions()[0].isEnabled() and mn.actions()[0].text() == "Set as Start &Up"
    assert mn.actions()[3].text() == "Sa&ve Project" and mn.actions()[-2].isChecked()
    add = next(a for a in mn.actions() if a.text() == "&Add").menu()
    sub = [(a.text().replace("&", ""), a.isEnabled()) for a in add.actions()]
    assert [t for t, _ in sub] == ["Form", "MDI Form", "Module", "Class Module", "User Control", "Property Page",
                                   "User Document", "WebClass", "Data Report", "DHTML Page", "Data Environment",
                                   "More ActiveX Designers...", "Add File..."], sub          # (me5-10)
    assert [t for t, on in sub if not on] == ["User Document", "WebClass", "DHTML Page"]   # (31: UserConnection)
    assert all(not a.icon().isNull() for a in add.actions()[:7])
    # Properties of the project: "Project1 Project", (Name) only; a new name goes to the .vbp (me5-11)
    w.tree.setCurrentItem(item("Project1 (Project1)"))
    assert w.props.project is p and w.props.obj.currentText() == "Project1 Project"
    assert [r.name for r in w.props.rows] == ["(Name)"] and w.dock_props.windowTitle() == "Properties - Project1"
    assert w.rename_project(p, "1x") == "Invalid property value" and p.name == "Project1"
    w.props.commit(w.props.rows[0], "MyProj")
    assert p.name == "MyProj" and 'Name="MyProj"' in p.vbp.dumps().splitlines() and label(w.tree.topLevelItem(0)) == "MyProj (MyProj)"
    assert w.dock_project.windowTitle() == "Project - MyProj" and w.props.obj.currentText() == "MyProj Project"
    # a folder: nothing; a form with no window open: nothing; a module: (Name) (me5-01, 08, 14)
    w.tree.setCurrentItem(item("Forms"))
    assert w.props.project is None and w.props.module is None and w.dock_props.windowTitle() == "Properties"
    w.close_all_code()
    for _ in range(3):
        app.processEvents()
    w.tree.setCurrentItem(item("Forms"))        # (closing the windows may have selected Form1 already)
    w.tree.setCurrentItem(item("Form1 (Form1)"))
    assert w.props.module is None and w.props.rows == [], (w.props.module, w.code_windows, w.design_windows)
    w.tree.setCurrentItem(item("Module1 (Module1)"))
    assert w.props.module is p.module("Module1") and [r.name for r in w.props.rows] == ["(Name)"]
    assert w.dock_props.windowTitle() == "Properties - Module1"
    # Toggle Folders: the modules by name under the project; again: the folders, closed (me5-12, 13)
    w.toggle_folders()
    root = w.tree.topLevelItem(0)
    assert not w.a_pe_folders.isChecked() and [label(c) for c in kids(root)] == \
        ["Class1 (Class1)", "Form1 (Form1)", "Module1 (Module1)"], [label(c) for c in kids(root)]
    w.toggle_folders()
    root = w.tree.topLevelItem(0)
    assert w.a_pe_folders.isChecked() and [label(c) for c in kids(root)] == ["Forms", "Modules", "Class Modules"]
    assert root.isExpanded() and not any(c.isExpanded() for c in kids(root))
    # a folder the user opens stays open when the tree is filled again
    item("Modules").setExpanded(True)
    w.fill_tree()
    assert item("Modules").isExpanded() and not item("Forms").isExpanded()
    # saved: the files in the brackets; opened again: the folders closed, the project selected, Properties
    # "MyProj Project" (rs1 stage 8)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Class1.cls"),
          os.path.join(d, "MyProj.vbp"))
    assert w.save_project_as()
    assert label(item("Form1 (Form1.frm)")) == "Form1 (Form1.frm)" and label(w.tree.topLevelItem(0)) == \
        "MyProj (MyProj.vbp)"
    done(w)
    w.new_project("Exe")
    done(w)
    assert w.open_project(os.path.join(d, "MyProj.vbp"))
    for _ in range(5):
        app.processEvents()
    root = w.tree.topLevelItem(0)
    assert w.tree.currentItem() is root and root.isExpanded() and not any(c.isExpanded() for c in kids(root))
    assert w.props.project is w.project and w.props.obj.currentText() == "MyProj Project"
    assert w.current_designer() is not None and w.current_designer().module.name == "Form1"   # (Startup)
    # a group: the same menu for both projects, Set as Start Up on also for the start-up one (me5-17, 18)
    w.add_project("Exe")
    _, got1 = menu(item("MyProj (MyProj.vbp)"))
    _, got2 = menu(item("Project1 (Project1)"))
    want = ["Set as Start Up", "{} Properties...", "|", "Save Project", "Remove Project", "Publish", "|", "Add", "|",
            "Print...", "|", "Open Containing Folder", "Copy Full Path", "|", "Dockable", "Hide"]     # (Publish: VCM)
    assert got1 == [x.format("MyProj") for x in want] and got2 == [x.format("Project1") for x in want], (got1, got2)
    assert w.dock_project.windowTitle().startswith("Project Group - ")
    done(w)



def t_tb87(d):
    """the Toolbox as VB6's (phase 8.7E, VB6 oracles DEV-8/me6, me7): the tab General and the user's tabs, their
    menus, a new tab right after the open one, any name (also one there is, "General" or none), a tool dragged
    onto a tab, Delete Tab gives the tools back, the tabs stay (settings), Components puts the new controls into
    the open tab"""
    from PyQt6.QtCore import QTimer as _QT, QPoint as _QP
    from lbstudio.designer import Toolbox
    w = MainWindow()
    w.show()
    app.processEvents()
    tb = w.toolbox
    for t in list(tb.tabs):                     # (a clean start)
        tb.delete_tab(t)
    seen = {}

    def grab():
        m = w._last_tool_menu
        seen["items"] = [a.text() for a in m.actions()]
        m.close()
    # the menu of a tool and of the empty space: Components..., Add Tab... | Dockable, Hide (me6-01, 02)
    _QT.singleShot(0, grab)
    tb.customContextMenuRequested.emit(_QP(5, 5))
    assert seen["items"] == ["C&omponents...", "&Add Tab...", "", "Doc&kable", "&Hide"], seen
    # the menu of General: only Add Tab... (me6-03, 08)
    m = tb.tab_menu(None)
    assert [a.text() for a in m.actions()] == ["&Add Tab...", "&Delete Tab", "&Rename Tab...", "", "Move &Up",
                                               "Move Do&wn"], [a.text() for a in m.actions()]

    def on(t):
        return [a.isEnabled() for a in tb.tab_menu(t).actions() if a.text()]
    assert on(None) == [True, False, False, False, False]

    def names(lay):
        return [lay.itemAt(i).widget().text() for i in range(lay.count())]
    general = [c for c, _ in tb.entries]
    # Add Tab: the tab goes right after the open one, which stays open (me6-05, 06, 09)
    my = tb.add_tab("MyTab")
    assert tb.names() == ["MyTab"] and tb.cur is None and tb.cur_tab == "General"
    assert names(tb.top) == ["General"] and names(tb.bottom) == ["MyTab"]
    tb.set_tab(my)
    assert names(tb.top) == ["General", "MyTab"] and names(tb.bottom) == [] and tb.tab_tools(my) == [None]
    assert w.dock_toolbox.windowTitle() == "MyTab"
    t2 = tb.add_tab("Tab2")
    assert tb.cur is my and tb.names() == ["MyTab", "Tab2"] and names(tb.bottom) == ["Tab2"]
    assert on(my) == [True, True, True, False, True] and on(t2) == [True, True, True, True, False]
    tb.move_tab(t2, -1)
    assert tb.names() == ["Tab2", "MyTab"]
    tb.move_tab(t2, 1)
    assert tb.names() == ["MyTab", "Tab2"]
    tb.rename_tab(t2, "Tools2")                 # (me6-12)
    assert tb.names() == ["MyTab", "Tools2"] and names(tb.bottom) == ["Tools2"]
    tb.delete_tab(t2)                           # empty: no question (me6-13)
    assert tb.names() == ["MyTab"] and tb.cur is None
    # any name: "General" again, none; after the open tab (me7-04, 05, 06)
    g2 = tb.add_tab("General")
    assert tb.names() == ["General", "MyTab"] and tb.tab("General") is None and names(tb.bottom) == ["General", "MyTab"]
    tb.set_tab(my)
    blank = tb.add_tab("")
    assert tb.names() == ["General", "MyTab", ""] and names(tb.bottom) == [""]
    tb.set_tab(None)
    zed = tb.add_tab("Zed")
    assert tb.names() == ["Zed", "General", "MyTab", ""]
    my2 = tb.add_tab("MyTab")                   # a name there is
    assert tb.names() == ["MyTab", "Zed", "General", "MyTab", ""] and my2 is not my
    for t in (g2, blank, zed, my2):
        tb.delete_tab(t)
    assert tb.names() == ["MyTab"]
    # a tool dragged onto MyTab moves there and MyTab opens (me6-14)
    tb.move_tool("Timer", my)
    assert tb.cur is my and tb.tab_tools(my) == [None, "Timer"] and "Timer" not in tb.tab_tools(None)
    assert not tb.buttons["Timer"].isHidden() and tb.buttons["CommandButton"].isHidden()
    # the tabs stay after the IDE is closed: LinBASIC Studio's settings, not the project's (me6-17, 18)
    assert w.S["toolbox_tabs"] == [{"name": "MyTab", "tools": ["Timer"]}], w.S["toolbox_tabs"]
    tb2 = Toolbox(w)
    assert tb2.names() == ["MyTab"] and tb2.tab_of["Timer"] is tb2.tabs[0] and tb2.cur is None
    tb2.deleteLater()
    tb.fill()                                   # (the second Toolbox named the dock)
    # Delete Tab with tools: no question, General opens, the Timer is back in its place (me6-16)
    tb.delete_tab(my)
    assert tb.tab_tools(None) == general and tb.cur is None and w.S["toolbox_tabs"] == []
    # Project > Components: the new controls go into the open tab (me6-19)
    saved = tb.add_tab("Saved")
    tb.set_tab(saved)
    keys = list(tb.components)
    tb.adding = True
    tb.set_components(keys + ["MSComDlg"])
    tb.adding = False
    assert tb.tab_tools(saved) == [None, "MSComDlg.CommonDialog"], tb.tab_tools(saved)
    assert "MSComDlg.CommonDialog" not in tb.tab_tools(None)
    tb.delete_tab(saved)
    tb.set_components(keys)
    assert w.S["toolbox_tabs"] == [] and tb.tab_tools(None) == general
    done(w)


def t_zoom87(d):
    """View > Zoom (user, 2026-11-18; a touchpad has no Ctrl+Mouse Wheel): Zoom In / Zoom Out / Zoom Reset with
    their keys; every code window and both panes of a split one take the same zoom, Ctrl+Mouse Wheel in one pane
    too; the zoom is kept in the settings (code_zoom) and a new code window opens with it"""
    settings.S["code_zoom"] = 0
    w = MainWindow()
    w.show()
    app.processEvents()
    view = {t: a for t, _, a in _menu_items(next(a.menu() for a in w.menuBar().actions() if a.text() == "&View"))}
    items = [(t, k) for t, k, _ in _menu_items(view["&Zoom"].menu())]
    assert items == [("Zoom &In", "Ctrl+="), ("Zoom &Out", "Ctrl+-"), ("Zoom &Reset", "Ctrl+0")], items
    w.view_code()
    cw = w.current_cw()

    def zoom(e):
        return e.SendScintilla(2374)            # SCI_GETZOOM
    w.a_zoom_in.trigger()
    w.a_zoom_in.trigger()
    assert zoom(cw.editor) == 2 and settings.S["code_zoom"] == 2
    w.a_zoom_out.trigger()
    assert zoom(cw.editor) == 1 and settings.S["code_zoom"] == 1
    cw.set_split(True)
    assert [zoom(e) for e in cw.panes()] == [1, 1]
    cw.panes()[1].SendScintilla(2373, 4)        # SCI_SETZOOM, as Ctrl+Mouse Wheel does: the other pane follows
    assert [zoom(e) for e in cw.panes()] == [4, 4] and settings.S["code_zoom"] == 4
    cw.set_split(False)
    w.add_module("Module")                      # a new code window: the same zoom
    cw2 = w.current_cw()
    assert cw2 is not cw and zoom(cw2.editor) == 4
    w.a_zoom_reset.trigger()
    assert zoom(cw.editor) == 0 and zoom(cw2.editor) == 0 and settings.S["code_zoom"] == 0
    for _ in range(40):
        w.a_zoom_out.trigger()
    assert zoom(cw2.editor) == -10 and settings.S["code_zoom"] == -10       # the smallest zoom of Scintilla
    w.a_zoom_reset.trigger()
    done(w)


def t_ctxmenu87(d):
    """the menus of the right button (phase 8.7F, VB6 oracle DEV-8/me8): the form and its controls, a user control,
    Paste of controls / of a picture, Properties > Description, Watches, Locals, the Object Browser, Window > More
    Windows..."""
    from PyQt6.QtCore import QTimer as _QT
    from PyQt6.QtGui import QImage, QColor as _QC
    w = MainWindow()
    w.show()
    app.processEvents()
    p = w.project
    f = w.open_designer(p.module("Form1"))

    def texts(items):
        return [e[1] if e else None for e in items]

    def on(items):
        return {e[1]: bool(e[3]) for e in items if e}
    cb = QApplication.clipboard()
    cb.setText("abc")                           # only text: Paste grey (me8-05)
    f.select([])
    it = w.designer_menu_items(f, None)
    assert texts(it) == ["View C&ode", "&Menu Editor...", None, "&Lock Controls", "&Paste", None, "Prope&rties", None,
                         "Update &UserControls"], texts(it)
    assert on(it) == {"View C&ode": True, "&Menu Editor...": True, "&Lock Controls": True, "&Paste": False,
                      "Prope&rties": True, "Update &UserControls": False}, on(it)
    assert [e[0] for e in it if e][:4] == ["view_code", "menu_editor", "lock", "paste"]
    c1 = f.place_new("CommandButton", QRect(8, 8, 0, 0), None)
    i1 = f.items[c1]
    f.select([i1])
    app.processEvents()                          # the title of Properties: the selected control (me8-02)
    assert w.dock_props.windowTitle() == "Properties - Command1", w.dock_props.windowTitle()
    it = w.designer_menu_items(f, i1)            # one control: Bring / Send grey (me8-02)
    assert texts(it) == ["Cu&t", "&Copy", "&Paste", "&Delete", None, "&Bring to Front", "&Send to Back", None,
                         "View C&ode", "Align to &Grid", None, "Prope&rties"], texts(it)
    o = on(it)
    assert not o["&Paste"] and not o["&Bring to Front"] and not o["&Send to Back"] and o["&Delete"], o
    c2 = f.place_new("TextBox", QRect(150, 120, 0, 0), None)
    i1, i2 = f.items[c1], f.items[c2]
    f.select([i1])
    o = on(w.designer_menu_items(f, i1))         # Text1 came later, in front of Command1 (me8-06)
    assert o["&Bring to Front"] and not o["&Send to Back"], o
    f.select([i1, i2])                           # both: nothing to change (me8-07)
    o = on(w.designer_menu_items(f, i2))
    assert not o["&Bring to Front"] and not o["&Send to Back"], o
    f.select([i1])
    f.copy_selection()                           # controls copied: Paste everywhere (me8-08, 09, 10)
    assert on(w.designer_menu_items(f, i1))["&Paste"]
    c3 = f.place_new("Frame", QRect(150, 8, 0, 0), None)
    i1, i3 = f.items[c1], f.items[c3]
    f.select([i3])
    o = on(w.designer_menu_items(f, i3))
    assert o["&Paste"] and not o["&Bring to Front"] and o["&Send to Back"], o
    f.select([])
    assert on(w.designer_menu_items(f, None))["&Paste"]
    # the menu by the right button on the surface and on a control
    seen = {}

    def grab():
        m = w._last_designer_menu
        seen.setdefault("menus", []).append([a.text() for a in m.actions() if not a.isSeparator()])
        m.close()
    _QT.singleShot(0, grab)
    QTest.mousePress(f.surface, Qt.MouseButton.RightButton, Qt.KeyboardModifier.NoModifier, QPoint(300, 250))
    i1 = f.items[c1]                             # (a new control builds the items again)
    _QT.singleShot(0, grab)
    QTest.mousePress(i1, Qt.MouseButton.RightButton, Qt.KeyboardModifier.NoModifier, QPoint(3, 3))
    assert seen["menus"][0][0] == "View C&ode" and seen["menus"][1][0] == "Cu&t", seen
    assert f.selection == [i1]
    # a picture on the clipboard: Paste on the form only, into its Picture (me8-01, 02, 16)
    img = QImage(24, 16, QImage.Format.Format_RGB32)
    img.fill(_QC(255, 0, 0))
    cb.setImage(img)
    app.processEvents()
    assert not on(w.designer_menu_items(f, i1))["&Paste"]
    f.select([])
    assert on(w.designer_menu_items(f, None))["&Paste"]
    f.paste()
    data = f.module.frx_value(f.root, "Picture")
    assert data and bytes(data)[:2] == b"BM", data[:8] if data else data
    # ... a PictureBox (its size stays) and an Image (the size of the picture) take it too (me9-02..05)
    cp = f.place_new("PictureBox", QRect(20, 150, 0, 0), None)
    f.select([f.items[cp]])
    assert on(w.designer_menu_items(f, f.items[cp]))["&Paste"]
    size = (int(cp.get("Width")), int(cp.get("Height")))
    f.paste()
    assert bytes(f.module.frx_value(cp, "Picture") or b"")[:2] == b"BM"
    assert (int(cp.get("Width")), int(cp.get("Height"))) == size
    ci = f.place_new("Image", QRect(200, 150, 0, 0), None)
    f.select([f.items[ci]])
    assert on(w.designer_menu_items(f, f.items[ci]))["&Paste"]
    f.paste()
    assert bytes(f.module.frx_value(ci, "Picture") or b"")[:2] == b"BM"
    assert (int(ci.get("Width")), int(ci.get("Height"))) == (24 * 15, 16 * 15), (ci.get("Width"), ci.get("Height"))
    # a user control on the form: Update UserControls; its own menu without pictures or Properties (me8-12, 13)
    w.add_module("UserControl")
    w.fill_tree()
    f = w.open_designer(p.module("Form1"))
    cu = f.place_new("Project1.UserControl1", QRect(16, 200, 0, 0), None)
    assert cu is not None
    f.select([])
    assert on(w.designer_menu_items(f, None))["Update &UserControls"]
    f.update_user_controls()
    iu = f.items[[c for c in f.items if c.name == "UserControl11"][0]]
    f.select([iu])
    it = w.designer_menu_items(f, iu)
    assert texts(it) == ["Cu&t", "&Copy", "&Paste", "&Delete", None, "&Bring To Front", "Se&nd To Back", None,
                         "&View Code", "Align to &Grid"], texts(it)
    assert all(e[0] is None for e in it if e)
    # Properties > Description (me8-03, 04)
    assert w._props_menu()[0][0] == "&Description" and w._props_menu()[0][4] is True
    w.set_props_description(False)
    assert not w.props.desc.isVisible() and w.S["props_description"] is False and w._props_menu()[0][4] is False
    w.set_props_description(True)
    assert w.props.desc.isVisible()
    # Watches (me8-17, 18, 22)
    w.watch_win.fill([("x", "<Out of context>", "Empty", "Form1.Form_Load")])
    w.watch_win.select(0)
    it = w._watch_menu()
    assert [e[0] if e else None for e in it] == ["Cu&t", "&Copy", "&Paste", None, "&Edit Watch...", "&Add Watch...",
                                                 "&Delete Watch", None, "Co&llapse Parent", None, "&Start", "&End",
                                                 None, "&Definition"], it
    assert [bool(e[2]) for e in it if e] == [False, True, False, True, True, True, False, True, False, False], it
    w.watch_win.copy()
    assert cb.text() == "x\t<Out of context>\tEmpty\tForm1.Form_Load", cb.text()
    # Locals (me8-19, 20, 23): Collapse Parent on a line inside an other one
    lw = w.locals_win
    lw.fill("Project1.Form1.Form_Load", [("mvar", "a", "Integer", "1"), ("var", "x", "Integer", "5")], "Me")
    me = lw.tree.topLevelItem(0)
    me.setExpanded(True)
    lw.tree.setCurrentItem(me)
    it = w._locals_menu()
    assert [e[0] if e else None for e in it] == ["Cu&t", "&Copy", "&Paste", None, "Co&llapse Parent", None,
                                                 "&Start", "&End"], it
    assert not it[4][2]
    lw.tree.setCurrentItem(me.child(0))
    assert w._locals_menu()[4][2]
    lw.collapse_parent()
    assert lw.tree.currentItem() is me and not me.isExpanded()
    # the Object Browser (me8-21)
    w.object_browser()
    ob = w._objbrowser.widget()
    m = ob.menu_actions()
    assert [a.text() for a in m.actions() if not a.isSeparator()] == [
        "&Copy", "View &Definition", "&Find Whole Word Only", "Group &Members", "Show &Hidden Members",
        "&References...", "&Properties...", "&Help", "Doc&kable", "&Hide"], [a.text() for a in m.actions()]
    w._close_objbrowser()
    # Window: the window in front first, then as activated, at most 8; More Windows... from 8 windows on (me9)
    for _ in range(10):
        w.add_module("Module")
    app.processEvents()
    w.fill_window_menu()
    acts = [a for a in w.window_menu.actions() if not a.isSeparator()]
    texts_ = [a.text() for a in acts]
    assert texts_[-1] == "&More Windows..." and texts_[-2].startswith("&8 "), texts_
    first = [a for a in acts if a.text().startswith("&1 ")][0]
    assert first.isChecked() and first.text().endswith(w.mdi.activeSubWindow().windowTitle()), first.text()
    subs = w.window_list()
    assert subs[0] is w.mdi.activeSubWindow()

    def choose():
        dlg = w._more_windows_dlg
        lst = dlg.findChildren(__import__("PyQt6.QtWidgets", fromlist=["QListWidget"]).QListWidget)[0]
        items = [lst.item(i).text() for i in range(lst.count())]
        assert dlg.windowTitle() == "Windows" and items == sorted(sw.windowTitle() for sw in subs), items
        assert lst.currentRow() == 0
        dlg.accept()
    _QT.singleShot(0, choose)
    w.more_windows(subs)
    assert w.mdi.activeSubWindow().windowTitle() == min(sw.windowTitle() for sw in subs)
    done(w)


def t_ctlarray87(d):
    """control arrays by Copy / Paste and by (Name), as VB6 (phase 8.7, VB6 oracle DEV-8/me10)"""
    from PyQt6.QtCore import QTimer as _QT
    from PyQt6.QtWidgets import QMessageBox as _MB
    w = MainWindow()
    w.show()
    app.processEvents()
    f = w.open_designer(w.project.module("Form1"))

    def idx(name):
        return sorted(int(c.get("Index")) for c in f.all_controls() if c.name == name)
    c1 = f.place_new("CommandButton", QRect(160, 120, 0, 0), None)
    f.select([f.items[c1]])
    f.copy_selection()
    seen = {}

    def answer():
        box = f._array_box
        seen["text"] = box.text()
        seen["buttons"] = sorted(b.text().replace("&", "") for b in box.buttons())
        box.reject()                            # Esc / the close button: nothing (me10-08)
        app.processEvents()
        seen["after_esc"] = box.isVisible()
        box.button(_MB.StandardButton.Yes).click()
    f.select([])
    _QT.singleShot(0, answer)
    f.paste()                                   # the question, Yes: an array (me10-01, ca1 Form1.frm)
    assert seen["text"] == "You already have a control named 'Command1'.  Do you want to create a control array?", seen
    assert seen["buttons"] == ["Help", "No", "Yes"] and seen["after_esc"], seen
    assert idx("Command1") == [0, 1], idx("Command1")
    new = [c for c in f.all_controls() if c.name == "Command1" and int(c.get("Index")) == 1][0]
    assert (int(new.get("Left")), int(new.get("Top"))) == (0, 0)
    assert int(c1.get("Left")) > 0                # the first one stays where it was
    # a Paste into the array: no question, the next Index, at 0, 0 again (me10-03, 07)
    f.ask_control_array = lambda name: seen.setdefault("asked", True)
    f.select([])
    f.paste()
    assert "asked" not in seen and idx("Command1") == [0, 1, 2], idx("Command1")
    # No: a name of its own (me10-04)
    t1 = f.place_new("TextBox", QRect(300, 250, 0, 0), None)
    f.select([f.items[t1]])
    f.copy_selection()
    f.select([])
    f.ask_control_array = lambda name: False
    f.paste()
    assert sorted(c.name for c in f.all_controls() if c.type_name == "TextBox") == ["Text1", "Text2"]
    t2 = [c for c in f.all_controls() if c.name == "Text2"][0]
    # (Name) of an array of another type (me10-09)
    assert f.rename(t2, "Command1") == "Control must be same type as rest of array"
    ck = f.place_new("CheckBox", QRect(20, 250, 0, 0), None)      # of another type, not an array (me10-11)
    assert f.rename(t2, ck.name) == "'Check1' is a control name", f.rename(t2, ck.name)
    # (Name) of a control of the same type, No: the name stays; Yes: an array (me10-05, ca1 Form1.frm)
    assert f.rename(t2, "Text1") is None and t2.name == "Text2"
    f.ask_control_array = lambda name: True
    assert f.rename(t2, "Text1") is None and t2.name == "Text1" and idx("Text1") == [0, 1], idx("Text1")
    # (Name) of an array: no question, the next element (me10-10, ca2 F2.frm)
    t3 = f.place_new("TextBox", QRect(300, 50, 0, 0), None)
    f.ask_control_array = lambda name: seen.setdefault("asked2", True)
    assert f.rename(t3, "Text1") is None and "asked2" not in seen and idx("Text1") == [0, 1, 2], idx("Text1")
    del f.ask_control_array
    done(w)


def t_formname9(d):
    """a control may not take the name of a form, nor a form the name of a control (the user's decision,
    phase 9; VB6 oracle DEV-9/nm-01..04: VB6 accepts it and Form1 in the code is then the control)"""
    w = MainWindow()
    w.show()
    app.processEvents()
    w.add_module("Form")                        # Form2
    f = w.open_designer(w.project.module("Form1"))
    f.place_new("CommandButton", QRect(160, 120, 0, 0), None)
    c1 = [c for c in f.all_controls() if c.name == "Command1"][0]
    assert f.rename(c1, "Form1") == "Ambiguous name detected: Form1" and c1.name == "Command1"
    assert f.rename(c1, "form2") == "Ambiguous name detected: form2" and c1.name == "Command1"
    assert f.rename(c1, "Go") is None and c1.name == "Go"
    # a form into the name of a control (of this form or of an other one)
    m1, m2 = w.project.module("Form1"), w.project.module("Form2")
    assert w.rename_module(m2, "Go") == "Ambiguous name detected: Go" and m2.name == "Form2"
    assert w.rename_module(m1, "Go") == "Ambiguous name detected: Go" and m1.name == "Form1"
    # a new control never gets a form's name: a form called Command1
    assert w.rename_module(m2, "Command1") is None and m2.name == "Command1"
    f.place_new("CommandButton", QRect(20, 20, 0, 0), None)
    assert sorted(c.name for c in f.all_controls()) == ["Command2", "Go"], sorted(c.name for c in f.all_controls())
    # nor a pasted one
    c2 = [c for c in f.all_controls() if c.name == "Command2"][0]
    c2.name = "Command1"                        # as one that came from a VB6 form (the clipboard keeps its name)
    f.build()
    f.select([f.items[c2]])
    f.copy_selection()
    c2.name = "Command2"
    f.build()
    f.select([])
    f.paste()
    names = sorted(c.name for c in f.all_controls())
    assert "Command1" not in names and len(names) == 3, names
    done(w)


def t_pdw95(d):
    """Add-Ins > Package and Deployment Wizard (phase 9.5, VB6 oracle DEV-9/pd1): loaded in the Add-In Manager,
    the question of an unsaved project, the wizard's pages (Package Type, the question to recompile, Package
    Folder made when missing, Included Files with Add... and a checkbox, Package Format, Finished!), the package
    lbvc builds and the Packaging Report"""
    from lbstudio import pdwizard as PW
    from lbstudio.resedit import AddInManagerDialog, PDW
    w = MainWindow()
    w.show()
    app.processEvents()
    assert not w.a_pdw.isVisible() and w.a_pdw.text() == "Package and Deployment Wizard..."
    assert not w.a_pdw.icon().isNull()           # VB6 (DEV-9/E5-01): with its picture, after a separator
    acts = [a for a in w.menuBar().actions() if a.text() == "&Add-Ins"][0].menu().actions()
    i = acts.index(w.a_pdw)
    assert acts[i - 1] is w.sep_pdw and acts[i - 2].text() == "&Add-In Manager..." and acts[i - 3].isSeparator()
    # the Add-In Manager loads it (pd1-03: its Description is its name)
    dlg = AddInManagerDialog(w)
    row = [dlg.list.item(i, 0).text() for i in range(dlg.list.rowCount())].index(PDW)
    dlg.list.setCurrentCell(row, 0)
    assert dlg.desc.toPlainText() == PDW and dlg.cb_loaded.isEnabled()
    dlg.cb_loaded.setChecked(True)
    assert dlg.list.item(row, 1).text() == "Loaded"
    dlg._ok()
    w.apply_addins()
    assert w.a_pdw.isVisible() and w.pdw_loaded
    # an unsaved project: VB6's question first (pd1-01); Cancel: no wizard
    asked = []
    w.pdw_ask = lambda text, buttons: asked.append(text) or "cancel"
    assert w.package_wizard() is None and asked == [PW.SAVE_FIRST], asked
    code(w, w.project.module("Form1"),
         "Private Sub Form_Load()\n    Dim f As Integer\n    f = FreeFile\n"
         "    Open App.Path & \"/out.txt\" For Output As #f\n    Print #f, \"pdw\"\n    Close #f\n    Unload Me\nEnd Sub\n")
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Project1.vbp"))
    assert w.save_project()
    vbp = os.path.join(d, "Project1.vbp")
    # the main window (pd1-02)
    wz = PW.Wizard(w)
    assert wz.windowTitle() == "Package and Deployment Wizard" and wz.active.text() == vbp
    assert wz.b_package.text() == "&Package" and wz.b_close.text() == "Close"
    # Package: Package Type
    pw = PW.PackageWizard(w, w.project)
    assert pw.windowTitle() == "Package and Deployment Wizard - Package Type"
    assert [pw.types.item(i).text() for i in range(pw.types.count())] == [
        "Portable Package for Linux", "Portable Package for Windows (32-bit)", "Portable Package for Windows (64-bit)"]
    assert pw.types.currentRow() == 0 and pw.type_desc.toPlainText().startswith("Use to create a folder")
    assert not pw.b_back.isEnabled() and pw.b_next.isEnabled() and not pw.b_finish.isEnabled()
    questions = []
    answers = []
    pw.ask = lambda text, buttons: questions.append(text) or answers.pop(0)
    pw.next()                                   # no program yet: it is compiled, no question
    exe = os.path.join(d, "Project1")
    assert questions == [] and os.path.exists(exe) and pw.stack.currentIndex() == 1
    assert pw.windowTitle() == "Package and Deployment Wizard - Package Folder"
    # a source newer than the program: VB6's question (pd1-05); No: the program as it is
    frm = os.path.join(d, "Form1.frm")
    later = time.time() + 5
    os.utime(frm, (later, later))
    t0 = os.path.getmtime(exe)
    pw.go(0)
    answers[:] = ["no"]
    pw.next()
    assert questions == [PW.recompile_text(exe, [frm])], questions
    assert questions[0].startswith("The following source files for this project are newer than the executable file")
    assert questions[0].endswith("Do you want to recompile? Choose No to use the existing executable.")
    assert pw.stack.currentIndex() == 1 and os.path.getmtime(exe) == t0
    # Package Folder: <project>\Package, made when missing (pd1-08, 09); No: the page stays
    folder = os.path.join(d, "Package")
    assert pw.folder.text() == folder
    answers[:] = ["no"]
    pw.next()
    assert questions[-1] == PW.folder_text(folder) and pw.stack.currentIndex() == 1 and not os.path.isdir(folder)
    answers[:] = ["yes"]
    pw.next()
    assert os.path.isdir(folder) and pw.stack.currentIndex() == 2
    assert pw.windowTitle() == "Package and Deployment Wizard - Included Files"
    # Included Files: the program first (always in), its runtime, the licenses (pd1-10, 11)
    names = [pw.list.topLevelItem(i).text(0) for i in range(pw.list.topLevelItemCount())]
    first = pw.list.topLevelItem(0)
    assert names[0] == "Project1" and not (first.flags() & Qt.ItemFlag.ItemIsUserCheckable), names
    assert first.checkState(0) == Qt.CheckState.Checked and pw.list.columnWidth(0) <= 240
    for n in ("lib/libQt6Core.so.6", "plugins/platforms/libqxcb.so", "qt.conf", "licenses/LGPL-3.0.txt",
              "licenses/GPL-3.0.txt"):
        assert n in names, (n, names)
    gpl = pw.list.topLevelItem(names.index("licenses/GPL-3.0.txt"))
    gpl.setCheckState(0, Qt.CheckState.Unchecked)
    readme = os.path.join(d, "readme.txt")
    open(readme, "w").write("a file of the user\n")
    QFileDialog.getOpenFileName = lambda *a, **k: (readme, "")
    pw.add_file()
    names = [pw.list.topLevelItem(i).text(0) for i in range(pw.list.topLevelItemCount())]
    assert names[-1] == "readme.txt", names
    assert pw.list.topLevelItem(names.index("licenses/GPL-3.0.txt")).checkState(0) == Qt.CheckState.Unchecked
    pw.next()
    # Package Format (in the place of Cab Options): Linux tar.gz / AppImage / folder
    assert pw.windowTitle() == "Package and Deployment Wizard - Package Format"
    shown = [k for k, b in pw.fmt_buttons.items() if not b.isHidden()]
    assert shown == ["tar.gz", "appimage", "folder"] and pw.fmt_buttons["tar.gz"].isChecked(), shown
    assert pw.format() == "tar.gz"
    pw.next()
    assert pw.windowTitle() == "Package and Deployment Wizard - Finished!"
    assert pw.script_name.text() == "Portable Package 1"
    assert not pw.b_next.isEnabled() and pw.b_finish.isEnabled()
    # Finish: the settings, lbvc --package, the report (pd1-20, 21)
    PW.ReportDialog.exec = lambda self: 0
    pw.finish()
    rep = w._pdw_report
    tgz = os.path.join(folder, "Project1-linux.tar.gz")
    assert rep.windowTitle() == "Project1.vbp - Packaging Report"
    assert rep.text.toPlainText().startswith(f"The portable package of your application has been built as '{tgz}'."), \
        rep.text.toPlainText()
    assert os.path.exists(tgz) and os.path.getmtime(exe) == t0
    app_dir = os.path.join(folder, "Project1-linux")
    assert os.path.exists(os.path.join(app_dir, "readme.txt"))
    assert not os.path.exists(os.path.join(app_dir, "licenses", "GPL-3.0.txt"))
    s = open(os.path.join(d, "Project1.lbpkg"), encoding="utf-8").read().splitlines()
    assert s == ["[Root]", "Most Recent Package=Portable Package 1", "", "[Package|Portable Package 1]", "Target=linux",
                 "Format=tar.gz", "PackageFolder=Package", "Added1=readme.txt", "Removed1=licenses/GPL-3.0.txt"], s
    # the settings come back the next time; Windows: zip / folder
    pw2 = PW.PackageWizard(w, w.project)
    assert pw2.added == ["readme.txt"] and pw2.removed == ["licenses/GPL-3.0.txt"] and pw2.folder.text() == folder
    # the next time through the pages: the file left out stays out, the file added stays in (DEV-9/E2, E3)
    pw2.ask = lambda text, buttons: "no"
    pw2.next()
    pw2.next()
    assert pw2.stack.currentIndex() == 2
    items = {pw2.list.topLevelItem(i).text(0): pw2.list.topLevelItem(i) for i in range(pw2.list.topLevelItemCount())}
    assert items["licenses/GPL-3.0.txt"].checkState(0) == Qt.CheckState.Unchecked
    assert items["readme.txt"].checkState(0) == Qt.CheckState.Checked
    pw2.next()
    assert pw2.removed == ["licenses/GPL-3.0.txt"] and pw2.added == ["readme.txt"], (pw2.removed, pw2.added)
    pw2.go(0)
    pw2.types.setCurrentRow(2)
    pw2.fill_formats()
    assert [k for k, b in pw2.fmt_buttons.items() if not b.isHidden()] == ["zip", "folder"]
    assert pw2.format() == "zip"
    # an IDE that cannot make programs for Windows (the AppImage: no mingw-w64, no Windows runtime): the Windows
    # systems shown but disabled, in the wizard and in Make (the user's decision, 2026-11-19)
    from lbstudio.dialogs import MakeDialog
    from lbvc import package as P
    real = MakeDialog.__dict__["available"]
    MakeDialog.available = classmethod(lambda cls, k: (k == "linux", "" if k == "linux" else cls.NOT_HERE))
    try:
        s = P.Settings.load(vbp)
        s.scripts[s.recent]["Target"] = "win64"           # the last package was for Windows
        s.save()
        pw3 = PW.PackageWizard(w, w.project)
        assert pw3.types.currentRow() == 0 and pw3.target() == "linux"
        for i in (1, 2):
            it = pw3.types.item(i)
            assert not (it.flags() & Qt.ItemFlag.ItemIsEnabled) and it.toolTip() == MakeDialog.NOT_HERE
        md = MakeDialog(w, d, "Project1", "win64")
        assert md.buttons["linux"].isChecked() and md.buttons["linux"].isEnabled()
        assert not md.buttons["win64"].isEnabled() and not md.buttons["win32"].isEnabled()
        assert md.buttons["win64"].toolTip() == MakeDialog.NOT_HERE
    finally:
        MakeDialog.available = real
    assert MakeDialog.available("win64")[0] in (True, False)
    # an ActiveX Control (Phase 21.7): a COM server .ocx for Windows, in a folder of its own
    md = MakeDialog(w, d, "LbCtl1", "win32", ext=".ocx", component=True)
    assert md.default_path("win32") == os.path.join(d, "LbCtl1-win32", "LbCtl1.ocx"), md.default_path("win32")
    assert md.buttons["win64"].text() == "Windows 64-bit (ActiveX Control, .ocx: a COM server)", md.buttons["win64"].text()
    if md.buttons["win32"].isEnabled():
        assert md.result_values() == ("win32", os.path.join(d, "LbCtl1-win32", "LbCtl1.ocx")), md.result_values()
    done(w)


def t_cwbreak92(d):
    """a code window opened in break mode (the line of a run-time error in a module whose window was closed) has the
    code of the module, read-only, and no "reset your project" question (DEV-9 df3-02, df3-05)"""
    w = MainWindow()
    w.show()
    m = w.project.modules[0]
    m.set_code("Private Sub Form_Load()\r\n    x = 1\r\nEnd Sub\r\n")
    asked = []
    w.edit_while_running = lambda ed: asked.append(ed)
    w.runner.state = "break"
    try:
        cw = w.open_code(m)
        assert "x = 1" in cw.text(), repr(cw.text())
        assert cw.editor.SendScintilla(cw.editor.SCI_GETREADONLY) and not asked
    finally:
        w.runner.state = "design"
    done(w)


def t_ppages11(d):
    """the property pages of an ActiveX control (phase 11, VB6 oracle DEV-11/ppcap): a ListView on a form has (Custom)
    in the Properties window and Properties in its menu; Shift+F4 opens its pages with the tabs of VB6, laid out as
    VB6 lays them out; General (View, LabelEdit, GridLines ...), Color (Standard Colors / Windows System Colors) and
    Font set the control on Apply, as the Properties window sets it; the .frm; a control without pages has none"""
    from lbstudio import ocxpages
    from lbstudio.ocxpages import OcxPagesDialog, pages_of, plain
    from lbstudio.propwin import CUSTOM
    from PyQt6.QtWidgets import QComboBox, QCheckBox, QLabel
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    p.set_components(["MSComctlLib"])
    lv = f.place_new("MSComctlLib.ListView", QRect(8, 8, 160, 100), None)
    assert lv is not None and lv.type_name == "ListView", lv
    info = pages_of("ListView")
    assert info is not None and len(info["pages"]) == 7 and info["props"]["StdColor"] == ["BackColor", "ForeColor"]
    assert pages_of("TextBox") is None and pages_of("SysInfo") is None
    # ---- (Custom) and the menu of the control
    w.props.show_object(f.module, f, lv)
    assert [r.name for r in w.props.rows[:2]] == ["(Name)", "(Custom)"] and w.props.rows[1] is CUSTOM
    assert any(e and e[1] == "P&roperties" for e in w.designer_menu_items(f, f.items[lv]))
    # ---- Shift+F4: the frame and its tabs
    dlg = w.property_pages(quiet=True)
    assert isinstance(dlg, OcxPagesDialog) and dlg.windowTitle() == "Property Pages"
    assert [dlg.tabs.tabText(i) for i in range(dlg.tabs.count())] == \
        ["General", "Image Lists", "Sorting", "Column Headers", "Color", "Font", "Picture"]
    assert (dlg.width(), dlg.height()) == (413, 352), (dlg.width(), dlg.height())     # VB6: the page 393 x 284
    assert [b.text() for b in (dlg.b_ok, dlg.b_cancel, dlg.b_apply, dlg.b_help)] == ["OK", "Cancel", "&Apply", "Help"]
    assert dlg.b_ok.geometry().getRect() == (89, 323, 75, 23) and not dlg.b_apply.isEnabled()
    key = dlg.page_keys[0]
    b = dlg.bound[key]
    for n in ("MousePointer", "View", "Arrange", "LabelEdit", "BorderStyle", "Appearance", "OLEDragMode",
              "OLEDropMode", "HideColumnHeaders", "HideSelection", "LabelWrap", "MultiSelect", "Enabled",
              "AllowColumnReorder", "Checkboxes", "FlatScrollBar", "FullRowSelect", "GridLines", "HotTracking",
              "HoverSelection"):
        assert n in b, (n, sorted(b))
    assert dlg.unbound[key] == [], dlg.unbound[key]
    view = b["View"]
    assert isinstance(view, QComboBox) and view.currentText() == "0 - lvwIcon" and view.count() == 4
    assert view.geometry().getRect() == (90, 39, 143, 21), view.geometry().getRect()      # VB6: 100,68 in the frame
    labs = [x for x in dlg.tabs.widget(0).findChildren(QLabel) if plain(x.text()) == "View"]
    assert labs and labs[0].buddy() is view
    # ---- General: View, LabelEdit, GridLines; Apply
    view.setCurrentIndex(3)
    view.activated.emit(3)
    b["LabelEdit"].setCurrentIndex(1)
    b["LabelEdit"].activated.emit(1)
    assert isinstance(b["GridLines"], QCheckBox)
    b["GridLines"].setChecked(True)
    assert dlg.b_apply.isEnabled() and V.value_of(lv, V.prop_def("ListView", "View")) == 0     # not before Apply
    assert dlg.apply() and not dlg.b_apply.isEnabled()
    assert V.value_of(lv, V.prop_def("ListView", "View")) == 3
    assert V.value_of(lv, V.prop_def("ListView", "LabelEdit")) == 1
    assert V.value_of(lv, V.prop_def("ListView", "GridLines")) is True
    # ---- Color: the colours of the control, the sets of msstkprp.dll
    assert [dlg.color_props.item(i).text() for i in range(dlg.color_props.count())] == ["BackColor", "ForeColor"]
    assert dlg.color_set.currentText() == "Windows System Colors"                   # BackColor: Window Background
    assert dlg.color_list.count() == 26 and dlg.color_list.currentItem().text() == "Window Background"
    dlg.color_set.setCurrentIndex(0)
    assert [dlg.color_list.item(i).text() for i in range(4)] == ["<Custom...>", "Black", "White", "Red"]
    dlg.set_color(dlg.color_list.item(3).data(Qt.ItemDataRole.UserRole))
    # ---- Font: Bold, 12
    assert [dlg.font_props.item(i).text() for i in range(dlg.font_props.count())] == ["Font"]
    assert [dlg.font_size.itemText(i) for i in range(dlg.font_size.count())] == ["8", "10", "12", "14", "18", "24"]
    dlg.font_bold.setChecked(True)
    dlg.font_size.setCurrentText("12")
    dlg.ok()
    assert V.value_of(lv, V.prop_def("ListView", "BackColor")) == 0x0000FF
    fo = V.value_of(lv, V.prop_def("ListView", "Font"), f.root)
    assert int(fo["Weight"]) == 700 and float(fo["Size"]) == 12, fo
    # ---- every control with pages opens them; a General page binds its boxes
    p.set_components(["MSComctlLib", "MSComCtl2", "MSComDlg", "MSCommLib", "MSWinsockLib", "TabDlg", "MSFlexGridLib"])
    for cls, n in (("MSComctlLib.Toolbar", "ButtonWidth"), ("MSComCtl2.UpDown", "Increment"),
                   ("MSComDlg.CommonDialog", "DialogTitle"), ("MSCommLib.MSComm", "Settings"),
                   ("TabDlg.SSTab", "Tabs"), ("MSFlexGridLib.MSFlexGrid", "FixedRows")):
        c = f.place_new(cls, QRect(8, 120, 60, 40), None)
        assert c is not None, cls
        dl = OcxPagesDialog(w, f, c)
        assert any(n in bb for bb in dl.bound.values()), (cls, n, dl.bound)
        dl.close()
    # ---- 2b: the pages with code of their own and the properties they added (VB6 oracle DEV-11 s_defaults)
    from PyQt6.QtWidgets import QDateTimeEdit, QLineEdit
    from lbstudio.ocxpages import by_id
    p.set_components(["MSComctlLib", "MSComCtl2", "MSComDlg", "MSCommLib", "MSWinsockLib", "TabDlg", "MSFlexGridLib",
                      "MSAdodcLib"])

    def pages(cls, rect=QRect(8, 160, 80, 40)):
        c = f.place_new(cls, rect, None)
        assert c is not None, cls
        return c, OcxPagesDialog(w, f, c)

    def made(dl, title):
        i = [dl.tabs.tabText(k) for k in range(dl.tabs.count())].index(title)
        return dl.widgets[dl.page_keys[i]]
    il, dl = pages("MSComctlLib.ImageList")                 # 16 x 16 / 32 x 32 / 48 x 48 / Custom
    m = made(dl, "General")
    assert by_id(m, 232).isChecked() and not by_id(m, 235).isEnabled()
    by_id(m, 233).click()
    assert by_id(m, 235).text() == "32" and dl.apply()
    assert V.value_of(il, V.prop_def("ImageList", "ImageHeight")) == 32 == V.value_of(il, V.prop_def("ImageList", "ImageWidth"))
    by_id(m, 234).click()
    assert by_id(m, 235).isEnabled() and by_id(m, 218).isEnabled()
    dl.close()
    st, dl = pages("TabDlg.SSTab", QRect(200, 160, 160, 80))  # Current Tab, < >, TabCaption(i)
    m = made(dl, "General")
    cap = by_id(m, 113)
    assert cap.text() == "Tab 0"
    by_id(m, 112).click()
    assert dl.bound[dl.page_keys[0]]["Tab"].text() == "1" and cap.text() == "Tab 1"
    cap.setText("Second")
    cap.textEdited.emit("Second")
    by_id(m, 111).click()
    assert cap.text() == "Tab 0"
    dl.ok()
    assert st.get("TabCaption(1)") == "Second" and V.value_of(st, V.prop_def("SSTab", "Tab")) == 0
    fs, dl = pages("MSComCtl2.FlatScrollBar")              # Orientation: 0x120000 + the value in the .frm
    b = dl.bound[dl.page_keys[0]]
    assert b["Orientation"].currentText() == "1 - cc2OrientationHorizontal" and "Arrows" in b
    b["Orientation"].setCurrentIndex(0)
    b["Orientation"].activated.emit(0)
    dl.ok()
    assert fs.get("Orientation") == 0x120000 and V.value_of(fs, V.prop_def("FlatScrollBar", "Orientation")) == 0
    cd, dl = pages("MSComDlg.CommonDialog")                 # Font: FontBold ...; Print: PrinterDefault, Orientation
    bb = {}
    for k in dl.page_keys:
        bb.update(dl.bound.get(k, {}))
    for n in ("FontBold", "FontItalic", "FontUnderline", "FontStrikethru", "PrinterDefault", "Orientation",
              "HelpContext", "HelpCommand", "HelpKey", "Color"):
        assert n in bb, (n, sorted(bb))
    assert bb["PrinterDefault"].isChecked() and bb["Orientation"].currentText() == "1 - cdlPortrait"
    bb["FontBold"].setChecked(True)
    bb["Color"].setText("255")
    bb["Color"].textEdited.emit("255")
    dl.ok()
    assert V.value_of(cd, V.prop_def("CommonDialog", "FontBold")) is True
    assert V.value_of(cd, V.prop_def("CommonDialog", "Color")) == 255
    ad, dl = pages("MSAdodcLib.Adodc")                      # the Source of Connection: ConnectStringType
    m = made(dl, "General")
    assert by_id(m, 2202).isChecked() and by_id(m, 2205).isEnabled() and not by_id(m, 2206).isEnabled()
    by_id(m, 2204).click()
    assert by_id(m, 2207).isEnabled() and not by_id(m, 2205).isEnabled()
    by_id(m, 2207).setEditText("MyDSN")
    by_id(m, 2207).lineEdit().textEdited.emit("MyDSN")
    m2 = made(dl, "RecordSource")
    assert by_id(m2, 2242).isEnabled() and not by_id(m2, 2243).isEnabled()     # adCmdUnknown: the text
    by_id(m2, 2242).setPlainText("SELECT * FROM People")
    dl.ok()
    assert int(ad.get("ConnectStringType")) == 3 and ad.get("DataSourceName") == "MyDSN"
    assert V.value_of(ad, V.prop_def("Adodc", "RecordSource")) == "SELECT * FROM People"
    mv, dl = pages("MSComCtl2.MonthView", QRect(400, 160, 180, 160))   # Value: CurrentDate (a date of OLE)
    dt = [wd for it, wd in made(dl, "General") if isinstance(wd, QDateTimeEdit)]
    assert len(dt) == 3 and dt[1].date().year() == 1753 and dt[2].date().year() == 9999
    from PyQt6.QtCore import QDate
    dt[0].setDate(QDate(2000, 1, 1))
    mx = dl.bound[dl.page_keys[0]]["MaxSelCount"]
    assert not mx.isEnabled()
    dl.bound[dl.page_keys[0]]["MultiSelect"].setChecked(True)
    assert mx.isEnabled()
    dl.ok()
    assert int(float(mv.get("CurrentDate"))) == 36526, mv.get("CurrentDate")        # 1 January 2000
    # ---- 2c: the pages of lists (VB6 oracle DEV-11 s_lists, s_lists2; the blocks of the corpus of PSC)
    def edit(wd, text):
        wd.setText(text)
        wd.textEdited.emit(text)

    def pick(wd, i):
        wd.setCurrentIndex(i)
        wd.activated.emit(i)
    ts, dl = pages("MSComctlLib.TabStrip", QRect(8, 330, 200, 100))   # one tab of VB6; Insert Tab after the current
    m = made(dl, "Tabs")
    ed = dl.lists["(Tabs)"]
    assert len(ed.items) == 1 and by_id(m, 209).text() == "1" and not by_id(m, 219).isEnabled()
    edit(by_id(m, 212), "One")
    by_id(m, 3).click()
    assert by_id(m, 209).text() == "2" and by_id(m, 212).text() == ""
    edit(by_id(m, 212), "Two")
    edit(by_id(m, 214), "k2")
    by_id(m, 3).click()
    by_id(m, 4).click()                         # Remove Tab: the one before is shown
    assert len(ed.items) == 2 and by_id(m, 212).text() == "Two"
    dl.ok()
    sb, dl = pages("MSComctlLib.StatusBar", QRect(8, 440, 300, 30))
    m = made(dl, "Panels")
    edit(by_id(m, 220), "2000")                 # Minimum Width: the Actual Width too
    assert by_id(m, 218).text() == "2000"
    pick(by_id(m, 206), 5)                      # sbrTime
    by_id(m, 3).click()
    edit(by_id(m, 212), "Ready")
    dl.ok()
    tb, dl = pages("MSComctlLib.Toolbar", QRect(8, 480, 300, 30))
    m = made(dl, "Buttons")
    assert not by_id(m, 212).isEnabled() and not by_id(m, 4).isEnabled()
    by_id(m, 3).click()
    edit(by_id(m, 212), "B1")
    assert not by_id(m, 222).isEnabled()
    pick(by_id(m, 206), 4)                      # a placeholder: its Width
    assert by_id(m, 222).isEnabled()
    pick(by_id(m, 206), 5)                      # a drop-down button and its ButtonMenus
    by_id(m, 297).click()
    edit(by_id(m, 299), "M1")
    by_id(m, 297).click()
    edit(by_id(m, 299), "M2")
    assert by_id(m, 295).text() == "2"
    by_id(m, 3).click()                         # a new button: no menus
    assert by_id(m, 295).text() == "0" and not by_id(m, 299).isEnabled()
    edit(by_id(m, 212), "B2")
    dl.ok()
    lv, dl = pages("MSComctlLib.ListView", QRect(320, 330, 200, 100))
    m = made(dl, "Column Headers")
    by_id(m, 3).click()
    edit(by_id(m, 212), "Name")
    pick(by_id(m, 211), 1)
    dl.quiet = True
    assert not dl.apply() and dl.messages[-1] == "The first column in a ListView control must be left aligned"
    pick(by_id(m, 211), 0)
    edit(by_id(m, 218), "2000")
    by_id(m, 3).click()
    edit(by_id(m, 212), "Size")
    pick(by_id(m, 211), 1)
    pick(dl.bound[dl.page_keys[0]]["View"], 3)  # lvwReport: the designer draws the column headers
    dl.ok()
    from PyQt6.QtGui import QImage, QColor
    img = QImage(16, 16, QImage.Format.Format_RGB32)
    img.fill(QColor(255, 0, 0))
    bmp = os.path.join(d, "red.bmp")
    img.save(bmp)
    il2, dl = pages("MSComctlLib.ImageList", QRect(540, 330, 40, 40))
    m = made(dl, "Images")
    dl.lists["(ListImages)"].add_files([bmp, bmp])
    assert by_id(m, 229).text() == "2" and by_id(m, 180).count() == 2
    edit(by_id(m, 214), "two")
    dl.ok()
    assert V.value_of(il2, V.prop_def("ImageList", "ImageWidth")) == 16
    p.set_components(["MSComctlLib", "MSComCtl2", "MSComDlg", "MSCommLib", "MSWinsockLib", "TabDlg", "MSFlexGridLib",
                      "MSAdodcLib", "ComCtl3"])
    cb, dl = pages("ComCtl3.CoolBar", QRect(0, 0, 300, 28))   # its three bands; a page written in VB
    m = made(dl, "Bands")
    assert by_id(m, 16412).text() == "1" and not by_id(m, 16391).isEnabled() and not by_id(m, 16409).isEnabled()
    edit(by_id(m, 16406), "First")
    by_id(m, 16390).click()
    assert by_id(m, 16412).text() == "2" and by_id(m, 16409).isEnabled() and by_id(m, 16406).text() == ""
    by_id(m, 16411).click()                     # Insert Band: after the current one
    edit(by_id(m, 16406), "Third")
    assert len(dl.lists["(Bands)"].items) == 4
    dl.ok()
    bands = V.cool_bands(cb)
    assert [b["Caption"] for b in bands] == ["First", "", "Third", ""], bands
    p.set_components(["MSComctlLib", "MSComCtl2", "MSComDlg", "MSCommLib", "MSWinsockLib", "TabDlg", "MSFlexGridLib",
                      "MSAdodcLib", "ComCtl3", "MSDataRepeaterLib"])
    rp, dl = pages("MSDataRepeaterLib.DataRepeater", QRect(200, 200, 200, 120))     # RepeaterBindings
    m = made(dl, "RepeaterBindings")
    assert not by_id(m, 1012).isEnabled() and not by_id(m, 1017).isEnabled()
    by_id(m, 1008).setEditText("Text")
    by_id(m, 1009).setEditText("Name")
    assert by_id(m, 1012).isEnabled()
    by_id(m, 1012).click()
    by_id(m, 1008).setEditText("Caption")
    by_id(m, 1009).setEditText("City")
    edit(by_id(m, 1018), "k")
    by_id(m, 1012).click()
    assert by_id(m, 1010).rowCount() == 2 and by_id(m, 1016).text() == "Repeater&Bindings(2)"
    by_id(m, 1010).selectRow(0)
    by_id(m, 1013).click()
    dl.ok()
    assert V.drep_bindings(rp) == [{"PropertyName": "Caption", "DataField": "City", "Key": "k"}], V.drep_bindings(rp)
    p.set_components(["MSComctlLib", "MSComCtl2", "MSComDlg", "MSCommLib", "MSWinsockLib", "TabDlg", "MSFlexGridLib",
                      "MSAdodcLib", "ComCtl3", "MSDataRepeaterLib", "MSDataGridLib", "MSDBGrid"])
    dg, dl = pages("MSDataGridLib.DataGrid", QRect(8, 200, 240, 120))    # its two blank columns (VB6)
    m = made(dl, "Columns")
    assert [by_id(m, 3018).itemText(i) for i in range(by_id(m, 3018).count())] == ["Column 0", "Column 1"]
    edit(by_id(m, 3019), "Name")
    by_id(m, 3020).setEditText("FName")
    dl.tabs.setCurrentIndex([dl.tabs.tabText(k) for k in range(dl.tabs.count())].index("Layout"))
    m = made(dl, "Layout")
    assert by_id(m, 3027).isChecked() and not by_id(m, 3025).isChecked()
    by_id(m, 3025).setChecked(True)            # Locked
    by_id(m, 3028).setChecked(True)            # WrapText
    assert by_id(m, 3026).isChecked()          # AllowSizing: never set, shown True
    by_id(m, 3026).setChecked(False)           # -> ColumnAllowSizing (VB6 oracle DEV-12/est1)
    pick(by_id(m, 3030), 3)                    # DividerStyle dbgRaised
    edit(by_id(m, 3032), "2000")
    m = made(dl, "Splits")
    by_id(m, 3038).setChecked(False)           # RecordSelectors
    pick(by_id(m, 3041), 3)                    # MarqueeStyle dbgHighlightRow
    m = made(dl, "Format")
    dl.tabs.setCurrentIndex([dl.tabs.tabText(k) for k in range(dl.tabs.count())].index("Format"))
    by_id(m, 3018).setCurrentIndex(1)
    by_id(m, 3006).setCurrentRow(1)            # Number, 2 decimal places, 1000 separator
    dl.dfmt_dec = [wd for wd in m[0][1].parent().findChildren(QLineEdit) if wd.geometry().x() == 225][0]
    edit(dl.dfmt_dec, "2")
    dl.ok()
    cols = V.grid_columns(dg)
    assert cols[0]["Caption"] == "Name" and cols[0]["DataField"] == "FName" and cols[0]["Locked"] and \
        cols[0]["WrapText"] and cols[0]["DividerStyle"] == 3 and cols[0]["AllowSizing"] is False and \
        cols[0]["Width"] == V.grid_col_twips(2000) == 1995.024, cols[0]
    assert cols[1]["AllowSizing"] is None, cols[1]
    assert cols[1]["DataFormat"]["Format"] == "0.00" and cols[1]["DataFormat"]["SubFormatType"] == 1, cols[1]
    sp = V.grid_split(dg)
    assert sp["RecordSelectors"] is False and sp["MarqueeStyle"] == 3 and sp["AllowSizing"] is True, sp
    blk = dg.block("Split0")                   # the order of the VB6 IDE (DEV-12/est1, Form1-ide4.frm)
    assert [x.name for x in blk.items] == ["MarqueeStyle", "RecordSelectors", "Column00", "Column01"], blk.items
    assert [x.name for x in blk.items[2].items] == ["DividerStyle", "ColumnAllowSizing", "Locked", "WrapText",
                                                    "ColumnWidth"], blk.items[2].items
    assert V.value_of(dg, V.prop_def("DataGrid", "RecordSelectors")) is False
    gb, dl = pages("MSDBGrid.DBGrid", QRect(260, 200, 240, 120))           # the OleObjectBlob
    m = made(dl, "Columns")
    edit(by_id(m, 5), "Title")
    m = made(dl, "Layout")
    by_id(m, 16).setChecked(True)               # Locked: the flag 0x2000 of the record 0x425
    by_id(m, 22).setChecked(False)              # Visible: 0x42B
    edit(by_id(m, 23), "1000")                  # 1000 twips: 67 pixels, 1773 HIMETRIC (s_dbgbag2)
    m = made(dl, "Splits")
    by_id(m, 15).setChecked(False)              # AllowRowSizing
    dl.ok()
    from lbvc.project.oleblob import get_columns, get_split, column_records, parse
    blob = V.grid_blob(gb)
    c0 = get_columns(blob)[0]
    assert c0["Caption"] == "Title" and c0["Locked"] and not c0["Visible"] and c0["Width"] == 1773, c0
    rec = column_records(parse(blob)[1].get("Splits")[0].get("_ColumnProps"))[0]
    assert rec[0x425] & 0x2000 and rec[0x42B] == 0, rec
    assert get_split(blob)["AllowRowSizing"] == 0, get_split(blob)
    dl = OcxPagesDialog(w, f, rp)               # the DataRepeater: the Format of a binding
    m = made(dl, "Format")
    assert by_id(m, 3018).itemText(0) == "Caption"
    by_id(m, 3006).setCurrentRow(3)            # Date
    dl.ok()
    assert V.drep_bindings(rp)[0]["DataFormat"]["SubFormatType"] == 3, V.drep_bindings(rp)
    p.set_components(["MSComctlLib", "MSComCtl2", "MSComDlg", "MSCommLib", "MSWinsockLib", "TabDlg", "MSFlexGridLib",
                      "MSAdodcLib", "ComCtl3", "MSDataRepeaterLib", "MSDataGridLib", "MSDBGrid",
                      "MSHierarchicalFlexGridLib"])
    hf, dl = pages("MSHierarchicalFlexGridLib.MSHFlexGrid", QRect(260, 330, 160, 80))   # band 0
    m = made(dl, "Bands")
    assert by_id(m, 229).currentText() == "Band 0 ()" and by_id(m, 230).currentText() == "1 - Flat"
    assert not by_id(m, 227).isEnabled() and not by_id(m, 234).isEnabled()
    pick(by_id(m, 237), 2)                      # TextStyle: Inset
    dl.ok()
    # ---- 2d: MSChart - its tabs in two rows, the pages change its OleObjectBlob (chartblob.ChartEdit)
    p.set_components(["MSComctlLib", "MSComCtl2", "MSComDlg", "MSCommLib", "MSWinsockLib", "TabDlg", "MSFlexGridLib",
                      "MSAdodcLib", "ComCtl3", "MSDataRepeaterLib", "MSDataGridLib", "MSDBGrid",
                      "MSHierarchicalFlexGridLib", "MSChart20Lib"])
    ch, dl = pages("MSChart20Lib.MSChart", QRect(420, 200, 200, 150))
    assert len(dl.row_bars) == 2 and (dl.width(), dl.height()) == (398, 271), (dl.width(), dl.height())
    m = made(dl, "Chart")
    by_id(m, 9321).setChecked(True)             # 3D: 3dBar
    by_id(m, 9398).setChecked(True)             # Show legend
    m = made(dl, "Axis")
    by_id(m, 1300).setCurrentIndex(1)           # Y Axis: a scale of its own, 0 - 50
    by_id(m, 9211).setChecked(False)
    assert by_id(m, 9212).isEnabled()
    edit(by_id(m, 9212), "50")
    pick(by_id(m, 9310), 2)                     # 2pt
    m = made(dl, "Text")
    by_id(m, 9262).setPlainText("Sales")        # a new VtString in the stream (the ids after it: one up)
    by_id(m, 1319).setCurrentIndex(3)           # Y Axis Title
    by_id(m, 9262).setPlainText("Units")
    m = made(dl, "Fonts")
    by_id(m, 5129).setCurrentIndex(1)
    by_id(m, 5129).activated.emit(1)            # Title: Bold
    m = made(dl, "Backdrop")
    pick(by_id(m, 1329), 1)                     # the chart: a single line
    m = made(dl, "Series Color")
    pick(by_id(m, 9121), 3)                     # C1: an edge of 3pt
    dl.ok()
    from lbvc.project import chartblob
    got = dict(chartblob.decode(V._frx_bytes(ch, "OleObjectBlob")))
    for k, v in (("ChartType", 0), ("ShowLegend", True), ("plot.axis(1).valuescale.auto", False),
                 ("plot.axis(1).valuescale.maximum", 50.0), ("plot.axis(1).pen.width", 40.0), ("title.text", "Sales"),
                 ("plot.axis(1).axistitle.text", "Units"), ("title.vtfont.style", 1),
                 ("title.location.visible", True), ("title.vtfont.size", 8.0),
                 ("backdrop.frame.style", 1), ("plot.seriescollection(1).datapoints(-1).edgepen.width", 60.0)):
        assert got.get(k) == v, (k, got.get(k))
    # ---- the decisions after phase 11: BuddyProperty a DISPID, RowHeight of the grids, a new ODBC data source
    tx = f.place_new("VB.TextBox", QRect(8, 300, 60, 20), None)
    ud, dl = pages("MSComCtl2.UpDown", QRect(70, 300, 16, 20))
    V.put(ud, "BuddyControl", tx.name)
    V.put(ud, "SyncBuddy", True)
    w.props.show_object(f.module, f, ud)
    w.props.commit(V.prop_def("UpDown", "BuddyProperty"), "Text")
    assert int(ud.get("BuddyProperty")) == 65547, ud.get("BuddyProperty")      # VB6.OLB: Text of a TextBox
    assert V.value_of(ud, V.prop_def("UpDown", "BuddyProperty")) == "Text"
    dl.close()
    assert V.value_of(dg, V.prop_def("DataGrid", "RowHeight")) == 225.0709        # the .frm: 15 (pixels)
    w.props.show_object(f.module, f, dg)
    w.props.commit(V.prop_def("DataGrid", "RowHeight"), 300)
    assert int(dg.get("RowHeight")) == 20
    w.props.show_object(f.module, f, gb)
    w.props.commit(V.prop_def("DBGrid", "RowHeight"), 300)                        # _RowHeight: the pixels less 2
    from lbvc.project.oleblob import get_prop
    assert get_prop(V.grid_blob(gb), "_RowHeight") == 18
    assert abs(V.value_of(gb, V.prop_def("DBGrid", "RowHeight")) - 299.9055) < 0.001
    from lbstudio.ocxpages import new_dsn_dialog
    ini = os.path.join(d, "odbc.ini")
    assert new_dsn_dialog(None, ini, ("People", "SQLite3", "/tmp/people.db", "")) == "People"
    assert "[People]" in open(ini).read() and "Driver = SQLite3" in open(ini).read()
    dl = OcxPagesDialog(w, f, il2)              # the pictures again, from the control
    items = dl.lists["(ListImages)"].items
    assert len(items) == 2 and items[1]["Key"] == "two" and items[0]["Picture"], items
    dl.close()
    if os.environ.get("LBVC_SHOT"):            # the form as the designer draws it (a look by eye)
        for c, x, y, cw, ch in ((ts, 120, 600, 3000, 1000), (lv, 3300, 600, 3600, 1000)):
            for n, v in (("Left", x), ("Top", y), ("Width", cw), ("Height", ch)):
                V.put(c, n, v)
        V.put(f.root, "ClientWidth", 7200)
        f.build()
        QApplication.processEvents()
        f.grab().save(os.environ["LBVC_SHOT"])
    # ---- the .frm
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Pages.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    blk = frm[frm.index("Begin MSComctlLib.ListView ListView1"):]
    blk = blk[:blk.index("\n   End")]
    for line in ("View            =   3", "LabelEdit       =   1", "GridLines       =   -1  'True"):
        assert line in blk, (line, blk)
    assert "BeginProperty Font" in blk and "Size            =   12" in blk and "Weight          =   700" in blk, blk
    assert ocxpages.data()["pages"]["StdColor"]["title"] == "Color"
    for line in ('TabCaption(1)   =   "Second"', "Orientation     =   1179648", "FontBold        =   -1  'True",
                 "ConnectStringType=   3", 'DataSourceName  =   "MyDSN"'):
        assert line in frm, (line, frm)
    import re

    def block(name):
        b = frm[frm.index(f"Begin {name}"):]
        return b[:b.index("\n   End")].replace("\r", "")
    want = {f"MSComctlLib.TabStrip {ts.name}": [
                "BeginProperty Tabs {1EFB6598-857C-11D1-B16A-00C0F0283628} ", "NumTabs         =   2",
                "BeginProperty Tab1 {1EFB659A-857C-11D1-B16A-00C0F0283628} ", 'Caption         =   "One"',
                'Caption         =   "Two"', 'Key             =   "k2"', "ImageVarType    =   2"],
            f"MSComctlLib.StatusBar {sb.name}": [
                "NumPanels       =   2", "Style           =   5", "Object.Width           =   2000",
                "MinWidth        =   2000", 'Text            =   "Ready"', 'TextSave        =   "Ready"'],
            f"MSComctlLib.Toolbar {tb.name}": [
                "NumButtons      =   2", 'Caption         =   "B1"', "Style           =   5",
                "BeginProperty ButtonMenus {66833FEC-8583-11D1-B16A-00C0F0283628} ", "NumButtonMenus  =   2",
                "BeginProperty ButtonMenu2 {66833FEE-8583-11D1-B16A-00C0F0283628} ", 'Text            =   "M2"'],
            f"MSComctlLib.ListView {lv.name}": [
                "NumItems        =   2", "BeginProperty ColumnHeader(1) {BDD1F052-858B-11D1-B16A-00C0F0283628} ",
                'Text            =   "Name"', "Object.Width           =   2000", "SubItemIndex    =   1",
                "Alignment       =   1"],
            f"MSComctlLib.ImageList {il2.name}": [
                "BeginProperty Images {2C247F25-8591-11D1-B16A-00C0F0283628} ", "NumListImages   =   2",
                'Picture         =   "Form1.frx":', 'Key             =   ""', 'Key             =   "two"']}
    want[f"ComCtl3.CoolBar {cb.name}"] = ["BandCount       =   4", 'Caption1        =   "First"',
                                          'Caption3        =   "Third"']
    want[f"MSDataGridLib.DataGrid {dg.name}"] = [
        "ColumnCount     =   2", 'Caption         =   "Name"', "SplitCount      =   1", "MarqueeStyle    =   3",
        "RecordSelectors =   0   'False", "DividerStyle    =   3", "ColumnAllowSizing=   0   'False",
        "Locked          =   -1  'True", "WrapText        =   -1  'True", "ColumnWidth     =   1995.024",
        'Format          =   "0.00"']
    want[f"MSHierarchicalFlexGridLib.MSHFlexGrid {hf.name}"] = [
        "_NumberOfBands  =   1", "_Band(0).Cols   =   2", "_Band(0).GridLinesBand=   1", "_Band(0).TextStyleBand=   2",
        "_Band(0).TextStyleHeader=   0"]
    for name, lines in want.items():
        b = block(name)
        for line in lines:
            assert line in b, (name, line, b)
    b = block(f"MSComctlLib.Toolbar {tb.name}")
    assert b.index("_Version") < b.index("BeginProperty Buttons"), b
    assert "Object.Width" not in b.split("ButtonMenus")[0] or "Style           =   4" in b, b
    b = block(f"MSComctlLib.StatusBar {sb.name}")
    assert b.index("Object.Width") < b.index("MinWidth") < b.index("TextSave"), b
    p2 = b[b.index("BeginProperty Panel2"):]
    assert p2.index("Text  ") < p2.index("TextSave"), p2
    assert b.split("\n")[1].strip() == "Align           =   2  'Align Bottom", b     # an extender property: first
    t1 = re.search(r'TextSave        =   "([^"]*)"', b).group(1)
    assert re.fullmatch(r"\d{1,2}[:.]\d\d( ?\S+)?", t1), t1                    # the time: no seconds
    done(w)



def t_customize12(d):
    """View > Toolbars > Customize... (phase 12.2, VB6 oracles Claude Enviroment/oracles/12.2): the commands of VB6 by
    category, the Standard toolbar of VB6, the menu of the right button on the bars, the three tabs, a toolbar of the
    user (New, a command dropped on it, Modify Selection, Rename, Delete), Reset, a menu changed, the options, the
    Shortcut Menus, the Button Editor, the pictures of Change Button Image, what is kept"""
    import json
    from lbstudio import cmdbars as C
    from PyQt6.QtCore import QMimeData, QPointF, QEvent, QSize
    from PyQt6.QtGui import QDropEvent, QIcon
    from PyQt6.QtWidgets import QMenu, QToolButton
    settings.S["cmdbars"] = {}
    w = MainWindow()
    w.show()
    cb = w.cmdbars
    reg = cb.reg
    # ---- the commands
    assert reg.cats["File"][:2] == ["File/New Project", "File/Open Project..."], reg.cats["File"][:3]
    assert reg.action("File/New Project") is w.a_new and reg.action("File/Save <File Name>") is w.a_save_file
    assert reg.action("Edit/Undo") is w.a_undo and reg.action("Query/Run") is w.query_menus.q["run"]   # (12.3)
    assert not reg.action("Query/Run").isEnabled()       # (no Query Designer in front)
    assert reg.name("File/Save <File Name>") == "Save <File Name>" and reg.name("menu:Edit") == "Edit"
    assert reg.cats["Built-in Menus"][0] == "menu:File"
    fmt = reg.cats["Format"]
    assert fmt.index("Format/Make Equal|H") < fmt.index("Format/Make Equal|V"), fmt
    assert reg.action("Edit/Comment Block") is not None and not reg.action("Edit/Cut").icon().isNull()
    # ---- the Standard toolbar of VB6 (oracle d4)
    acts = w.tb_standard.actions()
    order = [a for a in (w.a_menu_editor, w.a_open, w.a_save_proj, w.a_cut, w.a_copy, w.a_paste, w.a_find, w.a_undo,
                         w.a_redo, w.a_start, w.a_break, w.a_end, w.a_view_project, w.a_view_props, w.a_view_layout,
                         w.a_objbrowser, w.a_view_toolbox, w.a_data_view, w.a_vcm)]
    assert [acts.index(a) for a in order] == sorted(acts.index(a) for a in order)
    assert [a.text() for a in w.tb_add_form.menu().actions()][:2] == ["Add Form", "Add MDI Form"]
    assert w.tb_add_project.toolTip() == "Add Standard EXE Project"
    # ---- the right button on the bars
    pm = w.createPopupMenu()
    assert [a.text() for a in pm.actions()] == ["Debug", "Edit", "Form Editor", "Standard", "", "&Customize..."]
    assert w.a_customize.text() == "&Customize..." and w.a_customize in w.m_toolbars.actions()
    # ---- the dialog
    dlg = cb.customize()
    dlg.answers = []
    assert [dlg.tabs.tabText(i) for i in range(3)] == ["Tool&bars", "&Commands", "&Options"]
    assert [dlg.bar_list.item(i).text() for i in range(dlg.bar_list.count())] == \
        ["Menu Bar", "Standard", "Edit", "Debug", "Form Editor", "Shortcut Menus"]
    assert dlg.bar_list.item(0).checkState() == Qt.CheckState.Checked
    dlg.bar_list.setCurrentRow(1)
    assert not dlg.b_rename.isEnabled() and not dlg.b_delete.isEnabled() and dlg.b_reset.isEnabled()
    # New...: "Custom 1"
    dlg.answer = None
    assert cb.unique_name() == "Custom 1"
    dlg.answer = "Custom 1"
    dlg.new_bar()
    tb = cb.toolbar("Custom 1")
    assert tb is not None and tb.isVisible() and dlg.current_bar() == "Custom 1"
    assert dlg.b_rename.isEnabled() and dlg.b_delete.isEnabled() and not dlg.b_reset.isEnabled()
    # a command of the Commands list dropped on it (as the mouse would)
    md = QMimeData()
    md.setData(C.MIME, json.dumps({"item": C.item("File/Open Project...")}).encode())
    ev = QDropEvent(QPointF(4, 4), Qt.DropAction.CopyAction, md, Qt.MouseButton.LeftButton,
                    Qt.KeyboardModifier.NoModifier, QEvent.Type.Drop)
    assert cb.filter.eventFilter(tb, ev)        # (Qt gives a drop only during a drag of the mouse)
    assert [it["id"] for it in cb.items("Custom 1")] == ["File/Open Project..."]
    assert w.a_open in tb.actions()
    cb.insert("Custom 1", "bar", 1, C.item("Edit/Cut"))
    # Modify Selection: the name, Text Only (Always), Begin a Group
    cb.select((tb, 1))
    m = dlg.modify_selection()
    texts = [a.text() for a in m.actions() if not a.isSeparator() and a.text()]
    assert texts[:2] == ["&Reset", "&Delete"] and "Change &Button Image" in texts and texts[-1] == "Begin a &Group"
    m.cmdbars_name.setText("Snip")
    m.cmdbars_name.returnPressed.emit()
    cb.modify("Custom 1", "bar", 1, s=1, g=True)
    it = cb.items("Custom 1")[1]
    assert it == {"id": "Edit/Cut", "n": "Snip", "s": 1, "g": True}, it
    p = tb.actions()[-1]
    assert p.text() == "Snip" and p.icon().isNull() and tb.actions()[-2].isSeparator()
    assert tb.widgetForAction(p).toolButtonStyle() == Qt.ToolButtonStyle.ToolButtonTextOnly
    cb.reset_item("Custom 1", "bar", 1)
    assert cb.items("Custom 1")[1] == {"id": "Edit/Cut", "g": True}
    # Change Button Image (our 42 pictures), Copy / Paste Button Image
    m = C.modify_menu(cb, tb, "Custom 1", "bar", 0)
    faces = next(a.menu() for a in m.actions() if a.menu() is not None)
    buttons = faces.cmdbars_faces.findChildren(QToolButton)
    assert len(buttons) == 42 == len(C.DATA["faces"])
    buttons[0].click()
    assert cb.items("Custom 1")[0].get("i")
    # Rename..., the move of an item to an other bar (Ctrl: a copy), off the bars: deleted
    dlg.answer = "Mine"
    dlg.rename_bar()
    assert cb.toolbar("Mine") is tb and "Custom 1" not in cb.bar_names() and dlg.current_bar() == "Mine"
    n_std = len(cb.items("Standard"))
    cb.move(("Mine", "bar", 0), ("Standard", "bar", 0), copy_it=True)
    assert len(cb.items("Standard")) == n_std + 1 and len(cb.items("Mine")) == 2
    cb.move(("Mine", "bar", 1), ("Mine", "bar", 0))
    assert [i["id"] for i in cb.items("Mine")] == ["Edit/Cut", "File/Open Project..."]
    cb.remove("Mine", "bar", 0)
    assert [i["id"] for i in cb.items("Mine")] == ["File/Open Project..."]
    # Reset... of the Standard toolbar (the message of VB6)
    dlg.bar_list.setCurrentRow(1)
    dlg.answers = [True]
    dlg.reset_bar()
    assert dlg.last_message == "Are you sure you want to reset the changes made to the 'Standard' toolbar?"
    assert len(cb.items("Standard")) == n_std and "Standard" not in cb.state()["bars"]
    # a menu changed: Open Project first in File; its Reset (Menu Bar)
    cb.move(("menu:File", "menu", 1), ("menu:File", "menu", 0))
    w.file_menu_test = next(a.menu() for a in w.menuBar().actions() if a.text() == "&File")
    w.file_menu_test.aboutToShow.emit()
    first = [a for a in w.file_menu_test.actions() if not a.isSeparator()][:2]
    assert first == [w.a_open, w.a_new], [a.text() for a in first]
    dlg.bar_list.setCurrentRow(0)
    dlg.answers = [True]
    dlg.reset_bar()
    first = [a for a in w.file_menu_test.actions() if not a.isSeparator()][:2]
    assert first == [w.a_new, w.a_open], [a.text() for a in first]
    # the Commands tab: the categories, the commands with their pictures, Description
    dlg.tabs.setCurrentIndex(1)
    assert [dlg.cat_list.item(i).text() for i in range(dlg.cat_list.count())] == C.DATA["categories"]
    dlg.cat_list.setCurrentRow(1)
    names = [dlg.cmd_list.item(i).text() for i in range(dlg.cmd_list.count())]
    assert names[:5] == ["Undo", "Redo", "Cut", "Copy", "Paste"], names[:6]
    dlg.cmd_list.setCurrentRow(2)
    assert dlg.description()
    # the Options tab
    assert not dlg.c_large.isChecked() and dlg.c_tips.isChecked() and not dlg.c_keys.isChecked()
    assert dlg.anim.currentText() == "(None)" and [dlg.anim.itemText(i) for i in range(4)] == \
        ["(None)", "Random", "Unfold", "Slide"]
    dlg.c_large.setChecked(True)
    assert w.tb_standard.iconSize() == QSize(32, 32)
    dlg.c_large.setChecked(False)
    dlg.c_keys.setChecked(True)
    assert cb.tip_text(w.a_open) == "Open Project (Ctrl+O)", cb.tip_text(w.a_open)
    dlg.c_tips.setChecked(False)
    assert cb.tip_text(w.a_open) is None and not dlg.c_keys.isEnabled()
    dlg.c_tips.setChecked(True)
    dlg.c_keys.setChecked(False)
    # the Shortcut Menus toolbar: Forms, Code Windows, Misc (customize mode only)
    sb = cb.shortcut_bar
    assert [b.text() for b in sb.findChildren(QToolButton) if b.text()] == ["Forms", "Code Windows", "Misc"]
    cm = cb.short_menus["short:Controls"]
    assert [a.text() for a in cm.actions() if not a.isSeparator()][:4] == ["Cut", "Copy", "Paste", "Delete"]
    cb.remove("short:Controls", "menu", 2)              # Paste taken away: the menu of a control has none
    menu = QMenu()
    for t in ("Cu&t", "&Copy", "&Paste", "&Delete"):
        menu.addAction(t)
    cb.shortcut("Controls", menu)
    assert [a.text() for a in menu.actions() if not a.isSeparator()] == ["Cu&t", "&Copy", "&Delete"]
    # Delete (the message of VB6), the dialog closed: the Shortcut Menus toolbar goes
    dlg.tabs.setCurrentIndex(0)
    dlg.bar_list.setCurrentRow(dlg.bar_list.count() - 1)
    assert dlg.current_bar() == "Mine"
    dlg.answers = [True]
    dlg.delete_bar()
    assert dlg.last_message == "Are you sure you want to delete the 'Mine' toolbar?" and "Mine" not in cb.bar_names()
    dlg.answer = "Kept"
    dlg.new_bar()
    cb.insert("Kept", "bar", 0, C.item("Edit/Copy"))
    dlg.close()
    app.processEvents()
    assert cb.customizing is None and not sb.isVisible()
    # the Button Editor
    be = C.ButtonEditor(w, QIcon())
    assert not be.moves["up"].isEnabled()
    be.set_pixel(3, 3, "#FF0000")
    assert be.moves["up"].isEnabled() and be.moves["left"].isEnabled()
    be.shift(-1, 0)
    assert be.pixels[3][2] == "#FF0000" and be.pixels[3][3] is None
    ic = C.icon64(C.png64(be.icon()))
    assert ic.pixmap(16, 16).toImage().pixelColor(2, 3).red() == 255
    be.clear()
    assert be.bounds() is None
    # kept: a new IDE has the toolbar of the user, its command, the shortcut menu changed
    w.close()
    w2 = MainWindow()
    cb2 = w2.cmdbars
    assert "Kept" in cb2.bar_names() and [i["id"] for i in cb2.items("Kept")] == ["Edit/Copy"]
    assert w2.a_copy in cb2.toolbar("Kept").actions()
    assert "short:Controls" in cb2.state()["shortcut"]
    settings.S["cmdbars"] = {}
    w2.close()

MAKE_QD = """Sub MakeQd()
    Dim e As Object, db As Object, p As String, rel As Object, f As Object
    p = App.Path & "\\qd.mdb"
    If Dir(p) <> "" Then Exit Sub
    Set e = CreateObject("DAO.DBEngine.36")
    Set db = e.CreateDatabase(p, ";LANGID=0x0409;CP=1252;COUNTRY=0", 64)
    db.Execute "CREATE TABLE Customers (CustID TEXT(5) CONSTRAINT PrimaryKey PRIMARY KEY, Name TEXT(30), City TEXT(15))"
    db.Execute "INSERT INTO Customers VALUES ('ALFKI', 'Alfreds', 'Berlin')"
    db.Execute "INSERT INTO Customers VALUES ('AROUT', 'Around the Horn', 'London')"
    db.Execute "INSERT INTO Customers VALUES ('BSBEV', 'Bs Beverages', 'London')"
    db.Execute "CREATE TABLE Orders (OrderID LONG CONSTRAINT PrimaryKey PRIMARY KEY, CustID TEXT(5), Freight CURRENCY)"
    db.Execute "INSERT INTO Orders VALUES (10, 'ALFKI', 100.5)"
    db.Execute "INSERT INTO Orders VALUES (11, 'AROUT', 20)"
    db.Execute "INSERT INTO Orders VALUES (12, 'AROUT', 7.25)"
    Set rel = db.CreateRelation("CustomersOrders", "Customers", "Orders")
    Set f = rel.CreateField("CustID")
    f.ForeignName = "CustID"
    rel.Fields.Append f
    db.Relations.Append rel
    db.CreateQueryDef "CustNames", "SELECT Name FROM Customers"
    db.CreateQueryDef "ByCity", "PARAMETERS [Which] Text; SELECT * FROM Customers WHERE City = [Which]"
    db.Close
End Sub
"""


def _qd_db(w, d):
    """a project whose Sub Main makes qd.mdb (Customers, Orders, a relation, a view and a parameter query)"""
    p = w.project
    w.add_module("Module")
    code(w, p.module("Module1"), MAKE_QD + "\nSub Main()\n    MakeQd\nEnd Sub\n")
    p.vbp.set("Startup", "Sub Main", quote=True)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Qd.vbp"))
    assert w.save_project_as()
    w.run_start()
    wait(w)
    db = os.path.join(d, "qd.mdb")
    assert os.path.isfile(db), "qd.mdb"
    return db


def t_dataview12(d):
    """the Data View (phase 12.3, VB6 oracles Claude Enviroment/oracles/12.3 dv*): View > Data View Window, a Data
    Link (Data Link Properties), its Tables / Views / Stored Procedures and the columns, Show System Objects, the
    context menus, Open -> Run Table (rows changed and added), Rename / Remove, the connections of a DataEnvironment"""
    from lbstudio import dbinfo, dataview as DV
    from lbstudio.datalink import DataLinkDialog, parse, PROVIDERS
    from lbstudio.querydesign import QueryDesigner
    settings.S["data_links"] = []
    w = MainWindow()
    w.show()
    db = _qd_db(w, d)
    cs = f"Provider=Microsoft.Jet.OLEDB.4.0;Data Source={db};Persist Security Info=False"
    # ---- Data Link Properties
    dl = DataLinkDialog(w, cs, d)
    dl.quiet = True
    assert [dl.tabs.tabText(i) for i in range(dl.tabs.count())] == ["Provider", "Connection", "Advanced", "All"]
    assert dl.provider() == "Microsoft.Jet.OLEDB.4.0" and dl.db.text() == db and dl.user.text() == "Admin"
    assert dl.connect_string() == cs, dl.connect_string()
    assert dl.test() and dl.last_test == (True, "Test connection succeeded.")
    dl.db.setText(os.path.join(d, "none.mdb"))
    assert not dl.test() and dl.last_test[1].startswith("Test connection failed")
    dl.db.setText(db)
    dl.tabs.setCurrentIndex(3)
    assert [dl.all.item(r, 0).text() for r in range(dl.all.rowCount())] == ["Provider", "Data Source",
                                                                            "Persist Security Info"]
    # (Jet with the ISAM of a folder, phase 28: Extended Properties kept, the connection tested)
    isd = os.path.join(d, "dl_dbf"); os.makedirs(isd, exist_ok=True)
    ics = f"Provider=Microsoft.Jet.OLEDB.4.0;Data Source={isd};Extended Properties=dBASE IV;Persist Security Info=False"
    dl2 = DataLinkDialog(w, ics, d)
    dl2.quiet = True
    assert dl2.connect_string() == ics, dl2.connect_string()
    assert dl2.test() and dl2.last_test == (True, "Test connection succeeded."), dl2.last_test
    dl2.close()
    dl.providers.setCurrentRow(1 + [k for k, _ in PROVIDERS].index("MSDASQL.1"))
    assert dl.conn.currentIndex() == 1
    dl.rb_cs.setChecked(True)
    dl.cs.setText("DSN=Nowhere")
    assert parse(dl.connect_string())[:3] == [("Provider", "MSDASQL.1"), ("Persist Security Info", "False"),
                                              ("Extended Properties", "DSN=Nowhere")], dl.connect_string()
    # ---- View > Data View Window (on the Standard toolbar too)
    assert w.a_data_view is w.a_view_dataview and w.a_data_view.isEnabled()
    dv = w.show_data_view()
    dv.quiet = True
    assert w.dock_dataview.isVisible() and w.dock_dataview.windowTitle() == "Data View"
    assert [a.text() for a in dv.toolbar.actions()] == ["Refresh", "Add a Data Link", "Add a Data Environment"]
    t = dv.tree
    assert [t.topLevelItem(i).text(0) for i in range(2)] == ["Data Links", "Data Environment Connections"]
    assert dv.add_link(answer=cs) == "DataLink1" and settings.S["data_links"] == [{"name": "DataLink1", "connect": cs}]
    link = dv.find(DV.KIND_LINK, "DataLink1")
    link.setExpanded(True)
    # (Database Diagrams: the Visual Database Tools of phase 32 for Jet too)
    assert [link.child(i).text(0) for i in range(link.childCount())] == ["Database Diagrams", "Tables", "Views",
                                                                        "Stored Procedures"]
    tables, views, procs = (link.child(i) for i in range(1, 4))
    for f in (tables, views, procs):
        f.setExpanded(True)
    kids = lambda it: [it.child(i).text(0) for i in range(it.childCount())]
    assert kids(tables) == ["Customers", "Orders"], kids(tables)
    # (VB6's Data View on Windows 7 with this database: the view under Views only, the parameter query under Stored
    # Procedures - VB-TESTS/DEV-64B w7/dv; the Windows build had listed the view as a procedure too: lbdbinfo's CR LF)
    assert kids(views) == ["CustNames"] and kids(procs) == ["ByCity"], (kids(views), kids(procs))
    assert dbinfo.parse_ado_sql("C\tname\t202\r\nC\ttype\t3\r\nR\tCustNames\t0\r\nR\tA\\rB\t5\r\n") == \
        ([("name", 202), ("type", 3)], [["CustNames", "0"], ["A\rB", "5"]], False)
    cust = tables.child(0)
    cust.setExpanded(True)
    assert kids(cust) == ["CustID", "Name", "City"], kids(cust)
    # ---- the context menus (VB6 dv*)
    def texts(it):
        m = dv.context_menu(t.visualItemRect(it).center() if it is not None else t.rect().bottomLeft())
        return [a.text().replace("&", "") for a in m.actions() if not a.isSeparator()]
    assert texts(link) == ["Rename", "Remove", "Modify...", "Refresh", "Dockable", "Hide", "Add a Data Link...",
                           "Show System Objects", "Properties..."], texts(link)
    assert texts(tables) == ["New Table...", "Refresh", "Dockable", "Hide", "Show System Objects"], texts(tables)
    assert texts(cust) == ["New Table...", "Open", "Design", "Delete", "Refresh", "Dockable", "Hide",
                           "Properties..."], texts(cust)
    assert texts(t.topLevelItem(0)) == ["Refresh", "Dockable", "Hide", "Add a Data Link..."]
    dv.toggle_system(tables)
    assert "MSysObjects" in kids(tables) and "Customers" in kids(tables), kids(tables)
    dv.toggle_system(tables)
    assert kids(tables) == ["Customers", "Orders"]
    cust = tables.child(0)                      # (the folder was read again)
    dv.properties(cust)
    assert dv.last_dialog.windowTitle() == "Customers Properties"
    # ---- Open: Run Table
    q = dv.open_item(cust)
    assert isinstance(q, QueryDesigner) and w.current_query() is q
    assert w.mdi.activeSubWindow().windowTitle() == "Run Table: Customers"
    assert [k for k in ("diagram", "grid", "sql", "results") if q.pane_shown(k)] == ["results"]
    assert q.sql.toPlainText() == "SELECT *\nFROM Customers", q.sql.toPlainText()
    r = q.results
    assert [r.horizontalHeaderItem(j).text() for j in range(r.columnCount())] == ["CustID", "Name", "City"]
    assert r.rowCount() == 4 and r.item(1, 1).text() == "Around the Horn"     # (3 rows and the new one)
    assert q.result_table == "Customers" and q.result_keys == ["CustID"]
    q.quiet = True
    r.setCurrentCell(1, 2)
    r.item(1, 2).setText("Paris")               # a value changed: UPDATE ... WHERE CustID = 'AROUT'
    _c, rows, _m = dbinfo.ado_query(cs, "SELECT City FROM Customers WHERE CustID = 'AROUT'")
    assert rows == [["Paris"]], rows
    r.setCurrentCell(3, 0)                      # the new row
    r.item(3, 0).setText("WOLZA")
    r.item(3, 1).setText("Wolski")
    r.setCurrentCell(0, 0)                      # (left: INSERT)
    _c, rows, _m = dbinfo.ado_query(cs, "SELECT Name, City FROM Customers WHERE CustID = 'WOLZA'")
    assert rows == [["Wolski", None]], rows
    assert r.rowCount() == 5
    # (the Query menu acts on the window in front)
    w.query_menus.update()
    assert w.query_menus.q["run"].isEnabled() and w.query_menus.v["zoom"].isVisible()
    w.mdi.activeSubWindow().close()
    w.query_menus.update()
    assert not w.query_menus.q["run"].isEnabled()
    # ---- Rename, Remove
    link.setText(0, "Northwind")
    assert settings.S["data_links"][0]["name"] == "Northwind"
    # ---- the connections of a DataEnvironment
    w.add_module("DataEnvironment")
    de = w.design_windows[w.project.module("DataEnvironment1")].widget()
    de.cpage.show_conn(de.model.conns[0])
    de.cpage.cs.setText(cs)
    de.cpage.apply()
    dv.refresh()
    des = t.topLevelItem(1)
    assert kids(des) == ["Connection1"], kids(des)
    des.child(0).setExpanded(True)
    assert kids(des.child(0)) == ["Database Diagrams", "Tables", "Views", "Stored Procedures"]
    dv.remove(dv.find(DV.KIND_LINK, "Northwind"))
    assert settings.S["data_links"] == [] and kids(t.topLevelItem(0)) == []



def t_visdata12(d):
    """the Visual Data Manager (phase 12.4, VB6 oracles Claude Enviroment/oracles/12.4, the runtime's DAO through
    lbdbinfo -server): Add-Ins > Visual Data Manager..., its menus, a new database, Table Structure (Add Field / Add
    Index / Build the Table, Remove Field), the Database Window (tables, fields, indexes, properties), the SQL
    Statement window (an action query, a query that returns rows, Save), a record form (AddNew / Update / Find /
    Delete), the Query Builder (the SQL as VISDATA builds it, Save), Global Replace, Copy Structure, Import/Export
    (Access to Access with Jet SQL), Attachments (a linked table), Errors, transactions, the Data Form Designer (a
    form of the project), the ISAMs (Jet's message), Groups/Users and SYSTEM.MD? of a workgroup (phase 39)"""
    from lbstudio.visdata import core as C
    from lbstudio.visdata.tblstru import FieldSpec, IndexSpec
    from lbstudio.visdata import querybld as QB
    from lbstudio.visdata.dialogs import (GlobalReplaceDialog, CopyStructureDialog, ImportExportDialog,
                                          AttachmentsWindow, ErrorsWindow)
    from lbstudio.visdata.dfd import DataFormDesigner, form_text
    old_ini = os.environ.get("ODBCINI")
    os.environ["ODBCINI"] = os.path.join(d, "odbc.ini")    # (Register: the data sources of the user, here)
    w = MainWindow()
    w.show()
    vd = w.visual_data_manager()
    assert vd is w.visual_data_manager() and vd.windowTitle() == "VisData"
    vd.quiet = True
    menus = [a.text() for a in vd.menuBar().actions()]
    assert menus == ["&File", "&Utility", "&Window", "&Help"], menus
    assert not vd.a_close.isEnabled() and not vd.m_util.menuAction().isEnabled()
    # ---- File > New... > Microsoft Access > Version 7.0 MDB
    db1 = os.path.join(d, "vd1.mdb")
    vd.answers = [db1]
    assert vd.new_mdb(70) and vd.s.db is not None and vd.windowTitle() == "VisData:" + db1
    assert vd.a_close.isEnabled() and vd.dbwin is not None and vd.sqlwin is not None
    # ---- Table Structure: a new table
    ts = vd.dbwin.do_new_table()
    assert ts.windowTitle() == "Table Structure" and ts.b_build.isVisibleTo(ts)
    ts.name.setText("People")
    for spec in (FieldSpec("ID", 4, 4, 1 | 16), FieldSpec("Name", 10, 30, 2, True), FieldSpec("Age", 3, 2, 1),
                 FieldSpec("Born", 8, 8, 1), FieldSpec("Gone", 10, 5, 2)):
        assert ts.add_field(spec)
    vd.answers = [True]
    ts.lst_fields.setCurrentRow(4)
    ts.remove_field()
    assert vd.messages[-1] == "Remove Field?" and [f.name for f in ts.fields] == ["ID", "Name", "Age", "Born"]
    assert ts.add_index(IndexSpec("PrimaryKey", "+ID", True, True)) and ts.add_index(IndexSpec("idxName", "-Name"))
    assert ts.build(), vd.messages
    td = vd.s.db.get("TableDefs", "People")
    assert [(f.get("Name"), f.get("Type"), f.get("Size")) for f in td.each("Fields")] == [
        ("ID", 4, 4), ("Name", 10, 30), ("Age", 3, 2), ("Born", 8, 8)]
    assert td.get("Fields", "ID").get("Attributes") & 16 and td.get("Fields", "Name").get("Required")
    from lbstudio.visdata.dialogs import ix_fields
    got = sorted((x.get("Name"), ix_fields(x), x.get("Primary")) for x in td.each("Indexes"))
    assert got == [("PrimaryKey", "+ID", True), ("idxName", "-Name", False)], got
    tops = [vd.dbwin.tree.topLevelItem(i).text(0) for i in range(vd.dbwin.tree.topLevelItemCount())]
    assert tops == ["Properties", "People"], tops
    # Design...: the structure of the table
    from lbstudio.visdata.tblstru import TableStructure
    ts2 = TableStructure(vd, "People")
    assert [f.name for f in ts2.fields] == ["ID", "Name", "Age", "Born"] and ts2.b_print.isVisibleTo(ts2)
    assert "PrimaryKey" in ts2.print_structure()
    # ---- the SQL Statement window
    vd.sqlwin.text.setPlainText("INSERT INTO People (Name, Age, Born) VALUES ('Ann', 31, #1993-02-03#)")
    vd.answers = [False]                        # (not a pass-through query)
    vd.sqlwin.execute()
    for n, a in (("Bob", 45), ("Cid", 12)):
        vd.s.db.call("Execute", f"INSERT INTO People (Name, Age) VALUES ('{n}', {a})")
    vd.sqlwin.text.setPlainText("SELECT * FROM People ORDER BY ID")
    vd.answers = [False]
    f = vd.sqlwin.execute()
    assert f is not None and f.windowTitle() == "SELECT * FROM People ORDER BY ID" and f.nrows == 3
    # a record form: Add / Update, Find, Delete
    f.add()
    f.edits[1].setText("Dee"); f.dirty.add(1)
    f.edits[2].setText("50"); f.dirty.add(2)
    f.update()
    assert vd.s.db.call("OpenRecordset", "SELECT Count(*) FROM People").get("Fields", 0).get("Value") == 4
    vd.answers = [(1, "=", "Bob")]
    f.find()
    assert f.rs.get("Fields", "Name").get("Value") == "Bob"
    vd.answers = [True]
    f.delete()
    assert vd.messages[-1] == "Delete Current Record?"
    assert vd.s.db.call("OpenRecordset", "SELECT Count(*) FROM People WHERE Name = 'Bob'").get("Fields", 0).get("Value") == 0
    f.close_form()
    # Save: a QueryDef
    vd.sqlwin.text.setPlainText("SELECT Name FROM People WHERE Age > 20")
    vd.answers = ["Adults", False]
    assert vd.sqlwin.save() == "Adults"
    assert vd.s.db.get("QueryDefs", "Adults").get("SQL").startswith("SELECT Name")
    # ---- the Query Builder: the SQL as VISDATA builds it
    assert QB.build_where("a = 1\r\nAnd b = 2") == " Where (a = 1 ) And (b = 2 )"
    qb = vd.query_builder()
    qb.tables.item(0).setSelected(True)
    qb.tables_changed()
    assert qb.field.count() == 4 and qb.group.itemText(0) == "(none)"
    qb.field.setCurrentText("People.Age")
    qb.operator.setCurrentText(">")
    qb.value.setEditText("20")
    qb.into_criteria("And ")
    assert qb.criteria.toPlainText() == "People.Age > 20"
    qb.order.setCurrentText("People.Name")
    sql = qb.run("show")
    assert sql == "Select People.* From People Where (People.Age > 20 ) Order By People.Name", sql
    vd.answers = ["OverTwenty"]
    qb.run("save")
    assert vd.s.db.get("QueryDefs", "OverTwenty").get("SQL").startswith("Select People.*")
    qb.close_window()
    # ---- Global Replace
    gr = vd.global_replace()
    gr.tables.setCurrentRow([gr.tables.item(i).text() for i in range(gr.tables.count())].index("People"))
    names = [gr.fields.item(i).text() for i in range(gr.fields.count())]
    assert names == ["Age", "Born", "ID", "Name"], names   # (sorted, as REPLACE.FRM: vb_repl.png)
    gr.fields.setCurrentRow(names.index("Age"))
    gr.replace.setText("99")
    gr.criteria.setText("Name = 'Cid'")
    assert gr.ok()
    assert vd.s.db.call("OpenRecordset", "SELECT Age FROM People WHERE Name = 'Cid'").get("Fields", 0).get("Value") == 99
    # ---- Copy Structure (with the data) within the database
    cs = CopyStructureDialog(vd, "People")
    cs.c_data.setChecked(True)
    cs.c_indexes.setChecked(True)
    vd.answers = ["People2"]
    cs.ok()
    assert "People: Copy of Structure was Successful!" in vd.messages
    assert vd.s.db.call("OpenRecordset", "SELECT Count(*) FROM People2").get("Fields", 0).get("Value") == 3
    # ---- Import/Export: Access to Access (Jet SQL: SELECT INTO [;database=...])
    db2 = os.path.join(d, "vd2.mdb")
    other = vd.s.dbe.call("CreateDatabase", db2, ";LANGID=0x0409;CP=1252;COUNTRY=0")
    other.call("Close")
    ie = ImportExportDialog(vd)
    vd.answers = [0, db2, "Exported"]            # Access MDB, the file, the name there
    ie.lst.item([ie.lst.item(i).text() for i in range(ie.lst.count())].index("People")).setSelected(True)
    ie.export_tables()
    assert "Successfully Exported: 'People'" in vd.messages, vd.messages[-3:]
    o2 = vd.s.ws.call("OpenDatabase", db2)
    assert o2.call("OpenRecordset", "SELECT Count(*) FROM Exported").get("Fields", 0).get("Value") == 3
    assert [x.get("Name") for x in o2.get("TableDefs", "Exported").each("Indexes")] == ["idxName", "PrimaryKey"]
    o2.call("Close")
    vd.answers = [0, db2, "Exported"]            # Import: Access MDB, the file, the table
    assert ie.import_()
    assert "Successfully Imported:'Exported'." in vd.messages, vd.messages[-3:]
    # ---- Attachments: a table of the other database linked
    at = vd.attachments()
    assert at.add_attachment("LinkedPeople", db2, "Access MDB", "Exported")
    assert vd.s.db.get("TableDefs", "LinkedPeople").get("Attributes") & C.dbAttachedTable
    assert at.lst.count() == 1 and at.lst.item(0).text().startswith("LinkedPeople")
    assert at.refresh_link(at.lst.item(0).text())
    vd.refresh_tables()
    tops = [vd.dbwin.tree.topLevelItem(i).text(0) for i in range(vd.dbwin.tree.topLevelItemCount())]
    assert "LinkedPeople" in tops and "Exported" in tops, tops
    # ---- Errors: an error of Jet, the Errors collection offered
    vd.sqlwin.text.setPlainText("SELECT * FROM NoTable")
    vd.answers = [False, False]
    vd.sqlwin.execute()
    assert any("3078" in m for m in vd.messages[-2:]), vd.messages[-2:]
    ew = vd.show_errors()
    assert isinstance(ew, ErrorsWindow) and ew.lst.item(0).text().startswith("3078\tDAO.Database\t")
    # ---- transactions
    vd.begin_trans()
    vd.s.db.call("Execute", "DELETE FROM People2")
    vd.s.changed = True
    vd.answers = [True]                          # Rollback? (Rollback all changes)
    vd.rollback()
    assert vd.s.db.call("OpenRecordset", "SELECT Count(*) FROM People2").get("Fields", 0).get("Value") == 3
    # ---- the Data Form Designer: a form of the project
    text = form_text("frmPeople", "People", [("ID", 4, 4), ("Name", 10, 30), ("Born", 8, 8)], db1, "", "People")
    assert "Begin VB.Data Data1 " in text and 'DataField       =   "Name"' in text and "MaxLength       =   30" in text
    # as VB6 saves it (oracle 12.4/dfd-frmPubs.frm): the controls with a window, the newest first, then the labels
    assert text.index("cmdClose") < text.index("Data1 ") < text.index("txtFields") < text.index("lblLabels")
    assert "DefaultType     =   2  'UseODBC" in text and "ClientWidth     =   5400" in text
    assert "    Case vbDataActionBookmark" in text and "  Screen.MousePointer = vbHourglass" in text
    dfd = vd.data_form_designer()
    dfd.name.setText("People")
    dfd.source.setEditText("People")
    dfd.load_fields()
    dfd.move_fields(1)
    assert dfd.sel.count() == 4
    assert dfd.build() is not None and w.project.module("frmPeople") is not None
    # ---- the windows as VB6 lays them out (oracles 12.4/vb_*.png): a Table form, Find, Seek, Add Index
    from lbstudio.visdata import dbwindow
    from lbstudio.visdata.recforms import FindDialog, SeekDialog
    from lbstudio.visdata.tblstru import AddIndexDialog
    vd.prefs["rstype"], vd.prefs["formtype"] = C.RS_TABLE, C.FORM_NODATACTL
    tf = dbwindow.open_table(vd, "People")
    items = [tf.indexes.itemText(i) for i in range(tf.indexes.count())]
    assert "PrimaryKey:+ID:Unique:Primary" in items and "idxName:-Name:Non-Unique" in items, items
    tf.close_form()
    vd.prefs["rstype"] = C.RS_DYNASET
    fd = FindDialog(vd, ["ID", "Name"])
    assert fd.windowTitle() == "Find Record" and not fd.b_ok.isEnabled()
    fd.expr.setText("x")
    fd.how[2].setChecked(True)
    assert fd.b_ok.isEnabled() and fd.values() == (0, "=", "x", "FindPrevious")
    sd = SeekDialog(vd)
    assert sd.windowTitle() == "Seek Parameters" and sd.values() == ("=", "") and not sd.b_ok.isEnabled()
    ts3 = TableStructure(vd, "People")
    assert ts3.f_name.isReadOnly() and not ts3.f_type.isEnabled() and not ts3.i_primary.isEnabled()
    ai = AddIndexDialog(ts3, vd, [f.name for f in ts3.fields])
    assert ai.windowTitle() == "Add Index to People"
    ai.pick(ai.avail.item(0))
    ai.pick(ai.avail.item(1))
    assert ai.indexed.toPlainText() == "Age;Born"                 # (sorted, no +: ADDINDEX.FRM)
    # ---- ODBC Logon > Register: DBEngine.RegisterDatabase (VB6 d_dao7)
    assert not vd.register_dsn("", "SQLite3 ODBC Driver") and vd.messages[-1] == "Please enter a DSN!"
    assert not vd.register_dsn("LBVD12", "") and vd.messages[-1] == "Please select a Driver!"
    from lbstudio.ocxpages import odbc_drivers
    if "SQLite3 ODBC Driver" in odbc_drivers():
        assert vd.register_dsn("LBVD12", "SQLite3 ODBC Driver")
        assert "[LBVD12]" in open(os.environ["ODBCINI"]).read()
    # ---- the ISAMs of phase 28, by DAO 3.5 as VB6's VisData opens them (Jet 3.5): Open DataBase > Dbase > IV (a folder:
    # the file picked, its folder), FoxPro, New > Paradox > 5.0 (the folder typed), Btrieve: Jet's 3170; the security of
    # Jet: a message
    isd = os.path.join(d, "isam_dbf"); os.makedirs(isd, exist_ok=True)
    vd.answers = [isd + "/x.dbf"]
    assert vd.open_local(C.DBASE4) and vd.s.dbname == isd and vd.s.datatype == C.DBASE4
    vd.s.db.call("Execute", "CREATE TABLE People (ID LONG, Name TEXT(20))")
    vd.s.db.call("Execute", "INSERT INTO People VALUES (1, 'Alpha')")
    vd.refresh_tables()
    tops = [vd.dbwin.tree.topLevelItem(i).text(0) for i in range(vd.dbwin.tree.topLevelItemCount())]
    assert "People" in tops and os.path.exists(os.path.join(isd, "PEOPLE.DBF")), tops   # (Jet 3.5's names)
    # FoxPro: Jet 3.5's ISAM, as VB6's VisData (DAO 3.5) has it
    fxd = os.path.join(d, "isam_fox"); os.makedirs(fxd, exist_ok=True)
    vd.answers = [fxd + "/x.dbf"]
    assert vd.open_local(C.FOX26) and vd.s.datatype == C.FOX26
    vd.s.db.call("Execute", "CREATE TABLE Parts (ID LONG, Name TEXT(20))")
    vd.refresh_tables()
    tops = [vd.dbwin.tree.topLevelItem(i).text(0) for i in range(vd.dbwin.tree.topLevelItemCount())]
    assert "Parts" in tops and os.path.exists(os.path.join(fxd, "PARTS.DBF")), (tops, os.listdir(fxd))
    pxd = os.path.join(d, "isam_pdx"); os.makedirs(pxd, exist_ok=True)
    vd.answers = [pxd]
    assert vd.new_isam(C.PDOX5) and vd.s.datatype == C.PDOX5
    vd.s.db.call("Execute", "CREATE TABLE Items (ID LONG, Name TEXT(10))")
    vd.refresh_tables()
    tops = [vd.dbwin.tree.topLevelItem(i).text(0) for i in range(vd.dbwin.tree.topLevelItemCount())]
    assert "Items" in tops and os.path.exists(os.path.join(pxd, "Items.DB")), tops
    n = len(vd.messages)
    vd.answers = [d + "/x.ddf"]
    assert not vd.open_local(C.BTRIEVE)
    assert any("3170" in m and "Couldn't find installable ISAM." in m for m in vd.messages[n:]), vd.messages[n:]
    vd.groups_users()
    assert "No Users found, try 'Utility/System MD?'!" in vd.messages[-1], vd.messages[-1:]
    # ---- Groups/Users of a workgroup (phase 39): SYSTEM.MD? and a secured database of Jet (tests/db/d_sec39)
    assert vd.close_db()
    sd = os.path.join(ROOT, "tests", "db", "d_sec39")
    wd = tempfile.mkdtemp(prefix="lbsec")
    for f in ("fx.mdw", "fx.mdb"):
        shutil.copy(os.path.join(sd, f), os.path.join(wd, f))
        os.chmod(os.path.join(wd, f), 0o644)
    vd.answers = [os.path.join(wd, "fx.mdw")]
    assert vd.system_md() and vd.s.username() == "admin"
    assert vd.open_db(os.path.join(wd, "fx.mdb")) is not False and vd.s.db is not None
    g = vd.groups_users()
    assert "A" in g.user_names() and "B" in g.user_names() and "Admins" in g.group_names(), g.user_names()
    assert g.perms("T1", "B") == 20 and g.perms("T2", "B") == 0 and g.owner_of("T1") == "A"
    g.new_user("Z9", "1234", "")
    assert "Z9" in g.user_names() and g.groups_of("Z9") == ["Users"], g.groups_of("Z9")
    g.new_group("GZ", "4321")
    g.add_member("Z9", "GZ")
    assert g.groups_of("Z9") == ["Users", "GZ"], g.groups_of("Z9")
    g.remove_member("Z9", "GZ")
    assert g.groups_of("Z9") == ["Users"]
    g.set_perms("T2", "Z9", 20)
    assert g.perms("T2", "Z9") == 20
    g.set_owner("T2", "B")
    assert g.owner_of("T2") == "B"
    g.delete_user("Z9")
    g.delete_group("GZ")
    assert "Z9" not in g.user_names() and "GZ" not in g.group_names()
    # ---- Utility > Workgroup Administrator (phase 52): a new workgroup file as Jet 4 makes it (ADOX), joined
    nw = os.path.join(wd, "new52.mdw")
    vd.answers = [nw]
    wa = vd.workgroup_admin()
    assert wa.ui_create() and os.path.exists(nw) and vd.s.systemdb == nw and vd.s.username() == "admin"
    assert wa.current.text() == "Workgroup: " + nw and vd.prefs["systemdb"] == nw
    assert vd.close_db()
    g = vd.groups_users()
    assert g.group_names() == ["Admins", "Users"] and g.user_names() == ["admin", "Creator", "Engine"], \
        (g.group_names(), g.user_names())
    assert g.groups_of("admin") == ["Admins", "Users"], g.groups_of("admin")
    g.new_user("W52", "5252", "")
    assert "W52" in g.user_names() and g.groups_of("W52") == ["Users"]
    n = len(vd.messages)
    vd.answers = [nw]
    assert not wa.ui_create() and any("Database already exists." in m and "-2147217897" in m for m in vd.messages[n:]), \
        vd.messages[n:]
    vd.answers = [os.path.join(wd, "nofolder", "x.mdw")]
    assert not wa.ui_create() and "is not a valid path" in vd.messages[-1], vd.messages[-1:]
    vd.answers = [os.path.join(wd, "fx.mdw")]
    assert wa.ui_join() and vd.s.systemdb.endswith("fx.mdw") and wa.current.text().endswith("fx.mdw")
    vd.answers = [nw]
    assert wa.ui_join()
    assert "W52" in vd.groups_users().user_names()
    vd.prefs["systemdb"] = ""
    vd.s.systemdb = ""
    vd.save_prefs()
    # ---- Close
    assert vd.close_db() and vd.s.db is None and not vd.a_close.isEnabled()
    vd.close()
    if old_ini is None:
        os.environ.pop("ODBCINI", None)
    else:
        os.environ["ODBCINI"] = old_ini

def t_querydesign12(d):
    """the Query Designer (phase 12.3, VB6 oracles Claude Enviroment/oracles/12.3 sq*/sb*): the four panes, tables on
    the Diagram (a relation: the join), the checkboxes, the Grid (criteria, sort, Group By), the SQL as VB6 writes it
    for Jet, the SQL typed back, Run, the types of query, Select All Rows From, the menus, the SQL Builder of a
    DataEnvironment command and its SQL back in the command"""
    from lbstudio import dbinfo
    from lbstudio.querydesign import QueryDesigner, TableBox
    from lbstudio import querymodel as QM
    # ---- the SQL read back as VB6 shows it (oracle 12.3/q7, q8: SELECT * of no table, the sort before the criteria,
    # the parentheses of the SQL kept), and made again the same
    nw = {"Customers": ["CustomerID", "CompanyName", "City", "Country"], "Orders": ["OrderID", "CustomerID"]}
    m = QM.QueryModel()
    t = "SELECT *\nFROM Customers\nWHERE Country = 'Germany'\nORDER BY CustID DESC"
    assert m.parse(t, nw.get) and m.sql() == t, m.sql()
    assert [(r.column, r.table, r.output, r.sort, r.criteria) for r in m.rows] == [
        ("*", "", True, "", ""), ("CustID", "", False, "Descending", ""), ("Country", "Customers", False, "",
                                                                             "= 'Germany'")]
    t = ("SELECT Customers.CompanyName, Customers.City\nFROM Customers, Orders\nWHERE Customers.CustomerID = "
         "Orders.CustomerID\nGROUP BY Customers.CompanyName, Customers.City\nHAVING (Customers.City = 'London')\n"
         "ORDER BY Customers.CompanyName")                     # (oracle 12.3/sq19)
    assert m.parse(t, nw.get) and m.sql() == t and m.group_by and len(m.joins) == 1, m.sql()
    m.group_by = False
    m.rows = [r for r in m.rows if r.output]
    for r in m.rows:
        r.sort, r.criteria = "", ""
    m.joins[0].set_all_from("Customers", True)
    m.joins[0].set_all_from("Orders", True)        # (both: FULL, oracle 12.3/q32)
    assert m.sql() == ("SELECT Customers.CompanyName, Customers.City\nFROM { oj Customers FULL OUTER JOIN\n"
                       "    Orders ON Customers.CustomerID = Orders.CustomerID }"), m.sql()
    m = QM.QueryModel()
    assert not m.parse("SELECT TOP 5 City FROM Customers", nw.get) and m.sql() == "SELECT TOP 5 City FROM Customers"
    settings.S["data_links"] = []
    w = MainWindow()
    w.show()
    db = _qd_db(w, d)
    cs = f"Provider=Microsoft.Jet.OLEDB.4.0;Data Source={db}"
    # ---- the menus of the IDE: Query and Diagram between Run and Tools (VB6)
    tops = [a.text().replace("&", "") for a in w.menuBar().actions()]
    assert tops[tops.index("Run") + 1:tops.index("Run") + 4] == ["Query", "Diagram", "Tools"], tops
    qm = w.query_menus
    assert not qm.q["run"].isEnabled() and not qm.v["table"].isVisible()
    # ---- the SQL Builder of a command
    w.add_module("DataEnvironment")
    dem = w.project.module("DataEnvironment1")
    de = w.design_windows[dem].widget()
    de.cpage.show_conn(de.model.conns[0])
    de.cpage.cs.setText(cs)
    de.cpage.apply()
    de.add_command(False)
    cmd = de.model.cmds[0]
    de.mpage.show_cmd(cmd)
    assert de.mpage.b_builder.text() == "SQL &Builder..."
    q = de.sql_builder(cmd)
    q.quiet = True
    assert w.mdi.activeSubWindow().windowTitle() == "Design: Command1" and w.current_query() is q
    assert all(q.pane_shown(k) for k in ("diagram", "grid", "sql", "results"))
    # a table on the Diagram (dropped from the Data View): * (All Columns) and the columns in alphabetical order
    q.add_table("Customers", 60, 40)
    box = q.boxes[0]
    assert isinstance(box, TableBox) and box.title() == "Customers"
    names = [box.list.item(i).text() for i in range(box.list.count())]
    assert names == ["* (All Columns)", "City", "CustID", "Name"], names
    def check(b, col, on=True):
        for i in range(b.list.count()):
            if b.list.item(i).data(Qt.ItemDataRole.UserRole) == col:
                b.list.item(i).setCheckState(Qt.CheckState.Checked if on else Qt.CheckState.Unchecked)
                return
        raise AssertionError(col)
    check(box, "Name")
    check(box, "City")
    assert q.sql.toPlainText() == "SELECT Name, City\nFROM Customers", q.sql.toPlainText()
    g = q.grid
    heads = [g.horizontalHeaderItem(j).text() for j in range(g.columnCount())]
    assert heads == ["Column", "Alias", "Table", "Output", "Sort Type", "Sort Order", "Criteria", "Or...", "Or...",
                     "Or..."], heads
    assert [g.item(r, 0).text() for r in range(2)] == ["Name", "City"] and g.item(0, 2).text() == "Customers"
    # a second table: the join of the relation, the names with their table (VB6 sq*)
    q.add_table("Orders", 420, 30)
    assert len(q.model.joins) == 1 and len(q.lines) == 1 and q.lines[0].isVisible()
    assert q.sql.toPlainText() == ("SELECT Customers.Name, Customers.City\nFROM Customers, Orders\n"
                                   "WHERE Customers.CustID = Orders.CustID"), q.sql.toPlainText()
    # Criteria in the grid
    ci = q.grid_keys.index("criteria")
    g.item(1, ci).setText("= 'London'")
    assert q.sql.toPlainText().endswith("WHERE Customers.CustID = Orders.CustID AND\n    (Customers.City = 'London')")
    assert box.list.item(1).data(Qt.ItemDataRole.UserRole + 1) == "▽"   # (City: its filter sign)
    # Sort Type: Sort Order 1
    g.item(0, q.grid_keys.index("sort")).setText("Ascending")
    assert g.item(0, q.grid_keys.index("order")).text() == "1"
    assert q.sql.toPlainText().endswith("ORDER BY Customers.Name")
    # Run: the rows; the results grey when the query changes
    assert q.run() == 2
    assert [q.results.item(i, 0).text() for i in range(2)] == ["Around the Horn", "Around the Horn"]
    # Group By: its column after Sort Order, HAVING
    q.set_group_by(True)
    assert q.stale and q.results.item(0, 0).foreground().color().name() == "#808080"
    heads = [g.horizontalHeaderItem(j).text() for j in range(g.columnCount())]
    assert heads[6] == "Group By" and g.item(0, 6).text() == "Group By"
    assert q.sql.toPlainText() == ("SELECT Customers.Name, Customers.City\nFROM Customers, Orders\n"
                                   "WHERE Customers.CustID = Orders.CustID\nGROUP BY Customers.Name, Customers.City\n"
                                   "HAVING (Customers.City = 'London')\nORDER BY Customers.Name"), q.sql.toPlainText()
    assert q.run() == 1
    q.set_group_by(False)
    # Select All Rows from Customers: an outer join, in ODBC's escape as VB6 writes it (12.3/q15), run by the runtime
    q.all_rows_from(q.model.joins[0], "Customers", True)
    assert ("FROM { oj Customers LEFT OUTER JOIN\n    Orders ON Customers.CustID = Orders.CustID }\n"
            "WHERE (Customers.City = 'London')") in q.sql.toPlainText(), q.sql.toPlainText()
    assert q.run() == 3                         # (Bs Beverages without orders too)
    q.all_rows_from(q.model.joins[0], "Customers", False)
    # the SQL typed: the panes follow; SQL they cannot show: grey
    q.sql.setFocus()
    q.sql.setPlainText("SELECT CustID, Freight FROM Orders WHERE Freight > 10 ORDER BY Freight DESC")
    q.apply_sql()
    assert [t.name for t in q.model.tables] == ["Orders"] and len(q.boxes) == 1 and q.grid.isEnabled()
    assert q.grid.item(1, 0).text() == "Freight" and q.grid.item(1, q.grid_keys.index("sort")).text() == "Descending"
    assert q.run() == 2
    q.sql.setPlainText("SELECT TOP 1 CustID FROM Orders")
    q.apply_sql()
    assert not q.model.parsed and not q.grid.isEnabled() and not q.diagram.isEnabled()
    assert q.run() == 1                          # (the SQL as it is)
    q.set_sql("SELECT Name, City\nFROM Customers")
    assert q.model.parsed and q.grid.isEnabled()
    # the types of query (VB6 12.3/q16-q29)
    q.change_type("Insert Values")
    assert [g.horizontalHeaderItem(j).text() for j in range(g.columnCount())] == ["Column", "New Value"]
    assert q.sql.toPlainText() == "INSERT INTO Customers\n    (Name, City)\nVALUES (, )", q.sql.toPlainText()
    q.answers = ["Orders"]
    q.change_type("Insert")
    assert [g.horizontalHeaderItem(j).text() for j in range(g.columnCount())] == [
        "Column", "Alias", "Table", "Output", "Append", "Criteria", "Or...", "Or...", "Or..."]
    assert q.sql.toPlainText() == "INSERT INTO `Orders`\nSELECT Name, City\nFROM Customers", q.sql.toPlainText()
    g.item(1, q.grid_keys.index("append")).setText("CustID")
    assert q.sql.toPlainText().startswith("INSERT INTO `Orders`\n    (CustID)\nSELECT Name, City"), q.sql.toPlainText()
    q.change_type("Update")
    assert [g.horizontalHeaderItem(j).text() for j in range(g.columnCount())] == [
        "Column", "Table", "New Value", "Criteria", "Or...", "Or...", "Or..."]
    assert q.sql.toPlainText() == "UPDATE Customers\nSET Name =, City =", q.sql.toPlainText()
    g.item(1, q.grid_keys.index("value")).setText("'Madrid'")
    g.item(0, q.grid_keys.index("criteria")).setText("= 'Bs Beverages'")
    q.toggle_column("Customers", "Name", False)          # (the pencil of the diagram: not SET)
    assert q.sql.toPlainText() == ("UPDATE Customers\nSET City = 'Madrid'\nWHERE (Name = 'Bs Beverages')"), \
        q.sql.toPlainText()
    assert q.run() == "Query has executed successfully", q.last_message
    _c, rows, _m = dbinfo.ado_query(cs, "SELECT City FROM Customers WHERE CustID = 'BSBEV'")
    assert rows == [["Madrid"]]
    q.change_type("Delete")                     # (the rows of the criteria only)
    assert [g.horizontalHeaderItem(j).text() for j in range(g.columnCount())] == [
        "Column", "Table", "Criteria", "Or...", "Or...", "Or..."]
    assert q.sql.toPlainText() == "DELETE FROM Customers\nWHERE (Name = 'Bs Beverages')", q.sql.toPlainText()
    q.answers = ["London2"]
    q.change_type("Make Table")
    assert q.sql.toPlainText().split("\n")[:3] == ["SELECT", "INTO London2", "FROM Customers"], q.sql.toPlainText()
    q.change_type("Select")
    q.toggle_column("Customers", "City", True)
    assert q.sql.toPlainText() == "SELECT City\nFROM Customers\nWHERE (Name = 'Bs Beverages')", q.sql.toPlainText()
    # two tables, Update: the table is asked, the other goes (VB6 12.3/q17, q18)
    q.add_table("Orders")
    q.answers = ["Customers"]
    q.change_type("Update")
    assert [t.name for t in q.model.tables] == ["Customers"] and not q.model.joins
    q.change_type("Select")
    # Verify SQL Syntax
    assert q.verify() and q.last_message == "The SQL syntax has been verified against the data source."
    # the menus of the IDE now act on this window
    qm.update()
    assert qm.q["run"].isEnabled() and qm.v["table"].isVisible() and qm.q["type:Select"].isChecked()
    assert [a.text().replace("&", "") for a in qm.q["type"].menu().actions()] == QM.QUERY_TYPES
    qm.v["table:Name Only"].trigger()
    assert q.table_view == "Name Only" and not q.boxes[0].proxy.isVisible()
    qm.v["table:Column Names"].trigger()
    qm.v["zoom:50"].trigger()
    assert q.zoom == 50 and abs(q.diagram.transform().m11() - 0.5) < 1e-6
    qm.v["pane:results"].trigger()
    assert not q.pane_shown("results")
    qm.v["pane:results"].trigger()
    n = len(q.notes)
    qm.d["note"].trigger()
    assert len(q.notes) == n + 1
    # the context menus of the panes (VB6 sq*)
    names = lambda m: [a.text().replace("&", "") for a in m.actions() if not a.isSeparator()]
    assert names(q.pane_menu("diagram", None)) == ["Run", "Group By", "Select Query", "Insert Query",
                                                   "Insert Values Query", "Update Query", "Delete Query",
                                                   "Make Table Query", "Hide Pane", "Properties"]
    assert names(q.pane_menu("results", None)) == ["Run", "Clear Results", "First", "Last", "Next", "Previous",
                                                   "Row...", "New", "Cut", "Copy", "Paste", "Hide Pane", "Properties"]
    assert names(q.table_menu(q.boxes[0], None)) == ["Column Names", "Name Only", "Select All Columns", "Remove",
                                                     "Properties"]
    q.properties()
    assert q.last_dialog.windowTitle() == "Properties"
    # closed: the SQL goes back to the command
    q.set_sql("SELECT Name, City\nFROM Customers")
    asked, oq = [], QMessageBox.question
    QMessageBox.question = lambda *a, **k: (asked.append(a[1:3]), QMessageBox.StandardButton.Yes)[1]
    try:
        w.mdi.activeSubWindow().close()
    finally:
        QMessageBox.question = oq
    assert asked == [("LinBASIC Studio", "Save changes to query 'Command1'?")], asked     # (VB6 12.3/q9)
    # (the SQL on one line in the command, as VB6 keeps it: oracle 12.3 deTest-after-sqlbuilder.Dsr)
    assert cmd.ctype == 1 and cmd.text == "SELECT Name, City FROM Customers", (cmd.ctype, cmd.text)
    assert [f[0] for f in cmd.fields] == ["Name", "City"], cmd.fields


def t_addin125(d):
    """the add-ins of the user (phase 12.5): New Project > Addin (the template), Make (the add-in as a program), the
    Add-In Manager ("My Add-In", Startup / Command Line, Loaded: "My AddIn" at the end of Add-Ins, its form; Unloaded: the
    command gone); then EvLog (our add-in that writes the events and the objects of VBIDE: addin125/) Load on Startup with
    host/Host.vbp, what it does through VBIDE and what the user does in the IDE: its log as VB6 wrote it (VB6 oracle
    DEV-12/evlog, oracles/12.5/evlog-vb6-gui.txt)"""
    import subprocess
    from lbstudio import addinhost as AH
    from lbstudio.resedit import AddInManagerDialog
    w = MainWindow()
    try:
        w.new_project("Addin")
        p = w.project
        assert p.is_addin and [m.name for m in p.modules] == ["frmAddIn", "Connect"], [m.name for m in p.modules]
        tpl = os.path.join(d, "tpl")
        os.makedirs(tpl)
        saves(os.path.join(tpl, "frmAddIn.frm"), os.path.join(tpl, "Connect.Dsr"), os.path.join(tpl, "MyAddIn.vbp"),
              os.path.join(tpl, "MyAddIn.dll"))
        w.make_exe()
        wait(w, 600)
        assert os.path.isfile(os.path.join(tpl, "MyAddIn.dll")), w.output.toPlainText() if hasattr(w.output, "toPlainText") else ""
        reg = [a for a in AH.user_addins(w) if a["progid"] == "MyAddIn.Connect"]
        assert reg and reg[0]["name"] == "My Add-In" and reg[0]["startup"] and reg[0]["cmdline"], reg
        dlg = AddInManagerDialog(w)
        row = [i for i, (n, _) in enumerate(dlg.rows) if n == "My Add-In"][0]
        assert dlg.list.item(row, 1).text() == "Startup / Command Line", dlg.list.item(row, 1).text()
        dlg.state["My Add-In"] = [True, False, False]
        dlg._ok()
        h = AH.loaded_host(w, "MyAddIn.Connect")
        assert h is not None and not w.addin_errors, w.addin_errors
        menu = [a for a in w.menuBar().actions() if a.text().replace("&", "") == "Add-Ins"][0].menu()
        assert menu.actions()[-1].text() == "My AddIn", [a.text() for a in menu.actions()]
        menu.actions()[-1].trigger()            # the form of the add-in, in its own program
        t0 = time.time()
        while time.time() - t0 < 1:
            app.processEvents()
            time.sleep(0.02)
        assert h.running() and not w.addin_errors, w.addin_errors
        assert AddInManagerDialog(w).list.item(row, 1).text() == "Loaded"
        dlg = AddInManagerDialog(w)
        dlg.state["My Add-In"][0] = False
        dlg._ok()
        assert AH.loaded_host(w, "MyAddIn.Connect") is None
        assert "My AddIn" not in [a.text() for a in menu.actions()]
        done(w)
        # EvLog: compiled, Load on Startup, the IDE opened with host/Host.vbp
        ev = os.path.join(d, "ev")
        shutil.copytree(os.path.join(HERE, "addin125"), ev)
        cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(ev, "EvLog.vbp"),
                             "-o", os.path.join(ev, "EvLog.dll")], capture_output=True, text=True, timeout=900)
        assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
        AH.register_addin(w, {"progid": "EvLog.Connect", "name": "EvLog", "description": "",
                              "exe": os.path.join(ev, "EvLog.dll"), "vbp": os.path.join(ev, "EvLog.vbp"),
                              "startup": True, "cmdline": False, "cmdsafe": False})
        for a in AH.user_addins(w):             # (My Add-In: not on startup now)
            if a["progid"] == "MyAddIn.Connect":
                a["startup"] = a["cmdline"] = False
        w.S.save()
        cwd = os.getcwd()
        os.chdir(ev)                            # (VB6 writes the files of a project never saved in the current folder)
        try:
            w = MainWindow()
            w.open_project(os.path.join(ev, "host", "Host.vbp"))
            w.close_all_code()                  # (VB6: no .vbw, no window open)
            w.show()
            log = os.path.join(ev, "evlog.txt")

            def pump(sec=0.3):
                t = time.time()
                while time.time() - t < sec:
                    app.processEvents()
                    time.sleep(0.01)

            def mark(text):
                with open(log, "a", newline="") as f:
                    f.write("## " + text + "\r\n")
            pump(1.0)
            assert not w.addin_errors, w.addin_errors
            # what was done in VB6 by hand after the tests of the add-in
            p = w.project
            mark("gui click Form1")
            w.select_in_tree(p.module("Form1"))
            pump()
            mark("gui add module")
            w.add_module("Module")
            pump()
            mark("gui add form")
            w.add_module("Form")
            pump()
            mark("gui save project (ctrl-s)")
            saves(os.path.join(ev, "Form2.frm"))   # (Save File As: VB6 wrote it in the current folder)
            w.save_file()
            pump()
            for text, on in (("load", True), ("unload", False)):
                mark(f"gui add-in manager: {text} My Add-In")
                dlg = AddInManagerDialog(w)
                dlg.state["My Add-In"][0] = on
                dlg._ok()
                pump()
            mark("gui add-in manager: OK, no change")
            AddInManagerDialog(w)._ok()
            pump()
            mark("gui add-in manager: Cancel")
            AddInManagerDialog(w).reject()
            pump()
            mark("gui project remove Module1")
            w.select_in_tree(p.module("Module1"))
            pump()
            oq = QMessageBox.question
            QMessageBox.question = lambda *a, **k: QMessageBox.StandardButton.No    # Save changes? No
            try:
                w.remove_module()
            finally:
                QMessageBox.question = oq
            pump()
            mark("gui remove Form2 (saved, clean)")
            w.select_in_tree(p.module("Form2"))
            pump()
            w.remove_module()
            pump()
            mark("gui close VB6 (No)")
            w.confirm_discard = lambda *a, **k: True
            w.close()
            pump()
        finally:
            os.chdir(cwd)
        ours = open(log, "rb").read().decode("cp1252").replace("\r\n", "\n")
        vb6 = open(os.path.join(HERE, "addin125", "evlog-vb6.txt"), "rb").read().decode("cp1252").replace("\r\n", "\n")
        if ours != vb6:
            import difflib
            raise AssertionError("".join(difflib.unified_diff(vb6.splitlines(True), ours.splitlines(True), "vb6", "ours")))
        # the files Remove wrote (a component never saved), as VB6 wrote them
        assert os.path.isfile(os.path.join(ev, "host", "ModEv.bas")) and os.path.isfile(os.path.join(ev, "Other.vbp"))
    finally:
        w.S["user_addins"] = []                 # (the next tests: no add-in of the user)
        w.S.save()


def t_fontsize13(d):
    """GitHub issue #4: the Font dialog of the Properties window takes a size typed by hand, 7.5 too (Qt's takes
    whole numbers only), as the Font dialog of Windows that VB6 shows"""
    from PyQt6.QtWidgets import QFontDialog, QLineEdit
    from PyQt6.QtGui import QFont
    from PyQt6.QtTest import QTest
    from PyQt6.QtCore import QTimer as _QT
    from lbstudio import propwin
    seen = {}

    def answer(size):
        def go():
            dlg = next(x for x in app.topLevelWidgets() if isinstance(x, QFontDialog) and x.isVisible())
            le = next(x for x in dlg.findChildren(QLineEdit) if x.validator() is not None)
            le.selectAll()
            QTest.keyClicks(le, size)
            seen["text"] = le.text()
            dlg.accept()
        return go
    for typed, want in (("7.5", 7.5), ("8.25", 8.25), ("12", 12.0)):
        _QT.singleShot(200, answer(typed))
        f = propwin.font_dialog(None, QFont("Sans Serif", 8))
        assert seen["text"] == typed and f is not None and abs(f.pointSizeF() - want) < 0.01, (typed, seen, f and f.pointSizeF())
    # through the Properties window: the Font of a Label is written with the size typed
    w = MainWindow()
    w.show()
    fd = w.open_designer(w.project.module("Form1"))
    c = fd.place_new("Label", QRect(10, 10, 100, 20), None)
    fd.select([fd.items[c]])
    app.processEvents()
    pw = w.props
    p = V.prop_def("Label", "Font")
    _QT.singleShot(200, answer("7.5"))
    pw._font_dialog(p)
    assert abs(float(pw.value(p)["Size"]) - 7.5) < 0.01, pw.value(p)
    w.project.dirty = False
    for m in w.project.modules:
        m.dirty = False


def t_gbutton13(d):
    """GitHub issue #3: a graphical CommandButton (Style 1) shows its Picture in the designer as VB6 draws it
    (oracle DEV-13/btn1): the picture centred, the caption under it; no Caption in the .frm: no text"""
    import shutil
    from lbstudio.designer import GraphicButton
    for f in os.listdir(os.path.join(HERE, "btn13")):
        shutil.copy(os.path.join(HERE, "btn13", f), d)
    w = MainWindow()
    w.show()
    w.open_project(os.path.join(d, "Btn1.vbp"))
    f = w.open_designer(w.project.module("Form1"))
    app.processEvents()
    vis = {c.name: f.items[c].visual for c in f.all_controls()}
    for n, text in (("Command1", "Go"), ("Command2", ""), ("Command3", "A wide button text")):
        b = vis[n]
        assert isinstance(b, GraphicButton) and b.pic is not None and (b.pic.width(), b.pic.height()) == (32, 32), n
        assert b.text() == text, (n, b.text())
    img = vis["Command2"].grab().toImage()       # the picture in the middle of the button (64 x 64: at 16, 16)
    assert img.pixelColor(16 + 16, 16 + 16).blue() > 150 and img.pixelColor(16 + 3, 16 + 3).red() > 150
    w.project.dirty = False
    for m in w.project.modules:
        m.dirty = False


def t_menuframe13(d):
    """GitHub issue #1: the frame of a form with menus as the designer of VB6 draws it (oracle DEV-13/menu1-3):
    BorderStyle 0 with menus gets a caption bar (Fixed Single); the menu bar only with a visible top-level menu"""
    import shutil
    from lbstudio import vbprops as V
    for f in os.listdir(os.path.join(HERE, "menu13")):
        shutil.copy(os.path.join(HERE, "menu13", f), d)
    w = MainWindow()
    w.show()
    w.open_project(os.path.join(d, "Menus.vbp"))
    # Form1: BorderStyle 0, a visible menu; Form2: BorderStyle 0, menus all hidden; Form3: Sizable, menus all hidden
    for name, size, frame in (("Form1", (4590, 3720), (3, 22, 20)), ("Form2", (4590, 3420), (3, 22, 0)),
                              ("Form3", (4740, 3570), (8, 22, 0))):
        f = w.open_designer(w.project.module(name))
        app.processEvents()
        assert V.outer_rect(f.root)[2:] == size, (name, V.outer_rect(f.root))
        assert f.frame_w.frame() == frame, (name, f.frame_w.frame())
        rects = f.frame_w.menu_rects()
        assert [m.name for m, r in rects] == (["mnuMain"] if name == "Form1" else []), (name, rects)
    w.project.dirty = False
    for m in w.project.modules:
        m.dirty = False


def t_refs15(d):
    """Project > References of phase 15.1: a type library LinBASIC Studio does not carry (wshom.ocx of the user's
    VB6, VB6_REA), MISSING: until the folders of the project (<project>.lbproj) name its folder, its Location,
    IntelliSense, and F5 with its constants and types (the compiler finds it from the copy of the project)"""
    rea = os.environ.get("VB6_REA", "")
    src = os.path.join(rea, "System32", "wshom.ocx")
    if not os.path.isfile(src):
        print("    (no VB6_REA/System32/wshom.ocx: skipped)")
        return
    old_wine = os.environ.get("WINEPREFIX")
    os.environ["WINEPREFIX"] = os.path.join(d, "no-wine")     # not the Wine of this computer
    try:
        pdir = os.path.join(d, "P")
        os.makedirs(os.path.join(pdir, "libs"))
        shutil.copy(src, os.path.join(pdir, "libs", "wshom.ocx"))
        vbp = os.path.join(pdir, "R.vbp")
        with open(vbp, "w", encoding="cp1252", newline="\r\n") as f:
            f.write("Type=Exe\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\WINDOWS\\system32\\"
                    "stdole2.tlb#OLE Automation\nReference=*\\G{F935DC20-1CF0-11D0-ADB9-00C04FD58A0B}#1.0#0#"
                    "C:\\NoSuch\\wshom.ocx#Windows Script Host Object Model\nModule=Module1; Module1.bas\n"
                    "Startup=\"Sub Main\"\nName=\"R\"\n")
        with open(os.path.join(pdir, "Module1.bas"), "w", encoding="cp1252", newline="\r\n") as f:
            f.write("Attribute VB_Name = \"Module1\"\nOption Explicit\nSub Main()\n"
                    "    Dim sh As IWshRuntimeLibrary.WshShell, st As WshWindowStyle, f As Integer\n"
                    "    st = WshMaximizedFocus\n    f = FreeFile\n    Open App.Path & \"/out.txt\" For Output As #f\n"
                    "    Print #f, st; IWshRuntimeLibrary.WshHide; TypeName(sh)\n    Close #f\nEnd Sub\n")
        w = MainWindow()
        w.open_project(vbp)
        from lbstudio.references import ReferencesDialog
        from lbvc import reflibs
        dlg = ReferencesDialog(w, w.project, w.group)
        descs = [x["desc"] for x in dlg.items]
        i = descs.index("Windows Script Host Object Model")
        assert dlg.items[i].get("missing") and dlg.list.item(i).text().startswith("MISSING:"), dlg.items[i]
        assert descs[3] == "OLE Automation", descs[:5]
        reflibs.save_project_folders(vbp, [os.path.join(pdir, "libs")])
        assert open(os.path.join(pdir, "R.lbproj")).read().splitlines() == ["[TypeLibs]", "Folder1=libs"]
        dlg._fill()
        x = dlg.items[i]
        assert not x.get("missing") and x["location"].endswith("wshom.ocx"), x
        dlg._ok()                               # nothing changed: the .vbp stays
        assert not w.project.dirty
        from lbstudio.intellisense import IntelliSense
        eng = IntelliSense(w.project)
        assert "IWshRuntimeLibrary" in eng.tl.libs, sorted(eng.tl.libs)
        names = [m.name for m in eng.tl.members("IWshRuntimeLibrary.WshShell")]
        assert "Run" in names and "RegRead" in names, names
        w.run_start()
        wait(w)
        out = open(os.path.join(pdir, "out.txt")).read().split()
        assert out == ["3", "0", "Nothing"], out
        done(w)
    finally:
        if old_wine is None:
            os.environ.pop("WINEPREFIX", None)
        else:
            os.environ["WINEPREFIX"] = old_wine


def t_ocx15(d):
    """Phase 15.4: an .ocx of COM the forms runtime does not have (MSCAL.OCX of the user's VB6, VB6_REA): its type
    library from the folders of the project, its controls (MSACAL.Calendar) known to the designer, the Properties
    window from its type library, Components lists it, place_new makes a Calendar with the Extender's properties and
    its extent (no Wine here: the box with its name), the .frm and the .vbp as VB6 writes them, and the compiler gives
    the runtime its CLSID (on Windows the program has the control itself)"""
    import subprocess
    rea = os.environ.get("VB6_REA", "")
    src = os.path.join(rea, "System32", "MSCAL.OCX")
    if not os.path.isfile(src):
        print("    (no VB6_REA/System32/MSCAL.OCX: skipped)")
        return
    old_wine = os.environ.get("WINEPREFIX")
    os.environ["WINEPREFIX"] = os.path.join(d, "no-wine")     # not the Wine of this computer
    os.environ["LBSTUDIO_NO_AX"] = "1"                         # (the designer's helper: not here)
    try:
        from lbvc import reflibs
        from lbstudio import ocxlib
        from lbstudio.dialogs import ComponentsDialog
        pdir = os.path.join(d, "P")
        os.makedirs(os.path.join(pdir, "libs"))
        shutil.copy(src, os.path.join(pdir, "libs", "MSCAL.OCX"))
        vbp = os.path.join(pdir, "Cal.vbp")
        with open(vbp, "w", encoding="cp1252", newline="\r\n") as f:
            f.write("Type=Exe\nObject={8E27C92E-1264-101C-8A2F-040224009C02}#7.0#0; MSCAL.OCX\nForm=Form1.frm\n"
                    "Startup=\"Form1\"\nName=\"Cal\"\n")
        with open(os.path.join(pdir, "Form1.frm"), "w", encoding="cp1252", newline="\r\n") as f:
            f.write('VERSION 5.00\nObject = "{8E27C92E-1264-101C-8A2F-040224009C02}#7.0#0"; "MSCAL.OCX"\n'
                    "Begin VB.Form Form1 \n   Caption         =   \"Form1\"\n   ClientHeight    =   3600\n"
                    "   ClientLeft      =   60\n   ClientTop       =   345\n   ClientWidth     =   4800\n"
                    "   LinkTopic       =   \"Form1\"\n   ScaleHeight     =   3600\n   ScaleWidth      =   4800\n"
                    "   Begin MSACAL.Calendar Calendar1 \n      Height          =   1500\n      Left            =   120\n"
                    "      TabIndex        =   0\n      Top             =   120\n      Width           =   2000\n"
                    "      _Version        =   524288\n      _ExtentX        =   3528\n      _ExtentY        =   2646\n"
                    "      _StockProps     =   1\n      ShowTitle       =   0   'False\n   End\nEnd\n"
                    'Attribute VB_Name = "Form1"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\n'
                    "Attribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n")
        reflibs.save_project_folders(vbp, [os.path.join(pdir, "libs")])
        w = MainWindow()
        w.show()
        w.open_project(vbp)
        lc = ocxlib.control_of("MSACAL.Calendar")
        assert lc and ocxlib.is_ext("MSACAL.Calendar") and lc[1].clsid == "{8E27C92B-1264-101C-8A2F-040224009C02}", lc
        kinds = {p.name: p.kind for p in V.props_of("Calendar")}
        assert kinds.get("ShowTitle") == "bool" and kinds.get("DayFont") == "font" and "Year" in kinds and \
            kinds.get("BackColor") == "color" and "Left" in kinds, kinds
        assert w.project.components() == ["MSACAL"], w.project.components()
        dlg = ComponentsDialog(w, w.project)
        rows = {dlg.list.item(i).data(Qt.ItemDataRole.UserRole): dlg.list.item(i).checkState()
                for i in range(dlg.list.count())}
        assert rows.get("MSACAL") == Qt.CheckState.Checked, rows
        dlg.reject()
        f = w.open_designer(w.project.module("Form1"))
        it1 = f.items.get(f.root.children[0])
        assert it1 is not None and "Calendar1" in it1.visual.text(), it1 and it1.visual
        c = f.place_new("MSACAL.Calendar", QRect(10, 120, 160, 120), None)
        assert c is not None and c.name == "Calendar2", c
        names = [x.name for x in c.items]
        assert names[:5] == ["Height", "Left", "TabIndex", "Top", "Width"] and "_ExtentX" in names, names
        w.props.show_object(f.module, f, c)
        assert "ShowTitle" in [r.name for r in w.props.rows]
        assert w.save_project()
        frm = open(os.path.join(pdir, "Form1.frm"), encoding="cp1252").read()
        assert "Begin MSACAL.Calendar Calendar2" in frm and frm.count('Object = "{8E27C92E') == 1, frm[:400]
        cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), vbp, "-C", "-o",
                             os.path.join(d, "cal.c")], capture_output=True, text=True)
        assert cp.returncode == 0, cp.stderr
        csrc = open(os.path.join(d, "cal.c")).read()
        assert csrc.count('"_LbClsid", "s{8E27C92B-1264-101C-8A2F-040224009C02}"') == 2, cp.stderr
        done(w)
    finally:
        os.environ.pop("LBSTUDIO_NO_AX", None)
        if old_wine is None:
            os.environ.pop("WINEPREFIX", None)
        else:
            os.environ["WINEPREFIX"] = old_wine


def t_wine15(d):
    """Phase 15.6: Tools > Options > Environment "Objects of COM (Wine)" writes the global setting of the programs
    (comhost.conf of XDG_CONFIG_HOME), which reflibs and lbvc/wine.py read; the compiler marks a program that needs
    COM (CreateObject of a class the runtime has not, GetObject, New of a type library), not one of Scripting"""
    if os.name == "nt":
        print("    (Windows: COM itself, no Wine)")
        return
    from lbstudio.dialogs import OptionsDialog
    from lbvc import wine, reflibs
    from lbvc.driver import compile_project, uses_com
    old = os.environ.get("XDG_CONFIG_HOME")
    os.environ["XDG_CONFIG_HOME"] = os.path.join(d, "cfg")
    try:
        pfx = os.path.join(d, "pfx")
        os.makedirs(os.path.join(pfx, "drive_c"))
        w = MainWindow()
        dlg = OptionsDialog(w)
        assert dlg.wine_prog is not None and dlg.wine_prog.text() == "" and dlg.wine_prog.placeholderText() == "wine"
        dlg.wine_prog.setText("/usr/bin/wine")
        dlg.wine_prefix.setText(pfx)
        dlg._ok()
        conf = os.path.join(d, "cfg", "linbasic-studio", "comhost.conf")
        assert os.path.isfile(conf) and wine.conf_path() == conf
        assert wine.read_conf() == {"wine": "/usr/bin/wine", "prefix": pfx}, wine.read_conf()
        assert wine.prefix() == pfx and wine.program() == "/usr/bin/wine" and reflibs.wine_prefix() == pfx
        dlg = OptionsDialog(w)                  # what it shows: the setting
        assert dlg.wine_prefix.text() == pfx
        dlg.wine_prog.setText("")
        dlg.wine_prefix.setText("")
        dlg._ok()
        assert not os.path.exists(conf)         # both empty: the defaults, no file
        w.close()
        for code, com in (('Set o = CreateObject("Scripting.Dictionary")', False),
                          ('Set o = CreateObject("Scripting.Dictionary.1")', False),
                          ('Set o = CreateObject("VBScript.RegExp")', True), ('Set o = CreateObject(n)', True),
                          ('Set o = GetObject(, "Excel.Application")', True)):
            bas = os.path.join(d, "m.bas")
            with open(bas, "w", encoding="cp1252", newline="\r\n") as f:
                f.write(f'Attribute VB_Name = "M"\nSub Main()\nDim o As Object, n As String\n{code}\nEnd Sub\n')
            csrc, _ = compile_project([bas], "cp1252")
            assert uses_com(csrc) is com, (code, com)
    finally:
        if old is None:
            os.environ.pop("XDG_CONFIG_HOME", None)
        else:
            os.environ["XDG_CONFIG_HOME"] = old


def t_pastelink16(d):
    """Edit > Paste Link (phase 16): grey without a DDE link on the clipboard or with no TextBox / Label / PictureBox
    selected; with a link (vbCFLink, as Clipboard.SetText "DdeSrv|SrvTopic!txtData", vbCFLink writes it) the
    LinkTopic, LinkItem and LinkMode of the TextBox, in the .frm as the VB6 IDE writes them"""
    from PyQt6.QtCore import QMimeData
    w = MainWindow()
    w.show()
    p = w.project
    f = w.open_designer(p.module("Form1"))
    t = f.place_new("TextBox", QRect(8, 8, 100, 30), None)
    f.select_control(t)
    app.processEvents()
    QApplication.clipboard().setText("plain")
    w.update_edit_menu()
    assert not w.a_paste_link.isEnabled()
    m = QMimeData()
    m.setData("application/x-linbasic-dde-link", b"DdeSrv|SrvTopic!txtData")
    QApplication.clipboard().setMimeData(m)
    w.update_edit_menu()
    assert w.a_paste_link.isEnabled()
    w.a_paste_link.trigger()
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Project1.vbp"))
    assert w.save_project_as()
    frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    want = ('      LinkItem        =   "txtData"\n      LinkMode        =   1  \'Automatic\n'
            '      LinkTopic       =   "DdeSrv|SrvTopic"\n')
    assert want in frm.replace("\r\n", "\n"), frm
    done(w)


def t_ucdesign21(d):
    """issue #5: a user control on a form drawn in the designer by its own code (ucdesign: the project compiled in the
    background, its program makes the control with Ambient.UserMode False): the events in VB6's order (oracle
    DEV-21/ucdes), the picture of its Paint ("UC: Hello"), then Caption changed in the Properties window"""
    from lbstudio import ucdesign
    from lbstudio import designer as D
    src = os.path.join(HERE, "ucdes21")
    for n in ("Form1.frm", "UcDes.vbp", "UcLog.ctl"):
        shutil.copy(os.path.join(src, n), d)
    os.environ["LBSTUDIO_UCDESIGN"] = "1"
    os.environ["LBSTUDIO_UCDESIGN_WAIT"] = "1000"     # (its Timer: 400 ms, two Timer events as in VB6's designer)
    log = os.path.join(d, "log.txt")
    try:
        w = MainWindow()
        w.show()
        assert w.open_project(os.path.join(d, "UcDes.vbp"))
        f = w.open_designer(w.project.module("Form1"))
        ctl = next(c for c in f.items if c.name == "UcLog1")

        def drawn(text, seconds=120):
            t0 = time.time()
            while time.time() - t0 < seconds:
                app.processEvents()
                time.sleep(0.03)
                if os.path.exists(log) and text in open(log).read() and not ucdesign._PENDING:
                    app.processEvents()
                    return
            raise AssertionError("not drawn: " + (open(log).read() if os.path.exists(log) else "(no log)"))
        drawn("Terminate")
        want = open(os.path.join(src, "expected.txt")).read().split("\n")
        got = open(log).read().split("\n")
        assert [x.strip() for x in got] == [x.strip() for x in want], got
        pm = f.items[ctl].visual.pixmap()
        assert pm is not None and not pm.isNull() and (pm.width(), pm.height()) == (160, 80), pm
        img = pm.toImage()
        dark = sum(1 for x in range(0, 80) for y in range(0, 16) if img.pixelColor(x, y).lightness() < 100)
        assert dark > 20, dark                  # "UC: Hello" of its Paint (the designer's look has no text)
        back = img.pixelColor(150, 70)
        assert (back.red(), back.green(), back.blue()) == (0xF0, 0xF0, 0xF0), back.name()   # ButtonFace, light
        builds = len(ucdesign._BUILDS)
        os.unlink(log)
        w.props.show_object(f.module, f, ctl)
        w.props.commit(V.prop_def("UcLog", "Caption"), "World")
        drawn("Terminate")
        assert "ReadProperties World usermode False name UcLog1" in open(log).read(), open(log).read()
        assert len(ucdesign._BUILDS) == builds  # (a property of the form: the same program)
        done(w)
    finally:
        os.environ.pop("LBSTUDIO_UCDESIGN", None)
        os.environ.pop("LBSTUDIO_UCDESIGN_WAIT", None)


def t_persist24(d):
    """Phase 24: Persistable classes in the IDE. The Properties window of a class as VB6's (oracle DEV-24 ide2, ide3):
    (Name), DataBindingBehavior, DataSourceBehavior, Instancing, MTSTransactionMode, Persistable; Persistable = 1 in the
    header of the .cls; PublicNotCreatable: 0; Private: no MTSTransactionMode / Persistable; a Standard EXE's class: no
    Instancing. A user control that makes an object of a Persistable class in the designer: the designer writes it into
    the .frm as BeginProperty P {CLSID} (VB6's designer, oracle DEV-24/uc1), and the program reads it back."""
    from lbstudio import ucdesign
    w = MainWindow()
    w.show()
    w.new_project("OleDll")
    m = w.project.modules[0]
    w.select_in_tree(m)
    w.fill_properties()
    names = [r.name for r in w.props.rows]
    assert names == ["(Name)", "DataBindingBehavior", "DataSourceBehavior", "Instancing", "MTSTransactionMode",
                     "Persistable"], names
    per = next(r for r in w.props.rows if r.name == "Persistable")
    assert [n for n, _ in V.enum_items(per)] == [0, 1] and w.props.value(per) == 0
    w.props.commit(per, 1)
    assert m.class_prop("Persistable") == 1
    saves(os.path.join(d, "Class1.cls"), os.path.join(d, "PsLib.vbp"))
    assert w.save_project_as()
    cls = open(os.path.join(d, "Class1.cls"), encoding="cp1252").read()
    assert "  Persistable = 1  'Persistable" in cls, cls
    inst = next(r for r in w.props.rows if r.name == "Instancing")
    w.props.commit(inst, 2)                     # PublicNotCreatable: never Persistable
    assert m.class_prop("Persistable") == 0
    w.props.commit(next(r for r in w.props.rows if r.name == "Instancing"), 1)   # Private: no such rows
    assert [r.name for r in w.props.rows] == ["(Name)", "DataBindingBehavior", "DataSourceBehavior", "Instancing"], \
        [r.name for r in w.props.rows]
    w.project.dirty = m.dirty = False          # (no "Save changes?")
    w.new_project("Exe")
    w.add_module("Class")
    w.select_in_tree(w.project.module("Class1"))
    w.fill_properties()
    assert [r.name for r in w.props.rows] == ["(Name)", "DataBindingBehavior", "DataSourceBehavior"], \
        [r.name for r in w.props.rows]
    done(w)
    # the designer saves the objects a user control makes (ActiveX EXE PsIde: UC1 with P As CPoint)
    src = os.path.join(HERE, "ps24ide")
    for n in os.listdir(src):
        shutil.copy(os.path.join(src, n), d)
    os.environ["LBSTUDIO_UCDESIGN"] = "1"
    try:
        w = MainWindow()
        w.show()
        assert w.open_project(os.path.join(d, "PsIde.vbp"))
        f = w.open_designer(w.project.module("Form1"))
        ctl = next(c for c in f.items if c.name == "UC11")
        from lbvc.project.source import PropertyBlock
        t0 = time.time()
        while time.time() - t0 < 180:
            app.processEvents()
            time.sleep(0.03)
            if any(isinstance(it, PropertyBlock) for it in ctl.items) and not ucdesign._PENDING:
                break
        blk = next((it for it in ctl.items if isinstance(it, PropertyBlock)), None)
        assert blk is not None and blk.name == "P" and blk.guid.startswith("{"), ctl.items
        assert w.project.module("Form1").dirty
        assert w.save_project()
        frm = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read().replace("\r\n", "\n")
        import re
        assert re.search(r"\n      BeginProperty P \{[0-9A-F-]{36}\} \n         X               =   5\n"
                         r"         Name            =   \"pp\"\n         BeginProperty Child \{[0-9A-F-]{36}\} \n"
                         r"            X               =   6\n         EndProperty\n      EndProperty\n", frm), frm
        done(w)
    finally:
        os.environ.pop("LBSTUDIO_UCDESIGN", None)
    # the program reads the object of the .frm (lbvc)
    import subprocess
    from lbvc.driver import compile_project, build_exe, find_runtime
    csrc, _ = compile_project([os.path.join(d, "PsIde.vbp")])
    exe = build_exe(csrc, os.path.join(d, "psprog"), find_runtime()) or os.path.join(d, "psprog")
    subprocess.run([exe], cwd=d, timeout=120, env=dict(os.environ, QT_QPA_PLATFORM="offscreen", VBRT_NO_ERRBOX="1"))
    out = open(os.path.join(d, "out.txt")).read().split()
    assert out == ["5", "pp", "6"], out


def t_templates25(d):
    """Phase 25: the templates of New Project / Add Project / Add Form ... as VB6's dialogs (oracle DEV-25): the lists
    (what VB6 makes, the wizards, the templates), New / Existing / Recent, "Don't show this dialog in the future" and
    Options > Environment (When Visual Basic starts, Show Templates For); each template added, compiled and run; the
    project templates (Data Project, VB Enterprise Edition Controls, Addin)"""
    import subprocess
    from PyQt6.QtCore import QTimer as _QT
    from lbstudio.dialogs import NewProjectDialog, OptionsDialog
    from lbstudio import templdlg as TD
    from lbvc.driver import compile_project, build_exe, find_runtime
    w = MainWindow()
    w.show()
    texts = lambda lw: [lw.item(i).text() for i in range(lw.count())]
    npd = NewProjectDialog(w)
    assert texts(npd.list) == ["Standard EXE", "ActiveX EXE", "ActiveX DLL", "ActiveX Control", "VB Application Wizard",
                               "VB Wizard Manager", "ActiveX Document Dll", "ActiveX Document Exe", "Addin",
                               "Data Project", "DHTML Application", "IIS Application", "VB Enterprise Edition Controls"], texts(npd.list)
    pd = TD.ProjectDialog(w, "New Project", start=True)
    assert [pd.tabs.tabText(i) for i in range(3)] == ["New", "Existing", "Recent"] and not pd.dont_show.isHidden()
    assert texts(pd.list) == texts(npd.list)
    # Existing in another folder: the project files of the filter (axisdj's testButton, 2026-12-11: "*.vbp;*.mak;*.vbg"
    # was one pattern of Qt - no file once the folder changed), in any case
    import tempfile
    from PyQt6.QtWidgets import QListView as _LV
    from PyQt6.QtCore import QEventLoop as _EL
    exd = tempfile.mkdtemp(prefix="lbex")
    for fn in ("Project1.vbp", "Group1.VBG", "Old.mak", "notes.txt"):
        open(os.path.join(exd, fn), "w").close()
    pd.tabs.setCurrentIndex(1)
    pd.show()
    pd.files.setDirectory(exd)
    for _ in range(40):
        lp = _EL(); _QT.singleShot(50, lp.quit); lp.exec()
        lv = pd.files.findChild(_LV, "listView")
        root = lv.rootIndex()
        shown = sorted(lv.model().index(r, 0, root).data() for r in range(lv.model().rowCount(root)))
        if shown:
            break
    assert shown == ["Group1.VBG", "Old.mak", "Project1.vbp"], shown
    pd.hide()
    ap = TD.ProjectDialog(w, "Add Project", start=False)
    assert ap.windowTitle() == "Add Project" and ap.dont_show.isHidden()
    want = {"Form": ("Add Form", ["Form", "VB Data Form Wizard", "About Dialog", "Dialog", "Log in Dialog",
                                  "ODBC Log In", "Options Dialog", "Splash Screen", "Tip of the Day", "Web Browser"]),
            "MDIForm": ("Add MDI Form", ["MDI Form"]), "Module": ("Add Module", ["Module"]),
            "Class": ("Add Class Module", ["Class Module", "VB Class Builder", "Complex Data Consumer", "Data Source"]),
            "UserControl": ("Add User Control", ["User Control", "VB ActiveX Control Interface Wizard",
                                                 "Colorful Control", "Control Events"]),
            "PropertyPage": ("Add PropertyPage", ["Property Page", "VB Property Page Wizard"])}
    for kind, (title, items) in want.items():
        dlg = TD.AddItemDialog(w, kind, d)
        assert dlg.windowTitle() == title and texts(dlg.items) == items, (kind, dlg.windowTitle(), texts(dlg.items))
        assert [dlg.tabs.tabText(i) for i in range(2)] == ["New", "Existing"]
    # Add Form > About Dialog twice: frmAbout, frmAbout1 (VB6 p25-about); Web Browser brings its control's library
    p = w.project
    for name in ("frmAbout", "frmAbout1"):
        def pick(name=name):
            dlg = w._last_add_item
            dlg.items.setCurrentRow(2)
            dlg.b_open.click()
        _QT.singleShot(0, pick)
        m = w.add_item("Form")
        assert m is not None and m.name == name and m.rel == name + ".frm", (m and m.name)
    tpl = dict((t, c[1]) for t, c in TD.entries(w, "Form"))
    # a public class or user control of a template in a Standard EXE: private, with VB6's message (p25-c4, p25-c7)
    said = []
    ow = QMessageBox.warning
    QMessageBox.warning = lambda *a, **k: said.append(a[2])
    try:
        for kind, text, name in (("Class", "Data Source", "clsDataSource"), ("UserControl", "Colorful Control",
                                                                            "ctlColorful")):
            path = dict((t, c[1]) for t, c in TD.entries(w, kind))[text]
            assert "VB_Exposed = True" in open(path, encoding="cp1252").read(), path
            m = w.add_template_file(path, kind)
            assert m.name == name and m.instancing() == 1, (m.name, m.instancing())
        assert said == ["'clsDataSource' can not be public in this type of project.  The item has been changed to "
                        "private.", "'ctlColorful' can not be public in this type of project.  The item has been "
                        "changed to private."], said
        w.project.remove_module(w.project.module("clsDataSource"))
        w.project.remove_module(w.project.module("ctlColorful"))
        w.fill_tree()
    finally:
        QMessageBox.warning = ow
    m = w.add_template_file(tpl["Web Browser"], "Form")
    assert m.name == "frmBrowser" and any(v and "EAB22AC0" in v for k, v in p.vbp.entries if k.strip() == "Object")
    # Don't show this dialog in the future: Open takes the dialog away (Show Templates For: Modules off), Cancel not
    def dont(open_=True):
        dlg = w._last_add_item
        dlg.dont_show.setChecked(True)
        (dlg.b_open if open_ else dlg.b_cancel).click()
    _QT.singleShot(0, lambda: dont(False))
    assert w.add_item("Module") is None and not w.S["add_module_nodialog"]
    _QT.singleShot(0, dont)
    m = w.add_item("Module")
    assert m is not None and m.name == "Module1" and w.S["add_module_nodialog"], (m and m.name, w.S["add_module_nodialog"])
    m = w.add_item("Module")                    # no dialog now
    assert m is not None and m.name == "Module2"
    od = OptionsDialog(w)
    assert not od.show_tpl["Module"].isChecked() and od.show_tpl["Form"].isChecked() and od.start_prompt.isChecked()
    od.show_tpl["Module"].setChecked(True)
    od.start_default.setChecked(True)
    od._ok()
    assert not w.S["add_module_nodialog"] and w.S["startup_default_project"]
    w.S["startup_default_project"] = False
    # the add-ins (25e): the events of a template as VB6 gives them; a new component of its kind as before - a form:
    # ItemAdded, ItemSelected; a code module: ItemSelected, ItemAdded (VB6 evlog, "gui add module" / "gui add form")
    from lbstudio import addinhost as AH

    class FakeHost:
        main, snap, syncing, hide_projects, quiet_active = w, None, False, False, False

        def running(self):
            return True
    log = []
    ofire, osrc = AH.fire, AH._sources
    AH.fire = lambda h, typename, name, project, *args, root=None: log.append((name, getattr(args[0][1], 'name', args[0][1]))) or []
    AH._sources = lambda *a, **k: []
    w.addin_hosts = {"fake": FakeHost()}
    try:
        AH.sync_all(w)
        del log[:]
        tc = dict((t, c[1]) for t, c in TD.entries(w, "Class"))
        for path, kind in ((tpl["Splash Screen"], "Form"), (tc["Data Source"], "Class")):
            w.add_template_file(path, kind)
        w.add_module("Form")
        w.add_module("Class")
        # a template with its .frx (as VB6's are): AfterCloseFile of the .frx between ItemAdded and ItemSelected
        os.makedirs(os.path.join(d, "tplx"))
        shutil.copy(tpl["Dialog"], os.path.join(d, "tplx", "Mine.frm"))
        open(os.path.join(d, "tplx", "Mine.frx"), "wb").close()
        w.add_template_file(os.path.join(d, "tplx", "Mine.frm"), "Form")
        assert log[-4:] == [("ItemAdded", "Dialog"), ("AfterCloseFile", "Project1"), ("ItemSelected", "Dialog"),
                            ("AfterAddFile", "Project1")], log[-4:]
        del log[-4:]
        # Add Project > a project template: ItemRenamed "" first, as for a project of a file (VB6: PE renamed)
        n0 = len(log)
        dp = dict((t, c[1]) for t, c in TD.entries(w, "Project"))["Data Project"]
        w.add_project(project=w.project.from_template(dp))
        AH.sync_all(w)
        assert log[n0:n0 + 5] == [("ItemRenamed", "DataProject"), ("ItemAdded", "frmDataEnv"),
                                  ("ItemAdded", "DataEnvironment1"), ("ItemAdded", "DataReport1"),
                                  ("ItemAdded", "DataProject")], log[n0:]
        del log[n0:]
        p1 = w.group.projects[0]                # (back to the one project: no group for the rest)
        for q in w.group.projects:
            q.dirty = False
            for m in q.modules:
                m.dirty = False
        w.group, w.project = None, p1
        w.fill_tree()
        AH.sync_all(w)
        del log[n0:]
        # (VB6 DEV-25 evlog-templates: a class template is first a new Class1 renamed; AfterAddFile of the template
        # after ItemSelected; a .frx of the template - VB6's, not ours - AfterCloseFile between)
        assert log == [("ItemAdded", "frmSplash"), ("ItemSelected", "frmSplash"), ("AfterAddFile", "Project1"),
                       ("ItemRenamed", "clsDataSource"), ("ItemAdded", "clsDataSource"),
                       ("ItemSelected", "clsDataSource"), ("AfterAddFile", "Project1"),
                       ("ItemAdded", "Form2"), ("ItemSelected", "Form2"),
                       ("ItemSelected", "Class1"), ("ItemAdded", "Class1")], log
    finally:
        AH.fire, AH._sources = ofire, osrc
        w.addin_hosts = {}
    # When a program starts: Prompt To Save Changes (Cancel: no run), Save Changes (not saved: no run)
    assert od.run_save[2].isChecked() and w.S["run_save"] == 2
    asked = []
    w.project.dirty = True
    w.confirm_discard = lambda: asked.append("prompt") and False
    w.save_project = lambda *a, **k: asked.append("save") and False
    for mode in (1, 0):
        w.S["run_save"] = mode
        w.run_start()
        assert w.runner.state == "design" and "compiling" not in w.output.toPlainText(), mode
    assert asked == ["prompt", "save"], asked
    w.S["run_save"] = 2
    done(w)
    # every form, class and user control template in one project: compiled, its forms loaded and unloaded
    w = MainWindow()
    w.show()
    p = w.project
    forms = []
    for kind in ("Form", "Class", "UserControl"):
        for text, (what, path) in TD.entries(w, kind):
            if what == "template":
                m = w.add_template_file(path, kind)
                assert m is not None, path
                if kind == "Form":
                    forms.append(m.name)
    mm = w.project.add_module("Module", "modMain")
    code(w, mm, "\n".join(["Sub Main()"] + [f"    Load {n}" for n in forms] + [f"    Unload {n}" for n in forms] +
                           ['    Open App.Path & "/out.txt" For Output As #1', '    Print #1, "ok"', "    Close #1",
                            "End Sub"]) + "\n")
    p.vbp.set("Startup", "Sub Main", quote=True)
    pdir = os.path.join(d, "all")
    os.makedirs(pdir)
    saves(*[os.path.join(pdir, m.rel) for m in p.modules], os.path.join(pdir, "All.vbp"))
    assert w.save_project_as()
    csrc, _ = compile_project([os.path.join(pdir, "All.vbp")])
    exe = build_exe(csrc, os.path.join(pdir, "prog"), find_runtime()) or os.path.join(pdir, "prog")
    subprocess.run([exe], cwd=pdir, timeout=120, env=dict(os.environ, QT_QPA_PLATFORM="offscreen", VBRT_NO_ERRBOX="1"))
    assert open(os.path.join(pdir, "out.txt")).read().strip() == "ok"
    done(w)
    # the project templates: a new project of each, not saved; saved and compiled
    w = MainWindow()
    w.show()
    prj = dict((t, c) for t, c in TD.entries(w, "Project"))
    for name, mods, compile_it in (("Data Project", ["frmDataEnv", "DataEnvironment1", "DataReport1"], True),
                                   ("VB Enterprise Edition Controls", ["Form1"], True),
                                   ("Addin", ["frmAddIn", "Connect"], False)):
        w.project.dirty = False
        for m in w.project.modules:
            m.dirty = False
        q = w.project_choice(prj[name])
        assert q is w.project and q.path is None and [m.name for m in q.modules] == mods, (name, q.modules)
        if name == "Addin":
            assert q.is_addin and q.name == "MyAddIn"
        if compile_it:
            pdir = os.path.join(d, name.replace(" ", "_"))
            os.makedirs(pdir)
            saves(*[os.path.join(pdir, m.rel) for m in q.modules], os.path.join(pdir, "P.vbp"))
            assert w.save_project_as()
            compile_project([os.path.join(pdir, "P.vbp")])
    # Add Project > Data Project twice: DataProject, DataProject2 in the group
    w.project.dirty = False
    for _ in range(2):
        w.add_project(project=w.project.from_template(prj["Data Project"][1]))
    names = [q.name for q in w.group.projects]
    assert names == ["MyAddIn", "DataProject", "DataProject2"], names
    # the start: New Project with New / Existing / Recent; Data Project
    for q in w.group.projects:
        q.dirty = False
        for m in q.modules:
            m.dirty = False
    w.group.dirty = False

    def start():
        dlg = w._last_startup
        dlg.list.setCurrentRow(9)                # (Data Project, after ActiveX Document Dll / Exe and Addin)
        dlg.b_open.click()
    _QT.singleShot(0, start)
    q = w.startup_dialog()
    assert q is not None and q.name == "DataProject" and w.group is None
    done(w)


def t_aitool22(d):
    """the VB 6 Add-In Toolbar (phase 22.1, VB6 oracle DEV-22/addins): loaded in the Add-In Manager, the toolbar "Add-In
    Toolbar" (View > Toolbars, the menu of the right button) with Add/Remove Toolbar Items; the add-ins chosen there get a
    button that runs them without loading them (the API Viewer opens, the Add-In Manager says nothing); Delete ("Are you
    sure ...?"), Browse... with a file that is not an add-in; an add-in of the user: OnConnection with ext_cm_External
    (the template shows its form, no command in Add-Ins); unloaded: the toolbar goes, its buttons are kept"""
    from lbstudio import addinhost as AH
    from lbstudio import resedit as R
    from lbstudio.aitoolbar import AddRemoveDialog, TITLE, TOOLBAR
    w = MainWindow()
    w.show()
    try:
        assert w.aitool.tb is None and any(n == R.AITOOL and desc for n, desc in R.ADDINS)
        names = [n for n, _ in R.ADDINS]
        for n in ("VB T-SQL Debugger", "Visual Component Manager 6.0", "Visual Modeler Add-In", R.TEMPMGR, R.WIZMGR):
            assert n in names, n
        am = R.AddInManagerDialog(w)
        row = [i for i, (n, _) in enumerate(am.rows) if n == "DTC Framework Registrar"][0]
        am.list.setCurrentCell(row, 0)
        assert not am.cb_loaded.isEnabled() and R.NOT_HERE.strip() in am.desc.toPlainText()
        am.state[R.AITOOL] = [True, False, False]
        am._ok()
        w.apply_addins()
        tb = w.aitool.tb
        assert tb is not None and tb.windowTitle() == TOOLBAR and tb.isVisible()
        acts = [a for a in tb.actions() if not a.isSeparator()]
        assert [a.text() for a in acts] == [TITLE] and tb.actions()[1].isSeparator()
        assert TOOLBAR in [a.text().replace("&", "") for a in w.m_toolbars.actions()]
        assert TOOLBAR in [a.text() for a in w.cmdbars.popup_menu().actions()]
        assert not w.menuBar().actions() or "Add-In Toolbar" not in str([a.text() for a in w.m_addins.actions()])
        # Add/Remove Toolbar Items
        dlg = AddRemoveDialog(w.aitool)
        listed = [dlg.list.item(i).text() for i in range(dlg.list.count())]
        assert R.APIVIEW in listed and R.PDW in listed and R.AITOOL not in listed, listed
        assert "DTC Framework Registrar" not in listed and "Source Code Control" not in listed
        assert listed == sorted(listed, key=str.lower)
        assert dlg.set_checked(R.APIVIEW) and dlg.set_checked(R.ADDIN)
        msgs, asked = [], []
        w.addin_message = lambda icon, title, text: msgs.append((title, text))
        w.addin_question = lambda title, text, cancel=False: asked.append(text) or "yes"
        bad = os.path.join(d, "notanaddin.exe")
        open(bad, "w").close()
        assert dlg.browse(bad) is None and msgs == [(TITLE, f"'{bad}' is not a Valid Add-In!")], msgs
        dlg.list.setCurrentRow(-1)
        dlg.list.clearSelection()
        assert not dlg.delete() and not asked              # (nothing chosen: nothing)
        i = listed.index(R.CBUILDER)
        dlg.list.setCurrentRow(i)
        assert dlg.delete() and asked == ["Are you sure you want to Delete this Add-In?"]
        assert R.CBUILDER not in [dlg.list.item(k).text() for k in range(dlg.list.count())]
        assert dlg.chosen() == [R.APIVIEW, R.ADDIN], dlg.chosen()
        w.S["aitool_items"] = dlg.chosen()
        w.S["aitool_deleted"] = sorted(dlg.deleted)
        w.aitool.fill()
        assert [a.toolTip() for a in tb.actions()[2:]] == [R.APIVIEW, R.ADDIN]
        assert all(not a.icon().isNull() for a in tb.actions()[2:])
        # a button: the add-in runs, not loaded
        assert w.aitool.press(R.APIVIEW)
        v = getattr(w, "_apiviewer", None)
        assert v is not None and v.isVisible() and not w.apiviewer_loaded and not w.a_apiview.isVisible()
        am = R.AddInManagerDialog(w)
        row = [i for i, (n, _) in enumerate(am.rows) if n == R.APIVIEW][0]
        assert am.list.item(row, 1).text() == ""
        am._ok()
        w.apply_addins()
        assert v.isVisible()                    # (not loaded, not closed by the Add-In Manager)
        v.close()
        # unloaded: the toolbar goes; loaded again: the same buttons
        am = R.AddInManagerDialog(w)
        am.state[R.AITOOL] = [False, False, False]
        am._ok()
        w.apply_addins()
        assert w.aitool.tb is None and TOOLBAR not in [a.text().replace("&", "") for a in w.m_toolbars.actions()]
        am = R.AddInManagerDialog(w)
        am.state[R.AITOOL] = [True, True, False]
        am._ok()
        w.apply_addins()
        assert [a.toolTip() for a in w.aitool.tb.actions()[2:]] == [R.APIVIEW, R.ADDIN] and w.S["addin_aitool_startup"]
        # an add-in of the user: the template, Make, its button: OnConnection with ext_cm_External
        w.new_project("Addin")
        tpl = os.path.join(d, "tpl")
        os.makedirs(tpl)
        saves(os.path.join(tpl, "frmAddIn.frm"), os.path.join(tpl, "Connect.Dsr"), os.path.join(tpl, "MyAddIn.vbp"),
              os.path.join(tpl, "MyAddIn.dll"))
        w.make_exe()
        wait(w, 600)
        reg = [a for a in AH.user_addins(w) if a["progid"] == "MyAddIn.Connect"]
        assert reg, w.output.toPlainText() if hasattr(w.output, "toPlainText") else ""
        dlg = AddRemoveDialog(w.aitool)
        assert dlg.browse(reg[0]["exe"]) == "My Add-In" and "My Add-In" in dlg.chosen()
        w.S["aitool_items"] = dlg.chosen()
        w.aitool.fill()
        assert [a.toolTip() for a in w.aitool.tb.actions()[2:]] == ["My Add-In", R.APIVIEW, R.ADDIN]
        assert w.aitool.press("My Add-In")
        t0 = time.time()
        while time.time() - t0 < 1:
            app.processEvents()
            time.sleep(0.02)
        h = w.addin_hosts.get("ext:myaddin.connect")
        assert h is not None and h.running() and not w.addin_errors, w.addin_errors
        assert AH.loaded_host(w, "MyAddIn.Connect") is None
        assert "My AddIn" not in [a.text() for a in w.m_addins.actions()]
        am = R.AddInManagerDialog(w)
        row = [i for i, (n, _) in enumerate(am.rows) if n == "My Add-In"][0]
        assert "Loaded" not in am.list.item(row, 1).text(), am.list.item(row, 1).text()
        w.aitool.press("My Add-In")             # (again: OnConnection again, the same program)
        assert w.addin_hosts.get("ext:myaddin.connect") is h and not w.addin_errors, w.addin_errors
        w.unload_user_addins(shutdown=True)
        assert not w.addin_hosts
        done(w)
    finally:
        w.S["user_addins"] = []
        w.S["aitool_items"] = []
        w.S["aitool_deleted"] = []
        w.S["addin_aitool_startup"] = False
        w.S.save()


def t_tempmgr22(d):
    """the VB 6 Template Manager (phase 22.2, VB6 oracle DEV-22/addins): loaded, Tools > Add Code Snippet / Add Menu /
    Add Control Set; "No VB Module active!", "Cannot contain add menus to 'Module1'!"; a snippet at the caret (a double
    click keeps the dialog open, Open closes it); the File Menu after the form's menus (the window grows), its code; the
    Mover ListBox at the top left with its pictures (the .frx of the form); the project compiles; the same menu again:
    an empty Menu1; the same controls again: "create a control array?" No -> names of their own"""
    import subprocess
    from PyQt6.QtCore import QTimer as _QT
    from lbstudio import resedit as R
    from lbstudio import templmgr as TM
    from lbvc.project.frx import FrxData
    from lbstudio.designer import geti
    w = MainWindow()
    w.show()
    app.processEvents()
    try:
        assert not w.a_snippet.isVisible()
        am = R.AddInManagerDialog(w)
        am.state[R.TEMPMGR] = [True, False, False]
        am._ok()
        w.apply_addins()
        tools = next(a.menu() for a in w.menuBar().actions() if a.text() == "&Tools").actions()
        i = tools.index(w.a_proc_attr)
        assert tools[i + 1].isSeparator() and tools[i + 2:i + 5] == [w.a_snippet, w.a_addmenu, w.a_ctlset]
        assert [a.text().replace("&", "") for a in tools[i + 2:i + 5]] == ["Add Code Snippet", "Add Menu",
                                                                           "Add Control Set"]
        assert tools[i + 5].isSeparator() and all(a.isVisible() and not a.icon().isNull() for a in tools[i + 2:i + 5])
        msgs = []
        w.addin_message = lambda icon, title, text: msgs.append((title, text))
        w.mdi.closeAllSubWindows()
        app.processEvents()
        assert TM.run(w, "code") is None and msgs[-1] == (TM.TITLE, "No VB Module active!"), msgs
        p = w.project
        w.add_module("Module")
        app.processEvents()
        mod = p.module("Module1")
        assert TM.active_module(w) is mod
        assert TM.run(w, "menu") is None and msgs[-1] == (TM.TITLE, "Cannot contain add menus to 'Module1'!")
        assert TM.run(w, "controls") is None and msgs[-1] == (TM.TITLE, "Cannot contain add controls to 'Module1'!")
        cw = w.code_windows[mod].widget()
        cw.set_text("Option Explicit\n\nPublic Sub Hello()\n    MsgBox \"hello\"\nEnd Sub\n")
        cw.editor.setCursorPosition(2, 0)           # (the empty line before Hello)
        seen = {}

        def snippet():
            dl = w._template_dialog
            seen["title"], seen["names"] = dl.windowTitle(), dl.names()
            dl.select("Center Form")
            dl.add()                                # a double click: in, the dialog stays
            seen["open"] = dl.isVisible()
            dl.select("INI Files")
            dl.open_b.click()
        _QT.singleShot(0, snippet)
        TM.run(w, "code")
        assert seen == {"title": "Add Code Snippet - Module1", "names": ["Center Form", "INI Files", "Resource Strings"],
                        "open": True}, seen
        text = cw.text()
        assert text.startswith("Option Explicit\n\n' Reads and writes the keys"), text[:200]
        assert "Attribute VB_Name" not in text and "Public Sub CenterForm(" in text and "Public Sub IniWrite(" in text
        assert text.index("Public Sub CenterForm(") > text.index("Option Explicit") and \
            text.index("Public Sub Hello()") > text.index("Public Sub CenterForm(")
        # the File Menu on Form1
        frm = p.module("Form1")
        dz = w.open_designer(frm)
        w.mdi.setActiveSubWindow(w.design_windows[frm])
        app.processEvents()
        assert TM.active_module(w) is frm
        ch = geti(dz.root, "ClientHeight", 0)

        def pick(name, *more):
            def go():
                dl = w._template_dialog
                seen["title"] = dl.windowTitle()
                seen["names"] = dl.names()
                dl.select(name)
                dl.open_b.click()
            _QT.singleShot(0, go)
        pick("File Menu")
        TM.run(w, "menu")
        assert seen["title"] == "Add Menu - Form1" and seen["names"] == ["Edit Menu", "File Menu", "Help Menu",
                                                                           "View Menu", "Window Menu"], seen
        menus = [c for c in dz.root.children if c.type_name == "Menu"]
        assert [c.name for c in menus] == ["mnuFile"] and [c.name for c in menus[0].children][:3] == \
            ["mnuFileNew", "mnuFileOpen", "mnuFileSave"]
        assert geti(dz.root, "ClientHeight", 0) == ch
        assert "Private Sub mnuFileExit_Click()" in frm.code_text()
        # the Mover ListBox
        pick("Mover ListBox")
        TM.run(w, "controls")
        assert seen["names"] == ["File Picker", "Mover ListBox", "OK Cancel Buttons"], seen
        names = {c.name: c for c in dz.all_controls()}
        for n in ("lstAvailable", "lstSelected", "cmdAdd", "cmdUp", "cmdDown", "lblAvailable"):
            assert n in names, n
        assert geti(names["lstAvailable"], "Left", -1) == 0 and geti(names["lblAvailable"], "Top", -1) == 0
        assert geti(names["cmdUp"], "Left", -1) == 5160 and isinstance(names["cmdUp"].prop("Picture").value, FrxData)
        assert sorted(it.ctl.name for it in dz.selection) == sorted(["lstAvailable", "lstSelected", "cmdAdd",
                                                                     "cmdAddAll", "cmdRemove", "cmdRemoveAll", "cmdUp",
                                                                     "cmdDown", "lblAvailable", "lblSelected"])
        assert "Private Sub cmdUp_Click()" in frm.code_text()
        # saved and compiled
        saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Project1.vbp"))
        w.save_project()
        assert os.path.getsize(os.path.join(d, "Form1.frx")) > 400
        cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(d, "Project1.vbp"),
                             "-o", os.path.join(d, "p1")], capture_output=True, text=True, timeout=900)
        assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
        # the same again (VB6: an empty Menu1; "create a control array?" No: names of their own)
        pick("File Menu")
        TM.run(w, "menu")
        menus = [c for c in dz.root.children if c.type_name == "Menu"]
        assert [c.name for c in menus] == ["mnuFile", "Menu1"] and dz.root.children[-1].prop("Caption").value == ""
        asked = []
        dz.ask_control_array = lambda n: asked.append(n) or False
        pick("Mover ListBox")
        TM.run(w, "controls")
        assert asked and "List1" in [c.name for c in dz.all_controls()] and "Command1" in [c.name for c in dz.all_controls()]
        done(w)
        # every other template of ours compiles: a new project, Form1 with the Edit, View, Help menus, the File
        # Picker and the OK / Cancel buttons, Module1 with Resource Strings
        w = MainWindow()
        w.show()
        app.processEvents()
        p = w.project
        frm = p.module("Form1")
        for name, path in TM.templates(w, "menu"):
            if name in ("Edit Menu", "View Menu", "Help Menu"):
                TM.add_template(w, "menu", frm, path)
        for name, path in TM.templates(w, "controls"):
            if name in ("File Picker", "OK Cancel Buttons"):
                TM.add_template(w, "controls", frm, path)
        w.add_module("Module")
        TM.add_template(w, "code", p.module("Module1"), dict(TM.templates(w, "code"))["Resource Strings"])
        d2 = os.path.join(d, "all")
        os.makedirs(d2)
        saves(os.path.join(d2, "Form1.frm"), os.path.join(d2, "Module1.bas"), os.path.join(d2, "Project1.vbp"))
        w.save_project()
        cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(d2, "Project1.vbp"),
                             "-o", os.path.join(d2, "p2")], capture_output=True, text=True, timeout=900)
        assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
        done(w)
    finally:
        w.S["addin_tempmgr_startup"] = False
        w.S.save()


def t_wizmgr22(d):
    """the VB 6 Wizard Manager (phase 22.3, VB6 oracle DEV-22/addins): loaded, Add-Ins > Wizard Manager...; without
    frmWizard: "No Wizard Form Found! ...", "'Project1' has been changed, proceed anyway?", Save New Wizard As..., the
    wizard project (our template) opened; the steps; a click puts a step in view; Add New Step before Finished! (Index,
    lblStep / imgStep, NUM_STEPS), Insert Step, Move Up / Down, Move All Steps Off Screen; Make: the add-in "My Wizard";
    the form of the wizard as a program: Next / Back through the 8 steps"""
    import subprocess
    from lbstudio import addinhost as AH
    from lbstudio import resedit as R
    from lbstudio import wizmgr as WM
    from lbstudio.designer import geti
    w = MainWindow()
    w.show()
    app.processEvents()
    try:
        assert not w.a_wizmgr.isVisible()
        am = R.AddInManagerDialog(w)
        am.state[R.WIZMGR] = [True, False, False]
        am._ok()
        w.apply_addins()
        acts = w.m_addins.actions()
        assert w.a_wizmgr.isVisible() and acts[acts.index(w.a_wizmgr) - 1].isSeparator()
        assert w.a_wizmgr.text() == "Wizard Manager..." and not w.a_wizmgr.icon().isNull()
        asked = []
        w.addin_question = lambda title, text, cancel=False: asked.append((title, text)) or "yes"
        w.project.dirty = True
        wz = os.path.join(d, "wiz")
        os.makedirs(wz)
        saves(os.path.join(wz, "MyWizard.vbp"))
        wm = WM.open_manager(w)
        assert asked == [(WM.TITLE, WM.NO_FORM), (WM.TITLE, "'Project1' has been changed, proceed anyway?")], asked
        assert wm.windowTitle() == "Wizard Manager" and [a.toolTip() for a in wm.actions_] == WM.BUTTONS
        p = w.project
        assert p.name == "MyWizard" and sorted(m.name for m in p.modules) == ["Connect", "frmWizard", "modWizard"]
        assert wm.steps() == WM.STEPS, wm.steps()
        frm = p.module("frmWizard")
        dz = w.open_designer(frm)

        def lefts():
            return [geti(f, "Left", 0) for f in WM.steps_of(dz.root)]
        assert lefts() == [WM.OFF] * 6
        wm.show_step(2)
        assert lefts() == [WM.OFF, WM.OFF, 0, WM.OFF, WM.OFF, WM.OFF]
        wm.ask_name = lambda: "Options"
        wm.add_step()
        assert wm.steps() == ["Introduction Screen", "Step 1", "Step 2", "Step 3", "Step 4", "Options", "Finished!"]
        fr = WM.steps_of(dz.root)
        assert [geti(f, "Index", -1) for f in fr] == list(range(7)) and lefts()[5] == 0
        assert [c.name for c in fr[5].children] == ["lblStep", "imgStep"] and geti(fr[5].children[0], "Index", -1) == 6
        assert "Const NUM_STEPS = 7" in frm.code_text()
        wm.list.setCurrentRow(1)
        wm.ask_name = lambda: "Welcome"
        wm.insert_step()
        assert wm.steps()[:3] == ["Introduction Screen", "Welcome", "Step 1"] and "Const NUM_STEPS = 8" in frm.code_text()
        wm.list.setCurrentRow(1)
        wm.move_down()
        assert wm.steps()[:3] == ["Introduction Screen", "Step 1", "Welcome"] and wm.list.currentRow() == 2
        wm.move_up()
        assert wm.steps()[:3] == ["Introduction Screen", "Welcome", "Step 1"]
        wm.list.setCurrentRow(-1)
        assert wm.insert_step() is None                 # (nothing chosen: nothing)
        wm.move_off()
        assert lefts() == [WM.OFF] * 8
        # Make: the add-in, in the Add-In Manager; its button / External start
        saves(os.path.join(wz, "MyWizard.dll"))
        w.save_project()
        w.make_exe()
        wait(w, 600)
        reg = [a for a in AH.user_addins(w) if a["progid"] == "MyWizard.Connect"]
        assert reg and reg[0]["name"] == "My Wizard", (AH.user_addins(w), w.output.toPlainText()[-2000:]
                                                        if hasattr(w.output, "toPlainText") else "")
        h = AH.run_external(w, "MyWizard.Connect")
        t0 = time.time()
        while time.time() - t0 < 1:
            app.processEvents()
            time.sleep(0.02)
        assert h is not None and h.running() and not w.addin_errors, w.addin_errors
        w.unload_user_addins(shutdown=True)
        # the form of the wizard in a program of its own: Next / Back
        t = os.path.join(d, "t")
        os.makedirs(t)
        for fn in ("Wizard.frm", "Wizard.frx"):
            shutil.copy(os.path.join(wz, fn), t)
        with open(os.path.join(t, "T.vbp"), "w", newline="\r\n") as f:
            f.write('Type=Exe\nForm=Wizard.frm\nModule=modTest; T.bas\nStartup="Sub Main"\nName="T"\n')
        with open(os.path.join(t, "T.bas"), "w", newline="\r\n") as f:
            f.write('Attribute VB_Name = "modTest"\nSub Main()\n    Dim f As Integer, i As Integer\n    f = FreeFile\n'
                    '    Open App.Path & "/out.txt" For Output As #f\n    Load frmWizard\n'
                    '    Print #f, frmWizard.Caption\n    For i = 1 To 8\n        frmWizard.cmdNext.Value = True\n'
                    '        Print #f, frmWizard.Caption & "|" & frmWizard.cmdNext.Enabled\n    Next\n'
                    '    frmWizard.cmdBack.Value = True\n    Print #f, frmWizard.Caption\n    Unload frmWizard\n'
                    '    Close #f\nEnd Sub\n')
        cp = subprocess.run([sys.executable, os.path.join(ROOT, "compiler", "lbvc.py"), os.path.join(t, "T.vbp"),
                             "-o", os.path.join(t, "t")], capture_output=True, text=True, timeout=900)
        assert cp.returncode == 0, (cp.stdout[-3000:], cp.stderr[-3000:])
        subprocess.run([os.path.join(t, "t")], cwd=t, timeout=60, capture_output=True,
                       env=dict(os.environ, QT_QPA_PLATFORM="offscreen"))
        out = open(os.path.join(t, "out.txt")).read().replace("\r\n", "\n").split("\n")
        assert out[:9] == ["My Wizard - Introduction Screen", "My Wizard - Welcome|True", "My Wizard - Step 1|True",
                           "My Wizard - Step 2|True", "My Wizard - Step 3|True", "My Wizard - Step 4|True",
                           "My Wizard - Options|True", "My Wizard - Finished!|False", "My Wizard - Finished!|False"], out
        assert out[9] == "My Wizard - Options", out
        done(w)
    finally:
        w.S["user_addins"] = []
        w.S["addin_wizmgr_startup"] = False
        w.S.save()


def t_xtab26(d):
    """crosstab queries in the IDE (phase 26): Run of the Query Designer shows a TRANSFORM ... PIVOT (a column for each
    value of the PIVOT), VisData's SQL Statement window opens one (Execute: "Cannot execute a select query.", then the
    rows), Save keeps it as a QueryDef and a query of it runs"""
    settings.S["data_links"] = []
    w = MainWindow()
    w.show()
    db = _qd_db(w, d)
    cs = f"Provider=Microsoft.Jet.OLEDB.4.0;Data Source={db}"
    # ---- the Query Designer of a command: Run
    w.add_module("DataEnvironment")
    dem = w.project.module("DataEnvironment1")
    de = w.design_windows[dem].widget()
    de.cpage.show_conn(de.model.conns[0])
    de.cpage.cs.setText(cs)
    de.cpage.apply()
    de.add_command(False)
    cmd = de.model.cmds[0]
    de.mpage.show_cmd(cmd)
    q = de.sql_builder(cmd)
    q.quiet = True
    q.set_sql("TRANSFORM Sum(Freight) SELECT CustID FROM Orders GROUP BY CustID PIVOT OrderID")
    assert q.run() == 2, q.last_message
    r = q.results
    heads = [r.horizontalHeaderItem(j).text() for j in range(r.columnCount())]
    assert heads == ["CustID", "10", "11", "12"], heads
    assert [r.item(0, 0).text(), r.item(1, 0).text()] == ["ALFKI", "AROUT"]
    assert r.item(0, 1).text().replace(",", ".").startswith("100.5") and r.item(1, 3).text().replace(",", ".").startswith("7.25")
    q.set_sql("TRANSFORM Count(*) SELECT City FROM Customers GROUP BY City PIVOT Name IN ('Alfreds', 'Nobody')")
    assert q.run() == 2
    heads = [r.horizontalHeaderItem(j).text() for j in range(r.columnCount())]
    assert heads == ["City", "Alfreds", "Nobody"], heads
    # ---- VisData: the SQL Statement window, Save, a query of the saved crosstab
    vd = w.visual_data_manager()
    vd.quiet = True
    db2 = os.path.join(d, "vx.mdb")
    vd.answers = [db2]
    assert vd.new_mdb(70) and vd.s.db is not None
    vd.s.db.call("Execute", "CREATE TABLE Sales (ID COUNTER, Region TEXT(20), Product TEXT(20), Qty LONG)")
    for row in ("'East', 'Apple', 10", "'East', 'Pear', 5", "'West', 'Apple', 7", "'North', 'Plum', 3"):
        vd.s.db.call("Execute", f"INSERT INTO Sales (Region, Product, Qty) VALUES ({row})")
    xt = "TRANSFORM Sum(Qty) SELECT Region FROM Sales GROUP BY Region PIVOT Product"
    vd.sqlwin.text.setPlainText(xt)
    vd.answers = [False]                        # (not a pass-through query)
    f = vd.sqlwin.execute()
    assert f is not None and f.nrows == 3, vd.messages
    names = [f.rs.get("Fields", i).get("Name") for i in range(f.rs.get("Fields").get("Count"))]
    assert names == ["Region", "Apple", "Pear", "Plum"], names
    assert f.rs.get("Updatable") is False
    f.close_form()
    vd.answers = ["Xt", False]
    assert vd.sqlwin.save() == "Xt"
    assert vd.s.db.get("QueryDefs", "Xt").get("SQL").startswith("TRANSFORM Sum(Qty)\r\nSELECT Region")
    vd.sqlwin.text.setPlainText("SELECT * FROM Xt WHERE Region <> 'West' ORDER BY Region DESC")
    vd.answers = [False]
    f = vd.sqlwin.execute()
    assert f is not None and f.nrows == 2 and f.rs.get("Fields", "Region").get("Value") == "North", vd.messages
    f.close_form()


def t_wless29(d):
    """the Windowless Controls (MSWLESS.OCX, phase 29): forms the VB6 IDE wrote (VB6 oracles DEV-29 w0 the Toolbox
    defaults, w0b / w0c / w0d other values, lists, fonts, pictures) open in the designer and are written again byte
    for byte (the .frm, and the .frx written anew); the nine controls of a double click in the Toolbox as VB6 writes
    them; the Properties window of VB6; the List page of a WLList writes its items, their ItemData and ListCount"""
    from lbstudio.ocxpages import OcxPagesDialog, pages_of
    src = os.path.join(HERE, "wl29")
    vbp = 'Type=Exe\r\nObject={CFC13920-9EF4-11D0-B72F-0000C04D4C0A}#6.0#0; MSWLESS.OCX\r\nForm=%s\r\nStartup="Form1"\r\n' \
          'Name="WL"\r\n'
    for sub, frm in (("w0", "Form1"), ("w0b", "Form1b"), ("w0b", "Form1c"), ("w0c", "Form1c"), ("w0d", "Form1d")):
        pd = os.path.join(d, sub + frm)
        os.makedirs(pd)
        for ext in (".frm", ".frx"):
            shutil.copy(os.path.join(src, sub, frm + ext), pd)
        with open(os.path.join(pd, "WL.vbp"), "w", newline="") as fh:
            fh.write(vbp % (frm + ".frm"))
        w = MainWindow()
        w.show()
        w.open_project(os.path.join(pd, "WL.vbp"))
        m = next(x for x in w.project.modules if x.is_form)
        w.open_designer(m)
        app.processEvents()
        m.save(os.path.join(pd, "out", "X.frm"))        # another name: the .frx is written anew
        frm_b = open(os.path.join(pd, "out", "X.frm"), "rb").read().replace(b'"X.frx"', f'"{frm}.frx"'.encode())
        assert frm_b == open(os.path.join(pd, frm + ".frm"), "rb").read(), (sub, frm)
        assert open(os.path.join(pd, "out", "X.frx"), "rb").read() == open(os.path.join(pd, frm + ".frx"), "rb").read(), \
            (sub, frm)
        for x in w.project.modules:
            x.dirty = False
        done(w)
    # ---- a double click on each button of the Toolbox (VB6 oracle w0; the WLCombo's ListCount: 0, VB6's is random)
    w = MainWindow()
    w.show()
    p = w.project
    f = w.current_designer()
    p.set_components(["MSWLess"])
    from lbstudio.designer import set_prop
    set_prop(f.root, "ClientWidth", 7995)
    set_prop(f.root, "ClientHeight", 6000)
    for t in ("WLText", "WLFrame", "WLCommand", "WLCheck", "WLOption", "WLCombo", "WLList", "WLHScroll", "WLVScroll"):
        f.add_default("MSWLess." + t)
    nd = os.path.join(d, "new")
    f.module.save(os.path.join(nd, "Form1.frm"))
    got = open(os.path.join(nd, "Form1.frm"), "rb").read().decode("cp1252")
    exp = open(os.path.join(src, "w0", "Form1.frm"), "rb").read().decode("cp1252").replace("-19492", "0")
    gb, eb = (s[s.index("   Begin MSWLess"):s.rindex("   End") + 6] for s in (got, exp))
    assert gb == eb, "\n".join(a + " | " + b for a, b in zip(eb.splitlines(), gb.splitlines()) if a != b)
    assert 'Object = "{CFC13920-9EF4-11D0-B72F-0000C04D4C0A}#6.0#0"; "MSWLESS.OCX"' in got
    assert open(os.path.join(nd, "Form1.frx"), "rb").read() == open(os.path.join(src, "w0", "Form1.frx"), "rb").read()
    # ---- the Properties window of VB6 (DEV-29 props)
    assert [q.name for q in V.props_of("WLFrame")] == [
        "(Name)", "Appearance", "BackColor", "BorderStyle", "Caption", "DragIcon", "DragMode", "Enabled", "Font",
        "ForeColor", "Height", "HelpContextID", "Index", "Left", "MouseIcon", "MousePointer", "OLEDropMode", "TabIndex",
        "Tag", "ToolTipText", "Top", "Visible", "WhatsThisHelpID", "Width"]
    assert [q.name for q in V.props_of("WLHScroll")] == [
        "(Name)", "CausesValidation", "DragIcon", "DragMode", "Enabled", "Height", "HelpContextID", "Index",
        "LargeChange", "Left", "Max", "Min", "MouseIcon", "MousePointer", "SmallChange", "TabIndex", "TabStop", "Tag",
        "ToolTipText", "Top", "Value", "Visible", "WhatsThisHelpID", "Width"]
    assert "Group" in [q.name for q in V.props_of("WLOption")] and V.enum_items(V.prop_def("WLList", "Style")) == \
        [(0, "wllStandard"), (1, "wllCheckbox")]
    # ---- the pages: General / List / Color / Font of a WLList (VB6 oracle DEV-29 ppcap); the List page
    assert [x for x in pages_of("WLList")["pages"]][2:] == ["StdColor", "StdFont"]
    lst = next(c for c in f.root.walk() if c.name == "WLList1")
    w.props.show_object(f.module, f, lst)
    w.props.commit(V.prop_def("WLList", "Sorted"), True)
    dlg = OcxPagesDialog(w, f, lst)
    assert [dlg.tabs.tabText(i) for i in range(dlg.tabs.count())] == ["General", "List", "Color", "Font"]
    from PyQt6.QtWidgets import QPlainTextEdit
    boxes = dlg.tabs.widget(1).findChildren(QPlainTextEdit)
    assert len(boxes) == 2, boxes
    boxes[0].setPlainText("gamma\nalpha\nbeta")
    boxes[1].setPlainText("9\n7\n5")
    dlg.ok()
    f.module.save(os.path.join(nd, "L.frm"))
    frm2 = open(os.path.join(nd, "L.frm"), "rb").read().decode("cp1252")
    blk = frm2[frm2.index("   Begin MSWLess.WLList WLList1"):]
    blk = blk[:blk.index("\n   End")]
    assert "      Sorted          =   -1  'True\r\n      ListCount       =   3\r\n      IntegralHeight  =   -1  'True" in blk, blk
    frx = open(os.path.join(nd, "L.frx"), "rb").read()
    want = open(os.path.join(src, "w0b", "Form1c.frx"), "rb").read()[:0x50]    # alpha 7, beta 5, gamma 9 (VB6)
    assert want in frx, frx
    for x in p.modules:
        x.dirty = False
    done(w)


OLD30_OBJ = [("{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}", "THREED32.OCX"), ("{7A080CC8-26E2-101B-AEBD-04021C009402}", "GAUGE32.OCX"),
             ("{0842D103-1E19-101B-9AAF-1A1626551E7C}", "GRAPH32.OCX"), ("{A8B3B723-0B5A-101B-B22E-00AA0037B2FC}", "GRID32.OCX"),
             ("{BE4F3AC8-AEC9-101A-947B-00DD010F7B46}", "MSOUTL32.OCX"), ("{B16553C3-06DB-101B-85B2-0000C009BE81}", "SPIN32.OCX"),
             ("{F72CC888-5ADC-101B-A56C-00AA003668DC}", "ANIBTN32.OCX"), ("{B9D22273-0C24-101B-AEBD-04021C009402}", "KEYSTA32.OCX")]


def t_old30(d):
    """the old controls of the VB6 CD (phase 30: THREED32, GAUGE32, GRAPH32, GRID32, MSOUTL32, SPIN32, ANIBTN32,
    KEYSTA32): forms the VB6 IDE wrote (VB6 oracles DEV-30 d0 the Toolbox defaults, d1 / d2 other values, d3 pictures
    and fonts) open in the designer and are written again byte for byte (the .frm, and the .frx written anew); the
    thirteen controls of a double click in the Toolbox as VB6 writes them; the Properties window writes as VB6"""
    src = os.path.join(HERE, "td30")
    vbp = "Type=Exe\r\n" + "".join("Object=%s#1.0#0; %s\r\n" % o for o in OLD30_OBJ) + \
        'Form=%s\r\nStartup="Form1"\r\nName="OLD"\r\n'
    for sub, frm in (("d0", "Form1"), ("d1", "Form1b"), ("d2", "Form1b"), ("d3", "Form1b"), ("d4", "Form1b")):
        pd = os.path.join(d, sub)
        os.makedirs(pd)
        for ext in (".frm", ".frx"):
            if os.path.exists(os.path.join(src, sub, frm + ext)):     # (d4: the data of the Graph, no .frx)
                shutil.copy(os.path.join(src, sub, frm + ext), pd)
        with open(os.path.join(pd, "OLD.vbp"), "w", newline="") as fh:
            fh.write(vbp % (frm + ".frm"))
        w = MainWindow()
        w.show()
        w.open_project(os.path.join(pd, "OLD.vbp"))
        m = next(x for x in w.project.modules if x.is_form)
        w.open_designer(m)
        app.processEvents()
        m.save(os.path.join(pd, "out", "X.frm"))        # another name: the .frx is written anew
        frm_b = open(os.path.join(pd, "out", "X.frm"), "rb").read().replace(b'"X.frx"', f'"{frm}.frx"'.encode())
        exp = open(os.path.join(pd, frm + ".frm"), "rb").read()
        assert frm_b == exp, (sub, "\n".join(a + " | " + b for a, b in zip(exp.decode("cp1253").splitlines(),
                                                                       frm_b.decode("cp1253").splitlines()) if a != b))
        assert not os.path.exists(os.path.join(pd, frm + ".frx")) or \
            open(os.path.join(pd, "out", "X.frx"), "rb").read() == open(os.path.join(pd, frm + ".frx"), "rb").read(), sub
        for x in w.project.modules:
            x.dirty = False
        done(w)
    # ---- a double click on each button of the Toolbox (VB6 oracle d0, a Greek Windows: Charset 161)
    w = MainWindow()
    w.show()
    p = w.project
    p.encoding = "cp1253"
    f = w.current_designer()
    p.set_components(["Threed", "GaugeLib", "GraphLib", "MSGrid", "MSOutl", "Spin", "AniBtn", "KeyStatLib"])
    from lbstudio.designer import set_prop
    set_prop(f.root, "ClientWidth", 9990)
    set_prop(f.root, "ClientHeight", 7500)
    order = ["Threed.SSCheck", "Threed.SSFrame", "Threed.SSCommand", "Threed.SSPanel", "Threed.SSOption",
             "Threed.SSRibbon", "GaugeLib.Gauge", "GraphLib.Graph", "MSGrid.Grid", "MSOutl.Outline", "Spin.SpinButton",
             "AniBtn.AniPushButton", "KeyStatLib.MhState"]
    for t in order:
        f.add_default(t)
    nd = os.path.join(d, "new")
    f.module.save(os.path.join(nd, "Form1.frm"))
    got = open(os.path.join(nd, "Form1.frm"), "rb").read().decode("cp1253")
    exp = open(os.path.join(src, "d0", "Form1.frm"), "rb").read().decode("cp1253")

    def blocks(s):
        out = {}
        for b in s.split("\r\n   Begin ")[1:]:
            b = b[:b.index("\r\n   End")]
            out[b.split()[1]] = b
        return out
    gb, eb = blocks(got), blocks(exp)
    assert sorted(gb) == sorted(eb), (sorted(gb), sorted(eb))
    for k in eb:
        assert gb[k] == eb[k], (k, "\n".join(a + " | " + b for a, b in zip(eb[k].splitlines(), gb[k].splitlines())
                                             if a != b))
    for o in OLD30_OBJ:
        assert 'Object = "%s#1.0#0"; "%s"' % o in got, o
    frx = open(os.path.join(nd, "Form1.frx"), "rb").read()
    want = open(os.path.join(src, "d0", "Form1.frx"), "rb").read()
    assert sorted([frx[:0x1C], frx[0x1C:]]) == sorted([want[:0x1C], want[0x1C:]]) or frx == want, frx
    # ---- the Properties window writes as the .ocx (VB6 oracles d1 / d2): the order of the control, a True always,
    # the colours as numbers, the enums without their names
    pnl = next(c for c in f.root.walk() if c.name == "SSPanel1")
    w.props.show_object(f.module, f, pnl)
    w.props.commit(V.prop_def("SSPanel", "FloodType"), 1)
    w.props.commit(V.prop_def("SSPanel", "RoundedCorners"), True)
    w.props.commit(V.prop_def("SSPanel", "ForeColor"), 255)
    w.props.commit(V.prop_def("SSPanel", "BevelWidth"), 3)
    f.module.save(os.path.join(nd, "P.frm"))
    s = open(os.path.join(nd, "P.frm"), "rb").read().decode("cp1253")
    blk = blocks(s)["SSPanel1"]
    assert '      Caption         =   "SSPanel1"\r\n      ForeColor       =   255\r\n      BackColor       =   15790320\r\n' \
           '      BeginProperty Font' in blk, blk
    assert "      EndProperty\r\n      BevelWidth      =   3\r\n      RoundedCorners  =   -1  'True\r\n" \
           "      FloodType       =   1" in blk, blk
    assert [q.name for q in V.props_of("SSRibbon")][:6] == ["(Name)", "Autosize", "BackColor", "BevelWidth",
                                                            "DragIcon", "DragMode"]
    # ---- the property pages of the .ocx (VB6 oracle DEV-30 ppcap): the old stock pages are Fonts / Colors / Pictures
    from lbstudio.ocxpages import OcxPagesDialog
    dlg = OcxPagesDialog(w, f, pnl)
    assert [dlg.tabs.tabText(i) for i in range(dlg.tabs.count())] == ["General", "3D Effects", "Fonts", "Colors",
                                                                      "Pictures"]
    dlg.reject()
    # ---- the designer draws them (old30look): no box with the name of the class
    from lbstudio import old30look
    assert {"SSPanel", "Gauge", "Graph", "Grid", "Outline"} <= old30look.TYPES
    for x in p.modules:
        x.dirty = False
    done(w)


def t_uc31(d):
    """the UserConnection designer of RDO (phase 31): the .dsr VB6 wrote (VB6 oracles DEV-31 d0 the connection,
    d1 two queries of SQL, d2 a DSN and a stored procedure, d3 directions, KeysetSize, BindThreshold, no Prepare,
    ServerName, Always, Use None) open in the designer and are written again byte for byte; a new one made as in
    VB6 (More ActiveX Designers, its property dialogs) is the d1 of VB6; its references, events, members, menus"""
    from lbstudio import conndesign as CD, connmodel as CM, intellisense as IS, vbtypes
    src = os.path.join(HERE, "td31")
    refs = "Reference=" + CM.REF_RUNMODE + "\r\nDesigner=%s\r\nReference=" + CM.REF_RDO + "\r\n"
    for sub, dsr in (("d0", "UserConnection1"), ("d1", "UserConnection1"), ("d2", "UserConnection2"),
                     ("d3", "UserConnection1")):
        pd = os.path.join(d, sub)
        os.makedirs(pd)
        shutil.copy(os.path.join(src, sub, dsr + ".Dsr"), pd)
        open(os.path.join(pd, dsr + ".DCA"), "wb").write(b"cache")
        with open(os.path.join(pd, "UC.vbp"), "w", newline="") as fh:
            fh.write("Type=Exe\r\n" + refs % (dsr + ".Dsr") + 'Startup="Sub Main"\r\nName="UC"\r\n')
        w = MainWindow()
        w.show()
        w.open_project(os.path.join(pd, "UC.vbp"))
        m = w.project.module(dsr)
        assert m.kind == "Designer" and m.designer_kind == "UserConnection", (sub, m.kind, m.designer_kind)
        dz = w.open_designer(m)
        app.processEvents()
        assert type(dz).__name__ == "ConnDesigner", type(dz)
        assert dz.tree.topLevelItem(0).text(0) == dsr
        assert [dz.tree.topLevelItem(0).child(i).text(0) for i in range(dz.tree.topLevelItem(0).childCount())] == \
            [q.name for q in dz.model.queries]
        n = len(dz.model.queries)
        assert dz.status.text() == ("1 Query" if n == 1 else f"{n} Queries"), dz.status.text()
        assert os.path.exists(os.path.join(pd, dsr + ".DCA"))
        dz.changed()                            # written again by the designer: its .DCA goes (VB6 makes it again)
        assert not os.path.exists(os.path.join(pd, dsr + ".DCA"))
        m.save(os.path.join(pd, "out", dsr + ".Dsr"))
        got = open(os.path.join(pd, "out", dsr + ".Dsr"), "rb").read()
        exp = open(os.path.join(src, sub, dsr + ".Dsr"), "rb").read()
        assert got == exp, (sub, "\n".join(a + " | " + b for a, b in zip(exp.decode("cp1252").splitlines(),
                                                                         got.decode("cp1252").splitlines()) if a != b))
        m.dirty = False
        done(w)
    # ---- a new one, as VB6 made d1 (DEV-31): More ActiveX Designers > Microsoft UserConnection, its properties
    answers = []
    CD.ask = lambda parent, text: (answers.append(text), True)[1]
    CD.tell = lambda parent, text: answers.append(text)
    from lbstudio import settings
    settings.S["uc_show_props"] = True
    settings.S["uc_prompt_delete"] = True
    w = MainWindow()
    w.show()
    p = w.project
    assert w.a_add_userconn.text() == "Microsoft UserConnection" and w.a_add_userconn.isEnabled()
    assert w.m_more_designers.menuAction().isEnabled()
    w.a_add_userconn.trigger()
    app.processEvents()
    m = p.module("UserConnection1")
    assert m is not None and m.designer_kind == "UserConnection"
    keys = [(k.strip(), (v or "").split("#")[0]) for k, v in p.vbp.entries if v is not None and k.strip() in ("Reference", "Designer")]
    assert keys[-3:] == [("Reference", CM.REF_RUNMODE.split("#")[0]), ("Designer", "UserConnection1.Dsr"),
                         ("Reference", CM.REF_RDO.split("#")[0])], keys
    dz = w.design_windows[m].widget()
    dlg = dz.dialog                             # the properties of the connection at once (VB6)
    assert type(dlg).__name__ == "ConnDialog" and dlg.windowTitle() == "UserConnection1 Properties"
    assert [dlg.tabs.tabText(i) for i in range(3)] == ["Connection", "Authentication", "Miscellaneous"]
    assert [dlg.prompt.itemText(i) for i in range(3)] == ["Always", "Never", "Only when needed"]
    assert dlg.prompt.currentText() == "Only when needed" and dlg.login.text() == "15" and dlg.qtimeout.text() == "30"
    assert [dlg.cursor.itemText(i) for i in range(5)] == CM.CURSORS and dlg.cursor.currentIndex() == 0
    dlg.use_custom.setChecked(True)
    dlg.driver.setEditText("SQLite3 ODBC Driver")
    dlg.attrs.setText("Database=Z:\\VB-TESTS\\DEV-31\\uc.db")
    dlg.user.setText("tester")
    dlg.prompt.setCurrentIndex(1)
    dlg.run_persist.setChecked(True)
    dlg.design_persist.setChecked(True)
    dlg.login.setText("20")
    dlg.qtimeout.setText("40")
    dlg.cursor.setCurrentIndex(3)
    dlg.ok()
    assert answers == [] and not dlg.isVisible()          # (no queries yet: nothing asked)
    q = dz.insert_query()
    assert q.name == "Query1" and q.timeout == 40 and dz.status.text() == "1 Query"
    dlg = dz.dialog
    assert type(dlg).__name__ == "QueryDialog" and dlg.windowTitle() == "Query1 Properties"
    assert [dlg.tabs.tabText(i) for i in range(3)] == ["General", "Parameters", "Advanced"]
    dlg.name.setText("qByYear")
    dlg.by_sql.setChecked(True)
    dlg.sql.setPlainText("SELECT Au_ID, Author, YearBorn FROM Authors WHERE YearBorn > ? ORDER BY Au_ID")
    dlg.tabs.setCurrentIndex(1)
    assert [dlg.plist.item(i).text() for i in range(dlg.plist.count())] == ["Param1"]
    assert dlg.podbc.currentData() == 4 and dlg.pvb.currentData() == 3   # (no driver here: SQL_INTEGER, as VB6)
    assert [dlg.pdir.itemText(i) for i in range(4)] == CM.DIRECTIONS
    assert dlg.podbc.count() == 23 and dlg.pvb.count() == 10
    dlg.pname.setText("pYear")
    dlg.tabs.setCurrentIndex(2)
    assert dlg.bind.text() == "1024" and dlg.rowset.text() == "100" and dlg.prepare.isChecked()
    dlg.maxrows.setText("10")
    dlg.rowset.setText("50")
    dlg.ok()
    assert dz.model.queries[0].name == "qByYear" and dz.tree.topLevelItem(0).child(0).text(0) == "qByYear"
    q = dz.insert_query()
    dlg = dz.dialog
    dlg.name.setText("qTitles")
    dlg.sql.setPlainText("SELECT Title, Yr FROM Titles WHERE Au_ID = ? AND Yr >= ? ORDER BY Yr")
    dlg.tabs.setCurrentIndex(1)
    for row, vbt in ((0, 8), (1, 3)):          # (the SQLite driver of VB6 gave SQL_WLONGVARCHAR)
        dlg.plist.setCurrentRow(row)
        dlg.podbc.setCurrentIndex(dlg.podbc.findData(-10))
        dlg.pvb.setCurrentIndex(dlg.pvb.findData(vbt))
    dlg.ok()
    assert dz.status.text() == "2 Queries"
    d1 = os.path.join(d, "new")
    m.save(os.path.join(d1, "UserConnection1.Dsr"))
    got = open(os.path.join(d1, "UserConnection1.Dsr"), "rb").read().decode("cp1252")
    exp = open(os.path.join(src, "d1", "UserConnection1.Dsr"), "rb").read().decode("cp1252")
    cut = lambda s: [x for x in s.split("\r\n") if "TypeLibGuid" not in x and "TypeInfoGuid" not in x]
    exp_head = cut(exp[:exp.index("Attribute VB_Exposed = False") + 28])
    got_head = cut(got[:got.index("Attribute VB_Exposed = False") + 28])
    assert got_head == exp_head, "\n".join(a + " | " + b for a, b in zip(exp_head, got_head) if a != b)
    # ---- changing the connection with queries: VB6 asks
    dz.select("")
    dlg = dz.properties()
    dlg.server.setText("srv1")
    dlg.ok()
    assert answers == [CD.MSG_CHANGE] and dz.model.server == "srv1"
    # ---- a name that is not one, two queries of a name; delete asks
    dz.select("qTitles")
    dlg = dz.properties()
    dlg.name.setText("2bad")
    assert dlg.apply() is False and answers[-1] == CD.MSG_BADNAME
    dlg.name.setText("QBYYEAR")
    assert dlg.apply() is False and answers[-1] == CD.MSG_SAMENAME
    dlg.reject()
    CD.ask = lambda parent, text: (answers.append(text), False)[1]
    assert dz.delete() is False and len(dz.model.queries) == 2 and answers[-1] == CD.MSG_DELETE
    CD.ask = lambda parent, text: (answers.append(text), True)[1]
    assert dz.delete() is True and [q.name for q in dz.model.queries] == ["qByYear"]
    menu = dz._menu(dz.tree.rect().center())
    assert [a.text() for a in menu.actions() if not a.isSeparator()] == \
        ["&Rename Query", "&Delete", "&View Code", "&Debug Stored Procedure", "Insert &Query",
         "&Insert Multiple Queries", "&Properties"], [a.text() for a in menu.actions()]
    menu.close()
    tips = [a.toolTip() for a in dz.actions_]
    assert tips == ["Insert Query", "Insert Multiple Queries", "View Code", "Delete Query", "Properties", "Preferences"], tips
    # ---- stored procedures (Insert Multiple Queries) with the driver's answer given here
    dz.proc_params = lambda proc: [CM.UcParam("pYear", None, 0, 4, 3), CM.UcParam("Author", None, 0, 12, 8)]
    made = dz.insert_procs(["qByYear", "spOne"])
    assert [q.name for q in made] == ["qByYear1", "spOne"], [q.name for q in made]
    assert made[1].sql == "{ CALL spOne(?, ?) }" and made[1].proc == "spOne"
    assert CD.call_syntax("p", [CM.UcParam("r", None, 3), CM.UcParam("a")]) == "{ ? = CALL p(?) }"
    dz.dialog.reject()
    # ---- the driver at design time: the database next to the project (a Windows path), the types of the ?
    import sqlite3
    import subprocess
    db = sqlite3.connect(os.path.join(d, "uc.db"))
    db.execute("CREATE TABLE Authors (Au_ID INTEGER, Author VARCHAR(50), YearBorn INTEGER)")
    db.commit()
    db.close()
    dz.project_dir = lambda: d
    assert CD.design_cs(dz.model.connect(), d) == \
        "DRIVER={SQLite3 ODBC Driver};SERVER=srv1;UID=tester;PWD=;Database=" + os.path.join(d, "uc.db")
    assert CD.design_cs("DSN=x;DBQ=Z:\\no\\such.mdb", d) is None      # (no empty database made by the driver)
    r = subprocess.run(["odbcinst", "-q", "-d"], capture_output=True, text=True)
    if "SQLite3 ODBC Driver" in r.stdout:
        assert dz.param_types("SELECT * FROM Authors WHERE Au_ID = ? AND Author = ?") == [-10, -10]
    # ---- the code window: the object UserConnection and its events (VB6's procedures)
    cw = w.open_code(m)
    objs = [cw.obj_box.itemText(i) for i in range(cw.obj_box.count())]
    assert "UserConnection" in objs, objs
    evs = [e for e, _ in vbtypes.events("UserConnection")]
    assert evs == ["BeforeConnect", "Connect", "Disconnect", "Initialize", "QueryComplete", "QueryTimeout",
                   "Terminate", "WillExecute"], evs
    # ---- IntelliSense: the queries are methods, the members of the connection
    names = {x.name for x in IS.IntelliSense(p).members_of(("module", m), None)}
    assert {"qByYear", "spOne", "EstablishConnection", "LastQueryResults", "rdoQueries", "Connect"} <= names, names
    w.add_module("Module")
    code(w, p.module("Module1"), "Sub Main()\n    Dim u As New UserConnection1\n    u.qByYear 1960\nEnd Sub\n")
    for x in p.modules:
        x.dirty = False
    p.dirty = False
    done(w)



def _vdt_quiet(V, told, answers=None):
    """the questions of the Visual Database Tools answered (phase 32)"""
    answers = answers or {}
    V.tell = lambda p, t, title="Visual Basic": told.append(t)
    V.ask = lambda p, t, title="", buttons=("Yes", "No", "Cancel"): answers.get("ask", "Yes")
    V.ask_save_tables = lambda p, tables, script: told.append(("save", list(tables))) or answers.get("tables", "Yes")
    V.ask_relationship = lambda p, fk, t, c: fk
    V.ask_name = lambda p, title, label, text: answers.get("name", text)
    V.ask_script = lambda p, script: (told.append(("script", script)) or ("Yes", False))


def _fx_run(fx):
    """the catalog of SQL Server 7 as the XP VM gave it (VB-TESTS/DEV-32 catalog.vbs: td32/fx, fx2)"""
    from lbstudio import dbschema as S

    def run(sql):
        if "@@VERSION" in sql:
            return [["Microsoft SQL Server  7.00 - 7.00.1063 (Intel X86)"]]
        for t in ("Authors", "Books", "Pubs", "Publishers", "Series"):
            for k, v in S.mssql_queries(t, 7).items():
                if v == sql:
                    p = os.path.join(fx, f"{t}_{k}.tsv")
                    rows = []
                    for line in open(p, encoding="utf-16").read().splitlines() if os.path.exists(p) else []:
                        if line:
                            rows.append([None if x == "\\N" else x.replace("\\r", "\r").replace("\\n", "\n")
                                         .replace("\\t", "\t") for x in line.split("\t")])
                    return rows
        raise KeyError(sql[:60])
    return run


def _same_tables(S, e, g):
    """the differences of two tables (columns, keys and indexes, relationships, checks, triggers)"""
    out = []
    for what, a, b in (("columns", [(c.name, c.key(), c.default) for c in e.columns],
                        [(c.name, c.key(), c.default) for c in g.columns]),
                       ("indexes", sorted(i.key()[1:4] for i in e.indexes), sorted(i.key()[1:4] for i in g.indexes)),
                       ("fkeys", sorted(f.key()[1:4] for f in e.fkeys), sorted(f.key()[1:4] for f in g.fkeys)),
                       ("checks", sorted(c.name for c in e.checks), sorted(c.name for c in g.checks)),
                       ("triggers", sorted(n for n, _t in e.triggers), sorted(n for n, _t in g.triggers))):
        if a != b:
            out.append((e.name, what, a, b))
    return out


def t_vdt32(d):
    """the Visual Database Tools (phase 32, VB6 oracle VB-TESTS/DEV-32): the change scripts of SQL Server the same as
    VB6's (DbDgm1..4), the catalog of SQL Server 7 read (td32/fx) and the catalog after our scripts ran there (fx2) the
    same as the models, a diagram of VB6 (dtproperties) read; SQLite and Jet changed for real (the Table Designer, the
    rebuild of a table, a relationship of a diagram, a trigger, DEFAULT of Jet); the DDL of PostgreSQL"""
    from lbstudio import dbschema as S, vdtdialogs as V, rtobj
    from lbstudio.vdtconn import Connection
    from lbstudio.tabledesign import TableDesigner
    from lbstudio.dbdiagram import DbDiagram, list_diagrams, load_diagram, vb6_diagram
    from lbstudio.sqleditor import SqlEditor
    import sqlite3
    td = os.path.join(HERE, "td32")
    told = []
    _vdt_quiet(V, told)
    # ---- the scripts of VB6 (DEV-32 scripts): our text the same, byte for byte after the header
    vb6 = lambda f: open(os.path.join(td, "scripts", f), "rb").read().decode("cp1252")
    body = lambda t: t[t.index("BEGIN TRANSACTION"):]

    def books0():
        t = S.Table("Books", "dbo")
        t.columns = [S.Column("BookID", "int", 4, 10, 0, False, orig="BookID"),
                     S.Column("Title", "nvarchar", 80, 0, 0, True, orig="Title"),
                     S.Column("AuID", "int", 4, 10, 0, True, orig="AuID"),
                     S.Column("Price", "money", 8, 19, 4, True, orig="Price"),
                     S.Column("Pages", "int", 4, 10, 0, True, orig="Pages")]
        t.indexes = [S.Index("PK__Books__0EA330E9", [("BookID", False)], primary=True, clustered=True),
                     S.Index("IX_Books_Title", [("Title", False)])]
        t.checks = [S.Check("CK_Books_Price", "([Price] >= 0)")]
        t.triggers = [("trBooksIns", "CREATE TRIGGER trBooksIns ON Books FOR INSERT AS UPDATE Books SET Pages = 0 "
                                     "WHERE Pages IS NULL")]
        return t
    o = books0()
    n = o.copy()
    n.columns.append(S.Column("Isbn", "varchar", 13, 0, 0, True))
    n.column("Pages").default = "(0)"
    assert S.script_text(S.table_change("mssql", o, n)) == body(vb6("DbDgm1.sql")), S.script_text(S.table_change("mssql", o, n))
    o2 = n.copy()
    for c in o2.columns:
        c.orig = c.name
    n2 = o2.copy()
    n2.column("Title").length = 100
    n2.column("AuID").nullable = False
    n2.columns.insert(3, S.Column("Yr", "smallint", 2, 5, 0, True))
    assert S.script_text(S.table_change("mssql", o2, n2)) == body(vb6("DbDgm2.sql"))
    for c in n2.columns:
        c.orig = c.name
    n3 = n2.copy()
    n3.fkeys.append(S.ForeignKey("FK_Books_Authors", ["AuID"], "Authors", ["AuID"]))
    assert S.script_text(S.table_change("mssql", n2, n3)) == body(vb6("DbDgm3.sql"))
    p = S.Table("Pubs", "dbo", new=True)
    p.columns = [S.Column("PubID", "int", 4, 10, 0, False, identity=True), S.Column("PubName", "nvarchar", 40, 0, 0, False)]
    p.indexes = [S.Index("PK_Pubs", [("PubID", False)], primary=True)]
    assert S.script_text(S.table_change("mssql", None, p)) == body(vb6("DbDgm4_newtable.sql"))
    hdr = S.script_header("(local)", "LBVDT", when=__import__("datetime").datetime(2026, 12, 10, 14, 8, 31))
    assert hdr == ("/*\r\r\n   Thursday, December 10, 2026 2:08:31 PM\r\r\n   User: \r\r\n   Server: (local)\r\r\n"
                   "   Database: LBVDT\r\r\n   Application: \r\r\n*/\r\r\n\r\r\n"), repr(hdr)
    assert vb6("DbDgm1.sql").startswith("/*\r\r\n   ") and "\r\r\n   Server: (local)\r\r\n   Database: LBVDT" in vb6("DbDgm1.sql")
    # the messages, the types, the names (VB6 DEV-32)
    c = S.Column("Title", "nvarchar", 5000)
    assert S.length_error("mssql", c) == "The setting for Length must be from 1 to 4000."
    c = S.Column("x", "char", 10)
    S.set_type(c, "mssql", "varchar")
    assert (c.type, c.length) == ("varchar", 10)
    S.set_type(c, "mssql", "money")
    assert (c.length, c.precision, c.scale) == (8, 19, 4)
    assert S.q("mssql", "Name") == "Name" and S.q("mssql", "Key") == "[Key]" and S.q("mssql", "Title") == "Title" and S.q("pg", "Books") == '"Books"'
    assert S.as_alter("CREATE PROCEDURE BooksOf @au int AS SELECT 1") == "Alter PROCEDURE BooksOf @au int AS SELECT 1"
    assert S.sp_template("mssql", "StoredProcedure1") == ("Create Procedure StoredProcedure1\n/*\n\t(\n\t\t@parameter1 "
                                                          "datatype = default value,\n\t\t@parameter2 datatype OUTPUT\n"
                                                          "\t)\n*/\nAs\n\t/* set nocount on */\n\treturn")
    tr = open(os.path.join(td, "tr1.txt"), "rb").read().decode("cp1252").replace("\r\n", "\n").rstrip("\n")
    assert S.trigger_template("mssql", "Books_Trigger1", "Books") == tr, repr(S.trigger_template("mssql", "Books_Trigger1", "Books"))
    assert S.procedure_params("mssql", open(os.path.join(td, "sp1.txt")).read()) == [("@yr", "smallint", False),
                                                                                    ("@n", "int", True)]
    # ---- SQL Server 7: its catalog (fx) read, our scripts run there (VB-TESTS/DEV-32 scen.bat), its catalog after
    run = _fx_run(os.path.join(td, "fx"))
    books, authors, pubs = (S.read_table(run, "mssql", t) for t in ("Books", "Authors", "Pubs"))
    assert [(c.name, c.type, c.length, c.nullable, c.default) for c in books.columns] == [
        ("BookID", "int", 4, False, ""), ("Title", "nvarchar", 100, True, ""), ("AuID", "int", 4, False, ""),
        ("Yr", "smallint", 2, True, ""), ("Price", "money", 8, True, ""), ("Pages", "int", 4, True, "(0)"),
        ("Isbn", "varchar", 13, True, "")], books.columns
    pk = books.primary()
    assert pk.name == "PK__Books__0EA330E9" and pk.clustered and [(i.name, i.constraint) for i in books.indexes] == [
        ("IX_Books_Title", False), ("PK__Books__0EA330E9", True)]
    assert [(f.name, f.ref_table, f.columns) for f in books.fkeys] == [("FK_Books_Authors", "Authors", ["AuID"])]
    assert [(k.name, k.expr) for k in books.checks] == [("CK_Books_Price", "([Price] >= 0)")]
    assert books.triggers[0][0] == "trBooksIns" and books.owner == "dbo"
    assert authors.column("AuID").identity and pubs.column("PubID").identity and not pubs.primary().clustered
    # the scenarios of mkscen.py (scen_A..D ran on SQL Server 7 without an error)
    a = books.copy()
    a.column("Price").type, a.column("Price").precision, a.column("Price").scale = "decimal", 10, 2
    a.column("Price").length = 9
    a.columns = [c for c in a.columns if c.name != "Isbn"]
    a.indexes.append(S.Index("UQ_Books_Title", [("Title", False)], unique=True, constraint=True))
    a.checks.append(S.Check("CK_Books_Pages", "Pages >= 0"))
    a.column("Pages").default = "(1)"
    sa = S.script_text(S.table_change("mssql", books, a))
    assert "CONVERT(decimal(10, 2), Price)" in sa and "UQ_Books_Title UNIQUE NONCLUSTERED" in sa
    b = authors.copy()
    b.columns.insert(2, S.Column("Country", "varchar", 30, 0, 0, True))
    sb = S.script_text(S.table_change("mssql", authors, b, inbound=[(a, a.fkeys[0])]))
    assert "SET IDENTITY_INSERT dbo.Tmp_Authors ON" in sb and sb.index("DROP CONSTRAINT FK_Books_Authors") < \
        sb.index("CREATE TABLE dbo.Tmp_Authors") < sb.rindex("FK_Books_Authors FOREIGN KEY")
    c = pubs.copy()
    c.name = "Publishers"
    c.indexes[0].name = "PK_Publishers"
    c.column("PubName").default = "('none')"
    assert "EXECUTE sp_rename 'dbo.Tmp_Publishers', 'Publishers'" in S.script_text(S.table_change("mssql", pubs, c))
    s_ = S.Table("Series", "dbo", new=True)
    s_.columns = [S.Column("SerID", "int", 4, 10, 0, False, identity=True, seed=100, incr=10),
                  S.Column("PubID", "int", 4, 10, 0, False), S.Column("Title", "nvarchar", 60, 0, 0, True, "(N'x')")]
    s_.indexes = [S.Index("PK_Series", [("SerID", False)], primary=True, clustered=True),
                  S.Index("IX_Series_Title", [("Title", False)])]
    s_.fkeys = [S.ForeignKey("FK_Series_Publishers", ["PubID"], "Publishers", ["PubID"], enforce=False)]
    assert "NOCHECK CONSTRAINT FK_Series_Publishers" in S.script_text(S.table_change("mssql", None, s_))
    run2 = _fx_run(os.path.join(td, "fx2"))
    diffs = []
    for e in (a, b, c, s_):
        diffs += _same_tables(S, e, S.read_table(run2, "mssql", e.name))
    assert not diffs, diffs
    assert not S.read_table(run2, "mssql", "Series").fkeys[0].enforce
    # ---- a diagram of VB6 (DtgSchemaDATA of dtproperties)
    vd = vb6_diagram(open(os.path.join(td, "diagram1.dtg"), "rb").read())
    assert [(t["name"], t["owner"], t["x"], t["y"]) for t in vd["tables"]] == [("Authors", "dbo", 232, 113),
                                                                              ("Books", "dbo", 731, 113)], vd
    # ---- SQLite (the SQLite3 ODBC driver through LinBASIC Studio's ADO): designed for real - when the driver is installed
    # (Phase 64 part 2: Win7-64 has only the 32-bit one, which a 64-bit IDE cannot load)
    from lbstudio.vdtconn import DbError
    try:
        Connection("Driver={SQLite3 ODBC Driver};Database=" + os.path.join(d, "probe.db")).open().close()
        have_sqlite = True
    except DbError as e:
        if "Data source name not found" not in str(e):
            raise
        have_sqlite = False
    if not have_sqlite:
        print("     (the SQLite3 ODBC Driver is not installed for this bitness: the SQLite part skipped)")
    else:
        db = os.path.join(d, "vdt.db")
        con = sqlite3.connect(db)
        con.executescript("""CREATE TABLE Authors (AuID INTEGER PRIMARY KEY AUTOINCREMENT, Name VARCHAR(50) NOT NULL,
        Born SMALLINT DEFAULT 1950);
        CREATE TABLE Books (BookID INTEGER NOT NULL, Title VARCHAR(80), AuID INTEGER, Price DECIMAL(10, 2),
        CONSTRAINT PK_Books PRIMARY KEY (BookID), CONSTRAINT CK_Books_Price CHECK (Price >= 0));
        CREATE INDEX IX_Books_Title ON Books (Title);
        CREATE TRIGGER trBooks AFTER INSERT ON Books BEGIN UPDATE Books SET Price = 0 WHERE Price IS NULL; END;
        INSERT INTO Authors (Name, Born) VALUES ('Adams', 1950); INSERT INTO Books VALUES (1, 'Basic One', 1, 10);""")
        con.commit()
        con.close()
        cs = "Driver={SQLite3 ODBC Driver};Database=" + db
        cn = Connection(cs)
        assert cn.dialect == "sqlite"
        t = cn.table("Books")
        assert [(x.name, x.type, x.length, x.precision, x.scale, x.nullable) for x in t.columns] == [
            ("BookID", "INTEGER", 8, 19, 0, False), ("Title", "VARCHAR", 80, 0, 0, True), ("AuID", "INTEGER", 8, 19, 0, True),
            ("Price", "DECIMAL", 9, 10, 2, True)]
        assert [(k.name, k.expr) for k in t.checks] == [("CK_Books_Price", "Price >= 0")] and t.triggers[0][0] == "trBooks"
        assert cn.table("Authors").column("AuID").identity and cn.table("Authors").column("Born").default == "1950"
        cn.close()
        w = TableDesigner(None, Connection(cs), "Books", folder=d)
        w.quiet = True
        assert w.title == "Design Table:Books" and w.vdt_name == "Books"
        w.table.columns.insert(2, S.Column("Yr", "INTEGER", 8, 19, 0, True))
        w.table.column("Title").length = 100
        assert "CREATE TABLE Tmp_Books" in w.script() and "ALTER TABLE Tmp_Books RENAME TO Books" in w.script()
        path = w.save_change_script()
        assert path == os.path.join(d, "DbDgm1.sql") and told[-1] == f"Contents of display saved to file: {path}"
        assert open(path, "rb").read().startswith(b"/*\r\r\n")
        assert w.save(), told
        con = sqlite3.connect(db)
        assert con.execute("SELECT * FROM Books").fetchall() == [(1, "Basic One", None, 1, 10)]
        assert sorted(r[0] for r in con.execute("SELECT name FROM sqlite_master WHERE type IN ('index', 'trigger')")) == [
            "IX_Books_Title", "trBooks"]
        con.close()
        assert w.change().empty() and not w.dirty
        w.conn.close()
        n = TableDesigner(None, Connection(cs), None, folder=d)
        n.quiet = True
        n.set_new_name("Pubs")
        assert n.title == "New Table:"
        n.table.columns = [S.Column("PubID", "INTEGER", 8, 19, 0, False, identity=True),
                           S.Column("PubName", "VARCHAR", 40, 0, 0, False, "'x'")]
        n.table.indexes = [S.Index("PK_Pubs", [("PubID", False)], primary=True)]
        assert n.save() and n.old is not None and n.title == "Design Table:Pubs"
        n.conn.close()
        dg = DbDiagram(None, Connection(cs), None, folder=d)
        dg.quiet = True
        assert dg.title == "New Database Diagram:"
        dg.add_table("Authors", 10, 10)
        dg.add_table("Books", 300, 10)
        fk = dg.relate("Books", "AuID", "Authors", "AuID")        # (the key is Authors': it is the primary key table)
        assert (fk.name, fk.ref_table, fk.columns) == ("FK_Books_Authors", "Authors", ["AuID"]) and len(dg.lines) == 1
        assert dg.boxes[1].title() == "Books *"
        assert dg.save("Diagram1") and told[-1] == ("save", ["Books"]) and list_diagrams(Connection(cs)) == ["Diagram1"]
        assert load_diagram(Connection(cs), "Diagram1")["tables"][1] == {"name": "Books", "owner": "", "x": 300, "y": 10,
                                                                         "w": 150, "view": "Column Names"}
        con = sqlite3.connect(db)
        assert con.execute("PRAGMA foreign_key_list(Books)").fetchall()[0][2:5] == ("Authors", "AuID", "AuID")
        con.close()
        dg.conn.close()
        dg2 = DbDiagram(None, Connection(cs), "Diagram1", folder=d)
        assert [b.table.name for b in dg2.boxes] == ["Authors", "Books"] and len(dg2.lines) == 1
        assert dg2.title == "Database Diagram:Diagram1" and dg2.boxes[1].title() == "Books"
        dg2.conn.close()
        e = SqlEditor(None, Connection(cs), "trigger", table="Authors", folder=d)
        e.quiet = True
        assert e.title == "New Trigger:" and e.edit.toPlainText().startswith("CREATE TRIGGER Authors_Trigger1\n")
        e.edit.setPlainText("CREATE TRIGGER trA AFTER INSERT ON Authors BEGIN UPDATE Authors SET Born = 1 WHERE Born IS "
                            "NULL; END")
        assert e.save() and e.title == "Design: trA"
        e2 = SqlEditor(None, Connection(cs), "trigger", "trA", "Authors")
        assert e2.edit.toPlainText().startswith("CREATE TRIGGER trA AFTER INSERT ON Authors")
        for x in (e, e2):
            x.conn.close()
    # ---- Jet (a .mdb of LinBASIC Studio): DEFAULT of its SQL, a column added, the table made again, a relationship
    mdb = os.path.join(d, "vdt.mdb")
    srv = rtobj.Server()
    jdb = srv.create("DAO.DBEngine.36").call("CreateDatabase", mdb, ";LANGID=0x0409;CP=1252;COUNTRY=0")
    for sql in ("CREATE TABLE Authors (AuID COUNTER CONSTRAINT PK_Authors PRIMARY KEY, Name TEXT(50) NOT NULL)",
                "CREATE TABLE Books (BookID INTEGER NOT NULL CONSTRAINT PK_Books PRIMARY KEY, Title TEXT(80), "
                "AuID INTEGER, Price CURRENCY)", "CREATE INDEX IX_Books_Title ON Books (Title)",
                "INSERT INTO Authors (Name) VALUES ('Adams')", "INSERT INTO Books VALUES (1, 'Basic One', 1, 10)",
                "CREATE TABLE T1 (N INTEGER DEFAULT 5, Q SMALLINT)", "ALTER TABLE T1 ALTER COLUMN Q SET DEFAULT 7",
                "ALTER TABLE T1 ALTER COLUMN N DROP DEFAULT", "INSERT INTO T1 (N) VALUES (1)"):
        jdb.call("Execute", sql)
    rs = jdb.call("OpenRecordset", "SELECT N, Q FROM T1")
    assert [rs.get("Fields").call("Item", i).get("Value") for i in range(2)] == [1, 7]
    assert jdb.get("TableDefs").call("Item", "T1").get("Fields").call("Item", "N").get("DefaultValue") == ""
    rs.call("Close")
    jdb.call("Close")
    srv.close()
    jcs = f"Provider=Microsoft.Jet.OLEDB.4.0;Data Source={mdb}"
    w = TableDesigner(None, Connection(jcs), "Books", folder=d)
    w.quiet = True
    assert [(x.name, x.type, x.length) for x in w.table.columns] == [("BookID", "INTEGER", 4), ("Title", "TEXT", 80),
                                                                    ("AuID", "INTEGER", 4), ("Price", "CURRENCY", 8)]
    w.table.columns.append(S.Column("Pages", "INTEGER", 4, 10, 0, True, "0"))
    assert w.script().endswith("ALTER TABLE Books ADD Pages INTEGER DEFAULT 0;\r\n") and w.save()
    w.table.column("Title").length = 100
    w.table.columns.insert(2, S.Column("Yr", "SMALLINT", 2, 5, 0, True))
    assert w.save(), told
    assert [(x.name, x.length, x.default) for x in w.table.columns] == [
        ("BookID", 4, ""), ("Title", 100, ""), ("Yr", 2, ""), ("AuID", 4, ""), ("Price", 8, ""), ("Pages", 4, "0")]
    assert [(i.name, i.primary) for i in w.table.indexes] == [("PK_Books", True), ("IX_Books_Title", False)]
    w.conn.close()
    dg = DbDiagram(None, Connection(jcs), None, folder=d)
    dg.quiet = True
    dg.add_table("Authors")
    dg.add_table("Books")
    dg.relate("Authors", "AuID", "Books", "AuID")
    assert dg.save("Diagram1") and list_diagrams(Connection(jcs)) == ["Diagram1"]
    assert [(f.name, f.ref_table) for f in Connection(jcs).table("Books").fkeys] == [("FK_Books_Authors", "Authors")]
    assert Connection(jcs).run("SELECT * FROM Books") == [[1, "Basic One", None, 1, __import__("decimal").Decimal(10), 0]]
    dg.conn.close()
    # ---- PostgreSQL: its DDL (no server here)
    pt = S.Table("Books", new=True)
    pt.columns = [S.Column("BookID", "integer", 4, 10, 0, False, identity=True), S.Column("Title", "varchar", 80, 0, 0, True)]
    pt.indexes = [S.Index("PK_Books", [("BookID", False)], primary=True)]
    assert S.table_change("pg", None, pt).statements() == [
        'CREATE TABLE "Books" (\n\t"BookID" integer GENERATED BY DEFAULT AS IDENTITY (START WITH 1 INCREMENT BY 1) '
        'NOT NULL,\n\t"Title" varchar(80) NULL,\n\tCONSTRAINT "PK_Books" PRIMARY KEY ("BookID")\n)']
    for c in pt.columns:
        c.orig = c.name
    p2 = pt.copy()
    p2.columns.insert(1, S.Column("yr", "smallint", 2, 5, 0, True))
    st = S.table_change("pg", pt, p2).statements()
    assert st[0].startswith('CREATE TABLE "Tmp_Books"') and st[1] == ('INSERT INTO "Tmp_Books" ("BookID", "Title") '
                                                                      'SELECT "BookID", "Title" FROM "Books"')
    assert st[3] == 'ALTER TABLE "Tmp_Books" RENAME TO "Books"' and st[4].startswith("SELECT setval(pg_get_serial_sequence")
    assert st[5] == 'ALTER TABLE "Books" ADD CONSTRAINT "PK_Books" PRIMARY KEY ("BookID")', st


def t_vdt32ui(d):
    """the Visual Database Tools in the IDE (phase 32, VB6 DEV-32 cm32 / dt32 / dm32 / o2): the Data View of a SQLite
    connection (its folders, the menus of each item), New Table (Choose Name, the grid, Set Primary Key and its message,
    the Length message), the File menu (Save Pubs, Save Change Script), a diagram (the Diagram menu, View > Table and
    Zoom, Properties: Tables / Relationships / Indexes/Keys), New Trigger, Delete"""
    from PyQt6.QtCore import Qt
    from lbstudio import dbschema as S, vdtdialogs as V, dataview as DV
    from lbstudio.tabledesign import TableDesigner, HEADERS
    from lbstudio.dbdiagram import DbDiagram
    from lbstudio.sqleditor import SqlEditor
    import sqlite3
    told = []
    _vdt_quiet(V, told, {"name": "Pubs"})
    db = os.path.join(d, "ui.db")
    con = sqlite3.connect(db)
    con.executescript("CREATE TABLE Authors (AuID INTEGER PRIMARY KEY AUTOINCREMENT, Name VARCHAR(50) NOT NULL);"
                      "CREATE TABLE Books (BookID INTEGER PRIMARY KEY, AuID INTEGER, Title VARCHAR(80));"
                      "CREATE TRIGGER trB AFTER INSERT ON Books BEGIN SELECT 1; END;")
    con.close()
    cs = "Driver={SQLite3 ODBC Driver};Database=" + db
    settings.S["data_links"] = []
    w = MainWindow()
    w.show()
    dv = w.show_data_view()
    dv.quiet = True
    dv.add_link(answer=cs)
    link = dv.find(DV.KIND_LINK, "DataLink1")
    link.setExpanded(True)
    kids = lambda it: [it.child(i).text(0) for i in range(it.childCount())]
    assert kids(link) == ["Database Diagrams", "Tables", "Views", "Stored Procedures"]
    diags, tables, views, procs = (link.child(i) for i in range(4))
    for f in (diags, tables, views, procs):
        f.setExpanded(True)
    assert kids(tables) == ["Authors", "Books"] and kids(diags) == [] and kids(procs) == []
    books = tables.child(1)
    books.setExpanded(True)
    assert kids(books) == ["BookID", "AuID", "Title", "trB"]
    trig = books.child(3)

    def texts(it):
        m = dv.context_menu(dv.tree.visualItemRect(it).center())
        return [a.text().replace("&", "") for a in m.actions() if not a.isSeparator()]
    assert texts(diags) == ["New Diagram...", "Refresh", "Dockable", "Hide", "Show System Objects"]
    assert texts(tables) == ["New Table...", "Refresh", "Dockable", "Hide", "Show System Objects"]
    assert texts(views) == ["New View...", "Refresh", "Dockable", "Hide", "Show System Objects"]
    assert texts(books) == ["New Table...", "Open", "Design", "New Trigger...", "Delete", "Refresh", "Dockable", "Hide",
                            "Properties..."], texts(books)
    assert texts(trig) == ["New Trigger...", "Design", "Save As Text...", "Delete", "Rename", "Refresh", "Dockable",
                           "Hide", "Properties..."], texts(trig)
    assert texts(books.child(0)) == ["Dockable", "Hide", "Properties..."], texts(books.child(0))
    assert texts(link) == ["Rename", "Remove", "Modify...", "Refresh", "Dockable", "Hide", "Add a Data Link...",
                           "Show System Objects", "Properties..."], texts(link)
    # ---- New Table: Choose Name (TABLE1), the Table Designer
    nt = dv.new_table(tables)
    assert isinstance(nt, TableDesigner) and nt.table.name == "Pubs" and w.current_vdt() is nt
    assert w.mdi.activeSubWindow().windowTitle() == "New Table:"
    nt.quiet = True
    g = nt.grid
    assert [g.horizontalHeaderItem(c).text() for c in range(g.columnCount())] == HEADERS and g.rowCount() == 1
    g.item(0, 0).setText("PubID")                # a name in the empty row: a new column
    assert [(c.name, c.type) for c in nt.table.columns] == [("PubID", "TEXT")] and g.rowCount() == 2
    g.item(0, 1).setText("INTEGER")
    g.item(1, 0).setText("PubName")
    g.item(1, 1).setText("VARCHAR")
    g.item(1, 2).setText("5000000000")          # (out of its range: the message, the length kept)
    assert told[-1] == "The setting for Length must be from 1 to 1000000000." and nt.table.column("PubName").length == 50
    g.selectRow(0)
    assert not g.set_primary_key() and told[-1].startswith("A primary key can't be created on column 'PubID' because it "
                                                          "allows null values.")
    g.item(0, 5).setCheckState(Qt.CheckState.Unchecked)
    assert not nt.table.column("PubID").nullable
    g.selectRow(0)
    assert g.set_primary_key() and nt.table.key_columns() == ["PubID"]
    assert not g.verticalHeaderItem(0).icon().isNull() and g.verticalHeaderItem(1).icon().isNull()
    m = g.row_menu(0, g.mapToGlobal(g.rect().center()))
    assert [a.text().replace("&", "") for a in m.actions() if not a.isSeparator()] == ["Set Primary Key", "Insert Column",
                                                                                      "Delete Column", "Properties"]
    w._update_file_actions()
    assert w.a_save_file.text() == "&Save Pubs" and w.a_change_script.isVisible() and w.a_change_script.isEnabled()
    p = nt.properties()
    assert [p.tabs.tabText(i) for i in range(3)] == ["Tables", "Relationships", "Indexes/Keys"]
    assert [p.isel.itemText(i) for i in range(p.isel.count())] == ["PK_Pubs"] and p.itype.text() == "Primary key"
    p.close()
    assert w.save_file() and nt.title == "Design Table:Pubs" and w.mdi.activeSubWindow().windowTitle() == "Design Table:Pubs"
    con = sqlite3.connect(db)
    assert con.execute("SELECT sql FROM sqlite_master WHERE name = 'Pubs'").fetchone()[0].startswith("CREATE TABLE Pubs")
    con.close()
    w.mdi.activeSubWindow().close()
    # ---- a diagram: the Diagram menu and View > Table / Zoom act on it (the Data View was filled again by the Save)
    link = dv.find(DV.KIND_LINK, "DataLink1")
    link.setExpanded(True)
    diags = link.child(0)
    dg = dv.new_diagram(diags)
    dg.quiet = True
    assert isinstance(dg, DbDiagram) and w.current_dbdiagram() is dg
    w.query_menus.update()
    assert w.query_menus.d["arr"].isEnabled() is False and not w.query_menus.q["run"].isEnabled()
    assert w.query_menus.v["table"].isVisible() and not w.query_menus.v["panes"].isVisible()
    dg.add_table("Authors", 10, 10)
    dg.add_table("Books", 300, 10)
    w.query_menus.update()
    assert w.query_menus.d["arr"].isEnabled()
    w.query_menus.v["table:Column Properties"].trigger()
    assert [b.view for b in dg.boxes] == ["Column Properties"] * 2 and dg.boxes[0].grid.columnCount() == 11
    w.query_menus.v["zoom:50"].trigger()
    assert dg.zoom == 50
    m = dg.table_menu(dg.boxes[1], dg.mapToGlobal(dg.rect().center()))
    assert [a.text().replace("&", "") for a in m.actions() if not a.isSeparator()] == [
        "Column Properties", "Column Names", "Keys", "Name Only", "Custom", "Modify Custom View...", "Set Primary Key",
        "Insert Column", "Delete Column", "Delete Table from Database", "Remove Table from Diagram",
        "Add Related Tables", "Autosize", "Arrange Selection", "Zoom to Selection", "Properties"]
    dg.relate("Authors", "AuID", "Books", "AuID")
    m = dg.rel_menu(dg.lines[0], dg.mapToGlobal(dg.rect().center()))
    assert [a.text().replace("&", "") for a in m.actions() if not a.isSeparator()] == [
        "Delete Relationship from Database", "Properties"]
    assert dg.lines[0].toolTip() == "Relationship 'FK_Books_Authors' between 'Authors' and 'Books'"
    p = dg.properties("Books", 1)
    assert [p.rsel.itemText(i) for i in range(p.rsel.count())] == ["FK_Books_Authors"]
    p.close()
    w._update_file_actions()
    assert w.a_save_file.text() == "&Save Diagram" and w.a_change_script.isEnabled()
    assert dg.save("Diagram1") and told[-1] == ("save", ["Books"])
    dv.refresh()
    link = dv.find(DV.KIND_LINK, "DataLink1")
    link.setExpanded(True)
    link.child(0).setExpanded(True)
    assert kids(link.child(0)) == ["Diagram1"]
    assert texts(link.child(0).child(0)) == ["New Diagram...", "Open", "Delete", "Rename", "Refresh", "Dockable", "Hide",
                                             "Properties..."]
    # ---- New Trigger, Delete
    link.child(1).setExpanded(True)
    bk = link.child(1).child(1)
    ed = dv.new_trigger(bk)
    assert isinstance(ed, SqlEditor) and ed.title == "New Trigger:" and w.current_vdt() is ed
    assert [a.text() for a in ed.toolbar.actions() if not a.isSeparator()] == [
        "New Trigger", "Open Text File", "Save To Database", "Save As Text", "Print", "Find", "Cut", "Copy", "Paste"]
    assert ed.edit.toPlainText().startswith("CREATE TRIGGER Books_Trigger1\nAFTER INSERT ON Books")
    ed.quiet = True
    w.mdi.activeSubWindow().close()
    bk.setExpanded(True)
    assert dv.delete_object(bk.child(bk.childCount() - 1), answer="Yes")    # (the trigger trB)
    con = sqlite3.connect(db)
    assert con.execute("SELECT count(*) FROM sqlite_master WHERE type = 'trigger'").fetchone()[0] == 0
    con.close()
    for sw in w.mdi.subWindowList():
        if hasattr(sw.widget(), "quiet"):
            sw.widget().quiet = True
    w.close()


def t_vdt32my(d):
    """the Visual Database Tools on a real MySQL (phase 32): a mysqld of its own in the test's folder (skipped without
    mysqld); the catalog read, a column added in place, Books and Authors made again (AUTO_INCREMENT, the
    relationship from Books dropped and made again), a new table - the catalog after them the same as the models"""
    import shutil
    import subprocess
    from lbstudio import dbschema as S
    if not shutil.which("mysqld") or not shutil.which("mysql"):
        print("  (no mysqld: skipped)")
        return
    tmp = tempfile.mkdtemp(prefix="lbvdt32-")   # (AppArmor lets mysqld write in /tmp only)
    data, sock = os.path.join(tmp, "data"), os.path.join(tmp, "sock")
    subprocess.run(["mysqld", "--no-defaults", "--initialize-insecure", f"--datadir={data}",
                    f"--log-error={tmp}/init.err"], check=True, timeout=120)
    proc = subprocess.Popen(["mysqld", "--no-defaults", f"--datadir={data}", f"--socket={sock}", "--skip-networking",
                             "--mysqlx=OFF", f"--pid-file={tmp}/pid", f"--log-error={tmp}/run.err"])
    my = ["mysql", "--no-defaults", "-S", sock, "-u", "root"]
    try:
        for _i in range(60):
            if subprocess.run(my + ["-e", "SELECT 1"], capture_output=True).returncode == 0:
                break
            time.sleep(0.5)
        subprocess.run(my + ["-e", "CREATE DATABASE lbvdt"], check=True)

        def run(sql):
            r = subprocess.run(my + ["lbvdt", "-B", "-N", "-e", sql], capture_output=True, text=True)
            if r.returncode:
                raise RuntimeError(r.stderr.strip())
            return [[None if x == "NULL" else x.replace("\\t", "\t").replace("\\n", "\n").replace("\\\\", "\\")
                     for x in line.split("\t")] for line in r.stdout.splitlines()]
        for s in ("CREATE TABLE Authors (AuID int NOT NULL AUTO_INCREMENT, Name varchar(50) NOT NULL, Born smallint "
                  "DEFAULT 1950, PRIMARY KEY (AuID))",
                  "CREATE TABLE Books (BookID int NOT NULL, Title varchar(80), AuID int, Price decimal(10,2), PRIMARY KEY "
                  "(BookID), CONSTRAINT CK_Books_Price CHECK (Price >= 0), KEY IX_Books_Title (Title))",
                  "CREATE TRIGGER trBooks BEFORE INSERT ON Books FOR EACH ROW SET NEW.Price = IFNULL(NEW.Price, 0)",
                  "INSERT INTO Authors (Name) VALUES ('Adams'), ('Brown')",
                  "INSERT INTO Books VALUES (1, 'Basic One', 1, 10), (2, 'Data Ways', 2, NULL)"):
            run(s)
        books, authors = S.read_table(run, "mysql", "Books"), S.read_table(run, "mysql", "Authors")
        assert [(c.name, c.type, c.length, c.precision, c.scale) for c in books.columns] == [
            ("BookID", "int", 4, 10, 0), ("Title", "varchar", 80, 0, 0), ("AuID", "int", 4, 10, 0),
            ("Price", "decimal", 9, 10, 2)] and authors.column("AuID").identity
        diffs = []

        def apply(ch, e):
            for _n, b in ch.blocks:
                for s in b:
                    run(s)
            g = S.read_table(run, "mysql", e.name)
            diffs.extend(_same_tables(S, e, g))
            return g
        a = books.copy()
        a.columns.append(S.Column("Pages", "int", 4, 10, 0, True, "0"))
        ch = S.table_change("mysql", books, a)
        assert ch.statements() == ["ALTER TABLE Books ADD COLUMN Pages int NULL DEFAULT 0 AFTER Price"]
        a = apply(ch, a)
        b = a.copy()
        b.columns.insert(2, S.Column("Yr", "smallint", 2, 5, 0, True))
        b.column("Title").length = 100
        b.fkeys.append(S.ForeignKey("FK_Books_Authors", ["AuID"], "Authors", ["AuID"]))
        b = apply(S.table_change("mysql", a, b), b)
        c = authors.copy()
        c.columns.insert(2, S.Column("Country", "varchar", 30, 0, 0, True))
        apply(S.table_change("mysql", authors, c, inbound=[(b, b.fkeys[0])]), c)
        diffs.extend(_same_tables(S, b, S.read_table(run, "mysql", "Books")))
        s_ = S.Table("Series", new=True)
        s_.columns = [S.Column("SerID", "int", 4, 10, 0, False, identity=True),
                      S.Column("Title", "varchar", 60, 0, 0, True, "'x'")]
        s_.indexes = [S.Index("PK_Series", [("SerID", False)], primary=True)]
        apply(S.table_change("mysql", None, s_), s_)
        assert not diffs, diffs
        assert run("SELECT BookID, Title, Yr, AuID, Price, Pages FROM Books ORDER BY BookID") == [
            ["1", "Basic One", None, "1", "10.00", "0"], ["2", "Data Ways", None, "2", "0.00", "0"]]
        assert run("SELECT AuID, Name, Country FROM Authors ORDER BY AuID") == [["1", "Adams", None], ["2", "Brown", None]]
    finally:
        subprocess.run(["mysqladmin", "--no-defaults", "-S", sock, "-u", "root", "shutdown"], capture_output=True)
        try:
            proc.wait(30)
        except subprocess.TimeoutExpired:
            pass
        shutil.rmtree(tmp, ignore_errors=True)


def t_vb343(d):
    """Phase 43: the projects of VB3 (.MAK, forms of VB3 / VB2, the .VBX and the Custom Control Upgrade) and of
    VB4-16 opened as VB6 opens them and saved: the files are the ones the VB6 IDE wrote (VB6 oracle DEV-43, ide/vb343:
    t2 t3 t3b t3c t4 t5 pong); the questions in VB6's order; the dialogs; File > Open Project with a Cancel Load"""
    import re as _re
    import shutil as _sh
    from lbstudio import vbmodel as VM
    from lbstudio import vb3dialogs as VD
    src = os.path.join(HERE, "vb343")
    proj = {"t2": "T2.MAK", "t3": "T3.MAK", "t3b": "T3.MAK", "t3c": "T3.MAK", "t4": "T4.VBP", "t5": "T5.MAK",
            "pong": "PongVB3.mak"}
    want = {"t3c": ["upgrade", "oldform", "oldform", "dao", "loaderr"], "t2": ["oldform", "dao", "loaderr"],
            "t4": ["invalidkey", "oldform", "loaderr"], "t5": ["upgrade", "oldform", "oldform", "oldform", "dao"],
            "t3b": ["upgrade", "oldform", "oldform", "dao", "loaderr"], "t3": ["missing"] * 9 + ["oldform", "oldform",
            "dao", "loaderr"], "pong": ["binary"] + ["missing"] * 13 + ["dao"]}
    asked = []

    def ask(kind, **kw):
        asked.append((kind, kw))
        return {"dao": ("dont", False), "oldform": "ok"}.get(kind, True)
    norm = lambda b: _re.sub(rb"(?im)^(Object *= *.*)$", lambda m: m.group(1).lower(), b)
    old = VM.LOAD_ASK
    VM.LOAD_ASK = ask
    try:
        for name, pf in proj.items():
            w = os.path.join(d, name)
            _sh.copytree(os.path.join(src, name, "in"), w)
            asked.clear()
            p = VM.VBProject.open(os.path.join(w, pf), "cp1253")
            assert [k for k, _ in asked] == want[name], (name, [k for k, _ in asked])
            p.save()
            for f in sorted(os.listdir(os.path.join(src, name, "expected"))):
                exp = open(os.path.join(src, name, "expected", f), "rb").read()
                got = open(os.path.join(w, f), "rb").read()
                assert norm(got) == norm(exp), (name, f, got.decode("cp1253", "replace")[:3000])
        msgs = [kw.get("message", "") for k, kw in asked]
        assert msgs[0] == "'FRMVB3.FRM' is in binary format and cannot be loaded into VB6.--Continue Loading Project?"
        assert all(_re.match(r"^(File|Path) not found: '.+\\.+\.VBX'--Continue Loading Project\?$", m) for m in msgs[1:14])
        # No to a question: the project is not opened (VB6 closes it)
        w = os.path.join(d, "t3c2")
        _sh.copytree(os.path.join(src, "t3c", "in"), w)
        VM.LOAD_ASK = lambda kind, **kw: kind != "upgrade"
        try:
            VM.VBProject.open(os.path.join(w, "T3.MAK"), "cp1253")
            raise AssertionError("Cancel Load opened the project")
        except VM.ProjectLoadCancelled:
            pass
        # the main window: File > Open Project of a .MAK (the questions answered), the project as VB6 shows it
        VM.LOAD_ASK = ask
        mw = MainWindow()
        mw.confirm_discard = lambda *a, **k: True
        assert mw.open_project(os.path.join(d, "t3c2", "T3.MAK"))
        assert mw.project.name == "T3" and [m.name for m in mw.project.modules] == ["Form1", "Form2", "MODULE11"]
        assert mw.project.any_dirty() and mw.project.modules[0].dirty and not mw.project.modules[2].dirty
        VM.LOAD_ASK = lambda kind, **kw: False
        n = mw.project
        assert not mw.open_project(os.path.join(src, "t3", "in", "T3.MAK")) and mw.project is n
        mw.close()
    finally:
        VM.LOAD_ASK = old
    # the dialogs of VB6
    up = VD.UpgradeDialog(None, ["CMDIALOG.VBX", "GRID.VBX"], ["FOOBAR.VBX"])
    assert up.windowTitle() == "Custom Control Upgrade" and up.up.count() == 2 and up.nokey.item(0).text() == "FOOBAR.VBX"
    dao = VD.DaoDialog(None)
    assert dao.dont.text() == "Don't display this dialog in the future." and "DAO 2.5 Object Library" in VD.DAO_TEXT


def _spin(cond, ms=20000, link=None):
    """the event loop until cond() (the programs of the tests of phase 45)"""
    t0 = time.time()
    while not cond() and time.time() - t0 < ms / 1000.0:
        app.processEvents()
        if link is not None and link.alive():
            link.sock.waitForReadyRead(30)
            link._read()
        else:
            time.sleep(0.02)
    return cond()


def t_spy45(d):
    """Phase 45γ: the Spy - a program of LinBASIC Studio started with its server (VBRT_SPY): the tree of its windows
    (forms, controls, a control in a Frame, the windowless Timer), the Properties of one, get / let / call of members,
    the messages (WM_SIZE of a resize, WM_SHOWWINDOW) and the events it fires (Click, Change, Resize, Unload); the
    Spy window on the same connection; Tools > Spy... of an IDE run (runner.spy)"""
    import subprocess as _sp
    from lbstudio import spy as SP
    from lbstudio.runner import lbvc_command
    src = os.path.join(HERE, "spy45")
    for f in os.listdir(src):
        shutil.copy(os.path.join(src, f), d)
    exe = os.path.join(d, "spy45" + (".exe" if os.name == "nt" else ""))
    r = _sp.run(lbvc_command() + [os.path.join(d, "Spy45.vbp"), "-o", exe], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    p, srv = SP.run_with_spy(exe, [])
    link = srv.wait_link(30000)
    assert link is not None
    rows = link.call(["tree"])
    names = {x[6]: x for x in rows}
    assert {"Form1", "Command1", "Text1", "Frame1", "Check1", "Timer1"} <= set(names), names
    assert names["Form1"][4] == "F" and names["Form1"][7] == "Spy test" and names["Check1"][2] == names["Frame1"][1]
    assert names["Command1"][3] != "0" and names["Timer1"][3] == "0" and names["Command1"][5] == "CommandButton"
    props = {x[1]: x[2] for x in link.call(["props", names["Command1"][1]])}
    assert props["Caption"] == "Press" and props["Left"] == "240" and props["Container"] == "Form1" and \
        props["Window Class"] == "QPushButton", props
    assert link.call(["get", names["Text1"][1], "Text"], "one") == ["ok", "abc", "VT_BSTR"]
    assert link.call(["let", names["Command1"][1], "Caption", "S:Go"], "one")[0] == "ok"
    assert link.call(["get", names["Command1"][1], "Caption"], "one")[1] == "Go"
    e = link.call(["call", names["Command1"][1], "NoSuch"], "one")
    assert e[0] == "err" and e[1] == "438", e
    win = SP.SpyWindow(link, exe)
    assert _spin(lambda: win.tree.topLevelItemCount() == 1, link=link)
    top = win.tree.topLevelItem(0)
    assert top.text(0).endswith('"Spy test" Form Form1') and top.childCount() == 4, top.text(0)
    win.a_all.setChecked(True)
    win.a_log.setChecked(True)
    win.toggle_log()
    msgs, evs = [], []
    link.message.connect(msgs.append)
    link.event.connect(evs.append)
    open(os.path.join(d, "go.txt"), "w").close()
    from PyQt6.QtCore import QProcess
    assert _spin(lambda: p.state() == QProcess.ProcessState.NotRunning, 30000, link=link)
    got = [(x[3], SP.event_name(x[4])) for x in evs]
    for want in (("Command1", "Click"), ("Text1", "Change"), ("Timer1", "Timer"), ("Form1", "Resize"), ("Form1", "Unload")):
        assert want in got, (want, got)
    kinds = {m[4] for m in msgs}
    assert "WM_SIZE" in kinds and "WM_SHOWWINDOW" in kinds, kinds
    lines = [win.log.item(i).text() for i in range(win.log.count())]
    assert any(" E Command1.Click" in ln for ln in lines) and any(" S WM_SIZE fwSizeType:SIZE_RESTORED" in ln for ln in lines), lines[:20]
    win.close()
    srv.close()


def t_testcont45(d):
    """Phase 45α: the ActiveX Control Test Container - a user control of a project (tc45: Counter.ctl) in its program
    of TcHost: the members in Invoke Methods ("Value (PropGet)" ...), PropPut / PropGet / a method / a Function and
    their Return Value "9 (VT_I4)", an error (Exception Description and Source), the events in the log as TSTCON32
    writes them ("Counter: Changed {NewValue=9}", "Counter: Property Change: Value"), Save to Property Bag (Property,
    Value, Type), Save State / Load State (the control started again from its saved properties)"""
    from lbstudio import testcont as T
    src = os.path.join(HERE, "tc45")
    for f in os.listdir(src):
        shutil.copy(os.path.join(src, f), d)
    info = T.parse_ctl(os.path.join(d, "Counter.ctl"))
    assert info["name"] == "Counter" and info["size"] == [2400, 900] and \
        info["events"]["changed"] == ("Changed", ["NewValue"]), info
    assert [e[0] for e in T.method_entries(info["members"])] == ["Caption (PropGet)", "Caption (PropPut)", "Fail (Method)",
                                                                "Increment (Method)", "Twice (Method)", "Value (PropGet)",
                                                                "Value (PropPut)"]
    tc = T.TestContainer()
    tc.show()
    assert tc.insert(os.path.join(d, "Counter.ctl"), os.path.join(d, "TcDemo.vbp"))
    assert tc.wait_ready(60000), tc.note.text()
    assert tc.windowTitle() == "ActiveX Control Test Container - Counter"
    dlg = T.InvokeDialog(tc)
    dlg.method.setCurrentText("Value (PropPut)")
    assert dlg.params.rowCount() == 1 and dlg.params.item(0, 0).text() == "Value"
    dlg.pvalue.setText("9")
    dlg.ptype.setCurrentText("VT_I4")
    dlg.set_value()
    dlg.invoke()
    assert dlg.exdesc.text() == "" and dlg.ret.text() == ""
    dlg.method.setCurrentText("Value (PropGet)")
    dlg.invoke()
    assert dlg.ret.text() == "9 (VT_I4)", dlg.ret.text()
    dlg.method.setCurrentText("Twice (Method)")
    dlg.pvalue.setText("1.25")
    dlg.ptype.setCurrentText("VT_R8")
    dlg.set_value()
    dlg.invoke()
    assert dlg.ret.text() == "2.5 (VT_R8)", dlg.ret.text()
    dlg.method.setCurrentText("Fail (Method)")
    dlg.invoke()
    assert dlg.exdesc.text() == "The counter failed" and dlg.exsrc.text() == "Counter", (dlg.exdesc.text(), dlg.exsrc.text())
    assert tc.invoke("call", "Increment", ["L:2"])[0] == "ok"
    assert tc.invoke("let", "Caption", ["S:Total="])[0] == "ok"
    _spin(lambda: tc.log.count() >= 6, 5000, link=tc.link)
    log = [tc.log.item(i).text() for i in range(tc.log.count())]
    assert log == ["Counter: Property Change: Value", "Counter: Changed {NewValue=9}", "Counter: Property Change: Value",
                   "Counter: Changed {NewValue=11}", "Counter: Property Change: Caption",
                   "Counter: Named {Who=Total=, Cancel=False}"], log
    assert [r[1:] for r in tc.bag()] == [["Value", "11", "VT_I4"], ["Caption", "Total=", "VT_BSTR"]]
    st = os.path.join(d, "counter.tcs")
    assert tc.save_state(st)
    assert open(st, encoding="utf-8").read().splitlines()[1:] == ["Value = 11", 'Caption = "Total="']
    assert tc.load_state(st) and tc.wait_ready(60000)
    assert tc.invoke("get", "Value", []) == ["ok", "11", "VT_I4"] and tc.invoke("get", "Caption", [])[1] == "Total="
    tc.close()


def t_errlook45(d):
    """Phase 45β: Error Lookup - the texts of a number in the tables of LinBASIC Studio (data/errlook.json): Visual
    Basic, Jet (DAO), ADO, Windows, the HRESULTs; 0x, &H, the digits of an HRESULT, negative numbers; ERRLOOK's messages;
    the window and the command line"""
    from lbstudio import errlook as E
    assert E.describe("9")[0] == "Visual Basic 9: Subscript out of range\nWindows 9: The storage control block address is invalid."
    t = E.describe("3021")[0].splitlines()
    assert t[0] == "Jet (DAO) 3021: No current record." and t[1].startswith("ADO 3021: Either BOF or EOF is True"), t
    assert E.describe("0x80004005")[0] == "HRESULT 0x80004005: Unspecified error"
    assert E.describe("-2147467259")[0] == "HRESULT 0x80004005: Unspecified error"
    assert E.describe("&H800A0009&")[0] == "Visual Basic 9 (FACILITY_CONTROL): Subscript out of range"
    assert E.describe("80070005")[0] == "Windows 5 (FACILITY_WIN32): Access is denied."
    assert E.describe("xyz") == (None, E.INVALID) and E.describe("99999") == (None, E.NOT_FOUND)
    dlg = E.make_dialog()
    dlg.value.setText("53")
    dlg.lookup()
    assert dlg.text.toPlainText().splitlines()[0] == "Visual Basic 53: File not found", dlg.text.toPlainText()
    import subprocess as _sp
    r = _sp.run([sys.executable, "-m", "lbstudio.errlook", "11"], capture_output=True, text=True, cwd=os.path.join(ROOT, "ide"))
    assert r.stdout.splitlines()[1] == "Visual Basic 11: Division by zero", r.stdout
    w = MainWindow()
    assert w.a_errlook.text() == "E&rror Lookup..." and w.a_spy.text() == "&Spy..." and \
        w.a_testcont.text() == "Act&iveX Control Test Container..."
    done(w)


def t_appicon47(d):
    """Phase 47: the icon of LinBASIC Studio (res/Icon.png -> res/appicon, packaging/make-icons.py): every size in the
    QIcon of the windows, transparent around the rounded square, the picture of the About box; the windows of the tools
    that run on their own (Error Lookup, Test Container) have it; make-icons.py --check"""
    from PyQt6.QtCore import QSize
    from PyQt6.QtGui import QImage, QIcon
    from lbstudio import paths as P
    ic = P.set_app_icon(app)
    sizes = sorted(s.width() for s in ic.availableSizes())
    assert sizes == [16, 24, 32, 48, 64, 128, 256, 512], sizes
    assert not app.windowIcon().isNull() and app.windowIcon().cacheKey() == ic.cacheKey()
    im = QImage(P.app_icon_file(256))
    assert im.size() == QSize(256, 256) and im.hasAlphaChannel()
    assert im.pixelColor(0, 0).alpha() == 0 and im.pixelColor(128, 128).alpha() == 255      # (the black: transparent)
    old = open(P.app_icon_file(256), "rb").read()
    assert open(os.path.join(P.RES_DIR, "linbasic-studio-256.png"), "rb").read() == old     # (lbvc --package's icon)
    w = MainWindow()
    assert not w.windowIcon().isNull()
    mb = w.about(show=False)
    pm = mb.iconPixmap()
    assert pm.width() == 64 and pm.height() == 64, (pm.width(), pm.height())
    a = pm.toImage().convertToFormat(QImage.Format.Format_ARGB32_Premultiplied)    # (a pixmap: premultiplied)
    b = QImage(P.app_icon_file(64)).convertToFormat(QImage.Format.Format_ARGB32_Premultiplied)
    assert a == b                                # (the 64 picture itself, not a scaled one)
    assert mb.windowTitle() == "About LinBASIC Studio" and "GPL-3.0-or-later" in mb.text()
    mb.deleteLater()
    from PyQt6.QtCore import QTimer
    from lbstudio import errlook as E, testcont as TC
    for main in (lambda: E.main([]), lambda: TC.main_standalone([])):
        app.setWindowIcon(QIcon())              # the tool sets it again
        # (closed and quit again and again until main returns: once was not enough when the tool's loop started after
        # it - the suite of Phase 48 waited for ever here)
        # (only the tool's own windows: a window an earlier test left, closed here, asked to save its project - a
        # QMessageBox in the timer, then another in that one's loop, for ever: the suite of Phase 49 hung so)
        before = set(app.topLevelWidgets())
        tm = QTimer()
        tm.timeout.connect(lambda: [x.close() for x in app.topLevelWidgets() if x.isVisible() and x not in before]
                           + [app.quit()])
        tm.start(50)
        main()
        tm.stop()
        assert sorted(s.width() for s in app.windowIcon().availableSizes())[-1] == 512
    P.set_app_icon(app)
    try:
        import PIL                              # noqa: F401 - (make-icons.py needs Pillow)
        import subprocess as _sp
        r = _sp.run([sys.executable, os.path.join(ROOT, "packaging", "make-icons.py"), "--check"],
                    capture_output=True, text=True)
        assert r.returncode == 0 and "icons: OK" in r.stdout, r.stdout + r.stderr
    except ImportError:
        print("     (no Pillow: make-icons.py --check not run)")
    done(w)


def t_marks_lbw(d):
    """the bookmarks and the breakpoints kept in <project>.lbw (MR on Discord: a bookmark that does not vanish after
    closing the IDE): Save Project writes it, Open Project reads it (the code windows and F5's breakpoints), a file
    changed outside the IDE (the marks find their lines by their text, a changed line loses its mark), a project closed
    without saving its code, Clear All: no file, a project group"""
    import json
    from lbstudio import styles as STL
    from lbstudio.mainwindow import MARK_BP
    w = MainWindow()
    w.show()
    p = w.project
    w.add_module("Module")
    m = p.module("Module1")
    code(w, m, "Sub Main()\n    Dim x As Long\n    x = 1\n    x = x + 1\n    Debug.Print x\nEnd Sub\n")
    f1 = p.module("Form1")
    code(w, f1, "Private Sub Form_Load()\n    Me.Caption = \"a\"\nEnd Sub\n")

    def mark(mod, line, bp=False):
        cw = w.open_code(mod)
        cw.editor.goto_line(line)
        (w.toggle_breakpoint if bp else w.toggle_code_bookmark)()

    mark(m, 3)
    mark(m, 2, bp=True)
    mark(f1, 1)
    saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Marks.vbp"))
    assert w.save_project()
    lbw = os.path.join(d, "Marks.lbw")
    data = json.load(open(lbw, encoding="utf-8"))
    assert data == {"version": 1, "modules": {
        "Form1.frm": {"bookmarks": [{"line": 2, "text": "    Me.Caption = \"a\""}]},
        "Module1.bas": {"bookmarks": [{"line": 4, "text": "    x = x + 1"}],
                        "breakpoints": [{"line": 3, "text": "    x = 1"}]}}}, data
    assert not os.path.exists(os.path.join(d, "Marks.vbw"))     # (VB6's files are left alone)
    vbp = os.path.join(d, "Marks.vbp")

    def reopen():
        w.close_group(ask=False)
        assert w.project is None
        assert w.open_project(vbp)
        q = w.project
        return q, q.module("Module1"), q.module("Form1")

    # the project closed and opened again: the marks are back, in the code window and for F5
    p, m, f1 = reopen()
    assert w._bookmarks(m) == [3] and w._breakpoints(m) == {2} and w._bookmarks(f1) == [1]
    cw = w.open_code(m)
    assert cw.editor.SendScintilla(S.SCI_MARKERGET, 3) & (1 << STL.MARK_BOOKMARK)
    assert cw.editor.SendScintilla(S.SCI_MARKERGET, 2) & (1 << MARK_BP)
    assert w.breakpoint_list() == [("Module1", 2 + 1 + m.code_offset())], w.breakpoint_list()   # (F5 gets it)
    # changed outside the IDE: two lines before them; the line of Form1's bookmark is not the same any more
    w.close_group(ask=False)
    bas = os.path.join(d, "Module1.bas")
    t = open(bas, newline="").read()
    first, rest = t.split("\r\n", 1)
    open(bas, "w", newline="").write(first + "\r\n' one\r\n' two\r\n" + rest)
    frm = os.path.join(d, "Form1.frm")
    open(frm, "w", newline="").write(open(frm, newline="").read().replace('Me.Caption = "a"', 'Me.Caption = "b"'))
    assert w.open_project(vbp)
    p, m, f1 = w.project, w.project.module("Module1"), w.project.module("Form1")
    assert w._bookmarks(m) == [5] and w._breakpoints(m) == {4} and w._bookmarks(f1) == [], \
        (w._bookmarks(m), w._breakpoints(m), w._bookmarks(f1))
    # a line typed and a bookmark on it, the project closed without saving (No): the file of the disk does not have
    # that line, so its bookmark goes, and the others find their lines
    cw = w.open_code(m)
    cw.editor.insertAt("' three\n", 0, 0)
    mark(m, 0)
    assert w._bookmarks(m) == [0, 6] and w._breakpoints(m) == {5}
    oq = QMessageBox.question
    QMessageBox.question = lambda *a, **k: QMessageBox.StandardButton.No
    try:
        w.close_project()
    finally:
        QMessageBox.question = oq
    assert w.project is None
    data = json.load(open(lbw, encoding="utf-8"))
    assert data["modules"]["Module1.bas"]["bookmarks"][0] == {"line": 1, "text": "' three"}, data
    assert w.open_project(vbp)
    p, m = w.project, w.project.module("Module1")
    assert w._bookmarks(m) == [5] and w._breakpoints(m) == {4}, (w._bookmarks(m), w._breakpoints(m))
    # Clear All Bookmarks and Clear All Breakpoints, saved: no .lbw
    w.clear_bookmarks()
    w.clear_breakpoints()
    assert w.save_project()
    assert not os.path.exists(lbw)
    # a project group: the marks of each project in its own .lbw
    mark(m, 5)
    lib = w.add_project("OleDll")
    cls = lib.module("Class1")
    code(w, cls, "Public Function Hello() As String\n    Hello = \"hi\"\nEnd Function\n")
    mark(cls, 1, bp=True)
    os.makedirs(os.path.join(d, "Lib"))
    saves(os.path.join(d, "Lib", "Class1.cls"), os.path.join(d, "Lib", "Lib.vbp"), os.path.join(d, "Both.vbg"))
    assert w.save_group()
    assert os.path.exists(lbw) and os.path.exists(os.path.join(d, "Lib", "Lib.lbw"))
    w.close_group(ask=False)
    assert w.open_project(os.path.join(d, "Both.vbg"))
    g = w.group
    app_p = next(q for q in g.projects if q.name == p.name)
    lib = next(q for q in g.projects if q is not app_p)
    assert w._bookmarks(app_p.module("Module1")) == [5]
    assert w._breakpoints(lib.module("Class1")) == {1}
    done(w)
    assert os.path.exists(lbw)                  # (closing the IDE writes them too)



def _touch_write(path, text):
    """a file written by another program: its time surely not the one the IDE knows"""
    st = os.stat(path) if os.path.exists(path) else None
    with open(path, "w", newline="") as f:
        f.write(text)
    if st is not None:
        os.utime(path, ns=(st.st_atime_ns, st.st_mtime_ns + 2_000_000_000))


def t_diskwatch(d):
    """the files of the project changed outside the IDE (MR on Discord, 15/12/2026, as VS / Notepad++ / VS Code): the
    IDE's own saves ask nothing; a changed module: Reload (its code window and designer again, the caret line, the
    bookmarks and breakpoints by their text) or Ignore (the module is changed, Save writes the IDE's text); a module
    with changes not saved: the question says so; two files: Reload All; a deleted file; the .vbp changed: the
    project again; QFileSystemWatcher's signal; Tools > Options: off"""
    from lbstudio import filewatch as FW
    asked, answers = [], []

    def ask(kind, path, dirty, many):
        asked.append((kind, os.path.basename(path), dirty, many))
        return answers.pop(0) if answers else "no"

    FW.ASK = ask
    try:
        w = MainWindow()
        w.show()
        p = w.project
        w.add_module("Module")
        m = p.module("Module1")
        code(w, m, "Sub Main()\n    Dim x As Long\n    x = 1\n    x = x + 1\n    Debug.Print x\nEnd Sub\n")
        f1 = p.module("Form1")
        saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "Disk.vbp"))
        assert w.save_project()
        w.disk.check()
        assert asked == [], asked               # (the IDE's own save)
        st = os.stat(os.path.join(d, "Module1.bas"))   # touched, the same bytes: nothing asked
        os.utime(os.path.join(d, "Module1.bas"), ns=(st.st_atime_ns, st.st_mtime_ns + 3_000_000_000))
        w.disk.check()
        assert asked == [], asked
        bas, frm, vbp = (os.path.join(d, n) for n in ("Module1.bas", "Form1.frm", "Disk.vbp"))
        # changed outside: Reload; the bookmark and the breakpoint find their lines, the caret stays on its line
        cw = w.open_code(m)
        cw.editor.goto_line(3)
        w.toggle_code_bookmark()
        cw.editor.goto_line(2)
        w.toggle_breakpoint()
        cw.editor.goto_line(4)
        t = open(bas, newline="").read()
        first, rest = t.split("\r\n", 1)
        _touch_write(bas, first + "\r\n' added outside\r\n" + rest)
        answers[:] = ["yes"]
        w.disk.check()
        assert asked == [("module", "Module1.bas", False, False)], asked
        assert "' added outside" in m.code_text() and not m.dirty
        cw = w.code_windows[m].widget()
        assert cw.text().startswith("' added outside\n") or "' added outside" in cw.text().split("\n")[0]
        assert w._bookmarks(m) == [4] and w._breakpoints(m) == {3}, (w._bookmarks(m), w._breakpoints(m))
        assert cw.editor.line_from_pos(cw.editor.pos()) == 4
        # the IDE's text changed and the file changed outside: the question says so; Ignore keeps the IDE's text
        asked.clear()
        cw.editor.insertAt("' typed\n", 0, 0)
        _touch_write(bas, open(bas, newline="").read() + "' two\r\n")
        answers[:] = ["no"]
        w.disk.check()
        assert asked == [("module", "Module1.bas", True, False)], asked
        assert "' typed" in cw.text() and "' two" not in cw.text() and m.dirty
        w.disk.check()
        assert len(asked) == 1                  # (asked once)
        assert w.save_project()
        assert "' typed" in open(bas, newline="").read()
        w.disk.check()
        assert len(asked) == 1
        # the designer of a form: closed and opened again with the file's form
        w.open_designer(f1)
        _touch_write(frm, open(frm, newline="").read().replace('Caption         =   "Form1"',
                                                                 'Caption         =   "Outside"'))
        _touch_write(bas, open(bas, newline="").read() + "' three\r\n")
        asked.clear()
        answers[:] = ["yes_all"]
        w.disk.check()
        assert [a[0] for a in asked] == ["module"] and asked[0][3] is True, asked   # (Reload All: one question)
        assert '"Outside"' in f1.sf.dumps() and "' three" in m.code_text()
        assert f1 in w.design_windows and not f1.dirty and not m.dirty
        # deleted: said, the IDE keeps the text, Save writes it again
        asked.clear()
        os.remove(bas)
        w.disk.check()
        assert asked == [("deleted", "Module1.bas", False, False)] and m.dirty, asked
        assert w.save_project() and os.path.exists(bas)
        w.disk.check()
        assert len(asked) == 1
        # the .vbp changed outside: the project again
        asked.clear()
        _touch_write(vbp, open(vbp, newline="").read().replace('Name="Project1"', 'Name="FromOutside"'))
        answers[:] = ["yes"]
        old = w.project
        w.disk.check()
        assert asked == [("project", "Disk.vbp", False, False)], asked
        assert w.project is not old and w.project.name == "FromOutside", w.project.name
        # QFileSystemWatcher: the change seen without asking for it
        asked.clear()
        m = w.project.module("Module1")
        _touch_write(bas, open(bas, newline="").read() + "' four\r\n")
        answers[:] = ["yes"]
        t0 = time.time()
        while not asked and time.time() - t0 < 5:
            app.processEvents()
            time.sleep(0.05)
        assert asked == [("module", "Module1.bas", False, False)], asked
        assert "' four" in m.code_text()
        # Tools > Options > Environment: Detect files changed outside LinBASIC Studio off
        asked.clear()
        w.S["watch_files"] = False
        _touch_write(bas, open(bas, newline="").read() + "' five\r\n")
        w.disk.check()
        assert asked == [] and "' five" not in m.code_text()
        w.S["watch_files"] = True
        from lbstudio.dialogs import OptionsDialog
        dlg = OptionsDialog(w)
        assert dlg.watch_files.isChecked()
        dlg.watch_files.setChecked(False)
        dlg._ok()
        assert w.S["watch_files"] is False
        w.S["watch_files"] = True
        done(w)
    finally:
        FW.ASK = _unexpected_ask


def t_paths_mr(d):
    """the full path of a library with Copy and Open Containing Folder (MR on Discord, 15/12/2026): Project >
    References (a fixed library: the runtime's file; a file on the computer; a library whose description LinBASIC
    Studio carries), Project > Components (a library of the forms runtime: its file; Selected Items Only as VB6's);
    Open Containing Folder and Copy Full Path in the Project Explorer and the code window"""
    from lbstudio import filewatch as FW, references as R
    from lbstudio.dialogs import ComponentsDialog
    from lbstudio.references import ReferencesDialog
    FW.REVEAL_LOG = log = []
    try:
        w = MainWindow()
        w.show()
        saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Paths.vbp"))
        assert w.save_project()
        p = w.project
        dlg = ReferencesDialog(w, p, w.group)
        dlg.list.setCurrentRow(0)               # Visual Basic For Applications
        assert dlg.loc.path == paths.runtime_file("vbrt") and "runtime of LinBASIC Studio" in dlg.loc.text()
        dlg.loc.copy_path()
        assert QApplication.clipboard().text() == paths.runtime_file("vbrt")
        row = next(i for i, x in enumerate(dlg.items) if x["kind"] == "fixed" and x["desc"].startswith("Visual Basic objects"))
        dlg.list.setCurrentRow(row)
        assert dlg.loc.path == paths.runtime_file("forms")
        # a file of Windows named by the .vbp, found on this computer from the folder of the project
        os.makedirs(os.path.join(d, "Libs"))
        open(os.path.join(d, "Libs", "My.tlb"), "wb").write(b"x")
        assert R.location_of({"kind": "G", "location": "libs\\my.TLB", "guid": "{1}"}, d)[1] == \
            os.path.join(d, "Libs", "My.tlb")
        text, path = R.location_of({"kind": "G", "location": "C:\\Windows\\SysWOW64\\stdole2.tlb",
                                    "guid": "{00020430-0000-0000-C000-000000000046}"}, d)
        assert path == "C:\\Windows\\SysWOW64\\stdole2.tlb" and "not on this computer" in text, text
        dlg.list.setCurrentRow(row)
        dlg.loc.open_folder()                   # (REVEAL_LOG: nothing is opened in a test)
        assert log == [paths.runtime_file("forms")], log
        log.clear()
        dlg.reject()
        # Components: a library of the forms runtime, Selected Items Only
        cd = ComponentsDialog(w, p)
        from PyQt6.QtCore import Qt as _Qt
        keys = [cd.list.item(i).data(_Qt.ItemDataRole.UserRole) for i in range(cd.list.count())]
        text, path = cd.location("MSComctlLib")
        assert path == paths.runtime_file("forms") and "MSCOMCTL.OCX" in text.upper() and "ListView" in text, text
        cd.list.item(keys.index("MSComctlLib")).setCheckState(_Qt.CheckState.Checked)
        cd.selected_only.setChecked(True)
        shown = [cd.list.item(i).data(_Qt.ItemDataRole.UserRole) for i in range(cd.list.count())
                 if not cd.list.item(i).isHidden()]
        assert shown == [k for k in keys if k in cd.checked()] and "MSComctlLib" in shown, shown
        assert not cd.list.currentItem().isHidden()
        cd.list.item(keys.index("MSComctlLib")).setCheckState(_Qt.CheckState.Unchecked)   # (unchecked: hidden at once)
        assert cd.list.item(keys.index("MSComctlLib")).isHidden()
        cd.selected_only.setChecked(False)
        assert all(not cd.list.item(i).isHidden() for i in range(cd.list.count()))
        cd.reject()
        # the Project Explorer: Open Containing Folder, Copy Full Path of a file and of the project
        from PyQt6.QtWidgets import QMenu
        f1 = p.module("Form1")
        w.select_in_tree(f1)
        menu = QMenu(w)
        w.pe_menu(menu, w.tree.currentItem())
        acts = {a.text().replace("&", ""): a for a in menu.actions()}
        assert acts["Open Containing Folder"].isEnabled()
        acts["Open Containing Folder"].trigger()
        acts["Copy Full Path"].trigger()
        assert log == [f1.path] and QApplication.clipboard().text() == os.path.abspath(f1.path), log
        w.select_project_in_tree(p)
        menu = QMenu(w)
        w.pe_menu(menu, w.tree.currentItem())
        acts = {a.text().replace("&", ""): a for a in menu.actions()}
        acts["Copy Full Path"].trigger()
        assert QApplication.clipboard().text() == p.path
        # a module never saved: grey
        w.add_module("Module")
        m = p.module("Module1")
        w.select_in_tree(m)
        menu = QMenu(w)
        w.pe_menu(menu, w.tree.currentItem())
        acts = {a.text().replace("&", ""): a for a in menu.actions()}
        assert not acts["Open Containing Folder"].isEnabled()
        done(w)
    finally:
        FW.REVEAL_LOG = None


def t_lickey(d):
    """a licensed control (Innovasys ButtonPlus of MR on Discord, 15/12/2026; here tests/ide/lic: a control of VB6 made
    with Require License Key): a program of Windows carries its runtime licence key as VB6's Make keeps it - the
    properties of the control get _LbLicKey (ocxlic: lbaxhost.exe lickey on Windows; LBVC_LICKEYS on Linux), none
    for Linux and none without a key (VB6 oracle VB-TESTS/DEV-LIC on the Win7 VMs: with the key the control is made
    on a computer without the design licence, without it not)"""
    from lbvc import ocxlic
    from lbvc.driver import compile_project
    src = os.path.join(HERE, "lic")
    for f in ("LicHost.vbp", "Form1.frm", "LicCtl.ocx"):  # (not LicCtl.vbp: its source would be compiled in)
        shutil.copy(os.path.join(src, f), d)
    keys = os.path.join(d, "keys.txt")
    open(keys, "w").write("{472aa82d-ea7d-42c5-afc3-7f0f90ca510f}\ticadhaackcoaah\n")
    old = os.environ.get("LBVC_LICKEYS"), ocxlic.TARGET
    try:
        def c_of(target, env):
            ocxlic.TARGET = target
            ocxlic._CACHE.clear()
            if env:
                os.environ["LBVC_LICKEYS"] = keys
            else:
                os.environ.pop("LBVC_LICKEYS", None)
            csrc, _ = compile_project([os.path.join(d, "LicHost.vbp")], "cp1252")
            return str(csrc) + "".join(str(u) for u in getattr(csrc, "units", ()))
        c = c_of("win32", True)
        assert '"_LbClsid"' in c and '"_LbLicKey", "sicadhaackcoaah"' in c.replace('",\n', '", '), \
            [l for l in c.splitlines() if "_Lb" in l][:4]
        assert '"_LbLicKey"' not in c_of("win32", False)
        assert '"_LbLicKey"' not in c_of("linux", True)
    finally:
        if old[0] is None:
            os.environ.pop("LBVC_LICKEYS", None)
        else:
            os.environ["LBVC_LICKEYS"] = old[0]
        ocxlic.TARGET = old[1]

def t_imgedit45(d):
    """Phase 45δ: the Image Editor of the Resource Editor - a new icon (two device images: 32x32 16 colours drawn with
    Filled Rectangle and Line, 16x16 256 colours), a new cursor with its hot spot, a new bitmap (Fill); OK, the .res
    written, read back: the pixels, the AND mask, the hot spot; Undo; the pictures of the tree"""
    from PyQt6.QtGui import QColor
    from lbstudio import imgedit as IE, resmodel as R, resedit as RE
    w = MainWindow()
    ed = w.resource_editor()
    it = ed.new_image("icon", run=False)
    dlg = ed.edit_image(it, run=False)
    c = dlg.canvas
    z = c.zoom
    at = lambda x, y: QPoint(x * z + z // 2, y * z + z // 2)
    dlg.set_color(False, QColor(255, 0, 0))
    dlg.set_tool("frect")
    QTest.mousePress(c, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, at(2, 2))
    QTest.mouseMove(c, at(9, 9))
    QTest.mouseRelease(c, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, at(9, 9))
    dlg.set_color(False, QColor(0, 0, 255))
    dlg.set_tool("line")
    QTest.mousePress(c, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, at(0, 31))
    QTest.mouseRelease(c, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, at(31, 31))
    img = dlg.cur_img()
    assert QColor.fromRgba(img.pixel(5, 5)).getRgb() == (255, 0, 0, 255) and img.pixel(0, 0) == IE.TRANSPARENT
    assert QColor.fromRgba(img.pixel(20, 31)).getRgb() == (0, 0, 255, 255)
    dlg.set_tool("pencil")
    QTest.mousePress(c, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, at(15, 15))
    QTest.mouseRelease(c, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, at(15, 15))
    assert QColor.fromRgba(dlg.cur_img().pixel(15, 15)).getRgb() == (0, 0, 255, 255)
    dlg.undo()
    assert dlg.cur_img().pixel(15, 15) == IE.TRANSPARENT
    dlg.doc.images.append([IE.Doc.blank(16, 16), 8, (0, 0)])
    dlg.fill_formats()
    assert [dlg.formats.item(i).text() for i in range(dlg.formats.count())] == ["32x32, 16 colors", "16x16, 256 colors"]
    dlg.formats.setCurrentRow(1)
    dlg.set_color(False, QColor(0, 128, 0))
    dlg.set_tool("fill")
    QTest.mousePress(dlg.canvas, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier,
                     QPoint(dlg.canvas.zoom // 2, dlg.canvas.zoom // 2))
    dlg.ok()
    cur = ed.new_image("cursor", run=False)
    cd = ed.edit_image(cur, run=False)
    assert "hotspot" in cd.tool_acts and "hotspot" not in dlg.tool_acts
    cd.set_tool("hotspot")
    QTest.mousePress(cd.canvas, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier,
                     QPoint(7 * cd.canvas.zoom + 1, 3 * cd.canvas.zoom + 1))
    cd.set_tool("pencil")
    QTest.mousePress(cd.canvas, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, QPoint(1, 1))
    QTest.mouseRelease(cd.canvas, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, QPoint(1, 1))
    cd.ok()
    bm = ed.new_image("bitmap", run=False)
    bd = ed.edit_image(bm, run=False)
    bd.set_color(False, QColor(255, 255, 0))
    bd.set_tool("fill")
    QTest.mousePress(bd.canvas, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, QPoint(3, 3))
    bd.ok()
    path = os.path.join(d, "img45.res")
    ed.res.save(path)
    res = R.ResFile.load(path)
    icon, curs, bmp = [x for x in res.items if x.kind == "icon"][0], [x for x in res.items if x.kind == "cursor"][0], \
        [x for x in res.items if x.kind == "bitmap"][0]
    assert [(e["w"], e["h"], e["bits"]) for e, _, _ in icon.images] == [(32, 64, 4), (16, 32, 8)]
    i0, b0 = IE.decode_dib(icon.images[0][1], mask=True)
    assert b0 == 4 and QColor.fromRgba(i0.pixel(5, 5)).getRgb() == (255, 0, 0, 255) and i0.pixel(0, 0) == IE.TRANSPARENT
    i1, _ = IE.decode_dib(icon.images[1][1], mask=True)
    assert QColor.fromRgba(i1.pixel(8, 8)).getRgb() == (0, 128, 0, 255)
    assert curs.images[0][1][:4] == b"\x07\x00\x03\x00", curs.images[0][1][:4]
    ib, bb = IE.decode_dib(bmp.data)
    assert bb == 24 and QColor.fromRgba(ib.pixel(31, 31)).getRgb() == (255, 255, 0, 255)
    for x in (icon, curs, bmp):
        assert not RE.pixmap_of(x).isNull(), x.kind       # (Qt's own readers of .ico / .cur / .bmp read them)
    done(w)



def t_udoc56(d):
    """ActiveX Documents (Phase 56): Project > Add User Document (only for an ActiveX EXE / DLL; its .dob as VB6
    writes a new one), its designer and Properties (ScrollBars, H/VScrollSmallChange), F5 (the document host opens
    the document of Project Properties > Debugging > Start component), the New Project templates ActiveX Document
    Dll / Exe, and the ActiveX Document Migration Wizard: the same .dob and .vbp lines as VB6's add-in (oracle
    VB-TESTS/DEV-56 mw, mw2: tests/ide/axdw56)"""
    import shutil
    import subprocess
    from lbstudio import templdlg
    from lbstudio.vbmodel import VBProject as Project
    from lbstudio.axdocwiz import AxDocWizard, ADDIN
    from lbstudio import axdocwizgen as G
    from lbstudio.resedit import AddInManagerDialog, AXDOCWIZ, ADDINS, NOT_HERE
    w = MainWindow()
    w.show()
    # ---- Add User Document: grey in a Standard EXE, a new user document in an ActiveX DLL
    w.update_title()
    assert not w.a_add_udoc.isEnabled()
    w.new_project("OleDll")
    w.update_title()
    assert w.a_add_udoc.isEnabled()
    p = w.project
    m = w.add_module("UserDocument")
    assert m.name == "UserDocument1" and m.kind == "UserDocument" and m.rel == "UserDocument1.dob"
    f = w.current_designer()
    assert f is not None
    f.place_new("CommandButton", QRect(16, 16, 96, 30), None)
    f.select([])                                # the user document itself
    app.processEvents()
    w.fill_properties()
    names = [r.name for r in w.props.rows]
    for n in ("ScrollBars", "HScrollSmallChange", "VScrollSmallChange", "ContinuousScroll"):
        assert n in names, (n, names)
    code(w, m, 'Private Sub UserDocument_Show()\n    Open App.Path & "/out.txt" For Output As #1\n'
               '    Print #1, "doc1 "; TypeName(Parent)\n    Close #1\n    End\nEnd Sub\n')
    m2 = w.add_module("UserDocument")
    code(w, m2, 'Private Sub UserDocument_Show()\n    Open App.Path & "/out.txt" For Output As #1\n'
                '    Print #1, "doc2 "; Parent.LocationName\n    Close #1\n    End\nEnd Sub\n')
    saves(os.path.join(d, "Class1.cls"), os.path.join(d, "UserDocument1.dob"), os.path.join(d, "UserDocument2.dob"),
          os.path.join(d, "Docs.vbp"))
    assert w.save_project_as()
    dob = open(os.path.join(d, "UserDocument1.dob"), encoding="cp1252").read()
    assert dob.startswith("VERSION 5.00\nBegin VB.UserDocument UserDocument1 \n") or \
        dob.startswith("VERSION 5.00\r\nBegin VB.UserDocument UserDocument1 \r\n"), dob[:80]
    for s in ("HScrollSmallChange=   225", "VScrollSmallChange=   225", "Attribute VB_Creatable = True",
              "Attribute VB_PredeclaredId = False", "Attribute VB_Exposed = True", "Begin VB.CommandButton Command1"):
        assert s in dob, (s, dob)
    vbp = open(os.path.join(d, "Docs.vbp"), encoding="cp1252").read()
    assert "UserDocument=UserDocument1.dob" in vbp and "UserDocument=UserDocument2.dob" in vbp, vbp
    # ---- F5: the host opens the first document (no Start component), then the one Project Properties names
    out = os.path.join(d, "out.txt")
    w.run_start()
    wait(w, 120)
    assert open(out).read().strip() == "doc1 IWebBrowser2", open(out).read()
    os.remove(out)
    p.vbp.set("DebugStartupOption", "1")
    p.vbp.set("DebugStartupComponent", "UserDocument2")
    w.run_start()
    wait(w, 120)
    assert open(out).read().strip() == "doc2 UserDocument2.vbd", open(out).read()
    # ---- File > Make on Linux (Phase 56b): the host program and the .vbd files, as lbvc Docs.vbp makes them (VB6's
    # Make: the DLL and the .vbd files next to it)
    from lbstudio.dialogs import MakeDialog
    real_exec = MakeDialog.exec
    seen = {}

    def make_exec(self):
        seen.update({k: b.text() for k, b in self.buttons.items()})
        self.buttons["linux"].setChecked(True)
        seen["path"] = self.path.text()
        return 1
    MakeDialog.exec = make_exec
    try:
        w.make_exe()
    finally:
        MakeDialog.exec = real_exec
    assert seen["linux"] == "Linux x86_64 (the document host program and the .vbd files)", seen
    wait(w, 240)
    host = seen["path"]
    assert os.path.dirname(host) == d, host
    assert os.path.isfile(host) and os.access(host, os.X_OK), os.listdir(d)
    for n in ("UserDocument1", "UserDocument2"):
        b = open(os.path.join(d, n + ".vbd"), "rb").read()
        assert len(b) == 1536 and b[:8] == bytes.fromhex("D0CF11E0A1B11AE1"), (n, len(b))
    os.remove(os.path.join(d, "UserDocument1.vbd"))
    r = subprocess.run([host], cwd=d, env=dict(os.environ, VBRT_UDOC_START="UserDocument1"), timeout=120)
    assert open(out).read().strip() == "doc1 IWebBrowser2", open(out).read()   # (its .vbd made again by the host)
    os.remove(out)
    done(w)
    # ---- the templates of File > New Project
    w = MainWindow()
    w.show()
    texts = [t for t, _ in templdlg.entries(w, "Project")]
    assert "ActiveX Document Dll" in texts and "ActiveX Document Exe" in texts, texts
    for t, ptype in (("ActiveX Document Dll", "OleDll"), ("ActiveX Document Exe", "OleExe")):
        q = Project.from_template(os.path.join(templdlg.folder_of(w, "Projects"), t + ".vbp"))
        assert q.ptype == ptype and [(x.kind, x.name) for x in q.modules] == [("UserDocument", "UserDocument1")]
    # ---- the ActiveX Document Migration Wizard: an add-in of the Add-In Manager
    desc = dict(ADDINS)[AXDOCWIZ]
    assert AXDOCWIZ == ADDIN and NOT_HERE not in desc and not w.a_axdocwiz.isVisible()
    am = AddInManagerDialog(w)
    am.state[AXDOCWIZ] = [True, False, False]
    am._ok()
    w.apply_addins()
    assert w.axdocwiz_loaded and w.a_axdocwiz.isVisible() and \
        w.a_axdocwiz.text() == "ActiveX Document Migration Wizard..."
    src = os.path.join(HERE, "axdw56")
    # (Phase 56b: mw3 / mw5 without "Comment out invalid code?", mw4 with it; Form4 has both Form_Initialize and
    #  Form_Load, Form5's ClientHeight 2000 is 1995 in VB6's .dob - VB-TESTS/DEV-56/b)
    for case, forms, remove, dll, vbpname, comment in (
            ("mw", ["Form1", "Form2"], False, True, "MigTest.vbp", True),
            ("mw2", ["Form3"], True, False, "MigTest2.vbp", True),
            ("mw3", ["Form4", "Form5"], False, True, "MigTest3.vbp", False),
            ("mw4", ["Form4", "Form5"], False, True, "MigTest3.vbp", True),
            ("mw5", ["Form4", "Form5"], False, True, "MigTest3.vbp", False)):
        cd = os.path.join(d, case)
        shutil.copytree(os.path.join(src, case, "orig"), cd)
        w.open_project(os.path.join(cd, vbpname))
        wz = AxDocWizard(w, quiet=True)
        assert wz.key == "intro" and [x.name for x in wz.forms] == forms
        wz.step(1)
        assert wz.key == "forms"
        wz.step(1)                              # no form chosen
        assert wz.key == "forms" and wz.messages[-1] == G.NO_FORM
        for n in forms:
            wz.check(n)
        wz.step(1)
        assert wz.key == "options" and wz.type_group.isVisibleTo(wz)
        assert not wz.cb_comment.isChecked() and not wz.cb_remove.isChecked() and wz.rb_exe.isChecked()   # (VB6's)
        wz.cb_comment.setChecked(comment)
        wz.cb_remove.setChecked(remove)
        (wz.rb_dll if dll else wz.rb_exe).setChecked(True)
        wz.step(1)
        assert wz.key == "finished"
        made = wz.finish()
        assert [c.form for c in made] == forms
        for n in forms:
            assert (G.FLAGGED.format(n) in wz.messages) == comment, wz.messages
        assert wz.summary_dialog is not None
        vb6 = open(os.path.join(src, "AXDocWiz.txt"), "rb").read()        # VB6's Summary Report, saved
        assert wz.summary_dialog.save(os.path.join(d, case + "-AXDocWiz.txt")) and \
            open(os.path.join(d, case + "-AXDocWiz.txt"), "rb").read() == vb6
        q = w.project
        assert q.ptype == ("OleDll" if dll else "OleExe") and q.dirty
        assert w.save_project()
        for n in forms:
            new = G.doc_name(n, remove)
            got = open(os.path.join(cd, new + ".dob"), "rb").read()
            want = open(os.path.join(src, case, "expected", new + ".dob"), "rb").read()
            assert got == want, (new, got, want)
        v = [ln for ln in open(os.path.join(cd, vbpname), encoding="cp1252").read().splitlines()]
        assert v[0] == ("Type=OleDll" if dll else "Type=OleExe") and 'Startup="(None)"' in v and \
            'CompatibleMode="1"' in v and "StartMode=1" in v, v
        docs = [ln for ln in v if ln.startswith("UserDocument=")]
        assert docs == [f"UserDocument={G.doc_name(n, remove)}.dob" for n in forms], docs
        assert any(ln.startswith("Form=") for ln in v) == (not remove), v
        if case == "mw":                        # (the user documents after the modules, as VB6's .vbp)
            assert v.index("UserDocument=docForm1.dob") == v.index("Module=Module1; Module1.bas") + 1, v
        rc = subprocess.run([sys.executable, "-m", "lbvc", "--check", os.path.join(cd, vbpname)],
                            cwd=os.path.join(ROOT, "compiler"), capture_output=True, text=True)
        assert rc.returncode == 0, rc.stderr
        if case == "mw5":                       # Project > Add User Document, then Save: VB6's bytes (b/mw5/udoc)
            um = w.add_module("UserDocument")
            assert um.name == "UserDocument1"
            saves(os.path.join(cd, "UserDocument1.dob"))
            assert w.save_project()
            got = open(os.path.join(cd, "UserDocument1.dob"), "rb").read()
            want = open(os.path.join(src, "udoc", "UserDocument1.dob"), "rb").read()
            assert got == want, (got, want)
            assert "UserDocument=UserDocument1.dob" in open(os.path.join(cd, vbpname), encoding="cp1252").read()
    done(w)


def t_webclass57(d):
    """IIS Applications (Phase 57): the New Project template IIS Application (its WebClass1.Dsr as VB6 writes it,
    VB-TESTS/DEV-57 snap/fresh), Project > Add WebClass (an ActiveX DLL only), the WebClass designer as VB6's (the
    tree of HTML Template / Custom WebItems, the tags of a template, Connect to WebItem / Custom Event, Disconnect,
    custom events, rename, the Properties window), the template copied into the project's folder with the URLs of
    the connections as VB6's designer writes them (DEV-57 s1), the code window's objects and events, F5 (the web
    server of LinBASIC and the page of the start), Make on Linux (the server program and VB6's .asp)"""
    import shutil
    import urllib.request
    from lbstudio import templdlg, wcmodel as W, webclassdesign as WD
    from lbstudio.vbmodel import VBProject as Project
    src = os.path.join(HERE, "wc57")
    os.environ["LBSTUDIO_BROWSER"] = "none"
    w = MainWindow()
    w.show()
    w.update_title()
    assert not w.a_add_webclass.isEnabled()          # (a Standard EXE)
    texts = [t for t, _ in templdlg.entries(w, "Project")]
    assert "IIS Application" in texts, texts
    tpl = os.path.join(templdlg.folder_of(w, "Projects"), "IIS Application.vbp")
    q = Project.from_template(tpl)
    assert q.ptype == "OleDll" and [(x.kind, x.name, x.designer_kind) for x in q.modules] == \
        [("Designer", "WebClass1", "WebClass")]
    q = w.project_from_template(tpl)
    w.update_title()
    assert w.a_add_webclass.isEnabled()
    assert w.rename_project(q, "Wc57") is None
    m = q.modules[0]
    saves(os.path.join(d, "WebClass1.Dsr"), os.path.join(d, "Wc57.vbp"))
    assert w.save_project_as()
    got = open(os.path.join(d, "WebClass1.Dsr"), "rb").read()
    want = open(os.path.join(src, "vb6", "WebClass1.Dsr"), "rb").read()
    assert got == want, (got, want)                  # (VB6's new IIS Application, saved)
    v = open(os.path.join(d, "Wc57.vbp"), encoding="cp1252").read().splitlines()
    i = v.index("Designer=WebClass1.Dsr")
    assert v[i - 1].startswith("Reference=*\\G{198887E2-AC76-11D0-A77C-00A024A55AB0}#1.0#0#") and \
        v[i + 1].startswith("Reference=*\\G{D97A6DA0-A85C-11CF-83AE-00A0C90C2BD8}#2.0#0#"), v
    assert "Unattended=-1" in v and "Retained=1" in v and 'CompatibleMode="1"' in v, v
    # ---- the designer: two templates, a custom WebItem with a custom event
    dz = w.open_designer(m)
    assert isinstance(dz, WD.WebClassDesigner), dz
    assert w.design_windows[m].windowTitle().startswith("Wc57 - WebClass1 (WebClass)")
    p1 = dz.add_template(os.path.join(src, "src", "Page1.htm"))
    p2 = dz.add_template(os.path.join(src, "src", "Page2.htm"))
    assert (p1.name, p2.name) == ("Template1", "Template2")    # (VB6 tpl57b: Template<n>, then renamed)
    assert dz.rename(p1, "Page1") is None and dz.rename(p2, "Page2") is None
    assert (p1.name, p1.template, p1.dispid, p2.name, p2.dispid) == ("Page1", "Page1.htm", 1280, "Page2", 1281)
    # (Phase 57b: the copy as VB6's designer writes it through MSHTML, byte for byte - o2 Page2.htm)
    assert open(os.path.join(d, "Page2.htm"), "rb").read() == open(os.path.join(src, "vb6", "Page2.htm"), "rb").read()
    assert os.path.isfile(os.path.join(d, "Page1.htm")) and os.path.isfile(os.path.join(d, "Page2.htm"))
    assert p1.original == os.path.join(src, "src", "Page1.htm") and p1.relpath
    info = dz.add_custom("Info")
    assert info.dispid == 1282 and not info.is_template
    dz.select("Info")
    det = dz.add_event("Detail")
    assert det.tagtype == W.CUSTOM_EVENT_TAGTYPE and det.dispid == 1280
    # the tags of Page1 (VB6: Body1 BACKGROUND, Hyperlink1..3 HREF, Form1 ACTION, Img1 SRC / DYNSRC / LOWSRC / USEMAP)
    dz.select("Page1")
    rows = [(dz.list.topLevelItem(i).text(0), dz.list.topLevelItem(i).text(1), dz.list.topLevelItem(i).text(2))
            for i in range(dz.list.topLevelItemCount())]
    assert rows == [("Body1", "BACKGROUND", "<None>"), ("Hyperlink1", "HREF", "<None>"), ("Hyperlink2", "HREF", "<None>"),
                    ("Hyperlink3", "HREF", "<None>"), ("Form1", "ACTION", "<None>"), ("Img1", "SRC", "<None>"),
                    ("Img1", "DYNSRC", "<None>"), ("Img1", "LOWSRC", "<None>"), ("Img1", "USEMAP", "<None>")], rows
    assert [dz.list.headerItem().text(c) for c in range(4)] == ["Tag", "Attribute", "Target", "HTML Context"]
    menu = dz._list_menu(dz.list.visualItemRect(dz.list.topLevelItem(1)).center())
    assert [a.text().split("\t")[0].replace("&", "") for a in menu.actions() if not a.isSeparator()] == \
        ["Connect to Custom Event", "Connect to WebItem", "Disconnect", "View Code"]
    assert not [a for a in menu.actions() if a.text().replace("&", "") == "Disconnect"][0].isEnabled()
    menu.close()
    dz.select_tag("Hyperlink1")
    assert dz.connect_item("Page2") is p2
    dz.select_tag("Hyperlink2")
    assert dz.connect_item("Info") is info
    dz.select_tag("Hyperlink3")
    assert dz.connect_event().name == "Hyperlink3"
    dz.select_tag("Form1")
    assert dz.connect_event().name == "Form1"
    rows = {dz.list.topLevelItem(i).text(0): dz.list.topLevelItem(i).text(2) for i in range(5)}
    assert rows == {"Body1": "<None>", "Hyperlink1": "Page2", "Hyperlink2": "Info", "Hyperlink3": "Hyperlink3",
                    "Form1": "Form1"}, rows
    # the copy of the template with the URLs of its connections: VB6's (DEV-57 o2 Page1.htm), byte for byte
    page = open(os.path.join(d, "Page1.htm"), "rb").read()
    assert page == open(os.path.join(src, "vb6", "Page1.htm"), "rb").read(), page
    # the tree: the events of the tags under their template, the custom event under its item
    tree = []

    def walk(x, depth):
        tree.append("  " * depth + x.text(0))
        for i in range(x.childCount()):
            walk(x.child(i), depth + 1)
    walk(dz.tree.topLevelItem(0), 0)
    assert tree == ["WebClass1", "  HTML Template WebItems", "    Page1", "      Form1", "      Hyperlink3", "    Page2",
                    "  Custom WebItems", "    Info", "      Detail"], tree
    # Disconnect: the tag's own URL back in the template; connected again
    dz.select("Page1")
    dz.select_tag("Hyperlink2")
    assert dz.disconnect()
    assert '<A href="custom.htm">' in open(os.path.join(d, "Page1.htm"), encoding="cp1252").read()
    dz.select_tag("Hyperlink2")
    dz.connect_item("Info")
    # a rename: the URLs follow
    dz.select("Page2")
    assert dz.rename(p2, "Page 2") == WD.MSG_BADNAME and dz.rename(p2, "Info") == WD.MSG_SAMENAME
    assert dz.rename(p2, "PageTwo") is None
    assert 'href="WebClass1.ASP?WCI=PageTwo&amp;WCU"' in open(os.path.join(d, "Page1.htm"), encoding="cp1252").read()
    assert dz.rename(p2, "Page2") is None
    # the Properties window: "WebClass1 IWebClass" / "Page1 IWebItem" (VB6 DEV-57)
    dz.select("WebClass1")
    app.processEvents()
    assert w.props.obj.itemText(0) == "WebClass1 IWebClass", w.props.obj.itemText(0)
    assert [r.name for r in w.props.rows] == ["(Name)", "NameInURL", "Public", "StateManagement"]
    st = next(r for r in w.props.rows if r.name == "StateManagement")
    w.props.commit(st, 2)
    assert dz.model.state == 2 and "StateManagementType=   2" in W.WcModel(m.sf).text()
    w.props.commit(st, 1)
    dz.select("Page1")
    app.processEvents()
    assert w.props.obj.itemText(0) == "Page1 IWebItem"
    assert [r.name for r in w.props.rows] == ["(Name)", "ReScanReplacements", "TagPrefix"]
    # the code: o2's, the objects and events of the code window
    code(w, m, open(os.path.join(src, "code1.txt"), encoding="cp1252").read())
    cw = w.open_code(m)
    cw.fill_objects()
    objs = [cw.obj_box.itemText(i) for i in range(cw.obj_box.count())]
    assert objs[1:] == ["WebClass", "Info", "Page1", "Page2"], objs
    cw._fill_procs("Page1")
    procs = [cw.proc_box.itemText(i) for i in range(cw.proc_box.count())]
    for e in ("ProcessTag", "Respond", "UserEvent", "Form1", "Hyperlink3"):
        assert e in procs, (e, procs)
    cw._fill_procs("WebClass")
    procs = [cw.proc_box.itemText(i) for i in range(cw.proc_box.count())]
    assert procs == ["BeginRequest", "EndRequest", "FatalErrorResponse", "Initialize", "Start", "Terminate"], procs
    assert w.save_project()
    dsr = open(os.path.join(d, "WebClass1.Dsr"), encoding="cp1252").read()
    for s1 in ('Template        =   "Page1.htm"', 'BoundItem       =   "Page2"', 'BoundEvent      =   "Hyperlink3"',
               'Name            =   "Detail"', "TagType         =   7536755", 'OriginalURL     =   "custom.htm"'):
        assert s1 in dsr, (s1, dsr[:3000])
    # the compiler reads it as it reads VB6's
    from lbvc.designers import webclass_info
    from lbvc.project.source import load_source
    wi = webclass_info(load_source(os.path.join(d, "WebClass1.Dsr")))
    assert [(x["name"], x["template"], [e for e, _ in x["events"]]) for x in wi["items"]] == \
        [("Info", "", ["Detail"]), ("Page1", "Page1.htm", ["Form1", "Hyperlink3"]), ("Page2", "Page2.htm", [])], wi
    # ---- F5: the WebClasses in the web server of LinBASIC, the page of the start
    os.makedirs(os.path.join(d, "ev"), exist_ok=True)
    w.runner.webclass_url = None
    w.run_start()
    t0 = time.time()
    while time.time() - t0 < 180 and not getattr(w.runner, "webclass_url", None):
        app.processEvents()
        time.sleep(0.05)
        assert w.runner.state != "design" or time.time() - t0 < 1, "the server ended"
    url = w.runner.webclass_url
    assert url and url.endswith("/Wc57/WebClass1.ASP"), url
    body = urllib.request.urlopen(url, timeout=30).read().decode("cp1252")
    assert "<P>Hello, nobody.</P>" in body and 'href="WebClass1.ASP?WCI=Page2&amp;WCU=" ' in body and \
        'ACTION="WebClass1.ASP?WCI=Page1&amp;WCE=Form1&amp;WCU="' in body and "KEPT TAGS" in body, body
    body = urllib.request.urlopen(url + "?WCI=Info", timeout=30).read().decode("cp1252")
    assert "URLFor(Page1)=WebClass1.ASP?WCI=Page1<br>" in body, body
    w.run_end()
    wait(w, 30)
    assert "Start;" in open(os.path.join(d, "ev", "ev.txt"), encoding="cp1252").read()
    # ---- Make on Linux: the server program and the .asp of VB6 next to it
    from lbstudio.dialogs import MakeDialog
    real_exec = MakeDialog.exec
    seen = {}

    def make_exec(self):
        seen.update({k: b.text() for k, b in self.buttons.items()})
        self.buttons["linux"].setChecked(True)
        seen["path"] = self.path.text()
        return 1
    MakeDialog.exec = make_exec
    try:
        w.make_exe()
    finally:
        MakeDialog.exec = real_exec
    assert seen["linux"] == "Linux x86_64 (the web server program of the WebClasses and their .asp files)", seen
    wait(w, 240)
    prog = seen["path"]
    assert os.path.isfile(prog) and os.access(prog, os.X_OK), os.listdir(d)
    got = open(os.path.join(os.path.dirname(prog), "WebClass1.ASP"), "rb").read()
    assert got == open(os.path.join(src, "vb6", "WebClass1.ASP"), "rb").read(), got
    # ---- Project > Add WebClass: WebClass2, its own interfaces
    m2 = w.add_module("WebClass")
    assert m2.name == "WebClass2" and m2.designer_kind == "WebClass"
    assert W.WcModel(m2.sf).diid != W.DIID_WEBCLASS
    # ---- delete: the item and the connections to it
    dz.select("Info")
    WD.ask = lambda *a: True
    assert dz.delete()
    assert dz.model.item("Info") is None and '<A href="custom.htm">' in open(os.path.join(d, "Page1.htm"), encoding="cp1252").read()
    wc57b_designer(dz, w, d, src)
    done(w)


def wc57b_designer(dz, w, d, src):
    """Phase 57b: the designer against VB6 (VB-TESTS/DEV-57/tpl57b): the copies of templates as VB6 writes them
    through MSHTML (add1, conn2), the tags and their TagType of every kind (conn1, conn2), the anonymous names
    (tE), the events of IMG / APPLET / OBJECT (Img1Src ...), METHOD=POST and VB6's message, Cut / Copy / Paste of a
    Custom WebItem, Start IIS / Stop IIS"""
    from lbstudio import mshtmlfmt, wcmodel as W, webclassdesign as WD
    tpl = os.path.join(src, "tpl")
    told = []
    WD.tell = lambda parent, text, title=WD.TITLE: told.append((title, text))
    for n in ("tA", "tB", "tC", "tD", "tE"):
        it = dz.add_template(os.path.join(tpl, "src", n + ".htm"))
        assert it.name.startswith("Template"), it.name
        got = open(os.path.join(d, n + ".htm"), "rb").read()
        assert got == open(os.path.join(tpl, "vb6", n + ".htm"), "rb").read(), (n, got)
        again = mshtmlfmt.format_template(got.decode("cp1252"))
        assert again.encode("cp1252") == got, n                    # (VB6 writing it again: the same)
    assert [t for t, _ in told] == ["WebClass Designer"] * 3, told   # (tB's form, tE's two)
    assert "The following FORM tag (Second) in the HTML template" in told[2][1] and \
        "does not specify METHOD=POST. WebClasses require the POST method.\nThe tag will be changed to use METHOD=POST." in told[2][1]
    # the tags of tA (VB6 conn1): every kind, in the order of the file, the head's SCRIPT / LINK not listed
    ta = next(i for i in dz.model.templates() if i.template == "tA.htm")
    tags = [(t.name, t.attribute, t.tagtype) for t in dz.template_tags(ta)]
    assert tags == [("Body1", "BACKGROUND", 14), ("Hyperlink1", "HREF", 0), ("Form1", "ACTION", 1), ("Input1", "SRC", 20),
                    ("Img1", "SRC", 2), ("Img1", "DYNSRC", 2), ("Img1", "LOWSRC", 2), ("Img1", "USEMAP", 2),
                    ("Area1", "HREF", 3), ("Table1", "BACKGROUND", 16), ("Td1", "BACKGROUND", 18),
                    ("Th1", "BACKGROUND", 17), ("IFrame1", "SRC", 6), ("Embed1", "SRC", 9), ("Applet1", "CODE", 12),
                    ("Object1", "CODE", 11)], tags
    te = next(i for i in dz.model.templates() if i.template == "tE.htm")
    names = [(t.name, t.anon, t.number) for t in dz.template_tags(te) if t.attribute in ("HREF", "ACTION")]
    assert names == [("Hyperlink1", True, 1), ("Link2", False, 0), ("Hyperlink2", True, 2), ("Form1", True, 1),
                     ("Second", False, 0)], names
    dz.select(ta.name)
    dz.select_tag("Img1", "LOWSRC")
    e = dz.connect_event()
    assert e.name == "Img1LowSrc" and e.tagtype == 1 and e.bound[0].suffix == "LowSrc" and e.bound[0].tagtype == 2, e.name
    dz.select(ta.name)
    dz.select_tag("Applet1", "CODE")
    assert dz.connect_event().name == "Applet1Code"
    dsr = W.WcModel(dz.module.sf).text()
    assert 'Suffix          =   "LowSrc"' in dsr and 'Suffix          =   "Code"' in dsr
    # tF: BGSOUND, SCRIPT of the body, ISINDEX (a form), the connections written as VB6 writes them (conn2)
    tf = dz.add_template(os.path.join(tpl, "src", "tF.htm"))
    kinds = [(t.name, t.attribute, t.tagtype) for t in dz.template_tags(tf)]
    assert ("BgSound1", "SRC", 4) in kinds and ("Script1", "SRC", 7) in kinds and ("Form1", "ACTION", 1) in kinds, kinds
    dz.select(tf.name)
    assert dz.rename(tf, "Template6") is None or tf.name == "Template6"
    for nm, at in (("BgSound1", "SRC"), ("Script1", "SRC"), ("Img1", "LOWSRC"), ("Img1", "USEMAP")):
        dz.select(tf.name)
        dz.select_tag(nm, at)
        dz.connect_event()
    got = open(os.path.join(d, "tF.htm"), "rb").read()
    assert got == open(os.path.join(tpl, "vb6", "tF_connected.htm"), "rb").read(), got
    # Cut / Copy / Paste: a Custom WebItem only (VB6 tpl57b)
    c1 = dz.add_custom("Cust1")
    dz.select("Cust1")
    dz.add_event("Ev1")
    dz.select("Cust1")
    assert dz.acts["cut"].isEnabled() and dz.acts["copy"].isEnabled()
    dz.copy()
    assert dz.acts["paste"].isEnabled()
    dz.select(ta.name)
    assert not dz.acts["cut"].isEnabled() and not dz.acts["copy"].isEnabled() and not dz.acts["paste"].isEnabled()
    dz.select("Custom WebItems")
    p = dz.paste("Cust2")
    assert p.name == "Cust2" and [e.name for e in p.events] == ["Ev1"] and p.dispid != c1.dispid and p.diid != c1.diid
    dz.select("Cust2")
    assert dz.cut() is not None and dz.model.item("Cust2") is None
    dz.select("Custom WebItems")
    assert dz.paste().name == "WebItem1"
    # Start IIS / Stop IIS on the WebClass: the web server of LinBASIC (VB6: IIS)
    dz.select("WebClass1")
    m = dz._tree_menu(dz.tree.visualItemRect(dz.tree.topLevelItem(0)).center())
    acts = {a.text().split("\t")[0].replace("&", ""): a for a in m.actions() if not a.isSeparator()}
    assert acts["Start IIS"].isEnabled() and not acts["Stop IIS"].isEnabled(), list(acts)
    m.close()


def t_ucont26(d):
    """the controls inside a user control whose ControlContainer is True (item 26, a user's ModernFrame / ModernCard
    on Discord): the designer shows them in it (they were not built: only a Frame, a PictureBox, an SSTab and a CoolBar
    held controls), a new control drawn on it goes into it, Save keeps them in its Begin ... End; a user control
    without ControlContainer holds none"""
    crlf = lambda t: t.replace("\n", "\r\n")
    with open(os.path.join(d, "Cont.vbp"), "w", newline="") as f:
        f.write(crlf('Type=Exe\nForm=Form1.frm\nUserControl=Box.ctl\nUserControl=Plain.ctl\nStartup="Form1"\nName="Cont"\n'))
    for n, cc in (("Box", True), ("Plain", False)):
        with open(os.path.join(d, n + ".ctl"), "w", newline="") as f:
            f.write(crlf(f"VERSION 5.00\nBegin VB.UserControl {n} \n   ClientHeight    =   2400\n   ClientLeft      =   0\n"
                         "   ClientTop       =   0\n   ClientWidth     =   3600\n" +
                         ("   ControlContainer=   -1  'True\n" if cc else "") +
                         f"   ScaleHeight     =   2400\n   ScaleWidth      =   3600\nEnd\nAttribute VB_Name = \"{n}\"\n"
                         "Attribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = True\n"
                         "Attribute VB_PredeclaredId = False\nAttribute VB_Exposed = False\nOption Explicit\n"))
    with open(os.path.join(d, "Form1.frm"), "w", newline="") as f:
        f.write(crlf("VERSION 5.00\nBegin VB.Form Form1 \n   Caption         =   \"Form1\"\n   ClientHeight    =   4500\n"
                     "   ClientLeft      =   60\n   ClientTop       =   450\n   ClientWidth     =   6000\n"
                     "   ScaleHeight     =   4500\n   ScaleWidth      =   6000\n"
                     "   Begin Cont.Box Box1 \n      Height          =   3000\n      Left            =   300\n"
                     "      TabIndex        =   0\n      Top             =   300\n      Width           =   4500\n"
                     "      _ExtentX        =   7938\n      _ExtentY        =   5292\n"
                     "      Begin VB.CommandButton Command1 \n         Caption         =   \"Inside\"\n"
                     "         Height          =   495\n         Left            =   240\n         TabIndex        =   2\n"
                     "         Top             =   240\n         Width           =   1215\n      End\n"
                     "      Begin Cont.Box Box2 \n         Height          =   1200\n         Left            =   1800\n"
                     "         TabIndex        =   1\n         Top             =   1200\n         Width           =   2000\n"
                     "         _ExtentX        =   3528\n         _ExtentY        =   2117\n"
                     "         Begin VB.Label Label1 \n            Caption         =   \"Deep\"\n"
                     "            Height          =   255\n            Left            =   120\n            TabIndex        =   3\n"
                     "            Top             =   120\n            Width           =   975\n         End\n      End\n   End\n"
                     "   Begin Cont.Plain Plain1 \n      Height          =   900\n      Left            =   300\n"
                     "      TabIndex        =   4\n      Top             =   3420\n      Width           =   1500\n"
                     "      _ExtentX        =   2646\n      _ExtentY        =   1588\n   End\nEnd\n"
                     "Attribute VB_Name = \"Form1\"\nAttribute VB_GlobalNameSpace = False\nAttribute VB_Creatable = False\n"
                     "Attribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\nOption Explicit\n"))
    from PyQt6.QtCore import QSize
    w = MainWindow()
    w.show()
    assert w.open_project(os.path.join(d, "Cont.vbp"))
    f = w.open_designer(w.project.module("Form1"))
    by = {c.name: it for c, it in f.items.items()}
    box1 = by["Box1"].ctl
    assert {"Box1", "Command1", "Box2", "Label1", "Plain1"} <= set(by), sorted(by)
    assert by["Command1"].parent() is by["Box1"] and by["Box2"].parent() is by["Box1"], "not inside Box1"
    assert by["Label1"].parent() is by["Box2"], "not inside Box2"
    assert by["Command1"].geometry().topLeft() == QPoint(16, 16), by["Command1"].geometry()
    surf = f.surface
    inside = by["Box2"].mapTo(surf, QPoint(5, 5))
    assert surf.container_at(inside) is by["Box2"]
    assert surf.container_at(by["Plain1"].mapTo(surf, QPoint(5, 5))) is None      # no ControlContainer: holds none
    new = f.place_new("TextBox", QRect(by["Box1"].mapTo(surf, QPoint(20, 120)), QSize(60, 20)), by["Box1"])
    assert new is not None
    assert any(c.type_name == "TextBox" for c in box1.children), [c.name for c in box1.children]
    w.save_project()
    text = open(os.path.join(d, "Form1.frm"), encoding="cp1252").read()
    i, j = text.index("Begin Cont.Box Box1"), text.index("Begin Cont.Plain Plain1")
    seg = text[i:j]
    assert "Begin VB.CommandButton Command1" in seg and "Begin VB.Label Label1" in seg and "Begin VB.TextBox" in seg, seg
    w.close()


def t_theme27(d):
    """Project Properties > Make > Theme (task #68, item 27): Light (the colors of Windows, as VB6) by default and with
    no line in the .vbp; Dark / System as [LinBASIC] Theme= at the end of the .vbp; Light again takes it away"""
    w = MainWindow()
    w.show()
    crit = QMessageBox.critical
    QMessageBox.critical = lambda *a, **k: None
    try:
        pc = _pp1_project(d + "-theme", "make")
        dlg = _pp1_dialog(w, pc, "make")
        assert dlg.theme_light.isChecked() and not dlg.theme_dark.isChecked() and not dlg.theme_system.isChecked()
        dlg._ok()
        assert pc.vbp.dumps().replace("\r\n", "\n") == PP1["make"] and pc.vbp.theme == 0
        dlg = _pp1_dialog(w, pc, "make")
        dlg.theme_dark.setChecked(True)
        dlg._ok()
        assert pc.vbp.dumps().replace("\r\n", "\n").endswith("[LinBASIC]\nTheme=Dark\n") and pc.vbp.theme == 1
        dlg = _pp1_dialog(w, pc, "make")
        assert dlg.theme_dark.isChecked()
        dlg.theme_system.setChecked(True)
        dlg._ok()
        assert pc.vbp.dumps().replace("\r\n", "\n").endswith("[LinBASIC]\nTheme=System\n") and pc.vbp.theme == 2
        dlg = _pp1_dialog(w, pc, "make")
        assert dlg.theme_system.isChecked()
        dlg.theme_light.setChecked(True)
        dlg._ok()
        assert pc.vbp.dumps().replace("\r\n", "\n") == PP1["make"] and pc.vbp.theme == 0
    finally:
        QMessageBox.critical = crit
        w.close()


def t_dhtml61(d):
    """Phase 61: _t_dhtml61 with the address space Chromium (Qt WebEngine, the designer and the program F5 runs)
    reserves - more than the ulimit -v of the suites (a soft limit; not set back: the process has that space now)"""
    import resource
    lim = resource.getrlimit(resource.RLIMIT_AS)
    resource.setrlimit(resource.RLIMIT_AS, (lim[1], lim[1]))
    _t_dhtml61(d)


def _t_dhtml61(d):
    """DHTML Applications (Phase 61): the New Project template DHTML Application (its page as VB6 writes it, VB-TESTS/
    DEV-61 a1), Project > Add DHTML Page (an ActiveX DLL only), the DHTML Page designer (Qt WebEngine: the tree of the
    page, the tools of the HTML tab with their IDs, the Properties window of the page and of an element, Absolute
    Position, Save Mode with a SourceFile), the .dsx written as VB6's designer writes it, a page VB6 saved (a2s) opened
    and kept byte for byte, the code window's objects and events (a Function for an event that returns a value),
    F5 (the program that shows the pages, a click on the page) and Make on Linux (the program and the .htm); the same
    designer without Qt WebEngine (the HTML text: the IDE of Windows)"""
    import re
    from lbstudio import templdlg, dhtmlmodel as DM, dhtmldesign as DD
    from lbstudio.vbmodel import VBProject as Project
    from lbvc.designers import dsx_html
    src = os.path.join(HERE, "dhtml61")
    norm = lambda b: re.sub(rb"TypeLibCookie   =   \d+", b"TypeLibCookie   =   0", b)
    w = MainWindow()
    w.show()
    w.update_title()
    assert not w.a_add_dhtml.isEnabled()             # (a Standard EXE)
    texts = [t for t, _ in templdlg.entries(w, "Project")]
    assert "DHTML Application" in texts, texts
    tpl = os.path.join(templdlg.folder_of(w, "Projects"), "DHTML Application.vbp")
    q = Project.from_template(tpl)
    assert q.ptype == "OleDll" and [(x.kind, x.name, x.designer_kind) for x in q.modules] == \
        [("Designer", "DHTMLPage1", "DHTMLPage"), ("Module", "modDHTML", None)], [(x.kind, x.name) for x in q.modules]
    q = w.project_from_template(tpl)
    w.update_title()
    assert w.a_add_dhtml.isEnabled()
    assert w.rename_project(q, "Dh61") is None
    m = q.modules[0]
    saves(os.path.join(d, "DHTMLPage1.Dsr"), os.path.join(d, "modDHTML.bas"), os.path.join(d, "Dh61.vbp"))
    assert w.save_project_as()
    got = open(os.path.join(d, "DHTMLPage1.Dsr"), "rb").read()
    assert norm(got) == norm(open(os.path.join(src, "vb6", "a1", "DHTMLPage1.Dsr"), "rb").read()), got
    assert open(os.path.join(d, "DHTMLPage1.dsx"), "rb").read() == \
        open(os.path.join(src, "vb6", "a1", "DHTMLPage1.dsx"), "rb").read()
    v = open(os.path.join(d, "Dh61.vbp"), encoding="cp1252").read().splitlines()
    assert v[0] == "Type=OleDll" and any(x.startswith("Reference=*\\G{90290CCA-F27D-11D0-8031-00C04FB6C701}#1.0#0#")
                                          for x in v) and any(x.startswith(
                                              "Reference=*\\G{3050F1C5-98B5-11CF-BB82-00AA00BDCE0B}#4.0#0#") for x in v), v
    assert "Designer=DHTMLPage1.Dsr" in v and 'Description="DHTML Application Project"' in v, v
    # ---- the designer
    dz = w.open_designer(m)
    assert isinstance(dz, DD.DhtmlDesigner), dz
    assert w.design_windows[m].windowTitle().startswith("Dh61 - DHTMLPage1 (DHTMLPage)")
    assert dz.sync_html() and dz.ready
    web = isinstance(dz.engine, DD.WebEngine)
    print("engine:", type(dz.engine).__name__)
    # (Phase 61 part 3: the AppImage has PyQt6-WebEngine - the IDE run from it, LBSTUDIO_APPDIR, is WYSIWYG)
    assert web or not os.environ.get("LBSTUDIO_APPDIR"), "the AppImage has no Qt WebEngine module"
    assert dz.tree_lines() == ["Document", "  BODY ()"], dz.tree_lines()     # (Show Details: VB6's new page, xp)
    assert [b.toolTip() for b in dz.tool_buttons.values()] == [t for t, _, _ in DM.TOOLS]
    assert dz.insert_tool("Button") == "Button1"
    dz.sync_html()
    assert dz.insert_tool("TextField") == "TextField1"
    dz.sync_html()
    assert dz.insert_tool("Button") == "Button2"
    dz.sync_html()
    assert DM.ids(dz.root) == ["Button1", "TextField1", "Button2"], DM.ids(dz.root)
    assert m.dirty and m.dsx_data is not None
    page = dsx_html(m.dsx_data).decode("cp1252")
    assert page.startswith("<HTML>\r\n<HEAD></HEAD>\r\n<BODY>") and page.endswith("</BODY></HTML>\r\n"), page
    # (Phase 61b, VB-TESTS/DEV-61b: VB6's designer inserts its template - two spaces where no style - and MSHTML
    # keeps that text when it saves the page; a text field without its type="text")
    assert '<input type="button"  name="Button1" id="Button1" value="Button1">' in page and \
        '<input name="TextField1"  id="TextField1" value="TextField1" >' in page, page
    # the Properties window: the element, the page (VB6 DEV-61: (Name), AsyncLoad, BuildFile, id, Public, SourceFile)
    dz.select("Button1")
    app.processEvents()
    assert w.props.obj.itemText(0) == "Button1 DispHTMLInputElement", w.props.obj.itemText(0)
    names = [r.name for r in w.props.rows]      # (VB6 with IE 11, DEV-61b: (Id), then its DispHTMLInputElement's)
    assert names[0] == "(Id)" and names[1:] == sorted(names[1:], key=str.lower), names
    assert names == ["(Id)"] + [n for n, _, _ in DM.element_props(dz.selected_node(), "11")], names
    assert len(names) == 82 and {"accept", "ariaBusy", "className", "dataFld", "ie8_src", "maxLength", "name",
                                 "start", "title", "type", "value", "valueAsNumber", "xmsAcceleratorKey"} <= set(names) \
        and not {"style", "id", "innerHTML", "onclick", "selectionStart"} & set(names), names
    prov = DD.DhProps(dz)
    assert prov.value(next(r for r in prov.rows if r.name == "maxLength")) == "2147483647"
    assert prov.value(next(r for r in prov.rows if r.name == "disabled")) is False
    assert prov.value(next(r for r in prov.rows if r.name == "value")) == "Button1"
    w.props.commit(next(r for r in w.props.rows if r.name == "tabIndex"), "3")
    dz.sync_html()
    assert dz.selected_node().get("tabIndex") == "3", dz.selected_node().attrs
    w.props.commit(next(r for r in w.props.rows if r.name == "disabled"), True)
    dz.sync_html()
    assert dz.selected_node().get("disabled") is not None, dz.selected_node().attrs
    w.props.commit(next(r for r in w.props.rows if r.name == "disabled"), False)
    w.props.commit(next(r for r in w.props.rows if r.name == "tabIndex"), "")
    dz.sync_html()
    w.props.commit(next(r for r in w.props.rows if r.name == "value"), "Go")
    dz.sync_html()
    assert dz.selected_node().get("value") == "Go"
    assert w.props.commit(next(r for r in w.props.rows if r.name == "(Id)"), "TextField1") is not None or \
        dz.selected_node().id == "Button1"                   # (an ID in use: refused)
    dz.select(None)
    app.processEvents()
    assert w.props.obj.itemText(0) == "DHTMLPage1 DHTMLPage", w.props.obj.itemText(0)
    assert [r.name for r in w.props.rows] == ["(Name)", "AsyncLoad", "BuildFile", "id", "Public", "SourceFile"]
    w.props.commit(next(r for r in w.props.rows if r.name == "AsyncLoad"), True)
    assert "AsyncLoad       =   -1  'True" in DM.PageModel(m.sf).text()
    w.props.commit(next(r for r in w.props.rows if r.name == "AsyncLoad"), False)
    # Absolute Position: the button positioned where it is; again: in the flow
    dz.select("Button2")
    assert dz.absolute()
    dz.sync_html()
    st = dz.selected_node().get("style") or ""
    assert DM.style_get(st, "position") == "absolute" and DM.style_get(st, "left") == "10px", st
    dz.order("front")
    dz.sync_html()
    assert DM.style_get(dz.selected_node().get("style"), "z-index") == "1", dz.selected_node().get("style")
    dz.absolute()
    dz.sync_html()
    assert not dz.selected_node().get("style"), dz.selected_node().get("style")
    # Absolute Position Mode: a tool placed at a place of the page
    dz.acts["absmode"].setChecked(True)
    dz.toggle_absmode()
    assert dz.insert_tool("Checkbox", None, None, 40, 60) == "Checkbox1"
    dz.sync_html()
    assert "style=\"Position: absolute; left: 40px; top: 60px;\"" in dsx_html(m.dsx_data).decode() or \
        "POSITION" in dsx_html(m.dsx_data).decode().upper(), dsx_html(m.dsx_data)
    dz.acts["absmode"].setChecked(False)
    dz.toggle_absmode()
    # (the page's tree: VB6's labels - "ID TAG (text)", MSHtmPgd.dll, VB-TESTS/DEV-61b)
    # (BODY's innerText is empty: its innerHTML, 40 characters - 48 - "BODY" - 4)
    assert dz.tree_lines()[:3] == ["Document", "  BODY (<INPUT type=button name=Button1 id=Butto)",
                                   "    Button1 INPUT ()"], dz.tree_lines()
    dz.select([])                                   # (the tree's Document: VB6's "HTMLDocument")
    app.processEvents()
    assert w.props.obj.itemText(0) == "HTMLDocument", w.props.obj.itemText(0)
    names = [r.name for r in w.props.rows]
    assert "alinkColor" in names and "onclick" in names and "vlinkColor" in names and "domain" not in names, names
    # ---- the code window: BaseWindow, DHTMLPage, Document, the elements; a Function for onclick
    cw = w.open_code(m)
    cw.fill_objects()
    objs = [cw.obj_box.itemText(i) for i in range(cw.obj_box.count())]
    assert objs[1:] == ["BaseWindow", "DHTMLPage", "Document", "Button1", "TextField1", "Button2", "Checkbox1"], objs
    cw._fill_procs("DHTMLPage")
    assert [cw.proc_box.itemText(i) for i in range(cw.proc_box.count())] == ["Initialize", "Load", "Terminate", "Unload"]
    cw._fill_procs("Button1")
    procs = [cw.proc_box.itemText(i) for i in range(cw.proc_box.count())]
    assert "onclick" in procs and "onmouseover" in procs and "onchange" in procs, procs
    i = cw.obj_box.findText("Button1")
    cw.obj_box.setCurrentIndex(i)
    cw._object_chosen(i)
    assert "Private Function Button1_onclick() As Boolean\n\nEnd Function" in cw.text().replace("\r\n", "\n"), cw.text()
    code(w, m, open(os.path.join(src, "code1.txt"), encoding="cp1252").read())
    assert w.save_project()
    page = dsx_html(open(os.path.join(d, "DHTMLPage1.dsx"), "rb").read()).decode("cp1252")
    assert "value=Go" in page and "Checkbox1" in page, page
    # the compiler reads the page as it reads VB6's
    from lbvc.designers import dhtml_info, html_ids
    from lbvc.project.source import load_source
    info = dhtml_info(load_source(os.path.join(d, "DHTMLPage1.Dsr")), os.path.join(d, "DHTMLPage1.Dsr"))
    assert html_ids(info["html"])[:3] == ["Button1", "TextField1", "Button2"], info
    # ---- F5: the program that shows the page; a click on Button1 (the program's robot), then it ends
    os.environ["LINBASIC_DHTML_TEST"] = "Button1"
    try:
        w.run_start()
        t0 = time.time()
        while time.time() - t0 < 240 and (w.runner.state != "design" or time.time() - t0 < 1):
            app.processEvents()
            time.sleep(0.05)
    finally:
        os.environ.pop("LINBASIC_DHTML_TEST", None)
    assert w.runner.state == "design"
    assert os.path.isfile(os.path.join(d, "ev.txt")), getattr(w.output, "toPlainText", lambda: "")()
    ev = open(os.path.join(d, "ev.txt"), encoding="cp1252").read().splitlines()
    assert ev == ["Initialize", "Load ", "click clicked", "Unload", "Terminate"], ev
    # ---- Make on Linux: the program and the page's .htm (VB6's name: <Project>_<Page>.htm)
    from lbstudio.dialogs import MakeDialog
    real_exec = MakeDialog.exec
    seen = {}

    def make_exec(self):
        seen.update({k: b.text() for k, b in self.buttons.items()})
        self.buttons["linux"].setChecked(True)
        seen["path"] = self.path.text()
        return 1
    MakeDialog.exec = make_exec
    try:
        w.make_exe()
    finally:
        MakeDialog.exec = real_exec
    assert seen["linux"] == "Linux x86_64 (the program that shows the pages and their .htm files)", seen
    wait(w, 240)
    prog = seen["path"]
    assert os.path.isfile(prog) and os.access(prog, os.X_OK), os.listdir(d)
    htm = open(os.path.join(os.path.dirname(prog), "Dh61_DHTMLPage1.htm"), "rb").read()
    assert b'<!--METADATA TYPE="MsHtmlPageDesigner" startspan--><object id="DHTMLPage1" classid="clsid:' in htm, htm
    keep = os.path.join(d, "saved")                 # (the project as the IDE wrote it: what VB6 opens, Phase 61 notes)
    os.makedirs(keep)
    for n in ("Dh61.vbp", "DHTMLPage1.Dsr", "DHTMLPage1.dsx", "modDHTML.bas"):
        shutil.copyfile(os.path.join(d, n), os.path.join(keep, n))
    # ---- Save Mode (VB6 on XP, DEV-61b s1..s4): New... - the page kept, BuildFile the same file; the save writes the
    # file, deletes the .dsx and names no HTMLDocument; another program changes the file: "Reload changed HTML
    # file?"; back into the project: SourceFile and BuildFile emptied, the .dsx again
    before = dz.html()
    assert dz.page_properties("Page1.htm", new=True) == "Page1.htm"
    assert not os.path.exists(os.path.join(d, "Page1.htm"))
    assert w.save_project()
    dsr = open(os.path.join(d, "DHTMLPage1.Dsr"), encoding="cp1252").read()
    assert 'SourceFile      =   "Page1.htm"' in dsr and 'BuildFile       =   "Page1.htm"' in dsr and \
        "HTMLDocument" not in dsr, dsr
    assert not os.path.exists(os.path.join(d, "DHTMLPage1.dsx")), os.listdir(d)
    assert open(os.path.join(d, "Page1.htm"), "rb").read() == before.encode("cp1252")
    asked = []
    real_ask = DD.ask
    DD.ask = lambda parent, text, title=DD.TITLE: asked.append((title, text)) or True
    try:
        with open(os.path.join(d, "Page1.htm"), "wb") as f:
            f.write(b"<HTML><BODY><P id=Ext1>outside</P></BODY></HTML>")
        t0 = time.time()
        while time.time() - t0 < 20 and "Ext1" not in DM.ids(dz.root):
            app.processEvents()
            time.sleep(0.05)
    finally:
        DD.ask = real_ask
    assert asked == [("File Changed", "Reload changed HTML file?")], asked
    dz.sync_html()
    assert DM.ids(dz.root) == ["Ext1"], DM.ids(dz.root)
    dz.page_properties("")
    assert w.save_project()
    dsr = open(os.path.join(d, "DHTMLPage1.Dsr"), encoding="cp1252").read()
    assert 'SourceFile      =   ""' in dsr and 'BuildFile       =   ""' in dsr and 'HTMLDocument    =   "DHTMLPage1.dsx"' in dsr
    assert b"Ext1" in open(os.path.join(d, "DHTMLPage1.dsx"), "rb").read()
    assert os.path.isfile(os.path.join(d, "Page1.htm"))
    # ---- Project > Add DHTML Page: DHTMLPage2, the references once
    m2 = w.add_module("DHTMLPage")
    assert m2.name == "DHTMLPage2" and m2.designer_kind == "DHTMLPage"
    refs = [v for k, v in q.vbp.entries if v is not None and k.strip() == "Reference"]
    assert len([r for r in refs if "90290CCA" in r]) == 1, refs
    for x in list(w.design_windows.values()):
        x.widget().module.dirty = False
    done(w)
    # ---- VB6's page (a2s: "Hello", "World & <more>" typed in VB6's designer) opened, kept, then changed
    d2 = os.path.join(d, "a2s")
    os.makedirs(d2)
    for n in ("DHTMLPage1.Dsr", "DHTMLPage1.dsx"):
        shutil.copyfile(os.path.join(src, "vb6", "a2s", n), os.path.join(d2, n))
    with open(os.path.join(d2, "A2s.vbp"), "w", newline="\r\n", encoding="cp1252") as f:
        f.write('Type=OleDll\nReference=' + DM.REFERENCES[0] + '\nReference=' + DM.REFERENCES[1] +
                '\nDesigner=DHTMLPage1.Dsr\nName="A2s"\n')
    w = MainWindow()
    w.show()
    assert w.open_project(os.path.join(d2, "A2s.vbp"))
    m = w.project.modules[0]
    dz = w.open_designer(m)
    assert dz.sync_html()
    assert dz.tree_lines() == ["Document", "  BODY (HelloWorld & <more>)", "    P (Hello)", "    P (World & <more>)"], \
        dz.tree_lines()
    assert dz.html().encode("cp1252") == dsx_html(open(os.path.join(src, "vb6", "a2s", "DHTMLPage1.dsx"), "rb").read()), repr(dz.html())
    assert not m.dirty
    m.dirty = True
    assert w.save_project()
    for n in ("DHTMLPage1.Dsr", "DHTMLPage1.dsx"):                  # (VB6's files, byte for byte)
        assert open(os.path.join(d2, n), "rb").read() == open(os.path.join(src, "vb6", "a2s", n), "rb").read(), n
    dz.acts["detail"].setChecked(True)
    dz.toggle_detail()
    assert dz.tree_lines() == ["Document", "  BODY (HelloWorld & <more>)", "    P (Hello)", "    P (World & <more>)"], \
        dz.tree_lines()                                       # (VB6: "BODY (HelloWorld & <mo...", Win7-32 a2s)
    dz.select(None)
    dz.engine.select([1, 1])                         # (the second P: a button after it)
    dz.engine.run("var r=document.createRange();r.setStartAfter(document.body.children[1]);r.collapse(true);"
                  "getSelection().removeAllRanges();getSelection().addRange(r);") if web else None
    dz.insert_tool("Button")
    dz.sync_html()
    assert w.save_project()
    page = dsx_html(open(os.path.join(d2, "DHTMLPage1.dsx"), "rb").read())
    assert page == (b'<HTML>\r\n<HEAD><TITLE></TITLE></HEAD>\r\n<BODY>\r\n<P>Hello</P>\r\n<P>World &amp; &lt;more&gt;</P>'
                    b'<input type="button"  name="Button1" id="Button1" value="Button1"></BODY></HTML>\r\n'), page
    # Tools > Options > DHTML Page Designer: Internet Explorer 7 (Windows XP): its lists, its end tags
    DM.set_ie("7")
    try:
        inp = next(x for x in DM.parse(b"<INPUT type=button>").walk() if x.kind == "el" and x.tag == "INPUT")
        names = [n for n, _, _ in DM.element_props(inp, "7")]
        assert names[:3] == ["accept", "accessKey", "align"] and "Start" in names and len(names) == 41, names
        out = DM.serialize(DM.parse(b'<HTML><BODY><P><a href="x">y</BODY></HTML>'))
        assert '<P><a href="x">y</a></P>' in out and "MSHTML 6.00" in out, out    # (IE 11: </A></P>)
        assert '<P><a href="x">y</A></P>' in DM.serialize(DM.parse(b'<HTML><BODY><P><a href="x">y</BODY></HTML>'), "11")
    finally:
        DM.set_ie("11")
    done(w)
    # ---- without Qt WebEngine (the IDE of Windows): the page as HTML text, the same tools and tree
    os.environ["LBSTUDIO_DHTML_ENGINE"] = "source"
    try:
        w = MainWindow()
        w.show()
        assert w.open_project(os.path.join(d2, "A2s.vbp"))
        m = w.project.modules[0]
        dz = w.open_designer(m)
        assert isinstance(dz.engine, DD.SourceEngine)
        assert dz.sync_html()
        assert DM.ids(dz.root) == ["Button1"]
        c = dz.engine.view.textCursor()
        c.movePosition(c.MoveOperation.End)
        dz.engine.view.setTextCursor(c)
        assert dz.insert_tool("TextArea") == "TextArea1"
        dz.sync_html()
        assert DM.ids(dz.root) == ["Button1", "TextArea1"], DM.ids(dz.root)
        dz.select("TextArea1")                  # (a TEXTAREA's value is its text, as VB6's Properties window shows it)
        app.processEvents()
        assert DD.DhProps(dz).value(next(r for r in w.props.rows if r.name == "value")) == "TextArea"
        dz.select("Button1")
        w.props.commit(next(r for r in w.props.rows if r.name == "value"), "OK")
        dz.sync_html()
        assert w.save_project()
        page = dsx_html(open(os.path.join(d2, "DHTMLPage1.dsx"), "rb").read()).decode("cp1252")
        # (MSHTML 11 writes a TEXTAREA anew: id, rows, cols, name - VB-TESTS/DEV-61b t5w)
        assert "value=OK" in page and "<TEXTAREA id=TextArea1 rows=4 cols=25 name=TextArea1>TextArea</TEXTAREA>" in page, page
        done(w)
    finally:
        os.environ.pop("LBSTUDIO_DHTML_ENGINE", None)


def t_dhtml61w(d):
    """Phase 61, the IDE of Windows (the packages: PyQt5 with PyQtWebEngine 5.15 since Phase 61 part 3 - the designer
    edits the page where it is shown, Qt WebEngine's; a package without it: as HTML text): the DHTML Application
    template, the designer's tools, the Properties window, Save (the .dsx as VB6's designer writes it), the code
    window; F5: the DLL made by tcc in a temporary folder, registered, and the page shown by the program of
    LBSTUDIO_DHTML_BROWSER (here Internet Explorer through dhtml61/f5ie.vbs, which clicks Button1)"""
    if os.name != "nt":
        print("(Windows only: t_dhtml61 on Linux)")
        return
    from lbstudio import templdlg, dhtmlmodel as DM, dhtmldesign as DD
    from lbvc.designers import dsx_html
    src = os.path.join(HERE, "dhtml61")
    w = MainWindow()
    w.show()
    tpl = os.path.join(templdlg.folder_of(w, "Projects"), "DHTML Application.vbp")
    q = w.project_from_template(tpl)
    w.update_title()
    assert w.a_add_dhtml.isEnabled()
    assert w.rename_project(q, "Dh61w") is None
    m = q.modules[0]
    saves(os.path.join(d, "DHTMLPage1.Dsr"), os.path.join(d, "modDHTML.bas"), os.path.join(d, "Dh61w.vbp"))
    assert w.save_project_as()
    assert open(os.path.join(d, "DHTMLPage1.dsx"), "rb").read() == \
        open(os.path.join(src, "vb6", "a1", "DHTMLPage1.dsx"), "rb").read()
    dz = w.open_designer(m)
    assert isinstance(dz, DD.DhtmlDesigner) and dz.sync_html()
    print("engine:", type(dz.engine).__name__)
    import PyQt6 as _qt                         # (PyQt5: Qt WebEngine where the package has PyQtWebEngine)
    has_web = os.path.isfile(os.path.join(os.path.dirname(_qt.__file__), "QtWebEngineWidgets.pyd"))
    assert isinstance(dz.engine, DD.WebEngine if has_web else DD.SourceEngine), (type(dz.engine), has_web)
    if isinstance(dz.engine, DD.SourceEngine):
        c = dz.engine.view.textCursor()
        c.movePosition(c.MoveOperation.End)
        dz.engine.view.setTextCursor(c)
    assert dz.insert_tool("Button") == "Button1"
    dz.sync_html()
    assert dz.insert_tool("TextField") == "TextField1"
    dz.sync_html()
    assert DM.ids(dz.root) == ["Button1", "TextField1"], DM.ids(dz.root)
    dz.select("Button1")
    app.processEvents()
    assert w.props.obj.itemText(0) == "Button1 DispHTMLInputElement", w.props.obj.itemText(0)
    w.props.commit(next(r for r in w.props.rows if r.name == "value"), "Go")
    dz.sync_html()
    cw = w.open_code(m)
    cw.fill_objects()
    objs = [cw.obj_box.itemText(i) for i in range(cw.obj_box.count())]
    assert objs[1:] == ["BaseWindow", "DHTMLPage", "Document", "Button1", "TextField1"], objs
    code(w, m, open(os.path.join(src, "code1.txt"), encoding="cp1252").read())
    assert w.save_project()
    page = dsx_html(open(os.path.join(d, "DHTMLPage1.dsx"), "rb").read()).decode("cp1252")
    assert "<INPUT type=button name=Button1 id=Button1 value=Go>" in page and \
        '<input name="TextField1"  id="TextField1" value="TextField1" >' in page, page
    # ---- F5: tcc makes the DLL, regsvr32, the page in IE (f5ie.vbs clicks Button1, then about:blank and quits)
    os.environ["LBSTUDIO_DHTML_BROWSER"] = f'cscript.exe //nologo "{os.path.join(src, "f5ie.vbs")}" Button1'
    folder, ev, htm = None, [], False
    try:
        w.run_start()
        t0 = time.time()
        while time.time() - t0 < 600:
            app.processEvents()
            time.sleep(0.05)
            ss = getattr(w.runner, "session", None)
            if ss and ss.get("path"):
                folder = os.path.dirname(ss["path"])
                htm = htm or os.path.isfile(os.path.join(folder, "Dh61w_DHTMLPage1.htm"))
                try:                            # (the temporary folder goes when the run ends)
                    ev = open(os.path.join(folder, "ev.txt"), encoding="cp1252").read().splitlines()
                except OSError:
                    pass
            if time.time() - t0 > 2 and w.runner.state == "design":
                break
    finally:
        os.environ.pop("LBSTUDIO_DHTML_BROWSER", None)
    out = getattr(w.output, "toPlainText", lambda: "")()
    print(out)
    assert w.runner.state == "design" and folder, out
    assert htm, folder
    assert ev == ["Initialize", "Load ", "click clicked", "Unload", "Terminate"], ev
    m.dirty = q.dirty = False
    done(w)


def t_dhtml61w64(d):
    """Phase 61b, the 64-bit IDE of Windows: F5 of a DHTML Application with the browser of the IDE itself (no
    LBSTUDIO_DHTML_BROWSER) - the 64-bit iexplore.exe of IE 11 with TabProcGrowth = 0 while it starts (its page in a
    64-bit process, which loads the 64-bit DLL made by tcc: Initialize and Load come), IE's setting given back"""
    import sys as _sys
    if os.name != "nt" or _sys.maxsize <= 2 ** 32:
        print("(the 64-bit IDE of Windows only)")
        return
    import winreg
    from lbstudio import templdlg, runner as RN
    src = os.path.join(HERE, "dhtml61")

    def tabproc():
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Microsoft\Internet Explorer\Main") as k:
                return winreg.QueryValueEx(k, "TabProcGrowth")[0]
        except OSError:
            return None
    before = tabproc()
    prog, args = RN.dhtml_browser()
    assert prog.lower().endswith("\\internet explorer\\iexplore.exe") and "x86" not in prog.lower() and \
        args == ["-noframemerging"], (prog, args)
    w = MainWindow()
    w.show()
    q = w.project_from_template(os.path.join(templdlg.folder_of(w, "Projects"), "DHTML Application.vbp"))
    w.update_title()
    assert w.rename_project(q, "Dh61x") is None
    m = q.modules[0]
    code(w, m, open(os.path.join(src, "code1.txt"), encoding="cp1252").read())
    saves(os.path.join(d, "DHTMLPage1.Dsr"), os.path.join(d, "modDHTML.bas"), os.path.join(d, "Dh61x.vbp"))
    assert w.save_project_as()
    folder, ev, during = None, [], "unseen"
    w.run_start()
    t0 = time.time()
    while time.time() - t0 < 600:
        app.processEvents()
        time.sleep(0.05)
        ss = getattr(w.runner, "session", None)
        if ss and ss.get("path"):
            folder = os.path.dirname(ss["path"])
            if ss.get("proc") is not None and during == "unseen":
                during = tabproc()
            try:
                ev = open(os.path.join(folder, "ev.txt"), encoding="cp1252").read().splitlines()
            except OSError:
                pass
            if ev[:2] == ["Initialize", "Load "]:
                break
        if time.time() - t0 > 5 and w.runner.state == "design":
            break
    out = getattr(w.output, "toPlainText", lambda: "")()
    print(out)
    w.runner.stop()
    t0 = time.time()
    while time.time() - t0 < 60 and w.runner.state != "design":
        app.processEvents()
        time.sleep(0.05)
    assert during == 0, during
    assert ev[:2] == ["Initialize", "Load "], (ev, out)
    assert tabproc() == before, (tabproc(), before)
    m.dirty = q.dirty = False
    done(w)


def t_udoc61w(d):
    """Phase 61b, the IDE of Windows: an ActiveX Document project (the New Project template ActiveX Document Dll) -
    F5 (tcc makes LinBASIC's document host, which opens the document of Project Properties > Debugging) and File >
    Make of the DLL for the IDE's Windows (tcc links runtime/<target>/dll/lbsrv-doc.o: 2.1.11's had an unresolved
    ___chkstk_ms), the .vbd files next to it, and the DLL registered and unregistered (regsvr32)"""
    if os.name != "nt":
        print("(Windows only: t_udoc56 on Linux)")
        return
    import subprocess
    import sys as _sys
    from lbstudio import templdlg
    from lbstudio.dialogs import MakeDialog
    w = MainWindow()
    w.show()
    tpl = os.path.join(templdlg.folder_of(w, "Projects"), "ActiveX Document Dll.vbp")
    q = w.project_from_template(tpl)
    w.update_title()
    assert w.rename_project(q, "Docs61w") is None
    m = next(x for x in q.modules if x.kind == "UserDocument")
    out = os.path.join(d, "out.txt")
    code(w, m, 'Private Sub UserDocument_Show()\n    Open App.Path & "\\out.txt" For Output As #1\n'
               '    Print #1, "doc1 "; TypeName(Parent)\n    Close #1\n    End\nEnd Sub\n')
    saves(*[os.path.join(d, os.path.basename(x.rel)) for x in q.modules] + [os.path.join(d, "Docs61w.vbp")])
    assert w.save_project_as()
    # ---- F5: the document host made by tcc opens UserDocument1 (no Start component: the first document)
    w.run_start()
    wait(w, 600)
    text = getattr(w.output, "toPlainText", lambda: "")()
    print(text)
    assert os.path.isfile(out), text
    assert open(out).read().strip() == "doc1 IWebBrowser2", open(out).read()
    os.remove(out)
    # ---- File > Make: the DLL for this Windows (tcc + lbsrv-doc.o) and the .vbd files
    arch = "win64" if _sys.maxsize > 2 ** 32 else "win32"
    real_exec = MakeDialog.exec
    seen = {}

    def make_exec(self):
        seen.update({k: b.text() for k, b in self.buttons.items()})
        self.buttons[arch].setChecked(True)
        seen["path"] = self.path.text()
        return 1
    MakeDialog.exec = make_exec
    try:
        w.make_exe()
    finally:
        MakeDialog.exec = real_exec
    wait(w, 600)
    text = getattr(w.output, "toPlainText", lambda: "")()
    print(seen)
    dll = os.path.splitext(seen["path"])[0] + ".dll"
    assert os.path.isfile(dll), (os.listdir(d), text)
    assert "chkstk" not in text, text
    vbd = os.path.join(os.path.dirname(dll), m.name + ".vbd")
    assert os.path.isfile(vbd), os.listdir(os.path.dirname(dll))
    r = subprocess.run(["regsvr32", "/s", dll], timeout=120)
    assert r.returncode == 0, r.returncode
    r = subprocess.run(["regsvr32", "/s", "/u", dll], timeout=120)
    assert r.returncode == 0, r.returncode
    for x in q.modules:
        x.dirty = False
    q.dirty = False
    done(w)


def t_vcm60(d):
    """the Visual Component Manager (Phase 60): the add-in "Visual Component Manager 6.0" loaded on startup (View >
    Visual Component Manager, the button of the Standard toolbar), its window (the Folders of VB6's repository, the
    contents, the details), the Publish Wizard of Publish > Source Files... with VB6's pages and the files in VB6's
    order, Find Items ("1 items(s) found"), Republish, Add to project of a project (Select Folder, "does not exist",
    "already loaded") and of a class template, the templates imported; VB6's VCM.MDB read-only (VB-TESTS/DEV-60 vcm1)"""
    import shutil
    from PyQt6.QtWidgets import QMenu
    from lbstudio import vcm as VC, vcmrepo as R
    from lbstudio.resedit import AddInManagerDialog, VCM, ADDINS, NOT_HERE
    src = os.path.join(HERE, "vmod60")
    sd = os.path.join(d, "shop")
    shutil.copytree(os.path.join(src, "shop"), sd)
    w = MainWindow()
    w._vcm_quiet = True
    w.show()
    # ---- the add-in: loaded on startup (VB6's), unloaded and loaded again in the Add-In Manager
    assert NOT_HERE not in dict(ADDINS)[VCM]
    assert w.vcm_loaded and w.a_vcm.isEnabled() and w.a_view_vcm.isVisible()
    assert w.a_view_vcm.text() == "Visual Component &Manager" and w.a_view_vcm in w.view_menu.actions()
    am = AddInManagerDialog(w)
    am.state[VCM] = [False, True, False]
    am._ok()
    w.apply_addins()
    assert not w.vcm_loaded and not w.a_vcm.isEnabled() and not w.a_view_vcm.isVisible()
    am = AddInManagerDialog(w)
    am.state[VCM] = [True, True, False]
    am._ok()
    w.apply_addins()
    assert w.a_vcm.isEnabled()
    w.open_project(os.path.join(sd, "Shop.vbp"))
    # ---- the Publish menu of the project (VB6 p60_o2u)
    top = w.tree.topLevelItem(0)
    m = w.pe_menu(QMenu(), top)
    pub = next(a.menu() for a in m.actions() if a.text() == "P&ublish")
    assert [a.text() for a in pub.actions()] == ["&Source Files...", "&Build Outputs..."]
    # ---- the window: the first time, VB6's question; the templates of the IDE into Visual Basic\Templates
    v = w.show_vcm()
    assert v.messages[0] == VC.IMPORT_Q, v.messages
    local = v.repos[0]
    assert local.items(local.find_folder("Visual Basic", "Templates", "Forms")), "no form templates"
    assert v.shown() == ["Local Database"] and v.contents_label.text() == "Contents of 'VCM'"
    assert v.select_folder()
    assert v.shown() == ["Active Documents", "ActiveX Controls", "COM Servers", "Documents/Misc. Files", "HTML",
                         "Standard Binaries", "Visual Basic", "Visual C++", "Visual InterDev", "Visual J++",
                         "Visual Models"], v.shown()
    v.select_folder("Visual Basic")
    assert v.shown() == ["ActiveX Designer Templates", "Projects", "Templates"] and v.status_right.text() == "3 Items"
    assert v.details_text() == "Component Name : ActiveX Designer Templates\nType : Folder", v.details_text()
    # ---- Publish > Source Files... (VB6 p60_pub4 .. p60_pub16)
    wz = w.vcm_publish()
    assert wz.key == "intro" and wz.windowTitle() == "Visual Component Manager Publish Wizard - Introduction"
    wz.step(1)
    assert wz.key == "folder" and wz.new_name.text() == "Shop"
    names = [wz.folder_list.item(i).text() for i in range(wz.folder_list.count())]
    assert names == ["ActiveX Designer Templates", "Projects", "Templates"], names
    assert wz.open_folder("Projects")
    wz.step(1)
    assert wz.key == "props" and wz.name.text() == "Shop" and wz.type_combo.currentText() == "VB Project"
    assert os.path.samefile(wz.primary.text(), os.path.join(sd, "Shop.vbp"))
    assert wz.cb_source.isChecked() and not (wz.cb_sample.isChecked() or wz.cb_doc.isChecked() or wz.cb_help.isChecked())
    wz.author.setText("user")
    wz.step(1)
    assert wz.key == "more"
    wz.description.setPlainText("A small shop: customers, orders and products.")
    kd = VC.KeywordsDialog(wz, v.repos, [])
    kd.available.setCurrentRow([kd.available.item(i).text() for i in range(kd.available.count())].index("Basic"))
    kd.add_one()
    kd.new_keyword("Shop")
    assert kd.chosen() == ["Basic", "Shop"] and "Shop" in local.keywords()
    wz.add_keywords(kd.chosen())
    wz.step(1)
    assert wz.key == "files"
    assert [os.path.basename(f) for f in wz.files] == ["Shop.vbp", "Form1.frm", "modMain.bas", "CCustomer.cls",
                                                       "COrder.cls", "COrders.cls", "IPrintable.cls", "CInvoice.cls"]
    wz.remove_file(0)
    assert v.messages[-1] == "Can't Remove the Primary File."
    wz.step(1)
    assert wz.key == "com" and wz.com_list.count() == 8
    wz.step(1)
    assert wz.key == "finish" and wz.windowTitle().endswith("Finished!")
    iid = wz.finish()
    assert iid is not None and v.shown() == ["Shop"]
    det = v.details_text().split("\n")
    assert det[:6] == ["Component Name : Shop", "Type : VB Project",
                       "Description : A small shop: customers, orders and products.", "Keywords : Basic, Shop",
                       "File Name : Shop.vbp, Form1.frm, modMain.bas, CCustomer.cls, COrder.cls, COrders.cls, "
                       "IPrintable.cls, CInvoice.cls", "Author : user"], det
    assert det[6].startswith("Date Published : ")
    # ---- Republish under the same name
    wz = w.vcm_publish()
    v.answers["'Shop' already exists"] = True
    wz.step(1)
    assert wz.repo is local and wz.fid == local.find_folder("Visual Basic", "Projects")
    assert wz.finish() == iid and "'Shop' already exists, Republish?" in v.messages
    assert local.item(iid).date_republished
    # ---- Find Items (VB6 p60_find3, p60_find4)
    f = v.find_dialog()
    f.text.setText("shop")
    allf = f.find_now()
    assert len(allf) == len(local.find()) and f.found.text() == f"{len(allf)} items(s) found"
    f.cb_keywords.setChecked(True)
    f.cb_description.setChecked(True)
    res = f.find_now()
    assert [it.name for r, it in res] == ["Shop"] and f.found.text() == "1 items(s) found", \
        [(it.name, it.keywords, it.description) for r, it in res]
    f.of_type.setCurrentText("VB Form Template")
    assert f.find_now() == []
    f.new_search()
    f.look_in.item(0).setSelected(False)
    f.find_now()
    assert v.messages[-1] == "You must select at least one 'Find In' item!"
    # ---- Add to project of the project (VB6 p60_add1 .. add3)
    v.select_folder("Visual Basic", "Projects")
    assert v.select_item("Shop")
    menu = [a.text() for a in v.item_menu(local, iid).actions() if a.text()]
    assert menu[:3] == ["Add to project...", "Save to disk...", "Open..."], menu
    dest = os.path.join(d, "added")
    got = v.add_to_project(local, iid, dest)
    assert f"The folder, '{dest}' does not exist. Would you like to create it?" in v.messages
    assert v.messages[-1] == "A project with the name 'Shop' is already loaded."
    for p in got:
        assert open(p, "rb").read() == open(os.path.join(sd, os.path.basename(p)), "rb").read(), p
    assert local.item(iid).usage_count == 2
    # ---- a class published alone (a VB Class Template), added to another project
    v.select_folder("Visual Basic", "Templates", "Classes")
    wz = v.publish_new_item(path=os.path.join(sd, "CInvoice.cls"))
    assert wz.type_combo.currentText() == "VB Class Template" and wz.name.text() == "CInvoice"
    cid = wz.finish()
    v.select_folder("Visual Basic", "Templates", "Classes")
    assert "CInvoice" in v.shown()
    w.add_project("Exe")
    p2 = os.path.join(d, "p2")
    os.makedirs(p2)
    saves(os.path.join(p2, "Form1.frm"), os.path.join(p2, "Project1.vbp"), os.path.join(p2, "Group1.vbg"))
    assert w.save_project_as()
    got = v.add_to_project(local, cid)
    assert [os.path.basename(p) for p in got] == ["CInvoice.cls"] and w.project.module("CInvoice") is not None
    assert os.path.dirname(got[0]) == p2
    # ---- VB6's repository (VCM.MDB of the oracle, read-only; not part of LinBASIC Studio: there when the oracle is)
    mdb = "/mnt/STORE/VMShared/VB-TESTS/DEV-60/snap/vcm1/VCM.MDB"
    if os.path.isfile(mdb):
        r = v.open_repository(mdb)
        assert r.read_only and r in v.repos
        assert v.select_folder("Visual Basic", "Projects", repo=r)
        assert v.shown() == ["CtlsAdd", "DataReport", "DHShowMe", "ListCmbo", "MSFlexGd", "Shop", "WcDemo"], v.shown()
        it = r.item_by_name(r.find_folder("Visual Basic", "Projects"), "Shop")
        assert it.type == "VB Project" and it.keywords == ["Basic", "Shop"] and it.author == "user"
        assert it.description == "A small shop: customers, orders and products." and len(it.files) == 12
        out = r.extract(it.id, os.path.join(d, "fromvb6"))
        for p in out:
            ref = os.path.join(src, "vb6", os.path.basename(p))
            if os.path.isfile(ref) and not p.endswith(".mdl"):
                assert open(p, "rb").read() == open(ref, "rb").read(), p
        try:
            r.publish(r.root(), "x", "Document/File", [os.path.join(sd, "Shop.vbp")])
            raise AssertionError("published into a read-only repository")
        except R.RepoError:
            pass
        v.close_repository(r)
    w.dock_vcm.hide()
    done(w)


def t_vmod60(d):
    """the Visual Modeler (Phase 60): the two add-ins (Visual Modeler Add-In, Visual Modeler Menus Add-In) and VB6's
    Add-Ins > Visual Modeler; the Reverse Engineering Wizard with VB6's pages, estimate and summary; the model as VB6's
    (stereotypes, attributes, roles of the members whose type is a class of the project, Implements); the Class Wizard;
    the Code Generation Wizard: the files VB6's Visual Modeler wrote (VB-TESTS/DEV-60 gc1) with the same lines but the
    quids, the .vbp, the project compiled; the model saved (.mdl) and read again, VB6's .mdl read; the diagram exported
    (PNG, SVG); Browse Class Diagram"""
    import re as _re
    import shutil
    import subprocess
    from lbstudio import vmodeler as VM, vmmodel as V
    from lbstudio.resedit import AddInManagerDialog, VMOD, VMMENUS, ADDINS, NOT_HERE
    src = os.path.join(HERE, "vmod60")
    sd = os.path.join(d, "shop")
    shutil.copytree(os.path.join(src, "shop"), sd)
    w = MainWindow()
    w._vmodeler_quiet = True
    w.show()
    desc = dict(ADDINS)
    assert NOT_HERE not in desc[VMOD] and NOT_HERE not in desc[VMMENUS]
    assert not w.m_vmodeler.menuAction().isVisible()
    w.open_project(os.path.join(sd, "Shop.vbp"))
    am = AddInManagerDialog(w)
    am.state[VMMENUS] = [True, False, False]
    am._ok()
    w.apply_addins()
    assert w.m_vmodeler.menuAction().isVisible()
    assert [a.text() for a in w.m_vmodeler.actions()] == ["&Reverse Engineering Wizard...", "&Browse Class Diagram",
                                                          "About Visual Modeler AddIn..."]
    assert w.vm_reverse_engineering() is None and w._addin_messages[-1] == VM.NO_CONNECTION
    am = AddInManagerDialog(w)
    am.state[VMOD] = [True, False, False]
    am._ok()
    w.apply_addins()
    # ---- the Reverse Engineering Wizard (VB6 p60_re_w2 .. w10)
    re = w.vm_reverse_engineering()
    assert re.key == "welcome" and re.windowTitle() == "Reverse Engineering Wizard - Welcome"
    re.step(1)
    assert re.key == "items" and re.cb_save.isChecked()
    assert re.chosen() == ["Form1", "modMain", "CCustomer", "COrder", "COrders", "IPrintable", "CInvoice"], re.chosen()
    re.step(1)
    assert re.key == "assign" and re.assign_table.item(2, 2).text() == "Not assigned"
    for n in ("CCustomer", "COrder", "COrders", "IPrintable", "CInvoice"):
        re.assign_to(n, "Business Services")
    re.assign_to("Form1", "User Services")
    assert re.assign_table.item(2, 2).text() == "Business Services"
    re.step(1)
    assert re.key == "finish"
    assert re.estimate.toPlainText().split("\n") == [
        "Form1,  1 members. Estimated to less than one minute.",
        "modMain,  2 members. Estimated to less than one minute.",
        "CCustomer,  6 members. Estimated to less than one minute.",
        "COrder,  4 members. Estimated to less than one minute.",
        "COrders,  5 members. Estimated to less than one minute.",
        "IPrintable,  1 members. Estimated to less than one minute.",
        "CInvoice,  3 members. Estimated to less than one minute.", "",
        "A total of 7 classes containing 22 members will be reverse engineered.",
        "The estimated time to do this is 4 minutes. The time may vary depending on your hardware configuration."]
    re.finish()
    assert re.result_summary == ["The following project items were reverse engineered:", "Form Form1",
                                 "Module modMain", "Class Module CCustomer", "Class Module COrder",
                                 "Class Module COrders", "Class Module IPrintable", "Class Module CInvoice"]
    assert any(ln.startswith("Warning: Project item 'modMain' is not assigned to any logical package")
               for ln in re.result_log), re.result_log
    win = re.window
    model = win.model
    c = model.cls("CCustomer")
    assert (c.stereotype, c.package) == ("Class Module", "Business Services")
    assert [a.label() for a in c.attributes] == ["Name : String", "mBalance : Currency"]
    assert [("+" + r.name, r.supplier) for r in c.roles] == [("+Orders", "COrders")]
    assert [o.label() for o in c.operations] == ["<<Get>> Balance()", "<<Let>> Balance()", "AddOrder()",
                                                 "Class_Initialize()"]
    assert model.cls("CInvoice").implements == ["IPrintable"] and model.cls("modMain").package == "Unassigned"
    assert [k[:2] for k in model.cls("Form1").controls] == [("Command1", "CommandButton")]   # (VB6: Contained Control)
    # (the three-tiered diagram has no Unassigned column: modMain is on the Package Overview of Unassigned, as VB6's)
    assert set(win.diagram.items) == {"Form1", "CCustomer", "COrder", "COrders", "IPrintable", "CInvoice"}
    assert [t for t, _l, _r in win.diagram.tier_columns()] == V.TIERS
    un = win.open_diagram(("package", "Unassigned"))
    assert set(un.items) == {"modMain"} and win.windowTitle().endswith("[Class Diagram: Unassigned / Package Overview]")
    win.open_diagram("tier")
    # ---- the Class Wizard (VB6 p60_cw1 .. cw20)
    cw = win.class_wizard()
    assert cw.key == "name" and not cw.b_next.isEnabled()
    cw.name.setText("CProduct")
    cw.step(1)
    assert cw.windowTitle() == "Class Wizard - Documentation of class CProduct"
    cw.doc.setPlainText("A product the shop sells.")
    cw.step(1)
    cw.tier_buttons["Business Services"].setChecked(True)
    cw.step(1)
    cw.inherit("IPrintable")
    cw.step(1)
    cw.add_method("Discount", "Percent As Integer", "Currency", "Returns the price less the discount.")
    cw.step(1)
    cw.add_property("Price", "Variant", "", "The price of one unit.")
    cw.step(1)
    assert cw.summary.toPlainText().startswith("Name of the created class: CProduct")
    cw.finish()
    assert model.cls("CProduct").implements == ["IPrintable"] and "CProduct" in win.diagram.items
    mdl = os.path.join(sd, "Shop1.mdl")
    assert win.save_as(mdl)
    # ---- the Code Generation Wizard (VB6 p60_cg2 .. cg8) and the files as VB6 wrote them (gc1)
    cg = win.generate_code()
    assert cg.key == "welcome"
    cg.step(1)
    cg.add_all()
    assert cg.names() == ["CCustomer", "COrder", "COrders", "IPrintable", "CInvoice", "CProduct", "modMain"]
    cg.step(1)
    assert cg.key == "preview" and cg.preview_list.item(0, 1).text() == "Shop"
    pw = cg.preview("CProduct")                 # (VB6's preview: Class / Property / Role / Method Options)
    assert pw.windowTitle() == "Code Generation Wizard - Class Options"
    pw.step(1)
    pw.step(1)
    pw.step(1)
    assert pw.key == "methods" and pw.select_method("Discount") is not None
    assert pw.m_preview.toPlainText() == "Public Function Discount(Percent As Integer) As Currency"
    pw.reject()
    cg.step(1)
    assert all(b.isChecked() for b in (cg.cb_save, cg.cb_debug, cg.cb_err, cg.cb_comments, cg.cb_collections))
    cg.step(1)
    assert cg.finish_text.toPlainText().split("\n")[:3] == ["Project Shop", "            (Class Module) CCustomer",
                                                             "            (Class Module) COrder"]
    summary, log = cg.finish()
    assert summary == ["The following components were generated:", "Module 'modErrorHandling' added.",
                       "Module 'modClassIDGenerator' added.", "Class Module 'CCustomer' (Shop) updated",
                       "Class Module 'COrder' (Shop) updated", "Class Module 'COrders' (Shop) updated",
                       "Class Module 'IPrintable' (Shop) updated", "Class Module 'CInvoice' (Shop) updated",
                       "Class Module 'CProduct' (Shop) added", "Module 'modMain' (Shop) updated"], summary
    assert "Adding modErrorHandling.bas from \\Templates." in log
    saves(*[os.path.join(sd, n) for n in ("modErrorHandling.bas", "modClassIDGenerator.bas", "CProduct.cls")])
    assert w.save_project()
    norm = lambda b: _re.sub(rb"[0-9A-F]{12}", b"Q", b)
    for n in ("CCustomer.cls", "CInvoice.cls", "COrder.cls", "COrders.cls", "CProduct.cls", "Form1.frm",
              "IPrintable.cls", "modMain.bas"):
        got = open(os.path.join(sd, n), "rb").read()
        want = open(os.path.join(src, "vb6", n), "rb").read()
        assert norm(got) == norm(want), (n, got, want)
    vbp = [ln for ln in open(os.path.join(sd, "Shop.vbp"), encoding="cp1252").read().splitlines()
           if ln.split("=")[0] in ("Form", "Module", "Class", "RelatedDoc")]
    want = [ln for ln in open(os.path.join(src, "vb6", "Shop.vbp"), encoding="cp1252").read().splitlines()
            if ln.split("=")[0] in ("Form", "Module", "Class", "RelatedDoc")]
    assert vbp == want, (vbp, want)
    rc = subprocess.run([sys.executable, "-m", "lbvc", "--check", os.path.join(sd, "Shop.vbp")],
                        cwd=os.path.join(ROOT, "compiler"), capture_output=True, text=True)
    assert rc.returncode == 0, rc.stderr
    # ---- the quids: in the code (ModelId, VB_Ext_KEY) the same as in the model; a second reverse engineering keeps them
    q_disc = model.cls("CProduct").operation("Discount").quid
    assert f"'##ModelId={q_disc}" in open(os.path.join(sd, "CProduct.cls"), encoding="cp1252").read()
    re2 = VM.reverse_engineering_wizard(w, win, quiet=True)
    re2.step(1)
    re2.step(1)
    re2.step(1)
    re2.finish()
    assert win.model.cls("CProduct").operation("Discount").quid == q_disc
    assert win.model.cls("CProduct").package == "Business Services"
    # ---- the model file: ours read back; VB6's read (gc2)
    assert win.save()
    m2 = V.read_petal(mdl)
    assert sorted((c.name, c.package) for c in m2.classes) == sorted((c.name, c.package) for c in win.model.classes)
    # (the tiers as VB6 writes them, TierViews: Visual Modeler shows a class on the three-tiered diagram only inside
    # the tier of its package)
    edges = [m2.tier_left.get(t) for t in V.TIERS]
    assert edges[0] == 0 and edges[0] + V.TIER_MIN <= edges[1] and edges[1] + V.TIER_MIN <= edges[2], edges
    for c in m2.classes:
        if c.package in V.TIERS:
            k = V.TIERS.index(c.package)
            assert edges[k] < c.pos[0] - 40 and (k == 2 or c.pos[0] + 40 < edges[k + 1]), (c.name, c.pos, edges)
    m6 = V.read_petal(os.path.join(src, "vb6", "Shop1.mdl"))
    assert [c.name for c in m6.classes] == ["Form1", "CCustomer", "COrder", "COrders", "IPrintable", "CInvoice",
                                            "CProduct", "modMain"]
    assert m6.tier_left == {"User Services": 0, "Business Services": 600, "Data Services": 1306}, m6.tier_left
    c6 = m6.cls("CProduct")
    assert c6.doc == "A product the shop sells." and c6.implements == ["IPrintable"] and c6.pos == (944, 2368)
    assert [r.name for r in m6.cls("CCustomer").roles] == ["Orders"] and m6.component["name"] == "Shop"
    assert m6.cls("modMain").stereotype == "Module" and m6.cls("modMain").attribute("SHOP_NAME").const
    w6 = w.visual_modeler(path=os.path.join(src, "vb6", "Shop1.mdl"))
    assert set(w6.diagram.items) >= {"CCustomer", "CProduct"}
    # ---- the diagram exported
    assert win.export_dialog(os.path.join(d, "d.png")) and os.path.getsize(os.path.join(d, "d.png")) > 1000
    assert win.export_dialog(os.path.join(d, "d.svg"))
    svg = open(os.path.join(d, "d.svg"), encoding="utf-8").read()
    assert svg.startswith("<svg") and "CCustomer" in svg and "+Orders" in svg and "Business Services" in svg
    # ---- Browse Class Diagram: the model of the project (its RelatedDoc)
    assert VM.related_model(w.project) == mdl
    b = w.vm_browse_class_diagram()
    assert b is not None and b.model.path and os.path.samefile(b.model.path, mdl)
    for x in list(VM.windows(w)):
        x.model.dirty = False
        x.close()
    done(w)


def t_vcm60b(d):
    """the Visual Component Manager (Phase 60b): a COM server published with Build Outputs' type ("COM Server
    Library", the server checked on the COM registration page) and added to a project as VB6's VCM does it
    (VB-TESTS/DEV-60b p60b_c4 .. c28): Select Folder, "does not exist...create it?", the files there, the checked files
    registered (here: LinBASIC Studio's folders of type libraries, which References / Components and lbvc read; on
    Windows regsvr32), "A Reference to the '<x>' Server has been successfully added to your Project." with VB6's
    Reference= line; a file that cannot be registered: "Unable to register '<x>'!"; VB6's VCM.MDB: the registered
    files of an item (InstallationType "Register")"""
    sys.path.insert(0, os.path.join(ROOT, "compiler"))
    from lbvc import tlbwrite as T, reflibs
    from lbstudio import vcm as VC, settings
    lib = T.TypeLibDesc("P60bLib", "{C91CD1D4-7359-4282-959A-F01D0CB7449F}", (1, 0), "Phase 60b test library")
    os.makedirs(os.path.join(d, "lib"))
    tlb = os.path.join(d, "lib", "P60bLib.tlb")
    with open(tlb, "wb") as f:
        f.write(T.write_typelib(lib))
    w = MainWindow()
    w._vcm_quiet = True
    w.show()
    w.add_project("Exe")
    host = os.path.join(d, "host")
    os.makedirs(host)
    saves(os.path.join(host, "Form1.frm"), os.path.join(host, "Project1.vbp"))
    assert w.save_project_as()
    v = w.show_vcm()
    local = v.repos[0]
    v.select_folder("COM Servers")
    wz = v.publish_wizard("P60bLib", [tlb], "COM Server Library", has_source=False)
    wz.step(1)
    wz.step(1)
    assert wz.type_combo.currentText() == "COM Server Library"
    wz.step(1)
    wz.step(1)
    wz.step(1)
    assert wz.key == "com" and wz.com_list.item(0).text() == "P60bLib.tlb"
    assert wz.com_list.item(0).checkState() == Qt.CheckState.Checked        # (VB6 p60b_c12)
    iid = wz.finish()
    assert local.registered(iid) == ["P60bLib.tlb"]
    menu = [a.text() for a in v.item_menu(local, iid).actions() if a.text()]
    assert menu[0] == "Add to project...", menu
    comp = os.path.join(d, "comp")
    folders0 = list(settings.S["typelib_folders"] or [])
    got = v.add_to_project(local, iid, comp)
    assert f"The folder, '{comp}' does not exist. Would you like to create it?" in v.messages
    assert [os.path.basename(p) for p in got] == ["P60bLib.tlb"]
    if os.name != "nt":
        assert v.registered_now == got and comp in settings.S["typelib_folders"]
        found = [e for e in reflibs.folder_typelibs(reflibs.extra_dirs(w.project.path, settings.S["typelib_folders"]))
                 if e["guid"].upper() == "{C91CD1D4-7359-4282-959A-F01D0CB7449F}"]
        assert found, "the registered type library is not in the folders References reads"
    assert v.messages[-1] == "A Reference to the 'P60bLib' Server has been successfully added to your Project."
    refs = [x for k, x in w.project.vbp.entries if k.strip() == "Reference" and x and "C91CD1D4" in x]
    assert refs == ["*\\G{C91CD1D4-7359-4282-959A-F01D0CB7449F}#1.0#0#..\\comp\\P60bLib.tlb#Phase 60b test library"], refs
    assert local.item(iid).usage_count == 2
    # ---- a file that is no COM server: "Unable to register"
    bad = os.path.join(d, "lib", "NotCom.dll")
    with open(bad, "wb") as f:
        f.write(b"MZ not a COM server")
    bid = local.publish(local.find_folder("COM Servers"), "NotCom", "COM Server Library", [bad], registered=[bad])
    v.add_to_project(local, bid, os.path.join(d, "comp2"))
    assert "Unable to register 'NotCom.dll'!" in v.messages, v.messages
    assert v.messages[-1] == "Unable to add the Reference, please try the Project|References dialog."
    settings.S["typelib_folders"] = folders0
    settings.S.save()
    # ---- VB6's repository after its Publish of P60bLib.dll (VB-TESTS/DEV-60b vcm-after.MDB; there when the oracle is)
    mdb = "/mnt/STORE/VMShared/VB-TESTS/DEV-60b/vcm-after.MDB"
    if os.path.isfile(mdb):
        r = v.open_repository(mdb)
        it = r.item_by_name(r.find_folder("COM Servers"), "P60bLib")
        assert it.type == "COM Server Library" and it.description == "Phase 60b test library"
        assert r.registered(it.id) == ["P60bLib.dll"] and it.files == ["P60bLib.dll"]
        v.close_repository(r)
    w.dock_vcm.hide()
    done(w)


def _vmod60b_project(d, name):
    """VB6's project after the generation of DEV-60 (tests/ide/vmod60/vb6) with our template modules and the model of
    VB-TESTS/DEV-60b/gen (new classes CItem / CBasket with Class / Property / Role / Method Options; without Rose's
    "properties" section)"""
    import shutil
    from lbstudio import vmmodel as V
    sd = os.path.join(d, name)
    shutil.copytree(os.path.join(HERE, "vmod60", "vb6"), sd)
    shutil.copy(os.path.join(HERE, "vmod60b", "Shop1.mdl"), os.path.join(sd, "Shop1.mdl"))
    for n, text in (("modErrorHandling.bas", V.TEMPLATE_ERRORS), ("modClassIDGenerator.bas", V.TEMPLATE_CLASSID)):
        with open(os.path.join(sd, n), "wb") as f:
            f.write(text.replace("\n", "\r\n").encode("cp1252"))
    return sd


def t_vmod60b(d):
    """the Code Generation Wizard of the Visual Modeler (Phase 60b) against VB6's (VB-TESTS/DEV-60b g1..g4: the model
    DEV-60b/gen generated by VB6's Visual Modeler with four combinations of the General Options): the new classes line
    for line (the quids normalized) - Option Compare / Base, Property procedures of attributes and roles (m<Name>, at
    the end), the error handlers of Property Get / Let / Set (<Name>GetErr, "CItem:Price Property Get"), Entry / Exit
    Code, Static, Events, the multiplicity of roles (n: the collection class; 0..5: an array), "Generate new collection
    classes" (CItems), GenerateInitialization / Termination; the classes the project had; the .vbp; the model after the
    generation (the members renamed, the procedures, the collection class) saved and read again; the Preview pages
    (Class / Property / Role / Method Options) with VB6's lists and previews"""
    import re as _re
    import shutil
    from PyQt6.QtCore import Qt
    from lbstudio import vmodeler as VM, vmmodel as V
    norm = lambda b: _re.sub(rb"[0-9A-F]{12}", b"Q", b)
    vb6 = os.path.join(HERE, "vmod60", "vb6")

    def run(name, debug, err, comments, collections):
        sd = _vmod60b_project(d, name)
        w = MainWindow()
        w._vmodeler_quiet = True
        w.show()
        w.open_project(os.path.join(sd, "Shop.vbp"))
        win = VM.open_window(w, path=os.path.join(sd, "Shop1.mdl"), quiet=True)
        cg = win.generate_code()
        cg.step(1)
        cg.add_all()
        assert cg.names() == ["CCustomer", "COrder", "COrders", "IPrintable", "CInvoice", "CProduct", "CItem",
                              "CBasket", "modMain"], cg.names()
        cg.step(1)
        cg.step(1)
        for b, v in ((cg.cb_debug, debug), (cg.cb_err, err), (cg.cb_comments, comments),
                     (cg.cb_collections, collections)):
            b.setChecked(v)
        cg.step(1)
        summary, log = cg.finish()
        new = [n for n in ("CItem", "CItems", "CBasket") if w.project.module(n) is not None]
        saves(*[os.path.join(sd, n + ".cls") for n in new])
        assert w.save_project()
        return w, win, sd, summary, log

    def same(got_path, want_path, drop_doc=False):
        got = open(got_path, "rb").read()
        want = open(want_path, "rb").read()
        if drop_doc:                            # (VB6 g2..g4: the empty documentation "'" goes without debug code)
            want = want.replace(b"\r\n'\r\n", b"\r\n", 1)
        assert norm(got) == norm(want), (got_path, got.decode("cp1252"), want.decode("cp1252"))

    # ---- the preview of the classes (VB6 p60b_p1 .. p16, q1 .. q7): VB6's lists (by type) and code lines
    from PyQt6.QtCore import QPointF, QItemSelectionModel
    from PyQt6.QtGui import QDropEvent
    from PyQt6.QtWidgets import QApplication
    sd = _vmod60b_project(d, "pv")
    w = MainWindow()
    w._vmodeler_quiet = True
    w.show()
    w.open_project(os.path.join(sd, "Shop.vbp"))
    win = VM.open_window(w, path=os.path.join(sd, "Shop1.mdl"), quiet=True)
    cg = win.generate_code()
    cg.step(1)
    cg.add_all()
    cg.step(1)
    pw = cg.preview("CItem")
    assert pw.windowTitle() == "Code Generation Wizard - Class Options" and pw.instancing.currentText() == "Private"
    assert [pw.instancing.itemText(i) for i in range(pw.instancing.count())] == [
        "Private", "PublicNotCreatable", "SingleUse", "GlobalSingleUse", "MultiUse", "GlobalMultiUse"]
    assert pw.coll.currentText() == "CItems"
    pw.step(1)
    assert pw.windowTitle() == "Code Generation Wizard - Property Options"
    assert [m.name for m in pw.prop_w["members"]] == ["Qty", "MaxQty", "Picture", "Name", "Tags"]
    want = {"Qty": ["Private Qty As Integer"], "MaxQty": ["Private Const MaxQty As Integer = 10"],
            "Picture": ["Private mPicture As Object", "Public Property Get Picture() As Object",
                        "Public Property Set Picture(Value As Object)"],
            "Name": ["Private mName As String", "Public Property Get Name() As String",
                     "Public Property Let Name(Value As String)"],
            "Tags": ["Private Tags (1 To 5) As String"]}
    for n, lines in want.items():
        pw.select_member(n)
        assert pw.prop_w["preview"].toPlainText().split("\n") == lines, (n, pw.prop_w["preview"].toPlainText())
    pw.select_member("Picture")
    assert pw.prop_w["new"].isEnabled() and pw.prop_w["set"].isEnabled() and not pw.prop_w["let"].isEnabled()
    pw.select_member("MaxQty")
    assert pw.prop_w["const"].isChecked() and not pw.prop_w["set"].isEnabled() and not pw.prop_w["let"].isEnabled()
    pw.select_member("Tags")
    assert pw.prop_w["bounds"].text() == "1 To 5"
    pw.select_member("Qty")
    pw.prop_w["var"].setChecked(False)          # Generate Variable off: VB6's text
    assert pw.prop_w["preview"].toPlainText() == VM.NO_MEMBER
    pw.step(1)
    assert pw.windowTitle() == "Code Generation Wizard - Role Options" and pw.role_w["members"] == []
    pw.step(1)
    assert [(o.name, o.stereotype) for o in pw.methods] == [("Price", "Let"), ("Owner", "Set"), ("Clear", ""),
                                                            ("Changed", "Event"), ("Price", "Get"), ("Total", ""),
                                                            ("Owner", "Get")]
    for (n, st), line in ((("Price", "Let"), "Public Property Let Price(ByVal NewPrice As Currency)"),
                          (("Total", ""), "Public Static Function Total(Count As Integer) As Currency"),
                          (("Clear", ""), "Public Sub Clear()"),
                          (("Changed", "Event"), "Public Event Changed(ByVal What As String)"),
                          (("Owner", "Set"), "Public Property Set Owner(ByVal NewOwner As Object)")):
        pw.select_method(n, st)
        assert pw.m_preview.toPlainText() == line, (n, pw.m_preview.toPlainText())
    pw.select_method("Total")
    assert pw.m_static.isChecked() and pw.m_type.currentText() == "Sub or Function" and not pw.dll.isEnabled()
    assert [pw.m_type.itemText(i) for i in range(pw.m_type.count())] == [
        "Sub or Function", "DLL Sub or Function", "Property Get", "Property Set", "Property Let", "Event"]
    pw.finish()                                 # (into the model: Qty without its variable)
    assert win.model.cls("CItem").attribute("Qty").vb["GenerateDataMember"] is False
    pw = cg.preview("CBasket")
    pw.step(1)
    pw.step(1)
    assert [m.name for m in pw.role_w["members"]] == ["Buyer", "Items", "Lines", "Products"]
    for n, lines in (("Buyer", ["Private mBuyer As CCustomer", "Public Property Get Buyer() As CCustomer",
                                "Public Property Set Buyer(Value As CCustomer)"]),
                     ("Items", ["Public Items As Collection"]), ("Lines", ["Public Lines (0 To 5) As CItem"]),
                     ("Products", ["Public Products As Collection"])):
        pw.select_member(n, roles=True)
        assert pw.role_w["preview"].toPlainText().split("\n") == lines, (n, pw.role_w["preview"].toPlainText())
    pw.step(1)
    pw.select_method("AddItem")
    assert pw.m_preview.toPlainText() == "Public Sub AddItem(ByVal ItemName As String,Optional Qty As Integer = 1)"
    pw.reject()
    cg.reject()
    # ---- the component diagram (VB6 p60b_cv2) and the deployment diagram; the browser as VB6's (cv4, cv5)
    cv = win.open_diagram("component")
    assert win.windowTitle().endswith("[Component Diagram: Component View / Main]") and cv.item is not None
    cv.item.setPos(400 * VM.SCALE, 300 * VM.SCALE)
    assert win.model.component["pos"] == (400, 300)
    dv = win.open_diagram("deployment")
    assert win.windowTitle().endswith("[Deployment Diagram]")
    tops = [win.browser.topLevelItem(i).text(0) for i in range(win.browser.topLevelItemCount())]
    assert tops == ["Logical View", "Component View", "Deployment View"], tops
    cvi = win.browser.topLevelItem(1)
    assert [cvi.child(i).text(0) for i in range(cvi.childCount())] == ["Main", "<<EXE>> Shop"]
    un = win.browser.topLevelItem(0).child(4)
    assert un.text(0) == "Unassigned" and un.child(0).text(0) == "Package Overview"
    assert "Unassigned" not in [t for t, _l, _r in win.diagram.tier_columns()]
    # the .mdl: the component's place and a "properties" section of the file kept as they were
    m = win.model
    m.properties_text = ('(object Properties\n\tattributes \t(list Attribute_Set\n\t    (object Attribute\n'
                         '\t\ttool       \t"LinBASIC"\n\t\tname       \t"note"\n\t\tvalue      \t(value Text \n'
                         '|two lines\n|of text\n\t\t)))\n\tquid       \t"6C00000000FF")')
    V.write_petal(m, os.path.join(d, "pr.mdl"))
    m2 = V.read_petal(os.path.join(d, "pr.mdl"))
    assert m2.properties_text == m.properties_text and m2.component["pos"] == (400, 300)
    V.write_petal(m2, os.path.join(d, "pr2.mdl"))
    assert norm(open(os.path.join(d, "pr.mdl"), "rb").read()) == norm(open(os.path.join(d, "pr2.mdl"), "rb").read())
    m3 = V.read_petal(os.path.join(HERE, "vmod60b", "Shop1.mdl"))   # (a file without the section: our minimal one)
    assert m3.properties_text is None
    # ---- the Reverse Engineering Wizard: items dragged into a package (VB6 p60_re_w6, w7)
    shutil.copytree(os.path.join(HERE, "vmod60", "shop"), os.path.join(d, "shop"))
    w.open_project(os.path.join(d, "shop", "Shop.vbp"))
    win2 = VM.open_window(w, quiet=True)
    re = VM.REWizard(w, win2, w.project, quiet=True)
    re.show()
    re.step(1)
    re.step(1)
    assert re.key == "assign" and re.hint.text() == "HINT:\nAssign a project item by dragging it into a package"
    tm = re.assign_table.model()
    rows = [i for i in range(re.assign_table.rowCount()) if re.assign_table.item(i, 0).text() in ("CCustomer", "COrder")]
    for i in rows:
        re.assign_table.selectionModel().select(tm.index(i, 0), QItemSelectionModel.SelectionFlag.Select |
                                                QItemSelectionModel.SelectionFlag.Rows)
    QApplication.processEvents()
    tgt = re.packages.find("Business Services")
    pt = QPointF(re.packages.visualItemRect(tgt).center())
    mime = tm.mimeData([tm.index(i, 0) for i in rows])     # (kept: the event does not own it)
    ev = QDropEvent(pt, Qt.DropAction.CopyAction, mime, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier)
    re.packages.dropEvent(ev)
    assert re.assign.get("CCustomer") == "Business Services" and re.assign.get("COrder") == "Business Services"
    assert [re.assigned.item(i, 0).text() for i in range(re.assigned.rowCount())] == ["CCustomer", "COrder"]
    assert re.assign_table.item(rows[0], 2).text() == "Business Services"
    re.reject()
    for x in list(VM.windows(w)):
        x.model.dirty = False
        x.close()
    done(w)
    # ---- g1: all the options (VB6's defaults)
    w, win, sd, summary, log = run("g1", True, True, True, True)
    assert summary[-5:] == ["Class Module 'CProduct' (Shop) updated", "Class Module 'CItems' added as collection class.",
                            "Class Module 'CItem' (Shop) added", "Class Module 'CBasket' (Shop) added (2 warnings)",
                            "Module 'modMain' (Shop) updated"], summary
    for ln in ("Adding Class Module ' CItem ' to project.",
               "Warning: Name of property ' Name ' changed to ' mName '. Model updated.",
               "Warning: Name of property ' Picture ' changed to ' mPicture '. Model updated.",
               "Generating collection class CItems for module CItem",
               "Warning: Name of property ' Buyer ' changed to ' mBuyer '. Model updated.",
               "Warning: Public arrays only allowed in Modules. Export control for property ' Lines ' set to Private. "
               "Model updated."):
        assert ln in log, (ln, log)
    for n in ("CItem.cls", "CItems.cls", "CBasket.cls"):
        same(os.path.join(sd, n), os.path.join(HERE, "vmod60b", "g1", n))
    for n in ("CCustomer.cls", "CInvoice.cls", "COrder.cls", "COrders.cls", "IPrintable.cls", "modMain.bas"):
        same(os.path.join(sd, n), os.path.join(vb6, n))
    vbp = lambda p: [ln for ln in open(p, encoding="cp1252").read().splitlines()
                     if ln.split("=")[0] in ("Form", "Module", "Class", "RelatedDoc")]
    assert vbp(os.path.join(sd, "Shop.vbp")) == vbp(os.path.join(HERE, "vmod60b", "g1", "Shop.vbp"))
    # the model after the generation, as VB6's (DEV-60b/snap/g1/Shop1.mdl): saved and read again
    m = V.read_petal(os.path.join(sd, "Shop1.mdl"))
    ci = m.cls("CItem")
    assert [a.name for a in ci.attributes] == ["mName", "Qty", "MaxQty", "Tags", "mPicture", "mlClassDebugID"], \
        [a.name for a in ci.attributes]
    assert not ci.attribute("mName").has_procs() and ci.attribute("mName").export == "Private"
    assert [(o.name, o.stereotype) for o in ci.operations][-7:] == [
        ("Name", "Let"), ("Name", "Get"), ("Picture", "Set"), ("Picture", "Get"), ("ClassDebugID", "Get"),
        ("Class_Initialize", ""), ("Class_Terminate", "")], [(o.name, o.stereotype) for o in ci.operations]
    cs = m.cls("CItems")
    assert cs is not None and cs.no_stereo and cs.doc == "Collection class CItems (generated)"
    assert [(r.name, r.supplier, r.card, r.gen_member) for r in cs.roles] == [("Collection", "CItem", "0..*", False)]
    assert [o.name for o in cs.operations] == ["Class_Terminate", "Class_Initialize", "NewEnum", "Count", "Add",
                                               "Remove", "Item"]
    assert [(r.name, r.export) for r in m.cls("CBasket").roles] == [("Items", "Public"), ("Products", "Public"),
                                                                    ("mBuyer", "Private"), ("Lines", "Private")]
    code = open(os.path.join(sd, "CItem.cls"), encoding="cp1252").read()
    for o in ci.operations:                     # (the quids of the code are the model's)
        assert f"'##ModelId={o.quid}" in code, o.name
    for x in list(VM.windows(w)):
        x.model.dirty = False
        x.close()
    done(w)
    # ---- g2: no option; g3: Err.Raise only; g4: comments only
    for g, opts in (("g2", (False, False, False, False)), ("g3", (False, True, False, False)),
                    ("g4", (False, False, True, False))):
        w, win, sd, summary, log = run(g, *opts)
        assert "Class Module 'CItem' (Shop) added (2 warnings)" in summary and w.project.module("CItems") is None
        for n in ("CItem.cls", "CBasket.cls"):
            same(os.path.join(sd, n), os.path.join(HERE, "vmod60b", g, n))
        for n in ("CCustomer.cls", "CInvoice.cls", "COrder.cls", "COrders.cls", "IPrintable.cls", "modMain.bas"):
            same(os.path.join(sd, n), os.path.join(vb6, n), drop_doc=True)
        for x in list(VM.windows(w)):
            x.model.dirty = False
            x.close()
        done(w)
    assert vbp(os.path.join(d, "g2", "Shop.vbp")) == vbp(os.path.join(HERE, "vmod60b", "g2", "Shop.vbp"))


def t_frx62(d):
    """Phase 62: on Linux the designer keeps a control of another .ocx (MSForms.TextBox of FM20.DLL, saved in a stream:
    OleObjectBlob) and an OLE container control with its object (a Package, VB6's .frx of tests/com/f_ole3) as boxes,
    and a form edited there (another control moved) is written with their .frx data and their .frm lines unchanged, so
    the project still works on Windows (no lbaxhost, no Wine)"""
    import re
    import struct
    from PyQt6.QtWidgets import QWidget
    os.environ["LBSTUDIO_NO_AX"] = "1"
    pd = os.path.join(d, "P")
    os.makedirs(pd)
    ole = open(os.path.join(HERE, "..", "com", "f_ole3", "Form1.frx"), "rb").read()
    fm = struct.pack("<I", 40) + bytes(range(40))           # a stream of the control (the length, then the bytes)
    with open(os.path.join(pd, "Form1.frx"), "wb") as f:
        f.write(ole + fm)
    frm = ("VERSION 5.00\nObject = \"{0D452EE1-E08F-101A-852E-02608C4D0BB4}#2.0#0\"; \"FM20.DLL\"\n"
           "Begin VB.Form Form1 \n   Caption         =   \"Form1\"\n   ClientHeight    =   3600\n   ClientLeft      =   60\n"
           "   ClientTop       =   345\n   ClientWidth     =   4800\n   LinkTopic       =   \"Form1\"\n"
           "   ScaleHeight     =   3600\n   ScaleWidth      =   4800\n   StartUpPosition =   3  'Windows Default\n"
           "   Begin VB.TextBox Text1 \n      Height          =   375\n      Left            =   120\n"
           "      TabIndex        =   2\n      Text            =   \"Text1\"\n      Top             =   3000\n"
           "      Width           =   1215\n   End\n"
           "   Begin MSForms.TextBox TextBox1 \n      Height          =   375\n      Left            =   2520\n"
           "      OleObjectBlob   =   \"Form1.frx\":%04X\n      TabIndex        =   1\n      Top             =   2400\n"
           "      Width           =   2175\n      VariousPropertyBits=   746604571\n      Size            =   \"3836;661\"\n"
           "      Value           =   \"first\"\n      FontHeight      =   165\n      FontCharSet     =   0\n"
           "      FontPitchAndFamily=   2\n   End\n"
           "   Begin VB.OLE OLE1 \n      Class           =   \"Package\"\n      OleObjectBlob   =   \"Form1.frx\":0000\n"
           "      Height          =   2295\n      Left            =   120\n      TabIndex        =   0\n      Top             =   120\n"
           "      Width           =   2295\n   End\nEnd\nAttribute VB_Name = \"Form1\"\nAttribute VB_GlobalNameSpace = False\n"
           "Attribute VB_Creatable = False\nAttribute VB_PredeclaredId = True\nAttribute VB_Exposed = False\n") % len(ole)
    with open(os.path.join(pd, "Form1.frm"), "w", encoding="cp1252", newline="\r\n") as f:
        f.write(frm)
    with open(os.path.join(pd, "P.vbp"), "w", encoding="cp1252", newline="\r\n") as f:
        f.write("Type=Exe\nObject={0D452EE1-E08F-101A-852E-02608C4D0BB4}#2.0#0; FM20.DLL\nForm=Form1.frm\n"
                "Startup=\"Form1\"\nName=\"P\"\n")
    w = MainWindow()
    w.show()
    w.open_project(os.path.join(pd, "P.vbp"))
    m = next(x for x in w.project.modules if x.is_form)
    w.open_designer(m)
    app.processEvents()
    f = w.current_designer()
    items = {}
    t1 = next(c for c in f.root.walk() if c.name == "Text1")
    it = items.get("Text1") or next(x for x in f.findChildren(QWidget) if getattr(x, "ctl", None) is t1)
    r = it.rect_twips()
    f.move_item(it, r.x() + 240, r.y())
    f.changed()
    # the box of the control of COM: its name (no helper on Linux)
    box = next(x for x in f.findChildren(QWidget) if getattr(getattr(x, "ctl", None), "name", "") == "TextBox1")
    lab = getattr(box, "visual", None)
    assert lab is not None and "TextBox1" in lab.text() and "MSForms.TextBox" in lab.text(), getattr(lab, "text", lambda: None)()
    m.save(os.path.join(pd, "out", "X.frm"))
    got = open(os.path.join(pd, "out", "X.frm"), "rb").read().decode("cp1252")
    gfrx = open(os.path.join(pd, "out", "X.frx"), "rb").read()

    def rec(text, frx, name):
        blk = text[text.index("Begin " + name):]
        blk = blk[:blk.index("   End")]
        o = int(re.search(r'OleObjectBlob\s+=\s+"X\.frx":([0-9A-Fa-f]+)', blk).group(1), 16)
        offs = sorted(int(x, 16) for x in re.findall(r'"X\.frx":([0-9A-Fa-f]+)', text))
        nxt = [x for x in offs if x > o]
        return blk, frx[o:nxt[0] if nxt else len(frx)]
    oblk, ob = rec(got, gfrx, "VB.OLE OLE1")
    fblk, fb = rec(got, gfrx, "MSForms.TextBox TextBox1")
    assert ob == ole, (len(ob), len(ole))
    assert fb == fm, fb[:16]
    exp = frm.replace("\n", "\r\n")
    for name, blk in (("VB.OLE OLE1", oblk), ("MSForms.TextBox TextBox1", fblk)):
        e = exp[exp.index("Begin " + name):]
        e = e[:e.index("   End")]
        assert re.sub(r'"(Form1|X)\.frx":[0-9A-F]{4}', "frx", blk) == re.sub(r'"(Form1|X)\.frx":[0-9A-F]{4}', "frx", e), \
            "\n".join(a + " | " + b for a, b in zip(e.splitlines(), blk.splitlines()) if a != b)
    assert "Left            =   360" in got[got.index("Begin VB.TextBox Text1"):], "Text1 not moved"
    for x in w.project.modules:
        x.dirty = False
    done(w)


def t_ax62w(d):
    """Phase 62, the Windows IDE (Win7-32 with Office 2000's FM20.DLL registered): lbaxhost of the designer - what a
    control of COM saves (MSForms.TextBox: its property bag; MSForms.Frame, which saves a storage only: its OleObjectBlob of
    the .frx, as VB6 writes it), the picture of a control, the picture of the object of an OLE container (the Package of
    tests/com/f_ole3, VB6's .frx), and the designer drawing that object; Linux: skipped (t_frx62 there)"""
    if os.name != "nt":
        print("    (not Windows: skipped)")
        return
    os.environ.pop("LBSTUDIO_NO_AX", None)
    from lbstudio import axhost
    assert axhost.available(), axhost.helper()
    import winreg

    def registered(clsid):
        try:
            winreg.CloseKey(winreg.OpenKey(winreg.HKEY_CLASSES_ROOT, "CLSID\\%s\\InprocServer32" % clsid))
            return True
        except OSError:
            return False
    # (Phase 62b) the 64-bit IDE on Windows 7 64-bit, without Office: FM20.DLL (32-bit only) is not there - the
    # Windows Media Player control (wmp.dll, 64-bit too) instead, the storage of the Forms 2.0 Frame not checked
    ctl = "{8BD21D10-EC42-11CE-9E0D-00AA006002F3}"                               # MSForms.TextBox
    if registered(ctl):
        tb = axhost.save(ctl, 145, 25)
        assert tb is not None, "TextBox not made"
        names = [k for k, _ in tb[2]]
        assert "VariousPropertyBits" in names and "Size" in names, names
        fr = axhost.save("{6E182020-F460-11CE-9BCD-00AA00608E01}", 145, 100)       # MSForms.Frame: a storage
        assert fr is not None, "Frame not made"
        blob = dict(fr[2]).get("OleObjectBlob", "")
        assert blob.startswith("b") and len(blob) > 20, fr[2]
        raw = bytes.fromhex(blob[1:])
        assert int.from_bytes(raw[:4], "little") == len(raw) - 4, len(raw)
        items = axhost.typed_items_list([("Value", "shello")]) if hasattr(axhost, "typed_items_list") else []
    else:
        print("    (FM20.DLL not registered: the Windows Media Player control instead)")
        ctl = "{6BF52A52-394A-11D3-B153-00C04F79FAA6}"                           # WMPlayer.OCX
        tb = axhost.save(ctl, 145, 25)
        assert tb is not None and tb[2], "WindowsMediaPlayer not made"
        items = []
    got = []
    axhost.draw(ctl, items, 145, 25, got.append)
    t0 = time.time()
    while not got and time.time() - t0 < 60:
        app.processEvents()
        time.sleep(0.05)
    assert got and got[0] is not None and got[0].width() == 145, got
    frx = open(os.path.join(HERE, "..", "com", "f_ole3", "Form1.frx"), "rb").read()
    img = axhost.ole_draw(frx, 225, 153)
    assert img is not None and img.width() == 225, img
    # the designer: a form with that OLE control shows the picture of its object
    pd = os.path.join(d, "P")
    os.makedirs(pd)
    shutil.copy(os.path.join(HERE, "..", "com", "f_ole3", "Form1.frm"), pd)
    shutil.copy(os.path.join(HERE, "..", "com", "f_ole3", "Form1.frx"), pd)
    with open(os.path.join(pd, "P.vbp"), "w", encoding="cp1252", newline="\r\n") as f:
        f.write("Type=Exe\nForm=Form1.frm\nStartup=\"Form1\"\nName=\"P\"\n")
    w = MainWindow()
    w.show()
    w.open_project(os.path.join(pd, "P.vbp"))
    m = next(x for x in w.project.modules if x.is_form)
    w.open_designer(m)
    app.processEvents()
    f = w.current_designer()
    from PyQt6.QtWidgets import QLabel, QWidget
    box = next(x for x in f.findChildren(QWidget) if getattr(getattr(x, "ctl", None), "name", "") == "OLE1")
    vis = getattr(box, "visual", None)
    assert isinstance(vis, QLabel) and vis.pixmap() is not None and not vis.pixmap().isNull(), vis
    for x in w.project.modules:
        x.dirty = False
    done(w)


def t_axreg62w(d):
    """Phase 62b, the Windows IDE: Project > Components > Browse... of an .ocx that is not registered registers it
    (lbaxhost register, as VB6) and lists it, checked; the .ocx given by LBSTUDIO_TEST_OCX (VM: SimplyVBUnit's
    Component .ocx, unregistered afterwards by the job); elsewhere skipped"""
    ocx = os.environ.get("LBSTUDIO_TEST_OCX")
    if os.name != "nt" or not ocx:
        print("    (not Windows, or no LBSTUDIO_TEST_OCX: skipped)")
        return
    os.environ.pop("LBSTUDIO_NO_AX", None)
    from lbstudio import dialogs
    from lbvc.typelib import TypeLib
    lib = TypeLib.load(ocx)
    assert not dialogs.ComponentsDialog._registered(lib), "registered before the test"
    pd = os.path.join(d, "P")
    os.makedirs(pd)
    with open(os.path.join(pd, "P.vbp"), "w", encoding="cp1252", newline="\r\n") as f:
        f.write("Type=Exe\nName=\"P\"\n")
    w = MainWindow()
    w.show()
    w.open_project(os.path.join(pd, "P.vbp"))
    orig = dialogs.QFileDialog.getOpenFileName
    dialogs.QFileDialog.getOpenFileName = staticmethod(lambda *a, **k: (ocx, ""))
    try:
        dlg = dialogs.ComponentsDialog(w, w.project)
        n0 = dlg.list.count()
        dlg._browse()
        assert dialogs.ComponentsDialog._registered(lib), "not registered"
        it = dlg.list.currentItem()
        assert it is not None and dlg.list.count() >= n0 and (lib.guid or "").upper() in it.data(Qt.ItemDataRole.UserRole), \
            (n0, dlg.list.count(), it and it.data(Qt.ItemDataRole.UserRole))
        assert it.checkState() == Qt.CheckState.Checked
        dlg.reject()
    finally:
        dialogs.QFileDialog.getOpenFileName = orig
    done(w)


def t_comaddin63(d):
    """Phase 63, what runs on every system: the COM add-ins are a Windows thing (Linux: none listed); VBADDIN.INI read
    and written as VB6 writes it; the Add-In Manager with COM add-ins (a stand-in list): their rows among VB6's, a grey
    row of VB6's (Source Code Control) replaced by the add-in of that name, LoadBehavior written back on OK (1 Startup,
    2 Loaded, 4 Command Line - VB6 oracle DEV-63); the tables of runtime/lbaddinhost.c are those mkaddinhost.py makes"""
    import subprocess
    from lbstudio import comaddins, addinhost as AH
    from lbstudio.resedit import AddInManagerDialog
    if os.name != "nt":
        assert not comaddins.supported() and comaddins.available() == []
    ini = os.path.join(d, "vbaddin.ini")
    with open(ini, "w", newline="\r\n") as f:
        f.write("[Add-Ins32]\nDTCFrameWork.AddIn=0\nRVBAddIn.Connector=0\nvbscc=1\n")
    assert comaddins.read_ini(ini) == [("DTCFrameWork.AddIn", 0), ("RVBAddIn.Connector", 0), ("vbscc", 1)]
    if os.name == "nt":                         # (write_ini keeps the file in the ANSI code page of Windows)
        assert comaddins.write_ini("vbscc", 3, ini) and comaddins.read_ini(ini)[2] == ("vbscc", 3)
    w = MainWindow()
    try:
        fake = [{"progid": "LbOra63B.Connect", "name": "LbOra63B Oracle", "description": "Phase 63 class add-in",
                 "com": True, "source": "reg", "behavior": 1, "startup": True, "cmdline": False, "exe": "", "args": []},
                {"progid": "vbscc", "name": "Source Code Control", "description": "", "com": True, "source": "ini",
                 "behavior": 1, "startup": True, "cmdline": False, "exe": "", "args": []}]
        w._com_addins = fake
        orig_av, orig_set = comaddins.available, comaddins.set_behavior
        written = []
        comaddins.available = lambda include_native=False: fake
        comaddins.set_behavior = lambda info, l, s, c: written.append((info["progid"], l, s, c))
        try:
            dlg = AddInManagerDialog(w)
            names = [n for n, _ in dlg.rows]
            assert names.count("Source Code Control") == 1 and "LbOra63B Oracle" in names, names
            row = names.index("LbOra63B Oracle")
            assert dlg.list.item(row, 1).text() == "Startup", dlg.list.item(row, 1).text()
            assert dict(dlg.rows)["LbOra63B Oracle"] == "Phase 63 class add-in"
            assert dict(dlg.rows)["Source Code Control"] == "", "the grey row's description stayed"
            dlg.state["LbOra63B Oracle"] = [False, True, True]       # (not loaded: nothing to start)
            dlg._ok()
            assert written == [("LbOra63B.Connect", False, True, True)], written
        finally:
            comaddins.available, comaddins.set_behavior = orig_av, orig_set
        assert [a["progid"] for a in AH.all_addins(w)][-2:] == ["LbOra63B.Connect", "vbscc"]
        # VBComponent.ReadProperty / WriteProperty: the VB_Ext_KEY attributes of the header (as VB6: Class Builder's
        # SavedWithClassBuilder6), Description / HelpContextID: VB_Description / VB_HelpID, FileCount
        from lbstudio import vbide
        pd = os.path.join(d, "proj")
        shutil.copytree(os.path.join(HERE, "comaddin63", "proj"), pd)
        assert w.open_project(os.path.join(pd, "P63.vbp"))
        vbe = vbide.VBE(w)
        cls = [vbe.wrap(vbide.VBComponent, m) for m in w.project.modules if m.name == "Class1"][0]
        assert cls.call_readproperty("SavedWithClassBuilder6") == "" and cls.get_description() == ""
        assert cls.get_helpcontextid() == 0 and cls.get_filecount() == 1
        cls.call_writeproperty("SavedWithClassBuilder6", "Yes")
        cls.call_writeproperty("Top_Level", "Yes")
        cls.call_writeproperty("Top_Level", "No")
        cls.let_description('A "class"')
        cls.let_helpcontextid(7)
        assert cls.call_readproperty("savedwithclassbuilder6") == "Yes" and cls.call_readproperty("Top_Level") == "No"
        assert cls.get_description() == 'A "class"' and cls.get_helpcontextid() == 7 and cls.m.dirty
        w.save_project()
        txt = open(os.path.join(pd, "Class1.cls")).read()
        for line in ('Attribute VB_Ext_KEY = "SavedWithClassBuilder6" ,"Yes"', 'Attribute VB_Ext_KEY = "Top_Level" ,"No"',
                     'Attribute VB_Description = "A ""class"""', 'Attribute VB_HelpID = 7'):
            assert txt.count(line) == 1, (line, txt)
    finally:
        w._com_addins = []
        done(w)
    out = os.path.join(d, "tab.inc")
    cp = subprocess.run([sys.executable, os.path.join(ROOT, "runtime", "mkaddinhost.py"), out], capture_output=True,
                        text=True, timeout=120)
    assert cp.returncode == 0, cp.stderr
    assert open(out).read() == open(os.path.join(ROOT, "runtime", "lbaddinhost_tab.inc")).read(), \
        "runtime/lbaddinhost_tab.inc is not what mkaddinhost.py makes"
    tab = open(out).read()
    assert "static void *const V_VBE[32]" in tab and "static void *const V_CommandBarButton[95]" in tab


def t_comaddin63w(d):
    """Phase 63, the Windows IDE: add-ins compiled by VB6 (the oracle add-ins of tests/ide/comaddin63, made by VB6 on the
    VM and registered: LbOra63A - the Connect designer - and LbOra63B - a class that Implements IDTExtensibility2) loaded
    in runtime/win32/lbaddinhost.exe as VB6 loads them: Load on Startup with the IDE opening P63.vbp, then Add-Ins >
    LbOra63A Run (its tests of VBE, VBProjects, VBComponents, CodeModule, CodePane, CommandBars, the events of the
    projects, components and files, late binding, errors, a modeless and a modal form), then the IDE closed: their
    logs as VB6 wrote them (VB6 oracle DEV-63: comaddin63/log-vb6.txt, logb-vb6.txt). The 64-bit IDE: the same 32-bit
    add-ins through the 32-bit helper (LbOra63B alone where the Add-In Designer runtime, MSADDNDR.DLL, is not there);
    Linux: skipped"""
    if os.name != "nt":
        print("    (not Windows: skipped)")
        return
    from lbstudio import comaddins, addinhost as AH
    infos = {a["progid"].lower(): a for a in comaddins.available(include_native=True)}
    oracles = [(infos.get(p), exp) for p, exp in (("lbora63a.connect", "log-vb6.txt"), ("lbora63b.connect", "logb-vb6.txt"))]
    oracles = [(a, exp) for a, exp in oracles if a is not None and a.get("dll") and os.path.exists(a["dll"])]
    if not oracles:
        print("    (the oracle add-ins LbOra63A / LbOra63B are not registered here: skipped)")
        return
    print("    add-ins:", [a["progid"] for a, _ in oracles], "helper:", oracles[0][0]["exe"])
    logs = [os.path.join(os.path.dirname(a["dll"]), "log.txt") for a, _ in oracles]
    for lg in logs:
        if os.path.exists(lg):
            os.remove(lg)
    pd = os.path.join(d, "proj")
    shutil.copytree(os.path.join(HERE, "comaddin63", "proj"), pd)
    w = MainWindow()
    w._com_addins = [dict(a, startup=True, cmdline=False) for a, _ in oracles]     # (only these of the registry)
    w.open_project(os.path.join(pd, "P63.vbp"))
    w.close_all_code()                          # (VB6: no .vbw, no window open)
    w.show()

    def pump(sec=0.3):
        t = time.time()
        while time.time() - t < sec:
            app.processEvents()
            time.sleep(0.01)
    pump(1.0)                                   # Load on Startup (the IDE's start): OnConnection (Startup), OnAddInsUpdate,
                                                # the project's events, OnStartupComplete
    assert not w.addin_errors, w.addin_errors
    a0 = oracles[0][0]
    if a0["progid"].lower() == "lbora63a.connect":
        h = AH.loaded_host(w, a0["progid"])
        assert h is not None and h.running()
        ctl = next((c for c in h.controls if c.get_caption() == "LbOra63A Run"), None)
        assert ctl is not None, [c.get_caption() for c in h.controls]
        h.control_clicked(ctl)                  # Add-Ins > LbOra63A Run
        pump(2.0)                               # (its modeless form's timer)
        assert not w.addin_errors, w.addin_errors
    w.confirm_discard = lambda *a_, **k: True   # (VB6: Save changes? No)
    w.close()
    pump(1.0)
    for lg, (_, exp) in zip(logs, oracles):
        ours = open(lg, "rb").read().decode("cp1252").replace("\r\n", "\n")
        vb6 = open(os.path.join(HERE, "comaddin63", exp), "rb").read().decode("cp1252").replace("\r\n", "\n")
        if ours != vb6:
            import difflib
            raise AssertionError(exp + "\n" + "".join(difflib.unified_diff(vb6.splitlines(True), ours.splitlines(True),
                                                                          "vb6", "ours")))

MS_ADDINS63 = ["WizMan6.Connect", "VBSDIAddIn.Connect", "TempMgr.AddInDesigner1", "ResEdit6.Connect",
               "PropertyPageWizard6.Wizard", "PDAddIn.AddIn", "MyAddIn.Connect", "MSVBDataObjGen.Wizard",
               "DataFormWizard6.Wizard", "ControlWiz6.Wizard", "ClassBuilder6.Wizard", "AppWizard6.Wizard",
               "APIDeclarationLoader.AddInDesigner", "AddInToolbar6.Connect", "ActiveXDocumentWizard6.Wizard",
               "RVBAddIn.Connector", "RVBAddInMenus.Connector", "DTCFrameWork.AddIn"]


def _cbdump(path):
    """LbOra63C's dump: {"bar": set, "menu <caption>": [items], "std": [captions]}"""
    out, cur = {"bar": set(), "std": []}, None
    for ln in open(path, "rb").read().decode("cp1252").splitlines():
        if ln.startswith("bar "):
            out["bar"].add(ln.split(" Visible=")[0][4:])
        elif ln.startswith("menu "):
            cur = "menu " + ln[5:]
            out[cur] = []
        elif ln.startswith("  ") and cur:
            out[cur].append(ln.strip().split(" | ")[0])
        elif ln.startswith("std "):
            out["std"].append(ln[4:].split(" | ")[0])
    return out


def _cbdelta(base, full):
    """what the add-ins added: {key: sorted [items]}"""
    d = {}
    for k, v in full.items():
        b = list(base.get(k, []))
        add = []
        for x in v:
            if x in b:
                b.remove(x)
            else:
                add.append(x)
        if add:
            d[k] = sorted(add)
    return d


def t_members63(d):
    """Phase 63 (every system): what VB6's Class Builder add-in reads and writes - VBComponent.Description /
    HelpContextID / ReadProperty (the VB_Ext_KEY lines) / FileCount, the members (CodeModule.Members) in VB6's order with
    Type, Scope, Static, Description, HelpContextID, Hidden, Browsable, UIDefault, StandardMethod (the Procedure ID, or
    the DISPID VB6 gives), the data binding flags, Category, PropertyPage; then the same writes on Class2 as the oracle
    add-in and the file saved (VB6 oracle DEV-63 ora63d, LbOra63D.Connect on startup: comaddin63/members-vb6.txt,
    Class2-vb6.cls). CountOfLines / line 1 / CodeLocation without the member Attribute lines, as VB6 counts them (Phase
    63b). Caption loses its Help Context ID 5 when its Description is set, as in VB6 (ora63i, Phase 63b)"""
    import re
    from lbstudio import vbide
    pd = os.path.join(d, "proj63d")
    shutil.copytree(os.path.join(HERE, "comaddin63", "proj63d"), pd)
    w = MainWindow()
    try:
        assert w.open_project(os.path.join(pd, "P63D.vbp"))
        vbe = vbide.VBE(w)
        out = []

        def L(s):
            out.append(s)

        def G(o, what):
            try:
                v = getattr(o, "get_" + what.lower())()
            except vbide.AddInError as e:
                return f"{what}=err {e.args[0]}"
            return f"{what}={v}"

        def dump(c):
            L(f"comp {c.get_name()} " + " ".join(G(c, p) for p in ("Type", "Description", "HelpContextID", "FileCount",
                                                                   "IconState", "DesignerID")))
            L("  " + " ".join(f"ReadProperty({k})='{c.call_readproperty(k)}'" for k in ("SavedWithClassBuilder6",
                                                                                         "Top_Level", "Nothing")))
            cmod = c.get_codemodule()
            L(f"  CountOfLines={cmod.get_countoflines()} CountOfDeclarationLines={cmod.get_countofdeclarationlines()}")
            L(f"  line1={cmod.get_lines(1, 1)}")
            for m in c.get_codemodule().get_members().enum_items():     # (For Each)
                L(f"  member {m.get_name()} " + " ".join(G(m, p) for p in (
                    "Type", "Scope", "Static", "CodeLocation", "Description", "HelpContextID", "Hidden", "Browsable",
                    "UIDefault",
                    "StandardMethod", "Bindable", "DefaultBind", "DisplayBind", "RequestEdit", "Category",
                    "PropertyPage")))

        comps = {vbe.wrap(vbide.VBComponent, m).get_name(): vbe.wrap(vbide.VBComponent, m) for m in w.project.modules}
        L(f"== OnStartupComplete {w.project.name}")
        for n in ("Module1", "Class1", "Class2"):
            dump(comps[n])
        c = comps["Class2"]
        L("== writes on Class2")
        c.call_writeproperty("SavedWithClassBuilder6", "Yes")
        c.call_writeproperty("Top_Level", "No")
        c.let_description("Class two")
        c.let_helpcontextid(9)
        mem = {m.get_name(): m for m in c.get_codemodule().get_members().items()}
        for mn, what, v in (("Value", "Description", "A value"), ("Value", "HelpContextID", 3),
                            ("Value", "StandardMethod", 0), ("Value", "Category", "Data"),
                            ("Plain", "Description", "Plain sub"), ("Plain", "Hidden", True),
                            ("Plain", "StandardMethod", -552), ("Caption", "Description", "New caption"),
                            ("Caption", "StandardMethod", -1), ("Caption", "UIDefault", False),
                            ("Caption", "PropertyPage", "Page1"), ("Item", "StandardMethod", 0),
                            ("Changed", "Description", "Fired")):
            getattr(mem[mn], "let_" + what.lower())(v)
        L(f"  IsDirty={c.get_isdirty()}")
        dump(c)
        w.save_project()

        exp = [x for x in open(os.path.join(HERE, "comaddin63", "members-vb6.txt"), encoding="cp1252").read().splitlines()
               if not re.match(r"\s*(let |WriteProperty err|Description err|HelpContextID err|"
                               r"SaveAs err|end err)", x)]
        got = out
        assert got == exp, "\n".join(f"{'  ' if a == b else '!!'} {a}\n   {b}" for a, b in zip(exp, got)) + \
            f"\n({len(exp)} / {len(got)} lines)"
        keep = lambda t: t.replace("\r\n", "\n").split("\n")
        mine = open(os.path.join(pd, "Class2.cls"), encoding="cp1252").read()
        vb6 = open(os.path.join(HERE, "comaddin63", "Class2-vb6.cls"), encoding="cp1252").read()
        assert keep(mine) == keep(vb6), mine
    finally:
        done(w)


def t_msaddins63w(d):
    """Phase 63, the Windows IDE with VB6 installed: VB6's own compiled add-ins (Wizard Manager, T-SQL Debugger, Template
    Manager, Resource Editor, the wizards, API Viewer - an ActiveX EXE -, Add-In Toolbar, Visual Modeler, DTC Framework
    Registrar) and the template add-in of DEV-12 loaded on startup in lbaddinhost.exe: the commands each adds to the
    menus and bars as in VB6 (LbOra63C's dump of the command bars on OnStartupComplete, without and with them; VB6 oracle
    DEV-63: comaddin63/msaddins-vb6.txt); Linux: skipped"""
    if os.name != "nt":
        print("    (not Windows: skipped)")
        return
    from lbstudio import comaddins
    infos = {a["progid"].lower(): a for a in comaddins.available(include_native=True)}
    c = infos.get("lbora63c.connect")
    if c is None or not c.get("dll"):
        print("    (the oracle add-in LbOra63C is not registered here: skipped)")
        return
    log = os.path.join(os.path.dirname(c["dll"]), "log.txt")
    os.environ["LBADDINHOST_DIALOGS"] = "close"     # (an add-in's message box: written into the helper's log, closed)
    dumps = []
    for run in ("base", "all"):
        if os.path.exists(log):
            os.remove(log)
        pd = os.path.join(d, "proj-" + run)
        shutil.copytree(os.path.join(HERE, "comaddin63", "proj"), pd)
        lst = [dict(infos[p.lower()], startup=True) for p in MS_ADDINS63 if p.lower() in infos] if run == "all" else []
        # (LbOra63C where VB6 had it - after MSVBDataObjGen.Wizard, VB6's order: the OnStartupComplete of the add-ins
        # after it come after its dump, as in VB6)
        at = next((i for i, a in enumerate(lst) if a["progid"].lower() == "msvbdataobjgen.wizard"), len(lst) - 1) + 1
        w = MainWindow()
        w._com_addins = lst[:at] + [dict(c, startup=True)] + lst[at:]
        w.open_project(os.path.join(pd, "P63.vbp"))
        w.show()
        t0 = time.time()
        while time.time() - t0 < (25 if run == "all" else 3) and not os.path.exists(log):
            app.processEvents()
            time.sleep(0.02)
        t0 = time.time()
        while time.time() - t0 < 1:
            app.processEvents()
            time.sleep(0.02)
        assert os.path.exists(log), ("no dump", w.addin_errors)
        print("    errors:", w.addin_errors)
        dumps.append(_cbdump(log))
        shutil.copy(log, os.path.join(d, "dump-" + run + ".txt"))
        w.confirm_discard = lambda *a_, **k: True
        w.close()
        t0 = time.time()
        while time.time() - t0 < 2:
            app.processEvents()
            time.sleep(0.02)
    ours = _cbdelta(*dumps)
    vb6 = {}
    for ln in open(os.path.join(HERE, "comaddin63", "msaddins-vb6.txt"), encoding="utf-8").read().splitlines():
        k, _, v = ln.partition("\t")
        vb6.setdefault(k, []).append(v)
    vb6 = {k: sorted(v) for k, v in vb6.items()}
    with open(os.path.join(d, "delta-ours.txt"), "w", encoding="utf-8") as f:
        for k in sorted(ours):
            for v in ours[k]:
                f.write(f"{k}\t{v}\n")
    assert ours == vb6, (ours, vb6)


def _cm_dump(L, tag, cm):
    """LbOra63E's DumpCM (VB6 oracle DEV-63b ora63e) on a CodeModule of vbide, in its words"""
    from lbstudio import vbide

    def vb(v):
        return "True" if v is True else "False" if v is False else str(v)
    n = cm.get_countoflines()
    L(f"{tag} CountOfLines={n} CountOfDeclarationLines={cm.get_countofdeclarationlines()}")
    for i in range(1, n + 1):
        r = cm.get_procofline(i, 0)
        nm, k = (r.value, r.back.get(1, 0)) if isinstance(r, vbide.Out) else (r, 0)
        L(f"{tag} {i} [{nm}/{k}] {cm.get_lines(i, 1)}")
    for m in cm.get_members().enum_items():           # (For Each)
        L(f"{tag} member {m.get_name()} Type={m.get_type()} CodeLocation={m.get_codelocation()} "
          f"Description={m.get_description()}")
    for nm, k in (("Caption", 3), ("Caption", 1), ("Foo", 0), ("Bar", 0), ("Baz", 0), ("Added", 0)):
        try:
            L(f"{tag} proc {nm}/{k} start={cm.get_procstartline(nm, k)} body={cm.get_procbodyline(nm, k)} "
              f"count={cm.get_proccountlines(nm, k)}")
        except vbide.AddInError as e:
            L(f"{tag} proc {nm}/{k} err {e.number}")
    a = cm.get_lines(1, n)
    L(f"{tag} Lines(1,n) len={len(a)} Attribute at {a.find('Attribute ') + 1}")
    for t in ("VB_Description", "Foo = i", "Attribute"):
        r = cm.call_find(t, 1, 1, -1, -1)
        if isinstance(r, vbide.Out):
            b = r.back
            L(f"{tag} Find({t})={vb(r.value)} {b[1]},{b[2]}-{b[3]},{b[4]}")
        else:
            L(f"{tag} Find({t})={vb(r)} 1,1--1,-1")


def t_codemodule63b(d):
    """Phase 63b (every system): CodeModule counts VB6's lines - without the member Attribute lines, which VB6 keeps apart
    from the code (CountOfLines, Lines, ProcOfLine, Proc*, Members' CodeLocation, Find, CountOfDeclarationLines, a code
    pane's selection) - and its edits move the attributes as VB6 does: InsertLines after a header, ReplaceLine of a header
    (its member's attributes go), a procedure renamed (they go), DeleteLines of a Property Get (they go under its Let),
    AddFromString after the declarations, an Attribute line inserted as code (an ordinary line); the class saved
    (VB6 oracle DEV-63b ora63e: comaddin63b/codemodule-vb6.txt, ClassB-vb6.cls)"""
    from lbstudio import vbide
    pd = os.path.join(d, "proj63e")
    shutil.copytree(os.path.join(HERE, "comaddin63b", "proj63e"), pd)
    w = MainWindow()
    try:
        assert w.open_project(os.path.join(pd, "P63E.vbp"))
        vbe = vbide.VBE(w)
        out = []
        comps = {vbe.wrap(vbide.VBComponent, m).get_name(): vbe.wrap(vbide.VBComponent, m) for m in w.project.modules}
        cm = comps["ClassA"].get_codemodule()
        _cm_dump(out.append, "A", cm)
        cm.get_codepane().call_show()
        body = cm.get_procbodyline("Foo", 0)
        cm.get_codepane().call_setselection(body + 1, 5, body + 1, 8)
        s = cm.get_codepane().call_getselection(0, 0, 0, 0).back
        out.append(f"A GetSelection {s[0]},{s[1]}-{s[2]},{s[3]} TopLine={cm.get_codepane().get_topline()} "
                   "CountOfVisibleLines>0=True")
        # (the code window hides the attribute lines as VB6's, Phase 63c: VB6's line 15 is the window's line 15)
        cw = w.code_windows[cm.m].widget()
        assert cw.editor.getSelection()[0] == body and \
            cw.editor.text(body).strip() == "Foo = i * 2", cw.editor.getSelection()
        cb = comps["ClassB"]
        cm = cb.get_codemodule()
        cm.call_insertlines(cm.get_procbodyline("Foo", 0) + 1, "    ' ins1")
        _cm_dump(out.append, "B1", cm)
        cm.call_replaceline(cm.get_procbodyline("Foo", 0), "Public Function Foo(ByVal j As Long) As Long")
        _cm_dump(out.append, "B2", cm)
        cm.call_replaceline(cm.get_procbodyline("Bar", 0), "Public Sub Baz()")
        _cm_dump(out.append, "B3", cm)
        cm.call_deletelines(cm.get_procstartline("Caption", 3), cm.get_proccountlines("Caption", 3))
        _cm_dump(out.append, "B4", cm)
        cm.call_addfromstring("Public Sub Added()\r\nEnd Sub")
        _cm_dump(out.append, "B5", cm)
        cm.call_insertlines(1, "' top")
        cm.call_insertlines(cm.get_procbodyline("Added", 0) + 1, 'Attribute Added.VB_Description = "Via insert"')
        _cm_dump(out.append, "B6", cm)
        cm.call_deletelines(cm.get_countoflines(), 1)
        cm.call_replaceline(1, "' top2")
        _cm_dump(out.append, "B7", cm)
        import re
        exp = open(os.path.join(HERE, "comaddin63b", "codemodule-vb6.txt"), encoding="cp1252").read().splitlines()
        # (TopLine: the code window of a test is small, the selection scrolls it)
        exp = [re.sub(r" TopLine=\d+", "", x) for x in exp]
        out = [re.sub(r" TopLine=\d+", "", x) for x in out]
        assert out == exp, "\n".join(f"{'  ' if a == b else '!!'} {a}\n   {b}" for a, b in zip(exp, out)) + \
            f"\n({len(exp)} / {len(out)} lines)"
        target = os.path.join(d, "ClassB.cls")
        cb.call_saveas(target)
        mine = open(target, "rb").read().decode("cp1252").replace("\r\n", "\n")
        vb6 = open(os.path.join(HERE, "comaddin63b", "ClassB-vb6.cls"), "rb").read().decode("cp1252").replace("\r\n", "\n")
        assert mine.rstrip("\n") == vb6.rstrip("\n"), mine
    finally:
        done(w)


def t_addins63b(d):
    """Phase 63b (every system), what the IDE side does for the add-ins compiled by VB6 (VB6 oracles DEV-63b): VB4's
    object model of a VB4-style add-in (Application: Name, Version, ReadOnlyMode 1, ActiveProject a ProjectTemplate,
    AddInMenu a SubMenu "&Add-Ins" whose MenuItems are the add-ins' own - Add, AddMenu, Item(caption), Remove - in a group
    of their own after "Add-In Manager..."); CommandBarButton PasteFace opaque (no colour key), nothing pasted: Office's
    error; CopyFace of a command without a picture: "" (the helper fills COLOR_BTNFACE), of a picture: the picture, of a
    popup ("Add Project" of the Standard bar): 438; a tool window's place kept by its GuidPosition (floating the first
    time, of its document's size); VBBuildEvents as VB6 fires them (EnterRunMode once a run, EnterDesignMode at its end,
    BeginCompile for Make only, with Nothing)"""
    from PyQt6.QtGui import QImage, QColor
    from PyQt6.QtCore import Qt, QBuffer, QByteArray, QIODevice
    from PyQt6.QtWidgets import QDockWidget
    from lbstudio import vbide, addinhost as AH
    pd = os.path.join(d, "proj63e")
    shutil.copytree(os.path.join(HERE, "comaddin63b", "proj63e"), pd)
    w = MainWindow()
    try:
        assert w.open_project(os.path.join(pd, "P63E.vbp"))
        vbe = vbide.VBE(w)
        # ---- VB4's Application and its menus
        ap = vbe.wrap(vbide.Application, w)
        assert ap.typename() == "Application" and ap.get_name() == "Microsoft Visual Basic"
        assert ap.get_version() == "6.00" and ap.get_readonlymode() == 1
        pt = ap.get_activeproject()
        assert pt.typename() == "ProjectTemplate" and pt.get_filename().endswith("P63E.vbp"), pt
        assert pt.get_components().get_count() == 3
        assert pt.get_components().call_item("ClassA").get_name() == "ClassA"
        am = ap.get_addinmenu()
        assert am.typename() == "SubMenu" and am.get_caption() == "&Add-Ins"
        items = am.get_menuitems()
        assert items.get_count() == 0
        line = items.call_add("LbOra63G &Item")
        sub = items.call_addmenu("LbOra63G &Sub")
        assert line.typename() == "MenuLine" and sub.typename() == "SubMenu" and items.get_count() == 2
        assert items.call_item("LbOra63G &Sub") is sub and sub.get_caption() == "LbOra63G &Sub"
        try:
            items.call_item(1)
            raise AssertionError("Item(1) worked")
        except vbide.AddInError:
            pass
        acts = w.m_addins.actions()
        mgr = next(a for a in acts if a.text() == "&Add-In Manager...")
        order = [acts.index(x) for x in (mgr, w._vb4_sep, line.a, sub.menu.menuAction(), w._vb4_sep_end, w.sep_pdw)]
        assert order == sorted(order), order
        assert line.get_enabled() and not line.get_checked()
        line.let_checked(True)
        line.let_caption("LbOra63G &Clicked")
        assert line.get_checked() and line.a.text() == "LbOra63G &Clicked" and line.get_parent() is items
        items.call_remove(sub)
        assert items.get_count() == 1 and sub.menu.menuAction() not in w.m_addins.actions()
        # ---- PasteFace / CopyFace (Phase 63b, VB6 oracle ora63h)

        class FakeHost:
            info = {"com": True, "progid": "X.Connect"}
            controls = []

            def control_added(self, c):
                self.controls.append(c)

            def control_clicked(self, c):
                pass
        vbe.host = FakeHost()
        b = vbe.get_commandbars().call_item("Add-Ins").get_controls().call_add(1)
        assert b.call_copyface() == ""          # (no picture: the helper makes the blank COLOR_BTNFACE one)
        img = QImage(16, 16, QImage.Format.Format_RGB32)
        img.fill(QColor(220, 30, 30))
        img.setPixelColor(0, 15, QColor(255, 0, 255))
        ba = QByteArray()
        buf = QBuffer(ba)
        buf.open(QIODevice.OpenModeFlag.WriteOnly)
        img.save(buf, "BMP")
        b.call_pasteface(bytes(ba).hex())
        face = b.a.icon().pixmap(16, 16).toImage()
        assert face.pixelColor(0, 15) == QColor(255, 0, 255) and face.pixelColor(0, 15).alpha() == 255, \
            "VB6 shows the bitmap opaque (no colour key)"
        back = QImage.fromData(bytes.fromhex(b.call_copyface()), "BMP")
        assert back.pixelColor(0, 15) == QColor(255, 0, 255) and back.pixelColor(3, 3) == QColor(220, 30, 30)
        try:
            b.call_pasteface("")
            raise AssertionError("PasteFace of nothing worked")
        except vbide.AddInError as e:
            assert e.number == -2147467259, e.number
        std = vbe.get_commandbars().call_item("Standard").get_controls().items()
        assert std[0].get_caption() == "Add Project" and std[0].typename() == "CommandBarPopup"
        assert std[1].get_caption() == "Insert Object"
        try:
            std[0].call_copyface()
            raise AssertionError("CopyFace of a popup worked")
        except vbide.AddInError as e:
            assert e.number == 438
        vbe.host = None
        # ---- a tool window's place by its GuidPosition
        w.S["addin_toolwindows"] = {}
        dock = QDockWidget("T", w)
        dock.setObjectName("t63b_dock")
        vbide.restore_tool_place(w, dock, "{63B0}", 240, 200)
        assert dock.isFloating() and (dock.width(), dock.height()) == (256, 234), (dock.width(), dock.height())
        dock.show()
        dock.setGeometry(300, 200, 280, 250)
        app.processEvents()
        vbide.save_tool_place(w, dock)
        assert w.S["addin_toolwindows"]["{63B0}"]["floating"] is True
        saved = w.S["addin_toolwindows"]["{63B0}"]["geom"]
        dock2 = QDockWidget("T", w)
        dock2.setObjectName("t63b_dock2")
        vbide.restore_tool_place(w, dock2, "{63B0}", 240, 200)
        g2 = dock2.geometry()
        assert dock2.isFloating() and [g2.x(), g2.y(), g2.width(), g2.height()] == saved, \
            ([g2.x(), g2.y(), g2.width(), g2.height()], saved)
        dock2.setFloating(False)
        w.addDockWidget(Qt.DockWidgetArea.LeftDockWidgetArea, dock2)
        dock2.show()
        app.processEvents()
        vbide.save_tool_place(w, dock2)
        p = w.S["addin_toolwindows"]["{63B0}"]
        assert p["floating"] is False and p["area"] == 1, p
        dock3 = QDockWidget("T", w)
        dock3.setObjectName("t63b_dock3")
        vbide.restore_tool_place(w, dock3, "{63B0}")
        assert not dock3.isFloating() and w.dockWidgetArea(dock3) == Qt.DockWidgetArea.LeftDockWidgetArea
        for x in (dock, dock2, dock3):
            w.removeDockWidget(x)
        # ---- VBBuildEvents as VB6 gives them (oracle log-s7-vb6.txt)
        ev = vbe.get_events().get_vbbuildevents()
        assert ev.typename() == "VBBuildEvents"
        fired = []
        orig = AH.fire_all
        AH.fire_all = lambda main, tn, name, proj, *a, **k: fired.append((tn, name) + a)
        try:
            for st in ("compiling", "running", "break", "running", "design", "running", "design"):
                w.runner.state_changed.emit(st)
                w.runner.state = st
            AH.make_begin(w)
        finally:
            AH.fire_all = orig
        assert fired == [("VBBuildEvents", "EnterRunMode"), ("VBBuildEvents", "EnterDesignMode"),
                         ("VBBuildEvents", "EnterRunMode"), ("VBBuildEvents", "EnterDesignMode"),
                         ("VBBuildEvents", "BeginCompile", vbide.NOTHING)], fired
    finally:
        done(w)


def t_comaddin63bw(d):
    """Phase 63b, the Windows IDE with the oracle add-ins of tests/ide/comaddin63b made by VB6 on the VM and registered
    (LbOra63E / LbOra63F in the registry, LbOra63G - a VB4-style add-in - in VBADDIN.INI, LbOra63H; VB6's Wizard Manager
    and T-SQL Debugger when they are there), loaded on startup with P63E.vbp in ONE lbaddinhost.exe as VB6 has them in
    its process: F uses E's AddIn.Object and E F's; E's CodeModule tests (member attributes), VBE.AddInMenu (438),
    VBBuildEvents through Events2, the tool window (hidden until shown, floating the first time, of its document's size);
    G connected by ConnectAddIn before VB6's question (answered No here), its menu line clicked (AfterClick); H's pictures
    by PasteFace / CopyFace; the faces of the Wizard Manager and the T-SQL Debugger coloured; the IDE closed (G's
    DisconnectAddIn not called). The logs as VB6 wrote them (VB6 oracle DEV-63b: comaddin63b/log-vb6.txt,
    logh-vb6.txt; Left / Top of the tool window and G's cookie not compared); Linux: skipped"""
    if os.name != "nt":
        print("    (not Windows: skipped)")
        return
    import re
    from lbstudio import comaddins, addinhost as AH
    log, logh = r"C:\p63b\log.txt", r"C:\p63b\logh.txt"
    ini = comaddins.vbaddin_ini()
    ini_text = open(ini, encoding="mbcs").read() if os.path.exists(ini) else None
    if ini_text is not None and "lbora63g.connector" not in ini_text.lower():
        with open(ini, "w", encoding="mbcs", newline="\r\n") as f:
            f.write(ini_text.rstrip("\r\n").replace("\r\n", "\n") + "\nLbOra63G.Connector=1\n")
    try:
        want = ["lbora63e.connect", "lbora63f.connect", "lbora63g.connector", "lbora63h.connect", "wizman6.connect",
                "vbsdiaddin.connect"]
        lst = [a for a in comaddins.available(include_native=True) if a["progid"].lower() in want]
        have = {a["progid"].lower() for a in lst if a.get("dll") and os.path.exists(a["dll"])}
        if not {"lbora63e.connect", "lbora63f.connect", "lbora63g.connector", "lbora63h.connect"} <= have:
            print("    (the oracle add-ins LbOra63E-H are not registered here: skipped)", have)
            return
        for f in (log, logh, r"C:\p63b\nocode.txt"):
            if os.path.exists(f):
                os.remove(f)
        os.environ["LBADDINHOST_DIALOGS"] = "close"
        pd = os.path.join(d, "proj63e")
        shutil.copytree(os.path.join(HERE, "comaddin63b", "proj63e"), pd)
        os.makedirs(os.path.join(pd, "out"), exist_ok=True)
        if os.path.isdir(r"C:\p63b\proj63e\out"):                     # (E saves ClassB there)
            pass
        else:
            os.makedirs(r"C:\p63b\proj63e\out", exist_ok=True)
        orig_q = AH.vb4_question
        AH.vb4_question = lambda main, info: "no"       # (VB6's question for G: No)
        w = MainWindow()
        try:
            places = dict(w.S["addin_toolwindows"] or {})
            places.pop("{6C62A63A-0063-4C42-B0E0-0000000063B0}", None)   # (the first time: VB6's default place)
            w.S["addin_toolwindows"] = places
            w._com_addins = [dict(a, startup=True, cmdline=False) for a in lst]
            w.open_project(os.path.join(pd, "P63E.vbp"))
            w.show()

            def pump(sec=0.3):
                t = time.time()
                while time.time() - t < sec:
                    app.processEvents()
                    time.sleep(0.01)
            pump(2.0)
            assert not w.addin_errors, w.addin_errors
            helpers = {id(h.helper) for h in AH.hosts(w) if h.helper is not None}
            assert len(helpers) == 1, "the add-ins of one bitness in one lbaddinhost.exe"
            g = AH.loaded_host(w, "LbOra63G.Connector")
            assert g is not None and g.vb4 and AH.loaded_host(w, "LbOra63G.Connector", managed=True) is None
            line = next(a for a in w.m_addins.actions() if a.text().replace("&", "") == "LbOra63G Item")
            line.trigger()                      # (Add-Ins > LbOra63G Item: AfterClick)
            pump(1.0)
            faces = {a.text().replace("&", ""): a.icon().pixmap(16, 16).toImage() for a in w.m_addins.actions()}
            if "vbsdiaddin.connect" in have:    # (its silver background shown, its yellow flash - VB6's look)
                im = faces["T-SQL Debugger..."]
                assert im.pixelColor(1, 1).name() == "#c0c0c0" and \
                    any(im.pixelColor(x, y).name() == "#ffff00" for x in range(16) for y in range(16)), "T-SQL face"
            if "wizman6.connect" in have:
                im = faces["Wizard Manager..."]
                assert len({im.pixel(x, y) for x in range(16) for y in range(16)}) > 8, "Wizard Manager face"
            w.confirm_discard = lambda *a_, **k: True
            w.close()
            pump(1.5)
        finally:
            AH.vb4_question = orig_q
            os.environ.pop("LBADDINHOST_DIALOGS", None)

        def norm(t):
            t = t.replace("\r\n", "\n")
            t = re.sub(r"(toolwin (?:shown|at shutdown) Visible=True) Left=-?\d+ Top=-?\d+", r"\1", t)
            return re.sub(r"G ConnectEvents=\d+", "G ConnectEvents=n", t)
        for mine, exp in ((log, "log-vb6.txt"), (logh, "logh-vb6.txt")):
            ours = norm(open(mine, "rb").read().decode("cp1252"))
            vb6 = norm(open(os.path.join(HERE, "comaddin63b", exp), "rb").read().decode("cp1252"))
            if ours.rstrip("\n") != vb6.rstrip("\n"):
                import difflib
                raise AssertionError(exp + "\n" + "".join(difflib.unified_diff(vb6.splitlines(True), ours.splitlines(True),
                                                                              "vb6", "ours")))
        assert "lbora63g.connector=0" in open(ini, encoding="mbcs").read().lower().replace(" ", ""), \
            "VB6 writes a VB4 add-in's line 0 when it closes"
    finally:
        if ini_text is not None:
            with open(ini, "w", encoding="mbcs", newline="") as f:
                f.write(ini_text)


def t_codewin63c(d):
    """Phase 63c (every system): the code window hides the members' Attribute lines as VB6's does (the module's text,
    the file, keep them) and maps its lines to the file's for the compiler, the debugger, breakpoints, bookmarks, a
    code pane; an edit moves them as VB6's code window does (VB6 oracle DEV-63c cw1, codewin63c/vb6/ClassC*.cls): a
    line added, a procedure cut and pasted (they go), a header renamed and renamed back (kept), a header's scope
    changed (kept), a procedure deleted and brought back by Undo (they go), a Property Get deleted (under its Let),
    Procedure Attributes (Undo does not take it back), a procedure dragged (they go), cut and pasted in place (they
    go), a header renamed (they follow the new name); Tools > Options shows them again"""
    from lbstudio import vbide, attrlines
    pd = os.path.join(d, "cw")
    shutil.copytree(os.path.join(HERE, "codewin63c", "proj"), pd)
    w = MainWindow()
    w.show()
    try:
        assert w.open_project(os.path.join(pd, "P63CW.vbp"))
        p = w.project

        def cwin(n):
            m = p.module(f"ClassC{n}")
            cw = w.open_code(m)
            app.processEvents()
            return m, cw, cw.editor

        def ev():
            for _ in range(3):
                app.processEvents()

        def sel_lines(ed, a, b):                # VB6: from the start of line a, Shift+Down to the start of line b
            ed.set_sel(ed.line_start(a), ed.line_start(b))
            ev()

        def key(ed, msg):
            ed.SendScintilla(msg)
            ev()

        def goto(ed, pos):
            ed.goto_pos(pos)
            ev()

        def typed(ed, text):
            ed.replaceSelectedText(text)
            ev()

        # the window: no Attribute line; the module's text and the line map
        m1, cw, ed = cwin(1)
        assert "Attribute" not in ed.text() and ed.lines() == 18, (ed.lines(), ed.text())
        assert ed.text(4).startswith("Public Function Foo") and "Attribute Foo.VB_Description" in cw.text()
        assert cw.full_line(4) == 6 and cw.shown_line(7) == 4 and cw.full_line(9) == 14, cw.groups()
        assert w.shown_code(m1) == ed.text() and "Attribute" in m1.code_text()
        # C1: a line added at the end (VB6: Ctrl+End - its code window has an empty line after the last one -, Enter, a
        # comment; here the window ends with the last line: Enter twice)
        goto(ed, ed.length())
        key(ed, S.SCI_NEWLINE)
        key(ed, S.SCI_NEWLINE)
        typed(ed, "' c1")
        # C2: Bar cut and pasted at the end
        m, cw2, ed = cwin(2)
        sel_lines(ed, 8, 12)
        key(ed, S.SCI_CUT)
        goto(ed, ed.length())
        key(ed, S.SCI_NEWLINE)                  # (VB6's empty line at the end)
        key(ed, S.SCI_PASTE)
        assert "Bar" not in "".join(a for v in cw2.groups().values() for a in v)
        # C3: Bar renamed Baz (the caret leaves the line), then Bar again
        m, cw3, ed = cwin(3)
        goto(ed, ed.line_end(8) - 2)
        key(ed, S.SCI_DELETEBACK)
        typed(ed, "z")
        key(ed, S.SCI_LINEDOWN)
        assert "Attribute Baz.VB_Description" in cw3.text(), cw3.text()
        key(ed, S.SCI_LINEUP)
        goto(ed, ed.line_end(8) - 2)
        key(ed, S.SCI_DELETEBACK)
        typed(ed, "r")
        key(ed, S.SCI_LINEDOWN)
        # C4: Public Function Foo -> Friend Function Foo
        m, cw4, ed = cwin(4)
        ed.set_sel(ed.line_start(4), ed.line_start(4) + 7)
        typed(ed, "Friend ")
        key(ed, S.SCI_LINEDOWN)
        # C5: Bar deleted, then Undo
        m, cw5, ed = cwin(5)
        sel_lines(ed, 8, 12)
        key(ed, S.SCI_CLEAR)
        ed.undo()
        ev()
        assert ed.text(8).startswith("Public Sub Bar") and "Attribute Bar" not in cw5.text()
        # C6: Property Get Caption deleted - its attributes go under the Let (VB6 re-test: vb6/ClassC6-delget.cls is VB6's
        # file of that edit, made on another copy of the class); then Undo: the Get comes back without them (cw1: VB6's
        # Undo of that deletion - vb6/ClassC6.cls)
        m6, cw6, ed = cwin(6)
        sel_lines(ed, 12, 16)
        key(ed, S.SCI_CLEAR)
        want = open(os.path.join(HERE, "codewin63c", "vb6", "ClassC6-delget.cls"), newline="").read()
        assert cw6.text().replace("\r\n", "\n").rstrip() == \
            "Option Explicit" + want.replace("\r\n", "\n").split("Option Explicit", 1)[1].rstrip(), cw6.text()
        ed.undo()
        ev()
        # C7: Procedure Attributes (Undo does not take it back)
        m7, cw7, ed = cwin(7)
        goto(ed, ed.line_start(5))
        dlg = w.procedure_attributes_dialog(cw7)
        assert dlg.cur == "Foo"
        dlg.desc.setPlainText("new desc")
        dlg._ok()
        ed.undo()
        ev()
        assert 'Attribute Foo.VB_Description = "new desc"' in cw7.text() and m7.dirty
        dlg = w.procedure_attributes_dialog(cw7)
        dlg.desc.setPlainText("third")
        dlg._ok()
        # C8: Bar dragged to the end (Scintilla's drag and drop: the selection deleted, then the text inserted)
        m, cw8, ed = cwin(8)
        sel_lines(ed, 8, 12)
        text = ed.sel_text()
        ed.SendScintilla(S.SCI_BEGINUNDOACTION)
        ed.replace_range(ed.line_start(8), ed.line_start(12), "")
        ed.replace_range(ed.length(), ed.length(), "\r\n" + text)
        ed.SendScintilla(S.SCI_ENDUNDOACTION)
        ev()
        # C9: Bar cut and pasted in its place
        m, cw9, ed = cwin(9)
        sel_lines(ed, 8, 12)
        key(ed, S.SCI_CUT)
        key(ed, S.SCI_PASTE)
        # C10: Bar renamed Baz
        m, cw10, ed = cwin(10)
        goto(ed, ed.line_end(8) - 2)
        key(ed, S.SCI_DELETEBACK)
        typed(ed, "z")
        key(ed, S.SCI_LINEDOWN)
        assert w.save_project()
        bad = []
        for n in range(1, 11):
            got = open(os.path.join(pd, f"ClassC{n}.cls"), newline="").read()
            want = open(os.path.join(HERE, "codewin63c", "vb6", f"ClassC{n}.cls"), newline="").read()
            # (VB6 keeps an empty line more at the end after a paste on its last line - C2, C8: not compared)
            if got.rstrip("\r\n") != want.rstrip("\r\n"):
                bad.append((n, got, want))
        assert not bad, [(n, g[len(g) // 2:]) for n, g, _ in bad]
        # the line map: breakpoints (the program gets the file's line), bookmarks, compile errors, a code pane
        m, cw, ed = cwin(1)
        goto(ed, ed.line_start(9))              # "    Count = Count + 1"
        w.toggle_breakpoint()
        fl = 14 + 1 + m.code_offset()
        assert ("ClassC1", fl) in w.breakpoint_list() and w._editor_line(m, fl) == 9, w.breakpoint_list()
        assert w._editor_line(m, fl - 1) == 8 and w._editor_line(m, fl - 2) == 8     # (Bar's attribute lines: its header)
        w.toggle_code_bookmark()
        assert w._bookmarks(m) == [9] and w._code_lines(m)[9] == "    Count = Count + 1"
        goto(ed, 0)
        w.on_compile_error(m.rel, fl, 5, "Variable not defined")
        assert ed.line_from_pos(ed.pos()) == 9 and "(10, 5)" in w.output.toPlainText(), w.output.toPlainText()[-300:]
        vbe = vbide.VBE(w)
        pane = vbe.wrap(vbide.CodePane, m)
        pane.call_setselection(10, 5, 10, 10)
        assert ed.getSelection() == (9, 4, 9, 9), ed.getSelection()
        s = pane.call_getselection(0, 0, 0, 0).back
        assert (s[0], s[1], s[2], s[3]) == (10, 5, 10, 10), s
        assert vbe.wrap(vbide.CodeModule, m).get_lines(10, 1) == "    Count = Count + 1"
        # Add Procedure: the caret in the new procedure (the window's line)
        assert w.apply_add_procedure(cw, "NewOne", "Sub", "Public", False) is None
        ln = ed.line_from_pos(ed.pos())
        assert "Sub NewOne" in ed.text(ln - 1) + ed.text(ln), (ln, ed.text())
        # Tools > Options > Show member Attribute lines: the window shows them, the marks stay on their lines
        w.S["code_show_attributes"] = True
        w.apply_show_attributes()
        assert "Attribute Foo.VB_Description" in ed.text() and w._breakpoints(m) == {14} and \
            ed.text(14).strip() == "Count = Count + 1", (w._breakpoints(m), ed.text())
        assert ("ClassC1", fl) in w.breakpoint_list()
        w.S["code_show_attributes"] = False
        w.apply_show_attributes()
        assert "Attribute" not in ed.text() and w._breakpoints(m) == {9} and w._bookmarks(m) == [9]
        w.clear_breakpoints()
        # the debugger: a breakpoint after a member with attributes, F8 - the yellow line on the window's lines
        mod = p.module("Module1")
        mcw = w.open_code(mod)
        w._set_code_text(mcw, "Option Explicit\n\nPublic Function Twice(ByVal n As Long) As Long\n"
                              "Attribute Twice.VB_Description = \"twice\"\n    Twice = n * 2\nEnd Function\n\n"
                              "Sub Main()\n    Dim x As Long\n    x = Twice(2)\n    Debug.Print x\nEnd Sub\n")
        med = mcw.editor
        assert med.text(7).strip() == "Dim x As Long" and "Attribute" not in med.text(), med.text()
        goto(med, med.line_start(8))
        w.toggle_breakpoint()
        assert w.save_project()
        assert "Attribute Twice.VB_Description" in open(os.path.join(pd, "Module1.bas")).read()
        breaks = []
        w.runner.broke.connect(lambda mo, ln, why, det: breaks.append((mo, ln, why)))
        w.run_start()
        t0 = time.time()
        while time.time() - t0 < 90 and not (breaks and w.runner.state == "break"):
            app.processEvents()
            time.sleep(0.02)
        assert breaks and breaks[0][1] == 9 + 1 + mod.code_offset() and w.break_at == (mod, 8), (breaks, w.break_at,
                                                                                                  w.output.toPlainText())
        n0 = len(breaks)
        w.debug_step("step")
        t0 = time.time()
        while time.time() - t0 < 60 and not (len(breaks) > n0 and w.runner.state == "break"):
            app.processEvents()
            time.sleep(0.02)
        assert w.break_at == (mod, 3) and breaks[-1][1] == 4 + 1 + mod.code_offset(), (breaks, w.break_at)   # (in Twice)
        w.run_end()
        wait(w)
    finally:
        done(w)


def t_vb4tpl63c(d):
    """Phase 63c (every system): what VB6 gives a VB4-style add-in (VB6 oracle DEV-63c ora63j, vb4tpl63c/logj-vb6.txt):
    VB4's FileControl events, each after its VB5/6 twin (the IDE's flows: a project loaded at startup, Add File, Remove,
    Save, Save As, a project saved, New Project, Open Project, the IDE closing - the same events and arguments as VB6's
    log, by the object the add-in gave ConnectEvents); ProjectTemplate (Components from 0, FileNames from 0,
    SelectedComponents, ActiveForm), FormTemplate / ControlTemplates / ControlTemplate / SelectedControlTemplates
    (from 0, menus too, VB6's order of the properties), ControlTemplates.Add in the middle of the form, AddMenuTemplate,
    AddFormTemplate, InsertFile"""
    from lbstudio import vbide, addinhost as AH
    pd = os.path.join(d, "proj63j")
    shutil.copytree(os.path.join(HERE, "vb4tpl63c", "proj63j"), pd)
    sig = {"AfterAddFile": "S", "AfterChangeFileName": "ISS", "AfterCloseFile": "A", "AfterWriteFile": "SI",
           "AfterRemoveFile": "S", "BeforeLoadFile": "A", "DoGetAddFileName": "AB", "DoGetNewFileName": "ISSB",
           "DoGetOpenProjectName": "SB", "RequestChangeFileName": "ISSB", "RequestWriteFile": "SB",
           "AfterNewProject": "S"}

    def fo(s):
        return str(s).replace("\\", "/").rsplit("/", 1)[-1]

    def vv(t, v):                               # (as the oracle's VV writes it)
        if t == "A":
            return f"String()(0..{len(v) - 1}) " + " ".join(f"[{fo(x)}]" for x in v)
        return {"S": "String:" + fo(v), "I": f"Integer:{v}", "B": "Boolean:" + ("True" if v else "False")}[t]

    class FakeVB4:                              # (a VB4-style add-in: lbaddinhost.exe calls its methods by name)
        vb4 = True
        info = {"com": True, "progid": "LbOra63J.Connector"}

        def __init__(self, main):
            self.main = main
            self.vbe = vbide.VBE(main, self)
            self.log = []
            self.fc = None

        def running(self):
            return True

        def fire_event(self, src, name, *args):
            assert src is self.vbe.wrap(vbide.FileControl, self.main)
            self.log.append(("J " + name + " " + " ".join(vv(t, a) for t, a in zip(sig[name], args))).rstrip())
            return list(args)

    w = MainWindow()
    w.show()
    try:
        assert w.open_project(os.path.join(pd, "P63J.vbp"))
        h = FakeVB4(w)
        w.addin_hosts = {"lbora63j.connector": h}
        AH.install_file_hook(w)
        h.snap = AH.Snap()                      # (connected at startup: the project of the command line after it)
        AH.startup_update(h)
        vbe = h.vbe
        ap = vbe.wrap(vbide.Application, w)
        p = w.project
        pt = ap.get_activeproject()
        # ---- ProjectTemplate (the oracle's AfterClick: the designer of Form1 in front, Command1 selected)
        f1 = p.module("Form1")
        dz = w.open_designer(f1)
        dz.select_control(next(c for c in f1.sf.root.children if c.name == "Command1"))
        app.processEvents()
        w.select_in_tree(f1)                    # (VB6: the Project Explorer on Form1, its designer opened from there)
        cs = pt.get_components()
        assert cs.get_count() == 3 and cs.get_parent() is pt
        c0 = cs.call_item(0)
        assert c0.typename() == "Component" and c0.get_name() == "Form1" and c0.get_filecount() == 1
        assert fo(c0.get_filenames(0)) == "Form1.frm" and c0.get_isdirty() is False and c0.get_iconstate() == 0
        assert [cs.call_item(i).get_name() for i in range(3)] == ["Form1", "Module1", "Class1"]
        for bad in (lambda: cs.call_item(3), lambda: c0.get_filenames(1)):
            try:
                bad()
                raise AssertionError("no error")
            except vbide.AddInError:
                pass
        assert cs.call_item("Module1").get_name() == "Module1"
        sc = pt.get_selectedcomponents()
        assert sc.get_count() == 1 and sc.call_item(0).get_name() == "Form1" and sc.call_item(1).get_name() == "Form1", \
            (sc.items(), w.selected_module(), vbe.get_selectedvbcomponent())
        af = pt.get_activeform()
        assert af.typename() == "FormTemplate" and af.get_parent().typename() == "VBProject", af
        fp = af.get_properties()
        assert fp.get_count() == 51 and [fp.call_item(i).get_name() for i in range(7)] == \
            ["Name", "Caption", "BackColor", "ForeColor", "Left", "Top", "Width"], [fp.call_item(i).get_name() for i in range(7)]
        assert fp.call_item("Name").get_value() == "Form1" and fp.call_item("Caption").get_value() == "Form1"
        cts = af.get_controltemplates()
        assert cts.get_count() == 4 and cts.get_parent() is af
        kids = [cts.call_item(i) for i in range(4)]
        assert [k.get_classname() for k in kids] == ["VB.CommandButton", "VB.Label", "VB.Menu", "VB.Menu"]
        assert [k.get_properties().call_item("Name").get_value() for k in kids] == ["Command1", "Label1", "mnuFile", "mnuOpen"]
        assert kids[0].get_container() is af and kids[3].get_container() is kids[2]
        order = {0: (33, ["Name", "Caption", "Index", "BackColor", "Left", "Top", "Width"]),
                 1: (37, ["Name", "Caption", "Index", "BackColor", "ForeColor", "Left", "Top"]),
                 2: (11, ["Name", "Index", "Visible", "Caption", "Checked", "Enabled", "Shortcut"])}
        for i, (n, names) in order.items():
            ps = kids[i].get_properties()
            got = [ps.call_item(k).get_name() for k in range(7)]
            assert ps.get_count() == n and got == names, (i, ps.get_count(), got)
        assert kids[0].get_properties().call_item("Left").get_value() == 600
        assert cts.call_item("Command1") is kids[0]
        try:
            cts.call_item(4)
            raise AssertionError("Item(4)")
        except vbide.AddInError as e:
            assert e.number == 9
        sel = af.get_selectedcontroltemplates()
        assert sel.get_count() == 1 and sel.call_item(0) is kids[0]
        ct = cts.call_add("VB.CommandButton")
        cp = ct.get_properties()
        assert cp.call_item("Name").get_value() == "Command2" and cp.call_item("Left").get_value() == 1740 and \
            cp.call_item("Top").get_value() == 1350, (cp.call_item("Left").get_value(), cp.call_item("Top").get_value())
        mt = af.call_addmenutemplate("mnuJ", vbide.NOTHING)
        assert mt.get_classname() == "VB.Menu" and mt.get_properties().call_item("Name").get_value() == "mnuJ"
        k0 = cts.call_item("Command1")
        k0.get_properties().call_item("Caption").let_value("Changed")
        k0.get_properties().call_item("Left").let_value(720)
        assert k0.get_properties().call_item("Caption").get_value() == "Changed" and \
            k0.get_properties().call_item("Left").get_value() == 720
        assert cts.call_add("VB.TextBox").get_properties().call_item("Name").get_value() == "Text1"
        assert cts.call_add("CommandButton").get_classname() == "VB.CommandButton"
        try:
            cts.call_add("VB.NoSuch")
            raise AssertionError("VB.NoSuch added")
        except vbide.AddInError as e:
            assert e.number == 363
        assert cts.get_count() == 8, cts.get_count()
        af.call_insertfile(os.path.join(pd, "Ins.txt"))
        assert "Public Sub FromIns()" in w.code_windows[f1].widget().text() if f1 in w.code_windows else \
            "Public Sub FromIns()" in f1.code_text()
        nf = pt.call_addformtemplate()
        assert nf.typename() == "FormTemplate" and nf.get_parent() is pt and \
            nf.get_properties().call_item("Name").get_value() == "Form2"
        assert nf.get_controltemplates().get_count() == 0 and nf.get_selectedcontroltemplates().get_count() == 0
        try:
            nf.get_controltemplates().call_item("Command1")
            raise AssertionError("Command1 on Form2")
        except vbide.AddInError as e:
            assert e.number == 340
        try:
            pt.call_readproperty("LbOra63J", "Key")
            raise AssertionError("ReadProperty of nothing")
        except vbide.AddInError:
            pass
        pt.call_writeproperty("LbOra63J", "Key", "J1")
        assert pt.call_readproperty("LbOra63J", "Key") == "J1"
        cs.call_item("Module1").call_insertfile(os.path.join(pd, "Ins.txt"))
        assert pt.get_isdirty() and pt.get_components().get_count() == 4
        # ---- the FileControl events of the IDE's flows (VB6's log, the same steps)
        QFileDialog.getOpenFileName = lambda *a, **k: (os.path.join(pd, "Extra.bas"), "")
        w.add_file()
        w.select_in_tree(p.module("Extra"))
        w.remove_module()
        w.select_in_tree(f1)
        w.save_file()
        saves(os.path.join(pd, "Form1b.frm"))
        w.save_file_as()
        saves(os.path.join(pd, "Form2.frm"))
        w.save_project()
        w.new_project("Exe")
        QFileDialog.getOpenFileName = lambda *a, **k: (os.path.join(pd, "P63J.vbp"), "")
        w.open_project_dialog()
        AH.close_events(w)
        want = [ln for ln in open(os.path.join(HERE, "vb4tpl63c", "logj-vb6.txt")).read().splitlines()
                if ln.startswith("J ") and ln.split()[1] in sig]
        assert h.log == want, "\n".join(f"{'==' if a == b else '!='} {a!r:90} {b!r}" for a, b in
                                        __import__("itertools").zip_longest(h.log, want))
    finally:
        w.addin_hosts = {}
        done(w)


def t_dispid63c(d):
    """Phase 63c (every system): Member.StandardMethod as VB6 gives it (VB6 oracle DEV-63b ora63i: dispid63c/logi-vb6.txt,
    Class2i-vb6.cls): the automatic numbers of the procedures and properties together in their order (a member with a
    Procedure ID takes none), and lazily - a StandardMethod set to -1 reads -1 and the others keep their numbers until
    the next attribute write of the module (Caption -1, then UIDefault: Caption &H68030000, Item &H60030001)"""
    from lbstudio import vbide
    pd = os.path.join(d, "proj63d")
    shutil.copytree(os.path.join(HERE, "comaddin63", "proj63d"), pd)
    w = MainWindow()
    try:
        assert w.open_project(os.path.join(pd, "P63D.vbp"))
        vbe = vbide.VBE(w)
        c = next(vbe.wrap(vbide.VBComponent, m) for m in w.project.modules if m.name == "Class2")
        out = []

        def show(tag):
            m = c.get_codemodule().get_members().call_item("Caption")
            out.append(f"I {tag} Caption HelpContextID={m.get_helpcontextid()} Description={m.get_description()} "
                       f"StandardMethod={m.get_standardmethod()} UIDefault={m.get_uidefault()} "
                       f"PropertyPage={m.get_propertypage()}")
            m = c.get_codemodule().get_members().call_item("Item")
            out.append(f"I {tag} Item HelpContextID={m.get_helpcontextid()} StandardMethod={m.get_standardmethod()}")
        mm = c.get_codemodule().get_members().call_item("Caption")
        show("start")
        mm.let_description("New caption")
        show("after Description")
        mm.let_standardmethod(-1)
        show("after StandardMethod -1")
        mm.let_uidefault(False)
        show("after UIDefault False")
        mm.let_propertypage("Page1")
        show("after PropertyPage")
        c.get_codemodule().get_members().call_item("Item").let_helpcontextid(8)
        show("after Item HelpContextID 8")
        c.get_codemodule().get_members().call_item("Item").let_standardmethod(0)
        show("after Item StandardMethod 0")
        c.get_codemodule().get_members().call_item("Item").let_standardmethod(-1)
        show("after Item StandardMethod -1")
        os.makedirs(os.path.join(pd, "out"), exist_ok=True)
        c.call_saveas(os.path.join(pd, "out", "Class2.cls"))
        out.append("I end err=0")
        want = open(os.path.join(HERE, "dispid63c", "logi-vb6.txt")).read().replace("\r\n", "\n").splitlines()
        assert out == want, "\n".join(f"{'==' if a == b else '!='} {a}\n   {b}" for a, b in zip(out, want))
        got = open(os.path.join(pd, "out", "Class2.cls"), newline="").read()
        vb6 = open(os.path.join(HERE, "dispid63c", "Class2i-vb6.cls"), newline="").read()
        assert got.replace("\r\n", "\n").split("Option Explicit", 1)[1] == vb6.replace("\r\n", "\n").split(
            "Option Explicit", 1)[1], got
    finally:
        done(w)


def t_vb4ev63cw(d):
    """Phase 63c, the Windows IDE with the oracle add-in LbOra63J made by VB6 on the VM and registered (Connector: a
    VB4-style add-in in VBADDIN.INI; Connect: an IDTExtensibility2 add-in that logs VB5/6's FileControlEvents): the
    steps of VB6's session (VB6 oracle DEV-63c ora63j) - startup with P63J.vbp, the menu line of the Connector clicked
    with Form1's designer in front and Command1 selected (ProjectTemplate, FormTemplate, ControlTemplates ... explored
    and changed), Add File, Remove, Save, Save As, the project saved, New Project, Open Project, the IDE closed - and the
    log (C:\\p63c\\logj.txt) as VB6 wrote it (vb4tpl63c/logj-vb6.txt); Linux: skipped"""
    if os.name != "nt":
        print("    (not Windows: skipped)")
        return
    import difflib
    from lbstudio import comaddins, addinhost as AH
    log = r"C:\p63c\logj.txt"
    ini = comaddins.vbaddin_ini()
    ini_text = open(ini, encoding="mbcs").read() if os.path.exists(ini) else None
    if ini_text is not None and "lbora63j.connector" not in ini_text.lower():
        with open(ini, "w", encoding="mbcs", newline="\r\n") as f:
            f.write(ini_text.rstrip("\r\n").replace("\r\n", "\n") + "\nLbOra63J.Connector=1\n")
    try:
        want = ["lbora63j.connect", "lbora63j.connector"]
        lst = [a for a in comaddins.available(include_native=True) if a["progid"].lower() in want]
        have = {a["progid"].lower() for a in lst if a.get("dll") and os.path.exists(a["dll"])}
        if set(want) - have:
            print("    (the oracle add-in LbOra63J is not registered here: skipped)", have)
            return
        pd = r"C:\p63c\proj63j"                 # (the add-in's InsertFile uses C:\p63c\proj63j\Ins.txt)

        def unlock(func, path, _exc):           # (a read-only or hidden file left there: MSSCCPRJ.SCC ...)
            import stat
            os.chmod(path, stat.S_IWRITE)
            func(path)
        if os.path.isdir(pd):
            shutil.rmtree(pd, onerror=unlock)
        shutil.copytree(os.path.join(HERE, "vb4tpl63c", "proj63j"), pd)
        if os.path.exists(log):
            os.remove(log)
        os.environ["LBADDINHOST_DIALOGS"] = "close"
        orig_q = AH.vb4_question
        AH.vb4_question = lambda main, info: "no"
        # the Connect first, as VB6 (its OnConnection before the Connector's ConnectAddIn)
        lst.sort(key=lambda a: a["progid"].lower() != "lbora63j.connect")
        w = MainWindow()

        def pump(sec=0.3):
            t = time.time()
            while time.time() - t < sec:
                app.processEvents()
                time.sleep(0.01)
        try:
            w._com_addins = [dict(a, startup=True, cmdline=False) for a in lst]
            w.open_project(os.path.join(pd, "P63J.vbp"))
            w.show()
            pump(2.0)
            assert not w.addin_errors, w.addin_errors
            p = w.project
            f1 = p.module("Form1")
            dz = w.open_designer(f1)
            dz.select_control(next(c for c in f1.sf.root.children if c.name == "Command1"))
            w.select_in_tree(f1)
            pump(0.5)
            line = next(a for a in w.m_addins.actions() if a.text().replace("&", "") == "LbOra63J Templates")
            line.trigger()
            pump(2.0)
            QFileDialog.getOpenFileName = lambda *a, **k: (os.path.join(pd, "Extra.bas"), "")
            w.add_file()
            pump(0.5)
            w.select_in_tree(p.module("Extra"))
            w.remove_module()
            pump(0.5)
            w.select_in_tree(f1)
            w.save_file()
            saves(os.path.join(pd, "Form1b.frm"))
            w.save_file_as()
            saves(os.path.join(pd, "Form2.frm"))
            w.save_project()
            pump(0.5)
            w.new_project("Exe")
            pump(0.5)
            QFileDialog.getOpenFileName = lambda *a, **k: (os.path.join(pd, "P63J.vbp"), "")
            w.open_project_dialog()
            pump(1.0)
            w.confirm_discard = lambda *a_, **k: True
            w.close()
            pump(1.5)
        finally:
            AH.vb4_question = orig_q
            os.environ.pop("LBADDINHOST_DIALOGS", None)
        import re

        def norm(t):                            # (the form's Left / Top in the designer: VB6 places the form 7 pixels in)
            return re.sub(r"(J   ActiveForm (?:Left|Top))=-?\d+", r"\1=n", t.replace("\r\n", "\n").rstrip("\n"))
        ours = norm(open(log, "rb").read().decode("cp1252"))
        vb6 = norm(open(os.path.join(HERE, "vb4tpl63c", "logj-vb6.txt"), "rb").read().decode("cp1252"))
        if ours != vb6:
            raise AssertionError("logj\n" + "".join(difflib.unified_diff(vb6.splitlines(True), ours.splitlines(True),
                                                                        "vb6", "ours")))
    finally:
        if ini_text is not None:
            with open(ini, "w", encoding="mbcs", newline="") as f:
                f.write(ini_text)


def t_cmdbars3p(d):
    """third-party add-ins test (24/12/2026; what runs on every system): VB6's Ids of the IDE's own commands and the
    FindControl of CommandBars / CommandBar (Recursive) as an add-in reads them (VB6 oracle DEV-ADDINS orak: Smart
    Indenter finds the Edit menu by 30003, its Outdent by 14, the Add-Ins menu by 30038); FaceId gives an add-in's
    command the picture of the IDE's command with that Id; ActiveWindow / ActiveCodePane while no MDI window has Qt's
    activation (a menu, an add-in's hot-key); InsertLines / ReplaceLine keep a label or a line number at column 1 and
    the indent after it, as VB6 (VB6 oracle DEV-ADDINS oral); a NULL BSTR (vbNullString) as VB6 takes it - Member.
    Description keeps its text, ReplaceLine / InsertLines refuse it -, CodeModule's errors and HelpContextID's type
    mismatch as VB6's (part 2, oracles oras / orat / orau); the code window scrolls with the mouse wheel (VB6 needed
    Microsoft's Mouse Wheel add-in for that)"""
    from PyQt6.QtCore import QPoint, QPointF, Qt
    from PyQt6.QtGui import QWheelEvent
    from lbstudio import vbide
    pd = os.path.join(d, "proj")
    shutil.copytree(os.path.join(HERE, "thirdparty", "proj"), pd)
    w = MainWindow()
    try:
        assert w.open_project(os.path.join(pd, "P3P.vbp"))
        vbe = vbide.VBE(w)
        cbs = vbe.get_commandbars()
        mb = cbs.get_activemenubar()
        cap = lambda c: c.get_caption().replace("&", "")            # noqa: E731
        for c in mb.get_controls().items():     # the menus of the menu bar: VB6's Ids
            k = vbide._caption_key(c.get_caption())
            if k in vbide.VB6_MENU_IDS:
                assert c.get_id() == vbide.VB6_MENU_IDS[k], (k, c.get_id())
        e = cbs.call_findcontrol(None, 30003)
        assert cap(e) == "Edit" and e.get_index() == 2 and e.get_parent().get_name() == "Menu Bar", cap(e)
        assert cap(mb.call_findcontrol(None, 30038)) == "Add-Ins"
        assert mb.call_findcontrol(None, 14) is vbide.NOTHING, "not recursive: only the menus themselves"
        o = mb.call_findcontrol(None, 14, None, None, True)
        assert cap(o) == "Outdent" and o.get_parent().get_name() == "Edit", cap(o)
        eb = e.get_commandbar()
        assert cap(eb.call_findcontrol(None, 14)) == "Outdent" and cap(eb.call_findcontrol(None, 15)) == "Indent"
        assert eb.call_findcontrol(None, 14).get_faceid() == 14 and o.get_builtin()
        assert cap(cbs.call_findcontrol(None, 14)) == "Outdent"
        # an add-in's popup after Outdent (Smart Indenter's way), its buttons with FaceIds
        pop = eb.get_controls().call_add(10, None, None, o.get_index() + 1, True)
        pop.let_caption("&Tidy")
        pop.let_tag("T3P")
        acts = [a for a in eb.w.actions() if not a.isSeparator()]
        assert acts[acts.index(o.a) + 1] is pop.a and pop.get_id() == 1 and not pop.get_builtin()
        assert cbs.call_findcontrol(None, None, "T3P") is pop
        assert cbs.call_findcontrol(None, None, "nosuch") is vbide.NOTHING
        b1 = pop.get_commandbar().get_controls().call_add(1)
        b1.let_faceid(128)                      # (Undo)
        assert b1.get_faceid() == 128 and not b1.a.icon().isNull() and b1.get_id() == 1
        b2 = pop.get_commandbar().get_controls().call_add(1)
        b2.let_faceid(2564)                     # (not one of VB6's commands: FACE_ALIAS - Indent's picture)
        assert not b2.a.icon().isNull()
        b3 = pop.get_commandbar().get_controls().call_add(1)
        b3.let_faceid(99999)
        assert b3.a.icon().isNull() and b3.get_faceid() == 99999
        # ActiveWindow / ActiveCodePane with no MDI window active (Qt): the window activated last
        m1 = w.project.module("Module1")
        w.open_code(m1)
        app.processEvents()
        w.mdi.setActiveSubWindow(None)
        app.processEvents()
        assert vbe.get_activewindow() is not vbide.NOTHING and vbe.get_activecodepane() is not vbide.NOTHING
        assert vbe.get_activecodepane().get_codemodule().get_parent().get_name() == "Module1"
        # Members(i) and For Each the other way round, CodeLocation in VB6's lines (VB6 oracle DEV-ADDINS oram)
        for mod, want in (("Module1", [("MAXN", 3), ("Main", 4), ("Total", 27)]),
                          ("Class1", [("mName", 2), ("Name", 3), ("Describe", 11)])):
            ms = vbe.wrap(vbide.CodeModule, w.project.module(mod)).get_members()
            got = [(ms.call_item(i).get_name(), ms.call_item(i).get_codelocation())
                   for i in range(1, ms.get_count() + 1)]
            assert got == want, got
            assert [x.get_name() for x in ms.enum_items()] == [n for n, _ in want][::-1]
            assert ms.call__enumitem(1).get_name() == want[-1][0]
        # labels and line numbers (VB6 oracle DEV-ADDINS oral: the lines as VB6 keeps them)
        cm = vbe.wrap(vbide.CodeModule, m1)
        n = cm.get_countoflines()
        src = ["Sub T1()", "    Lbl1:", "    Lbl2: x = 1", "    20 x = 2", "    30", "    x = Array(1, _", "    2, 3)",
               "    If x Then", "    Else: x = 3", "    End If", "    Beep: Beep", "  x = Array(1, _", "    Lbl3: 3)",
               "\tLbl4:", "    Lbl5 :", "    Resume: x = 4", "End Sub"]
        vb6 = ["Sub T1()", "Lbl1:", "Lbl2:     x = 1", "20     x = 2", "30", "    x = Array(1, _", "    2, 3)",
               "    If x Then", "    Else: x = 3", "    End If", "Beep:     Beep", "  x = Array(1, _", "    Lbl3: 3)",
               "Lbl4:", "Lbl5:", "    Resume: x = 4", "End Sub"]
        cm.call_insertlines(n + 1, "\r\n".join(src))
        got = [cm.get_lines(n + 1 + i, 1) for i in range(len(src))]
        assert got == vb6, got
        cm.call_replaceline(n + 2, "        Lbl1:")
        cm.call_replaceline(n + 4, "      20 x = 2")
        assert cm.get_lines(n + 2, 1) == "Lbl1:" and cm.get_lines(n + 4, 1) == "20       x = 2"
        cm.call_deletelines(n + 1, len(src))
        # a NULL BSTR (vbNullString) from an add-in - lbaddinhost.exe's "z" - and VB6's errors of CodeModule (VB6
        # oracles DEV-ADDINS oras, orat, orau; Smart Indenter's Undo Indenting lets one on a member's Description)
        nb = vbide.NULL_BSTR
        mn = vbe.wrap(vbide.CodeModule, w.project.module("Class1")).get_members().call_item("Name")
        assert mn.get_description() == "The name"
        mn.let_helpcontextid(9)
        mn.let_description(nb)                  # (the description stays, the Help Context ID goes)
        assert mn.get_description() == "The name" and mn.get_helpcontextid() == 0
        mn.let_standardmethod(-1)
        assert mn.get_standardmethod() == -1 and mn.get_description() == "The name"
        md = vbe.wrap(vbide.CodeModule, w.project.module("Class1")).get_members().call_item("Describe")
        md.let_helpcontextid("7")
        assert md.get_helpcontextid() == 7
        md.let_helpcontextid(True)
        assert md.get_helpcontextid() == -1
        for bad in ("abc", "", nb):
            try:
                md.let_helpcontextid(bad)
                raise AssertionError(("HelpContextID", bad))
            except vbide.AddInError as ex:
                assert ex.number == 13, ex.number
        assert md.get_helpcontextid() == -1
        md.let_helpcontextid(0)
        n = cm.get_countoflines()
        l2 = cm.get_lines(2, 1)
        for call, err in ((lambda: cm.call_replaceline(2, nb), vbide.E_INVALIDARG),
                          (lambda: cm.call_insertlines(2, nb), vbide.E_INVALIDARG),
                          (lambda: cm.call_insertlines(0, "x"), vbide.E_INVALIDARG),
                          (lambda: cm.call_replaceline(0, "x"), vbide.E_INVALIDARG),
                          (lambda: cm.call_replaceline(n + 1, "x"), vbide.E_INVALIDARG),
                          (lambda: cm.call_deletelines(n, 5), vbide.E_INVALIDARG),
                          (lambda: cm.call_deletelines(0, 1), 5)):
            try:
                call()
                raise AssertionError("no error")
            except vbide.AddInError as ex:
                assert ex.number == err and ex.description == "Invalid procedure call or argument", ex.number
        cm.call_addfromstring(nb)
        cm.call_addfromstring("")
        cm.call_deletelines(2, 0)
        assert cm.get_countoflines() == n and cm.get_lines(2, 1) == l2
        # the mouse wheel scrolls the code window
        cm.call_insertlines(cm.get_countoflines() + 1, "\r\n".join("' line %d" % i for i in range(300)))
        app.processEvents()
        cw = w.current_cw()
        assert cw is not None and cw.module is m1
        ed = cw.editor
        ed.resize(600, 300)
        ed.setFirstVisibleLine(0)
        app.processEvents()
        vp = ed.viewport()
        ev = QWheelEvent(QPointF(50, 50), QPointF(vp.mapToGlobal(QPoint(50, 50))), QPoint(0, 0), QPoint(0, -360),
                         Qt.MouseButton.NoButton, Qt.KeyboardModifier.NoModifier, Qt.ScrollPhase.NoScrollPhase, False)
        QApplication.sendEvent(vp, ev)
        app.processEvents()
        assert ed.firstVisibleLine() > 0, ed.firstVisibleLine()
    finally:
        w.confirm_discard = lambda *a, **k: True
        w.close()


def t_smartind3pw(d):
    """third-party add-ins test (24/12/2026), Windows: Smart Indenter for VB6 (IndenterVB6.Connect - free, installed on
    the computer by its own setup, never part of LinBASIC Studio) in lbaddinhost.exe: its commands where VB6 puts them
    (a popup after the Edit menu's Outdent, the code window's context menu, a line of the Add-Ins menu, a line on the
    Project window's context menus - VB6 oracle DEV-ADDINS), Indent Project on thirdparty/proj -> VB6's text
    (thirdparty/vb6-indented: VB6 with the add-in's default options), Undo Indenting -> the files before, Class1's
    member Description kept (part 2: the add-in lets vbNullString on it, VB6 leaves it then); the add-in's
    commands are found by their Tag and place, not by their text. Skipped when the add-in is not installed, and on
    Linux"""
    if os.name != "nt":
        print("    (not Windows: skipped)")
        return
    from lbstudio import comaddins
    lst = [a for a in comaddins.available(include_native=True) if a["progid"].lower() == "indentervb6.connect"
           and a.get("dll") and os.path.exists(a["dll"])]
    if not lst:
        print("    (Smart Indenter for VB6 is not installed here: skipped)")
        return
    pd = os.path.join(d, "proj")
    shutil.copytree(os.path.join(HERE, "thirdparty", "proj"), pd)

    def pump(sec=0.3):
        t = time.time()
        while time.time() - t < sec:
            app.processEvents()
            time.sleep(0.01)

    def text(name):
        return open(os.path.join(pd, name), "rb").read()

    def expect(name, folder):
        return open(os.path.join(HERE, "thirdparty", folder, name), "rb").read()
    w = MainWindow()
    try:
        w._com_addins = [dict(lst[0], startup=True, cmdline=False)]
        assert w.open_project(os.path.join(pd, "P3P.vbp"))
        w.show()
        pump(3.0)
        assert not w.addin_errors, w.addin_errors
        edit = next(a.menu() for a in w.menuBar().actions() if a.text().replace("&", "") == "Edit")
        acts = [a for a in edit.actions() if not a.isSeparator()]
        k = next(i for i, a in enumerate(acts) if a.text().replace("&", "").startswith("Outdent"))
        pop = acts[k + 1]
        assert getattr(pop, "lb_addin", False) and pop.menu() is not None, [a.text() for a in acts]
        cmds = [a for a in pop.menu().actions() if not a.isSeparator()]
        assert len(cmds) == 5 and all(not a.icon().isNull() for a in cmds), len(cmds)
        addins = [a for a in w.m_addins.actions() if not a.isSeparator()]
        assert getattr(addins[-1], "lb_addin", False), [a.text() for a in addins]
        ctx = w.addin_ctx_menus
        assert len([a for a in ctx["Code Window"].actions() if a.menu() is not None]) == 1
        for bar in ("Project Window Project", "Project Window Form Folder", "Project Window Module/Class Folder"):
            assert len([a for a in ctx[bar].actions() if not a.isSeparator()]) == 1, bar
        w.open_code(w.project.module("Module1"))
        pump(0.5)
        cmds[2].trigger()                       # Indent Project
        pump(4.0)
        w.save_project()
        pump(0.5)
        for f in ("Module1.bas", "Class1.cls"):
            assert text(f) == expect(f, "vb6-indented"), (f, text(f))
        cmds[3].trigger()                       # Undo Indenting
        pump(4.0)
        w.save_project()
        pump(0.5)
        # (the add-in's Undo puts back on Class1's property Name the attributes it saved of Module1's constant on the
        # same line - its Description an unset String of its own, vbNullString: VB6 keeps the description then, and so
        # do we - VB6 oracles DEV-ADDINS orar, oras; the files are the ones before, byte for byte, as in VB6)
        for f in ("Module1.bas", "Class1.cls"):
            assert text(f) == expect(f, "proj"), (f, text(f))
        assert b'Attribute Name.VB_Description = "The name"' in text("Class1.cls")
    finally:
        w.confirm_discard = lambda *a, **k: True
        w.close()
        pump(1.5)



# ---------------------------------------------------------------- Phase 64: the T-SQL Debugger
import re  # noqa: E402
TSQL64 = os.path.join(HERE, "tsql64")


def _tsql_server():
    """LBVC_SQLSERVER="<Data Source>;<user>;<password>": the connection string of the tests (tempdb), or None"""
    sv = os.environ.get("LBVC_SQLSERVER", "")
    if not sv:
        return None
    ds, user, pwd = (sv.split(";") + ["", ""])[:3]
    return f"Provider=SQLOLEDB.1;Data Source={ds};User ID={user};Password={pwd};Initial Catalog=tempdb"


def _tsql_setup(cs):
    """the procedures of tests/ide/tsql64/procs.sql made in tempdb"""
    from lbstudio import tdsclient as T
    h = T.parse_connect(cs)
    c = T.TdsConnection(*h[:5])
    try:
        text = open(os.path.join(TSQL64, "procs.sql")).read()
        for b in re.split(r"(?im)^\s*go\s*$", text):
            if b.strip():                       # (the text kept as it starts: "create procedure" on line 1)
                errs = [r for r in c.batch(b.strip()) if r.kind == "msg" and r.severity > 10]
                assert not errs, errs
    finally:
        c.close()


def t_tsql64(d):
    """the T-SQL Debugger (Phase 64), what needs no server: the statements and jumps of T-SQL (IF / ELSE, WHILE with
    BREAK / CONTINUE, BEGIN..END, GOTO and labels, RETURN, EXEC with OUTPUT, DECLARE CURSOR made GLOBAL, CASE ... END,
    INSERT ... SELECT, UPDATE ... SET), the header of CREATE PROCEDURE, the calls of the programs ("{? = CALL p(?)}",
    "EXEC p ..."), the data of TDS 7.0, the add-in "VB T-SQL Debugger" in the Add-In Manager (Add-Ins > T-SQL
    Debugger..., Tools > T-SQL Debugging Options... as VB6), the options dialog, the batch dialog and the menus of the
    debugger's window (VB6 oracle VB-TESTS/DEV-64)"""
    from lbstudio import tsqldbg as D, tsqlwin as TW, tdsclient as T
    from lbstudio import resedit as R
    text = open(os.path.join(TSQL64, "procs.sql")).read()
    blocks = [b for b in re.split(r"(?im)^\s*go\s*$", text) if "create procedure lbt64_outer" in b]
    pr = D.compile_proc(blocks[0].strip())
    assert pr.name == "lbt64_outer" and pr.params == [("@n", "int", None, False), ("@name", "varchar(30)", "'Fig'", False),
                                                      ("@total", "int", None, True)], pr.params
    assert pr.vars == [("@i", "int"), ("@r", "int"), ("@msg", "varchar(40)")], pr.vars
    got = [(i.op, i.line, i.target) for i in pr.code]
    assert got == [("declare", 3, None), ("stmt", 4, None), ("cond", 5, 6), ("stmt", 7, None), ("exec", 8, None),
                   ("jmp", 0, 2), ("cond", 10, 9), ("stmt", 11, None), ("jmp", 0, 10), ("stmt", 13, None),
                   ("print", 14, None), ("stmt", 15, None), ("stmt", 16, None), ("ret", 17, None)], got
    assert pr.stop_lines() == [4, 5, 7, 8, 10, 11, 13, 14, 15, 16, 17]
    ex = pr.code[4].node
    assert (ex.ret, ex.proc, ex.args) == ("@r", "lbt64_inner", [(None, "@i", False), (None, "@total", True)])
    b = [x for x in re.split(r"(?im)^\s*go\s*$", text) if "create procedure lbt64_count" in x][0].strip()
    pc = D.compile_proc(b)
    assert [(i.op, i.line, i.target) for i in pc.code] == [("declare", 3, None), ("stmt", 4, None), ("cond", 5, 4),
            ("goto", 5, 6), ("stmt", 6, None), ("ret", 7, None), ("label", 8, None), ("print", 9, None),
            ("ret", 10, None)], [(i.op, i.line, i.target) for i in pc.code]
    src = ("CREATE PROC [dbo].[p] (@a int = -1, @b varchar(10) = NULL OUTPUT) WITH RECOMPILE AS\n"
           "BEGIN TRAN\n"
           "while 1 = 1 begin\n"
           "  if @a > 3 break\n"
           "  set @a = @a + case when @a < 0 then 2 else 1 end\n"
           "  if @a = 2 continue\n"
           "  insert t (x) select y from u union all select 3\n"
           "end\n"
           "declare c cursor for select x from t for update of x\n"
           "update t set x = 1 where x = (select max(x) from t)\n"
           "/* a comment /* nested */ */ commit\n"
           "exec('select 1')\n"
           "return (@a)\n")
    p2 = D.compile_proc(src)
    assert p2.name == "[dbo].[p]" and p2.params == [("@a", "int", "-1", False), ("@b", "varchar(10)", "NULL", True)]
    ops = [(i.op, i.line, i.target, i.sql) for i in p2.code]
    assert ops == [("stmt", 2, None, "BEGIN TRAN"), ("cond", 3, 9, "WHILE 1 = 1"), ("cond", 4, 4, "IF @a > 3"),
                   ("jmp", 4, 9, "BREAK"), ("stmt", 5, None, "set @a = @a + case when @a < 0 then 2 else 1 end"),
                   ("cond", 6, 7, "IF @a = 2"), ("jmp", 6, 1, "CONTINUE"),
                   ("stmt", 7, None, "insert t (x) select y from u union all select 3"), ("jmp", 0, 1, None),
                   ("stmt", 9, None, "declare c cursor GLOBAL for select x from t for update of x"),
                   ("stmt", 10, None, "update t set x = 1 where x = (select max(x) from t)"),
                   ("stmt", 11, None, "commit"), ("stmt", 12, None, "exec('select 1')"),
                   ("ret", 13, None, "return (@a)")], ops
    assert p2.cursors == {"c"}
    try:
        D.compile_proc("create procedure q as\ngoto nowhere\n")
        raise AssertionError("no error")
    except D.ParseError as e:
        assert "nowhere" in str(e) and e.line == 2
    # the calls of the programs (the runtime's sqlcall)
    assert TW.parse_call("{ ? = CALL lbt64_outer(?, ?, ?) }", ["0", "3", "Fig", None]) == ("lbt64_outer", ["3", "Fig", None])
    assert TW.parse_call("{call lbt64_count}") == ("lbt64_count", [])
    assert TW.parse_call("exec lbt64_outer 2, N'Pe''ar', @t output") == ("lbt64_outer", ["2", "Pe'ar", None])
    assert TW.parse_call("select 1") is None and TW.parse_call("{call sp_sproc_columns(?)}", ["x"]) is None
    assert D.vb_str(6) == " 6" and D.vb_str(-6) == "-6"
    from lbstudio.runner import unescape_field
    assert unescape_field("a\\tb\\\\c\\nd") == "a\tb\\c\nd" and unescape_field("\\0") is None
    # TDS 7.0: a reply of COLMETADATA (int, varchar, money, datetime, decimal), a row, INFO, RETURNSTATUS, DONE
    import struct

    def col(t, extra, name):
        return struct.pack("<HH", 0, 0) + bytes([t]) + extra + bytes([len(name)]) + name.encode("utf-16-le")
    meta = b"\x81" + struct.pack("<H", 5) + col(0x26, b"\x04", "a") + col(0xA7, struct.pack("<H", 30), "b") + \
        col(0x6E, b"\x08", "m") + col(0x6F, b"\x08", "d") + col(0x6A, b"\x05\x09\x02", "e")
    row = b"\xd1" + b"\x04" + struct.pack("<i", -7) + struct.pack("<H", 3) + b"Fig" + b"\x08" + struct.pack("<iI", 0, 125000) + \
        b"\x08" + struct.pack("<iI", 45283, 300 * 3600) + b"\x05\x00" + struct.pack("<I", 325)
    msg = "total 15".encode("utf-16-le")
    info = struct.pack("<iBB", 0, 1, 0) + struct.pack("<H", 8) + msg + b"\x02" + "PC".encode("utf-16-le") + b"\x00" + \
        struct.pack("<H", 14)
    data = meta + row + b"\xab" + struct.pack("<H", len(info)) + info + b"\x79" + struct.pack("<i", 6) + \
        b"\xfd" + struct.pack("<HHI", 0x10, 0xc1, 1)
    c = T.TdsConnection.__new__(T.TdsConnection)
    res = c._parse(data)
    assert [r.kind for r in res] == ["rows", "msg", "status", "done"], res
    import datetime
    import decimal
    assert res[0].cols == ["a", "b", "m", "d", "e"] and res[0].rows == [[-7, "Fig", decimal.Decimal("12.5"),
                                                                          datetime.datetime(2023, 12, 25, 1, 0), decimal.Decimal("-3.25")]], res[0].rows
    assert (res[1].text, res[1].line, res[2].value, res[3].count) == ("total 15", 14, 6, 1)
    assert T.parse_connect("Driver={SQL Server};Server=srv,1500;Database=db1;UID=u;PWD=p") == ("srv", 1500, "u", "p", "db1", False)
    assert T.parse_connect("Provider=SQLOLEDB;Data Source=(local);Integrated Security=SSPI")[5] is True
    # the add-in: a row of its own (not grey), its commands when loaded
    assert R.NOT_HERE not in dict(R.ADDINS)[R.TSQL]
    w = MainWindow()
    w.show()
    try:
        assert not w.a_tsql.isVisible() and not w.a_tsql_opts.isVisible()
        am = R.AddInManagerDialog(w)
        row = [i for i, (n, _) in enumerate(am.rows) if n == R.TSQL][0]
        am.list.setCurrentCell(row, 0)
        assert am.cb_loaded.isEnabled()
        if R.TSQL in getattr(am, "com", {}):  # (Windows with VB6: VB6's own compiled add-in has the row, Phase 63)
            am.reject()
            w.tsql_loaded = True
        else:
            am.state[R.TSQL] = [True, False, False]
            am._ok()
        w.apply_addins()
        assert w.tsql_loaded and w.a_tsql.isVisible() and w.a_tsql_opts.isVisible()
        tools = next(a.menu() for a in w.menuBar().actions() if a.text() == "&Tools")
        names = [a.text() for a in tools.actions() if not a.isSeparator() and a.isVisible()]
        assert names.index("T-SQL Debugging Options...") == names.index("&Options...") + 1, names
        assert [a.text() for a in w.m_addins.actions() if a.isVisible() and not a.isSeparator()][-1] == "T-SQL Debugger..."
        # Tools > T-SQL Debugging Options...: VB6's four settings
        o = TW.OptionsDialog(w, w.S)
        assert o.windowTitle() == "T-SQL Debugging Options..." and o.auto.isChecked() and o.safe.isChecked()
        assert (o.rows.text(), o.timeout.text()) == ("500", "10000")
        assert o.auto.text().replace("&", "") == "Automatically step into Stored Procedures through RDO and ADO connections"
        o.auto.setChecked(False)
        o.rows.setText("20")
        o._ok()
        assert w.S["tsql_auto_step"] is False and w.S["tsql_max_rows"] == 20
        w.S["tsql_auto_step"], w.S["tsql_max_rows"] = True, 500
        # Add-Ins > T-SQL Debugger...: Visual Basic Batch T-SQL Debugger
        b = w.tsql_debugger()
        assert b.windowTitle() == TW.BATCH_TITLE
        assert [b.tabs.tabText(i).replace("&", "") for i in range(3)] == ["Settings", "Stored Procedure", "Batch Query"]
        assert b.uid.text() == "sa" and b.lock.currentText() == "rdConcurReadOnly" and \
            b.rstype.currentText() == "rdOpenKeyset" and b.opts.currentText() == "rdExecDirect"
        assert not b.execute.isEnabled()
        b.reject()
        # the window of the debugger (a connection that fails: the window, its menus, the error in the output)
        dw = TW.DebuggerWindow(w, "Server=127.0.0.1,1;UID=user;PWD=", proc="p")
        menus = {a.text().replace("&", ""): [(x.text().replace("&", ""), x.shortcut().toString()) for x in a.menu().actions()
                                             if not x.isSeparator()] for a in dw.menuBar().actions()}
        assert menus == {"File": [("Exit", "")],
                         "Edit": [("ClearAll Breakpoints", "Ctrl+Shift+F9"), ("Toggle Breakpoint", "F9"), ("Add Watch...", "")],
                         "Debug": [("Go", "F5"), ("Stop Debugging", "Alt+F5"), ("Restart", "Shift+F5"), ("Step", "F8"),
                                   ("Run to Cursor", "Ctrl+F8")],
                         "View": [("Output Window", ""), ("Temp Table Dump", ""), ("Call Stack", "")],
                         "Options": [("Font...", ""), ("Colors", ""), ("Safe (AutoRollback) Mode", "")],
                         "Help": [("About T-SQL Debugging", "")]}, menus
        assert dw.windowTitle() == "T-SQL Debugger" and dw.session is None and "Cannot connect" in dw.output.toPlainText()
        assert not dw.a_go.isEnabled() and dw.a_safe.isChecked() and dw.st_conn.text() == ""
        assert [dw.locals_tbl.horizontalHeaderItem(i).text() for i in range(2)] == ["Name", "Value"]
        dw.close()
    finally:
        w.S["addin_tsql_startup"] = False
        done(w)


def t_tsql64s(d):
    """the T-SQL Debugger against a SQL Server (LBVC_SQLSERVER="<Data Source>;<user>;<password>"; its procedures made in
    tempdb from tsql64/procs.sql): the engine (Step into the nested procedure and out, the variables, OUTPUT
    parameters and the return status, PRINT, the rows, GOTO, Safe Mode rolled back, a breakpoint, Go, Run to Cursor,
    a variable changed, @@ variables, a watch), the window of Add-Ins > T-SQL Debugger... (Stored Procedure: its
    parameters, {CALL ...}; Execute), Data View's Debug... (Enter Unassigned Parameters), the Call Stack; the ADO
    connection of a Windows login (Phase 64 part 2: all the result sets, PRINT, an error) as the TDS one"""
    cs = _tsql_server()
    if cs is None:
        print("     (no LBVC_SQLSERVER: the parts against a SQL Server not run)")
        return
    _tsql_setup(cs)
    from lbstudio import tsqldbg as D, tsqlwin as TW
    s = D.Session(D.open_executor(cs))
    s.start_proc("lbt64_outer", {"@n": "3"})
    trace = []
    while s.state == "break":
        trace.append((s.current, tuple(v for _n, _t, v in s.locals())))
        s.step_into()
    assert [t[0] for t in trace] == [("lbt64_outer", 4), ("lbt64_outer", 5), ("lbt64_outer", 7), ("lbt64_outer", 8)] + \
        [("lbt64_inner", 4), ("lbt64_inner", 5), ("lbt64_inner", 6), ("lbt64_outer", 5), ("lbt64_outer", 7),
         ("lbt64_outer", 8)] * 2 + [("lbt64_inner", 4), ("lbt64_inner", 5), ("lbt64_inner", 6), ("lbt64_outer", 5),
                                    ("lbt64_outer", 10), ("lbt64_outer", 11), ("lbt64_outer", 14), ("lbt64_outer", 15),
                                    ("lbt64_outer", 16), ("lbt64_outer", 17)], [t[0] for t in trace]
    assert trace[0][1] == (3, "Fig", None, None, None, None), trace[0]
    assert trace[4][1] == (1, 0, None) and trace[6][1] == (1, 3, 2), (trace[4], trace[6])
    assert trace[-1][1] == (3, "Fig", 15, "big", 6, 3), trace[-1]      # (VB6: the variables in reverse order)
    assert (s.state, s.ret_value, s.top_outputs) == ("done", 6, [("@total", 15)])
    out = s.output                                      # (Phase 64 part 3: VB6's output, VB-TESTS/DEV-64C)
    assert out[0] == "Executing Query: {?= CALL lbt64_outer (3, '', 0)}" and out[1] == "01000: total 15", out
    assert out[2] == "" and out[3].split() == ["ItemID", "Name", "Qty"] and out[4].split() == ["-" * 10, "-" * 30,
                                                                                               "-" * 10], out
    assert out[5].split() == ["4", "Fig", "8"] and out[5].index("Fig") == 11 and out[6:] == ["", "Return Value =  6"], out
    s.close()
    s = D.Session(D.open_executor(cs))                    # Safe Mode: the UPDATE was rolled back
    s.start_batch("select Qty from lbt64_items where Name = 'Fig'")
    s.go()
    assert s.output[:4] == ["", "Qty", "----------", "7"], s.output
    s.close()
    s = D.Session(D.open_executor(cs))                    # a breakpoint in the nested procedure, Go, watch, @@
    s.start_proc("lbt64_outer", ["2", "Plum"])
    s.toggle_breakpoint("lbt64_inner", 6)
    s.go()
    assert s.current == ("lbt64_inner", 6) and s.call_stack() == [("lbt64_inner", 6), ("lbt64_outer", 8)]
    assert s.watch("@z * 10") == 20 and s.global_value("@@NESTLEVEL") == 2 and s.global_value("@@TRANCOUNT") == 1
    s.set_local("@z", "100")
    assert s.locals() == [("@x", "int", 1), ("@y", "int", 3), ("@z", "int", 100)]
    s.clear_breakpoints()
    s.step_over()
    assert s.current == ("lbt64_outer", 5) and s.locals()[4] == ("@r", "int", 100)
    s.run_to_cursor("lbt64_outer", 14)
    assert s.current == ("lbt64_outer", 14) and s.locals()[3] == ("@msg", "varchar(40)", "big")
    s.stop()
    assert s.state == "done" and s.output[-1] == "Debugging session canceled."
    s.close()
    s = D.Session(D.open_executor(cs))                    # GOTO, a label
    s.start_proc("lbt64_count")
    s.go()
    assert s.output == ["Executing Query: {?= CALL lbt64_count }", "", "Cnt", "----------", "4", "",
                        "Return Value =  4"], s.output
    s.close()
    # the connection of a Windows login: the runtime's ADO (Phase 64 part 2) - every result set (NextRecordset), PRINT
    # and RAISERROR from Connection.Errors; the results after an error lost as with VB6's ADO, the frame read again
    ado = D.AdoExecutor(cs)
    res = ado.batch("print 'm1' select 1 as a print 'm2' select 2 as b raiserror('r10', 10, 1)")
    got = [(r.kind, r.text if r.kind == "msg" else (r.cols, r.rows)) for r in res]
    assert got == [("msg", "m1"), ("rows", (["a"], [[1]])), ("msg", "m2"), ("rows", (["b"], [[2]])), ("msg", "r10")], got
    res = ado.batch("select 1 as a raiserror('boom', 16, 1) select 2 as b")
    got = [(r.kind, r.text if r.kind == "msg" else r.cols, getattr(r, "severity", None)) for r in res]
    assert got == [("rows", ["a"], None), ("msg", "boom", 16)], got
    ado.close()
    outs = {}
    for name, mk in (("tds", lambda: D.open_executor(cs)), ("ado", lambda: D.AdoExecutor(cs))):
        s = D.Session(mk())
        s.start_proc("lbt64_outer", {"@n": "3"})
        steps = []
        while s.state == "break":
            steps.append(s.current)
            s.step_into()
        assert (s.state, s.ret_value, s.top_outputs) == ("done", 6, [("@total", 15)]), (name, s.state)
        out1 = list(s.output)
        s.close()
        s = D.Session(mk())                             # an error that does not end the batch: the next statement runs
        s.start_batch("declare @x int\nset @x = 1 / 0\nprint 'after'\nselect @x as x")
        s.go()
        outs[name] = (steps, out1, list(s.output))
        s.close()
    assert outs["ado"] == outs["tds"], outs
    assert outs["ado"][1][1] == "01000: total 15" and outs["ado"][1][-1] == "Return Value =  6", outs["ado"][1]
    assert "22012: Divide by zero error encountered." in outs["ado"][2] and "01000: after" in outs["ado"][2], outs["ado"][2]
    # the window: Add-Ins > T-SQL Debugger..., Stored Procedure, Execute
    w = MainWindow()
    w.show()
    w.S["tsql_server_mode"] = "client"                  # (the server mode: t_tsql64r)
    try:
        ds, user, pwd = (os.environ["LBVC_SQLSERVER"].split(";") + ["", ""])[:3]
        b = TW.BatchDialog(w)
        b.server.setCurrentText(ds)
        b.database.setCurrentText("tempdb")
        b.uid.setText(user)
        b.pwd.setText(pwd)
        b.tabs.setCurrentIndex(1)
        assert {"lbt64_count", "lbt64_inner", "lbt64_outer"} <= set(b.procs), b.procs
        b.proc.setCurrentIndex(b.proc.findText("lbt64_outer"))
        b._proc_chosen()
        assert [b.plist.item(i).text() for i in range(b.plist.count())] == ["@n", "@name", "@total"]
        assert b.query.text() == "{CALL lbt64_outer (0, '', 0)}", b.query.text()
        b.plist.setCurrentRow(0)
        b._value_edited("3")
        assert b.query.text() == "{CALL lbt64_outer (3, '', 0)}" and b.dtype.text() == "int"
        b.plist.setCurrentRow(1)
        b._value_edited("Fig")
        assert b.query.text() == "{CALL lbt64_outer (3, 'Fig', 0)}" and b.execute.isEnabled()
        dw = b.run()
        b.reject()
        assert dw in w.tsql_windows and dw.combo.count() == 2 and dw.combo.itemText(1) == "lbt64_inner"
        assert (dw.st_msg.text(), dw.st_conn.text(), dw.st_mode.text()) == ("Waiting for user input", "Connected",
                                                                            "AutoRollback Mode")
        assert dw.current_line() == 4 and dw.code.toPlainText().startswith("create procedure lbt64_outer")
        dw.step_into()
        dw.step_into()
        assert dw.current_line() == 7
        rows = [(dw.locals_tbl.item(r, 0).text(), dw.locals_tbl.item(r, 1).text()) for r in range(dw.locals_tbl.rowCount())]
        assert rows == [("@n", "3"), ("@name", "Fig"), ("@total", "0"), ("@msg", ""), ("@r", ""), ("@i", "0")], rows
        dw.show_proc("lbt64_inner")
        dw.toggle_breakpoint(5)
        assert w.S["tsql_breakpoints"]["lbt64_inner"] == [5]
        dw.go()
        assert dw.session.current == ("lbt64_inner", 5) and dw.combo.currentText() == "lbt64_inner"
        dw.add_watch("@z + 1")
        dw.globals_tbl.item(1, 0).setText("@@NESTLEVEL")
        g = [(dw.globals_tbl.item(r, 0).text(), dw.globals_tbl.item(r, 1).text()) for r in range(dw.globals_tbl.rowCount())]
        assert g == [("@z + 1", "3"), ("@@NESTLEVEL", "2"), ("", "")], g
        cs_dlg = dw.call_stack()
        stk = [cs_dlg.list.item(i).text() for i in range(cs_dlg.list.count())]     # (VB6: "<id>, <name> (<line - 1>)")
        assert len(stk) == 2 and stk[0].endswith(", lbt64_inner (4)") and stk[1].endswith(", lbt64_outer (7)"), stk
        dw.show_level(1)
        assert dw.current_line() == 8 and dw.shown_proc().name == "lbt64_outer"
        dw.clear_breakpoints()
        assert "lbt64_inner" not in w.S["tsql_breakpoints"]
        dw.go()
        assert dw.st_msg.text() == TW.ST_DONE and "Return Value =  6" in dw.output.toPlainText()
        dw.restart()
        assert dw.session.state == "break" and dw.current_line() == 4
        dw.stop()
        assert dw.st_msg.text() == "Debugging session canceled."
        dw.close()
        assert dw not in w.tsql_windows
        # Data View > Debug...: the parameters asked (Enter Unassigned Parameters)
        orig = TW.ParamsDialog.exec

        def fake(dlg):
            assert dlg.windowTitle() == "Enter Unassigned Parameters" and dlg.query.toPlainText() == \
                "{ CALL lbt64_outer(?, ?, ?) }", dlg.query.toPlainText()
            dlg.list.setCurrentRow(0)
            dlg.value.setText("1")
            dlg._edited("1")
            assert dlg.query.toPlainText() == "{ CALL lbt64_outer(1, ?, ?) }"
            return 1
        TW.ParamsDialog.exec = fake
        try:
            dw2 = TW.debug_procedure(w, cs, "lbt64_outer", parent=w)
        finally:
            TW.ParamsDialog.exec = orig
        assert dw2.session.locals()[0] == ("@n", "int", 1)
        dw2.go()
        assert "Return Value =  2" in dw2.output.toPlainText()
        dw2.close()
    finally:
        w.S["tsql_server_mode"] = "auto"
        done(w)


def t_tsql64r(d):
    """the T-SQL Debugger's server mode (Phase 64 part 3): SQL Server steps the procedure itself (sp_sdidebug + SDI.DLL
    in its Binn folder, the service under a user account) and calls back LinBASIC Studio's own lbsdicli.exe registered
    on the SQL Server machine (LBVC_SQLSERVER and LBVC_SDIRELAY=1 when the server has them): the first stop, Step into
    the nested procedure, a TRIGGER stepped into, the call stack, a variable changed through SetLocalsAndParams,
    GetGlobal, a breakpoint and Go, Step Over, Run to Cursor, Stop Debugging, the output as the client mode's (VB6's),
    the window in "server" mode; "auto" falls back to the client mode when the server cannot"""
    cs = _tsql_server()
    if cs is None or os.environ.get("LBVC_SDIRELAY") != "1":
        print("     (no LBVC_SQLSERVER / LBVC_SDIRELAY=1: not run)")
        return
    _tsql_setup(cs)
    from lbstudio import tsqldbg as D, tsqlwin as TW, tsqlsdi as SD, tdsclient as T
    h = T.parse_connect(cs)
    c = T.TdsConnection(*h[:5])
    for b in ("if object_id('lbt64_log') is not null drop table lbt64_log",
              "create table lbt64_log (n int null, q int null)",
              "create trigger lbt64_trg on lbt64_items for update as\n\tdeclare @k int, @q int\n"
              "\tselect @k = count(*), @q = max(Qty) from inserted\n\tinsert lbt64_log values (@k, @q)"):
        assert not [r for r in c.batch(b) if r.kind == "msg" and r.severity > 10], b
    try:
        # the variables' bytes of SDI (decode / encode: int, varchar, money, datetime, decimal, NULL)
        import datetime
        import decimal
        raw = bytes([2, 0, 0, 0, 2, 0, 64, 110, 5, 0, 0, 0, 4, 0, 3, 0, 0, 0, 10, 0, 2, 0, 0, 0, 4, 0, 64, 109, 115, 103,
                     11, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0])
        vs = SD.decode_vars(raw)
        assert [(v.name, v.type, v.value, v.kind) for v in vs] == [("@n", "int", 3, 2), ("@msg", "varchar", None, 1)]
        assert SD.decode_vars(SD.encode_var(vs[0], "77"))[0].value == 77
        for code, x, text, want in ((25, 0x0413, "12.3456", decimal.Decimal("12.3456")),
                                    (27, 0x0317, "2026-12-24 17:45:01.123", datetime.datetime(2026, 12, 24, 17, 45, 1, 123000)),
                                    (9, 0x0209, "-1234.56", decimal.Decimal("-1234.56")), (11, 0, "Fig", "Fig"),
                                    (23, 0, "\u0394", "\u0394"), (5, 10, "NULL", None)):
            v = SD.Var("@v", code, None, x, 1)
            assert SD.decode_vars(SD.encode_var(v, text))[0].value == want, (code, text)
        # the engine: lbt64_outer stepped by the server
        s = SD.ServerSession(cs)
        s.start_proc("lbt64_outer", {"@n": "3"})
        trace = []
        while s.state == "break":
            trace.append(s.current)
            if s.current == ("lbt64_inner", 4) and len(trace) < 6:
                assert s.call_stack() == [("lbt64_inner", 4), ("lbt64_outer", 8)], s.call_stack()
                assert s.locals() == [("@x", "int", 1), ("@y", "int", 0), ("@z", "int", None)], s.locals()
                assert s.global_value("@@rowcount") is None             # (SQL Server 7's SDI answers NULL: VB6 too)
            s.step_into()
        assert trace[:5] == [("lbt64_outer", 4), ("lbt64_outer", 5), ("lbt64_outer", 7), ("lbt64_outer", 8),
                             ("lbt64_inner", 4)], trace
        assert ("lbt64_trg", 3) in trace and trace[trace.index(("lbt64_trg", 3)) - 1] == ("lbt64_outer", 15), trace
        assert (s.state, s.ret_value) == ("done", 6)
        srv_out = list(s.output)
        s.close()
        cl = D.Session(D.open_executor(cs))
        cl.start_proc("lbt64_outer", {"@n": "3"})
        cl.go()
        assert srv_out == cl.output, (srv_out, cl.output)     # (the same output as the client mode: VB6's)
        cl.close()
        s = SD.ServerSession(cs)                            # a breakpoint, a variable changed, Step Over, Run to Cursor
        s.toggle_breakpoint("lbt64_inner", 6)
        s.start_proc("lbt64_outer", ["2", "Plum"])
        s.go()
        assert s.current == ("lbt64_inner", 6) and s.locals()[2] == ("@z", "int", 2), (s.current, s.locals())
        s.set_local("@z", "100")
        s.clear_breakpoints()
        s.step_over()
        assert s.current == ("lbt64_outer", 5) and s.locals()[4] == ("@r", "int", 100), (s.current, s.locals())
        s.run_to_cursor("lbt64_outer", 14)
        assert s.current == ("lbt64_outer", 14) and s.locals()[3] == ("@msg", "varchar", "big"), s.locals()
        s.stop()
        assert s.state == "done" and "Debugging session canceled." in s.output
        s.close()
        # the window in "server" mode; "auto" with a machine where lbsdicli.exe is not: the client mode
        w = MainWindow()
        w.show()
        try:
            w.S["tsql_server_mode"] = "server"
            dw = TW.open_debugger(w, cs, proc="lbt64_outer", values={"@n": "1"})
            assert dw.session.mode_name == "server" and dw.session.state == "break" and dw.current_line() == 4
            assert dw.st_mode.text() == "AutoRollback Mode" and "server" in dw.st_conn.toolTip()
            dw.step_into()
            rows = [(dw.locals_tbl.item(r, 0).text(), dw.locals_tbl.item(r, 1).text()) for r in range(dw.locals_tbl.rowCount())]
            assert rows == [("@n", "1"), ("@name", "Fig"), ("@total", "0"), ("@msg", ""), ("@r", ""), ("@i", "0")], rows
            dw.globals_tbl.item(0, 0).setText("@@trancount")
            assert dw.globals_tbl.item(0, 1).text() == ""                # (NULL from SDI: an empty cell, VB6)
            dw.go()
            assert dw.st_msg.text() == TW.ST_DONE and "Return Value =  2" in dw.output.toPlainText()
            dw.close()
            w.S["tsql_server_mode"], w.S["tsql_sdi_port"] = "auto", 1
            dw = TW.open_debugger(w, cs, proc="lbt64_count")
            assert dw.session.mode_name == "client" and dw.sdi_error and dw.session.state == "break"
            dw.go()
            assert "Return Value =  4" in dw.output.toPlainText()
            dw.close()
        finally:
            w.S["tsql_server_mode"], w.S["tsql_sdi_port"] = "auto", 47164
            done(w)
    finally:
        c.batch("drop trigger lbt64_trg")
        c.batch("drop table lbt64_log")
        c.close()


TSQL64D = """Sub Main()
    Dim cn As Object, rs As Object, f As Integer
    Set cn = CreateObject("ADODB.Connection")
    cn.Open "%CS%"
    Set rs = cn.Execute("exec lbt64_outer 2, 'Pear', 0")
    Do While rs.State = 0: Set rs = rs.NextRecordset: Loop
    f = FreeFile
    Open "%OUT%" For Output As #f
    Print #f, "qty " & rs.Fields("Qty").Value
    Close #f
    cn.Close
End Sub
"""


def t_tsql64d(d):
    """the T-SQL Debugger from the program (Phase 64, VB6's "Automatically step into Stored Procedures through RDO and
    ADO connections"): F8 on a line whose ADO Execute calls a stored procedure opens the debugger on it with the
    values of the call; Go ends it (Safe Mode: rolled back) and the program then makes its own call (LBVC_SQLSERVER
    and an ODBC driver of SQL Server for the runtime: FreeTDS on Linux). (Phase 64 part 2: the procedure's UPDATE is a
    closed recordset first with SQLOLEDB, as VB6 gives it on Windows: the program goes on to the rows with
    NextRecordset)"""
    cs = _tsql_server()
    if cs is None:
        print("     (no LBVC_SQLSERVER: not run)")
        return
    _tsql_setup(cs)
    out = os.path.join(d, "out.txt")
    os.environ["LBSTUDIO_NO_EC"] = "1"
    w = MainWindow()
    w.show()
    w.S["tsql_server_mode"] = "client"                  # (the server mode: t_tsql64r)
    try:
        w.tsql_loaded = True
        w.apply_addins()
        p = w.project
        w.add_module("Module")
        m = p.module("Module1")
        code(w, m, TSQL64D.replace("%CS%", cs).replace("%OUT%", out.replace("\\", "\\\\")))
        p.vbp.set("Startup", "Sub Main", quote=True)
        saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "T64.vbp"))
        assert w.save_project()
        breaks = []
        dets = []
        w.runner.broke.connect(lambda mod, ln, why, det: (breaks.append((mod, ln - m.code_offset() - 1, why)),
                                                          dets.append(det)))
        calls = []
        w.runner.sql_call.connect(lambda f: calls.append(f))

        def pump_until(cond, seconds=60):
            t0 = time.time()
            while time.time() - t0 < seconds:
                app.processEvents()
                time.sleep(0.02)
                if cond():
                    return
            raise AssertionError(f"timeout: breaks {breaks} calls {calls} {w.output.toPlainText()[-500:]}")
        ed = w.open_code(m).editor
        ed.goto_line(4)
        w.toggle_breakpoint()                   # Set rs = cn.Execute(...)
        w.run_start()
        pump_until(lambda: breaks and w.runner.state == "break")
        assert breaks[0][1:] == (4, "bp"), breaks
        w.debug_step("step")                    # F8: the T-SQL Debugger opens on lbt64_outer 2, 'Pear'
        pump_until(lambda: calls and w.tsql_windows)
        assert calls[0][1] == "exec lbt64_outer 2, 'Pear', 0", calls
        dw = w.tsql_windows[-1]
        assert dw.session.state == "break" and dw.session.safe and dw.current_line() == 4
        assert dw.session.locals()[:2] == [("@n", "int", 2), ("@name", "varchar(30)", "Pear")]
        assert dw.st_mode.text() == "Runtime Mode" and dw.output.toPlainText() == ""     # (VB6: nothing written)
        dw.step_into()
        dw.go()
        assert dw.session.ret_value == 4 and dw.output.toPlainText() == ""
        pump_until(lambda: not dw.isVisible())          # (VB6: the window closes itself at the end)
        pump_until(lambda: len(breaks) >= 2 and w.runner.state == "break")
        assert breaks[1][1:] == (5, "step"), (breaks, dets)
        w.run_start()
        wait(w)
        assert open(out).read().strip() == "qty 5", open(out).read()    # (the program's own call: 4 + 1)
        dw.close()
    finally:
        os.environ.pop("LBSTUDIO_NO_EC", None)
        w.S["tsql_server_mode"] = "auto"
        done(w)


TSQL64E = """Sub Main()
    Dim cn As Object, rs As Object, f As Integer, s As String, cm As Object
    Set cn = CreateObject("ADODB.Connection")
    cn.Open "%CS%"
    Set rs = cn.Execute("exec lbt64_spid 7")
    Do While rs.State = 0: Set rs = rs.NextRecordset: Loop
    s = "spid " & rs.Fields(0).Value
    rs.Close
    Set cm = CreateObject("ADODB.Command")
    Set cm.ActiveConnection = cn
    cm.CommandType = 4
    cm.CommandText = "lbt64_spid"
    cm.Parameters.Append cm.CreateParameter("@n", 3, 1, , 8)
    Set rs = cm.Execute
    Do While rs.State = 0: Set rs = rs.NextRecordset: Loop
    s = s & " " & rs.Fields(0).Value
    rs.Close
    Set rs = cn.Execute("select count(*) from lbt64_runs")
    s = s & " runs " & rs.Fields(0).Value
    f = FreeFile
    Open "%OUT%" For Output As #f
    Print #f, s
    Close #f
    cn.Close
End Sub
"""


def t_tsql64e(d):
    """64d in the server mode (Phase 64 part 4): SQL Server debugs the PROGRAM's own call, as VB6 does it (VB6 oracle,
    WinXP DEV, VB-TESTS/DEV-64D fwd64d-2.log / sql64d-2.log: VBSDIDB runs select @@SPID, select @@SERVERNAME and
    sp_sdidebug 'on' on the program's connection, the program's call is stepped, sp_sdidebug 'off' after it). The
    debugger opens on any call of the program run from the IDE (VB6: no F8 needed with "Automatically step into
    Stored Procedures"), stops at the first statement ("Runtime Mode", no output), steps, Go, closes itself at the end;
    the procedure runs ONCE, on the program's connection (its @@SPID = the SPID SQL Server debugged; one row in
    lbt64_runs - no rehearsal), and the program gets its own results. LBVC_SQLSERVER and LBVC_SDIRELAY=1 (lbsdicli.exe
    registered on the SQL Server machine)"""
    cs = _tsql_server()
    if cs is None or os.environ.get("LBVC_SDIRELAY") != "1":
        print("     (no LBVC_SQLSERVER / LBVC_SDIRELAY=1: not run)")
        return
    _tsql_setup(cs)
    from lbstudio import tdsclient as T
    h = T.parse_connect(cs)
    c = T.TdsConnection(*h[:5])
    for b in ("if object_id('lbt64_spid') is not null drop procedure lbt64_spid",
              "if object_id('lbt64_runs') is not null drop table lbt64_runs",
              "create table lbt64_runs (spid int not null, n int null)",
              "create procedure lbt64_spid @n int\nas\n\tdeclare @s int\n\tselect @s = @@spid\n"
              "\tinsert lbt64_runs values (@s, @n)\n\tselect @s as s\n\treturn @n"):
        assert not [r for r in c.batch(b) if r.kind == "msg" and r.severity > 10], b
    out = os.path.join(d, "out.txt")
    os.environ["LBSTUDIO_NO_EC"] = "1"
    w = MainWindow()
    w.show()
    w.S["tsql_server_mode"] = "auto"
    try:
        w.tsql_loaded = True
        w.apply_addins()
        p = w.project
        w.add_module("Module")
        m = p.module("Module1")
        code(w, m, TSQL64E.replace("%CS%", cs).replace("%OUT%", out.replace("\\", "\\\\")))
        p.vbp.set("Startup", "Sub Main", quote=True)
        saves(os.path.join(d, "Form1.frm"), os.path.join(d, "Module1.bas"), os.path.join(d, "T64E.vbp"))
        assert w.save_project()
        calls = []
        w.runner.sql_call.connect(lambda f: calls.append(f))

        def pump_until(cond, seconds=60):
            t0 = time.time()
            while time.time() - t0 < seconds:
                app.processEvents()
                time.sleep(0.02)
                if cond():
                    return
            raise AssertionError(f"timeout: calls {calls} {w.output.toPlainText()[-500:]}")
        w.run_start()                           # F5, no breakpoint: the debugger opens on the program's call (VB6)
        pump_until(lambda: calls and w.tsql_windows and w.tsql_windows[-1].session is not None and
                   w.tsql_windows[-1].session.state == "break")
        assert calls[0][1] == "exec lbt64_spid 7", calls
        dw = w.tsql_windows[-1]
        s = dw.session
        assert s.mode_name == "server" and s.attach_fn is not None and s.c is None     # (no connection of its own)
        assert dw.st_mode.text() == "Runtime Mode" and dw.output.toPlainText() == "" and dw.current_line() == 4
        assert s.locals()[0][0::2] == ("@n", 7), s.locals()
        spid = s.spid
        dw.step_into()
        assert dw.current_line() == 5 and s.locals()[1][0::2] == ("@s", spid), s.locals()
        dw.go()
        pump_until(lambda: not dw.isVisible())          # (VB6: the window closes itself at the end)
        # the same procedure through an ADO Command (adCmdStoredProc: "{call lbt64_spid(?)}", an RPC - the VB6
        # oracle's form): the debugger again on the program's call
        pump_until(lambda: len(calls) > 1 and w.tsql_windows and w.tsql_windows[-1] is not dw and
                   w.tsql_windows[-1].session is not None and w.tsql_windows[-1].session.state == "break")
        assert calls[1][1].replace(" ", "").lower() == "{calllbt64_spid(?)}" and calls[1][2:] == ["8"], calls
        dwc = w.tsql_windows[-1]
        assert dwc.session.attach_fn is not None and dwc.current_line() == 4 and dwc.session.spid == spid
        assert dwc.session.locals()[0][0::2] == ("@n", 8), dwc.session.locals()
        dwc.go()
        pump_until(lambda: not dwc.isVisible())
        wait(w)
        got = open(out).read().strip()
        assert got == f"spid {spid} {spid} runs 2", (got, spid)   # (the program's own calls, once each: no rehearsal)
        rows = [r for r in c.batch("select spid, n from lbt64_runs") if r.kind == "rows"][0].rows
        assert [tuple(r) for r in rows] == [(spid, 7), (spid, 8)], rows
        # "LinBASIC Studio" (the client stepper): the rehearsal as before - the debugger's run rolled back, then the
        # program's own call
        c.batch("delete lbt64_runs")
        w.S["tsql_server_mode"] = "client"
        calls.clear()
        w.run_start()
        pump_until(lambda: calls and w.tsql_windows and w.tsql_windows[-1] is not dw and
                   w.tsql_windows[-1].session is not None and w.tsql_windows[-1].session.state == "break")
        dw2 = w.tsql_windows[-1]
        assert dw2.session.mode_name == "client" and dw2.session.safe and dw2.current_line() == 4
        dw2.go()
        pump_until(lambda: not dw2.isVisible())
        pump_until(lambda: len(calls) > 1 and w.tsql_windows and w.tsql_windows[-1] is not dw2 and
                   w.tsql_windows[-1].session is not None and w.tsql_windows[-1].session.state == "break")
        dw3 = w.tsql_windows[-1]
        dw3.go()
        pump_until(lambda: not dw3.isVisible())
        wait(w)
        got = open(out).read().strip()
        assert got.endswith(" runs 2"), got             # (the rehearsals rolled back: the program's two rows)
    finally:
        os.environ.pop("LBSTUDIO_NO_EC", None)
        w.S["tsql_server_mode"] = "auto"
        done(w)
        c.batch("drop procedure lbt64_spid")
        c.batch("drop table lbt64_runs")
        c.close()


def t_remote65(d):
    """Phase 65: Tools > Client Registration... and Remote Automation Connection Manager... (after Spy...), the
    clireg dialog through the IDE (the keys in the registry file of LinBASIC Studio), the racmgr window, and the
    Package and Deployment Wizard's Remote Servers page (only when the package has a .vbr; its settings kept)"""
    from PyQt6.QtWidgets import QDialog
    from lbstudio import clireg, pdwizard as PW
    from lbvc import package as P
    regf = os.path.join(d, "registry.reg")
    os.environ["LBVC_REMOTE_REGISTRY"] = regf
    w = MainWindow()
    w.show()
    try:
        from PyQt6.QtWidgets import QMenu
        acts = next(m for m in w.menuBar().findChildren(QMenu) if w.a_spy in m.actions()).actions()
        i = acts.index(w.a_spy)
        assert acts[i + 1] is w.a_clireg and acts[i + 2] is w.a_racmgr
        assert w.a_clireg.text() == "Client Re&gistration..." and \
            w.a_racmgr.text() == "Remote Automation Co&nnection Manager..."
        src = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "comsrv", "expected")
        vbr = os.path.join(d, "RaSrv65.VBR")
        shutil.copy(os.path.join(src, "rsf65-rasrv.VBR"), vbr)
        open(os.path.join(d, "RaSrv65.TLB"), "wb").write(
            bytes.fromhex(open(os.path.join(src, "rsf65-rasrv.tlb.hex")).read().replace("\n", "")))
        real_exec = QDialog.exec

        def fake_exec(dlg):
            if hasattr(dlg, "addr"):            # the Remote Transport dialog: an address typed, OK
                dlg.addr.setText("SRV65")
                i = dlg.proto.findText("ncacn_ip_tcp")
                dlg.proto.setCurrentIndex(i)
                return 1
            return real_exec(dlg)
        QDialog.exec = fake_exec
        try:
            o = w.client_registration(vbr)
        finally:
            QDialog.exec = real_exec
        assert o is not None and o.server == "SRV65" and not o.dcom
        text = open(regf, encoding="utf-8").read()
        assert "[HKEY_CLASSES_ROOT\\CLSID\\{8FADDAFE-D48D-4B36-89A0-C5E5984A9892}\\NetworkAddress]" in text, text[:400]
        assert '@="SRV65"' in text and "autprx32.dll" in text and "TypeLib\\{C4A60808" in text
        rw = w.remote_connection_manager()
        names = [rw.list.item(k).text() for k in range(rw.list.count())]
        assert "RaSrv65.CCalc65" in names, names[:10]
        rw.list.setCurrentRow(names.index("RaSrv65.CCalc65"))
        assert rw.state_label.text() == "Remote:  Remote Automation" and rw.addr.currentText() == "SRV65"
        rw.close()
        # the wizard: no .vbr - the Remote Servers page is passed over
        w.project.path = os.path.join(d, "Project1.vbp")
        pw = PW.PackageWizard(w, w.project)
        pw.files = [P.PackageFile("/x/Project1", "Project1", "program")]
        assert not pw.remote_files()
        pw.go(2)
        pw.leave_files = lambda: None
        pw.next()
        assert pw.stack.currentIndex() == 4 and pw.windowTitle().endswith("Package Format")
        pw.back()
        assert pw.stack.currentIndex() == 2
        # with RaSrv65.VBR: the page, its settings
        pw.files.append(P.PackageFile(vbr, "RaSrv65.VBR", "added"))
        pw.next()
        assert pw.stack.currentIndex() == 3 and pw.windowTitle().endswith("Remote Servers")
        t = pw.rtable
        assert t.rowCount() == 1 and t.item(0, 0).text() == "RaSrv65.VBR"
        assert [t.horizontalHeaderItem(k).text() for k in range(5)] == ["Name", "Net Address", "Connection Type",
                                                                         "Protocol", "Authentication"]
        t.item(0, 1).setText("SERVER9")
        t.cellWidget(0, 2).setCurrentText("DCOM")
        assert not t.cellWidget(0, 3).isEnabled()
        pw.next()
        assert pw.remote == {"rasrv65.vbr": ("RaSrv65.VBR", "SERVER9", "DCOM", "ncacn_ip_tcp", 1)}, pw.remote
        assert P.format_remote(pw.remote["rasrv65.vbr"]) == "RaSrv65.VBR|SERVER9|DCOM|ncacn_ip_tcp|1"
        assert P.parse_remote("RaSrv65.VBR|SERVER9|DCOM|ncacn_ip_tcp|1") == pw.remote["rasrv65.vbr"]
        pw.reject()
    finally:
        os.environ.pop("LBVC_REMOTE_REGISTRY", None)
        done(w)


def t_automgr65(d):
    """Phase 65 part 2: Tools > Automation Manager... (after the Connection Manager); on Linux its window (port, the
    endpoint mapper, clients without authentication, accounts, folders, Start, Client Access, the log) started and
    stopped with lbautmgr (built into the cache folder of the test), its settings kept; on Windows lbautmgr.exe"""
    from lbstudio import automgr
    from PyQt6.QtWidgets import QMenu, QApplication
    w = MainWindow()
    w.show()
    old = {k: os.environ.get(k) for k in ("XDG_CACHE_HOME",)}
    try:
        acts = next(m for m in w.menuBar().findChildren(QMenu) if w.a_spy in m.actions()).actions()
        i = acts.index(w.a_racmgr)
        assert acts[i + 1] is w.a_automgr and w.a_automgr.text() == "A&utomation Manager...", w.a_automgr.text()
        if os.name == "nt":
            assert automgr.windows_exe() and automgr.windows_exe().lower().endswith("lbautmgr.exe")
            return
        os.environ["XDG_CACHE_HOME"] = os.path.join(d, "cache")     # (the settings: the tests' config folder)
        am = w.automation_manager()
        assert am is not None and am.windowTitle() == "Automation Manager" and am.start_btn.text() == "&Start"
        assert am.port_box.specialValueText() == "a free one" and not am.anon.isChecked()
        am.anon.setChecked(True)
        am.toggle()
        t0 = time.time()
        while time.time() - t0 < 300 and not (am.port and am.running()):
            QApplication.processEvents()
            time.sleep(0.05)
        assert am.running() and am.port, am.status.text()
        assert am.status.text().startswith(f"Running: port {am.port}") and am.start_btn.text() == "&Stop"
        for _ in range(20):
            QApplication.processEvents()
            time.sleep(0.05)
        assert "clients without authentication too" in am.log.toPlainText(), am.log.toPlainText()
        am.toggle()
        assert not am.running() and am.status.text().startswith("Stopped")
        s = automgr.load_settings()
        assert s["anonymous"] is True and s["port"] == 0, s
        am.close()
    finally:
        for k, v in old.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v
        done(w)


def t_osp66(d):
    """Phase 66: the Microsoft OLE DB Simple Provider 1.5 Library - the runtime's own (no file of it on the computer):
    in References (not MISSING, VB6's lcid 409 in the line it adds), IntelliSense and the Object Browser have
    OLEDBSimpleProvider and its listener; the code window of a class that Implements it lists the interface in the
    Object box and its members in the Procedure box, and a member chosen gets the procedure VB6 writes (the headers of
    the MSDN sample MyOSPObj.cls); the ones the class has are bold"""
    pdir = os.path.join(d, "p")
    os.makedirs(pdir)
    vbp = os.path.join(pdir, "Osp.vbp")
    with open(vbp, "w", encoding="cp1252", newline="\r\n") as f:
        f.write("Type=OleDll\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\"
                "stdole2.tlb#OLE Automation\nReference=*\\G{E0E270C2-C0BE-11D0-8FE4-00A0C90A6341}#1.5#409#C:\\Windows\\"
                "system32\\simpdata.tlb#Microsoft OLE DB Simple Provider 1.5 Library\nClass=COsp; COsp.cls\n"
                "Startup=\"(None)\"\nName=\"OspIde\"\n")
    with open(os.path.join(pdir, "COsp.cls"), "w", encoding="cp1252", newline="\r\n") as f:
        f.write("VERSION 1.0 CLASS\nBEGIN\n  MultiUse = -1  'True\nEND\nAttribute VB_Name = \"COsp\"\n"
                "Attribute VB_Exposed = True\nOption Explicit\nImplements OLEDBSimpleProvider\n")
    w = MainWindow()
    w.open_project(vbp)
    from lbstudio.references import ReferencesDialog
    dlg = ReferencesDialog(w, w.project, w.group)
    x = next(i for i in dlg.items if i["desc"] == "Microsoft OLE DB Simple Provider 1.5 Library")
    assert x["checked"] and not x.get("missing"), x
    from lbstudio.intellisense import IntelliSense
    eng = IntelliSense(w.project)
    assert "MSDAOSP" in eng.tl.libs, sorted(eng.tl.libs)
    names = [m.name for m in eng.tl.members("MSDAOSP.OLEDBSimpleProvider")]
    assert {"getRowCount", "getColumnCount", "getRWStatus", "getVariant", "setVariant", "getLocale", "deleteRows",
            "insertRows", "find", "isAsync", "getEstimatedRows", "stopTransfer", "addOLEDBSimpleProviderListener",
            "removeOLEDBSimpleProviderListener"} <= set(names), names
    names = [m.name for m in eng.tl.members("MSDAOSP.OLEDBSimpleProviderListener")]
    assert {"aboutToChangeCell", "cellChanged", "aboutToDeleteRows", "deletedRows", "aboutToInsertRows",
            "insertedRows", "rowsAvailable", "transferComplete"} <= set(names), names
    ob = w.object_browser()
    assert "MSDAOSP" in ob.library_names(), ob.library_names()
    assert ob.set_library("MSDAOSP")
    assert {"OLEDBSimpleProvider", "OLEDBSimpleProviderListener", "OSPFORMAT", "OSPRW", "OSPFIND", "OSPCOMP",
            "OSPXFER"} <= set(ob.class_names()), ob.class_names()
    assert ob.select_class("OLEDBSimpleProvider") and ob.select_member("getVariant"), ob.member_names()
    t = ob.details_text().replace("\xa0", " ").splitlines()
    assert t[0] == "Function getVariant(iRow As Long, iColumn As Long, format As OSPFORMAT)" and \
        t[1].strip() == "Member of MSDAOSP.OLEDBSimpleProvider", t
    assert ob.select_class("OSPFIND") and ob.select_member("OSPFIND_UPCASESENSITIVE")
    assert ob.details_text().replace("\xa0", " ").splitlines()[0] == "Const OSPFIND_UPCASESENSITIVE = 3"
    cw = w.open_code(w.project.module("COsp"))
    objs = [cw.obj_box.itemText(i) for i in range(cw.obj_box.count())]
    assert objs == ["(General)", "Class", "OLEDBSimpleProvider"], objs
    cw._fill_procs("OLEDBSimpleProvider")
    procs = [cw.proc_box.itemText(k) for k in range(cw.proc_box.count())]
    assert procs[0] == "addOLEDBSimpleProviderListener" and len(procs) == 14, procs
    cw.obj_box.setCurrentIndex(2)
    cw._object_chosen(2)                        # VB6: the first member
    for mem in ("getRWStatus", "setVariant", "isAsync", "find"):
        cw._proc_chosen(procs.index(mem))
    text = cw.shown_text()
    for head in ("Private Sub OLEDBSimpleProvider_addOLEDBSimpleProviderListener(ByVal pospIListener As "
                 "MSDAOSP.OLEDBSimpleProviderListener)",
                 "Private Function OLEDBSimpleProvider_getRWStatus(ByVal iRow As Long, ByVal iColumn As Long) As "
                 "MSDAOSP.OSPRW",
                 "Private Sub OLEDBSimpleProvider_setVariant(ByVal iRow As Long, ByVal iColumn As Long, ByVal format As "
                 "MSDAOSP.OSPFORMAT, ByVal Var As Variant)",
                 "Private Function OLEDBSimpleProvider_isAsync() As Long",
                 "Private Function OLEDBSimpleProvider_find(ByVal iRowStart As Long, ByVal iColumn As Long, ByVal val As "
                 "Variant, ByVal findFlags As MSDAOSP.OSPFIND, ByVal compType As MSDAOSP.OSPCOMP) As Long"):
        assert head in text, (head, text)
    cw._fill_procs("OLEDBSimpleProvider")      # the ones it has: bold
    from PyQt6.QtCore import Qt as _Qt
    k = [cw.proc_box.itemText(i) for i in range(cw.proc_box.count())].index("setVariant")
    f = cw.proc_box.itemData(k, _Qt.ItemDataRole.FontRole)
    assert f is not None and f.bold()
    done(w)


def t_msmq67(d):
    """Phase 67: the Microsoft Message Queue 4.0 Object Library - the runtime's own (no file of it on the computer):
    in References (not MISSING), IntelliSense and the Object Browser have its classes, members and constants; the code
    window of a class with WithEvents ev As MSMQEvent lists Arrived / ArrivedError and writes VB6's headers"""
    pdir = os.path.join(d, "p")
    os.makedirs(pdir)
    vbp = os.path.join(pdir, "Mq.vbp")
    with open(vbp, "w", encoding="cp1252", newline="\r\n") as f:
        f.write("Type=Exe\nReference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\"
                "stdole2.tlb#OLE Automation\nReference=*\\G{D7D6E071-DCCD-11D0-AA4B-0060970DEBAE}#4.0#0#C:\\Windows\\"
                "system32\\mqoa.tlb#Microsoft Message Queue 4.0 Object Library\nClass=CListen; CListen.cls\n"
                "Startup=\"Sub Main\"\nName=\"MqIde\"\n")
    with open(os.path.join(pdir, "CListen.cls"), "w", encoding="cp1252", newline="\r\n") as f:
        f.write("VERSION 1.0 CLASS\nBEGIN\n  MultiUse = -1  'True\nEND\nAttribute VB_Name = \"CListen\"\n"
                "Option Explicit\nPrivate WithEvents ev As MSMQEvent\n")
    w = MainWindow()
    w.open_project(vbp)
    from lbstudio.references import ReferencesDialog
    dlg = ReferencesDialog(w, w.project, w.group)
    x = next(i for i in dlg.items if i["desc"] == "Microsoft Message Queue 4.0 Object Library")
    assert x["checked"] and not x.get("missing"), x
    from lbstudio.intellisense import IntelliSense
    eng = IntelliSense(w.project)
    assert "MSMQ" in eng.tl.libs, sorted(eng.tl.libs)
    names = {m.name for m in eng.tl.members("MSMQ.MSMQQueue")}
    assert {"Receive", "Peek", "PeekNext", "PeekCurrent", "ReceiveCurrent", "EnableNotification", "Reset", "Close",
            "IsOpen2", "Handle", "Purge"} <= names and "IsOpen" not in names, sorted(names)
    names = {m.name for m in eng.tl.members("MSMQ.MSMQMessage")}
    assert {"Body", "Label", "Priority", "Delivery", "AppSpecific", "CorrelationId", "ResponseQueueInfo", "Ack",
            "Journal", "MaxTimeToReachQueue", "MaxTimeToReceive", "Send"} <= names, sorted(names)
    ob = w.object_browser()
    assert "MSMQ" in ob.library_names(), ob.library_names()
    assert ob.set_library("MSMQ")
    assert {"MSMQQueueInfo", "MSMQQueue", "MSMQMessage", "MSMQEvent", "MSMQQuery", "MSMQTransactionDispenser",
            "MSMQCoordinatedTransactionDispenser", "MSMQApplication", "MQACCESS", "MQSHARE", "MQERROR",
            "MQMSGCURSOR"} <= set(ob.class_names()), ob.class_names()
    assert ob.select_class("MQERROR") and ob.select_member("MQ_ERROR_IO_TIMEOUT"), ob.member_names()
    assert ob.details_text().replace("\xa0", " ").splitlines()[0] == "Const MQ_ERROR_IO_TIMEOUT = -1072824293 (&HC00E001B)" \
        or ob.details_text().replace("\xa0", " ").splitlines()[0].startswith("Const MQ_ERROR_IO_TIMEOUT = "), ob.details_text()
    assert ob.select_class("MQACCESS") and ob.select_member("MQ_PEEK_ACCESS")
    assert ob.details_text().replace("\xa0", " ").splitlines()[0] == "Const MQ_PEEK_ACCESS = 32 (&H20)" or \
        ob.details_text().replace("\xa0", " ").splitlines()[0].startswith("Const MQ_PEEK_ACCESS = 32"), ob.details_text()
    cw = w.open_code(w.project.module("CListen"))
    objs = [cw.obj_box.itemText(i) for i in range(cw.obj_box.count())]
    assert "ev" in objs, objs
    cw._fill_procs("ev")
    procs = [cw.proc_box.itemText(k) for k in range(cw.proc_box.count())]
    assert procs == ["Arrived", "ArrivedError"], procs
    cw.obj_box.setCurrentIndex(objs.index("ev"))
    cw._object_chosen(objs.index("ev"))         # VB6: the first event
    cw._proc_chosen(procs.index("ArrivedError"))
    text = cw.shown_text()
    for head in ("Private Sub ev_Arrived(ByVal Queue As Object, ByVal Cursor As Long)",
                 "Private Sub ev_ArrivedError(ByVal Queue As Object, ByVal ErrorCode As Long, ByVal Cursor As Long)"):
        assert head in text, (head, text)
    done(w)



def t_vcm68(d):
    """Phase 68: the Visual Component Manager writes VB6's VCM.MDB (a repository of our own in its shape, made by the
    runtime's DAO: tests/ide/vcm68/minirepo.py): read-only by default; with Tools > Options' setting each action is one
    transaction of the runtime's Jet (lbdbinfo -jet-edit) with a backup before the first write: New Folder, Rename,
    Publish (rows, cabinet), Properties (a keyword no item has deleted), Copy / Cut / Paste, Add to project (Usage
    Count), Delete, Delete Folder; a file another program has open exclusively is not written; a failed transaction
    leaves the file as it was; items go .lbvcm -> VCM.MDB and back through the VCM window; with the oracle there
    (VB-TESTS/DEV-68), the rows of its ten actions = VB6's VCM's"""
    import shutil
    import subprocess
    sys.path.insert(0, os.path.join(HERE, "vcm68"))
    import minirepo
    from lbstudio import vcmrepo as R, vcmmdb as M, rtobj
    from lbstudio.jetlite import JetFile
    mdb = os.path.join(d, "VCM.MDB")
    minirepo.make(mdb)
    for x in (mdb + ".lbdb", mdb + ".lbdb-journal"):
        if os.path.exists(x):
            os.remove(x)
    orig = open(mdb, "rb").read()
    rows = lambda t: list(JetFile(mdb).rows(t))
    # ---- read-only by default (as Phase 60)
    r = R.open_repository(mdb)
    assert r.read_only and [r.folder_name(f) for f in r.subfolders(r.root())] == ["COM Servers", "HTML", "Visual Basic"]
    assert r.keywords() == ["Basic", "Project"], r.keywords()
    try:
        r.new_folder(r.root(), "x")
        raise AssertionError("a read-only VCM.MDB was written")
    except R.RepoError:
        pass
    assert open(mdb, "rb").read() == orig
    # ---- writable: New Folder (a new site, numbers 1, 3 ...; the top folder hangs from VisualComponentManager98)
    bdir = os.path.join(d, "backups")
    r = R.open_repository(mdb, True, bdir)
    assert not r.read_only
    fid = r.new_folder(r.root(), "LinBASIC 68")
    assert r.backup and os.path.dirname(r.backup) == bdir and open(r.backup, "rb").read() == orig
    sites = rows("RTblSites")
    assert len(sites) == 18 and max(s["SiteID"] for s in sites) == 0x11
    fo = r.foid[fid]
    assert fo == "1100000001000000", fo
    rel = [x for x in rows("RTblRelships") if x["DstID"].hex() == fo]
    assert len(rel) == 1 and rel[0]["OrgID"].hex() == M.ROOT and rel[0]["RelTypeID"].hex() == M.R_TOP
    assert rel[0]["DstName"] == "LinBASIC 68" and rel[0]["Z_RelFlags_Z"] == 2
    ver = [x for x in rows("RTblVersions") if x["IntID"].hex() == fo][0]
    assert ver["VerIntID"].hex() == "1100000002000000" and ver["TypeID"].hex() == M.FOLDER
    assert not [x for x in os.listdir(d) if x.endswith((".lbnew", ".lbdb-lock"))], os.listdir(d)
    # ---- Publish: the item, its own type object, a new keyword, the files (ordered), the container and its cabinet
    src = os.path.join(d, "src")
    os.makedirs(src)
    bas, txt = os.path.join(src, "Module1.bas"), os.path.join(src, "Notes68.txt")
    with open(bas, "wb") as f:
        f.write(b'Attribute VB_Name = "Module1"\r\nOption Explicit\r\n\r\nPublic Sub Hello68()\r\nEnd Sub\r\n')
    with open(txt, "wb") as f:
        f.write(b"Notes of Phase 68\r\n" * 3000)            # (more than one block of 32 KB)
    iid = r.publish(fid, "LBModule", "VB Module Template", [bas, txt], "LinBASIC", "A module of Phase 68.",
                    ["Basic", "LB68"], has_source=True)
    m = M.VcmMdb(mdb).load()
    io = r.ioid[iid]
    assert io == "1100000003000000" and m.types[io] == "0d0000003d270000", (io, m.types.get(io))
    tobj = m.out(io, M.R_TYPE)
    assert len(tobj) == 1 and m.names[tobj[0]] == "VB Module Template" and m.types[tobj[0]] == M.TYPEOBJ
    files = m.out(io, M.R_FILE)
    assert [m.row("GenSurrogate", f)["URL"] for f in files] == ["Module1.bas", "Notes68.txt"]
    assert [x["Z_RelFlags_Z"] for x in m.rels if x["OrgID"] == io and x["RelTypeID"] == M.R_FILE] .count(1) == 2
    cf = m.row("VcmComponentContainerFile", files[0])
    assert cf["SourceFileName"] == "Module1.bas" and cf["SourcePath"] == os.path.abspath(bas) and cf["InstallationType"] == ""
    pub = m.row("VcmPublish", io)
    assert pub["DatePublished"] == M.ole_date() and pub["UsageCount"] == 0 and pub["HasSourceCode"] == 1
    assert m.row("RTblSumInfo", io)["ShortDesc"] == "A module of Phase 68." and m.row("RTblSumInfo", io)["Author"] == "LinBASIC"
    kw = m.keyword_id("LB68")
    assert kw and kw in m.out(m.keyword_folder(), "0100000022000000") and kw in m.out(io, M.R_KEYWORD)
    r2 = R.open_repository(mdb)
    it = r2.items(r2.find_folder("LinBASIC 68"))[0]
    assert (it.name, it.type, it.keywords, it.files, it.author, it.description, it.has_source) == (
        "LBModule", "VB Module Template", ["Basic", "LB68"], ["Module1.bas", "Notes68.txt"], "LinBASIC",
        "A module of Phase 68.", 1), vars(it)
    out = r2.extract(it.id, os.path.join(d, "out1"))
    assert [open(p, "rb").read() for p in out] == [open(bas, "rb").read(), open(txt, "rb").read()]
    # ---- Properties: the description, a keyword taken away (no other item has it: deleted), Rename
    r.update_item(iid, description="Edited.", keywords=["Basic"], annotations="26/12/2026:LinBASIC\r\nNote\r\n")
    m = M.VcmMdb(mdb).load()
    assert m.keyword_id("LB68") is None and "LB68" not in m.names.values()
    assert m.row("RTblSumInfo", io)["ShortDesc"] == "Edited."
    assert m.row("VcmPublish", io)["UserAnnotations"] == "26/12/2026:LinBASIC\r\nNote\r\n"
    r.update_item(iid, name="LBMod2")
    assert [x["DstName"] for x in rows("RTblRelships") if x["DstID"].hex() == io and x["DstName"]] == ["LBMod2"]
    # ---- Copy / Paste (VB6: no SourcePath, RepublishedByAuthor ""), Cut / Paste (a copy, then the delete), Usage Count
    html, com = r.find_folder("HTML"), r.find_folder("COM Servers")
    nid = r.copy_item(iid, html)
    m = M.VcmMdb(mdb).load()
    no = r.ioid[nid]
    assert m.row("VcmComponentContainerFile", m.out(no, M.R_FILE)[0])["SourcePath"] is None
    assert m.row("VcmPublish", no)["RepublishedByAuthor"] == ""
    old = no
    r.move_item(nid, com)
    m = M.VcmMdb(mdb).load()
    assert r.ioid[nid] != old and old not in m.names and m.parent_of(r.ioid[nid]) == r.foid[com]
    r2 = R.open_repository(mdb)
    assert [i.name for i in r2.items(r2.find_folder("COM Servers"))] == ["LBMod2"] and not r2.items(r2.find_folder("HTML"))
    it2 = r2.items(r2.find_folder("COM Servers"))[0]
    assert it2.files == ["Module1.bas", "Notes68.txt"] and it2.description == "Edited."
    r.used(iid)
    assert M.VcmMdb(mdb).load().row("VcmPublish", io)["UsageCount"] == 1
    r.delete_item(nid)
    r2 = R.open_repository(mdb)
    assert not r2.items(r2.find_folder("COM Servers"))
    # ---- held by another program (the exclusive Open of the runtime's DAO): not written, the file unchanged
    before = open(mdb, "rb").read()
    srv = rtobj.Server()
    try:
        db = srv.create("DAO.DBEngine.36").call("OpenDatabase", mdb, True)
        try:
            r.new_folder(r.root(), "Not written")
            raise AssertionError("written while another program had it exclusively")
        except R.RepoError as e:
            assert "exclusively" in str(e) or "already in use" in str(e), str(e)
        db.call("Close")
    finally:
        srv.close()
    for x in (mdb + ".lbdb", mdb + ".lbdb-journal"):
        if os.path.exists(x):
            os.remove(x)
    assert open(mdb, "rb").read() == before
    assert "Not written" not in [r.folder_name(f) for f in r.subfolders(r.root())]
    # ---- a transaction that fails (a row that is not there) leaves the file as it was
    ops = os.path.join(d, "bad.ops")
    with open(ops, "w") as f:
        f.write("T RTblNamedObj\nU #1 IntID=x%s | Name=t%s\nD #1 IntID=x0000000000000000\n" % (io, "x".encode().hex()))
    p = subprocess.run([M.tool(), "-jet-edit", mdb, ops], capture_output=True, text=True)
    assert p.returncode == 1 and "0 rows of RTblNamedObj match, not 1" in p.stderr, p.stderr
    assert open(mdb, "rb").read() == before
    # ---- Rename / Delete of the folder (with its item)
    r.rename_folder(fid, "LB 68")
    assert M.VcmMdb(mdb).load().names[fo] == "LB 68"
    r.delete_folder(fid)
    m = M.VcmMdb(mdb).load()
    assert fo not in m.names and io not in m.names and not m.row("VcmPublish", io)
    # ---- the VCM window: Tools > Options allows it; items .lbvcm -> VCM.MDB and back
    from lbstudio import paths
    lpath = os.path.join(paths.config_dir(), "vcm.lbvcm")
    had_local = os.path.exists(lpath)
    w = MainWindow()
    w._vcm_quiet = True
    saved = {k: w.S[k] for k in ("vcm_templates_asked", "vcm_repositories", "vcm_mdb_write")}
    from lbstudio.dialogs import OptionsDialog
    od = OptionsDialog(w)                       # Tools > Options: the setting (off by default)
    assert od.vcm_mdb_write.text() == "Visual Component Manager: write to VB6's VCM.MDB"
    assert not od.vcm_mdb_write.isChecked()
    od.vcm_mdb_write.setChecked(True)
    od._ok()
    assert w.S["vcm_mdb_write"] is True
    v = w.show_vcm()
    rr = v.open_repository(mdb)
    assert rr is not None and not rr.read_only
    local = v.repos[0]
    lf = local.find_folder("Visual Basic", "Templates", "Modules")
    lid = local.publish(lf, "LocalMod68", "VB Module Template", [bas], "me", "From the Local Database.", ["Basic"],
                        has_source=True)
    v.clip = ("copy", local, "item", lid)
    assert v.select_folder("Visual Basic", "Projects", repo=rr)
    v.paste()
    r2 = R.open_repository(mdb)
    it = r2.items(r2.find_folder("Visual Basic", "Projects"))[0]
    assert (it.name, it.type, it.files, it.description) == ("LocalMod68", "VB Module Template", ["Module1.bas"],
                                                            "From the Local Database."), vars(it)
    back = rr.items(rr.find_folder("Visual Basic", "Projects"))[0]
    v.clip = ("copy", rr, "item", back.id)
    assert v.select_folder("Visual Basic", "Templates", "Classes", repo=local)
    v.paste()
    got = local.item_by_name(local.find_folder("Visual Basic", "Templates", "Classes"), "LocalMod68")
    assert got is not None and local.file_data(got.id)[0][1] == open(bas, "rb").read()
    for k, x in saved.items():                  # (t_vcm60 expects the first time of the VCM)
        w.S[k] = x
    if hasattr(w.S, "save"):
        w.S.save()
    for r_ in v.repos:
        r_.close()
    if not had_local and os.path.exists(lpath):
        os.remove(lpath)
    done(w)
    # ---- the oracle (VB-TESTS/DEV-68: VB6's VCM.MDB before / after each action; not part of LinBASIC Studio)
    snap = "/mnt/STORE/VMShared/VB-TESTS/DEV-68/snap"
    if not os.path.isfile(os.path.join(snap, "s11-subfolder.MDB")):
        return

    def table_rows(path):
        db = JetFile(path)
        out = {}
        for t in ("RTblNamedObj", "RTblVersions", "RTblRelships", "RTblSites", "RTblSumInfo", "VcmPublish",
                  "GenSurrogate", "VcmComponentContainerFile", "VcmComponentContainer"):
            out[t] = sorted(repr(sorted((k, "<x>" if k in ("SiteGuid", "Cabinet") else
                                         (v.hex() if isinstance(v, bytes) else v)) for k, v in x.items()))
                            for x in db.rows(t))
        return out

    def diff(a, b):
        from collections import Counter
        return {t: (sorted((Counter(b[t]) - Counter(a[t])).elements()), sorted((Counter(a[t]) - Counter(b[t])).elements()))
                for t in a if a[t] != b[t]}
    ours = os.path.join(d, "ours.mdb")
    shutil.copy(os.path.join(snap, "s01-vcmopen.MDB"), ours)
    o = M.VcmMdb(ours)
    import datetime
    o.today = datetime.date(2026, 12, 26)      # (the day of the oracle)
    fl = [(n, open(p, "rb").read(), os.path.getmtime(p)) for n, p in
          (("Module1.bas", "/mnt/STORE/VMShared/VB-TESTS/DEV-68/src/p1/Module1.bas"),
           ("Notes68.txt", "/mnt/STORE/VMShared/VB-TESTS/DEV-68/src/p1/Notes68.txt"))]
    st = {}
    named = lambda n: next(k for k, x in o.load().names.items() if x == n and o.types.get(k) == M.FOLDER)
    steps = [("s02-newfolder", lambda: st.update(f=o.new_folder(M.ROOT, "New Folder"))),
             ("s03-renamefolder", lambda: o.rename(st["f"], "P68Folder")),
             ("s04-publish", lambda: st.update(i=o.publish(st["f"], "P68Module", "VB Module Template", fl, "user",
                                                           "Phase 68 test module.", ["Basic", "P68Key"], has_source=True,
                                                           source_paths={n: "C:\\p68\\p1\\" + n for n, _, _ in fl}))),
             ("s05-props", lambda: o.update_item(st["i"], description="Phase 68 test module. Edited.", keywords=["Basic"],
                                                 annotations="26/12/2026:user\r\nAnnotation 68\r\n" + "-" * 60)),
             ("s06-renameitem", lambda: o.update_item(st["i"], name="P68Mod2")),
             ("s07-copy", lambda: st.update(c=o.copy_item(st["i"], named("HTML")))),
             ("s08-move", lambda: st.update(c=o.move_item(st["c"], named("Visual Models")))),
             ("s09-delitem", lambda: o.delete_item(st["c"])),
             ("s10-delfolder", lambda: o.delete_folder(st["f"])),
             ("s11-subfolder", lambda: o.new_folder(named("Documents/Misc. Files"), "New Folder"))]
    po = pv = table_rows(ours)
    for name, fn in steps:
        fn()
        co, cv = table_rows(ours), table_rows(os.path.join(snap, name + ".MDB"))
        assert diff(po, co) == diff(pv, cv), (name, diff(po, co), diff(pv, cv))
        po, pv = co, cv


def t_vcm68b(d):
    """Phase 68 part 2: VB6's VCM.MDB gets a COM component as VB6's VCM publishes it: the type library of its primary
    file in the Repository's Type Information Model (ide/lbstudio/vcmtim.py: the library, interfaces, coclasses,
    members, accessors and properties, parameters, types, enum constants, record fields, the support / events of the
    coclasses), the item's GenSurrogate / GenNamedVersion, the VcmClassVersionPair of a registered file; Republish
    (the old container and link deleted, a new import, the dates); Cut / Paste of a folder (a new folder, copies of its
    items, the old one deleted). Our own servers: LinBASIC's compiler makes the type libraries of tests/ide/vcm68/srv
    and typ; with the oracle there (VB-TESTS/DEV-68 b00..b06), the rows of VB6's six actions = ours"""
    import shutil
    import datetime
    import re
    from collections import Counter
    sys.path.insert(0, os.path.join(HERE, "vcm68"))
    import minirepo
    from lbstudio import vcmrepo as R, vcmmdb as M, vcmtim as TIM, rtobj
    from lbstudio.jetlite import JetFile
    sys.path.insert(0, os.path.join(HERE, "..", "..", "compiler"))
    from lbvc import driver, comsrv
    tl = {}
    for sub, vbp in (("srv", "P68Srv.vbp"), ("typ", "P68Typ.vbp")):
        w = os.path.join(d, sub)
        shutil.copytree(os.path.join(HERE, "vcm68", sub), w)
        csrc, _ = driver.compile_project([os.path.join(w, vbp)], "cp1252", com_syskind=1)
        tl[sub] = os.path.join(d, vbp[:-4] + ".tlb")
        comsrv.write_tlb(comsrv.build(csrc.comp, csrc.project, 1), tl[sub])
    mdb = os.path.join(d, "VCM.MDB")
    minirepo.make(mdb)
    for x in (mdb + ".lbdb", mdb + ".lbdb-journal"):
        if os.path.exists(x):
            os.remove(x)
    old_dec = TIM.DECIMAL
    TIM.DECIMAL = ","                           # (VB6's defaults in the regional settings: the VM's decimal comma)
    try:
        fl = lambda p: (os.path.basename(p), open(p, "rb").read(), os.path.getmtime(p))
        m = M.VcmMdb(mdb, backup_dir=os.path.join(d, "bk"))
        m.today = datetime.date(2026, 12, 26)
        m.load()
        folder = lambda n: next(o for o, x in m.load().names.items() if x == n and m.types.get(o) == M.FOLDER)
        com, html = folder("COM Servers"), folder("HTML")
        # ---- Publish of a COM Server Library: the objects VB6 makes for the same server (DEV-68 b01), by class
        srv = m.publish(com, "P68Srv", "COM Server Library", [fl(tl["srv"])], "LinBASIC", "Server 68",
                        registered=["P68Srv.tlb"], source_paths={"P68Srv.tlb": "C:\\p68\\P68Srv.tlb"})
        m.load()
        site = srv[:8]
        got = dict(Counter(t for o, t in m.types.items() if o[:8] == site))
        exp = {'05000000c00f0000': 1, '0700000005080000': 1, '0700000024080000': 4, '0700000026080000': 3,
               '07000000ff070000': 9, '0b0000009e170000': 9, '0b0000009f170000': 4, '0b000000a0170000': 3,
               '0b000000a1170000': 1, '0b000000a2170000': 2, '0b000000a3170000': 22, '0b000000a5170000': 1,
               '0b000000b1170000': 2, '0b000000d4170000': 4, '0b000000db170000': 1, '0b000000dd170000': 2,
               '0b000000de170000': 8, '0b000000e1170000': 1, '0d00000017270000': 1, '0d00000044270000': 1,
               '0d00000054270000': 1, '0d00000065270000': 1, '0f00000065000000': 1}
        assert got == exp, got
        lib = TIM.load_typelib(open(tl["srv"], "rb").read())
        tlb = m.out(srv, TIM.R_ITEM_TLB)
        assert len(tlb) == 1 and m.names[tlb[0]] == "P68Srv"
        row = m.row("CdeTypeLibrary", tlb[0])
        assert (row["TypeLibID"], row["LocaleID"], row["IsControl"]) == (lib.guid, 0, 0), row
        assert m.row("GenSurrogate", tlb[0])["URL"] == "C:\\p68\\P68Srv.tlb"
        assert m.row("RTblSumInfo", tlb[0])["HelpContext"] == "0"
        assert m.row("GenSurrogate", srv)["URL"] == lib.guid
        g = m.row("GenNamedVersion", srv)
        assert (g["MajorVersion"], g["MinorVersion"]) == ("1", "0")
        f0 = m.out(srv, M.R_FILE)[0]
        pr = m.row("VcmClassVersionPair", m.out(f0, TIM.R_FILE_PAIR)[0])
        assert (pr["ClassId"], pr["Version"]) == (lib.guid, "1.0")
        types = {m.names[o]: o for o in m.out(tlb[0], TIM.R_CONTAINS)}
        assert sorted(types) == ["AccMode", "CAcc", "CNoCreate", "_CAcc", "_CNoCreate", "__CAcc"], sorted(types)
        mem = [m.names[o] for o in m.out(types["_CAcc"], TIM.R_MEMBER)]
        assert mem == ["Get_Total", "Total", "Put_Total", "Add", "Get_Name", "Name", "Put_Name", "DoIt", "Child"], mem
        ops = dict(zip(mem, m.out(types["_CAcc"], TIM.R_MEMBER)))
        assert [m.names[p] for p in m.out(ops["Add"], TIM.R_PARAM)] == ["A", "B", "<unnamed parameter>", "Add"]
        assert [m.names[p] for p in m.out(ops["Put_Total"], TIM.R_PARAM)] == ["Total", "Total"]   # (GetNames)
        assert [m.names[p] for p in m.out(ops["Put_Name"], TIM.R_PARAM)] == ["<unnamed parameter>", "Name"]
        b = m.row("UmlParameter", m.out(ops["Add"], TIM.R_PARAM)[1])
        assert (b["DefaultValue"], b["Kind"], b["IsOptional"]) == ("5", "in", 1), b
        o = m.row("UmlOperation", ops["Get_Name"])
        assert (o["IsAccessor"], o["AccessorKind"], o["VTBLOffset"]) == (1, 2, 0x28), o
        assert m.row("UmlAttribute", ops["Name"])["IsReadOnly"] == 0
        assert m.row("UmlOperation", ops["DoIt"])["IsVarArg"] == 1
        co = m.out(types["CAcc"], TIM.R_CO_SUPPORT)
        assert [m.names[x] for x in co] == ["CAcc supports _CAcc"] and m.row("CdeInterfaceSupport", co[0])["IsDefault"] == 1
        ev = m.out(types["CAcc"], TIM.R_CO_RAISES)
        assert m.out(ev[0], TIM.R_RAISES_IF) == [types["__CAcc"]]
        assert m.row("UmlType", types["CNoCreate"]) is None and m.row("UmlType", types["CAcc"])["IsIndependentlyCreatable"] == 1
        assert [m.row("UmlAttribute", c)["InitialValue"] for c in m.out(types["AccMode"], TIM.R_MEMBER)] == ["0", "1"]
        # ---- every type of VB6 (DEV-68's P68Typ): the type objects, a record, Property Set, read-only, a default
        typ = m.publish(com, "P68Typ", "COM Server Library", [fl(tl["typ"])], "LinBASIC", "Types 68", ["Basic"],
                        registered=["P68Typ.tlb"])
        m.load()
        ttl = m.out(typ, TIM.R_ITEM_TLB)[0]
        types = {m.names[o]: o for o in m.out(ttl, TIM.R_CONTAINS)}
        mem = dict((m.names[o], o) for o in m.out(types["_CTyp"], TIM.R_MEMBER))
        assert "PutRef_Obj" in mem and m.row("UmlAttribute", mem["RO"])["IsReadOnly"] == 1
        assert m.row("CdeModelElement", mem["Secret"])["IsHidden"] == 1
        dflt = {m.names[p]: m.row("UmlParameter", p)["DefaultValue"] for p in m.out(mem["F3"], TIM.R_PARAM)}
        assert (dflt["s"], dflt["dd"], dflt["bb"], dflt["o"]) == ("x", "1,5", "True", ""), dflt
        f1 = {m.names[p]: m.types[m.out(p, TIM.R_PARAMTYPE)[0]] for p in m.out(mem["F1"], TIM.R_PARAM)}
        assert (f1["a"], f1["b"], f1["c"], f1["d"], f1["e"], f1["f"], f1["G"], f1["j"]) == (
            "0700000022080000", "0700000023080000", "0700000027080000", "0b000000d1170000", "0b000000d7170000",
            "0b000000da170000", TIM.POINTER, "0b000000dd170000"), f1
        hp = m.out(m.out(mem["F1"], TIM.R_PARAM)[7], TIM.R_PARAMTYPE)[0]          # (h As TRec: ByRef, the record)
        assert m.out(hp, TIM.R_POINTEE) == [types["TRec"]]
        assert [m.names[x] for x in m.out(types["TRec"], TIM.R_MEMBER)] == ["a", "s"]
        assert [r["RelTypeID"] for r in m.rels if r["OrgID"] == ttl and r["DstID"] == types["CGlob"]].count(
            TIM.R_APPOBJECT[0]) == 1
        # ---- the file through the runtime's DAO (what VB6's DAO 3.51 reads): every new table, every row
        srvd = rtobj.Server()
        try:
            db = srvd.create("DAO.DBEngine.36").call("OpenDatabase", mdb, False, True)
            for t in ("CdeTypeLibrary", "CdeInterface", "UmlOperation", "UmlParameter", "UmlAttribute", "DtmNumeric",
                      "VcmClassVersionPair", "GenNamedVersion"):
                rs = db.call("OpenRecordset", t, 4)
                n = 0
                while not rs.get("EOF"):
                    n += 1
                    rs.call("MoveNext")
                rs.call("Close")
                assert n == len(list(JetFile(mdb).rows(t))) and n > 0, (t, n)
            db.call("Close")
        finally:
            srvd.close()
        for x in (mdb + ".lbdb", mdb + ".lbdb-journal"):
            if os.path.exists(x):
                os.remove(x)
        # ---- Republish: the old container and link deleted, the old files without relationships, a new import
        old_files, old_tlb = m.out(srv, M.R_FILE), m.out(srv, TIM.R_ITEM_TLB)
        old_cont = m._container_of(m.out(srv, M.R_LINK)[0])
        txt = os.path.join(d, "Notes68.txt")
        with open(txt, "wb") as fh:
            fh.write(b"Notes of Phase 68\r\n")
        m.republish(srv, "P68Srv", "COM Server Library", [fl(tl["srv"]), fl(txt)], "Repub", "Server 68 v2", ["Basic"],
                    registered=["P68Srv.tlb"])
        m.load()
        assert old_cont not in m.types and m.row("VcmComponentContainer", old_cont) is None
        assert old_files[0] in m.types and not m.out(old_files[0], TIM.R_FILE_PAIR)
        new_tlb = m.out(srv, TIM.R_ITEM_TLB)
        assert len(new_tlb) == 1 and new_tlb != old_tlb and old_tlb[0] in m.types
        assert [m.row("GenSurrogate", x)["URL"] for x in m.out(srv, M.R_FILE)] == ["P68Srv.tlb", "Notes68.txt"]
        p = m.row("VcmPublish", srv)
        assert (p["DateLastRepublished"], p["RepublishedByAuthor"]) == (M.ole_date(m.today), "Repub")
        assert m.row("RTblSumInfo", srv)["Author"] == "LinBASIC" and m.row("RTblSumInfo", srv)["ShortDesc"] == "Server 68 v2"
        # ---- Cut / Paste of the folder (MdbRepository: its folder and item ids follow the new objects)
        r = R.open_repository(mdb, True, os.path.join(d, "bk2"))
        cf, hf = r.find_folder("COM Servers"), r.find_folder("HTML")
        before = {it.name: r.ioid[it.id] for it in r.items(cf)}
        r.move_folder(cf, hf)
        m.load()
        assert com not in m.types and r.foid[cf] != com and m.parent_of(r.foid[cf]) == html
        after = {it.name: r.ioid[it.id] for it in r.items(cf)}
        assert sorted(after) == ["P68Srv", "P68Typ"] and not set(after.values()) & set(before.values())
        assert all(not m.out(x, TIM.R_ITEM_TLB) and m.row("GenSurrogate", x) for x in after.values())
        assert [m.row("VcmClassVersionPair", m.out(f, TIM.R_FILE_PAIR)[0])["Version"]
                for f in m.out(after["P68Srv"], M.R_FILE)[:1]] == ["1.0"]
        r.update_item([it.id for it in r.items(cf) if it.name == "P68Typ"][0], description="Moved")
        assert M.VcmMdb(mdb).load().row("RTblSumInfo", after["P68Typ"])["ShortDesc"] == "Moved"
        r2 = R.open_repository(mdb)
        assert [i.name for i in r2.items(r2.find_folder("HTML", "COM Servers"))] == ["P68Srv", "P68Typ"]
        r.close()
        r2.close()
        # ---- the oracle (VB-TESTS/DEV-68: VB6's VCM.MDB before / after each action, VB6's servers; not part of
        # LinBASIC Studio): the rows VB6 changed = ours, but for the values VB6 does not compute (IsAccessor of a
        # method, IsBrowsable of an enum constant: garbage of VB6's importer, seen 0 and 1)
        snap, bin_ = "/mnt/STORE/VMShared/VB-TESTS/DEV-68/snap", "/mnt/STORE/VMShared/VB-TESTS/DEV-68/oracle/bin"
        if not os.path.isfile(os.path.join(snap, "b06-cutfolder.MDB")):
            return
        tables = list(M.COLS)

        def table_rows(path, norm=None):
            db = JetFile(path)
            out = {}
            for t in tables:
                if not db.has_table(t):
                    continue
                rs = []
                for x in db.rows(t):
                    x = {k: ("<x>" if k in ("SiteGuid", "Cabinet") else (v.hex() if isinstance(v, bytes) else v))
                         for k, v in x.items()}
                    if t == "UmlOperation" and x.get("AccessorKind") is None:
                        x["IsAccessor"] = "?"
                    if t == "UmlAttribute" and x.get("IsConstant") == 1:
                        x["IsBrowsable"] = "?"
                    s = repr(sorted(x.items()))
                    rs.append(norm(s) if norm else s)
                out[t] = sorted(rs)
            return out

        def diff(a, b):
            return {t: (sorted((Counter(b[t]) - Counter(a[t])).elements()),
                        sorted((Counter(a[t]) - Counter(b[t])).elements())) for t in a if a[t] != b.get(t)}
        ours = os.path.join(d, "ours.mdb")
        shutil.copy(os.path.join(snap, "b00-vcmopen.MDB"), ours)
        o = M.VcmMdb(ours)
        o.today = datetime.date(2026, 12, 26)
        bf = lambda n: fl(os.path.join(bin_, n))
        sp = lambda *ns: {n: "C:\\p68\\" + p + "\\" + n for n, p in ns}
        st = {}
        steps = [("b01-pubdll", lambda: st.update(s=o.publish(
                     "1000000037000000", "P68Srv", "COM Server Library", [bf("P68Srv.dll")], "userP68Author",
                     "Server 68", registered=["P68Srv.dll"], source_paths=sp(("P68Srv.dll", "srvdll"))))),
                 ("b02-pubtyp", lambda: o.publish("1000000037000000", "P68Typ", "COM Server Library", [bf("P68Typ.dll")],
                                                  "P68Author", "Types 68", ["ActiveX"], registered=["P68Typ.dll"],
                                                  source_paths=sp(("P68Typ.dll", "srvtyp")))),
                 ("b03-pubocx", lambda: o.publish("1000000037000000", "P68Ctl", "ActiveX Control", [bf("P68Ctl.ocx")],
                                                  "P68Author", "", registered=["P68Ctl.ocx"],
                                                  source_paths=sp(("P68Ctl.ocx", "srvocx")))),
                 ("b04-pubexe", lambda: o.publish("1000000037000000", "P68Exe", "COM Server Application",
                                                  [bf("P68Exe.exe")], "P68Author", "",
                                                  source_paths=sp(("P68Exe.exe", "srvexe")))),
                 ("b05-repub", lambda: o.republish(
                     st["s"], "P68Srv", "COM Server Library",
                     [bf("P68Srv.dll"), fl("/mnt/STORE/VMShared/VB-TESTS/DEV-68/src/p1/Notes68.txt")], "P68Repub",
                     "Server 68 v2", ["ActiveX"], registered=["P68Srv.dll"],
                     source_paths=sp(("P68Srv.dll", "srvdll"), ("Notes68.txt", "p1")))),
                 ("b06-cutfolder", lambda: o.move_folder("1000000037000000", "1000000039000000"))]
        po = pv = table_rows(ours)
        for name, fn in steps:
            fn()
            co, cv = table_rows(ours), table_rows(os.path.join(snap, name + ".MDB"))
            assert diff(po, co) == diff(pv, cv), (name, diff(po, co), diff(pv, cv))
            po, pv = co, cv
        # ---- LinBASIC's own P68Srv (the type library its compiler makes) published = VB6's P68Srv.dll published,
        # but for the GUIDs (new in each build) and the name of the file
        norm = lambda s: re.sub(r"\{[0-9A-F-]{36}\}", "{G}", s.replace("P68Srv.tlb", "P68Srv.dll"))
        shutil.copy(os.path.join(snap, "b00-vcmopen.MDB"), ours)
        o = M.VcmMdb(ours)
        o.today = datetime.date(2026, 12, 26)
        base = table_rows(ours, norm)
        o.publish("1000000037000000", "P68Srv", "COM Server Library", [fl(tl["srv"])], "userP68Author", "Server 68",
                  registered=["P68Srv.tlb"], source_paths={"P68Srv.tlb": "C:\\p68\\srvdll\\P68Srv.dll"})
        assert diff(base, table_rows(ours, norm)) == diff(table_rows(os.path.join(snap, "b00-vcmopen.MDB"), norm),
                                                        table_rows(os.path.join(snap, "b01-pubdll.MDB"), norm))
    finally:
        TIM.DECIMAL = old_dec

TESTS = {"t_tsql64": t_tsql64, "t_tsql64s": t_tsql64s, "t_tsql64d": t_tsql64d, "t_tsql64r": t_tsql64r, "t_tsql64e": t_tsql64e, "t_cmdbars3p": t_cmdbars3p, "t_smartind3pw": t_smartind3pw, "t_codewin63c": t_codewin63c, "t_vb4ev63cw": t_vb4ev63cw, "t_dispid63c": t_dispid63c, "t_vb4tpl63c": t_vb4tpl63c, "t_comaddin63bw": t_comaddin63bw, "t_codemodule63b": t_codemodule63b, "t_addins63b": t_addins63b, "t_comaddin63": t_comaddin63, "t_members63": t_members63, "t_comaddin63w": t_comaddin63w, "t_msaddins63w": t_msaddins63w, "t_frx62": t_frx62, "t_ax62w": t_ax62w, "t_axreg62w": t_axreg62w, "t_dhtml61": t_dhtml61, "t_dhtml61w": t_dhtml61w, "t_udoc61w": t_udoc61w, "t_dhtml61w64": t_dhtml61w64, "t_vcm60": t_vcm60, "t_vcm60b": t_vcm60b, "t_vmod60": t_vmod60, "t_vmod60b": t_vmod60b, "t_theme27": t_theme27, "t_ucont26": t_ucont26, "t_webclass57": t_webclass57, "t_udoc56": t_udoc56, "t_marks_lbw": t_marks_lbw, "t_vb343": t_vb343, "t_vdt32": t_vdt32, "t_vdt32ui": t_vdt32ui, "t_vdt32my": t_vdt32my, "t_uc31": t_uc31, "t_old30": t_old30, "t_wless29": t_wless29, "t_xtab26": t_xtab26, "t_wizmgr22": t_wizmgr22, "t_tempmgr22": t_tempmgr22, "t_aitool22": t_aitool22, "t_fontsize13": t_fontsize13, "t_gbutton13": t_gbutton13, "t_menuframe13": t_menuframe13, "t_addin125": t_addin125, "t_visdata12": t_visdata12, "t_dataview12": t_dataview12, "t_querydesign12": t_querydesign12, "t_customize12": t_customize12, "t_ppages11": t_ppages11, "t_api94": t_api94, "t_dowiz92": t_dowiz92, "t_ppwiz92": t_ppwiz92, "t_axwiz92": t_axwiz92, "t_classbuilder92": t_classbuilder92, "t_cwbreak92": t_cwbreak92, "t_dfwiz92": t_dfwiz92, "t_appwiz92": t_appwiz92, "t_appwizgen92": t_appwizgen92, "t_web92": t_web92, "t_pdw95": t_pdw95, "t_formname9": t_formname9, "t_ctlarray87": t_ctlarray87, "t_ctxmenu87": t_ctxmenu87, "t_zoom87": t_zoom87, "t_tb87": t_tb87, "t_pe87": t_pe87, "t_menus87": t_menus87, "t_help87": t_help87, "t_dock87": t_dock87, "t_theme": t_theme, "t_resedit86": t_resedit86, "t_formdesign84": t_formdesign84, "t_projprops85": t_projprops85, "t_print83": t_print83, "t_procattr83": t_procattr83, "t_editor83": t_editor83, "t_debug82": t_debug82, "t_ec46": t_ec46, "t_ec49": t_ec49, "t_ec49c": t_ec49c, "t_objbrowser": t_objbrowser, "t_mapi": t_mapi, "t_agent17": t_agent17, "t_drep": t_drep, "t_rdc": t_rdc, "t_coolbar": t_coolbar, "t_dgcols": t_dgcols, "t_dfmt": t_dfmt, "t_dbgrid": t_dbgrid, "t_ondemand": t_ondemand, "t_resize": t_resize, "t_refactor": t_refactor, "t_types": t_types, "t_uctl": t_uctl, "t_group": t_group, "t_dsr": t_dsr,
         "t_dsr2": t_dsr2, "t_refs15": t_refs15, "t_ocx15": t_ocx15, "t_wine15": t_wine15, "t_pastelink16": t_pastelink16,
         "t_ucdesign21": t_ucdesign21, "t_persist24": t_persist24,
         "t_templates25": t_templates25, "t_tempdir": t_tempdir,
         "t_spy45": t_spy45, "t_testcont45": t_testcont45, "t_errlook45": t_errlook45, "t_imgedit45": t_imgedit45,
         "t_appicon47": t_appicon47, "t_diskwatch": t_diskwatch, "t_paths_mr": t_paths_mr,
         "t_lickey": t_lickey, "t_remote65": t_remote65, "t_automgr65": t_automgr65, "t_osp66": t_osp66, "t_msmq67": t_msmq67, "t_vcm68": t_vcm68, "t_vcm68b": t_vcm68b}


def main():
    names = sys.argv[1:] or list(TESTS)
    ok = 0
    faulthandler.enable(all_threads=False)      # a crash of Qt / Scintilla: the Python lines where it happened
    for n in names:
        print(f"---- {n}", flush=True)           # the name of a test that crashes is the last one written
        d = os.path.join(work, n)
        os.makedirs(d)
        try:
            TESTS[n](d)
            print(f"PASS  {n}")
            ok += 1
        except Exception:                       # noqa: BLE001 - the report of the test
            print(f"FAIL  {n}")
            traceback.print_exc()
    print(f"{ok}/{len(names)} passed")
    return 0 if ok == len(names) else 1


if __name__ == "__main__":
    sys.exit(main())
