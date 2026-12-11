Attribute VB_Name = "M"
' Phase 36 w_wsock1 (VB6 oracle VB-TESTS/DEV-36 s1, Windows 7): Winsock by Declare (ws2_32 / wsock32) - the
' synchronous calls, their results and errors (Err.LastDllError; WSAGetLastError through a Declare is 0 in VB6, the
' runtime clears the error of the thread after every Declare call - oracle s3 - so the test does not print it)
Option Explicit
Private Type WSADATA
    wVersion As Integer
    wHighVersion As Integer
    szDescription(0 To 256) As Byte
    szSystemStatus(0 To 128) As Byte
    iMaxSockets As Integer
    iMaxUdpDg As Integer
    lpVendorInfo As Long
End Type
Private Type SOCKADDR_IN
    sin_family As Integer
    sin_port As Integer
    sin_addr As Long
    sin_zero(0 To 7) As Byte
End Type
Private Type HOSTENT
    h_name As Long
    h_aliases As Long
    h_addrtype As Integer
    h_length As Integer
    h_addr_list As Long
End Type
Private Type SERVENT
    s_name As Long
    s_aliases As Long
    s_port As Integer
    s_pad As Integer
    s_proto As Long
End Type
Private Type PROTOENT
    p_name As Long
    p_aliases As Long
    p_proto As Integer
End Type
Private Type FDSET
    fd_count As Long
    fd_array(0 To 63) As Long
End Type
Private Type TIMEVAL
    tv_sec As Long
    tv_usec As Long
End Type
Private Type LINGER
    l_onoff As Integer
    l_linger As Integer
End Type
Private Type ADDRINFO
    ai_flags As Long
    ai_family As Long
    ai_socktype As Long
    ai_protocol As Long
    ai_addrlen As Long
    ai_canonname As Long
    ai_addr As Long
    ai_next As Long
