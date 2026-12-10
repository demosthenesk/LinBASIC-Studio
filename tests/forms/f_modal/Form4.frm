VERSION 5.00
Begin VB.Form Form4
   Caption         =   "Form4"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   400
   ClientWidth     =   3500
   LinkTopic       =   "Form4"
   ScaleHeight     =   1500
   ScaleWidth      =   3500
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1
      Interval        =   200
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "Form4"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Timer1_Timer()
    Timer1.Enabled = False
    WriteLog "6 in modal Form4: Form2 enabled " & En(Form2.hWnd) & ", Form1 enabled " & En(Form1.hWnd) & ", owner is Form2 " & (GetWindow(Me.hWnd, GW_OWNER) = Form2.hWnd)
    Unload Me
End Sub
