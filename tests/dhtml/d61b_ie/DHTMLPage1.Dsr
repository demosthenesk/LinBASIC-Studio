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

Private Sub L(s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\dhlog.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Sub DHTMLPage_Load()
    L "Load"
End Sub

Private Function Go1_onclick() As Boolean
    On Error Resume Next
    Dim e As Object
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "pix " & Div1.Style.pixelLeft & " " & Div1.Style.pixelTop & " " & Div1.Style.pixelWidth & " " & Div1.Style.pixelHeight
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "pos " & Div1.Style.posLeft & " " & Div1.Style.posTop & " " & Div1.Style.posWidth & " " & Div1.Style.posHeight
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Div1.Style.pixelLeft = 30
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Div1.Style.posTop = 45
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "set " & Div1.Style.Left & " " & Div1.Style.Top & " " & Div1.Style.pixelLeft & " " & Div1.Style.pixelTop
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Div2.Style.pixelWidth = 120
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "w " & Div2.Style.Width & " " & Div2.Style.pixelWidth & " " & Div2.Style.pixelHeight
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "doc " & TypeName(P1.document) & " " & (P1.document Is Document)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "si " & P1.sourceIndex & " " & B1.sourceIndex
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "uid " & Left$(B1.uniqueID, 6)
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "chc " & P1.canHaveChildren & " " & Img1.canHaveChildren & " " & Br1.canHaveChildren
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "html " & P2.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Span2.removeNode False
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "rm1 " & P2.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    I1.removeNode True
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "rm2 " & P2.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    B2.swapNode I2
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "swap " & P3.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Set e = Document.createElement("STRONG")
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    e.innerText = "new"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    U2.replaceNode e
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "repl " & P3.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "focus before"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    T1.focus
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "focus after"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "end"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Function

Private Sub T1_onfocus()
    L "T1_onfocus"
End Sub

Private Sub DHTMLPage_Unload()
    L "Unload"
End Sub
