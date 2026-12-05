Attribute VB_Name = "M"
' Phase 20.8 rd65 (r_msxml): MSXML (Microsoft XML, v3.0) - DOMDocument, the nodes, parseError, text / xml, XSL
' patterns and XPath, the changes of the tree, save / load, the errors
Public fo As Integer
Sub Lg(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number) & " " & Err.Description, "")
    Err.Clear
End Function
Function Esc(ByVal s As String) As String
    s = Replace(s, vbCrLf, "\r\n")
    s = Replace(s, vbCr, "\r")
    s = Replace(s, vbLf, "\n")
    s = Replace(s, vbTab, "\t")
    Esc = s
End Function
Function Desc(n As Object) As String
    On Error Resume Next
    If n Is Nothing Then Desc = "Nothing": Exit Function
    Desc = TypeName(n) & " " & n.nodeType & " " & n.nodeTypeString & " [" & n.nodeName & "]"
    If Err.Number Then Desc = Desc & " err " & Err.Number
    Err.Clear
End Function
Sub Tree(n As Object, ind As String)
    Dim c As Object, a As Object, s As String, k As Long, m As Long
    On Error Resume Next
    If n Is Nothing Then Exit Sub
    s = ind & Desc(n)
    If n.nodeType <> 1 And n.nodeType <> 9 Then s = s & " value=[" & Esc(n.nodeValue & "") & "]"
    If Not n.Attributes Is Nothing Then
        For Each a In n.Attributes
            s = s & " @" & a.nodeName & "=" & a.nodeValue
        Next
    End If
    Lg s
    m = -1
    m = n.childNodes.length
    For k = 0 To m - 1
        Tree n.childNodes.Item(k), ind & "  "
    Next
End Sub
Sub Sel(d As Object, n As Object, q As String)
    Dim l As Object, x As Object, s As String
    On Error Resume Next
    Set l = n.selectNodes(q)
    If Err.Number Then Lg "sel " & q & " -> " & E(): Exit Sub
    s = "sel " & q & " -> " & l.length & ":"
    For Each x In l
        s = s & " " & x.nodeName & "=" & Esc(x.Text)
    Next
    Lg s
    Set x = n.selectSingleNode(q)
    Lg "  single " & Desc(x) & " " & E()
