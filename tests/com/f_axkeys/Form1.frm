VERSION 5.00
Object = "{0D452EE1-E08F-101A-852E-02608C4D0BB4}#2.0#0"; "FM20.DLL"
Begin VB.Form Form1 
   Caption         =   "AxKeys"
   ClientHeight    =   4500
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   6600
   LinkTopic       =   "Form1"
   ScaleHeight     =   4500
   ScaleWidth      =   6600
   StartUpPosition =   0  'Manual
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   500
      Left            =   6000
      Top             =   3960
   End
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Text            =   "Text1"
      Top             =   120
      Width           =   1815
   End
   Begin MSForms.CommandButton CommandButton1 
      Height          =   375
      Left            =   120
      TabIndex        =   1
      Top             =   600
      Width           =   1815
      Caption         =   "OK"
      Size            =   "3201;661"
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
      ParagraphAlign  =   3
   End
   Begin MSForms.Label Label1 
      Height          =   375
      Left            =   120
      TabIndex        =   2
      Top             =   1080
      Width           =   1815
      Caption         =   "Label"
      Size            =   "3201;661"
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
   End
   Begin MSForms.TextBox TextBox1 
      Height          =   375
      Left            =   120
      TabIndex        =   3
      Top             =   1560
      Width           =   1815
      VariousPropertyBits=   746604571
      Size            =   "3201;661"
      Value           =   "tb"
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
   End
   Begin VB.CommandButton Command1 
      Caption         =   "&Go"
      Height          =   375
      Left            =   120
      TabIndex        =   4
      Top             =   2040
      Width           =   1815
   End
   Begin VB.OLE OLE1 
      Height          =   3375
      Left            =   2160
      TabIndex        =   5
      Top             =   120
      Width           =   4335
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62b oracle: the keys of in-process objects / controls (see mkaxkeys.py). Command$: "<scenario> [seconds]"
Private mScen As String, mLeft As Integer

Private Sub Out(ByVal s As String)
    Print #1, s
End Sub

Private Sub CommandButton1_Click()
    Out "  ev CommandButton1_Click"
End Sub

Private Sub Command1_Click()
    Out "  ev Command1_Click"
End Sub

Private Sub Text1_GotFocus()
    Out "  ev Text1_GotFocus"
End Sub

Private Sub CommandButton1_GotFocus()
    Out "  ev CommandButton1_GotFocus"
End Sub

Private Sub TextBox1_GotFocus()
    Out "  ev TextBox1_GotFocus"
End Sub

Private Sub Command1_GotFocus()
    Out "  ev Command1_GotFocus"
End Sub

Private Sub OLE1_GotFocus()
    Out "  ev OLE1_GotFocus"
End Sub

Private Sub Timer1_Timer()
    mLeft = mLeft - 1
    If mLeft > 0 Then Exit Sub
    Timer1.Enabled = False
    On Error Resume Next
    Out "active " & Screen.ActiveControl.Name
    If mScen = "cal" Then Out "value " & Format$(OLE1.object.Value, "yyyy-mm-dd") & " " & Err.Number: Err.Clear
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
    CommandButton1.Accelerator = "K"
    Label1.Accelerator = "L"
    Me.Show
    DoEvents
    On Error Resume Next
    Select Case mScen
    Case "mnem"                                     ' the host: Alt+K, Alt+L, Alt+G
        Text1.SetFocus
    Case "cal"                                      ' the host: Right, Right, Down
        OLE1.CreateEmbed "", "MSCAL.Calendar.7"
        Out "embed " & Err.Number & " [" & OLE1.Class & "]": Err.Clear
        OLE1.object.Value = DateSerial(2026, 1, 15)
        Out "set " & Err.Number: Err.Clear
        OLE1.DoVerb vbOLEUIActivate
        Out "uiactivate " & Err.Number: Err.Clear
    End Select
    Timer1.Enabled = True
End Sub
