VERSION 5.00
Begin VB.Form frmTarget 
   Caption         =   "LB38 Target"
   ClientHeight    =   2400
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4200
   LinkTopic       =   "Form1"
   ScaleHeight     =   2400
   ScaleWidth      =   4200
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer tmrLife 
      Interval        =   60000
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "frmTarget"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 38 test f_xwin: the window of "another program" (this program started again with "target")

Private Sub tmrLife_Timer()
    Unload Me                                   ' (at most a minute, if the test did not close it)
End Sub
