Attribute VB_Name = "M"
' Phase 20.13 (r_msxsax): SAX of MSXML (Microsoft XML, v3.0) - SAXXMLReader with a handler of the program (Implements
' IVBSAXContentHandler, IVBSAXErrorHandler, IVBSAXLexicalHandler, IVBSAXDTDHandler): the events, their arguments,
' the attributes, the locator, namespaces, entities, CDATA, comments, the errors (of the document, of the handler),
' parse of a String / a DOMDocument / bytes, parseURL, features and properties; MXXMLWriter (output, indent,
' omitXMLDeclaration, standalone, encoding) fed by the reader and by hand. VB6 with msxml3.dll in the Win7 VM.
Public fo As Integer

Sub LogIt(ByVal t As String)
    Print #fo, t
End Sub
Function Vis(ByVal s As String) As String
    Dim i As Long, c As Long, r As String
    For i = 1 To Len(s)
        c = AscW(Mid$(s, i, 1)) And &HFFFF&
        If c = 13 Then
            r = r & "\r"
        ElseIf c = 10 Then
            r = r & "\n"
        ElseIf c = 9 Then
            r = r & "\t"
        ElseIf c < 32 Or c > 126 Then
            r = r & "\u" & Right$("000" & Hex$(c), 4)
        Else
            r = r & Mid$(s, i, 1)
        End If
    Next
    Vis = r
End Function
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number) & " [" & Vis(Err.Description) & "] " & Err.Source, "")
    Err.Clear
End Function

Sub Parse(r As SAXXMLReader, ByVal title As String, ByVal x As Variant)
    On Error Resume Next
    LogIt "== " & title
    r.parse x
    LogIt "-> " & E()
End Sub

