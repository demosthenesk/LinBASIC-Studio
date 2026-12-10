Attribute VB_Name = "ModLog"
Option Explicit
Private gF As Integer

Public Sub L(ByVal s As String)
    If gF = 0 Then gF = FreeFile: Open App.Path & "\expected\f_graph30.txt" For Output As #gF
    Print #gF, s
End Sub

Public Sub LogClose()
    If gF Then Close #gF: gF = 0
End Sub
