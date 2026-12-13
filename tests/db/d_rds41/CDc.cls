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
' the events of an RDS.DataControl: onreadystatechange and onerror (logged, or only counted)

Public WithEvents dc As RDS.DataControl
Attribute dc.VB_VarHelpID = -1
Public Quiet As Boolean
Public NState As Long
Public NErr As Long

Private Sub dc_onerror(ByVal SCode As Integer, ByVal Description As String, ByVal Source As String, CancelDisplay As Boolean)
    NErr = NErr + 1
    If Not Quiet Then Out "  ev onerror " & SCode & " [" & Description & "] [" & Source & "] cancel=" & CancelDisplay
    CancelDisplay = True
End Sub

Private Sub dc_onreadystatechange()
    NState = NState + 1
    If Not Quiet Then Out "  ev readystate " & dc.ReadyState
End Sub
