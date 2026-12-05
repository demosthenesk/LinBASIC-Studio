Attribute VB_Name = "M"
' w_winproc - a window of the program's own class, without forms (Phase 20.11, GitHub issue #10): RegisterClassEx
' with AddressOf WndProc in its WNDCLASSEX, CreateWindowEx, SendMessage to it, EnumThreadWindows and SetTimer with
' AddressOf, the message loop ended by WM_DESTROY, App.hInstance. Windows only (the windows of user32).
Option Explicit

Private Type WNDCLASSEX
    cbSize As Long
    style As Long
    lpfnWndProc As Long
    cbClsExtra As Long
    cbWndExtra As Long
    hInstance As Long
    hIcon As Long
    hCursor As Long
    hbrBackground As Long
    lpszMenuName As String
    lpszClassName As String
    hIconSm As Long
End Type
Private Type POINTAPI
    x As Long
    y As Long
End Type
Private Type MSG
    hwnd As Long
    message As Long
    wParam As Long
    lParam As Long
    time As Long
    pt As POINTAPI
End Type

Private Declare Function RegisterClassEx Lib "user32" Alias "RegisterClassExA" (pcWndClassEx As WNDCLASSEX) As Integer
Private Declare Function UnregisterClass Lib "user32" Alias "UnregisterClassA" (ByVal lpClassName As String, ByVal hInstance As Long) As Long
Private Declare Function CreateWindowEx Lib "user32" Alias "CreateWindowExA" (ByVal dwExStyle As Long, ByVal lpClassName As String, ByVal lpWindowName As String, ByVal dwStyle As Long, ByVal x As Long, ByVal y As Long, ByVal nWidth As Long, ByVal nHeight As Long, ByVal hWndParent As Long, ByVal hMenu As Long, ByVal hInstance As Long, ByVal lpParam As Any) As Long
Private Declare Function DestroyWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function GetMessage Lib "user32" Alias "GetMessageA" (lpMsg As MSG, ByVal hwnd As Long, ByVal wMsgFilterMin As Long, ByVal wMsgFilterMax As Long) As Long
Private Declare Function TranslateMessage Lib "user32" (lpMsg As MSG) As Long
Private Declare Function DispatchMessage Lib "user32" Alias "DispatchMessageA" (lpMsg As MSG) As Long
Private Declare Function DefWindowProc Lib "user32" Alias "DefWindowProcA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Sub PostQuitMessage Lib "user32" (ByVal nExitCode As Long)
Private Declare Function EnumThreadWindows Lib "user32" (ByVal dwThreadId As Long, ByVal lpfn As Long, ByVal lParam As Long) As Long
Private Declare Function GetCurrentThreadId Lib "kernel32" () As Long
Private Declare Function SetTimer Lib "user32" (ByVal hwnd As Long, ByVal nIDEvent As Long, ByVal uElapse As Long, ByVal lpTimerFunc As Long) As Long
Private Declare Function KillTimer Lib "user32" (ByVal hwnd As Long, ByVal nIDEvent As Long) As Long
Private Declare Function GetModuleHandle Lib "kernel32" Alias "GetModuleHandleA" (ByVal lpModuleName As String) As Long
Private Declare Function GetWindowText Lib "user32" Alias "GetWindowTextA" (ByVal hwnd As Long, ByVal lpString As String, ByVal cch As Long) As Long

Private Const WM_DESTROY As Long = &H2
Private Const WM_CREATE As Long = &H1
Private Const WM_USER As Long = &H400
Private Const CLASS_NAME As String = "LinBASICTestClass"

Dim f As Integer, hMain As Long, found As Long, created As Long, ticks As Long

Sub P(s As String)
    Print #f, s
End Sub

Sub Main()
    f = FreeFile
    Open App.Path & "\expected\w_winproc.txt" For Output As #f
    Dim wc As WNDCLASSEX, m As MSG, r As Long
    P "hinstance " & (App.hInstance = GetModuleHandle(vbNullString))
    wc.cbSize = Len(wc)
    wc.lpfnWndProc = Pass(AddressOf WndProc)
    wc.hInstance = App.hInstance
    wc.lpszClassName = CLASS_NAME
    P "register " & (RegisterClassEx(wc) <> 0)
    hMain = CreateWindowEx(0, CLASS_NAME, "Our window", 0, 0, 0, 100, 100, 0, 0, App.hInstance, ByVal 0&)
    P "create " & (hMain <> 0) & " wm_create " & created
    Dim t As String: t = String$(40, 0)
    r = GetWindowText(hMain, t, 40)
    P "text " & Left$(t, r)
    P "send " & SendMessage(hMain, WM_USER + 1, 7, 9)
    P "send " & SendMessage(hMain, WM_USER + 2, -1, 123456)
    EnumThreadWindows GetCurrentThreadId, AddressOf EnumProc, 77
    P "enum " & found
    P "timer " & (SetTimer(0, 0, 30, AddressOf TimerProc) <> 0)
    Do While GetMessage(m, 0, 0, 0) > 0
        TranslateMessage m
        DispatchMessage m
    Loop
    P "loop end " & m.message & " ticks " & ticks
    P "unregister " & (UnregisterClass(CLASS_NAME, App.hInstance) <> 0)
    Close #f
End Sub

Function Pass(ByVal a As Long) As Long
    Pass = a
End Function

Public Function WndProc(ByVal hwnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
    Select Case uMsg
    Case WM_CREATE
        created = created + 1
        WndProc = 0
    Case WM_USER + 1
        P "wndproc " & wParam & " " & lParam & " " & (hwnd = hMain)
        WndProc = wParam * 6
    Case WM_USER + 2
        P "wndproc " & wParam & " " & lParam
        WndProc = -5
    Case WM_DESTROY
        P "destroy"
        PostQuitMessage 0
        WndProc = 0
    Case Else
        WndProc = DefWindowProc(hwnd, uMsg, wParam, lParam)
    End Select
End Function

Public Function EnumProc(ByVal hwnd As Long, ByVal lParam As Long) As Long
    If hwnd = hMain And lParam = 77 Then found = found + 1
    EnumProc = 1
End Function

Public Sub TimerProc(ByVal hwnd As Long, ByVal uMsg As Long, ByVal idEvent As Long, ByVal dwTime As Long)
    ticks = ticks + 1
    If ticks = 3 Then
        KillTimer 0, idEvent
        DestroyWindow hMain
    End If
End Sub
