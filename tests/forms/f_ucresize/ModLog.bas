Attribute VB_Name = "ModLog"
Option Explicit
Public Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_ucresize.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
