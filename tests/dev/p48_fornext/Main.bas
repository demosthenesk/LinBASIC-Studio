Attribute VB_Name = "ModFor"
Option Explicit
' Phase 48 oracle: a For whose bound fails under On Error Resume Next (PSC Kruskal: For a = 1 To UBound(m) of an
' array never dimensioned)
Dim F As Integer

Sub Out(ByVal s As String)
    Print #F, s
End Sub

Function Bad() As Long
    Err.Raise 5
End Function

Sub T1()
    Dim m() As Long, a As Integer, n As Integer
    On Error Resume Next
    n = 0
    For a = 1 To UBound(m)
        n = n + 1
        If n > 5 Then Exit For
    Next
    Out "t1 to-fails: n=" & n & " a=" & a & " err=" & Err.Number
End Sub

Sub T2()
    Dim m() As Long, a As Integer, b As Integer, n As Integer, s As String
    On Error Resume Next
    n = 0
    For a = 1 To UBound(m)
        For b = 1 To UBound(m)
            s = s & "x"
            n = n + 1
            If n > 8 Then Exit For
        Next
        s = s & "|"
        If n > 8 Then Exit For
    Next
    Out "t2 nested: n=" & n & " a=" & a & " b=" & b & " s=" & s
End Sub

Sub T3()
    Dim a As Integer, n As Integer
    On Error Resume Next
    n = 0
    For a = Bad() To 3
        n = n + 1
        If n > 5 Then Exit For
    Next
    Out "t3 from-fails: n=" & n & " a=" & a
End Sub

Sub T4()
    Dim a As Integer, n As Integer
    On Error Resume Next
    n = 0
    For a = 1 To 3 Step Bad()
        n = n + 1
        If n > 5 Then Exit For
    Next
    Out "t4 step-fails: n=" & n & " a=" & a
End Sub

Sub T5()
    Dim m() As Long, a As Long, n As Integer
    On Error Resume Next
    n = 0
    For a = 0 To UBound(m) - 1
        n = n + 1
        If n > 5 Then Exit For
    Next
    Out "t5 long to-fails expr: n=" & n & " a=" & a
End Sub

Sub T6()
    Dim v As Variant, a As Variant, n As Integer
    On Error Resume Next
    n = 0
    For a = 1 To v(3)
        n = n + 1
        If n > 5 Then Exit For
    Next
    Out "t6 variant to-fails: n=" & n & " a=" & a
End Sub

Sub Main()
    F = FreeFile
    Open App.Path & "\expected\p48_fornext.txt" For Output As #F
    T1
    T2
    T3
    T4
    T5
    T6
    Out "end"
    Close #F
End Sub
