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

Private Sub IDTExtensibility2_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    On Error Resume Next
    L "B OnConnection mode=" & ConnectMode & " custom=" & CustomInfo(custom) & " TypeName(AddInInst)=" & TN(AddInInst)
    Set VBI = Application
    L "B   ProgId=" & AddInInst.ProgId & " Projects=" & VBI.VBProjects.Count & " err=" & Err.Number
End Sub

Private Sub IDTExtensibility2_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    L "B OnDisconnection mode=" & RemoveMode & " custom=" & CustomInfo(custom)
    Set VBI = Nothing
End Sub

Private Sub IDTExtensibility2_OnStartupComplete(custom() As Variant)
    On Error Resume Next
    L "B OnStartupComplete custom=" & CustomInfo(custom) & " Active=" & VBI.ActiveVBProject.Name
End Sub

Private Sub IDTExtensibility2_OnAddInsUpdate(custom() As Variant)
    L "B OnAddInsUpdate custom=" & CustomInfo(custom)
End Sub

Private Sub IDTExtensibility2_OnBeginShutdown(custom() As Variant)
    L "B OnBeginShutdown custom=" & CustomInfo(custom)
End Sub
