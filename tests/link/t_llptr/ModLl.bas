Attribute VB_Name = "ModLl"
Option Explicit
' t_llptr (issue #13, after 1.8.0): an address in a ByVal ... As LongLong of a Declare. A parameter whose name says it
' is a pointer (lp..., p + a capital, ...Ptr, ...Addr...) gets the real address of a VarPtr / StrPtr / AddressOf
' number on 64-bit (Windows and Linux), as a Long does; a LongLong of another name (Value) stays a number.
Private Declare Sub pString CDecl Lib "Text.obj" ()
Private Declare Function LlpId CDecl Lib "llp.obj" Alias "llp_id" (ByVal Value As LongLong) As LongLong
Private Declare Function LlpCopy CDecl Lib "llp.obj" Alias "llp_copy" (ByVal pDst As LongLong, _
    ByVal pSrc As LongLong, ByVal cb As Long) As Long
Private Declare Function LlpSum CDecl Lib "llp.obj" Alias "llp_sum" (ByVal pData As LongLong, ByVal n As Long) As Long
Private f As Integer

Private Sub W(ByVal s As String)
    Print #f, s
End Sub

Private Function Addr(ByVal a As Long) As Long
    Addr = a
End Function

Private Function Text(b() As Byte, ByVal n As Long) As String
    Dim i As Long
    For i = 0 To n - 1
        If b(i) = 0 Then Exit For
        Text = Text & Chr$(b(i))
    Next
End Function

Sub Main()
    Dim x As Long, v As LongLong, p As LongLong, a() As Byte, b(63) As Byte, s As String
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    v = VarPtr(x)
    W "number " & (LlpId(v) = v)
    W "number2 " & LlpId(1048576)
    a = StrConv("Hello", vbFromUnicode)
    W "copy " & LlpCopy(VarPtr(b(0)), VarPtr(a(0)), 5) & " [" & Text(b, 64) & "]"
    p = Addr(AddressOf pString)
    Erase b
    LlpCopy VarPtr(b(0)), p, 16
    W "extern [" & Text(b, 64) & "]"
    Erase b
    LlpCopy VarPtr(b(0)), p + 5, 11
    W "offset [" & Text(b, 64) & "]"
    s = "AB"
    W "strptr " & LlpSum(StrPtr(s), 4)
    x = &H1020304
    W "varptr " & LlpSum(VarPtr(x), 4)
    Close #f
End Sub
