Attribute VB_Name = "M"
' w_winmsg - windows of the program's own class (Phase 20.13 b): the messages a window procedure gets and their order
' (WM_NCCREATE, WM_CREATE, WM_SIZE of a popup and a child, WM_DESTROY of the parent before the child's, WM_NCDESTROY),
' WM_CREATE -1 (no window), an unknown class (LastDllError), BeginPaint / FillRect / EndPaint and GetPixel, WM_ERASEBKGND,
' PostMessage and PeekMessage (PM_NOREMOVE, PM_REMOVE, a range), SetTimer of a window without a TimerProc (WM_TIMER),
' KillTimer, GetWindowLong / SetWindowLong (GWL_USERDATA, GWL_WNDPROC: subclassing, CallWindowProc), GetClassName,
' GetParent of a child, the loop ended by PostQuitMessage (its exit code in wParam).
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
Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private Type PAINTSTRUCT
    hdc As Long
    fErase As Long
    rcPaint As RECT
    fRestore As Long
    fIncUpdate As Long
    rgbReserved(31) As Byte
End Type

Private Declare Function RegisterClassEx Lib "user32" Alias "RegisterClassExA" (pcWndClassEx As WNDCLASSEX) As Integer
Private Declare Function UnregisterClass Lib "user32" Alias "UnregisterClassA" (ByVal lpClassName As String, ByVal hInstance As Long) As Long
Private Declare Function CreateWindowEx Lib "user32" Alias "CreateWindowExA" (ByVal dwExStyle As Long, ByVal lpClassName As String, ByVal lpWindowName As String, ByVal dwStyle As Long, ByVal x As Long, ByVal y As Long, ByVal nWidth As Long, ByVal nHeight As Long, ByVal hWndParent As Long, ByVal hMenu As Long, ByVal hInstance As Long, ByVal lpParam As Long) As Long
Private Declare Function DestroyWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function ShowWindow Lib "user32" (ByVal hwnd As Long, ByVal nCmdShow As Long) As Long
Private Declare Function UpdateWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function InvalidateRect Lib "user32" (ByVal hwnd As Long, ByVal lpRect As Long, ByVal bErase As Long) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function PostMessage Lib "user32" Alias "PostMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function GetMessage Lib "user32" Alias "GetMessageA" (lpMsg As MSG, ByVal hwnd As Long, ByVal wMsgFilterMin As Long, ByVal wMsgFilterMax As Long) As Long
Private Declare Function PeekMessage Lib "user32" Alias "PeekMessageA" (lpMsg As MSG, ByVal hwnd As Long, ByVal wMsgFilterMin As Long, ByVal wMsgFilterMax As Long, ByVal wRemoveMsg As Long) As Long
Private Declare Function TranslateMessage Lib "user32" (lpMsg As MSG) As Long
Private Declare Function DispatchMessage Lib "user32" Alias "DispatchMessageA" (lpMsg As MSG) As Long
Private Declare Function DefWindowProc Lib "user32" Alias "DefWindowProcA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function CallWindowProc Lib "user32" Alias "CallWindowProcA" (ByVal lpPrevWndFunc As Long, ByVal hwnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Sub PostQuitMessage Lib "user32" (ByVal nExitCode As Long)
Private Declare Function SetTimer Lib "user32" (ByVal hwnd As Long, ByVal nIDEvent As Long, ByVal uElapse As Long, ByVal lpTimerFunc As Long) As Long
Private Declare Function KillTimer Lib "user32" (ByVal hwnd As Long, ByVal nIDEvent As Long) As Long
Private Declare Function GetWindowLong Lib "user32" Alias "GetWindowLongA" (ByVal hwnd As Long, ByVal nIndex As Long) As Long
Private Declare Function SetWindowLong Lib "user32" Alias "SetWindowLongA" (ByVal hwnd As Long, ByVal nIndex As Long, ByVal dwNewLong As Long) As Long
Private Declare Function GetClassName Lib "user32" Alias "GetClassNameA" (ByVal hwnd As Long, ByVal lpClassName As String, ByVal nMaxCount As Long) As Long
Private Declare Function GetParent Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function IsWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function BeginPaint Lib "user32" (ByVal hwnd As Long, lpPaint As PAINTSTRUCT) As Long
Private Declare Function EndPaint Lib "user32" (ByVal hwnd As Long, lpPaint As PAINTSTRUCT) As Long
Private Declare Function FillRect Lib "user32" (ByVal hdc As Long, lpRect As RECT, ByVal hBrush As Long) As Long
Private Declare Function CreateSolidBrush Lib "gdi32" (ByVal crColor As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal hObject As Long) As Long
Private Declare Function GetDC Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function ReleaseDC Lib "user32" (ByVal hwnd As Long, ByVal hdc As Long) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal hdc As Long, ByVal x As Long, ByVal y As Long) As Long

