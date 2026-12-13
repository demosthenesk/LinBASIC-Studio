VERSION 2.00
Begin Form Form6 
   Caption         =   "Child and friends"
   ClientHeight    =   4000
   ClientLeft      =   1000
   ClientTop       =   1500
   ClientWidth     =   6000
   FontBold        =   0   'False
   FontItalic      =   -1  'True
   FontName        =   "Arial"
   FontSize        =   10
   FontStrikethru  =   0   'False
   FontUnderline   =   0   'False
   Height          =   4400
   Left            =   940
   LinkTopic       =   "Form6"
   MDIChild        =   -1  'True
   ScaleHeight     =   4000
   ScaleWidth      =   6000
   Top             =   1155
   Width           =   6120
   Begin Data Data1 
      Caption         =   "Data1"
      Connect         =   ""
      DatabaseName    =   "BIBLIO.MDB"
      Exclusive       =   0   'False
      Height          =   300
      Left            =   240
      Options         =   0
      ReadOnly        =   0   'False
      RecordSource    =   "Authors"
      Top             =   3480
      Width           =   2655
   End
   Begin ComboBox Combo1 
      Height          =   300
      Left            =   240
      Style           =   2  'Dropdown List
      TabIndex        =   0
      Top             =   240
      Width           =   2055
   End
   Begin HScrollBar HScroll1 
      Height          =   255
      LargeChange     =   10
      Left            =   240
      Max             =   100
      TabIndex        =   1
      Top             =   720
      Value           =   25
      Width           =   2055
   End
   Begin VScrollBar VScroll1 
      Height          =   1335
      Left            =   2520
      TabIndex        =   2
      Top             =   240
      Width           =   255
   End
   Begin DriveListBox Drive1 
      Height          =   315
      Left            =   3000
      TabIndex        =   3
      Top             =   240
      Width           =   2655
   End
   Begin DirListBox Dir1 
      Height          =   1155
      Left            =   3000
      TabIndex        =   4
      Top             =   720
      Width           =   2655
   End
   Begin FileListBox File1 
      Height          =   1005
      Left            =   3000
      Pattern         =   "*.txt"
      TabIndex        =   5
      Top             =   2040
      Width           =   2655
   End
   Begin PictureBox Picture1 
      AutoRedraw      =   -1  'True
      Height          =   855
      Left            =   240
      ScaleHeight     =   825
      ScaleWidth      =   1185
      TabIndex        =   6
      Top             =   1200
      Width           =   1215
   End
   Begin Image Image1 
      Height          =   495
      Left            =   1680
      Stretch         =   -1  'True
      Top             =   1200
      Width           =   495
   End
   Begin TextBox Text1 
      Height          =   375
      Left            =   240
      MultiLine       =   -1  'True
      ScrollBars      =   2  'Vertical
      TabIndex        =   7
      Text            =   "multi"
      Top             =   2280
      Width           =   2055
   End
   Begin Label Label1 
      AutoSize        =   -1  'True
      Caption         =   "Arial label"
      Height          =   240
      Left            =   240
      TabIndex        =   8
      Top             =   2880
      Width           =   945
   End
End
Option Explicit

Sub Combo1_Click ()
    Label1.Caption = Combo1.Text
End Sub

Sub Form_Load ()
    Combo1.AddItem "A"
    Combo1.AddItem "B"
End Sub

Function Helper (ByVal n As Integer) As Integer
    Helper = n + 1
End Function
