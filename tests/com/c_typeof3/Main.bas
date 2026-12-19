Attribute VB_Name = "ModMain"
Option Explicit
' c_typeof3: TypeOf x Is MSXML2.<name> of every object of MSXML against every name of its type library: VB6 asks the
' object for the interface (QueryInterface), for a coclass its default interface (VB6 + MSXML on Win7-32,
' VB-TESTS/DEV-COM438b/typeof3: there also the QueryInterface VB6 made for each name, and TypeName)
' (Microsoft XML, v3.0)
Private f As Integer
Private Function T(o As Object, ByVal i As Long) As String
    Dim b As Boolean
    On Error Resume Next
    Select Case i
    Case 0: b = TypeOf o Is MSXML2.DOMDocument
    Case 1: b = TypeOf o Is MSXML2.DOMDocument26
    Case 2: b = TypeOf o Is MSXML2.DOMDocument30
    Case 3: b = TypeOf o Is MSXML2.FreeThreadedDOMDocument
    Case 4: b = TypeOf o Is MSXML2.FreeThreadedDOMDocument30
    Case 5: b = TypeOf o Is MSXML2.IXMLDOMDocument
    Case 6: b = TypeOf o Is MSXML2.IXMLDOMDocument2
    Case 7: b = TypeOf o Is MSXML2.IXMLDOMNode
    Case 8: b = TypeOf o Is MSXML2.IXMLDOMElement
    Case 9: b = TypeOf o Is MSXML2.IXMLDOMAttribute
    Case 10: b = TypeOf o Is MSXML2.IXMLDOMText
    Case 11: b = TypeOf o Is MSXML2.IXMLDOMCharacterData
    Case 12: b = TypeOf o Is MSXML2.IXMLDOMComment
    Case 13: b = TypeOf o Is MSXML2.IXMLDOMCDATASection
    Case 14: b = TypeOf o Is MSXML2.IXMLDOMProcessingInstruction
    Case 15: b = TypeOf o Is MSXML2.IXMLDOMDocumentFragment
    Case 16: b = TypeOf o Is MSXML2.IXMLDOMEntityReference
    Case 17: b = TypeOf o Is MSXML2.IXMLDOMDocumentType
    Case 18: b = TypeOf o Is MSXML2.IXMLDOMNodeList
    Case 19: b = TypeOf o Is MSXML2.IXMLDOMSelection
    Case 20: b = TypeOf o Is MSXML2.IXMLDOMNamedNodeMap
    Case 21: b = TypeOf o Is MSXML2.IXMLDOMParseError
    Case 22: b = TypeOf o Is MSXML2.IXMLDOMImplementation
    Case 23: b = TypeOf o Is MSXML2.IXTLRuntime
    Case 24: b = TypeOf o Is MSXML2.IXSLTemplate
    Case 25: b = TypeOf o Is MSXML2.XSLTemplate
    Case 26: b = TypeOf o Is MSXML2.XSLTemplate30
    Case 27: b = TypeOf o Is MSXML2.IXSLProcessor
    Case 28: b = TypeOf o Is MSXML2.IXMLDOMSchemaCollection
    Case 29: b = TypeOf o Is MSXML2.XMLSchemaCache
    Case 30: b = TypeOf o Is MSXML2.XMLSchemaCache30
    Case 31: b = TypeOf o Is MSXML2.IXMLHTTPRequest
    Case 32: b = TypeOf o Is MSXML2.XMLHTTP
    Case 33: b = TypeOf o Is MSXML2.XMLHTTP30
    Case 34: b = TypeOf o Is MSXML2.IServerXMLHTTPRequest
    Case 35: b = TypeOf o Is MSXML2.ServerXMLHTTP
    Case 36: b = TypeOf o Is MSXML2.ServerXMLHTTP30
    Case 37: b = TypeOf o Is MSXML2.IVBSAXXMLReader
    Case 38: b = TypeOf o Is MSXML2.SAXXMLReader
    Case 39: b = TypeOf o Is MSXML2.SAXXMLReader30
    Case 40: b = TypeOf o Is MSXML2.IMXWriter
    Case 41: b = TypeOf o Is MSXML2.MXXMLWriter
    Case 42: b = TypeOf o Is MSXML2.IVBSAXContentHandler
    Case 43: b = TypeOf o Is MSXML2.ISAXXMLReader
    End Select
    If Err.Number Then T = "E" & Err.Number: Exit Function
    T = IIf(b, "T", "-")
End Function
Private Sub Row(ByVal what As String, o As Object)
    Dim i As Long, s As String
    If o Is Nothing Then Print #f, what & " Nothing": Exit Sub
    For i = 0 To 43: s = s & T(o, i): Next
    Print #f, Left$(what & Space$(12), 12) & s
End Sub
Sub Main()
    Dim d As Object, e As Object, ft As Object, o As Object
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error Resume Next
    Set d = CreateObject("MSXML2.DOMDocument")
    d.async = False
    d.loadXML "<a q=""1""><b/>t<![CDATA[c]]><!--k--><?pi z?></a>"
    Set e = d.documentElement
    Row "doc", d
    Row "elem", e
    Row "attr", e.Attributes(0)
    Row "text", e.childNodes(1)
    Row "cdata", e.childNodes(2)
    Row "comment", e.childNodes(3)
    Row "pi", e.childNodes(4)
    Row "frag", d.createDocumentFragment()
    Row "nodelist", e.childNodes
    Row "selection", d.selectNodes("//b")
    Row "nnm", e.Attributes
    Row "parseerr", d.parseError
    Row "impl", d.implementation
    Set o = CreateObject("MSXML2.DOMDocument")
    o.async = False
    o.validateOnParse = False
    o.loadXML "<?xml version=""1.0""?><!DOCTYPE a [<!ENTITY e ""x"">]><a>&e;</a>"
    Row "xmldecl", o.childNodes(0)
    Row "doctype", o.doctype
    Row "entref", o.documentElement.firstChild
    Set ft = CreateObject("MSXML2.FreeThreadedDOMDocument")
    ft.async = False
    ft.loadXML "<x:stylesheet version=""1.0"" xmlns:x=""http://www.w3.org/1999/XSL/Transform""><x:template match=""/""><r/></x:template></x:stylesheet>"
    Row "ftdoc", ft
    Set o = CreateObject("MSXML2.XSLTemplate")
    Row "template", o
    Set o.stylesheet = ft
    Row "processor", o.createProcessor()
    Set o = CreateObject("MSXML2.XMLSchemaCache")
    Row "schemas", o
    Row "xmlhttp", CreateObject("MSXML2.XMLHTTP")
    Row "srvhttp", CreateObject("MSXML2.ServerXMLHTTP")
    Row "saxreader", CreateObject("MSXML2.SAXXMLReader")
    Row "mxwriter", CreateObject("MSXML2.MXXMLWriter")
    If Err.Number Then Print #f, "err " & Err.Number & " " & Err.Description
    Set d = CreateObject("MSXML2.DOMDocument.3.0")
    Row "doc30", d
    Set d = CreateObject("Microsoft.XMLDOM")
    Row "xmldom", d
    Set d = CreateObject("MSXML2.DOMDocument.6.0")
    Row "doc60", d
    Row "ft60", CreateObject("MSXML2.FreeThreadedDOMDocument.6.0")
    Close #f
End Sub
