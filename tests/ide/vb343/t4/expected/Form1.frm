VERSION 5.00
Object = "{0BA686C6-F7D3-101A-993E-0000C0EF6F5E}#1.0#0"; "THREED32.OCX"
Object = "{A8B3B723-0B5A-101B-B22E-00AA0037B2FC}#1.0#0"; "GRID32.OCX"
Begin VB.Form Form1 
   Caption         =   "VB4-16 form"
   ClientHeight    =   3420
   ClientLeft      =   1140
   ClientTop       =   1515
   ClientWidth     =   5865
   BeginProperty Font 
      Name            =   "MS Sans Serif"
      Size            =   8.25
      Charset         =   161
      Weight          =   700
      Underline       =   0   'False
      Italic          =   0   'False
      Strikethrough   =   0   'False
   EndProperty
   LinkTopic       =   "Form1"
   PaletteMode     =   1  'UseZOrder
   ScaleHeight     =   3420
   ScaleWidth      =   5865
   Begin Threed.SSPanel SSPanel1 
      Height          =   615
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2655
      _Version        =   65536
      _ExtentX        =   4683
      _ExtentY        =   1085
      _StockProps     =   15
      Caption         =   "VB4 panel"
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   700
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin MSGrid.Grid Grid1 
      Height          =   1215
      Left            =   240
      TabIndex        =   1
      Top             =   1080
      Width           =   3015
      _Version        =   65536
      _ExtentX        =   5318
      _ExtentY        =   2143
      _StockProps     =   77
      BackColor       =   16777215
      Rows            =   6
      Cols            =   3
   End
   Begin VB.PictureBox Spin1 
      Height          =   495
      Left            =   3480
      ScaleHeight     =   435
      ScaleWidth      =   195
      TabIndex        =   3
      Top             =   1080
      Width           =   255
   End
   Begin VB.CommandButton Command1 
      Caption         =   "Go"
      Height          =   495
      Left            =   3480
      TabIndex        =   2
      Top             =   240
      Width           =   1215
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Load()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\t4out.txt" For Output As #f
    Print #f, "Caption="; Me.Caption; " "; Me.FontName; " "; Me.FontBold
    Print #f, "Panel="; SSPanel1.Caption; " Grid="; Grid1.Rows; Grid1.Cols
    Print #f, "Spin="; TypeName(Spin1)
    Print #f, "Module="; Twice(21)
    Close #f
    End
End Sub
