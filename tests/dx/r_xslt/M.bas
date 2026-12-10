Attribute VB_Name = "M"
' Phase 33 (r_xslt): XSLT of MSXML 3.0 and 6.0 - transformNode, transformNodeToObject, XSLTemplate / IXSLProcessor
' (addParameter, addObject, output, startMode, reset), msxsl:script, the errors; cases\cases.txt: name|xml|xsl|opts
Public fo As Integer
Sub Lg(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number) & " " & Esc(Err.Description), "")
    Err.Clear
End Function
Function Esc(ByVal s As String) As String
    Dim i As Long, c As Long, r As String
    For i = 1 To Len(s)
        c = AscW(Mid$(s, i, 1)) And &HFFFF&
        Select Case c
        Case 13: r = r & "\r"
        Case 10: r = r & "\n"
        Case 9: r = r & "\t"
        Case 92: r = r & "\\"
        Case 32 To 126: r = r & Mid$(s, i, 1)
        Case Else: r = r & "\u" & Right$("000" & Hex(c), 4)
        End Select
    Next
    Esc = r
End Function
Function PE(d As Object) As String
    On Error Resume Next
    Dim p As Object
    Set p = d.parseError
    PE = p.errorCode
    If p.errorCode <> 0 Then PE = Hex(p.errorCode) & " [" & Esc(p.reason) & "] " & p.Line & ":" & p.linepos & " src=[" & Esc(p.srcText) & "]"