End Sub
Sub Main()
    Dim d As New DOMDocument, d2 As DOMDocument, n As IXMLDOMNode, el As IXMLDOMElement, at As IXMLDOMAttribute
    Dim l As IXMLDOMNodeList, ok As Boolean, s As String, i As Long, f As Integer, b() As Byte, v As Variant
    Dim x As String, o As Object
    On Error Resume Next
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    Lg "new " & TypeName(d) & " async=" & d.async & " vop=" & d.validateOnParse & " pws=" & d.preserveWhiteSpace & " rs=" & d.readyState
    Lg "empty xml=[" & Esc(d.xml) & "] text=[" & d.Text & "] de=" & Desc(d.documentElement) & " " & E()
    ' parse
    x = "<?xml version=""1.0""?>" & vbCrLf & "<!-- top -->" & vbCrLf & "<lib name=""main"" xmlns:b=""urn:b"">" & vbCrLf & _
        "  <book id=""1"" lang=""en""><title>Alpha &amp; Omega</title><price>10.50</price><b:note>n1</b:note></book>" & vbCrLf & _
        "  <book id=""2""><title> Beta  Gamma </title><price>7</price><![CDATA[<raw> & stuff]]></book>" & vbCrLf & _
        "  <?proc data here?>" & vbCrLf & "  <empty/>" & vbCrLf & "  <mixed>a<i>b</i> c </mixed>" & vbCrLf & "</lib>"
    ok = d.loadXML(x)
    Lg "loadXML " & ok & " " & E() & " err=" & d.parseError.errorCode & " rs=" & d.readyState
    Lg "xml=[" & Esc(d.xml) & "]"
    Lg "text=[" & Esc(d.Text) & "]"
    Tree d, ""
    Set el = d.documentElement
    Lg "de " & Desc(el) & " tag=" & el.tagName & " childs=" & el.childNodes.length & " has=" & el.hasChildNodes
    Lg "attr name=" & el.getAttribute("name") & " missing=" & IsNull(el.getAttribute("nope")) & " " & E()
    Set n = el.firstChild
    Lg "first " & Desc(n) & " last " & Desc(el.lastChild) & " next " & Desc(n.nextSibling) & " prev " & Desc(n.previousSibling)
    Lg "parent " & Desc(n.parentNode) & " owner " & Desc(n.ownerDocument) & " docparent " & Desc(d.parentNode)
    Set n = el.selectSingleNode("book/b:note")
    Lg "ns " & Desc(n) & " " & E()
    Set n = el.childNodes(0).childNodes(2)
    Lg "note " & Desc(n) & " base=" & n.baseName & " prefix=" & n.prefix & " uri=" & n.namespaceURI
    Lg "book xml=[" & Esc(el.childNodes(0).xml) & "]"
    Lg "book2 text=[" & Esc(el.childNodes(1).Text) & "] xml=[" & Esc(el.childNodes(1).xml) & "]"
    Lg "mixed text=[" & Esc(el.selectSingleNode("mixed").Text) & "] tv=[" & el.selectSingleNode("mixed").nodeTypedValue & "]"
    Lg "price tv=" & el.selectSingleNode("book/price").nodeTypedValue & " " & TypeName(el.selectSingleNode("book/price").nodeTypedValue)
    ' attributes
    Set at = el.childNodes(0).Attributes.getNamedItem("lang")
    Lg "lang " & Desc(at) & " v=" & at.Value & " text=" & at.Text & " xml=" & at.xml & " spec=" & at.specified
    Lg "attrs " & el.childNodes(0).Attributes.length & " item1=" & el.childNodes(0).Attributes.Item(1).nodeName & " miss=" & Desc(el.childNodes(0).Attributes.getNamedItem("zz"))
    ' selections: XSL patterns (the default of 3.0), then XPath
    Lg "lang=" & d.getProperty("SelectionLanguage") & " " & E()
    Sel d, d, "lib/book"
    Sel d, d, "//title"
    Sel d, el, "book[@id='2']/title"
    Sel d, el, "book[price>8]"
    Sel d, el, "*"
    Sel d, el, "book/@id"
    Sel d, el, "book[1]"
    Sel d, el, "book[0]"
    Sel d, el, "book[end()]"
    Sel d, el, "book[last()]"
    Sel d, el, ".//i"
    Sel d, el, "nothing"
    Sel d, el, "book[@id=2]"
    Sel d, el, "["
    d.setProperty "SelectionLanguage", "XPath"
    Lg "setProperty " & E() & " lang=" & d.getProperty("SelectionLanguage")
    Sel d, el, "book[1]"
    Sel d, el, "book[last()]"
    Sel d, el, "book[price>8]/title"
    Sel d, el, "book[position()=2]/@id"
    Sel d, el, "//book[title='Alpha & Omega']"
    Sel d, el, "count(book)"
    Sel d, el, "book/title/text()"
    Sel d, el, "descendant::price"
    Sel d, el, "book[contains(title,'Beta')]"
    d.setProperty "SelectionNamespaces", "xmlns:q='urn:b'"
    Lg "setProperty ns " & E()
    Sel d, el, "//q:note"
    d.setProperty "Nope", "x"
    Lg "setProperty bad " & E()
    ' changes
    Set d2 = New DOMDocument
    Set n = d2.createElement("root")
    Set d2.documentElement = n
    Lg "created " & Desc(n) & " xml=[" & Esc(d2.xml) & "] " & E()
    Set el = d2.createElement("item")
    el.setAttribute "k", "a<b&""c'"
    el.Text = "x < y & z"
    n.appendChild el
    Set at = d2.createAttribute("extra")
    at.Value = "1"
    el.Attributes.setNamedItem at
    n.appendChild d2.createTextNode("tail")
    n.appendChild d2.createComment("c")
    n.appendChild d2.createCDATASection("cd]")
    n.appendChild d2.createProcessingInstruction("pi", "v=1")
    Set el = d2.createNode(1, "q:x", "urn:q")
    n.insertBefore el, n.firstChild
    Lg "built xml=[" & Esc(d2.xml) & "] " & E()
    Lg "built text=[" & Esc(d2.Text) & "]"
    n.removeChild n.firstChild
    Lg "removed xml=[" & Esc(n.xml) & "] " & E()
    n.replaceChild d2.createElement("r"), n.lastChild
    Lg "replaced xml=[" & Esc(n.xml) & "] " & E()
    Set el = n.cloneNode(False)
    Lg "clone0 xml=[" & Esc(el.xml) & "] parent " & Desc(el.parentNode)
    Set el = n.cloneNode(True)
    Lg "clone1 xml=[" & Esc(el.xml) & "]"
    Set o = n.childNodes(0)
    o.removeAttribute "k"
    Lg "remattr xml=[" & Esc(n.childNodes(0).xml) & "] " & E()
    n.appendChild Nothing
    Lg "append nothing " & E()
    n.removeChild d2.createElement("other")
    Lg "remove other " & E()
    d2.appendChild d2.createElement("second")
    Lg "second root " & E()
    n.appendChild n
    Lg "append self " & E()
    Set l = d2.getElementsByTagName("*")
    s = "byname " & l.length & ":"
    For i = 0 To l.length - 1
        s = s & " " & l.Item(i).nodeName
    Next
    Lg s & " " & E()
    Set l = n.childNodes
    Lg "list item(99) " & Desc(l.Item(99)) & " " & E()
    l.reset
    Lg "nextNode " & Desc(l.nextNode) & " " & Desc(l.nextNode)
    ' save, load
    Kill App.Path & "\s1.xml"
    Err.Clear
    d.save App.Path & "\s1.xml"
    Lg "save " & E()
    f = FreeFile
    Open App.Path & "\s1.xml" For Binary As #f
    ReDim b(LOF(f) - 1)
    Get #f, , b
    Close #f
    s = ""
    For i = 0 To 40
        s = s & Right$("0" & Hex(b(i)), 2)
    Next
    Lg "saved " & (UBound(b) + 1) & " " & s
    d2.save App.Path & "\s2.xml"
    Lg "save2 " & E()
    Open App.Path & "\s2.xml" For Binary As #f
    ReDim b(LOF(f) - 1)
    Get #f, , b
    Close #f
    Lg "saved2 [" & Esc(StrConv(b, vbUnicode)) & "]"
    Set d2 = New DOMDocument
    d2.async = False
    ok = d2.Load(App.Path & "\s1.xml")
    Lg "load " & ok & " " & E() & " same=" & (d2.xml = d.xml) & " url=" & (d2.url <> "")
    ok = d2.Load(App.Path & "\none.xml")
    Lg "load none " & ok & " " & E() & " err=" & Hex(d2.parseError.errorCode) & " reason=[" & Esc(d2.parseError.reason) & "]"
    ' parse errors
    ok = d2.loadXML("<a><b></a>")
    With d2.parseError
        Lg "bad1 " & ok & " " & Hex(.errorCode) & " line=" & .Line & " pos=" & .linepos & " fpos=" & .filepos & " src=[" & Esc(.srcText) & "] reason=[" & Esc(.reason) & "]"
    End With
    Lg "after bad xml=[" & Esc(d2.xml) & "] de=" & Desc(d2.documentElement)
    ok = d2.loadXML("")
    Lg "bad2 " & ok & " " & Hex(d2.parseError.errorCode) & " reason=[" & Esc(d2.parseError.reason) & "]"
    ok = d2.loadXML("<a x='1' x='2'/>")
    Lg "bad3 " & ok & " " & Hex(d2.parseError.errorCode) & " reason=[" & Esc(d2.parseError.reason) & "]"
    ok = d2.loadXML("<a>&nope;</a>")
    Lg "bad4 " & ok & " " & Hex(d2.parseError.errorCode) & " reason=[" & Esc(d2.parseError.reason) & "]"
    ok = d2.loadXML("<a>x</a><b/>")
    Lg "bad5 " & ok & " " & Hex(d2.parseError.errorCode) & " reason=[" & Esc(d2.parseError.reason) & "]"
    ok = d2.loadXML("text")
    Lg "bad6 " & ok & " " & Hex(d2.parseError.errorCode) & " reason=[" & Esc(d2.parseError.reason) & "]"
    ' whitespace and entities
    d2.preserveWhiteSpace = True
    ok = d2.loadXML("<a>" & vbCrLf & "  <b> x &#65;&#x42;&lt;&gt;&quot;&apos; </b>" & vbCrLf & "</a>")
    Lg "pws " & ok & " childs=" & d2.documentElement.childNodes.length & " xml=[" & Esc(d2.xml) & "] text=[" & Esc(d2.Text) & "]"
    d2.preserveWhiteSpace = False
    ok = d2.loadXML("<a>" & vbCrLf & "  <b> x &#65;&#x42;&lt;&gt;&quot;&apos; </b>" & vbCrLf & "</a>")
    Lg "nows " & ok & " childs=" & d2.documentElement.childNodes.length & " xml=[" & Esc(d2.xml) & "] text=[" & Esc(d2.Text) & "]"
    ok = d2.loadXML("<?xml version=""1.0"" encoding=""UTF-8"" standalone=""yes""?><a>" & ChrW(233) & "</a>")
    Lg "decl " & ok & " " & E() & " xml=[" & Esc(Replace(d2.xml, ChrW(233), "<e-acute>")) & "] code=" & AscW(d2.documentElement.Text) & " first=" & Desc(d2.firstChild) & " " & Esc(d2.firstChild.xml)
    ok = d2.loadXML("<a><![CDATA[1]]>2<!--x-->3</a>")
    Lg "cdata text=[" & d2.documentElement.Text & "] tv=[" & d2.documentElement.nodeTypedValue & "]"
    ' typed values
    ok = d2.loadXML("<a xmlns:dt=""urn:schemas-microsoft-com:datatypes""><n dt:dt=""int"">42</n><f dt:dt=""float"">1.5</f><b dt:dt=""boolean"">1</b><x dt:dt=""bin.base64"">QUJD</x></a>")
    Set n = d2.documentElement.firstChild
    v = n.nodeTypedValue
    Lg "typed int " & TypeName(v) & " " & v & " dataType=" & n.dataType & " " & E()
    v = d2.documentElement.childNodes(1).nodeTypedValue
    Lg "typed float " & TypeName(v) & " " & v
    v = d2.documentElement.childNodes(2).nodeTypedValue
    Lg "typed bool " & TypeName(v) & " " & v
    v = d2.documentElement.childNodes(3).nodeTypedValue
    Lg "typed bin " & TypeName(v) & " " & UBound(v) & " " & E()
    n.dataType = "string"
    Lg "set dataType " & E() & " " & n.dataType
    Set n = d2.createElement("bin")
    n.dataType = "bin.hex"
    b = StrConv("AZ", vbFromUnicode)
    n.nodeTypedValue = b
    Lg "bin.hex " & E() & " xml=[" & n.xml & "]"
    ' errors of members
    Lg "nodeTypeString doc=" & d.nodeTypeString & " " & d.nodeName & " " & IsNull(d.nodeValue)
    d.documentElement.nodeValue = "x"
    Lg "set nodeValue el " & E()
    Set n = d.createNode(99, "a", "")
    Lg "createNode 99 " & E()
    Set n = d.createElement("")
    Lg "createElement empty " & E()
    Set n = d.createElement("a b")
    Lg "createElement space " & E()
    ' text nodes made by createNode and given typed values (the DXVBMessenger server of the SDK)
    Set n = d.createNode(NODE_TEXT, vbNullString, vbNullString)
    n.nodeTypedValue = True
    s = n.xml & "|"
    n.nodeTypedValue = 42
    s = s & n.xml & "|"
    n.nodeTypedValue = 1.5
    s = s & n.xml & "|"
    n.nodeTypedValue = "a&b"
    Lg "textnode " & s & n.xml & " " & E() & " " & Desc(n) & " " & TypeName(n.nodeTypedValue)
    Set el = d.createNode(NODE_ELEMENT, "Row", vbNullString)
    el.appendChild n
    Lg "row " & el.xml & " " & (el.childNodes(0).nodeTypedValue = "a&b") & " " & E()
    Lg "end"
    Close #fo
End Sub
