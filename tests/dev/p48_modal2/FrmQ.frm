VERSION 5.00
Begin VB.Form FrmQ 
   Caption         =   "FrmQ"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "FrmQ"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.Timer Timer1 
      Interval        =   0
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "FrmQ"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Lg "Q queryunload " & UnloadMode
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Lg "Q unload"
End Sub
