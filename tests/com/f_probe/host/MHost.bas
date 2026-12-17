Attribute VB_Name = "MHost"
Option Explicit
' components loaded by ProgID / CLSID: late binding, an interface of another library (Implements), New, an error,
' Controls.Add of a control of an OCX (LinBASIC Studio: components from folders without registration, tests/com/f_probe; VB6 oracle VB-TESTS/DEV-PROBE)
Private Function Late() As String
    On Error GoTo E
    Dim o As Object
    Set o = CreateObject("LbProbeA.CThing")
    Late = TypeName(o) & " " & o.Version & " | " & o.Hello("x") & " | " & o.Where
    Exit Function
E:  Late = "err " & Err.Number
End Function
Private Function Iface() As String
    On Error GoTo E
    Dim g As LbProbeIf.IGreeter
    Set g = CreateObject("LbProbeA.CThing")
    Iface = g.Greet("y")
    Exit Function
E:  Iface = "err " & Err.Number
End Function
Private Function NewOne() As String
    On Error GoTo E
    Dim t As LbProbeA.CThing, g As LbProbeIf.IGreeter
    Set t = New LbProbeA.CThing
    Set g = t
    NewOne = t.Version & " " & (TypeOf t Is LbProbeIf.IGreeter) & " " & g.Greet("z")
    Exit Function
E:  NewOne = "err " & Err.Number
End Function
Private Function Missing() As String
    On Error GoTo E
    Dim o As Object
    Set o = CreateObject("LbProbeA.Nope")
    Missing = "made " & TypeName(o)
    Exit Function
E:  Missing = "err " & Err.Number
End Function
Sub Main()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Print #f, "late: " & Late()
    Print #f, "iface: " & Iface()
    Print #f, "new: " & NewOne()
    Print #f, "missing: " & Missing()
    Load FHost
    Print #f, "ctl: " & FHost.AddCtl()
    Unload FHost
    Close #f
End Sub
