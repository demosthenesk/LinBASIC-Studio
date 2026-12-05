VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "H"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
' every event of the SAX reader into the log of M, with where the locator is
Implements IVBSAXContentHandler
Implements IVBSAXErrorHandler
Implements IVBSAXLexicalHandler
Implements IVBSAXDTDHandler
Public StopAt As String
Public Changes As Boolean
Private mLoc As IVBSAXLocator

Private Function At() As String
    If mLoc Is Nothing Then At = "" Else At = " @" & mLoc.lineNumber & "," & mLoc.columnNumber
End Function

Private Property Set IVBSAXContentHandler_documentLocator(ByVal RHS As MSXML2.IVBSAXLocator)
    Set mLoc = RHS
    LogIt "documentLocator " & TypeName(RHS)
End Property
Private Sub IVBSAXContentHandler_startDocument()
    LogIt "startDocument" & At()
End Sub
Private Sub IVBSAXContentHandler_endDocument()
    LogIt "endDocument" & At()
End Sub
Private Sub IVBSAXContentHandler_startPrefixMapping(strPrefix As String, strURI As String)
    LogIt "startPrefixMapping [" & strPrefix & "] [" & strURI & "]" & At()
End Sub
Private Sub IVBSAXContentHandler_endPrefixMapping(strPrefix As String)
    LogIt "endPrefixMapping [" & strPrefix & "]" & At()
End Sub
Private Sub IVBSAXContentHandler_startElement(strNamespaceURI As String, strLocalName As String, strQName As String, ByVal oAttributes As MSXML2.IVBSAXAttributes)
    Dim i As Long, s As String
    s = "startElement [" & strNamespaceURI & "] [" & strLocalName & "] [" & strQName & "] " & oAttributes.length & At()
    For i = 0 To oAttributes.length - 1
        s = s & vbCrLf & "    attr " & i & " [" & oAttributes.getURI(i) & "] [" & oAttributes.getLocalName(i) & "] [" & _
            oAttributes.getQName(i) & "] [" & Vis(oAttributes.getValue(i)) & "] " & oAttributes.getType(i)
    Next
    LogIt s
    If strLocalName = StopAt Then Err.Raise 5000, "H", "stopped at " & strLocalName
    If Changes Then strLocalName = "changed"
End Sub
Private Sub IVBSAXContentHandler_endElement(strNamespaceURI As String, strLocalName As String, strQName As String)
    LogIt "endElement [" & strNamespaceURI & "] [" & strLocalName & "] [" & strQName & "]" & At()
End Sub
Private Sub IVBSAXContentHandler_characters(strChars As String)
    LogIt "characters [" & Vis(strChars) & "]" & At()
End Sub
Private Sub IVBSAXContentHandler_ignorableWhitespace(strChars As String)
    LogIt "ignorableWhitespace [" & Vis(strChars) & "]" & At()
End Sub
Private Sub IVBSAXContentHandler_processingInstruction(strTarget As String, strData As String)
    LogIt "processingInstruction [" & strTarget & "] [" & Vis(strData) & "]" & At()
End Sub
Private Sub IVBSAXContentHandler_skippedEntity(strName As String)
    LogIt "skippedEntity [" & strName & "]" & At()
End Sub

Private Sub IVBSAXErrorHandler_error(ByVal oLocator As MSXML2.IVBSAXLocator, strErrorMessage As String, ByVal nErrorCode As Long)
    LogIt "error " & Hex$(nErrorCode) & " [" & Vis(strErrorMessage) & "] @" & oLocator.lineNumber & "," & oLocator.columnNumber
End Sub
Private Sub IVBSAXErrorHandler_fatalError(ByVal oLocator As MSXML2.IVBSAXLocator, strErrorMessage As String, ByVal nErrorCode As Long)
    LogIt "fatalError " & Hex$(nErrorCode) & " [" & Vis(strErrorMessage) & "] @" & oLocator.lineNumber & "," & oLocator.columnNumber
End Sub
Private Sub IVBSAXErrorHandler_ignorableWarning(ByVal oLocator As MSXML2.IVBSAXLocator, strErrorMessage As String, ByVal nErrorCode As Long)
    LogIt "ignorableWarning " & Hex$(nErrorCode) & " [" & Vis(strErrorMessage) & "]"
End Sub

Private Sub IVBSAXLexicalHandler_comment(strChars As String)
    LogIt "comment [" & Vis(strChars) & "]" & At()
End Sub
Private Sub IVBSAXLexicalHandler_startCDATA()
    LogIt "startCDATA" & At()
End Sub
Private Sub IVBSAXLexicalHandler_endCDATA()
    LogIt "endCDATA" & At()
End Sub
Private Sub IVBSAXLexicalHandler_startDTD(strName As String, strPublicId As String, strSystemId As String)
    LogIt "startDTD [" & strName & "] [" & strPublicId & "] [" & strSystemId & "]"
End Sub
Private Sub IVBSAXLexicalHandler_endDTD()
    LogIt "endDTD"
End Sub
Private Sub IVBSAXLexicalHandler_startEntity(strName As String)
    LogIt "startEntity [" & strName & "]"
End Sub
Private Sub IVBSAXLexicalHandler_endEntity(strName As String)
    LogIt "endEntity [" & strName & "]"
End Sub

Private Sub IVBSAXDTDHandler_notationDecl(strName As String, strPublicId As String, strSystemId As String)
    LogIt "notationDecl [" & strName & "]"
End Sub
Private Sub IVBSAXDTDHandler_unparsedEntityDecl(strName As String, strPublicId As String, strSystemId As String, strNotationName As String)
    LogIt "unparsedEntityDecl [" & strName & "]"
End Sub
