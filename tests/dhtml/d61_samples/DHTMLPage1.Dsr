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

Private Sub HTMLPage_Load()
    'the name of a VB6 beta: no event calls it (EventBub of DHShowMe)
    L "HTMLPage_Load"
End Sub

Private Sub DHTMLPage_Load()
    L "Load " & Document.bgColor
End Sub

Private Sub S(nm As String, o As Object)
    L nm & " color=" & o.Style.Color & " size=" & o.Style.FontSize & " weight=" & o.Style.fontWeight & " deco=" & o.Style.textDecoration
End Sub

Private Function Go1_onclick() As Boolean
    On Error Resume Next
    L "-- bubbling on"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    bubble.Checked = True
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    nobubble.Checked = False
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    TheButton.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "bg " & Document.bgColor & " button " & TheButton.Style.backgroundColor
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    TheButton.FireEvent "onmouseout"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "bg " & Document.bgColor & " button " & TheButton.Style.backgroundColor
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "-- bubbling off"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    bubble.Checked = False
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    nobubble.Checked = True
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    TheButton.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "bg " & Document.bgColor & " button " & TheButton.Style.backgroundColor
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    TheButton.FireEvent "onmouseout"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "-- styles"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    colorme.FireEvent "onmouseover"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S "colorme", colorme
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    colorme.FireEvent "onmouseout"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S "colorme", colorme
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    sizeme.FireEvent "onmouseover"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S "sizeme", sizeme
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    sizeme.FireEvent "onmouseout"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S "sizeme", sizeme
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    strike.FireEvent "onmouseover"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S "strike", strike
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    underline.FireEvent "onmouseover"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S "underline", underline
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    underline.FireEvent "onmouseout"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S "underline", underline
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    strike.FireEvent "onmouseout"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S "strike", strike
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    dynamic.FireEvent "onmouseover"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    S "dynamic", dynamic
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "-- lists"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    AddtoList.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    TextField1.Value = "two"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    AddtoList.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "List1 " & List1.Options.length & " " & List1.Options(1).Text & " " & List1.Options(1).Value & " " & List1.Options(2).Text & " [" & TextField1.Value & "]"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "-- text"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    changetext.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "changeme " & changeme.innerHTML & " | " & changeme.innerText
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    changeback.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "changeme " & changeme.innerHTML & " | " & changeme.innerText
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "-- layout"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    txtBorder.FireEvent "onkeyup"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    txtMargin.FireEvent "onkeyup"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    txtPadding.FireEvent "onkeyup"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "layoutme border=" & layoutme.Style.borderWidth & " margin=" & layoutme.Style.margin & " padding=" & layoutme.Style.padding
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "-- property bag"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Button2.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    TextField2.Value = "changed"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    Button3.Click
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "MyValue " & MyValue.innerText
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "end"
    If Err.Number <> 0 Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Function

Private Function EventArea_onclick() As Boolean
    'after TheButton_onclick when the event bubbles
    L "EventArea_onclick " & DHTMLEvent.srcElement.id
    DHTMLPage.Document.bgColor = "wheat"
End Function

Private Function TheButton_onclick() As Boolean
    L "TheButton_onclick " & bubble.Checked
    If bubble.Checked = True Then
        TheButton.Style.backgroundColor = "slateblue"
    ElseIf nobubble.Checked = True Then
        TheButton.Style.backgroundColor = "slateblue"
        Document.parentWindow.event.cancelBubble = True
    End If
End Function

Private Sub TheButton_onmouseout()
    TheButton.Style.backgroundColor = "buttonface"
    Document.bgColor = "white"
End Sub

Private Sub dynamic_onmouseover()
    dynamic.Style.Color = "darkred"
    dynamic.Style.FontSize = "30"
End Sub

Private Sub colorme_onmouseout()
    colorme.Style.Color = "black"
End Sub

Private Sub colorme_onmouseover()
    colorme.Style.Color = "red"
    colorme.Style.fontWeight = "bold"
End Sub

Private Sub sizeme_onmouseout()
    sizeme.Style.FontSize = 15
End Sub

Private Sub sizeme_onmouseover()
    sizeme.Style.FontSize = 30
End Sub

Private Sub strike_onmouseout()
    strike.Style.textDecorationLineThrough = False
End Sub

Private Sub strike_onmouseover()
    strike.Style.textDecorationLineThrough = True
End Sub

Private Sub underline_onmouseout()
    underline.Style.textDecorationUnderline = False
End Sub

Private Sub underline_onmouseover()
    underline.Style.textDecorationUnderline = True
End Sub

Private Function AddtoList_onclick() As Boolean
    Dim e As HTMLOptionElement
    Set e = Document.createElement("OPTION")
    e.Text = TextField1.Value
    e.Value = "ListItemValue"
    List1.Options.Add e
    TextField1.Value = ""
End Function

Private Function changeback_onclick() As Boolean
    changeme.innerHTML = "This line will change."
End Function

Private Function changetext_onclick() As Boolean
    changeme.innerHTML = changewith.Value
End Function

Private Sub txtBorder_onkeyup()
    layoutme.Style.borderWidth = txtBorder.Value
End Sub

Private Sub txtMargin_onkeyup()
    layoutme.Style.margin = txtMargin.Value
End Sub

Private Sub txtPadding_onkeyup()
    layoutme.Style.padding = txtPadding.Value
End Sub

Private Function Button2_onclick() As Boolean
    PutProperty BaseWindow.Document, "Colin", TextField2.Value
End Function

Private Function Button3_onclick() As Boolean
    MyValue.innerText = "The value of the property is " & GetProperty(BaseWindow.Document, "Colin")
End Function
