Attribute VB_Name = "ModLog"
Option Explicit
Public Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_ucbag.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
