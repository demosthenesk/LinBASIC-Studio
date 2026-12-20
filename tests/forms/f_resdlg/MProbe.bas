Attribute VB_Name = "MProbe"
Option Explicit

Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Declare Function DialogBoxParamA Lib "user32" (ByVal hInstance As Long, ByVal lpTemplateName As Long, ByVal hWndParent As Long, ByVal lpDialogFunc As Long, ByVal dwInitParam As Long) As Long
Private Declare Function DialogBoxParamS Lib "user32" Alias "DialogBoxParamA" (ByVal hInstance As Long, ByVal lpTemplateName As String, ByVal hWndParent As Long, ByVal lpDialogFunc As Long, ByVal dwInitParam As Long) As Long
Private Declare Function CreateDialogParamA Lib "user32" (ByVal hInstance As Long, ByVal lpTemplateName As Long, ByVal hWndParent As Long, ByVal lpDialogFunc As Long, ByVal dwInitParam As Long) As Long
Private Declare Function EndDialog Lib "user32" (ByVal hDlg As Long, ByVal nResult As Long) As Long
Private Declare Function SetDlgItemTextA Lib "user32" (ByVal hDlg As Long, ByVal nID As Long, ByVal s As String) As Long
Private Declare Function GetDlgItemTextA Lib "user32" (ByVal hDlg As Long, ByVal nID As Long, ByVal s As String, ByVal n As Long) As Long
Private Declare Function SetDlgItemInt Lib "user32" (ByVal hDlg As Long, ByVal nID As Long, ByVal v As Long, ByVal bSigned As Long) As Long
Private Declare Function GetDlgItemInt Lib "user32" (ByVal hDlg As Long, ByVal nID As Long, ok As Long, ByVal bSigned As Long) As Long
Private Declare Function CheckDlgButton Lib "user32" (ByVal hDlg As Long, ByVal nID As Long, ByVal c As Long) As Long
Private Declare Function IsDlgButtonChecked Lib "user32" (ByVal hDlg As Long, ByVal nID As Long) As Long
Private Declare Function GetDlgItem Lib "user32" (ByVal hDlg As Long, ByVal nID As Long) As Long
Private Declare Function GetDlgCtrlID Lib "user32" (ByVal hWnd As Long) As Long
Private Declare Function PostMessageA Lib "user32" (ByVal hWnd As Long, ByVal m As Long, ByVal w As Long, ByVal l As Long) As Long
Private Declare Function MapDialogRect Lib "user32" (ByVal hDlg As Long, r As RECT) As Long
Private Declare Function DestroyWindow Lib "user32" (ByVal hWnd As Long) As Long
Private Declare Function IsWindow Lib "user32" (ByVal hWnd As Long) As Long
Private Declare Function GetWindowTextA Lib "user32" (ByVal hWnd As Long, ByVal s As String, ByVal n As Long) As Long
Private Declare Function FindResourceA Lib "kernel32" (ByVal hModule As Long, ByVal lpName As Long, ByVal lpType As Long) As Long
Private Declare Function FindResourceS Lib "kernel32" Alias "FindResourceA" (ByVal hModule As Long, ByVal lpName As String, ByVal lpType As String) As Long
Private Declare Function LoadResource Lib "kernel32" (ByVal hModule As Long, ByVal hRes As Long) As Long
Private Declare Function LockResource Lib "kernel32" (ByVal hResData As Long) As Long
Private Declare Function SizeofResource Lib "kernel32" (ByVal hModule As Long, ByVal hRes As Long) As Long
Private Declare Function LoadStringA Lib "user32" (ByVal hInstance As Long, ByVal uID As Long, ByVal s As String, ByVal n As Long) As Long
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (dst As Any, ByVal src As Long, ByVal n As Long)
Private Declare Function GetModuleHandleA Lib "kernel32" (ByVal lpModuleName As String) As Long

Private Const WM_INITDIALOG As Long = &H110
Private Const WM_COMMAND As Long = &H111
Private Const WM_CLOSE As Long = &H10
Private Const WM_DESTROY As Long = &H2
Private Const WM_APP As Long = &H8000&

Private f As Integer
Private hMod As Long

