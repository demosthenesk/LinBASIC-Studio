Attribute VB_Name = "ModMain"
Option Explicit
' Phase 15.3 oracle: New / As New of a class of a type library, GetObject, typed (early bound) variables,
' Implements of an interface of a type library (the SAX handler of MSXML calls our class through its vtable)
Sub Main()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error GoTo bad
    Dim d As MSXML2.DOMDocument, a As New MSXML2.DOMDocument, g As Object, n As MSXML2.IXMLDOMNode
    Set d = New MSXML2.DOMDocument
    Print #f, "new", TypeName(d), d.loadXML("<r k='5'>1</r>"), d.documentElement.Text
    Set n = d.documentElement
    Print #f, "typed", n.nodeName, n.Attributes.length, n.Attributes(0).nodeValue, TypeName(n)
    Print #f, "auto", a Is Nothing, TypeName(a), a.loadXML("<q/>")
    Set g = GetObject("", "MSXML2.DOMDocument")
    Print #f, "get1", TypeName(g)
    On Error Resume Next
    Set g = GetObject(, "NoSuch.App")
    Print #f, "get2", Err.Number, Err.Description
    Err.Clear
    Set g = GetObject("C:\nofile.xyz")
    Print #f, "get3", Err.Number, Err.Description
    Err.Clear
    On Error GoTo bad
    Dim r As New SAXXMLReader, h As New Handler, e As New ErrHandler
    Set r.contentHandler = h
    Set r.errorHandler = e
    r.parse "<a x='1' y='2'><b>hi</b><c/></a>"
    Print #f, "sax", h.Log
    On Error Resume Next
    r.parse "<a><b></a>"
    Print #f, "saxerr", Err.Number <> 0, e.Log
    Err.Clear
    h.Log = ""
    h.StopAt = "b"
    r.parse "<a><b>x</b><c/></a>"
    Print #f, "stop", Err.Number, Err.Description, h.Log
    Close #f
    Exit Sub
bad:
    Print #f, "bad", Err.Number, Err.Description
    Close #f
End Sub
