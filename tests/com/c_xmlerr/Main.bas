Attribute VB_Name = "ModMain"
Option Explicit
' c_xmlerr: the errors of MSXML (msxml3.dll, msxml6.dll) a VB6 program gets - Number, Description, Source, HelpFile,
' HelpContext - by late binding (As Object) and by early binding (As MSXML2.DOMDocument ...): VB6 + Microsoft's MSXML
' on Win7-32 (VB-TESTS/DEV-COM438b/xmlerr); on Linux the runtime's own MSXML (runtime/xml.c) must give the same
Private f As Integer

Private Function Vis(ByVal s As String) As String
    s = Replace(s, vbCr, "<CR>")
    s = Replace(s, vbLf, "<LF>")
    s = Replace(s, vbTab, "<TAB>")
    Vis = s
End Function

Private Sub ShowErr(ByVal what As String)
    Print #f, what & ": " & Err.Number & " [" & Vis(Err.Description) & "] src [" & Err.Source & "] help [" & Err.HelpFile & "] " & Err.HelpContext
    Err.Clear
End Sub

Private Sub Late(ByVal prog As String, ByVal tag As String)
    Dim d As Object, n As Object, x As Variant, e As Object, t As Object, d2 As Object
    On Error Resume Next
    Set d = CreateObject(prog)
    ShowErr tag & " create"
    d.async = False
    x = d.loadXML("<a><b x='1'/><c>t</c></a>")
    ShowErr tag & " load " & x
    Set e = d.documentElement
    Set n = d.selectSingleNode("a[")
    ShowErr tag & " xslpattern a["
    Set n = d.selectNodes("//")
    ShowErr tag & " xslpattern //"
    Set n = d.selectNodes("a]")
    ShowErr tag & " xslpattern a]"
    Set n = d.selectNodes("@@")
    ShowErr tag & " xslpattern @@"
    Set n = d.selectNodes("")
    ShowErr tag & " xslpattern empty"
    d.setProperty "SelectionLanguage", "XPath"
    ShowErr tag & " setProperty xpath"
    Set n = d.selectSingleNode("a[")
    ShowErr tag & " xpath a["
    Set n = d.selectNodes("//")
    ShowErr tag & " xpath //"
    Set n = d.selectNodes("a]")
    ShowErr tag & " xpath a]"
    Set n = d.selectNodes("foo(")
    ShowErr tag & " xpath foo("
    Set n = d.selectNodes("nope()")
    ShowErr tag & " xpath nope()"
    Set n = d.selectNodes("a[@")
    ShowErr tag & " xpath a[@"
    Set n = d.selectNodes("")
    ShowErr tag & " xpath empty"
    Set n = d.selectNodes("x:a")
    ShowErr tag & " xpath x:a"
    d.setProperty "SelectionLanguage", "Nope"
    ShowErr tag & " setProperty SelectionLanguage Nope"
    d.setProperty "NopeProp", 1
    ShowErr tag & " setProperty NopeProp"
    x = d.getProperty("NopeProp")
    ShowErr tag & " getProperty NopeProp"
    Set n = d.createElement("1bad")
    ShowErr tag & " createElement 1bad"
    Set n = d.createElement("")
    ShowErr tag & " createElement empty"
    Set n = d.createAttribute("a b")
    ShowErr tag & " createAttribute a b"
    Set n = d.createNode(99, "x", "")
    ShowErr tag & " createNode 99"
    Set n = d.createProcessingInstruction("xml", "version='1.0'")
    ShowErr tag & " createPI xml"
    d.nopeMember
    ShowErr tag & " nope"
    x = e.getAttribute("x")
    ShowErr tag & " getAttribute " & x
    x = e.getAttribute("missing")
    ShowErr tag & " getAttribute missing " & IsNull(x)
    e.removeChild d
    ShowErr tag & " removeChild doc"
    e.removeChild e
    ShowErr tag & " removeChild self"
    e.removeChild Nothing
    ShowErr tag & " removeChild Nothing"
    x = d.transformNode(Nothing)
    ShowErr tag & " transformNode Nothing"
    x = d.transformNode(e)
    ShowErr tag & " transformNode not xsl"
    e.appendChild d
    ShowErr tag & " appendChild doc"
    e.appendChild e
    ShowErr tag & " appendChild self"
    e.firstChild.appendChild e
    ShowErr tag & " appendChild ancestor"
    e.appendChild Nothing
    ShowErr tag & " appendChild Nothing"
    e.childNodes(1).firstChild.appendChild d.createElement("z")
    ShowErr tag & " appendChild to text"
    d.appendChild d.createElement("second")
    ShowErr tag & " appendChild second root"
    d.appendChild d.createTextNode("t")
    ShowErr tag & " appendChild text to doc"
    e.insertBefore d.createElement("y"), d
    ShowErr tag & " insertBefore ref doc"
    e.replaceChild d.createElement("y"), d
    ShowErr tag & " replaceChild not child"
    Set n = d.selectNodes("//b").Item(5)
    ShowErr tag & " item 5 " & (n Is Nothing)
    x = e.childNodes.Item("x")
    ShowErr tag & " item x"
    Set n = e.childNodes.Item(-1)
    ShowErr tag & " item -1 " & (n Is Nothing)
    e.nodeValue = "v"
    ShowErr tag & " elem nodeValue"
    d.nodeValue = "v"
    ShowErr tag & " doc nodeValue"
    e.Text = Nothing
    ShowErr tag & " text Nothing"
    e.dataType = "nope"
    ShowErr tag & " dataType nope"
    e.dataType = "int"
    ShowErr tag & " dataType int"
    e.nodeTypedValue = "abc"
    ShowErr tag & " nodeTypedValue abc"
    x = e.Attributes.removeNamedItem("nope") Is Nothing
    ShowErr tag & " removeNamedItem nope " & x
    e.setAttribute "1x", "v"
    ShowErr tag & " setAttribute 1x"
    e.setAttribute "", "v"
    ShowErr tag & " setAttribute empty"
    d.setAttribute "x", "v"
    ShowErr tag & " doc setAttribute"
    x = d.Load("Z:\nope\none.xml")
    ShowErr tag & " load missing " & x & " " & d.parseError.errorCode
    x = d.loadXML("<a>")
    ShowErr tag & " loadXML bad " & x & " " & d.parseError.errorCode
    x = d.loadXML("<a><b/></a>")
    d.Save "Z:\nope\none.xml"
    ShowErr tag & " save bad path"
    d.validate
    ShowErr tag & " validate"
    Set d.documentElement = d.createTextNode("x")
    ShowErr tag & " documentElement text"
    Set d.documentElement = Nothing
    ShowErr tag & " documentElement Nothing"
    Set t = CreateObject(Replace(prog, "DOMDocument", "XSLTemplate"))
    Set t.stylesheet = d
    ShowErr tag & " stylesheet not free-threaded"
    Set d2 = CreateObject(Replace(prog, "DOMDocument", "FreeThreadedDOMDocument"))
    d2.async = False
    d2.loadXML "<a/>"
    Set t.stylesheet = d2
    ShowErr tag & " stylesheet not xsl"
    x = d.cloneNode(True).xml
    ShowErr tag & " clone ok"
    d.async = "x"
    ShowErr tag & " async x"
    x = d.parseError.nope
    ShowErr tag & " parseError nope"
    x = e.selectNodes("b").Item(0).nope
    ShowErr tag & " node nope"
    x = e.Attributes.getNamedItem("x").nope
    ShowErr tag & " attr nope"
    x = d.selectNodes(12)
    ShowErr tag & " selectNodes 12"
    x = d.createElement()
    ShowErr tag & " createElement no arg"
    x = d.createElement("a", "b")
    ShowErr tag & " createElement 2 args"
