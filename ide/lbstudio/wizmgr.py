"""The VB 6 Wizard Manager (phase 22.3), as VB6 has it (oracle VB-TESTS/DEV-22/addins, notes/phase-22.md; VB6 help
"Wizard Manager", "Wizards and the Wizard Manager"): loaded in the Add-In Manager it gives Add-Ins > Wizard Manager...,
a tool window with the steps of the wizard of the active project - the frames fraStep(0), fraStep(1) ... of the form
frmWizard, by their Index - and six buttons: Move All Steps Off Screen, Add New Step, Insert Step, Move Step Up One
Position, Move Step Down One Position, Refresh Step List. A click on a step puts its frame in view (Left = 0) and the
others away (Left = -10000); a new step ("Enter New Step Name:") is a frame with an Image imgStep and a Label lblStep,
before the last step (Finished!); the constant NUM_STEPS of the code of frmWizard follows the number of steps.

Without frmWizard: "No Wizard Form Found! ... Create a New Wizard Project?" -> (the project changed: "'Project1' has
been changed, proceed anyway?") -> Save New Wizard As... -> a wizard project: an add-in (the Connect designer) with
frmWizard (Introduction Screen, Step 1 .. Step 4, Finished!; Help, Cancel, < Back, Next >, Finish) and modWizard, opened
in place of the old one. The template, its code and its pictures are LinBASIC Studio's own (VB6 copies its
VB98\\Wizards\\Template)."""
import os
import re

from PyQt6.QtCore import Qt, QRectF, QPointF, QBuffer, QIODevice, QSize
from PyQt6.QtGui import QIcon, QPixmap, QPainter, QPen, QColor, QImage, QPolygonF
from PyQt6.QtWidgets import (QDialog, QVBoxLayout, QToolBar, QListWidget, QMessageBox, QFileDialog, QInputDialog)

TITLE = "Wizard Manager"
NO_FORM = "No Wizard Form Found!\nMain Wizard must be called 'frmWizard'.\nCreate a New Wizard Project?"
OFF = -10000                                    # the Left of a step out of view (VB6's template)
STEPS = ["Introduction Screen", "Step 1", "Step 2", "Step 3", "Step 4", "Finished!"]
BUTTONS = ["Move All Steps Off Screen", "Add New Step", "Insert Step", "Move Step Up One Position",
           "Move Step Down One Position", "Refresh Step List"]


# ---------------------------------------------------------------- the pictures (our own drawings)
def _pix(draw, size=32):
    pm = QPixmap(32, 32)
    pm.fill(Qt.GlobalColor.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.RenderHint.Antialiasing, True)
    draw(p)
    p.end()
    return QIcon(pm.scaled(size, size, Qt.AspectRatioMode.KeepAspectRatio, Qt.TransformationMode.SmoothTransformation))


def wizmgr_icon(size=16):
    """Add-Ins > Wizard Manager...: a page of steps and a wand"""
    def draw(p):
        p.setPen(QPen(QColor("#404040"), 1.2))
        p.setBrush(QColor("#FFFFFF"))
        p.drawRect(QRectF(3, 6, 18, 22))
        p.setBrush(QColor("#2A5FC0"))
        for y in (10, 16, 22):
            p.drawRect(QRectF(6, y, 3, 3))
        p.setPen(QPen(QColor("#2A5FC0"), 1.4))
        for y in (11.5, 17.5, 23.5):
            p.drawLine(QPointF(11, y), QPointF(18, y))
        p.setPen(QPen(QColor("#202020"), 3.2, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap))
        p.drawLine(QPointF(19, 13), QPointF(29, 3))
        p.setPen(QPen(QColor("#E0B000"), 1.6))
        for a, b in (((25, 2), (31, 8)), ((28, 1), (28, 9)), ((24, 5), (32, 5))):
            p.drawLine(QPointF(*a), QPointF(*b))
    return _pix(draw, size)