Private Sub Out(ByVal s As String)
    Print #f, s
End Sub

Private Function DlgText(ByVal h As Long, ByVal id As Long) As String
    Dim b As String, n As Long
    b = String$(256, 0)
    n = GetDlgItemTextA(h, id, b, 256)
    DlgText = Left$(b, n)
End Function

Private Function WinText(ByVal h As Long) As String
    Dim b As String, n As Long
    b = String$(256, 0)
    n = GetWindowTextA(h, b, 256)
    WinText = Left$(b, n)
End Function

Private Sub Cmd(ByVal tag As String, ByVal wParam As Long)
    Out tag & " WM_COMMAND id=" & (wParam And &HFFFF&) & " code=" & (((wParam And &HFFFF0000) \ &H10000) And &HFFFF&)
End Sub

Public Function Dlg1(ByVal hDlg As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
    Dim r As RECT
    Select Case uMsg
    Case WM_INITDIALOG
        Out "d1 WM_INITDIALOG lParam=" & lParam & " caption=" & WinText(hDlg) & " focus-ctl=" & GetDlgCtrlID(wParam)
        Out "d1 ctl 1001=" & GetDlgCtrlID(GetDlgItem(hDlg, 1001)) & " ctl 999=" & GetDlgItem(hDlg, 999)
        Out "d1 static=" & WinText(GetDlgItem(hDlg, 1002)) & " button=" & WinText(GetDlgItem(hDlg, 1))
        r.Left = 10: r.Top = 10: r.Right = 100: r.Bottom = 50
        MapDialogRect hDlg, r
        Out "d1 MapDialogRect " & r.Left & " " & r.Top & " " & r.Right & " " & r.Bottom
        SetDlgItemTextA hDlg, 1001, "Default text"
        Out "d1 text=" & DlgText(hDlg, 1001)
        PostMessageA hDlg, WM_APP + 1, 0, 0
        Dlg1 = 1
    Case WM_APP + 1
        SetDlgItemTextA hDlg, 1001, "typed"
        PostMessageA hDlg, WM_COMMAND, 1, 0
        Dlg1 = 1
    Case WM_COMMAND
        Cmd "d1", wParam
        If (wParam And &HFFFF&) = 1 Then
            Out "d1 OK text=" & DlgText(hDlg, 1001)
            EndDialog hDlg, 1
            Dlg1 = 1
        ElseIf (wParam And &HFFFF&) = 2 Then
            EndDialog hDlg, 2
            Dlg1 = 1
        End If
    Case WM_DESTROY
        Out "d1 WM_DESTROY"
    End Select
End Function

Public Function Dlg2(ByVal hDlg As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
    Dim ok As Long, v As Long
    Select Case uMsg
    Case WM_INITDIALOG
        Out "d2 WM_INITDIALOG lParam=" & lParam & " caption=" & WinText(hDlg)
        SetDlgItemInt hDlg, 2002, -42, 1
        Out "d2 text=" & DlgText(hDlg, 2002)
        v = GetDlgItemInt(hDlg, 2002, ok, 1)
        Out "d2 signed=" & v & " ok=" & ok
        v = GetDlgItemInt(hDlg, 2002, ok, 0)
        Out "d2 unsigned=" & v & " ok=" & ok
        SetDlgItemInt hDlg, 2002, 77, 0
        v = GetDlgItemInt(hDlg, 2002, ok, 0)
        Out "d2 unsigned2=" & v & " ok=" & ok
        Out "d2 checked0=" & IsDlgButtonChecked(hDlg, 2001)
        CheckDlgButton hDlg, 2001, 1
        Out "d2 checked1=" & IsDlgButtonChecked(hDlg, 2001)
        PostMessageA hDlg, WM_CLOSE, 0, 0
        Dlg2 = 1
    Case WM_COMMAND
        Cmd "d2", wParam
        If (wParam And &HFFFF&) = 2 Then
            EndDialog hDlg, 7
            Dlg2 = 1
        End If
    Case WM_CLOSE
        Out "d2 WM_CLOSE"
    Case WM_DESTROY
        Out "d2 WM_DESTROY"
    End Select
End Function

Public Function Dlg3(ByVal hDlg As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
    If uMsg = WM_INITDIALOG Then
        Out "d3 WM_INITDIALOG caption=" & WinText(hDlg) & " static=" & WinText(GetDlgItem(hDlg, 3001))
        EndDialog hDlg, 33
        Dlg3 = 1
    End If
End Function

Public Function Dlg4(ByVal hDlg As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
    If uMsg = WM_INITDIALOG Then
        Out "d4 WM_INITDIALOG lParam=" & lParam
        Dlg4 = 1
    ElseIf uMsg = WM_DESTROY Then
        Out "d4 WM_DESTROY"
    End If
End Function

Public Sub Main()
    Dim r As Long, h As Long, p As Long, n As Long, b() As Byte, s As String, i As Long
    f = FreeFile
    Open App.Path & "\expected\f_resdlg.txt" For Output As #f
    hMod = GetModuleHandleA(vbNullString)
    Out "same module=" & (hMod = App.hInstance)

    r = DialogBoxParamA(hMod, 101, 0, AddressOf Dlg1, 1234)
    Out "d1 ret=" & r

    r = DialogBoxParamA(App.hInstance, 102, 0, AddressOf Dlg2, 5)
    Out "d2 ret=" & r & " err=" & Err.LastDllError

    r = DialogBoxParamA(hMod, 108, 0, AddressOf Dlg3, 0)
    Out "t108 ret=" & r & " err=" & Err.LastDllError
    r = DialogBoxParamA(hMod, 109, 0, AddressOf Dlg3, 0)
    Out "t109 ret=" & r & " err=" & Err.LastDllError
    r = DialogBoxParamS(hMod, "NAMEDDLG", 0, AddressOf Dlg3, 0)
    Out "d3 ret=" & r
    r = DialogBoxParamS(hMod, "#105", 0, AddressOf Dlg3, 0)
    Out "d3b ret=" & r

    h = CreateDialogParamA(hMod, 104, 0, AddressOf Dlg4, 99)
    Out "d4 window=" & (h <> 0) & " IsWindow=" & IsWindow(h) & " caption=" & WinText(h) & " static=" & WinText(GetDlgItem(h, 4001))
    DestroyWindow h
    Out "d4 after IsWindow=" & IsWindow(h)

    r = DialogBoxParamA(hMod, 999, 0, AddressOf Dlg3, 0)
    Out "missing ret=" & r & " err=" & Err.LastDllError

    h = FindResourceA(hMod, 101, 5)
    Out "dialog 101 found=" & (h <> 0) & " size=" & SizeofResource(hMod, h)
    h = FindResourceS(hMod, "NAMEDDLG", "#5")
    Out "dialog NAMEDDLG found=" & (h <> 0) & " size=" & SizeofResource(hMod, h)
    h = FindResourceS(hMod, "MYDATA", "MYTYPE")
    n = SizeofResource(hMod, h)
    Out "MYDATA found=" & (h <> 0) & " size=" & n
    If h Then
        p = LockResource(LoadResource(hMod, h))
        ReDim b(n - 1)
        CopyMemory b(0), p, n
        s = ""
        For i = 0 To n - 1: s = s & Right$("0" & Hex$(b(i)), 2): Next
        Out "MYDATA bytes=" & s
    End If
    h = FindResourceA(hMod, 1, 6)
    Out "string block 1 found=" & (h <> 0) & " size=" & SizeofResource(hMod, h)
    s = String$(100, 0)
    n = LoadStringA(hMod, 10, s, 100)
    Out "LoadString 10=" & n & " " & Left$(s, n)
    n = LoadStringA(hMod, 11, s, 5)
    Out "LoadString 11 cap5=" & n & " " & Left$(s, n)
    n = LoadStringA(hMod, 12, s, 100)
    Out "LoadString 12=" & n
    Out "LoadResString 10=" & LoadResString(10)
    h = FindResourceA(hMod, 77, 5)
    Out "dialog 77 found=" & (h <> 0) & " err=" & Err.LastDllError
    h = FindResourceA(hMod, 1, 77)
    Out "type 77 found=" & (h <> 0) & " err=" & Err.LastDllError
    Out "end"
    Close #f
End Sub
