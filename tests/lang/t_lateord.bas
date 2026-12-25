Attribute VB_Name = "ModLateOrd"
Option Explicit
Private Type TLateOrd
    n As Integer
End Type
Public g As Integer, gv As Variant, gs As String, ga(5) As Integer, gd As Double
Private ff As Integer

Private Sub W(ByVal s As String)
    Print #ff, s
End Sub

Private Function ES() As String
    Dim s As String
    s = Err.Source
    If s = App.Title Then s = "<app>"
    ES = Err.Number & "|" & s & "|" & Err.Description & "|" & Err.HelpFile & "|" & Err.HelpContext
End Function

Private Sub SetFull()
    On Error Resume Next
    Err.Raise 1234, "MySrc", "MyDesc", "my.hlp", 77
End Sub

Public Sub LoBump0()
    g = g + 1: gv = gv + 1: gs = gs & "!": ga(1) = ga(1) + 1
End Sub

Public Function FG() As Integer
    FG = g
End Function

Public Function FL2(ByVal a As Long) As Long
    FL2 = a
End Function

Public Function FV3(ByVal a As Long) As Variant
    FV3 = a
End Function

Private Function F2(ByVal a As Long, ByVal b As Integer) As Long
    F2 = a * 10 + b
End Function

Public Sub T_LateOrd(f As Integer)
    Dim o As Object, vo As Variant, x As Long, v As Variant, i As Integer, l As Long, bo As Boolean, v2 As Variant, t As TLateOrd
    ff = f
    Set o = New CLateOrd: Set vo = o
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b1 " & gv & " " & o.Bump()
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b2 " & (gv + 0) & " " & o.Bump()
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = CLng(o.Bump()) + FG(): W "b3 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = o.Bump() + FG(): W "b4 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b5 " & o.Bump() & CStr(gv)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b6 " & (o.Bump() + 1) & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b7 " & FL2(o.Bump()) & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b8 " & FV3(o.Bump()) & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = CLng(o.Bump()) + g: W "b9 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b10 " & o.Bump() & " " & gv & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b11 " & CStr(o.Bump()) & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b12 " & o.Bump() & " " & ga(g)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    v = o.Bump() & g: W "b13 " & v
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b14 " & o.Bump & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b15 " & o.Num & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b16 " & vo.Bump() & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b17 " & o.Self.Bump() & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    bo = (o.Bump() - 3 = g): W "b18 " & bo
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b21 " & o.Bump() & " " & g & " " & o.Bump() & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b21v " & o.Bump() & " " & gv & " " & o.Bump() & " " & gv
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = gv + o.Bump(): W "b23 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = gv * 1 + o.Bump(): W "b24 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b25 " & o.Two(o.Bump(), g)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b25p " & o.Two(o.Bump(), (g))
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b25e " & o.Two(o.Bump(), g + 0)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b26 " & F2(o.Bump(), g)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = o.Bump() + g + o.Bump() + g: W "b27 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b30 " & o.RefT(i) & " " & F2(i, 0)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b31 " & o.RefT(i) & " " & (i + 0)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b32 " & o.RefT(i) & " " & -i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b33 " & o.RefT(i) & " " & CStr(i)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b34 " & o.RefT(i) & " " & ga(i)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b35 " & o.RefV(v2) & " " & (v2 + 0)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b36 " & o.RefV(v2) & " " & CStr(v2)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b37 " & v2 & " " & o.RefV(v2)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b38 " & o.RefL(l) & " " & l & " " & o.RefL(l) & " " & l
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b39 " & o.RefT(i) & " " & o.RefT(i) & " " & i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = o.RefT(i) + i * 2: W "b40 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = (o.RefT(i) + 0) * i: W "b41 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b42 " & (o.RefT(i) = 6) & " " & (i = 3)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b43 " & IIf(i = 3, "old", "new") & " " & o.RefT(i) & " " & IIf(i = 3, "old", "new")
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    If o.RefT(i) = 6 Then W "b44 " & i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b45 " & o.RefT(i) & " " & t.n & " " & o.RefT(t.n) & " " & t.n
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b46 " & o.RefT(i) & " " & ga(1) & " " & o.RefT(ga(1)) & " " & ga(1)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b47 " & o.RefT(i) & Space$(1) & i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b48 " & o.RefT(i) & " " & Format$(i)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b49 " & o.RefT(i) & " " & Len(gs) & " " & i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b50 " & o.RefT(i) & " " & gd & " " & i
End Sub

