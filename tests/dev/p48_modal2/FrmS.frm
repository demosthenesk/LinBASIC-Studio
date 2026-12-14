VERSION 5.00
Begin VB.Form FrmS 
   Caption         =   "FrmS"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "FrmS"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.Timer Timer1 
      Interval        =   300
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "FrmS"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Timer1_Timer()
    Timer1.Enabled = False
    Lg "S timer"
    FrmC.Show 1
    Lg "S after modal"
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Lg "S unload"
End Sub
Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Lg "S queryunload " & UnloadMode
End Sub
