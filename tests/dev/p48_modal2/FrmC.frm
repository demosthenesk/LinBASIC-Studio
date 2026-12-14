VERSION 5.00
Begin VB.Form FrmC 
   Caption         =   "FrmC"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "FrmC"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.Timer Timer1 
      Interval        =   300
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "FrmC"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Timer1_Timer()
    Timer1.Enabled = False
    Lg "C timer"
    Unload FrmS
    Lg "C after unload S, forms " & Forms.Count
    Unload FrmC
    Lg "C after unload C, forms " & Forms.Count
    On Error Resume Next
    FrmP.Show
    Lg "C show P err " & Err.Number & " " & Err.Description
    Err.Clear
    FrmP.Show
    Lg "C show P again err " & Err.Number
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Lg "C unload"
End Sub
Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Lg "C queryunload " & UnloadMode
End Sub
