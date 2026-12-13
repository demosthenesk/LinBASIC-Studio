VERSION 2.00
Begin MDIForm MDIForm1 
   Caption         =   "MDI parent"
   ClientHeight    =   4500
   ClientLeft      =   1095
   ClientTop       =   1770
   ClientWidth     =   7500
   Height          =   5190
   Left            =   1035
   LinkTopic       =   "MDIForm1"
   Top             =   1140
   Width           =   7620
   Begin PictureBox Picture1 
      Align           =   1  'Align Top
      Height          =   495
      Left            =   0
      ScaleHeight     =   465
      ScaleWidth      =   7470
      TabIndex        =   0
      Top             =   0
      Width           =   7500
   End
   Begin Menu mnuWin 
      Caption         =   "&Window"
      WindowList      =   -1  'True
   End
End
Sub MDIForm_Load ()
    Form6.Show
End Sub
