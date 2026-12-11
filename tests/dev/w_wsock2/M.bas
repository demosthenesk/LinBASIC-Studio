Attribute VB_Name = "M"
' Phase 36 w_wsock2 (VB6 oracle VB-TESTS/DEV-36 s2, Windows 7): WSAAsyncSelect / WSAAsyncGetHostByName - FD_* messages
' to a window (a subclassed form); the order of the messages of one socket, those of the sockets one by one
Option Explicit
Public Type SOCKADDR_IN
    sin_family As Integer
    sin_port As Integer
    sin_addr As Long
    sin_zero(0 To 7) As Byte
End Type
Public Type WSADATA
    wVersion As Integer
    wHighVersion As Integer
    szDescription(0 To 256) As Byte
    szSystemStatus(0 To 128) As Byte
    iMaxSockets As Integer
    iMaxUdpDg As Integer
    lpVendorInfo As Long
End Type
Public Type HOSTENT
    h_name As Long
    h_aliases As Long
    h_addrtype As Integer
    h_length As Integer
    h_addr_list As Long
End Type
Public Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Public Declare Function lstrlenA Lib "kernel32" (ByVal lpString As Long) As Long
Public Declare Function GetLastError Lib "kernel32" () As Long
Public Declare Function SetLastError Lib "kernel32" (ByVal e As Long) As Long
Public Declare Function GetFileAttributes Lib "kernel32" Alias "GetFileAttributesA" (ByVal f As String) As Long
Public Declare Function SetWindowLong Lib "user32" Alias "SetWindowLongA" (ByVal hWnd As Long, ByVal nIndex As Long, ByVal dwNewLong As Long) As Long
Public Declare Function CallWindowProc Lib "user32" Alias "CallWindowProcA" (ByVal lpPrevWndFunc As Long, ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Public Declare Function WSAStartup Lib "ws2_32" (ByVal wVersionRequired As Long, lpWSAData As WSADATA) As Long
Public Declare Function WSACleanup Lib "ws2_32" () As Long
Public Declare Function WSAGetLastError Lib "ws2_32" () As Long
Public Declare Function WSAAsyncSelect Lib "ws2_32" (ByVal s As Long, ByVal hWnd As Long, ByVal wMsg As Long, ByVal lEvent As Long) As Long
Public Declare Function WSAAsyncGetHostByName Lib "ws2_32" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal name As String, buf As Any, ByVal buflen As Long) As Long
Public Declare Function WSACancelAsyncRequest Lib "ws2_32" (ByVal hTask As Long) As Long
Public Declare Function ws_socket Lib "ws2_32" Alias "socket" (ByVal af As Long, ByVal stype As Long, ByVal protocol As Long) As Long
Public Declare Function ws_bind Lib "ws2_32" Alias "bind" (ByVal s As Long, name As SOCKADDR_IN, ByVal namelen As Long) As Long
Public Declare Function ws_listen Lib "ws2_32" Alias "listen" (ByVal s As Long, ByVal backlog As Long) As Long
Public Declare Function ws_accept Lib "ws2_32" Alias "accept" (ByVal s As Long, addr As Any, addrlen As Any) As Long
Public Declare Function ws_connect Lib "ws2_32" Alias "connect" (ByVal s As Long, name As SOCKADDR_IN, ByVal namelen As Long) As Long
Public Declare Function ws_send Lib "ws2_32" Alias "send" (ByVal s As Long, buf As Any, ByVal buflen As Long, ByVal flags As Long) As Long
Public Declare Function ws_recv Lib "ws2_32" Alias "recv" (ByVal s As Long, buf As Any, ByVal buflen As Long, ByVal flags As Long) As Long
Public Declare Function ws_sendto Lib "ws2_32" Alias "sendto" (ByVal s As Long, buf As Any, ByVal buflen As Long, ByVal flags As Long, sto As SOCKADDR_IN, ByVal tolen As Long) As Long
Public Declare Function ws_recvfrom Lib "ws2_32" Alias "recvfrom" (ByVal s As Long, buf As Any, ByVal buflen As Long, ByVal flags As Long, sfrom As SOCKADDR_IN, fromlen As Long) As Long
Public Declare Function ws_shutdown Lib "ws2_32" Alias "shutdown" (ByVal s As Long, ByVal how As Long) As Long
Public Declare Function ws_closesocket Lib "ws2_32" Alias "closesocket" (ByVal s As Long) As Long
Public Declare Function ws_ioctlsocket Lib "ws2_32" Alias "ioctlsocket" (ByVal s As Long, ByVal cmd As Long, argp As Long) As Long
Public Declare Function ws_getsockname Lib "ws2_32" Alias "getsockname" (ByVal s As Long, name As SOCKADDR_IN, namelen As Long) As Long
Public Declare Function ws_htons Lib "ws2_32" Alias "htons" (ByVal hostshort As Long) As Integer
Public Declare Function ws_ntohs Lib "ws2_32" Alias "ntohs" (ByVal netshort As Long) As Integer
Public Declare Function ws_inet_addr Lib "ws2_32" Alias "inet_addr" (ByVal cp As String) As Long