Public Sub T_LateOrdH(f As Integer)
    Dim o As Object, vo As Variant, x As Long, v As Variant, i As Integer, l As Long, bo As Boolean, v2 As Variant, t As TLateOrd
    ff = f
    On Error Resume Next
    Set o = New CLateOrd: Set vo = o
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b1 " & gv & " " & o.Bump()
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b2 " & (gv + 0) & " " & o.Bump()
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = CLng(o.Bump()) + FG(): W "b3 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = o.Bump() + FG(): W "b4 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b5 " & o.Bump() & CStr(gv)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b6 " & (o.Bump() + 1) & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b7 " & FL2(o.Bump()) & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b8 " & FV3(o.Bump()) & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = CLng(o.Bump()) + g: W "b9 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b10 " & o.Bump() & " " & gv & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b11 " & CStr(o.Bump()) & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b12 " & o.Bump() & " " & ga(g)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    v = o.Bump() & g: W "b13 " & v
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b14 " & o.Bump & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b15 " & o.Num & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b16 " & vo.Bump() & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b17 " & o.Self.Bump() & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    bo = (o.Bump() - 3 = g): W "b18 " & bo
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b21 " & o.Bump() & " " & g & " " & o.Bump() & " " & g
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b21v " & o.Bump() & " " & gv & " " & o.Bump() & " " & gv
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = gv + o.Bump(): W "b23 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = gv * 1 + o.Bump(): W "b24 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b25 " & o.Two(o.Bump(), g)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b25p " & o.Two(o.Bump(), (g))
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b25e " & o.Two(o.Bump(), g + 0)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b26 " & F2(o.Bump(), g)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = o.Bump() + g + o.Bump() + g: W "b27 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b30 " & o.RefT(i) & " " & F2(i, 0)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b31 " & o.RefT(i) & " " & (i + 0)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b32 " & o.RefT(i) & " " & -i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b33 " & o.RefT(i) & " " & CStr(i)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b34 " & o.RefT(i) & " " & ga(i)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b35 " & o.RefV(v2) & " " & (v2 + 0)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b36 " & o.RefV(v2) & " " & CStr(v2)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b37 " & v2 & " " & o.RefV(v2)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b38 " & o.RefL(l) & " " & l & " " & o.RefL(l) & " " & l
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b39 " & o.RefT(i) & " " & o.RefT(i) & " " & i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = o.RefT(i) + i * 2: W "b40 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    x = (o.RefT(i) + 0) * i: W "b41 " & x
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b42 " & (o.RefT(i) = 6) & " " & (i = 3)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b43 " & IIf(i = 3, "old", "new") & " " & o.RefT(i) & " " & IIf(i = 3, "old", "new")
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    If o.RefT(i) = 6 Then W "b44 " & i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b45 " & o.RefT(i) & " " & t.n & " " & o.RefT(t.n) & " " & t.n
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b46 " & o.RefT(i) & " " & ga(1) & " " & o.RefT(ga(1)) & " " & ga(1)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b47 " & o.RefT(i) & Space$(1) & i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b48 " & o.RefT(i) & " " & Format$(i)
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b49 " & o.RefT(i) & " " & Len(gs) & " " & i
    g = 3: gv = 3: gs = "s": ga(1) = 3: ga(3) = 33: ga(4) = 44: i = 3: l = 3: v2 = 3: t.n = 3: gd = 1.5
    W "b50 " & o.RefT(i) & " " & gd & " " & i
End Sub

