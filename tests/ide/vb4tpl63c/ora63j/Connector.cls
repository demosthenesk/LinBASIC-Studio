VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Connector"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Private gApp As Object
Private gMenu As Object
Private gLine As Object
Private mCookie As Long
Private mFC As Long
Private mPT As Long
Private gPT As Object

Public Sub ConnectAddIn(VBInst As Object)
    On Error Resume Next
    Set gApp = VBInst
    L "J ConnectAddIn ActiveProject=" & TN(VBInst.ActiveProject)
    Err.Clear
    mFC = gApp.FileControl.ConnectEvents(Me)
    L "J FileControl.ConnectEvents>0=" & (mFC <> 0) & " err=" & Err.Number
    Err.Clear
    Set gMenu = VBInst.AddInMenu
    Set gLine = gMenu.MenuItems.Add("LbOra63J &Templates")
    mCookie = gLine.ConnectEvents(Me)
    L "J menu err=" & Err.Number
    Err.Clear
End Sub

Public Sub DisconnectAddIn(Mode As Integer)
    On Error Resume Next
    L "J DisconnectAddIn " & Mode
    gApp.FileControl.DisconnectEvents mFC
End Sub

Public Sub AfterAddFile(FileName As Variant)
    L "J AfterAddFile " & VV(FileName)
End Sub

Public Sub AfterChangeFileName(FileType As Variant, NewName As Variant, OldName As Variant)
    L "J AfterChangeFileName " & VV(FileType) & " " & VV(NewName) & " " & VV(OldName)
End Sub

Public Sub AfterCloseFile(FileNames As Variant)
    L "J AfterCloseFile " & VV(FileNames)
End Sub

Public Sub AfterWriteFile(FileName As Variant, Result As Variant)
    L "J AfterWriteFile " & VV(FileName) & " " & VV(Result)
End Sub

Public Sub AfterRemoveFile(FileName As Variant)
    L "J AfterRemoveFile " & VV(FileName)
End Sub

Public Sub BeforeLoadFile(FileNames As Variant)
    L "J BeforeLoadFile " & VV(FileNames)
End Sub

Public Sub DoGetAddFileName(FileNames As Variant, CancelDefault As Variant)
    L "J DoGetAddFileName " & VV(FileNames) & " " & VV(CancelDefault)
End Sub

Public Sub DoGetNewFileName(FileType As Variant, NewName As Variant, OldName As Variant, CancelDefault As Variant)
    L "J DoGetNewFileName " & VV(FileType) & " " & VV(NewName) & " " & VV(OldName) & " " & VV(CancelDefault)
End Sub

Public Sub DoGetOpenProjectName(ProjectName As Variant, CancelDefault As Variant)
    L "J DoGetOpenProjectName " & VV(ProjectName) & " " & VV(CancelDefault)
End Sub

Public Sub RequestChangeFileName(FileType As Variant, NewName As Variant, OldName As Variant, Cancel As Variant)
    L "J RequestChangeFileName " & VV(FileType) & " " & VV(NewName) & " " & VV(OldName) & " " & VV(Cancel)
End Sub

Public Sub RequestWriteFile(FileName As Variant, Cancel As Variant)
    L "J RequestWriteFile " & VV(FileName) & " " & VV(Cancel)
End Sub

Public Sub AfterNewProject(ProjectName As Variant)
    L "J AfterNewProject " & VV(ProjectName)
End Sub

Public Sub CheckIn()
    L "J CheckIn"
End Sub

