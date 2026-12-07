VERSION 5.00
Begin VB.Form Form1
   Caption         =   "picrs"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4000
   ScaleHeight     =   3000
   ScaleWidth      =   4000
   Begin VB.PictureBox P1
      Height          =   1500
      Left            =   120
      ScaleHeight     =   1440
      ScaleWidth      =   1440
      TabIndex        =   0
      Top             =   120
      Width           =   1500
      Begin VB.PictureBox P2
         Height          =   500
         Left            =   60
         ScaleHeight     =   440
         ScaleWidth      =   440
         TabIndex        =   1
         Top             =   60
         Width           =   500
      End
   End
End
Attribute VB_Name = "Form1"
Option Explicit
Private Sub Form_Load()
    Log "load"
    P1.Width = 1605
    Log "after width"
End Sub
Private Sub Form_Resize()
    Log "form resize"
End Sub
Private Sub Form_Activate()
    Log "activate"
    P1.Move 105, 105, 2010, 1800
    Log "after move"
    P1.Move 210, 210
    Log "after move same size"
    P1.Move 210, 210, 2010, 1800
    Log "after same"
    P1.Height = 2100
    Log "after height"
    P2.Move 0, 0, 900, 900
    Log "after p2"
    P1.ScaleMode = vbPixels
    Log "after scalemode"
    P1.Visible = False
    P1.Width = 2505
    Log "after hidden width"
    P1.Visible = True
    Log "after visible"
    Log "done"
    Unload Me
End Sub
Private Sub P1_Resize()
    Log "p1 resize " & P1.Width & " " & P1.Height & " " & P1.ScaleWidth & " " & P1.ScaleMode
    If P1.ScaleMode = vbTwips Then P2.Move 60, 60, (P1.ScaleWidth \ 30) * 15, (P1.ScaleHeight \ 30) * 15
End Sub
Private Sub P2_Resize()
    Log "p2 resize " & P2.Width
End Sub
