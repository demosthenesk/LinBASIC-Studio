Attribute VB_Name = "Module1"
Option Explicit
Public Counter As Long

Public Sub Foo()
    Counter = Counter + 1
End Sub

Public Function Bar(ByVal x As Long) As Long
    Bar = x * 2
End Function
