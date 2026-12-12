Attribute VB_Name = "Module1"
Option Explicit
' Phase 38 test f_xwin: the windows of other programs - this program starts itself again ("target": a form
' "LB38 Target") and finds, reads and changes that window with the procedures of user32, then closes it.
' VB6 on Windows 7: a window of Windows; LinBASIC on Linux: a window of X11 (a window manager of EWMH)
Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private Declare Function FindWindow Lib "user32" Alias "FindWindowA" (ByVal lpClassName As String, ByVal lpWindowName As String) As Long
Private Declare Function FindWindowEx Lib "user32" Alias "FindWindowExA" (ByVal hWnd1 As Long, ByVal hWnd2 As Long, ByVal lpsz1 As String, ByVal lpsz2 As String) As Long
Private Declare Function GetWindowText Lib "user32" Alias "GetWindowTextA" (ByVal hwnd As Long, ByVal lpString As String, ByVal cch As Long) As Long
Private Declare Function GetWindowTextLength Lib "user32" Alias "GetWindowTextLengthA" (ByVal hwnd As Long) As Long
Private Declare Function SetWindowText Lib "user32" Alias "SetWindowTextA" (ByVal hwnd As Long, ByVal lpString As String) As Long
Private Declare Function GetClassName Lib "user32" Alias "GetClassNameA" (ByVal hwnd As Long, ByVal lpClassName As String, ByVal nMaxCount As Long) As Long
Private Declare Function IsWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function IsWindowVisible Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function IsIconic Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function IsZoomed Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function GetWindowThreadProcessId Lib "user32" (ByVal hwnd As Long, lpdwProcessId As Long) As Long
Private Declare Function EnumWindows Lib "user32" (ByVal lpEnumFunc As Long, ByVal lParam As Long) As Long
Private Declare Function GetWindow Lib "user32" (ByVal hwnd As Long, ByVal wCmd As Long) As Long
Private Declare Function GetDesktopWindow Lib "user32" () As Long
Private Declare Function GetParent Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function GetWindowLong Lib "user32" Alias "GetWindowLongA" (ByVal hwnd As Long, ByVal nIndex As Long) As Long
Private Declare Function GetWindowRect Lib "user32" (ByVal hwnd As Long, lpRect As RECT) As Long
Private Declare Function MoveWindow Lib "user32" (ByVal hwnd As Long, ByVal x As Long, ByVal y As Long, ByVal nWidth As Long, ByVal nHeight As Long, ByVal bRepaint As Long) As Long
Private Declare Function SetWindowPos Lib "user32" (ByVal hwnd As Long, ByVal hWndInsertAfter As Long, ByVal x As Long, ByVal y As Long, ByVal cx As Long, ByVal cy As Long, ByVal wFlags As Long) As Long
Private Declare Function ShowWindow Lib "user32" (ByVal hwnd As Long, ByVal nCmdShow As Long) As Long
Private Declare Function SetForegroundWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function GetForegroundWindow Lib "user32" () As Long
Private Declare Function PostMessage Lib "user32" Alias "PostMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function SendMessageStr Lib "user32" Alias "SendMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As String) As Long
Private Declare Function SendMessageLng Lib "user32" Alias "SendMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function SendMessageTimeout Lib "user32" Alias "SendMessageTimeoutA" (ByVal hwnd As Long, ByVal msg As Long, ByVal wParam As Long, ByVal lParam As Long, ByVal fuFlags As Long, ByVal uTimeout As Long, lpdwResult As Long) As Long
Private Declare Sub Sleep Lib "kernel32" (ByVal dwMilliseconds As Long)

Private f As Integer
Private gWanted As Long, gFound As Boolean, gCount As Long

Private Sub W(ByVal s As String)
    Print #f, s
End Sub

Private Sub Pause(ByVal ms As Long)
    Dim t As Single
    t = Timer
    Do While (Timer - t) * 1000 < ms And Timer >= t
        DoEvents
        Sleep 20
    Loop
End Sub

Public Function EnumProc(ByVal hwnd As Long, ByVal lParam As Long) As Long
    gCount = gCount + 1
    If hwnd = gWanted Then gFound = True
    EnumProc = 1
End Function

Private Function TextOf(ByVal h As Long) As String
    Dim s As String, n As Long
    s = String$(256, vbNullChar)
    n = GetWindowText(h, s, 256)
    TextOf = Left$(s, n)
End Function

Private Function RectOf(ByVal h As Long) As String
    Dim r As RECT
    GetWindowRect h, r
    RectOf = r.Left & " " & r.Top & " " & (r.Right - r.Left) & " " & (r.Bottom - r.Top)
End Function

' the rectangle wanted, waited for up to 5 seconds (another program moves its window when it gets the message)
Private Function WaitRect(ByVal h As Long, ByVal want As String) As String
    Dim i As Long
    For i = 1 To 100
        If RectOf(h) = want Then Exit For
        Pause 50
    Next
    WaitRect = RectOf(h)
End Function

Private Function WaitIconic(ByVal h As Long, ByVal want As Boolean) As Boolean
    Dim i As Long
    For i = 1 To 100
        If (IsIconic(h) <> 0) = want Then Exit For
        Pause 50
    Next
    WaitIconic = (IsIconic(h) <> 0)
End Function

