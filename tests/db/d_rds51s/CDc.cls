VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CDc"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
' the events of an RDS.DataControl, as a trace: rsN (onreadystatechange, ReadyState N; + when Recordset gives a
' recordset then, - when not), err(...) (onerror)

Public WithEvents dc As RDS.DataControl
Attribute dc.VB_VarHelpID = -1
Public Trace As String
Public NErr As Long
Public NState As Long
Public Peek As Boolean

Private Sub dc_onerror(ByVal SCode As Integer, ByVal Description As String, ByVal Source As String, CancelDisplay As Boolean)
    NErr = NErr + 1
    Trace = Trace & " err(" & SCode & " [" & Description & "] [" & Source & "] " & CancelDisplay & ")"
    CancelDisplay = True
End Sub

Private Sub dc_onreadystatechange()
    Dim x As Object
    NState = NState + 1
    Trace = Trace & " rs" & dc.ReadyState
    If Peek Then
        On Error Resume Next
        Set x = dc.Recordset
        If Err.Number <> 0 Then
            Trace = Trace & "!" & Err.Number
        ElseIf x Is Nothing Then
            Trace = Trace & "-"
        Else
            Trace = Trace & "+" & x.State
        End If
        Err.Clear
    End If
End Sub

Public Function Take() As String
    Take = Trace
    Trace = ""
End Function
