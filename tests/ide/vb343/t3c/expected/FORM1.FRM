VERSION 5.00
Begin VB.Form Form1 
   Appearance      =   0  'Flat
   BackColor       =   &H00C0C0C0&
   Caption         =   "VB3 Form One"
   ClientHeight    =   4425
   ClientLeft      =   1095
   ClientTop       =   1770
   ClientWidth     =   6720
   BeginProperty Font 
      Name            =   "MS Sans Serif"
      Size            =   8.25
      Charset         =   161
      Weight          =   700
      Underline       =   0   'False
      Italic          =   0   'False
      Strikethrough   =   0   'False
   EndProperty
   ForeColor       =   &H80000008&
   LinkTopic       =   "Form1"
   PaletteMode     =   1  'UseZOrder
   ScaleHeight     =   4425
   ScaleWidth      =   6720
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   500
      Left            =   6000
      Top             =   3840
   End
   Begin VB.CommandButton Cmd 
      Appearance      =   0  'Flat
      Caption         =   "Second"
      Height          =   495
      Index           =   1
      Left            =   1680
      TabIndex        =   6
      Top             =   3720
      Width           =   1215
   End
   Begin VB.CommandButton Cmd 
      Appearance      =   0  'Flat
      Caption         =   "First"
      Default         =   -1  'True
      Height          =   495
      Index           =   0
      Left            =   240
      TabIndex        =   5
      Top             =   3720
      Width           =   1215
   End
   Begin VB.Frame Frame1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      Caption         =   "Choices"
      ForeColor       =   &H80000008&
      Height          =   1335
      Left            =   3480
      TabIndex        =   7
      Top             =   240
      Width           =   2895
      Begin VB.OptionButton Option1 
         Appearance      =   0  'Flat
         BackColor       =   &H80000005&
         Caption         =   "Option1"
         ForeColor       =   &H80000008&
         Height          =   255
         Left            =   240
         TabIndex        =   2
         Top             =   360
         Value           =   -1  'True
         Width           =   2055
      End
      Begin VB.CheckBox Check1 
         Appearance      =   0  'Flat
         BackColor       =   &H80000005&
         Caption         =   "Check1"
         ForeColor       =   &H80000008&
         Height          =   255
         Left            =   240
         TabIndex        =   4
         Top             =   840
         Value           =   1  'Checked
         Width           =   2055
      End
   End
   Begin VB.ListBox List1 
      Appearance      =   0  'Flat
      Height          =   1200
      Left            =   240
      TabIndex        =   3
      Top             =   2160
      Width           =   2895
   End
   Begin VB.TextBox Text1 
      Appearance      =   0  'Flat
      BeginProperty Font 
         Name            =   "Courier New"
         Size            =   9.75
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Height          =   375
      Left            =   240
      TabIndex        =   1
      Text            =   "hello vb3"
      Top             =   1200
      Width           =   2895
   End
   Begin VB.Label Label1 
      Alignment       =   2  'Center
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      BackStyle       =   0  'Transparent
      Caption         =   "A label"
      BeginProperty Font 
         Name            =   "Times New Roman"
         Size            =   12
         Charset         =   0
         Weight          =   400
         Underline       =   -1  'True
         Italic          =   -1  'True
         Strikethrough   =   0   'False
      EndProperty
      ForeColor       =   &H000000FF&
      Height          =   495
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2895
   End
   Begin VB.Shape Shape1 
      FillColor       =   &H0000FFFF&
      FillStyle       =   0  'Solid
      Height          =   735
      Left            =   3480
      Shape           =   3  'Circle
      Top             =   1920
      Width           =   1095
   End
   Begin VB.Line Line1 
      BorderWidth     =   2
      X1              =   3480
      X2              =   6360
      Y1              =   3000
      Y2              =   3000
   End
   Begin VB.Menu mnuFile 
      Caption         =   "&File"
      Begin VB.Menu mnuOpen 
         Caption         =   "&Open..."
         Shortcut        =   ^O
      End
      Begin VB.Menu mnuSep 
         Caption         =   "-"
      End
      Begin VB.Menu mnuExit 
         Caption         =   "E&xit"
      End
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Dim Counter As Integer

Private Sub Cmd_Click(Index As Integer)
    Counter = Counter + Index + 1
End Sub

Private Sub Form_Load()
    Dim f As Integer, s As String, i As Integer
    List1.AddItem "one"
    List1.AddItem "two"
    f = FreeFile
    Open App.Path & "\t3out.txt" For Output As #f
    Print #f, "Caption="; Me.Caption
    Print #f, "Form font="; Me.FontName; "|"; Me.FontSize; "|"; Me.FontBold; "|"; Me.FontItalic
    Print #f, "Label1="; Label1.Caption; "|"; Label1.FontName; "|"; Label1.FontSize; "|"; Label1.FontItalic; "|"; Label1.FontUnderline; "|"; Label1.Font.Name
    Print #f, "Text1="; Text1.Text; "|"; Text1.FontName; "|"; Text1.FontSize; "|"; Text1.FontBold
    Print #f, "Check1="; Check1.Value; " Option1="; Option1.Value
    Print #f, "List1="; List1.ListCount; " "; List1.List(1)
    Print #f, "Cmd="; Cmd(0).Caption; "|"; Cmd(1).Caption; "|"; Cmd(1).FontBold; "|"; Cmd.Count
    Cmd_Click 1
    Print #f, "Counter="; Counter
    Print #f, "Menu="; mnuFile.Caption; "|"; mnuOpen.Caption; "|"; mnuExit.Caption
    Print #f, "Shape="; Shape1.Shape; " Line="; Line1.X2
    Print #f, "Size="; Me.Width; Me.Height; Me.ScaleWidth; Me.ScaleHeight
    Print #f, "Module="; Shout("vb3"); " G="; G
    Load Form2
    Print #f, "Form2="; Form2.Caption
    For i = 0 To Form2.Controls.Count - 1
        Print #f, "  "; Form2.Controls(i).Name; " "; TypeName(Form2.Controls(i))
    Next
    Print #f, "Panel="; Form2.SSPanel1.Caption; " Check3D="; Form2.SSCheck1.Value
    Print #f, "Grid="; Form2.Grid1.Rows; Form2.Grid1.Cols
    Print #f, "Gauge="; Form2.Gauge1.Value; Form2.Gauge1.Max
    Print #f, "Mask="; Form2.MaskEdBox1.Mask
    Print #f, "Comm="; Form2.MSComm1.Settings
    Print #f, "Dlg="; Form2.CMDialog1.DialogTitle
    Close #f
    End
End Sub
