Attribute VB_Name = "M"
' w_sysctl - the window classes of Windows and comctl32 made with CreateWindowEx on a form (Phase 20.17): Button,
' Edit, ComboBox, ListBox, msctls_progress32, msctls_trackbar32, SysListView32, SysTreeView32, SysDateTimePick32,
' msctls_statusbar32 - their messages, GetClassName / GetWindowLong / GetDlgItem / DestroyWindow, and what they tell
' the form (WM_COMMAND, WM_NOTIFY) through SetWindowSubclass.
Option Explicit

Private Type INITCOMMONCONTROLSEX_T
    dwSize As Long
    dwICC As Long
End Type
Private Type LVCOLUMN
    mask As Long
    fmt As Long
    cx As Long
    pszText As String
    cchTextMax As Long
    iSubItem As Long
End Type
Private Type LVITEM
    mask As Long
    iItem As Long
    iSubItem As Long
    state As Long
    stateMask As Long
    pszText As String
    cchTextMax As Long
    iImage As Long
    lParam As Long
    iIndent As Long
End Type
Private Type TVITEM
    mask As Long
    hItem As Long
    state As Long
    stateMask As Long
    pszText As String
    cchTextMax As Long
    iImage As Long
    iSelectedImage As Long
    cChildren As Long
    lParam As Long
End Type
Private Type TVINSERTSTRUCT
    hParent As Long
    hInsertAfter As Long
    item As TVITEM
End Type
Private Type SYSTEMTIME
    wYear As Integer
    wMonth As Integer
    wDayOfWeek As Integer
    wDay As Integer
    wHour As Integer
    wMinute As Integer
    wSecond As Integer
    wMilliseconds As Integer
End Type
Private Type NMHDR
    hwndFrom As Long
    idFrom As Long
    code As Long
End Type
Private Type NMLISTVIEW
    hdr As NMHDR
    iItem As Long
    iSubItem As Long
    uNewState As Long
    uOldState As Long
    uChanged As Long
End Type

Private Declare Function InitCommonControlsEx Lib "comctl32" (iccex As INITCOMMONCONTROLSEX_T) As Long
Private Declare Function CreateWindowEx Lib "user32" Alias "CreateWindowExA" (ByVal dwExStyle As Long, ByVal lpClassName As String, ByVal lpWindowName As String, ByVal dwStyle As Long, ByVal x As Long, ByVal y As Long, ByVal nWidth As Long, ByVal nHeight As Long, ByVal hWndParent As Long, ByVal hMenu As Long, ByVal hInstance As Long, lpParam As Any) As Long
Private Declare Function DestroyWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function IsWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, lParam As Any) As Long
Private Declare Function SendMessageLong Lib "user32" Alias "SendMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function SendMessageStr Lib "user32" Alias "SendMessageA" (ByVal hwnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As String) As Long
Private Declare Function GetClassName Lib "user32" Alias "GetClassNameA" (ByVal hwnd As Long, ByVal lpClassName As String, ByVal nMaxCount As Long) As Long
Private Declare Function GetWindowText Lib "user32" Alias "GetWindowTextA" (ByVal hwnd As Long, ByVal lpString As String, ByVal cch As Long) As Long
Private Declare Function GetWindowLong Lib "user32" Alias "GetWindowLongA" (ByVal hwnd As Long, ByVal nIndex As Long) As Long
Private Declare Function GetDlgItem Lib "user32" (ByVal hDlg As Long, ByVal nIDDlgItem As Long) As Long
Private Declare Function SetWindowSubclass Lib "comctl32" Alias "#410" (ByVal hwnd As Long, ByVal pfnSubclass As Long, ByVal uIdSubclass As Long, ByVal dwRefData As Long) As Long
Private Declare Function RemoveWindowSubclass Lib "comctl32" Alias "#412" (ByVal hwnd As Long, ByVal pfnSubclass As Long, ByVal uIdSubclass As Long) As Long
Private Declare Function DefSubclassProc Lib "comctl32" Alias "#413" (ByVal hwnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)

Private Const WS_CHILD As Long = &H40000000
Private Const WS_VISIBLE As Long = &H10000000
Private Const WM_SETTEXT As Long = &HC
Private Const WM_GETTEXT As Long = &HD
Private Const WM_GETTEXTLENGTH As Long = &HE
Private Const WM_COMMAND As Long = &H111
Private Const WM_NOTIFY As Long = &H4E

Private logging As Boolean

Public Function LogPath() As String
    LogPath = App.Path & "\expected\w_sysctl.txt"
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
    Load Form1
    Unload Form1
    WriteLog "== end"
