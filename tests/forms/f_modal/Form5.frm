VERSION 5.00
Begin VB.Form Form5
   Caption         =   "Form5"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   400
   ClientWidth     =   3500
   LinkTopic       =   "Form5"
   ScaleHeight     =   1500
   ScaleWidth      =   3500
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1
      Interval        =   200
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "Form5"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Timer1_Timer()
    Timer1.Enabled = False
    WriteLog "11 Form5 hides itself"
    Me.Hide
End Sub
