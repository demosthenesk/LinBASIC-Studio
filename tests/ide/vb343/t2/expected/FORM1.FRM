VERSION 5.00
Begin VB.Form Form1 
   Appearance      =   0  'Flat
   BackColor       =   &H80000005&
   Caption         =   "VB2 style"
   ClientHeight    =   2430
   ClientLeft      =   1125
   ClientTop       =   1455
   ClientWidth     =   4260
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
   ScaleHeight     =   2430
   ScaleWidth      =   4260
   Begin VB.CommandButton Command1 
      Appearance      =   0  'Flat
      Caption         =   "Go"
      Height          =   495
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   1215
   End
   Begin VB.Label Label1 
      Appearance      =   0  'Flat
      BackColor       =   &H80000005&
      Caption         =   "two"
      ForeColor       =   &H80000008&
      Height          =   495
      Left            =   1680
      TabIndex        =   1
      Top             =   240
      Width           =   1215
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Private Sub Form_Load()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\t2out.txt" For Output As #f
    Print #f, "Caption="; Me.Caption; " Name="; Me.Name
    Print #f, "Command1="; Command1.Caption
    Close #f
    End
End Sub
