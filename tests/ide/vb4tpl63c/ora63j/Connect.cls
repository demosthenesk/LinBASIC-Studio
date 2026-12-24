VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Connect"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements IDTExtensibility2
Private VBI As VBIDE.VBE
Private WithEvents FileEv As VBIDE.FileControlEvents
Attribute FileEv.VB_VarHelpID = -1

Private Sub IDTExtensibility2_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    Set VBI = Application
    Set FileEv = VBI.Events.FileControlEvents(Nothing)
    L "K OnConnection"
End Sub

Private Sub IDTExtensibility2_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    L "K OnDisconnection"
End Sub

Private Sub IDTExtensibility2_OnAddInsUpdate(custom() As Variant)
End Sub

Private Sub IDTExtensibility2_OnStartupComplete(custom() As Variant)
    L "K OnStartupComplete"
End Sub

Private Sub IDTExtensibility2_OnBeginShutdown(custom() As Variant)
    L "K OnBeginShutdown"
End Sub

Private Function PN(p As VBIDE.VBProject) As String
    On Error Resume Next
    PN = "?"
    PN = p.Name
End Function

Private Sub FileEv_AfterAddFile(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal FileName As String)
    L "K AfterAddFile " & PN(VBProject) & " " & FileType & " " & FileOf(FileName)
End Sub

Private Sub FileEv_AfterChangeFileName(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal NewName As String, ByVal OldName As String)
    L "K AfterChangeFileName " & PN(VBProject) & " " & FileType & " " & FileOf(NewName) & " " & FileOf(OldName)
End Sub

Private Sub FileEv_AfterCloseFile(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal FileName As String, ByVal WasDirty As Boolean)
    L "K AfterCloseFile " & PN(VBProject) & " " & FileType & " " & FileOf(FileName) & " " & WasDirty
End Sub

Private Sub FileEv_AfterRemoveFile(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal FileName As String)
    L "K AfterRemoveFile " & PN(VBProject) & " " & FileType & " " & FileOf(FileName)
End Sub

Private Sub FileEv_AfterWriteFile(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal FileName As String, ByVal Result As Integer)
    L "K AfterWriteFile " & PN(VBProject) & " " & FileType & " " & FileOf(FileName) & " " & Result
End Sub

Private Sub FileEv_DoGetNewFileName(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, NewName As String, ByVal OldName As String, CancelDefault As Boolean)
    L "K DoGetNewFileName " & PN(VBProject) & " " & FileType & " " & FileOf(NewName) & " " & FileOf(OldName) & " " & CancelDefault
End Sub

Private Sub FileEv_RequestChangeFileName(ByVal VBProject As VBIDE.VBProject, ByVal FileType As VBIDE.vbext_FileType, ByVal NewName As String, ByVal OldName As String, Cancel As Boolean)
    L "K RequestChangeFileName " & PN(VBProject) & " " & FileType & " " & FileOf(NewName) & " " & FileOf(OldName) & " " & Cancel
End Sub

Private Sub FileEv_RequestWriteFile(ByVal VBProject As VBIDE.VBProject, ByVal FileName As String, Cancel As Boolean)
    L "K RequestWriteFile " & PN(VBProject) & " " & FileOf(FileName) & " " & Cancel
End Sub
