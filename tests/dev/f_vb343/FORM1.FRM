VERSION 2.00
Begin Form Form1 
   BackColor       =   &H00C0C0C0&
   Caption         =   "VB3 Form One"
   ClientHeight    =   4425
   ClientLeft      =   1095
   ClientTop       =   1770
   ClientWidth     =   6720
   FontBold        =   -1  'True
   FontItalic      =   0   'False
   FontName        =   "MS Sans Serif"
   FontSize        =   8.25
   FontStrikethru  =   0   'False
   FontUnderline   =   0   'False
   Height          =   5115
   Left            =   1035
   LinkTopic       =   "Form1"
   ScaleHeight     =   4425
   ScaleWidth      =   6720
   Top             =   1140
   Width           =   6840
   Begin Timer Timer1 
      Enabled         =   0   'False
      Interval        =   500
      Left            =   6000
      Top             =   3840
   End
   Begin CommandButton Cmd 
      Caption         =   "Second"
      FontBold        =   -1  'True
      FontItalic      =   0   'False
      FontName        =   "MS Sans Serif"
      FontSize        =   8.25
      FontStrikethru  =   0   'False
      FontUnderline   =   0   'False
      Height          =   495
      Index           =   1
      Left            =   1680
      TabIndex        =   6
      Top             =   3720
      Width           =   1215
   End
   Begin CommandButton Cmd 
      Caption         =   "First"
      Default         =   -1  'True
      FontBold        =   -1  'True
      FontItalic      =   0   'False
      FontName        =   "MS Sans Serif"
      FontSize        =   8.25
      FontStrikethru  =   0   'False
      FontUnderline   =   0   'False
      Height          =   495
      Index           =   0
      Left            =   240
      TabIndex        =   5
      Top             =   3720
      Width           =   1215
   End
   Begin Frame Frame1 
      Caption         =   "Choices"
      FontBold        =   -1  'True
      FontItalic      =   0   'False
      FontName        =   "MS Sans Serif"
      FontSize        =   8.25
      FontStrikethru  =   0   'False
      FontUnderline   =   0   'False
      Height          =   1335
      Left            =   3480
      TabIndex        =   7
      Top             =   240
      Width           =   2895
      Begin OptionButton Option1 
         Caption         =   "Option1"
         FontBold        =   -1  'True
         FontItalic      =   0   'False
         FontName        =   "MS Sans Serif"
         FontSize        =   8.25
         FontStrikethru  =   0   'False
         FontUnderline   =   0   'False
         Height          =   255
         Left            =   240
         TabIndex        =   8
         Top             =   360
         Value           =   -1  'True
         Width           =   2055
      End
      Begin CheckBox Check1 
         Caption         =   "Check1"
         FontBold        =   -1  'True
         FontItalic      =   0   'False
         FontName        =   "MS Sans Serif"
         FontSize        =   8.25
         FontStrikethru  =   0   'False
         FontUnderline   =   0   'False
         Height          =   255
         Left            =   240
         TabIndex        =   9
         Top             =   840
         Value           =   1  'Checked
         Width           =   2055
      End
   End
   Begin ListBox List1 
      FontBold        =   -1  'True
      FontItalic      =   0   'False
      FontName        =   "MS Sans Serif"
      FontSize        =   8.25
      FontStrikethru  =   0   'False
      FontUnderline   =   0   'False
      Height          =   1200
      Left            =   240
      TabIndex        =   3
      Top             =   2160
      Width           =   2895
   End
   Begin TextBox Text1 
      FontBold        =   0   'False
      FontItalic      =   0   'False
      FontName        =   "Courier New"
      FontSize        =   9.75
      FontStrikethru  =   0   'False
      FontUnderline   =   0   'False
      Height          =   375
      Left            =   240
      TabIndex        =   1
      Text            =   "hello vb3"
      Top             =   1200
      Width           =   2895
   End
   Begin Label Label1 
      Alignment       =   2  'Center
      BackStyle       =   0  'Transparent
      Caption         =   "A label"
      FontBold        =   0   'False
      FontItalic      =   -1  'True
      FontName        =   "Times New Roman"
      FontSize        =   12
      FontStrikethru  =   0   'False
      FontUnderline   =   -1  'True
      ForeColor       =   &H000000FF&
      Height          =   495
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2895
   End
   Begin Shape Shape1 
      FillColor       =   &H0000FFFF&
      FillStyle       =   0  'Solid
      Height          =   735
      Left            =   3480
      Shape           =   3  'Circle
      Top             =   1920
      Width           =   1095
   End
   Begin Line Line1 
      BorderWidth     =   2
      X1              =   3480
      X2              =   6360
      Y1              =   3000
      Y2              =   3000
   End
   Begin Menu mnuFile 
      Caption         =   "&File"
      Begin Menu mnuOpen 
         Caption         =   "&Open..."
         Shortcut        =   ^O
      End
      Begin Menu mnuSep 
         Caption         =   "-"
      End
      Begin Menu mnuExit 
         Caption         =   "E&xit"
      End
   End
End
Option Explicit
Dim Counter As Integer

Sub Cmd_Click (Index As Integer)
    Counter = Counter + Index + 1
End Sub

Sub Form_Load ()
    Dim f As Integer, s As String, i As Integer
    List1.AddItem "one"
    List1.AddItem "two"
    f = FreeFile
    Open App.Path & "\expected\f_vb343.txt" For Output As #f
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
