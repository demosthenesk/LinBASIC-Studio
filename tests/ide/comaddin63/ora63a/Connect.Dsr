VERSION 5.00
Begin {AC0714F6-3D04-11D1-AE7D-00A0C90F26F4} Connect 
   ClientHeight    =   9945
   ClientLeft      =   1740
   ClientTop       =   1545
   ClientWidth     =   6585
   _ExtentX        =   11615
   _ExtentY        =   17542
   _Version        =   393216
   Description     =   "Add-In Project Template"
   DisplayName     =   "My Add-In"
   AppName         =   "Visual Basic"
   AppVer          =   "Visual Basic 98 (ver 6.0)"
   LoadName        =   "Command Line / Startup"
   LoadBehavior    =   5
   RegLocation     =   "HKEY_CURRENT_USER\Software\Microsoft\Visual Basic\6.0"
   CmdLineSupport  =   -1  'True
End
Attribute VB_Name = "Connect"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit

Public VBI As VBIDE.VBE
Public Inst As Object
Private mBtn As Office.CommandBarControl
Public WithEvents MenuHandler As CommandBarEvents
Attribute MenuHandler.VB_VarHelpID = -1
Public WithEvents PrjEv As VBIDE.VBProjectsEvents
Attribute PrjEv.VB_VarHelpID = -1
Public WithEvents CmpEv As VBIDE.VBComponentsEvents
Attribute CmpEv.VB_VarHelpID = -1
Public WithEvents RefEv As VBIDE.ReferencesEvents
Attribute RefEv.VB_VarHelpID = -1
Public WithEvents FileEv As VBIDE.FileControlEvents
Attribute FileEv.VB_VarHelpID = -1

Private Sub AddinInstance_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    On Error GoTo eh
    L "OnConnection mode=" & ConnectMode & " custom=" & CustomInfo(custom)
    L "  TypeName(Application)=" & TN(Application) & " TypeName(AddInInst)=" & TN(AddInInst)
    Set VBI = Application
    Set Inst = AddInInst
    L "  AddInInst.ProgId=" & AddInInst.ProgId & " Connect=" & B(AddInInst.Connect)
    L "  VBProjects.Count=" & VBI.VBProjects.Count
    Set mBtn = VBI.CommandBars("Add-Ins").Controls.Add(1)
    mBtn.Caption = "LbOra63A Run"
    L "  button Caption=" & mBtn.Caption & " Type=" & mBtn.Type & " TypeName=" & TN(mBtn)
    Set MenuHandler = VBI.Events.CommandBarEvents(mBtn)
    Set PrjEv = VBI.Events.VBProjectsEvents
    Set CmpEv = VBI.Events.VBComponentsEvents(Nothing)
    Set RefEv = VBI.Events.ReferencesEvents(Nothing)
    Set FileEv = VBI.Events.FileControlEvents(Nothing)
    L "  OnConnection done"
    Exit Sub
eh:
    L "  ERROR " & Err.Number & " " & Err.Description & " (OnConnection)"
End Sub

Private Sub AddinInstance_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    On Error Resume Next
    L "OnDisconnection mode=" & RemoveMode & " custom=" & CustomInfo(custom)
    mBtn.Delete
    L "  button deleted err=" & Err.Number
    Set MenuHandler = Nothing
    Set PrjEv = Nothing
    Set CmpEv = Nothing
    Set RefEv = Nothing
    Set FileEv = Nothing
End Sub

Private Sub AddinInstance_OnStartupComplete(custom() As Variant)
    L "OnStartupComplete custom=" & CustomInfo(custom)
    On Error Resume Next
    L "  VBProjects.Count=" & VBI.VBProjects.Count & " ActiveVBProject=" & VBI.ActiveVBProject.Name
End Sub

Private Sub AddinInstance_OnAddInsUpdate(custom() As Variant)
    L "OnAddInsUpdate custom=" & CustomInfo(custom)
End Sub

Private Sub AddinInstance_OnBeginShutdown(custom() As Variant)
    L "OnBeginShutdown custom=" & CustomInfo(custom)