def _button_icon(n, size=16):
    def draw(p):
        p.setPen(QPen(QColor("#303030"), 1.2))
        if n == 0:                              # all off screen: a frame and an arrow out of it
            p.setBrush(QColor("#FFFFFF"))
            p.drawRect(QRectF(10, 6, 18, 20))
            p.setPen(QPen(QColor("#1F5FBF"), 3))
            p.drawLine(QPointF(18, 16), QPointF(3, 16))
            p.drawLine(QPointF(3, 16), QPointF(9, 10))
            p.drawLine(QPointF(3, 16), QPointF(9, 22))
            return
        if n in (1, 2):                         # add / insert: a page and a plus
            p.setBrush(QColor("#FFFFFF"))
            p.drawRect(QRectF(12, 10 if n == 1 else 4, 16, 18 if n == 1 else 12))
            if n == 2:
                p.drawRect(QRectF(12, 18, 16, 10))
            p.setPen(QPen(QColor("#20A040"), 3.4))
            y = 9 if n == 1 else 16
            p.drawLine(QPointF(2, y), QPointF(12, y))
            p.drawLine(QPointF(7, y - 5), QPointF(7, y + 5))
            return
        if n in (3, 4):                         # up / down: an arrow
            p.setPen(Qt.PenStyle.NoPen)
            p.setBrush(QColor("#1F5FBF"))
            if n == 3:
                p.drawPolygon(QPolygonF([QPointF(16, 3), QPointF(28, 16), QPointF(21, 16), QPointF(21, 29),
                                         QPointF(11, 29), QPointF(11, 16), QPointF(4, 16)]))
            else:
                p.drawPolygon(QPolygonF([QPointF(16, 29), QPointF(28, 16), QPointF(21, 16), QPointF(21, 3),
                                         QPointF(11, 3), QPointF(11, 16), QPointF(4, 16)]))
            return
        p.setBrush(QColor("#FFFFFF"))           # refresh: a page and a round arrow
        p.drawRect(QRectF(6, 3, 20, 26))
        p.setPen(QPen(QColor("#20A040"), 2.6))
        p.drawArc(QRectF(10, 9, 12, 12), 30 * 16, 300 * 16)
        p.drawLine(QPointF(22, 10), QPointF(22, 15))
    return _pix(draw, size)


def _bmp(draw, w=64, h=64):
    """a 24-bit BMP of a drawing (the Picture of an imgStep of the template)"""
    img = QImage(w, h, QImage.Format.Format_RGB32)
    img.fill(QColor("#C8D8F0"))
    p = QPainter(img)
    p.setRenderHint(QPainter.RenderHint.Antialiasing, True)
    p.scale(w / 96, h / 96)                     # (drawn on 96 x 96)
    draw(p)
    p.end()
    buf = QBuffer()
    buf.open(QIODevice.OpenModeFlag.WriteOnly)
    img.convertToFormat(QImage.Format.Format_RGB888).save(buf, "BMP")
    return bytes(buf.data())


def wand_picture():
    def draw(p):
        p.setPen(QPen(QColor("#101060"), 9, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap))
        p.drawLine(QPointF(30, 30), QPointF(82, 82))
        p.setPen(QPen(QColor("#F0F0F0"), 3, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap))
        p.drawLine(QPointF(30, 30), QPointF(38, 38))
        p.setPen(Qt.PenStyle.NoPen)
        for (x, y), c in (((16, 14), "#E03030"), ((34, 10), "#20A040"), ((10, 32), "#2060E0"), ((48, 20), "#E0B000"),
                          ((22, 46), "#C040C0"), ((54, 6), "#E07020"), ((6, 54), "#20A0A0")):
            p.setBrush(QColor(c))
            p.drawEllipse(QRectF(x - 4, y - 4, 8, 8))
    return _bmp(draw)


