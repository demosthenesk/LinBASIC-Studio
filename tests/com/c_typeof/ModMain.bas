Attribute VB_Name = "ModMain"
Option Explicit
' Phase 15 oracle: TypeOf x Is Lib.IFace / Lib.Class of a type library (QueryInterface)
Sub Main()
    Dim f As Integer, o As Object, e As Object, h As New Handler, n As Object, c As New Collection
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Set o = CreateObject("MSXML2.DOMDocument")
    o.loadXML "<a><b/></a>"
    Set e = o.documentElement
    Print #f, "doc", TypeOf o Is MSXML2.IXMLDOMDocument, TypeOf o Is MSXML2.DOMDocument, TypeOf o Is MSXML2.IXMLDOMElement, TypeOf o Is MSXML2.IXMLDOMNode, TypeOf o Is Object
    Print #f, "elem", TypeOf e Is MSXML2.IXMLDOMDocument, TypeOf e Is MSXML2.IXMLDOMElement, TypeOf e Is MSXML2.IXMLDOMNode
    Set n = h
    Print #f, "ours", TypeOf n Is MSXML2.IVBSAXContentHandler, TypeOf n Is MSXML2.IVBSAXErrorHandler, TypeOf n Is Handler, TypeOf n Is MSXML2.IXMLDOMNode
    Set n = c
    Print #f, "coll", TypeOf n Is MSXML2.IXMLDOMNode, TypeOf n Is Collection
    Set n = Nothing
    Dim b As Boolean
    On Error Resume Next
    b = TypeOf n Is MSXML2.IXMLDOMNode
    Print #f, "nothing1", b, Err.Number
    Err.Clear: b = True
    b = TypeOf n Is Collection
    Print #f, "nothing2", b, Err.Number
    Err.Clear: b = True
    b = TypeOf n Is Object
    Print #f, "nothing3", b, Err.Number
    Err.Clear: b = True
    b = TypeOf n Is Handler
    Print #f, "nothing4", b, Err.Number
    Err.Clear
    On Error GoTo 0
    Close #f
End Sub