End Sub

Private Sub MenuHandler_Click(ByVal CommandBarControl As Object, handled As Boolean, CancelDefault As Boolean)
    L "Click Caption=" & CommandBarControl.Caption & " handled=" & B(handled) & " CancelDefault=" & B(CancelDefault)
    RunTests VBI, Inst
    handled = True
End Sub

Private Sub PrjEv_ItemAdded(ByVal VBProject As VBIDE.VBProject)
    L "  [PE ItemAdded " & VBProject.Name & "]"
End Sub
Private Sub PrjEv_ItemRemoved(ByVal VBProject As VBIDE.VBProject)
    L "  [PE ItemRemoved " & VBProject.Name & "]"
End Sub
Private Sub PrjEv_ItemRenamed(ByVal VBProject As VBIDE.VBProject, ByVal OldName As String)
    L "  [PE ItemRenamed " & VBProject.Name & " from '" & OldName & "']"
End Sub
Private Sub PrjEv_ItemActivated(ByVal VBProject As VBIDE.VBProject)
    L "  [PE ItemActivated " & VBProject.Name & "]"
End Sub
Private Sub CmpEv_ItemAdded(ByVal VBComponent As VBIDE.VBComponent)
    L "  [CE ItemAdded " & VBComponent.Name & "]"
End Sub
Private Sub CmpEv_ItemRemoved(ByVal VBComponent As VBIDE.VBComponent)
    L "  [CE ItemRemoved " & VBComponent.Name & "]"
End Sub
Private Sub CmpEv_ItemRenamed(ByVal VBComponent As VBIDE.VBComponent, ByVal OldName As String)
    L "  [CE ItemRenamed " & VBComponent.Name & " from " & OldName & "]"
End Sub
Private Sub CmpEv_ItemSelected(ByVal VBComponent As VBIDE.VBComponent)
    L "  [CE ItemSelected " & VBComponent.Name & "]"
End Sub
Private Sub CmpEv_ItemActivated(ByVal VBComponent As VBIDE.VBComponent)
    L "  [CE ItemActivated " & VBComponent.Name & "]"
End Sub
Private Sub CmpEv_ItemReloaded(ByVal VBComponent As VBIDE.VBComponent)
    L "  [CE ItemReloaded " & VBComponent.Name & "]"
End Sub
Private Sub RefEv_ItemAdded(ByVal Reference As VBIDE.Reference)
    L "  [RE ItemAdded " & Reference.Name & "]"
End Sub
Private Sub RefEv_ItemRemoved(ByVal Reference As VBIDE.Reference)
    L "  [RE ItemRemoved " & Reference.Name & "]"
End Sub
Private Sub FileEv_AfterAddFile(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal FileName As String)
    L "  [FE AfterAddFile " & FileType & " " & FileOf(FileName) & "]"
End Sub
Private Sub FileEv_AfterChangeFileName(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal NewName As String, ByVal OldName As String)
    L "  [FE AfterChangeFileName " & FileType & " " & FileOf(NewName) & " " & FileOf(OldName) & "]"
End Sub
Private Sub FileEv_AfterCloseFile(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal FileName As String, ByVal WasDirty As Boolean)
    L "  [FE AfterCloseFile " & FileType & " " & FileOf(FileName) & " " & B(WasDirty) & "]"
End Sub
Private Sub FileEv_AfterWriteFile(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal FileName As String, ByVal Result As Integer)
    L "  [FE AfterWriteFile " & FileType & " " & FileOf(FileName) & " " & Result & "]"
End Sub
Private Sub FileEv_AfterRemoveFile(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal FileName As String)
    L "  [FE AfterRemoveFile " & FileType & " " & FileOf(FileName) & "]"
End Sub
Private Sub FileEv_RequestWriteFile(ByVal VBProject As VBIDE.VBProject, ByVal FileName As String, Cancel As Boolean)
    L "  [FE RequestWriteFile " & FileOf(FileName) & " " & B(Cancel) & "]"
End Sub
