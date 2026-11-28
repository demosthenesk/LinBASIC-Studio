VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Handler"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Implements IVBSAXContentHandler
Public Log As String
Public StopAt As String
Private Property Set IVBSAXContentHandler_documentLocator(ByVal RHS As MSXML2.IVBSAXLocator)
    Log = Log & "loc;"
End Property
Private Sub IVBSAXContentHandler_startDocument()
    Log = Log & "sd;"
End Sub
Private Sub IVBSAXContentHandler_endDocument()
    Log = Log & "ed;"
End Sub
Private Sub IVBSAXContentHandler_startPrefixMapping(strPrefix As String, strURI As String)
End Sub
Private Sub IVBSAXContentHandler_endPrefixMapping(strPrefix As String)
End Sub
Private Sub IVBSAXContentHandler_startElement(strNamespaceURI As String, strLocalName As String, strQName As String, ByVal oAttributes As MSXML2.IVBSAXAttributes)
    Dim i As Integer
    Log = Log & "<" & strLocalName
    For i = 0 To oAttributes.length - 1
        Log = Log & " " & oAttributes.getLocalName(i) & "=" & oAttributes.getValue(i)
    Next
    Log = Log & ";"
    If strLocalName = StopAt Then Err.Raise 5000, "Handler", "stopped at " & strLocalName
End Sub
Private Sub IVBSAXContentHandler_endElement(strNamespaceURI As String, strLocalName As String, strQName As String)
    Log = Log & "/" & strLocalName & ";"
End Sub
Private Sub IVBSAXContentHandler_characters(strChars As String)
    Log = Log & "c:" & strChars & ";"
End Sub
Private Sub IVBSAXContentHandler_ignorableWhitespace(strChars As String)
End Sub
Private Sub IVBSAXContentHandler_processingInstruction(strTarget As String, strData As String)
End Sub
Private Sub IVBSAXContentHandler_skippedEntity(strName As String)
End Sub