def flag_picture():
    def draw(p):
        p.setPen(QPen(QColor("#404040"), 4))
        p.drawLine(QPointF(20, 10), QPointF(20, 90))
        for r in range(4):
            for c in range(6):
                p.fillRect(QRectF(22 + c * 10, 12 + r * 10, 10, 10), QColor("#000000" if (r + c) % 2 else "#FFFFFF"))
        p.setPen(QPen(QColor("#202020"), 1))
        p.setBrush(Qt.BrushStyle.NoBrush)
        p.drawRect(QRectF(22, 12, 60, 40))
    return _bmp(draw)


# ---------------------------------------------------------------- the template of a wizard project
def _frame(i, caption, tab, pic_off, extra=""):
    return f"""   Begin VB.Frame fraStep 
      BorderStyle     =   0  'None
      Caption         =   "{caption}"
      Enabled         =   0   'False
      Height          =   4425
      Index           =   {i}
      Left            =   {OFF}
      TabIndex        =   {tab}
      Top             =   0
      Width           =   7155
{extra}      Begin VB.Label lblStep 
         Caption         =   "{STEP_TEXT[i]}"
         Height          =   1470
         Index           =   {i}
         Left            =   2700
         TabIndex        =   {tab + 1}
         Top             =   210
         Width           =   3960
      End
      Begin VB.Image imgStep 
         BorderStyle     =   1  'Fixed Single
         Height          =   1995
         Index           =   {i}
         Left            =   210
         Picture         =   "Wizard.frx":{pic_off:04X}
         Stretch         =   -1  'True
         Top             =   210
         Width           =   2070
      End
   End
"""


STEP_TEXT = ["This wizard ... (what it does, in a few words). Click Next to start.",
             "Step 1: what the user chooses here.", "Step 2: what the user chooses here.",
             "Step 3: what the user chooses here.", "Step 4: what the user chooses here.",
             "The wizard has what it needs. Click Finish to do the work."]

WIZARD_CODE = """Option Explicit

' The steps of the wizard are the frames fraStep(0) .. fraStep(NUM_STEPS - 1), by their Index; the one shown is at
' Left = 0, the others at Left = -10000 (Add-Ins > Wizard Manager... adds, inserts and moves steps and keeps NUM_STEPS).
Const NUM_STEPS = 6

Public VBInst As Object          ' the IDE (VBIDE.VBE), from Connect
Public Connect As Object         ' the Connect of the add-in
Private mnStep As Integer        ' the step shown

Private Sub Form_Load()
    Dim i As Integer
    For i = 0 To NUM_STEPS - 1
        fraStep(i).Left = -10000
        fraStep(i).Enabled = False
    Next
    If GetSetting(App.Title, "Options", "SkipIntro", "0") = "1" Then
        chkShowIntro.Value = vbChecked
        ShowStep 1
    Else
        ShowStep 0
    End If
End Sub

Private Sub ShowStep(ByVal n As Integer)
    fraStep(mnStep).Left = -10000
    fraStep(mnStep).Enabled = False
    mnStep = n
    fraStep(n).Left = 0
    fraStep(n).Enabled = True
    cmdBack.Enabled = (n > 0)
    cmdNext.Enabled = (n < NUM_STEPS - 1)
    Me.Caption = "My Wizard - " & fraStep(n).Caption
End Sub

Private Sub cmdNext_Click()
    If mnStep < NUM_STEPS - 1 Then ShowStep mnStep + 1
End Sub

Private Sub cmdBack_Click()
    If mnStep > 0 Then ShowStep mnStep - 1
End Sub

Private Sub cmdFinish_Click()
    ' the work of the wizard goes here (VBInst: the projects and the code of the IDE)
    CloseWizard
End Sub

Private Sub cmdCancel_Click()
    CloseWizard
End Sub

Private Sub cmdHelp_Click()
    MsgBox "Help for the step '" & fraStep(mnStep).Caption & "' goes here.", vbInformation, Me.Caption
End Sub

Private Sub chkShowIntro_Click()
    SaveSetting App.Title, "Options", "SkipIntro", IIf(chkShowIntro.Value = vbChecked, "1", "0")
End Sub

Private Sub CloseWizard()
    If Connect Is Nothing Then
        Unload Me
    Else
        Connect.Hide
    End If
End Sub
"""

