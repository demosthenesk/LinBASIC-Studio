Attribute VB_Name = "ModLateRef"
Option Explicit
' When VB6 gives the value of a ByRef argument of a late-bound call back to the variable
Private Type TRef
    n As Integer
    v As Variant
End Type
Public gRef As Integer
Private ff As Integer

Private Sub W(ByVal s As String)
    Print #ff, s
End Sub

Private Sub P2(ByVal a As Long, ByVal b As Integer)
    W "  P2 " & a & " " & b & " g=" & gRef
End Sub

Private Sub P2R(a As Long, b As Integer)
    W "  P2R " & a & " " & b & " g=" & gRef
    b = b + 100
End Sub

Private Function F2(ByVal a As Long, ByVal b As Integer) As Long
    F2 = a * 10 + b
End Function

Private Function Fn1(o As Object) As Long
    gRef = 3
    Fn1 = o.RefT(gRef) + gRef
End Function

Private Sub Q(k As Integer, o As Object)
    W "q " & o.RefT(k) & " " & k
End Sub

Public Sub T_LateRef(f As Integer)
    Dim o As Object, c As CRefT, r As Object, vo As Variant
    Dim i As Integer, j As Integer, k As Integer, x As Long, l As Long, v As Variant, s As String
    Dim a(3) As Integer, a2(3) As Long, t As TRef
    ff = f
    Set o = New CRefT
    Set c = New CRefT
    i = 3: W "e1 " & o.RefT(i) & " " & i
    i = 3: W "e2 " & i & " " & o.RefT(i) & " " & i
    i = 3: x = o.RefT(i) + i: W "e3 " & x & " " & i
    i = 3: x = o.RefT(i) + o.RefT(i): W "e4 " & x & " " & i
    i = 3: x = o.RefT(i) * 10 + o.Echo(i): W "e5 " & x & " " & i
    i = 3: x = o.Two(o.RefT(i), i): W "nest " & x & " " & i
    i = 3: x = o.Two(i, o.RefT(i)): W "nest2 " & x & " " & i
    i = 3: P2 o.RefT(i), i: W "p2 " & i
    gRef = 3: P2 o.RefT(gRef), 0: W "p2g " & gRef
    i = 3: P2R o.RefT(i), i: W "p2r " & i
    i = 3: x = F2(o.RefT(i), i): W "f2 " & x & " " & i
    i = 3: i = o.RefT(i) + i: W "selfexpr " & i
    i = 3: i = o.RefT(i): W "self " & i
    i = 3: x = o.RefT(i): W "assign " & i
    i = 3: o.RefT i: W "stmt " & i
    i = 3: Call o.RefT(i): W "call " & i
    i = 3: o.RefSub i: W "sub " & i
    i = 3
    If o.RefT(i) = 6 And i = 3 Then W "if old " & i Else W "if new " & i
    i = 3
    Select Case o.RefT(i) + i
    Case 9: W "select old " & i
    Case 10: W "select new " & i
    End Select
    i = 3
    Do While o.RefT(i) = 6 And i < 5
        W "do " & i
    Loop
    W "do end " & i
    i = 3
    For k = i To o.RefT(i) + i
    Next
    W "for " & k & " " & i
    i = 3: Print #ff, "print"; o.RefT(i); i
    i = 3: Print #ff, "print2"; i; o.RefT(i); i
    i = 3: W "chain " & o.RefObj(i).RefT(i) & " " & i
    i = 3: Set r = o.RefObj(i): W "set " & i
    i = 3: W "propget " & o.P(i) & " " & i
    i = 3: o.P(i) = 5: W "proplet " & i
    i = 3
    With o
        W "with " & .RefT(i) & " " & i
    End With
    a(1) = 3: W "arr " & o.RefT(a(1)) & " " & a(1)
    a(1) = 3: o.RefSub a(1): W "arrsub " & a(1)
    t.n = 3: W "udt " & o.RefT(t.n) & " " & t.n
    t.n = 3: o.RefSub t.n: W "udtsub " & t.n
    o.Num = 3: o.RefSub o.Num: W "propsub " & o.Num
    v = 3: W "var " & o.RefV(v) & " " & v
    v = 3: o.RefV v: W "varsub " & v
    t.v = 3: o.RefV t.v: W "udtvar " & t.v
    i = 3: W "both " & o.Both(i, i) & " " & i
    i = 3: j = 3: W "two " & o.RefT(i) & " " & o.RefT(j) & " " & i & " " & j
    gRef = 3: W "readg " & o.RefT(gRef) & " " & o.ReadG() & " " & gRef
    gRef = 3: x = o.RefT(gRef): W "readg2 " & o.ReadG()
    W "fn " & Fn1(o) & " " & gRef
    i = 3: Q i, o: W "q " & i
    i = 3: W "iif " & IIf(o.RefT(i) = 6, i, -1) & " " & i
    i = 1: a2(1) = 0: a2(2) = 0: a2(i) = o.RefT(i): W "lhs " & a2(1) & " " & a2(2) & " " & i
    l = 3: W "long " & o.RefL(l) & " " & l
    i = 3: W "cstr " & CStr(o.RefT(i)) & CStr(i)
    i = 3: W "len " & Len(CStr(o.RefT(i))) + i
    On Error Resume Next
    i = 3: x = 0: x = o.RefErr(i): W "err " & Err.Number & " " & x & " " & i
    Err.Clear
    i = 3: W "err2 " & o.RefErr(i) & " " & i & " " & Err.Number
    Err.Clear
    On Error GoTo 0
    Set vo = o: i = 3: W "variant obj " & vo.RefT(i) & " " & i
    i = 3: W "early " & c.RefT(i) & " " & i
    i = 3: i = c.RefT(i): W "early self " & i
    i = 3: W "early nest " & c.Two(c.RefT(i), i) & " " & i
    i = 3: W "early late " & c.Two(o.RefT(i), i) & " " & i
    i = 3: W "late early " & o.Two(c.RefT(i), i) & " " & i
    Set o = Nothing
End Sub
