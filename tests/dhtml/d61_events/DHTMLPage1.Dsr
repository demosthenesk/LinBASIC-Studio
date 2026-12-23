VERSION 5.00
Begin {90290CCD-F27D-11D0-8031-00C04FB6C701} DHTMLPage1 
   ClientHeight    =   4110
   ClientLeft      =   1815
   ClientTop       =   1545
   ClientWidth     =   7215
   _ExtentX        =   12726
   _ExtentY        =   7250
   SourceFile      =   ""
   BuildFile       =   ""
   BuildMode       =   0
   TypeLibCookie   =   12
   AsyncLoad       =   0   'False
   id              =   "DHTMLPage1"
   ShowBorder      =   -1  'True
   ShowDetail      =   -1  'True
   AbsPos          =   0   'False
   HTMLDocument    =   "DHTMLPage1.dsx":0000
End
Attribute VB_Name = "DHTMLPage1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Private nSpan As Integer

Private Sub L(s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\dhlog.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function FileOf(ByVal u As String) As String
    Dim p As Long
    p = InStrRev(u, "/")
    If InStrRev(u, "\") > p Then p = InStrRev(u, "\")
    FileOf = Mid$(u, p + 1)
End Function

Private Sub DHTMLPage_Initialize()
    L "Initialize"
End Sub

Private Sub DHTMLPage_Load()
    On Error Resume Next
    L "Load " & Document.readyState & " " & Document.documentMode & " " & Document.All.length & " " & Document.body.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Load Go1 " & (Go1 Is Nothing)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Load Button1 " & (Button1 Is Nothing)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Sub

Private Function Go1_onclick() As Boolean
    On Error Resume Next
    L "Go1_onclick " & Document.readyState
    L "Load " & Document.Title & " | " & TypeName(Document) & " | " & TypeName(BaseWindow) & " | " & TypeName(Me)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Button1 " & TypeName(Button1) & " " & Button1.Value & " " & Button1.tagName & " " & Button1.id & " " & Button1.Type
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Text1 " & Text1.Value
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Text1.Value = "xyz"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Text1 " & Text1.Value
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "P1 " & P1.innerText & "|" & P1.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Span1.innerText = "changed"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "P1 " & P1.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Div1.Style.Color = "blue"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Div1 " & Div1.Style.Color & " | " & Div1.Style.cssText & " | " & TypeName(Div1.Style)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "all " & Document.All.length & " " & Document.getElementById("Sel1").selectedIndex & " " & TypeName(Document.All)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Sel1 " & Sel1.Value & " " & Sel1.Options.length
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "loc " & FileOf(BaseWindow.location.href) & " " & FileOf(Document.URL)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "same " & (BaseWindow.Document Is Document)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Button1.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Button1.FireEvent "onmouseover"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Span1.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Span1.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Check1.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Check1 " & Check1.Checked
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Link1.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    PutProperty Document, "k1", "v1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    PutProperty Document, "k2", 42
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "cookie " & GetProperty(Document, "k1") & " " & GetProperty(Document, "k2") & " [" & GetProperty(Document, "none") & "]"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "end"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Function

Private Sub DHTMLPage_Unload()
    L "Unload"
End Sub

Private Sub DHTMLPage_Terminate()
    L "Terminate"
End Sub

Private Function Button1_onclick() As Boolean
    L "Button1_onclick " & DHTMLEvent.srcElement.id & " " & DHTMLEvent.Type & " " & TypeName(DHTMLEvent)
End Function

Private Sub Button1_onmouseover()
    L "Button1_onmouseover " & DHTMLEvent.Type
End Sub

Private Function Span1_onclick() As Boolean
    nSpan = nSpan + 1
    L "Span1_onclick " & DHTMLEvent.srcElement.id & " " & nSpan
    If nSpan = 2 Then DHTMLEvent.cancelBubble = True
End Function

Private Function P1_onclick() As Boolean
    L "P1_onclick " & DHTMLEvent.srcElement.id
End Function

Private Function Document_onclick() As Boolean
    L "Document_onclick " & DHTMLEvent.srcElement.id
End Function

Private Function Check1_onclick() As Boolean
    L "Check1_onclick " & Check1.Checked
End Function

Private Function Link1_onclick() As Boolean
    L "Link1_onclick"
End Function

Private Sub BaseWindow_onload()
    L "BaseWindow_onload " & Document.readyState
End Sub

Private Sub Document_onreadystatechange()
    L "Document_onreadystatechange " & Document.readyState
End Sub
