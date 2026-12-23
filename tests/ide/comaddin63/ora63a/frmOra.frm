VERSION 5.00
Begin VB.Form frmOra
   Caption         =   "LbOra63A"
   ClientHeight    =   1200
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1200
   ScaleWidth      =   3000
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1
      Interval        =   400
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "frmOra"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Load()
    L "  frmOra Load"
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    L "  frmOra timer"
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    L "  frmOra Unload"
End Sub
