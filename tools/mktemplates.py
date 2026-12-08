#!/usr/bin/env python3
# LinBASIC Studio - the templates of the Template Manager (phase 22.2)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""Writes ide/lbstudio/data/templates/{Code,Menus,Controls} (and since Phase 25 {Projects,Forms,MDIForms,Modules,
Classes,Userctls,Proppage}: the templates of New Project and Add Form ...): the code snippets, menus and control sets that
Tools > Add Code Snippet / Add Menu / Add Control Set offer (VB6 has its own in VB98\\Template, files of Microsoft;
these are LinBASIC Studio's own). The files are as VB6 writes them: CR LF, a .frx for the pictures.

    python3 tools/mktemplates.py
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(HERE), "ide", "lbstudio", "data", "templates")


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(text.replace("\r\n", "\n").replace("\n", "\r\n").encode("cp1252"))


def bas(name, vb_name, body):
    write(os.path.join(OUT, "Code", name + ".bas"), f'Attribute VB_Name = "{vb_name}"\n' + body.strip("\n") + "\n")


FORM_ATTRS = """Attribute VB_Name = "{name}"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
"""


def frm(folder, file, name, w, h, controls, code):
    text = ("VERSION 5.00\nBegin VB.Form %s \n   Caption         =   \"Form1\"\n   ClientHeight    =   %d\n"
            "   ClientLeft      =   60\n   ClientTop       =   345\n   ClientWidth     =   %d\n"
            "   LinkTopic       =   \"Form1\"\n   ScaleHeight     =   %d\n   ScaleWidth      =   %d\n"
            % (name, h, w, h, w))
    text += controls.strip("\n") + "\nEnd\n" + FORM_ATTRS.format(name=name) + code.strip("\n") + "\n"
    write(os.path.join(OUT, folder, file + ".frm"), text)


def menu(name, caption, items=(), extra=""):
    """a menu and its items: (name, caption, shortcut or '')"""
    out = f"   Begin VB.Menu {name} \n      Caption         =   \"{caption}\"\n{extra}"
    for n, c, k in items:
        out += f"      Begin VB.Menu {n} \n         Caption         =   \"{c}\"\n"
        if k:
            out += f"         Shortcut        =   {k}\n"
        out += "      End\n"
    return out + "   End\n"


def arrow_bmp(up):
    """a 16 x 16 picture of 4 bits: a black arrow (our own drawing)"""
    w = h = 16
    rows = []
    for y in range(h):                       # (a BMP is written from the bottom row up)
        yy = h - 1 - y
        if not up:
            yy = h - 1 - yy
        row = []
        for x in range(w):
            on = False
            if 2 <= yy <= 8 and abs(x - 7.5) <= (yy - 1.5):
                on = True                    # the head
            elif 8 < yy <= 13 and 5 <= x <= 10:
                on = True                    # the stem
            row.append(0 if on else 15)
        rows.append(bytes((row[i] << 4) | row[i + 1] for i in range(0, w, 2)) + b"\0" * 0)
    pixels = b"".join(r + b"\0" * ((4 - len(r) % 4) % 4) for r in rows)
    pal = b""
    for i in range(16):
        pal += {0: b"\0\0\0\0", 15: b"\xc0\xc0\xc0\0"}.get(i, b"\x80\x80\x80\0")
    hdr = struct.pack("<IiiHHIIiiII", 40, w, h, 1, 4, 0, len(pixels), 0, 0, 16, 0)
    off = 14 + len(hdr) + len(pal)
    return b"BM" + struct.pack("<IHHI", off + len(pixels), 0, 0, off) + hdr + pal + pixels


def frx_picture(img):
    return struct.pack("<I", len(img) + 8) + b"lt\0\0" + struct.pack("<I", len(img)) + img


# ---------------------------------------------------------------- Phase 25: the templates of New Project and Add ...
# The folders of VB6's VB98\Template (oracle VB-TESTS/DEV-25): Projects, Forms, MDIForms, Modules, Classes, Userctls,
# Proppage. A .vbz names a wizard ("VBWIZARD 5.0", "Wizard=<ProgID>"), as VB6's do; the forms, classes, user controls
# and projects are LinBASIC Studio's own text and code.

def vbz(folder, name, progid):
    write(os.path.join(OUT, folder, name + ".vbz"), f"VBWIZARD 5.0\nWizard={progid}\n")


def c25(lib_kind, name, props, children="", depth=1):
    """a control of a .frm: Begin Lib.Kind Name, its properties, its children (a Frame's), End"""
    pad = "   " * depth
    kind = lib_kind if "." in lib_kind else "VB." + lib_kind
    out = f"{pad}Begin {kind} {name} \n"
    for k, v in props:
        out += f"{pad}   {k:<16}=   {v}\n"
    return out + children + f"{pad}End\n"


def form25(folder, file, name, props, controls, code, objects=(), kind="Form", attrs=None):
    head = "VERSION 5.00\n" + "".join(o + "\n" for o in objects) + f"Begin VB.{kind} {name} \n"
    for k, v in props:
        head += f"   {k:<16}=   {v}\n"
    ext = {"Form": ".frm", "UserControl": ".ctl", "PropertyPage": ".pag"}[kind]
    text = head + controls + "End\n" + (attrs or FORM_ATTRS).format(name=name) + "Option Explicit\n\n" + \
        code.strip("\n") + "\n"
    write(os.path.join(OUT, folder, file + ext), text)


def dialog_props(caption, w, h, start=1):
    return [("BorderStyle", "3  'Fixed Dialog"), ("Caption", f'"{caption}"'), ("ClientHeight", h),
            ("ClientLeft", 45), ("ClientTop", 330), ("ClientWidth", w), ("LinkTopic", '"Form1"'),
            ("MaxButton", "0   'False"), ("MinButton", "0   'False"), ("ScaleHeight", h), ("ScaleWidth", w),
            ("ShowInTaskbar", "0   'False"),
            ("StartUpPosition", {1: "1  'CenterOwner", 2: "2  'CenterScreen"}[start])]


def btn25(name, caption, left, top, ti, default=False, cancel=False, w=1215):
    p = [("Caption", f'"{caption}"')]
    if cancel:
        p.append(("Cancel", "-1  'True"))
    if default:
        p.append(("Default", "-1  'True"))
    p += [("Height", 375), ("Left", left), ("TabIndex", ti), ("Top", top), ("Width", w)]
    return c25("CommandButton", name, p)


def lbl25(name, caption, left, top, w, h=255, ti=0, extra=()):
    return c25("Label", name, [("Caption", f'"{caption}"'), ("Height", h), ("Left", left), ("TabIndex", ti),
                               ("Top", top), ("Width", w)] + list(extra))


def txt25(name, left, top, w, ti, extra=()):
    return c25("TextBox", name, [("Height", 315), ("Left", left), ("TabIndex", ti), ("Top", top),
                                 ("Width", w)] + list(extra))


