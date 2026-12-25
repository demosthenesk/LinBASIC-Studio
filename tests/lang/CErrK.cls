VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CErrK"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Public Function Fail(ByVal n As Long) As Long
    Dim o As Object
    Select Case n
    Case 1: Err.Raise vbObjectError + 1000, "CErrK.Fail", "custom failure", "calc.hlp", 1234
    Case 2: Fail = 1 \ (n - 2)
    Case 3: Err.Raise 5
    Case 4: o.Foo
    Case 5: Err.Raise 1001, , "plain number"
    Case 6: Err.Raise 1002
    End Select
End Function

Public Function KeepFail() As Long
    Dim x As Integer
    On Error Resume Next
    x = 1 / 0
    On Error GoTo 0
    Err.Raise 5
End Function

Public Function HandlerFail() As Long
    Dim x As Integer
    On Error GoTo h
    x = 1 / 0
    Exit Function
h:
    Err.Raise 1003
End Function
