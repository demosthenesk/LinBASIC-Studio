VERSION 5.00
Object = "{0D452EE1-E08F-101A-852E-02608C4D0BB4}#2.0#0"; "FM20.DLL"
Begin VB.Form Form1 
   Caption         =   "XFm20"
   ClientHeight    =   4500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6600
   LinkTopic       =   "Form1"
   ScaleHeight     =   4500
   ScaleWidth      =   6600
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   500
      Left            =   6000
      Top             =   3960
   End
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   3480
      TabIndex        =   7
      Text            =   "Text1"
      Top             =   3960
      Width           =   1815
   End
   Begin MSForms.TextBox TextBox1 
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2175
      VariousPropertyBits=   746604571
      Size            =   "3836;661"
      Value           =   "first"
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
   End
   Begin MSForms.CheckBox CheckBox1 
      Height          =   375
      Left            =   120
      TabIndex        =   1
      Top             =   600
      Width           =   2175
      BackColor       =   -2147483633
      ForeColor       =   -2147483630
      DisplayStyle    =   4
      Size            =   "3836;661"
      Value           =   "0"
      Caption         =   "Check me"
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
   End
   Begin MSForms.CommandButton CommandButton1 
      Height          =   375
      Left            =   120
      TabIndex        =   2
      Top             =   1080
      Width           =   2175
      Caption         =   "Press"
      Size            =   "3836;661"
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
      ParagraphAlign  =   3
   End
   Begin MSForms.ListBox ListBox1 
      Height          =   1335
      Left            =   2520
      TabIndex        =   3
      Top             =   120
      Width           =   1935
      ScrollBars      =   3
      DisplayStyle    =   2
      Size            =   "3413;2355"
      MatchEntry      =   0
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
   End
   Begin MSForms.ComboBox ComboBox1 
      Height          =   315
      Left            =   2520
      TabIndex        =   4
      Top             =   1560
      Width           =   1935
      VariousPropertyBits=   746604571
      DisplayStyle    =   3
      Size            =   "3413;556"
      ListRows        =   10
      MatchEntry      =   1
      ShowDropButtonWhen=   2
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
   End
   Begin MSForms.ToggleButton ToggleButton1 
      Height          =   375
      Left            =   4680
      TabIndex        =   5
      Top             =   120
      Width           =   1695
      BackColor       =   -2147483633
      ForeColor       =   -2147483630
      DisplayStyle    =   6
      Size            =   "2990;661"
      Value           =   "0"
      Caption         =   "Toggle"
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
   End
   Begin MSForms.Label Label1 
      Height          =   375
      Left            =   4680
      TabIndex        =   6
      Top             =   600
      Width           =   1695
      VariousPropertyBits=   8388627
      Caption         =   "A label"
      Size            =   "2990;661"
      FontHeight      =   165
      FontCharSet     =   0
      FontPitchAndFamily=   2
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62 oracle: the MSForms controls of FM20.DLL (Office 2000) - properties of the .frm, members, events, the focus
' and the keyboard (SendKeys into TextBox1, Tab). out.txt
Private mStep As Integer

Private Sub Out(ByVal s As String)
    If Err.Number Then s = s & " !E" & Err.Number: Err.Clear
    Print #1, s
End Sub

Private Sub TextBox1_Change()
    Out "  ev TextBox1_Change [" & TextBox1.Text & "]"
End Sub
Private Sub TextBox1_KeyPress(KeyAscii As MSForms.ReturnInteger)
    Out "  ev TextBox1_KeyPress " & KeyAscii.Value
    If KeyAscii.Value = Asc("z") Then KeyAscii.Value = Asc("Z")
End Sub
Private Sub TextBox1_KeyDown(KeyCode As MSForms.ReturnInteger, Shift As Integer)
    Out "  ev TextBox1_KeyDown " & KeyCode.Value & " " & Shift
End Sub
Private Sub TextBox1_GotFocus()
    Out "  ev TextBox1_GotFocus"
End Sub
Private Sub TextBox1_LostFocus()
    Out "  ev TextBox1_LostFocus"
End Sub
Private Sub CheckBox1_Change()
    Out "  ev CheckBox1_Change " & CheckBox1.Value
End Sub
Private Sub CheckBox1_Click()
    Out "  ev CheckBox1_Click " & CheckBox1.Value
End Sub
Private Sub CheckBox1_GotFocus()
    Out "  ev CheckBox1_GotFocus"
End Sub
Private Sub CommandButton1_Click()
    Out "  ev CommandButton1_Click"
End Sub
Private Sub ListBox1_Change()
    Out "  ev ListBox1_Change " & ListBox1.ListIndex
End Sub
Private Sub ListBox1_Click()
    Out "  ev ListBox1_Click " & ListBox1.ListIndex
