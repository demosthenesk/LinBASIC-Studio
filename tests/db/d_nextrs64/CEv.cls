VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CEv"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

' the InfoMessage events of the connection (d_nextrs64)
Public WithEvents cn As ADODB.Connection
Attribute cn.VB_VarHelpID = -1

Private Sub cn_InfoMessage(ByVal pError As ADODB.Error, adStatus As ADODB.EventStatusEnum, ByVal pConnection As ADODB.Connection)
    On Error Resume Next
    Out "    ev InfoMessage " & pError.Number & " native " & pError.NativeError & " state " & pError.SQLState & " " & Strip(pError.Description) & " [" & pError.Source & "] (errors " & pConnection.Errors.Count & ")"
End Sub
