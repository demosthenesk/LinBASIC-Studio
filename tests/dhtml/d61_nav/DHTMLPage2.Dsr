VERSION 5.00
Begin {90290CCD-F27D-11D0-8031-00C04FB6C701} DHTMLPage2 
   ClientHeight    =   4110
   ClientLeft      =   1815
   ClientTop       =   1545
   ClientWidth     =   7215
   _ExtentX        =   12726
   _ExtentY        =   7250
   SourceFile      =   ""
   BuildFile       =   ""
   BuildMode       =   0
   TypeLibCookie   =   22
   AsyncLoad       =   -1  'True
   id              =   "DHTMLPage2"
   ShowBorder      =   -1  'True
   ShowDetail      =   -1  'True
   AbsPos          =   0   'False
   HTMLDocument    =   "DHTMLPage2.dsx":0000
End
Attribute VB_Name = "DHTMLPage2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True

Private Sub L(s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\dhlog.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Sub DHTMLPage_Initialize()
    L "2 Initialize"
End Sub

Private Sub DHTMLPage_Load()
    On Error Resume Next
    L "2 Load " & Document.readyState & " " & gPage1 & " " & GetProperty(Document, "k1")
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "2 Load Q1 " & Q1.innerText
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Sub

Private Function Get1_onclick() As Boolean
    On Error Resume Next
    L "Get1_onclick " & Document.readyState & " " & GetProperty(BaseWindow.Document, "k1")
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    MyValue.innerText = "The value of the property is " & GetProperty(BaseWindow.Document, "k1")
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "MyValue " & MyValue.innerHTML
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Function

Private Sub DHTMLPage_Unload()
    L "2 Unload"
End Sub

Private Sub DHTMLPage_Terminate()
    L "2 Terminate"
End Sub
