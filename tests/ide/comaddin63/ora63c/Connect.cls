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

Private Sub Dump(ByVal title As String)
    Dim cb As Object, c As Object, i As Long
    On Error Resume Next
    L "== " & title
    L "CommandBars.Count=" & VBI.CommandBars.Count
    For Each cb In VBI.CommandBars
        If cb.Visible Or cb.Name = "Add-Ins" Or cb.Name = "Tools" Or cb.Name = "View" Then
            L "bar " & cb.Name & " Visible=" & B(cb.Visible) & " Controls=" & cb.Controls.Count
        End If
    Next
    For Each c In VBI.CommandBars("Menu Bar").Controls
        L "menu " & c.Caption
        If c.Type = 10 Then
            For i = 1 To c.Controls.Count
                L "  " & c.Controls(i).Caption & " | Type=" & c.Controls(i).Type & " Visible=" & B(c.Controls(i).Visible) & " Enabled=" & B(c.Controls(i).Enabled)
            Next
        End If
    Next
    For Each c In VBI.CommandBars("Standard").Controls
        L "std " & c.Caption & " | Visible=" & B(c.Visible)
    Next
    Dim a As Object
    For Each a In VBI.Addins
        L "addin " & a.ProgId & " Connect=" & B(a.Connect)
    Next
    L "err=" & Err.Number
End Sub

Private Sub IDTExtensibility2_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    Set VBI = Application
End Sub

Private Sub IDTExtensibility2_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    Set VBI = Nothing
End Sub

Private Sub IDTExtensibility2_OnStartupComplete(custom() As Variant)
    Dump "OnStartupComplete"
End Sub

Private Sub IDTExtensibility2_OnAddInsUpdate(custom() As Variant)
End Sub

Private Sub IDTExtensibility2_OnBeginShutdown(custom() As Variant)
End Sub
