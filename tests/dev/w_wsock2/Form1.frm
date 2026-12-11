VERSION 5.00
Begin VB.Form Form1
   Caption         =   "s2"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1
      Interval        =   100
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private t0 As Single, stage As Long, fo As Integer

Private Sub L(ByVal t As String)
    Print #fo, t
End Sub

Private Sub Form_Load()
    Dim w As WSADATA, sx As SOCKADDR_IN, n As Long, r As Long, v As Long, e As Long
    fo = FreeFile
    Open App.Path & "\expected\w_wsock2.txt" For Output As #fo
    gHwnd = Me.hWnd
    OldProc = SetWindowLong(gHwnd, GWL_WNDPROC, AddressOf WndProc)
    L "startup " & WSAStartup(&H202, w)
    ' a server
    sSrv = ws_socket(2, 1, 0)
    sx = SA("127.0.0.1", 0)
    ws_bind sSrv, sx, 16
    ws_listen sSrv, 5
    n = 16: ws_getsockname sSrv, sx, n: pt = ws_ntohs(sx.sin_port) And &HFFFF&
    L "async srv " & WSAAsyncSelect(sSrv, gHwnd, WM_SRV, FD_ACCEPT Or FD_CLOSE)
    v = 0
    r = ws_ioctlsocket(sSrv, FIONBIO, v)
    L "FIONBIO 0 while async " & r & " err " & Err.LastDllError
    ' a client
    sCli = ws_socket(2, 1, 0)
    L "async cli " & WSAAsyncSelect(sCli, gHwnd, WM_CLI, FD_CONNECT Or FD_READ Or FD_WRITE Or FD_CLOSE)
    sx = SA("127.0.0.1", pt)
    r = ws_connect(sCli, sx, 16)
    L "connect " & r & " err " & Err.LastDllError
    ' names
    hRes = WSAAsyncGetHostByName(gHwnd, WM_RES, "localhost", resBuf(0), 1024)
    L "WSAAsyncGetHostByName " & IIf(hRes <> 0, "handle", "0 err " & Err.LastDllError)
    hRes2 = WSAAsyncGetHostByName(gHwnd, WM_RES2, "no-such-host.invalid", resBuf2(0), 1024)
    L "WSAAsyncGetHostByName bad " & IIf(hRes2 <> 0, "handle", "0 err " & Err.LastDllError)
    t0 = Timer
End Sub

Private Sub Timer1_Timer()
    Dim sx As SOCKADDR_IN, r As Long, n As Long, b(0 To 9) As Byte
    Select Case stage
    Case 0
        If cliDone And accDone Then
            stage = 1
            ' a refused connection, async
            sBad = ws_socket(2, 1, 0)
            L "async bad " & WSAAsyncSelect(sBad, gHwnd, WM_BAD, FD_CONNECT Or FD_WRITE Or FD_CLOSE)
            ws_closesocket sSrv: sSrv = 0
            sx = SA("127.0.0.1", pt)
            r = ws_connect(sBad, sx, 16)
            L "connect bad " & r & " err " & Err.LastDllError
        End If
    Case 1
        If badDone Then
            stage = 2
            sUdp = ws_socket(2, 2, 0)
            sx = SA("127.0.0.1", 0)
            ws_bind sUdp, sx, 16
            n = 16: ws_getsockname sUdp, sx, n
            L "async udp " & WSAAsyncSelect(sUdp, gHwnd, WM_UDP, FD_READ Or FD_WRITE Or FD_CLOSE)
            sUdp2 = ws_socket(2, 2, 0)
            b(0) = 65: b(1) = 66
            sx.sin_addr = ws_inet_addr("127.0.0.1")
            ws_sendto sUdp2, b(0), 1, 0, sx, 16
            b(0) = 66
            ws_sendto sUdp2, b(0), 2, 0, sx, 16
            b(0) = 67
            ws_sendto sUdp2, b(0), 3, 0, sx, 16
        End If
    Case 2
        If udpDone Then stage = 3
    End Select
    If stage = 3 Or Timer - t0 > 15 Then
        Timer1.Enabled = False
        L "srv: " & logSrv
        L "cli: " & logCli
        L "acc: " & logAcc
        L "res: " & logRes
        L "bad: " & logBad
        L "udp: " & logUdp
        L "stage " & stage
        L "cancel done " & WSACancelAsyncRequest(hRes) & " err " & Err.LastDllError
        ws_closesocket sUdp: ws_closesocket sUdp2
        L "cleanup " & WSACleanup()
        L "end"
        Close #fo
        SetWindowLong gHwnd, GWL_WNDPROC, OldProc
        Unload Me
    End If
End Sub
