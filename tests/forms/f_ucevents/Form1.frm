VERSION 5.00
Begin VB.Form Form1 
   BorderStyle     =   1  'Fixed Single
   Caption         =   "UC events"
   ClientHeight    =   3600
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   4800
   KeyPreview      =   -1  'True
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   StartUpPosition =   0  'Manual
   Begin UCEvents.UCBox UCBox1 
      Height          =   1500
      Left            =   2400
      TabIndex        =   1
      Top             =   240
      Width           =   2000
      _ExtentX        =   3528
      _ExtentY        =   2646
   End
   Begin UCEvents.UCKey UCKey1 
      Height          =   900
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   1500
      _ExtentX        =   2646
      _ExtentY        =   1588
   End
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   300
      Left            =   4200
      Top             =   3000
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Type POINTAPI
    X As Long
    Y As Long
End Type
Private Declare Function SetCursorPos Lib "user32" (ByVal X As Long, ByVal Y As Long) As Long
Private Declare Function ClientToScreen Lib "user32" (ByVal hWnd As Long, lpPoint As POINTAPI) As Long
Private Declare Sub mouse_event Lib "user32" (ByVal dwFlags As Long, ByVal dx As Long, ByVal dy As Long, ByVal cButtons As Long, ByVal dwExtraInfo As Long)
Private Const LEFTDOWN = &H2, LEFTUP = &H4

Private mStep As Integer

Private Sub Pump()
    Dim t As Single
    t = Timer
    Do
        DoEvents
    Loop While Timer - t < 0.3 And Timer >= t
End Sub

Private Sub ClickAt(ByVal hWnd As Long, ByVal X As Long, ByVal Y As Long)
    Dim p As POINTAPI
    p.X = X
    p.Y = Y
    ClientToScreen hWnd, p
    SetCursorPos p.X, p.Y
    Pump
    mouse_event LEFTDOWN, 0, 0, 0, 0
    Pump
    mouse_event LEFTUP, 0, 0, 0, 0
    Pump
End Sub

Private Sub Form_Load()
    StartLog
    WriteLog "load"
    Timer1.Enabled = True
End Sub

Private Sub Form_KeyDown(KeyCode As Integer, Shift As Integer)
    WriteLog "form keydown " & KeyCode & " " & Shift
End Sub
Private Sub Form_KeyPress(KeyAscii As Integer)
    WriteLog "form keypress " & KeyAscii
End Sub
Private Sub Form_KeyUp(KeyCode As Integer, Shift As Integer)
    WriteLog "form keyup " & KeyCode & " " & Shift
End Sub
Private Sub Form_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    WriteLog "form mousedown " & Button
End Sub
Private Sub Form_Click()
    WriteLog "form click"
End Sub
Private Sub UCKey1_GotFocus()
    WriteLog "form uckey1 gotfocus"
End Sub
Private Sub UCKey1_LostFocus()
    WriteLog "form uckey1 lostfocus"
End Sub
Private Sub UCKey1_Clicked()
    WriteLog "form uckey1 clicked"
End Sub
Private Sub UCBox1_GotFocus()
    WriteLog "form ucbox1 gotfocus"
End Sub
Private Sub UCBox1_LostFocus()
    WriteLog "form ucbox1 lostfocus"
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    mStep = mStep + 1
    WriteLog "-- step " & mStep
    Select Case mStep
    Case 1
        UCKey1.SetFocus
        Pump
        SendKeys "a"
        Pump
    Case 2
        SendKeys "{RIGHT}"
        Pump
    Case 3
        UCBox1.SetFocus
        Pump
        SendKeys "b"
        Pump
        WriteLog "text [" & UCBox1.TextValue & "]"
    Case 4
        ClickAt UCKey1.hWnd, 20, 15
    Case 5
        ClickAt UCBox1.hWnd, 20, 80
    Case 6
        ClickAt UCBox1.hWnd, 20, 10
    Case 7
        ClickAt Me.hWnd, 300, 200
    Case 8
        SendKeys "c"
        Pump
        WriteLog "text [" & UCBox1.TextValue & "] " & Me.ActiveControl.Name
    Case Else
        WriteLog "end"
        Unload Me
        Exit Sub
    End Select
    Timer1.Enabled = True
End Sub