Public Const WM_USER = &H400, WM_SRV = WM_USER + 10, WM_CLI = WM_USER + 11, WM_ACC = WM_USER + 12, WM_RES = WM_USER + 13
Public Const WM_UDP = WM_USER + 14, WM_BAD = WM_USER + 15, WM_RES2 = WM_USER + 16
Public Const FD_READ = 1, FD_WRITE = 2, FD_OOB = 4, FD_ACCEPT = 8, FD_CONNECT = 16, FD_CLOSE = 32
Public Const FIONBIO = &H8004667E, GWL_WNDPROC = -4

Public OldProc As Long, gHwnd As Long
Public sSrv As Long, sCli As Long, sAcc As Long, sUdp As Long, sUdp2 As Long, sBad As Long, pt As Long
Public logSrv As String, logCli As String, logAcc As String, logRes As String, logUdp As String, logBad As String
Public hRes As Long, hRes2 As Long, resBuf(0 To 1023) As Byte, resBuf2(0 To 1023) As Byte
Public accReads As Long, cliDone As Boolean, accDone As Boolean, srvDone As Boolean, badDone As Boolean, udpDone As Boolean

Function Ev(ByVal lp As Long) As String
    Dim e As Long, s As String
    e = lp And &HFFFF&
    If e And FD_READ Then s = s & "READ "
    If e And FD_WRITE Then s = s & "WRITE "
    If e And FD_OOB Then s = s & "OOB "
    If e And FD_ACCEPT Then s = s & "ACCEPT "
    If e And FD_CONNECT Then s = s & "CONNECT "
    If e And FD_CLOSE Then s = s & "CLOSE "
    Ev = s & "err " & ((lp And &HFFFF0000) \ &H10000 And &HFFFF&)
End Function
Function SA(ByVal ip As String, ByVal p As Long) As SOCKADDR_IN
    SA.sin_family = 2
    SA.sin_port = ws_htons(p)
    SA.sin_addr = ws_inet_addr(ip)
End Function
Function Recv(ByVal s As Long, ByVal n As Long) As String
    Dim b() As Byte, r As Long, e As Long
    ReDim b(0 To n - 1)
    r = ws_recv(s, b(0), n, 0)
    e = Err.LastDllError
    If r > 0 Then Recv = "recv " & r & " [" & StrConv(LeftB$(b, r), vbUnicode) & "]" Else Recv = "recv " & r & " err " & e
End Function
Function Send(ByVal s As Long, ByVal t As String) As String
    Dim b() As Byte, r As Long, e As Long
    b = StrConv(t, vbFromUnicode)
    r = ws_send(s, b(0), UBound(b) + 1, 0)
    e = Err.LastDllError
    Send = "send " & r & IIf(r < 0, " err " & e, "")
