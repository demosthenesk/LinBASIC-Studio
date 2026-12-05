Attribute VB_Name = "M"
' w_subcls - subclassing a form (Phase 20.17): SetWindowLong GWL_WNDPROC with AddressOf and CallWindowProc of the
' old procedure; SetWindowSubclass / DefSubclassProc / GetWindowSubclass / RemoveWindowSubclass of comctl32
' (#410-#413): the newest first, each with its id and data; SendMessage and PostMessage to the form through the
' chain; WM_SETTEXT through it to the form; WM_CLOSE through it to Form_QueryUnload.
Option Explicit

Private Declare Function SetWindowLong Lib "user32" Alias "SetWindowLongA" (ByVal hwnd As Long, ByVal nIndex As Long, ByVal dwNewLong As Long) As Long
Private Declare Function CallWindowProc Lib "user32" Alias "CallWindowProcA" (ByVal lpPrevWndFunc As Long, ByVal hwnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, lParam As Any) As Long
Private Declare Function PostMessage Lib "user32" Alias "PostMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function SetWindowSubclass Lib "comctl32" Alias "#410" (ByVal hwnd As Long, ByVal pfnSubclass As Long, ByVal uIdSubclass As Long, ByVal dwRefData As Long) As Long
Private Declare Function GetWindowSubclass Lib "comctl32" Alias "#411" (ByVal hwnd As Long, ByVal pfnSubclass As Long, ByVal uIdSubclass As Long, pdwRefData As Long) As Long
Private Declare Function RemoveWindowSubclass Lib "comctl32" Alias "#412" (ByVal hwnd As Long, ByVal pfnSubclass As Long, ByVal uIdSubclass As Long) As Long
Private Declare Function DefSubclassProc Lib "comctl32" Alias "#413" (ByVal hwnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long

Private Const GWL_WNDPROC As Long = -4
Private Const WM_USER As Long = &H400
Private Const WM_SETTEXT As Long = &HC
Private Const WM_CLOSE As Long = &H10

Private prevProc As Long
Private posted As Long

Public Function LogPath() As String
    LogPath = App.Path & "\expected\w_subcls.txt"
End Function

Public Sub WriteLog(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open LogPath For Append As #f
    Print #f, s
    Close #f
End Sub

Sub Main()
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(LogPath) <> "" Then Kill LogPath
    WriteLog "== start"
    Form1.Show
End Sub

Private Function Addr(ByVal a As Long) As Long
    Addr = a
End Function

Public Function WndProc(ByVal hwnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
    Select Case uMsg
    Case WM_USER + 1
        WriteLog "wndproc user1 " & wParam & " " & lParam
        WndProc = wParam + lParam
        Exit Function
    Case WM_USER + 2
        WriteLog "wndproc user2 " & wParam
        WndProc = wParam + 1
        Exit Function
    Case WM_USER + 3
        WriteLog "wndproc posted " & wParam
        posted = wParam
        Exit Function
    Case WM_SETTEXT
        WriteLog "wndproc settext"
    Case WM_CLOSE
        WriteLog "wndproc close"
    End Select
    WndProc = CallWindowProc(prevProc, hwnd, uMsg, wParam, lParam)
End Function

Public Function SubA(ByVal hwnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long, ByVal uIdSubclass As Long, ByVal dwRefData As Long) As Long
    If uMsg = WM_USER + 2 Then
        WriteLog "subA " & wParam & " id " & uIdSubclass & " ref " & dwRefData
        SubA = DefSubclassProc(hwnd, uMsg, wParam, lParam) + 100
        Exit Function
    End If
    If uMsg = WM_CLOSE Then WriteLog "subA close"
    SubA = DefSubclassProc(hwnd, uMsg, wParam, lParam)
End Function

Public Function SubB(ByVal hwnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long, ByVal uIdSubclass As Long, ByVal dwRefData As Long) As Long
    If uMsg = WM_USER + 2 Then
        WriteLog "subB " & wParam & " id " & uIdSubclass & " ref " & dwRefData
        SubB = DefSubclassProc(hwnd, uMsg, wParam * 10, lParam) + 1000
        Exit Function
    End If
    If uMsg = WM_USER + 4 Then
        WriteLog "subB keeps user4"
        SubB = 77
        Exit Function
    End If
    SubB = DefSubclassProc(hwnd, uMsg, wParam, lParam)
End Function

Public Sub RunTests()
    Dim h As Long, r As Long, ref As Long, t0 As Single
    h = Form1.hwnd
    prevProc = SetWindowLong(h, GWL_WNDPROC, AddressOf WndProc)
    WriteLog "hooked " & (prevProc <> 0)
    r = SendMessage(h, WM_USER + 1, 5, ByVal 7&)
    WriteLog "user1 -> " & r
    WriteLog "set A " & SetWindowSubclass(h, Addr(AddressOf SubA), 1, 100)
    WriteLog "set B " & SetWindowSubclass(h, Addr(AddressOf SubB), 2, 200)
    r = SendMessage(h, WM_USER + 2, 3, ByVal 0&)
    WriteLog "user2 -> " & r
    r = SendMessage(h, WM_USER + 4, 0, ByVal 0&)
    WriteLog "user4 -> " & r
    r = GetWindowSubclass(h, Addr(AddressOf SubA), 1, ref)
    WriteLog "get A " & r & " " & ref
    r = GetWindowSubclass(h, Addr(AddressOf SubB), 9, ref)
    WriteLog "get B9 " & r
    WriteLog "remove B " & RemoveWindowSubclass(h, Addr(AddressOf SubB), 2)
    r = SendMessage(h, WM_USER + 2, 4, ByVal 0&)
    WriteLog "user2 -> " & r
    PostMessage h, WM_USER + 3, 9, 0
    WriteLog "posted before " & posted
    t0 = Timer
    Do While posted = 0 And Timer - t0 < 3
        DoEvents
    Loop
    WriteLog "posted after " & posted
    r = SendMessage(h, WM_SETTEXT, 0, ByVal "New caption")
    WriteLog "caption " & Form1.Caption
    r = SendMessage(Form1.Text1.hwnd, WM_USER + 1, 1, ByVal 1&)
    WriteLog "text1 user1 -> " & r
    WriteLog "remove A " & RemoveWindowSubclass(h, Addr(AddressOf SubA), 1)
    WriteLog "remove A again " & RemoveWindowSubclass(h, Addr(AddressOf SubA), 1)
    SetWindowSubclass h, Addr(AddressOf SubA), 1, 100
    SendMessage h, WM_CLOSE, 0, ByVal 0&
End Sub