Private Const WM_NCCREATE As Long = &H81
Private Const WM_NCDESTROY As Long = &H82
Private Const WM_CREATE As Long = &H1
Private Const WM_DESTROY As Long = &H2
Private Const WM_SIZE As Long = &H5
Private Const WM_PAINT As Long = &HF
Private Const WM_ERASEBKGND As Long = &H14
Private Const WM_TIMER As Long = &H113
Private Const WM_USER As Long = &H400
Private Const WS_POPUP As Long = &H80000000
Private Const WS_CHILD As Long = &H40000000
Private Const WS_VISIBLE As Long = &H10000000
Private Const GWL_WNDPROC As Long = -4
Private Const GWL_USERDATA As Long = -21
Private Const PM_NOREMOVE As Long = 0
Private Const PM_REMOVE As Long = 1
Private Const CLASS_NAME As String = "LinBASICMsgClass"

Dim f As Integer, hMain As Long, hChild As Long, hFail As Long, failCreate As Boolean
Dim paints As Long, erases As Long, timers As Long, oldProc As Long

Sub P(s As String)
    Print #f, s
End Sub

Function Who(ByVal h As Long) As String
    If h = 0 Then
        Who = "0"
    ElseIf h = hMain Then
        Who = "main"
    ElseIf h = hChild Then
        Who = "child"
    Else
        Who = "other"
    End If
End Function

Sub Main()
    f = FreeFile
    Open App.Path & "\expected\w_winmsg.txt" For Output As #f
    Dim wc As WNDCLASSEX, m As MSG, r As Long, s As String
    wc.cbSize = Len(wc)
    wc.lpfnWndProc = Pass(AddressOf WndProc)
    wc.hInstance = App.hInstance
    wc.hbrBackground = 0
    wc.lpszClassName = CLASS_NAME
    P "register " & (RegisterClassEx(wc) <> 0)
    P "register again " & (RegisterClassEx(wc) <> 0) & " " & Err.LastDllError

    ' an unknown class; WM_CREATE -1
    r = CreateWindowEx(0, "NoSuchClassHere", "x", WS_POPUP, 0, 0, 10, 10, 0, 0, App.hInstance, 0)
    P "unknown class " & r & " " & Err.LastDllError
    failCreate = True
    r = CreateWindowEx(0, CLASS_NAME, "fail", WS_POPUP, 0, 0, 10, 10, 0, 0, App.hInstance, 0)
    failCreate = False
    P "create -1: " & r & " window " & IsWindow(hFail)

    ' a popup and its child
    hMain = CreateWindowEx(0, CLASS_NAME, "Main", WS_POPUP, 50, 60, 200, 150, 0, 0, App.hInstance, 0)
    P "main " & (hMain <> 0)
    hChild = CreateWindowEx(0, CLASS_NAME, "", WS_CHILD Or WS_VISIBLE, 5, 6, 30, 40, hMain, 7, App.hInstance, 0)
    P "child " & (hChild <> 0) & " parent " & Who(GetParent(hChild))
    s = String$(64, 0)
    r = GetClassName(hMain, s, 64)
    P "class " & Left$(s, r)

    ' painting
    ShowWindow hMain, 5
    P "shown"
    UpdateWindow hMain
    P "paints " & paints & " erases " & erases
    Dim dc As Long: dc = GetDC(hMain)
    P "pixel " & Hex$(GetPixel(dc, 20, 20))
    ReleaseDC hMain, dc
    InvalidateRect hMain, 0, 1
    P "invalidated"
    UpdateWindow hMain
    P "paints " & paints & " erases " & erases
    UpdateWindow hMain
    P "paints again " & paints

    ' window longs, subclassing
    P "userdata " & SetWindowLong(hMain, GWL_USERDATA, 12345) & " " & GetWindowLong(hMain, GWL_USERDATA)
    P "wndproc " & (GetWindowLong(hMain, GWL_WNDPROC) = Pass(AddressOf WndProc))
    oldProc = SetWindowLong(hMain, GWL_WNDPROC, AddressOf SubProc)
    P "old " & (oldProc = Pass(AddressOf WndProc))
    P "send sub " & SendMessage(hMain, WM_USER + 5, 2, 3)
    P "send through " & SendMessage(hMain, WM_USER + 1, 4, 0)
    SetWindowLong hMain, GWL_WNDPROC, oldProc
    P "send back " & SendMessage(hMain, WM_USER + 5, 2, 3)

    ' the queue
    PostMessage hMain, WM_USER + 10, 1, 0
    PostMessage hMain, WM_USER + 11, 2, 0
    PostMessage hMain, WM_USER + 12, 3, 0
    r = PeekMessage(m, 0, WM_USER, WM_USER + 100, PM_NOREMOVE)
    P "peek " & r & " " & Who(m.hwnd) & " " & Hex$(m.message) & " " & m.wParam
    r = PeekMessage(m, 0, WM_USER + 12, WM_USER + 12, PM_REMOVE)
    P "peek range " & r & " " & Hex$(m.message) & " " & m.wParam
    r = PeekMessage(m, 0, WM_USER + 12, WM_USER + 12, PM_REMOVE)
    P "peek range again " & r
    Do While PeekMessage(m, hMain, WM_USER, WM_USER + 100, PM_REMOVE)
        P "got " & Hex$(m.message) & " " & m.wParam
        DispatchMessage m
    Loop

    ' a timer of the window, then the loop
    P "settimer " & (SetTimer(hMain, 5, 20, 0) <> 0)
    Do While GetMessage(m, 0, 0, 0) > 0
        TranslateMessage m
        DispatchMessage m
    Loop
    P "loop end " & Hex$(m.message) & " " & m.wParam & " timers " & timers
    P "window " & IsWindow(hMain) & " " & IsWindow(hChild)
    P "unregister " & (UnregisterClass(CLASS_NAME, App.hInstance) <> 0)
    Close #f
