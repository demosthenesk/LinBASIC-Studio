Attribute VB_Name = "ModMain"
Option Explicit
' c_hrerr: what the error of a COM server becomes in Err - an HRESULT, DISP_E_EXCEPTION with its EXCEPINFO (scode,
' wCode, texts or none, a deferred fill-in), IErrorInfo - as VB6 makes it (Win7-32, VB-TESTS/DEV-COM438/c_hrerr).
' The server is LbDispErr.Probe (probe\lbdisperr.c, registered by probe\reg.bat), then MSXML and the Script Control.
Private f As Integer
Private o As Object

Private Sub Out(ByVal s As String)                    ' (each line on the disk at once)
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function Clean(ByVal s As String) As String
    s = Replace(s, vbCr, "<CR>")
    s = Replace(s, vbLf, "<LF>")
    Clean = s
End Function

Private Sub ShowErr(ByVal lbl As String)
    Out lbl & ": " & Err.Number & " [" & Clean(Err.Description) & "] src [" & Err.Source & "] help [" & _
        Err.HelpFile & "] " & Err.HelpContext
    Err.Clear
End Sub

Private Sub T(ByVal lbl As String, ByVal kind As Long, ByVal code As Long, ByVal d As Variant, ByVal s As Variant, _
              ByVal h As Variant, ByVal c As Long)
    On Error Resume Next
    o.Fail kind, code, d, s, h, c
    ShowErr lbl
End Sub

' a member of the probe by its DISPID: Fail (1) or Fail2 (2)
Private Sub TM(ByVal lbl As String, ByVal mem As Long, ByVal kind As Long, ByVal code As Long, ByVal d As Variant, _
               ByVal s As Variant)
    On Error Resume Next
    If mem = 1 Then o.Fail kind, code, d, s, Null, 0 Else o.Fail2 kind, code, d, s, Null, 0
    ShowErr lbl
End Sub

Private Sub CB(ByVal lbl As String, ByVal kind As Long, ByVal code As Long, ByVal d As Variant, ByVal s As Variant)
    Dim x As Variant
    On Error Resume Next
    x = CallByName(o, "Fail", VbMethod, kind, code, d, s, Null, 0)
    ShowErr lbl
End Sub

Private Sub EachErr()
    Dim x As Variant
    On Error GoTo bad
    For Each x In o
    Next
    Exit Sub
bad:
    ShowErr "for each"
End Sub

' the HRESULTs from first to last VB6 gives another number for (a plain HRESULT from Invoke, no text)
Private Sub Scan(ByVal first As Long, ByVal last As Long)
    Dim h As Long, n As Long
    On Error Resume Next
    For h = first To last
        Err.Clear
        o.Fail 0, h, Null, Null, Null, 0
        n = Err.Number
        If n <> h Then Out "scan " & Hex$(h) & ": " & n & " [" & Clean(Err.Description) & "] " & Err.HelpContext
    Next
    Err.Clear
End Sub

