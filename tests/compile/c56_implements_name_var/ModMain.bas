Attribute VB_Name = "ModMain"
Option Explicit
Sub Main()
    Dim c As New C1, d As New C1, e As New C3
    Log c.T
    Log c.U & " " & d.U
    Log e.R
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