UCTL_ATTRS = """Attribute VB_Name = "{name}"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
"""


def phase25():
    # ------------------------------------------------------------ Forms
    vbz("Forms", "VB Data Form Wizard", "DataFormWizard6.Wizard")
    form25("Forms", "About Dialog", "frmAbout", dialog_props("About MyApp", 5730, 3195),
           lbl25("lblTitle", "Application Title", 240, 240, 5175, 360, 1, [("ForeColor", "&H00000000&")]) +
           lbl25("lblVersion", "Version", 240, 660, 5175, 255, 2) +
           lbl25("lblDescription", "App Description", 240, 1020, 5175, 735, 3) +
           c25("Line", "linSeparator", [("BorderColor", "&H00808080&"), ("X1", 240), ("X2", 5490), ("Y1", 1920),
                                        ("Y2", 1920)]) +
           lbl25("lblNote", "This program is provided as it is, without any warranty.", 240, 2100, 3855, 735, 4) +
           btn25("cmdOK", "OK", 4260, 2100, 0, default=True, cancel=True, w=1260) +
           btn25("cmdSysInfo", "&System Info...", 4260, 2580, 5, w=1260), r'''
' An About box: the name, version and description of the program come from App (Project > Properties > Make).

Private Sub Form_Load()
    Me.Caption = "About " & App.Title
    lblTitle.Caption = App.Title
    lblVersion.Caption = "Version " & App.Major & "." & App.Minor & "." & App.Revision
    If Len(App.FileDescription) > 0 Then lblDescription.Caption = App.FileDescription
End Sub

Private Sub cmdOK_Click()
    Unload Me
End Sub

Private Sub cmdSysInfo_Click()
    ' the system information program of Windows, if there is one
    On Error Resume Next
    Shell "msinfo32.exe", vbNormalFocus
    If Err.Number <> 0 Then
        MsgBox "The system information program is not available on this computer.", vbInformation, App.Title
    End If
End Sub
''')
    form25("Forms", "Dialog", "Dialog", dialog_props("Dialog Caption", 6030, 3195),
           btn25("OKButton", "OK", 4680, 480, 0) + btn25("CancelButton", "Cancel", 4680, 960, 1), r'''
' A dialog box with OK and Cancel: put its controls on the left.

Private Sub OKButton_Click()
    Unload Me
End Sub

Private Sub CancelButton_Click()
    Unload Me
End Sub
''')
    form25("Forms", "Log in Dialog", "frmLogin", dialog_props("Login", 3750, 1545, 2),
           c25("Label", "lblLabels", [("Caption", '"&User Name:"'), ("Height", 270), ("Index", 0), ("Left", 105),
                                      ("TabIndex", 0), ("Top", 150), ("Width", 1080)]) +
           txt25("txtUserName", 1290, 135, 2325, 1) +
           c25("Label", "lblLabels", [("Caption", '"&Password:"'), ("Height", 270), ("Index", 1), ("Left", 105),
                                      ("TabIndex", 2), ("Top", 540), ("Width", 1080)]) +
           txt25("txtPassword", 1290, 525, 2325, 3, [("IMEMode", "3  'DISABLE"), ("PasswordChar", '"*"')]) +
           btn25("cmdOK", "OK", 495, 1020, 4, default=True, w=1140) +
           btn25("cmdCancel", "Cancel", 2100, 1020, 5, cancel=True, w=1140), r'''
' A login box. After Show vbModal, LoginSucceeded says whether the password was right.

Public LoginSucceeded As Boolean

Private Sub Form_Load()
    txtUserName.Text = Environ$("USERNAME")
    If Len(txtUserName.Text) = 0 Then txtUserName.Text = Environ$("USER")
End Sub

Private Sub cmdCancel_Click()
    LoginSucceeded = False
    Me.Hide
End Sub

Private Sub cmdOK_Click()
    ' check the password here (this one takes "password")
    If txtPassword.Text = "password" Then
        LoginSucceeded = True
        Me.Hide
    Else
        MsgBox "The password is not correct. Try again.", vbExclamation, "Login"
        txtPassword.SetFocus
        txtPassword.SelStart = 0
        txtPassword.SelLength = Len(txtPassword.Text)
    End If
End Sub
''')
    odbc = c25("Frame", "fraConnection", [("Caption", '"Connection Values"'), ("Height", 2295), ("Left", 120),
                                          ("TabIndex", 0), ("Top", 120), ("Width", 5235)],
               "".join(c25("Label", n, [("Caption", f'"{cap}"'), ("Height", 255), ("Left", 135), ("TabIndex", 1 + 2 * i),
                                        ("Top", 330 + 360 * i), ("Width", 1125)], depth=2)
                       for i, (n, cap) in enumerate((("lblDSN", "&DSN:"), ("lblUID", "&UID:"), ("lblPWD", "&Password:"),
                                                    ("lblDatabase", "Data&base:"), ("lblServer", "&Server:"),
                                                    ("lblDriver", "Dri&ver:")))) +
               "".join(c25(k, n, [("Height", 315), ("Left", 1320), ("TabIndex", 2 + 2 * i), ("Top", 300 + 360 * i),
                                  ("Width", 3735)] + extra, depth=2)
                       for i, (k, n, extra) in enumerate((("ComboBox", "cboDSNList", [("Text", '""')]),
                                                         ("TextBox", "txtUID", []),
                                                         ("TextBox", "txtPWD", [("PasswordChar", '"*"')]),
                                                         ("TextBox", "txtDatabase", []),
                                                         ("TextBox", "txtServer", []),
                                                         ("ComboBox", "cboDrivers", [("Text", '""')])))))
    form25("Forms", "ODBC Log In", "frmODBCLogon", dialog_props("ODBC Logon", 5475, 3075, 2),
           odbc + btn25("cmdConnect", "&Connect", 1440, 2580, 13, default=True, w=1440) +
           btn25("cmdCancel", "&Cancel", 3120, 2580, 14, cancel=True, w=1440), r'''
' A connection to an ODBC data source: DSN, user, password, database, server, driver. Connect builds the
' connection string and opens it with ADO (CreateObject: no reference needed).

Public ConnectString As String

Private Sub Form_Load()
    cboDSNList.AddItem "(None)"
    cboDSNList.ListIndex = 0
    cboDrivers.AddItem "SQL Server"
    cboDrivers.AddItem "Microsoft Access Driver (*.mdb)"
    cboDrivers.AddItem "SQLite3 ODBC Driver"
End Sub

Private Function BuildConnectString() As String
    Dim s As String
    If cboDSNList.ListIndex > 0 Or (Len(cboDSNList.Text) > 0 And cboDSNList.Text <> "(None)") Then
        s = "DSN=" & cboDSNList.Text & ";"
    ElseIf Len(cboDrivers.Text) > 0 Then
        s = "DRIVER={" & cboDrivers.Text & "};"
    End If
    If Len(txtServer.Text) > 0 Then s = s & "SERVER=" & txtServer.Text & ";"
    If Len(txtDatabase.Text) > 0 Then s = s & "DATABASE=" & txtDatabase.Text & ";"
    If Len(txtUID.Text) > 0 Then s = s & "UID=" & txtUID.Text & ";"
    If Len(txtPWD.Text) > 0 Then s = s & "PWD=" & txtPWD.Text & ";"
    BuildConnectString = s
End Function

Private Sub cmdConnect_Click()
    Dim cn As Object
    ConnectString = BuildConnectString()
    On Error GoTo Failed
    Set cn = CreateObject("ADODB.Connection")
    cn.Open ConnectString
    cn.Close
    Me.Hide
    Exit Sub
Failed:
    MsgBox "Can't connect: " & Err.Description, vbExclamation, "ODBC Logon"
End Sub

Private Sub cmdCancel_Click()
    ConnectString = ""
    Me.Hide
End Sub
''')
    opts = c25("Frame", "fraSample", [("Caption", '"Sample Options"'), ("Height", 2535), ("Left", 120),
                                      ("TabIndex", 0), ("Top", 120), ("Width", 5535)],
               c25("CheckBox", "chkOption", [("Caption", '"Show the &toolbar"'), ("Height", 255), ("Index", 0),
                                             ("Left", 240), ("TabIndex", 1), ("Top", 360), ("Width", 3015)], depth=2) +
               c25("CheckBox", "chkOption", [("Caption", '"Show the status &bar"'), ("Height", 255), ("Index", 1),
                                             ("Left", 240), ("TabIndex", 2), ("Top", 720), ("Width", 3015)], depth=2) +
               c25("CheckBox", "chkOption", [("Caption", '"&Confirm before closing"'), ("Height", 255), ("Index", 2),
                                             ("Left", 240), ("TabIndex", 3), ("Top", 1080), ("Width", 3015)], depth=2) +
               c25("OptionButton", "optSize", [("Caption", '"&Small"'), ("Height", 255), ("Index", 0), ("Left", 3480),
                                               ("TabIndex", 4), ("Top", 360), ("Width", 1815)], depth=2) +
               c25("OptionButton", "optSize", [("Caption", '"&Medium"'), ("Height", 255), ("Index", 1),
                                               ("Left", 3480), ("TabIndex", 5), ("Top", 720), ("Width", 1815)],
                   depth=2) +
               c25("OptionButton", "optSize", [("Caption", '"&Large"'), ("Height", 255), ("Index", 2), ("Left", 3480),
                                               ("TabIndex", 6), ("Top", 1080), ("Width", 1815)], depth=2))
    form25("Forms", "Options Dialog", "frmOptions", dialog_props("Options", 5790, 3300),
           opts + btn25("cmdOK", "OK", 2040, 2820, 7, default=True, w=1095) +
           btn25("cmdCancel", "Cancel", 3270, 2820, 8, cancel=True, w=1095) +
           btn25("cmdApply", "&Apply", 4500, 2820, 9, w=1095), r'''
' Options kept in the registry of the program (SaveSetting / GetSetting): Apply keeps them, OK keeps them and closes.

Private Sub Form_Load()
    Dim i As Integer
    For i = 0 To 2
        chkOption(i).Value = Val(GetSetting(App.Title, "Options", "Option" & i, "0"))
    Next
    optSize(Val(GetSetting(App.Title, "Options", "Size", "1"))).Value = True
    cmdApply.Enabled = False
End Sub

Private Sub chkOption_Click(Index As Integer)
    cmdApply.Enabled = True
End Sub

Private Sub optSize_Click(Index As Integer)
    cmdApply.Enabled = True
End Sub

Private Sub cmdApply_Click()
    Dim i As Integer
    For i = 0 To 2
        SaveSetting App.Title, "Options", "Option" & i, CStr(chkOption(i).Value)
        If optSize(i).Value Then SaveSetting App.Title, "Options", "Size", CStr(i)
    Next
    cmdApply.Enabled = False
End Sub

Private Sub cmdOK_Click()
    If cmdApply.Enabled Then cmdApply_Click
    Unload Me
End Sub

Private Sub cmdCancel_Click()
    Unload Me
End Sub
''')
    sp = [("BorderStyle", "3  'Fixed Dialog"), ("ClientHeight", 3840), ("ClientLeft", 210), ("ClientTop", 1365),
          ("ClientWidth", 6990), ("ControlBox", "0   'False"), ("KeyPreview", "-1  'True"),
          ("LinkTopic", '"Form1"'), ("MaxButton", "0   'False"), ("MinButton", "0   'False"),
          ("ScaleHeight", 3840), ("ScaleWidth", 6990), ("ShowInTaskbar", "0   'False"),
          ("StartUpPosition", "2  'CenterScreen")]
    splash = c25("Frame", "fraSplash", [("Height", 3570), ("Left", 150), ("TabIndex", 0), ("Top", 60),
                                        ("Width", 6690)],
                 "".join(c25("Label", n, [("Alignment", "1  'Right Justify" if r else "0  'Left Justify"),
                                          ("Caption", f'"{cap}"'), ("Height", h), ("Left", l), ("TabIndex", i + 1),
                                          ("Top", t), ("Width", w)], depth=2)
                         for i, (n, cap, l, t, w, h, r) in enumerate((
                             ("lblCompany", "Company", 300, 300, 6000, 255, False),
                             ("lblProductName", "Product", 300, 900, 6000, 480, False),
                             ("lblPlatform", "Platform", 300, 1500, 6000, 255, True),
                             ("lblVersion", "Version", 300, 1860, 6000, 255, True),
                             ("lblCopyright", "Copyright", 300, 2700, 6000, 255, False),
                             ("lblLicenseTo", "Licensed to", 300, 3060, 6000, 255, False)))))
    form25("Forms", "Splash Screen", "frmSplash", sp, splash, r'''
' A splash screen: the names come from App. Any key or a click closes it.

Private Sub Form_Load()
    lblCompany.Caption = App.CompanyName
    lblProductName.Caption = App.Title
    lblVersion.Caption = "Version " & App.Major & "." & App.Minor & "." & App.Revision
    lblCopyright.Caption = App.LegalCopyright
    lblLicenseTo.Caption = "Licensed to " & Environ$("USERNAME") & Environ$("USER")
    #If Win32 Then
        lblPlatform.Caption = "Windows"
    #Else
        lblPlatform.Caption = "Linux"
    #End If
End Sub

Private Sub Form_KeyPress(KeyAscii As Integer)
    Unload Me
End Sub

Private Sub fraSplash_Click()
    Unload Me
End Sub
''')
    tip = [("BorderStyle", "3  'Fixed Dialog"), ("Caption", '"Tip of the Day"'), ("ClientHeight", 3285),
           ("ClientLeft", 2370), ("ClientTop", 2400), ("ClientWidth", 5415), ("LinkTopic", '"Form1"'),
           ("MaxButton", "0   'False"), ("MinButton", "0   'False"), ("ScaleHeight", 3285), ("ScaleWidth", 5415),
           ("ShowInTaskbar", "0   'False"), ("StartUpPosition", "2  'CenterScreen")]
    tipctl = (c25("CheckBox", "chkShowAtStartup", [("Caption", '"&Show Tips at Startup"'), ("Height", 315),
                                                     ("Left", 120), ("TabIndex", 3), ("Top", 2940), ("Width", 2655)]) +
              c25("PictureBox", "picTip", [("BackColor", "&H80000005&"), ("Height", 2715), ("Left", 120),
                                           ("ScaleHeight", 2655), ("ScaleWidth", 3675), ("TabIndex", 0),
                                           ("Top", 120), ("Width", 3735)],
                  c25("Label", "lblHeading", [("BackStyle", "0  'Transparent"), ("Caption", '"Did you know..."'),
                                              ("Height", 255), ("Left", 180), ("TabIndex", 4), ("Top", 180),
                                              ("Width", 3255)], depth=2) +
                  c25("Label", "lblTipText", [("BackStyle", "0  'Transparent"), ("Height", 1935), ("Left", 180),
                                              ("TabIndex", 5), ("Top", 540), ("Width", 3255)], depth=2)) +
              btn25("cmdOK", "OK", 4080, 120, 1, default=True, cancel=True) +
              btn25("cmdNextTip", "&Next Tip", 4080, 600, 2))
    form25("Forms", "Tip of the Day", "frmTip", tip, tipctl, r'''
' Tips from TIPOFDAY.TXT next to the program (one a line), or the ones below. "Show Tips at Startup" is kept with
' SaveSetting; the program shows the form when ShowTipsAtStartup says so.

Private Tips As New Collection
Private CurrentTip As Long

Public Function ShowTipsAtStartup() As Boolean
    ShowTipsAtStartup = GetSetting(App.Title, "Options", "Show Tips at Startup", "1") = "1"
End Function

Private Sub LoadTips()
    Dim f As Integer, s As String, file As String
    file = App.Path & "\TIPOFDAY.TXT"
    On Error GoTo NoFile
    If Len(Dir$(file)) > 0 Then
        f = FreeFile
        Open file For Input As #f
        Do While Not EOF(f)
            Line Input #f, s
            If Len(Trim$(s)) > 0 Then Tips.Add s
        Loop
        Close #f
    End If
NoFile:
    If Tips.Count = 0 Then
        Tips.Add "Press F1 on a keyword of the code for its help."
        Tips.Add "Ctrl+Space completes the word you are typing."
        Tips.Add "F8 runs the program one line at a time."
    End If
End Sub

Private Sub DoNextTip()
    CurrentTip = CurrentTip + 1
    If CurrentTip > Tips.Count Then CurrentTip = 1
    lblTipText.Caption = Tips(CurrentTip)
End Sub

Private Sub Form_Load()
    LoadTips
    chkShowAtStartup.Value = IIf(ShowTipsAtStartup(), vbChecked, vbUnchecked)
    Randomize
    CurrentTip = Int(Rnd * Tips.Count)
    DoNextTip
End Sub

Private Sub cmdNextTip_Click()
    DoNextTip
End Sub

Private Sub cmdOK_Click()
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    SaveSetting App.Title, "Options", "Show Tips at Startup", IIf(chkShowAtStartup.Value = vbChecked, "1", "0")
End Sub
''')
    web_obj = 'Object = "{EAB22AC0-30C1-11CF-A7EB-0000C05BAE0B}#1.1#0"; "ieframe.dll"'
    wb = [("ExtentX", 13150), ("ExtentY", 8070), ("ViewMode", 0), ("Offline", 0), ("Silent", 0),
          ("RegisterAsBrowser", 0), ("RegisterAsDropTarget", 1), ("AutoArrange", "0   'False"),
          ("NoClientEdge", "0   'False"), ("AlignLeft", "0   'False"), ("NoWebView", "0   'False"),
          ("HideFileNames", "0   'False"), ("SingleClick", "0   'False"), ("SingleSelection", "0   'False"),
          ("NoFolders", "0   'False"), ("Transparent", "0   'False"),
          ("ViewID", '"{0057D0E0-3573-11CF-AE69-08002B2E1262}"'), ("Location", '""')]
    web = ("".join(btn25(n, cap, 60 + 735 * i, 60, i, w=705) for i, (n, cap) in enumerate(
               (("cmdBack", "<"), ("cmdForward", ">"), ("cmdStop", "Stop"), ("cmdRefresh", "Reload"),
                ("cmdHome", "Home")))) +
           c25("ComboBox", "cboAddress", [("Height", 315), ("Left", 3780), ("TabIndex", 5), ("Top", 90),
                                          ("Width", 3675)]) +
           c25("SHDocVwCtl.WebBrowser", "brwWebBrowser",
               [("Height", 4575), ("Left", 60), ("TabIndex", 6), ("Top", 540), ("Width", 7455)] + wb))
    form25("Forms", "Web Browser", "frmBrowser",
           [("Caption", '"frmBrowser"'), ("ClientHeight", 5175), ("ClientLeft", 60), ("ClientTop", 345),
            ("ClientWidth", 7575), ("LinkTopic", '"Form1"'), ("ScaleHeight", 5175), ("ScaleWidth", 7575),
            ("ShowInTaskbar", "0   'False"), ("StartUpPosition", "3  'Windows Default")],
           web, r'''
' A small web browser: the buttons, the address (Enter goes there), the page.

Public StartingAddress As String

Private Sub Form_Load()
    If Len(StartingAddress) = 0 Then StartingAddress = "about:blank"
    cboAddress.Text = StartingAddress
    brwWebBrowser.Navigate StartingAddress
End Sub

Private Sub Form_Resize()
    On Error Resume Next
    cboAddress.Width = Me.ScaleWidth - cboAddress.Left - 60
    brwWebBrowser.Move 60, 540, Me.ScaleWidth - 120, Me.ScaleHeight - 600
End Sub

Private Sub cboAddress_KeyPress(KeyAscii As Integer)
    If KeyAscii = vbKeyReturn Then
        KeyAscii = 0
        brwWebBrowser.Navigate cboAddress.Text
    End If
End Sub

Private Sub cboAddress_Click()
    brwWebBrowser.Navigate cboAddress.Text
End Sub

Private Sub brwWebBrowser_NavigateComplete2(ByVal pDisp As Object, URL As Variant)
    Dim i As Integer
    On Error Resume Next
    Me.Caption = brwWebBrowser.LocationName
    For i = 0 To cboAddress.ListCount - 1
        If cboAddress.List(i) = brwWebBrowser.LocationURL Then Exit Sub
    Next
    cboAddress.AddItem brwWebBrowser.LocationURL, 0
    cboAddress.Text = brwWebBrowser.LocationURL
End Sub

Private Sub cmdBack_Click()
    On Error Resume Next
    brwWebBrowser.GoBack
End Sub

Private Sub cmdForward_Click()
    On Error Resume Next
    brwWebBrowser.GoForward
End Sub

Private Sub cmdStop_Click()
    On Error Resume Next
    brwWebBrowser.Stop
End Sub

Private Sub cmdRefresh_Click()
    On Error Resume Next
    brwWebBrowser.Refresh
End Sub

Private Sub cmdHome_Click()
    On Error Resume Next
    brwWebBrowser.GoHome
End Sub
''', objects=[web_obj])

    # ------------------------------------------------------------ Classes
    vbz("Classes", "VB Class Builder", "ClassBuilder6.Wizard")
    sys.path.insert(0, os.path.join(os.path.dirname(HERE), "ide"))
    sys.path.insert(0, os.path.join(os.path.dirname(HERE), "compiler"))
    from lbstudio import classbuilder as CB     # (the code of the two classes is the IDE's: Add Class Module)
    for file, name, text in (("Data Source", "clsDataSource", CB.DATA_SOURCE),
                             ("Complex Data Consumer", "clsComplexDataConsumer", CB.COMPLEX_CONSUMER)):
        write(os.path.join(OUT, "Classes", file + ".cls"), text.replace("{name}", name).replace("{exposed}", "True"))   # (public as VB6's: DEV-25 p25-c4)

    # ------------------------------------------------------------ User controls, property pages
    vbz("Userctls", "VB ActiveX Control Interface Wizard", "ControlWiz6.Wizard")
    uc = [("ClientHeight", 1200), ("ClientLeft", 0), ("ClientTop", 0), ("ClientWidth", 2400),
          ("ScaleHeight", 1200), ("ScaleWidth", 2400)]
    form25("Userctls", "Colorful Control", "ctlColorful", uc, "", r'''
' A control that paints itself from one colour to another, with its caption in the middle. StartColor, EndColor
' and Caption are kept with the form (ReadProperties / WriteProperties).

Private m_StartColor As OLE_COLOR
Private m_EndColor As OLE_COLOR
Private m_Caption As String

Public Event Click()

Public Property Get StartColor() As OLE_COLOR
    StartColor = m_StartColor
End Property
Public Property Let StartColor(ByVal v As OLE_COLOR)
    m_StartColor = v
    PropertyChanged "StartColor"
    UserControl.Refresh
End Property

Public Property Get EndColor() As OLE_COLOR
    EndColor = m_EndColor
End Property
Public Property Let EndColor(ByVal v As OLE_COLOR)
    m_EndColor = v
    PropertyChanged "EndColor"
    UserControl.Refresh
End Property

Public Property Get Caption() As String
    Caption = m_Caption
End Property
Public Property Let Caption(ByVal v As String)
    m_Caption = v
    PropertyChanged "Caption"
    UserControl.Refresh
End Property

Private Sub UserControl_InitProperties()
    m_StartColor = vbBlue
    m_EndColor = vbWhite
    m_Caption = Ambient.DisplayName
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    m_StartColor = PropBag.ReadProperty("StartColor", vbBlue)
    m_EndColor = PropBag.ReadProperty("EndColor", vbWhite)
    m_Caption = PropBag.ReadProperty("Caption", Ambient.DisplayName)
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "StartColor", m_StartColor, vbBlue
    PropBag.WriteProperty "EndColor", m_EndColor, vbWhite
    PropBag.WriteProperty "Caption", m_Caption, Ambient.DisplayName
End Sub

Private Sub UserControl_Paint()
    Dim i As Long, n As Long, r1 As Long, g1 As Long, b1 As Long, r2 As Long, g2 As Long, b2 As Long
    UserControl.ScaleMode = vbPixels
    n = UserControl.ScaleWidth
    If n < 1 Then Exit Sub
    r1 = m_StartColor And &HFF&: g1 = (m_StartColor \ &H100&) And &HFF&: b1 = (m_StartColor \ &H10000) And &HFF&
    r2 = m_EndColor And &HFF&: g2 = (m_EndColor \ &H100&) And &HFF&: b2 = (m_EndColor \ &H10000) And &HFF&
    For i = 0 To n - 1
        UserControl.Line (i, 0)-(i, UserControl.ScaleHeight), _
            RGB(r1 + (r2 - r1) * i \ n, g1 + (g2 - g1) * i \ n, b1 + (b2 - b1) * i \ n)
    Next
    UserControl.CurrentX = (UserControl.ScaleWidth - UserControl.TextWidth(m_Caption)) / 2
    UserControl.CurrentY = (UserControl.ScaleHeight - UserControl.TextHeight(m_Caption)) / 2
    UserControl.Print m_Caption
End Sub

Private Sub UserControl_Resize()
    UserControl.Refresh
End Sub

Private Sub UserControl_Click()
    RaiseEvent Click
End Sub
''', kind="UserControl", attrs=UCTL_ATTRS)
    form25("Userctls", "Control Events", "ctlEvents", uc, "", r'''
' The events of a control, raised from those of the UserControl: a starting point for a control of your own.

Public Event Click()
Public Event DblClick()
Public Event KeyDown(KeyCode As Integer, Shift As Integer)
Public Event KeyPress(KeyAscii As Integer)
Public Event KeyUp(KeyCode As Integer, Shift As Integer)
Public Event MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
Public Event MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
Public Event MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)

Public Property Get Enabled() As Boolean
    Enabled = UserControl.Enabled
End Property
Public Property Let Enabled(ByVal v As Boolean)
    UserControl.Enabled = v
    PropertyChanged "Enabled"
End Property

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    UserControl.Enabled = PropBag.ReadProperty("Enabled", True)
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Enabled", UserControl.Enabled, True
End Sub

Private Sub UserControl_Click()
    RaiseEvent Click
End Sub

Private Sub UserControl_DblClick()
    RaiseEvent DblClick
End Sub

Private Sub UserControl_KeyDown(KeyCode As Integer, Shift As Integer)
    RaiseEvent KeyDown(KeyCode, Shift)
End Sub

Private Sub UserControl_KeyPress(KeyAscii As Integer)
    RaiseEvent KeyPress(KeyAscii)
End Sub

Private Sub UserControl_KeyUp(KeyCode As Integer, Shift As Integer)
    RaiseEvent KeyUp(KeyCode, Shift)
End Sub

Private Sub UserControl_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    RaiseEvent MouseDown(Button, Shift, X, Y)
End Sub

Private Sub UserControl_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    RaiseEvent MouseMove(Button, Shift, X, Y)
End Sub

Private Sub UserControl_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    RaiseEvent MouseUp(Button, Shift, X, Y)
End Sub
''', kind="UserControl", attrs=UCTL_ATTRS)
    vbz("Proppage", "VB Property Page Wizard", "PropertyPageWizard6.Wizard")
    for d in ("MDIForms", "Modules"):           # (VB6 has none of its own there either)
        os.makedirs(os.path.join(OUT, d), exist_ok=True)

    # ------------------------------------------------------------ Projects
    vbz("Projects", "VB Application Wizard", "AppWizard6.Wizard")
    vbz("Projects", "VB Wizard Manager", "WizMan6.Connect")
    from lbstudio import vbmodel as VM, ocxlib, dsrmodel
    from lbstudio.vbmodel import parse_source
    pdir = os.path.join(OUT, "Projects")

    def save(p, file):
        p.save(os.path.join(pdir, file + ".vbp"))

    def add_object(p, line):                    # (after the References, as VB6 writes them)
        ents = p.vbp.entries
        last = max([i for i, (k, v) in enumerate(ents) if v is not None and k.strip() in ("Reference", "Object")]
                   or [0])
        ents.insert(last + 1, ["Object", line])
    # Addin: what File > New Project > Addin made before (vbmodel.new_addin_project)
    save(VM.new_addin_project("cp1252"), "Addin")
    # Data Project: a form, a Data Environment and a Data Report, and the controls of data
    p = VM.VBProject.new("cp1252", "Exe", "DataProject")
    p.modules.clear()
    p.vbp.entries[:] = [e for e in p.vbp.entries if not (e[1] is not None and e[0].strip() in ("Form", "Startup"))]
    text = ("VERSION 5.00\nBegin VB.Form frmDataEnv \n   Caption         =   \"Data Project\"\n"
            "   ClientHeight    =   3195\n   ClientLeft      =   60\n   ClientTop       =   345\n"
            "   ClientWidth     =   4680\n   LinkTopic       =   \"Form1\"\n   ScaleHeight     =   3195\n"
            "   ScaleWidth      =   4680\n   StartUpPosition =   3  'Windows Default\n"
            "   Begin VB.Label lblHelp \n      Caption         =   \"Make the connection and the commands of "
            "DataEnvironment1, then drag a command onto the form, or show it with DataReport1.\"\n"
            "      Height          =   975\n      Left            =   240\n      TabIndex        =   0\n"
            "      Top             =   240\n      Width           =   4215\n   End\nEnd\n" +
            FORM_ATTRS.format(name="frmDataEnv") + "Option Explicit\n")
    sf = parse_source(text.replace("\n", "\r\n"), None, "Form", True, "cp1252")
    sf.encoding = "cp1252"
    m = VM.Module(p, "Form", "frmDataEnv", "frmDataEnv.frm", sf)
    p.modules.append(m)
    p._vbp_add(m)
    p.add_designer("DataEnvironment", "DataEnvironment1")
    p.add_designer("DataReport", "DataReport1")
    for key in ("MSAdodcLib", "MSDataGridLib", "MSDataListLib", "MSHierarchicalFlexGridLib"):
        lib = next(x for x in ocxlib.LIBS if x.key == key)
        add_object(p, lib.vbp_line)
    p.vbp.set("Startup", "frmDataEnv", quote=True)
    p.vbp.set("Title", "DataProject", quote=True)
    for x in p.modules:
        x.dirty = True
    save(p, "Data Project")
    # VB Enterprise Edition Controls: a Standard EXE with the controls of VB6 Enterprise in its Toolbox
    p = VM.VBProject.new("cp1252", "Exe", "Project1")
    for key in ("MSRDC", "TabDlg", "MSFlexGridLib", "MSComDlg", "MSComctlLib", "MSComCtl2", "InetCtlsObjects",
                "RichTextLib", "MSChart20Lib", "MSWinsockLib", "MSMAPI", "MCI", "PicClip", "SysInfoLib", "MSCommLib",
                "MSMask", "MSDataGridLib", "MSDataListLib", "ComCtl3", "MSAdodcLib", "MSHierarchicalFlexGridLib"):
        lib = next(x for x in ocxlib.LIBS if x.key == key)
        add_object(p, lib.vbp_line)
    for x in p.modules:
        x.dirty = True
    save(p, "VB Enterprise Edition Controls")
    _ = dsrmodel


