VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Watch"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private WithEvents sc As MSScriptControl.ScriptControl
Attribute sc.VB_VarHelpID = -1
Private WithEvents x As MSXML2.DOMDocument
Attribute x.VB_VarHelpID = -1
Public Log As String
Public Sub Go()
    Set sc = CreateObject("MSScriptControl.ScriptControl")
    sc.Language = "VBScript"
    sc.AllowUI = False
    On Error Resume Next
    sc.ExecuteStatement "y = 1 +"
    Log = Log & "e" & Err.Number & ";"
    Err.Clear
    On Error GoTo 0
    Set x = CreateObject("MSXML2.DOMDocument")
    x.async = False
    x.loadXML "<a/>"
    Set x = Nothing
    x_more
End Sub
Private Sub x_more()
    Log = Log & "end"
End Sub
Private Sub sc_Error()
    Log = Log & "scerr:" & sc.Error.Number & ";"
End Sub
Private Sub x_onreadystatechange()
    Log = Log & "rs;"
End Sub
