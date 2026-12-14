Attribute VB_Name = "ModFpExpr"
Option Explicit
' Single and Double expressions whose operands are products and calls: the Tiny C Compiler of the AppImage (Linux)
' lost the left product of (a * b) - (c * d) and gave 0 (MR's EGL25: every cross product and matrix was 0)
Public Type FxVec
    X As Single
    Y As Single
    Z As Single
    W As Single
End Type
Public Type FxMat
    a As Single: b As Single
    c As Single: d As Single
End Type

Private Function FxCross(V1 As FxVec, V2 As FxVec) As FxVec
    FxCross.X = (V1.Y * V2.Z) - (V1.Z * V2.Y)
    FxCross.Y = (V1.Z * V2.X) - (V1.X * V2.Z)
    FxCross.Z = (V1.X * V2.Y) - (V1.Y * V2.X)
End Function

Private Function FxMul(M1 As FxMat, M2 As FxMat) As FxMat
    With FxMul
        .a = (M1.a * M2.a) + (M1.b * M2.c)
        .b = (M1.a * M2.b) + (M1.b * M2.d)
        .c = (M1.c * M2.a) + (M1.d * M2.c)
        .d = (M1.c * M2.b) + (M1.d * M2.d)
    End With
End Function

Private Function Twice(ByVal v As Double) As Double
    Twice = v * 2
End Function

Public Sub T_FpExpr(f As Integer)
    Dim a As FxVec, b As FxVec, v As FxVec, m As FxMat, n As FxMat
    Dim s1 As Single, s2 As Single, s3 As Single, s4 As Single
    Dim d1 As Double, d2 As Double, d3 As Double, d4 As Double
    a.X = 1: a.Y = 2: a.Z = 3: b.X = 4: b.Y = 5: b.Z = 7
    v = FxCross(a, b)
    Print #f, "cross"; v.X; v.Y; v.Z
    a.X = 1.5: a.Y = -2.25: a.Z = 0.1: b.X = 0.3: b.Y = 4.75: b.Z = -1.2
    v = FxCross(a, b)
    Print #f, "cross2"; v.X; v.Y; v.Z
    m.a = 0.866: m.b = -0.5: m.c = 0.5: m.d = 0.866
    n = FxMul(m, m)
    Print #f, "mul"; n.a; n.b; n.c; n.d
    s1 = 2: s2 = 7: s3 = 3: s4 = 5
    Print #f, "single"; (s1 * s2) - (s3 * s4); s1 * s2 - s3 * s4; (s1 * s2) + (s3 * s4) * (s1 - s4)
    d1 = 1.1: d2 = 2.2: d3 = 3.3: d4 = 4.4
    Print #f, "double"; (d1 * d2) - (d3 * d4); d1 * d2 / (d3 - d4 * d1); (d1 + d2) * (d3 - d4) - (d1 * d4)
    Print #f, "calls"; Twice(d1) - Twice(d2) * Twice(d3); Sqr(d3 * d3 + d4 * d4) - Twice(d1 * d2); Abs(d1 - d2) * Twice(d3)
    Print #f, "mixed"; s1 * d1 - s2 * d2; CSng(s3 * d3) - CSng(s4 * d4); (s1 - d1) * (s2 - d2) - (s3 - d3) * (s4 - d4)
End Sub
