VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "EC"
   ClientHeight    =   2400
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   2400
   ScaleWidth      =   4800
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Load()
    Debug.Print "load"
    Me.Tag = "t"
    Work 3
    Unload Me
End Sub

Private Sub Work(ByVal n As Long)
    Dim k As Long
    k = n + 1
    Debug.Print "w"; n; k; Me.Tag
End Sub
