Attribute VB_Name = "M"
' Phase 58: a fixed array of two dimensions in a Type of a type library (C's FLOAT m[3][4] of VBD3D11's XMFLOAT3X3):
' VB6 sees it as m(0 To 3, 0 To 2) - the bounds as a SAFEARRAY has them, the last dimension first - in the memory C
' has it in (the constant buffers of tutorial 10: its normal matrix). VB6 oracle: VB-TESTS/DEV-58/ubnd (Windows 7)
Option Explicit
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Sub Main()
    Dim x As XMFLOAT3X3, y As XMMATRIX, f(0 To 15) As Single, i As Long, j As Long, s As String
    Open App.Path & "\out.txt" For Output As #1
    Print #1, "f3x3 " & LBound(x.m, 1) & " " & UBound(x.m, 1) & " " & LBound(x.m, 2) & " " & UBound(x.m, 2) & " len " & Len(x) & " " & LenB(x)
    Print #1, "matrix " & LBound(y.m, 1) & " " & UBound(y.m, 1) & " " & LBound(y.m, 2) & " " & UBound(y.m, 2) & " len " & Len(y)
    For i = 0 To 3
        For j = 0 To 2
            x.m(i, j) = i * 10 + j
        Next
    Next
    CopyMemory f(0), x, Len(x)
    For i = 0 To 11: s = s & " " & f(i): Next
    Print #1, "memory" & s
    For i = 0 To 15: f(i) = i: Next
    CopyMemory y, f(0), Len(y)
    Print #1, "y.m(1, 2) " & y.m(1, 2) & " y.m(3, 0) " & y.m(3, 0)
    Close #1
End Sub