End Sub
Private Sub ComboBox1_Change()
    Out "  ev ComboBox1_Change [" & ComboBox1.Text & "]"
End Sub
Private Sub ComboBox1_Click()
    Out "  ev ComboBox1_Click " & ComboBox1.ListIndex
End Sub
Private Sub ToggleButton1_Change()
    Out "  ev ToggleButton1_Change " & ToggleButton1.Value
End Sub
Private Sub ToggleButton1_Click()
    Out "  ev ToggleButton1_Click " & ToggleButton1.Value
End Sub
Private Sub Text1_GotFocus()
    Out "  ev Text1_GotFocus"
End Sub

Private Function G(o As Object, ByVal n As String) As String
    On Error Resume Next
    G = CStr(CallByName(o, n, VbGet))
    If Err.Number Then G = "E" & Err.Number
End Function

Private Sub Form_Load()
    Dim c As Control
    On Error Resume Next
    Open App.Path & "\out.txt" For Output As #1
    Out "load"
    For Each c In Me.Controls
        Out "ctl " & c.Name & " " & TypeName(c) & " " & c.TabIndex & " " & c.Left & " " & c.Top & " " & c.Width & " " & c.Height
    Next
    Out "TextBox1 [" & TextBox1.Text & "] " & TextBox1.Value & " " & TextBox1.TextLength & " " & TextBox1.MultiLine & " " & TextBox1.Font.Name & " " & TextBox1.Font.Size & " " & Hex(TextBox1.BackColor)
    Out "CheckBox1 [" & CheckBox1.Caption & "] " & CheckBox1.Value & " " & Hex(CheckBox1.BackColor)
    Out "CommandButton1 [" & CommandButton1.Caption & "] " & CommandButton1.Enabled
    Out "Label1 [" & Label1.Caption & "] " & Label1.WordWrap & " " & Label1.AutoSize
    Out "ToggleButton1 [" & ToggleButton1.Caption & "] " & ToggleButton1.Value
    Out "typename " & TypeName(TextBox1.Object) & " " & TypeName(ListBox1.Object) & " " & (TextBox1.Container Is Me)
    TextBox1.Tag = "tagged"
    Out "tag " & TextBox1.Tag & " " & G(TextBox1, "Tag") & " " & G(TextBox1.Object, "Tag")
    CheckBox1.Value = True
    Out "check " & CheckBox1.Value
    ListBox1.AddItem "alpha"
    ListBox1.AddItem "beta"
    ListBox1.AddItem "gamma", 0
    Out "list " & ListBox1.ListCount & " " & ListBox1.List(0) & " " & ListBox1.List(2)
    ListBox1.ListIndex = 1
    Out "listindex " & ListBox1.ListIndex & " " & ListBox1.Text
    ListBox1.RemoveItem 0
    Out "removed " & ListBox1.ListCount & " " & ListBox1.ListIndex
    ComboBox1.AddItem "one"
    ComboBox1.AddItem "two"
    ComboBox1.ListIndex = 1
    Out "combo " & ComboBox1.Text & " " & ComboBox1.ListCount
    ToggleButton1.Value = True
    Out "toggle " & ToggleButton1.Value
    Label1.Caption = "changed"
    CommandButton1.Caption = "Pressed"
    Out "captions " & Label1.Caption & " " & CommandButton1.Caption
    TextBox1.Move 120, 120, 2400, 375
    Out "moved " & TextBox1.Left & " " & TextBox1.Width
    TextBox1.NoSuchMember = 1
    Out "nosuch " & Err.Number & " " & Err.Description
    Err.Clear
    Me.Show
    TextBox1.SetFocus
    Timer1.Enabled = True
End Sub

Private Sub Timer1_Timer()
    On Error Resume Next
    mStep = mStep + 1
    Select Case mStep
    Case 1
        Out "active " & Me.ActiveControl.Name
        TextBox1.Text = "second"
        Out "text " & TextBox1.Text & " " & TextBox1.TextLength
        ComboBox1.Text = "typed"
        Out "combotext " & ComboBox1.Text & " " & ComboBox1.ListIndex & " " & ListBox1.Text
        TextBox1.SelStart = Len(TextBox1.Text)
        SendKeys "abz", True
    Case 2
        Out "typed [" & TextBox1.Text & "]"
        SendKeys "{TAB}", True
    Case 3
        Out "after tab " & Me.ActiveControl.Name
        SendKeys " ", True
    Case 4
        Out "after space " & CheckBox1.Value
        SendKeys "{TAB}", True
    Case 5
        Out "after tab2 " & Me.ActiveControl.Name
        SendKeys "{ENTER}", True
    Case 6
        Text1.SetFocus
    Case 7
        Out "end " & Me.ActiveControl.Name
        Close #1
        Unload Me
    End Select
End Sub