Sub Main()
    Dim codes As Variant, i As Long, k As String, x As Variant, v As Variant
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Close #f
    On Error Resume Next
    Set o = CreateObject("LbDispErr.Probe")
    ShowErr "create"
    If o Is Nothing Then Exit Sub
    On Error GoTo 0
    codes = Array(&H80020006, &H80020003, &H80020005, &H8002000F, &H8002000E, &H8002000A, &H80020012, &H8002000B, _
                  &H80020008, &H80020011, &H8002000D, &H80020007, &H80020004, &H80020009, &H80020001, &H8002000C, _
                  &H80020010, &H80020013, &H8007000E, &H80004001, &H80004002, &H80040154, &H80070057, &H80070005, _
                  &H800706BA, &H80004005, &H80004004, &H8000FFFF, &H80004003, &H80070002, &H8002801D, &H800401E4, _
                  &H80028CA0, &H800A01B6, &H800A0035, &H800A03EC, &H800A0005, &H800A1391, &H800A0000, &H800AFFFF, _
                  &H80040200, &H80040201, &H80040001, &H80030002, &H800A01A8, &H800A0009, &H800A000B, &H8007000D, _
                  &H8007006E, &H80010105, &H800401F3, &H80020101, 0, 1, 5, 438)
    For i = 0 To UBound(codes)
        k = Hex$(codes(i))
        T k & " hr", 0, codes(i), Null, Null, Null, 0
        T k & " exc", 1, codes(i), Null, Null, Null, 0
        T k & " exc text", 1, codes(i), "Server text", "Srv.Obj", Null, 0
        T k & " exc empty", 1, codes(i), "", Null, Null, 0
        T k & " exc src", 1, codes(i), Null, "Srv.Obj", Null, 0
        T k & " deferred", 3, codes(i), Null, Null, Null, 0
        T k & " deferred text", 3, codes(i), "Late text", Null, Null, 0
        T k & " info", 4, codes(i), "Info text", "Info.Src", Null, 0
        T k & " info empty", 4, codes(i), "", "Info.Src", Null, 0
        T k & " info none", 4, codes(i), Null, Null, Null, 0
    Next
    codes = Array(0, 5, 6, 9, 11, 13, 53, 91, 424, 438, 449, 450, 1004, 30000, 32767, 40000, 65535)
    For i = 0 To UBound(codes)
        k = "w" & codes(i)
        T k & " wcode", 2, codes(i), Null, Null, Null, 0
        T k & " wcode text", 2, codes(i), "Server text", "Srv.Obj", Null, 0
        T k & " wcode empty", 2, codes(i), "", "Srv.Obj", Null, 0
    Next
    codes = Array(&H80004005, &H80020006, &H80070057, &H800A01B6, 0)
    For i = 0 To UBound(codes)
        k = Hex$(codes(i))
        T k & " both", 5, codes(i), Null, Null, Null, 0
        T k & " both text", 5, codes(i), "Server text", Null, Null, 0
        T k & " info nosei", 6, codes(i), "Info text", "Info.Src", Null, 0
        T k & " exc+info", 7, codes(i), Null, Null, Null, 0
        T k & " exc+info text", 7, codes(i), "Server text", Null, Null, 0
        T k & " hr+excinfo", 8, codes(i), "Server text", "Srv.Obj", Null, 0
    Next
    ' help file and context
    T "help exc", 1, &H80004005, "Server text", "Srv.Obj", "probe.hlp", 42
    T "help exc notext", 1, &H80020006, Null, Null, "probe.hlp", 42
    T "help exc ctx only", 1, &H80070057, "Server text", Null, Null, 7
    T "help wcode", 2, 1004, "Server text", Null, "probe.hlp", 43
    T "help info", 4, &H80004005, "Info text", "Info.Src", "info.hlp", 44
    T "help deferred", 3, &H80004005, Null, Null, "late.hlp", 45
    ' GetIDsOfNames failing
    On Error Resume Next
    x = o.NopeA
    ShowErr "gid nope get"
    o.nopeB
    ShowErr "gid nope call"
    o.NOPEC = 1
    ShowErr "gid nope let"
    x = o.Gid80004005
    ShowErr "gid E_FAIL"
    x = o.Gid8007000E
    ShowErr "gid E_OUTOFMEMORY"
    x = o.Gid80020003
    ShowErr "gid MEMBERNOTFOUND"
    x = o.Gid800A01B6
    ShowErr "gid 800A01B6"
    x = o.Gid80070057
    ShowErr "gid E_INVALIDARG"
    x = o.Gid80020005
    ShowErr "gid TYPEMISMATCH"
    x = o.Gid8002000C
    ShowErr "gid UNKNOWNLCID"
    ' other ways of calling
    x = o.Fail(1, &H80020006, Null, Null, Null, 0)
    ShowErr "get exc unknownname"
    x = o.Fail(0, &H80004005, Null, Null, Null, 0)
    ShowErr "get hr E_FAIL"
    o.Fail(1, &H80020006, Null, Null, Null, 0) = 5
    ShowErr "let exc unknownname"
    o.Fail(0, &H80004005, Null, Null, Null, 0) = 5
    ShowErr "let hr E_FAIL"
    Set o.Fail(0, &H80004005, Null, Null, Null, 0) = o
    ShowErr "set hr E_FAIL"
    x = CallByName(o, "Fail", VbMethod, 1, &H80020006, Null, Null, Null, 0)
    ShowErr "callbyname exc unknownname"
    x = CallByName(o, "Fail", VbMethod, 0, &H80004005, Null, Null, Null, 0)
    ShowErr "callbyname hr E_FAIL"
    x = CallByName(o, "Fail", VbMethod, 1, &H80004005, "Server text", Null, Null, 0)
    ShowErr "callbyname exc text"
    x = CallByName(o, "NopeD", VbGet)
    ShowErr "callbyname nope"
    x = o.Gie80004005
    ShowErr "gid info E_FAIL"
    x = o.Gie80020006
    ShowErr "gid info UNKNOWNNAME"
    ' named arguments
    o.Fail kind:=0, code:=&H80004005
    ShowErr "named hr E_FAIL"
    o.Fail kind:=1, code:=&H80020006
    ShowErr "named exc unknownname"
    o.Fail kind:=1, code:=&H80004005, desc:="Server text", src:="Srv.Obj"
    ShowErr "named exc text"
    o.Fail kind:=0, nosuch:=1
    ShowErr "named nosuch"
    o.NopeE kind:=0
    ShowErr "named nope"
    Err.Raise 5
    ShowErr "own 5"
    On Error GoTo 0
    EachErr
    ' CallByName
    ' (not &H80020009 left as it is: VB6 ends at once for DISP_E_EXCEPTION with an empty EXCEPINFO here)
    For Each v In Array(&H80004005, &H80020006, &H80070057, &H800A01B6, &H800A03EC, &H80040200)
        k = Hex$(v)
        CB k & " cbn hr", 0, v, Null, Null
        CB k & " cbn exc", 1, v, Null, Null
        CB k & " cbn exc text", 1, v, "Server text", "Srv.Obj"
        CB k & " cbn exc src", 1, v, Null, "Srv.Obj"
        CB k & " cbn info", 4, v, "Info text", "Info.Src"
    Next
    CB "w1004 cbn wcode text", 2, 1004, "Server text", "Srv.Obj"
    CB "w438 cbn wcode", 2, 438, Null, Null
    CB "0 cbn exc", 1, 0, Null, Null
    ' the text of an error without one: "Method '~' of object '~' failed" when the type information of the object
    ' knows the DISPID of the member, else "Automation error" (TypeInfoMode: probe\lbdisperr.c)
    For Each v In Array(0, 1, 2, 3, 4, 5, 6, 7, 8)
        o.TypeInfoMode v
        k = "ti" & v
        TM k & " Fail hr", 1, 0, &H80004005, Null, Null
        TM k & " Fail2 hr", 2, 0, &H80004005, Null, Null
        TM k & " Fail exc", 1, 1, &H80004005, Null, Null
        TM k & " Fail2 exc src", 2, 1, &H80040200, Null, "Srv.Obj"
        TM k & " Fail2 exc text", 2, 1, &H80004005, "Server text", Null
        TM k & " Fail2 unknownname", 2, 0, &H80020006, Null, Null
        TM k & " Fail2 hr DISP_E_EXCEPTION", 2, 0, &H80020009, Null, Null
    Next
    o.TypeInfoMode 4
    CB "ti4 cbn hr", 0, &H80004005, Null, Null
    o.TypeInfoMode 0
    Scan &H80004000, &H800040FF
    Scan &H8000FF00, &H8000FFFF
    Scan &H80010000, &H800101FF
    Scan &H80020000, &H800200FF
    Scan &H80028000, &H800280FF
    Scan &H80028C00, &H80028CFF
    Scan &H80029C00, &H80029CFF
    Scan &H80030000, &H800302FF
    Scan &H80040000, &H800402FF
    Scan &H8004E000, &H8004E0FF
    Scan &H80070000, &H80072FFF
    Scan &H80080000, &H800800FF
    Scan &H80090300, &H800903FF
    Scan &H800A0000, &H800A0010
    Scan &H800C0000, &H800C00FF
    Scan &HC0000000, &HC000000F
    Msxml
    Script
