Attribute VB_Name = "ModMain"
Option Explicit
#Const DIVISOR = 0
Sub Main()
#If DIVISOR <> 0 Then
    Log "never"
#ElseIf 100 / DIVISOR > 1 Then
    Log "never"
#End If
    Log "ran"
End Sub
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
