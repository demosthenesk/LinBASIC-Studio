VERSION 5.00
Begin VB.UserControl UCWo
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1800
   ScaleHeight     =   600
   ScaleWidth      =   1800
   Windowless      =   -1  'True
End
Attribute VB_Name = "UCWo"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 21 oracle: an opaque windowless user control, its mouse events
Public Event Mouse(ByVal What As String)

Private Sub UserControl_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    RaiseEvent Mouse("down " & Button & " " & Shift & " " & X & " " & Y)
End Sub

Private Sub UserControl_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    RaiseEvent Mouse("up " & Button & " " & Shift & " " & X & " " & Y)
End Sub

Private Sub UserControl_Click()
    RaiseEvent Mouse("click")
End Sub

Private Sub UserControl_DblClick()
    RaiseEvent Mouse("dblclick")
End Sub
