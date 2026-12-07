Attribute VB_Name = "ModMain"
Option Explicit
Public G As New C1
Public N1 As Long, N2 As Long
Sub Main()
    On Error Resume Next
    G.Hello "Main"
    Log "err " & Err.Number & " N1=" & N1 & " N2=" & N2 & " G.Id=" & G.Id
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
