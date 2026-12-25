Attribute VB_Name = "ModLateType"
Option Explicit
' The conversions VB6's late binding accepts for the ByRef / ByVal parameters of each type
Private ff As Integer

Private Function DV(v As Variant) As String
    If IsObject(v) Then
        If v Is Nothing Then DV = "Nothing" Else DV = "obj " & TypeName(v)
    ElseIf IsArray(v) Then
        DV = TypeName(v)
    ElseIf IsNull(v) Then
        DV = "Null"
    Else
        DV = TypeName(v) & " " & CStr(v)
    End If
End Function

Private Sub W(ByVal s As String, ByVal r As String)
    If Err.Number Then
        Print #ff, s & ": err " & Err.Number
    Else
        Print #ff, s & ": " & r
    End If
    Err.Clear
End Sub

Public Sub T_LateType(f As Integer)
    Dim o As Object, r As String
    Dim b As Byte, i As Integer, l As Long, sg As Single, d As Double, cu As Currency, dt As Date, bo As Boolean
    Dim s As String, s2 As String
    Dim vEmpty As Variant, vNull As Variant, vB As Variant, vI As Variant, vL As Variant, vS As Variant
    Dim vD As Variant, vC As Variant, vT As Variant, vO As Variant, vStr As Variant, vStr2 As Variant
    Dim vDec As Variant, vErr As Variant
    Dim oNothing As Object, oSelf As Object, cSelf As CTypeT, vSelf As Variant, col As Collection, vCol As Variant
    Dim la() As Long, ia() As Integer, vla As Variant
    ff = f
    Set o = New CTypeT
    On Error Resume Next
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RB(b): W "RB b", r & " / " & DV(b)
    r = "": r = o.RB(i): W "RB i", r & " / " & DV(i)
    r = "": r = o.RB(l): W "RB l", r & " / " & DV(l)
    r = "": r = o.RB(sg): W "RB sg", r & " / " & DV(sg)
    r = "": r = o.RB(d): W "RB d", r & " / " & DV(d)
    r = "": r = o.RB(cu): W "RB cu", r & " / " & DV(cu)
    r = "": r = o.RB(dt): W "RB dt", r & " / " & DV(dt)
    r = "": r = o.RB(bo): W "RB bo", r & " / " & DV(bo)
    r = "": r = o.RB(s): W "RB s", r & " / " & DV(s)
    r = "": r = o.RB(s2): W "RB s2", r & " / " & DV(s2)
    r = "": r = o.RB(vEmpty): W "RB vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RB(vNull): W "RB vNull", r & " / " & DV(vNull)
    r = "": r = o.RB(vB): W "RB vB", r & " / " & DV(vB)
    r = "": r = o.RB(vI): W "RB vI", r & " / " & DV(vI)
    r = "": r = o.RB(vL): W "RB vL", r & " / " & DV(vL)
    r = "": r = o.RB(vS): W "RB vS", r & " / " & DV(vS)
    r = "": r = o.RB(vD): W "RB vD", r & " / " & DV(vD)
    r = "": r = o.RB(vC): W "RB vC", r & " / " & DV(vC)
    r = "": r = o.RB(vT): W "RB vT", r & " / " & DV(vT)
    r = "": r = o.RB(vO): W "RB vO", r & " / " & DV(vO)
    r = "": r = o.RB(vStr): W "RB vStr", r & " / " & DV(vStr)
    r = "": r = o.RB(vStr2): W "RB vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RB(vDec): W "RB vDec", r & " / " & DV(vDec)
    r = "": r = o.RB(vErr): W "RB vErr", r & " / " & DV(vErr)
    r = "": r = o.RB(7): W "RB 7", r
    r = "": r = o.RB(70000): W "RB 70000", r
    r = "": r = o.RB(2.5): W "RB 2.5", r
    r = "": r = o.RB("7"): W "RB ""7""", r
    r = "": r = o.RB(True): W "RB True", r
    r = "": r = o.RB(Null): W "RB Null", r
    r = "": r = o.RB((i)): W "RB (i)", r
    r = "": r = o.RB((s2)): W "RB (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VB(b): W "VB b", r & " / " & DV(b)
    r = "": r = o.VB(i): W "VB i", r & " / " & DV(i)
    r = "": r = o.VB(l): W "VB l", r & " / " & DV(l)
    r = "": r = o.VB(sg): W "VB sg", r & " / " & DV(sg)
    r = "": r = o.VB(d): W "VB d", r & " / " & DV(d)
    r = "": r = o.VB(cu): W "VB cu", r & " / " & DV(cu)
    r = "": r = o.VB(dt): W "VB dt", r & " / " & DV(dt)
    r = "": r = o.VB(bo): W "VB bo", r & " / " & DV(bo)
    r = "": r = o.VB(s): W "VB s", r & " / " & DV(s)
    r = "": r = o.VB(s2): W "VB s2", r & " / " & DV(s2)
    r = "": r = o.VB(vEmpty): W "VB vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VB(vNull): W "VB vNull", r & " / " & DV(vNull)
    r = "": r = o.VB(vB): W "VB vB", r & " / " & DV(vB)
    r = "": r = o.VB(vI): W "VB vI", r & " / " & DV(vI)
    r = "": r = o.VB(vL): W "VB vL", r & " / " & DV(vL)
    r = "": r = o.VB(vS): W "VB vS", r & " / " & DV(vS)
    r = "": r = o.VB(vD): W "VB vD", r & " / " & DV(vD)
    r = "": r = o.VB(vC): W "VB vC", r & " / " & DV(vC)
    r = "": r = o.VB(vT): W "VB vT", r & " / " & DV(vT)
    r = "": r = o.VB(vO): W "VB vO", r & " / " & DV(vO)
    r = "": r = o.VB(vStr): W "VB vStr", r & " / " & DV(vStr)
    r = "": r = o.VB(vStr2): W "VB vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VB(vDec): W "VB vDec", r & " / " & DV(vDec)
    r = "": r = o.VB(vErr): W "VB vErr", r & " / " & DV(vErr)
    r = "": r = o.VB(7): W "VB 7", r
    r = "": r = o.VB(70000): W "VB 70000", r
    r = "": r = o.VB(2.5): W "VB 2.5", r
    r = "": r = o.VB("7"): W "VB ""7""", r
    r = "": r = o.VB(True): W "VB True", r
    r = "": r = o.VB(Null): W "VB Null", r
    r = "": r = o.VB((i)): W "VB (i)", r
    r = "": r = o.VB((s2)): W "VB (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RI(b): W "RI b", r & " / " & DV(b)
    r = "": r = o.RI(i): W "RI i", r & " / " & DV(i)
    r = "": r = o.RI(l): W "RI l", r & " / " & DV(l)
    r = "": r = o.RI(sg): W "RI sg", r & " / " & DV(sg)
    r = "": r = o.RI(d): W "RI d", r & " / " & DV(d)
    r = "": r = o.RI(cu): W "RI cu", r & " / " & DV(cu)
    r = "": r = o.RI(dt): W "RI dt", r & " / " & DV(dt)
    r = "": r = o.RI(bo): W "RI bo", r & " / " & DV(bo)
    r = "": r = o.RI(s): W "RI s", r & " / " & DV(s)
    r = "": r = o.RI(s2): W "RI s2", r & " / " & DV(s2)
    r = "": r = o.RI(vEmpty): W "RI vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RI(vNull): W "RI vNull", r & " / " & DV(vNull)
    r = "": r = o.RI(vB): W "RI vB", r & " / " & DV(vB)
    r = "": r = o.RI(vI): W "RI vI", r & " / " & DV(vI)
    r = "": r = o.RI(vL): W "RI vL", r & " / " & DV(vL)
    r = "": r = o.RI(vS): W "RI vS", r & " / " & DV(vS)
    r = "": r = o.RI(vD): W "RI vD", r & " / " & DV(vD)
    r = "": r = o.RI(vC): W "RI vC", r & " / " & DV(vC)
    r = "": r = o.RI(vT): W "RI vT", r & " / " & DV(vT)
    r = "": r = o.RI(vO): W "RI vO", r & " / " & DV(vO)
    r = "": r = o.RI(vStr): W "RI vStr", r & " / " & DV(vStr)
    r = "": r = o.RI(vStr2): W "RI vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RI(vDec): W "RI vDec", r & " / " & DV(vDec)
    r = "": r = o.RI(vErr): W "RI vErr", r & " / " & DV(vErr)
    r = "": r = o.RI(7): W "RI 7", r
    r = "": r = o.RI(70000): W "RI 70000", r
    r = "": r = o.RI(2.5): W "RI 2.5", r
    r = "": r = o.RI("7"): W "RI ""7""", r
    r = "": r = o.RI(True): W "RI True", r
    r = "": r = o.RI(Null): W "RI Null", r
    r = "": r = o.RI((i)): W "RI (i)", r
    r = "": r = o.RI((s2)): W "RI (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VI(b): W "VI b", r & " / " & DV(b)
    r = "": r = o.VI(i): W "VI i", r & " / " & DV(i)
    r = "": r = o.VI(l): W "VI l", r & " / " & DV(l)
    r = "": r = o.VI(sg): W "VI sg", r & " / " & DV(sg)
    r = "": r = o.VI(d): W "VI d", r & " / " & DV(d)
    r = "": r = o.VI(cu): W "VI cu", r & " / " & DV(cu)
    r = "": r = o.VI(dt): W "VI dt", r & " / " & DV(dt)
    r = "": r = o.VI(bo): W "VI bo", r & " / " & DV(bo)
    r = "": r = o.VI(s): W "VI s", r & " / " & DV(s)
    r = "": r = o.VI(s2): W "VI s2", r & " / " & DV(s2)
    r = "": r = o.VI(vEmpty): W "VI vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VI(vNull): W "VI vNull", r & " / " & DV(vNull)
    r = "": r = o.VI(vB): W "VI vB", r & " / " & DV(vB)
    r = "": r = o.VI(vI): W "VI vI", r & " / " & DV(vI)
    r = "": r = o.VI(vL): W "VI vL", r & " / " & DV(vL)
    r = "": r = o.VI(vS): W "VI vS", r & " / " & DV(vS)
    r = "": r = o.VI(vD): W "VI vD", r & " / " & DV(vD)
    r = "": r = o.VI(vC): W "VI vC", r & " / " & DV(vC)
    r = "": r = o.VI(vT): W "VI vT", r & " / " & DV(vT)
    r = "": r = o.VI(vO): W "VI vO", r & " / " & DV(vO)
    r = "": r = o.VI(vStr): W "VI vStr", r & " / " & DV(vStr)
    r = "": r = o.VI(vStr2): W "VI vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VI(vDec): W "VI vDec", r & " / " & DV(vDec)
    r = "": r = o.VI(vErr): W "VI vErr", r & " / " & DV(vErr)
    r = "": r = o.VI(7): W "VI 7", r
    r = "": r = o.VI(70000): W "VI 70000", r
    r = "": r = o.VI(2.5): W "VI 2.5", r
    r = "": r = o.VI("7"): W "VI ""7""", r
    r = "": r = o.VI(True): W "VI True", r
    r = "": r = o.VI(Null): W "VI Null", r
    r = "": r = o.VI((i)): W "VI (i)", r
    r = "": r = o.VI((s2)): W "VI (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RL(b): W "RL b", r & " / " & DV(b)
    r = "": r = o.RL(i): W "RL i", r & " / " & DV(i)
    r = "": r = o.RL(l): W "RL l", r & " / " & DV(l)
    r = "": r = o.RL(sg): W "RL sg", r & " / " & DV(sg)
    r = "": r = o.RL(d): W "RL d", r & " / " & DV(d)
    r = "": r = o.RL(cu): W "RL cu", r & " / " & DV(cu)
    r = "": r = o.RL(dt): W "RL dt", r & " / " & DV(dt)
    r = "": r = o.RL(bo): W "RL bo", r & " / " & DV(bo)
    r = "": r = o.RL(s): W "RL s", r & " / " & DV(s)
    r = "": r = o.RL(s2): W "RL s2", r & " / " & DV(s2)
    r = "": r = o.RL(vEmpty): W "RL vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RL(vNull): W "RL vNull", r & " / " & DV(vNull)
    r = "": r = o.RL(vB): W "RL vB", r & " / " & DV(vB)
    r = "": r = o.RL(vI): W "RL vI", r & " / " & DV(vI)
    r = "": r = o.RL(vL): W "RL vL", r & " / " & DV(vL)
    r = "": r = o.RL(vS): W "RL vS", r & " / " & DV(vS)
    r = "": r = o.RL(vD): W "RL vD", r & " / " & DV(vD)
    r = "": r = o.RL(vC): W "RL vC", r & " / " & DV(vC)
    r = "": r = o.RL(vT): W "RL vT", r & " / " & DV(vT)
    r = "": r = o.RL(vO): W "RL vO", r & " / " & DV(vO)
    r = "": r = o.RL(vStr): W "RL vStr", r & " / " & DV(vStr)
    r = "": r = o.RL(vStr2): W "RL vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RL(vDec): W "RL vDec", r & " / " & DV(vDec)
    r = "": r = o.RL(vErr): W "RL vErr", r & " / " & DV(vErr)
    r = "": r = o.RL(7): W "RL 7", r
    r = "": r = o.RL(70000): W "RL 70000", r
    r = "": r = o.RL(2.5): W "RL 2.5", r
    r = "": r = o.RL("7"): W "RL ""7""", r
    r = "": r = o.RL(True): W "RL True", r
    r = "": r = o.RL(Null): W "RL Null", r
    r = "": r = o.RL((i)): W "RL (i)", r
    r = "": r = o.RL((s2)): W "RL (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VL(b): W "VL b", r & " / " & DV(b)
    r = "": r = o.VL(i): W "VL i", r & " / " & DV(i)
    r = "": r = o.VL(l): W "VL l", r & " / " & DV(l)
    r = "": r = o.VL(sg): W "VL sg", r & " / " & DV(sg)
    r = "": r = o.VL(d): W "VL d", r & " / " & DV(d)
    r = "": r = o.VL(cu): W "VL cu", r & " / " & DV(cu)
    r = "": r = o.VL(dt): W "VL dt", r & " / " & DV(dt)
    r = "": r = o.VL(bo): W "VL bo", r & " / " & DV(bo)
    r = "": r = o.VL(s): W "VL s", r & " / " & DV(s)
    r = "": r = o.VL(s2): W "VL s2", r & " / " & DV(s2)
    r = "": r = o.VL(vEmpty): W "VL vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VL(vNull): W "VL vNull", r & " / " & DV(vNull)
    r = "": r = o.VL(vB): W "VL vB", r & " / " & DV(vB)
    r = "": r = o.VL(vI): W "VL vI", r & " / " & DV(vI)
    r = "": r = o.VL(vL): W "VL vL", r & " / " & DV(vL)
    r = "": r = o.VL(vS): W "VL vS", r & " / " & DV(vS)
    r = "": r = o.VL(vD): W "VL vD", r & " / " & DV(vD)
    r = "": r = o.VL(vC): W "VL vC", r & " / " & DV(vC)
    r = "": r = o.VL(vT): W "VL vT", r & " / " & DV(vT)
    r = "": r = o.VL(vO): W "VL vO", r & " / " & DV(vO)
    r = "": r = o.VL(vStr): W "VL vStr", r & " / " & DV(vStr)
    r = "": r = o.VL(vStr2): W "VL vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VL(vDec): W "VL vDec", r & " / " & DV(vDec)
    r = "": r = o.VL(vErr): W "VL vErr", r & " / " & DV(vErr)
    r = "": r = o.VL(7): W "VL 7", r
    r = "": r = o.VL(70000): W "VL 70000", r
    r = "": r = o.VL(2.5): W "VL 2.5", r
    r = "": r = o.VL("7"): W "VL ""7""", r
    r = "": r = o.VL(True): W "VL True", r
    r = "": r = o.VL(Null): W "VL Null", r
    r = "": r = o.VL((i)): W "VL (i)", r
    r = "": r = o.VL((s2)): W "VL (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RS(b): W "RS b", r & " / " & DV(b)
    r = "": r = o.RS(i): W "RS i", r & " / " & DV(i)
    r = "": r = o.RS(l): W "RS l", r & " / " & DV(l)
    r = "": r = o.RS(sg): W "RS sg", r & " / " & DV(sg)
    r = "": r = o.RS(d): W "RS d", r & " / " & DV(d)
    r = "": r = o.RS(cu): W "RS cu", r & " / " & DV(cu)
    r = "": r = o.RS(dt): W "RS dt", r & " / " & DV(dt)
    r = "": r = o.RS(bo): W "RS bo", r & " / " & DV(bo)
    r = "": r = o.RS(s): W "RS s", r & " / " & DV(s)
    r = "": r = o.RS(s2): W "RS s2", r & " / " & DV(s2)
    r = "": r = o.RS(vEmpty): W "RS vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RS(vNull): W "RS vNull", r & " / " & DV(vNull)
    r = "": r = o.RS(vB): W "RS vB", r & " / " & DV(vB)
    r = "": r = o.RS(vI): W "RS vI", r & " / " & DV(vI)
    r = "": r = o.RS(vL): W "RS vL", r & " / " & DV(vL)
    r = "": r = o.RS(vS): W "RS vS", r & " / " & DV(vS)
    r = "": r = o.RS(vD): W "RS vD", r & " / " & DV(vD)
    r = "": r = o.RS(vC): W "RS vC", r & " / " & DV(vC)
    r = "": r = o.RS(vT): W "RS vT", r & " / " & DV(vT)
    r = "": r = o.RS(vO): W "RS vO", r & " / " & DV(vO)
    r = "": r = o.RS(vStr): W "RS vStr", r & " / " & DV(vStr)
    r = "": r = o.RS(vStr2): W "RS vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RS(vDec): W "RS vDec", r & " / " & DV(vDec)
    r = "": r = o.RS(vErr): W "RS vErr", r & " / " & DV(vErr)
    r = "": r = o.RS(7): W "RS 7", r
    r = "": r = o.RS(70000): W "RS 70000", r
    r = "": r = o.RS(2.5): W "RS 2.5", r
    r = "": r = o.RS("7"): W "RS ""7""", r
    r = "": r = o.RS(True): W "RS True", r
    r = "": r = o.RS(Null): W "RS Null", r
    r = "": r = o.RS((i)): W "RS (i)", r
    r = "": r = o.RS((s2)): W "RS (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VS(b): W "VS b", r & " / " & DV(b)
    r = "": r = o.VS(i): W "VS i", r & " / " & DV(i)
    r = "": r = o.VS(l): W "VS l", r & " / " & DV(l)
    r = "": r = o.VS(sg): W "VS sg", r & " / " & DV(sg)
    r = "": r = o.VS(d): W "VS d", r & " / " & DV(d)
    r = "": r = o.VS(cu): W "VS cu", r & " / " & DV(cu)
    r = "": r = o.VS(dt): W "VS dt", r & " / " & DV(dt)
    r = "": r = o.VS(bo): W "VS bo", r & " / " & DV(bo)
    r = "": r = o.VS(s): W "VS s", r & " / " & DV(s)
    r = "": r = o.VS(s2): W "VS s2", r & " / " & DV(s2)
    r = "": r = o.VS(vEmpty): W "VS vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VS(vNull): W "VS vNull", r & " / " & DV(vNull)
    r = "": r = o.VS(vB): W "VS vB", r & " / " & DV(vB)
    r = "": r = o.VS(vI): W "VS vI", r & " / " & DV(vI)
    r = "": r = o.VS(vL): W "VS vL", r & " / " & DV(vL)
    r = "": r = o.VS(vS): W "VS vS", r & " / " & DV(vS)
    r = "": r = o.VS(vD): W "VS vD", r & " / " & DV(vD)
    r = "": r = o.VS(vC): W "VS vC", r & " / " & DV(vC)
    r = "": r = o.VS(vT): W "VS vT", r & " / " & DV(vT)
    r = "": r = o.VS(vO): W "VS vO", r & " / " & DV(vO)
    r = "": r = o.VS(vStr): W "VS vStr", r & " / " & DV(vStr)
    r = "": r = o.VS(vStr2): W "VS vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VS(vDec): W "VS vDec", r & " / " & DV(vDec)
    r = "": r = o.VS(vErr): W "VS vErr", r & " / " & DV(vErr)
    r = "": r = o.VS(7): W "VS 7", r
    r = "": r = o.VS(70000): W "VS 70000", r
    r = "": r = o.VS(2.5): W "VS 2.5", r
    r = "": r = o.VS("7"): W "VS ""7""", r
    r = "": r = o.VS(True): W "VS True", r
    r = "": r = o.VS(Null): W "VS Null", r
    r = "": r = o.VS((i)): W "VS (i)", r
    r = "": r = o.VS((s2)): W "VS (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RD(b): W "RD b", r & " / " & DV(b)
    r = "": r = o.RD(i): W "RD i", r & " / " & DV(i)
    r = "": r = o.RD(l): W "RD l", r & " / " & DV(l)
    r = "": r = o.RD(sg): W "RD sg", r & " / " & DV(sg)
    r = "": r = o.RD(d): W "RD d", r & " / " & DV(d)
    r = "": r = o.RD(cu): W "RD cu", r & " / " & DV(cu)
    r = "": r = o.RD(dt): W "RD dt", r & " / " & DV(dt)
    r = "": r = o.RD(bo): W "RD bo", r & " / " & DV(bo)
    r = "": r = o.RD(s): W "RD s", r & " / " & DV(s)
    r = "": r = o.RD(s2): W "RD s2", r & " / " & DV(s2)
    r = "": r = o.RD(vEmpty): W "RD vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RD(vNull): W "RD vNull", r & " / " & DV(vNull)
    r = "": r = o.RD(vB): W "RD vB", r & " / " & DV(vB)
    r = "": r = o.RD(vI): W "RD vI", r & " / " & DV(vI)
    r = "": r = o.RD(vL): W "RD vL", r & " / " & DV(vL)
    r = "": r = o.RD(vS): W "RD vS", r & " / " & DV(vS)
    r = "": r = o.RD(vD): W "RD vD", r & " / " & DV(vD)
    r = "": r = o.RD(vC): W "RD vC", r & " / " & DV(vC)
    r = "": r = o.RD(vT): W "RD vT", r & " / " & DV(vT)
    r = "": r = o.RD(vO): W "RD vO", r & " / " & DV(vO)
    r = "": r = o.RD(vStr): W "RD vStr", r & " / " & DV(vStr)
    r = "": r = o.RD(vStr2): W "RD vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RD(vDec): W "RD vDec", r & " / " & DV(vDec)
    r = "": r = o.RD(vErr): W "RD vErr", r & " / " & DV(vErr)
    r = "": r = o.RD(7): W "RD 7", r
    r = "": r = o.RD(70000): W "RD 70000", r
    r = "": r = o.RD(2.5): W "RD 2.5", r
    r = "": r = o.RD("7"): W "RD ""7""", r
    r = "": r = o.RD(True): W "RD True", r
    r = "": r = o.RD(Null): W "RD Null", r
    r = "": r = o.RD((i)): W "RD (i)", r
    r = "": r = o.RD((s2)): W "RD (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VD(b): W "VD b", r & " / " & DV(b)
    r = "": r = o.VD(i): W "VD i", r & " / " & DV(i)
    r = "": r = o.VD(l): W "VD l", r & " / " & DV(l)
    r = "": r = o.VD(sg): W "VD sg", r & " / " & DV(sg)
    r = "": r = o.VD(d): W "VD d", r & " / " & DV(d)
    r = "": r = o.VD(cu): W "VD cu", r & " / " & DV(cu)
    r = "": r = o.VD(dt): W "VD dt", r & " / " & DV(dt)
    r = "": r = o.VD(bo): W "VD bo", r & " / " & DV(bo)
    r = "": r = o.VD(s): W "VD s", r & " / " & DV(s)
    r = "": r = o.VD(s2): W "VD s2", r & " / " & DV(s2)
    r = "": r = o.VD(vEmpty): W "VD vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VD(vNull): W "VD vNull", r & " / " & DV(vNull)
    r = "": r = o.VD(vB): W "VD vB", r & " / " & DV(vB)
    r = "": r = o.VD(vI): W "VD vI", r & " / " & DV(vI)
    r = "": r = o.VD(vL): W "VD vL", r & " / " & DV(vL)
    r = "": r = o.VD(vS): W "VD vS", r & " / " & DV(vS)
    r = "": r = o.VD(vD): W "VD vD", r & " / " & DV(vD)
    r = "": r = o.VD(vC): W "VD vC", r & " / " & DV(vC)
    r = "": r = o.VD(vT): W "VD vT", r & " / " & DV(vT)
    r = "": r = o.VD(vO): W "VD vO", r & " / " & DV(vO)
    r = "": r = o.VD(vStr): W "VD vStr", r & " / " & DV(vStr)
    r = "": r = o.VD(vStr2): W "VD vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VD(vDec): W "VD vDec", r & " / " & DV(vDec)
    r = "": r = o.VD(vErr): W "VD vErr", r & " / " & DV(vErr)
    r = "": r = o.VD(7): W "VD 7", r
    r = "": r = o.VD(70000): W "VD 70000", r
    r = "": r = o.VD(2.5): W "VD 2.5", r
    r = "": r = o.VD("7"): W "VD ""7""", r
    r = "": r = o.VD(True): W "VD True", r
    r = "": r = o.VD(Null): W "VD Null", r
    r = "": r = o.VD((i)): W "VD (i)", r
    r = "": r = o.VD((s2)): W "VD (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RC(b): W "RC b", r & " / " & DV(b)
    r = "": r = o.RC(i): W "RC i", r & " / " & DV(i)
    r = "": r = o.RC(l): W "RC l", r & " / " & DV(l)
    r = "": r = o.RC(sg): W "RC sg", r & " / " & DV(sg)
    r = "": r = o.RC(d): W "RC d", r & " / " & DV(d)
    r = "": r = o.RC(cu): W "RC cu", r & " / " & DV(cu)
    r = "": r = o.RC(dt): W "RC dt", r & " / " & DV(dt)
    r = "": r = o.RC(bo): W "RC bo", r & " / " & DV(bo)
    r = "": r = o.RC(s): W "RC s", r & " / " & DV(s)
    r = "": r = o.RC(s2): W "RC s2", r & " / " & DV(s2)
    r = "": r = o.RC(vEmpty): W "RC vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RC(vNull): W "RC vNull", r & " / " & DV(vNull)
    r = "": r = o.RC(vB): W "RC vB", r & " / " & DV(vB)
    r = "": r = o.RC(vI): W "RC vI", r & " / " & DV(vI)
    r = "": r = o.RC(vL): W "RC vL", r & " / " & DV(vL)
    r = "": r = o.RC(vS): W "RC vS", r & " / " & DV(vS)
    r = "": r = o.RC(vD): W "RC vD", r & " / " & DV(vD)
    r = "": r = o.RC(vC): W "RC vC", r & " / " & DV(vC)
    r = "": r = o.RC(vT): W "RC vT", r & " / " & DV(vT)
    r = "": r = o.RC(vO): W "RC vO", r & " / " & DV(vO)
    r = "": r = o.RC(vStr): W "RC vStr", r & " / " & DV(vStr)
    r = "": r = o.RC(vStr2): W "RC vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RC(vDec): W "RC vDec", r & " / " & DV(vDec)
    r = "": r = o.RC(vErr): W "RC vErr", r & " / " & DV(vErr)
    r = "": r = o.RC(7): W "RC 7", r
    r = "": r = o.RC(70000): W "RC 70000", r
    r = "": r = o.RC(2.5): W "RC 2.5", r
    r = "": r = o.RC("7"): W "RC ""7""", r
    r = "": r = o.RC(True): W "RC True", r
    r = "": r = o.RC(Null): W "RC Null", r
    r = "": r = o.RC((i)): W "RC (i)", r
    r = "": r = o.RC((s2)): W "RC (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VC(b): W "VC b", r & " / " & DV(b)
    r = "": r = o.VC(i): W "VC i", r & " / " & DV(i)
    r = "": r = o.VC(l): W "VC l", r & " / " & DV(l)
    r = "": r = o.VC(sg): W "VC sg", r & " / " & DV(sg)
    r = "": r = o.VC(d): W "VC d", r & " / " & DV(d)
    r = "": r = o.VC(cu): W "VC cu", r & " / " & DV(cu)
    r = "": r = o.VC(dt): W "VC dt", r & " / " & DV(dt)
    r = "": r = o.VC(bo): W "VC bo", r & " / " & DV(bo)
    r = "": r = o.VC(s): W "VC s", r & " / " & DV(s)
    r = "": r = o.VC(s2): W "VC s2", r & " / " & DV(s2)
    r = "": r = o.VC(vEmpty): W "VC vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VC(vNull): W "VC vNull", r & " / " & DV(vNull)
    r = "": r = o.VC(vB): W "VC vB", r & " / " & DV(vB)
    r = "": r = o.VC(vI): W "VC vI", r & " / " & DV(vI)
    r = "": r = o.VC(vL): W "VC vL", r & " / " & DV(vL)
    r = "": r = o.VC(vS): W "VC vS", r & " / " & DV(vS)
    r = "": r = o.VC(vD): W "VC vD", r & " / " & DV(vD)
    r = "": r = o.VC(vC): W "VC vC", r & " / " & DV(vC)
    r = "": r = o.VC(vT): W "VC vT", r & " / " & DV(vT)
    r = "": r = o.VC(vO): W "VC vO", r & " / " & DV(vO)
    r = "": r = o.VC(vStr): W "VC vStr", r & " / " & DV(vStr)
    r = "": r = o.VC(vStr2): W "VC vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VC(vDec): W "VC vDec", r & " / " & DV(vDec)
    r = "": r = o.VC(vErr): W "VC vErr", r & " / " & DV(vErr)
    r = "": r = o.VC(7): W "VC 7", r
    r = "": r = o.VC(70000): W "VC 70000", r
    r = "": r = o.VC(2.5): W "VC 2.5", r
    r = "": r = o.VC("7"): W "VC ""7""", r
    r = "": r = o.VC(True): W "VC True", r
    r = "": r = o.VC(Null): W "VC Null", r
    r = "": r = o.VC((i)): W "VC (i)", r
    r = "": r = o.VC((s2)): W "VC (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RT(b): W "RT b", r & " / " & DV(b)
    r = "": r = o.RT(i): W "RT i", r & " / " & DV(i)
    r = "": r = o.RT(l): W "RT l", r & " / " & DV(l)
    r = "": r = o.RT(sg): W "RT sg", r & " / " & DV(sg)
    r = "": r = o.RT(d): W "RT d", r & " / " & DV(d)
    r = "": r = o.RT(cu): W "RT cu", r & " / " & DV(cu)
    r = "": r = o.RT(dt): W "RT dt", r & " / " & DV(dt)
    r = "": r = o.RT(bo): W "RT bo", r & " / " & DV(bo)
    r = "": r = o.RT(s): W "RT s", r & " / " & DV(s)
    r = "": r = o.RT(s2): W "RT s2", r & " / " & DV(s2)
    r = "": r = o.RT(vEmpty): W "RT vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RT(vNull): W "RT vNull", r & " / " & DV(vNull)
    r = "": r = o.RT(vB): W "RT vB", r & " / " & DV(vB)
    r = "": r = o.RT(vI): W "RT vI", r & " / " & DV(vI)
    r = "": r = o.RT(vL): W "RT vL", r & " / " & DV(vL)
    r = "": r = o.RT(vS): W "RT vS", r & " / " & DV(vS)
    r = "": r = o.RT(vD): W "RT vD", r & " / " & DV(vD)
    r = "": r = o.RT(vC): W "RT vC", r & " / " & DV(vC)
    r = "": r = o.RT(vT): W "RT vT", r & " / " & DV(vT)
    r = "": r = o.RT(vO): W "RT vO", r & " / " & DV(vO)
    r = "": r = o.RT(vStr): W "RT vStr", r & " / " & DV(vStr)
    r = "": r = o.RT(vStr2): W "RT vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RT(vDec): W "RT vDec", r & " / " & DV(vDec)
    r = "": r = o.RT(vErr): W "RT vErr", r & " / " & DV(vErr)
    r = "": r = o.RT(7): W "RT 7", r
    r = "": r = o.RT(70000): W "RT 70000", r
    r = "": r = o.RT(2.5): W "RT 2.5", r
    r = "": r = o.RT("7"): W "RT ""7""", r
    r = "": r = o.RT(True): W "RT True", r
    r = "": r = o.RT(Null): W "RT Null", r
    r = "": r = o.RT((i)): W "RT (i)", r
    r = "": r = o.RT((s2)): W "RT (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VT(b): W "VT b", r & " / " & DV(b)
    r = "": r = o.VT(i): W "VT i", r & " / " & DV(i)
    r = "": r = o.VT(l): W "VT l", r & " / " & DV(l)
    r = "": r = o.VT(sg): W "VT sg", r & " / " & DV(sg)
    r = "": r = o.VT(d): W "VT d", r & " / " & DV(d)
    r = "": r = o.VT(cu): W "VT cu", r & " / " & DV(cu)
    r = "": r = o.VT(dt): W "VT dt", r & " / " & DV(dt)
    r = "": r = o.VT(bo): W "VT bo", r & " / " & DV(bo)
    r = "": r = o.VT(s): W "VT s", r & " / " & DV(s)
    r = "": r = o.VT(s2): W "VT s2", r & " / " & DV(s2)
    r = "": r = o.VT(vEmpty): W "VT vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VT(vNull): W "VT vNull", r & " / " & DV(vNull)
    r = "": r = o.VT(vB): W "VT vB", r & " / " & DV(vB)
    r = "": r = o.VT(vI): W "VT vI", r & " / " & DV(vI)
    r = "": r = o.VT(vL): W "VT vL", r & " / " & DV(vL)
    r = "": r = o.VT(vS): W "VT vS", r & " / " & DV(vS)
    r = "": r = o.VT(vD): W "VT vD", r & " / " & DV(vD)
    r = "": r = o.VT(vC): W "VT vC", r & " / " & DV(vC)
    r = "": r = o.VT(vT): W "VT vT", r & " / " & DV(vT)
    r = "": r = o.VT(vO): W "VT vO", r & " / " & DV(vO)
    r = "": r = o.VT(vStr): W "VT vStr", r & " / " & DV(vStr)
    r = "": r = o.VT(vStr2): W "VT vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VT(vDec): W "VT vDec", r & " / " & DV(vDec)
    r = "": r = o.VT(vErr): W "VT vErr", r & " / " & DV(vErr)
    r = "": r = o.VT(7): W "VT 7", r
    r = "": r = o.VT(70000): W "VT 70000", r
    r = "": r = o.VT(2.5): W "VT 2.5", r
    r = "": r = o.VT("7"): W "VT ""7""", r
    r = "": r = o.VT(True): W "VT True", r
    r = "": r = o.VT(Null): W "VT Null", r
    r = "": r = o.VT((i)): W "VT (i)", r
    r = "": r = o.VT((s2)): W "VT (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RO(b): W "RO b", r & " / " & DV(b)
    r = "": r = o.RO(i): W "RO i", r & " / " & DV(i)
    r = "": r = o.RO(l): W "RO l", r & " / " & DV(l)
    r = "": r = o.RO(sg): W "RO sg", r & " / " & DV(sg)
    r = "": r = o.RO(d): W "RO d", r & " / " & DV(d)
    r = "": r = o.RO(cu): W "RO cu", r & " / " & DV(cu)
    r = "": r = o.RO(dt): W "RO dt", r & " / " & DV(dt)
    r = "": r = o.RO(bo): W "RO bo", r & " / " & DV(bo)
    r = "": r = o.RO(s): W "RO s", r & " / " & DV(s)
    r = "": r = o.RO(s2): W "RO s2", r & " / " & DV(s2)
    r = "": r = o.RO(vEmpty): W "RO vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RO(vNull): W "RO vNull", r & " / " & DV(vNull)
    r = "": r = o.RO(vB): W "RO vB", r & " / " & DV(vB)
    r = "": r = o.RO(vI): W "RO vI", r & " / " & DV(vI)
    r = "": r = o.RO(vL): W "RO vL", r & " / " & DV(vL)
    r = "": r = o.RO(vS): W "RO vS", r & " / " & DV(vS)
    r = "": r = o.RO(vD): W "RO vD", r & " / " & DV(vD)
    r = "": r = o.RO(vC): W "RO vC", r & " / " & DV(vC)
    r = "": r = o.RO(vT): W "RO vT", r & " / " & DV(vT)
    r = "": r = o.RO(vO): W "RO vO", r & " / " & DV(vO)
    r = "": r = o.RO(vStr): W "RO vStr", r & " / " & DV(vStr)
    r = "": r = o.RO(vStr2): W "RO vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RO(vDec): W "RO vDec", r & " / " & DV(vDec)
    r = "": r = o.RO(vErr): W "RO vErr", r & " / " & DV(vErr)
    r = "": r = o.RO(7): W "RO 7", r
    r = "": r = o.RO(70000): W "RO 70000", r
    r = "": r = o.RO(2.5): W "RO 2.5", r
    r = "": r = o.RO("7"): W "RO ""7""", r
    r = "": r = o.RO(True): W "RO True", r
    r = "": r = o.RO(Null): W "RO Null", r
    r = "": r = o.RO((i)): W "RO (i)", r
    r = "": r = o.RO((s2)): W "RO (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VO(b): W "VO b", r & " / " & DV(b)
    r = "": r = o.VO(i): W "VO i", r & " / " & DV(i)
    r = "": r = o.VO(l): W "VO l", r & " / " & DV(l)
    r = "": r = o.VO(sg): W "VO sg", r & " / " & DV(sg)
    r = "": r = o.VO(d): W "VO d", r & " / " & DV(d)
    r = "": r = o.VO(cu): W "VO cu", r & " / " & DV(cu)
    r = "": r = o.VO(dt): W "VO dt", r & " / " & DV(dt)
    r = "": r = o.VO(bo): W "VO bo", r & " / " & DV(bo)
    r = "": r = o.VO(s): W "VO s", r & " / " & DV(s)
    r = "": r = o.VO(s2): W "VO s2", r & " / " & DV(s2)
    r = "": r = o.VO(vEmpty): W "VO vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VO(vNull): W "VO vNull", r & " / " & DV(vNull)
    r = "": r = o.VO(vB): W "VO vB", r & " / " & DV(vB)
    r = "": r = o.VO(vI): W "VO vI", r & " / " & DV(vI)
    r = "": r = o.VO(vL): W "VO vL", r & " / " & DV(vL)
    r = "": r = o.VO(vS): W "VO vS", r & " / " & DV(vS)
    r = "": r = o.VO(vD): W "VO vD", r & " / " & DV(vD)
    r = "": r = o.VO(vC): W "VO vC", r & " / " & DV(vC)
    r = "": r = o.VO(vT): W "VO vT", r & " / " & DV(vT)
    r = "": r = o.VO(vO): W "VO vO", r & " / " & DV(vO)
    r = "": r = o.VO(vStr): W "VO vStr", r & " / " & DV(vStr)
    r = "": r = o.VO(vStr2): W "VO vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VO(vDec): W "VO vDec", r & " / " & DV(vDec)
    r = "": r = o.VO(vErr): W "VO vErr", r & " / " & DV(vErr)
    r = "": r = o.VO(7): W "VO 7", r
    r = "": r = o.VO(70000): W "VO 70000", r
    r = "": r = o.VO(2.5): W "VO 2.5", r
    r = "": r = o.VO("7"): W "VO ""7""", r
    r = "": r = o.VO(True): W "VO True", r
    r = "": r = o.VO(Null): W "VO Null", r
    r = "": r = o.VO((i)): W "VO (i)", r
    r = "": r = o.VO((s2)): W "VO (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RStr(b): W "RStr b", r & " / " & DV(b)
    r = "": r = o.RStr(i): W "RStr i", r & " / " & DV(i)
    r = "": r = o.RStr(l): W "RStr l", r & " / " & DV(l)
    r = "": r = o.RStr(sg): W "RStr sg", r & " / " & DV(sg)
    r = "": r = o.RStr(d): W "RStr d", r & " / " & DV(d)
    r = "": r = o.RStr(cu): W "RStr cu", r & " / " & DV(cu)
    r = "": r = o.RStr(dt): W "RStr dt", r & " / " & DV(dt)
    r = "": r = o.RStr(bo): W "RStr bo", r & " / " & DV(bo)
    r = "": r = o.RStr(s): W "RStr s", r & " / " & DV(s)
    r = "": r = o.RStr(s2): W "RStr s2", r & " / " & DV(s2)
    r = "": r = o.RStr(vEmpty): W "RStr vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RStr(vNull): W "RStr vNull", r & " / " & DV(vNull)
    r = "": r = o.RStr(vB): W "RStr vB", r & " / " & DV(vB)
    r = "": r = o.RStr(vI): W "RStr vI", r & " / " & DV(vI)
    r = "": r = o.RStr(vL): W "RStr vL", r & " / " & DV(vL)
    r = "": r = o.RStr(vS): W "RStr vS", r & " / " & DV(vS)
    r = "": r = o.RStr(vD): W "RStr vD", r & " / " & DV(vD)
    r = "": r = o.RStr(vC): W "RStr vC", r & " / " & DV(vC)
    r = "": r = o.RStr(vT): W "RStr vT", r & " / " & DV(vT)
    r = "": r = o.RStr(vO): W "RStr vO", r & " / " & DV(vO)
    r = "": r = o.RStr(vStr): W "RStr vStr", r & " / " & DV(vStr)
    r = "": r = o.RStr(vStr2): W "RStr vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RStr(vDec): W "RStr vDec", r & " / " & DV(vDec)
    r = "": r = o.RStr(vErr): W "RStr vErr", r & " / " & DV(vErr)
    r = "": r = o.RStr(7): W "RStr 7", r
    r = "": r = o.RStr(70000): W "RStr 70000", r
    r = "": r = o.RStr(2.5): W "RStr 2.5", r
    r = "": r = o.RStr("7"): W "RStr ""7""", r
    r = "": r = o.RStr(True): W "RStr True", r
    r = "": r = o.RStr(Null): W "RStr Null", r
    r = "": r = o.RStr((i)): W "RStr (i)", r
    r = "": r = o.RStr((s2)): W "RStr (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VStr(b): W "VStr b", r & " / " & DV(b)
    r = "": r = o.VStr(i): W "VStr i", r & " / " & DV(i)
    r = "": r = o.VStr(l): W "VStr l", r & " / " & DV(l)
    r = "": r = o.VStr(sg): W "VStr sg", r & " / " & DV(sg)
    r = "": r = o.VStr(d): W "VStr d", r & " / " & DV(d)
    r = "": r = o.VStr(cu): W "VStr cu", r & " / " & DV(cu)
    r = "": r = o.VStr(dt): W "VStr dt", r & " / " & DV(dt)
    r = "": r = o.VStr(bo): W "VStr bo", r & " / " & DV(bo)
    r = "": r = o.VStr(s): W "VStr s", r & " / " & DV(s)
    r = "": r = o.VStr(s2): W "VStr s2", r & " / " & DV(s2)
    r = "": r = o.VStr(vEmpty): W "VStr vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VStr(vNull): W "VStr vNull", r & " / " & DV(vNull)
    r = "": r = o.VStr(vB): W "VStr vB", r & " / " & DV(vB)
    r = "": r = o.VStr(vI): W "VStr vI", r & " / " & DV(vI)
    r = "": r = o.VStr(vL): W "VStr vL", r & " / " & DV(vL)
    r = "": r = o.VStr(vS): W "VStr vS", r & " / " & DV(vS)
    r = "": r = o.VStr(vD): W "VStr vD", r & " / " & DV(vD)
    r = "": r = o.VStr(vC): W "VStr vC", r & " / " & DV(vC)
    r = "": r = o.VStr(vT): W "VStr vT", r & " / " & DV(vT)
    r = "": r = o.VStr(vO): W "VStr vO", r & " / " & DV(vO)
    r = "": r = o.VStr(vStr): W "VStr vStr", r & " / " & DV(vStr)
    r = "": r = o.VStr(vStr2): W "VStr vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VStr(vDec): W "VStr vDec", r & " / " & DV(vDec)
    r = "": r = o.VStr(vErr): W "VStr vErr", r & " / " & DV(vErr)
    r = "": r = o.VStr(7): W "VStr 7", r
    r = "": r = o.VStr(70000): W "VStr 70000", r
    r = "": r = o.VStr(2.5): W "VStr 2.5", r
    r = "": r = o.VStr("7"): W "VStr ""7""", r
    r = "": r = o.VStr(True): W "VStr True", r
    r = "": r = o.VStr(Null): W "VStr Null", r
    r = "": r = o.VStr((i)): W "VStr (i)", r
    r = "": r = o.VStr((s2)): W "VStr (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.RV(b): W "RV b", r & " / " & DV(b)
    r = "": r = o.RV(i): W "RV i", r & " / " & DV(i)
    r = "": r = o.RV(l): W "RV l", r & " / " & DV(l)
    r = "": r = o.RV(sg): W "RV sg", r & " / " & DV(sg)
    r = "": r = o.RV(d): W "RV d", r & " / " & DV(d)
    r = "": r = o.RV(cu): W "RV cu", r & " / " & DV(cu)
    r = "": r = o.RV(dt): W "RV dt", r & " / " & DV(dt)
    r = "": r = o.RV(bo): W "RV bo", r & " / " & DV(bo)
    r = "": r = o.RV(s): W "RV s", r & " / " & DV(s)
    r = "": r = o.RV(s2): W "RV s2", r & " / " & DV(s2)
    r = "": r = o.RV(vEmpty): W "RV vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.RV(vNull): W "RV vNull", r & " / " & DV(vNull)
    r = "": r = o.RV(vB): W "RV vB", r & " / " & DV(vB)
    r = "": r = o.RV(vI): W "RV vI", r & " / " & DV(vI)
    r = "": r = o.RV(vL): W "RV vL", r & " / " & DV(vL)
    r = "": r = o.RV(vS): W "RV vS", r & " / " & DV(vS)
    r = "": r = o.RV(vD): W "RV vD", r & " / " & DV(vD)
    r = "": r = o.RV(vC): W "RV vC", r & " / " & DV(vC)
    r = "": r = o.RV(vT): W "RV vT", r & " / " & DV(vT)
    r = "": r = o.RV(vO): W "RV vO", r & " / " & DV(vO)
    r = "": r = o.RV(vStr): W "RV vStr", r & " / " & DV(vStr)
    r = "": r = o.RV(vStr2): W "RV vStr2", r & " / " & DV(vStr2)
    r = "": r = o.RV(vDec): W "RV vDec", r & " / " & DV(vDec)
    r = "": r = o.RV(vErr): W "RV vErr", r & " / " & DV(vErr)
    r = "": r = o.RV(7): W "RV 7", r
    r = "": r = o.RV(70000): W "RV 70000", r
    r = "": r = o.RV(2.5): W "RV 2.5", r
    r = "": r = o.RV("7"): W "RV ""7""", r
    r = "": r = o.RV(True): W "RV True", r
    r = "": r = o.RV(Null): W "RV Null", r
    r = "": r = o.RV((i)): W "RV (i)", r
    r = "": r = o.RV((s2)): W "RV (s2)", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    r = "": r = o.VV(b): W "VV b", r & " / " & DV(b)
    r = "": r = o.VV(i): W "VV i", r & " / " & DV(i)
    r = "": r = o.VV(l): W "VV l", r & " / " & DV(l)
    r = "": r = o.VV(sg): W "VV sg", r & " / " & DV(sg)
    r = "": r = o.VV(d): W "VV d", r & " / " & DV(d)
    r = "": r = o.VV(cu): W "VV cu", r & " / " & DV(cu)
    r = "": r = o.VV(dt): W "VV dt", r & " / " & DV(dt)
    r = "": r = o.VV(bo): W "VV bo", r & " / " & DV(bo)
    r = "": r = o.VV(s): W "VV s", r & " / " & DV(s)
    r = "": r = o.VV(s2): W "VV s2", r & " / " & DV(s2)
    r = "": r = o.VV(vEmpty): W "VV vEmpty", r & " / " & DV(vEmpty)
    r = "": r = o.VV(vNull): W "VV vNull", r & " / " & DV(vNull)
    r = "": r = o.VV(vB): W "VV vB", r & " / " & DV(vB)
    r = "": r = o.VV(vI): W "VV vI", r & " / " & DV(vI)
    r = "": r = o.VV(vL): W "VV vL", r & " / " & DV(vL)
    r = "": r = o.VV(vS): W "VV vS", r & " / " & DV(vS)
    r = "": r = o.VV(vD): W "VV vD", r & " / " & DV(vD)
    r = "": r = o.VV(vC): W "VV vC", r & " / " & DV(vC)
    r = "": r = o.VV(vT): W "VV vT", r & " / " & DV(vT)
    r = "": r = o.VV(vO): W "VV vO", r & " / " & DV(vO)
    r = "": r = o.VV(vStr): W "VV vStr", r & " / " & DV(vStr)
    r = "": r = o.VV(vStr2): W "VV vStr2", r & " / " & DV(vStr2)
    r = "": r = o.VV(vDec): W "VV vDec", r & " / " & DV(vDec)
    r = "": r = o.VV(vErr): W "VV vErr", r & " / " & DV(vErr)
    r = "": r = o.VV(7): W "VV 7", r
    r = "": r = o.VV(70000): W "VV 70000", r
    r = "": r = o.VV(2.5): W "VV 2.5", r
    r = "": r = o.VV("7"): W "VV ""7""", r
    r = "": r = o.VV(True): W "VV True", r
    r = "": r = o.VV(Null): W "VV Null", r
    r = "": r = o.VV((i)): W "VV (i)", r
    r = "": r = o.VV((s2)): W "VV (s2)", r
    Set oSelf = o: Set cSelf = o: Set vSelf = o: Set col = New Collection: Set vCol = col
    r = "": r = o.RObj(oNothing): W "RObj oNothing", r
    r = "": r = o.RObj(oSelf): W "RObj oSelf", r
    r = "": r = o.RObj(cSelf): W "RObj cSelf", r
    r = "": r = o.RObj(vSelf): W "RObj vSelf", r
    r = "": r = o.RObj(col): W "RObj col", r
    r = "": r = o.RObj(vCol): W "RObj vCol", r
    r = "": r = o.RObj(i): W "RObj i", r
    r = "": r = o.RObj(vEmpty): W "RObj vEmpty", r
    r = "": r = o.RObj(Nothing): W "RObj Nothing", r
    r = "": r = o.RObj((oSelf)): W "RObj (oSelf)", r
    r = "": r = o.RCls(oNothing): W "RCls oNothing", r
    r = "": r = o.RCls(oSelf): W "RCls oSelf", r
    r = "": r = o.RCls(cSelf): W "RCls cSelf", r
    r = "": r = o.RCls(vSelf): W "RCls vSelf", r
    r = "": r = o.RCls(col): W "RCls col", r
    r = "": r = o.RCls(vCol): W "RCls vCol", r
    r = "": r = o.RCls(i): W "RCls i", r
    r = "": r = o.RCls(vEmpty): W "RCls vEmpty", r
    r = "": r = o.RCls(Nothing): W "RCls Nothing", r
    r = "": r = o.RCls((oSelf)): W "RCls (oSelf)", r
    r = "": r = o.VObj(oNothing): W "VObj oNothing", r
    r = "": r = o.VObj(oSelf): W "VObj oSelf", r
    r = "": r = o.VObj(cSelf): W "VObj cSelf", r
    r = "": r = o.VObj(vSelf): W "VObj vSelf", r
    r = "": r = o.VObj(col): W "VObj col", r
    r = "": r = o.VObj(vCol): W "VObj vCol", r
    r = "": r = o.VObj(i): W "VObj i", r
    r = "": r = o.VObj(vEmpty): W "VObj vEmpty", r
    r = "": r = o.VObj(Nothing): W "VObj Nothing", r
    r = "": r = o.VObj((oSelf)): W "VObj (oSelf)", r
    r = "": r = o.VCls(oNothing): W "VCls oNothing", r
    r = "": r = o.VCls(oSelf): W "VCls oSelf", r
    r = "": r = o.VCls(cSelf): W "VCls cSelf", r
    r = "": r = o.VCls(vSelf): W "VCls vSelf", r
    r = "": r = o.VCls(col): W "VCls col", r
    r = "": r = o.VCls(vCol): W "VCls vCol", r
    r = "": r = o.VCls(i): W "VCls i", r
    r = "": r = o.VCls(vEmpty): W "VCls vEmpty", r
    r = "": r = o.VCls(Nothing): W "VCls Nothing", r
    r = "": r = o.VCls((oSelf)): W "VCls (oSelf)", r
    ReDim la(2): ReDim ia(3): vla = la
    r = "": r = o.RArr(la): W "RArr la", r
    r = "": r = o.RArr(ia): W "RArr ia", r
    r = "": r = o.RArr(vla): W "RArr vla", r
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    o.SetI i: W "SetI i", DV(i)
    o.SetI l: W "SetI l", DV(l)
    o.SetI vI: W "SetI vI", DV(vI)
    o.SetI vL: W "SetI vL", DV(vL)
    o.SetI vStr: W "SetI vStr", DV(vStr)
    o.SetI vEmpty: W "SetI vEmpty", DV(vEmpty)
    o.SetI d: W "SetI d", DV(d)
    b = 7: i = 7: l = 7: sg = 1.5: d = 2.5: cu = 3.5: dt = #1/2/2026#: bo = True: s = "7": s2 = "abc"
    vEmpty = Empty: vNull = Null: vB = CByte(7): vI = CInt(7): vL = CLng(7): vS = CSng(1.5): vD = CDbl(2.5)
    vC = CCur(3.5): vT = #1/2/2026#: vO = True: vStr = "7": vStr2 = "abc": vDec = CDec(7): vErr = CVErr(5)
    o.SetV i: W "SetV i", DV(i)
    o.SetV l: W "SetV l", DV(l)
    o.SetV s: W "SetV s", DV(s)
    o.SetV vI: W "SetV vI", DV(vI)
    o.SetV vEmpty: W "SetV vEmpty", DV(vEmpty)
    o.SetV d: W "SetV d", DV(d)
End Sub
