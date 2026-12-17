VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CThing"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' version A2 of a component the probing tests load from a folder (VB-TESTS/DEV-PROBE; tests/plugin)
Implements IGreeter
Public Function Version() As String
    Version = "A2"
End Function
Public Function Hello(ByVal s As String) As String
    Hello = "hello " & s & " from A2"
End Function
Public Function Where() As String
    Where = Mid$(App.Path, InStrRev(Replace(App.Path, "/", "\"), "\") + 1)
End Function
Private Function IGreeter_Greet(ByVal s As String) As String
    IGreeter_Greet = "greet " & s & " (A2)"
End Function
