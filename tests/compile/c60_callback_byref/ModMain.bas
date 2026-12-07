Attribute VB_Name = "ModMain"
Option Explicit
Private Declare Function CallWindowProc Lib "user32" Alias "CallWindowProcA" (ByVal lpPrevWndFunc As Long, ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Function FP(ByVal p As Long) As Long
    FP = p
End Function
Function CB(ByRef n As Long, ByRef v As Variant, ByVal c As Long, ByVal d As Long) As Long
    n = n + c
    v = "got " & d
    CB = 7
End Function
Sub Main()
    Dim n As Long, v As Variant, r As Long
    n = 40
    r = CallWindowProc(FP(AddressOf CB), VarPtr(n), VarPtr(v), 2, 3)
    Log r & " " & n & " " & v
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