Private Function WaitZoomed(ByVal h As Long, ByVal want As Boolean) As Boolean
    Dim i As Long
    For i = 1 To 100
        If (IsZoomed(h) <> 0) = want Then Exit For
        Pause 50
    Next
    WaitZoomed = (IsZoomed(h) <> 0)
End Function

Private Function TryActivate(ByVal t As Variant) As String
    On Error Resume Next
    AppActivate t
    TryActivate = "err " & Err.Number
    Err.Clear
End Function

Sub Main()
    If LCase$(Trim$(Command$)) = "target" Then
        frmTarget.Show
        Exit Sub
    End If
    Dim pid As Long, h As Long, i As Long, p As Long, tid As Long, hh As Long, ok As Boolean, s As String, res As Long
    f = FreeFile
    Open App.Path & "\expected\f_xwin.txt" For Output As #f
    W "none " & FindWindow(vbNullString, "LB38 Target")
    pid = Shell("""" & App.Path & "\" & App.EXEName & ".exe"" target", vbNormalFocus)
    For i = 1 To 200
        h = FindWindow(vbNullString, "LB38 Target")
        If h <> 0 Then Exit For
        Pause 50
    Next
    W "found " & (h <> 0)
    If h = 0 Then Close #f: Exit Sub
    Pause 500

    ' reading it
    W "text [" & TextOf(h) & "] " & GetWindowTextLength(h)
    s = String$(256, vbNullChar)
    W "class " & (GetClassName(h, s, 256) > 0)
    W "iswindow " & (IsWindow(h) <> 0) & " visible " & (IsWindowVisible(h) <> 0) & " iconic " & (IsIconic(h) <> 0)
    tid = GetWindowThreadProcessId(h, p)
    W "process " & (p = pid) & " thread " & (tid <> 0)
    W "style visible " & ((GetWindowLong(h, -16) And &H10000000) <> 0)
    W "parent " & GetParent(h)                   ' (its child windows: on X11 they are its own - README)
    W "findex " & (FindWindowEx(0, 0, vbNullString, "LB38 Target") = h)
    gWanted = h: gFound = False: gCount = 0
    EnumWindows AddressOf EnumProc, 0
    W "enumwindows " & gFound & " " & (gCount > 0)
    ok = False
    hh = GetWindow(GetDesktopWindow(), 5)       ' GW_CHILD, then GW_HWNDNEXT
    For i = 1 To 20000
        If hh = 0 Then Exit For
        If hh = h Then ok = True: Exit For
        hh = GetWindow(hh, 2)
    Next
    W "getwindow " & ok
    W "wm_gettextlength " & SendMessageLng(h, &HE, 0, 0)
    s = String$(64, vbNullChar)
    i = SendMessageStr(h, &HD, 64, s)
    W "wm_gettext " & i & " [" & Left$(s, i) & "]"
    W "timeout wm_null " & (SendMessageTimeout(h, 0, 0, 0, 2, 2000, res) <> 0) & " " & res

    ' changing it
    SetForegroundWindow h
    For i = 1 To 60
        If GetForegroundWindow() = h Then Exit For
        Pause 50
    Next
    W "foreground " & (GetForegroundWindow() = h)
    MoveWindow h, 100, 120, 320, 240, 1
    W "movewindow " & WaitRect(h, "100 120 320 240")
    SetWindowPos h, 0, 150, 160, 0, 0, 1 Or 4   ' SWP_NOSIZE Or SWP_NOZORDER
    W "setwindowpos " & WaitRect(h, "150 160 320 240")
    SetWindowPos h, 0, 0, 0, 360, 260, 2 Or 4   ' SWP_NOMOVE Or SWP_NOZORDER
    W "setwindowpos size " & WaitRect(h, "150 160 360 260")
    ShowWindow h, 6                             ' SW_MINIMIZE
    W "minimize " & WaitIconic(h, True) & " visible " & (IsWindowVisible(h) <> 0)
    ShowWindow h, 9                             ' SW_RESTORE
    W "restore " & WaitIconic(h, False)
    ShowWindow h, 3                             ' SW_MAXIMIZE
    W "maximize " & WaitZoomed(h, True)
    ShowWindow h, 9
    W "restore " & WaitZoomed(h, False) & " " & WaitRect(h, "150 160 360 260")

    ' AppActivate: the title, the beginning of it, the task ID; a title of no window
    W "appactivate title " & TryActivate("LB38 Target")
    W "appactivate prefix " & TryActivate("LB38 Tar")
    W "appactivate taskid " & TryActivate(pid)
    W "appactivate none " & TryActivate("No Such Window 38")

    SetWindowText h, "LB38 Renamed"
    For i = 1 To 60
        If TextOf(h) = "LB38 Renamed" Then Exit For
        Pause 50
    Next
    W "settext [" & TextOf(h) & "] " & (FindWindow(vbNullString, "LB38 Renamed") = h)

    ' closing it
    W "postmessage " & PostMessage(h, &H10, 0, 0)    ' WM_CLOSE
    For i = 1 To 200
        If IsWindow(h) = 0 Then Exit For
        Pause 50
    Next
    W "closed " & (IsWindow(h) = 0) & " " & FindWindow(vbNullString, "LB38 Renamed")
    Close #f
End Sub
