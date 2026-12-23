VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "OleDlg"
   ClientHeight    =   3600
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   StartUpPosition =   0  'Manual
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   500
      Left            =   4200
      Top             =   3000
   End
   Begin VB.OLE OLE1 
      Height          =   2775
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   4455
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62b oracle: the dialogs of the OLE container. Command$: "<scenario> [seconds]"
Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private Declare Function FindWindowEx Lib "user32" Alias "FindWindowExA" (ByVal hWnd1 As Long, ByVal hWnd2 As Long, ByVal lpsz1 As String, ByVal lpsz2 As String) As Long
Private Declare Function GetWindowRect Lib "user32" (ByVal hwnd As Long, lpRect As RECT) As Long
Private Declare Function GetWindow Lib "user32" (ByVal hwnd As Long, ByVal wCmd As Long) As Long
Private Declare Function GetClassName Lib "user32" Alias "GetClassNameA" (ByVal hwnd As Long, ByVal lpClassName As String, ByVal nMaxCount As Long) As Long
Private mScen As String, mLeft As Integer, mDone As Boolean

Private Sub Out(ByVal s As String)
    Print #1, s
End Sub

Private Function WinDesc(ByVal h As Long) As String
    Dim r As RECT, c As String, n As Long
    If h = 0 Then WinDesc = "0": Exit Function
    GetWindowRect h, r
    c = String$(128, 0): n = GetClassName(h, c, 127)
    WinDesc = Left$(c, n) & " " & r.Left & " " & r.Top & " " & (r.Right - r.Left) & " " & (r.Bottom - r.Top)
End Function

Private Sub Rep(ByVal what As String)
    Out what & " " & Err.Number & " " & Err.Description & " | " & OLE1.OLEType & " [" & OLE1.Class & "] " & OLE1.DisplayType & " " & OLE1.PasteOK
    Err.Clear
End Sub

Private Sub OLE1_Resize(HeightNew As Single, WidthNew As Single)
    Out "  ev Resize"
End Sub

Private Sub OLE1_Updated(Code As Integer)
    Out "  ev Updated " & Code
End Sub

Private Sub Timer1_Timer()
    Dim h As Long, f As Integer
    If Not mDone Then
        h = FindWindowEx(0, 0, "#32770", "Insert Object")
        If h = 0 Then h = FindWindowEx(0, 0, "#32770", "Paste Special")
        If h Then
            mDone = True
            f = FreeFile
            Open App.Path & "\out-" & mScen & "-rect.txt" For Output As #f
            Print #f, "dialog " & WinDesc(h)
            Print #f, "owner " & WinDesc(GetWindow(h, 4))
            Print #f, "form " & WinDesc(Me.hwnd)
            Print #f, "screen " & Screen.Width \ Screen.TwipsPerPixelX & " " & Screen.Height \ Screen.TwipsPerPixelY
            Close #f
        End If
    End If
    mLeft = mLeft - 1
    If mLeft > 0 Then Exit Sub
    Timer1.Enabled = False
    On Error Resume Next
    OLE1.Close
    Out "end " & Err.Number
    Close #1
    Unload Me
End Sub

Private Sub Form_Load()
    Dim a() As String
    a = Split(Command$ & " ", " ")
    mScen = a(0): mLeft = Val(a(1)) * 2: If mLeft <= 0 Then mLeft = 16
    Open App.Path & "\out-" & mScen & ".txt" For Output As #1
    Out "scenario " & mScen
    Me.Show
    DoEvents
    Timer1.Enabled = True
    On Error Resume Next
    Select Case mScen
    Case "insdlg"                                   ' the host presses Esc
        OLE1.InsertObjDlg
        Rep "insertobjdlg"
    Case "insdlg2"                                  ' the form elsewhere on the screen first
        Me.Move 15000, 7000
        DoEvents
        OLE1.InsertObjDlg
        Rep "insertobjdlg"
    Case "pasteword", "pastewordesc"                ' a Word object on the clipboard (Copy of a running one); Enter / Esc
        OLE1.CreateEmbed App.Path & "\doc.doc"
        OLE1.DoVerb vbOLEShow
        OLE1.Copy
        Rep "copy"
        OLE1.Close
        OLE1.Delete
        Rep "delete"
        Out "pasteok " & OLE1.PasteOK
        OLE1.PasteSpecialDlg
        Rep "pastespecialdlg"
        Out "object " & TypeName(OLE1.object) & " " & Err.Number: Err.Clear
    Case "pasteok2"                                 ' PasteOK after Copy: the object running, closed, deleted
        OLE1.CreateEmbed App.Path & "\doc.doc"
        OLE1.DoVerb vbOLEShow
        OLE1.Copy
        Rep "copy"
        OLE1.Close
        Rep "close"
        OLE1.Delete
        Rep "delete"
        OLE1.CreateEmbed App.Path & "\pic.bmp"
        Rep "embedbmp"
        OLE1.Paste
        Rep "paste"
    Case "pastebmp2"                                ' Paste of a picture / a text
        Clipboard.Clear
        Clipboard.SetData LoadPicture(App.Path & "\pic.bmp"), vbCFBitmap
        OLE1.Paste
        Rep "pastebmp"
        Clipboard.Clear
        Clipboard.SetText "hello"
        OLE1.Paste
        Rep "pastetxt"
        OLE1.Action = 5
        Rep "action5"
    Case "pastebmp", "pastebmpok"                   ' a bitmap on the clipboard; Esc / Enter
        Clipboard.Clear
        Clipboard.SetData LoadPicture(App.Path & "\pic.bmp"), vbCFBitmap
        Out "pasteok " & OLE1.PasteOK
        OLE1.PasteSpecialDlg
        Rep "pastespecialdlg"
    Case "pastetxt"                                 ' a text on the clipboard
        Clipboard.Clear
        Clipboard.SetText "hello"
        Out "pasteok " & OLE1.PasteOK
        OLE1.PasteSpecialDlg
        Rep "pastespecialdlg"
    Case "pastenone"                                ' nothing on the clipboard
        Clipboard.Clear
        Out "pasteok " & OLE1.PasteOK
        OLE1.PasteSpecialDlg
        Rep "pastespecialdlg"
    End Select
End Sub
