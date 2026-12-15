VERSION 5.00
Begin VB.UserControl UCKey 
   BackColor       =   &H00C0FFC0&
   ClientHeight    =   900
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1500
   ScaleHeight     =   900
   ScaleWidth      =   1500
End
Attribute VB_Name = "UCKey"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Event Clicked()

Private Sub UserControl_GotFocus()
    WriteLog "uck gotfocus"
End Sub
Private Sub UserControl_LostFocus()
    WriteLog "uck lostfocus"
End Sub
Private Sub UserControl_EnterFocus()
    WriteLog "uck enterfocus"
End Sub
Private Sub UserControl_ExitFocus()
    WriteLog "uck exitfocus"
End Sub
Private Sub UserControl_KeyDown(KeyCode As Integer, Shift As Integer)
    WriteLog "uck keydown " & KeyCode & " " & Shift
End Sub
Private Sub UserControl_KeyPress(KeyAscii As Integer)
    WriteLog "uck keypress " & KeyAscii
End Sub
Private Sub UserControl_KeyUp(KeyCode As Integer, Shift As Integer)
    WriteLog "uck keyup " & KeyCode & " " & Shift
End Sub
Private Sub UserControl_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    WriteLog "uck mousedown " & Button & " " & Shift & " " & X & " " & Y
End Sub
Private Sub UserControl_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    WriteLog "uck mouseup " & Button & " " & Shift & " " & X & " " & Y
End Sub
Private Sub UserControl_Click()
    WriteLog "uck click"
    RaiseEvent Clicked
End Sub
Private Sub UserControl_DblClick()
    WriteLog "uck dblclick"
End Sub
Public Property Get hWnd() As Long
    hWnd = UserControl.hWnd
End Property
