Attribute VB_Name = "M"
' Phase 20.6 c40 (rd50): a Declare and a Const after a procedure
Function F() As Long
    F = 1
End Function
' a comment after it
Private Declare Function GetTickCount Lib "kernel32" () As Long
Const K = 2
Sub Main()
End Sub