WIZARD_MODULE = """Attribute VB_Name = "modWizard"
Option Explicit

' What the steps of the wizard share (the choices of the user, helpers) goes here.
"""

WIZARD_CONNECT_CODE = """Option Explicit

Public FormDisplayed          As Boolean
Public VBInstance             As VBIDE.VBE
Dim mcbMenuCommandBar         As Office.CommandBarControl
Dim mfrmWizard                As frmWizard
Public WithEvents MenuHandler As CommandBarEvents          ' the Click of the command of the wizard

Sub Hide()
    On Error Resume Next
    FormDisplayed = False
    Unload mfrmWizard
    Set mfrmWizard = Nothing
End Sub

Sub Show()
    On Error Resume Next
    If mfrmWizard Is Nothing Then
        Set mfrmWizard = New frmWizard
    End If
    Set mfrmWizard.VBInst = VBInstance
    Set mfrmWizard.Connect = Me
    FormDisplayed = True
    mfrmWizard.Show
End Sub

Private Sub AddinInstance_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    On Error GoTo error_handler
    Set VBInstance = Application
    If ConnectMode = ext_cm_External Then
        ' from the Add-In Toolbar: the wizard at once
        Me.Show
    Else
        Set mcbMenuCommandBar = AddToAddInCommandBar("My Wizard...")
        Set Me.MenuHandler = VBInstance.Events.CommandBarEvents(mcbMenuCommandBar)
    End If
    Exit Sub
error_handler:
    MsgBox Err.Description
End Sub

Private Sub AddinInstance_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    On Error Resume Next
    mcbMenuCommandBar.Delete
    Hide
End Sub

' a click on the command of the wizard in the IDE
Private Sub MenuHandler_Click(ByVal CommandBarControl As Object, handled As Boolean, CancelDefault As Boolean)
    Me.Show
End Sub

Function AddToAddInCommandBar(sCaption As String) As Office.CommandBarControl
    Dim cbMenuCommandBar As Office.CommandBarControl
    Dim cbMenu As Object
    On Error GoTo AddToAddInCommandBarErr
    Set cbMenu = VBInstance.CommandBars("Add-Ins")
    If cbMenu Is Nothing Then
        Exit Function
    End If
    Set cbMenuCommandBar = cbMenu.Controls.Add(1)
    cbMenuCommandBar.Caption = sCaption
    Set AddToAddInCommandBar = cbMenuCommandBar
    Exit Function
AddToAddInCommandBarErr:
End Function
"""


def _crlf(s):
    return s.replace("\r\n", "\n").replace("\n", "\r\n")


