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

Private c1Ret As Boolean, docRet As Boolean, inGo As Boolean

Private Sub L(s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\dhlog.txt" For Append As #f
    Print #f, s
    Close #f
End Sub


Private Sub DHTMLPage_Initialize()
    L "1 Initialize"
End Sub

Private Sub DHTMLPage_Load()
    On Error Resume Next
    L "1 Load " & Document.readyState & " " & TypeName(Me) & " " & DHTMLPage.Document.Title
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "1 Load ev " & (DHTMLEvent Is Nothing)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "1 Load ev2 " & TypeName(BaseWindow.event)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Sub

Private Sub DHTMLPage_Unload()
    L "1 Unload"
End Sub

Private Sub DHTMLPage_Terminate()
    L "1 Terminate"
End Sub

Private Sub T(ByVal o As Object, nm As String)
    On Error Resume Next
    L "tn " & nm & " " & TypeName(o)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Sub

Private Function Go1_onclick() As Boolean
    On Error Resume Next
    inGo = True
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Dim e As Object, n As Integer, s As String, x As Object
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    gPage1 = "set in page 1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    PutProperty Document, "k1", "from page 1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document, "Document"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.body, "body"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.All, "all"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.All(0), "all(0)"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.Forms, "forms"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.Forms(0), "forms(0)"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T F1.elements, "F1.elements"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Sel1.Options, "Sel1.options"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Sel1.Options(0), "Sel1.options(0)"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T P1, "P1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T B1, "B1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Span1, "Span1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Div1, "Div1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T A1, "A1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Img1, "Img1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Tab1, "Tab1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T R1, "R1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T D1, "D1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T U1, "U1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Li1, "Li1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T H1, "H1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T T1, "T1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T TA1, "TA1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T F1, "F1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T C1, "C1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Sel1, "Sel1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.parentWindow, "parentWindow"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T BaseWindow.location, "location"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T BaseWindow.navigator, "navigator"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T DHTMLEvent, "DHTMLEvent"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T DHTMLEvent.srcElement, "srcElement"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.createElement("OPTION"), "createElement OPTION"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Div1.Style, "style"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Div1.currentStyle, "currentStyle"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.styleSheets, "styleSheets"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Div1.childNodes, "childNodes"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Div1.firstChild, "firstChild"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Div1.Attributes, "attributes"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.documentElement, "documentElement"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.images, "images"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.links, "links"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Div1.children, "children"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Tab1.rows, "rows"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T Document.selection, "selection"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "doc " & Document.documentMode & " " & Document.compatMode & " " & Document.Title & " " & Document.bgColor
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "body " & Document.body.tagName & " " & Document.body.id
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    For Each e In Document.All
        n = n + 1
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
        s = s & e.tagName & IIf(e.id = "", "", "#" & e.id) & " "
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Next
    L "foreach " & n & " " & s
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "P1 " & P1.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "P1 text " & P1.innerText & "|" & P1.outerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Div1 " & Div1.Style.Color & " " & Div1.Style.FontSize & " " & Div1.Style.cssText & " " & Div1.className & "|" & Span1.className
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Div1.Style.FontSize = 30
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Div1 fs " & Div1.Style.FontSize
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Span1.Style.textDecorationUnderline = True
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Span1 u " & Span1.Style.textDecorationUnderline & " " & Span1.Style.textDecoration
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Span1.Style.textDecorationUnderline = False
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Span1 u " & Span1.Style.textDecorationUnderline & " [" & Span1.Style.textDecoration & "]"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Div1.Style.backgroundColor = "slateblue"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Div1 bg " & Div1.Style.backgroundColor
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Document.bgColor = "wheat"
    L "bgColor " & Document.bgColor
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Set x = Document.createElement("OPTION")
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    x.Text = "Added"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    x.Value = "ListItemValue"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Sel1.Options.Add x
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Sel1 " & Sel1.Options.length & " " & Sel1.Options(2).Text & " " & Sel1.Options(2).Value
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    P1.insertAdjacentHTML "beforeEnd", "<EM id=Em1>em</EM>"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "P1 " & P1.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    B1.innerHTML = ">This line will change.<<"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "B1 " & B1.innerHTML & " " & B1.innerText
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Div1.setAttribute "title", "tip"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Div1 title " & Div1.getAttribute("title") & " " & Div1.Title
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "D1 " & D1.cellIndex & " " & R1.cells.length & " " & Tab1.rows.length
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Li1 " & Li1.innerText & " " & U1.children.length
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "Img1 " & Img1.alt & " " & (Img1.src <> "")
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "TA1 " & TA1.Value
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "pw " & (Document.parentWindow Is BaseWindow) & " " & (BaseWindow.Document Is Document) & " " & (DHTMLPage.Document Is Document)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "event pw " & (Document.parentWindow.event Is Nothing) & " " & (DHTMLEvent Is BaseWindow.event)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "ev " & DHTMLEvent.Type & " " & DHTMLEvent.srcElement.id & " " & DHTMLEvent.button & " " & DHTMLEvent.keyCode & " " & DHTMLEvent.returnValue & " " & DHTMLEvent.cancelBubble
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Dim a As Integer, b As Integer
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    For a = 0 To 1
        For b = 0 To 1
            C1.Checked = False
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
            c1Ret = (a = 1)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
            docRet = (b = 1)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
            C1.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
            L "C1 " & c1Ret & " " & docRet & " -> " & C1.Checked
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
        Next
    Next
    For b = 0 To 1
        C2.Checked = False
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
        docRet = (b = 1)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
        C2.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
        L "C2 " & docRet & " -> " & C2.Checked
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Next
    docRet = False
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Set e = Document.createEventObject
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    e.keyCode = 65
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    K1.FireEvent "onkeypress", e
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    K1.FireEvent "onkeydown", e
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "K1 fire " & e.returnValue
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Sel1.FireEvent "onchange"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T1.focus
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    K1.focus
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "active " & Document.activeElement.id
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S1.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "after S1"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    inGo = False
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Function

Private Function Document_onclick() As Boolean
    If inGo Then L "Document_onclick " & DHTMLEvent.srcElement.id & " ret " & docRet
    Document_onclick = docRet
End Function

Private Function C1_onclick() As Boolean
    L "C1_onclick " & C1.Checked & " ret " & c1Ret
    C1_onclick = c1Ret
End Function

Private Function K1_onkeypress() As Boolean
    L "K1_onkeypress " & DHTMLEvent.keyCode & " " & DHTMLEvent.Type & " " & DHTMLEvent.srcElement.id
End Function

Private Sub K1_onkeydown()
    L "K1_onkeydown " & DHTMLEvent.keyCode
End Sub

Private Sub Sel1_onchange()
    L "Sel1_onchange " & Sel1.selectedIndex
End Sub

Private Sub T1_onfocus()
    L "T1_onfocus"
End Sub

Private Sub T1_onblur()
    L "T1_onblur"
End Sub

Private Function S1_onclick() As Boolean
    L "S1_onclick"
End Function

Private Function F1_onsubmit() As Boolean
    L "F1_onsubmit"
End Function

Private Function Next1_onclick() As Boolean
    L "Next1_onclick " & gPage1
    Next1_onclick = True
End Function

Private Function N1_onclick() As Boolean
    On Error Resume Next
    L "N1 navigate relative"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    BaseWindow.navigate "D61Nav_DHTMLPage2.htm"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "N1 after"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Function

Private Function N2_onclick() As Boolean
    On Error Resume Next
    Dim u As String
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    u = BaseWindow.location.href
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    u = Left$(u, InStrRev(u, "/")) & "D61Nav_DHTMLPage2.htm"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "N2 navigate absolute"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    BaseWindow.navigate u
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "N2 after"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Function

Private Function N3_onclick() As Boolean
    On Error Resume Next
    L "N3 location.href relative"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    BaseWindow.location.href = "D61Nav_DHTMLPage2.htm"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "N3 after"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Function