End Function

Public Function WndProc(ByVal hWnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
    Select Case uMsg
    Case WM_SRV
        logSrv = logSrv & Ev(lParam) & IIf(wParam = sSrv, "", " (other socket)") & "; "
        If (lParam And FD_ACCEPT) <> 0 And sAcc = 0 Then
            sAcc = ws_accept(sSrv, ByVal 0&, ByVal 0&)
            logSrv = logSrv & "accept " & IIf(sAcc <> -1, "ok", "err " & Err.LastDllError) & "; "
            logAcc = logAcc & "async " & WSAAsyncSelect(sAcc, gHwnd, WM_ACC, FD_READ Or FD_WRITE Or FD_CLOSE) & "; "
        End If
    Case WM_CLI
        logCli = logCli & Ev(lParam) & "; "
        If lParam And FD_CONNECT Then logCli = logCli & Send(sCli, "ping-pong") & "; "
        If lParam And FD_READ Then logCli = logCli & Recv(sCli, 100) & "; ": logCli = logCli & "shutdown " & ws_shutdown(sCli, 1) & "; "
        If lParam And FD_CLOSE Then logCli = logCli & Recv(sCli, 100) & "; close " & ws_closesocket(sCli) & "; ": cliDone = True
    Case WM_ACC
        If wParam <> sAcc Then logAcc = logAcc & "(other socket) "
        logAcc = logAcc & Ev(lParam) & "; "
        If lParam And FD_READ Then
            accReads = accReads + 1
            logAcc = logAcc & Recv(sAcc, 4) & "; "
            If accReads = 3 Then logAcc = logAcc & Send(sAcc, "answer") & "; "
        End If
        If lParam And FD_CLOSE Then logAcc = logAcc & Recv(sAcc, 100) & "; close " & ws_closesocket(sAcc) & "; ": accDone = True
    Case WM_RES, WM_RES2
        Dim h As HOSTENT, q As Long, a As Long, bb(0 To 3) As Byte
        logRes = logRes & IIf(uMsg = WM_RES, "res1", "res2") & " handle " & IIf(wParam = IIf(uMsg = WM_RES, hRes, hRes2), "same", "other") & " len " & IIf((lParam And &HFFFF&) > 0, "set", "0") & " err " & ((lParam And &HFFFF0000) \ &H10000 And &HFFFF&)
        If uMsg = WM_RES And (lParam And &HFFFF0000) = 0 Then
            CopyMemory h, resBuf(0), 16
            CopyMemory q, ByVal h.h_addr_list, 4
            CopyMemory a, ByVal q, 4
            CopyMemory bb(0), a, 4
            logRes = logRes & " type " & h.h_addrtype & " len " & h.h_length & " first " & bb(0) & "." & bb(1) & "." & bb(2) & "." & bb(3) & " name in buffer " & IIf(h.h_name >= VarPtr(resBuf(0)) And h.h_name < VarPtr(resBuf(0)) + 1024, "yes", "no")
        End If
        logRes = logRes & "; "
    Case WM_UDP
        Dim sa2 As SOCKADDR_IN, n As Long, b(0 To 99) As Byte, r As Long
        logUdp = logUdp & Ev(lParam) & "; "
        If lParam And FD_READ Then
            n = 16
            r = ws_recvfrom(sUdp, b(0), 100, 0, sa2, n)
            logUdp = logUdp & "recvfrom " & r & " " & Chr$(b(0)) & "; "
            If r = 3 Then udpDone = True
        End If
    Case WM_BAD
        logBad = logBad & Ev(lParam) & "; "
        If lParam And FD_CONNECT Then badDone = True: ws_closesocket sBad
    End Select
    WndProc = CallWindowProc(OldProc, hWnd, uMsg, wParam, lParam)
End Function