def write_wizard_project(vbp_path, encoding="cp1252"):
    """the files of a new wizard project next to vbp_path (its name: the project's): the .vbp, Wizard.frm / .frx,
    Wizard.bas, Connect.Dsr"""
    from lbvc.project.frx import FrxWriter
    from . import vbmodel as M
    folder = os.path.dirname(os.path.abspath(vbp_path))
    name = re.sub(r"\W", "", os.path.splitext(os.path.basename(vbp_path))[0]) or "MyWizard"
    if name[0].isdigit():
        name = "W" + name
    fw = FrxWriter(encoding)
    wand, flag = wand_picture(), flag_picture()
    offs = [fw.picture(flag if i == len(STEPS) - 1 else wand) for i in range(len(STEPS))]
    tab = 7
    frames = ""
    for i, cap in enumerate(STEPS):
        extra = ""
        if i == 0:
            extra = f"""      Begin VB.CheckBox chkShowIntro 
         Caption         =   "Skip this screen in the future."
         Height          =   315
         Left            =   2700
         TabIndex        =   {tab + 3}
         Top             =   3840
         Width           =   3810
      End
"""
        frames += _frame(i, cap, tab, offs[i], extra)
        tab += 4 if i == 0 else 3
    buttons = ""
    for k, (n, cap, left) in enumerate((("cmdHelp", "Help", 105), ("cmdCancel", "Cancel", 2520),
                                        ("cmdBack", "< &Back", 3720), ("cmdNext", "&Next >", 4800),
                                        ("cmdFinish", "&Finish", 6000))):
        buttons += f"""   Begin VB.CommandButton {n} 
      Caption         =   "{cap}"
      Height          =   375
      Left            =   {left}
      TabIndex        =   {k}
      Top             =   4560
      Width           =   1050
   End
"""
    form = f"""VERSION 5.00
Begin VB.Form frmWizard 
   BorderStyle     =   3  'Fixed Dialog
   Caption         =   "My Wizard"
   ClientHeight    =   5055
   ClientLeft      =   1965
   ClientTop       =   1815
   ClientWidth     =   7155
   KeyPreview      =   -1  'True
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   5055
   ScaleWidth      =   7155
   ShowInTaskbar   =   0   'False
   StartUpPosition =   2  'CenterScreen
{buttons}{frames}   Begin VB.Line linButtons 
      BorderColor     =   &H00808080&
      X1              =   105
      X2              =   7050
      Y1              =   4440
      Y2              =   4440
   End
End
Attribute VB_Name = "frmWizard"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
""" + WIZARD_CODE
    connect = M.ADDIN_CONNECT.split("Option Explicit\n", 1)[0]
    connect = connect.replace('"Add-In Project Template"', '"Wizard Project Template"').replace(
        '"My Add-In"', '"My Wizard"').replace("LoadName        =   \"Command Line / Startup\"",
                                               "LoadName        =   \"None\"").replace(
        "LoadBehavior    =   5", "LoadBehavior    =   0").replace("CmdLineSupport  =   -1  'True\n", "")
    connect += WIZARD_CONNECT_CODE
    vbp = M.new_vbp_text("OleDll", name).split("\n")
    i = next((k for k, ln in enumerate(vbp) if ln.startswith("Startup=")), 1)
    members = ["Module=modWizard; Wizard.bas", "Form=Wizard.frm", "Designer=Connect.Dsr"]
    vbp[i + 1:i + 1] = [f"Reference={r}" for r in M.ADDIN_REFERENCES] + members
    vbp = [ln for ln in vbp if not ln.startswith("Form=") or ln in members]
    text = "\n".join(vbp)
    text = re.sub(r'(?m)^Description=".*"\n?', "", text).rstrip("\n")
    text = re.sub(r'(?m)^(HelpContextID=.*)$', r'\1\nDescription="Wizard Project Template"', text, count=1)
    files = {os.path.basename(vbp_path): text + "\n", "Wizard.frm": form, "Wizard.bas": WIZARD_MODULE,
             "Connect.Dsr": connect}
    for fn, body in files.items():
        with open(os.path.join(folder, fn), "wb") as f:
            f.write(_crlf(body).encode(encoding))
    with open(os.path.join(folder, "Wizard.frx"), "wb") as f:
        f.write(bytes(fw.buf))
    return os.path.join(folder, os.path.basename(vbp_path))


# ---------------------------------------------------------------- the steps of frmWizard
def wizard_module(main):
    p = main.project
    if p is None:
        return None
    return next((m for m in p.modules if m.kind == "Form" and m.name.lower() == "frmwizard" and m.sf is not None
                 and m.sf.root is not None), None)


def _geti(c, name, default=0):
    from .designer import geti
    return geti(c, name, default)


def steps_of(root):
    """the frames fraStep of frmWizard, by their Index"""
    fr = [c for c in root.children if c.type_name == "Frame" and c.name.lower() == "frastep"]
    return sorted(fr, key=lambda c: _geti(c, "Index", 0))


