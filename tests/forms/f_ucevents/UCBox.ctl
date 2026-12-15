VERSION 5.00
Begin VB.UserControl UCBox 
   BackColor       =   &H00FFC0C0&
   ClientHeight    =   1500
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2000
   ScaleHeight     =   1500
   ScaleWidth      =   2000
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   0
      TabIndex        =   0
      Text            =   ""
      Top             =   0
      Width           =   1800
   End
End
Attribute VB_Name = "UCBox"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Private Sub Text1_GotFocus()
    WriteLog "ucb text1 gotfocus"
End Sub
Private Sub Text1_KeyDown(KeyCode As Integer, Shift As Integer)
    WriteLog "ucb text1 keydown " & KeyCode
End Sub
Private Sub Text1_KeyPress(KeyAscii As Integer)
    WriteLog "ucb text1 keypress " & KeyAscii
End Sub
Private Sub Text1_KeyUp(KeyCode As Integer, Shift As Integer)
    WriteLog "ucb text1 keyup " & KeyCode
End Sub
Private Sub Text1_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    WriteLog "ucb text1 mousedown " & Button
End Sub
Private Sub Text1_Click()
    WriteLog "ucb text1 click"
End Sub
Private Sub UserControl_EnterFocus()
    WriteLog "ucb enterfocus"
End Sub
Private Sub UserControl_ExitFocus()
    WriteLog "ucb exitfocus"
End Sub
Private Sub UserControl_KeyDown(KeyCode As Integer, Shift As Integer)
    WriteLog "ucb keydown " & KeyCode
End Sub
Private Sub UserControl_KeyPress(KeyAscii As Integer)
    WriteLog "ucb keypress " & KeyAscii
End Sub
Private Sub UserControl_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    WriteLog "ucb mousedown " & Button & " " & X & " " & Y
End Sub
Private Sub UserControl_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    WriteLog "ucb mouseup " & Button & " " & X & " " & Y
End Sub
Private Sub UserControl_Click()
    WriteLog "ucb click"
End Sub
Public Property Get TextValue() As String
    TextValue = Text1.Text
End Property
Public Property Get hWnd() As Long
    hWnd = UserControl.hWnd
End Property