End Sub

Private Function Addr(ByVal a As Long) As Long
    Addr = a
End Function

Public Function SubProc(ByVal hwnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long, ByVal uIdSubclass As Long, ByVal dwRefData As Long) As Long
    If logging Then
        If uMsg = WM_COMMAND Then
            WriteLog "  WM_COMMAND id " & (wParam And &HFFFF&) & " code " & ((wParam And &HFFFF0000) \ &H10000 And &HFFFF&)
        ElseIf uMsg = WM_NOTIFY Then
            Dim h As NMHDR
            CopyMemory h, ByVal lParam, Len(h)
            If h.code <> -12 Then              ' (NM_CUSTOMDRAW: when it paints)
                If h.code = -100 Or h.code = -101 Then
                    Dim nl As NMLISTVIEW
                    CopyMemory nl, ByVal lParam, Len(nl)
                    WriteLog "  WM_NOTIFY id " & h.idFrom & " code " & h.code & " item " & nl.iItem & " new " & nl.uNewState & " old " & nl.uOldState & " changed " & nl.uChanged
                Else
                    WriteLog "  WM_NOTIFY id " & h.idFrom & " code " & h.code
                End If
            End If
        End If
    End If
    SubProc = DefSubclassProc(hwnd, uMsg, wParam, lParam)
End Function

Private Function ClassOf(ByVal h As Long) As String
    Dim b As String, n As Long
    b = Space$(64)
    n = GetClassName(h, b, 64)
    ClassOf = Left$(b, n)
End Function

Private Function TextOf(ByVal h As Long) As String
    Dim b As String, n As Long
    b = Space$(260)
    n = GetWindowText(h, b, 260)
    TextOf = Left$(b, n)
End Function

Private Function Make(ByVal cls As String, ByVal title As String, ByVal style As Long, ByVal x As Long, ByVal y As Long, ByVal w As Long, ByVal h As Long, ByVal parent As Long, ByVal id As Long) As Long
    Make = CreateWindowEx(0, cls, title, WS_CHILD Or WS_VISIBLE Or style, x, y, w, h, parent, id, App.hInstance, ByVal 0&)
    WriteLog cls & ": " & (Make <> 0) & " class " & ClassOf(Make) & " id " & GetWindowLong(Make, -12) & " dlgitem " & (GetDlgItem(parent, id) = Make)
End Function

Private Function TvAdd(ByVal tv As Long, ByVal parent As Long, ByVal text As String) As Long
    Dim ins As TVINSERTSTRUCT
    ins.hParent = parent
    ins.hInsertAfter = &HFFFF0002          ' TVI_LAST
    ins.item.mask = 1 Or 4                 ' TVIF_TEXT, TVIF_PARAM
    ins.item.pszText = text
    ins.item.lParam = Len(text)
    TvAdd = SendMessage(tv, &H1100, 0, ins)
End Function

Private Function TvText(ByVal tv As Long, ByVal h As Long) As String
    Dim it As TVITEM
    If h = 0 Then TvText = "(none)": Exit Function
    it.mask = 1 Or 4
    it.hItem = h
    it.pszText = String$(64, 0)
    it.cchTextMax = 64
    SendMessage tv, &H110C, 0, it
    TvText = Left$(it.pszText, InStr(it.pszText & vbNullChar, vbNullChar) - 1) & "/" & it.lParam
End Function

Private Function LvText(ByVal lv As Long, ByVal i As Long, ByVal s As Long) As String
    Dim it As LVITEM, n As Long
    it.iSubItem = s
    it.pszText = String$(64, 0)
    it.cchTextMax = 64
    n = SendMessage(lv, &H102D, i, it)
    LvText = Left$(it.pszText, n)
End Function