class WizardManager(QDialog):
    """the tool window"""

    def __init__(self, main):
        super().__init__(main)
        self.main = main
        self.setWindowTitle(TITLE)
        self.setWindowFlags(Qt.WindowType.Tool)
        lay = QVBoxLayout(self)
        lay.setContentsMargins(2, 2, 2, 2)
        lay.setSpacing(2)
        tb = QToolBar()
        tb.setIconSize(QSize(16, 16))
        self.actions_ = []
        for n, (text, slot) in enumerate(zip(BUTTONS, (self.move_off, self.add_step, self.insert_step, self.move_up,
                                                       self.move_down, self.refresh))):
            a = tb.addAction(_button_icon(n), text)
            a.setToolTip(text)
            a.triggered.connect(lambda _c=False, f=slot: f())
            self.actions_.append(a)
        lay.addWidget(tb)
        self.list = QListWidget()
        self.list.itemClicked.connect(lambda it: self.show_step(self.list.row(it)))
        lay.addWidget(self.list)
        self.resize(190, 220)

    # ------------------------------------------------------------ the form
    def designer(self):
        m = wizard_module(self.main)
        if m is None:
            return None, None
        d = self.main.open_designer(m)
        return m, d

    def refresh(self):
        m, d = self.designer()
        self.list.clear()
        if d is None:
            return []
        names = [str(f.prop("Caption").value if f.prop("Caption") is not None else "") for f in steps_of(d.root)]
        self.list.addItems(names)
        return names

    def steps(self):
        return [self.list.item(i).text() for i in range(self.list.count())]

    def _apply(self, d, change):
        from .designer import set_prop
        d.checkpoint()
        change(set_prop)
        d.build()
        d.changed()

    def show_step(self, row):
        """a click on a step: its frame in view, the others away"""
        m, d = self.designer()
        if d is None:
            return
        fr = steps_of(d.root)
        if not 0 <= row < len(fr):
            return

        def change(set_prop):
            for i, f in enumerate(fr):
                set_prop(f, "Left", 0 if i == row else OFF)
        self._apply(d, change)
        self.list.setCurrentRow(row)

    def move_off(self):
        """Move All Steps Off Screen (VB6: the last thing to do before the wizard is made)"""
        m, d = self.designer()
        if d is None:
            return
        fr = steps_of(d.root)
        self._apply(d, lambda set_prop: [set_prop(f, "Left", OFF) for f in fr])

    def _new_frame(self, d, index, caption):
        """a step: a frame like the first one, with its Image and Label"""
        from lbvc.project.source import Control
        from .designer import set_prop
        fr = steps_of(d.root)
        h = _geti(fr[0], "Height", 4425) if fr else 4425
        w = _geti(fr[0], "Width", 7155) if fr else 7155
        f = Control("VB.Frame", "fraStep")
        for k, v in (("BorderStyle", 0), ("Caption", caption), ("Enabled", False), ("Height", h), ("Index", index),
                     ("Left", OFF), ("TabIndex", d.next_tabindex()), ("Top", 0), ("Width", w)):
            set_prop(f, k, v)
        lbl_i = max([_geti(c, "Index", -1) for c in d.all_controls() if c.name.lower() == "lblstep"] + [-1]) + 1
        img_i = max([_geti(c, "Index", -1) for c in d.all_controls() if c.name.lower() == "imgstep"] + [-1]) + 1
        lbl = Control("VB.Label", "lblStep")
        for k, v in (("Caption", "lblStep"), ("Height", 1470), ("Index", lbl_i), ("Left", 2700),
                     ("TabIndex", d.next_tabindex() + 1), ("Top", 210), ("Width", 3960)):
            set_prop(lbl, k, v)
        img = Control("VB.Image", "imgStep")
        for k, v in (("BorderStyle", 1), ("Height", 1995), ("Index", img_i), ("Left", 210), ("Top", 210),
                     ("Width", 2070)):
            set_prop(img, k, v)
        f.add_child(lbl)
        f.add_child(img)
        return f

    def _set_count(self, m):
        """Const NUM_STEPS of the code of frmWizard: the number of steps"""
        n = len(self.steps())
        sw = self.main.code_windows.get(m)
        cw = sw.widget() if sw is not None else None
        text = cw.text() if cw is not None else m.code_text()
        new = re.sub(r"(?im)^(\s*(?:(?:Private|Public)\s+)?Const\s+NUM_STEPS\s*=\s*)\d+", lambda mo: f"{mo.group(1)}{n}",
                     text, count=1)
        if new != text:
            if cw is not None:
                cw.set_text(new)
            m.set_code(new)
            m.dirty = True

    def _insert_at(self, index, caption):
        m, d = self.designer()
        if d is None:
            return None
        from .designer import set_prop, normalize_children
        d.checkpoint()
        for f in steps_of(d.root):
            if _geti(f, "Index", 0) >= index:
                set_prop(f, "Index", _geti(f, "Index", 0) + 1)
        f = self._new_frame(d, index, caption)
        f.parent = d.root
        d.root.children.insert(0, f)
        normalize_children(d.root)
        d._clear_raw(f)
        d.build()
        d.changed()
        self.refresh()
        self._set_count(m)
        self.show_step(index)
        return f

    def ask_name(self):
        """InputBox "Enter New Step Name:" (the tests answer it)"""
        text, ok = QInputDialog.getText(self, TITLE, "Enter New Step Name:")
        return text if ok else None

    def add_step(self, name=None):
        """Add New Step: before the last step (Finished!)"""
        if wizard_module(self.main) is None:
            return None
        name = self.ask_name() if name is None else name
        if not name:
            return None
        n = len(self.refresh())
        return self._insert_at(max(n - 1, 0), name)

    def insert_step(self, name=None):
        """Insert Step: before the step chosen (nothing chosen: nothing)"""
        row = self.list.currentRow()
        if row < 0:
            return None
        name = self.ask_name() if name is None else name
        if not name:
            return None
        return self._insert_at(row, name)

    def _swap(self, row, other):
        m, d = self.designer()
        if d is None:
            return
        fr = steps_of(d.root)
        if not (0 <= row < len(fr) and 0 <= other < len(fr)):
            return
        a, b = fr[row], fr[other]
        ia, ib = _geti(a, "Index", 0), _geti(b, "Index", 0)

        def change(set_prop):
            set_prop(a, "Index", ib)
            set_prop(b, "Index", ia)
        self._apply(d, change)
        self.refresh()
        self.list.setCurrentRow(other)

    def move_up(self):
        row = self.list.currentRow()
        if row > 0:
            self._swap(row, row - 1)

    def move_down(self):
        row = self.list.currentRow()
        if 0 <= row < self.list.count() - 1:
            self._swap(row, row + 1)