End Sub

Private Sub Msxml()
    Dim d As Object, n As Object, x As Variant
    On Error Resume Next
    Set d = CreateObject("MSXML2.DOMDocument")
    ShowErr "xml create"
    d.async = False
    x = d.loadXML("<a><b x='1'/></a>")
    ShowErr "xml load " & x
    Set n = d.selectSingleNode("a[")
    ShowErr "xml bad xpath"
    d.setProperty "NopeProp", 1
    ShowErr "xml setProperty"
    Set n = d.createElement("1bad")
    ShowErr "xml createElement"
    d.nopeMember
    ShowErr "xml nope"
    x = d.documentElement.getAttribute("x")
    ShowErr "xml getAttribute " & x
    d.documentElement.removeChild d
    ShowErr "xml removeChild"
    x = d.transformNode(Nothing)
    ShowErr "xml transformNode"
    d.documentElement.appendChild d
    ShowErr "xml appendChild"
    Set n = d.selectNodes("//b").Item(5)
    ShowErr "xml item 5 " & (n Is Nothing)
    x = d.documentElement.childNodes.Item("x")
    ShowErr "xml item x"
End Sub

Private Sub Script()
    Dim sc As Object, x As Variant
    On Error Resume Next
    Set sc = CreateObject("MSScriptControl.ScriptControl")
    ShowErr "sc create"
    sc.Language = "Nope"
    ShowErr "sc language"
    sc.Language = "JScript"
    sc.AddCode "function Fact(n) { return n <= 1 ? 1 : n * Fact(n - 1); }"
    sc.Run "Nope"
    ShowErr "js run nope"
    x = sc.Eval("nope(")
    ShowErr "js eval syntax"
    x = sc.Eval("undefinedVar")
    ShowErr "js eval undefined"
    sc.ExecuteStatement "throw 'x'"
    ShowErr "js throw"
    x = sc.CodeObject.Fact(4)
    ShowErr "js codeobject " & x
    x = sc.CodeObject.nopeFn(4)
    ShowErr "js codeobject nope"
    x = sc.Run("Fact", 3)
    ShowErr "js run " & x
    sc.Reset
    sc.Language = "VBScript"
    sc.AddCode "Function Twice(n): Twice = n * 2: End Function"
    sc.Run "Nope"
    ShowErr "vbs run nope"
    x = sc.Eval("1/0")
    ShowErr "vbs eval 1/0"
    x = sc.Eval("x(")
    ShowErr "vbs eval syntax"
    x = sc.CodeObject.twice(4)
    ShowErr "vbs codeobject " & x
    x = sc.CodeObject.NopeFn(4)
    ShowErr "vbs codeobject nope"
End Sub
