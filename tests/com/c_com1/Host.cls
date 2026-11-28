VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Host"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Name As String
Public Function Hello(ByVal s As String, ByVal n As Long) As String
    Hello = "hello " & s & n & " " & Name
End Function
Public Sub Bump(v As Variant)
    v = v * 10 + 1
End Sub
Public Sub Fail(ByVal n As Long)
    Err.Raise 1000 + n, "Host", "failed " & n
End Sub