End Type
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function lstrlenA Lib "kernel32" (ByVal lpString As Long) As Long
Private Declare Sub Sleep Lib "kernel32" (ByVal ms As Long)
Private Declare Function WSAStartup Lib "ws2_32" (ByVal wVersionRequired As Long, lpWSAData As WSADATA) As Long
Private Declare Function WSACleanup Lib "ws2_32" () As Long
Private Declare Function WSAGetLastError Lib "ws2_32" () As Long
Private Declare Sub WSASetLastError Lib "ws2_32" (ByVal iError As Long)
Private Declare Function ws_socket Lib "ws2_32" Alias "socket" (ByVal af As Long, ByVal stype As Long, ByVal protocol As Long) As Long
Private Declare Function ws_bind Lib "ws2_32" Alias "bind" (ByVal s As Long, name As SOCKADDR_IN, ByVal namelen As Long) As Long
Private Declare Function ws_listen Lib "ws2_32" Alias "listen" (ByVal s As Long, ByVal backlog As Long) As Long
Private Declare Function ws_accept Lib "ws2_32" Alias "accept" (ByVal s As Long, addr As Any, addrlen As Any) As Long
Private Declare Function ws_connect Lib "ws2_32" Alias "connect" (ByVal s As Long, name As SOCKADDR_IN, ByVal namelen As Long) As Long
Private Declare Function ws_send Lib "ws2_32" Alias "send" (ByVal s As Long, buf As Any, ByVal buflen As Long, ByVal flags As Long) As Long
Private Declare Function ws_recv Lib "ws2_32" Alias "recv" (ByVal s As Long, buf As Any, ByVal buflen As Long, ByVal flags As Long) As Long
Private Declare Function ws_sendto Lib "ws2_32" Alias "sendto" (ByVal s As Long, buf As Any, ByVal buflen As Long, ByVal flags As Long, sto As SOCKADDR_IN, ByVal tolen As Long) As Long
Private Declare Function ws_recvfrom Lib "ws2_32" Alias "recvfrom" (ByVal s As Long, buf As Any, ByVal buflen As Long, ByVal flags As Long, sfrom As SOCKADDR_IN, fromlen As Long) As Long
Private Declare Function ws_shutdown Lib "ws2_32" Alias "shutdown" (ByVal s As Long, ByVal how As Long) As Long
Private Declare Function ws_closesocket Lib "ws2_32" Alias "closesocket" (ByVal s As Long) As Long
Private Declare Function ws_select Lib "ws2_32" Alias "select" (ByVal nfds As Long, readfds As Any, writefds As Any, exceptfds As Any, timeout As Any) As Long
Private Declare Function ws_ioctlsocket Lib "ws2_32" Alias "ioctlsocket" (ByVal s As Long, ByVal cmd As Long, argp As Long) As Long
Private Declare Function ws_setsockopt Lib "ws2_32" Alias "setsockopt" (ByVal s As Long, ByVal level As Long, ByVal optname As Long, optval As Any, ByVal optlen As Long) As Long
Private Declare Function ws_getsockopt Lib "ws2_32" Alias "getsockopt" (ByVal s As Long, ByVal level As Long, ByVal optname As Long, optval As Any, optlen As Long) As Long
Private Declare Function ws_getsockname Lib "ws2_32" Alias "getsockname" (ByVal s As Long, name As SOCKADDR_IN, namelen As Long) As Long
Private Declare Function ws_getpeername Lib "ws2_32" Alias "getpeername" (ByVal s As Long, name As SOCKADDR_IN, namelen As Long) As Long
Private Declare Function ws_htons Lib "ws2_32" Alias "htons" (ByVal hostshort As Long) As Integer
Private Declare Function ws_ntohs Lib "ws2_32" Alias "ntohs" (ByVal netshort As Long) As Integer
Private Declare Function ws_htonl Lib "ws2_32" Alias "htonl" (ByVal hostlong As Long) As Long
Private Declare Function ws_inet_addr Lib "ws2_32" Alias "inet_addr" (ByVal cp As String) As Long
Private Declare Function ws_inet_ntoa Lib "ws2_32" Alias "inet_ntoa" (ByVal inaddr As Long) As Long
Private Declare Function ws_gethostbyname Lib "ws2_32" Alias "gethostbyname" (ByVal name As String) As Long
Private Declare Function ws_gethostbyaddr Lib "ws2_32" Alias "gethostbyaddr" (addr As Long, ByVal alen As Long, ByVal atype As Long) As Long
Private Declare Function ws_gethostname Lib "ws2_32" Alias "gethostname" (ByVal name As String, ByVal namelen As Long) As Long
Private Declare Function ws_getservbyname Lib "ws2_32" Alias "getservbyname" (ByVal name As String, ByVal proto As String) As Long
Private Declare Function ws_getservbyport Lib "ws2_32" Alias "getservbyport" (ByVal port As Long, ByVal proto As String) As Long
Private Declare Function ws_getprotobyname Lib "ws2_32" Alias "getprotobyname" (ByVal name As String) As Long
Private Declare Function ws_getprotobynumber Lib "ws2_32" Alias "getprotobynumber" (ByVal number As Long) As Long
Private Declare Function ws_getaddrinfo Lib "ws2_32" Alias "getaddrinfo" (ByVal node As String, ByVal service As String, hints As Any, res As Long) As Long
Private Declare Sub ws_freeaddrinfo Lib "ws2_32" Alias "freeaddrinfo" (ByVal ai As Long)
Private Declare Function WSAAddressToStringA Lib "ws2_32" (lpsaAddress As Any, ByVal dwAddressLength As Long, ByVal lpProtocolInfo As Long, ByVal lpszAddressString As String, lpdwAddressStringLength As Long) As Long
Private Declare Function WSAStringToAddressA Lib "ws2_32" (ByVal AddressString As String, ByVal AddressFamily As Long, ByVal lpProtocolInfo As Long, lpAddress As Any, lpAddressLength As Long) As Long
Private Declare Function ws_inet_pton Lib "ws2_32" Alias "inet_pton" (ByVal Family As Long, ByVal pszAddrString As String, pAddrBuf As Any) As Long
Private Declare Function ws_inet_ntop Lib "ws2_32" Alias "inet_ntop" (ByVal Family As Long, pAddr As Any, ByVal pStringBuf As String, ByVal StringBufSize As Long) As Long
Private Declare Function WSASocketA Lib "ws2_32" (ByVal af As Long, ByVal stype As Long, ByVal protocol As Long, ByVal lpProtocolInfo As Long, ByVal g As Long, ByVal dwFlags As Long) As Long
Private Declare Function WSAIsBlocking Lib "wsock32" () As Long
Private Declare Function WSACancelBlockingCall Lib "wsock32" () As Long
Private Declare Function v1_WSAStartup Lib "wsock32" Alias "WSAStartup" (ByVal wVersionRequired As Long, lpWSAData As WSADATA) As Long
Private Declare Function v1_WSACleanup Lib "wsock32" Alias "WSACleanup" () As Long
Private Declare Function v1_socket Lib "wsock32" Alias "socket" (ByVal af As Long, ByVal stype As Long, ByVal protocol As Long) As Long
Private Declare Function v1_setsockopt Lib "wsock32" Alias "setsockopt" (ByVal s As Long, ByVal level As Long, ByVal optname As Long, optval As Any, ByVal optlen As Long) As Long
Private Declare Function v1_getsockopt Lib "wsock32" Alias "getsockopt" (ByVal s As Long, ByVal level As Long, ByVal optname As Long, optval As Any, optlen As Long) As Long
Private Declare Function v1_closesocket Lib "wsock32" Alias "closesocket" (ByVal s As Long) As Long
Private Declare Function WSARecvEx Lib "wsock32" (ByVal s As Long, buf As Any, ByVal buflen As Long, flags As Long) As Long

