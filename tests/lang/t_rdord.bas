Attribute VB_Name = "ModRdOrd"
Option Explicit
Private Type TRdOrd
    n As Integer
End Type
Public g As Integer, gl As Long, gd As Double, gs As String, gv As Variant, ga(3) As Integer, gc As Currency
Public gsg As Single, gdt As Date, gb As Byte, gbo As Boolean
Private gt As TRdOrd
Private ff As Integer

Private Sub W(ByVal s As String)
    Print #ff, s
End Sub

Private Sub RdBump0()
    g = g + 1: gl = gl + 1: gd = gd + 1: gs = gs & "!": gv = gv + 1: ga(1) = ga(1) + 1
    gt.n = gt.n + 1: gc = gc + 1: gsg = gsg + 1: gdt = gdt + 1: gb = gb + 1: gbo = Not gbo
End Sub

Public Function FV() As Variant
    RdBump0
    FV = 6
End Function

Public Function FV2() As Variant
    RdBump0
    FV2 = "six"
End Function

Public Function FL() As Long
    RdBump0
    FL = 6
End Function

Public Function FS() As String
    RdBump0
    FS = "six"
End Function

Public Function FG() As Integer
    FG = g
End Function

Public Function FG2(ByVal a As Integer) As Integer
    FG2 = a
End Function

Public Function FVR(a As Integer) As Variant
    a = a + 1
    FVR = 6
End Function

Public Sub RdBumpG()
    RdBump0
End Sub

Private Sub P2(ByVal a As Long, ByVal b As Integer)
    W "a25 " & a & " " & b
End Sub

Public Sub T_RdOrd(f As Integer)
    Dim o As Object, x As Long, v As Variant, i As Integer, l As Long, bo As Boolean, d As Double
    ff = f
    Set o = New CRdOrd
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a1 " & FV() & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a2 " & FL() & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a3 " & o.Bump() & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a4 " & CLng(o.RefT(i)) & " " & i
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() + g: W "a5 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FL() + g: W "a6 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = o.Bump() + g: W "a7 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = g + o.Bump(): W "a8 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() + (g * 1): W "a9 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() + gl: W "a10 " & x & " " & gl
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() + gd: W "a11 " & x & " " & gd
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a12 " & FV() & " " & gs
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a13 " & FV() & " " & gv
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    v = FV() & g: W "a14 " & v
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    If FV() = 6 And g = 3 Then W "a15 old" Else W "a15 new"
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a17 " & FV() & " " & ga(1)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a18 " & FV() & " " & gt.n
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a20 " & FV() & " " & (g + 0)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a21 " & FV() & " " & CStr(g)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a22 " & FV() & " " & FG()
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() * 10 + g: W "a23 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a24 " & (FV() + g)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    P2 FV(), g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a26 " & FV() & g & FV() & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a27 " & FVR(i) & " " & i
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    g = FV() + g: W "a29 " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    bo = (FV() = g): W "a31 " & bo
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a32 " & FV() & " " & i & " " & o.RefT(i) & " " & i
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a33 " & o.RefT(i) & " " & FG2(i)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a34 " & o.RefT(i) + i
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a35 " & (o.RefT(i) & " " & i)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a36 " & o.RefT(i) & " " & l
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a37 " & FV() & " " & gc
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a38 " & FV() & " " & gsg
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a39 " & FV() & " " & gdt
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a40 " & FV() & " " & gb
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a41 " & FV() & " " & gbo
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() - g: W "a42 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() * g: W "a43 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    d = FV() / g: W "a44 " & d
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() \ g: W "a45 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() Mod g: W "a46 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() And g: W "a47 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a48 " & FS() & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a49 " & FV() & " " & -g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a50 " & FV() & " " & Not g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a51 " & FV() & " " & gl & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    v = FV(): v = v & " " & g: W "a52 " & v
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a53 " & FV() & " " & Len(gs)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a54 " & FV() & " " & IIf(g = 3, "old", "new")
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a55 " & FV() + g & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a56 " & FV2() & " " & g
End Sub

Public Sub T_RdOrdH(f As Integer)
    Dim o As Object, x As Long, v As Variant, i As Integer, l As Long, bo As Boolean, d As Double
    ff = f
    On Error Resume Next
    Set o = New CRdOrd
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a1 " & FV() & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a2 " & FL() & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a3 " & o.Bump() & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a4 " & CLng(o.RefT(i)) & " " & i
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() + g: W "a5 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FL() + g: W "a6 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = o.Bump() + g: W "a7 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = g + o.Bump(): W "a8 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() + (g * 1): W "a9 " & x & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() + gl: W "a10 " & x & " " & gl
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() + gd: W "a11 " & x & " " & gd
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a12 " & FV() & " " & gs
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a13 " & FV() & " " & gv
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    v = FV() & g: W "a14 " & v
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    If FV() = 6 And g = 3 Then W "a15 old" Else W "a15 new"
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a17 " & FV() & " " & ga(1)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a18 " & FV() & " " & gt.n
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a20 " & FV() & " " & (g + 0)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a21 " & FV() & " " & CStr(g)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a22 " & FV() & " " & FG()
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() * 10 + g: W "a23 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a24 " & (FV() + g)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    P2 FV(), g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a26 " & FV() & g & FV() & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a27 " & FVR(i) & " " & i
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    g = FV() + g: W "a29 " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    bo = (FV() = g): W "a31 " & bo
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a32 " & FV() & " " & i & " " & o.RefT(i) & " " & i
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a33 " & o.RefT(i) & " " & FG2(i)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a34 " & o.RefT(i) + i
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a35 " & (o.RefT(i) & " " & i)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a36 " & o.RefT(i) & " " & l
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a37 " & FV() & " " & gc
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a38 " & FV() & " " & gsg
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a39 " & FV() & " " & gdt
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a40 " & FV() & " " & gb
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a41 " & FV() & " " & gbo
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() - g: W "a42 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() * g: W "a43 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    d = FV() / g: W "a44 " & d
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() \ g: W "a45 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() Mod g: W "a46 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    x = FV() And g: W "a47 " & x
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a48 " & FS() & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a49 " & FV() & " " & -g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a50 " & FV() & " " & Not g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a51 " & FV() & " " & gl & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    v = FV(): v = v & " " & g: W "a52 " & v
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a53 " & FV() & " " & Len(gs)
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a54 " & FV() & " " & IIf(g = 3, "old", "new")
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a55 " & FV() + g & " " & g
    g = 3: gl = 3: gd = 3: gs = "s": gv = 3: ga(1) = 3: gt.n = 3: i = 3: l = 3: gc = 3: gsg = 3: gdt = 3: gb = 3: gbo = False
    W "a56 " & FV2() & " " & g
End Sub