End Sub

Private Sub Early()
    Dim d As MSXML2.DOMDocument, n As MSXML2.IXMLDOMNode, e As MSXML2.IXMLDOMElement, x As Variant
    On Error Resume Next
    Set d = New MSXML2.DOMDocument
    d.async = False
    x = d.loadXML("<a><b x='1'/><c>t</c></a>")
    Set e = d.documentElement
    Set n = d.selectSingleNode("a[")
    ShowErr "early xslpattern a["
    d.setProperty "NopeProp", 1
    ShowErr "early setProperty NopeProp"
    Set n = d.createElement("1bad")
    ShowErr "early createElement 1bad"
    e.removeChild d
    ShowErr "early removeChild doc"
    x = d.transformNode(Nothing)
    ShowErr "early transformNode Nothing"
    e.appendChild d
    ShowErr "early appendChild doc"
    e.appendChild e
    ShowErr "early appendChild self"
    e.nodeValue = "v"
    ShowErr "early elem nodeValue"
    e.dataType = "nope"
    ShowErr "early dataType nope"
    d.Save "Z:\nope\none.xml"
    ShowErr "early save bad path"
    x = e.childNodes.Item("x")
    ShowErr "early item x"
End Sub

Sub Main()
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Late "MSXML2.DOMDocument", "3"
    Late "MSXML2.DOMDocument.6.0", "6"
    Early
    Close #f
End Sub
