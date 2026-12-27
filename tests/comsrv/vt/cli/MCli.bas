Attribute VB_Name = "MCli"
Option Explicit

Sub Main()
    On Error Resume Next
    Dim f As Integer, x As Variant
    f = FreeFile
    Open App.Path & "\out-vt.txt" For Output As #f
    Dim oK00 As K00
    Set oK00 = New K00
    Err.Clear: x = ""
    x = oK00.A
    Print #f, "K00.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK00.Z
    Print #f, "K00.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK01 As K01
    Set oK01 = New K01
    Err.Clear: x = ""
    x = oK01.A
    Print #f, "K01.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK01.Z
    Print #f, "K01.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK02 As K02
    Set oK02 = New K02
    Err.Clear: x = ""
    x = oK02.A
    Print #f, "K02.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK02.Z
    Print #f, "K02.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK03 As K03
    Set oK03 = New K03
    Err.Clear: x = ""
    x = oK03.A
    Print #f, "K03.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK03.Z
    Print #f, "K03.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK04 As K04
    Set oK04 = New K04
    Err.Clear: x = ""
    x = oK04.A
    Print #f, "K04.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK04.Z
    Print #f, "K04.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK05 As K05
    Set oK05 = New K05
    Err.Clear: x = ""
    x = oK05.A
    Print #f, "K05.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK05.Z
    Print #f, "K05.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK06 As K06
    Set oK06 = New K06
    Err.Clear: x = ""
    x = oK06.A
    Print #f, "K06.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK06.Z
    Print #f, "K06.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK07 As K07
    Set oK07 = New K07
    Err.Clear: x = ""
    x = oK07.A
    Print #f, "K07.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK07.Z
    Print #f, "K07.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK08 As K08
    Set oK08 = New K08
    Err.Clear: x = ""
    x = oK08.A
    Print #f, "K08.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK08.Z
    Print #f, "K08.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK09 As K09
    Set oK09 = New K09
    Err.Clear: x = ""
    x = oK09.A
    Print #f, "K09.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK09.Z
    Print #f, "K09.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK10 As K10
    Set oK10 = New K10
    Err.Clear: x = ""
    x = oK10.A
    Print #f, "K10.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK10.Z
    Print #f, "K10.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK11 As K11
    Set oK11 = New K11
    Err.Clear: x = ""
    x = oK11.A
    Print #f, "K11.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK11.Z
    Print #f, "K11.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK12 As K12
    Set oK12 = New K12
    Err.Clear: x = ""
    x = oK12.A
    Print #f, "K12.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK12.Z
    Print #f, "K12.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK13 As K13
    Set oK13 = New K13
    Err.Clear: x = ""
    x = oK13.A
    Print #f, "K13.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK13.Z
    Print #f, "K13.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK15 As K15
    Set oK15 = New K15
    Err.Clear: x = ""
    x = oK15.A
    Print #f, "K15.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK15.Z
    Print #f, "K15.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK16 As K16
    Set oK16 = New K16
    Err.Clear: x = ""
    x = oK16.A
    Print #f, "K16.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK16.Z
    Print #f, "K16.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK18 As K18
    Set oK18 = New K18
    Err.Clear: x = ""
    x = oK18.A
    Print #f, "K18.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK18.Z
    Print #f, "K18.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK19 As K19
    Set oK19 = New K19
    Err.Clear: x = ""
    x = oK19.A
    Print #f, "K19.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK19.Z
    Print #f, "K19.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK21 As K21
    Set oK21 = New K21
    Err.Clear: x = ""
    x = oK21.A
    Print #f, "K21.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK21.Z
    Print #f, "K21.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK22 As K22
    Set oK22 = New K22
    Err.Clear: x = ""
    x = oK22.A
    Print #f, "K22.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK22.Z
    Print #f, "K22.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK23 As K23
    Set oK23 = New K23
    Err.Clear: x = ""
    x = oK23.A
    Print #f, "K23.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK23.Z
    Print #f, "K23.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oKF As KF
    Set oKF = New KF
    Dim oK14 As K14
    Set oK14 = oKF.N14
    Err.Clear: x = ""
    x = oK14.A
    Print #f, "K14.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK14.Z
    Print #f, "K14.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oK17 As K17
    Set oK17 = oKF.N17
    Err.Clear: x = ""
    x = oK17.A
    Print #f, "K17.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK17.Z
    Print #f, "K17.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim i1K01 As I1
    Set i1K01 = oK01
    Err.Clear: x = ""
    x = i1K01.M1
    Print #f, "K01.I1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim i1K02 As I1
    Set i1K02 = oK02
    Err.Clear: x = ""
    x = i1K02.M1
    Print #f, "K02.I1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim i1K03 As I1
    Set i1K03 = oK03
    Err.Clear: x = ""
    x = i1K03.M1
    Print #f, "K03.I1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim i1K16 As I1
    Set i1K16 = oK16
    Err.Clear: x = ""
    x = i1K16.M1
    Print #f, "K16.I1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim i1K17 As I1
    Set i1K17 = oK17
    Err.Clear: x = ""
    x = i1K17.M1
    Print #f, "K17.I1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim i1K19 As I1
    Set i1K19 = oK19
    Err.Clear: x = ""
    x = i1K19.M1
    Print #f, "K19.I1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim i1K23 As I1
    Set i1K23 = oK23
    Err.Clear: x = ""
    x = i1K23.M1
    Print #f, "K23.I1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim i3K02 As I3
    Set i3K02 = oK02
    Err.Clear: x = ""
    x = i3K02.M1
    Print #f, "K02.I3.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = i3K02.M2
    Print #f, "K02.I3.M2=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = i3K02.M3
    Print #f, "K02.I3.M3=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim i3K03 As I3
    Set i3K03 = oK03
    Err.Clear: x = ""
    x = i3K03.M1
    Print #f, "K03.I3.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = i3K03.M2
    Print #f, "K03.I3.M2=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = i3K03.M3
    Print #f, "K03.I3.M3=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim ipK05 As IP
    Set ipK05 = oK05
    Err.Clear: x = ""
    ipK05.N = "nn"
    x = ipK05.N
    Print #f, "K05.IP.N=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = ipK05.Q
    Print #f, "K05.IP.Q=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim ikK21 As K00
    Set ikK21 = oK21
    Err.Clear: x = ""
    x = ikK21.A
    Print #f, "K21.K00.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = ikK21.Z
    Print #f, "K21.K00.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim ixK22 As IX
    Set ixK22 = oK22
    Err.Clear: x = ""
    x = ixK22.MX
    Print #f, "K22.IX.MX=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim ixIX1 As I1
    Set ixIX1 = ixK22
    Err.Clear: x = ""
    x = ixIX1.M1
    Print #f, "K22.I1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oK09.L = 42
    x = oK09.L
    Print #f, "K09.L=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oK09.S = "ss"
    x = oK09.S
    Print #f, "K09.S=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oK09.V = 2.5
    x = oK09.V
    Print #f, "K09.V=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    Set oK09.O = oK00
    x = TypeName(oK09.O)
    Print #f, "K09.O=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    Set oK09.C = New Collection: oK09.C.Add 1: oK09.C.Add 2
    x = oK09.C.Count
    Print #f, "K09.C=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    Set oK09.K = oK00
    x = oK09.K.Z
    Print #f, "K09.K=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oK09.D = DateSerial(2001, 2, 3)
    x = Year(oK09.D)
    Print #f, "K09.D=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oK12.P = "pp"
    x = oK12.P
    Print #f, "K12.P=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    Set oK12.Q = oK00
    x = TypeName(oK12.Q)
    Print #f, "K12.Q=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oK12.R = 7
    x = oK12.R
    Print #f, "K12.R=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK13.Op
    Print #f, "K13.Op=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK13.Op(9, 1)
    Print #f, "K13.Op2=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oK13.PA(1, 2, 3)
    Print #f, "K13.PA=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oK23.N = 23
    x = oK23.N
    Print #f, "K23.N=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oB02 As B02
    Set oB02 = New B02
    Err.Clear: x = ""
    x = oB02.A
    Print #f, "B02.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oB02.Z
    Print #f, "B02.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oB03 As B03
    Set oB03 = New B03
    Err.Clear: x = ""
    x = oB03.A
    Print #f, "B03.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oB03.Z
    Print #f, "B03.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oB04 As B04
    Set oB04 = New B04
    Err.Clear: x = ""
    x = oB04.A
    Print #f, "B04.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oB04.Z
    Print #f, "B04.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oB05 As B05
    Set oB05 = New B05
    Err.Clear: x = ""
    x = oB05.A
    Print #f, "B05.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oB05.Z
    Print #f, "B05.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oB07 As B07
    Set oB07 = New B07
    Err.Clear: x = ""
    x = oB07.A
    Print #f, "B07.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oB07.Z
    Print #f, "B07.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oB08 As B08
    Set oB08 = New B08
    Err.Clear: x = ""
    x = oB08.A
    Print #f, "B08.A=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oB08.Z
    Print #f, "B08.Z=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim oB06 As B06
    Set oB06 = New B06
    Err.Clear: x = ""
    x = oB03.P
    Print #f, "B03.P=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oB04.N = 4
    x = oB04.N
    Print #f, "B04.N=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    Set oB04.O = oK00
    x = TypeName(oB04.O)
    Print #f, "B04.O=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oB05.C.Add 5
    x = oB05.C.Count
    Print #f, "B05.C=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    Set oB05.F = New StdFont: oB05.F.Name = "Arial"
    x = oB05.F.Name
    Print #f, "B05.F=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    Set oB05.G = oB03
    x = oB05.G.M1
    Print #f, "B05.G=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oB05.W = "ww"
    x = oB05.W
    Print #f, "B05.W=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oB06.N = 6
    x = oB06.N
    Print #f, "B06.N=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oB06.S = "s6"
    x = oB06.S
    Print #f, "B06.S=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oB07.P = "p7"
    x = oB07.P
    Print #f, "B07.P=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oB07.Q = "q7"
    x = oB07.P
    Print #f, "B07.Q=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oB07.B
    Print #f, "B07.B=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    oB08.E = 8
    x = oB08.E
    Print #f, "B08.E=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = oB08.P
    Print #f, "B08.P=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim jJ1B02 As J1
    Set jJ1B02 = oB02
    Err.Clear: x = ""
    x = jJ1B02.M1
    Print #f, "B02.J1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim jJ3B02 As J3
    Set jJ3B02 = oB02
    Err.Clear: x = ""
    x = jJ3B02.M1
    Print #f, "B02.J3.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = jJ3B02.M2
    Print #f, "B02.J3.M2=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = jJ3B02.M3
    Print #f, "B02.J3.M3=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim jJ1B03 As J1
    Set jJ1B03 = oB03
    Err.Clear: x = ""
    x = jJ1B03.M1
    Print #f, "B03.J1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim jJ1B04 As J1
    Set jJ1B04 = oB04
    Err.Clear: x = ""
    x = jJ1B04.M1
    Print #f, "B04.J1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim jJ3B06 As J3
    Set jJ3B06 = oB06
    Err.Clear: x = ""
    x = jJ3B06.M1
    Print #f, "B06.J3.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = jJ3B06.M2
    Print #f, "B06.J3.M2=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Err.Clear: x = ""
    x = jJ3B06.M3
    Print #f, "B06.J3.M3=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Dim jJ1B08 As J1
    Set jJ1B08 = oB08
    Err.Clear: x = ""
    x = jJ1B08.M1
    Print #f, "B08.J1.M1=" & x & IIf(Err.Number <> 0, " ERR " & Err.Number, "")
    Close #f
End Sub
