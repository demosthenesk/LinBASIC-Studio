Attribute VB_Name = "ModMain"
Option Explicit
' c_typeof6: TypeOf x Is MSXML2.<name> of every object of MSXML against every name of its type library: VB6 asks the
' object for the interface (QueryInterface), for a coclass its default interface (VB6 + MSXML on Win7-32,
' VB-TESTS/DEV-COM438b/typeof6: there also the QueryInterface VB6 made for each name, and TypeName)
' (Microsoft XML, v6.0)
Private f As Integer
Private Function T(o As Object, ByVal i As Long) As String
    Dim b As Boolean
    On Error Resume Next
    Select Case i
    Case 0: b = TypeOf o Is MSXML2.DOMDocument60
    Case 1: b = TypeOf o Is MSXML2.FreeThreadedDOMDocument60
    Case 2: b = TypeOf o Is MSXML2.IXMLDOMDocument
    Case 3: b = TypeOf o Is MSXML2.IXMLDOMDocument2
    Case 4: b = TypeOf o Is MSXML2.IXMLDOMDocument3
    Case 5: b = TypeOf o Is MSXML2.IXMLDOMNode
    Case 6: b = TypeOf o Is MSXML2.IXMLDOMElement
    Case 7: b = TypeOf o Is MSXML2.IXMLDOMParseError
    Case 8: b = TypeOf o Is MSXML2.IXMLDOMParseError2
    Case 9: b = TypeOf o Is MSXML2.IXMLDOMSchemaCollection
    Case 10: b = TypeOf o Is MSXML2.IXMLDOMSchemaCollection2
    Case 11: b = TypeOf o Is MSXML2.XMLSchemaCache60
    Case 12: b = TypeOf o Is MSXML2.IXSLTemplate
    Case 13: b = TypeOf o Is MSXML2.XSLTemplate60
    Case 14: b = TypeOf o Is MSXML2.IXMLHTTPRequest
    Case 15: b = TypeOf o Is MSXML2.XMLHTTP60
    Case 16: b = TypeOf o Is MSXML2.IServerXMLHTTPRequest
    Case 17: b = TypeOf o Is MSXML2.IServerXMLHTTPRequest2
    Case 18: b = TypeOf o Is MSXML2.ServerXMLHTTP60
    Case 19: b = TypeOf o Is MSXML2.IXMLDOMNodeList
    Case 20: b = TypeOf o Is MSXML2.IXMLDOMSelection
    Case 21: b = TypeOf o Is MSXML2.IVBSAXXMLReader
    Case 22: b = TypeOf o Is MSXML2.SAXXMLReader60
    Case 23: b = TypeOf o Is MSXML2.IMXWriter
    Case 24: b = TypeOf o Is MSXML2.MXXMLWriter60
    End Select
    If Err.Number Then T = "E" & Err.Number: Exit Function
    T = IIf(b, "T", "-")
End Function
Private Sub Row(ByVal what As String, o As Object)
    Dim i As Long, s As String
    If o Is Nothing Then Print #f, what & " Nothing": Exit Sub
    For i = 0 To 24: s = s & T(o, i): Next
    Print #f, Left$(what & Space$(12), 12) & s
End Sub
Sub Main()
    Dim d As Object, e As Object, ft As Object, o As Object
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error Resume Next
    Set d = CreateObject("MSXML2.DOMDocument.6.0")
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
    Set o = CreateObject("MSXML2.DOMDocument.6.0")
    o.async = False
    o.validateOnParse = False
    o.setProperty "ProhibitDTD", False: o.loadXML "<?xml version=""1.0""?><!DOCTYPE a [<!ENTITY e ""x"">]><a>&e;</a>"
    Row "xmldecl", o.childNodes(0)
    Row "doctype", o.doctype
    Row "entref", o.documentElement.firstChild
    Set ft = CreateObject("MSXML2.FreeThreadedDOMDocument.6.0")
    ft.async = False
    ft.loadXML "<x:stylesheet version=""1.0"" xmlns:x=""http://www.w3.org/1999/XSL/Transform""><x:template match=""/""><r/></x:template></x:stylesheet>"
    Row "ftdoc", ft
    Set o = CreateObject("MSXML2.XSLTemplate.6.0")
    Row "template", o
    Set o.stylesheet = ft
    Row "processor", o.createProcessor()
    Set o = CreateObject("MSXML2.XMLSchemaCache.6.0")
    Row "schemas", o
    Row "xmlhttp", CreateObject("MSXML2.XMLHTTP.6.0")
    Row "srvhttp", CreateObject("MSXML2.ServerXMLHTTP.6.0")
    Row "saxreader", CreateObject("MSXML2.SAXXMLReader.6.0")
    Row "mxwriter", CreateObject("MSXML2.MXXMLWriter.6.0")
    If Err.Number Then Print #f, "err " & Err.Number & " " & Err.Description
    Set d = CreateObject("MSXML2.DOMDocument")
    Row "doc3", d
    Row "ft3", CreateObject("MSXML2.FreeThreadedDOMDocument")
    Close #f
End Sub
