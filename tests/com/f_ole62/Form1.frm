VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "Ole62"
   ClientHeight    =   4800
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6600
   LinkTopic       =   "Form1"
   ScaleHeight     =   4800
   ScaleWidth      =   6600
   StartUpPosition =   3  'Windows Default
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   120
      TabIndex        =   1
      Text            =   "Text1"
      Top             =   4320
      Width           =   2175
   End
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   1000
      Left            =   6000
      Top             =   4320
   End
   Begin VB.OLE OLE1 
      Height          =   3975
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   6255
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62 oracle: the OLE container with the servers of Windows 7 (Paint, WordPad) and of Office 2000 (Word).
' Command$: "<scenario> [seconds]" - the scenario's lines go to out-<scenario>.txt; the form stays [seconds] (default 3)
Private mScen As String, mLeft As Integer

Private Sub Out(ByVal s As String)
    Print #1, s
End Sub

Private Function G(ByVal n As String) As String
    On Error Resume Next
    G = CStr(CallByName(OLE1, n, VbGet))
    If Err.Number Then G = "E" & Err.Number
End Function

Private Function Desc() As String
    Desc = G("OLEType") & " [" & G("Class") & "] [" & Mid$(G("SourceDoc"), InStrRev(G("SourceDoc"), "\") + 1) & "] " & G("AppIsRunning") & " " & G("ObjectVerbsCount") & " " & G("FileNumber") & " " & G("Format") & " " & G("DisplayType")
End Function

Private Sub Verbs()
    Dim i As Integer
    On Error Resume Next
    For i = 0 To OLE1.ObjectVerbsCount - 1
        Out "  verb " & i & " [" & OLE1.ObjectVerbs(i) & "] " & OLE1.ObjectVerbFlags(i)
    Next
    Err.Clear
End Sub

Private Sub Rep(ByVal what As String)
    Out what & " " & Err.Number & " " & Err.Description & " | " & Desc()
    Err.Clear
End Sub

Private Sub OLE1_Updated(Code As Integer)
    Out "  ev Updated " & Code
End Sub

Private Sub OLE1_Resize(HeightNew As Single, WidthNew As Single)
    Out "  ev Resize " & (HeightNew > 0) & " " & (WidthNew > 0)
End Sub

Private Sub OLE1_GotFocus()
    Out "  ev GotFocus"
End Sub

Private Sub OLE1_LostFocus()
    Out "  ev LostFocus"
End Sub

Private Sub OLE1_ObjectMove(Left As Single, Top As Single, Width As Single, Height As Single)
    Out "  ev ObjectMove"
End Sub

Private Sub Timer1_Timer()
    mLeft = mLeft - 1
    If mScen = "deact" And mLeft = 4 Then Text1.SetFocus: Out "focus text1 " & (Screen.ActiveControl Is Text1)
    If mLeft > 0 Then Exit Sub
    Timer1.Enabled = False
    Out "end " & Desc() & " " & TypeName(OLE1.object)
    On Error Resume Next
    OLE1.Close
    Out "closed " & Err.Number & " " & Desc()
    Close #1
    Unload Me
End Sub

Private Sub Form_Load()
    Dim a() As String, f As Integer, o As Object
    a = Split(Command$ & " ", " ")
    mScen = a(0): mLeft = Val(a(1)): If mLeft <= 0 Then mLeft = 3
    Open App.Path & "\out-" & mScen & ".txt" For Output As #1
    Out "scenario " & mScen
    Me.Show
    DoEvents
    On Error Resume Next
    Select Case mScen
    Case "bmp"                                      ' a file: OleCreateFromFile (Paint)
        OLE1.CreateEmbed App.Path & "\pic.bmp"
        Rep "embed"
        Verbs
        Set o = OLE1.object
        Out "object " & TypeName(o) & " " & Err.Number: Err.Clear
    Case "paint"                                    ' a class: a new bitmap image
        OLE1.CreateEmbed "", "Paint.Picture"
        Rep "embed"
        Verbs
    Case "wordpad"
        OLE1.CreateEmbed "", "WordPad.Document.1"
        Rep "embed"
        Verbs
    Case "rtf"
        OLE1.CreateEmbed App.Path & "\doc.rtf"
        Rep "embed"
        Verbs
    Case "word"
        OLE1.CreateEmbed "", "Word.Document.8"
        Rep "embed"
        Verbs
        Out "object " & TypeName(OLE1.object) & " " & Err.Number: Err.Clear
    Case "worddoc"                                  ' a .doc of Word: the object of the file, its text
        OLE1.CreateEmbed App.Path & "\doc.doc"
        Rep "embed"
        Verbs
        Out "object " & TypeName(OLE1.object) & " " & Err.Number: Err.Clear
        Out "text [" & Replace(OLE1.object.Content.Text, vbCr, "|") & "]" & " " & Err.Number: Err.Clear
    Case "action"                                   ' the old Action property
        OLE1.Class = "Word.Document.8"
        Rep "class"
        OLE1.Action = 0                             ' OLE_CREATE_EMB
        Rep "action0"
        OLE1.Action = 9                             ' OLE_CLOSE
        Rep "action9"
        OLE1.Action = 10                            ' OLE_DELETE
        Rep "action10"
        OLE1.SourceDoc = App.Path & "\doc.doc"
        OLE1.Action = 0
        Rep "action0doc"
        OLE1.Action = 6                             ' OLE_UPDATE
        Rep "action6"
        OLE1.Action = 4                             ' OLE_COPY (the clipboard)
        Rep "action4"
        OLE1.Action = 10
        OLE1.Action = 5                             ' OLE_PASTE
        Rep "action5"
        Out "pasteok " & OLE1.PasteOK
        OLE1.Action = 10
        OLE1.Action = 1                             ' OLE_CREATE_LINK
        Rep "action1"
        f = FreeFile
        Open App.Path & "\act.bin" For Binary As #f
        OLE1.FileNumber = f
        OLE1.Action = 11                            ' OLE_SAVE_TO_FILE (FileNumber)
        Rep "action11"
        Close #f
        OLE1.Action = 10
        f = FreeFile
        Open App.Path & "\act.bin" For Binary As #f
        OLE1.FileNumber = f
        OLE1.Action = 12                            ' OLE_READ_FROM_FILE
        Rep "action12"
        Close #f
    Case "inplace"                                  ' Word in place in the form
        OLE1.CreateEmbed App.Path & "\doc.doc"
        Rep "embed"
        OLE1.DoVerb vbOLEInPlaceActivate
        Rep "inplace"
    Case "show"
        OLE1.CreateEmbed App.Path & "\doc.doc"
        Rep "embed"
        OLE1.DoVerb vbOLEShow
        Rep "show"
    Case "open"
        OLE1.CreateEmbed App.Path & "\doc.doc"
        Rep "embed"
        OLE1.DoVerb vbOLEOpen
        Rep "open"
    Case "uiact"
        OLE1.CreateEmbed App.Path & "\doc.doc"
        Rep "embed"
        OLE1.DoVerb vbOLEUIActivate
        Rep "uiact"
    Case "frx"                                      ' save the Word object; read it in a new run (frxload)
        OLE1.CreateEmbed App.Path & "\doc.doc"
        Rep "embed"
        f = FreeFile
        Open App.Path & "\word.ole" For Binary As #f
        OLE1.SaveToFile f
        Rep "save"
        Out "size " & (LOF(f) > 1000) & " " & (Seek(f) = LOF(f) + 1)
        Close #f
    Case "frxload"
        f = FreeFile
        Open App.Path & "\word.ole" For Binary As #f
        OLE1.ReadFromFile f
        Rep "read"
        Verbs
        Close #f
        Out "text [" & Replace(OLE1.object.Content.Text, vbCr, "|") & "]" & " " & Err.Number: Err.Clear
    Case "deact"                                    ' Word in place, then Text1 takes the focus (Timer)
        OLE1.CreateEmbed App.Path & "\doc.doc"
        Rep "embed"
        OLE1.DoVerb vbOLEShow
        Rep "show"
    Case "wpshow"                                   ' WordPad in place
        OLE1.CreateEmbed "", "WordPad.Document.1"
        Rep "embed"
        OLE1.DoVerb vbOLEShow
        Rep "show"
    Case "pshow"                                    ' Paint in place
        OLE1.CreateEmbed App.Path & "\pic.bmp"
        Rep "embed"
        OLE1.DoVerb vbOLEShow
        Rep "show"
    Case "insdlg"                                   ' the Insert Object dialog (Cancel by the host's keys)
        OLE1.InsertObjDlg
        Rep "insertobjdlg"
    Case "pastedlg"
        OLE1.PasteSpecialDlg
        Rep "pastespecialdlg"
    End Select
    On Error GoTo 0
    Timer1.Enabled = True
End Sub