End Function
Sub RunCase(ver As String, nm As String, xf As String, sf As String, opts As String)
    Dim x As Object, s As Object, o As Object, r As String, ok As Boolean, ok2 As Boolean, n As Object
    On Error Resume Next
    Set x = CreateObject("Msxml2.DOMDocument." & ver)
    Set s = CreateObject("Msxml2.DOMDocument." & ver)
    x.async = False: s.async = False
    If InStr(opts, "docfn=1") Then s.setProperty "AllowDocumentFunction", True: Lg "docfn " & E()
    If InStr(opts, "script=1") Then s.setProperty "AllowXsltScript", True: Lg "script " & E()
    If InStr(opts, "pws=1") Then s.preserveWhiteSpace = True
    If InStr(opts, "xpws=1") Then x.preserveWhiteSpace = True
    ok = x.Load(App.Path & "\cases\" & xf)
    ok2 = s.Load(App.Path & "\cases\" & sf)
    Lg "== " & nm & " " & ver & " load " & ok & " " & PE(x) & " / " & ok2 & " " & PE(s)
    Set n = x
    If InStr(opts, "node=1") Then Set n = x.selectSingleNode("//book[@id='b2']"): Lg "node " & TypeName(n) & " " & E()
    r = n.transformNode(s)
    Lg "tn " & E() & " len=" & Len(r) & " [" & Esc(r) & "]"
    Set o = CreateObject("Msxml2.DOMDocument." & ver)
    n.transformNodeToObject s, o
    Lg "tno " & E() & " [" & Esc(o.xml) & "] " & TypeName(o.documentElement) & " kids=" & o.childNodes.length
    ' transformNode with a node of the stylesheet
    If nm = "x01" Then
        r = n.transformNode(s.documentElement)
        Lg "tn-de " & E() & " len=" & Len(r)
        r = n.transformNode(x)
        Lg "tn-notxsl " & E() & " [" & Esc(r) & "]"
    End If
End Sub
Sub Template(ver As String)
    Dim t As Object, p As Object, x As Object, s As Object, fs As Object, o As Object, ob As CObj, ok As Boolean, v As Variant
    On Error Resume Next
    Lg "==== template " & ver
    Set t = CreateObject("Msxml2.XSLTemplate." & ver)
    Lg "new " & TypeName(t) & " " & E()
    Set p = t.createProcessor
    Lg "createProcessor without stylesheet " & TypeName(p) & " " & E()
    Set s = CreateObject("Msxml2.DOMDocument." & ver)
    s.async = False
    ok = s.Load(App.Path & "\cases\t1.xsl")
    Set t.stylesheet = s
    Lg "stylesheet = DOMDocument " & E()
    Set fs = CreateObject("Msxml2.FreeThreadedDOMDocument." & ver)
    fs.async = False
    ok = fs.Load(App.Path & "\cases\t1.xsl")
    Lg "ft load " & ok & " " & PE(fs)
    Set t.stylesheet = fs
    Lg "stylesheet = FT " & E() & " get=" & TypeName(t.stylesheet)
    Set p = t.createProcessor
    Lg "processor " & TypeName(p) & " " & E() & " rs=" & p.readyState & " owner=" & TypeName(p.ownerTemplate) & " " & E()
    Set x = CreateObject("Msxml2.DOMDocument." & ver)
    x.async = False
    ok = x.Load(App.Path & "\cases\lib.xml")
    Lg "transform no input " & p.Transform & " " & E()
    p.input = x
    Lg "input " & E() & " rs=" & p.readyState & " in=" & TypeName(p.input)
    ok = p.Transform
    Lg "transform " & ok & " " & E() & " rs=" & p.readyState & " out=[" & Esc(p.output) & "] " & TypeName(p.output)
    p.addParameter "p1", "hello"
    Lg "addParameter " & E()
    p.addParameter "n", 5
    p.addParameter "ns", x.selectNodes("//book")
    Lg "addParameter ns " & E()
    p.addParameter "d", 2.5
    p.addParameter "b", True
    ok = p.Transform
    Lg "transform2 " & ok & " " & E() & " out=[" & Esc(p.output) & "]"
    p.addParameter "p1", "again"
    ok = p.Transform
    Lg "transform3 " & ok & " " & E() & " out=[" & Esc(p.output) & "]"
    p.addParameter "p1", Empty
    ok = p.Transform
    Lg "param empty " & ok & " " & E() & " out=[" & Esc(p.output) & "]"
    p.addParameter "nsp", "inns", "urn:x"
    Lg "addParameter ns uri " & E()
    p.addParameter "bad", New Collection
    Lg "addParameter object " & E()
    p.Reset
    Lg "reset " & E() & " rs=" & p.readyState
    ok = p.Transform
    Lg "transform after reset " & ok & " " & E() & " out=[" & Esc(p.output) & "]"
    Set o = CreateObject("Msxml2.DOMDocument." & ver)
    p.output = o
    ok = p.Transform
    Lg "to object " & ok & " " & E() & " [" & Esc(o.xml) & "] out=" & TypeName(p.output)
    p.output = Empty
    Lg "output empty " & E()
    p.setStartMode "m"
    Lg "startMode " & E() & " " & p.startMode & " uri=[" & p.startModeURI & "]"
    ok = p.Transform
    Lg "mode " & ok & " " & E() & " out=[" & Esc(p.output) & "]"
    p.setStartMode ""
    p.input = x.selectSingleNode("//book[@id='b3']")
    ok = p.Transform
    Lg "node input " & ok & " " & E() & " out=[" & Esc(p.output) & "]"
    p.input = "<lib><book id='s1'><title>From string</title></book></lib>"
    ok = p.Transform
    Lg "string input " & ok & " " & E() & " out=[" & Esc(p.output) & "]"
    ' addObject
    Set fs = CreateObject("Msxml2.FreeThreadedDOMDocument." & ver)
    fs.async = False
    ok = fs.Load(App.Path & "\cases\t2.xsl")
    Set t = CreateObject("Msxml2.XSLTemplate." & ver)
    Set t.stylesheet = fs
    Set p = t.createProcessor
    p.input = x
    Set ob = New CObj
    ob.Prefix = "Mr "
    p.addObject ob, "urn:obj"
    Lg "addObject " & E()
    ok = p.Transform
    Lg "objects " & ok & " " & E() & " out=[" & Esc(p.output) & "] calls=" & ob.Calls
    p.addObject Nothing, "urn:obj"
    Lg "addObject Nothing " & E()
    ok = p.Transform
    Lg "objects removed " & ok & " " & E() & " out=[" & Esc(p.output) & "]"
    ' terminate
    Set fs = CreateObject("Msxml2.FreeThreadedDOMDocument." & ver)
    fs.async = False
    ok = fs.Load(App.Path & "\cases\x18.xsl")
    Set t = CreateObject("Msxml2.XSLTemplate." & ver)
    Set t.stylesheet = fs
    Set p = t.createProcessor
    p.input = x
    ok = p.Transform
    Lg "terminate " & ok & " " & E() & " out=[" & Esc(p.output) & "]"
    ' a bad stylesheet
    Set fs = CreateObject("Msxml2.FreeThreadedDOMDocument." & ver)
    fs.async = False
    ok = fs.Load(App.Path & "\cases\x17.xsl")
    Set t = CreateObject("Msxml2.XSLTemplate." & ver)
    Set t.stylesheet = fs
    Lg "bad stylesheet " & E()
    Set fs = CreateObject("Msxml2.FreeThreadedDOMDocument." & ver)
    fs.async = False
    ok = fs.Load(App.Path & "\cases\x36.xsl")
    Set t.stylesheet = fs
    Lg "not xsl " & E()
End Sub
Sub Main()
    Dim f As Integer, l As String, a() As String, vers As Variant, v As Variant
    On Error Resume Next
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    vers = Array("3.0", "6.0")
    For Each v In vers
        f = FreeFile
        Open App.Path & "\cases\cases.txt" For Input As #f
        Do While Not EOF(f)
            Line Input #f, l
            If Len(l) Then
                a = Split(l & "|", "|")
                RunCase CStr(v), a(0), a(1), a(2), a(3)
            End If
        Loop
        Close #f
        Template CStr(v)
    Next
    Close #fo
End Sub
