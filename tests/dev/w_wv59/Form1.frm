VERSION 5.00
Begin VB.Form Form1
   Caption         =   "w_wv59"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4000
   StartUpPosition =   3  'Windows Default
   Begin VB.PictureBox picHost
      BorderStyle     =   0  'None
      HasDC           =   0   'False
      Height          =   1500
      Left            =   0
      ScaleHeight     =   1500
      ScaleWidth      =   3000
      TabIndex        =   0
      TabStop         =   0   'False
      Top             =   0
      Width           =   3000
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 59b oracle (VB6 on Windows 7 and LinBASIC Studio): what wqweto's cWebView2 does besides WebView2 itself -
' a Collection through the _Collection vtable of a type library (VBWebView2Impl.tlb's IVBCollection: Item / Count /
' Add / Remove give their HRESULT as a Long, no error), and its message pump: a message posted to its own PictureBox
' taken back with PeekMessageW(..., 0, 0, 0, PM_REMOVE) between CoWaitForMultipleHandles calls

Private Type APIPOINT
    x As Long
    y As Long
End Type
Private Type APIMSG
    hWnd As Long
    lMessage As Long
    wParam As Long
    lParam As Long
    lTime As Long
    pt As APIPOINT
End Type
Private Declare Function RegisterWindowMessage Lib "user32" Alias "RegisterWindowMessageW" (ByVal lpString As Long) As Long
Private Declare Function PostMessage Lib "user32" Alias "PostMessageW" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function PeekMessage Lib "user32" Alias "PeekMessageW" (ByVal lpMsg As Long, ByVal hWnd As Long, ByVal wMsgFilterMin As Long, ByVal wMsgFilterMax As Long, ByVal wRemoveMsg As Long) As Long
Private Declare Function TranslateMessage Lib "user32" (ByVal lpMsg As Long) As Long
Private Declare Function DispatchMessage Lib "user32" Alias "DispatchMessageW" (ByVal lpMsg As Long) As Long
Private Declare Function CreateEvent Lib "kernel32" Alias "CreateEventW" (ByVal lpEventAttributes As Long, ByVal bManualReset As Long, ByVal bInitialState As Long, ByVal lpName As Long) As Long
Private Declare Function CoWaitForMultipleHandles Lib "ole32" (ByVal dwFlags As Long, ByVal dwTimeout As Long, ByVal cHandles As Long, pHandles As Long, lpdwindex As Long) As Long
Private Declare Function CloseHandle Lib "kernel32" (ByVal hObject As Long) As Long
Private Declare Sub Sleep Lib "kernel32" (ByVal dwMilliseconds As Long)

Private Sub LogLine(s As String)
    Dim f As Integer
    f = FreeFile
    If Dir$(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    Open App.Path & "\expected\w_wv59.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function pvSearchCollection(cCol As IVBCollection, sKey As String) As Boolean
    pvSearchCollection = (cCol.Item(sKey) >= 0)
End Function

Private Sub TestCollection()
    Dim c As Collection, ic As IVBCollection, v As Variant, n As Long, hr As Long, k As Variant

    Set c = New Collection
    c.Add 42, "P1"
    c.Add "two", "A2"
    LogLine "search P1 " & pvSearchCollection(c, "P1")
    LogLine "search A2 " & pvSearchCollection(c, "A2")
    LogLine "search P3 " & pvSearchCollection(c, "P3")
    Set ic = c
    hr = ic.Item("A2", v)
    LogLine "Item A2 hr " & Hex$(hr) & " value " & v
    hr = ic.Item(1, v)
    LogLine "Item 1 hr " & Hex$(hr) & " value " & v
    hr = ic.Item("nope")
    LogLine "Item nope hr " & Hex$(hr)
    hr = ic.Count(n)
    LogLine "Count hr " & Hex$(hr) & " n " & n
    v = 7
    k = "B3"
    hr = ic.Add(v, k)
    LogLine "Add hr " & Hex$(hr) & " count " & c.Count & " B3 " & c("B3")
    hr = ic.Add(v, k)
    LogLine "Add again hr " & Hex$(hr) & " count " & c.Count
    k = "P1"
    hr = ic.Remove(k)
    LogLine "Remove P1 hr " & Hex$(hr) & " count " & c.Count & " search " & pvSearchCollection(c, "P1")
    hr = ic.Remove(k)
    LogLine "Remove P1 again hr " & Hex$(hr) & " count " & c.Count
End Sub

Private Sub TestPump()
    Dim lMsg As Long, uMsg As APIMSG, k As Long, hEv As Long, got As Long, other As Long

    lMsg = RegisterWindowMessage(StrPtr("cWebView2 Defer Event"))
    LogLine "registered " & (lMsg >= &HC000& And lMsg <= &HFFFF&)
    LogLine "post " & (PostMessage(picHost.hWnd, lMsg, 0, 0) <> 0)
    LogLine "post " & (PostMessage(picHost.hWnd, lMsg, 1, 2) <> 0)
    hEv = CreateEvent(0, 1, 0, 0)
    For k = 1 To 20
        Call Sleep(1)
        Call CoWaitForMultipleHandles(0, 0, 1, hEv, 0)
        Do While PeekMessage(VarPtr(uMsg), 0, 0, 0, 1) <> 0
            Call TranslateMessage(VarPtr(uMsg))
            If uMsg.lMessage = lMsg Then
                got = got + 1
                LogLine "defer msg " & uMsg.wParam & " " & uMsg.lParam & " to picHost " & (uMsg.hWnd = picHost.hWnd)
            Else
                Call DispatchMessage(VarPtr(uMsg))
            End If
            Call CoWaitForMultipleHandles(0, 0, 1, hEv, 0)
        Loop
    Next
    Call CloseHandle(hEv)
    LogLine "got " & got
End Sub

Private Sub Form_Load()
    Show
    TestCollection
    TestPump
    LogLine "done"
    Unload Me
End Sub
