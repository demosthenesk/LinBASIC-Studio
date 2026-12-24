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
Private mCol As Collection

Private Sub IDTExtensibility2_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    On Error Resume Next
    Set VBI = Application
    L "F OnConnection " & ConnectMode
    Set mCol = New Collection
    mCol.Add "fromF"
    AddInInst.Object = mCol
    L "F Object set err=" & Err.Number & " " & Err.Description
    L "F sees E's Object in OnConnection: " & TN(VBI.Addins("LbOra63E.Connect").Object) & " err=" & Err.Number
End Sub

Private Sub IDTExtensibility2_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    L "F OnDisconnection " & RemoveMode
    Set VBI = Nothing
End Sub

Private Sub IDTExtensibility2_OnStartupComplete(custom() As Variant)
    Dim o As Object
    On Error Resume Next
    L "F OnStartupComplete"
    Set o = VBI.Addins("LbOra63E.Connect").Object
    L "F sees E's Object err=" & Err.Number & " TypeName=" & TN(o)
    Err.Clear
    L "F o.Hello=" & o.Hello("F") & " err=" & Err.Number
    Err.Clear
    o.Value = 42
    L "F o.Value=" & o.Value & " err=" & Err.Number
    Err.Clear
    L "F E's Object Is E's Object=" & (o Is VBI.Addins("LbOra63E.Connect").Object)
    L "F own Object(1)=" & VBI.Addins("LbOra63F.Connect").Object(1) & " err=" & Err.Number
End Sub

Private Sub IDTExtensibility2_OnAddInsUpdate(custom() As Variant)
    L "F OnAddInsUpdate"
End Sub

Private Sub IDTExtensibility2_OnBeginShutdown(custom() As Variant)
    L "F OnBeginShutdown"
End Sub
