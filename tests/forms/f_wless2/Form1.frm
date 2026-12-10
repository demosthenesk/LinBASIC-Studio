VERSION 5.00
Object = "{CFC13920-9EF4-11D0-B72F-0000C04D4C0A}#6.0#0"; "MSWLESS.OCX"
Begin VB.Form Form1 
   Caption         =   "Form1"
   ClientHeight    =   6000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   7995
   LinkTopic       =   "Form1"
   ScaleHeight     =   6000
   ScaleWidth      =   7995
   StartUpPosition =   3  'Windows Default
   Begin MSWLess.WLVScroll WLVScroll1 
      Height          =   735
      Left            =   3240
      TabIndex        =   8
      Top             =   2640
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   1296
      _Version        =   393216
   End
   Begin MSWLess.WLHScroll WLHScroll1 
      Height          =   735
      Left            =   3240
      TabIndex        =   7
      Top             =   2640
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   1296
      _Version        =   393216
   End
   Begin MSWLess.WLList WLList1 
      Height          =   645
      Left            =   3240
      TabIndex        =   6
      Top             =   2640
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   1138
      _Version        =   393216
      IntegralHeight  =   -1  'True
      ForeColor       =   -2147483640
      BackColor       =   -2147483643
      Appearance      =   1
      List            =   "Form1.frx":0000
   End
   Begin MSWLess.WLCombo WLCombo1 
      Height          =   315
      Left            =   3240
      TabIndex        =   5
      Top             =   2640
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   556
      _Version        =   393216
      ListCount       =   -19492
      Text            =   "WLCombo1"
      ForeColor       =   -2147483640
      BackColor       =   -2147483643
      Appearance      =   1
      List            =   "Form1.frx":001C
   End
   Begin MSWLess.WLOption WLOption1 
      Height          =   735
      Left            =   3240
      TabIndex        =   4
      Top             =   2640
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   1296
      _Version        =   393216
      Caption         =   "WLOption1"
      Appearance      =   1
   End
   Begin MSWLess.WLCheck WLCheck1 
      Height          =   735
      Left            =   3240
      TabIndex        =   3
      Top             =   2640
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   1296
      _Version        =   393216
      Caption         =   "WLCheck1"
      Appearance      =   1
   End
   Begin MSWLess.WLCommand WLCommand1 
      Height          =   735
      Left            =   3240
      TabIndex        =   2
      Top             =   2640
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   1296
      _Version        =   393216
      Caption         =   "WLCommand1"
      Appearance      =   1
   End
   Begin MSWLess.WLFrame WLFrame1 
      Height          =   735
      Left            =   3240
      TabIndex        =   1
      Top             =   2640
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   1296
      _Version        =   393216
      Caption         =   "WLFrame1"
      BorderStyle     =   1
      Appearance      =   1
   End
   Begin MSWLess.WLText WLText1 
      Height          =   735
      Left            =   3240
      TabIndex        =   0
      Top             =   2640
      Width           =   1575
      _ExtentX        =   2778
      _ExtentY        =   1296
      _Version        =   393216
      Text            =   "WLText1"
      ForeColor       =   -2147483640
      BackColor       =   -2147483643
      BorderStyle     =   1
      Appearance      =   1
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private gF As Integer
Private Sub L(ByVal s As String)
    If gF = 0 Then gF = FreeFile: Open App.Path & "\expected\f_wless2.txt" For Output As #gF
    Print #gF, s
End Sub
Private Function E() As String
    If Err.Number Then E = "err " & Err.Number & " " & Err.Description Else E = "ok"
    Err.Clear
End Function
Private Sub WLText1_Change(): L "  ev Change [" & WLText1.Text & "]": End Sub
Private Sub WLList1_Scroll(): L "  ev List Scroll": End Sub
Private Sub Form_Load()
    Dim i As Integer
    On Error Resume Next
    Me.Show
    WLText1.Text = "hello world": L "A " & E() & " [" & WLText1.Text & "]"
    WLText1.MaxLength = 4: L "B " & E() & " [" & WLText1.Text & "]"
    WLText1.Text = "abcdefg": L "C " & E() & " [" & WLText1.Text & "]"
    WLText1.MaxLength = 0: L "D " & E() & " [" & WLText1.Text & "]"
    WLText1.Alignment = 2: L "E " & E() & " [" & WLText1.Text & "]"
    WLText1.MultiLine = True: L "F " & E() & " [" & WLText1.Text & "]"
    WLText1.ScrollBars = 2: L "G " & E() & " [" & WLText1.Text & "]"
    WLText1.BorderStyle = 0: L "H " & E() & " [" & WLText1.Text & "]"
    WLText1.Appearance = 0: L "I " & E() & " [" & WLText1.Text & "]"
    WLText1.Locked = True: WLText1.Locked = False: L "J " & E() & " [" & WLText1.Text & "]"
    WLText1.FontBold = True: WLText1.FontName = "Arial": WLText1.Font.Size = 12: L "K " & E() & " [" & WLText1.Text & "]"
    WLText1.Text = "xyz": L "L " & E() & " [" & WLText1.Text & "]"
    WLText1.Text = "": L "M " & E() & " [" & WLText1.Text & "]"
    WLText1.Text = "p" & vbCrLf & "q": L "N " & E() & " [" & WLText1.Text & "] " & WLText1.SelStart
    WLText1.MultiLine = False: L "O " & E() & " [" & WLText1.Text & "]"
    WLText1.Text = "r": L "P " & E() & " [" & WLText1.Text & "]"
    For i = 0 To 9: WLList1.AddItem "item" & i: Next
    L "Q TopIndex " & WLList1.TopIndex & " Height " & WLList1.Height
    WLList1.ListIndex = 9: L "R " & E() & " TopIndex " & WLList1.TopIndex
    WLList1.ListIndex = 0: L "S " & E() & " TopIndex " & WLList1.TopIndex
    WLList1.TopIndex = 3: L "T " & E() & " TopIndex " & WLList1.TopIndex
    WLList1.Selected(5) = True: L "U " & E() & " TopIndex " & WLList1.TopIndex & " " & WLList1.ListIndex
    If gF Then Close #gF
    Unload Me
End Sub
