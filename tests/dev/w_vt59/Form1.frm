VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "vt59"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   348
   ClientWidth     =   3000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   StartUpPosition =   3  'Windows Default
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 59 oracle: wqweto's MST thunks calling the methods InitAddressOfMethod gave
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private o As cVt

Private Sub Pause(ByVal ms As Long)
    Dim t As Single
    t = Timer
    Do While Timer - t < ms / 1000
        DoEvents
    Loop
End Sub

Private Sub Form_Load()
    Dim t As Single, sc As IUnknown, hk As IUnknown
    Set o = New cVt
    LogLine "timer"
    Set TimerObj = InitFireOnceTimerThunk(o, AddrOf(o, 0).TimerProc, 30)
    t = Timer
    Do While o.Count < 3 And Timer - t < 5
        DoEvents
    Loop
    LogLine "count " & o.Count
    Set TimerObj = InitFireOnceTimerThunk(o, AddrOf(o, 0).TimerProc, 50)
    Set TimerObj = Nothing
    Pause 300
    LogLine "released before it fired: count " & o.Count
    Set sc = InitSubclassingThunk(Me.hWnd, o, AddrOf(o, 5).SubclassProc(0, 0, 0, 0, False))
    LogLine "send 1: " & SendMessage(Me.hWnd, &H400 + 77, 1, 2)
    LogLine "send 2: " & SendMessage(Me.hWnd, &H400 + 77, 2, 3)
    Set sc = Nothing
    LogLine "send 3: " & SendMessage(Me.hWnd, &H400 + 77, 1, 4)
    Set hk = InitHookingThunk(5, o, AddrOf(o, 4).CbtHookProc(0, 0, 0, False))
    Load Form2
    Form2.Show
    Pause 200
    Unload Form2
    Set hk = Nothing
    Load Form2
    LogLine "hook released"
    Unload Form2
    LogLine "end"
    Unload Me
End Sub
