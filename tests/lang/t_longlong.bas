Attribute VB_Name = "ModLongLong"
Option Explicit
' Phase 20.14 (GitHub issue #9): LongLong of VBA 7 - VB6 has none, so expected/ is not VB6's output but what VBA 7
' (64-bit Office) gives: As LongLong, the suffix ^, CLngLng, VarType 20, TypeName, exact arithmetic with error 6,
' \ and Mod on 64 bits, a Single or a Double with it a Double, a Currency a Currency, And/Or/Not on 64 bits,
' Hex$/Oct$, Str/CStr/Format, Variants, arrays, a Type, Put/Get, For, LongPtr (a Long here), Declare PtrSafe.

Private Type TRec
    a As Integer
    b As LongLong
    c As Long
End Type

Private Declare PtrSafe Function GetTickCount Lib "kernel32" () As Long

Private f As Integer

Private Sub P(ByVal s As String)
    Print #f, s
End Sub

Private Function Twice(ByVal x As LongLong) As LongLong
    Twice = x * 2
End Function

Private Sub Bump(x As LongLong)
    x = x + 1
End Sub

Public Sub T_LongLong(ff As Integer)
    Dim a As LongLong, b As LongLong, c^, l As Long, i As Integer, s As Single, d As Double, cy As Currency
    Dim v As Variant, w As Variant, lp As LongPtr, arr(1 To 3) As LongLong, r As TRec, r2 As TRec, k As LongLong
    f = ff
    a = 9223372036854775807^
    b = -9223372036854775807^ - 1
    P "max " & a & " min " & b
    P "types " & TypeName(a) & " " & VarType(a) & " " & vbLongLong & " " & TypeName(c) & " " & TypeName(5^)
    c = 3000000000^ * 3
    P "mul " & c & " " & TypeName(c)
    l = 7
    P "with Long " & TypeName(a - l) & " " & (a - l)
    i = 3
    P "with Integer " & TypeName(c + i) & " " & (c + i)
    s = 1.5
    P "with Single " & TypeName(c * s) & " " & (c * s)
    d = 0.5
    P "with Double " & TypeName(c + d)
    cy = 2.5
    P "with Currency " & TypeName(c + cy) & " " & (c + cy)
    P "divide " & TypeName(c / 2) & " " & (c / 2)
    P "idiv " & (a \ 1000000000) & " mod " & (a Mod 1000000000) & " " & TypeName(a \ l) & " neg " & (-a \ 7) & " " & (-a Mod 7)
    P "exact " & (9007199254740993^ = 9007199254740992^) & " " & (9007199254740993^ > 9007199254740992^)
    P "and " & (a And &HFFFF0000FFFF^) & " or " & (&H100000000^ Or 1) & " not " & (Not 0^) & " xor " & (&HF0F0F0F0F0^ Xor &HFFFFFFFFFF^)
    P "hex " & Hex$(a) & " " & Hex$(b) & " " & Hex$(-1^) & " " & Hex(&H123456789ABC^) & " oct " & Oct$(-1^)
    P "str [" & Str$(c) & "] [" & Str$(-c) & "] [" & CStr(b) & "]"
    P "format " & Format$(a, "#,##0") & " " & Format$(c, "0.00") & " " & Format$(-12345678901^, "#,##0;(#,##0)")
    P "clnglng " & CLngLng("-9223372036854775808") & " " & CLngLng(2.5) & " " & CLngLng(3.5) & " " & CLngLng("&HFFFFFFFFFFFFFFFF") & " " & CLngLng(1234.5678@)
    v = CLngLng("123456789012345678")
    P "variant " & TypeName(v) & " " & VarType(v) & " " & v & " " & TypeName(v + 1) & " " & (v + 1) & " " & TypeName(v * 1.5)
    w = 5
    P "variant mix " & TypeName(v + w) & " " & TypeName(v / w) & " " & (v \ w) & " " & TypeName(v \ w) & " " & (v Mod w)
    P "variant cmp " & (CVar(9007199254740993^) = CVar(9007199254740992^)) & " " & (v > w)
    P "twice " & Twice(4611686018427387903^)
    k = 41
    Bump k
    P "byref " & k
    arr(1) = a: arr(2) = b: arr(3) = arr(1) \ 2
    P "array " & arr(3) & " " & LBound(arr) & " " & UBound(arr) & " " & TypeName(arr) & " " & Len(k)
    r.a = 1: r.b = c: r.c = 3
    P "type " & r.b & " " & Len(r)
    Open App.Path & "\ll.bin" For Binary As #9
    Put #9, , a
    Put #9, , r
    v = b
    Put #9, , v
    Get #9, 1, k
    Get #9, , r2
    Get #9, , w
    Close #9
    Kill App.Path & "\ll.bin"
    P "files " & k & " " & r2.b & " " & r2.c & " " & w & " " & VarType(w)
    Print #f, "print"; a; b; 1^
    k = 0
    For c = 9223372036854775805^ To 9223372036854775806^
        k = k + 1
    Next
    P "for " & k & " " & c
    lp = 12
    P "longptr " & TypeName(lp) & " " & TypeName(CLngPtr(3.7)) & " " & CLngPtr(3.7) & " " & (GetTickCount() <> 0 Or True)
    P "abs " & Abs(b + 1) & " " & Sgn(b) & " " & Int(a) & " " & Fix(b)
    On Error Resume Next
    c = a + 1
    P "overflow add " & Err.Number: Err.Clear
    c = b - 1
    P "overflow sub " & Err.Number: Err.Clear
    c = a * 2
    P "overflow mul " & Err.Number: Err.Clear
    c = Abs(b)
    P "overflow abs " & Err.Number: Err.Clear
    c = -b
    P "overflow neg " & Err.Number: Err.Clear
    c = b \ -1
    P "overflow idiv " & Err.Number: Err.Clear
    c = a \ 0
    P "div0 " & Err.Number: Err.Clear
    l = a
    P "to Long " & Err.Number: Err.Clear
    c = CLngLng("9223372036854775808")
    P "clnglng big " & Err.Number: Err.Clear
    c = CLngLng(1E+19)
    P "clnglng double " & Err.Number: Err.Clear
    v = CVar(a) + 1
    P "variant overflow " & Err.Number: Err.Clear
    c = CLngLng("abc")
    P "mismatch " & Err.Number: Err.Clear
    On Error GoTo 0
End Sub