def main():
    # ------------------------------------------------------------ Code
    bas("Center Form", "modCenterForm", r'''
' Puts a form in the middle of the screen, or in the middle of another form.
'   CenterForm Me
'   CenterForm frmOptions, frmMain

Public Sub CenterForm(ByVal frm As Form, Optional ByVal owner As Form)
    If owner Is Nothing Then
        frm.Move (Screen.Width - frm.Width) \ 2, (Screen.Height - frm.Height) \ 2
    Else
        frm.Move owner.Left + (owner.Width - frm.Width) \ 2, owner.Top + (owner.Height - frm.Height) \ 2
    End If
End Sub
''')
    bas("INI Files", "modIniFiles", r'''
' Reads and writes the keys of an .ini file ([Section] and Key=Value lines) with the file statements of Basic, on
' every system.
'   s = IniRead(App.Path & "/settings.ini", "Window", "Left", "0")
'   IniWrite App.Path & "/settings.ini", "Window", "Left", CStr(Me.Left)

Public Function IniRead(ByVal file As String, ByVal section As String, ByVal key As String, _
                        Optional ByVal dflt As String = "") As String
    Dim f As Integer, ln As String, inSection As Boolean, p As Long
    IniRead = dflt
    If Dir$(file) = "" Then Exit Function
    f = FreeFile
    Open file For Input As #f
    Do While Not EOF(f)
        Line Input #f, ln
        ln = Trim$(ln)
        If Left$(ln, 1) = "[" Then
            inSection = (StrComp(ln, "[" & section & "]", vbTextCompare) = 0)
        ElseIf inSection Then
            p = InStr(ln, "=")
            If p > 0 Then
                If StrComp(Trim$(Left$(ln, p - 1)), key, vbTextCompare) = 0 Then
                    IniRead = Trim$(Mid$(ln, p + 1))
                    Exit Do
                End If
            End If
        End If
    Loop
    Close #f
End Function

Public Sub IniWrite(ByVal file As String, ByVal section As String, ByVal key As String, ByVal value As String)
    Dim f As Integer, ln As String, lines() As String, n As Long, i As Long
    Dim inSection As Boolean, sectionAt As Long, keyAt As Long, p As Long
    sectionAt = -1: keyAt = -1
    ReDim lines(0)
    If Dir$(file) <> "" Then
        f = FreeFile
        Open file For Input As #f
        Do While Not EOF(f)
            Line Input #f, ln
            ReDim Preserve lines(n)
            lines(n) = ln
            If Left$(Trim$(ln), 1) = "[" Then
                inSection = (StrComp(Trim$(ln), "[" & section & "]", vbTextCompare) = 0)
                If inSection Then sectionAt = n
            ElseIf inSection And keyAt < 0 Then
                p = InStr(ln, "=")
                If p > 0 Then
                    If StrComp(Trim$(Left$(ln, p - 1)), key, vbTextCompare) = 0 Then keyAt = n
                End If
            End If
            n = n + 1
        Loop
        Close #f
    End If
    f = FreeFile
    Open file For Output As #f
    For i = 0 To n - 1
        If i = keyAt Then
            Print #f, key & "=" & value
        Else
            Print #f, lines(i)
        End If
        If i = sectionAt And keyAt < 0 Then Print #f, key & "=" & value
    Next
    If sectionAt < 0 Then
        Print #f, "[" & section & "]"
        Print #f, key & "=" & value
    End If
    Close #f
End Sub
''')
    bas("Resource Strings", "modResStrings", r'''
' Gives a form and its controls their texts from the string table of the project's .res file: the number of the string
' in the Tag of the form or of a control, or in the Caption of a menu (for example Tag = 101).
'   LoadFormStrings Me

Public Sub LoadFormStrings(ByVal frm As Form)
    Dim c As Object
    On Error Resume Next
    If IsNumeric(frm.Tag) Then frm.Caption = LoadResString(CLng(frm.Tag))
    For Each c In frm.Controls
        If TypeOf c Is Menu Then
            If IsNumeric(c.Caption) Then c.Caption = LoadResString(CLng(c.Caption))
        ElseIf IsNumeric(c.Tag) Then
            Select Case TypeName(c)
            Case "TextBox", "ComboBox"
                c.Text = LoadResString(CLng(c.Tag))
            Case Else
                c.Caption = LoadResString(CLng(c.Tag))
            End Select
        End If
    Next
End Sub
''')
    # ------------------------------------------------------------ Menus
    frm("Menus", "File Menu", "frmFileMenu", 4680, 3195, menu("mnuFile", "&File", [
        ("mnuFileNew", "&New", "^N"), ("mnuFileOpen", "&Open...", "^O"), ("mnuFileSave", "&Save", "^S"),
        ("mnuFileSaveAs", "Save &As...", ""), ("mnuFileSep1", "-", ""), ("mnuFilePrint", "&Print...", "^P"),
        ("mnuFileSep2", "-", ""), ("mnuFileExit", "E&xit", "")]), r'''
Private Sub mnuFileNew_Click()
    ' File > New: start a new document here
End Sub

Private Sub mnuFileOpen_Click()
    ' File > Open...: ask for a file and read it here
End Sub

Private Sub mnuFileSave_Click()
    ' File > Save: write the document here
End Sub

Private Sub mnuFileSaveAs_Click()
    ' File > Save As...: ask for a name, then save
End Sub

Private Sub mnuFilePrint_Click()
    ' File > Print...: print the document here
End Sub

Private Sub mnuFileExit_Click()
    Unload Me
End Sub
''')
    frm("Menus", "Edit Menu", "frmEditMenu", 4680, 3195, menu("mnuEdit", "&Edit", [
        ("mnuEditUndo", "&Undo", "^Z"), ("mnuEditSep1", "-", ""), ("mnuEditCut", "Cu&t", "^X"),
        ("mnuEditCopy", "&Copy", "^C"), ("mnuEditPaste", "&Paste", "^V"), ("mnuEditDelete", "&Delete", "{DEL}"),
        ("mnuEditSep2", "-", ""), ("mnuEditSelectAll", "Select &All", "^A")]), r'''
Private Sub mnuEditUndo_Click()
    ' Edit > Undo
End Sub

Private Sub mnuEditCut_Click()
    If TypeOf Screen.ActiveControl Is TextBox Then
        Clipboard.Clear
        Clipboard.SetText Screen.ActiveControl.SelText
        Screen.ActiveControl.SelText = ""
    End If
End Sub

Private Sub mnuEditCopy_Click()
    If TypeOf Screen.ActiveControl Is TextBox Then
        Clipboard.Clear
        Clipboard.SetText Screen.ActiveControl.SelText
    End If
End Sub

Private Sub mnuEditPaste_Click()
    If TypeOf Screen.ActiveControl Is TextBox Then Screen.ActiveControl.SelText = Clipboard.GetText
End Sub

Private Sub mnuEditDelete_Click()
    If TypeOf Screen.ActiveControl Is TextBox Then Screen.ActiveControl.SelText = ""
End Sub

Private Sub mnuEditSelectAll_Click()
    If TypeOf Screen.ActiveControl Is TextBox Then
        Screen.ActiveControl.SelStart = 0
        Screen.ActiveControl.SelLength = Len(Screen.ActiveControl.Text)
    End If
End Sub
''')
    frm("Menus", "View Menu", "frmViewMenu", 4680, 3195, menu("mnuView", "&View", [
        ("mnuViewToolbar", "&Toolbar", ""), ("mnuViewStatusBar", "&Status Bar", ""), ("mnuViewSep1", "-", ""),
        ("mnuViewRefresh", "&Refresh", "{F5}")]).replace(
        "Caption         =   \"&Toolbar\"\n", "Caption         =   \"&Toolbar\"\n         Checked         =   -1  'True\n").replace(
        "Caption         =   \"&Status Bar\"\n", "Caption         =   \"&Status Bar\"\n         Checked         =   -1  'True\n"),
        r'''
Private Sub mnuViewToolbar_Click()
    mnuViewToolbar.Checked = Not mnuViewToolbar.Checked
    ' show or hide the toolbar here
End Sub

Private Sub mnuViewStatusBar_Click()
    mnuViewStatusBar.Checked = Not mnuViewStatusBar.Checked
    ' show or hide the status bar here
End Sub

Private Sub mnuViewRefresh_Click()
    Me.Refresh
End Sub
''')
    frm("Menus", "Window Menu", "frmWindowMenu", 4680, 3195, menu("mnuWindow", "&Window", [
        ("mnuWindowCascade", "&Cascade", ""), ("mnuWindowTileH", "Tile &Horizontally", ""),
        ("mnuWindowTileV", "Tile &Vertically", ""), ("mnuWindowArrange", "&Arrange Icons", "")],
        extra="      WindowList      =   -1  'True\n"), r'''
' (for an MDI form: the open child forms are listed under these commands)

Private Sub mnuWindowCascade_Click()
    Me.Arrange vbCascade
End Sub

Private Sub mnuWindowTileH_Click()
    Me.Arrange vbTileHorizontal
End Sub

Private Sub mnuWindowTileV_Click()
    Me.Arrange vbTileVertical
End Sub

Private Sub mnuWindowArrange_Click()
    Me.Arrange vbArrangeIcons
End Sub
''')
    frm("Menus", "Help Menu", "frmHelpMenu", 4680, 3195, menu("mnuHelp", "&Help", [
        ("mnuHelpContents", "&Contents", "{F1}"), ("mnuHelpSearch", "&Search...", ""), ("mnuHelpSep1", "-", ""),
        ("mnuHelpAbout", "&About...", "")]), r'''
Private Sub mnuHelpContents_Click()
    ' Help > Contents: open the help of the program here (App.HelpFile)
End Sub

Private Sub mnuHelpSearch_Click()
    ' Help > Search...
End Sub

Private Sub mnuHelpAbout_Click()
    MsgBox App.Title & " " & App.Major & "." & App.Minor & "." & App.Revision, vbInformation, "About " & App.Title
End Sub
''')
    # ------------------------------------------------------------ Controls
    up, down = frx_picture(arrow_bmp(True)), frx_picture(arrow_bmp(False))
    os.makedirs(os.path.join(OUT, "Controls"), exist_ok=True)
    with open(os.path.join(OUT, "Controls", "Mover ListBox.frx"), "wb") as f:
        f.write(up + down)

    def ctl(kind, name, props):
        out = f"   Begin VB.{kind} {name} \n"
        for k, v in props:
            out += f"      {k:<16}=   {v}\n"
        return out + "   End\n"
    btn = lambda name, cap, top, ti: ctl("CommandButton", name, [("Caption", f'"{cap}"'), ("Height", 375),
                                                                  ("Left", 2280), ("TabIndex", ti), ("Top", top),
                                                                  ("Width", 615)])
    frm("Controls", "Mover ListBox", "frmMoverListBox", 6000, 2400,
        ctl("ListBox", "lstAvailable", [("Height", 1815), ("Left", 120), ("TabIndex", 1), ("Top", 360),
                                        ("Width", 2040)]) +
        btn("cmdAdd", ">", 360, 2) + btn("cmdAddAll", ">>", 810, 3) + btn("cmdRemove", "<", 1260, 4) +
        btn("cmdRemoveAll", "<<", 1710, 5) +
        ctl("ListBox", "lstSelected", [("Height", 1815), ("Left", 3015), ("TabIndex", 7), ("Top", 360),
                                       ("Width", 2040)]) +
        ctl("CommandButton", "cmdUp", [("Height", 435), ("Left", 5280), ("Picture", '"Mover ListBox.frx":0000'),
                                       ("Style", "1  'Graphical"), ("TabIndex", 8), ("ToolTipText", '"Move Up"'),
                                       ("Top", 720), ("Width", 435)]) +
        ctl("CommandButton", "cmdDown", [("Height", 435), ("Left", 5280),
                                         ("Picture", '"Mover ListBox.frx":%04X' % len(up)),
                                         ("Style", "1  'Graphical"), ("TabIndex", 9), ("ToolTipText", '"Move Down"'),
                                         ("Top", 1320), ("Width", 435)]) +
        ctl("Label", "lblAvailable", [("Caption", '"&Available:"'), ("Height", 255), ("Left", 120), ("TabIndex", 0),
                                      ("Top", 120), ("Width", 2040)]) +
        ctl("Label", "lblSelected", [("Caption", '"&Selected:"'), ("Height", 255), ("Left", 3015), ("TabIndex", 6),
                                     ("Top", 120), ("Width", 2040)]), r'''
' Two lists: the items of lstAvailable go to lstSelected and back; cmdUp / cmdDown change the order of lstSelected.

Private Sub MoveItem(ByVal src As ListBox, ByVal dst As ListBox)
    If src.ListIndex < 0 Then Exit Sub
    dst.AddItem src.List(src.ListIndex)
    src.RemoveItem src.ListIndex
End Sub

Private Sub MoveAll(ByVal src As ListBox, ByVal dst As ListBox)
    Do While src.ListCount > 0
        dst.AddItem src.List(0)
        src.RemoveItem 0
    Loop
End Sub

Private Sub cmdAdd_Click()
    MoveItem lstAvailable, lstSelected
End Sub

Private Sub cmdAddAll_Click()
    MoveAll lstAvailable, lstSelected
End Sub

Private Sub cmdRemove_Click()
    MoveItem lstSelected, lstAvailable
End Sub

Private Sub cmdRemoveAll_Click()
    MoveAll lstSelected, lstAvailable
End Sub

Private Sub lstAvailable_DblClick()
    cmdAdd_Click
End Sub

Private Sub lstSelected_DblClick()
    cmdRemove_Click
End Sub

Private Sub cmdUp_Click()
    Dim i As Integer, s As String
    i = lstSelected.ListIndex
    If i < 1 Then Exit Sub
    s = lstSelected.List(i)
    lstSelected.RemoveItem i
    lstSelected.AddItem s, i - 1
    lstSelected.ListIndex = i - 1
End Sub

Private Sub cmdDown_Click()
    Dim i As Integer, s As String
    i = lstSelected.ListIndex
    If i < 0 Or i >= lstSelected.ListCount - 1 Then Exit Sub
    s = lstSelected.List(i)
    lstSelected.RemoveItem i
    lstSelected.AddItem s, i + 1
    lstSelected.ListIndex = i + 1
End Sub
''')
    frm("Controls", "OK Cancel Buttons", "frmOKCancel", 4680, 3195,
        ctl("CommandButton", "cmdOK", [("Caption", '"OK"'), ("Default", "-1  'True"), ("Height", 375),
                                       ("Left", 2160), ("TabIndex", 0), ("Top", 2640), ("Width", 1095)]) +
        ctl("CommandButton", "cmdCancel", [("Cancel", "-1  'True"), ("Caption", '"Cancel"'), ("Height", 375),
                                           ("Left", 3360), ("TabIndex", 1), ("Top", 2640), ("Width", 1095)]), r'''
Private Sub cmdOK_Click()
    ' use what the user chose here
    Unload Me
End Sub

Private Sub cmdCancel_Click()
    Unload Me
End Sub
''')
    frm("Controls", "File Picker", "frmFilePicker", 6000, 3600,
        ctl("TextBox", "txtFile", [("Height", 315), ("Left", 120), ("TabIndex", 1), ("Top", 360),
                                   ("Width", 2655)]) +
        ctl("FileListBox", "filFiles", [("Height", 2430), ("Left", 120), ("TabIndex", 2), ("Top", 780),
                                        ("Width", 2655)]) +
        ctl("DirListBox", "dirFolders", [("Height", 2340), ("Left", 2940), ("TabIndex", 4), ("Top", 360),
                                         ("Width", 2895)]) +
        ctl("DriveListBox", "drvDrives", [("Height", 315), ("Left", 2940), ("TabIndex", 5), ("Top", 2820),
                                          ("Width", 2895)]) +
        ctl("Label", "lblFile", [("Caption", '"File &name:"'), ("Height", 255), ("Left", 120), ("TabIndex", 0),
                                 ("Top", 120), ("Width", 2655)]) +
        ctl("Label", "lblFolders", [("Caption", '"&Folders:"'), ("Height", 255), ("Left", 2940), ("TabIndex", 3),
                                    ("Top", 120), ("Width", 2895)]), r'''
' A file name from a folder: the drive changes the folders, the folder the files, a file the name.

Private Sub drvDrives_Change()
    On Error Resume Next
    dirFolders.Path = drvDrives.Drive
End Sub

Private Sub dirFolders_Change()
    filFiles.Path = dirFolders.Path
End Sub

Private Sub filFiles_Click()
    txtFile.Text = filFiles.FileName
End Sub
''')
    phase25()
    print("templates written:", OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main())