Private Const AF_INET = 2, AF_INET6 = 23, SOCK_STREAM = 1, SOCK_DGRAM = 2, IPPROTO_TCP = 6, IPPROTO_UDP = 17, IPPROTO_IP = 0
Private Const SOL_SOCKET = &HFFFF&, SO_REUSEADDR = 4, SO_KEEPALIVE = 8, SO_BROADCAST = &H20, SO_LINGER = &H80, SO_SNDBUF = &H1001
Private Const SO_RCVBUF = &H1002, SO_RCVTIMEO = &H1006, SO_ERROR = &H1007, SO_TYPE = &H1008, TCP_NODELAY = 1, SO_ACCEPTCONN = 2
Private Const FIONBIO = &H8004667E, FIONREAD = &H4004667F, MSG_PEEK = 2
Private Const IP_TTL = 4, IP_MULTICAST_TTL = 10, IP_MULTICAST_LOOP = 11
Private Const SOCKET_ERROR = -1, INVALID_SOCKET = -1

Private fo As Integer

Sub L(ByVal t As String)
    Print #fo, t
End Sub
Function LE() As String                     ' the error of the last call: Err.LastDllError
    LE = Err.LastDllError
End Function
Function R(ByVal r0 As Long) As String     ' a result: the number, and the error when it is SOCKET_ERROR
    Dim e As String
    e = LE()
    If r0 = SOCKET_ERROR Then R = "-1 err " & e Else R = CStr(r0)
End Function
Function Ok(ByVal r0 As Long) As String     ' a socket: "sock" when it is one
    Dim e As String
    e = LE()
    If r0 = INVALID_SOCKET Then Ok = "INVALID err " & e Else Ok = "sock"
End Function
Function PStr(ByVal p As Long) As String
    Dim n As Long, s As String
    If p = 0 Then PStr = "<null>": Exit Function
    n = lstrlenA(p)
    If n = 0 Then PStr = "": Exit Function
    s = String$(n, 0)
    CopyMemory ByVal s, ByVal p, n
    PStr = s
End Function
Function BStr(b() As Byte) As String
    Dim i As Long, s As String
    For i = LBound(b) To UBound(b)
        If b(i) = 0 Then Exit For
        s = s & Chr$(b(i))
    Next
    BStr = s
End Function
Function Dotted(ByVal a As Long) As String
    Dim b(0 To 3) As Byte
    CopyMemory b(0), a, 4
    Dotted = b(0) & "." & b(1) & "." & b(2) & "." & b(3)
End Function
Function Port(sa As SOCKADDR_IN) As Long
    Port = ws_ntohs(sa.sin_port) And &HFFFF&
End Function
Function SA(ByVal ip As String, ByVal p As Long) As SOCKADDR_IN
    SA.sin_family = AF_INET
    SA.sin_port = ws_htons(p)
    SA.sin_addr = ws_inet_addr(ip)
End Function
Function Host(ByVal p As Long) As String     ' a HOSTENT: its type, length, first address, how many names / addresses
    Dim h As HOSTENT, a As Long, q As Long, n As Long, k As Long, s As String, e As String
    e = LE()
    If p = 0 Then Host = "null err " & e: Exit Function
    CopyMemory h, ByVal p, Len(h)
    s = "type " & h.h_addrtype & " len " & h.h_length
    k = 0
    Do
        CopyMemory q, ByVal h.h_addr_list + 4 * k, 4
        If q = 0 Then Exit Do
        If k = 0 Then CopyMemory a, ByVal q, 4: s = s & " first " & Dotted(a)
        k = k + 1
    Loop
    n = 0
    If h.h_aliases <> 0 Then
        Do
            CopyMemory q, ByVal h.h_aliases + 4 * n, 4
            If q = 0 Then Exit Do
            n = n + 1
        Loop
    End If
    Host = s & " addrs " & IIf(k > 0, "some", "none") & " aliases " & n & " name " & IIf(Len(PStr(h.h_name)) > 0, "set", "empty")
End Function
Function SendS(ByVal s As Long, ByVal t As String) As Long
    Dim b() As Byte
    b = StrConv(t, vbFromUnicode)
    SendS = ws_send(s, b(0), UBound(b) + 1, 0)
End Function
Function RecvS(ByVal s As Long, ByVal n As Long, Optional ByVal flags As Long = 0) As String
    Dim b() As Byte, r0 As Long
    ReDim b(0 To n - 1)
    r0 = ws_recv(s, b(0), n, flags)
    If r0 > 0 Then RecvS = r0 & " [" & StrConv(LeftB$(b, r0), vbUnicode) & "]" Else RecvS = R(r0)