Public Sub RunAll(ByVal f As Long)
    Dim icc As INITCOMMONCONTROLSEX_T, r As Long, s As String, b As String
    icc.dwSize = Len(icc)
    icc.dwICC = &HFF
    WriteLog "InitCommonControlsEx " & InitCommonControlsEx(icc)
    WriteLog "subclass " & SetWindowSubclass(f, Addr(AddressOf SubProc), 1, 0)
    logging = True

    ' ---- Button (BS_AUTOCHECKBOX)
    Dim hb As Long
    hb = Make("BUTTON", "Check me", 3, 8, 8, 120, 20, f, 101)
    WriteLog "text " & TextOf(hb)
    SendMessageLong hb, &HF1, 1, 0                 ' BM_SETCHECK
    WriteLog "check " & SendMessageLong(hb, &HF0, 0, 0)
    WriteLog "click"
    SendMessageLong hb, &HF5, 0, 0                 ' BM_CLICK
    WriteLog "check " & SendMessageLong(hb, &HF0, 0, 0)

    ' ---- Edit
    Dim he As Long
    he = Make("EDIT", "first", &H80, 8, 32, 120, 20, f, 102)   ' ES_AUTOHSCROLL
    WriteLog "settext"
    SendMessageStr he, WM_SETTEXT, 0, "hello world"
    WriteLog "length " & SendMessageLong(he, WM_GETTEXTLENGTH, 0, 0)
    b = Space$(64)
    r = SendMessageStr(he, WM_GETTEXT, 64, b)
    WriteLog "gettext " & r & " " & Left$(b, r)

    ' ---- ComboBox (CBS_DROPDOWNLIST)
    Dim hc As Long
    hc = Make("COMBOBOX", "", 3 Or &H200000, 8, 56, 120, 120, f, 103)   ' WS_VSCROLL
    WriteLog "add " & SendMessageStr(hc, &H143, 0, "one") & SendMessageStr(hc, &H143, 0, "two") & SendMessageStr(hc, &H143, 0, "three")
    WriteLog "count " & SendMessageLong(hc, &H146, 0, 0)
    WriteLog "setcursel " & SendMessageLong(hc, &H14E, 2, 0)
    WriteLog "getcursel " & SendMessageLong(hc, &H147, 0, 0)
    b = Space$(64)
    r = SendMessageStr(hc, &H148, 1, b)
    WriteLog "lbtext " & r & " " & Left$(b, r) & " len " & SendMessageLong(hc, &H149, 2, 0)

    ' ---- ListBox (LBS_NOTIFY)
    Dim hl As Long
    hl = Make("LISTBOX", "", 1 Or &H800000, 8, 80, 120, 80, f, 104)     ' WS_BORDER
    WriteLog "add " & SendMessageStr(hl, &H180, 0, "alpha") & SendMessageStr(hl, &H180, 0, "beta")
    WriteLog "count " & SendMessageLong(hl, &H18B, 0, 0)
    WriteLog "setcursel " & SendMessageLong(hl, &H186, 1, 0)
    WriteLog "getcursel " & SendMessageLong(hl, &H188, 0, 0)
    b = Space$(64)
    r = SendMessageStr(hl, &H189, 0, b)
    WriteLog "gettext " & r & " " & Left$(b, r)

    ' ---- progress bar
    Dim hp As Long
    hp = Make("msctls_progress32", "", 0, 140, 8, 120, 16, f, 105)
    WriteLog "setrange32 " & SendMessageLong(hp, &H406, 0, 200)
    WriteLog "setpos " & SendMessageLong(hp, &H402, 50, 0)
    WriteLog "setpos " & SendMessageLong(hp, &H402, 80, 0)
    WriteLog "getpos " & SendMessageLong(hp, &H408, 0, 0)

    ' ---- trackbar
    Dim ht As Long
    ht = Make("msctls_trackbar32", "", 0, 140, 32, 120, 24, f, 106)
    SendMessageLong ht, &H406, 1, 10 * &H10000 + 0   ' TBM_SETRANGE 0..10
    SendMessageLong ht, &H405, 1, 7                  ' TBM_SETPOS
    WriteLog "getpos " & SendMessageLong(ht, &H400, 0, 0) & " max " & SendMessageLong(ht, &H402, 0, 0)

    ' ---- list view (LVS_REPORT)
    Dim hv As Long, col As LVCOLUMN, it As LVITEM, i As Long
    hv = Make("SysListView32", "", 1, 140, 64, 220, 100, f, 107)
    col.mask = 2 Or 4                                ' LVCF_WIDTH, LVCF_TEXT
    col.cx = 100
    col.pszText = "Name"
    WriteLog "insertcolumn " & SendMessage(hv, &H101B, 0, col)
    col.cx = 60
    col.pszText = "Size"
    WriteLog "insertcolumn " & SendMessage(hv, &H101B, 1, col)
    WriteLog "columnwidth " & SendMessageLong(hv, &H101D, 0, 0) & " " & SendMessageLong(hv, &H101D, 1, 0)
    For i = 0 To 2
        it.mask = 1 Or 4                             ' LVIF_TEXT, LVIF_PARAM
        it.iItem = i
        it.iSubItem = 0
        it.pszText = "item" & i
        it.lParam = 100 + i
        WriteLog "insertitem " & SendMessage(hv, &H1007, 0, it)
        it.iSubItem = 1
        it.pszText = CStr((i + 1) * 10)
        r = SendMessage(hv, &H102E, i, it)
    Next
    WriteLog "count " & SendMessageLong(hv, &H1004, 0, 0)
    WriteLog "text " & LvText(hv, 1, 0) & " " & LvText(hv, 1, 1) & " " & LvText(hv, 2, 1)
    it.mask = 4
    it.iItem = 2
    it.iSubItem = 0
    r = SendMessage(hv, &H1005, 0, it)
    WriteLog "getitem " & r & " param " & it.lParam
    WriteLog "select 1"
    it.stateMask = 2
    it.state = 2
    r = SendMessage(hv, &H102B, 1, it)
    WriteLog "selected " & SendMessageLong(hv, &H1032, 0, 0) & " next " & SendMessageLong(hv, &H100C, -1, 2)
    WriteLog "delete 0"
    r = SendMessageLong(hv, &H1008, 0, 0)
    WriteLog "count " & SendMessageLong(hv, &H1004, 0, 0) & " text " & LvText(hv, 0, 0)

    ' ---- tree view (TVS_HASBUTTONS, TVS_HASLINES, TVS_LINESATROOT)
    Dim hv2 As Long, ra As Long, ra1 As Long, rb As Long
    hv2 = Make("SysTreeView32", "", 7, 370, 8, 150, 150, f, 108)
    ra = TvAdd(hv2, 0, "A")
    ra1 = TvAdd(hv2, ra, "A1")
    rb = TvAdd(hv2, 0, "Bee")
    WriteLog "count " & SendMessageLong(hv2, &H1105, 0, 0) & " handles " & (ra <> 0 And ra1 <> 0 And rb <> 0)
    WriteLog "root " & TvText(hv2, SendMessageLong(hv2, &H110A, 0, 0))
    WriteLog "child " & TvText(hv2, SendMessageLong(hv2, &H110A, 4, ra))
    WriteLog "next " & TvText(hv2, SendMessageLong(hv2, &H110A, 1, ra))
    WriteLog "parent " & TvText(hv2, SendMessageLong(hv2, &H110A, 3, ra1))
    WriteLog "next of last " & TvText(hv2, SendMessageLong(hv2, &H110A, 1, rb))
    WriteLog "expand " & SendMessageLong(hv2, &H1102, 2, ra)
    WriteLog "state " & (SendMessageLong(hv2, &H1127, ra, &H20) And &H20)
    WriteLog "select A1"
    r = SendMessageLong(hv2, &H110B, 9, ra1)
    WriteLog "caret " & TvText(hv2, SendMessageLong(hv2, &H110A, 9, 0))

    ' ---- date and time picker
    Dim hd As Long, st As SYSTEMTIME
    hd = Make("SysDateTimePick32", "", 0, 370, 170, 150, 22, f, 109)
    st.wYear = 2026: st.wMonth = 12: st.wDay = 2: st.wHour = 10: st.wMinute = 20: st.wSecond = 30
    WriteLog "setsystemtime " & SendMessage(hd, &H1002, 0, st)
    Dim st2 As SYSTEMTIME
    r = SendMessage(hd, &H1001, 0, st2)
    WriteLog "getsystemtime " & r & " " & st2.wYear & "-" & st2.wMonth & "-" & st2.wDay & " " & st2.wHour & ":" & st2.wMinute & ":" & st2.wSecond & " dow " & st2.wDayOfWeek

    ' ---- status bar
    Dim hs As Long, parts(1) As Long
    hs = Make("msctls_statusbar32", "ready", 0, 0, 0, 0, 0, f, 110)
    WriteLog "text " & TextOf(hs)
    parts(0) = 100: parts(1) = -1
    WriteLog "setparts " & SendMessage(hs, &H404, 2, parts(0))
    WriteLog "getparts " & SendMessageLong(hs, &H406, 0, 0)
    WriteLog "settext " & SendMessageStr(hs, &H401, 1, "two")
    b = Space$(64)
    r = SendMessageStr(hs, &H402, 1, b)
    WriteLog "gettext " & (r And &HFFFF&) & " " & Left$(b, r And &HFFFF&)

    ' ---- destroy
    WriteLog "destroy " & DestroyWindow(hl) & " iswindow " & IsWindow(hl) & " dlgitem " & GetDlgItem(f, 104)
    logging = False
    WriteLog "unsubclass " & RemoveWindowSubclass(f, Addr(AddressOf SubProc), 1)
End Sub
