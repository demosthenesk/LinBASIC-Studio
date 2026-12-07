#!/usr/bin/env python3
# LinBASIC Studio - the templates of the Template Manager (phase 22.2)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""Writes ide/lbstudio/data/templates/{Code,Menus,Controls}: the code snippets, menus and control sets that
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
    print("templates written:", OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main())