End Function
Function Sel(ByVal s As Long, ByVal which As Long, ByVal ms As Long) As String   ' select on one socket: 1 read, 2 write, 4 except
    Dim rs As FDSET, ws As FDSET, es As FDSET, tv As TIMEVAL, r0 As Long
    rs.fd_count = 1: rs.fd_array(0) = s
    ws = rs: es = rs
    tv.tv_sec = ms \ 1000: tv.tv_usec = (ms Mod 1000) * 1000
    If which = 1 Then
        r0 = ws_select(0, rs, ByVal 0&, ByVal 0&, tv)
    ElseIf which = 2 Then
        r0 = ws_select(0, ByVal 0&, ws, es, tv)
    Else
        r0 = ws_select(0, rs, ws, es, tv)
    End If
    Sel = R(r0) & " r" & rs.fd_count & " w" & ws.fd_count & " e" & es.fd_count
    If which = 1 Then Sel = R(r0) & " r" & rs.fd_count
    If which = 2 Then Sel = R(r0) & " w" & ws.fd_count & " e" & es.fd_count
End Function

Sub Main()
    Dim w As WSADATA, r0 As Long, s As Long, c As Long, a As Long, u As Long, u2 As Long
    Dim sa1 As SOCKADDR_IN, sa2 As SOCKADDR_IN, n As Long, v As Long, p As Long, lg As LINGER, b(0 To 99) As Byte
    Dim se As SERVENT, pe As PROTOENT, hn As String, i As Long, ai As ADDRINFO, hints As ADDRINFO, t0 As Single
    Dim pt As Long, fs As FDSET, tv As TIMEVAL, s6(0 To 27) As Byte, st As String
    fo = FreeFile
    Open App.Path & "\expected\w_wsock1.txt" For Output As #fo

    L "-- before WSAStartup"
    L "socket " & Ok(ws_socket(AF_INET, SOCK_STREAM, 0))
    p = ws_gethostbyname("localhost")
    L "gethostbyname " & IIf(p = 0, "null err " & LE(), "set")
    L "inet_addr works " & Hex(ws_inet_addr("1.2.3.4"))
    L "htons " & Hex(ws_htons(&H1234))
    L "WSACleanup " & R(WSACleanup())

    L "-- WSAStartup"
    r0 = WSAStartup(&H202, w)
    L "2.2: " & r0 & " ver " & Hex(w.wVersion) & " high " & Hex(w.wHighVersion) & " [" & BStr(w.szDescription) & "] [" & BStr(w.szSystemStatus) & "] max " & w.iMaxSockets & " udp " & w.iMaxUdpDg & " vendor " & w.lpVendorInfo
    r0 = WSAStartup(&H101, w)
    L "1.1: " & r0 & " ver " & Hex(w.wVersion) & " high " & Hex(w.wHighVersion) & " [" & BStr(w.szDescription) & "] [" & BStr(w.szSystemStatus) & "] max " & w.iMaxSockets & " udp " & w.iMaxUdpDg
    r0 = WSAStartup(&H303, w)
    L "3.3: " & r0 & " ver " & Hex(w.wVersion) & " high " & Hex(w.wHighVersion)
    r0 = WSAStartup(&H1, w)
    L "0.1: " & r0 & " ver " & Hex(w.wVersion) & " high " & Hex(w.wHighVersion)
    For i = 1 To 6
        r0 = WSACleanup()
        L "cleanup " & R(r0)
        If r0 = SOCKET_ERROR Then Exit For
    Next
    L "startup again " & WSAStartup(&H202, w)

    L "-- addresses"
    Dim addrs As Variant
    addrs = Array("127.0.0.1", "1.2.3", "1.2", "16909060", "0x7f.1", "010.0.0.1", "255.255.255.255", "", " 10.0.0.1", "10.0.0.1 ", "1.2.3.4.5", "256.1.1.1", "abc", "10.0.0.1x")
    For i = 0 To UBound(addrs)
        L "inet_addr [" & addrs(i) & "] " & Hex(ws_inet_addr(addrs(i)))
    Next
    L "inet_ntoa " & PStr(ws_inet_ntoa(ws_inet_addr("192.168.10.200")))
    L "inet_ntoa 0 " & PStr(ws_inet_ntoa(0))
    L "inet_ntoa -1 " & PStr(ws_inet_ntoa(-1))
    p = ws_inet_ntoa(ws_inet_addr("1.1.1.1"))
    a = ws_inet_ntoa(ws_inet_addr("2.2.2.2"))
    L "inet_ntoa same buffer " & IIf(p = a, "yes", "no") & " " & PStr(p)
    L "htons " & Hex(ws_htons(&H1234)) & " " & Hex(ws_htons(&H12345)) & " ntohs " & Hex(ws_ntohs(&HFF00&)) & " htonl " & Hex(ws_htonl(&H12345678))

    L "-- names"
    hn = String$(256, 0)
    L "gethostname " & R(ws_gethostname(hn, 256)) & " " & IIf(InStr(hn, Chr$(0)) > 1, "set", "empty")
    hn = String$(2, 0)
    L "gethostname small " & R(ws_gethostname(hn, 2))
    L "byname localhost " & Host(ws_gethostbyname("localhost"))
    L "byname 127.0.0.1 " & Host(ws_gethostbyname("127.0.0.1"))
    L "byname ip name " & PStr(HostName(ws_gethostbyname("127.0.0.1")))
    p = ws_gethostbyname("")
    L "byname empty " & IIf(p <> 0, "set", "null " & LE())
    L "byname bad " & Host(ws_gethostbyname("no-such-host.invalid"))
    a = ws_inet_addr("127.0.0.1")
    L "byaddr 127.0.0.1 " & Host(ws_gethostbyaddr(a, 4, AF_INET))
    L "byaddr bad len " & Host(ws_gethostbyaddr(a, 3, AF_INET))
    p = ws_getservbyname("http", "tcp")
    If p Then CopyMemory se, ByVal p, Len(se): L "servbyname http " & PStr(se.s_name) & " " & (ws_ntohs(se.s_port) And &HFFFF&) & " " & PStr(se.s_proto) Else L "servbyname null " & LE()
    p = ws_getservbyname("smtp", vbNullString)
    If p Then CopyMemory se, ByVal p, Len(se): L "servbyname smtp " & PStr(se.s_name) & " " & (ws_ntohs(se.s_port) And &HFFFF&) & " " & PStr(se.s_proto) Else L "servbyname null " & LE()
    p = ws_getservbyname("nosuchsvc", "tcp")
    L "servbyname bad " & IIf(p = 0, "null " & LE(), "set")
    p = ws_getservbyport(ws_htons(21), "tcp")
    If p Then CopyMemory se, ByVal p, Len(se): L "servbyport 21 " & PStr(se.s_name) & " " & PStr(se.s_proto) Else L "servbyport null " & LE()
    p = ws_getprotobyname("udp")
    If p Then CopyMemory pe, ByVal p, Len(pe): L "protobyname udp " & PStr(pe.p_name) & " " & pe.p_proto Else L "protobyname null " & LE()
    p = ws_getprotobynumber(6)
    If p Then CopyMemory pe, ByVal p, Len(pe): L "protobynumber 6 " & PStr(pe.p_name) & " " & pe.p_proto Else L "protobynumber null " & LE()

    hints.ai_family = AF_INET: hints.ai_socktype = SOCK_STREAM
    r0 = ws_getaddrinfo("127.0.0.1", "80", hints, p)
    L "getaddrinfo " & r0
    If r0 = 0 And p <> 0 Then
        CopyMemory ai, ByVal p, Len(ai)
        CopyMemory sa1, ByVal ai.ai_addr, 16
        L "  family " & ai.ai_family & " type " & ai.ai_socktype & " proto " & ai.ai_protocol & " len " & ai.ai_addrlen & " addr " & Dotted(sa1.sin_addr) & ":" & Port(sa1) & " next " & IIf(ai.ai_next = 0, "0", "set") & " canon " & IIf(ai.ai_canonname = 0, "0", "set")
        ws_freeaddrinfo p
    End If
    r0 = ws_getaddrinfo("no-such-host.invalid", vbNullString, ByVal 0&, p)
    L "getaddrinfo bad " & r0 & " " & LE()
    r0 = ws_getaddrinfo(vbNullString, "http", hints, p)
    If r0 = 0 Then CopyMemory ai, ByVal p, Len(ai): CopyMemory sa1, ByVal ai.ai_addr, 16: L "getaddrinfo null node " & Dotted(sa1.sin_addr) & ":" & Port(sa1): ws_freeaddrinfo p Else L "getaddrinfo null node " & r0

    sa1 = SA("10.1.2.3", 8080)
    hn = String$(64, 0): n = 64
    r0 = WSAAddressToStringA(sa1, 16, 0, hn, n)
    L "WSAAddressToString " & R(r0) & " " & n & " [" & Left$(hn, InStr(hn, Chr$(0)) - 1) & "]"
    n = 4
    r0 = WSAAddressToStringA(sa1, 16, 0, hn, n)
    L "WSAAddressToString small " & R(r0) & " " & n
    n = 16
    r0 = WSAStringToAddressA("192.168.1.2:99", AF_INET, 0, sa2, n)
    L "WSAStringToAddress " & R(r0) & " " & n & " " & sa2.sin_family & " " & Dotted(sa2.sin_addr) & ":" & Port(sa2)
    n = 16
    r0 = WSAStringToAddressA("bad", AF_INET, 0, sa2, n)
    L "WSAStringToAddress bad " & R(r0)
    r0 = ws_inet_pton(AF_INET, "10.20.30.40", v)
    L "inet_pton " & r0 & " " & Dotted(v) & " bad " & ws_inet_pton(AF_INET, "10.20.30", v)
    hn = String$(32, 0)
    r0 = ws_inet_ntop(AF_INET, a, hn, 32)
    L "inet_ntop " & IIf(r0 <> 0, "set", "null") & " [" & Left$(hn, InStr(hn, Chr$(0)) - 1) & "]"
    n = 28
    r0 = WSAStringToAddressA("[::1]:81", AF_INET6, 0, s6(0), n)
    L "WSAStringToAddress v6 " & R(r0) & " " & n & " family " & s6(0) + 256& * s6(1) & " port " & (s6(2) * 256& + s6(3)) & " last " & s6(23)

    L "-- TCP"
    s = ws_socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)
    L "socket " & Ok(s)
    sa1 = SA("127.0.0.1", 0)
    L "listen unbound " & R(ws_listen(s, 5))
    L "bind " & R(ws_bind(s, sa1, 16))
    L "bind again " & R(ws_bind(s, sa1, 16))
    n = 16
    r0 = ws_getsockname(s, sa2, n)
    pt = Port(sa2)
    L "getsockname " & R(r0) & " len " & n & " " & Dotted(sa2.sin_addr) & " port " & IIf(pt > 0, "set", "0")
    n = 8
    L "getsockname small " & R(ws_getsockname(s, sa2, n)) & " len " & n
    L "accept not listening " & Ok(ws_accept(s, ByVal 0&, ByVal 0&))
    L "listen " & R(ws_listen(s, 5))
    v = 0: n = 4
    L "SO_ACCEPTCONN " & R(ws_getsockopt(s, SOL_SOCKET, SO_ACCEPTCONN, v, n)) & " " & v
    c = ws_socket(AF_INET, SOCK_STREAM, 0)
    sa1 = SA("127.0.0.1", pt)
    L "send unconnected " & R(SendS(c, "x"))
    L "recv unconnected " & RecvS(c, 10)
    L "getpeername unconnected " & R(ws_getpeername(c, sa2, n))
    L "connect " & R(ws_connect(c, sa1, 16))
    L "connect again " & R(ws_connect(c, sa1, 16))
    n = 16
    a = ws_accept(s, sa2, n)
    L "accept " & Ok(a) & " len " & n & " " & Dotted(sa2.sin_addr) & " family " & sa2.sin_family
    n = 16
    L "getpeername " & R(ws_getpeername(a, sa2, n)) & " " & Dotted(sa2.sin_addr)
    L "send " & R(SendS(c, "hello server"))
    Sleep 100
    v = -1
    L "FIONREAD " & R(ws_ioctlsocket(a, FIONREAD, v)) & " " & v
    L "recv peek " & RecvS(a, 5, MSG_PEEK)
    L "recv 5 " & RecvS(a, 5)
    L "recv rest " & RecvS(a, 100)
    L "send back " & R(SendS(a, "hi client"))
    L "recv client " & RecvS(c, 100)
    L "select read none " & Sel(c, 1, 0)
    L "select write " & Sel(c, 2, 0)
    L "shutdown send " & R(ws_shutdown(c, 1))
    L "send after shutdown " & R(SendS(c, "x"))
    L "recv eof " & RecvS(a, 100)
    L "select read eof " & Sel(a, 1, 100)
    L "closesocket " & R(ws_closesocket(a)) & " " & R(ws_closesocket(c))
    L "closesocket again " & R(ws_closesocket(c))
    L "send closed " & R(SendS(c, "x"))
    c = ws_socket(AF_INET, SOCK_STREAM, 0)
    L "bind in use " & R(ws_bind(c, sa1, 16))
    ws_closesocket c
    ws_closesocket s
    c = ws_socket(AF_INET, SOCK_STREAM, 0)
    sa1 = SA("127.0.0.1", pt)
    t0 = Timer
    L "connect refused " & R(ws_connect(c, sa1, 16))
    ws_closesocket c

    L "-- non-blocking"
    s = ws_socket(AF_INET, SOCK_STREAM, 0)
    sa1 = SA("127.0.0.1", 0)
    ws_bind s, sa1, 16
    ws_listen s, 5
    n = 16: ws_getsockname s, sa2, n: pt = Port(sa2)
    v = 1
    L "FIONBIO " & R(ws_ioctlsocket(s, FIONBIO, v))
    L "accept none " & Ok(ws_accept(s, ByVal 0&, ByVal 0&))
    c = ws_socket(AF_INET, SOCK_STREAM, 0)
    v = 1: ws_ioctlsocket c, FIONBIO, v
    sa1 = SA("127.0.0.1", pt)
    L "connect " & R(ws_connect(c, sa1, 16))
    L "connect again " & R(ws_connect(c, sa1, 16))
    L "select write " & Sel(c, 2, 2000)
    L "connect after " & R(ws_connect(c, sa1, 16))
    L "select listener " & Sel(s, 1, 2000)
    a = ws_accept(s, ByVal 0&, ByVal 0&)
    L "accept " & Ok(a)
    L "recv none " & RecvS(a, 10)
    L "send " & R(SendS(c, "abc"))
    L "select read " & Sel(a, 1, 2000)
    L "recv " & RecvS(a, 10)
    ws_closesocket c
    L "select read closed " & Sel(a, 1, 2000)
    L "recv closed " & RecvS(a, 10)
    ws_closesocket a
    ws_closesocket s
    c = ws_socket(AF_INET, SOCK_STREAM, 0)
    v = 1: ws_ioctlsocket c, FIONBIO, v
    sa1 = SA("127.0.0.1", pt)
    L "connect refused nb " & R(ws_connect(c, sa1, 16))
    L "select refused " & Sel(c, 2, 5000)
    v = -1: n = 4
    L "SO_ERROR " & R(ws_getsockopt(c, SOL_SOCKET, SO_ERROR, v, n)) & " " & v
    v = -1: n = 4
    L "SO_ERROR again " & R(ws_getsockopt(c, SOL_SOCKET, SO_ERROR, v, n)) & " " & v
    ws_closesocket c
    tv.tv_sec = 0: tv.tv_usec = 0
    L "select empty " & R(ws_select(0, ByVal 0&, ByVal 0&, ByVal 0&, tv))
    fs.fd_count = 1: fs.fd_array(0) = 12345
    L "select not a socket " & R(ws_select(0, fs, ByVal 0&, ByVal 0&, tv))

    L "-- options"
    s = ws_socket(AF_INET, SOCK_STREAM, 0)
    v = -1: n = 4
    L "SO_TYPE " & R(ws_getsockopt(s, SOL_SOCKET, SO_TYPE, v, n)) & " " & v & " len " & n
    v = -1: n = 4
    L "SO_REUSEADDR " & R(ws_getsockopt(s, SOL_SOCKET, SO_REUSEADDR, v, n)) & " " & v
    v = 1
    L "set SO_REUSEADDR " & R(ws_setsockopt(s, SOL_SOCKET, SO_REUSEADDR, v, 4))
    v = -1: n = 4
    L "SO_REUSEADDR " & R(ws_getsockopt(s, SOL_SOCKET, SO_REUSEADDR, v, n)) & " " & v
    v = -1: n = 4
    L "SO_KEEPALIVE " & R(ws_getsockopt(s, SOL_SOCKET, SO_KEEPALIVE, v, n)) & " " & v
    v = 1
    L "set TCP_NODELAY " & R(ws_setsockopt(s, IPPROTO_TCP, TCP_NODELAY, v, 4))
    v = -1: n = 4
    L "TCP_NODELAY " & R(ws_getsockopt(s, IPPROTO_TCP, TCP_NODELAY, v, n)) & " " & v
    v = 32768
    L "set SO_RCVBUF " & R(ws_setsockopt(s, SOL_SOCKET, SO_RCVBUF, v, 4))
    v = -1: n = 4
    L "SO_RCVBUF " & R(ws_getsockopt(s, SOL_SOCKET, SO_RCVBUF, v, n)) & " " & v
    lg.l_onoff = 1: lg.l_linger = 7
    L "set SO_LINGER " & R(ws_setsockopt(s, SOL_SOCKET, SO_LINGER, lg, 4))
    lg.l_onoff = 0: lg.l_linger = 0: n = 4
    L "SO_LINGER " & R(ws_getsockopt(s, SOL_SOCKET, SO_LINGER, lg, n)) & " " & lg.l_onoff & " " & lg.l_linger & " len " & n
    v = -1: n = 2
    L "SO_TYPE small " & R(ws_getsockopt(s, SOL_SOCKET, SO_TYPE, v, n))
    L "bad level " & R(ws_setsockopt(s, 12345, 1, v, 4))
    L "bad option " & R(ws_setsockopt(s, SOL_SOCKET, &H7777, v, 4))
    v = 1
    L "set SO_BROADCAST tcp " & R(ws_setsockopt(s, SOL_SOCKET, SO_BROADCAST, v, 4))
    ws_closesocket s
    u = ws_socket(AF_INET, SOCK_DGRAM, 0)
    v = -1: n = 4
    L "udp SO_TYPE " & R(ws_getsockopt(u, SOL_SOCKET, SO_TYPE, v, n)) & " " & v
    v = -1: n = 4
    L "udp IP_TTL " & R(ws_getsockopt(u, IPPROTO_IP, IP_TTL, v, n)) & " " & v
    v = -1: n = 4
    L "udp IP_MULTICAST_TTL " & R(ws_getsockopt(u, IPPROTO_IP, IP_MULTICAST_TTL, v, n)) & " " & v
    v = -1: n = 4
    L "udp IP_MULTICAST_LOOP " & R(ws_getsockopt(u, IPPROTO_IP, IP_MULTICAST_LOOP, v, n)) & " " & v
    v = 300
    L "udp SO_RCVTIMEO " & R(ws_setsockopt(u, SOL_SOCKET, SO_RCVTIMEO, v, 4))
    v = -1: n = 4
    L "udp SO_RCVTIMEO get " & R(ws_getsockopt(u, SOL_SOCKET, SO_RCVTIMEO, v, n)) & " " & v

    L "-- UDP"
    sa1 = SA("127.0.0.1", 0)
    L "recvfrom unbound " & R(ws_recvfrom(u, b(0), 100, 0, sa2, n))
    L "bind " & R(ws_bind(u, sa1, 16))
    n = 16: ws_getsockname u, sa2, n: pt = Port(sa2)
    t0 = Timer
    n = 16
    r0 = ws_recvfrom(u, b(0), 100, 0, sa2, n)
    L "recvfrom timeout " & R(r0) & " " & IIf(Timer - t0 > 0.2, "waited", "fast")
    u2 = ws_socket(AF_INET, SOCK_DGRAM, 0)
    sa1 = SA("127.0.0.1", pt)
    b(0) = 65: b(1) = 66: b(2) = 67: b(3) = 68: b(4) = 69
    L "sendto " & R(ws_sendto(u2, b(0), 5, 0, sa1, 16))
    L "sendto small len " & R(ws_sendto(u2, b(0), 5, 0, sa1, 8))
    L "send unconnected udp " & R(ws_send(u2, b(0), 5, 0))
    Erase b
    n = 16
    r0 = ws_recvfrom(u, b(0), 100, 0, sa2, n)
    L "recvfrom " & R(r0) & " " & Chr$(b(0)) & Chr$(b(4)) & " from " & Dotted(sa2.sin_addr) & " len " & n & " port " & IIf(Port(sa2) > 0, "set", "0")
    L "sendto again " & R(ws_sendto(u2, b(0), 5, 0, sa1, 16))
    n = 16
    r0 = ws_recvfrom(u, b(0), 3, 0, sa2, n)
    L "recvfrom small " & R(r0) & " " & Chr$(b(0)) & Chr$(b(2))
    v = 1
    L "connect udp " & R(ws_connect(u2, sa1, 16))
    L "send udp " & R(ws_send(u2, b(0), 2, 0))
    L "recv udp " & R(ws_recv(u, b(10), 50, 0))
    sa1 = SA("255.255.255.255", 9)
    L "sendto broadcast " & R(ws_sendto(u2, b(0), 2, 0, sa1, 16))
    ws_closesocket u: ws_closesocket u2

    L "-- other"
    L "socket bad af " & Ok(ws_socket(99, SOCK_STREAM, 0))
    L "socket bad type " & Ok(ws_socket(AF_INET, 99, 0))
    L "socket bad proto " & Ok(ws_socket(AF_INET, SOCK_STREAM, IPPROTO_UDP))
    s = ws_socket(AF_INET6, SOCK_STREAM, 0)
    L "socket v6 " & Ok(s)
    ws_closesocket s
    s = WSASocketA(AF_INET, SOCK_STREAM, 0, 0, 0, 1)
    L "WSASocket " & Ok(s)
    ws_closesocket s
    L "ioctlsocket not a socket " & R(ws_ioctlsocket(12345, FIONBIO, v))
    L "closesocket not a socket " & R(ws_closesocket(12345))
    WSASetLastError 4242
    L "WSASetLastError " & Err.LastDllError
    L "WSAIsBlocking " & WSAIsBlocking() & " WSACancelBlockingCall " & R(WSACancelBlockingCall())

    L "-- wsock32"
    r0 = v1_WSAStartup(&H101, w)
    L "v1 startup " & r0 & " ver " & Hex(w.wVersion) & " high " & Hex(w.wHighVersion) & " [" & BStr(w.szDescription) & "]"
    u = v1_socket(AF_INET, SOCK_DGRAM, 0)
    v = -1: n = 4
    L "v1 IP_MULTICAST_TTL(3) " & R(v1_getsockopt(u, IPPROTO_IP, 3, v, n)) & " " & v
    v = -1: n = 4
    L "v1 IP_TTL(4) " & R(v1_getsockopt(u, IPPROTO_IP, 4, v, n)) & " " & v
    sa1 = SA("127.0.0.1", 0)
    ws_bind u, sa1, 16
    n = 16: ws_getsockname u, sa2, n
    u2 = v1_socket(AF_INET, SOCK_DGRAM, 0)
    b(0) = 88: b(1) = 89: b(2) = 90
    sa2.sin_addr = ws_inet_addr("127.0.0.1")
    ws_sendto u2, b(0), 3, 0, sa2, 16
    v = 0
    r0 = WSARecvEx(u, b(10), 2, v)
    L "WSARecvEx small " & R(r0) & " flags " & v & " " & Chr$(b(10)) & Chr$(b(11))
    v1_closesocket u: v1_closesocket u2
    L "v1 cleanup " & R(v1_WSACleanup())
    L "cleanup " & R(WSACleanup())
    L "after cleanup socket " & Ok(ws_socket(AF_INET, SOCK_STREAM, 0))
    L "end"
    Close #fo
End Sub
Function HostName(ByVal p As Long) As Long
    Dim h As HOSTENT
    If p = 0 Then Exit Function
    CopyMemory h, ByVal p, Len(h)
    HostName = h.h_name
End Function