Sub Main()
    Dim r As New SAXXMLReader, h As New H, w As MXXMLWriter, d As New DOMDocument, b() As Byte, f As Integer
    Dim ch As IVBSAXContentHandler, at As SAXAttributes, s As String, va As IVBSAXAttributes
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    LogIt "reader " & TypeName(r) & " " & E()
    Set r.contentHandler = h
    Set r.errorHandler = h
    r.putProperty "http://xml.org/sax/properties/lexical-handler", h
    LogIt "putProperty lexical-handler " & E()
    Set r.dtdHandler = h
    LogIt "handlers " & TypeName(r.contentHandler) & " " & TypeName(r.errorHandler) & " " & E()

    Parse r, "simple", "<?xml version=""1.0""?>" & vbCrLf & "<!-- a comment -->" & vbCrLf & _
        "<root a=""1"" b='x &amp; y'><item>one &lt; two</item><e/>text<![CDATA[cd<>&]]><?pi some data?></root>"
    Parse r, "lines", "<doc>" & vbCrLf & "  <p>line one" & vbCrLf & "line two&#13;&#x3A9;&#937;</p>" & vbLf & _
        "  <q> spaced  out </q>" & vbCrLf & "</doc>"
    Parse r, "namespaces", "<p:root xmlns:p=""urn:p"" xmlns=""urn:d""><child p:at=""v"" at2=""w""/><p:x xmlns:p=""urn:q""/></p:root>"
    Parse r, "entities", "<!DOCTYPE doc [<!ENTITY e 'entity text'><!ELEMENT doc ANY>]><doc a='&e;'>&e; and &amp;&gt;&quot;&apos;</doc>"
    Parse r, "error: end tag", "<root><item></root>"
    Parse r, "error: second root", "<a/><b/>"
    Parse r, "error: unknown entity", "<a>&nope;</a>"
    Parse r, "error: empty", ""
    Parse r, "error: bad attribute", "<a b=1/>"
    h.StopAt = "b"
    Parse r, "handler error", "<a><b>x</b><c/></a>"
    h.StopAt = ""
    h.Changes = True
    Parse r, "handler changes a ByRef", "<a><b/></a>"
    h.Changes = False
    d.loadXML "<doc from='dom'><x>1</x><!--c--></doc>"
    Parse r, "a DOMDocument", d
    b = StrConv("<b>bytes</b>", vbFromUnicode)
    Parse r, "bytes", b
    Parse r, "a number", 42

    ' parseURL, baseURL
    f = FreeFile
    Open App.Path & "\in.xml" For Output As #f
    Print #f, "<?xml version=""1.0"" encoding=""windows-1253""?>"
    Print #f, "<file n=""2"">" & Chr$(&HC1) & "</file>"
    Close #f
    LogIt "== parseURL"
    r.parseURL App.Path & "\in.xml"
    LogIt "-> " & E()
    LogIt "== parseURL missing"
    r.parseURL App.Path & "\none.xml"
    LogIt "-> " & E()
    LogIt "baseURL [" & r.baseURL & "] " & E()

    ' features, properties
    LogIt "namespaces " & r.getFeature("http://xml.org/sax/features/namespaces") & " " & E()
    LogIt "namespace-prefixes " & r.getFeature("http://xml.org/sax/features/namespace-prefixes") & " " & E()
    LogIt "unknown feature " & r.getFeature("urn:none") & " " & E()
    r.putFeature "http://xml.org/sax/features/namespace-prefixes", True
    LogIt "put namespace-prefixes " & E()
    Parse r, "namespace-prefixes", "<p:root xmlns:p=""urn:p"" a=""1""/>"
    r.putFeature "http://xml.org/sax/features/namespace-prefixes", False
    r.putFeature "http://xml.org/sax/features/namespaces", False
    LogIt "put namespaces False " & E()
    Parse r, "no namespaces", "<p:root xmlns:p=""urn:p"" p:a=""1""/>"
    r.putFeature "http://xml.org/sax/features/namespaces", True
    LogIt "unknown property " & TypeName(r.getProperty("urn:none")) & " " & E()

    ' no handlers
    Set r.contentHandler = Nothing
    Set r.errorHandler = Nothing
    r.putProperty "http://xml.org/sax/properties/lexical-handler", Nothing
    Parse r, "no handlers", "<a>x</a>"
    Parse r, "no handlers, error", "<a>"

    ' MXXMLWriter fed by the reader
    Set w = New MXXMLWriter
    LogIt "writer " & TypeName(w) & " indent " & w.indent & " omit " & w.omitXMLDeclaration & " standalone " & w.standalone & _
          " encoding [" & w.encoding & "] version [" & w.Version & "] bom " & w.byteOrderMark & " " & E()
    Set r.contentHandler = w
    r.parse "<?xml version=""1.0""?><root a=""1""><b>x &amp; y</b><c/><!--k--><![CDATA[z<]]></root>"
    LogIt "writer output [" & Vis(w.output) & "] " & E()
    w.output = ""
    w.indent = True
    w.omitXMLDeclaration = True
    r.parse "<root><b>x</b><c><d/></c>text</root>"
    LogIt "indent, no declaration [" & Vis(w.output) & "] " & E()
    w.output = ""
    w.indent = False
    w.omitXMLDeclaration = False
    w.standalone = True
    w.encoding = "ISO-8859-1"
    r.parse "<r>" & ChrW(&H3A9) & "</r>"
    LogIt "standalone, ISO-8859-1 [" & Vis(w.output) & "] " & E()
    ' MXXMLWriter by hand
    Set w = New MXXMLWriter
    Set ch = w
    Set at = New SAXAttributes
    at.addAttribute "", "", "k", "CDATA", "v<&>"""
    ch.startDocument
    ch.startElement "", "", "top", at
    ch.characters "a<b & c>"
    ch.processingInstruction "pi", "data"
    ch.endElement "", "", "top"
    ch.endDocument
    LogIt "by hand [" & Vis(w.output) & "] " & E()
    Set va = at
    LogIt "attributes " & va.length & " " & va.getQName(0) & " " & va.getValueFromQName("k") & " " & va.getIndexFromQName("none") & " " & E()
    LogIt "done"
    Close #fo
End Sub
