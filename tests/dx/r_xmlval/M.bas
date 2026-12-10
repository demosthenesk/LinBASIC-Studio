Attribute VB_Name = "M"
' Phase 33 (r_xmlval): validation of MSXML 3.0 and 6.0 - DTD (validateOnParse, resolveExternals, ProhibitDTD),
' XSD (XMLSchemaCache add / get / remove / namespaceURI / length, schemas, validate, validateNode, allErrors),
' XDR (3.0), the parseError of each (errorCode, reason, line, linepos, filepos, srcText, url, errorXPath)
Public fo As Integer, V As String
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
Function Base(ByVal u As String) As String
    Base = Mid$(u, InStrRev(Replace(u, "/", "\"), "\") + 1)
End Function
Function PEo(p As Object) As String
    Dim s As String, k As Long, a As Object
    On Error Resume Next
    If p Is Nothing Then PEo = "Nothing": Exit Function
    s = Hex(p.errorCode)
    If p.errorCode <> 0 Then
        s = s & " [" & Esc(p.reason) & "] " & p.Line & ":" & p.linepos & " fp=" & p.filepos & " src=[" & Esc(p.srcText) & "] url=" & Base(p.url)
        Err.Clear
        s = s & " xp=[" & p.errorXPath & "]"
        If Err.Number Then s = s & " xp-err": Err.Clear
        Set a = p.allErrors
        If Err.Number = 0 And Not a Is Nothing Then
            s = s & " all=" & a.length
            For k = 0 To a.length - 1
                s = s & vbCrLf & "    #" & k & " " & Hex(a.Item(k).errorCode) & " [" & Esc(a.Item(k).reason) & "] " & a.Item(k).Line & ":" & a.Item(k).linepos & " xp=[" & a.Item(k).errorXPath & "]"
            Next
        End If
        Err.Clear
    End If
    PEo = s
End Function
Function NewDoc() As Object
    Set NewDoc = CreateObject("Msxml2.DOMDocument." & V)
    NewDoc.async = False
End Function
Sub DtdCase(nm As String)
    Dim d As Object, ok As Boolean, p As Object
    On Error Resume Next
    Set d = NewDoc()
    ok = d.Load(App.Path & "\cases\" & nm & ".xml")
    Lg "== " & nm & " " & V & " load " & ok & " " & PEo(d.parseError)
    If ok Then Lg "   xml=[" & Esc(d.xml) & "]"
    If V = "6.0" Then
        Set d = NewDoc()
        d.setProperty "ProhibitDTD", False
        d.resolveExternals = True
        ok = d.Load(App.Path & "\cases\" & nm & ".xml")
        Lg "   dtd-allowed " & ok & " " & PEo(d.parseError)
        If ok Then Lg "   xml=[" & Esc(d.xml) & "]"
    End If
    Set d = NewDoc()
    d.validateOnParse = False
    If V = "6.0" Then d.setProperty "ProhibitDTD", False: d.resolveExternals = True
    ok = d.Load(App.Path & "\cases\" & nm & ".xml")
    Lg "   novalidate " & ok & " " & PEo(d.parseError)
    If ok Then
        Set p = d.Validate
        Lg "   validate " & E() & " " & PEo(p)
        Set p = d.validateNode(d.documentElement)
        Lg "   validateNode " & E() & " " & PEo(p)
    End If
End Sub
Sub XsdCases(c As Object, lst As String, nsdecl As String)
    Dim d As Object, ok As Boolean, p As Object, f As Integer, l As String, n As Object
    On Error Resume Next
    f = FreeFile
    Open App.Path & "\cases\" & lst For Input As #f
    Do While Not EOF(f)
        Line Input #f, l
        If Len(l) Then
            Set d = NewDoc()
            Set d.schemas = c
            ok = d.Load(App.Path & "\cases\" & l & ".xml")
            Lg "== " & l & " " & V & " load " & ok & " " & E() & " " & PEo(d.parseError)
            If l = "s1_ok" Or l = "s2_ok" Then Lg "   xml=[" & Esc(d.xml) & "]"
            Set d = NewDoc()
            d.validateOnParse = False
            ok = d.Load(App.Path & "\cases\" & l & ".xml")
            Set d.schemas = c
            Set p = d.Validate
            Lg "   validate " & E() & " " & PEo(p)
            d.setProperty "MultipleErrorMessages", True
            Lg "   multiple " & E()
            Set p = d.Validate
            Lg "   validate-all " & E() & " " & PEo(p)
            d.setProperty "SelectionNamespaces", nsdecl
            d.setProperty "SelectionLanguage", "XPath"
            Set n = d.documentElement.lastChild
            Set p = d.validateNode(n)
            Lg "   validateNode " & n.nodeName & " " & E() & " " & PEo(p)
        End If
    Loop
    Close #f
End Sub
Sub Ver()
    Dim c As Object, d As Object, ok As Boolean, p As Object, s As Object, k As Long, c2 As Object
    On Error Resume Next
    Lg "==== " & V
    Set d = NewDoc()
    Lg "defaults vop=" & d.validateOnParse & " resolve=" & d.resolveExternals & " " & E()
    Lg "ProhibitDTD=" & d.getProperty("ProhibitDTD") & " " & E() & " MultipleErrorMessages=" & d.getProperty("MultipleErrorMessages") & " " & E() & " UseInlineSchema=" & d.getProperty("UseInlineSchema") & " " & E()
    Lg "schemas=" & TypeName(d.schemas) & " " & E()
    Dim f As Integer, l As String
    f = FreeFile
    Open App.Path & "\cases\dcases.txt" For Input As #f
    Do While Not EOF(f)
        Line Input #f, l
        If Len(l) Then DtdCase l
    Loop
    Close #f
    ' the schema cache
    Set c = CreateObject("Msxml2.XMLSchemaCache." & V)
    Lg "cache " & TypeName(c) & " " & E() & " length=" & c.length & " " & E()
    c.Add "urn:s1", App.Path & "\cases\s1.xsd"
    Lg "add s1 " & E()
    Lg "length=" & c.length & " " & E()
    Lg "ns0=[" & c.namespaceURI(0) & "] " & E()
    Lg "ns9=[" & c.namespaceURI(9) & "] " & E()
    Set s = c.Get("urn:s1")
    Lg "get " & TypeName(s) & " " & E()
    Set s = c.Get("urn:none")
    Lg "get none " & TypeName(s) & " " & E()
    XsdCases c, "s1cases.txt", "xmlns:s='urn:s1'"
    Set c2 = CreateObject("Msxml2.XMLSchemaCache." & V)
    c2.Add "", App.Path & "\cases\s2.xsd"
    Lg "add s2 " & E()
    Lg "length=" & c2.length & " ns0=[" & c2.namespaceURI(0) & "] " & E()
    XsdCases c2, "s2cases.txt", ""
    Set d = NewDoc()
    ok = d.Load(App.Path & "\cases\s2.xsd")
    c.Add "urn:fromdoc", d
    Lg "add doc " & E() & " length=" & c.length
    c.Add "urn:bad", App.Path & "\cases\sbad.xsd"
    Lg "add bad " & E() & " length=" & c.length
    c.Add "urn:notwf", App.Path & "\cases\snotwf.xsd"
    Lg "add notwf " & E() & " length=" & c.length
    c.Add "urn:missing", App.Path & "\cases\missing.xsd"
    Lg "add missing " & E() & " length=" & c.length
    c.Add "urn:wrongns", App.Path & "\cases\s1.xsd"
    Lg "add wrong ns " & E() & " length=" & c.length
    c.addCollection c2
    Lg "addCollection " & E() & " length=" & c.length
    For k = 0 To c.length - 1
        Lg "  ns" & k & "=[" & c.namespaceURI(k) & "]"
    Next
    c.Remove "urn:fromdoc"
    Lg "remove " & E() & " length=" & c.length
    c.Remove "urn:nothere"
    Lg "remove none " & E() & " length=" & c.length
    c.Add "urn:s1", Nothing
    Lg "add Nothing " & E() & " length=" & c.length
    Set d = NewDoc()
    Set d.schemas = d
    Lg "schemas = doc " & E()
    Set d.schemas = Nothing
    Lg "schemas = Nothing " & E()
    ' schemaLocation
    Set d = NewDoc()
    ok = d.Load(App.Path & "\cases\s3.xml")
    Lg "s3 " & ok & " " & PEo(d.parseError)
    Set d = NewDoc()
    d.resolveExternals = True
    d.setProperty "UseInlineSchema", True
    Lg "inline " & E()
    ok = d.Load(App.Path & "\cases\s3.xml")
    Lg "s3 resolve " & ok & " " & PEo(d.parseError)
    ' XDR
    Set d = NewDoc()
    ok = d.Load(App.Path & "\cases\xdr_ok.xml")
    Lg "xdr_ok " & ok & " " & PEo(d.parseError)
    Set d = NewDoc()
    ok = d.Load(App.Path & "\cases\xdr_e1.xml")
    Lg "xdr_e1 " & ok & " " & PEo(d.parseError)
    Set c = CreateObject("Msxml2.XMLSchemaCache." & V)
    c.Add "urn:xdr", App.Path & "\cases\xdr1.xml"
    Lg "add xdr " & E() & " length=" & c.length
    Lg "xdr ns0=[" & c.namespaceURI(0) & "] " & E()
    Set s = c.Get("urn:xdr")
    Lg "xdr get " & TypeName(s) & " " & E()
    c.Remove "urn:xdr"
    Lg "xdr remove " & E() & " length=" & c.length
    Dim f2 As Integer, l2 As String
    f2 = FreeFile
    Open App.Path & "\cases\xcases.txt" For Input As #f2
    Do While Not EOF(f2)
        Line Input #f2, l2
        If Len(l2) Then
            Set d = NewDoc()
            ok = d.Load(App.Path & "\cases\" & l2 & ".xml")
            Lg "== " & l2 & " " & V & " load " & ok & " " & PEo(d.parseError)
            If ok And l2 = "xdr_v1" Then Lg "   xml=[" & Esc(d.xml) & "] n=" & d.documentElement.getAttribute("n") & " tv=" & TypeName(d.documentElement.firstChild.nodeTypedValue) & " dt=" & d.documentElement.firstChild.dataType
            Set d = NewDoc()
            d.validateOnParse = False
            ok = d.Load(App.Path & "\cases\" & l2 & ".xml")
            Set p = d.Validate
            Lg "   validate " & E() & " " & PEo(p)
        End If
    Loop
    Close #f2
    Set c = CreateObject("Msxml2.XMLSchemaCache." & V)
    c.Add "x-schema:xdr2.xml", App.Path & "\cases\xdr2.xml"
    Lg "add xdr2 " & E() & " length=" & c.length
    Set d = NewDoc()
    Set d.schemas = c
    ok = d.Load(App.Path & "\cases\xdr_v2.xml")
    Lg "xdr cache load " & ok & " " & PEo(d.parseError)
    ' loadXML with validation errors: url and filepos
    Set d = NewDoc()
    ok = d.loadXML("<?xml version=""1.0""?><!DOCTYPE r [<!ELEMENT r (a)><!ELEMENT a EMPTY>]>" & vbCrLf & "<r><b/></r>")
    Lg "loadXML dtd " & ok & " " & PEo(d.parseError)
End Sub
Sub Main()
    On Error Resume Next
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    V = "3.0": Ver
    V = "6.0": Ver
    Close #fo
End Sub