End Sub

Function Pass(ByVal a As Long) As Long
    Pass = a
End Function

Public Function WndProc(ByVal hwnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
    Dim ps As PAINTSTRUCT, rc As RECT, br As Long, hdc As Long
    Select Case uMsg
    Case WM_NCCREATE
        If failCreate Then P "  nccreate (fail)" Else P "  nccreate " & IIf(hMain = 0, "main", "child")
        WndProc = DefWindowProc(hwnd, uMsg, wParam, lParam)
    Case WM_CREATE
        If failCreate Then
            hFail = hwnd
            P "  create (fails)"
            WndProc = -1
        Else
            If hMain = 0 Then P "  create main" Else P "  create child"
            WndProc = 0
        End If
    Case WM_SIZE
        If failCreate Then
            P "  size (fail)"
        Else
            P "  size " & IIf(hMain = 0 Or hwnd = hMain, "main", "child") & " " & (lParam And &HFFFF&) & "x" & (lParam \ &H10000)
        End If
    Case WM_ERASEBKGND
        erases = erases + 1
        P "  erase " & Who(hwnd) & " " & (wParam <> 0)
        WndProc = DefWindowProc(hwnd, uMsg, wParam, lParam)
    Case WM_PAINT
        If hwnd = hMain Then
            paints = paints + 1
            hdc = BeginPaint(hwnd, ps)
            P "  paint hdc " & (hdc <> 0) & " fErase " & ps.fErase & " rc " & ps.rcPaint.Right & "x" & ps.rcPaint.Bottom
            rc.Left = 10: rc.Top = 10: rc.Right = 40: rc.Bottom = 30
            br = CreateSolidBrush(RGB(255, 0, 0))
            FillRect hdc, rc, br
            DeleteObject br
            EndPaint hwnd, ps
        Else
            P "  paint " & Who(hwnd)
            WndProc = DefWindowProc(hwnd, uMsg, wParam, lParam)
        End If
    Case WM_USER + 1
        WndProc = wParam * 10
    Case WM_USER + 5
        WndProc = 99
    Case WM_USER + 10 To WM_USER + 12
        P "  posted " & Hex$(uMsg) & " " & wParam
    Case WM_TIMER
        timers = timers + 1
        If timers = 1 Then P "  timer " & wParam & " " & Who(hwnd)
        If timers = 3 Then
            KillTimer hwnd, wParam
            DestroyWindow hMain
        End If
    Case WM_DESTROY
        If failCreate Then P "  destroy (fail)" Else P "  destroy " & Who(hwnd)
        If hwnd = hMain Then PostQuitMessage 3
    Case WM_NCDESTROY
        If failCreate Then P "  ncdestroy (fail)" Else P "  ncdestroy " & Who(hwnd)
        WndProc = DefWindowProc(hwnd, uMsg, wParam, lParam)
    Case Else
        WndProc = DefWindowProc(hwnd, uMsg, wParam, lParam)
    End Select
End Function

Public Function SubProc(ByVal hwnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
    If uMsg = WM_USER + 5 Then
        SubProc = wParam + lParam
    Else
        SubProc = CallWindowProc(oldProc, hwnd, uMsg, wParam, lParam)
    End If
End Function