Private Sub DumpProps(ByVal what As String, ps As Object)
    Dim i As Long, n As Long, pr As Object, nm As String
    On Error Resume Next
    n = -1
    n = ps.Count
    L "J   " & what & " Properties " & TN(ps) & " Count=" & n & " err=" & Err.Number
    Err.Clear
    nm = ""
    For i = 0 To 6
        Set pr = Nothing
        Set pr = ps.Item(i)
        If Err.Number Then
            nm = nm & " (" & i & ":err " & Err.Number & ")"
            Err.Clear
        Else
            nm = nm & " " & i & ":" & pr.Name
        End If
    Next
    L "J   " & what & " Properties.Item(0..6)=" & nm
    Set pr = ps.Item(n)
    L "J   " & what & " Properties(Count)=" & TN(pr) & " err=" & Err.Number
    Err.Clear
    Set pr = ps("Name")
    L "J   " & what & " Properties(""Name"")=" & TN(pr) & " Parent=" & TN(pr.Parent) & " err=" & Err.Number
    Err.Clear
    L "J   " & what & " Name=" & ps("Name").Value & " err=" & Err.Number
    Err.Clear
    L "J   " & what & " Caption=" & ps("Caption").Value & " err=" & Err.Number
    Err.Clear
    L "J   " & what & " Left=" & ps("Left").Value & " err=" & Err.Number
    Err.Clear
    L "J   " & what & " Top=" & ps("Top").Value & " err=" & Err.Number
    Err.Clear
    L "J   " & what & " Index=" & VV(ps("Index").Value) & " err=" & Err.Number
    Err.Clear
    L "J   " & what & " NoSuch err=" & TN(ps("NoSuch")) & " " & Err.Number
    Err.Clear
End Sub

Private Sub DumpForm(ByVal what As String, f As Object)
    Dim i As Long, n As Long, c As Object, cs As Object
    On Error Resume Next
    L "J  " & what & "=" & TN(f)
    If f Is Nothing Then Exit Sub
    L "J  " & what & " Parent=" & TN(f.Parent) & " Application=" & TN(f.Application) & " err=" & Err.Number
    Err.Clear
    DumpProps what, f.Properties
    Err.Clear
    Set cs = f.ControlTemplates
    n = -1
    n = cs.Count
    L "J  " & what & " ControlTemplates=" & TN(cs) & " Count=" & n & " Parent=" & TN(cs.Parent) & " err=" & Err.Number
    Err.Clear
    For i = 0 To n
        Set c = Nothing
        Set c = cs.Item(i)
        If Err.Number Then
            L "J  " & what & " ControlTemplates(" & i & ") err=" & Err.Number
            Err.Clear
        Else
            L "J  " & what & " ControlTemplates(" & i & ")=" & TN(c) & " ClassName=" & c.ClassName & " Container=" & TN(c.Container) & " err=" & Err.Number
            Err.Clear
            DumpProps what & "." & i, c.Properties
        End If
    Next
    Set c = cs.Item("Command1")
    L "J  " & what & " ControlTemplates(""Command1"")=" & TN(c) & " err=" & Err.Number
    Err.Clear
    n = -1
    n = f.SelectedControlTemplates.Count
    L "J  " & what & " SelectedControlTemplates.Count=" & n & " err=" & Err.Number
    Err.Clear
    Set c = f.SelectedControlTemplates.Item(0)
    L "J  " & what & " SelectedControlTemplates(0)=" & TN(c) & " err=" & Err.Number
    Err.Clear
End Sub

