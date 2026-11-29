Attribute VB_Name = "M"
Option Explicit
' c36_redim_result (wqweto, Discord 29/11/2026): ReDim / ReDim Preserve / Get / Erase / UBound and the bare name of
' a Function returning an array, inside it: its result (VB6 oracle DEV-15/redimf)

Function LoadIcoFile(ByVal s As String) As Byte()
    Dim f As Integer
    f = FreeFile
    Open s For Binary Access Read As #f
    ReDim LoadIcoFile(LOF(f) - 1)
    Get #f, , LoadIcoFile
    Close #f
End Function

Function Squares(ByVal n As Long) As Long()
    Dim i As Long, a() As Long
    ReDim Squares(n)
    ReDim Preserve Squares(n + 1)
    a = Squares
    For i = 0 To n + 1
        a(i) = i * i
    Next
    Squares = a
End Function

Function G() As String()
    G = Split("a b c")
    ReDim Preserve G(UBound(G) + 1)
End Function

Function H() As Integer()
    ReDim H(5)
    Erase H
End Function

Sub Main()
    Dim b() As Byte, q() As Long, f As Integer
    b = LoadIcoFile(App.Path & "\data.bin")
    q = Squares(3)
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Print #f, UBound(b), StrConv(b, vbUnicode), UBound(q), q(4)
    Dim s() As String, h() As Integer, n As Long
    s = G()
    Print #f, UBound(s), s(1), "[" & s(3) & "]"
    h = H()
    On Error Resume Next
    n = UBound(h)
    Print #f, "erase", Err.Number
    Close #f
End Sub
