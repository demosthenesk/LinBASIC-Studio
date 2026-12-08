VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "PrintForm test"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   500
      Left            =   4200
      Top             =   3000
   End
   Begin VB.PictureBox Picture1 
      Height          =   1215
      Left            =   2640
      ScaleHeight     =   1155
      ScaleWidth      =   1875
      TabIndex        =   3
      Top             =   1560
      Width           =   1935
   End
   Begin VB.CommandButton Command1 
      Caption         =   "Button"
      Height          =   495
      Left            =   240
      TabIndex        =   2
      Top             =   1560
      Width           =   1455
   End
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   240
      TabIndex        =   1
      Text            =   "Text box"
      Top             =   840
      Width           =   2175
   End
   Begin VB.Label Label1 
      Caption         =   "Label on the form"
      Height          =   375
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   2655
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Load()
    Me.AutoRedraw = True
    Me.Line (240, 2400)-(2400, 3300), vbRed, B
    Me.CurrentX = 300: Me.CurrentY = 2600
    Me.Print "Drawn on the form"
    Picture1.AutoRedraw = True
    Picture1.Circle (900, 550), 400, vbBlue
End Sub

Private Sub Timer1_Timer()
    Dim f As Integer
    Timer1.Enabled = False
    f = FreeFile
    Open App.Path & "\expected\f_print23e.txt" For Output As #f
    Print #f, "form W=" & Me.Width & " H=" & Me.Height & " SW=" & Me.ScaleWidth & " SH=" & Me.ScaleHeight & " tpp=" & Screen.TwipsPerPixelX
    On Error Resume Next
    Me.PrintForm
    Print #f, "PrintForm err " & Err.Number & " " & Err.Description & " Page=" & Printer.Page
    Close #f
    Unload Me
End Sub