Public Sub AfterClick()
    Dim p As Object, cs As Object, c As Object, f As Object, ct As Object, i As Long, n As Long
    On Error Resume Next
    L "J AfterClick"
    Set p = gApp.ActiveProject
    L "J ActiveProject=" & TN(p) & " err=" & Err.Number
    Err.Clear
    If gPT Is Nothing Then
        Set gPT = p
        mPT = p.ConnectEvents(Me)
        L "J ProjectTemplate.ConnectEvents>0=" & (mPT <> 0) & " err=" & Err.Number
        Err.Clear
    End If
    L "J FileName=" & FileOf(p.FileName) & " IsDirty=" & p.IsDirty & " err=" & Err.Number
    Err.Clear
    Set cs = p.Components
    n = -1
    n = cs.Count
    L "J Components=" & TN(cs) & " Count=" & n & " Parent=" & TN(cs.Parent) & " err=" & Err.Number
    Err.Clear
    For i = 0 To n
        Set c = Nothing
        Set c = cs.Item(i)
        If Err.Number Then
            L "J Components(" & i & ") err=" & Err.Number
            Err.Clear
        Else
            L "J Components(" & i & ")=" & TN(c)
            L "J  Name=" & c.Name & " err=" & Err.Number
            Err.Clear
            L "J  FileCount=" & c.FileCount & " err=" & Err.Number
            Err.Clear
            L "J  FileNames(0)=" & FileOf(c.FileNames(0)) & " err=" & Err.Number
            Err.Clear
            L "J  FileNames(1)=" & FileOf(c.FileNames(1)) & " err=" & Err.Number
            Err.Clear
            L "J  IsDirty=" & c.IsDirty & " err=" & Err.Number
            Err.Clear
            L "J  IconState=" & c.IconState & " err=" & Err.Number
            Err.Clear
            L "J  Parent=" & TN(c.Parent) & " Application=" & TN(c.Application) & " err=" & Err.Number
            Err.Clear
        End If
    Next
    Set c = cs.Item("Module1")
    L "J Components(""Module1"")=" & TN(c) & " err=" & Err.Number
    Err.Clear
    n = -1
    n = p.SelectedComponents.Count
    L "J SelectedComponents.Count=" & n & " err=" & Err.Number
    Err.Clear
    Set c = p.SelectedComponents.Item(0)
    L "J SelectedComponents(0)=" & TN(c) & " " & c.Name & " err=" & Err.Number
    Err.Clear
    Set c = p.SelectedComponents.Item(1)
    L "J SelectedComponents(1)=" & TN(c) & " " & c.Name & " err=" & Err.Number
    Err.Clear
    Set f = p.ActiveForm
    L "J ActiveForm err=" & Err.Number
    Err.Clear
    DumpForm "ActiveForm", f
    If Not f Is Nothing Then
        Set ct = f.ControlTemplates.Add("VB.CommandButton")
        L "J ControlTemplates.Add(VB.CommandButton)=" & TN(ct) & " err=" & Err.Number
        Err.Clear
        If Not ct Is Nothing Then DumpProps "added", ct.Properties
        Err.Clear
        Set ct = f.AddMenuTemplate("mnuJ", Nothing)
        L "J AddMenuTemplate(mnuJ)=" & TN(ct) & " err=" & Err.Number
        Err.Clear
        If Not ct Is Nothing Then L "J  menu ClassName=" & ct.ClassName & " Name=" & ct.Properties("Name").Value & " err=" & Err.Number
        Err.Clear
        Set ct = f.ControlTemplates.Item("Command1")
        ct.Properties("Caption").Value = "Changed"
        ct.Properties("Left").Value = 720
        L "J Command1 Caption=" & ct.Properties("Caption").Value & " Left=" & ct.Properties("Left").Value & " err=" & Err.Number
        Err.Clear
        Set ct = f.ControlTemplates.Add("VB.TextBox")
        L "J ControlTemplates.Add(VB.TextBox)=" & TN(ct) & " Name=" & ct.Properties("Name").Value & " err=" & Err.Number
        Err.Clear
        Set ct = f.ControlTemplates.Add("CommandButton")
        L "J ControlTemplates.Add(CommandButton)=" & TN(ct) & " err=" & Err.Number
        Err.Clear
        Set ct = f.ControlTemplates.Add("VB.NoSuch")
        L "J ControlTemplates.Add(VB.NoSuch)=" & TN(ct) & " err=" & Err.Number
        Err.Clear
        L "J ControlTemplates.Count=" & f.ControlTemplates.Count
        f.InsertFile "C:\p63c\proj63j\Ins.txt"
        L "J ActiveForm.InsertFile err=" & Err.Number
        Err.Clear
    End If
    Set f = p.AddFormTemplate
    L "J AddFormTemplate err=" & Err.Number
    Err.Clear
    DumpForm "NewForm", f
    Dim rp As String
    rp = "?"
    rp = p.ReadProperty("LbOra63J", "Key")
    L "J ReadProperty(missing)=" & rp & " err=" & Err.Number & " " & Err.Description
    Err.Clear
    p.WriteProperty "LbOra63J", "Key", "J1"
    L "J WriteProperty err=" & Err.Number & " ReadProperty=" & p.ReadProperty("LbOra63J", "Key")
    Err.Clear
    Set c = cs.Item("Module1")
    c.InsertFile "C:\p63c\proj63j\Ins.txt"
    L "J Component.InsertFile err=" & Err.Number
    Err.Clear
    L "J IsDirty=" & p.IsDirty & " Components.Count=" & p.Components.Count
End Sub
