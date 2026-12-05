VERSION 5.00
Begin VB.Form FDlg
   Caption         =   "FDlg"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   3000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1
      Enabled         =   0   'False
      Interval        =   200
      Left            =   2400
      Top             =   840
   End
   Begin VB.TextBox Text1
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Text            =   "Text1"
      Top             =   120
      Width           =   2700
   End
End
Attribute VB_Name = "FDlg"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    Tag = "timer"
    Hide
End Sub
