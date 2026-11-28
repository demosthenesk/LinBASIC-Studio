Attribute VB_Name = "ModMain"
Option Explicit
' Phase 15: named arguments on objects of COM bound late (IDispatch: the DISPIDs of the names)
Sub Main()
    Dim f As Integer, x As Object, re As Object, n As Object, v As Variant
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Set x = CreateObject("MSXML2.DOMDocument")
    Set n = x.createNode(Type:=1, Name:="item", namespaceURI:="")
    Print #f, "node", n.nodeName, n.nodeType
    Set n = x.createNode(1, namespaceURI:="", Name:="two")
    Print #f, "mixed", n.nodeName
    Set re = CreateObject("VBScript.RegExp")
    re.Pattern = "\d"
    re.Global = True
    Print #f, "replace", re.Replace(replaceVar:="#", sourceString:="a1b2")
    v = re
    Print #f, "variant", v.Replace(sourceString:="x9", replaceVar:="-")
    On Error Resume Next
    Print #f, re.Replace(NoSuch:="a", sourceString:="b")
    Print #f, "badname", Err.Number, Err.Description
    Err.Clear
    Print #f, re.NoMember(a:=1)
    Print #f, "badmember", Err.Number
    Err.Clear
    Close #f
End Sub
