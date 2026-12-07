Attribute VB_Name = "ModMain"
Option Explicit
Public Enum ErrorCode
    NoError = 0
    Argument = 5
    IndexOutOfRange = 9
End Enum
Sub Main()
    Dim c As New C1
    Log c.Codes
    On Error Resume Next
    c.Argument "x"
    Log Err.Number & " " & Err.Description
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