def open_manager(main):
    """Add-Ins > Wizard Manager...: the window; without frmWizard the question of VB6, and a new wizard project"""
    w = getattr(main, "_wizmgr", None)
    if w is None:
        w = WizardManager(main)
        main._wizmgr = w
    w.show()
    w.raise_()
    if wizard_module(main) is None:
        if main.addin_question(TITLE, NO_FORM) != "yes":
            w.refresh()
            return w
        p = main.project
        if p is not None and p.any_dirty():
            if main.addin_question(TITLE, f"'{p.name}' has been changed, proceed anyway?") != "yes":
                w.refresh()
                return w
        start = os.path.join(main.S["last_dir"] or os.path.expanduser("~"), "MyWizard.vbp")
        path, _ = QFileDialog.getSaveFileName(main, "Save New Wizard As...", start, "Visual Basic Projects (*.vbp)")
        if not path:
            w.refresh()
            return w
        if not path.lower().endswith(".vbp"):
            path += ".vbp"
        enc = getattr(p, "encoding", None) or "cp1252"
        vbp = write_wizard_project(path, enc)
        if p is not None:                           # (the user said "proceed anyway")
            for q in (main.group.projects if main.group else [p]):
                q.dirty = False
                for mm in q.modules:
                    mm.dirty = False
        main.open_project(vbp)
    w.refresh()
    m = wizard_module(main)
    if m is not None:
        main.open_designer(m)
    return w
