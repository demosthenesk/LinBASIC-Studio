Attribute VB_Name = "ModMain"
Option Explicit
' Phase 15.2 oracle: late binding of COM objects (RegExp, MSXML, ScriptControl), our objects inside COM
' (AddObject: the CCW), errors, arrays, For Each, and the events of COM objects (Watch.cls)
Sub Main()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error GoTo bad
    Dim re As Object, m As Object
    Set re = CreateObject("VBScript.RegExp")
    re.Pattern = "(\d+)-(\d+)"
    re.Global = True
    Print #f, "re", TypeName(re), re.Test("a 12-34 b 5-6")
    For Each m In re.Execute("a 12-34 b 5-6")
        Print #f, "m", m.Value, m.FirstIndex, m.Length, m.SubMatches(0), m.SubMatches.Count
    Next
    Print #f, "replace", re.Replace("a 12-34 b 5-6", "$2:$1")
    Dim x As Object, e As Object, b() As Byte, n As Object
    Set x = CreateObject("MSXML2.DOMDocument")
    x.async = False
    Print #f, "xml", x.loadXML("<a><b k='1'>hi</b><b k='2'>yo</b></a>")
    Print #f, "nodes", x.documentElement.childNodes.length, x.selectSingleNode("//b[@k='2']").Text, x.documentElement.childNodes(0).Text
    For Each n In x.getElementsByTagName("b")
        Print #f, "b", n.getAttribute("k"), n.nodeName
    Next
    Set e = x.createElement("bin")
    e.dataType = "bin.base64"
    b = StrConv("Hello", vbFromUnicode)
    e.nodeTypedValue = b
    Print #f, "bin", e.Text, TypeName(e.nodeTypedValue), StrConv(e.nodeTypedValue, vbUnicode)
    On Error Resume Next
    x.NoSuchMethod
    Print #f, "err1", Err.Number, Err.Description
    Err.Clear
    Dim q As Object
    Set q = CreateObject("No.Such.Class")
    Print #f, "err2", Err.Number, Err.Description
    Err.Clear
    Print #f, "parse", x.loadXML("<a><b>"), x.parseError.errorCode <> 0
    Err.Clear
    re.Pattern = "("
    Print #f, "err3", re.Test("x"), Err.Number
    Err.Clear
    On Error GoTo bad
    Dim sc As Object, h As New Host
    Set sc = CreateObject("MSScriptControl.ScriptControl")
    sc.Language = "VBScript"
    h.Name = "vb"
    sc.AddObject "host", h
    sc.ExecuteStatement "host.Name = host.Name & ""+script"""
    Print #f, "sc", h.Name, sc.Eval("host.Hello(""a"", 2)"), sc.Eval("1 + 2")
    sc.ExecuteStatement "Dim z: z = 5: host.Bump z: host.Name = CStr(z)"
    Print #f, "byref", h.Name
    sc.AddCode "Function Twice(o): Twice = o.Hello(""t"", 1) & ""|"" & o.Hello(""u"", 1): End Function"
    Print #f, "run", sc.Run("Twice", h)
    Print #f, "same", sc.Eval("host") Is h
    On Error Resume Next
    sc.ExecuteStatement "host.Fail 7"
    Print #f, "err4", Err.Number, Err.Description
    Err.Clear
    On Error GoTo bad
    Dim w As New Watch
    w.Go
    Print #f, "events", w.Log
    Close #f
    Exit Sub
bad:
    Print #f, "bad", Err.Number, Err.Description
    Close #f
End Sub
