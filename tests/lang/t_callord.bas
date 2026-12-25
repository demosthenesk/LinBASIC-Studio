Attribute VB_Name = "ModCallOrd"
Option Explicit
Public g As Integer, gd As Double, gv As Variant, gL As String, gc As Currency, gq As Long
Private ff As Integer

Private Sub W(ByVal s As String)
    Print #ff, s
End Sub

Public Sub CoBump0(ByVal c As String)
    gL = gL & c: g = g + 1: gd = gd + 1: gv = gv + 1: gc = gc + 1: gq = gq + 1
End Sub

Public Function FL() As Long
    CoBump0 "L"
    FL = 6
End Function

Public Function FV() As Variant
    CoBump0 "F"
    FV = 6
End Function

Public Function FS() As String
    CoBump0 "S"
    FS = "6"
End Function

Public Function FD() As Double
    CoBump0 "D"
    FD = 6
End Function

Public Function FC() As Currency
    CoBump0 "C"
    FC = 6
End Function

Public Sub T_CallOrd(f As Integer)
    Dim o As Object, x As Long, v As Variant, s As String, bo As Boolean, d As Double
    ff = f
    Set o = New CCallOrd
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV(): W "c1 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FL(): W "c2 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FV() & o.Bump() & FL(): W "c3 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV() & FL(): W "c4 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() + FV(): W "c5 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & (FV() & ""): W "c6 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & CStr(FV()): W "c7 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV() & o.Bump2(): W "c8 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    If o.Bump() = FL() Then W "c9 " & gL Else W "c9 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FL(), FV()): W "c10 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(o.Bump(), FV()): W "c11 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FV(), o.Bump()): W "c12 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FL(), o.Bump()): W "c13 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() & o.Two(FL(), 1): W "c14 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FS(): W "c15 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FS() & o.Bump(): W "c16 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() & FV() & g: W "c17 " & gL & " " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    W "c18 " & o.Bump() & FL() & FV(): W "c18 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() + g: W "r1 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g + FL(): W "r2 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = FD() * gd: W "r3 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = gd * FD(): W "r4 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() * 2 + g: W "r5 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g * 2 + FL(): W "r6 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = (g + 0) + FL(): W "r7 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() + FL() + g: W "r8 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FL() & g: W "r9 " & s
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = g & FL(): W "r10 " & s
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = FL() / g: W "r11 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = g / FL(): W "r12 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    bo = (FL() - 2 = g): W "r13 " & bo
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    bo = (g = FL() - 3): W "r13b " & bo
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = gv + FL(): W "r14 " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = FL() + gv: W "r15 " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() + gv * 1: W "r16 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = gv & FL(): W "r17 " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g - FL(): W "r18 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g - FL() * 1: W "r19 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = gd - FD(): W "r20 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = FD() - gd: W "r21 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g + FL() + g: W "r22 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = gc + FC(): W "r23 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FC() + gc: W "r24 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = gq + FL(): W "r25 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() + gq: W "r26 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = gq * FL(): W "r27 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() - gq: W "r28 " & x
End Sub

Public Sub T_CallOrdH(f As Integer)
    Dim o As Object, x As Long, v As Variant, s As String, bo As Boolean, d As Double
    ff = f
    On Error Resume Next
    Set o = New CCallOrd
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV(): W "c1 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FL(): W "c2 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FV() & o.Bump() & FL(): W "c3 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV() & FL(): W "c4 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() + FV(): W "c5 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & (FV() & ""): W "c6 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & CStr(FV()): W "c7 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV() & o.Bump2(): W "c8 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    If o.Bump() = FL() Then W "c9 " & gL Else W "c9 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FL(), FV()): W "c10 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(o.Bump(), FV()): W "c11 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FV(), o.Bump()): W "c12 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FL(), o.Bump()): W "c13 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() & o.Two(FL(), 1): W "c14 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FS(): W "c15 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FS() & o.Bump(): W "c16 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() & FV() & g: W "c17 " & gL & " " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    W "c18 " & o.Bump() & FL() & FV(): W "c18 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() + g: W "r1 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g + FL(): W "r2 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = FD() * gd: W "r3 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = gd * FD(): W "r4 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() * 2 + g: W "r5 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g * 2 + FL(): W "r6 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = (g + 0) + FL(): W "r7 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() + FL() + g: W "r8 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FL() & g: W "r9 " & s
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = g & FL(): W "r10 " & s
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = FL() / g: W "r11 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = g / FL(): W "r12 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    bo = (FL() - 2 = g): W "r13 " & bo
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    bo = (g = FL() - 3): W "r13b " & bo
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = gv + FL(): W "r14 " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = FL() + gv: W "r15 " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() + gv * 1: W "r16 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = gv & FL(): W "r17 " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g - FL(): W "r18 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g - FL() * 1: W "r19 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = gd - FD(): W "r20 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    d = FD() - gd: W "r21 " & d
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = g + FL() + g: W "r22 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = gc + FC(): W "r23 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FC() + gc: W "r24 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = gq + FL(): W "r25 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() + gq: W "r26 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = gq * FL(): W "r27 " & x
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    x = FL() - gq: W "r28 " & x
End Sub

Public Sub T_CallOrdL(f As Integer)
    Dim o As Object, x As Long, v As Variant, s As String, bo As Boolean, d As Double
    ff = f
    Set o = New CCallOrd
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV(): W "c1 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FL(): W "c2 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FV() & o.Bump() & FL(): W "c3 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV() & FL(): W "c4 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() + FV(): W "c5 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & (FV() & ""): W "c6 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & CStr(FV()): W "c7 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV() & o.Bump2(): W "c8 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    If o.Bump() = FL() Then W "c9 " & gL Else W "c9 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FL(), FV()): W "c10 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(o.Bump(), FV()): W "c11 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FV(), o.Bump()): W "c12 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FL(), o.Bump()): W "c13 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() & o.Two(FL(), 1): W "c14 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FS(): W "c15 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FS() & o.Bump(): W "c16 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() & FV() & g: W "c17 " & gL & " " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    W "c18 " & o.Bump() & FL() & FV(): W "c18 " & gL
End Sub
Public Sub T_CallOrdLH(f As Integer)
    Dim o As Object, x As Long, v As Variant, s As String, bo As Boolean, d As Double
    ff = f
    On Error Resume Next
    Set o = New CCallOrd
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV(): W "c1 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FL(): W "c2 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FV() & o.Bump() & FL(): W "c3 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV() & FL(): W "c4 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() + FV(): W "c5 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & (FV() & ""): W "c6 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & CStr(FV()): W "c7 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FV() & o.Bump2(): W "c8 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    If o.Bump() = FL() Then W "c9 " & gL Else W "c9 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FL(), FV()): W "c10 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(o.Bump(), FV()): W "c11 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FV(), o.Bump()): W "c12 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Two(FL(), o.Bump()): W "c13 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() & o.Two(FL(), 1): W "c14 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = o.Bump() & FS(): W "c15 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    s = FS() & o.Bump(): W "c16 " & gL
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    v = o.Bump() & FV() & g: W "c17 " & gL & " " & v
    g = 3: gd = 3: gv = 3: gL = "": gc = 3: gq = 3
    W "c18 " & o.Bump() & FL() & FV(): W "c18 " & gL
End Sub
